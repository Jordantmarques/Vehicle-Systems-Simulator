# ENG-001-ART2b | RB26DETT engine model: detailed (technical_artist)

- Task ENG-001-M6, technical_artist (session vss-build), 2026-12-30. Issued as **ENG-001-ART2b**, which replaces ART2 (the blocking-in, review R26 CHANGES REQUIRED). The final engine renders go to the user through the lead (gate G-ENG).
- Decisions followed (project/DECISIONS.md):
  - "RB26 engine blocking (ART2)": the direction, "as detailed as possible", coil packs under their cover plate, the charge pipe as on the real engine;
  - "Detailed RB26 (M6)": real R34 colours, and spend the detail budget;
  - "Engine bay (G-BAY, task M5)";
  - "Local user paths in the repository".
- Inputs:
  - the approved D5 concept;
  - engine visual `design/ENG-001_engine_visual.md` (D6h/D6i);
  - I2 plan rev 4 §7 and §7.1;
  - ADR rev 14 (frame and crank sign, valve axis and seat, the three static nodes);
  - review R26;
  - `data/BNR34.engine.params.json`, read only: bore 86.0 mm, stroke 73.7 mm, rod 121.5 mm, firing order 1-5-3-6-2-4, cam events and lifts, clockwise rotation viewed from the front.
- Outputs (manifest `project/changes/manifests/ENG-001-ART2b.manifest`):

  | Path | What |
  |---|---|
  | `art/scripts/rb26_02_detail.py` | Blender 5.3 script: builds, checks, exports, previews and privacy-scans the model |
  | `art/scripts/privacy_check.py` | PNG text-chunk stripper and personal-path scanner, used by the build (R26 H-1) |
  | `art/blender/rb26_engine.blend` | the built scene at rest pose θ = 0; uncompressed, no window-manager or file-browser state |
  | `art/blender/rb26_engine_build_report.json` | per-node triangles, materials, closed shells, plane check, mesh-based drive-rule check, re-import check, privacy result |
  | `art/export/rb26_engine.glb` | the export for the app (glTF 2.0 binary, Y up, metres, extras on) |
  | `art/review/ENG-001_rb26_detail_stand_700.png` | θ = 700°, exhaust and turbo side (stand camera) |
  | `art/review/ENG-001_rb26_detail_intake_700.png` | θ = 700°, intake side |
  | `art/review/ENG-001_rb26_detail_internals_700.png` | θ = 700°, static nodes hidden: crank, rods, pistons, cams, valves, turbo wheels |
  | `art/review/ENG-001_rb26_detail_lod1_700.png` | θ = 700°, the LOD1 static set |
  | this file | the model notes |

- The in-bay render is in ART3 (`art/ENG-001_engine_bay.md`).
- Everything is original work built in code, with no third-party geometry or texture, so no credit line is needed. The reference photos (§7) were looked at; nothing was copied or traced.
- ART2's `art/scripts/rb26_01_build.py` and its two `ENG-001_rb26_blocking_*` previews stay on disk only as the record of ART2. They are not part of ART2b.

## 1. Reproduce
From the repository root, in Git Bash:
```sh
"/c/Program Files/Blender Foundation/Blender 5.3/blender.exe" -b --factory-startup -P art/scripts/rb26_02_detail.py -- <out_dir> 700
```
- This writes the blend, the glb, the report and four previews (`rb26_preview_{stand,intake,internals,lod1}_700.png`) to `<out_dir>`.
- The repository files are copies of one run, with the previews renamed.
- The build ends with a privacy scan of every output. It exits non-zero if anything is found.
- The blend and glb are not byte-reproducible, because Blender writes timestamps.

## 2. Conventions
- **Frames.** The build is in Blender's frame (Z up). The export converts it to glTF / Godot (Y up): (x, y, z) → (x, z, −y). All extras give axes and points in the **glTF frame**.
  - Cylinder 1 is at the front, at the timing-belt end: Blender +Y, glTF and Godot **−Z** of `engine`.
  - The intake plenum is on +X (car right); the turbos are on −X. Visual Q4 is settled from the references (§7).
