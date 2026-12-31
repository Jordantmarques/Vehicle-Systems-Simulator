"""ENG-001-D8: synthetic test of prepare_grains.py (no recordings needed).

  blender -b --factory-startup --python design/sound/src/test_prepare_grains.py -- <empty_test_dir>

Writes a 42 s synthetic six-cylinder signal with known firing onsets (WAV and Opus), a sources.json
and a clearance list with entries, segments and one-shots that must be refused (R21 M1 probes
included), runs prepare_grains.main on it, and checks the output against the known onsets. Prints PASS/FAIL per check; exit code 0 only if all pass.
"""
import hashlib
import json
import os
import sys

import numpy as np

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import prepare_grains as pg  # noqa: E402

FS = pg.FS
# (start s, end s, rpm start, rpm end, onset jitter sigma deg, load)
# Steady speeds sit 0.5 % above bin centres 0, 5, 10, 15 and the top bin, so each must land in that bin.
_B = pg.bins()
STEADY_BINS = [0, 5, 10, 15, len(_B) - 1]
_R = [_B[i] * (1.005 if i < len(_B) - 1 else 0.995) for i in STEADY_BINS]
PLAN = [(0, 6, _R[0], _R[0], 0.0, "off"), (6, 12, _R[1], _R[1], 0.0, "off"), (12, 18, _R[2], _R[2], 0.0, "on"),
        (18, 24, _R[3], _R[3], 0.0, "on"), (24, 30, _R[4], _R[4], 0.0, "on"), (30, 36, _R[2], _R[2], 4.0, "on"),
        (36, 42, 2000, 6000, 0.0, "on")]


def synth(rng):
    n = int(PLAN[-1][1] * FS)
    x = rng.normal(0, 10 ** (-35 / 20), n)
    onsets, k, t = [], 0, 0.0
    amp = 1.0 + 0.10 * rng.uniform(-1, 1, 6)
    BANK_OF = {0: 1.0, 1: 0.75}                       # firing slots alternate front/rear bank (RB26: 1F 5R 3F 6R 2F 4R)
    while t < PLAN[-1][1] - 0.05:
        seg = next(p for p in PLAN if p[0] <= t < p[1])
        a, b, r0, r1, sig, _ = seg
        rpm = r0 + (r1 - r0) * (t - a) / (b - a)
        T = 20.0 / rpm
        j = rng.normal(0, sig) / 120.0 * T if sig else 0.0
        onsets.append({"t": t + j, "cyl": k % 6, "rpm": rpm, "jitter": sig > 0, "sweep": r0 != r1})
        t += T
        k += 1
    for o in onsets:
        i0 = int(round(o["t"] * FS))
        T = 20.0 / o["rpm"]
        L = int(min(0.9 * T, 0.05) * FS)
        tt = np.arange(L) / FS
        bank = o["cyl"] % 2                           # slot parity = bank
        burst = (1 - np.exp(-tt / 0.00015)) * np.exp(-tt / ((0.25 + 0.08 * bank) * T)) * BANK_OF[bank]
        car = 0.6 * np.sin(2 * np.pi * 150 * tt) + 0.4 * rng.normal(0, 1, L)
        seg = slice(i0, min(n, i0 + L))
        x[seg] += 0.3 * amp[o["cyl"]] * (burst * car)[: seg.stop - seg.start]
    return x, onsets


def sha(p):
    return hashlib.sha256(open(p, "rb").read()).hexdigest()


