# AS-008 rev A ordering and first-board bring-up

Nothing has been verified on real hardware yet. The values below are expectations from datasheets; write measured values next to them to close the open items one by one.

## 1. JLCPCB order

1. Run `./make_board.sh`. If it passes end to end, `lovelace-as-008-revA-release.zip` (Gerbers, drill), `bom.csv` and `cpl.csv` are current. The script stops partway on DRC/ERC violations, JLC part check failures, audit failures, stock lookup failures, missing parts, or stock under 100 (or under the quantity needed for one board).
2. PCB: 4 layers, 1.6 mm, 37 × 41 mm. No impedance control needed (USB 2.0 Full Speed and a few mm of I2S).
3. PCBA: top side only. The bottom has no parts, only 11 test pads (not in the BOM or CPL).
4. **Check orientation in the placement preview.** `cpl.csv` holds rotations and origins recalculated by `jlc_check.py` against JLC footprints. Using KiCad values as-is would rotate these parts:

   | Part | KiCad rotation | CPL (JLC) rotation | What to check |
   |---|---:|---:|---|
   | U2 PCM5102A | 180 | 90 | Pin 1 dot at bottom right (C12 side) |
   | U4 TPS7A2033 | 0 | 180 | Pin 1 (IN) at top, C8 side |
   | U5 USBLC6 | 0 | 270 | Pin 1 at top left |
   | U7 CH340N | 0 | 270 | Pin 1 at top left (U5 side) |
   | C25 220µF tantalum | 90 | 270 | + mark (band) at the bottom (DAC side) |
   | D5 RB551V | 270 | 270 | Cathode band at the top (5VD side) |
   | D4 LED | 0 | 0 | By design the cathode is on the left (module side). Manufacturer vs. JLC numbering mismatch unresolved: check mounting orientation |

   For J2 (AUX jack), check position rather than rotation. The two locating pins under the jack must sit over the two board holes. `cpl.csv` is pin-referenced, and pin-to-hole clearance is only 0.125 mm.

   In `renders/latest/assembly-top.png` the red dot is pin 1, K is the cathode, and + is the tantalum +. If anything differs from the preview, fix the rotation on the order page or ask for a JLC engineer check.
