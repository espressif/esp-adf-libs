# Changelog

## v1.4.6

### Features

- Added boundary cases for the fixes below: channel-convert overlap (same channel count and the same pointer still succeeds), undersized `rate_cvt` output that must leave state unchanged, EQ low cutoff and Nyquist, DRC curve-point range, per-channel howl notch state, MBC open failure clearing the handle and rejecting an empty channel buffer, mixer weight range and a null source, NaN `sonic` speed and pitch, ALC channel index out of range, full-scale negative sign for ALC, fade, reverb, delay, channel convert, and bit convert, and unaligned 24-bit buffers for bit convert, EQ, mixer, and sonic

### Bug Fixes

- Fixed `channel convert` accepting overlapping input and output buffers. A same-channel conversion whose two pointers are identical still returns success and leaves the samples unchanged
- Fixed the documented size of each deinterleaved channel buffer in data weaver and channel convert. Each channel is `sample_num * bits / 8`, not that size multiplied by the channel count again
- Fixed `rate_cvt` truncating a frame when the output buffer is shorter than the samples this call produces. The call now returns `ESP_AE_ERR_INVALID_PARAMETER` and leaves the converter state unchanged
- Fixed `EQ` accepting a cutoff or center frequency so low that the filter coefficients quantize to zero
- Fixed `DRC` accepting a curve point whose output level is outside [-100.0, 0.0]
- Fixed `DRC` leaving the curve dimensions stale after the curve points or knee width change
- Fixed `howl` channels sharing one notch-filter state
- Fixed `howl` dropping an IMSD threshold that is set while IMSD is disabled. The value is stored and applied once IMSD is enabled
- Fixed `MBC` requantizing the signal after every crossover stage. Bands are now summed in floating point and converted to the output bit depth once
- Fixed `MBC` accepting an empty per-channel sample buffer, and leaving a non-NULL handle when open fails
- Fixed `mixer` weights above 1.0. The weight is stored as an int16 fraction, so a value above 1.0 overflowed and inverted the stream. Weights must be in [0.0, 1.0]. `ESP_AE_MIXER_WEIGHT_MIN` (0.0) and `ESP_AE_MIXER_WEIGHT_MAX` (1.0) name that range. Existing callers that already pass a weight inside [0.0, 1.0] keep the same behavior and do not need to use the macros
- `ESP_AE_DELAY_DEFAULT_MAX_MS` (1000) names the delay length already applied when `max_delay_ms` is 0. Callers that pass 0 still get a 1000 ms buffer. Callers that set `max_delay_ms` are unchanged, and no source change is required
- Fixed `ALC`, `fade`, and `reverb` turning a full-scale negative sample positive
- Fixed `sonic` accepting a NaN speed or pitch
- Fixed 24-bit IIR processing so a buffer that is not 16-byte aligned produces the same samples as an aligned buffer

## v1.4.5

### Bug Fixes

- Fixed unaligned PIE loads in `sonic` and `rate_cvt` on `ESP32-P4` and `ESP32-S31` when `CFG.mis_ld` is set

## v1.4.4

### Bug Fixes

- Fixed `rate_cvt` wrap overflow that caused noise when processing variable frame sizes

## v1.4.3

### Features

- Optimized `MBC` implementation, improving performance by 25%
- Updated `gmf_fft` dependency to `~1.1`

### Bug Fixes

- Fixed `DRC` curve-point sorting truncating float coordinates to `int`, which corrupted the compression curve
- Fixed `DRC` gain mapping when the input level falls outside all curve segments (now clamps to the edge segments)

## v1.4.2

### Break Change

- Added CMake check to require `ESP32-P4` chip version >= 3.0 (fails at build time with guidance to use chip version >= 3.0 or audio effects version < v1.4)
- Changed `ESP_AUDIO_EFFECTS_S31_USE_ASM` default to `n` so PIE assembly optimization is disabled by default on `ESP32-S31` (algorithm performance is lower without ASM, but tasks are no longer automatically moved to core 1)

### Features

- Added `set` / `get` APIs for `howl` thresholds: `papr_th`, `phpr_th`, `pnpr_th`, and `imsd_th`

## v1.4.1

### Features

- Added two library variants for `ESP32-S31`: one with PIE assembly optimization and one without
- Added menuconfig option `ESP_AUDIO_EFFECTS_S31_USE_ASM` to select whether to use assembly optimized library on `ESP32-S31`

## v1.4.0

### Break Change

- Requires `ESP32-P4` chip version >= 3.0 for assembly optimization support

### Features

- Added `reverb` (room reverb) effect to simulate natural sound reflections in an enclosed space
- Added `delay` (echo) effect to produce delayed copies of the input signal with configurable feedback decay
- Added assembly optimizations for `sonic` on `esp32s31` and `esp32p4`, improving performance by 50%
- Added assembly optimizations for `rate_cvt` on `esp32s31` and `esp32p4`, improving performance by 4×
- Added `esp_ae_alc_set_transit_time` API for `ALC`

## v1.3.0~1

### Bug Fixes

- Fixed link errors caused by missing `gmf_fft` linkage (undefined references to `esp_gmf_fft_init`, etc.)

## v1.3.0

### Features

- Added `howl` (howling suppression) effect to detect and suppress acoustic-feedback howling
- Supported `esp-audio-effects` for `esp32s31`
- Replaced server-based test data read/write with `wifi_fs` I/O to host PC folder over Wi-Fi

## v1.2.1

### Features

- Removed the range limitation of `Mixer` weight

### Bug Fixes

- Fixed rate convert reset have crash when input and output samplerate is same

## v1.2.0

### Features

- Added audio effects module for `DRC`, `MBC`
- Added `esp_ae_xx_reset` function for all effect modules
- Added per-stream enable/disable control for `Mixer`
- Added esp_audio_effects demo
- Optimized effects implementation to reduce binary size
- Added refine code and license for test app

### Bug Fixes

- Fixed an issue where `ALC` failed to operate correctly when the input level was too low
- Fixed `FADE` module reset not taking effect
- Fixed a bit-depth conversion error when converting 8-bit to 24-bit

## v1.1.0

### Features

- Supported `esp-audio-effects` for `esp32-h4`
- Supported mixer outbuf is one of inbuf

## v1.0.2

### Bug Fixes

- Compile libraries using the -o2 compilation option

## v1.0.1

### Bug Fixes

- Fix `test_sonic` test code error
- Remove `sdkconfig.default` have some configuration strings that cannot be detected by the latest IDF

## v1.0.0

### Features

- Initial version of `esp-audio-effects`
- Add audio effects module for `ALC`, `BIT_CVT`, `CH_CVT`, `RATE_CVT`, `EQ`, `FADE`, `DATA_WEAVER`, `MIXER`, `SONIC`
