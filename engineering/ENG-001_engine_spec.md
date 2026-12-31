# ENG-001-E | RB26DETT engine: physics specification (reduced order)

- Owner: vehicle_engineer (session vss-design). **Revision 13 (2026-12-31.13, task E8g)**, supersedes rev 12 (E8f) and rev 11 (E8e; review R38: CHANGES REQUIRED, 3 LOW), rev 10 (E8c), rev 9 (E8b, not yet reviewed; its change is kept here) and rev 8 with E8 (passed review R3g; committed in 0.1.6). Rev 10 (E8c) binds to params rev 2026-12-30.8, whose only change is the strict-rule text of `idle_bypass_area_min`. Rev 9 (E8b) fixed R3g low E8-L1 (§5.3 row 13). Rev 8 (E8) made the R3f lows, contracts C2.22 and C2.23 and the V-09 A smooth-box example precise. It changes no equation, constant or model number. Rev 7 fixed I1b finding F-1. Revs 9 and 10 are not yet reviewed.
- Vehicle pin: 2000 Nissan Skyline GT-R V·spec II, BNR34 road car, Japanese market, RB26DETT.
- Parameter record: `data/BNR34.engine.params.json` rev 2026-12-31.11 (rev .7 added `idle_bypass_area_min`; rev .8 states its strict load rule, C2.23, and changes no value; rev .9, E8d, added `valve_inclination`; rev .10, E8f, set it from DSP1 and added `cam_base_circle_diameter`; rev .11, E8g, adds `valve_included_angle` and makes `valve_inclination` derived; all are display only). Package hash 7cc4af7c04fe640ded863ffe90d4e5ee4f81ed1eaf5110d0efec4a3e6ffa1055. Every value's status, sources, source quality and uncertainty live there. This document gives the equations.
- Calculators (independent of the implementation):
  - `engineering/calc/ENG-001_steady_state.ps1`, output in `ENG-001_steady_state.out.txt`; reproduce with `pwsh -File engineering/calc/ENG-001_steady_state.ps1 -Tune`.
  - `engineering/calc/ENG-001_dyno_pi.ps1` (rev 4: dyno PI sizing, anti-windup and setpoint steps), output in `ENG-001_dyno_pi.out.txt`, which holds four runs (default, `-J 0.10`, `-J 0.30`, `-NoAW`; the setpoint-step section always runs with anti-windup on).
  - `engineering/calc/ENG-001_idle_overrun.ps1` (rev 7: full transient model, dt = 1 ms, 8 RK4 substeps; idle PI on overrun and ignition off, rev 6 against rev 7, ablations, A_min sweep, and a tick-by-tick cross-check against the I1b build traces when they are present), output in `ENG-001_idle_overrun.out.txt`; reproduce with `pwsh -File engineering/calc/ENG-001_idle_overrun.ps1`.

## 0. Changes in revision 13 (E8g: review R38)
- **R38 L-2.** Binds to params rev 2026-12-31.11:
  - new `valve_included_angle` = 46.0°, sourced, secondary (DSP1);
  - `valve_inclination` = 23.0° per side becomes **derived** = included / 2, under a stated symmetry assumption. The asymmetry is **not bounded**;
  - `cam_base_circle_diameter` notes GReddy as indirect support, and marks "intake and exhaust" as a reading of DSP2 (R38 I-2).
- The package hash changes from 48a0204c… to **7cc4af7c04fe640ded863ffe90d4e5ee4f81ed1eaf5110d0efec4a3e6ffa1055**. The demo scenario still gives final H 57be533b1a6ea775 and 17,551 events.
- **R38 L-1.** The §3.5 lobe row is corrected. The lobe is the largest convex outline that never penetrates the bucket, and its nose is **below** the valve lift by the display gap.
- **R38 L-3.** §3.5 gives the construction, the computed gaps (1.19 mm intake, 1.18 mm exhaust at peak lift), an independent rerun and the V-17 acceptance band.
- No model equation or number changes.

## 0.12 Changes in revision 12 (E8f: params rev .10; user decision "RB26 valve-train geometry follows published sources")
- Binds to params rev 2026-12-31.10:
  - `valve_inclination` changes to 23.0° per side, sourced secondary (DSP1, single publisher);
  - new `cam_base_circle_diameter` = 32.0 mm, sourced secondary (DSP2);
  - DSP1 and DSP2 are added to the sources;
  - both values are display only.
- The package hash changes from b2c52a96… to **48a0204cff6469af900bf346e9aa9588ffe481261a0585f09cb25d7abf429788**. The D7b demo scenario (`design/sound/src/demo_scenario.json`, vss_cli build i2-1a) still gives final H **57be533b1a6ea775** and 17,551 events, as on params rev .9.
- §3.5 is rewritten to the sourced values, with the precision of each and the display-gap rule.
- No model equation or number changes. The physics needs no reimplementation and no revalidation.

## 0.11 Changes in revision 11 (E8e: params rev .9; R32 I-A1 and L-A1)
- Binds to params rev 2026-12-30.9 (E8d). Its only change is the new display-only parameter `valve_inclination` = 15.8° per side, ESTIMATED. No equation, event angle or hashed value uses it. The package hash is b2c52a96… (was 945f606b…). The D7b demo scenario's final H, 57be533b1a6ea775, is unchanged.
- New §3.5, valve-train display geometry. It records:
  - the R32 L-A1 outcome (cam base radius 24 mm, a convex lobe that follows the §3.4 lift law with nose lift = valve lift, 0.3 mm tappet clearance), as ESTIMATED display geometry;
  - two published values that **disagree** with the display geometry (R32 I-A1): an included valve angle of **46°** and a stock cam **base circle of 32.0 mm** diameter. Both come from one publisher, DSPORT.
- No model equation or number changes. Nothing to implement or validate differently in the physics.

## 0.10 Changes in revision 10 (E8c: params rev .8)
- Binds to params rev 2026-12-30.8. That revision changes only the uncertainty text of `idle_bypass_area_min` to the strict rule 0 < A_min < A0 < A_idle,max (C2.23); no value changes. The BNR34 package hash changes from 22d0ed44… (the validated I1b package, kept on record) to 945f606b9dc46959a66782ade7175082bd6f8359895c3be3cb6bf95b237c9f5b. The D7b demo scenario gives the same final hash, 57be533b1a6ea775, with byte-identical events and trace (i1b-clean build).

## 0.9 Changes in revision 9 (E8b: R3g low E8-L1)
- §5.3 row 13: the idle PI's lower output clamp is A_min (rev 7), not 0. The row said "A_idle = 0", left over from before rev 7. No equation, number or behaviour changes.

## 0.8 Changes in revision 8 (E8: R3f lows, C2.22, C2.23, V-09 A)

| Finding | Change | Section |
|---|---|---|
| C2.23 | The load rule is strict: **0 < A_min < A0 < A_idle,max**. A_min = 0 is refused, because it is the F-1 condition. The core already enforces this. | §4.4, §10 |
| R3f-L1 (lead ruling) | A loaded state whose I_idle lies outside [A_min − A0, A_idle,max − A0] is refused at load, with a message naming the range. | §4.4, §10 |
| R3f-L2 | D7's "p_m ≥ 5 kPa" is labelled a calculator regression bound. The physical requirement is that p_m never reaches the 1 kPa floor. | §7 D7 |
| R3f E-low-1 | §5.1: the λ interval is [−7.33e3, 0] s⁻¹ (was −7.31e3, the last stale copy). | §5.1 |
| R3f info | §4.2: with A_min the floor cannot be reached at steady state up to the overspeed limit: about 1.84 kPa at 8,000 rpm and 1.64 kPa at 9,000 rpm. Revisit when a drivetrain can hold the engine above idle. | §4.2 |
| VR1b V-09 A | The §5.3 example point moves to α = 0.025 (fan, about 3,000 rpm) with α_A = 0.03. The old α = 0.05 point runs boosted (p_m ≈ 102 kPa > p_amb), outside the box (engineering/ENG-001_fx_smooth_note.md). | §5.3 |
| C2.22 | Architecture only (ADR §2/§3): a package with ecu.* or dyno.* components but no `ice.mean_value` is refused. No change here. | — |

## 0.7 Changes in revision 7 (I1b finding F-1)

| Finding | Change | Section |
|---|---|---|
| I1b F-1 (vss-build; lead, priority) | On overrun into the idle band the PI shut the bypass: K_p·e alone (2.0e-7 × −500 = −1.0e-4 m²) exceeds A0 = 1.87e-5 m², and the integrator then wound to −A0 in about 0.1 s. With the throttle shut, A_eff = 0. Ignition off then froze A_idle at 0 and the cylinders pumped the plenum below 1 kPa (fault at tick 4,090, 767 rpm). Every ordinary overrun dipped to about 1.5 kPa and undershot to about 765 rpm. Rev 6's wind-up analysis covered cranking only. | §4.4 |
| Fix, part 1 | A_idle has a lower bound **A_min = `idle_bypass_area_min` = 1.0e-5 m²** (new data parameter, estimated), standing for closed-throttle leakage plus the bypass valve's minimum opening. It applies in every case: active, inactive, frozen, stall rule. | §4.4, data/ |
| Fix, part 2 | **Clamping anti-windup**, the same rule as the dyno PI: I_idle does not integrate while the output is saturated in the direction of the error. The integrator range becomes [A_min − A0, A_idle,max − A0]. | §4.4 |
| Ignition off | No new rule: with A_min the frozen bypass can no longer be shut, and every ignition-off case coasts to 0 rpm without a fault. Two further rules (no integration above N_target + 200 rpm; I_idle := 0 at ignition off) were proposed to vss-build and tested; they change no result in any case (calculator, rule rev7+band+ign0), so they are **not** adopted. | §4.4 |
| Hand-back | With anti-windup, the first tick at N ≥ N_stall is saturated high (A0 + K_p·e > A_idle,max with e > 0), so I_idle stays **0** there (rev 6: 2.6e-7 m²). A_idle = A_idle,max as before. | §4.4 |
| Evidence | New calculator; it reproduces the I1b build traces exactly under the rev-6 rule. Results table in §4.4. | §4.4, calc/ |
| Reference case | D7 added: the F-1 sequence. | §7 |
| E7b (text only; no equation, parameter or number of the model changes) | §4.4: the rev-6 968 rpm query is closed. It was a run-phase peak, not a model difference. The I1b freeze 2 rev-7 build results are cited as matching the calculator. | §4.4 |

