# ENG-001-D5 concept renders: RB26DETT blocking geometry (product_designer / vehicle_engineer).
# Run: blender -b --factory-startup -P rb26_concept.py -- <view> <out.png> <body.glb> [<theta_deg>]
# Views: in_car | stand | cutaway | schematic.
# Geometry from data/BNR34.engine.params.json (bore, stroke, rod, firing order, cam events, lift).
# Everything else (bore pitch, deck, head, castings, intake, turbos) is a blocking estimate and is
# NOT used by the simulation.
import bpy, bmesh, math, sys
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index('--') + 1:]
VIEW, OUT, GLB = argv[0], argv[1], argv[2]
THETA = float(argv[3]) if len(argv) > 3 else 700.0      # cycle angle of cylinder 1 [deg]; 700 = cyl 1 at spark

# ---------- data/ values (params rev 2026-12-30.7; these values unchanged since .6) ----------
BORE, STROKE, ROD = 0.0860, 0.0737, 0.1215
R = STROKE / 2
FIRING = [1, 5, 3, 6, 2, 4]
TDC_OFF = {c: 120 * FIRING.index(c) for c in FIRING}    # firing_tdc_offsets: 1:0, 5:120, 3:240, 6:360, 2:480, 4:600
IVO, IDUR, ILIFT = 357.0, 240.0, 0.00858
EVO, EDUR, ELIFT = 121.0, 236.0, 0.00828
SPARK = 700.0
# ---------- blocking estimates (not in data/, not used by the simulation) ----------
PITCH = 0.096          # bore pitch, estimate
COMP_H = 0.030         # piston pin to crown, estimate
DECK = R + ROD + COMP_H
HEAD_H = 0.125
CAM_Z = DECK + 0.095
CAM_X = 0.048

def ycyl(i): return (3.5 - i) * PITCH                   # cylinder 1 at the front (+Y), 6 at the flywheel end

def lift(phi, open_, dur, lmax):
    d = (phi - open_) % 720.0
    return lmax * math.sin(math.pi * d / dur) ** 2 if d < dur else 0.0

def pin_z(phi):        # slider-crank, exact: x = r cos θ + sqrt(l² − r² sin² θ)
    t = math.radians(phi)
    return R * math.cos(t) + math.sqrt(ROD**2 - (R * math.sin(t))**2)

# ---------- scene ----------
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.render.engine = 'BLENDER_EEVEE'
sc.render.resolution_x, sc.render.resolution_y = 1600, 900
sc.render.film_transparent = False
try: sc.eevee.taa_render_samples = 64
except Exception: pass
sc.view_settings.view_transform = 'AgX' if 'AgX' in [i.identifier for i in sc.view_settings.bl_rna.properties['view_transform'].enum_items] else 'Filmic'
world = bpy.data.worlds.new('w'); sc.world = world; world.use_nodes = True
bg = world.node_tree.nodes['Background']; bg.inputs[0].default_value = (0.028, 0.030, 0.034, 1); bg.inputs[1].default_value = 0.9

SCHEM = VIEW == 'schematic'
CUT = VIEW in ('cutaway', 'schematic')

def mat(name, rgb, metal=0.0, rough=0.5, alpha=1.0, emit=None, estr=0.0):
    m = bpy.data.materials.get(name)
    if m: return m
    m = bpy.data.materials.new(name); m.use_nodes = True
    p = m.node_tree.nodes['Principled BSDF']
    p.inputs['Base Color'].default_value = (*rgb, 1); p.inputs['Metallic'].default_value = metal
    p.inputs['Roughness'].default_value = rough; p.inputs['Alpha'].default_value = alpha
    if emit:
        p.inputs['Emission Color'].default_value = (*emit, 1); p.inputs['Emission Strength'].default_value = estr
    if alpha < 1:
        for attr, val in (('surface_render_method', 'BLENDED'), ('blend_method', 'BLEND')):
            try: setattr(m, attr, val)
            except Exception: pass
    return m

