# Blender (headless): a long body grown behind an image model's head, for the serpents, eels and worms (SDXL coils every
# long body, so only the head and a short neck are concepted: batch_l_heads.json). The head keeps the image model's mesh
# and texture; behind the neck a new tube lies straight along the ground (the worm rig's clips make the curves), its
# radius from the neck's own outline swelling to the body's and tapering to the tail tip. The body gets a second
# material with its own tiling texture painted here: overlapping keeled scales (belly scutes underneath), the back's
# pattern (saddles, bands, blotches, stripes or plain), a speckle; its colours match the head's neck unless given. --skin rings
# paints a leech's or worm's annuli instead of scales (glossy, no keels or lichen). Scales stay square
# however thin the body gets (the texture runs along the body by distance over its girth).
#   blender -b -P serpent_build.py -- <head.glb> <out.glb> [--head +x] [--keep 0.6] [--length 22] [--grow 1.15]
#       [--taper 0.72] [--back "#4A3A2A"] [--belly "#CFC4A0"] [--mark "#4E6B2A"] [--marks 2] [--pattern saddles]
#       [--speck "#9A9A8A"] [--scales 30] [--skin scales|rings] [--seed 3]
#   --keep: the share of the head model's length kept, from the snout back (the rest, the neck stub, is cut).
#   --length: the whole creature's length over its thickness (Rootcoil 12 m by 50 cm: 24).
#   --pattern saddles|bands|blotches|stripes|plain; --marks: how many marks per stretch of the body as long as its girth x 3.
# Then: rig_special.py <out.glb> <rig.fbx> --body worm --head +x
import bpy, bmesh, sys, math
import numpy as np
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index("--") + 1:]
src, out = argv[0], argv[1]


def opt(name, default):
    return argv[argv.index(name) + 1] if name in argv else default


HEAD_DIR = opt("--head", "+x")
KEEP = float(opt("--keep", 0.6))
LENGTH = float(opt("--length", 22))
GROW = float(opt("--grow", 1.15))
TAPER = float(opt("--taper", 0.72))
PATTERN = opt("--pattern", "saddles")
SKIN = opt("--skin", "scales")
MARKS = float(opt("--marks", 2))
NCOL = int(opt("--scales", 30))
rng = np.random.default_rng(int(opt("--seed", 3)))


def hexc(s):
    s = s.lstrip("#")
    return np.array([int(s[i:i + 2], 16) / 255.0 for i in (0, 2, 4)], np.float32) ** 2.2  # sRGB -> linear


def smooth(a, b, x):
    u = np.clip((x - a) / (b - a), 0, 1)
    return u * u * (3 - 2 * u)


bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
meshes = [o for o in bpy.data.objects if o.type == "MESH"]
for o in bpy.data.objects:
    o.select_set(o in meshes)
bpy.context.view_layer.objects.active = meshes[0]
if len(meshes) > 1:
    bpy.ops.object.join()
body = bpy.context.view_layer.objects.active
bpy.ops.object.parent_clear(type="CLEAR_KEEP_TRANSFORM")
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
yaw = {"+x": 0, "-x": math.pi, "+y": -math.pi / 2, "-y": math.pi / 2}[HEAD_DIR]
body.data.transform(Matrix.Rotation(yaw, 4, "Z"))
v = np.array([p.co[:] for p in body.data.vertices])
lo, hi = v.min(0), v.max(0)
body.data.transform(Matrix.Translation(Vector((0.0, -(lo[1] + hi[1]) / 2, -lo[2]))))
img = next(i for i in bpy.data.images if i.size[0] > 0)
W, H = img.size
tex = np.array(img.pixels[:], dtype=np.float32).reshape(H, W, 4)

bm = bmesh.new()
bm.from_mesh(body.data)
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
bm.verts.ensure_lookup_table()
uvl = bm.loops.layers.uv.active
xs = np.array([q.co.x for q in bm.verts])
X_CUT = float(xs.max() - KEEP * (xs.max() - xs.min()))

