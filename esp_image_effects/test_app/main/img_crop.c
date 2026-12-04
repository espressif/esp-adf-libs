#include "img_crop.h"
#include "esp_imgfx_crop.h"
#include "rgb_image_gen.h"

#include <inttypes.h>
#include <stdlib.h>
#include <string.h>
#include "unity.h"
#include "esp_imgfx_crop.h"

void test_esp_imgfx_crop_open(void)
{
    esp_imgfx_crop_cfg_t cfg = {
        .in_res = {640, 480},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .cropped_res = {320, 240},
        .x_pos = 0,
        .y_pos = 0};
    esp_imgfx_crop_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_crop_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    esp_imgfx_crop_close(handle);
}

void test_esp_imgfx_crop_process()
{
    esp_imgfx_crop_cfg_t cfg = {
        .in_res = {100, 100},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .cropped_res = {50, 50},
        .x_pos = 25,
        .y_pos = 25};
    esp_imgfx_crop_handle_t handle;
    uint8_t *input_buf = NULL;
    uint8_t *output_buf = NULL;
    esp_imgfx_err_t ret = esp_imgfx_crop_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&input_buf, 128, 100 * 100 * 3));
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&output_buf, 128, 50 * 50 * 3));
    esp_imgfx_data_t in = {.data = input_buf, .data_len = 100 * 100 * 3};
    esp_imgfx_data_t out = {.data = output_buf, .data_len = 50 * 50 * 3};
    ret = esp_imgfx_crop_process(handle, &in, &out);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    esp_imgfx_crop_close(handle);
    free(input_buf);
    free(output_buf);
}

void test_esp_imgfx_crop_open_invalid_cfg()
{
    esp_imgfx_crop_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_crop_open(NULL, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);
}

void test_esp_imgfx_crop_open_not_supported_pixel_fmt()
{
    esp_imgfx_crop_cfg_t cfg = {
        .in_res = {100, 100},
        .in_pixel_fmt = (esp_imgfx_pixel_fmt_t)255,  // Invalid pixel format
        .cropped_res = {100, 100},
        .x_pos = 0,
        .y_pos = 0};
    esp_imgfx_crop_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_crop_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_NOT_SUPPORTED, ret);
}

void test_esp_imgfx_crop_get_cfg_invalid_handle()
{
    esp_imgfx_crop_cfg_t cfg;
    esp_imgfx_err_t ret = esp_imgfx_crop_get_cfg(NULL, &cfg);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);
}

void test_esp_imgfx_crop_get_cfg()
{
    esp_imgfx_crop_cfg_t cfg = {
        .in_res = {100, 100},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .cropped_res = {100, 100},
        .x_pos = 0,
        .y_pos = 0};
    esp_imgfx_crop_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_crop_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    ret = esp_imgfx_crop_get_cfg(handle, &cfg);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    esp_imgfx_crop_close(handle);
}

void test_esp_imgfx_crop_set_cfg_invalid_handle()
{
    esp_imgfx_crop_cfg_t cfg = {
        .in_res = {100, 100},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .cropped_res = {100, 100},
        .x_pos = 0,
        .y_pos = 0};
    esp_imgfx_err_t ret = esp_imgfx_crop_set_cfg(NULL, &cfg);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);
}

void test_esp_imgfx_crop_set_cfg()
{
    esp_imgfx_crop_cfg_t cfg = {
        .in_res = {100, 100},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .cropped_res = {100, 100},
        .x_pos = 0,
        .y_pos = 0};
    esp_imgfx_crop_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_crop_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    cfg.cropped_res.width = 50;
    ret = esp_imgfx_crop_set_cfg(handle, &cfg);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    esp_imgfx_crop_close(handle);
}

void test_esp_imgfx_crop_process_invalid_handle()
{
    esp_imgfx_data_t in = {.data = NULL, .data_len = 0};
    esp_imgfx_data_t out = {.data = NULL, .data_len = 0};
    esp_imgfx_err_t ret = esp_imgfx_crop_process(NULL, &in, &out);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);
}

