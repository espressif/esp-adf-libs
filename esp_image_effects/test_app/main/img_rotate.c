#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "img_rotate.h"
#include "esp_imgfx_rotate.h"

void test_esp_imgfx_rotate_open(void)
{
    esp_imgfx_rotate_cfg_t cfg = {
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .in_res = {.width = 1920, .height = 1080},
        .degree = 90};
    esp_imgfx_rotate_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_rotate_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    esp_imgfx_rotate_close(handle);
}

void test_esp_imgfx_rotate_process(void)
{
    esp_imgfx_rotate_cfg_t cfg = {
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .in_res = {.width = 1920, .height = 1080},
        .degree = 90};
    esp_imgfx_rotate_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_rotate_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    // 初始化图像数据
    esp_imgfx_data_t in_image = {
        .data_len = 1920 * 1080 * 3};
    esp_imgfx_data_t out_image = {
        .data_len = 1920 * 1080 * 3};
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&in_image.data, 128, in_image.data_len));
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&out_image.data, 128, out_image.data_len));
    ret = esp_imgfx_rotate_process(handle, &in_image, &out_image);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);

    free(in_image.data);
    free(out_image.data);
    esp_imgfx_rotate_close(handle);
}

void test_esp_imgfx_rotate_open_invalid_pixel_format(void)
{
    esp_imgfx_rotate_cfg_t cfg = {
        .in_pixel_fmt = (esp_imgfx_pixel_fmt_t)999,  // Invalid pixel format
        .in_res = {.width = 1920, .height = 1080},
        .degree = 90};
    esp_imgfx_rotate_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_rotate_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_NOT_SUPPORTED, ret);
}

void test_esp_imgfx_rotate_open_invalid_resolution(void)
{
    esp_imgfx_rotate_cfg_t cfg = {
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .in_res = {.width = 0, .height = 0},  // Invalid resolution
        .degree = 90};
    esp_imgfx_rotate_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_rotate_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);
}

void test_esp_imgfx_rotate_process_invalid_handle(void)
{
    esp_imgfx_data_t in_image = {
        .data = (uint8_t *)malloc(1920 * 1080 * 3),  // RGB888 image
        .data_len = 1920 * 1080 * 3};
    esp_imgfx_data_t out_image = {
        .data = (uint8_t *)malloc(1080 * 1920 * 3),  // Rotated image
        .data_len = 1080 * 1920 * 3};

    esp_imgfx_err_t ret = esp_imgfx_rotate_process(NULL, &in_image, &out_image);  // Invalid handle
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);

    free(in_image.data);
    free(out_image.data);
}

void test_esp_imgfx_rotate_process_invalid_image_length(void)
{
    esp_imgfx_rotate_cfg_t cfg = {
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .in_res = {.width = 1920, .height = 1080},
        .degree = 90};
    esp_imgfx_rotate_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_rotate_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);

    esp_imgfx_data_t in_image = {
        .data = (uint8_t *)malloc(1920 * 1080 * 3),  // RGB888 image
        .data_len = 1920 * 1080 * 2                  // Invalid length
    };
    esp_imgfx_data_t out_image = {
        .data = (uint8_t *)malloc(1080 * 1920 * 3),  // Rotated image
        .data_len = 1080 * 1920 * 3};

    ret = esp_imgfx_rotate_process(handle, &in_image, &out_image);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_DATA_LACK, ret);

    free(in_image.data);
    free(out_image.data);
    esp_imgfx_rotate_close(handle);
}

void test_esp_imgfx_rotate_get_resolution(void)
{
    esp_imgfx_rotate_cfg_t cfg = {
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .in_res = {.width = 1920, .height = 1080},
        .degree = 90};
    esp_imgfx_rotate_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_rotate_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);

    esp_imgfx_resolution_t res;
    ret = esp_imgfx_rotate_get_rotated_resolution(handle, &res);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    TEST_ASSERT_EQUAL(1080, res.width);
    TEST_ASSERT_EQUAL(1920, res.height);

    esp_imgfx_rotate_close(handle);
}

void test_esp_imgfx_rotate_get_resolution_invalid_handle(void)
{
    esp_imgfx_resolution_t res;
    esp_imgfx_err_t ret = esp_imgfx_rotate_get_rotated_resolution(NULL, &res);  // Invalid handle
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);
}

