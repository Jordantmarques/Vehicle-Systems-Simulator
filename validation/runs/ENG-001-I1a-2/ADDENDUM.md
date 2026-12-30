# ENG-001-VR1a-2 addendum | V-03 h5, h6 (validation_engineer, 2026-12-30)

- **Revision under test:** `project/changes/manifests/ENG-001-I1a.manifest`, sha256 **9768463fe52fa2091b0322670ed77a05ed0e669e496e32faa97e496979a55ad4**, plus data/BNR34.engine.params.json (1701f76e…, ENG-001-E4). Before running, all 55 manifest entries were re-checked against disk: 0 changed.
- **Build:** the same VR1a-2 build, `build/vr1a2/cli/vss_cli.exe` sha256 595d4b6d4c91ad371b6d864a261b4ddb5a10a1a85d3331992b3e6e5eaf896d36 (unchanged since RESULTS.md). Hardware as in RESULTS.md.
- **Cases:** validation/ENG-001_cases.md draft 2.6 (manifest ENG-001-V7, sha256 of the file 0f71deb893fd96f53564d16f1b3b586d2975fafbf7a3ab27783d18d355a1c189), V-03 h5 and h6 (R6v L-6). They are additions, not in the gating set of RESULTS.md.
- **Reproduce:** with `VSS_VBUILD=vr1a2` and `VSS_VRUN=ENG-001-I1a-2`: `pwsh -File validation/scripts/I1a/run_addendum.ps1` (sha256 4313ae42aef468563d8b0bbf7da7ca7684d411f5ac12833555cdfab1df0347f9; lib.ps1 at the time of the run 2850d54fa18f33fd9f5f8d02e322a74921785ec723a06fd26959249b7cf0d179). **Current lib.ps1** (after the R7v revision): d8ae82d0f4a8f654cc0e938dadde824f42aeb4d542b5dc8df1fbd0ca358a0865 (R7vb). Rerun with it on 2026-12-30 into a scratch run folder on the same build/vr1a2: all 3 results PASS; 16 of the 20 output files byte-identical; the 4 run.json files differ only in the scenario path and wall_time_s. Scenario JSON in scenarios/, outputs in out/V03h5*, out/V03h6*.
- **Summary: 3 PASS of 3** (h5, h6, and one negative control).

| Case | Sub | Expected | Observed | Tolerance | Result | Evidence | Note |
|---|---|---|---|---|---|---|---|
| V-03 | h5 (d2.6) | key held; key_w false then release_all at k_r: p=0 over [k_r, 3.2 s); key-down at 3.2 s is an edge: p(3200)=r_up | p(1499)=1; p==0 over [1500,3200): True ; p(3200)=0.006666666666666667 | exact; r_up 1e-12 | **PASS** | out/V03h5 |  |
| V-03 | h6 (d2.6) | focus_lost then key_w false at k_r (adapter pattern), key-down at 3.2 s with no focus_regained: p=0 over [k_r, 3.2 s), p(3200)=r_up; p and H identical to release_all in place of focus_lost | p(1499)=1; p==0 over [1500,3200): True; p(3200)=0.006666666666666667; p vs ref: identical; H vs ref: identical | exact; r_up 1e-12 | **PASS** | out/V03h6, out/V03h6_ref |  |
| V-03 | h5 control | negative control for h5: without the key_w false, the 3.2 s key_w true is not an edge (raw already true), so p stays 0 | p==0 over [1500,4000): True; p(3200)=0 | exact | **PASS** | out/V03h5_control | Shows h5 detects whether the raw key-up was tracked through the release. |

- The control (key held, release_all, key_w true at 3.2 s, with no key-up) keeps p = 0, so h5's p(3200) = r_up comes from the tracked key-up, not from the press alone.
