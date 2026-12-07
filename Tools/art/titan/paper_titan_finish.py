# Blender (headless): ready the Sky islands' Paper Titan (an image-to-3D model) for the game and measure it for its code
# (WRSkyScenery2.cpp PaperTitan).
#   blender -b -P paper_titan_finish.py -- <in_textured.glb> <out.glb> <out_tables.txt> [--yaw 0] [--height 4000]
#     [--faces 30000] [--tex 2048] [--tone 0.8] [--grey 0.55] [--raise-arm 1]
# The model: joined, turned --yaw degrees about the vertical (so it faces +X), decimated to about --faces triangles, its
# texture shrunk to --tex and turned to wind-dried paper (each pixel x --tone, its colour --grey of the way to its own
# grey), centred over the origin with its bottom at zero. The tables, in Unreal cm in that frame at --height (+X the way it
# faces, Unreal Y = -Blender Y):
#   REST  x y z   where it meets the ground: the lowest point in each 3.5 m cell, under 2.6 m (the code sinks it till the
#                 lowest is a metre under the ground on a slope).
#   BOX   cx cy cz hx hy hz   collision: the body cut in 3 m slabs, each slab's cross-section on a 2 m grid (the surface
#                 sampled every ~40 cm, its insides filled), one box per run of cells along X.
#   SPEAR x y z nx ny nz   points on its back and flanks (35-75% up) where a Kitewright spear went in, and the outward
#                 normal there.
#   NECK  x y z r   the narrowest slab under the cap; RING x y z: the broken kite line round it, hugging the body.
# The titan as built (12-06; run in C:/Dev/WildreachArt: concept out/ptitan_d_2.png from batch_paper_titan.json,
# build3d_batch.py ptitan_d:2):
#   blender -b -P paper_titan_finish.py -- out/ptitan_d_textured.glb out/ptitan2/paper_titan.glb out/ptitan2/tables.txt --yaw 180 --raise-arm 1
# then import paper_titan.glb with Tools/import_prop.py (=PaperTitan) and copy the tables into PaperTitan().
import bpy, bmesh, sys, math, random, os
import numpy as np
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index("--") + 1:]
src, out_glb, out_txt = argv[0], argv[1], argv[2]
opts = {"--yaw": "0", "--height": "4000", "--faces": "30000", "--tex": "2048", "--tone": "0.8", "--grey": "0.55"}
for i in range(3, len(argv) - 1, 2):
    opts[argv[i]] = argv[i + 1]
yaw, height, faces, tex = float(opts["--yaw"]), float(opts["--height"]), int(opts["--faces"]), int(opts["--tex"])
tone, grey = float(opts["--tone"]), float(opts["--grey"])

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
bpy.ops.object.select_all(action="DESELECT")
for o in meshes:
    o.select_set(True)
bpy.context.view_layer.objects.active = meshes[0]
if len(meshes) > 1:
    bpy.ops.object.join()
obj = bpy.context.view_layer.objects.active
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

tris = sum(len(p.vertices) - 2 for p in obj.data.polygons)
if tris > faces:
    mod = obj.modifiers.new("decimate", "DECIMATE")
    mod.decimate_type = "COLLAPSE"
    mod.ratio = faces / tris
    mod.use_collapse_triangulate = True
    bpy.ops.object.modifier_apply(modifier=mod.name)

# Paper: the painted shading kept, the colour drawn toward its own grey and dimmed (the concept is near white).
for img in bpy.data.images:
    if img.size[0] == 0:
        continue
    if img.size[0] > tex:
        img.scale(tex, tex)
    px = np.array(img.pixels[:], dtype=np.float32).reshape(-1, 4)
    g = (px[:, 0] * 0.3 + px[:, 1] * 0.59 + px[:, 2] * 0.11)[:, None]
    rgb = (px[:, :3] * (1 - grey) + g * grey) * tone
    rgb *= np.array([1.0, 0.99, 0.95], dtype=np.float32)   # a breath of warmth: old paper
    px[:, :3] = np.clip(rgb, 0, 1)
    img.pixels[:] = px.ravel()
    img.update()
    img.pack()

def recentre():
    co = np.array([v.co[:] for v in obj.data.vertices])
    lo, hi = co.min(0), co.max(0)
    obj.data.transform(Matrix.Translation(Vector((-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -lo[2]))))
    obj.data.update()
    return hi[2] - lo[2]


if yaw:
    obj.data.transform(Matrix.Rotation(math.radians(yaw), 4, "Z"))
tall = recentre()

