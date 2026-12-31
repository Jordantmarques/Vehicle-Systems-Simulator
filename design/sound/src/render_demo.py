# ENG-001-D7 sound concept: offline demo renderer (product_designer with vehicle_engineer).
# Python 3 standard library only. Reads ONLY our own vss_cli output (trace.csv, events.jsonl) and writes WAV files.
# It never writes simulation state: the run is finished before this script starts.
#
#   python -I design/sound/src/render_demo.py <run_dir> <out_dir> [off|subtle|full]   (turbo and blow-off level; default full, user decision 2026-12-30)
#
# Produces in <out_dir>: D7_demo_outside.wav, D7_demo_in_car.wav (48 kHz, 16-bit, mono), pulses.csv (one row per
# exhaust pulse: event time, cylinder, fired or not, amplitude, onset sample) and checks.txt (the checks of §7 of
# design/ENG-001_sound.md, computed from the rendered audio).
#
# Status of each source (see design/ENG-001_sound.md §1):
#   PHYSICS-TIMED  pulse times come from events.* (EVO, IVO, IVC, EVC) at tick + tick_frac; combustion gating from
#                  ecu.fuel_cut and driver.ignition at that cylinder's last spark; level from engine.T_indicated.
#   PHYSICS-DRIVEN levels from engine.mdot_air, engine.p_manifold, engine.p_boost, engine.T_start, driver.accelerator.
#   DECORATION     every filter frequency, pulse shape, noise colour, turbo whistle pitch map and blow-off envelope.
import csv, json, math, os, struct, sys

FS = 48000
DT = 0.001
P_AMB = 101325.0
DP_WG = 0.69e5                       # data: boost_limit_wastegate (Pa gauge)
N_T_MAX = 180000.0                   # data: turbo_speed_illustrative_max (rpm), ILLUSTRATIVE
T_IND_REF = 330.0                    # N m, about the WOT indicated torque in the demo run (level reference only)
BANK = {1: 0, 2: 0, 3: 0, 4: 1, 5: 1, 6: 1}   # front turbo fed by 1-3, rear by 4-6 (data: estimated split)

run_dir, out_dir = sys.argv[1], sys.argv[2]
TURBO_LEVEL = sys.argv[3] if len(sys.argv) > 3 else 'full'
TURBO_GAIN = {'off': 0.0, 'subtle': 1.0, 'full': 2.5}[TURBO_LEVEL]   # full = subtle + 8 dB (DECORATION levels)
BOV_WINDOW = 150                      # ticks (150 ms): a pedal drop > 0.3 within this window triggers the blow-off
os.makedirs(out_dir, exist_ok=True)

# ---------- read the run ----------
cols = {}
with open(os.path.join(run_dir, 'trace.csv'), newline='') as f:
    r = csv.reader(f); head = next(r); idx = {h: i for i, h in enumerate(head)}
    want = ['t_end_s', 'rpm', 'p', 'ignition', 'p_m_Pa', 'p_b_Pa', 'mdot_air_kg_s', 'T_ind_Nm', 'T_start_Nm', 'fuel_cut', 'key_ramp', 'analog_applied']
    for w in want: cols[w] = []
    for row in r:
        for w in want: cols[w].append(float(row[idx[w]]))
NT = len(cols['rpm'])
with open(os.path.join(run_dir, 'events.jsonl')) as f:
    events = [json.loads(l) for l in f]                 # event time = (tick + frac) * dt
dur = NT * DT
NS = int(dur * FS)

def tick_at(t):                       # tick whose interval (k dt, (k+1) dt] holds t
    return min(NT - 1, max(0, int(math.ceil(t / DT)) - 1))

def sig(name, t):                     # value at time t, linear between tick ends (display interpolation, ADR §5.4)
    x = t / DT - 1.0
    k = int(math.floor(x)); a = x - k
    c = cols[name]
    if k < 0: return c[0]
    if k >= NT - 1: return c[NT - 1]
    return c[k] + (c[k + 1] - c[k]) * a

def n_turbo(pb):                      # engineering §4.2: n_t = n_max * sqrt(max(0, p_b - p_amb) / dp_wg), ILLUSTRATIVE
    return N_T_MAX * math.sqrt(max(0.0, pb - P_AMB) / DP_WG)

# ---------- small DSP kit (RBJ biquads, one-pole, deterministic noise) ----------
def biquad_bp(f0, q):
    w = 2 * math.pi * f0 / FS; al = math.sin(w) / (2 * q); a0 = 1 + al
    return (al / a0, 0.0, -al / a0, -2 * math.cos(w) / a0, (1 - al) / a0)
