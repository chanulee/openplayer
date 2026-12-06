# Licensing

openplayer combines code and designs under different licenses. Each part keeps its own license file.

| Part | License | File |
|---|---|---|
| Firmware base (AirPlay receiver, from [rbouteiller/airplay-esp32](https://github.com/rbouteiller/airplay-esp32)) and the changes made to it here | **Non-commercial use only** (upstream license) | [firmware/LICENSE](firmware/LICENSE) |
| cspot / bell (Spotify Connect) | GPLv3 | [firmware/components/spotify/cspot/LICENSE.md](firmware/components/spotify/cspot/LICENSE.md) |
| nanopb, Tremor and other vendored components | their own licenses | in each component directory |
| three.js (loaded from a CDN by the case viewer) | MIT | not vendored |
| NewStroke font data used by the board renderer | see file | [hardware/as-008/rendering/NEWSTROKE-LICENSE.txt](hardware/as-008/rendering/NEWSTROKE-LICENSE.txt) |
| Hardware (board, case, stand), scripts and docs written for this project | **not yet decided** | — |

Because the firmware includes code that is licensed for non-commercial use only, together with GPLv3 code, **you may build and use openplayer for yourself, but you may not sell devices or firmware based on it** without permission from the upstream rights holders and without resolving the licence compatibility. Details: [docs/UPSTREAM.md](docs/UPSTREAM.md).
