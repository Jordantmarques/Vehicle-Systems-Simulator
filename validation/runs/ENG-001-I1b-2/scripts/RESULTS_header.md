# ENG-001-I1b-2 | VR1b rev 2 gating run on I1b freeze 4

- **Run:** ENG-001-I1b-2 (VR1b rev 2), 2026-12-30, validation_engineer (session vss-review). No production code was edited. I did not author the code under test.
- **Revision under test:** `project/changes/manifests/ENG-001-I1b-4.manifest`, sha256 `7bcea7e23df42e78f15189a98daa6bb5c6e57f5abf8288236d4f03fc603c2717` (84 files). Freeze 4 changes tests, comments and provenance text only (checked below).
- **Cases:** `validation/ENG-001_cases.md` draft 2.12, frozen as V13: sha256 `d32f835bfb533e4d7b7ac60df1dd98ad6e55076d12b7b068173f20db5fffd5ef`, 134,441 B. Manifest `project/changes/manifests/ENG-001-V13.manifest`, sha256 `4d4435741ea2926e7e74248452361ad41f0e908c9b22fd6110f2e65e33f5d64f`. V12 (draft 2.11, `08c1b82b…`) was reviewed as R13v; its findings are applied in V13.
- **Rev 1:** `validation/runs/ENG-001-I1b-1/` (freeze 3, cases V11) is kept unchanged under contract C2.25 (RESULTS.md `d8c9c226…`, RUN.manifest `65b388e1…`). This run supersedes it for the I1b gate; it does not rewrite it.
- **Totals:** @TOTAL@ result lines: @COUNTS@.
- **I1b gate status: not met.** V-09 B is INCONCLUSIVE under its pre-registered rule (§2, open point 1). V-09 C1–C4 PASS. V-09 A PASS on the corrected FX-SMOOTH (not an I1b gate by the lead's ruling; ENG-001-FXS1 is still under review).

## 1. Method

### Snapshot

- The 84 files named in the freeze-4 manifest were copied into `build/vr1b4-src`, with a copy of the manifest as `ENG-001-I1b.freeze4.manifest`.
- Every file was checked against its manifest sha256: 84/84 at the start and again at the end of the run. At the end the live repository tree also matched (84/84).
- All builds, packages, test packages and `data/` came from the snapshot (`lib1b.ps1`, `VSS_SRC`). `data/` in the repository was not touched.
- **Freeze 3 → freeze 4 differences (manifest diff):**
  - `core/include/vss/controllers.hpp` (line 21), `core/src/controllers.cpp` (lines 29 and 48), `core/src/mv_engine.cpp` (line 135): comment text only, checked with `diff`.
  - `core/tests/test_bnr34.cpp`, `core/tests/test_mv_model.cpp`, new `core/tests/m1_replica.hpp`.
  - `packages/bnr34_vspec2_2000/states/idle_warm.json.provenance.json`. The state file `idle_warm.json` is unchanged (sha256 `6bfc3696940ec066af7d…` in both snapshots).

### Builds

- Both builds were configured from the snapshot with CMake, Ninja, Release, `VSS_TEST_COMPONENTS` ON (`bld/on`) and OFF (`bld/off`).
- Compiler MSVC 19.44.35230 (`cl` 14.44.35207, Hostx64/x64). Flags `/fp:precise /W4 /permissive- /utf-8 /EHsc /Zc:__cplusplus` and `/O2 /Ob2 /DNDEBUG`.
- Build logs: `build/vr1b4-on.log`, `build/vr1b4-off.log`.
- Executables (sha256). They differ from freeze 3 because comment lines in the sources changed. `core_build_id` is the same string: `vss_core 0.2.0 (MSVC 194435230, Release, test_components=ON, hash_layouts 1,2)`.
  - `build/vr1b4-src/bld/on/cli/vss_cli.exe`: `124a3a678a978d95e605b16acfa4aab44ae676860ee1004a42975023241401c0`.
  - `build/vr1b4-src/bld/off/cli/vss_cli.exe`: `f5347f009fefebcdbb970df7c3ce56c64682e945dee17cccaa06a51a05b2abbc`.
- Implementation test suite, for information: `ctest` on `bld/on` passed 43 of 43, including the freeze-4 tests in `test_bnr34` and `test_mv_model`. `bld/off` has no registered tests. Logs: `build/vr1b4_ctest_on.log`, `build/vr1b4_ctest_off.log`.

### Validation tools

Rebuilt against the freeze-4 snapshot's `vss_core.lib`. The build line is in each source header.

- `tools/pkgkeep.exe`: sha256 `4ca1bc6f630ba37344a3d6b8ce6e41adb4eeeb49f629a2921d7269c5a6753ad3`. Used for V-14 a, d and i (API half).
- `tools/hashcov2.exe`: sha256 `82b7b2f73d61097648ed99b0ce7a6c76d613363bf1f3c14f4f6365a4d56ebcbb`. Used for V-04 d(ii), layout 2.

### Packages

- BNR34 `bnr34_vspec2_2000`: package hash `22d0ed44b27b042d1425125054014deb890f19582034a213206fd3b445a95afa`, unchanged from freeze 3.
- Test package `prescribed`: `f7aa863e4a463df4b62a67cb8a342f0108f1b8571384515fdff1096e4de7ebd5`, unchanged.
- FX-SMOOTH package copies (V-09 A, corrected fixture with α_S 0.025):
  - `V09A/dt1000us/`: `7d1d1e552bf2aada0a14f14fa595b0c31b6f93f490c7799086b0da94347159ac`.
  - `V09A/dt2000us/`: `5774083c38e134a6ff1b3058ce3f64610155d8fc2294a83f25ce90e54d686e61`.

### Byte identity with freeze 3 (lead request)

- Every rev-1 output file (`build/vr1b3-run/out`, a copy of the rev-1 folder) was compared with its rev-2 counterpart. `V09A*` is excluded because d2.12 changed its fixture. The V-09 B ladder (d2.10 scenario) and the C ladders are included.
- **1,418 files compared:**
  - 1,131 are byte-identical.
  - 287 are identical after normalising only the snapshot path (`vr1b3-src` → `vr1b4-src`), the run folder (`ENG-001-I1b-1` → `ENG-001-I1b-2`) and `wall_time_s`. They are `run.json` (247), `replay.json` (24), `refusals.json` and `refusals.txt` (2; they quote the command line) and the renamed V-05 k files.
  - 0 other differences.
- **Renamed V-05 k runs (d2.11):**
  - Rev-1 `V05k_path1_diag_label2` (label 2) equals rev-2 `V05k_path1`.
  - Rev-1 `V05k_path1` (label 3) equals rev-2 `V05k_path1_d210_label3`.
  - Every file matches; the `run.json` files differ only in their own run name.
- Every rev-2 output has a rev-1 counterpart, apart from `V09A*`, `V09B2_*` (new scenario) and the renamed V-05 k run.

### Scripts

- All scripts are in `validation/scripts/I1b/`. Their rev-2 hashes are in this RUN.manifest, and the rev-1 hashes are in rev 1's RUN.manifest.
- Changed for rev 2:
  - `lib1b.ps1`
  - `run_v05k.ps1`
  - `run_v09.ps1`
  - `run_v09a.ps1`
  - `hashcov2.cpp`
  - `pkgkeep.cpp`
  - `make_results.ps1`
  - this header
- The I1a sub-case reruns (`rerun_pedals.ps1`, `rerun_core.ps1`, `rerun_v05.ps1`) are copies of the committed I1a scripts, run through `libport.ps1`. Edits in the copies are marked "I1b:".

### Reproduce

From the repository root, with `VSS_VRUN=ENG-001-I1b-2` and `VSS_SRC` unset (default `build/vr1b4-src`):

1. Build `tools/hashcov2.exe` and `tools/pkgkeep.exe`.
2. Run `pwsh -File validation/scripts/I1b/<script>.ps1` for each of:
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
3. Run `make_results.ps1`.

## 2. Disclosures and open points

### Rules set after seeing a result (cases d2.11 and d2.12, §7)

1. **V-05 k path 1.** Hook 16 is armed at label k_f = k_p + 2 (0-based). The d2.10 label-3 run is kept as information. Set after the rev-1 INCONCLUSIVE.
2. **V-09 B.**
   - New scenario IN-TAP-HOLD-B. The hold α_B is chosen by a pre-registered rule, and from d2.12 the scenario runs with `--freeze-idle-pi`.
   - Set after the rev-1 FAIL, before any IN-TAP-HOLD-B result was read.
   - The d2.10 run is kept as information.
3. **V-09 fastest-dynamics rule.**
   - Gated as h·λ_max ≤ 1.0 on the load-time runs (d2.12; d2.11 had ≤ 2.785). This is looser than d2.10's τ/10, and it was set after the rev-1 FAIL.
   - At dt = 1 ms, h ≈ 0.9 τ: the step is stable but does not resolve τ. Accuracy at the stiff points is shown by C1–C4.
4. **V-09 A.**
   - Fixture α_S 0.025 and ladder {0.03, 0.0275, 0.02625} (ENG-001-FXS1), set after the rev-1 INCONCLUSIVE.
   - A does not block I1b if B and C pass. This loosens the gate status. A must pass before I2 closes.
5. **Inherited from rev 1, unchanged** (see rev 1 §2): the V-07 c exact wrap rule; V-03 "RPM toward idle" evaluated at 10 s; the V-15 i exclusions removed.

### Events during this run

1. **A first freeze-4 batch was stopped and set aside.**
   - It was started before R13v and wrote into the rev-1 folder. I stopped it when R13v arrived, with run_v15 incomplete.
   - Its run_v09 exited with an error, and I did not open its V-09 output.
   - The batch is in `build/vr1b4-partial-sealed/`, unread, and is not evidence.
   - The rev-1 folder was restored from `build/vr1b3-run` and checked against its RUN.manifest. All data files match; the only mismatches are the rev-2 script edits.
2. **Script defect, fixed and rerun.**
   - In `run_v09.ps1`, the α_B selection flag `$q` overwrote the global column list `$Q`, because PowerShell names are case-insensitive. The second α_B ladder then asked for a column named "False", and the script stopped.
   - The flag is renamed `$qual`. In the fastest-dynamics block, `$src` is renamed `$nsSrc` so that it does not overwrite `$Src`.
   - `run_v09` was rerun in full, and only the rerun is reported.
3. **Cases-file incident before V12.** My script emptied the cases file, and I restored it to V11's exact hash. This was reported to the lead, and no evidence depends on it.

### Open points for the lead

1. **V-09 B (INCONCLUSIVE, pre-registered rule).** No α_B in {0.2, 0.15, 0.1, 0.05} qualifies.
   - With 0.2, 0.15 and 0.1, every ladder run reaches the rev limiter. Peaks are about 8,001–8,007 rpm. At α 0.2 and dt 1 ms the limiter first engages at t = 2.899 s, during the hold.
   - With 0.05 the limiter never engages (0/0/0 ticks), but all three runs peak at 7,596.4 rpm at t ≈ 4.003 s, at the end of the hold. That is above the 7,500 rpm margin.
   - The tap (1.0 over 0.5–0.6 s) reaches only 2,251 rpm before 2.0 s, so the hold exceeds the margin, not the tap.
   - Under d2.12, B is not gated on a value that fails selection. The script does not report the convergence figures of the α 0.05 ladder, and I have not read them.
   - Any change to the scenario or the margin needs a new pre-registered draft.
2. **V-09 A passes on the corrected FX-SMOOTH.**
   - The fixture validation generated settled at 2,950.64 rpm (T_ref 195.625 N·m). That is inside 3,000 ± 50 rpm by 0.64 rpm, because the pre-registered bisection stops at its first steady point in the band.
   - The engineer's note gives 2,994.99 rpm at 185 N·m.
   - ENG-001-FXS1 is under review. If it changes, A is rerun.
3. **R3f-L1 (E8):** still waiting.

### Not run in this run

- **I2 or UI items:** V-02 d; V-03 g and i1–i6; V-04 e; V-06; V-07 e; V-08 b2 and d; V-11.
- **V-12 a–d:** I1a test component only; not rerun in I1b.
