# ENG-001-M3 | Export the cleaned R34 to glTF binary (+Y up) and verify the file.
# Usage: blender -b art/blender/bnr34_body.blend --python r34_02_export.py -- <out.glb> <verify.json>
# Checks: no images/textures/cameras/lights in the glb, Principled-only materials, node names,
# triangle counts per LOD, Godot frame (front toward -Z, up +Y, origin on the ground at mid-wheelbase).
import bpy, sys, json, struct, os

argv = sys.argv[sys.argv.index("--") + 1:]
out_glb, out_json = argv[0], argv[1]

# Principled-only check before export
bad = []
for m in bpy.data.materials:
    if m.node_tree:
        kinds = {n.bl_idname for n in m.node_tree.nodes}
        if kinds - {"ShaderNodeBsdfPrincipled", "ShaderNodeOutputMaterial"}:
            bad.append((m.name, sorted(kinds)))
assert not bad, bad
assert len(bpy.data.images) == 0, [i.name for i in bpy.data.images]

kw = dict(filepath=out_glb, export_format="GLB", export_yup=True, use_selection=False,
          export_apply=True, export_materials="EXPORT", export_cameras=False, export_lights=False,
          export_extras=False, export_animations=False, export_texcoords=True, export_normals=True)
try:
    bpy.ops.export_scene.gltf(**kw, export_image_format="NONE")
except TypeError:
    bpy.ops.export_scene.gltf(**kw)

# ---------------------------------------------------------------- parse the glb
data = open(out_glb, "rb").read()
magic, ver, length = struct.unpack_from("<III", data, 0)
assert magic == 0x46546C67 and ver == 2
clen, ctype = struct.unpack_from("<II", data, 12)
gl = json.loads(data[20:20 + clen].decode("utf-8"))
blen, btype = struct.unpack_from("<II", data, 20 + clen)
binchunk = data[28 + clen:28 + clen + blen]

nodes = gl["nodes"]
meshes = gl["meshes"]
acc = gl["accessors"]


def tri_count(mesh):
    n = 0
    for p in mesh["primitives"]:
        if "indices" in p:
            n += acc[p["indices"]]["count"] // 3
        else:
            n += acc[p["attributes"]["POSITION"]]["count"] // 3
    return n


# world transforms (translation + rotation quaternion + scale), for bounds
import math


def qmul(a, b):
    ax, ay, az, aw = a; bx, by, bz, bw = b
    return (aw*bx + ax*bw + ay*bz - az*by, aw*by - ax*bz + ay*bw + az*bx,
            aw*bz + ax*by - ay*bx + az*bw, aw*bw - ax*bx - ay*by - az*bz)


def qrot(q, v):
    x, y, z, w = q
    vx, vy, vz = v
    # v' = q v q*
    tx = 2 * (y * vz - z * vy); ty = 2 * (z * vx - x * vz); tz = 2 * (x * vy - y * vx)
    return (vx + w * tx + (y * tz - z * ty), vy + w * ty + (z * tx - x * tz), vz + w * tz + (x * ty - y * tx))


parent = {}
for i, n in enumerate(nodes):
    for c in n.get("children", []):
        parent[c] = i


def world(i):
    n = nodes[i]
    t = n.get("translation", [0, 0, 0]); r = n.get("rotation", [0, 0, 0, 1]); s = n.get("scale", [1, 1, 1])
    if i in parent:
        pt, pr, ps = world(parent[i])
        st = [t[k] * ps[k] for k in range(3)]
        rt = qrot(pr, st)
        return [pt[k] + rt[k] for k in range(3)], qmul(pr, r), [ps[k] * s[k] for k in range(3)]
    return list(t), tuple(r), list(s)


def root_of(i):
    while i in parent:
        i = parent[i]
    return nodes[i]["name"]


report = {"file": os.path.basename(out_glb), "bytes": len(data), "images": len(gl.get("images", [])),
          "textures": len(gl.get("textures", [])), "cameras": len(gl.get("cameras", [])),
          "extensionsUsed": gl.get("extensionsUsed", []), "materials": [], "nodes": {}, "lod_triangles": {}}
for m in gl.get("materials", []):
    pbr = m.get("pbrMetallicRoughness", {})
    report["materials"].append({"name": m["name"], "baseColorFactor": pbr.get("baseColorFactor"),
                                "metallic": pbr.get("metallicFactor", 1.0), "roughness": pbr.get("roughnessFactor", 1.0),
                                "alphaMode": m.get("alphaMode", "OPAQUE"), "doubleSided": m.get("doubleSided", False)})
lo = {}; hi = {}
for i, n in enumerate(nodes):
    t, r, s = world(i)
    entry = {"parent": nodes[parent[i]]["name"] if i in parent else None, "world_translation": [round(v, 4) for v in t]}
    if "mesh" in n:
        mesh = meshes[n["mesh"]]
        entry["triangles"] = tri_count(mesh)
        root = root_of(i)
        report["lod_triangles"][root] = report["lod_triangles"].get(root, 0) + entry["triangles"]
        # world-space bounds of the hero root
        if root == "bnr34":
            for p in mesh["primitives"]:
                a = acc[p["attributes"]["POSITION"]]
                for corner in [(x, y, z) for x in (a["min"][0], a["max"][0]) for y in (a["min"][1], a["max"][1])
                               for z in (a["min"][2], a["max"][2])]:
                    w = qrot(r, [corner[k] * s[k] for k in range(3)])
                    w = [w[k] + t[k] for k in range(3)]
                    key = n["name"].split("_")[0]
                    for k in range(3):
                        lo.setdefault(key, [1e9] * 3); hi.setdefault(key, [-1e9] * 3)
                        lo[key][k] = min(lo[key][k], w[k]); hi[key][k] = max(hi[key][k], w[k])
    report["nodes"][n["name"]] = entry
report["hero_bounds_by_part_godot"] = {k: {"min": [round(v, 4) for v in lo[k]], "max": [round(v, 4) for v in hi[k]]} for k in lo}
b = report["hero_bounds_by_part_godot"]["body"]
report["frame_check"] = {
    "body_front_z(-)": b["min"][2], "body_rear_z(+)": b["max"][2], "body_min_y": b["min"][1],
    "front_is_minus_z": abs(b["min"][2]) < abs(b["max"][2]) and report["nodes"]["wheel_FL"]["world_translation"][2] < 0,
    "wheel_FL_left_is_minus_x": report["nodes"]["wheel_FL"]["world_translation"][0] < 0,
    "up_is_plus_y": report["nodes"]["wheel_FL"]["world_translation"][1] > 0,
}
json.dump(report, open(out_json, "w"), indent=1)
print("[export]", out_glb, len(data), "bytes; images", report["images"], "; LOD tris", report["lod_triangles"])
print("[export] frame", report["frame_check"])
