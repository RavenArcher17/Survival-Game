# Blender (headless): ready the Sky islands' Paper Titan (an image-to-3D model) for the game and measure it for its code
# (WRSkyScenery2.cpp PaperTitan).
#   blender -b -P paper_titan_finish.py -- <in_textured.glb> <out.glb> <out_tables.txt> [--yaw 0] [--height 4000]
#     [--faces 30000] [--tex 2048] [--tone 0.8] [--grey 0.55]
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
#   blender -b -P paper_titan_finish.py -- out/ptitan_d_textured.glb out/ptitan/paper_titan.glb out/ptitan/tables.txt --yaw <y>
# then import paper_titan.glb with Tools/import_prop.py (=PaperTitan) and copy the tables into PaperTitan().
import bpy, bmesh, sys, math, random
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

if yaw:
    obj.data.transform(Matrix.Rotation(math.radians(yaw), 4, "Z"))
co = np.array([v.co[:] for v in obj.data.vertices])
lo, hi = co.min(0), co.max(0)
obj.data.transform(Matrix.Translation(Vector((-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -lo[2]))))
obj.data.update()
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

# SPEAR: on the back and flanks (normal pointing back or sideways, not up or down), 35-75% up, spread apart.
hgt = P[:, 2].max()
cand = np.where((P[:, 2] > 0.35 * hgt) & (P[:, 2] < 0.75 * hgt) & (np.abs(N[:, 2]) < 0.45) & (N[:, 0] < 0.3))[0]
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
for zz in np.arange(0.4 * hgt, 0.85 * hgt, 150.0):
    sl = P[(P[:, 2] >= zz) & (P[:, 2] < zz + 150.0)]
    if len(sl) < 20:
        continue
    c = sl[:, :2].mean(0)
    r = np.percentile(np.linalg.norm(sl[:, :2] - c, axis=1), 80)
    if best is None or r < best[3]:
        best = (c[0], c[1], zz + 75.0, r)
if best:
    lines.append(f"NECK {best[0]:.0f} {best[1]:.0f} {best[2]:.0f} {best[3]:.0f}")
    # RING: the kite line hugging the body round that slab: in each of 16 bearings from its middle, 25 cm out from the
    # farthest surface point there.
    sl = P[np.abs(P[:, 2] - best[2]) < 90.0]
    d = sl[:, :2] - np.array(best[:2])
    ang = np.arctan2(d[:, 1], d[:, 0])
    rad = np.linalg.norm(d, axis=1)
    for b in range(16):
        a = -math.pi + (b + 0.5) * 2 * math.pi / 16
        diff = np.abs((ang - a + math.pi) % (2 * math.pi) - math.pi)
        m = diff < math.pi / 16
        r = (rad[m].max() if m.any() else best[3]) + 25.0
        lines.append(f"RING {best[0] + math.cos(a) * r:.0f} {best[1] + math.sin(a) * r:.0f} {best[2]:.0f}")

ext = (P.max(0) - P.min(0))
lines.insert(0, f"# {len(P)} surface samples, size {ext[0]:.0f} x {ext[1]:.0f} x {ext[2]:.0f} cm, {nb} boxes")
open(out_txt, "w").write("\n".join(lines) + "\n")
print("\n".join(lines[:3]))
print(f"paper titan: {tris} triangles in, size {ext[0]:.0f} x {ext[1]:.0f} x {ext[2]:.0f} cm, {nb} boxes, {len(chosen)} spears")