## 0.6 Changes in revision 6 (recheck R3d lows; contract C2.18)

| Finding | Change | Section |
|---|---|---|
| R3d E-low-1 | The live §5.1 text already gave 7.33e3 in rev 5. The old figure survived only as a quote in the rev-5 change row, and that quote is reworded. | §0a |
| R3d E-low-2 | Cranking wind-up numbers corrected: a nominal 30–45 ms crank ≈ 1e-5 m² (10–14 % of range); a 0.25 s slow restart ≈ 80 %. Rev 5's "about half in 0.2–0.3 s" withdrawn; the slow-restart reason for applying the rule in start is kept. | §4.4 |
| R3d E-low-3 | Hand-back tick stated: end-of-tick I_idle = K_i·e·dt = 2.6e-7 m² at 300 rpm, and A_idle = A_max. | §4.4 |
| R3d E-low-4 | Lead ruling: the low-speed reset wins over the frozen cases. `--freeze-idle-pi` freezes I_idle and A_idle in every case, including below 300 rpm. | §4.4 |
| R3d E-low-5 | Lead ruling: the threshold is the data parameter `idle_pi_stall_rpm` = 300 (estimated, design choice). Data revision bumped. | §4.4, data/ |
| Contract C2.18 | Dyno mode entry resets the stored setpoint to the mode default: none 0; constant_torque 0 with the ramp restarted; constant_speed ω at entry (bumpless) with I := 0; fan k_fan(392). Submission order stands, so send dyno_mode first. | §4.5 |
| Evidence | R3d's independent checks, and vss-build's integrated I1b results for the start, hand-back and constant_speed re-entry, are cited. | §4.4, §4.5 |

## 0a. Changes in revision 5 (contract C2.15 defaults; lead approval of the stall rule)

| Item | Ruling or change | Section |
|---|---|---|
| engine_on | **Confirmed**: true when ignition becomes start, stays true in run, false at off. A stall in run keeps it true. | §4.1a |
| start → run | **Confirmed**: a driver input only. The starter gives T_start while ignition = start and N < 400 rpm. | §4.1a |
| Dyno setpoint units | **Confirmed with a definition for fan mode**: the dyno component converts the setpoint to SI when it is applied, and the hash stores SI. In `fan` mode the setpoint is T_ref, the absorbed torque at N_ref = 4,400 rpm. It is stored as k_fan = T_ref/ω_ref². The default 392 N·m gives k_fan = 1.846390e-3 N·m·s². | §4.5 |
| constant_torque ramp | **Confirmed**: it restarts only on mode entry and ramps to the current setpoint. A setpoint change mid-ramp scales the ramp; after the ramp it is a step. | §4.5, §5.3 |
| η_v | **Confirmed**: linear in rpm between knots, constant outside [600, 8,000] rpm (as since rev 2). | §4.2 |
| Stall rule (lead approved 2026-12-30) | The idle PI is inactive while N < 300 rpm, and I_idle is **reset to 0** on every such tick. The approval said "with ignition = run". **Rev 5 applies it in start as well**, against cranking wind-up (rev 5 overstated its size; corrected in rev 6). The hand-back is stated. | §4.4, §5.3 |
| λ_max | Corrected to use η_v,max = 0.8743: 7,257.9 + 67.4 ≈ 7,325 s⁻¹, i.e. 7.33e3 (the rev-4 figure used η_v at N_max, + 51). n_sub stays 8. | §5.1 |

## 0b. Changes in revision 4 (recheck R3b low notes)

| Finding | Change | Section |
|---|---|---|
| R3b E-low-1 | Lead ruling: **I is kept on a setpoint change** (bumpless transfer); I := 0 only on entry to `constant_speed`. The conditional integration and the [0, T_max] clamp still bound it. The calculator gains a setpoint-step section. At J = 0.20, keeping I cuts the up-step re-overshoot from 48–109 rpm to 4–22 rpm. Down-steps undershoot slightly more with I kept: up to 29 rpm at J = 0.30. | §4.5 |
| R3b E-low-2 | f_fade uses max(N, 0), so friction is never negative when an RK4 stage evaluates at ω < 0. The calculator uses the same form. | §4.1 |

## 0a. Changes in revision 3 (review R3 low notes, R3v N-5)

| Finding | Change | Section |
|---|---|---|
| R3 E-a | `rev_limit_fuel_cut` status changed from "sourced" to "estimated (basis: MOT1 redline)". MOT1 states a redline, not a limiter setting. | params |
| R3 E-b | The smooth box states p_m < p_amb as its own condition. | §5.3 |
| R3 E-c | Plenum floor behaviour aligned with ADR-001 rev 3 §5.1: the tick is rejected, `sim.fault` is set and the run stops. "Logged as a fault" is withdrawn. | §4.2, §4.7 |
| R3 E-d | The ω clamp applies at the end of **each integrator substep**, not at the tick end. θ is monotone at substep level, and W_clamp is summed per substep. Aligned with ADR-001 rev 3 §5.1. | §4.1, §7 D4 |
| R3v N-5 | Dyno `constant_speed` PI fully specified: gains, units, sampling, integrator range and clamping (conditional-integration) anti-windup. Without anti-windup the 6,800 and 8,000 rpm WOT run-ups trip the 9,000 rpm guard (calculator). With it, the overshoot is ≤ 144 rpm over J ±50 %. | §4.5 |
- Scope: engine alone, in neutral or on a dynamometer. No driveline, so vehicle speed is zero by construction.

## 0. Changes in revision 2 (R1 findings H1, M1, M6, L1–L3; lead additions)

| Finding | Change | Section |
|---|---|---|
| H1 | Plenum stiffness quantified (largest \|λ\| at idle, part load, WOT 4,400/6,800/8,000 rpm). Regularised flow function, reverse-flow rule, p_b lag mass non-conservation disclosed. **The rev-1 claim "fastest dynamic ≈ 22 ms" is withdrawn**: that figure was only the cylinder-pumping term and ignored the throttle term. | §4.2, §5, §6 |
| M1 | Rev-1 residuals reported. η_v re-tuned to 0.8743 (4,400 rpm) and 0.742 (6,800 rpm); predicted residuals +0.005 % and +0.008 %. §7 C1/C2 aligned to ±1 % (gating, contract C2 Q4b). | §7, params |
| M6 | Every source opened and read, or marked as not read. "Summary only" qualifier added. "Verified belief from lead" removed. Research log in §8. | §1, §8, params |
| — | Research changed values: **BNR34 cam centrelines 117°/121°** (Tomei factory table, BNR34 row; rev 1 used BNR32 113°/125°); **idle 950 rpm** (rev 1: 900, estimated); spark base timing 20° BTDC; turbo split 1–3/4–6 **downgraded to estimated** (no read page states it); rev-1 "W1 says 232°/7.3 mm" conflict withdrawn (it came from a search summary; W1 agrees with Tomei). | §1, §3.4 |
| L1 | m_cyc defined; one T_ind formula for all speeds. | §4.3 |
| L2 | Energy balance includes T_start and the work discarded by the ω ≥ 0 clamp; quadrature defined. | §7 D4 |
| L3 | I1 pumping form stated. | §4.1 |
| Lead (C2.1) | Non-smooth points listed with their location in state space, plus a smooth box for V-09. | §5.3 |
| — | Idle PI now active only within 500 rpm of target (rev 1 drove the bypass to zero on overrun). | §4.4 |
| R2v (a)–(c) | (a) §7 C1/C2 are ±1 %. (b) IVO = EVC = 357° in spec and data/; 353° was the BNR32 value. (c) The η_i 30 kPa knot is listed and flagged as near idle. | §3.4, §5.3, §7 |

## 1. Evidence status (summary of the parameter record)

"Pubs" = distinct publishers whose read page states the value (independence of their underlying source not established).

| Item | Value used | Status | Read sources | Pubs | Note |
|---|---|---|---|---|---|
| Displacement | 2,568 cm³ | sourced (OEM) | N1, N2 | 1 (Nissan) | exact |
| Bore × stroke | 86.0 × 73.7 mm | sourced secondary | W1, GTU2, MOT1, MEK1, JDM1 (+WIS1 stroke) | 5 | Nissan pages do **not** state it |
| Rod length | 121.5 mm | sourced secondary | WIS1 | **1** | second source refused (HTTP 403) |
| Compression ratio | 8.5:1 | sourced secondary | GTU2, MOT1, HAL1, MEK1, JDM1 | 5 | display only |
| Firing order | 1-5-3-6-2-4 | sourced secondary | HAL1, GTU2, MEK1 | 3 | |
| Cylinder numbering | 1 at belt end | **estimated** | none | 0 | no read page states it |
| Rotation | clockwise from front | **estimated** | none | 0 | |
| Cam duration / lift | 240/236°, 8.58/8.28 mm | sourced secondary | TOM1 (all chassis incl. BNR34), W1, MEK1 (lift) | 2–3 | lift threshold unknown |
| Cam centrelines (BNR34) | IN 117° ATDC, EX 121° BTDC | sourced secondary | TOM1 | **1** | BNR32: 113/125 |
| Spark base timing | 20° BTDC at idle | sourced secondary | GTU1, GTU3 | 1 | other loads unknown |
| Turbo type | T28-type, ball bearing (R34), ceramic turbine | sourced secondary | W1, MOT1, MEK1, JDM1 | 4 | **conflict**: W1 body and EL1 say T25 |
| Turbo routing | parallel; front ← 1–3, rear ← 4–6 | parallel: secondary (W1); **split: estimated** | none for the split | 0 | rev-1 attribution came from a search summary |
| Boost limit | 0.69 bar gauge | sourced secondary | W1, MOT1 | 2 | range 0.55–0.88 bar (MEK1 0.8–0.9 kg/cm²) |
| Intercooler, 6 ITBs | front-mount; six throttles | intercooled: OEM (N2); ITBs: secondary | N2, W1, HAL1, JDM1 | — | routing and volumes estimated |
| Idle target | 950 rpm | sourced secondary | GTU1, GTU3 | **1** | attributed to Nissan, no tolerance |
| Rev limit | 8,000 rpm (fuel cut) | sourced secondary | MOT1 ("redline") | **1** | limiter assumed at redline; EL1 tuned car 7,500 |
| 392 N·m @ 4,400; 206 kW @ 6,800 | — | sourced OEM | N1, N2 | 1 | **calibration only** |
| Inertia, volumes, FMEP, η_i, AFR, turbo lag, idle PI | see record | estimated | HEY (generic) | — | factor-of-2 class |

