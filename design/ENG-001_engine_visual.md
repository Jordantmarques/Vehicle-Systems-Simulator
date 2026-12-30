# ENG-001 — RB26DETT engine visual concept (I2)

- Task: ENG-001-D6b (product_designer with vehicle_engineer). Rev 2026-12-30.3, supersedes rev .2 (D6, review R4d: CHANGES REQUIRED) and rev .1 (D5).
- Status: **User approved 2026-12-30** (project/DECISIONS.md, "RB26DETT engine visual concept (D5)"): Q1, Q2, Q3, Q5 and Q6 as recommended. Q4 (intake side) stays open until a citable source is found (§4). Rev .2 folds the answers in (§6). Rev .3 adds the user's decisions of 2026-12-30, "Engine visual details" (from review R4d): Section is context-aware (§1.3, §6), and reduced motion stops the turbo wheels with no readout. It also changes how Section behaves, which ui.md rev 2026-12-30.7 §3.1 now records; the D2 layout and camera are otherwise unchanged.
- Binds to: architecture/ADR-001_core_architecture.md rev 7 (signal names, §4 table), engineering/ENG-001_engine_spec.md rev 7 (E7b), data/BNR34.engine.params.json rev 2026-12-30.7. Rev 7 renames no signal used here; it adds only the idle-bypass floor, which nothing in this design draws.
- Concept images (1600 × 900, Blender 5.3 EEVEE, blocking geometry, labels added afterwards as an SVG overlay):
  1. `design/concept/D5_01_in_car.png`: engine in the car, hood open.
  2. `design/concept/D5_02_engine_stand.png`: engine on a stand, exhaust side, realistic-neutral materials.
  3. `design/concept/D5_03_cutaway.png`: section through the six bore axes at θ = 700° (cylinder 1 at spark).
  4. `design/concept/D5_04_schematic.png`: the same cut with schematic, data-coded materials.
- The renders are blocking only: boxes, cylinders and spheres. They show layout, what moves and how it is read, not final art. The final engine model is original work by the technical artist (§5). No CAD, scan or game asset was used or consulted.

## 1. Views

### 1.1 Engine in the car (image 1)
- The engine sits longitudinally in the bay with cylinder 1 at the front (timing-belt end). The BNR34 body is the approved model (art/export/bnr34_body.glb, LOD0) with its hood swung 58° about its rear edge.
- It fits the approved flow in ui.md §3.1. Clicking the bay selects the engine, the camera flies there in 600 ms, and the body goes translucent at 16 %. **Decided (Q1)**: translucent body is the default when the engine is selected. "Hood open" is an extra view option, a toggle in the view options next to "Schematic" and "Section" (§6). The hood swings open over 400 ms, or snaps open under reduced motion (user decided 2026-12-30). It is a display pose only and is not in the simulation.
- Bay fit of the blocking, in Blender car coordinates (Z up, front +Y):
  - x −0.29…+0.33 m against a bay of about ±0.6 m;
  - y 0.96…1.70 m (plenum inlet and bellhousing face to crank pulley);
  - z 0.20…0.76 m (sump to cam covers).
- **Not checked**: clearance under the closed hood. The hood's underside reaches z ≈ 0.70 m at its front edge and the blocking top is at about 0.76 m, so the plenum may clash. The technical artist checks this in I2 before the model is final.
- **Art issue found**: the body model has no inner wheel arches or bay floor, so the right front tyre shows inside the bay in image 1. This needs a simple bay liner (art/, technical_artist) before any hood-open or see-through view ships.

### 1.2 Engine on a stand (image 2)
- The engine stands alone on a generic stand bolted to the bellhousing face, seen from the exhaust side: two turbos, two three-into-one manifolds, and the belt end on the left.
- The stand is decoration. It does not exist in the simulation.
- This view suits close inspection without the body in the way (Q1 option b). **Not chosen (Q1)**: the stand is not an app view. Image 2 stays as the reference for the realistic-neutral materials (Q2).

