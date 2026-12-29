"""One body to dress: its fields, landmarks, limbs to measure along, and the skin's bones for what is worn on it."""
import numpy as np
from mathutils.kdtree import KDTree
from mathutils.bvhtree import BVHTree
import body as B, field as FD
from cloth import V3, unit, Surf, clip, smooth_step

def whole(m, share=0.08):
    """Without the scraps a cut leaves (an ear's hollow, a shred at an edge): every part smaller than a share of the rest."""
    e, _ = m.edges(); n = len(m.P); l = np.arange(n)
    for _ in range(400):
        k = l.copy(); np.minimum.at(k, e[:, 0], l[e[:, 1]]); np.minimum.at(k, e[:, 1], l[e[:, 0]]); k = k[k]
        if (k == l).all():
            break
        l = k
    c = l[m.F[:, 0]]; q = np.bincount(c, minlength=n); m.F = m.F[q[c] > share * q.max()]; m.UV = None; return m.compact()


def plug(m, F, d, longest):
    """Close the small holes a cut leaves (an ear's hollow): open edges shorter than longest metres."""
    for r in m.loops():
        q = m.P[r]; l = np.linalg.norm(np.roll(q, -1, 0) - q, axis=1).sum()
        if l < longest:
            c = F.project(q.mean(0)[None], d, 3); k = len(m.P); m.P = np.vstack([m.P, c]); a, b = r, np.roll(r, -1); m.F = np.vstack([m.F, np.stack([b, a, np.full(len(r), k), np.full(len(r), k)], 1)])
    return Surf(m.P, m.F, mat=m.mat)


class Limb:
    """A line through a limb (metres along it, angle round it: 0 front, 90 outward from the middle, 180 back)."""
    def __init__(s, pts, front, out):
        s.pts = np.array(pts, float); d = np.linalg.norm(np.diff(s.pts, axis=0), axis=1); s.t = np.r_[0, np.cumsum(d)]; s.len = s.t[-1]
        D = unit(np.diff(s.pts, axis=0)); s.D = np.vstack([D[:1], unit(D[:-1] + D[1:]), D[-1:]]) if len(D) > 1 else np.vstack([D, D])
        s.seg = D; s.front, s.out = V3(*front), V3(*out)

    def frame(s, t):
        t = np.asarray(t, float); C = np.stack([np.interp(t, s.t, s.pts[:, k]) for k in range(3)], -1)
        lo = np.minimum(t, 0); hi = np.maximum(t - s.len, 0)
        C = C + s.seg[0] * lo[..., None] + s.seg[-1] * hi[..., None]
        mid = (s.t[1:] + s.t[:-1]) / 2; w = 0.05
        ks, vs = [s.t[0]], [s.seg[0]]
        for i in range(1, len(s.pts) - 1):
            ks += [s.t[i] - w, s.t[i], s.t[i] + w]; vs += [s.seg[i - 1], s.D[i], s.seg[i]]
        ks.append(s.t[-1]); vs.append(s.seg[-1]); vs = np.array(vs)
        A = unit(np.stack([np.interp(t, ks, vs[:, k]) for k in range(3)], -1))
        O = unit(s.out - (A @ s.out)[..., None] * A); Fr = np.cross(A, O)
        Fr = Fr * np.sign((Fr * s.front).sum(-1, keepdims=True) + 1e-12)
        return C, A, Fr, O

    def ray(s, t, ang):
        C, A, Fr, O = s.frame(t); a = np.radians(np.asarray(ang, float))[..., None]
        return C, Fr * np.cos(a) + O * np.sin(a)

    def where(s, P):
        """For points: how far along the limb, the angle round it, and how far from its line."""
        best = None
        for i in range(len(s.seg)):
            a = s.pts[i]; d = (P - a) @ s.seg[i]; l = s.t[i + 1] - s.t[i]
            lo = -9 if i == 0 else 0; hi = 9 if i == len(s.seg) - 1 else l
            c = np.clip(d, lo, hi); r = np.linalg.norm(P - a - c[:, None] * s.seg[i], axis=1)
            if best is None:
                best = [s.t[i] + c, r]
            else:
                k = r < best[1]; best[0] = np.where(k, s.t[i] + c, best[0]); best[1] = np.where(k, r, best[1])
        C, A, Fr, O = s.frame(best[0]); v = P - C
        return best[0], np.degrees(np.arctan2((v * O).sum(1), (v * Fr).sum(1))), best[1]