def main(argv):
    d = argv[0]
    if os.listdir(d) if os.path.isdir(d) else False:
        print("test dir must be empty"); return 2
    os.makedirs(d, exist_ok=True)
    rng = np.random.default_rng(20261230)
    x, onsets = synth(rng)
    wav = os.path.join(d, "synth.wav")
    pg.write_wav(wav, x)
    import aud
    opus = os.path.join(d, "synth.opus")
    aud.Sound.file(wav).write(opus, rate=FS, channels=aud.CHANNELS_MONO, format=aud.FORMAT_FLOAT32,
                              container=aud.CONTAINER_OGG, codec=aud.CODEC_OPUS, bitrate=128000)
    with open(os.path.join(d, "truth.json"), "w", newline="\n") as f:
        json.dump(onsets, f)
    segs = [{"start_s": a + 0.5, "end_s": b - 0.5, "load": ld} for (a, b, _, _, _, ld) in PLAN]
    base = {"url": "synthetic", "author": "test", "segments": segs}
    sources = [
        dict(base, id="A1", file="synth.wav", licence="CC BY 3.0", sha256=sha(wav), user_confirmed_cc_by=True,
             segments=segs + [{"start_s": 30.0, "end_s": 2.0, "load": "on"}],
             oneshots=[{"name": "test", "start_s": 1.0, "end_s": 1.5}, {"name": "out", "start_s": 38.0, "end_s": 38.5},
                       {"name": "rev", "start_s": 20.0, "end_s": 2.0}]),
        dict(base, id="A2", file="synth.opus", licence="CC BY 3.0", sha256=sha(opus), user_confirmed_cc_by=True),
        dict(base, id="A3", file="synth.wav", licence="CC BY 3.0", sha256=sha(wav), user_confirmed_cc_by=False),
        dict(base, id="A4", file="synth.wav", licence="CC BY 3.0", sha256=sha(wav), user_confirmed_cc_by=True),
        dict(base, id="Y1", file="synth.wav", licence="CC BY 3.0", sha256=sha(wav), url="https://www.youtube.com/watch?v=test"),
        dict(base, id="B8", file="synth.wav", licence="CC BY-NC 4.0", sha256=sha(wav)),
        dict(base, id="B9", file="synth.wav", licence="CC0", sha256="0" * 64),
    ]
    with open(os.path.join(d, "sources.json"), "w", newline="\n") as f:
        json.dump({"sources": sources}, f, indent=1)
    # the tracked-list stand-in: A1 cleared only on 0-36 s (so its 36.5-41.5 s segment and the 38 s one-shot
    # must be refused); A4 is not listed; Y1 is listed but has no user confirmation
    yt = dict(licence="CC BY 3.0", youtube_origin=True, user_confirmed_cc_by=True, decisions=["test"])
    clr = [dict(yt, id="A1", sha256=sha(wav), cleared_spans=[[0.0, 36.0]]),
           dict(yt, id="A2", sha256=sha(opus), cleared_spans="all"),
           dict(yt, id="A3", sha256=sha(wav), cleared_spans="all"),
           dict(id="Y1", sha256=sha(wav), licence="CC BY 3.0", youtube_origin=False, decisions=["test"], cleared_spans="all"),
           dict(id="B9", sha256="0" * 64, licence="CC0", youtube_origin=False, cleared_spans="all")]
    clr_path = os.path.join(d, "clearances.json")
    with open(clr_path, "w", newline="\n") as f:
        json.dump({"sources": clr}, f, indent=1)
    out = os.path.join(d, "out")
    rc_untracked = pg.main([d, os.path.join(d, "out_untracked"), "--clearances", clr_path])
    pg.main([d, out, "--clearances", clr_path, "--test"])
    idx = json.load(open(os.path.join(out, "grains.json")))
    log = open(os.path.join(out, "checks.txt")).read()
    ok = True

    def check(name, cond, detail=""):
        nonlocal ok
        ok &= bool(cond)
        print(f"{'PASS' if cond else 'FAIL'} {name} {detail}")

    check("R25 L1: an untracked clearance list is refused without --test", rc_untracked == 4 and not os.path.exists(os.path.join(d, "out_untracked")))
    check("R25 L1: the clearance list name and sha256 are recorded", idx.get("clearance_list", {}).get("sha256") == sha(clr_path)
          and f"clearance list clearances.json sha256 {sha(clr_path)}" in log)
    check("R25 L2: a reversed segment is refused", "REFUSED A1 segment 30.0-2.0: span start 30 s is not before its end 2 s" in log)
    check("R25 L2: a reversed one-shot is refused", "REFUSED A1 one-shot rev" in log and not any(o["name"] == "rev" for o in idx["oneshots"]))
    check("refuse unconfirmed A-source", "REFUSED A3" in log and "user_confirmed_cc_by" in log)
    check("refuse NC licence", "REFUSED B8" in log)
    check("refuse sha256 mismatch", "REFUSED B9" in log and "sha256 mismatch" in log)
    check("M1 probe: refuse a confirmed A-source not in the clearance list", "REFUSED A4" in log and "not in the tracked clearance list" in log)
    check("M1 probe: refuse a YouTube-url source without user confirmation", "REFUSED Y1" in log)
    check("M1 probe: refuse a segment outside the cleared span", "REFUSED A1 segment 36.50-41.50" in log)
    check("M1 probe: refuse a one-shot outside the cleared span", "REFUSED A1 one-shot out" in log
          and not any(o["name"] == "out" for o in idx["oneshots"]))
    a1_last = max((g["source_start_s"] + g["length"] / FS for g in idx["grains"] if g["source"] == "A1"), default=0.0)
    check("no A1 grain beyond its cleared span (36 s)", a1_last <= 36.0, f"(latest A1 grain end {a1_last:.3f} s)")
    used = {s["id"] for s in idx["sources"]}
    check("only A1, A2 used", used == {"A1", "A2"}, str(sorted(used)))
    tt = np.array([o["t"] for o in onsets])
    jit = np.array([o["jitter"] for o in onsets])
    swp = np.array([o["sweep"] for o in onsets])
    worst_sp, worst_rpm, n_jit, per_src = {}, {}, 0, {"A1": 0, "A2": 0}
    for g in idx["grains"]:
        src_t = [g["source_start_s"] + (s - g["start"]) / FS for s in g["slice_onsets"]]
        near = [int(np.argmin(np.abs(tt - s))) for s in src_t]
        err = np.array(src_t) - tt[near]
        sp = (err - err.mean())                 # spacing error: what the phase lock depends on
        T = 20.0 / g["rpm"]
        sp_deg = np.max(np.abs(sp)) / T * 120.0
        true_rpm = 20.0 / np.mean(np.diff(tt[near]))
        if jit[near].any():
            n_jit += 1
        if swp[near].any() or jit[near].any():   # accuracy is measured on steady, unjittered segments only
            continue
        src = g["source"]
        per_src[src] += 1
        worst_sp[src] = max(worst_sp.get(src, 0), sp_deg)
        worst_rpm[src] = max(worst_rpm.get(src, 0), abs(g["rpm"] / true_rpm - 1) * 100)
        check_one = len(set(near)) == 7
        if not check_one:
            check(f"grain onsets map to 7 distinct true onsets ({src}, {g['bin_rpm']:.0f})", False)
    for src in ("A1", "A2"):
        check(f"{src} grains selected", per_src[src] >= 8, f"({per_src[src]} selected outside the sweep)")
        check(f"{src} onset spacing error <= 1.5 deg (half the 3 deg reject limit)", worst_sp.get(src, 99) <= 1.5, f"(worst {worst_sp.get(src, 0):.3f} deg)")
        check(f"{src} rpm error <= 0.4 % (drift <= 2.9 deg over 720 deg)", worst_rpm.get(src, 99) <= 0.4, f"(worst {worst_rpm.get(src, 0):.4f} %)")
    print(f"INFO jittered segment (sigma 4 deg per pulse): {n_jit} selected grains contain jittered onsets; the phase track averages over six firings, so per-pulse jitter below that is not rejected")
    bins_hit = sorted({round(g["bin_rpm"]) for g in idx["grains"]})
    want = {round(_B[i]) for i in STEADY_BINS}
    check("each steady speed lands in its bin", want.issubset(set(bins_hit)), f"(want {sorted(want)}, got {bins_hit})")
    ratio = max(abs(g["rpm"] / g["bin_rpm"] - 1) for g in idx["grains"])
    check("no grain beyond +-2 % of its bin", ratio <= pg.BIN_TOL + 1e-12, f"({100 * ratio:.3f} %)")
    check("oneshot written", any(o["name"] == "test" for o in idx["oneshots"]))
    print("ALL PASS" if ok else "SOME FAILED")
    return 0 if ok else 1


if __name__ == "__main__":
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    rc = main(argv)
    sys.stdout.flush()
    os._exit(rc)
