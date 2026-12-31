"""ENG-001-D8h sample-based sound: offline demo renderer (product_designer with vehicle_engineer).

  <blender python> -I design/sound/src/render_samples.py <run_dir> <grains_dir> <out_dir> [off|subtle|full] [prefix] [--calibrate] [--test]

The bank's clearance record (grains.json `clearance_list`, written by prepare_grains) is printed in the checks.
A bank without one, or cut under an untracked clearance list, is refused unless --test is given (R30 L3).
The bank's recorded sha256 is compared with the tracked design/sound/src/clearances.json beside this script;
the bank's own `tracked` flag is not trusted (R30 hardening, D8g).
Every grain and one-shot is then re-checked against the tracked list itself: its source must be listed with the
same sha256 and licence, and its source span must lie inside a cleared span (R30 L5, D8h). A bank that copies the
tracked hash into its record but holds uncleared material is refused unless --test is given.

Run with Blender 5.3's bundled python.exe (it has numpy), not with `blender --python`: this script reads
sys.argv directly. Reads ONLY our own vss_cli output (trace.csv, events.jsonl) and the prepared grains
(grains.json and WAVs from prepare_grains.py). Writes <prefix>_outside.wav, <prefix>_in_car.wav (48 kHz,
16-bit, mono) and <prefix>_checks.txt; prefix defaults to D8d_demo. It never writes simulation state.
--calibrate prints the level constants measured on this run (used once to set the frozen constants below).

CAUSAL (R21 H1, lead ruling): every sample at time t is computed only from events with time <= t and from
tick-end state with time <= t (state_at, sig_c). No future EVO is used. At each EVO the next EVO is
PREDICTED from the speed and its slope at that moment; the grain slice is read at the rate that would land
it on the predicted EVO, and when the actual next EVO arrives (earlier or later) the read jumps to the next
grain slice with a 2.5 ms equal-gain crossfade. Every smoothing is trailing (D8d, R25 N1) and events are placed on the
first sample at or after their time (ceil, R25 nit). Grain choice is made at the cylinder-1 EVO from the speed
and load at that moment and is stateless: a hash of (seed, cycle number from the event angle, load, bin)
(R21 M5), with a rule that never plays the same grain in a bin in two consecutive cycles (D8d, R25 N2). Pop decisions hash (seed, event angle, cylinder). Levels are frozen constants (R21 L5).

Layers (design/ENG-001_sound_samples.md):
  RECORDED, PHYSICS-TIMED  one recorded 720-degree grain per engine cycle, read slice by slice from EVO to
                           EVO (above). Two speed bins crossfaded by rpm, on/off load blended from
                           engine.T_indicated. A slice whose cylinder did not fire is ducked by 18 dB.
  SYNTH, PHYSICS-TIMED     a crisp synthesized pulse train (fired and unfired, both banks) at -10 dB under the
                           bed (D8-4), and the fallback bed where a slice's grain stretch is beyond 15-25 %.
  RECORDED, DECORATION     overrun pops on unfired EVO events (8 %, D8-3), blow-off on the D7b rule, a looped
                           turbo whistle pitched by the illustrative turbo speed. There is no starter one-shot.
"""
import csv
import hashlib
import json
import math
import os
import sys
import wave

import numpy as np

FS = 48000
DT = 0.001
P_AMB = 101325.0
DP_WG = 0.69e5
T_IND_REF = 330.0
FIRING = [1, 5, 3, 6, 2, 4]
EVO_STEP_DEG = 120.0           # crank degrees between consecutive EVO events in firing order
TRANSIENT_DB = -10.0           # D8-4
DUCK = 10 ** (-18 / 20)        # unfired slice
POP_P = 0.08                   # D8-3
XF = int(0.0025 * FS)          # 2.5 ms equal-gain crossfade at every EVO (slice jump)
SLOPE_TICKS = 4                # speed slope for the EVO prediction: over the last 4 ticks
MAX_RATIO = 0.0404             # the grain rule: bins 4 % apart, grains within +-2 % of a bin (prepare_grains)
STRETCH_FULL = 0.15            # fallback (b): a slice stretched up to 15 % plays the grain alone ...
STRETCH_MAX = 0.25             # ... from 15 % to 25 % it crossfades into the synthesized bed; beyond, synthesis only
SEED = 20261230
# ---- frozen levels (R21 L5). Measured once with --calibrate on design/sound/src/demo_scenario.json
#      (final H 57be533b1a6ea775) and the D8b grain bank, then fixed; nothing is measured per run.
K_SYN = 0.452                 # synthesized pulse train -> grain-bed level
G_BED = 2.397                  # engine bus gain: engine bus RMS over the running part = E_REF
E_REF = 0.10                   # engine bus reference RMS (-20 dBFS); decoration levels are relative to it
OUT_GAIN = 0.846               # master gain, outside mix
IN_GAIN = 0.853                # master gain, in-car mix
# ---- decoration levels at turbo/BOV "Full" (D8c fix: D8b scaled raw one-shots by 1/grain-bed RMS, which put
#      decoration peaks about +26 dB over the engine). "Subtle" is 8 dB under Full; "Off" removes BOV and whistle.
POP_PEAK_DB = 6.0              # pop peak re E_REF (pops +-4 dB around it)
BOV_PEAK_DB = 6.0              # blow-off peak at full boost re E_REF
WHISTLE_RMS_DB = -12.0         # whistle RMS at full boost re E_REF

