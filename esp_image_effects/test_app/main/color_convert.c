#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "color_convert.h"

void test_esp_imgfx_color_convert_open(void)
{
    esp_imgfx_color_convert_cfg_t cfg = {
        .in_res = {640, 480},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB565_LE,
        .out_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .color_space_std = ESP_IMGFX_COLOR_SPACE_STD_BT601};
    esp_imgfx_color_convert_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_color_convert_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
    esp_imgfx_color_convert_close(handle);
}

void test_esp_imgfx_color_convert_process(void)
{
    esp_imgfx_color_convert_cfg_t cfg = {
        .in_res = {640, 480},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB565_LE,
        .out_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .color_space_std = ESP_IMGFX_COLOR_SPACE_STD_BT601};
    esp_imgfx_color_convert_handle_t handle;
    uint8_t *input_buf = NULL;
    uint8_t *output_buf = NULL;
    esp_imgfx_err_t ret = esp_imgfx_color_convert_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);

    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&input_buf, 128, 640 * 480 * 2));
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&output_buf, 128, 640 * 480 * 3));
    esp_imgfx_data_t in = {.data = input_buf, .data_len = 640 * 480 * 2};
    esp_imgfx_data_t out = {.data = output_buf, .data_len = 640 * 480 * 3};
    ret = esp_imgfx_color_convert_process(handle, &in, &out);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);

    esp_imgfx_color_convert_close(handle);
    free(input_buf);
    free(output_buf);
}

void test_esp_imgfx_color_convert_open_invalid_cfg(void)
{
    esp_imgfx_color_convert_cfg_t cfg = {
        .in_res = {0, 0},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB565_LE,
        .out_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .color_space_std = ESP_IMGFX_COLOR_SPACE_STD_BT601};
    esp_imgfx_color_convert_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_color_convert_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);
}

void test_esp_imgfx_color_convert_open_unsupported_format(void)
{
    esp_imgfx_color_convert_cfg_t cfg = {
        .in_res = {640, 480},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB565_LE,
        .out_pixel_fmt = 255,
        .color_space_std = ESP_IMGFX_COLOR_SPACE_STD_BT601};
    esp_imgfx_color_convert_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_color_convert_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_NOT_SUPPORTED, ret);
}

void test_esp_imgfx_color_convert_get_cfg(void)
{
    esp_imgfx_color_convert_cfg_t cfg = {
        .in_res = {640, 480},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB565_LE,
        .out_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .color_space_std = ESP_IMGFX_COLOR_SPACE_STD_BT601};
    esp_imgfx_color_convert_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_color_convert_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);

    esp_imgfx_color_convert_cfg_t new_cfg;
    ret = esp_imgfx_color_convert_get_cfg(handle, &new_cfg);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);

    TEST_ASSERT_EQUAL(cfg.in_res.width, new_cfg.in_res.width);
    TEST_ASSERT_EQUAL(cfg.in_res.height, new_cfg.in_res.height);
    TEST_ASSERT_EQUAL(cfg.in_pixel_fmt, new_cfg.in_pixel_fmt);
    TEST_ASSERT_EQUAL(cfg.out_pixel_fmt, new_cfg.out_pixel_fmt);
    TEST_ASSERT_EQUAL(cfg.color_space_std, new_cfg.color_space_std);

    esp_imgfx_color_convert_close(handle);
}

void test_esp_imgfx_color_convert_get_cfg_invalid_handle(void)
{
    esp_imgfx_color_convert_cfg_t cfg;
    esp_imgfx_err_t ret = esp_imgfx_color_convert_get_cfg(NULL, &cfg);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);
}

void test_esp_imgfx_color_convert_set_cfg(void)
{
    esp_imgfx_color_convert_cfg_t cfg = {
        .in_res = {640, 480},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB565_LE,
        .out_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .color_space_std = ESP_IMGFX_COLOR_SPACE_STD_BT601};
    esp_imgfx_color_convert_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_color_convert_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);

    cfg.out_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB565_LE;
    ret = esp_imgfx_color_convert_set_cfg(handle, &cfg);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);

    esp_imgfx_color_convert_close(handle);
}

void test_esp_imgfx_color_convert_set_cfg_invalid_parameter(void)
{
    esp_imgfx_color_convert_cfg_t cfg = {
        .in_res = {640, 480},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB565_LE,
        .out_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .color_space_std = ESP_IMGFX_COLOR_SPACE_STD_BT601};
    esp_imgfx_color_convert_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_color_convert_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);

    cfg.in_pixel_fmt = 255;
    ret = esp_imgfx_color_convert_set_cfg(handle, &cfg);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_NOT_SUPPORTED, ret);

    esp_imgfx_color_convert_close(handle);
}

void test_esp_imgfx_color_convert_process_insufficient_data(void)
{
    esp_imgfx_color_convert_cfg_t cfg = {
        .in_res = {640, 480},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB565_LE,
        .out_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .color_space_std = ESP_IMGFX_COLOR_SPACE_STD_BT601};
    esp_imgfx_color_convert_handle_t handle;
    uint8_t *input_buf = NULL;
    uint8_t *output_buf = NULL;
    esp_imgfx_err_t ret = esp_imgfx_color_convert_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);

    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&input_buf, 128, 640 * 480 * 2 - 1));
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&output_buf, 128, 640 * 480 * 3));
    esp_imgfx_data_t in = {.data = input_buf, .data_len = 640 * 480 * 2 - 1};
    esp_imgfx_data_t out = {.data = output_buf, .data_len = 640 * 480 * 3};
    ret = esp_imgfx_color_convert_process(handle, &in, &out);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_DATA_LACK, ret);

    esp_imgfx_color_convert_close(handle);
    free(input_buf);
    free(output_buf);
}

