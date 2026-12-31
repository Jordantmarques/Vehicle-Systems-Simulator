# ENG-001 — Sample-based engine sound: method (D8, part 2)

- Task: ENG-001-D8h (product_designer with vehicle_engineer). Rev 2026-12-31.8. Supersedes rev .7 (D8g; R30 hardening check PASS with R30-L5), rev .6 (D8f; R30 check PASS), rev .5 (D8e; R30 closure check PASS), rev .4 (D8d; review R30: **PASS**, 4 LOW, 7 nits; D8d is the accepted method for I2-7), rev .3 (D8c; review R25: CHANGES REQUIRED, 2 MEDIUM, 4 LOW; the user found its levels "about right"), rev .2 (D8b; the user said "Good direction"; review R21: CHANGES REQUIRED, 1 HIGH, 6 MEDIUM, 7 LOW) and rev .1 (D8).
- **Status**: the user compared the D8c demo with D8b and found the effect levels "about right" (DECISIONS "Engine sound D8c levels", 2026-12-30). D8d fixes R25's findings with the levels unchanged, so no new listening is needed (lead ruling on R25). The re-render is offered to the user for information. The V-16 c gate for windows with grains is R25's modified rule, accepted by the lead (§5).
- Why: the user rejected the D7 character as "too smooth… it must be more crispy" and allowed recorded samples (DECISIONS.md, 2026-12-30). On D8b the user said "Good direction: keep the sample-plus-synthesis approach and refine it" (DECISIONS "Engine sound D8b demo").
- Sources: design/ENG-001_sound_sources.md rev .4.
  - Of the RB26 recordings only **A1** is used, and of A1 only **0:01.5–0:13.5**, the span the user heard as engine-only (DECISIONS "Sound source A1 listening check").
  - B1, B3 and B6 (CC0) give the one-shots.
  - Code enforces both through the tracked clearance list `design/sound/src/clearances.json` (§3).
  - Everything the grains cannot cover comes from the labelled synthesis fallback (§1.5).
- Kept from D7/D7b unchanged:
  - the decided items: Balanced; turbo whistle and blow-off Full by default; slow motion at event rate; pause silent; listener at the orbit camera with Driver's seat; first launch on at 60 %, M mutes;
  - the S1–S4 proposals;
  - the seam: render-thread producer, rings, seqlock clock, StepRecord, hook 17 (D7b §2.3);
  - the timing budget D (D7b §6), with **no added delay**;
  - the isolation rule: audio never writes sim state.
  - The D7b appendix A (C2.25 draft) §1 clause "uses no recordings or sample packs" is superseded by the user's decision to allow recorded samples (see the sound.md rev note, R21 L3).
- Demo: `design/sound/D8d_demo_outside.wav` and `D8d_demo_in_car.wav` (14 s, 48 kHz mono, turbo/BOV at Full).
  - They come from the same sim run as D7b and D8b: scenario `design/sound/src/demo_scenario.json`, package hash 945f606b…, final H 57be533b1a6ea775.
  - Results are in `D8d_demo_checks.txt` (re-rendered for D8e, checks only) and §5; credits are in `design/sound/README.md`.
  - D8b's and D8c's files are kept for comparison.

## Changes in rev .8 (D8h; R30-L5, ADR rev 14.3)

The demo WAVs and the checks file are **byte-identical** to D8g's.

| Source | Change |
|---|---|
| R30-L5 | render_samples re-checks every grain and one-shot against the tracked clearances.json itself. Each one's source must be listed with the same sha256 and licence, and its source span must lie inside a cleared span. Otherwise the bank is refused unless `--test` is given. A bank that copies the tracked hash into its record no longer passes (§3). |
| ADR rev 14.3 (R35) | §4 follows hook 17: the binary64 pointer recurrence and the slew segments; the fetch oracle with its tolerances; tail-fade reads are not fetches; the end causes `underrun` and `run_end`, with their precedence; the onset check by elapsed output time; the logged `rpm` and `rpm_stale`; no audio capture, so the content check is offline-only. |
| ADR rev 14.3 (R35-N2, N3, N6) | design/ENG-001_sound.md rev .4 §2.3: the AudioFrame `paused` flag; a stale `fired`; a StepRecord keeps the last 64 events; tick and frac come from event_log. |

## Changes in rev .7 (D8g; R30 hardening, lead notes)

The demo WAVs and the checks file are **byte-identical** to D8f's.

| Source | Change |
|---|---|
| R30 hardening | render_samples no longer trusts the bank's own `tracked` flag. It hashes the tracked `design/sound/src/clearances.json` and accepts a bank only when the bank's recorded `clearance_list.sha256` equals that hash, unless `--test` is given (§3). |
| Lead note | The header cites the sources doc as rev .4. |
| Lead note | §2 restates that AudioFrames from ticks run while paused do not start slices (ADR rev 14.2 R34-N2). |

## Changes in rev .6 (D8f; ADR rev 14.2, review R34; text only)

The demo WAVs and the checks file are **byte-identical** to D8e's.

| Source | Change |
|---|---|
| R34-M1 | Condition 1 and the slow/step onset check gate only slices with hook 17 `end_cause` = `"normal"`. Slices ended by a resync, a pause fade, a step cut, a reset or load, or a fault are counted by cause and not gated (§4). |
| R34-L1 | In step mode the event's tick, fraction and rpm come from the StepRecord event's own `tick`, `frac` and `rpm` fields (design/ENG-001_sound.md rev .3 §2.3) (§2). |
| R34-L2 | For I2-7, condition 2 includes hook 17's fetch witness. The read-index option of rev .5 is now named (§4). |