# ---- the raised arm (--raise-arm 1): the arm that reached down to the ground ahead of its knee swung up and out past
# the cap's rim, reaching for the sky (the last thing it did: world-map SPEC H15). The concepts never drew it (16 asked,
# and inpainting would not either). In the game frame at --height (cm, +X forward, Unreal Y = -Blender Y, bottom 0): the
# arm is what lies within a radius of its chain (shoulder, elbow, wrist, fingertips, read off the mesh 12-06) from a
# hand's breadth past the shoulder out; the faces across that cut go, the arm swings rigidly about the shoulder (its
# elbow's bend kept) and sinks a little into it, and only the two holes the cut made are closed (the model's own open
# seams left as they were), their faces taking their texture from the vertices round them. Scraps left on the ground
# (fingertips outside the radius) go. (titan_pose.py's grown-and-straightened arm tore this mesh to shreds.)
ARM_CHAIN = [[-380, -800, 2100], [300, -820, 1450], [1050, -720, 800], [1150, -620, 380]]
ARM_RADII = [360, 360, 340, 380]
ARM_DIR = [0.27, -0.6, 0.75]   # up, out past the cap's rim on its left, a little forward
ARM_CUT = 110.0                # cm along the chain from the shoulder where the arm is cut free
ARM_SINK = 120.0               # cm the swung arm sinks back into the shoulder


