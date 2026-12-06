# Blender (headless): ready the Kneeling Titan's image-to-3D model for the game and measure it for its code
# (WRFungalScenery.cpp KneelingTitan).
#   blender -b -P titan_finish.py -- <in_textured.glb> <out.glb> <out_tables.txt> [--yaw 180] [--height 3500]
#     [--voxel 150] [--cracks 20] [--seed 5]
# The model: turned to face +X, centred over the origin with its bottom at zero (normalize_prop's frame), its texture
# turned to grey-brown stone (the painted shading kept as light and shade, the black the painter left in hollows lifted
# to a dark stone) with dark cracks drawn into it along the same lines the foxfire glows at night.
# The tables, in Unreal cm in the mesh's own frame at the game height (+X forward, Unreal Y = -Blender Y, bottom at 0):
#   BOXES   the solid inside voxelised and merged into boxes (centre, half size): the collision.
#   CRACKS  polylines over the surface (a point every ~60 cm), the foxfire strips.
#   FEET    where it meets the ground (clusters of the points within 40 cm of its bottom).
#   CAP     the cap: the centroid and box of its top part.
import bpy, bmesh, sys, math, random
import numpy as np
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree
from mathutils.geometry import barycentric_transform

argv = sys.argv[sys.argv.index("--") + 1:]
src, out_glb, out_txt = argv[0], argv[1], argv[2]
opts = {"--butt": "600", "--yaw": "180", "--height": "3500", "--voxel": "150", "--cracks": "20", "--seed": "5", "--cap-frac": "0.3"}
for i in range(3, len(argv) - 1, 2):
    opts[argv[i]] = argv[i + 1]
YAW, H, VOX, NCRACK, SEED, CAPF = float(opts["--yaw"]), float(opts["--height"]), float(opts["--voxel"]), int(opts["--cracks"]), int(opts["--seed"]), float(opts["--cap-frac"])
random.seed(SEED)
lines = []

def emit(s):
    print(s)
    lines.append(s)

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
me = obj.data
if YAW:
    me.transform(Matrix.Rotation(math.radians(YAW), 4, "Z"))
co = np.empty(len(me.vertices) * 3)
me.vertices.foreach_get("co", co)
co = co.reshape(-1, 3)
lo, hi = co.min(0), co.max(0)
me.transform(Matrix.Translation(Vector((-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -lo[2]))))
me.update()
height_m = float(hi[2] - lo[2])
s = H / height_m
emit(f"MODEL size {hi[0]-lo[0]:.3f} x {hi[1]-lo[1]:.3f} x {height_m:.3f} m; game scale {s:.2f} cm per model metre")

# The game-frame copy for measuring: (x, -y, z) * s, triangulated, faces flipped back out after the mirror.
bm = bmesh.new()
bm.from_mesh(me)
bmesh.ops.triangulate(bm, faces=bm.faces)
uvl = bm.loops.layers.uv.active
bm.transform(Matrix.Diagonal((s, -s, s, 1.0)))
bmesh.ops.reverse_faces(bm, faces=bm.faces)
bm.normal_update()
bm.faces.ensure_lookup_table()
tree = BVHTree.FromBMesh(bm)
P = np.array([v.co[:] for v in bm.verts])
glo, ghi = P.min(0), P.max(0)
emit(f"BOUNDS lo {glo[0]:.0f} {glo[1]:.0f} {glo[2]:.0f} hi {ghi[0]:.0f} {ghi[1]:.0f} {ghi[2]:.0f}")

# ---- the texture: grey-brown stone
img = None
for mat in me.materials:
    if mat and mat.use_nodes:
        for n in mat.node_tree.nodes:
            if n.type == "TEX_IMAGE" and n.image:
                img = n.image
