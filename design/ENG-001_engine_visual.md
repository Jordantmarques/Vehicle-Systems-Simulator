# ENG-001 — RB26DETT engine visual concept (I2)

- Task: ENG-001-D6k (product_designer with vehicle_engineer). Rev 2026-12-31.12, supersedes rev .11 (D6j, review R33: PASS, 1 LOW, nits), rev .10 (D6i, review R28: CHANGES REQUIRED, lows), rev .9 (D6h, review R22: CHANGES REQUIRED, lows), rev .8 (D6g, review R20: CHANGES REQUIRED, lows), rev .7 (D6f, review R18: CHANGES REQUIRED, lows), rev .6 (D6e, review R16: CHANGES REQUIRED, lows), rev .5 (D6d, review R4f: CHANGES REQUIRED), rev .4 (D6c, not reviewed), rev .3 (D6b, passed R4e), rev .2 (D6, review R4d: CHANGES REQUIRED) and rev .1 (D5).
- Status: **User approved 2026-12-30** (project/DECISIONS.md, "RB26DETT engine visual concept (D5)"): Q1, Q2, Q3, Q5 and Q6 as recommended. Q4 (intake side) is **settled** by the user from cited photos (DECISIONS "Detailed RB26 (M6)"; the photos are art/ENG-001_engine_model.md §7 R1, the BNR34 bay, and R2, the engine front; also engineering/ENG-001_rb26_geometry_sources.md, the gtrusablog heat-shielding article: intake on the car's right, turbos on the left), which is the drawn +X layout (§4, §6). Rev .2 folds the answers in (§6). Rev .3 adds the user's decisions of 2026-12-30, "Engine visual details" (from review R4d): Section is context-aware (§1.3, §6), and reduced motion stops the turbo wheels with no readout. It also changes how Section behaves, which ui.md rev 2026-12-30.7 §3.1 now records; the D2 layout and camera are otherwise unchanged. Rev .4 added the user's decisions "Engine visual details 2" (from review R4e): Section follows the selection, Hood open and Schematic need the engine visible, and Esc goes back one level (§1.3, §6). Rev .5 (D6d) made Hood open always available, as the user decided 2026-12-30. Rev .6 (D6e) added "Engine visual details 3" (from review R4f): the inspector case, and Schematic also with the body cut. Rev .7 (D6f) adds its R16 item: Schematic turns off when the engine stops being visible (ui.md rev 2026-12-30.11). Rev .8 (D6g, review R18) adds §5 rows for Section cutting the body and for the inspector, defines the turbo-wheel sampling and integration rule (§2), and fixes citations; nothing visible changes. Rev .9 (D6h, review R20) names the kept half of the body cut (§5), makes the turbo integral signed with the paused sim time stated (§2), adds the hint hysteresis and the smoothstep hood swing (§1.1, §3), gates the §5 engine budgets on ADR rev 12's engine-only counters, and records the G-BAY gate (§1.1) and the user decision "Engine visual details 4" (Translucent as in the mockup; inspector body at 16 %). Rev .12 (D6k) drops the inspector's LOD override: the whole engine draws at LOD0 there, with the selected bore outlined (lead ruling on R33-L1). It names Q4's photos and corrects two citations (R33 N3, N4). Rev .11 (D6j, review R28) added the real R34 engine colours for realistic mode (§2.1, M6), settles Q4, gives each engine-focused state exactly one §5 row with LOD chosen by distance, inclines the valves per data/ (§4), and puts the hood swing in its own bullet (§1.1). Rev .10 (D6i, review R22) made the 16 % body conditional on Translucent, adds a §5 row for Translucent off, defines hood reversal mid-swing and the frame on which the hint turns off, and notes the mockup's uncut roof and pillar.
- Binds to: architecture/ADR-001_core_architecture.md rev 14 (signal names, §4 table; §5.4 displayed sim time; §9 (ii) engine frame, crank sign and valve pose; §9 hook 13, engine counters with visibility ranges), engineering/ENG-001_engine_spec.md rev 10, data/BNR34.engine.params.json rev 2026-12-30.9 (adds `valve_inclination`, ESTIMATED). Revisions 7–14 rename no signal used here; they add only the idle-bypass floor, load-time checks and test hooks, which nothing in this design draws.
- Concept images (1600 × 900, Blender 5.3 EEVEE, blocking geometry, labels added afterwards as an SVG overlay):
  1. `design/concept/D5_01_in_car.png`: engine in the car, hood open.
  2. `design/concept/D5_02_engine_stand.png`: engine on a stand, exhaust side, realistic-neutral materials (superseded for realistic mode by the M6 colours, §2.1).
  3. `design/concept/D5_03_cutaway.png`: section through the six bore axes at θ = 700° (cylinder 1 at spark).
  4. `design/concept/D5_04_schematic.png`: the same cut with schematic, data-coded materials.
- The renders are blocking only: boxes, cylinders and spheres. They show layout, what moves and how it is read, not final art. The final engine model is original work by the technical artist (§5). No CAD, scan or game asset was used or consulted.

## 1. Views

### 1.1 Engine in the car (image 1)
- The engine sits longitudinally in the bay with cylinder 1 at the front (timing-belt end). The BNR34 body is the approved model (art/export/bnr34_body.glb, LOD0) with its hood swung 58° about its rear edge.
- It fits the approved flow in ui.md §3.1. Clicking the bay selects the engine, the camera flies there in 600 ms, and the Translucent toggle turns on, so the body goes translucent at 16 % (user decided 2026-12-30, "Engine visual details 4": the mockup behaviour; T toggles it, going back to the car clears it, going up to the engine sets it again; ui.md §3.1). **Decided (Q1)**: translucent body is the default when the engine is selected. "Hood open" is an extra view option, a toggle in the view options next to "Schematic" and "Section" (§6).
- **Hood swing and its reversal.** The hood swings open over 400 ms, or snaps open under reduced motion (user decided 2026-12-30). The swing angle is p × 58° with p = 3u² − 2u³ and u = elapsed / 400 ms (wall time; lead ruling on V16, DECISIONS "Lead rulings recorded for citation"; the same curve as the camera flight, ui.md §5); closing runs the same curve backwards. **Reversed mid-swing** (R22 A-N4): the swing restarts from the current angle in the new direction, with no jump. The current p is mapped back to its u on the curve, and the swing continues from there toward the other end, so a reversal at p takes the remaining part of the 400 ms that the curve gives from there. It is a display pose only and is not in the simulation.
- Bay fit of the blocking, in Blender car coordinates (Z up, front +Y):
  - x −0.29…+0.33 m against a bay of about ±0.6 m;
  - y 0.96…1.70 m (plenum inlet and bellhousing face to crank pulley);
  - z 0.20…0.76 m (sump to cam covers).
- **Not checked**: clearance under the closed hood. The hood's underside reaches z ≈ 0.70 m at its front edge and the blocking top is at about 0.76 m, so the plenum may clash. The technical artist checks this in I2 before the model is final.
- **Art issue found**: the body model has no inner wheel arches or bay floor, so the right front tyre shows inside the bay in image 1. This needs a simple bay liner (art/, technical_artist) before any hood-open or see-through view ships. **Gate** (lead ruling on R19 M-1): every view that shows the bay through or without the body (engine selected, Translucent, Section cutting the body, Hood open) waits for G-BAY (bay liner and hood hinge).

### 1.2 Engine on a stand (image 2)
- The engine stands alone on a generic stand bolted to the bellhousing face, seen from the exhaust side: two turbos, two three-into-one manifolds, and the belt end on the left.
- The stand is decoration. It does not exist in the simulation.
- This view suits close inspection without the body in the way (Q1 option b). **Not chosen (Q1)**: the stand is not an app view. Image 2's neutral materials are **superseded** for realistic mode by the real R34 engine colours (DECISIONS "Detailed RB26 (M6)", §2.1). Image 2 stays a reference for layout only.

### 1.3 Cutaway (images 3 and 4)
- The section plane runs through the six bore axes. The near half of block, head, sump and covers is removed, and the intake plenum and throttle bodies are not drawn (they sit on the near side), so every piston, rod, crank throw, valve and both camshafts are visible at once. The section shows the intake ports instead.
- In the app the cut is a clip plane with capped, hatched section faces, as ui.md §3.2 already specifies for the single-cylinder inspector. No geometry is cut at run time.
- Relation to the approved inspector: ui.md §3.2 shows **one** cylinder in detail, with its cycle dial and phase strip. **Decided (Q3; Section made context-aware by the user, 2026-12-30)**: with the **engine** selected, Section shows the six-bore cut, and the body is drawn at the Translucent level, never hidden: see-through at 16 % while Translucent is on, which selecting the engine sets, and opaque if the user turns Translucent off with T (user decided, "Engine visual details 5"; ui.md §3.1). With the **car** (or Body) selected, Section keeps its approved D2 meaning and cuts the body at the centreline (ui.md §3.1). The six-bore cut leads into the inspector. Clicking a bore, or a row of the phase strip, selects that cylinder and opens the existing inspector. Esc goes back one level (user decided 2026-12-30): from the cylinder to the engine (showing the six-bore cut when Section is on), then to the car. With a cylinder selected, the six-cylinder cut stays visible behind the inspector, with that bore outlined in accent (user decided 2026-12-30, "Engine visual details 3").
- Camera: the same orbit rules as ui.md §5 (unlimited azimuth, elevation 1–85°, zoom to the pointer), with the target at the engine centre. The section plane stays fixed to the engine, not to the camera, so orbiting shows the cut from any side.

## 2. What moves and what drives it

Every moving part is driven by a named signal from ADR-001 rev 10 §4. Anything that is not driven by a signal is labelled decoration.

| Visual | Driven by (ADR signal name, unchanged through rev 14.2) | Rule | Status |
|---|---|---|---|
| Crank, webs, crank pulley, flywheel | `engine.theta` (writer core.crank) | rotation = θ (unwrapped, mod 360° for display) | exact |
| Pistons, piston pins | `engine.theta` | exact slider-crank: pin height x(φ) = r cos φ + √(l² − r² sin² φ), r = 36.85 mm, l = 121.5 mm, φ_c = θ − offset_c with offsets 1:0°, 5:120°, 3:240°, 6:360°, 2:480°, 4:600° | exact |
| Rods | `engine.theta` | from the crank-pin centre (r sin φ, r cos φ) to the pin; the rod angle follows | exact |
| Camshafts, cam pulleys | `engine.theta` | cam angle = θ / 2 | exact |
| Valves (24) | `engine.theta` | lift = L_max · sin²(π (φ − open) / dur) inside the event, else 0. Intake IVO 357°, dur 240°, 8.58 mm; exhaust EVO 121°, dur 236°, 8.28 mm. Both valves of a pair move together. | exact to the provisional sin² profile (ui.md §3.2) |
| Spark flash at the plug | `events.*` with kind spark | flash at the cylinder named by the event, at φ_c = 700° (§3) | exact timing; the flash look is decoration |
| Event rings (IVO, IVC, EVO, EVC) and TDC/BDC ticks | `events.*` | ring pulse on the valve rim, tick on the phase strip (§3) | exact timing |
| Turbo compressor wheel spin (front, rear) | `engine.turbo_speed[front, rear]` | display angle φ_t advances by 2π·(turbo_speed / 60 s)·Δ`sim.time` between consecutive displayed states. Δsim.time is the change in displayed sim time (interpolated, ADR §5.4); it is not wall time × `sim.rate`. So pause gives Δ = 0 and freezes the wheels. A step or advance while paused moves φ_t once, by the integral over the ticks it ran, and then holds. Resume can move it back by up to one tick (the exact rule is below the table). Full scale 180,000 rpm (`turbo_speed_illustrative_max`). | **ILLUSTRATIVE**, labelled so on screen (Q6, decided). Under reduced motion the wheels stand still, with no readout in their place (user decided 2026-12-30). |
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

**Turbo-wheel sampling and integration rule (R18 A-M2).**
- **Samples.** `turbo_speed` is a per-tick signal: s_k is its value in the state after tick k, at sim time t_k = k·dt.
- **Between ticks.** Between t_k and t_{k+1}, the turbo speed used for display is the linear interpolation of s_k and s_{k+1}. This is the same α that interpolates the displayed state (ADR §5.4).
- **Displayed sim time** (ADR rev 14 §5.4). Running: (m + α)·dt, with m the snapshot index. Paused: the core time t_core = tick·dt, also while kinematics(θ*) is shown. So pressing pause moves the displayed time forward by (1 − α)·dt, to t_core, and resume moves it back by the same kind of amount, to t_core − (1 − α')·dt.
- **Integral (signed).** Each frame, φ_t changes by the exact integral of that piecewise-linear speed from the previous displayed sim time to the current one, in revolutions × 2π: 2π/60 · ∫ s(t) dt. The integral is **signed**: when the displayed time goes back (resume), φ_t goes back by the integral over that interval. It is never clamped at 0 (lead ruling on R20 A-L3; ADR rev 14 §5.4). The reference uses the same signed rule.
  - Over a whole tick this is the trapezoid dt·(s_k + s_{k+1})/2.
  - A step or advance of n ticks while paused adds the sum of its n trapezoids in one frame. Then Δsim.time = 0 and φ_t holds.
- **Precision.** φ_t is accumulated in double precision and reduced mod 2π every frame before it becomes a float32 rotation. The visible angle is φ_t mod 2π.
- **Check.** Compare φ_t mod 2π against a double-precision reference built from the same samples, as the wrapped difference. The samples s_k come from the headless `vss_cli` trace of the same input record (the hook 15 recording replayed), as V-08 b2 does for θ; the displayed sim time per frame comes from hook 13 `display_sim_time`, and φ_t from the `turbo_wheel_front` / `turbo_wheel_rear` transforms (R20 N3). Tolerance: |wrap(φ − φ_ref)| ≤ 1e-6·|Δφ_frame| + 1e-4 rad, where Δφ_frame is the reference advance in that frame. At 180,000 rpm and 60 fps (about 314 rad per frame) this is about 4e-4 rad.
- **Reduced motion.** φ_t is not advanced and the wheels keep their current pose.

### 2.1 Realistic materials: the real R34 engine colours (user decided, DECISIONS "Detailed RB26 (M6)")

Realistic mode, the default (Q2), uses the real R34 engine colours. This supersedes the neutral palette of image 2. The Schematic mode (Q2 (c)) is unchanged. There is still one material per node, with new nodes where needed (technical_artist, ART2b).

| Part | Node(s) (ADR rev 14 §9 (ii); art sync manifest) | Finish |
|---|---|---|
| Cam covers | the two cam covers | **red crackle** (wrinkle) paint, as in the photos |
| Upper timing cover | the upper timing cover | **red**, as in the photos (lead, from the photos) |
| Lower timing cover | the lower timing cover | black |
| Coil plate | `coil_cover` | black |
| Plenum and runners | plenum, runners | silver cast aluminium (as-cast, satin) |
| Pulleys and belt | `front_drive` | black |
| Hoses | `hoses` | black rubber |
| Heat shields | the turbo and manifold heat shields | aluminium (bright, slightly brushed) |
| Other parts (block, head, sump, exhaust manifolds, turbo housings, throttle bodies) | as the art model | M6 does not name them. They keep the plain realistic finishes of the model (cast iron, cast aluminium, steel) with no new colour. technical_artist matches them to the photos. |

- These are realistic colours, not UI tokens. The accent, amber and error colours stay reserved for the UI (ui.md §1). The red covers are paint on the engine, not a warning colour, and the hover and selection outlines keep their tokens.
- **Draw-call risk** (R28-L4 c). One material per node adds surfaces. §5 merges static castings by material, so each new finish (red crackle, red, black, silver cast, rubber, aluminium) adds at least one draw call per LOD to the engine figure, against ≤ 60 (LOD0) and ≤ 40 (LOD1). technical_artist keeps a material count per LOD, and V-24 measures it. If it overruns, the fix is a shared atlas material per finish, not fewer colours.

## 3. Slow motion, stepping and event highlights

How far the crank moves per displayed frame at 60 fps:

| Rate | 950 rpm (idle) | 4,400 rpm | 8,000 rpm |
|---|---|---|---|
| 1× | 95° | 440° | 800° |
| ¼ | 24° | 110° | 200° |
| 1/10 | 9.5° | 44° | 80° |
| 1/100 | 0.95° | 4.4° | 8° |
| 1/1000 | 0.095° | 0.44° | 0.8° |

- **Above 45° per frame**, the motion aliases (wagon-wheel effect), so the eye cannot follow it. **Decided (Q5)**: rotating and reciprocating parts still render at the true θ. A short motion smear (decoration) is added to the crank, rods and cams, and a `text-muted` hint "Too fast to follow — try ¼ or 1/10" appears in the viewport. It does not use amber, because this is not a warning. **Hysteresis** (lead ruling on V16, DECISIONS "Lead rulings recorded for citation"): the hint and smear turn on when the crank moves more than 45° in a displayed frame and turn off only when it moves less than 40°; once shown, the hint stays at least 0.5 s of wall time. It turns off on the **first frame on which both hold**: it has been shown for at least 0.5 s, and that frame's angle is below 40° (R22 A-N5). The smear follows the same on and off frames. The per-frame angle is the change of displayed θ in that frame; while paused it is 0, so the hint goes off after its minimum time. Under reduced motion the smear is off and the hint stays, since the hint is text and does not move.
- **Event highlights at their exact angle.** Each `events.*` record {tick, frac, cyl, kind} is placed at its exact crossing angle.
  - Spark: an off-white flash at that cylinder's plug.
  - IVO/IVC/EVO/EVC: a thin ring pulse on that valve's rim, in the port colour (teal for intake, copper for exhaust).
  - TDC/BDC: a tick on the phase strip.
  - Highlight colours never use accent (selection and focus only), amber or red.
- **Highlight duration.** At 1/10 and slower, a highlight starts on the frame where the displayed θ crosses the event angle and lasts 150 ms of wall time. At ¼ and 1×, several events fall inside one frame. Each one still flashes for one frame at its own cylinder, so at 1× the sparks read as a rolling 1-5-3-6-2-4 shimmer rather than as single events.
- **Stepping (θ\*).** When the display is paused or stepped, it shows kinematics(θ\*). Any event with θ\*_previous < angle ≤ θ\* gets its highlight held on screen until the next step. "Next valve event" lands exactly on the event angle, so the valve sits just at its opening or closing point, the ring stays lit, and the inspector lists the event (cylinder, kind, angle). A 1° step that crosses cylinder 1's spark shows the flash on that step and no other.
- **Cycle complete** (ui.md L8) is unchanged: it comes only from the computed comparison of all six pistons, 12 valve pairs and the cam.

## 4. Level of detail and sources

From data/BNR34.engine.params.json (rev 2026-12-30.9; these values are unchanged since rev .7, and rev .9 adds only `valve_inclination`, used in the table below):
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
| Intake side, plenum, six throttle bodies, runners | +X side (car right) | **side settled** (Q4): intake on the car's right, from cited photos (DECISIONS "Detailed RB26 (M6)"). The positions of the parts stay estimated. |
| Exhaust manifolds, turbo positions, charge piping | −X side, turbos level with the deck | estimate |
| Valve layout | inclined valves in a pent-roof pattern: each valve's axis points at its cam centre, at data/ `valve_inclination` = 15.8° from the cylinder axis per side (about 31.6° included) | **ESTIMATED** (params rev .9: no read source; geometric derivation from the cam centres at ±48 mm). Mirror-symmetric between intake and exhaust, the two valves of a pair parallel. Each valve moves along its own axis: origin = seat − axis·lift (ADR rev 14 §9 (ii)). |

No source beyond the project's own data/, engineering/ and architecture/ files was read for this concept. Before the final model, the vehicle_engineer and technical_artist need a source we can cite for bore pitch, head and block dimensions, and the valve angle. The intake side is settled (M6). Until then these stay estimated.

## 5. Performance budget (reference PC: i7-12700H, RTX 3060 Laptop 6 GB, 1080p, 60 fps; render + UI ≤ 12 ms per ADR §8)

The body: LOD0 254,425 triangles, LOD1 59,943, LOD2 14,932 (art/ENG-001_model_cleanup.md).

| View | Body | Engine | Engine triangles | Engine draw calls |
|---|---|---|---|---|
| Whole car, hood shut | LOD0/LOD1 by distance | not drawn (hidden) | 0 | 0 |
| Whole car, hood open or translucent | LOD0 (translucent at 16 %) | engine LOD1 | ≤ 40k | ≤ 40 |
| Engine selected (Section off or the six-bore cut), Translucent on | LOD1, translucent at 16 % | engine LOD0 (by distance at the engine-focus camera) | ≤ 150k | ≤ 60 |
| Engine selected (Section off or the six-bore cut), Translucent turned off with T (ui.md §3.1; "Engine visual details 5") | LOD0/LOD1 by distance, opaque | Hood open: engine LOD0 (by distance), as with Translucent on. Hood shut: not drawn (hidden behind the opaque body; Schematic off) | Hood open ≤ 150k; shut 0 | Hood open ≤ 60; shut 0 |
| Section with the car, Body or nothing selected (body cut at the centreline) | LOD0, cut at the car's centre plane (clip plane + cap): the **left** half of the car (driver's view facing forward) is kept and capped, the right half is not drawn. The cut is fixed to the car, not to the camera, as in the mockup (index.html: plane normal (0, 0, −1) through the centreline, x forward, y up, so z ≤ 0, the left side, is kept). The app cuts the **whole** body and caps the cut. The mockup leaves its roof and C-pillar uncut (they keep their own trim planes) and has no cap; those are stand-in artefacts (R22 A-N1). | engine LOD1, uncut | ≤ 40k | ≤ 40 |
| Cylinder inspector (ui.md §3.2) | Translucent on: LOD1, translucent at 16 % (user decided 2026-12-30, "Engine visual details 4"). Translucent off: LOD0/LOD1 by distance, opaque | Translucent on, or Hood open: the six-cylinder cut stays visible, the **whole engine at LOD0** by the distance rule, with the selected bore outlined in accent (not ghosted; the outline is the emphasis, lead ruling on R33-L1). Translucent off and Hood shut: not drawn | ≤ 150k (Translucent off and Hood shut: 0) | ≤ 60 (0) |
| Schematic on (any view where the engine is visible) | as in that view | as in that view, schematic materials plus flow particles | that view's budget + ≤ 10k | that view's + ≤ 4 |

- **One row per state** (R28-L2). Each engine-focused state has exactly one row: engine selected with Translucent on; engine selected with Translucent off; the cylinder inspector, which covers both.
- **How the engine LOD is chosen** (R28-L2). By distance, through visibility ranges on the LOD0 and LOD1 nodes (ADR rev 14 §9 (x)). technical_artist sets the ranges so that LOD0 is drawn at the engine-focus camera distances (the 600 ms flight target and the zoom range around it) and LOD1 in whole-car views. The LOD named in a row is the one expected at that row's camera; V-24 b gates on what is counted. There is **no override**: in the cylinder inspector the camera is at the engine-focus distance, so the distance rule draws the whole engine at LOD0, and only the accent outline marks the selected bore (rev .12, lead ruling on R33-L1; rev .11's per-cylinder LOD1 override is dropped, because the art model has no per-cylinder LOD groups). Where LOD0 and LOD1 ranges overlap near a switch, both count (ADR rev 14 §9 (x)).
- **What the columns count** (ADR rev 14 §9 (x), R20 B-M1): "Engine triangles" and "Engine draw calls" are the hook 13 derived figures `triangles_engine` and `draw_calls_engine`, over the `engine` node subtree. A node counts when it is visible in tree and inside its visibility range with margins. There is no frustum or occlusion culling (R28 N5). The whole-view counters (`triangles_main`, `draw_calls_main`) include the body and are not gated against this table. "Not drawn" means the `engine` node is hidden, so both figures are 0.
- **Draw calls.** Identical parts are instanced (Godot MultiMeshInstance3D, one per part and material):
  - 6 pistons, 6 rods, 24 valves, 24 lobes, 8 + 8 compressor blades.
  - Each instance takes its transform from θ every frame.
  - Static castings are merged by material.
  - The blocking has about 180 separate objects by construction; the final model must not.
