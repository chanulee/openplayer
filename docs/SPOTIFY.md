# Spotify Connect integration

The firmware builds AirPlay and Spotify Connect together. The Spotify path is wired end to end: device discovery -> account link -> Spotify server authentication -> track metadata, audio key and CDN URL requests -> download, decryption and Vorbis decoding -> the shared I2S output path. Verifying playback with a real account on the board is still outstanding.

## Requirements and setup

- ESP32 with PSRAM (this board: ESP32-WROVER-E N8R8), 2.4 GHz Wi-Fi and an internet connection.
- A Spotify Premium account. Linking the device the first time needs the phone/Mac on the same LAN with working mDNS.
- Your own Spotify developer app Client ID / Client Secret, from the [Spotify Dashboard](https://developer.spotify.com/dashboard). This implementation does not use a user OAuth redirect server.

1. Upload the firmware and SPIFFS with the commands in the README (see [FLASHING.md](FLASHING.md)) and connect to your home Wi-Fi.
2. Open the board's web UI at `http://<IP>/` and go to the **Spotify Connect** card (`http://<IP>/spotify` jumps straight to it).
3. Save the Client ID / Client Secret and reboot the board. The values are stored in NVS and are never returned in GET responses or the settings page. You do not enter an account password.
4. Pick the board in the Spotify app's device list and play. The default device name is `openplayer`, the same as AirPlay; you can change it in the general settings and reboot.
5. To check without a DAC, run `python3 tools/capture.py http://<IP> --seconds 3 -o spotify.wav` and start Spotify playback. If playback is already running before the command, capture starts with the next PCM.

The Client Credentials request is an HTTPS POST following [Spotify's documentation](https://developer.spotify.com/documentation/web-api/tutorials/client-credentials-flow). User account authentication uses a separate Zeroconf login blob and a Spotify AP session; the two credentials serve different roles. HTTPS certificates and host names are verified, and the connection is made after internet time sync has started.

The Client Secret and reusable login are stored in this development board's NVS. Default NVS is not encrypted and the settings page is plain HTTP on the LAN. Use it only on a trusted private network. Do not put your Secret in the firmware source or in Git.

## Output and switching

- All sources write I2S from the same playback task. No separate task writes the DAC concurrently.
- Spotify PCM goes into a 64 KB PSRAM FIFO. When the buffer is full, backpressure is applied to the decoder.
- AirPlay, Spotify and Bluetooth have no fixed priority. A new play/resume request takes the output. The previous source receives a pause request (Spotify yield, AVRCP pause) and its pending PCM is discarded.
- Discovery and AirPlay sessions are kept. AirPlay 2 remote MRP pause is not implemented, so the sending app is not guaranteed to switch to a paused state. Late flush/end/LED events from inactive Spotify/AirPlay sessions are handled so they do not affect the currently selected output.
- Spotify pause, next, previous, seek and volume are handled, and the device's playback controls are forwarded to the current source. Mute is volume 0 and restoring the previous volume.
- Volume is managed separately and saved to NVS after a change. The output's volume ramp, channel selection and WAV capture are shared.
- Spotify currently requests Ogg Vorbis 320 kbps; load on real hardware is still unverified. The supported profile is I2S / 44.1 kHz output. The ported Vorbis path accepts 44.1 kHz stereo streams; other formats log an error and are not played. The firmware builds Spotify and Bluetooth together. Free internal RAM and dropouts under Wi-Fi/BT coexistence in this combination must be measured on the real device.

Track start notifications are sent when PCM leaves the output FIFO. This differs from actual I2S output by the DMA latency. It does not provide precise multi-room sync.

## API and troubleshooting

| Path | Function |
|---|---|
| `GET /spotify` | Redirects to the Spotify Connect card of the main web UI (`/#spotify`) |
| `GET /spotify_info?action=getInfo` | Spotify Zeroconf device info |
| `POST /spotify_info` | Form-encoded `addUser` request from the Spotify app |
| `POST /api/spotify/config` | Saves `client_id`, `client_secret` form fields; applied after reboot |
| `GET /api/spotify/status` | State, whether an account is linked, track info and volume, last failure reason (`last_error`). Never returns the Secret |
| `POST /api/spotify/forget` | Deletes only the account login. Developer app settings are kept |

`needs_configuration` means no developer app is configured, `waiting_for_login` means waiting for the app to link the device, `connecting` means server authentication is in progress, and `connected` means login is complete. `playing`, `paused` and `connection_failed` are also shown. Network errors are retried; an account authentication rejection clears the stored account and waits for a new link. To switch to another account, run "forget account" on the settings page first.

The meaning of `last_error` and Spotify's audio key refusals since late 2025 are covered in [FLASHING.md](FLASHING.md#spotify-tokens-and-known-risks). If the device does not appear, check that you are on the same LAN and that there is no client isolation or mDNS blocking. If it appears but cannot play, check the UART log for authentication, token, storage-resolve or Vorbis errors. `storage-resolve`, which returns the track download URL, is an unofficial internal Spotify interface and can fail due to server changes or developer app permissions. A valid Client ID / Secret alone does not guarantee actual track playback.

## What has been checked

- Firmware build and link for the WROVER board.
- PCM FIFO boundaries, wraparound and backpressure.
- AirPlay/Spotify/Bluetooth output ownership switching, resume after interruption, keeping the buffer on pause, dropping old PCM on flush, volume range.
- Percent encoding, `+`, duplicate keys and rejection of bad input in the link form.
- WAV header, and file preservation and truncated-data checks in the Mac download.

Real device discovery, Premium account login, Spotify server/CDN access, continuous track playback and sound quality must be checked with the board and your own account. See [UPSTREAM.md](UPSTREAM.md) for source origins and distribution terms.

## Feature review (2026-10-14)

Control from another phone on the same Spotify account can be handled by cspot's SPIRC user channel design, but verification with two real devices is still outstanding. Automatic ownership hand-over to a different account is not implemented yet. Shuffle/Repeat messages are currently only received and notified, so they are not listed as supported.
