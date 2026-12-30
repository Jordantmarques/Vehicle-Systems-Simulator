# ENG-001 | Pre-registered case V-15: overrun plenum margin (spec defect F-1) — validation_engineer

- Written 2026-12-30, **before** engineering rev 7 (E7) and before any I1b validation run. To be folded into the cases file as V-15 in draft 2.9; until then this file is the pre-registration. Draft 2.8 (ENG-001-V9) is frozen under review and is not edited for this.
- Bound to: contract C2.20, engineering rev 6 §4.2 (plenum floor, overrun statement), §4.4 (idle PI), §5.3 D1–D3; the I1b review record "I1b freeze 1 … F-1" (project/changes/ENG-001.reviews.md). LF (C2.19).
- **Status:** NOT RUN (I1b; held until E7 and the I1b re-freeze). **Mode:** headless, ship build and test build. **Package:** BNR34. **Initial state:** FX-IDLE (`idle_warm`). **dt** 1 ms, default n_sub. Every run lasts 10 s. Signals per tick from trace.csv (`p_m_Pa`, `rpm`, `A_idle_m2`, `I_idle_m2`, `engine_on`); fault from run.json and the exit code (7 = halted by a fault).

## Margin (gate p_gate), derived from the spec

- p_floor = `plenum_pressure_floor` in data/ (1,000 Pa at params rev 2026-12-30.6). Reaching it on any right-hand-side evaluation is a `plenum_floor` fault (spec §4.2).
- The spec's stated design intent (§4.2, §6): with the throttle closed and the **base** bypass A0, the plenum settles at ≈ 3.4 kPa at 8,000 rpm, the lowest steady overrun pressure the model is meant to reach; it "should not be reached" otherwise. I reproduced 3.44 kPa from the §4.2 equations (validation's own model, see Evidence).
- **p_gate = p_floor + ½·(p_ss,min − p_floor)** with p_ss,min = 3.4 kPa: **p_gate = 2.2 kPa.** It keeps at least half of the spec's intended headroom above the floor during transients, so a run that only just misses the fault still fails.
- p_m is checked at every **tick end** (trace). Substep and stage values are covered by the core's fault guard (no fault allowed).
- If E7 changes p_floor or the 3.4 kPa statement, p_gate is re-derived by the same formula and recorded **before** the run. It is not tuned to results.

## Sub-cases

| Sub | Schedule (t in s; `in.dyno_mode` always stamped before `in.dyno_setpoint`, C2.18) | Expected | Label |
|---|---|---|---|
| a | **F-1 sequence.** 0.5: dyno constant_speed, setpoint 3,000 rpm; 0.5–2.5: `in.accelerator_analog` = 0.6, then 0; 3.0: dyno none; 4.0: `in.ignition` = 0 (off). | Runs 10 s with **no fault** (exit 0, no fault in run.json). p_m ≥ p_gate on every tick. Reported: min p_m and its tick, min rpm. | [IND] (spec §4.2 floor) / [INT] p_gate |
| a2 | **Ignition-off sweep** (validation addition). As a, with ignition off at t_off = 3.00 + 0.05·j s, j = 0…40 (3.0–5.0 s): 41 runs. | Every run: no fault, p_m ≥ p_gate on every tick. Reported: the minimum over all runs and its t_off. | [IND] / [INT] |
| b | **D1 overrun.** α = 1 over [0.5, 0.6), then 0. | No fault; p_m ≥ p_gate on every tick; reported min p_m, min rpm. | [INT] |
| c | **D2 overrun.** α = 0.3 over [0.5, 2.5), then 0. | As b. | [INT] |
| d | **D3 overrun.** α = 1 over [0.5, 4.0) (limiter active), then 0. | As b. | [INT] |
| e | a–d repeated with `--n-sub 1` (test build, hook 14). | As a–d. | [INT] |

- **Why a2:** in validation's model of spec rev 6, the floor is reached only when ignition goes off within a window of about 0.1–0.15 s after the overrun enters the idle band. There the PI has already wound I_idle to −A0 with A_idle = 0, and engine_on false then freezes them. A single t_off can miss that window once E7 changes the timing, so a2 sweeps it.
- **FAIL owner:** vehicle_engineer if the spec's equations reach the floor; implementation_engineer if the core departs from the spec (§0 default owners).

## Evidence (validation's independent model, not the code)

