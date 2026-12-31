# ENG-001-M5 (technical_artist): engine-in-bay clearance check (G-BAY), rerun for every engine model.
#
# Usage (repo root):
#   blender -b <body_with_bay.blend> --python art/scripts/r34_06_bay_clearance.py -- <engine.glb> <out.json> [<render.png>]
# Places the engine glb so its `engine_origin` sits on the body's `engine_mount` (no rotation: both are in the
# car frame, front +Y, Z up), then reports, on the hero LOD:
#   - vertical gap from every engine vertex up to the shut hood's underside (minimum and where);
#   - nearest distance from the engine to the bay liner, the interior bulkhead, the body and the grille;
#   - triangle overlaps between the engine and each fixed part (expected 0);
#   - a hood sweep 0..58 deg (hood + hinge arm against body, glass, liner and engine), 2 deg steps.
# Optional: renders the engine in the car with the hood at 58 deg, from the D5 in-car camera.
import bpy, sys, json, math
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree

argv = sys.argv[sys.argv.index("--") + 1:]
GLB, OUT = argv[0], argv[1]
PNG = argv[2] if len(argv) > 2 else None

before = set(bpy.data.objects)
bpy.ops.import_scene.gltf(filepath=GLB)
new = set(bpy.data.objects) - before
eng = next(o for o in new if o.name == "engine" or o.name.startswith("engine.") and o.parent is None)
origin = next(o for o in new if o.name.startswith("engine_origin"))
mount = bpy.data.objects["engine_mount"]
bpy.context.view_layer.update()
eng.matrix_world = Matrix.Translation(mount.matrix_world.translation - origin.matrix_world.translation) @ eng.matrix_world
bpy.context.view_layer.update()
eng_meshes = [o for o in new if o.type == "MESH"]


def tris_of(obs, extra=None):
    vs, ps = [], []
    for o in obs:
        mw = o.matrix_world if extra is None else extra @ o.matrix_world
        me = o.data; me.calc_loop_triangles(); b = len(vs)
        vs += [mw @ v.co for v in me.vertices]; ps += [tuple(b + i for i in t.vertices) for t in me.loop_triangles]
    return vs, ps


def tree(obs, extra=None):
    vs, ps = tris_of(obs, extra)
    return BVHTree.FromPolygons(vs, ps, epsilon=0.0)


O = bpy.data.objects
fixed = {n: [O[n]] for n in ("bay_liner", "interior", "body", "grille", "glass")}
hood_parts = [O["hood"], O["hood_hinge_arm"]]
eng_tree = tree(eng_meshes)
eng_vs, _ = tris_of(eng_meshes)
rep = {"engine_glb": GLB.replace("\\", "/").split("/")[-1], "engine_mount_car": [round(v, 4) for v in mount.location],
       "engine_vertices": len(eng_vs)}

# vertical gap to the shut hood
hood_tree = tree([O["hood"]])
best = (1e9, None)
for v in eng_vs:
    h = hood_tree.ray_cast(v, Vector((0, 0, 1)), 1.0)
    if h[0] is not None and h[3] < best[0]:
        best = (h[3], v)
rep["hood_gap_min_m"] = round(best[0], 4)
rep["hood_gap_min_at_car"] = [round(c, 3) for c in best[1]] if best[1] else None
rep["engine_bounds_car"] = {"min": [round(min(v[i] for v in eng_vs), 4) for i in range(3)],
                            "max": [round(max(v[i] for v in eng_vs), 4) for i in range(3)]}

# nearest distances and overlaps against fixed parts
for n, obs in fixed.items():
    t = tree(obs)
    d = min((t.find_nearest(v)[3] for v in eng_vs), default=None)
    rep[f"nearest_{n}_m"] = round(d, 4) if d is not None else None
    rep[f"overlap_pairs_{n}"] = len(eng_tree.overlap(t))
rep["overlap_pairs_hood_shut"] = len(eng_tree.overlap(tree(hood_parts)))

# hood sweep about the hood pivot: positive rotation about +X raises the front edge (M3 notes: Godot +X positive)
piv = O["hood"].matrix_world.translation.copy()
fixed_trees = {n: tree(fixed[n]) for n in ("body", "glass", "bay_liner", "grille")}
fixed_trees["engine"] = eng_tree
sweep = {}
for a in range(0, 60, 2):
    deg = min(a, 58)
    rot = Matrix.Translation(piv) @ Matrix.Rotation(math.radians(deg), 4, "X") @ Matrix.Translation(-piv)
    row = {}
    for part in hood_parts:
        ht = tree([part], rot)
        for n, t in fixed_trees.items():
            k = len(ht.overlap(t))
            if k: row[f"{part.name}~{n}"] = k
    sweep[str(deg)] = row
