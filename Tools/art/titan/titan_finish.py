# Blender (headless): ready the Kneeling Titan's image-to-3D model for the game and measure it for its code
# (WRFungalScenery.cpp KneelingTitan).
#   blender -b -P titan_finish.py -- <in_textured.glb> <out.glb> <out_tables.txt> [--spear qx,qy,qz,dx,dy,dz]
#     [--body <body.glb>] [--plates <plates.json>] [--cracks 28] [--seed 5] [--height 3500]
# The model: turned to face +X, centred over the origin with its bottom at zero (normalize_prop's frame), then
#   - its left arm thrust down into the ground ahead of its knee (titan_pose.py), the holes it tore in the ribs and the
#     knee closed with broken stone (rough hollows of fractured facets, grained, cracks running out of them),
#   - gill plates on its flanks where the painter gave it a man's ribs: thin stone fins (rounded edges) following the
#     ribs round from near the spine, their upper faces shelves at 32 degrees, sprung outward at their front ends like
#     the bars of a broken birdcage, some snapped short,
#   - its texture turned to grey-brown stone: the painted shading kept as light and shade, the black the painter left
#     under the cap and in the hollows lifted so the face reads in the cap's shadow, the cap's pale patches (where two
#     painted views met) evened out, a mottle laid over it in 3D (no seams at the texture's island edges),
#   - dark cracks drawn into it along the same lines the foxfire glows at night,
#   - welded and shaded smooth (the plates too: rounded edges; the broken stone of the tears flat).
# The tables, in Unreal cm in the mesh's own frame at the game height (+X forward, Unreal Y = -Blender Y, bottom at 0):
#   SPEAR    where the spear goes in and comes out of the cap.   CRACK*  the cracks (a point every ~60 cm).
#   RIM      a line just inside the cap's rim, round its front (the glow under it at night).
#   REST     where it meets the ground (the lowest point in each 3.5 m cell, under 2.6 m).   ARMENTRY  where the arm goes in.
# --body writes the body without its plates (for titan_boxes.py: the collision fits the body); --plates the plates'
# sections (titan_boxes.py --plates fits their boxes).
# The titan as built (12-05; run in C:/Dev/WildreachArt: concept out/titan_b_6.png from batch_titan.json, build3d_batch.py):
#   blender -b -P titan_finish.py -- out/titan_b_textured.glb out/titan/kneeling_titan.glb out/titan/tables.txt
#     --spear 1250,-150,3150,0.3,0.92,-0.25 --body out/titan/kneeling_titan_body.glb --plates out/titan/plates.json
#   blender -b -P titan_boxes.py -- out/titan/kneeling_titan_body.glb bones.json out/titan/bx --plates out/titan/plates.json
# then import kneeling_titan.glb with Tools/import_prop.py (=KneelingTitan; move the old folder out first) and copy the
# tables into KneelingTitan() (WRFungalScenery.cpp).
import bpy, bmesh, sys, os, math, random
import numpy as np
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree
from mathutils.geometry import barycentric_transform

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import titan_pose

argv = sys.argv[sys.argv.index("--") + 1:]
src, out_glb, out_txt = argv[0], argv[1], argv[2]
opts = {"--height": "3500", "--cracks": "28", "--seed": "5"}
for i in range(3, len(argv) - 1, 2):
    opts[argv[i]] = argv[i + 1]
H, NCRACK = float(opts["--height"]), int(opts["--cracks"])
random.seed(int(opts["--seed"]))
lines = []


def emit(s):
    print(s)
    lines.append(s)


def smooth(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0.0, 1.0)
    return t * t * (3 - 2 * t)


# ---- load, face +X, centre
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
me.transform(Matrix.Rotation(math.radians(180), 4, "Z"))
co = np.empty(len(me.vertices) * 3)
me.vertices.foreach_get("co", co)
co = co.reshape(-1, 3)
lo, hi = co.min(0), co.max(0)
me.transform(Matrix.Translation(Vector((-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -lo[2]))))
me.update()
s = H / float(hi[2] - lo[2])
emit(f"MODEL {hi[0]-lo[0]:.3f} x {hi[1]-lo[1]:.3f} x {hi[2]-lo[2]:.3f} m; {s:.2f} cm per model metre")

