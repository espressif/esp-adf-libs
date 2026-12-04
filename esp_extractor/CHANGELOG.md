# Changelog

## v1.0.9

### Bug Fixes

- Fixed atomic lock wrongly rollback

## v1.0.8

### Bug Fixes

- Fixed code review related issues
 - Enhanced parse logic with length check
 - When MP4 skip do not write AAC header into pool
 - Fixed FLV audio information parse error
 - Fixed OGG stream information parse error
 - Enhanced TS table parse logic

## v1.0.7

### Bug Fixes

- Fixed regression for atomic lock wrapper rollbacked

## v1.0.6

### Bug Fixes

- Fixed wav file can not played due to chunk size not even aligned
- Fixed dead loop when play special TS file to end
- Enhanced EOS handler for data cache

## v1.0.5

### Features

- Added `MJPEG` extractor support
 - Supports both standard files and boundary-separated streams.
 - Introduced the `ESP_EXTRACTOR_CTRL_TYPE_SET_MJPEG_BOUNDARY` control config to manually set boundaries for frame extraction

## v1.0.4

### Bug Fixes

- Fixed ID3 UTF-16 / ISO-8859-1 text decoding

## v1.0.3

### Features

- Added ID3 parser support

## v1.0.2

### Features

- Added support for `esp32c61` target

### Bug Fixes

- Fixed ANNEX-B H264 video in AVI can not playable
- Fixed extractor wrongly close or close hangup due to atomic operation fails
- Fixed OGG and AAC seek to 0, wrong PTS output
- Fixed AVI output frame size wrongly when read frame need waiting for output

## v1.0.1

### Features

- Added support for `esp32s31` target

## v1.0.0

### Features

- Initial version of `esp_extractor`
- Added comprehensive support for MP4, TS, FLV, WAV, OGG, HLS, AVI, Audio ES containers
- Implemented unified API for all extractor types
- Added memory pool management and optimization features
- Introduced advanced control mechanisms for fine-tuning extraction behavior
