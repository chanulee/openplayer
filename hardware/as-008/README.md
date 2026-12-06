# LOVELACE / AS-008 rev A

All-in-one ESP32-WROVER-E-N8R8 + PCM5102A receiver board. **37 × 41 mm, 4 layers**, single-sided assembly (JLCPCB Economic PCBA possible). USB-C power and the 3.5 mm AUX jack sit on the bottom edge; the module antenna extends past the top edge. There is no power switch: plugging in USB turns it on.

![board](renders/latest/pcba-iso.png)

The full set of renders (PCBA, bare board, assembly drawing, per-layer routing, diff against the previous build, version history) is in `renders/latest/index.html`.

History (earlier boards are not included in this repo): AS-002 rev C had the same size and placement as AS-003; AS-003 fixed the AUX jack assignment, DAC mute and hold-up, JLC rotations and routing. AS-004 kept the AS-003 netlist and placement and only changed routing to remove 10 vias touching top-side SMD pads. AS-005 kept the AS-004 netlist, placement and routing and only corrected the AUX jack (J2) land to the Shou Han PJ-320D drawing (locating NPTH Ø1.0 mm, pad width 1.5 mm). AS-006 moved the J2 pads off the jack axis to the drawing position (3.85 mm), shifted J2 0.3 mm left and re-routed. AS-007 corrected the J2 terminal assignment per an LCSC engineer's reply; up to AS-006 the right channel and GND were swapped. AS-008 has the same circuit and BOM as AS-007; following a kicad-happy review it enlarges the USB D− vias to the JLC standard size and adds an unpopulated capacitor land on the eFuse ITIMER pin. Firmware remains compatible.

| | AS-001 (S3) | AS-002 rev B | **AS-008 rev A (current; same circuit as AS-003, differs only in AUX jack wiring, USB vias and ITIMER land)** |
|---|---|---|---|
| Size | 55 × 55 mm (3,025 mm²) | 35 × 50 mm (1,750 mm²) | **37 × 41 mm (1,517 mm², −50%)** |
| Power | USB-C + slide switch | USB-C + PCM12 switch | **USB-C, on when plugged in** |
| Buttons | BOOT + RESET (TL3342) | BOOT + RESET (B3U) | **1 button (B3U, GPIO0)** |
| AUX jack | CUI SJ1-3523N (THT) | same | **PJ-320D (SMD, C431535, land per manufacturer drawing)** |
| Buck inductor / output C | 4 × 4 mm / 47µF 1206 | same | **2.0 × 1.6 mm / 22µF 0805** |
| Mounting holes | M3 × 4 | M2 × 2 | **M2 × 1 (top right, NPTH, nylon screw recommended)** |
| Routing | — | incomplete | **complete (KiCadRoutingTools 3 passes + 3 hand-routed), DRC 0, 0 vias in pads** |
| Test pads | — | — | **11 on the bottom (power rails, UART, EN, IO0)** |

## Circuit

```
USB-C VBUS ─ TPS25947 eFuse (UVLO 4.26V / OVLO 5.80V / ILIM ≈0.65A) ─ +5V
   ├ CC1/CC2 5.1k                 +5V ─ TPS62162 buck (2.2µH 2016) ─ +3V3_D (L3 plane, ESP32)
   └ D+/D− ─ USBLC6 ─ CH340N ─ UART0   +5V ─ RB551V ─ +5V_DAC (220µF hold-up) ─ TPS7A2033 ─ +3V3_A
ESP32-WROVER-E  GPIO21 BCK / GPIO19 DIN / GPIO18 LRCK ─ PCM5102A (AVDD·CPVDD·DVDD = +3V3_A)
                GPIO22 ─ XSMT (10k pull-down = muted by default)    ─ 470Ω/2.2nF ─ ESD ─ PJ-320D
                GPIO23 LED, GPIO0 button (+10k pull-up), EN = 10k/1µF RC
```

| Signal | ESP32 | Module pin |
|---|---|---|
| I2S BCK | GPIO21 | 33 |
| I2S DIN | GPIO19 | 31 |
| DAC mute (XSMT, low = muted) | GPIO22 | 36 |
| I2S LRCK | GPIO18 | 30 |
| Status LED | GPIO23 | 37 |
| Button / download mode | GPIO0 | 25 |
| UART0 RX / TX | RXD0 / TXD0 | 34 / 35 |

