# PCB rendering tools

This folder holds the rendering code, browser UI, model cache, Python environment and tests.
The PCB and part sources live in the parent directory; generated output goes to `../renders/`.
The viewer UI is in Korean; labels below are given in English followed by the Korean label in quotes.

## Running

`rendering/` works unchanged when copied or moved into any board folder with the same layout.
It picks the `.kicad_pcb` named by `board.name` in the parent folder's `placement.json`.
Without `placement.json`, the parent folder must contain exactly one PCB.
If the configured PCB is missing or there are several candidates, it reports an error.
Display and download names follow the selected PCB file name; output goes to that PCB folder's `renders/svg/`.
Keep custom STEP files in the board folder's `lib/3d/` together with their `${KIPRJMOD}` references.

Simplest way to run (needs Python 3.10–3.13; `run.sh` looks for a suitable version in the order python3.13 → 3.10 → python3, and rebuilds an existing `.venv` made with a different version):

```sh
bash rendering/run.sh
```

Run this from the board folder. From elsewhere, give the path to `run.sh`.
On first run it installs the Python environment, dependencies and any missing official models as needed (internet required).
`.venv/` does not need to be copied; bring `.models/` along to avoid downloading the official models again.
Once models and environment are ready it works offline.
To open two boards at once, use different ports, e.g. `bash rendering/run.sh --port 8878`.

You can also select a PCB explicitly:

```sh
bash rendering/run.sh /path/to/board.kicad_pcb
rendering/.venv/bin/python rendering/render_svg.py /path/to/board.kicad_pcb
```

Manual environment setup is below.

First install from this folder (Python 3.10–3.13):

```sh
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements-svg.txt
.venv/bin/python svg_viewer.py --fetch-models
```

