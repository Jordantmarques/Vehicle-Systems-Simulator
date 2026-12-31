# ENG-001-D9 | Four small visible items for I2 (gate G-VIS, review R17 F-6)

- Owner: product_designer (session vss-design). **Revision 2026-12-31.3 (D9 rev .3)**, supersedes rev .2 (review R33: **PASS**, nits; G-D9 open), rev .1 (D9, review R27 part B: CHANGES REQUIRED, 1 MEDIUM, 4 LOW, nits).
- Status: **User approved 2026-12-30** (project/DECISIONS.md, "App extras D9 (G-VIS)"): the recommended option of each item. Rev .2 records that approval, removes the alternatives and the questions (§5 keeps a short history note), and adds the details I2 needs (R27 B-L3, B-L4). Nothing here is built.
- Binds to: design/ENG-001_ui.md rev 2026-12-30.15 (D6j: tokens §1, layout §2, unavailable looks §3.4, warnings §3.5, controls §4, adapter rules §4.1), design/ENG-001_engine_visual.md rev .11, ADR-001 rev 14.2 (§5.4 `sim.behind_realtime`, at most 250 ticks per frame; §6 the About-sheet release rule; §9 hook 13 (iii-b) `section_cut` "standin_box", (iv-c) `indicators.behind_realtime`, (viii) controls, (ix) accessibility), contract C2.30, project/changes/ENG-001-I2_plan_rev4.md (§3, §4.3 notices, §7 `engine_mount` and the pick proxies), art/ENG-001_engine_bay.md (`engine_mount`, `pick_engine_bay`), art/ENG-001_engine_model.md (`engine_origin`).
- Rev .3 makes R33's nit fixes (N6–N10, N12) and rebinds ADR rev 14.2. No look changes.
- Mockup: `design/mockup/extras.html`, a static page with no script and no network. **This text is normative over the drawing**: the static page still shows an abbreviated credit line and "godot-cpp (MIT, 7d69bf2)"; §2 here is the content (R33 N12). Screenshot: `design/mockup/screenshots/D9_extras.png` (1600 × 900). It shows the four items side by side, not one real screen. Rev .2 changes neither file.
- Every item uses only the approved tokens and type. No new colour.

## 1. Stand-in engine block (until the 3D engine lands, I2-4b to I2-5)

**Shape and placement.**
- A plain box with 6 mm bevels, 0.70 m long, 0.60 m wide and 0.68 m high: the RB26DETT's rough envelope. These are estimates, not sourced figures.
- It is placed in the engine frame (ADR rev 14 §9 (ii): front = −Z, Y up, +X the intake side), relative to `engine_origin` (the crank axis at the bellhousing face, art/ENG-001_engine_model.md). The app puts `engine_origin` on the body's `engine_mount` with no rotation (plan rev 4 §7):
  - along the crank axis: from the bellhousing face (Z = 0) forward to Z = −0.70 m;
  - across: X = −0.30…+0.30 m, centred on the crank axis;
  - up: Y = −0.24…+0.44 m about the crank axis (sump bottom to cam-cover top; estimate).
- **Node.** `engine_standin`, a child of the `engine` node, so the hook 13 engine counters (ADR rev 14 §9 (x)) count it and "not drawn = 0" applies. It is one bevelled box of about 300 triangles with one material, and two draw calls with the edge pass. It is removed when the engine model lands (I2-5).

