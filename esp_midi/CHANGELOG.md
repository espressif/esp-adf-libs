# Changelog

## v1.2.0

### Bug Fixes

- Keep the previous MIDI song when a new header is invalid or track allocation fails
- Reject events that cross an MTrk chunk, and tracks that end without an End-of-Track event
- Keep running status across Meta and SysEx events
- Use `0x00` for the Sequence Number meta event
- Limit a loaded SoundFont `smpl` chunk to 32 MB
- Reject an inverted sample loop and release the matching sample-cache node
- Check NULL arguments in the sound-library loader and free its handle when creation fails
- Reject invalid synthesizer arguments and return program-change errors
- Defer `esp_midi_sound_close()` while playback is running so the handle stays valid

## v1.1.0

### Features

- Add support for ESP32-C61 and ESP32-S31

## v1.0.0

### Features

- Initial version of `esp-midi`
