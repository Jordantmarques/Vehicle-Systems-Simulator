"""ENG-001-D8: cut phase-lockable engine-cycle grains and one-shots from recorded sources.

Run inside Blender 5.3 (it bundles audaspace with ffmpeg for Opus decoding, and numpy):

  blender -b --factory-startup --python design/sound/src/prepare_grains.py -- <source_dir> <out_dir>
          [--sources <sources.json>] [--clearances <clearances.json>] [--survey]

<source_dir> holds the downloaded files (art/source/sound/, git-ignored). The source list is
--sources (default <source_dir>/sources.json; the tracked copy is design/sound/src/sources.json).
The clearance list is --clearances (default: clearances.json next to this script, tracked). A list whose sha256
differs from the tracked file is refused unless --test is given (R25 L1); the list's name and sha256 are
recorded in grains.json and checks.txt. A span with start >= end or a non-finite bound is refused (R25 L2).
<out_dir> receives grains_<load>_<bin>.wav, oneshot_<name>.wav, grains.json and checks.txt.
Run it from the project root, never from inside the download folder.

sources.json (written by vehicle_engineer; user confirmations filled by the lead):
  {"sources": [{"file": "...", "id": "A1", "url": "...", "author": "...", "licence": "CC BY 3.0",
                "sha256": "...", "user_confirmed_cc_by": true,
                "segments": [{"start_s": 12.0, "end_s": 20.5, "load": "on"}],
                "oneshots": [{"name": "bov", "start_s": 3.10, "end_s": 3.90}]}]}

Licence gate (R21 M1): licence must be CC0, CC BY 3.0 or CC BY 4.0, and sha256 must match the file.
The source must be listed in the tracked clearance list with the same id, sha256 and licence. A
YouTube-origin source (flagged there, or with a youtube.com / "YouTube" origin or url, or an id
starting with "A" or "R") also needs user_confirmed_cc_by == true in both files and a DECISIONS
reference in the clearance list. Every segment and one-shot must lie inside a cleared span; one that
does not is refused and not cut.
--survey prints a firing-rate (rpm) track per source to help mark segments; it writes nothing.
"""
import hashlib
import json
import math
import os
import sys

import numpy as np

FS = 48000                       # working rate
ALLOWED = {"CC0", "CC BY 3.0", "CC BY 4.0"}
CYL = 6                          # firings per 720 deg
MAX_DEV_DEG = 3.0                # D8 §1.1: reject grains whose onsets deviate more than this
BIN_STEP = 1.04                  # geometric bin spacing: the +-2 % windows tile the range; |resample - 1| <= 4.04 %
BIN_TOL = 0.02                   # a grain joins a bin only within +-2 % of the bin centre
BIN_LO, BIN_HI = 950.0, 8000.0
PER_BIN = 8
CONF_MIN = 6.0                   # dB: minimum order-pattern score for a frame to count (rpm_track)
PAD = int(0.005 * FS)            # 5 ms pre- and post-roll around each grain, for crossfades
RMS_TARGET = 10 ** (-20 / 20)    # grains normalised to -20 dBFS RMS
PEAK_TARGET = 10 ** (-1 / 20)    # one-shots normalised to -1 dBFS peak


def bins():
    out, b = [], BIN_LO
    while b < BIN_HI * 1.0001:
        out.append(b)
        b *= BIN_STEP
    if out[-1] < BIN_HI * 0.995:
        out.append(BIN_HI)
    return out


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


TRACKED_CLEARANCES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "clearances.json")


def clearance_list_check(path, test):
    """(record, refusal reason or None) for the clearance list at path (R25 L1)."""
    got, want = sha256(path), sha256(TRACKED_CLEARANCES)
    rec = {"file": os.path.basename(path), "sha256": got, "tracked": got == want}
    if got != want and not test:
        return rec, (f"clearance list {os.path.basename(path)} (sha256 {got[:12]}...) is not the tracked "
                     f"design/sound/src/clearances.json (sha256 {want[:12]}...); use --test only for tests")
    return rec, None


def bad_span(a, b):
    """Reason a span is invalid (R25 L2), or None."""
    try:
        a, b = float(a), float(b)
    except (TypeError, ValueError):
        return "span bounds are not numbers"
    if not (math.isfinite(a) and math.isfinite(b)):
        return "span bound is not finite"
    if not a < b:
        return f"span start {a:g} s is not before its end {b:g} s"
    return None


