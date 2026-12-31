# ENG-001-D | Interface design: whole car, engine and cylinder cutaway

- Owner: product_designer (session vss-design). **Revision 2026-12-31.16 (D6k).** Supersedes rev .15 (D6j, review R33: **PASS**, nits; G-D6 open), rev .14 (D6i, review R28: CHANGES REQUIRED, 4 LOW, 7 nits), rev .13 (D6h, review R22: CHANGES REQUIRED, 1 MEDIUM, 2 LOW, nits), rev .12 (D6g, review R20: CHANGES REQUIRED, 1 MEDIUM, 3 LOW), rev .11 (D6f, review R18: CHANGES REQUIRED, lows), rev .10 (D6e, review R16: CHANGES REQUIRED, lows), rev .9 (D6d, review R4f: CHANGES REQUIRED), rev .8 (D6c, not reviewed; replaced by D6d), rev .7 (D6b, passed R4e), rev .6 (D6, review R4d: CHANGES REQUIRED) and rev .5 (D4b, passed R4c). Bound to contract **C2.29**; the adapter rules are those of C2.16 (§3.1, §3.2 including "Adapter rules" and "Adapter rules, continued").
- Status: the D2 layout, camera behaviour and control scheme were **user approved on 2026-12-29**, with Bayside Blue paint (project/DECISIONS.md). The code-built stand-in car is not the approved look; the cleaned R34 model gets its own approval. D3 makes only the engineering and accessibility fixes from review R4 (D-a…D-d) and keeps the approved look.
- Mockup: `design/mockup/index.html`. A single static file with no build step and no network at runtime. It uses three.js r147 vendored in `design/mockup/vendor/` (MIT; version, source URLs and SHA-256 in `vendor/VENDOR.md`). Open it in a current browser with WebGL. The motion is a mockup animation, not the simulation.
- Out of scope here: the final 3D car and engine assets (technical_artist, separate approval), the wheel inspection layout (M2), and sound, which is specified separately in design/ENG-001_sound.md (D7, rev 2026-12-30.1, **rejected by the user** 2026-12-30; replaced by the recorded-sample method D8, design/ENG-001_sound_samples.md).

## 0. Changes in rev 16 (D6k: review R33 nits; ADR rev 14.1 R31-N4)

| Item | Change |
|---|---|
| R33 N1 | The joined-message example is Esc from a cylinder. A re-selection at the same level is not a selection change, so it does not repeat the cut name (§3.1). |
| R33 N2 | A hood reversal takes as long as the swing had run (§3.1). |
| R33 N5 | The bay-click line in the mockup is l.513 (§9). |
| R33 N11 | The stand-in's Schematic tooltip is pointed to (§3.1). |
| R31-N4 | The F3 debug overlay is exempt from text scaling, and the 200 % overlap check excludes it (§1, §6). |

## 0.15 Changes in rev 15 (D6j: review R28; review R27 B-L2 and A-N6; D9 approved)

| Item | Change |
|---|---|
| R28-L1 | The parts-list Engine button is dropped from the "up to the engine" paths. The parts toolbar is on the car screen only, as in the mockup (§3.1, §9). |
| R28-L3 | The greyed Schematic tooltip depends on the state (§3.1). When one transition produces several status messages, they are joined in a fixed order (§3.1). |
| R28 N1 | **Every** selection of the engine sets Translucent, including re-selecting it while it is selected (§3.1). |
| R28 N2 | "Whole car" is a mockup-bar control only, not part of the app (§3.1, §9). |
| R28 N3 | With the engine selected and Translucent off, only Hood open exposes the engine (§3.1). |
| R28 N4 | The exact paused rule for status messages, and "Cranking…" after it is replaced (§3.6). |
| R28 N6, N7 | §8 numbering is in order. The overrun figure cites engineering spec rev 10 (§3.6). |
| Hood reversal (lead, R28) | Reversing Hood open mid-swing is stated here too (§3.1), not only in engine_visual §1.1. |
| R27 B-L2; D9 approved (DECISIONS "App extras D9 (G-VIS)") | The About button (§2, §4) and the behind-real-time warning (§2, §3.5) are in the layout. Amber is used by exactly two warnings: the rev limiter and behind real time (§3.5). |
| R27 A-N6 | The breadcrumb label is "Cylinder 1", as in the approved mockup (§2). |

## 0.14 Changes in rev 14 (D6i: review R22 part A; user decision 2026-12-30 "Engine visual details 5")

| Item | Change |
|---|---|
| R22 A-M1 | Translucent matches the mockup on every path (§3.1). Every way **up to the engine** (Esc or Backspace from a cylinder, the Engine breadcrumb, pad B; the parts-list Engine button was listed here in error and is dropped in rev 15) re-selects the engine, so it turns Translucent on again, with the message if it was off. Every way **back to the car** (Home, ⌂, the mini-view, the Vehicle breadcrumb, the Whole car button (mockup only, rev 15), pad View, and Esc, Backspace or pad B with the engine, Body or nothing selected) turns it off. |
| R22 A-L1 (user decided) | Schematic follows the visibility rule everywhere: with the body opaque and the engine hidden, it turns off and greys out. That includes the engine selected with Translucent off (§3.1). |
| R22 A-L2 | engine_visual states the 16 % body as "while Translucent is on" and adds a row for Translucent off. |
| User decided ("Engine visual details 5") | T wins over the six-bore Section (detail 9). The stall message is approved (detail 11). |
| R22 nits | Overrun floor 889 rpm (§3.6). How long the start strings stay, and the Engine button label (§3.6). Reversing the hood mid-swing (engine_visual §1.1). The frame on which the hint turns off (engine_visual §3). Restart by any start input (§3.6). The mockup's uncut roof and pillar (engine_visual §5). |
| R22 A-P1 | The V16 rulings and the start-timeout ruling cite DECISIONS "Lead rulings recorded for citation". |

## 0.13 Changes in rev 13 (D6h: review R20 part A; review R19 L-5 and M-1; user decision 2026-12-30 "Engine visual details 4")

| Item | Change |
|---|---|
| R20 A-M1 (user decided) | **Translucent follows the approved mockup again.** Selecting the engine turns the Translucent toggle on (shown pressed); T toggles the body opaque or see-through; going back to the car (Home, or Esc from the engine) clears it (§3.1). This reverses the rev 12 lead ruling. The mockup already behaves this way, so mockup and document agree again (§9). |
| R20 A-L2 (user decided) | In the cylinder inspector the rest of the body is drawn see-through at 16 % (§3.1). |
| R20 item 3 (user decided) | Schematic stays off after it turns itself off; the user turns it back on (already in §3.1; now a user decision). |
| R20 A-L1 | The body cut is a fixed half of the car, as in the mockup (engine_visual §5). |
| R20 A-L3 | The turbo-wheel integral is signed; resume may step it back (engine_visual §2, ADR rev 12 §5.4). |
| R20 N1 / V16 ruling (DECISIONS "Lead rulings recorded for citation") | Backspace with the accelerator focused does nothing (§4). |
| V16 rulings (DECISIONS "Lead rulings recorded for citation") | Flights and the hood swing use the smoothstep curve (§5); the "too fast to follow" hint has hysteresis and a minimum time on screen (engine_visual §3). |
| R19 L-5 | Engine start strings, the timeout outcome and stall while running (§3.6). |
| R19 M-1 (lead ruling) | Every view that shows the engine bay through or without the body is gated on G-BAY (§3.1). |
| R20 N2 | §3.1 and §3.4 "aria-disabled" cross-reference ADR §9 (viii). |

