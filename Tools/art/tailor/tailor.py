"""Finish an outfit: lay its cloth out flat (the pattern), give every point its bones, shade its folds, write it for the
game (UWRTailorTools::BuildPiece) with the masks that hide the skin under it, and photograph it.
  blender -b -P tailor.py -- <set,set,...|all> <M,F> [shots] [nowrite]
"""
import copy, json, os, pickle, sys, struct, time, importlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import bpy
from mathutils.bvhtree import BVHTree
from mathutils import Vector
import body as B, field as FD, fit, fabrics
from cloth import *

SLOTS = ("Head", "Chest", "Hands", "Legs")
OUT = B.WORK + "/out"
TILE = 10.0      # one texture unit is 10 cm of cloth; each material's Tile makes it its own repeat


def to_blender(s, name="w"):
    me = bpy.data.meshes.new(name); q = s.F[:, 2] != s.F[:, 3]
    n = np.where(q, 4, 3); st = np.r_[0, np.cumsum(n)[:-1]]; keep = np.ones_like(s.F, bool); keep[~q, 3] = False
    me.vertices.add(len(s.P)); me.vertices.foreach_set("co", s.P.ravel())
    li = s.F[keep]; me.loops.add(len(li)); me.loops.foreach_set("vertex_index", li.astype(np.int32))
    me.polygons.add(len(s.F)); me.polygons.foreach_set("loop_start", st.astype(np.int32)); me.polygons.foreach_set("loop_total", n.astype(np.int32))
    me.update(calc_edges=True)
    return me, keep


def pattern(s, label, grain, cut=None):
    """Lay a shell out flat: its panels are the faces with one label, sewn where labels meet (and where cut says so)."""
    me, keep = to_blender(s); ob = bpy.data.objects.new("w", me); bpy.context.scene.collection.objects.link(ob)
    n = me.loops.__len__(); fl = np.empty(n, np.int32)
    ls = np.empty(len(me.polygons), np.int32); lt = np.empty(len(me.polygons), np.int32); me.polygons.foreach_get("loop_start", ls); me.polygons.foreach_get("loop_total", lt)
    fl = np.repeat(np.arange(len(me.polygons)), lt); le = np.empty(n, np.int32); me.loops.foreach_get("edge_index", le)
    o = np.argsort(le, kind="stable"); le, fl2 = le[o], fl[o]; same = np.where(le[1:] == le[:-1])[0]
    seam = np.zeros(len(me.edges), bool); a, b = fl2[same], fl2[same + 1]; hit = label[a] != label[b]
    if cut is not None:
        hit |= np.abs(cut[a] - cut[b]) > 180
    seam[le[same[hit]]] = True; me.edges.foreach_set("use_seam", seam)
    me.uv_layers.new(name="uv")
    for x in bpy.context.selected_objects:
        x.select_set(False)
    ob.select_set(True); bpy.context.view_layer.objects.active = ob
    bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.unwrap(method="MINIMUM_STRETCH", fill_holes=False, correct_aspect=False, margin=0.0, iterations=12)
    bpy.ops.object.mode_set(mode="OBJECT")
    uv = np.empty(n * 2); me.uv_layers[0].data.foreach_get("uv", uv); uv = uv.reshape(-1, 2)
    U = np.zeros((len(s.F), 4, 2)); U[keep] = uv; t = ~keep[:, 3]; U[t, 3] = U[t, 2]
    # each sewn-out panel: true size, its grain up
    from collections import defaultdict
    par = np.arange(len(s.F))

    def find(i):
        while par[i] != i:
            par[i] = par[par[i]]; i = par[i]
        return i
    for i, j in zip(a[~hit], b[~hit]):
        par[find(i)] = find(j)
    root = np.array([find(i) for i in range(len(s.F))]); P = s.P[s.F]; G = grain[s.F]
    e1, e2 = P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]; A3 = np.linalg.norm(np.cross(e1, e2), axis=1)
    d1, d2 = U[:, 1] - U[:, 0], U[:, 2] - U[:, 0]; det = d1[:, 0] * d2[:, 1] - d1[:, 1] * d2[:, 0]
    g1, g2 = G[:, 1] - G[:, 0], G[:, 2] - G[:, 0]; dd = np.where(np.abs(det) < 1e-14, 1e9, det)
    gu = (g1 * d2[:, 1] - g2 * d1[:, 1]) / dd; gv = (g2 * d1[:, 0] - g1 * d2[:, 0]) / dd
    for r in np.unique(root):
        m = root == r; k = np.sqrt(A3[m].sum() / max(np.abs(det[m]).sum(), 1e-12)); x, y = (gu[m] * A3[m]).sum(), (gv[m] * A3[m]).sum()
        if det[m].sum() < 0:
            U[m, :, 0] *= -1; x = -x
        l = np.hypot(x, y) or 1; c, sn = y / l, x / l      # the grain (points where the scalar rises) to +V
        q = U[m] - U[m].mean((0, 1)); U[m] = np.stack([q[..., 0] * c - q[..., 1] * sn, q[..., 0] * sn + q[..., 1] * c], -1) * k
    bpy.data.objects.remove(ob); bpy.data.meshes.remove(me)
    s.UV = U
    return s


