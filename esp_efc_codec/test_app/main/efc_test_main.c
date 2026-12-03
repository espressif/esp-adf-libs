/**
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO., LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#include "sdkconfig.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_efc_codec.h"

static const char *TAG = "efc_test";

/* Plain and DEFLATE-compressed (`z`) builds of the SAME clip, so we can measure
 * exactly what the optional compression costs at decode time on real hardware. */
extern const uint8_t giphy_efc_start[] asm("_binary_giphy_efc_start");
extern const uint8_t giphy_efc_end[] asm("_binary_giphy_efc_end");
extern const uint8_t giphy_z_efc_start[] asm("_binary_giphy_z_efc_start");
extern const uint8_t giphy_z_efc_end[] asm("_binary_giphy_z_efc_end");
extern const uint8_t giphy_sz_efc_start[] asm("_binary_giphy_sz_efc_start");
extern const uint8_t giphy_sz_efc_end[] asm("_binary_giphy_sz_efc_end");

typedef struct {
    int       frames, W, H;
    uint32_t  csum;
    size_t    blob_sz;
    int64_t   open_us;          /* dec_open: header parse + (for z) streaming setup */
    int64_t   first_frame_us;   /* open + frame 0 decode latency */
    size_t    first_frame_bytes;/* stream bytes read up to completion of frame 0 */
    size_t    bos_count;        /* number of bos=true stream rewinds observed */
    double    decode_us_pf;     /* per-frame decode; for z this INCLUDES gradual inflate */
    size_t    ctx_heap;         /* heap held by the live decoder (cur/prev + z buffers) */
} bench_t;

typedef struct {
    const uint8_t *data;
    size_t         size;
    size_t         pos;
    size_t         total_read;
    size_t         bos_count;
    size_t         max_chunk;
    int            got_over_req;
} test_stream_ctx_t;

static esp_efc_err_t test_read_frame_cb(void *ctx, bool bos, uint8_t *buf, size_t *len)
{
    test_stream_ctx_t *s = (test_stream_ctx_t *)ctx;
    if (!s || !buf || !len) {
        return ESP_EFC_ERR_INVALID_ARG;
    }
    if (bos) {
        s->pos = 0;
        s->bos_count++;
    }
    if (s->got_over_req && !bos && s->pos >= (size_t)s->got_over_req) {
        *len = *len + 1;
        return ESP_EFC_OK;
    }
    size_t avail = (s->pos < s->size) ? (s->size - s->pos) : 0;
    size_t n = (*len < avail) ? *len : avail;
    if (s->max_chunk && n > s->max_chunk) {
        n = s->max_chunk;
    }
    if (n > 0) {
        memcpy(buf, s->data + s->pos, n);
        s->pos += n;
        s->total_read += n;
    }
    *len = n;
    return ESP_EFC_OK;
}

typedef struct efc_inflate efc_inflate_t;
efc_inflate_t *efc_inflate_begin(const uint8_t *src, size_t src_len);
void efc_inflate_restart(efc_inflate_t *s);
int efc_inflate_take(efc_inflate_t *s, uint8_t *out, size_t n);
void efc_inflate_end(efc_inflate_t *s);
size_t efc_dec_stream_buf_cap(esp_efc_dec_handle_t handle);
size_t tinfl_decompress_mem_to_mem(void *pOut_buf, size_t out_buf_len,
                                   const void *pSrc_buf, size_t src_buf_len, int flags);

static uint32_t csum_frame(uint32_t acc, const uint16_t *px, int n)
{
    for (int i = 0; i < n; i++) {
        acc = acc * 2654435761u + px[i];
    }
    return acc;
}

