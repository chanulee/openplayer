# Flashing and first setup (AS-008)

The web UI is built into the firmware (`firmware/main/www`), so one image carries both. The methods below also write the bootloader and partition table on the first install.

## Entering download mode (all methods)

The CH340N's DTR/RTS lines are not connected to the ESP32, so the computer cannot reset the board.

1. **Hold** the board's button while plugging in USB-C, and release it after 1 second.
2. When flashing is done, unplug USB and plug it back in **without** the button to start the new firmware.

macOS has a built-in CH340 driver; the board shows up as `/dev/cu.usbserial-*` or `/dev/cu.wchusbserial*`. If nothing appears, first check that the cable is not charge-only.

## Method 1. One command (a Mac with this repository)

```sh
sh tools/flash.sh
```

Builds, creates the web UI image, waits for the port (prompting you to plug in while holding the button) and writes everything in one go. Wi-Fi and Spotify settings are not erased.

| Command | Use |
|---|---|
| `sh tools/flash.sh` | Normal install/update. Keeps settings |
| `sh tools/flash.sh --erase` | Erase the whole chip, then install (factory reset). For the first install or when something is wrong |
| `sh tools/flash.sh --image` | Do not flash; only create files in `work/flash/` |
| `PORT=/dev/cu.usbserial-110 sh tools/flash.sh` | Set the port explicitly |

