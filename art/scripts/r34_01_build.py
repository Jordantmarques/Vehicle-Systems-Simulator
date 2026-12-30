# ENG-001-M3 | Clean-up build of the BlendSwap R34 (tikiteyboo, Blend Swap #92438, CC BY 3.0).
#
# Usage (run on a COPY of the source, never on art/source/):
#   blender -b <copy of newSKYLINE.blend> --python r34_01_build.py -- <out.blend> <report.json>
#
# Final frame inside Blender: metres, +Z up, car front toward +Y, right side +X,
# origin on the ground plane, midway between the axles, centred laterally.
# The glTF exporter (+Y up) turns this into the Godot frame: +Y up, front toward -Z, right +X.
import bpy, bmesh, sys, json, math
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index("--") + 1:]
OUT_BLEND, OUT_REPORT = argv[0], argv[1]
REPORT = {}

# ---------------------------------------------------------------- reference targets
REF = dict(length=4.600, width=1.780, height=1.360, wheelbase=2.665, track_f=1.480, track_r=1.490)
SUBSURF_CAP = 2            # subdivision level applied before decimation
HERO_TARGET = 250_000      # triangles, hero LOD (budget 150-300k)
LOD1_TARGET = 60_000
LOD2_TARGET = 15_000
FENDER_GAP = 0.004         # m, tyre/rim outer face kept inside the fender lip (top view)

# ---------------------------------------------------------------- source object roles
# Every visible car part of the source, grouped into the final objects.
GROUPS = {
    "body": ["BackBumper", "BackQuarter", "FrontSidePanel", "Front.Bumper", "RearLights.Bezel",
             "TaillightCluster", "Fueltankhole", "Cylinder.001", "Cylinder", "eXHAUSTcAN",
             "DoorRubber.Trim", "Windscreen.Rubber.Trim", "RearWindscreen.Rubber.Trim",
             "RearDiffuser",
             "WIPERS", "wIPERbLADE.rUBBER", "wIPERbLADE.rUBBER.001"],
    "grille": ["Grille", "GrilleLower", "GrilleSides", "Intercooler"],
    "glass": ["Windscreen", "Rear.Window", "Backwindows"],
    "lights_front": ["Headlight.Framing", "Headlight.plastic", "Headlight.Reflectors",
                     "Headlight.Glass", "Indicators", "Indicators.bulb", "Front.Bumper.001"],
    "lights_rear": ["TailLights", "TailLight.Reflectors"],
    "hood": ["Bonnet", "WindscreenWashers"],
    "trunk": ["Boot", "Plane.006"],
    "wing": ["Spoiler"],
    "_doors": ["Doors", "DoorHandles", "DoorWindow.Trim", "Plane.004", "Plane.005", "DoorPillar.Seam"],
    "_door_glass": ["DoorWindows"],
}
BADGES = ["NissanBadge", "GTR_Logo", "GTR_Logo.001", "SKYLINE"]
WHEEL_PARTS = {  # source object -> (part, corner). Source: front at -Y, left side at +X.
    "Alloy.GTR": "wheel", "Alloy.GTR.001": "wheel", "Alloy.GTR.002": "wheel", "Alloy.GTR.003": "wheel",
    "Plane.008": "tyre", "Plane.009": "tyre", "Plane.010": "tyre", "Plane.011": "tyre",
    "BrakeDisc": "disc", "BrakeDisc.001": "disc", "BrakeDisc.002": "disc", "BrakeDisc.003": "disc",
    "Cube.002": "caliper", "Cube.003": "caliper", "Cube.004": "caliper", "Cube.005": "caliper",
}
WIDTH_OBJS = ["BackQuarter", "FrontSidePanel", "Front.Bumper", "BackBumper", "Doors"]  # width excl. mirrors