# ---- the game-frame mesh everything is done on: (x, -y, z) * s, welded, faces turned back out after the mirror
gb = bmesh.new()
gb.from_mesh(me)
bmesh.ops.remove_doubles(gb, verts=gb.verts, dist=1e-6)
gb.transform(Matrix.Diagonal((s, -s, s, 1.0)))
bmesh.ops.reverse_faces(gb, faces=gb.faces)
part = gb.faces.layers.int.new("part")   # 0 body, 1 gill plate, 2 a patch over a hole the arm tore
uvl = gb.loops.layers.uv.active

# ---- the arm
patches, entry = titan_pose.pose_left_arm(gb, log=emit)
emit(f"ARMENTRY {entry[0]:.0f} {entry[1]:.0f}")
patches, tears = titan_pose.break_patches(gb, patches, log=emit)
small, _ = titan_pose.close_holes(gb, log=emit)
for f in patches + small:
    if f.is_valid:
        f[part] = 2

# ---- gill plates: in planes tipped back from the spine's (their upper faces lie at 32 degrees: shelves a climber can
# stand on), each a thin stone fin with rounded edges (a stadium in section, shaded smooth) following the ribs round
# from near the spine, then sprung off the flank at its front end.
gb.normal_update()
tree0 = BVHTree.FromBMesh(gb)
P0, P1 = Vector((-1150, -150, 1050)), Vector((300, -150, 2300))
AX = (P1 - P0).normalized()
SPINE = (P1 - P0).length
LAT = Vector((0, 1, 0))
NP = Vector((math.cos(math.radians(58)), 0.0, math.sin(math.radians(58))))
BACKP = NP.cross(LAT)   # up and back, in the plates' planes
rng = random.Random(11)
plate_faces, plate_rows = [], []
for side in (-1, 1):
    lat = LAT * side
    for k in range(6):
        sk = 0.30 + 0.078 * k + rng.uniform(-0.015, 0.015)
        C = P0 + AX * (SPINE * sk)
        broken = rng.random() < 0.4
        th0 = 24.0
        th_end = rng.uniform(96, 118) if broken else rng.uniform(138, 168)
        th_peel = min(th_end - 18, rng.uniform(100, 118))
        peel = rng.uniform(260, 460)
        thick = rng.uniform(30, 38)
        ring, prev, peel_at = [], None, None
        th = th0
        while th <= th_end + 0.01:
            t = math.radians(th)
            D = BACKP * math.cos(t) + lat * math.sin(t)
            hit = tree0.ray_cast(C, D, 3000)
            if hit[0] is None:
                break
            r = (hit[0] - C).length
            if prev is not None and abs(r - prev) > 160:
                break   # (an arm in the way: the plate stops there, snapped)
            prev = r
            f = (th - th0) / max(1.0, th_end - th0)
            # Low where it leaves the back (40 cm: a step), standing up to 1.1 m proud of the flank, then sprung off it.
            h = 40 + 70 * min(1.0, f * 2.2)
            g = max(0.0, (th - th_peel) / max(1.0, th_end - th_peel))
            if g > 0 and peel_at is None:
                peel_at = len(ring)
            lift = peel * g ** 1.8
            inner = C + D * (r - 40 + lift) + lat * (0.45 * lift)
            outer = C + D * (r + h + 25 * g + 1.1 * lift) + lat * (0.55 * lift)
            ring.append((inner, outer))
            th += 5.0
        if len(ring) < 4:
            continue
        if broken:
            # A snapped end: the last section's outer edge torn back toward the inner.
            i0, o0 = ring[-1]
            ring[-1] = (i0, i0 + (o0 - i0) * rng.uniform(0.3, 0.6))
        # The section: a stadium (two half-rounds of the plate's thickness joined by its two faces), 10 points.
        vs = []
        for inner, outer in ring:
            Rd = (outer - inner).normalized()
            hw = thick / 2
            a_c, b_c = inner + Rd * hw, outer - Rd * hw
            if (b_c - inner).dot(Rd) < hw:
                b_c = a_c
            sec = []
            for q in range(5):
                ang = math.pi * (-0.5 + q / 4)
                sec.append(b_c + (Rd * math.cos(ang) + NP * math.sin(ang)) * hw)
            for q in range(5):
                ang = math.pi * (0.5 + q / 4)
                sec.append(a_c + (Rd * math.cos(ang) + NP * math.sin(ang)) * hw)
            vs.append([gb.verts.new(p) for p in sec])
        new = []
        for a, b in zip(vs[:-1], vs[1:]):
            for q in range(10):
                new.append(gb.faces.new((a[q], a[(q + 1) % 10], b[(q + 1) % 10], b[q])))
        new.append(gb.faces.new(vs[0][::-1]))
        new.append(gb.faces.new(vs[-1]))
        bmesh.ops.recalc_face_normals(gb, faces=new)
        for fc in new:
            fc[part] = 1
        plate_faces += new
        plate_rows.append({"thick": thick, "np": list(NP), "peel": peel_at if peel_at is not None else len(ring),
                           "samples": [list(i) + list(o) for i, o in ring]})
