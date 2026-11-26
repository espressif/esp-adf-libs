/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO., LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ZSTD_versionNumber          esp_cf_zstd_versionNumber
#define ZSTD_versionString          esp_cf_zstd_versionString
#define ZSTD_isError                esp_cf_zstd_isError
#define ZSTD_getErrorName           esp_cf_zstd_getErrorName
#define ZSTD_getFrameContentSize    esp_cf_zstd_getFrameContentSize
#define ZSTD_decompress             esp_cf_zstd_decompress
#define ZSTD_createDCtx             esp_cf_zstd_createDCtx
#define ZSTD_freeDCtx               esp_cf_zstd_freeDCtx
#define ZSTD_estimateDCtxSize       esp_cf_zstd_estimateDCtxSize
#define ZSTD_initStaticDCtx         esp_cf_zstd_initStaticDCtx
#define ZSTD_decompressDCtx         esp_cf_zstd_decompressDCtx
#define ZSTD_DCtx_loadDictionary    esp_cf_zstd_DCtx_loadDictionary
#define ZSTD_decompress_usingDict   esp_cf_zstd_decompress_usingDict

#define ZSTD_CONTENTSIZE_UNKNOWN  (0ULL - 1)
#define ZSTD_CONTENTSIZE_ERROR    (0ULL - 2)

typedef struct ZSTD_DCtx_s ZSTD_DCtx;

unsigned ZSTD_versionNumber(void);
const char *ZSTD_versionString(void);
unsigned ZSTD_isError(size_t code);
const char *ZSTD_getErrorName(size_t code);
unsigned long long ZSTD_getFrameContentSize(const void *src, size_t srcSize);
size_t ZSTD_decompress(void *dst, size_t dstCapacity,
                       const void *src, size_t srcSize);
ZSTD_DCtx *ZSTD_createDCtx(void);
size_t ZSTD_freeDCtx(ZSTD_DCtx *dctx);
size_t ZSTD_estimateDCtxSize(void);
ZSTD_DCtx *ZSTD_initStaticDCtx(void *workspace, size_t workspaceSize);
size_t ZSTD_decompressDCtx(ZSTD_DCtx *dctx,
                           void *dst, size_t dstCapacity,
                           const void *src, size_t srcSize);

#ifdef __cplusplus
}
#endif
