/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO., LTD
 * SPDX-License-Identifier: LicenseRef-Espressif-Modified-MIT
 */

#pragma once

#include <stdint.h>
#include "esp_audio_dec.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Microsoft ADPCM decoder configuration
 *
 * One block per channel is bPred (1 byte), iDelta (int16 LE), sample1 (int16 LE),
 * sample2 (int16 LE). Nibbles follow, interleaved by channel. PCM from the header
 * is emitted as sample2 then sample1. Only 4-bit codes and 16-bit PCM are supported.
 * WAVEFORMATEX cbSize extensions and fact chunks are not parsed.
 * `block_size` must hold the 7*channel header and must be at most 4096.
 */
typedef struct {
    uint32_t sample_rate;      /*!< Decoded PCM sample rate (Hz) */
    uint8_t  channel;          /*!< Channel number: 1 or 2 */
    uint8_t  bits_per_sample;  /*!< Encoded bits per sample. Only 4 is supported */
    uint16_t block_size;       /*!< Encoded block size in bytes. At most 4096 */
} esp_ms_adpcm_dec_cfg_t;

/**
 * @brief  Default decoder operations for Microsoft ADPCM
 */
#define ESP_MS_ADPCM_DEC_DEFAULT_OPS() {  \
    .open   = esp_ms_adpcm_dec_open,      \
    .decode = esp_ms_adpcm_dec_decode,    \
    .close  = esp_ms_adpcm_dec_close,     \
}

/**
 * @brief  Register Microsoft ADPCM decoder
 *
 * @return
 *       - ESP_AUDIO_ERR_OK        On success
 *       - ESP_AUDIO_ERR_MEM_LACK  Fail to allocate memory
 */
esp_audio_err_t esp_ms_adpcm_dec_register(void);

/**
 * @brief  Open Microsoft ADPCM decoder
 *
 * @param[in]   cfg         Pointer to `esp_ms_adpcm_dec_cfg_t`
 * @param[in]   cfg_sz      Size of `esp_ms_adpcm_dec_cfg_t`
 * @param[out]  dec_handle  Decoder handle
 *
 * @return
 *       - ESP_AUDIO_ERR_OK                 On success
 *       - ESP_AUDIO_ERR_MEM_LACK           Fail to allocate memory
 *       - ESP_AUDIO_ERR_INVALID_PARAMETER  Invalid parameter
 */
esp_audio_err_t esp_ms_adpcm_dec_open(void *cfg, uint32_t cfg_sz, void **dec_handle);

/**
 * @brief  Decode Microsoft ADPCM blocks
 *
 * @param[in]      dec_handle  Decoder handle
 * @param[in,out]  raw         Encoded blocks. Whole blocks only; a short tail is left unconsumed
 * @param[in,out]  frame       PCM output. `needed_size` is set when the buffer is too small
 * @param[out]     dec_info    Decoder information
 *
 * @return
 *       - ESP_AUDIO_ERR_OK                 On success
 *       - ESP_AUDIO_ERR_INVALID_PARAMETER  Invalid parameter
 *       - ESP_AUDIO_ERR_DATA_LACK          Fewer bytes than one block; caller drops a short tail at EOS
 *       - ESP_AUDIO_ERR_BUFF_NOT_ENOUGH    Output buffer too small
 *       - ESP_AUDIO_ERR_FAIL               Decode failed
 */
esp_audio_err_t esp_ms_adpcm_dec_decode(void *dec_handle, esp_audio_dec_in_raw_t *raw,
                                        esp_audio_dec_out_frame_t *frame, esp_audio_dec_info_t *dec_info);

/**
 * @brief  Reset decoder bookkeeping without destroying the handle
 *
 * @param[in]  dec_handle  Decoder handle
 *
 * @return
 *       - ESP_AUDIO_ERR_OK                 On success
 *       - ESP_AUDIO_ERR_INVALID_PARAMETER  Invalid parameter
 */
esp_audio_err_t esp_ms_adpcm_dec_reset(void *dec_handle);

/**
 * @brief  Close decoder
 *
 * @param[in]  dec_handle  Decoder handle
 *
 * @return
 *       - ESP_AUDIO_ERR_OK  On success
 */
esp_audio_err_t esp_ms_adpcm_dec_close(void *dec_handle);

#ifdef __cplusplus
}
#endif