static int bench_efc(const uint8_t *blob, size_t len, int iters, bench_t *r)
{
    uint8_t *buf = malloc(len);  /* copy to RAM for fair timing (vs flash) */
    if (!buf) {
        return -1;
    }
    memcpy(buf, blob, len);

    /* (1) open cost, averaged */
    int64_t open_acc = 0;
    for (int it = 0; it < iters; it++) {
        int64_t t0 = esp_timer_get_time();
        esp_efc_dec_handle_t dd = NULL;
        esp_efc_err_t open_result = esp_efc_dec_open(buf, len, &dd);
        open_acc += esp_timer_get_time() - t0;
        if (open_result != ESP_EFC_OK) {
            free(buf);
            return -1;
        }
        esp_efc_dec_close(dd);
    }

    /* (2) per-frame decode + live-decoder heap footprint */
    size_t heap_before = esp_get_free_heap_size();
    esp_efc_dec_handle_t d = NULL;
    esp_efc_err_t open_result = esp_efc_dec_open(buf, len, &d);
    size_t heap_after = esp_get_free_heap_size();
    if (open_result != ESP_EFC_OK) {
        free(buf);
        return -1;
    }
    esp_efc_dec_info_t info;
    if (esp_efc_dec_get_info(d, &info) != ESP_EFC_OK) {
        esp_efc_dec_close(d);
        free(buf);
        return -1;
    }
    int W = info.width, H = info.height, FC = info.frame_count;
    uint16_t *fbuf = malloc((size_t)W * H * 2);  /* persistent across frames */
    if (!fbuf) {
        esp_efc_dec_close(d);
        free(buf);
        return -1;
    }

    int64_t total = 0;
    int ok = 0;
    uint32_t cs = 0;
    for (int it = 0; it < iters; it++) {
        int64_t t0 = esp_timer_get_time();
        for (int i = 0; i < FC; i++) {
            if (esp_efc_dec_frame(d, i, fbuf) == ESP_EFC_OK && it == 0) {
                ok++;
            }
        }
        total += esp_timer_get_time() - t0;
        cs = 0;
        for (int i = 0; i < FC; i++) {  /* checksum pass (not timed) */
            if (esp_efc_dec_frame(d, i, fbuf) == ESP_EFC_OK) {
                cs = csum_frame(cs, fbuf, W * H);
            }
        }
    }

    free(fbuf);
    size_t heap_after_play = esp_get_free_heap_size();
    if (heap_after_play < heap_after) {
        heap_after = heap_after_play;
    }
    esp_efc_dec_close(d);
    free(buf);

    r->frames = ok;
    r->W = W;
    r->H = H;
    r->csum = cs;
    r->blob_sz = len;
    r->open_us = open_acc / (iters > 0 ? iters : 1);
    r->decode_us_pf = ok ? (double)total / (iters > 0 ? iters : 1) / ok : 0.0;
    r->ctx_heap = (heap_before > heap_after) ? (heap_before - heap_after) : 0;
    return 0;
}

static int bench_efc_stream(const uint8_t *blob, size_t len, int iters, bench_t *r)
{
    test_stream_ctx_t sctx = {
        .data = blob,
        .size = len,
        .pos = 0,
        .total_read = 0,
        .bos_count = 0,
    };

    size_t heap_before = esp_get_free_heap_size();
    int64_t t_open0 = esp_timer_get_time();
    esp_efc_dec_handle_t d = NULL;
    esp_efc_err_t open_result = esp_efc_dec_open_stream(test_read_frame_cb, &sctx, &d);
    int64_t open_us = esp_timer_get_time() - t_open0;
    size_t heap_after = esp_get_free_heap_size();
    if (open_result != ESP_EFC_OK) {
        return -1;
    }

    esp_efc_dec_info_t info;
    if (esp_efc_dec_get_info(d, &info) != ESP_EFC_OK) {
        esp_efc_dec_close(d);
        return -1;
    }
    int W = info.width, H = info.height, FC = info.frame_count;
    uint16_t *fbuf = malloc((size_t)W * H * 2);
    if (!fbuf) {
        esp_efc_dec_close(d);
        return -1;
    }

    int64_t total = 0;
    int64_t first_frame_us = 0;
    size_t first_frame_bytes = 0;
    int ok = 0;
    uint32_t cs = 0;
    for (int it = 0; it < iters; it++) {
        int64_t t0 = esp_timer_get_time();
        for (int i = 0; i < FC; i++) {
            if (esp_efc_dec_frame(d, i, fbuf) != ESP_EFC_OK) {
                free(fbuf);
                esp_efc_dec_close(d);
                return -1;
            }
            if (it == 0) {
                ok++;
                if (i == 0) {
                    first_frame_us = open_us + (esp_timer_get_time() - t0);
                    first_frame_bytes = sctx.total_read;
                }
            }
        }
        total += esp_timer_get_time() - t0;
        cs = 0;
        for (int i = 0; i < FC; i++) {
            if (esp_efc_dec_frame(d, i, fbuf) == ESP_EFC_OK) {
                cs = csum_frame(cs, fbuf, W * H);
            }
        }
    }

    free(fbuf);
    size_t heap_after_play = esp_get_free_heap_size();
    if (heap_after_play < heap_after) {
        heap_after = heap_after_play;
    }
    esp_efc_dec_close(d);

    r->frames = ok;
    r->W = W;
    r->H = H;
    r->csum = cs;
    r->blob_sz = len;
    r->open_us = open_us;
    r->first_frame_us = first_frame_us;
    r->first_frame_bytes = first_frame_bytes;
    r->bos_count = sctx.bos_count;
    r->decode_us_pf = ok ? (double)total / (iters > 0 ? iters : 1) / ok : 0.0;
    r->ctx_heap = (heap_before > heap_after) ? (heap_before - heap_after) : 0;
    return 0;
}