## 0.12 Changes in rev 12 (D6g: review R18 part B; no visible change)

| Item | Change |
|---|---|
| R18 B-L1 | §8 lists "Section with nothing selected cuts the body" (an R4f nit, not a user decision) and its consequence that Schematic is then available. |
| R18 B-L2 | §8 lead line updated: it no longer says every visible behaviour was decided by the user. |
| R18 B-L3 | engine_visual §5 gets a row for Section cutting the body, and the inspector row keeps the six-cylinder cut visible (engine_visual rev .8). |
| R18 ambiguity (lead ruling) | Selecting the engine does **not** set the Translucent toggle. The body is see-through only while the engine (or a cylinder) is selected (§3.1). **Reversed in rev 13** by the user's decision ("Engine visual details 4"). |
| R18 A-M2 | The turbo-wheel sampling and integration rule is defined in engine_visual §2. |
| R18 nits | Bound to C2.28; D7 marked rejected; turning Schematic back on is stated (§3.1). |

## 0.11 Changes in rev 11 (D6f: review R16; user decision 2026-12-30, "Engine visual details 3", R16 item)

| Item | Change |
|---|---|
| R16 L1 (user decided) | If Schematic is on and the engine stops being visible, Schematic **turns off and greys out** (§3.1). Rev 10's "stays on and enabled" is removed. §8 now lists every visible detail that came from the designer rather than from a user decision. |
| R16 L2 | §6 item 6 covers both unavailable looks, hatched and greyed. |
| R16 L3 | The greyed look gets a non-colour cue: a **dashed** control border instead of the solid one (§2 tokens unchanged; §3.4). |

## 0.10 Changes in rev 10 (D6e: review R4f; user decision 2026-12-30 "Engine visual details 3")

| Item | Change |
|---|---|
| R4f M1 (user decided) | The inspector case is now a user decision (DECISIONS "Engine visual details 3"): with a cylinder selected, the six-cylinder cut stays behind the inspector, with that bore outlined in accent (§3.1). §8 no longer claims it was accepted earlier. |
| User decided | Schematic is also available while Section cuts the body with the car selected, since the cut exposes the engine (§3.1). |
| R4f L1 | §3.4 now separates **greyed** (available in the app, but not in the current state) from **hatched** (not in this milestone). |
| R4f L2 | "or pressing its key" removed: Schematic has no keyboard shortcut (§3.1). |
| R4f nits | §0.8 reference corrected to §4; Esc chain worded as "cylinder → engine (showing the six-bore cut when Section is on) → car"; Section with nothing selected cuts the body (§3.1). |

## 0.9 Changes in rev 9 (D6d: user decision 2026-12-30 on Hood open)

| Item | Change |
|---|---|
| Hood open (user decided) | **Hood open is always available**, with any selection. Only Schematic is greyed out until the engine is visible (§3.1). This replaces rev 8's rule, which greyed out both. |

## 0.8 Changes in rev 8 (D6c: review R4e; user decision 2026-12-30 "Engine visual details 2")

| Item | Change |
|---|---|
| R4e N1 (user decided) | Section stays on across a selection change and follows it; the status line names the cut. The inspector case is now stated: a selected cylinder keeps the six-bore cut (§3.1). |
| R4e N2 (user decided) | Hood open and Schematic are available only while the engine is visible; otherwise greyed out with a tooltip (§3.1). This replaces rev 7's "available with any selection". |
| R4e Esc (user decided) | Esc goes back one level: single cylinder → engine (showing the six-bore cut when Section is on) → car (§4). Unchanged in the mockup, which already does this. |
| R4e nits | §8 lead line rewritten; §9 gains the D6b and D6c entries. |
| Mockup | No change. It has no Hood open or Schematic button, and its Section button still only cuts the body (I2 engine-model work). |

## 0.7 Changes in rev 7 (D6b: review R4d; user decision 2026-12-30 "Engine visual details")

| Item | Change |
|---|---|
| R4d M1 (user decided) | **Section is context-aware** (§3.1). With the car or Body selected, it cuts the body at the centreline, as approved in D2. With the engine selected, it shows the six-bore cut (engine_visual §1.3) and the body see-through at 16 %, not hidden. Translucent stays a separate option. The layout shows the engine view options (§2). |
| R4d L3 | Bound to contract C2.24 (header). §8 lead line updated. The sound document now exists (D7, design/ENG-001_sound.md). |
| Mockup | Comment label of the R4c L1 self-test aligned with §9 check 11. No behaviour change. The mockup's Section button still only cuts the body: the six-bore cut is engine-model work for I2 (technical_artist). |

## 0.6 Changes in rev 6 (D6: R4c lows; no visible change)

| Item | Change |
|---|---|
| R4c L1 | At focus loss, a pointer drag in progress is ended **before** focus_lost: its analog 0 is submitted first. Before, the 0 came after the implied release_all and re-armed the analog source, so a pad trigger held through the focus loss drove the pedal again. Mockup fixed; new self-test 11 (§4.1, §9). |
| R4c L2 | §8 handoff cites C2.10, C2.13, C2.14 and C2.16. §4.1 test seam lists i1–i6. |
| R4c L3 | The 0.02 rest dead zone may be tight for worn triggers. It stays 0.02 and is confirmed on real hardware in I2 (§7). |
| C2.18 | Any UI that sets the dyno sends `dyno_mode` before `dyno_setpoint` (§4.1). |

## 0.4 Changes in rev 4 (D4 and D4b, recheck R4b; no visible change)

| Item | Change |
|---|---|
| R4b D-e | Right after focus_lost, the adapter submits key-up for every key it believes held, and ends a pointer drag. A key still held on return stays off until pressed again. After device_disconnected the D4 file submitted analog 0; D4b withdraws that (C2.16 row below). |
| R4b D-f | RT is compared with the last value submitted, not the last value polled. An exact 0 is submitted inside the rest dead zone (§4.1). |
| R4b D-low-1 | §4.1 rebound to C2.13. In a release tick, only pedal-source commands are discarded. |
| C2.14 (c–e) | §4.1 declares ε = 0.001 and the 0.02 rest dead zone, states that echo key-downs are never submitted (the mockup already skipped them), and names hook 15 as the test seam for V-03 g and i1–i5. |
| Self-tests | Two new checks (9, 10), each shown to fail with its fix reverted. Now 11 of 11. |
| D4b, contract C2.16 | After device_disconnected, no analog value is submitted; only the last-submitted value is reset. A trigger held through reconnection stays off until it drops below 0.05. Validation's control(k) is dead-zoned. Self-test 10 extended. |

