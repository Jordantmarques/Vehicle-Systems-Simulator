# ENG-001-I2-1a-2: V-14 j and k (C2.26 load-time state check, hook 18)

- validation_engineer (vss-review), 2026-12-30. **Verdict: PASS, 90 / 90 checks.**
- Code: snapshot of `project/changes/manifests/ENG-001-I2-1a.manifest` (sha256 36a6e1538ba1063aab9fa4a110a22bad58b46c4a12cd1c6bdc40e205149e148f, 86 files, every hash matched) in `build/vi2a-src`; ON and OFF Release builds by the snapshot's `tools/build.ps1` (`logs/vi2a-on.log`: ctest 48 / 48; OFF has no tests, as at freeze 4). Package BNR34 hash 945f606b… (I2 binding, checked from run.json); prescribed test package for k1 and j8.
- Plan: `validation/ENG-001_I2-1a_validation_plan.md` draft 2 (sha256 9fb43273eeaf85b58e9aa6e6ea7d19c71c810d5d57f0f757db83bb8c4dee5096; amendments set before any result, from the freeze facts relayed by the lead). Script: `scripts/run_v14jkl.ps1` rev 2 (rev 1 voided run -1 by three script bugs, see ENG-001-I2-1a-1/VOID.md).
- Detail per check: `results_v14jk.json`; every vss_cli call's stdout, stderr and outputs: `out/`; every state file used: `inputs/states/`.

| Sub | Checks | Result | What was shown |
|---|---|---|---|
| setup | 2 | PASS | Package hash 945f606b…; ON and OFF give the same idle_warm H for 10 ticks. |
| j1 | 6 | PASS | ω = 942.47779607693803 (the limit), +0.0 and −0.0 accepted, ON and OFF. |
| j2 | 2 | PASS | ω = 942.47779607693815 refused, exit 2, message names omega, the limit and the value. |
| j3 | 2 | PASS | ω = −4.9406564584124654e-324 refused by the schema ("/omega: below minimum 0"). |
| j4 | 4 | PASS | p_m = 1000 accepted; 999.99999999999989 refused naming p_m, the floor and the value. |
| j5 | 22 | PASS | ±1e400 in each of the 11 numeric state fields refused at parse ("number overflow"). |
| j6 | 8 | PASS | I_idle = −8.6999999999999997e-06 and 0.0001013 accepted; the next value outside each refused, the message giving the range from data/. |
| j7 | 2 | PASS | Overspeed, plenum floor and I_idle in one state: all three listed, in that order, "; "-separated. |
| j8 | 5 | PASS | engine_off, idle_warm (ON, OFF), prescribed and prescribed_stopped load from file with H(1..10) equal to the `--state` runs. |
| k1 | 2 | PASS | Prescribed M-1 state (limit + 0.05): shipped loader refuses (overspeed); hook 18 loads it and the run halts "fault overspeed at tick 0", exit 7. |
| k2 | 4 | PASS | BNR34 M-1 state (WOT 400 ticks, `--no-limiter`, ω = limit − 0.465): both loaders accept it; both runs halt at tick 0 by overspeed (stage-only crossing caught), exit 7, same final H d251222f81c9d63c. |
| k3 | 28 | PASS | Under hook 18: ±1e400 still refused at parse (22); I_idle out of range, layout, schema and ω < 0 (schema) refused; p_m below the floor and ω above the limit load, then halt at tick 0 (plenum_floor, overspeed), exit 7. |
| k4 | 1 | PASS | OFF build: `--load-unchecked` refused, exit 2 ("available only in test builds"); accepted as absent (lead ruling). |
| x | 2 | PASS | `--state-file` with `--state` or `--record` refused, exit 2. |

- **Not run here:** the in-memory non-finite path (NaN, ±Inf after parse) and the ω < 0 clamp invariant under hook 18. A state file cannot carry them (JSON has no non-finite literal; the schema refuses ω < 0 first). They are covered by the implementer's ctest (passed in this build), which code review R23 reviews; validation did not rerun them independently.
- **Also in this folder, void:** `out_l/` and `results_v14l.json` are a first V-14 l run with a script bug (the 0.2.0 binary was given the I2-1a snapshot's test package, which it refuses: test-only types load only from the binary's own core/tests, R15v F-4). Its l1 part (7 / 7 identical to I1b-4) is kept as information; V-14 l is reported from ENG-001-I2-1a-3.