# the neck's colour: the texture under the head's faces just ahead of the cut (the skin the body grows out of)
samples = []
for f in bm.faces:
    if X_CUT < f.calc_center_median().x < X_CUT + 0.12 * (xs.max() - X_CUT):
        for lp in f.loops:
            uu, vv = lp[uvl].uv
            samples.append(tex[min(H - 1, int(vv * H)), min(W - 1, int(uu * W)), :3])
NECK = np.median(np.array(samples), 0) if samples else np.array([0.2, 0.17, 0.12], np.float32)
print(f"SB neck colour (linear) {NECK.round(3)} from {len(samples)} samples")

# ---- the cut: the neck stub goes, and every scrap but the head itself
bmesh.ops.delete(bm, geom=[q for q in bm.verts if q.co.x < X_CUT], context="VERTS")
bm.verts.ensure_lookup_table()
seen, islands = set(), []
for q in bm.verts:
    if q.index in seen:
        continue
    stack, isl = [q], []
    seen.add(q.index)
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
drop = [q for isl in islands[1:] for q in isl]
bmesh.ops.delete(bm, geom=drop, context="VERTS")
print(f"SB cut at x {X_CUT:.3f}: head {len(islands[0])} verts, {len(drop)} scrap verts dropped")

# ---- the neck's hole: the boundary loop nearest the cut
nbr = {}
for e in bm.edges:
    if e.is_boundary:
        a_, b_ = e.verts
        nbr.setdefault(a_, []).append(b_)
        nbr.setdefault(b_, []).append(a_)
loops, done = [], set()
for v0 in nbr:
    if v0 in done:
        continue
    loop, prev, cur = [v0], None, v0
    done.add(v0)
    while True:
        nxt = [w for w in nbr[cur] if w is not prev and w not in done]
        if not nxt:
            break
        prev, cur = cur, nxt[0]
        loop.append(cur)
        done.add(cur)
    loops.append(loop)
hole = max(loops, key=lambda L: sum(1 for q in L if q.co.x < X_CUT + 0.02 * (xs.max() - xs.min())))
hv = np.array([q.co[:] for q in hole])
y3, y97 = np.percentile(hv[:, 1], [3, 97])
z3, z97 = np.percentile(hv[:, 2], [3, 97])
yc, zc = float(y3 + y97) / 2, float(z3 + z97) / 2
r0 = float(max(y97 - y3, z97 - z3)) / 2
c0 = np.array([X_CUT, yc, zc])
T0V, U0 = np.array([-1.0, 0.0, 0.0]), np.array([0.0, 0.0, 1.0])
S0 = np.cross(T0V, U0)
RMAX = GROW * r0
head_len = float(xs.max() - X_CUT)
LB = max(4 * RMAX, LENGTH * 2 * RMAX - head_len)
print(f"SB neck: {len(hole)} edge verts, middle y {yc:.3f} z {zc:.3f}, radius {r0:.3f}; body {LB:.2f} long "
      f"(head {head_len:.2f}), widest {RMAX:.3f}")


def radius(t):
    grow = r0 + (RMAX - r0) * float(smooth(0, 0.12 * LB, t))
    u = min(1.0, max(0.0, (t - TAPER * LB) / ((1 - TAPER) * LB)))
    return grow * max(0.04, (1 - u) ** 0.9)


SETTLE = min(0.25 * LB, 6 * RMAX)


def centre(t):
    lie = 0.88 * radius(t)  # the belly flattened (0.86 of the radius under the middle): resting on the ground
    return np.array([X_CUT - t, yc, zc + (lie - zc) * float(smooth(0, SETTLE, t))])


def frame(t):
    p = centre(t)
    T = centre(t + 1e-3) - centre(max(0.0, t - 1e-3))
    T /= np.linalg.norm(T)
    U = np.array([0, 0, 1.0]) - T[2] * T
    U /= np.linalg.norm(U)
    return p, T, U, np.cross(T, U)


def ang(q):
    rel = q - c0
    return math.atan2(float(rel @ S0), float(rel @ U0)) % (2 * math.pi)


# the texture runs along the body by distance over its girth, so its scales stay square as it tapers
NROW = NCOL // 2  # rows per tile: the tile is half as long as the body is round
tg = np.linspace(0, LB, 4000)
dvdt = NCOL / (NROW * 2 * math.pi * np.array([radius(t) for t in tg]))
vg = np.concatenate([[0], np.cumsum((dvdt[1:] + dvdt[:-1]) / 2 * np.diff(tg))])