### 1.3 Cutaway (images 3 and 4)
- The section plane runs through the six bore axes. The near half of block, head, sump and covers is removed, and the intake plenum and throttle bodies are not drawn (they sit on the near side), so every piston, rod, crank throw, valve and both camshafts are visible at once. The section shows the intake ports instead.
- In the app the cut is a clip plane with capped, hatched section faces, as ui.md §3.2 already specifies for the single-cylinder inspector. No geometry is cut at run time.
- Relation to the approved inspector: ui.md §3.2 shows **one** cylinder in detail, with its cycle dial and phase strip. **Decided (Q3; Section made context-aware by the user, 2026-12-30)**: with the **engine** selected, Section shows the six-bore cut, and the body is drawn see-through at the Translucent level (16 %), not hidden. With the **car** (or Body) selected, Section keeps its approved D2 meaning and cuts the body at the centreline (ui.md §3.1). The six-bore cut leads into the inspector. Clicking a bore, or a row of the phase strip, selects that cylinder and opens the existing inspector. Esc returns to the six-bore cut.
- Camera: the same orbit rules as ui.md §5 (unlimited azimuth, elevation 1–85°, zoom to the pointer), with the target at the engine centre. The section plane stays fixed to the engine, not to the camera, so orbiting shows the cut from any side.

## 2. What moves and what drives it

Every moving part is driven by a named signal from ADR-001 rev 7 §4. Anything that is not driven by a signal is labelled decoration.

| Visual | Driven by (ADR rev 7 name) | Rule | Status |
|---|---|---|---|
| Crank, webs, crank pulley, flywheel | `engine.theta` (writer core.crank) | rotation = θ (unwrapped, mod 360° for display) | exact |
| Pistons, piston pins | `engine.theta` | exact slider-crank: pin height x(φ) = r cos φ + √(l² − r² sin² φ), r = 36.85 mm, l = 121.5 mm, φ_c = θ − offset_c with offsets 1:0°, 5:120°, 3:240°, 6:360°, 2:480°, 4:600° | exact |
| Rods | `engine.theta` | from the crank-pin centre (r sin φ, r cos φ) to the pin; the rod angle follows | exact |
| Camshafts, cam pulleys | `engine.theta` | cam angle = θ / 2 | exact |
| Valves (24) | `engine.theta` | lift = L_max · sin²(π (φ − open) / dur) inside the event, else 0. Intake IVO 357°, dur 240°, 8.58 mm; exhaust EVO 121°, dur 236°, 8.28 mm. Both valves of a pair move together. | exact to the provisional sin² profile (ui.md §3.2) |
| Spark flash at the plug | `events.*` with kind spark | flash at the cylinder named by the event, at φ_c = 700° (§3) | exact timing; the flash look is decoration |
| Event rings (IVO, IVC, EVO, EVC) and TDC/BDC ticks | `events.*` | ring pulse on the valve rim, tick on the phase strip (§3) | exact timing |
| Turbo compressor wheel spin (front, rear) | `engine.turbo_speed[front, rear]` | display angle φ_t advances by 2π·(turbo_speed / 60 s)·Δ`sim.time` between consecutive displayed states. Δsim.time is the change in displayed sim time (interpolated, ADR §5.4); it is not wall time × `sim.rate`. So pause gives Δ = 0 and freezes the wheels. A step or advance while paused moves φ_t once, by the integral over the ticks it ran, and then holds. Full scale 180,000 rpm (`turbo_speed_illustrative_max`). | **ILLUSTRATIVE**, labelled so on screen (Q6, decided). Under reduced motion the wheels stand still, with no readout in their place (user decided 2026-12-30). |
| Intake port and plenum colour | `engine.p_manifold` | viridis from 20 to 220 kPa abs | modelled (plenum ODE) |
| Charge pipe colour (compressor to plenum) | `engine.p_boost` | same scale as p_manifold, so the two compare by eye | modelled (first-order lag, engineering §4.2, labelled "modelled") |
| Flow particles in the ports | `engine.mdot_air` (signed) | rate ∝ \|mdot_air\|. Particles reverse direction when mdot_air < 0. They are shown only in a port whose intake valve is open. | rate is modelled. The per-port gating is a display rule from θ, **not** a simulated per-cylinder flow: the model is mean-value. The tooltip says so. |
| Belt, cam covers, castings, stand, bolts | none | static | decoration |