- **Triangles in the blocking**: 20,296 (in-car), 20,432 (stand), 20,784 (cutaway) and 28,464 (schematic, which has extra particles: about 8k over the cutaway), counted by the render script after modifiers. The new rows (body cut, inspector, Schematic) are targets, not measured; R18 A-L7 asks validation to add the body-cut and Schematic views to the V-24 measurement.
- **Translucent body.** Sorting a 254k-triangle translucent body is the most likely cost. Proposal: use body LOD1 whenever the body is translucent or the engine is the focus. This is to be measured.
- **Section cut**: a clip plane in the engine materials plus one cap pass. No CSG at run time.
- **Nothing here is measured.** The budget is a target for the I2 build. The in-app frame timing on the reference PC (ADR §8) is the check.

## 6. Decisions (User approved 2026-12-30, project/DECISIONS.md)

| Q | Decision | Where it applies |
|---|---|---|
| Q1 | (a) In the car with the body translucent is the default. (c) Hood open is a view option. (b) The stand is not an app view. | §1.1, §1.2 |
| Q2 | (c) Realistic materials by default, with a "Schematic" toggle (data colours: intake teal, exhaust copper, manifold pressure, flow particles). Realistic mode now uses the real R34 engine colours ("Detailed RB26 (M6)"). | §2, §2.1, images 2 and 4 |
| Q3 | (c) The six-bore cut at engine level; clicking a bore opens the approved single-cylinder inspector. | §1.3 |
| Q4 | **Settled** (user decided 2026-12-30, DECISIONS "Detailed RB26 (M6)", from cited photos: art/ENG-001_engine_model.md §7 R1 and R2): intake on the car's right (+X), turbos on the left. That is the drawn layout. | §4 |
| Q5 | (a) Motion smear plus a muted "too fast to follow" hint. Under reduced motion the smear is off; the hint stays. | §3 |
| Q6 | (a) Compressor wheels spin, labelled ILLUSTRATIVE. Under reduced motion the smear and the spin are off, and the wheels stand still with no readout. The "too fast to follow" text hint stays (user decided 2026-12-30). | §2, §3 |

View options, in the existing view options (ui.md §2, item 3): **Translucent**, **Section**, **Hood open**, **Schematic**. All are off by default and can be combined. **Section is context-aware** (user decided 2026-12-30): with the car selected it cuts the body at the centreline (D2); with the engine selected it shows the six-bore cut with the body at the Translucent level (16 % while Translucent is on; opaque if the user turned it off with T, "Engine visual details 5"). Translucent stays a separate option, so with the car selected, Translucent and Section can be used together as in D2. Section stays on across a selection change and follows it; the status line names the cut. **Hood open** is always available. **Schematic** is available only while the engine is visible (Translucent on, which selecting the engine sets; Hood open on; or Section cutting the body; "Engine visual details 5": not while the engine is hidden behind an opaque body); otherwise it is greyed out with a tooltip (ui.md §3.1, §3.4), and if it was on when the engine stopped being visible, it turns off. All were decided by the user on 2026-12-30 ("Engine visual details 2", the D6d answer and "Engine visual details 3").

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
- D6, D6b, D6c, D6d, D6e, D6f, D6g, D6h, D6i and D6j change no image. The concept images still show image 2's neutral materials and vertical valves; the M6 colours and the inclined valves are for the final model. The images are those of D5 (manifest ENG-001-D5).