COVER = 2.6      # cm


def covered(P, N, hem):
    """Points under a skirt drawn in toward their leg (what M_WR_Tailor does with CoverZ, CoverTop, CoverLeg, CoverCrotch)."""
    z = P[:, 2] * 100; lo, top, leg, crotch = hem; m = smooth_step(lo, lo + 8, z) * smooth_step(top, top - 6, z)
    x = np.sign(P[:, 0]) * leg / 100 * smooth_step(crotch + 6, crotch - 4, z); R = np.stack([P[:, 0] - x, P[:, 1], 0 * x], 1); R = R / np.maximum(np.linalg.norm(R, axis=1), 1e-5)[:, None]
    return P - N * ((N * R).sum(1) * m * COVER / 100)[:, None]


class Outfit:
    def __init__(o, name, fitt):
        o.name, o.fit = name, fitt; o.slots = {k: [] for k in SLOTS}; o.hide = {}; o.t0 = time.time()

    def add(o, slot, *parts):
        for p in parts:
            for s in (p if isinstance(p, (list, tuple)) else [p]):
                if s is not None and len(s.F):
                    if hasattr(s, "shape") and not getattr(s, "own", False) and (s.normals() * o.fit.raw.grad(s.P)).sum() < 0:      # (a sheet faces away from the body)
                        s.flip()
                    o.slots[slot].append(s)
        return parts[0]

    # ---- the panels of the common shells
    def trunk_pattern(o, s, sleeves=True):
        """Front, back, and each sleeve cut open underneath."""
        f = o.fit; c = s.P[s.F].mean(1); arm = f.arm_side(c, 0.005) < 0; lab = np.where(s.normals()[s.F].mean(1)[:, 1] < 0, 0, 1)
        lab = np.where(o.side_front(c), 0, 1); cut = np.zeros(len(c)); g = s.P[:, 2].copy()
        for k, sg in (("l", 1), ("r", -1)):
            m = arm & (c[:, 0] * sg > 0)
            if m.any():
                t, a, _ = f.arm[k].where(c[m]); lab[m] = 2 + (sg > 0); cut[m] = (a + 90 + 180) % 360 - 180 + 0      # opens at the inner side (angle -90)
                cut[m] = (a + 270) % 360
                p = f.arm_side(s.P, 0.005) < 0; p &= s.P[:, 0] * sg > 0; g[p] = -f.arm[k].where(s.P[p])[0]
        return pattern(s, lab, g, cut)

    def side_front(o, c):
        J = o.fit.bone; y = np.interp(c[:, 2], [J["pelvis"][2], J["spine_05"][2], J["neck_01"][2] - 0.03], [0.0, J["upperarm_l"][1] - 0.01, J["upperarm_l"][1]])
        return c[:, 1] < y

    def legs_pattern(o, s):
        c = s.P[s.F].mean(1); lab = np.zeros(len(c), int); cut = np.zeros(len(c))
        for k, sg in (("l", 1), ("r", -1)):
            m = c[:, 0] * sg > 0; t, a, _ = o.fit.leg[k].where(c[m]); lab[m] = (sg > 0) * 2 + ((a > 90) | (a < -90))
        return pattern(s, lab, s.P[:, 2].copy(), cut)

    # ---- hems
    def hem(o, s, F, w=0.010, t=0.0042, mat=None, trim=0.0, which=None, step=0.015, inset=0.32, soft=2):
        """A turned edge along a shell's open ends (which: a test on each ring's middle point)."""
        N = s.normals(); out = []
        for r in s.loops():
            if which is not None and not which(s.P[r].mean(0), s.P[r]):
                continue
            L, d = even(s.P[r], step, True); q = np.linalg.norm(np.diff(np.vstack([s.P[r], s.P[r[:1]]]), axis=0), axis=1); at = np.r_[0, np.cumsum(q)]
            Nr = np.vstack([N[r], N[r[:1]]]); n = unit(np.stack([np.interp(d, at, Nr[:, c]) for c in range(3)], 1)); n = unit(soften(n, 2, True)); L = soften(L, soft, True)
            T = unit(np.roll(L, -1, 0) - np.roll(L, 1, 0)); inn = np.cross(n, T)      # toward the cloth
            c = s.P[s.F].mean(1); j = np.linalg.norm(c - L[0], axis=1).argmin(); sg = np.sign((c[j] - L[0]) @ inn[0]) or 1
            L = L + inn * sg * w * inset
            out.append(sweep(L, n, lip(w, t), True, mat or s.mat, trim=trim, wear=0.4, sharp=80, soft=2))
        return out

    # ---- to finish
    def tuck(o):
        """A hood goes down inside a standing collar, not over it: drawn in behind it, easing out again over its rim."""
        f = o.fit; hs = [s for s in o.slots["Head"] if getattr(s, "inside", False)]; cs = [s for s in o.slots["Chest"] if getattr(s, "stand", None) is not None]
        if not hs or not cs:
            return
        c = f.bone["neck_01"] + V3(0, 0.004, 0)
        for q in cs:
            G = q.stand; d = G - c; a = np.degrees(np.arctan2(d[..., 0], -d[..., 1])) % 360; r = np.hypot(d[..., 0], d[..., 1]); z = G[..., 2]; k = np.argsort(a.mean(0)); a, r, z = a.mean(0)[k], r[:, k], z[:, k]
            if z[0].mean() > z[-1].mean():
                r, z = r[::-1], z[::-1]
            for s in hs:
                e = s.P - c; b = np.degrees(np.arctan2(e[:, 0], -e[:, 1])) % 360; l = np.hypot(e[:, 0], e[:, 1]); u = np.interp(b, a, np.arange(len(a))); i = u.astype(int).clip(0, len(a) - 2); t = u - i; at = lambda M, row: M[row, i] * (1 - t) + M[row, i + 1] * t; zz = np.stack([at(z, j) for j in range(len(z))]); rr = np.stack([at(r, j) for j in range(len(r))]); lim = np.full(len(l), 9.0)
                for j in range(len(z) - 1):
                    m = (s.P[:, 2] >= zz[j]) & (s.P[:, 2] < zz[j + 1]); v = (s.P[:, 2] - zz[j]) / np.maximum(zz[j + 1] - zz[j], 1e-5); lim = np.where(m, rr[j] * (1 - v) + rr[j + 1] * v, lim)
                lim = np.where(s.P[:, 2] >= zz[-1], rr[-1] + (s.P[:, 2] - zz[-1]) * 1.1, lim); lim = np.where(s.P[:, 2] < zz[0], rr[0], lim); lim = np.where((b > a[0] - 2) & (b < a[-1] + 2), lim - 0.009, 9.0)
                g = np.minimum(l, lim); s.P = c + e * V3(1, 1, 1); s.P[:, :2] = c[:2] + e[:, :2] * (g / np.maximum(l, 1e-6))[:, None]; p = f.raw.at(s.P); low = np.maximum(0.004 - p, 0); s.P += f.soft(0.012).grad(s.P) * low[:, None]

    def cover(o):
        """How low a coat's skirt or a kilt comes that goes all the way round (cm, as the game measures the standing body).
        What the legs wear under it is drawn in, or a wide stance has the thighs come through it: under a kilt of the same
        piece for good, here; under another piece's skirt by the game (M_WR_Tailor's CoverCm, set by WRHeroLook)."""
        f = o.fit; o.hems = {}
        for k in ("Chest", "Legs"):
            sk = [s.P for s in o.slots[k] if s.keep is not None]
            if not sk:
                continue
            P = np.vstack(sk); c = f.bone["pelvis"]; a = (np.degrees(np.arctan2(P[:, 0] - c[0], P[:, 1] - c[1])) // 10).astype(int) % 36; z = np.full(36, 9.0); np.minimum.at(z, a, P[:, 2]); n = z < f.crotch + 0.03
            if n.sum() >= 28:
                o.hems[k] = (float(np.percentile(z[n], 70)) * 100 + 1.5, (f.waist - 0.055) * 100, abs(f.bone["thigh_l"][0] * 0.7 + f.bone["calf_l"][0] * 0.3) * 100, f.crotch * 100)
        if "Legs" in o.hems:
            for s in o.slots["Legs"]:
                if s.keep is None:
                    s.P = covered(s.P, s.normals(), o.hems["Legs"])

    def finish(o, slot):
        f = o.fit; ps = o.slots[slot]
        for s in ps:
            if slot == "Legs" and s.W is None and s.P[:, 2].max() < f.crotch + 0.02:      # (a strap between the knees stays on its own side)
                g = s.group if s.group is not None else np.zeros(len(s.F), int); pg = np.zeros(len(s.P), int); pg[s.F.ravel()] = np.repeat(g, 4); m = (np.bincount(pg, s.P[:, 0]) / np.maximum(np.bincount(pg), 1))[pg]; far = np.abs(m) > 0.03; s.P[:, 0] = np.where(far, np.sign(m) * np.maximum(s.P[:, 0] * np.sign(m), 0.0012), s.P[:, 0])
            if s.UV is None:
                pattern(s, np.zeros(len(s.F), int), s.P[:, 2].copy())
            if s.W is None:
                s.W = f.weights(s.P)
                if slot == "Head":
                    s.W = f.on_head(s.P, s.W, s.rigid)
                if s.keep is not None:
                    s.W = s.keep(s, s.W)
                if s.soft and not s.rigid:
                    e, _ = s.edges(); d = np.bincount(e.ravel(), minlength=len(s.P))
                    for _ in range(int(s.soft)):
                        a = np.zeros_like(s.W); np.add.at(a, e[:, 0], s.W[e[:, 1]]); np.add.at(a, e[:, 1], s.W[e[:, 0]]); s.W = 0.5 * s.W + 0.5 * a / np.maximum(d, 1)[:, None]
                if s.rigid:
                    g = s.group if s.group is not None else np.zeros(len(s.F), int); pg = np.zeros(len(s.P), int); pg[s.F.ravel()] = np.repeat(g, 4)
                    k = pg.max() + 1; M = np.zeros((k, s.W.shape[1])); np.add.at(M, pg, s.W); M /= np.maximum(np.bincount(pg, minlength=k), 1)[:, None]; s.W = M[pg]
        return ps

    def shade(o):
        """How open each point is to the sky and the room, over everything worn at once (and the body)."""
        f = o.fit; V, T = [f.b["P"], f.b["HP"]], [f.b["T"], f.b["HT"] + len(f.b["P"])]; n = sum(map(len, V))
        for k in SLOTS:
            for s in o.slots[k]:
                V.append(s.P); T.append(s.tris() + n); n += len(s.P)
        T = np.vstack(T); V = np.vstack(V); ok = (T[:, 0] != T[:, 1]) & (T[:, 1] != T[:, 2]) & (T[:, 0] != T[:, 2])
        bvh = BVHTree.FromPolygons(V.tolist(), T[ok].tolist())
        g = np.arange(18) + 0.5; ph = np.arccos(1 - g / 18); th = np.pi * (1 + 5 ** 0.5) * g; D = np.stack([np.cos(th) * np.sin(ph), np.sin(th) * np.sin(ph), np.cos(ph)], 1)
        for k in SLOTS:
            for s in o.slots[k]:
                N = s.normals(); u = unit(np.cross(N, V3(0.31, 0.83, 0.46))); w = np.cross(N, u); a = np.zeros(len(s.P))
                for d in D:
                    R = u * d[0] + w * d[1] + N * d[2]; S = s.P + N * 0.0015 + R * 0.001; R = R.tolist(); S = S.tolist()
                    for i in range(len(S)):
                        h = bvh.ray_cast(S[i], R[i], 0.16)
                        a[i] += 1 if h[0] is None else (h[3] / 0.16) ** 0.8
                s.ao = a / len(D); e, _ = s.edges(); dg = np.bincount(e.ravel(), minlength=len(s.P))
                for _ in range(2):
                    s.ao = 0.5 * s.ao + 0.5 * (np.bincount(e[:, 0], s.ao[e[:, 1]], len(s.P)) + np.bincount(e[:, 1], s.ao[e[:, 0]], len(s.P))) / np.maximum(dg, 1)

    def corners(o, s):
        if getattr(s, "nrm", None) is not None:      # (fur is lit as the coat it makes, not lock by lock)
            return s.nrm[s.F]
        me, keep = to_blender(s); me.polygons.foreach_set("use_smooth", np.ones(len(me.polygons), bool)); me.set_sharp_from_angle(angle=np.radians(s.sharp))
        n = np.empty(len(me.loops) * 3); me.corner_normals.foreach_get("vector", n); N = np.zeros((len(s.F), 4, 3)); N[keep] = n.reshape(-1, 3); bpy.data.meshes.remove(me)
        return N

    def write(o, slot, path):
        ps = o.slots[slot]; mats = []; P, W, T, M, N, U, U2, C = [], [], [], [], [], [], [], []; n = 0
        for s in ps:
            if s.mat not in mats:
                mats.append(s.mat)
            cn = o.corners(s); q = s.F[:, 2] != s.F[:, 3]
            ix = [(np.arange(len(s.F)), [0, 1, 2]), (np.where(q)[0], [0, 2, 3])]
            f = np.vstack([s.F[a][:, c] for a, c in ix]); P.append(s.P); W.append(s.W); T.append(f + n); n += len(s.P); M.append(np.full(len(f), mats.index(s.mat)))
            N.append(np.concatenate([cn[a][:, c] for a, c in ix])); U.append(np.concatenate([s.UV[a][:, c] for a, c in ix]) * TILE)
            U2.append(np.stack([s.ao[f], s.wear[f]], -1)); C.append(np.stack([s.trim[f], s.glow[f], 0 * s.trim[f], s.bob[f]], -1))
        P, W, T, M, N, U, U2, C = np.vstack(P), np.vstack(W), np.vstack(T), np.concatenate(M), np.concatenate(N), np.concatenate(U), np.concatenate(U2), np.concatenate(C)
        o.stat = f"{len(P)}v {len(T)}t"
        # Blender metres, Z up, facing -Y -> Unreal centimetres, y mirrored (its fronts run the other way, so the order stays)
        P = P * [100, -100, 100]; N = N * [1, -1, 1]; U[..., 1] = -U[..., 1]
        used = np.where(W.max(0) > 0)[0]; top = np.argsort(-W, 1)[:, :8]; wv = np.take_along_axis(W, top, 1); wv[wv < 0.01] = 0; wv /= wv.sum(1, keepdims=True)
        ren = np.zeros(W.shape[1], np.uint16); ren[used] = np.arange(len(used)); names = o.fit.names
        with open(path, "wb") as h:
            txt = lambda t: h.write(struct.pack("<i", len(t.encode())) + t.encode())
            h.write(struct.pack("<ii", 0x31545257, len(used))); [txt(names[b]) for b in used]
            h.write(struct.pack("<i", len(mats)))
            for m in mats:
                txt(m); txt(f"/Game/Wildreach/Characters/Hero/Outfits/Tailor/MI_{m}.MI_{m}")
            h.write(struct.pack("<i", len(P)) + P.astype("<f4").tobytes() + ren[top].astype("<u2").tobytes() + wv.astype("<f4").tobytes())
            h.write(struct.pack("<i", len(T)) + T.astype("<i4").tobytes() + M.astype("<i4").tobytes() + N.astype("<f4").tobytes() + U.astype("<f4").tobytes() + U2.astype("<f4").tobytes())
            c = (np.clip(C, 0, 1) * 255 + 0.5).astype(np.uint8); h.write(c[..., [2, 1, 0, 3]].tobytes())
        return len(P), len(T)

    # ---- the skin under it
    def mask(o, slot, path, size=512, inset=0.014):
        """White where the skin shows; black where opaque cloth lies over it, but for a strip at each edge."""
        ps = o.slots[slot]; f = o.fit; P, T = f.b["P"], f.b["T"]
        img = np.ones((size, size), np.float32)
        if ps:
            V, F = [], []; n = 0
            for s in ps:
                V.append(s.P); F.append(s.tris() + n); n += len(s.P)
            F = np.vstack(F); ok = (F[:, 0] != F[:, 1]) & (F[:, 1] != F[:, 2]) & (F[:, 0] != F[:, 2]); bvh = BVHTree.FromPolygons(np.vstack(V).tolist(), F[ok].tolist())
            N = np.zeros_like(P); fn = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]); [np.add.at(N, T[:, k], fn) for k in range(3)]; N = unit(N)
            sn = f.raw.grad(P); N = np.where(((N * sn).sum(1) < 0)[:, None], -N, N); far = o.reach.get(slot, 0.05) if hasattr(o, "reach") else 0.05
            cov = np.array([bvh.ray_cast(p, d, far)[0] is not None for p, d in zip((P - N * 0.003).tolist(), N.tolist())], float)
            e = np.unique(np.sort(np.vstack([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]]), 1), axis=0); L = np.linalg.norm(P[e[:, 0]] - P[e[:, 1]], axis=1)
            d = np.where(cov > 0, 9.0, 0.0)      # how far under the cloth, along the skin
            for _ in range(24):
                np.minimum.at(d, e[:, 0], d[e[:, 1]] + L); np.minimum.at(d, e[:, 1], d[e[:, 0]] + L)
            hid = d > inset
            if slot == "Legs":      # (every pair of legs covers hips, seat and thighs; between them a look outward can miss the cloth)
                own = np.array([any(q in n for q in ("thigh", "pelvis")) for n in f.names]); hid |= ((f.b["WV"] * own[f.b["WI"]]).sum(1) > 0.5) & (P[:, 2] < f.waist - 0.07) & (P[:, 2] > f.bone["calf_l"][2] + 0.03)
            ft = hid[T].all(1); uv = f.b["UV"][ft]
            k = 14; a, b = np.meshgrid(np.arange(k + 1) / k, np.arange(k + 1) / k); r = a + b <= 1.0001; a, b = a[r], b[r]
            q = uv[:, None, 0] * (1 - a - b)[None, :, None] + uv[:, None, 1] * a[None, :, None] + uv[:, None, 2] * b[None, :, None]
            x = np.clip((q[..., 0] % 1.0001) * size, 0, size - 1).astype(int); y = np.clip((1 - q[..., 1] % 1.0001) * size, 0, size - 1).astype(int); img[y, x] = 0
            o.hide[slot] = hid
        im = bpy.data.images.new("m", size, size, alpha=False); im.colorspace_settings.name = "Non-Color"; a = np.ones((size, size, 4), np.float32); a[..., :3] = img[::-1, :, None]; im.pixels.foreach_set(a.ravel())
        im.filepath_raw = path; im.file_format = "PNG"; im.save(); bpy.data.images.remove(im)
        return float((img < 0.5).mean())