void test_esp_imgfx_crop_process_insufficient_input_data()
{
    esp_imgfx_crop_cfg_t cfg = {
        .in_res = {100, 100},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .cropped_res = {100, 100},
        .x_pos = 0,
        .y_pos = 0};
    esp_imgfx_crop_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_crop_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    esp_imgfx_data_t in = {.data = NULL, .data_len = 0};
    esp_imgfx_data_t out = {.data = NULL, .data_len = 0};
    ret = esp_imgfx_crop_process(handle, &in, &out);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);
    esp_imgfx_crop_close(handle);
}

void test_esp_imgfx_crop_process_insufficient_output_buffer()
{
    esp_imgfx_crop_cfg_t cfg = {
        .in_res = {100, 100},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .cropped_res = {100, 100},
        .x_pos = 0,
        .y_pos = 0};
    esp_imgfx_crop_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_crop_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    esp_imgfx_data_t in = {.data = NULL, .data_len = 100 * 100 * 3};  // 100x100 RGB888
    esp_imgfx_data_t out = {.data = NULL, .data_len = 50 * 50 * 3};   // 50x50 RGB888
    ret = esp_imgfx_crop_process(handle, &in, &out);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);
    esp_imgfx_crop_close(handle);
}

void test_esp_imgfx_crop_close_invalid_handle()
{
    esp_imgfx_err_t ret = esp_imgfx_crop_close(NULL);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
}

