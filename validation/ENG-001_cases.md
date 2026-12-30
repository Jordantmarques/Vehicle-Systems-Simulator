# ENG-001 | Acceptance cases and thresholds (validation_engineer)

- Tasks: ENG-001-V (draft 1), ENG-001-V2 (drafts 2 and 2.1), ENG-001-V3 (draft 2.2), ENG-001-V4 (draft 2.3), ENG-001-V5 (draft 2.4), ENG-001-V6 (draft 2.5), ENG-001-V7 (draft 2.6), ENG-001-V8 (draft 2.7), ENG-001-V9 (draft 2.8), ENG-001-V10 (draft 2.9), ENG-001-V11 (draft 2.10), ENG-001-V12 (draft 2.11), ENG-001-V13 (draft 2.12), ENG-001-V14 (draft 2.13). Owner: validation_engineer (session vss-review).
- **Revision: draft 2.13, 2026-12-30.** Draft 2.13 applies the lead's ruling on the VR1b rev 2 V-09 B INCONCLUSIVE (validation/runs/ENG-001-I1b-2/RESULTS.md) and review **R14v** (F-1 to F-6 and the nit). **It is written after the rev 2 results were seen**, and its new V-09 B scenario is pre-registered here before any run of it. Known when it was written: at α_B = 0.05 the d2.12 scenario peaked at 7,596.4 rpm at the end of its 2 s hold. The convergence figures of that α_B = 0.05 ladder were not reported and have not been read. Still bound to I1b freeze 4 (ENG-001-I1b-4.manifest, 7bcea7e2…). The rev 3 run (validation/runs/ENG-001-I1b-3/) runs only V-09 B and the byte-identity checks it needs; the other rev 2 lines stand. Every change is listed in §7.
- **Draft 2.12 (2026-12-30).** Draft 2.12 applies review **R13v** (M-1, L-1, L-2, L-4 and the nits; L-3 is contract C2.25: each run revision gets its own run folder) and pre-registers V-09 A on the corrected FX-SMOOTH (vehicle_engineer note engineering/ENG-001_fx_smooth_note.md, manifest ENG-001-FXS1 1184e2ff…). It is bound to **I1b freeze 4**, project/changes/manifests/ENG-001-I1b-4.manifest (7bcea7e2…). Draft 2.12 is written **after** the VR1b rev 1 results (freeze 3) and **before** any V-09 B result of IN-TAP-HOLD-B is read; a partial freeze-4 run printed a V-09 B line that was not opened and is discarded (§7). Every change is listed in §7.
- **Draft 2.11 (2026-12-30).** Draft 2.11 applies the lead's rulings on the VR1b run (validation/runs/ENG-001-I1b-1/RESULTS.md, freeze 3). **Every change in draft 2.11 was made after the VR1b results were seen**, and each is disclosed in §7: V-05 k path 1 tick labels (k_f = k_p + 2, 0-based); a corrected V-09 B scenario that stays below the rev limiter, pre-registered here before it is run; the V-09 fastest-dynamics rule applied to the integration step h; the V-09 A status (pending a fixture or box correction from vehicle_engineer; not blocking the I1b gate if B and C pass). It was bound to I1b freeze 4 (named in draft 2.12). The rest of draft 2.10 below is unchanged.
- **Draft 2.10 (2026-12-30).** Bound to contract **C2.24** (`project/changes/ENG-001.contract.md`), ADR-001 **rev 7** (manifest ENG-001-A7) and engineering **rev 7 as amended by E7b** (ENG-001-E7b, with data/BNR34.engine.params.json rev 2026-12-30.7), both passed in R3f. Section numbers cited from rev 4 to rev 6 are unchanged in rev 7. Files are written with LF (C2.19).
  - Draft 2.10 applies review R11v (LOW-1, LOW-2, nits) and contract C2.22–C2.24: the idle-bypass load rule is 0 < A_min < A0 < A_max, all strict (C2.23), so V-14 h (iii) is now a gated refusal and a new copy (vi) tests A_max ≤ A0; a package with ecu.* or dyno.* but no ice.mean_value is refused (C2.22, new V-14 i); `advance` returns "faulted" on a faulted core (V-05 k); one manifest file per freeze (C2.24). The I1b gating run VR1b runs on **I1b freeze 3** (project/changes/manifests/ENG-001-I1b-3.manifest, 82f0e4b5…); the freeze-2 run is void (reviews.md). Written before any freeze-3 run. No threshold is loosened. See §7.
  - Draft 2.9 applies review R10v (M-1, L-1…L-3 and the nits) and contract C2.21 (a replay refusal lists every failed check in order). It adds the rev-7 cases: V-14 h (A_min load-time check) and V-15 (overrun plenum margin, F-1 fix, idle-PI A_min bound and anti-windup, D7, hand-back), folded from the pre-registration validation/ENG-001_cases_F1.md (sha256 93e1724f…, committed in 0.1.4). Draft 2.9 was written after the I1b freeze-2 builds and **before** any I1b validation run. No threshold of draft 2.8 is loosened except the 1e-9 N·m margin in V-13 d (R10v L-1, disclosed in §7). See §7.
  - Draft 2.8 applies review R9v (M-A, M-B, L-1…L-7) and contract C2.19–C2.20 (LF before hashing; hash layout per package; replay header check order; a same-mode dyno_mode command is a no-op). New I1b cases V-13 (dyno mode entry, C2.18, C2.20) and V-14 (I1b core rules, C2.15 §7, C2.17, C2.20). V-08 b2, V-05 k and V-12 e are rewritten; V-12 f gains a data precondition and the full header list. No I1a threshold changed. See §7.
  - Draft 2.7 applies review R8v (M-1, M-2, L-1…L-6 and the nits), contract C2.17–C2.18 (dyno setpoint reset on mode entry, dyno_mode sent before dyno_setpoint) and the lead's V-12 f note (the I1a test package gains `crank.speed_source` in I1b, so its package hash changes). No I1a threshold changed. V-08 b2 and the fault-injection hook (§1, hook 16) are additions; V-12 f is narrowed (R8v M-2), which removes an impossible gate. See §7.
  - Draft 2.6 applies review R6v (M-1, L-1…L-9 and the nits), contract C2.14–C2.16 (echo key-downs, adapter ε and dead zone on the dead-zoned value, hook 15, no analog 0 after device_disconnected, the C2.15 §7 I1b scope) and the lead's C4 ruling (only the up-step and the settling time are gated). No I1a threshold changed; the new I1a sub-cases V-03 h5, h6 are additions. See §7.
  - Draft 2.5 applies R5v N-1…N-5, the C2.9 alignment of V-03 g, V-04 c and V-05 j2, the C2.12 simultaneous-event rule (V-05 f, exact equality), the dyno PI of engineering rev 3 §4.5 with no integrator reset on a setpoint change (V-09 C, new C4; R3b E-low-1 ruling), and the C2.13 adapter rules (V-03 g, new i1–i5, I2). Draft 2.5 was written **after** the preliminary I1a run VR1a (validation/runs/ENG-001-I1a/RESULTS.md); no I1a threshold changed. The only VR1a-related change is V-05 f, made exact by the lead's C2.12 ruling; see §7.
  - Applies reviews R1b, R2v, R3v and R4v in full (`project/changes/ENG-001.reviews.md`).
  - Draft 2.2 added the I1a applicability matrix (§3a), fixture FX-PRESCRIBED and the stopped-crank sub-case (R2 N2, N1).
  - Draft 2.3 fixes:
    - the V-12 a gate (R3v N-1);
    - V-01 e;
    - V-09 A, with the new fixture FX-SMOOTH and its own step ladder;
    - V-09 C attribution.
  - It also aligns with the C2.6 rules on the key edge, the ramp, hook 12, N(10 s) and Δ.
  - Draft 2.4 applies R4v:
    - the step bookkeeping is now observed through hook 3 (L-1);
    - V-12 a also runs at `--n-sub 1` (L-7);
    - the I1b V-05 j1 sets the starter (M-A);
    - V-09 A and C are clarified (L-3, L-4, L-6);
    - device_disconnected and focus_lost imply release_all (L-5);
    - the change log is corrected (L-9).
  - Every change is listed in §7.
- **Reviewer for this file:** a fresh in-session reviewer started by the lead that has authored nothing (C2.20 §4). Neither vss-review nor vss-design reviews this file.
- **Pre-registration:**
  - Draft 1 thresholds were set on 2026-12-29, before any implementation, engineering spec or architecture existed.
  - Drafts 2 to 2.4 were written on 2026-12-29 **after** this session had read the engineering spec, the ADR and the contract as delivery_reviewer. They were still written before any implementation or any run. No results exist, so **no threshold was changed to fit results**.
  - Thresholds must not be loosened after results are seen. Any later change needs a new revision with a reason, recorded before the affected run.
- **Stack (C2 §1):** C++20 `vss_core` + `vss_cli` (CMake, Ninja, MSVC, ctest); Godot 4.8 GDExtension frontend. Headless cases run as ctest targets or `vss_cli` scenarios.
- **Status:** I1a: the gating rerun **VR1a-2** on the frozen manifest project/changes/manifests/ENG-001-I1a.manifest (9768463f…5ad4, plus data/BNR34.engine.params.json from ENG-001-E4) gave **53 PASS** of 53 result lines after the R7v revision (validation/runs/ENG-001-I1a-2/RESULTS.md, frozen by RUN.manifest; R7vb PASS). **The I1a gate passed** and was committed as 0.1.0 (b11dcc8); the as-committed LF form of the run folder is project/changes/manifests/ENG-001-I1a-2.committed.manifest (C2.19). The preliminary VR1a (unfrozen tree, validation/runs/ENG-001-I1a) is superseded. The draft-2.6 additions V-03 h5 and h6 **PASS** in validation/runs/ENG-001-I1a-2/ADDENDUM.md (same frozen manifest). I1b is frozen (freeze 3: project/changes/manifests/ENG-001-I1b-3.manifest, 82f0e4b5…; freeze 1 was held for F-1, and the freeze-2 run was void because freeze 3 was written over freeze 2 during it, C2.24). The I1b run VR1b (validation/runs/ENG-001-I1b-1/) runs against this draft; every per-case status below stays **NOT RUN** in this file and the results live in that run folder. I2 is NOT RUN.
  - I1a: done (VR1a-2). I1a re-recordings in the I1b build must reproduce the layout-1 hashes (V-12 f, C2.15 §7).
  - I1b: starts when the lead declares H1 closed (C2.20 Q3, §5). H1 is settled on paper (R3), and R3b closed R3 A-a…A-d and E-a…E-d; R3c passed A4 and E4, and R3d passed A5 and E5: I1b is open.
  - I2: waits for I1 and the user's approval of the UI.

## 0. Conventions

| Symbol | Meaning |
|---|---|
| `dt` | Fixed simulation step in seconds. C2 starts at 1 ms; V-09 accepts or rejects it. |
| `N(t)` | Number of ticks for a sim-time duration `t`: `N(t) = round(t / dt)`. The conversion is recorded with each run. |
| `k` | Simulation tick index. Tick 0 is the first tick after the fixture loads. |
| `θc` | Core crankshaft angle, unwrapped (ADR §5.2: rev plus frac). Shown in degrees. `θc mod 720` is the cycle phase of cylinder 1. |
| `θ*` | Display step target (C2.20 §3.1): `θ* = θ*_base + n·Δ`. It is not part of the state hash. |
| `kin(θ)` | The core kinematics library: piston position, rod angle, cam angles and valve lifts as pure functions of θ. |
| `ω` | Crank angular speed in rad/s. RPM = `ω·60/(2π)`. |
| `p` | Pedal value applied by the core at tick `k`: `p = max(analog, ramp(key_w))`. With no key input, `p` equals the applied analog value (C2.20 §3.2). |
| `N_idle`, `N_lim` | The idle target and fuel-cut limiter **as declared in data/BNR34.engine.params.json** at the package hash under test (C2.20 Q3). Tests read the declared values; no literal is used. |
| `H(k)` | State hash after tick `k`, using C2.20 §1 with the `hash_layout` of §3.3 (layout 1 in I1a, layout 2 in I1b). |
| `E` | Event log. Each entry is (tick, crossing angle, cylinder, kind). Kinds include TDC, BDC, IVO, IVC, EVO, EVC, spark and fuel_cut. |
| `ε_x` | Round-off floor for quantity `x`: `1e-12 · max|x|` over the finest run (about 4,500 machine epsilons). For θc, `max|x|` is the crank travel. |

**Threshold labels.** Each threshold carries one of three labels:

- **[IND]**: fixed independently of the implementation's results. The source is mechanism kinematics, a published reference, the requirement text, or the binding contract and ADR.
  - **Note (R2v L10):** an [IND] label that cites C2.x or the ADR means the expected value is set by the project's own binding specification. It is independent of the code under test, but it is **not physical evidence**. Only [IND] labels citing kinematics, published data or numerical analysis rest on evidence outside the project.
- **[INT]**: an internal target set by validation before any results.
- **[CAL]**: a calibration check, which is **not validation**.

**Result states:**

- **PASS** and **FAIL**.
- **INCONCLUSIVE**: the run happened but the rule cannot be decided, for example an order below the round-off floor, or too many excluded samples. It is never reported as PASS.
- **BLOCKED**: cannot run, because of a missing hook, data or increment. A completed run is never labelled BLOCKED; it is PASS, FAIL or INCONCLUSIVE (R4v L-3).
- **NOT RUN**.
- **Owner on FAIL (R6v nit), unless a case names another:** implementation_engineer for V-01…V-08, V-12 and V-09 dyno conformance; systems_architect and vehicle_engineer for a V-09 scheme FAIL; vehicle_engineer for V-01 physics, V-09 PI limit cycles and V-10 residuals; product_designer with implementation_engineer for V-03 g, i and the I2 UI cases; validation_engineer for any defect in a case or script.

**Run record (every run).** Each run records:

- build identity: commit, build config, `VSS_TEST_COMPONENTS` setting, and the MSVC, CMake and Godot versions;
- package id, version and package hash; `hash_layout`;
- fixture id and fixture hash;
- `dt` and the exact `N(t)` mapping;
- hardware: the reference PC is the i7-12700H with RTX 3060 Laptop GPU and 31.7 GB RAM;
- OS, render frame-rate setting and playback rate;
- the exact command line, seed and input file;
- expected versus observed values;
- the output path `validation/runs/<case>/<build>/`.

## 1. Required test hooks → contract mapping

| # | Hook | Contract / ADR seam |
|---|---|---|
| 1 | Load a fixture (package + snapshot + seed) | `load(package)`, `reset(initial_state_id)`, `load_snapshot(file)` |
| 2 | Tick-keyed input schedule on the C2.20 §3.2 channels and events | `submit(InputCommand{tick, channel, value})`. Channels: `in.key_w`, `in.accelerator_analog`, `in.ignition`, `in.dyno_mode`, `in.dyno_setpoint`. Events: `focus_lost`, `focus_regained`, `device_disconnected`, `release_all`, `pause`, `resume`. Several commands may be stamped for one tick, in submission order. |
| 3 | Step N ticks; step by angle | `advance(n)`; `step_angle(Δ)` and `advance_until_angle(θ)` with C2.20 §3.1 semantics. Each returns the ticks run, the core θ, θ*, the status (ok, "crank stopped", "not reached" or, from I1b, "faulted" (ADR-001 rev 6 §5.4, C2.15 §7)), **θ*_base, n and Δ** (C2.20 §3.1; R4v L-1). V-05 j and k read the bookkeeping from these returns. |
| 4 | Snapshot and hash | `snapshot()`, `state_hash()`, `hash_layout`; CLI `--hash-every 1` |
| 5 | Event log | `event_log(range)` |
| 6 | dt override | CLI `--dt` (tests only) |
| 7 | Steady dyno | dyno `constant_speed` + `--report-mean-torque` (I1b) |
| 8 | Record and replay | ADR §7 header including `hash_layout`; CLI `--replay` |
| 9 | Synthetic clock for TimeControl | C2.20 §5 ("clock interface") |
| 10 | Per-tick torque terms | `engine.T_indicated`, `T_friction`, `T_pump`, `dyno.T_load` (ADR §4), each published for the state at the **end** of the tick (I1b) |
| 11 | Hash field coverage | A test-only hook that perturbs one hashed field at a time. It may be an implementation unit test that validation reruns. |
| 12 | Limiter and controller switches (C2.20 §3.1) | Test builds only. `--freeze-idle-pi` and `--freeze-dyno-pi` hold the integrator and output at the loaded fixture's values. With `--no-limiter` the fuel cut never cuts. Used by V-09 A and C (I1b), and `--freeze-idle-pi` by V-09 B (IN-TAP-HOLD-B, from d2.12). |
| 13 | UI driver and in-app tick/H(k) | Godot debug console, F3 overlay and scene-node transform readout (I2) |
| 14 | Substep override (C2.7, C2.20 §3.1) | Test builds only. `--n-sub <n>` (n ≥ 1) overrides n_sub for the run and is recorded in the replay header. `vss_cli --describe` reports dt, n_sub, λ_max, hash_layout, package and build. Used by V-09 A (ladder) and V-12 a (`--n-sub 1` run). |
| 15 | Adapter test seam (C2.14 (e); I2, test builds only) | The presentation adapter accepts a scripted stream of OS-level events (key down, up and echo; focus lost and gained; pad connect and disconnect; pad axis traces with timestamps) in place of real input, and the resulting command stream is recorded. Used by V-03 g and i1–i6, which then run headless in CI. If the seam is absent, those sub-cases are BLOCKED (missing hook). |
| 16 | Fault injection (C2.15 §7; ADR-001 rev 6 §5.1, §11; I1b, test builds only) | A test-only hook that makes the fault guard reject a stated tick with a stated reason, as if the guard had fired. The CLI name is the implementation's; validation records the command used. Implemented by vss-build as `inject_fault_tick` (with a reason). Used by V-05 k path 1, which needs it; if it is absent, path 1 is BLOCKED (missing hook). |

## 2. Fixtures

| Fixture | Definition |
|---|---|
| **FX-PRESCRIBED** (I1a) | A test package under `core/tests/`, loadable only with `VSS_TEST_COMPONENTS=ON` (C2.20 §5). The implementation writes it to this specification; validation checks its contents and records its hash. **Components:** kinematics geometry and valve and spark events from `data/BNR34.engine.params.json` (hash recorded); `ice.prescribed_speed@0` with the C2.13 test constants ω_idle = 94.25 rad/s, k = 600 rad/s and τ = 0.2 s; no air path, no torque model, no dyno. **Initial state:** tick 0; θ = 0 (cylinder 1 firing TDC); ω = 94.25 rad/s, which is steady at p = 0 so ω stays exactly constant until an input arrives; all pedal sources 0, unlatched and armed; `hash_layout` 1. These constants are test constants. They are **unrelated to the engine's declared idle** (C2.20 §5). |
| **FX-PRESCRIBED-STOPPED** (I1a) | Identical to FX-PRESCRIBED except ω = 0 at tick 0. It is used only by V-05 j1. With the C2.20 law, ω stays > 0 once any tick has run, so a stopped crank is reachable only from this initial state. |
| **FX-IDLE** (I1b) | The package's stored **`idle_warm`** snapshot (C2.20 Q1). There is one idle fixture. **Generation (once, by `vss_cli`):** load `engine_off`; at tick 0 set `in.ignition = start`; set `in.ignition = run` at the first tick where RPM ≥ 400, or at 2.0 s if that comes first; all pedal channels stay 0; run in blocks of 10 s, up to 60 s. **Steady criterion:** over the last 1 s, the RPM span ≤ 5 rpm and the p_m span ≤ 0.1 kPa. If 60 s pass without meeting it, the fixture FAILS. Record the snapshot hash, generation command and tick count. |
| **FX-DYNO(n)** (I1b) | FX-IDLE, then dyno `constant_speed` at `n` rpm with `in.accelerator_analog = 1`: `in.dyno_mode` stamped before `in.dyno_setpoint` in the same tick (C2.18). For V-10. |
| **FX-SMOOTH** (I1b) | FX-IDLE with `in.accelerator_analog = α_S` (0.025 from draft 2.12; 0.05 before) and dyno `fan`, its setpoint T_ref chosen by bisection for a steady 3,000 ± 50 rpm; generation pre-registered in V-09 A (R6v nit). Used only by V-09 A. |
| **IN-TAP-HOLD** | Channel **`in.accelerator_analog`** (no ramp), in sim time from tick 0. Value 0 for 0–0.5 s; 1.0 for 0.5–0.6 s (a 100 ms tap); 0 for 0.6–2.0 s; 0.3 for 2.0–4.0 s (a 2 s hold); 0 for 4.0–10.0 s. |