**Look.**
- A matte `ctl` grey (#6B7178) block with 45° `hatch` stripes on its top and side faces. This reuses the "not in this milestone" cue (ui.md §3.4), so the block reads as a placeholder and not as a real engine.
  - On a 3D face the hatch has a **world scale**: stripes 12 mm wide every 24 mm, aligned to the face. (ui.md §3.4 gives screen pixels for flat controls.)
  - **Contrast** (R27 B-N4): the hatch is about 1.10:1 on the `ctl` grey. That is accepted: on the block the hatch is texture, and the label carries the meaning. If it should read more strongly, the fix is the §3.4 pairing (hatch on a darker base), a value tweak inside the approved look.
  - 1 px `text-muted` edges.
  - No metal, no glow, no badges.

**Label.**
- A 2D overlay label (a Control in the UI layer), anchored at the projection of a point 0.10 m above the box's top centre. On a solid `panel` backing:
  - first line: **"Engine model pending"** (15 px `text`);
  - second line: "Stand-in block, approximate size" (13 px `text-muted`).
- It scales with the 100/150/200 % text setting like every UI label, and it is never drawn in 3D, so it stays readable at any distance.
- **When it shows** (R27 B-L4): only while the engine is visible by the ui.md §3.1 rule: Translucent on, Hood open, or Section cutting the body. It is hidden while the body is opaque and hides the engine, for example with the engine selected, Translucent turned off with T and the hood shut. It is also hidden when its anchor is behind the camera or outside the 3D view.
- It is not focusable. Its accessibility name is "Engine model pending: stand-in block, approximate size".

**Behaviour.**
- **Selection.** It behaves as the engine. The hit target stays the G-BAY pick proxy `pick_engine_bay` (tested first, plan rev 4 §7); the box lies inside it and has no pick shape of its own. Hovering shows the `text-muted` outline on the box, and selecting it gives the accent outline, the Translucent rule of ui.md §3.1 and the 600 ms flight. Hook 13 (iv-b) writes `level` = `"engine"`.
- The inspector shows the engine data panel as designed, with a muted line "3D engine model pending".
- **Every go-deeper input** shows "Cylinder cutaway arrives with the engine model" in the status line and stays at the engine level: double-click, Enter, pad A, and the parts-list Engine button with the engine selected (mockup l.852, l.873 → `goCylinder`; R33 N6). The cutaway cannot be reached without the model (plan rev 4 §3).
- **Schematic** is greyed (ui.md §3.4 greyed look) with the tooltip "Schematic arrives with the engine model." Greyed, not hatched (R27 B-N6): Schematic is part of ENG-001 and arrives with the engine model in I2-5, so in this state it is "not available now", not "not in this milestone". While the stand-in is shown, ui.md §3.1's rule "Schematic is available while the engine is visible" is **suspended**: Schematic stays greyed whatever the view.
- **Section with the engine selected** (user approved with D9; the lead's ruling on R27 B-M1 supersedes R24-L6): it cuts the **box** at its centreline plane X = 0, keeps the −X half (the same side the body cut keeps), and draws a hatched cap on the cut face. The body is not cut: it is drawn at the Translucent level, as with the real six-bore cut. The status line says "Section: stand-in block at centreline". Hook 13 writes `section_cut` = `"standin_box"` (ADR rev 14 §9 (iii-b)). With the car, Body or nothing selected, Section cuts the body as usual (`"body"`).

## 2. About and credits screen

**Entry point.**
- An **"About" text button** at the far right of the top bar, after ⌂ (ui.md §2). It uses the normal button look and the label "About", which is self-describing at every text size. At 150 and 200 % text it wraps with the top bar.
- It has no shortcut. It is reached by Tab, and activated with Enter or Space, or by pointer. It is not reachable by gamepad: the pad has no focus navigation of the top bar (ui.md §4).
- Control id `about`. Accessibility name "About and credits".

**Layout.**
- A modal sheet, 720 px wide and up to 80 % of the window height, centred over the viewport.
  - `panel` background, 1 px `ctl` border, a dimmed backdrop (bg at 60 %).
  - Text scales with the 100/150/200 % setting; the body scrolls.
- **Header:**
  - "Vehicle Systems Simulator" (22 px). It is the sheet's accessibility name.
  - "Version <version> · build <build id>" (13 px `text-muted`). The app reads both from the core's describe data through the extension: the same `core_version` and `core_build_id` that `vss_cli --describe` prints (ADR §9 hook 14). The app version from the export identity (§3) follows them.
  - One line: "A study tool. The simulation is a mean-value model; illustrative elements are labelled."
- **Three sections**, in this order, each a heading plus selectable plain text:
  1. **Vehicle and art.** The art/CREDITS.md entries from the art manifest, each with its credit line verbatim. For the body the line reads: "Nissan Skyline R34 GT-R" by tikiteyboo (Blend Swap #92438), CC BY 3.0 (https://creativecommons.org/licenses/by/3.0/), modified (scaled, de-badged, split, decimated, interior stand-in added). Then the trademark note. The licence URL also shows on its own line as text, with a "Copy" button that copies it.
  2. **Sound** (from I2-7). The sources approved under G-D8 and their credit lines, taken from `art/export/sound/CREDITS-sound.md` (CC BY sources credited as their licence requires; CC0 sources credited by courtesy). Until I2-7 ships it reads "No recorded sound in this version."
  3. **Software.** Godot Engine (MIT, with its copyright and third-party notices taken from the engine at build time), godot-cpp 10.0.1-stable (commit 7d69bf2; MIT) and nlohmann/json 3.11.3 (MIT). Each is a collapsed row that expands to its full licence text.
- **Footer:** "The same text is in NOTICES.txt next to the program." and a **Close** button.

**Behaviour** (R27 B-L3).
- **Simulation.** The simulation keeps running behind the sheet. Opening the sheet makes the input adapter submit exactly what it submits on focus loss: the `focus_lost` command, so core.input applies the implied release_all, and key-up for every held key (ADR rev 14 §6, contract C2.30). A pointer drag on the accelerator ends. The order on open is the focus-loss order of ui.md §8 (R4c L1): the drag's 0, then `focus_lost`, then the key-ups (R33 N8). If a pedal was held, the status line behind the sheet shows "Pedals released (focus lost). Press again to resume.", as on any focus loss (mockup l.707; R33 N9). While the sheet is open, the adapter submits no simulation input. The exception is a **real** window `focus_lost` or `focus_regained`, which is still submitted once per occurrence (ADR rev 14.1 §6, C2.10; R33 N8). After Close, a key still held stays off until it is pressed again, and a gamepad trigger must drop below 0.05 to re-arm, as after focus loss (ui.md §4.1).
- **Focus.** On open, focus moves to the **Close** button, and a screen reader announces the sheet by its name. Focus is contained in the sheet: Tab and Shift+Tab cycle through Copy, the three licence rows and Close, and wrap around. On Close, focus returns to the About button.
- **Keys while the sheet is open.** Only the sheet's keys act: Tab and Shift+Tab; Enter or Space on the focused control; ↑ ↓ PgUp PgDn Home End to scroll the body; **Esc**, which closes the sheet and nothing else (it does not go up a level). No other key acts: not Space (pause), E, T, I, W, F3, Home, [ ], . or the arrows on the 3D view. Pointer input outside the sheet is blocked by the backdrop; a click on the backdrop does nothing.
- **Gamepad while open.** B closes the sheet. Every other pad input is ignored and not submitted.
- **Licence rows.** Each row is a toggle button showing the component's name and a ▸/▾ marker. Enter or Space expands or collapses it; it is pressed while expanded. Accessibility name "<component> licence", with the state "collapsed" or "expanded". The expanded text is selectable and scrolls with the body.
- **Copy.** Copies the licence URL to the clipboard. A muted line under the button says "Copied" for 2.8 s, and it is announced politely to screen readers. The Copy button's accessibility name is "Copy licence URL".
- **Close.** Accessibility name "Close About". Control id `about_close`.

## 3. Windows app identity

| Item | Value |
|---|---|
| App name | **Vehicle Systems Simulator** |
| Executable | `VehicleSystemsSimulator.exe` |
| Window title | "Vehicle Systems Simulator", plus " (paused)" while paused. No car name: the vehicle shows in the vehicle selector, and the title then needs no change per vehicle. |
| File version / product version | the app version, e.g. 0.3.0 |
| Company / copyright field | the project name only (no personal name) |
| Distribution form | a **portable zip folder**: the .exe and its .pck, the extension DLLs, `packages/` and `data/`, `NOTICES.txt` and a short `README.txt`. No installer and no registry writes. It is unsigned, so Windows SmartScreen will warn on first run; the README says so. |

**Icon.**
- A graphite rounded square (`bg` #16181B) holding a single crank throw and piston drawn in off-white `text` (#ECE9E2) line art, with the crank pin as a small `accent` blue dot.
- It is drawn at 16, 32, 48 and 256 px; at 16 px only the piston and the dot remain.
- No car silhouette, no badge, no Nissan or GT-R reference (trademarks).

## 4. Behind-real-time warning

**When.**
- The core raises `sim.behind_realtime` in a frame where it had to drop ticks (more than 250 were due, ADR rev 14 §5.4).
- The warning shows from that frame and **stays for at least 1.0 s after the last raised frame**, so it does not flicker on the odd slow frame. The 1.0 s is wall time, summed from the frame clock's real_dt. Under the hook 9 synthetic clock it is the synthetic real_dt, so tests are exact.
- It never shows while paused; pausing clears it at once.

**Where.**
- In the bottom bar's transport group, **directly right of the rate selector** [1× ¼ 1/10 1/100 1/1000] (ui.md §2). It is the control it relates to: the selected rate is not being met.
- It sits away from the rev-limiter label, which stays beside the readouts. The two amber items never share a place and can both show. They are the only amber items (ui.md §3.5, rev 15).

**Look.**
- A small ⚠ triangle outline plus the text **"Behind real time"**, both in `warn` amber, 13 px. The triangle is the non-colour cue.
- There is no box and no fill.
- Its space is reserved in the layout, so the bar does not jump when it appears. At 150/200 % text it wraps with the transport group.

**Tooltip, status, focus and accessibility** (R27 B-L4).
- Tooltip: "This PC cannot run the simulation at the selected rate. The simulation runs slower than real time; its results are unchanged."
- **Status line.** Each time the warning appears (hidden → shown), the status line shows the tooltip's first sentence once, under the normal 2.8 s rule (ui.md §3.6). The warning does not repeat it while it stays shown.
- **Focus.** While shown, the warning is keyboard-focusable (`FOCUS_ALL`), next in Tab order after the rate selector, so its tooltip can be reached by keyboard. While hidden it is not focusable and is skipped. If it hides while it has focus, focus moves to the rate selector (R33 N7).
- **Accessibility.** Name "Behind real time"; description = the tooltip. When it appears it is announced once, politely (Godot `accessibility_live` polite).
- **Oracle** (R33 N10, for validation): `indicators.behind_realtime.visible` is true exactly when the app is not paused and hook 13 (i) `behind_realtime` was true in some frame within the last 1.0 s of real_dt.
- **Control id** `warn_behind_realtime`. Hook 13 records it in (iv-c) `indicators.behind_realtime` {`visible`, `text`}. `text` is "Behind real time", without the drawn ⚠ icon (ADR rev 14).

## 5. Approval record (history)
- Rev .1 put four questions to the user, each with a recommendation and one alternative: a label alone instead of the box; an ⓘ icon button instead of "About"; a cylinder-cutaway icon; a banner instead of the amber text. The user approved the recommended option of each on 2026-12-30 (DECISIONS "App extras D9 (G-VIS)"). The alternatives are not used.
- Rev .2 changes no approved look. It adds behaviour details (focus, keys, accessibility, placement, timing) that are inside the approved design. The stand-in Section behaviour is the user-approved text, as the lead ruled on R27 B-M1.

## 6. Verification
- The mockup page was rendered headless in Edge at 1600 × 900 for rev .1; the screenshot is `design/mockup/screenshots/D9_extras.png`. It is a static drawing; no behaviour was run. Rev .2 changes no mockup file, so nothing was rerun.
- The credit line in §2 was checked against art/CREDITS.md (2026-12-30). The godot-cpp tag and commit are as recorded in art/CREDITS.md and third_party/README.md, checked against both files (2026-12-30).
- Not checked: the stand-in's envelope against a sourced RB26 drawing (it is labelled approximate); the box's clearance under the shut hood (its top is 21 mm above the modelled RB26's top, which clears with 79 mm, art/blender/bnr34_bay_clearance_report.json, so it very likely clears; technical_artist can run the clearance script on the box; R33 N12); the icon at 16 px (described, not drawn); Godot text wrapping; whether 4.8's `accessibility_live` announces as described (implementation_engineer, I2-3).
- Handoff: lead (recheck of D9 rev .3 with D6k); implementation_engineer (I2-3 warning, I2-4b stand-in and About, I2-6 identity); technical_artist (the final icon artwork); validation_engineer (V-22 a keyed on `indicators`, the About focus and key rules).
