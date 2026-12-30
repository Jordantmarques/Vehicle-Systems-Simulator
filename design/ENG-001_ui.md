# ENG-001-D | Interface design: whole car, engine and cylinder cutaway

- Owner: product_designer (session vss-design). **Revision 2026-12-30.7 (D6b).** Supersedes rev .6 (D6, review R4d: CHANGES REQUIRED) and rev .5 (D4b, passed R4c). Bound to contract **C2.24**; the adapter rules are those of C2.16 (§3.1, §3.2 including "Adapter rules" and "Adapter rules, continued").
- Status: the D2 layout, camera behaviour and control scheme were **user approved on 2026-12-29**, with Bayside Blue paint (project/DECISIONS.md). The code-built stand-in car is not the approved look; the cleaned R34 model gets its own approval. D3 makes only the engineering and accessibility fixes from review R4 (D-a…D-d) and keeps the approved look.
- Mockup: `design/mockup/index.html`. A single static file with no build step and no network at runtime. It uses three.js r147 vendored in `design/mockup/vendor/` (MIT; version, source URLs and SHA-256 in `vendor/VENDOR.md`). Open it in a current browser with WebGL. The motion is a mockup animation, not the simulation.
- Out of scope here: the final 3D car and engine assets (technical_artist, separate approval), the wheel inspection layout (M2), and sound, which is specified separately in design/ENG-001_sound.md (D7, rev 2026-12-30.1, pending user approval).

## 0. Changes in rev 7 (D6b: review R4d; user decision 2026-12-30 "Engine visual details")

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
- **Text size 100 / 150 / 200 %** (rev 3): every UI font size scales. The top bar and bottom bar wrap instead of overflowing. At ≥ 150 % the viewport hint moves below the part toolbar. The cutaway drawing scales with the viewport, not with text size.
- Units always shown. Sourced specs carry a source chip. Provisional or estimated data carries a dashed chip with text.
- No decorative gauges, no glow. Illustrative elements say "illustrative".

## 2. Window layout (1920×1080 reference)

```
┌──────────────────────────────────────────────────────────────────────────────┐
│ [Vehicle ▾ BNR34 V·spec II]  Vehicle › Engine › Cyl 1   [Translucent][Section][Hood][Schematic]… [⌂] │ ≥ 48 px, wraps
├──────────────────────────────────────────────────────────────┬───────────────┤
│ [Body][Engine][Wheels·M2][Brakes·M2]                         │ INSPECTOR     │
│                 3D VIEWPORT — drag to orbit 360°              │ (320 px, I)   │
│  ┌──────┐                                                    │               │
│  │orient│                               model / licence note │               │
├──────────────────────────────────────────────────────────────┴───────────────┤
│ [BRAKE] [Engine ⏻] RPM 950  Torque 0 N·m  Boost 0.00 bar  Manifold 26 kPa abs  N  0 km/h │
│ (M2)    [❚❚] [Step ▸][10°▾] [◂ Back·later] [1× ¼ 1/10 1/100 1/1000] [Replay·later] [ACCEL] │
└──────────────────────────────────────────────────────────────────────────────┘
```