args = [a for a in sys.argv[1:] if not a.startswith("--")]
CALIBRATE = "--calibrate" in sys.argv
run_dir, grains_dir, out_dir = args[0], args[1], args[2]
TURBO_LEVEL = args[3] if len(args) > 3 else "full"
PREFIX = args[4] if len(args) > 4 else "D8d_demo"
TURBO_GAIN = {"off": 0.0, "subtle": 10 ** (-8 / 20), "full": 1.0}[TURBO_LEVEL]
os.makedirs(out_dir, exist_ok=True)


def h64(*key):
    """Stateless hash -> integer (R21 M5): the same key always gives the same choice, offline or live."""
    return int.from_bytes(hashlib.blake2b(":".join(str(k) for k in (SEED,) + key).encode(), digest_size=8).digest(), "little")


def u01(*key):
    return h64(*key) / 2.0 ** 64


# ---------- run ----------
with open(os.path.join(run_dir, "trace.csv"), newline="") as f:
    r = csv.reader(f)
    head = next(r)
    rows = list(r)
WANT = ["rpm", "p", "ignition", "p_m_Pa", "p_b_Pa", "T_ind_Nm", "fuel_cut"]
col = {h: i for i, h in enumerate(head)}
tr = {h: np.array([float(row[col[h]]) for row in rows]) for h in WANT}
NT = len(rows)
NS = int(NT * DT * FS)
TEND = (np.arange(NT) + 1) * DT            # tick k ends at (k+1) dt
with open(os.path.join(run_dir, "events.jsonl")) as f:
    events = [json.loads(l) for l in f]
for e in events:
    e["t"] = (e["tick"] + e["frac"]) * DT
    e["deg_total"] = e["angle_deg"]          # angle_deg is already the total crank angle (vss_cli; R25 N2)


def k_at(t):
    """Latest tick whose end time is <= t (-1 if none): the newest state a causal renderer may read at t."""
    return int(math.floor(t / DT + 1e-9)) - 1


def state_at(name, t):
    k = k_at(t)
    return float(tr[name][max(k, 0)])


def sig_c(name, t):
    """Causal per-sample signal: linear between tick ends, delayed one tick so that only past values are used."""
    return np.interp(t - DT, TEND, tr[name])


def omega_slope_at(t):
    """(rpm, d rpm / dt) from tick-end state <= t."""
    k = max(k_at(t), 0)
    k0 = max(k - SLOPE_TICKS, 0)
    return float(tr["rpm"][k]), (float(tr["rpm"][k]) - float(tr["rpm"][k0])) / max((k - k0) * DT, DT)


def predict_dt(t):
    """Predicted time to the next EVO (120 crank degrees) from the speed and its slope at t."""
    rpm, slope = omega_slope_at(t)
    w = max(rpm, 1.0) * 6.0                 # deg/s
    a = slope * 6.0                         # deg/s^2
    t_lin = EVO_STEP_DEG / w
    if abs(a) < 1e-9:
        return t_lin
    disc = w * w + 2.0 * a * EVO_STEP_DEG
    tp = (-w + math.sqrt(disc)) / a if disc > 0 else 2.0 * t_lin
    return min(max(tp, 0.5 * t_lin), 2.0 * t_lin)


# fired flag per EVO: that cylinder's latest spark before it, fuel_cut == 0 and ignition != off at its tick
last_spark = {}
evos = []
for e in events:
    if e["kind"] == "spark":
        last_spark[e["cyl"]] = e["tick"]
    elif e["kind"] == "EVO":
        k = last_spark.get(e["cyl"])
        e["fired"] = k is not None and tr["fuel_cut"][k] == 0 and tr["ignition"][k] != 0
        evos.append(e)

# ---------- grains ----------
gj = json.load(open(os.path.join(grains_dir, "grains.json")))
CLR = gj.get("clearance_list")
with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "clearances.json"), "rb") as _f:
    TRACKED_SHA = hashlib.sha256(_f.read()).hexdigest()
# tracked only when the bank's recorded hash is the tracked list's hash; the bank's own flag is not trusted
CLR_TRACKED = isinstance(CLR, dict) and CLR.get("sha256") == TRACKED_SHA
if not CLR_TRACKED and "--test" not in sys.argv:
    print(f"REFUSED grain bank {os.path.basename(os.path.normpath(grains_dir))}: "
          + ("no clearance_list record" if not isinstance(CLR, dict) else f"cut under an untracked clearance list ({CLR.get('file')}, sha256 {str(CLR.get('sha256'))[:12]}..., tracked design/sound/src/clearances.json is {TRACKED_SHA[:12]}...)")
          + "; use --test only for tests (R30 L3, D8g)")
    sys.exit(4)

# every grain and one-shot against the tracked list itself (R30 L5): the bank's record is only a claim
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import prepare_grains as pgr  # noqa: E402  (numpy only on this path; audaspace is not needed)
TRACKED_CLR = pgr.load_clearances(os.path.join(os.path.dirname(os.path.abspath(__file__)), "clearances.json"))


def span_problem(src_id, a, b):
    """Reason the source span [a, b] s of src_id is not cleared by the tracked list, or None."""
    clr = TRACKED_CLR.get(src_id)
    if clr is None:
        return f"source {src_id!r} is not in the tracked clearance list"
    rec = next((s for s in gj.get("sources", []) if s.get("id") == src_id), None)
    if rec is None or rec.get("sha256") != clr.get("sha256") or rec.get("licence") != clr.get("licence"):
        return f"source {src_id!r}: sha256 or licence differs from the tracked clearance list"
    if not pgr.span_cleared(clr, a, b):
        return f"source {src_id!r} span {a:.3f}-{b:.3f} s is not inside a cleared span"
    return None


