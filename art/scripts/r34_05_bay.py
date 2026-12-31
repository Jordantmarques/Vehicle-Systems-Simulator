# ENG-001-M5 (technical_artist): G-BAY body additions. Engine-bay liner, hood hinge hardware, pick proxies and the
# engine mount point, added to the cleaned R34 body (ENG-001-M3).
#
# Usage (repo root):
#   blender -b art/blender/bnr34_body.blend --python art/scripts/r34_05_bay.py -- <out.blend>
# Then export with art/scripts/r34_02_export.py and check with art/scripts/r34_06_bay_clearance.py.
# The input .blend is only read; the result is saved to <out.blend>.
#
# Frame: Blender car frame, Z up, front +Y, right +X (Godot: X = x, Y = z, Z = -y). Metres.
# Every dimension below is an ESTIMATE fitted to the measured body (hood underside, grille, inner body sides,
# front wheel envelope, interior bulkhead), not taken from a drawing of the real car. Measured values are noted.
import bpy, bmesh, math, sys
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index("--") + 1:]
OUT = argv[0]

# ---- measured on the cleaned body (art/blender/bnr34_body.blend, hero LOD) ----
FIREWALL_Y = 0.970            # front face of the interior bulkhead (ray, z 0.5 and 0.7)
GRILLE_Y = 2.064              # nearest grille surface seen from the bay (ray +Y, x 0 / 0.3)
AXLE_Y, AXLE_Z = 1.3325, 0.343  # front axle (wheel_FL origin)
TYRE_R, TYRE_IN_X = 0.343, 0.613  # tyre radius, tyre inner face |x|
HOOD_PIVOT = Vector((0.0, 0.759, 0.941))  # hood origin (ENG-001-M3: Godot (0, 0.941, -0.759))
# hood underside z (ray up): 0.966 at y 1.00 x 0, 0.888 at y 1.66 x 0; at |x| 0.6: 0.939 (y 1.00), 0.758 (y 1.96)

# ---- bay liner (estimates fitted inside the measured envelope) ----
APRON_X0, APRON_X1 = 0.585, 0.600    # inner fender apron, 28 mm inside the tyre's inner face
FLANGE_X1 = 0.800                    # apron top flange, out to the inner body side (0.77-0.86 measured)
BAY_Y0, BAY_Y1 = FIREWALL_Y, 1.950   # firewall to the radiator support
FLOOR_Z0, FLOOR_Z1 = 0.140, 0.150    # undertray (body lowest point 0.120)
TOP_Z = 0.740                        # apron/flange top: 18 mm under the lowest hood underside over it (0.758)
RAD_Y0, RAD_Y1 = 1.950, 1.970        # radiator support panel; grille is at 2.064
RAD_Z1 = 0.740
TUB_R0 = TYRE_R + 0.030              # wheel tub, 30 mm over the tyre
TUB_R1 = TUB_R0 + 0.010
TOWER = (0.480, APRON_X0, 1.250, 1.420, 0.520, TOP_Z)  # suspension tower (upper-arm mount), x0 x1 y0 y1 z0 z1

PAINT = bpy.data.materials["paint_blue_metallic"]   # the bay is body colour on the real car (convention)
BLACK = bpy.data.materials["trim_black"]            # plastic tubs and undertray


def add_box(bm, x0, x1, y0, y1, z0, z1, mi):
    before = set(bm.faces)
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(((x0+x1)/2, (y0+y1)/2, (z0+z1)/2)) @
                          Matrix.Diagonal((x1-x0, y1-y0, z1-z0, 1)))
    for f in set(bm.faces) - before: f.material_index = mi


def add_tub(bm, side, segs, mi):
    """Upper half of an annulus about the front axle (in the y-z plane), extruded across x: a closed shell."""
    x0, x1 = side * APRON_X1, side * FLANGE_X1
    xa, xb = min(x0, x1), max(x0, x1)
    ring = []
    for k in range(segs + 1):
        a = math.pi * k / segs   # 0 (front, +Y) .. pi (rear)
        # keep the tub behind the firewall plane out: clip the angle range so y >= BAY_Y0
        c, s = math.cos(a), math.sin(a)
        ring.append((c, s))
    before = set(bm.faces)
    vs = {}
    for xi, x in enumerate((xa, xb)):
        for k, (c, s) in enumerate(ring):
            for ri, r in enumerate((TUB_R0, TUB_R1)):
                y = max(AXLE_Y + r * c, BAY_Y0)
                vs[xi, k, ri] = bm.verts.new((x, y, AXLE_Z + r * s))
    F = bm.faces.new
    for k in range(segs):
        for xi in (0, 1):
            q = [vs[xi, k, 0], vs[xi, k + 1, 0], vs[xi, k + 1, 1], vs[xi, k, 1]]
            F(q if xi == 1 else q[::-1])
        F([vs[0, k, 0], vs[0, k + 1, 0], vs[1, k + 1, 0], vs[1, k, 0]])       # inner surface
        F([vs[0, k, 1], vs[1, k, 1], vs[1, k + 1, 1], vs[0, k + 1, 1]])       # outer surface
    for k in (0, segs):  # end caps
        q = [vs[0, k, 0], vs[1, k, 0], vs[1, k, 1], vs[0, k, 1]]
        F(q if k == 0 else q[::-1])
    for f in set(bm.faces) - before: f.material_index = mi
    bmesh.ops.recalc_face_normals(bm, faces=list(set(bm.faces) - before))