# ---------------------------------------------------------------- materials (Principled BSDF only)
MATS = {  # name: (base colour linear RGBA, metallic, roughness, extras)
    "paint_blue_metallic": ((0.010, 0.085, 0.40, 1), 0.65, 0.28, {"Coat Weight": 1.0, "Coat Roughness": 0.03}),
    "glass":               ((0.02, 0.025, 0.03, 0.45), 0.0, 0.05, {}),
    "trim_black":          ((0.012, 0.012, 0.013, 1), 0.0, 0.55, {}),
    "rubber_trim":         ((0.008, 0.008, 0.008, 1), 0.0, 0.85, {}),
    "rubber_tyre":         ((0.014, 0.014, 0.014, 1), 0.0, 0.90, {}),
    "rim":                 ((0.40, 0.35, 0.27, 1), 1.0, 0.32, {}),
    "rim_cap":             ((0.30, 0.28, 0.25, 1), 1.0, 0.40, {}),
    "brake_disc":          ((0.32, 0.32, 0.32, 1), 1.0, 0.45, {}),
    "caliper_red":         ((0.55, 0.02, 0.02, 1), 0.0, 0.35, {}),
    "chrome":              ((0.80, 0.80, 0.80, 1), 1.0, 0.12, {}),
    "headlight_inner":     ((0.55, 0.55, 0.56, 1), 1.0, 0.22, {}),
    "lens_clear":          ((0.80, 0.82, 0.85, 0.25), 0.0, 0.03, {}),
    "taillight_red":       ((0.35, 0.0, 0.0, 1), 0.0, 0.15, {}),
    "indicator_amber":     ((0.80, 0.30, 0.0, 1), 0.0, 0.15, {}),
    "mirror_glass":        ((0.75, 0.77, 0.80, 1), 1.0, 0.03, {}),
    "exhaust_metal":       ((0.45, 0.45, 0.45, 1), 1.0, 0.30, {}),
    "interior_standin":    ((0.018, 0.018, 0.020, 1), 0.0, 0.90, {}),
}
SRC2MAT = {
    "Paint.000": "paint_blue_metallic", "Paint.001": "paint_blue_metallic", "carpaint": "paint_blue_metallic",
    "SkylineFloat": "paint_blue_metallic",          # same blue as the body in the source (diffuser, tips)
    "FrontSpoiler.Black": "trim_black", "Grille": "trim_black", "Keyhole": "trim_black", "Material": "trim_black",
    "Rubber.Trim": "rubber_trim", "WindowGlass": "glass",
    "HeadlightGlass": "lens_clear", "Headlight.Inner": "headlight_inner", "HeadlightFlashing": "headlight_inner",
    "Material.004": "headlight_inner", "Indicators": "indicator_amber", "Indicators.001": "indicator_amber",
    "Indicators.bulb": "chrome", "TailLights": "taillight_red", "Reflectors": "taillight_red",
    "TailLight.Indicator": "indicator_amber", "Material.005": "mirror_glass", "Material.007": "exhaust_metal",
    "GTR_Logo_metallic": "chrome", "Metal.Floating.on": "brake_disc", "Material.008": "caliper_red",
    "GTR.Alloy": "rim", "GTR.AlloyCap": "rim_cap", "GTR.AlloyLogo": "rim_cap",   # logo decal -> plain cap
    "RUBBERTYRE.001": "rubber_tyre",
}


def log(*a):
    print("[r34]", *a)


def tri_count(ob):
    me = ob.data
    me.calc_loop_triangles()
    return len(me.loop_triangles)


def world_bounds(obs):
    lo = Vector((1e9,) * 3); hi = Vector((-1e9,) * 3)
    for ob in obs:
        mw = ob.matrix_world
        for v in ob.data.vertices:
            w = mw @ v.co
            for i in range(3):
                lo[i] = min(lo[i], w[i]); hi[i] = max(hi[i], w[i])
    return lo, hi


scene = bpy.context.scene
objs = bpy.data.objects
keep_src = set(sum(GROUPS.values(), [])) | set(WHEEL_PARTS) | set(BADGES)

# ---------------------------------------------------------------- 1. apply modifiers on car parts
for name in keep_src:
    ob = objs[name]
    for m in ob.modifiers:
        if m.type == "SUBSURF":
            m.levels = min(m.levels, SUBSURF_CAP)
            m.render_levels = min(m.render_levels, SUBSURF_CAP)
bpy.context.view_layer.update()
dg = bpy.context.evaluated_depsgraph_get()
evaluated = {}
for name in keep_src:
    ob = objs[name]
    slot_mats = [s.material for s in ob.material_slots]
    me = bpy.data.meshes.new_from_object(ob.evaluated_get(dg), preserve_all_data_layers=True, depsgraph=dg)
    # NOTE: Mesh.materials.clear() resets every face to index 0, so assign slot by slot instead
    for i, m in enumerate(slot_mats):
        if i < len(me.materials):
            me.materials[i] = m
        else:
            me.materials.append(m)
    evaluated[name] = (me, ob.matrix_world.copy())

# remove every source object; rebuild the car from the evaluated meshes
REPORT["removed_objects"] = sorted(o.name for o in objs if o.name not in keep_src or o.name in BADGES)
for ob in list(objs):
    objs.remove(ob, do_unlink=True)
for name in BADGES:
    bpy.data.meshes.remove(evaluated.pop(name)[0])
REPORT["badges_removed"] = BADGES

coll = scene.collection
for c in list(scene.collection.children):
    scene.collection.children.unlink(c)
for c in list(bpy.data.collections):
    bpy.data.collections.remove(c)

src = {}
for name, (me, mw) in evaluated.items():
    ob = bpy.data.objects.new(name, me)
    ob.matrix_world = mw
    coll.objects.link(ob)
    src[name] = ob
bpy.context.view_layer.update()

