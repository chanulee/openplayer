# Case

A two-part 3D-printable case for the AS-008 board, closed with four M2 screws and nuts.

| File | Part |
|---|---|
| `openplayer-case-top.step` / `.stl` | top shell, with the button cap printed in place |
| `openplayer-case-bottom.step` / `.stl` | bottom shell with a 1.2 mm recess for the board and the logo |

Units are millimetres. STEP is the exact CAD model (edit it in Fusion, FreeCAD, Onshape); STL is for the slicer.

## Printing

- Made for an FDM printer with a 0.4 mm nozzle and 0.2 mm layers (flat tops sit between 0.2 mm slice planes).
- Put both parts on the bed with the split face (the flat face where they meet) down.
- Supports: **build plate only**. They hold up the inside ceiling of the top shell and the underside of the button flange.
- Wall over the parts is 1.8 mm; clearance around the board is 0.4 mm (0.1 mm at the front, so the USB-C and AUX faces sit against the openings).

## Assembly

1. After printing, press the button cap firmly once. The two thin tabs that hold it to the top shell break, and the cap then moves 0.5 mm, kept in by its flange.
2. Lay the board in the bottom shell's recess, put the top shell on, and fit four **M2 × 4 mm** socket-head screws from the top into four **M2 nuts** in the bottom pockets.

## Known limits

- Not yet checked with a real print and board.
- Below the USB-C opening the bottom shell's front wall rises 1.2 mm. The plug's metal part clears it, but a cable with a large moulded housing may not go all the way in.