The I2S pins were reassigned so they leave the module in the same order as the DAC pins (BCK, DIN, LRCK), with no crossings. The firmware (`config/sdkconfig.defaults.lovelace-wrover`) uses the same pins. The traces are about 5 mm long, so the 33Ω series resistors were removed (critical length for a 1 ns edge is about 25 mm).

**Button:** short press = play/pause, double press = next track, 3 s = Bluetooth pairing (drops the connected phone and accepts a new one). Holding the button while plugging in USB enters ROM download mode (the CH340N has no DTR).

**Pop suppression.** XSMT has a 10k pull-down, so the DAC is muted during reset and boot. The firmware releases the mute on GPIO22 after the I2S clock has run for 20 ms, and before a sample-rate change, flush or `esp_restart` it mutes again and waits for the soft-mute ramp (5 ms). If USB is pulled suddenly, D5/C25 hold up the DAC supply. Across 16 behavioral-model conditions, the time from ESP32 brownout (assumed clock stop) to the common DAC supply reaching 3.1 V was at least 3.441 ms, above the 3 ms clock-stop criterion. This is a model result with resistive loads, an ideal buck and a fixed LDO dropout; it has not been measured. The XSMT path is handled against a separate 150-sample + 0.2 ms criterion.

The PJ-320D is a 4-pole (TRRS) jack. The footprint (`LOVELACE:Jack_3.5mm_PJ320D_Horizontal_ShouHan`) follows the Shou Han drawing: locating holes Ø1.0 mm (pin Ø0.75 mm), pad width along the plug axis 1.5 mm, and pad positions along the axis the same as KiCad `Connector_Audio:Jack_3.5mm_PJ320D_Horizontal` (within 0.1 mm of the drawing). Across the axis, the lands follow the drawing at 3.05–4.65 mm, outside the body (6.1 mm wide), extended by 0.2 mm at each end to 2.85–4.85 mm (2.0 mm long). The KiCad footprint uses 2.0–4.5 mm, which puts 1 mm under the body and does not cover the terminal tips. The J2 coordinate in `cpl.csv` is referenced to the locating pins, not the pad average (JLC pin vs. our hole: 0.000 mm). The drawing labels the terminals D, C, B, A starting from the opening (KiCad `R2`, `R1`, `T`, `S`) and gives no functions. Per the LCSC engineer's reply (2026-10-16) and the drawing's schematic, A = Tip, D = Ring 1, C = Ring 2, B = Sleeve. Terminal positions differ from where the contacts touch the plug. The assignment is A (`S`) = LINE_L, D (`R2`, opening side) = LINE_R, B (`T`) and C (`R1`) = GND. The long sleeve of a standard 3-pole plug bridges B and C. `audit_pcb.py` and `pinout_check.py` check this assignment by distance order from the opening rather than by name.

Mounting hole H1 (M2, 2.2 mm NPTH) is at the top right, with no copper within a 5.5 mm diameter. It is about 11 mm from the antenna end, so nylon screws and spacers are recommended instead of metal.

## Layer stack

L1 parts + signals + GND pour, **L2 solid GND**, L3 solid +3V3_D, L4 signals + GND pour. +3V3_A (about 30 mA) is routed from the LDO to the DAC.

## Generation

### Rendering tools

Rendering code, viewer, dependencies and tests are in [`rendering/`](rendering/README.md). `make_board.sh` calls `rendering/render_board.py`.

```sh
bash rendering/run.sh                        # STEP-based interactive viewer (http://127.0.0.1:8877)
./rendering/render_extra.sh                  # extra renders: KiCad 3D multi-angle views, per-layer SVG/PDF (not kept in the repo)
```

### Silkscreen editor

From the repo root, run `python3 tools/silkscreen_editor.py` and open the full local URL it prints.
It uses KiCad 10's Python and CLI automatically; no extra packages are needed.
If KiCad is installed elsewhere, set `KICAD` to that app's `Contents` path.