def raise_arm(s0):
    C = np.array(ARM_CHAIN, float)
    R = np.array(ARM_RADII, float)
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    bm.transform(Matrix.Diagonal((s0, -s0, s0, 1.0)))
    bmesh.ops.reverse_faces(bm, faces=bm.faces)   # (the mirror turned them inside out)
    # (welded at half a centimetre: the texture's seams split the model's vertices, and unwelded the body fell apart into
    # pieces at them; the UVs are per face corner, so they stay)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.5)
    bm.verts.ensure_lookup_table()
    pre = set(e for e in bm.edges if len(e.link_faces) < 2)
    print(f"ARM welded: {len(pre)} open edges before the cut")
    P = np.array([v.co[:] for v in bm.verts])
    cum = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(C, axis=0), axis=1))])
    bd = np.full(len(P), 1e9); ba = np.zeros(len(P)); br = np.zeros(len(P)); bq = np.zeros_like(P)
    for i in range(len(C) - 1):
        ab = C[i + 1] - C[i]
        t = np.clip(((P - C[i]) @ ab) / (ab @ ab), 0, 1)
        q = C[i] + t[:, None] * ab
        dd = np.linalg.norm(P - q, axis=1)
        k = dd < bd
        bd[k] = dd[k]; ba[k] = cum[i] + t[k] * (cum[i + 1] - cum[i]); br[k] = R[i] + t[k] * (R[i + 1] - R[i]); bq[k] = q[k]
    # The arm's own skin faces away from its line (the thigh's top under the forearm faces up, toward it), and it is
    # one piece with the hand: grown from the fingertips through vertices that pass.
    bm.normal_update()
    N = np.array([v.normal[:] for v in bm.verts])
    radial = (P - bq) / np.maximum(bd, 1e-6)[:, None]
    ok = (bd <= br) & (ba >= ARM_CUT) & ((N * radial).sum(1) > -0.5)
    seed = int(np.argmin(np.linalg.norm(P - C[3], axis=1) + (~ok) * 1e9))
    inarm = np.zeros(len(P), bool)
    inarm[seed] = True
    stack = [seed]
    while stack:
        v = bm.verts[stack.pop()]
        for e in v.link_edges:
            w = e.other_vert(v).index
            if ok[w] and not inarm[w]:
                inarm[w] = True
                stack.append(w)
    print(f"ARM region: {int(inarm.sum())} of {int(ok.sum())} passing vertices")
    if os.environ.get("PT_DUMP"):
        np.save(os.environ["PT_DUMP"], np.concatenate([P, inarm[:, None].astype(float), ba[:, None], bd[:, None]], axis=1))
    bm.faces.ensure_lookup_table()
    cut = [f for f in bm.faces if any(inarm[v.index] for v in f.verts) and not all(inarm[v.index] for v in f.verts)]
    bmesh.ops.delete(bm, geom=cut, context="FACES_ONLY")
    # Pieces: the body (the biggest), the arm (the biggest wholly in the arm's volume), scraps (the rest) go.
    bm.faces.ensure_lookup_table()
    seen, pieces = set(), []
    for f0 in bm.faces:
        if f0.index in seen:
            continue
        piece, stack = [], [f0]
        seen.add(f0.index)
        while stack:
            f = stack.pop()
            piece.append(f)
            for e in f.edges:
                for g in e.link_faces:
                    if g.index not in seen:
                        seen.add(g.index); stack.append(g)
        pieces.append(piece)
    pieces.sort(key=len, reverse=True)
    body = pieces[0]
    armp = [pc for pc in pieces[1:] if all(inarm[v.index] for f in pc for v in f.verts)]
    arm = max(armp, key=len) if armp else []
    keep = set(body) | set(arm)
    scraps = [f for pc in pieces for f in pc if f not in keep]
    bmesh.ops.delete(bm, geom=scraps, context="FACES")
    av = set(v for f in arm for v in f.verts)
    # Swing: the shoulder-to-fingertips line onto ARM_DIR, about the shoulder; then sunk back along it.
    S = Vector(C[0]); v0 = (Vector(C[3]) - S).normalized(); u = Vector(ARM_DIR).normalized()
    rot = v0.rotation_difference(u).to_matrix()
    for v in av:
        v.co = S + rot @ (v.co - S) - u * ARM_SINK
    # Slivers and folds on the swung arm (a strip of skin drawn out into a blade by the cut) go: titan_pose.drop_folds.
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import titan_pose
    slivers = titan_pose.drop_folds(bm, lambda f: any(v in av for v in f.verts))
    # Thin sheets (a blade of skin standing up by the hand: the surface's other side within 15 cm behind it) go too.
    from mathutils.bvhtree import BVHTree
    for _ in range(2):
        bm.normal_update()
        tree = BVHTree.FromBMesh(bm)
        bm.faces.ensure_lookup_table()
        sheet = []
        for f in bm.faces:
            if not any(v in av for v in f.verts):
                continue
            c = f.calc_center_median()
            hit = tree.ray_cast(c - f.normal * 0.5, -f.normal, 15.0)
            if hit[0] is not None and hit[2] != f.index:
                sheet.append(f)
        if not sheet:
            break
        bmesh.ops.delete(bm, geom=sheet, context="FACES_ONLY")
        bmesh.ops.delete(bm, geom=[e for e in bm.edges if not e.link_faces], context="EDGES")
        bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context="VERTS")
        slivers += len(sheet)
    # (and what that cut off: pieces of under 200 faces)
    bm.faces.ensure_lookup_table()
    seen2, small = set(), []
    for f0 in bm.faces:
        if f0.index in seen2:
            continue
        piece, stack = [], [f0]
        seen2.add(f0.index)
        while stack:
            f = stack.pop()
            piece.append(f)
            for e in f.edges:
                for g in e.link_faces:
                    if g.index not in seen2:
                        seen2.add(g.index); stack.append(g)
        if len(piece) < 200:
            small += piece
    bmesh.ops.delete(bm, geom=small, context="FACES")
    slivers += len(small)
    # Close every hole: the cut's two (the shoulder's socket, the arm's root), and the model's own small ones the arm had
    # lain over or now shows to the sky (open on the image-to-3D mesh from the start, 900-odd edges).
    made = []
    for attempt in range(5):
        border = [e for e in bm.edges if len(e.link_faces) == 1]
        if not border:
            break
        got = bmesh.ops.holes_fill(bm, edges=border, sides=0)["faces"]
        if not got:
            # (a loop that touches itself, or one ragged with spurs: a beauty fill of its own edges)
            got = [g for g in bmesh.ops.triangle_fill(bm, use_beauty=True, use_dissolve=False, edges=border)["geom"] if isinstance(g, bmesh.types.BMFace)]
        if not got:
            # (spurs: dangling faces at the border go, then try again)
            spur = [f for f in set(f for e in border for f in e.link_faces) if sum(1 for e in f.edges if len(e.link_faces) == 1) >= 2]
            if not spur:
                break
            bmesh.ops.delete(bm, geom=spur, context="FACES_ONLY")
            continue
        made += bmesh.ops.triangulate(bm, faces=got, quad_method="BEAUTY", ngon_method="BEAUTY")["faces"]
    made = list(set(f for f in made if f.is_valid))
    bmesh.ops.recalc_face_normals(bm, faces=made)
    # Each patch one colour, the stone's next to it (a corner's UV taken from an old face across an edge, for the whole
    # face): UVs carried from round a hole spanned the texture's islands and smeared stripes across it.
    uvl = bm.loops.layers.uv.active
    new = set(made)
    done_uv = set()
    todo = list(new)
    for sweep in range(12):
        rest = []
        for f in todo:
            uv = None
            for e in f.edges:
                for g in e.link_faces:
                    if g is f or g in new and g not in done_uv:
                        continue
                    for l in g.loops:
                        if l.vert in e.verts:
                            uv = l[uvl].uv.copy()
                            break
                    if uv is not None:
                        break
                if uv is not None:
                    break
            if uv is None:
                rest.append(f)
                continue
            for l in f.loops:
                l[uvl].uv = uv
            done_uv.add(f)
        todo = rest
        if not todo:
            break
    left = [e for e in bm.edges if len(e.link_faces) == 1]
    top = max((v.co.z for v in av if v.is_valid), default=0.0)
    print(f"ARM raised: {len(arm)} faces of arm, {len(cut)} cut, {len(scraps)} scrap faces gone, {slivers} slivers dropped, "
          f"{len(made)} faces close the holes ({len(left)} border edges left open, {len(todo)} patches without a colour); its hand {top:.0f} cm up")
    bm.transform(Matrix.Diagonal((1.0 / s0, -1.0 / s0, 1.0 / s0, 1.0)))
    bmesh.ops.reverse_faces(bm, faces=bm.faces)
    bm.to_mesh(obj.data)
    bm.free()