def srgb(h):
    c = [int(h[i:i+2], 16) / 255 for i in (1, 3, 5)]
    return tuple((x / 12.92) if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in c)

if SCHEM:   # schematic palette: no accent (selection only), no amber/red (warnings/faults only)
    M = dict(block=mat('block', srgb('#B8BCC2'), 0, 0.6, 0.18), head=mat('head', srgb('#B8BCC2'), 0, 0.6, 0.18),
             cover=mat('cover', srgb('#9A9C9F'), 0, 0.6, 0.12), piston=mat('piston', srgb('#ECE9E2'), 0.1, 0.4),
             rod=mat('rod', srgb('#7D8A99'), 0.3, 0.4), crank=mat('crank', srgb('#5E6B7A'), 0.3, 0.4),
             cam=mat('cam', srgb('#7D8A99'), 0.3, 0.4), ivalve=mat('ivalve', srgb('#3FA7A0'), 0.2, 0.4),
             evalve=mat('evalve', srgb('#C46A3A'), 0.2, 0.4), intake=mat('intake', srgb('#3FA7A0'), 0, 0.5, 0.35),
             exhaust=mat('exhaust', srgb('#C46A3A'), 0, 0.5, 0.35), turbo=mat('turbo', srgb('#8A7F99'), 0.1, 0.5, 0.5),
             wheel=mat('wheel', srgb('#ECE9E2'), 0.2, 0.4), cut=mat('cut', srgb('#D9D4C7'), 0, 0.7),
             stand=mat('stand', srgb('#3A3E43'), 0.2, 0.6))
else:       # realistic-neutral blocking materials (colours to be referenced by the technical artist)
    M = dict(block=mat('block', (0.30, 0.31, 0.32), 0.7, 0.45), head=mat('head', (0.42, 0.43, 0.44), 0.8, 0.38),
             cover=mat('cover', (0.16, 0.16, 0.17), 0.3, 0.6), piston=mat('piston', (0.62, 0.62, 0.60), 0.9, 0.3),
             rod=mat('rod', (0.40, 0.41, 0.43), 1.0, 0.3), crank=mat('crank', (0.30, 0.31, 0.33), 1.0, 0.28),
             cam=mat('cam', (0.45, 0.46, 0.47), 1.0, 0.25), ivalve=mat('ivalve', (0.55, 0.55, 0.55), 1.0, 0.3),
             evalve=mat('evalve', (0.48, 0.45, 0.42), 1.0, 0.35), intake=mat('intake', (0.50, 0.51, 0.52), 0.85, 0.35),
             exhaust=mat('exhaust', (0.22, 0.20, 0.19), 0.8, 0.55), turbo=mat('turbo', (0.20, 0.19, 0.19), 0.8, 0.6),
             wheel=mat('wheel', (0.62, 0.62, 0.62), 1.0, 0.25), cut=mat('cut', srgb('#D9D4C7'), 0, 0.7),
             stand=mat('stand', (0.10, 0.20, 0.42), 0.4, 0.5))
if CUT and not SCHEM:   # ghost the intake so the cut bank is visible
    M['intake'] = mat('intake_ghost', (0.50, 0.51, 0.52), 0.0, 0.4, 0.18)
SPARKM = mat('spark', (1, 0.95, 0.8), 0, 0.5, 1.0, (1.0, 0.92, 0.65), 40.0)

ENG = bpy.data.objects.new('engine', None); sc.collection.objects.link(ENG)
def link(o, m=None, parent=ENG):
    if o.name not in sc.collection.objects: sc.collection.objects.link(o)
    if m:
        o.data.materials.clear(); o.data.materials.append(m)
    o.parent = parent
    return o

