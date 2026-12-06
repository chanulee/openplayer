# LOVELACE / AS-008 rev A

The openplayer board: ESP32-WROVER-E-N8R8 + PCM5102A, **37 × 41 mm, 4 layers**, parts on the top side only (JLCPCB Economic PCBA works). USB-C power and the 3.5 mm AUX jack sit on the bottom edge; the module antenna extends past the top edge. There is no power switch: plugging in USB turns it on.

![board](images/pcba-iso.png)

## Files

| File | What it is |
|---|---|
| `lovelace-as-008.kicad_pro` / `.kicad_sch` / `.kicad_pcb` | KiCad 10 project, schematic and board |
| `AudioStream.kicad_sym`, `lib/`, `sym-lib-table`, `fp-lib-table` | project symbols and footprints (3D models not included) |
| `lovelace-as-008-revA-release.zip` | Gerbers and drill files for the PCB order |
| `bom.csv`, `cpl.csv` | BOM and pick-and-place file for JLCPCB assembly (rotations already corrected for JLC) |
| `images/` | renders: PCBA, top, bottom, assembly drawing (pin 1 / polarity), bottom test pads |
| `case/` | 3D-printable case (STEP + STL) |

To order and bring up a board, follow [BRINGUP.md](BRINGUP.md).

| Top | Bottom |
|---|---|
| ![top](images/pcba-top.png) | ![bottom](images/pcba-bottom.png) |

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

The I2S pins were reassigned so they leave the module in the same order as the DAC pins (BCK, DIN, LRCK), with no crossings. The firmware (`firmware/config/sdkconfig.defaults.lovelace-wrover`) uses the same pins. The traces are about 5 mm long, so the 33Ω series resistors were removed (critical length for a 1 ns edge is about 25 mm).

**Button:** short press = play/pause, double press = next track, 3 s = Bluetooth pairing (drops the connected phone and accepts a new one). Holding the button while plugging in USB enters ROM download mode (the CH340N has no DTR).

**Pop suppression.** XSMT has a 10k pull-down, so the DAC is muted during reset and boot. The firmware releases the mute on GPIO22 after the I2S clock has run for 20 ms, and before a sample-rate change, flush or `esp_restart` it mutes again and waits for the soft-mute ramp (5 ms). If USB is pulled suddenly, D5/C25 hold up the DAC supply. Across 16 behavioral-model conditions, the time from ESP32 brownout (assumed clock stop) to the common DAC supply reaching 3.1 V was at least 3.441 ms, above the 3 ms clock-stop criterion. This is a model result with resistive loads, an ideal buck and a fixed LDO dropout; it has not been measured. The XSMT path is handled against a separate 150-sample + 0.2 ms criterion.

The PJ-320D is a 4-pole (TRRS) jack. The footprint (`LOVELACE:Jack_3.5mm_PJ320D_Horizontal_ShouHan`) follows the Shou Han drawing: locating holes Ø1.0 mm (pin Ø0.75 mm), pad width along the plug axis 1.5 mm, and pad positions along the axis the same as KiCad `Connector_Audio:Jack_3.5mm_PJ320D_Horizontal` (within 0.1 mm of the drawing). Across the axis, the lands follow the drawing at 3.05–4.65 mm, outside the body (6.1 mm wide), extended by 0.2 mm at each end to 2.85–4.85 mm (2.0 mm long). The KiCad footprint uses 2.0–4.5 mm, which puts 1 mm under the body and does not cover the terminal tips. The J2 coordinate in `cpl.csv` is referenced to the locating pins, not the pad average (JLC pin vs. our hole: 0.000 mm). The drawing labels the terminals D, C, B, A starting from the opening (KiCad `R2`, `R1`, `T`, `S`) and gives no functions. Per the LCSC engineer's reply (2026-10-16) and the drawing's schematic, A = Tip, D = Ring 1, C = Ring 2, B = Sleeve. Terminal positions differ from where the contacts touch the plug. The assignment is A (`S`) = LINE_L, D (`R2`, opening side) = LINE_R, B (`T`) and C (`R1`) = GND. The long sleeve of a standard 3-pole plug bridges B and C.

Mounting hole H1 (M2, 2.2 mm NPTH) is at the top right, with no copper within a 5.5 mm diameter. It is about 11 mm from the antenna end, so nylon screws and spacers are recommended instead of metal.

## Layer stack

L1 parts + signals + GND pour, **L2 solid GND**, L3 solid +3V3_D, L4 signals + GND pour. +3V3_A (about 30 mA) is routed from the LDO to the DAC.

## Revisions

Earlier revisions (AS-001 to AS-007) are not included. AS-008 has the same circuit as AS-003 to AS-007; the later revisions only corrected the AUX jack land and wiring, removed vias touching SMD pads, enlarged the USB D− vias to the JLC standard size and added an unpopulated capacitor land (C26) on the eFuse ITIMER pin. All of them run the same firmware.
