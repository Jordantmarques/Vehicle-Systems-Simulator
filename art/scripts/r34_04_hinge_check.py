# ENG-001-M3 | Hinge sweep: does a door / hood / trunk intersect the fixed body while it opens?
# Usage: blender -b art/blender/bnr34_body.blend --python r34_04_hinge_check.py -- <out.json> [lod_suffix]
# Uses BVH triangle overlap between the moving part (incl. its children) and the fixed parts.
# Overlap at 0 deg is expected where panels touch along shut lines; what matters is the trend.
import bpy, sys, json, math
from mathutils import Matrix
from mathutils.bvhtree import BVHTree

argv = sys.argv[sys.argv.index("--") + 1:]
out = argv[0]
sfx = argv[1] if len(argv) > 1 else "_LOD1"
dg = bpy.context.evaluated_depsgraph_get()


def bvh(obs, extra=Matrix.Identity(4), pivot=None):
    verts, polys = [], []
    for ob in obs:
        mw = ob.matrix_world
        if pivot is not None:
            mw = pivot @ extra @ pivot.inverted() @ mw
        me = ob.data
        me.calc_loop_triangles()
        base = len(verts)
        verts += [mw @ v.co for v in me.vertices]
        polys += [tuple(base + i for i in t.vertices) for t in me.loop_triangles]
    return BVHTree.FromPolygons(verts, polys, epsilon=0.0)


O = lambda n: bpy.data.objects[n + sfx]
fixed = [O(n) for n in ("body", "glass", "lights_front", "lights_rear", "grille", "interior")]
fixed_tree = bvh(fixed)
parts = {
    "door_L": ([O("door_L"), O("door_glass_L")], "Z", -1),
    "door_R": ([O("door_R"), O("door_glass_R")], "Z", 1),
    "hood": ([O("hood")], "X", 1),
    "trunk": ([O("trunk"), O("wing")], "X", -1),
}
res = {}
for name, (obs, axis, sign) in parts.items():
    piv = Matrix.Translation(obs[0].matrix_world.translation)
    row = {}
    for deg in range(0, 75, 5):
        R = Matrix.Rotation(math.radians(sign * deg), 4, axis)
        t = bvh(obs, R, piv)
        row[deg] = len(t.overlap(fixed_tree))
    res[name] = row
    print("[hinge]", name, row)
json.dump({"lod": sfx or "_LOD0", "overlapping_triangle_pairs_by_angle_deg": res}, open(out, "w"), indent=1)
