# Licensing

openplayer combines code and designs under different licenses. Each part keeps its own license file.

| Part | License | File |
|---|---|---|
| Firmware base (AirPlay receiver, from [rbouteiller/airplay-esp32](https://github.com/rbouteiller/airplay-esp32)) and the changes made to it here | **Non-commercial use only** (upstream license) | [firmware/LICENSE](firmware/LICENSE) |
| cspot / bell (Spotify Connect) | GPLv3 | [firmware/components/spotify/cspot/LICENSE.md](firmware/components/spotify/cspot/LICENSE.md) |
| nanopb, Tremor and other vendored components | their own licenses | in each component directory |
| Hardware: board (KiCad files, Gerbers, BOM, CPL) and case (STEP/STL) in `hardware/` | **CERN-OHL-S-2.0** (strongly reciprocal open hardware) | [hardware/LICENSE](hardware/LICENSE) |

Because the firmware includes code that is licensed for non-commercial use only, together with GPLv3 code, **you may build and use openplayer for yourself, but you may not sell devices or firmware based on it** without permission from the upstream rights holders and without resolving the licence compatibility. Details: [docs/UPSTREAM.md](docs/UPSTREAM.md).

## Hardware notice

Copyright Chanwoo Lee 2026.

The hardware design files in `hardware/` are licensed under the CERN-OHL-S v2 (SPDX: `CERN-OHL-S-2.0`). You may redistribute and modify them, and make and sell products from them, under the terms of that licence; if you distribute modified designs or products made from them, you must make the modified design source available under the same licence. They are distributed WITHOUT ANY EXPRESS OR IMPLIED WARRANTY. Please see the CERN-OHL-S v2 for applicable conditions.

Source location: https://github.com/chanulee/openplayer

The hardware licence covers the board and case designs only. Firmware running on the board stays under the firmware licences above.