def load_clearances(path):
    with open(path, encoding="utf-8") as f:
        return {c["id"]: c for c in json.load(f)["sources"]}


def youtube_origin(src, clr=None):
    if clr is not None and clr.get("youtube_origin"):
        return True
    text = " ".join(str(src.get(k, "")) for k in ("url", "origin", "title")).lower()
    return "youtube" in text or str(src.get("id", ""))[:1] in ("A", "R")


def licence_gate(src, path, clearances):
    """Return None if the source may be used, else the reason it is refused."""
    lic = src.get("licence")
    if lic not in ALLOWED:
        return f"licence {lic!r} is not one of {sorted(ALLOWED)}"
    clr = clearances.get(src.get("id"))
    if clr is None:
        return "not in the tracked clearance list"
    if clr.get("sha256") != src.get("sha256") or clr.get("licence") != lic:
        return "sha256 or licence differs from the tracked clearance list"
    if youtube_origin(src, clr):
        if src.get("user_confirmed_cc_by") is not True or clr.get("user_confirmed_cc_by") is not True:
            return "YouTube-origin CC BY without user_confirmed_cc_by == true (sources and clearance list)"
        if not clr.get("decisions"):
            return "YouTube-origin source without a DECISIONS reference in the clearance list"
    for k in ("url", "author", "file", "sha256"):
        if not src.get(k):
            return f"missing {k}"
    if not os.path.isfile(path):
        return "file not found"
    got = sha256(path)
    if got != src["sha256"]:
        return f"sha256 mismatch (file {got[:12]}..., sources.json {src['sha256'][:12]}...)"
    return None


def span_cleared(clr, a, b):
    """True if [a, b] lies inside one cleared span of the clearance entry."""
    if bad_span(a, b):
        return False
    spans = clr.get("cleared_spans")
    if spans == "all":
        return True
    return any(bad_span(s0, s1) is None and float(s0) <= a and b <= float(s1) for s0, s1 in (spans or []))


def decode(path):
    import aud  # only available inside Blender
    snd = aud.Sound.file(path).rechannel(1).resample(FS, True)
    x = np.asarray(snd.data(), dtype=np.float64)[:, 0]
    return x


def box(x, n):
    """Centred moving average of n samples (zero phase)."""
    n = max(1, int(n))
    c = np.concatenate(([0.0], np.cumsum(x)))
    y = (c[n:] - c[:-n]) / n
    pad_l = (n - 1) // 2
    return np.concatenate((np.full(pad_l, y[0]), y, np.full(len(x) - len(y) - pad_l, y[-1])))


def lowpass(x, fc):
    """Zero-phase triangular low-pass: two centred boxes of length about 0.44 FS / fc each."""
    n = 0.443 * FS / fc
    return box(box(x, n), n)


def envelope(x):
    return lowpass(np.abs(x), 800.0)


ORDERS_INT = (1.0, 2.0, 3.0)                         # x firing frequency: orders 3, 6, 9 (the firing family)
ORDERS_HALF = (0.5, 1.5, 2.5)                        # orders 1.5, 4.5, 7.5: lit by the RB26's alternating banks
HALF_W = 0.3                                         # weight of the half family in the score
ORDERS_OFF_Q = (0.25, 0.75, 1.25, 1.75)              # would be lit if the candidate were order 6 (octave up)
ORDERS_OFF_T = (1 / 6, 1 / 3, 2 / 3, 5 / 6)          # orders 0.5, 1, 2, 2.5: weak on an even-firing six