## 3a. I1a applicability matrix (R2 N2)

- **I1a** = runs in I1a on FX-PRESCRIBED or FX-PRESCRIBED-STOPPED.
- **I1b** = BLOCKED in I1a until the engine model exists, for the reason given.
- **I2** = needs the UI.
- Every I1a sub-case is **rerun in I1b** with hash layout 2, on FX-IDLE unless the row names another fixture. The exceptions are V-12 a–d, which test the I1a test component only. I1a evidence is never reused as I1b evidence (C2.20 §3.3).

| Case | Sub-case | Increment | Reason if not I1a |
|---|---|---|---|
| V-01 | a, a2, b–h | I1b | Needs the torque model, RPM response, idle control and FX-IDLE |
| V-02 | a, b, c, e | I1a | Pedal handling only |
| V-02 | `vehicle.speed` rule | I1b | `vehicle.speed` exists only in the BNR34 package (I1b) |
| V-02 | d | I2 | UI |
| V-03 | a, b, b2, c, d, d2, d3, d4, e, e2, f, h1–h6 (pedal rules; h4 dyno part in I1b) | I1a | Pedal handling only |
| V-03 | "RPM returns toward idle" rule | I1b | Needs the engine model. In I1a, ω returning toward ω_idle is covered by V-12 a. |
| V-03 | g, i1–i6 | I2 | Presentation adapter (C2.13, C2.14, C2.16 adapter rules), run headless through hook 15 |
| V-04 | a, b, c, d(i), d(iii) | I1a | — |
| V-04 | d(ii) for layout-1 fields | I1a | — |
| V-04 | d(ii) for layout-2 fields (air path, controllers, dyno) | I1b | Those fields do not exist in I1a |
| V-04 | e | I2 | UI |
| V-05 | a–i, j1–j3 | I1a | Kinematics, θ* and events need only θ and ω. **I1b rerun (R3v N-4):** a–i and j2–j3 on FX-IDLE; j1 on the package's `engine_off` state (ω = 0), because FX-PRESCRIBED-STOPPED is a test package and does not exist in I1b. |
| V-05 | j1b | I1b | Needs ignition off and a stopped engine |
| V-05 | k (faulted bookkeeping) | I1b | The fault guard is I1b scope (C2.15 §7) |
| V-05 | thermodynamic record | I1b | No thermodynamic state in I1a |
| V-06 | all | I2 | UI |
| V-07 | a–d | I1a | The C2.20 law drives ω from the pedal, so replay exercises the input → state path |
| V-07 | e | I2 | UI |
| V-08 | a–c | I1a | — |
| V-08 | b2 (display interpolation), d | I2 | UI (C2.14: the interpolation half of b is an I2 case) |
| V-09 | A, B, C (C1–C4) | I1b | Convergence of the engine model. A also needs fixture FX-SMOOTH and hook 14 (`--n-sub`). |
| V-10 | all | I1b | Engine model and dyno |
| V-11 | all | I2 | UI inspection |
| V-12 | a–d | I1a only | Test component. Not rerun in I1b. |
| V-12 | e | I1b | Needs the I1b build: header check order and layout per package (C2.20) |
| V-12 | f | I1b | C2.15 §7: I1a re-recordings in the I1b build must reproduce the layout-1 per-tick hashes, trace and events (R8v M-2) |
| V-13 | a–e | I1b | Dyno mode entry (C2.18, C2.20) |
| V-14 | a–g | I1b | I1b core rules (C2.15 §7, C2.17, C2.20) |
| V-14 | h, i | I1b | ecu.basic_ice@1 load-time check (engineering rev 7 §4.4, ADR-001 rev 7 §3, C2.23); engine-side components need ice.mean_value (C2.22) |
| V-15 | a–i | I1b | Overrun plenum margin and idle-PI rev 7 rules (F-1) |

## 3. Cases

### ENG-001-V-01 | Neutral tap and hold: response, zero speed, return toward idle

- **Status:** NOT RUN (I1b). **Mode:** headless. **Initial state:** FX-IDLE. **Inputs:** IN-TAP-HOLD over `N(10 s)` ticks.

| # | Check | Threshold | Label |
|---|---|---|---|
| a | `vehicle.speed == 0.0` at every tick (exact; −0.0 accepted, NaN fails), and the same for any wheel or driveline speed signal. | exact | [IND] (requirement text). **Holds by construction in ENG-001** (R1b m1): `vehicle.speed` is a constant and no driveline exists. A PASS is a regression guard only, **not evidence of physical decoupling**, until a driveline exists (M2). |
| a2 | Starter off: `in.ignition == run` on every tick, so `T_start = 0` (engineering §4.1). If the architect adds a `T_start` signal (A2), it must be 0 on every tick. | exact | [IND] (engineering §4.1) |
| b | `p == 1.0` on every tick with sim time in [0.5, 0.6) s | exact | [IND] (C2.20 §3.2) |
| c | Max RPM in 0.5–1.0 s ≥ mean RPM in 0–0.5 s + 100 rpm | ≥ 100 rpm | [INT] |
| d | `p == 0.3` on every tick in [2.0, 4.0) s | exact | [IND] (C2.20 §3.2) |
| e | Sign consistency (see the definition below) | 0 violations; ≥ 1,000 evaluated ticks; sign-change and clamp exclusions ≤ 10 % of the eligible ticks | [IND] (Newton's 2nd law) / [INT] minimum and cap |
| f | \|RPM(10 s) − N_idle\| ≤ 50 rpm, and RPM ≥ 0.8·N_idle on every tick after 0.6 s | ±50 rpm; ≥ 0.8·N_idle | [INT]. N_idle is declared and ESTIMATED (C2.20 Q3). |
| g | RPM ≤ 1.01·N_lim; no NaN or Inf in any signal | as stated | [INT] |
| h | RPM standard deviation ≤ 25 rpm over 0–0.5 s and over 8–10 s | ≤ 25 rpm | [INT] |

**V-01 e definition (R1b m2; R2v L1).**

- **Samples.** Let `T(k)` be the net crank torque `T_ind − T_fric − T_pump − T_load` published for the state at the **end** of tick `k` (hook 10). For tick `k+1`, the start value is `T(k)` and the end value is `T(k+1)`.
- **Rule.** Tick `k+1` is evaluated if `T(k)` and `T(k+1)` have the same sign and both have \|T\| > 0.5 N·m. On evaluated ticks, `sign(ω(k+1) − ω(k))` must equal that sign.
- **Dead band (R3v N-2).** Ticks where \|T(k)\| ≤ 0.5 N·m or \|T(k+1)\| ≤ 0.5 N·m are **not eligible**. They are counted and reported, but they are not in the denominator. R3v estimates they are about 35 % of a near-idle run, so counting them against the cap would make the result INCONCLUSIVE by construction.
- **Exclusions.** Among eligible ticks, those whose end signs differ and those where ω is clamped at 0 are excluded and counted.
- **Cap and minimum.** Excluded eligible ticks must be ≤ 10 % of eligible ticks, **and** at least 1,000 ticks must be evaluated. If either fails, the result is **INCONCLUSIVE**, not PASS.
- **Why end values and not a tick-averaged torque.** A tick-averaged torque built from Δω or ΔKE would make the check a tautology. RK4 can legitimately differ in sign only when the net torque crosses zero inside the step, and those ticks are excluded. Magnitude is covered by engineering D4.

### ENG-001-V-02 | Short taps register (C2.20 §3.2 edge latch, peak hold)

- **Status:** NOT RUN. **Increments:** see §3a. **Initial state:** FX-PRESCRIBED (I1a) or FX-IDLE (I1b).
- **Ramp convention (C2.20 §3.2).** The key ramp increments in the press tick by `r_up = dt/0.15` and decrements from the tick the release applies by `r_dn = dt/0.10`, clamped to [0, 1].

| Sub | Input | Expected | Label |
|---|---|---|---|
| a | `in.key_w` true then false, both stamped for tick `k` | `p(k) = min(1, r_up)`. The release applies at `k+1`. For j ≥ 1, `p(k+j) = max(0, p(k) − j·r_dn)`. At dt = 1 ms: `p(k) = 1/150` and `p(k+1) = 0`. | [IND] (C2.20 §3.2) / [INT] tolerance 1e-12 |
| b | `in.key_w` true at `k`, false at `k + n` with `n = N(0.1 s)` | For 0 ≤ i < n, `p(k+i) = min(1, (i+1)·r_up)`. Let `P = p(k+n−1)`. For j ≥ 0, `p(k+n+j) = max(0, P − (j+1)·r_dn)`. At 1 ms, P = 100/150. | [IND] / [INT] 1e-12 |
| c | `in.accelerator_analog` 0.5 then 0 in tick `k`. Second form: 0.2, 0.7, 0.4, 0.1 in tick `k`. | `p(k) == 0.5`, `p(k+1) == 0.0`. Second form: `p(k) == 0.7`, `p(k+1) == 0.1`. Basis: analog peak hold, C2.20 §3.2. | [IND] (requirement text "support short taps"; C2.20 §3.2) |
| d | UI: W press and release inside one render frame at 30 fps; and a pointer tap at rate 1/1000 | Same as (a) and (c) | [IND] |
| e | Key auto-repeat (R2v L6): `in.key_w` true at `k`, then true again every `N(0.033 s)` ticks with no false in between, until false at `k + N(0.5 s)` | The `p` trace and `H` sequence are bitwise identical to a run with a single true at `k` and false at `k + N(0.5 s)`. Repeats are not new presses. | [IND] (C2.20 §3.2 "key-down edge") |

- I1b only: `vehicle.speed == 0.0` at every tick.

### ENG-001-V-03 | Release on focus loss and disconnect (C2.20 §3.2 release_all and latch)

- **Status:** NOT RUN. **Increments:** see §3a. **Initial state:** FX-PRESCRIBED (I1a) or FX-IDLE (I1b).
- **Holds:**
  - **K** = `in.key_w` true from 0.5 s (ramp reaches 1.0).
  - **A** = `in.accelerator_analog` 0.6 from 0.5 s.
  - **KA** = both.
- Unless stated otherwise, `release_all` is stamped for tick `k_r = N(1.5 s)`.

| Sub | Scenario | Expected |
|---|---|---|
| a | K, release_all; the key stays down | `p(k_r) == 0.0` exactly (ramp bypassed and reset). `p == 0` until a new key-down edge. |
| b | A, release_all; analog stays at 0.6 with no further commands | `p(k_r) == 0.0`. `p == 0` thereafter. |
| b2 | (R2v M-3) A, release_all. Then analog resubmitted with no dip: 0.6 at 1.6 s, 0.7 at 1.7 s. Then 0.04 at 1.8 s and 0.6 at 1.9 s. | `p == 0` over [k_r, N(1.8 s)). `p == 0.04` over [N(1.8 s), N(1.9 s)); the re-arm value is itself applied (C2.20 §3.2). `p == 0.6` from N(1.9 s). |
| c | KA, release_all | `p(k_r) == 0.0`; both sources latched off. |
| d | (R4v L-5; C2.20 §3.2) K, then **only** `device_disconnected` is stamped for `k_r`, with no release_all. The key stays down. | Same as (a): `p(k_r) == 0.0`, and `p == 0` until a new key-down edge. The event alone implies release_all at its tick. It is in the recording at `k_r`. |
| d2 | (R4v L-5; R5v N-3) As (d), but `device_disconnected` and then `release_all` are both stamped for `k_r`. Under C2.13 the adapter never sends a release_all of its own, so this is a scripted core-idempotence check, not adapter behaviour. | The `p` trace and the `H` sequence are bitwise identical to (d): the second release_all in the same tick changes nothing. |
| d3 | (C2.20 §3.2) As (d), with `focus_lost` alone in place of `device_disconnected` | Bitwise identical to (d). |
| d4 | (R5v N-3) No key. Stamped for `k_r` in this order: analog 0.9, `device_disconnected`, analog 0.03, analog 0.5 | `p(k_r) == 0` (implied release_all; the 0.9 before it is discarded). `p(k_r + 1) == 0.5` (0.03 re-arms, the last value applies). `p == 0` before `k_r`. |
| e | (a), then at 2.5 s `focus_regained` with the key still down; key up at 3.0 s; key down at 3.2 s | `p == 0` over [k_r, N(3.2 s)). From N(3.2 s) the ramp starts from 0: `p(N(3.2 s)) = r_up`. |
| e2 | (R2v L6) As (e), but between 2.5 s and 3.0 s the adapter sends auto-repeat `in.key_w` true every 33 ms | Same as (e). Auto-repeat is not a key-down edge. |
| f | (b), then analog 0.04 at 2.5 s and 0.6 at 2.6 s (R2v L7; C2.20 §3.2) | `p == 0` until 2.5 s. `p == 0.04` over [N(2.5 s), N(2.6 s)). `p == 0.6` from N(2.6 s). |
| g | (I2; C2.13 adapter rules; R5v N-3) UI: hold W, Alt-Tab away with the key held for 2 s; hold the gamepad RT trigger and unplug the gamepad | The adapter emits `focus_lost` (resp. `device_disconnected`) **exactly once**, stamped no later than the next tick after the OS event, within 1 render frame + 1 tick, and **no release_all of its own** (checked in the recording). Right after focus_lost it submits `in.key_w` false (C2.13 (a)). After device_disconnected it submits **no** analog 0, because a 0 would re-arm the analog source (C2.16): the recording holds no analog command after the device_disconnected until the pad is reconnected and moved. The app then behaves as (a), (e) and (d). Runs headless through hook 15 (C2.14 (e)) with a scripted OS event stream. |
| h1 | (C2.20 §3.2 "release_all within a tick", analog only) All stamped for tick `k_r` in this order: analog 0.9, `release_all`, analog 0.03, analog 0.8, analog 0.5. No key input. | `p(k_r) == 0.0`. The 0.9 before the release is discarded. 0.03 re-arms the trigger. At `k_r+1` the **last** value applies, not the peak: `p(k_r+1) == 0.5`. |
| h2 | (R3v N-6, key only) The key was not held before (raw `in.key_w` false). Stamped for `k_r` in order: `release_all`, `in.key_w` true. No analog input. | `p(k_r) == 0.0`. The raw false→true change is a key-down edge (C2.13), so the key re-arms and takes effect from `k_r+1`: `p(k_r+1) == r_up` exactly. |
| h3 | (C2.13 raw key state) The key is held from 0.5 s (raw true). Stamped for `k_r` in order: `release_all`, `in.key_w` true (auto-repeat). | `p(k_r) == 0.0`. Raw state was already true and release_all does not reset it, so the repeat is **not** an edge: `p == 0` from `k_r` until a key-up followed by a key-down. |
| h4 | (C2.11 release-tick scope) Key held from 0.5 s. Stamped for `k_r` in this order: `in.ignition` (a value different from the current one), analog 0.6, `release_all`. In I1b also `in.dyno_mode` = constant_torque then `in.dyno_setpoint` = 50 N·m (in that order, C2.18: a setpoint stamped before the mode command is overwritten by the mode-entry reset) before the release_all. | `p(k_r) == 0` and `p == 0` thereafter (the analog 0.6 is discarded). The ignition (and in I1b the dyno mode and setpoint) commands **do** apply: the ignition state from tick `k_r` equals the submitted value, and H differs from the same run without those commands. **I1b, setpoint not dropped (R9v L-6):** `dyno.T_load` (hook 10) is > 0 from tick k_r + 1 and reaches 50 N·m within 1e-9 by the end of the 0.2 s ramp (while ω > 0), and H differs at every tick from k_r + 1 on from the same run with `in.dyno_mode` only (whose T_load stays 0). |
| h5 | (I1a, headless, **R6v L-6**) Key held from 0.5 s. Stamped for `k_r` in this order: `in.key_w` false, `release_all`. Key-down at 3.2 s. | `p(k_r) == 0` and `p == 0` until 3.2 s. The raw key false is tracked through the release (C2.11), so the 3.2 s key-down is an edge: `p(N(3.2 s)) == r_up`. |
| h6 | (I1a, headless, **R6v L-6**; the C2.13 (a) adapter pattern) Key held from 0.5 s. Stamped for `k_r` in this order: `focus_lost`, `in.key_w` false. Key-down at 3.2 s, with no focus_regained before it. | `p(k_r) == 0` and `p == 0` until 3.2 s. `p(N(3.2 s)) == r_up`. H and `p` identical to the same run with `release_all` in place of `focus_lost`. |
| i1 | (I2; C2.13 (a), R4b D-e) Hold W, Alt-Tab away, **release W while unfocused**, return, then press W once | `p` ramps from the first press after return: `p(k_p) == r_up` at the press tick `k_p`. The recording holds focus_lost followed by `in.key_w` false in the same tick. |
| i2 | (I2; C2.13 (a)) Hold W, Alt-Tab away and back **while still holding W** (OS auto-repeat running) | `p == 0` from the focus_lost tick until W is released and pressed again; then `p(k_p) == r_up`. |
| i3 | (I2; C2.13 (b), C2.14 (d), C2.16; R4b D-f, **R6v M-1**) Through hook 15: a scripted pad axis trace, RT held at 0.6, then released slowly at 0.0005 per frame (60 Hz frames) to its rest value; a second trace releases at 0.05 per frame. ε = 0.001 (analog change threshold) and the rest dead zone (raw < 0.02) are as declared in design/ENG-001_ui.md §4.1 (D4b, passed in R4c; C2.14 (d)). The trace's rest value is **0**: the final raw value is 0.0, inside the dead zone. i3 needs only hook 15. | On **every tick** from the start of the release until 0.5 s after rest: \|p(k) − control(k)\| ≤ ε, where control(k) is the dead-zoned trace value at the frame that drives tick k (0 while the raw value is inside the dead zone; C2.16). Once control is 0, `p == 0` exactly from the next tick, and the last analog value submitted is exactly 0. A defective adapter that compares with the last *polled* value (R4b D-f) fails the slow trace: p stays at about 0.6. Both traces must pass. [IND] (C2.13, C2.14) / [INT] the frame-to-tick mapping. |
| i4 | (I2; C2.10 adapter rules, R4 D-a) W key-down and key-up delivered inside one render frame (synthetic OS events) | Both reach the core as commands for the same tick: `p == r_up` for that tick, then the release ramp. Same for one pointer press and release on the pedal inside one frame: `p > 0` for one tick. |
| i5 | (I2; C2.10, C2.13) One Alt-Tab that raises both window blur and hidden; one unplug that the platform also sees through polling | The recording holds exactly one `focus_lost` and exactly one `device_disconnected`. |
| i6 | (I2, hook 15; C2.14 (c), **R6v L-7**) W held 2 s with OS echo key-downs every 33 ms, then released | The recording holds exactly one `in.key_w` true (the real up→down transition) and one false; no echo key-down is ever submitted. `p` on every tick equals a headless run (hook 2) of the same fixture whose schedule has exactly one `in.key_w` true and one `in.key_w` false, stamped at the ticks the recording holds. |

- **Labels:** [IND] (C2.20 §3.2; requirement text) for the release itself. [INT] for the UI latency.
- I1b only: `vehicle.speed == 0.0` throughout, and RPM returns toward idle as in V-01 f.

### ENG-001-V-04 | Pause and view invariance against the C2.20 §1 hash

- **Status:** NOT RUN. **Increments:** see §3a.
- **Initial state:** FX-PRESCRIBED (I1a) or FX-IDLE (I1b), with IN-TAP-HOLD. `pause` is stamped for tick `N(2.5 s)`, during the hold, while ω is changing. Record `k_p` and `H(k_p)`.

| Sub | While paused | Expected |
|---|---|---|
| a | 10,000 `snapshot()` and `state_hash()` reads | Tick, `H`, the **snapshot hash** and the event log are unchanged (C2.14: snapshots are compared by snapshot hash; snapshot bytes are informative until a serialisation hook exists). |
| b | Rate changed through 1/4, 1/10, 1/100, 1/1000 and back to 1 | `H` and tick are unchanged (rate is excluded). |
| c | (R2v L2) Run `step_angle(1°)`; it runs ≥ 1 tick because θ* = θc on pause. Repeat `step_angle(1°)` (at most 10 times) until `θc − θ* > 0`; if that never happens, the sub-case is **INCONCLUSIVE**. Take a new baseline of tick and `H`. Submit `in.accelerator_analog` 0.8 stamped for the next tick, without resuming. Then `step_angle(Δ)` with `Δ = (θc − θ*)/2`. That changes Δ, so θ*_base resets (C2.20 §3.1), and exactly zero ticks run. No `advance` is issued between the 1° steps and this step: under C2.9 an advance while paused re-syncs θ* := θc, which would remove the θc − θ* > 0 condition. θ* never lies ahead of computed state except by the step target itself. | Against the baseline: `H` and tick unchanged; θ* changed; the step status is ok with 0 ticks. On resume, the queued 0.8 applies at the first tick after the baseline. |
| d | **Positive controls.** (i) One `advance(1)` changes `H`. (ii) Perturbing each field present in the current `hash_layout`, one at a time, changes `H` (hook 11). (iii) Changing only an excluded item (rate, paused, θ*, queue for ticks not yet run) leaves `H` unchanged. | (i) and (ii): `H` changes every time. (iii): `H` never changes. |
| e | UI: orbit, pan, zoom, translucent and section toggles, engine → cylinder 1 → home, rate changes, then wait 30 s of wall time | The F3 tick and `H` are unchanged. The piston scene-node position equals `kin(θ*)` within 1e-5 m. |

- **Labels:** [IND] (requirement text; C2.20 §1, §3.3) for exact equality. [INT] for the 1e-5 m float32 tolerance.

### ENG-001-V-05 | Step one four-stroke cycle on θ* (C2.20 §3.1)

- **Status:** NOT RUN. **Increments:** see §3a. **Initial state:** FX-PRESCRIBED (I1a; ω = 94.25 rad/s, so 5.4° per tick at 1 ms) or FX-IDLE (I1b).
- **Exact start placement (R2v L3).** For each target cycle phase φ₀ ∈ {0°, 37.5°, 359.9°, 719.99°}:
  1. Load fresh and pause at tick 0, so θ*_base = θc(0).
  2. Run `step_angle(Δ₀)` once, with `Δ₀ = θ_target − θ*_base`. Here `θ_target` is the first unwrapped angle with phase φ₀ that is ≥ θ*_base + 1°. Δ₀ is a new step size, so θ*_base resets.
  3. Check `|θ* − θ_target| ≤ 1e-9°`. Then θ*₀ := θ*.
- **Inputs:** three separate runs, each repeating the placement above from a fresh load: (A) one `step_angle(720°)`; (B) 720 × `step_angle(1°)`; (C) 72 × `step_angle(10°)`. If the run's step size differs from Δ₀, its first call changes Δ, so θ*_base := θ*₀ and n restarts. If it equals Δ₀ (φ₀ = 0° gives θ_target = 720°, the same size as run A's 720° step), Δ is unchanged: θ*_base stays at 0 and n continues (n = 2 after run A). Either way θ*_end = θ*₀ + 720° (R4v L-6). Check a uses the θ*_base, n and Δ returned by hook 3.