If `.venv` does not exist, create it first as described in [Build and flash](../README.md#build-and-flash).

## Method 2. Flash from the browser (no install, Chrome/Edge)

Works from any computer with just one built file.

1. Create the file: `sh tools/flash.sh --image` -> `work/flash/openplayer-<ver>-full.bin` (8 MB, a merged image of bootloader + partition table + app + web UI).
2. Open Espressif's official web flasher <https://espressif.github.io/esptool-js/> in Chrome or Edge (Safari and Firefox do not support Web Serial).
3. Connect USB while holding the button -> **Baudrate 460800** -> **Connect** -> pick USB Serial (CH340) from the list.
4. **Flash Address `0x0`**, choose `openplayer-<ver>-full.bin` as the file -> **Program**.
5. When done, unplug USB and plug it back in without the button. The page's Reset button does not work on this board.

The merged image fills empty regions with `0xFF`, so **NVS (Wi-Fi, Spotify login, BT pairings) is erased as well.** To update while keeping settings, use method 1 or 3.

## Method 3. Web UI OTA (from the second time on, no USB)

Once the board is on your home Wi-Fi, upload `work/flash/openplayer-<ver>-ota.bin` in the firmware update section at `http://<board IP>/`. Settings are kept, and the web UI is updated along with the firmware. In the web UI this is under **Updates → Install a file by hand**.

Since 0.3.15 the web API (`/api/`, `/ws/`) only answers requests addressed to the board's IP or a local name (`openplayer.local`, `.lan`, `.home` and similar), and refuses requests sent by other websites. `curl` and scripts keep working. There is still no login: anyone on the same Wi-Fi can open the web UI.

## Automatic updates

A board on the internet checks the latest GitHub release of this repository (`CONFIG_OPENPLAYER_UPDATE_REPO`, default `chanulee/openplayer`) about 3 minutes after it comes online and then every 6 hours. A release tagged `fw-v<version>` with an `openplayer-<version>-ota.bin` asset and a higher version than the running one is offered in the **Updates** card. With **Install updates automatically** on (the default), the board installs it once nothing has played for 10 minutes and restarts. **Install now** does it immediately.

- The repository must be public; a private repository answers 404 and the card shows "no public release found".
- The image is downloaded over HTTPS into PSRAM, checked (image header, SHA-256, project name and version) and only then written to the spare OTA slot.
- The bootloader keeps the new firmware on trial: if it crashes or resets before it has been online for 90 seconds, the next boot goes back to the previous firmware. This needs the bootloader from firmware 0.3.13 or later, which only a USB flash (method 1 or 2) installs; boards flashed earlier still update, but without the rollback.
- Publishing a release: bump `firmware/version.txt` on `main`; the GitHub Action builds and publishes `fw-v<version>` with both images.

## Checking the first boot

```sh
sh tools/monitor.sh
```

To use `pio device monitor` directly you first need `export PLATFORMIO_CORE_DIR="$PWD/work/platformio"`; without it you get an `Unknown development platform` error.

In the 115200 bps log, look for these in order: PSRAM 8 MB, flash 8 MB, `Mute GPIO 22 initialized`, `I2S initialized`, `Boot baseline: free heap ...` (write this number down), `Connect to 'openplayer-Setup' -> http://192.168.4.1`.

## What you need to do (first setup)

1. **Wi-Fi**: from a phone/Mac, join the open (no password) `openplayer-Setup` network -> `http://192.168.4.1/` -> enter your home **2.4 GHz** Wi-Fi -> Connect. The board tries to connect in place without rebooting and shows the result on the page.
   - Success: the home Wi-Fi IP and the `http://openplayer.local/` address are shown, and the LED blinks four times quickly, then once every 2.5 s. `openplayer-Setup` turns off after 2 minutes. **From then on, open the web UI (LED brightness, Spotify, OTA, etc.) at `http://openplayer.local/` on your home Wi-Fi.** The setup Wi-Fi is not left open (anyone could join it, and sharing Wi-Fi airtime makes audio dropouts more likely).
   - Failure: a reason such as wrong password / network not found is shown, and the LED blinks three times, twice, then returns to double blinks (waiting for setup). Nothing is saved, so just enter it again.
   - When joining the home Wi-Fi the board's radio channel can change, so the Mac may briefly drop off `openplayer-Setup`. If the result page disappears, go by the LED.
   - If the home Wi-Fi changes or keeps failing (5 times), `openplayer-Setup` reopens automatically.
   - With a guest network, client isolation or mDNS blocking, AirPlay/Spotify and `openplayer.local` will not be visible. In that case find the IP of `openplayer` in your router's admin page and open it directly.
   - **If only `openplayer.local` fails but the IP works**, your router/ISP DNS is answering `.local` names with a public IP instead. AirPlay and Spotify discovery are not affected. Bookmark the IP from the success page, and register the board's MAC for a DHCP static lease (address reservation) on the router so the IP does not change. To check: `dscacheutil -q host -a name openplayer.local`
2. **AirPlay**: pick `openplayer` in Control Center on iPhone/Mac. No separate account or token is needed.
3. **Bluetooth**: `openplayer` in the phone's Bluetooth list. To pair another phone, hold the button for 3 s.
4. **Spotify Connect** (Premium required, **off by default** since 0.3.9): in the **Spotify Connect** card of the web UI (`http://<board IP>/#spotify`) turn on **Enabled** -> reboot, then do the steps below. Playback may be blocked depending on the account, and leaving it on can make AirPlay connections fail (see "Known risks" below).
   1. Create an app at <https://developer.spotify.com/dashboard> (API: Web API; the Redirect URI is not used, so any value such as `http://127.0.0.1:8888/callback`) and copy the Client ID / Client Secret.
   2. Save both values in the same card and reboot the board.
   3. Spotify app -> device picker -> `openplayer` -> play. The app then hands the account login to the board (you never enter a password on the board).
   4. Check the state shown in the Spotify Connect card (hover it for `last_error`), or `state` and `last_error` in `GET /api/spotify/status` (table below).

## Reading the LED

A single green LED shows the status. While a phone is connected it shows playback state; otherwise it shows network state.

| LED | Meaning |
|---|---|
| Fast flicker (0.2 s interval) | Booting, trying to connect to Wi-Fi |
| Two blinks, 2 s pause, repeating | Setup needed: join `openplayer-Setup` and enter Wi-Fi |
| One short blink every 2.5 s | Ready (on home Wi-Fi, idle) |
| Blinking with a 1 s period | Phone connected, paused |
| Solid on | Playing |
| Blinking with a 0.5 s period | Bluetooth pairing mode (button 3 s). Ends when a phone connects or after 60 s |
| Three blinks, pause, repeating | Error |
| Four quick blinks (once) | Success: Wi-Fi connected, Bluetooth phone connected |
| Two brief off-blinks (once) | Button press received |
| Three blinks, twice (once) | Wi-Fi connection failed |

## Checking status numbers (`/api/system/info`)

`curl http://<board IP>/api/system/info` or the System section of the web UI.

| Field | Meaning |
|---|---|
| `source` | Source that currently owns the output (`idle`/`airplay`/`bluetooth`/`spotify`) |
| `dram_free`, `dram_largest` | Internal RAM available for task stacks. About 24 KB idle as of 0.3.5. If it drops to a few KB, AirPlay/HTTP connections fail |
| `bt_sample_rate` | A2DP sample rate (44100/48000). The I2S clock follows it directly (no resampling) |
| `bt_latency_ms` | Latency inside the board (FIFO prefill + I2S DMA + one frame). Also reported to the phone as delay |
| `bt_buffer_ms` | Amount queued in the FIFO during playback. If it keeps rising or falling over time, the phone and board clocks are drifting |
| `bt_underruns`, `bt_dropped` | Cumulative dropouts since boot (buffer ran empty / full and discarded). If they rise during playback, the sound cut out at that moment |
| `bt_trims` | Single frames added or dropped to follow the phone clock (since 0.3.15). A slow rise during playback is normal |

## Spotify tokens and known risks

The board uses three kinds of authentication with Spotify.

| Stage | What | `last_error` on failure |
|---|---|---|
| 1. Account login | Zeroconf blob handed over by the app -> Spotify AP session; reusable login stored in NVS | `Spotify login rejected` -> stored login is cleared; waits to be selected again in the app |
| 2. Access token | Developer app Client ID/Secret to `accounts.spotify.com/api/token` (client credentials, refreshed about every hour) | `Spotify token rejected; check developer app credentials` -> typo in ID/Secret, or the app was deleted. Retries every 30 s |
| 3. Track download | storage-resolve with the token from 2 -> CDN URL; per-track audio key over the AP session | `Spotify storage-resolve failed (token or network)` or `Spotify refused the audio key (code ....)` |

**Stage 3 has to be checked on the actual board.** Since late 2025 Spotify has often refused audio keys to unofficial librespot-family clients (cspot included). The librespot README says accounts created after a certain date get `audio key error 0 1` and that there is no known workaround ([librespot#1649](https://github.com/librespot-org/librespot/issues/1649)). If this board reports `Spotify refused the audio key (code 0001)`, it is the same issue, not a firmware bug. Also, using an app token (client credentials) rather than an account token for storage-resolve is a choice made in this fork; if that is refused you get `storage-resolve failed`. Neither case affects AirPlay or Bluetooth. Report which message appeared to decide the next step.

**Measured 2026-11-11 (AS-008, firmware 0.3.7):** up to 0.3.6, login (stage 1) was rejected with `BadCredentials (12)`. In 0.3.7, which replaced the very old client version cspot sent (`0x10800000000`) and `OS_UNKNOWN` with the same values as librespot 0.8 (`124200290`, `LINUX/X86`), login succeeded. Track playback, however, was blocked at stage 3 with `Spotify refused the audio key (code 0001)`. This appears to be a Spotify-side restriction on the user's account and cannot be fixed in firmware.

**Leaving Spotify on can make AirPlay fail.** While a Spotify session is connected, free internal DRAM drops to about 14 KB (largest block about 10 KB), so the AirPlay connection task (8 KB stack) cannot be created (`rtsp_server: Failed to create client task`). If your account cannot play, turn off **Enabled** in the Spotify Connect card and reboot. That turns off both discovery and the session, leaving only AirPlay and Bluetooth.

Before 0.3.2, a failure at stage 2 (wrong Secret, no internet) threw an uncaught exception and the board kept rebooting. Since 0.3.2 it logs the error and retries after 30 s.