emit(f"PLATES {len(plate_rows)} plates, {len(plate_faces)} faces")
if "--plates" in opts:
    import json
    json.dump(plate_rows, open(opts["--plates"], "w"))

bmesh.ops.triangulate(gb, faces=gb.faces[:], quad_method="BEAUTY", ngon_method="BEAUTY")
gb.faces.ensure_lookup_table()
gb.normal_update()

# ---- the texture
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
rgb = px[:, :, :3].copy()
L = np.clip(rgb @ np.array([0.299, 0.587, 0.114], dtype=np.float32), 0, 1)

# Where every texel is on the body (its position), rasterised from the body's triangles.
pos = np.zeros((Hh, W, 3), np.float32)
cov = np.zeros((Hh, W), bool)
for f in gb.faces:
    if f[part] != 0:
        continue
    ls = f.loops
    uv = np.array([[l[uvl].uv.x * W, l[uvl].uv.y * Hh] for l in ls])
    p3 = np.array([l.vert.co[:] for l in ls])
    x0, y0 = np.floor(uv.min(0)).astype(int)
    x1, y1 = np.ceil(uv.max(0)).astype(int)
    x0, y0 = max(x0, 0), max(y0, 0)
    x1, y1 = min(x1, W - 1), min(y1, Hh - 1)
    if x1 < x0 or y1 < y0:
        continue
    gx, gy = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
    (ax_, ay_), (bx_, by_), (cx_, cy_) = uv
    den = (by_ - cy_) * (ax_ - cx_) + (cx_ - bx_) * (ay_ - cy_)
    if abs(den) < 1e-9:
        continue
    w0 = ((by_ - cy_) * (gx - cx_) + (cx_ - bx_) * (gy - cy_)) / den
    w1 = ((cy_ - ay_) * (gx - cx_) + (ax_ - cx_) * (gy - cy_)) / den
    w2 = 1 - w0 - w1
    inside = (w0 >= -0.02) & (w1 >= -0.02) & (w2 >= -0.02)
    if not inside.any():
        continue
    yy, xx = (gy[inside] - 0.5).astype(int), (gx[inside] - 0.5).astype(int)
    pos[yy, xx] = w0[inside, None] * p3[0] + w1[inside, None] * p3[1] + w2[inside, None] * p3[2]
    cov[yy, xx] = True
emit(f"TEXELS on the body {int(cov.sum())} of {W * Hh}")


def mottle(p):
    """A stone mottle in 3D (cm): a few long waves in odd directions, about -1..1."""
    out = np.zeros(p.shape[:-1], np.float32)
    g = random.Random(3)
    for k in range(7):
        d = np.array([g.uniform(-1, 1) for _ in range(3)]); d /= np.linalg.norm(d)
        out += np.sin(p @ d * (0.004 * (1.7 ** k)) + g.uniform(0, 6.3)) / (1.3 ** k)
    return out / 2.6


