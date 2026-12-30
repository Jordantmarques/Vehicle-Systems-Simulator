# ENG-001-I1b-4 | VR1b rev 4: byte identity of freeze-4 code on the E8c package (params .8)

- **Run:** ENG-001-I1b-4 (VR1b rev 4), 2026-12-30, validation_engineer (session vss-review). No production code was edited.
- **Why (lead ruling on R15v F-1):** E8c (params rev 2026-12-30.8, text only; BNR34 package hash `945f606b…`) landed while R15v was open. 0.2.0 ships freeze-4 code with params .8. This run shows that the I1b evidence (package `22d0ed44…`) carries over.
- **Code:** I1b freeze 4 (`project/changes/manifests/ENG-001-I1b-4.manifest`, `7bcea7e2…`), the same `build/vr1b4-src` build as rev 2 and rev 3 (vss_cli ON `124a3a678a978d95e605b16acfa4aab44ae676860ee1004a42975023241401c0`).
- **Inputs (R15v F-3):**
  - The live `packages/bnr34_vspec2_2000/` (5 files) and `data/BNR34.engine.params.json` (sha256 `a925fd98005c8019ddaf83ea3dc9305b97011c3af51b7f6b88438b59c676e1e2`) were copied into `inputs/`, with the same relative layout, so that `vehicle.json`'s `../../data/` resolves to the copy.
  - The runs read only the copy. It is byte-identical to the live files when the run closed, and it is hashed in RUN.manifest.
  - `vss_cli --describe` on the copy gives package hash `945f606b9dc46959a66782ade7175082bd6f8359895c3be3cb6bf95b237c9f5b`.
- **Totals:** 8 result lines: PASS 8.

## 1. What changed in params .8 (checked before running)

- 73 parameters in both revisions. **No id, value, unit, status or basis differs** (field-by-field comparison).
- The only differences are the top-level `revision`, `supersedes` and `task`, and the `uncertainty` text of `idle_bypass_area_min`, which now states the 0 bound (C2.23) already enforced by the core.
- `states/idle_warm.json` is unchanged (sha256 `6bfc3696…`).

## 2. Method

- The runs are those the lead named, repeated from their own rev-2 or rev-3 scenario files. Only `package` is changed, to the `inputs/` copy, and the flags are the same:
  - V01;
  - V15_f4;
  - V13_a_A;
  - FXIDLE_regen (with `--save-state`), compared also with the packaged `idle_warm`;
  - V09B3 α 0.05 at dt 1, 0.5 and 0.25 ms, with `--freeze-idle-pi`.
- **Gate:** `trace.csv`, `hashes.csv`, `events.jsonl` and `ops.jsonl` are byte-identical to the reference run, and the exit code is 0.
- `run.json` keys that differ are listed per run. They are `command_line`, `scenario`, `wall_time_s` and `package`. Inside `package`, only `dir`, `hash` (22d0ed44… → 945f606b…), `parameters` (path) and `parameters_revision` (.7 → .8) differ.
- The regenerated FX-IDLE state file is byte-identical to rev 2's regenerated state. Its state fields equal the packaged `idle_warm`; only the identity and provenance fields differ, as in rev 2.
- **V-07 d:** a recording made on freeze 4 with package `22d0ed44…` is refused by a build loading `945f606b…` (package hash differs). That is by design (C2.20 §3.3) and is not a regression. No replay is run here.
- Script: `run_byteid4.ps1`. All scripts are copied into `scripts/` (C2.27) and listed in RUN.manifest.

## 3. Reproduce

From the repository root, with `VSS_VRUN=ENG-001-I1b-4` in a new run folder:

1. Run `pwsh -File validation/scripts/I1b/run_byteid4.ps1`. It refuses to run if `inputs/` already exists.
2. Run `make_results.ps1` with `VSS_ORDER=results_byteid4`, `VSS_HEADER=RESULTS_header_I1b4.md`, `VSS_CASES=V14` and `VSS_MTITLE` set.

