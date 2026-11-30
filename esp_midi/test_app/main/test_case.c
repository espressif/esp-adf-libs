/*
 * SPDX-FileCopyrightText: 2025 Espressif Systems (Shanghai) CO., LTD
 * SPDX-License-Identifier: LicenseRef-Espressif-Modified-MIT
 *
 * See LICENSE file for details.
 */

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "unity.h"
#include "esp_system.h"
#include "esp_midi_sound.h"
#include "esp_midi_sf_parse.h"
#include "esp_midi_files_loader.h"
#include "esp_midi_sample_cache.h"
#include "esp_midi_sf_loader.h"
#include "midi_io.h"

static const char *TAG = "MIDI.TEST";

static void printf_mem()
{
    ESP_MIDI_LOGI(TAG, "Internal free heap size: %ld bytes", esp_get_free_internal_heap_size());
    ESP_MIDI_LOGI(TAG, "PSRAM    free heap size: %ld bytes", esp_get_free_heap_size() - esp_get_free_internal_heap_size());
    ESP_MIDI_LOGI(TAG, "Total    free heap size: %ld bytes", esp_get_free_heap_size());
}

esp_midi_err_t fread_cb(uint8_t *buf, uint32_t size, void *ctx)
{
    if (fread(buf, 1, size, ctx) == size) {
        return ESP_MIDI_ERR_OK;
    }
    return ESP_MIDI_ERR_DATA_LACK;
}

esp_midi_err_t fseek_cb(uint32_t size, void *ctx)
{
    fseek(ctx, size, SEEK_CUR);
    return ESP_MIDI_ERR_OK;
}

esp_midi_err_t test_sf_loader()
{
    esp_midi_lib_loader_handle_t lib_handle = NULL;
    char *sf_name = "/sdcard/test.sf2";
    esp_midi_err_t ret = ESP_MIDI_ERR_OK;
    esp_midi_err_t cleanup_ret = ESP_MIDI_ERR_OK;
    ret = esp_midi_sf_loader_new(sf_name, &lib_handle);
    ESP_MIDI_GOTO_ON_FAIL(_exit, TAG, "process failed , ret %d ", ret);
_exit:
    cleanup_ret = esp_midi_sf_loader_delete(lib_handle);
    if (ret == ESP_MIDI_ERR_OK) {
        ret = cleanup_ret;
    }
    return ret;
}

// update midi file
esp_midi_err_t esp_midi_parse_midi_file(esp_midi_sound_handle_t handle, char *midi_file_name, esp_midi_sound_info_t *sound_info, bool use_fixed_buf_size)
{
    ESP_MIDI_RETURN_ON_FALSE(handle, ESP_MIDI_ERR_INVALID_PARAMETER, TAG, "Handle is NULL");
    esp_midi_err_t ret = ESP_MIDI_ERR_OK;
    esp_midi_packet_t raw = {NULL};
    FILE *in_file = fopen(midi_file_name, "rb");
    if (in_file == NULL) {
        perror("Read file failed: ");
        ret = ESP_MIDI_ERR_FAIL;
        goto _reset_file_exit;
    }
    if (use_fixed_buf_size == true) {
        uint32_t buf_len = 1024;
        raw.consumed = buf_len;
        raw.data.len = buf_len;
        // alocate memory
        raw.data.buffer = calloc(1, buf_len);
        ESP_MIDI_GOTO_ON_FALSE(raw.data.buffer, ESP_MIDI_ERR_MEM_LACK, _reset_file_exit, TAG, "Input buffer (size %ld) allocation failed", buf_len);
        // read file
        while (1) {
            int32_t fret = fread(raw.data.buffer + raw.data.len - raw.consumed, 1, raw.consumed, in_file);
            if (fret <= 0) {
                if (fret < 0) {
                    ESP_MIDI_LOGE(TAG, "Fread failed. ret %ld \n", fret);
                }
                goto _reset_file_exit;
            };
            raw.data.len = fret + raw.data.len - raw.consumed;
            raw.consumed = 0;
            // parse midi
            ret = esp_midi_sound_parse(handle, &raw, sound_info);
            if (ret <= ESP_MIDI_ERR_OK) {
                goto _reset_file_exit;
            }
            memcpy(raw.data.buffer, raw.data.buffer + raw.consumed, raw.data.len - raw.consumed);
        }
    } else {
        // get file size;
        fseek(in_file, 0L, SEEK_END);
        raw.data.len = ftell(in_file);
        // alocate memory
        raw.data.buffer = calloc(1, raw.data.len);
        ESP_MIDI_GOTO_ON_FALSE(raw.data.buffer, ESP_MIDI_ERR_MEM_LACK, _reset_file_exit, TAG, "Input buffer (size %ld) allocation failed", raw.data.len);
        // seek to file start
        fseek(in_file, 0L, SEEK_SET);
        // read file
        if (raw.data.len != fread(raw.data.buffer, 1, raw.data.len, in_file)) {
            perror("Read file failed: ");
            ret = ESP_MIDI_ERR_FAIL;
            goto _reset_file_exit;
        };
        // parse midi
        ret |= esp_midi_sound_parse(handle, &raw, sound_info);
    }
_reset_file_exit:
    if (raw.data.buffer) {
        free(raw.data.buffer);
    }
    if (in_file) {
        fclose(in_file);
    }
    return ret;
}

esp_midi_err_t esp_midi_out_data(uint8_t *buf, uint32_t buf_size, void *ctx)
{
    fwrite(buf, 1, buf_size, ctx);
    return ESP_MIDI_ERR_OK;
}

esp_midi_err_t test_sound_sf()
{
    esp_midi_sound_handle_t handle = NULL;
    esp_midi_err_t ret = ESP_MIDI_ERR_OK;
    esp_midi_err_t cleanup_ret = ESP_MIDI_ERR_OK;
    char *out_file_name = "/sdcard/out_sound_sf.pcm";
    char *midi_file_name = "/sdcard/test.mid";
    esp_midi_sound_info_t sound_info = {0};
    esp_midi_sound_cfg_t sound_cfg = {
        .max_out_stream_frame = 10240,
        .note_off_resp = ESP_MIDI_SYNTH_NOTE_OFF_RESP_REDUCE,
        .out_stream_info.samplerate = 44100,
        .out_stream_info.bits = 16,
        .out_stream_info.channel = 1,
        .out_stream_cb = esp_midi_out_data,
        .sf_lib_cfg.loader_cfg = "/sdcard/test.sf2",
        .sf_lib_cfg.loader_cb = esp_midi_sf_loader_new,
        .sf_lib_cfg.delete_cb = esp_midi_sf_loader_delete,
        .sf_lib_cfg.note_on_cb = esp_midi_sf_loader_noteon,
        .sf_lib_cfg.set_bank_cb = esp_midi_sf_loader_set_bank,
        .sf_lib_cfg.set_preset_cb = esp_midi_sf_loader_set_program,
        .sf_lib_cfg.set_data_cb = esp_midi_sf_loader_set_data,
        .sf_lib_cfg.free_data_cb = esp_midi_sf_loader_free_data,
    };
    /* open output file*/
    sound_cfg.out_stream_ctx = fopen(out_file_name, "wb");
    ESP_MIDI_GOTO_ON_FALSE(sound_cfg.out_stream_ctx, ESP_MIDI_ERR_FAIL, _test_sound_exit, TAG, "Open output file failed");
    /* open sound handle*/
    ret = esp_midi_sound_open(&sound_cfg, &handle);
    ESP_MIDI_RETURN_ON_FAIL(TAG, "Open sound handle failed , ret %d ", ret);
    /* load soundfont library handle*/
    ret = esp_midi_sound_load_sf_lib(handle);
    ESP_MIDI_GOTO_ON_FAIL(_test_sound_exit, TAG, "Load soundfont library failed , ret %d ", ret);
    for (size_t i = 0; i < 5; i++) {  // can analyze a new MIDI file again
        /* parse midi file*/
        ret = esp_midi_parse_midi_file(handle, midi_file_name, &sound_info, false);
        ESP_MIDI_GOTO_ON_FAIL(_test_sound_exit, TAG, "Parse midi file failed , ret %d ", ret);
        /* playing one midi*/
        ret = esp_midi_sound_process(handle);
        ESP_MIDI_GOTO_ON_FAIL(_test_sound_exit, TAG, "Sound process failed , ret %d ", ret);
    }
_test_sound_exit:
    /* close  midi*/
    cleanup_ret = esp_midi_sound_close(handle);
    if (ret == ESP_MIDI_ERR_OK) {
        ret = cleanup_ret;
    }
    if (sound_cfg.out_stream_ctx) {
        fclose(sound_cfg.out_stream_ctx);
    }
    return ret;
}