5. There are 19 Extended parts (a loading fee per type). `jlc_check.py` re-queries stock on every run. In a re-check passed on by the user, all 32 types were in stock, the lowest being PCM5102A at 2,705. A lookup is not a reservation, so re-check stock on the order page right before payment, including the order quantity and assembly attrition.
6. **Specify assembly rails (process edges) on the left and right only, at least 5 mm wide, separated by mouse bites** ([JLC rail guide](https://jlcpcb.com/help/article/how-to-add-edge-rails-fiducials-for-pcb-assembly-order)). Parts are close to the right edge, so also check the break-off tabs against them. At the top the module antenna extends 6.2 mm past the board; at the bottom J2 extends about 2.3 mm (per drawing: 0.25 mm body front + 2.0 mm nozzle) and J1 0.5 mm. Top and bottom rails would overlap parts. Set rail positions on the order page or ask for a JLC engineer check.

## 2. On arrival, before power

- Visual check: bridges between U2 (TSSOP-20) pins, side fillets on U6 (QFN 2 × 2 mm) and U3 (WSON), orientation of C25, D5 and D4.
- Measure resistance between the bottom test pads with a multimeter. Do not power up if any is near 0Ω.

  | Pads | Expected |
  |---|---|
  | VBUS–GND | Several hundred kΩ or more (dividers 383k+100k, 255k+100k) |
  | 5V–GND, 5VD–GND | A few kΩ or more (5VD rises slowly as the tantalum charges) |
  | 3V3–GND, 3V3A–GND | Several hundred Ω or more |

## 3. First power

- If possible, start with a USB meter that shows current, or a 5 V supply limited to 0.3 A. The eFuse limits at 0.56–0.75 A, but a lower limit is safer for first power.
- Measure at the bottom pads.

  | Pad | Expected |
  |---|---|
  | VBUS | Input as-is (4.75–5.25V) |
  | 5V | Tens of mV below VBUS |
  | 5VD | About 5V − 0.3V (Schottky) |
  | 3V3 | 3.3V ±3% |
  | 3V3A | 3.3V ±1% |
  | EN | 3.3V (after about 10 ms via 10k/1µF) |
  | IO0 | 3.3V, 0V with the button pressed |

- Idle current without firmware is expected to be about 50–100 mA. Disconnect immediately above 300 mA.

## 4. Firmware

1. Hold the button (IO0) while plugging in USB, then release. The CH340N has no DTR, so there is no automatic download mode.
2. A CH340 USB serial port should appear on the computer. If not, look at USB D+/D−, the USBLC6 and the CH340N (an external USB-UART can be connected to the bottom TX/RX pads instead).
3. Flash. For the first board, erase the whole chip and write firmware and web UI together ([FLASHING.md](../../docs/FLASHING.md); a browser method is also available).

   ```sh
   sh tools/flash.sh --erase
   ```

   Build with the PlatformIO env `openplayer` (firmware 0.3.0 or later), which sets `CONFIG_MUTE_GPIO=22`. **Firmware without this setting (0.2.x) leaves the DAC muted and produces no sound** (XSMT pull-down). The firmware version is shown on the web UI info screen.
4. Replug USB (without the button) and check the 115200 bps log for PSRAM 8MB, flash 8MB, `Mute GPIO 22 initialized` and `I2S initialized`. The status LED should light.

## 5. Functions

- Wi-Fi: join the `openplayer-Setup` AP and configure the home Wi-Fi.
- Sound: play a **left/right channel test track** over AirPlay. Left must come out on Tip (L) and right on Ring (R). This verifies the AUX jack assignment corrected in AS-007 per the LCSC reply (A = L, D = R, B·C = GND). For more certainty, insert a plug before powering up and check continuity Tip–A, Ring–D, Sleeve–B·C. During playback the R10 pad (XSMT) should be 3.3 V.
- Bluetooth: button 3 s → pair from the phone → A2DP playback. Listen for pops when switching to a 48 kHz source.
- Spotify Connect: select the device in the app → play.
- USB ground noise: connect an amplifier, stop playback and turn up the volume. Compare a phone charger and a PC USB port. If a buzz (Wi-Fi transmit cycle) is heard only on the PC, it is a ground loop. Recommend a charger, or use a ground loop isolator.

## 6. Pops and protection behavior

- Connect an amplifier input at low volume instead of earphones and check: (1) power-on, (2) unplugging USB during playback, (3) source switching, (4) reboot after OTA or a settings save. The 5–10 ms for the unplug-during-playback hold-up (D5/C25) is a nominal calculation. In the 16-condition behavioral model the common DAC supply took at least 3.441 ms to reach 3.1 V, against a 3 ms clock-stop criterion. Actual clock stop, mute completion and pops must be confirmed by measurement. With an oscilloscope, capture 5VD and the line output together.
- (Optional) Variable supply: operates at 5.5 V, cuts off at 5.9–6.0 V (OVLO 5.63–6.00 V), turns off below 4.1–4.4 V (UVLO).
- (Optional) In the enclosure, check Wi-Fi RSSI and dropouts with A2DP + Wi-Fi in use together.

## 7. eFuse current margin (without an oscilloscope)

R15 5.1k sets the current limit to 0.65 A (0.56 A minimum). The load calculated from datasheet peaks is about 0.33 A at 5 V, so the margin is about 40%. In ngspice simulation it first collapsed when the 3.3 V-side peak exceeded 0.6 A (0.5 A at 4.4 V input). If the margin is insufficient, 5 V sags momentarily. But the buck holds 3.3 V as long as its input is above about 3.5 V, so **besides ESP32 resets, there can also be DAC supply and output noise without a reset.** Resets are checked with the logs below; momentary sags and noise need measurement of the power rail and line-output waveforms. The log checks in this section are a first stability check and do not replace power quality verification.

**What to use**
- `reset_reason` and `uptime_s` on the web UI info screen (or `/api/system/info`). The firmware enables the brownout detector (about 2.43 V); a brownout reset shows the reason as `brownout`.
- The `Boot: reset reason` line and `Brownout detector was triggered` in the serial log (115200 bps).
- A USB cable with a voltage display only shows charger-side VBUS. If it is under 4.75 V, change the charger or cable. This is the voltage before the eFuse, so sags inside the board are not visible.
- With a multimeter, also record the average at the 5V and 3V3 pads in each scenario. Momentary sags are not captured.

**Scenarios** (note `uptime_s` at the start; at the end check the reset reason and whether uptime continued)

| # | Scenario | Duration | VBUS (cable) | Reset reason | Uptime continued | Audio dropouts |
|---|---|---|---|---|---|---|
| ① | 10 cold boots (unplug/replug USB) | 30 s each | | `poweron` each time | — | — |
| ② | Wi-Fi connected + AirPlay playback | 30 min | | | | |
| ③ | A2DP playback + Wi-Fi kept connected (coexistence) | 30 min | | | | |
| ④ | OTA update during Spotify playback | once | | `software` after OTA | — | — |
| ⑤ | Repeat ② far from the router (weak signal = max TX power) | 30 min | | | | |
| ⑥ | Repeat ② with a weak charger / long cable (VBUS 4.8 V or less) | 30 min | | | | |

**Verdict**
- Pass: ① boots normally with `poweron` every time. In ②–⑥ uptime is not interrupted and the reset reason does not change.
- Fail: if `brownout` or any unexpected reset appears even once, record the scenario and first fit 1 nF at the empty C26 land (0402, top right of U6). The ITIMER capacitor sets how long short peaks between ILIM and 2 × ILIM pass without current limiting (U6 is current-limiting, not a breaker). From datasheet values (1.8 µA discharge, 1.51 V threshold), 1 nF is about 0.8 ms and 10 nF about 8 ms. If unchanged, go to 10 nF, then change R15 to 4.3k (0402, 1%) (current limit 0.78 A, 0.66–0.89 A). Re-test the modified board in the same scenarios, and in the next rev change the R15 value in `plan_pcb.py` and the expected value in `pinout_check.py` together.
- With an oscilloscope, probe the 5V and 3V3 pads together to see the depth of the sag. Trigger on 5V falling at 4.6 V.

## Bottom test pads

Shown with names in `renders/latest/bare-bottom.png`: VBUS, 5V, 5VD (+5V_DAC), 3V3 (+3V3_D), 3V3A, GND, GND2, TX, RX (ESP32-side UART0), EN (short to GND to reset), IO0 (short to GND for the download-mode condition). XSMT has no room on the bottom, so measure it at the top-side R10 pad.
