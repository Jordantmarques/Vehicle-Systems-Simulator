# ENG-001 — RB26DETT engine sound concept (I2)

- Task: ENG-001-D7b (product_designer with vehicle_engineer; systems_architect wrote §2.3, §3.1 and appendix A). Rev 2026-12-31.4 (D8h: §2.3 only, ADR rev 14.3 R35-N2, N3, N6), supersedes rev .3 (D8f: §2.3 StepRecord event fields, ADR rev 14.2 R34-L1), rev .2 (D7b), rev .1 (D7, review R12: CHANGES REQUIRED, 3 MEDIUM, 6 LOW).
- Status: **partly user decided** (project/DECISIONS.md, 2026-12-30, "Engine sound concept D7: partial answers"):
  - character Balanced;
  - turbo whistle and blow-off **Full by default**;
  - slow motion, pause, listener and first launch as recommended.
  - Still open: the overall direction after listening, and the items in §8.2.
- Requirement: sound is in the I2 app, synthesized live from the simulation, with no recordings or sample packs (DECISIONS.md, 2026-12-30). **Superseded (note added in D8c, 2026-12-30, R21 L3):** the user rejected the D7 character and allowed recorded samples (DECISIONS "Engine sound: recorded samples allowed"). The method is now design/ENG-001_sound_samples.md (D8c). The decided D7 items, the seam (§2.3) and the timing (§6) still apply, as that document lists.
- Binds to:
  - architecture/ADR-001_core_architecture.md rev 8 (A8, in review): signal names §4, time control §5.4, hooks §9;
  - engineering/ENG-001_engine_spec.md rev 8 (E8, in review);
  - data/BNR34.engine.params.json rev 2026-12-30.7;
  - design/ENG-001_ui.md rev 2026-12-30.7 (D6b, in review);
  - design/ENG-001_engine_visual.md rev 2026-12-30.3 (D6b, in review);
  - contract project/changes/ENG-001.contract.md C2.24. Line 24: for ENG-001 the core runs in-process on the render thread.
  - A draft sound clause for the contract is appendix A.
- Input from vss-build:
  - G1: a POD AudioFrame over a lock-free SPSC ring.
  - G3: events are geometric, so combustion is gated by the audio.
  - G4: turbo speed is a lag proxy, and there are no blow-off events.
  - Godot 4.8 API: from the pinned extension_api-4-8.json, GDExtension can subclass `AudioStream` and `AudioStreamPlaybackResampled` (`_mix_resampled(AudioFrame*, int)`, `_get_stream_sampling_rate`, stereo float32 frames). This is inferred from the API file and not yet built.

## Demo

Listen to `design/sound/D7_demo_outside.wav` and `design/sound/D7_demo_in_car.wav` (14 s, 48 kHz, 16-bit mono, peak −1.0 dBFS, turbo and blow-off at **Full**, the decided default). Sequence:
1. Engine off; ignition start at 0.3 s; run at 1.8 s.
2. Idle.
3. Full throttle on the analog pedal at 4.0 s. The engine free-revs to the limiter by about 4.7 s and stays on it until 6.0 s.
4. Pedal released at 6.0 s (blow-off); coast to idle.
5. **W key held 9.3–9.8 s**: a W-key run-up to about 6,200 rpm, then a W-key lift under boost (blow-off from the W-key ramp, R12 L4).
6. Coast; ignition off at 12.0 s; the crank stops at about 13.0 s.

How it was made:
- Rendered by `design/sound/src/render_demo.py` (Python standard library only) from **our own** vss_cli run of `design/sound/src/demo_scenario.json`.
- Run provenance, from that run's run.json:
  - build i1b-clean (I1b freeze 2), core 0.2.0;
  - package bnr34_vspec2_2000 0.1.0, **package hash 22d0ed44b27b042d1425125054014deb890f19582034a213206fd3b445a95afa**, parameters rev 2026-12-30.7;
  - 14,000 ticks, final H 57be533b1a6ea775, 17,551 events.
- Rev .1 quoted e7cefb4b…, which was not the package hash (R12 L1). Rev .1's own run recorded 416d826b…. The package files changed between the two runs; this document did not change them.
- No recording, sample or third-party sound was used.
- The demo is a direction sketch: mono, offline, no listener movement. The I2 synthesizer is C++ (§2.2).

