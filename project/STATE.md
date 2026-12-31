# Project state

Last updated: 2026-12-30 by the lead (Claude Code main session "Vehicle Systems Simulator").

## Last verified behaviour

I1b, the BNR34 RB26DETT mean-value engine model in the headless C++ core, PASSED its gate. It covers throttle flow, η_v, boost, friction, starter, idle PI with A_min and anti-windup, the limiter, the dyno absorber and the per-stage fault guard.
- Code review: R11 → R11b → R11c PASS on freeze 4 (project/changes/manifests/ENG-001-I1b-4.manifest, 7bcea7e2…).
- Validation:
  - VR1b rev 2 (validation/runs/ENG-001-I1b-2): 117 PASS, 4 INFO, V-09 B INCONCLUSIVE.
  - Rev 3 (ENG-001-I1b-3): V-09 B PASS.
  - Rev 4 (ENG-001-I1b-4): params .8 byte-identical, 8/8.
- Evidence review: R15v PASS.
- Committed as 0.2.0.

Demo: `pwsh -NoProfile -File tools/build.ps1`, then `build/test/cli/vss_cli run --package packages/bnr34_vspec2_2000 --scenario packages/bnr34_vspec2_2000/scenarios/idle_warm.json --out <dir>`. Writes trace.csv (rpm, p_m, p_b, …), events.jsonl and hashes.csv.

## Current task | ENG-001 (first running engine path, R34 BNR34 V·spec II 2000)

Task record: project/changes/ENG-001.md. Binding spec: project/changes/ENG-001.contract.md (revision C2.28). Reviews: project/changes/ENG-001.reviews.md. Decisions: project/DECISIONS.md.

| Item | Owner (session) | State |
|---|---|---|
| Engineering spec rev 10 + params 2026-12-30.8 | vehicle_engineer (design pane) | PASS (R3g, R3h); package hash 945f606b… |
| ADR-001 rev 10 | systems_architect (design pane) | PASS (R16); A10-L1 + nits for next revision |
| UI + engine visual design | product_designer (design pane) | user decisions recorded; D6e CHANGES REQUIRED (R16 LOWs) → D6f (Schematic turns off when engine hidden, ui §6 item 6, non-colour greyed cue) |
| Engine sound | product_designer + vehicle_engineer | synthesized D7 demo rejected by user ("too smooth"); D8 sample-based concept frozen, not reviewed; waiting for downloads (A1 confirmed CC BY by the user; B1, B3, B6 from Freesound) |
| Validation cases | validation_engineer (vss-review) | V14 (d2.13) passed with I1b evidence (R15v); next draft: R15v F-2/F-3/F-4/F-6 + merge I2 draft |
| I1a core | implementation_engineer (vss-build) | PASSED; 0.1.0 |
| I1b engine model | implementation_engineer (vss-build) | PASSED; 0.2.0 |
| I2 (Godot app, engine visual, audio) | implementation_engineer + technical_artist | next; queued in the first I2 freeze: C2.26 load checks + hook 18, hooks 13a and 19 (C2.28) |
| Car model | technical_artist | cleaned body art/export/bnr34_body.glb, user approved |

## Open review blockers

- D6e → D6f recheck.
- D8 sound: samples, then a demo for the user, then review.
- Process: the lead twice let frozen paths change during an open run (freeze 3 over freeze 2; E8c during R15v). Rules C2.24, C2.25 and C2.27 now apply. The lead gives go-aheads only after confirming that no run or review is open.

## Known limitations (carry forward)

- No factory service manual. Engine data comes from secondary sources only, and several values have a single source. Cylinder numbering and rotation are estimated. The RB26 intake side and bore pitch rest on enthusiast sources (engineering/ENG-001_rb26_geometry_sources.md, not frozen).
- The engine model is reduced-order (mean-value). Turbo shaft speed is illustrative, and dynamic accuracy is unsupported. The starter is on for only about 39 ms, because the engine fires at once (no cranking-enrichment model).
- V-09 B observed order is about 1.2–1.3 at the gated step sizes. This is pre-asymptotic, caused by the full-pedal tap. Under refinement it rises to about 2.4–3.5 (R15v).
- The car body is a modified CC BY model, visual only. There is no engine model in 3D yet.

## Version control

Repository https://github.com/Jordantmarques/Vehicle-Systems-Simulator, branch main.
- Current version: 0.2.0, I1b passed.
- Run-folder bulk outputs (out/) are git-ignored, except for I1a-2. RESULTS, RUN.manifest, scripts, inputs and results JSON are committed.
- third_party/godot-cpp is a submodule at 7d69bf2.
- art/source/ (including art/source/sound/) and build/ are git-ignored.

## Next task

Walk the user through the Freesound downloads. Then:
- the design pane builds the D8 sample demo for user approval;
- D6f and its recheck;
- vss-build starts the I2 freeze plan (Godot app shell, engine visual, C2.26/C2.28 hooks).

## Update 2026-12-30, version 0.2.1

### I2-1a closed
I2-1a adds the C2.26 load-time state check, hook 18 and `vss_cli --load-unchecked`. It passed:
- R23, the code review (PASS);
- V-14 j–l, validation runs ENG-001-I2-1a-2 and -3 (PASS); run -1 is void.
- The core version string is unchanged until the I2 milestone.
- Run outputs that are not committed are listed in project/changes/ENG-001-I2-1a.commit_exclusions.txt.

### Reviews passed
- ADR rev 12 (R22) and ADR rev 13 (R27). Rev 13 is committed.

### Open work
| Item | Status | Next |
|---|---|---|
| D6i | CHANGES REQUIRED (R28) | D6j |
| D9 | CHANGES REQUIRED (R27) | D9 rev .2 |
| D8c sound | CHANGES REQUIRED (R25) | D8d |
| ART2 engine blocking | CHANGES REQUIRED (R26; rods, metadata) | ART2b, with the detailed model in real colours |
| I2 plan rev 4 | under R29 | — |
| Cases d2.16 → V17 | waits for D6j | — |
| ADR rev 14 | queued: R27 lows, new nodes, frame and crank sense, About focus rule | — |

### User decisions today
All are recorded in DECISIONS.md:
- the A1 listening check;
- the D8b and D8c sound;
- D9 approved;
- engine visual details 4 and 5;
- RB26 blocking direction, colours and detail;
- the engine bay;
- the R1 licence;
- local paths.

### Waiting on the user
- The R1 audio download (yt-dlp).

### Privacy
From this version on, committed files contain no local user paths: the 8 art/review PNGs were stripped, and AGENTS.md has a new rule. Older history is unchanged (user decision).

## Update 2026-12-31, version 0.2.2 (commit 89822c6)
- Sound method D8e has passed: R21, R25 and R30, plus the closure check. The demos and their credits are in design/sound/.
- The user approved the final engine look (G-ENG). The ART2b/ART3 geometry review (R32) is running.
- Under review: ADR rev 14.1 (R34) and D6j with D9 rev .2 (R33).
- I2-1b is in progress at vss-build.
- Waiting on the user: the R1 audio download.
