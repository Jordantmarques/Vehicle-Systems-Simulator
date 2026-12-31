# ADR-001 | Core architecture, signal contract and timing

- Task: ENG-001-A13d. Owner: systems_architect (session vss-design). **Revision 14.3, 2026-12-31**, supersedes rev 14.2 (A13c, review R35: CHANGES REQUIRED, hook 17 only), rev 14.1 (A13b, review R34; the hook 13 key set is final), rev 14 (A13, review R31: CHANGES REQUIRED, 1 MEDIUM, 4 LOW, 6 nits), rev 13 (A12, review R27: **PASS**, 2 LOW, 7 nits), rev 12 (A11, review R22: **PASS**, 1 LOW to close before I2-5 freezes, 4 nits), rev 11 (A10b, review R20: CHANGES REQUIRED, 1 MEDIUM, 1 LOW, nits), rev 10 (A9, passed review R16, with lows for the next revision), rev 9 (A8c, review R3h: CHANGES REQUIRED) and rev 8 (passed review R3g; committed in 0.1.6). Status: proposed, awaiting review by vss-review. Rev 14 closes R27 A-L1, A-L2 and A-N1–A-N7 and R23 L3 and N2. It adds the engine frame and crank sign, inclined valve poses (ART2b), the new static engine nodes, `section_cut` "standin_box" (D9), hook 17 as the audio test seam (R25 ruling, R29) and the About sheet's release_all (D9, R27 B-L3). Rev 14.3 changes only hook 17 (R35: a fetch oracle computable from logged values, the full end-cause set with precedence, step rpm in the slice record, nits; R36-M3: no audio capture). Rev 14.2 changed only hook 17 (R34: end causes, the step-mode event source, a fetch witness, nits) and the (i) `behind_realtime` wording. Rev 14.1 closed R31 (hook 17 rewritten against the D7b rings, C2.30 citations, `behind_realtime` in (i), the θ-range check on the raw value, the hook 17 schema) and binds params rev .9. It is read against the frozen design revisions D6j (manifest ENG-001-D6j: ui.md rev .15, engine_visual rev .11, ui_extras rev .2, i.e. D9 rev .2) and D8f (manifest ENG-001-D8f: sound_samples rev .6 and sound.md rev .3, which carries the D7b §2.3 StepRecord amendment; D8g's rev .7 changes only the renderer's clearance check). Rev 12 passed R22 (gate G-ADR open). Rev 13 closed R22 B-L1 and the nits and fills the five hook 13 gaps from I2 plan rev 3 §2.3, before I2-1b fixes the hook 13 key set.
- Inputs:
  - contract project/changes/ENG-001.contract.md **C2.30** (rev 14.1 binds C2.30: hook 17 is the I2-7 audio test seam defined in §9, superseding C2.26's "reserved"; opening the About sheet releases input as focus_lost, §6. Rev 12 bound C2.29: the hook 13 field names, key order and schema tag are fixed by this ADR; rev 11 bound C2.28: hook 13 field list owned here, hook 19; rev 10 bound C2.26: load-time state check, hook 18, hook 17 reserved; rev 8 bound C2.22 and C2.23). The contract is normative where it is more specific than this ADR.
  - review record project/changes/ENG-001.reviews.md (R1, R3, R3v, R4v, C2.8 recheck, R3b, R3c, R3d, R3e, R3f, R3g, R3h, R11c, R16, R18, R20, R22, R23, R27, R31, R34, R35);
  - validation/ENG-001_cases_I2_draft.md §1 (hook 13 fields, proposal 13a; frame capture);
  - engineering/ENG-001_engine_spec.md **rev 10** (§4, §5; revs 9 and 10 change no equation or number);
  - data/BNR34.engine.params.json rev 2026-12-30.9 (E8d adds `valve_inclination`, ESTIMATED, display geometry only; rev .8 was a text-only change to `idle_bypass_area_min`; the required ids in §3 are those of rev .7). Package hash b2c52a96…; H is unchanged.
- Stack: bound by contract §1 (C++20 `vss_core`, MSVC `/fp:precise`, Godot 4.8.stable GDExtension front end built against godot-cpp 10.0.1-stable, commit 7d69bf214ce5f4bd2a75ce9047f606bdd536e679, submodule third_party/godot-cpp (contract C2.11); in-process for ENG-001). This ADR stays language-neutral where the contract does not bind it.

## 0. Changes

### Revision 14.3 (A13d: review R35 and R36-M3; hook 17 only)

| Finding | Change | Section |
|---|---|---|
| R35-M1 | The fetch oracle is the pointer recurrence in binary64, with the slew logged per slice as run-length segments (`slew`). `fetch_sum` is checked to ±2, `fetch_first` exactly, `fetch_last` to ±1, `end_pos` to 1e-6. Tail-fade reads are not fetches. Checked: ×1.03 and ×0.97 still fail at N = 120 with a mid-slice slew change (residual ≥ 150 against 2). | §9 hook 17 |
| R35-L1 | End causes add `"underrun"` and `"run_end"`, with a precedence order. The slow/step onset check keys on the elapsed output time, computed by the harness, not on the end cause. | §9 hook 17 |
| R35-L3 | The slice record gains `rpm` (the speed the plan used) and `rpm_stale`. | §9 hook 17 |
| R35-N1 | `pause_fade` is reworded: a pause (50 ms fade) or a resume (10 ms crossfade). | §9 hook 17 |
| R35-N2 | The consumer identifies paused-tick frames by a `paused` flag in the AudioFrame (D7b §2.3 amendment, product_designer). | §9 hook 17 |
| R35-N3 | `rpm_stale` also covers `fired`. A StepRecord keeps the **last** 64 events on overflow. | §9 hook 17 |
| R35-N4 | The header binds D8f. The D7b amendment is done, so the future tense is dropped. | header, §9 |
| R35-N6 | `tick` and `frac` come from `event_log`. Only `rpm` and `fired` need the frame history. | §9 hook 17 |
| R36-M3 | Hook 17 gives no audio capture. The fetch witness is condition 2's read-index evidence in I2-7; the 2a content check is offline-only. | §9 hook 17 |

### Revision 14.2 (A13c: review R34; hook 17 only)

| Finding | Change | Section |
|---|---|---|
| R34-M1 | Each slice record gets `end_cause` (`normal`, `resync`, `pause_fade`, `step_cut`, `reset_load`, `fault`). Condition 1 and the onset check gate only `normal` slices. The others are counted and reported. | §9 hook 17 |
| R34-L1 | StepRecord events carry `tick`, `frac` and `rpm`, filled by the render thread from its AudioFrame history (D7b §2.3 amended). Step-mode `evo_tick` and `tick_frac` come from them, and so does the step-mode rpm. | §9 hook 17 |
| R34-L2 | A fetch witness per grain entry: the source indices the resampler actually fetched (first, last, count, sum), logged independently of the pointer bookkeeping. | §9 hook 17 |
| R34-N1 | The stale header note on C2.30 is dropped. | header |
| R34-N2 | Ring A events from ticks run while paused do not start slices. | §9 hook 17 |
| R34-N3 | The slewed output clock is defined and logged (`slewed_samples`). | §9 hook 17 |
| R34-N4 | `grain_id` is the index in grains.json `grains`. | §9 hook 17 |
| R34-N5 | In realtime every sample of the slice is native-rate. | §9 hook 17 |
| R34-N6 | (i) `behind_realtime` is this frame's tick run. | §9 (i) |
| — | Hook 13 unchanged (`"hook13/1"`, key set final). Hook 17 stays `"hook17/1"`: no I2-7 freeze has fixed it. | §9 |

### Revision 14.1 (A13b: review R31; lead rulings on R31)

| Finding | Change | Section |
|---|---|---|
| R31-M1 (lead ruling) | Hook 17 is rewritten against the D7b seam. At 1× the slices come from ring A AudioFrame events; while paused (step, advance) from ring B StepRecords. Each record names its mode. `evo_frac` is replaced by `angle_frac` and `tick_frac`. The jump is per grain and gated as \|jump\| ≤ 1° on the maximum. In slow motion and stepping the pointer plays at native rate to the next onset, then holds. The rate check applies only to native-rate samples, measured against the slewed output clock. Synth slices are defined. The thread is Godot's audio thread, at the internal 48 kHz stream. | §9 hook 17 |
| R31-L1 | Binds C2.30; hook 17 cites it. | header, §9 |
| R31-L2 (lead ruling) | (i) gains `behind_realtime` (bool, `sim.behind_realtime`), so the overlay's line 6 has an oracle. | §9 (i), (xiii) |
| R31-L3 (lead ruling) | The θ-range check reads the **raw JSON value** before `from_parts` normalises it. The validator gains `exclusiveMaximum` (vss-build, I2-1b). frac = 7.0 joins the refused values. | §3 |
| R31-L4 | Hook 17 has a header record with fixed keys and `schema` = `"hook17/1"`, with hook 13's bump rule. | §9 hook 17 |
| R31-N1 | "Hook 16" dropped from the in-memory states. | §3 |
| R31-N2 | The LOD switch distance is the art sync manifest's, not a rule here. | §9 (x) |
| R31-N3 | The About sheet: real window focus events still go through; Close submits nothing; pause and resume. A recording cannot tell the two focus losses apart. | §6 |
| R31-N4 | The overlay's text-scale exemption is handed to ui.md (product_designer, next revision). | §9 (xiii) |
| R31-N5 | The header binds only frozen design revisions. | header |
| R31-N6 | The −Z front deviates from glTF's +Z front convention on purpose. | §9 (ii) |
| — | Schema stays `"hook13/1"`: the (i) key is added before the I2-1b freeze. | §9 |

### Revision 14 (A13: review R27 part A, R23 L3/N2, ART2b, D9, R25/R29)

| Finding | Change | Section |
|---|---|---|
| R27 A-L1 | A node counts over the closed interval [begin − begin_margin, end + end_margin], a true superset of where Godot can draw it in any fade mode. | §9 (x) |
| R27 A-L2 | The F3 overlay has a fixed line grammar: six lines, labels, and the same number strings as (i). | §9 (xiii) |
| R27 A-N1 | The snapshot index is m in §5.4 and §9 (iii) too. | §5.4, §9 |
| R27 A-N2 | `theta_display.rev` and `selection.cylinder` join the integer list. | §9 |
| R27 A-N3 | `visibility_parent` is not used under `engine` (asset check). | §9 (x) |
| R27 A-N4 | The resume-frame formula holds unless ticks are dropped. The +15.7 ms figure assumes dt = 1 ms. | §5.4 |
| R27 A-N5 | "Not fully transparent" is defined, and the warning's `text` excludes its icon. | §9 (iv-c) |
| R27 A-N6 | The breadcrumb example follows the mockup's "Cylinder 1". `"car"` covers both car and nothing selected, by intent. | §9 (iv-b) |
| R27 A-N7 | The header names the design revisions. | header |
| R23 L3 | ω < 0 and non-finite values never reach the load-time state check from a file: the schema refuses ω < 0, and the JSON parser refuses non-finite numbers, under both loaders. The two checks guard in-memory states. Hook 18 can therefore not load ω < 0 from a file. | §3, §9 |
| R23 N2 | `theta.frac` must lie in [0, 2π) (the core's `kTwoPi`): a schema bound and a load-time check. | §3, §5.2 |
| Lead ruling on R26; ART2b | Engine frame: front (timing-belt end) = −Z of `engine`, Y up, +X intake side (car right). +θ is a right-hand rotation about +Z (clockwise seen from the front). Cams turn +θ/2 about +Z. | §9 (ii) |
| ART2b | Valves are inclined: each valve node carries its own `axis` and `seat`, and its pose is origin = seat − axis·lift. | §3, §9 (ii) |
| ART2b | Static engine nodes `coil_cover`, `front_drive` and `hoses`, each with a `_LOD1` sibling: 11 visibility-range pairs. | §9 (ii), (x) |
| D9 (user-approved), R29 | `section_cut` gains `"standin_box"`. | §9 (iii-b) |
| R25 ruling, R29 | Hook 17 is defined as the audio test seam for I2-7. | §9 |
| D9, R27 B-L3 | Opening the About sheet makes the adapter submit what it submits on focus_lost. | §6 |
| — | Schema stays `"hook13/1"`: no I2 freeze has fixed the key set yet. No signal, hashed field or timing rule changes. | §9 |

### Revision 13 (A12: review R22 part B; I2 plan rev 3 hook 13 gaps)

| Finding | Change | Section |
|---|---|---|
| R22 B-L1 | The engine counters count only what the renderer can draw this frame. A node outside its visibility range, measured from the main camera, is not counted, so LOD0 and LOD1 nodes switched by visibility ranges are never counted together. Automatic mesh LOD is not used under `engine`, so the index count is the count drawn. | §9 (x) |
| R22 B-N1 | The number format is exhaustive: a named `%.9g` list, integers as integers, and every other number `%.17g`. `rate` means `sim.rate`. | §9 |
| R22 B-N2 | The resume step back is **at most** one tick: it equals dt when acc = 0. | §5.4 |
| R22 B-N3 | The value observed in the resume frame is stated: the accumulator is fed in that frame, so the displayed time changes by rate·real_dt − (1 − α)·dt. `advance_until_angle` goes with step_angle (either direction). The step counter is no longer named like the snapshot index. | §5.4 |
| I2 plan rev 3 §2.3 gaps | New fields: (iv-b) `selection`, (iv-c) `indicators` (limiter label, behind-realtime warning and slow-motion hint, with their visibility and text), (viii) `tooltip` per control, and (xiii) `overlay` (the F3 overlay, its visibility and its strings as displayed). | §9 |
| — | Schema stays `"hook13/1"`: I2-1b has not fixed the key set yet. No signal, hashed field, timing rule or shipped behaviour changes. | §9 |

### Revision 12 (A11: review R20 part B; contract C2.29; validation d2.15 hook 13 gaps)

| Finding | Change | Section |
|---|---|---|
| R20 B-M1 | Hook 13 (x) gains `triangles_engine` and `draw_calls_engine`, counted over the engine node subtree. These are derived figures, not renderer counters. The engine_visual §5 budgets are gated on them; the main-view counters are reported but do not gate those budgets. | §9 (x) |
| R20 B-L1 | Contract C2.29 says this ADR owns the hook 13 names, key order and schema tag. Rev 12 binds C2.29. | header, §9 |
| R20 O1, A-L3 | Resume can move the displayed time **back** by up to one tick: a plain pause shows core state at t_core, and resume shows interpolated state at t_core − (1 − α)·dt. While paused, the displayed sim time is t_core, also when θ* is shown. The turbo angle follows the signed change, with no clamp (engine_visual §2). | §5.4, §9 (iii) |
| R20 B-N1 | The hook 9 synthetic clock is stated apart from the driver's person-like actions. It replaces the real_dt source of the §5.4 accumulator; ticks still run only through TimeControl. | §9 |
| R20 B-N2 | `alpha` is a top-level key after `theta_display`, followed by the new `display_sim_time`. | §9 (iii) |
| R20 B-N3 | Number format: float32 values (transforms, shader uniforms, colours) `%.9g`; double values (`sim_time`, `display_sim_time`, `driving_value`, `rate`) `%.17g`. | §9 |
| R20 B-N4 | Punctuation in (ix). | §9 (ix) |
| R20 B-N5 | Controls the vehicle architecture never supports are absent from `controls`; `hidden` is a supported control not shown in the current layout. | §9 (viii) |
| d2.15 gaps (lead rulings on V16) | New (iii-b) `view` (hood angle and the four view options), (v) highlight `material` and `color`, (xii) `settings` (reduced motion and its source, text scale), and the driver actions `set_reduced_motion` and the Hood open toggle by name. Control border style stays a frame check (hook 19), not a field. | §9 |
| — | Schema stays `"hook13/1"`: no I2 freeze has fixed the hook 13 key set yet. No signal, hashed field, timing rule or shipped behaviour changes. | §9 |

### Revision 11 (A10: review R16 lows; R18 A-L4; contract C2.28; hook 13 names)

| Finding | Change | Section |
|---|---|---|
| A10-L1 | Hook 13 has two parts with different rules: the **readout** only reads; the **driver** acts only through the normal UI and adapter path, as a person could, and has no other write path into Sim. The old "it only reads" sentence covered both. | §9 |
| R16 nit | Cites C2.28 (hook 13 list, hook 19). | header, §9 |
| R16 nit | §9 hooks are listed in number order (3, 12–19), followed by the build option and seams. | §9 |
| R16 nit | "Guard invariant" was used both for the fault guard's tests and for the whole load check. The load check is now the **load-time state check**, with two kinds: the fault-guard invariants and the clamp invariant (ω ≥ 0). Hook 18 skips the load-time state check, both kinds. | §3, §9 |
| R18 A-L4 | Hook 13 gains fields (vii) material parameters and particle state, (viii) control state in Godot terms, (ix) accessibility names, and (x) rendering adapter and renderer counters. | §9 |
| Godot 4.8 check (vss-build, A10b) | Every API name in (vii)–(x) exists in the pinned Godot 4.8 (godot-cpp 7d69bf2). Three fixes: `renderer` records the driver name, API version and rendering method separately; `focusable` means keyboard-focusable (FOCUS_ALL) and `focus_mode` is recorded; renderer counters are recorded for all viewports and for the main 3D view, and describe the previous frame. `a11y` is never null in 4.8. | §9 |
| I2 plan Q6 | Hook 13 field names, key order, number format and the schema tag are fixed here (architect ruling to vss-build, 2026-12-30); implementation_engineer records them in the I2 freeze. | §9 |
| — | No signal, hashed field, timing rule or shipped behaviour changes. | — |

### Revision 10 (A9: review R3h; contract C2.26; I2 hooks)

| Finding | Change | Section |
|---|---|---|
| A9-M1 | Only the **prescribed** R11b M-1 test needs hook 18: it loads limit + 0.05 rad/s. The BNR34 M-1 test loads limit − 0.465 rad/s, which the shipped loader accepts. | §3 |
| A9-L1 | Hook 18 is named (C2.26), and hook 17 is recorded as reserved for the offline audio render, in §3 and §9. | §3, §9 |
| A9-L2 | ω ≥ 0 is stated as the clamp invariant (§5.1, crank clamp), not a fault-guard test; the guard tests are non-finite, overspeed and the plenum floor. | §3 |
| A9-L3 | Cites C2.26; endpoint tests add ±Inf. | §3 |
| I2 hooks (lead) | §9 gains hook 13's field list (validation proposal 13a, owned here) and hook 19, frame capture (test builds only). | §9 |
| — | No signal, hashed field, timing rule or shipped behaviour changes. | — |

### Revision 9 (R11c note: architect ruling; R3g A8 nits)

| Finding | Change | Section |
|---|---|---|
| R11c note (architect ruling) | `reset` and `load_snapshot` refuse a state outside the fault guard's invariants: non-finite, ω < 0, ω > 2π·9,000/60 rad/s, or p_m < plenum_pressure_floor. Tests that need such a state use a test-builds-only loader. Queued for the first I2 code freeze, with the R3f-L1 check. | §3 |
| R3g A8 nits | Inputs list brought up to R3g; §3 required-id list names params rev .7. | header, §3 |
| E8c | Inputs bind params rev .8 and engineering rev 10 (text only; no id, rule or number changes). | header |
| — | No signal, hashed field, timing rule or shipped hook changes. | — |

### Revision 8 (C2.22, C2.23, R3f-L1; engineering rev 8)

| Finding | Change | Section |
|---|---|---|
| C2.23 | The loader refuses a package unless **0 < idle_bypass_area_min < idle_bypass_area_base < idle_bypass_area_max**, all strict. A_min = 0 is refused, because it is the F-1 condition. The core already enforces this. | §3 |
| R3f-L1 (lead ruling) | `reset(initial_state_id)` and `load_snapshot(file)` refuse a state whose I_idle lies outside [A_min − A0, A_idle,max − A0], with a message naming the range. | §3 |
| C2.22 | A package with any `ecu.*` or `dyno.*` component but no `ice.mean_value` component is refused, because those components read engine signals that only the mean-value engine writes. | §2 |
| — | No signal, hashed field, hook or timing rule changes. | — |

### Revision 7 (engineering rev 7, I1b finding F-1)

| Finding | Change | Section |
|---|---|---|
| I1b F-1 (engineering rev 7 §4.4) | `ecu.basic_ice@1` requires the new parameter `idle_bypass_area_min` (A_min = 1.0e-5 m², params rev 2026-12-30.7). The loader refuses a package unless A_min < idle_bypass_area_base < idle_bypass_area_max (made strict with 0 < A_min by C2.23, rev 8). | §3 |
| Same | The `ecu.idle_area` range becomes A_min…A_idle,max. The idle PI gains clamping anti-windup (engineering rev 7 §4.4). The component, its reads and writes, the read order and the hash layout are unchanged: I_idle is still hash row 5, binary64. Old recordings are refused by the existing package-hash check (§11), because the parameter file changes. | §4 |

### Revision 6 (recheck R3d lows; contract C2.18; lead and validation items)

| Finding | Change | Section |
|---|---|---|
| R3d A-low-1 | V-03 cases cited as i1–i6 (hook 15). | §6, §9 |
| R3d A-low-2 | The §11 layout-1 rule is met by per-tick H on the re-recorded I1a scenarios. Old I1a recording files are refused at load for a package-hash mismatch, not replayed. | §11 |
| R3d E-low-5 (lead ruling) | `ecu.basic_ice@1` requires the new parameter `idle_pi_stall_rpm` (params rev 2026-12-30.6). | §3 |
| Contract C2.18 | Hash row 7: the stored SI setpoint is reset to the mode default on mode entry. | §7.2 |
| Lead (speed source) | `crank.speed_source` is declared by the component type in the core registry (ice.mean_value@1, ice.prescribed_speed@0). The loader counts typed components and refuses zero or two; a package `capabilities` list that disagrees with its types is refused. | §2 |
| Validation | A fault is recorded in the replay body only; the event log has no fault kind. The fault-injection hook is named **hook 16** (test builds only); hook 15 is listed in §9. | §5.1, §9, §11 |

### Revision 5 (recheck R3c A-low-4; contract C2.15–C2.17)

| Finding | Change | Section |
|---|---|---|
| C2.15 scope | Moved from I1a to I1b, with the reason (not reachable under the prescribed law; I1a passed without them): the fault guard with a test-only fault-injection hook, the `crank.speed_source` refusal with its negative package, the ω clamp and Δθ ≥ 0 in core.crank, and λ_max computed from the package. I1a recordings must keep their layout-1 hashes. | §5.1, §11 |
| C2.15 events | No `events` field and no events.json. Event angles come only from the data/ parameters, computed at load. `idle_warm` is generated by a recorded scenario. | §3, §5.3 |
| R3c A-low-4 | §6 adapter rules now cite C2.10, C2.13, C2.14 and C2.16 item by item, including the C2.16 disconnect rule, ε and the dead zone, echo key-downs and hook 15. The hook 3 line cites C2.8, C2.9, R3b A-low-3 and C2.15. | §5.4, §6 |
| C2.15 defaults, λ_max | Hash row 7 states the SI setpoint per dyno mode (fan stores k_fan). λ_max ≈ 7.33e3 s⁻¹ using η_v,max (engineering rev 5); n_sub stays 8. | §5.1, §7.2 |
| C2.17 | sim.rate keeps the selected rate while paused, and sim.paused says whether ticks run ("pause sets rate 0" withdrawn). Snapshots are generic, built from the writer table with a ctest; sim.fault is core.sched only; `Sim::describe()` returns JSON. | §4, §5.4, §11 |

### Revision 4 (recheck R3b; contract C2.12)

| Finding | Change | Section |
|---|---|---|
| R3b A-e (MEDIUM) | Rev 3 said there was no RNG state; contract §1 lists it and the I1a code hashes it. Lead ruling: keep it. RNG state is one **uint64**, initialised to splitmix64(seed) unless the initial state file gives `rng_state`. It is hashed as the **last** field, after the event-detector slots, in **both** layout 1 and layout 2. This is field 68 of layout 1, as in the code. Nothing in ENG-001 draws from it yet, but it is carried state, so it is hashed. | §7.2 |
| R3b A-low-1 | Row 11 now lists the 8 pedal fields with their encodings and maps them to the contract's 7 names. | §6, §7.2 |
| R3b A-low-2 | Tie definition = contract C2.12 "Simultaneous events": the same nominal angle gives an identical fraction, with no tolerance, so the tie order always applies. | §5.3 |
| R3b A-low-3 | On "faulted": θ* = θ*_base = core θ at the start of the faulting tick, and n = 0, as for "not reached". | §5.4 |

### Revision 3 (review R3 A-a…A-d; contract C2.5–C2.10)

| Finding | Change | Section |
|---|---|---|
| R3 A-a | Bound to contract C2.10. Added: stopped-crank and "not reached" rules with step bookkeeping (C2.5–C2.9); hash_layout in every hash record and in the replay header, with layout 1 and **layout 2 defined field by field**; `ice.prescribed_speed@0` writes ω only, and θ is integrated by the shared crank integrator, core service `core.crank`, which also works without the engine component (C2.10); `VSS_TEST_COMPONENTS` and test packages under core/tests/; hook 12 switches with the C2.6 names; hook 14 `--n-sub` and `--describe` (C2.7); BNR34 manifest moved to I1b. | §2, §3.1, §5.1, §5.4, §7, §9, §11 |
| R3 A-b | ω clamp at **each substep end** (ω = 0, θ held for that substep, energy added to W_clamp). θ is monotone at substep level. Aligned with engineering rev 3 §4.1. | §5.1, §5.2 |
| R3 A-c | `sim.fault` added (writer core.sched). Fault handling for non-finite values, the plenum floor and overspeed is aligned with engineering rev 3 §4.2/§4.7. Signal count corrected: **40** (39 in rev 2, which said 37, plus sim.fault). | §4, §4.1, §5.1 |
| R3 A-d | Exponential Rosenbrock–Euler is **not permitted**. Using it needs a new ADR revision with its declared order, a V-09 recheck including sub-case C, and a fresh review. The rev-2 "fallback" wording is withdrawn. | §5.1, §10 |
| Contract C2.8–C2.10 | device_disconnected and focus_lost imply release_all at their position in the tick; adapter rules; advances while paused; step-size persistence; hook 3 return values. | §5.4, §6 |
| Engineering rev 3 §4.5 | Dyno `constant_speed` PI constants and anti-windup; its integrator is hashed state. | §3, §7 |
| Contract C2.11, code review R6 L2/L3 | Release-tick discard applies to pedal-source commands only (§6). Hash rows 11 and 12 match the I1a code: key_down flag; 54 event slots in cylinder-number order, kept in layout 2 (§7.2). godot-cpp pin recorded in the stack line. | header, §6, §7.2 |

### Revision 2 (summary)
H1 substep scheme; θ* stepping; input semantics; hash list; single-writer check; parameter references; T_start and work terms (R1 H1, H2, M3, M4, M5, L4, L12, R1b m2).

## 1. Decision summary

1. Two layers with one-way data flow: a **headless simulation core** and a **presentation** layer. Presentation submits tick-stamped input commands and reads immutable snapshots. It never writes simulation state.
2. **Fixed tick dt = 1 ms**, with n_sub fixed RK4 substeps per tick (n_sub ≥ 8, from package data or the test override, §5.1). Controllers and inputs are held per tick.
3. **Unwrapped crank angle** stored as int64 revolutions plus a float64 fraction, integrated by the shared crank integrator `core.crank`.
4. **Versioned JSON vehicle packages** listing components, connections, capabilities, parameters, geometry bindings and sources. Controls are discovered from components, never from brand or powertrain labels.
5. **Single writer per signal**: each writer is a component declared in the manifest or a core service from the fixed list in §2. Two writers for one signal is a load error.
6. **Deterministic replay**: same build, same machine and same package hash ⇒ bit-identical state hashes (contract Q5).

## 2. Components, core services and boundaries

```
 presentation (Godot)                         simulation core (vss_core)
 ────────────────────                         ─────────────────────────────────────────────────────
 InputAdapter ── InputCommand{tick,ch,val} ─▶ core.input   (queue → raw channels in.*; implied release_all)
 (keyboard, pointer, gamepad, focus watcher)                │ per tick, fixed order:
                                                            ▼
 TimeControl UI ── pause/resume/rate/step ──▶ core.timectl (accumulator, θ*, θ*_base, n, Δ, rate, paused)
                                               core.sched   (tick loop, fault guard, n_sub substeps)
                                               1 pedals  (component)  in.* → driver.accelerator, driver.ignition
                                               2 ecu     (component)  idle PI, limiter, fuel cut  (ZOH per tick)
                                               3 dyno    (component)  load mode, PI + anti-windup (ZOH per tick)
                                               4 speed source (component: engine in BNR34;
                                                    ice.prescribed_speed@0 in the I1a test package)
                                                    continuous states incl. ω → RHS per RK4 stage
                                                 core.crank  θ from the same RK4 stages; ω clamp; θ monotone
                                               5 vehicle (component)  stub: speed = 0
                                               core.events (angle crossings per substep, from core.crank)
                                               core.record (recorder, state hash)
 SnapshotReader ◀── Snapshot{tick, signals} ── core.snapshot
 kinematics(θ) — pure library shared by core and presentation, no state
```

- **Core services**, a fixed list owned by the core and not by any package: `core.input`, `core.timectl`, `core.sched`, `core.crank`, `core.events`, `core.record`, `core.snapshot`. Only these, plus the components listed in the manifest, may write signals.
- **Speed source (rev 6 wording, lead)**: `crank.speed_source` is declared by the **component type** in the core's type registry, not by the package. Today the declaring types are `ice.mean_value@1` and `ice.prescribed_speed@0`. The loader counts the package's components whose type declares it, and refuses a package with zero or two. The package-level `capabilities` list must agree with what its component types provide, or the package is refused. The speed source owns the ω state and publishes `engine.omega` (component id `engine` in both the BNR34 package and the I1a test package, so the signal name does not change between increments). A package with zero or two speed sources is refused at load, and so is a package whose `capabilities` list disagrees with its component types (both have negative test packages, I1b).
- **Engine-side components need the engine (C2.22, rev 8)**: a package that contains any `ecu.*` or `dyno.*` component but no `ice.mean_value` component is refused at load, with a message naming the components. They read engine signals (`engine.omega`, `engine.p_manifold` and others, §4) that only `ice.mean_value` writes. The I1a test package has neither, so it is unaffected. The negative test package core/tests/packages/dyno_without_mv/ (pedals, prescribed speed, dyno) covers the refusal.
- **Shared crank integrator `core.crank`** (C2.10, R2 N3). It writes `engine.theta`, and only it does. It needs no engine component: it integrates dθ/dt = ω from whichever speed source the package has (§5.1, §5.2). I1a uses it with `ice.prescribed_speed@0`; I1b keeps the same code with `ice.mean_value@1`.
- Core API (C++ names bound by the implementation): `load(package)`, `reset(initial_state_id)`, `load_snapshot(file)`, `submit(InputCommand)`, `advance(n)`, `advance_until_angle(θ_target)`, `step_angle(Δ)`, `snapshot()`, `event_log(range)`, `state_hash()`, `describe()`. Clock interface for TimeControl so tests can drive a synthetic clock.
- Kinematics (piston, rod, valve lift, cam angle) are pure functions of θ and package geometry, so the view and the simulation cannot disagree. A valve moves along its own inclined axis (rev 14, ART2b): pose origin = seat − axis·lift(θ), with `axis` and `seat` taken from that valve node's glTF extras (§9 (ii)).

## 3. Vehicle package format (v0.2.0)

`packages/<id>/vehicle.json`. Validate against the JSON Schema before loading. On failure keep the previous vehicle and report every error.

```json
{
  "format": "vss.vehicle",
  "format_version": "0.2.0",
  "id": "bnr34_vspec2_2000",
  "version": "0.1.0",
  "display_name": "Nissan Skyline GT-R V·spec II",
  "variant": { "year": 2000, "market": "JDM", "chassis": "BNR34", "trim": "V·spec II", "drivetrain": "AWD" },
  "units": "SI",
  "parameters": "../../data/BNR34.engine.params.json",
  "capabilities": ["propulsion.ice", "ice.inline", "ice.cylinders:6", "ice.cycle:four_stroke",
                   "ice.turbo:parallel_twin", "ice.intercooled", "test.dyno_load",
                   "view.engine_cutaway", "planned:control.brake", "planned:driveline"],
  "components": [
    { "id": "pedals",  "type": "controls.pedals@1" },
    { "id": "ecu",     "type": "ecu.basic_ice@1" },
    { "id": "dyno",    "type": "dyno.absorber@1" },
    { "id": "engine",  "type": "ice.mean_value@1" },
    { "id": "vehicle", "type": "vehicle.static_stub@1" }
  ],
  "connections": [
    { "from": "engine.crank", "to": "dyno.shaft", "kind": "rot" }
  ],
  "initial_states": { "idle_warm": "states/idle_warm.json", "engine_off": "states/engine_off.json" },
  "geometry": { "file": "assets/<model file>", "bindings": "bindings.json" },
  "camera_targets": { "vehicle": "…", "engine": "…", "cylinder:1": "…" },
  "sources": "../../data/BNR34.engine.params.json#/sources"
}
```

- **No `events` field (C2.15)**: event angles come only from the package's parameter file in data/: the valve open angles and durations, and the spark phase, per the cylinder phasing. The loader computes them once at load. There is no events.json.
- **`idle_warm` (C2.15)**: generated by a recorded vss_cli scenario from `engine_off` and a start, until validation's steady criterion holds (5 rpm, 0.1 kPa). The scenario and its H are recorded next to the state file.
- **State validity at load (R3f-L1, rev 8)**: `reset` and `load_snapshot` refuse a state whose `I_idle` lies outside [idle_bypass_area_min − idle_bypass_area_base, idle_bypass_area_max − idle_bypass_area_base], with a message naming that range and the value found. No state reached by the rev-7 idle PI lies outside it, so this only catches hand-edited or foreign files.
- **State validity at load: the load-time state check (contract C2.26; R11c note, architect ruling, rev 9; rev 10 A9; named in rev 11)**: `reset` and `load_snapshot` also refuse a state that no accepted tick could have ended in. Two kinds of invariant are checked once on the loaded state, for the components the package has:
  - the **fault-guard invariants**, i.e. the fault guard's state tests (§5.1): any carried value non-finite, ω > 2π·9,000/60 rad/s (overspeed), or p_m < plenum_pressure_floor;
  - the **clamp invariant** (§5.1, ω clamp at every substep end): ω < 0 is refused. This is not a guard test: a tick never faults on ω < 0, the clamp sets it to 0.
  - The message names the field, the limit and the value found.
  - **What reaches the check (rev 14, R23 L3).** From a file, neither invariant on ω < 0 nor the non-finite test is reachable. The state schema has `omega` `minimum 0`, so a file with ω < 0 is refused by the schema under both loaders. JSON has no NaN or Inf, and the parser refuses an overflowing number such as 1e400 (nlohmann error 406, which does not name the field). Both checks are a second line of defence for **in-memory** states: test code that builds a state and calls the check directly (`core/tests/test_state_check.cpp`). Hook 16 injects faults during a run and never builds a loaded state (rev 14.1, R31-N1). Overspeed and the plenum floor are reachable from files.
  - **θ range (rev 14, R23 N2).** `theta.frac` must satisfy 0 ≤ frac < 2π, with 2π the core's `kTwoPi` (`core/include/vss/angle.hpp`), the representation of §5.2. A file outside it is refused. Today `frac: 1e300` loads and runs, through an out-of-range int64 cast (undefined behaviour), and `frac: 7.0` loads silently as rev + 1. **Where the check sits (rev 14.1, R31-L3, lead ruling; vss-build, I2-1b):**
    - **Schema.** `"frac": {"minimum": 0, "exclusiveMaximum": 6.283185307179586}`. The core's validator (`core/src/schema.cpp`) does not support `exclusiveMaximum` today and reports any unsupported keyword, so vss-build adds the keyword to the validator in the same change. Adding it to the schema alone would break every state load.
    - **Load check on the raw value.** The loader tests the raw JSON `theta.frac` **before** `from_parts` (`core/src/sim.cpp`), because `from_parts` normalises frac into [0, 2π), carrying any excess into rev. A check on the loaded `SimState` would see only the normalised value, and 1e300 reaches the undefined cast first.
    - **In memory.** A guard on `SimState` tests frac directly, for states built in code.
    - It is a representation rule, not part of the load-time state check, so hook 18 keeps it.
    - Endpoint tests: frac = 0, −0.0 and nextafter(2π, 0) accepted; 2π, nextafter(0, −∞), 7.0 and 1e300 refused.
  - Why refuse: every accepted tick ends inside these limits (§5.1 and the ω clamp), so such a state is hand-edited or foreign, the same case as R3f-L1. Accepting it would start a run outside the domain the hashes, the guard and the validation rely on. Without the check, a loaded ω above the limit faults at the first RHS evaluation of the first tick, so a bad file shows up as a run that halts at tick 0 instead of as a load error naming the field.
  - Tests (A9-M1): of the two R11b M-1 stage-only overspeed tests, only the **prescribed** one loads a state above the limit (ω = limit + 0.05 rad/s); it uses **hook 18** (C2.26, §9), a test-builds-only loader variant that skips the load-time state check (both kinds) and nothing else (the R3f-L1 and layout checks still apply). The **BNR34** test loads ω = limit − 0.465 rad/s (the stage-only crossing comes from the RK4 stages, not the start state), which the shipped loader accepts, so it keeps the normal `load_snapshot`. Hook 18 is compiled only with the test components, like hook 16, and is never in shipped builds.
  - Endpoint tests for the I2 freeze: ω = 2π·9,000/60 accepted; nextafter(limit, +∞) refused; ω = 0 and −0.0 accepted; nextafter(0, −∞) refused; p_m = floor accepted, nextafter(floor, −∞) refused; NaN, +Inf and −Inf in any carried value refused (A9-L3; ω = +Inf is refused as non-finite, before the overspeed test). The shipped loader refuses the prescribed M-1 state and accepts the BNR34 M-1 state; hook 18 accepts both.
  - The core does not check this yet; queued with R3f-L1 for the first I2 code freeze (vss-build).
- **When it is written (C2.2, R3 A-a)**: this BNR34 manifest is written in **I1b**, from the names in this revision. I1a builds and tests the loader against test packages only (§11).
- **Parameters (L12)**: one parameter file per package, referenced in place (contract §4). Each component type declares the parameter ids it requires. The loader resolves ids in the file's `parameters` array and refuses the package if one is missing, giving the type and id. There are no URI fragments for parameters. The only JSON Pointer is `#/sources` (RFC 6901), which points at the source register.
- Required ids per type, from params rev 2026-12-30.7 (rev .6's ids plus `idle_bypass_area_min`, added in rev .7):
  - `ice.mean_value@1`:
    - geometry: displacement, bore, stroke, rod_length, firing_tdc_offsets, cam_ratio, intake_* and exhaust_* events, valve_lift_profile_shape;
    - inertia and volumes: engine_inertia, intake_volume_post_throttle, charge_temperature, ambient_*, gas_constant_air, gamma_air;
    - air path: throttle_effective_area_max, flow_regularisation_ratio;
    - combustion: fuel_lhv, afr_*, indicated_efficiency_*, fmep_coeffs, friction_fade_rpm, volumetric_eff_table;
    - turbo: turbo_* and boost_limit_wastegate;
    - other: starter_torque, starter_cutout_rpm, plenum_pressure_floor.
  - `ecu.basic_ice@1`: idle_speed_target, idle_pi_gains, idle_bypass_area_base, idle_bypass_area_max, **idle_bypass_area_min** (params rev 2026-12-30.7, engineering rev 7 §4.4; load-time check **0 < A_min < A0 < A_idle,max**, all strict, C2.23, rev 8), idle_active_pedal_max, **idle_pi_stall_rpm** (params rev 2026-12-30.6, engineering rev 6 §4.4), rev_limit_fuel_cut, rev_limit_hysteresis.
  - `dyno.absorber@1`: none from the vehicle file. Its core constants come from engineering rev 3 §4.5 (K_p = 21.6 N·m/(rad/s), K_i = 720 N·m/(rad/s·s), T_max = 600 N·m, constant_torque ramp 0.2 s) and are recorded in the package version.
  - `controls.pedals@1` and `vehicle.static_stub@1`: none. Ramp times are core constants (contract §3.2).
  - `ice.prescribed_speed@0` (test only): its constants are in the test package (ω_idle = 94.25 rad/s, k = 600 rad/s, τ = 0.2 s; contract §5).
- `type` names an implementation **and its interface version**. Unknown types or major versions are refused with a message. **Version `@0` marks a test component** (§9).
- **Ports**: energy connections use typed ports: `rot` (torque N·m, speed rad/s) now; `elec` (V, A), `hyd` (Pa, m³/s) and `heat` (W, K) later. One side writes the effort, the other the flow.
- **Controls from components**: each component type declares the driver controls it consumes. `engine` consumes the accelerator and ignition; `dyno` consumes the dyno mode and setpoint. The UI shows only consumed controls. `planned:*` capabilities are shown as unavailable. An EV package (`motor.*`, `battery.*`) has no ignition or combustion controls because no component consumes them. No brand or label checks.
- **Bindings**: e.g. `{ "node": "piston_3", "drive": "kin.piston_s", "args": { "cyl": 3 }, "axis": "-Z", "unit": "m" }`. Pivots must match the engineering axis definitions.

## 4. ENG-001 signal contract (one writer each)

`tick` = updated every tick; `event` = on change. All signals are in every snapshot.
- **Snapshots are generic (C2.17, I1b)**: core.snapshot builds each snapshot from this single-writer table. Every signal in the table is present. TimeControl fills its four `sim.*` signals; the components and core services fill the rest. A ctest checks that the snapshot's signal set equals the table.
- `sim.fault` is in core.sched's writer list, so no package component may write it; the loader refuses a package that declares it.
- `describe()` is in the core API as `Sim::describe()`, returning JSON (the package, components, signals, n_sub and its source, λ_max, hash_layout and the test switches). `vss_cli --describe` prints it.

| Signal | Writer | Readers | Unit | Sign / range | Rate | In hash (§7) |
|---|---|---|---|---|---|---|
| `in.key_w` | core.input | pedals | bool | | event | yes (pedal state) |
| `in.accelerator_analog` | core.input | pedals | 1 | 0…1, per-tick peak hold | tick | yes |
| `in.ignition` | core.input | pedals | enum | off / start / run | event | yes |
| `in.dyno_mode`, `in.dyno_setpoint` | core.input | dyno | enum; N·m or rpm | ≥ 0 | event | yes |
| `driver.accelerator` (p) | pedals | engine, ecu, UI | 1 | 0…1 | tick | yes |
| `driver.ignition` | pedals | engine, ecu, UI | enum | off / start / run | event | yes |
| `ecu.idle_area` | ecu | engine | m² | A_min…A_idle,max (rev 7) | tick | yes (via I_idle) |
| `ecu.fuel_cut` | ecu | engine, UI | bool | ignition off or limiter | tick | yes |
| `ecu.limiter_active` | ecu | UI (warning) | bool | | event | yes |
| `ecu.idle_active` | ecu | UI | bool | | event | derived |
| `dyno.T_load` | dyno | engine, UI | N·m | 0…600; 0 when ω = 0 | tick | yes (mode, setpoint, PI) |
| `engine.theta` | **core.crank** | kinematics, core.events, UI | rad, unwrapped | non-decreasing, at substep level | tick | yes (rev, frac) |
| `engine.omega` | speed source (`engine`) | all | rad/s | ≥ 0 | tick | yes |
| `engine.p_manifold` | engine | ecu, UI | Pa abs | ≥ floor (1 kPa, else fault); may exceed p_boost (reverse flow) | tick | yes |
| `engine.p_boost` | engine | UI | Pa abs | p_amb…p_amb + 1.2e5 | tick | yes |
| `engine.mdot_air` | engine | UI | kg/s | signed (reverse < 0) | tick | derived |
| `engine.turbo_speed[front, rear]` | engine | UI | rpm | ≥ 0, **illustrative** | tick | derived |
| `engine.T_indicated`, `engine.T_friction`, `engine.T_pump`, `engine.T_start` | engine | UI, validation | N·m | ≥ 0 magnitudes | tick | derived |
| `engine.T_brake` | engine | UI, dyno | N·m | T_ind − T_fric − T_pump | tick | derived |
| `engine.P_brake` | engine | UI | W | T_brake·ω | tick | derived |
| `engine.W_ind`, `W_fric`, `W_pump`, `W_load`, `W_start`, `W_clamp` | engine | validation (engineering D4) | J per tick | ≥ 0 | tick | derived |
| `vehicle.speed` | vehicle (stub) | UI | m/s | ≡ 0 until a driveline exists | tick | no (constant) |
| `sim.tick`, `sim.time` | core.sched | all | count; s | monotonic | tick | tick: yes |
| `sim.fault` | **core.sched** | UI (error), validation, CLI | enum | none / nonfinite / plenum_floor / overspeed | event | no (terminal, §5.1) |
| `sim.rate`, `sim.paused`, `sim.theta_star` | core.timectl | UI | 1; bool; rad | sim.rate keeps the selected rate while paused (C2.17) | event | **no** |
| `sim.behind_realtime` | core.timectl | UI (warning) | bool | | event | no |
| `events.*` {tick, frac, cyl, kind} | core.events | UI, log | | | event | yes (detector state) |

"Derived" means computed from hashed state, so it is not hashed separately. In the I1a test package, only `in.*`, `driver.*`, `engine.theta`, `engine.omega`, `sim.*` and `events.*` exist.

### 4.1 Worked single-writer check, BNR34 manifest v0.1.0 (on paper)

Writers allowed: the core services from §2, plus manifest components pedals, ecu, dyno, engine and vehicle.

| Writer | Signals written | Count | Declared? |
|---|---|---|---|
| core.input | in.key_w, in.accelerator_analog, in.ignition, in.dyno_mode, in.dyno_setpoint | 5 | core service ✓ |
| core.timectl | sim.rate, sim.paused, sim.theta_star, sim.behind_realtime | 4 | core service ✓ |
| core.sched | sim.tick, sim.time, sim.fault | 3 | core service ✓ |
| core.crank | engine.theta | 1 | core service ✓ |
| core.events | events.* | 1 | core service ✓ |
| pedals | driver.accelerator, driver.ignition | 2 | component ✓ |
| ecu | ecu.idle_area, ecu.fuel_cut, ecu.limiter_active, ecu.idle_active | 4 | component ✓ |
| dyno | dyno.T_load | 1 | component ✓ |
| engine | omega, p_manifold, p_boost, mdot_air, turbo_speed[front], turbo_speed[rear], T_indicated, T_friction, T_pump, T_start, T_brake, P_brake, W_ind, W_fric, W_pump, W_load, W_start, W_clamp | 18 | component ✓ (speed source) |
| vehicle | vehicle.speed | 1 | component ✓ |
| **Total** | | **40** | |

- **Duplicates: none.** Each of the 40 names appears in exactly one row. Each turbo_speed element and each W_* term is counted as one signal; `events.*` counts as one stream. Rev 2 said 37 but its own table held 39 (R3 A-c). `sim.fault` makes 40.
- `engine.theta` keeps its name but its writer is core.crank, not the engine component (C2.10). The loader's single-writer check uses the writer column, not the name prefix.
- Every reader's input has a writer:
  - engine reads driver.accelerator, driver.ignition, ecu.idle_area, ecu.fuel_cut and dyno.T_load;
  - ecu reads driver.accelerator, driver.ignition, engine.omega and engine.p_manifold;
  - dyno reads in.dyno_* and engine.omega;
  - pedals reads in.*;
  - core.crank reads the speed source's ω stage values;
  - core.events reads engine.theta and engine.omega from core.crank.
- Read order within a tick follows §2 (pedals → ecu → dyno → substeps [speed source + core.crank + core.events] → vehicle). ecu and dyno read engine state from the end of the previous tick, which is the zero-order hold.
- I1a test package (`pedals` + `ice.prescribed_speed@0` with id `engine`): 5 + 4 + 3 + 1 + 1 + 2 + 1 (engine.omega) = **17** signals, one writer each.

## 5. Time stepping

### 5.1 Integration scheme (closes R1 H1 with engineering §5)
- **Requirement**: the engineer's bound over all reachable states (regularised flow) is |λ| ≤ λ_max ≈ 7.33e3 s⁻¹ (7,325; engineering rev 5 §5.1, with η_v,max). Explicit RK4 is stable for |λ|·h ≤ 2.785 and accurate (no sign-flipping, R(z) > 0) for |λ|·h ≤ about 1.5.
- **Scheme**: per 1 ms tick, run **n_sub classical RK4 substeps** of h = dt/n_sub on the speed source's continuous states (BNR34: ω, p_m, p_b; I1a: ω). θ is carried along by core.crank (§5.2). All controller outputs and inputs are held for the whole tick.
  - **Load-time n_sub = max(8, ⌈λ_max·dt / 1.0⌉)**, computed once at package load from the parameter file. λ_max = √(R·T_c)·(A_max + A_idle,max)/V_m · k_reg + η_v,max·V_d·N_fault/(120·V_m), with k_reg = Ψ(r_lin)/(1 − r_lin) and N_fault = 9,000 rpm.
  - For BNR34: λ_max ≈ 7.33e3 s⁻¹ ⇒ n_sub = 8, h = 0.125 ms, |λ|·h ≤ 0.916, R(−0.916) = 0.40.
  - For the I1a test package (no plenum), λ_max = 1/τ = 5 s⁻¹ ⇒ n_sub = 8 by the max(8, …) rule (contract C2.9). The frozen I1a fixes n_sub = 8 at load; computing λ_max from the package is I1b (C2.15, §11).
  - If a package change raises λ_max (e.g. V_m −50 % ⇒ 1.46e4 s⁻¹), n_sub rises to 15. The choice is deterministic because it depends only on the package.
- **Test override (hook 14, C2.7)**: test builds accept `--n-sub <n>` (n ≥ 1). It replaces the load-time value for that run; both crank and engine use it. It is recorded in the replay header as `n_sub` with `n_sub_source: "override"`. V-09 A uses it for its step ladder; V-12 a uses it for the crank integrator. Shipped builds refuse the flag.
- n_sub, its source and h are recorded in the replay header and the run record. V-09 runs at dt, dt/2 and dt/4 use the load-time rule unless overridden, so h shrinks with dt.
- **Why this one**:
  - It is one fully coupled integrator with no operator splitting, so V-09's smooth sub-case (engineering §5.3) should show order 4.
  - Steady states are exact fixed points, which matters for V-10 calibration.
  - There are no iteration counts or tolerances that could differ between runs.
- **Rejected alternatives**:
  - Backward Euler with Newton on p_m: first order, and needs an iteration policy.
  - Quasi-static p_m: it would delete the real filling dynamics at idle and light load (τ = 29–168 ms, engineering §5.1).
  - Exponential Rosenbrock–Euler on p_m split from the other states: the splitting is first order.
- **Not permitted (R3 A-d)**: an implementation may not switch to exponential-Euler or any other scheme on its own initiative, not even for performance. A switch needs **all** of: a new ADR revision naming the scheme and its declared order; a V-09 recheck including sub-case C (WOT stiffness) and the ladder of sub-case A; and a fresh delivery review. Until then, a substep cost over budget is reported as a performance finding, not worked around.
- **ω clamp and θ monotonicity, per substep (R3 A-b, engineering rev 3 §4.1).** At the end of **each** substep, core.crank applies:
  1. If the speed source's integrated ω_u < 0: set ω = 0, set that substep's Δθ = 0 (θ held), and hand ½J·ω_u² back to the speed source, which adds it to W_clamp.
  2. Else if the substep's Δθ < 0 (possible only through negative stage values): Δθ = 0.
  3. So θ is non-decreasing at every substep end, and ω ≥ 0 at every substep end. The next substep starts from the clamped ω.
  - The prescribed-speed law never drives ω below its target from above zero, but core.crank applies the same rule to it.
- **Non-smooth points** (engineering §5.3) are not located. The flow-function kinks (r_lin, r = 1) are handled by the small substep, and controller switches happen only at tick boundaries.
- **Fault guard (R3 A-c, engineering rev 3 §4.2, §4.7).** A tick is **rejected** if, in any RHS evaluation or at any substep end:
  - a state or output is NaN or Inf (`nonfinite`);
  - p_m < plenum_pressure_floor (`plenum_floor`);
  - ω > 2π·9,000/60 rad/s (`overspeed`).
  - Then core.sched restores the full state saved at the start of the tick (one copy of the carried state per tick), sets `sim.fault`, and enters the halted state. `advance`, `advance_until_angle` and `step_angle` then return status "faulted" and run no tick, until `reset` or `load_snapshot` clears the fault.
  - No value is ever silently clamped to the floor or the speed limit.
  - Because no tick runs after a fault, `sim.fault` cannot affect a later hashed state, so it is not hashed. The last hash is that of the last accepted tick. The fault, its tick and its reason are recorded in the **replay body only** (`{tick, fault, reason}`, §7.1). The event log has no fault kind (validation ruling, A6).

### 5.2 Unwrapped angle (core.crank)
- Store `rev: int64` and `frac: float64 ∈ [0, 2π)`. A loaded state must already satisfy this (§3, rev 14, R23 N2).
- Per substep, core.crank computes Δθ from the **same RK4 stages** as ω: Δθ = (h/6)·(ω₁ + 2ω₂ + 2ω₃ + ω₄), where ω_i are the stage values of the speed source's ω. It then applies §5.1's monotonicity rule and adds Δθ into frac, carrying whole revolutions into rev. θ is a pure integral of ω, so the coupled RK4 is unchanged by carrying it separately.
- The cycle phase is (rev mod 2)·2π + frac.
- core.crank has no state other than (rev, frac). It works with any speed source.

### 5.3 Angle events
- After each substep, find event angles e (per cylinder, computed at load from the data/ parameters, §3) with θ_start < e + 4πk ≤ θ_end. A clamped substep has θ_start = θ_end and so contains no event.
- Locate the crossing inside the substep by cubic Hermite interpolation on (θ, ω) at both ends. Report it as (tick, fraction of the tick).
- Order: by fraction, then cylinder in firing order, then kind order (TDC, BDC, EVO, EVC, IVO, IVC, spark). The window is half-open (start, end], so an event exactly at the start of a step belongs to the previous step.
- **Simultaneous events (contract C2.12, R3b A-low-2)**: two events are simultaneous when their nominal angles within the 720° cycle are equal, meaning the same binary64 value computed from data/ after reduction mod 720°. The detector locates each distinct nominal angle once per tick and gives every event at that angle the **identical** fraction, so the tie order above always applies. There is no tolerance. Ordering by fractions that differ only by round-off is a defect.

### 5.4 Time control and stepping (contract §3.1, normative)
- Real time feeds an accumulator: acc += real_dt × rate; while acc ≥ dt run one tick. Rate ∈ {1, 1/4, 1/10, 1/100, 1/1000}. While paused, the accumulator is not fed and no ticks run. The `sim.rate` signal **keeps the selected rate** while paused, and `sim.paused` says whether ticks run (C2.17). At most 250 ticks per frame: the excess is dropped and `sim.behind_realtime` is raised. Ticks are never skipped or enlarged.
- **Running display**: interpolate between snapshot(m) and snapshot(m + 1) with α = acc/dt (m is the snapshot index, as below; n is the step counter). θ is interpolated with the same Hermite form; pressures and speeds linearly.
- **Pause**: θ* := core θ, θ*_base := θ*, n := 0. Δ is kept (C2.8).
- **step_angle(Δ)**:
  - If Δ differs from the current step size: θ*_base := θ*, n := 0, current Δ := new Δ. Then n := n + 1 and θ* = θ*_base + n·Δ. There is no running float accumulation.
  - The core then runs the minimum number of whole ticks so that θ_core(k_end − 1) < θ* ≤ θ_core(k_end), or zero ticks if θ* ≤ θ_core already. This tick minimality is the gating invariant.
  - The display shows kinematics(θ*). The view highlights only events with angle ≤ θ*.
- **Stopped or slow crank (C2.4–C2.6):**
  - If ω ≤ 0 when `step_angle` or `advance_until_angle` is requested, the call is **refused** with status "crank stopped". No tick runs, and θ*, θ*_base, n and Δ are unchanged.
  - Otherwise at most N(10 s) = round(10 s / dt) ticks run (10,000 at 1 ms). If θ* is still not reached, the call stops with status **"not reached"**, and θ* := core θ, θ*_base := core θ, n := 0 (Δ kept). The display is never ahead of computed state.
  - A fault during the call returns **"faulted"** (§5.1). The core restores the state from the start of the faulting tick, and then θ* := θ*_base := that core θ, n := 0 (Δ kept), the same bookkeeping as "not reached" (R3b A-low-3).
- **Advances while paused (C2.9):**
  - `advance(n)`: afterwards θ* := core θ, θ*_base := θ*, n := 0 (Δ kept).
  - `advance_until_angle(θ_target)` returning ok: θ* := θ_target, θ*_base := θ*, n := 0 (Δ kept), with tick minimality. On "not reached" the stopped/slow-crank rule applies; on "crank stopped" nothing changes.
- **Hook 3 return value** (contract C2.8 and C2.9; "faulted" bookkeeping per R3b A-low-3, with the fault guard in I1b per C2.15): every step and advance call returns {ticks run, core θ, θ*, status ∈ {ok, not reached, crank stopped, faulted}, θ*_base, n, Δ}.
- **Displayed sim time.** Running, the display shows interpolated state, at displayed sim time (m + α)·dt between snapshot(m) and snapshot(m + 1), where m + 1 is the latest completed tick (m is the snapshot index, not the step counter n). Paused, the displayed sim time is the core time t_core = tick·dt, also while kinematics(θ*) is shown; signals other than θ show core state (rev 12, R20 A-L3).
- **Resume**: θ* is discarded and the display returns to interpolated core state, with α = acc/dt (acc is not fed while paused). In displayed sim time this is a step **back** of (1 − α)·dt, **at most one tick** (α ∈ [0, 1), so 1 − α ∈ (0, 1]; it is exactly dt when acc = 0, a normal case under the synthetic clock), from t_core to t_core − (1 − α)·dt (rev 12, R20 O1; rev 11 wrongly said "a forward jump"; rev 13, R22 B-N2). **In the resume frame** the accumulator is fed again before the display is drawn, so the change observed in that frame is rate·real_dt − (1 − α)·dt, counted with the ticks that frame runs. It is negative only when rate·real_dt < (1 − α)·dt (slow motion or small synthetic frames). At 1× and 60 fps with dt = 1 ms it is at least +15.7 ms (rev 13, R22 B-N3). This holds unless the frame drops ticks under the 250-tick cap (`sim.behind_realtime`, §5.4); then the change is smaller by the dropped time (rev 14, R27 A-N4). In θ, after a plain pause or an `advance(n)` it is also a step back. After a step_angle or an `advance_until_angle`, the displayed θ may move either way by at most one tick of crank angle, because θ* lies in (θ_core(k_end − 1), θ_core(k_end)]. Displays that integrate over displayed sim time (the turbo wheels, engine_visual §2) use the signed change and do not clamp it. A monotonicity check across a pause and resume must allow this one step. Δ persists until a step of another size is requested.
- No step back (contract Q2).

## 6. Inputs (contract §3.2, normative)
This section restates the contract as the `core.input` and `pedals` per-tick algorithm. Where wording differs, the contract wins.
- Channels and events as in contract §3.2. Commands stamped for a tick apply in submission order.
- **Implied release_all (C2.8, C2.9)**: core.input turns `focus_lost` and `device_disconnected` into a release_all at **their own position** in the tick's submission order. A second release_all in the same tick changes nothing. A release_all stamped for a later tick is a separate, real release.
- **Pedal**: p = max(analog_applied, ramp(key)). The key ramp runs 0 → 1 in 0.15 s and 1 → 0 in 0.10 s, linear, advanced once per tick in `pedals`: the press tick already adds dt/0.15, and the release tick already subtracts dt/0.10 (C2.6).
- **Key-down edge (C2.6)**: a false→true change of the raw `in.key_w`. The raw key state is tracked at all times, including through release_all, so an auto-repeat `true` is never an edge.
- **Edge latch**: a key_w press and release in the same tick keep the press for that tick, and the release is deferred to the next tick (carried state). So p > 0 for at least one tick.
- **Analog peak hold**: within one tick, `in.accelerator_analog` applies the maximum value received that tick. The last value received is carried and applies from the next tick.
- **release_all**, explicit or implied, applies **at the tick it is stamped for**:
  - p = 0 for that **whole tick**, whatever the command order. Neither the edge latch nor the peak hold overrides it. The ramp is reset and analog = 0.
  - Commands stamped for that tick but submitted **before** the release_all are discarded **only if they are pedal-source commands** (`in.key_w` as pedal input, `in.accelerator_analog`; contract C2.11, review R6 L2). The raw key state is still tracked. `in.ignition`, `in.dyno_mode` and `in.dyno_setpoint` apply in submission order as usual.
  - Commands submitted **after** it in the same tick are judged against the latch:
    - a key-down edge re-arms the key and takes effect from the next tick;
    - analog values are ignored until a value < 0.05 re-arms the trigger, and later values then take effect from the next tick. The next tick applies the last value received, not the peak.
  - In later ticks: the key stays latched off until a new key-down edge. The analog source stays latched off until a value < 0.05 arrives; that value is itself applied, and later values apply normally.
- `focus_regained` changes nothing by itself.
- **Adapter rules (contract C2.10, C2.13, C2.14 and C2.16; binding for I2; values declared in design/ENG-001_ui.md §4.1)**:
  - (C2.10) Every key-down, key-up and analog change is submitted, stamped for the current tick, in arrival order. A held flag is never sampled once per frame.
  - (C2.10) `focus_lost` and `device_disconnected` are sent once per occurrence, and the adapter sends no release_all of its own.
  - (C2.10) A fresh pointer press or slider key submits 0, then the value. A gamepad trigger re-arms only when it physically drops below 0.05.
  - (C2.13 a) Right after `focus_lost`, the adapter submits key-up (`in.key_w` = false) for every key it believes held. A key still held on return stays off until it is pressed again.
  - (C2.16, replacing the analog half of C2.13 a) After `device_disconnected`, the adapter submits **nothing** for that device's analog controls. It only resets its last-submitted value, so the next real reading is submitted and must itself drop below 0.05 to re-arm.
  - (C2.13 b) Analog changes are compared with the last value *submitted*. An exact 0 is submitted inside the rest dead zone.
  - (C2.14 c) OS auto-repeat (echo) key-downs are never submitted.
  - (rev 14; D9 About sheet, R27 B-L3) **Opening the About sheet** counts as a focus loss for the simulation. The adapter submits exactly what it submits on `focus_lost`: the `focus_lost` command (so core.input applies the implied release_all at its position) and, per C2.13 a, key-up for every key it believes held. While the sheet is open, the adapter submits no simulation input. On close, a key still held stays off until it is pressed again. The UI keys that stay live while the sheet is open are product_designer's (D9 rev .2).
    - (rev 14.1, R31-N3) A **real** window `focus_lost` or `focus_regained` that happens while the sheet is open is still submitted, once per occurrence (C2.10). A second release_all changes nothing.
    - **Close** submits nothing: no `focus_regained` for the sheet. Inputs resume with the next real change, under the C2.13 a and C2.16 re-arm rules.
    - **Pause and resume** are contract §3.2 time controls, not channel inputs. D9 rev .2 makes no time-control key live while the sheet is open (Space is inert there), so none is submitted. If a later design keeps one live, it is submitted as usual.
    - A recording cannot tell an About-sheet `focus_lost` from a window blur. That is acceptable: the core treats both the same.
  - (C2.14 d, C2.16) The adapter declares its analog change threshold ε (0.001) and rest dead zone (raw < 0.02). Validation gates |p(k) − control(k)| ≤ ε on every tick of a release, with control(k) the dead-zoned value.
  - (C2.14 e) Hook 15, I2 test builds only: a scripted stream of OS-level events replaces real input, so V-03 g and i1–i6 run headless (hook 15, §9).
- Pause does not block input: commands are stamped with the next tick to run and apply when it runs.
- Pedal state carried between ticks (all hashed, §7.2 row 11): key_raw, key_down, ramp, deferred_release, analog_applied, analog_carry, analog_latched, key_latched.

## 7. Recording, replay and state hash

### 7.1 Replay file
JSON lines.
- **Header**: `{format:"vss.replay", format_version, core_build_id, package_id, package_version, package_hash (SHA-256 of the canonical package files and the parameter file), hash_layout, dt, n_sub, n_sub_source ("load" | "override"), lambda_max, test_switches (hook 12 flags in force, [] in shipped builds), initial_state_id, initial_state_hash, seed}`.
- **Body**: `{tick, channel, value}` records, plus `{tick, hash_layout, hash}` every 100 ticks (the CLI can emit every tick with `--hash-every 1`), plus `{tick, fault, reason}` if a fault halts the run.

### 7.2 State hash H(k) (contract §1 and §3.3, normative)
- 64-bit FNV-1a over canonical little-endian bytes. **Every reported hash carries its `hash_layout`** (CLI line, replay record, snapshot field, `describe()`). The layout number is not part of the hashed bytes: contract §1 starts the bytes at tick. Hashes with different layouts are never compared (contract §3.3).
- **Encodings**:
  - integers: int64;
  - reals: IEEE-754 binary64, with −0.0 written as +0.0 (NaN cannot occur, because the fault guard rejects it);
  - bools: uint8 0/1;
  - enums: uint8 with the codes listed.
- **Layout 2 (I1b, BNR34), field by field, in contract §1 order:**

  | # | Field | Encoding |
  |---|---|---|
  | 1 | tick | int64 |
  | 2 | θ | rev int64, frac binary64 |
  | 3 | ω, p_m, p_b | 3 × binary64 |
  | 4 | turbo states | none in ENG-001 (zero length; p_b is the lumped turbo state) |
  | 5 | idle PI integrator I_idle | binary64 |
  | 6 | limiter state (cutting), fuel_cut flag | 2 × uint8 |
  | 7 | dyno mode (0 none, 1 constant_torque, 2 constant_speed, 3 fan), setpoint (SI, converted by the dyno component when applied: N·m for constant_torque, rad/s for constant_speed, k_fan in N·m·s²/rad² for fan; engineering rev 6 §4.5; on mode entry it is reset to that mode's default, contract C2.18: 0, 0, ω at entry, k_fan(392)), PI integrator | uint8, binary64, binary64 |
  | 8 | ignition (0 off, 1 start, 2 run) | uint8 |
  | 9 | engine_on | uint8 |
  | 10 | dyno load-ramp progress (0…1) | binary64 |
  | 11 | pedal state, 8 fields in this order (R6 L3, R3b A-low-1; see the mapping below) | uint8, uint8, binary64, uint8, binary64, binary64, uint8, uint8 |
  | 12 | event-detector state: next crossing index per cylinder in **cylinder-number order 1…6** × 9 slots (TDC 0°, TDC 360°, BDC 180°, BDC 540°, EVO, EVC, IVO, IVC, spark), as implemented (R6 L3). Layout 2 keeps this order. | 54 × int64 |
  | 13 | RNG state: splitmix64(seed) at load, or `rng_state` from the initial state file. Last hashed field (R3b A-e). | uint64 |

- **Row 11 fields and mapping to the contract §1 names** (order as in core/include/vss/sim.hpp `visit_hashed`):

  | Order | Field | Encoding | Contract §1 name |
  |---|---|---|---|
  | 1 | key_raw | uint8 0/1 | raw key state |
  | 2 | key_down: logical key state driving the ramp | uint8 0/1 | raw key state (split out: the release can lag the raw key by the edge latch) |
  | 3 | ramp | binary64 | ramp value |
  | 4 | deferred_release | uint8 0/1 | deferred key release |
  | 5 | analog_applied | binary64 | applied analog value |
  | 6 | analog_carry | binary64 | analog carry-over |
  | 7 | analog_latched | uint8 0/1 | analog re-arm state |
  | 8 | key_latched | uint8 0/1 | key release latch |

- **Layout 1 (I1a)**: the same encodings, keeping only the fields that exist in the I1a test package (`pedals` + `ice.prescribed_speed@0`):
  - 1 tick; 2 θ; 3 ω only; 8 ignition; 11 pedal state; 12 event-detector state; 13 RNG state.
  - That is 68 fields: tick, θ.rev, θ.frac, ω, ignition, 8 pedal fields, 54 event slots, rng. This matches the code (R3b A-e).
  - If validation's I1a fixture contains further §1 fields, they are hashed in §1 order (contract §3.3).
- **Rule**: every value carried from one tick to the next that can affect a later state is hashed. If the implementation adds carried state (a cached controller output, for example), it must add it to the hash and to this list, and raise `hash_layout`.
- **Excluded**:
  - sim.rate, sim.paused, θ*, θ*_base, n and Δ;
  - the pending input queue (only commands stamped for ticks not yet run);
  - sim.fault (terminal, §5.1);
  - test switches (they are in the replay header);
  - camera, selection and all UI state.
  - So pause, rate changes, stepping bookkeeping and camera movement never change H(k).
- Determinism: same build, same machine and same package hash ⇒ bit-identical H(k). Cross-machine comparison is informational (contract Q5). An incompatible package or core major version is refused with a message naming both versions.

## 8. Performance budget (reference PC: i7-12700H, RTX 3060 Laptop, 1080p, 60 fps)

| Item | Budget | Estimate for the rev 3 scheme (to be measured) |
|---|---|---|
| One RHS evaluation (flow function with 2 pow + sqrt, table lookups) | — | ≈ 0.15 µs |
| Per tick: 8 substeps × 4 RHS + crank + events + controllers + state copy + hash | ≤ 20 µs target, ≤ 100 µs hard | ≈ 6 µs |
| Sim per frame at rate 1 (≈ 17 ticks) | ≤ 0.5 ms target, ≤ 2 ms hard | ≈ 0.1 ms |
| Catch-up worst case (250 ticks) | ≤ 5 ms | ≈ 1.5 ms |
| Snapshot + interpolation | ≤ 0.1 ms | |
| Render + UI | ≤ 12 ms | |

The estimates are unmeasured. Measure with a headless benchmark (10⁶ ticks, `vss_cli --bench`) and in-app frame timing, then report on the named hardware. Over budget is a finding for review, never a reason to change the scheme without a new ADR revision (§5.1).

## 9. Test builds, hooks and seams
- Hooks are listed in number order (rev 11). Hook numbers not listed here are defined in the contract and the validation cases; this section lists the hooks the architecture defines or constrains.
- **Hook 3**: step and advance calls return the record in §5.4.
- **Hook 12 (C2.6 names), test builds only, per run**:
  - `--freeze-idle-pi`: the idle PI integrator and output are held at their values in the loaded fixture;
  - `--no-limiter`: the fuel-cut limiter never cuts;
  - `--freeze-dyno-pi`: the dyno PI integrator and output are held at fixture values.
  - The flags in force are written to the replay header (`test_switches`). Shipped builds refuse them.
- **Hook 13 (C2.28, C2.29; I2, app test builds only), field list (validation proposal 13a; systems_architect owns this list, its names, key order and schema tag, C2.29)**: a scripted UI driver plus an in-app readout. Never in shipped builds.
  - **Driver (writes, through the normal path only; A10-L1).** It issues the actions a person could: navigation (select, deeper, up one level, home); the view-option toggles by name (`translucent`, `section`, `hood_open`, `schematic`); `set_reduced_motion` (on or off, through the in-app reduced-motion toggle, ui.md §5) and the text size control; orbit, pan, zoom; and the inputs of §6. Every action goes through the same UI handlers and the input adapter (§6) as a real event. The driver has no other write path into Sim, no access to Sim state, and does not change what is rendered except as those actions would.
  - **Clock (rev 12, R20 B-N1).** Separately from those actions, a hook 13 run may use the hook 9 synthetic clock. It replaces the real_dt source of the §5.4 accumulator, nothing else; ticks still run only through TimeControl. It is not an action a person could issue and is not a Sim write.
  - **Readout (only reads).** One JSON object per rendered frame, written as JSONL. Nothing in it writes sim state or changes what is rendered.
  - **Format.**
    - Keys appear in the order below. The first key is `schema`: `"hook13/1"`. A change to names, order or meaning bumps it.
    - Numbers (exhaustive, rev 13, R22 B-N1):
      - `%.9g`, which round-trips float32: values that are float32 in Godot. These are transform components (`origin`, `basis`, camera `target`), `azimuth_deg`, `elevation_deg`, `distance_m`, `materials` parameter values, and the components of every `color`.
      - Integers are printed as JSON integers: `frame`, `tick`, `counters_frame`, `theta_display.rev`, `selection.cylinder`, `cyl`, `first_frame`, `last_frame`, particle `count`, and the renderer counts (rev 14, R27 A-N2).
      - **Every other number is printed with `%.17g`**. Examples: `sim_time`, `display_sim_time`, `alpha`, `rate` (that is, `sim.rate` in (i)), `theta_display.frac` and `deg`, `event_deg`, `hood_angle_deg`, `driving_value`, `particles.rate`, `cpu_ms_render_ui`, `gpu_ms`, `text_scale`. `%.17g` of a float32 widened to double is also exact.
    - Positions are in Godot metres, world frame, Y-up.
    - A transform is `{origin: [x, y, z], basis: [M00, M01, M02, M10, M11, M12, M20, M21, M22]}`. M is row-major 3×3 with world = M·local + origin; M's columns are Godot's basis.x, basis.y and basis.z. No quaternion.
  - (i) `frame` (int, from 0), `tick` (latest completed tick), `sim_time` (= tick·dt, from the core, not wall time), `H` (16 lowercase hex chars, H(tick)), `paused` (bool, `sim.paused`), `rate` (`sim.rate`), `behind_realtime` (bool, `sim.behind_realtime` of **this frame's** tick run, the run that produced `tick`; not frame − 1 as in (x); rev 14.1, R31-L2; rev 14.2, R34-N6). This is the raw signal, not the D9 warning with its hold, which is (iv-c).
  - (ii) `nodes`: {name: transform | `{missing: true}`}. The key set is fixed from I2-1; nodes not built yet are `{missing: true}`.
    - Names: `piston_1`…`piston_6`, `rod_1`…`rod_6`, `crank`, `cam_intake`, `cam_exhaust`, `turbo_wheel_front`, `turbo_wheel_rear`.
    - The 24 valves: `valve_in_<cyl>_a`, `valve_in_<cyl>_b`, `valve_ex_<cyl>_a`, `valve_ex_<cyl>_b`. Suffix `a` is the valve of the pair nearer the cylinder-1 end of the head; `b` is the other.
    - **Engine frame (rev 14; lead ruling on R26, technical_artist ART2b).** The `engine` node's local frame equals the car frame: `engine` and `engine_mount` have identity rotation. The front of the engine (timing-belt end) is local −Z. Y is up. +X is the intake side (the car's right). This is the same in glTF and in Godot. It **intentionally** deviates from the glTF 2.0 asset convention (front +Z), to match Godot's −Z forward. No importer option should "fix" it (rev 14.1, R31-N6).
    - **Crank sign.** +θ is a right-hand rotation about +Z of `engine` (glTF extras axis [0, 0, 1]). So seen from the front, looking along +Z, the crank turns **clockwise**, as data/ `rotation_direction` states. `crank`, the rods' crank-end motion and both cams use the same axis. The cams turn +θ/2. The turbo wheels keep their own signed speed, unchanged.
    - **Valve pose (rev 14, ART2b).** Valves are not vertical. Each valve node's extras carry its own unit `axis` (inclined, pointing at its cam centre; 15.8° per side in ART2b, mirror-symmetric, the two valves of a pair parallel) and its `seat` (the closed position). Its pose is origin = seat − axis·lift(θ), with lift from §3's kinematics. The rotation is constant. V-17 checks each valve against this rule.
    - **Static engine nodes** are not in `nodes`, because their transforms never change. They lie under `engine` and count in (x). They include `coil_cover` (class coil_cover), `front_drive` (class drive) and `hoses` (class hose) (rev 14, ART2b). Each of those has a `<name>_LOD1` sibling switched by visibility range, so the static visibility-range pairs go from 8 to 11. The full list is in the art sync manifest (technical_artist).
    - `camera`: transform plus `target` (orbit pivot [x, y, z]), `azimuth_deg`, `elevation_deg`, `distance_m`.
  - (iii) `theta_display`: {`rev`, `frac`, `deg`}, the displayed θ (§5.4). `deg` is the cylinder-1 cycle angle, 0–720, as in the event log. Then two top-level keys (rev 12, R20 B-N2): `alpha`, 0..1, or null while paused; and `display_sim_time`, the displayed sim time of §5.4 in seconds ((m + α)·dt running, m the snapshot index; t_core paused).
  - (iii-b) `view` (rev 12; d2.15 gap F2): {`hood_angle_deg` (the hood's displayed swing, 0 shut to the open angle, engine_visual §1.1), `hood_open` (bool, the toggle), `translucent` (bool, the toggle), `section` (bool, the toggle), `section_cut` (`"body"`, `"six_cylinders"`, `"standin_box"` or null when Section is off; ui.md §3.1. `"standin_box"`, rev 14: with the D9 stand-in engine and the engine selected, Section cuts the box with a hatched cap, user-approved in D9; the lead's ruling on R27 B-M1 supersedes R24-L6), `schematic` (bool, the toggle)}. These are the view state, so a check need not infer it from `controls`.
  - (iv) `status_text`, `banner_text` (null if none) and `readouts`: {`rpm`, `torque`, `boost`, `manifold`, `gear`, `speed`}. Keys are stable snake_case, not the UI labels. Each value is the string exactly as displayed, units included.
  - (iv-b) `selection` (rev 13; I2 plan rev 3 gap): {`level` (`"car"`, `"body"`, `"engine"` or `"cylinder"`; `"car"` when nothing is selected), `cylinder` (1–6 when `level` is `"cylinder"`, else null), `breadcrumb` (the breadcrumb items as displayed, in order, for example ["Vehicle", "Engine", "Cylinder 1"] as in the approved mockup)}. This is the UI's selection state, not inferred from outlines. `"car"` covers both the car selected and nothing selected, by intent: ui.md §3.1 treats them alike (rev 14, R27 A-N6). With the D9 stand-in, selecting it gives `"engine"`.
  - (iv-c) `indicators` (rev 13; I2 plan rev 3 gaps): {`limiter`, `behind_realtime`, `slow_motion_hint`}. Each is {`visible` (bool: the control is visible in tree and not fully transparent this frame), `text` (the string as displayed, or null when not visible)}. "Not fully transparent" (rev 14, R27 A-N5) means the product of `modulate.a` over the control and its CanvasItem ancestors, times the control's own `self_modulate.a`, is > 0. A control that keeps reserved layout space while hidden this way is not visible. For `behind_realtime`, `text` is the label text only, without the drawn ⚠ icon. `limiter` is the amber rev-limiter label (ui.md §3.5). `behind_realtime` is the behind-realtime warning (ui_extras, G-VIS placement). `slow_motion_hint` is the "Too fast to follow" hint (engine_visual §3; its hysteresis is checked on `visible`).
  - (v) `highlights`: [{`cyl`, `kind`, `event_deg`, `first_frame`, `last_frame`, `material`, `color`}]. `kind` uses the core's event kind names exactly: TDC, BDC, EVO, EVC, IVO, IVC, spark. `material` is the name of the material that draws the highlight; `color` is its colour this frame as [r, g, b, a], linear, 0..1 (rev 12; d2.15 gap, V-18 d).
  - (vi) `cpu_ms_render_ui`, `gpu_ms` (null when the driver gives no GPU time).
  - (vii) `materials` and `particles` (R18 A-L4; V-17 c and e). `materials`: {material name: {parameter: value}} for every material parameter driven by a signal (for example heat colour scale, Schematic flow tint, body opacity). Values are the shader uniforms as set this frame. `particles`: {emitter name: {`count` (live particles), `emitting` (bool), `rate` (per second), `driving_value` (the signal value the emitter used this frame)}}.
  - (viii) `controls` (R18 A-L4; V-21 c/d2): {control id: {`state`, `focus_mode`, `focusable`, `focused`, `pressed`, `tooltip`}}. `tooltip` is the control's `Control.tooltip_text` as set this frame (the empty string if none). A greyed control's tooltip is the text that activating it shows in the status line, ui.md §3.1 (rev 13).
    - `state` is one of `"enabled"`, `"greyed"` (unavailable in the current state, ui.md §3.4: drawn greyed, still focusable), `"hatched"` (not in this milestone) or `"hidden"` (a supported control not shown in the current layout). Controls the vehicle architecture never supports (ui.md §3.4: absent) do not appear in `controls` at all (rev 12, R20 B-N5). The control border style is not a field; it is checked on hook 19 frames.
    - Godot terms: `greyed` and `hatched` are Godot `BaseButton.disabled = true` plus the project's theme variation (`greyed` or `hatched`). `focus_mode` is the Control.FocusMode name as a string (`FOCUS_NONE`, `FOCUS_CLICK`, `FOCUS_ALL`, `FOCUS_ACCESSIBILITY`). `focusable` means keyboard-focusable: `focus_mode == FOCUS_ALL` (UI §6 item 11 requires keyboard-only use). `pressed` is `BaseButton.button_pressed` for toggles, null otherwise. "aria-disabled" is a mockup term only.
    - Control ids are stable snake_case names: `view_translucent`, `view_section`, `view_hood_open`, `view_schematic`, the breadcrumb items, the time controls, and so on. implementation_engineer lists them in the I2 freeze.
  - (ix) `a11y` (R18 A-L4; V-23 b): {control id: {`name`, `description`}}. These are the accessibility name and description given to the Godot accessibility layer (Godot 4.5+ `Control.accessibility_name` / `accessibility_description`). Both exist in the pinned Godot 4.8, so the values are never null (an unset name is the empty string).
  - (x) `renderer` (R18 A-L4; V-24):
    - `adapter` = `RenderingServer.get_video_adapter_name()`; `driver` = `get_current_rendering_driver_name()` (for example "vulkan", "d3d12"); `api_version` = `get_video_adapter_api_version()`; `method` = `get_current_rendering_method()` (for example "forward_plus").
    - `triangles_total`, `draw_calls_total`: `RenderingServer.get_rendering_info(RENDERING_INFO_TOTAL_PRIMITIVES_IN_FRAME / RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME)`, summed over every viewport, including SubViewports such as the mini-view and a hook 19 capture.
    - `triangles_main`, `draw_calls_main`: the main 3D view only, `Viewport.get_render_info(RENDER_INFO_TYPE_VISIBLE, RENDER_INFO_PRIMITIVES_IN_FRAME / RENDER_INFO_DRAW_CALLS_IN_FRAME)`. They count everything visible in that view (body, ground, contact shadow, outlines, engine). They are reported for the ADR §8 frame budget; they do not gate the engine budgets.
    - The counters above describe the previous rendered frame, so they are recorded with `counters_frame` = frame − 1 (null on frame 0).
    - `triangles_engine`, `draw_calls_engine` (rev 12, R20 B-M1): **derived** figures for the current frame, not renderer counters. They are computed over the subtree of the scene node `engine` (the whole engine model, including turbo wheels, Schematic materials' meshes and flow particles):
      - a node counts if `is_visible_in_tree()` is true **and** it is inside its visibility range (rev 13, R22 B-L1). The range is `GeometryInstance3D.visibility_range_begin` / `visibility_range_end`, with 0 meaning no limit at that end. The distance is the one Godot 4.8 uses: from the main 3D view's camera origin to the centre of the node's world-space AABB (technical_artist, from the 4.8 source, renderer_scene_cull.cpp; the excerpt goes with the I2-5 evidence). **The node counts when begin − begin_margin ≤ distance ≤ end + end_margin** (closed interval; `visibility_range_begin_margin`, `visibility_range_end_margin`; with begin = 0 there is no lower limit, with end = 0 no upper one). This is a superset of every distance at which Godot can draw the node, in any fade mode, as a fade or as hysteresis (rev 14, R27 A-L1). Where LOD0 and LOD1 siblings' ranges overlap or touch (the switch distances are the art sync manifest's), both count near the switch;
      - so engine LODs switched by visibility ranges are counted one at a time. Where both LOD nodes are inside their ranges in the same frame (an overlap or a fade), both count, and the figure stays an upper bound;
      - **`visibility_parent` (HLOD) is not used under `engine`** (rev 14, R27 A-N3). The I2 asset/scene check refuses it, like generated LODs;
      - **automatic mesh LOD is not used under `engine`**: engine meshes are imported without generated LODs. So the index count of a surface is the count drawn. A mesh under `engine` that has generated LODs is a build error, refused by the I2 asset check (implementation_engineer). Engine LODs are separate nodes switched by visibility ranges, or by `visible`;
      - there is no frustum or occlusion culling, so apart from that the figures are an upper bound for the engine;
      - the readout caches primitives per mesh resource: `surface_get_arrays` copies the arrays, and the readout's own cost must stay out of (vi);
      - MeshInstance3D: for each surface, primitives = index count / 3 (vertex count / 3 if the surface has no index array), and one draw call per surface; a surface whose material is drawn in more than one pass (for example the Section cap or an outline pass) adds one draw call and its primitives per extra pass;
      - MultiMeshInstance3D: the mesh's per-surface primitives × visible instances (`visible_instance_count`, or `instance_count` when that is −1), one draw call per surface;
      - GPUParticles3D: `amount` × the primitives of each draw-pass mesh, one draw call per draw pass;
      - shadow passes are not counted.
    - V-24 gates the engine_visual §5 columns "Engine triangles" and "Engine draw calls" on `triangles_engine` and `draw_calls_engine`. "Not drawn" in §5 means the `engine` node is not visible in tree, so both are 0.
  - (xi) `engine_control`: `"off"`, `"cranking"`, `"running"` or `"did_not_start"` (user decision "Engine start control", I2 plan Q1).
  - (xii) `settings` (rev 12; d2.15 gap F6): {`reduced_motion` (bool, in effect this frame), `reduced_motion_source` (`"system"` when it follows the operating-system setting, `"toggle"` when the in-app toggle set it), `text_scale` (1.0, 1.5 or 2.0, ui.md §1)}. The driver sets reduced motion with `set_reduced_motion` through the in-app toggle, so V-17 f, V-18 e, V-20 d and V-23 d can run.
  - (xiii) `overlay` (rev 13; I2 plan rev 3 gap): the F3 debug overlay. {`visible` (bool), `lines` (its text lines exactly as displayed, in order, or [] when hidden)}.
    - **Line grammar (rev 14, R27 A-L2).** Six lines, in this order, each `<label> <value>` with one ASCII space, no units and no padding. The values are the same strings that (i) prints for the same frame, for `tick`, `sim_time`, `H`, `paused`, `rate` and `behind_realtime` (rev 14.1, R31-L2):
      1. `tick <tick>`: a decimal integer;
      2. `sim_time <sim_time>`: `%.17g` of tick·dt;
      3. `H <H>`: 16 lowercase hex characters;
      4. `paused <true|false>`;
      5. `rate <sim.rate>`: `%.17g`;
      6. `behind <true|false>`: (i) `behind_realtime`.
    - So V-25 c compares strings for equality, with no parsing tolerance. The overlay is a debug tool, not a UI label, and it is not translated or text-scaled. That exemption from ui.md's text scaling is product_designer's to record in ui.md (next revision), so that the V-23 overlap checks at 200 % exclude it (R31-N4). A shipped build shows the same six lines (I2 plan: "F3 overlay string only; it is not a test oracle").
  - Schema: rev 12 added fields (iii-b), (xii), and new keys in (iii), (v) and (x). Rev 13 adds (iv-b), (iv-c), (xiii) and `tooltip` in (viii). Rev 14 adds the value `"standin_box"` and fixes the (xiii) line grammar. Rev 14.1 adds `behind_realtime` to (i), after `rate`. All keep `"hook13/1"`, because no I2 freeze has fixed the key set yet. The key order is (i), (ii), (iii) with `alpha` and `display_sim_time`, (iii-b), (iv), (iv-b), (iv-c), (v) … (xii), (xiii). After the first I2 freeze that implements hook 13, any change to names, order or meaning bumps the schema (`"hook13/2"`).
  - implementation_engineer implements these names unchanged and records the final control and material ids in the I2 freeze.
- **Hook 14 (C2.7)**: `--n-sub <n>` in test builds (§5.1). `vss_cli --describe`, available in every build because it only reads, reports dt, n_sub, n_sub_source, λ_max, hash_layout, package id, version and hash, and the build id, as JSON.
- **Hook 15 (C2.14 e), I2 test builds only**: an adapter test seam. A scripted stream of OS-level events (key down, up and echo; focus lost and gained; pad connect and disconnect; timestamped pad axis traces) replaces real input, so V-03 g and i1–i6 run headless in CI.
- **Hook 16 (I1b), test builds only**: fault injection. A scripted fault (nonfinite, plenum_floor or overspeed) is forced at a chosen tick, so the fault guard (§5.1) can be tested: restore-on-reject, halt, sim.fault, "faulted" in hook 3, and the replay record. Shipped builds do not contain it.
- **Hook 17 (C2.30; defined in rev 14, rewritten in rev 14.1 for R31-M1, completed in rev 14.2 for R34 and rev 14.3 for R35), I2-7 app test builds only**: the **audio test seam**. It was reserved for the D7 offline render, which was rejected, and C2.30 repurposes it. It feeds V-16 c's gate (design/ENG-001_sound_samples.md §4, D8e rev .5 and successors).
  - **Where.** The grain player writes it on **Godot's audio thread**, the only consumer of the D7b rings (design/ENG-001_sound.md §2.3). It writes into its own lock-free SPSC ring, which the test harness drains off the audio thread. It never writes sim state and does not change H.
  - **Units.** Read positions and grain lengths are in samples of the grain bank (48 kHz). Output samples are samples of the player's internal 48 kHz stream (`_get_stream_sampling_rate` = 48,000, D7b §2.2), not the device rate, which Godot resamples to.
  - **Header record** (first line; fixed keys in this order; R31-L4): {`schema`: `"hook17/1"`, `stream_rate`: 48000, `bank_id`, `bank_sha256` (of grains.json), `seed`, `build_id`}. After the first I2-7 freeze, any change to names, order or meaning bumps the schema (`"hook17/2"`), as for hook 13.
  - **Step-mode event source (rev 14.2, R34-L1; D7b §2.3 amended).** Each StepRecord event carries, besides angle_rev, angle_frac, cyl, kind and `fired`: `tick` (the tick in which the event lies), `frac` (its fraction of that tick, as in the event log) and `rpm` (the end-of-tick speed of that tick). `tick` and `frac` come from `event_log`, like the rest of the event (rev 14.3, R35-N6). Only `rpm` and `fired` need the render thread's 4,096-frame AudioFrame history. If an event's tick has left the history, `rpm` is the oldest frame's speed and `fired` is true (the spark is in the event log; the fuel-cut and ignition gating of that tick is no longer known), and the event is flagged `rpm_stale`, which covers both (R35-N3). On overflow (more than 64 events), a StepRecord keeps the **last** 64, the events nearest θ\*, so the fewest are stale; the overflow count says how many earlier events were dropped. The consumer needs no history of its own. The step-mode rpm source of sound_samples §2 is this `rpm`. vss-build implements the fields in I2-7. design/ENG-001_sound.md rev .3 §2.3 (D8f) carries the fields; the overflow rule, the stale `fired` and the `paused` flag below go into its next revision (product_designer).
  - **Which events start slices** (R34-N2). Realtime and slow slices start at ring A AudioFrame events from ticks run **while running**. AudioFrames that D7b pushes for ticks run by a step or advance **while paused** do not start slices: in step mode only the StepRecord's events do. So no EVO is logged twice. The consumer tells them apart by a **`paused` flag in the AudioFrame**: the render thread sets it for every frame of a tick run while paused (rev 14.3, R35-N2; D7b §2.3 amendment). The consumer skips the events of a `paused` frame, also when the frame survives a resume resync.
  - **One slice record per EVO** that starts a slice, in output order. The slice runs from that EVO until its end cause (below). Keys in this order:
    - `mode`: `"realtime"`, `"slow"` or `"step"`.
      - `"realtime"`: rate 1×. The EVO comes from a **ring A AudioFrame event** {angle_rev, angle_frac, frac, cyl, kind}.
      - `"slow"`: rate below 1×. Also from ring A AudioFrame events.
      - `"step"`: paused. From a **ring B StepRecord** pushed after `step_angle`, `advance_until_angle` or `advance` (D7b §2.3).
    - `evo_tick` (the tick the event belongs to), `tick_frac` (the event's fraction of that tick: the AudioFrame event `frac` in realtime and slow, the StepRecord event `frac` in step), `angle_rev` and `angle_frac` (the event's crank angle, as in the event log), `cyl`;
    - `cycle`: the cycle number n (sound_samples §1.1);
    - `rpm` (rev 14.3, R35-L3): the speed the plan used, in rpm. Realtime and slow: the AudioFrame speed the predictor used. Step: the StepRecord event's `rpm`. `rpm_stale`: bool; true only in step mode, when the event was flagged `rpm_stale`;
    - `class`: `"in_rule"`, `"stretched"`, `"crossfade"` or `"synth"`;
    - `out_start`, `out_end`: the output sample (internal stream) of this EVO and of the slice's end, as the player placed them;
    - `end_cause` (rev 14.2, R34-M1; completed in rev 14.3, R35-L1), one of:
      - `"normal"`: ended by the next slice-starting EVO, in firing sequence, with none of the causes below during the slice;
      - `"underrun"`: during the slice the audio thread found no frame for τ_a (D7b §2.3 underrun), or the EVO that ends it arrived after τ_a had passed it. The player acted late, so the jump is not a prediction error;
      - `"resync"`: a D7b hard resync (drift above 2·T_frame, the `resync` flag including a ring overflow, or a rate change) dropped frames and ended the slice under the 10 ms crossfade; also a firing-sequence break;
      - `"pause_fade"`: ended by a pause (D7b's 50 ms fade) or by a resume (the hard resync's 10 ms crossfade) (R35-N1);
      - `"step_cut"`: a new step ended this step's slice, whether or not it had reached its onset (D7b §3), including a step that crosses no EVO;
      - `"reset_load"`: `reset` or `load_snapshot`;
      - `"fault"`: `sim.fault`;
      - `"run_end"`: the slice was still open when logging stopped. It is written, with `out_end` = the last output sample logged.
      - **Precedence** when several apply: `fault` > `reset_load` > `pause_fade` > `step_cut` > `resync` > `underrun` > `run_end` > `normal`. A slice ended by the engine stopping in slow motion has no slice-starting EVO after it and ends as `run_end` or by the cause that follows;
    - `slew` (rev 14.3, R35-M1): the D7b soft slew over the slice as run-length segments `[[offset, s], …]`. `offset` is the output sample from `out_start` where the slew becomes `s`; the first segment has offset 0. The slew is the bus clock, so it is the same for every grain of the slice. A slice without slew logs `[[0, 0]]`;
    - `grains`: one entry per grain read in the slice (D8d reads up to two bins in parallel, and a load blend can add more), in plan order. **[] for a `"synth"` slice.** Each entry, keys in this order:
      - `grain_id` (the index of the grain in grains.json `grains`, stable for a bank; R34-N4), `load`, `bin_rpm`, `weight`;
      - `slice_len`: this grain's slice length in source samples (its next onset minus its current onset);
      - `start_pos`: the read pointer at `out_start`;
      - `rate_planned`: the read rate the plan chose (realtime: slice_len / predicted samples to the next EVO; slow and step: the native rate for that rpm, sound_samples §2). It excludes the D7b soft slew;
      - `native_samples`: how many output samples the pointer advanced. In realtime that is every sample of the slice: there is no hold, and the read runs at the predicted rate (R34-N5). In slow and step it is the samples before the hold;
      - `slewed_samples` (R34-N3): Σ (1 + s_i) over those native samples, where s_i is the D7b soft slew applied at output sample i (0 without slew, at most ±0.02), as given by `slew`. This is the **slewed output clock**;
      - `rate_actual` = (end of advance − `start_pos`) / `slewed_samples`. Measuring against the slewed clock removes the slew, so a correct player gives rate_actual = rate_planned. The harness recomputes it from the logged fields;
      - `end_pos`: the read pointer at the slice's end sample (realtime: the actual next EVO; slow and step: where it stopped);
      - `next_onset`: this grain's next slice onset;
      - **fetch witness** (rev 14.2, R34-L2): `fetch_first`, `fetch_last`, `fetch_count` and `fetch_sum`. These are the integer source indices that the resampler **actually read** from this grain's samples in this slice: the first, the last, how many output samples fetched, and the sum of the lower interpolation indices. The resampler logs them at the fetch, independently of the pointer bookkeeping above. **Tail-fade reads** in slow and step (from the held position) are **not fetches**: they are not in `fetch_*` and not in `native_samples`.
      - **Pointer arithmetic** (rev 14.3, R35-M1): the read pointer is **binary64**. It starts at `start_pos` and advances once per native sample, p_{i+1} = p_i + rate_planned·(1 + s_i), with s_i from `slew`. The sample fetched at output sample i is ⌊p_i⌋ (the lower interpolation index).
      - **Oracle.** The harness runs the same recurrence from the logged `start_pos`, `rate_planned`, `slew` and `native_samples`, and a correct player then gives:
        - fetch_first = ⌊p_0⌋ exactly;
        - fetch_count = native_samples exactly;
        - |fetch_last − ⌊p_{native_samples−1}⌋| ≤ 1;
        - |fetch_sum − Σ_{i<native_samples} ⌊p_i⌋| ≤ 2;
        - |end_pos − p_{native_samples}| ≤ 1e-6 source samples.

        The ±1 and ±2 allow for a floor that flips on the last bit, for example under a fused multiply-add. Every term is computable from logged values; no per-sample profile is needed.
      - **Margin, checked** on a model of this recurrence: 20,000 slices with N from 120 to 20,000 samples, rate 0.75–1.25 and a slew switch at a random sample. A correct player gives a residual of 0. At N = 120, a player reading at ×1.03 or ×0.97 gives a residual of at least 150, and one fetching one sample off gives 120, both against a tolerance of 2;
      - `jump_deg` = (end_pos − next_onset) / slice_len × 120°, from the actual pointer, never recomputed from the plan. **Realtime only**; null in slow and step slices, where the pointer stops at the onset by design.
    - `jump_max_deg`: max over the grains of |`jump_deg`|, or null (synth, slow, step).
  - **Slow motion and stepping** (lead ruling on R31-M1; sound_samples §2). The pointer plays at the native rate from the slice onset to the grain's next onset, then **holds** there (silence, or a short tail fade from the held position) until the next EVO. `native_samples` counts only the samples before the hold. The tail fade is not a pointer advance and not a fetch.
  - **No audio capture** (R36-M3). Hook 17 logs no audio. In I2-7, V-16 c condition 2's read-index evidence is the fetch witness above. The content time-scale check (V17 2a) is offline-only, on the D8 renderer's output; no frozen hook provides an I2-7 capture.
  - **What V-16 c gates on this log.**
    - Condition 1: on every `"realtime"` slice with grains **and `end_cause` = `"normal"`**, `jump_max_deg` ≤ 1° (that is, |jump| ≤ 1° for every grain).
    - Condition 2: on every slice with grains, in every mode and with every end cause, |rate_actual / rate_planned − 1| ≤ 1 % for each grain, over its native-rate samples. **And** the fetch witness meets the oracle above. A player that reports its plan but fetches other samples fails here (R30 L2, R34-L2, R35-M1).
    - **Onset check** (slow and step, rev 14.3, R35-L1 c). The harness computes, from `rate_planned` and `slew`, the output sample at which the pointer must reach `next_onset`. On every slow or step grain whose slice lasted past that sample (`out_end` − `out_start` beyond it), whatever its end cause other than `fault` or `reset_load`: native_samples stops there, and |end_pos − next_onset| ≤ 1 source sample. A slice that ended earlier is not onset-checked. The check does not trust the player's end cause.
    - Optionally, slow and step `rate_planned` is checked against the bank's native rate at the logged `rpm` (R35-L3). Stale step slices (`rpm_stale`) are counted.
    - Slices with any other end cause are counted and reported by cause, not gated for condition 1. A run must report the counts, so a player that ends every slice early is visible. `run_end` occurs at most once per run.
    - `"synth"` slices are counted but not gated.
  - Number format as hook 13: positions and rates `%.17g`, integers as integers.
  - Never in shipped builds.
- **Hook 18 (C2.26), test builds only**: a `load_snapshot` variant that skips only the load-time state check of §3, both kinds (fault-guard invariants: non-finite, overspeed, plenum floor; clamp invariant: ω < 0). The layout, schema, θ-range (rev 14) and R3f-L1 I_idle checks still apply. Since the schema refuses ω < 0 and the parser refuses non-finite numbers, from a file hook 18 in practice bypasses only overspeed and the plenum floor (rev 14, R23 L3). Used by the prescribed R11b M-1 test. Never in shipped builds.
- **Hook 19 (C2.28; I2, app test builds only)**: frame capture. At a stated frame number of a hook 13 run, write a PNG at a stated resolution (default 1920 × 1080) plus that frame's hook 13 record. Used by V-23 (overlap, contrast) and V-11. Never in shipped builds.
- **`VSS_TEST_COMPONENTS`** (CMake option, default OFF):
  - With it ON, the loader accepts `@0` component types, but only from packages under `core/tests/` (test packages live in `core/tests/packages/<id>/`). A shipped build (OFF) refuses `@0` types from any path, and refuses an `@0` package from any path in any build.
  - The I1a test package uses `controls.pedals@1` and `ice.prescribed_speed@0` (id `engine`, capability `crank.speed_source`).
  - Negative test packages (duplicate writer, missing parameter id, two speed sources, `@0` outside core/tests/) also live there.
- Seams:
  1. Headless CLI: scenario → trace CSV, event log and hashes.
  2. Kinematics tested without the solver.
  3. Package validator tested alone with the negative test packages above.
  4. core.crank tested with the prescribed speed source alone (V-12 a), including `--n-sub`.
  5. Presentation fed a recorded snapshot stream.
  6. Synthetic clock for TimeControl (V-08 headless).
  7. `--describe` checked against engineering §5.1 (λ_max, n_sub).

## 10. Open questions
1. Engineering rev 3 asks whether the dyno PI constants should become package parameters for future vehicles. They stay core constants of `dyno.absorber@1` in ENG-001; moving them would add required ids to that type.
2. Closed: rev 2's question on the exponential-Euler fallback. It is not permitted (§5.1, R3 A-d).
3. Closed: idle 950 rpm and the BNR34 cam row are in contract C2.5 (Q3, Q6).

## 11. Increment mapping
- **I1a** (contract §5, passed and frozen): core.input, core.timectl, core.sched, **core.crank**, core.events, core.record, core.snapshot; pedals; `ice.prescribed_speed@0`; loader and validator against test packages only; hash layout 1; hooks 3, 12 (flags accepted, no effect without the controllers), 14 and `--describe`. Load-time n_sub = 8.
- **I1b**: ecu, dyno (with anti-windup), `ice.mean_value@1`, vehicle stub; the **BNR34 manifest** (§3) and its states; hash layout 2. Everything in I1a is re-recorded, and the I1a recordings must still give the I1a hashes under layout 1. That is met by the **per-tick H** of the re-recorded I1a scenarios under layout 1, compared tick by tick with the I1a values (R3d A-low-2). Old I1a recording files are not replayed: the loader refuses them because their package hash does not match the current build's package.
  - **Moved from I1a to I1b (C2.15)**: I1a does not have these, and none can be reached under the prescribed-speed law.
    - The fault guard (§5.1): sim.fault, restore-on-reject, "faulted" in hook 3 and the `{tick, fault, reason}` replay record. It comes with the test-only fault-injection hook, **hook 16** (§9).
    - Speed-source discovery by capability `crank.speed_source` (§2), with the zero-source and two-source refusal and its negative test package.
    - The ω clamp and Δθ ≥ 0 at each substep in core.crank (§5.1, §5.2).
    - λ_max computed from the package: 1/τ for prescribed_speed, the engineering formula for BNR34 (§5.1).
  - **Also I1b (C2.17)**: the generic snapshot with its ctest (§4), sim.fault in core.sched's writer list (§4), and `Sim::describe()` returning JSON (§4).
- **I2**: presentation, under the adapter rules (§6), after user approval of the UI.