def box(name, x0, x1, y0, y1, z0, z1, m, bevel=0.0):
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1.0)
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new(name, me)
    o.location = ((x0+x1)/2, (y0+y1)/2, (z0+z1)/2); o.scale = (x1-x0, y1-y0, z1-z0)
    link(o, m)
    if bevel:
        b = o.modifiers.new('bev', 'BEVEL'); b.width = bevel; b.segments = 3
    return o

def cyl(name, p0, p1, rad, m, verts=32):
    p0, p1 = Vector(p0), Vector(p1); d = p1 - p0
    bm = bmesh.new(); bmesh.ops.create_cone(bm, cap_ends=True, segments=verts, radius1=rad, radius2=rad, depth=d.length)
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new(name, me)
    o.location = (p0 + p1) / 2
    o.rotation_mode = 'QUATERNION'; o.rotation_quaternion = Vector((0, 0, 1)).rotation_difference(d.normalized())
    return link(o, m)

def sphere(name, c, rad, m, sx=1, sy=1, sz=1):
    bm = bmesh.new(); bmesh.ops.create_uvsphere(bm, u_segments=32, v_segments=16, radius=rad)
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new(name, me); o.location = c; o.scale = (sx, sy, sz)
    return link(o, m)

def bool_diff(target, cutter, apply=True):
    md = target.modifiers.new('b', 'BOOLEAN'); md.operation = 'DIFFERENCE'; md.object = cutter
    try: md.solver = 'EXACT'
    except Exception: pass
    cutter.hide_render = True; cutter.hide_viewport = True
    if apply:
        bpy.context.view_layer.objects.active = target
        for o in bpy.context.selected_objects: o.select_set(False)
        target.select_set(True)
        bpy.ops.object.modifier_apply(modifier=md.name)

# ---------- static castings ----------
block = box('block', -0.115, 0.115, -0.31, 0.31, -0.07, DECK, M['block'])
sump = box('sump', -0.10, 0.10, -0.29, 0.24, -0.20, -0.07, M['block'], 0.01)
head = box('head', -0.125, 0.125, -0.315, 0.315, DECK, DECK + HEAD_H, M['head'])
covI = box('cover_in', 0.005, 0.105, -0.30, 0.30, DECK + HEAD_H, DECK + HEAD_H + 0.045, M['cover'], 0.012)
covE = box('cover_ex', -0.105, -0.005, -0.30, 0.30, DECK + HEAD_H, DECK + HEAD_H + 0.045, M['cover'], 0.012)
belt = box('belt_cover', -0.12, 0.12, 0.315, 0.345, -0.10, DECK + HEAD_H + 0.03, M['cover'], 0.01)
fly = cyl('flywheel', (0, -0.31, 0), (0, -0.335, 0), 0.15, M['crank'], 48)
bell = box('bell_face', -0.17, 0.17, -0.345, -0.335, -0.17, 0.17, M['block'])

# bores through block and head; the cutaway removes the near (+X) half of the castings
cutters = []
for i in range(1, 7):
    c = cyl(f'bore{i}', (0, ycyl(i), -0.02), (0, ycyl(i), DECK + 0.06), BORE / 2, None, 48); cutters.append(c)
for c in cutters: bool_diff(block, c)
if CUT:
    half = box('half', 0.0, 0.5, -0.5, 0.5, -0.5, 1.0, None)
    for tgt in (block, head, covI, sump, belt):
        bool_diff(tgt, half if tgt is block else half, apply=True)
    # combustion chamber recesses in the cut head (pent-roof hint)
    for i in range(1, 7):
        ch = cyl(f'chamber{i}', (0, ycyl(i), DECK - 0.001), (0, ycyl(i), DECK + 0.018), BORE / 2 * 0.98, None, 48)
        bool_diff(head, ch)

