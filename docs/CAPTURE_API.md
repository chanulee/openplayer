# PCM capture API

Registered only with the build option `CONFIG_AUDIO_CAPTURE_ENABLED=y`. It uses the same port as the existing web server and captures the AirPlay, Spotify and Bluetooth output going to I2S. It is enabled in the `openplayer-capture` environment.

| Request | Result |
|---|---|
| `POST /api/capture/start?seconds=3` | Integer seconds, 1–10. Resets the previous capture and arms. Returns JSON status |
| `GET /api/capture/status` | `state`, `frames`, `target_frames`, `sample_rate`, `channels`, `bits` |
| `GET /api/capture/wav` | Sends the finished clip as a chunked WAV. HTTP 409 if not complete |

States are `idle -> armed -> recording -> complete`. Recording starts when audio PCM arrives. On completion the buffer is frozen until the next start. A PSRAM allocation failure returns 503 and keeps the previous clip. Start also cancels a recording in progress and begins a new one. The existing web server uses a single request task, so other API calls wait during a download. If a download fails, the buffer can be downloaded again.

WAV data is little-endian stereo PCM16. A frame is 4 bytes and the WAV file length is `44 + frames * 4`. If playback is already running at start, recording begins with the next buffer. The output sample rate is recorded, not the source's original sample rate; a Bluetooth 48 kHz stream becomes a 48 kHz WAV. If the output rate changes during recording, the state becomes `rate_changed` and the WAV request is rejected with 409.

There is no authentication, persistent file storage or live streaming. Once the first PCM arrives, the requested length is filled even through I2S underrun silence. This is a development tool for checking receive/decode results.