## 2. Conventions

- Crank angle θ [rad], **unwrapped**, monotonic while turning forward. θ = 0 at cylinder 1 firing TDC at the scenario's reference instant. Positive in the direction of rotation.
- ω = dθ/dt [rad/s] ≥ 0; N = ω·60/(2π) [rpm].
- Torques [N·m] positive when they accelerate the crank. Losses and loads are positive magnitudes and are subtracted.
- Pressures absolute [Pa] unless "gauge". Mass flow [kg/s], positive into the plenum.
- Cycle angle of cylinder i: φᵢ = (θ − θ_TDCf,i) mod 4π. φ = 0 is firing TDC. Strokes: 0–180° power, 180–360° exhaust, 360–540° intake, 540–720° compression.

## 3. Kinematics (exact for the stated geometry)

### 3.1 Piston
With r = 36.85 mm, l = 121.5 mm, λ_r = r/l = 0.3033 and local crank angle ψ = φᵢ mod 2π:
- x(ψ) = r·cos ψ + √(l² − r²·sin² ψ); s(ψ) = r + l − x(ψ) ∈ [0, 73.7] mm.
- ds/dt = r·ω·sin ψ·(1 + λ_r·cos ψ / √(1 − λ_r²·sin² ψ)); rod angle β = asin(λ_r·sin ψ).
- Zero wrist-pin offset (unknown).

### 3.2 Phasing
Firing TDC offsets 1: 0°, 5: 120°, 3: 240°, 6: 360°, 2: 480°, 4: 600°. Throw pairs (1,6) 0°, (2,5) 120°, (3,4) 240° (mod 360°). All geometry is a pure function of θ, so it repeats exactly every 720°.

### 3.3 Camshafts
θ_cam = θ/2 for both cams. No variable cam timing (TOM1: NVCS none; JDM1: no factory VVT).

### 3.4 Valve lift (BNR34 timing, provisional profile)
- u = (φ − φ_o) mod 720°; if 0 ≤ u ≤ D: L = L_max · sin²(π·u/D), else 0.
- Intake: φ_o = 357° (IVO 3° BTDC), D = 240°, IVC at 597° (57° ABDC), L_max = 8.58 mm.
- Exhaust: φ_o = 121° (EVO 59° BBDC), D = 236°, EVC at 357° (3° BTDC), L_max = 8.28 mm.
- **IVO = EVC = 357° is correct for the BNR34** (R2v b): 360° + 117° − 240°/2 = 357° and 360° − 121° + 236°/2 = 357°. Rev 1 had 353°, which came from the BNR32 centrelines (113°/125°). The spec and data/ now agree at 357°.
- Overlap is 0° at advertised duration. The lift threshold behind "duration", the ramps and the lash (cold clearance IN 0.45, EX 0.38 mm per MEK1) are not modeled. UI label: "valve events: Tomei factory table, BNR34; profile provisional".
- Events for the log: TDC, BDC, IVO, IVC, EVO, EVC, spark. Spark at φ = 700° (20° BTDC firing TDC, base timing). Advance at other loads is unknown; the marker uses 20° everywhere, labelled provisional.

### 3.5 Valve-train display geometry (rev 11; rev 12 follows the published sources)
This geometry is not part of the model. No equation, event angle or hashed value uses it. Rev 12 applies the user's decision of 2026-12-31 ("RB26 valve-train geometry follows published sources"): data/ and the display follow DSP1 and DSP2.

| Item | Value (params rev .10) | Status and precision | Source |
|---|---|---|---|
| Valve included angle (`valve_included_angle`) | **46.0°** between the intake and exhaust valve axes | sourced, secondary, **single publisher**; published to the whole degree: ±0.5° | DSP1 |
| Valve inclination (`valve_inclination`) | **23.0° per side** from the cylinder axis | **derived** = included / 2, assuming a symmetric head (DSP1 does not state this). ±0.25° from rounding only; the **asymmetry is not bounded** | DSP1, via the formula |
| Cam base circle (`cam_base_circle_diameter`) | **32.0 mm** diameter (base radius 16.0 mm), stock | sourced, secondary, the same publisher as DSP1. Published to 0.1 mm: ±0.05 mm. "Intake and exhaust" is a reading of DSP2; GReddy's stock-replacement cams (32 mm base circle, intake and R34 exhaust) are indirect support | DSP2 (GReddy indirect) |
| Lobe | the **largest convex outline that never penetrates the bucket**, with base radius 16.0 mm. The bucket follows the §3.4 law L(φ) along the valve axis; the lobe follows it below the nose. The **lobe nose lift is below the valve lift by the display gap**: 7.39 mm intake (valve 8.58 mm), 7.10 mm exhaust (valve 8.28 mm) | the lift and timing are sourced; the profile is the provisional sin² law; the lobe shape is a display construction (R38 L-1) | TOM1, W1, MEK1 (lift); construction below |
| Tappet clearance | display value set by technical_artist | published cold lash IN 0.45 mm, EX 0.38 mm | MEK1 |

- Rev 11 had 15.8° per side (ESTIMATED, derived from the ART2b art, which was circular: R32 I-A1) and a 24 mm base radius (ESTIMATED, R32 L-A1). Both are replaced.
- **Display gap** (rev 13, R38 L-1 and L-3). On a 16 mm base radius the sin² law cannot be followed exactly by a convex cam: the nose curvature radius r_b + L + L″ is negative (−14.0 mm intake, −14.3 mm exhaust).
  - **Construction.** Use a flat-faced bucket. The cam angle is ψ = crank angle / 2, and the lift is L(ψ) = h·sin²(π·u/D) over D crank degrees. The lobe is the intersection of the half-planes x·n(ψ) ≤ r_b + L(ψ) over all ψ: the largest convex set that never penetrates the bucket. Its support function h_K(ψ) is the lobe lift actually reached, and the gap is g(ψ) = r_b + L(ψ) − h_K(ψ) ≥ 0.
  - **Result.** The computed minimum peak gap, at peak lift, is **1.19 mm intake** (lobe lift 7.39 mm) and **1.18 mm exhaust** (7.10 mm). The gap is largest at the peak and zero on the base circle and the flanks. For comparison, rev 11's 24 mm radius gives 0.19 / 0.20 mm.
  - **Checked twice.** The reviewer's calculation (R38 §6) agrees with my independent rerun: Sutherland–Hodgman clipping with N = 3,600 and 7,200 directions, which agree to 0.001 mm. The script is kept in scratch and not committed.
  - **V-17 band** (validation_engineer). The measured lobe-to-bucket gap along the valve axis, over 720° for every valve, must satisfy −0.05 mm ≤ g_meas(ψ) − (g(ψ) + lash) ≤ +0.10 mm, where lash is the display tappet clearance technical_artist sets. At peak lift that is 1.19 + lash to 1.29 + lash mm (intake) and 1.18 + lash to 1.28 + lash mm (exhaust). A practical lobe, for example one with a circular nose, may need the upper limit raised; technical_artist and validation_engineer agree that in V-17.
- **Precision for the art.** Place the valves to ±0.25° per side and the base circle to ±0.05 mm. Both are below display resolution. An asymmetric head is possible, but no source bounds it, so the art uses the symmetric split.

## 4. Dynamics (mean-value model)

State: θ, ω, p_m (plenum after the throttles), p_b (boost after the intercooler, upstream of the throttles), I_idle (idle PI integrator), plus discrete limiter, fuel-cut and engine_on flags. Dyno and pedal states are listed in the architecture.

### 4.1 Crank
J·dω/dt = T_ind − T_fric − T_pump − T_load + T_start, dθ/dt = ω

- J = 0.20 kg·m² (estimated ±50 %).
- T_fric = f_fade(N)·FMEP(N)·V_d/(4π), with FMEP = c0 + c1·N_k + c2·N_k² and N_k = N/1000. f_fade(N) = min(1, max(N, 0)/30). It is 1 at and above 30 rpm, and **0 for N ≤ 0** (rev 4, R3b E-low-2): an RK4 stage may evaluate at ω < 0 before the substep-end clamp, and friction must not then add torque.
- **T_pump (I1 form, L3)**: T_pump = max(0, p_amb − p_m)·V_d/(4π). This is the throttling loss only. There is no exhaust back-pressure term and no positive pumping work under boost; disclosed in §6.
- T_start = 60 N·m while ignition = start and N < 400 rpm, else 0.
- **ω clamp (rev 3, R3 E-d)**: at the end of **every integrator substep**, if the integrated ω_u < 0, set ω = 0 and hold θ for that substep (Δθ = 0, so θ never decreases, even inside a tick). Add ½J·ω_u² to W_clamp (§7 D4). Also, if a substep's integrated Δθ would be negative while ω_u ≥ 0 (possible only through negative stage values), Δθ = 0 for that substep. The integrator restarts from ω = 0 at the next substep, so a stalled engine with net torque ≤ 0 stays at ω = 0. The rule is the same whatever n_sub is (ADR-001 rev 3 §5.1).