W, Hh = img.size
px = np.empty(W * Hh * 4, dtype=np.float32)
img.pixels.foreach_get(px)
px = px.reshape(Hh, W, 4)
rgb = px[:, :, :3]
L = rgb @ np.array([0.299, 0.587, 0.114], dtype=np.float32)
stone = np.array([142, 138, 131], dtype=np.float32) / 255.0
shade = (0.46 + 0.7 * np.clip(L, 0, 1))[:, :, None]
# A little of the painted hue stays (the cap a shade browner than the body), broad blotches of lighter and darker stone.
yy, xx = np.mgrid[0:Hh, 0:W].astype(np.float32)
blot = 1.0 + 0.06 * np.sin(xx * 0.011 + yy * 0.007) * np.sin(yy * 0.013 - xx * 0.005 + 1.3)
new = (stone[None, None, :] * shade * 0.86 + rgb * 0.13 * (0.6 + 0.6 * shade)) * blot[:, :, None]
px[:, :, :3] = np.clip(new, 0, 1)

# ---- cracks: walk over the surface from spread starts, painting dark into the texture and keeping the polyline
def surf(p):
    hit = tree.find_nearest(p)
    return hit  # (location, normal, index, distance)

def uv_at(loc, fi):
    f = bm.faces[fi]
    a, b, c = (l.vert.co for l in f.loops)
    ua, ub, uc = (Vector((l[uvl].uv.x, l[uvl].uv.y, 0)) for l in f.loops)
    u = barycentric_transform(loc, a, b, c, ua, ub, uc)
    return u.x, u.y

def paint(loc, fi, radius_px, depth):
    u, v = uv_at(loc, fi)
    cx, cy = u * W, v * Hh
    r = int(math.ceil(radius_px)) + 1
    for y in range(int(cy) - r, int(cy) + r + 1):
        for x in range(int(cx) - r, int(cx) + r + 1):
            if 0 <= x < W and 0 <= y < Hh:
                d = math.hypot(x + 0.5 - cx, y + 0.5 - cy)
                if d < radius_px:
                    k = 1.0 - depth * (1.0 - d / radius_px) ** 0.7
                    px[y, x, :3] *= k

def walk(p, fi, d, length, width=1.0):
    """A crack from p along d over the surface, painted dark; returns its polyline (a point every ~60 cm)."""
    pts, walked, step = [], 0.0, 6.0
    loc, last_kept = p, None
    while walked < length:
        hit = surf(loc)
        if hit[0] is None:
            break
        loc, nrm, fi = hit[0], hit[1], hit[2]
        # Wider and deeper in the middle of its run, tapering to hairlines at both ends.
        t = walked / length
        paint(loc, fi, (1.2 + 1.6 * math.sin(math.pi * t)) * width, min(0.9, (0.55 + 0.25 * math.sin(math.pi * t)) * (0.85 + 0.15 * width)))
        if last_kept is None or (loc - last_kept).length >= 60 or walked + step >= length:
            pts.append(loc.copy())
            last_kept = loc.copy()
        d = (d - nrm * d.dot(nrm))
        if d.length < 1e-4:
            break
        d = (Matrix.Rotation(math.radians(random.uniform(-9, 9)), 3, nrm) @ d.normalized()).normalized()
        loc = loc + d * step
        walked += step
    return pts