# bake rotation/scale of wheel parts into the mesh, keep origin at the axle centre
for name in WHEEL_PARTS:
    ob = src[name]
    loc, rot, scl = ob.matrix_world.decompose()
    ob.data.transform(Matrix.LocRotScale(None, rot, scl))
    ob.matrix_world = Matrix.Translation(loc)
# bake full transform for every other part (origins at world 0)
for name, ob in src.items():
    if name not in WHEEL_PARTS:
        ob.data.transform(ob.matrix_world)
        ob.matrix_world = Matrix.Identity(4)
bpy.context.view_layer.update()

# wiper blades are Array copies of many tiny loose pieces that no decimator can reduce:
# fuse each blade into one closed surface with a voxel remesh (source units, 0.006 = ~3 mm).
VOXEL_PARTS = {"wIPERbLADE.rUBBER": 0.010, "wIPERbLADE.rUBBER.001": 0.010}


def voxel_remesh(ob, size, smooth_iter=0):
    mod = ob.modifiers.new("vox", "REMESH")
    mod.mode = "VOXEL"; mod.voxel_size = size
    if smooth_iter:
        sm = ob.modifiers.new("smooth", "SMOOTH"); sm.factor = 0.6; sm.iterations = smooth_iter
    dg = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(ob.evaluated_get(dg), depsgraph=dg)
    mats = list(ob.data.materials)
    old = ob.data; ob.modifiers.clear(); ob.data = me; bpy.data.meshes.remove(old)
    me.materials.clear()
    for m in mats:
        me.materials.append(m)


# exhaust tip uses the body-blue "SkylineFloat" in the source; give it the exhaust can's metal
src["Cylinder"].data.materials[0] = bpy.data.materials["Material.007"]
for n, size in VOXEL_PARTS.items():
    voxel_remesh(src[n], size, smooth_iter=6)
REPORT["voxel_remeshed"] = VOXEL_PARTS
tris_eval = sum(tri_count(o) for o in src.values())
REPORT["tris_after_apply_subsurf_cap2"] = tris_eval
log("tris after modifiers (subsurf cap 2):", tris_eval)

# ---------------------------------------------------------------- 2. measure source (units)
body_parts = [src[n] for g, ns in GROUPS.items() for n in ns]
tyres = [src[n] for n, p in WHEEL_PARTS.items() if p == "tyre"]
lo_w, hi_w = world_bounds([src[n] for n in WIDTH_OBJS])
lo_b, hi_b = world_bounds(body_parts)
lo_t, hi_t = world_bounds(tyres)
z_ground = lo_t.z
src_len = hi_b.y - lo_b.y
src_width = hi_w.x - lo_w.x
src_height = hi_b.z - z_ground
corner = {}
for n, p in WHEEL_PARTS.items():
    loc = src[n].matrix_world.translation
    c = ("F" if loc.y < 0 else "R") + ("L" if loc.x > 0 else "R")   # source: front -Y, left +X
    corner[n] = c
axle = {c: [] for c in ("FL", "FR", "RL", "RR")}
for n, c in corner.items():
    if WHEEL_PARTS[n] == "wheel":
        axle[c] = src[n].matrix_world.translation.copy()
y_front = (axle["FL"].y + axle["FR"].y) / 2
y_rear = (axle["RL"].y + axle["RR"].y) / 2
y_mid = (y_front + y_rear) / 2
z_axle = sum(a.z for a in axle.values()) / 4
REPORT["source_units"] = dict(length=src_len, width=src_width, height=src_height, z_ground=z_ground,
                              y_front_axle=y_front, y_rear_axle=y_rear, z_axle=z_axle,
                              wheel_origins={c: list(a) for c, a in axle.items()},
                              lateral_offset=(axle["FL"].x + axle["FR"].x) / 2)
log("source", REPORT["source_units"])

s = REF["length"] / src_len                 # uniform scale (length match), used for wheels and body Y
sx = REF["width"] / src_width              # body X
sz = REF["height"] / src_height            # body Z, scaled about the ground plane
REPORT["scale"] = dict(uniform=s, body_x=sx, body_y=s, body_z=sz, body_x_rel=sx / s, body_z_rel=sz / s)
log("scale", REPORT["scale"])

# source -> final: translate (0, y_mid, z_ground) to origin, scale, rotate 180 deg about Z (front -> +Y)
R = Matrix.Rotation(math.pi, 4, "Z")
M_body = R @ Matrix.Diagonal((sx, s, sz, 1.0)) @ Matrix.Translation((0.0, -y_mid, -z_ground))
for g, ns in GROUPS.items():
    for n in ns:
        src[n].data.transform(M_body)

