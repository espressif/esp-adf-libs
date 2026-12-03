// Copyright 2024 Espressif Systems (Shanghai) CO., LTD.
// All rights reserved.

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "esp_cpu.h"
#include "sdkconfig.h"
#include "esp_heap_caps.h"

#include "color_convert.h"
#include "image_io.h"
#include "img_rotate.h"
#include "img_scale.h"
#include "img_crop.h"
#include "esp_imgfx_version.h"

extern uint32_t pixel_fmt[15];

TEST_CASE("utils", "[imgfx]")
{
    const char *ver = esp_imgfx_get_version();
    TEST_ASSERT_NOT_NULL(ver);
    TEST_ASSERT_GREATER_THAN_UINT32(0, (uint32_t)strlen(ver));

    static const uint16_t expected_bpp[15] = {8, 12, 12, 16, 16, 16, 16, 16, 16, 24, 24, 24, 24, 32, 32};
    const esp_imgfx_resolution_t res = {.width = 64, .height = 32};
    for (int i = 0; i < 15; i++) {
        uint16_t bpp = 0;
        uint32_t sz = 0;
        esp_imgfx_pixel_fmt_t fmt = (esp_imgfx_pixel_fmt_t)pixel_fmt[i];
        TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_get_bits_per_pixel(fmt, &bpp));
        TEST_ASSERT_EQUAL_UINT16(expected_bpp[i], bpp);
        TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_OK, esp_imgfx_get_image_size(fmt, &res, &sz));
        TEST_ASSERT_EQUAL_UINT32(((uint32_t)(res.width * res.height * bpp)) >> 3, sz);
    }
}

TEST_CASE("utils_inv", "[imgfx]")
{
    uint16_t bpp = 0;
    uint32_t sz = 0;
    const esp_imgfx_resolution_t valid_res = {.width = 64, .height = 32};
    const esp_imgfx_resolution_t bad_res[] = {
        {.width = 0, .height = 32},
        {.width = 32, .height = 0},
        {.width = -16, .height = 32},
        {.width = 32, .height = -16},
    };

    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER,
                      esp_imgfx_get_bits_per_pixel(ESP_IMGFX_PIXEL_FMT_RGB888, NULL));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_NOT_SUPPORTED,
                      esp_imgfx_get_bits_per_pixel((esp_imgfx_pixel_fmt_t)0xDEAD, &bpp));

    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER,
                      esp_imgfx_get_image_size(ESP_IMGFX_PIXEL_FMT_RGB888, NULL, &sz));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER,
                      esp_imgfx_get_image_size(ESP_IMGFX_PIXEL_FMT_RGB888, &valid_res, NULL));
    TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_NOT_SUPPORTED,
                      esp_imgfx_get_image_size((esp_imgfx_pixel_fmt_t)0xDEAD, &valid_res, &sz));

    for (size_t i = 0; i < sizeof(bad_res) / sizeof(bad_res[0]); i++) {
        TEST_ASSERT_EQUAL(ESP_IMGFX_ERR_INVALID_PARAMETER,
                          esp_imgfx_get_image_size(ESP_IMGFX_PIXEL_FMT_RGB888, &bad_res[i], &sz));
    }
}

TEST_CASE("rotate", "[imgfx]")
{
    test_esp_imgfx_rotate_open();
    test_esp_imgfx_rotate_set_cfg();
    test_esp_imgfx_rotate_process();
    test_esp_imgfx_rotate_get_resolution();
    test_esp_imgfx_rotate_formats_and_angles();
}

TEST_CASE("rotate_inv", "[imgfx]")
{
    test_esp_imgfx_rotate_open_invalid_pixel_format();
    test_esp_imgfx_rotate_open_invalid_resolution();
    test_esp_imgfx_rotate_process_invalid_handle();
    test_esp_imgfx_rotate_process_invalid_image_length();
    test_esp_imgfx_rotate_get_resolution_invalid_handle();
    test_esp_imgfx_rotate_invalid_extra();
}

TEST_CASE("scale", "[imgfx]")
{
    test_esp_imgfx_scale_open();
    test_esp_imgfx_scale_get_cfg();
    test_esp_imgfx_scale_set_cfg();
    test_esp_imgfx_scale_process();
    test_esp_imgfx_scale_close();
    test_esp_imgfx_scale_formats_and_filters();
}

TEST_CASE("scale_inv", "[imgfx]")
{
    test_esp_imgfx_scale_open_with_invalid_config();
    test_esp_imgfx_scale_process_with_invalid_handle();
    test_esp_imgfx_scale_process_with_invalid_input_image();
    test_esp_imgfx_scale_process_with_invalid_output_image();
    test_esp_imgfx_scale_close_with_invalid_handle();
    test_esp_imgfx_scale_get_cfg_with_invalid_handle();
    test_esp_imgfx_scale_set_cfg_with_invalid_handle();
    test_esp_imgfx_scale_set_cfg_with_invalid_config();
    test_esp_imgfx_scale_open_yuv422_odd_output_res();
    test_esp_imgfx_scale_invalid_extra();
}

TEST_CASE("crop", "[imgfx]")
{
    test_esp_imgfx_crop_open();
    test_esp_imgfx_crop_get_cfg();
    test_esp_imgfx_crop_set_cfg();
    test_esp_imgfx_crop_process();
    test_esp_imgfx_crop_close();
    test_esp_imgfx_crop_formats_and_reconfig();
}

TEST_CASE("crop_gen_print", "[imgfx]")
{
    img_crop_process_gen_print();
}

TEST_CASE("crop_inv", "[imgfx]")
{
    test_esp_imgfx_crop_open_invalid_cfg();
    test_esp_imgfx_crop_open_not_supported_pixel_fmt();
    test_esp_imgfx_crop_get_cfg_invalid_handle();
    test_esp_imgfx_crop_set_cfg_invalid_handle();
    test_esp_imgfx_crop_process_invalid_handle();
    test_esp_imgfx_crop_process_insufficient_input_data();
    test_esp_imgfx_crop_process_insufficient_output_buffer();
    test_esp_imgfx_crop_close_invalid_handle();
    test_esp_imgfx_crop_invalid_extra();
}

TEST_CASE("color convert", "[imgfx]")
{
    test_esp_imgfx_color_convert_open();
    test_esp_imgfx_color_convert_get_cfg();
    test_esp_imgfx_color_convert_set_cfg();
    test_esp_imgfx_color_convert_process();
    test_esp_imgfx_color_convert_close();
    test_esp_imgfx_color_convert_matrix_and_spaces();
}

TEST_CASE("color convert _inv", "[imgfx]")
{
    test_esp_imgfx_color_convert_open_invalid_cfg();
    test_esp_imgfx_color_convert_open_unsupported_format();
    test_esp_imgfx_color_convert_get_cfg_invalid_handle();
    test_esp_imgfx_color_convert_set_cfg_invalid_parameter();
    test_esp_imgfx_color_convert_process_insufficient_data();
    test_esp_imgfx_color_convert_process_insufficient_buffer();
    test_esp_imgfx_color_convert_process_invalid_parameter();
    test_esp_imgfx_color_convert_invalid_extra();
}
