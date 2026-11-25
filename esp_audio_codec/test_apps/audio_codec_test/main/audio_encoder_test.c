/*
 * SPDX-FileCopyrightText: 2025 Espressif Systems (Shanghai) CO., LTD
 * SPDX-License-Identifier: LicenseRef-Espressif-Modified-MIT
 *
 * See LICENSE file for details.
 */

#include <stdio.h>
#include <string.h>
#include "sdkconfig.h"
#include "unity.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_system.h"
#include "audio_codec_test.h"
#include "esp_audio_enc_default.h"
#include "esp_audio_enc_reg.h"
#include "esp_audio_enc.h"
#include "esp_timer.h"
#include "esp_log.h"

#define TAG "DEC_TEST"

#define MAX_ENCODED_FRAMES (20)

typedef union {
    esp_aac_enc_config_t   aac_cfg;
    esp_alac_enc_config_t  alac_cfg;
    esp_adpcm_enc_config_t adpcm_cfg;
    esp_amrnb_enc_config_t amrnb_cfg;
    esp_amrwb_enc_config_t amrwb_cfg;
    esp_g711_enc_config_t  g711_cfg;
    esp_opus_enc_config_t  opus_cfg;
    esp_sbc_enc_config_t   sbc_cfg;
    esp_lc3_enc_config_t   lc3_cfg;
    esp_g722_enc_config_t  g722_cfg;
    esp_g726_enc_config_t  g726_cfg;
    esp_ms_adpcm_enc_config_t ms_adpcm_cfg;
} enc_all_cfg_t;

#define ASSIGN_BASIC_CFG(cfg) {                    \
    cfg->sample_rate     = info->sample_rate;      \
    cfg->bits_per_sample = info->bits_per_sample;  \
    cfg->channel         = info->channel;          \
}

static esp_audio_enc_handle_t audio_enc_hd = NULL;

