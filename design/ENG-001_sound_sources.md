# ENG-001 — Recorded engine sound: candidate sources (D8, part 1)

- Task: ENG-001-D8e (vehicle_engineer with product_designer). Rev 2026-12-31.4, supersedes rev .3 (D8c, reviews R21 and R25), rev .2 (D8b) and rev .1 (D8).
- **Changes in rev .4 (D8d R25 L4, D8e R30 nit 3):** the A1 row records the user's licence check and the cleared span (R25 L4). The demo list below names D8d.
- **Changes in rev .3 (D8c):**
  - The licence gate is enforced in code against the tracked clearance list `design/sound/src/clearances.json` (R21 M1). That list records id, sha256, licence, the user's confirmation, the DECISIONS entries and the cleared spans. `sources.json` is tracked at `design/sound/src/sources.json` (R21 M6).
  - The listening-check clips folder `design/sound/check/` is git-ignored (lead ruling on R21 M2), and check_clips.py refuses files that are not cleared.
  - §D credit lines now carry the source URLs (R21 L2). The same lines are in `design/sound/README.md`, next to the demos.
  - §E: the D8-7 search for more RB26 recordings, including **R1**, whose CC BY licence the user confirmed (DECISIONS "RB26 recording R1 licence").
- **Status in rev .2 (what is used; unchanged in rev .3):**
  - **A1 only** among the RB26 recordings. The user checked the CC BY notice on its YouTube page (DECISIONS "RB26 recording licences checked by the user"). A2 and A3 are excluded by the user's decision; A4 and A5 are not used.
  - Of A1, only **0:01.5–0:13.5** is used. At t ≥ 195 s the user heard music, and an automatic scan (design/sound/src/music_scan.py) found note-locked tones over almost all of 19–129 s and 135–245 s. The user's listening check of five scan-clean spans (design/sound/check/) cleared only clips 1 and 2 (DECISIONS "Sound source A1 listening check"). See §D.
  - **B1, B3 and B6** (CC0, each page checked by the user) give the blow-off, the whistle and the pops. B2, B4, B5 and B7 are not used.
  - The user downloaded the files into git-ignored `art/source/sound/`. `sources.json` records each file's sha256, url, author, licence and segments. `prepare_grains.py` refuses any file, segment or one-shot that the tracked `clearances.json` does not clear (rev .3).
- Rev .1 text follows, unchanged except where marked; "Nothing has been downloaded" was true on 2026-12-30 before the user's downloads. User decision: recorded samples are allowed (project/DECISIONS.md 2026-12-30, "Engine sound: recorded samples allowed").
- Licence rule (lead): CC0 or CC BY only. No NC, ND or "personal use" licences; nothing paid; nothing ripped from games or YouTube.
- Every licence below was **read on the file's own page** by a fetch agent on 2026-12-30, unless it is marked **not read**. Nothing has been downloaded. Downloads go into git-ignored `art/source/sound/`, and credits go into art/CREDITS.md.
- Searched:
  - Freesound: rb26, skyline gtr, nissan skyline, r34 gtr, r32 skyline, turbo spool, blow off valve, blowoff, inline 6 engine, straight six engine, rev limiter, exhaust pops, engine rpm loop.
  - Wikimedia Commons: "nissan skyline" audio. The RB26DETT and "GT-R engine sound" searches failed ("Search is currently too busy"), so they need a retry.
  - Not searched yet: BBC Sound Effects (RemArc licence is non-commercial, so it is probably excluded either way), Pixabay (its own licence is not CC, so it is excluded by the rule), and others.

## A. RB26DETT / Skyline GT-R recordings

All five are on Wikimedia Commons as Ogg Opus, which is lossy at about 100–130 kbps, and come from **YouTube videos that their authors released under CC BY**. They are not rips: Commons lists each one under "Attribution 3.0 Unported". **But every page says the licence "has not yet been reviewed by an administrator or reviewer"**, and the lead's rule says "nothing from YouTube". So the user and the lead must decide whether these are allowed (§C, decision D8-1). No login is needed to download from Commons.