- **Root.** `engine` is an empty at the crank axis, mid block. Hook 13 counts its subtree.
- **Placement.** `engine_origin` is an empty at the crank axis and the bellhousing face: Blender y = −0.345 m, glTF z = +0.345 m.
- **Rest pose.** The rest pose is θ = 0, cylinder 1 at firing TDC.
  - Every driven node has its pivot at its joint, and its rest transform equals its pose at θ = 0. There are no animation tracks.
  - The rest rotation lives in the node transform only. The mesh is stored in its unrotated modelling pose relative to the pivot.
  - R26 C-1: ART2 also rotated the mesh by the inverse, which cancelled the rest rotation and left rods 2–5 off their pins.
- **Direction of rotation (R26 M-1; ADR rev 14).** The crank turns **clockwise seen from the front**.
  - +θ is a right-hand rotation about glTF **+Z** of `engine`: extras axis **[0, 0, 1]** for the crank, the rods and both cams.
  - The cams turn θ/2 in the same sense.
  - At θ = +17.3° the cylinder-1 crank pin, measured on the crank mesh, is at x = −10.96 mm (exhaust side).
  - The turbo wheels keep the ART2 axis [0, 0, −1]. They are illustrative.
- **Valves (R26 L-3; ADR rev 14).** Each valve is inclined so that its axis passes through its camshaft's centre.
  - Cams are at x = ±48 mm, z = deck + 95 mm. Seats are at x = ±24 mm, z = deck + 10 mm, inside the chamber recess. The inclination is **15.767°** from vertical, intake leaning to +X and exhaust to −X. This is an estimate derived from those positions. It agrees with `data/` rev .9 valve_inclination 15.8° per side (ESTIMATED, task E8d) to the precision given there.
  - Each valve's extras give its own `axis` (unit, glTF frame, from seat toward cam) and `seat`. The drive rule is origin = seat − axis · lift(φ).
  - At peak lift each lobe nose points straight down that axis: the build measures 0.0°.
  - Bucket tappets sit 0.3 mm under the lobe base circle.
- **Drive rules.** Each node's drive rule is a JSON string in its glTF extras under `vss`: class, drive kind, axis, cylinder and phase offset, and formula.
- **LOD.** Each static node `<name>` (extras `lod` 0) has a sibling `<name>_LOD1` (extras `lod` 1, `lod0` = name).
  - LOD1 uses 2/5 of the segment counts and drops the small parts (bolts, plugs, sensors, fins, thin lines).
  - Driven nodes are shared by both LODs (extras `lod` "both").
  - The app shows one static set at a time through Godot visibility ranges. Plan rev 4 overlaps the ranges slightly at the switch distance, so no hole appears.
  - There are no generated mesh LODs under `engine` (ADR rev 13).

## 3. Nodes (hook 13 (ii) names; plan rev 4 §7.1; ADR rev 14)

| Node | Pivot | Drive (glTF frame) | Triangles |
|---|---|---|---|
| `crank` (journals, six pins, webs, pulley, flywheel) | crank axis | rotate about [0, 0, 1] by θ | 1,196 |
| `piston_1` … `piston_6` | piston pin | origin = [0, pin_z(φ), −y_cyl], pin_z = r cos φ + √(l² − r² sin² φ), φ = θ − offset | 248 each |
| `rod_1` … `rod_6` | small end | origin = piston pin; rotate about [0, 0, 1] by atan2(−r sin φ, −(r cos φ − pin_z)); `rest_angle_rad` in the extras | 212 each |
| `cam_intake`, `cam_exhaust` (shaft, 24 lobes, pulley) | cam axis | rotate about [0, 0, 1] by θ/2 | 2,488 each |
| `valve_in_<cyl>_<a/b>`, `valve_ex_<cyl>_<a/b>` (24; head, stem, bucket) | valve head face | origin = seat − axis · lift(φ); `axis`, `seat`, `rest_lift_m` in the extras; **a** = the valve nearer cylinder 1 | 212 each |
| `turbo_wheel_front`, `turbo_wheel_rear` | wheel axis | rotate about [0, 0, −1] by φ_t (illustrative) | 156 each |
| `spark_<cyl>` | electrode tip | static; the app flashes it on spark events | 104 each |
| `port_in_<cyl>` / `port_ex_<cyl>` | runner / manifold end | static; port_in colour from p_manifold, mdot_air | 76 each |
| `plenum` | plenum centre | static; colour from p_manifold | 3,336 / LOD1 204 |
| `charge_pipe` | plenum inlet side | static; colour from p_boost | 7,512 / 952 |
| `block` (bores, jackets, ribs, girdle, sump, filter and cooler, starter, dipstick, mounts, bolts) | root | static | 15,136 / 2,312 |
| `head` (chambers, gasket, ribs, eyes, outlets, thermostat housing, CAS, water pump housing, alternator, PS pump, bolts) | root | static | 10,890 / 2,138 |
| `covers` (crackle-red cam covers with bolts and fins; upper timing cover with the cast "RB26") | root | static | 6,340 / 236 |
| `coil_cover` (plate, 6 coil packs, plugs, ignition harness, oil cap) | root | static | 4,540 / 244 |
| `front_drive` (lower timing cover, ribbed pulleys, two belts, tensioner idler) | root | static | 7,544 / 1,012 |
| `hoses` (breather, radiator, heater and bypass hoses, inlet elbows, couplers, clamps, looms, vacuum and fuel lines, connectors) | root | static | 12,732 / 1,048 |
| `intake_runners` (runners, six throttle bodies, injectors, fuel rail and regulator, throttle shaft, TPS, balance tube) | root | static | 12,580 / 1,412 |
| `exhaust_manifold` (two 3-into-1 manifolds, heat shields, downpipes, O2 sensors) | root | static | 13,616 / 2,236 |
| `turbo_housings` (turbines with shields, CHRAs, compressors, wastegate actuators, oil and water lines) | root | static | 17,752 / 1,624 |