## 1. Sources and what drives them

The mean-value model gives one cycle-averaged state, not per-cylinder pressures. So the **timing** of every pulse is exact (from the event angles), while its **shape** is designed. G3: spark and EVO events occur every cycle even during fuel cut or ignition off, so the sound gates combustion itself.

| Source | Driven by (ADR rev 8 names) | Rule | Status |
|---|---|---|---|
| Exhaust pulse per cylinder | `events.*` kind **EVO** {tick, frac, cyl}. Gating comes from that cylinder's latest **spark** event: fired if `ecu.fuel_cut` = 0 and `driver.ignition` ≠ off at that tick. | One pulse at t = (tick + frac)·dt. Fired: level ∝ (T_indicated / 330 N·m)^0.6, duration ≈ 55 crank degrees (0.8–6 ms), sharper at high load. Not fired: a weak puff ∝ p_manifold / p_amb. | **timing physics-timed**; level physics-driven; pulse shape decoration |
| Exhaust path: two banks of 3-into-1 manifolds, two turbines, downpipe, muffler | cylinders 1–3 → front bank, 4–6 → rear (data: estimated split) | Per bank: resonators at 280 Hz (Q 4) and 640 Hz (Q 3) plus the direct pulse, then a 1.8 kHz low-pass (the turbine absorbs the top end). The rear bank is delayed 0.6 ms. The banks are summed, then a 95 Hz boom resonance and a 2.6 kHz low-pass. | decoration (estimated acoustics, no source) |
| Induction roar | `engine.mdot_air`, `engine.p_manifold` | band noise (420 Hz and 1.3 kHz) at a level ∝ max(0, mdot_air)·√(p_m / p_amb) | level physics-driven; colour decoration |
| Intake pulse per cylinder | `events.*` kind **IVO**, `engine.p_manifold`, `driver.accelerator` | a short suction pulse through a 180 Hz plenum resonance; level ∝ p_m / p_amb | timing physics-timed; shape decoration |
| Load | `engine.T_indicated` (so p_m and boost) | sets the fired pulse level and brightness; there is no separate layer | physics-driven |
| Limiter cut pattern | `ecu.fuel_cut`, `ecu.limiter_active` | no extra rule: cut cycles give unfired puffs, so the cut is heard as gaps at exactly the cylinders the ECU cut | **physics-timed** |
| Starter motor | `engine.T_start` > 0 | ring-gear whine at N/60 × 120 teeth (tooth count estimated) plus its 2nd harmonic | gating physics-driven; timbre decoration |
| Turbo whistle | `engine.turbo_speed[front, rear]` (n_t = 180,000 rpm·√(max(0, p_b − p_amb)/Δp_wg), engineering §4.2) | a tone at 1.5 kHz + 5.5 kHz × n_t / n_max, level ∝ (n_t / n_max)² × the turbo level (Off 0, Subtle 1, **Full 2.5 = Subtle + 8 dB, default**). The real blade-pass frequency is above hearing, so the pitch map is invented. | **ILLUSTRATIVE** (labelled in the sound menu) |
| Blow-off "whoosh" | `driver.accelerator` **drops by more than 0.3 within 150 ms** while p_b − p_amb > 15 kPa. It triggers once per drop and re-arms when the condition clears. (G4: there are no blow-off events.) | high-passed noise burst, level ∝ (p_b − p_amb)/Δp_wg × the turbo level, decaying with τ = 0.3 s. The W key ramps from 1 to 0 in 0.10 s, so a W lift under boost triggers it. The stock BNR34 valves recirculate, so a real one is quieter. | **decoration**, labelled |
| Valvetrain | `events.*` kinds **IVC** and **EVC** (valve seating) | a 4.5 kHz click, τ 0.4 ms, level ∝ 0.3 + N / 8,000 rpm | timing physics-timed; click decoration |
| Cycle-to-cycle variation | none | ±6 % random pulse level from a fixed-seed generator | decoration |

The model has no exhaust pressure or temperature (G4), so `engine.p_boost` is never used as one.

## 2. Synthesis method and the timing seam

