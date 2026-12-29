"""Clouds with a real shape: heaps of billows on billows, as the front of a dust storm or a cloud bank has them. Blender (openvdb):
  blender -b -P Tools/art/billows.py -- <folder> [preview.png] [only=haboob|sky]
writes <folder>/<name>.p .n .u .t (raw arrays) that make_billows.py builds the meshes from:
  haboob_A..C   the Desert's Haboob Wall; cloudbank  the Sky's Undercloud (1.3 km across, 130 m deep, the Kitefield's gap
  open in it).
A dust piece is 520 m along X, about 300 m tall and 170 m through, its steep front toward -Y; pieces overlap along the Wall.
UV0 = (how open the place is: 0 in a crease .. 1 on a billow, height 0..1), UV1 = (its billow's own number, 0)."""
import sys, os
import numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "tailor"))
import field as FD
a = sys.argv[sys.argv.index("--") + 1:]; only = ([v[5:] for v in a if v.startswith("only=")] or [""])[0]; a = [v for v in a if not v.startswith("only=")]; OUT = a[0]; os.makedirs(OUT, exist_ok=True)
VX, H, L = 2.0, 290.0, 520.0


class Heap:
    """A grid that billows are heaped up in."""
    def __init__(s, lo, hi, vox, squash=1.06):
        s.lo, s.vx, s.sq = np.array(lo, float), vox, squash; s.n = np.ceil((np.array(hi) - s.lo) / vox).astype(int); s.A = np.full(tuple(s.n), 60.0, np.float32)

    def stamp(s, c, rad):
        i0 = np.maximum(((c - rad - 8 - s.lo) / s.vx).astype(int), 0); i1 = np.minimum(((c + rad + 8 - s.lo) / s.vx).astype(int) + 1, s.n)
        if (i1 <= i0).any():
            return
        g = [s.lo[k] + s.vx * np.arange(i0[k], i1[k]) - c[k] for k in range(3)]; d = np.sqrt(g[0][:, None, None] ** 2 + g[1][None, :, None] ** 2 + (g[2][None, None, :] * s.sq) ** 2) - rad; q = s.A[i0[0]:i1[0], i0[1]:i1[1], i0[2]:i1[2]]; k = 0.10 * rad; h = np.clip(0.5 + 0.5 * (d - q) / k, 0, 1); q[...] = d * (1 - h) + q * h - k * h * (1 - h)

    def eddies(s, r, L):
        X, Y, Z = np.meshgrid(*[s.lo[k] + s.vx * np.arange(s.n[k]) for k in range(3)], indexing="ij", sparse=True)
        for w, m in L:
            q = r.uniform(0, 6.28, 6); s.A += (m * (1 - 2 * np.abs(np.sin(X / w + 1.3 * np.sin(Z / w * 0.8 + q[0]) + q[1]) * np.sin(Y / w + 1.2 * np.sin(X / w * 0.7 + q[2]) + q[3]) * np.sin(Z / w * 1.1 + 1.1 * np.sin(Y / w * 0.9 + q[4]) + q[5])) ** 0.7)).astype(np.float32)


def bud(r, parents, per, lo_, hi_, inset, keep, of=45.0, floor=-20.0):
    out = []
    for c, R in parents:
        near = [(e, S) for e, S in parents if e is not c and ((e - c) ** 2).sum() < (R * 1.6 + S) ** 2]
        for _ in range(int(per * (R / of) ** 2)):
            d = r.normal(size=3); d /= np.linalg.norm(d); q = r.uniform(lo_, hi_) * R; p = c + d * (R - q * inset)
            if p[2] > floor and all(((p - e) ** 2).sum() > (S * keep) ** 2 for e, S in near):
                out.append((p, q))
    return out