## Changes in rev .5 (D8e; review R30 lows and nits; text and checks only)

The demo WAVs are **byte-identical** to D8d's. Only the checks file was re-rendered.

| R30 | Change |
|---|---|
| L1 | The I2-7 handoff reads the EVO prediction from the AudioFrame history (ring A). §4 follows ADR rev 14.1's hook 17 (§4, §7). |
| L2 | Offline, condition 2 is true by construction. I2-7 needs a content time-scale check, or the hook 17 read index checked against the samples consumed (§4, §5). |
| L3 | render_samples prints the bank's clearance record in the checks and refuses an untracked bank, or one without a record, unless `--test` is given (§3). |
| L4 | The class-split shift against D8c comes from the new grain sequence, not from ceil (§5). |
| Nits | The jump includes up to 0.69° of EVO rounding (§4). The validation handoff no longer asks for acceptance (§7). The repeat stat counts each bin once per cycle. The sources doc header and its demo list are updated. check_clips refuses a missing or other-drive out_dir (vehicle_engineer). |

## Changes in rev .4 (D8d; review R25)

| R25 | Rev .3 (D8c) | Rev .4 (D8d) |
|---|---|---|
| N1, causality | The synthesized-share weight was smoothed by a centred 5 ms mean, so it looked 2.5 ms ahead. | A **trailing** 5 ms mean: a sample uses only the 5 ms before it (§1.5). Events are placed on the first sample at or after their time (ceil, R25 nit). R25's perturbation sweep (18 times × 4 modes) now shows 0 changed samples before T in every layer and in both WAVs (§5). |
| N2, grain repeats | The cycle number was doubled (angle_deg is already the total angle), so the "not cycle n − 1" rule never applied: 84 of 264 consecutive same-bin cycles replayed the previous grain. | n is the consecutive cycle number. A new stateless rule never gives the same index in a bin to two consecutive cycles (§1.1). The stat counts the grain actually played in the real previous cycle: **0 of 264** pairs (74 more pairs fall in bins with a single grain, where a repeat cannot be avoided). |
| V-16 c (lead ruling) | A proposed gate, not accepted. | R25's modified gate, with all four conditions (§4, §5). The renderer measures the jump from the read pointer it actually used and the playback rate from that pointer, per window. |
| L1–L4 (vehicle_engineer) | — | The clearance list's sha256 is recorded, and a list other than the tracked one is refused unless `--test` is given. Reversed or non-finite spans are refused. check_clips writes only under `design/sound/check/` or outside the repository. Stale licence text fixed (§3, sources doc). |

## Changes in rev .3 (D8c; review R21 and the decoration-level fix)

| Item | Rev .2 (D8b) | Rev .3 (D8c) |
|---|---|---|
| R21 H1, timing (lead ruling: causal) | Each cycle's grain was mapped onto all seven EVO times of that cycle, which needs up to one cycle of future events. | **Causal.** At each EVO the next EVO is predicted from the speed and its slope. The slice is read toward the prediction and jumps to the next slice when the real EVO arrives (§1.1). No future event is used and no delay is added. |
| R21 M5, grain choice | A shared, stateful RNG with a "last pick" memory. | **Stateless.** A hash of (seed, cycle number from the event angle, load, bin), never repeating cycle n − 1's grain. Pops and crack noise are hashed per event (§1.1, §1.3). |
| R21 M4, stretch class | Per cycle (grain span / cycle span). | **Per slice**: the read rate of each 120° piece. The worst value is reported per class (§1.5, §5). |
| Decoration levels (found by vehicle_engineer) | One-shots were divided by the grain-bed RMS, which put decoration peaks about +26 dB over the engine. | Levels are fixed relative to the engine reference E_REF: BOV +6 dB peak and whistle −12 dB RMS at full boost; pops +6 dB ± 4 dB peak (§1.3, §1.4). The user found them "about right". |
| R21 L5, levels | Measured per run and peak-normalised. | Frozen constants K_SYN, G_BED, E_REF and the master gains (§1.6). |
| R21 M3, checks | The firing check ran on the outside mix, and the "bed" rows were degenerate. | The check runs on the **engine bus** (no decoration) and per layer, with the grain count and synthesis share for each window. An empty layer reads "no signal". A gate is **proposed** for windows with grains (§5). |
| Read-back | A blind tracker on the outside mix. | Gated on steady frames of the engine bus. Ramps and the limiter are reported against a synth-only reference (lead ruling (a)+(c)). |
| R21 M1, M2, M6 | The licence gate checked hash and licence only, and the spans lived in git-ignored data. | A tracked `clearances.json` is enforced in code (spans, sources, confirmations). check_clips is gated. `sources.json` is tracked. A reproduction section is added (§3, §8). |
| R21 L1, L2, L4, L6 | — | Numbers corrected (§3, §5). Credit file and URLs added. Anchor defined (§1.1). Stepping specified (§2). |

## 1. Method: phase-locked granular playback plus exact event layers

Two kinds of layer. **Recorded** layers carry the timbre. **Event** layers come from the simulation and carry the timing.