static int get_encoder_config(esp_audio_type_t type, esp_audio_enc_config_t *enc_cfg, audio_info_t *info)
{
    enc_all_cfg_t *all_cfg = (enc_all_cfg_t *)(enc_cfg->cfg);
    switch (type) {
        case ESP_AUDIO_TYPE_AAC: {
            esp_aac_enc_config_t *cfg = &all_cfg->aac_cfg;
            ASSIGN_BASIC_CFG(cfg);
            enc_cfg->cfg_sz = sizeof(esp_aac_enc_config_t);
            cfg->bitrate = 90000;
            cfg->adts_used = true;
            break;
        }
        case ESP_AUDIO_TYPE_ADPCM: {
            esp_adpcm_enc_config_t *cfg = &all_cfg->adpcm_cfg;
            enc_cfg->cfg_sz = sizeof(esp_adpcm_enc_config_t);
            ASSIGN_BASIC_CFG(cfg);
            break;
        }
        case ESP_AUDIO_TYPE_AMRNB: {
            esp_amrnb_enc_config_t *cfg = &all_cfg->amrnb_cfg;
            enc_cfg->cfg_sz = sizeof(esp_amrnb_enc_config_t);
            ASSIGN_BASIC_CFG(cfg);
            cfg->bitrate_mode = ESP_AMRNB_ENC_BITRATE_MR122;
            cfg->no_file_header = info->no_file_header;
            break;
        }
        case ESP_AUDIO_TYPE_AMRWB: {
            esp_amrwb_enc_config_t *cfg = &all_cfg->amrwb_cfg;
            enc_cfg->cfg_sz = sizeof(esp_amrwb_enc_config_t);
            ASSIGN_BASIC_CFG(cfg);
            cfg->bitrate_mode = ESP_AMRWB_ENC_BITRATE_MD885;
            cfg->no_file_header = info->no_file_header;
        } break;
        case ESP_AUDIO_TYPE_G711A:
        case ESP_AUDIO_TYPE_G711U: {
            esp_g711_enc_config_t *cfg = &all_cfg->g711_cfg;
            enc_cfg->cfg_sz = sizeof(esp_g711_enc_config_t);
            cfg->frame_duration = 20;
            ASSIGN_BASIC_CFG(cfg);
            break;
        }
        case ESP_AUDIO_TYPE_OPUS: {
            esp_opus_enc_config_t *cfg = &all_cfg->opus_cfg;
            ASSIGN_BASIC_CFG(cfg);
            enc_cfg->cfg_sz = sizeof(esp_opus_enc_config_t);
            cfg->bitrate = 90000;
            cfg->frame_duration = ESP_OPUS_ENC_FRAME_DURATION_20_MS;
            cfg->application_mode = ESP_OPUS_ENC_APPLICATION_AUDIO;
            break;
        }
        case ESP_AUDIO_TYPE_ALAC: {
            esp_alac_enc_config_t *cfg = &all_cfg->alac_cfg;
            ASSIGN_BASIC_CFG(cfg);
            enc_cfg->cfg_sz = sizeof(esp_alac_enc_config_t);
            break;
        }
        case ESP_AUDIO_TYPE_SBC: {
            esp_sbc_enc_config_t *cfg = &all_cfg->sbc_cfg;
            cfg->sbc_mode = ESP_SBC_MODE_STD;
            cfg->allocation_method = ESP_SBC_ALLOC_SNR;
            cfg->bitpool = 64;
            cfg->block_length = 16;
            cfg->sub_bands_num = 8;
            cfg->ch_mode = info->channel == 1 ? ESP_SBC_CH_MODE_MONO : ESP_SBC_CH_MODE_DUAL;
            cfg->sample_rate = info->sample_rate;
            cfg->bits_per_sample = info->bits_per_sample;
            enc_cfg->cfg_sz = sizeof(esp_sbc_enc_config_t);
            break;
        }
        case ESP_AUDIO_TYPE_LC3: {
            esp_lc3_enc_config_t *cfg = &all_cfg->lc3_cfg;
            ASSIGN_BASIC_CFG(cfg);
            cfg->frame_dms = 100;
            cfg->nbyte = 120;
            cfg->len_prefixed = false;
            enc_cfg->cfg_sz = sizeof(esp_lc3_enc_config_t);
            break;
        }
        case ESP_AUDIO_TYPE_G722: {
            esp_g722_enc_config_t *cfg = &all_cfg->g722_cfg;
            ASSIGN_BASIC_CFG(cfg);
            cfg->bitrate = 64000;
            cfg->packed = true;
            cfg->frame_duration = 20;
            enc_cfg->cfg_sz = sizeof(esp_g722_enc_config_t);
            break;
        }
        case ESP_AUDIO_TYPE_G726: {
            esp_g726_enc_config_t *cfg = &all_cfg->g726_cfg;
            ASSIGN_BASIC_CFG(cfg);
            cfg->sample_rate = 8000;
            cfg->bits_per_sample = 16;
            cfg->channel = 1;
            cfg->bitrate = 32000;
            cfg->packed = true;
            cfg->frame_duration = 20;
            enc_cfg->cfg_sz = sizeof(esp_g726_enc_config_t);
            break;
        }
        case ESP_AUDIO_TYPE_MS_ADPCM: {
            esp_ms_adpcm_enc_config_t *cfg = &all_cfg->ms_adpcm_cfg;
            ASSIGN_BASIC_CFG(cfg);
            cfg->block_size = 256;
            enc_cfg->cfg_sz = sizeof(esp_ms_adpcm_enc_config_t);
            break;
        }
        default:
            ESP_LOGE(TAG, "Not supported encoder type %d", type);
            return -1;
    }
    return 0;
}