def vat(t):
    return float(np.interp(t, tg, vg))


def uat(th):
    return (th + math.pi) % (2 * math.pi) / (2 * math.pi)  # the seam under the belly (th = pi)


mat = bpy.data.materials.new("Body")
mat.use_nodes = True
body.data.materials.append(mat)
BODY_MAT = len(body.data.materials) - 1


def finish(f, info, axis):
    f.smooth = True
    f.material_index = BODY_MAT
    f.normal_update()
    if f.normal.dot(f.calc_center_median() - Vector(axis)) < 0:
        f.normal_flip()
    uvs = [[uat(th), vat(t)] for th, t in (info[lp.vert] for lp in f.loops)]
    us = [u for u, _ in uvs]
    if max(us) - min(us) > 0.5:
        for uv in uvs:
            if uv[0] < 0.5:
                uv[0] += 1.0
    for lp, uv in zip(f.loops, uvs):
        lp[uvl].uv = uv


NC = 32
hang = np.array([ang(q) for q in hv])
outline = []
for j in range(NC):
    th = 2 * math.pi * j / NC
    dth = np.abs((hang - th + math.pi) % (2 * math.pi) - math.pi)
    near = dth < 2 * math.pi / NC
    outline.append(np.mean(hv[near] - c0, 0) if near.any() else None)
for j in range(NC):
    if outline[j] is None:
        a_ = next(outline[(j - k) % NC] for k in range(1, NC) if outline[(j - k) % NC] is not None)
        b_ = next(outline[(j + k) % NC] for k in range(1, NC) if outline[(j + k) % NC] is not None)
        outline[j] = (a_ + b_) / 2
outline = np.array(outline)
outline = (np.roll(outline, 1, 0) + 2 * outline + np.roll(outline, -1, 0)) / 4

TB = 3 * r0  # over this much of the body it goes from the neck's own outline to round
ring_t, t = [0.01 * r0], 0.01 * r0
while t < LB * 0.995:
    t += max(0.004, 0.45 * radius(t))
    ring_t.append(min(t, LB * 0.995))
rings = []
for t in ring_t:
    p, T, U, S = frame(t)
    rr = radius(t)
    w = float(smooth(0, TB, t))
    ring = []
    for j in range(NC):
        th = 2 * math.pi * j / NC
        c, s = math.cos(th), math.sin(th)
        off = (U * c * (0.86 if c < 0 else 1.0) + S * s) * rr
        ring.append(bm.verts.new(Vector(p + outline[j] * (1 - w) + off * w)))
    rings.append((t, ring))
tip_p, tip_T, _, _ = frame(LB)
tip = bm.verts.new(Vector(tip_p + tip_T * 0.2 * radius(LB * 0.99)))
for (ta, ra), (tb, rb) in zip(rings, rings[1:]):
    axis = frame((ta + tb) / 2)[0]
    for j in range(NC):
        j2 = (j + 1) % NC
        th1, th2 = 2 * math.pi * j / NC, 2 * math.pi * j2 / NC
        f = bm.faces.new([ra[j], rb[j], rb[j2], ra[j2]])
        finish(f, {ra[j]: (th1, ta), rb[j]: (th1, tb), rb[j2]: (th2, tb), ra[j2]: (th2, ta)}, axis)
tl, rl = rings[-1]
for j in range(NC):
    j2 = (j + 1) % NC
    f = bm.faces.new([rl[j], tip, rl[j2]])
    finish(f, {rl[j]: (2 * math.pi * j / NC, tl), tip: (2 * math.pi * (j + 0.5) / NC, LB), rl[j2]: (2 * math.pi * j2 / NC, tl)},
           frame(LB * 0.98)[0])