# ---- pictures -------------------------------------------------------------------------------------------------------

def stage(res=(1500, 900)):
    bpy.ops.wm.read_factory_settings(use_empty=True); sc = bpy.context.scene; sc.render.engine = "CYCLES"
    try:
        p = bpy.context.preferences.addons["cycles"].preferences; p.compute_device_type = "OPTIX"; p.get_devices(); [setattr(d, "use", True) for d in p.devices]; sc.cycles.device = "GPU"
    except Exception as x:
        print("CPU render", x)
    sc.cycles.samples = 40; sc.cycles.use_denoising = True; sc.render.resolution_x, sc.render.resolution_y = res; sc.view_settings.view_transform = "AgX"
    w = bpy.data.worlds.new("w"); sc.world = w; w.use_nodes = True; w.node_tree.nodes["Background"].inputs[0].default_value = (0.55, 0.62, 0.72, 1); w.node_tree.nodes["Background"].inputs[1].default_value = 0.55
    for r, e, c in (((50, 0, 35), 3.2, (1, 0.94, 0.85)), ((70, 0, 215), 1.6, (0.8, 0.9, 1))):
        l = bpy.data.lights.new("s", "SUN"); l.energy = e; l.color = c; l.angle = 0.05; ob = bpy.data.objects.new("s", l); ob.rotation_euler = np.radians(r); sc.collection.objects.link(ob)