- **Totals:** **LOD0 127,846** triangles (limit 150k; the lead's target ≤ 135k), **LOD1 29,286** (limit 40k).
  - A LOD0 view draws the 11 static LOD0 nodes plus the 59 driven nodes; a LOD1 view draws the LOD1 set plus the same driven nodes.
- **Draw calls.** There is one material per node, so one surface per node: 70 mesh nodes per LOD view (81 in the glb).
  - The new detail was added inside existing nodes, so the node count is unchanged from the version the lead accepted with its three new nodes.
  - The app instances the identical driven parts (visual §5).
- **Materials.** These are the real R34 colours (user decision), read from R1–R4:
  - `mat_block` dark cast iron; `mat_head` cast aluminium (also the alternator, PS pump, CAS);
  - `mat_cover` crackle red; `mat_coil_cover` satin black; `mat_drive` black; `mat_hose` black rubber;
  - `mat_intake` cast aluminium (plenum, runners, charge pipe); `mat_exhaust` aluminium heat shields; `mat_turbo` cast;
  - moving parts as in ART2: `mat_piston`, `mat_rod`, `mat_crank`, `mat_cam`, `mat_valve_in`, `mat_valve_ex`, `mat_wheel`, `mat_spark`.
  - The class tag is in each node's extras. The app supplies the schematic materials by class (visual Q2).

## 4. Checks (from the build report)
- **Names.** All required names are present: crank, 6 pistons, 6 rods, 2 cams, 24 valves, 2 turbo wheels, 6 spark, 6 port_in, plenum, charge_pipe, `engine_origin`. Every static node has its `_LOD1`.
- **Closed shells.** There are no non-manifold edges in any node.
- **Coincident opposite faces (R26 M-2).**
  - The deck stack is offset: block top at deck − 1.5 mm, gasket deck ± 2.5 mm, head bottom at deck + 1.5 mm.
  - Covers, the belt cover and the sump start inside the casting they sit on.
  - In addition, every outermost axis-aligned face of every static part is pushed 0.3 mm outward, so parts that touch overlap instead of sharing a plane.
  - The plane check looks for axis-aligned faces on one plane (10 µm), facing opposite ways, with overlapping extents, across all static nodes of one LOD. It finds **0 at LOD0 and 0 at LOD1**; there were 96 before the 0.3 mm offset.
  - Still to do: the Godot visual check at I2-5.
- **Drive rules: measured on the meshes (R26 C-1).**
  - The script poses every node by its own extras rule at θ = 0, 17.3, 90, 121, 250, 357, 433.5, 539.9, 700 and 719.99°.
  - It finds the big-end ring on each rod mesh and the pin ring on the crank mesh, and compares them. Maximum errors:
    - rod big end vs crank pin: 6.8e-8 m; crank pin mesh vs formula: 6.2e-8 m; small end vs gudgeon pin: 1.2e-10 m;
    - piston: 6.8e-9 m; valves: 0; cam nose: 1.4e-5°.
  - V-17 tolerances are 1e-5 m and 1e-4°.
- **Rotation sense:** clockwise seen from the front (above).
- **Lobe over valve:** 0.0° at peak lift.
- **Piston-to-valve clearance** over 720° in 0.5° steps: minimum 5.5 mm.
- **Export.** The glb (4,412,304 B) re-imports with the same node names under `engine`, and the extras survive.
- **Privacy (R26 H-1; DECISIONS "Local user paths").**
  - The blend is written with `bpy.data.libraries.write`: uncompressed, with no window-manager or file-browser data, so it can be scanned.
  - Render metadata stamps are off, and the build strips every PNG's text chunks.
  - `privacy_check.py` scans every output, as UTF-8 and UTF-16LE, for the profile path, the account name and the usual profile-folder fragments. All are read from the environment at run time and never written in the script. Result: 0 findings.
  - The repo-wide pre-commit check is `tools/check_no_local_paths.ps1` (implementation_engineer).
  - Correction to ART2 §4: ART2's blend was compressed. It was never scanned and it contained window-manager paths, so the ART2 privacy claim was wrong. The ART2 PNGs carried Blender's file-path stamp.

## 5. Section capping (plan §7; visual §5)
- **Method:** capping by closed shells.
  - The engine materials discard fragments on the removed side of the section plane.
  - One Godot 4.8 spatial shader with `cull_disabled` shades front faces normally. It shades back faces (`FRONT_FACING` false) flat in the cap colour `#D9D4C7`.
  - This needs one surface per node and no section meshes.
- **Conditions the art meets, and how they are checked:**
  1. every node is a closed shell (no non-manifold edges);
  2. normals face outward (recalculated in every builder);
  3. no coincident opposite faces between parts or nodes (the plane check above, 0).
  - Parts that overlap inside one node do not break the cap. Inside the overlap a ray meets back faces of both shells, so the cap stays solid; the cap colour is flat, so no seam shows.
  - Coincident opposite faces would flicker between surface and cap. That is why condition 3 is checked.
- To be confirmed in Godot 4.8 within the budget at I2-5 (plan §7).
- ART2's claim that "a change of intake side mirrors the model in X and the extras stay valid" is withdrawn (R26 L-1). A mirror also flips the sense of every rotation axis. It is moot now that Q4 is settled.

## 6. Estimates and open items
- **Estimates.** Every dimension not taken from `data/` is an estimate, proportioned from R1–R4 and fitted to the concept's crank, deck and cam frame. This covers:
  - casting shapes;
  - accessory positions (alternator, PS pump, starter, dipstick, thermostat housing, sensors);
  - hose and line routing;
  - the turbo position and size;
  - the valve inclination (15.767°, from the seat and cam positions).
- **Charge pipe.** One pipe from each compressor runs along the exhaust side and forward to the front-mounted intercooler (stubs at car front). The return pipe runs up the front right into the plenum inlet, as on the real engine (R1) (R26 L-2 closed).
- **Spark plugs** end 12 mm below the head top, under the coil packs.
- **Rod pivot:** the small end, as plan §7.1 proposed. The mesh check confirms it.
- **Bay fit:** see ART3. Hood gap 79.4 mm; no overlaps.

## 7. References (visual only; nothing copied or traced)
- Wikimedia Commons:
  - R1 "RB26DETT R34.jpg" (public domain): BNR34 bay, hood open;
  - R2 "Nissan RB26DETT Engine - Front.jpg", R3 "… - Front Side.jpg", R4 "… - Rear Side.jpg" (CC BY-SA 4.0, RocketJohn): engine at the Nissan Engine Museum, Yokohama.
- **Q4 (intake side), from R1 and R2:** the plenum and throttle bodies are on the car's right (+X), and the twin turbos and exhaust are on the left (−X).
- **Colours, from R1–R4:** red crackle cam covers and upper timing cover with the cast "RB26", black coil-pack plate, aluminium plenum and heat shields, dark block.
- The photos are not in the repository and are not redistributed.
