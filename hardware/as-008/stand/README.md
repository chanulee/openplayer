# LOVELACE AS-008 PCB stand

Load the [STL](lovelace-as-008-stand.stl) into a slicer with the flat bottom on the build plate. The [STEP](lovelace-as-008-stand.step) is for CAD editing. Model units are mm.

- Top surface tilted 10°; low outer end 5.5 mm, high end 13.2 mm.
- 37.5 × 41.5 mm pocket for the 37 × 41 mm PCB. A 0.5 mm high lip runs along all four sides of the pocket, with 0.25 mm clearance per side.
- Two M2 pilot holes, Ø1.75 × 3.8 mm. Turning the PCB 180° lines H1 up with the hole on the opposite diagonal. Tap the hole you use for M2 and fix the board with one M2 × 5 mm nylon screw.

To change dimensions, edit [build_stand.py](build_stand.py) and run the command below from this folder. It reuses the `cadquery-ocp` environment used for PCB rendering.

```sh
../rendering/.venv/bin/python build_stand.py
```
