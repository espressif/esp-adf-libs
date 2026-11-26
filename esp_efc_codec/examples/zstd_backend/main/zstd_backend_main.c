/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO., LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>

#include "sdkconfig.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_efc_codec.h"
#include "zstd_dec.h"

static const char *TAG = "efc_zstd_example";

/* Embedded test assets generated at build time from test_app/main/assets/giphy_z.efc:
 * 1. giphy_z.efc    : standard EFC with built-in zlib/DEFLATE compression
 * 2. giphy_zstd.efc : EFC wrapped with Zstd compression for stream-mode decoding */
extern const uint8_t giphy_z_efc_start[] asm("_binary_giphy_z_efc_start");
extern const uint8_t giphy_z_efc_end[] asm("_binary_giphy_z_efc_end");
extern const uint8_t giphy_zstd_efc_start[] asm("_binary_giphy_zstd_efc_start");
extern const uint8_t giphy_zstd_efc_end[] asm("_binary_giphy_zstd_efc_end");

typedef struct {
    const uint8_t *zstd_blob;
    size_t         zstd_size;
    const uint8_t *sec_src[4];
    size_t         sec_clen[4];
    uint32_t       plane_rlen[3];
    size_t         plane_voff[3];
    uint8_t       *hdr_buf;
    size_t         hdr_raw_len;
    size_t         pos;
    ZSTD_DCtx     *dctx;
} efc_zstd_stream_ctx_t;

static inline uint32_t rd_le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static inline void wr_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static void efc_zstd_stream_cleanup(efc_zstd_stream_ctx_t *s)
{
    if (!s) {
        return;
    }
    free(s->hdr_buf);
    if (s->dctx) {
        ZSTD_freeDCtx(s->dctx);
    }
    s->hdr_buf = NULL;
    s->dctx = NULL;
}

/* Custom esp_efc_dec_read_cb_t that decodes a plane-split Zstd EFC stream on demand:
 * - At open_stream(): decompresses only Section 0 (EFC header + palette + directory, ~2 KB).
 * - At Frame 0: synthesizes the 8-byte struct plane header (comp_len=0) and decompresses
 *   Section 1 (struct plane) directly into efc_core's d->struct_buf (deferring modes & lits!).
 * - At Frame 1: decompresses Section 2 (modes) and Section 3 (lits) directly into
 *   efc_core's d->modes_buf and d->lits_buf with zero intermediate copy buffers. */
static esp_efc_err_t efc_zstd_read_cb(void *ctx, bool bos, uint8_t *buf, size_t *len)
{
    efc_zstd_stream_ctx_t *s = (efc_zstd_stream_ctx_t *)ctx;
    if (!s || !buf || !len) {
        return ESP_EFC_ERR_INVALID_ARG;
    }
    if (bos) {
        s->pos = 0;
        if (!s->hdr_buf) {
            if (s->zstd_size < 24 || rd_le32(s->zstd_blob) != 0x184D2A50u ||
                rd_le32(s->zstd_blob + 4) != 16u) {
                return ESP_EFC_ERR_INVALID_DATA;
            }
            size_t off = 24;
            for (int i = 0; i < 4; i++) {
                size_t clen = rd_le32(s->zstd_blob + 8 + i * 4);
                if (clen > s->zstd_size - off) {
                    return ESP_EFC_ERR_INVALID_DATA;
                }
                s->sec_src[i] = s->zstd_blob + off;
                s->sec_clen[i] = clen;
                off += clen;
            }
            if (!s->dctx) {
                s->dctx = ZSTD_createDCtx();
                if (!s->dctx) {
                    return ESP_EFC_ERR_NO_MEM;
                }
            }
            unsigned long long h_raw = ZSTD_getFrameContentSize(s->sec_src[0], s->sec_clen[0]);
            if (h_raw == ZSTD_CONTENTSIZE_ERROR || h_raw == ZSTD_CONTENTSIZE_UNKNOWN ||
                h_raw < 20 || h_raw > SIZE_MAX) {
                return ESP_EFC_ERR_INVALID_DATA;
            }
            s->hdr_buf = (uint8_t *)malloc((size_t)h_raw);
            if (!s->hdr_buf) {
                return ESP_EFC_ERR_NO_MEM;
            }
            size_t got = ZSTD_decompressDCtx(s->dctx, s->hdr_buf, (size_t)h_raw,
                                             s->sec_src[0], s->sec_clen[0]);
            if (ZSTD_isError(got) || got != (size_t)h_raw) {
                return ESP_EFC_ERR_INVALID_DATA;
            }
            s->hdr_raw_len = got;
            size_t voff = got;
            for (int p = 0; p < 3; p++) {
                unsigned long long pr = 0;
                if (s->sec_clen[p + 1] > 0) {
                    pr = ZSTD_getFrameContentSize(s->sec_src[p + 1], s->sec_clen[p + 1]);
                    if (pr == ZSTD_CONTENTSIZE_ERROR || pr == ZSTD_CONTENTSIZE_UNKNOWN ||
                        pr > UINT32_MAX || (size_t)pr > SIZE_MAX - 8u ||
                        (size_t)pr + 8u > SIZE_MAX - voff) {
                        return ESP_EFC_ERR_INVALID_DATA;
                    }
                } else if (8u > SIZE_MAX - voff) {
                    return ESP_EFC_ERR_INVALID_DATA;
                }
                s->plane_rlen[p] = (uint32_t)pr;
                s->plane_voff[p] = voff;
                voff += 8u + (size_t)pr;
            }
        }
    }

    size_t want = *len;
    if (s->pos < s->hdr_raw_len) {
        size_t avail = s->hdr_raw_len - s->pos;
        size_t take = (want < avail) ? want : avail;
        memcpy(buf, s->hdr_buf + s->pos, take);
        s->pos += take;
        *len = take;
        return ESP_EFC_OK;
    }

    for (int p = 0; p < 3; p++) {
        size_t phdr_off = s->plane_voff[p];
        size_t pdat_off = phdr_off + 8u;
        size_t p_rlen = s->plane_rlen[p];
        if (s->pos == phdr_off && want == 8u) {
            wr_le32(buf, s->plane_rlen[p]);
            wr_le32(buf + 4, 0u);  /* comp_len = 0 so efc_core reads raw plane directly into buf */
            s->pos += 8u;
            *len = 8u;
            return ESP_EFC_OK;
        }
        if (s->pos == pdat_off && want == p_rlen) {
            if (p_rlen > 0) {
                if (!s->dctx) {
                    s->dctx = ZSTD_createDCtx();
                    if (!s->dctx) {
                        return ESP_EFC_ERR_NO_MEM;
                    }
                }
                size_t got = ZSTD_decompressDCtx(s->dctx, buf, p_rlen,
                                                 s->sec_src[p + 1], s->sec_clen[p + 1]);
                if (ZSTD_isError(got) || got != p_rlen) {
                    return ESP_EFC_ERR_INVALID_DATA;
                }
            }
            s->pos += p_rlen;
            *len = p_rlen;
            if (p == 2 && s->dctx) {
                ZSTD_freeDCtx(s->dctx);
                s->dctx = NULL;
            }
            return ESP_EFC_OK;
        }
    }

    return ESP_EFC_ERR_INVALID_STATE;
}

