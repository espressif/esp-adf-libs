// Copyright 2026 Espressif Systems (Shanghai) CO., LTD.
// All rights reserved.

#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "unity.h"
#include "esp_heap_caps.h"
#include "esp_imgfx_scale.h"

static void pack422(uint8_t *p, int uyvy, int y0, int y1, int u, int v)
{
    if (uyvy) {
        p[0] = u;
        p[1] = y0;
        p[2] = v;
        p[3] = y1;
    } else {
        p[0] = y0;
        p[1] = u;
        p[2] = y1;
        p[3] = v;
    }
}
static int clamp_coord(int i, int n)
{
    return i < 0 ? 0 : i >= n ? n - 1 : i;
}
static int src_y(int x, int y)
{
    return 16 + 7 * x + 13 * y;
}
static int src_u(int pair, int y)
{
    return 45 + 15 * pair + 11 * y;
}
static int src_v(int pair, int y)
{
    return 120 + 12 * pair + 9 * y;
}
static float interp(float a, float b, float t)
{
    return a + (b - a) * t;
}
static void ref_bilinear(int w, int h, int ow, int oh, int x, int y, int *l, int *u, int *v)
{
    float xx = (float)x * w / ow, yy = (float)y * h / oh;
    int x0 = (int)xx, y0 = (int)yy;
    if (x0 >= w - 1) {
        x0 = w - 2;
        xx = x0 + 1;
    }
    if (y0 >= h - 1) {
        y0 = h - 2;
        yy = y0 + 1;
    }
    float fx = xx - x0, fy = yy - y0;
    int p = x0 / 2, p1 = (x0 + 1) / 2;
    *l = (int)interp(interp(src_y(x0, y0), src_y(x0 + 1, y0), fx), interp(src_y(x0, y0 + 1), src_y(x0 + 1, y0 + 1), fx),
                     fy);
    *u = (int)interp(interp(src_u(p, y0), src_u(p1, y0), fx), interp(src_u(p, y0 + 1), src_u(p1, y0 + 1), fx), fy);
    *v = (int)interp(interp(src_v(p, y0), src_v(p1, y0), fx), interp(src_v(p, y0 + 1), src_v(p1, y0 + 1), fx), fy);
}
static void ref_down(int w, int h, int ow, int oh, int x, int y, int *l, int *u, int *v)
{
    int sx = clamp_coord((int)roundf((float)x * w / ow), w), sy = clamp_coord((int)roundf((float)y * h / oh), h);
    *l = sx == w - 1 ? src_y(sx, sy) : (src_y(sx, sy) + src_y(sx + 1, sy)) / 2;
    int p = sx / 2;
    *u = src_u(p, sy);
    *v = src_v(p, sy);
    if ((sx & 1) && p + 1 < w / 2) {
        *u = (*u + src_u(p + 1, sy)) / 2;
        *v = (*v + src_v(p + 1, sy)) / 2;
    }
}
TEST_CASE("release_yuv422_reference", "[imgfx][release]")
{
    const int shapes[][4] = {{6, 3, 10, 5}, {8, 5, 6, 3}, {8, 5, 8, 3},  {8, 3, 6, 3},
                             {8, 5, 2, 1},  {2, 3, 8, 7}, {10, 7, 8, 5}, {6, 4, 4, 3}};
    int cases = 0, max_delta = 0;
    for (int uyvy = 0; uyvy < 2; uyvy++)
        for (int filter = 0; filter < 2; filter++)
            for (int k = 0; k < sizeof(shapes) / sizeof(shapes[0]); k++) {
                int w = shapes[k][0], h = shapes[k][1], ow = shapes[k][2], oh = shapes[k][3];
                if (filter == ESP_IMGFX_SCALE_FILTER_TYPE_DOWN_RESAMPLE && (ow > w || oh > h))
                    continue;
                uint8_t *src = malloc(w * h * 2), *dst = malloc(ow * oh * 2 + 16);
                TEST_ASSERT_NOT_NULL(src);
                TEST_ASSERT_NOT_NULL(dst);
                for (int y = 0; y < h; y++)
                    for (int x = 0; x < w; x += 2)
                        pack422(src + (y * w + x) * 2, uyvy, src_y(x, y), src_y(x + 1, y), src_u(x / 2, y),
                                src_v(x / 2, y));
                memset(dst, 0xA5, ow * oh * 2 + 16);
                esp_imgfx_scale_cfg_t c = {.in_res = {w, h},
                                           .scale_res = {ow, oh},
                                           .in_pixel_fmt = uyvy ? ESP_IMGFX_PIXEL_FMT_UYVY : ESP_IMGFX_PIXEL_FMT_YUYV,
                                           .filter_type = filter};
                esp_imgfx_scale_handle_t handle = NULL;
                TEST_ASSERT_EQUAL(0, esp_imgfx_scale_open(&c, &handle));
                esp_imgfx_data_t in = {.data = src, .data_len = w * h * 2},
                                 out = {.data = dst, .data_len = ow * oh * 2};
                TEST_ASSERT_EQUAL(0, esp_imgfx_scale_process(handle, &in, &out));
                for (int y = 0; y < oh; y++)
                    for (int x = 0; x < ow; x += 2) {
                        int l0, l1, u0, u1, v0, v1;
                        uint8_t r[4];
                        if (filter == ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR) {
                            ref_bilinear(w, h, ow, oh, x, y, &l0, &u0, &v0);
                            ref_bilinear(w, h, ow, oh, x + 1, y, &l1, &u1, &v1);
                        } else {
                            ref_down(w, h, ow, oh, x, y, &l0, &u0, &v0);
                            ref_down(w, h, ow, oh, x + 1, y, &l1, &u1, &v1);
                        }
                        pack422(r, uyvy, l0, l1, (u0 + u1) / 2, (v0 + v1) / 2);
                        for (int i = 0; i < 4; i++) {
                            int d = abs(r[i] - dst[(y * ow + x) * 2 + i]);
                            if (d > max_delta)
                                max_delta = d;
                            TEST_ASSERT_TRUE(d <= (filter == ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR ? 1 : 0));
                        }
                    }
                for (int i = 0; i < 16; i++)
                    TEST_ASSERT_EQUAL_HEX8(0xA5, dst[ow * oh * 2 + i]);
                c.scale_res.width = (filter == ESP_IMGFX_SCALE_FILTER_TYPE_DOWN_RESAMPLE && ow == w) ? ow - 1 : ow + 1;
                TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_scale_set_cfg(handle, &c));
                c.scale_res.width = ow;
                c.in_res.width = w | 1;
                TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_scale_set_cfg(handle, &c));
                esp_imgfx_scale_close(handle);
                free(src);
                free(dst);
                cases++;
            }
    printf("YUV422 reference: %d configs, max byte delta=%d, guards intact\n", cases, max_delta);
}
TEST_CASE("release_scale_large_index", "[imgfx][release]")
{
    const int w = 30000, h = 2, ow = 4, oh = 2;
    if (heap_caps_get_largest_free_block(MALLOC_CAP_8BIT) < w * h * 4) {
        TEST_IGNORE_MESSAGE("Large-width test requires a contiguous 240 KB image buffer");
    }
    uint8_t *src = malloc(w * h * 4), outbuf[ow * oh * 4];
    TEST_ASSERT_NOT_NULL(src);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            uint8_t *p = src + (y * w + x) * 4;
            p[0] = 255;
            p[1] = x / 256;
            p[2] = x % 256;
            p[3] = 50 + y * 50;
        }
    esp_imgfx_scale_cfg_t c = {.in_res = {w, h},
                               .scale_res = {ow, oh},
                               .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_ARGB888,
                               .filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR};
    esp_imgfx_scale_handle_t hd = NULL;
    esp_imgfx_data_t in = {.data = src, .data_len = w * h * 4}, out = {.data = outbuf, .data_len = sizeof(outbuf)};
    TEST_ASSERT_EQUAL(0, esp_imgfx_scale_open(&c, &hd));
    for (int f = 0; f < 2; f++) {
        c.filter_type = f;
        TEST_ASSERT_EQUAL(0, esp_imgfx_scale_set_cfg(hd, &c));
        TEST_ASSERT_EQUAL(0, esp_imgfx_scale_process(hd, &in, &out));
        for (int y = 0; y < h; y++)
            for (int x = 0; x < ow; x++)
                TEST_ASSERT_EQUAL_MEMORY(src + (y * w + x * (w / ow)) * 4, outbuf + (y * ow + x) * 4, 4);
    }
    esp_imgfx_scale_close(hd);
    free(src);
    printf("wide input: 30000x2 ARGB888, highest sample offset 90000; both filters OK\n");
}
/* Inject a normal API failure only while the bypass config is being validated. */
static int fail_size_call;
static int injected_calls;
esp_imgfx_err_t __real_esp_imgfx_get_image_size(esp_imgfx_pixel_fmt_t fmt, const esp_imgfx_resolution_t *res,
                                                uint32_t *size);