**4.1a Ignition, engine_on and the starter (rev 5, contract C2.15 defaults confirmed).** Ignition is a driver input: 0 off, 1 start, 2 run. The core never changes it.
- engine_on becomes **true** when ignition becomes start. It stays true in run and becomes **false** when ignition = off. It is hashed as a discrete flag (ADR-001 §7.2 row 9).
- A **stall** in run (ω reaches 0 with net torque ≤ 0, §4.1 clamp) keeps engine_on true, the way a car's key stays on. Fuel is not cut, but with ω = 0 there is no cylinder flow and so no torque. The engine restarts only through start.
- **start → run** happens only by driver input. The starter gives T_start = 60 N·m while ignition = start and N < 400 rpm, so it cuts out above 400 rpm and cuts back in if N falls below 400 while still in start. Holding start therefore never drives the engine above 400 rpm by itself.
- The idle PI's low-speed rule (§4.4) covers cranking and stalls.

### 4.2 Air path
Constants: R = 287 J/(kg·K), γ = 1.4, T_c = 313 K, V_m = 2.5 L, √(R·T_c) = 299.7 m/s.

**Flow function, regularised.** For a pressure ratio r ∈ [0, 1] (downstream/upstream):
- r ≤ r_c = 0.5283 (choked): Ψ = Ψ_c = √(γ·(2/(γ+1))^((γ+1)/(γ−1))) = 0.6847.
- r_c < r < r_lin: Ψ = √( 2γ/(γ−1) · (r^(2/γ) − r^((γ+1)/γ)) ) (isentropic).
- r_lin ≤ r ≤ 1, with r_lin = 0.98: Ψ = Ψ(r_lin)·(1 − r)/(1 − r_lin) = 0.19785·(1 − r)/0.02.
- Ψ is continuous everywhere, and C¹ at the choke point (the isentropic slope is 0 there). At r_lin the slope jumps from −4.95 to −9.89 (a kink; listed in §5.3). Max |dΨ/dr| = 9.892.
- Why: the isentropic Ψ has dΨ/dr → −∞ as r → 1, which makes the plenum ODE arbitrarily stiff. The linear band is a standard numerical regularisation, not measured physics. Its effect on steady WOT plenum pressure is −0.36 % (169.54 vs 170.15 kPa at 4,400 rpm), absorbed by the η_v calibration.

**Throttle flow, both directions (reverse-flow rule).** With A_eff = α·A_max + A_idle:
- p_m ≤ p_b (forward): ṁ_thr = A_eff · p_b/√(R·T_c) · Ψ(p_m/p_b).
- p_m > p_b (reverse): ṁ_thr = −A_eff · p_m/√(R·T_c) · Ψ(p_b/p_m).
- In the linear band both expressions reduce to ṁ_thr = A_eff·k·(p_b − p_m)/√(R·T_c), with k = 9.892, so ṁ_thr and its derivative are continuous through r = 1. Reverse flow uses T_c for both directions (temperature not tracked).

**Cylinder flow.** m_cyc = η_v(N)·p_m·V_d/(R·T_c) [kg of air per 720° per engine]; ṁ_cyl = m_cyc·ω/(4π). η_v(N) is interpolated **linearly in rpm** between the table knots and held constant outside [600, 8,000] rpm (rev 5 confirms the C2.15 default).

**Plenum.** dp_m/dt = (R·T_c/V_m)·(ṁ_thr − ṁ_cyl). Safety floor p_m ≥ 1 kPa (`plenum_pressure_floor`). It should not be reached: overrun p_m at 8,000 rpm with the base bypass is ≈ 3.4 kPa, and from rev 7 the idle bypass never closes below A_min (§4.4), so the plenum is never sealed. With the throttle shut and only A_min open, the steady plenum pressure at speed N is p_m ≈ A_min·p_b·Ψ_c·R·T_c / (√(R·T_c)·η_v·V_d·N/120). This is about **1.84 kPa at 8,000 rpm** and 1.64 kPa at the 9,000 rpm overspeed limit (η_v 0.66, p_b = p_amb, choked). So the floor cannot be reached at steady state below the overspeed fault. The model cannot hold such a state today, because the dyno only absorbs. Revisit this when a drivetrain can hold the engine above idle on a closed throttle. If any right-hand-side evaluation sees p_m < floor, the model is outside its domain. Then, per ADR-001 rev 3 §5.1 (R3 E-c): the tick is rejected, the state stays at the end of the previous tick, `sim.fault` = `plenum_floor` is set, and the run stops. p_m is never silently clamped to the floor.

**Boost (lumped turbos).** dp_b/dt = (p_b,ss − p_b)/τ_t
- p_b,ss = p_amb + Δp_wg · min(1, (ṁ_cyl/ṁ_ref)²), Δp_wg = 0.69 bar, ṁ_ref = 0.122 kg/s.
- τ_t = 1.5 − 1.1·min(1, ṁ_cyl/ṁ_ref) [s].
- **Mass conservation (disclosed):** the p_b equation is a first-order lag, **not** a mass balance. The 3.5 L upstream volume (intercooler and piping) is not tracked. So:
  - (a) Spool-up does not have to fill that volume. The real compressor must supply about V_up·Δp_wg/(R·T_c) = 2.7 g extra, about 17 ms of WOT flow at 4,400 rpm. The model omits it.
  - (b) Air drawn by the throttle does not deplete p_b.
  - (c) Reverse flow leaves the plenum and is not added upstream.
  These are acceptable for ENG-001 because the lag time constants (0.4–1.5 s) are themselves estimates. They must not be used for mass-flow validation.
- Each turbo carries ½ṁ_cyl. Turbo shaft speed is illustrative: n_t = 180,000 rpm · √(max(0, p_b − p_amb)/Δp_wg).

