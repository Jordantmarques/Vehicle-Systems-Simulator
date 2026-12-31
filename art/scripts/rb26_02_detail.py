# ENG-001-M6 (technical_artist): RB26DETT detailed model, built in code. Issued as ENG-001-ART2b (replaces ART2).
#
# Run (repo root, Git Bash):
#   "/c/Program Files/Blender Foundation/Blender 5.3/blender.exe" -b --factory-startup \
#       -P art/scripts/rb26_02_detail.py -- <out_dir> [<preview_theta_deg> ...]
# Writes <out_dir>/rb26_engine.blend (uncompressed, no window-manager or file-browser state), rb26_engine.glb,
# rb26_engine_build_report.json and preview renders <out_dir>/rb26_preview_{stand,intake,internals,lod1}_<theta>.png
# (render metadata off, PNG text chunks stripped). The build ends with a privacy scan of every output
# (art/scripts/privacy_check.py rules) and fails if anything is found.
#
# Decisions this follows (project/DECISIONS.md): "RB26 engine blocking (ART2)" (direction; "as detailed as possible";
# coil packs with their cover plate; charge pipe as on the real engine), "Detailed RB26 (M6)" (real R34 colours; spend
# the detail budget), "Engine bay (G-BAY, task M5)". Review R26 (ART2) fixes: C-1 rod meshes on their pins (mesh-based
# check), H-1 no personal paths, M-1 crank clockwise seen from the front, M-2 no coincident opposite faces, L-3 cam
# lobes over their valves.
#
# References (visual only; nothing copied): Wikimedia Commons
#   R1 "RB26DETT R34.jpg" (public domain): BNR34 bay, hood open.
#   R2 "Nissan RB26DETT Engine - Front.jpg", R3 "... - Front Side.jpg", R4 "... - Rear Side.jpg" (CC BY-SA 4.0,
#      RocketJohn): engine at the Nissan Engine Museum, Yokohama.
# Visual Q4 (intake side) from R1 + R2: intake plenum on the car's right (+X), turbos on the left (-X).
# Values from data/BNR34.engine.params.json: bore, stroke, rod, firing order, cam events and lifts, rotation direction
# (clockwise viewed from the front). Every other dimension is an ESTIMATE (proportions read from R1-R4, fitted to the
# concept's crank, deck and cam frame).
#
# Conventions (Blender, Z up, engine-local; the glTF export converts to Y up: (x, y, z) -> (x, z, -y)):
#   - root `engine` at the crank axis, mid block (y = 0); cylinder 1 at the front (+Y in Blender = glTF/Godot -Z).
#   - `engine_origin`: empty at the crank axis and the bellhousing face (y = -0.345 m).
#   - Every driven node has its pivot at its joint and its rest transform equal to the pose at theta = 0
#     (cylinder 1 firing TDC). No animation tracks. The drive rule of each node is in its glTF extras (`vss`).
#   - theta increases with crank rotation. The crank turns CLOCKWISE seen from the front (R26 M-1): +theta is a
#     right-hand rotation about Blender -Y = glTF/Godot +Z of `engine` (extras axis [0, 0, 1]); the cams turn
#     +theta/2 about the same axis. At theta = 17.3 deg the cylinder-1 crank pin is on the exhaust side (-X).
#   - Valves are inclined so that each valve axis points at its camshaft's centre (R26 L-3); the cam lobe nose points
#     down that axis at peak lift. Each valve's drive axis is in its extras.
#   - LOD: static nodes come in pairs `<name>` (extras lod 0) and `<name>_LOD1` (lod 1); driven nodes are shared
#     by both LODs (extras lod "both"). The app shows one static set at a time (visibility range).
import bpy, bmesh, math, sys, json, os
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
OUT = os.path.abspath(argv[0]) if argv else os.path.abspath('rb26_out')
PREVIEW = [float(a) for a in argv[1:]] or [700.0]
os.makedirs(OUT, exist_ok=True)
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE); sys.dont_write_bytecode = True
import privacy_check   # art/scripts/privacy_check.py

# ---------- data/ values (params rev .8; unchanged since .6) ----------
BORE, STROKE, ROD = 0.0860, 0.0737, 0.1215
R = STROKE / 2
FIRING = [1, 5, 3, 6, 2, 4]
TDC_OFF = {c: 120 * FIRING.index(c) for c in FIRING}   # 1:0, 5:120, 3:240, 6:360, 2:480, 4:600
IVO, IDUR, ILIFT = 357.0, 240.0, 0.00858
EVO, EDUR, ELIFT = 121.0, 236.0, 0.00828
SPARK = 700.0
SENSE = -1.0   # Blender rotation about +Y per unit theta: -1 = clockwise seen from the front (data/ rotation_direction)
# ---------- concept frame (ART2) ----------
PITCH = 0.096
COMP_H = 0.030
DECK = R + ROD + COMP_H
HEAD_H = 0.125
HT = DECK + HEAD_H       # head top
CAM_Z = DECK + 0.095
VALVE_INCL_DEG = 23.0    # data/ rev .10 valve_inclination (46 deg included, DSP1; ENG-001-ART5, user decision 2026-12-31)
CAM_BASE = 0.016         # data/ rev .10 cam_base_circle_diameter 32.0 mm (OEM, DSP2): base radius 16 mm (ART5)
VALVE_X = 0.0235         # valve seat centre offset from the bore axis (ART5: 24 -> 23.5 mm, so the 23 deg valve head clears the bore edge)
VALVE_DY = 0.017
VALVE_LASH = 0.0         # bucket top to base circle. ART5 (lead ruling): 0, a display simplification; the real cold lash
                         # is 0.45 in / 0.38 ex mm (MEK1), invisible at display scale. ART2b-ART4: 0.3 mm
BUCKET_R = 0.0155        # bucket tappet radius: 31 mm OEM diameter (data/ rev .10 note, DSP1; ART5). ART2b-ART4: 13.5 mm
SEAT_Z = DECK + 0.010    # valve seat centre (pent-roof chamber; R26 L-3 inclined valves need the head face raised)
# Each valve axis points at its cam centre (R26 L-3), so the cams sit where the axis at VALVE_INCL_DEG meets CAM_Z
# (ART5: 60.1 mm off the bore axis; ART2b-ART4: 48 mm, which gave 15.8 deg).
CAM_X = VALVE_X + (CAM_Z - SEAT_Z) * math.tan(math.radians(VALVE_INCL_DEG))
BELL_Y = -0.345
TX, TZ = -0.235, DECK - 0.03          # turbo axis (x, z); axes along Y, compressor in front (R2, R3)

def ycyl(i): return (3.5 - i) * PITCH
BEARINGS = [(3 - k) * PITCH for k in range(7)]
TURBO_Y = {'front': (ycyl(1) + ycyl(3)) / 2, 'rear': (ycyl(4) + ycyl(6)) / 2}

def valve_axis(side):
    """Unit axis from the seat centre to the camshaft centre (x, z), for side +1 intake, -1 exhaust."""
    d = Vector((side * (CAM_X - VALVE_X), 0.0, CAM_Z - SEAT_Z)); return d.normalized(), d.length
PSI = math.atan2(CAM_X - VALVE_X, CAM_Z - SEAT_Z)   # valve inclination from vertical

def lift(phi, open_, dur, lmax):
    d = (phi - open_) % 720.0
    return lmax * math.sin(math.pi * d / dur) ** 2 if d < dur else 0.0

def pin_z(phi):
    t = math.radians(phi)
    return R * math.cos(t) + math.sqrt(ROD ** 2 - (R * math.sin(t)) ** 2)

def crankpin(phi, y):
    t = math.radians(phi % 360.0)
    return Vector((SENSE * R * math.sin(t), y, R * math.cos(t)))

def rod_beta(phi):
    """Rod rotation about Blender +Y taking its local -Z (big end) from the pin toward the crank pin."""
    t = math.radians(phi % 360.0); zp = pin_z(phi)
    return math.atan2(-SENSE * R * math.sin(t), -(R * math.cos(t) - zp))

def wrap360(d): return (d + 360.0) % 720.0 - 360.0

def nose_angle(phi, peak, side):
    """Lobe nose direction, as the angle b of (-sin b, 0, -cos b) about Blender +Y."""
    return math.radians(SENSE * wrap360(phi - peak) / 2.0) + side * PSI

def phi_of(theta, c): return (theta - TDC_OFF[c]) % 720.0

def cam_profile(dur, lmax, base=None, n_dir=5760, n_out=72):
    """ART4 (R32 L-A1): lobe outline for a flat (bucket) follower. The follower lift wanted at cam angle psi from the
    nose is h(psi) = base + L sin^2(pi (psi + dc/2) / dc), dc = dur/2 (cam) inside the window, base outside. The lobe
    is the largest convex shape whose support function stays <= h (the intersection of the half-planes
    x cos psi + y sin psi <= h(psi)), so the bucket never penetrates it; where the law is not convex-realisable the
    support is slightly lower (a small positive gap, measured by the build). n_dir = 5760 half-planes (0.0625 deg):
    ART5 found 1440 clipped the sharp nose of the 16 mm-base lobe by 0.04-0.05 mm (R38). Returns n_out points (x along the nose,
    y across), anticlockwise, as a list of (x, y)."""
    base = CAM_BASE if base is None else base
    dc = math.radians(dur / 2.0)
    ps = [-math.pi + 2 * math.pi * j / n_dir for j in range(n_dir)]
    def hh(psi):
        d = psi + dc / 2
        return base + (lmax * math.sin(math.pi * d / dc) ** 2 if 0 <= d < dc else 0.0)
    H = [hh(q) for q in ps]
    cs = [(math.cos(q), math.sin(q)) for q in ps]
    pts = []
    for j in range(n_dir):
        j2 = (j + 1) % n_dir
        (c1, s1), (c2, s2) = cs[j], cs[j2]
        det = c1 * s2 - s1 * c2
        x = (H[j] * s2 - H[j2] * s1) / det; y = (c1 * H[j2] - c2 * H[j]) / det
        if all(x * c + y * sn <= h + 1e-10 for (c, sn), h in zip(cs, H)):
            pts.append((x, y))
    pts.sort(key=lambda p: math.atan2(p[1], p[0]))
    out, last = [], None
    for k in range(n_out):                      # resample by polar angle: chords lie inside the hull (gap grows, never < 0)
        a = -math.pi + 2 * math.pi * k / n_out
        q = min(pts, key=lambda p: abs(((math.atan2(p[1], p[0]) - a) + math.pi) % (2 * math.pi) - math.pi))
        if q != last: out.append(q); last = q
    return out