int audio_encoder_test(esp_audio_type_t type, audio_codec_test_cfg_t *data_cfg, audio_info_t *info, bool need_reset)
{
    esp_audio_enc_handle_t encoder = audio_enc_hd;
    // Register all encoder
    if (encoder == NULL) {
        esp_audio_enc_register_default();
    }

    enc_all_cfg_t all_cfg = {0};
    esp_audio_enc_config_t enc_cfg = {
        .type = type,
        .cfg = &all_cfg,
    };
    uint8_t *read_buf = NULL;
    uint8_t *write_buf = NULL;
    int ret = 0;
    int heap_start_size = esp_get_free_heap_size();
    int open_consumed_size = 0;
    int cur_heap_size = 0;
    do {
        // Get encoder configuration
        if (get_encoder_config(type, &enc_cfg, info) != 0) {
            ret = ESP_AUDIO_ERR_NOT_SUPPORT;
            ESP_LOGE(TAG, "Fail to get decoder info");
            break;
        }
        // Open encoder
        if (encoder == NULL) {
            ret = esp_audio_enc_open(&enc_cfg, &encoder);
            if (ret != ESP_AUDIO_ERR_OK) {
                ESP_LOGE(TAG, "Fail to open encoder ret: %d", ret);
                break;
            }
        }
        cur_heap_size = esp_get_free_heap_size();
        if (heap_start_size > cur_heap_size) {
            open_consumed_size = heap_start_size - cur_heap_size;
        }
        esp_audio_enc_info_t enc_info = {0};
        esp_audio_enc_get_info(encoder, &enc_info);
        if (enc_info.spec_info_len) {
            info->spec_info_size = enc_info.spec_info_len;
            info->spec_info = enc_info.codec_spec_info;
        }
        int read_size = 0;
        int out_size = 0;
        int frame_size = (info->bits_per_sample * info->channel) >> 3;
        // Get frame_size
        esp_audio_enc_get_frame_size(encoder, &read_size, &out_size);
        if (frame_size == read_size) {
            read_size *= 256;
            out_size *= 256;
        }
        read_buf = malloc(read_size);
        write_buf = malloc(out_size);
        if (read_buf == NULL || write_buf == NULL) {
            break;
        }
        esp_audio_enc_in_frame_t in_frame = {
            .buffer = read_buf,
            .len = read_size,
        };
        esp_audio_enc_out_frame_t out_frame = {
            .buffer = write_buf,
            .len = out_size,
        };
        uint64_t encode_time = 0;
        uint32_t total_pcm_size = 0;
        uint32_t total_encoded_size = 0;
        int max_process_heap = 0;
        while (1) {
            // Read PCM data
            if (data_cfg->read(read_buf, read_size) == 0) {
                break;
            }
            uint64_t start = esp_timer_get_time();
            heap_start_size = esp_get_free_heap_size();
            ret = esp_audio_enc_process(encoder, &in_frame, &out_frame);
            cur_heap_size = esp_get_free_heap_size();
            if (cur_heap_size < heap_start_size) {
                int process_consumed = heap_start_size - cur_heap_size;
                if (process_consumed > max_process_heap) {
                    max_process_heap = process_consumed;
                }
            }
            encode_time += esp_timer_get_time() - start;
            if (ret != ESP_AUDIO_ERR_OK) {
                ESP_LOGE(TAG, "Fail to encoder data ret %d", ret);
                break;
            }
            // Write encoded data
            data_cfg->write(write_buf, out_frame.encoded_bytes);
            total_pcm_size += read_size;
            total_encoded_size += out_frame.encoded_bytes;
        }
        if (ret == ESP_AUDIO_ERR_OK) {
            // Calculate performance
            float cpu_usage = (float)encode_time / 10 / out_frame.pts;
            ESP_LOGI(TAG, "Encoder for %s cpu: %.2f%%", esp_audio_codec_get_name(type), cpu_usage);
            float compress_ratio = (float)total_encoded_size * 100 / total_pcm_size;
            ESP_LOGI(TAG, "Encoder %s compress ratio: %.2f%% heap usage: %d", esp_audio_codec_get_name(type), compress_ratio,
                     open_consumed_size + max_process_heap);
        }

    } while (0);
    if (need_reset) {
        esp_audio_enc_reset(encoder);
    } else {
        if (encoder) {
            esp_audio_enc_close(encoder);
            encoder = NULL;
        }
        esp_audio_enc_unregister_default();
    }
    audio_enc_hd = encoder;
    if (read_buf) {
        free(read_buf);
    }
    if (write_buf) {
        free(write_buf);
    }
    return ret;
}