void test_esp_imgfx_color_convert_process_insufficient_buffer(void)
{
    esp_imgfx_color_convert_cfg_t cfg = {
        .in_res = {640, 480},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB565_LE,
        .out_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .color_space_std = ESP_IMGFX_COLOR_SPACE_STD_BT601};
    esp_imgfx_color_convert_handle_t handle;
    uint8_t *input_buf = NULL;
    uint8_t *output_buf = NULL;
    esp_imgfx_err_t ret = esp_imgfx_color_convert_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);

    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&input_buf, 128, 640 * 480 * 2));
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&output_buf, 128, 640 * 480 * 3 - 1));
    esp_imgfx_data_t in = {.data = input_buf, .data_len = 640 * 480 * 2};
    esp_imgfx_data_t out = {.data = output_buf, .data_len = 640 * 480 * 3 - 1};

    ret = esp_imgfx_color_convert_process(handle, &in, &out);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_BUFF_NOT_ENOUGH, ret);

    esp_imgfx_color_convert_close(handle);
    free(input_buf);
    free(output_buf);
}

void test_esp_imgfx_color_convert_process_invalid_parameter(void)
{
    esp_imgfx_color_convert_cfg_t cfg = {
        .in_res = {640, 480},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB565_LE,
        .out_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .color_space_std = ESP_IMGFX_COLOR_SPACE_STD_BT601};
    esp_imgfx_color_convert_handle_t handle;
    uint8_t *input_buf = NULL;
    uint8_t *output_buf = NULL;
    esp_imgfx_err_t ret = esp_imgfx_color_convert_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);

    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&input_buf, 128, 640 * 480 * 2));
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&output_buf, 128, 640 * 480 * 3));
    esp_imgfx_data_t in = {.data = input_buf, .data_len = 640 * 480 * 2};
    esp_imgfx_data_t out = {.data = output_buf, .data_len = 640 * 480 * 3};
    ret = esp_imgfx_color_convert_process(NULL, &in, &out);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, ret);

    esp_imgfx_color_convert_close(handle);
    free(input_buf);
    free(output_buf);
}

void test_esp_imgfx_color_convert_close(void)
{
    esp_imgfx_color_convert_cfg_t cfg = {
        .in_res = {640, 480},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB565_LE,
        .out_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .color_space_std = ESP_IMGFX_COLOR_SPACE_STD_BT601};
    esp_imgfx_color_convert_handle_t handle;
    esp_imgfx_err_t ret = esp_imgfx_color_convert_open(&cfg, &handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);

    ret = esp_imgfx_color_convert_close(handle);
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, ret);
}

#define DEFINE_CC_FUNC0(func_name, diff_func, out_fmt)                                                                            \
    void func_name(int16_t *r_max, int16_t *g_max, int16_t *b_max)                                                                \
    {                                                                                                                             \
        *r_max = 0;                                                                                                               \
        *g_max = 0;                                                                                                               \
        *b_max = 0;                                                                                                               \
        esp_imgfx_data_t in_image = {0};                                                                                          \
        esp_imgfx_data_t out_image = {0};                                                                                         \
        int16_t width = 1;                                                                                                        \
        int16_t height = 1;                                                                                                       \
        int16_t r = 255, g = 0, b = 0;                                                                                            \
        int16_t r_diff = 0, g_diff = 0, b_diff = 0;                                                                               \
        esp_imgfx_color_convert_handle_t handle = NULL;                                                                           \
        esp_imgfx_color_convert_cfg_t cfg = {                                                                                     \
            .in_res.width = width,                                                                                                \
            .in_res.height = height,                                                                                              \
            .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_YUV_PACKET,                                                                       \
            .out_pixel_fmt = out_fmt,                                                                                             \
            .color_space_std = ESP_IMGFX_COLOR_SPACE_STD_BT709,                                                                   \
        };                                                                                                                        \
        TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_color_convert_open(&cfg, &handle));                                         \
        TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_get_image_size(cfg.in_pixel_fmt, &cfg.in_res, &in_image.data_len));         \
        TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_get_image_size(cfg.out_pixel_fmt, &cfg.in_res, &out_image.data_len));       \
        in_image.data = (uint8_t *)malloc(in_image.data_len);                                                                     \
        TEST_ASSERT_NOT_NULL(in_image.data);                                                                                      \
        out_image.data = (uint8_t *)malloc(out_image.data_len);                                                                   \
        TEST_ASSERT_NOT_NULL(out_image.data);                                                                                     \
        for (r = 0; r < 256; r++) {                                                                                               \
            for (g = 0; g < 256; g++) {                                                                                           \
                for (b = 0; b < 256; b++) {                                                                                       \
                    yuv_packet_image_gen(cfg.in_res.width, cfg.in_res.height, (uint8_t)r, (uint8_t)g, (uint8_t)b, in_image.data); \
                    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_color_convert_process(handle, &in_image, &out_image));          \
                    diff_func(out_image.data, (uint8_t)r, (uint8_t)g, (uint8_t)b, &r_diff, &g_diff, &b_diff);                     \
                    *r_max = r_diff > *r_max ? r_diff : *r_max;                                                                   \
                    *g_max = g_diff > *g_max ? g_diff : *g_max;                                                                   \
                    *b_max = b_diff > *b_max ? b_diff : *b_max;                                                                   \
                    printf("0diff: %d %d %d ", r_diff, g_diff, b_diff);                                                           \
                }                                                                                                                 \
            }                                                                                                                     \
        }                                                                                                                         \
        esp_imgfx_color_convert_close(handle);                                                                                    \
        free(in_image.data);                                                                                                      \
        free(out_image.data);                                                                                                     \
    }

