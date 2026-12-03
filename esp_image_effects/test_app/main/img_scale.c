#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "img_scale.h"
#include "esp_imgfx_scale.h"

void test_esp_imgfx_scale_open(void)
{
    esp_imgfx_scale_cfg_t cfg = {
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .in_res = {640, 480},
        .scale_res = {320, 240},
        .filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR};
    esp_imgfx_scale_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_scale_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    esp_imgfx_scale_close(handle);
}

void test_esp_imgfx_scale_process(void)
{
    // 初始化缩放配置
    esp_imgfx_scale_cfg_t cfg = {
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .in_res = {640, 480},
        .scale_res = {320, 240},
        .filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR};
    esp_imgfx_scale_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_scale_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    // 初始化图像数据
    esp_imgfx_data_t in_image = {
        .data_len = 640 * 480 * 3};
    esp_imgfx_data_t out_image = {
        .data_len = 320 * 240 * 3};
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&in_image.data, 128, in_image.data_len));
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&out_image.data, 128, out_image.data_len));
    // 初始化输入图像数据
    ret = esp_imgfx_scale_process(handle, &in_image, &out_image);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    free(in_image.data);
    free(out_image.data);
    // 关闭缩放句柄
    esp_imgfx_scale_close(handle);
}

void test_esp_imgfx_scale_open_yuv422_odd_output_res(void)
{
    esp_imgfx_scale_cfg_t cfg = {
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_YUYV,
        .in_res = {640, 480},
        .scale_res = {321, 241},
        .filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR
    };
    esp_imgfx_scale_handle_t handle = NULL;
    esp_imgfx_err_t ret = esp_imgfx_scale_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);

    cfg.in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_UYVY;
    ret = esp_imgfx_scale_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);
}

void test_esp_imgfx_scale_close(void)
{
    esp_imgfx_scale_cfg_t cfg = {
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .in_res = {640, 480},
        .scale_res = {320, 240},
        .filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR};
    esp_imgfx_scale_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_scale_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    ret = esp_imgfx_scale_close(handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
}

void test_esp_imgfx_scale_get_cfg(void)
{
    esp_imgfx_scale_cfg_t cfg = {
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .in_res = {640, 480},
        .scale_res = {320, 240},
        .filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR};
    esp_imgfx_scale_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_scale_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    esp_imgfx_scale_cfg_t cfg_out;
    ret = esp_imgfx_scale_get_cfg(handle, &cfg_out);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    TEST_ASSERT_EQUAL(cfg.in_pixel_fmt, cfg_out.in_pixel_fmt);
    TEST_ASSERT_EQUAL(cfg.in_res.width, cfg_out.in_res.width);
    TEST_ASSERT_EQUAL(cfg.in_res.height, cfg_out.in_res.height);
    TEST_ASSERT_EQUAL(cfg.scale_res.width, cfg_out.scale_res.width);
    TEST_ASSERT_EQUAL(cfg.scale_res.height, cfg_out.scale_res.height);
    TEST_ASSERT_EQUAL(cfg.filter_type, cfg_out.filter_type);
    esp_imgfx_scale_close(handle);
}

void test_esp_imgfx_scale_set_cfg(void)
{
    esp_imgfx_scale_cfg_t cfg = {
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .in_res = {640, 480},
        .scale_res = {320, 240},
        .filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR};
    esp_imgfx_scale_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_scale_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    esp_imgfx_scale_cfg_t new_cfg = {
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .in_res = {640, 480},
        .scale_res = {640, 480},
        .filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR};

    ret = esp_imgfx_scale_set_cfg(handle, &new_cfg);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    esp_imgfx_scale_cfg_t cfg_out;
    ret = esp_imgfx_scale_get_cfg(handle, &cfg_out);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    TEST_ASSERT_EQUAL(new_cfg.in_pixel_fmt, cfg_out.in_pixel_fmt);
    TEST_ASSERT_EQUAL(new_cfg.in_res.width, cfg_out.in_res.width);
    TEST_ASSERT_EQUAL(new_cfg.in_res.height, cfg_out.in_res.height);
    TEST_ASSERT_EQUAL(new_cfg.scale_res.width, cfg_out.scale_res.width);
    TEST_ASSERT_EQUAL(new_cfg.scale_res.height, cfg_out.scale_res.height);
    TEST_ASSERT_EQUAL(new_cfg.filter_type, cfg_out.filter_type);
    esp_imgfx_scale_close(handle);
}
void test_esp_imgfx_scale_open_with_invalid_config(void)
{
    esp_imgfx_scale_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_scale_open(NULL, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);
}

void test_esp_imgfx_scale_process_with_invalid_handle(void)
{
    esp_imgfx_scale_cfg_t cfg = {
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .in_res = {640, 480},
        .scale_res = {320, 240},
        .filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR};
    esp_imgfx_scale_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_scale_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    esp_imgfx_data_t in_image = {
        .data = (uint8_t *)malloc(640 * 480 * 3),
        .data_len = 640 * 480 * 3};
    esp_imgfx_data_t out_image = {
        .data = (uint8_t *)malloc(320 * 240 * 3),
        .data_len = 320 * 240 * 3};
    ret = esp_imgfx_scale_process(NULL, &in_image, &out_image);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);
    free(in_image.data);
    free(out_image.data);
    esp_imgfx_scale_close(handle);
}