TEST_CASE("AAC Encoder use Common API", CODEC_TEST_MODULE_NAME)
{
    // Backup original heap size
    int heap_size = esp_get_free_heap_size();
    // Register AAC encoder
    TEST_ESP_OK(esp_aac_enc_register());
    // Configuration for AAC encoder
    esp_aac_enc_config_t aac_cfg = ESP_AAC_ENC_CONFIG_DEFAULT();
    esp_audio_enc_config_t enc_cfg = {
        .type = ESP_AUDIO_TYPE_AAC,
        .cfg = &aac_cfg,
        .cfg_sz = sizeof(aac_cfg)};
    // Open encoder
    esp_audio_enc_handle_t encoder = NULL;
    TEST_ESP_OK(esp_audio_enc_open(&enc_cfg, &encoder));

    // Get needed buffer size and prepare memory
    int pcm_size = 0, raw_size = 0;
    esp_audio_enc_get_frame_size(encoder, &pcm_size, &raw_size);
    TEST_ASSERT_GREATER_THAN(0, pcm_size);
    TEST_ASSERT_GREATER_THAN(0, raw_size);
    uint8_t *pcm_data = malloc(MAX_ENCODED_FRAMES * pcm_size);
    uint8_t *raw_data = malloc(raw_size);
    TEST_ASSERT_NOT_NULL(pcm_data);
    TEST_ASSERT_NOT_NULL(raw_data);
    // Generate test pcm data
    audio_info_t aud_info = {
        .sample_rate = aac_cfg.sample_rate,
        .bits_per_sample = aac_cfg.bits_per_sample,
        .channel = aac_cfg.channel,
    };
    audio_codec_gen_pcm(&aud_info, pcm_data, MAX_ENCODED_FRAMES * pcm_size);

    // Do encoding
    for (int i = 0; i < MAX_ENCODED_FRAMES; i++) {
        esp_audio_enc_in_frame_t in_frame = {
            .buffer = pcm_data + pcm_size * i,
            .len = pcm_size,
        };
        esp_audio_enc_out_frame_t out_frame = {
            .buffer = raw_data,
            .len = raw_size,
        };
        TEST_ESP_OK(esp_audio_enc_process(encoder, &in_frame, &out_frame));
        TEST_ASSERT_GREATER_THAN(0, out_frame.encoded_bytes);
    }
    // Clearup resources
    esp_audio_enc_close(encoder);
    free(pcm_data);
    free(raw_data);
    esp_audio_enc_unregister(ESP_AUDIO_TYPE_AAC);
    TEST_ASSERT_EQUAL_INT(heap_size, (int)esp_get_free_heap_size());
}

TEST_CASE("AAC Encoder use Encoder API directly", CODEC_TEST_MODULE_NAME)
{
    // Backup original heap size
    int heap_size = esp_get_free_heap_size();

    esp_aac_enc_config_t aac_cfg = ESP_AAC_ENC_CONFIG_DEFAULT();
    esp_audio_enc_handle_t encoder = NULL;
    TEST_ESP_OK(esp_aac_enc_open(&aac_cfg, sizeof(esp_aac_enc_config_t), &encoder));

    // Get needed buffer size and prepare memory
    int pcm_size = 0, raw_size = 0;
    esp_aac_enc_get_frame_size(encoder, &pcm_size, &raw_size);
    TEST_ASSERT_GREATER_THAN(0, pcm_size);
    TEST_ASSERT_GREATER_THAN(0, raw_size);
    uint8_t *pcm_data = malloc(MAX_ENCODED_FRAMES * pcm_size);
    uint8_t *raw_data = malloc(raw_size);
    TEST_ASSERT_NOT_NULL(pcm_data);
    TEST_ASSERT_NOT_NULL(raw_data);

    // Generate test pcm data
    audio_info_t aud_info = {
        .sample_rate = aac_cfg.sample_rate,
        .bits_per_sample = aac_cfg.bits_per_sample,
        .channel = aac_cfg.channel,
    };
    audio_codec_gen_pcm(&aud_info, pcm_data, MAX_ENCODED_FRAMES * pcm_size);

    // Do encoding
    for (int i = 0; i < MAX_ENCODED_FRAMES; i++) {
        esp_audio_enc_in_frame_t in_frame = {
            .buffer = pcm_data + pcm_size * i,
            .len = pcm_size,
        };
        esp_audio_enc_out_frame_t out_frame = {
            .buffer = raw_data,
            .len = raw_size,
        };
        TEST_ESP_OK(esp_aac_enc_process(encoder, &in_frame, &out_frame));
        TEST_ASSERT_GREATER_THAN(0, out_frame.encoded_bytes);
    }

    // Clear up resources
    esp_aac_enc_close(encoder);
    free(pcm_data);
    free(raw_data);
    TEST_ASSERT_EQUAL_INT(heap_size, (int)esp_get_free_heap_size());
}