esp_midi_err_t test_sound_files()
{
    printf("%s: %d\n", __func__, __LINE__);
    printf_mem();
    esp_midi_sound_handle_t handle = NULL;
    esp_midi_err_t ret = ESP_MIDI_ERR_OK;
    esp_midi_err_t cleanup_ret = ESP_MIDI_ERR_OK;
    char *out_file_name = "/sdcard/out_sound_files.pcm";
    char *midi_file_name[] = {
        "/sdcard/15-94-86.mid",
        "/sdcard/02-110-44.mid",
        "/sdcard/03-100-44.mid",
        "/sdcard/08-130-44.mid",
        "/sdcard/esp_test.mid",
    };
    esp_midi_sound_info_t sound_info = {0};
    uint32_t bpm = 0;
    esp_midi_sound_cfg_t sound_cfg = {
        .max_out_stream_frame = 10240,
        .note_off_resp = ESP_MIDI_SYNTH_NOTE_OFF_RESP_IGNORE,
        .out_stream_info.samplerate = 44100,
        .out_stream_info.bits = 16,
        .out_stream_info.channel = 1,
        .out_stream_cb = esp_midi_out_data,
        .sf_lib_cfg.loader_cb = esp_midi_files_loader_new,
        .sf_lib_cfg.delete_cb = esp_midi_files_loader_delete,
        .sf_lib_cfg.note_on_cb = esp_midi_files_loader_noteon,
        .sf_lib_cfg.free_data_cb = esp_midi_files_loader_free_data,
    };
    /* open output file*/
    sound_cfg.out_stream_ctx = fopen(out_file_name, "wb");
    perror("error:");
    ESP_MIDI_GOTO_ON_FALSE(sound_cfg.out_stream_ctx, ESP_MIDI_ERR_FAIL, _test_sound_exit, TAG, "Open output file failed");
    /* open sound handle*/
    ret = esp_midi_sound_open(&sound_cfg, &handle);
    ESP_MIDI_RETURN_ON_FAIL(TAG, "Open sound handle failed , ret %d ", ret);
    /* load soundfont library handle*/
    ret = esp_midi_sound_load_sf_lib(handle);
    ESP_MIDI_GOTO_ON_FAIL(_test_sound_exit, TAG, "Load soundfont library failed , ret %d ", ret);
    for (size_t i = 0; i < 5; i++) {  // can analyze a new MIDI file again
        /* parse midi file*/
        ret = esp_midi_parse_midi_file(handle, midi_file_name[i % 5], &sound_info, true);
        ESP_MIDI_GOTO_ON_FAIL(_test_sound_exit, TAG, "Parse midi file failed , ret %d ", ret);
        ret |= esp_midi_sound_get_bpm(handle, &bpm);
        ESP_MIDI_LOGI(TAG, "index:%d bpm: %ld \n", i, bpm);
        /* playing one midi*/
        ret = esp_midi_sound_process(handle);
        ESP_MIDI_GOTO_ON_FAIL(_test_sound_exit, TAG, "Sound process failed , ret %d ", ret);
        bpm += 10;
        ret |= esp_midi_sound_set_bpm(handle, bpm);
    }
_test_sound_exit:
    /* close  midi*/
    cleanup_ret = esp_midi_sound_close(handle);
    if (ret == ESP_MIDI_ERR_OK) {
        ret = cleanup_ret;
    }
    if (sound_cfg.out_stream_ctx) {
        fclose(sound_cfg.out_stream_ctx);
    }
    return ret;
}

