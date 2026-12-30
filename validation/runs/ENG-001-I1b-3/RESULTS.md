# ENG-001-I1b-3 | VR1b rev 3: V-09 B on I1b freeze 4 (cases V14)

- **Run:** ENG-001-I1b-3 (VR1b rev 3), 2026-12-30, validation_engineer (session vss-review). No production code was edited. I did not author the code under test.
- **Scope (lead ruling after rev 2):** V-09 B only, plus the byte-identity checks it needs. **All other rev 2 lines stand** (validation/runs/ENG-001-I1b-2/RESULTS.md `b027b081…`, RUN.manifest `7355b506…`).
- **Revision under test:** I1b freeze 4, `project/changes/manifests/ENG-001-I1b-4.manifest`, sha256 `7bcea7e23df42e78f15189a98daa6bb5c6e57f5abf8288236d4f03fc603c2717` (84 files). It is the same snapshot and the same binaries as rev 2.
- **Cases:** `validation/ENG-001_cases.md` draft 2.13, frozen as V14: sha256 `2aab6828b18041e3687cc0a6275a49de52675ade5684317259f5889fcaa2d460`, 139,736 B. Manifest `project/changes/manifests/ENG-001-V14.manifest`, sha256 `40a5afff306857d50417273e56a5c8fd691afabdb82bfccf5e8401202ff7336f`.
- **Totals:** 1 result line: PASS 1.
- **I1b gate (V-09 B and C):** B PASS (this run) and C1–C4 PASS (rev 2). V-09 A PASS (rev 2) is not an I1b gate by the lead's ruling, and ENG-001-FXS1 is still under review.

## 1. Method

### Snapshot, builds and byte identity

- `build/vr1b4-src` was checked again against the freeze-4 manifest: 84/84. The live tree also matched: 84/84.
- The executables are unchanged from rev 2. ON `124a3a678a978d95e605b16acfa4aab44ae676860ee1004a42975023241401c0`, OFF `f5347f009fefebcdbb970df7c3ce56c64682e945dee17cccaa06a51a05b2abbc`. No rebuild was made.
- **Rerun of two rev-2 runs from their own scenario files** (into `byteid/`), with the same flags:
  - `V09B_dt1000us` (d2.10 IN-TAP-HOLD);
  - `V09B2_a0.2_dt1000us` (d2.12 form, `--freeze-idle-pi`; its selection data is already published in rev 2).
- In both, `trace.csv`, `hashes.csv`, `events.jsonl` and `ops.jsonl` are byte-identical to rev 2. `run.json` differs only in `command_line` (scenario path written relative) and `wall_time_s`.

### V-09 B (cases d2.13)

- Script `run_v09b3.ps1`. It uses `lib09.ps1`, a copy of the rev-2 `run_v09.ps1` functions; the only change is that `Test-B` takes the release time of the hold, here 3.0 s.
- Checks and thresholds are those of d2.10, unchanged.
- Scenario IN-TAP-HOLD-B (d2.13), with `--freeze-idle-pi` (hook 12) in every ladder run:
  - pedal 0 for 0–0.5 s;
  - 1.0 for 0.5–0.6 s;
  - 0 for 0.6–2.0 s;
  - α_B for 2.0–3.0 s;
  - 0 for 3.0–10.0 s.
- Ladder: dt 1, 0.5 and 0.25 ms.
- α_B is the largest of {0.2, 0.15, 0.1, 0.05, 0.04, 0.03} with `limiter_active` = 0 on every tick and peak RPM ≤ 7,500 rpm in every ladder run.
- Selection stops at the first value that qualifies.
- For a value that fails selection, only its selection data is printed. Its convergence figures are neither reported nor read.
- **Idle PI hold (checked, reported).** With `--freeze-idle-pi`:
  - `A_idle` and `I_idle` each keep a single value on every tick of all three α_B = 0.05 runs.
  - The `idle_active` flag still changes 4 times per run (activation condition, rpm 950 and 1,450 thresholds), at matching times across dt: 0.501, 1.387, 2.001 and 5.084 s, within one tick.
  - So the flag changes while the controller output is held. The right-hand side sees no idle-PI switch.

### Reproduce

From the repository root, with `VSS_VRUN=ENG-001-I1b-3`:

1. Run `pwsh -File validation/scripts/I1b/run_v09b3.ps1`.
2. Run `make_results.ps1` with `VSS_ORDER=results_v09b3`, `VSS_HEADER=RESULTS_header_I1b3.md`, `VSS_CASES=V14` and `VSS_MTITLE` set to the RUN.manifest title.