void test_esp_imgfx_scale_process_with_invalid_input_image(void)
{
    esp_imgfx_scale_cfg_t cfg = {
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .in_res = {640, 480},
        .scale_res = {320, 240},
        .filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR};
    esp_imgfx_scale_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_scale_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    esp_imgfx_data_t in_image = {
        .data = NULL,
        .data_len = 640 * 480 * 3};
    esp_imgfx_data_t out_image = {
        .data = (uint8_t *)malloc(320 * 240 * 3),
        .data_len = 320 * 240 * 3};
    ret = esp_imgfx_scale_process(handle, &in_image, &out_image);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);
    free(out_image.data);
    esp_imgfx_scale_close(handle);
}

void test_esp_imgfx_scale_process_with_invalid_output_image(void)
{
    esp_imgfx_scale_cfg_t cfg = {
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .in_res = {640, 480},
        .scale_res = {320, 240},
        .filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR};
    esp_imgfx_scale_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_scale_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    esp_imgfx_data_t in_image = {
        .data = (uint8_t *)malloc(640 * 480 * 3),
        .data_len = 640 * 480 * 3};
    esp_imgfx_data_t out_image = {
        .data = NULL,
        .data_len = 320 * 240 * 3};
    ret = esp_imgfx_scale_process(handle, &in_image, &out_image);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);
    free(in_image.data);
    esp_imgfx_scale_close(handle);
}

void test_esp_imgfx_scale_close_with_invalid_handle(void)
{
    esp_imgfx_err_t ret = esp_imgfx_scale_close(NULL);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
}

void test_esp_imgfx_scale_get_cfg_with_invalid_handle(void)
{
    esp_imgfx_scale_cfg_t cfg_out;
    esp_imgfx_err_t ret = esp_imgfx_scale_get_cfg(NULL, &cfg_out);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);
}

void test_esp_imgfx_scale_set_cfg_with_invalid_handle(void)
{
    esp_imgfx_scale_cfg_t new_cfg = {
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .in_res = {640, 480},
        .scale_res = {640, 480},
        .filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR};
    esp_imgfx_err_t ret = esp_imgfx_scale_set_cfg(NULL, &new_cfg);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);
}

void test_esp_imgfx_scale_set_cfg_with_invalid_config(void)
{
    esp_imgfx_scale_cfg_t cfg = {
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .in_res = {640, 480},
        .scale_res = {320, 240},
        .filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR};
    esp_imgfx_scale_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_scale_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    ret = esp_imgfx_scale_set_cfg(handle, NULL);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);
    esp_imgfx_scale_close(handle);
}

