"""ENG-001-D8: cut short listening-check clips from a recording (vehicle_engineer).

  blender -b --factory-startup --python design/sound/src/check_clips.py -- <audio file> <out_dir> <prefix> <t0-t1> [<t0-t1> ...]
          [--sources <sources.json>] [--clearances <clearances.json>] [--test]

Licence gate first (R21 M2): the file must be listed in sources.json (default: the one next to the audio
file) and pass prepare_grains.licence_gate against the tracked clearance list (default: clearances.json
next to this script): allowed licence, matching sha256, user confirmation for YouTube-origin CC BY.
Spans need not be cleared yet: these clips are what the user listens to in order to clear spans.
The clips are not deliverables: <out_dir> must be the git-ignored design/sound/check/ (or a folder in it) or lie
outside the repository; any other folder in the repository is refused (R25 L3). A clearance list that differs
from the tracked one is refused unless --test is given (R25 L1).

Writes <prefix>_<n>_<t0>-<t1>s.wav (48 kHz, 16-bit, mono, 10 ms fades) with ONE common gain for all clips
(loudest clip peak at -1 dBFS), so their relative levels are kept, and prints the rpm range the
prepare_grains order tracker reads in each clip.
"""
import os
import sys

import numpy as np

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import prepare_grains as pg  # noqa: E402

import json  # noqa: E402

argv_all = sys.argv[sys.argv.index("--") + 1:]
opts = {argv_all[i]: argv_all[i + 1] for i in range(len(argv_all) - 1) if argv_all[i] in ("--sources", "--clearances")}
argv = [a for i, a in enumerate(argv_all) if not a.startswith("--") and (i == 0 or argv_all[i - 1] not in opts)]
src, out, prefix = argv[0], argv[1], argv[2]
spans = [tuple(float(v) for v in a.split("-")) for a in argv[3:]]
for a, b in spans:
    if pg.bad_span(a, b):
        print(f"REFUSED span {a:g}-{b:g}: {pg.bad_span(a, b)}")
        sys.stdout.flush()
        os._exit(3)
with open(opts.get("--sources", os.path.join(os.path.dirname(os.path.abspath(src)), "sources.json")), encoding="utf-8") as f:
    entry = next((s for s in json.load(f)["sources"] if s.get("file") == os.path.basename(src)), None)
REPO = os.path.normcase(os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..")))
CHECK = os.path.join(REPO, os.path.normcase(os.path.join("design", "sound", "check")))
o_abs = os.path.normcase(os.path.realpath(os.path.abspath(out)))
if not os.path.isdir(o_abs):
    print("REFUSED out_dir: the folder does not exist (create it first)")
    sys.stdout.flush()
    os._exit(3)
if os.path.splitdrive(o_abs)[0] != os.path.splitdrive(REPO)[0]:
    print("REFUSED out_dir: on another drive than the repository; use design/sound/check/ or a folder on the same drive")
    sys.stdout.flush()
    os._exit(3)


def inside(p, root):
    return os.path.commonpath([p, root]) == root
if inside(o_abs, REPO) and not inside(o_abs, CHECK):
    print("REFUSED out_dir: inside the repository but not under design/sound/check/ (R25 L3)")
    sys.stdout.flush()
    os._exit(3)
clr_path = opts.get("--clearances", pg.TRACKED_CLEARANCES)
clr_rec, clr_why = pg.clearance_list_check(clr_path, "--test" in argv_all)
if clr_why:
    print(f"REFUSED {clr_why}")
    sys.stdout.flush()
    os._exit(3)
print(f"clearance list {clr_rec['file']} sha256 {clr_rec['sha256']}")
clr = pg.load_clearances(clr_path)
why = "not listed in sources.json" if entry is None else pg.licence_gate(entry, src, clr)
if why:
    print(f"REFUSED {os.path.basename(src)}: {why}")
    sys.stdout.flush()
    os._exit(3)
x = pg.decode(src)
FS = pg.FS
clips = []
for a, b in spans:
    y = x[int(a * FS):int(b * FS)].copy()
    n = int(0.01 * FS)
    y[:n] *= np.linspace(0, 1, n)
    y[-n:] *= np.linspace(1, 0, n)
    clips.append(y)
g = 10 ** (-1 / 20) / max(float(np.max(np.abs(c))) for c in clips)
for i, ((a, b), y) in enumerate(zip(spans, clips), 1):
    name = f"{prefix}_{i}_{a:.1f}-{b:.1f}s.wav"
    pg.write_wav(os.path.join(out, name), y * g)
    t, r, c = pg.rpm_track(y)
    ok = c > pg.CONF_MIN
    rr = r[ok]
    print(f"{name}: {len(y) / FS:.1f} s, order-tracker rpm {np.min(rr):.0f}-{np.max(rr):.0f} (median {np.median(rr):.0f}, {ok.mean() * 100:.0f} % of frames clear)" if ok.any() else f"{name}: no clear rpm")
print(f"common gain {20 * np.log10(g):+.1f} dB")
sys.stdout.flush()
os._exit(0)