| # | Check | Threshold | Label |
|---|---|---|---|
| a | `θ*_end − θ*₀ = 720°`, with `θ* = θ*_base + n·Δ` (closed form, no running sum) | \|err\| ≤ 1e-9° | [IND] (C2.20 §3.1) / [INT] tolerance |
| b | Both camshafts (intake and exhaust): `kin_cam(θ*_end) − kin_cam(θ*₀) = 360°`, and the cam/crank ratio is 0.5 at every θ*. The ratio check is tautological while the cam angle is defined as θ/2 (R1b n2); it is kept as a guard. | ≤ 1e-9°; ratio ≤ 1e-12 | [IND] (four-stroke 2:1) |
| c | **Tick minimality after every step call** (R2v L5), gating per C2.20 §3.1: `θc(k_end − 1) < θ* ≤ θc(k_end)`, or zero ticks if θ* ≤ θc already. `θ* ≤ θc < θ* + ω·dt` is reported for information only. | exact | [IND] (C2.20 §3.1) |
| d | Cylinders 1–6: piston pin position, rod angle, and every intake and exhaust valve lift from `kin(θ*_end)` equal those from `kin(θ*₀)` | 1e-9 m; 1e-9°; 1e-9 m | [IND] (720° periodicity) / [INT] tolerance |
| e | Per cylinder, the stroke label is the same at θ*_end as at θ*₀ | exact | [IND] |
| f | Core events with crossing angle in the **half-open** window (θ*₀, θ*_end]: per cylinder exactly 2 TDC, 2 BDC, and 1 each of IVO, IVC, EVO, EVC and spark. Angles are non-decreasing, with ties ordered per ADR §5.3. **Simultaneous events (C2.12):** events whose nominal angles mod 720° are the same double value carry **bitwise-identical** fractions (and tick), and are ordered by firing position (1-5-3-6-2-4), then kind (TDC, BDC, EVO, EVC, IVO, IVC, spark). Events at different nominal angles are ordered by fraction. No tolerance is used: simultaneous events whose fractions differ in any bit are a FAIL. **Expected groups per 720° (R6v L-1),** from the firing offsets (cyl 1 0°, 5 120°, 3 240°, 6 360°, 2 480°, 4 600°) and the data phases (EVO 121°, EVC 357°, IVO 357°, IVC 597°, spark 700°), listed in the required log order: six 3-way groups, 117°: IVC 3, EVC 2, IVO 2; 237°: IVC 6, EVC 4, IVO 4; 357°: EVC 1, IVO 1, IVC 2; 477°: EVC 5, IVO 5, IVC 4; 597°: IVC 1, EVC 3, IVO 3; 717°: IVC 5, EVC 6, IVO 6. Six TDC pairs: 0° and 360° (1, 6), 120° and 480° (5, 2), 240° and 600° (3, 4). Six BDC pairs: 180° and 540° (1, 6), 300° and 660° (5, 2), 60° and 420° (3, 4). Twelve single events: EVO and spark of each cylinder. Group membership is derived from data/, never from the reported angles. | exact counts, fractions and order | [IND] |
| g | Firing TDC offsets {0, 120, 240, 360, 480, 600}° mod 720, each used once, in firing order 1-5-3-6-2-4 | ≤ 1e-9° | [IND] (even-fire inline 6). The order is **provisional** (C2.20 Q10). |
| h | (A), (B) and (C) end at the same `k_end`, with bit-identical `H(k_end)` and identical θ*_end | exact | [IND] (C2.20 §3.1) |
| i | Zero-tick steps are allowed and counted. No step leaves the core behind θ* (see c). | as in c | [IND] |
| j1 | **Stopped crank** (R2 N1; R3v N-7). FX-PRESCRIBED-STOPPED in I1a, `engine_off` in I1b, paused at tick 0 with ω = 0. Calls: `step_angle(5°)`, `step_angle(10°)`, `advance_until_angle(θc + 1 rad)`. Then resume. **In I1b only, stamp `in.ignition = start` for the next tick (R4v M-A)**, because `engine_off` has no torque source otherwise. Run `advance(1)` until ω > 0, at most N(1 s) ticks; if ω is still 0, the sub-case is INCONCLUSIVE. Then pause and `step_angle(10°)`. | Each of the first three calls is refused with status "crank stopped", and no tick runs. After each refusal, `H` and tick are unchanged, and the hook 3 returns show θ*, θ*_base, n and Δ unchanged. Δ is still unset (C2.20 §3.1). The final `step_angle(10°)` is accepted: hook 3 returns θ*_base = θc at the pause (C2.13: reset on pause), n = 1, Δ = 10°, θ* = θ*_base + 10°, and rule c holds. | [IND] (C2.20 §3.1) |
| j1b | **Refusal keeps a set Δ** (I1b only; C2.20 §3.1, R3v C-4). FX-IDLE, paused, `step_angle(5°)` accepted (Δ = 5°). Resume; `in.ignition = off`; run until ω = 0 (D5); pause; `step_angle(10°)`. | The 10° call is refused ("crank stopped"). Hook 3 returns Δ = 5°, which persists across the resume and pause (C2.13). It also returns θ*_base = θc at the pause and n = 0, from the pause reset, and θ* = θc. All four are unchanged by the refusal. | [IND] (C2.20 §3.1) |
| j2 | **Not reached** (R2 N1). FX-PRESCRIBED: `advance_until_angle(θc + 10⁶ rad)` | Exactly **N(10 s) = round(10 s/dt)** ticks run (10,000 at dt = 1 ms). Status "not reached". Afterwards hook 3 returns θ* = θc, θ*_base = θc and n = 0, with Δ unchanged (C2.9a: θ* := target only when the status is ok; "not reached" never leaves θ* at the target). | [IND] (C2.20 §3.1) |
| j3 | After j2: `step_angle(10°)` | θ* = θ*_base + 1·10°, with θ*_base = θc from the end of j2. Rule c holds. | [IND] (C2.20 §3.1) |
| k | **Faulted bookkeeping** (I1b; C2.15 §7, ADR-001 rev 6 §5.1, §5.4; **R6v L-4**). **Path 1 (injection, always run; R9v L-4):** load FX-IDLE (≈ 950 rpm, ≈ 5.7° per tick), dyno `none`, no pedal; `pause` at load tick k_p (R10v nit: the pause op is applied right after the load, before any tick runs, so k_p is the fixture's start tick and no tick runs between the load and the first step call; in path 2 the pause op is applied between ticks, and k_p is the last tick run before it); arm hook 16 for tick label **k_f = k_p + 2** with reason `overspeed` (**draft 2.11, lead ruling after VR1b; wording d2.12:** k_p is sim.tick at the pause, the number of ticks completed, which is 0 for FX-IDLE. Tick labels are 0-based: the tick that runs while sim.tick = j carries label j, is trace row j and is the TICK of hook 16. d2.10 wrote k_p + 3, counting ticks from 1). Then `step_angle(10°)` (runs labels k_p and k_p + 1; ok; k_end = k_p + 2), `step_angle(10°)` (its first tick is label k_f: this is the faulting call), one more `step_angle(10°)`, one `advance(1)` and one `advance_until_angle` (delta 10°), each logged. The exact hook-16 command line is recorded. **Path 2 (natural overspeed):** FX-IDLE with `--no-limiter`, dyno `none`, `in.accelerator_analog = 1.0`; pause once the speed exceeds 8,500 rpm, then the same call sequence until a call returns "faulted". Path 2 is gated only if a fault occurs within N(10 s) of running; otherwise it is reported as "no natural fault" (not a FAIL). | The faulting call returns status "faulted" with 0 accepted ticks (path 1: the last accepted tick is label k_p + 1, k_end = k_p + 2), θ* = θ*_base = core θ of the last accepted tick, n = 0 and Δ = 10° kept. H and tick equal those of the last accepted tick, and `sim.fault = overspeed` (or the injected reason). Every later call returns "faulted" with 0 ticks and no change to H, tick, θ*, θ*_base, n or Δ. This includes the `advance(1)` call, whose ops record carries status "faulted" (freeze 3, R11; draft 2.9 did not gate advance's status because freeze 2 reported none). The **replay body** holds exactly one `{tick, fault, reason}` record (ADR-001 rev 6 §7), at the faulting tick. The event log is not gated for the fault (its schema defines no fault entry); whatever it holds is reported. `reset` clears the fault. | [IND] (ADR-001 rev 6 §5.4) |

**Expected ties in f (R1b m3; R2v L4, current data).**

- Cylinder pairs 1–6, 2–5 and 3–4 reach TDC and BDC together.
- With the provisional BNR34 cams, IVO = EVC at cycle angle **357°** (3° BTDC; data/BNR34.engine.params.json `intake_open` and `exhaust_close`).
- Spark is at cycle angle **700°** (20° BTDC, base timing, provisional).
- A start exactly on an event, such as φ₀ = 0° on cylinder 1 firing TDC, is handled by the half-open window.
- All event angles are taken from data/ at the package hash under test, never from this text.

**Common.** Thermodynamic state need not repeat; it is recorded in I1b for information. I1b only: `vehicle.speed == 0.0` throughout.

### ENG-001-V-06 | Return-to-car preserves tick, RPM, vehicle and pedal (I2, UI)

- **Status:** NOT RUN (I2). **Initial state:** FX-IDLE + IN-TAP-HOLD, driven by script. The headless run of the same schedule is the oracle.
- **(a) Paused.** Pause at 3.0 s. Navigate car → engine → cylinder 1 → home. Tick, `H`, RPM (bitwise), package id and version, and `p` are identical before and after.
- **(b) Running.** Navigate during 2.0–4.0 s; return home at 3.5 s; run to 10 s.
  - The tick counter is monotonic, with no reset.
  - Ticks per wall-clock second at rate 1 equal 1/dt within ±2 % ([INT]).
  - `H(k)` equals the oracle at every logged tick.
  - The vehicle is unchanged; `p == 0.3` through the return.
- **Both:** no solver reinitialisation is logged.
- **Labels:** [IND] for preservation; [INT] for the rate tolerance.

### ENG-001-V-07 | Replay determinism across render rates, including angle wrap and event order

- **Status:** NOT RUN. **Increments:** see §3a. **Initial state:** FX-PRESCRIBED (I1a) or FX-IDLE (I1b).
- **Inputs:** record IN-TAP-HOLD. Replay it:
  - headless;
  - in the UI (I2) capped at 30, 60 and 144 fps, and uncapped;
  - with a jittered frame time (uniform 5–50 ms, fixed jitter seed);
  - at playback rates 1 and 0.1.
  - In I1a, the "render rates" are synthetic-clock frame rates (hook 9) with the same values.

| # | Check | Threshold | Label |
|---|---|---|---|
| a | `H(k)` identical to the headless replay at every tick (`--hash-every 1`) | exact | [IND] (fixed step independent of rendering) |
| b | Event logs identical in entries, crossing angles and order | exact | [IND] |
| c | Unwrapped θc identical. Wrapped `θc mod 720` identical across every wrap, with no jump other than 720° → 0°. | exact | [INT] |
| d | The header holds the build id, package id, version and hash, dt, initial-state id and hash, seed and `hash_layout`. A replay with a different package hash, major version or `hash_layout` is refused with a message naming both values. | present; refusal | [IND] (ADR §7; C2.20 §3.3) |
| e | UI: the interpolated display θ lies between the bracketing tick states | always | [INT] |

- **Scope (C2.20 Q5):** bitwise equality only for the same build, machine and package hash. Cross-build and cross-machine deviations are recorded and are informational.

### ENG-001-V-08 | Slow motion is consistent simulation time

- **Status:** NOT RUN. **Increments:** see §3a. TimeControl is driven by a synthetic clock (hook 9) on FX-PRESCRIBED (I1a) or FX-IDLE (I1b).

| Sub | Synthetic clock | Expected | Label |
|---|---|---|---|
| a | 60 Hz frames for 10 s of real time at rate 1, 1/4, 1/10, 1/100 and 1/1000, with IN-TAP-HOLD | Ticks run = `floor(rate · T_real / dt)` ± 1. Tick indices contiguous. The `H(k)` sequence is a bitwise prefix of the rate-1 headless run. | [IND] (one clock) / [INT] ± 1 |
| b | Rate 1/1000 at 60 Hz | Tick spacing only: one tick per 60 frames, ± 1 frame (C2.14). | [INT] |
| b2 | (I2, C2.14; **R9v M-A**, **R10v L-3**, ADR-001 rev 7 §5.4) Rate 1/1000 at 60 Hz in the app, synthetic clock (hook 9) and UI readout (hook 13), FX-IDLE | **Per frame** f: let n + 1 be the latest completed tick, read from the hook 13 tick readout. α = acc/dt is computed by validation from the synthetic clock (accumulated scaled clock time minus (n + 1)·dt, divided by dt) and clamped to [0, 1). **Units:** θ is the unwrapped crank angle in **rad** (θ = 2π·(rev + frac)) and ω in rad/s throughout the computation, so ω·dt is in rad. θ_display(f) = H₃(θ(n), θ(n+1), ω(n)·dt, ω(n+1)·dt; α), the cubic Hermite form of ADR §5.4 (h₀₀θ(n) + h₁₀ω(n)dt + h₀₁θ(n+1) + h₁₁ω(n+1)dt), all in rad. The result is converted to degrees only for the comparison: \|θ_display,app − θ_display\| ≤ 1e-4°. It lies inside [θ(n), θ(n+1)] and is non-decreasing from frame to frame. Tick and H do not change between ticks. The display trails the newest tick by design. | [IND] (ADR §5.4) / [INT] 1e-4° |
| c | One synthetic frame of 1.0 s at rate 1 (spiral guard) | ≤ 250 ticks; `sim.behind_realtime` raised; tick size unchanged | [IND] (ADR §5.4) |
| d | UI, rate 0.1, paused at random ticks | Piston, cam and valve scene-node transforms equal `kin(θ_display)` within 1e-5 m and 1e-4°, read from the scene graph | [INT] |

### ENG-001-V-09 | Timestep convergence

- **Status (draft 2.13, R14v F-1):** I1b, bound to freeze 4 (ENG-001-I1b-4, 7bcea7e2…). **VR1b rev 1** (freeze 3, ENG-001-I1b-1): C1–C4 PASS; B FAIL on the d2.10 scenario (crosses the rev limiter); A INCONCLUSIVE (box unreachable with boost at α 0.05); fastest-dynamics rule FAIL on its d2.10 reading. **VR1b rev 2** (freeze 4, ENG-001-I1b-2): C1–C4 PASS; fastest-dynamics rule (d2.12) PASS; A PASS on the corrected FX-SMOOTH (ENG-001-FXS1, still under review at the time); B INCONCLUSIVE (no α_B of the d2.12 ladder qualified). **Rev 3** (ENG-001-I1b-3) runs the d2.13 B below. By the lead's ruling, A does not block the I1b gate if B and C pass (a loosening of the gate status, set after a result; §7). **A must PASS before I2 closes: it passed in rev 2, so A does not hold I2 open, unless the FXS1 review changes the fixture, in which case A is rerun** (R14v nit). **Mode:** headless. Sub-cases B and C run at `dt`, `dt/2` and `dt/4`, with the same `N(t)` rule for inputs. Sub-case A uses its own ladder (below).
- **Errors.** `e₁ = max|x(dt) − x(dt/2)|` and `e₂ = max|x(dt/2) − x(dt/4)|` at common sim times. Observed order `q = log₂(e₁/e₂)`.
- **Scheme order.** `p` is the formal order of the scheme the ADR names after H1 (RK4: 4). A semi-implicit plenum update must declare its own order.
- **Round-off floor (R2v M-2).**
  - If `e₂ ≤ ε_x`, `q` is not computable for x. That result is **INCONCLUSIVE**, not PASS.
  - The monotonic rule `e₁ > e₂` applies only where `e₁ > 10·ε_x`. Below that, x is recorded "at round-off floor": the monotonic rule is not applied, and the absolute thresholds still gate.

**Sub-case A: smooth.** Checks the formal order. Rewritten in draft 2.3 (R3v N-3) on the engineer's smooth box (engineering rev 2 §5.3).

