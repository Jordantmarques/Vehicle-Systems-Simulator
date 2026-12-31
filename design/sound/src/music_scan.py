"""ENG-001-D8: find spans of a recording with no detectable music (vehicle_engineer).

  blender -b --factory-startup --python design/sound/src/music_scan.py -- <audio file> [max_note_peaks_per_s]

Music shows as tonal peaks that stay fixed in pitch (within 10 cents for at least 0.3 s) and sit near
equal-tempered notes (A4 = 440 Hz). Engine orders move with rpm and fall anywhere relative to the note
grid, so for engine-only sound about 30 % of stable peaks land within +-15 cents of a note by chance.
Per 1 s window the script counts stable peaks and the share near a note; a second is "clean" when it
has at most `max_note_peaks_per_s` (default 2) stable note-locked peaks. Clean seconds are merged into
spans of at least 2 s and trimmed by 0.5 s at each end. Calibrated on A1 at t >= 195 s, which the user
heard as music: there 99-100 % of stable peaks are note-locked.

Limits: music masked by a loud engine is not detected, voices and wind are not detected at all; the
user listening check (design/sound/check/) is the gate for every kept span.
"""
import os
import sys

import numpy as np

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import prepare_grains as pg  # noqa: E402

FS = pg.FS


def scan(x, max_note_peaks=2.0):
    N, hop = int(0.2 * FS), int(0.05 * FS)
    nfft = 4 * N
    w = np.hanning(N)
    f = np.fft.rfftfreq(nfft, 1 / FS)
    band = (f > 30) & (f < 2000)
    fb = f[band]
    frames = []
    for s in range(0, len(x) - N, hop):
        A = 20 * np.log10(np.abs(np.fft.rfft(x[s:s + N] * w, nfft))[band] + 1e-12)
        idx = np.arange(0, len(A), 20)
        med = np.interp(np.arange(len(A)), idx, [np.median(A[max(0, i - 60):i + 61]) for i in idx])
        frames.append([fb[i] for i in range(1, len(A) - 1) if A[i] > A[i - 1] and A[i] >= A[i + 1] and A[i] - med[i] > 15])
    T = len(frames)
    stable = [[] for _ in range(T)]
    for k in range(T - 5):
        for fq in frames[k]:
            if all(any(abs(1200 * np.log2(g / fq)) < 10 for g in frames[k + j]) for j in range(1, 6)):
                stable[k].append(fq)
    win = int(1.0 / 0.05)
    rows = []
    for k0 in range(0, T - win, win):
        devs = [100 * (12 * np.log2(fq / 440.0) - round(12 * np.log2(fq / 440.0))) for k in range(k0, k0 + win) for fq in stable[k]]
        n = len(devs)
        share = float(np.mean(np.abs(devs) < 15)) if n else 0.0
        rows.append((k0 * 0.05, n, share, n * share <= max_note_peaks))
    spans, s0 = [], None
    for t, _, _, clean in rows + [(rows[-1][0] + 1.0, 0, 0.0, False)]:
        if clean and s0 is None:
            s0 = t
        if not clean and s0 is not None:
            spans.append((s0, t))
            s0 = None
    keep = [(a + 0.5, b - 0.5) for a, b in spans if b - a >= 2.0]
    return rows, keep


if __name__ == "__main__":
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
    x = pg.decode(argv[0])
    rows, keep = scan(x, float(argv[1]) if len(argv) > 1 else 2.0)
    for t, n, share, clean in rows:
        print(f"{t:7.1f} s  stable peaks {n:4d}  near a note {share:5.2f}  {'clean' if clean else 'music?'}")
    print("clean spans:", ", ".join(f"{a:.1f}-{b:.1f} s" for a, b in keep), f"(total {sum(b - a for a, b in keep):.1f} s)")
    sys.stdout.flush()
    os._exit(0)
