# ENG-001-I1b-1 | VR1b gating run on I1b freeze 3

- **Run:** ENG-001-I1b-1, 2026-12-30, validation_engineer (session vss-review). No production code was edited. I did not author the code under test.
- **Revision under test:** `project/changes/manifests/ENG-001-I1b-3.manifest`, sha256 `82f0e4b543454b249acc342b5af29955dfb3baf1160976b2ef1096d439df9a27` (83 files). Contract C2.24: one manifest per freeze.
- **Cases:** `validation/ENG-001_cases.md` draft 2.10, frozen as V11: sha256 `3a1eff5b199fa8ba225e8210caed08bb62dce5bac77eaf1cac3ee1fef2b4a867`. Manifest `project/changes/manifests/ENG-001-V11.manifest`, sha256 `d26d292ce588228948ec01a0864160acb8e88c9eecad7805b6420ae0cd662890`. Each case is gated on its 2.10 wording.
- **Totals:** @TOTAL@ result lines: @COUNTS@.

## 1. Method

### Snapshot

- The 83 files named in the freeze-3 manifest were copied into `build/vr1b3-src`, with a copy of the manifest as `ENG-001-I1b.freeze3.manifest`.
- Every file was checked against its manifest sha256: 83/83 matched, at the start and again at the end of the run.
- At the end of the run the live repository tree also still matched the manifest (83/83).
- All builds, packages, test packages and `data/` were taken from the snapshot (`lib1b.ps1`, `VSS_SRC`). The repository tree was never read at run time.

### Builds

- Both builds were configured from the snapshot with CMake 3, Ninja, Release, `VSS_TEST_COMPONENTS` ON (`bld/on`) and OFF (`bld/off`), as recorded in each build's `CMakeCache.txt`.
- Compiler: MSVC 19.44.35230 (`cl` 14.44.35207, Hostx64/x64).
- Flags: `/fp:precise /W4 /permissive- /utf-8 /EHsc /Zc:__cplusplus` (CMakeLists.txt) and `/O2 /Ob2 /DNDEBUG`.
- Build logs: `build/vr1b3-on.log`, `build/vr1b3-off.log`.
- Executables (sha256):
  - `build/vr1b3-src/bld/on/cli/vss_cli.exe`: `243704929799693ed71264aeecf4af3ff4a1df2710c9f2d88134b7699d86845d` (`vss_core 0.2.0 (MSVC 194435230, Release, test_components=ON, hash_layouts 1,2)`).
  - `build/vr1b3-src/bld/off/cli/vss_cli.exe`: `edaaea92c5d2b8ee4c853941440f116ca0f394cfe88fa8b40922e1bd9f1ee121`.
- Implementation test suite, for information:
  - `ctest` on `bld/on`: 43 of 43 passed.
  - `bld/off` has no registered tests.
  - Logs: `build/vr1b3_ctest_on.log`, `build/vr1b3_ctest_off.log`.

### Validation tools

These are built against the snapshot's `vss_core.lib`; the build line is in each source header.

- `tools/pkgkeep.exe` (`validation/scripts/I1b/pkgkeep.cpp`): sha256 `3e43e34d933d33af40c78cce0e060df512c428413d8eb92495718781ebbfd9c8`. Used for V-14 a, d and i (API half).
- `tools/hashcov2.exe` (`validation/scripts/I1b/hashcov2.cpp`): sha256 `513ea45206c4e4442b98bfff005467c7ec211b9b685e0adcf00dbb30ad853342`. Used for V-04 d(ii), layout 2.

### Packages

- BNR34 `bnr34_vspec2_2000`: package hash `22d0ed44b27b042d1425125054014deb890f19582034a213206fd3b445a95afa`.
- Test package `prescribed`: `f7aa863e4a463df4b62a67cb8a342f0108f1b8571384515fdff1096e4de7ebd5`.
- FX-SMOOTH package copy (V-09 A, under `V09A/dt1000us/`): `4fda2b68404416563133d74c5b917f01e0011926a9d0477ea3f850c2ea74d58c`. It is the snapshot package plus one state file, `fx_smooth`.