void test_esp_imgfx_rotate_set_cfg(void)
{
    esp_imgfx_rotate_cfg_t cfg = {
        .in_res = {640, 480},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .degree = 90};
    esp_imgfx_rotate_handle_t handle;
    esp_imgfx_err_t err = esp_imgfx_rotate_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, err);

    esp_imgfx_rotate_cfg_t new_cfg = {
        .in_res = {800, 600},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB565_LE,
        .degree = 180};
    err = esp_imgfx_rotate_set_cfg(handle, &new_cfg);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, err);

    esp_imgfx_rotate_cfg_t cfg_out;
    err = esp_imgfx_rotate_get_cfg(handle, &cfg_out);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, err);
    TEST_ASSERT_EQUAL(new_cfg.in_res.width, cfg_out.in_res.width);
    TEST_ASSERT_EQUAL(new_cfg.in_res.height, cfg_out.in_res.height);
    TEST_ASSERT_EQUAL(new_cfg.in_pixel_fmt, cfg_out.in_pixel_fmt);
    TEST_ASSERT_EQUAL(new_cfg.degree, cfg_out.degree);

    esp_imgfx_rotate_close(handle);
}

void print_rotate_cfg(esp_imgfx_rotate_cfg_t *cfg)
{
    printf("cfg.in_res.width: %d \n", cfg->in_res.width);
    printf("cfg.in_res.height: %d \n", cfg->in_res.height);
    printf("cfg.in_pixel_fmt: %d \n", cfg->in_pixel_fmt);
    printf("cfg.degree: %d \n", cfg->degree);
}
extern uint32_t pixel_fmt[15];
void img_rotate_process()
{
    esp_imgfx_rotate_cfg_t cfg = {
        .in_res.width = 1920,
        .in_res.height = 1024,
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .degree = 90,
    };
    esp_imgfx_data_t out_image = {0};
    FILE *in_file = NULL;
    FILE *out_file = NULL;
    char filename[50];
    esp_imgfx_err_t ret = ESP_IMGFX_ERR_OK;
    int fret = 0;
    esp_imgfx_data_t in_image = {0};
    esp_imgfx_rotate_handle_t handle = NULL;
    esp_imgfx_get_image_size(cfg.in_pixel_fmt, &cfg.in_res, &in_image.data_len);
    int mret = posix_memalign((void **)&in_image.data, 128, in_image.data_len);
    if (mret != 0) {
        printf("%s:%d\n", __func__, __LINE__);
        goto __exit;
    }
    out_image.data_len = in_image.data_len;
    mret = posix_memalign((void **)&out_image.data, 128, out_image.data_len);
    if (mret != 0) {
        printf("%s:%d\n", __func__, __LINE__);
        goto __exit;
    }
    printf("in_image: %p out_image: %p\n", in_image.data, out_image.data);
    ret = esp_imgfx_rotate_open(&cfg, &handle);
    if (ret != ESP_IMGFX_ERR_OK) {
        printf("%s:%d\n", __func__, __LINE__);
        goto __exit;
    }
    for (int in_fmt = 3; in_fmt <= 3; in_fmt++) {
        cfg.in_pixel_fmt = pixel_fmt[in_fmt];
        // sprintf(filename, "/sdcard/gradient_1920x1088_rgb565_le.bin");
        sprintf(filename, "/sdcard/%d_9_1.raw", in_fmt);
        printf("filename: %s\n", filename);
        in_file = fopen(filename, "rb");
        if (in_file == NULL) {
            printf("%s:%d\n", __func__, __LINE__);
            continue;
        }
        esp_imgfx_get_image_size(cfg.in_pixel_fmt, &cfg.in_res, &in_image.data_len);
        fret = fread(in_image.data, 1, in_image.data_len, in_file);
        if (fret != in_image.data_len) {
            printf("%s:%d\n", __func__, __LINE__);
            goto __exit;
        }
        for (uint32_t degree = 0; degree <= 360; degree += 90) {
            // cfg.in_res.width = width,
            // cfg.in_res.height = height,

            cfg.degree = 180;  // degree;
            ret = esp_imgfx_rotate_set_cfg(handle, &cfg);
            if (ret != ESP_IMGFX_ERR_OK) {
                printf("%s:%d\n", __func__, __LINE__);
                continue;
                // goto __exit;
            }
            esp_imgfx_resolution_t res;
            esp_imgfx_rotate_get_rotated_resolution(handle, &res);
            printf("rotate res: %d %d  ", res.width, res.height);
            esp_imgfx_get_image_size(cfg.in_pixel_fmt, &res, &out_image.data_len);
            // print_rotate_cfg(&cfg);
            float start = esp_timer_get_time() / 1000.0;
            ret = esp_imgfx_rotate_process(handle, &in_image, &out_image);
            float stop = esp_timer_get_time() / 1000.0;
            float sum_enc = (stop - start);
            printf("width:%d height:%d infmt:%d degree:%d time:%.4f fps:%.4f \n", cfg.in_res.width, cfg.in_res.height, cfg.in_pixel_fmt, cfg.degree, sum_enc, 1000 / sum_enc);
            int *tmp = (int *)out_image.data;
            printf("%d %d %d %d\n", tmp[0], tmp[1], tmp[2], tmp[3]);
            if (ret == ESP_IMGFX_ERR_OK) {
                sprintf(filename, "/sdcard/cr%ld_%d.raw", degree, cfg.in_pixel_fmt);
                out_file = fopen(filename, "wb");
                if (out_file == NULL) {
                    perror("out file name:");
                    printf("%s: file name %s %d\n", __func__, filename, __LINE__);
                    goto __exit;
                }
                fret = fwrite(out_image.data, 1, out_image.data_len, out_file);
                if (fret != out_image.data_len) {
                    printf("%s:%d\n", __func__, __LINE__);
                    goto __exit;
                }
                fclose(out_file);
                out_file = NULL;
            }
        }
        fclose(in_file);
        in_file = NULL;
    }

__exit:
    if (in_image.data) {
        free(in_image.data);
    }
    if (out_image.data) {
        free(out_image.data);
    }
    if (in_file) {
        fclose(in_file);
    }
    if (out_file) {
        fclose(out_file);
    }
    esp_imgfx_rotate_close(handle);
}