def material(name, trimcol=(0.45, 0.09, 0.05)):
    k = "P_" + name
    if k in bpy.data.materials:
        return bpy.data.materials[k]
    m = bpy.data.materials.new(k); m.use_nodes = True; nt = m.node_tree; nd = nt.nodes; ln = nt.links; bs = nd["Principled BSDF"]; m.use_backface_culling = False
    if name == "_skin":
        bs.inputs["Base Color"].default_value = (0.42, 0.24, 0.16, 1); bs.inputs["Roughness"].default_value = 0.5; return m
    f = fabrics.F[name]; mp = nd.new("ShaderNodeMapping"); uv = nd.new("ShaderNodeUVMap"); uv.uv_map = "uv"; ln.new(uv.outputs[0], mp.inputs[0]); s = 100 / f["cm"]; mp.inputs["Scale"].default_value = (s, s, 1)

    def tex(sfx, col):
        t = nd.new("ShaderNodeTexImage"); p = f"{B.WORK}/tex/{f['tex']}_{sfx}.png"; t.image = bpy.data.images.load(p, check_existing=True); t.image.colorspace_settings.name = "sRGB" if col else "Non-Color"; ln.new(mp.outputs[0], t.inputs[0]); return t
    bc = tex("BC", True); n = tex("N", False)
    hs = nd.new("ShaderNodeHueSaturation"); hs.inputs["Saturation"].default_value = 1 - f["desat"]; ln.new(bc.outputs[0], hs.inputs["Color"])
    mul = nd.new("ShaderNodeMixRGB"); mul.blend_type = "MULTIPLY"; mul.inputs[0].default_value = 1; mul.inputs[2].default_value = (*f["tint"], 1); ln.new(hs.outputs[0], mul.inputs[1])
    at = nd.new("ShaderNodeAttribute"); at.attribute_name = "look"; sp = nd.new("ShaderNodeSeparateColor"); ln.new(at.outputs[0], sp.inputs[0])
    tr = nd.new("ShaderNodeMixRGB"); ln.new(mul.outputs[0], tr.inputs[1]); tr.inputs[2].default_value = (*f.get("vec", {}).get("TrimColor", trimcol), 1); mm = nd.new("ShaderNodeMath"); mm.operation = "MULTIPLY"; mm.inputs[1].default_value = f["trim"]; ln.new(sp.outputs[0], mm.inputs[0]); ln.new(mm.outputs[0], tr.inputs[0])
    wr = nd.new("ShaderNodeMixRGB"); wr.blend_type = "ADD"; ln.new(tr.outputs[0], wr.inputs[1]); wr.inputs[2].default_value = (*(np.array(f["tint"]) * 0.12), 1); ln.new(sp.outputs[2], wr.inputs[0])
    ao = nd.new("ShaderNodeMixRGB"); ao.blend_type = "MULTIPLY"; ao.inputs[0].default_value = 1; ln.new(wr.outputs[0], ao.inputs[1]); rp = nd.new("ShaderNodeMapRange"); rp.inputs[3].default_value = 0.35; ln.new(sp.outputs[1], rp.inputs[0]); ln.new(rp.outputs[0], ao.inputs[2])
    ln.new(ao.outputs[0], bs.inputs["Base Color"]); bs.inputs["Roughness"].default_value = f["rough"]; bs.inputs["Metallic"].default_value = f["metal"]
    # (the game's normal maps have green pointing down)
    sg = nd.new("ShaderNodeSeparateColor"); cg = nd.new("ShaderNodeCombineColor"); iv = nd.new("ShaderNodeInvert"); ln.new(n.outputs[0], sg.inputs[0]); ln.new(sg.outputs[0], cg.inputs[0]); ln.new(sg.outputs[1], iv.inputs[1]); ln.new(iv.outputs[0], cg.inputs[1]); ln.new(sg.outputs[2], cg.inputs[2])
    nm = nd.new("ShaderNodeNormalMap"); nm.uv_map = "uv"; nm.inputs[0].default_value = f["norm"]; ln.new(cg.outputs[0], nm.inputs[1]); ln.new(nm.outputs[0], bs.inputs["Normal"])
    nits = f.get("sc", {}).get("SeamNits", 0)
    if nits:
        gm = nd.new("ShaderNodeMath"); gm.operation = "MULTIPLY"; gm.inputs[1].default_value = nits; ln.new(at.outputs["Alpha"], gm.inputs[0]); bs.inputs["Emission Color"].default_value = (*f["vec"]["SeamColor"], 1); ln.new(gm.outputs[0], bs.inputs["Emission Strength"])
    return m