// 打印缩放配置
void print_scale_cfg(esp_imgfx_scale_cfg_t *cfg)
{
    printf("cfg.in_res.width: %d \n", cfg->in_res.width);
    printf("cfg.in_res.height: %d \n", cfg->in_res.height);
    printf("cfg.in_pixel_fmt: %d \n", cfg->in_pixel_fmt);
    printf("cfg.scale_res.width: %d \n", cfg->scale_res.width);
    printf("cfg.scale_res.height: %d \n", cfg->scale_res.height);
    printf("cfg.filter_type: %d \n", cfg->filter_type);
}

extern uint32_t pixel_fmt[15];
// 缩放处理
void img_scale_process()
{
    uint32_t in_fmt;
    esp_imgfx_scale_cfg_t cfg = {
        .in_res.width = 1920,
        .in_res.height = 1080,
        .scale_res.width = 4,
        .scale_res.height = 5,
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
    };
    esp_imgfx_data_t out_image = {0};
    FILE *in_file = NULL;
    FILE *out_file = NULL;
    char filename[50];
    esp_imgfx_err_t ret = ESP_IMGFX_ERR_OK;
    int fret = 0;
    esp_imgfx_data_t in_image = {0};
    esp_imgfx_scale_handle_t handle = NULL;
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

    ret = esp_imgfx_scale_open(&cfg, &handle);
    if (ret != ESP_IMGFX_ERR_OK) {
        goto __exit;
    }
    for (in_fmt = 3; in_fmt <= 3; in_fmt++) {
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
            printf("%s:%d\n", __func__, __LINE__);
            goto __exit;
        }
        for (int w = cfg.in_res.width / 8; w <= cfg.in_res.width; w += (cfg.in_res.width / 8)) {
            for (int h = cfg.in_res.height / 8; h <= cfg.in_res.height; h += (cfg.in_res.height / 8)) {
                // cfg.in_res.width = width,
                // cfg.in_res.height = height,

                cfg.scale_res.width = w;
                cfg.scale_res.height = h;
                cfg.filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR,
                ret = esp_imgfx_scale_set_cfg(handle, &cfg);
                if (ret != ESP_IMGFX_ERR_OK) {
                    printf("%s:%d\n", __func__, __LINE__);
                    continue;
                    // goto __exit;
                }

                esp_imgfx_get_image_size(cfg.in_pixel_fmt, &cfg.scale_res, &out_image.data_len);
                // print_scale_cfg(&cfg);
                float start = esp_timer_get_time() / 1000.0;
                ret = esp_imgfx_scale_process(handle, &in_image, &out_image);
                float stop = esp_timer_get_time() / 1000.0;
                float sum_enc = (stop - start);
                printf("width:%d height:%d infmt:%d scale width:%d scale height:%d filter:%d time:%.4f fps:%.4f \n", cfg.in_res.width, cfg.in_res.height, cfg.in_pixel_fmt, cfg.scale_res.width, cfg.scale_res.height, cfg.filter_type, sum_enc, 1000 / sum_enc);
                if (ret == ESP_IMGFX_ERR_OK) {
                    sprintf(filename, "/sdcard/Bres%dx%d_%d_%d.raw", cfg.scale_res.width, cfg.scale_res.height, cfg.filter_type, cfg.in_pixel_fmt);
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
                fseek(in_file, 0, SEEK_SET);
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
    esp_imgfx_scale_close(handle);
}

static void scale_fill_uniform(uint8_t *buf, esp_imgfx_pixel_fmt_t fmt, int w, int h)
{
    int pixels = w * h;
    switch (fmt) {
        case ESP_IMGFX_PIXEL_FMT_RGB565_LE:
        case ESP_IMGFX_PIXEL_FMT_BGR565_LE:
        case ESP_IMGFX_PIXEL_FMT_RGB565_BE:
        case ESP_IMGFX_PIXEL_FMT_BGR565_BE:
            for (int i = 0; i < pixels; i++) {
                buf[i * 2] = 0x34;
                buf[i * 2 + 1] = 0x9A;
            }
            break;
        case ESP_IMGFX_PIXEL_FMT_YUYV:
            for (int i = 0; i < pixels / 2; i++) {
                buf[i * 4 + 0] = 140;
                buf[i * 4 + 1] = 90;
                buf[i * 4 + 2] = 140;
                buf[i * 4 + 3] = 180;
            }
            break;
        case ESP_IMGFX_PIXEL_FMT_UYVY:
            for (int i = 0; i < pixels / 2; i++) {
                buf[i * 4 + 0] = 90;
                buf[i * 4 + 1] = 140;
                buf[i * 4 + 2] = 180;
                buf[i * 4 + 3] = 140;
            }
            break;
        case ESP_IMGFX_PIXEL_FMT_RGB888:
        case ESP_IMGFX_PIXEL_FMT_BGR888:
        case ESP_IMGFX_PIXEL_FMT_YUV_PACKET:
            for (int i = 0; i < pixels; i++) {
                buf[i * 3 + 0] = 60;
                buf[i * 3 + 1] = 130;
                buf[i * 3 + 2] = 210;
            }
            break;
        case ESP_IMGFX_PIXEL_FMT_ARGB888:
        case ESP_IMGFX_PIXEL_FMT_ABGR888:
            for (int i = 0; i < pixels; i++) {
                buf[i * 4 + 0] = 200;
                buf[i * 4 + 1] = 60;
                buf[i * 4 + 2] = 130;
                buf[i * 4 + 3] = 210;
            }
            break;
        default:
            break;
    }
}

static bool scale_within_tol(const uint8_t *exp, const uint8_t *act, uint32_t sz, int tol)
{
    for (uint32_t i = 0; i < sz; i++) {
        if (abs((int)exp[i] - (int)act[i]) > tol) {
            return false;
        }
    }
    return true;
}

static void scale_verify_rgb888_quadrants(void)
{
    static const uint8_t s_quads[4][3] = {
        {240, 20, 20},
        {20, 240, 20},
        {20, 20, 240},
        {240, 240, 20},
    };
    const int w1 = 48;
    const int h1 = 32;
    const int w2 = 24;
    const int h2 = 16;
    uint8_t *buf_a = NULL;
    uint8_t *buf_b = NULL;
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&buf_a, 128, w1 * h1 * 3));
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&buf_b, 128, w1 * h1 * 3));

    for (int y = 0; y < h1; y++) {
        for (int x = 0; x < w1; x++) {
            int q = ((y >= h1 / 2) ? 2 : 0) + ((x >= w1 / 2) ? 1 : 0);
            memcpy(buf_a + (y * w1 + x) * 3, s_quads[q], 3);
        }
    }

    esp_imgfx_scale_cfg_t cfg = {
        .in_res = {w1, h1},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .scale_res = {w2, h2},
        .filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_DOWN_RESAMPLE,
    };
    esp_imgfx_scale_handle_t h = NULL;
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_scale_open(&cfg, &h));

    esp_imgfx_data_t in_d = {.data = buf_a, .data_len = w1 * h1 * 3};
    esp_imgfx_data_t out_d = {.data = buf_b, .data_len = w2 * h2 * 3};
    esp_imgfx_err_t err1 = esp_imgfx_scale_process(h, &in_d, &out_d);
    bool q_ok = (err1 == ESP_IMGFX_ERR_OK);
    const int cx[2] = {w2 / 4, (w2 * 3) / 4};
    const int cy[2] = {h2 / 4, (h2 * 3) / 4};
    for (int qy = 0; qy < 2 && q_ok; qy++) {
        for (int qx = 0; qx < 2 && q_ok; qx++) {
            q_ok = (memcmp(buf_b + (cy[qy] * w2 + cx[qx]) * 3, s_quads[qy * 2 + qx], 3) == 0);
        }
    }

    /* Upscale 24x16 -> 48x32 with BILINEAR and check quadrant centers */
    cfg.in_res = (esp_imgfx_resolution_t) {w2, h2};
    cfg.scale_res = (esp_imgfx_resolution_t) {w1, h1};
    cfg.filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR;
    esp_imgfx_err_t err2 = esp_imgfx_scale_set_cfg(h, &cfg);
    in_d = (esp_imgfx_data_t) {.data = buf_b, .data_len = w2 * h2 * 3};
    out_d = (esp_imgfx_data_t) {.data = buf_a, .data_len = w1 * h1 * 3};
    memset(buf_a, 0, w1 * h1 * 3);
    esp_imgfx_err_t err3 = esp_imgfx_scale_process(h, &in_d, &out_d);
    const int ucx[2] = {w1 / 4, (w1 * 3) / 4};
    const int ucy[2] = {h1 / 4, (h1 * 3) / 4};
    for (int qy = 0; qy < 2 && q_ok; qy++) {
        for (int qx = 0; qx < 2 && q_ok; qx++) {
            q_ok = scale_within_tol(s_quads[qy * 2 + qx], buf_a + (ucy[qy] * w1 + ucx[qx]) * 3, 3, 2);
        }
    }

    esp_imgfx_err_t err_close = esp_imgfx_scale_close(h);
    free(buf_a);
    free(buf_b);

    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, err1);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, err2);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, err3);
    TEST_ASSERT_TRUE(q_ok);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, err_close);
}