def lobe(name, centre, b, prof, y0, y1, m):
    """Prism of the cam profile `prof` about `centre` (cam axis along Y), nose toward (-sin b, 0, -cos b)."""
    nose = Vector((-math.sin(b), 0.0, -math.cos(b))); t = Vector((math.cos(b), 0.0, -math.sin(b)))
    bm = bmesh.new()
    ring = [centre + px * nose + py * t for px, py in prof]
    A = [bm.verts.new((q.x, y0, q.z)) for q in ring]; Bv = [bm.verts.new((q.x, y1, q.z)) for q in ring]
    n = len(ring)
    bm.faces.new(A); bm.faces.new(list(reversed(Bv)))
    for k in range(n):
        bm.faces.new([A[k], A[(k + 1) % n], Bv[(k + 1) % n], Bv[k]][::-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return _obj(name, bm, m)

# ---------- scene ----------
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.unit_settings.system = 'METRIC'
sc.unit_settings.scale_length = 1.0

def mat(name, rgb, metal=0.0, rough=0.5, emit=None, estr=0.0):
    m = bpy.data.materials.get(name)
    if m: return m
    m = bpy.data.materials.new(name); m.use_nodes = True
    p = m.node_tree.nodes['Principled BSDF']
    p.inputs['Base Color'].default_value = (*rgb, 1); p.inputs['Metallic'].default_value = metal
    p.inputs['Roughness'].default_value = rough
    if emit:
        p.inputs['Emission Color'].default_value = (*emit, 1); p.inputs['Emission Strength'].default_value = estr
    return m

# Realistic set: real R34 colours for the static parts (user decided, "Detailed RB26 (M6)"; read from R1-R4);
# the moving parts keep the ART2 values. One material per node; the app's schematic variant is keyed by class.
M = dict(block=mat('mat_block', (0.060, 0.062, 0.066), 0.55, 0.55),          # cast iron, dark (R2-R4)
         head=mat('mat_head', (0.60, 0.60, 0.58), 0.85, 0.45),               # cast aluminium (R4)
         cover=mat('mat_cover', (0.40, 0.018, 0.026), 0.45, 0.32),           # crackle red covers (R1, R2)
         coil_cover=mat('mat_coil_cover', (0.022, 0.022, 0.025), 0.2, 0.45), # black coil-pack plate (R1)
         drive=mat('mat_drive', (0.028, 0.028, 0.030), 0.3, 0.55),           # black pulleys, belt, lower timing cover (R2)
         hose=mat('mat_hose', (0.018, 0.018, 0.019), 0.0, 0.85),             # black rubber
         intake=mat('mat_intake', (0.66, 0.66, 0.64), 0.9, 0.40),            # cast aluminium plenum, runners, pipes (R1)
         exhaust=mat('mat_exhaust', (0.72, 0.71, 0.69), 1.0, 0.30),          # aluminium heat shields (R3, R4)
         turbo=mat('mat_turbo', (0.52, 0.50, 0.46), 0.9, 0.48),              # cast turbo housings (R3)
         piston=mat('mat_piston', (0.62, 0.62, 0.60), 0.9, 0.3), rod=mat('mat_rod', (0.40, 0.41, 0.43), 1.0, 0.3),
         crank=mat('mat_crank', (0.30, 0.31, 0.33), 1.0, 0.28), cam=mat('mat_cam', (0.45, 0.46, 0.47), 1.0, 0.25),
         valve_in=mat('mat_valve_in', (0.55, 0.55, 0.55), 1.0, 0.3), valve_ex=mat('mat_valve_ex', (0.48, 0.45, 0.42), 1.0, 0.35),
         wheel=mat('mat_wheel', (0.62, 0.62, 0.62), 1.0, 0.25),
         spark=mat('mat_spark', (0.85, 0.85, 0.82), 0.9, 0.3, (1.0, 0.92, 0.65), 0.0))

ROOT = bpy.data.objects.new('engine', None); sc.collection.objects.link(ROOT)
ROOT['vss'] = json.dumps({'role': 'engine_root', 'note': 'crank axis, mid block; hook 13 counter subtree; front = local -Z'})

# ---------- level of detail for the static builders ----------
LOD = 0
STATIC_BUILD = False   # True while the static builders run
RES = 1.4              # LOD0 static curved-surface resolution factor (detail pass, user: "as detailed as possible")
def S(n): return n if LOD == 0 else max(6, n * 2 // 5)
def RZ(n): return int(round(n * RES)) if (STATIC_BUILD and LOD == 0) else n
def BEV(): return 3 if LOD == 0 else 1
def FINE(): return LOD == 0

# --- primitive builders: create objects in engine-local coordinates ---
TMP = []
def _obj(name, bm, m):
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new(name, me); sc.collection.objects.link(o)
    if m: me.materials.append(m)
    TMP.append(o)
    return o

def _from_mesh(name, me, m):
    bm = bmesh.new(); bm.from_mesh(me)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
    bpy.data.meshes.remove(me)
    return _obj(name, bm, m)

def box(name, x0, x1, y0, y1, z0, z1, m):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(((x0+x1)/2, (y0+y1)/2, (z0+z1)/2)) @
                          Matrix.Diagonal((x1-x0, y1-y0, z1-z0, 1)))
    return _obj(name, bm, m)

def rbox(name, x0, x1, y0, y1, z0, z1, m, bev=0.004):
    o = box(name, x0, x1, y0, y1, z0, z1, m)
    bev = min(bev, 0.49 * min(x1 - x0, y1 - y0, z1 - z0))
    md = o.modifiers.new('bev', 'BEVEL'); md.width = bev; md.segments = BEV(); md.limit_method = 'NONE'
    apply_mods(o)
    return o

def cyl(name, p0, p1, rad, m, verts=32, rad2=None):
    p0, p1 = Vector(p0), Vector(p1); d = p1 - p0; verts = RZ(verts)
    q = Vector((0, 0, 1)).rotation_difference(d.normalized())
    mx = Matrix.Translation((p0 + p1) / 2) @ q.to_matrix().to_4x4()
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, segments=verts, radius1=rad, radius2=rad if rad2 is None else rad2,
                          depth=d.length, matrix=mx)
    return _obj(name, bm, m)

def sphere(name, c, rad, m, sx=1, sy=1, sz=1, u=32, v=16):
    bm = bmesh.new(); u, v = RZ(u), RZ(v)
    bmesh.ops.create_uvsphere(bm, u_segments=u, v_segments=v, radius=rad,
                              matrix=Matrix.Translation(c) @ Matrix.Diagonal((sx, sy, sz, 1)))
    return _obj(name, bm, m)

def tube(name, pts, rad, m, ring=12, res=8):
    cu = bpy.data.curves.new(name, 'CURVE'); cu.dimensions = '3D'
    cu.bevel_mode = 'ROUND'; cu.bevel_depth = rad; cu.bevel_resolution = max(0, (RZ(S(ring)) - 4) // 2)
    cu.use_fill_caps = True; cu.resolution_u = RZ(S(res))
    sp = cu.splines.new('BEZIER'); sp.bezier_points.add(len(pts) - 1)
    for bp, p in zip(sp.bezier_points, pts):
        bp.co = p; bp.handle_left_type = bp.handle_right_type = 'AUTO'
    o = bpy.data.objects.new(name, cu); sc.collection.objects.link(o)
    bpy.context.view_layer.update()
    me = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    bpy.data.objects.remove(o); bpy.data.curves.remove(cu)
    return _from_mesh(name, me, m)

def prism(name, poly_xz, y0, y1, m):
    bm = bmesh.new()
    a = [bm.verts.new((x, y0, z)) for x, z in poly_xz]
    b = [bm.verts.new((x, y1, z)) for x, z in poly_xz]
    n = len(poly_xz)
    bm.faces.new(a); bm.faces.new(list(reversed(b)))
    for k in range(n):
        bm.faces.new([a[k], a[(k + 1) % n], b[(k + 1) % n], b[k]][::-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return _obj(name, bm, m)

def rrect(x0, x1, z0, z1, r, n=4):
    pts = []
    for cx, cz, a0 in ((x1 - r, z0 + r, -90), (x1 - r, z1 - r, 0), (x0 + r, z1 - r, 90), (x0 + r, z0 + r, 180)):
        for k in range(n + 1):
            a = math.radians(a0 + 90 * k / n); pts.append((cx + r * math.cos(a), cz + r * math.sin(a)))
    return pts

def scroll(name, cx, cz, yc, rc0, rc1, rt0, rt1, a_start, span, m, ring=16, segs=40):
    ring, segs = S(ring), S(segs)
    bm = bmesh.new(); rings = []
    for k in range(segs + 1):
        t = k / segs; a = math.radians(a_start + span * t)
        rc = rc0 + (rc1 - rc0) * t; rt = rt0 + (rt1 - rt0) * t
        rad = Vector((math.cos(a), 0, math.sin(a)))
        rings.append([bm.verts.new(Vector((cx, yc, cz)) + (rc + rt * math.cos(2 * math.pi * j / ring)) * rad
                                   + Vector((0, rt * math.sin(2 * math.pi * j / ring), 0))) for j in range(ring)])
    for k in range(segs):
        for j in range(ring):
            bm.faces.new([rings[k][j], rings[k][(j + 1) % ring], rings[k + 1][(j + 1) % ring], rings[k + 1][j]])
    bm.faces.new(rings[0]); bm.faces.new(list(reversed(rings[-1])))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    end_a = math.radians(a_start + span)
    end_pt = Vector((cx + rc1 * math.cos(end_a), yc, cz + rc1 * math.sin(end_a)))
    sgn = 1 if span > 0 else -1
    end_dir = Vector((-math.sin(end_a) * sgn, 0, math.cos(end_a) * sgn))
    return _obj(name, bm, m), end_pt, end_dir

def belt(name, circles, y0, y1, thick, m, n=96):
    n = S(n); inner, outer = [], []
    for k in range(n):
        a = 2 * math.pi * k / n; d = (math.cos(a), math.sin(a))
        x, z, r = max(circles, key=lambda c: c[0] * d[0] + c[1] * d[1] + c[2])
        inner.append((x + r * d[0], z + r * d[1])); outer.append((x + (r + thick) * d[0], z + (r + thick) * d[1]))
    bm = bmesh.new()
    V = {(s, h, k): bm.verts.new((p[0], y, p[1])) for s, pl in (('i', inner), ('o', outer))
         for h, y in ((0, y0), (1, y1)) for k, p in enumerate(pl)}
    for k in range(n):
        k2 = (k + 1) % n
        bm.faces.new([V['o', 0, k], V['o', 0, k2], V['o', 1, k2], V['o', 1, k]])
        bm.faces.new([V['i', 0, k], V['i', 1, k], V['i', 1, k2], V['i', 0, k2]])
        bm.faces.new([V['i', 0, k], V['i', 0, k2], V['o', 0, k2], V['o', 0, k]])
        bm.faces.new([V['i', 1, k], V['o', 1, k], V['o', 1, k2], V['i', 1, k2]])
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-7)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return _obj(name, bm, m)

def text3d(name, s, mtx, size, depth, m):
    cu = bpy.data.curves.new(name, 'FONT'); cu.body = s; cu.size = size; cu.extrude = depth
    cu.align_x = 'CENTER'; cu.align_y = 'CENTER'; cu.resolution_u = 3
    o = bpy.data.objects.new(name, cu); sc.collection.objects.link(o)
    bpy.context.view_layer.update()
    me = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    bpy.data.objects.remove(o); bpy.data.curves.remove(cu)
    me.transform(mtx)
    return _from_mesh(name, me, m)

def pulley(name, c, y0, y1, r, m, grooves=4, segs=48):
    """Ribbed (poly-V) pulley, axis along Y: a core plus raised ribs at LOD0."""
    P = [cyl(name, (c[0], y0, c[1]), (c[0], y1, c[1]), r - (0.0015 if FINE() else 0.0), m, S(segs))]
    if FINE():
        w = (y1 - y0) / (2 * grooves + 1)
        for k in range(grooves):
            ya = y0 + w * (2 * k + 1)
            P.append(cyl(name + '_rib', (c[0], ya, c[1]), (c[0], ya + w, c[1]), r, m, segs))
    return P

def clamp(name, p, d, r, m):
    """Hose clamp band at point p round a hose of radius r along unit direction d."""
    d = Vector(d).normalized()
    return cyl(name, Vector(p) - 0.004 * d, Vector(p) + 0.004 * d, r + 0.0018, m, S(20))

def apply_mods(o):
    with bpy.context.temp_override(object=o, active_object=o, selected_objects=[o], selected_editable_objects=[o]):
        for md in list(o.modifiers):
            bpy.ops.object.modifier_apply(modifier=md.name)

def bool_diff(target, cutter):
    cutter.data.materials.clear(); cutter.data.materials.append(target.data.materials[0])
    md = target.modifiers.new('b', 'BOOLEAN'); md.operation = 'DIFFERENCE'; md.object = cutter
    md.solver = 'EXACT'
    apply_mods(target)
    TMP[:] = [t for t in TMP if t is not cutter]
    bpy.data.objects.remove(cutter, do_unlink=True)

EMBED = 0.0003   # R26 M-2: outermost axis-aligned faces of static parts pushed out 0.3 mm, so parts that touch overlap

def embed(o, d=EMBED):
    """Move every axis-aligned face lying on the part's bounding box outward by d along its normal (each such vertex
    once per axis), so a part that abuts another along a plane overlaps it instead of sharing the plane."""
    me = o.data
    if not me.vertices: return
    lo = [min(v.co[k] for v in me.vertices) for k in range(3)]; hi = [max(v.co[k] for v in me.vertices) for k in range(3)]
    shift = {}
    for p in me.polygons:
        n = p.normal; ax = max(range(3), key=lambda k: abs(n[k]))
        if abs(n[ax]) < 0.9999: continue
        side = hi[ax] if n[ax] > 0 else lo[ax]
        if all(abs(me.vertices[i].co[ax] - side) < 1e-7 for i in p.vertices):
            for i in p.vertices: shift.setdefault(i, {})[ax] = d if n[ax] > 0 else -d
    for i, sh in shift.items():
        for ax, dv in sh.items(): me.vertices[i].co[ax] += dv
    me.update()

def node(name, parts, pivot, cls, drive, rest_rot=None, lod='both'):
    """Join `parts` (built in engine-local coordinates, in their UN-rotated modelling pose) into one mesh object `name`
    with its origin at `pivot`, parented to the root. rest_rot (3x3, optional) is the theta = 0 rotation: it is applied
    by the node transform only, so the posed mesh = T(pivot) . rest_rot . (modelled mesh - pivot) (R26 C-1: ART2
    rotated the mesh by the inverse as well, which cancelled the rest rotation)."""
    for p in parts:
        apply_mods(p)
        if lod != 'both': embed(p)
    ids = {id(p) for p in parts}
    TMP[:] = [t for t in TMP if id(t) not in ids]
    o = parts[0]
    if len(parts) > 1:
        with bpy.context.temp_override(active_object=o, selected_objects=parts, selected_editable_objects=parts):
            bpy.ops.object.join()
    o.name = name; o.data.name = name
    with bpy.context.temp_override(object=o, active_object=o, selected_objects=[o], selected_editable_objects=[o]):
        bpy.ops.object.shade_smooth_by_angle(angle=math.radians(35), keep_sharp_edges=True)
    piv = Vector(pivot)
    o.data.transform(Matrix.Translation(-piv))
    o.matrix_world = Matrix.Translation(piv) @ (rest_rot.to_4x4() if rest_rot is not None else Matrix())
    o.parent = ROOT
    o['vss'] = json.dumps({'class': cls, **drive, 'lod': lod})
    return o

def empty(name, loc, info):
    e = bpy.data.objects.new(name, None); sc.collection.objects.link(e)
    e.location = loc; e.parent = ROOT; e['vss'] = json.dumps(info)
    return e

def gl(v):   # Blender engine-local vector -> glTF/Godot frame (Y up)
    return [round(v[0], 9) + 0.0, round(v[2], 9) + 0.0, round(-v[1], 9) + 0.0]

AX_CRANK = gl((0, SENSE, 0))   # [0, 0, 1]: right-hand about +Z of `engine` = clockwise seen from the front (-Z)
AX_TURBO = gl((0, 1, 0))       # [0, 0, -1]: turbo wheels, illustrative, unchanged from ART2
AX_UP = gl((0, 0, 1))

empty('engine_origin', (0, BELL_Y, 0), {'role': 'placement', 'note': 'crank axis at the bellhousing face'})

# ======================================================================================================
# Driven nodes (shared by both LODs).
# ======================================================================================================
parts = [cyl('crank_main', (0, -0.31, 0), (0, 0.33, 0), 0.028, M['crank'], 32),
         cyl('crank_pulley', (0, 0.345, 0), (0, 0.375, 0), 0.075, M['crank'], 48),
         cyl('flywheel', (0, -0.31, 0), (0, -0.333, 0), 0.15, M['crank'], 48)]
for i in range(1, 7):
    phi0 = phi_of(0.0, i); y = ycyl(i); t = math.radians(phi0 % 360.0)
    cp = crankpin(phi0, y)
    parts.append(cyl(f'crankpin{i}', (cp.x, y - 0.012, cp.z), (cp.x, y + 0.012, cp.z), 0.0225, M['crank'], 24))
    for s in (-1, 1):
        w = box(f'web{i}{s}', -0.03, 0.03, y + s * 0.018 - 0.006, y + s * 0.018 + 0.006, -0.045, R + 0.02, M['crank'])
        w.data.transform(Matrix.Rotation(SENSE * t, 4, 'Y'))
        parts.append(w)
node('crank', parts, (0, 0, 0), 'crank', {'drive': 'crank', 'axis': AX_CRANK,
     'angle': 'theta (rad), right-hand about axis (clockwise seen from the front)'})

for i in range(1, 7):
    phi = phi_of(0.0, i); y = ycyl(i); zp = pin_z(phi)
    p = cyl(f'piston_{i}', (0, y, zp - 0.022), (0, y, zp + COMP_H), BORE / 2 * 0.995, M['piston'], 48)
    pin = cyl(f'pin_{i}', (-0.02, y, zp), (0.02, y, zp), 0.0105, M['piston'], 16)
    node(f'piston_{i}', [p, pin], (0, y, zp), 'piston',
         {'drive': 'slider_crank', 'cyl': i, 'offset_deg': TDC_OFF[i], 'axis': AX_UP,
          'formula': 'origin = [0, pin_z(phi), -y_cyl] in the engine frame; pin_z = r cos phi + sqrt(l^2 - r^2 sin^2 phi)',
          'r_m': R, 'l_m': ROD, 'y_cyl_m': y})
    beta = rod_beta(phi)
    # modelled hanging straight down from the pin (big end at -l on local Z); the rest rotation is in the node transform
    rod = cyl(f'rod_shank_{i}', (0, y, zp), (0, y, zp - ROD), 0.011, M['rod'], 16)
    big = cyl(f'rod_big_{i}', (0, y - 0.011, zp - ROD), (0, y + 0.011, zp - ROD), 0.030, M['rod'], 24)
    small = cyl(f'rod_small_{i}', (0, y - 0.011, zp), (0, y + 0.011, zp), 0.016, M['rod'], 16)
    node(f'rod_{i}', [rod, big, small], (0, y, zp), 'rod',
         {'drive': 'rod', 'cyl': i, 'offset_deg': TDC_OFF[i], 'axis': AX_CRANK,
          'formula': 'origin = piston pin; rotation about axis by atan2(-r sin phi, -(r cos phi - pin_z)), local -Y(glTF) toward the crank pin',
          'rest_angle_rad': -beta},
         rest_rot=Matrix.Rotation(beta, 3, 'Y'))

for side, cname, open_, dur in ((1, 'cam_intake', IVO, IDUR), (-1, 'cam_exhaust', EVO, EDUR)):
    x = side * CAM_X; parts = [cyl(f'{cname}_shaft', (x, -0.30, CAM_Z), (x, 0.33, CAM_Z), 0.012, M['cam'], 24),
                               cyl(f'{cname}_pulley', (x, 0.345, CAM_Z), (x, 0.36, CAM_Z), 0.065, M['cam'], 48)]
    peak = open_ + dur / 2
    prof = cam_profile(dur, ILIFT if side > 0 else ELIFT)       # nose lift = valve lift (R32 L-A1)
    for i in range(1, 7):
        b = nose_angle(phi_of(0.0, i), peak, side)
        for k in (-1, 1):
            vy = ycyl(i) + k * VALVE_DY
            parts.append(lobe(f'{cname}_lobe{i}{k}', Vector((x, vy, CAM_Z)), b, prof, vy - 0.007, vy + 0.007, M['cam']))
    node(cname, parts, (x, 0, CAM_Z), 'cam', {'drive': 'cam', 'axis': AX_CRANK, 'angle': 'theta / 2 (rad), same sense as the crank'})

VALVES = {}
for i in range(1, 7):
    phi = phi_of(0.0, i); y = ycyl(i)
    for kind, side, open_, dur, lmax, hr, m in (('in', 1, IVO, IDUR, ILIFT, 0.0165, M['valve_in']),
                                                ('ex', -1, EVO, EDUR, ELIFT, 0.0145, M['valve_ex'])):
        u, dist = valve_axis(side)
        lv = lift(phi, open_, dur, lmax)
        for suf, k in (('a', 1), ('b', -1)):    # a: the valve of the pair nearer the cylinder-1 end (+Y)
            vy = y + k * VALVE_DY
            seat = Vector((side * VALVE_X, vy, SEAT_Z)); c = seat - lv * u
            top = c + (dist - CAM_BASE - VALVE_LASH) * u      # bucket top: VALVE_LASH under the base circle
            hd = cyl('vh', c, c + 0.003 * u, hr, m, 24)
            st = cyl('vs', c + 0.003 * u, top - 0.010 * u, 0.0035, m, 12)
            bk = cyl('vb', top - 0.012 * u, top, BUCKET_R, m, 20)   # bucket tappet
            name = f'valve_{kind}_{i}_{suf}'
            node(name, [hd, st, bk], c, f'valve_{kind}',
                 {'drive': 'valve', 'cyl': i, 'kind': kind, 'offset_deg': TDC_OFF[i], 'open_deg': open_, 'duration_deg': dur,
                  'lift_max_m': lmax, 'axis': gl(u), 'seat': gl(seat), 'rest_lift_m': lv,
                  'formula': 'origin = seat - axis * lift(phi), lift = L sin^2(pi (phi - open)/dur) inside the window'})
            VALVES[name] = (seat, u, open_, dur, lmax, hr, i)

for i in range(1, 7):
    y = ycyl(i)
    node(f'spark_{i}', [cyl(f'sp{i}', (0, y, DECK + 0.010), (0, y, DECK + 0.020), 0.003, M['spark'], 12),
                        cyl(f'spb{i}', (0, y, DECK + 0.020), (0, y, HT - 0.012), 0.009, M['spark'], 16)],
         (0, y, DECK + 0.010), 'spark', {'drive': 'spark_event', 'cyl': i, 'event_deg': SPARK})

for i in range(1, 7):
    y = ycyl(i)
    node(f'port_in_{i}', [cyl(f'pi{i}', (0.022, y, DECK + 0.022), (0.125, y, DECK + 0.075), 0.016, M['intake'], 20)],
         (0.125, y, DECK + 0.075), 'port_in', {'drive': 'flow', 'cyl': i, 'signals': ['p_manifold', 'mdot_air']})
    node(f'port_ex_{i}', [cyl(f'pe{i}', (-0.022, y, DECK + 0.022), (-0.125, y, DECK + 0.055), 0.014, M['exhaust'], 20)],
         (-0.125, y, DECK + 0.055), 'port_ex', {'drive': 'static', 'cyl': i})

for name, ty in TURBO_Y.items():
    c = Vector((TX, ty + 0.106, TZ))
    parts = [cyl(f'chub_{name}', (c.x, c.y - 0.006, c.z), (c.x, c.y + 0.006, c.z), 0.008, M['wheel'], 16)]
    for b in range(8):
        bl = box(f'blade_{name}{b}', -0.0015, 0.0015, -0.006, 0.006, 0.006, 0.031, M['wheel'])   # from inside the hub (r 8 mm): no shared edges at the axis
        bl.data.transform(Matrix.Translation(c) @ Matrix.Rotation(math.radians(45 * b + 10), 4, 'Y'))
        parts.append(bl)
    node(f'turbo_wheel_{name}', parts, c, 'wheel',
         {'drive': 'turbo_wheel', 'axis': AX_TURBO, 'signal': f'engine.turbo_speed[{name}]', 'illustrative': True,
          'angle': 'phi_t, signed integral of the interpolated turbo speed (engine_visual rev .9 section 2)'})

# ======================================================================================================
# Static nodes. Built once per LOD. Positions and sizes are estimates read from R1-R4.
# Faces that meet are offset or embedded, never coincident and opposite (R26 M-2; checked below).
# ======================================================================================================
def build_block(sfx):
    B = M['block']; P = []
    blk = rbox('block_main' + sfx, -0.115, 0.115, -0.31, 0.31, -0.07, DECK - 0.0015, B, 0.005)
    for i in range(1, 7):
        bool_diff(blk, cyl(f'bore{i}', (0, ycyl(i), -0.08), (0, ycyl(i), DECK + 0.01), BORE / 2, None, S(48)))
    P.append(blk)
    for s in (-1, 1):
        x0, x1 = sorted((s * 0.110, s * 0.121))
        P.append(rbox('jacket', x0, x1, -0.295, 0.295, 0.06, DECK - 0.012, B, 0.004))
        x0, x1 = sorted((s * 0.110, s * 0.130))
        P.append(rbox('girdle', x0, x1, -0.31, 0.31, -0.082, -0.064, B, 0.004))
        for yb in BEARINGS:
            x0, x1 = sorted((s * 0.110, s * 0.128))
            P.append(rbox('rib', x0, x1, yb - 0.006, yb + 0.006, -0.068, 0.10, B, 0.003))
        x0, x1 = sorted((s * 0.112, s * 0.165))
        P.append(rbox('mount', x0, x1, 0.0, 0.09, -0.06, 0.06, B, 0.005))
        P.append(cyl('mount_rubber', (s * 0.163, 0.045, 0.0), (s * 0.195, 0.045, 0.0), 0.034, B, S(24)))
        if FINE():
            for yc in (-0.144, -0.048, 0.048, 0.144):                                     # core plugs
                P.append(cyl('core_plug', (s * 0.119, yc, 0.125), (s * 0.1235, yc, 0.125), 0.015, B, 20))
            for yb in BEARINGS[1:-1]:                                                      # girdle bolts
                P.append(cyl('gbolt', (s * 0.122, yb, -0.0835), (s * 0.122, yb, -0.0905), 0.0065, B, 6))
    P.append(rbox('sump_upper', -0.112, 0.112, -0.30, 0.28, -0.15, -0.075, B, 0.008))
    P.append(rbox('sump_pan', -0.10, 0.10, -0.06, 0.27, -0.215, -0.142, B, 0.012))
    if FINE():
        for s in (-1, 1):
            for yf in (-0.24, -0.16, -0.08, 0.0, 0.08, 0.16, 0.24):
                x0, x1 = sorted((s * 0.108, s * 0.117))
                P.append(rbox('fin', x0, x1, yf - 0.003, yf + 0.003, -0.145, -0.085, B, 0.0015))
            for yb in (-0.27, -0.18, -0.09, 0.0, 0.09, 0.18, 0.25):                        # sump flange bolts
                P.append(cyl('sbolt', (s * 0.105, yb, -0.1395), (s * 0.105, yb, -0.1455), 0.0055, B, 6))
        P.append(cyl('drain', (0.03, 0.20, -0.214), (0.03, 0.20, -0.225), 0.009, B, 6))
        P.append(cyl('knock_f', (0.120, 0.144, 0.02), (0.136, 0.144, 0.02), 0.012, B, 16))  # knock sensors (estimate)
        P.append(cyl('knock_r', (0.120, -0.144, 0.02), (0.136, -0.144, 0.02), 0.012, B, 16))
        P.append(cyl('oil_sender', (-0.119, 0.22, 0.03), (-0.140, 0.22, 0.03), 0.010, B, 12))
    P.append(prism('bell_face' + sfx, rrect(-0.17, 0.17, -0.17, 0.17, 0.045, S(6)), BELL_Y, -0.333, B))
    d = Vector((-0.857, 0, -0.514)); o0 = Vector((-0.110, 0.17, 0.0))
    P.append(cyl('filter_boss', o0, o0 + 0.03 * d, 0.034, B, S(32)))
    P.append(cyl('filter', o0 + 0.03 * d, o0 + 0.12 * d, 0.040, B, S(32)))
    if FINE(): P.append(cyl('filter_band', o0 + 0.10 * d, o0 + 0.115 * d, 0.0415, B, 32))
    P.append(rbox('alt_bracket', 0.112, 0.17, 0.24, 0.30, -0.06, 0.02, B, 0.004))
    # starter motor, intake side at the bellhousing (estimate), with its solenoid
    P.append(cyl('starter', (0.150, -0.330, -0.075), (0.150, -0.215, -0.075), 0.040, B, S(32)))
    P.append(cyl('starter_nose', (0.150, -0.215, -0.075), (0.150, -0.195, -0.075), 0.030, B, S(24)))
    P.append(cyl('solenoid', (0.150, -0.322, -0.020), (0.150, -0.245, -0.020), 0.020, B, S(24)))
    P.append(rbox('starter_flange', 0.112, 0.195, -0.333, -0.322, -0.12, -0.03, B, 0.004))
    # dipstick tube, exhaust side, up past the head (estimate)
    P.append(tube('dipstick', [(-0.112, 0.05, -0.10), (-0.135, 0.05, -0.02), (-0.150, 0.065, 0.15), (-0.152, 0.075, DECK + 0.10)],
                  0.0045, B, 8, 10))
    P.append(cyl('dip_handle', (-0.152, 0.075, DECK + 0.10), (-0.152, 0.075, DECK + 0.112), 0.010, B, S(12)))
    P.append(cyl('oil_cooler', o0 + 0.012 * d, o0 + 0.034 * d, 0.046, B, S(32)))   # sandwich plate under the filter
    if FINE():
        for k in range(12):                                     # bellhousing bolts
            a = 2 * math.pi * (k + 0.5) / 12
            bx, bz = 0.150 * math.cos(a), 0.150 * math.sin(a)
            P.append(cyl('bell_bolt', (bx, -0.333, bz), (bx, -0.326, bz), 0.0065, B, 6))
        for k in range(8):                                      # filter grip flutes
            a = 2 * math.pi * k / 8; e1 = Vector((0, 1, 0)); e2 = d.cross(e1)
            off = 0.0405 * (math.cos(a) * e1 + math.sin(a) * e2)
            P.append(cyl('flute', o0 + 0.105 * d + off, o0 + 0.118 * d + off, 0.0035, B, 8))
        for s in (-1, 1):                                       # mount bolts and pad studs
            for yb in (0.015, 0.075):
                P.append(cyl('mbolt', (s * 0.165, yb, 0.045), (s * 0.172, yb, 0.045), 0.006, B, 6))
                P.append(cyl('mbolt', (s * 0.165, yb, -0.045), (s * 0.172, yb, -0.045), 0.006, B, 6))
        P.append(cyl('oil_press', (-0.119, 0.12, -0.02), (-0.142, 0.12, -0.02), 0.011, B, 12))
        P.append(cyl('starter_term', (0.170, -0.255, 0.0), (0.170, -0.255, 0.012), 0.005, B, 8))
        for yb in BEARINGS:                                     # main-cap bolt bosses on the girdle underside
            for s in (-1, 1):
                P.append(cyl('main_boss', (s * 0.060, yb, -0.082), (s * 0.060, yb, -0.090), 0.010, B, 10))
    P.append(rbox('ps_bracket', -0.17, -0.112, 0.24, 0.30, -0.09, -0.01, B, 0.004))
    return node('block' + sfx, P, (0, 0, 0), 'block', {'drive': 'static'}, lod=LOD)

def build_head(sfx):
    H = M['head']; P = []
    head = rbox('head_main' + sfx, -0.125, 0.125, -0.315, 0.315, DECK + 0.0015, HT, H, 0.004)
    for i in range(1, 7):
        bool_diff(head, cyl(f'chamber{i}', (0, ycyl(i), DECK - 0.002), (0, ycyl(i), DECK + 0.018), BORE / 2 * 0.98, None, S(48)))
    P.append(head)
    gasket = rbox('head_gasket', -0.118, 0.118, -0.31, 0.31, DECK - 0.0025, DECK + 0.0025, H, 0.001)
    for i in range(1, 7):
        bool_diff(gasket, cyl(f'gbore{i}', (0, ycyl(i), DECK - 0.01), (0, ycyl(i), DECK + 0.01), BORE / 2, None, S(48)))
    P.append(gasket)
    for s in (-1, 1):
        for yb in BEARINGS[1:-1]:
            x0, x1 = sorted((s * 0.120, s * 0.131))
            P.append(rbox('hrib', x0, x1, yb - 0.006, yb + 0.006, DECK + 0.008, HT - 0.012, H, 0.003))
        x0, x1 = sorted((s * 0.118, s * 0.128))
        P.append(rbox('lip', x0, x1, -0.312, 0.312, HT - 0.016, HT - 0.0035, H, 0.003))
    P.append(rbox('eye_r', 0.098, 0.106, -0.31, -0.27, HT - 0.03, HT + 0.06, H, 0.003))
    P.append(rbox('eye_f', -0.106, -0.098, 0.27, 0.31, HT - 0.03, HT + 0.05, H, 0.003))
    P.append(cyl('water_outlet', (0.122, 0.29, DECK + 0.06), (0.15, 0.32, DECK + 0.06), 0.022, H, S(24)))
    P.append(cyl('water_neck', (0.15, 0.32, DECK + 0.06), (0.15, 0.345, DECK + 0.06), 0.018, H, S(24)))
    P.append(cyl('heater_outlet', (0.10, -0.312, DECK + 0.07), (0.10, -0.34, DECK + 0.07), 0.011, H, S(16)))
    # crank angle sensor on the exhaust-cam end of the front cover (R2)
    P.append(cyl('cas', (-CAM_X, 0.382, CAM_Z), (-CAM_X, 0.41, CAM_Z), 0.042, H, S(32)))
    P.append(cyl('cas_cap', (-CAM_X, 0.41, CAM_Z), (-CAM_X, 0.418, CAM_Z), 0.028, H, S(24)))
    if FINE():
        P.append(rbox('cas_plug', -CAM_X - 0.012, -CAM_X + 0.012, 0.39, 0.41, CAM_Z - 0.062, CAM_Z - 0.038, H, 0.002))
    # aluminium accessories: water pump housing, alternator (intake side, low), PS pump and reservoir (exhaust side)
    P.append(cyl('wp_housing', (0.09, 0.30, 0.11), (0.09, 0.347, 0.11), 0.042, H, S(32)))
    P.append(cyl('alternator', (0.185, 0.25, -0.02), (0.185, 0.335, -0.02), 0.062, H, S(40)))
    P.append(cyl('alt_nose', (0.185, 0.335, -0.02), (0.185, 0.350, -0.02), 0.040, H, S(32)))
    if FINE():
        for k in range(4):
            yb = 0.262 + 0.018 * k
            P.append(cyl('alt_band', (0.185, yb, -0.02), (0.185, yb + 0.006, -0.02), 0.0645, H, 40))
        for k in range(12):                                     # cooling fan behind the pulley
            a = 2 * math.pi * k / 12
            fb = box('alt_fan', -0.0015, 0.0015, 0.338, 0.348, 0.018, 0.050, H)
            fb.data.transform(Matrix.Translation((0.185, 0, -0.02)) @ Matrix.Rotation(a, 4, 'Y'))
            P.append(fb)
        P.append(cyl('alt_term', (0.185 + 0.045, 0.25, 0.01), (0.185 + 0.045, 0.235, 0.01), 0.006, H, 8))
    # thermostat housing and sensors on the outlet (estimate)
    P.append(cyl('thermo_housing', (0.135, 0.255, DECK + 0.06), (0.135, 0.29, DECK + 0.06), 0.026, H, S(24)))
    if FINE():
        P.append(cyl('temp_sender', (0.135, 0.27, DECK + 0.083), (0.135, 0.27, DECK + 0.098), 0.007, H, 10))
        P.append(cyl('temp_sensor', (0.150, 0.275, DECK + 0.075), (0.162, 0.275, DECK + 0.086), 0.006, H, 10))
        for s in (-1, 1):                                       # head bolt heads visible along the deck sides
            for yb in BEARINGS:
                P.append(cyl('hbolt', (s * 0.1255, yb + 0.02, DECK + 0.030), (s * 0.1325, yb + 0.02, DECK + 0.030), 0.0065, H, 6))
        for k in range(6):                                      # side cast plugs (cam journal bores)
            y = ycyl(k + 1)
            for s in (-1, 1):
                P.append(cyl('cam_plug', (s * 0.124, y, CAM_Z - 0.02), (s * 0.129, y, CAM_Z - 0.02), 0.009, H, 12))
        P.append(rbox('cas_bracket', -CAM_X - 0.045, -CAM_X - 0.030, 0.382, 0.395, CAM_Z - 0.02, CAM_Z + 0.02, H, 0.002))
    P.append(cyl('ps_pump', (-0.15, 0.27, -0.05), (-0.15, 0.335, -0.05), 0.045, H, S(32)))
    P.append(cyl('ps_reservoir', (-0.15, 0.29, 0.0), (-0.15, 0.29, 0.05), 0.026, H, S(24)))
    P.append(cyl('ps_cap', (-0.15, 0.29, 0.05), (-0.15, 0.29, 0.058), 0.020, H, S(20)))
    if FINE():
        P.append(cyl('ps_fit1', (-0.19, 0.30, -0.04), (-0.205, 0.30, -0.04), 0.007, H, 10))
        P.append(cyl('ps_fit2', (-0.15, 0.31, -0.005), (-0.15, 0.31, 0.012), 0.006, H, 10))
    return node('head' + sfx, P, (0, 0, 0), 'head', {'drive': 'static'}, lod=LOD)

def build_covers(sfx):
    C = M['cover']; P = []
    for s in (-1, 1):
        x0, x1 = sorted((s * 0.028, s * 0.112))
        P.append(rbox('camcover', x0, x1, -0.300, 0.300, HT - 0.002, HT + 0.048, C, 0.016))
        x0, x1 = sorted((s * 0.058, s * 0.082))
        P.append(rbox('cover_bead', x0, x1, -0.26, 0.26, HT + 0.044, HT + 0.052, C, 0.003))
        if FINE():
            for yb in (-0.27, -0.18, -0.09, 0.0, 0.09, 0.18, 0.27):
                P.append(cyl('cbolt', (s * 0.100, yb, HT + 0.030), (s * 0.100, yb, HT + 0.046), 0.0055, C, 8))
                P.append(cyl('cwasher', (s * 0.100, yb, HT + 0.034), (s * 0.100, yb, HT + 0.0395), 0.0085, C, 12))
    if FINE():
        for s in (-1, 1):   # cast fins along the cam covers' outer flanks
            for k in range(9):
                yb = -0.24 + 0.06 * k
                x0, x1 = sorted((s * 0.106, s * 0.115))
                P.append(rbox('cfin', x0, x1, yb - 0.003, yb + 0.003, HT + 0.004, HT + 0.036, C, 0.0012))
    # upper timing-belt cover round the two cam pulleys, red with the cast "RB26" (R2)
    r = 0.075; zc = CAM_Z; a_j = math.degrees(math.acos(CAM_X / r)); n = S(16)
    poly = [(-0.123, 0.18), (0.123, 0.18)]
    poly += [(CAM_X + r * math.cos(math.radians(a)), zc + r * math.sin(math.radians(a)))
             for a in [180 - a_j - (180 - a_j) * k / n for k in range(n + 1)][::-1]]
    poly += [(-CAM_X + r * math.cos(math.radians(a)), zc + r * math.sin(math.radians(a)))
             for a in [a_j + (180 - a_j) * k / n for k in range(1, n + 1)]]   # k from 1: the arcs meet at x = 0 (R32 L-A2)
    P.append(prism('belt_cover_upper', poly, 0.306, 0.385, C))
    if FINE():
        rot = Matrix(((-1, 0, 0, 0), (0, 0, 1, 0), (0, 1, 0, 0), (0, 0, 0, 1)))
        P.append(text3d('rb26_text', 'RB26', Matrix.Translation((0.045, 0.385, 0.305)) @ rot, 0.034, 0.0018, C))
        for xb, zb in ((-0.115, 0.19), (0.115, 0.19), (0.0, 0.345)):
            P.append(cyl('ubolt', (xb, 0.384, zb), (xb, 0.392, zb), 0.005, C, 8))
    return node('covers' + sfx, P, (0, 0, 0), 'cover', {'drive': 'static'}, lod=LOD)

def build_coil_cover(sfx):
    K = M['coil_cover']; P = []
    P.append(rbox('coil_plate' + sfx, -0.040, 0.040, -0.265, 0.265, HT + 0.030, HT + 0.054, K, 0.006))
    for i in range(1, 7):
        y = ycyl(i)
        P.append(cyl('coil', (0, y, HT - 0.015), (0, y, HT + 0.032), 0.017, K, S(20)))
        if FINE():
            P.append(rbox('coil_plug', 0.012, 0.034, y - 0.010, y + 0.010, HT + 0.012, HT + 0.028, K, 0.002))
            P.append(tube('ign_branch', [(0.034, y, HT + 0.020), (0.040, y + 0.012, HT + 0.024), (0.045, y + 0.030, HT + 0.026)],
                          0.0035, K, 6, 4))
    if FINE():
        P.append(tube('ign_harness', [(0.045, -0.26, HT + 0.026), (0.045, 0.0, HT + 0.026), (0.045, 0.27, HT + 0.026),
                                      (0.040, 0.31, HT + 0.032)], 0.005, K, 8, 6))
        for yb in (-0.25, 0.25):
            for xb in (-0.028, 0.028):
                P.append(cyl('pbolt', (xb, yb, HT + 0.050), (xb, yb, HT + 0.058), 0.005, K, 8))
        for s in (-1, 1):   # the plate's raised edge strips
            x0, x1 = sorted((s * 0.030, s * 0.036))
            P.append(rbox('plate_rib', x0, x1, -0.25, 0.25, HT + 0.052, HT + 0.057, K, 0.002))
    P.append(cyl('oil_cap', (0.07, 0.22, HT + 0.035), (0.07, 0.22, HT + 0.064), 0.022, K, S(24)))
    if FINE():
        P.append(rbox('oil_cap_grip', 0.058, 0.082, 0.217, 0.223, HT + 0.062, HT + 0.070, K, 0.002))
    return node('coil_cover' + sfx, P, (0, 0, 0), 'coil_cover', {'drive': 'static'}, lod=LOD)

def build_front_drive(sfx):
    D = M['drive']; P = []
    P.append(prism('belt_cover_lower' + sfx, rrect(-0.11, 0.11, -0.065, 0.178, 0.03, S(4)), 0.306, 0.343, D))
    P += pulley('wp_pulley', (0.09, 0.11), 0.347, 0.380, 0.062, D)
    P.append(cyl('wp_hub', (0.09, 0.380, 0.11), (0.09, 0.388, 0.11), 0.022, D, S(24)))
    P += pulley('alt_pulley', (0.185, -0.02), 0.350, 0.372, 0.030, D, 3, 32)
    P += pulley('ps_pulley', (-0.15, -0.05), 0.335, 0.360, 0.052, D, 3, 40)
    P.append(belt('belt', [(0.0, 0.0, 0.075), (0.09, 0.11, 0.062), (0.185, -0.02, 0.030)], 0.350, 0.370, 0.005, D))
    P.append(belt('ps_belt', [(0.0, 0.0, 0.070), (-0.15, -0.05, 0.052)], 0.337, 0.349, 0.004, D))
    P += pulley('idler', (0.07, -0.085), 0.350, 0.370, 0.022, D, 2, 32)            # tensioner idler (estimate)
    P.append(rbox('tensioner_arm', 0.06, 0.14, 0.344, 0.350, -0.095, -0.075, D, 0.003))
    if FINE():
        for k in range(10):   # cast ribs across the lower timing cover
            zr = -0.05 + 0.022 * k
            P.append(rbox('lrib', -0.10, -0.02, 0.342, 0.346, zr - 0.002, zr + 0.002, D, 0.001))
        P.append(cyl('idler_bolt', (0.07, 0.370, -0.085), (0.07, 0.376, -0.085), 0.007, D, 6))
    if FINE():
        for k in range(4):
            a = 2 * math.pi * k / 4 + 0.4
            P.append(cyl('wp_bolt', (0.09 + 0.014 * math.cos(a), 0.388, 0.11 + 0.014 * math.sin(a)),
                         (0.09 + 0.014 * math.cos(a), 0.394, 0.11 + 0.014 * math.sin(a)), 0.004, D, 6))
        for xb, zb in ((-0.095, -0.05), (0.095, -0.05), (-0.095, 0.16), (0.095, 0.16)):
            P.append(cyl('lbolt', (xb, 0.342, zb), (xb, 0.350, zb), 0.005, D, 8))
    return node('front_drive' + sfx, P, (0, 0, 0), 'drive', {'drive': 'static'}, lod=LOD)

def build_hoses(sfx):
    Hs = M['hose']; P = []
    P.append(tube('breather', [(0.07, 0.27, HT + 0.040), (0.065, 0.31, HT + 0.068), (0.0, 0.325, HT + 0.080),
                               (-0.065, 0.31, HT + 0.068), (-0.07, 0.27, HT + 0.040)], 0.010, Hs, 12, 10))
    for s in (-1, 1):
        P.append(cyl('breather_nip', (s * 0.07, 0.27, HT + 0.030), (s * 0.07, 0.27, HT + 0.046), 0.013, Hs, S(16)))
    P.append(tube('rad_hose', [(0.15, 0.338, DECK + 0.06), (0.152, 0.42, DECK + 0.05), (0.165, 0.475, DECK + 0.01),
                               (0.17, 0.525, DECK - 0.02)], 0.018, Hs, 12, 8))
    P.append(tube('heater_hose', [(0.10, -0.335, DECK + 0.07), (0.10, -0.338, DECK + 0.02), (0.13, -0.338, DECK - 0.04)],
                  0.010, Hs, 10, 6))
    # compressor inlet elbows (rubber), stubs toward the air filter (estimate)
    for name, ty in TURBO_Y.items():
        if name == 'front':
            pts = [(TX, ty + 0.123, TZ), (TX, ty + 0.17, TZ + 0.005), (TX - 0.04, ty + 0.22, TZ + 0.02)]
        else:
            pts = [(TX, ty + 0.123, TZ), (TX - 0.02, ty + 0.15, TZ - 0.005), (TX - 0.10, ty + 0.17, TZ - 0.01)]
        P.append(tube('inlet_elbow', pts, 0.040, Hs, 16, 8))
    # charge-pipe couplers: at the plenum inlet and at the intercooler stubs
    P.append(cyl('cp_coupler_plenum', (0.235, 0.333, DECK + 0.165), (0.236, 0.362, DECK + 0.163), 0.036, Hs, S(24)))
    if FINE():
        for p, d, r in (((0.15, 0.345, DECK + 0.06), (0, 1, 0), 0.018), ((0.17, 0.52, DECK - 0.017), (0.08, 1, -0.5), 0.018),
                        ((0.236, 0.338, DECK + 0.165), (0, 1, 0), 0.036), ((0.236, 0.357, DECK + 0.164), (0, 1, 0), 0.036)):
            P.append(clamp('clamp', p, d, r, Hs))
        P.append(tube('loom', [(0.122, -0.29, HT + 0.006), (0.122, 0.0, HT + 0.006), (0.122, 0.29, HT + 0.006),
                               (0.10, 0.34, HT + 0.012), (0.06, 0.36, HT + 0.02)], 0.007, Hs, 8, 6))
        for i in range(1, 7):
            y = ycyl(i)
            P.append(tube('loom_br', [(0.122, y + 0.02, HT + 0.006), (0.135, y + 0.02, HT - 0.004), (0.145, y + 0.018, DECK + 0.135)],
                          0.003, Hs, 6, 4))
        # vacuum lines: plenum to the fuel pressure regulator; compressor housing to each wastegate actuator
        P.append(tube('vac_fpr', [(0.20, 0.25, DECK + 0.135), (0.18, 0.31, DECK + 0.14), (0.150, 0.345, DECK + 0.142)],
                      0.003, Hs, 6, 6))
        for name, ty in TURBO_Y.items():
            P.append(tube('vac_wg', [(TX - 0.045, ty + 0.072, TZ + 0.045), (TX - 0.075, ty + 0.06, TZ + 0.05),
                                     (TX - 0.085, ty + 0.037, TZ + 0.022)], 0.003, Hs, 6, 6))
        P.append(tube('bypass', [(0.09, 0.30, 0.075), (0.12, 0.28, 0.06), (0.135, 0.255, DECK + 0.03), (0.135, 0.255, DECK + 0.036)],
                      0.008, Hs, 10, 8))
        P.append(tube('fuel_hose', [(0.17, 0.40, DECK + 0.05), (0.18, 0.46, DECK + 0.0), (0.19, 0.50, DECK - 0.05)], 0.0055, Hs, 8, 6))
        P.append(tube('fuel_ret_hose', [(0.14, 0.42, DECK + 0.05), (0.145, 0.47, DECK + 0.0), (0.15, 0.51, DECK - 0.05)], 0.005, Hs, 8, 6))
        P.append(tube('harness_low', [(0.122, -0.30, 0.04), (0.124, -0.10, 0.04), (0.124, 0.10, 0.04), (0.126, 0.22, 0.03),
                                      (0.135, 0.144, 0.02)], 0.006, Hs, 8, 8))
        for p in ((0.135, -0.144, 0.02), (0.162, 0.275, DECK + 0.086), (0.170, -0.255, 0.012), (-0.142, 0.12, -0.02)):
            P.append(rbox('connector', p[0] - 0.007, p[0] + 0.007, p[1] - 0.008, p[1] + 0.008, p[2] - 0.006, p[2] + 0.006, Hs, 0.0015))
        for k in range(5):   # harness tape clips
            yb = -0.25 + 0.115 * k
            P.append(cyl('hclip', (0.124, yb - 0.004, 0.04), (0.124, yb + 0.004, 0.04), 0.0078, Hs, 12))
        P.append(tube('vac_booster', [(0.25, -0.288, DECK + 0.185), (0.25, -0.32, DECK + 0.19), (0.25, -0.335, DECK + 0.17)],
                      0.005, Hs, 8, 6))
    return node('hoses' + sfx, P, (0, 0, 0), 'hose', {'drive': 'static'}, lod=LOD)

def build_intake(sfx):
    I = M['intake']; P = []
    P.append(rbox('in_flange' + sfx, 0.122, 0.134, -0.30, 0.30, DECK + 0.040, DECK + 0.112, I, 0.003))
    for i in range(1, 7):
        y = ycyl(i)
        P.append(tube('runner', [(0.13, y, DECK + 0.075), (0.155, y, DECK + 0.083), (0.178, y, DECK + 0.102)], 0.021, I, 16, 6))
        a, b = Vector((0.176, y, DECK + 0.100)), Vector((0.208, y, DECK + 0.140))
        P.append(cyl('itb', a, b, 0.026, I, S(24)))
        for e in (a, b):
            d = (b - a).normalized() * 0.004
            P.append(cyl('itb_fl', e - d, e + d, 0.034, I, 4))
        P.append(cyl('itb_boss', (0.192, y - 0.030, DECK + 0.121), (0.192, y + 0.030, DECK + 0.121), 0.008, I, S(12)))
        if FINE():
            P.append(cyl('injector', (0.150, y + 0.018, DECK + 0.122), (0.143, y + 0.018, DECK + 0.086), 0.007, I, 10))
            P.append(rbox('inj_plug', 0.152, 0.166, y + 0.012, y + 0.024, DECK + 0.118, DECK + 0.130, I, 0.0015))
            for dz in (0.052, 0.098):                                                    # flange nuts
                P.append(cyl('in_nut', (0.134, y + 0.032, DECK + dz), (0.141, y + 0.032, DECK + dz), 0.0065, I, 6))
            P.append(rbox('lever', 0.186, 0.198, y + 0.030, y + 0.034, DECK + 0.112, DECK + 0.136, I, 0.001))
    if FINE():
        P.append(cyl('fuel_rail', (0.150, -0.29, DECK + 0.128), (0.150, 0.33, DECK + 0.128), 0.0095, I, 12))
        P.append(cyl('fpr', (0.150, 0.33, DECK + 0.128), (0.150, 0.355, DECK + 0.128), 0.016, I, 16))
        P.append(cyl('throttle_shaft', (0.192, -0.30, DECK + 0.121), (0.192, 0.315, DECK + 0.121), 0.004, I, 8))
        P.append(cyl('throttle_lever', (0.192, 0.315, DECK + 0.121), (0.192, 0.322, DECK + 0.121), 0.022, I, 16))
        P.append(rbox('cable_bracket', 0.20, 0.215, 0.30, 0.335, DECK + 0.10, DECK + 0.15, I, 0.002))
        P.append(rbox('tps', 0.18, 0.205, -0.322, -0.300, DECK + 0.108, DECK + 0.136, I, 0.003))
        P.append(rbox('tps_plug', 0.183, 0.200, -0.330, -0.320, DECK + 0.114, DECK + 0.128, I, 0.0015))
        P.append(cyl('balance_tube', (0.205, -0.27, DECK + 0.108), (0.205, 0.27, DECK + 0.108), 0.0055, I, 10))
        P.append(tube('fuel_feed', [(0.150, 0.33, DECK + 0.128), (0.165, 0.36, DECK + 0.10), (0.17, 0.40, DECK + 0.05)], 0.004, I, 6, 6))
        P.append(tube('fuel_ret', [(0.150, 0.355, DECK + 0.128), (0.140, 0.38, DECK + 0.10), (0.14, 0.42, DECK + 0.05)], 0.0035, I, 6, 6))
        for i in range(1, 7):
            y = ycyl(i)
            P.append(cyl('bal_nip', (0.205, y, DECK + 0.108), (0.196, y, DECK + 0.112), 0.003, I, 8))
            for k in range(3):   # runner cast ribs
                t = (k + 1) / 4
                P.append(cyl('rrib', (0.13 + 0.045 * t, y - 0.0015, DECK + 0.075 + 0.025 * t), (0.13 + 0.045 * t, y + 0.0015, DECK + 0.075 + 0.025 * t),
                             0.0235, I, 20))
    return node('intake_runners' + sfx, P, (0, 0, 0), 'intake', {'drive': 'static'}, lod=LOD)

def build_plenum(sfx):
    I = M['intake']; P = []
    P.append(rbox('plenum_body' + sfx, 0.172, 0.300, -0.29, 0.29, DECK + 0.135, DECK + 0.200, I, 0.022))
    P.append(rbox('plenum_base', 0.180, 0.240, -0.29, 0.29, DECK + 0.128, DECK + 0.145, I, 0.004))
    P.append(cyl('plenum_neck', (0.235, 0.27, DECK + 0.165), (0.235, 0.335, DECK + 0.165), 0.040, I, S(32)))
    P.append(cyl('plenum_inlet_fl', (0.235, 0.325, DECK + 0.165), (0.235, 0.337, DECK + 0.165), 0.050, I, S(32)))
    P.append(cyl('aac_valve', (0.295, -0.15, DECK + 0.160), (0.328, -0.15, DECK + 0.160), 0.020, I, S(20)))  # idle valve (estimate)
    if FINE():
        for yr in (-0.24, -0.144, -0.048, 0.048, 0.144, 0.24):
            P.append(rbox('prib', 0.19, 0.285, yr - 0.004, yr + 0.004, DECK + 0.196, DECK + 0.206, I, 0.002))
        for yb in (-0.27, -0.09, 0.09, 0.27):
            P.append(cyl('pbolt', (0.182, yb, DECK + 0.145), (0.182, yb, DECK + 0.153), 0.005, I, 8))
        for yv in (0.20, 0.23, 0.26):                                                        # vacuum nipples
            P.append(cyl('vac_nip', (0.20, yv, DECK + 0.135), (0.20, yv, DECK + 0.120), 0.004, I, 8))
        P.append(cyl('booster_nip', (0.25, -0.285, DECK + 0.185), (0.25, -0.295, DECK + 0.185), 0.006, I, 10))
        P.append(rbox('aac_plug', 0.318, 0.334, -0.16, -0.14, DECK + 0.176, DECK + 0.188, I, 0.0015))
        for zr in (DECK + 0.150, DECK + 0.165, DECK + 0.180):   # cast ribs along the outer face
            P.append(rbox('srib', 0.296, 0.304, -0.27, 0.27, zr - 0.002, zr + 0.002, I, 0.001))
        P.append(cyl('iacv', (0.29, 0.12, DECK + 0.200), (0.29, 0.12, DECK + 0.224), 0.016, I, 16))   # air regulator (estimate)
        P.append(cyl('iacv_cap', (0.29, 0.12, DECK + 0.224), (0.29, 0.12, DECK + 0.230), 0.012, I, 16))
        for yb in (-0.18, 0.0, 0.18):
            P.append(cyl('pbolt2', (0.290, yb, DECK + 0.205), (0.290, yb, DECK + 0.211), 0.005, I, 8))
    return node('plenum' + sfx, P, (0.29, 0, DECK + 0.10), 'plenum', {'drive': 'pressure', 'signals': ['p_manifold']}, lod=LOD)

def build_charge(sfx):
    I = M['intake']; P = []
    z_run, x_run = DECK + 0.080, -0.274
    yf, yr = TURBO_Y['front'] + 0.065, TURBO_Y['rear'] + 0.065
    P.append(tube('cp_run' + sfx, [(x_run, yr, 0.21), (x_run, yr, z_run - 0.03), (x_run, yr + 0.03, z_run), (x_run, yf, z_run),
                             (x_run, 0.38, z_run - 0.012), (-0.272, 0.46, 0.12), (-0.27, 0.525, -0.06)], 0.026, I, 16, 10))
    P.append(tube('cp_front', [(x_run, yf, 0.21), (x_run, yf, z_run - 0.03), (x_run, yf + 0.03, z_run), (x_run, yf + 0.10, z_run - 0.003)],
                  0.026, I, 16, 8))
    P.append(cyl('cp_ic_stub', (-0.27, 0.521, -0.05), (-0.27, 0.530, -0.072), 0.030, I, S(24)))
    P.append(tube('cp_right', [(0.26, 0.53, -0.06), (0.255, 0.49, 0.10), (0.24, 0.43, DECK + 0.155), (0.236, 0.36, DECK + 0.164)],
                  0.032, I, 16, 10))
    P.append(cyl('cp_right_stub', (0.259, 0.521, -0.035), (0.26, 0.527, -0.055), 0.036, I, S(24)))
    if FINE():
        P.append(cyl('cp_bead_r', (0.2355, 0.366, DECK + 0.1635), (0.2357, 0.371, DECK + 0.1632), 0.0345, I, 24))
    return node('charge_pipe' + sfx, P, (0.29, -0.40, DECK + 0.10), 'charge_pipe', {'drive': 'pressure', 'signals': ['p_boost']}, lod=LOD)

def build_exhaust(sfx):
    X = M['exhaust']; P = []
    for name, ty in TURBO_Y.items():
        cyls = (1, 2, 3) if name == 'front' else (4, 5, 6)
        y0, y1 = min(ycyl(c) for c in cyls) - 0.042, max(ycyl(c) for c in cyls) + 0.042
        P.append(rbox('ex_flange', -0.134, -0.122, y0, y1, DECK + 0.025, DECK + 0.085, X, 0.003))
        coll = Vector((-0.195, ty, DECK - 0.002))
        for c in cyls:
            y = ycyl(c)
            P.append(tube('primary', [(-0.130, y, DECK + 0.055), (-0.158, y * 0.65 + ty * 0.35, DECK + 0.050),
                                      (-0.183, ty + (y - ty) * 0.25, DECK + 0.020), tuple(coll)], 0.017, X, 12, 6))
            if FINE():
                for dz in (0.035, 0.075):
                    P.append(cyl('ex_nut', (-0.134, y + 0.030, DECK + dz), (-0.141, y + 0.030, DECK + dz), 0.0065, X, 6))
        P.append(sphere('collector', coll, 0.030, X, 1.0, 1.6, 1.0, S(24), S(12)))
        prof_o = [(-0.128, DECK + 0.097), (-0.185, DECK + 0.097), (-0.205, DECK + 0.090), (-0.218, DECK + 0.076), (-0.226, DECK + 0.062)]
        prof_i = [(x + 0.002 * (1 if k > 1 else 0), z - 0.002) for k, (x, z) in enumerate(prof_o)]
        P.append(prism('shield', prof_i + prof_o[::-1], y0 + 0.004, y1 - 0.004, X))
        if FINE():
            for yb in (y0 + 0.02, (y0 + y1) / 2, y1 - 0.02):
                P.append(cyl('sbolt', (-0.140, yb, DECK + 0.0965), (-0.140, yb, DECK + 0.104), 0.006, X, 8))
            for k in range(4):                                     # pressed beads across the shield top
                yb = y0 + (y1 - y0) * (k + 0.5) / 4
                P.append(rbox('sbead', -0.180, -0.150, yb - 0.006, yb + 0.006, DECK + 0.0965, DECK + 0.100, X, 0.0012))
        P.append(tube('downpipe', [(TX, ty - 0.035, TZ), (TX, ty - 0.075, TZ - 0.005), (TX, ty - 0.098, TZ - 0.04),
                                   (TX, ty - 0.10, TZ - 0.12)], 0.030, X, 16, 8))
        P.append(cyl('dp_flange', (TX, ty - 0.10, TZ - 0.115), (TX, ty - 0.10, TZ - 0.127), 0.045, X, S(24)))
        P.append(cyl('o2_sensor', (TX - 0.025, ty - 0.085, TZ - 0.03), (TX - 0.050, ty - 0.085, TZ - 0.025), 0.008, X, S(12)))
        if FINE():
            for k in range(4):
                a = 2 * math.pi * (k + 0.5) / 4
                P.append(cyl('dp_bolt', (TX + 0.038 * math.cos(a), ty - 0.10 + 0.038 * math.sin(a), TZ - 0.127),
                             (TX + 0.038 * math.cos(a), ty - 0.10 + 0.038 * math.sin(a), TZ - 0.135), 0.005, X, 6))
            P.append(tube('o2_lead', [(TX - 0.050, ty - 0.085, TZ - 0.025), (TX - 0.07, ty - 0.06, TZ + 0.01), (-0.24, ty - 0.03, DECK + 0.09)],
                          0.0025, X, 6, 6))
    return node('exhaust_manifold' + sfx, P, (0, 0, 0), 'exhaust', {'drive': 'static'}, lod=LOD)

def build_turbos(sfx):
    T = M['turbo']; P = []
    for name, ty in TURBO_Y.items():
        o, _, _ = scroll('turbine' + sfx, TX, TZ, ty - 0.020, 0.036, 0.050, 0.018, 0.028, 77.0, 320.0, T); P.append(o)
        P.append(cyl('turbine_hub', (TX, ty - 0.042, TZ), (TX, ty + 0.002, TZ), 0.036, T, S(32)))
        P.append(rbox('turbine_inlet', -0.214, -0.178, ty - 0.040, ty + 0.002, TZ + 0.012, TZ + 0.040, T, 0.004))
        P.append(cyl('chra', (TX, ty, TZ), (TX, ty + 0.045, TZ), 0.028, T, S(24)))
        o, ep, ed = scroll('compressor', TX, TZ, ty + 0.065, 0.040, 0.055, 0.017, 0.026, 160.0 + 330.0, -330.0, T)
        P.append(o)
        P.append(cyl('comp_outlet', ep - 0.004 * ed, ep + 0.045 * ed, 0.024, T, S(20)))
        P.append(cyl('comp_shroud', (TX, ty + 0.045, TZ), (TX, ty + 0.100, TZ), 0.046, T, S(40)))
        ring = cyl(f'cinlet_{name}', (TX, ty + 0.10, TZ), (TX, ty + 0.125, TZ), 0.038, T, S(40))
        bool_diff(ring, cyl(f'cinlet_cut_{name}', (TX, ty + 0.09, TZ), (TX, ty + 0.14, TZ), 0.033, None, S(40)))
        P.append(ring)
        P.append(cyl('wg_can', (TX - 0.085, ty + 0.000, TZ + 0.02), (TX - 0.085, ty + 0.035, TZ + 0.02), 0.022, T, S(24)))
        P.append(rbox('wg_bracket', TX - 0.075, TX - 0.055, ty + 0.005, ty + 0.03, TZ + 0.005, TZ + 0.035, T, 0.003))
        if FINE():
            P.append(cyl('vband_t', (TX, ty + 0.000, TZ), (TX, ty + 0.006, TZ), 0.040, T, 32))   # joint bands
            P.append(cyl('vband_c', (TX, ty + 0.042, TZ), (TX, ty + 0.048, TZ), 0.049, T, 32))
            for k in range(8):                                                                  # compressor cover bolts
                a = 2 * math.pi * k / 8
                bx, bz = TX + 0.043 * math.cos(a), TZ + 0.043 * math.sin(a)
                P.append(cyl('cbolt', (bx, ty + 0.099, bz), (bx, ty + 0.105, bz), 0.0035, T, 6))
            P.append(cyl('wg_rod', (TX - 0.085, ty + 0.0, TZ + 0.02), (TX - 0.085, ty - 0.035, TZ + 0.02), 0.003, T, 8))
            P.append(rbox('wg_arm', TX - 0.090, TX - 0.060, ty - 0.040, ty - 0.032, TZ + 0.012, TZ + 0.026, T, 0.001))
            P.append(tube('oil_feed', [(-0.126, ty + 0.03, DECK + 0.02), (-0.175, ty + 0.03, DECK + 0.01), (TX, ty + 0.025, TZ + 0.040)],
                          0.003, T, 6, 6))
            P.append(tube('oil_drain', [(TX, ty + 0.022, TZ - 0.026), (-0.215, ty + 0.03, TZ - 0.07), (-0.13, ty + 0.03, 0.06)],
                          0.007, T, 8, 6))
            for k in range(10):                                  # compressor housing cast fins
                a = math.radians(180 + 18 * k)
                fx, fz = TX + 0.050 * math.cos(a), TZ + 0.050 * math.sin(a)
                P.append(rbox('cfin', fx - 0.002, fx + 0.002, ty + 0.050, ty + 0.095, fz - 0.002, fz + 0.002, T, 0.0008))
            P.append(rbox('tplate', TX + 0.030, TX + 0.046, ty + 0.055, ty + 0.085, TZ + 0.028, TZ + 0.031, T, 0.001))
            for p in ((-0.175, ty + 0.03, DECK + 0.01), (TX, ty + 0.025, TZ + 0.040)):   # banjo fittings
                P.append(cyl('banjo', (p[0], p[1] - 0.006, p[2]), (p[0], p[1] + 0.006, p[2]), 0.007, T, 12))
            shield = scroll('tshield', TX, TZ, ty - 0.020, 0.036, 0.050, 0.033, 0.040, 120.0, 180.0, T, 16, 24)[0]
            P.append(shield)
            P.append(tube('water_line', [(TX + 0.02, ty + 0.03, TZ - 0.022), (-0.19, ty + 0.06, TZ - 0.05), (-0.128, ty + 0.06, 0.09)],
                          0.004, T, 6, 6))
    return node('turbo_housings' + sfx, P, (0, 0, 0), 'turbo', {'drive': 'static'}, lod=LOD)

BUILDERS = (('block', build_block), ('head', build_head), ('covers', build_covers), ('coil_cover', build_coil_cover),
            ('front_drive', build_front_drive), ('hoses', build_hoses), ('intake_runners', build_intake),
            ('plenum', build_plenum), ('charge_pipe', build_charge), ('exhaust_manifold', build_exhaust),
            ('turbo_housings', build_turbos))
STATIC = tuple(n for n, _ in BUILDERS)
STATIC_BUILD = True
for LOD, sfx in ((0, ''), (1, '_LOD1')):
    for nm, f in BUILDERS:
        o = f(sfx)
        assert o.name == nm + sfx, (o.name, nm + sfx)
        if LOD == 1:
            d = json.loads(o['vss']); d['lod0'] = nm; o['vss'] = json.dumps(d)
LOD = 0; STATIC_BUILD = False
assert not TMP, f'unparented parts left: {[o.name for o in TMP]}'

# ======================================================================================================
# Checks
# ======================================================================================================
bpy.context.view_layer.update()
report = {'task': 'ENG-001-ART5 (M6 detailed model: published valve angle and cam base circle, on ART4)', 'nodes': {}, 'checks': {}}
tris = {0: 0, 1: 0}; nonmanifold = {}; degenerate = {}; dup_edges = {}
for o in sorted(ROOT.children, key=lambda o: o.name):
    info = json.loads(o['vss'])
    entry = {'type': o.type, 'class': info.get('class', info.get('role')), 'lod': info.get('lod')}
    if o.type == 'MESH':
        me = o.data; me.calc_loop_triangles(); t = len(me.loop_triangles)
        for L in (0, 1):
            if info['lod'] in ('both', L): tris[L] += t
        bm = bmesh.new(); bm.from_mesh(me)
        nm = sum(1 for e in bm.edges if not e.is_manifold)
        # R32 L-A2: zero-area triangles and same-direction duplicate edges (two edges joining the same two positions)
        dg = sum(1 for lt in me.loop_triangles if lt.area < 1e-12)
        seen = {}
        for e in bm.edges:
            a, b = (tuple(round(c, 7) for c in v.co) for v in e.verts)
            key = (a, b) if a <= b else (b, a)
            seen[key] = seen.get(key, 0) + 1
        de = sum(c - 1 for c in seen.values() if c > 1)
        bm.free()
        entry.update(tris=t, nonmanifold_edges=nm, degenerate_tris=dg, duplicate_edges=de, materials=[m.name for m in me.materials])
        if nm: nonmanifold[o.name] = nm
        if dg: degenerate[o.name] = dg
        if de: dup_edges[o.name] = de
    report['nodes'][o.name] = entry
required = (['engine_origin', 'crank', 'cam_intake', 'cam_exhaust', 'turbo_wheel_front', 'turbo_wheel_rear', 'plenum', 'charge_pipe']
            + [f'{p}_{i}' for p in ('piston', 'rod', 'spark', 'port_in') for i in range(1, 7)]
            + [f'valve_{k}_{i}_{s}' for k in ('in', 'ex') for i in range(1, 7) for s in ('a', 'b')])
report['checks']['required_nodes_missing'] = [n for n in required if n not in report['nodes']]
report['checks']['lod1_pairs_missing'] = [n for n in STATIC if n not in report['nodes'] or n + '_LOD1' not in report['nodes']]
report['checks']['triangles_lod0'] = tris[0]
report['checks']['triangles_lod1'] = tris[1]
report['checks']['budget_ok'] = tris[0] <= 150000 and tris[1] <= 40000
report['checks']['nonmanifold_edges'] = nonmanifold
report['checks']['degenerate_tris'] = degenerate
report['checks']['duplicate_edges'] = dup_edges
report['checks']['materials_per_node_max'] = max(len(e.get('materials', [])) for e in report['nodes'].values())

# --- coincident opposite faces (R26 M-2): axis-aligned faces on the same plane, facing opposite ways, overlapping ---
def coplanar_opposite(objs, tol=1e-5, min_area=1e-7):
    buckets = {}
    for o in objs:
        mw = o.matrix_world; n3 = mw.to_3x3()
        for p in o.data.polygons:
            n = (n3 @ p.normal).normalized()
            ax = max(range(3), key=lambda i: abs(n[i]))
            if abs(n[ax]) < 0.99999: continue
            vs = [mw @ o.data.vertices[i].co for i in p.vertices]
            oth = [i for i in range(3) if i != ax]
            bb = (min(v[oth[0]] for v in vs), max(v[oth[0]] for v in vs), min(v[oth[1]] for v in vs), max(v[oth[1]] for v in vs))
            buckets.setdefault((ax, round(vs[0][ax] / tol)), []).append((1 if n[ax] > 0 else -1, bb, o.name))
    hits = []
    for (ax, c), faces in buckets.items():
        pos = [f for f in faces if f[0] > 0]; neg = [f for f in faces if f[0] < 0]
        for a in pos:
            for b in neg:
                w = min(a[1][1], b[1][1]) - max(a[1][0], b[1][0]); h = min(a[1][3], b[1][3]) - max(a[1][2], b[1][2])
                if w > 0 and h > 0 and w * h > min_area:
                    hits.append({'axis': 'xyz'[ax], 'plane_m': round(c * tol, 5), 'nodes': sorted({a[2], b[2]}), 'bbox_overlap_m2': round(w * h, 7)})
    return hits
for L, names in ((0, list(STATIC)), (1, [n + '_LOD1' for n in STATIC])):
    hits = coplanar_opposite([bpy.data.objects[n] for n in names])
    report['checks'][f'coplanar_opposite_faces_lod{L}'] = len(hits)
    report['checks'][f'coplanar_opposite_examples_lod{L}'] = hits[:10]

# --- posing, by the drive rules ---
def pose(theta):
    for i in range(1, 7):
        phi = phi_of(theta, i); y = ycyl(i); zp = pin_z(phi)
        bpy.data.objects[f'piston_{i}'].location = (0, y, zp)
        r = bpy.data.objects[f'rod_{i}']
        r.location = (0, y, zp); r.rotation_mode = 'XYZ'; r.rotation_euler = (0, rod_beta(phi), 0)
    for name, (seat, u, open_, dur, lmax, hr, i) in VALVES.items():
        bpy.data.objects[name].location = seat - lift(phi_of(theta, i), open_, dur, lmax) * u
    cr = bpy.data.objects['crank']; cr.rotation_mode = 'XYZ'; cr.rotation_euler = (0, SENSE * math.radians(theta), 0)
    for cn in ('cam_intake', 'cam_exhaust'):
        c = bpy.data.objects[cn]; c.rotation_mode = 'XYZ'; c.rotation_euler = (0, SENSE * math.radians(theta) / 2, 0)
    bpy.context.view_layer.update()

# mesh-side ring finders (R26 C-1: measure the meshes, not analytic points)
def ring_centre_world(o, centre_local, axis_idx, radius, band):
    """Centroid (world) of the vertices of `o` lying on a ring of `radius` about the axis through centre_local
    along local axis `axis_idx`, within `band` of centre_local along that axis."""
    pts = []
    for v in o.data.vertices:
        d = v.co - centre_local
        if abs(d[axis_idx]) > band: continue
        rr = math.sqrt(sum(d[k] ** 2 for k in range(3) if k != axis_idx))
        if abs(rr - radius) < 2e-5: pts.append(v.co.copy())
    if not pts: return None
    c = sum(pts, Vector()) / len(pts)
    return o.matrix_world @ c

THETAS = (0.0, 17.3, 90.0, 121.0, 250.0, 357.0, 433.5, 539.9, 700.0, 719.99)
worst = {'piston_m': 0.0, 'rod_bigend_mesh_vs_crankpin_mesh_m': 0.0, 'rod_smallend_mesh_vs_pin_m': 0.0,
         'valve_m': 0.0, 'valve_axis_deg': 0.0, 'crankpin_mesh_vs_oracle_m': 0.0, 'cam_nose_deg': 0.0}
crank_o = bpy.data.objects['crank']
for theta in THETAS:
    pose(theta)
    for i in range(1, 7):
        phi = phi_of(theta, i); y = ycyl(i)
        rest_pin = crankpin(phi_of(0.0, i), y)
        cp_mesh = ring_centre_world(crank_o, rest_pin, 1, 0.0225, 0.0125)
        rod = bpy.data.objects[f'rod_{i}']
        be_mesh = ring_centre_world(rod, Vector((0, 0, -ROD)), 1, 0.030, 0.0115)
        se_mesh = ring_centre_world(rod, Vector((0, 0, 0)), 1, 0.016, 0.0115)
        oracle = crankpin(phi, y)
        for key, val in (('crankpin_mesh_vs_oracle_m', (cp_mesh - oracle).length if cp_mesh else 1.0),
                         ('rod_bigend_mesh_vs_crankpin_mesh_m', (be_mesh - cp_mesh).length if (be_mesh and cp_mesh) else 1.0),
                         ('rod_smallend_mesh_vs_pin_m', (se_mesh - Vector((0, y, pin_z(phi)))).length if se_mesh else 1.0),
                         ('piston_m', abs(bpy.data.objects[f'piston_{i}'].matrix_world.translation.z - pin_z(phi)))):
            worst[key] = max(worst[key], val)
    for name, (seat, u, open_, dur, lmax, hr, i) in VALVES.items():
        # R32 L-A3: on the mesh: the head-face ring centroid against the rule, and the stem axis (head ring to bucket-top
        # ring) against the extras axis.
        want = seat - lift(phi_of(theta, i), open_, dur, lmax) * u
        vo = bpy.data.objects[name]; mw = vo.matrix_world
        _, dist = valve_axis(1 if '_in_' in name else -1)
        a_top = dist - CAM_BASE - VALVE_LASH
        head, top = [], []
        for v in vo.data.vertices:
            ax = v.co.dot(u); rr = (v.co - ax * u).length
            if abs(ax) < 1e-7 and abs(rr - hr) < 2e-5: head.append(v.co.copy())
            if abs(ax - a_top) < 1e-7 and abs(rr - BUCKET_R) < 2e-5: top.append(v.co.copy())
        if head and top:
            hc = mw @ (sum(head, Vector()) / len(head)); tc = mw @ (sum(top, Vector()) / len(top))
            worst['valve_m'] = max(worst['valve_m'], (hc - want).length)
            worst['valve_axis_deg'] = max(worst['valve_axis_deg'], math.degrees((tc - hc).angle(u)))
        else:
            worst['valve_m'] = 1.0
    for cn, side, open_, dur in (('cam_intake', 1, IVO, IDUR), ('cam_exhaust', -1, EVO, EDUR)):
        peak = open_ + dur / 2
        for i in range(1, 7):
            n0 = nose_angle(phi_of(0.0, i), peak, side)
            n = bpy.data.objects[cn].matrix_world.to_3x3() @ Vector((-math.sin(n0), 0, -math.cos(n0)))
            got = math.degrees(math.atan2(-n.x, -n.z)); want = math.degrees(nose_angle(phi_of(theta, i), peak, side))
            worst['cam_nose_deg'] = max(worst['cam_nose_deg'], abs(((got - want) + 180) % 360 - 180))
report['checks']['drive_rule_max_error'] = worst
report['checks']['drive_rule_within_v17'] = all(v <= 1e-5 for k, v in worst.items() if k.endswith('_m')) and worst['cam_nose_deg'] <= 1e-4 and worst['valve_axis_deg'] <= 1e-4

# rotation sense (R26 M-1): at theta = 17.3 deg the cylinder-1 crank pin, measured on the crank mesh, is on -X
pose(17.3)
cp1 = ring_centre_world(crank_o, crankpin(0.0, ycyl(1)), 1, 0.0225, 0.0125)
report['checks']['crankpin1_x_at_17p3deg_m'] = round(cp1.x, 6)
report['checks']['rotation_clockwise_seen_from_front'] = cp1.x < 0
# lobe over its valve (R26 L-3): at peak lift the nose direction equals -valve axis
lobe_err = 0.0
for side, open_, dur in ((1, IVO, IDUR), (-1, EVO, EDUR)):
    u, _ = valve_axis(side); want = Vector((-u.x, 0, -u.z))
    b = nose_angle(open_ + dur / 2, open_ + dur / 2, side); got = Vector((-math.sin(b), 0, -math.cos(b)))
    lobe_err = max(lobe_err, math.degrees(got.angle(want)))
report['checks']['lobe_vs_valve_axis_at_peak_deg'] = round(lobe_err, 9)
# R32 L-A1: lobe-to-bucket gap on the meshes, all 24 valves, 2 deg steps over 720 deg. Rays along the valve axis from
# the bucket top toward the cam, inside the bucket footprint (every 0.25 mm across the lobe, in the cam plane); the gap
# is the nearest lobe hit. ART5: with the OEM 16 mm base radius a flat follower cannot follow the lift law exactly
# (that needs base + h'' > 0, about 30 mm), so the largest convex lobe falls short near the nose; the user accepted a
# gap up to about 1.3 mm (2026-12-31) and the lead's stop line is 1.5 mm. Wanted: 0 <= gap <= 1.5 mm everywhere.
from mathutils.bvhtree import BVHTree
bvh = {}
for cn in ('cam_intake', 'cam_exhaust'):
    co_ = bpy.data.objects[cn]; bm = bmesh.new(); bm.from_mesh(co_.data)
    bvh[cn] = BVHTree.FromBMesh(bm); bm.free()
gap_lo, gap_hi, gap_where, misses = 1.0, -1.0, None, 0
per_valve = {}
# ART5 (R38): the authoritative gap is the lobe mesh's support along the valve axis: min over the lobe's vertices of
# (v - bucket top) . u, for vertices over the bucket face. Exact for a convex prism; the rays below miss the sharp nose
# corner and overestimate, so they are kept only as an upper-bound cross-check (ray_max).
lobe_verts = {}
for name, (seat, u, open_, dur, lmax, hr, i) in VALVES.items():
    cn = 'cam_intake' if '_in_' in name else 'cam_exhaust'
    vy = seat.y
    lobe_verts[name] = [v.co.copy() for v in bpy.data.objects[cn].data.vertices
                        if abs(v.co.y - vy) <= 0.0072 and (v.co.x ** 2 + v.co.z ** 2) ** 0.5 > 0.0125]
sup_lo, sup_hi, sup_where, ray_hi = 1.0, -1.0, None, -1.0
sup_valve = {}
for k in range(360):
    th = 2.0 * k
    pose(th)
    for name, (seat, u, open_, dur, lmax, hr, i) in VALVES.items():
        cn = 'cam_intake' if '_in_' in name else 'cam_exhaust'
        cam_o = bpy.data.objects[cn]; inv = cam_o.matrix_world.inverted(); inv3 = inv.to_3x3()
        _, dist = valve_axis(1 if '_in_' in name else -1)
        c = seat - lift(phi_of(th, i), open_, dur, lmax) * u
        top = c + (dist - CAM_BASE - VALVE_LASH) * u
        t = Vector((u.z, 0.0, -u.x))           # across the lobe, in the cam plane
        best = None
        for lat in [0.00025 * j for j in range(-61, 62)]:  # 0.25 mm steps across the 15.5 mm bucket radius
            for dy in (0.0,):                                # the lobe is a prism along the cam axis
                o = top + lat * t + Vector((0, dy, 0)) - 0.002 * u
                hit = bvh[cn].ray_cast(inv @ o, (inv3 @ u).normalized(), 0.03)
                if hit[0] is not None:
                    g = hit[3] - 0.002
                    best = g if best is None else min(best, g)
        mw = cam_o.matrix_world
        sup = min((mw @ q - top).dot(u) for q in lobe_verts[name] if abs((mw @ q - top).dot(t)) <= BUCKET_R)
        lo2, hi2 = sup_valve.get(name, (1.0, -1.0)); sup_valve[name] = (min(lo2, sup), max(hi2, sup))
        if sup < sup_lo: sup_lo, sup_where = sup, (name, th)
        sup_hi = max(sup_hi, sup)
        if best is None:
            misses += 1; continue
        ray_hi = max(ray_hi, best)
        lo_, hi_ = per_valve.get(name, (1.0, -1.0)); per_valve[name] = (min(lo_, best), max(hi_, best))
        if best < gap_lo: gap_lo, gap_where = best, (name, th)
        gap_hi = max(gap_hi, best)
report['checks']['lobe_to_bucket_gap_m'] = {'min': round(sup_lo, 6), 'max': round(sup_hi, 6), 'min_at': sup_where,
                                            'method': 'lobe mesh support along the valve axis (exact for a convex prism)',
                                            'ray_min': round(gap_lo, 6), 'ray_max': round(ray_hi, 6), 'ray_misses': misses,
                                            'cam_base_radius_m': CAM_BASE,
                                            'per_valve': {n: [round(a, 6), round(b, 6)] for n, (a, b) in sorted(sup_valve.items())}}
report['checks']['lobe_to_bucket_gap_ok'] = (misses == 0 and sup_lo >= -1e-6 and sup_hi <= 0.0015 and
                                             ray_hi >= sup_hi - 1e-6)   # 1e-6: float32 mesh; rays can only overestimate
report['checks']['valve_inclination_deg'] = round(math.degrees(PSI), 6)
report['checks']['valve_inclination_ok'] = abs(math.degrees(PSI) - 23.0) <= 0.25   # data/ rev .10, +-0.25 deg
# piston-to-valve clearance over 720 deg, 0.5 deg steps (valve head rim lowest point vs piston crown)
clear = 1.0
for k in range(1440):
    th = k * 0.5
    for name, (seat, u, open_, dur, lmax, hr, i) in VALVES.items():
        phi = phi_of(th, i); c = seat - lift(phi, open_, dur, lmax) * u
        clear = min(clear, (c.z - hr * math.sin(PSI)) - (pin_z(phi) + COMP_H))
report['checks']['piston_valve_clearance_min_m'] = round(clear, 6)
# ART5: in-head containment on the meshes, every 5 deg over 720 deg. Valve and bucket vertices above the deck must be
# inside the head (|x| <= head half-width, z <= head top); below the deck (an open valve head) inside the bore. Cam
# vertices must be inside the head block's outline. Counted as vertex samples outside.
HEAD_HW = 0.125
out_v, out_c, worst, worst_at = 0, 0, 0.0, None
for k in range(144):
    th = 5.0 * k
    pose(th)
    for name, (seat, u, open_, dur, lmax, hr, i) in VALVES.items():
        o = bpy.data.objects[name]; mw = o.matrix_world
        for v in o.data.vertices:
            w = mw @ v.co
            if w.z < DECK:
                e = math.hypot(w.x, w.y - ycyl(i)) - BORE / 2
            else:
                e = max(abs(w.x) - HEAD_HW, w.z - HT)
            if e > 0.0:
                out_v += 1
                if e > worst:
                    worst, worst_at = e, [name, th, round(w.x, 5), round(w.y - ycyl(i), 5), round(w.z - DECK, 5)]
    if k % 36 == 0:
        for cn in ('cam_intake', 'cam_exhaust'):
            o = bpy.data.objects[cn]; mw = o.matrix_world
            for v in o.data.vertices:
                w = mw @ v.co   # the shaft ends and the pulley stand outside the head by design (belt cover, rear)
                if abs(w.y) <= 0.315 and (abs(w.x) > HEAD_HW or w.z > HT):
                    out_c += 1
# ART5: adjacent valves (the pair of a cylinder, and the same side of neighbouring cylinders) never intersect, every
# 10 deg over 720 deg: triangle overlap of their world-space meshes (BVH), counted as overlapping triangle pairs.
vt_over, vt_worst = 0, None
side_lists = {}
for name, (seat, u, open_, dur, lmax, hr, i) in VALVES.items():
    side_lists.setdefault(('_in_' in name), []).append((i, name))
pairs = []
for lst in side_lists.values():
    for a_i, a_n in lst:
        for b_i, b_n in lst:
            if a_n < b_n and abs(a_i - b_i) <= 1:
                pairs.append((a_n, b_n))
for k in range(72):
    pose(10.0 * k)
    trees = {}
    for name in VALVES:
        o = bpy.data.objects[name]; mw = o.matrix_world; o.data.calc_loop_triangles()
        trees[name] = BVHTree.FromPolygons([mw @ v.co for v in o.data.vertices], [t.vertices[:] for t in o.data.loop_triangles])
    for a_n, b_n in pairs:
        ov = trees[a_n].overlap(trees[b_n])
        if ov:
            vt_over += len(ov); vt_worst = vt_worst or [a_n, b_n, 10.0 * k]
report['checks']['adjacent_valve_overlap'] = {'pairs': len(pairs), 'overlapping_triangle_pairs': vt_over,
                                              'first_at': vt_worst, 'ok': vt_over == 0}
report['checks']['in_head_containment'] = {'valve_vertex_samples_outside': out_v, 'cam_vertex_samples_outside': out_c,
                                           'worst_m': round(worst, 6), 'worst_at_name_deg_x_ybore_zdeck': worst_at, 'ok': out_v == 0 and out_c == 0}
pose(0.0)

# ---------- save (no window-manager state, uncompressed) and export ----------
blend_path = os.path.join(OUT, 'rb26_engine.blend')
ids = (set(bpy.data.scenes) | set(bpy.data.objects) | set(bpy.data.meshes) | set(bpy.data.materials) |
       set(bpy.data.collections))
bpy.data.libraries.write(blend_path, ids, path_remap='NONE', fake_user=False, compress=False)
glb = os.path.join(OUT, 'rb26_engine.glb')
bpy.ops.export_scene.gltf(filepath=glb, export_format='GLB', export_yup=True, export_extras=True, export_apply=True,
                          export_animations=False, export_cameras=False, export_lights=False)

saved_names = sorted(report['nodes'])
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=glb)
eng = bpy.data.objects.get('engine')
re_names = sorted(o.name for o in eng.children) if eng else []
report['checks']['glb_reimport_names_match'] = re_names == saved_names
report['checks']['glb_root_present'] = eng is not None
report['checks']['glb_extras_on_piston_1'] = 'vss' in bpy.data.objects['piston_1'] if 'piston_1' in bpy.data.objects else False
report['checks']['glb_bytes'] = os.path.getsize(glb)

# ---------- preview renders ----------
LOD1_NAMES = [n + '_LOD1' for n in STATIC]
VIEWS = {'stand': ((-1.55, 1.25, 1.20), LOD1_NAMES), 'intake': ((1.55, 1.25, 1.20), LOD1_NAMES),
         'internals': ((-1.55, 1.25, 1.20), list(STATIC) + LOD1_NAMES), 'lod1': ((-1.55, 1.25, 1.20), list(STATIC))}
pngs = []
for theta, view in [(t, v) for t in PREVIEW for v in VIEWS]:
    bpy.ops.wm.open_mainfile(filepath=blend_path)
    sc = bpy.context.scene
    pose(theta)
    cam_loc, hidden = VIEWS[view]
    for n in hidden: bpy.data.objects[n].hide_render = True
    for a in dir(sc.render):                       # R26 H-1: no render metadata (Blender stamps the file path)
        if a.startswith('use_stamp'):
            try: setattr(sc.render, a, False)
            except Exception: pass
    vt = [i.identifier for i in sc.view_settings.bl_rna.properties['view_transform'].enum_items]
    sc.view_settings.view_transform = 'AgX' if 'AgX' in vt else 'Filmic'
    sc.render.engine = 'BLENDER_EEVEE'
    sc.render.resolution_x, sc.render.resolution_y = 1600, 900
    try: sc.eevee.taa_render_samples = 64
    except Exception: pass
    w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True
    w.node_tree.nodes['Background'].inputs[0].default_value = (0.028, 0.030, 0.034, 1)
    bpy.data.objects['engine'].location = (0, 0, 0.62)
    bpy.ops.mesh.primitive_plane_add(size=30, location=(0, 0, 0))
    bpy.context.active_object.data.materials.append(mat('floor', (0.035, 0.037, 0.041), 0, 0.85))
    for nm_, loc, e, s, rot in (('key', (3.0, 3.0, 4.0), 260, 3.0, (40, 0, 135)), ('fill', (-3.5, 1.0, 2.5), 90, 4.0, (60, 0, -110)),
                                ('rim', (0.0, -4.0, 3.0), 120, 3.0, (-55, 0, 0))):
        l = bpy.data.lights.new(nm_, 'AREA'); l.energy = e; l.size = s
        lo = bpy.data.objects.new(nm_, l); lo.location = loc; lo.rotation_euler = [math.radians(a) for a in rot]
        sc.collection.objects.link(lo)
    cam = bpy.data.cameras.new('cam'); co = bpy.data.objects.new('cam', cam); sc.collection.objects.link(co); sc.camera = co
    co.location = cam_loc; cam.lens = 40
    co.rotation_euler = (Vector((0.0, -0.02, 0.62)) - co.location).to_track_quat('-Z', 'Y').to_euler()
    fl2 = bpy.data.lights.new('camfill', 'AREA'); fl2.energy = 70; fl2.size = 1.5
    fo2 = bpy.data.objects.new('camfill', fl2); fo2.location = co.location; fo2.rotation_euler = co.rotation_euler
    sc.collection.objects.link(fo2)
    out_png = os.path.join(OUT, f'rb26_preview_{view}_{int(round(theta))}.png')
    sc.render.filepath = out_png
    bpy.ops.render.render(write_still=True)
    privacy_check.strip_png(out_png); pngs.append(out_png)

rep_path = os.path.join(OUT, 'rb26_engine_build_report.json')
with open(rep_path, 'w', newline='\n') as f:
    json.dump(report, f, indent=2, sort_keys=True); f.write('\n')
# ---------- privacy scan of every output (R26 H-1) ----------
fails = {os.path.basename(p): m for p in [blend_path, glb, rep_path] + pngs for m in [privacy_check.scan(p, False)] if m}
report['checks']['privacy_failures'] = fails
with open(rep_path, 'w', newline='\n') as f:
    json.dump(report, f, indent=2, sort_keys=True); f.write('\n')
print('REPORT ' + json.dumps({k: v for k, v in report['checks'].items() if not k.startswith('coplanar_opposite_examples')}, sort_keys=True))
if fails:
    raise SystemExit('privacy check failed: ' + json.dumps(fails))