typedef struct {
    int      frames;
    int      W;
    int      H;
    uint32_t csum;
    size_t   blob_sz;
    int64_t  open_us;
    int64_t  first_frame_us;
    double   decode_us_pf;
} bench_res_t;

static uint32_t csum_frame(uint32_t acc, const uint16_t *px, int n)
{
    for (int i = 0; i < n; i++) {
        acc = acc * 2654435761u + px[i];
    }
    return acc;
}

static int bench_standard_zlib(const uint8_t *blob, size_t len, bench_res_t *r)
{
    int64_t t_open0 = esp_timer_get_time();
    esp_efc_dec_handle_t d = NULL;
    if (esp_efc_dec_open(blob, len, &d) != ESP_EFC_OK) {
        return -1;
    }
    int64_t open_us = esp_timer_get_time() - t_open0;

    esp_efc_dec_info_t info;
    if (esp_efc_dec_get_info(d, &info) != ESP_EFC_OK) {
        esp_efc_dec_close(d);
        return -1;
    }
    int W = info.width, H = info.height, FC = info.frame_count;
    uint16_t *fbuf = (uint16_t *)malloc((size_t)W * H * 2);
    if (!fbuf) {
        esp_efc_dec_close(d);
        return -1;
    }

    int64_t t0 = esp_timer_get_time();
    int64_t first_frame_us = 0;
    for (int i = 0; i < FC; i++) {
        if (esp_efc_dec_frame(d, i, fbuf) != ESP_EFC_OK) {
            free(fbuf);
            esp_efc_dec_close(d);
            return -1;
        }
        if (i == 0) {
            first_frame_us = open_us + (esp_timer_get_time() - t0);
        }
    }
    int64_t total_us = esp_timer_get_time() - t0;

    uint32_t cs = 0;
    for (int i = 0; i < FC; i++) {
        if (esp_efc_dec_frame(d, i, fbuf) == ESP_EFC_OK) {
            cs = csum_frame(cs, fbuf, W * H);
        }
    }

    free(fbuf);
    esp_efc_dec_close(d);

    r->frames = FC;
    r->W = W;
    r->H = H;
    r->csum = cs;
    r->blob_sz = len;
    r->open_us = open_us;
    r->first_frame_us = first_frame_us;
    r->decode_us_pf = FC ? (double)total_us / FC : 0.0;
    return 0;
}