# ---------------------------------------------------------------- 3. wheels: uniform scale, round, lateral fit
r_tyre = (hi_t.z - lo_t.z) / 2 * s
# tyre centre plane relative to the wheel origin (source, left wheel; mesh already in world orientation)
fl_tyre = [n for n, c in corner.items() if c == "FL" and WHEEL_PARTS[n] == "tyre"][0]
tx = [v.co.x for v in src[fl_tyre].data.vertices]
tyre_c_local = (min(tx) + max(tx)) / 2                 # source units, +X outward for a left wheel
asm_out = max(max(v.co.x for v in src[n].data.vertices) for n, c in corner.items() if c == "FL") - tyre_c_local
asm_in = tyre_c_local - min(min(v.co.x for v in src[n].data.vertices) for n, c in corner.items() if c == "FL")
REPORT["wheel_source"] = dict(tyre_centre_from_origin=tyre_c_local, outer_from_tyre_centre=asm_out,
                              inner_from_tyre_centre=asm_in, tyre_width=max(tx) - min(tx))


def fender_x(axle_y_final, side):
    """Outer |x| of the paint body over the top half of the wheel arch (final metres)."""
    best = 0.0
    for n in ("BackQuarter", "FrontSidePanel", "Front.Bumper", "BackBumper", "Doors"):
        for v in src[n].data.vertices:
            co = v.co
            if abs(co.y - axle_y_final) < 0.6 * r_tyre and co.z > r_tyre * 1.5 and co.x * side > 0:
                best = max(best, abs(co.x))
    return best


wheel_fit = {}
for c in ("FL", "FR", "RL", "RR"):
    front = c[0] == "F"
    side = -1 if c[1] == "L" else 1                       # final: left -X, right +X
    y_f = REF["wheelbase"] / 2 * (1 if front else -1)
    half_track = (REF["track_f"] if front else REF["track_r"]) / 2
    fx = fender_x(y_f, side)
    w = min(1.0, (fx - FENDER_GAP - half_track) / (asm_out * s))
    wheel_fit[c] = dict(w=w, fender_x=fx, half_track=half_track, y=y_f, side=side)
# use one lateral factor per axle (both sides identical)
for ax in ("F", "R"):
    w = min(wheel_fit[ax + "L"]["w"], wheel_fit[ax + "R"]["w"])
    for c in (ax + "L", ax + "R"):
        wheel_fit[c]["w"] = w
REPORT["wheel_fit"] = wheel_fit
log("wheel fit", wheel_fit)

for n, c in corner.items():
    f = wheel_fit[c]
    ob = src[n]
    # mesh: local axes like source left wheel (+X outward) for L, mirrored geometry already for R via rotation.
    # Rotate 180 deg about Z like the body, scale round (s) and laterally (s*w).
    ob.data.transform(Matrix.Diagonal((s * f["w"], s, s, 1.0)) @ R)
    # after R, the outward direction of a source-left wheel is -X (final left). Tyre centre plane offset:
    out_dir = f["side"]
    # tyre centre in final mesh coords: source left wheel centre plane at +c -> after R at -c (left, outward -X)
    # source right wheels were rotated 180 deg so their local outward axis was -X; baked -> centre at -c;
    # after R -> +c (right, outward +X). So in both cases the centre plane sits at out_dir*c*s*w.
    c_off = out_dir * tyre_c_local * s * f["w"]
    ob.matrix_world = Matrix.Translation((out_dir * f["half_track"] - c_off, f["y"], r_tyre))
bpy.context.view_layer.update()

# ---------------------------------------------------------------- 4. join into final objects
def join(names, new_name):
    """Merge source objects into one mesh in world space, keeping per-face materials."""
    obs = [src[n] for n in names]
    mats = []
    for ob in obs:
        me = ob.data
        if len(me.materials) == 0:                    # e.g. Intercooler: no material in the source
            me.materials.append(bpy.data.materials.get("Material"))   # maps to trim_black
        for m in me.materials:
            if m not in mats:
                mats.append(m)
    bm = bmesh.new()
    for ob in obs:
        me = ob.data
        idx_map = [mats.index(m) for m in me.materials]
        me.transform(ob.matrix_world)
        ob.matrix_world = Matrix.Identity(4)
        mi = [idx_map[p.material_index] for p in me.polygons]
        n_before = len(bm.faces)
        bm.from_mesh(me)
        bm.faces.ensure_lookup_table()
        for i, f in enumerate(bm.faces[n_before:]):
            f.material_index = mi[i]
    me = bpy.data.meshes.new(new_name)
    for m in mats:
        me.materials.append(m)
    bm.to_mesh(me); bm.free()
    ob = bpy.data.objects.new(new_name, me)
    coll.objects.link(ob)
    for o in obs:
        bpy.data.meshes.remove(o.data)
    return ob


final = {}
for g, ns in GROUPS.items():
    final[g] = join(ns, g)
WHEEL_NAME = {"wheel": "wheel_", "tyre": "tyre_", "disc": "disc_", "caliper": "caliper_"}
for n, p in WHEEL_PARTS.items():
    ob = src[n]
    nm = WHEEL_NAME[p] + corner[n]
    ob.name = nm; ob.data.name = nm
    final[nm] = ob