static uint32_t z_raw_token_len(const uint8_t *blob, size_t blob_sz)
{
    uint8_t flags = blob[5];
    uint16_t FC = (uint16_t)(blob[16] | (blob[17] << 8));
    uint16_t palC = (uint16_t)(blob[18] | (blob[19] << 8));
    size_t off = 20u + (size_t)palC * 2u + (size_t)FC * 9u;
    if (flags & 0x08u) {
        uint32_t total = 0;
        for (int p = 0; p < 3 && off + 8u <= blob_sz; p++) {
            uint32_t rlen = (uint32_t)blob[off] | ((uint32_t)blob[off + 1] << 8) |
                            ((uint32_t)blob[off + 2] << 16) | ((uint32_t)blob[off + 3] << 24);
            uint32_t clen = (uint32_t)blob[off + 4] | ((uint32_t)blob[off + 5] << 8) |
                            ((uint32_t)blob[off + 6] << 16) | ((uint32_t)blob[off + 7] << 24);
            total += rlen;
            off += 8u + (clen ? clen : rlen);
        }
        return total;
    }
    return (uint32_t)blob[off] | ((uint32_t)blob[off + 1] << 8) |
           ((uint32_t)blob[off + 2] << 16) | ((uint32_t)blob[off + 3] << 24);
}

static void inflate_probe(const uint8_t *blob, size_t blob_sz)
{
    if (blob[5] & 0x08u) {
        ESP_LOGI(TAG, "inflate probe: split-plane PRED+DEFLATE stream (raw planes total %u B)",
                 (unsigned)z_raw_token_len(blob, blob_sz));
        return;
    }
    uint16_t FC = (uint16_t)(blob[16] | (blob[17] << 8));
    uint16_t palC = (uint16_t)(blob[18] | (blob[19] << 8));
    size_t diro = 20u + (size_t)palC * 2u;
    size_t fdata = diro + (size_t)FC * 9u;
    uint32_t raw_len = z_raw_token_len(blob, blob_sz);
    const uint8_t *comp = blob + fdata + 4;
    size_t comp_len = blob_sz - (fdata + 4);

    uint32_t maxlen = 0;
    for (int i = 0; i < FC; i++) {
        const uint8_t *de = blob + diro + (size_t)i * 9;
        uint32_t l = (uint32_t)de[5] | ((uint32_t)de[6] << 8) | ((uint32_t)de[7] << 16) | ((uint32_t)de[8] << 24);
        if (l > maxlen) {
            maxlen = l;
        }
    }

    uint8_t *whole = malloc(raw_len);
    uint8_t *scratch = malloc(maxlen ? maxlen : 1);
    if (!whole || !scratch) {
        free(whole);
        free(scratch);
        return;
    }

    /* (A) one-shot bulk inflate of the entire stream */
    int64_t t0 = esp_timer_get_time();
    size_t got = tinfl_decompress_mem_to_mem(whole, raw_len, comp, comp_len, 0);
    int64_t t_oneshot = esp_timer_get_time() - t0;

    /* (B) gradual streaming inflate, frame by frame (no decode) */
    efc_inflate_t *s = efc_inflate_begin(comp, comp_len);
    int64_t t_stream = -1;
    if (s) {
        t0 = esp_timer_get_time();
        int okk = 1;
        for (int i = 0; i < FC && okk; i++) {
            const uint8_t *de = blob + diro + (size_t)i * 9;
            uint32_t l = (uint32_t)de[5] | ((uint32_t)de[6] << 8) | ((uint32_t)de[7] << 16) | ((uint32_t)de[8] << 24);
            okk = (efc_inflate_take(s, scratch, l) == 0);
        }
        t_stream = okk ? (esp_timer_get_time() - t0) : -1;
        efc_inflate_end(s);
    }

    ESP_LOGI(TAG, "inflate probe (%u B -> %u B, %d frames):", (unsigned)comp_len, (unsigned)got, (int)FC);
    ESP_LOGI(TAG, "  one-shot bulk   : %lld us   (%.1f us/frame amortized)",
             (long long)t_oneshot, (double)t_oneshot / FC);
    ESP_LOGI(TAG, "  gradual stream  : %lld us   (%.1f us/frame)   overhead %+.1f%%",
             (long long)t_stream, (double)t_stream / FC,
             t_oneshot ? ((double)t_stream / (double)t_oneshot - 1.0) * 100.0 : 0.0);

    free(whole);
    free(scratch);
}