rep["hood_sweep_overlap_pairs"] = sweep
rep["hood_open_direction_check_front_edge_z_at_58"] = round(
    (Matrix.Translation(piv) @ Matrix.Rotation(math.radians(58), 4, "X") @ Matrix.Translation(-piv) @ Vector((0, 2.18, 0.70))).z, 3)

# pick proxy vs the outer skin (ART4, R32 L-B1; the sampling of the reviewer's pick_check.py): 59 x 50 vertical rays
# over the bay footprint; at each, the pick top (first hit from above on pick_engine_bay) must not stand above the
# outer skin (first hit from above on hood, body, grille, front lights, glass), shut hood.
skin_tree = tree([O[n] for n in ("hood", "body", "grille", "lights_front", "glass") if n in O])
pick_tree = tree([O["pick_engine_bay"]])
prot, worst_p, nohit_skin, samples = 0, (0.0, None), 0, 0
for i in range(59):
    for j in range(50):
        x = -0.585 + 1.17 * i / 58; y = 0.97 + 0.98 * j / 49
        samples += 1
        hs = skin_tree.ray_cast(Vector((x, y, 3.0)), Vector((0, 0, -1)), 5.0)
        hp = pick_tree.ray_cast(Vector((x, y, 3.0)), Vector((0, 0, -1)), 5.0)
        if hs[0] is None:
            nohit_skin += 1; continue
        if hp[0] is not None and hp[0].z > hs[0].z:
            prot += 1
            if hp[0].z - hs[0].z > worst_p[0]:
                worst_p = (hp[0].z - hs[0].z, (round(x, 3), round(y, 3)))
rep["pick_engine_bay_vs_skin"] = {"samples": samples, "pick_top_above_outer_skin": prot, "skin_no_hit": nohit_skin,
                                  "max_protrusion_m": round(worst_p[0], 4), "max_at_car_xy": worst_p[1]}
json.dump(rep, open(OUT, "w", newline="\n"), indent=1, sort_keys=True)
print("CLEARANCE " + json.dumps({k: v for k, v in rep.items() if k != "hood_sweep_overlap_pairs"}, sort_keys=True))

if PNG:
    sc = bpy.context.scene
    for o in list(sc.objects):
        if o.name.startswith(("bnr34_LOD1", "bnr34_LOD2", "bnr34_pick")) or "_LOD1" in o.name or "_LOD2" in o.name or o.name.startswith("pick_"):
            o.hide_render = True
    hood = O["hood"]
    hood.matrix_world = Matrix.Translation(piv) @ Matrix.Rotation(math.radians(58), 4, "X") @ Matrix.Translation(-piv) @ hood.matrix_world
    sc.render.engine = "BLENDER_EEVEE"; sc.render.resolution_x, sc.render.resolution_y = 1600, 900
    vt = [i.identifier for i in sc.view_settings.bl_rna.properties["view_transform"].enum_items]
    sc.view_settings.view_transform = "AgX" if "AgX" in vt else "Filmic"
    w = bpy.data.worlds.new("w"); sc.world = w; w.use_nodes = True
    w.node_tree.nodes["Background"].inputs[0].default_value = (0.028, 0.030, 0.034, 1)
    bpy.ops.mesh.primitive_plane_add(size=30, location=(0, 0, 0))
    fm = bpy.data.materials.new("floor"); fm.use_nodes = True
    fm.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.035, 0.037, 0.041, 1)
    bpy.context.active_object.data.materials.append(fm)
    for nm, loc, e, s, rot in (("key", (3.0, 3.0, 4.0), 260, 3.0, (40, 0, 135)), ("fill", (-3.5, 1.0, 2.5), 90, 4.0, (60, 0, -110)),
                               ("rim", (0.0, -4.0, 3.0), 120, 3.0, (-55, 0, 0)), ("top", (0.0, 1.4, 3.0), 120, 2.0, (0, 0, 0))):
        l = bpy.data.lights.new(nm, "AREA"); l.energy = e; l.size = s
        lo = bpy.data.objects.new(nm, l); lo.location = loc; lo.rotation_euler = [math.radians(x) for x in rot]
        sc.collection.objects.link(lo)
    cam = bpy.data.cameras.new("cam"); co = bpy.data.objects.new("cam", cam); sc.collection.objects.link(co); sc.camera = co
    co.location = (2.9, 4.1, 2.35); cam.lens = 40
    co.rotation_euler = (Vector((0.0, 1.25, 0.55)) - co.location).to_track_quat("-Z", "Y").to_euler()
    for a in dir(sc.render):   # R26 H-1: no render metadata stamps (Blender writes the file path into the PNG)
        if a.startswith("use_stamp"):
            try: setattr(sc.render, a, False)
            except Exception: pass
    sc.render.filepath = PNG
    bpy.ops.render.render(write_still=True)
    import os; sys.dont_write_bytecode = True; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import privacy_check
    privacy_check.strip_png(PNG)
