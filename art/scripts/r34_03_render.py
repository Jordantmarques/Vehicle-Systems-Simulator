# ENG-001-M3 | Review renders of the cleaned R34 in a neutral studio (EEVEE, 1600x900).
# Usage: blender -b art/blender/bnr34_body.blend --python r34_03_render.py -- <out_dir> <prefix> <views> [lod]
#   views: comma list of threequarter_front, side, threequarter_rear, top, open, xray, wheel, front, rear
#   lod:   0 (default), 1 or 2 - which LOD root is shown; "all" puts LOD0/1/2 side by side.
# Nothing is saved back to the .blend.
import bpy, sys, math, os
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
out_dir, prefix, views = argv[0], argv[1], argv[2].split(",")
lod = argv[3] if len(argv) > 3 else "0"
scene = bpy.context.scene
ROOTS = {"0": "bnr34", "1": "bnr34_LOD1", "2": "bnr34_LOD2"}


def descendants(ob):
    out = [ob]
    for c in ob.children:
        out += descendants(c)
    return out


for k, rn in ROOTS.items():
    show = (lod == "all") or (k == lod)
    for o in descendants(bpy.data.objects[rn]):
        o.hide_render = not show
if lod == "all":   # spread the three LODs along X for a comparison image
    for i, k in enumerate(("0", "1", "2")):
        bpy.data.objects[ROOTS[k]].location.x = (i - 1) * 2.6

# ---------------------------------------------------------------- studio
for o in list(bpy.data.objects):
    if o.type in {"CAMERA", "LIGHT"}:
        bpy.data.objects.remove(o)
mat_floor = bpy.data.materials.new("studio_floor")
mat_floor.use_nodes = True
b = mat_floor.node_tree.nodes["Principled BSDF"]
b.inputs["Base Color"].default_value = (0.42, 0.42, 0.43, 1)
b.inputs["Roughness"].default_value = 0.6
# cyclorama: floor plus a curved back wall, one mesh
import bmesh
bm = bmesh.new()
R, W, D = 6.0, 60.0, 40.0
prof = [(-D, 0.0), (8.0, 0.0)] + [(8.0 + R * math.sin(a), R - R * math.cos(a)) for a in [i * (math.pi / 2) / 12 for i in range(1, 13)]] + [(8.0 + R, 25.0)]
rows = []
for xw in (-W / 2, W / 2):
    rows.append([bm.verts.new((xw, y, z)) for (y, z) in prof])
for i in range(len(prof) - 1):
    bm.faces.new((rows[0][i], rows[1][i], rows[1][i + 1], rows[0][i + 1]))
me = bpy.data.meshes.new("cyclorama"); bm.to_mesh(me); bm.free()
for p in me.polygons:
    p.use_smooth = True
me.materials.append(mat_floor)
cyc = bpy.data.objects.new("cyclorama", me); scene.collection.objects.link(cyc)


def add_area(name, loc, target, power, size):
    l = bpy.data.lights.new(name, "AREA"); l.energy = power; l.size = size; l.shape = "DISK"
    o = bpy.data.objects.new(name, l); scene.collection.objects.link(o)
    o.location = loc
    d = Vector(target) - Vector(loc)
    o.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
    return o


add_area("key", (-5.0, 4.0, 6.0), (0, 0, 0.5), 700, 5.0)
add_area("fill", (6.0, 2.0, 4.0), (0, 0, 0.5), 250, 6.0)
add_area("rim", (0.0, -7.0, 5.0), (0, 0, 0.5), 400, 5.0)
add_area("top", (0.0, 0.0, 8.0), (0, 0, 0), 350, 8.0)
world = bpy.data.worlds.new("studio_world"); scene.world = world
world.use_nodes = True
world.node_tree.nodes["Background"].inputs["Color"].default_value = (0.25, 0.25, 0.27, 1)
world.node_tree.nodes["Background"].inputs["Strength"].default_value = 0.35

scene.render.engine = "BLENDER_EEVEE"
scene.render.resolution_x, scene.render.resolution_y = 1600, 900
scene.render.resolution_percentage = 100
try:
    scene.eevee.taa_render_samples = 64
    scene.eevee.use_shadows = True
    scene.eevee.use_raytracing = True