def biquad_lp(f0, q=0.707):
    w = 2 * math.pi * f0 / FS; al = math.sin(w) / (2 * q); c = math.cos(w); a0 = 1 + al
    return ((1 - c) / 2 / a0, (1 - c) / a0, (1 - c) / 2 / a0, -2 * c / a0, (1 - al) / a0)
def biquad_hp(f0, q=0.707):
    w = 2 * math.pi * f0 / FS; al = math.sin(w) / (2 * q); c = math.cos(w); a0 = 1 + al
    return ((1 + c) / 2 / a0, -(1 + c) / a0, (1 + c) / 2 / a0, -2 * c / a0, (1 - al) / a0)
def run_bq(x, co):
    b0, b1, b2, a1, a2 = co; y = [0.0] * len(x); x1 = x2 = y1 = y2 = 0.0
    for i, v in enumerate(x):
        o = b0 * v + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2
        x2, x1, y2, y1 = x1, v, y1, o; y[i] = o
    return y
def mix(*parts):
    out = [0.0] * NS
    for g, p in parts:
        for i in range(NS): out[i] += g * p[i]
    return out
class Noise:                          # LCG, fixed seed: the demo is bit-reproducible
    def __init__(self, seed): self.s = seed
    def __call__(self):
        self.s = (1103515245 * self.s + 12345) & 0x7fffffff
        return self.s / 0x3fffffff - 1.0

# ---------- 1. exhaust pulses per cylinder (EVO events), gated by combustion ----------
exc = [[0.0] * NS, [0.0] * NS]        # excitation per bank
last_spark = {}
pulses = []
jit = Noise(7)
for e in events:
    t = (e['tick'] + e['frac']) * DT
    if e['kind'] == 'spark':
        k = e['tick']
        fired = cols['fuel_cut'][k] == 0 and cols['ignition'][k] != 0
        last_spark[e['cyl']] = (fired, max(0.0, cols['T_ind_Nm'][k]))
    elif e['kind'] == 'EVO':
        fired, tind = last_spark.get(e['cyl'], (False, 0.0))
        k = e['tick']; rpm = max(cols['rpm'][k], 1.0); pm = cols['p_m_Pa'][k]
        if fired:
            amp = min(1.2, (tind / T_IND_REF) ** 0.6) * (1.0 + 0.06 * jit())   # jitter: cycle-to-cycle variation, DECORATION
        else:
            amp = 0.07 * pm / P_AMB          # no combustion: a weak puff of compressed charge
        if amp <= 0: continue
        d = min(0.006, max(0.0008, (55.0 / (6.0 * rpm))))                  # blowdown ~55 crank degrees, clamped
        if fired: d *= 1.0 - 0.35 * min(1.0, tind / T_IND_REF)              # sharper at high load (brighter)
        n0 = int(round(t * FS)); nd = max(2, int(d * FS)); bank = BANK[e['cyl']]
        for j in range(2 * nd):
            n = n0 + j
            if n >= NS: break
            x = j / nd
            exc[bank][n] += amp * (math.sin(math.pi * x) ** 2 if x < 1 else -0.3 * math.sin(math.pi * (x - 1)) ** 2)
        pulses.append((t, e['cyl'], int(fired), amp, n0))

def exhaust_bank(x, delay_s):
    y = mix((1.0, run_bq(x, biquad_bp(280, 4.0))), (0.6, run_bq(x, biquad_bp(640, 3.0))), (0.35, x))  # 3-into-1 runners + collector
    y = run_bq(y, biquad_lp(1800))                                                          # turbine damps the top end
    nd = int(delay_s * FS)
    return [0.0] * nd + y[:NS - nd]
front = exhaust_bank(exc[0], 0.0)
rear = exhaust_bank(exc[1], 0.0006)                                     # rear bank's longer path (estimate)
ex = mix((1.0, front), (1.0, rear))
ex = mix((1.0, ex), (1.4, run_bq(ex, biquad_bp(95, 2.0))))              # downpipe / muffler boom
ex = run_bq(run_bq(ex, biquad_lp(2600)), biquad_hp(25))

# ---------- 2. intake: induction noise (mdot_air, p_manifold) and intake pulses (IVO) ----------
nz = Noise(11); raw = [nz() for _ in range(NS)]
lvl = [0.0] * NS
for i in range(NS):
    t = i / FS
    lvl[i] = 0.9 * max(0.0, sig('mdot_air_kg_s', t)) * (sig('p_m_Pa', t) / P_AMB) ** 0.5