// update midi file
esp_midi_err_t esp_midi_enc_file(char *midi_file_name)
{
    esp_midi_err_t ret = ESP_MIDI_ERR_OK;
    uint8_t buffer[200];
    int32_t fret = 0;
    uint32_t track_pos = 0;
    esp_midi_parse_event_t event = {0};
    esp_midi_header_t header = {
        .format_type = 0,
        .num_of_tracks = 1,
        .time_division = 480,
    };
    esp_midi_packet_t pkt = {
        .data.buffer = buffer,
        .data.len = 200,
        .consumed = 0,
    };
    FILE *out_file = fopen(midi_file_name, "wb");
    if (out_file == NULL) {
        perror("Open file failed");
        ret = ESP_MIDI_ERR_FAIL;
        goto _file_exit;
    }
    ret |= esp_midi_sound_enc_midi_header(&pkt, &header);
    track_pos = pkt.consumed;
    pkt.consumed += ESP_MIDI_TRACK_HEADER_SIZE;  // track size

    // tempo meta event(opt)
    ret |= esp_midi_sound_enc_tempo(&pkt, 500000);

    // track name meta event(opt)
    event.type = ESP_MIDI_EVENT_TYPE_META_EVENT;
    event.msg.meta_msg.type = ESP_MIDI_META_TYPE_TRACK_NAME;
    event.msg.meta_msg.len = 6;
    char *track_name = "Track1";
    event.msg.meta_msg.data = (uint8_t *)track_name;
    ret |= esp_midi_sound_enc_event(&event, &pkt, true);

    // program change event(opt)
    event.type = ESP_MIDI_EVENT_TYPE_PROGRAM_CHANGE;
    event.msg.prog_ch_msg.channel = 0;
    event.msg.prog_ch_msg.program_change = 0;
    ret |= esp_midi_sound_enc_event(&event, &pkt, true);

    // Note on event one
    event.type = ESP_MIDI_EVENT_TYPE_NOTE_ON;
    event.msg.note_msg.channel = 0;
    event.msg.note_msg.note = 22;
    event.msg.note_msg.velocity = 0x7F;
    ret |= esp_midi_sound_enc_event(&event, &pkt, true);

    // Note on event two
    event.type = ESP_MIDI_EVENT_TYPE_NOTE_ON;
    event.delta_ticks = 70;
    event.msg.note_msg.channel = 0;
    event.msg.note_msg.note = 44;
    event.msg.note_msg.velocity = 0x40;
    ret |= esp_midi_sound_enc_event(&event, &pkt, true);

    // Note on event three
    event.type = ESP_MIDI_EVENT_TYPE_NOTE_ON;
    event.delta_ticks = 100;
    event.msg.note_msg.channel = 0;
    event.msg.note_msg.note = 49;
    event.msg.note_msg.velocity = 0x20;
    ret |= esp_midi_sound_enc_event(&event, &pkt, false);

    // Note off event one
    event.type = ESP_MIDI_EVENT_TYPE_NOTE_OFF;
    event.delta_ticks = 30;
    event.msg.note_msg.channel = 0;
    event.msg.note_msg.note = 22;
    event.msg.note_msg.velocity = 0x7f;
    ret |= esp_midi_sound_enc_event(&event, &pkt, true);

    // Note off event two
    event.type = ESP_MIDI_EVENT_TYPE_NOTE_OFF;
    event.delta_ticks = 10;
    event.msg.note_msg.channel = 0;
    event.msg.note_msg.note = 44;
    event.msg.note_msg.velocity = 0x6f;
    ret |= esp_midi_sound_enc_event(&event, &pkt, true);

    // Note off event three
    event.type = ESP_MIDI_EVENT_TYPE_NOTE_OFF;
    event.delta_ticks = 10;
    event.msg.note_msg.channel = 0;
    event.msg.note_msg.note = 49;
    event.msg.note_msg.velocity = 0x5f;
    ret |= esp_midi_sound_enc_event(&event, &pkt, true);

    // track end meta event
    event.type = ESP_MIDI_EVENT_TYPE_META_EVENT;
    event.msg.meta_msg.type = ESP_MIDI_META_TYPE_EOT;
    event.msg.meta_msg.len = 0;
    ret |= esp_midi_sound_enc_event(&event, &pkt, true);

    // track header
    ret |= esp_midi_sound_enc_track_header(&pkt.data.buffer[track_pos], pkt.data.len - track_pos, pkt.consumed - track_pos - ESP_MIDI_TRACK_HEADER_SIZE);

    fret = fwrite(pkt.data.buffer, 1, pkt.consumed, out_file);
    if (fret != pkt.consumed) {
        ESP_MIDI_LOGE(TAG, "Fwrite failed. ret %ld \n", fret);
        ret = ESP_MIDI_ERR_FAIL;
        goto _file_exit;
    }
    for (size_t i = 0; i < pkt.consumed; i++) {
        if (i % 16 == 0) {
            printf("\n");
        }
        printf("%.2x,", pkt.data.buffer[i]);
    }
    printf("\n");

_file_exit:
    if (out_file) {
        fclose(out_file);
    }

    return ret;
}

esp_midi_err_t esp_midi_enc_dec_sound(char *out_file_name)
{
    esp_midi_err_t ret = ESP_MIDI_ERR_OK;
    esp_midi_err_t cleanup_ret = ESP_MIDI_ERR_OK;
    uint8_t buffer[200];
    esp_midi_packet_t pkt = {
        .data.buffer = buffer,
        .data.len = 200,
        .consumed = 0,
    };
    char *track_name = "Track1";
    int32_t last_status = 0;
    esp_midi_parse_event_t event[9] = {
        {.type = ESP_MIDI_EVENT_TYPE_META_EVENT, .delta_ticks = 0, .msg.meta_msg.type = ESP_MIDI_META_TYPE_TRACK_NAME, .msg.meta_msg.len = 6, .msg.meta_msg.data = (uint8_t *)track_name},
        {.type = ESP_MIDI_EVENT_TYPE_PROGRAM_CHANGE, .delta_ticks = 0, .msg.prog_ch_msg.channel = 0, .msg.prog_ch_msg.program_change = 0},
        {.type = ESP_MIDI_EVENT_TYPE_NOTE_ON, .delta_ticks = 0, .msg.note_msg.channel = 0, .msg.note_msg.note = 22, .msg.note_msg.velocity = 0x7F},
        {.type = ESP_MIDI_EVENT_TYPE_NOTE_ON, .delta_ticks = 70, .msg.note_msg.channel = 0, .msg.note_msg.note = 44, .msg.note_msg.velocity = 0x40},
        {.type = ESP_MIDI_EVENT_TYPE_NOTE_ON, .delta_ticks = 100, .msg.note_msg.channel = 0, .msg.note_msg.note = 49, .msg.note_msg.velocity = 0x20},
        {.type = ESP_MIDI_EVENT_TYPE_NOTE_OFF, .delta_ticks = 30, .msg.note_msg.channel = 0, .msg.note_msg.note = 22, .msg.note_msg.velocity = 0x7F},
        {.type = ESP_MIDI_EVENT_TYPE_NOTE_OFF, .delta_ticks = 10, .msg.note_msg.channel = 0, .msg.note_msg.note = 44, .msg.note_msg.velocity = 0x6f},
        {.type = ESP_MIDI_EVENT_TYPE_NOTE_OFF, .delta_ticks = 10, .msg.note_msg.channel = 0, .msg.note_msg.note = 49, .msg.note_msg.velocity = 0x5f},
        {.type = ESP_MIDI_EVENT_TYPE_META_EVENT, .delta_ticks = 10, .msg.meta_msg.type = ESP_MIDI_META_TYPE_EOT, .msg.meta_msg.len = 0, .msg.meta_msg.data = NULL},
    };
    esp_midi_parse_event_t out_event = {0};
    esp_midi_sound_handle_t handle = NULL;
    esp_midi_sound_cfg_t sound_cfg = {
        .max_out_stream_frame = 10240,
        .note_off_resp = ESP_MIDI_SYNTH_NOTE_OFF_RESP_IGNORE,
        .out_stream_info.samplerate = 44100,
        .out_stream_info.bits = 16,
        .out_stream_info.channel = 1,
        .out_stream_cb = esp_midi_out_data,
        .sf_lib_cfg.loader_cb = esp_midi_files_loader_new,
        .sf_lib_cfg.delete_cb = esp_midi_files_loader_delete,
        .sf_lib_cfg.note_on_cb = esp_midi_files_loader_noteon,
        .sf_lib_cfg.free_data_cb = esp_midi_files_loader_free_data,
    };

    /* open output file*/
    sound_cfg.out_stream_ctx = fopen(out_file_name, "wb");
    perror("error:");
    ESP_MIDI_GOTO_ON_FALSE(sound_cfg.out_stream_ctx, ESP_MIDI_ERR_FAIL, _enc_dec_sound_exit, TAG, "Open output file failed");

    /* open sound handle*/
    ret = esp_midi_sound_open(&sound_cfg, &handle);
    ESP_MIDI_GOTO_ON_FAIL(_enc_dec_sound_exit, TAG, "Open sound handle failed , ret %d ", ret);

    ret = esp_midi_sound_set_bpm(handle, 120);
    ESP_MIDI_GOTO_ON_FAIL(_enc_dec_sound_exit, TAG, "Set BPM failed , ret %d ", ret);
    ret = esp_midi_sound_set_time_division(handle, 480);
    ESP_MIDI_GOTO_ON_FAIL(_enc_dec_sound_exit, TAG, "Set time division failed , ret %d ", ret);

    /* load soundfont library handle*/
    ret = esp_midi_sound_load_sf_lib(handle);
    ESP_MIDI_GOTO_ON_FAIL(_enc_dec_sound_exit, TAG, "Load soundfont library failed , ret %d ", ret);

    for (size_t i = 0; i < 9; i++) {
        pkt.consumed = 0;
        ret = esp_midi_sound_enc_event(&event[i], &pkt, true);
        if (ret != ESP_MIDI_ERR_OK) {
            goto _enc_dec_sound_exit;
        }
        pkt.consumed = 0;
        ret = esp_midi_sound_parse_event(&last_status, &pkt, &out_event);
        if (ret != ESP_MIDI_ERR_OK) {
            goto _enc_dec_sound_exit;
        }
        ret = esp_midi_sound_pro_event(handle, &out_event);
        if (ret != ESP_MIDI_ERR_OK) {
            goto _enc_dec_sound_exit;
        }
        esp_midi_sound_free_event(&out_event);
    }

_enc_dec_sound_exit:
    /* close  midi*/
    cleanup_ret = esp_midi_sound_close(handle);
    if (ret == ESP_MIDI_ERR_OK) {
        ret = cleanup_ret;
    }
    if (sound_cfg.out_stream_ctx) {
        fclose(sound_cfg.out_stream_ctx);
    }
    return ret;
}