void test_esp_imgfx_crop_close()
{
    esp_imgfx_crop_cfg_t cfg = {
        .in_res = {100, 100},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .cropped_res = {100, 100},
        .x_pos = 0,
        .y_pos = 0};
    esp_imgfx_crop_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_crop_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    ret = esp_imgfx_crop_close(handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
}

void print_crop_cfg(esp_imgfx_crop_cfg_t *cfg)
{
    printf("cfg.in_res.width: %d \n", cfg->in_res.width);
    printf("cfg.in_res.height: %d \n", cfg->in_res.height);
    printf("cfg.in_pixel_fmt: " ESP_IMGFX_FOURCC_FMT "\n", ESP_IMGFX_FOURCC_ARG(cfg->in_pixel_fmt));
    printf("cfg.cropped_res.width: %d \n", cfg->cropped_res.width);
    printf("cfg.cropped_res.height: %d \n", cfg->cropped_res.height);
    printf("cfg.x_pos: %d \n", cfg->x_pos);
    printf("cfg.y_pos: %d \n", cfg->y_pos);
}

void img_crop_process_gen_print(void)
{
    esp_imgfx_pixel_fmt_t fmts[] = {
        ESP_IMGFX_PIXEL_FMT_Y,
        ESP_IMGFX_PIXEL_FMT_RGB565_LE,
        ESP_IMGFX_PIXEL_FMT_BGR565_LE,
        ESP_IMGFX_PIXEL_FMT_RGB565_BE,
        ESP_IMGFX_PIXEL_FMT_BGR565_BE,
        ESP_IMGFX_PIXEL_FMT_RGB888,
        ESP_IMGFX_PIXEL_FMT_BGR888,
        ESP_IMGFX_PIXEL_FMT_YUYV,
        ESP_IMGFX_PIXEL_FMT_UYVY,
        ESP_IMGFX_PIXEL_FMT_YUV_PACKET,
        ESP_IMGFX_PIXEL_FMT_ARGB888,
        ESP_IMGFX_PIXEL_FMT_ABGR888,
    };
    for (size_t i = 0; i < sizeof(fmts) / sizeof(fmts[0]); i++) {
        esp_imgfx_crop_cfg_t cfg = {
            .in_res = {16, 8},
            .in_pixel_fmt = fmts[i],
            .cropped_res = {8, 4},
            .x_pos = 4,
            .y_pos = 2,
        };
        esp_imgfx_crop_handle_t handle = NULL;
        esp_imgfx_data_t in_image = {0};
        esp_imgfx_data_t out_image = {0};
        esp_imgfx_err_t ret = esp_imgfx_crop_open(&cfg, &handle);
        if (ret != ESP_IMGFX_ERR_OK) {
            printf("%s: crop_open failed for " ESP_IMGFX_FOURCC_FMT ": %d\n", __func__, ESP_IMGFX_FOURCC_ARG(cfg.in_pixel_fmt), ret);
            continue;
        }
        if (esp_imgfx_get_image_size(cfg.in_pixel_fmt, &cfg.in_res, &in_image.data_len) != ESP_IMGFX_ERR_OK
            || esp_imgfx_get_image_size(cfg.in_pixel_fmt, &cfg.cropped_res, &out_image.data_len) != ESP_IMGFX_ERR_OK) {
            printf("%s: get image size failed for " ESP_IMGFX_FOURCC_FMT "\n", __func__, ESP_IMGFX_FOURCC_ARG(cfg.in_pixel_fmt));
            goto _fmt_exit;
        }
        if (posix_memalign((void **)&in_image.data, 128, in_image.data_len) != 0
            || posix_memalign((void **)&out_image.data, 128, out_image.data_len) != 0) {
            printf("%s: alloc image failed for " ESP_IMGFX_FOURCC_FMT "\n", __func__, ESP_IMGFX_FOURCC_ARG(cfg.in_pixel_fmt));
            goto _fmt_exit;
        }
        memset(in_image.data, 0x5A, in_image.data_len);
        if (cfg.in_pixel_fmt == ESP_IMGFX_PIXEL_FMT_RGB888) {
            rgb888_color_blocks_gen(in_image.data, cfg.in_res.width, cfg.in_res.height);
            rgb888_terminal_print("Crop Input", in_image.data, cfg.in_res.width, cfg.in_res.height);
        }
        ret = esp_imgfx_crop_process(handle, &in_image, &out_image);
        if (ret != ESP_IMGFX_ERR_OK) {
            printf("%s: crop_process failed for " ESP_IMGFX_FOURCC_FMT ": %d\n", __func__, ESP_IMGFX_FOURCC_ARG(cfg.in_pixel_fmt), ret);
            goto _fmt_exit;
        }
        if (cfg.in_pixel_fmt == ESP_IMGFX_PIXEL_FMT_RGB888) {
            rgb888_terminal_print("Crop Output", out_image.data, cfg.cropped_res.width, cfg.cropped_res.height);
        } else {
            printf("Crop " ESP_IMGFX_FOURCC_FMT " ok, in_len=%" PRIu32 " out_len=%" PRIu32 " first=%02X %02X %02X %02X\n",
                   ESP_IMGFX_FOURCC_ARG(cfg.in_pixel_fmt), in_image.data_len, out_image.data_len,
                   out_image.data[0], out_image.data[1], out_image.data[2], out_image.data[3]);
        }
_fmt_exit:
        if (in_image.data) {
            free(in_image.data);
        }
        if (out_image.data) {
            free(out_image.data);
        }
        esp_imgfx_crop_close(handle);
    }
}

extern uint32_t pixel_fmt[15];
void img_crop_process()
{
    esp_imgfx_crop_cfg_t cfg = {
        .in_res.width = 1920,
        .in_res.height = 1080,
        .cropped_res.width = 5,
        .cropped_res.height = 4,
        .x_pos = 0,
        .y_pos = 0,
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
    };
    esp_imgfx_data_t out_image = {0};
    FILE *in_file = NULL;
    FILE *out_file = NULL;
    char filename[50];
    esp_imgfx_err_t ret = ESP_IMGFX_ERR_OK;
    int fret = 0;
    esp_imgfx_crop_handle_t handle = NULL;
    esp_imgfx_data_t in_image = {0};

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
    ret = esp_imgfx_crop_open(&cfg, &handle);
    if (ret != ESP_IMGFX_ERR_OK) {
        printf("%s:%d\n", __func__, __LINE__);
        goto __exit;
    }

    for (uint32_t in_fmt = 3; in_fmt <= 3; in_fmt++) {
        cfg.in_pixel_fmt = pixel_fmt[in_fmt];
        // sprintf(filename, "/sdcard/gradient_1920x1088_rgb565_le.bin");
        sprintf(filename, "/sdcard/c%ld_9_1.raw", in_fmt);
        printf("filename: %s\n", filename);
        in_file = fopen(filename, "rb");
        if (in_file == NULL) {
            printf("%s:%d\n", __func__, __LINE__);
            continue;
            // goto __exit;
        }
        esp_imgfx_get_image_size(cfg.in_pixel_fmt, &cfg.in_res, &in_image.data_len);
        fret = fread(in_image.data, 1, in_image.data_len, in_file);
        if (fret != in_image.data_len) {
            printf("%s:%d %d %ld\n", __func__, __LINE__, fret, in_image.data_len);
            goto __exit;
        }

        for (int w = cfg.in_res.width / 8; w <= cfg.in_res.width; w += (cfg.in_res.width / 8)) {
            for (int h = cfg.in_res.height / 8; h <= cfg.in_res.height; h += (cfg.in_res.height / 8)) {
                // cfg.in_res.width = width,
                // cfg.in_res.height = height,
                cfg.cropped_res.width = w;
                cfg.cropped_res.height = h;
                cfg.x_pos = 0;
                cfg.y_pos = 0;
                ret = esp_imgfx_crop_set_cfg(handle, &cfg);
                if (ret != ESP_IMGFX_ERR_OK) {
                    printf("%s:%d\n", __func__, __LINE__);
                    continue;
                    // goto __exit;
                }

                esp_imgfx_get_image_size(cfg.in_pixel_fmt, &cfg.cropped_res, &out_image.data_len);
                // print_crop_cfg(&cfg);
                float start = esp_timer_get_time() / 1000.0;
                ret = esp_imgfx_crop_process(handle, &in_image, &out_image);
                float stop = esp_timer_get_time() / 1000.0;
                float sum_enc = (stop - start);
                printf("width:%d height:%d infmt:%d crop width:%d crop height:%d time:%.4f fps:%.4f \n", cfg.in_res.width, cfg.in_res.height, cfg.in_pixel_fmt, cfg.cropped_res.width, cfg.cropped_res.height, sum_enc, 1000 / sum_enc);
                if (ret == ESP_IMGFX_ERR_OK) {
                    sprintf(filename, "/sdcard/res%dx%d_%d_%d_%d.raw", cfg.cropped_res.width, cfg.cropped_res.height, cfg.x_pos, cfg.y_pos, cfg.in_pixel_fmt);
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
    esp_imgfx_crop_close(handle);
}

void test_esp_imgfx_crop_formats_and_reconfig(void)
{
    static const esp_imgfx_pixel_fmt_t s_fmts[] = {
        ESP_IMGFX_PIXEL_FMT_Y,
        ESP_IMGFX_PIXEL_FMT_RGB565_LE,
        ESP_IMGFX_PIXEL_FMT_BGR565_LE,
        ESP_IMGFX_PIXEL_FMT_RGB565_BE,
        ESP_IMGFX_PIXEL_FMT_BGR565_BE,
        ESP_IMGFX_PIXEL_FMT_RGB888,
        ESP_IMGFX_PIXEL_FMT_BGR888,
        ESP_IMGFX_PIXEL_FMT_YUV_PACKET,
        ESP_IMGFX_PIXEL_FMT_YUYV,
        ESP_IMGFX_PIXEL_FMT_UYVY,
        ESP_IMGFX_PIXEL_FMT_ARGB888,
        ESP_IMGFX_PIXEL_FMT_ABGR888,
    };
    const esp_imgfx_resolution_t in_res = {38, 26};
    uint8_t *in_buf = NULL;
    uint8_t *out_buf = NULL;
    uint8_t *exp_buf = NULL;
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&in_buf, 128, 38 * 26 * 4));
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&out_buf, 128, 38 * 26 * 4));
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&exp_buf, 128, 38 * 26 * 4));

    bool all_ok = true;
    for (size_t i = 0; i < sizeof(s_fmts) / sizeof(s_fmts[0]) && all_ok; i++) {
        esp_imgfx_pixel_fmt_t fmt = s_fmts[i];
        uint16_t bpp = 0;
        uint32_t in_size = 0;
        uint32_t out_size = 0;
        if (esp_imgfx_get_bits_per_pixel(fmt, &bpp) != ESP_IMGFX_ERR_OK ||
            esp_imgfx_get_image_size(fmt, &in_res, &in_size) != ESP_IMGFX_ERR_OK) {
            all_ok = false;
            break;
        }
        uint32_t row_bytes = ((uint32_t)in_res.width * bpp) >> 3;
        for (int y = 0; y < in_res.height; y++) {
            for (uint32_t b = 0; b < row_bytes; b++) {
                in_buf[y * row_bytes + b] = (uint8_t)((y * 53u + b * 19u + 0x23u) & 0xFFu);
            }
        }

        esp_imgfx_crop_cfg_t cfg = {
            .in_res = in_res,
            .in_pixel_fmt = fmt,
            .cropped_res = {20, 13},
            .x_pos = 6,
            .y_pos = 5,
        };
        esp_imgfx_crop_handle_t h = NULL;
        if (esp_imgfx_crop_open(&cfg, &h) != ESP_IMGFX_ERR_OK ||
            esp_imgfx_get_image_size(fmt, &cfg.cropped_res, &out_size) != ESP_IMGFX_ERR_OK) {
            all_ok = false;
            break;
        }

        uint32_t crop_row_bytes = ((uint32_t)cfg.cropped_res.width * bpp) >> 3;
        uint32_t x_byte = ((uint32_t)cfg.x_pos * bpp) >> 3;
        for (int y = 0; y < cfg.cropped_res.height; y++) {
            memcpy(exp_buf + y * crop_row_bytes,
                   in_buf + (cfg.y_pos + y) * row_bytes + x_byte,
                   crop_row_bytes);
        }
        memset(out_buf, 0xCC, out_size);
        esp_imgfx_data_t in_d = {.data = in_buf, .data_len = in_size};
        esp_imgfx_data_t out_d = {.data = out_buf, .data_len = out_size};
        all_ok = (esp_imgfx_crop_process(h, &in_d, &out_d) == ESP_IMGFX_ERR_OK) && (memcmp(exp_buf, out_buf, out_size) == 0);

        if (all_ok) {
            cfg.x_pos = 0;
            cfg.y_pos = 0;
            cfg.cropped_res = in_res;
            out_d.data_len = in_size;
            memset(out_buf, 0, in_size);
            all_ok = (esp_imgfx_crop_set_cfg(h, &cfg) == ESP_IMGFX_ERR_OK) && (esp_imgfx_crop_process(h, &in_d, &out_d) == ESP_IMGFX_ERR_OK) && (memcmp(in_buf, out_buf, in_size) == 0);
        }
        esp_imgfx_crop_close(h);
    }

    free(in_buf);
    free(out_buf);
    free(exp_buf);
    TEST_ASSERT_TRUE(all_ok);
}