- With reduced motion, flow particles stop and are replaced by the static colour only, as ui.md §5 already says for flow arrows. Mechanical parts still move, because they are the simulation.
- When paused, everything freezes at kinematics(`sim.theta_star`) (ui.md §3.3). Colours and particles freeze at the last tick's values. The camera still moves.

Pose check at θ = 700° (images 3 and 4), computed by the render script from the same formulas:

| Cyl | φ_c | Piston from TDC | Intake lift | Exhaust lift |
|---|---|---|---|---|
| 1 | 700° | −2.88 mm | 0 | 0 (spark) |
| 5 | 580° | −67.41 mm | 0.42 mm (closing) | 0 |
| 3 | 460° | −48.80 mm | 8.16 mm | 0 |
| 6 | 340° | −2.88 mm | 0 | 0.42 mm (closing; IVO at 357°) |
| 2 | 220° | −67.41 mm | 0 | 7.76 mm |
| 4 | 100° | −48.80 mm | 0 | 0 |

Throws are paired 1&6, 2&5 and 3&4 (360° apart in the cycle), which the images show: those pistons stand at the same height.

## 3. Slow motion, stepping and event highlights

How far the crank moves per displayed frame at 60 fps:

| Rate | 950 rpm (idle) | 4,400 rpm | 8,000 rpm |
|---|---|---|---|
| 1× | 95° | 440° | 800° |
| ¼ | 24° | 110° | 200° |
| 1/10 | 9.5° | 44° | 80° |
| 1/100 | 0.95° | 4.4° | 8° |
| 1/1000 | 0.095° | 0.44° | 0.8° |

- **Above 45° per frame**, the motion aliases (wagon-wheel effect), so the eye cannot follow it. **Decided (Q5)**: rotating and reciprocating parts still render at the true θ. A short motion smear (decoration) is added to the crank, rods and cams, and a `text-muted` hint "Too fast to follow — try ¼ or 1/10" appears in the viewport. It does not use amber, because this is not a warning. Under reduced motion the smear is off and the hint stays, since the hint is text and does not move.
- **Event highlights at their exact angle.** Each `events.*` record {tick, frac, cyl, kind} is placed at its exact crossing angle.
  - Spark: an off-white flash at that cylinder's plug.
  - IVO/IVC/EVO/EVC: a thin ring pulse on that valve's rim, in the port colour (teal for intake, copper for exhaust).
  - TDC/BDC: a tick on the phase strip.
  - Highlight colours never use accent (selection and focus only), amber or red.
- **Highlight duration.** At 1/10 and slower, a highlight starts on the frame where the displayed θ crosses the event angle and lasts 150 ms of wall time. At ¼ and 1×, several events fall inside one frame. Each one still flashes for one frame at its own cylinder, so at 1× the sparks read as a rolling 1-5-3-6-2-4 shimmer rather than as single events.
- **Stepping (θ\*).** When the display is paused or stepped, it shows kinematics(θ\*). Any event with θ\*_previous < angle ≤ θ\* gets its highlight held on screen until the next step. "Next valve event" lands exactly on the event angle, so the valve sits just at its opening or closing point, the ring stays lit, and the inspector lists the event (cylinder, kind, angle). A 1° step that crosses cylinder 1's spark shows the flash on that step and no other.
- **Cycle complete** (ui.md L8) is unchanged: it comes only from the computed comparison of all six pistons, 12 valve pairs and the cam.

## 4. Level of detail and sources

