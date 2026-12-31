# ENG-001-ART3 | BNR34 engine bay: liner, hood hinge, pick proxies, engine mount (technical_artist)

- Task ENG-001-M5 (gate G-BAY), technical_artist (session vss-build), 2026-12-30. Issued as **ENG-001-ART3**, alongside ART2b.
- The user approved the bay look (project/DECISIONS.md "Engine bay (G-BAY, task M5)").
- **Revised in ENG-001-ART4** (2026-12-31; review R32 L-B1, L-B2, L-B3; no look change): the bay pick volume follows the hood and body skin, these notes describe the hinge parts correctly, and `art/CREDITS.md` lists the bay additions. The ART4 files are in `project/changes/manifests/ENG-001-ART4.manifest`; ART3's manifest stays as issued.
- ART3 replaces ART1's `art/export/bnr34_body.glb`. The ART1 cleaned body `art/blender/bnr34_body.blend` stays unchanged, as the input of this step.
- Outputs (manifest `project/changes/manifests/ENG-001-ART3.manifest`):

  | Path | What |
  |---|---|
  | `art/scripts/r34_05_bay.py` | adds the bay parts, pick proxies and `engine_mount` to the cleaned body |
  | `art/scripts/r34_06_bay_clearance.py` | engine-in-bay clearance check and hood-open render; rerun for every engine model |
  | `art/blender/bnr34_body_bay.blend` | the body with the bay (uncompressed, no window-manager or file-browser state) |
  | `art/export/bnr34_body.glb` | the body export for the app (replaces ART1's) |
  | `art/export/bnr34_body_verify.json` | the export check (`art/scripts/r34_02_export.py`, unchanged from ART1) |
  | `art/blender/bnr34_bay_clearance_report.json` | the clearance report with the ART2b engine |
  | `art/review/ENG-001_rb26_in_bay_hood_open.png` | the ART2b engine in the car, hood at 58° |
  | this file | the notes |

## 1. Reproduce
From the repository root, in Git Bash, with `B="/c/Program Files/Blender Foundation/Blender 5.3/blender.exe"`:
```sh
"$B" -b art/blender/bnr34_body.blend --python art/scripts/r34_05_bay.py -- <out>/bnr34_body_bay.blend
"$B" -b <out>/bnr34_body_bay.blend --python art/scripts/r34_02_export.py -- <out>/bnr34_body.glb <out>/bnr34_body_verify.json
"$B" -b <out>/bnr34_body_bay.blend --python art/scripts/r34_06_bay_clearance.py -- art/export/rb26_engine.glb <out>/bnr34_bay_clearance_report.json <out>/in_bay.png
```
- The first step only reads the ART1 blend.
- The render has metadata stamps off, and its PNG text chunks are stripped (R26 H-1).

## 2. What is added (car frame: Blender Z up, front +Y, right +X; Godot X = x, Y = z, Z = −y)
- **`bay_liner`, `bay_liner_LOD1`, `bay_liner_LOD2`** (one per body LOD tree): 524 / 396 / 268 triangles, in two materials, `paint_blue_metallic` (body colour) and `trim_black`. The liner is made of:
  - inner fender aprons at |x| 0.585–0.600, y 0.97–1.95, z 0.15–0.74, with top flanges out to the body side;
  - suspension towers;
  - wheel tubs, 30 mm over the tyre about the front axle (y 1.3325, z 0.343);
  - the undertray at z 0.14–0.15;
  - the lower firewall;
  - the radiator support at y 1.95–1.97.
- **Hood hinge (display only, not a linkage).** The hood turns about its own origin, the hinge axis; nothing in the hinge drives it. The parts live in two places:
  - **`hood_hinge_arm`** (each LOD; 24 triangles: two boxes, one per side) is a child of `hood` with an identity basis at the hood origin, so it moves with the hood. The arms are in hood-local x ±0.59–0.61, y 0.225–0.370, z −0.034 to −0.024.
  - The **fixed bracket** is part of **`bay_liner`**: one box per side at |x| 0.585–0.615, y = hood pivot + 0.200 … + 0.225, under the cowl.
  - With the hood open, the arm's rear end lifts about 0.2 m clear of the bracket. They are shown together only with the hood shut (R32 L-B2).
- **Pick root `bnr34_pick`:**
  - `pick_engine_bay` (ART4, R32 L-B1): a closed grid volume over x ±0.585, y 0.97–1.95, from z 0.15 up to the first skin above (shut hood underside, body, grille, front lights, glass; upward rays at 13 × 21 grid points) minus 15 mm, capped at z 0.93; 1,088 triangles. It never stands above the outer skin, so a ray over the hood does not hit the bay in mid air. (ART3's flat box, top z 0.93, stood up to 164 mm above the skin at the front corners.)
  - `pick_body`: the convex hull of the LOD2 body; 778 triangles.
- **`engine_mount`**: a top-level empty at Blender **(0, 1.005, 0.400)**, which is Godot (0, 0.40, −1.005), with identity rotation. The app puts the engine's `engine_origin` here.
  - The height is the D5 concept's crank height.
  - The bellhousing face sits 5 mm ahead of the interior stand-in's floor lip, which reaches y 1.000 at z 0.32–0.40 (measured).
- Every dimension is an **estimate** fitted inside the measured body envelope. The measured values are listed at the top of `r34_05_bay.py`.

## 3. Checks
- **Export** (`bnr34_body_verify.json`):
  - triangles: LOD0 254,973, LOD1 60,363, LOD2 15,224, pick 1,866 (ART4; 790 in ART3);
  - no images, textures or cameras; Principled-only materials;
  - frame check passes: front −Z, up +Y, wheel FL on −X;
  - `engine_mount` in the glb at (0, 0.40, −1.005).
- **Clearance with the ART5b engine** (`bnr34_bay_clearance_report.json`, rerun in ENG-001-ART5 and ART5b for the wider upper timing cover; hero LOD; the same values as with ART2b and ART4):

  | Check | Result |
  |---|---|
  | engine bounds, car frame | x −0.345 … 0.334, y 1.002 … 1.912, z 0.175 … 0.819 |
  | hood gap, minimum (rays up to the shut hood's underside) | **79.4 mm**, at car (0.238, 1.687, 0.804) |
  | nearest: bay liner / interior / grille / glass / body | 24.7 / 16.7 / 150.6 / 170.7 / 178.9 mm |
  | triangle overlaps: engine vs liner, interior, body, grille, glass, shut hood | 0 each |
  | hood sweep 0–58° in 2° steps (hood and hinge arm vs body, glass, liner, grille, engine) | no contact from 8° to 58°; hood vs body and glass touch only at 0–6°, the shut line, as in ART1 (M3); never vs the engine |
| pick volume vs outer skin (59 × 50 vertical rays over the bay, the sampling of R32's pick_check.py, against the actual pick top) | **0 of 2,950** samples above the skin (ART4) |

- **Privacy:** `art/scripts/privacy_check.py` finds nothing in the blend, the glb, the reports or the PNG.

## 4. Open items
- The liner is plain (no seams or fasteners). The engine is the subject, and the bay only frames it.
- The radiator, intercooler and battery are not modelled. The charge-pipe stubs end at y ≈ 0.53 in engine-local coordinates (car y ≈ 1.88), toward where the intercooler would be.