# the neck's edge zipped to the first ring, by angle round the neck
t1, r1 = rings[0]
ev = sorted(hole, key=lambda q: ang(np.array(q.co[:])))
ea = [ang(np.array(q.co[:])) for q in ev]
ne = len(ev)
i = j = zips = 0
while i < ne or j < NC:
    ai = ea[i % ne] + 2 * math.pi * (i // ne)
    ai_next = ea[(i + 1) % ne] + 2 * math.pi * ((i + 1) // ne)
    aj, aj_next = 2 * math.pi * j / NC, 2 * math.pi * (j + 1) / NC
    if j >= NC or (i < ne and (ai + ai_next) / 2 < (aj + aj_next) / 2):
        vs = [ev[i % ne], ev[(i + 1) % ne], r1[j % NC]]
        info = {vs[0]: (ea[i % ne], 0.0), vs[1]: (ea[(i + 1) % ne], 0.0), vs[2]: (2 * math.pi * j / NC, t1)}
        i += 1
    else:
        vs = [ev[i % ne], r1[(j + 1) % NC], r1[j % NC]]
        info = {vs[0]: (ea[i % ne], 0.0), vs[1]: (2 * math.pi * (j + 1) / NC, t1), vs[2]: (2 * math.pi * j / NC, t1)}
        j += 1
    if len(set(vs)) < 3:
        continue
    try:
        f = bm.faces.new(vs)
    except ValueError:
        continue
    finish(f, info, c0 + T0V * 0.01 * r0)
    zips += 1
print(f"SB body: {len(rings)} rings of {NC}, {zips} faces zipped to the neck")

# ---- the body's texture (tiling): u round the body (belly seam at 0/1, the spine at 0.5), v along it
TS = 1024
BACK = hexc(opt("--back", "")) if "--back" in argv else NECK
BELLY = hexc(opt("--belly", "#CFC4A0"))
MARK = hexc(opt("--mark", "#4E6B2A"))
SPECK = hexc(opt("--speck", "#9A9A8A"))
uu = (np.arange(TS) + 0.5) / TS
U2, V2 = np.meshgrid(uu, uu)
th = U2 * 2 * np.pi - np.pi  # 0 at the spine, +-pi at the belly
up = np.cos(th)
# overlapping scales in staggered rows; their free edge toward the tail (v up)
row = np.floor(V2 * NROW)
cx = U2 * NCOL + (row % 2) * 0.5
col = np.floor(cx)
fx, fy = cx - col, V2 * NROW - row
d = np.abs(fx - 0.5) * 2 + np.abs(fy - 0.55) * 1.6
cell = (col.astype(int) % NCOL) * 131 + (row.astype(int) % NROW) * 7919
hrand = np.sin(cell * 12.9898) * 43758.5453
hrand = hrand - np.floor(hrand)
# low-frequency mottling (whole numbers of waves per tile, so it still tiles)
mott = (np.sin(2 * np.pi * (2 * U2 + 3 * V2) + 1.1) + np.sin(2 * np.pi * (3 * U2 - 2 * V2) + 2.3) + np.sin(2 * np.pi * (5 * U2 + V2) + 0.4)) / 3
shade = 1.0 - 0.5 * smooth(0.7, 1.0, d) + 0.10 * (fy - 0.5) + 0.22 * (hrand - 0.5) + 0.12 * mott
keel = smooth(0.07, 0.02, np.abs(fx - 0.5)) * smooth(0.15, 0.35, fy) * smooth(0.95, 0.7, fy)
shade += 0.14 * keel
# the back's pattern, decided per scale (so its edges follow the scales, as a real snake's do)
ccx = (col + 0.5 - (row % 2) * 0.5) / NCOL
cth = ccx * 2 * np.pi - np.pi
cv = (row + 0.5) / NROW
wig = 0.10 * np.sin(cth * 3 + 1.3) + 0.06 * np.sin(cth * 5 - 0.4)
if PATTERN == "saddles":
    # each saddle a patch over the spine, ragged, wider at the top than down the flanks, some broken in two
    vs_ = (cv * MARKS + 0.5 * wig) % 1.0
    k = np.floor(cv * MARKS + 0.5 * wig)
    reach = 0.15 + 0.35 * (np.sin(k * 2.7) * 0.5 + 0.5)
    mark = smooth(0.2, 0.1, np.abs(vs_ - 0.5) + 0.06 * np.sin(cth * 7 + k)) * smooth(-reach, -reach + 0.3, np.cos(cth))
elif PATTERN == "bands":
    vs_ = (cv * MARKS + 0.3 * wig) % 1.0
    mark = smooth(0.30, 0.18, np.abs(vs_ - 0.5)) * smooth(-0.9, -0.6, np.cos(cth))
elif PATTERN == "blotches":
    vs_ = (cv * MARKS * 2 + 0.25 * np.floor((cth + np.pi) / (np.pi / 3))) % 1.0
    mark = smooth(0.3, 0.18, np.abs(vs_ - 0.5)) * smooth(0.25, 0.4, np.abs(np.sin(cth * 1.5)))
elif PATTERN == "stripes":
    # a leech's paired stripes down its length: a bold pair either side of the spine, a fainter pair low on the flanks,
    # beaded where they cross each ring (or scale row)
    a = np.abs(th)
    bead = 0.75 + 0.25 * np.cos(2 * np.pi * V2 * NROW)
    mark = (smooth(0.11, 0.06, np.abs(a - 0.42)) + 0.6 * smooth(0.08, 0.04, np.abs(a - 1.2))) * bead
else:
    mark = np.zeros_like(cv)
if SKIN == "rings":
    # annuli, not scales: a soft groove between rings, each ring a little different, no keel, no lichen
    fr = (V2 * NROW) % 1.0
    ring_k = np.floor(V2 * NROW)
    rr_ = np.sin(ring_k * 91.7) * 4375.85
    rr_ = rr_ - np.floor(rr_)
    shade = 1.0 - 0.38 * smooth(0.78, 1.0, fr) - 0.3 * smooth(0.18, 0.0, fr) + 0.08 * (rr_ - 0.5) + 0.1 * mott
    d = np.ones_like(d)  # no scale centres: the lichen fleck below never lands
base = BELLY + (BACK - BELLY) * smooth(-0.75, -0.35, up)[..., None]
col_ = base + (MARK - base) * (0.85 * mark)[..., None]
hr2 = np.sin(cell * 78.233) * 12543.31
hr2 = hr2 - np.floor(hr2)
speck = (hr2 > 0.9) & (d < 0.42) & (up > -0.4)  # a lichen fleck on one scale in ten
col_[speck] = col_[speck] * 0.6 + SPECK * 0.4
# belly scutes: wide plates across, two rows of them to a row of scales
belly = smooth(-0.62, -0.8, up)
by = (V2 * NROW * 0.5) % 1.0
scute = 1.0 - 0.3 * smooth(0.82, 1.0, by) + 0.06 * (by - 0.5)
if SKIN == "rings":
    scute = shade  # a leech's sole is ringed like its back
s = shade * (1 - belly) + scute * belly
col_ = np.clip(col_ * s[..., None], 0, 1)
pix = np.ones((TS, TS, 4), np.float32)
pix[..., :3] = col_ ** (1 / 2.2)  # back to sRGB for the image
body_img = bpy.data.images.new("Body", TS, TS, alpha=True)
body_img.colorspace_settings.name = "sRGB"
body_img.pixels[:] = pix.ravel()
body_img.filepath_raw = out.replace(".glb", "_Body.png")
body_img.file_format = "PNG"
body_img.save()
body_img.pack()
nt = mat.node_tree
bsdf = next(n for n in nt.nodes if n.type == "BSDF_PRINCIPLED")
tn = nt.nodes.new("ShaderNodeTexImage")
tn.image = body_img
nt.links.new(tn.outputs["Color"], bsdf.inputs["Base Color"])
bsdf.inputs["Roughness"].default_value = 0.3 if SKIN == "rings" else 0.55  # a leech glistens

bm.normal_update()
bm.to_mesh(body.data)
bm.free()
co = np.array([q.co[:] for q in body.data.vertices])
print(f"SB model: x {co[:, 0].min():.2f}..{co[:, 0].max():.2f}, z {co[:, 2].min():.3f}..{co[:, 2].max():.3f}, "
      f"{len(body.data.vertices)} verts, {len(body.data.polygons)} faces, materials {[m.name for m in body.data.materials]}")
bpy.ops.export_scene.gltf(filepath=out, export_format="GLB", export_animations=False, export_skins=False)
print("SB written", out)