### 4.3 Combustion torque (L1)
- T_ind = η_i(p_m) · m_cyc · Q_LHV / (AFR(α) · 4π) × (1 − fuel_cut). This is one formula at all speeds; it does not divide by ω.
- η_i = 0.30 + 0.06·clamp((p_m − 30 kPa)/(p_amb − 30 kPa), 0, 1).
- AFR = 14.7 for α ≤ 0.7, 12.0 for α ≥ 1.0, linear between.
- fuel_cut = 1 when engine_on is false, or the limiter is active (cut at N ≥ 8,000, restore at N ≤ 7,850; evaluated at tick boundaries).
- No deceleration fuel cut (Nissan's strategy unknown): on overrun T_ind stays small but positive (§6).
- Per-cylinder pulses are not in the solver. Spark events are still logged per cylinder.

### 4.4 Idle control (generic PI, not Nissan's strategy)
- Active when engine_on, α < 0.02, dyno mode = none and 300 rpm ≤ N < N_target + 500 rpm. Otherwise inactive, as follows.
- **Low speed (stall rule; rev 5, lead ruling: start or run)**: while N < N_stall with ignition = start or run, the PI is inactive. **I_idle := 0 on every such tick**, and A_idle = A0, the base steady bypass. N_stall = `idle_pi_stall_rpm` = 300 rpm (data/, status estimated, basis: design choice; rev 6, R3d E-low-5).
  - **Precedence (rev 6, R3d E-low-4, lead ruling)**: the low-speed reset **wins over the frozen cases** below. With N < N_stall, I_idle := 0 even if α ≥ 0.02 or dyno mode ≠ none. The only exception is the test hook `--freeze-idle-pi` (hook 12), which freezes I_idle **and** A_idle at the fixture's values in every case, including below N_stall.
  - Why reset rather than hold: at N < 300 the error is 650–950 rpm, so held or integrating, I_idle would carry wind-up into the restart. Reset is also stateless: it needs no extra hashed flag, and repeated crossings near 300 rpm only re-zero it.
  - **Size of the cranking wind-up without the rule (rev 6, R3d E-low-2, corrected)**: K_i·e ≈ 4.0e-7 × 800 = 3.2e-4 m²/s, with a mean error of about 800 rpm over a 0 → 300 rpm crank. The upward range is A_idle,max − A0 = 1.013e-4 m².
    - A nominal crank reaches 300 rpm in 30–45 ms and would wind up about **1e-5 m²** (10–14 % of the range).
    - A slow restart, for example 0.25 s under a weak start or a load, would wind up about **80 %** (the slowest crossing in the reviewer's model, 216 ms, gives 68 %).
    - Rev 5's "about half its range in 0.2–0.3 s" was wrong and is withdrawn. The reason to apply the rule in start as well is the slow restart; for a nominal crank the effect is small.
  - **Review evidence (R3d, independent model)**: the unloaded net torque is +30 … +153 N·m over 100–600 rpm, so cranking crosses 300 rpm once (30–216 ms). Overrun from 8,000 rpm never drops below 718 rpm. The switch cannot chatter: the bypass area acts only through dp_m/dt, and under external load there is at most one step of frozen I. **No hysteresis is needed in I1b**; recheck when a drivetrain load arrives.
  - **Hand-back on restart (rev 7)**: start cranks the engine through N_stall. The first tick with N ≥ N_stall starts with I_idle = 0. At N = 300 rpm (e = 650 rpm), the unsaturated demand is u = A0 + K_p·e + I_idle = 1.87e-5 + 1.3e-4 = 1.49e-4 m², which is above A_idle,max with e > 0. So the anti-windup rule below holds I_idle at **0** on that tick, and A_idle = A_idle,max.
    - The bypass starts fully open and closes as N approaches 950 rpm. I_idle starts integrating once u drops below A_idle,max, which is above 443.5 rpm (e < (A_idle,max − A0)/K_p = 506.5 rpm).
    - Rev 6 gave an end-of-tick I_idle = K_i·e·dt = 2.6e-7 m² here (R3d E-low-3). Rev 7 replaces that.
    - Calculator (rule rev7, engine_off with 1.5 s in start, then run): hand-back at tick 31 (start-of-tick N = 304.5 rpm) with I_idle = 0 and A_idle = 1.2e-4 m². The speed peaks at 1,402 rpm (rev 6 rule: 1,356 rpm), stays below N_target + 500, and settles at 950.000 rpm with p_m 26.129 kPa and p_b 101.412 kPa, the same as rev 6.
  - The starter still adds T_start below 400 rpm, and the driver moves ignition to run.
  - Integrated evidence (vss-build, I1b, rev 6 rule; engine_off, 1.5 s in start, then run): I_idle stays exactly 0 while cranking below 300 rpm, and A_idle = A_max at hand-back. It settles at 950.000 rpm with p_m 26.129 kPa and p_b 101.412 kPa. The 968 rpm peak vss-build reported for rev 6 is the run-phase peak, measured from t = 1.5 s. Over the whole run, start included, the calculator's rev-6 peak is 1,356 rpm. Under rev 7 (vss-build, I1b freeze 2, 2026-12-30), the run-phase peak is 970.4 rpm. The whole-run peak is 1,402.30 rpm at tick 306, during start, and agrees with the calculator's 1,402.2 rpm. The query is closed.
- **Other inactive cases** (α ≥ 0.02, dyno mode ≠ none, N ≥ N_target + 500 rpm, engine_on false), when N ≥ N_stall or ignition = off: I_idle frozen, A_idle = clamp(A0 + I_idle, A_min, A_idle,max).
- **Active (rev 7)**: e = N_target − N; u = A0 + K_p·e + I_idle (with I_idle from the previous tick).
  - **Anti-windup (clamping, conditional integration; same form as the dyno PI, §4.5)**: if (u ≥ A_idle,max and e > 0) or (u ≤ A_min and e < 0), then I_idle is held. Otherwise I_idle ← clamp(I_idle + K_i·e·dt, A_min − A0, A_idle,max − A0).
  - A_idle = clamp(A0 + K_p·e + I_idle, A_min, A_idle,max), with the updated I_idle.
  - Rev 6 had I_idle ← clamp(I_idle + K_i·e·dt, −A0, A_idle,max − A0) without the hold, and a lower bound of 0 on A_idle.
- N_target = 950 rpm; A0 = 1.87e-5 m² (steady bypass at 950 rpm); **A_min = 1.0e-5 m²** (`idle_bypass_area_min`, rev 7); A_idle,max = 1.2e-4 m²; updated once per tick, zero-order hold. The stall rule's A_idle = A0 and `--freeze-idle-pi` are unchanged. **0 < A_min < A0 < A_idle,max** (all strict; contract C2.23) is a load-time check on the parameter file. A_min = 0 is refused, because it is the F-1 condition. **Loaded state (R3f-L1)**: a state file whose I_idle lies outside [A_min − A0, A_idle,max − A0] is refused at load, with a message naming that range. No state reachable under rev 7 lies outside it.
- **Why A_min, and its value (rev 7, F-1).**
  - Physics: a real RB26 never seals the plenum. The closed throttle plates leak, and the idle-air bypass has a minimum opening. Neither value is in any read source, so A_min is **estimated**: a design choice sized with the calculator below. No source for a throttle leakage area was searched in E7.
  - On overrun the P term saturates: with K_p·e below A_min − A0, A_idle = A_min, and the anti-windup holds I_idle, so the bypass reopens smoothly as N falls toward 950 rpm. This behaves like an IAC dashpot, without modelling one.
  - Quasi-steady plenum pressure with the throttle shut is p_m ≈ 26.1 kPa × (A_idle/A0) × (950 · η_v(950))/(N · η_v(N)). That gives about 8.6 kPa at the band edge (1,450 rpm) with A_min, and 3.4 kPa at 8,000 rpm with A0.
  - Sizing sweep, rule rev7, cases F1, F1-noOff, D1, D2 and D3:

    | A_min [m²] | A_min/A0 | Idle N, p_m | Worst min p_m | Faults | Lowest rpm while running (undershoot) | Latest return to 950 ± 50 |
    |---|---|---|---|---|---|---|
    | 4.0e-6 | 0.21 | 950.00, 26.13 kPa | 5.50 kPa (D1) | 0 | 862 | 6.857 s |
    | 6.0e-6 | 0.32 | 950.00, 26.13 | 5.64 (D2) | 0 | 871 | 6.872 s |
    | 8.0e-6 | 0.43 | 950.00, 26.13 | 5.64 (D2) | 0 | 880 | 6.885 s |
    | **1.0e-5** | **0.53** | 950.00, 26.13 | **5.64 (D2)** | 0 | **889** | **6.500 s** |
    | 1.2e-5 | 0.64 | 950.00, 26.13 | 5.64 (D2) | 0 | 900 | 6.553 s |
    | 1.4e-5 | 0.75 | 950.00, 26.13 | 5.64 (D2) | 0 | 911 | 6.632 s |

  - Above 6e-6 m², the worst plenum pressure is no longer set by A_min at all. It comes from the high-speed overrun after D2 and D3 (about 6,700 rpm, bypass frozen near A0, as in rev 6).
  - A larger A_min cuts the undershoot but leaves the PI less downward authority (A0 − A_min). 1.0e-5 m² keeps 47 % of A0 downward and cuts the worst undershoot to about a third of rev 6 (61 rpm against 185 rpm).
- **F-1 evidence (calculator, rev 7 against rev 6; all cases from idle_warm, A_min = 1.0e-5 m², J = 0.20 kg·m²).**

  | Case | Rule | Fault | Min p_m | At rpm | Lowest rpm while running | Back within 950 ± 50 from |
  |---|---|---|---|---|---|---|
  | F1: cs 3,000 rpm + α 0.6 at 0.5 s, α 0 at 2.5 s, dyno none at 3.0 s, ignition off at 4.0 s | rev 6 | **plenum_floor, tick 4,090** | 1.00 kPa | 767 | — | — |
  | | rev 7 | none; coasts to 0 rpm, p_m returns to 101.4 kPa | 9.46 kPa | 2,654 | — | — |
  | F1 without ignition off | rev 6 | none | 1.58 kPa | 944 | 772 | 4.730 s |
  | | rev 7 | none | 9.46 kPa | 2,654 | 898 | 4.267 s |
  | D1: α 1 for 100 ms at 0.5 s | rev 6 | none | 1.51 kPa | 944 | 765 | 2.422 s |
  | | rev 7 | none | 10.75 kPa | 1,204 | 889 | 1.956 s |
  | D2: α 0.3 for 2 s at 0.5 s | rev 6 | none | 1.59 kPa | 944 | 773 | 6.112 s |
  | | rev 7 | none | 5.64 kPa | 6,697 | 901 | 5.490 s |
  | D3: α 1 from 0.5 to 3.5 s (limiter), release | rev 6 | none | 1.59 kPa | 944 | 774 | 7.121 s |
  | | rev 7 | none | 5.67 kPa | 6,702 | 901 | 6.500 s |
  | D3, then ignition off at 4.0 s | rev 7 | none; coasts to 0 rpm | 5.67 kPa | 6,702 | — | — |
  | D5: ignition off at 3,000 rpm | rev 7 | none; coasts to 0 rpm | 10.83 kPa | 2,355 | — | — |
  | Ignition off at idle | rev 7 | none; coasts to 0 rpm | 26.13 kPa | 950 | — | — |

  - With rev 7, every case stays at least 5.6 times above the 1 kPa floor. D1 returns to 950 ± 50 rpm 1.36 s after the tap ends, inside its 3 s shape criterion.
  - Ablation (same output file): A_min alone removes the fault but undershoots to 854–866 rpm. Anti-windup alone undershoots to 847–856 rpm, and the bypass still closes to 0, with a minimum p_m of 2.0–2.1 kPa. Both together give the rev-7 rows.
  - Idle and calibration anchors are unchanged. Warm idle is 950.000 rpm with p_m 26.129 kPa under both rules, because A_idle = A0 + I_idle ≈ A0 > A_min there. C1 and C2 (WOT) are unaffected: the PI is inactive at α ≥ 0.02 and A_idle sits near A0, which is negligible against α·A_max. A0 is unchanged, because the steady-state calculator has no A_min term to change. λ_max and n_sub are unchanged, because A_idle,max is unchanged.
  - **Cross-check against the implementation (rule rev6)**: the calculator matches vss-build's I1b traces (build/i1b/probe/, frozen build i1b-clean; not committed) tick by tick:
    - D1 probe (tap at t = 0): 5,000 ticks, max |Δrpm| = 0.0000, max |Δp_m| = 0.00 Pa, max |ΔA_idle| = 6e-18 m²;
    - F-1 reproduction: 4,089 accepted ticks, the same maximums (|ΔA_idle| = 1e-17 m²), and the fault on the next tick.
    So the rev-7 numbers come from a model the build is known to match.
  - **Rev-7 build (vss-build, I1b freeze 2, 2026-12-30)**: the rev-7 build matches the calculator on every case in the evidence table above, for minimum p_m, lowest speed and return time. No case faults, A_idle ≥ A_min on every tick, and idle_warm is unchanged (950.000 rpm, 26.129 kPa). Return times differ by up to 1 ms only because vss-build reports the end time of the last out-of-band tick.

### 4.5 Dynamometer load
`none` (0) · `constant_torque` (T_set, ramped over 0.2 s, applied while ω > 0) · `constant_speed` (PI below) · `fan` (k_fan·ω², 392 N·m at 4,400 rpm by default). Absorb only: T_load ≥ 0, and T_load = 0 whenever ω = 0.

**Setpoint meaning and units (rev 5, contract C2.15 defaults confirmed).** `in.dyno_setpoint` is converted to SI by the dyno component when it is applied, and the hash stores the SI value (ADR-001 §7.2 row 7):

| Mode | Setpoint means | Stored (SI) |
|---|---|---|
| constant_torque | T_set [N·m] | T_set [N·m] |
| constant_speed | N_set [rpm] | ω_set = 2π·N_set/60 [rad/s] |
| fan | T_ref [N·m], the absorbed torque at the fixed reference speed N_ref = 4,400 rpm | k_fan = T_ref/ω_ref² [N·m·s²/rad²], ω_ref = 460.767 rad/s. The default T_ref = 392 N·m gives k_fan = 1.846390e-3. |

- **Mode entry (rev 6, contract C2.18)**: entering a mode resets the stored setpoint to that mode's default, because a stored SI value from another mode has no meaning in this one.

  | Mode entered | Stored setpoint after entry | Also on entry |
  |---|---|---|
  | none | 0 | — |
  | constant_torque | T_set := 0 N·m | the ramp restarts (r := 0) |
  | constant_speed | ω_set := ω at the end of the previous tick (bumpless) | I := 0 |
  | fan | k_fan for T_ref = 392 N·m at 4,400 rpm (1.846390e-3) | — |

  - Commands keep submission order. A setpoint submitted **before** the mode command in the same tick is overwritten by the reset, so fixtures, the CLI scenario helper and the UI send `dyno_mode` first.
  - Entering constant_speed with no new setpoint holds the entry speed. With I := 0, the first tick has u = K_p·0 + 0 = 0, and the integrator then builds the holding torque.
  - Integrated check (vss-build, I1b): re-entering constant_speed at 6,800 rpm under WOT with no setpoint holds 6,800.000 rpm.
- **constant_torque ramp**: the ramp restarts only on entry to constant_torque. It runs r = min(1, t_since_entry/0.2 s) and T_load = r·T_set, always using the **current** setpoint. A setpoint that arrives after entry uses the current r; it does not restart the ramp (lead, C2.18).
  - A setpoint change during the ramp rescales it, with no restart.
  - A change after the ramp is a step in T_load at that tick (§5.3 row 15).
  - r is the hashed load-ramp progress (ADR-001 §7.2 row 10).

**`constant_speed` PI (rev 3, R3v N-5).** A generic test-bench controller, not a model of a real dynamometer. It is sampled once per tick (ZOH) and reads ω from the end of the previous tick.
- Error e_k = ω_k − ω_set [rad/s], with ω_set = 2π·N_set/60.
- Unsaturated demand u_k = K_p·e_k + I_k. Output T_load,k = clamp(u_k, 0, T_max), held for the whole tick.
- **Anti-windup (clamping, conditional integration).** If (u_k ≥ T_max and e_k > 0) or (u_k ≤ 0 and e_k < 0), then I_{k+1} = I_k. Otherwise I_{k+1} = clamp(I_k + K_i·e_k·dt, 0, T_max). So the integrator never leaves [0, T_max], and it does not integrate while the output is saturated in the direction of the error. During a run-up from below the setpoint, I stays at 0.
- **Mode entry and setpoint changes (rev 4, R3b E-low-1)**:
  - Switching to `constant_speed` from another mode sets I := 0.
  - Changing N_set while already in `constant_speed` **keeps I**. This is a bumpless transfer: the load torque that held the old speed is the starting point for the new one.
  - The anti-windup above still bounds I to [0, T_max], whatever the setpoint history.
  - The integrator is carried and hashed state (ADR-001 §7.2 row 7).
- Constants (core constants of `dyno.absorber@1`, recorded in the package version; not vehicle data):
  - K_p = 21.6 N·m/(rad/s);
  - K_i = 720 N·m/(rad/s·s);
  - T_max = 600 N·m.
  - They come from J·s² + K_p·s + K_i with ω_n = 60 rad/s, ζ = 0.90 at J = 0.20 kg·m². The discrete proportional pole is 1 − K_p·dt/J = 0.89, which is well inside the unit circle.
- Check (`engineering/calc/ENG-001_dyno_pi.ps1`, constant WOT torque with no boost lag, which is the worst case for overshoot; FMEP friction; 8 RK4 substeps), from 950 rpm:

  | Setpoint, T_e | J = 0.20 | J = 0.10 | J = 0.30 | No anti-windup, J = 0.20 |
  |---|---|---|---|---|
  | 4,400 rpm, 392 N·m | +109 rpm, settles in 0.27 s | +123 rpm, 0.16 s | +101 rpm, 0.37 s | +2,823 rpm |
  | 6,800 rpm, 289 N·m | +65 rpm, 0.57 s | +73 rpm, 0.31 s | +60 rpm, 0.83 s | trips 9,000 rpm guard at 0.77 s |
  | 8,000 rpm, 260 N·m | +48 rpm, 0.79 s | +54 rpm, 0.41 s | +45 rpm, 1.17 s | trips guard at 0.89 s |
  | 4,400 rpm, 450 N·m | +128 rpm, 0.24 s | +144 rpm, 0.15 s | +118 rpm, 0.33 s | +2,796 rpm |

  Settling means staying within ±20 rpm. The integrator stays in [0, 411] N·m in every run. So V-09 C's windup signature (T_load held at 0 past the setpoint) should not occur. The real model's boost lag lowers the arrival acceleration, so overshoot should be smaller still. This is not run on the real model.
- Setpoint steps (rev 4, same calculator): the engine holds N1 for 3 s, then N_set steps to N2. "Past setpoint" is the largest excursion beyond N2 in the direction of travel. J = 0.20 kg·m², anti-windup on.

  | Step, T_e | I before step | Keep I (rev 4) | I := 0 (rev 3, for comparison) |
  |---|---|---|---|
  | 4,400 → 6,800 rpm, 289 N·m | 236 N·m | +8.8 rpm, settles 0.23 s | +64.9 rpm, 0.28 s |
  | 4,400 → 8,000 rpm, 260 N·m | 207 N·m | +4.1 rpm, 0.42 s | +48.3 rpm, 0.47 s |
  | 3,000 → 4,400 rpm, 392 N·m | 354 N·m | +22.2 rpm, 0.12 s | +109.3 rpm, 0.15 s |
  | 6,800 → 4,400 rpm, 289 N·m | 201 N·m | −18.9 rpm, 0.14 s | −3.7 rpm, 0.15 s |
  | 8,000 → 4,400 rpm, 260 N·m | 150 N·m | −19.1 rpm, 0.19 s | −5.6 rpm, 0.20 s |

  - Up-steps: keeping I removes most of the re-overshoot that R3b found.
  - Down-steps: keeping I gives a slightly larger undershoot than resetting it, but it settles faster at J = 0.20.
  - Over J ±50 % (the calculator's `-J 0.10` and `-J 0.30` runs, in the same output file):
    - up-steps with I kept stay at or below +28.5 rpm, against +44.5 to +122.9 rpm with I reset;
    - the worst down-step undershoot with I kept is −29.4 rpm (8,000 → 4,400 rpm, J = 0.30), against −21.3 rpm with I reset. Both settle within 0.33 s.
  - I stays within [0, 354] N·m in every step run.
  - The fixed-setpoint rows above are unchanged by the rev-4 f_fade form, because N > 30 rpm throughout.
- Hook 12 `--freeze-dyno-pi` (contract C2.6) holds I and T_load at the loaded fixture's values.

### 4.6 Initial states
- `engine_off`: θ = 0, ω = 0, p_m = p_b = p_amb, I_idle = 0.
- `idle_warm`: generated by the CLI from `engine_off` + start, run to steady state, stored and hashed (contract C2 Q1). Expected values: N ≈ 950 rpm, p_m ≈ 26.1 kPa, p_b ≈ 101.4 kPa.

### 4.7 Limits
θ unbounded and non-decreasing; 0 ≤ ω (> 9,000 rpm is a fault limit: `sim.fault` = `overspeed`, the run stops, same handling as the floor); p_m below the floor is a fault (§4.2); 1 kPa ≤ p_m ≤ p_amb + 1.2 bar (p_m > p_b is allowed: reverse flow); p_amb ≤ p_b ≤ p_amb + 1.2 bar; 0 ≤ α ≤ 1.

## 5. Stiffness and smoothness (H1)

### 5.1 Plenum eigenvalue
The fast mode is the plenum. Its diagonal Jacobian term is

λ = ∂(dp_m/dt)/∂p_m = −(√(R·T_c)·A_eff/V_m)·|dΨ/dr| − η_v(N)·V_d·N/(120·V_m)

The first term is the throttle term (forward flow; in the linear band the reverse branch has the same slope). The second is the cylinder term. Coupling to ω and p_b is weak (they change over 0.1–1 s), so λ approximates the stiff eigenvalue. Values come from `engineering/calc/ENG-001_steady_state.ps1` at steady operating points (WOT points use the tuned η_v):

| Point | N [rpm] | α | p_b [kPa] | p_m [kPa] | r = p_m/p_b | λ regularised [1/s] | τ = −1/λ | λ unregularised [1/s] |
|---|---|---|---|---|---|---|---|---|
| Idle (choked) | 950 | 0 | 101.4 | 26.1 | 0.258 | −5.9 | 168 ms | −5.9 |
| Part load | 3,000 | 0.03 | 111.8 | 77.7 | 0.695 | −34.9 | 28.6 ms | −34.9 |
| Part load | 3,000 | 0.10 | 126.9 | 121.6 | 0.958 | −260 | 3.85 ms | −260 |
| Part load | 1,500 | 0.10 | 105.2 | 103.8 | 0.987 | −744 | 1.34 ms | −554 |
| Part load | 3,000 | 0.30 | 130.0 | 128.7 | 0.990 | −2,179 | 0.46 ms | −2,175 |
| WOT | 4,400 | 1 | 170.3 | 169.5 | 0.995 | −7,171 | 0.139 ms | −15,825 (τ 0.063 ms) |
| WOT | 6,800 | 1 | 170.3 | 169.3 | 0.994 | −7,181 | 0.139 ms | −12,073 (τ 0.083 ms) |
| WOT | 8,000 (7,999) | 1 | 170.3 | 169.3 | 0.994 | −7,183 | 0.139 ms | −11,539 (τ 0.087 ms) |

- "Unregularised" is evaluated at its own steady point (r = 0.998–0.999 at WOT). The 6,800 rpm figure, −12,073 s⁻¹ (τ = 8.3e-5 s), reproduces the reviewer's 8.4e-5 s.
- **Global bound (regularised)**: |λ| ≤ √(R·T_c)·(A_max + A_idle,max)/V_m · 9.892 + η_v,max·V_d·N_max/(120·V_m) ≈ 7,257.9 + 67.4 ≈ **7.33e3 s⁻¹** (7,325; rev 5: η_v,max = 0.8743 is the table maximum, as the implementation uses; rev 4 quoted + 51, which used η_v at N_max. That is the tighter value, because η_v·N peaks at N_max, but the η_v,max form is the declared conservative bound. The implementation's 7,325.4 differs only by rounding of the 9.892 slope), over every reachable state (N ≤ 9,000 rpm), in both flow directions. Unregularised, |λ| is unbounded as r → 1. A WOT throttle transient passes through r = 1, so regularisation is required, not optional.
- At dt = 1 ms: |λ|·dt ≤ 7.33. Explicit RK4 is stable only for |λ|·dt ≤ 2.785 (dt ≤ 0.38 ms at the bound), so **classical RK4 at 1 ms is unstable at WOT**. The stable scheme is the architect's choice (ADR-001 rev 3 §5.1). Any scheme must stay stable and non-oscillatory for real λ ∈ [−7.33e3, 0] s⁻¹.
- The cylinder-only term (rev 1's "22 ms") is the slowest part of this eigenvalue at WOT, not the fastest.
- Other modes: turbo lag −1/τ_t ∈ [−2.5, −0.67] s⁻¹; crank ∂(T_net)/∂ω / J is of order −1 to −10 s⁻¹; idle PI is slow by design.

### 5.2 Event resolution
At 8,000 rpm the crank turns 48° per 1 ms tick. That is fine for the averaged model; events are located inside the tick by interpolation.

### 5.3 Non-smooth points (C2.1), and a smooth box for V-09
Each point lowers the observed convergence order of any one-step method when a trajectory crosses it.

| # | Feature | Location in state/input space | Kind |
|---|---|---|---|
| 1 | η_v table knots | N = 600, 1,500, 2,500, 3,500, 4,400, 5,500, 6,800, 8,000 rpm; constant outside [600, 8,000] | slope jump (C⁰) |
| 2 | AFR blend | α = 0.7 and α = 1.0 | slope jump |
| 3 | η_i blend | p_m = 30 kPa and p_m = p_amb. **The 30 kPa knot sits just above idle** (rev 2 idle p_m ≈ 26.1 kPa; R2v measured ≈ 33 kPa against the rev-1 text), so every tap from idle crosses it | slope jump |
| 4 | Boost saturation | ṁ_cyl = ṁ_ref = 0.122 kg/s (p_b,ss and τ_t) | slope jump |
| 5 | Flow function choke | r = 0.5283 | C¹ (smooth enough) |
| 6 | Flow regularisation | r = 0.98 (and 1/r = 0.98 in reverse) | slope jump |
| 7 | Flow reversal | p_m = p_b | C¹ (linear band both sides) |
| 8 | Pumping kink | p_m = p_amb | slope jump |
| 9 | Friction fade | N = 30 rpm | slope jump |
| 10 | ω clamp | ω = 0, at any substep end | state reset |
| 11 | Rev limiter | N = 8,000 (cut) / 7,850 (restore) | discrete switch with hysteresis |
| 12 | Idle PI activation | α = 0.02; N = 300 rpm (low-speed reset, rev 5); N = N_target + 500 = 1,450 rpm; dyno mode change; ignition. Rev 7: output clamps at A_min and A_idle,max, and the anti-windup hold switches on and off at those clamps | discrete switch (per tick, ZOH) |
| 13 | Idle PI saturation | A_idle = A_min or A_idle,max (rev 7; rev 9 corrects the old "0"); I_idle at its clamps | clamp |
| 14 | Idle PI itself | every tick (ZOH) | discrete-time controller |
| 15 | Dyno | constant_torque ramp ends (0.2 s); setpoint steps (any mode); constant_speed PI (ZOH), its output clamps 0/600 N·m and its integrator clamps and anti-windup switch (§4.5); T_load gated at ω = 0 | ramp end, ZOH, clamps |
| 16 | Starter | N = 400 rpm; ignition = start | discrete switch |
| 17 | Fuel cut | ignition off; limiter | discrete switch |
| 18 | Pedal | key ramp end points 0 and 1; analog steps at tick boundaries | input discontinuities |
| 19 | Plenum floor | p_m = 1 kPa | clamp (fault) |

**Smooth box** (no listed point is crossed, so the right-hand side is smooth). Validation chooses the exact sub-case.
- 2,500 < N < 3,500 rpm, 0.02 < α < 0.7, and α constant after t = 0.
- 30 kPa < p_m < 0.98·p_b (forward flow in the unregularised part of Ψ).
- **p_m < p_amb**, stated on its own (R3 E-b). It does not follow from the line above, because p_b can exceed p_amb under boost. It keeps the pumping term T_pump = (p_amb − p_m)·V_d/(4π) active and smooth, away from the kink at p_m = p_amb (point 8).
- ṁ_cyl < 0.122 kg/s.
- Dyno `constant_torque` with the setpoint already applied in the initial state (no ramp), or `fan` mode (smooth in ω).
- Idle PI inactive (α > 0.02 already guarantees this), limiter far, ignition = run.

Example to check (rev 8, VR1b V-09 A): `fan` load with T_ref bisected for about 3,000 rpm at **α = 0.025** (T_ref ≈ 185 N·m), started at that steady state, then α stepped to **0.03** at t = 0 (one input edge at t = 0 only). The rev-7 example (α = 0.05 → 0.06) runs boosted: r ≈ 0.86 and p_b ≈ 119 kPa give p_m ≈ 102 kPa > p_amb, which is outside the box. The new point stays inside at every tick end, with 25 kPa of margin to p_amb − 1 kPa and unchoked throughout (engineering/ENG-001_fx_smooth_note.md). Validation must confirm the trajectory stays inside the box. Expected order: that of the integrator for slow states, limited by the plenum scheme's order.

## 6. What this model cannot reproduce
- Crank speed ripple, torsional vibration, firing-pulse sound, cylinder-to-cylinder differences.
- Real turbo behaviour: no maps, surge, choke or wastegate dynamics; no front/rear differences; the turbo-to-cylinder split is unconfirmed.
- **Mass storage upstream of the throttles** (p_b lag is not a mass balance, §4.2): transient airflow during spool and on throttle closing is approximate; reverse-flow mass is not returned upstream.
- **Flow near p_m = p_b** follows the regularised linear law within 2 % of the pressure ratio, not isentropic flow.
- **Pumping**: throttling loss only. There is no exhaust back-pressure or turbine work, so boosted pumping work is ignored (in the real engine it is usually a loss). The η_v calibration absorbs the error at the two anchors only.
- **Overrun**: no deceleration fuel cut and no modelled dashpot. Closed-throttle p_m at high rpm (≈ 3.4 kPa at 8,000 rpm) is lower than a real engine's, and T_ind on overrun stays small but positive. From rev 7 the idle bypass never closes below A_min, an estimated leakage-plus-minimum area, and the anti-windup gives dashpot-like reopening; neither is Nissan's strategy.
- Transient torque: no fuel film, ignition-timing or knock effects; turbo lag constants are guesses.
- Torque curve between and beyond the two anchors (shape estimated).
- Thermal state: fixed charge temperature; no coolant, oil or cold start.
- Nissan ECU behaviour (idle, limiter, boost control): generic stand-ins only.
- Valve lift profile, lash and the lift at which duration is quoted.

## 7. Reference cases (for validation_engineer to adapt; not run in the app. The calculator runs D1–D3, D5 and D7: §4.4)

| ID | Kind | Setup | Expected | Tolerance |
|---|---|---|---|---|
| K1 | kinematic invariant | any θ; s, β, L_int, L_exh, θ_cam for all six cylinders at θ and θ + 720° | identical geometry; θ_cam +360° | ≤ 1e-9 m, ≤ 1e-9 rad |
| K2 | kinematics | ψ = 0, 90°, 180° | s = 0; 42.573 mm; 73.700 mm | ≤ 1e-6 m |
| K3 | phasing | sweep θ 0…720° | firing-TDC order 1,5,3,6,2,4 at 120° spacing; pairs (1,6), (2,5), (3,4) have equal s | exact order; ≤ 1e-9 m |
| K4 | valve events (BNR34) | sweep cylinder 1 | IVO 357°, IVC 597°, EVO 121°, EVC 357° cycle angle; spark 700°; one opening per valve per 720° | < 0.01° |
| C1 | calibration [CAL] | WOT, constant_speed 4,400 rpm, steady | T_brake = 392 N·m (engineer's prediction: +0.005 %) | **±1 %** (V-10, gating) |
| C2 | calibration [CAL] | WOT, constant_speed 6,800 rpm, steady | T_brake = 289.288 N·m, P = 206 kW (prediction: +0.008 %) | **±1 %** |
| C3 | consistency | any reported P | P = T·ω | exact to rounding |
| D1 | neutral tap | idle_warm, 100 ms analog α = 1, no load | rpm rises, then returns to 950 ± 50 within 3 s; vehicle speed 0 | shape only |
| D2 | neutral hold | idle_warm, α = 0.3 for 2 s | rpm plateaus below the limiter; returns on release | not validated |
| D3 | limiter | α = 1 held, no load | rpm cycles between 7,850 and 8,000 with fuel-cut events | ±20 rpm of thresholds (+ one tick of rise, ≤ 50 rpm) |
| D4 | energy balance (L2) | any run, from t₀ to t₁ | see below | \|residual\| ≤ 1e-3 · max(\|ΔKE\|, J·ω_max²/2 · 1e-3) |
| D5 | stop | ignition off at 3,000 rpm | ω reaches 0 without going negative; θ stops; θ never decreases at substep level (rev 3) | ω ≥ 0 and Δθ ≥ 0 at every substep end |
| D6 | stiffness (new) | WOT snap from idle_warm, α 0 → 1 in one tick, no load | no oscillation in p_m between ticks (p_m − p_b keeps one sign once r > 0.98 is reached, except at most one sign change); no NaN | 0 violations |
| D7 | overrun and ignition off (rev 7, I1b F-1) | idle_warm; at 0.5 s dyno constant_speed (mode first) with setpoint 3,000 rpm and α 0.6; α 0 at 2.5 s; dyno none at 3.0 s; ignition off at 4.0 s; run 12 s. Also the same without ignition off, and D1–D3 | no fault, so p_m never reaches the 1 kPa floor (the physical requirement); p_m ≥ 5 kPa throughout is a **calculator regression bound** (calculator: ≥ 9.46 kPa in D7, ≥ 5.64 kPa in D1–D3); A_idle ≥ A_min on every tick; with ignition off ω reaches 0; without it the engine returns to 950 ± 50 rpm (calculator: lowest 898 rpm) | p_m and A_idle: exact bounds; rpm: shape only |

**D4 energy balance (L2).** ½J·(ω(t₁)² − ω(t₀)²) = W_ind − W_fric − W_pump − W_load + W_start − W_clamp
- W_x = Σ_ticks ∫ T_x·ω dt, evaluated with the **same quadrature the integrator uses for ω**. With a Runge–Kutta scheme of stages s and weights b_s, run as n_sub substeps of h = dt/n_sub: W_x,tick = Σ_substeps h·Σ_s b_s·T_x,s·ω_s. With a different scheme, use the scheme's own weights at the points where it evaluates the torques.
- W_clamp = Σ ½J·ω_u² over every **substep** where the unclamped end-of-substep speed ω_u < 0 was set to 0 (rev 3, R3 E-d). It is the energy the clamp discards. The work terms of a clamped substep are still summed with the integrator's weights, so the balance closes up to quadrature error.
- The residual is the integrator's quadrature error. It is O(dt²) per step for the ω product, not zero by construction. The tolerance above is [INT].

Calibration cases (C1, C2) use the data the model was fitted to: they show the fit, not validity. No independent validation trace exists, so dynamic accuracy is **unsupported**.

## 8. Research log (M6, user request 2026-12-29)

Rev 11 additions (accessed 2026-12-31, read through a web-fetch tool, text only):
- **DSP1**: DSPORT, "CDS TECH: 34DD for RB26", Michael Ferrara, 30 Jan 2025, https://dsportmag.com/the-tech/cds-tech-34dd-for-rb26-club-dsports-34mm-diameter-dlc-valvetrain-welcomes-ultra-high-lift-cams-to-rb26/ . It says: "The included valve angle of 46-degrees is still on par with more modern 4-valve engines like the 4B11 (47 degrees)". The context is the original RB26 head, but the page does not say "stock". It also gives an OEM bucket diameter of 31 mm.
- **DSP2**: DSPORT, "Quick Tech | RB26 Cylinder Head and Valvetrain Survival Guide: Part 1", Michael Ferrara, 20 Jan 2022 (issue #232), https://dsportmag.com/the-tech/education/quick-tech-rb26-cylinder-head-and-valvetrain-survival-guide-part-1/ . It says: "The OEM RB26 camshafts run a base circle of 32.0mm"; nearly all high-lift aftermarket cams use 30.0 mm.
- **RBP1**: rbparts.com, "Nissan RB26DETT Camshaft Guide". A search snippet agrees on a 32 mm factory base circle, but the fetched page was empty, so it is not counted.
- DSP1 and DSP2 have the same publisher and author, so they count as one independent publisher. A web search found no other included-angle figure; only seat and underhead angles were found (MEK1 30°/45°/67°), which are different measures.

Method: every source was opened. Pages were read through a web-fetch tool (text only). The Tomei table's raw HTML was downloaded and its rowspans decoded by hand. All accessed 2026-12-29.

- **Read in full**:
  - Nissan: N1 (EN) and N2 (JA) heritage pages.
  - Enthusiast sites: GTR USA (GTU1 idle, GTU3 rough idle, GTU4 build log), Motrs (MOT1), Meksta (MEK1), JDMBUYSELL (JDM1, served as a saved copy).
  - Vendors: Haltech (HAL1), Tomei (TOM1), Wiseco listing (WIS1).
  - Trade press: EngineLabs (EL1).
- **Partly read**: Wikipedia "Nissan RB engine" (W1), first 42 % of the page, references list not reached. GTR USA engine guide (GTU2), first 80 %.
- **Not readable (HTTP 403)**: Motor-Fan (NA1), Real Street Performance (NA2), SAU forum valve-timing thread (NA3). All rev-1 citations to them are withdrawn.
- **Videos**: four YouTube teardown/rebuild pages (YT1–YT4). Only the titles were accessible; no description, channel, date or transcript came through, and video imagery cannot be watched. No value relies on a video. GTU4 is the text companion of YT2.
- **Not found in any read source**: cylinder numbering end, rotation direction, turbo-to-cylinder split, idle tolerance, limiter strategy, rod length from a second publisher, cam lift threshold.
- **Weaknesses**: the five secondary sources for bore, stroke and compression agree, but they may share an origin. Meksta claims Nissan R32 FSM figures, which could not be checked. GTR USA's 950 rpm idle is one author. The R34 centrelines come from one catalogue.

## 9. Open questions for the lead
1. Resolved by contract C2.5: idle 950 rpm and the BNR34 cam row stand (Q3, Q6).
2. Resolved: the turbo split 1–3/4–6 is accepted as provisional (estimated) and labelled.
3. Still open, not blocking: a second source for rod length and the cylinder-1 end (a Nissan service manual page or a reputable teardown with text). It will be looked for during research time.
4. New: should the dyno PI constants (§4.5) become package parameters, so that a future heavier engine can retune them? For ENG-001 they are core constants of `dyno.absorber@1`.

## 10. Handoff
- **Rev 13 (E8g)**: params rev .11, package hash 7cc4af7c…, demo H unchanged.
  - technical_artist: the lobe rebuild can go ahead (R38 L-1 is fixed): the largest convex non-penetrating lobe, r_b 16.0 mm, nose lift 7.39 / 7.10 mm.
  - validation_engineer: V-17 lobe-gap band in §3.5.
  - systems_architect and product_designer: rebind to params rev .11 (R38 I-3).
- **Rev 12 (E8f)**: params rev .10, package hash 48a0204c…, demo H unchanged.
  - technical_artist: move the valves to 23.0° per side and slim the cams to a 16.0 mm base radius (§3.5).
  - validation_engineer: the V-17 lobe-gap check uses the computed display gap (§3.5). No physics rerun; I2 freezes bind to the new hash.
  - lead: data changed at the calm point you confirmed with this task (C2.24).
- **Rev 11 (E8e)**: binds params rev .9 (hash b2c52a96…, H unchanged) and adds §3.5, no model change.
  - lead: the published RB26 valve angle (46° included, DSP1) and the stock base circle (32.0 mm, DSP2) disagree with the approved display geometry (31.5°, 48 mm). Rule whether the look follows them (§3.5 recommendation). That would need a data rev .10 at a calm point, an art fix and user approval.
  - technical_artist: §3.5 records the R32 L-A1 lobe as ESTIMATED display geometry.
  - validation_engineer: nothing to rerun.
- **Rev 10 (E8c)**: params rev .8 (text only). The package hash is now 945f606b…; I1b evidence stays bound to 22d0ed44…, and I2 freezes bind to the new hash. validation_engineer: no rerun needed (identical H, events and trace on the demo scenario).
- **Rev 9 (E8b)**: text fix in §5.3 row 13 only (R3g E8-L1). Nothing to implement or validate differently.
- **Rev 8 (E8), for all recipients**: no equation or number of the model changes.
  - The load rule is strict, 0 < A_min < A0 < A_idle,max (C2.23); the core already enforces it.
  - A loaded state with I_idle outside [A_min − A0, A_idle,max − A0] is refused at load, with a message naming the range (R3f-L1). vss-build: please confirm the core does this, or add it.
  - validation_engineer: the V-09 A example point is α = 0.025 → 0.03 (§5.3, engineering/ENG-001_fx_smooth_note.md). D7's 5 kPa is a calculator regression bound.
  - systems_architect: ADR rev 8 carries C2.22, C2.23 and R3f-L1 (A8).
  - data/: the params text for `idle_bypass_area_min` is amended to the strict rule only when the lead confirms no validation run is reading the package (C2.24). Until then the params stay at rev 2026-12-30.7, and this spec binds to that. (Done in rev 10: params rev .8.)
- **Rev 7 (I1b F-1), for all recipients**:
  - New required data parameter `idle_bypass_area_min` = 1.0e-5 m² for `ecu.basic_ice@1` (params rev 2026-12-30.7), with a load-time check 0 < A_min < A0 < A_idle,max (strict, C2.23; rev 8).
  - The idle-PI output is clamped to [A_min, A_idle,max] in every case.
  - Clamping anti-windup: hold I_idle if (u ≥ A_idle,max and e > 0) or (u ≤ A_min and e < 0), with u = A0 + K_p·e + I_idle from the previous tick. Otherwise integrate within [A_min − A0, A_idle,max − A0].
  - Nothing else changes: the stall rule (A_idle = A0, I_idle := 0), its precedence, `--freeze-idle-pi`, the frozen cases, and the ignition-off handling (frozen).
  - No hashed field is added. I_idle is still one binary64, and A_min is package data covered by the package hash.
  - vss-build: please rerun the F-1 probes and D1–D3 against §4.4's evidence table, and D7.
  - systems_architect: ADR-001 needs `idle_bypass_area_min` in the `ecu.basic_ice@1` parameter list and the `ecu.idle_area` range A_min…A_idle,max (A7).
- systems_architect (A6): the ω clamp at each substep (§4.1), the floor and overspeed fault handling (§4.2, §4.7) and the dyno PI state (§4.5) are aligned with ADR-001 rev 6. Rev 5 and rev 6 add no hashed field: the stall rule is stateless, and the fan setpoint is stored as k_fan in the existing setpoint slot. Rev 4 changes no hashed field: I is still one binary64; only its reset rule changed.
- implementation_engineer (vss-build, I1b): rev 6 adds the data parameter `idle_pi_stall_rpm` (300) for `ecu.basic_ice@1`, the low-speed precedence over the frozen cases, `--freeze-idle-pi` winning in every case, and the C2.18 mode-entry defaults (already implemented). Rev 5 still applies: idle PI inactive at N < 300 rpm in start or run, with I_idle := 0 each such tick (§4.4). It also fixes the fan setpoint as T_ref at 4,400 rpm, stored as k_fan (§4.5), and confirms the other C2.15 defaults. Rev 4 still applies: setpoint changes keep I, and f_fade uses max(N, 0) in every RK4 stage.
- validation_engineer: §4.5 now specifies the dyno PI and its anti-windup, for V-09 C (R3v N-5). The smooth box now states p_m < p_amb separately. D4 sums W_clamp per substep. D5 checks θ at substep level.
- implementation_engineer (I1b, after review): §4 is complete as written; data/ is read-only.
- delivery_reviewer (vss-review): review rev 6 (R3d lows, C2.18).