cracks = []
# The spear's split: cracks radiating from where it went in and where it came out, the widest on the cap.
if "--spear" in opts:
    q = [float(v) for v in opts["--spear"].split(",")]
    Q, D = Vector(q[:3]), Vector(q[3:6]).normalized()
    hin, hout = tree.ray_cast(Q - D * 4000, D), tree.ray_cast(Q + D * 4000, -D)
    for hit, k0 in ((hin, 0), (hout, 3)):
        loc, nrm, fi = hit[0], hit[1], hit[2]
        base = (D - nrm * D.dot(nrm)).normalized() if k0 == 0 else (-D - nrm * (-D).dot(nrm)).normalized()
        for k, ang in enumerate((180, 115, 245, 0) if k0 == 0 else (180, 120, 240)):
            dd = (Matrix.Rotation(math.radians(ang + random.uniform(-15, 15)), 3, nrm) @ base).normalized()
            pts = walk(loc + dd * 20, fi, dd, random.uniform(500, 900) if k == 0 else random.uniform(250, 500), 1.6 if k == 0 else 1.2)
            if len(pts) >= 3:
                cracks.append(pts)
    butt = hin[0] - D * float(opts.get("--butt", "600"))
    tip = hout[0] + D * 140
    emit(f"SPEAR entry {hin[0].x:.0f} {hin[0].y:.0f} {hin[0].z:.0f} exit {hout[0].x:.0f} {hout[0].y:.0f} {hout[0].z:.0f} butt {butt.x:.0f} {butt.y:.0f} {butt.z:.0f} tip {tip.x:.0f} {tip.y:.0f} {tip.z:.0f}")

faces = [f for f in bm.faces if f.calc_area() > 0]
areas = np.array([f.calc_area() for f in faces])
cum = np.cumsum(areas) / areas.sum()
starts = []
tries = 0
while len(cracks) < NCRACK and tries < 5000:
    tries += 1
    f = faces[int(np.searchsorted(cum, random.random()))]
    a, b, c = (v.co for v in f.verts)
    u, w = random.random(), random.random()
    if u + w > 1:
        u, w = 1 - u, 1 - w
    p = a + (b - a) * u + (c - a) * w
    n = f.normal
    # Up the body and the cap's top, not its underside, the hands or the ground line; spread out.
    if p.z < 300 or n.z < -0.35 or any((p - q).length < 500 for q in starts):
        continue
    starts.append(p.copy())
    down = Vector((0, 0, -1)) - n * (-n.z)
    if down.length < 0.25:
        down = n.orthogonal()
    d = (Matrix.Rotation(math.radians(random.uniform(-40, 40)), 3, n) @ down.normalized()).normalized()
    pts = walk(p, f.index, d, random.uniform(350, 800))
    if len(pts) >= 3:
        cracks.append(pts)
emit(f"CRACKS {len(cracks)} ({sum(len(c) for c in cracks)} points)")
emit("CRACKLEN " + ", ".join(str(len(c)) for c in cracks))
emit("CRACKPTS " + ", ".join(f"{{ {p.x:.0f}.f, {p.y:.0f}.f, {p.z:.0f}.f }}" for c in cracks for p in c))

px = px.reshape(-1)
img.pixels.foreach_set(px)
img.update()
img.pack()

# ---- collision: voxel parity (three rays, two must agree), merged greedily into boxes
def inside(p):
    votes = 0
    for d in (Vector((0, 0, 1)), Vector((1, 0.013, 0.007)), Vector((-0.011, 1, 0.017))):
        n, q = 0, p.copy()
        for _ in range(64):
            hit = tree.ray_cast(q, d)
            if hit[0] is None:
                break
            n += 1
            q = hit[0] + d * 0.5
        votes += n % 2
    return votes >= 2

nx, ny, nz = (int(math.ceil((ghi[k] - glo[k]) / VOX)) for k in range(3))
solid = np.zeros((nx, ny, nz), dtype=bool)
for i in range(nx):
    for j in range(ny):
        for k in range(nz):
            solid[i, j, k] = inside(Vector((glo[0] + (i + 0.5) * VOX, glo[1] + (j + 0.5) * VOX, glo[2] + (k + 0.5) * VOX)))
