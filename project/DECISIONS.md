# Decision log

## Proposed defaults for the first run

- Interpret G34 as the R34 road car. Use Nissan’s year 2000 V·spec II entry as the reference. A race version would require a separate package.
- Favor a portable simulation core with a Windows 3D front end. Check tool availability and intended hardware before locking versions.
- Start with engine view and neutral response, then loaded operation and brakes. Preserve the original test cases as new categories arrive.

## New decisions

Append the date, task ID, decision, reason, affected packages, evidence, compatibility impact, review status and any decision it supersedes.

## 2026-12-29 | ENG-001 | Technology stack

- Decision: C++ standalone simulation core (CMake + Ninja, MSVC from VS 2022 Build Tools, headless tests with ctest) + Godot 4.8 frontend through GDExtension + Blender for original assets.
- Reason: keeps the brief's C++ headless sim; ~12 GB and <1 h install instead of ~110 GB and an afternoon for UE5; 60 fps @1080p margin on RTX 3060 Laptop; the C++ core stays portable to UE5 if photorealism becomes a must.
- Substitutes: Unreal Engine 5 (brief's preference) with Godot 4.8. Evidence: ENG-001-T report (vss-build, winget catalog 2026-12-29).
- Affected: all packages (none exist yet). Compatibility impact: none. Review status: pending delivery_reviewer.
- User approved (2026-12-29), including installing VS 2022 Build Tools (C++), CMake and Ninja now.

## 2026-12-29 | ENG-001 | Car model source

- Decision: no paid licenses. Compare two free CC BY 4.0 R34 models found by technical_artist (art/ENG-001_model_candidates.md): BlendSwap 21982 by tikiteyboo and Sketchfab Pooya_dh (uid 5eed440cfd094c5a8fdc9929eb43ab02). The user downloads both into art/source/ (accounts needed); technical_artist runs import checks; the user picks after a side-by-side.
- Credits: CC BY attribution in the app's About screen and in art/CREDITS.md. Nissan badges removed (trademarks are not covered by the model license). Engine and engine bay are built by the team.
- Files: art/source/ (original downloads) is git-ignored; only the converted model the app uses is committed.
- User approved (2026-12-29).
- Update 2026-12-29 (user): only the BlendSwap model is used; the Sketchfab comparison is dropped. Downloaded by the user to art/source/Nissan Skyline R34 GT-R/ (newSKYLINE.blend, 57.8 MB, Blender 2.79, Cycles; "92438 - LICENSE.html"). The license file says Blend #92438, Creative Commons Attribution 3.0 (the candidates list said CC BY 4.0 and blend 21982; the downloaded license file governs). Author credit required in copies and derivatives; author name to be confirmed from the blend page (candidates list: tikiteyboo).

## 2026-12-29 | ENG-001 | Car body look and cleanup

- Decision: keep the model's NISMO S-tune bodywork (bumpers, skirts, diffuser, wheels, wing). The app labels it "NISMO S-tune bodywork (visual only)"; the simulated vehicle stays the stock 2000 V·spec II (engine data, 245/40ZR18 tyres in physics).
- Cleanup approved: scale to the real car (length 4,600 mm; correct width +3.5 % and height −4.1 % deviations toward data/BNR34.reference.json), split doors/hood/trunk with hinge pivots, remove Nissan / GT-R / SKYLINE badges and wheel-cap logos, strip packed third-party images, add a dark interior blocker, reduce to a real-time budget (hero LOD ≈ 150–300k triangles) with LODs. Result renders go to the user for approval before use in the app.
- Credit: "Nissan Skyline R34 GT-R" by tikiteyboo (Blend Swap #92438), CC BY 3.0, modified. Author confirmed by the user.
- User approved (2026-12-29).

## 2026-12-29 | ENG-001 | UI layout, camera and controls; paint

- Decision: the interactive 3D mockup design/mockup/index.html (ENG-001-D2, design/ENG-001_ui.md rev 2026-12-29.2) is approved as the layout, camera behaviour (360° drag orbit, zoom to pointer, pan, fly-in to engine, cylinder cutaway) and control scheme for the Godot app. The code-built stand-in car in it is not the approved look; the cleaned R34 model gets its own approval.
- Paint: Bayside Blue.
- User approved (2026-12-29). Review status of D2: CHANGES REQUIRED (R4 D-a…D-d, engineering/accessibility only; do not change the approved look).

## 2026-12-30 | Cleaned R34 body look approved (user)

- Decision: the user approved the cleaned car body (art/review/ENG-001_r34_clean_*.png; art/export/bnr34_body.glb from ENG-001-M3) for the Godot app: real dimensions, NISMO S-tune look, Bayside Blue, no badges, stand-in interior, hinged doors/hood/trunk, three LODs.
- Known gaps accepted for now: empty engine bay visible through grilles, box interior, no wheel-well liners or underbody, oversized NISMO wheels (visual only; physics uses 245/40ZR18).
- Next noticeable art (RB26DETT engine and bay) needs its own user approval.

## 2026-12-30 | RB26DETT engine visual concept (D5) — User approved

- Concept images design/concept/D5_01…04, doc design/ENG-001_engine_visual.md (manifest ENG-001-D5).
- Default view: in the car with the body see-through (approved D2 flow); hood open is an extra view option.
- Materials: realistic by default, with a "Schematic" toggle showing data colours (intake teal, exhaust copper, manifold pressure, flow particles).
- Cutaway: six-bore section at engine level; clicking a cylinder opens the approved single-cylinder inspector.
- Fast motion: motion smear plus a "too fast to follow" hint; turbo wheels spin, labelled ILLUSTRATIVE; both off under reduced motion.
- Open (not a user choice yet): intake side pending a citable source (designer's Q4 option c).

## 2026-12-30 | Engine sound in ENG-001 — User approved

- The user requires vehicle sound. Decision: engine sound is part of ENG-001 (the I2 app), not deferred to M3.
- Method: synthesized live from the simulation state (per-cylinder firing/exhaust/intake events, rpm, load, boost, limiter cuts, starter), so it stays in sync in real time, slow motion and stepping. No game rips or paid packs; turbo sound labelled illustrative like the turbo spin. Mute control required.
- The sound concept (what is heard in each mode, how it behaves when slowed or paused, volume/mute UI) comes back to the user for approval before it is final.

## 2026-12-30 — Engine visual details (from review R4d) — User decided
- Section is context-aware: with the car selected it cuts the body at the centreline (as approved in D2); with the engine selected it shows the six-bore cut and makes the body see-through (not hidden). Translucent stays a separate option.
- Reduced motion: smear and turbo spin off; the "too fast to follow" text hint stays; turbo wheels stand still with no new readout.
- Hood open: 400 ms swing; snaps under reduced motion.

## 2026-12-30 — Engine sound concept D7: partial answers — User decided
- Character: Balanced (exhaust first, intake and valvetrain audible).
- Turbo whistle and blow-off (illustrative / decoration): **Full by default** (user chose against the Subtle recommendation), with Off / Subtle / Full in the sound menu.
- Slow motion: pulses at sim timing with real-time timbre. Pause: silence after a 50 ms fade. Listener: orbit camera with a "Driver's seat" option. First launch: sound on at 60 %, M mutes.
- Overall direction after listening: pending (user asked for the files to be opened). Stepping sounds, mute/volume UI placement and focus-loss behaviour still to be asked (R12 M3).

## 2026-12-30 — Engine sound: recorded samples allowed — User decided (changes "synthesized from the sim")
- User listened to the D7 demo: "i need a more realistic one. The sound seams too easy for me"; "the engine sound along all the way is too smooth. It must be more crispy". D7/D7b sound character: User rejected.
- User chose "Allow recorded samples": the engine sound may use recordings of a real RB26, driven by the simulation (rpm, load, events). Recordings must be free and licensed for redistribution (no paid licence, per the car-model decision); credits in art/CREDITS.md. Timing stays tied to the sim (event-timed crackle, cut, start/stop).
- Still decided from D7: Balanced character, turbo/BOV Full by default, slow-motion / pause / listener / first-launch behaviour.

## 2026-12-30 — Engine visual details 2 (from review R4e) — User decided
- Section stays on across a selection change and follows it (body cut ↔ six-cylinder cut); the status line names the cut ("Section: body at centreline" / "Section: six cylinders").
- Hood open and Schematic are available only when the engine is visible (engine selected, hood open or see-through); otherwise greyed out with a tooltip.
- Esc goes back one level: single cylinder → six-cylinder cut → car.
- (correction, same day) Hood open is always available; only Schematic is greyed out until the engine is visible.

## 2026-12-30 — Engine sound D8 (recorded samples) — User decided
- D8-1: CC BY recordings first published on YouTube by their own authors (Wikimedia Commons A1–A5) are allowed, after the user has seen the "Creative Commons Attribution licence (reuse allowed)" notice on each original YouTube page.
- D8-2: steady-rpm coverage by cutting single-cycle grains from the R34 recordings, chosen by sim rpm.
- D8-3: overrun crackle occasional (about 8 % of unfired exhaust events), decoration.
- D8-4: synthesized exhaust transient layer on, 10 dB below the recordings.
- D8-5 (demo once samples are downloaded): pending downloads.

## 2026-12-30 — Engine visual details 3 (from review R4f) — User decided
- Inspector: with a cylinder selected, the six-cylinder cut stays visible behind the inspector, with the selected bore outlined in the accent colour.
- Schematic is also available when Section cuts the body (car selected), since the engine is then exposed.
- (from review R16, same day) If Schematic is on and the engine stops being visible, Schematic turns off and greys out.

## 2026-12-30 — RB26 recording licences checked by the user
- User checked the original YouTube pages: only video 1 (GWgYGT9IM4E, "Nissan Skyline GT-R R34 V-Spec - Raw Sound 4K", Matteo Torrisi Officina Del Pilota) shows "Creative Commons Attribution license (reuse allowed)". A1 is allowed; A2 and A3 are not confirmed and are excluded unless rechecked.

## 2026-12-30 — Engine start control — User decided
- One press (button or E) starts the engine automatically: it cranks until the engine fires (cranking stops once it runs, 3 s maximum), then runs. Pressing again switches it off.

## 2026-12-30 — Sound source A1 listening check — User decided
- Of five candidate clean spans of A1, the user heard only clips 1 and 2 (A1 0:01.5–0:13.5) as engine-only. Spans 3–5 (49.5–52.5 s, 130.5–134.5 s, 147.5–149.5 s) are excluded.
- User chose to continue with a demo from what we have: real R34 grains where covered, crisper labelled synthesis elsewhere; the user judges the demo, then decides further sourcing.

## 2026-12-30 — App extras D9 (G-VIS) — User approved
- Stand-in engine block (grey hatched box, "Engine model pending") until the 3D engine model lands: User approved.
- About/credits: "About" text button at the far right of the top bar, modal sheet with credits, trademark note, sound and software notices: User approved.
- Windows identity: "Vehicle Systems Simulator", VehicleSystemsSimulator.exe, piston-and-crank icon, portable unsigned zip with NOTICES.txt and README.txt: User approved.
- Amber "⚠ Behind real time" right of the rate selector, ≥ 1.0 s hold, never while paused: User approved.

## 2026-12-30 — Engine sound D8b demo — User decided
- D8b (A1 grains 2,000–4,500 rpm + crisper labelled synthesis + B1/B3/B6 one-shots at Full): "Good direction" — keep the sample-plus-synthesis approach and refine it.
- D8-7: search for more free, engine-only RB26 recordings (CC0 or CC BY), above all idle, 5,000–8,000 rpm, limiter and starter.

## 2026-12-30 — Engine visual details 4 (R20 A-M1/A-L2) — User decided
- Translucent: keep the approved mockup behaviour. Selecting the engine turns the Translucent toggle ON (shown pressed); T toggles the body opaque/see-through; going back to the car (Home/Esc) clears it. Supersedes the lead ruling "engine selection does not set the Translucent toggle".
- Inspector: the rest of the body is drawn see-through at 16 %.
- Schematic: after it turns itself off, it stays off; the user turns it back on.

## 2026-12-30 — Lead rulings (no new visible behaviour)
- R19 M-1: every view that shows the engine bay through or without the body (engine selected, Translucent, Section cutting the body, Hood open) is gated on G-BAY (bay liner, hinge). I2-4a ships no bay-revealing view before G-BAY.
- R19 L-6: the studio light must match the approved D2 look; the I2 renders at G-VIS/G-ENG are compared side by side with D2 screenshots for the user.
- R21 H1: real-time sound uses a causal scheme (next EVO predicted from current speed, corrected at the next StepRecord); no added audio delay beyond the D7b seam's budget.
- R21 M2: design/sound/check/ is git-ignored; check clips are not deliverables.

## 2026-12-30 — RB26 recording R1 licence — User checked
- R1 (YouTube oZL2RAcG2p4, "Nissan skyline GT-R R34" by Chr BMW): the user saw "Creative Commons Attribution license (reuse allowed)" on the page. Allowed under D8-1 with credit.
- The user reports the engine is off until 1:02, then on only briefly. Only the span after 1:02 is of use (start, short idle); it still needs the music/voice scan and the user's listening check.

## 2026-12-30 — RB26 engine blocking (ART2) — User approved direction
- The grey blocking-in (ENG-001-ART2, renders art/review/ENG-001_rb26_blocking_*_700.png) is approved as the direction. The user asks for the final model to be "as detailed as possible".
- Model both the coil packs with their cover plate and the charge pipe from the turbos to the intake, as on the real engine.
- The final renders still go to the user at G-ENG.

## 2026-12-30 — Engine sound D8c levels — User approved
- D8c effect levels, relative to engine RMS: blow-off peak +6 dB at full boost, whistle RMS −12 dB at full boost, pops peak +6 ±4 dB. The user judged them "about right" against D8b's louder effects.

## 2026-12-30 — Engine bay (G-BAY, task M5) — User approved
- Hood-open render (D5 in-car camera, hood at 58°): the inner aprons, suspension towers and lower firewall are in body paint, as on the real R34. The wheel tubs, undertray and radiator support are trim black. User approved.
- Radiator and piping detail come with the final engine.

## 2026-12-30 — Engine visual details 5 (R22) — User decided
- With the engine selected and Translucent turned off by T, turning on the six-cylinder Section keeps the body opaque. The user's T choice wins; press T to see through. (D6h designer detail 9.)
- Schematic follows the visibility rule everywhere: when the body is opaque and the engine cannot be seen, Schematic turns off and greys out.
- Stall while running: "Engine stalled. Press E to start."; one press restarts. User approved (D6h detail 11).

## 2026-12-30 — Lead rulings recorded for citation (R22 A-P1)
- Engine start timeout (vss-build Q1): K_fire = 50 ticks as app config start_fire_confirm_ticks. If the engine has not fired after 3 s of cranking, ignition goes off and the status shows "Engine did not start (3 s cranking limit)"; the next press retries. The start sequencer lives in godot_ext.
- V16 rulings (small adjustments inside the approved design):
  - Ease curve smoothstep p(u) = 3u² − 2u³ for the 600 ms selection flight and the 400 ms hood swing (wall time). Under reduced motion: a cut or a snap.
  - Slow-motion hint hysteresis: on above 45° per frame; off below 40° per frame, after it has shown for at least 0.5 s.
  - Backspace while the accelerator has focus is consumed and does nothing.
  - Hook 13 gains (iii-b) view, highlight material and colour, and (xii) settings with set_reduced_motion. Border style is checked on hook-19 frames.

## 2026-12-30 — Detailed RB26 (M6) — User decided
- The realistic mode uses the real R34 engine colours: red crackle cam covers, red upper and black lower timing covers, a silver cast plenum and runners, black pulleys, belt and hoses, and aluminium heat shields. Still one material per node, with new nodes where needed. The Schematic mode is unchanged. This supersedes the neutral engine palette for realistic mode.
- Spend the remaining detail budget before G-ENG: hose clamps, fasteners, vacuum lines, ignition harness, sensors and connectors, pulley grooves, cast fillets. The budget stays ≤ 150k LOD0 and ≤ 40k LOD1.
- Visual Q4 is settled from cited photos: intake on the car's right, turbos on the left.

## 2026-12-30 — Local user paths in the repository — User decided
- Scrub going forward. From the next commit, committed text uses neutral paths (repo-relative, or `<scratch>/…`, `<home>/…`). Images carry no text metadata.
- An automatic check refuses staged files that contain the local user path.
- Existing history is not rewritten. Sealed run evidence whose hashes depend on the old text stays as committed.

## 2026-12-30 — Final RB26 engine look (G-ENG, ART2b) — User approved
- The detailed RB26 in real R34 colours is approved for the app. Evidence: art/review/ENG-001_rb26_detail_{stand,intake,internals,lod1}_700.png and ENG-001_rb26_in_bay_hood_open.png (manifests ENG-001-ART2b, ENG-001-ART3).
- The geometry review (R32) runs separately; a bug fix there does not need new approval unless the look changes.

## 2026-12-31: RB26 valve-train geometry follows published sources (user decision)
- Context: E8e research found published values that differ from the approved ART2b/ART4 geometry. DSPORT "CDS TECH: 34DD for RB26" (2025) gives a 46° included valve angle; DSPORT "RB26 Cylinder Head and Valvetrain Survival Guide: Part 1" (2022) gives a 32.0 mm OEM cam base circle. The model has 31.5° (ESTIMATED, circular: data took it from the art) and a 48–52 mm base circle (ART4).
- Question asked: should the engine follow the published values? The difference shows only in the internals view and cutaways, plus a lobe-to-bucket display gap of up to about 1.3 mm, because the data lift law is simplified.
- User answer: "Follow sources (Recommended)".
- Consequences:
  - data rev .10: valve_inclination 23°/side, sourced (secondary, DSPORT; flag single publisher);
  - cam base radius 16 mm;
  - the art moves the valves and slims the cams;
  - the V-17 lobe-gap check is relaxed to the computed display gap;
  - the user re-approves the internals render before G-ENG is re-issued.

## 2026-12-31: RB26 internals with the published valve-train geometry (ART5): user approved
- Presented: the art/review/ENG-001_rb26_detail_internals_700.png (ART5) render, next to the earlier approved ART2b internals. Changes: valves at 46° included (23°/side), cams on a 32 mm base circle, slimmer and farther apart, 31 mm buckets, a timing cover about 10 mm wider each side. Outside look and bay unchanged.
- User answer: "Approve (Recommended)".
- ART5b (lobe made maximal; nose 0.04 mm fuller, invisible at render scale) is covered by this approval as a bug fix inside the approved design. G-ENG stands for ART5b, subject to the art correctness review (R39).