- Place SVGs and text on the front and back, and adjust them by dragging or by entering mm position, size and rotation.
- Coordinates are from the top left of the selected side. The back is edited as read from outside; PCB coordinates and mirroring are handled automatically.
- Opaque SVG areas become solid silkscreen. If the SVG has a white background, select the exclude-white-background option. External images, scripts and animation inside the SVG are not supported.
- SVGs are sampled at 0.025 mm and saved as filled KiCad shapes. Complex curves are approximated; the original SVG is kept in the edit file. The text preview font differs from the actual KiCad font.
- Turning on the copper/pad overlay shows the current side's traces and the board outline (copper planes omitted). Silkscreen over mask-covered traces is allowed.
- The print/interference check applies the unsaved layout to a temporary PCB, renders it with the real KiCad font, and marks silkscreen conflicts on the current side with red boxes and numbers. The original PCB is not changed. Go back to editing, fix, and check again. The full fabrication check is done by `make_board.sh`.
- Save to PCB updates the current board file (`lovelace-as-008.kicad_pcb`) and `silkscreen.json`. The editor shows the board ID and rev. It manages the existing board-level silkscreen and leaves footprint silkscreen, copper and placement unchanged.
- Before saving, it keeps one backup of the PCB as `.silk-backup.kicad_pcb` and of the previous layout as `silkscreen.json.bak`. It refuses to save if another program has modified the file. Close the KiCad project when saving.
- `silkscreen.json` is also applied when regenerating with `make_board.sh`. Saving in the editor alone does not update the Gerbers or release ZIP. Before fabrication, run the generation commands below and DRC to check pad and edge interference.

Tests: `node tests/test_silkscreen_mask.js`; with KiCad's Python, `-m unittest discover -s tests -p test_silkscreen.py -v`.

```sh
./make_board.sh               # regenerate + JLC check + route + checks + release zip + renders
RENDER=0 ./make_board.sh      # skip renders
./make_board.sh anneal 3      # re-search passive placement (seed 3)
ROUTER=freerouting REROUTE=1 ./make_board.sh   # for comparison: route with FreeRouting
```

| Script | Role |
|---|---|
| `plan_pcb.py` | Netlist, manual placement of large parts and DAC surroundings, check rules, LCSC part numbers |
| `autoplace.py` | Anneals the remaining passives using the skill checker's rules (spacing, edges, keep-outs, near/apart) and per-pin wire length as cost |
| `build_pcb.py` | Generates board, schematic, BOM, CPL and the FreeRouting DSN; hand-drawn routes (buck SW, USB D+/D−, VBUS, plane vias); fixed UUIDs |
| `jlc_check.py` | Checks pads and polarity against JLC/EasyEDA part data, writes `cpl.csv` with JLC rotation/origin, reports stock and Basic/Extended |
| `finish_pcb.py` | (For FreeRouting, imports the .ses) removes unused vias by KiCad connectivity, adds bottom test pads, fills planes |
| `rendering/render_board.py` | 3D PCBA and bare board, assembly drawing, per-layer copper, routing by net type, diff against the previous build, `index.html` |
| `pinout_check.py` | Checks 305 contracts: datasheet pins and passive value/net/population |
| `sim/power_path.py` | ngspice power-path behavioral model: run/measurement checks, eFuse start-up, ESP32 pulse load, C25 hold-up over 16 conditions (3.1 V / clock-stop criteria) |
| `rendering/render_extra.sh` | Extra renders: 3D views (6 sides + 6 angles), per-layer SVG, all-layer PDF, board SVG, schematic PDF (`QUALITY=basic` is faster). U1, J1 and J2 have no KiCad 3D model, so LCSC/EasyEDA STEP files (`lib/3d/`) are used |
| `audit_pcb.py` | Coordinate and pin-net readback, decoupling pad distance, pad shape vs. library, AUX jack contact order |

The power check needs `ngspice` on PATH.