if opts.get("--raise-arm", "0") == "1":
    raise_arm(height / tall)
    # (the import's custom normals no longer fit the moved arm: shaded smooth from the faces again)
    bpy.context.view_layer.objects.active = obj
    try:
        bpy.ops.mesh.customdata_custom_splitnormals_clear()
    except Exception as ex:
        print(f"ARM normals: {ex}")
    for p in obj.data.polygons:
        p.use_smooth = True
    obj.data.update()
    tall = recentre()
bpy.ops.export_scene.gltf(filepath=out_glb, export_format="GLB", use_selection=False)

# ---- measures, in Unreal cm (Unreal Y = -Blender Y)
co = np.array([v.co[:] for v in obj.data.vertices])
k = height / (co[:, 2].max() - co[:, 2].min())
bm = bmesh.new()
bm.from_mesh(obj.data)
bm.faces.ensure_lookup_table()
bmesh.ops.triangulate(bm, faces=bm.faces[:])
rng = random.Random(7)
pts, nrm = [], []
for f in bm.faces:
    a, b, c = (v.co * k for v in f.verts)
    area = f.calc_area() * k * k
    n = max(1, int(area / (40.0 * 40.0)))
    for _ in range(n):
        u, w = rng.random(), rng.random()
        if u + w > 1:
            u, w = 1 - u, 1 - w
        p = a + (b - a) * u + (c - a) * w
        pts.append((p.x, -p.y, p.z))
        nrm.append((f.normal.x, -f.normal.y, f.normal.z))
bm.free()
P = np.array(pts)
N = np.array(nrm)
lines = []

# REST
low = P[P[:, 2] < 260.0]
cells = {}
for p in low:
    key = (int(math.floor(p[0] / 350.0)), int(math.floor(p[1] / 350.0)))
    if key not in cells or p[2] < cells[key][2]:
        cells[key] = p
for p in cells.values():
    lines.append(f"REST {p[0]:.0f} {p[1]:.0f} {p[2]:.0f}")

# BOX: slabs of 3 m, a 2 m grid, insides filled (flood from outside), runs along X.
G, S = 200.0, 300.0
x0, y0 = P[:, 0].min() - G, P[:, 1].min() - G
nx, ny = int((P[:, 0].max() - x0) / G) + 2, int((P[:, 1].max() - y0) / G) + 2
top = P[:, 2].max()
z = 0.0
nb = 0
while z < top:
    sl = P[(P[:, 2] >= z) & (P[:, 2] < z + S)]
    if len(sl):
        occ = np.zeros((nx, ny), bool)
        ix = ((sl[:, 0] - x0) / G).astype(int)
        iy = ((sl[:, 1] - y0) / G).astype(int)
        occ[ix, iy] = True
        out = np.zeros_like(occ)
        stack = [(0, 0)]
        out[0, 0] = True
        while stack:
            i, j = stack.pop()
            for di, dj in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                a, b = i + di, j + dj
                if 0 <= a < nx and 0 <= b < ny and not out[a, b] and not occ[a, b]:
                    out[a, b] = True
                    stack.append((a, b))
        solid = ~out
        zt = min(z + S, sl[:, 2].max())
        for j in range(ny):
            i = 0
            while i < nx:
                if solid[i, j]:
                    s = i
                    while i < nx and solid[i, j]:
                        i += 1
                    bx0, bx1 = x0 + s * G, x0 + i * G
                    by0, by1 = y0 + j * G, y0 + (j + 1) * G
                    lines.append(f"BOX {(bx0 + bx1) / 2:.0f} {(by0 + by1) / 2:.0f} {(z + zt) / 2:.0f} {(bx1 - bx0) / 2:.0f} {(by1 - by0) / 2:.0f} {(zt - z) / 2:.0f}")
                    nb += 1
                else:
                    i += 1
    z += S