def split_by_side(ob, base):
    """Split a mirrored object into _L (x<0, final left) and _R (x>0)."""
    out = {}
    for suffix, keep_neg in (("_L", True), ("_R", False)):
        bm = bmesh.new(); bm.from_mesh(ob.data)
        kill = [v for v in bm.verts if (v.co.x >= 0) == keep_neg]
        bmesh.ops.delete(bm, geom=kill, context="VERTS")
        me = bpy.data.meshes.new(base + suffix); bm.to_mesh(me); bm.free()
        for m in ob.data.materials:
            me.materials.append(m)
        o = bpy.data.objects.new(base + suffix, me); coll.objects.link(o)
        out[suffix] = o
    bpy.data.meshes.remove(ob.data)
    return out


d = split_by_side(final.pop("_doors"), "door")
final["door_L"], final["door_R"] = d["_L"], d["_R"]
d = split_by_side(final.pop("_door_glass"), "door_glass")
final["door_glass_L"], final["door_glass_R"] = d["_L"], d["_R"]

# ---------------------------------------------------------------- 5. pivots
def set_origin(ob, p):
    ob.data.transform(Matrix.Translation(-Vector(p)))
    ob.matrix_world = Matrix.Translation(p) @ ob.matrix_world


pivots = {}
for side in ("L", "R"):
    door = final["door_" + side]
    vs = [v.co for v in door.data.vertices]
    skin = [v.co for v in door.data.vertices]
    y_max = max(c.y for c in vs)
    edge = [c for c in vs if c.y > y_max - 0.03]
    x_out = max(abs(c.x) for c in edge)
    z_lo = min(c.z for c in edge); z_hi = max(c.z for c in edge)
    sign = -1 if side == "L" else 1
    p = Vector((sign * x_out, y_max, (z_lo + z_hi) / 2))
    set_origin(door, p)
    g = final["door_glass_" + side]
    set_origin(g, p)
    pivots["door_" + side] = list(p)

hood = final["hood"]
vs = [v.co for v in hood.data.vertices]
y_min = min(c.y for c in vs)
edge = [c for c in vs if c.y < y_min + 0.03]
p = Vector((0.0, y_min, max(c.z for c in edge)))
set_origin(hood, p); pivots["hood"] = list(p)

trunk = final["trunk"]
vs = [v.co for v in trunk.data.vertices]
y_max = max(c.y for c in vs)
edge = [c for c in vs if c.y > y_max - 0.03]
p = Vector((0.0, y_max, max(c.z for c in edge)))
set_origin(trunk, p); pivots["trunk"] = list(p)
wing = final["wing"]
lo, hi = world_bounds([wing])
set_origin(wing, Vector(((lo.x + hi.x) / 2, (lo.y + hi.y) / 2, lo.z)))
REPORT["pivots"] = pivots

# ---------------------------------------------------------------- 6. interior stand-in (simple dark boxes)
lo_c, hi_c = world_bounds([final["glass"], final["door_glass_L"], final["door_glass_R"]])
lo_d, hi_d = world_bounds([final["door_L"], final["door_R"]])
door_bottom = lo_d.z
belt = min(hi_d.z, 0.95)
inner_x = 0.70


def box(bm, cx, cy, cz, dx, dy, dz, tilt=0.0):
    m = Matrix.Translation((cx, cy, cz)) @ Matrix.Rotation(tilt, 4, "X") @ Matrix.Diagonal((dx, dy, dz, 1))
    bmesh.ops.create_cube(bm, size=1.0, matrix=m)


bm = bmesh.new()
ws_y = max(v.co.y for v in final["glass"].data.vertices)   # windscreen front edge (front is +Y)
floor_z = door_bottom + 0.05
box(bm, 0, -0.05, floor_z, 2 * inner_x, 2.10, 0.06)                       # floor pan
box(bm, 0, 0.62, floor_z + 0.30, 2 * inner_x, 0.35, 0.54)                 # dashboard block
box(bm, 0, 0.92, floor_z + 0.22, 2 * inner_x, 0.10, 0.40)                 # footwell bulkhead
for xs in (-0.37, 0.37):                                                  # front seats
    box(bm, xs, 0.05, floor_z + 0.18, 0.50, 0.52, 0.18)                   # cushion
    box(bm, xs, -0.25, floor_z + 0.41, 0.50, 0.12, 0.56, tilt=-0.22)       # back
    box(bm, xs, -0.31, floor_z + 0.80, 0.26, 0.10, 0.16, tilt=-0.22)       # head rest
