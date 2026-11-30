# Blender (headless): a rigged creature's copy with everything above its skull cut away (an antlered species' body for a
# boss whose own code-built crown can be broken off: the Hornwarden on the Elderelk's body). The rig and its clips are
# kept; the cut is the vertices higher than the head bone's tip by --gap (rig units: the model is 1 unit tall) and
# ahead of --behind (x, so the back's own hump stays), plus the scraps the cut leaves floating.
#   blender -b -P cut_above_head.py -- <rigged.fbx> <out.fbx> [--gap 0.04] [--behind -0.1]
import bpy, bmesh, sys
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, out = argv[0], argv[1]
gap = float(argv[argv.index("--gap") + 1]) if "--gap" in argv else 0.04
behind = float(argv[argv.index("--behind") + 1]) if "--behind" in argv else -0.1

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=src)
arm = next(o for o in bpy.data.objects if o.type == "ARMATURE")
body = next(o for o in bpy.data.objects if o.type == "MESH")
head = next((b for b in arm.data.bones if b.name.lower().startswith("head")), None)
if head is None:
    raise SystemExit("no head bone")
mw = arm.matrix_world
skull = mw @ head.head_local
top = max((mw @ head.head_local).z, (mw @ head.tail_local).z)
print(f"head bone {tuple(round(c, 3) for c in skull)}, top {top:.3f}")
bw = body.matrix_world
bm = bmesh.new()
bm.from_mesh(body.data)
cut = [v for v in bm.verts if (bw @ v.co).z > top + gap and (bw @ v.co).x > behind]
print(f"cut {len(cut)} of {len(bm.verts)} verts above z {top + gap:.3f}, ahead of x {behind}")
bmesh.ops.delete(bm, geom=cut, context="VERTS")
# scraps the cut left: islands under 2% of the mesh
bm.verts.ensure_lookup_table()
seen, drop = set(), []
for v in bm.verts:
    if v.index in seen:
        continue
    stack, isl = [v], []
    seen.add(v.index)
    while stack:
        u = stack.pop()
        isl.append(u)
        for e in u.link_edges:
            w = e.other_vert(u)
            if w.index not in seen:
                seen.add(w.index)
                stack.append(w)
    if len(isl) < 0.02 * len(bm.verts):
        drop += isl
bmesh.ops.delete(bm, geom=drop, context="VERTS")
print(f"dropped {len(drop)} scrap verts; {len(bm.verts)} left")
bm.to_mesh(body.data)
bm.free()
for img in bpy.data.images:
    if img.size[0] > 0 and img.filepath == "":
        img.filepath_raw = out.replace(".fbx", f"_{img.name}.png")
        img.file_format = "PNG"
        img.save()
bpy.ops.export_scene.fbx(filepath=out, use_selection=False, object_types={"ARMATURE", "MESH"}, add_leaf_bones=False,
                         bake_anim=True, bake_anim_use_all_actions=True, bake_anim_use_nla_strips=False,
                         bake_anim_force_startend_keying=True, mesh_smooth_type="FACE", path_mode="ABSOLUTE",
                         embed_textures=False, axis_forward="X", axis_up="Z")
print("exported", out)