Requirements: KiCad 10 (`/Volumes/KiCad` mounted) and three things under `work/tools/` at the repo root: a [pcb-layout-skill](https://github.com/studio-edul/pcb-layout-skill) checkout (`pcb-layout-skill/`; set `SKILL` if elsewhere), [KiCadRoutingTools](https://github.com/drandyhaas/KiCadRoutingTools) v0.23.0 (`krt/`), and a venv with numpy, scipy and shapely (`krt-venv/`). After installing, run `krt-venv/bin/python krt/build_router.py` to fetch the router binary. The FreeRouting comparison additionally needs FreeRouting 2.5.0 and a Java 25 runtime.

Routing uses KiCadRoutingTools. Comparison with FreeRouting on the same placement (both DRC 0):

| | FreeRouting | KiCadRoutingTools (current) |
|---|---:|---:|
| Signal length / segments | 442mm / 371 | 403mm / 239 |
| Segments under 0.2mm | 53 | 9 |
| Power 0.225mm neck-downs | VBUS·+5V·+5V_DAC·+3V3_A 14mm | none (only 2mm of 0.25mm hand routing) |
| Audio nets on B.Cu (over the digital power plane) | DAC_L/R, LINE_L 6 vias | none |
| Minimum analog–noisy spacing (same layer) | 0.37mm | 1.14mm |
| Signal vias | 35 | 32 |
| Reproducibility | differs per run | always the same |

KiCadRoutingTools routes in three passes: (1) audio nets (DAC_L/R, LINE_L/R, VNEG, CAPP/CAPM, LDOO) on F.Cu only, (2) power (VBUS, +5V, +5V_DAC, +3V3_A, SW) at a fixed 0.3 mm (no neck-down), (3) everything else at 0.2 mm (down to the board minimum of 0.15 mm where there is no room). The +5V_DAC run from C25 to D5 is drawn by `build_pcb.py` along the right edge, because the router crossed the three I2S lines and pushed I2S to the bottom layer. The eFuse OVLO and ILIM (center pins of the 2 × 2 mm QFN) are also drawn by `build_pcb.py`, because with vias kept off the pads the router could not find an escape. Passes (2) and (3), which place vias, use `--same-net-pad-clearance 0.1` to keep vias at least 0.1 mm from same-net SMD pads, since an unfilled via in a pad wicks solder away during reflow. After pass (1) the audio routing is locked so passes (2) and (3) cannot rip it up and move it to B.Cu when blocked. `audit_pcb.py` fails if any via touches a top-side SMD pad. Board item UUIDs are fixed, so the same design always produces the same routing.

## Status (2026-10-19, AS-008)

- Placement check ERROR 0 / WARN 0, 76% utilization. Datasheet pin check 142/142 (including J2).
- KiCad DRC 0, unconnected 0, schematic parity 0, ERC 0 (`make_board.sh` stops before release on any violation). Decoupling pad distance 19/19, library pad match 55/55, JLC part data check 53/53 (C26 excluded as unpopulated).
- Release audit 0/0 (including BOM and CPL), Gerber netcheck shorts 0 / opens 0. `lovelace-as-008-revA-release.zip` contains Gerbers, drill, IPC-D-356, and JLC-format BOM / CPL.
- Versus AS-006: J2 net assignment (D = LINE_R, B = GND), ESD diode D2 position (24.5, 30.0 → 25.0, 33.9 mm), and the resulting re-route (328 segments, 96 vias, length 496 → 501 mm, LINE_R 24.4 → 29.2 mm, audio nets 0 on B.Cu and 0 vias). Minimum same-layer spacing between LINE_R and the buck SW net is 4.18 mm (AS-006: 5.6 mm or more). LINE_R is a low-impedance line after R12 470Ω with the L2 GND plane directly below, so this is not considered a problem, but on the first board right-channel noise will be compared against the left. J2 land and BOM are unchanged; in the CPL only the D2 line changed.
- Versus AS-007: the four USB_DM vias went from 0.4/0.2 to 0.45/0.2 mm (JLC multilayer standard minimum diameter 0.45 mm; there are now no vias under 0.45 mm, and the net class and board minimum are 0.45 mm too). An unpopulated 0402 C26 (ITIMER–GND) was added on U6 ITIMER (pin 10), connected directly with 2 mm. The C26 pads have copper and mask openings only, no solder paste (a KiCad DNP flag alone does not remove it from the paste Gerber, so `build_pcb.py` drops the F.Paste layer). The TPS259470A is current-limiting, not a circuit breaker: when the load exceeds ILIM it clamps output current at ILIM, and if that lasts long enough to overheat it turns off and restarts after 110 ms. With C26 empty, the limit applies as soon as ILIM is exceeded (the fastest response per the datasheet). If Wi-Fi peaks hit this limit on the first board and 3.3 V sags, fit 1–10 nF at C26; short peaks between ILIM and 2 × ILIM then pass unlimited for about 0.8 ms per nF. Current above 2 × ILIM is limited quickly regardless of C26. C26 sits where R16 was; R16 moved next to U6 EN/UVLO (pin 1) at (11.7, 35.88 mm), shortening POWER_EN from 13.3 to 6.1 mm. Only VBUS, +5V, GND, POWER_EN and ITIMER routing changed (330 segments, 98 vias, 495 mm); audio nets are unchanged (F.Cu only, 0 vias, LINE_R 29.2 mm). BOM is unchanged; in the CPL only the R16 line changed.
- Ordering and first-board bring-up steps are in [BRINGUP.md](BRINGUP.md).