### 1.1 Recorded tonal bed: one grain per engine cycle, read slice by slice from EVO to EVO (causal)
- **Grain bank (offline, §3).** A grain is one 720° engine cycle of A1, with six firing pulses. It has seven marked slice onsets: the six pulses plus the next cycle's first.
- **Anchor (R21 L4).** A grain's slice onset is the zero of its demodulated firing phase (§3 step 3). In the recording this is the phase reference of the firing fundamental, not the start of the pulse.
  - R21 measured on D8b that the recorded bed's firing fundamental peaks +1.5° after the sim EVO (spread −4 to +4°).
  - The synthesized transient's fundamental peaks at +19°, because of its 0.25 ms attack and the band-pass delay.
  - The onset is placed on the EVO with no offset. So the recorded pulse rises slightly before EVO, and the synthesized crack follows it by about 17° (0.7 ms at 4,000 rpm). That is below the D7b ±1 ms event budget, so no offset is added.
- **Cycle start (cylinder-1 EVO).** At each cylinder-1 EVO the renderer reads the speed and T_indicated from the newest completed tick. From these it chooses the bins, load blend, level and grains for the whole cycle.
  - The cycle number n comes from the event's total crank angle: n = round((angle − 121°) / 720°), so consecutive cycles have consecutive n (D8d; D8c added the revolution count a second time, R25 N2).
  - Grain index, with N grains in the bin (D8d, stateless, R25 N2): N = 1 gives 0. N = 2 alternates by the parity of n from a hashed per-bin start. For N ≥ 3, an even n takes hash(seed, n, load, bin) mod N. An odd n takes a hashed choice among the indices left after removing those of both even neighbours n − 1 and n + 1. Each is a pure function of its own cycle number. Two consecutive cycles are always one even and one odd, so they never get the same grain in a bin.
  - The choice depends only on the run, never on the order of rendering. So live and offline renders, resyncs and rate changes pick the same grains.
- **Each slice (EVO k to EVO k + 1), causal.**
  - At EVO k, the time to the next EVO (120° of crank) is predicted from the speed ω and its slope over the last 4 ticks: it solves 120° = ω·t + ½·ω̇·t², clamped to 0.5–2× of 120°/ω.
  - The grain's slice k is read from its onset at the rate r = (slice length) / (predicted time), so the read reaches the next onset exactly at the predicted EVO.
  - When the actual EVO k + 1 arrives, earlier or later, the read jumps to the onset of slice k + 1, under a 2.5 ms equal-gain sin²/cos² crossfade.
  - In the demo, the prediction error has a median of −0.02°, p90 0.14° and p99 0.36° of crank. The jump, measured from the read pointer actually used at the EVO sample, has a median of 0.20° and a maximum of 0.74° of grain (§5). It now includes the up-to-one-sample rounding of the EVO onto the output grid; D8c computed it from the plan at the exact EVO time, with a median of 0.04°.
- **Sequence check.** Each EVO must be the next cylinder in firing order 1-5-3-6-2-4. If the sequence breaks (for example after a ring event overflow), the rest of the cycle is synthesized, and grains resume at the next cylinder-1 EVO.
- **Speed and load blend.**
  - Two grains play in parallel, from the two bins bracketing the cycle-start rpm, crossfaded by log-rpm (equal power).
  - On and off load are blended by x = clamp((T_indicated − 20 N·m) / 200 N·m, 0, 1).
  - If a load group has no grain within 4.04 % of the rpm, the other group's grain is used. This is counted as a "load-group fallback".
  - The level follows (T_ind / 330 N·m)^0.6, between 0.15 and 1.2, as in D7.
- **Per-cylinder slices, the fuel-cut pattern.**
  - A slice whose cylinder did not fire is ducked by 18 dB.
  - A cylinder counts as unfired when its latest spark had `ecu.fuel_cut` set or `driver.ignition` = 0. The spark comes about 140° before the EVO, so this is known in time.
  - The limiter and ignition off are heard as gaps at exactly the cylinders the ECU cut (**physics-timed**).

### 1.2 Transient layer (D8-4 (a), on at −10 dB)
- A synthesized pulse sounds on every EVO, under the bed at −10 dB re the bed level. The same synthesis is the fallback bed (§1.5).
- It is crisper than D7:
  - Each pulse has a 0.25 ms attack and decays over 0.22 × the firing interval (0.35–4 ms).
  - The rear bank (cylinders 4–6) is 15 % quieter, with a 15 % longer decay.
  - Resonant bodies at 280 and 640 Hz plus a 95 Hz boom, low-passed at 6 kHz.
  - A 3 ms noise "crack", band-passed to 2–7 kHz, on every fired EVO. The noise is seeded by a hash of the event, so no stream state is needed.
  - Unfired EVOs give a soft puff, scaled by p_manifold.
- Each pulse uses the state of the tick that ended before its EVO (causal).

### 1.3 Overrun crackle and pops (D8-3 (a), occasional; decoration)
- Six pops are cut from B6 (CC0): 63 ms each, high-passed at 300 Hz, each normalised to a unit peak.
- They trigger on **unfired EVO events**:
  - in overrun: rpm > 2,500, p_manifold < 30 kPa, ignition on;
  - or within 300 ticks after a limiter cut starts.
- Each event is decided by hash(seed, event angle, cylinder) < 8 %. The pop and a ±4 dB gain come from the same hash.
- **Level (D8c)**: peak +6 dB re E_REF, so +2…+10 dB per pop (D8b: about +26 dB). The user found it "about right".
- The demo has 40 pops (D8b: 33). The hash picks other events than D8b's RNG did, at the same 8 %.
- The model has no afterfire. This is decoration, and the sound menu will say so.