### 2.1 Method
- An excitation pulse train per bank is built from the EVO events. IVO and IVC/EVC events add their own short pulses. The train is shaped by fixed resonant filters (the exhaust path above) and mixed with the noise and tonal layers. This is the method in `render_demo.py`. In I2 the same graph runs in C++, in stereo, with per-source panning (§4).
- Firing frequency follows from the events themselves: N·3/60 Hz for a six-cylinder four-stroke (47.5 Hz at 950 rpm, 400 Hz at 8,000 rpm). No oscillator is tuned to rpm, so the sound cannot drift from the crank.
- Every random source uses a fixed seed, so an offline render of a run is bit-reproducible (§7).

### 2.2 Godot 4.8: GDExtension `AudioStreamPlaybackResampled` (recommended)
- **Chosen**: a GDExtension `AudioStream` whose playback subclasses `AudioStreamPlaybackResampled`.
  - `_mix_resampled()` runs on Godot's audio thread. It pops from the rings (§2.3) and synthesizes at a fixed internal 48 kHz (`_get_stream_sampling_rate` = 48,000). Godot resamples to the device rate.
  - It pulls exactly the samples the device needs, so a long render frame does not by itself cause a gap.
  - The synthesis code is the same C++ that hook 17 runs offline (§7).
- **Fallback: AudioStreamGenerator**. It is push-based from the render thread, so its buffer must cover at least two frames, which adds about 17 ms to §6.
- To measure on the reference PC (vss-build, I2): `AudioServer.get_output_latency()` with the project's mix settings.

### 2.3 Seam (systems_architect; R12 M1 and M2)
**Threads.** For ENG-001 the core runs in-process on the **render thread** (contract line 24). The core is single-threaded and deterministic.
- **The render thread is the only producer.** Each frame it:
  1. takes input;
  2. runs ticks (at most 250);
  3. pushes one AudioFrame per tick run, and one StepRecord per step or advance call;
  4. publishes the clock.
- Godot's audio thread is the only consumer. No lock is taken on either side, and no call ever blocks.

**AudioFrame** (POD, one per tick, about 400 B):
- tick (int64), `sim.rate`;
- ω, p_manifold, p_boost, mdot_air, T_indicated, T_start, turbo_speed[2];
- fuel_cut, ignition, accelerator;
- `paused` (bool; rev .4, ADR rev 14.3 R35-N2): set for every frame of a tick run by a step or advance while paused. The consumer starts no slice and plays no event from a `paused` frame, also when the frame survives a resume resync. Stepping sounds come only from the StepRecord;
- up to 16 events {angle_rev, angle_frac, frac, cyl, kind}, plus an overflow count. At 8,000 rpm a tick crosses about 48°, which is about 3 events, or 6 with ties.

**Ring A (AudioFrames)**:
- capacity **1,024 frames** (about 400 kB). That is more than 4 times the 250-tick catch-up cap, so one frame's batch always fits after a normal frame.
- Overflow policy is non-blocking. If a batch does not fit, the producer:
  - pushes nothing beyond the free space;
  - increments `frames_dropped`;
  - sets the atomic `resync` flag.
  The consumer hard-resyncs when it sees the flag (below).