#define ROT_PI  3.1415926535897932384626433832795

static void rotate_verify_90_multiples(esp_imgfx_pixel_fmt_t fmt, int w, int h, uint16_t degree)
{
    uint16_t bpp = 0;
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_get_bits_per_pixel(fmt, &bpp));
    int pbytes = bpp >> 3;
    int exp_w = (degree % 180 == 90) ? h : w;
    int exp_h = (degree % 180 == 90) ? w : h;
    uint32_t in_sz = (uint32_t)(w * h * pbytes);
    uint32_t out_sz = (uint32_t)(exp_w * exp_h * pbytes);

    uint8_t *in_buf = NULL;
    uint8_t *out_buf = NULL;
    uint8_t *exp_buf = NULL;
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&in_buf, 128, in_sz));
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&out_buf, 128, out_sz));
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&exp_buf, 128, out_sz));

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            for (int b = 0; b < pbytes; b++) {
                in_buf[(y * w + x) * pbytes + b] = (uint8_t)((x * 31 + y * 59 + b * 97 + 13) & 0xFF);
            }
        }
    }
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int ox = x;
            int oy = y;
            switch (degree % 360) {
                case 90:
                    ox = h - 1 - y;
                    oy = x;
                    break;
                case 180:
                    ox = w - 1 - x;
                    oy = h - 1 - y;
                    break;
                case 270:
                    ox = y;
                    oy = w - 1 - x;
                    break;
                default:
                    break;
            }
            memcpy(exp_buf + (oy * exp_w + ox) * pbytes,
                   in_buf + (y * w + x) * pbytes,
                   (size_t)pbytes);
        }
    }

    esp_imgfx_rotate_cfg_t cfg = {
        .in_res = {.width = (int16_t)w, .height = (int16_t)h},
        .in_pixel_fmt = fmt,
        .degree = degree,
    };
    esp_imgfx_rotate_handle_t handle = NULL;
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_rotate_open(&cfg, &handle));

    esp_imgfx_resolution_t got_res = {0};
    esp_imgfx_err_t res_err = esp_imgfx_rotate_get_rotated_resolution(handle, &got_res);

    memset(out_buf, 0xA5, out_sz);
    esp_imgfx_data_t in_d = {.data = in_buf, .data_len = in_sz};
    esp_imgfx_data_t out_d = {.data = out_buf, .data_len = out_sz};
    esp_imgfx_err_t proc_err = esp_imgfx_rotate_process(handle, &in_d, &out_d);
    bool match = (memcmp(exp_buf, out_buf, out_sz) == 0);

    esp_imgfx_err_t close_err = esp_imgfx_rotate_close(handle);
    free(in_buf);
    free(out_buf);
    free(exp_buf);

    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, res_err);
    TEST_ASSERT_EQUAL_INT16(exp_w, got_res.width);
    TEST_ASSERT_EQUAL_INT16(exp_h, got_res.height);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, proc_err);
    TEST_ASSERT_TRUE(match);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, close_err);
}