| # | Commons file page | Author (YouTube) | Licence on page | Length | Content (from the source title; rpm and load not stated) |
|---|---|---|---|---|---|
| A1 | https://commons.wikimedia.org/wiki/File:Nissan_Skyline_GT-R_R34_-_engine_and_exhaust_sound_(YouTube_GWgYGT9IM4E).opus | Matteo Torrisi Officina Del Pilota | CC BY 3.0. The user saw the CC BY notice on the original YouTube page (DECISIONS "RB26 recording licences checked by the user"), and only 1.5–13.5 s is cleared (clearances.json). The Commons licence-review template is still open, but that is Commons' own check, not ours (R25 L4). | 4:07 | "Nissan Skyline GT-R R34 V-Spec - Raw Sound 4K": an R34 V·spec, the closest match to our car |
| A2 | https://commons.wikimedia.org/wiki/File:Nissan_Skyline_R34_-_engine_and_exhaust_sound_(YouTube_2L4tuUZNQ_Q).opus | ApelSINKA | CC BY 3.0, licence review pending | 7:11 | "Nissan Skyline R34 GT R Exhaust and engine sound" |
| A3 | https://commons.wikimedia.org/wiki/File:Nissan_Skyline_GT-R_-_engine_and_exhaust_sound_(YouTube_NpqxDM7pejs).opus | LowFps | CC BY 3.0, licence review pending | 8:13 | "BUMPER CAM … GT-R R34 - PURE SOUND AT NÜRBURGRING": on load, at track speeds. Likely the best source for loaded rpm. |
| A4 | https://commons.wikimedia.org/wiki/File:Nissan_Skyline_-_engine_and_exhaust_sound_(YouTube_96H5NNx74rQ).opus | D9 x | CC BY 3.0, licence review pending | 1:09 | "nissan GTR r34 skyline sound test" |
| A5 | https://commons.wikimedia.org/wiki/File:Nissan_Skyline_GT-R_with_HKS_exhaust_-_engine_and_exhaust_sound_(YouTube_3mz7fase9pk).opus | GALAXY GOLD FILMS | CC BY 3.0, licence review pending | 0:25 | R32 (BNR32) V·spec with an **aftermarket HKS exhaust**, so it is not stock |

- The Commons uploader is Braiion, on every file ("Audio track of a CC BY YouTube video … for RevGuessr").
- To check before use: open each YouTube video (the id is in the file name) and confirm that its description shows "Creative Commons Attribution licence (reuse allowed)". **Not read by us yet.** That the cars are stock and RB26 is not stated; we infer it from the GT-R badge.
- None is a clean steady-rpm loop. Steady segments must be cut by hand from revs and drives, with rpm estimated from the firing frequency (rpm = f·60/3), which is easy to measure on a six.

## B. Generic layers (not RB26), Freesound

Freesound needs a free account (login) to download. This is the site's known rule; we did not re-read it today.

