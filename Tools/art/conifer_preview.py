"""A quick look at conifers.py's trees before the game: blender -b -P Tools/art/conifer_preview.py -- <out.png> [Spruce,Pine,WindPine]"""
import math
import os
import sys
import time
import bpy
import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import conifers

args = sys.argv[sys.argv.index("--") + 1:]
kinds = args[1].split(",") if len(args) > 1 else list(conifers.KINDS)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene


def material(name, needle):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    n, l = m.node_tree.nodes, m.node_tree.links
    b = n["Principled BSDF"]
    b.inputs["Roughness"].default_value = 0.75
    a = n.new("ShaderNodeVertexColor")
    a.layer_name = "Col"
    s = n.new("ShaderNodeSeparateColor")
    l.new(a.outputs[0], s.inputs[0])
    r = n.new("ShaderNodeMix")
    r.data_type = "RGBA"
    r.inputs[6].default_value = (0.03, 0.06, 0.022, 1) if needle else (0.16, 0.12, 0.09, 1)
    r.inputs[7].default_value = (0.11, 0.17, 0.06, 1) if needle else (0.42, 0.2, 0.09, 1)
    l.new(s.outputs[0], r.inputs[0])
    k = n.new("ShaderNodeMixRGB")
    k.blend_type = "MULTIPLY"
    k.inputs[0].default_value = 1.0
    l.new(r.outputs[2], k.inputs[1])
    if needle:
        l.new(a.outputs[1], k.inputs[2])
    else:
        k.inputs[2].default_value = (1, 1, 1, 1)
    l.new(k.outputs[0], b.inputs["Base Color"])
    return m


mats = {False: material("bark", False), True: material("needle", True)}
x = 0.0
for kind in kinds:
    for i in range(3):
        t0 = time.time()
        T = conifers.tree(kind, i)
        hi = 0.0
        for needle, B in ((False, T.bark), (True, T.needle)):
            me = bpy.data.meshes.new(kind)
            P = np.array(B.p, dtype=np.float32) / 100.0
            me.from_pydata(P.tolist(), [], [(a, c, b) for a, b, c in B.t])   # (Unreal's winding turned round)
            c = me.color_attributes.new("Col", "FLOAT_COLOR", "POINT")
            c.data.foreach_set("color", np.array(B.c, dtype=np.float32).ravel())
            me.polygons.foreach_set("use_smooth", [True] * len(me.polygons))
            me.normals_split_custom_set_from_vertices(B.n)
            me.materials.append(mats[needle])
            o = bpy.data.objects.new(kind, me)
            o.location = (x, 0, 0)
            sc.collection.objects.link(o)
            hi = max(hi, P[:, 2].max())
        print(f"CONIFER {kind} {i}: bark {len(T.bark.t)} needles {len(T.needle.t)} tris, {hi:.1f} m, {time.time() - t0:.1f} s")
        x += 7.0
g = bpy.data.meshes.new("g")
g.from_pydata([(-50, -50, 0), (x + 50, -50, 0), (x + 50, 80, 0), (-50, 80, 0)], [], [(0, 1, 2, 3)])
gm = bpy.data.materials.new("gm")
gm.use_nodes = True
gm.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.12, 0.15, 0.06, 1)
g.materials.append(gm)
sc.collection.objects.link(bpy.data.objects.new("g", g))
sun = bpy.data.lights.new("sun", "SUN")
sun.energy = 4.0
so = bpy.data.objects.new("sun", sun)
so.rotation_euler = (math.radians(50), 0, math.radians(35))
sc.collection.objects.link(so)
w = bpy.data.worlds.new("w")
w.use_nodes = True
w.node_tree.nodes["Background"].inputs[0].default_value = (0.5, 0.65, 0.9, 1)
w.node_tree.nodes["Background"].inputs[1].default_value = 0.8
sc.world = w
cam = bpy.data.cameras.new("c")
co = bpy.data.objects.new("c", cam)
sc.collection.objects.link(co)
sc.camera = co
wide = x
cam.type = "ORTHO"
cam.ortho_scale = wide
co.location = (wide / 2 - 3.5, -60, 6.5)
co.rotation_euler = (math.radians(90), 0, 0)
sc.render.engine = "CYCLES"
sc.cycles.samples = 24
sc.cycles.use_denoising = False
try:
    p = bpy.context.preferences.addons["cycles"].preferences
    p.compute_device_type = "OPTIX"
    p.get_devices()
    for d in p.devices:
        d.use = True
    sc.cycles.device = "GPU"
except Exception as e:
    print("CONIFER cpu", e)
sc.render.resolution_x = int(270 * len(kinds) * 3 / 1.0)
sc.render.resolution_y = int(sc.render.resolution_x * 14.5 / wide)
sc.view_settings.view_transform = "AgX"
sc.render.filepath = args[0]
bpy.ops.render.render(write_still=True)
