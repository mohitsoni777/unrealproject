"""
Generates the modular city kit used by OWCityBlockGenerator.

Run inside Blender 4.5 (Scripting > Run Script) or headless:
    blender --background --python generate_city_kit.py

Creates a collection "OW_Kit" with the modular pieces, real-world scale in metres,
box-projected UVs and two PBR materials. Export with:

    bpy.ops.export_scene.fbx(filepath=".../Blender/Exports/OW_Kit.fbx",
                             use_selection=False, object_types={'MESH'})

The exporter's default unit handling gives Unreal the correct 1 unit = 1 cm scale.
Import into Unreal at /Game/Environment/Kit with "Combine Meshes" OFF and
collision generation ON.
"""

import bpy
import bmesh

KIT = "OW_Kit"

col = bpy.data.collections.get(KIT)
if col is None:
    col = bpy.data.collections.new(KIT)
    bpy.context.scene.collection.children.link(col)

for ob in list(col.objects):
    bpy.data.objects.remove(ob, do_unlink=True)


def mat(name, color, metallic=0.0, rough=0.75, emis=None):
    m = bpy.data.materials.get(name)
    if m:
        return m
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes.get("Principled BSDF")
    b.inputs["Base Color"].default_value = (*color, 1.0)
    b.inputs["Metallic"].default_value = metallic
    b.inputs["Roughness"].default_value = rough
    if emis:
        b.inputs["Emission Color"].default_value = (*emis, 1.0)
        b.inputs["Emission Strength"].default_value = 1.5
    return m


M_CONCRETE = mat("M_Concrete", (0.36, 0.35, 0.34), 0.0, 0.85)
M_GLASS = mat("M_Glass", (0.05, 0.07, 0.09), 0.9, 0.15, emis=(0.35, 0.42, 0.5))
M_ROAD = mat("M_Road", (0.045, 0.045, 0.05), 0.0, 0.9)
M_WALK = mat("M_Sidewalk", (0.30, 0.30, 0.29), 0.0, 0.9)
M_METAL = mat("M_Metal", (0.12, 0.12, 0.13), 0.8, 0.35)


def add_box(bm, x0, x1, y0, y1, z0, z1, mi=0):
    pts = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0),
           (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]
    v = [bm.verts.new(p) for p in pts]
    for f in [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]:
        face = bm.faces.new([v[i] for i in f])
        face.material_index = mi
    return v


def add_quad(bm, pts, mi):
    f = bm.faces.new([bm.verts.new(p) for p in pts])
    f.material_index = mi


def finalize(name, bm, mats, uv_scale=0.25):
    """Box-projected UVs so every face gets sane texel density without unwrapping."""
    bm.normal_update()
    uv = bm.loops.layers.uv.new("UVMap")
    for f in bm.faces:
        n = f.normal
        an = (abs(n.x), abs(n.y), abs(n.z))
        for lp in f.loops:
            c = lp.vert.co
            if an[0] >= an[1] and an[0] >= an[2]:
                u, v = c.y, c.z
            elif an[1] >= an[2]:
                u, v = c.x, c.z
            else:
                u, v = c.x, c.y
            lp[uv].uv = (u * uv_scale, v * uv_scale)
    me = bpy.data.meshes.new(name + "_mesh")
    bm.to_mesh(me)
    bm.free()
    me.materials.clear()
    for m in mats:
        me.materials.append(m)
    ob = bpy.data.objects.new(name, me)
    ob.location = (0, 0, 0)
    col.objects.link(ob)
    return ob


def building(name, w, d, h, floors, cols_f, cols_s, win_w=1.6, win_h=2.1, base_h=0.9):
    """Tower with recessed window bands. Origin at base centre, metres."""
    hw, hd = w * 0.5, d * 0.5
    fh = (h - base_h) / floors
    bm = bmesh.new()
    add_box(bm, -hw, hw, -hd, hd, 0, h, 0)

    for fl in range(floors):
        z0 = base_h + fl * fh + fh * 0.28
        z1 = min(z0 + win_h, h - 0.3)
        if z1 <= z0:
            continue
        for i in range(cols_f):
            cx = -hw + (i + 0.5) * (w / cols_f)
            x0, x1 = cx - win_w * 0.5, cx + win_w * 0.5
            add_quad(bm, [(x0, -hd - 0.02, z0), (x1, -hd - 0.02, z0),
                          (x1, -hd - 0.02, z1), (x0, -hd - 0.02, z1)], 1)
            add_quad(bm, [(x1, hd + 0.02, z0), (x0, hd + 0.02, z0),
                          (x0, hd + 0.02, z1), (x1, hd + 0.02, z1)], 1)
        for i in range(cols_s):
            cy = -hd + (i + 0.5) * (d / cols_s)
            y0, y1 = cy - win_w * 0.5, cy + win_w * 0.5
            add_quad(bm, [(-hw - 0.02, y0, z0), (-hw - 0.02, y1, z0),
                          (-hw - 0.02, y1, z1), (-hw - 0.02, y0, z1)], 1)
            add_quad(bm, [(hw + 0.02, y1, z0), (hw + 0.02, y0, z0),
                          (hw + 0.02, y0, z1), (hw + 0.02, y1, z1)], 1)

    add_box(bm, -hw + 0.4, hw - 0.4, -hd + 0.4, hd - 0.4, h, h + 0.6, 0)  # parapet
    return finalize(name, bm, [M_CONCRETE, M_GLASS])


# --- modular kit ---------------------------------------------------------
building("SM_Building_Tower_A", 24, 18, 42, 12, 5, 4)
building("SM_Building_Mid_B", 20, 20, 15, 4, 4, 4)
building("SM_Building_Shop_C", 16, 14, 7, 2, 3, 2, win_w=2.6, win_h=2.6)

bm = bmesh.new()
add_box(bm, -8, 8, -20, 20, -0.1, 0.0, 0)
finalize("SM_Road_Straight", bm, [M_ROAD])

bm = bmesh.new()
add_box(bm, -3, 3, -20, 20, 0.0, 0.15, 0)
finalize("SM_Sidewalk", bm, [M_WALK])

bm = bmesh.new()
add_box(bm, -0.12, 0.12, -0.12, 0.12, 0, 8.0, 0)
add_box(bm, -1.6, 0.12, -0.08, 0.08, 7.7, 7.95, 0)
add_box(bm, -2.0, -1.2, -0.25, 0.25, 7.5, 7.8, 0)
finalize("SM_StreetLight", bm, [M_METAL])

bm = bmesh.new()
add_box(bm, -0.18, 0.18, -0.18, 0.18, 0, 3.2, 1)
add_box(bm, -1.9, 1.9, -1.9, 1.9, 2.6, 5.4, 0)
add_box(bm, -1.3, 1.3, -1.3, 1.3, 5.0, 7.0, 0)
finalize("SM_Tree", bm, [M_CONCRETE, M_WALK])

print("Kit objects:", [o.name for o in col.objects])
