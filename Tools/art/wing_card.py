# Wings from one picture (Blender): a mesh over a spread wing's outline on a plain background, textured with the picture,
# faces both ways, one per side. Used by rig_special.py (fae: wings for a figure whose image model welded them to its
# arms) and rig_quadruped.py --wings (a bird's flight wings: the standing model's own wings stay folded on its body).
import os
import bpy
import numpy as np


def build_wings(png, root_side, span, x0, z0, y0=0.03, sweep=(-0.45, 0.85, 0.12), cells=128):
    """Two wings from one wing picture: a mesh over the picture's shape (`cells` square cells along its long side), UVs
    from the picture, faces both ways (seen from behind and in front), hinged at (x0, +-y0, z0). A point `out` along
    the wing (its length from the root edge, in model units) sits at x0 + sweep[0]*out, y0 + sweep[1]*out,
    z0 + up + sweep[2]*out (the fae's wings sweep out, up and back; a bird's spread straight out). Each wing is
    weighted wholly to wing_L / wing_R; the vertices carry their distance out in the "out" attribute (0..1) for a
    caller that splits the wing over more bones."""
    img = bpy.data.images.load(png)
    w, h = img.size
    px = np.array(img.pixels[:], dtype=np.float32).reshape(h, w, 4)  # rows bottom-up
    rgb = px[..., :3]
    bg = np.median(np.concatenate([rgb[0], rgb[-1], rgb[:, 0], rgb[:, -1]]), 0)
    cs = max(2, max(w, h) // cells)
    NR, NC = h // cs, w // cs
    solid = np.linalg.norm(rgb - bg, axis=-1) > 0.15
    cell = solid[: NR * cs, : NC * cs].reshape(NR, cs, NC, cs).mean((1, 3)) > 0.85
    # a cell's worth in from the edge: the outline's cells carry the background's grey
    inner = cell.copy()
    inner[1:] &= cell[:-1]
    inner[:-1] &= cell[1:]
    inner[:, 1:] &= cell[:, :-1]
    inner[:, :-1] &= cell[:, 1:]
    cell = inner
    # the biggest piece only (stray sparks drop out)
    seen = np.zeros_like(cell)
    best = []
    for r0, c0 in zip(*np.nonzero(cell)):
        if seen[r0, c0]:
            continue
        seen[r0, c0] = True
        stack, piece = [(r0, c0)], []
        while stack:
            r, c = stack.pop()
            piece.append((r, c))
            for rr, cc in ((r + 1, c), (r - 1, c), (r, c + 1), (r, c - 1)):
                if 0 <= rr < NR and 0 <= cc < NC and cell[rr, cc] and not seen[rr, cc]:
                    seen[rr, cc] = True
                    stack.append((rr, cc))
        best = piece if len(piece) > len(best) else best
    cols = np.array([c for _, c in best])
    rows = np.array([r for r, _ in best])
    cmin, cmax = int(cols.min()), int(cols.max())
    scale = span / (cmax - cmin + 1)
    near = rows[np.abs(cols - (cmin if root_side == "left" else cmax)) <= 3]
    r_root = float(near.mean())
    mat = bpy.data.materials.new("Wing")
    mat.use_nodes = True
    texn = mat.node_tree.nodes.new("ShaderNodeTexImage")
    texn.image = img
    mat.node_tree.links.new(texn.outputs["Color"], mat.node_tree.nodes["Principled BSDF"].inputs["Base Color"])
    objs = []
    for side, group in ((1, "wing_L"), (-1, "wing_R")):
        index, verts, uvs, outs = {}, [], [], []

        def corner(r, c, back):
            key = (r, c, back)
            if key not in index:
                out = (c - cmin) * scale if root_side == "left" else (cmax + 1 - c) * scale
                up = (r - r_root) * scale
                index[key] = len(verts)
                verts.append((x0 + sweep[0] * out - (0.004 if back else 0.0), side * (y0 + sweep[1] * out), z0 + up + sweep[2] * out))
                uvs.append((c * cs / w, r * cs / h))
                outs.append(out / span)
            return index[key]

        faces = []
        for r, c in best:
            q = [corner(r, c, False), corner(r, c + 1, False), corner(r + 1, c + 1, False), corner(r + 1, c, False)]
            qb = [corner(r, c, True), corner(r + 1, c, True), corner(r + 1, c + 1, True), corner(r, c + 1, True)]
            if side < 0:
                q, qb = q[::-1], qb[::-1]
            faces += [q, qb]
        me = bpy.data.meshes.new(group)
        me.from_pydata(verts, [], faces)
        uv = me.uv_layers.new(name="UVMap")
        for poly in me.polygons:
            for li in poly.loop_indices:
                uv.data[li].uv = uvs[me.loops[li].vertex_index]
        attr = me.attributes.new("out", "FLOAT", "POINT")
        attr.data.foreach_set("value", outs)
        me.materials.append(mat)
        ob = bpy.data.objects.new(group, me)
        bpy.context.scene.collection.objects.link(ob)
        vg = ob.vertex_groups.new(name=group)
        vg.add(list(range(len(verts))), 1.0, "REPLACE")
        objs.append(ob)
    print(f"built wings from {os.path.basename(png)}: {len(best)} cells each, span {span}")
    return objs