typedef struct {
    uint8_t *owned;
    int      free_calls;
    int      freed;
    int      reject;
    int16_t  peak;
} release_repro_ctx_t;

static esp_midi_err_t release_repro_load(esp_midi_lib_loader_cfg_t cfg, esp_midi_lib_loader_handle_t *handle)
{
    *handle = cfg;
    return ESP_MIDI_ERR_OK;
}

static esp_midi_err_t release_repro_delete(esp_midi_lib_loader_handle_t lib)
{
    release_repro_ctx_t *ctx = lib;
    if (ctx && ctx->owned) {
        free(ctx->owned);
        ctx->owned = NULL;
    }
    return ESP_MIDI_ERR_OK;
}

static esp_midi_err_t release_repro_note_on(esp_midi_lib_loader_handle_t lib, esp_midi_lib_sample_desc_t *sample)
{
    release_repro_ctx_t *ctx = lib;
    if (ctx->reject) {
        return ESP_MIDI_ERR_FAIL;
    }
    sample->samplerate = 16000;
    sample->bits = 16;
    sample->gain = 1.0f;
    sample->loopstart = 0;
    sample->loopend = 32;
    return ESP_MIDI_ERR_OK;
}

static esp_midi_err_t release_repro_set_data(esp_midi_lib_loader_handle_t lib, esp_midi_lib_sample_desc_t *sample)
{
    release_repro_ctx_t *ctx = lib;
    ctx->owned = malloc(64);
    if (ctx->owned == NULL) {
        return ESP_MIDI_ERR_MEM_LACK;
    }
    int16_t *pcm = (int16_t *)ctx->owned;
    for (int i = 0; i < 32; i++) {
        pcm[i] = 1000;
    }
    sample->data.buffer = ctx->owned;
    sample->data.len = 64;
    sample->loopstart = 0;
    sample->loopend = 32;
    sample->gain = 1.0f;
    return ESP_MIDI_ERR_OK;
}

static esp_midi_err_t release_repro_free_data(esp_midi_lib_loader_handle_t lib, esp_midi_lib_sample_desc_t *sample)
{
    release_repro_ctx_t *ctx = lib;
    (void)sample;
    ctx->free_calls++;
    if (ctx->owned) {
        free(ctx->owned);
        ctx->owned = NULL;
        ctx->freed++;
    }
    return ESP_MIDI_ERR_OK;
}

static esp_midi_err_t release_repro_out(uint8_t *buf, uint32_t buf_size, void *ctx)
{
    release_repro_ctx_t *repro = ctx;
    int16_t *pcm = (int16_t *)buf;
    uint32_t samples = buf_size / sizeof(int16_t);
    for (uint32_t i = 0; i < samples; i++) {
        int16_t amp = pcm[i] < 0 ? (int16_t)(-pcm[i]) : pcm[i];
        if (amp > repro->peak) {
            repro->peak = amp;
        }
    }
    return ESP_MIDI_ERR_OK;
}

static esp_midi_parse_event_t release_repro_event(int note_on, uint8_t note, uint8_t velocity)
{
    esp_midi_parse_event_t event;
    memset(&event, 0, sizeof(event));
    event.type = note_on ? ESP_MIDI_EVENT_TYPE_NOTE_ON : ESP_MIDI_EVENT_TYPE_NOTE_OFF;
    event.msg.note_msg.channel = 0;
    event.msg.note_msg.note = note;
    event.msg.note_msg.velocity = velocity;
    return event;
}

typedef struct {
    const uint8_t *data;
    uint32_t       len;
    uint32_t       offset;
} sf_memory_reader_t;

static esp_midi_err_t sf_memory_read(uint8_t *buf, uint32_t size, void *ctx)
{
    sf_memory_reader_t *reader = ctx;
    if (size > reader->len - reader->offset) {
        return ESP_MIDI_ERR_DATA_LACK;
    }
    memcpy(buf, reader->data + reader->offset, size);
    reader->offset += size;
    return ESP_MIDI_ERR_OK;
}

static esp_midi_err_t sf_memory_seek(uint32_t size, void *ctx)
{
    sf_memory_reader_t *reader = ctx;
    if (size > reader->len - reader->offset) {
        return ESP_MIDI_ERR_DATA_LACK;
    }
    reader->offset += size;
    return ESP_MIDI_ERR_OK;
}

static void sf_test_write_fourcc(uint8_t *buffer, uint32_t *offset, const char id[4])
{
    memcpy(buffer + *offset, id, 4);
    *offset += 4;
}

static void sf_test_write_u32_le(uint8_t *buffer, uint32_t *offset, uint32_t value)
{
    buffer[(*offset)++] = value;
    buffer[(*offset)++] = value >> 8;
    buffer[(*offset)++] = value >> 16;
    buffer[(*offset)++] = value >> 24;
}

/* RELEASE used to hang: a Note Off whose voice is not in the playlist called
 * free_node(NULL), and the playlist cache is a ring. */