def order_scores(x, hop_s=0.05, win_s=0.25, rpm_lo=550.0, rpm_hi=9500.0):
    """Per-frame order-pattern score of every rpm candidate. Returns (t, candidate rpm, scores [frame, candidate]).
    Used by rpm_track and by render_samples' read-back check.

    Firing-frequency (order 3) track of a six-cylinder recording. Returns (t, rpm, conf).

    Each frame: magnitude spectrum in dB (Hann window, 4x zero-padded). For a candidate firing frequency F,
    score = (mean dB at F*ORDERS_INT + HALF_W * mean dB at F*ORDERS_HALF) / (1 + HALF_W)
            - (mean dB at F*ORDERS_OFF_Q + 0.5 * mean dB at F*ORDERS_OFF_T) / 1.5,
    each position taking the maximum within +-1.5 %. On the RB26 the two exhaust banks alternate firings
    (1F 5R 3F 6R 2F 4R), so order 1.5 is strong and the single strongest line is sometimes order 1.5,
    sometimes order 3; the pattern test separates them because a candidate at twice the true firing
    frequency puts the strong half-order lines in its quarter positions (ORDERS_OFF_Q).
    Limitation: on an engine whose half orders are as weak as the noise, F and 2F fit equally and the
    track can read twice the true rpm; the RB26 recordings are checked for this (idle and limiter). A Viterbi pass over the frames then picks the smoothest high-score path
    (cost 25 dB per unit of |ln ratio| between frames, so an octave jump costs about 17 dB).
    conf = score of the chosen candidate, in dB (higher is clearer)."""
    N, hop = int(win_s * FS), int(hop_s * FS)
    w = np.hanning(N)
    nfft = 4 * N
    df = FS / nfft
    step = 0.005                                            # log-frequency grid, 0.5 %
    lg = np.arange(np.log(5.0), np.log(1500.0), step)
    g = np.exp(lg)
    edges = np.sqrt(g[:-1] * g[1:])
    eidx = np.clip(np.round(edges / df).astype(int), 0, nfft // 2)
    nidx = np.clip(np.round(g / df).astype(int), 0, nfft // 2)
    starts = np.maximum.accumulate(np.concatenate(([nidx[0]], eidx)))   # non-decreasing cell starts
    half = int(round(np.log(1.015) / step))                 # +-1.5 % window
    c_lo = int(np.ceil((np.log(rpm_lo / 20.0) - lg[0]) / step))
    c_hi = int(np.floor((np.log(rpm_hi / 20.0) - lg[0]) / step))
    ci = np.arange(c_lo, c_hi + 1)
    cand = g[ci]

    def sh(orders):
        return np.array([int(round(np.log(o) / step)) for o in orders])

    s_i, s_h, s_q, s_t = sh(ORDERS_INT), sh(ORDERS_HALF), sh(ORDERS_OFF_Q), sh(ORDERS_OFF_T)
    ts, scores = [], []
    for s in range(0, len(x) - N, hop):
        A = np.abs(np.fft.rfft(x[s:s + N] * w, nfft))
        Adb = 20 * np.log10(A + 1e-9)
        L = np.maximum.reduceat(Adb, starts)                # max over each log cell (single bin if the cell is empty)
        L[-1] = Adb[nidx[-1]]
        P = L.copy()
        for k in range(1, half + 1):                        # sliding max over +-1.5 %
            P[k:] = np.maximum(P[k:], L[:-k])
            P[:-k] = np.maximum(P[:-k], L[k:])
        def mean_at(shifts):
            idx = np.clip(ci[:, None] + shifts[None, :], 0, len(P) - 1)
            return P[idx].mean(1)
        sc = (mean_at(s_i) + HALF_W * mean_at(s_h)) / (1 + HALF_W) - (mean_at(s_q) + 0.5 * mean_at(s_t)) / 1.5
        ts.append((s + N / 2) / FS)
        scores.append(sc)
    return np.array(ts), cand * 20.0, np.array(scores)


def rpm_track(x, hop_s=0.05, win_s=0.25, rpm_lo=550.0, rpm_hi=9500.0):
    """Order-pattern scores (order_scores) plus a Viterbi path; see order_scores for the score."""
    ts, cand_rpm, S = order_scores(x, hop_s, win_s, rpm_lo, rpm_hi)
    cand = cand_rpm / 20.0
    if len(S) == 0:
        return np.array([]), np.array([]), np.array([])
    lc = np.log(cand)
    trans = 25.0 * np.abs(lc[:, None] - lc[None, :])       # [from, to]
    cost = -S[0].copy()
    back = np.zeros(S.shape, dtype=np.int32)
    for k in range(1, len(S)):
        tot = cost[:, None] + trans
        back[k] = np.argmin(tot, axis=0)
        cost = tot[back[k], np.arange(len(cand))] - S[k]
    path = np.zeros(len(S), dtype=np.int32)
    path[-1] = int(np.argmin(cost))
    for k in range(len(S) - 1, 0, -1):
        path[k - 1] = back[k, path[k]]
    rpm = cand[path] * 20.0
    conf = S[np.arange(len(S)), path]
    return np.array(ts), rpm, conf


def firing_phase(env, t, rpm, conf, lo, hi):
    """Phase of the firing-frequency component of the envelope over samples lo..hi.

    The autocorrelation rpm track gives a reference phase psi(n) = 2 pi sum(f)/FS with f = rpm/20.
    The envelope (slow trend removed) is demodulated by exp(-i psi) and low-passed over about six
    firing periods; phi = psi + unwrap(arg(z)) is the measured firing phase, and 2 pi of phi is one
    firing (120 crank degrees). Also returns the strength |z| / rms(e), about 0.7 for a pure tone."""
    good = np.isfinite(rpm) & (conf > CONF_MIN)
    if good.sum() < 2:
        return None
    n = np.arange(lo, hi)
    f = np.interp(n / FS, t[good], rpm[good]) / 20.0
    e = env[lo:hi] - lowpass(env[lo:hi], 20.0)
    psi = 2 * np.pi * np.cumsum(f) / FS
    z = e * np.exp(-1j * psi)
    L = 6.0 * FS / float(np.median(f))
    zl = box(box(z.real, L), L) + 1j * box(box(z.imag, L), L)
    phi = psi + np.unwrap(np.angle(zl))
    strength = np.abs(zl) / (np.sqrt(box(e * e, L)) + 1e-12)
    return n, phi, strength


AUTO_SLOPE = 300.0     # rpm/s
AUTO_IDLE = 1500.0     # rpm


def auto_load(t, rpm, conf, t0, t1, n):
    """Load group for a grain when the segment says "auto" (a heuristic, reported as such): rpm rising
    faster than AUTO_SLOPE over the grain +- 0.2 s -> "on" (throttle open, accelerating); falling faster
    -> "off" (overrun or lift); steady -> "off" below AUTO_IDLE (idle), "on" above (cruise)."""
    m = (t >= t0 - 0.2) & (t <= t1 + 0.2) & (conf > CONF_MIN)
    if m.sum() >= 3:
        slope = np.polyfit(t[m], rpm[m], 1)[0]
        if slope > AUTO_SLOPE:
            return "on"
        if slope < -AUTO_SLOPE:
            return "off"
    return "off" if n < AUTO_IDLE else "on"


def cut_grains(x, env, t, rpm, conf, seg):
    """Grains of six firings (720 deg) between successive phase zero crossings of the firing
    fundamental. Accept a grain if every one of its six firing intervals is within MAX_DEV_DEG of
    their mean (steady speed inside the grain) and the firing component is clear (strength >= 0.2)."""
    a, b = int(seg["start_s"] * FS), int(seg["end_s"] * FS)
    m = int(0.1 * FS)
    lo, hi = max(0, a - m), min(len(env), b + m)
    res = firing_phase(env, t, rpm, conf, lo, hi)
    if res is None:
        return [], 0
    n, phi, strength = res
    phi = np.maximum.accumulate(phi)
    k = np.arange(np.ceil(phi[0] / (2 * np.pi)), np.floor(phi[-1] / (2 * np.pi)) + 1)
    ons = np.interp(2 * np.pi * k, phi, n.astype(float))
    st = np.interp(ons, n.astype(float), strength)
    keep = (ons >= a + PAD) & (ons <= b - PAD)
    ons, st = ons[keep], st[keep]
    grains, tried, i = [], 0, 0
    while i + CYL < len(ons):
        o = ons[i:i + CYL + 1]
        tried += 1
        iv = np.diff(o)
        dev = (iv / iv.mean() - 1.0) * 120.0
        if np.max(np.abs(dev)) <= MAX_DEV_DEG and np.min(st[i:i + CYL + 1]) >= 0.2:
            g = {"onsets": list(o), "rpm": 20.0 / (iv.mean() / FS), "dev_max_deg": float(np.max(np.abs(dev)))}
            g["load"] = seg["load"] if seg["load"] != "auto" else auto_load(t, rpm, conf, o[0] / FS, o[-1] / FS, g["rpm"])
            grains.append(g)
            i += CYL
        else:
            i += 1
    return grains, tried


def assign_bins(grains, centres):
    out = {}
    for g in grains:
        j = int(np.argmin([abs(np.log(g["rpm"] / c)) for c in centres]))
        if abs(g["rpm"] / centres[j] - 1.0) <= BIN_TOL:
            out.setdefault(j, []).append(g)
    return out


def write_wav(path, x):
    import wave
    y = np.clip(np.round(x * 32767.0), -32768, 32767).astype("<i2")
    with wave.open(path, "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(FS)
        w.writeframes(y.tobytes())


def main(argv):
    survey = "--survey" in argv
    args = [a for a in argv if not a.startswith("--")]
    def opt(name, default):
        return argv[argv.index(name) + 1] if name in argv else default
    args = [a for i, a in enumerate(argv) if not a.startswith("--") and (i == 0 or argv[i - 1] not in ("--sources", "--clearances"))]
    src_dir, out_dir = args[0], (args[1] if len(args) > 1 else None)
    with open(opt("--sources", os.path.join(src_dir, "sources.json")), encoding="utf-8") as f:
        sources = json.load(f)["sources"]
    clr_path = opt("--clearances", TRACKED_CLEARANCES)
    clr_rec, clr_why = clearance_list_check(clr_path, "--test" in argv)
    if clr_why:
        print(f"REFUSED {clr_why}")
        return 4
    clearances = load_clearances(clr_path)
    log = []

    def say(s):
        print(s); log.append(s)

    say(f"clearance list {clr_rec['file']} sha256 {clr_rec['sha256']} ({'tracked' if clr_rec['tracked'] else 'NOT the tracked list: --test run'})")

    centres = bins()
    say(f"bins ({len(centres)}): " + ", ".join(f"{c:.0f}" for c in centres))
    usable = []
    for s in sources:
        p = os.path.join(src_dir, s.get("file", ""))
        why = licence_gate(s, p, clearances)
        if why:
            say(f"REFUSED {s.get('id')} {s.get('file')}: {why}")
        else:
            usable.append((s, p))
    if survey:
        for s, p in usable:
            x = decode(p)
            t, r, c = rpm_track(x)
            say(f"SURVEY {s['id']} {len(x) / FS:.1f} s")
            for i in range(0, len(t), 10):
                lvl = 20 * np.log10(np.sqrt(np.mean(x[int(t[i] * FS) - 2400:int(t[i] * FS) + 2400] ** 2)) + 1e-12)
                say(f"  t {t[i]:7.2f} s  rpm {r[i]:7.0f}  score {c[i]:5.1f} dB  level {lvl:6.1f} dBFS")
        return 0
    if out_dir is None:
        say("no output folder given"); return 2
    os.makedirs(out_dir, exist_ok=True)
    index = {"fs": FS, "bins_rpm": centres, "bin_tol": BIN_TOL, "max_dev_deg": MAX_DEV_DEG,
             "grains": [], "oneshots": [], "sources": [], "clearance_list": clr_rec}
    pools = {}
    for s, p in usable:
        x = decode(p)
        env = envelope(x)
        t, r, c = rpm_track(x)
        index["sources"].append({k: s[k] for k in ("id", "file", "url", "author", "licence", "sha256")})
        clr = clearances[s["id"]]
        for seg in s.get("segments", []):
            bad = bad_span(seg.get("start_s"), seg.get("end_s"))
            if bad:
                say(f"REFUSED {s['id']} segment {seg.get('start_s')}-{seg.get('end_s')}: {bad}")
                continue
            if not span_cleared(clr, seg["start_s"], seg["end_s"]):
                say(f"REFUSED {s['id']} segment {seg['start_s']:.2f}-{seg['end_s']:.2f} s: outside the cleared spans {clr.get('cleared_spans')}")
                continue
            gs, tried = cut_grains(x, env, t, r, c, seg)
            say(f"{s['id']} {seg['start_s']:.2f}-{seg['end_s']:.2f} s {seg['load']}: "
                f"{len(gs)} grains accepted of {tried} tried")
            for g in gs:
                g.update(src=s, x=x)
            for load in ("on", "off"):
                for j, lst in assign_bins([g for g in gs if g["load"] == load], centres).items():
                    pools.setdefault((load, j), []).extend(lst)
            if seg["load"] == "auto":
                say(f"  auto load: {sum(g['load'] == 'on' for g in gs)} on, {sum(g['load'] == 'off' for g in gs)} off")
        for o in s.get("oneshots", []):
            bad = bad_span(o.get("start_s"), o.get("end_s"))
            if bad:
                say(f"REFUSED {s['id']} one-shot {o.get('name')} {o.get('start_s')}-{o.get('end_s')}: {bad}")
                continue
            if not span_cleared(clr, o["start_s"], o["end_s"]):
                say(f"REFUSED {s['id']} one-shot {o['name']} {o['start_s']:.3f}-{o['end_s']:.3f} s: outside the cleared spans {clr.get('cleared_spans')}")
                continue
            a, b = int(o["start_s"] * FS), int(o["end_s"] * FS)
            y = x[a:b].copy()
            if o.get("highpass_hz"):                  # zero-phase FFT high-pass with a 1-octave cosine skirt
                Y = np.fft.rfft(y)
                f = np.fft.rfftfreq(len(y), 1 / FS)
                fc = float(o["highpass_hz"])
                g = np.clip(np.log2(np.maximum(f, 1e-9) / (fc / 2)), 0, 1)
                y = np.fft.irfft(Y * (0.5 - 0.5 * np.cos(np.pi * g)), len(y))
            if o.get("loop"):                          # seamless loop: crossfade the last 20 % into the start
                L = len(y) // 5
                ramp = np.sin(0.5 * np.pi * np.linspace(0, 1, L)) ** 2
                y = np.concatenate((y[:L] * ramp + y[-L:] * (1 - ramp), y[L:-L]))
            else:
                fade = min(int(0.003 * FS), len(y) // 2)
                y[:fade] *= np.linspace(0, 1, fade); y[-fade:] *= np.linspace(1, 0, fade)
            pk = np.max(np.abs(y)) or 1.0
            y *= PEAK_TARGET / pk
            name = f"oneshot_{o['name']}.wav"
            write_wav(os.path.join(out_dir, name), y)
            index["oneshots"].append({"name": o["name"], "wav": name, "source": s["id"],
                                      "start_s": o["start_s"], "end_s": o["end_s"], "gain": float(PEAK_TARGET / pk),
                                      "highpass_hz": o.get("highpass_hz"), "loop": bool(o.get("loop"))})
            say(f"oneshot {o['name']} from {s['id']}: {len(y) / FS:.3f} s")
    worst_ratio = 0.0
    for (load, j), lst in sorted(pools.items()):
        lst.sort(key=lambda g: g["dev_max_deg"])
        pick = lst[:PER_BIN]
        name = f"grains_{load}_{centres[j]:.0f}.wav"
        buf, pos = [], 0
        for g in pick:
            ons = g["onsets"]
            g0 = int(np.floor(ons[0])) - PAD
            g1 = int(np.ceil(ons[-1])) + PAD
            y = g["x"][g0:g1].copy()
            core = y[PAD:-PAD]
            gain = RMS_TARGET / (np.sqrt(np.mean(core ** 2)) or 1.0)
            y *= gain
            index["grains"].append({
                "wav": name, "start": pos, "length": len(y), "load": load, "bin_rpm": centres[j],
                "rpm": g["rpm"], "dev_max_deg": g["dev_max_deg"],
                "slice_onsets": [float(o - g0) + pos for o in ons], "gain": float(gain),
                "source": g["src"]["id"], "source_start_s": g0 / FS})
            worst_ratio = max(worst_ratio, abs(g["rpm"] / centres[j] - 1.0))
            buf.append(y); pos += len(y)
        write_wav(os.path.join(out_dir, name), np.concatenate(buf))
        say(f"{name}: {len(pick)} grains (of {len(lst)}), rpm {min(g['rpm'] for g in pick):.0f}-"
            f"{max(g['rpm'] for g in pick):.0f}, dev max {max(g['dev_max_deg'] for g in pick):.2f} deg")
    for load in ("on", "off"):
        have = [j for (l, j) in pools if l == load]
        miss = [f"{c:.0f}" for j, c in enumerate(centres) if j not in have]
        say(f"bins without grains ({load} load): {', '.join(miss) if miss else 'none'}")
    say(f"largest grain offset from its bin centre: {100 * worst_ratio:.2f} % (limit {100 * BIN_TOL:.0f} %)")
    with open(os.path.join(out_dir, "grains.json"), "w", encoding="utf-8", newline="\n") as f:
        json.dump(index, f, indent=1)
        f.write("\n")
    with open(os.path.join(out_dir, "checks.txt"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(log) + "\n")
    return 0


if __name__ == "__main__":
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    rc = main(argv)
    sys.stdout.flush()
    os._exit(rc)