box(bm, 0, -0.30, floor_z + 0.22, 0.12, 0.60, 0.20)                       # centre console
box(bm, 0, -0.72, floor_z + 0.17, 1.30, 0.46, 0.20)                       # rear bench cushion
box(bm, 0, -0.98, floor_z + 0.46, 1.30, 0.12, 0.58, tilt=-0.25)            # rear bench back
box(bm, 0, -1.23, floor_z + 0.62, 1.20, 0.42, 0.04)                       # parcel shelf
box(bm, 0, -1.04, floor_z + 0.31, 2 * inner_x, 0.05, 0.62)                # bulkhead to trunk
me = bpy.data.meshes.new("interior"); bm.to_mesh(me); bm.free()
interior = bpy.data.objects.new("interior", me); coll.objects.link(interior)
final["interior"] = interior
REPORT["interior"] = dict(floor_z=floor_z, door_bottom=door_bottom, glass_bounds=[list(lo_c), list(hi_c)])

# ---------------------------------------------------------------- 7. materials
new_mats = {}
for nm, (col, met, rough, extra) in MATS.items():
    m = bpy.data.materials.new(nm)
    m.use_nodes = True  # deprecated in 5.x but still required for 2.79-era files
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    bsdf = nt.nodes.new("ShaderNodeBsdfPrincipled")
    nt.links.new(bsdf.outputs["BSDF"], out.inputs["Surface"])
    bsdf.inputs["Base Color"].default_value = (col[0], col[1], col[2], 1.0)
    bsdf.inputs["Metallic"].default_value = met
    bsdf.inputs["Roughness"].default_value = rough
    bsdf.inputs["Alpha"].default_value = col[3]
    for k, v in extra.items():
        bsdf.inputs[k].default_value = v
    if col[3] < 1.0:
        m.surface_render_method = "BLENDED"
        m.use_backface_culling = False
    m.diffuse_color = (col[0], col[1], col[2], col[3])
    new_mats[nm] = m
unmapped = set()
for nm, ob in final.items():
    me = ob.data
    if nm == "interior":
        me.materials.clear(); me.materials.append(new_mats["interior_standin"]); continue
    names = [m.name if m else None for m in me.materials]
    if not names:
        me.materials.append(new_mats["trim_black"]); continue
    mapped = []
    for n in names:
        if n not in SRC2MAT:
            unmapped.add(n)
        mapped.append(SRC2MAT.get(n, "trim_black"))
    uniq = list(dict.fromkeys(mapped))
    remap = [uniq.index(x) for x in mapped]
    face_idx = [remap[p.material_index] if p.material_index < len(remap) else 0 for p in me.polygons]
    me.materials.clear()                       # resets face indices; restore them below
    for x in uniq:
        me.materials.append(new_mats[x])
    me.polygons.foreach_set("material_index", face_idx)
    me.update()
# Intercooler had no material: it came in with an empty slot list -> faces default to index 0 of body.
REPORT["unmapped_source_materials"] = sorted(str(u) for u in unmapped)

# ---------------------------------------------------------------- 8. shading helper
def shade(me, angle_deg=40):
    try:
        if "custom_normal" in me.attributes:
            me.attributes.remove(me.attributes["custom_normal"])
    except Exception:
        pass
    me.shade_smooth()
    me.set_sharp_from_angle(angle=math.radians(angle_deg))


# ---------------------------------------------------------------- 9. decimation and LODs
SYMMETRIC = {"body", "grille", "glass", "lights_front", "lights_rear", "hood", "trunk", "wing", "interior"}


def merge_close(ob, dist=0.0004):
    bm = bmesh.new(); bm.from_mesh(ob.data)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=dist)
    bm.to_mesh(ob.data); bm.free()


def decimate_to(ob, ratio, symmetric):
    if ratio >= 0.999:
        return
    mod = ob.modifiers.new("dec", "DECIMATE")
    mod.decimate_type = "COLLAPSE"
    mod.ratio = max(ratio, 0.002)
    mod.use_collapse_triangulate = True
    if symmetric:
        mod.use_symmetry = True
        mod.symmetry_axis = "X"
    dg = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(ob.evaluated_get(dg), preserve_all_data_layers=True, depsgraph=dg)
    old = ob.data
    ob.modifiers.remove(mod)
    ob.data = me
    bpy.data.meshes.remove(old)


# visual weight per object: paint panels get more of the budget than hidden parts (discs behind spokes)
WEIGHT = {"body": 1.6, "hood": 1.6, "trunk": 1.6, "wing": 1.4, "door_L": 1.6, "door_R": 1.6,
          "glass": 1.0, "lights_front": 1.0, "lights_rear": 1.0, "interior": 1.0}
WEIGHT_PREFIX = {"wheel": 0.6, "tyre": 1.0, "disc": 0.25, "caliper": 1.0, "door": 1.0}


def weight(k, lvl):
    # glass stays at full density in the hero LOD: collapse decimation folded the rear window there
    # and produced a speckled pattern in EEVEE (19k triangles, LOD1/LOD2 decimate it normally).
    if k == "glass" and lvl == 0:
        return 50.0
    return WEIGHT.get(k, WEIGHT_PREFIX.get(k.split("_")[0], 1.0))


