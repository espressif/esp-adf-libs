# Changelog

## v1.1.1

### Features

- **Added streaming decoder support (`esp_efc_dec_open_stream`) and Zstd backend example (`examples/zstd_backend`)**
  - Supports incremental stream reading via `esp_efc_dec_read_cb_t` (`bos` seek-to-start + sequential chunk reads) without loading the entire `.efc` file into PSRAM up front
  - Minimizes first-frame output latency and reuses a single dynamically grown (`realloc`) input buffer
  - Added `examples/zstd_backend` demonstrating how to plug in a custom Zstd compression backend via `esp_efc_dec_open_stream` and benchmarking it against standard `zlib`

- **Added Lottie JSON to EFC conversion tool (`pc/json_to_efc.py`)**
  - Converts Lottie `.json` animations directly to `.efc` using a dual-path C++ ThorVG / pure-Python + NumPy renderer
  - Supports `2×` supersampled decode + `2×2` box downsampling (`--aa-mode 2`, with `--scale-off` / `--no-ss2x` to render at `1×`), 1D row-uniform vertical background gradient dithering, and adaptive `4×4` tile temporal stabilization
  - Preserves 100% of background gradient RGB565 shades in the global palette to eliminate gradient banding and automatically selects transition frame stepping (`--step`) to fit within `--size`

- **Added one-step compression level control (`--level` / `-l 0..5`) to `pc/video_to_efc.py`**
  - Provides 6 presets (`0`/`lossless`, `1`/`high`, `2`/`medium`, `3`/`small`, `4`/`smaller`, `5`/`extreme`) that automatically configure temporal denoising, near-black background clamping (`--dark-clamp`), OKLab palette size (`T=1` 8-bit palette vs `T=2` 16-bit raw RGB565), H.264 animation smoothing, and internal fixed-ratio scaling

- **Improved `PRED` P-frame compression and added `ESP_EFC_OP_PRED_RUN` (`0x15`)**
  - Enabled spatial and solid run-length opcodes (`REPEAT_RUN`, `ABOVE_RUN`, `SOLID_RUN`) inside `PRED` P-frame tiles
  - Added `ESP_EFC_OP_PRED_RUN` (`0x15`) and row-canonical `PRED` mode bytes (`0x00`/`0x55`/`0xAA`) with 4-pixel row decode fast-paths, reducing compressed file size, on-device `struct` plane RAM, and P-frame decode time

### Bug Fixes

- Fixed GIF local color table handling in `pc/js/gif_frames.js` for opaque `disposal=1` frames without a transparency index
- Fixed fallback color ordering in `build_palette_oklab` (`pc/video_to_efc.py`) when k-means centers snap to identical RGB565 values

## v1.1.0

### Features

- **Added prediction support**
  - Reduces file size and improves decoding speed for complex images with many colors
  - Supports disabling prediction by enabling the legacy option in the EFC converter tools

- **Added tile-based scaling support**
  - Designed to achieve extremely compact file sizes
  - Supports fixed scaling ratios of **4/5, 2/3, 1/2, and 1/4**
  - Reuses EFC's built-in `SKIP` and `REPEAT` mechanisms to encode only changed tiles, reducing redundant data
  - Best suited for emotes and animations with soft edges or details that remain visually acceptable when scaled up

- **Added video-to-EFC conversion tools**
  - Supports direct video-to-EFC conversion
  - Supports lossless conversion via `--lossless`
  - Supports converting video to GIF before EFC encoding via `--via-gif`
  - Supports noise reduction and smoothing through H.264 encoding via `--h264-crf`
  - Supports automatic file-size targeting by searching for suitable encoding parameters via `--size`
  - Requires `ffmpeg`. The `--h264-crf` option additionally requires an `ffmpeg` build with `libx264` enabled

- **Added an EFC player**
  - Plays generated EFC files
  - Supports playback control, including `pause`, `resume`, and frame-by-frame `step`
  - Supports playback speed adjustment through FPS control

## v1.0.0

### Features

- Initial version of `esp_efc_codec`
  - Effective support for emote clips
  - Support for both inter/intra codec
  - Support for PC convert tools