**Ring B (StepRecords)** (R12 M2):
- capacity 16, with the same overflow policy.
- A **StepRecord** is pushed after every `step_angle`, `advance_until_angle` or `advance` call made while paused. It holds:
  - step_seq, the call kind;
  - **θ\*_prev and θ\*** (absolute: rev + frac);
  - ticks_run, status (hook 3);
  - **every event with θ\*_prev < angle ≤ θ\***, taken from `event_log`, each with angle_rev, angle_frac, cyl, kind and a `fired` flag, and (rev .3, ADR rev 14.2 R34-L1) `tick` (the tick the event lies in) and `frac` (its fraction of that tick), both from `event_log` like the rest of the event (rev .4, R35-N6), and `rpm` (the end-of-tick speed of that tick, from the render thread's AudioFrame history). Only `rpm` and `fired` need the history. If the tick has left the 4,096-frame history, `rpm` is the oldest frame's speed, `fired` is true (the spark is in the event log, and that tick's fuel-cut and ignition gating is no longer known), and the event is flagged `rpm_stale`, which covers both (rev .4, R35-N3). The audio thread then needs no history of its own;
  - n_events and an overflow count (cap 64). On overflow the record keeps the **last** 64 events, nearest θ\*, so the fewest are stale; the overflow count says how many earlier events were dropped (rev .4, R35-N3).
- The events come from the event log, not from the ticks run. So a **zero-tick step** (θ\* ≤ θ_core already, ADR §5.4) still carries every event it crosses.
- `fired` uses the same gating as §1. The render thread reads it from the AudioFrame it pushed for that spark's tick; it keeps a history of the last 4,096 frames for this.

**Clock** (torn-read safe):
- The render thread publishes {seq, wall_ns, τ_disp as (tick int64, frac binary64), rate, paused, step_seq} as a **seqlock**.
  - Writer: seq += 1 (odd), release fence, store the fields (each a `std::atomic` with relaxed order), then seq += 1 (even, release).
  - Reader: load seq (acquire). If it is odd, retry. Otherwise copy the fields, acquire fence, and reload seq; if it changed, retry.
  - After 4 failed tries the reader keeps its last good copy. It never spins longer.
- τ is carried as tick + frac, not as float seconds, so it does not drift.

**Audio clock and delay.** At wall time w the audio thread renders sim time

  τ_a(w) = τ_disp,pub + (w − wall_pub)·rate − D·rate,  with **D = T_frame + dt**

and Godot plays those samples L later (L = output latency).
- Every AudioFrame for τ ≤ τ_a has been pushed. The render thread is never more than one frame late, and the core is never more than one tick ahead of τ_disp.
- So the sound is **behind the picture by D + L and never ahead**. At 60 fps and dt = 1 ms, D = 17.7 ms.
- D adapts:
  - it starts at T_frame (measured, smoothed) + dt;
  - after an underrun (no frame for τ_a) it grows by one T_frame, up to 3 T_frame;
  - it shrinks by one T_frame after 10 s without an underrun.
  vss-build's "2–3 frame jitter buffer" is the upper end of this range; §6 gives the latency cost.
- **Soft slew**: if 1 ms < |τ_a − τ_target| ≤ 2·T_frame (in sim time at the current rate), the playback rate is slewed by up to ±2 %.
- **Hard resync**: on any of the following, τ_a := τ_target, frames and events older than τ_a are dropped, and the synthesizer output crossfades over 10 ms:
  - |τ_a − τ_target| > 2·T_frame;
  - the `resync` flag;
  - a rate change, pause or resume;
  - `reset` or `load_snapshot`;
  - a fault.
- **Audio never writes sim state.** Both rings and the clock are one-way. The audio thread's filter, noise and envelope state is not in the hash, the replay or the snapshot. Hook 17 checks that H is identical with audio on and off (§7 g).

## 3. Time behaviour
- **Real time (1×)**: the sound follows the displayed sim time. It is **behind the picture by D + L** (about 33 ms at 60 fps with L = 15 ms) and never ahead. The commonly cited detection thresholds (ITU-R BT.1359) are 125 ms for audio lagging and 45 ms for audio leading. So we accept a small lag rather than delaying the picture.
- **Slow motion (rate < 1)**, decided: **event rate**.
  - Pulses fire at their sim times played at the selected rate. At ¼ an idle is 11.9 pulses per second instead of 47.5.
  - Each pulse keeps its real-time timbre, because the filters run in audio time.
  - At 1/10 and below, single pulses are heard one by one, in sync with the event highlights (engine_visual §3).
  - Continuous layers (induction, whistle) follow the slowed signal levels with unchanged timbre.
- **Paused**, decided: the running sound fades to **silence** over 50 ms.
- **Stepping (θ\*)**, from the StepRecord (§2.3); for approval in §8.2 S1:
  - **Step sounds override pause silence.** They are one-shots and play while paused.
  - One sound per event crossed, in event order, spaced 40 ms apart:
    - EVO: an exhaust pulse (fired or not, as in §1);
    - IVO: an intake pulse;
    - IVC/EVC: a click;
    - spark: a soft tick.
  - If a step crosses more than 12 events (for example a 720° step), only EVO and spark sound, which makes 12 for 720°.
  - "Next valve event" plays exactly that event.
  - A zero-tick step plays the events it crosses. A step crossing none is silent.
  - A new step cuts off any of the previous step's sounds still queued.
- **Behind real time** (`sim.behind_realtime`): the sound follows the displayed time, so dropped ticks are not heard as a skip.
- **Fault** (`sim.fault`): a 50 ms fade to silence.

## 4. Listener (decided: the orbit camera, with a "Driver's seat" option)
- The listener is the orbit camera (position and orientation, ui.md §5).
- Sources sit at fixed points on the car, taken from empties the technical artist adds to the models:
  - `snd_exhaust_tip` (rear bumper);
  - `snd_turbo_f` and `snd_turbo_r`;
  - `snd_intake` (car right, per the one read source; the visual concept's Q4 is still open);
  - `snd_engine` (valvetrain, block).
- Per source: gain ∝ 1/max(r, 0.5 m) and constant-power stereo pan from the azimuth to the listener, both smoothed over 50 ms. There is no Doppler: the car does not move.
- **Driver's seat**: a fixed listener at the driver's head, with the exhaust low-passed by the body and a cabin boom at about 60 Hz. This is the in-car demo file. The camera stays free; only the listener moves.
- Body translucency, Section, the hood-open pose and Schematic change nothing acoustic. They are display options, and making them audible would suggest physics the model does not have.

## 5. UI, inside the approved layout (placement for approval in §8.2 S2)
- **Speaker button in the top bar, directly left of [⌂]**, after the view options. The ui.md rev .7 §2 line becomes:

  `… [Translucent][Section][Hood][Schematic]… [🔈][⌂]`

  It is a 32 px icon button with the tooltip "Sound (M)". While muted it shows a crossed speaker in `text-muted`. It is not amber, because muting is not a warning.
- **Key M** toggles mute (free in ui.md §4). There is no gamepad binding.
- The button opens a popover:
  - Volume 0–100 % (default 60 %, decided);
  - Listener: Camera / Driver's seat (decided);
  - Turbo and blow-off: Off / Subtle / **Full** (default Full, decided), labelled ILLUSTRATIVE.
- These are user settings: not in the sim, the hash or replay files.
- First launch: sound on at 60 % (decided).
- **Window focus loss**: the sound keeps playing, because the simulation keeps running (S3).
- **Reduced motion** does not change the sound (S4).
- **Accessibility: sound is never the only cue.** Every audible event already has a visual one:
  - limiter: the amber label (ui.md §3.5);
  - starter: the ignition state;
  - firing: the event highlights (engine_visual §3);
  - faults: the error banner.
- ui.md gets these lines in its next revision, after the user approves §8.2.

## 6. Budgets (render-thread producer; T_frame = 16.7 ms at 60 fps, dt = 1 ms)

| Item | Budget | Derivation |
|---|---|---|
| Sound behind picture | D + L ≤ 35 ms at D = 1 frame; never ahead | D = T_frame + dt = 17.7 ms; L ≤ 15 ms, to be measured |
| Input → sound | ≤ 50 ms target | wait for the next frame ≤ T_frame (16.7) + D (17.7) + L (≤ 15) ≤ **49.4 ms** at D = 1 frame. With D at 2 frames after underruns it is ≈ 66 ms, and at 3 frames ≈ 83 ms. That is over the target, is logged, and is a finding for review if it happens on the reference PC. |
| Audio block | 256 samples at 48 kHz = **5.3 ms** | Godot's mix chunk; L includes it |
| CPU, audio thread | ≤ 0.5 ms per 5.3 ms block (≤ 10 % of one core) | target, unmeasured. The pure-Python demo renders 14 s of mono audio in about 8 s (all layers, both listener mixes); C++ should be well inside the target. |
| Render thread (producer) | ≤ 0.05 ms per frame | copying ≤ 250 PODs and one seqlock write; inside ADR §8's per-frame sim budget |
| Memory | ring A 1,024 × ~400 B ≈ 400 kB; ring B 16 × ~1.5 kB; history 4,096 × ~400 B ≈ 1.6 MB | |

## 7. How validation can check it

Proposed **hook 17 (I2 test builds)**: an offline audio render, specified in appendix A. Checks, for a new case V-16 owned by validation_engineer:
- a. Every EVO event gives exactly one exhaust pulse, with onset at round((tick + frac)·dt·fs / rate) samples (|error| ≤ ½ sample).
- b. Fired pulses occur only where fuel_cut = 0 and ignition ≠ off at the cylinder's latest spark. This is recomputed from the event log and trace, independently of the synthesizer.
- c. The firing frequency measured by autocorrelation of the audio equals N·3/60 within 0.5 % in steady windows and within 2 % in windows where rpm changes fast.
- d. Mute, volume 0, or Off for the turbo layers gives exactly zero samples on the muted part.
- e. At rate ¼ the pulse spacing is 4× that at rate 1 for the same run. A single pulse's spectral centroid changes by less than 5 %.
- f. Paused: silence within 50 ms. Stepping: one sound per event in each StepRecord (with the 12-event rule), including a **zero-tick step**, which must still sound its events. A 1° step that crosses only a spark gives exactly one spark tick.
- g. H(k) is identical with audio on and off for the same scenario.
- h. The starter sounds only while T_start > 0.
- i. The blow-off triggers from a W-key lift under boost and from an analog lift. It does not trigger without boost (p_b − p_amb ≤ 15 kPa).
- j. Seam: ring overflow sets `resync` and never blocks. A forced resync crossfades without a sample jump larger than the 10 ms crossfade allows. Block render time on the reference PC is within §6.

**The demo already runs a, b, c and i offline** (`design/sound/D7_demo_checks.txt`, from the run above):
- a: 1,951 EVO events and 1,951 pulses (1,560 fired, 391 unfired). Maximum |onset − event time| is 10.40 µs, against a limit of ½ sample = 10.42 µs.
- b: 390 sparks fall under fuel cut or ignition off, and **0** fired pulses follow them. Gating mismatches: **0 of 1,951**. The one extra unfired pulse is the first crank's EVO before that cylinder's first spark.
- c:

  | Window | Mean speed | Expected | Measured | Error |
  |---|---|---|---|---|
  | idle, 2.50–3.90 s | 950.9 rpm | 47.55 Hz | 47.57 Hz | 0.04 % |
  | coast, 11.20–11.32 s | 2,873.6 rpm | 143.68 Hz | 143.54 Hz | −0.10 % |
  | after the W lift, 10.10–10.22 s | 5,968.0 rpm | 298.40 Hz | 298.65 Hz | 0.08 % |

- Limiter: 887 fuel-cut ticks with ignition = run, and 349 unfired pulses during them.
- i: two blow-off triggers:
  - 6.000 s, analog lift, p_b 169.3 kPa;
  - 9.829 s, **W key**, p_b 132.6 kPa, the drop reaching 0.30 within 150 ms.
- Levels (RMS per 0.5 s, outside): idle about −23.5 dBFS, start of the WOT pull −11.4, limiter −15.5, W-key pull −11.9.

## 8. Decisions and open items

### 8.1 Decided by the user (2026-12-30)
| Item | Decision |
|---|---|
| Character | Balanced: exhaust first, intake and valvetrain audible |
| Turbo whistle and blow-off | **Full by default**, with Off / Subtle / Full in the sound menu |
| Slow motion | event rate: pulses at sim timing, real-time timbre |
| Pause | silence after a 50 ms fade |
| Listener | orbit camera, with a "Driver's seat" option |
| First launch | sound on at 60 %, M mutes |

### 8.2 For the user: approve as shown, or choose
- **S0 — Overall direction, after listening to the two demo files.** Approve the direction, or say what should change. This is pending in DECISIONS.md.
- **S1 — Stepping sounds (§3).** Approve as shown:
  - one sound per crossed event, 40 ms apart;
  - above 12 events, only EVO and spark;
  - spark as a soft tick;
  - step sounds play while paused.
  - Alternatives: (b) only exhaust pulses when stepping; (c) silent stepping.
- **S2 — Mute and volume UI (§5).** Approve as shown:
  - speaker button left of [⌂] in the top bar, with a popover (volume, listener, turbo level);
  - key M.
  - Alternative: (b) the same button at the right end of the bottom bar, after the rate control.
- **S3 — Window focus loss.** Approve as shown: the sound keeps playing.
  - Alternatives: (b) mute while unfocused; (c) lower to 30 % while unfocused.
- **S4 — Reduced motion.** Approve as shown: reduced motion does not change the sound.
  - Alternative: (b) reduced motion also sets turbo and blow-off to Off.

## 9. Limits and findings
- Every acoustic value has no source: resonances, pulse shapes, the 120-tooth ring gear, the 0.6 ms bank delay, the pitch map and the Full gain of +8 dB. Once the direction is approved, they are tuning values inside the approved design.
- **Finding (vehicle_engineer)**: in the demo run the starter torque is on for only 39 ms, because the model fires at once, so the starter is barely audible. This is a model limitation, noted for a later engine revision.
- The author could not listen to the demo (there is no audio output in this session). Levels were checked only numerically. R12's reviewer reproduced rev .1 bit-identically.
- The demo is mono, has no listener movement and does not run the I2 seam.

## 10. Reproduction
```sh
build/i1b-clean/cli/vss_cli.exe run --scenario design/sound/src/demo_scenario.json --out <work>/run
"<Blender 5.3>/5.3/python/bin/python.exe" -I design/sound/src/render_demo.py <work>/run <work>/out full
```
- Any Python 3 works (standard library only). The third argument is the turbo level (off, subtle or full; default full).
- The outputs (D7_demo_outside.wav, D7_demo_in_car.wav, checks.txt) are bit-identical on rerun (fixed seeds).
- The run must use the same package files for its hash to match the one above.

## 11. Handoff
- Lead: put §8.2 (S0–S4) to the user with the two WAVs. Take appendix A into the contract if you agree.
- systems_architect: carry §2.3 into the next ADR revision (seam, rings, clock, StepRecord, hook 17).
- vss-build: build the `AudioStreamPlaybackResampled` path in I2 and measure L. Nothing is needed in the core except the StepRecord's event list, which `event_log` already provides.
- technical_artist: sound-anchor empties in the models (§4).
- validation_engineer: V-16 a–j (§7).

## Appendix A — Draft contract clause (for the lead; systems_architect)

> **C2.25 Engine sound (ENG-001, I2).**
> 1. *Scope.* ENG-001 I2 plays engine sound synthesized live from simulation signals and events, as specified in design/ENG-001_sound.md (only its user-approved items). It uses no recordings or sample packs. **[Superseded, D8c note, R21 L3: recorded samples are allowed by user decision. The scope is recorded grains driven by sim events, as in design/ENG-001_sound_samples.md, from sources cleared in design/sound/src/clearances.json. The lead words the final clause.]** Turbo whistle and blow-off are labelled ILLUSTRATIVE or decoration.
> 2. *Seam.* The render thread is the only producer. It pushes one POD AudioFrame per tick into an SPSC ring of 1,024 frames, and one StepRecord per paused step or advance into an SPSC ring of 16. It publishes the display clock as a seqlock. Overflow never blocks: it drops, counts and sets a resync flag. The consumer is a GDExtension `AudioStreamPlaybackResampled` on Godot's audio thread, synthesizing at 48 kHz.
> 3. *Isolation.* Audio never writes core state. H(k) is identical with audio on and off. Sound settings (mute, volume, listener, turbo level) are user settings, not in the replay or the hash.
> 4. *Timing.* The sound plays the displayed sim time delayed by D = T_frame + dt (adaptive up to 3 T_frame), behind the picture and never ahead. Input to sound ≤ 50 ms is a target at D = 1 frame. It is measured on the reference PC, and any excess is a review finding.
> 5. *Hook 17 (I2 test builds only).* `vss_cli audio --replay <file> | --scenario <file> --out <dir> [--listener camera|driver] [--rate <r>] [--turbo off|subtle|full] [--mute] [--ops <file>]` runs the app's C++ synthesizer on a synthetic clock. It writes `audio.wav` (48 kHz, float32, stereo), `pulses.csv` (event, onset sample, fired) and `steps.csv` (StepRecord, sounds played). Shipped builds do not contain it.
> 6. *Owners.* product_designer owns the sound design and tuning values. systems_architect owns the seam (ADR). vss-build implements the seam and hook 17. **validation_engineer owns V-16** (a–j, sound §7).