static void rotate_verify_arbitrary_angle(esp_imgfx_pixel_fmt_t fmt, int w, int h, uint16_t degree)
{
    uint16_t bpp = 0;
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_get_bits_per_pixel(fmt, &bpp));
    int pbytes = bpp >> 3;

    double rad = (double)degree * (ROT_PI / 180.0);
    float c = (float)cos(rad);
    float s = (float)sin(rad);
    int exp_w = (int)round(fabs((float)h * s) + fabs((float)w * c));
    int exp_h = (int)round(fabs((float)w * s) + fabs((float)h * c));

    uint32_t in_sz = (uint32_t)(w * h * pbytes);
    uint32_t out_sz = (uint32_t)(exp_w * exp_h * pbytes);
    uint8_t *in_buf = NULL;
    uint8_t *out_buf = NULL;
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&in_buf, 128, in_sz));
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&out_buf, 128, out_sz));

    uint8_t pix[4] = {0x24, 0x68, 0xAC, 0xDF};
    for (int i = 0; i < w * h; i++) {
        memcpy(in_buf + i * pbytes, pix, (size_t)pbytes);
    }
    memset(out_buf, 0x5A, out_sz);

    esp_imgfx_rotate_cfg_t cfg = {
        .in_res = {.width = (int16_t)w, .height = (int16_t)h},
        .in_pixel_fmt = fmt,
        .degree = degree,
    };
    esp_imgfx_rotate_handle_t handle = NULL;
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_rotate_open(&cfg, &handle));
    esp_imgfx_resolution_t got_res = {0};
    esp_imgfx_err_t res_err = esp_imgfx_rotate_get_rotated_resolution(handle, &got_res);

    esp_imgfx_data_t in_d = {.data = in_buf, .data_len = in_sz};
    esp_imgfx_data_t out_d = {.data = out_buf, .data_len = out_sz};
    esp_imgfx_err_t proc_err = esp_imgfx_rotate_process(handle, &in_d, &out_d);

    uint8_t bg[4] = {0x5A, 0x5A, 0x5A, 0x5A};
    int painted_pixels = 0;
    bool valid_values = true;
    for (int i = 0; i < exp_w * exp_h; i++) {
        const uint8_t *p = out_buf + i * pbytes;
        if (memcmp(p, pix, (size_t)pbytes) == 0) {
            painted_pixels++;
        } else if (memcmp(p, bg, (size_t)pbytes) != 0) {
            valid_values = false;
            break;
        }
    }
    int center_idx = (exp_h / 2) * exp_w + (exp_w / 2);
    bool center_painted = (memcmp(out_buf + center_idx * pbytes, pix, (size_t)pbytes) == 0);
    bool corner_bg = (degree % 90 == 0) || (memcmp(out_buf, bg, (size_t)pbytes) == 0);

    esp_imgfx_err_t close_err = esp_imgfx_rotate_close(handle);
    free(in_buf);
    free(out_buf);

    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, res_err);
    TEST_ASSERT_EQUAL_INT16(exp_w, got_res.width);
    TEST_ASSERT_EQUAL_INT16(exp_h, got_res.height);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, proc_err);
    TEST_ASSERT_TRUE(valid_values);
    TEST_ASSERT_TRUE(center_painted);
    TEST_ASSERT_TRUE(corner_bg);
    TEST_ASSERT_GREATER_OR_EQUAL_INT(w * h, painted_pixels);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, close_err);
}