class Fit:
    def __init__(s, sex):
        s.sex = sex; b = s.b = B.load(sex); s.bone = b["bone"]; s.names = b["names"] + [n for n in b["bone"] if n not in b["names"]]      # (the skin hangs on helper bones only; clothes may use the main ones)
        s.raw = FD.solid(np.vstack([b["P"], b["HP"]]), np.vstack([b["T"], b["HT"] + len(b["P"])]))
        s._soft = {}
        X, _, Z = s.raw.grid(); cz = s.bone["thigh_l"][2]
        s.half = {k: FD.Field(np.maximum(s.raw.a, sg * X.astype(np.float32)), s.raw.org) for k, sg in (("l", -1), ("r", 1))}
        s.skin = KDTree(len(b["P"])); [s.skin.insert(p, i) for i, p in enumerate(b["P"])]; s.skin.balance()
        # the crotch: the lowest point under the pelvis where the legs meet
        z = np.arange(cz - 0.2, cz + 0.02, 0.002); c = s.raw.at(np.stack([0 * z, 0 * z + s.bone["thigh_l"][1], z], 1))
        s.crotch = float(z[np.where(c > 0)[0].max()] if (c > 0).any() else cz - 0.1)
        S = s.bone["upperarm_l"]; xs = np.linspace(0.1, 0.36, 90); s.pit = None
        for h in np.arange(S[2], S[2] - 0.3, -0.004):
            p = s.raw.at(np.stack([xs, 0 * xs + S[1], 0 * xs + h], 1))
            q = np.where((p > 0.003) & (np.arange(len(p)) < np.where(p < 0)[0].max()))[0]      # open air with the arm still outside it
            if len(q):
                s.pit = V3(xs[q[p[q].argmax()]], S[1], h); break
        J = s.bone; f = (0, -1, 0)
        cy = (J["spine_03"][1] + J["spine_05"][1]) / 2 + 0.01
        s.torso = Limb([(0, cy, J["neck_01"][2]), (0, cy, J["pelvis"][2] - 0.6)], f, (1, 0, 0))
        s.arm = {"l": Limb([J["upperarm_l"], J["lowerarm_l"], J["hand_l"], J["hand_l"] + unit(J["middle_01_l"] - J["hand_l"]) * 0.1], f, (1, 0, 0.6)),
                 "r": Limb([J["upperarm_r"], J["lowerarm_r"], J["hand_r"], J["hand_r"] + unit(J["middle_01_r"] - J["hand_r"]) * 0.1], f, (-1, 0, 0.6))}
        s.leg = {k: Limb([J["thigh_" + k], J["calf_" + k], J["foot_" + k], J["foot_" + k] * V3(1, 1, 0)], f, (sg, 0, 0)) for k, sg in (("l", 1), ("r", -1))}
        s.neckL = Limb([(0, J["neck_01"][1] + 0.005, J["neck_01"][2] - 0.06), (0, J["head"][1] + 0.0, J["head"][2])], f, (1, 0, 0))
        s.headC = V3(0, (b["HP"][:, 1].min() + b["HP"][:, 1].max()) / 2 + 0.012, b["HP"][:, 2].max() - 0.115)
        s.L = dict(elbow=s.arm["l"].t[1], wrist=s.arm["l"].t[2], knee=s.leg["l"].t[1], ankle=s.leg["l"].t[2])
        z = np.arange(J["pelvis"][2], J["spine_05"][2], 0.005); w = np.array([s.width(h) for h in z])
        k = (z < J["spine_04"][2]).sum(); s.waist = float(z[w[:k].argmin()]); s.hip = float(J["thigh_l"][2] - 0.02)

    def z(s, h):
        """A height as metres down the torso's line."""
        return s.torso.pts[0, 2] - np.asarray(h, float)

    def width(s, h):
        a = np.arange(0, 0.26, 0.004); p = s.raw.at(np.stack([a, 0 * a + s.bone["spine_03"][1] + 0.05, 0 * a + h], 1))
        return a[np.where(p > 0)[0].min()] if (p > 0).any() else 0.2

    def soft(s, k):
        if k not in s._soft:
            s._soft[k] = s.raw.blur(k)
        return s._soft[k]

    def lower(s, k, gap=0.016):
        """The body for trousers and boots: two legs that stop at the middle (cloth nearer than gap never meets), one
        trunk above."""
        key = ("low", k, gap)
        if key not in s._soft:
            X, _, Z = s.raw.grid(); f = s.soft(k).a; h = (Z - s.crotch).astype(np.float32)
            legs = np.minimum(np.maximum(s.half["l"].blur(k).a, (gap - X).astype(np.float32)), np.maximum(s.half["r"].blur(k).a, (gap + X).astype(np.float32)))
            t = np.clip((h + 0.005) / 0.05, 0, 1); trunk = f + (1 - t) * 0.5
            s._soft[key] = FD.Field(np.where(t <= 0, legs, FD.smin(legs, trunk, 0.02)), s.raw.org)
        return s._soft[key]

    def seat(s, F):
        """F with the hollow of the seat and the gap between the thighs filled, for cloth that hangs over them."""
        key = ("seat", id(F))
        if key not in s._soft:
            g = s.closed("seat", s.soft(0.018), 0.055, 0.010); a = F.a.copy(); n = a.shape; lo = np.floor((np.array([-0.26, -0.40, s.crotch - 0.45]) - F.org) / F.vox).astype(int).clip(0); hi = np.minimum(np.ceil((np.array([0.26, 0.40, s.waist]) - F.org) / F.vox).astype(int), n)
            ax = [F.org[k] + F.vox * np.arange(lo[k], hi[k]) for k in range(3)]; X, Y, Z = np.meshgrid(*ax, indexing="ij"); v = g.at(np.stack([X, Y, Z], -1)).astype(np.float32); w = (smooth_step(s.waist - 0.01, s.waist - 0.09, Z) * smooth_step(s.crotch - 0.45, s.crotch - 0.35, Z) * smooth_step(0.26, 0.21, np.abs(X))).astype(np.float32)
            b = a[lo[0]:hi[0], lo[1]:hi[1], lo[2]:hi[2]]; b += w * (np.minimum(b, v) - b); s._soft[key] = FD.Field(a, F.org, F.vox); s._soft[key].of = F
        return s._soft[key]

    def sink(s, under, over, F, gap=0.0045):
        """Press what is worn underneath in where it would show through the cloth over it."""
        V, T, n = [], [], 0
        for q in over:
            V.append(q.P); T.append(q.tris() + n); n += len(q.P)
        T = np.vstack(T); ok = (T[:, 0] != T[:, 1]) & (T[:, 1] != T[:, 2]) & (T[:, 0] != T[:, 2]); h = BVHTree.FromPolygons(np.vstack(V).tolist(), T[ok].tolist())
        for q in under:
            N = F.grad(q.P); m = np.zeros(len(q.P)); o = q.P - N * 0.014
            for i, (a, d) in enumerate(zip(o.tolist(), N.tolist())):
                x = h.ray_cast(a, d, 0.014 + gap)
                if x[0] is not None:
                    m[i] = 0.014 + gap - x[3]
            e, _ = q.edges(); dg = np.maximum(np.bincount(e.ravel(), minlength=len(m)), 1)
            for _ in range(2):
                m = np.maximum(m, (np.bincount(e[:, 0], m[e[:, 1]], len(m)) + np.bincount(e[:, 1], m[e[:, 0]], len(m))) / dg)
            q.P = q.P - N * np.minimum(m, np.maximum(s.raw.at(q.P) - 0.0015, 0))[:, None]

    def shell(s, F, d, h, keep, mat="linen", relax=3, holes=0.0):
        """The surface of F at distance d where every function in keep is positive."""
        P, Q = FD.quads(F, d, h); m = Surf(P, Q, mat=mat)
        n = m.normals(); c = m.P[m.F].mean(1)
        if (n[m.F[:, 0]] * F.grad(c)).sum() < 0:
            m.flip()
        for _ in range(relax):
            m.smooth(1, 0.5); m.P = F.project(m.P, d, 2)
        for f in keep:
            m = clip(m, f(m.P))
        m = whole(m); return plug(m, F, d, holes) if holes else m

    def closed(s, key, F, r, k=0.0):
        """F with every gap narrower than about 2 r filled: toes, an ear's fold, the hollow under a chin."""
        q = ("shut", key, r, k)
        if q not in s._soft:
            P, Q = FD.quads(F, r, 0.007); g = FD.solid(P, np.vstack([Q[:, [0, 1, 2]], Q[:, [0, 2, 3]]])); g.a = g.a + np.float32(r); s._soft[q] = g.blur(k) if k else g
        return s._soft[q]

    def foot(s):
        return s.closed("foot", s.lower(0.008, 0.03), 0.022, 0.004)

    def skull(s):
        """The head without ears or features, for helms and hoods."""
        return s.closed("head", s.soft(0.012), 0.03, 0.008)

    def t(s, P, limb):
        """How far along its own arm or leg each point is."""
        L = getattr(s, limb); return np.where(P[:, 0] > 0, L["l"].where(P)[0], L["r"].where(P)[0])

    # ---- where a piece ends
    def arm_side(s, P, out=0.0, drop=0.0):
        """Positive on the trunk's side of the armholes, out metres farther along the shoulder."""
        x, z = np.abs(P[:, 0]), P[:, 2]; px, pz = s.pit[0] + out * 0.35, s.pit[2] - drop; S = s.bone["upperarm_l"]
        top = S[2] + 0.06; b = np.where(z > pz, px + (S[0] + out - px) * (z - pz) / (top - pz), px + (pz - z) * 0.42)
        return (b - x) * 0.93

    def along(s, P, t, limb="arm"):
        """Positive above t metres along the arms (or legs, the hands left out)."""
        L = getattr(s, limb); l = P[:, 0] > 0; o = np.empty(len(P))
        for k, m in (("l", l), ("r", ~l)):
            if m.any():
                o[m] = t - L[k].where(P[m])[0]
        return np.minimum(o, 0.29 - np.abs(P[:, 0])) if limb == "leg" else o

    def neck(s, P, r=0.075, v=None, w=0.05, drop=0.0):
        """Positive outside the neck opening: a round of r, and a cut v metres deep, w to each side at its top."""
        C = s.bone["neck_01"] + V3(0, 0.0, -0.028 - drop); q = (P - C) * V3(1, 0.95, 1.0); q[:, 2] = np.minimum(q[:, 2], 0) + np.maximum(q[:, 2], 0) * 0.15; f = np.linalg.norm(q, axis=1) - r
        if v:
            zt = C[2] + 0.02; g = np.abs(P[:, 0]) - w * (P[:, 2] - (zt - v)) / v
            f = np.where((P[:, 1] < C[1]), np.minimum(f, g), f)
        return np.minimum(f, C[2] + 0.09 - P[:, 2])

    # ---- parts laid on the body by rays
    def lay(s, limb, t, ang, d, F):
        t, ang = np.broadcast_arrays(np.asarray(t, float), np.asarray(ang, float)); O, D = limb.ray(t, ang)
        r = F.ray(O, D, np.broadcast_to(np.asarray(d, float), t.shape)); return O + D * r[..., None]

    def patch(s, limb, t0, t1, a0, a1, m, n, d, F):
        """A four-sided patch: t0(u), t1(u) its top and bottom, a0(v), a1(v) its sides (numbers or functions of 0..1),
        d its distance (a number or a function of u, v)."""
        f = lambda q, x: q(x) if callable(q) else np.full_like(x, q)
        u, v = np.meshgrid(np.linspace(0, 1, n), np.linspace(0, 1, m)); t = f(t0, u) * (1 - v) + f(t1, u) * v; a = f(a0, v) * (1 - u) + f(a1, v) * u
        return s.lay(limb, t, a, d(u, v) if callable(d) else d, F)

    def band(s, limb, t, F, d, n=48, tilt=0.0, turn=0.0):
        """A ring round a limb as a line and its normals (for belts and cords). tilt: how much lower its front is."""
        a = np.arange(n) / n * 360; T = t + tilt * np.cos(np.radians(a - turn)); P = s.lay(limb, T, a, d, F); return P, F.grad(P)

    def over(s, surfs, limb, t, ang, F, up=0.0, soft=1, floor=0.004):
        """Like lay, but on top of what is worn there already: straps lie on cloth."""
        t, ang = np.broadcast_arrays(np.asarray(t, float), np.asarray(ang, float)); O, D = limb.ray(t, ang); V, T, n = [], [], 0
        for q in surfs:
            V.append(q.P); T.append(q.tris() + n); n += len(q.P)
        T = np.vstack(T); V = np.vstack(V); ok = (T[:, 0] != T[:, 1]) & (T[:, 1] != T[:, 2]) & (T[:, 0] != T[:, 2]); c = V[T].mean(1)
        if limb is not s.torso:      # (only what is on this limb)
            ok &= (limb.where(c)[2] < 0.17) & (c[:, 0] * limb.pts[0, 0] > 0)
        else:
            ok &= (np.abs(c[:, 0]) < 0.27) & (s.arm_side(c) > -0.015) | (c[:, 2] < s.crotch - 0.02)
        h = BVHTree.FromPolygons(V.tolist(), T[ok].tolist())
        r = F.ray(O, D, np.full(t.shape, floor)); R = r.ravel().copy(); o, d = O.reshape(-1, 3), D.reshape(-1, 3)
        far = np.where((o[:, 2] < s.crotch + 0.06) & (limb is s.torso), 0.32, 0.10)      # (a coat's skirts stand well off the legs)
        for i in range(len(R)):
            x = h.ray_cast((o[i] + d[i] * (R[i] + far[i])).tolist(), (-d[i]).tolist(), far[i] + 0.01)
            if x[0] is not None:
                R[i] = max(R[i], R[i] + far[i] - x[3])
        R = R.reshape(t.shape)
        for _ in range(soft):
            m = np.maximum(R, (np.roll(R, 1, -1) + np.roll(R, -1, -1)) / 2)
            if t.ndim == 1 and abs((ang[-1] - ang[0]) % 360) > 12 and abs((ang[-1] - ang[0]) % 360) < 348:
                m[0], m[-1] = R[0], R[-1]
            R = m
        return O + D * (R + up)[..., None]

    def outside(s, surfs, c0, gap):
        """For drape's guard: below the waist, stay behind (outside) of the coats under a cape, measured straight out from the
        middle of the body: between the legs the body's own surface points sideways and says nothing about a coat."""
        V, T, n = [], [], 0
        for q in surfs:
            V.append(q.P); T.append(q.tris() + n); n += len(q.P)
        T = np.vstack(T); ok = (T[:, 0] != T[:, 1]) & (T[:, 1] != T[:, 2]) & (T[:, 0] != T[:, 2]); h = BVHTree.FromPolygons(np.vstack(V).tolist(), T[ok].tolist())

        def guard(X):
            d = (X - c0) * V3(1, 1, 0); r = np.linalg.norm(d, axis=1); d = d / np.maximum(r, 1e-6)[:, None]; k = np.where(X[:, 2] < s.waist + 0.03)[0]; X = X.copy(); C = X - d * r[:, None]
            for i, a, b in zip(k.tolist(), (C[k] + d[k] * 0.8).tolist(), (-d[k]).tolist()):
                x = h.ray_cast(a, b, 0.8)
                if x[0] is not None:
                    X[i] += d[i] * max(0.8 - x[3] + gap - r[i], 0)
            return X
        return guard

    def clear(s, surfs, F, base, gap=0.0035):
        """For drape: keep outside of what is worn underneath. base: the least distance (a number, or a function of points)."""
        V, T, n = [], [], 0
        for q in surfs:
            V.append(q.P); T.append(q.tris() + n); n += len(q.P)
        T = np.vstack(T); ok = (T[:, 0] != T[:, 1]) & (T[:, 1] != T[:, 2]) & (T[:, 0] != T[:, 2]); h = BVHTree.FromPolygons(np.vstack(V).tolist(), T[ok].tolist())

        def need(X):
            N = F.grad(X); p = F.at(X); b = np.broadcast_to(base(X) if callable(base) else base, p.shape).copy(); o = X + N * 0.05
            for i, (a, d) in enumerate(zip(o.tolist(), (-N).tolist())):
                x = h.ray_cast(a, d, 0.05 + max(p[i], 0.0))
                if x[0] is not None:
                    b[i] = max(b[i], p[i] + 0.05 - x[3] + gap)
            return b
        return need

    # ---- bones
    def on_head(s, P, W, rigid=False):
        """What the head wears turns with the head (the body's own skin ends at the neck): all of a helm, a hood's cloth down
        to the jaw, less and less of it below."""
        h = s.names.index("head"); z = s.bone["head"][2]; k = np.ones(len(P)) if rigid else smooth_step(z - 0.075, z + 0.015, P[:, 2]); k = k[:, None]; W = W * (1 - k); W[:, h] += k[:, 0]; return W

    def weights(s, P, near=6, spread=0.03):
        W = np.zeros((len(P), len(s.names)), np.float32); WI, WV = s.b["WI"], s.b["WV"]
        for i, p in enumerate(P):
            f = s.skin.find_n(p, near); d0 = f[0][2]
            for _, j, d in f:
                W[i, WI[j]] += WV[j] * (1 / (d - d0 + 0.006) ** 2)
        # (what hangs on one leg never follows the other: the skin of the two is closer than the straps are wide)
        for k, sg in (("_l", 1), ("_r", -1)):
            no = [i for i, n in enumerate(s.names) if n.endswith(k) and any(q in n for q in ("thigh", "calf", "foot", "ball", "toe", "knee", "ankle"))]
            W[:, no] *= smooth_step(-0.012, 0.004, P[:, 0] * sg)[:, None] if len(no) else 1
        return W / np.maximum(W.sum(1, keepdims=True), 1e-9)
