# ENG-001-M3 | Inventory of the source scene (read only, prints JSON).
# Usage: blender -b <copy.blend> --python r34_00_inventory.py -- <out.json>
import bpy, sys, json
from mathutils import Vector

out = sys.argv[sys.argv.index("--") + 1]
dg = bpy.context.evaluated_depsgraph_get()
rows = []
for ob in bpy.data.objects:
    r = {
        "name": ob.name, "type": ob.type, "data": ob.data.name if ob.data else None,
        "parent": ob.parent.name if ob.parent else None,
        "hide_render": ob.hide_render, "hide_viewport": ob.hide_viewport,
        "hidden": ob.hide_get() if ob.name in bpy.context.view_layer.objects else None,
        "in_view_layer": ob.name in bpy.context.view_layer.objects,
        "collections": [c.name for c in ob.users_collection],
        "loc": list(ob.location), "rot": list(ob.rotation_euler), "scale": list(ob.scale),
        "mods": [(m.name, m.type) for m in ob.modifiers],
        "mats": [s.material.name if s.material else None for s in ob.material_slots],
    }
    if ob.type in {"MESH", "CURVE", "FONT", "SURFACE"} and r["in_view_layer"]:
        ev = ob.evaluated_get(dg)
        try:
            me = ev.to_mesh()
            me.calc_loop_triangles()
            r["tris_eval"] = len(me.loop_triangles)
            if len(me.vertices):
                ws = [ev.matrix_world @ v.co for v in me.vertices]
                r["bb_min"] = [min(w[i] for w in ws) for i in range(3)]
                r["bb_max"] = [max(w[i] for w in ws) for i in range(3)]
            ev.to_mesh_clear()
        except Exception as e:
            r["err"] = str(e)
    rows.append(r)
imgs = [{"name": i.name, "packed": bool(i.packed_file), "filepath": i.filepath, "users": i.users} for i in bpy.data.images]
mats = {}
for m in bpy.data.materials:
    d = {"users": m.users, "nodes": []}
    if m.use_nodes and m.node_tree:
        for n in m.node_tree.nodes:
            e = {"type": n.bl_idname, "name": n.name}
            if n.bl_idname == "ShaderNodeTexImage" and n.image:
                e["image"] = n.image.name
            if n.bl_idname == "ShaderNodeBsdfPrincipled" or n.bl_idname.startswith("ShaderNodeBsdf"):
                c = n.inputs.get("Base Color") or n.inputs.get("Color")
                if c is not None and not c.is_linked:
                    e["color"] = list(c.default_value)
            d["nodes"].append(e)
    mats[m.name] = d
json.dump({"objects": rows, "images": imgs, "materials": mats,
           "scene": {"camera": bpy.context.scene.camera.name if bpy.context.scene.camera else None,
                     "engine": bpy.context.scene.render.engine}}, open(out, "w"), indent=1)
print("WROTE", out)