span_bad = []
for _i, _g in enumerate(gj.get("grains", [])):
    try:
        _a = float(_g["source_start_s"])
        _why = span_problem(_g.get("source"), _a, _a + float(_g["length"]) / float(gj["fs"]))
    except (KeyError, TypeError, ValueError):
        _why = "grain has no valid source, source_start_s or length"
    if _why:
        span_bad.append(f"grain {_i} ({_g.get('wav')}): {_why}")
for _o in gj.get("oneshots", []):
    try:
        _why = span_problem(_o.get("source"), float(_o["start_s"]), float(_o["end_s"]))
    except (KeyError, TypeError, ValueError):
        _why = "one-shot has no valid source, start_s or end_s"
    if _why:
        span_bad.append(f"one-shot {_o.get('name')}: {_why}")
if span_bad and "--test" not in sys.argv:
    print(f"REFUSED grain bank {os.path.basename(os.path.normpath(grains_dir))}: {len(span_bad)} grain or one-shot span(s) "
          f"not cleared by the tracked design/sound/src/clearances.json, first: {span_bad[0]}; use --test only for tests (R30 L5, D8h)")
    sys.exit(4)
print(f"clearance spans: {len(gj.get('grains', []))} grains and {len(gj.get('oneshots', []))} one-shots checked against the tracked list, "
      f"{len(span_bad)} not cleared" + (" (--test run)" if span_bad else ""))


def read_wav(path):
    with wave.open(path) as w:
        assert w.getframerate() == FS and w.getsampwidth() == 2 and w.getnchannels() == 1
        return np.frombuffer(w.readframes(w.getnframes()), dtype="<i2").astype(np.float64) / 32767.0


wavs = {}
groups = {}
for g in gj["grains"]:
    if g["wav"] not in wavs:
        wavs[g["wav"]] = read_wav(os.path.join(grains_dir, g["wav"]))
    groups.setdefault(g["load"], {}).setdefault(g["bin_rpm"], []).append(g)
shots = {o["name"]: read_wav(os.path.join(grains_dir, o["wav"])) for o in gj["oneshots"]}


def reachable(load, rpm):
    return load in groups and min(abs(rpm / b - 1.0) for b in groups[load]) <= MAX_RATIO


def pick_index(load, b, n, N):
    """Stateless grain index for cycle n in bin (load, b); never equal to the index for n - 1 or n + 1 (R25 N2).
    N == 1: 0 (a repeat is unavoidable). N == 2: alternate by cycle parity from a hashed per-bin start.
    N >= 3: even n take a hashed index; odd n take a hashed index among the N values left after removing the
    indices of both even neighbours (each a pure function of its own cycle number, so no state is read).
    Two consecutive cycles are always one even and one odd, so they never share an index."""
    if N == 1:
        return 0
    if N == 2:
        return (h64("grain2", load, b) + n) % 2
    if n % 2 == 0:
        return h64("grain", n, load, b) % N
    excl = {h64("grain", n - 1, load, b) % N, h64("grain", n + 1, load, b) % N}
    cand = [i for i in range(N) if i not in excl]
    return cand[h64("grain", n, load, b) % len(cand)]


def pick(load, b, n):
    lst = groups[load][b]
    j = pick_index(load, b, n, len(lst))
    return lst[j], j


def cycle_plan(e0):
    """At a cylinder-1 EVO: choose the grains of this cycle from the speed and load at that moment."""
    t0 = e0["t"]
    rpm0 = max(state_at("rpm", t0), 1.0)
    tind = state_at("T_ind_Nm", t0)
    fired = e0["fired"]
    level = min(1.2, max(0.15, (max(tind, 0.0) / T_IND_REF) ** 0.6)) if fired else 0.15
    xload = min(1.0, max(0.0, (tind - 20.0) / 200.0)) if fired else 0.0
    n = int(math.floor((e0["deg_total"] - 121.0) / 720.0 + 0.5))      # cycle number from the event angle
    plan, fallback = [], 0
    for load, wl in (("on", xload), ("off", 1.0 - xload)):
        if wl <= 0:
            continue
        other = "off" if load == "on" else "on"
        if not reachable(load, rpm0) and reachable(other, rpm0):
            fallback += 1
            load = other
        if load not in groups:
            continue
        bins = sorted(groups[load])
        lo_b = max([b for b in bins if b <= rpm0], default=None)
        hi_b = min([b for b in bins if b >= rpm0], default=None)
        if lo_b is not None and hi_b is not None and lo_b != hi_b:
            w = math.log(rpm0 / lo_b) / math.log(hi_b / lo_b)
            pairs = [(lo_b, math.cos(0.5 * math.pi * w)), (hi_b, math.sin(0.5 * math.pi * w))]
        else:
            pairs = [(lo_b if lo_b is not None else hi_b, 1.0)]
        for b, wb in pairs:
            g, j = pick(load, b, n)
            plan.append((g, wl * wb, (load, b, j)))
    return {"n": n, "level": level, "plan": plan, "fallback": fallback}


