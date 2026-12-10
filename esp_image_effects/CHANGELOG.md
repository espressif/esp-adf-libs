# Changelog

## v1.2.2

### Bug Fixes

- Fixed vertical bilinear interpolation weights and YUYV/UYVY chroma sampling in the `scale` module.
- Fixed out-of-bounds YUYV/UYVY down-sampling reads near row boundaries.
- Fixed scale position index truncation for large image widths.
- Fixed scale configuration updates in bypass mode to preserve the previous configuration if image size validation fails.
- Fixed YUYV/UYVY resolution validation to require even widths while allowing odd heights.

## v1.2.1

### Bug Fixes

- Fixed invalid resolution parameter checks in image effect APIs.
- Fixed scaling issue in the `scale` module when input and output resolutions are identical.
- Fixed rotation error for large-resolution images in the `rotate` module.

## v1.2.0

### Features

- Added C and PIE assembly-optimized library variants for **ESP32-S31**.
- Added prebuilt library selection for different **ESP32-P4** chip revisions.
- Enabled PIE acceleration for **ESP32-S31** and **ESP32-P4**.

## v1.1.0

### Features

- Added support for the **ESP32-C61** and **ESP32-S31** chips
- Added **YUYV** and **UYVY** format support for the `scale` module
- Added **YUYV** and **UYVY** format support for the `crop` module

## v1.0.1

### Features

- Added support for the **ESP32-H4** chip

### Bug Fixes

- Fixed compatibility issues when using **ESP-IDF versions earlier than v5.5**  
- Fixed a **memory leak** in the `scale` module

## v1.0.0

### Features

- Initial version of `esp-image-effects`
- Add image effects module for `scale`, `crop`, `color convert`, `rotate`