My R3d awk model of spec rev 6 (RK4, n_sub 8, ZOH per tick, the regularised Ψ, idle PI per §4.4 with the C2.20 freeze at engine_on false) is at C:\Users\jorda\AppData\Local\Temp\claude\s\211833249529\scratchpad\f1.awk, outside the project. It uses an approximated sequence: release from 3,000 rpm with the throttle closed, then ignition off.
- It reproduces F-1: ignition off 1.2–1.3 s after release gives p_m < 1 kPa (fault) 0.18 s later. Off at 1.1 s or at 1.35 s or later does not.
- In rev 6, D1-, D2- and D3-like overruns dip to **1.51–1.52 kPa**, which matches vss-build's "~1.5 kPa". All of them fail p_gate.
- With a hypothetical fix that keeps A_idle ≥ A0, the minima are 12.8 kPa (D1), 2.54 kPa (D2), 3.18 kPa (D3) and 7.9 kPa (F-1). All pass p_gate, the tightest by 0.34 kPa. This only shows that p_gate is reachable. It does not presume E7's fix.
- **Correction to R3d:** my R3d overrun check reported only the minimum speed (718 rpm or more). It did not track p_m, so it missed F-1.

## Amendment 1 (engineering rev 7 as amended by E7b, ENG-001-E7b ad3d85ca…; written before any I1b run)

- **p_gate is unchanged: 2.2 kPa.** E7b keeps p_floor = 1,000 Pa and the §4.2 statement "≈ 3.4 kPa at 8,000 rpm with the base bypass". I recomputed it from the rev-7 data: 26.13 kPa × (950 · η_v(950)) / (8,000 · η_v(8,000)) = 26.13 × (950 · 0.7311) / (8,000 · 0.66) = 3.44 kPa. Sub-cases a–e stand as written. No threshold is moved.
- **New sub-cases from the spec** (rev 7 §4.4 and §7 D7). They take the spec's own tolerances, and they are added to a–e, not substituted:

| Sub | Schedule | Expected | Label |
|---|---|---|---|
| f | **D7 as specified.** idle_warm; 0.5: dyno constant_speed (mode first), setpoint 3,000 rpm, α 0.6; 2.5: α 0; 3.0: dyno none; 4.0: ignition off; run **12 s**. f2: the same without ignition off. f3–f5: spec D1 (α 1 over [0.5, 0.6)), D2 (α 0.3 over [0.5, 2.5)), D3 (α 1 over [0.5, 3.5)), 12 s each. | No fault. **p_m ≥ 5 kPa** on every tick. **A_idle ≥ A_min = 1.0e-5 m²** on every tick (exact). f: rpm reaches 0, and rpm never goes negative. f2–f5: the last 1 s lies within 950 ± 50 rpm (shape). Reported against the calculator: min p_m (f 9.46, f3 10.75, f4 5.64, f5 5.67 kPa) and the lowest rpm while running (f2 898, f3 889, f4 901, f5 901). | [IND] spec D7 (5 kPa is the spec's bound; it is calculator-derived, see R3f) |
| g | **Hand-back (rev 7 §4.4).** engine_off; ignition start for 1.5 s, then run; 21.5 s in total. | On the first tick with start-of-tick N ≥ 300 rpm: end-of-tick I_idle == 0 exactly and A_idle == A_idle,max (1.2e-4 m²). On every tick before it, I_idle == 0. The whole-run peak stays below N_target + 500 = 1,450 rpm. At the end: 950 ± 1 rpm. Reported: the hand-back tick (calculator 31), the peak and its tick (calculator 1,402.2 rpm; vss-build 1,402.30 at tick 306), and the final p_m (calculator 26.129 kPa). | [IND] spec §4.4 |
| h | **A_idle range in every run.** Every run of a–g. | A_min ≤ A_idle ≤ A_idle,max on every tick, and A_min − A0 ≤ I_idle ≤ A_idle,max − A0 (rev 7 integrator range). | [IND] spec §4.4, ADR rev 7 §4 |

- My V-15 d keeps its pre-registered window [0.5, 4.0); f5 adds the spec's [0.5, 3.5).
- **Evidence update (validation's model, f7.awk next to f1.awk in the scratchpad: rev-7 rule, no boost lag, simplified η_v):** D1 min p_m 10.72 kPa and lowest rpm 888.9 (calculator 10.75 kPa, 889). For D2 and D3 my model gives 2.54 and 2.27 kPa (calculator 5.64 and 5.67). The gap comes from the high-rpm overrun above the band, which rev 7 does not change: my model holds p_b at p_amb, but the spec's boost lag keeps p_b, and so the bypass flow, high while the speed falls. So my model supports the p_gate cases (a–e). It cannot check the 5 kPa bound for D2/D3; f relies on the calculator for that.