# ---------- 1. recorded bed: causal slice-by-slice reading ----------
bed = np.zeros(NS)
sw_raw = np.ones(NS)                         # synthesized-bed weight per sample (1 = no grain)
CLASSES = ("in_rule", "stretched", "crossfade", "synth")
stats = {"cycles": 0, "slices": 0, "group_fallback": 0, "by_source": {}, "repeats": 0, "repeat_pairs": 0, "single_pairs": 0, "seq_breaks": 0,
         "class_slices": dict.fromkeys(CLASSES, 0), "class_s": dict.fromkeys(CLASSES, 0.0),
         "class_maxdev": dict.fromkeys(CLASSES, 0.0), "ducked": 0}
pred_err = []                                # (rpm, class, predicted - actual in crank degrees)
jump_deg = []                                # (t_s, actual read pointer at the actual EVO minus the next slice onset, grain deg)
rate_dev = []                                # (t_s, measured playback rate from the read pointer / planned rate - 1)
slice_log = []                               # (t_start, t_end, grain weight > 0, class)
prev_choice = {}


def xf_window(ns, ne_cut, n_end):
    """Window for samples ns..n_end-1: sin^2 fade-in over the first XF, cos^2 fade-out from ne_cut (equal gain)."""
    m = np.arange(ns, n_end)
    w = np.ones(len(m))
    a = m < ns + XF
    w[a] = np.sin(0.5 * np.pi * (m[a] - ns + 0.5) / XF) ** 2
    b = m >= ne_cut
    w[b] = np.cos(0.5 * np.pi * np.clip((m[b] - ne_cut + 0.5) / XF, 0, 1)) ** 2
    return w


cyc = None
expect = 0
for i, e in enumerate(evos):
    t_s = e["t"]
    nxt = evos[i + 1] if i + 1 < len(evos) else None
    # cycle bookkeeping, causal: the sequence is checked as each EVO arrives
    if e["cyl"] == FIRING[0]:
        cyc = cycle_plan(e)
        expect = 0
        stats["cycles"] += 1
        stats["group_fallback"] += cyc["fallback"]
        seen = set()
        for g, wgt, key in cyc["plan"]:
            if key[:2] in seen:                     # both load groups fell back to the same bin (R30 nit 6)
                continue
            seen.add(key[:2])
            prev = prev_choice.get(key[:2])
            if prev is not None and prev[0] == cyc["n"] - 1:      # the same bin was played in the real previous cycle
                if len(groups[key[0]][key[1]]) > 1:
                    stats["repeat_pairs"] += 1
                    stats["repeats"] += prev[1] == key[2]          # the grain index actually played, both cycles
                else:
                    stats["single_pairs"] += 1
            prev_choice[key[:2]] = (cyc["n"], key[2])
    elif cyc is not None:
        expect += 1
        if expect > 5 or e["cyl"] != FIRING[expect]:
            stats["seq_breaks"] += 1
            cyc = None                       # broken sequence (or ring overflow): synthesis until the next cylinder-1 EVO
    T_pred = predict_dt(t_s)
    t_e = nxt["t"] if nxt is not None else t_s + T_pred       # the actual next EVO, used only from its own time on
    ns = int(math.ceil(t_s * FS))              # first sample at or after the event (R25 nit)
    ne = min(NS, int(math.ceil(t_e * FS)))
    n_end = min(NS, ne + XF)
    if ns >= NS or ne <= ns:
        continue
    rpm_s = state_at("rpm", t_s)
    stats["slices"] += 1
    if cyc is None:
        cls, worst, cover = "synth", 9.0, 0.0
    else:
        s = expect
        gain = 1.0 if e["fired"] else DUCK
        stats["ducked"] += 0 if e["fired"] else 1
        win = xf_window(ns, ne, n_end)
        mm = np.arange(ns, n_end)
        worst, cover, placed = 0.0, 0.0, False
        for g, wgt, key in cyc["plan"]:
            on = g["slice_onsets"]
            piece = on[s + 1] - on[s]
            rate = piece / (T_pred * FS)     # read rate that lands the slice on the PREDICTED next EVO
            dev = abs(rate - 1.0)
            wg = 1.0 if dev <= STRETCH_FULL else max(0.0, (STRETCH_MAX - dev) / (STRETCH_MAX - STRETCH_FULL))
            worst = max(worst, dev)
            cover += wgt * wg
            if wg <= 0:
                continue
            x = wavs[g["wav"]]
            pos = on[s] + (mm - t_s * FS) * rate
            pos = np.clip(pos, g["start"], g["start"] + g["length"] - 2)
            if ne - ns >= 2:                 # V-16 c condition 2: playback rate measured from the read pointer used
                rate_dev.append((t_s, ((pos[ne - ns - 1] - pos[0]) / (ne - ns - 1)) / rate - 1.0))
            k = np.floor(pos).astype(np.int64)
            fr = pos - k
            bed[ns:n_end] += wgt * wg * cyc["level"] * gain * win * (x[k] * (1 - fr) + x[k + 1] * fr)
            stats["by_source"][g["source"]] = stats["by_source"].get(g["source"], 0) + 1
            if nxt is not None and ne < n_end:  # V-16 c condition 1: the actual read pointer at the actual EVO sample
                jump_deg.append((t_s, (pos[ne - ns] - on[s + 1]) / piece * EVO_STEP_DEG))
            placed = True
        cls = "in_rule" if worst <= MAX_RATIO else "stretched" if worst <= STRETCH_FULL else "crossfade" if worst <= STRETCH_MAX else "synth"
        if not placed:
            cls = "synth"
    sw_raw[ns:ne] = 1.0 - min(1.0, cover)
    stats["class_slices"][cls] += 1
    stats["class_s"][cls] += t_e - t_s
    if cls != "synth":
        stats["class_maxdev"][cls] = max(stats["class_maxdev"][cls], worst)
    if nxt is not None and tr["ignition"][max(k_at(t_s), 0)] != 0:
        pred_err.append((rpm_s, cls, (T_pred - (t_e - t_s)) / (t_e - t_s) * EVO_STEP_DEG))
    slice_log.append((t_s, t_e, cover > 0, cls))