| # | URL | Uploader | Licence on page | Length, format | Use | Caveat |
|---|---|---|---|---|---|---|
| B1 | https://freesound.org/people/EwanPenman11/sounds/659544/ | EwanPenman11 | **CC0** | 0:05.3, WAV 44.1 kHz 16-bit stereo | BOV and turbo spool | a drive-by with Doppler; the car is unknown |
| B2 | https://freesound.org/people/t33kno/sounds/369797/ | t33kno | **CC0** | 0:29.1, WAV 44.1 kHz 16-bit stereo | start-up, idle, **launch limiter** | 2003 Subaru Impreza: a flat-four, so the wrong firing pattern for engine tone. Use it only for limiter texture, or not at all. |
| B3 | https://freesound.org/people/ulose2piranha/sounds/273334/ | ulose2piranha | **CC0** | 0:35.2, WAV 44.1 kHz 16-bit stereo | turbo whistle and flutter between revs | Subaru WRX flat-four; muffled |
| B4 | https://freesound.org/people/Ears68/sounds/185151/ | Ears68 | **CC0** | 1:01.1, WAV 44.1 kHz 16-bit stereo | straight-six (GM, carburettors, open headers) under load, launch | a race car, not a turbo GT-R |
| B5 | https://freesound.org/people/dudebrobrodude/sounds/466715/ | dudebrobrodude | **CC0** | 0:03.1, WAV 44.1 kHz | straight-six just after start (cold-start texture) | a straight-piped Jeep; very short |
| B6 | https://freesound.org/people/inspire153/sounds/828733/ | inspire153 | **CC0** | 0:08.7, WAV 48 kHz 32-bit stereo | exhaust pops and crackles | a mix of three clips; the pops must be cut out; the car is unknown |
| B7 | https://freesound.org/people/soundfonts/sounds/647886/ | soundfonts | **CC BY 4.0** | 15:07, FLAC 48 kHz | in-car turbo inline-six (Volvo XC70), for the cabin character | the engine is quiet in the mix; the uploader says the recorder was set up wrongly |

**Excluded** (licence or origin):
- DeLorean rev and limiter (sndadv/146188): CC BY-NC 4.0.
- EMD diesel loop (chungus43A): CC BY-NC.
- "Nissan skyline Gtr Brakes" (SubwaySandwitch420/540019): its description says the audio was taken from a YouTube video. That is a rip, and it is a brake sound anyway.

## C. Coverage against what D8 needs, and decisions for the user

| Need | Covered by | Gap |
|---|---|---|
| Idle, RB26 | A1, A2, A4 (start-up segments, probably) | to confirm by listening |
| Steady rpm every 500–1,000 rpm, on and off load | nothing clean. A3 (on load, track) and A1/A2 (revs) can be cut into grains. | **main gap** |
| Cold start | A1/A2 (if they include a start), B5 (texture) | RB26 cold start not confirmed |
| Limiter | B2 (wrong engine) | RB26 limiter not found |
| BOV, turbo spool | B1, B3 | not RB26; the stock BNR34 valves recirculate anyway |
| Crackle and pops | B6 | — |

Decisions for the user (through the lead):
- **D8-1. CC BY recordings that originate on YouTube** (A1–A5): the authors themselves released them under CC BY, and Commons hosts them, but the Commons licence review is still pending.
  - (a) Allow them once the user has seen the CC BY notice on each YouTube page. Recommended: these are the only RB26 recordings found.
  - (b) Exclude anything that started on YouTube. Then no RB26 recording is available, and the engine tone must come from B4 (a different straight-six) or from synthesis.
- **D8-2. Steady-rpm coverage**:
  - (a) Cut grains from A1–A3, using the sim rpm to choose them (granular, part 2). Recommended.
  - (b) Record our own: the user, or someone with an RB26 car, records on a phone. That is the best match and CC0 by us, but it needs access to a car.
  - (c) A hybrid: recorded grains for timbre, plus the D7 synthesized pulse train underneath for exact event timing.

## D. Files used and credit lines (rev .2)