#define DEFINE_CC_FUNC1(func_name, get_img_func, diff_func, in_fmt, out_fmt)                                                \
    void func_name(int16_t *r_max, int16_t *g_max, int16_t *b_max)                                                          \
    {                                                                                                                       \
        *r_max = 0;                                                                                                         \
        *g_max = 0;                                                                                                         \
        *b_max = 0;                                                                                                         \
        uint8_t *rgb_image = NULL;                                                                                          \
        esp_imgfx_data_t in_image = {0};                                                                                    \
        esp_imgfx_data_t out_image = {0};                                                                                   \
        int16_t width = 4;                                                                                                  \
        int16_t height = 4;                                                                                                 \
        int16_t r = 0, g = 0, b = 0;                                                                                        \
        int16_t r_diff = 0, g_diff = 0, b_diff = 0;                                                                         \
        esp_imgfx_color_convert_handle_t handle = NULL;                                                                     \
        esp_imgfx_color_convert_cfg_t cfg = {                                                                               \
            .in_res.width = width,                                                                                          \
            .in_res.height = height,                                                                                        \
            .in_pixel_fmt = in_fmt,                                                                                         \
            .out_pixel_fmt = out_fmt,                                                                                       \
            .color_space_std = ESP_IMGFX_COLOR_SPACE_STD_BT709,                                                             \
        };                                                                                                                  \
        TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_color_convert_open(&cfg, &handle));                                   \
        TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_get_image_size(cfg.in_pixel_fmt, &cfg.in_res, &in_image.data_len));   \
        TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_get_image_size(cfg.out_pixel_fmt, &cfg.in_res, &out_image.data_len)); \
        in_image.data = (uint8_t *)malloc(in_image.data_len);                                                               \
        TEST_ASSERT_NOT_NULL(in_image.data);                                                                                \
        out_image.data = (uint8_t *)malloc(out_image.data_len);                                                             \
        TEST_ASSERT_NOT_NULL(out_image.data);                                                                               \
        for (r = 0; r < 240; r++) {                                                                                         \
            for (g = 0; g < 240; g++) {                                                                                     \
                for (b = 0; b < 240; b++) {                                                                                 \
                    get_img_func(cfg.in_res.width, cfg.in_res.height, r, g, b, rgb_image, in_image.data);                   \
                    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_color_convert_process(handle, &in_image, &out_image));    \
                    diff_func(rgb_image, out_image.data, cfg.in_res.width, cfg.in_res.height, &r_diff, &g_diff, &b_diff);   \
                    *r_max = r_diff > *r_max ? r_diff : *r_max;                                                             \
                    *g_max = g_diff > *g_max ? g_diff : *g_max;                                                             \
                    *b_max = b_diff > *b_max ? b_diff : *b_max;                                                             \
                }                                                                                                           \
            }                                                                                                               \
        }                                                                                                                   \
        esp_imgfx_color_convert_close(handle);                                                                              \
        free(in_image.data);                                                                                                \
        free(out_image.data);                                                                                               \
        free(rgb_image);                                                                                                    \
    }

#define DEFINE_CC_FUNC2(func_name, get_img_func, diff_func, in_fmt, out_fmt)                                                \
    void func_name(uint8_t *rgb_image, int32_t width, int32_t height, int16_t *r_max, int16_t *g_max, int16_t *b_max)       \
    {                                                                                                                       \
        *r_max = 0;                                                                                                         \
        *g_max = 0;                                                                                                         \
        *b_max = 0;                                                                                                         \
        esp_imgfx_data_t in_image = {0};                                                                                    \
        esp_imgfx_data_t out_image = {0};                                                                                   \
        int16_t r_diff = 0, g_diff = 0, b_diff = 0;                                                                         \
        esp_imgfx_color_convert_handle_t handle = NULL;                                                                     \
        esp_imgfx_color_convert_cfg_t cfg = {                                                                               \
            .in_res.width = width,                                                                                          \
            .in_res.height = height,                                                                                        \
            .in_pixel_fmt = in_fmt,                                                                                         \
            .out_pixel_fmt = out_fmt,                                                                                       \
            .color_space_std = ESP_IMGFX_COLOR_SPACE_STD_BT709,                                                             \
        };                                                                                                                  \
        TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_color_convert_open(&cfg, &handle));                                   \
        TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_get_image_size(cfg.in_pixel_fmt, &cfg.in_res, &in_image.data_len));   \
        TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_get_image_size(cfg.out_pixel_fmt, &cfg.in_res, &out_image.data_len)); \
        in_image.data = (uint8_t *)malloc(in_image.data_len);                                                               \
        TEST_ASSERT_NOT_NULL(in_image.data);                                                                                \
        out_image.data = (uint8_t *)malloc(out_image.data_len);                                                             \
        TEST_ASSERT_NOT_NULL(out_image.data);                                                                               \
        get_img_func(cfg.in_res.width, cfg.in_res.height, rgb_image, in_image);                                             \
        TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_color_convert_process(handle, &in_image, &out_image));                \
        diff_func(rgb_image, out_image.data, cfg.in_res.width, cfg.in_res.height, &r_diff, &g_diff, &b_diff);               \
        *r_max = r_diff > *r_max ? r_diff : *r_max;                                                                         \
        *g_max = g_diff > *g_max ? g_diff : *g_max;                                                                         \
        *b_max = b_diff > *b_max ? b_diff : *b_max;                                                                         \
        esp_imgfx_color_convert_close(handle);                                                                              \
        free(in_image.data);                                                                                                \
        free(out_image.data);                                                                                               \
    }

DEFINE_CC_FUNC0(yuv444packet_rgb888_pure, rgb888_image_diff_pixel, ESP_IMGFX_PIXEL_FMT_RGB888);
DEFINE_CC_FUNC0(yuv444packet_rgb565_le_pure, rgb888_rgb565le_image_diff_pixel, ESP_IMGFX_PIXEL_FMT_RGB565_LE);

esp_imgfx_err_t img_cc(esp_imgfx_data_t in_image, esp_imgfx_color_convert_cfg_t *cfg, esp_imgfx_data_t out_image)
{
    esp_imgfx_color_convert_handle_t handle = NULL;
    esp_imgfx_err_t ret = ESP_IMGFX_ERR_OK;
    ret = esp_imgfx_color_convert_open(cfg, &handle);
    if (ret != ESP_IMGFX_ERR_OK) {
        return ret;
    }
    float start = esp_timer_get_time() / 1000.0;
    ret = esp_imgfx_color_convert_process(handle, &in_image, &out_image);
    if (ret != ESP_IMGFX_ERR_OK) {
        return ret;
    }
    float stop = esp_timer_get_time() / 1000.0;
    float sum_enc = (stop - start);
    printf("width:%d height:%d infmt:%d outfmt:%d time:%.4f fps:%.4f \n", cfg->in_res.width, cfg->in_res.height, cfg->in_pixel_fmt, cfg->out_pixel_fmt, sum_enc, 1000 / sum_enc);

    return esp_imgfx_color_convert_close(handle);
}