# ---------- 2. synthesized pulse train: transient layer (-10 dB) and fallback bed ----------
def biquad(x, kind, f0, q=0.707):
    w = 2 * math.pi * f0 / FS
    al = math.sin(w) / (2 * q)
    c = math.cos(w)
    a0 = 1 + al
    if kind == "bp":
        b = (al / a0, 0.0, -al / a0)
    elif kind == "lp":
        b = ((1 - c) / 2 / a0, (1 - c) / a0, (1 - c) / 2 / a0)
    else:
        b = ((1 + c) / 2 / a0, -(1 + c) / a0, (1 + c) / 2 / a0)
    a1, a2 = -2 * c / a0, (1 - al) / a0
    x1 = x2 = y1 = y2 = 0.0
    xs = x.tolist()
    ys = [0.0] * len(xs)
    for i, v in enumerate(xs):
        o = b[0] * v + b[1] * x1 + b[2] * x2 - a1 * y1 - a2 * y2
        x2, x1, y2, y1 = x1, v, y1, o
        ys[i] = o
    return np.array(ys)


BANK = {1: 0, 2: 0, 3: 0, 4: 1, 5: 1, 6: 1}    # front turbo fed by 1-3, rear by 4-6
exc = np.zeros(NS)
crack = np.zeros(NS)
for e in evos:
    k = max(k_at(e["t"]), 0)                  # causal: the tick that ended before the event
    rpm = max(tr["rpm"][k], 1.0)
    bank = BANK[e["cyl"]]
    if e["fired"]:
        tind = max(0.0, tr["T_ind_Nm"][k])
        amp = min(1.2, max(0.12, (tind / T_IND_REF) ** 0.6)) * (0.85 if bank else 1.0)
    else:
        amp = 0.07 * tr["p_m_Pa"][k] / P_AMB
    if amp <= 0:
        continue
    T120 = 20.0 / rpm
    tau = min(0.004, max(0.00035, 0.22 * T120)) * (1.15 if bank else 1.0)
    L = int(min(6 * tau, 0.9 * T120) * FS) + 1
    tt = np.arange(L) / FS
    n0 = int(math.ceil(e["t"] * FS))
    m = min(L, NS - n0)
    if m <= 0:
        continue
    exc[n0:n0 + m] += amp * ((1 - np.exp(-tt / 0.00025)) * np.exp(-tt / tau))[:m]
    if e["fired"]:                            # the "crack": 3 ms of hashed noise (stateless per event)
        Lc = int(0.003 * FS)
        mc = min(Lc, NS - n0)
        nz = np.random.default_rng(h64("crack", e["angle_rev"], round(e["angle_deg"] * 1000), e["cyl"])).uniform(-1, 1, mc)
        crack[n0:n0 + mc] += 0.30 * amp * nz * np.exp(-np.arange(mc) / (0.0008 * FS))
body = biquad(exc, "bp", 280, 1.5) + 0.6 * biquad(exc, "bp", 640, 2.0) + 0.5 * exc
body = body + 0.8 * biquad(body, "bp", 95, 2.0)
syn = biquad(body, "lp", 6000) + biquad(biquad(crack, "hp", 2000), "lp", 7000)

# ---------- 3. decoration (unit-normalised components, levels applied at the mix) ----------
d_pop = np.zeros(NS)
d_bov = np.zeros(NS)
d_wh = np.zeros(NS)
pops = [v / np.max(np.abs(v)) for k, v in sorted(shots.items()) if k.startswith("pop")]
n_pops = 0
cut_start = [k for k in range(1, NT) if tr["fuel_cut"][k] and not tr["fuel_cut"][k - 1]]
for e in evos:
    if e["fired"] or not pops:
        continue
    k = max(k_at(e["t"]), 0)
    overrun = tr["rpm"][k] > 2500 and tr["p_m_Pa"][k] < 30e3 and tr["ignition"][k] == 2
    after_cut = any(0 <= k - c < 300 for c in cut_start)
    key = (e["angle_rev"], round(e["angle_deg"] * 1000), e["cyl"])
    if (overrun or after_cut) and u01("pop", *key) < POP_P:
        s = pops[h64("popwhich", *key) % len(pops)] * 10 ** ((u01("popgain", *key) * 8 - 4) / 20)
        n0 = int(math.ceil(e["t"] * FS))
        m = min(len(s), NS - n0)
        d_pop[n0:n0 + m] += s[:m]
        n_pops += 1
bov_t = []
armed = True
for k in range(1, NT):
    drop = tr["p"][max(0, k - 150):k].max() - tr["p"][k]
    cond = drop > 0.3 and tr["p_b_Pa"][k] - P_AMB > 15e3
    if cond and armed:
        armed = False
        t_k = (k + 1) * DT                    # known at the end of tick k
        bov_t.append(t_k)
        if "bov" in shots:
            s = shots["bov"] / np.max(np.abs(shots["bov"])) * min(1.0, (tr["p_b_Pa"][k] - P_AMB) / DP_WG)
            n0 = int(math.ceil(t_k * FS))
            m = min(len(s), NS - n0)
            d_bov[n0:n0 + m] += s[:m]
    if not cond:
        armed = True