void test_esp_imgfx_scale_formats_and_filters(void)
{
    static const esp_imgfx_pixel_fmt_t s_fmts[] = {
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
    const esp_imgfx_resolution_t r48x32 = {48, 32};
    const esp_imgfx_resolution_t r24x16 = {24, 16};

    uint8_t *in_buf = NULL;
    uint8_t *out_buf = NULL;
    uint8_t *exp_buf = NULL;
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&in_buf, 128, 48 * 32 * 4));
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&out_buf, 128, 48 * 32 * 4));
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&exp_buf, 128, 48 * 32 * 4));

    bool all_ok = true;
    for (size_t i = 0; i < sizeof(s_fmts) / sizeof(s_fmts[0]) && all_ok; i++) {
        esp_imgfx_pixel_fmt_t fmt = s_fmts[i];
        uint32_t sz_big = 0;
        uint32_t sz_small = 0;
        if (esp_imgfx_get_image_size(fmt, &r48x32, &sz_big) != ESP_IMGFX_ERR_OK ||
            esp_imgfx_get_image_size(fmt, &r24x16, &sz_small) != ESP_IMGFX_ERR_OK) {
            all_ok = false;
            break;
        }

        for (uint32_t b = 0; b < sz_big; b++) {
            in_buf[b] = (uint8_t)((b * 37u + 11u) & 0xFFu);
        }
        esp_imgfx_scale_cfg_t cfg = {
            .in_res = r48x32,
            .in_pixel_fmt = fmt,
            .scale_res = r48x32,
            .filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR,
        };
        esp_imgfx_scale_handle_t h = NULL;
        if (esp_imgfx_scale_open(&cfg, &h) != ESP_IMGFX_ERR_OK) {
            all_ok = false;
            break;
        }
        memset(out_buf, 0, sz_big);
        esp_imgfx_data_t in_d = {.data = in_buf, .data_len = sz_big};
        esp_imgfx_data_t out_d = {.data = out_buf, .data_len = sz_big};
        all_ok = (esp_imgfx_scale_process(h, &in_d, &out_d) == ESP_IMGFX_ERR_OK) && (memcmp(in_buf, out_buf, sz_big) == 0) && (esp_imgfx_scale_close(h) == ESP_IMGFX_ERR_OK);
        if (!all_ok) {
            break;
        }

        scale_fill_uniform(in_buf, fmt, 48, 32);
        scale_fill_uniform(exp_buf, fmt, 24, 16);
        cfg = (esp_imgfx_scale_cfg_t) {
            .in_res = r48x32,
            .in_pixel_fmt = fmt,
            .scale_res = r24x16,
            .filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_DOWN_RESAMPLE,
        };
        if (esp_imgfx_scale_open(&cfg, &h) != ESP_IMGFX_ERR_OK) {
            all_ok = false;
            break;
        }
        out_d.data_len = sz_small;
        memset(out_buf, 0xFF, sz_small);
        all_ok = (esp_imgfx_scale_process(h, &in_d, &out_d) == ESP_IMGFX_ERR_OK) && (memcmp(exp_buf, out_buf, sz_small) == 0);

        if (all_ok) {
            cfg.filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR;
            memset(out_buf, 0, sz_small);
            all_ok = (esp_imgfx_scale_set_cfg(h, &cfg) == ESP_IMGFX_ERR_OK) && (esp_imgfx_scale_process(h, &in_d, &out_d) == ESP_IMGFX_ERR_OK) && scale_within_tol(exp_buf, out_buf, sz_small, 2);
        }

        if (all_ok) {
            scale_fill_uniform(in_buf, fmt, 24, 16);
            scale_fill_uniform(exp_buf, fmt, 48, 32);
            cfg.in_res = r24x16;
            cfg.scale_res = r48x32;
            in_d.data_len = sz_small;
            out_d.data_len = sz_big;
            memset(out_buf, 0, sz_big);
            all_ok = (esp_imgfx_scale_set_cfg(h, &cfg) == ESP_IMGFX_ERR_OK) && (esp_imgfx_scale_process(h, &in_d, &out_d) == ESP_IMGFX_ERR_OK) && scale_within_tol(exp_buf, out_buf, sz_big, 2);
        }
        esp_imgfx_scale_close(h);
    }

    free(in_buf);
    free(out_buf);
    free(exp_buf);
    TEST_ASSERT_TRUE(all_ok);

    scale_verify_rgb888_quadrants();
}