### core/tests/packages before and after

- The 18 manifest entries under `core/tests/packages` are the "before" values.
- In the snapshot (the compiled `VSS_TEST_PACKAGE_ROOT`), 18/18 matched and there were no extra files (18 files on disk), both when the snapshot was made and at the end of the run.
- In the live tree, 18/18 still matched at the end of the run.

### Scripts

- All scripts are in `validation/scripts/I1b/`, and their hashes are in RUN.manifest.
- The I1a sub-case reruns (`rerun_pedals.ps1`, `rerun_core.ps1`, `rerun_v05.ps1`) are copies of the committed I1a scripts. The I1a scripts themselves are unchanged.
- Each rerun goes through `libport.ps1`, which maps FX-PRESCRIBED to FX-IDLE (`idle_warm`) and FX-PRESCRIBED-STOPPED to `engine_off`.
- Edits in the copies are marked "I1b:".

### Reproduce

From the repository root, with `VSS_VRUN=ENG-001-I1b-1`, run `pwsh -File validation/scripts/I1b/<script>.ps1` for each of the following, then `make_results.ps1`:

- `run_fxidle`
- `run_engine`
- `rerun_pedals`
- `rerun_core`
- `rerun_v05`
- `run_v05k`
- `run_v12ef`
- `run_v07`
- `run_v09`
- `run_v09a`
- `run_v13`
- `run_v14`
- `run_v15`

`rerun_core` and `run_v14` need `tools/hashcov2.exe` and `tools/pkgkeep.exe` built first.

## 2. Disclosures, void evidence and open points

### Freeze 2 is void (lead ruling)

- The freeze-2-era outputs are in `build/vr1b-f2-void/` and are not evidence.
- Byte-identity check on freeze 3:
  - **283 of 283** comparable files are byte-identical: `trace.csv`, `events.jsonl` and `hashes.csv`, plus `ops.jsonl` for V-13.
  - V-13: 10 runs, 40 files.
  - V-15: 81 runs, 243 files. One incomplete V-15 directory was skipped.
- V15_a ran on the true freeze-2 package (`e7cefb4b…`), and its outputs are still identical. `run.json` differs in the package hash, as expected.

### Script defects found and fixed during this run

Each affected case was rerun after the fix, and only the rerun is reported.

1. `[math]::Min/Max` with integer literals bound the Int32 overload. This caused false V-13 b and d failures.
2. A single-element array was unrolled. Affected: V-12 e (iii) and `New-Inputs` with one row.
3. The ADR §4 signal-table parser missed compact forms. Affected: V-14 g.
4. PowerShell variable names are case-insensitive:
   - `$aMax` (pedal limit) overwrote `$Amax` (A_idle,max). This gave V-15 g and i FAILs on the first freeze-3 run.
   - `$l`/`$L` collided and crashed V-09 C.
5. In V-09 C1–C3, the plenum-oscillation detector returned an empty array wrapped as one element. That gave three false "scheme" FAILs. The traces show no alternation.
6. V-05 j1b compared a `tick` field that step records do not carry. It now compares the refusal's `k_end` with the pause tick. The first run gave a false FAIL.

### Rules set or changed after seeing a first result

Each is stated in the result line as well.