def liner_mesh(name, segs):
    bm = bmesh.new()
    P, B = 0, 1
    for side in (-1, 1):
        sx = lambda a, b: (min(side * a, side * b), max(side * a, side * b))
        add_box(bm, *sx(APRON_X0, APRON_X1), BAY_Y0, BAY_Y1, FLOOR_Z1, TOP_Z, P)            # apron
        add_box(bm, *sx(APRON_X1, FLANGE_X1), BAY_Y0, BAY_Y1 - 0.15, TOP_Z - 0.012, TOP_Z, P)  # top flange
        add_box(bm, *sx(TOWER[0], TOWER[1]), *TOWER[2:4], *TOWER[4:6], P)                   # suspension tower
        add_tub(bm, side, segs, B)                                                         # wheel tub
        # hood hinge, fixed half: bracket on the cowl at each side of the hood's rear edge
        # (a display part: the M3 hinge axis lies on the outer skin at the shut line, where no real pin could sit, so the
        # bracket stands under the cowl just ahead of the axis and meets the arm's rear end; not a working linkage)
        add_box(bm, *sx(0.585, 0.615), HOOD_PIVOT.y + 0.200, HOOD_PIVOT.y + 0.225, TOP_Z, HOOD_PIVOT.z - 0.036, P)
    add_box(bm, -APRON_X0, APRON_X0, BAY_Y0, BAY_Y1, FLOOR_Z0, FLOOR_Z1, B)                 # undertray
    add_box(bm, -APRON_X1, APRON_X1, BAY_Y0 - 0.015, BAY_Y0, FLOOR_Z0, 0.340, P)             # lower firewall (bulkhead starts 0.323)
    add_box(bm, -APRON_X0, APRON_X0, RAD_Y0, RAD_Y1, FLOOR_Z1, RAD_Z1, B)                   # radiator support / core
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    me.materials.append(PAINT); me.materials.append(BLACK)
    for p in me.polygons: p.use_smooth = False
    return me


def hinge_arm_mesh(name):
    """Moving half of the hood hinge, in the hood's local frame (origin at the hood pivot)."""
    bm = bmesh.new()
    for side in (-1, 1):
        x0, x1 = sorted((side * 0.590, side * 0.610))
        add_box(bm, x0, x1, 0.225, 0.370, -0.034, -0.024, 0)   # under the hood skin, ahead of the windscreen base (y 0.95)
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    me.materials.append(PAINT)
    return me


def link(name, me, parent, matrix=None):
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    o.parent = parent
    if matrix is not None:
        o.matrix_world = matrix
    return o


report = {}
for sfx, segs in (("", 24), ("_LOD1", 16), ("_LOD2", 8)):
    root = bpy.data.objects["bnr34" + sfx]
    link("bay_liner" + sfx, liner_mesh("bay_liner" + sfx, segs), root)
    hood = bpy.data.objects["hood" + sfx]
    arm = link("hood_hinge_arm" + sfx, hinge_arm_mesh("hood_hinge_arm" + sfx), hood)
    arm.matrix_parent_inverse = Matrix.Identity(4)
    arm.matrix_basis = Matrix.Identity(4)   # at the hood origin, which is the hinge axis
    bpy.context.view_layer.update()
    report["hood_origin" + sfx] = tuple(round(v, 4) for v in hood.matrix_world.translation)
    assert (hood.matrix_world.translation - HOOD_PIVOT).length < 1e-3, report
    assert hood.matrix_world.to_3x3().is_identity or (hood.matrix_world.to_3x3() - Matrix.Identity(3)).median_scale < 1e-6