void print_cfg(esp_imgfx_color_convert_cfg_t *cfg)
{
    printf("cfg.in_res.width: %d \n", cfg->in_res.width);
    printf("cfg.in_res.height: %d \n", cfg->in_res.height);
    printf("cfg.in_pixel_fmt: %d \n", cfg->in_pixel_fmt);
    printf("cfg.out_pixel_fmt: %d \n", cfg->out_pixel_fmt);
    printf("cfg.color_space_std: %d \n", cfg->color_space_std);
}
extern uint32_t pixel_fmt[15];
void img_cc_process()
{
    esp_imgfx_color_convert_cfg_t cfg
        = {
            .in_res.width = 1920,
            .in_res.height = 1080,
            .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
            .out_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
            .color_space_std = ESP_IMGFX_COLOR_SPACE_STD_BT709,
        };
    FILE *in_file = NULL;
    FILE *out_file = NULL;
    char filename[50];
    esp_imgfx_err_t ret = ESP_IMGFX_ERR_OK;
    esp_imgfx_color_convert_handle_t handle = NULL;

    esp_imgfx_data_t in_image = {0};
    esp_imgfx_data_t out_image = {0};

    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_get_image_size(cfg.in_pixel_fmt, &cfg.in_res, &in_image.data_len));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_get_image_size(cfg.out_pixel_fmt, &cfg.in_res, &out_image.data_len));
    in_image.data = (uint8_t *)malloc(in_image.data_len);
    if (in_image.data == NULL) {
        printf("%s:%d\n", __func__, __LINE__);
        goto __exit;
    }
    out_image.data = (uint8_t *)malloc(out_image.data_len);
    if (out_image.data == NULL) {
        printf("%s:%d\n", __func__, __LINE__);
        goto __exit;
    }

    ret = esp_imgfx_color_convert_open(&cfg, &handle);
    if (ret != ESP_IMGFX_ERR_OK) {
        printf("%s:%d\n", __func__, __LINE__);
        goto __exit;
    }

    for (int in_fmt = 0; in_fmt <= 12; in_fmt++) {
        sprintf(filename, "/sdcard/%d_9_1.raw", in_fmt);
        // printf("filename: %s\n", filename);
        in_file = fopen(filename, "rb");
        if (in_file == NULL) {
            printf("%s:%d\n", __func__, __LINE__);
            continue;
            // goto __exit;
        }
        for (int out_fmt = 0; out_fmt <= 12; out_fmt++) {
            // cfg.in_res.width = width,
            // cfg.in_res.height = height,
            cfg.in_pixel_fmt = pixel_fmt[in_fmt];
            cfg.out_pixel_fmt = pixel_fmt[out_fmt];
            ret = esp_imgfx_color_convert_set_cfg(handle, &cfg);
            if (ret != ESP_IMGFX_ERR_OK) {
                print_cfg(&cfg);
                printf("%s:%d\n", __func__, __LINE__);
                continue;
                // goto __exit;
            }
            esp_imgfx_get_image_size(cfg.in_pixel_fmt, &cfg.in_res, &in_image.data_len);
            esp_imgfx_get_image_size(cfg.out_pixel_fmt, &cfg.in_res, &out_image.data_len);
            // print_cfg(&cfg);
            int fret = fread(in_image.data, 1, in_image.data_len, in_file);
            if (fret != in_image.data_len) {
                printf("%s:%d\n", __func__, __LINE__);
                goto __exit;
            }

            float start = esp_timer_get_time() / 1000.0;
            ret = esp_imgfx_color_convert_process(handle, &in_image, &out_image);
            float stop = esp_timer_get_time() / 1000.0;
            float sum_enc = (stop - start);
            printf("width:%d height:%d infmt:%d outfmt:%d time:%.4f fps:%.4f \n", cfg.in_res.width, cfg.in_res.height, cfg.in_pixel_fmt, cfg.out_pixel_fmt, sum_enc, 1000 / sum_enc);

            if (ret == ESP_IMGFX_ERR_OK) {
                sprintf(filename, "/sdcard/asmn%d_%d_%d.raw", cfg.out_pixel_fmt, cfg.in_pixel_fmt, cfg.color_space_std);
                // printf("out filename: %s\n", filename);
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
    esp_imgfx_color_convert_close(handle);
}

#define CC_W           64
#define CC_H           32
#define CC_REF_SH      14
#define CC_REF_FIX(a)  ((int16_t)((int32_t)((a) * (float)(1 << CC_REF_SH))))

typedef struct {
    uint8_t  r;
    uint8_t  g;
    uint8_t  b;
} cc_rgb_t;

typedef struct {
    uint8_t  y;
    uint8_t  u;
    uint8_t  v;
} cc_yuv_t;

static uint8_t cc_clip(int32_t v)
{
    if (v < 0) {
        return 0;
    }
    if (v > 255) {
        return 255;
    }
    return (uint8_t)v;
}

static cc_yuv_t cc_rgb_to_yuv_bt601(cc_rgb_t c)
{
    const int32_t yr = CC_REF_FIX(0.299);
    const int32_t yg = CC_REF_FIX(0.587);
    const int32_t yb = CC_REF_FIX(0.114);
    const int32_t ub = CC_REF_FIX(0.564);
    const int32_t vr = CC_REF_FIX(0.713);
    cc_yuv_t q;
    q.y = cc_clip((yr * c.r + yg * c.g + yb * c.b) >> CC_REF_SH);
    q.u = cc_clip(((((int32_t)c.b - q.y) * ub) >> CC_REF_SH) + 128);
    q.v = cc_clip(((((int32_t)c.r - q.y) * vr) >> CC_REF_SH) + 128);
    return q;
}

static cc_rgb_t cc_yuv_to_rgb_bt601(cc_yuv_t q)
{
    const int32_t rv = CC_REF_FIX(1.403);
    const int32_t gu = CC_REF_FIX(-0.344);
    const int32_t gv = CC_REF_FIX(-0.714);
    const int32_t bu = CC_REF_FIX(1.773);
    int32_t u = (int32_t)q.u - 128;
    int32_t v = (int32_t)q.v - 128;
    cc_rgb_t c = {
        .r = cc_clip(q.y + ((rv * v) >> CC_REF_SH)),
        .g = cc_clip(q.y + ((gu * u + gv * v) >> CC_REF_SH)),
        .b = cc_clip(q.y + ((bu * u) >> CC_REF_SH)),
    };
    return c;
}

static bool cc_is_rgb(esp_imgfx_pixel_fmt_t fmt)
{
    return fmt == ESP_IMGFX_PIXEL_FMT_RGB565_LE || fmt == ESP_IMGFX_PIXEL_FMT_BGR565_LE ||
           fmt == ESP_IMGFX_PIXEL_FMT_RGB565_BE || fmt == ESP_IMGFX_PIXEL_FMT_BGR565_BE ||
           fmt == ESP_IMGFX_PIXEL_FMT_RGB888 || fmt == ESP_IMGFX_PIXEL_FMT_BGR888 ||
           fmt == ESP_IMGFX_PIXEL_FMT_ARGB888 || fmt == ESP_IMGFX_PIXEL_FMT_ABGR888;
}

static bool cc_is_yuv(esp_imgfx_pixel_fmt_t fmt)
{
    return fmt == ESP_IMGFX_PIXEL_FMT_I420 || fmt == ESP_IMGFX_PIXEL_FMT_O_UYY_E_VYY ||
           fmt == ESP_IMGFX_PIXEL_FMT_YUYV || fmt == ESP_IMGFX_PIXEL_FMT_UYVY ||
           fmt == ESP_IMGFX_PIXEL_FMT_YUV_PLANNER || fmt == ESP_IMGFX_PIXEL_FMT_YUV_PACKET;
}

static uint16_t cc_get_565_val(const uint8_t *p, esp_imgfx_pixel_fmt_t fmt)
{
    bool be = (fmt == ESP_IMGFX_PIXEL_FMT_RGB565_BE || fmt == ESP_IMGFX_PIXEL_FMT_BGR565_BE);
    return (uint16_t)((p[be ? 0 : 1] << 8) | p[be ? 1 : 0]);
}

static void cc_put_rgb(uint8_t *buf, esp_imgfx_pixel_fmt_t fmt, int idx, cc_rgb_t c)
{
    if (fmt == ESP_IMGFX_PIXEL_FMT_RGB565_LE || fmt == ESP_IMGFX_PIXEL_FMT_BGR565_LE ||
        fmt == ESP_IMGFX_PIXEL_FMT_RGB565_BE || fmt == ESP_IMGFX_PIXEL_FMT_BGR565_BE) {
        bool bgr = (fmt == ESP_IMGFX_PIXEL_FMT_BGR565_LE || fmt == ESP_IMGFX_PIXEL_FMT_BGR565_BE);
        bool be = (fmt == ESP_IMGFX_PIXEL_FMT_RGB565_BE || fmt == ESP_IMGFX_PIXEL_FMT_BGR565_BE);
        uint8_t hi = bgr ? c.b : c.r;
        uint8_t lo = bgr ? c.r : c.b;
        uint16_t v = (uint16_t)(((uint16_t)(hi & 0xf8) << 8) | ((uint16_t)(c.g & 0xfc) << 3) | (lo >> 3));
        uint8_t *p = buf + idx * 2;
        p[be ? 0 : 1] = (uint8_t)(v >> 8);
        p[be ? 1 : 0] = (uint8_t)v;
    } else if (fmt == ESP_IMGFX_PIXEL_FMT_RGB888 || fmt == ESP_IMGFX_PIXEL_FMT_BGR888) {
        uint8_t *p = buf + idx * 3;
        bool bgr = (fmt == ESP_IMGFX_PIXEL_FMT_BGR888);
        p[0] = bgr ? c.b : c.r;
        p[1] = c.g;
        p[2] = bgr ? c.r : c.b;
    } else {
        uint8_t *p = buf + idx * 4;
        bool argb = (fmt == ESP_IMGFX_PIXEL_FMT_ARGB888);
        p[0] = (uint8_t)(0x40 + ((idx * 13) & 0xbf));
        p[1] = argb ? c.r : c.b;
        p[2] = c.g;
        p[3] = argb ? c.b : c.r;
    }
}

static cc_rgb_t cc_get_rgb(const uint8_t *buf, esp_imgfx_pixel_fmt_t fmt, int idx)
{
    if (fmt == ESP_IMGFX_PIXEL_FMT_RGB565_LE || fmt == ESP_IMGFX_PIXEL_FMT_BGR565_LE ||
        fmt == ESP_IMGFX_PIXEL_FMT_RGB565_BE || fmt == ESP_IMGFX_PIXEL_FMT_BGR565_BE) {
        bool bgr = (fmt == ESP_IMGFX_PIXEL_FMT_BGR565_LE || fmt == ESP_IMGFX_PIXEL_FMT_BGR565_BE);
        uint16_t v = cc_get_565_val(buf + idx * 2, fmt);
        uint8_t hi = (v >> 8) & 0xf8;
        uint8_t g = (uint8_t)((v >> 3) & 0xfc);
        uint8_t lo = (uint8_t)((v & 0x1f) << 3);
        return bgr ? (cc_rgb_t) {lo, g, hi} : (cc_rgb_t) {hi, g, lo};
    }
    if (fmt == ESP_IMGFX_PIXEL_FMT_RGB888) {
        const uint8_t *p = buf + idx * 3;
        return (cc_rgb_t) {p[0], p[1], p[2]};
    }
    if (fmt == ESP_IMGFX_PIXEL_FMT_BGR888) {
        const uint8_t *p = buf + idx * 3;
        return (cc_rgb_t) {p[2], p[1], p[0]};
    }
    const uint8_t *p = buf + idx * 4;
    return fmt == ESP_IMGFX_PIXEL_FMT_ARGB888 ? (cc_rgb_t) {p[1], p[2], p[3]} : (cc_rgb_t) {p[3], p[2], p[1]};
}

static cc_yuv_t cc_get_yuv(const uint8_t *buf, esp_imgfx_pixel_fmt_t fmt, int x, int y)
{
    int i = y * CC_W + x;
    if (fmt == ESP_IMGFX_PIXEL_FMT_YUV_PACKET) {
        const uint8_t *p = buf + i * 3;
        return (cc_yuv_t) {p[0], p[1], p[2]};
    }
    if (fmt == ESP_IMGFX_PIXEL_FMT_YUV_PLANNER) {
        return (cc_yuv_t) {buf[i], buf[CC_W * CC_H + i], buf[CC_W * CC_H * 2 + i]};
    }
    if (fmt == ESP_IMGFX_PIXEL_FMT_YUYV || fmt == ESP_IMGFX_PIXEL_FMT_UYVY) {
        const uint8_t *p = buf + (size_t)(y * CC_W + (x & ~1)) * 2;
        if (fmt == ESP_IMGFX_PIXEL_FMT_YUYV) {
            return (cc_yuv_t) {p[(x & 1) ? 2 : 0], p[1], p[3]};
        }
        return (cc_yuv_t) {p[(x & 1) ? 3 : 1], p[0], p[2]};
    }
    if (fmt == ESP_IMGFX_PIXEL_FMT_I420) {
        int uv = (y >> 1) * (CC_W >> 1) + (x >> 1);
        return (cc_yuv_t) {buf[i], buf[CC_W * CC_H + uv], buf[CC_W * CC_H * 5 / 4 + uv]};
    }
    if (fmt == ESP_IMGFX_PIXEL_FMT_O_UYY_E_VYY) {
        size_t base = (size_t)(y >> 1) * CC_W * 3 + (size_t)(x >> 1) * 3;
        const uint8_t *u = buf + base;
        const uint8_t *v = u + CC_W * 3 / 2;
        return (cc_yuv_t) {(y & 1) ? v[1 + (x & 1)] : u[1 + (x & 1)], u[0], v[0]};
    }
    return (cc_yuv_t) {buf[i], 128, 128};
}

static void cc_pack_yuv_frame(uint8_t *out, esp_imgfx_pixel_fmt_t fmt, const cc_yuv_t *yuv_grid)
{
    for (int y = 0; y < CC_H; y += 2) {
        for (int x = 0; x < CC_W; x += 2) {
            cc_yuv_t q[4] = {
                yuv_grid[y * CC_W + x],
                yuv_grid[y * CC_W + x + 1],
                yuv_grid[(y + 1) * CC_W + x],
                yuv_grid[(y + 1) * CC_W + x + 1],
            };
            if (fmt == ESP_IMGFX_PIXEL_FMT_Y) {
                for (int k = 0; k < 4; k++) {
                    out[(y + (k >> 1)) * CC_W + x + (k & 1)] = q[k].y;
                }
            } else if (fmt == ESP_IMGFX_PIXEL_FMT_YUV_PACKET) {
                for (int k = 0; k < 4; k++) {
                    uint8_t *p = out + ((y + (k >> 1)) * CC_W + x + (k & 1)) * 3;
                    p[0] = q[k].y;
                    p[1] = q[k].u;
                    p[2] = q[k].v;
                }
            } else if (fmt == ESP_IMGFX_PIXEL_FMT_YUV_PLANNER) {
                for (int k = 0; k < 4; k++) {
                    int i = (y + (k >> 1)) * CC_W + x + (k & 1);
                    out[i] = q[k].y;
                    out[CC_W * CC_H + i] = q[k].u;
                    out[CC_W * CC_H * 2 + i] = q[k].v;
                }
            } else if (fmt == ESP_IMGFX_PIXEL_FMT_YUYV || fmt == ESP_IMGFX_PIXEL_FMT_UYVY) {
                for (int r = 0; r < 2; r++) {
                    uint8_t u = (uint8_t)(((int)q[r * 2].u + q[r * 2 + 1].u) >> 1);
                    uint8_t v = (uint8_t)(((int)q[r * 2].v + q[r * 2 + 1].v) >> 1);
                    uint8_t *p = out + ((y + r) * CC_W + x) * 2;
                    if (fmt == ESP_IMGFX_PIXEL_FMT_YUYV) {
                        p[0] = q[r * 2].y;
                        p[1] = u;
                        p[2] = q[r * 2 + 1].y;
                        p[3] = v;
                    } else {
                        p[0] = u;
                        p[1] = q[r * 2].y;
                        p[2] = v;
                        p[3] = q[r * 2 + 1].y;
                    }
                }
            } else if (fmt == ESP_IMGFX_PIXEL_FMT_I420) {
                int i = y * CC_W + x;
                int uv = (y >> 1) * (CC_W >> 1) + (x >> 1);
                out[i] = q[0].y;
                out[i + 1] = q[1].y;
                out[i + CC_W] = q[2].y;
                out[i + CC_W + 1] = q[3].y;
                out[CC_W * CC_H + uv] = (uint8_t)(((int)q[0].u + q[1].u + q[2].u + q[3].u) >> 2);
                out[CC_W * CC_H * 5 / 4 + uv] = (uint8_t)(((int)q[0].v + q[1].v + q[2].v + q[3].v) >> 2);
            } else {
                size_t base = (size_t)(y >> 1) * CC_W * 3 + (size_t)(x >> 1) * 3;
                uint8_t *up = out + base;
                uint8_t *vp = up + CC_W * 3 / 2;
                up[0] = (uint8_t)(((int)q[0].u + q[1].u + q[2].u + q[3].u) >> 2);
                up[1] = q[0].y;
                up[2] = q[1].y;
                vp[0] = (uint8_t)(((int)q[0].v + q[1].v + q[2].v + q[3].v) >> 2);
                vp[1] = q[2].y;
                vp[2] = q[3].y;
            }
        }
    }
}

static void cc_gen_input(uint8_t *buf, esp_imgfx_pixel_fmt_t fmt, cc_yuv_t *tmp_grid)
{
    memset(buf, 0, CC_W * CC_H * 4);
    if (cc_is_rgb(fmt)) {
        for (int y = 0; y < CC_H; y++) {
            for (int x = 0; x < CC_W; x++) {
                cc_rgb_t c = {
                    .r = (uint8_t)((x * 37 + y * 17 + (x ^ y) * 3) & 255),
                    .g = (uint8_t)((x * 11 + y * 43 + (x * y) * 5) & 255),
                    .b = (uint8_t)((x * 29 + y * 7 + (x + y) * 13) & 255),
                };
                cc_put_rgb(buf, fmt, y * CC_W + x, c);
            }
        }
        return;
    }
    for (int y = 0; y < CC_H; y++) {
        for (int x = 0; x < CC_W; x++) {
            tmp_grid[y * CC_W + x] = (cc_yuv_t) {
                .y = (uint8_t)((x * 31 + y * 19 + 7) & 255),
                .u = (uint8_t)((x * 9 + y * 23 + 61) & 255),
                .v = (uint8_t)((x * 27 + y * 5 + 113) & 255),
            };
        }
    }
    cc_pack_yuv_frame(buf, fmt, tmp_grid);
}

static void cc_build_expected(const uint8_t *in, uint8_t *out,
                              esp_imgfx_pixel_fmt_t in_fmt, esp_imgfx_pixel_fmt_t out_fmt,
                              size_t out_sz, cc_yuv_t *tmp_grid)
{
    if (in_fmt == out_fmt) {
        memcpy(out, in, out_sz);
        return;
    }
    memset(out, 0, out_sz);
    if (cc_is_rgb(out_fmt)) {
        for (int y = 0; y < CC_H; y++) {
            for (int x = 0; x < CC_W; x++) {
                cc_rgb_t c = cc_is_rgb(in_fmt) ? cc_get_rgb(in, in_fmt, y * CC_W + x)
                                               : cc_yuv_to_rgb_bt601(cc_get_yuv(in, in_fmt, x, y));
                cc_put_rgb(out, out_fmt, y * CC_W + x, c);
            }
        }
        return;
    }
    for (int y = 0; y < CC_H; y++) {
        for (int x = 0; x < CC_W; x++) {
            tmp_grid[y * CC_W + x] = cc_is_rgb(in_fmt) ? cc_rgb_to_yuv_bt601(cc_get_rgb(in, in_fmt, y * CC_W + x))
                                                       : cc_get_yuv(in, in_fmt, x, y);
        }
    }
    cc_pack_yuv_frame(out, out_fmt, tmp_grid);
}

static bool cc_within_tol(const uint8_t *act, const uint8_t *exp, size_t sz,
                          esp_imgfx_pixel_fmt_t in_fmt, esp_imgfx_pixel_fmt_t out_fmt)
{
    if (!cc_is_yuv(in_fmt) || !cc_is_rgb(out_fmt)) {
        return memcmp(act, exp, sz) == 0;
    }
    if (out_fmt == ESP_IMGFX_PIXEL_FMT_RGB888 || out_fmt == ESP_IMGFX_PIXEL_FMT_BGR888) {
        for (size_t i = 0; i < sz; i++) {
            if (abs((int)act[i] - (int)exp[i]) > 1) {
                return false;
            }
        }
        return true;
    }
    for (size_t i = 0; i < sz; i += 2) {
        uint16_t ap = cc_get_565_val(act + i, out_fmt);
        uint16_t ep = cc_get_565_val(exp + i, out_fmt);
        if (abs((int)(ap >> 11) - (int)(ep >> 11)) > 1 ||
            abs((int)((ap >> 5) & 0x3f) - (int)((ep >> 5) & 0x3f)) > 1 ||
            abs((int)(ap & 0x1f) - (int)(ep & 0x1f)) > 1) {
            return false;
        }
    }
    return true;
}

void test_esp_imgfx_color_convert_matrix_and_spaces(void)
{
    const esp_imgfx_resolution_t res = {CC_W, CC_H};
    uint8_t *in_b = NULL;
    uint8_t *act_b = NULL;
    uint8_t *exp_b = NULL;
    cc_yuv_t *tmp_grid = (cc_yuv_t *)malloc(CC_W * CC_H * sizeof(cc_yuv_t));
    TEST_ASSERT_NOT_NULL(tmp_grid);
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&in_b, 128, CC_W * CC_H * 4));
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&act_b, 128, CC_W * CC_H * 4));
    TEST_ASSERT_EQUAL(0, posix_memalign((void **)&exp_b, 128, CC_W * CC_H * 4));

    uint32_t supported = 0;
    uint32_t failed = 0;
    for (int i = 0; i < 15; i++) {
        for (int o = 0; o < 15; o++) {
            esp_imgfx_pixel_fmt_t in_f = (esp_imgfx_pixel_fmt_t)pixel_fmt[i];
            esp_imgfx_pixel_fmt_t out_f = (esp_imgfx_pixel_fmt_t)pixel_fmt[o];
            esp_imgfx_color_convert_cfg_t cfg = {
                .in_res = res,
                .in_pixel_fmt = in_f,
                .out_pixel_fmt = out_f,
                .color_space_std = ESP_IMGFX_COLOR_SPACE_STD_BT601,
            };
            esp_imgfx_color_convert_handle_t h = NULL;
            esp_imgfx_err_t err = esp_imgfx_color_convert_open(&cfg, &h);
            if (err == ESP_IMGFX_ERR_NOT_SUPPORTED) {
                continue;
            }
            if (err != ESP_IMGFX_ERR_OK) {
                failed++;
                continue;
            }
            supported++;
            uint32_t in_sz = 0;
            uint32_t out_sz = 0;
            if (esp_imgfx_get_image_size(in_f, &res, &in_sz) != ESP_IMGFX_ERR_OK ||
                esp_imgfx_get_image_size(out_f, &res, &out_sz) != ESP_IMGFX_ERR_OK) {
                failed++;
                esp_imgfx_color_convert_close(h);
                continue;
            }
            cc_gen_input(in_b, in_f, tmp_grid);
            cc_build_expected(in_b, exp_b, in_f, out_f, out_sz, tmp_grid);
            memset(act_b, 0xA5, out_sz);
            esp_imgfx_data_t in_d = {.data = in_b, .data_len = in_sz};
            esp_imgfx_data_t out_d = {.data = act_b, .data_len = out_sz};
            if (esp_imgfx_color_convert_process(h, &in_d, &out_d) != ESP_IMGFX_ERR_OK ||
                !cc_within_tol(act_b, exp_b, out_sz, in_f, out_f)) {
                printf("cc mismatch: " ESP_IMGFX_FOURCC_FMT " -> " ESP_IMGFX_FOURCC_FMT "\n",
                       ESP_IMGFX_FOURCC_ARG(in_f), ESP_IMGFX_FOURCC_ARG(out_f));
                failed++;
            }
            esp_imgfx_color_convert_close(h);
        }
    }

    static const esp_imgfx_color_space_std_t s_stds[] = {
        ESP_IMGFX_COLOR_SPACE_STD_BT601,
        ESP_IMGFX_COLOR_SPACE_STD_BT709,
        ESP_IMGFX_COLOR_SPACE_STD_BT2020,
    };
    static const esp_imgfx_resolution_t s_res_list[] = {{64, 32}, {48, 32}, {50, 30}};
    uint8_t luma_by_std[3] = {0};
    bool std_ok = true;

    for (size_t si = 0; si < 3 && std_ok; si++) {
        uint8_t ref_yuv[3] = {0};
        for (size_t ri = 0; ri < 3 && std_ok; ri++) {
            uint32_t sz = (uint32_t)(s_res_list[ri].width * s_res_list[ri].height * 3);
            for (int px = 0; px < s_res_list[ri].width * s_res_list[ri].height; px++) {
                in_b[px * 3 + 0] = 220;
                in_b[px * 3 + 1] = 40;
                in_b[px * 3 + 2] = 160;
            }
            memset(act_b, 0, sz);
            esp_imgfx_color_convert_cfg_t cfg = {
                .in_res = s_res_list[ri],
                .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
                .out_pixel_fmt = ESP_IMGFX_PIXEL_FMT_YUV_PACKET,
                .color_space_std = s_stds[si],
            };
            esp_imgfx_color_convert_handle_t h = NULL;
            if (esp_imgfx_color_convert_open(&cfg, &h) != ESP_IMGFX_ERR_OK) {
                std_ok = false;
                break;
            }
            esp_imgfx_data_t d_in = {.data = in_b, .data_len = sz};
            esp_imgfx_data_t d_out = {.data = act_b, .data_len = sz};
            if (esp_imgfx_color_convert_process(h, &d_in, &d_out) != ESP_IMGFX_ERR_OK) {
                std_ok = false;
            } else if (ri == 0) {
                memcpy(ref_yuv, act_b, 3);
                luma_by_std[si] = act_b[0];
            } else if (abs((int)ref_yuv[0] - (int)act_b[0]) > 1 ||
                       abs((int)ref_yuv[1] - (int)act_b[1]) > 1 ||
                       abs((int)ref_yuv[2] - (int)act_b[2]) > 1) {
                std_ok = false;
            }
            esp_imgfx_color_convert_close(h);
        }
    }

    free(tmp_grid);
    free(in_b);
    free(act_b);
    free(exp_b);

    TEST_ASSERT_EQUAL_UINT32(136, supported);
    TEST_ASSERT_EQUAL_UINT32(0, failed);
    TEST_ASSERT_TRUE(std_ok);
    TEST_ASSERT_NOT_EQUAL(luma_by_std[0], luma_by_std[1]);
}