# ---------- moving parts from θ ----------
phis = {c: (THETA - TDC_OFF[c]) % 720.0 for c in range(1, 7)}
for i in range(1, 7):
    phi = phis[i]; y = ycyl(i); t = math.radians(phi % 360.0)
    zp = pin_z(phi)
    pist = cyl(f'piston{i}', (0, y, zp - 0.022), (0, y, zp + COMP_H), BORE / 2 * 0.995, M['piston'], 48)
    cp = Vector((R * math.sin(t), y, R * math.cos(t)))
    rod = cyl(f'rod{i}', cp, (0, y, zp), 0.011, M['rod'], 16)
    cyl(f'crankpin{i}', (cp.x, y - 0.012, cp.z), (cp.x, y + 0.012, cp.z), 0.0225, M['crank'], 24)
    # crank webs (two per throw)
    for s in (-1, 1):
        w = box(f'web{i}{s}', -0.03, 0.03, y + s * 0.018 - 0.006, y + s * 0.018 + 0.006, -0.045, R + 0.02, M['crank'])
        w.rotation_euler = (0, t, 0)
    # valves: 2 intake (+X), 2 exhaust (−X); vertical stand-ins in the pent-roof positions
    li = lift(phi, IVO, IDUR, ILIFT); le = lift(phi, EVO, EDUR, ELIFT)
    for k in (-1, 1):
        vy = y + k * 0.017
        for side, lv, mv, hr in ((1, li, M['ivalve'], 0.0165), (-1, le, M['evalve'], 0.0145)):
            x = side * 0.024; zt = DECK + 0.004 - lv
            cyl(f'vhead{i}{k}{side}', (x, vy, zt), (x, vy, zt + 0.003), hr, mv, 24)
            cyl(f'vstem{i}{k}{side}', (x, vy, zt + 0.003), (x, vy, CAM_Z - 0.02 - lv), 0.0035, mv, 12)
    # cam lobes: cam angle = θ/2; nose points at the valve (down) at peak lift
    for side, open_, dur, mv in ((1, IVO, IDUR, M['cam']), (-1, EVO, EDUR, M['cam'])):
        peak = open_ + dur / 2; a = math.radians(((phi - peak + 360) % 720 - 360) / 2.0)
        for k in (-1, 1):
            vy = y + k * 0.017
            base = cyl(f'lobe{i}{k}{side}', (side * CAM_X, vy - 0.007, CAM_Z), (side * CAM_X, vy + 0.007, CAM_Z), 0.017, mv, 24)
            nose = cyl(f'nose{i}{k}{side}', (side * CAM_X, vy - 0.007, CAM_Z), (side * CAM_X, vy + 0.007, CAM_Z), 0.010, mv, 24)
            nose.location = (side * CAM_X + 0.012 * math.sin(a), vy, CAM_Z - 0.012 * math.cos(a))
    # spark: flash only for a cylinder at its spark angle (events.* kind spark)
    if abs(((phi - SPARK + 360) % 720) - 360) < 1.0:
        sphere(f'spark{i}', (0, y, DECK + 0.012), 0.010, SPARKM)
        lt = bpy.data.lights.new(f'sparklight{i}', 'POINT'); lt.energy = 6.0; lt.color = (1, 0.9, 0.6); lt.shadow_soft_size = 0.005
        lo = bpy.data.objects.new(f'sparklight{i}', lt); lo.location = (0.0, y, DECK + 0.012); link(lo)
for side in (1, -1):
    cyl(f'camshaft{side}', (side * CAM_X, -0.30, CAM_Z), (side * CAM_X, 0.33, CAM_Z), 0.012, M['cam'], 24)
cyl('crank_main', (0, -0.31, 0), (0, 0.33, 0), 0.028, M['crank'], 32)
cyl('crank_pulley', (0, 0.345, 0), (0, 0.375, 0), 0.075, M['crank'], 48)
for side in (1, -1):
    cyl(f'cam_pulley{side}', (side * CAM_X, 0.345, CAM_Z), (side * CAM_X, 0.36, CAM_Z), 0.065, M['crank'], 48)