TEST_CASE("Encoder query frame information test", CODEC_TEST_MODULE_NAME)
{
    esp_audio_enc_register_default();
    // test common
    enc_all_cfg_t all_cfg = {0};
    esp_audio_type_t type = ESP_AUDIO_TYPE_AAC;
    esp_audio_enc_config_t enc_cfg = {
        .type = type,
        .cfg = &all_cfg,
    };
    audio_info_t info = {
        .sample_rate = 44100,
        .channel = 2,
        .bits_per_sample = 16,
    };
    get_encoder_config(type, &enc_cfg, &info);
    void *enc_hd = NULL;
    int in_size = 0;
    int out_size = 0;
    int prev_out_size = 0;
    esp_audio_enc_frame_info_t frame_info = {0};
    esp_audio_enc_get_frame_info_by_cfg(&enc_cfg, &frame_info);
    esp_audio_enc_open(&enc_cfg, &enc_hd);
    esp_audio_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_EQUAL_INT(frame_info.in_frame_size, in_size);
    TEST_ASSERT_EQUAL_INT(frame_info.out_frame_size, out_size);
    esp_audio_enc_close(enc_hd);

    // test aac
    esp_aac_enc_config_t aac_cfg = ESP_AAC_ENC_CONFIG_DEFAULT();
    esp_aac_enc_get_frame_info_by_cfg(&aac_cfg, &frame_info);
    esp_aac_enc_open(&aac_cfg, sizeof(esp_aac_enc_config_t), &enc_hd);
    esp_aac_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_EQUAL_INT(frame_info.in_frame_size, in_size);
    TEST_ASSERT_EQUAL_INT(frame_info.out_frame_size, out_size);
    esp_aac_enc_close(enc_hd);

    // test adpcm
    esp_adpcm_enc_config_t adpcm_cfg = ESP_ADPCM_ENC_CONFIG_DEFAULT();
    esp_adpcm_enc_get_frame_info_by_cfg(&adpcm_cfg, &frame_info);
    esp_adpcm_enc_open(&adpcm_cfg, sizeof(esp_adpcm_enc_config_t), &enc_hd);
    esp_adpcm_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_EQUAL_INT(frame_info.in_frame_size, in_size);
    TEST_ASSERT_EQUAL_INT(frame_info.out_frame_size, out_size);
    esp_adpcm_enc_close(enc_hd);

    // test alac
    esp_alac_enc_config_t alac_cfg = ESP_ALAC_ENC_CONFIG_DEFAULT();
    esp_alac_enc_get_frame_info_by_cfg(&alac_cfg, &frame_info);
    esp_alac_enc_open(&alac_cfg, sizeof(esp_alac_enc_config_t), &enc_hd);
    esp_alac_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_EQUAL_INT(frame_info.in_frame_size, in_size);
    TEST_ASSERT_EQUAL_INT(frame_info.out_frame_size, out_size);
    esp_alac_enc_close(enc_hd);

    // test amrnb
    esp_amrnb_enc_config_t amrnb_cfg = ESP_AMRNB_ENC_CONFIG_DEFAULT();
    esp_amrnb_enc_get_frame_info_by_cfg(&amrnb_cfg, &frame_info);
    esp_amrnb_enc_open(&amrnb_cfg, sizeof(esp_amrnb_enc_config_t), &enc_hd);
    esp_amrnb_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_EQUAL_INT(frame_info.in_frame_size, in_size);
    TEST_ASSERT_EQUAL_INT(frame_info.out_frame_size, out_size);
    prev_out_size = out_size;
    TEST_ASSERT_EQUAL(ESP_AUDIO_ERR_OK, esp_amrnb_enc_set_bitrate(enc_hd, 7400));
    esp_amrnb_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_NOT_EQUAL(prev_out_size, out_size);
    esp_amrnb_enc_close(enc_hd);

    // test amrwb
    esp_amrwb_enc_config_t amrwb_cfg = ESP_AMRWB_ENC_CONFIG_DEFAULT();
    esp_amrwb_enc_get_frame_info_by_cfg(&amrwb_cfg, &frame_info);
    esp_amrwb_enc_open(&amrwb_cfg, sizeof(esp_amrwb_enc_config_t), &enc_hd);
    esp_amrwb_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_EQUAL_INT(frame_info.in_frame_size, in_size);
    TEST_ASSERT_EQUAL_INT(frame_info.out_frame_size, out_size);
    prev_out_size = out_size;
    TEST_ASSERT_EQUAL(ESP_AUDIO_ERR_OK, esp_amrwb_enc_set_bitrate(enc_hd, 23050));
    esp_amrwb_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_NOT_EQUAL(prev_out_size, out_size);
    esp_amrwb_enc_close(enc_hd);

    // test g711
    esp_g711_enc_config_t g711_cfg = ESP_G711_ENC_CONFIG_DEFAULT();
    esp_g711_enc_get_frame_info_by_cfg(&g711_cfg, &frame_info);
    esp_g711a_enc_open(&g711_cfg, sizeof(esp_g711_enc_config_t), &enc_hd);
    esp_g711_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_EQUAL_INT(frame_info.in_frame_size, in_size);
    TEST_ASSERT_EQUAL_INT(frame_info.out_frame_size, out_size);
    esp_g711_enc_close(enc_hd);

    // test opus
    esp_opus_enc_config_t opus_cfg = ESP_OPUS_ENC_CONFIG_DEFAULT();
    esp_opus_enc_get_frame_info_by_cfg(&opus_cfg, &frame_info);
    esp_opus_enc_open(&opus_cfg, sizeof(esp_opus_enc_config_t), &enc_hd);
    esp_opus_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_EQUAL_INT(frame_info.in_frame_size, in_size);
    TEST_ASSERT_EQUAL_INT(frame_info.out_frame_size, out_size);
    prev_out_size = out_size;
    TEST_ASSERT_EQUAL(ESP_AUDIO_ERR_OK, esp_opus_enc_set_bitrate(enc_hd, 60000));
    esp_opus_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_NOT_EQUAL(prev_out_size, out_size);
    esp_opus_enc_close(enc_hd);

    // test pcm
    esp_pcm_enc_config_t pcm_cfg = ESP_PCM_ENC_CONFIG_DEFAULT();
    esp_pcm_enc_get_frame_info_by_cfg(&pcm_cfg, &frame_info);
    esp_pcm_enc_open(&pcm_cfg, sizeof(esp_pcm_enc_config_t), &enc_hd);
    esp_pcm_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_EQUAL_INT(frame_info.in_frame_size, in_size);
    TEST_ASSERT_EQUAL_INT(frame_info.out_frame_size, out_size);
    esp_pcm_enc_close(enc_hd);

    // test sbc
    esp_sbc_enc_config_t sbc_cfg = ESP_SBC_STD_ENC_CONFIG_DEFAULT();
    esp_sbc_enc_get_frame_info_by_cfg(&sbc_cfg, &frame_info);
    esp_sbc_enc_open(&sbc_cfg, sizeof(esp_sbc_enc_config_t), &enc_hd);
    esp_sbc_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_EQUAL_INT(frame_info.in_frame_size, in_size);
    TEST_ASSERT_EQUAL_INT(frame_info.out_frame_size, out_size);
    prev_out_size = out_size;
    TEST_ASSERT_EQUAL(ESP_AUDIO_ERR_OK, esp_sbc_enc_set_bitrate(enc_hd, 200000));
    esp_sbc_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_NOT_EQUAL(prev_out_size, out_size);
    esp_sbc_enc_close(enc_hd);

    // test lc3
    esp_lc3_enc_config_t lc3_cfg = ESP_LC3_ENC_CONFIG_DEFAULT();
    esp_lc3_enc_get_frame_info_by_cfg(&lc3_cfg, &frame_info);
    esp_lc3_enc_open(&lc3_cfg, sizeof(esp_lc3_enc_config_t), &enc_hd);
    esp_lc3_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_EQUAL_INT(frame_info.in_frame_size, in_size);
    TEST_ASSERT_EQUAL_INT(frame_info.out_frame_size, out_size);
    prev_out_size = out_size;
    TEST_ASSERT_EQUAL(ESP_AUDIO_ERR_OK, esp_lc3_enc_set_bitrate(enc_hd, 64000));
    esp_lc3_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_NOT_EQUAL(prev_out_size, out_size);
    esp_lc3_enc_close(enc_hd);

    // test g722
    esp_g722_enc_config_t g722_cfg = ESP_G722_ENC_CONFIG_DEFAULT();
    esp_g722_enc_get_frame_info_by_cfg(&g722_cfg, &frame_info);
    esp_g722_enc_open(&g722_cfg, sizeof(esp_g722_enc_config_t), &enc_hd);
    esp_g722_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_EQUAL_INT(frame_info.in_frame_size, in_size);
    TEST_ASSERT_EQUAL_INT(frame_info.out_frame_size, out_size);
    prev_out_size = out_size;
    TEST_ASSERT_EQUAL(ESP_AUDIO_ERR_OK, esp_g722_enc_set_bitrate(enc_hd, 48000));
    esp_g722_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_NOT_EQUAL(prev_out_size, out_size);
    esp_g722_enc_close(enc_hd);

    // test g726
    esp_g726_enc_config_t g726_cfg = ESP_G726_ENC_CONFIG_DEFAULT();
    esp_g726_enc_get_frame_info_by_cfg(&g726_cfg, &frame_info);
    esp_g726_enc_open(&g726_cfg, sizeof(esp_g726_enc_config_t), &enc_hd);
    esp_g726_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_EQUAL_INT(frame_info.in_frame_size, in_size);
    TEST_ASSERT_EQUAL_INT(frame_info.out_frame_size, out_size);
    prev_out_size = out_size;
    TEST_ASSERT_EQUAL(ESP_AUDIO_ERR_OK, esp_g726_enc_set_bitrate(enc_hd, 16000));
    esp_g726_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_NOT_EQUAL(prev_out_size, out_size);
    esp_g726_enc_close(enc_hd);

    // test ms adpcm
    esp_ms_adpcm_enc_config_t ms_adpcm_cfg = ESP_MS_ADPCM_ENC_CONFIG_DEFAULT();
    esp_ms_adpcm_enc_get_frame_info_by_cfg(&ms_adpcm_cfg, &frame_info);
    esp_ms_adpcm_enc_open(&ms_adpcm_cfg, sizeof(esp_ms_adpcm_enc_config_t), &enc_hd);
    esp_ms_adpcm_enc_get_frame_size(enc_hd, &in_size, &out_size);
    TEST_ASSERT_EQUAL_INT(frame_info.in_frame_size, in_size);
    TEST_ASSERT_EQUAL_INT(frame_info.out_frame_size, out_size);
    esp_ms_adpcm_enc_close(enc_hd);

    esp_audio_enc_unregister_default();
}

