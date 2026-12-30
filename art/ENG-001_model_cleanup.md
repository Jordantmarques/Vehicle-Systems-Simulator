# ENG-001-M3 | Model cleanup: BlendSwap R34 GT-R to app-ready body

Owner: technical_artist. Date: 2026-12-29. Status: **done, waiting for user approval of the result renders** (DECISIONS.md "Car body look and cleanup": result renders go to the user before the app uses the model). The NISMO S-tune bodywork was kept as approved; nothing was restyled.

## Deliverables

| File | What it is |
|---|---|
| `art/export/bnr34_body.glb` | glTF 2.0 binary, +Y up, 8.3 MB. Three LOD trees in one file (roots `bnr34`, `bnr34_LOD1`, `bnr34_LOD2`); the app shows one root at a time. No images or textures. Uses `KHR_materials_clearcoat` on the paint only (Godot imports it). |
| `art/blender/bnr34_body.blend` | Blender 5.3 file, metric, the same three LOD trees. No images or packed files. |
| `art/blender/bnr34_body_build_report.json` | Build log: scale factors, wheel fit, pivots, triangles per object per LOD, removed objects. |
| `art/export/bnr34_body_verify.json` | Parse of the exported glb: node tree, materials, triangles per LOD, Godot-frame check. |
| `art/blender/bnr34_body_hinge_check.json` | Hinge sweep 0–70° (moving part against the fixed body). |
| `art/review/ENG-001_r34_clean_{threequarter_front,side,threequarter_rear,top,open}.png` | Review renders of the result (for the user). The `top` view shows the front on the right. |
| `art/review/ENG-001_r34_clean_check_{xray,wheel,lods}.png` | Check renders: see-through body (interior stand-in), wheel close-up (plain centre cap), LOD0/LOD1/LOD2 side by side (nearest car is LOD0). |
| `art/scripts/r34_0*.py` | All the scripts (below). |

## Frame (Godot convention)

