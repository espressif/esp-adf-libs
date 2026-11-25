/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO., LTD
 * SPDX-License-Identifier: LicenseRef-Espressif-Modified-MIT
 *
 * See LICENSE file for details.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_audio_enc.h"
#include "esp_audio_types.h"

#ifdef __cplusplus
extern "C" {
#endif  /* __cplusplus */

/**
 * @brief  ITU-T G.726 encoder configuration
 */
typedef struct {
    uint32_t  sample_rate;      /*!< Support sample rate(Hz) : 8000 */
    uint8_t   channel;          /*!< Support channel : mono */
    uint8_t   bits_per_sample;  /*!< Support bits per sample : 16 bit */
    uint32_t  bitrate;          /*!< Support bitrate(bps): 16000, 24000, 32000, or 40000 */
    bool      packed;           /*!< If true, pack 2/3/4/5-bit codes into bytes (RFC 3551 MSB-first).
                                     If false, store one code in each byte */
    uint8_t   frame_duration;   /*!< The frame duration of audio, unit: ms */
} esp_g726_enc_config_t;

#define ESP_G726_ENC_CONFIG_DEFAULT() {            \
    .sample_rate     = ESP_AUDIO_SAMPLE_RATE_8K,   \
    .bits_per_sample = ESP_AUDIO_BIT16,            \
    .channel         = ESP_AUDIO_MONO,             \
    .bitrate         = 32000,                      \
    .packed          = true,                       \
    .frame_duration  = 20,                         \
}

/**
 * @brief  Register G.726 encoder with the common `esp_audio_enc` module
 *
 * @return
 *       - ESP_AUDIO_ERR_OK                 On success
 *       - ESP_AUDIO_ERR_MEM_LACK           Fail to allocate registration resources
 *       - ESP_AUDIO_ERR_INVALID_PARAMETER  Invalid parameter
 */
esp_audio_err_t esp_g726_enc_register(void);

/**
 * @brief  Query frame information from encoder configuration
 *
 * @param[in]   cfg         G.726 encoder configuration
 * @param[out]  frame_info  Input/output frame sizes and alignment hints
 *
 * @return
 *       - ESP_AUDIO_ERR_OK                 On success
 *       - ESP_AUDIO_ERR_INVALID_PARAMETER  Invalid configuration or NULL pointer
 */
esp_audio_err_t esp_g726_enc_get_frame_info_by_cfg(void *cfg, esp_audio_enc_frame_info_t *frame_info);

/**
 * @brief  Create G.726 encoder handle through encoder configuration
 *
 * @param[in]   cfg     G.726 encoder configuration
 * @param[in]   cfg_sz  Size of `esp_g726_enc_config_t`
 * @param[out]  enc_hd  Encoder handle; set to NULL on failure
 *
 * @return
 *       - ESP_AUDIO_ERR_OK                 On success
 *       - ESP_AUDIO_ERR_FAIL               Encoder initialization failed
 *       - ESP_AUDIO_ERR_MEM_LACK           Failed to allocate memory
 *       - ESP_AUDIO_ERR_INVALID_PARAMETER  Invalid configuration or NULL pointer
 */
esp_audio_err_t esp_g726_enc_open(void *cfg, uint32_t cfg_sz, void **enc_hd);

/**
 * @brief  Set the encoded bit rate and re-initialize encoder state
 *
 * @param[in]  enc_hd   The G.726 encoder handle
 * @param[in]  bitrate  Target bit rate (bps); must be 16000, 24000, 32000, or 40000
 *
 * @return
 *       - ESP_AUDIO_ERR_OK                 On success
 *       - ESP_AUDIO_ERR_INVALID_PARAMETER  Invalid handle or bitrate
 */
esp_audio_err_t esp_g726_enc_set_bitrate(void *enc_hd, int bitrate);

/**
 * @brief  Get the input PCM size and recommended output buffer size for one encoded frame
 *
 * @param[in]   enc_hd    The G.726 encoder handle
 * @param[out]  in_size   One-frame PCM size in bytes (mono 16-bit)
 * @param[out]  out_size  Recommended encoded output buffer size in bytes for that frame
 *
 * @return
 *       - ESP_AUDIO_ERR_OK                 On success
 *       - ESP_AUDIO_ERR_INVALID_PARAMETER  Invalid pointer
 */
esp_audio_err_t esp_g726_enc_get_frame_size(void *enc_hd, int *in_size, int *out_size);

/**
 * @brief  Encode one or multiple G.726 frames; frame count follows input length
 *
 * @param[in]      enc_hd     The G.726 encoder handle
 * @param[in]      in_frame   Input PCM buffer and length
 * @param[in,out]  out_frame  Output buffer; `encoded_bytes` is filled on success
 *
 * @return
 *       - ESP_AUDIO_ERR_OK                 On success
 *       - ESP_AUDIO_ERR_FAIL               Encode error
 *       - ESP_AUDIO_ERR_BUFF_NOT_ENOUGH    Output buffer too small
 *       - ESP_AUDIO_ERR_INVALID_PARAMETER  Invalid parameter
 */
esp_audio_err_t esp_g726_enc_process(void *enc_hd, esp_audio_enc_in_frame_t *in_frame,
                                     esp_audio_enc_out_frame_t *out_frame);

/**
 * @brief  Get G.726 encoder information from encoder handle
 *
 * @param[in]   enc_hd    The G.726 encoder handle
 * @param[out]  enc_info  Sample rate, channels, bits per sample, and bit rate
 *
 * @return
 *       - ESP_AUDIO_ERR_OK                 On success
 *       - ESP_AUDIO_ERR_INVALID_PARAMETER  Invalid parameter
 */
esp_audio_err_t esp_g726_enc_get_info(void *enc_hd, esp_audio_enc_info_t *enc_info);

/**
 * @brief  Reset G.726 encoder to initial state without freeing the handle
 *
 * @param[in]  enc_hd  The G.726 encoder handle
 *
 * @return
 *       - ESP_AUDIO_ERR_OK                 On success
 *       - ESP_AUDIO_ERR_INVALID_PARAMETER  Invalid handle
 */
esp_audio_err_t esp_g726_enc_reset(void *enc_hd);

/**
 * @brief  Deinitialize G.726 encoder and release resources
 *
 * @param[in]  enc_hd  The G.726 encoder handle
 */
void esp_g726_enc_close(void *enc_hd);

#ifdef __cplusplus
}
#endif  /* __cplusplus */