static esp_midi_err_t test_release_missing_note(void)
{
    release_repro_ctx_t ctx;
    memset(&ctx, 0, sizeof(ctx));
    esp_midi_sound_cfg_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.note_off_resp = ESP_MIDI_SYNTH_NOTE_OFF_RESP_RELEASE;
    cfg.max_out_stream_frame = 256;
    cfg.out_stream_info.samplerate = 16000;
    cfg.out_stream_info.bits = 16;
    cfg.out_stream_info.channel = 1;
    cfg.out_stream_cb = release_repro_out;
    cfg.out_stream_ctx = &ctx;
    cfg.sf_lib_cfg.loader_cfg = &ctx;
    cfg.sf_lib_cfg.loader_cb = release_repro_load;
    cfg.sf_lib_cfg.delete_cb = release_repro_delete;
    cfg.sf_lib_cfg.note_on_cb = release_repro_note_on;
    cfg.sf_lib_cfg.set_data_cb = release_repro_set_data;
    cfg.sf_lib_cfg.free_data_cb = release_repro_free_data;

    esp_midi_sound_handle_t handle = NULL;
    esp_midi_err_t ret = esp_midi_sound_open(&cfg, &handle);
    if (ret != ESP_MIDI_ERR_OK) {
        return ret;
    }
    ret = esp_midi_sound_load_sf_lib(handle);
    if (ret != ESP_MIDI_ERR_OK) {
        goto _exit;
    }
    ret = esp_midi_sound_set_time_division(handle, 480);
    if (ret != ESP_MIDI_ERR_OK) {
        goto _exit;
    }

    esp_midi_parse_event_t off = release_repro_event(0, 60, 0);
    ret = esp_midi_sound_pro_event(handle, &off);
    if ((ret != ESP_MIDI_ERR_OK) || (ctx.free_calls != 0) || (ctx.freed != 0)) {
        ret = ESP_MIDI_ERR_FAIL;
        goto _exit;
    }

    ctx.reject = 1;
    esp_midi_parse_event_t on = release_repro_event(1, 60, 90);
    ret = esp_midi_sound_pro_event(handle, &on);
    ctx.reject = 0;
    if (ret != ESP_MIDI_ERR_OK) {
        goto _exit;
    }
    ret = esp_midi_sound_pro_event(handle, &off);
    if ((ret != ESP_MIDI_ERR_OK) || (ctx.free_calls != 0) || (ctx.freed != 0)) {
        ret = ESP_MIDI_ERR_FAIL;
        goto _exit;
    }

    ret = esp_midi_sound_pro_event(handle, &on);
    if (ret != ESP_MIDI_ERR_OK) {
        goto _exit;
    }
    off = release_repro_event(0, 61, 0);
    esp_midi_parse_event_t gap;
    memset(&gap, 0, sizeof(gap));
    gap.type = ESP_MIDI_EVENT_TYPE_SYNC;
    gap.delta_ticks = 1;
    off.next = &gap;
    ctx.peak = 0;
    ret = esp_midi_sound_pro_event(handle, &off);
    if ((ret != ESP_MIDI_ERR_OK) || (ctx.free_calls != 0) || (ctx.freed != 0) || (ctx.peak <= 0)) {
        ret = ESP_MIDI_ERR_FAIL;
        goto _exit;
    }

    off = release_repro_event(0, 60, 0);
    ret = esp_midi_sound_pro_event(handle, &off);
    if ((ret != ESP_MIDI_ERR_OK) || (ctx.free_calls != 1) || (ctx.freed != 1)) {
        ret = ESP_MIDI_ERR_FAIL;
    }
_exit:
    esp_midi_sound_close(handle);
    free(ctx.owned);
    return ret;
}

TEST_CASE("midi_release_missing_note", "[midi]")
{
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, test_release_missing_note());
}

TEST_CASE("midi_sample_cache_release_by_buffer", "[midi]")
{
    esp_midi_sample_cache_t *cache = NULL;
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sample_cache_create_node(2, 32, &cache));

    cache->is_use = true;
    cache->next->is_use = true;
    esp_midi_data_t released_data = cache->next->data;
    esp_midi_sample_cache_search_set_data_unuse(cache, 2, released_data);

    TEST_ASSERT_TRUE(cache->is_use);
    TEST_ASSERT_FALSE(cache->next->is_use);
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sample_cache_delete_node(&cache, 2));
}

TEST_CASE("midi_sf_loader_rejects_inverted_sample_loop", "[midi]")
{
    int dummy_handle = 0;
    esp_midi_lib_sample_desc_t sample = {
        .loopstart = 8,
        .loopend = 2,
    };

    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_FAIL, esp_midi_sf_loader_set_data(&dummy_handle, &sample));
    TEST_ASSERT_EQUAL(8, sample.loopstart);
    TEST_ASSERT_EQUAL(2, sample.loopend);
}

TEST_CASE("midi_sf_parser_validates_riff_structure", "[midi]")
{
    enum {
        SF_TEST_FILE_SIZE = 312,
        SF_TEST_RIFF_SIZE = SF_TEST_FILE_SIZE - 8,
        SF_TEST_INFO_LIST_SIZE = 28,
        SF_TEST_SDTA_LIST_SIZE = 30,
        SF_TEST_PDTA_LIST_SIZE = 218,
        SF_TEST_SMPL_SIZE = 6,
        SF_TEST_SM24_SIZE = 3,
        SF_TEST_PHDR_RECORD_SIZE = 38,
        SF_TEST_PHDR_SIZE_OFFSET = 102,
        SF_TEST_PHDR_DATA_OFFSET = 106,
        SF_TEST_PHDR_BAG_INDEX_OFFSET = 24,
        SF_TEST_PDTA_SIZE_OFFSET = 90,
        SF_TEST_MALFORMED_SIZE = SF_TEST_FILE_SIZE + SF_TEST_PHDR_RECORD_SIZE,
    };
    static const struct {
        char     id[4];
        uint32_t size;
    } pdta_chunks[] = {
        {{'p', 'h', 'd', 'r'}, 38},
        {{'p', 'b', 'a', 'g'}, 4},
        {{'p', 'm', 'o', 'd'}, 10},
        {{'p', 'g', 'e', 'n'}, 4},
        {{'i', 'n', 's', 't'}, 22},
        {{'i', 'b', 'a', 'g'}, 4},
        {{'i', 'm', 'o', 'd'}, 10},
        {{'i', 'g', 'e', 'n'}, 4},
        {{'s', 'h', 'd', 'r'}, 46},
    };
    uint8_t sf2[SF_TEST_FILE_SIZE] = {0};
    uint32_t offset = 0;

    sf_test_write_fourcc(sf2, &offset, "RIFF");
    sf_test_write_u32_le(sf2, &offset, SF_TEST_RIFF_SIZE);
    sf_test_write_fourcc(sf2, &offset, "sfbk");

    sf_test_write_fourcc(sf2, &offset, "LIST");
    sf_test_write_u32_le(sf2, &offset, SF_TEST_INFO_LIST_SIZE);
    sf_test_write_fourcc(sf2, &offset, "INFO");
    sf_test_write_fourcc(sf2, &offset, "ifil");
    sf_test_write_u32_le(sf2, &offset, 4);
    sf2[offset] = 2;
    offset += 4;
    sf_test_write_fourcc(sf2, &offset, "INAM");
    sf_test_write_u32_le(sf2, &offset, 3);
    memcpy(sf2 + offset, "AB", 3);
    offset += 4;

    sf_test_write_fourcc(sf2, &offset, "LIST");
    sf_test_write_u32_le(sf2, &offset, SF_TEST_SDTA_LIST_SIZE);
    sf_test_write_fourcc(sf2, &offset, "sdta");
    sf_test_write_fourcc(sf2, &offset, "smpl");
    sf_test_write_u32_le(sf2, &offset, SF_TEST_SMPL_SIZE);
    offset += SF_TEST_SMPL_SIZE;
    sf_test_write_fourcc(sf2, &offset, "sm24");
    sf_test_write_u32_le(sf2, &offset, SF_TEST_SM24_SIZE);
    offset += SF_TEST_SM24_SIZE + (SF_TEST_SM24_SIZE & 1u);

    sf_test_write_fourcc(sf2, &offset, "LIST");
    sf_test_write_u32_le(sf2, &offset, SF_TEST_PDTA_LIST_SIZE);
    sf_test_write_fourcc(sf2, &offset, "pdta");
    for (size_t i = 0; i < sizeof(pdta_chunks) / sizeof(pdta_chunks[0]); i++) {
        sf_test_write_fourcc(sf2, &offset, pdta_chunks[i].id);
        sf_test_write_u32_le(sf2, &offset, pdta_chunks[i].size);
        offset += pdta_chunks[i].size;
    }
    TEST_ASSERT_EQUAL(sizeof(sf2), offset);

    sf_memory_reader_t reader = {
        .data = sf2,
        .len = sizeof(sf2),
    };
    esp_midi_sf_parse_cfg_t cfg = {
        .read = sf_memory_read,
        .seek = sf_memory_seek,
        .ctx = &reader,
        .need_load_sample = false,
    };
    esp_midi_sf_parse_handle_t parser = NULL;

    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sf_parse_open(&cfg, &parser));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sf_parse_process(parser));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sf_parse_close(parser));

    uint8_t malformed[SF_TEST_MALFORMED_SIZE] = {0};
    memcpy(malformed, sf2, SF_TEST_PHDR_DATA_OFFSET);
    uint32_t write_offset = 4;
    sf_test_write_u32_le(malformed, &write_offset, SF_TEST_MALFORMED_SIZE - 8);
    write_offset = SF_TEST_PDTA_SIZE_OFFSET;
    sf_test_write_u32_le(malformed, &write_offset, SF_TEST_PDTA_LIST_SIZE + SF_TEST_PHDR_RECORD_SIZE);
    write_offset = SF_TEST_PHDR_SIZE_OFFSET;
    sf_test_write_u32_le(malformed, &write_offset, SF_TEST_PHDR_RECORD_SIZE * 2);
    malformed[SF_TEST_PHDR_DATA_OFFSET + SF_TEST_PHDR_BAG_INDEX_OFFSET] = 1;
    memcpy(malformed + SF_TEST_PHDR_DATA_OFFSET + (SF_TEST_PHDR_RECORD_SIZE * 2),
           sf2 + SF_TEST_PHDR_DATA_OFFSET + SF_TEST_PHDR_RECORD_SIZE,
           SF_TEST_FILE_SIZE - SF_TEST_PHDR_DATA_OFFSET - SF_TEST_PHDR_RECORD_SIZE);

    reader.data = malformed;
    reader.len = sizeof(malformed);
    reader.offset = 0;
    parser = NULL;
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sf_parse_open(&cfg, &parser));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_FAIL, esp_midi_sf_parse_process(parser));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sf_parse_close(parser));
}