# ---- pick proxies (one set; the app uses them for picking and zoom-to-pointer rays, never draws them) ----
pick = bpy.data.objects.new("bnr34_pick", None); bpy.context.scene.collection.objects.link(pick)
# pick_engine_bay (ART4, R32 L-B1): a closed grid volume over the bay footprint whose top follows the first skin above
# (shut hood underside, body, grille, lights, glass; hero LOD) minus PICK_MARGIN, capped at PICK_TOP_MAX, so it never
# stands above the outer skin. Measured by upward rays from PICK_RAY_Z at every grid point.
from mathutils.bvhtree import BVHTree
PICK_NX, PICK_NY, PICK_MARGIN, PICK_TOP_MAX, PICK_RAY_Z = 13, 21, 0.015, 0.930, 0.45
_dg = bpy.context.evaluated_depsgraph_get()
_V, _F = [], []
for _n in ("hood", "body", "grille", "lights_front", "glass"):
    _o = bpy.data.objects.get(_n)
    if _o is None or _o.type != "MESH":
        continue
    _me = _o.evaluated_get(_dg).to_mesh(); _me.calc_loop_triangles(); _b = len(_V)
    _V += [_o.matrix_world @ v.co for v in _me.vertices]; _F += [tuple(_b + i for i in t.vertices) for t in _me.loop_triangles]
_skin = BVHTree.FromPolygons(_V, _F)
bm = bmesh.new()
T, Bt = {}, {}
pick_no_hit = 0
for i in range(PICK_NX):
    for j in range(PICK_NY):
        x = -APRON_X0 + 2 * APRON_X0 * i / (PICK_NX - 1); y = BAY_Y0 + (RAD_Y0 - BAY_Y0) * j / (PICK_NY - 1)
        h = _skin.ray_cast(Vector((x, y, PICK_RAY_Z)), Vector((0, 0, 1)), 2.0)
        if h[0] is None:
            pick_no_hit += 1
        z = PICK_TOP_MAX if h[0] is None else min(PICK_TOP_MAX, h[0].z - PICK_MARGIN)
        T[i, j] = bm.verts.new((x, y, max(z, FLOOR_Z1 + 0.05)))
        Bt[i, j] = bm.verts.new((x, y, FLOOR_Z1))
for i in range(PICK_NX - 1):
    for j in range(PICK_NY - 1):
        bm.faces.new([T[i, j], T[i + 1, j], T[i + 1, j + 1], T[i, j + 1]])
        bm.faces.new([Bt[i, j], Bt[i, j + 1], Bt[i + 1, j + 1], Bt[i + 1, j]])
ring = ([(i, 0) for i in range(PICK_NX - 1)] + [(PICK_NX - 1, j) for j in range(PICK_NY - 1)] +
        [(i, PICK_NY - 1) for i in range(PICK_NX - 1, 0, -1)] + [(0, j) for j in range(PICK_NY - 1, 0, -1)])
for k in range(len(ring)):
    a_, b_ = ring[k], ring[(k + 1) % len(ring)]
    bm.faces.new([Bt[a_], Bt[b_], T[b_], T[a_]])
bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
me = bpy.data.meshes.new("pick_engine_bay"); bm.to_mesh(me); bm.free()
link("pick_engine_bay", me, pick)
report["pick_engine_bay"] = {"grid": [PICK_NX, PICK_NY], "margin_m": PICK_MARGIN, "no_hit_points": pick_no_hit}
pts = []
for o in bpy.data.objects["bnr34_LOD2"].children_recursive:
    if o.type == "MESH" and not o.name.startswith("bay_liner") and not o.name.startswith("hood_hinge"):
        pts += [o.matrix_world @ v.co for v in o.data.vertices]
bm = bmesh.new()
for p in pts: bm.verts.new(p)
res = bmesh.ops.convex_hull(bm, input=bm.verts)
hull_verts = {v for f in bm.faces for v in f.verts}
bmesh.ops.delete(bm, geom=[v for v in bm.verts if v not in hull_verts], context="VERTS")
me = bpy.data.meshes.new("pick_body"); bm.to_mesh(me); bm.free()
link("pick_body", me, pick)

# ---- engine mount: the app places the engine's `engine_origin` (crank axis at the bellhousing face) here ----
# Placement estimate: the D5 concept's crank height (z 0.40); the bellhousing face 5 mm ahead of the interior
# stand-in's floor lip, which reaches y 1.000 at z 0.32-0.40 (measured), i.e. 35 mm ahead of the firewall face.
mount = bpy.data.objects.new("engine_mount", None); bpy.context.scene.collection.objects.link(mount)
mount.location = (0.0, 1.005, 0.400)

# R26 H-1: uncompressed, without window-manager or file-browser state (no local paths), scannable by privacy_check
_ids = set(bpy.data.scenes) | set(bpy.data.objects) | set(bpy.data.collections)
bpy.data.libraries.write(OUT, _ids, path_remap="NONE", fake_user=False, compress=False)
tris = {}
for o in bpy.data.objects:
    if o.type == "MESH" and (o.name.startswith(("bay_liner", "hood_hinge_arm", "pick_"))):
        o.data.calc_loop_triangles(); tris[o.name] = len(o.data.loop_triangles)
print("BAY " + str(sorted(tris.items())))
print("MOUNT", tuple(round(v, 4) for v in mount.location), report)
