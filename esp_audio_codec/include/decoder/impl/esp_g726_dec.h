/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO., LTD
 * SPDX-License-Identifier: LicenseRef-Espressif-Modified-MIT
 *
 * See LICENSE file for details.
 */

#pragma once

#include <stdbool.h>
#include "esp_audio_dec_reg.h"

#ifdef __cplusplus
extern "C" {
#endif  /* __cplusplus */

/**
 * @brief  G.726 decoder configuration
 */
typedef struct {
    int32_t  sample_rate;  /*!< Expected decoded PCM sample rate (Hz); use 8000 */
    int32_t  bitrate;      /*!< Encoded bit rate (bps); must be 16000, 24000, 32000, or 40000 */
    bool     packed;       /*!< Set if the stream uses packed 2/3/4/5-bit codes; must match encoder */
} esp_g726_dec_cfg_t;

/**
 * @brief  Default decoder operations for G.726
 */
#define ESP_G726_DEC_DEFAULT_OPS() {  \
    .open   = esp_g726_dec_open,      \
    .decode = esp_g726_dec_decode,    \
    .close  = esp_g726_dec_close,     \
}

/**
 * @brief  Register G.726 decoder
 *
 * @return
 *       - ESP_AUDIO_ERR_OK        On success
 *       - ESP_AUDIO_ERR_MEM_LACK  Fail to allocate memory
 */
esp_audio_err_t esp_g726_dec_register(void);

/**
 * @brief  Open G.726 decoder
 *
 * @param[in]   cfg         Pointer to `esp_g726_dec_cfg_t`
 * @param[in]   cfg_sz      Size of `esp_g726_dec_cfg_t`
 * @param[out]  dec_handle  The G.726 decoder handle
 *
 * @return
 *       - ESP_AUDIO_ERR_OK                 On success
 *       - ESP_AUDIO_ERR_MEM_LACK           Fail to allocate memory
 *       - ESP_AUDIO_ERR_INVALID_PARAMETER  Invalid parameter
 */
esp_audio_err_t esp_g726_dec_open(void *cfg, uint32_t cfg_sz, void **dec_handle);

/**
 * @brief  Decode G.726 encoded data
 *
 * @param[in]      dec_handle  Decoder handle
 * @param[in,out]  raw         Raw G.726 data to be decoded; `consumed` is updated on success
 * @param[in,out]  frame       Decoded PCM frame buffer; `needed_size` is set when output buffer is too small
 * @param[out]     dec_info    Decoder information
 *
 * @return
 *       - ESP_AUDIO_ERR_OK                 On success
 *       - ESP_AUDIO_ERR_INVALID_PARAMETER  Invalid parameter
 *       - ESP_AUDIO_ERR_DATA_LACK          Not enough input data for one decode step
 *       - ESP_AUDIO_ERR_BUFF_NOT_ENOUGH    Output buffer too small for decoded PCM
 *       - ESP_AUDIO_ERR_FAIL               Decode failed
 */
esp_audio_err_t esp_g726_dec_decode(void *dec_handle, esp_audio_dec_in_raw_t *raw, esp_audio_dec_out_frame_t *frame,
                                    esp_audio_dec_info_t *dec_info);

/**
 * @brief  Reset G.726 decoder to its initial state without destroying the handle
 *
 * @param[in]  dec_handle  Decoder handle
 *
 * @return
 *       - ESP_AUDIO_ERR_OK                 On success
 *       - ESP_AUDIO_ERR_INVALID_PARAMETER  Invalid parameter
 */
esp_audio_err_t esp_g726_dec_reset(void *dec_handle);

/**
 * @brief  Close G.726 decoder
 *
 * @param[in]  dec_handle  Decoder handle
 *
 * @return
 *       - ESP_AUDIO_ERR_OK  On success
 */
esp_audio_err_t esp_g726_dec_close(void *dec_handle);

#ifdef __cplusplus
}
#endif  /* __cplusplus */