### 1.4 Turbo, blow-off, start, valvetrain
- **Turbo whistle**: a 0.32 s loop from B3 (CC0) at 28.95–29.35 s, high-passed at 1.5 kHz. Its pitch follows the illustrative turbo speed: rate 0.6 + 0.8·rr, with rr = √(boost / 69 kPa). Its level at Full is rr² × (−12 dB RMS re E_REF). ILLUSTRATIVE.
- **Blow-off**: B1 (CC0) at 1.35–1.70 s, high-passed at 2 kHz. Decoration.
  - It triggers on the D7b rule: a pedal drop of more than 0.3 within 150 ticks while p_b − p_amb > 15 kPa.
  - It is placed at the end of the triggering tick (causal). The demo triggers it at 6.001 s and 9.830 s.
  - Its peak is +6 dB re E_REF at full boost, scaled by boost / 69 kPa.
- **Turbo/BOV setting**: Full as above; Subtle is 8 dB lower; Off removes the whistle and the BOV. Pops are not part of this setting.
- **Starter**: no cleared recording contains a start, so the demo has no starter sound. R1 may supply one (sources doc).
- **Valvetrain clicks**: not in the demo.
- All one-shot times were chosen by analysis, not by listening.

### 1.5 Fallback: stretched grains and synthesis (user choice "demo with what we have")
Each slice's class comes from the worst |r − 1| among the grains it reads. Here r is the slice's predicted read rate (§1.1), taken per piece (R21 M4).

| Class | Stretch | What plays |
|---|---|---|
| in rule | ≤ 4.04 % | recorded grains only |
| stretched | ≤ 15 % | recorded grains only, re-pitched |
| crossfade | 15–25 % | the grain weight falls linearly from 1 to 0, and the synthesized bed fills the rest |
| synth | > 25 %, no grain, or a broken sequence | the synthesized bed (§1.2) only |

The synthesized share is smoothed by a **trailing** 5 ms mean, so no sample reads a later slice's cover (D8d, R25 N1; D8c's centred mean looked 2.5 ms ahead). No grain is ever read beyond 25 % stretch.

### 1.6 Levels (frozen, R21 L5)
- K_SYN = 0.452 sets the synthesized pulse train to the grain-bed level.
- G_BED = 2.397 sets the engine bus to E_REF = 0.10 RMS (−20 dBFS) over the running part.
- Master gains: outside 0.846, in-car 0.853.
- These were measured once with `--calibrate` on this demo scenario and the D8b grain bank, and are fixed in `render_samples.py`. Nothing is measured per run, so a live renderer uses the same numbers.
- On this run both files peak at −1.0 dBFS, with 0 clipped samples.

### 1.7 Rejected alternative: rpm crossfade between long loops
Plain loop playback has no phase lock. The pulses would drift from the crank, the limiter cut pattern would be wrong, and stepping could not be per-event.

## 2. Time behaviour (same rules as D7b, with recorded material)
- **1×**: as in §1, causal, at the D7b delay D with no extra delay (lead ruling on R21 H1).
- **Slow motion (decided: event rate)**: below 1×, each 120° slice plays at its normal (1×) speed, starting at its cylinder's EVO time at the slowed rate. The read rate is the 1× rate for that rpm, with no prediction. Between slices there is silence or a short tail.
- **Pause (decided)**: a 50 ms fade to silence.
- **Stepping (S1; R21 L6)**: each EVO crossed plays one slice. Only the StepRecord's events start slices: the AudioFrames that D7b pushes for ticks run by a step or advance while paused do not, so no EVO plays twice (ADR rev 14.2 hook 17, R34-N2).
  - **rpm source**: the StepRecord event's `rpm` field, the end-of-tick speed of the event's tick, which the render thread fills from its AudioFrame history (design/ENG-001_sound.md rev .3 §2.3; ADR rev 14.2 R34-L1). The event's `tick` and `frac` come from the same record. This is the same value the 1× renderer would read. If the event is flagged `rpm_stale` (its tick left the 4,096-frame history), the player uses the given speed, and hook 17 logs the slice normally.
  - **Bin and grain**: the bin comes from that rpm and the event's load. The grain comes from the hash for that event's cycle number. The slice index is the cylinder's position in the firing order.
  - **Empty bin, or stretch beyond 25 %**: a synthesized slice (§1.2) at the same level. This is the common case today: 66 % of 1× time is synthesized.
  - **Ring event overflow or a broken sequence**: the step plays synthesized slices for the events it received and does not invent missing ones. The status line already reports overflow (D7b).
  - Fired/unfired gating is as at 1×. Other events keep their D7 one-shots. The 12-event rule and "step sounds play while paused" are unchanged.
- **Listener (decided)**: as in D7 §4. The demo's in-car version is the outside mix through two 700 Hz low-passes plus a 60 Hz boom.
- The demo exercises only 1×. Slow motion, pause and stepping are specified, not rendered.

## 3. Preparation pipeline (offline, reproducible)
The scripts are in `design/sound/src/`.
- prepare_grains, test_prepare_grains, music_scan and check_clips run under `blender -b --factory-startup --python <script> -- <args>`, which supplies numpy and decodes Opus through audaspace.
- **render_samples runs under Blender's bundled `python.exe -I`**, because it reads `sys.argv` directly.