From data/BNR34.engine.params.json (rev 2026-12-30.7):
- bore 86.0 mm, stroke 73.7 mm, rod 121.5 mm, compression ratio 8.5;
- firing order 1-5-3-6-2-4 with offsets 1:0, 5:120, 3:240, 6:360, 2:480, 4:600;
- cylinder 1 at the front (timing-belt end), 4 valves per cylinder (twin cam);
- parallel twin turbos: front fed by cylinders 1–3, rear by 4–6;
- cam events and lifts as in §2; spark phase 700°.

**Estimated, not from a source, not used by the simulation** (all marked ESTIMATED on the images):

| Item | Blocking value | Note |
|---|---|---|
| Bore pitch | 96 mm | estimate; sets engine length |
| Piston compression height | 30 mm | estimate |
| Deck height above crank | r + l + 30 mm = 188 mm | follows from the two estimates above |
| Head height, cam centres | 125 mm; cams ±48 mm from the bore plane, 95 mm above the deck | estimate |
| Block, head, sump, covers | boxes | castings, estimate |
| Intake side, plenum, six throttle bodies, runners | +X side (car right) | **side to be confirmed** (Q4) |
| Exhaust manifolds, turbo positions, charge piping | −X side, turbos level with the deck | estimate |
| Valve layout | vertical stand-ins in a pent-roof pattern | the included angle is not modelled |

No source beyond the project's own data/, engineering/ and architecture/ files was read for this concept. Before the final model, the vehicle_engineer and technical_artist need a source we can cite for bore pitch, head and block dimensions, and the intake side. Until then these stay estimated.

## 5. Performance budget (reference PC: i7-12700H, RTX 3060 Laptop 6 GB, 1080p, 60 fps; render + UI ≤ 12 ms per ADR §8)

The body: LOD0 254,425 triangles, LOD1 59,943, LOD2 14,932 (art/ENG-001_model_cleanup.md).

| View | Body | Engine | Engine triangles | Engine draw calls |
|---|---|---|---|---|
| Whole car, hood shut | LOD0/LOD1 by distance | not drawn (hidden) | 0 | 0 |
| Whole car, hood open or translucent | LOD0 (translucent at 16 %) | engine LOD1 | ≤ 40k | ≤ 40 |
| Engine selected, or Section with the engine selected (six-bore cut) | LOD1, translucent at 16 % | engine LOD0 | ≤ 150k | ≤ 60 |
| Cylinder inspector (ui.md §3.2) | hidden | one cylinder at LOD0 + ghosted rest at LOD1 | ≤ 150k | ≤ 60 |

- **Draw calls.** Identical parts are instanced (Godot MultiMeshInstance3D, one per part and material):
  - 6 pistons, 6 rods, 24 valves, 24 lobes, 8 + 8 compressor blades.
  - Each instance takes its transform from θ every frame.
  - Static castings are merged by material.
  - The blocking has about 180 separate objects by construction; the final model must not.
- **Triangles in the blocking**: 20,296 (in-car), 20,432 (stand), 20,784 (cutaway) and 28,464 (schematic, which has extra particles), counted by the render script after modifiers.
- **Translucent body.** Sorting a 254k-triangle translucent body is the most likely cost. Proposal: use body LOD1 whenever the body is translucent or the engine is the focus. This is to be measured.
- **Section cut**: a clip plane in the engine materials plus one cap pass. No CSG at run time.
- **Nothing here is measured.** The budget is a target for the I2 build. The in-app frame timing on the reference PC (ADR §8) is the check.

## 6. Decisions (User approved 2026-12-30, project/DECISIONS.md)