void test_esp_imgfx_rotate_formats_and_angles(void)
{
    static const esp_imgfx_pixel_fmt_t s_fmts_16bpp[] = {
        ESP_IMGFX_PIXEL_FMT_RGB565_LE,
        ESP_IMGFX_PIXEL_FMT_BGR565_LE,
        ESP_IMGFX_PIXEL_FMT_RGB565_BE,
        ESP_IMGFX_PIXEL_FMT_BGR565_BE,
    };
    static const esp_imgfx_pixel_fmt_t s_fmts_high_bpp[] = {
        ESP_IMGFX_PIXEL_FMT_RGB888,
        ESP_IMGFX_PIXEL_FMT_BGR888,
        ESP_IMGFX_PIXEL_FMT_YUV_PACKET,
        ESP_IMGFX_PIXEL_FMT_ARGB888,
        ESP_IMGFX_PIXEL_FMT_ABGR888,
    };
    static const uint16_t s_degrees[] = {0, 90, 180, 270, 360};

    for (size_t i = 0; i < sizeof(s_fmts_16bpp) / sizeof(s_fmts_16bpp[0]); i++) {
        for (size_t d = 0; d < sizeof(s_degrees) / sizeof(s_degrees[0]); d++) {
            rotate_verify_90_multiples(s_fmts_16bpp[i], 128, 64, s_degrees[d]);
        }
    }
    for (size_t i = 0; i < sizeof(s_fmts_high_bpp) / sizeof(s_fmts_high_bpp[0]); i++) {
        for (size_t d = 0; d < sizeof(s_degrees) / sizeof(s_degrees[0]); d++) {
            rotate_verify_90_multiples(s_fmts_high_bpp[i], 32, 16, s_degrees[d]);
        }
    }
    for (size_t d = 0; d < sizeof(s_degrees) / sizeof(s_degrees[0]); d++) {
        rotate_verify_90_multiples(ESP_IMGFX_PIXEL_FMT_RGB565_LE, 40, 24, s_degrees[d]);
        rotate_verify_90_multiples(ESP_IMGFX_PIXEL_FMT_BGR565_BE, 40, 24, s_degrees[d]);
    }
    rotate_verify_arbitrary_angle(ESP_IMGFX_PIXEL_FMT_RGB888, 37, 23, 90);
    rotate_verify_arbitrary_angle(ESP_IMGFX_PIXEL_FMT_RGB565_LE, 48, 32, 45);
    rotate_verify_arbitrary_angle(ESP_IMGFX_PIXEL_FMT_ARGB888, 32, 24, 30);

    esp_imgfx_rotate_cfg_t cfg = {
        .in_res = {40, 24},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .degree = 45,
    };
    esp_imgfx_rotate_handle_t h = NULL;
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_rotate_open(&cfg, &h));
    cfg = (esp_imgfx_rotate_cfg_t) {
        .in_res = {128, 64},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB565_LE,
        .degree = 90,
    };
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_rotate_set_cfg(h, &cfg));
    uint32_t sz = 128 * 64 * 2;
    uint8_t *in_b = NULL;
    uint8_t *out_b = NULL;
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&in_b, 128, sz));
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&out_b, 128, sz));
    memset(in_b, 0x3C, sz);
    memset(out_b, 0x00, sz);
    esp_imgfx_data_t in_d = {.data = in_b, .data_len = sz};
    esp_imgfx_data_t out_d = {.data = out_b, .data_len = sz};
    esp_imgfx_err_t proc_err = esp_imgfx_rotate_process(h, &in_d, &out_d);
    bool match = (memcmp(in_b, out_b, sz) == 0);
    esp_imgfx_err_t close_err = esp_imgfx_rotate_close(h);
    free(in_b);
    free(out_b);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, proc_err);
    TEST_ASSERT_TRUE(match);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, close_err);
}

void test_esp_imgfx_rotate_invalid_extra(void)
{
    esp_imgfx_rotate_handle_t h = NULL;
    esp_imgfx_rotate_cfg_t cfg = {
        .in_res = {-32, 32},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .degree = 90,
    };
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_rotate_open(NULL, &h));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_rotate_open(&cfg, NULL));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_rotate_open(&cfg, &h));
    cfg.in_res = (esp_imgfx_resolution_t) {32, -32};
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_rotate_open(&cfg, &h));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_rotate_close(NULL));

    cfg.in_res = (esp_imgfx_resolution_t) {32, 16};
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_rotate_open(&cfg, &h));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_rotate_get_cfg(NULL, &cfg));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_rotate_get_cfg(h, NULL));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_rotate_set_cfg(NULL, &cfg));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_rotate_set_cfg(h, NULL));

    uint8_t *in_buf = (uint8_t *)malloc(32 * 16 * 3);
    uint8_t *out_buf = (uint8_t *)malloc(16 * 32 * 3);
    TEST_ASSERT_NOT_NULL(in_buf);
    TEST_ASSERT_NOT_NULL(out_buf);
    esp_imgfx_data_t in_d = {.data = in_buf, .data_len = 32 * 16 * 3};
    esp_imgfx_data_t out_d = {.data = out_buf, .data_len = 16 * 32 * 3 - 1};
    esp_imgfx_err_t err = esp_imgfx_rotate_process(h, &in_d, &out_d);
    free(in_buf);
    free(out_buf);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_rotate_close(h));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_BUFF_NOT_ENOUGH, err);
}
