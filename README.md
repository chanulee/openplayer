# openplayer

[한국어](README.ko.md)

A small wireless audio receiver you plug into any speaker's AUX (3.5 mm line) input. One ESP32 receives **AirPlay 2, Spotify Connect and Bluetooth A2DP**; whichever phone last pressed play gets the output.

This repository has everything to build one: the firmware, the PCB (KiCad), and a 3D-printable case.

> **Status: prototype.** The firmware builds and the host tests pass. On the first assembled board, Bluetooth audio played and AirPlay played once; with Spotify enabled, AirPlay runs out of internal RAM. Most of the hardware has not been measured yet. See [Status](#status).

| | |
|---|---|
| MCU | ESP32-WROVER-E-N8R8 (8 MB flash, 8 MB PSRAM, Wi-Fi + Bluetooth Classic) |
| DAC | PCM5102A, 3.5 mm stereo line-out (2.1 Vrms) |
| Power | USB-C 5 V → eFuse (5.8 V OVP, current limit) → 3.3 V buck + low-noise analog LDO. No power switch: it turns on when plugged in |
| Board | LOVELACE AS-008 rev A, 37 × 41 mm, 4 layers. USB-C and AUX on the same edge, one button |
| Sources | AirPlay 2 (AAC/ALAC), Spotify Connect (cspot, Ogg Vorbis 320 kbps), Bluetooth A2DP SBC + AVRCP |

## Repository layout

```
firmware/            ESP-IDF 5.5 project (PlatformIO), web UI in main/www (built into the firmware)
hardware/as-008/     the board: KiCad project, Gerber zip, BOM, CPL, renders
hardware/as-008/case/   3D-printable case (STEP + STL)
docs/                flashing and setup, Spotify, PCM capture API, upstream and licenses
tests/, tools/       host tests, flashing/monitor scripts, WAV capture CLI
```

## Build and flash

Use Python 3.11 for the build (some ESP-IDF dependencies do not work with 3.14 yet).

```sh
python3.11 -m venv .venv
.venv/bin/pip install platformio==6.2.0
sh tools/flash.sh            # build + flash firmware and web UI
sh tools/monitor.sh          # serial log, 115200 bps
```

The board's CH340N has no DTR line, so it cannot enter download mode by itself: **hold the button while plugging in USB** before flashing. After the first install you can update over the web UI (OTA). Release images are attached to the GitHub releases (`fw-v*`); they can be flashed from Chrome without installing anything. Details, first-boot log and LED codes: [docs/FLASHING.md](docs/FLASHING.md).

| PlatformIO env | Use |
|---|---|
| `openplayer` | default firmware: AirPlay + Spotify + Bluetooth |
| `openplayer-capture` | the above + PCM capture API (development, uses PSRAM) |

**Updates:** once the speaker is on your Wi-Fi it checks for new firmware every few hours and installs it by itself while nothing is playing (Updates card in the web UI; [details](docs/FLASHING.md#automatic-updates)).

**Long uptimes:** the speaker logs its free memory every hour. If internal RAM stays too low or too fragmented for 10 minutes while nothing has played for 15, it restarts by itself (about 10 s), which frees everything; Details in the web UI shows when that happened.

Button: short press = play/pause, double press = next track, hold 3 s = Bluetooth pairing (drops the connected phone and waits for a new one).

## First setup

1. On first boot, join the `openplayer-Setup` Wi-Fi and open `http://192.168.4.1/`. Enter your home **2.4 GHz** Wi-Fi. The page shows the result; on success the setup Wi-Fi turns off after 2 minutes and the web UI is at `http://openplayer.local/` (or the IP shown) on your home network.
2. **AirPlay**: pick `openplayer` in Control Center on iPhone/Mac. No account needed.
3. **Bluetooth**: pick `openplayer` in your phone's Bluetooth list (Just Works pairing; older devices use PIN `0000`).
4. **Spotify Connect** (off by default, Premium required): in the web UI's Spotify Connect card (`http://<board IP>/#spotify`) turn it on, enter your own Spotify developer app Client ID / Secret and reboot. Spotify may refuse the audio key for some accounts, and enabling it reduces internal RAM, which can make AirPlay connections fail. See [docs/SPOTIFY.md](docs/SPOTIFY.md).

The web UI is at `http://openplayer.local/` on the same Wi-Fi. `.local` names do not resolve on some Android phones and on routers that block multicast; then use the number address (for example `192.168.0.42`), shown in the setup result and in the router's device list. Windows also finds `http://openplayer/` (NetBIOS). The number is handed out by your router and usually stays the same, but it can change after the router restarts; to pin it, reserve it for the speaker in the router's DHCP settings.

Full-screen **Now playing** shows the album cover and a moving colour field taken from it. A Bluetooth phone that supports AVRCP Cover Art sends its own cover; otherwise your phone looks the album up in the open MusicBrainz / Cover Art Archive databases, which also give the genre that sets how lively the motion is. The speaker sends no audio for this, so it follows the song's mood, not its beat.

Guest networks with client isolation, or routers that block mDNS, hide the device from AirPlay and Spotify.

## How sources share the output

- One source plays at a time. A single playback task writes I2S; the source changes only under the output lock in `audio_source.c`.
- **An explicit play request takes the output**: AirPlay play, Spotify play/resume, or Bluetooth AVRCP "playing". The previous source is asked to pause and its queued PCM is dropped.
- A Bluetooth stream that only opens (a notification sound, keyboard clicks) does not take the output from another source; it must stay audible for 1.5 s.
- AirPlay and Spotify stay discoverable while Bluetooth is connected. 48 kHz A2DP streams switch the I2S clock, so there is no resampling.

## The board

[hardware/as-008](hardware/as-008/README.md) has the KiCad 10 project, the Gerber/drill zip, and the BOM and pick-and-place file for JLCPCB assembly. Ordering and first-board checks: [BRINGUP.md](hardware/as-008/BRINGUP.md).

Pins used by the firmware (fixed by the PCB): I2S BCK GPIO21, DIN GPIO19, LRCK GPIO18; DAC soft mute (XSMT, low = muted) GPIO22; status LED GPIO23; button GPIO0 (also the download strap).

## The case

[hardware/as-008/case](hardware/as-008/case/README.md) has STEP and STL files for a two-part FDM-printed case. The button cap prints in place with the top shell; four M2 screws and nuts close it.

## Tests

```sh
sh tools/test_host.sh
```

Host tests cover output ownership switching between AirPlay/Spotify/Bluetooth, PCM FIFO limits, capture and 44.1/48 kHz switching, Spotify form parsing, WAV saving and the OTA upload handler. To check sound quality without a DAC, the `openplayer-capture` build can stream its output PCM to a WAV file: `python3 tools/capture.py http://<board IP> --seconds 3 -o capture.wav` ([capture API](docs/CAPTURE_API.md), unauthenticated, use only on a trusted LAN).

## Status

- Firmware 0.3.x builds; all host tests pass.
- First assembled AS-008 boards (firmware up to 0.3.8): flashing, boot, Wi-Fi setup and the web UI work; Bluetooth A2DP plays through the DAC; AirPlay played once, but fails to start a session while Spotify is connected (internal RAM); Spotify login works but tracks failed with "audio key refused" on the test account.
- Not yet measured: power rails, line-out noise and L/R order, pops, Wi-Fi/Bluetooth coexistence dropouts, long-run stability, the printed case fit.

## License

- **Hardware** (board and case in `hardware/`): [CC BY-NC-SA 4.0](hardware/LICENSE). Make, modify and share it for non-commercial use with credit to Lovelace Inc.; changed designs you share must use the same licence. Commercial use needs permission.
- **Code written for openplayer** (web UI, automatic updates, cover art, memory guard, source switching, PCM FIFO/capture, tools and tests): [PolyForm Noncommercial 1.0.0](LICENSES/PolyForm-Noncommercial-1.0.0.md). Free for personal study, hobby projects and schools or other non-profit organisations; no commercial use. Keep the copyright notice: `Required Notice: Copyright Lovelace Inc. (https://lovelace-research.com)`.
- **Firmware as a whole**: a combination of code under different licenses. **The AirPlay base is licensed for non-commercial use only**, and cspot (Spotify) is GPLv3. You may build and use it for yourself; you may not sell it without permission from the rights holders.

See [LICENSE.md](LICENSE.md) and [docs/UPSTREAM.md](docs/UPSTREAM.md).
