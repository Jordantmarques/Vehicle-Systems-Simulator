# ENG-001 — Corrected FX-SMOOTH definition for V-09 A (vehicle_engineer note)

- Owner: vehicle_engineer (session vss-design). 2026-12-30.2 (FXS1b: R3g lows FXS-L1, FXS-L2; no number of the point changes; supersedes .1, passed R3g). Answers VR1b V-09 A INCONCLUSIVE (lead request). For validation drafts 2.11/2.12; the spec §5.3 example sentence follows in E8.
- Evidence: vss_cli build i1b-clean (I1b freeze 2), package bnr34_vspec2_2000 (params rev 2026-12-30.7), dt 1 ms, n_sub 8. Normal build, no test switches. Review R3g reproduced the point and the α_A ladder on **I1b freeze 4** (manifest 7bcea7e2…) to the printed digits, with 0 / 3,000 ticks outside the box for every step, so the numbers here hold for freeze 4 (FXS-L2).

## Why the old point leaves the box
At α = 0.05 the six throttles barely restrict the flow: r = p_m/p_b ≈ 0.86 in VR1b. The model boosts at any positive flow (p_b ≈ 119 kPa at ṁ ≈ 0.062 kg/s), so p_m ≈ 0.86 × 119 ≈ 102 kPa > p_amb. The R4v estimate of 96.5 kPa assumed p_b ≈ p_amb. The box bound p_m < p_amb − 1 kPa is right and stays: it keeps the run away from the pumping kink at p_m = p_amb (§5.3 point 8). What has to change is the operating point. It must be throttled enough that p_m stays well below p_amb even with p_b above it.

## Corrected FX-SMOOTH
- **α = 0.025** (was 0.05). Dyno `fan`, T_ref bisected for a steady 3,000 ± 50 rpm, as before. Starting value for the bisection: **T_ref ≈ 185 N·m** (at 4,400 rpm). Load at the point ≈ 85.7 N·m.
- **α_A ladder: 0.03, 0.0275, 0.02625** (was 0.06, 0.055, 0.0525): a step up of +0.005, +0.0025 and +0.00125, the same halving pattern.
- Box unchanged (§5.3): 2,500 < N < 3,500; 30 kPa < p_m < 0.98·p_b; p_m < p_amb − 1 kPa (validation margin); ṁ < 0.122 kg/s; idle PI inactive (α > 0.02); limiter far; ignition run. In addition, this point stays unchoked (r > 0.5283, point 5) throughout, so it does not cross even the C¹ point.

## Results (steady 12 s from idle_warm with dyno fan and α = 0.025, then the α_A step at t = 12 s, 3 s checked at every tick end)

| T_ref | Steady N (last 1 s span) | p_m | p_b | r | ṁ |
|---|---|---|---|---|---|
| 185 N·m | 2,994.99 rpm (0.023 rpm, 0.4 Pa) | 67.71 kPa | 109.23 kPa | 0.620 | 0.0413 kg/s |

| α_A | N range | p_m range | p_b max | r range | ṁ max | Ticks outside the box |
|---|---|---|---|---|---|---|
| 0.03 | 2,995.0–3,230.9 | 67.98–75.10 kPa | 112.13 kPa | 0.622–0.687 | 0.0490 | 0 / 3,000 |
| 0.0275 | 2,995.0–3,115.8 | 67.84–71.62 kPa | 110.61 kPa | 0.621–0.655 | 0.0451 | 0 / 3,000 |
| 0.02625 | 2,995.0–3,056.2 | 67.78–69.72 kPa | 109.91 kPa | 0.621–0.638 | 0.0432 | 0 / 3,000 |

The smallest margins in the worst case (α_A = 0.03) are:
- N is 495 rpm above 2,500 (minimum 2,995.0) and 269 rpm below 3,500 (maximum 3,230.9). Rev .1 said 269 for both (FXS-L1);
- p_m is 25.2 kPa below p_amb − 1 kPa and 37.98 kPa above 30 kPa;
- r is 0.09 above choke and 0.29 below 0.98;
- ṁ is 0.073 kg/s below the boost-saturation flow.
- The nearest η_v knots are 2,500 and 3,500 rpm, so none is crossed.

Scan behind the choice (fan T_ref 30/60/120 N·m, 12 s steady): at the same T_ref = 120 N·m, α = 0.025, 0.03, 0.035 and 0.04 settle at 3,327, 3,630, 3,922 and 4,224 rpm, with p_m 61.4, 67.6, 74.2 and 81.2 kPa. A 3,000 rpm point at a higher α needs more load and sits at a higher p_m, closer to the bound. α = 0.025 gives the widest p_m margin with α > 0.02 kept by 0.005.

## For validation
- Generate FX-SMOOTH by the pre-registered bisection with α = 0.025 (T_ref start bracket 10–1,000 N·m as before; 185 N·m is close). Then load it with `--freeze-idle-pi` and `--no-limiter` as before. Neither switch changes this point: the idle PI is inactive at α > 0.02 and the limiter is far.
- The 2 ms fallback ladder must be regenerated at dt = 2 ms by the same procedure. That was not run here.
- Not checked here: substep-level box checks (no hook), the n_sub ladder and convergence order. Those are V-09 A itself.