| Q | Decision | Where it applies |
|---|---|---|
| Q1 | (a) In the car with the body translucent is the default. (c) Hood open is a view option. (b) The stand is not an app view. | §1.1, §1.2 |
| Q2 | (c) Realistic materials by default, with a "Schematic" toggle (data colours: intake teal, exhaust copper, manifold pressure, flow particles). | §2, images 2 and 4 |
| Q3 | (c) The six-bore cut at engine level; clicking a bore opens the approved single-cylinder inspector. | §1.3 |
| Q4 | **Open.** Option (c): wait for a citable source (vehicle_engineer). The plenum stays on +X in the blocking, marked ESTIMATED. | §4 |
| Q5 | (a) Motion smear plus a muted "too fast to follow" hint. Under reduced motion the smear is off; the hint stays. | §3 |
| Q6 | (a) Compressor wheels spin, labelled ILLUSTRATIVE. Under reduced motion the smear and the spin are off, and the wheels stand still with no readout. The "too fast to follow" text hint stays (user decided 2026-12-30). | §2, §3 |

View options, in the existing view options (ui.md §2, item 3): **Translucent**, **Section**, **Hood open**, **Schematic**. All are off by default and can be combined. **Section is context-aware** (user decided 2026-12-30): with the car selected it cuts the body at the centreline (D2); with the engine selected it shows the six-bore cut with the body see-through at 16 %. Translucent stays a separate option, so with the car selected, Translucent and Section can be used together as in D2.

The questions as they were put to the user (rev .1) are kept below for the record.


- **Q1 — How the engine is shown when selected.**
  - (a) In the car with the body translucent (the approved D2 flow).
  - (b) Lifted out onto a stand beside the car.
  - (c) In the car with the hood swung open.
  - Recommendation: **(a) as the default**, with (c) as a view option. (b) is the best view for detail but breaks the "in the car" context.
- **Q2 — Materials.**
  - (a) Realistic-neutral (image 2).
  - (b) Schematic, data-coded (image 4).
  - (c) Realistic by default with a "Schematic" toggle in the view options.
  - Recommendation: **(c)**. The colours that carry data (pressure, flow, valve type) are only legible in schematic.
- **Q3 — Cutaway scope.**
  - (a) Only the approved single-cylinder inspector.
  - (b) Only the six-bore cut.
  - (c) The six-bore cut at engine level, with a click on a bore opening the single-cylinder inspector.
  - Recommendation: **(c)**.
- **Q4 — Intake side.**
  - (a) Keep the plenum on the car's right as drawn.
  - (b) Move it to the left.
  - (c) Leave it open until vehicle_engineer has read a citable source.
  - Recommendation: **(c)**. The concept images are not affected either way.
- **Q5 — Real-time aliasing.**
  - (a) A motion smear (decoration) plus a muted "too fast to follow" hint.
  - (b) A plain hint only, with no smear.
  - (c) Nothing: show the true θ and let it alias.
  - Recommendation: **(a)**, removed under reduced motion.
- **Q6 — Turbo spin.**
  - (a) Spin the compressor wheels, labelled ILLUSTRATIVE.
  - (b) Show only a numeric illustrative readout and keep the wheels still.
  - Recommendation: **(a)**. Above about 45° per frame it becomes a blur disc, because at 180,000 rpm the real spin can never be followed.

## 7. Reproduction
- Scripts: `design/concept/src/` (rb26_concept.py, compose.py, overlay.html). README.md there gives the full command sequence: Blender 5.3 headless render per view, anchors, overlay page, headless Edge screenshot at 1600 × 900. The scripts are original project code. The renders, however, include the project body model art/export/bnr34_body.glb, which derives from "Nissan Skyline R34 GT-R" by tikiteyboo, CC BY 3.0, modified; see art/CREDITS.md for the credit line. The script loads the body only for image 1 (in car), so image 1 carries that credit wherever it is shown outside the repo. Images 2–4 contain no third-party content. Outputs go to a work directory outside the repo.
- The render script prints the engine triangle count, the per-cylinder φ and the pose table in §2. The anchor points are projected from the 3D scene, except three that were placed by hand in compose.py after checking the image: stand `belt`, schematic `port3` and schematic `port5`.
- D6 changes no image. The images are those of D5 (manifest ENG-001-D5).