Annotations (the numbers match the mockup's "Annotations" toggle): 1 vehicle selector · 2 breadcrumb (camera only) · 3 view options · 4 return to vehicle · 5 orientation mini-view · 6 inspector · 7 brake (unavailable, M2) · 8 readouts · 9 transport · 10 accelerator · 11 selectable parts.

- **Readouts (M7, R4 D-c)**:
  - **Boost** is in bar gauge, after the intercooler. In the app it comes from the **first-order p_b lag model** (engineering §4.2: a lag toward a mass-flow-dependent target, not a compressor map, and not mass-conserving). The tooltip says so. It is labelled as modelled, not measured.
  - **Manifold** is in kPa absolute: plenum pressure after the throttles, from the plenum ODE.
  - The mockup's values for both are an animation.

## 3. Screens and states

### 3.1 Whole car (default start)
- Three-quarter front view (azimuth 36°, elevation 11°), car centred, studio light, contact shadow. Idle at 950 rpm, accelerator 0.
- Hovering the engine bay outlines the engine in `text-muted`. Clicking it selects the engine: accent outline, the body turns translucent (the status line says so) and the camera flies to the bay in 600 ms. Clicking elsewhere on the car selects Body (dimensions and assumptions). Clicking empty space clears the selection.
- Double-click or Enter on the engine opens the cylinder cutaway.
- Translucent (T) fades the body to 16 %.
- **Section is context-aware** (user decided 2026-12-30). With the car or Body selected, it cuts the body at the centreline (D2). With the engine selected, it shows the six-bore cut and draws the body see-through at 16 %, never hidden. When the selection changes, Section stays on and changes its meaning with the selection; the status line names the current cut ("Section: body at centreline" or "Section: six cylinders"). Translucent is a separate toggle and combines with either.
- Engine view options (engine_visual §6): Hood open (400 ms swing, snaps under reduced motion) and Schematic. They sit in the view options next to Translucent and Section and are available with any selection. Schematic changes only the engine's materials.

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
- Hatched at 3.6:1, with the label on a solid backing, a reason given and still focusable. Activating one shows the reason in the status line. Controls the vehicle architecture never supports are absent, not hatched.

### 3.5 Warnings and faults
- Rev limiter: an amber label beside the readouts. Nothing else uses amber.
- Core fault (`sim.fault`, ADR-001 rev 3 §5.1): a banner in `error-text` naming the reason (for example "Simulation stopped: plenum pressure below its floor"), with a Reset action. A large icon may use `error`.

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
| Up one level | Backspace / Esc | breadcrumb | B |
| Return to vehicle | Home | ⌂ / mini-view | View |
| Orbit | arrows (3D view focused) | drag, unlimited 360° | right stick |
| Pan | Shift + arrows | right-drag, middle-drag or Shift + drag | left stick |
| Zoom | + / − | wheel, zooms to the point under the pointer | LB + right stick |
| Inspector | I | toggle | Y |
| Translucent | T | toggle | — |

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
- Selection flights take 600 ms ease-in-out by the shortest azimuth.
- **Reduced motion** (system setting or toggle): camera cuts instead of flights, a 150 ms cross-fade between screens, no flow-arrow animation.
- Slow motion changes only the simulation rate, never camera speed.

## 6. Visual acceptance checklist
1. The car or the mechanism fills most of the viewport; no panel covers it.
2. The car can be orbited all the way round by drag; it starts three-quarter front.
3. Accent appears only on selection, focus and position markers; amber only for real warnings; error red only for faults, at large size or as `error-text`.
4. Tabular numbers; units visible; boost (gauge, lag model) and manifold (absolute) are separate.
5. Breadcrumb and ⌂ are visible at every depth; the mini-view shows the depth.
6. Unavailable controls are hatched at ≥ 3:1, with readable labels, focusable and inert.
7. Every control boundary is ≥ 3:1 against its background.
8. Pausing freezes all mechanics; the camera still moves.
9. Piston, valves, cams and dial agree at every step; "cycle complete" appears only when computed.
10. Input path and release semantics behave as in §4.1; a press and release inside one frame reaches a tick.
11. Text at 100, 150 and 200 % and keyboard-only use all work, with no overlap.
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
- Lead: D6b (manifest ENG-001-D6b) makes the R4d fixes. Section's context-aware behaviour is the only visible change, and the user decided it on 2026-12-30. Request the R4d recheck on ENG-001-D6b.
- technical_artist: for the two CC BY candidates, use "Load glTF…" to compare them in the same studio. Record the licence and attribution in art/. The loader assumes Y-up glTF; a front/back flip may be needed per model. Bayside Blue applies to the chosen model's paint material.
- implementation_engineer (I2): §4.1 adapter rules are binding (contracts C2.10, C2.13, C2.14 and C2.16). Note the R4c L1 order at focus loss: drag 0, then focus_lost, then key-ups.
- validation_engineer: `index.html#selftest` runs the 12 synthetic checks in §9.

## 9. Verification of this revision (what was and was not checked)
- Rendered headless in Edge with SwiftShader WebGL, 1600×900: views #home, #rear, #engine, #cyl-paused-cycle, #anno, #text200 and #selftest. All rendered. Screenshots are in `design/mockup/screenshots/D3_*.png`; the D2 set is kept for comparison.
- D4 and D6 change nothing visible, so the D3 screenshots stand. Only the D6 self-test screenshot was taken.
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