POSES = dict(      # degrees: thigh, knee, upper arm (forward), elbow, head, spine; left then right
    stance=((14, 18), (-13, 16), (8, 24), (6, 30), 0, 3, 13), stand=((6, 8), (-7, 4), (4, 20), (-4, 24), 10, 0, 6), stride=((34, 22), (-24, 30), (-26, 30), (24, 40), -14, 4, 0), run=((62, 70), (-26, 62), (-45, 80), (40, 85), 16, 14, 0), crouch=((84, 104), (34, 98), (20, 60), (30, 60), 18, 24, 5))


def posed(f, P, W, pose):
    """The points as a pose has them: every bone turned with the joint it belongs to."""
    J = f.bone; l, r, al, ar, hd, sp, out = POSES[pose]; X = lambda a: np.array([[1, 0, 0], [0, np.cos(np.radians(a)), -np.sin(np.radians(a))], [0, np.sin(np.radians(a)), np.cos(np.radians(a))]]); Y = lambda a: np.array([[np.cos(np.radians(a)), 0, np.sin(np.radians(a))], [0, 1, 0], [-np.sin(np.radians(a)), 0, np.cos(np.radians(a))]])
    about = lambda R, c: (R, c - R @ c); mul = lambda a, b: (a[0] @ b[0], a[0] @ b[1] + a[1]); I = (np.eye(3), np.zeros(3)); G = {"pelvis": I}
    G["spine"] = about(X(sp), J["spine_02"]); G["neck"] = mul(G["spine"], about(X(hd * 0.4), J["neck_01"])); G["head"] = mul(G["neck"], about(X(hd * 0.6), J["head"]))
    for k, (t, kn), (a, e), sg in (("l", l, al, 1), ("r", r, ar, -1)):
        G["thigh_" + k] = about(X(-t) @ Y(-out * sg), J["thigh_" + k]); G["calf_" + k] = mul(G["thigh_" + k], about(X(kn), J["calf_" + k])); G["upperarm_" + k] = mul(G["spine"], about(X(-a), J["upperarm_" + k])); G["lowerarm_" + k] = mul(G["upperarm_" + k], about(X(-e), J["lowerarm_" + k]))
    out_ = np.zeros_like(P)
    for i in np.where(W.max(0) > 0)[0]:
        n = f.names[i]; k = n[-1] if n[-2:] in ("_l", "_r") else ""
        g = ("thigh_" if "thigh" in n else "calf_" if any(q in n for q in ("calf", "foot", "ball", "toe", "ankle", "knee")) else "upperarm_" if "upperarm" in n else "spine" if "clav" in n or "spine" in n else "lowerarm_") + ("" if "clav" in n or "spine" in n else k) if k else "pelvis" if n in ("pelvis", "spine_01", "root") else "neck" if n in ("neck_01", "neck_02") else "head" if n == "head" else "spine"
        R, t = G[g]; out_ += W[:, i:i + 1] * (P @ R.T + t)
    return out_


