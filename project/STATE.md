# Project state

Last updated: 2026-12-30 by the lead (Claude Code main session "Vehicle Systems Simulator").

## Last verified behaviour

The I1a headless C++ core (crank driven by a test-only prescribed-speed source) PASSED its gate: independent code review R6b, validation VR1a-2 53/53 PASS on manifest 9768463f…, evidence review R7vb. Committed as 0.1.0.

## Current task | ENG-001 (first running engine path, R34 BNR34 V·spec II 2000)

Task record: project/changes/ENG-001.md. Binding spec: project/changes/ENG-001.contract.md (revision C2.11). Reviews (verbatim verdicts): project/changes/ENG-001.reviews.md. Decisions: project/DECISIONS.md.

| Item | Owner (session) | State |
|---|---|---|
| Stack: C++20 core + Godot 4.8 GDExtension + Blender | user approved | toolchain installed and verified (ENG-001.md "Toolchain") |
| Engineering spec rev 5 + data 2026-12-29.3 | vehicle_engineer (vss-design) | PASS (R3d); E6 lows next (adds idle_pi_stall_rpm) |
| ADR-001 rev 5 | systems_architect (vss-design) | PASS (R3d); H1 closed; A6 lows next |
| UI design / 3D mockup | product_designer (vss-design) | user APPROVED; D4b PASS (R4c); 3 LOWs carried to I2 |
| Validation cases | validation_engineer (vss-review) | draft 2.6 (R8v CHANGES REQUIRED, no I1a gate affected); draft 2.7 next |
| I1a core | implementation_engineer (vss-build) | PASSED (R6b, VR1a-2 53/53, R7vb); committed 0.1.0 |
| I2 toolchain | implementation_engineer | godot-cpp 10.0.1-stable (7d69bf2) built; export templates installed; Python 3.13 installed |
| Car model | technical_artist (in-session subagent) | BlendSwap #92438 by tikiteyboo, CC BY 3.0; user chose NISMO S-tune look + cleanup; cleaned body art/export/bnr34_body.glb APPROVED by the user 2026-12-30 |

## Open review blockers

- I1b (engine model): steps 1–3 done in staging (C1/C2 +0.006 %, energy residual 4e-6 J, idle 950 rpm); step 4 (wiring into the frozen core files) starts after the 0.1.0 commit; then freeze, validation and review.
- I2: starts after I1 passes.

## Known limitations (carry forward)

- No factory service manual; secondary sources only, several single-source values (rod length, R34 cam centrelines, idle, limiter); cylinder numbering/rotation estimated.
- Reduced-order mean-value engine model; turbo shaft speed illustrative; p_b lag not mass-conserving; dynamic accuracy unsupported (no independent traces).
- Car body is a modified CC BY model with NISMO S-tune bodywork (visual only); no engine bay or real interior yet.

## Version control

Repository https://github.com/Jordantmarques/Vehicle-Systems-Simulator, branch main. 0.1.0 = I1a gate passed (reviewed files only; I1b work in progress stays uncommitted until reviewed). Rule since R8v: commit each revision as soon as it passes review. third_party/godot-cpp is a submodule at 7d69bf2. art/source/, build/ and preliminary validation outputs are git-ignored.

## Build and launch (I1a)

`pwsh -NoProfile -File tools/build.ps1` (configure + build + ctest, build/test). CLI: `build/test/cli/vss_cli --describe --package core/tests/packages/prescribed`.

## Next task

Give vss-build the step-4 go for I1b; design applies A6/E6 lows; validation writes draft 2.7; then I1b freeze, validation run and independent reviews.