ind = mix((1.0, run_bq(raw, biquad_bp(420, 1.0))), (0.6, run_bq(raw, biquad_bp(1300, 1.5))))
ind = [ind[i] * lvl[i] for i in range(NS)]
ip = [0.0] * NS
for e in events:
    if e['kind'] != 'IVO': continue
    t = (e['tick'] + e['frac']) * DT; n0 = int(round(t * FS)); k = e['tick']
    a = -0.25 * cols['p_m_Pa'][k] / P_AMB * min(1.0, cols['p'][k] + 0.1)
    for j in range(48):
        if n0 + j < NS: ip[n0 + j] += a * math.sin(math.pi * j / 48) ** 2
intake = mix((1.0, ind), (1.0, run_bq(ip, biquad_bp(180, 3.0))))        # plenum resonance (estimate)

# ---------- 3. turbo whistle (ILLUSTRATIVE) and blow-off whoosh (DECORATION) ----------
tw = [0.0] * NS; ph = 0.0
for i in range(NS):
    rr = n_turbo(sig('p_b_Pa', i / FS)) / N_T_MAX
    f = 1500.0 + 5500.0 * rr
    ph += 2 * math.pi * f / FS
    tw[i] = TURBO_GAIN * 0.05 * rr * rr * (math.sin(ph) + 0.3 * math.sin(1.5 * ph))
bov_env = [0.0] * NS; env = 0.0; armed = True; bov_triggers = []
for k in range(1, NT):     # trigger: driver.accelerator drops by > 0.3 within 150 ms under boost (reachable by the W-key ramp)
    drop = max(cols['p'][max(0, k - BOV_WINDOW):k]) - cols['p'][k]
    cond = drop > 0.3 and cols['p_b_Pa'][k] - P_AMB > 15e3
    if cond and armed:
        env = max(env, (cols['p_b_Pa'][k] - P_AMB) / DP_WG); armed = False
        src = 'W key' if cols['key_ramp'][k - 1] > cols['analog_applied'][k - 1] else 'analog'
        bov_triggers.append((k * DT, src, cols['p_b_Pa'][k] / 1000.0, drop))
    if not cond: armed = True
    for i in range(int(k * DT * FS), min(NS, int((k + 1) * DT * FS))):
        bov_env[i] = env
    env *= math.exp(-DT / 0.30)
nz2 = Noise(23); bn = run_bq([nz2() for _ in range(NS)], biquad_hp(1500))
bov = [TURBO_GAIN * 0.10 * bov_env[i] * bn[i] for i in range(NS)]

# ---------- 4. mechanical: valve seating clicks (IVC, EVC events), starter (engine.T_start) ----------
mech = [0.0] * NS
for e in events:
    if e['kind'] not in ('IVC', 'EVC'): continue
    t = (e['tick'] + e['frac']) * DT; n0 = int(round(t * FS)); rpm = cols['rpm'][e['tick']]
    if rpm <= 0: continue
    a = 0.010 * (0.3 + rpm / 8000.0)
    for j in range(96):
        if n0 + j < NS: mech[n0 + j] += a * math.exp(-j / 19.0) * math.sin(2 * math.pi * 4500 * j / FS)
st = [0.0] * NS; ph = 0.0
for i in range(NS):
    t = i / FS
    if sig('T_start_Nm', t) <= 0: continue
    f = max(30.0, sig('rpm', t)) / 60.0 * 120.0                            # ring-gear mesh, 120 teeth (estimate)
    ph += 2 * math.pi * f / FS
    st[i] = 0.12 * (math.sin(ph) + 0.4 * math.sin(2 * ph))

# ---------- listener mixes ----------
def finish(x, name):
    peak = max(1e-9, max(abs(v) for v in x)); g = 0.891 / peak          # linear: peak at -1.0 dBFS, no soft clip
    data = b''.join(struct.pack('<h', int(round(32767 * g * v))) for v in x)
    with open(os.path.join(out_dir, name), 'wb') as f:
        f.write(b'RIFF' + struct.pack('<I', 36 + len(data)) + b'WAVE')
        f.write(b'fmt ' + struct.pack('<IHHIIHH', 16, 1, 1, FS, FS * 2, 2, 16))
        f.write(b'data' + struct.pack('<I', len(data)) + data)
    return g
outside = mix((1.0, ex), (0.35, intake), (1.0, tw), (1.0, bov), (0.6, mech), (0.8, st))
cabin_ex = run_bq(run_bq(ex, biquad_lp(700)), biquad_lp(700))            # body blocks the top end
in_car = mix((0.8, cabin_ex), (0.7, intake), (0.7, tw), (0.6, bov), (0.4, mech), (1.0, st))
in_car = mix((1.0, in_car), (0.5, run_bq(in_car, biquad_bp(60, 1.5))))   # cabin boom
g_out = finish(outside, 'D7_demo_outside.wav')
g_in = finish(in_car, 'D7_demo_in_car.wav')