void test_esp_imgfx_color_convert_invalid_extra(void)
{
    esp_imgfx_color_convert_handle_t h = NULL;
    esp_imgfx_color_convert_cfg_t cfg = {
        .in_res = {-32, 32},
        .in_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB888,
        .out_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB565_LE,
        .color_space_std = ESP_IMGFX_COLOR_SPACE_STD_BT601,
    };
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_color_convert_open(NULL, &h));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_color_convert_open(&cfg, NULL));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_color_convert_open(&cfg, &h));
    cfg.in_res = (esp_imgfx_resolution_t) {32, -32};
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_color_convert_open(&cfg, &h));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_color_convert_close(NULL));

    cfg.in_res = (esp_imgfx_resolution_t) {32, 32};
    cfg.out_pixel_fmt = ESP_IMGFX_PIXEL_FMT_YUV_PACKET;
    cfg.color_space_std = (esp_imgfx_color_space_std_t)99;
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_NOT_SUPPORTED, esp_imgfx_color_convert_open(&cfg, &h));

    cfg.color_space_std = ESP_IMGFX_COLOR_SPACE_STD_BT601;
    cfg.in_res = (esp_imgfx_resolution_t) {33, 32};
    cfg.out_pixel_fmt = ESP_IMGFX_PIXEL_FMT_YUYV;
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_color_convert_open(&cfg, &h));

    cfg.in_res = (esp_imgfx_resolution_t) {33, 32};
    cfg.out_pixel_fmt = ESP_IMGFX_PIXEL_FMT_I420;
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_color_convert_open(&cfg, &h));
    cfg.in_res = (esp_imgfx_resolution_t) {32, 33};
    cfg.out_pixel_fmt = ESP_IMGFX_PIXEL_FMT_O_UYY_E_VYY;
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_color_convert_open(&cfg, &h));

    cfg.in_res = (esp_imgfx_resolution_t) {32, 32};
    cfg.out_pixel_fmt = ESP_IMGFX_PIXEL_FMT_RGB565_LE;
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_color_convert_open(&cfg, &h));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_color_convert_get_cfg(h, NULL));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_color_convert_set_cfg(NULL, &cfg));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER, esp_imgfx_color_convert_set_cfg(h, NULL));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_color_convert_close(h));
}