# ---------- intake: six throttle bodies into a plenum (+X side, side to confirm) ----------
# In the cutaway views the section removes the near (+X) half, which is the intake side, so the
# plenum, throttle bodies and runners are not drawn there; the head section shows the intake ports.
plenum = None
if not CUT:
    for i in range(1, 7):
        y = ycyl(i)
        cyl(f'runner{i}', (0.125, y, DECK + 0.07), (0.20, y, DECK + 0.09), 0.022, M['intake'], 24)
        cyl(f'itb{i}', (0.20, y, DECK + 0.09), (0.245, y, DECK + 0.10), 0.026, M['intake'], 24)
    plenum = box('plenum', 0.245, 0.33, -0.28, 0.28, DECK + 0.02, DECK + 0.17, M['intake'], 0.03)
    cyl('plenum_inlet', (0.29, -0.28, DECK + 0.10), (0.29, -0.36, DECK + 0.10), 0.04, M['intake'], 32)
PORTS = []
if CUT:
    for i in range(1, 7):
        y = ycyl(i)
        PORTS.append(cyl(f'iport{i}', (0.022, y, DECK + 0.022), (0.125, y, DECK + 0.075), 0.016, M['intake'], 20))
        cyl(f'eport{i}', (-0.022, y, DECK + 0.022), (-0.125, y, DECK + 0.055), 0.014, M['exhaust'], 20)

# ---------- exhaust: two three-into-one manifolds and two turbos (−X side) ----------
turbo_y = {'front': (ycyl(1) + ycyl(3)) / 2, 'rear': (ycyl(4) + ycyl(6)) / 2}
for i in range(1, 7):
    y = ycyl(i); ty = turbo_y['front'] if i <= 3 else turbo_y['rear']
    cyl(f'exh{i}', (-0.125, y, DECK + 0.05), (-0.20, ty, DECK - 0.01), 0.018, M['exhaust'], 16)
for name, ty in turbo_y.items():
    sphere(f'turbine_{name}', (-0.235, ty, DECK - 0.03), 0.055, M['turbo'], 1.0, 0.8, 1.0)
    cyl(f'compressor_{name}', (-0.235, ty + 0.05, DECK - 0.03), (-0.235, ty + 0.10, DECK - 0.03), 0.055, M['turbo'], 48)
    # compressor wheel (illustrative spin, engine.turbo_speed) seen through an open inlet ring
    cyl(f'chub_{name}', (-0.235, ty + 0.100, DECK - 0.03), (-0.235, ty + 0.112, DECK - 0.03), 0.008, M['wheel'], 16)
    for b in range(8):
        bl = box(f'blade_{name}{b}', -0.0015, 0.0015, -0.006, 0.006, 0.0, 0.031, M['wheel'])
        bl.location = (-0.235, ty + 0.106, DECK - 0.03)
        bl.rotation_euler = (0, math.radians(45 * b + 10), 0)
        bl.data.transform(Matrix.Translation((0, 0, 0.5)))   # blade root at the hub axis
        bl.scale = (0.003, 0.012, 0.031)
    ring = cyl(f'cinlet_{name}', (-0.235, ty + 0.10, DECK - 0.03), (-0.235, ty + 0.125, DECK - 0.03), 0.038, M['turbo'], 40)
    inner = cyl(f'cinlet_cut_{name}', (-0.235, ty + 0.09, DECK - 0.03), (-0.235, ty + 0.14, DECK - 0.03), 0.033, None, 40)
    bool_diff(ring, inner)

# ---------- schematic overlays: plenum pressure colour and flow particles ----------
def viridis(t):
    stops = [(0.267, 0.005, 0.329), (0.229, 0.322, 0.546), (0.128, 0.567, 0.551), (0.369, 0.789, 0.383), (0.993, 0.906, 0.144)]
    t = max(0.0, min(1.0, t)) * (len(stops) - 1); i = min(int(t), len(stops) - 2); f = t - i
    return tuple(stops[i][k] + (stops[i + 1][k] - stops[i][k]) * f for k in range(3))