def plan_goals(counts, target, floor, lvl):
    """Solve one factor r so that sum(min(n, max(floor, r*w*n))) == target."""
    lo_r, hi_r = 0.0, 10.0
    for _ in range(80):
        r = (lo_r + hi_r) / 2
        tot = sum(min(n, max(floor, r * weight(k, lvl) * n)) for k, n in counts.items())
        lo_r, hi_r = (lo_r, r) if tot > target else (r, hi_r)
    return {k: int(min(n, max(floor, lo_r * weight(k, lvl) * n))) for k, n in counts.items()}


def decimate_from_base(ob, base_me, goal, symmetric):
    """Decimate a copy of base_me toward goal triangles; retry with a corrected ratio if it stalls."""
    base_me.calc_loop_triangles()
    n0 = len(base_me.loop_triangles)
    old = ob.data
    ob.data = base_me.copy()
    if old is not base_me and old.users == 0:
        bpy.data.meshes.remove(old)
    if goal >= n0:
        return n0
    ratio = goal / n0
    work = ob.data
    for attempt in range(4):
        ob.data = work.copy()
        decimate_to(ob, ratio, symmetric)
        n = tri_count(ob)
        if n <= goal * 1.08 or attempt == 3:
            break
        ratio *= goal / n
        bad = ob.data
        ob.data = work
        bpy.data.meshes.remove(bad)
    if work.users == 0:
        bpy.data.meshes.remove(work)
    return n


counts0 = {k: tri_count(o) for k, o in final.items()}
REPORT["tris_before_decimation"] = counts0
base = {k: o.data.copy() for k, o in final.items()}
goals0 = plan_goals(counts0, HERO_TARGET, 600, 0)
for k, ob in final.items():
    decimate_from_base(ob, base[k], goals0[k], k in SYMMETRIC)
    shade(ob.data)
REPORT["goals"] = {"LOD0": goals0}

# hierarchy: door glass under doors, wing under trunk, all under a root empty per LOD
def parent_keep(child, parent, mw=None):
    """Parent without a parent-inverse matrix: the child's local transform is relative to its parent."""
    bpy.context.view_layer.update()
    mw = (mw or child.matrix_world).copy()
    child.parent = parent
    child.matrix_parent_inverse = Matrix.Identity(4)
    child.matrix_basis = parent.matrix_world.inverted() @ mw


root0 = bpy.data.objects.new("bnr34", None); coll.objects.link(root0)
for k, ob in final.items():
    ob.data.name = k
parent_keep(final["door_glass_L"], final["door_L"])
parent_keep(final["door_glass_R"], final["door_R"])
parent_keep(final["wing"], final["trunk"])
bpy.context.view_layer.update()
for k, ob in final.items():
    if ob.parent is None:
        parent_keep(ob, root0)

lods = {0: final}
for lvl, target, floor in ((1, LOD1_TARGET, 120), (2, LOD2_TARGET, 24)):
    root = bpy.data.objects.new("bnr34_LOD%d" % lvl, None); coll.objects.link(root)
    cur = {}
    for k, ob in final.items():
        o = ob.copy(); o.data = ob.data.copy()
        o.name = "%s_LOD%d" % (k, lvl); o.data.name = o.name
        coll.objects.link(o)
        cur[k] = o
    for k, o in cur.items():          # parents first (root children), then door glass / wing
        if final[k].parent is root0:
            parent_keep(o, root, final[k].matrix_world)
    for k, o in cur.items():
        p = final[k].parent
        if p is not root0:
            parent_keep(o, cur[[kk for kk, v in final.items() if v is p][0]], final[k].matrix_world)
    goals = plan_goals(counts0, target, floor, lvl)
    for k, o in cur.items():
        b = base[k]
        if k == "grille":
            # honeycomb grilles are hundreds of loose cells: fuse them into one dark sheet for the far LODs
            tmp = bpy.data.objects.new("tmp_grille", b.copy()); coll.objects.link(tmp)
            sol = tmp.modifiers.new("sol", "SOLIDIFY"); sol.thickness = 0.004; sol.offset = 0.0
            dg = bpy.context.evaluated_depsgraph_get()
            me = bpy.data.meshes.new_from_object(tmp.evaluated_get(dg), depsgraph=dg)
            tmp.modifiers.remove(sol); old = tmp.data; tmp.data = me; bpy.data.meshes.remove(old)
            voxel_remesh(tmp, 0.006 if lvl == 1 else 0.010)
            tmp.data.materials.clear(); tmp.data.materials.append(bpy.data.materials["trim_black"])
            b = tmp.data
            bpy.data.objects.remove(tmp)
        decimate_from_base(o, b, goals[k], k in SYMMETRIC)
        if b is not base[k] and b.users == 0:
            bpy.data.meshes.remove(b)
        o.data.name = o.name
        shade(o.data, 35)
    REPORT["goals"]["LOD%d" % lvl] = goals
    lods[lvl] = cur