- Units: metres. glTF: **+Y up, car front toward −Z, right side toward +X** (Godot's forward is −Z). glTF's own spec puts a model's front at +Z; we deliberately use the Godot convention instead.
- Origin: on the ground plane (tyre contact patches at Y = 0), **midway between the axles** along the length, centred laterally (body centre X = 0.0000).
- Inside the .blend the same car is Z-up with the front toward **+Y** and right side toward +X; the glTF exporter's +Y-up conversion `(x, y, z)_blender → (x, z, −y)_gltf` gives the frame above. Converting a Blender coordinate to Godot: `X = x, Y = z, Z = −y`.
- Wheel spin axis: X. Steering axis (front wheels): Y through the wheel origin.

## Steps (what `r34_01_build.py` does)

1. Opens a **copy** of the source (the source in `art/source/` was never opened for writing; SHA-256 checked before and after).
2. Caps every Subdivision Surface at level 2, then applies all modifiers (Mirror, Subdivision, Solidify, Shrinkwrap, Array + Curve) into plain meshes: 1,281,352 triangles.
3. Deletes everything that is not the car: tunnel/backdrop (`Plane`, `Plane.001–.003`, `Plane.012`, `TunnelV2_4`), light rigs (`Plane.013`, `Plane.014`, `Lamp`, `Empty.Lights`), helpers (`Cube`, `Cube.001`, `Sphere`, `Plane.002`, `Plane.007`, shrinkwrap targets, seam/guide curves, `Empty`), the camera, and the badges (below).
4. Wiper blades (Array copies of hundreds of tiny loose pieces that no decimator can reduce) are fused with a voxel remesh (3 mm voxels + smoothing).
5. Measures the source (tyre bottoms = ground, wheel origins = axles) and transforms the body: translate (mid-axle, ground) to the origin, scale **X 0.46850, Y 0.48447, Z 0.50584** (Z about the ground plane), rotate 180° about Z. Relative to a uniform length match this is **−3.30 % width, +4.41 % height**.
6. Wheels (rim, tyre, disc, caliper per corner) keep their round shape: uniform scale 0.48447 in the wheel plane, **lateral (axle-direction) scale 0.770 front / 0.810 rear** so the wheels sit at the reference tracks and still stay 4 mm inside the narrowed fender lip (top view). Placed at wheelbase 2.665 m and tracks 1.480 / 1.490 m, symmetric (this removes the 9 mm lateral offset of the source).
7. Joins parts into the final objects (table below), splits the mirrored doors and door glass into _L / _R at X = 0, sets pivots.
8. Adds the interior stand-in (12 dark boxes).
9. Replaces all 36 source materials with 17 Principled-BSDF-only materials.
10. Decimates (Collapse, X-symmetric for symmetric parts) from the full-detail meshes to three budgets with a visual weighting (paint panels get more, brake discs hidden behind the spokes get less); smooth shading with sharp edges above 40° (35° for LOD1/2). For LOD1/LOD2 the honeycomb grilles are fused into a solid dark sheet first (solidify + voxel remesh).
11. Purges images, worlds, cameras, lights, curves, node groups and orphan data; saves the .blend.

`r34_02_export.py` asserts Principled-only materials and zero images, exports the glb (modifiers applied, no cameras/lights/animation), then parses the glb and checks the frame. `r34_03_render.py` renders the review images. `r34_04_hinge_check.py` sweeps the opening parts.

## Final dimensions (hero LOD, measured on the meshes)

| Quantity | Result | Reference (data/BNR34.reference.json) | Difference |
|---|---|---|---|
| Length (front bumper to diffuser) | 4.600 m | 4.600 | 0.0 mm |
| Width, body without mirrors | 1.780 m | 1.780 | 0.0 mm |
| Width including mirrors | 1.919 m | — | — |
| Height (ground to roof) | 1.360 m | 1.360 | +0.1 mm |
| Wheelbase | 2.665 m | 2.665 | 0.0 mm |
| Track front (tyre centre planes) | 1.480 m | 1.480 | 0.0 mm |
| Track rear | 1.490 m | 1.490 | 0.0 mm |
| Lateral wheel offset (left/right asymmetry) | 0.000 m | 0 | fixed (was 9 mm) |
| Front / rear overhang | 0.940 / 0.995 m | not in reference | — |
| Tyre outer diameter | 0.686 m | 0.653 (245/40ZR18, derived) | +5.0 % (visual NISMO wheel, approved look; physics uses 245/40ZR18) |
| Tyre width (front / rear) | 0.253 / 0.266 m | 0.245 | +3 % / +9 % |
| Wheel centre height | 0.343 m | — | — |

## Triangle counts per LOD

| Object | Source (after modifiers, subdiv ≤ 2) | LOD0 (hero) | LOD1 | LOD2 |
|---|---:|---:|---:|---:|
| body | 344,644 | 108,495 | 27,762 | 6,947 |
| grille | 36,368 | 11,603 | 1,828 | 456 |
| glass | 19,136 | 19,136 | 962 | 240 |
| lights_front | 61,408 | 12,082 | 3,089 | 772 |
| lights_rear | 5,760 | 1,132 | 286 | 72 |
| hood | 29,056 | 9,144 | 2,338 | 582 |
| trunk | 17,968 | 5,656 | 1,444 | 360 |
| wing | 24,896 | 6,854 | 1,752 | 436 |
| door_L / door_R | 20,332 / 20,216 | 6,399 / 6,364 | 1,636 / 1,627 | 409 / 407 |
| door_glass_L / _R | 896 each | 600 each | 120 each | 24 each |
| wheel_XX (rim + cap), each | 85,536 | 10,096 | 2,582 | 645 |
| tyre_XX, each | 10,800 | 2,124 | 543 | 136 |
| disc_XX, each | 75,792 | 3,728 | 953 | 238 |
| caliper_XX, each | 2,816 | 600 | 140 | 34 |
| interior | 168 | 168 | 120 | 28 |
| **Total** | 1,281,352 | **254,425** | **59,956** | **14,970** |

In the exported glb: 254,425 / 59,943 / 14,932 (the exporter drops a few degenerate triangles).

## Objects, hierarchy and pivots

Coordinates in the Godot frame (metres). LOD1/LOD2 copies have identical names with `_LOD1` / `_LOD2` and identical pivots, under `bnr34_LOD1` / `bnr34_LOD2`.

| Object | Parent | Origin / pivot (X, Y, Z) | Opens (Godot) | Contents |
|---|---|---|---|---|
| `bnr34` | — | 0, 0, 0 | — | root (hero) |
| `body` | bnr34 | 0, 0, 0 | — | shell, bumpers, quarters, front wings, skirts, diffuser, exhaust, fuel flap, rubber seals, wipers |
| `grille` | bnr34 | 0, 0, 0 | — | upper, lower and side grilles, intercooler face |
| `glass` | bnr34 | 0, 0, 0 | — | windscreen, rear window, rear quarter windows |
| `lights_front` / `lights_rear` | bnr34 | 0, 0, 0 | — | headlights, indicators / tail lights |
| `door_L` / `door_R` | bnr34 | ∓0.853, 0.595, −0.747 | rotation about +Y: **L negative, R positive** | door skin, handle, belt trim, B-pillar trim, mirror (door-mounted) |
| `door_glass_L` / `_R` | door_L / door_R | same as its door | with the door | door window |
| `hood` | bnr34 | 0, 0.941, −0.759 (rear edge, at the windscreen) | rotation about +X **positive** | bonnet, washer jets |
| `trunk` | bnr34 | 0, 1.056, 1.527 (front edge, at the rear window) | rotation about +X **negative** | boot lid, high-mount light |
| `wing` | trunk | 0, 1.032, 2.022 | with the trunk | rear wing (lid-mounted) |
| `interior` | bnr34 | 0, 0, 0 | — | stand-in boxes |
| `wheel_FL/FR/RL/RR` | bnr34 | ∓0.734 (F) / ∓0.738 (R), 0.343, ∓1.3325 | spin about X | rim + plain centre cap |
| `tyre_*`, `disc_*`, `caliper_*` | bnr34 | same origin as the wheel of that corner | tyre/disc spin; caliper steers only | |

Wheel origins lie on the axle axis, 6–7 mm inboard of the tyre centre plane (the source rim's own offset); the tyre centre planes are exactly at ±track/2. Door hinge axes are vertical at the door's front edge, on the outer skin; hood and trunk hinge axes run across the car at the shut line. Real hinge geometry (goose-necks, inclined door axis) is not modelled.

Hinge sweep (`r34_04_hinge_check.py`, hero meshes, 5° steps to 70°): doors and hood clear the fixed body from 10° on (contact at 0–5° is the shut line). The trunk keeps about 40 overlapping triangle pairs through the whole sweep, all at the hinge line itself (Y 1.527–1.543, within 16 mm of the axis): the lid's front lip dips into the body edge because the axis sits on the outer surface. Not visible in the renders; a slightly lower/forward axis would remove it.

## Materials (Principled BSDF only; glb material names)

`paint_blue_metallic` (metallic 0.65, roughness 0.28, clear coat 1.0), `glass` (dark tint, alpha 0.45, BLEND), `trim_black`, `rubber_trim`, `rubber_tyre`, `rim` (bronze metal, close to the source's champagne wheels), `rim_cap`, `brake_disc`, `caliper_red`, `chrome`, `headlight_inner`, `lens_clear` (alpha 0.25, BLEND), `taillight_red`, `indicator_amber`, `mirror_glass`, `exhaust_metal`, `interior_standin`. All are double-sided in the glb (Blender back-face culling off); the implementation may enable culling on opaque materials if needed.

## What was removed

- Badges: `NissanBadge` (boot), `GTR_Logo` (grille), `GTR_Logo.001` (boot), `SKYLINE` lettering (rear panel). Wheel centre caps: the `GTR.AlloyLogo` decal material is replaced by the plain `rim_cap` material; the cap is a plain dome (checked in `ENG-001_r34_clean_check_wheel.png`). Door handles carried a material named `GTR_Logo_metallic` but no logo; now `chrome`.
- Packed third-party images, all deleted, none left in the .blend or the glb: `SkylineR34.png` (blueprint), `gtr-front-s2.jpg` (photo), `GT-R-logo-…-seeklogo.com.png`, `Nissan-logo-2013-1440x900.png`, `TunnelV2_4.png` (environment).
- Scene objects: tunnel/backdrop, light arrays and lamp, camera, hidden helpers, shrinkwrap targets, seam and guide curves (30 objects, list in the build report).

## Interior stand-in

Dark matte boxes, plainly a stand-in: floor pan, dashboard block, footwell bulkhead (doubles as a firewall seen from the empty engine bay), two front seats (cushion, back, head rest), centre console, rear bench (cushion and back), parcel shelf, bulkhead to the trunk. With the tinted glass it stops the see-through (compare `ENG-001_r34_blendswap_*` with `ENG-001_r34_clean_*`).

## Provenance

- Source: `art/source/Nissan Skyline R34 GT-R/newSKYLINE.blend`, SHA-256 `742bf077fc0df42b43852d31cc480433d8d28de2263ac7b49e54f32f08782aee` (unchanged at the end of this task, checked).
- "Nissan Skyline R34 GT-R" by **tikiteyboo** (author confirmed by the user), Blend Swap #92438 (license file; the web page is blend 21982), **CC BY 3.0** (https://creativecommons.org/licenses/by/3.0/).
- Modifications (CC BY 3.0 requires adaptations to be marked): re-scaled to the real car (non-uniform body scale), wheels narrowed and re-placed, de-badged, split into openable parts with hinge pivots, decimated with two extra LODs, interior stand-in added, materials replaced, third-party images removed.

## What I inspected and what I did not

- Inspected: the build/export/verify JSON numbers; a round-trip re-import of the glb into an empty Blender scene (90 objects, 0 images, 254,425 / 59,943 / 14,932 triangles, hierarchy door_glass under door and wing under trunk intact, wheel_FL back at its place); headless EEVEE renders in a neutral studio (full car from five views, open parts, see-through body, wheel close-up, windscreen close-up, LOD side by side, a no-interior render to confirm the blocker works); a BVH hinge sweep.
- The studio is a re-creation of the previous inspection rig (that script was in a scratchpad and is gone): same 1600×900 EEVEE and view angles, similar grey cyclorama and area lights, not pixel-identical.
- Not done: interactive viewport inspection, import into Godot, a frame-time test, a UV check (no textures are used), a normals check other than visual inspection of the renders.
- Working copy: the source copy was kept in my session scratchpad, not in `art/blender/`, so that the packed third-party images never sit in a committable folder. `art/blender/` holds only the cleaned file.

## Known issues

1. Wheels and tyres are the source's oversized NISMO-style wheels (approved look): 0.686 m tyres vs 0.653 m for 245/40ZR18. Physics must use the reference tyre, not the mesh.
2. Raising the body to 1.360 m (+4.4 % Z about the ground) also raises the wheel arches about 25 mm; the stance is less low than the source.
3. Wiper blades are voxel-remeshed and look slightly serrated close up.
4. Honeycomb grilles and side intakes have no backing: the empty bay and the floor show through the cells. The engine bay is empty (the team builds it).
5. LOD1 shows mild reflection wobble on the paint; LOD2 is coarse (grille is a flat sheet) and meant for distance only.
6. Trunk lid lip dips into the body edge at the hinge line while opening (see hinge sweep); door axis is vertical, real R34 axis is slightly inclined.
7. No wheel-well liners and no underbody: you can see into the arches and under the car from low angles.
8. Interior is boxes only (no steering wheel, no door cards).