static int run_stream_edge_tests(void)
{
    uint16_t px[16];
    uint8_t rgba[16 * 3];

    /* 1. Stream alpha + color-key prefix (4x4, 2 frames, T=1, key=0xF81F) */
    static const uint8_t alpha_efc[] = {
        'E', 'F', 'C', '1', 1, 0x00, 4, 0,
        4, 0, 4, 0, 4, 0, 4, 0, 2, 0, 2, 0,
        0x1F, 0xF8, 0xE0, 0x07,
        0, 0, 0, 0, 0, 5, 0, 0, 0,
        1, 5, 0, 0, 0, 3, 0, 0, 0,
        0x13, 0x00, 0x00, 0x01, 0x00, /* frame 0: key idx 0, then SOLID_RUN(1, idx 0) */
        0x00, 0x01, 0x01              /* frame 1: SOLID_RUN(1, idx 1) */
    };
    test_stream_ctx_t actx = {.data = alpha_efc, .size = sizeof(alpha_efc), .max_chunk = 7};
    esp_efc_dec_handle_t d = NULL;
    if (esp_efc_dec_open_stream(test_read_frame_cb, &actx, &d) != ESP_EFC_OK || !d) {
        return -1;
    }
    if (esp_efc_dec_frame_with_alpha(d, 0, rgba) != ESP_EFC_OK || rgba[32] != 0x00 ||
        esp_efc_dec_frame_with_alpha(d, 1, rgba) != ESP_EFC_OK || rgba[32] != 0xFF) {
        esp_efc_dec_close(d);
        return -1;
    }
    esp_efc_dec_close(d);

    /* 2. Uncompressed PRED stream (flags = 0x08, 4x4, 2 frames, T=1) */
    static const uint8_t raw_pred_efc[] = {
        'E', 'F', 'C', '1', 1, 0x08, 4, 0,
        4, 0, 4, 0, 4, 0, 4, 0, 2, 0, 2, 0,
        0x1F, 0x00, 0xE0, 0x07,
        0, 0, 0, 0, 0, 3, 0, 0, 0,
        1, 3, 0, 0, 0, 1, 0, 0, 0,
        4, 0, 0, 0, 1, 0, 0, 0,       /* modes_len = 4, lits_len = 1 */
        0x03, 0x55, 0x55, 0x55,       /* modes: r0=(lit,left,left,left), r1..3=up(0x55) */
        0x01,                         /* lits: palette index 1 (0x07E0) */
        0x00, 0x01, 0x00,             /* struct f0: SOLID_RUN(1, idx 0) */
        0x14                          /* struct f1: OP_PRED */
    };
    test_stream_ctx_t pctx = {.data = raw_pred_efc, .size = sizeof(raw_pred_efc), .max_chunk = 9};
    if (esp_efc_dec_open_stream(test_read_frame_cb, &pctx, &d) != ESP_EFC_OK || !d) {
        return -1;
    }
    if (esp_efc_dec_frame(d, 0, px) != ESP_EFC_OK || px[0] != 0x001F ||
        esp_efc_dec_frame(d, 1, px) != ESP_EFC_OK || px[0] != 0x07E0 || px[15] != 0x07E0) {
        esp_efc_dec_close(d);
        return -1;
    }
    esp_efc_dec_close(d);

    /* 3. Non-PRED compressed stream (flags = 0x04, 4x4, 2 frames, raw deflate of [00 01 00 | 00 01 01]) */
    static const uint8_t legacy_z_efc[] = {
        'E', 'F', 'C', '1', 1, 0x04, 4, 0,
        4, 0, 4, 0, 4, 0, 4, 0, 2, 0, 2, 0,
        0x1F, 0x00, 0xE0, 0x07,
        0, 0, 0, 0, 0, 3, 0, 0, 0,
        1, 3, 0, 0, 0, 3, 0, 0, 0,
        6, 0, 0, 0,                   /* raw token stream length = 6 */
        0x63, 0x60, 0x64, 0x60, 0x60, 0x64, 0x04, 0x00 /* raw deflate of 00 01 00 00 01 01 */
    };
    test_stream_ctx_t zctx = {.data = legacy_z_efc, .size = sizeof(legacy_z_efc), .max_chunk = 5};
    if (esp_efc_dec_open_stream(test_read_frame_cb, &zctx, &d) != ESP_EFC_OK || !d) {
        return -1;
    }
    for (int pass = 0; pass < 2; pass++) {
        if (esp_efc_dec_frame(d, 0, px) != ESP_EFC_OK || px[0] != 0x001F ||
            esp_efc_dec_frame(d, 1, px) != ESP_EFC_OK || px[0] != 0x07E0) {
            esp_efc_dec_close(d);
            return -1;
        }
    }
    size_t lcap = efc_dec_stream_buf_cap(d);
    esp_efc_dec_close(d);
    if (zctx.bos_count < 2 || lcap > 42u + 4096u) {
        return -1;
    }

    /* 4. Malformed stream boundary checks */
    uint8_t bad_dir[sizeof(alpha_efc)];
    memcpy(bad_dir, alpha_efc, sizeof(alpha_efc));
    bad_dir[25] = 0xF0; bad_dir[26] = 0xFF; bad_dir[27] = 0xFF; bad_dir[28] = 0xFF;
    bad_dir[29] = 0x20; bad_dir[30] = 0x00; bad_dir[31] = 0x00; bad_dir[32] = 0x00;
    test_stream_ctx_t bctx1 = {.data = bad_dir, .size = sizeof(bad_dir)};
    if (esp_efc_dec_open(bad_dir, sizeof(bad_dir), &d) == ESP_EFC_OK ||
        esp_efc_dec_open_stream(test_read_frame_cb, &bctx1, &d) == ESP_EFC_OK) {
        if (d) esp_efc_dec_close(d);
        return -1;
    }

    /* Compressed PRED plane with raw_len == 0 && comp_len != 0 */
    uint8_t bad_pred_z[60];
    memset(bad_pred_z, 0, sizeof(bad_pred_z));
    memcpy(bad_pred_z, raw_pred_efc, 42);
    bad_pred_z[5] = 0x0C; /* PRED | COMPRESSED */
    bad_pred_z[46] = 8;   /* raw_len = 0, comp_len = 8 */
    test_stream_ctx_t bctx2 = {.data = bad_pred_z, .size = sizeof(bad_pred_z)};
    if (esp_efc_dec_open(bad_pred_z, sizeof(bad_pred_z), &d) == ESP_EFC_OK) {
        esp_efc_dec_close(d);
        return -1;
    }
    if (esp_efc_dec_open_stream(test_read_frame_cb, &bctx2, &d) == ESP_EFC_OK) {
        int ok_fail = (esp_efc_dec_frame(d, 0, px) != ESP_EFC_OK);
        esp_efc_dec_close(d);
        if (!ok_fail) return -1;
    }

    /* Uncompressed PRED with modes_len + lits_len wraparound / oversized lengths */
    uint8_t bad_pred_raw[sizeof(raw_pred_efc)];
    memcpy(bad_pred_raw, raw_pred_efc, sizeof(raw_pred_efc));
    bad_pred_raw[42] = 0x00; bad_pred_raw[43] = 0xFF;
    bad_pred_raw[44] = 0xFF; bad_pred_raw[45] = 0xFF;
    bad_pred_raw[46] = 0x00; bad_pred_raw[47] = 0x02;
    bad_pred_raw[48] = 0x00; bad_pred_raw[49] = 0x00;
    test_stream_ctx_t bctx_pr = {.data = bad_pred_raw, .size = sizeof(bad_pred_raw)};
    if (esp_efc_dec_open_stream(test_read_frame_cb, &bctx_pr, &d) == ESP_EFC_OK) {
        int ok_fail = (esp_efc_dec_frame(d, 0, px) != ESP_EFC_OK);
        esp_efc_dec_close(d);
        if (!ok_fail) return -1;
    }

    /* Misbehaving read_cb returning got > step */
    test_stream_ctx_t bctx3 = {
        .data = legacy_z_efc,
        .size = sizeof(legacy_z_efc),
        .got_over_req = 46,
    };
    if (esp_efc_dec_open_stream(test_read_frame_cb, &bctx3, &d) == ESP_EFC_OK) {
        int ok_fail = (esp_efc_dec_frame(d, 0, px) != ESP_EFC_OK);
        esp_efc_dec_close(d);
        if (!ok_fail) return -1;
    }

    return 0;
}