tt = np.arange(NS) / FS
rr = np.sqrt(np.maximum(0.0, sig_c("p_b_Pa", tt) - P_AMB) / DP_WG)
if "whistle" in shots:
    w = shots["whistle"]
    pos = np.cumsum(0.6 + 0.8 * rr) % (len(w) - 1)           # ILLUSTRATIVE pitch map
    i = pos.astype(np.int64)
    w = w / np.sqrt(np.mean(w ** 2))                          # unit RMS loop
    d_wh += rr * rr * (w[i] * (1 - (pos - i)) + w[i + 1] * (pos - i))


# ---------- mixes (frozen levels) ----------
def rms(x):
    return float(np.sqrt(np.mean(x * x))) if len(x) else 0.0


k5 = int(0.005 * FS)
sw = np.convolve(sw_raw, np.ones(k5) / k5)[:NS]   # TRAILING 5 ms mean: sample m uses m-k5+1..m only (R25 N1)
run0, run1 = int(round(evos[0]["t"] * FS)), int(round(evos[-1]["t"] * FS))
if CALIBRATE:
    full = (sw < 0.01) & (np.abs(bed) > 0)
    k_syn_m = rms(bed[full]) / rms(syn[full])
    e_raw = bed + k_syn_m * syn * sw + k_syn_m * syn * 10 ** (TRANSIENT_DB / 20)
    g_bed_m = E_REF / rms(e_raw[run0:run1])
    print(f"CALIBRATE K_SYN {k_syn_m:.4f} (over {full.sum() / FS:.2f} s of grain-only slices); G_BED {g_bed_m:.4f}")
L_bed = G_BED * bed                                           # recorded bed
L_sbed = G_BED * K_SYN * syn * sw                             # synthesized fallback bed
L_tr = G_BED * K_SYN * syn * 10 ** (TRANSIENT_DB / 20)        # transient layer
eng = L_bed + L_sbed + L_tr                                   # ENGINE BUS (no decoration)
deco = E_REF * (10 ** (POP_PEAK_DB / 20) * d_pop + TURBO_GAIN * (10 ** (BOV_PEAK_DB / 20) * d_bov
                                                                 + 10 ** (WHISTLE_RMS_DB / 20) * d_wh))
outside = eng + deco
cabin = biquad(biquad(outside, "lp", 700), "lp", 700)
in_car = cabin + 0.5 * biquad(cabin, "bp", 60, 1.5)
if CALIBRATE:
    print(f"CALIBRATE OUT_GAIN {0.891 / np.max(np.abs(outside)):.4f}; IN_GAIN {0.891 / np.max(np.abs(in_car)):.4f} (peak -1 dBFS on this run)")


