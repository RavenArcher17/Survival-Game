# Blender (headless): a UV mask (white) of the faces of a rigged model whose middles fall in a box, in heights, in the
# rig's frame (head +X, feet at z 0): for hair_locks.py on a lump that shares its colour with the rest of the hide.
#   blender -b -P region_mask.py -- <rigged.fbx> <out.png> xmin,xmax,ymin,ymax,zmin,zmax [--not x,y,z,r ...] [--res 2048]
# (Windmane: -0.12,0.5,-1,1,0.3,0.92 --not 0.45,0,0.63,0.15, then only its mid-bright texels: not the white wings.)
import bpy, sys
import numpy as np

a = sys.argv[sys.argv.index("--") + 1:]
src, out = a[0], a[1]
box = [float(x) for x in a[2].split(",")]
res = int(a[a.index("--res") + 1]) if "--res" in a else 2048
# --not x,y,z,r: leave out a ball (the face), in heights
nots = [[float(v) for v in a[i + 1].split(",")] for i, s in enumerate(a) if s == "--not"]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=src)
me = next(o for o in bpy.data.objects if o.type == "MESH")
for m in list(me.modifiers):
    me.modifiers.remove(m)
co = np.array([me.matrix_world @ v.co for v in me.data.vertices])
H = co[:, 2].max() - co[:, 2].min()
z0 = co[:, 2].min()
attr = me.data.color_attributes.new("Mask", "FLOAT_COLOR", "POINT")
inside = 0
for v, c in zip(me.data.vertices, co):
    x, y, z = c[0] / H, c[1] / H, (c[2] - z0) / H
    ok = box[0] <= x <= box[1] and box[2] <= y <= box[3] and box[4] <= z <= box[5]
    ok = ok and all((x - n[0]) ** 2 + (y - n[1]) ** 2 + (z - n[2]) ** 2 > n[3] ** 2 for n in nots)
    inside += ok
    attr.data[v.index].color = (1.0, 1.0, 1.0, 1.0) if ok else (0.0, 0.0, 0.0, 1.0)
print(f"MASK {inside} of {len(co)} vertices in the box")
mat = bpy.data.materials.new("M")
mat.use_nodes = True
nt = mat.node_tree
nt.nodes.clear()
ca = nt.nodes.new("ShaderNodeVertexColor")
ca.layer_name = "Mask"
em = nt.nodes.new("ShaderNodeEmission")
outn = nt.nodes.new("ShaderNodeOutputMaterial")
nt.links.new(ca.outputs["Color"], em.inputs["Color"])
nt.links.new(em.outputs["Emission"], outn.inputs["Surface"])
img = bpy.data.images.new("mask", res, res, alpha=False)
img.colorspace_settings.name = "Non-Color"
tex = nt.nodes.new("ShaderNodeTexImage")
tex.image = img
nt.nodes.active = tex
me.data.materials.clear()
me.data.materials.append(mat)
sc = bpy.context.scene
sc.render.engine = "CYCLES"
sc.cycles.device = "CPU"
sc.cycles.samples = 1
sc.render.bake.margin = 4
for o in bpy.data.objects:
    o.select_set(o is me)
bpy.context.view_layer.objects.active = me
bpy.ops.object.bake(type="EMIT")
img.filepath_raw = out
img.file_format = "PNG"
img.save()
print("MASK wrote", out)