The files and scripts:
- **`clearances.json` (tracked; R21 M1)**: one entry per allowed source. Each entry holds the id, sha256, licence, YouTube-origin flag, the user's confirmation, the DECISIONS entries and the cleared spans (`[start, end]` in seconds, or `"all"` for a whole CC0 file). A1 is cleared for [1.5, 13.5] only; B1, B3 and B6 for "all".
- **`sources.json` (tracked copy; R21 M6)**: file names, URLs, segments and one-shot times. It holds metadata only, no third-party content. The working copy beside the downloads in `art/source/sound/` must equal it.
- **`prepare_grains.py <source dir> <out dir> [--sources f] [--clearances f] [--test]`**:
  0. **Clearance list (R25 L1).** The list's file name and sha256 are recorded in `grains.json` (`clearance_list`) and `checks.txt`. A list whose sha256 differs from the tracked `design/sound/src/clearances.json` is refused (exit 4, nothing written), unless `--test` is given. Only the test uses it.
  1. **Licence gate.** A source is refused unless all of these hold:
     - its licence is CC0, CC BY 3.0 or CC BY 4.0, and its sha256 matches the file;
     - it is in `clearances.json` with the same id, sha256 and licence;
     - if it has YouTube origin (flagged; a youtube url, title or origin; or an id starting with "A" or "R"), it has `user_confirmed_cc_by: true` in both files and a DECISIONS reference.

     Every segment and one-shot must lie inside a cleared span; otherwise it is refused and not cut. A span whose start is not before its end, or with a non-finite bound, is refused with that reason (R25 L2). Such a span in the clearance list clears nothing.
  2. **rpm track.** 0.25 s Hann frames with a 50 ms hop, on a log-frequency grid.
     - Each rpm candidate from 550 to 9,500 is scored by the six-cylinder order pattern (`order_scores`).
     - A Viterbi path, costing 25·|ln ratio| per frame, gives the track and a confidence in dB.
     - Frames below 6 dB are not used.
  3. **Firing phase.** The envelope (low-passed at 800 Hz, 20 Hz trend removed) is demodulated against the tracked firing phase over 6 firing periods. This gives the phase φ and a lock strength.
  4. **Grains.** Onsets are taken where φ = 2πk; 7 onsets make a grain.
     - A grain is accepted if every interval is within ±3° and the lock strength is ≥ 0.2.
     - It is kept if its rpm is within ±2 % of a bin centre, with at most 8 per bin and load group.
     - There are **56 bins**: 950 × 1.04ⁿ up to 7,898, plus 8,000.
  5. **Load group "auto".** A tracked rpm slope above +300 rpm/s means on load; below −300 rpm/s, off load. Otherwise it is off load below 1,500 rpm and on load above.
  6. **One-shots.** Cut by name and time, with an optional high-pass and a seamless loop.
  7. **Normalising.** Grains to −20 dBFS RMS; one-shots to a −1 dBFS peak.
  - Output: `grains_<load>_<bin>.wav`, `oneshot_<name>.wav`, `grains.json` and `checks.txt`.
  - Result on A1 1.5–13.5 s: **127 grains accepted** (102 on, 25 off) of 1,064 tried. After the ±2 % bin rule and the cap of 8 per bin, **the bank holds 111** (86 on, 25 off) in 29 bins.
  - The D8d bank's 37 WAVs are byte-identical to the D8b and D8c banks. Its `grains.json` differs only by the added `clearance_list` record, and its `checks.txt` only by the clearance-list line.
- **`test_prepare_grains.py`**: a synthetic six-cylinder signal with known rpm and alternating banks, plus the refusal cases. ALL PASS (2026-12-30).
  - The R25 probes pass: an untracked clearance list refused without `--test` (no output written); the list's name and sha256 recorded; a reversed segment and a reversed one-shot refused.
  - The R21 M1 probes pass: a confirmed A-source missing from the clearance list; a youtube-url source without confirmation; a segment outside the cleared span; a one-shot outside the cleared span; no grain beyond the span.
  - The original checks pass: unconfirmed A-source, NC licence, sha mismatch, onset spacing ≤ 1.5°, rpm error ≤ 0.4 %.