static int bench_zstd_stream(const uint8_t *blob, size_t len, bench_res_t *r)
{
    efc_zstd_stream_ctx_t zctx = {
        .zstd_blob = blob,
        .zstd_size = len,
    };

    int64_t t_open0 = esp_timer_get_time();
    esp_efc_dec_handle_t d = NULL;
    if (esp_efc_dec_open_stream(efc_zstd_read_cb, &zctx, &d) != ESP_EFC_OK) {
        efc_zstd_stream_cleanup(&zctx);
        return -1;
    }
    int64_t open_us = esp_timer_get_time() - t_open0;

    esp_efc_dec_info_t info;
    if (esp_efc_dec_get_info(d, &info) != ESP_EFC_OK) {
        esp_efc_dec_close(d);
        efc_zstd_stream_cleanup(&zctx);
        return -1;
    }
    int W = info.width, H = info.height, FC = info.frame_count;
    uint16_t *fbuf = (uint16_t *)malloc((size_t)W * H * 2);
    if (!fbuf) {
        esp_efc_dec_close(d);
        efc_zstd_stream_cleanup(&zctx);
        return -1;
    }

    int64_t t0 = esp_timer_get_time();
    int64_t first_frame_us = 0;
    for (int i = 0; i < FC; i++) {
        if (esp_efc_dec_frame(d, i, fbuf) != ESP_EFC_OK) {
            free(fbuf);
            esp_efc_dec_close(d);
            efc_zstd_stream_cleanup(&zctx);
            return -1;
        }
        if (i == 0) {
            first_frame_us = open_us + (esp_timer_get_time() - t0);
        }
    }
    int64_t total_us = esp_timer_get_time() - t0;

    uint32_t cs = 0;
    for (int i = 0; i < FC; i++) {
        if (esp_efc_dec_frame(d, i, fbuf) == ESP_EFC_OK) {
            cs = csum_frame(cs, fbuf, W * H);
        }
    }

    free(fbuf);
    esp_efc_dec_close(d);
    efc_zstd_stream_cleanup(&zctx);

    r->frames = FC;
    r->W = W;
    r->H = H;
    r->csum = cs;
    r->blob_sz = len;
    r->open_us = open_us;
    r->first_frame_us = first_frame_us;
    r->decode_us_pf = FC ? (double)total_us / FC : 0.0;
    return 0;
}

void app_main(void)
{
    size_t sz_zlib = (size_t)(giphy_z_efc_end - giphy_z_efc_start);
    size_t sz_zstd = (size_t)(giphy_zstd_efc_end - giphy_zstd_efc_start);

    ESP_LOGI(TAG, "=== EFC Custom Zstd Backend Benchmark ===");
    ESP_LOGI(TAG, "Assets: giphy_z.efc (zlib)=%zu B | giphy_zstd.efc (zstd)=%zu B (%+.2f%%)",
             sz_zlib, sz_zstd, ((double)sz_zstd - (double)sz_zlib) * 100.0 / (double)sz_zlib);

    bench_res_t res_zlib = { 0 };
    bench_res_t res_zstd = { 0 };

    uint8_t *ram_zlib = (uint8_t *)malloc(sz_zlib);
    uint8_t *ram_zstd = (uint8_t *)malloc(sz_zstd);
    if (!ram_zlib || !ram_zstd) {
        free(ram_zlib);
        free(ram_zstd);
        ESP_LOGE(TAG, "Failed to allocate RAM buffers for benchmark");
        return;
    }
    memcpy(ram_zlib, giphy_z_efc_start, sz_zlib);
    memcpy(ram_zstd, giphy_zstd_efc_start, sz_zstd);

    if (bench_standard_zlib(ram_zlib, sz_zlib, &res_zlib) != 0) {
        free(ram_zlib);
        free(ram_zstd);
        ESP_LOGE(TAG, "Standard zlib EFC decode failed!");
        return;
    }
    if (bench_zstd_stream(ram_zstd, sz_zstd, &res_zstd) != 0) {
        free(ram_zlib);
        free(ram_zstd);
        ESP_LOGE(TAG, "Zstd stream EFC decode failed!");
        return;
    }
    free(ram_zlib);
    free(ram_zstd);

    ESP_LOGI(TAG, "Clip: %dx%d, %d frames", res_zlib.W, res_zlib.H, res_zlib.frames);
    ESP_LOGI(TAG, "  [1] Standard API (zlib) : size=%7zu B | open=%6" PRId64 " us | 1st_frame=%6" PRId64 " us | decode=%7.1f us/f (%5.1f fps) | csum=0x%08" PRIx32,
             res_zlib.blob_sz, res_zlib.open_us, res_zlib.first_frame_us,
             res_zlib.decode_us_pf, 1e6 / res_zlib.decode_us_pf, res_zlib.csum);
    ESP_LOGI(TAG, "  [2] Stream Mode  (zstd) : size=%7zu B | open=%6" PRId64 " us | 1st_frame=%6" PRId64 " us | decode=%7.1f us/f (%5.1f fps) | csum=0x%08" PRIx32,
             res_zstd.blob_sz, res_zstd.open_us, res_zstd.first_frame_us,
             res_zstd.decode_us_pf, 1e6 / res_zstd.decode_us_pf, res_zstd.csum);

    if (res_zlib.csum == res_zstd.csum) {
        ESP_LOGI(TAG, "PASS: Zstd stream mode pixels match standard zlib EFC 100%% (csum=0x%08" PRIx32 ")",
                 res_zstd.csum);
    } else {
        ESP_LOGE(TAG, "FAIL: checksum mismatch! zlib=0x%08" PRIx32 " vs zstd=0x%08" PRIx32,
                 res_zlib.csum, res_zstd.csum);
    }
}
