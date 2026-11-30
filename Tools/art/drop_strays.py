# Blender (headless): an image model's stray pieces dropped before rigging: every loose island whose middle lies outside
# the main body's bounding box (a second tail lying beside a lizard, a floor chip under a foot). Islands inside the box
# (horns, spines, a tail grown apart but touching the body's span) are kept.
#   blender -b -P drop_strays.py -- <in.glb> <out.glb> [--margin 0.05] [--min-share 0.05]
import bpy, bmesh, sys
import numpy as np

argv = sys.argv[sys.argv.index("--") + 1:]
src, out = argv[0], argv[1]
margin = float(argv[argv.index("--margin") + 1]) if "--margin" in argv else 0.05
# --min-share 0.05: also drop any island under that share of the body's vertices wherever it lies (a stray tail lying
# along the real one, inside the body's box: the Gildback)
min_share = float(argv[argv.index("--min-share") + 1]) if "--min-share" in argv else 0.0
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
for ob in [o for o in bpy.context.scene.objects if o.type == "MESH"]:
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    # image models come split along their texture seams: weld first (UVs live on face corners and survive)
    rel = max(ob.dimensions) or 1.0
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.0005 * rel)
    bm.verts.ensure_lookup_table()
    seen, islands = set(), []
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
        islands.append(isl)
    islands.sort(key=len, reverse=True)
    main = np.array([v.co[:] for v in islands[0]])
    lo, hi = main.min(0), main.max(0)
    pad = (hi - lo) * margin
    drop = []
    for isl in islands[1:]:
        c = np.array([v.co[:] for v in isl]).mean(0)
        if np.any(c < lo - pad) or np.any(c > hi + pad) or len(isl) < min_share * len(islands[0]):
            drop += isl
    bmesh.ops.delete(bm, geom=drop, context="VERTS")
    bm.to_mesh(ob.data)
    bm.free()
    print(f"drop_strays {ob.name}: {len(islands)} islands, dropped {len(drop)} verts outside the body's box")
bpy.ops.export_scene.gltf(filepath=out, export_format="GLB")
print("written", out)
