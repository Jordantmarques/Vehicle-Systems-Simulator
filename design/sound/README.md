# design/sound: engine sound demos (ENG-001 D7, D8b, D8c, D8d)

Design demos, not shipped assets. The method is in design/ENG-001_sound_samples.md, and the sources and licences are in design/ENG-001_sound_sources.md.

| File | What it is |
|---|---|
| `D8d_demo_outside.wav`, `D8d_demo_in_car.wav`, `D8d_demo_checks.txt` | D8d, the current demo. D8c with R25's fixes: fully causal smoothing, and no grain replayed in two consecutive cycles. Same levels as D8c. |
| `D8c_demo_outside.wav`, `D8c_demo_in_car.wav` | D8c, kept for comparison. The same 14 s run as D8b, rendered causally, with frozen levels. The pops, blow-off and whistle are much quieter than in D8b. |
| `D8c_demo_checks.txt` | The renderer's checks for the D8c demo. |
| `D8b_demo_outside.wav`, `D8b_demo_in_car.wav`, `D8b_demo_checks.txt` | D8b, kept for comparison. Its decoration level is wrong: about +26 dB peak over the engine. |
| `D7_demo_*` | D7, fully synthesized. The user rejected it as "too smooth". |
| `src/` | The scripts, the demo scenario, the tracked source list (`sources.json`) and the clearance list (`clearances.json`). |
| `check/` | Listening-check clips. This folder is git-ignored and holds no deliverables. |

## Credits (the D8b, D8c and D8d demos contain these recordings, modified)

- "Nissan Skyline GT-R R34 V-Spec - Raw Sound 4K" by Matteo Torrisi Officina Del Pilota, licensed under CC BY 3.0 (https://creativecommons.org/licenses/by/3.0/).
  - Original: https://www.youtube.com/watch?v=GWgYGT9IM4E.
  - Copy used: https://commons.wikimedia.org/wiki/File:Nissan_Skyline_GT-R_R34_-_engine_and_exhaust_sound_(YouTube_GWgYGT9IM4E).opus.
  - Only 0:01.5–0:13.5 is used. It was cut into single engine-cycle grains, re-timed and re-pitched to the simulation, and mixed with synthesized sound.
- CC0 recordings from Freesound (no credit required; given as a courtesy). Short excerpts were cut, filtered and level-changed:
  - "Turbo Spooling and Blow Off.WAV" by EwanPenman11, https://freesound.org/people/EwanPenman11/sounds/659544/ (blow-off);
  - "WRX - Exhaust sounds" by ulose2piranha, https://freesound.org/people/ulose2piranha/sounds/273334/ (turbo whistle loop);
  - "Wildcards Drag Race 2025" by inspire153, https://freesound.org/people/inspire153/sounds/828733/ (pops).

The D7 demo contains no recordings.
