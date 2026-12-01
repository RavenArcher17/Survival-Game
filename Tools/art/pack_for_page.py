# Blender (headless): decimate a humanoid FBX and pack its geometry compactly (zlib + base64) so it can be handed to a
# web page as text (Mixamo's page blocks fetching local files). Coordinates in mm, Y up, as int16; faces as uint16.
#   blender -b -P pack_for_page.py -- <in.fbx> <out.b64> [faces] [height in metres, default 1.8] [--remesh 0.005]
# --remesh F: voxel-remesh first (voxels F x the height) into one closed solid, dropping loose scraps. Mixamo's
# "Unknown error while generating motion" on a body of thin ribs, horns and claws (Sylvaroth) clears on that copy; the
# rig is only this throwaway copy, and survivor_build gives the full mesh its weights afterwards.
# --largest (with --remesh): keep only the biggest piece. Shards floating round the hands (Lyrathis's crystal arcs) give
# the same error: vertices no bone reaches. The full mesh still gets them (weights by the nearest bone).
# Pack at the height prep_mixamo gave the full model: the rig comes back at the packed height, and survivor_build lays
# the full mesh over it as is, so a 2 m model packed at 1.8 m gets every joint 10% low (shoulders sunk into the chest).
import bpy, sys, struct, zlib, base64
import bmesh

args = sys.argv[sys.argv.index("--") + 1:]
remesh = float(args[args.index("--remesh") + 1]) if "--remesh" in args else 0.0
args = [a for i, a in enumerate(args) if a != "--remesh" and (i == 0 or args[i - 1] != "--remesh")]
keep = 1.0 if "--largest" in args else 0.02
args = [a for a in args if a != "--largest"]
src, out = args[0], args[1]
target = int(args[2]) if len(args) > 2 else 6000
height_mm = 1000.0 * (float(args[3]) if len(args) > 3 else 1.8)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=src)
o = [x for x in bpy.context.scene.objects if x.type == "MESH"][0]
bpy.context.view_layer.objects.active = o
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
zs0 = [v.co.z for v in o.data.vertices]
h_model = max(zs0) - min(zs0)  # the scale comes from the model as prepped (a remesh may drop a horn tip or a toe)
if remesh > 0:
    r = o.modifiers.new("vox", "REMESH")
    r.mode = "VOXEL"
    r.voxel_size = (max(zs0) - min(zs0)) * remesh
    r.adaptivity = 0.0
    bpy.ops.object.modifier_apply(modifier="vox")
    bm0 = bmesh.new()
    bm0.from_mesh(o.data)
    bm0.verts.ensure_lookup_table()
    seen, parts = set(), []
    for v in bm0.verts:
        if v in seen:
            continue
        part, stack = [], [v]
        seen.add(v)
        while stack:
            x = stack.pop()
            part.append(x)
            for e in x.link_edges:
                y = e.other_vert(x)
                if y not in seen:
                    seen.add(y)
                    stack.append(y)
        parts.append(part)
    big = max(len(p) for p in parts)
    drop = [x for p in parts if len(p) < big * keep for x in p]
    bmesh.ops.delete(bm0, geom=drop, context="VERTS")
    bm0.to_mesh(o.data)
    print(f"remesh: {len(parts)} pieces, kept {sum(1 for p in parts if len(p) >= big * keep)}, {len(o.data.polygons)} faces")
m = o.modifiers.new("dec", "DECIMATE")
m.ratio = min(1.0, target / max(1, len(o.data.polygons)))
bpy.ops.object.modifier_apply(modifier="dec")
bm = bmesh.new()
bm.from_mesh(o.data)
bmesh.ops.triangulate(bm, faces=bm.faces)
bm.verts.index_update()
zs = [v.co.z for v in bm.verts]
h = max(zs) - min(zs)
scale = height_mm / h_model if h_model > 0 else 1.0  # whatever the file's units, pack at the given height in mm
data = struct.pack("<II", len(bm.verts), len(bm.faces))
for v in bm.verts:
    data += struct.pack("<hhh", round(v.co.x * scale), round(v.co.z * scale), round(-v.co.y * scale))
for f in bm.faces:
    data += struct.pack("<HHH", *(v.index for v in f.verts))
packed = base64.b64encode(zlib.compress(data, 9)).decode()
open(out, "w").write(packed)
print(f"packed {len(bm.verts)} verts {len(bm.faces)} tris, height {h:.3f} units, {len(packed)} chars")