void app_main(void)
{
    const int iters = 4;
    size_t plain_sz = (size_t)(giphy_efc_end - giphy_efc_start);
    size_t z_sz = (size_t)(giphy_z_efc_end - giphy_z_efc_start);
    size_t sz_sz = (size_t)(giphy_sz_efc_end - giphy_sz_efc_start);

    ESP_LOGI(TAG, "===== EFC codec perf test (plain vs DEFLATE `z`) =====");
#if defined(CONFIG_ESP_EFC_USE_SIMD)
    ESP_LOGI(TAG, "config: 4x4_only=%d  SIMD=on (target PIE)", (int)CONFIG_ESP_EFC_DECODE_4X4_ONLY);
#else
    ESP_LOGI(TAG, "config: 4x4_only=%d  SIMD=off (portable C)", (int)CONFIG_ESP_EFC_DECODE_4X4_ONLY);
#endif  /* defined(CONFIG_ESP_EFC_USE_SIMD) */
    ESP_LOGI(TAG, "assets: plain=%u B  z=%u B (%.2fx smaller)  free heap %u B",
             (unsigned)plain_sz, (unsigned)z_sz,
             z_sz ? (double)plain_sz / z_sz : 0.0,
             (unsigned)esp_get_free_heap_size());
    ESP_LOGI(TAG, "assets-sz(1/2): sz=%u B (%.2fx smaller than plain)",
             (unsigned)sz_sz, sz_sz ? (double)plain_sz / sz_sz : 0.0);

    inflate_probe(giphy_z_efc_start, z_sz);
    int edge_rc = run_stream_edge_tests();

    for (int round = 0;; round++) {
        bench_t p = {0}, z = {0}, ps = {0}, zs = {0}, sz_m = {0}, sz_s = {0};
        int rc = edge_rc;
        rc |= bench_efc(giphy_efc_start, plain_sz, iters, &p);
        rc |= bench_efc(giphy_z_efc_start, z_sz, iters, &z);
        rc |= bench_efc_stream(giphy_efc_start, plain_sz, iters, &ps);
        rc |= bench_efc_stream(giphy_z_efc_start, z_sz, iters, &zs);
        rc |= bench_efc(giphy_sz_efc_start, sz_sz, iters, &sz_m);
        rc |= bench_efc_stream(giphy_sz_efc_start, sz_sz, iters, &sz_s);
        if (rc != 0 || p.frames == 0 || z.frames == 0 || ps.frames == 0 ||
            zs.frames == 0 || sz_m.frames == 0 || sz_s.frames == 0) {
            ESP_LOGE(TAG, "decode failed (plain.fr=%d z.fr=%d ps.fr=%d zs.fr=%d sz_m.fr=%d sz_s.fr=%d)",
                     p.frames, z.frames, ps.frames, zs.frames, sz_m.frames, sz_s.frames);
            vTaskDelay(pdMS_TO_TICKS(2000));
            continue;
        }

        uint32_t raw_len = z_raw_token_len(giphy_z_efc_start, z_sz);
        size_t z_extra = (z.ctx_heap > p.ctx_heap) ? (z.ctx_heap - p.ctx_heap) : 0;

        ESP_LOGI(TAG, "--- round %d: %d frames %dx%d ---", round, p.frames, p.W, p.H);
        ESP_LOGI(TAG, "plain: open %lld us   decode %.1f us/frame   ctx heap %u B",
                 (long long)p.open_us, p.decode_us_pf, (unsigned)p.ctx_heap);
        ESP_LOGI(TAG, "  z  : open %lld us   decode %.1f us/frame   ctx heap %u B   (gradual inflate per frame)",
                 (long long)z.open_us, z.decode_us_pf, (unsigned)z.ctx_heap);
        ESP_LOGI(TAG, "drop : decode %+.1f%% per frame (every playthrough)   (size -%.1f%%)",
                 (z.decode_us_pf / p.decode_us_pf - 1.0) * 100.0,
                 (1.0 - (double)z_sz / plain_sz) * 100.0);
        ESP_LOGI(TAG, "mem  : z streaming work-set %u B vs inflate-all %u B  -> saves %d B",
                 (unsigned)z_extra, (unsigned)raw_len, (int)((long)raw_len - (long)z_extra));
        ESP_LOGI(TAG, "verify: plain csum=0x%08x  z csum=0x%08x -> %s",
                 p.csum, z.csum, (p.csum == z.csum) ? "MATCH (identical output)" : "DIFF !!");
        ESP_LOGI(TAG, "strm-p : open %lld us   frame0 %lld us (%u/%u B read, bos=%u)   decode %.1f us/frame   ctx heap %u B",
                 (long long)ps.open_us, (long long)ps.first_frame_us,
                 (unsigned)ps.first_frame_bytes, (unsigned)plain_sz,
                 (unsigned)ps.bos_count, ps.decode_us_pf, (unsigned)ps.ctx_heap);
        ESP_LOGI(TAG, "strm-z : open %lld us   frame0 %lld us (%u/%u B read, bos=%u)   decode %.1f us/frame   ctx heap %u B",
                 (long long)zs.open_us, (long long)zs.first_frame_us,
                 (unsigned)zs.first_frame_bytes, (unsigned)z_sz,
                 (unsigned)zs.bos_count, zs.decode_us_pf, (unsigned)zs.ctx_heap);
        ESP_LOGI(TAG, "sz(1/2): open %lld us   decode %.1f us/frame   ctx heap %u B",
                 (long long)sz_m.open_us, sz_m.decode_us_pf, (unsigned)sz_m.ctx_heap);
        ESP_LOGI(TAG, "strm-sz: open %lld us   frame0 %lld us (%u/%u B read, bos=%u)   decode %.1f us/frame   ctx heap %u B",
                 (long long)sz_s.open_us, (long long)sz_s.first_frame_us,
                 (unsigned)sz_s.first_frame_bytes, (unsigned)sz_sz,
                 (unsigned)sz_s.bos_count, sz_s.decode_us_pf, (unsigned)sz_s.ctx_heap);
        ESP_LOGI(TAG, "verify-stream: strm_p=0x%08x strm_z=0x%08x sz_mem=0x%08x strm_sz=0x%08x -> %s",
                 ps.csum, zs.csum, sz_m.csum, sz_s.csum,
                 (p.csum == ps.csum && z.csum == zs.csum && sz_m.csum == sz_s.csum)
                     ? "MATCH (stream & 1/2 scaled CRC identical)" : "DIFF !!");

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