def cloudbank():
    """The Undercloud: a wide low bank, heaped higher at its rim and in swells across it, its underside flat and ragged; the
    gap at (130, 611) m from its middle stays open all the way down."""
    r = np.random.default_rng(5); R0, gap = 650.0, np.array([130.0, 611.0]); H_ = Heap((-790, -790, -70), (790, 790, 250), 3.4); big = []; g = r.uniform(0, 6.28, 6)
    swell = lambda x, y: 0.5 + 0.5 * np.sin(x / 140 + g[0] + 0.8 * np.sin(y / 170 + g[1])) * np.sin(y / 120 + g[2] + 0.8 * np.sin(x / 190 + g[3]))
    for x in np.arange(-R0, R0 + 1, 46.0):
        for y in np.arange(-R0, R0 + 1, 46.0):
            p = np.array([x, y]) + r.normal(size=2) * 13; d = np.hypot(*p); a = np.arctan2(p[1], p[0]); edge = R0 * (0.86 + 0.09 * np.sin(3 * a + g[4]) + 0.06 * np.sin(5 * a + g[5]) + 0.04 * np.sin(11 * a + g[0]))
            if d > edge or np.hypot(*(p - gap)) < 95:
                continue
            rim = np.clip((edge - d) / 130, 0, 1); q = r.uniform(34, 62) * (0.62 + 0.38 * rim); top = 40 + 62 * swell(*p) ** 1.5 + 34 * r.random() ** 3
            big.append((np.array([p[0], p[1], top - q * 0.35]), q)); big.append((np.array([p[0], p[1], 34 - 14 * rim + r.normal() * 5]), 26 + 38 * rim))      # (wide enough low down that its floor has no holes)
            for _ in range(int(3 * (1 - rim) + r.random())):      # (its rim ragged: lumps of every size at every height, some all but torn off)
                e = r.normal(size=2) * 30; big.append((np.array([p[0] + e[0], p[1] + e[1], r.uniform(14, 88)]), r.uniform(12, 40)))
            if rim >= 1 and r.random() < 0.05:                     # (a turret climbing out of it)
                for k in range(4):
                    big.append((np.array([p[0] + r.normal() * 9, p[1] + r.normal() * 9, top + 22 * k]), 46 - 7.5 * k))
    mid = bud(r, big, 40, 0.28, 0.50, 0.58, 0.88, floor=8.0); small = bud(r, mid, 60, 0.28, 0.52, 0.56, 0.88, of=20.0, floor=8.0)
    for c, q in big + mid + small:
        H_.stamp(c, q)
    H_.eddies(r, ((80.0, 9.0), (34.0, 5.0), (17.0, 3.2), (9.5, 1.8)))
    # its base where the air is cold enough for cloud: level, only a little ragged
    X, Y, Z = np.meshgrid(*[H_.lo[k] + H_.vx * np.arange(H_.n[k]) for k in range(3)], indexing="ij", sparse=True); b = 33 + 5 * np.sin(X / 90 + 1.2 * np.sin(Y / 130)) * np.sin(Y / 75 + 1.1 * np.sin(X / 110)) + 2.2 * np.sin(X / 27 + 2) * np.sin(Y / 23) - Z
    h = np.clip(0.5 + 0.5 * (H_.A - b) / 22.0, 0, 1); H_.A = (H_.A * h + b * (1 - h) + 22.0 * h * (1 - h)).astype(np.float32)
    return mesh(H_, r, mid, 4.4, 0.0, 130.0, ((8.0, 0.45), (22.0, 0.35), (45.0, 0.20)))


def mesh(H_, r, mid, h, z0, deep, blur):
    F = FD.Field(H_.A, H_.lo, H_.vx); P, Q = FD.quads(F, 0.0, h); P = F.project(P, 0.0, 2); N = F.grad(P, H_.vx); f = np.zeros(len(P))
    for s, w in blur:
        b = FD.Field(H_.A, H_.lo, H_.vx).blur(s); f += w * np.clip(0.5 + b.at(P) / (s * 0.85), 0, 1)
    c = np.array([e for e, _ in mid]); from_ = np.zeros(len(P), int)
    for i in range(0, len(P), 4000):
        from_[i:i + 4000] = ((P[i:i + 4000, None] - c[None]) ** 2).sum(-1).argmin(1)
    ids = r.random(len(c))[from_]; T = np.vstack([Q[:, [0, 1, 2]], Q[:, [0, 2, 3]]]); print("[billows]", len(mid), "billows", len(P), "points", len(T), "triangles", P.min(0).round(), P.max(0).round(), "open", np.percentile(f, [5, 50, 95]).round(2)); return P, N, f, ids, T, np.clip((P[:, 2] - z0) / deep, 0, 1)