1. **V-07 c.** The I1a wrap test (a0 > 680°, a1 < 40°) assumed at most 40° per tick. At 8,000 rpm a tick is about 48°, so it flagged 24 wraps, although phase = θ mod 720 held on every tick. It is replaced by the exact rule: each decrease equals a0 + Δθ − 720, with the 720° count up by exactly one.
2. **V-03 "RPM returns toward idle" (I1b).** The rule was first evaluated at the end of the 4 s I1a runs, where it failed: RPM was still about 1,500 rpm, coasting down from about 8,000. It was then evaluated at 10 s, as V-01 f does, on the same runs extended (the first 4,000 tick hashes are identical). The 4 s values are kept in the line.
3. **V-05 k path 1, INCONCLUSIVE rule.** A diagnostic run with hook 16 at label 2 decides between INCONCLUSIVE and FAIL. This rule was added after seeing path 1 (see open point 1).
4. **V-15 i.** The d2.9-era exclusions were removed to follow the d2.10 LOW-2 wording. Those exclusions covered ticks where engine_on or ignition changed, and α within 1e-12 of 0.02. The earlier run with the old exclusions also passed (1 excluded tick); the new run has 0 excluded ticks.

### Stale results found and rerun before this report

- The `results_v05k.json` and `results_v14.json` files predated their last script edits. Both scripts were rerun before this report.
- Every result file is now newer than its script and the libraries.

### Coverage limits

- **V-05 vehicle.speed:** checked at 24 snapshots, at θ*₀ and θ*_end of each run. Per-tick evidence for the same signal comes from V-01 a and the V-02/V-03 vehicle.speed lines, which use a snapshot every tick.
- **V-09 B, turbo shaft speed:** the row is illustrative and the signal is not logged, so it is not gated.

### Open points for the lead

1. **V-05 k path 1 (INCONCLUSIVE).** Hook 16 `--inject-fault TICK` uses the 0-based trace label. With k_f = k_p + 3 = label 3, the faulting call first accepts one tick. The diagnostic at label 2 meets every path-1 check exactly. Proposed fix for draft 2.11: k_f = k_p + 2 in hook-16 (0-based) labels.
2. **V-09 B (FAIL)** on its thresholds:
   - RPM e1 155 rpm against 40 rpm; torque terms 272 N·m against 4.3 N·m; p_m e1 < e2.
   - The errors come from rev-limiter switching. The 0.3 hold reaches 8,000 rpm and fuel cut toggles on different ticks at the three dt values.
   - Before the limiter first engages (coarse tick 2,894), RPM agrees within 0.16 rpm and p_m within 33 Pa. See the diagnostic line.
   - Attribution goes to the reviewer and the lead. The limiter is a declared non-smooth point (engineering §5.3 item 11).
3. **V-09 fastest-dynamics rule (FAIL on literal reading).**
   - Declared fastest τ is 0.139 ms; dt = 1 ms and h = 0.125 ms.
   - Classical RK4 is not A- or L-stable, so the exception does not apply.
   - The rule predates the substep scheme. The lead should rule whether |λ|·h inside the RK4 stability interval makes C the gate.
4. **V-09 A (INCONCLUSIVE by the case's rule).**
   - FX-SMOOTH was generated: T_ref = 381.25 N·m, steady at 2,991 rpm.
   - No α_A in {0.06, 0.055, 0.0525} stays in the box. p_m is 102.4–104.0 kPa from tick 0, above the bound p_m < p_amb − 1 kPa (100.3 kPa), with p_b about 119–120 kPa (boost).
   - The R4v estimate was about 96.5 kPa.
   - The case says to report this to the engineer (vehicle_engineer).
5. **FX-IDLE generation.**
   - The stored `idle_warm` was generated by its own scenario (run at a fixed 1.5 s, 21.5 s) on the freeze-2 package, not by the §2 rule.
   - Both checks pass on freeze 3: the provenance generation reproduces the stored state field by field, and the §2 procedure reaches the same idle within its first 10 s block.
   - Lead: align §2 or the provenance.
6. **R3f-L1 (E8):** still waiting. No case has been added yet.

### Not run in this run

- **I2 or UI items:** V-02 d; V-03 g and i1–i6; V-04 e; V-06; V-07 e; V-08 b2 and d; V-11.
- **V-12 a–d:** I1a test component only; the matrix says they are not rerun in I1b.