noise = np.where(cov, mottle(pos), 0.0).astype(np.float32)
stone = np.array([118, 113, 107], np.float32) / 255.0
# The cap's frame (fitted to its dome): its rim about 3.2 m down the axis from here, 18 m across.
CAPC = np.array([1061.0, -150.0, 2797.0])
CAPA = np.array([math.cos(math.radians(56)), 0.0, math.sin(math.radians(56))])
rel = pos - CAPC
along = rel @ CAPA
dist = np.linalg.norm(rel, axis=-1)
cap = cov & (along > -320) & (dist < 1150)
under = cov & (along <= -320) & (dist < 1600)
# The face, the head and the gills under the cap: the painter's black lifted to a shadowed stone (it still sits in the
# cap's shadow in the game, so it reads as a face, not a hole).
lift = (smooth(-260.0, -360.0, along) * smooth(1600.0, 1300.0, dist)).astype(np.float32) * under
Lb = 0.55 + 0.6 * L
Lb = Lb * (1 - lift) + (0.78 + 0.35 * L) * lift
col = stone[None, None, :] * Lb[..., None] * (1 + 0.07 * noise[..., None]) * 0.92 + rgb * 0.08 * Lb[..., None]
# The cap: its own luminance squeezed toward its middle (the pale patches go, the dome's painted shading stays faint).
if cap.any():
    med = float(np.median(L[cap]))
    Lc = med + 0.3 * (L - med)
    capstone = np.array([110, 104, 97], np.float32) / 255.0
    capcol = capstone[None, None, :] * (0.55 + 0.6 * Lc)[..., None] * (1 + 0.09 * noise[..., None])
    col = np.where(cap[..., None], capcol, col)
px[:, :, :3] = np.clip(col, 0, 1)

# Two blocks in empty corners of the texture (the image model's islands leave room), the first 64 px squares with nothing
# of the body in them: plain stone for the plates, broken stone for the tears (darker, grained, a few veins).
sat = cov.astype(np.int32).cumsum(0).cumsum(1)
BS = 64
spots = []
for y in range(0, Hh - BS, 8):
    for x in range(0, W - BS, 8):
        tot = sat[y + BS - 1, x + BS - 1] - (sat[y - 1, x + BS - 1] if y else 0) - (sat[y + BS - 1, x - 1] if x else 0) + (sat[y - 1, x - 1] if x and y else 0)
        if tot == 0 and all(abs(x - qx) >= BS or abs(y - qy) >= BS for qx, qy in spots):
            spots.append((x, y))
    if len(spots) >= 2:
        break
if len(spots) < 2:
    raise SystemExit("no room in the texture for the plates' and the tears' stone")
gy, gx = np.mgrid[0:BS, 0:BS].astype(np.float32)
(sx, sy), (fx, fy) = spots[:2]
px[sy:sy + BS, sx:sx + BS, :3] = stone[None, None, :] * 0.74 * (1 + 0.05 * np.sin(gx * 0.35) * np.sin(gy * 0.27 + 1.0))[..., None]
grain = np.random.default_rng(7).uniform(-1, 1, (BS, BS)).astype(np.float32)
veins = np.clip(1 - np.abs(np.sin(gx * 0.21 + np.sin(gy * 0.13) * 2.2)) * 6, 0, 1) * 0.35
px[fy:fy + BS, fx:fx + BS, :3] = stone[None, None, :] * 0.62 * (1 + 0.16 * grain - veins)[..., None]
emit(f"STONE BLOCKS plates at {sx},{sy}, tears at {fx},{fy} ({BS} px)")
u0, v0 = (sx + BS * 0.3) / W, (sy + BS * 0.3) / Hh
du, dv = BS * 0.4 / W, BS * 0.4 / Hh
for f in gb.faces:
    if f[part] == 1:
        for l in f.loops:
            c = l.vert.co
            l[uvl].uv = (u0 + du * (0.5 + 0.5 * math.sin(c.x * 0.003 + c.z * 0.002)), v0 + dv * (0.5 + 0.5 * math.sin(c.y * 0.003 - c.z * 0.0025)))
    elif f[part] == 2:
        # Each broken facet its own window on the grain (12 px a metre, about its own middle, shifted by where it is).
        n = f.normal
        a1 = n.orthogonal().normalized()
        a2 = n.cross(a1)
        mid = f.calc_center_median()
        cu = fx + BS / 2 + (math.sin(mid.x * 0.011 + mid.z * 0.007) * 14)
        cv = fy + BS / 2 + (math.sin(mid.y * 0.013 - mid.x * 0.005) * 14)
        for l in f.loops:
            d = l.vert.co - mid
            l[uvl].uv = ((cu + max(-14.0, min(14.0, d.dot(a1) * 0.12))) / W, (cv + max(-14.0, min(14.0, d.dot(a2) * 0.12))) / Hh)