esp_imgfx_err_t __wrap_esp_imgfx_get_image_size(esp_imgfx_pixel_fmt_t fmt, const esp_imgfx_resolution_t *res,
                                                uint32_t *size)
{
    if (fail_size_call > 0 && --fail_size_call == 0) {
        injected_calls++;
        return ESP_IMGFX_ERR_INVALID_PARAMETER;
    }
    return __real_esp_imgfx_get_image_size(fmt, res, size);
}
TEST_CASE("release_scale_bypass_rollback", "[imgfx][release]")
{
    uint8_t src[8 * 6 * 2], dst[8 * 6 * 2], ref[4 * 3 * 2];
    for (int i = 0; i < sizeof(src); i++)
        src[i] = i * 3 + 11;
    esp_imgfx_scale_cfg_t c = {.in_res = {8, 6},
                               .scale_res = {4, 3},
                               .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_YUYV,
                               .filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR},
                          bad, got;
    esp_imgfx_scale_handle_t hd = NULL;
    esp_imgfx_data_t in = {.data = src, .data_len = sizeof(src)}, out = {.data = dst, .data_len = sizeof(ref)};
    TEST_ASSERT_EQUAL(0, esp_imgfx_scale_open(&c, &hd));
    TEST_ASSERT_EQUAL(0, esp_imgfx_scale_process(hd, &in, &out));
    memcpy(ref, dst, sizeof(ref));
    for (int i = 0; i < 3; i++) {
        bad = c;
        bad.scale_res = bad.in_res;
        if (i == 0)
            bad.in_res.width = bad.scale_res.width = 7;
        else if (i == 1)
            bad.in_res.height = bad.scale_res.height = 0;
        else
            bad.filter_type = 99;
        TEST_ASSERT_NOT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_scale_set_cfg(hd, &bad));
        TEST_ASSERT_EQUAL(0, esp_imgfx_scale_get_cfg(hd, &got));
        TEST_ASSERT_EQUAL(c.in_res.width, got.in_res.width);
        TEST_ASSERT_EQUAL(c.in_res.height, got.in_res.height);
        TEST_ASSERT_EQUAL(c.scale_res.width, got.scale_res.width);
        TEST_ASSERT_EQUAL(c.scale_res.height, got.scale_res.height);
        TEST_ASSERT_EQUAL(c.filter_type, got.filter_type);
        TEST_ASSERT_EQUAL(c.in_pixel_fmt, got.in_pixel_fmt);
        TEST_ASSERT_EQUAL(0, esp_imgfx_scale_process(hd, &in, &out));
        TEST_ASSERT_EQUAL_MEMORY(ref, dst, sizeof(ref));
    }
    bad = c;
    bad.scale_res = bad.in_res;
    for (int i = 1; i <= 2; i++) {
        fail_size_call = i;
        injected_calls = 0;
        esp_imgfx_err_t err = esp_imgfx_scale_set_cfg(hd, &bad);
        fail_size_call = 0;
        TEST_ASSERT_EQUAL(1, injected_calls);
        TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, err);
        TEST_ASSERT_EQUAL(0, esp_imgfx_scale_get_cfg(hd, &got));
        TEST_ASSERT_EQUAL(c.scale_res.width, got.scale_res.width);
        TEST_ASSERT_EQUAL(c.scale_res.height, got.scale_res.height);
        TEST_ASSERT_EQUAL(0, esp_imgfx_scale_process(hd, &in, &out));
        TEST_ASSERT_EQUAL_MEMORY(ref, dst, sizeof(ref));
    }
    TEST_ASSERT_EQUAL(0, esp_imgfx_scale_set_cfg(hd, &bad));
    out.data_len = sizeof(dst);
    TEST_ASSERT_EQUAL(0, esp_imgfx_scale_process(hd, &in, &out));
    TEST_ASSERT_EQUAL_MEMORY(src, dst, sizeof(src));
    TEST_ASSERT_EQUAL(0, esp_imgfx_scale_set_cfg(hd, &c));
    out.data_len = sizeof(ref);
    TEST_ASSERT_EQUAL(0, esp_imgfx_scale_process(hd, &in, &out));
    TEST_ASSERT_EQUAL_MEMORY(ref, dst, sizeof(ref));
    esp_imgfx_scale_close(hd);
    printf("bypass: 3 rejected cfgs + 2 injected size failures retain prior output; valid bypass and return-to-scale "
           "OK\n");
}
