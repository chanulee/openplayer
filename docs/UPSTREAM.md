# Upstream code

`firmware/` is a source snapshot taken from commit `811d5f8af750096683dcec7c95d1cbc08c2f7601` of [rbouteiller/airplay-esp32](https://github.com/rbouteiller/airplay-esp32). The `.git` directory is not included. The original README and [license](../firmware/LICENSE) are preserved. That license permits non-commercial use only, so selling this as a commercial product requires separate permission from the copyright holder.

Added or changed in this project:

- PlatformIO environments for the LOVELACE board (`openplayer`, `openplayer-capture`) and WROVER-E N8R8 settings. 8 MB flash partition layout (two 3 MiB OTA slots + SPIFFS).
- Removed other boards, the TAS57xx/TAS58xx/ES8311 DAC drivers and EQ, displays (u8g2/LVGL), W5500 Ethernet, USB/S/PDIF output, and the original documentation site. All of it can be restored from the original commit.
- Output ownership (`audio_source.c`): a single playback task reads whichever of the AirPlay, Spotify and Bluetooth FIFOs is selected. The original "stop AirPlay when BT connects" behaviour and BT radio suspend were removed; an explicit play request now takes the output.
- A2DP: PSRAM FIFO + prefill; the output is taken only on an AVRCP playing report or more than 1.5 s of audible audio; 48 kHz streams switch the I2S clock; metadata from inactive sources is blocked; software volume.
- Fixed AirPlay local mute not working on DACs without hardware volume, such as the PCM5102A.
- An optionally built `audio_capture` HTTP API, host-testable `pcm_capture`/`pcm_fifo`, and a WAV CLI for the Mac.
- Fixed the generic board's disabled mute GPIO (-1) failing to compile because of a negative shift.

The per-user `user_platformio.ini` reference in the original PlatformIO config was removed. Pinned to PlatformIO espressif32 6.13.0 / ESP-IDF 5.5.3.

## Spotify engine

`firmware/components/spotify/cspot/` comes from `components/spotify/cspot` in commit `af2e157f3d0d9cca57c1267393c6a6846278945b` of [squeezelite-esp32](https://github.com/sle118/squeezelite-esp32). The engine originates from [cspot](https://github.com/feelfreelinux/cspot), and Bell from [bell](https://github.com/feelfreelinux/bell). Squeezelite's shim and sink were not taken; a connection layer was written for this firmware.

Only nanopb and Tremor are kept; unused Bell external libraries are excluded. The protobuf C files were generated with the bundled nanopb 0.4.6-dev generator, so a normal firmware build does not need protoc installed. Regeneration uses `grpcio-tools==1.60.1`, `protobuf==4.25.8`, `setuptools==75.6.0`.

During porting, the following were fixed: TLS certificate verification and the HTTP token request, base64/blob/string length checks, input form handling, task priority and allocation failure checks, a stable MAC-based device ID, and Vorbis open error handling. Missing C++ includes and an unused Vorbis label were also cleaned up for the ESP-IDF build.

cspot's original [GPLv3 license](../firmware/components/spotify/cspot/LICENSE.md) is preserved as well. The nanopb and Tremor licenses are in their own directories. No separate top-level license file was found in the original Bell repository, so the notices in the original sources are preserved.

This combination includes both the non-commercial license of the AirPlay base and the GPLv3 terms of cspot, so rights-holder permission and license compatibility must be sorted out before distributing or commercializing it. The current work is a development prototype being verified on a personal board.