void test_esp_imgfx_crop_invalid_extra(void)
{
    esp_imgfx_crop_handle_t handle = NULL;
    esp_imgfx_crop_cfg_t cfg = {
        .in_res = {-32, 32},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .cropped_res = {16, 16},
        .x_pos = 0,
        .y_pos = 0,
    };
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_crop_open(&cfg, NULL));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_crop_open(&cfg, &handle));
    cfg.in_res = (esp_imgfx_resolution_t) {32, -32};
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_crop_open(&cfg, &handle));
    cfg.in_res = (esp_imgfx_resolution_t) {32, 32};
    cfg.cropped_res = (esp_imgfx_resolution_t) {-16, 16};
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_crop_open(&cfg, &handle));

    cfg.in_res = (esp_imgfx_resolution_t) {100, 100};
    cfg.cropped_res = (esp_imgfx_resolution_t) {60, 60};
    cfg.x_pos = 50;
    cfg.y_pos = 50;
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_crop_open(&cfg, &handle));

    cfg.cropped_res = (esp_imgfx_resolution_t) {50, 50};
    cfg.x_pos = 0;
    cfg.y_pos = 0;
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_crop_open(&cfg, &handle));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_crop_get_cfg(handle, NULL));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_crop_set_cfg(handle, NULL));

    uint8_t *in_buf = (uint8_t *)malloc(100 * 100 * 3);
    uint8_t *out_buf = (uint8_t *)malloc(50 * 50 * 3);
    TEST_ASSERT_NOT_NULL(in_buf);
    TEST_ASSERT_NOT_NULL(out_buf);
    esp_imgfx_data_t in_d = {.data = in_buf, .data_len = 100 * 100 * 3 - 1};
    esp_imgfx_data_t out_d = {.data = out_buf, .data_len = 50 * 50 * 3};
    esp_imgfx_err_t err_lack = esp_imgfx_crop_process(handle, &in_d, &out_d);

    in_d.data_len = 100 * 100 * 3;
    out_d.data_len = 50 * 50 * 3 - 1;
    esp_imgfx_err_t err_buf = esp_imgfx_crop_process(handle, &in_d, &out_d);

    free(in_buf);
    free(out_buf);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_crop_close(handle));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_DATA_LACK, err_lack);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_BUFF_NOT_ENOUGH, err_buf);
}