| # | File (art/source/sound/) | sha256 | Used | Credit line |
|---|---|---|---|---|
| A1 | A1_R34_VSpec_raw_sound_GWgYGT9IM4E.opus | bc718ee1…1413 | 0:01.5–0:13.5, engine grains | "Nissan Skyline GT-R R34 V-Spec - Raw Sound 4K" by Matteo Torrisi Officina Del Pilota, CC BY 3.0 (https://creativecommons.org/licenses/by/3.0/). Original https://www.youtube.com/watch?v=GWgYGT9IM4E; copy used: https://commons.wikimedia.org/wiki/File:Nissan_Skyline_GT-R_R34_-_engine_and_exhaust_sound_(YouTube_GWgYGT9IM4E).opus. Excerpted, cut into engine-cycle grains, re-pitched and mixed. |
| B1 | 659544__ewanpenman11__turbo-spooling-and-blow-off.wav | bc43cc50…dd16 | 1.35–1.70 s, blow-off | "Turbo Spooling and Blow Off.WAV" by EwanPenman11, https://freesound.org/people/EwanPenman11/sounds/659544/, CC0. |
| B3 | 273334__ulose2piranha__wrx-exhaust-sounds.wav | bccad3b6…b47b | 28.95–29.35 s, whistle loop | "WRX - Exhaust sounds" by ulose2piranha, https://freesound.org/people/ulose2piranha/sounds/273334/, CC0. |
| B6 | 828733__inspire153__wildcards-drag-race-2025.wav | e771206e…a45a | six pops between 2.26 and 4.33 s | "Wildcards Drag Race 2025" by inspire153, https://freesound.org/people/inspire153/sounds/828733/, CC0. |

- CC0 needs no credit; the lines are given by courtesy and for traceability.
- A1 excluded spans: 0–1.5 s (not checked), 13.5 s to the end (music, or not cleared by the user).
- The derived demos `design/sound/D8b_demo_*.wav`, `D8c_demo_*.wav` and `D8d_demo_*.wav` contain A1 material and so carry the A1 credit line wherever they are shared. That line is in `design/sound/README.md` next to them.
- The full sha256 values are in `design/sound/src/clearances.json`.

## E. D8-7: search for more RB26 recordings (rev .3; user decision "Engine sound D8b demo")

Wanted, in order: idle, 5,000–8,000 rpm, the limiter, and a starter. The searches covered the web, Commons, Freesound and opencarsounds.com. No CC0 RB26 recording was found; every real RB26 recording found comes from YouTube under CC BY.

| # | Source | Content | Licence | Status |
|---|---|---|---|---|
| **R1** | "Nissan skyline GT-R R34" by Chr BMW, https://www.youtube.com/watch?v=oZL2RAcG2p4 | cold start, idle, revving. The user says the engine is off until 1:02 and then on only briefly, so R1 can give at most a start and a short idle. | CC BY 3.0. **The user saw "Creative Commons Attribution license (reuse allowed)"** on the YouTube page (DECISIONS "RB26 recording R1 licence"). | Waiting for the file. Then the music and voice scan on t ≥ 62 s and check clips for a listening check. It enters `clearances.json` with no cleared span until the user clears one. |
| R2 | VENOM, https://www.youtube.com/watch?v=OB7lZG14OIc | a tuned car with anti-lag and flames | CC BY (YouTube tag, not checked by the user) | not proposed: not stock; at most pops |
| A4 | Commons, YouTube 96H5NNx74rQ ("nissan GTR r34 skyline sound test", 1:09) | R34 test clip | CC BY 3.0 on Commons; the video's licence is shown as CC BY "until 31 July 2025" | backup; licence state and music unclear |
| A5 | Commons, YouTube 3mz7fase9pk (R32 with an HKS exhaust, 0:25) | aftermarket exhaust, includes a cold start | CC BY 3.0 on Commons | backup; not stock |

- Excluded: game mods (GTA/FiveM), a Patreon sound mod and an "Engine Sim" model. These are not recordings, or their licences do not allow reuse.
- A Freesound search for "rb26" returned HTTP 429 (rate-limited). The Commons RB26 category holds images only.
- Nothing found covers a stock rev limiter or 5,000–8,000 rpm. Recording our own (D8-2 (b)) is still the only sure way to get those.
- Credit line for R1, if it is used: "Nissan skyline GT-R R34" by Chr BMW, YouTube oZL2RAcG2p4, CC BY 3.0 (https://creativecommons.org/licenses/by/3.0/), excerpted and modified.

## Next (part 2, after the user starts downloading) (rev .1 text; done in D8/D8b)
- The D8 synthesis method: granular or rpm-crossfade playback driven by sim rpm and load, pops and fuel-cut gaps on sim events, the turbo and BOV layers at Full, and the D7 decisions kept.
- What the sample approach cannot do (per-event timing, stepping), and how it stays tied to the sim.
- Retry the two Commons searches that failed, and search further RB26 sources.