if SCHEM:
    p_m = 169.5   # kPa abs at 4,400 rpm WOT (engineering §5.1 table); colour range 20…220 kPa abs
    col = viridis((p_m - 20) / 200)
    pm = mat('pressure', col, 0, 0.5, 0.5, col, 0.6)
    for o in PORTS:
        o.data.materials.clear(); o.data.materials.append(pm)
    # flow particles only in the ports of cylinders whose intake valve is open (lift > 0), spaced along the port
    for i in range(1, 7):
        if lift(phis[i], IVO, IDUR, ILIFT) <= 0: continue
        y = ycyl(i)
        for k in range(4):
            f = 0.15 + 0.22 * k
            sphere(f'flow{i}{k}', (0.125 - f * 0.103, y + 0.0, DECK + 0.075 - f * 0.053), 0.0045,
                   mat('flowp', (0.85, 0.95, 0.95), 0, 0.4, 1.0, (0.8, 0.97, 0.97), 3.0))

# ---------- placement ----------
if VIEW == 'in_car':
    bpy.ops.import_scene.gltf(filepath=GLB)
    for o in list(sc.objects):
        if '_LOD1' in o.name or '_LOD2' in o.name: bpy.data.objects.remove(o, do_unlink=True)
    hood = bpy.data.objects.get('hood')
    if hood:   # hinge at the windscreen end of the hood (rear edge), opened 58°
        pivot = Vector((0, 0.80, 0.955))
        hood.matrix_world = Matrix.Translation(pivot) @ Matrix.Rotation(math.radians(-58), 4, 'X') @ Matrix.Translation(-pivot) @ hood.matrix_world
    ENG.location = (0.0, 1.32, 0.40)
    floor_z = 0.0
elif VIEW == 'stand':
    ENG.location = (0, 0, 0.62)
    # simple engine stand bolted to the bellhousing face
    for o in (box('stand_post', -0.03, 0.03, -0.60, -0.54, -0.62, 0.02, M['stand']),
              box('stand_head', -0.05, 0.05, -0.55, -0.35, -0.03, 0.03, M['stand']),
              box('stand_base', -0.30, 0.30, -0.70, -0.20, -0.62, -0.58, M['stand']),
              box('stand_leg', -0.04, 0.04, -0.70, 0.35, -0.62, -0.58, M['stand'])):
        pass
    for x in (-0.12, 0.12):
        cyl(f'stand_arm{x}', (x, -0.35, 0.0), (x * 1.2, -0.345, 0.12 * (1 if x > 0 else -1)), 0.012, M['stand'], 12)
    floor_z = 0.0
else:
    ENG.location = (0, 0, 0.55)
    floor_z = 0.0

# floor
bpy.ops.mesh.primitive_plane_add(size=30, location=(0, 0, floor_z))
fl = bpy.context.active_object; fl.data.materials.append(mat('floor', (0.035, 0.037, 0.041), 0, 0.85))

# lights
def area(name, loc, energy, size, rot):
    l = bpy.data.lights.new(name, 'AREA'); l.energy = energy; l.size = size
    o = bpy.data.objects.new(name, l); o.location = loc; o.rotation_euler = rot; sc.collection.objects.link(o)
area('key', (3.0, 3.0, 4.0), 260, 3.0, (math.radians(40), 0, math.radians(135)))
area('fill', (-3.5, 1.0, 2.5), 90, 4.0, (math.radians(60), 0, math.radians(-110)))
area('rim', (0.0, -4.0, 3.0), 120, 3.0, (math.radians(-55), 0, 0))