The byte-identity reruns are `vss_cli run --scenario validation/runs/ENG-001-I1b-2/scenarios/<id>.json --out validation/runs/ENG-001-I1b-3/byteid/<id> --hash-every 1 [--freeze-idle-pi]`.

### Scripts (contract C2.27)

- `scripts/` in this run folder holds a copy of every script in `validation/scripts/I1b/` when the run closed, and RUN.manifest lists them.
- Two scripts are new: `run_v09b3.ps1` and `lib09.ps1`.
- `make_results.ps1` gained optional environment parameters. Its defaults reproduce rev 2.

## 2. Disclosures and limitations

### Set after a result

- **V-09 B scenario change.** The hold became 2.0–3.0 s and the α_B ladder was extended. This was a scenario change after the rev-2 INCONCLUSIVE.
  - Known when it was set: α 0.05 peaked at 7,596.4 rpm at the end of the 2 s hold.
  - The convergence figures of that rev-2 α 0.05 ladder were not read, before or after this run.
  - It is pre-registered in V14 before any run of it.
- **The d2.12 rule still applies.** A B failure from any other cause would have been a FAIL.

### What B crosses (V14, R14v F-2)

- The case lists the §5.3 points B crosses. The PASS is observed with them crossed: η_v knots, η_i 30 kPa knot, r = 0.98 regularisation, and possibly boost saturation, the pumping kink, choke and flow reversal.
- Observed orders are q = 1.16 for RPM, 1.34 for θ, 1.29 for p_b and 4.91 for p_m. They are reported, not gated, and are consistent with slope jumps lowering the order.

### V-09 A near-floor band (R14v F-5, from the rev-2 lines, not rerun)

e₂/ε_x for each quantity:

| Ladder | RPM | θ | p_m | p_b |
|---|---|---|---|---|
| 1 ms ladder (information) | 1.38 | 0.0939 | 20.4 | 0.0898 |
| 2 ms ladder (gated, PASS) | 22.3 | 1.52 | 332 | 1.45 |

- On the 1 ms ladder θ and p_b are below ε_x, which is why the case's 2 ms fallback gates A.
- On the 2 ms ladder θ and p_b clear ε_x by factors of only 1.52 and 1.45.

### Partial-batch logs (R14v F-4, C2.27)

- The 13 logs of the stopped first freeze-4 batch were moved, unread, from `build/` into `build/vr1b4-partial-sealed/logs/`.
- Their hashes are in `build/vr1b4-partial-sealed/SEALED_LOGS.manifest` (sha256 `093465dc8d19796fb2997c79b0be79a4bdf388ddcfce25300e68f3ad694a2e97`):
  - `logs/vr1b4_rerun_core.log`: `db4c8e664e5cba62418975cab78468c57e8aa98cb82bb8e62469bd33611f8589`, 12597 B
  - `logs/vr1b4_rerun_pedals.log`: `781585aa017b683af701e95493bd95aab8ebafd4aa1d1f51ba4ec6f60061216e`, 4233 B
  - `logs/vr1b4_rerun_v05.log`: `295fcd3e85c6d96f6a651bbc8c8c9e15ff7d1db925e5b316640f3de5fd20f40e`, 2840 B
  - `logs/vr1b4_run_engine.log`: `1e4fd2e5afa5aac6f9a7a001a758a924ea90bc1cc2aed7a910f7407832eb8f8c`, 1018 B
  - `logs/vr1b4_run_fxidle.log`: `b068a74cd1d7604b848dc43292104cc2f45016fdc128c9f94e0f4a091f681ac9`, 388 B
  - `logs/vr1b4_run_v05k.log`: `33374249909c5b7017230e5803821b22f43928934346909ca01f7f3d36eb030e`, 1228 B
  - `logs/vr1b4_run_v07.log`: `c0017b3006ffd6e14401ef5b848a98573ca94fd779cddd6a9b10bb1b3aac5dc4`, 2489 B
  - `logs/vr1b4_run_v09.log`: `1c969634565cc3baf9f2283d9da647fde62c981eb591e1e085fdcfcf39e09be1`, 1621 B
  - `logs/vr1b4_run_v09a.log`: `df5be591dd3e1b04692312d094dfa3bfa9fc83bd92853c1dfdfc3bb33db327ae`, 896 B
  - `logs/vr1b4_run_v12ef.log`: `d1da7b05f32f9588e63c9920c70fda60e198f0e0e58766f3f7c35bd92c51245b`, 1054 B
  - `logs/vr1b4_run_v13.log`: `478464fac567c462caf51cb91c37feb8ca731cd868c1b4700fa6d2a7accf913a`, 805 B
  - `logs/vr1b4_run_v14.log`: `00583297e10df317fe7bf3aaa53a7800dec752c0bcb42319010272ba57acbb06`, 2534 B
  - `logs/vr1b4_run_v15.log`: `6a92d470c76f9ac6b1d4f7c0240e252d4d1842b566383005aaf5af8784984054`, 171 B