void test_esp_imgfx_scale_invalid_extra(void)
{
    esp_imgfx_scale_handle_t h = NULL;
    esp_imgfx_scale_cfg_t cfg = {
        .in_res = {-32, 32},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .scale_res = {16, 16},
        .filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR,
    };
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_scale_open(&cfg, &h));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_scale_open(&cfg, NULL));
    cfg.in_res = (esp_imgfx_resolution_t) {32, 32};
    cfg.scale_res = (esp_imgfx_resolution_t) {16, -16};
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_scale_open(&cfg, &h));

    cfg.scale_res = (esp_imgfx_resolution_t) {64, 32};
    cfg.filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_DOWN_RESAMPLE;
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_NOT_SUPPORTED, esp_imgfx_scale_open(&cfg, &h));

    cfg.scale_res = (esp_imgfx_resolution_t) {16, 16};
    cfg.filter_type = (esp_imgfx_scale_filter_type_t)99;
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_NOT_SUPPORTED, esp_imgfx_scale_open(&cfg, &h));

    cfg.filter_type = ESP_IMGFX_SCALE_FILTER_TYPE_BILINEAR;
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_scale_open(&cfg, &h));
    uint8_t *in_buf = (uint8_t *)malloc(32 * 32 * 3);
    uint8_t *out_buf = (uint8_t *)malloc(16 * 16 * 3);
    TEST_ASSERT_NOT_NULL(in_buf);
    TEST_ASSERT_NOT_NULL(out_buf);
    esp_imgfx_data_t in_d = {.data = in_buf, .data_len = 32 * 32 * 3 - 1};
    esp_imgfx_data_t out_d = {.data = out_buf, .data_len = 16 * 16 * 3};
    esp_imgfx_err_t err_lack = esp_imgfx_scale_process(h, &in_d, &out_d);
    in_d.data_len = 32 * 32 * 3;
    out_d.data_len = 16 * 16 * 3 - 1;
    esp_imgfx_err_t err_buf = esp_imgfx_scale_process(h, &in_d, &out_d);
    free(in_buf);
    free(out_buf);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_scale_close(h));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_DATA_LACK, err_lack);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_BUFF_NOT_ENOUGH, err_buf);
}