# camera
cam = bpy.data.cameras.new('cam'); co = bpy.data.objects.new('cam', cam); sc.collection.objects.link(co); sc.camera = co
def look(eye, target, lens):
    co.location = eye; cam.lens = lens
    d = Vector(target) - Vector(eye); co.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
if VIEW == 'in_car':
    look((2.9, 4.1, 2.35), (0.0, 1.25, 0.55), 40)
elif VIEW == 'stand':
    look((-1.55, 1.25, 1.20), (0.0, -0.02, 0.62), 40)
else:
    look((1.50, 0.55, 0.92), (0.0, -0.01, 0.62), 34)
# camera-side fill so the cut interior is readable
fl2 = bpy.data.lights.new('camfill', 'AREA'); fl2.energy = 70 if VIEW != 'in_car' else 120; fl2.size = 1.5
fo2 = bpy.data.objects.new('camfill', fl2); fo2.location = co.location; fo2.rotation_euler = co.rotation_euler; sc.collection.objects.link(fo2)

# anchors for the HTML callout overlay: name -> engine-local point; projected to pixels after render
from bpy_extras.object_utils import world_to_camera_view
A = {
    'plenum': (0.29, 0.0, DECK + 0.17), 'itb': (0.225, ycyl(2), DECK + 0.10), 'cam_cover': (0.055, -0.10, DECK + HEAD_H + 0.045),
    'belt': (0.06, 0.345, DECK * 0.5), 'flywheel': (-0.10, -0.335, -0.06), 'turbo_front': (-0.235, turbo_y['front'] + 0.106, DECK - 0.03),
    'turbo_rear': (-0.235, turbo_y['rear'] + 0.106, DECK - 0.03), 'exh_manifold': (-0.17, ycyl(2), DECK + 0.02),
    'piston1': (0.0, ycyl(1), pin_z(phis[1]) + COMP_H), 'spark1': (0.0, ycyl(1), DECK + 0.012),
    'piston4': (0.0, ycyl(4), pin_z(phis[4]) + COMP_H), 'crank': (0.0, ycyl(5), -0.03),
    'rod3': (0.0, ycyl(3), (pin_z(phis[3]) + R * math.cos(math.radians(phis[3] % 360))) / 2),
    'cam_in': (CAM_X, ycyl(3), CAM_Z + 0.017), 'valve_in': (0.024, ycyl(6) + 0.017, DECK + 0.03), 'valve_ex': (-0.024, ycyl(6) - 0.017, DECK + 0.03),
    'flow': (0.18, ycyl(4), DECK + 0.10), 'stand': (0.0, -0.57, -0.40), 'engine': (0.0, 0.0, DECK + HEAD_H),
}
bpy.context.view_layer.update()
anch = {}
for k, p in A.items():
    w = ENG.matrix_world @ Vector(p)
    v = world_to_camera_view(sc, co, w)
    anch[k] = [round(v.x * sc.render.resolution_x, 1), round((1 - v.y) * sc.render.resolution_y, 1), v.z > 0]

sc.render.filepath = OUT
bpy.ops.render.render(write_still=True)
tris = 0
for o in sc.objects:
    if o.type == 'MESH' and o.parent and (o.parent.name == 'engine'):
        dg = bpy.context.evaluated_depsgraph_get(); me = o.evaluated_get(dg).to_mesh(); me.calc_loop_triangles(); tris += len(me.loop_triangles); o.evaluated_get(dg).to_mesh_clear()
print('ENGINE_TRIS', tris, 'VIEW', VIEW, 'THETA', THETA)
print('PHIS', {c: round(p, 1) for c, p in phis.items()})
import json
print('ANCHORS ' + json.dumps(anch))
print('LIFTS ' + json.dumps({c: [round(lift(phis[c], IVO, IDUR, ILIFT) * 1000, 2), round(lift(phis[c], EVO, EDUR, ELIFT) * 1000, 2), round((pin_z(phis[c]) - pin_z(0)) * 1000, 2)] for c in range(1, 7)}))