TEST_CASE("Encoder bitrate test", CODEC_TEST_MODULE_NAME)
{
    esp_audio_enc_register_default();
    // test common
    enc_all_cfg_t all_cfg = {0};
    esp_audio_type_t type = ESP_AUDIO_TYPE_AAC;
    esp_audio_enc_config_t enc_cfg = {
        .type = type,
        .cfg = &all_cfg,
    };
    audio_info_t info = {
        .sample_rate = 44100,
        .channel = 2,
        .bits_per_sample = 16,
    };
    get_encoder_config(type, &enc_cfg, &info);
    esp_audio_enc_info_t enc_info = {0};
    esp_audio_enc_handle_t enc_hd = NULL;
    esp_audio_enc_open(&enc_cfg, &enc_hd);
    TEST_ASSERT_NOT_NULL(enc_hd);
    TEST_ASSERT_EQUAL(esp_audio_enc_set_bitrate(enc_hd, 40000), ESP_AUDIO_ERR_OK);
    TEST_ASSERT_EQUAL(esp_audio_enc_get_info(enc_hd, &enc_info), ESP_AUDIO_ERR_OK);
    TEST_ASSERT_EQUAL(enc_info.bitrate, 40000);
    esp_audio_enc_close(enc_hd);

    // test aac
    esp_aac_enc_config_t aac_cfg = ESP_AAC_ENC_CONFIG_DEFAULT();
    esp_aac_enc_open(&aac_cfg, sizeof(esp_aac_enc_config_t), &enc_hd);
    TEST_ASSERT_NOT_NULL(enc_hd);
    TEST_ASSERT_EQUAL(esp_aac_enc_set_bitrate(enc_hd, 40000), ESP_AUDIO_ERR_OK);
    TEST_ASSERT_EQUAL(esp_aac_enc_get_info(enc_hd, &enc_info), ESP_AUDIO_ERR_OK);
    TEST_ASSERT_EQUAL(enc_info.bitrate, 40000);
    esp_aac_enc_close(enc_hd);

    esp_amrnb_enc_config_t amrnb_cfg = ESP_AMRNB_ENC_CONFIG_DEFAULT();
    esp_amrnb_enc_open(&amrnb_cfg, sizeof(esp_amrnb_enc_config_t), &enc_hd);
    TEST_ASSERT_NOT_NULL(enc_hd);
    TEST_ASSERT_EQUAL(esp_amrnb_enc_set_bitrate(enc_hd, 4750), ESP_AUDIO_ERR_OK);
    TEST_ASSERT_EQUAL(esp_amrnb_enc_get_info(enc_hd, &enc_info), ESP_AUDIO_ERR_OK);
    TEST_ASSERT_EQUAL(enc_info.bitrate, 4750);
    esp_amrnb_enc_close(enc_hd);

    esp_amrwb_enc_config_t amrwb_cfg = ESP_AMRWB_ENC_CONFIG_DEFAULT();
    esp_amrwb_enc_open(&amrwb_cfg, sizeof(esp_amrwb_enc_config_t), &enc_hd);
    TEST_ASSERT_NOT_NULL(enc_hd);
    TEST_ASSERT_EQUAL(esp_amrwb_enc_set_bitrate(enc_hd, 6600), ESP_AUDIO_ERR_OK);
    TEST_ASSERT_EQUAL(esp_amrwb_enc_get_info(enc_hd, &enc_info), ESP_AUDIO_ERR_OK);
    TEST_ASSERT_EQUAL(enc_info.bitrate, 6600);
    esp_amrwb_enc_close(enc_hd);

    esp_opus_enc_config_t opus_cfg = ESP_OPUS_ENC_CONFIG_DEFAULT();
    esp_opus_enc_open(&opus_cfg, sizeof(esp_opus_enc_config_t), &enc_hd);
    TEST_ASSERT_NOT_NULL(enc_hd);
    TEST_ASSERT_EQUAL(esp_opus_enc_set_bitrate(enc_hd, 50000), ESP_AUDIO_ERR_OK);
    TEST_ASSERT_EQUAL(esp_opus_enc_get_info(enc_hd, &enc_info), ESP_AUDIO_ERR_OK);
    TEST_ASSERT_EQUAL(enc_info.bitrate, 50000);
    esp_opus_enc_close(enc_hd);

    esp_sbc_enc_config_t sbc_cfg = ESP_SBC_STD_ENC_CONFIG_DEFAULT();
    esp_sbc_enc_open(&sbc_cfg, sizeof(esp_sbc_enc_config_t), &enc_hd);
    TEST_ASSERT_NOT_NULL(enc_hd);
    TEST_ASSERT_EQUAL(esp_sbc_enc_set_bitrate(enc_hd, 90000), ESP_AUDIO_ERR_OK);
    TEST_ASSERT_EQUAL(esp_sbc_enc_get_info(enc_hd, &enc_info), ESP_AUDIO_ERR_OK);
    esp_sbc_enc_close(enc_hd);

    esp_lc3_enc_config_t lc3_cfg = ESP_LC3_ENC_CONFIG_DEFAULT();
    esp_lc3_enc_open(&lc3_cfg, sizeof(esp_lc3_enc_config_t), &enc_hd);
    TEST_ASSERT_NOT_NULL(enc_hd);
    TEST_ASSERT_EQUAL(esp_lc3_enc_set_bitrate(enc_hd, 50000), ESP_AUDIO_ERR_OK);
    TEST_ASSERT_EQUAL(esp_lc3_enc_get_info(enc_hd, &enc_info), ESP_AUDIO_ERR_OK);
    TEST_ASSERT_EQUAL(enc_info.bitrate, 50000);
    esp_lc3_enc_close(enc_hd);

    esp_g722_enc_config_t g722_cfg = ESP_G722_ENC_CONFIG_DEFAULT();
    esp_g722_enc_open(&g722_cfg, sizeof(esp_g722_enc_config_t), &enc_hd);
    TEST_ASSERT_NOT_NULL(enc_hd);
    TEST_ASSERT_EQUAL(esp_g722_enc_set_bitrate(enc_hd, 56000), ESP_AUDIO_ERR_OK);
    TEST_ASSERT_EQUAL(esp_g722_enc_get_info(enc_hd, &enc_info), ESP_AUDIO_ERR_OK);
    TEST_ASSERT_EQUAL(enc_info.bitrate, 56000);
    esp_g722_enc_close(enc_hd);

    esp_g726_enc_config_t g726_cfg = ESP_G726_ENC_CONFIG_DEFAULT();
    esp_g726_enc_open(&g726_cfg, sizeof(esp_g726_enc_config_t), &enc_hd);
    TEST_ASSERT_NOT_NULL(enc_hd);
    TEST_ASSERT_EQUAL(esp_g726_enc_set_bitrate(enc_hd, 16000), ESP_AUDIO_ERR_OK);
    TEST_ASSERT_EQUAL(esp_g726_enc_get_info(enc_hd, &enc_info), ESP_AUDIO_ERR_OK);
    TEST_ASSERT_EQUAL(enc_info.bitrate, 16000);
    esp_g726_enc_close(enc_hd);

    esp_audio_enc_unregister_default();
}

TEST_CASE("Encoder query type", CODEC_TEST_MODULE_NAME)
{
    TEST_ASSERT_EQUAL(esp_audio_enc_check_audio_type(ESP_AUDIO_TYPE_AMRNB), ESP_AUDIO_ERR_NOT_SUPPORT);
    esp_audio_enc_register_default();
    TEST_ASSERT_EQUAL(esp_audio_enc_check_audio_type(ESP_AUDIO_TYPE_AMRNB), ESP_AUDIO_ERR_OK);
    esp_audio_enc_unregister_default();
}