# ---- cracks over the body (not the plates or patches), painted dark, each kept as a polyline
body = gb.copy()
bpart = body.faces.layers.int.get("part")
bmesh.ops.delete(body, geom=[f for f in body.faces if f[bpart] == 1], context="FACES")
body.faces.ensure_lookup_table()
body.normal_update()
buvl = body.loops.layers.uv.active
tree = BVHTree.FromBMesh(body)


def uv_at(loc, fi):
    f = body.faces[fi]
    a, b, c = (l.vert.co for l in f.loops)
    ua, ub, uc = (Vector((l[buvl].uv.x, l[buvl].uv.y, 0)) for l in f.loops)
    u = barycentric_transform(loc, a, b, c, ua, ub, uc)
    return u.x, u.y


def paint(loc, fi, radius_px, depth):
    if body.faces[fi][bpart] != 0:
        return
    u, v = uv_at(loc, fi)
    cx, cy = u * W, v * Hh
    r = int(math.ceil(radius_px)) + 1
    for y in range(int(cy) - r, int(cy) + r + 1):
        for x in range(int(cx) - r, int(cx) + r + 1):
            if 0 <= x < W and 0 <= y < Hh:
                d = math.hypot(x + 0.5 - cx, y + 0.5 - cy)
                if d < radius_px:
                    px[y, x, :3] *= 1.0 - depth * (1.0 - d / radius_px) ** 0.7


def walk(p, d, length, width=1.0):
    """A crack from p along d over the surface, painted dark; returns its polyline (a point every ~60 cm)."""
    pts, walked, step = [], 0.0, 6.0
    loc, last = p, None
    while walked < length:
        hit = tree.find_nearest(loc)
        if hit[0] is None:
            break
        loc, nrm, fi = hit[0], hit[1], hit[2]
        t = walked / length
        paint(loc, fi, (1.2 + 1.6 * math.sin(math.pi * t)) * width, min(0.9, (0.55 + 0.25 * math.sin(math.pi * t)) * (0.85 + 0.15 * width)))
        if last is None or (loc - last).length >= 60 or walked + step >= length:
            pts.append(loc.copy())
            last = loc.copy()
        d = d - nrm * d.dot(nrm)
        if d.length < 1e-4:
            break
        d = (Matrix.Rotation(math.radians(random.uniform(-9, 9)), 3, nrm) @ d.normalized()).normalized()
        loc = loc + d * step
        walked += step
    return pts


cracks = []
if "--spear" in opts:
    q = [float(v) for v in opts["--spear"].split(",")]
    Q, D = Vector(q[:3]), Vector(q[3:6]).normalized()
    hin, hout = tree.ray_cast(Q - D * 4000, D), tree.ray_cast(Q + D * 4000, -D)
    for hit, first in ((hin, True), (hout, False)):
        loc, nrm = hit[0], hit[1]
        base = ((D if first else -D) - nrm * (D if first else -D).dot(nrm)).normalized()
        for k, ang in enumerate((180, 115, 245, 0) if first else (180, 120, 240)):
            dd = (Matrix.Rotation(math.radians(ang + random.uniform(-15, 15)), 3, nrm) @ base).normalized()
            pts = walk(loc + dd * 20, dd, random.uniform(500, 900) if k == 0 else random.uniform(250, 500), 1.6 if k == 0 else 1.2)
            if len(pts) >= 3:
                cracks.append(pts)
    emit(f"SPEAR entry {hin[0].x:.0f} {hin[0].y:.0f} {hin[0].z:.0f} exit {hout[0].x:.0f} {hout[0].y:.0f} {hout[0].z:.0f}")
# The tears: cracks running out of every break across the stone round it (three from a big one, one from a small).
for loop, Ct, nt, Rt in tears:
    if Rt < 60:
        continue
    for k in range(3 if Rt > 140 else 1):
        p = loop[int(random.random() * len(loop))]
        out = p - Ct
        out = (out - nt * out.dot(nt)).normalized()
        pts = walk(p + out * 15, out, random.uniform(260, 520) * (1.0 if Rt > 140 else 0.7), 1.3)
        if len(pts) >= 3:
            cracks.append(pts)