def shape(seed):
    r = np.random.default_rng(seed); lo = np.array([-L / 2 - 50, -150.0, -34.0]); n = np.ceil((np.array([L / 2 + 50, 150.0, H + 80]) - lo) / VX).astype(int); A = np.full(tuple(n), 60.0, np.float32); ph = r.uniform(0, 6.28, 6)
    top = lambda x: H * (0.80 + 0.14 * np.sin(x / 71 + ph[0]) + 0.10 * np.sin(x / 33 + ph[1])) * np.clip(1.06 - (np.abs(x) / (L / 2)) ** 5 * 0.55, 0, 1)

    def stamp(c, rad):
        i0 = np.maximum(((c - rad - 8 - lo) / VX).astype(int), 0); i1 = np.minimum(((c + rad + 8 - lo) / VX).astype(int) + 1, n)
        if (i1 <= i0).any():
            return
        g = [lo[k] + VX * np.arange(i0[k], i1[k]) - c[k] for k in range(3)]; d = np.sqrt(g[0][:, None, None] ** 2 + g[1][None, :, None] ** 2 + (g[2][None, None, :] * 1.06) ** 2) - rad; s = A[i0[0]:i1[0], i0[1]:i1[1], i0[2]:i1[2]]; k = 0.10 * rad; h = np.clip(0.5 + 0.5 * (d - s) / k, 0, 1); s[...] = d * (1 - h) + s * h - k * h * (1 - h)
    big = []
    for x in np.arange(-L / 2 + 30, L / 2 - 20, 27):
        t = top(x)
        for v in np.arange(0.0, 1.01, 0.17):
            R = r.uniform(34, 58) * (1.12 - 0.42 * v); z = min(v * t, t - R * 0.75); lean = -34 * np.sin(np.clip(v * 1.5, 0, 1) * np.pi) + 44 * v ** 2      # (its nose low in front, its top drawn back)
            big += [(np.array([x + r.normal() * 11, -30 + lean + r.normal() * 9, z + r.normal() * 8]), R), (np.array([x + r.normal() * 13, 26 + 14 * (1 - v) + r.normal() * 10, z * 0.93 + r.normal() * 8]), R)]

    def bud(parents, per, lo_, hi_, inset, keep):
        out = []
        for c, R in parents:
            for _ in range(int(per * (R / 45) ** 2)):
                d = r.normal(size=3); d /= np.linalg.norm(d); q = r.uniform(lo_, hi_) * R; p = c + d * (R - q * inset)
                if p[2] < -20:
                    continue
                if all(((p - e) ** 2).sum() > (S * keep) ** 2 for e, S in parents if e is not c):
                    out.append((p, q))
        return out
    mid = bud(big, 52, 0.30, 0.52, 0.66, 0.86); small = bud(mid, 190, 0.24, 0.50, 0.62, 0.88)
    for c, R in big + mid + small:
        stamp(c, R)
    # (worked over by eddies, so no billow stays a ball)
    X, Y, Z = np.meshgrid(*[lo[k] + VX * np.arange(n[k]) for k in range(3)], indexing="ij", sparse=True)
    for w, m in ((46.0, 5.0), (21.0, 2.6), (10.0, 1.3)):
        q = r.uniform(0, 6.28, 6); A += (m * (1 - 2 * np.abs(np.sin(X / w + 1.3 * np.sin(Z / w * 0.8 + q[0]) + q[1]) * np.sin(Y / w + 1.2 * np.sin(X / w * 0.7 + q[2]) + q[3]) * np.sin(Z / w * 1.1 + 1.1 * np.sin(Y / w * 0.9 + q[4]) + q[5])) ** 0.7)).astype(np.float32)
    F = FD.Field(A, lo, VX); P, Q = FD.quads(F, 0.0, 2.6); P = F.project(P, 0.0, 2); N = F.grad(P, 2.0); f = np.zeros(len(P))
    for s, w in ((5.0, 0.45), (14.0, 0.35), (30.0, 0.20)):
        b = FD.Field(A, lo, VX).blur(s); d = b.at(P); f += w * np.clip(0.5 + d / (s * 0.85), 0, 1)
    c = np.array([e for e, _ in mid]); from_ = np.zeros(len(P), int)
    for i in range(0, len(P), 4000):
        from_[i:i + 4000] = ((P[i:i + 4000, None] - c[None]) ** 2).sum(-1).argmin(1)
    ids = r.random(len(c))[from_]; T = np.vstack([Q[:, [0, 1, 2]], Q[:, [0, 2, 3]]]); print("[haboob]", seed, len(big), len(mid), len(small), "billows", len(P), "points", len(T), "triangles", P.min(0).round(), P.max(0).round(), "open", np.percentile(f, [5, 50, 95]).round(2)); return P, N, f, ids, T