Then run `.venv/bin/python svg_viewer.py` and open the [local viewer](http://127.0.0.1:8877).
Change the port with `--port 8880`. Once the models are downloaded it works offline.
The official KiCad 10.0.0 STEP files are kept in `.models/10.0.0/`.
If they are already installed, `KICAD10_3DMODEL_DIR` can be used instead.
After editing and saving the PCB or silkscreen, restart the viewer to refresh.

- Drag / arrow keys: rotate. Wheel / +/−: zoom. Double-click: reset.
- Drawing side (`도면 면`): front component placement drawing, or back silkscreen and test-pad drawing.
- Top / front / bottom presets, or enter azimuth and elevation directly.
- Orthographic/perspective camera toggle, 18–120 mm lens (36×24 mm sensor equivalent).
  Changing the lens adjusts the camera distance to keep the board's default framing.
- Line art / studio / normal shading toggle. Shading is for preview only; the SVG is vector line art.
- Enlarge 3D (`3D 크게 보기`) enlarges the render area. PNG saves the current style and camera at 1×/2×/4×,
  keeping a transparent background, up to the GPU's maximum image size.
  Check the resolution and result with Make PNG (`PNG 만들기`), then save with Download result (`결과 다운로드`).
- Adjust line colour, weight and background, then Make precise SVG from this angle (`이 각도로 정밀 SVG 만들기`) → check the result → download.
- The SVG contains the whole board. On-screen zoom is for inspection only.
- The back side is mirrored to read as seen from outside. It uses the PCB's B.SilkS shapes and the default KiCad
  newstroke font, and text is output as SVG paths too.
  The footprint default Keep Upright rule is applied the same way as KiCad.
  Perspective SVGs are projected with the same camera centre and focal length, and the back silkscreen gets perspective too.

### Render styles

| Mode | Shows |
|---|---|
| Pure line art (`순수 선화`) | Faces written only to the depth buffer. Visible sharp edges with no colour, shading or shadow |
| Detailed line art | Hidden-line removal, including small seams and surface boundaries |
| All edges | No faces; shows back and internal STEP edges too |
| X-ray | Black background, accumulated translucent faces and all edges. Example 1 preset |
| Lit / clay | Solid material + key and fill lights + real part shadows |
| STEP original colours (`STEP 원본 색상`) | Per-face linear RGB recovered via XCAF, shown as sRGB. No lighting or tone mapping |
| Material / metal reflection | STEP colours + GGX BRDF + procedural softbox reflections + PCF shadows. Example 2 preset |
| Normal check | Shows interpolated surface normals |

Original colours follow STEP colour inheritance face → solid → root. Faces without a colour are shown neutral grey,
and the number of faces with recovered colours is shown on screen. The PCB body is not in the STEP, so it uses a separate PCB colour.
All 3,461 faces of the current 17 STEP files have their colours recovered; per-file results are in
`../renders/svg/color-sources.json`. Colour meshes are cached compressed in `.cache/` and regenerated when the board, models or generator code change.
The Example 2 preset switches to a black PCB, low viewpoint and perspective lens, keeping the parts' original colours.
To see the PCB in its original green under STEP original colours, set the PCB colour to `#145f35`.

Roughness and metalness are estimated from colour classes, since the source STEP files carry no optical properties, and adjusted with sliders.
They are not measured materials guaranteed to match a photographed finish, and this is not ray tracing.
Light direction, height and intensity, environment reflection, exposure, shadow softness, edge overdraw and more can be adjusted.
Shadows are currently a directional shadow map between parts and PCB; no ground plane or HDRI texture is used.
X-ray is a visualisation for explaining structure, not a physical glass refraction model.

SVG is for technical line art. In All edges and X-ray modes hidden STEP edges are exported too.
X-ray SVGs contain the same translucent faces as the screen, as vectors. Each screen-mesh triangle gets its opacity from the same formula as the screen (X-ray face density × (0.2 + 0.8 (1 − |n·v|)²)), quantised into 24 levels, and adjacent faces at the same level are merged into one path. A single plane becomes a single path. Edges use opacity 0.38, as on screen.
The screen uses additive blending and the SVG uses ordinary alpha, so areas with many overlapping layers are slightly darker in the SVG. At the default view (−65°, 38°) of an earlier board, face coverage matched (1,091 mm² vs 1,090 mm²) and overall brightness was about 82 % of the screen. Emulating additive blending with `mix-blend-mode: plus-lighter` made Chrome blank the whole drawing, so it is not used. As on screen, X-ray omits the back silkscreen; the file is about 4 MB.
Colour, material and lighting styles are saved as PNG; PNGs are not embedded inside SVGs.

Generate SVGs and a static preview for use without the server:

```sh
.venv/bin/python render_svg.py
.venv/bin/python render_svg.py --azimuth 60 --elevation -40 --background '#eeffb3'
open ../renders/svg/index.html
```

This updates `top.svg`, `bottom.svg`, `iso.svg` and `index.html` in `../renders/svg/`.
Change the output path with `--out DIR`.

## Files

| File | Role |
|---|---|
| `svg_viewer.py`, `.html`, `.js` | Local WebGL 3D viewer + STEP hidden-line-removal SVG API |
| `render_engine.js` | Depth-only line art, X-ray, lighting, GGX materials, shadows, PNG output |
| `step_colors.py` | STEP/XCAF colour and inheritance recovery, per-part colour meshes |
| `render_svg.py` | Model placement, STEP projection, front component drawing, SVG output |
| `silk_geometry.py` | PCB back silkscreen shapes, vector text, 3D projection |
| `newstroke_ascii.json`, `NEWSTROKE-LICENSE.txt` | KiCad 10 ASCII font data and its original licence |
| `audit_models.py` | Full STEP geometry and board intersection check, writes `../renders/svg/model-audit.json` |
| `test_render_svg.py` | Geometry, coordinate, silkscreen and API input tests |
| `render_board.py` | KiCad PNG/PDF, per-layer renders, version comparison |
| `render_extra.sh` | KiCad 3D multi-angle PNGs and per-layer SVG/PDF |
| `render_placement.py` | PNG output of the placement JSON |

`render_board.py` and `render_extra.sh` need the KiCad 10 runtime.
`../make_board.sh` calls `rendering/render_board.py`.

## 3D alignment check — 2026-10-16

The USB-C EasyEDA STEP already has its contact face at Z=0. The extra Z=-0.85 mm stored in the PCB
was pushing the terminals and shell into the board. Without modifying the source model, the J1 3D offset in
`build_pcb.py` and the PCB was changed to **(0, -1.05, 0) mm**.

| Model feature checked | Alignment evidence |
|---|---|
| J1 locating pins | Source STEP (±2.89, -3.65) mm → footprint NPTH (±2.89, -2.60) mm |
| J1 shell retention pins | STEP rear Y≈-4.175 mm → footprint slot Y=-3.13 mm (about 0.005 mm off) |
| J1 contact face | Source Z=0 → PCB top Z=1.60 mm |
| J1 opening | Source Y=2.60 mm → PCB Y=41.00 mm, matches the board edge |
| J2 locating pins | Corrected the model centre being 0.01 mm off the NPTH |
| J2 terminal face | Raised the model, which sat 0.04 mm into the board, to the PCB top |

The J2 3D offset was changed to **(-6.975, 0, 2.55) mm** in both the PCB and the source footprint.
Pad, hole and part placement and copper routing were not changed.
`../renders/svg/pcb-model-check.json` records the comparison showing the whole PCB, apart from model entries, is identical to Git HEAD,
and the existing JLC locating-pin error of 0.000 mm.

The stored 180° angle of the test-pad labels is actually drawn at 0° by KiCad's default Keep Upright
rule. The viewer was missing this rule; it was fixed, and a regression test checks that the first glyph of VBUS
matches KiCad's native SVG coordinates. The PCB silkscreen data was not changed.

These are supplier models verified for shape and mounting face, not mechanical design models guaranteed to the manufacturer's tolerances.
The J1 model shell height of about 3.25 mm differs from the 3.16 mm stated on the [manufacturer's current product page](https://en.krhro.com/Product-Details/726.html),
so enclosure interference checks should use the manufacturer's drawing and a real part.
Supplier markings such as the logo in the STEP are kept as is.

## Tests

```sh
.venv/bin/python -m unittest test_render_svg -v
.venv/bin/python audit_models.py
node --check svg_viewer.js
```

Includes a regression test against silkscreen coordinates in KiCad's native SVG, J1 retention pin / contact face / opening alignment checks,
hidden-line removal checks, API input checks and more.
The model audit also checks the intersection volume between the STEP models and the board with its real drill holes removed.
The full legacy KiCad PNG/PDF pipeline was not re-run for this change.

Current scope: rectangular boards with front-side mounting. U6 has no STEP model and is shown only in the 2D drawing.
Copper routing and front silkscreen are omitted from 3D views. The back-side font supports only the default plain ASCII font;
other fonts or characters are reported as errors. The STEP curve tolerance for SVG approximation is 0.008 mm.