faces = [f for f in body.faces if f[bpart] == 0 and f.calc_area() > 0]
areas = np.array([f.calc_area() for f in faces])
cum = np.cumsum(areas) / areas.sum()
starts, tries = [], 0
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
    down = Vector((0, 0, -1)) + n * n.z
    if down.length < 0.25:
        down = n.orthogonal()
    d = (Matrix.Rotation(math.radians(random.uniform(-40, 40)), 3, n) @ down.normalized()).normalized()
    pts = walk(p, d, random.uniform(350, 800))
    if len(pts) >= 3:
        cracks.append(pts)
emit(f"CRACKS {len(cracks)} ({sum(len(c) for c in cracks)} points)")
emit("CRACKLEN " + ", ".join(str(len(c)) for c in cracks))
emit("CRACKPTS " + ", ".join(f"{{ {p.x:.0f}, {p.y:.0f}, {p.z:.0f} }}" for c in cracks for p in c))

px = px.reshape(-1)
img.pixels.foreach_set(px)
img.update()
img.pack()

# ---- the glow under the cap's rim: a line just inside the rim round its front (the side over the face)
A3 = Vector(CAPA.tolist())
EF = Vector((0, 1, 0)).cross(A3).normalized()   # forward and down, off the cap's axis
EY = Vector((0, 1, 0))
rim = []
for k in range(15):
    phi = math.radians(-105 + 15 * k)
    dr = EF * math.cos(phi) + EY * math.sin(phi)
    o = Vector(CAPC.tolist()) + A3 * -400 + dr * 450
    hit = tree.ray_cast(o, dr, 1200)
    if hit[0] is not None:
        rim.append(hit[0] - dr * 12 - A3 * 10)
emit("RIM " + ", ".join(f"{{ {p.x:.0f}, {p.y:.0f}, {p.z:.0f} }}" for p in rim))

# ---- where it meets the ground: the lowest point in each 3.5 m cell, under 2.6 m
cells = {}
for v in body.verts:
    p = v.co
    if p.z < 260:
        k = (int(math.floor(p.x / 350)), int(math.floor(p.y / 350)))
        if k not in cells or p.z < cells[k].z:
            cells[k] = p.copy()
emit("REST " + ", ".join(f"{{ {p.x:.0f}.f, {p.y:.0f}.f, {p.z:.0f}.f }}" for p in sorted(cells.values(), key=lambda p: (p.x, p.y))))


def to_blender(b):
    b.transform(Matrix.Diagonal((1 / s, -1 / s, 1 / s, 1.0)))
    bmesh.ops.reverse_faces(b, faces=b.faces)


if "--body" in opts:
    to_blender(body)
    bme = bpy.data.meshes.new("titan_body")
    body.to_mesh(bme)
    bo = bpy.data.objects.new("titan_body", bme)
    bpy.context.scene.collection.objects.link(bo)
    bpy.ops.object.select_all(action="DESELECT")
    bo.select_set(True)
    bpy.ops.export_scene.gltf(filepath=opts["--body"], export_format="GLB", use_selection=True, export_materials="NONE")
    bpy.data.objects.remove(bo)
body.free()

# ---- back to the model's frame; smooth, the broken stone of the tears flat (fractured facets)
to_blender(gb)
gb.faces.ensure_lookup_table()
smooth_flags = [f[part] != 2 for f in gb.faces]
gb.faces.layers.int.remove(part)
gb.to_mesh(me)
gb.free()
if me.has_custom_normals:
    bpy.context.view_layer.objects.active = obj
    bpy.ops.mesh.customdata_custom_splitnormals_clear()
for poly, sm in zip(me.polygons, smooth_flags):
    poly.use_smooth = sm
me.update()
bpy.ops.object.select_all(action="DESELECT")
obj.select_set(True)
bpy.ops.export_scene.gltf(filepath=out_glb, export_format="GLB", use_selection=True)
open(out_txt, "w").write("\n".join(lines) + "\n")
print("finished", out_glb, out_txt)