TEST_CASE("midi_sf_parser_rejects_oversized_sample_chunk", "[midi]")
{
    enum {
        SF_OVERSIZE_INFO_LIST_SIZE = 16,
        SF_OVERSIZE_SMPL_SIZE = ESP_MIDI_SF_MAX_SAMPLE_BYTES + 2U,
        SF_OVERSIZE_SDTA_LIST_SIZE = 12U + SF_OVERSIZE_SMPL_SIZE,
        SF_OVERSIZE_RIFF_SIZE = 48U + SF_OVERSIZE_SMPL_SIZE,
        SF_OVERSIZE_HEADER_SIZE = 56,
    };
    uint8_t sf2[SF_OVERSIZE_HEADER_SIZE] = {0};
    uint32_t offset = 0;

    sf_test_write_fourcc(sf2, &offset, "RIFF");
    sf_test_write_u32_le(sf2, &offset, SF_OVERSIZE_RIFF_SIZE);
    sf_test_write_fourcc(sf2, &offset, "sfbk");
    sf_test_write_fourcc(sf2, &offset, "LIST");
    sf_test_write_u32_le(sf2, &offset, SF_OVERSIZE_INFO_LIST_SIZE);
    sf_test_write_fourcc(sf2, &offset, "INFO");
    sf_test_write_fourcc(sf2, &offset, "ifil");
    sf_test_write_u32_le(sf2, &offset, 4);
    sf2[offset] = 2;
    offset += 4;
    sf_test_write_fourcc(sf2, &offset, "LIST");
    sf_test_write_u32_le(sf2, &offset, SF_OVERSIZE_SDTA_LIST_SIZE);
    sf_test_write_fourcc(sf2, &offset, "sdta");
    sf_test_write_fourcc(sf2, &offset, "smpl");
    sf_test_write_u32_le(sf2, &offset, SF_OVERSIZE_SMPL_SIZE);
    TEST_ASSERT_EQUAL(SF_OVERSIZE_HEADER_SIZE, offset);

    sf_memory_reader_t reader = {
        .data = sf2,
        .len = sizeof(sf2),
    };
    esp_midi_sf_parse_cfg_t cfg = {
        .read = sf_memory_read,
        .seek = sf_memory_seek,
        .ctx = &reader,
        .need_load_sample = true,
    };
    esp_midi_sf_parse_handle_t parser = NULL;

    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sf_parse_open(&cfg, &parser));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_NOT_SUPPORT, esp_midi_sf_parse_process(parser));
    TEST_ASSERT_EQUAL(SF_OVERSIZE_HEADER_SIZE, reader.offset);
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sf_parse_close(parser));
}

TEST_CASE("midi_running_status_survives_meta_event", "[midi]")
{
    uint8_t midi_events[] = {
        0x00, 0x90, 0x3c, 0x40,
        0x00, 0xff, 0x51, 0x03, 0x07, 0xa1, 0x20,
        0x00, 0x3e, 0x40,
    };
    esp_midi_packet_t raw = {
        .data.buffer = midi_events,
        .data.len = sizeof(midi_events),
    };
    esp_midi_parse_event_t event = {0};
    int32_t last_status = 0;

    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_parse_event(&last_status, &raw, &event));
    TEST_ASSERT_EQUAL_HEX8(0x90, last_status);
    TEST_ASSERT_EQUAL(ESP_MIDI_EVENT_TYPE_NOTE_ON, event.type);
    esp_midi_sound_free_event(&event);

    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_parse_event(&last_status, &raw, &event));
    TEST_ASSERT_EQUAL_HEX8(0x90, last_status);
    TEST_ASSERT_EQUAL(ESP_MIDI_EVENT_TYPE_META_EVENT, event.type);
    TEST_ASSERT_EQUAL(ESP_MIDI_META_TYPE_SET_TEMPO, event.msg.meta_msg.type);
    esp_midi_sound_free_event(&event);

    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_parse_event(&last_status, &raw, &event));
    TEST_ASSERT_EQUAL(ESP_MIDI_EVENT_TYPE_NOTE_ON, event.type);
    TEST_ASSERT_EQUAL_HEX8(0x3e, event.msg.note_msg.note);
    TEST_ASSERT_EQUAL_HEX8(0x40, event.msg.note_msg.velocity);
    TEST_ASSERT_EQUAL(sizeof(midi_events), raw.consumed);
    esp_midi_sound_free_event(&event);
}

