/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO., LTD
 * SPDX-License-Identifier: LicenseRef-Espressif-Modified-MIT
 */

#pragma once

#include <stdint.h>
#include "esp_audio_enc.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Microsoft ADPCM encoder configuration
 *
 * This encoder always writes predictor coefficient pair 0 (`bPred` = 0): the
 * prediction is the previous sample. It does not search the other six pairs.
 * The decoder still accepts all seven pairs, so streams from other encoders
 * can be decoded. `block_size` is at most 4096.
 */
typedef struct {
    uint32_t sample_rate;      /*!< PCM sample rate (Hz) */
    uint8_t  channel;          /*!< Channel number: 1 or 2 */
    uint8_t  bits_per_sample;  /*!< PCM bits per sample. Only 16 is supported */
    uint16_t block_size;       /*!< Encoded block size in bytes, for example 256 or 1024. At most 4096 */
} esp_ms_adpcm_enc_config_t;

#define ESP_MS_ADPCM_ENC_CONFIG_DEFAULT() {  \
    .sample_rate     = 16000,                \
    .channel         = ESP_AUDIO_MONO,       \
    .bits_per_sample = ESP_AUDIO_BIT16,      \
    .block_size      = 256,                  \
}

/**
 * @brief  Register Microsoft ADPCM encoder
 *
 * @return
 *       - ESP_AUDIO_ERR_OK        On success
 *       - ESP_AUDIO_ERR_MEM_LACK  Fail to allocate memory
 */
esp_audio_err_t esp_ms_adpcm_enc_register(void);

/**
 * @brief  Query frame information from encoder configuration
 *
 * @param[in]   cfg         Microsoft ADPCM encoder configuration
 * @param[out]  frame_info  Input/output frame sizes
 *
 * @return
 *       - ESP_AUDIO_ERR_OK                 On success
 *       - ESP_AUDIO_ERR_INVALID_PARAMETER  Invalid configuration or NULL pointer
 */
esp_audio_err_t esp_ms_adpcm_enc_get_frame_info_by_cfg(void *cfg, esp_audio_enc_frame_info_t *frame_info);

/**
 * @brief  Create Microsoft ADPCM encoder handle
 *
 * @param[in]   cfg     Encoder configuration
 * @param[in]   cfg_sz  Size of `esp_ms_adpcm_enc_config_t`
 * @param[out]  enc_hd  Encoder handle. Set to NULL on failure
 *
 * @return
 *       - ESP_AUDIO_ERR_OK                 On success
 *       - ESP_AUDIO_ERR_MEM_LACK           Fail to allocate memory
 *       - ESP_AUDIO_ERR_INVALID_PARAMETER  Invalid parameter
 */
esp_audio_err_t esp_ms_adpcm_enc_open(void *cfg, uint32_t cfg_sz, void **enc_hd);

/**
 * @brief  Get input PCM size and output block size for one frame
 *
 * @param[in]   enc_hd    Encoder handle
 * @param[out]  in_size   PCM bytes of one block
 * @param[out]  out_size  Encoded bytes of one block
 *
 * @return
 *       - ESP_AUDIO_ERR_OK                 On success
 *       - ESP_AUDIO_ERR_INVALID_PARAMETER  Invalid parameter
 */
esp_audio_err_t esp_ms_adpcm_enc_get_frame_size(void *enc_hd, int *in_size, int *out_size);

/**
 * @brief  Encode one or more Microsoft ADPCM blocks
 *
 * @param[in]      enc_hd     Encoder handle
 * @param[in]      in_frame   Input PCM. Length must be a multiple of one block
 * @param[in,out]  out_frame  Output buffer. `encoded_bytes` is set on success
 *
 * @return
 *       - ESP_AUDIO_ERR_OK                 On success
 *       - ESP_AUDIO_ERR_FAIL               Encode error
 *       - ESP_AUDIO_ERR_BUFF_NOT_ENOUGH    Output buffer too small
 *       - ESP_AUDIO_ERR_INVALID_PARAMETER  Invalid parameter
 */
esp_audio_err_t esp_ms_adpcm_enc_process(void *enc_hd, esp_audio_enc_in_frame_t *in_frame,
                                         esp_audio_enc_out_frame_t *out_frame);

/**
 * @brief  Get encoder information
 *
 * @param[in]   enc_hd    Encoder handle
 * @param[out]  enc_info  Sample rate, channels, bits per sample, and bit rate
 *
 * @return
 *       - ESP_AUDIO_ERR_OK                 On success
 *       - ESP_AUDIO_ERR_INVALID_PARAMETER  Invalid parameter
 */
esp_audio_err_t esp_ms_adpcm_enc_get_info(void *enc_hd, esp_audio_enc_info_t *enc_info);

/**
 * @brief  Reset encoder step size without freeing the handle
 *
 * @param[in]  enc_hd  Encoder handle
 *
 * @return
 *       - ESP_AUDIO_ERR_OK                 On success
 *       - ESP_AUDIO_ERR_INVALID_PARAMETER  Invalid handle
 */
esp_audio_err_t esp_ms_adpcm_enc_reset(void *enc_hd);

/**
 * @brief  Close encoder and release resources
 *
 * @param[in]  enc_hd  Encoder handle
 */
void esp_ms_adpcm_enc_close(void *enc_hd);

#ifdef __cplusplus
}
#endif