emit(f"VOXELS {nx}x{ny}x{nz} at {VOX:.0f} cm: {int(solid.sum())} solid")
used = np.zeros_like(solid)
boxes = []
for k in range(nz):
    for j in range(ny):
        for i in range(nx):
            if not solid[i, j, k] or used[i, j, k]:
                continue
            i1 = i
            while i1 + 1 < nx and solid[i1 + 1, j, k] and not used[i1 + 1, j, k]:
                i1 += 1
            j1 = j
            while j1 + 1 < ny and solid[i:i1 + 1, j1 + 1, k].all() and not used[i:i1 + 1, j1 + 1, k].any():
                j1 += 1
            k1 = k
            while k1 + 1 < nz and solid[i:i1 + 1, j:j1 + 1, k1 + 1].all() and not used[i:i1 + 1, j:j1 + 1, k1 + 1].any():
                k1 += 1
            used[i:i1 + 1, j:j1 + 1, k:k1 + 1] = True
            boxes.append((i, j, k, i1, j1, k1))
emit(f"BOXCOUNT {len(boxes)}")
emit("BOXES " + ", ".join(
    f"{{ {glo[0] + (i + i1 + 1) * 0.5 * VOX:.0f}.f, {glo[1] + (j + j1 + 1) * 0.5 * VOX:.0f}.f, {glo[2] + (k + k1 + 1) * 0.5 * VOX:.0f}.f, "
    f"{(i1 - i + 1) * 0.5 * VOX:.0f}.f, {(j1 - j + 1) * 0.5 * VOX:.0f}.f, {(k1 - k + 1) * 0.5 * VOX:.0f}.f }}"
    for (i, j, k, i1, j1, k1) in boxes))
sv = np.argwhere(solid)
if len(sv):
    c = glo + (sv.mean(0) + 0.5) * VOX
    emit(f"MASS centre {c[0]:.0f} {c[1]:.0f} {c[2]:.0f}")

# ---- where it meets the ground: points within 40 cm of its bottom, clustered on a 3 m grid
low = P[P[:, 2] < glo[2] + 40]
cells = {}
for p in low:
    key = (int(p[0] // 300), int(p[1] // 300))
    cells.setdefault(key, []).append(p)
feet = [np.mean(v, 0) for v in cells.values() if len(v) >= 3]
emit("FEET " + ", ".join(f"{{ {p[0]:.0f}.f, {p[1]:.0f}.f }}" for p in feet))

# ---- the cap: its top part
top = P[P[:, 2] > ghi[2] - CAPF * (ghi[2] - glo[2])]
tc = top.mean(0)
emit(f"CAP centroid {tc[0]:.0f} {tc[1]:.0f} {tc[2]:.0f}; x {top[:, 0].min():.0f}..{top[:, 0].max():.0f} y {top[:, 1].min():.0f}..{top[:, 1].max():.0f} z {top[:, 2].min():.0f}..{top[:, 2].max():.0f}")
for frac in np.linspace(0, 0.95, 20):
    z0 = glo[2] + frac * (ghi[2] - glo[2])
    band = P[(P[:, 2] >= z0) & (P[:, 2] < z0 + 0.05 * (ghi[2] - glo[2]))]
    if len(band):
        emit(f"BAND z {z0:.0f}: x {band[:, 0].min():.0f}..{band[:, 0].max():.0f} y {band[:, 1].min():.0f}..{band[:, 1].max():.0f}")

bm.free()
# Smooth: the image-to-3D mesh came in flat-shaded and split at its texture seams, and in the game every triangle showed
# as a facet. Welded (the UVs are per corner, so the seams keep them) and shaded smooth, after the cracks are drawn so
# they stay where the tables put them.
wb = bmesh.new()
wb.from_mesh(me)
bmesh.ops.remove_doubles(wb, verts=wb.verts, dist=1e-6)
wb.to_mesh(me)
wb.free()
if me.has_custom_normals:
    bpy.context.view_layer.objects.active = obj
    bpy.ops.mesh.customdata_custom_splitnormals_clear()
for poly in me.polygons:
    poly.use_smooth = True
me.update()
bpy.ops.export_scene.gltf(filepath=out_glb, export_format="GLB", use_selection=False)
open(out_txt, "w").write("\n".join(lines) + "\n")
print("finished", out_glb, out_txt)