def picture(o, path, views=(20, 160, -70), slots=SLOTS, zoom=None, res=(1500, 900), pose=None):
    """Stand the outfit up three times, turned, and photograph it."""
    stage(res); sc = bpy.context.scene; n = len(views); f = o.fit; obs = []
    hid = np.zeros(len(f.b["P"]), bool)
    for h in o.hide.values():
        hid |= h
    T = f.b["T"][~hid[f.b["T"]].all(1)]
    parts = [("_skin", Surf(f.b["P"], T)), ("_skin", Surf(f.b["HP"], f.b["HT"]))] + [(s.mat, s) for k in slots for s in o.slots[k]]
    if pose:
        for s in o.slots["Legs"] if getattr(o, "hems", {}).get("Chest") else ():
            s.P = covered(s.P, s.normals(), o.hems["Chest"])
        W = np.zeros((len(f.b["P"]), len(f.names))); np.add.at(W, (np.repeat(np.arange(len(W)), 8), f.b["WI"].ravel()), f.b["WV"].ravel()); H = np.zeros((len(f.b["HP"]), len(f.names))); H[:, f.names.index("head")] = 1; nk = smooth_step(f.bone["head"][2] - 0.03, f.bone["neck_01"][2], f.b["HP"][:, 2]) * (f.b["HP"][:, 1] > f.bone["head"][1] - 0.06); H[:, f.names.index("head")] -= nk; low = smooth_step(f.bone["neck_01"][2] + 0.02, f.bone["neck_01"][2] - 0.02, f.b["HP"][:, 2]); H[:, f.names.index("neck_01")] += nk * (1 - low); H[:, f.names.index("spine_05")] += nk * low; fr = (H.sum(1) > 0) & (f.b["HP"][:, 2] < f.bone["neck_01"][2] + 0.01); H[fr] = 0; H[fr, f.names.index("spine_05")] = 1; parts[0][1].W, parts[1][1].W = W, H; q = []
        for mat, s in parts:
            c = copy.copy(s); c.P = posed(f, s.P, s.W, pose); q.append((mat, c))
        parts = q; low = min(s.P[:, 2].min() for _, s in parts[:1])
        for _, s in parts:
            s.P = s.P - V3(0, 0, low)
    for mat, s in parts:
        me, keep = to_blender(s); me.polygons.foreach_set("use_smooth", np.ones(len(me.polygons), bool)); me.set_sharp_from_angle(angle=np.radians(s.sharp))
        if s.UV is not None:
            u = me.uv_layers.new(name="uv"); u.data.foreach_set("uv", s.UV[keep].ravel())
        if hasattr(s, "ao"):
            c = me.color_attributes.new("look", "FLOAT_COLOR", "POINT"); c.data.foreach_set("color", np.stack([s.trim, s.ao, s.wear, s.glow], 1).astype(np.float32).ravel())
        if getattr(s, "nrm", None) is not None:
            me.normals_split_custom_set_from_vertices(s.nrm.tolist())
        me.materials.append(material(mat)); obs.append(me)
    gap = 1.12 if zoom is None else zoom[2] * 1.05
    for i, v in enumerate(views):
        a = np.radians(v); e = bpy.data.objects.new("e", None); e.rotation_euler = (0, 0, a); e.location = ((i - (n - 1) / 2) * gap, 0, 0); sc.collection.objects.link(e)
        if zoom is not None:
            c = V3(*zoom[0]); r = np.array([c[0] * np.cos(a) - c[1] * np.sin(a), c[0] * np.sin(a) + c[1] * np.cos(a)]); e.location = ((i - (n - 1) / 2) * gap - r[0], -r[1], 0)
        for me in obs:
            ob = bpy.data.objects.new("p", me); ob.parent = e; sc.collection.objects.link(ob)
    cam = bpy.data.cameras.new("c"); co = bpy.data.objects.new("c", cam); sc.collection.objects.link(co); sc.camera = co; cam.type = "ORTHO"
    zc, h = (0.92, 2.0) if zoom is None else (zoom[0][2], zoom[1]); cam.ortho_scale = max(h * res[0] / res[1], n * gap); co.location = (0, -6, zc + 0.6); co.rotation_euler = (np.radians(90 - np.degrees(np.arctan2(0.6, 6))), 0, 0)
    g = bpy.data.meshes.new("g"); g.from_pydata([(-9, -9, -0.012), (9, -9, -0.012), (9, 9, -0.012), (-9, 9, -0.012)], [], [(0, 1, 2, 3)]); go = bpy.data.objects.new("g", g); gm = bpy.data.materials.new("gm"); gm.use_nodes = True; gm.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.19, 0.2, 0.19, 1); g.materials.append(gm); sc.collection.objects.link(go)
    sc.render.filepath = path; bpy.ops.render.render(write_still=True)


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; import sets; importlib.reload(sets)
    names = list(sets.SETS) if a[0] == "all" else a[0].split(","); sexes = a[1].split(",") if len(a) > 1 else ["M", "F"]; os.makedirs(OUT, exist_ok=True)
    zooms = [x[5:] for x in a if x.startswith("zoom=")]
    for sx in sexes:
        f = fit.Fit(sx)
        for nm in names:
            bpy.ops.wm.read_factory_settings(use_empty=True); o = Outfit(nm, f); st = []; kept = f"{OUT}/../kept/{nm}_{sx}.pkl"; os.makedirs(os.path.dirname(kept), exist_ok=True)
            if "again" in a:      # only new pictures of what was cut last
                o.slots, o.hide, *q = pickle.load(open(kept, "rb")); o.hems = q[0] if q else {}; t1 = t2 = time.time()
            else:
                sets.SETS[nm](o, f); o.tuck(); o.cover(); t1 = time.time()
                for k in SLOTS:
                    o.finish(k)
                t2 = time.time(); o.shade()
            for k in SLOTS:
                if o.slots[k] and "again" not in a:
                    n = o.write(k, f"{OUT}/{nm}_{sx}_{k}.wrt"); h = o.mask(k, f"{OUT}/{nm}_{sx}_{k}_hide.png") if k != "Head" else 0; st.append(f"{k} {n[0]}v {n[1]}t hid {h:.2f}")
            if "again" not in a:
                for s in [s for k in SLOTS for s in o.slots[k]]:
                    s.keep = None
                pickle.dump((o.slots, o.hide, o.hems), open(kept, "wb"))
            json.dump(o.hems.get("Chest") and dict(zip(("z", "top", "leg", "crotch"), (round(float(v), 1) for v in o.hems["Chest"]))), open(f"{OUT}/{nm}_{sx}_hem.json", "w"))
            print("SET", nm, sx, "|", " | ".join(st), f"| cut {t1 - o.t0:.0f}s fit {t2 - t1:.0f}s shade {time.time() - t2:.0f}s", flush=True)
            if "shots" in a:
                picture(o, f"{OUT}/pic_{nm}_{sx}.png")
            for z in [x[5:] for x in a if x.startswith("pose=")]:      # pose=name:views
                n, v = z.split(":"); picture(o, f"{OUT}/pic_{nm}_{sx}_{n}.png", [float(x) for x in v.split(",")], pose=n)

            for z in zooms:      # zoom=name:x,y,z,height,width:views
                n, q, v = z.split(":"); q = [float(x) for x in q.split(",")]; picture(o, f"{OUT}/pic_{nm}_{sx}_{n}.png", [float(x) for x in v.split(",")], zoom=(q[:3], q[3], q[4]))


if __name__ == "__main__":
    main()