def finish(x, g, name):
    y = x * g
    clipped = int(np.sum(np.abs(y) > 1.0))
    q = np.round(np.clip(y, -1, 1) * 32767).astype("<i2")
    with wave.open(os.path.join(out_dir, name), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(FS)
        w.writeframes(q.tobytes())
    return 20 * math.log10(max(1e-12, float(np.max(np.abs(y))))), clipped


pk_out, cl_out = finish(outside, OUT_GAIN, f"{PREFIX}_outside.wav")
pk_in, cl_in = finish(in_car, IN_GAIN, f"{PREFIX}_in_car.wav")

# ---------- checks ----------
lines = []


def fire_check(t0, t1, x):
    """Autocorrelation firing frequency in [t0, t1] against the EVO rate from the sim's mean rpm."""
    a, b = int(t0 * FS), int(t1 * FS)
    seg = x[a:b]
    rpm_mean = float(tr["rpm"][int(t0 / DT):int(t1 / DT)].mean())
    f_exp = rpm_mean / 20.0
    if rms(seg) < 1e-6:
        return None, f_exp
    env = np.abs(seg) - np.abs(seg).mean()
    lags = np.arange(int(FS / (f_exp * 1.5)), int(FS / (f_exp / 1.5)) + 1)
    c = np.array([np.dot(env[:-L], env[L:]) for L in lags])
    i = int(np.argmax(c))
    d = 0.5 * (c[i - 1] - c[i + 1]) / (c[i - 1] - 2 * c[i] + c[i + 1]) if 0 < i < len(c) - 1 else 0.0
    return 100 * ((FS / (lags[i] + d)) / f_exp - 1), f_exp


def window_info(t0, t1):
    n_gr = sum(1 for a, b, has, _ in slice_log if has and b > t0 and a < t1)
    n_all = sum(1 for a, b, _, _ in slice_log if b > t0 and a < t1)
    return n_gr, n_all, float(sw[int(t0 * FS):int(t1 * FS)].mean())


lines.append(f"{PREFIX}: run {os.path.basename(os.path.normpath(run_dir))}, bank of {len(gj['grains'])} grains; turbo/BOV level {TURBO_LEVEL}")
lines.append(f"grain bank clearance list: {CLR.get('file')} sha256 {CLR.get('sha256')} ({'tracked' if CLR_TRACKED else 'NOT tracked: --test run'})" if isinstance(CLR, dict) else "grain bank clearance list: NONE (--test run)")
lines.append(f"sources used: {sorted(stats['by_source'].items())} (slice reads)")
lines.append(f"cycles started {stats['cycles']}; EVO slices {stats['slices']}; sequence breaks {stats['seq_breaks']}; "
             f"load-group fallbacks {stats['group_fallback']}; same grain as in the previous cycle, same bin: {stats['repeats']} of {stats['repeat_pairs']} consecutive same-bin pairs (bins with one grain, unavoidable: {stats['single_pairs']} pairs); ducked (unfired) slices {stats['ducked']}")
tot = sum(stats["class_s"].values())
lines.append("slice classes (per-piece stretch = |predicted read rate - 1|, worst grain in the slice; R21 M4):")
for c in CLASSES:
    md = f", worst {100 * stats['class_maxdev'][c]:.1f} %" if c != "synth" else ""
    lines.append(f"  {c:9s} {stats['class_slices'][c]:5d} slices, {stats['class_s'][c]:6.2f} s ({100 * stats['class_s'][c] / tot:4.1f} %){md}")
lines.append(f"  [in_rule <= {100 * MAX_RATIO:.2f} %, stretched <= {100 * STRETCH_FULL:.0f} %, crossfade <= {100 * STRETCH_MAX:.0f} %, synth beyond, no grain, or broken sequence]")
pe = np.array([p for r_, _, p in pred_err if r_ >= 400.0])
pe_cr = np.array([p for r_, _, p in pred_err if r_ < 400.0])
lines.append(f"causal EVO prediction error (predicted - actual, crank deg, {len(pe)} slices at >= 400 rpm with ignition on): median {np.median(pe):+.2f}, "
             f"|err| p50 {np.percentile(np.abs(pe), 50):.2f}, p90 {np.percentile(np.abs(pe), 90):.2f}, p99 {np.percentile(np.abs(pe), 99):.2f}, max {np.max(np.abs(pe)):.2f}")
if len(pe_cr):
    lines.append(f"  below 400 rpm (cranking, first fires; all synthesized): {len(pe_cr)} slices, |err| p90 {np.percentile(np.abs(pe_cr), 90):.2f}, max {np.max(np.abs(pe_cr)):.2f} deg")
for c in CLASSES:
    pc = np.array([p for r_, cc, p in pred_err if cc == c and r_ >= 400.0])
    if len(pc):
        lines.append(f"  {c:9s} |err| p90 {np.percentile(np.abs(pc), 90):.2f}, max {np.max(np.abs(pc)):.2f} deg")
jd = np.abs(np.array([j for _, j in jump_deg])) if jump_deg else np.zeros(1)
rd = 100 * np.abs(np.array([d for _, d in rate_dev])) if rate_dev else np.zeros(1)
lines.append(f"playback rate measured from the read pointer vs planned (V-16 c condition 2, gate +-1 %): {len(rate_dev)} grain reads, |dev| max {np.max(rd):.4f} %")
lines.append(f"slice jump at the actual EVO (actual read pointer - next onset, grain deg; V-16 c condition 1): |jump| p50 {np.percentile(jd, 50):.2f}, p90 {np.percentile(jd, 90):.2f}, max {np.max(jd):.2f}")
lines.append(f"levels (frozen): K_SYN {K_SYN}, G_BED {G_BED}, E_REF {E_REF}; engine bus RMS over the running part {20 * math.log10(rms(eng[run0:run1])):.1f} dBFS "
             f"(E_REF {20 * math.log10(E_REF):.1f}); master gains outside {OUT_GAIN}, in-car {IN_GAIN}; output peaks {pk_out:.2f} / {pk_in:.2f} dBFS, clipped samples {cl_out} / {cl_in}")
dec_act = deco[np.abs(deco) > 1e-9]
lines.append(f"decoration re E_REF: peak {20 * math.log10(max(1e-12, np.max(np.abs(deco))) / E_REF):+.1f} dB, active RMS {20 * math.log10(max(1e-12, rms(dec_act)) / E_REF):+.1f} dB; "
             f"pops {n_pops} (p = {POP_P}); blow-off triggers {['%.3f s' % t for t in bov_t]}")



def grain_selftest():
    """The autocorrelation check applied to each grain alone, looped at its OWN labelled rate (no stretch, no
    mapping): how far the measure itself is off on recorded pulses."""
    out = {}
    for g in gj["grains"]:
        on = g["slice_onsets"]
        cyc_ = wavs[g["wav"]][int(round(on[0])):int(round(on[-1]))]
        f_g = FS / ((on[-1] - on[0]) / 6.0)
        x = np.tile(cyc_, int(np.ceil(0.12 * FS / len(cyc_))) + 2)[:max(int(0.12 * FS), 2 * len(cyc_))]
        env = np.abs(x) - np.abs(x).mean()
        lags = np.arange(int(FS / (f_g * 1.5)), int(FS / (f_g / 1.5)) + 1)
        c = np.array([np.dot(env[:-L], env[L:]) for L in lags])
        i = int(np.argmax(c))
        d = 0.5 * (c[i - 1] - c[i + 1]) / (c[i - 1] - 2 * c[i] + c[i + 1]) if 0 < i < len(c) - 1 else 0.0
        out.setdefault(g["load"], []).append(100 * ((FS / (lags[i] + d)) / f_g - 1))
    return out


JUMP_MAX_DEG = 1.0
lines.append("firing frequency (autocorrelation of |x|; expected = EVO rate from mean sim rpm). V-16 c bus = ENGINE BUS (bed + synthesized bed + transient, no decoration).")
lines.append("  V-16 c GATE (R25 MODIFIED, lead ruling): no grain in the window: engine bus within 2 %. With grains: transient layer within 2 %,")
lines.append(f"  every slice jump in the window (actual read pointer) <= {JUMP_MAX_DEG:.1f} grain deg, and every playback rate in the window within 1 % of plan.")
lines.append("  The engine-bus autocorrelation in grain windows is printed only (the old rule, not a gate), beside the grain self-test.")
st_ = grain_selftest()
lines.append("  grain self-test (each grain looped at its own rate, autocorrelation error): " + "; ".join(
    f"{k} {len(v)} grains, median {np.median(v):+.2f} %, {int(np.sum(np.abs(np.array(v)) > 2))} beyond 2 %, range {min(v):+.1f}..{max(v):+.1f} %" for k, v in sorted(st_.items())))
gate_ok = True
old_ok = True
for name, t0, t1 in (("idle", 2.5, 3.9), ("lift-off", 10.10, 10.22), ("coast", 11.20, 11.32)):
    n_gr, n_all, swm = window_info(t0, t1)
    lines.append(f"  {name} {t0:.2f}-{t1:.2f} s: {n_gr} of {n_all} slices with a grain, synthesized-bed share {100 * swm:.0f} %")
    res = {}
    for lab, x in (("engine bus", eng), ("  recorded bed", L_bed), ("  synth bed", L_sbed), ("  transient", L_tr), ("outside mix (info)", outside)):
        err, f_exp = fire_check(t0, t1, x)
        res[lab.strip()] = err
        lines.append(f"    {lab:20s} expected {f_exp:7.2f} Hz: {'no signal' if err is None else f'{err:+.2f} %'}")
    old = res["engine bus"] is not None and abs(res["engine bus"]) <= 2.0
    old_ok &= old
    if n_gr == 0:
        ok = old
        lines.append(f"    gate (no grain: engine bus <= 2 %) {'PASS' if ok else 'FAIL'}")
    else:
        jw = [abs(j) for t_, j in jump_deg if t0 <= t_ < t1]
        rw = [100 * abs(d) for t_, d in rate_dev if t0 <= t_ < t1]
        jmax, rmax = max(jw, default=0.0), max(rw, default=0.0)
        ok = res["transient"] is not None and abs(res["transient"]) <= 2.0 and jmax <= JUMP_MAX_DEG and rmax <= 1.0
        lines.append(f"    engine bus autocorrelation (info only) {'within' if old else 'beyond'} 2 %; gate: transient, slice jump max in window {jmax:.2f} deg ({len(jw)} reads), "
                     f"rate dev max in window {rmax:.4f} % ({len(rw)} reads): {'PASS' if ok else 'FAIL'}")
    gate_ok &= ok
lines.append(f"firing-frequency check (V-16 c gate, R25 modified): {'PASS' if gate_ok else 'FAIL'}; old engine-bus-everywhere rule (info) {'within' if old_ok else 'beyond'} 2 %")

WIN = 0.25


def readback(sigx):
    """rpm carried by the sound: per 50 ms frame (0.25 s window) the best order-pattern candidate
    (prepare_grains.order_scores) against the sim rpm. Correct within +-3 %, octave error at 2x or 0.5x.
    steady: sim rpm changes < 4 % across the window and no fuel cut; ramp: faster; limiter: a cut in the window."""
    ts_, cr_, S_ = pgr.order_scores(sigx, win_s=WIN, rpm_lo=600.0, rpm_hi=9000.0)
    out = {k: [0, 0, 0] for k in ("steady", "ramp", "limiter")}
    for i, tc in enumerate(ts_):
        k0, k1 = max(0, int((tc - WIN / 2) / DT)), min(NT - 1, int((tc + WIN / 2) / DT))
        if k1 <= k0 or min(tr["rpm"][k0], tr["rpm"][k1]) < 700 or tr["ignition"][int(tc / DT)] != 2:
            continue
        r_sim = float(tr["rpm"][int(tc / DT)])
        seg = tr["rpm"][k0:k1 + 1]
        cut = bool(np.any(tr["fuel_cut"][k0:k1 + 1]))
        cls = "limiter" if cut else "ramp" if (max(seg) / min(seg) - 1) > 0.04 else "steady"
        q = cr_[int(np.argmax(S_[i]))] / r_sim
        out[cls][0] += 1
        out[cls][1] += abs(q - 1) <= 0.03
        out[cls][2] += abs(q - 2) <= 0.06 or abs(q - 0.5) <= 0.015
    return out


rb_syn, rb_eng = readback(G_BED * K_SYN * syn), readback(eng)
lines.append("rpm read-back (R21; lead ruling (a)+(c)): gated on STEADY frames of the engine bus (>= 95 % correct, 0 octave errors); ramp and limiter frames reported against the synth-only reference")
for name, rb_ in (("synth only (reference)", rb_syn), ("engine bus", rb_eng)):
    lines.append(f"  {name}: " + "; ".join(f"{k} {v[1]}/{v[0]} ({100 * v[1] / max(1, v[0]):.0f} %), {v[2]} octave" for k, v in rb_.items()))
st = rb_eng["steady"]
rb_ok = st[0] > 0 and st[1] >= 0.95 * st[0] and st[2] == 0
lines.append(f"read-back gate (steady, engine bus): {'PASS' if rb_ok else 'FAIL'}")
lines.append(f"  V-16 c condition 4: this scenario's steady frames are at idle (synthesized); a steady stretch inside grain coverage is L7 (validation_engineer), not in this run")
with open(os.path.join(out_dir, f"{PREFIX}_checks.txt"), "w", newline="\n") as f:
    f.write("\n".join(lines) + "\n")
print("\n".join(lines))