bpy.context.view_layer.update()

REPORT["triangles"] = {("LOD%d" % l): {k: tri_count(o) for k, o in d.items()} for l, d in lods.items()}
for l in REPORT["triangles"]:
    REPORT["triangles"][l]["_total"] = sum(v for k, v in REPORT["triangles"][l].items() if k != "_total")
log("triangles", {l: REPORT["triangles"][l]["_total"] for l in REPORT["triangles"]})

# ---------------------------------------------------------------- 10. final measurements (hero)
def bounds_of(keys):
    return world_bounds([final[k] for k in keys])


body_keys = ["body", "hood", "trunk", "wing", "door_L", "door_R", "glass", "lights_front", "lights_rear"]
lo, hi = bounds_of(body_keys)
wheel_keys = [k for k in final if k.split("_")[0] in ("wheel", "tyre", "disc", "caliper")]
lo_wh, hi_wh = bounds_of(wheel_keys)
lo_bd, hi_bd = world_bounds([final["body"]])
# width excl. mirrors: body + doors without mirror region -> use body object only (mirrors live on doors)
door_skin_x = 0.0
for side in ("door_L", "door_R"):
    ob = final[side]
    for v in ob.data.vertices:
        w = ob.matrix_world @ v.co
        if w.z < 0.85:  # below the mirror
            door_skin_x = max(door_skin_x, abs(w.x))
wc = {c: final["wheel_" + c].matrix_world.translation for c in ("FL", "FR", "RL", "RR")}
tyre_planes = {}
for c in ("FL", "FR", "RL", "RR"):
    lo_x, hi_x = world_bounds([final["tyre_" + c]])
    tyre_planes[c] = (lo_x.x + hi_x.x) / 2
lo_ty, hi_ty = world_bounds([final["tyre_FL"]])
REPORT["final"] = dict(
    length=hi.y - lo.y, y_front=hi.y, y_rear=lo.y,
    width_body_excl_mirrors=max(hi_bd.x - lo_bd.x, 2 * door_skin_x),
    width_incl_mirrors=hi.x - lo.x,
    height=max(hi.z, hi_wh.z) - min(lo.z, lo_wh.z), z_min=min(lo.z, lo_wh.z), z_max=hi.z,
    x_centre=(hi.x + lo.x) / 2,
    wheelbase=(wc["FL"].y + wc["FR"].y) / 2 - (wc["RL"].y + wc["RR"].y) / 2,
    track_front=tyre_planes["FR"] - tyre_planes["FL"], track_rear=tyre_planes["RR"] - tyre_planes["RL"],
    wheel_lateral_offset_front=(tyre_planes["FR"] + tyre_planes["FL"]) / 2,
    wheel_lateral_offset_rear=(tyre_planes["RR"] + tyre_planes["RL"]) / 2,
    tyre_diameter=hi_ty.z - lo_ty.z, tyre_width=hi_ty.x - lo_ty.x,
    wheel_centres={c: list(v) for c, v in wc.items()},
    front_overhang=hi.y - (wc["FL"].y + wc["FR"].y) / 2,
    rear_overhang=(wc["RL"].y + wc["RR"].y) / 2 - lo.y,
)
log("final", REPORT["final"])

# ---------------------------------------------------------------- 11. purge images and unused data
for img in list(bpy.data.images):
    bpy.data.images.remove(img)
for m in list(bpy.data.materials):
    if m.name not in new_mats:
        bpy.data.materials.remove(m)
for w in list(bpy.data.worlds):
    bpy.data.worlds.remove(w)
for cam in list(bpy.data.cameras):
    bpy.data.cameras.remove(cam)
for l in list(bpy.data.lights):
    bpy.data.lights.remove(l)
for c in list(bpy.data.curves):
    bpy.data.curves.remove(c)
for t in list(bpy.data.textures):
    bpy.data.textures.remove(t)
for ng in list(bpy.data.node_groups):
    bpy.data.node_groups.remove(ng)
bpy.data.orphans_purge(do_local_ids=True, do_linked_ids=True, do_recursive=True)
scene.unit_settings.system = "METRIC"
scene.unit_settings.scale_length = 1.0
scene.render.engine = "BLENDER_EEVEE"
REPORT["images_left"] = [i.name for i in bpy.data.images]
REPORT["materials"] = sorted(m.name for m in bpy.data.materials)
REPORT["objects"] = [{"name": o.name, "parent": o.parent.name if o.parent else None,
                      "origin": list(o.matrix_world.translation), "type": o.type,
                      "materials": [m.name for m in o.data.materials] if o.type == "MESH" else []}
                     for o in sorted(bpy.data.objects, key=lambda o: o.name)]
bpy.ops.wm.save_as_mainfile(filepath=OUT_BLEND, compress=True)
json.dump(REPORT, open(OUT_REPORT, "w"), indent=1, default=str)
log("saved", OUT_BLEND)