TEST_CASE("midi_parser_identifies_sequence_number_meta_event", "[midi]")
{
    uint8_t midi_event[] = {
        0x00, 0xff, 0x00, 0x02, 0x00, 0x01,
    };
    esp_midi_packet_t raw = {
        .data.buffer = midi_event,
        .data.len = sizeof(midi_event),
    };
    esp_midi_parse_event_t event = {0};
    int32_t last_status = 0;

    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_parse_event(&last_status, &raw, &event));
    TEST_ASSERT_EQUAL(ESP_MIDI_EVENT_TYPE_META_EVENT, event.type);
    TEST_ASSERT_EQUAL(ESP_MIDI_META_TYPE_SEQ, event.msg.meta_msg.type);
    TEST_ASSERT_EQUAL_HEX8(0x00, event.msg.meta_msg.type);
    esp_midi_sound_free_event(&event);
}

TEST_CASE("midi_sound_parse_rejects_null_arguments", "[midi]")
{
    uint8_t input = 0;
    esp_midi_packet_t raw = {
        .data.buffer = &input,
        .data.len = sizeof(input),
    };
    release_repro_ctx_t ctx = {0};
    esp_midi_sound_cfg_t cfg = {
        .max_out_stream_frame = sizeof(int16_t),
        .note_off_resp = ESP_MIDI_SYNTH_NOTE_OFF_RESP_IGNORE,
        .out_stream_info.samplerate = 16000,
        .out_stream_info.bits = 16,
        .out_stream_info.channel = 1,
        .out_stream_cb = release_repro_out,
        .out_stream_ctx = &ctx,
    };
    esp_midi_sound_handle_t handle = NULL;

    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_INVALID_PARAMETER, esp_midi_sound_parse(NULL, &raw, NULL));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_open(&cfg, &handle));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_INVALID_PARAMETER, esp_midi_sound_parse(handle, NULL, NULL));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_close(handle));
}

TEST_CASE("midi_sound_propagates_event_handler_errors", "[midi]")
{
    release_repro_ctx_t ctx = {0};
    esp_midi_sound_cfg_t cfg = {
        .max_out_stream_frame = sizeof(int16_t),
        .note_off_resp = ESP_MIDI_SYNTH_NOTE_OFF_RESP_IGNORE,
        .out_stream_info.samplerate = 16000,
        .out_stream_info.bits = 16,
        .out_stream_info.channel = 1,
        .out_stream_cb = release_repro_out,
        .out_stream_ctx = &ctx,
    };
    esp_midi_sound_handle_t handle = NULL;
    esp_midi_parse_event_t event = {0};
    event.type = ESP_MIDI_EVENT_TYPE_PROGRAM_CHANGE;
    event.msg.prog_ch_msg.channel = ESP_MIDI_SPT_CH;

    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_open(&cfg, &handle));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_INVALID_PARAMETER, esp_midi_sound_pro_event(handle, &event));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_close(handle));
}

TEST_CASE("midi_sound_preserves_note_on_zero_velocity", "[midi]")
{
    release_repro_ctx_t ctx = {0};
    esp_midi_sound_cfg_t cfg = {
        .max_out_stream_frame = sizeof(int16_t),
        .note_off_resp = ESP_MIDI_SYNTH_NOTE_OFF_RESP_IGNORE,
        .out_stream_info.samplerate = 16000,
        .out_stream_info.bits = 16,
        .out_stream_info.channel = 1,
        .out_stream_cb = release_repro_out,
        .out_stream_ctx = &ctx,
    };
    esp_midi_sound_handle_t handle = NULL;
    esp_midi_parse_event_t event = {0};
    event.type = ESP_MIDI_EVENT_TYPE_NOTE_ON;
    event.msg.note_msg.note = 60;

    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_open(&cfg, &handle));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_pro_event(handle, &event));
    TEST_ASSERT_EQUAL(ESP_MIDI_EVENT_TYPE_NOTE_ON, event.type);
    TEST_ASSERT_EQUAL(0, event.msg.note_msg.velocity);
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_close(handle));
}

TEST_CASE("midi_sound_process_reports_unfinished_track", "[midi]")
{
    uint8_t complete_midi[] = {
        'M', 'T', 'h', 'd', 0x00, 0x00, 0x00, 0x06,
        0x00, 0x00, 0x00, 0x01, 0x01, 0xe0,
        'M', 'T', 'r', 'k', 0x00, 0x00, 0x00, 0x08,
        0x00, 0x90, 0x3c, 0x40,
        0x00, 0xff, 0x2f, 0x00,
    };
    uint8_t partial_midi[] = {
        'M', 'T', 'h', 'd', 0x00, 0x00, 0x00, 0x06,
        0x00, 0x00, 0x00, 0x01, 0x01, 0xe0,
        'M', 'T', 'r', 'k', 0x00, 0x00, 0x00, 0x08,
        0x00, 0x90, 0x3c, 0x40,
    };
    release_repro_ctx_t ctx = {0};
    esp_midi_sound_cfg_t cfg = {
        .max_out_stream_frame = sizeof(int16_t),
        .note_off_resp = ESP_MIDI_SYNTH_NOTE_OFF_RESP_IGNORE,
        .out_stream_info.samplerate = 16000,
        .out_stream_info.bits = 16,
        .out_stream_info.channel = 1,
        .out_stream_cb = release_repro_out,
        .out_stream_ctx = &ctx,
    };
    esp_midi_packet_t raw = {
        .data.buffer = complete_midi,
        .data.len = sizeof(complete_midi),
    };
    esp_midi_sound_handle_t handle = NULL;

    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_open(&cfg, &handle));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_parse(handle, &raw, NULL));
    raw.data.buffer = partial_midi;
    raw.data.len = sizeof(partial_midi);
    raw.consumed = 0;
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_CONTINUE, esp_midi_sound_parse(handle, &raw, NULL));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_FAIL, esp_midi_sound_process(handle));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_FAIL, esp_midi_sound_process(handle));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_close(handle));
}

TEST_CASE("midi_sound_parse_keeps_song_after_corrupt_input", "[midi]")
{
    uint8_t complete_midi[] = {
        'M', 'T', 'h', 'd', 0x00, 0x00, 0x00, 0x06,
        0x00, 0x00, 0x00, 0x01, 0x01, 0xe0,
        'M', 'T', 'r', 'k', 0x00, 0x00, 0x00, 0x08,
        0x00, 0x90, 0x3c, 0x40,
        0x00, 0xff, 0x2f, 0x00,
    };
    uint8_t corrupt_midi[14] = {0};
    release_repro_ctx_t ctx = {0};
    esp_midi_sound_cfg_t cfg = {
        .max_out_stream_frame = sizeof(int16_t),
        .note_off_resp = ESP_MIDI_SYNTH_NOTE_OFF_RESP_IGNORE,
        .out_stream_info.samplerate = 16000,
        .out_stream_info.bits = 16,
        .out_stream_info.channel = 1,
        .out_stream_cb = release_repro_out,
        .out_stream_ctx = &ctx,
    };
    esp_midi_packet_t raw = {
        .data.buffer = complete_midi,
        .data.len = sizeof(complete_midi),
    };
    esp_midi_sound_handle_t handle = NULL;

    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_open(&cfg, &handle));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_parse(handle, &raw, NULL));
    raw.data.buffer = corrupt_midi;
    raw.data.len = sizeof(corrupt_midi);
    raw.consumed = 0;
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_HEADER_PARSE, esp_midi_sound_parse(handle, &raw, NULL));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_process(handle));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_close(handle));
}