# ---------- checks (sound doc §7) ----------
with open(os.path.join(out_dir, 'pulses.csv'), 'w', newline='\n') as f:
    f.write('t_event_s,cyl,fired,amp,onset_sample\n')
    for p in pulses: f.write('%.9f,%d,%d,%.6f,%d\n' % p)
lines = []
evo = [e for e in events if e['kind'] == 'EVO']
err = max(abs(p[4] / FS - p[0]) for p in pulses)
lines.append('EVO events %d, pulses %d (fired %d, unfired %d); max |onset - event time| = %.2f us (limit 1/(2 fs) = %.2f us)'
             % (len(evo), len(pulses), sum(p[2] for p in pulses), len(pulses) - sum(p[2] for p in pulses), err * 1e6, 0.5e6 / FS))
def fire_check(t0, t1, x):            # firing frequency from the audio: autocorrelation of the exhaust signal (12 kHz)
    a, b = int(t0 * FS), int(t1 * FS); dec = 4; fsd = FS / dec
    env = list(x[a:b])
    env = [sum(env[i:i + dec]) / dec for i in range(0, len(env) - dec, dec)]
    m = sum(env) / len(env); env = [v - m for v in env]
    rpm_mean = sum(cols['rpm'][int(t0 / DT):int(t1 / DT)]) / (int(t1 / DT) - int(t0 / DT))
    f_exp = rpm_mean * 3 / 60
    best, lag = -1e30, 0
    for L in range(int(fsd / (f_exp * 1.5)), int(fsd / (f_exp / 1.5)) + 1):
        c = sum(env[i] * env[i + L] for i in range(len(env) - L))
        if c > best: best, lag = c, L
    lo, mid, hi = (sum(env[i] * env[i + L] for i in range(len(env) - L)) for L in (lag - 1, lag, lag + 1))
    den = lo - 2 * mid + hi; frac = 0.5 * (lo - hi) / den if den else 0.0      # parabolic peak refinement
    f_meas = fsd / (lag + frac)
    return 'window %.2f-%.2f s: mean %.1f rpm, expected N*3/60 = %.2f Hz, measured %.2f Hz (%.2f %%)' % (
        t0, t1, rpm_mean, f_exp, f_meas, 100 * (f_meas / f_exp - 1))
lines.append('idle      ' + fire_check(2.5, 3.9, ex))
lines.append('coast     ' + fire_check(11.20, 11.32, ex))
lines.append('lift-off  ' + fire_check(10.10, 10.22, ex))
lim = [k for k in range(NT) if cols['fuel_cut'][k] and cols['ignition'][k] == 2]
lines.append('limiter: %d fuel-cut ticks with ignition run; unfired pulses during them %d' % (
    len(lim), sum(1 for p in pulses if not p[2] and cols['ignition'][tick_at(p[0])] == 2)))
# check b, recomputed independently of the synthesis loop: each EVO's governing spark is that cylinder's latest spark
# event before it (from events.jsonl); combustion is expected iff fuel_cut = 0 and ignition != off at that spark's tick.
spark_tick = {}; exp_fired = []
for e in events:
    if e['kind'] == 'spark': spark_tick[e['cyl']] = e['tick']
    elif e['kind'] == 'EVO':
        k = spark_tick.get(e['cyl'])
        exp_fired.append(k is not None and cols['fuel_cut'][k] == 0 and cols['ignition'][k] != 0)
cut_sparks = sum(1 for e in events if e['kind'] == 'spark' and (cols['fuel_cut'][e['tick']] or cols['ignition'][e['tick']] == 0))
mismatch = sum(1 for p, x in zip(pulses, exp_fired) if bool(p[2]) != x)
fired_after_cut = sum(1 for p, x in zip(pulses, exp_fired) if p[2] and not x)
lines.append('check b: %d sparks with fuel cut or ignition off; fired pulses after them %d; gating mismatches %d of %d EVO pulses'
             % (cut_sparks, fired_after_cut, mismatch, len(pulses)))
lines.append('blow-off (turbo/BOV level %s): %d trigger(s): %s' % (TURBO_LEVEL, len(bov_triggers), '; '.join(
    't %.3f s by %s, p_b %.1f kPa, pedal drop %.2f in 150 ms' % b for b in bov_triggers) or 'none'))
lines.append('silence after the crank stops: max |sample| of the outside mix after the last pulse + 0.5 s = %.3e' % max(
    abs(v) for v in outside[int((pulses[-1][0] + 0.5) * FS):] or [0.0]))
lines.append('gains: outside %.4f, in-car %.4f; samples %d (%.3f s at %d Hz)' % (g_out, g_in, NS, NS / FS, FS))
open(os.path.join(out_dir, 'checks.txt'), 'w', newline='\n').write('\n'.join(lines) + '\n')
print('\n'.join(lines))