- The ctest logs `build/vr1b4_ctest_{on,off}.log` are rev-2 build evidence and stay in `build/`.

### Rev 1 and rev 2 scripts (R14v F-6, C2.27)

- **Rev 1: no loss.**
  - Eight rev-1 files had been edited after rev 1: `hashcov2.cpp`, `pkgkeep.cpp`, `lib1b.ps1`, `make_results.ps1`, `run_v05k.ps1`, `run_v09.ps1`, `run_v09a.ps1` and `RESULTS_header.md`.
  - I rebuilt each by reversing my post-run edits, taking the original fragments from the session transcript and the rev-1 RESULTS.md.
  - All 8 match the rev-1 RUN.manifest hashes exactly.
  - With the 11 unchanged scripts, they are in `validation/runs/ENG-001-I1b-1/scripts/` (19/19 verified). The addendum `RUN.manifest.C2.27-addendum` has sha256 `9c9cc56eed3b36ade0c7cd62c19cd4ed3756d6568089b69f78bbec38c7aeb524`.
  - RUN.manifest is unchanged (`65b388e1…`).
- **Rev 2:**
  - The 19 scripts are in `validation/runs/ENG-001-I1b-2/scripts/` (19/19 match its RUN.manifest).
  - The addendum has sha256 `c536158e2ec6a9eba6041d91261da955481b8b46e98be368eb770009a054ac72`.
  - RUN.manifest is unchanged (`7355b506…`).
- **Rev-2 RESULTS.md wording.** It says the rev-1 scripts were not kept. That is superseded by this recovery, and RESULTS.md is not rewritten (C2.25).

### Not run in this run

- Everything except V-09 B; the rev-2 lines stand.

## 3. Result lines

One line per gated or reported check, in script order. Expected values are in each script's Add-Result call and in the cases (V14).

| Case | Sub | Result | Observed | Tolerance | Evidence | Note |
|---|---|---|---|---|---|---|
| V-09 | B | **PASS** | selection: alpha_B 0.2: peak rpm 8005.8/8002.1/8000.5 at t 2.954/2.952/2.898 s, limiter ticks 61/173/343, qualifies False; alpha_B 0.15: peak rpm 8001.2/8000.8/8000.5 at t 2.984/2.983/2.982 s, limiter ticks 60/118/234, qualifies False; alpha_B 0.1: peak rpm 7939.3/7939.3/7939.3 at t 3.012/3.012/3.012 s, limiter ticks 0/0/0, qualifies False; alpha_B 0.05: peak rpm 6050.3/6050.3/6050.3 at t 3.01/3.01/3.01 s, limiter ticks 0/0/0, qualifies True; chosen alpha_B 0.05. ticks 10000/20000/40000, n_sub 8/8/8, non-finite 0; rpm: e1 0.000202, e2 9.037E-05, q 1.16, ok (peak 6050.3 rpm); theta_deg: e1 0.001099, e2 0.0004331, q 1.34, ok (travel 111261.6 deg); theta(end) diffs 0.001099/0.0004331 deg; p_m_Pa: e1 7.63, e2 0.2541, q 4.91, ok; p_b_Pa: e1 0.0001373, e2 5.627E-05, q 1.29, ok; torque worst diff 0.02071 N m vs 2 % of peak \|net\| 4.32 (T_ind_Nm q 4.9, T_fric_Nm q 1.21, T_pump_Nm q 4.91, T_load_Nm q NaN, T_start_Nm q NaN); events 8343/8343/8343 (compared 8343), order identical True, time error x omega 0.001099/0.0004331 deg (worst e1 at dt-tick 9990); turbo shaft speed: not logged (illustrative, not gated); switches (reported, not gated): dt 1 ms: fuel_cut changes 0, idle_active changes 4; dt 0.5 ms: fuel_cut changes 0, idle_active changes 4; dt 0.25 ms: fuel_cut changes 0, idle_active changes 4 | as stated [INT] | out/V09B3_a0.05_dt* | Scenario pre-registered in cases d2.13 (V14) after the VR1b rev 2 INCONCLUSIVE; known: alpha 0.05 peaked at 7,596.4 rpm at the end of the 2 s hold (d2.12 form), its convergence figures not read. Thresholds unchanged. Any failure is a FAIL (d2.12). |