# SPEAR: on the back and flanks (normal pointing back or sideways, not up or down), 35-75% up, spread apart; on the body
# (within 16 m of its axis and not the raised arm, out past 11 m on its left above 20 m).
hgt = P[:, 2].max()
mid = (P[:, 2] > 0.3 * hgt) & (P[:, 2] < 0.6 * hgt)
axis = np.median(P[mid][:, :2], axis=0)
onbody = (np.linalg.norm(P[:, :2] - axis, axis=1) < 1600.0) & ~((P[:, 1] < -1100.0) & (P[:, 2] > 2000.0))   # (the raised arm)
cand = np.where((P[:, 2] > 0.35 * hgt) & (P[:, 2] < 0.75 * hgt) & (np.abs(N[:, 2]) < 0.45) & (N[:, 0] < 0.3) & onbody)[0]
chosen = []
rng2 = random.Random(11)
order = list(cand)
rng2.shuffle(order)
for i in order:
    if all(np.linalg.norm(P[i] - P[c]) > 700.0 for c in chosen):
        chosen.append(i)
    if len(chosen) == 6:
        break
for i in chosen:
    lines.append(f"SPEAR {P[i][0]:.0f} {P[i][1]:.0f} {P[i][2]:.0f} {N[i][0]:.2f} {N[i][1]:.2f} {N[i][2]:.2f}")

# NECK: going up from 40%, the slab whose spread is least before the cap's jump.
best = None
for zz in np.arange(0.55 * hgt, 0.68 * hgt, 150.0):   # (under the cap's rim)
    sl = P[(P[:, 2] >= zz) & (P[:, 2] < zz + 150.0) & onbody]
    if len(sl) < 20:
        continue
    c = sl[:, :2].mean(0)
    r = np.percentile(np.linalg.norm(sl[:, :2] - c, axis=1), 80)
    if best is None or r < best[3]:
        best = (c[0], c[1], zz + 75.0, r)
if best:
    lines.append(f"NECK {best[0]:.0f} {best[1]:.0f} {best[2]:.0f} {best[3]:.0f}")
    # RING: the kite line pulled taut round that slab: its convex hull (a rope round a hunched back spans the hollow),
    # 25 cm out, 16 points evenly along it.
    sl = P[(np.abs(P[:, 2] - best[2]) < 90.0) & onbody][:, :2]
    pts = sorted(set((round(x, 1), round(y, 1)) for x, y in sl))
    def cross(o, a, b):
        return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])
    lower, upper = [], []
    for q in pts:
        while len(lower) >= 2 and cross(lower[-2], lower[-1], q) <= 0:
            lower.pop()
        lower.append(q)
    for q in reversed(pts):
        while len(upper) >= 2 and cross(upper[-2], upper[-1], q) <= 0:
            upper.pop()
        upper.append(q)
    hull = np.array(lower[:-1] + upper[:-1])
    hc = hull.mean(0)
    seg = np.linalg.norm(np.roll(hull, -1, axis=0) - hull, axis=1)
    per = seg.sum()
    cum = np.concatenate([[0], np.cumsum(seg)])
    for b16 in range(16):
        t = per * b16 / 16
        i = min(int(np.searchsorted(cum, t, side="right")) - 1, len(hull) - 1)
        f = (t - cum[i]) / max(seg[i], 1e-6)
        q = hull[i] + (hull[(i + 1) % len(hull)] - hull[i]) * f
        q = q + (q - hc) / max(np.linalg.norm(q - hc), 1e-6) * 25.0
        lines.append(f"RING {q[0]:.0f} {q[1]:.0f} {best[2]:.0f}")

ext = (P.max(0) - P.min(0))
lines.insert(0, f"# {len(P)} surface samples, size {ext[0]:.0f} x {ext[1]:.0f} x {ext[2]:.0f} cm, {nb} boxes")
open(out_txt, "w").write("\n".join(lines) + "\n")
print("\n".join(lines[:3]))
print(f"paper titan: {tris} triangles in, size {ext[0]:.0f} x {ext[1]:.0f} x {ext[2]:.0f} cm, {nb} boxes, {len(chosen)} spears")