## 3. Result lines

One line per gated or reported check, in script order. Expected values are in each script's Add-Result call and in the cases (V14).

| Case | Sub | Result | Observed | Tolerance | Evidence | Note |
|---|---|---|---|---|---|---|
| V-BI4 | package | **PASS** | describe package hash 945f606b9dc46959a66782ade7175082bd6f8359895c3be3cb6bf95b237c9f5b; params revision 2026-12-30.8 | exact | inputs/ |  |
| V-BI4 | V01 | **PASS** | exit 0; identical: trace.csv, hashes.csv, events.jsonl, ops.jsonl; differing: none; run.json keys differing: command_line, package, scenario, wall_time_s | exact | out/V01 | scenario package C:/Users/jorda/OneDrive/Documentos/Claude Projects/Vehicle Systems Simulator/build/vr1b4-src/packages/bnr34_vspec2_2000 -> inputs copy |
| V-BI4 | V15_f4 | **PASS** | exit 0; identical: trace.csv, hashes.csv, events.jsonl, ops.jsonl; differing: none; run.json keys differing: command_line, package, scenario, wall_time_s | exact | out/V15_f4 | scenario package C:/Users/jorda/OneDrive/Documentos/Claude Projects/Vehicle Systems Simulator/build/vr1b4-src/packages/bnr34_vspec2_2000 -> inputs copy |
| V-BI4 | V13_a_A | **PASS** | exit 0; identical: trace.csv, hashes.csv, events.jsonl, ops.jsonl; differing: none; run.json keys differing: command_line, package, scenario, wall_time_s | exact | out/V13_a_A | scenario package C:/Users/jorda/OneDrive/Documentos/Claude Projects/Vehicle Systems Simulator/build/vr1b4-src/packages/bnr34_vspec2_2000 -> inputs copy |
| V-BI4 | FXIDLE_regen | **PASS** | exit 0; identical: trace.csv, hashes.csv, events.jsonl, ops.jsonl; differing: none; run.json keys differing: command_line, package, saved_state, scenario, wall_time_s; regenerated state vs rev-2 regenerated state, keys differing: ; vs the packaged idle_warm, state fields differing (identity/provenance fields excluded): none | exact | out/FXIDLE_regen | scenario package C:/Users/jorda/OneDrive/Documentos/Claude Projects/Vehicle Systems Simulator/build/vr1b4-src/packages/bnr34_vspec2_2000 -> inputs copy |
| V-BI4 | V09B3_a0.05_dt1000us | **PASS** | exit 0; identical: trace.csv, hashes.csv, events.jsonl, ops.jsonl; differing: none; run.json keys differing: command_line, package, scenario, wall_time_s | exact | out/V09B3_a0.05_dt1000us | scenario package C:/Users/jorda/OneDrive/Documentos/Claude Projects/Vehicle Systems Simulator/build/vr1b4-src/packages/bnr34_vspec2_2000 -> inputs copy |
| V-BI4 | V09B3_a0.05_dt500us | **PASS** | exit 0; identical: trace.csv, hashes.csv, events.jsonl, ops.jsonl; differing: none; run.json keys differing: command_line, package, scenario, wall_time_s | exact | out/V09B3_a0.05_dt500us | scenario package C:/Users/jorda/OneDrive/Documentos/Claude Projects/Vehicle Systems Simulator/build/vr1b4-src/packages/bnr34_vspec2_2000 -> inputs copy |
| V-BI4 | V09B3_a0.05_dt250us | **PASS** | exit 0; identical: trace.csv, hashes.csv, events.jsonl, ops.jsonl; differing: none; run.json keys differing: command_line, package, scenario, wall_time_s | exact | out/V09B3_a0.05_dt250us | scenario package C:/Users/jorda/OneDrive/Documentos/Claude Projects/Vehicle Systems Simulator/build/vr1b4-src/packages/bnr34_vspec2_2000 -> inputs copy |