- **`music_scan.py`**: finds spans without note-locked tones (§4).
- **`check_clips.py`**: writes listening-check clips. It applies the licence gate first and refuses unlisted files (R21 M2). Clips go only to the git-ignored `design/sound/check/` or outside the repository: any other folder in the repository is refused (R25 L3), and so are a missing folder and a folder on another drive (R30 nit 5). It refuses an untracked clearance list unless `--test` is given (R25 L1), and reversed spans.
- **`render_samples.py <run dir> <grains dir> <out dir> [off|subtle|full] [prefix] [--test]`**: the offline demo renderer. It prints the bank's clearance record (`clearance_list` from grains.json: file, sha256, tracked) in the checks, and refuses a bank cut under an untracked list, or with no record, unless `--test` is given (exit 4; R30 L3). "Tracked" means the bank's recorded sha256 equals the hash of the tracked `design/sound/src/clearances.json` beside the script; the bank's own `tracked` flag is not trusted (rev .7). The record is only a claim, so render_samples then re-checks **every grain and one-shot** against the tracked list itself (rev .8, R30-L5). Each one's source must be listed there with the same sha256 and licence, and [source_start_s, source_start_s + length/fs] (grains) or [start_s, end_s] (one-shots) must lie inside a cleared span. One uncleared item refuses the bank (exit 4) unless `--test` is given. Stdout prints the count checked. It is causal by construction (§1.1, §1.5; checked by R25's perturbation sweep, §5).
  - It reads the sim's events and trace.
  - It writes `<prefix>_outside.wav`, `<prefix>_in_car.wav` and `<prefix>_checks.txt`.
- Prepared banks go to `art/export/sound/` (product_designer) only after user approval.
  - Credit lines go to `art/export/sound/CREDITS-sound.md` (lead ruling on R19 L-7).
  - The demos' credits are in `design/sound/README.md`.

## 4. What samples cannot do, and how the sound stays tied to the sim

| Limitation | Effect | How it stays tied to the sim |
|---|---|---|
| **Only 12 s of clean RB26 recording** (A1 1.5–13.5 s) | Grains cover only about 1,300–5,500 rpm on load and a few off-load bins. Idle, high rpm, the limiter and most of the overrun are synthesized. | The labelled fallback (§1.5); the class split is reported (§5); more sources are being sought (D8-7, sources doc). |
| A recording has its own firing spacing, load and exhaust | The pulses inside a grain are only as even as the real engine's. | Slices re-anchored on every EVO; ±3° rejection; the transient layer marks every EVO. |
| Recorded rpm is fixed per grain | Stretching re-pitches and changes the timbre. | Bins 4 % apart; stretch beyond 15 % fades into synthesis. |
| Causal reading predicts the next EVO | A wrong prediction makes a small jump at the EVO. | Prediction from ω and ω̇; the jump is crossfaded; p99 error 0.36°. |
| Music detection is automatic only for note-locked tones | Music masked by the engine, voices or wind is not detected. | The user listening check gates every span, enforced by `clearances.json`. |
| No cleared recording of a start | No starter in the demo. | R1 (sources doc) may give one after a listening check. |
| Lossy Opus source (about 100–130 kbps) | Some top-end smearing. | The transient layer restores the edges. |

Validation (V-16; hook 17 as in ADR rev 14.2 §9). These checks apply:
- every slice starts at its actual EVO (by construction), and the jump at the next EVO is ≤ 1° of grain;
- **V-16 c, the firing frequency (R25 modified gate, lead ruling on R25)**:
  - no grain in the window: the engine bus within 2 %;
  - with grains: the transient layer within 2 %, **and** every slice jump in the window ≤ 1° of grain, measured from the player's **actual read pointer** at the actual EVO, never recomputed from the plan (condition 1). Offline: `pos` at the EVO sample. I2-7: hook 17 (ADR rev 14.3 §9), per grain, |`jump_deg`| on `"realtime"` slices **with `end_cause` = `"normal"`**, gated on `jump_max_deg`. A slice ended by an underrun, a resync, a pause or resume, a step cut, a reset or load, a fault or the end of the run is not ended in time by its next EVO, so its jump is not a prediction error. Such slices are counted by cause, not gated (R34-M1, R35-L1). Where several causes apply, the precedence is fault > reset_load > pause_fade > step_cut > resync > underrun > run_end > normal.
    - **Rounding allowance** (R30 nit 1). The pointer jump includes the sub-sample rounding of the EVO onto the output grid: up to one output sample of read, which is up to 0.69° at ≥ 4,000 rpm. The demo's maximum is 0.74° within the 1° bound. Near the top of grain coverage this leaves little margin, so the V-16 c text for I2-7 should either allow it or measure the read discontinuity at the same output sample (validation_engineer);
  - **and** every slice's playback rate within ±1 % of the planned rate (condition 2). Hook 17 gives it per grain in every mode, as `rate_actual` against the slewed output clock over native-rate samples. **Offline, condition 2 is an identity** (R30 L2): the renderer's pointer is linear, so its slope equals the planned rate by construction. It detects only clipping at a grain end or a change to the pointer code. R30's wrong-sample-fetch mutant (W4) passes it. So for I2-7, V-16 c must add either a content time-scale check (a fit of the rendered recorded-bed slice against the source grain) or the hook 17 read index checked against the samples the player actually consumed. ADR rev 14.3 provides the latter as the per-grain **fetch witness** (`fetch_first`, `fetch_last`, `fetch_count`, `fetch_sum`, logged at the fetch, independently of the pointer). The harness checks it by rerunning the player's binary64 pointer recurrence, p_{i+1} = p_i + rate_planned·(1 + s_i), from the logged `start_pos`, `rate_planned` and `slew` segments: fetch_first and fetch_count exactly, fetch_last ±1, fetch_sum ±2, end_pos within 1e-6. Tail-fade reads are not fetches (R34-L2, R35-M1). Hook 17 logs no audio, so in I2-7 the fetch witness is condition 2's only read-index evidence. The content time-scale check is offline-only, on this renderer's output (R36-M3). Without one of these, a player that reads the wrong samples while reporting the plan would pass (validation_engineer);
  - in slow motion and stepping (hook 17 `"slow"`, `"step"`), the pointer plays at native rate to the next onset and holds. The harness computes, from `rate_planned` and `slew`, when the pointer must reach the onset. Every slow or step grain whose slice lasted past that point, whatever its end cause other than fault or reset_load, must hold at the onset within 1 source sample. A slice that ended earlier is not onset-checked (R35-L1). Slow and step `rate_planned` may also be checked against the bank's native rate at the logged `rpm`. Stale step slices (`rpm_stale`) are counted (R35-L3);
  - the engine-bus autocorrelation in grain windows is printed only, beside the grain self-test (condition 3);
  - the steady read-back gate stays (condition 4). A steady stretch inside grain coverage (L7, validation_engineer) is not in this scenario, so on this run the read-back tests only synthesized idle;
- slice ducking only for cut cylinders;
- the rpm read-back on steady frames;
- step one-shots per StepRecord;
- H identical with audio on and off;
- the class split, and no grain beyond 25 % stretch.

## 5. Demo results (D8d_demo_checks.txt, turbo/BOV at Full)
- **Run.** 1,951 EVO slices, from the first EVO (0.31 s, cranking) to the last (12.95 s, spin-down after ignition off at 12.0 s). 325 cycles were started, with 0 sequence breaks.
- **Grain use.** Grains were read 1,361 times, all from A1. In 264 pairs of consecutive cycles playing the same bin with more than one grain, **0** replayed the previous cycle's grain. 74 more pairs fall in single-grain bins, where a repeat is unavoidable. D8c's "0" was void (R25 N2): it had 84 such repeats. There were 29 load-group fallbacks, and 390 slices were ducked for unfired cylinders.
- **Slice classes** (per-piece stretch, R21 M4):

  | Class | Slices | Time | Share | Worst stretch |
  |---|---|---|---|---|
  | in rule (recorded) | 226 | 1.29 s | 9.8 % | 4.0 % |
  | stretched (recorded, re-pitched) | 319 | 2.14 s | 16.3 % | 15.0 % |
  | crossfade (recorded fading into synthesis) | 156 | 1.03 s | 7.9 % | 24.9 % |
  | synth only | 1,250 | 8.66 s | 66.0 % | — |

  - The one-slice shifts against D8c come from the new grain sequence (R25 N2): a different grain in a bin has a different slice length, and so a different stretch class. They do not come from ceil; with round the counts are the same (R30 L4).
  - About 26 % of the slice time is mostly real recording, 8 % is mixed and 66 % is synthesis.
  - These parts are synthesized: idle (950 rpm), the run-up above about 5,500 rpm, the limiter, cranking, the spin-down and most of the overrun.
  - D8b's split (15/14/8/63 %) was measured on whole cycles. Per slice, some slices of formerly "in rule" cycles now count as stretched.
- **Causal EVO prediction** (predicted − actual, in crank degrees, over 1,909 slices at ≥ 400 rpm): median −0.02°; |error| p50 0.05°, p90 0.14°, p99 0.36°, max 3.67°. One cranking slice, the first fire, is 269° off; it is synthesized.
- **Slice jump** at the actual EVO, from the actual read pointer: |jump| median 0.20°, p90 0.43°, max 0.74° of grain (D8c, from the plan: 0.04 / 0.12 / 0.80°; the difference is the sub-sample EVO time, which the pointer now includes).
- **Playback rate** from the read pointer vs the plan: 1,361 reads, max deviation 0.0000 %. That is true by construction offline (§4, R30 L2); it shows only that no read was clipped at a grain end.
- **Causality (R25 N1 closure).** R25's sweep (`r25/h1/sweep.py`, its 8 near-EVO times and 10 arbitrary times × the modes trace, late, early and drop; 72 runs) was rerun on D8d. It found **0 changed samples before T** in `bed`, `sw`, `syn`, `eng`, outside and in-car, and in the 16-bit outside WAV, in all 72 runs.
- **Determinism.** R25's three sub-range renders were rerun with a pick log (`r25/m5/ana.py`, previous-cycle step set to 1). All picks match the full render (250, 203 and 193; 0 differ). The bed is identical inside each sub-range except the first 2.5 ms fade-in where a sub-range starts mid-run (120 samples for two of them). The cycle numbers step by 1.
- **Levels.** The engine bus is −20.0 dBFS RMS over the running part. Decoration peaks at +11.8 dB re E_REF, with an active RMS of −13.5 dB. Output peaks are −1.0 dBFS, with 0 clipped samples.
- **Firing frequency.** Autocorrelation of |x| against the EVO rate from the mean sim rpm, measured on the **engine bus** and per layer (R21 M3):

  | Window | Grains in window | Synth share | Engine bus | Recorded bed | Synth bed | Transient | Outside (info) | Gate |
  |---|---|---|---|---|---|---|---|---|
  | idle 2.50–3.90 s | 0 of 67 slices | 100 % | −0.01 % | no signal | −0.01 % | −0.01 % | −0.01 % | PASS (engine bus) |
  | lift-off 10.10–10.22 s | 0 of 37 | 100 % | −0.18 % | no signal | −0.18 % | −0.18 % | −0.22 % | PASS (engine bus) |
  | coast 11.20–11.32 s | 19 of 19 | 0 % | −3.59 % (info only) | −3.35 % | +1.16 % (weight ≈ 0) | +0.04 % | −4.30 % | **PASS**: transient +0.04 %, jump max in window 0.38° (24 reads), rate deviation 0.0000 % (24 reads) |

  - **Lift-off** (D8b: −9.9 %, a fail). R21 traced it to the decoration: the BOV tail plus the whistle at Full. The engine layers read −0.05 % even then. With the D8c levels, both the engine bus and the outside mix pass.
  - **Coast** (R21 M3): the engine bus reads −3.59 %, outside 2 %. Under the gate the lead accepted (R25), this figure is printed, not gated, because the measure does not work on recorded pulses:
  - The autocorrelation measure does not work on recorded pulses. Each grain alone, looped at its own labelled rate (no stretch, no mapping), reads more than 2 % off in 22 of 111 grains:
    - on load: median −0.04 %, range −27…+50 %;
    - off load: median 0.00 %, range −19…+41 %.
  - The real engine's pulses differ from cylinder to cylinder, so the envelope's autocorrelation often peaks away from the firing period.
  - A diagnostic run (not in the checks file) measured 14 adjacent 0.12 s windows over the 10.3–11.9 s coast. The recorded bed reads between −6.0 % and +1.5 % (most within ±1 %). The transient layer reads within ±0.33 % in every window.
  - The timing itself is exact by construction: every slice starts at its EVO and jumps by at most 0.80°.
  - R25 showed (deliberate wrong-rate renders) that the old rule fails the correct render and passes a 10 % wrong-rate one. Every slice restarts at its EVO, so the bed's periodicity is forced to the EVO rate whatever the read rate. The gate therefore checks the read pointer and the rate instead (§4).
- **rpm read-back** (order-pattern score per 50 ms frame; a frame is correct when the best candidate is within ±3 % of the sim rpm; lead ruling (a)+(c)):

  | Signal | steady | ramp | limiter |
  |---|---|---|---|
  | synth only (reference) | 42/42, 0 octave errors | 93/127 (73 %), 1 octave | 6/35 (17 %), 1 octave |
  | engine bus | **42/42, 0 octave errors (gate PASS)** | 77/127 (61 %), 11 octave | 6/35 (17 %), 0 octave |

  - Steady frames are all at idle and synthesized. The scenario has no steady stretch inside grain coverage (L7: validation adds one).
  - The 11 ramp octave errors (D8c 13; 23 in the D8b prototype) sit on the off-load coast-downs. There, A1's off-load grains are ambiguous between the firing rate and its double, by under 1.5 dB.
  - Ramps (up to 12,000 rpm/s) and the limiter are hard for a 0.25 s window even on exact synthesis, so they are reported, not gated.
  - If the user hears octave jumps on the coast-downs, the fix is to lower the grain weight on off-load ramps. That is not done here.
- **Reproducibility.** Two renders are byte-identical (outside c09e10f0…, in-car c01b6be5…, checks c0f38542… for D8e; D8e re-rendered only the checks, and both WAVs are byte-identical to D8d).

## 6. Questions for the user (through the lead)
- **D8-8 (answered).** The user compared D8c with D8b and found the effect levels "about right" (DECISIONS "Engine sound D8c levels").
- **D8-7 (in progress).** The user confirmed R1's licence. Its start and short idle need the music scan and a listening check (sources doc).
- Earlier answers stand: D8-3 (a) occasional pops, D8-4 (a) transient layer at −10 dB, and "good direction" for D8b.

## 7. Handoff
- **Lead:** R25 recheck of D8d (manifest ENG-001-D8d). Rerunning `r25/h1/sweep.py` and `r25/m5/ana.py` (step 1) against D8d covers N1 and N2 (§5). The re-render can go to the user for information; the levels are unchanged.
- **validation_engineer:** write the V-16 c text (R25 modified gate, §4) and add L7's steady stretch inside grain coverage.
- **vss-build (I2-7):** the GDExtension stream gains a causal grain player.
  - At each EVO, predict the next EVO from ω and ω̇ in the **AudioFrame history (ring A)**. The EVOs come from the AudioFrame events at 1× and in slow motion, and from StepRecords (ring B) only when stepping (R30 L1, ADR rev 14.1 hook 17). Read the slice at r, and jump with a 2.5 ms crossfade at the actual EVO.
  - Choose the grain by hash at the cylinder-1 EVO.
  - Apply slice ducking, the stretch and synthesis fallback, and the frozen levels (§1.6).
  - Play one-shots for the pops, BOV and whistle.
  - It uses the same rings (A: AudioFrames; B: StepRecords) as D7b and adds no delay. It writes hook 17 (ADR rev 14.3 §9) in test builds, including `end_cause`, `rpm`, the `slew` segments and the fetch witness.
- **validation_engineer:**
  - V-16 as in D7b §7, plus the class split, the 25 % stretch limit and the slice-jump bound.
  - The V-16 c bus is the engine bus. The lead accepted R25's modified gate (§4). Write it into the V-16 c text for I2-7, with the content or read-index check (condition 2) and the rounding allowance (condition 1).
  - L7: add a case with a fuel cut inside grain coverage (for example, ignition off from 3,000 rpm) and a steady stretch inside coverage. These exercise slice ducking and steady read-back on grains.
- **technical_artist / product_designer:** sound credits go in `art/export/sound/CREDITS-sound.md` when a bank ships. The texts are in `design/sound/README.md` and the sources doc §D.

## 8. Reproduction (R21 M6)
Run from the project root, with Blender 5.3 at `C:\Program Files\Blender Foundation\Blender 5.3\` (BL below) and vss_cli from the I1b build.
1. **Sources.** Download A1, B1, B3 and B6, as listed in `design/sound/src/sources.json`, into `art/source/sound/` (git-ignored), and copy `sources.json` there. The sha256 values in `clearances.json` must match.
2. **Sim run.** `vss_cli run --scenario design/sound/src/demo_scenario.json --out <run dir>`. Expect 14,000 ticks, final H 57be533b1a6ea775 and 17,551 events.
3. **Grains.** `"BL\blender.exe" -b --factory-startup --python design/sound/src/prepare_grains.py -- art/source/sound build/d8d/grains --sources design/sound/src/sources.json`. Expect "clearance list clearances.json sha256 b0c0b55f… (tracked)", 127 grains accepted and a bank of 111. The WAVs are byte-identical to D8b's bank.
4. **Demo.** `"BL\5.3\python\bin\python.exe" -I design/sound/src/render_samples.py <run dir> build/d8d/grains build/d8d/demo full D8d_demo`. Expect these sha256 values, all bit-identical to the files in `design/sound/`:
   - `D8d_demo_outside.wav` c09e10f0…;
   - `D8d_demo_in_car.wav` c01b6be5…;
   - `D8d_demo_checks.txt` c0f38542… (D8e; D8d: a6c446f4…).
5. **Tests.** `"BL\blender.exe" -b --factory-startup --python design/sound/src/test_prepare_grains.py -- <empty dir>`. Expect ALL PASS.
- `--calibrate` (step 4) prints the measured level constants. It was run once to set them (§1.6).