except Exception:
    pass
scene.view_settings.view_transform = "AgX"
scene.render.image_settings.file_format = "PNG"
scene.render.image_settings.color_mode = "RGB"
scene.render.image_settings.color_depth = "8"
scene.render.image_settings.compression = 100

cam_data = bpy.data.cameras.new("cam")
cam = bpy.data.objects.new("cam", cam_data); scene.collection.objects.link(cam); scene.camera = cam


def aim(loc, target, lens=50, ortho=None, roll=0.0):
    cam.location = loc
    d = Vector(target) - Vector(loc)
    cam.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
    if roll:
        cam.rotation_euler.rotate_axis("Z", roll)
    cam_data.type = "ORTHO" if ortho else "PERSP"
    if ortho:
        cam_data.ortho_scale = ortho
    cam_data.lens = lens
    cam_data.clip_end = 200


# Blender frame of the asset: front +Y, left side -X, up +Z (see ENG-001_model_cleanup.md)
VIEWS = {
    "threequarter_front": dict(loc=(-5.6, 6.2, 2.3), target=(0, 0.1, 0.55), lens=50),
    "side": dict(loc=(-12.0, 0.0, 0.9), target=(0, 0.0, 0.62), lens=85),
    "threequarter_rear": dict(loc=(-5.6, -6.4, 2.4), target=(0, -0.1, 0.6), lens=50),
    "top": dict(loc=(0.0, 0.0, 15.0), target=(0, 0, 0), ortho=5.6, roll=0.0),
    "open": dict(loc=(-5.2, 6.6, 3.2), target=(0, 0.0, 0.6), lens=45),
    "xray": dict(loc=(-5.6, 6.2, 2.3), target=(0, 0.1, 0.55), lens=50),
    "wheel": dict(loc=(-2.6, 2.2, 0.55), target=(-0.75, 1.33, 0.34), lens=50),
    "front": dict(loc=(0.0, 11.0, 0.9), target=(0, 0, 0.62), lens=85),
    "rear": dict(loc=(0.0, -11.0, 0.9), target=(0, 0, 0.62), lens=85),
    "lods": dict(loc=(-10.5, 3.5, 3.0), target=(0, 0, 0.5), lens=40),
    "cowl": dict(loc=(-1.2, 2.2, 1.6), target=(0, 0.75, 0.92), lens=50),
}
def suffix(name):
    return "" if lod in ("0", "all") else "_LOD" + lod


def obj(name):
    return bpy.data.objects.get(name + suffix(name))


def set_open(angle_deg):
    a = math.radians(angle_deg)
    obj("door_L").rotation_euler = (0, 0, -a)
    obj("door_R").rotation_euler = (0, 0, a)
    obj("hood").rotation_euler = (a, 0, 0)
    obj("trunk").rotation_euler = (-a, 0, 0)


os.makedirs(out_dir, exist_ok=True)
for v in views:
    p = VIEWS[v]
    aim(p["loc"], p["target"], p.get("lens", 50), p.get("ortho"), p.get("roll", 0.0))
    if v == "top":
        cam.rotation_euler = (0, 0, math.radians(90))   # car length horizontal, front to the left
    set_open(45 if v == "open" else 0)
    glass_alpha = {}
    if v == "xray":   # transparent body check: paint and glass see-through, interior visible
        for m in bpy.data.materials:
            if m.name in ("paint_blue_metallic", "glass", "trim_black", "lens_clear", "rubber_trim"):
                bs = m.node_tree.nodes["Principled BSDF"]
                glass_alpha[m.name] = bs.inputs["Alpha"].default_value
                bs.inputs["Alpha"].default_value = 0.18
                m.surface_render_method = "BLENDED"
    scene.render.filepath = os.path.join(out_dir, "%s_%s.png" % (prefix, v))
    bpy.ops.render.render(write_still=True)
    for n, a in glass_alpha.items():
        bpy.data.materials[n].node_tree.nodes["Principled BSDF"].inputs["Alpha"].default_value = a
    size = os.path.getsize(scene.render.filepath)
    print("[render]", scene.render.filepath, size)
set_open(0)