- **Why it changed.** The draft-2.2 setup started from FX-IDLE. It crosses the η_i knot at 30 kPa (engineering §5.3 item 3), so it would have been BLOCKED. At the normal ladder (dt, dt/2, dt/4 with n_sub = 8), e₂ also falls below the round-off floor (R3v: e₂ ≈ 1.2e-13·max|x|).
- **Fixture FX-SMOOTH** (I1b; generation pre-registered here):
  1. Load FX-IDLE.
  2. Set `in.accelerator_analog = α_S` and the dyno to `fan` (T_load = k_fan·ω², engineering rev 6 §4.5, the spec's §5.3 example load): `in.dyno_mode` = fan first, then `in.dyno_setpoint` = T_ref in the same tick (C2.18). The setpoint is T_ref [N·m], the absorbed torque at 4,400 rpm; the dyno stores k_fan = T_ref/ω_ref² (ω_ref = 460.767 rad/s).
  3. Run until the steady criterion of FX-IDLE (§2) holds, at most 60 s.
  4. Validation chooses **T_ref** by bisection with the CLI, so that the steady speed is 3,000 ± 50 rpm. T_ref and the stored k_fan are recorded with the fixture hash.
  5. If no T_ref gives a steady state in that band, the fixture cannot be generated and A is **BLOCKED (missing fixture)**, with no run made; it is reported to the vehicle engineer (R5v N-5).
  - The `fan` load has no load ramp (engineering §4.5 ramps only `constant_torque`), so the case crosses no ramp end (R5v N-5).
  - **Why fan, not constant_torque (R4v L-4).** constant_torque has no restoring term. After the α step it leaves net ≈ +10 N·m, about 50 rad/s². With the crank mode at −1 to −2 s⁻¹, that would carry the speed up by 240–480 rpm, possibly to the η_v knot at 3,500 rpm. The fan load adds a restoring term of about +4.5 s⁻¹ (R4v, from spec §5.1).
- **Run.**
  - Load FX-SMOOTH with `--freeze-idle-pi` and `--no-limiter` (C2.20 hook 12). The idle PI is already inactive at α > 0.02; freezing it removes the activation switch.
  - The dyno stays `fan` with that T_ref (stored k_fan). Its torque depends on ω, so it is evaluated as the engine model does (the scheme's own treatment of T_load), with nothing held externally.
  - At t = 0, step α to α_A, then hold for 2 s.
  - α_A is the largest value in the ladder {α_S + 0.005, α_S + 0.0025, α_S + 0.00125} for which **every** run of the ladder in use stays in the box below.
- **Box** (engineering §5.3, with R3 E-b applied). No hook logs substep states (R4v L-4), so the box is checked **at every tick end of every run in the ladder, with a margin**:
  - 2,550 < N < 3,450 rpm (bounds 2,500 and 3,500);
  - 0.54 < p_m/p_b < 0.97 (bounds 0.5283 and 0.98: no choke switch, no regularisation band);
  - 30.5 kPa < p_m < p_amb − 1 kPa, stated separately (bounds 30 kPa and p_amb);
  - ṁ_cyl < 0.120 kg/s (bound 0.122);
  - α < 0.7.
  - **Margin rule (draft 2.5, R5v N-1).** The d2.4 rule (largest tick change against 1/10 of the margin) was INCONCLUSIVE by construction: the α step moves p_m by 0.2–0.7 kPa in its first tick, against a 50 Pa limit. It is replaced, before any I1b run, by a local rule against the **true bounds** (2,500 and 3,500 rpm; 0.5283 and 0.98; 30 kPa and p_amb; 0.122 kg/s):
    - At every tick end k of every ladder run, for each quantity x, let d_k be the distance from x_k to the nearest true bound and c_k = max(\|x_k − x_{k−1}\|, \|x_{k+1} − x_k\|) the larger adjacent tick change.
    - Require d_k > 2·c_k. Reason: inside the tick on either side of k, a smooth trajectory stays within c_k of x_k up to curvature terms, which the factor 2 covers at \|λ\|·h ≤ 0.5 (checked below). So no substep state can leave the box between two ticks that both satisfy the rule.
    - The tick-end box with margins above still applies. If the local rule fails at any tick, A is INCONCLUSIVE, with the tick and quantity reported.
    - The largest c_k of each quantity is still reported (informative).
  - R4v estimate (informative): steady p_m at α_A = 0.06 is about 96.5 kPa, about 4 kPa inside the p_m bound above.
  - **Corrected operating point (draft 2.12, pre-registered before any run of it; vehicle_engineer note ENG-001-FXS1).** VR1b rev 1 showed the α_S = 0.05 point leaves the box: the model boosts at any positive flow (p_b ≈ 119 kPa), so p_m ≈ 102–104 kPa > p_amb − 1 kPa. From draft 2.12, **α_S = 0.025** and the α_A ladder is **{0.03, 0.0275, 0.02625}**. The box, the margin rule, the bisection (bracket 10–1,000 N·m, steady 3,000 ± 50 rpm), the stability check, the n_sub ladder, the floor fallback (a new FX-SMOOTH at dt = 2 ms by the same procedure) and the pass rule are unchanged. The engineer's figures (0/3,000 ticks outside the box at every α_A on freeze 2) are informative; validation generates its own fixture and checks every tick. The old values (α_S 0.05; {0.06, 0.055, 0.0525}) are kept for the record of VR1b rev 1.
  - If no α_A stays in the box, A is INCONCLUSIVE and reported to the engineer.
- **Separate step ladder for A (pre-registered).**
  - dt_A = 1 ms, with substep counts n_sub ∈ {1, 2, 4} (h = 1, 0.5, 0.25 ms), set by test-only hook 14 `--n-sub` (C2.7).
  - e₁ = max over common ticks of \|x(h = 1 ms) − x(h = 0.5 ms)\|; e₂ = the same for 0.5 ms against 0.25 ms.
  - Inputs change only at t = 0, so the tick hold does not limit the order.
- **Stability along the trajectory.** Validation computes the local plenum eigenvalue with the engineer's formula (§5.1) from the logged state. It requires \|λ\|·h ≤ 0.5 at h = 1 ms. Inside the box, \|dΨ/dr\| ≤ 4.95 and A_eff ≤ 0.07·A_max + A0, so \|λ\| ≲ 283 s⁻¹ and \|λ\|·h ≲ 0.28. If the check fails, A is INCONCLUSIVE.
- **Floor fallback (pre-registered; scope per R4v L-4).**
  - Trigger: any of the four quantities has e₂ ≤ 100·ε_x on the 1 ms ladder.
  - Then the whole ladder repeats once at dt_A = 2 ms with n_sub ∈ {1, 2, 4} (h = 2, 1, 0.5 ms). It needs a new FX-SMOOTH generated at dt = 2 ms by the same procedure.
  - The 2 ms ladder **replaces** the 1 ms ladder for **all four** quantities, for α_A selection, for the box check and for the verdict. The 1 ms results are reported, for information only. Mixing ladders per quantity is not allowed.
  - The stability check becomes \|λ\|·h ≤ 0.6 at h = 2 ms.
  - If any quantity is still at or below ε_x on the 2 ms ladder, A is INCONCLUSIVE, never PASS.
  - R4v estimate (informative): the plenum e₂ is about 1e-9 relative, and the RPM and θc e₂ about 2.8e-11 relative. So the fallback will probably trigger, and q ≈ 4.06 is expected.
- **Pass.** For RPM, θc, p_m and p_b: e₂ > ε_x, and `q ≥ 0.8·p` (≥ 3.2 for RK4). [IND] (numerical analysis) / [INT] factor 0.8 and the ladder.
- **Reported (draft 2.13, R14v F-5).** The ratio e₂/ε_x for every quantity on both ladders (1 ms and 2 ms), so the distance from the round-off floor is visible. Reported, not gated.

**Sub-case B: tap and hold below the limiter (draft 2.11; scenario d2.13)**, with the idle PI frozen (hook 12, `--freeze-idle-pi`) and the limiter on (kept unreached by the selection rule).

- **Why it changed (lead ruling after VR1b).** The d2.10 scenario (IN-TAP-HOLD) holds 0.3 from 2.0 s to 4.0 s and reaches the 8,000 rpm fuel cut. The limiter is a discrete switch (engineering §5.3 item 11) and it toggled on different ticks at the three dt values, so the run measured the switch phase, not the convergence of the scheme. A convergence case must not cross a declared discrete switch. The d2.10 run is kept for information only, with its pre-limiter agreement.
- **Scenario IN-TAP-HOLD-B (pre-registered before any run of it).** As IN-TAP-HOLD, except that the hold over 2.0–4.0 s is **α_B** instead of 0.3: 0 for 0–0.5 s, 1.0 for 0.5–0.6 s, 0 for 0.6–2.0 s, α_B for 2.0–4.0 s, 0 for 4.0–10.0 s. FX-IDLE, idle PI frozen (hook 12, from d2.12), limiter on, ladder dt, dt/2, dt/4 as above. **Replaced in draft 2.13 (below); this d2.11/d2.12 form ran in VR1b rev 2 and was INCONCLUSIVE.**
- **Scenario IN-TAP-HOLD-B (draft 2.13, lead ruling after VR1b rev 2; pre-registered before any run of it; this is the scenario rev 3 runs).** The hold is shortened to 2.0–3.0 s and released at 3.0 s: 0 for 0–0.5 s, 1.0 for 0.5–0.6 s, 0 for 0.6–2.0 s, **α_B for 2.0–3.0 s**, 0 for 3.0–10.0 s. FX-IDLE, `--freeze-idle-pi` (hook 12) in every ladder run, limiter on, ladder dt, dt/2, dt/4. **α_B ladder: {0.2, 0.15, 0.1, 0.05, 0.04, 0.03}**, with the selection rule below unchanged (the largest value with `limiter_active` = 0 on every tick and peak RPM ≤ 7,500 rpm in every ladder run). **If no value qualifies, B is INCONCLUSIVE and goes back to the lead. No further change of scenario, ladder or margin is allowed.** Disclosure: scenario changed after an INCONCLUSIVE, with this known: α 0.05 peaked at 7,596.4 rpm at the end of the 2 s hold (d2.12 form). The convergence figures of that run were not read.
- **Choice of α_B (pre-registered rule; d2.11/d2.12 ladder, kept for the record).** α_B is the largest value in {0.2, 0.15, 0.1, 0.05} for which **every** run of the ladder has `limiter_active` = 0 on every tick **and** a peak RPM ≤ 7,500 rpm. The margin is 500 rpm below the 8,000 rpm cut, and it also stays below the 7,850 rpm restore threshold. If no value qualifies, B is INCONCLUSIVE and reported to the lead. The values tried, their peak RPM per dt and the chosen α_B are reported.
- **Idle PI frozen (draft 2.12, R13v M-1).** IN-TAP-HOLD-B is run with `--freeze-idle-pi` (hook 12) in every ladder run, so the run crosses no idle-PI activation switch. With the limiter rule above, it crosses no discrete switch of engineering §5.3 or §4.4. **A B failure from any other cause is a FAIL. It is not grounds for another scenario change.**
- **Disclosure (R13v M-1).** In the d2.10 run, over the ticks before the limiter first engaged, p_b was already non-monotonic (e₁ = 0.3796 Pa < e₂ = 1.279 Pa) and so was θc (e₁ = 0.2664° < e₂ = 0.3004°); both were within their absolute thresholds. That run crossed the idle-PI switch and is information only.
- **Other switches (reported, not gated).** The ticks where `fuel_cut` or `idle_active` change are reported per run.
- **Every engineering §5.3 point B can cross (draft 2.13, R14v F-2), with its kind.** B is gated on all of them as a FAIL if it fails (d2.12 rule); none is grounds for another scenario change. These lower the observed order but are crossed by any tap from idle:
  - item 1, η_v table knots (N = 1,500 … 6,800 rpm as RPM rises and falls): slope jump;
  - item 2, AFR blend at α = 0.7 and 1.0: the pedal steps through them at tick boundaries only (α is piecewise constant), so no step integrates across them;
  - item 3, η_i blend at p_m = 30 kPa (just above idle) and at p_m = p_amb: slope jump;
  - item 4, boost saturation at ṁ_cyl = 0.122 kg/s: slope jump, possible during the 1.0 tap and at the larger α_B;
  - item 5, flow-function choke at r = 0.5283: C¹;
  - item 6, flow regularisation at r = 0.98 (and 1/r = 0.98 in reverse flow): slope jump, crossed as the throttles open and close;
  - item 7, flow reversal at p_m = p_b: C¹ (linear band), possible on release;
  - item 8, pumping kink at p_m = p_amb: slope jump, crossed if the tap or the hold boosts p_m above p_amb;
  - item 18, pedal: analog steps at 0.5, 0.6, 2.0 and 3.0 s, at the same N(t) tick in every ladder run: input discontinuity.
  Not crossed by construction: item 11 (limiter, by the selection rule), items 12–14 (idle PI, frozen by hook 12), 15 (dyno, mode none), 16 (starter), 17 (fuel cut: ignition stays run and the limiter is not reached). Not expected (reported if crossed): 9 (friction fade, N = 30 rpm), 10 (ω clamp), 19 (plenum floor, a fault).
- The checks and thresholds below are unchanged from d2.10.

- Monotonic decrease (subject to the floor rule above), observed order reported, event order identical across the three dt values. Absolute thresholds, all [INT], peak over the run:

| Quantity (B, C) | Threshold |
|---|---|
| RPM | ≤ 0.5 % of the run's peak RPM |
| θc at end of run | ≤ 0.2 % of the crank travel over the run (R1b m6, draft 2) |
| Crank torque terms | ≤ 2 % of the run's peak \|net torque\| |
| p_m and p_b | ≤ 1 kPa |
| Turbo shaft speed (illustrative) | ≤ 1 % of its peak |
| Event crossing time error × ω at the crossing, in crank degrees (R1b m5) | ≤ 0.1° crank |

**Sub-case C: wide-open-throttle stiffness at the H1 operating points (R2v M-1).**

- **Setup.** Three runs: C1 at 4,400 rpm, C2 at 6,800 rpm, C3 at N_lim (C4, the setpoint change, follows below). Each run:
  - FX-IDLE, then dyno `constant_speed` at the setpoint and `in.accelerator_analog = 1.0`, held for 5 s. `in.dyno_mode` is stamped before `in.dyno_setpoint` in the same tick (C2.18: mode entry sets the setpoint to ω at entry; the setpoint command then applies).
  - Limiter on in C1 and C2. Limiter **off** in C3 (`--no-limiter`, C2.20 hook 12), because a constant-speed hold at the fuel-cut threshold would chatter the limiter and add a non-smooth event that is not part of the H1 question.
- **Guard and attribution (R3v N-5).**
  - **Dyno PI (draft 2.5; binding updated in draft 2.6, R6v L-3).** Engineering rev 6 §4.5 (R3d PASS; the PI is unchanged from rev 4) specifies the `constant_speed` PI: K_p = 21.6 N·m/(rad/s), K_i = 720 N·m/(rad/s·s), T_max = 600 N·m, ZOH once per tick on ω from the previous tick, conditional-integration anti-windup with I ∈ [0, T_max], I hashed. Mode entry sets I := 0; a **setpoint change does not reset I** (lead ruling on R3b E-low-1, written into engineering rev 6 §4.5; rev 3 still reset it). The engineer's calculator predicts +109 / +65 / +48 rpm overshoot at 4,400 / 6,800 / 8,000 rpm without boost lag (informative, not a gate).
  - **Guard:** the core's overspeed fault (ω > 2π·9,000/60 rad/s in any RHS evaluation or substep end, ADR-001 rev 6 §5.1; I1b scope per C2.15 §7) rejects the tick and halts the run with `sim.fault = overspeed`. The last accepted tick and the fault record are kept.
  - **Attribution rule, decided before any run (R4v L-3).** Applied in this order:
    1. **Scheme failures, at any time, whatever the dyno PI state:** NaN or Inf in any signal, or plenum oscillation. They are **FAIL**, attributed to the integration scheme, with one exception: a plenum oscillation that coincides with an alternating T_load is a PI limit cycle (below). Windup alone cannot cause NaN, Inf or a plenum oscillation.
       - Plenum oscillation: the tick-to-tick change of p_m alternates sign for ≥ 10 consecutive ticks, with each change > 1 Pa, **and** the tick-to-tick change of the logged dyno T_load does **not** alternate sign over the same ticks (R5v N-2). If T_load alternates over the same ticks, the oscillation is driven by the controller, not the scheme: the run is **INCONCLUSIVE: PI limit cycle (owner vehicle_engineer)**.
    2. **Dyno conformance (draft 2.5):** with the §4.5 anti-windup in force, the windup signature (overshoot > 500 rpm, the overspeed fault, or not settled by 3.0 s, **while T_load is held at 0 N·m with RPM above the setpoint** over that interval (R6v L-5); T_load = 0 below the setpoint is the normal free run-up) means the dyno does not implement §4.5. Such a run is **FAIL: dyno PI conformance (owner implementation_engineer)**, recorded separately; it is not a failure of the H1 scheme, and C is rerun after the fix. Where the CLI logs I (hook 12 fixtures or the trace), I outside [0, T_max] is the same FAIL.
    3. Not settled by 3.0 s **without** that windup signature is a **FAIL**: the run did not reach the operating point.
    4. Hold-window criteria (Rules below) are FAIL or PASS.
    5. Anything else is recorded with its signals, and the reviewer attributes it.
- **Why the C2.1 setup was replaced.** WOT from FX-IDLE against 300 N·m `constant_torque` stalls the engine. The R2v figure is about 209 N·m net at 900 rpm, below 300 N·m. The run would never reach the WOT operating points where the plenum is stiff.
- **Run-up arithmetic** (engineering §4 parameters, hand estimate, informative only):
  - The constant_speed absorber only absorbs (T_load ≥ 0), so below the setpoint the engine free-revs at WOT.
  - Without boost (p_m ≈ p_amb), net brake torque is about 0.36·ṁ·Q_LHV/(12·ω) − T_fric.
  - At 4,400 rpm: ṁ ≈ 0.157 × 101,325/170,325 ≈ 0.094 kg/s; T_ind ≈ 268 N·m; T_fric ≈ 53 N·m; net ≈ 215 N·m. With J = 0.20 kg·m² that is ≈ 1,075 rad/s².
  - At 8,000 rpm: η_v = 0.66, ṁ ≈ 0.127 kg/s, T_ind ≈ 201 N·m, T_fric ≈ 110 N·m, net ≈ 90 N·m, ≈ 450 rad/s².
  - Reaching 8,000 rpm from about 950 rpm (Δω ≈ 738 rad/s) therefore takes roughly 1–1.5 s even with no boost. Boost only shortens it.
  - At the setpoints the absorber torque is below its 600 N·m clamp: ≈ 392 N·m at 4,400 and ≈ 289 N·m at 6,800 rpm (the N1 anchors).
- **Rules.**
  - The setpoint must be reached (\|RPM − set\| ≤ 20 rpm) by 3.0 s and held through 5.0 s. A run that misses it is classified by the attribution rule above: FAIL: dyno PI conformance (owner implementation_engineer) if it shows the windup signature, otherwise FAIL (operating point not reached).
  - **Hold rule (draft 2.6, R6v L-9).** The d2.5 condition "p_m ≤ p_b + 1 Pa unless the H1 reverse-flow rule allows otherwise" could not be decided, because engineering §4.7 allows p_m > p_b (reverse flow) without a stated limit. It is removed as a gate; the largest p_m − p_b over the window is reported (informative). Over the 3.0–5.0 s hold window, at each of dt, dt/2 and dt/4: \|RPM − set\| ≤ 20 rpm on every tick; then across the ladder, the absolute thresholds above (B, C table) on the window, and e₁ > e₂ per the floor rule for RPM, θc, p_m and p_b. Each part is PASS or FAIL.
  - All [INT]. This sub-case shows whether the H1 fix is stable at the chosen dt.
- **C4: setpoint up-step without integrator reset (draft 2.5; draft 2.6 R6v L-2 and the lead's C4 ruling).** At dt only (not a ladder run). Continue C1 after its hold window: `in.dyno_setpoint` = 4,500 rpm is stamped for tick k_s = N(5.0 s), then held 2 s.
  - **Tick convention (R6v L-2).** T_load(k) is the load applied during tick k (trace row k). Per engineering rev 6 §4.5 it is computed once at the start of tick k from ω_{k−1}, the speed at the end of tick k − 1: e_k = ω_{k−1} − ω_set(k), u_k = K_p·e_k + I_k, T_load(k) = clamp(u_k, 0, T_max). The integrator update after tick k uses **e_k**: I_{k+1} = clamp(I_k + K_i·e_k·dt, 0, T_max) unless the anti-windup condition holds. So the setpoint change enters e at k_s, and the old-setpoint error e_{k_s−1} is the last one integrated before it.
  - Expected with I kept and no clamping: T_load(k_s) − T_load(k_s − 1) = −K_p·Δω_set + K_p·(ω_{k_s−1} − ω_{k_s−2}) + K_i·e_{k_s−1}·dt. With Δω_set = 2π·100/60 = 10.47 rad/s the P-term drop is 226.2 N·m, so T_load(k_s) ≈ 392 − 226 ≈ 166 N·m. A reset would give T_load(k_s) = 0.
  - **Gates (the lead's ruling: only the up-step and the settling time):**
    - \|T_load(k_s) − (T_load(k_s − 1) − K_p·Δω_set)\| ≤ 15 N·m, and T_load(k_s) > 0. [IND] (engineering rev 6 §4.5) / [INT] 15 N·m covers the last two terms: at steady hold \|ω_{k_s−1} − ω_{k_s−2}\| ≤ 0.2 rad/s (≤ K_p·0.2 = 4.32 N·m) and \|e_{k_s−1}\| ≤ 2.1 rad/s (20 rpm, ≤ 1.5 N·m), with margin.
    - Settling: \|RPM − 4,500\| ≤ 20 rpm from at most 1.0 s after k_s (that is, by t = 6.0 s) through t = 7.0 s. [INT]; the engineer's calculator settles a 2,400 rpm up-step (4,400 → 6,800 rpm) in 0.346 s at J = 0.30 (engineering/calc/ENG-001_dyno_pi.out.txt; its 0.633 s is the 3,600 rpm step 4,400 → 8,000).
  - The up-step past-setpoint excursion is **reported, not gated** (R6v recomputed about 10.5 / 16.6 / 21 rpm at J = 0.1 / 0.2 / 0.3).
  - **Down-steps are not gated** (lead ruling: the down-step undershoot with I kept, at worst −29.4 rpm for 8,000 → 4,400 rpm at J = 0.30, settling in 0.33 s, is intended bench behaviour). If a down-step is run for information, its undershoot and settling time are reported only.
  - The scheme and conformance attribution of C1–C3 applies to C4.

**Fastest dynamics rule (draft 2.11, lead ruling after VR1b; replaces the d2.10 rule below).** The rule applies to the integration step **h = dt/n_sub**, not to dt. Gate (**draft 2.12, R13v L-2**): **h·λ_max ≤ 1.0**, the ADR-001 §5.1 design rule (load-time n_sub = max(8, ⌈λ_max·dt/1.0⌉)), which lies inside the real-axis stability bound of classical RK4 (2.785; draft 2.11 gated on that bound). λ_max is the declared global bound of the stiff mode (engineering rev 7 §5.1; ADR-001 §5.1). The rule covers the **load-time** runs at dt, dt/2 and dt/4 (V-09 B and C, and every run without hook 14); runs with a hook-14 `--n-sub` override (V-09 A, V-12 a) are excluded. Reported per dt: n_sub, h, h·λ_max and the RK4 amplification factor R(−h·λ_max). The τ reported is the fastest declared time constant, **τ = 0.139 ms** (regularised WOT, λ ≈ −7,183 s⁻¹, engineering rev 7 §5.1), with h/τ. If no λ_max is declared, the rule is **BLOCKED**. Accuracy at the stiff WOT points is shown by sub-case C, not by this rule. [IND] (RK4 stability region) / [INT].

**Fastest dynamics rule (d2.10 text, replaced; kept for the record; VR1b applied it literally and it FAILed).** `dt` ≤ 1/10 of the fastest time constant the engineer declares under H1, **unless** the ADR's H1 scheme is A-stable or L-stable for that mode; in that case C is the gate. If no time constant is declared, the case is **BLOCKED**. [INT].

- V-09 shows numerical convergence only. It is not evidence of physical accuracy.

### ENG-001-V-10 | Calibration-only check: Nissan rated points (NOT validation)

- **Status:** NOT RUN (I1b). **Classification:** **[CAL]**. The two N1 anchors are the data the model is tuned to. Matching them is never reported as validation of the torque curve, transient response or controls.
- **Fixtures:** FX-DYNO(4400) and FX-DYNO(6800). Hold 5 s; average over the last 2 s.

| Point | Expected | Derived | Tolerance (gating, C2.20 Q4b) |
|---|---|---|---|
| 4,400 rpm | Brake torque 392 N·m | ω = 460.767 rad/s; P ≈ 180.6 kW (derived, **not** a published value) | ±1 % [INT] |
| 6,800 rpm | Brake power 206 kW | ω = 712.094 rad/s; T ≈ **289.3 N·m** | ±1 % [INT] |

- **Consistency:** `|P − T·ω| ≤ 1e-9·|P|` at every tick where power is reported. [IND] (definition of power).
- **Calibration loop (C2.20 Q11):** implementation reports residuals from the CLI; only vehicle_engineer edits data/; validation reruns V-10 itself on the final package hash. A PASS is recorded only from validation's own run.
- **Validation (separate):** no independent full-load or transient BNR34 traces exist. Transient and torque-curve validation is **BLOCKED: unavailable data**.

### ENG-001-V-11 | Honesty and labelling (I2, inspection)

- **Status:** NOT RUN (I2).
- Provisional parameters (firing order, numbering, rotation, valve and spark events, internal dimensions) carry a visible "provisional" marker.
- Values read only from search summaries carry the "summary only" qualifier (C2.20 Q8).
- Computed values are distinguished from sourced values.
- Turbo speed carries the "illustrative" tag (C2.20 Q7). Unavailable controls show a reason. The reduced-order gas model is disclosed.
- Each readout's label names its signal. For example, "Boost" shows `engine.p_boost`, not manifold pressure.
- **Label:** [IND] (Accuracy standard; C2.20 Q7, Q8).

### ENG-001-V-12 | I1a test component and scaffolding rules (C2.20 §3.3, §5)

- **Status:** NOT RUN (I1a). **Initial state:** FX-PRESCRIBED.

| Sub | Check | Expected | Label |
|---|---|---|---|
| a | **(R3v N-1; gates every I1a run.)** The prescribed law under IN-TAP-HOLD, at dt = 1 ms for `N(10 s)` ticks. **Reference**, computed in double precision by the test with `p(k)` held over tick `k` and ω_t(k) = 94.25 + 600·p(k): `ω_ref(k+1) = ω_t + (ω_ref(k) − ω_t)·e^(−dt/τ)` and `θ_ref(k+1) = θ_ref(k) + ω_t·dt + (ω_ref(k) − ω_t)·τ·(1 − e^(−dt/τ))`, starting from FX-PRESCRIBED. **Scale:** `ω_ref,max` = ω_idle + k = 694.25 rad/s, the largest target the law can reach. | **At every tick:** \|ω(k) − ω_ref(k)\| ≤ **6.94e-3 rad/s** (1e-5·694.25) and \|θc(k) − θ_ref(k)\| ≤ **1.0e-3 rad**. Max errors and the tick where they occur are reported. At p = 0 from FX-PRESCRIBED, ω stays exactly 94.25 rad/s. **Two runs, both must pass (R4v L-7):** (i) the default n_sub, read from `vss_cli --describe`; (ii) `--n-sub 1` (hook 14). Run (ii) is the discriminating one, because the margins below were computed for 1 ≤ n_sub ≤ 15. If the default n_sub is above 15, run (i) alone does not show the order, for example Euler at large n_sub. | [IND] (exact ODE solution) / [INT] tolerances. **Change from d2.2 (R4v L-2):** the ω gate is a **loosening of at least ×10**: from 1e-6·ω_ref, with ω_ref undefined (≤ 6.94e-4 rad/s for any ω_ref ≤ 694.25), to 6.94e-3 rad/s. The θ gate is a **tightening**: from an end-of-run check at 1e-6 of the travel (≈ 1.36e-3 rad over this run) to 1.0e-3 rad on every tick. Both changes were made before any run. **Margins** (validation/calc/V-12a_margins.awk, output beside it; same input, same reference): RK2 accepted at n_sub = 1 with ω error 7.61e-4 (×9.1 margin) and θ error 1.52e-4 rad (×6.6). RK4 accepted, errors ≤ 1e-9. Explicit Euler rejected even at n_sub = 15: ω 3.03e-2 (×4.4 over), θ 6.07e-3 rad (×6.1 over); at n_sub = 8 it is ×8.2 and ×11 over. |
| b | Single writer. A test package with two components declaring the output ω | Load refused, with a message naming both components. The previous package (if any) stays loaded. | [IND] (ADR §1 item 5) |
| c | Test-only loading. Load `ice.prescribed_speed@0`: (i) in a build with `VSS_TEST_COMPONENTS=OFF`; (ii) from a package outside `core/tests/` | Both refused with a clear message | [IND] (C2.20 §5) |
| d | Hash layout. Every `state_hash()` output, CLI hash line and recording header in I1a carries `hash_layout = 1`. H covers only the fields present in I1a, in C2.20 §1 order. | present; coverage per V-04 d(ii) | [IND] (C2.20 §3.3) |
| e | No reuse (C2.20 header check order: format, format_version major, core major, package_id, hash_layout, package major, package_hash; each refusal names both values). **C2.21 (R10v L-2):** a header that fails several checks is refused once, listing every failed check in that order; the first listed reason is the first failing check. In the I1b build: (i) a VR1a-2 recording (test package, layout 1) replayed against the BNR34 package; (ii) the same recording with only its header and body `hash_layout` changed to 2, replayed against the test package; (iii) the unmodified VR1a-2 recording against the test package; (iv) `vss_cli --describe` on both packages | Exit 3 for (i)–(iii). **Gated for each refusal:** the first listed reason, and that the listed reasons follow the C2.20 order. (i) first listed reason **package_id** (test_prescribed vs the BNR34 id, both named); (ii) first listed reason **hash_layout**, naming 2 and 1; (iii) first listed reason **package_hash** (the test package gained `crank.speed_source`; expected, C2.20), naming both hashes. **Reported, not gated:** the full list of reasons (for (i) validation expects package_id, hash_layout, package major if the versions differ, and package_hash; for (ii) hash_layout and package_hash). (iv) hash_layout 1 for the test package and 2 for BNR34 | [IND] (C2.20, C2.21) |
| f | (C2.15 §7; **R8v M-2**, **R9v L-1…L-3**) In the I1b build with VSS_TEST_COMPONENTS=ON, rerun every I1a scenario of VR1a-2 on FX-PRESCRIBED (layout 1, C2.20) from its scenario file (validation/runs/ENG-001-I1a-2/scenarios/). **Precondition (L-3):** the kinematic and event parameters the test package reads (cylinders, stroke, rod_length, firing_order, firing_tdc_offsets, cam_ratio, intake_open, intake_cam_duration, intake_valve_lift, exhaust_open, exhaust_cam_duration, exhaust_valve_lift, spark_advance_idle) have the same values in the current data/ file as in the VR1a-2 file (sha256 1701f76e…, commit b11dcc8); otherwise f is **INCONCLUSIVE**, with the differing ids listed. | **Gated, bitwise identical to VR1a-2 (validation/runs/ENG-001-I1a-2/out/):** every per-tick H(k) line, the trace (tick, θ rev and frac, ω, pedal fields), the event log line by line, and, for **both** recordings (out/V03d and out/V07_headless; L-2), these header fields: format, the **major** of format_version (a loosening from gating the full format_version, disclosed in §7; R10v nit), package_id, initial_state_id, initial_state_hash, dt, seed, hash_layout (= 1), n_sub, n_sub_source (set by the scenario), test_switches, start_tick. **Reported, not gated:** core_build_id, core_version, the minor of format_version, package_version, package_hash (the I1a test package gains the `crank.speed_source` capability in I1b, so it changes), lambda_max. **V-07 replay variants (L-2):** the headless, frame-rate (30/60/144, uncapped), jitter and rate-0.1 replays of V-07 are redone from the **new** I1b recording of IN-TAP-HOLD and compared with that recording's headless run as in VR1a-2; old VR1a-2 recording files are not replayed (V-12 e (iii)). Replaying an old VR1a-2 recording file in the I1b build may be refused for a package-hash mismatch; that is expected and is not a FAIL. Any gated difference is a FAIL, even if every other I1a check still passes. | [IND] (C2.15 §7) |

### ENG-001-V-13 | Dyno mode entry (C2.18, C2.20; R9v M-B)

- **Status:** NOT RUN (I1b). **Mode:** headless. **Initial state:** FX-IDLE with `in.accelerator_analog = 0.3` from tick 1 (so ω > 0 and the dyno is applied). **Precondition (R10v nit):** FX-IDLE (`idle_warm`) holds dyno mode `none` and T_load = 0 at load; validation checks both on the first trace row, otherwise the case is INCONCLUSIVE. **Signals:** `dyno.T_load` and ω per tick (hook 10, end-of-tick values), H per tick. Every mode change is stamped for its tick k_e; "no setpoint" means no `in.dyno_setpoint` command.
- **Tick convention (R10v M-1):** a command scheduled at time t is stamped for tick N(t) = round(t/dt) (the CLI's `N_of_t`). The dyno is zero-order hold: T_load(k), the value applied over tick k and logged at its end, is computed from the state at the **start** of tick k, i.e. ω(k − 1), the end-of-tick value of tick k − 1 (as in V-09 C4).
- **Tick values (R10v nit):** a, c, d: k_e = N(1.0 s) = 1,000. b: k₁ = N(3.0 s) = 3,000 and k_e = k₁ + 1 = N(3.001 s). d: the setpoint at k_e + 50 = N(1.05 s), k₂ = k_e + 500 = N(1.5 s), re-entry at k₂ + 1. e: k₃ = N(2.0 s) in run D; the repeat in run E at N(1.1 s). The stamped ticks are taken from the scenario file and the run.json command record, and reported.
- Constants: K_p = 21.6 N·m/(rad/s); T_ref,default = 392 N·m at ω_ref = 2π·4,400/60 = 460.7669 rad/s, so k_fan(392) = 1.846390e-3 N·m·s²; ramp 0.2 s (engineering rev 7 §4.5).

| Sub | Schedule | Expected | Label |
|---|---|---|---|
| a | **Setpoint before mode.** Run A: at k_e stamp `in.dyno_setpoint` = 100, then `in.dyno_mode` = constant_torque. Run B: at k_e `in.dyno_mode` = constant_torque only. Run C (positive control): at k_e mode, then setpoint 100. | A and B: H identical at every tick, T_load == 0 on every tick (the setpoint was overwritten by the entry reset). C: H differs from B from tick k_e + 1 on, and T_load > 0 from k_e + 1. | [IND] (C2.18) |
| b | **constant_speed entry, I := 0.** From 0.5 s hold constant_speed at 1,500 rpm (mode then setpoint) for 2 s, so I builds a holding torque; at k₁ switch to `none`; at k_e = k₁ + 1 enter constant_speed with no setpoint. | T_load(k_e) == 0 exactly (ω_set = ω at entry, so e = 0, and I = 0; a kept I would give the earlier holding torque). T_load(k_e + 1) = clamp(K_p·(ω(k_e) − ω(k_e − 1)), 0, 600) within 1e-9 N·m. \|RPM − RPM(k_e − 1)\| ≤ 20 rpm over [k_e + N(1 s), k_e + N(3 s)]. | [IND] (engineering rev 6 §4.5) / [INT] 20 rpm |
| c | **fan default.** At k_e enter `fan` with no setpoint, hold 1 s. | On every tick k from k_e: **T_load(k)·ω_ref²/ω(k − 1)² = 392 N·m** within 1e-9 relative (stored k_fan = k_fan(392)). ω_ref = 2π·4,400/60 and the ratio are computed by validation in binary64 (R11v nit). The divisor is the previous tick's end-of-tick ω, because the dyno is ZOH (**R10v M-1**; draft 2.8 divided by ω(k)², which a correct implementation fails). | [IND] (C2.18) |
| d | **constant_torque entry 0 and ramp restart.** Enter constant_torque at k_e with no setpoint; at k_e + N(0.05 s) send setpoint 40; at k₂ = k_e + N(0.5 s) switch to `none`; at k₂ + 1 re-enter constant_torque and send setpoint 40 in the same tick, after the mode. | T_load == 0 on [k_e, k_e + N(0.05 s)) (entry default 0). After the setpoint, T_load(k) = 40·r(k) with the reference convention **r(k) = min(1, (k − k_e + 1)·dt/0.2 s)** (the entry tick counts as the first tick of ramp progress), within one tick of ramp progress plus a round-off margin: **\|T_load(k) − 40·r(k)\| ≤ 40·dt/0.2 + 1e-9 N·m** (**R10v L-1**: without the margin, an implementation that counts from k − k_e sits exactly on the tolerance and passes or fails on round-off). It does **not** restart at the setpoint (C2.18). After re-entry (k_e′ = k₂ + 1, same convention), T_load(k₂ + 1) ≤ 40·dt/0.2 + 1e-9 N·m and T_load reaches 40 within 1e-9 by k₂ + 1 + N(0.2 s). Reported: which convention the trace follows (k − k_e + 1 or k − k_e). | [IND] (C2.18) / [INT] one tick + 1e-9 N·m |
| e | **Same-mode command is a no-op (C2.20).** Run D: constant_speed at 1,500 rpm as in b, then at k₃ = 2.0 s stamp `in.dyno_mode` = constant_speed again; run E: constant_torque ramp as in d, with `in.dyno_mode` = constant_torque again at mid-ramp. Each against the same run without the repeat command. | H identical at every tick to the run without the repeat (no setpoint reset, no I reset, no ramp restart). | [IND] (C2.20) |

### ENG-001-V-14 | I1b core rules (C2.15 §7, C2.17, C2.20; R9v L-5)

- **Status:** NOT RUN (I1b). **Mode:** headless, test build where a test package is needed.

| Sub | Check | Expected | Label |
|---|---|---|---|
| a | **Speed source (ADR-001 rev 6 §2).** Load each of the three negative packages: no component whose type declares `crank.speed_source`; two such components; a `capabilities` list that disagrees with the component types. Each after a valid package is loaded. | Each refused, with a message naming the cause (zero, two with both component ids, or the disagreeing capability). The previous package stays loaded with the same id and package hash. | [IND] (ADR §2) |
| b | **ω clamp (ADR-001 rev 6 §5.1, engineering rev 6 §4.1).** FX-IDLE; at 0.5 s ignition off and dyno constant_torque (mode, then setpoint 100 N·m); run 5 s. Twice: default n_sub and `--n-sub 1`. | ω ≥ 0 on every tick; θ (rev, frac) non-decreasing on every tick; once ω = 0 it stays exactly 0 while net torque ≤ 0 (ignition off, load applied only while ω > 0). | [IND] |
| c | **λ_max and n_sub via describe (hook 14).** `vss_cli --describe` on the test package and on BNR34. | Test package: λ_max = 5 s⁻¹ (1/τ), n_sub 8. BNR34: \|λ_max − 7,325.4\| ≤ 1 s⁻¹ (engineering rev 7 §5.1: 7,257.9 + 67.4), n_sub = max(8, ⌈λ_max·dt⌉) = 8. **Why 1 s⁻¹ (R10v nit):** the spec states that its 7,325 and the implementation's 7,325.4 differ only by the rounding of the 9.892 Ψ slope. That slope is quoted to 4 significant figures, ±0.0005, which moves the first term by at most 7,257.9 × 0.0005/9.892 ≈ 0.37 s⁻¹. 1 s⁻¹ covers that with margin, and it is far from the n_sub boundary (λ_max·dt = 8 at 8,000 s⁻¹), so it cannot hide a wrong n_sub. | [IND] (ADR §5.1) |
| d | **sim.fault writer (C2.17).** Load a negative package with a component that declares `sim.fault` as an output. | Refused, naming sim.fault and core.sched as its writer; previous package kept. | [IND] (C2.17) |
| e | **Pause (C2.17).** Set rate 0.25, pause, run 100 synthetic frames (hook 9), resume. | While paused: `sim.paused` true, `sim.rate` = 0.25, no tick runs. After resume: `sim.paused` false, rate 0.25, ticks resume. | [IND] (C2.17) |
| f | **describe() JSON (C2.17).** `vss_cli --describe` on both packages. | Parses as JSON and holds: package (id, version, hash), components, signals, n_sub, n_sub_source, λ_max, hash_layout (1 test, 2 BNR34; C2.20), test switches. | [IND] (ADR §2) |
| g | **Snapshot set (C2.17).** Rerun the implementation's ctest that compares the snapshot signal set with the writer table; independently, compare the keys of one BNR34 snapshot with the ADR-001 rev 6 §4 signal table. | ctest passes; the snapshot keys equal the table's signals, TimeControl's four included. | [IND] (C2.17) |
| h | **A_min load-time check (engineering rev 7 §4.4, ADR-001 rev 7 §3; R10v rev-7 item).** Validation-made copies of the BNR34 package and its parameter file, in the run folder, each changing only `idle_bypass_area_min`: (i) A_min = A0 (1.87e-5 m²); (ii) A_min = 2.0e-5 m² (> A0); (iii) A_min = 0; (iv) the parameter removed; (v) positive control, the unchanged copy; (vi) **idle_bypass_area_max = A0** (1.87e-5 m²) with A_min unchanged (**R11v LOW-1**). Each loaded with `vss_cli --describe`. | (i), (ii), (iii), (vi) refused (exit 2) with a message naming the offending parameter (as its parameter id, e.g. `idle_bypass_area_min`, or as A_min/A0/A_max; R11v nit) and the rule **0 < A_min < A0 < A_idle,max** (contract **C2.23**; (iii) was report-only in draft 2.9); (iv) refused, naming the missing parameter; (v) loads, with the same package hash as the original BNR34 package if the hash does not cover the folder path (reported either way). | [IND] (engineering rev 7 §4.4, C2.23) |
| i | **Engine-side components need ice.mean_value (C2.22, R11 L-4).** Load the negative test package `core/tests/packages/dyno_without_mv` (prescribed test package plus dyno.absorber@1) in the test build with `vss_cli --describe`. | Refused (exit 2), with a message naming the dyno (or ecu/dyno) component and the missing ice.mean_value. | [IND] (C2.22) |

### ENG-001-V-15 | Overrun plenum margin and the rev-7 idle PI (I1b finding F-1; engineering rev 7 §4.2, §4.4, §7 D7)

- **Status:** NOT RUN (I1b). **Mode:** headless; e needs the test build (hook 14). **Package:** BNR34. **Initial state:** FX-IDLE (`idle_warm`), except g (`engine_off`). dt 1 ms, default n_sub. Signals per tick from trace.csv (`p_m_Pa`, `rpm`, `A_idle_m2`, `I_idle_m2`, `engine_on`, `dyno_mode`, `ignition`, `p` = applied accelerator α, `idle_active`); the fault from run.json and the exit code (7 = halted by a fault).
- **Pre-registration:** sub-cases a–e and the margin were written before E7 and before any I1b run; f–h were written after R3f, still before any I1b run. Both are in validation/ENG-001_cases_F1.md (sha256 93e1724f…, committed in 0.1.4), which keeps the derivation and the evidence of validation's own model. Sub-case i is new in draft 2.9. This section is the gating text from draft 2.9 on.
- **Margin p_gate = p_floor + ½·(p_ss,min − p_floor) = 2.2 kPa**, with p_floor = `plenum_pressure_floor` (1,000 Pa) and p_ss,min = 3.4 kPa, the spec's lowest intended steady overrun pressure (§4.2: throttle closed, base bypass, 8,000 rpm; validation reproduces 3.44 kPa from the data). It is unchanged by rev 7.
- **D7 bound 5 kPa:** the spec's own tolerance (§7 D7). Per R3f-L2 it is a calculator regression bound, not a physical limit. It is gated as the spec states it.

| Sub | Schedule (t in s; `in.dyno_mode` always stamped before `in.dyno_setpoint`, C2.18) | Expected | Label |
|---|---|---|---|
| a | **F-1 sequence.** 0.5: dyno constant_speed, setpoint 3,000 rpm; 0.5–2.5: `in.accelerator_analog` = 0.6, then 0; 3.0: dyno none; 4.0: ignition off; 10 s. | No fault (exit 0, no fault in run.json). p_m ≥ p_gate on every tick. Reported: min p_m and its tick, min rpm. | [IND] (spec §4.2 floor) / [INT] p_gate |
| a2 | **Ignition-off sweep.** As a, with ignition off at t_off = 3.00 + 0.05·j, j = 0…40: 41 runs. | Every run: no fault, p_m ≥ p_gate on every tick. Reported: the minimum over all runs and its t_off. | [IND] / [INT] |
| b | **D1 overrun.** α = 1 over [0.5, 0.6), then 0; 10 s. | No fault; p_m ≥ p_gate on every tick. Reported: min p_m, min rpm. | [INT] |
| c | **D2 overrun.** α = 0.3 over [0.5, 2.5), then 0; 10 s. | As b. | [INT] |
| d | **D3 overrun.** α = 1 over [0.5, 4.0) (limiter active), then 0; 10 s. | As b. | [INT] |
| e | a–d repeated with `--n-sub 1` (test build, hook 14). | As a–d. | [INT] |
| f | **D7 as specified.** f: the a schedule run for **12 s**; f2: the same without ignition off; f3–f5: spec D1 (α 1 over [0.5, 0.6)), D2 (α 0.3 over [0.5, 2.5)), D3 (α 1 over [0.5, 3.5)), 12 s each. | No fault. **p_m ≥ 5 kPa** on every tick. **A_idle ≥ A_min = 1.0e-5 m²** on every tick (exact). f: rpm reaches 0 and never goes negative. f2–f5: the last 1 s lies within 950 ± 50 rpm (shape). Reported against the calculator: min p_m (f 9.46, f3 10.75, f4 5.64, f5 5.67 kPa) and the lowest rpm while running (f2 898, f3 889, f4 901, f5 901). | [IND] (spec §7 D7) |
| g | **Hand-back (rev 7 §4.4).** `engine_off`; ignition start for 1.5 s, then run; 21.5 s in total. | On the first tick whose start-of-tick N is ≥ 300 rpm: end-of-tick I_idle == 0 exactly and A_idle == A_idle,max (1.2e-4 m²). On every earlier tick, I_idle == 0. The whole-run peak stays below N_target + 500 = 1,450 rpm. At the end: 950 ± 1 rpm. Reported: the hand-back tick (calculator 31), the peak and its tick (calculator 1,402.2 rpm; vss-build 1,402.30 at tick 306) and the final p_m (calculator 26.129 kPa). | [IND] (spec §4.4) |
| h | **Ranges in every run** of a–g. | A_min ≤ A_idle ≤ A_idle,max on every tick, and A_min − A0 ≤ I_idle ≤ A_idle,max − A0 (the rev-7 integrator range). | [IND] (spec §4.4, ADR-001 rev 7 §4) |
| i | **Idle-PI rule per tick (rev 7 §4.4; R10v rev-7 item),** on the runs f2, f3 and g. Validation recomputes every tick k from the trace. **Input rows (R11v LOW-2):** α (column `p`), `ignition`, `engine_on` and `dyno_mode` come from **row k** (the values applied over tick k); N (`rpm`) and I(k − 1) (`I_idle_m2`) come from **row k − 1**, the start-of-tick state (for the first tick, k = 0, from the initial state's snapshot; validation starts the check at k = 1 and reports tick 0 separately). e = 950 − N [rpm], u = A0 + K_p·e + I(k − 1), with K_p = 2.0e-7 m²/rpm, K_i = 4.0e-7 m²/(rpm·s), A0 = 1.87e-5, A_min = 1.0e-5 and A_idle,max = 1.2e-4 m² read from data/. The tick is classed by the §4.4 rules: **stall** (N < 300 rpm with ignition start or run), **active** (engine_on, α < 0.02, dyno none, 300 ≤ N < 1,450), or **inactive** (otherwise). | **Stall:** I(k) == 0 and A_idle == A0. **Active, hold** ((u ≥ A_idle,max and e > 0) or (u ≤ A_min and e < 0)): I(k) == I(k − 1) exactly. **Active, integrate:** I(k) = clamp(I(k − 1) + K_i·e·dt, A_min − A0, A_idle,max − A0) within 1e-15 m². **Active, either:** A_idle = clamp(A0 + K_p·e + I(k), A_min, A_idle,max) within 1e-15 m². **Inactive:** I(k) == I(k − 1) and A_idle = clamp(A0 + I(k), A_min, A_idle,max) within 1e-15 m². Ticks with N within 1e-6 rpm of a class boundary, or with \|u − A_min\| or \|u − A_idle,max\| ≤ 1e-15 m², are excluded and counted. Reported: the ticks per class, that both hold kinds occur (the high hold in g, the low hold in f3), and the agreement of the "active" class with the trace's `idle_active` column (informative). If every active tick fails, but the checks pass with N taken as the end-of-tick rpm of tick k, the result is INCONCLUSIVE (sampling point) and goes to the lead, not FAIL. | [IND] (spec §4.4) / [INT] 1e-15 m² (about 5.35e-11 of A0, far above binary64 round-off at this scale) |

- **Why a2:** in validation's model of spec rev 6, the floor is reached only when ignition goes off within about 0.1–0.15 s after the overrun enters the idle band. A single t_off could miss that window once the timing changes.
- **FAIL owner:** vehicle_engineer if the spec's equations reach the floor or the D7 bound (the calculator claims they do not); implementation_engineer if the core departs from the spec (§0 default owners).

## 4. M1 cases deferred beyond ENG-001 (recorded, not specified)

- Valve-to-piston clearance through 720° for all six cylinders: BLOCKED until geometry and valve events are sourced.
- Both turbo paths and the intercooler present, flowing in the modelled direction.
- Loaded throttle step versus neutral rev, with a selectable dyno load.

## 5. Traceability

| Requirement | Cases | Increment (see §3a) |
|---|---|---|
| ENGINE_CASES ENG-001 item 1 | V-01, V-02, V-03 | I1a (pedal), I1b, I2 |
| ENGINE_CASES ENG-001 item 2 | V-04, V-05 | I1a, I1b, I2 |
| ENGINE_CASES ENG-001 item 3 | V-07 | I1a, I1b, I2 |
| ENGINE_CASES ENG-001 item 4 | V-06 | I2 |
| M1: neutral tap, speed 0 | V-01 a, V-02, V-03, V-05 | I1b |
| M1: 720° / 360° / phase | V-05 | I1a, I1b |
| Fixed step, slow motion, replay | V-07, V-08 | I1a, I1b, I2 |
| ENGINE_CASES M1: dt vs dt/2 | V-09 | I1b |
| ENGINE_CASES M1: rated points | V-10 [CAL] | I1b |
| Accuracy standard: labelling | V-10, V-11 | I1b, I2 |
| C2.20 §3.1 stopped crank, §3.3 hash layout, §5 test component | V-05 j, V-12 | I1a (V-05 j, V-12 a–d), I1b (V-12 e, f; R10v nit) |
| C2.11 release-tick scope; C2.12 simultaneous events; C2.13 adapter rules | V-03 h4; V-05 f; V-03 g, i1–i6 | I1a (h4, f), I1b (h4 dyno), I2 (g, i) |
| R6v L-6 core release ordering (key_w false before release_all; focus_lost then key_w false) | V-03 h5, h6 | I1a (PASS, ADDENDUM.md) |
| C2.18 dyno setpoint on mode entry (observed: V-13 a–d); fan setpoint T_ref; C2.20 same-mode no-op | V-13 a–e; also V-03 h4 (I1b part), V-09 A (FX-SMOOTH), V-09 C | I1b |
| Engineering rev 6 §4.5 dyno PI (I kept on setpoint change), lead C4 ruling | V-09 C, C4 | I1b |
| C2.14–C2.16 adapter rules (echo key-downs, ε and dead zone, hook 15, no analog 0 after disconnect) | V-03 g, i1–i6 | I2 |
| C2.15 §7 I1b scope (fault guard with hook 16; speed-source refusals; ω clamp; λ_max from the package; layout-1 reproduction) | V-05 k, V-14 a–c, V-12 f | I1b |
| C2.17 (sim.fault writer, pause rate, describe JSON, snapshot set) | V-14 d–g | I1b |
| C2.20 hash layout per package, header check order; C2.21 every failed check listed in order | V-12 e, V-14 f | I1b |
| Engineering rev 7 (F-1): A_min load-time check; A_idle ≥ A_min; idle-PI clamping anti-windup; hand-back I_idle = 0; D7 and overrun plenum margin | V-14 h; V-15 a–i | I1b |
| C2.22 engine-side components need ice.mean_value; advance returns "faulted"; C2.23 strict A_min rule | V-14 i; V-05 k; V-14 h | I1b |
| C2.22 overspeed checked per RK4 stage (ADR-001 §5.1 fault guard) | V-05 k path 2, V-09 C (natural runs); implementation ctests of freeze 4 (core/tests/test_bnr34.cpp, test_mv_model.cpp; reported, not a validation gate) | I1b |

## 6. Open questions

**Resolved (dated, 2026-12-29):**

1. Test hooks: mapped in §1 (C2.20 §1, §3).
2. Determinism scope: same build, same machine and same package hash must be bitwise identical; cross-machine results are informational (lead reply to draft 1; text added by validation_engineer, see §7 m8).
3. UI cases wait for I2 and the user's approval of the reworked UI (C2.20 §5).
4. Stack: C++ core plus Godot 4.8 GDExtension (user approved; added by validation_engineer, §7 m8).
5. Analog tap shorter than one tick: analog peak hold (C2.1 §3.2).
6. θ* invariant: tick minimality is gating (C2.1 §3.1).
7. C2.1 text saved: confirmed in the file (lines 55 and 64 of C2.1).
8. Idle target and limiter: tests use the values declared in data/ (C2.20 Q3).
9. Re-arm value applied; `p` = applied analog with no key input; last value (not peak) after a re-arm in a release tick (C2.20 §3.2).

**Open:**

1. **Loaded state with I_idle out of range** (R3f-L1; lead ruling: refused at load, naming the range; queued for E8, not in I1b freeze 2). A V-14 sub-case is added when E8 lands; until then nothing is gated.
2. **Hook 15** (C2.14 (e)). Owner: implementation_engineer (I2). Until it exists, V-03 g and i1–i6 are BLOCKED.

**Resolved in draft 2.9:** negative test packages for V-14 a and d exist in I1b freeze 2 (core/tests/packages: no_speed_source, two_speed_sources, declared_mismatch, fault_writer); replay refusal with several failures (C2.21, V-12 e).

**Resolved in draft 2.8:** hook 16 exists (vss-build `inject_fault_tick`); the fault record is in the replay body only (ADR-001 rev 6 §5.1, closing draft 2.7 open question 2); hash layout per package and header check order (C2.20; V-12 e); same-mode dyno command (C2.20; V-13 e).

**Resolved in draft 2.7:** I1b gate (R3d passed A5 and E5); adapter ε 0.001 and dead zone 0.02 declared (D4b, R4c), so V-03 i3 needs only hook 15 (R8v L-1); V-12 f gate scope (R8v M-2).

**Resolved in draft 2.6:** hook-status questions (C2.14: V-04 a by snapshot hash, V-08 b2 in I2, adapter cases via hook 15); the V-09 C hold rule (R6v L-9); the C4 tick convention (R6v L-2) and gating scope (lead ruling); faulted bookkeeping (V-05 k, ADR-001 rev 6 §5.4).

**Resolved in draft 2.5:** dyno PI anti-windup (engineering rev 3 §4.5, R3b PASS; V-09 C rewritten); ω clamp per substep (ADR-001 rev 3 §5.1, engineering rev 3 §4.1, R3b A-b and E-d closed); setpoint change keeps I (R3b E-low-1 ruling, V-09 C4); simultaneous events (C2.12, V-05 f); adapter focus-loss key release and analog rest (C2.13, V-03 g, i1–i5).

**Resolved in draft 2.4:** hook 14 `--n-sub` and `--describe` (C2.7); hook 3 bookkeeping returns (C2.8); device_disconnected and focus_lost imply release_all (C2.8).

**Resolved in draft 2.3:**
- Non-smooth point list: engineering rev 2 §5.3, used by V-09 A.
- `T_start`: ADR rev 2 (R1b m2).
- Step bookkeeping on refusal and "not reached": C2.5 and C2.8 §3.1.
- Hook 12 flags: C2.8.

## 7. Change log

| Date | Rev | Item | Change | Reason | Threshold effect |
|---|---|---|---|---|---|
| 2026-12-29 | d1 | — | First draft | ENG-001-V | Pre-registered |
| 2026-12-29 | d1 (amended) | §6 Q3, Q5 (**R1b m8**) | Added the lead's determinism answer and the stack note to §6 after the lead's reply. The lead did not edit validation/. This text was written by validation_engineer. | Record the decisions | None |
| 2026-12-29 | d2 | Header | Rebound to contract C2. Disclosed that draft 2 was written after reading the spec and ADR as reviewer. Named the reviewer as vss-design. | C2 §4; honesty | None |
| 2026-12-29 | d2 | §1 | Mapped the hooks to C2. Added the synthetic clock, per-tick torque terms and the hash-coverage hook. | C2 §3, §5 | None |
| 2026-12-29 | d2 | §2 FX-IDLE (**own e**) | FX-IDLE is the stored `idle_warm` snapshot, with an ignition sequence and a steady criterion | C2 Q1 | New [INT] steady criterion (5 rpm, 0.1 kPa), set before any run |
| 2026-12-29 | d2 | §2 IN-TAP-HOLD | Channel set to `in.accelerator_analog` | C2 §3.2 | None |
| 2026-12-29 | d2 | V-01 b, d | Now exact `p == 1.0` / `0.3` on the analog channel | Analog has no ramp | Tightened |
| 2026-12-29 | d2 | V-01 e (**own c**) | Only ticks whose net torque has the same sign at both ends are evaluated; the others are excluded and counted | RK4 can violate a start-of-tick rule | Same 0.5 N·m dead band |
| 2026-12-29 | d2 | V-02 (**R1b M3; own b**) | Rewritten for `in.key_w`, edge latch and ramp; analog sub-case added | C2 §3.2 | Ramp closed forms replace the 2-tick rule |
| 2026-12-29 | d2 | V-03 (**R1b M3**) | Rewritten for `release_all`, latch and re-arm | C2 §3.2 | Exact headless latency |
| 2026-12-29 | d2 | V-04 (**R1b M4**) | Checked against the C2 §1 hash, with positive and coverage controls | C2 §1 | Exact |
| 2026-12-29 | d2 | V-05 (**R1b M1; own a, d**) | Measured on θ* and kin(θ*); tick minimality; 10° sub-case; half-open window | C2 §3.1 | Kinematic tolerances tightened from 1e-6 to 1e-9 |
| 2026-12-29 | d2 | V-06, V-07 | Analog pedal value; hash every tick; package hash in the header | C2 | None |
| 2026-12-29 | d2 | V-08 (**own f**) | Synthetic clock; scene-node transforms instead of pixels | C2 §5 | 0.5 mm replaced by 1e-5 m [INT] |
| 2026-12-29 | d2 | V-09 (**R1b M2**) | Split into A, B and C | ZOH controllers lower the order | Order gate on A only |
| 2026-12-29 | d2 | V-09 θc (**R1b m6**) | "≤ 1° at 10 s" replaced by "≤ 0.2 % of crank travel" | Consistency with the 0.5 % RPM gate (about 450 times tighter otherwise) | Loosened **before any result exists** |
| 2026-12-29 | d2 | V-10 (**own g**) | ±1 % kept; calibration loop | Pre-registered | None |
| 2026-12-29 | d2 | V-11 | "summary only" qualifier; signal-correct label | C2 Q8; R1 M7 | None |
| 2026-12-29 | d2.1 | Header | Bound to C2.1; R1b recorded | — | None |
| 2026-12-29 | d2.1 | V-01 a, a2, e (**R1b m1, m2**) | By-construction note; starter-off check; justification for the sign rule | Honesty; definition | New exact check a2 |
| 2026-12-29 | d2.1 | V-02 c | Unblocked by analog peak hold | C2.1 §3.2 | New exact expectations |
| 2026-12-29 | d2.1 | V-05 b, c, f (**R1b n1, n2, m3, m4**) | Wording; tautological-guard note; minimality gating; ties; closed form | — | None |
| 2026-12-29 | d2.1 | V-09 (**R1b m5**) | Crossing time × ω instead of crossing angle | Angle is fixed by geometry | Same 0.1° value |
| 2026-12-29 | d2.2 | Header, reviewer | Bound to C2.4. The reviewer is the fresh in-session reviewer. Status per increment. | C2.4 §4, §5 | None |
| 2026-12-29 | d2.2 | §0 | `N_idle`, `N_lim` read from data/; `ε_x` round-off floor; INCONCLUSIVE state; note on what [IND] means when it cites the contract (**R2v L10**; was L11, corrected in d2.4) | C2.4 Q3; R2v M-2, L10 | None |
| 2026-12-29 | d2.2 | §1 | Step status values; `hash_layout`; hook 12 (controller and limiter switches); torque terms published at tick end | C2.4 §3.1, §3.3 | None |
| 2026-12-29 | d2.2 | §2 | New fixtures FX-PRESCRIBED and FX-PRESCRIBED-STOPPED | **R2 N2, N1**; C2.4 §5 law | None |
| 2026-12-29 | d2.2 | §3a | New I1a applicability matrix | **R2 N2** | None |
| 2026-12-29 | d2.2 | Every case | Per-case status field (**R2v L11**; ID added in d2.4) | Traceability | None |
| 2026-12-29 | d2.2 | V-01 e (**R2v L1**) | Sample definition (end-of-tick torques); exclusion cap of 10 %, otherwise INCONCLUSIVE | Make the rule decidable | New [INT] cap, set before any run |
| 2026-12-29 | d2.2 | V-01 f, g | 900 and 8,000 replaced by the declared N_idle and N_lim | C2.4 Q3 (E2 proposes 950 rpm) | The form is unchanged (±50 rpm, 0.8·N_idle, 1.01·N_lim) |
| 2026-12-29 | d2.2 | V-02 a, b (**R2v L5**; the d2.3 change to L6 was wrong, reverted in d2.4) | Exact closed forms for ramp up and down | The previous "at most ceil(…)" bound was loose | Tightened to exact ± 1e-12 |
| 2026-12-29 | d2.2 | V-02 c (**R2v L8**; was L9, corrected in d2.4) | Basis cited: C2.4 §3.2 analog peak hold | — | None |
| 2026-12-29 | d2.2 | V-02 e, V-03 e2 (**R2v L6**; the d2.3 change to L7 was wrong, reverted in d2.4) | Auto-repeat injection defined and tested | Untested rule | New exact checks |
| 2026-12-29 | d2.2 | V-03 b2 (**R2v M-3**) | Latch exercised: resubmission with no dip gives p = 0; 0.04 re-arms and is applied | b did not exercise the latch | New exact check |
| 2026-12-29 | d2.2 | V-03 f (**R2v L7**; was L7, L8, then L8 in d2.3; corrected in d2.4) | 0.04 is applied during [2.5, 2.6) s | C2.3/C2.4 §3.2 re-arm rule | Expectation corrected before any run |
| 2026-12-29 | d2.2 | V-03 h | New: release_all within a tick, with discard, re-arm and last-value rules | C2.3 C-1, C2.4 clarification | New exact check |
| 2026-12-29 | d2.2 | V-04 c (**R2v L2**) | The zero-tick edge is made reachable: repeat 1° steps until θc > θ*; Δ = (θc − θ*)/2; INCONCLUSIVE otherwise | Δ < 0 was possible right after a pause | None |
| 2026-12-29 | d2.2 | V-04 d(ii) | Coverage per `hash_layout` | C2.4 §3.3 | None |
| 2026-12-29 | d2.2 | V-05 start (**R2v L3**) | Exact start placement through a single Δ₀ step, ≤ 1e-9° | Start was "first tick at or after" | None |
| 2026-12-29 | d2.2 | V-05 c (**R2v L4**; was L5, corrected in d2.4) | Minimality checked after every step call | Was end-only | Same rule, more samples |
| 2026-12-29 | d2.2 | V-05 f (**R2v L3**; was L4, corrected in d2.4) | Stale 353° examples replaced: IVO = EVC at 357°; spark at 700° (20° BTDC). Event angles are taken from data/ at the package hash, never from this text. | E2 data | None |
| 2026-12-29 | d2.2 | V-05 j1–j3 | New stopped-crank and "not reached" sub-cases | **R2 N1**; C2.4 §3.1 | New exact checks |
| 2026-12-29 | d2.2 | V-07 d | `hash_layout` in the header; refusal on a mismatch | C2.4 §3.3 | None |
| 2026-12-29 | d2.2 | V-09 floor (**R2v M-2**) | Round-off floor; α_A = 0 dropped; INCONCLUSIVE is not PASS; the η_i 30 kPa knot is named | Strict `e₁ > e₂` fails at round-off; α = 0 is a steady state | Monotonic rule exempt below 10·ε_x only |
| 2026-12-29 | d2.2 | V-09 C (**R2v M-1**) | constant_speed dyno at 4,400, 6,800 and N_lim rpm (limiter off at N_lim), with run-up arithmetic | The 300 N·m constant_torque setup stalls at idle | New [INT] reach rule (≤ 20 rpm by 3 s) |
| 2026-12-29 | d2.2 | V-12 | New I1a test component and scaffolding checks | C2.4 §3.3, §5 | New checks; ω tolerance 1e-6 relative [INT] |
| 2026-12-29 | d2.2 | §6 (**R2v L9**; was L10, corrected in d2.4) | Tidied: resolved items dated, open items renumbered | — | None |
| 2026-12-29 | d2.2 (recorded in d2.3; **corrected in d2.4, R4v N-9**) | §2 FX-IDLE | Only the "(I1b)" tag was added in d2.2. The `idle_warm` binding, generation procedure and steady criterion date from d2 (row above, "§2 FX-IDLE (own e)"); the d2.3 row wrongly logged them as d2.2. | Record accuracy | None |
| 2026-12-29 | d2.2 (recorded in d2.3, **R3v N-9**) | V-09 A α_A | Candidate set {0.02, 0.01, 0.005}, with the three smoothness conditions | R2v M-2. It was only implied by the floor row. | Superseded in d2.3 |
| 2026-12-29 | d2.3 | Header, §0–§6 | Rebound to C2.6. Every C2.4 citation now cites C2.6, but the change-log rows keep the contract they were written against. | **R3v N-8**; C2.6 | None |
| 2026-12-29 | d2.3 | V-12 a (**R3v N-1**) | Reference written out. ω_ref,max = 694.25 rad/s. ω and θ are checked **every tick**: \|Δω\| ≤ 6.94e-3 rad/s (1e-5·ω_ref,max) and \|Δθ\| ≤ 1.0e-3 rad. Margins computed by validation/calc/V-12a_margins.awk: RK2 passes at n_sub = 1 (×9.1 and ×6.6), RK4 passes, Euler fails even at n_sub = 15 (×4.4 and ×6.1 over). | The 1e-6 relative ω tolerance rejected RK2 (7.6e-4 rad/s); θ was checked only at the end; ω_ref was undefined | Changed before any run. The ω tolerance is set to 1e-5 of ω_ref,max (R3v's option); the θ tolerance is new. |
| 2026-12-29 | d2.3 | V-01 e (**R3v N-2**) | Dead-band ticks are not eligible and leave the denominator; the 10 % cap applies only to sign-change and clamp exclusions; at least 1,000 evaluated ticks | The d2.2 rule was INCONCLUSIVE by construction (about 35 % dead band) | Cap unchanged at 10 %; minimum of 1,000 [INT] is new |
| 2026-12-29 | d2.3 | V-09 A (**R3v N-3**) | Rebuilt on the engineer's §5.3 smooth box. New fixture FX-SMOOTH (3,000 rpm, α 0.05, constant_torque). α step to α_A ∈ {0.06, 0.055, 0.0525}. The box is checked every substep. Separate ladder: n_sub ∈ {1, 2, 4} at dt = 1 ms (hook 14), with a pre-registered 2 ms floor fallback and a check that \|λ\|·h ≤ 0.5. | The FX-IDLE start crosses the η_i 30 kPa knot, and the dt ladder falls below the round-off floor | Gate unchanged (q ≥ 0.8·p); ladder and fixture new |
| 2026-12-29 | d2.3 | V-09 C (**R3v N-5**) | 9,000 rpm guard; attribution rule (dyno PI windup is BLOCKED with owner vehicle_engineer; a scheme failure with the PI unsaturated is FAIL). `--no-limiter` named. | Dyno PI anti-windup is unspecified | None to the gates; the rule is decided before any run |
| 2026-12-29 | d2.3 | §3a (**R3v N-4**) | V-12 split: a–d in I1a only, e in I1b. The rerun rule names its exceptions. V-05 j1 is rerun in I1b on `engine_off`. New I1b row for V-05 j1b. | The matrix contradicted the rerun rule | None |
| 2026-12-29 | d2.3 | V-03 d, h1–h3 (**R3v N-6, N-7**) | d: device_disconnected and release_all stamped at k_r; device_disconnected alone changes nothing. h split into h1 (analog), h2 (key re-arm through a raw false→true edge) and h3 (auto-repeat across release_all is not an edge). | h could not see the key re-arm; C2.6 key-down edge and raw key state | New exact checks |
| 2026-12-29 | d2.3 | V-05 start, j1, j1b, j2, j3 (**R3v N-7**) | The start wording now uses separate fresh loads. j1: Δ and θ*_base also unchanged, then the first step after resume is accepted. New j1b (I1b): a refused step keeps a set Δ. j2: N(10 s) = round(10 s/dt) ticks, and θ*_base = θc, n = 0. | C2.6 §3.1 (C-3, C-4) | Exact checks extended |
| 2026-12-29 | d2.3 | §1 | Hook 12 renamed to the C2.6 flags with "held at fixture values". Hook 14 `--n-sub` requested. | C2.6; V-09 A ladder | None |
| 2026-12-29 | d2.3 | §6 | Resolved items moved. Open: hook 14, dyno PI anti-windup, ω clamp at each substep, I1b gate. | — | None |
| 2026-12-29 | d2.3 | §7 (**R3v N-9**) | R2v IDs corrected on three d2.2 rows: L5→L6, L6→L7, L7/L8→L8. Two missing d2.2 rows added. | Off-by-one mapping | None |
| 2026-12-29 | d2.2 (recorded in d2.4, **R3v N-9 (1)**) | V-09 A conditions | The draft-2.1 conditions "RPM within (600, 1500)" and "α < 0.7" were **removed** in d2.2 without a log entry. The three smoothness conditions replaced them. (α < 0.7 returned in d2.3 as part of the smooth box.) | Record the removal | Admission gate changed before any run |
| 2026-12-29 | by d2.2, exact draft not recorded (recorded in d2.4, **R3v N-9 (2)**) | V-09 B, C θc | "θc at 10 s" became "θc at end of run". The 0.2 % of crank travel value is unchanged. | Runs are not all 10 s long | Evaluation point changed, value unchanged |
| 2026-12-29 | d2.2 (recorded in d2.4, **R3v N-9 (3)**) | §0 [IND] | The [IND] definition was broadened to include the binding contract and the ADR as sources. The note (R2v L10) explains what such labels mean. | Labels citing C2.x | Labelling only |
| 2026-12-29 | d2.3 (recorded in d2.4, R4v nit) | Header status line (I1b) | The I1b status wording changed from "blocked on R1 H1" to "starts when the lead declares H1 closed". | R3 outcome | None |
| 2026-12-29 | d2.4 | §7 (**R4v N-9, L-9**) | The R2v ID mapping is restored to R4v's list: L1 V-01 e; L2 V-04 c; L3 V-05 start and 353°; L4 V-05 minimality; L5 V-02 a/b; L6 auto-repeat; L7 V-03 f; L8 V-02 c; L9 §6; L10 [IND] note; L11 per-case status. Nine rows corrected, including the d2.3 "corrections". The d2.3 FX-IDLE row is corrected: the binding is d2, and d2.2 only added "(I1b)". The four R3v N-9 items are logged above. The d2.3 statement to the lead that R3v listed no items was wrong. | R4v | None |
| 2026-12-29 | d2.4 | Header, §0–§6 | Rebound to C2.8. Citations in the body now cite C2.8. Change-log rows keep the contract they were written against. | **R4v L-8** | None |
| 2026-12-29 | d2.4 | §1 hook 3, V-05 j1, j1b, j2 (**R4v L-1**) | Bookkeeping (θ*_base, n, Δ) is read from the hook 3 returns (C2.8). j1 expects n = 1 and Δ = 10° at the final step. j1b expects Δ = 5° kept across resume and pause, with θ*_base = θc and n = 0 from the pause reset. | It was not observable | Exact checks made observable |
| 2026-12-29 | d2.4 | V-05 j1 I1b (**R4v M-A**) | `in.ignition = start` before advancing. advance(1) is repeated until ω > 0, at most N(1 s) ticks, otherwise INCONCLUSIVE. | engine_off has no torque source | None |
| 2026-12-29 | d2.4 | V-05 inputs (**R4v L-6**) | Wording covers a Δ₀ equal to the run's size: φ₀ = 0° with run A, where n continues to 2. | The d2.3 wording was false for that case | None (numerically identical) |
| 2026-12-29 | d2.4 | V-12 a (**R4v L-7, L-2**) | Second run at `--n-sub 1` added, and both runs must pass. The d2.3 change is labelled: the ω gate is a loosening of at least ×10 (from ≤ 6.94e-4 to 6.94e-3 rad/s); the θ gate is a tightening (from end-only ≈ 1.36e-3 rad to every-tick 1.0e-3 rad). | Margins hold only for 1 ≤ n_sub ≤ 15; honest labelling | Gate values unchanged from d2.3; a run added |
| 2026-12-29 | d2.4 | V-03 d, d2, d3 (**R4v L-5**) | d: device_disconnected alone implies release_all. d2: the event plus an adapter release_all in the same tick is bitwise identical to d. d3: focus_lost alone is identical to d. | C2.8 §3.2 | The d2.3 expectation "device_disconnected alone changes nothing" was reversed before any run |
| 2026-12-29 | d2.4 | V-09 A (**R4v L-4**) | FX-SMOOTH uses the `fan` load (restoring term) in place of constant_torque. The box is checked at every tick end of every ladder run with stated margins, plus a tick-change margin rule, because no substep hook exists. The 2 ms fallback replaces the 1 ms ladder for all four quantities. No in-box α_A or a margin breach is INCONCLUSIVE, not BLOCKED. | Substeps are not observable; constant_torque drifts; fallback scope | Box bounds tightened by the margins; [INT] |
| 2026-12-29 | d2.4 | V-09 C (**R4v L-3**) | Ordered attribution. NaN, Inf or plenum oscillation (defined) is FAIL at any time. The windup signature (T_load held at 0 N·m) is INCONCLUSIVE, not BLOCKED. Not settled without that signature is FAIL. Rules line made consistent. | Contradiction with the §0 BLOCKED definition; spec §4.5 has no integrator clamp | None to the gates |
| 2026-12-29 | d2.4 | §0 BLOCKED, V-09 status, §3a V-03, §6 | A completed run is never BLOCKED. V-09 status: waits for ADR A3. Matrix lists d2 and d3. Hook 14 and hook 3 resolved. | R4v L-3; C2.7, C2.8 | None |
| 2026-12-30 | d2.5 | Header, §0–§6 | Rebound to C2.13, ADR-001 rev 3, engineering rev 3. Body citations of C2.8 now cite C2.13; change-log rows keep their contract. Status line records the preliminary VR1a run. Written after VR1a; no I1a threshold changed. | **R5v N-4**; C2.13 | None |
| 2026-12-30 | d2.5 | V-03 d2, new d4 (**R5v N-3**) | d2 is labelled a scripted core-idempotence check (the adapter sends no release_all). d4: analog 0.9, device_disconnected, 0.03, 0.5 in one tick ⇒ p(k_r) = 0, p(k_r + 1) = 0.5. | C2.9, C2.10 | New exact sub-case (I1a) |
| 2026-12-30 | d2.5 | V-03 new h4 | Ignition (and in I1b dyno) commands before a release_all in the same tick still apply; pedal commands before it are discarded. | C2.11 release-tick scope | New exact sub-case |
| 2026-12-30 | d2.5 | V-03 g, new i1–i5 (**R5v N-3**; R4b D-e, D-f) | g: adapter sends focus_lost / device_disconnected exactly once and no release_all, then key-up / analog 0. i1–i5 (I2): key released while unfocused, key held through return, slow trigger release ends at exact 0, press+release inside one frame, de-duplicated events. | C2.10, C2.13 adapter rules | New I2 sub-cases; g expectation changed from "adapter emits release_all" (contradicted C2.9) |
| 2026-12-30 | d2.5 | V-04 c | States that no advance runs between the 1° steps and the half-step, because an advance while paused re-syncs θ* (C2.9). | C2.9 | None |
| 2026-12-30 | d2.5 | V-05 f | Simultaneous events (same nominal angle mod 720°) must carry bitwise-identical fractions and follow firing then kind order; no tolerance. VR1a's analysis used a 1e-12 tie tolerance that d2.4 did not define; the lead's C2.12 ruling replaces it with exact equality. | **C2.12** (VR1a V-05 f) | Made exact (tightened, and an undefined tolerance removed) |
| 2026-12-30 | d2.5 | V-05 j2 | Δ unchanged and θ* never left at the target on "not reached" (C2.9a). | C2.9a | None |
| 2026-12-30 | d2.5 | V-09 A (**R5v N-1, N-5**) | Margin rule replaced: distance to the true bound > 2× the larger adjacent tick change, at every tick end. Step 5 is BLOCKED (missing fixture), with no run. The "dyno ramp finished" line is replaced: fan has no ramp. | The d2.4 rule was INCONCLUSIVE by construction | Rule replaced before any I1b run; [INT] factor 2 |
| 2026-12-30 | d2.5 | V-09 C (**R5v N-2**; R3b) | Dyno PI per engineering rev 3 §4.5. Guard is the core overspeed fault. Plenum oscillation is a scheme FAIL only if T_load does not alternate over the same ticks; otherwise INCONCLUSIVE (PI limit cycle). The windup signature is now FAIL: dyno PI conformance (owner implementation), not INCONCLUSIVE. | Anti-windup is now specified | Attribution tightened; gates unchanged |
| 2026-12-30 | d2.5 | V-09 new C4 | Setpoint change 4,400 → 4,500 rpm at steady WOT: T_load at the change tick drops only by the P-term (±15 N·m), never to 0; settle ±20 rpm by 6.0 s. | R3b E-low-1 ruling (no I reset) | New [INT] 15 N·m |
| 2026-12-30 | d2.5 | §3a, §5, §6 | Matrix: V-03 d4, h4 (I1a; h4 dyno part I1b), g and i1–i5 (I2), V-09 C1–C4. Traceability rows for C2.11–C2.13 and the dyno PI. Open questions 1 and 2 resolved by R3b. | — | None |
| 2026-12-30 | d2.6 | Header, §0–§6 | Rebound to C2.16, ADR-001 rev 4, engineering rev 4 (R3c PASS). Section citations of C2.13 now cite C2.16; adapter-rule citations keep their rule id (C2.13 (a), C2.14 (d) …). Status: VR1a-2 51/51 PASS on the frozen I1a manifest. Default owners on FAIL added to §0. | **R6v L-3**, nits | None |
| 2026-12-30 | d2.6 | V-03 i3 (**R6v M-1**) | Gate \|p(k) − control(k)\| ≤ ε on every tick of the release, control = dead-zoned trace value; ε and dead zone declared in design/ENG-001_ui.md (else BLOCKED); slow and fast traces; the D-f defect fails it. | C2.14 (d), C2.16 | New per-tick gate (tightened: d2.5 checked only the final value) |
| 2026-12-30 | d2.6 | V-03 g | After device_disconnected the adapter submits **no** analog 0 (C2.16; d2.5 expected one). Runs through hook 15. | C2.16, C2.14 (e) | Expectation reversed before any run |
| 2026-12-30 | d2.6 | V-03 new h5, h6 (**R6v L-6**) | Headless core cases: key_w false before release_all, then a later edge; focus_lost then key_w false (adapter pattern), then a later press, identical to release_all. | C2.11, C2.13 (a) | New exact I1a sub-cases (NOT RUN) |
| 2026-12-30 | d2.6 | V-03 new i6 (**R6v L-7**) | Echo key-downs are never submitted. | C2.14 (c) | New I2 sub-case |
| 2026-12-30 | d2.6 | V-03 row order (nit) | Rows sorted a … i6. | — | None |
| 2026-12-30 | d2.6 | V-04 a, V-08 b / b2 (**R6v L-8**) | V-04 a compares the snapshot hash (bytes informative). V-08 b split: b headless (tick spacing), b2 the display-interpolation half in I2. Hook 15 added to §1; hook 3 lists "faulted". | C2.14 | V-08 b's interpolation clause moved to I2, not dropped |
| 2026-12-30 | d2.6 | V-05 f (**R6v L-1**) | The 18 expected tie groups per 720° (6 triples, 6 TDC pairs, 6 BDC pairs) listed with their required order; derived from data/ and checked against the VR1a-2 log. | C2.12 | None (clarification) |
| 2026-12-30 | d2.6 | V-05 new k (**R6v L-4**) | Faulted bookkeeping in I1b: overspeed (or the fault-injection hook), θ* = θ*_base = last accepted θc, n = 0, Δ kept; later calls "faulted" with 0 ticks. | ADR-001 rev 4 §5.4, C2.15 §7 | New I1b sub-case |
| 2026-12-30 | d2.6 | V-09 C rule 1, 2 (**R6v L-5**, nit) | Windup signature requires T_load = 0 **with RPM above the setpoint**. Rule 1 wording made consistent with the PI limit-cycle exception. | — | Attribution clarified |
| 2026-12-30 | d2.6 | V-09 C hold rule (**R6v L-9**) | "p_m ≤ p_b + 1 Pa unless reverse flow" removed as a gate (undecidable; reverse flow is allowed by engineering §4.7) and reported instead. Hold window gates: ±20 rpm every tick, ladder thresholds, e₁ > e₂ per the floor rule. | Undecidable rule | One gate removed (disclosed as a loosening), others restated |
| 2026-12-30 | d2.6 | V-09 C4 (**R6v L-2**, nit; lead ruling) | Tick convention stated (T_load(k) from ω_{k−1}; e_k enters the integrator after tick k). The 15 N·m tolerance is derived. Only the up-step drop and the settling (within 1.0 s of k_s, by 6.0 s, to 7.0 s) are gated; overshoot and any down-step are reported only. | Lead ruling on the down-step undershoot | Tolerance unchanged; no overshoot gate |
| 2026-12-30 | d2.6 | V-12 new f, §2 FX-SMOOTH, §5, §6 | V-12 f: I1a re-recordings in the I1b build reproduce VR1a-2 bitwise. FX-SMOOTH added to §2 (nit). Traceability rows for C2.14–C2.16 and C2.15 §7. Open: adapter ε/dead zone, hook 15. | C2.15 §7 | New I1b sub-case |
| 2026-12-30 | d2.7 | Header, body (**R8v L-6**) | Rebound to C2.18, ADR-001 rev 5 (A5) and engineering rev 5 (E5), both passed in R3d. Contract §-references C2.16 → C2.18 and ADR/engineering rev 4 § → rev 5 § in the body (sections unchanged); change-log rows keep their original citations. | R3d PASS | None |
| 2026-12-30 | d2.7 | Status (**R8v L-5**) | VR1a-2 53/53 PASS after R7v; h5, h6 PASS in ADDENDUM.md; I1b open; V-09 status no longer waits for A3. | R7v, R3d | None |
| 2026-12-30 | d2.7 | V-08 b, new b2 (**R8v M-1**) | b gates tick spacing only; the display-interpolation half is the new I2 row b2 (no extrapolation, θ_display reaches θ(k+1) within 1e-4°). | C2.14 | b: interpolation clause moved, not loosened; b2 new [INT] |
| 2026-12-30 | d2.7 | V-12 f (**R8v M-2**; lead note) | Gates per-tick H, trace, event log and the listed build-independent header fields; build id, version, package version and hash, λ_max and n_sub_source reported. Old I1a recording files may be refused in I1b for a package-hash mismatch (I1a package gains `crank.speed_source`); expected. | Bitwise identical headers impossible by construction | Removes an impossible gate; per-tick gates unchanged |
| 2026-12-30 | d2.7 | V-03 i3 (**R8v L-1**) | ε 0.001 and dead zone 0.02 cited from D4b (R4c PASS); no longer BLOCKED on declarations; rest value 0 stated. | — | None |
| 2026-12-30 | d2.7 | V-03 i6 (**R8v L-2**, nit) | Oracle is a headless run with one key_w true and one false at the recorded ticks (V-02 e was the wrong schedule). Hook 15 cited. | — | Oracle corrected |
| 2026-12-30 | d2.7 | V-09 C4 (**R8v L-3**, nit) | Settling citation: 2,400 rpm up-step 0.346 s at J 0.30 (0.633 s is the 3,600 rpm step). 4.3 → K_p·0.2 = 4.32 N·m. | Calculator rows 53, 57 | None |
| 2026-12-30 | d2.7 | V-05 k, §1 hook 16 (**R8v L-4**) | The fault record is gated in the replay body only (ADR §7); the event log is reported. Fault-injection hook added as hook 16. ADR §5.1's event-log mention is open question 2. | Lead ruling | Event-log gate removed (not defined by ADR) |
| 2026-12-30 | d2.7 | V-03 h4, V-09 A, C (C2.18) | dyno_mode is stamped before dyno_setpoint. The fan setpoint is T_ref (N·m at 4,400 rpm; stored k_fan); FX-SMOOTH bisects on T_ref. | C2.18, engineering rev 5 §4.5 | None (same load family; bisection variable renamed) |
| 2026-12-30 | d2.7 | §5, §6, hooks header (nits) | Traceability rows for h5/h6 and C2.18; i1–i5 → i1–i6; hooks table header "Contract / ADR seam". Open questions renumbered. | R8v nits | None |
| 2026-12-30 | d2.8 | Header, body | Rebound to C2.20, ADR-001 rev 6 (A6) and engineering rev 6 (E6), both passed in R3e; body §-references updated (sections unchanged). LF files (C2.19). Status: I1a gate passed, committed 0.1.0 (**R9v L-7**). | R3e PASS | None |
| 2026-12-30 | d2.8 | V-08 b2 (**R9v M-A**) | Per-frame check against ADR §5.4: Hermite of (θ(n), θ(n+1), ω(n)dt, ω(n+1)dt) at α = acc/dt within 1e-4°, inside [θ(n), θ(n+1)], non-decreasing; tick and H unchanged between ticks. Draft 2.7's 'reaches θ(k+1) at the frame of tick k+1' contradicted the trailing display and is withdrawn. | ADR §5.4 | b2 rewritten before any run |
| 2026-12-30 | d2.8 | New V-13 (**R9v M-B**; C2.18, C2.20) | Observes the mode-entry reset: setpoint-then-mode equals mode-only in H; constant_speed entry T_load 0 with I := 0; fan default 392 N·m at 4,400 rpm; constant_torque entry 0 and ramp restart; same-mode command no-op. §5 row points at it. | C2.18 claimed tested only through fixtures | New I1b gates |
| 2026-12-30 | d2.8 | New V-14 (**R9v L-5**; C2.15 §7, C2.17, C2.20) | Speed-source refusals (3 negative packages), ω clamp, λ_max via describe (5 s⁻¹; 7,325.4 ± 1), sim.fault writer refusal, pause rate, describe JSON, snapshot set. | Traceability gaps | New I1b gates |
| 2026-12-30 | d2.8 | V-12 e (C2.20), f (**R9v L-1…L-3**) | e: three refusals in the C2.20 check order (package_id, hash_layout, package_hash) and describe layouts. f: data precondition (13 kinematic/event ids equal the 1701f76e values, else INCONCLUSIVE); header gate for both recordings adds n_sub, n_sub_source, test_switches, start_tick and gates the format_version major only; V-07 replay variants redone from the new I1b recording. | C2.20; R9v | e rewritten (old gate unobservable under C2.20); f gates added |
| 2026-12-30 | d2.8 | V-05 k (**R9v L-4**) | Path 1 defined: hook 16 at k_f = k_p + 3 with reason overspeed, fixed call sequence, faulting call returns 0 accepted ticks. Path 2 (natural overspeed) gated only if it occurs. | — | Path 1 always gated |
| 2026-12-30 | d2.8 | V-03 h4, §2 FX-DYNO (**R9v L-6**) | h4 I1b part uses constant_torque 50 N·m and checks T_load (hook 10) and H against mode-only, so a dropped setpoint fails. FX-DYNO states the mode-first order. | — | h4 gate added |
| 2026-12-30 | d2.8 | §3a, §5, §6 | Matrix rows V-13, V-14; traceability for C2.17 and C2.20; open questions: negative test packages (new), hook 15; hook 16 and the ADR §5.1 wording resolved. | R9v L-5, L-7 | None |
| 2026-12-30 | d2.9 | Header, body | Rebound to C2.21, ADR-001 rev 7 (A7) and engineering rev 7 as amended by E7b, both passed in R3f; rev-6 §-references for §4.5 and §5.1 updated where the text was touched (sections unchanged). Written after the I1b freeze-2 builds and before any I1b validation run. | R3f PASS | None |
| 2026-12-30 | d2.9 | V-13 c (**R10v M-1**) | The fan gate divides by ω(k − 1)², the start-of-tick value the ZOH dyno uses, not ω(k)². The tick convention (N(t) = round(t/dt); T_load(k) from ω(k − 1)) is stated for the whole case. | d2.8 failed a correct implementation | Gate corrected before any run; tolerance unchanged (1e-9 relative) |
| 2026-12-30 | d2.9 | V-13 d (**R10v L-1**) | Reference r(k) = min(1, (k − k_e + 1)·dt/0.2 s) stated; tolerance 40·dt/0.2 **+ 1e-9 N·m**; the convention the trace follows is reported. | One-tick knife edge | **Loosened by 1e-9 N·m** (round-off margin), before any run |
| 2026-12-30 | d2.9 | V-12 e (**R10v L-2**, C2.21) | A refusal lists every failed check in C2.20 order. Gated: the first listed reason and the order. Reported: the full list. | "Refused at X" was ambiguous with several failures | Gate made precise; the first-reason values are those of d2.8 |
| 2026-12-30 | d2.9 | V-08 b2 (**R10v L-3**) | θ in rad and ω in rad/s throughout, result compared in degrees; α from the synthetic clock and the hook 13 tick readout, clamped to [0, 1). | Units and α source unstated | None (1e-4° unchanged) |
| 2026-12-30 | d2.9 | V-13 header, V-14 c, §5, V-12 f, V-05 k (**R10v nits**) | V-13: k_e, k₁, k₂, k₃ given as ticks; FX-IDLE dyno-none precondition. V-14 c: the 1 s⁻¹ tolerance is justified (Ψ slope rounding ≤ 0.37 s⁻¹, n_sub boundary at 8,000 s⁻¹). §5: V-12 e and f traced to I1b. V-12 f: gating only the format_version major is labelled a loosening. V-05 k: when the pause op applies (path 1 after the load, before any tick; path 2 between ticks). | R10v | V-12 f: the d2.8 loosening (major only) is now disclosed; no new change |
| 2026-12-30 | d2.9 | New V-14 h (rev 7) | A_min load-time check through parameter copies: A_min = A0 and A_min > A0 refused; parameter removed refused; A_min = 0 reported only (it satisfies the spec rule); unchanged copy loads. | Engineering rev 7 §4.4, ADR-001 rev 7 §3; R10v rev-7 item | New I1b gate |
| 2026-12-30 | d2.9 | New V-15 (F-1, rev 7) | Folded from validation/ENG-001_cases_F1.md (93e1724f…): a–e with p_gate = 2.2 kPa (pre-registered before E7), f D7 with the spec's 5 kPa bound and A_idle ≥ A_min, g hand-back (I_idle = 0, A_idle = A_max, peak < 1,450 rpm), h ranges of A_idle and I_idle, and new i: per-tick recomputation of the idle-PI rule (stall, hold, integrate, inactive) within 1e-15 m². | I1b F-1; R10v rev-7 items | New I1b gates |
| 2026-12-30 | d2.9 | §3a, §5, §6 | Matrix rows V-14 h and V-15; traceability row for rev 7 and C2.21; negative test packages resolved (they exist in freeze 2); new open question R3f-L1 (state I_idle range, E8). | — | None |
| 2026-12-30 | d2.10 | Header, status | Rebound to C2.24. VR1b gates on I1b freeze 3 (ENG-001-I1b-3.manifest, 82f0e4b5…); the freeze-2 run is void (C2.24, reviews.md). Written before any freeze-3 run. | C2.24 | None |
| 2026-12-30 | d2.10 | V-14 h (**R11v question, C2.23; LOW-1; nit**) | (iii) A_min = 0 is now a gated refusal; new copy (vi) idle_bypass_area_max = A0 refused; the message may name the parameter by id or symbol. | 0 < A_min < A0 < A_max, all strict | Tightened ((iii) report-only → gated); new gate (vi) |
| 2026-12-30 | d2.10 | New V-14 i (C2.22, R11 L-4) | Package with dyno.absorber@1 and no ice.mean_value (core/tests/packages/dyno_without_mv) refused. | C2.22 | New I1b gate |
| 2026-12-30 | d2.10 | V-05 k (R11) | The advance(1) call's ops record must carry status "faulted". | Freeze 3 reports advance status | Tightened (new gated field) |
| 2026-12-30 | d2.10 | V-15 i (**R11v LOW-2**) | α (`p`), ignition, engine_on, dyno_mode from row k; N and I from row k − 1; signal list names `ignition`, `p`, `idle_active`; agreement with `idle_active` reported. | Input tick unstated | None (clarification; the tolerances are unchanged) |
| 2026-12-30 | d2.10 | V-13 c (R11v nit) | Reference ω_ref and ratio computed in binary64 from 2π·4,400/60. | — | None |
| 2026-12-30 | d2.10 | §3a, §5 | Matrix V-14 h, i; traceability row for C2.22, C2.23 and advance "faulted". | — | None |
| 2026-12-30 | d2.11 | Header, status | Rebound to I1b freeze 4 (tests and comments). Every d2.11 change was made **after** the VR1b (freeze 3) results were seen, by the lead's rulings. | Lead rulings on VR1b | See each row |
| 2026-12-30 | d2.11 | V-05 k path 1 (lead ruling 1, after VR1b) | k_f = k_p + 2 in 0-based hook-16 / trace labels (d2.10 wrote k_p + 3, counting from 1); the last accepted tick is label k_p + 1. VR1b gated path 1 INCONCLUSIVE; the label-2 diagnostic met every check. | Tick labels are 0-based | None (convention fix; checks unchanged); set after a result |
| 2026-12-30 | d2.11 | V-09 B (lead ruling 2, after VR1b) | New scenario IN-TAP-HOLD-B: the 2–4 s hold is α_B, the largest of {0.2, 0.15, 0.1, 0.05} with limiter_active = 0 and peak RPM ≤ 7,500 rpm in every ladder run; pre-registered before it is run. The d2.10 run (FAIL, limiter crossing) becomes information. | A convergence case must not cross a discrete switch | Scenario changed after a FAIL; thresholds unchanged |
| 2026-12-30 | d2.11 | V-09 fastest-dynamics rule (lead ruling 3, after VR1b) | Applied to h = dt/n_sub: gate h·λ_max ≤ 2.785 (RK4 real-axis bound); d2.10's dt ≤ τ/10 unless A/L-stable is replaced (VR1b: FAIL on the literal reading). | The rule predated the substep scheme | **Loosened** (from τ/10 to the RK4 stability bound); set after a FAIL; disclosed |
| 2026-12-30 | d2.11 | V-09 A status (lead ruling 4) | INCONCLUSIVE until vehicle_engineer delivers an FX-SMOOTH that meets p_m < p_amb − 1 kPa with boost, or a corrected box bound; not blocking the I1b gate if B and C pass. | Box unreachable with boost (VR1b) | None (gate status) |
| 2026-12-30 | d2.12 | Header, binding | Bound to I1b freeze 4, ENG-001-I1b-4.manifest (7bcea7e2…). Written after VR1b rev 1 and before any IN-TAP-HOLD-B result was read. A partial freeze-4 batch ran V-09 B into the rev-1 folder before R13v arrived; its V-09 B output was not opened, and the batch is set aside unread (build/vr1b4-partial-sealed) and replaced by a fresh run. | R13v L-3, L-4; C2.25 | None |
| 2026-12-30 | d2.12 | V-09 B (**R13v M-1**) | IN-TAP-HOLD-B runs with `--freeze-idle-pi`; any other B failure is a FAIL, not grounds for another scenario change; the d2.10 pre-limiter non-monotonic p_b and θc are disclosed. | Idle-PI activation switch is discrete | **Scenario changed after a FAIL** (d2.10 B, VR1b rev 1; relabelled in d2.13, R14v F-3); pre-registered before any IN-TAP-HOLD-B result; tightened in that no further scenario change was allowed for d2.12 |
| 2026-12-30 | d2.12 | V-09 A gate status (**R13v L-1**) | "A does not block the I1b gate if B and C pass" is a **loosening of the gate status**, set after the VR1b rev 1 result (lead ruling 4). A must PASS before I2 closes; otherwise it stays an open limitation in STATE.md. | Lead ruling 4 | **Loosened** (gate status), disclosed |
| 2026-12-30 | d2.12 | V-09 A fixture (ENG-001-FXS1) | α_S 0.025 (was 0.05); α_A ladder {0.03, 0.0275, 0.02625} (was {0.06, 0.055, 0.0525}); everything else unchanged. Pre-registered before any run of it. | Box unreachable with boost at α 0.05 (VR1b rev 1) | Fixture changed after an INCONCLUSIVE; thresholds unchanged |
| 2026-12-30 | d2.12 | V-09 fastest-dynamics rule (**R13v L-2**) | Gate h·λ_max ≤ 1.0 (ADR design rule) instead of ≤ 2.785; covers load-time runs at dt, dt/2, dt/4, excluding hook-14 overrides; τ reported = 0.139 ms. | ADR-001 §5.1 | Tightened from d2.11 (still looser than d2.10's τ/10) |
| 2026-12-30 | d2.12 | V-05 k wording; V-15 i tolerance note; §5 (R13v nits) | Explicit k_p and label definition; 1e-15 m² is about 5.35e-11 of A0 (was "about 1e-10"); traceability row for the per-stage overspeed check. | R13v nits | None |
| 2026-12-30 | d2.13 | Header, V-09 status (**R14v F-1**, nit) | Status line rewritten for VR1b rev 1 and rev 2. A passed in rev 2, so it does not hold I2 open unless the FXS1 review changes the fixture. Written after the rev 2 results. | R14v F-1, nit | None |
| 2026-12-30 | d2.13 | V-09 B (lead ruling after VR1b rev 2) | IN-TAP-HOLD-B hold shortened to 2.0–3.0 s (release at 3.0 s); α_B ladder {0.2, 0.15, 0.1, 0.05, 0.04, 0.03}; selection rule unchanged; if none qualifies, INCONCLUSIVE to the lead and no further change. Pre-registered before any run of it. | Rev 2: no α_B qualified | **Scenario changed after an INCONCLUSIVE**, known: α 0.05 peaked at 7,596.4 rpm at the end of the 2 s hold; its convergence figures not read |
| 2026-12-30 | d2.13 | V-09 B (**R14v F-2**); §1 hook 12 | Every §5.3 point B can cross is listed with its kind; "controllers on" replaced by "idle PI frozen (hook 12)"; the hook-12 row lists V-09 B. | R14v F-2 | None (disclosure) |
| 2026-12-30 | d2.13 | §7 d2.12 B row (**R14v F-3**) | Relabelled "scenario changed after a FAIL". | R14v F-3 | None (label) |
| 2026-12-30 | d2.13 | V-09 A (**R14v F-5**) | e₂/ε_x reported for every quantity on both ladders. | R14v F-5 | None (reported, not gated) |