## 0a. Changes in rev 3 (D3, review R4)

| Item | Change |
|---|---|
| R4 D-a | The adapter never samples a held flag per frame. Every key-down, key-up and analog change is submitted as a command stamped for the next tick to run, in arrival order. The mockup now queues commands and computes the pedal per tick with the contract algorithm (edge latch, peak hold, release_all, re-arm), so a press and release inside one frame still gives p > 0 for one tick (self-test 4). See §4.1. |
| R4 D-b | Rebound to C2.10. focus_lost and device_disconnected are emitted once per occurrence: blur and visibilitychange are de-duplicated, and pad disconnect comes only from the browser's disconnect event, not also from polling. The adapter sends no release_all of its own (the core implies it). Δ persists across pause (only θ*_base and n reset). "Next valve event" is advance_until_angle (θ* := target, θ*_base := θ*, n := 0, Δ kept). Stopped crank refuses a step; over 10 s of simulated time the step is "not reached". Fresh-press rule stated in §4.1. |
| R4 D-c | The Boost readout tooltip and this document say Boost comes from the **first-order p_b lag model** (engineering §4.2), not a compressor map. Self-test check 9 is worded as a literal comparison of constants, not a computed check. |
| R4 D-d | Text size control cycles 100 / 150 / 200 %. Every UI font size scales, and the top bar wraps instead of overflowing. The hint moves below the part toolbar at ≥ 150 % (layout at 100 % unchanged). Control borders use a new token `ctl` #6B7178 (3.3:1 on panel); `line` #2F3337 stays only for dividers. Error red: #E5484D only for large text, icons and borders; small error text uses `error-text` #FF7B7E (6.5:1). Labels on hatched controls sit on a solid panel-coloured backing (5.9:1). Space now pauses while the accelerator slider has focus. |
| User decision | Stand-in paint set to a Bayside Blue approximation (#1D4FB8 base, reduced studio reflection so it does not wash out). |

## 0b. Changes in rev 2 (D2)

| Item | Change |
|---|---|
| User verdict on rev 1 | "Good ideas, but much closer to the real vehicle; side-only view not acceptable; 360° rotation by mouse drag." The car view is now an interactive 3D scene: unlimited 360° azimuth by drag, wheel zoom to the pointer, keyboard orbit, starting three-quarter front. |
| Car | Original stand-in model built in code at the published BNR34 dimensions: 4,600 × 1,780 × 1,360 mm, wheelbase 2,665 mm, tracks 1,480/1,490 mm, 245/40ZR18 (Ø 653 mm). R34 cues: wedge nose, upright greenhouse, flared arches, four round taillights, rear wing. PBR clear-coat paint, tinted glass, soft studio (image-based room light, key light, contact shadow). It is **not** a manufacturer model and uses no Nissan artwork. |
| glTF swap | "Load glTF…" (file picker) replaces the stand-in with a .glb or .gltf from `art/`. The model is scaled to 4,600 mm, its long axis is turned to the car axis and it is placed on the floor. Over a local web server, `index.html?model=../../art/<file>.glb` loads it directly; browsers block that path load from `file://`. For the user's two CC BY candidates: open each with the picker and compare them; credit them per the art/ record. |
| Cutaway | BNR34 valve events (IVO 357°, IVC 597°, EVO 121°, EVC 357°, from the Tomei BNR34 row, CL 117°/121°), spark marker 700° (20° BTDC), idle 950 rpm, per engineering spec rev 2 and contract C2.5 (Q3/Q6). |
| R1 M3 | Release semantics follow contract C2.3 §3.2 (see §4.1). |
| R1 M7 | "Boost" (bar, gauge, after intercooler) and "Manifold" (kPa abs, plenum after the throttles) are separate readouts, each with a tooltip. Boost no longer shows the manifold vacuum as a negative boost. |
| R1 M8 | No camera function on any sim input: triggers never zoom. Zoom on the pad is LB + right stick. Y = inspector only; return to vehicle = View button. |
| R1 L8 | "Cycle complete" appears only after a computed check: all 6 pistons, 12 valve lifts and the cam angle are compared with the paused start. It reports the maximum difference and never appears after a step that is not a whole number of cycles. |
| R1 L9 | The accelerator is a focusable slider: ↑/→ +5 %, ↓/← −5 %, PgUp/PgDn ±25 %, Home or Esc 0 %, End 100 %. Leaving focus returns it to 0. |
| R1 L10 | Hatch stripes are now #717782 on #1E2124, a contrast of 3.5:1 (was #2F3337, about 1.3:1). |
| R1 L11 | Arrow keys orbit only while the 3D view has focus. On the focused accelerator they move the pedal. Nowhere else do they do anything, so the same key never has two meanings. |

## 1. Visual identity (user approved 2026-12-29; rev 3 adds accessibility tokens only)

| Token | Value | Use |
|---|---|---|
| `bg` | #16181B graphite | window background |
| `viewport` | radial #2E3136 → #16181B | soft studio backdrop behind the car |
| `panel` | #1E2124 | top bar, bottom bar, inspector |
| `line` | #2F3337 | 1 px dividers only. Never a control's only boundary (1.3:1). |
| `ctl` | #6B7178 (3.3:1 on panel, 3.6:1 on bg) | borders of buttons, segmented controls, pedals, part chips, mini-view (rev 3, R4 D-d) |
| `text` | #ECE9E2 off-white | primary text, values (13.3:1) |
| `text-muted` | #9A9C9F | labels, units, secondary text (5.9:1) |
| `accent` | #5AB0FF | **selection and focus only** |
| `warn` | #E8A23A amber | **actual warnings only** (rev limiter active, sim behind real time) |
| `error` | #E5484D (4.1:1 on panel) | **faults only**, and only for large text (≥ 24 px, or ≥ 18.7 px bold), icons and borders |
| `error-text` | #FF7B7E (6.5:1 on panel) | small fault text |
| `hatch` | 45° stripes #717782 (3.6:1 on panel) | unavailable controls (a shape cue, not only colour). Their labels sit on a solid `panel` backing, so the label reads at 5.9:1 whatever the stripes do. |

- **Stand-in car paint**: Bayside Blue approximation (user choice, 2026-12-29). The base is #1D4FB8 clear-coat with reduced studio reflection, so it reads as a mid blue rather than washing out. It is a placeholder for the stand-in; the cleaned R34 model gets its own approval.
- Type: system UI face (Segoe UI Variable). 13 px labels, 15 px body, 22 px primary readouts, tabular numbers with fixed decimals.
- **Text size 100 / 150 / 200 %** (rev 3): every UI font size scales. **Exception** (rev 16; ADR rev 14.1 §9 (xiii), R31-N4): the F3 debug overlay is a developer tool. It is not text-scaled and not translated, and V-23's overlap checks at 150 and 200 % exclude its region. The top bar and bottom bar wrap instead of overflowing. At ≥ 150 % the viewport hint moves below the part toolbar. The cutaway drawing scales with the viewport, not with text size.
- Units always shown. Sourced specs carry a source chip. Provisional or estimated data carries a dashed chip with text.
- No decorative gauges, no glow. Illustrative elements say "illustrative".

## 2. Window layout (1920×1080 reference)

```
┌──────────────────────────────────────────────────────────────────────────────┐
│ [Vehicle ▾ BNR34 V·spec II]  Vehicle › Engine › Cylinder 1  [Translucent][Section][Hood][Schematic]… [⌂] [About] │ ≥ 48 px, wraps
├──────────────────────────────────────────────────────────────┬───────────────┤
│ [Body][Engine][Wheels·M2][Brakes·M2]                         │ INSPECTOR     │
│                 3D VIEWPORT — drag to orbit 360°              │ (320 px, I)   │
│  ┌──────┐                                                    │               │
│  │orient│                               model / licence note │               │
├──────────────────────────────────────────────────────────────┴───────────────┤
│ [BRAKE] [Engine ⏻] RPM 950  Torque 0 N·m  Boost 0.00 bar  Manifold 26 kPa abs  N  0 km/h │
│ (M2)    [❚❚] [Step ▸][10°▾] [◂ Back·later] [1× ¼ 1/10 1/100 1/1000] ⚠ Behind real time [Replay·later] [ACCEL] │
└──────────────────────────────────────────────────────────────────────────────┘
```

Annotations (the numbers match the mockup's "Annotations" toggle): 1 vehicle selector · 2 breadcrumb (camera only) · 3 view options · 4 return to vehicle · 5 orientation mini-view · 6 inspector · 7 brake (unavailable, M2) · 8 readouts · 9 transport · 10 accelerator · 11 selectable parts. Added from D9 (user approved, DECISIONS "App extras D9 (G-VIS)"; design/ENG-001_ui_extras.md): the **About** button at the far right of the top bar, after ⌂ (it wraps with the top bar at 150 and 200 %), and the **behind-real-time warning** directly right of the rate selector, in reserved space (ui_extras §4).

- **Readouts (M7, R4 D-c)**:
  - **Boost** is in bar gauge, after the intercooler. In the app it comes from the **first-order p_b lag model** (engineering §4.2: a lag toward a mass-flow-dependent target, not a compressor map, and not mass-conserving). The tooltip says so. It is labelled as modelled, not measured.
  - **Manifold** is in kPa absolute: plenum pressure after the throttles, from the plenum ODE.
  - The mockup's values for both are an animation.

## 3. Screens and states

### 3.1 Whole car (default start)
- Three-quarter front view (azimuth 36°, elevation 11°), car centred, studio light, contact shadow. Idle at 950 rpm, accelerator 0.
- Hovering the engine bay outlines the engine in `text-muted`. Clicking it selects the engine: accent outline, and the camera flies to the bay in 600 ms. **Translucent (user decided 2026-12-30, "Engine visual details 4"; the approved mockup behaviour):** selecting the engine turns the Translucent toggle **on**, shown pressed, and the body fades to 16 %. If Translucent was off, the status line says "Body made translucent to show the engine (T to toggle)"; if it was already on, nothing changes and no message is shown. **Every** selection of the engine does this (rev 15, R28 N1): a click on the bay, the Engine breadcrumb, and re-selecting the engine while it is already selected (a second click on the bay, or the current Engine breadcrumb at engine level), as the mockup's `select('engine')` does. Going deeper to a cylinder keeps Translucent as it is.
  - **Up to the engine** re-selects the engine, as the mockup's `goEngine()` → `select('engine')` does. That covers Esc or Backspace from a cylinder, the "Engine" breadcrumb, and pad B from a cylinder. (The parts toolbar exists only on the car screen, as in the mockup, so it offers no path from a cylinder; rev 15, R28-L1.) So Translucent turns **on** again, with the status message, if the user had turned it off with T in the inspector.
  - **Back to the car** turns Translucent **off**, even if the user had turned it on before. This is the mockup's `goVehicle()`. It covers Home, the ⌂ button, the orientation mini-view, the "Vehicle" breadcrumb and pad View. (The mockup's "Whole car" button belongs to its mockup bar, which is not part of the app; rev 15, R28 N2.) It also covers Esc, Backspace or pad B when the engine, Body or nothing is selected (from Body or nothing selected, Esc also flies home).
  - Clicking elsewhere on the car selects Body (dimensions and assumptions), and clicking empty space clears the selection. Neither changes Translucent.
- **Inspector body** (user decided 2026-12-30, "Engine visual details 4"): with a cylinder selected, the rest of the body is drawn see-through at 16 % while Translucent is on, which it is on arriving from the engine.
- **G-BAY gate** (lead ruling on R19 M-1, 2026-12-30): every view that shows the engine bay through or without the body (engine selected, Translucent, Section cutting the body, Hood open) is gated on G-BAY: the bay liner and hood hinge (engine_visual §1.1). No I2 freeze ships one of these views before G-BAY passes.
- Double-click or Enter on the engine opens the cylinder cutaway.
- Translucent (T, or the Translucent button) toggles the body between opaque and 16 % with any selection, including the engine and a cylinder: there T makes the body opaque and T again makes it see-through, and the button's pressed state always shows the toggle. Apart from T and the button, only the two selection rules above change it (engine selected → on; back to the car → off). With the engine or a cylinder selected and Translucent off, the engine shows only where Hood open exposes it: the six-bore Section does not cut the body (rev 15, R28 N3).
- **Section is context-aware** (user decided 2026-12-30). With the car or Body selected, or nothing selected, it cuts the body at the centreline (D2). With the engine selected, it shows the six-bore cut and draws the body at the Translucent level, never hidden: see-through at 16 % with Translucent on, which selecting the engine sets; opaque only if the user has turned Translucent off with T. When the selection changes, Section stays on and follows it (user decided 2026-12-30, "Engine visual details 2"); the status line names the current cut. A re-selection at the same level (a second click on the bay at engine level) is not a selection change and does not repeat the cut name (rev 16, R33 N1) ("Section: body at centreline" or "Section: six cylinders"). **Inspector case** (user decided 2026-12-30, "Engine visual details 3"): with a single cylinder selected, the six-cylinder cut stays visible behind the inspector, with the selected bore outlined in accent; the status line stays "Section: six cylinders". Translucent is a separate toggle and combines with either.
- Engine view options (engine_visual §6): Hood open (400 ms swing, snaps under reduced motion) and Schematic. **Reversing Hood open mid-swing** (engine_visual §1.1, R22 A-N4): the swing restarts from the hood's current angle in the new direction, with no jump. The current progress p is mapped back to its u on the smoothstep curve, and the swing continues from there to the other end, so the reversed swing takes as long as the swing had already run: a reversal after u·400 ms takes u·400 ms, by the curve's symmetry (rev 16, R33 N2). They sit in the view options next to Translucent and Section. **Hood open is always available**, with any selection (user decided 2026-12-30, D6d). **Schematic is available only while the engine is visible** (user decided 2026-12-30, "Engine visual details 2"; applied everywhere by "Engine visual details 5"). The engine is visible when Translucent is on, Hood open is on, or Section is on while it cuts the body (car, Body or nothing selected), since the cut then exposes the engine (user decided 2026-12-30, "Engine visual details 3"). Selecting the engine or a cylinder makes it visible only through the Translucent toggle it turns on. With Translucent turned off by T, Hood shut and no body cut, the engine is hidden behind the opaque body, and Schematic turns off and greys out ("Engine visual details 5"). This applies also with the six-bore Section, which does not cut the body. Otherwise Schematic is greyed out (§3.4: `text-muted`, `aria-disabled="true"` in the mockup, which is `BaseButton.disabled` plus the `greyed` theme variation in the app, ADR §9 (viii); still focusable, no hatch) with a tooltip that depends on the state (rev 15, R28-L3): with the car, Body or nothing selected, "Select the engine, open the hood, or turn on Translucent or Section to use Schematic."; with the engine or a cylinder selected (Translucent off, Hood shut), "Open the hood or turn on Translucent (T) to use Schematic." While the D9 stand-in engine is shown, both are replaced by "Schematic arrives with the engine model." and Schematic stays greyed (design/ENG-001_ui_extras.md §1; R33 N11) Activating it while greyed changes nothing and shows the tooltip text in the status line. Schematic has no keyboard shortcut (none is assigned; L11). If Schematic is on and the engine stops being visible (for example the selection moves to the car with Hood open, Translucent and Section all off), Schematic turns off and greys out (user decided 2026-12-30, DECISIONS "Engine visual details 3"); the status line says "Schematic off: engine not visible". It does not come back on by itself (user decided 2026-12-30, "Engine visual details 4"): when the engine is visible again, Schematic is available but off, and the user turns it back on with one activation (click, Enter or Space). Schematic changes only the engine's materials.
- **Several status messages in one transition** (rev 15, R28-L3). A single user action can produce more than one of these messages: the Section cut name, the Translucent message, "Schematic off: engine not visible", and the Schematic tooltip text. The status line then shows them **joined with " · "**, in this order: Section cut name, then Translucent, then Schematic. For example, Esc from a cylinder (going up to the engine) with Section on and Translucent off shows "Section: six cylinders · Body made translucent to show the engine (T to toggle)". A second click on the bay at engine level with Translucent off shows only the Translucent message (rev 16, R33 N1). Hook 13 `status_text` is the joined string. A message from a later action replaces the whole line.

### 3.2 Engine → cylinder cutaway
- Content: cams, one intake and one exhaust valve, pent-roof chamber, piston, rod, crank, hatched section faces, cycle dial and six-cylinder phase strip in firing order 1-5-3-6-2-4 (click or Enter on a row selects that cylinder).
- Kinematics: slider-crank with r = 36.85 mm and l = 121.5 mm. Lift is sin² over the event duration (provisional profile). Events are the BNR34 row (IVO 357°, IVC 597°, EVO 121°, EVC 357°), with spark at 700°.
- The inspector shows stroke, cycle angle, piston from TDC, both lifts, cam angle, rpm and manifold pressure.

### 3.3 Paused / stepping (contract C2.10 §3.1)
- Space pauses, also while the accelerator slider has focus. Mechanics freeze while the camera, selection and inspector keep working.
- **Pause**: θ* := core θ, θ*_base := θ*, n := 0. The step size Δ is **kept** across pause and resume, until a step of another size is chosen.
- **Step** (1°, 10°, 720°): if Δ changed, θ*_base := θ* and n := 0. Then n := n + 1 and θ* = θ*_base + n·Δ. The core runs the minimum whole ticks so that θ_core ≥ θ*. The display shows kinematics(θ*).
- **Next valve event** is `advance_until_angle(θ_target)`. θ_target is the next IVO, IVC, EVO, EVC or spark of the selected cylinder; afterwards θ* := θ_target, θ*_base := θ*, n := 0, and Δ is kept.
- **Stopped crank**: if ω ≤ 0, the step is refused with "Crank stopped — step refused", and nothing changes.
- **Not reached**: if θ* is not reached within 10 s of simulated time, the step stops with "Not reached", and θ* := core θ, θ*_base := core θ, n := 0.
- "Cycle complete" appears only after the computed check (L8).
- There is no step back in ENG-001; that control shows as unavailable ("use replay, later").

### 3.4 Unavailable controls
- Two looks, never mixed (R4f L1):
  - **Hatched**: not in this milestone (for example the wheel inspection, M2). Hatched at 3.6:1, with the label on a solid backing, a reason given and still focusable. Activating one shows the reason in the status line.
  - **Greyed**: available in the app, but not in the current state (for example Schematic while the engine is hidden, §3.1). Label in `text-muted`, a **dashed** 1 px border in `ctl` (3.3:1 on `panel`; dash 3 px, gap 2 px) in place of the solid border, so the state reads without colour (R16 L3); no hatch, `aria-disabled="true"` (mockup term; in the app `BaseButton.disabled` plus the `greyed` theme variation, ADR §9 (viii)), still focusable; its tooltip says what makes it available, and activating it shows that text in the status line.
- Controls the vehicle architecture never supports are absent, neither hatched nor greyed.

### 3.5 Warnings and faults
- Rev limiter: an amber label beside the readouts.
- Behind real time: the amber "⚠ Behind real time" warning right of the rate selector (D9, design/ENG-001_ui_extras.md §4; user approved). Both can show at once, in separate places.
- **Amber is used by exactly these two warnings**, and by nothing else (rev 15, R27 B-L2). Hook 13 (iv-c) `indicators.limiter` and `indicators.behind_realtime` report them.
- Core fault (`sim.fault`, ADR-001 rev 3 §5.1): a banner in `error-text` naming the reason (for example "Simulation stopped: plenum pressure below its floor"), with a Reset action. A large icon may use `error`.

### 3.6 Engine start and stop (user decision "Engine start control"; R19 L-5)
- One press of the Engine button or E starts the engine: it cranks until the engine fires, at most 3 s of **sim** time, then runs (user decided). Another press switches it off. The mechanism is the I2 plan's start sequencer (§5.1 there), which acts only through recorded ignition commands.
- Status-line strings, one per state (hook 13 `status_text`, `engine_control`). **How long they stay** (R22 A-N3): like every status message in the mockup, a string shows when its state is entered and clears 2.8 s of wall time later, or earlier if a newer message replaces it. **Paused rule** (the mockup's `status()`, rev 15, R28 N4): the 2.8 s timer runs in wall time while paused too. If it ends while the app is paused, the text is not cleared, and it then stays until the next message replaces it, even after resume. "Cranking…" is the exception: it stays for as long as the state is `cranking`. If another message replaces it during cranking, "Cranking…" does not come back; the next engine string shows when the state changes.
  - `cranking`: "Cranking…"
  - `running`: "Engine running"
  - `off`: "Engine off"
  - `did_not_start`: "Engine did not start (3 s cranking limit)". The starter is released (ignition off). The next press tries again from the beginning.
  - stalled while running: "Engine stalled. Press E to start." (state `off`)
- **Engine button label** (R22 A-N3; mockup `engBtn`): "Engine ⏻ On", pressed, while `cranking` or `running`; "Engine ⏻ Off", not pressed, while `off` or `did_not_start`. Its tooltip is "Engine on/off (E)".
- **Timeout outcome** (lead ruling, DECISIONS "Lead rulings recorded for citation"): after 3 s of cranking without firing, the state is `did_not_start` and ignition goes to 0. It does not keep cranking.
- **Stall while running** (designer detail, R19 L-5; the message was approved by the user, "Engine visual details 5"): while `running`, if the end-of-tick speed stays at or below the starter cut-out speed (`starter_cutout_rpm`, 400 rpm for BNR34) for 50 consecutive ticks (the same `start_fire_confirm_ticks` count that confirms a start), the sequencer submits ignition 0 for the next tick, the state becomes `off` and the status line shows the stall string. So one press restarts a stalled engine, as from off. Any start input restarts it: E, the Engine button or pad Menu. The string names E as the user approved it. The BNR34 never drops this low while running normally: the lowest running speed over the spec's overrun cases is 889 rpm (engineering spec rev 10 §4.4 sizing table, unchanged since rev 7; R22 A-N2, R28 N7). So only a real stall triggers it, and I2, which has no load path, can reach it only from a test state.
- The Engine button shows its toggle state (`pressed` while `cranking` or `running`). The strings use `text`, not amber or red: these are states, not warnings.

## 4. Controls

| Action | Keyboard | Pointer / touch | Gamepad |
|---|---|---|---|
| Accelerator | W hold (ramps to 100 % in 0.15 s, back in 0.10 s); on the focused slider ↑↓←→ PgUp PgDn Home End | press and drag on the pedal (proportional) | RT (analog) |
| Brake (M2) | S (shows the reason) | left pedal (unavailable) | LT (reserved, M2) |
| Engine on/off | E | Engine button | Menu |
| Pause / resume | Space (also on the slider) | ❚❚ button | X |
| Step / step increment | . / > | Step button / dropdown | RB / LB + RB |
| Playback rate | [ ] | segmented control | LB + D-pad ← → |
| Select / go deeper | Tab to a part, Enter; Enter again | click / double-click | A |
| Up one level: cylinder → engine (showing the six-bore cut when Section is on) → car (user decided 2026-12-30) | Backspace / Esc (not while the accelerator has focus: there Esc sets 0 % and Backspace does nothing: it is consumed, with no navigation and no pedal change) | breadcrumb | B |
| Return to vehicle | Home | ⌂ / mini-view | View |
| Orbit | arrows (3D view focused) | drag, unlimited 360° | right stick |
| Pan | Shift + arrows | right-drag, middle-drag or Shift + drag | left stick |
| Zoom | + / − | wheel, zooms to the point under the pointer | LB + right stick |
| Inspector | I | toggle | Y |
| Translucent | T | toggle | — |
| About | Tab to the About button, Enter or Space (no shortcut) | About button | — (D9 rev .2 §2: not reachable by pad) |

- No key or button has two meanings in the same focus context (L11). No sim input (W, RT, accelerator slider) ever moves the camera (M8).

### 4.1 Input path and release semantics (contract C2.16 §3.2, normative)
- **Adapter (R4 D-a)**:
  - Every key-down and key-up of W, and every analog change (pointer, slider, RT), is submitted as a command `{tick, channel, value}`, stamped for the next tick to run, in arrival order.
  - A held flag is never sampled once per frame, so a press and release inside one frame both reach the core.
  - Commands submitted while paused apply when the next tick runs.
- **Per tick (core)**:
  - Pedal p = max(analog applied, key ramp).
  - Edge latch: a press and release in the same tick keep the press for that tick.
  - Analog peak hold: the maximum value of the tick applies, and the last value applies from the next tick.
  - Auto-repeat is never a key-down edge, because the raw key state is tracked.
- **Events from the adapter (R4 D-b)**:
  - `focus_lost` is sent **once per occurrence**: blur and the window being hidden are de-duplicated.
  - `device_disconnected` is sent once, from the platform's disconnect event only (no second detection by polling).
  - The adapter sends **no release_all of its own**. The core treats both events as an implied release_all at their position in the tick.
  - **Right after `focus_lost`** (C2.13 a, R4b D-e), the adapter submits a key-up (`in.key_w` = false) for every key it believes held. Key releases are not delivered while the window is unfocused, so without this the core would keep a stale "down" and a fresh press on return would not be an edge. A pointer drag in progress is ended **before** focus_lost is sent (R4c L1): the adapter submits the drag's analog 0 first, then focus_lost, then the key-ups. A 0 submitted after the release would re-arm the analog source and let a pad trigger held through the focus loss drive the pedal again.
    - A key still physically held when focus returns stays off; its auto-repeat is never an edge. It works again after a fresh press.
  - **After `device_disconnected`** (C2.16): the adapter submits **nothing** for that device's analog controls, because a 0 would re-arm the source. It only resets its last-submitted value, so the next real reading is submitted, and the trigger must itself drop below 0.05 to re-arm. A trigger held through reconnection stays off until released and pressed again. Keys still get their key-up after focus_lost.
- **Analog changes from the pad** (C2.13 b, R4b D-f):
  - RT is compared with the **last value submitted**, not the last value polled, so a slow release that moves less than ε per poll is still followed.
  - Inside the rest dead zone the adapter submits an **exact 0**. The dead zone is below 0.05, so it never blocks a re-arm.
- **Declared adapter constants (C2.14 d)**:

  | Constant | Value | Applies to | Mockup name |
  |---|---|---|---|
  | Analog change threshold ε | **0.001** (pedal fraction) | the gamepad trigger. A change smaller than ε from the last submitted value is not sent. Pointer and slider changes are always sent: the slider moves in 0.05 steps, and the pointer value comes from the event. | `RT_STEP` |
  | Rest dead zone | raw value **< 0.02** gives an exact 0 | the gamepad trigger | `RT_REST` |

  - So, outside the dead zone, |p(k) − control(k)| < ε on every tick of a slow release (self-test 10: maximum 0.0008).
  - Inside the dead zone, p = 0 while the raw control can read up to 0.02. Validation's control(k) is the **dead-zoned** value (0 while raw < 0.02; C2.16), so the gate |p(k) − control(k)| ≤ ε holds there too.
- **Echo key-downs (C2.14 c)**: OS auto-repeat key-downs (`KeyboardEvent.repeat` = true) are **never submitted**; only a real up→down transition is. The core's raw-key tracking stays as a second line of defence.
- **Test seam (C2.14 e)**: in I2 test builds, hook 15 replaces real input with a scripted stream of OS-level events: key down, up and echo; focus lost and gained; pad connect and disconnect; and timestamped pad axis traces. V-03 g and i1–i6 run headless through it in CI. The mockup's `#selftest` does the same job informally: synthetic DOM events and a fake pad passed to `pollPad`. It is not hook 15.
- **release_all**:
  - p = 0 for that whole tick.
  - Commands submitted before it in that tick are discarded **only if they are pedal-source commands** (`in.key_w` as pedal input, `in.accelerator_analog`; contract C2.11, R4b D-low-1). The raw key state is still tracked. Ignition and dyno commands apply in order as usual.
  - A key held through it stays latched off until a fresh key-down.
  - The analog source stays latched off until a value < 0.05 arrives; that value is applied.
  - The status line says "Pedals released (focus lost). Press again to resume."
- **Fresh-press rule (C2.10)**:
  - A new pointer press on the pedal, or a slider key, submits **0 and then the value**, so a deliberate new press re-arms at once.
  - A gamepad trigger re-arms only when it physically drops below 0.05.
  - Releasing a pointer drag, or the slider losing focus, submits 0.
- Focus ring: 2 px accent with 2 px offset everywhere. Screen-reader names: "Accelerator, 35 percent", "Car view. Drag or use arrow keys to orbit…", "Select cylinder 5", "Brake pedal, unavailable, arrives in milestone 2", "Text size, 150 percent".
- **Dyno commands (C2.18)**: the D2 layout has no dyno controls. Any I2 UI or CLI that sets the dyno sends `dyno_mode` before `dyno_setpoint` in the same tick. Commands apply in submission order, and mode entry resets the stored setpoint to the new mode's default.

## 5. Camera and motion
- Orbit around a target point, with azimuth unlimited and elevation limited to 1–85° (never below the floor). Distance runs from 1 to 18 m.
- Wheel zoom scales the camera about the surface point under the pointer, so that point stays under the cursor; if no surface is hit, it zooms about the target plane.
- Selection flights take 600 ms ease-in-out by the shortest azimuth. **Curve** (lead ruling, DECISIONS "Lead rulings recorded for citation"): progress p = 3u² − 2u³ (smoothstep), with u = elapsed / 600 ms clamped to 0..1; target, azimuth, elevation and distance all move by p of their change. The hood swing uses the same curve over 400 ms (engine_visual §1.1). u is measured in wall time, so the flight does not depend on the simulation rate.
- **Reduced motion** (system setting or toggle): camera cuts instead of flights, a 150 ms cross-fade between screens, no flow-arrow animation.
- Slow motion changes only the simulation rate, never camera speed.

## 6. Visual acceptance checklist
1. The car or the mechanism fills most of the viewport; no panel covers it.
2. The car can be orbited all the way round by drag; it starts three-quarter front.
3. Accent appears only on selection, focus and position markers; amber only for real warnings; error red only for faults, at large size or as `error-text`.
4. Tabular numbers; units visible; boost (gauge, lag model) and manifold (absolute) are separate.
5. Breadcrumb and ⌂ are visible at every depth; the mini-view shows the depth.
6. Unavailable controls use one of two looks (§3.4), each focusable and inert, with a readable label and a reason: **hatched** (not in this milestone) with stripes at ≥ 3:1; **greyed** (not in the current state) with a dashed `ctl` border at ≥ 3:1 and a `text-muted` label. The two looks are never mixed on one control.
7. Every control boundary is ≥ 3:1 against its background.
8. Pausing freezes all mechanics; the camera still moves.
9. Piston, valves, cams and dial agree at every step; "cycle complete" appears only when computed.
10. Input path and release semantics behave as in §4.1; a press and release inside one frame reaches a tick.
11. Text at 100, 150 and 200 % and keyboard-only use all work, with no overlap (the F3 debug overlay excepted, §1).
12. Reduced motion removes camera flights.
13. A licensed glTF can replace the stand-in without other changes.

## 7. Open questions
- For the user: none. The rev-2 questions were answered by the user's approval (2026-12-29): stand-in close enough, Bayside Blue, engine selection makes the body translucent, recommendations kept.
- Resolved by contract C2.16 (lead, 2026-12-30): (1) after device_disconnected the adapter submits nothing for the pad's analog controls and only resets its last-submitted value (option 2); (2) validation's control(k) is the dead-zoned value.
- From review R4c (lows, no user question):
  - L1 is fixed in rev 6 (§4.1).
  - L2 is fixed in rev 6 (§4.1, §8).
  - L3 stays open for hardware: the 0.02 rest dead zone may be too tight for a worn trigger that rests above 0.02. Check it on real pads in I2. If it is too tight, the fix is a value tweak inside the approved design. It must stay below 0.05 so that it never blocks a re-arm.
## 8. Handoff
- Lead: D6k (manifest ENG-001-D6k, with D9 rev .3) makes the R33 nit fixes and R33-L1 (lead ruling). Request its recheck. D6j (with D9 rev .2) made the R28 fixes and adds the approved D9 items to the layout. It changes no mockup file. (D6i made the R22 part A fixes; D6h the R20 part A fixes and the engine start strings, R19 L-5.) The visible behaviours come from three sources. The user decided on 2026-12-30: "Engine visual details 2" (Section follows the selection; Schematic needs the engine visible; Esc one level), the D6d answer (Hood open always available), "Engine visual details 3" (the inspector case; Schematic also with the body cut) with its R16 item (Schematic turns off and greys out), "Engine visual details 4" (Translucent as in the mockup; the inspector body at 16 %; Schematic stays off), "Engine visual details 5" (T wins over Section; Schematic off whenever the engine is hidden; the stall message) and "Engine start control". The lead ruled on the start timeout outcome, the G-BAY gate (R19 M-1) and the three V16 rules (DECISIONS "Lead rulings recorded for citation"). The designer originated the details listed below. Request the R28 recheck on ENG-001-D6j (D6j supersedes D6i).
- Designer-originated visible details (not user decisions; each can change without a new user question unless the lead rules otherwise):
  1. The status-line strings "Section: body at centreline", "Section: six cylinders" and "Schematic off: engine not visible" (the user decided that the status line names the cut, not the wording).
  2. The Schematic tooltip wording, and its engine-level variant (§3.1, rev 15).
  3. The greyed look: `text-muted` label, dashed 1 px `ctl` border (3/2 px), no hatch, `aria-disabled`, focusable (§3.4).
  4. Activating a greyed control shows its tooltip text in the status line (§3.1, §3.4).
  5. Schematic has no keyboard shortcut (§3.1).
  6. Esc does not go up a level while the accelerator has focus, where it sets 0 % (§4; existing rule R1 L9).
  7. Section with **nothing selected** cuts the body at the centreline, as with the car selected (§3.1; from an R4f nit). Its consequence: the cut exposes the engine, so Schematic is then available.
  8. ~~After Schematic turns off, it stays off until the user turns it on again~~: now a user decision ("Engine visual details 4").
  9. ~~T off makes the body opaque also in the six-bore Section view~~: now a user decision ("Engine visual details 5").
  10. Selecting Body or clearing the selection does not change Translucent. Going back to the car clears it, and going up to the engine sets it (§3.1). Both are mockup behaviour.
  11. The stall rule and its 50-tick confirmation (§3.6). The string itself is a user decision ("Engine visual details 5").
  12. The smoothstep curve, the hint thresholds 45°/40° per frame with 0.5 s minimum, and Backspace consumed on the accelerator are lead rulings on the designer's V16 proposals (DECISIONS "Lead rulings recorded for citation"; §4, §5, engine_visual §3).
  13. How long the start strings stay (2.8 s; the paused rule; "Cranking…" for the whole state and not restored after being replaced) and the Engine button label (§3.6, from the mockup).
  14. Reversing the hood mid-swing, and the frame on which the hint turns off (§3.1, engine_visual §1.1, §3).
  15. Joining several status messages with " · " in a fixed order (§3.1, rev 15).
- technical_artist: for the two CC BY candidates, use "Load glTF…" to compare them in the same studio. Record the licence and attribution in art/. The loader assumes Y-up glTF; a front/back flip may be needed per model. Bayside Blue applies to the chosen model's paint material.
- implementation_engineer (I2): §4.1 adapter rules are binding (contracts C2.10, C2.13, C2.14 and C2.16). Note the R4c L1 order at focus loss: drag 0, then focus_lost, then key-ups.
- validation_engineer: `index.html#selftest` runs the 12 synthetic checks in §9.

## 9. Verification of this revision (what was and was not checked)
- Rendered headless in Edge with SwiftShader WebGL, 1600×900: views #home, #rear, #engine, #cyl-paused-cycle, #anno, #text200 and #selftest. All rendered. Screenshots are in `design/mockup/screenshots/D3_*.png`; the D2 set is kept for comparison.
- D4 and D6 change nothing visible, so the D3 screenshots stand. Only the D6 self-test screenshot was taken.
- **D6b** changed only the comment label of self-test 11; `#selftest` rerun 12 of 12 (review R4e reproduced it).
- **D6c**, **D6d**, **D6e**, **D6f**, **D6g**, **D6h**, **D6i**, **D6j** and **D6k** change no mockup file, so nothing was rerun for them. The new Section and greyed-Schematic behaviour, the engine start strings (§3.6), the hint hysteresis and the smoothstep curve exist only in this document until I2 (the mockup flight uses its own easing). **D6i/D6j**: the Translucent rule in §3.1 now matches the mockup on every path. In index.html, `select('engine')` (l.678) sets Translucent and shows the status string; a click on the bay calls it, also when the engine is already selected (l.513; rev 16 corrects l.512, R33 N5). `goEngine()` (l.683) calls it, and is reached by Esc/Backspace from the cylinder screen (l.795), the Engine breadcrumb (l.623) and pad B (l.853). The parts toolbar (l.132–139) is hidden on the cylinder screen (l.672), and on the car screen its Engine button calls `goCylinder()` when the engine is selected (l.873), so it is not an up path (D6j, R28-L1). T and the button toggle it (l.797, l.874). `goVehicle()` (l.682) clears it; it is reached by Home, ⌂ and the mini-view (l.867), the Vehicle breadcrumb (l.623), the mockup-bar Whole car button (l.880, mockup only), pad View (l.856) and Esc/Backspace/pad B off the cylinder screen (l.795, l.853). `status()` clears after 2.8 s unless paused (l.783). The Engine button reads "Engine ⏻ On/Off" (l.869). I read that code; I did not rerun the mockup.
- **D6 run** (2026-12-30, on the D6 file): `#selftest` passed **12 of 12** (screenshot `design/mockup/screenshots/D6_selftest.png`). Checks 1–10 and 12 are as listed below. New check 11 covers **R4c L1**: RT is held at 0.6 and a pointer drag is in progress when the window loses focus. The drag's 0 is queued at position 0 and focus_lost at position 1, and the drag is ended, so p = 0. RT rising to 0.7 while unfocused, and to 0.8 on return, keeps p = 0. A dip to 0.03, then 0.6, gives p = 0.6. **Negative control** (D6): with the old order (focus_lost first) in a temporary scratch copy, check 11 FAILS: p = 0.7 unfocused and 0.8 on return. All the other checks pass there too.
- `#selftest` (synthetic events, headless, run 2026-12-30 on the D4 file) passed **11 of 11**, listed here in output order (the D6 run numbers the last one 12):
  1. A drag of 1,050 px turns the azimuth 361°.
  2. Wheel zoom keeps the picked point under the pointer (drift 0.15 px).
  3. Arrows on the 3D view orbit 5°; on the accelerator the camera moves 0° and the pedal reaches 5 % after one tick.
  4. **D-a**: a W press and release inside one frame gives p = dt/0.15 on the next tick, then ramps down.
  5. focus_lost (implied release_all): a held W reads 0, stays 0 through auto-repeat and re-arms on a fresh press.
  6. Analog: ignored at 0.6 after release; a dip to 0.03 then 0.6 applies 0.6; 0.2/0.9/0.4 in one tick applies 0.9, then 0.4 on the next tick.
  7. No cycle message after 10°, and the message appears after 720°. **D-b**: Δ = 10° survives a pause (n reset to 0); "next valve event" leaves θ* = θ*_base, n = 0 and Δ kept.
  8. Stopped crank refuses a step and changes nothing.
  9. **D-e**: W held (p = 1); two blur events produce one focus_lost plus the adapter's key-up; p = 0. W is released while unfocused (no keyup delivered). On return, auto-repeat keeps p = 0, and a fresh press gives p = 1.
  10. **D-f** and **C2.16**: RT released slowly from 0.8 to 0 at 0.0004 per poll (below the 0.001 step) over 2,000 polls. The pedal follows with a maximum lag of 0.0008 and ends at an exact 0. Then device_disconnected at RT = 0.5: the adapter submits **no** analog value, p = 0 and rtSubmitted = 0. On reconnect with RT still held at 0.5, then 0.6, p stays 0. A dip to 0.03 re-arms (p = 0.03), and a press to 0.5 gives p = 0.5.
  11. Literal comparison: the mockup's valve-event and idle constants equal the spec values. This is not a computed check.
- **Negative control** (D4): with each fix reverted in a temporary copy (since deleted), checks 9 and 10 both FAIL. Check 9: the fresh press stays at p = 0, and no key-up is sent. Check 10: the pedal lags by 0.78. So the two tests detect the R4b defects.
- Contrast ratios were computed with the WCAG 2.x formula (PowerShell): ctl 3.28:1, error-text 6.46:1, error 4.13:1, hatched-label backing 5.88:1, hatch 3.59:1.
- **Not checked:**
  - real mouse, touch or gamepad hardware (the pad mapping and the disconnect event are untested);
  - screen readers;
  - GPU rendering (only SwiftShader);
  - performance;
  - loading an actual glTF file (no licensed model was available to me);
  - auto-repeat timing on a real keyboard.
- In some headless runs the top bar appeared a second time at the bottom edge of the capture (visible in D3_text200.png). It moves between views from run to run, so it is treated as a headless capture artefact. It is not confirmed.