TEST_CASE("midi_sound_parse_rejects_event_past_track_boundary", "[midi]")
{
    enum {
        MIDI_TRACK_DATA_OFFSET = 22,
    };
    uint8_t midi_file[] = {
        'M', 'T', 'h', 'd', 0x00, 0x00, 0x00, 0x06,
        0x00, 0x00, 0x00, 0x01, 0x01, 0xe0,
        'M', 'T', 'r', 'k', 0x00, 0x00, 0x00, 0x02,
        0x00, 0x90, 0x3c, 0x40,
    };
    release_repro_ctx_t ctx = {0};
    esp_midi_sound_cfg_t cfg = {
        .max_out_stream_frame = sizeof(int16_t),
        .note_off_resp = ESP_MIDI_SYNTH_NOTE_OFF_RESP_IGNORE,
        .out_stream_info.samplerate = 16000,
        .out_stream_info.bits = 16,
        .out_stream_info.channel = 1,
        .out_stream_cb = release_repro_out,
        .out_stream_ctx = &ctx,
    };
    esp_midi_packet_t raw = {
        .data.buffer = midi_file,
        .data.len = sizeof(midi_file),
    };
    esp_midi_sound_handle_t handle = NULL;

    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_open(&cfg, &handle));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_HEADER_PARSE, esp_midi_sound_parse(handle, &raw, NULL));
    TEST_ASSERT_EQUAL(MIDI_TRACK_DATA_OFFSET, raw.consumed);
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_close(handle));
}

TEST_CASE("midi_sound_parse_rejects_track_without_eot", "[midi]")
{
    uint8_t midi_file[] = {
        'M', 'T', 'h', 'd', 0x00, 0x00, 0x00, 0x06,
        0x00, 0x00, 0x00, 0x01, 0x01, 0xe0,
        'M', 'T', 'r', 'k', 0x00, 0x00, 0x00, 0x04,
        0x00, 0x90, 0x3c, 0x40,
    };
    release_repro_ctx_t ctx = {0};
    esp_midi_sound_cfg_t cfg = {
        .max_out_stream_frame = sizeof(int16_t),
        .note_off_resp = ESP_MIDI_SYNTH_NOTE_OFF_RESP_IGNORE,
        .out_stream_info.samplerate = 16000,
        .out_stream_info.bits = 16,
        .out_stream_info.channel = 1,
        .out_stream_cb = release_repro_out,
        .out_stream_ctx = &ctx,
    };
    esp_midi_packet_t raw = {
        .data.buffer = midi_file,
        .data.len = sizeof(midi_file),
    };
    esp_midi_sound_handle_t handle = NULL;

    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_open(&cfg, &handle));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_HEADER_PARSE, esp_midi_sound_parse(handle, &raw, NULL));
    TEST_ASSERT_EQUAL(sizeof(midi_file), raw.consumed);
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_close(handle));
}

TEST_CASE("midi_sound_withholds_events_until_eot", "[midi]")
{
    enum {
        MIDI_EOT_EVENT_SIZE = 4,
    };
    uint8_t midi_file[] = {
        'M', 'T', 'h', 'd', 0x00, 0x00, 0x00, 0x06,
        0x00, 0x00, 0x00, 0x01, 0x01, 0xe0,
        'M', 'T', 'r', 'k', 0x00, 0x00, 0x00, 0x08,
        0x00, 0x90, 0x3c, 0x40,
        0x00, 0xff, 0x2f, 0x00,
    };
    release_repro_ctx_t ctx = {0};
    esp_midi_sound_cfg_t cfg = {
        .max_out_stream_frame = sizeof(int16_t),
        .note_off_resp = ESP_MIDI_SYNTH_NOTE_OFF_RESP_IGNORE,
        .out_stream_info.samplerate = 16000,
        .out_stream_info.bits = 16,
        .out_stream_info.channel = 1,
        .out_stream_cb = release_repro_out,
        .out_stream_ctx = &ctx,
    };
    esp_midi_packet_t raw = {
        .data.buffer = midi_file,
        .data.len = sizeof(midi_file) - MIDI_EOT_EVENT_SIZE,
    };
    esp_midi_sound_handle_t handle = NULL;

    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_open(&cfg, &handle));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_CONTINUE, esp_midi_sound_parse(handle, &raw, NULL));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_INVALID_PARAMETER, esp_midi_sound_process(handle));

    raw.data.len = sizeof(midi_file);
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_parse(handle, &raw, NULL));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_process(handle));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_close(handle));
}

TEST_CASE("midi_sound_pro_event_rejects_invalid_channel", "[midi]")
{
    esp_midi_event_type_t types[] = {
        ESP_MIDI_EVENT_TYPE_NOTE_OFF,
        ESP_MIDI_EVENT_TYPE_NOTE_ON,
        ESP_MIDI_EVENT_TYPE_KEY_PRESSURE,
        ESP_MIDI_EVENT_TYPE_CONTROL_CHANGE,
        ESP_MIDI_EVENT_TYPE_PROGRAM_CHANGE,
        ESP_MIDI_EVENT_TYPE_CHANNEL_PRESSURE,
        ESP_MIDI_EVENT_TYPE_PITCH_BEND,
    };
    release_repro_ctx_t ctx = {0};
    esp_midi_sound_cfg_t cfg = {
        .max_out_stream_frame = sizeof(int16_t),
        .note_off_resp = ESP_MIDI_SYNTH_NOTE_OFF_RESP_IGNORE,
        .out_stream_info.samplerate = 16000,
        .out_stream_info.bits = 16,
        .out_stream_info.channel = 1,
        .out_stream_cb = release_repro_out,
        .out_stream_ctx = &ctx,
    };
    esp_midi_sound_handle_t handle = NULL;
    esp_midi_parse_event_t event = {0};

    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_INVALID_PARAMETER, esp_midi_sound_pro_event(NULL, &event));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_open(&cfg, &handle));
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_INVALID_PARAMETER, esp_midi_sound_pro_event(handle, NULL));
    for (size_t i = 0; i < sizeof(types) / sizeof(types[0]); i++) {
        memset(&event, 0, sizeof(event));
        event.type = types[i];
        event.msg.note_msg.channel = ESP_MIDI_SPT_CH;
        event.msg.note_msg.velocity = 64;
        TEST_ASSERT_EQUAL(ESP_MIDI_ERR_INVALID_PARAMETER, esp_midi_sound_pro_event(handle, &event));
    }
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_sound_close(handle));
}

TEST_CASE("midi_playing_file", "[midi]")
{
    mount_sd();
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, test_sf_loader());
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, test_sound_sf());
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, test_sound_files());
    unmount_sd();
}

TEST_CASE("midi_enc_file", "[midi]")
{
    mount_sd();
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_enc_file("/sdcard/esp_test.mid"));
    unmount_sd();
}

TEST_CASE("midi_enc_dec_sound", "[midi]")
{
    mount_sd();
    TEST_ASSERT_EQUAL(ESP_MIDI_ERR_OK, esp_midi_enc_dec_sound("/sdcard/esp_test.pcm"));
    unmount_sd();
}