made = {}
JOBS = [("haboob_" + k, lambda s=s: shape(s)) for k, s in (("A", 11), ("B", 23), ("C", 37))] * (only != "sky") + [("cloudbank", cloudbank)] * (only != "haboob")
for k, job in JOBS:
    P, N, f, ids, T, *up = job(); made[k] = (P, N, f, ids, T); b = os.path.join(OUT, k); up = up[0] if up else np.clip(P[:, 2] / H, 0, 1)
    P.astype("<f4").tofile(b + ".p"); N.astype("<f4").tofile(b + ".n"); np.stack([f, up, ids], 1).astype("<f4").tofile(b + ".u"); T.astype("<i4").tofile(b + ".t")
if len(a) > 1:
    import bpy
    bpy.ops.wm.read_factory_settings(use_empty=True); sc = bpy.context.scene
    for k, (P, N, f, ids, T) in made.items():
        me = bpy.data.meshes.new(k); me.from_pydata((P / 100).tolist(), [], T.tolist()); me.polygons.foreach_set("use_smooth", np.ones(len(T), bool)); c = me.color_attributes.new("o", "FLOAT_COLOR", "POINT"); g = 0.25 + 0.75 * f; c.data.foreach_set("color", np.stack([g * 0.62, g * 0.42, g * 0.25, g * 0 + 1], 1).astype(np.float32).ravel())
        m = bpy.data.materials.new("m"); m.use_nodes = True; at = m.node_tree.nodes.new("ShaderNodeAttribute"); at.attribute_name = "o"; m.node_tree.links.new(at.outputs[0], m.node_tree.nodes["Principled BSDF"].inputs[0]); m.node_tree.nodes["Principled BSDF"].inputs["Roughness"].default_value = 1; me.materials.append(m); ob = bpy.data.objects.new(k, me); ob.location = {"A": (-3.9, 0, 0), "B": (0, 0, 0), "C": (3.9, 0, 0), "k": (0, 0, 0), "s": (-7.5, -4.5, 5.0)}[k[-1]]; sc.collection.objects.link(ob)
    s = bpy.data.lights.new("s", "SUN"); s.energy = 4; s.angle = 0.02; so = bpy.data.objects.new("s", s); so.rotation_euler = (0.95, 0.15, -0.7); sc.collection.objects.link(so); w = bpy.data.worlds.new("w"); w.use_nodes = True; w.node_tree.nodes["Background"].inputs[0].default_value = (0.35, 0.5, 0.75, 1); w.node_tree.nodes["Background"].inputs[1].default_value = 0.7; sc.world = w
    cam = bpy.data.cameras.new("c"); cam.lens = 40; co = bpy.data.objects.new("c", cam); co.location, co.rotation_euler = ((-3, -14, 1.2), (1.55, 0, -0.2)) if only != "sky" else ((-4, -19, 4.6), (1.40, 0, -0.18)); sc.collection.objects.link(co); sc.camera = co; sc.render.engine = "BLENDER_EEVEE" if "BLENDER_EEVEE" in [e.identifier for e in type(sc.render).bl_rna.properties["engine"].enum_items] else "CYCLES"; sc.render.resolution_x, sc.render.resolution_y = 1500, 700; sc.render.filepath = a[1]; bpy.ops.render.render(write_still=True)
