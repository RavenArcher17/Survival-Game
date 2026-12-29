"""Whole pieces every set is built from: trousers, boots, gloves, shirts, coats, plates, scales, helms, hoods, capes, fur.
Each takes the outfit o and the body f and returns the surfaces it made. Heights are metres above the ground, t is metres
along a limb, angles are degrees round it (0 front, 90 outward, 180 back)."""
import numpy as np
from cloth import *
import field as FD

pat = lambda *a, **k: __import__("tailor").pattern(*a, **k)
lerp = lambda a, b, t: a + (b - a) * t


def noise(P, s, seed=0):
    """A slow waver between -1 and 1 over space."""
    r = np.random.default_rng(seed); o = 0
    for i in range(5):
        k = r.normal(size=3) / s; o = o + np.sin(P @ k * 2 * np.pi + r.uniform(0, 6.3))
    return o / 3.2


def bandage(f, limb, side, t0, t1, pitch, w, d, F, mat, thick=0.0016, seed=0, phase=0.0, slope=0.085, trim=0.0):
    """A strip wound round a limb, each turn lapping the last."""
    L = getattr(f, limb)[side]; n = int((t1 - t0) / pitch * 20) + 1; r = np.random.default_rng(seed)
    a = np.linspace(0, (t1 - t0) / pitch * 360, n) + phase; k = np.arange(0, a[-1] + 90, 70); t = np.linspace(t0, t1, n) + 0.003 * np.interp(a, k, r.normal(size=len(k)))
    P = f.lay(L, t, a, (d(t) if callable(d) else d) + 0.0005 * np.sin(np.radians(a * 2.3)), F); N = F.grad(P); q = flat(w, thick, 0.0006); q[:, 1] -= (q[:, 0] - w / 2) * slope * (1 if side == "l" else -1)
    q[:, 1] -= q[:, 1].min()
    return sweep(P, N, q, mat=mat, sharp=70, wear=0.35, trim=trim, soft=2)


def cord(f, limb, t, d, F, r=0.0035, mat="rope", turns=2, gap=1.8, knot=None, tilt=0.0, trim=0.0, on=None, ends=(0.075, 0.095)):
    """A cord tied round a limb (or round what is worn there: on), and its knot with two loose ends at an angle."""
    lay = (lambda T, a, u: f.over(on, limb, T, a, F, u, 1)) if on else (lambda T, a, u: f.lay(limb, T, a, d + u, F))
    a = np.arange(0, 360 * turns + 1, 10.0); T = t + (a / 360 - (turns - 1) / 2 - 0.5) * r * gap + tilt * np.cos(np.radians(a)); P = lay(T, a, r * 0.75); s = [rope(P, r, mat, trim=trim, soft=3)]
    if knot is not None:
        c = lay(np.array([t + tilt * np.cos(np.radians(knot))] * 3), knot + np.array([-3.0, 0, 3.0]), r * 1.7)[1]; d = float(F.at(c)) - r * 1.7; n = F.grad(c); C, A, Fr, O = limb.frame(np.array(t)); down = A; side = np.cross(n, down)
        q = np.linspace(0, 2 * np.pi, 14, endpoint=False); k = c + side * (np.sin(q) * r * 2.0)[:, None] + down * (np.sin(2 * q) * r * 1.3)[:, None] + n * (np.cos(q) * r * 0.9)[:, None]; s.append(rope(k, r * 0.95, mat, True, trim=trim, rigid=True))
        for sd, l in zip((-1, 1), ends):
            u = np.linspace(0, 1, 7)[:, None]; e = c + side * sd * (r * 1.5 + 0.014 * u) + down * l * u + n * (0.004 * np.sin(u * 3)); e = F.project(e, np.maximum(F.at(e), d + r)); s.append(rope(e, r * 0.8, mat, taper=np.r_[np.ones(6), 1.25], trim=trim, soft=3))
    return s


def belt(f, F, z, d=0.01, w=0.045, t=0.004, mat="leather", buckle="brass", tilt=0.0, limb=None, n=56, trim=0.0, at=0.0, tail=0.13, on=None, up=0.0):
    """A strap round the body (z: metres down the limb) with a real buckle, its tongue and a loose end tucked through."""
    limb = limb or f.torso; a = np.arange(n) / n * 360; P = f.over(on, limb, z + tilt * np.cos(np.radians(a)), a, F, up, 1) if on else f.band(limb, z, F, d, n, tilt)[0]; N = F.grad(P); i = np.abs((a - at + 180) % 360 - 180).argmin(); d = float(F.at(P[np.abs((a - at + 180) % 360 - 180) < 16]).max()); r0 = float(np.linalg.norm(P[i] - limb.frame(np.array(z))[0]))
    s = [sweep(P, N, flat(w, t, 0.0015), True, mat, trim=trim, wear=0.45, sharp=65, soft=4)]
    if buckle:
        c = f.lay(limb, z + tilt * np.cos(np.radians(at)), at, d + t, F); n0 = F.grad(c); C, A, Fr, O = limb.frame(np.array(z)); down = unit(A - (A @ n0) * n0); sd = np.cross(down, n0); h, b = w * 0.66, w * 0.52
        q = np.array([[-b, -h], [b, -h], [b, h], [-b, h]]); q = np.vstack([np.linspace(q[i], q[(i + 1) % 4], 5)[:-1] for i in range(4)]); q *= (1 - 0.10 * (np.abs(q[:, :1] / b) * np.abs(q[:, 1:] / h)) ** 3); m = min(1.0, w / 0.04)
        L = c + sd * q[:, :1] + down * q[:, 1:] + n0 * 0.0035 * m; s.append(sweep(L, np.tile(n0, (len(L), 1)), ring(0.0036 * m, 6), True, buckle, rigid=True, sharp=60, wear=0.8))
        s.append(sweep(np.array([c - sd * b + n0 * 0.005 * m, c + n0 * 0.0075 * m, c + sd * b * 1.05 + n0 * 0.006 * m]), np.tile(n0, (3, 1)), ring(0.0022 * m, 5), False, buckle, rigid=True, wear=0.8))
        g = np.degrees(1 / max(r0, 0.03)); a = at + np.linspace(b * 1.1, b * 1.1 + tail, 9) * g; T = f.lay(limb, z + tilt * np.cos(np.radians(a)) + np.linspace(0, tail * 0.09, 9), a, d + t * 1.02, F); s.append(sweep(T, F.grad(T), flat(w * 0.86, t * 0.8, 0.0012), False, mat, wear=0.55, trim=trim, scale=np.r_[np.ones(7), 0.9, 0.45], soft=3))
        k = f.lay(limb, z + tilt * np.cos(np.radians(at + 14)) + np.linspace(-w * 0.62, w * 0.62, 5), at + (b * 1.1 + 0.025) * g, d + t * 1.9, F); s.append(sweep(k, F.grad(k), flat(0.011 * m, 0.0022, 0.0008), False, mat, wear=0.5, soft=2))
    return s


def strap(f, pts, F, w=0.03, t=0.0035, mat="leather", on=None, up=0.0, n=24, **kw):
    """A strap through a few places on the body, lying on what is worn there."""
    P = np.array(pts, float); P, _ = even(P, max(np.linalg.norm(np.diff(P, axis=0), axis=1).sum() / n, 0.006)); P = soften(P, 6); base = f.clear(on, F, 0.004, 0.0005)(F.project(P, 0.01, 4)) if on else 0.008; h = np.broadcast_to(base, (len(P),)).copy()
    for _ in range(3):
        m = np.maximum(h, (np.r_[h[:1], h[:-1]] + np.r_[h[1:], h[-1:]]) / 2); h = m
    P = F.project(P, h + up, 6); return sweep(P, F.grad(P), flat(w, t, 0.0012), False, mat, wear=0.45, sharp=65, **{"soft": 4, **kw})


def lace(o, f, surfs, limb, z, a0, a1, F, up=0.0028, r=0.0021, mat="hide_lace", tie=True):
    """Two cords crossing back and forth between eyelets at heights z (metres along the limb), angles a0 and a1."""
    out = []; z = np.asarray(z, float)
    for s in (0, 1):
        q = np.array([[h, (a0, a1)[(i + s) % 2]] for i, h in enumerate(z)]); k = np.linspace(0, len(q) - 1, len(q) * 5 - 4); q = np.stack([np.interp(k, np.arange(len(q)), q[:, c]) for c in (0, 1)], 1); lift = up + r * 1.4 * (s * 2 - 1) * np.cos(np.pi * k) * 0.5 + r * 0.7; P = f.over(surfs, limb, q[:, 0], q[:, 1], F, 0.0, 2) if surfs else f.lay(limb, q[:, 0], q[:, 1], 0.004, F); P = P + F.grad(P) * lift[:, None]; out.append(rope(P, r, mat, soft=3, k=5))
    e = np.concatenate([f.over(surfs, limb, z, np.full(len(z), a), F, 0.001, 0) if surfs else f.lay(limb, z, np.full(len(z), a), 0.005, F) for a in (a0, a1)]); out.append(rivets(f, e, F.grad(e), r * 1.7, "leather_dark")); return out


def rivets(f, P, N, r=0.004, mat="iron", h=0.55):
    """Small round heads at points."""
    k = 7; a = np.arange(k) / k * 2 * np.pi; N = unit(np.asarray(N, float)); U = unit(np.cross(N, V3(0.3, 0.2, 0.93))); W = np.cross(N, U); q = np.stack([np.cos(a), np.sin(a)], 1); V, F, G = [], [], []; n = 0
    for i, p in enumerate(np.asarray(P, float)):
        r1 = p + (U[i] * q[:, :1] + W[i] * q[:, 1:]) * r; r2 = p + (U[i] * q[:, :1] + W[i] * q[:, 1:]) * r * 0.68 + N[i] * r * h; V += [r1, r2, (p + N[i] * r * (h + 0.22))[None]]; j = np.arange(k); j2 = (j + 1) % k
        F += [np.stack([j, j2, j2 + k, j + k], 1) + n, np.stack([j + k, j2 + k, 0 * j + 2 * k, 0 * j + 2 * k], 1) + n]; G += [np.full(2 * k, i)]; n += 2 * k + 1
    s = Surf(np.vstack(V), np.vstack(F), np.random.default_rng(1).uniform(0, 1, (sum(map(len, F)), 4, 2)) * 0.004, mat, wear=0.7, sharp=80, rigid=True, group=np.concatenate(G)); return s


def rags(P, base, deep, wide, seed=0, x=None):
    """How far down a torn hem reaches at each point: teeth of cloth of different lengths."""
    r = np.random.default_rng(seed); a = np.degrees(np.arctan2(P[:, 0], -P[:, 1])) if x is None else x; k = max(4, int(360 / wide)); kn = np.arange(k * 2 + 1) / (k * 2) * 360 - 180; v = np.where(np.arange(k * 2 + 1) % 2 == 0, r.uniform(0, 0.35, k * 2 + 1), r.uniform(0.5, 1.0, k * 2 + 1)); v[-1] = v[0]
    return base - deep * np.interp(a, kn, v)


# ---- legs -----------------------------------------------------------------------------------------------------------

def breeches(o, f, mat, top=None, end=None, loose=0.010, ease=(1.03, 1.05), cuff=0.0065, cufflen=0.06, waist=0.009, h=0.015, seed=6, thin=0.006, steps=90, Lw=None):
    """Trousers: from top (a height) to end (metres down the leg), gathered at the waist and over the last cufflen."""
    Lw = Lw or f.lower(0.016); top = f.waist - 0.03 if top is None else top; end = f.L["ankle"] - 0.02 if end is None else end
    p = f.shell(Lw, loose, h, [lambda P: top - P[:, 2], lambda P: f.along(P, end, "leg")], mat); t = f.t(p.P, "leg"); z = p.P[:, 2]
    drape(p, Lw, thin, ease, pin=z > top - 0.02, hold=np.where(t > end - cufflen, cuff, np.where(z > top - 0.035, waist, 9)), steps=steps, inner=8, seed=seed, g=6)
    p.soft = 3; return o.legs_pattern(p)


def sole(f, side, F, d, mat="leather_dark", z=0.018, low=-0.006, n=44, welt=0.004):
    """The sole: the foot's own outline, let out, down to the ground."""
    J = f.bone; c = (J["foot_" + side] * 0.45 + J["ball_" + side] * 0.55) * V3(1, 1, 0); a = np.arange(n) / n * 2 * np.pi; D = np.stack([np.cos(a), np.sin(a), 0 * a], 1)
    r = F.ray(np.tile(c + V3(0, 0, max(z, 0.02)), (n, 1)), D, d, 0.3); r = (np.roll(r, 1) + 2 * r + np.roll(r, -1)) / 4; R = c + D * r[:, None]
    rows = [R + V3(0, 0, z), R + D * welt + V3(0, 0, z - 0.001), R + D * welt * 1.15 + V3(0, 0, (z + low) / 2), R + D * welt * 0.7 + V3(0, 0, low)]
    for k in (0.6, 0.25):
        rows.append(c + D * (r * k)[:, None] + V3(0, 0, low))
    s = grid(np.array(rows), True, mat, wear=0.5, sharp=50, soft=6); m = s.P; i = len(m); k0 = 5 * n; j = np.arange(n); fan = np.stack([k0 + (j + 1) % n, k0 + j, np.full(n, i), np.full(n, i)], 1)
    if (s.normals()[n + 3] @ D[3]) < 0:
        s.flip(); fan = np.stack([k0 + j, k0 + (j + 1) % n, np.full(n, i), np.full(n, i)], 1)
    return Surf(np.vstack([m, c + V3(0, 0, low)]), np.vstack([s.F, fan]), np.concatenate([s.UV, np.zeros((n, 4, 2))]), mat, wear=0.5, sharp=50, soft=6)


def boots(o, f, top, mat="leather", low="leather_dark", d=0.0085, flare=0.004, fold=0.0, foldmat=None, straps=(), strapmat=None, buckle="brass", sw=0.022, crease=1.0, h=0.0105, cap=None):
    """Closed boots from t = top down the leg: creased at the ankle, a welted sole, a turned-down cuff, buckled straps."""
    F = f.foot(); J = f.bone; an = f.L["ankle"]; r = []
    for k, sg in (("l", 1), ("r", -1)):
        A, Q = J["foot_" + k], J["ball_" + k]
        s = f.shell(F, d, h, [lambda P: P[:, 0] * sg, lambda P: np.minimum(f.t(P, "leg") - top, 0.29 - np.abs(P[:, 0])), lambda P: P[:, 2] - 0.004], mat); s.P[:, 2] = np.maximum(s.P[:, 2], 0.004); t = f.t(s.P, "leg"); N = s.normals()
        w = np.exp(-((t - an + 0.03) / 0.05) ** 2) * smooth_step(0.05, 0.075, s.P[:, 2]); s.P += N * (flare * smooth_step(top + 0.08, top, t) + crease * 0.0028 * w * np.sin(t * 330 + 2.2 * np.sin(s.P[:, 0] * 60 + k.__hash__() % 7) + s.P[:, 1] * 40))[:, None]
        fw = smooth_step(0.055, 0.02, s.P[:, 2]) * 0; c = s.P[s.F].mean(1); pat(s, (c[:, 0] * sg > Q[0] * sg * 0.6 + A[0] * sg * 0.4).astype(int), s.P[:, 2] - s.P[:, 1]); s.soft = 9; r.append(s)
        r += o.hem(s, F, 0.012, 0.005, mat, which=lambda c, q: c[2] > 0.06)
        # the seam round the foot where the upper meets the vamp
        r.append(sole(f, k, F, d + 0.0015, low))
        if cap:
            u, v = np.meshgrid(np.linspace(-1, 1, 11), np.linspace(0, 1, 7)); T = Q + V3(0, -0.012, 0.018); az = u * 78; el = v * 62; D = np.stack([np.sin(np.radians(az)) * np.cos(np.radians(el)) * 1.0, -np.cos(np.radians(az)) * np.cos(np.radians(el)), np.sin(np.radians(el))], -1); D = unit(D); P = T + D * F.ray(np.broadcast_to(T, D.shape), D, d + 0.0015, 0.2)[..., None]; r += plate(P[::-1], 0.0018, cap, 0.0018, out=V3(0, -0.6, 0.8))
        if fold:
            a = np.arange(40) / 40 * 360; m = 6; T = top - 0.006 + fold * np.linspace(0, 1, m)[:, None] + 0.004 * np.sin(np.radians(a * 2 + 40)) * np.linspace(0, 1, m)[:, None]; P = f.lay(f.leg[k], T, np.tile(a, (m, 1)), d + flare + 0.004 + 0.005 * np.sin(np.linspace(0, 1, m) * 2.6)[:, None], F); g = grid(P, True, foldmat or mat, soft=5, wear=0.2); r += [g, *o.hem(g, F, 0.008, 0.004)]
        for i, q in enumerate(straps):
            r += belt(f, F, q, d, sw, 0.003, strapmat or mat, buckle, limb=f.leg[k], n=36, at=75, tail=0.045, on=[s])
    return r


def rag_shoes(o, f, up="rawhide", low="leather_dark", tie="rope", top=0.045):
    """Feet wrapped in rawhide: open at the toes, a sole, a thong round the ankle and over the instep."""
    FT = f.lower(0.013); J = f.bone; an = f.L["ankle"]; r = []
    for k, sg in (("l", 1), ("r", -1)):
        A, Q = J["foot_" + k], J["ball_" + k]
        s = f.shell(FT, 0.0065, 0.009, [lambda P: P[:, 0] * sg, lambda P: A[2] + top + (P[:, 1] - A[1]) * 0.25 - P[:, 2], lambda P: P[:, 2] - 0.004], up); s.P[:, 2] = np.maximum(s.P[:, 2], 0.004)
        c = s.P[s.F].mean(1); pat(s, (c[:, 0] * sg > Q[0] * sg * 0.6 + A[0] * sg * 0.4).astype(int), s.P[:, 2] - s.P[:, 1]); s.soft = 10
        r += [s, *o.hem(s, FT, 0.012, 0.005, up, which=lambda c, q: c[2] > 0.05), sole(f, k, FT, 0.0075, low), *cord(f, f.leg[k], an - 0.012, 0.0095, FT, 0.0026, tie, 2, 2.0, knot=20)]
        for a0, a1 in ((1, -1), (-1, 1)):
            u = np.linspace(0, 1, 12)[:, None]; b0 = Q + V3(a0 * 0.045, 0.02, 0.03); b1 = A + V3(a1 * 0.04, -0.03, 0.04); mid = (Q + A) / 2 + V3(0, -0.01, 0.12)
            r.append(rope(FT.project((1 - u) ** 2 * b0 + 2 * u * (1 - u) * mid + u ** 2 * b1, 0.0095, 6), 0.0024, tie, soft=4))
    return r


def greaves(o, f, mat, t0=None, t1=None, on=None, knee=True, strapmat="leather", rimtrim=0.0, d=0.004, rimmat=None, ridge=0.006, span=100, point=0.0):
    """Shin plates with a ridge, a cup over the knee, and straps behind."""
    F = f.lower(0.014, 0.03); kn, an = f.L["knee"], f.L["ankle"]; t0 = kn + 0.075 if t0 is None else t0; t1 = an - 0.02 if t1 is None else t1; r = []
    for k in "lr":
        L = f.leg[k]; u, v = np.meshgrid(np.linspace(-1, 1, 15), np.linspace(0, 1, 18)); d2 = d + 0.006 * smooth_step(0.55, 0.9, v); T = lerp(t0, t1, v) + (1 - np.abs(u)) * (-0.02 - point) * (1 - v) + np.abs(u) ** 2 * 0.012 * v; a = u * span * lerp(0.95, 0.8, v)
        P = f.over(on, L, T, a, F, d2, 3) if on else f.lay(L, T, a, d2, F); P = P + F.grad(P) * (ridge * np.exp(-(u / 0.16) ** 2) * np.sin(np.clip(v + 0.15, 0, 1) * np.pi) ** 0.5)[..., None]; pl = plate(P, 0.0025, mat, 0.0026, rimmat, rimtrim, out=V3(0, -1, 0)); r += pl
        for q in (0.2, 0.78):
            r += [strap(f, f.lay(L, lerp(t0, t1, q), np.linspace(75, 285, 9), 0.012, F), F, 0.018, 0.003, strapmat, on=on, up=0.001, n=14)]
        if knee:
            u, v = np.meshgrid(np.linspace(-1, 1, 13), np.linspace(-1, 1, 11)); rr = np.sqrt(u * u + v * v); s1 = np.where(rr > 0, np.maximum(np.abs(u), np.abs(v)) / np.maximum(rr, 1e-6), 1); u2, v2 = u * s1, v * s1
            P = f.over(on, L, kn + v2 * 0.062 - 0.004, u2 * 62, F, d + 0.005, 1) if on else f.lay(L, kn + v2 * 0.062, u2 * 62, d + 0.005, F); P = P + F.grad(P) * (0.014 * (1 - np.clip(u2 ** 2 + v2 ** 2, 0, 1)) + 0.004 * np.exp(-(u2 / 0.18) ** 2))[..., None]; r += plate(P, 0.0025, mat, 0.0028, rimmat, rimtrim, out=V3(0, -1, 0))
            r += [strap(f, f.lay(L, kn - 0.012 + 0 * np.arange(9), np.linspace(58, 302, 9), 0.012, F), F, 0.016, 0.003, strapmat, on=on, up=0.001, n=14)]
    return r


# ---- hands ----------------------------------------------------------------------------------------------------------

FINGERS = ("index", "middle", "ring", "pinky", "thumb")


def gloves(o, f, mat="leather", cuff=0.05, d=0.0020, open_=False, trim=0.0, flare=0.006, cuffmat=None, cuffh=None, band=None):
    """Gloves cut from the hand's own skin, so the fingers bend with it. open_: cut off past the knuckles."""
    P, T = f.b["P"], f.b["T"]; J = f.bone; wr = f.L["wrist"]; r = []; F = f.soft(0.008)
    for k, sg in (("l", 1), ("r", -1)):
        t = f.arm[k].where(P)[0]; m = (P[:, 0] * sg > 0.3) & (t > wr - 0.028); s = Surf(P, T[m[T].all(1)], mat=mat); s.compact(); N = s.normals(); g = f.raw.grad(s.P)
        if (N * g).sum() < 0:
            s.flip(); N = -N
        s.P = s.P + N * d; s.smooth(2, 0.5); N = s.normals(); s.P = s.P + N * 0.0008
        if open_:
            c = np.full(len(s.P), 9.0)
            for q in FINGERS:
                a, b = J[f"{q}_01_{k}"], J[f"{q}_02_{k}"]; e = J[f"{q}_03_{k}"]; l = np.linalg.norm(b - a); x = unit(b - a); p = (s.P - a) @ x; far = np.minimum(np.linalg.norm(s.P - a - np.clip(p, 0, l)[:, None] * x, axis=1), np.linalg.norm(s.P - (b + e) / 2, axis=1)); cut = l * (0.62 if q != "thumb" else 1.0)
                c = np.where(far < 0.017, np.minimum(c, cut - p), c)
            near = c; s2 = clip(s, near); s2.mat = mat; s = s2
        s = thin_out(s, 5200); c = s.P[s.F].mean(1); n = s.normals()[s.F].mean(1); pm = np.cross(unit(J[f"middle_01_{k}"] - J["hand_" + k]), unit(J[f"index_01_{k}"] - J[f"pinky_01_{k}"])); pat(s, (n @ pm > 0).astype(int), -f.arm[k].where(s.P)[0]); s.soft = 1; r.append(s)
        if open_:
            r += [x for x in o.hem(s, F, 0.005, 0.0034, step=0.007, inset=0.2, soft=1, which=lambda c, q: f.arm[k].where(c[None])[0][0] > wr + 0.03)]
        # the cuff over the wrist
        a = np.arange(32) / 32 * 360; tm = np.linspace(wr + 0.006, wr - cuff, 7)[:, None]; v = np.linspace(0, 1, 7)[:, None]; P2 = f.lay(f.arm[k], np.broadcast_to(tm, (7, 32)), np.tile(a, (7, 1)), 0.0052 + flare * v ** 1.5 + 0.0012 * np.sin(np.radians(a * 5)) * np.exp(-((v - 0.2) / 0.2) ** 2), F)
        q = grid(P2[::-1], True, cuffmat or mat, trim=trim, soft=2); r += [q, *o.hem(q, F, 0.007, 0.004, trim=trim, step=0.012)]
        if band:
            r += belt(f, F, wr - 0.012, 0.007, 0.018, 0.0028, band, "brass", limb=f.arm[k], n=30, at=200, tail=0.03, on=[q])
    return r


def thin_out(s, tris):
    """Fewer triangles, the shape kept."""
    import bpy
    n = len(s.tris())
    if n <= tris:
        return s
    from tailor import to_blender
    me, _ = to_blender(s); ob = bpy.data.objects.new("d", me); bpy.context.scene.collection.objects.link(ob); m = ob.modifiers.new("d", "DECIMATE"); m.ratio = tris / n
    e = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); e.calc_loop_triangles(); P = np.empty(len(e.vertices) * 3); e.vertices.foreach_get("co", P); T = np.empty(len(e.loop_triangles) * 3, np.int32); e.loop_triangles.foreach_get("vertices", T)
    o = Surf(P.reshape(-1, 3), T.reshape(-1, 3), mat=s.mat, sharp=s.sharp, soft=s.soft); ob.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh_clear(); bpy.data.objects.remove(ob); return o


def bracer(o, f, mat, t0=None, t1=None, d=0.0055, span=140, on=None, rim=0.0024, rimmat=None, rimtrim=0.0, thick=0.0025, ridge=0.0, lace="rope", straps=0, strapmat="leather", rigid=True, flare=0.006, buckle="brass"):
    """A guard round the forearm, open along the inside and laced or strapped shut."""
    F = f.soft(0.010); wr = f.L["wrist"]; t0 = f.L["elbow"] + 0.055 if t0 is None else t0; t1 = wr - 0.012 if t1 is None else t1; r = []
    for k in "lr":
        L = f.arm[k]; u, v = np.meshgrid(np.linspace(-1, 1, 19), np.linspace(0, 1, 9)); T = lerp(t0, t1, v) - 0.010 * np.cos(u * np.pi / 2) * (1 - v); a = 90 + u * span; e = flare * ((1 - v) ** 2 + 0.4 * v ** 4) + ridge * np.exp(-(u / 0.13) ** 2) * np.sin(np.clip(v, 0.05, 0.95) * np.pi)
        P = (f.over(on, L, T, a, F, d, 2) if on else f.lay(L, T, a, d, F)); P = P + F.grad(P) * e[..., None]; r += plate(P, thick, mat, rim, rimmat, rimtrim, out=V3(1 if k == "l" else -1, 0, 0.5), rigid=rigid, **({} if rigid else {"soft": 2}))
        gap = 360 - 2 * span
        if lace and gap > 20:
            r += globals()["lace"](o, f, [grid(P)], L, lerp(t0, t1, np.linspace(0.08, 0.92, 6)), 90 + span - 6, 90 + span + gap + 6, F, thick + 0.001, 0.0016, lace)
        for i in range(straps):
            r += belt(f, F, lerp(t0, t1, 0.22 + 0.56 * i / max(straps - 1, 1)), d, 0.017, 0.0026, strapmat, buckle, limb=L, n=30, at=250, tail=0.03, on=r[-2:] if False else None or [Surf(P.reshape(-1, 3), grid(P).F)], up=thick)
    return r


# ---- trunk ----------------------------------------------------------------------------------------------------------

def tunic(o, f, mat, hem, neck=(0.085, 0.0, 0.05), sleeve=None, under=(), belt=None, loose=0.018, ease=(1.0, 1.12), thin=0.007, h=0.015, ragged=None, arm=(0.012, 0.012), cuff=0.007, steps=90, seed=4, F=None, hold=0.0165, front=None, hems=True, slim=0.0, back=0.0, trim=0.0, sag=0.016, bell=0.0, hemmat=None):
    """A shirt or vest, worn over what is under it. hem: a height (or a function of points); sleeve: metres down the arm,
    or None for bare arms; belt: the height it is tied at; front: how far apart it stands open below its neck cut; sag: how
    far beyond its cut the cloth may hang from the body; bell: more than that toward the sleeves' ends."""
    F = f.seat(F or f.soft(0.018)); w = f.waist if belt is None else belt; zs = f.bone["upperarm_l"][2]; hm = hem if callable(hem) else (lambda P: np.full(len(P), hem))
    arms = (lambda P: f.arm_side(P, *arm)) if sleeve is None else (lambda P: np.maximum(f.arm_side(P, -0.02, 0.03), np.where(np.abs(P[:, 0]) > f.pit[0] - 0.03, f.along(P, sleeve), -1)))
    k = [lambda P: P[:, 2] - (rags(P, hm(P) + ragged[0] * 0.6, *ragged, seed) if ragged else hm(P)), arms, lambda P: f.neck(P, *neck)]
    if front is not None:
        k.append(lambda P: np.where(P[:, 1] < 0.02, np.abs(P[:, 0]) - front, 9))
    t = f.shell(F, loose, h, k, mat, holes=0.15); z = t.P[:, 2]; ta = f.t(t.P, "arm"); onarm = f.arm_side(t.P, 0.0, 0.02) < 0; pin = (f.neck(t.P, neck[0]) < 0.03) & (z > zs - 0.06) | (np.zeros(len(z), bool) if sleeve is not None else f.arm_side(t.P, *arm) < 0.006)
    hd = np.where((np.abs(z - w) < 0.018) & ~onarm, hold, 9.0) if belt is not None else np.full(len(z), 9.0)
    if sleeve is not None and cuff:
        hd = np.where(onarm & (ta > sleeve - 0.03), cuff, hd)
    ez = 1.0 + (ease[1] - 1) * np.where(onarm, 1.0, smooth_step(zs - 0.04, w + 0.05, z)); G = np.tile(V3(0, 0, 1), (len(z), 1))
    for q, sg in (("l", 1), ("r", -1)):
        m = onarm & (t.P[:, 0] * sg > 0); G[m] = f.arm[q].frame(ta[m])[1]
    el = np.where(onarm, max(ease[0], 1.05) if sleeve else 1.0, ease[0]); most = np.where(onarm, loose + sag + bell * smooth_step(0.30, 0.55, ta), np.where(z > w - 0.02, loose + sag * 1.4, 9.0)); drape(t, F, f.clear(list(under), F, thin) if under else thin, (el, ez), grain=G, pin=pin, hold=hd, steps=steps, inner=8, seed=seed, g=6, most=most if not under or thin < loose + sag else None)
    if len(under):
        f.sink(under, [t], F)
    o.trunk_pattern(t); t.soft = 3; r = [t]
    if hems:
        r += o.hem(t, F, mat=hemmat or mat, trim=trim, which=(lambda c, q: c[2] > w or not ragged))
    return r


def skirt(o, f, mat, top, end, a0=0.0, a1=360.0, flare=0.10, under=(), F=None, up=0.004, full=1.12, h=0.017, steps=100, seed=2, hem=True, ragged=0.0, trim=0.0, thin=0.008, pleat=0.0, gap=0.0035, trimhem=0.0, hemmat=None):
    """Cloth hanging from the waist: from height top to height end, between two angles (0..360 all round)."""
    F = f.seat(F or f.lower(0.02, 0.03)); L = f.torso; round_ = a1 - a0 >= 359.9; m = max(4, int((top - end) / h) + 1); n = int(np.radians(a1 - a0) * 0.19 / h) + 1; a = np.linspace(a0, a1, n, endpoint=not round_); z = np.linspace(top, end, m)[:, None] * np.ones((1, n)); A = np.tile(a, (m, 1))
    P0 = f.over(list(under), L, f.z(z), A, F, up, 1) if under else f.lay(L, f.z(z), A, up, F); C, _, Fr, O = L.frame(f.z(z)); D = Fr * np.cos(np.radians(A))[..., None] + O * np.sin(np.radians(A))[..., None]; r = ((P0 - C) * D).sum(-1); r = np.maximum.accumulate(r, 0)
    rt = r[0]; r = np.maximum(r, rt + (top - z) * flare); r += pleat * np.sin(np.radians(A) * 22) * smooth_step(0, 0.12, top - z); 
    for _ in range(3):
        r = (np.roll(r, 1, 1) + 2 * r + np.roll(r, -1, 1)) / 4 if round_ else r
    P = C + D * r[..., None]; s = grid(P, round_, mat, trim=trim); q = s.P[:, 2]; s.own = True
    if (s.normals() * unit(s.P * V3(1, 1, 0))).sum() < 0:
        s.flip()
    guard = None
    if a1 - a0 > 200 and not round_:      # an open coat: each front edge stays on its own side
        c0, fr0, o0, left = C.reshape(-1, 3), Fr.reshape(-1, 3), O.reshape(-1, 3), A.reshape(-1) < (a0 + a1) / 2

        def guard(X):
            d = X - c0; u, v = (d * fr0).sum(1), (d * o0).sum(1); t = np.degrees(np.arctan2(v, u)); to = np.where(left, np.where((t < a0) & (t > -90), a0, t), np.where((t > a1 - 360) & (t < 90), a1 - 360, t)); r_ = np.hypot(u, v); t = np.radians(to)
            return X + fr0 * (r_ * np.cos(t) - u)[:, None] + o0 * (r_ * np.sin(t) - v)[:, None]
    drape(s, F, f.clear(list(under), F, thin, gap) if under else thin, (1.0, full), pin=(q > top - h * 0.6) | (np.zeros(len(q), bool)), steps=steps, inner=8, seed=seed, g=6, guard=guard)
    if ragged:
        x = np.degrees(np.arctan2(s.P[:, 0], -s.P[:, 1])); s2 = clip(s_uv(s), s.P[:, 2] - rags(s.P, end + ragged, ragged, 24, seed, x)); s = s2; s.trim[:] = trim
        c = s.P[s.F].mean(1); lab = np.where(c[:, 1] < 0.0, 0, 1) if round_ or a1 - a0 > 200 else np.zeros(len(c), int); pat(s, lab, s.P[:, 2].copy())
    s.soft = 5; s.keep = skirt_bones(f, top); out = [s]
    if hem and not ragged:
        out += o.hem(s, F, 0.012, 0.0045, trim=trimhem, mat=hemmat); [setattr(x, "soft", 5) for x in out]; [setattr(x, "keep", skirt_bones(f, top)) for x in out]
    return out


def s_uv(s):
    s.UV = None; return s


def skirt_bones(f, top):
    """A skirt follows the hips at its top and each thigh below, as the breeches under it do, and passes from one leg to the
    other across the middle; a long one goes some of the way with the shin. Never a hand."""
    I = {n: i for i, n in enumerate(f.names)}; J = f.bone
    leg = [[i for n, i in I.items() if n.endswith(k) and any(w in n for w in ("thigh", "calf", "foot", "ball", "toe", "knee", "ankle"))] for k in ("_l", "_r")]; no = [i for n, i in I.items() if any(w in n for w in ("hand", "arm", "finger", "thumb", "index", "middle", "ring", "pinky", "wrist", "elbow", "clavicle"))]
    th = [I["thigh_l"], I["thigh_r"]]; sh = [I["calf_l"], I["calf_r"]]; pv = I["pelvis"]; kn = J["calf_l"][2]

    def keep(s, W):
        z = s.P[:, 2]; W = W.copy(); W[:, no] = 0; k = W[:, leg[0]].sum(1) + W[:, leg[1]].sum(1); k = np.clip(k / np.maximum(W.sum(1), 1e-6), 0, 1); k = np.maximum(k, smooth_step(f.crotch + 0.05, f.crotch - 0.03, z)) * smooth_step(top + 0.005, top - 0.05, z); l = smooth_step(-0.052, 0.052, s.P[:, 0]); c = 0.55 * smooth_step(kn + 0.03, kn - 0.10, z); W[:, leg[0]] = 0; W[:, leg[1]] = 0; q = W.sum(1); o = np.zeros_like(W); o[:, pv] = 1; W = np.where(q[:, None] < 1e-3, o, W / np.maximum(q, 1e-6)[:, None]) * (1 - k)[:, None]
        for i, m in ((0, l), (1, 1 - l)):
            W[:, th[i]] += k * m * (1 - c); W[:, sh[i]] += k * m * c
        return W
    return keep


def cuirass(o, f, mat, on, back=True, top=0.045, scoop=0.030, bottom=None, d=0.006, ridge=0.010, belly=0.006, rim=0.0034, rimmat=None, rimtrim=0.0, point=0.03, side=84, shoulder=50, F=None, n=25, m=17, thick=0.003, strapmat="leather", straps=True, breast=0.0):
    """A breastplate and back plate over what is worn: scooped at the neck, cut away at the arms, nipped at the waist, a
    keel down the front. top: metres below the neck; scoop: how much deeper its middle is."""
    F = F or f.soft(0.026); r = []; bz = f.waist - 0.005 if bottom is None else bottom; r = []
    for fr in ((True, False) if back else (True,)):
        u, v = np.meshgrid(np.linspace(-1, 1, n), np.linspace(0, 1, m)); zt = f.torso.pts[0, 2] - top - 0.02 * (not fr) * 0; zb = bz - point * np.exp(-(u / 0.35) ** 2) * fr; edge = lerp(shoulder, side, smooth_step(0.0, 0.42, v) ** 0.8); sc = (scoop if fr else scoop * 0.35) * np.cos(np.clip(np.abs(u) / 0.78, 0, 1) * np.pi / 2) ** 1.4
        fan = np.linspace(30, 95, 66); hz = np.linspace(0, 1, m); lim = np.array([fan[np.r_[f.arm_side(f.lay(f.torso, f.z(lerp(zt, bz, h)), fan + (0 if fr else 180), 0.03, F), 0.002, 0.012) > 0.012, False].argmin() - 1] for h in hz]); lim = np.minimum.accumulate(lim[::-1])[::-1] if False else lim; lim = np.convolve(np.r_[lim[:1], lim, lim[-1:]], [0.25, 0.5, 0.25], "valid"); edge = np.minimum(edge, lim[:, None])
        z = lerp(zt - sc, zb, v); a = u * edge + (0 if fr else 180); P = f.over(on, f.torso, f.z(z), a, F, d, 2); N = F.grad(P); e = belly * smooth_step(0.8, 1.0, v) * 1.6
        if fr:
            e = e + ridge * np.exp(-(u / 0.10) ** 2) * smooth_step(0.05, 0.35, v) * smooth_step(1.05, 0.75, v) + ridge * 0.5 * np.exp(-(u / 0.4) ** 2)
        P = P + N * e[..., None]
        for _ in range(2):
            P[1:-1, 1:-1] = P[1:-1, 1:-1] * 0.5 + (P[:-2, 1:-1] + P[2:, 1:-1] + P[1:-1, :-2] + P[1:-1, 2:]) / 8
        r += plate(P, thick, mat, rim, rimmat, rimtrim, out=V3(0, -1 if fr else 1, 0)); r[-2 if rim else -1].face = P
        if fr:
            A = P
        else:
            B = P
    if straps and back:
        q = [x for x in r]
        for i, sg in ((int(n * 0.86), 1), (int(n * 0.14), -1)):      # over the shoulders
            j = n - 1 - i; a, b = A[1, i], B[1, j]; mid = V3((a[0] + b[0]) / 2, 0, 0); top_ = V3((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, max(a[2], b[2]) + 0.09); r.append(strap(f, [A[2, i], a, (a * 0.45 + top_ * 0.55), top_ - V3(0, 0, 0.02), (b * 0.45 + top_ * 0.55), b, B[2, j]], F, 0.034, 0.004, strapmat, on=on + q, up=0.0005, n=18)); p = A[2, i]; nn = F.grad(p); r.append(rivets(f, [p + nn * 0.008], [nn], 0.007, rimmat or mat))
        for h in (0.62, 0.86):      # at the sides
            for sg in (1, -1):
                k = int(h * (m - 1)); i, j = (n - 2, 1) if sg > 0 else (1, n - 2); a, b = A[k, i], B[k, j]; zz = f.z((a[2] + b[2]) / 2); ang = np.linspace(68, 112, 5) * sg; r.append(strap(f, [a, *f.over(on, f.torso, np.full(5, zz), ang, F, 0.0, 1), b], F, 0.024, 0.0035, strapmat, on=on + q[:2] + q[2:4], up=0.0005, n=12))
    return r


def pauldron(o, f, mat, on, lames=3, d=0.008, puff=0.020, t0=-0.055, first=0.105, each=0.045, span=92, rim=0.0028, rimmat=None, rimtrim=0.0, sides="lr", flare=0.006, F=None, back=0.0, sweep_=0.0, shape=None, thick=0.0026, strapmat="leather"):
    """Shoulder plates: a dome over the joint and lames down the arm, each under the one above."""
    F = F or f.soft(0.022); r = []
    for k in sides:
        L = f.arm[k]; s0 = 1 if k == "l" else -1
        for i in range(lames, -1, -1):
            u, v = np.meshgrid(np.linspace(-1, 1, 17), np.linspace(0, 1, 9 if i == 0 else 5)); a_ = t0 if i == 0 else t0 + first + (i - 1) * each - 0.018; b_ = t0 + first if i == 0 else t0 + first + i * each; sp = span * (1 - 0.05 * i); T = lerp(a_, b_, v) - (0.018 * np.abs(u) ** 2 if i == 0 else 0.010 * np.abs(u) ** 2) * (1 if i else v) + (0.03 * np.abs(u) ** 1.6 * (1 - v) if i == 0 else 0); a = 90 + back + u * sp * (lerp(0.72, 1.0, v ** 0.6) if i == 0 else 1.0)
            P = f.over(on, L, T, a, F, d + 0.0035 * (lames - i), 2); N = F.grad(P); e = puff * np.sin(np.clip(v * 0.85 + 0.12, 0, 1) * np.pi) ** 0.8 * (1 - 0.45 * u ** 2) if i == 0 else puff * 0.45 * (1 - 0.5 * u ** 2) * (1 - 0.18 * i); e = e + flare * v ** 3 * (1 - u ** 4)
            if shape is not None:
                e = e + shape(i, u, v)
            P = P + unit(N + np.array(L.out) * 0.5) * e[..., None]
            for _ in range(2):
                P[1:-1, 1:-1] = P[1:-1, 1:-1] * 0.5 + (P[:-2, 1:-1] + P[2:, 1:-1] + P[1:-1, :-2] + P[1:-1, 2:]) / 8
            q = plate(P, thick, mat, rim, rimmat, rimtrim, out=V3(s0, 0, 1)); r += q; q[0].face = P; q[0].lame = i; q[0].arm = k
            c = [P[len(P) // 2, 1], P[len(P) // 2, -2]]; r.append(rivets(f, [x + F.grad(x) * 0.0035 for x in c], [F.grad(x) for x in c], 0.0045, rimmat or mat))
    return r


def scales(o, f, limb, t0, t1, a0, a1, w=0.026, h=0.036, step=0.62, on=(), F=None, up=0.003, mat="copper_scale", kind="scale", tilt=0.0035, seed=0, lace=None, edge=None, rows=None, jitter=0.05):
    """Rows of real scales (or laced lamellae) over what is worn, each row lying on the one below. a0, a1: angles, or
    functions of t; edge: a test on places, for a cut-away."""
    F = F or f.soft(0.022); rnd_ = np.random.default_rng(seed); fa = lambda q, t: q(t) if callable(q) else q; n = max(1, int(round((t1 - t0) / (h * step)))) if rows is None else rows; T = np.linspace(t0, t1 - h * (1 - step), n) if n > 1 else np.array([t0]); C, D, S, N = [], [], [], []
    for i, t in enumerate(T):
        b0, b1 = fa(a0, t), fa(a1, t); a = np.linspace(b0, b1, 97); P = f.over(list(on), limb, np.full(97, t), a, F, up, 2) if on else f.lay(limb, t, a, up, F); l = np.r_[0, np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))]; full = (b1 - b0) >= 359; k = max(1, int(round(l[-1] / w)) - (0 if full else 1)); x = ((np.arange(k) + (0.5 if i % 2 else 0.0)) / k * l[-1]) if full else np.linspace(w * 0.5, l[-1] - w * 0.5, k) + (0 if kind == "lam" else (w * 0.25 if i % 2 else -w * 0.25)); an = np.interp(x, l, a); c = np.stack([np.interp(x, l, P[:, j]) for j in range(3)], 1); q = np.stack([np.interp(x + 0.004, l, P[:, j]) - np.interp(x - 0.004, l, P[:, j]) for j in range(3)], 1)
        c2 = f.over(list(on), limb, np.full(97, t + h), a, F, up, 2) if on else f.lay(limb, t + h, a, up, F); c2 = np.stack([np.interp(x, l, c2[:, j]) for j in range(3)], 1); s = unit(q); d = unit(c2 - c); m = unit(np.cross(d, s)); g = F.grad(c); m = np.where(((m * g).sum(1) < 0)[:, None], -m, m); C.append(c); D.append(d); S.append(np.cross(m, d) * -1); N.append(m)
    C, D, S, N = map(np.vstack, (C, D, S, N)); 
    if edge is not None:
        e = edge(C); C, D, S, N = C[e], D[e], S[e], N[e]
    return place(C, D, S, N, w, h, tilt, mat, kind, lace, jitter, rnd_)


def place(C, D, S, N, w, h, tilt=0.0035, mat="iron", kind="lam", lace=None, jitter=0.05, rnd_=None):
    """Small plates at C, hanging along D, S across them, N outward. kind: scale, leaf or lam(ella)."""
    rnd_ = rnd_ or np.random.default_rng(0); k = len(C); nq = 0
    if kind == "scale":
        rows_ = np.array([[0, 1.0, 0.0], [0.42, 1.0, 0.5], [0.72, 0.86, 0.85], [0.92, 0.52, 1.0], [1.0, 0.12, 1.02]])
    elif kind == "leaf":
        rows_ = np.array([[0, 0.7, 0.0], [0.35, 1.0, 0.55], [0.65, 0.78, 0.9], [0.88, 0.38, 1.05], [1.0, 0.04, 1.15]])
    else:
        rows_ = np.array([[0, 0.86, 0.0], [0.05, 1.0, 0.15], [0.95, 1.0, 0.9], [1.0, 0.86, 0.95]])
    c3 = np.array([-1, 0, 1.0]); nr = len(rows_); dome = np.array([0, 1.0, 0]) * (0.12 if kind != "lam" else 0.05) * w
    if kind == "leaf":
        dome = np.array([0, 1.0, 0]) * 0.2 * w
    j1, j2, j3 = (rnd_.normal(size=(k, 1, 1)) for _ in range(3)); U = rows_[:, 1][None, :, None] * c3[None, None] * w * 0.5 * (0.985 if kind == "lam" else 1.06); V = rows_[:, 0][None, :, None] * h * (1 + jitter * 0.6 * j1); H = rows_[:, 2][None, :, None] * tilt * (1 + jitter * 3 * j2) + dome[None, None] * (rows_[:, 1][None, :, None] ** 0.5); U = U + V * jitter * 0.6 * j3
    P = C[:, None, None] + S[:, None, None] * U[..., None] + D[:, None, None] * V[..., None] + N[:, None, None] * H[..., None]; P = P.reshape(-1, 3); nq = nr * 3; F0 = np.array([[r_ * 3 + c_, (r_ + 1) * 3 + c_, (r_ + 1) * 3 + c_ + 1, r_ * 3 + c_ + 1] for r_ in range(nr - 1) for c_ in range(2)]); Fq = (F0[None] + (np.arange(k) * nq)[:, None, None]).reshape(-1, 4); uv = np.stack([U + rnd_.uniform(0, 1, (k, 1, 1)), -V + rnd_.uniform(0, 1, (k, 1, 1))], -1) if False else np.stack([np.broadcast_to(U, (k, nr, 3)) + rnd_.uniform(0, 1, (k, 1, 1)), -np.broadcast_to(V, (k, nr, 3)) + rnd_.uniform(0, 1, (k, 1, 1))], -1)
    s = Surf(P, Fq, uv.reshape(-1, 2)[Fq], mat, wear=np.tile((rows_[:, 0][:, None] ** 3 * 0.8 + 0.12 * np.abs(c3)[None]).ravel(), k), sharp=50, rigid=True, group=np.repeat(np.arange(k), len(F0))); s.own = True; ng = s.normals()
    if (ng * np.repeat(N, nq, 0)).sum() < 0:
        s.flip()
    out = [s]
    if lace:      # each lamella's two cords
        L, G = [], []
        for off in (-0.25, 0.25):
            for (v0, v1) in ((0.10, 0.34), (0.66, 0.92)):
                q = np.stack([C + S * (off + e) * w + D * v * h + N * (tilt * (0.9 * v) + 0.0011 + dome[1] * 0.8) for v in (v0, v1) for e in (-0.055, 0.055)], 1); L.append(q)
        q = np.concatenate(L); m = len(q); Fl = np.array([[0, 2, 3, 1]])[None] + (np.arange(m) * 4)[:, None, None]; l = Surf(q.reshape(-1, 3), Fl.reshape(-1, 4), np.tile(np.array([[[0, 0], [0, 0.012], [0.003, 0.012], [0.003, 0]]]), (m, 1, 1)), lace, trim=1.0, rigid=True, group=np.arange(m), sharp=80); l.own = True
        if (l.normals() * np.repeat(np.tile(N, (4, 1)), 4, 0)).sum() < 0:
            l.flip()
        out.append(l)
    return out


# ---- head -----------------------------------------------------------------------------------------------------------

def ball(f, az, el, d, F=None, C=None):
    """Points round the head: az 0 front, 90 its left; el up."""
    C = f.headC if C is None else C; F = F or f.skull(); az, el, d = np.broadcast_arrays(np.asarray(az, float), np.asarray(el, float), np.asarray(d, float)); a, e = np.radians(az), np.radians(el); D = np.stack([np.sin(a) * np.cos(e), -np.cos(a) * np.cos(e), np.sin(e)], -1); return C + D * F.ray(np.broadcast_to(C, D.shape), D, d, 0.4)[..., None]


def bowl(o, f, mat, low, d=0.010, n=44, m=11, rim=0.0034, rimmat=None, rimtrim=0.0, keel=0.0, peak=0.0, thick=0.003, C=None):
    """A helm's bowl: low(az) is how low (degrees) its edge comes at each angle (az -180..180, 0 front)."""
    az = np.arange(n) / n * 360 - 180; lo = low(az); v = np.linspace(0, 1, m)[:, None]; el = 89.0 + (lo - 89.0) * v; dd = d + keel * np.exp(-(np.sin(np.radians(az)) / 0.12) ** 2) * (1 - v) ** 0.3 * 1.0 + peak * np.exp(-((1 - v) / 0.0 if False else (v / 0.22) ** 2)); P = ball(f, np.tile(az, (m, 1)), el, dd, C=C); s = grid(P, True, mat, rigid=True, sharp=50); s.P = s.P + s.normals() * 0; k = len(s.P); top = P[0].mean(0) + V3(0, 0, 0.0004)
    j = np.arange(n); fan = np.stack([j, (j + 1) % n, np.full(n, k), np.full(n, k)], 1); s2 = Surf(np.vstack([s.P, top]), np.vstack([s.F, fan]), np.concatenate([s.UV, np.zeros((n, 4, 2))]), mat, rigid=True, sharp=50, wear=0.15); L = P[-1]; F = f.skull(); s2.own = True
    if (s2.normals()[n * 3] @ unit(s2.P[n * 3] - f.headC)) < 0:
        s2.flip()
    r = [s2]
    if rim:
        r.append(sweep(L, F.grad(L), ring(rim, 6), True, rimmat or mat, trim=rimtrim, wear=0.8, rigid=True, sharp=80))
    s2.edge = L; return r


def curtain(o, f, L, drop, flare=0.35, mat="mail", rows=8, F=None, d=0.012, closed=False, lam=None, lace=None, wave=0.0, hem=True, **kw):
    """What hangs from a helm's edge L: mail, cloth, or (lam=(w, h, rows)) laced plates, clear of the neck and shoulders."""
    F = F or f.soft(0.02); C = f.headC; L = np.asarray(L, float); out = unit((L - C) * V3(1, 1, 0)); m = rows if not lam else lam[2] + 1; v = np.linspace(0, 1, m)[:, None, None]; P = L[None] + (V3(0, 0, -1) + out[None] * flare * v) * v * drop; P = P + out[None] * wave * np.sin(np.arange(len(L)) * 1.9)[None, :, None] * v
    for _ in range(3):
        q = F.at(P); lo = q < d + 0.004 * v[..., 0]; P[lo] = F.project(P[lo], np.broadcast_to(d + 0.004 * v[..., 0], q.shape)[lo], 2)
    if not lam:
        s = grid(P, closed, mat, soft=3, **kw); s.own = True
        if (s.normals().reshape(m, -1, 3)[m // 2, 3] @ out[3]) < 0:
            s.flip()
        return [s] + (o.hem(s, F, 0.007, 0.004) if hem else [])
    w, h, n = lam; r = []
    for i in range(n - 1, -1, -1):
        A, B_ = P[i], P[i + 1]; l = np.r_[0, np.cumsum(np.linalg.norm(np.diff(A, axis=0), axis=1))]; k = int(l[-1] / w); x = (np.arange(k) + 0.5) * l[-1] / k; g = lambda Q: np.stack([np.interp(x, l, Q[:, c]) for c in range(3)], 1); c = g(A); D = unit(g(B_) - c); nn = g(np.tile(out, 1)); S = unit(np.stack([np.interp(x + 0.004, l, A[:, c_]) - np.interp(x - 0.004, l, A[:, c_]) for c_ in range(3)], 1)); N = np.cross(D, S); N = np.where(((N * nn).sum(1) < 0)[:, None], -N, N); N = unit(N); r += place(c + N * 0.0014 * (n - 1 - i), D, np.cross(N, D) * -1, N, w, h, 0.0035, mat, "lam", lace)
    return r


def hood(o, f, mat, d=0.024, reach=0.118, open_=(0.082, 0.118), brow=0.045, peak=0.03, ease=(1.04, 1.08), trim=0.0, lining=None, steps=80, edge=0.0045, seed=3, deep=0.0, fur_=None):
    """A raised hood and the cowl it hangs from: open_ the face opening's half width and half height, brow how far above the
    eyes it comes, peak how far it stands forward, reach how far it covers the shoulders."""
    F = f.closed("hood", f.soft(0.018), 0.05, 0.012); C = f.headC; H = f.bone["head"]; nk = f.bone["neck_01"]; eye = f.b["HP"][:, 2].max() - 0.12; fy = f.b["HP"][:, 1].min(); cz = eye + brow - open_[1]
    face = lambda P: np.where(P[:, 1] < C[1] + 0.03, np.hypot(P[:, 0] / open_[0], np.where(P[:, 2] > cz, (P[:, 2] - cz) / open_[1], (cz - P[:, 2]) / (open_[1] * 1.05))) - 1, 1) * 0.09
    low = lambda P: np.minimum(reach - np.hypot(P[:, 0] * 0.92, (P[:, 1] - nk[1]) * 1.12), P[:, 2] - (nk[2] - 0.17)) if True else 0
    s = f.shell(F, d, 0.012, [lambda P: np.where(P[:, 2] > nk[2] - 0.02, np.maximum(low(P), P[:, 2] - nk[2] - 0.04), low(P)), face], mat, holes=0.20); q = s.P; up = smooth_step(H[2] - 0.05, H[2] + 0.06, q[:, 2]); fwd = np.clip((C[1] + 0.03 - q[:, 1]) / 0.12, 0, 1.2); q[:, 1] -= peak * up * fwd ** 1.5; q[:, 2] += peak * 0.25 * up * smooth_step(0.0, 1.0, fwd); bk = np.clip((q[:, 1] - C[1]) / 0.1, 0, 1); q[:, 1] += deep * bk * up; q[:, 2] += deep * 0.3 * bk * up
    fr = np.abs(face(q)) < 0.012; pin = (q[:, 2] > H[2] - 0.02) & ((face(q) < 0.03) | (q[:, 2] > C[2] + 0.06)); drape(s, F, lambda X: 0.010 + 0.009 * smooth_step(H[2] - 0.05, H[2] + 0.03, X[:, 2]), ease, pin=pin, steps=steps, inner=8, seed=seed, g=5); c = s.P[s.F].mean(1); pat(s, (c[:, 0] > 0).astype(int), s.P[:, 2].copy()); s.trim[:] = trim; s.soft = 4; r = [s, *o.hem(s, F, 0.012, edge * 1.4, lining, trim=trim, step=0.014)]
    if fur_:
        lp = min(s.loops(), key=lambda q: s.P[q][:, 1].mean()); L, _ = even(s.P[lp], 0.010, True); r += fur(f, L, unit(L - V3(0, C[1] + 0.05, cz)), unit((L - V3(0, C[1], cz)) * V3(1, 0, 1)) + V3(0, 0.15, 0), 0.034, 0.009, fur_, per=6, spread=0.007, seed=9, lift=0.6)
    for x in r:
        x.inside = True
    return r


def fur(f, P, N, D, length=0.05, width=0.014, mat="fur", per=1, spread=0.012, seed=0, lift=0.35, curl=0.25, F=None, trim=0.0, taper=0.12):
    """Locks of fur at points: each a curved, pointed tuft leaning along D."""
    r = np.random.default_rng(seed); P = np.repeat(np.asarray(P, float), per, 0); N = np.repeat(np.broadcast_to(N, (len(P) // per, 3)), per, 0); D = np.repeat(np.broadcast_to(D, (len(P) // per, 3)), per, 0); k = len(P); N = unit(N); T = unit(D - (D * N).sum(1, keepdims=True) * N + r.normal(size=(k, 3)) * 0.22); S = np.cross(N, T); P = P + (T * r.normal(size=(k, 1)) + S * r.normal(size=(k, 1))) * spread
    l = length * r.uniform(0.7, 1.25, (k, 1)); w = width * r.uniform(0.6, 1.3, (k, 1)); v = np.array([0, 0.35, 0.72, 1.0]); wd = np.array([0.8, 1.0, 0.6, taper]); up = lift * r.uniform(0.6, 1.4, (k, 1)); pts = []
    for i in range(4):
        c = P + T * l * v[i] + N * l * up * (np.sin(v[i] * 2.2) * 0.55) - N * l * curl * v[i] ** 2 * 0.35 + S * l * 0.12 * np.sin(v[i] * 3) * r.choice([-1, 1], (k, 1)); pts += [c - S * w * wd[i] * 0.5, c + N * w * wd[i] * 0.38, c + S * w * wd[i] * 0.5]
    V = np.stack(pts, 1).reshape(-1, 3); F0 = np.array([[i * 3 + j, (i + 1) * 3 + j, (i + 1) * 3 + j + 1, i * 3 + j + 1] for i in range(3) for j in range(2)]); Fq = (F0[None] + (np.arange(k) * 12)[:, None, None]).reshape(-1, 4); u = np.stack([np.tile(np.array([0, 0.5, 1.0]), 4)[None] * w + r.uniform(0, 1, (k, 1)), -np.repeat(v, 3)[None] * l + r.uniform(0, 1, (k, 1))], -1).reshape(-1, 2)
    s = Surf(V, Fq, u[Fq], mat, trim=trim, wear=np.tile(np.repeat(v ** 2 * 0.8, 3), k), sharp=75, rigid=True, group=np.repeat(np.arange(k), 6)); s.own = True; side = np.tile(np.array([-0.5, 0, 0.5]), 4)[None, :, None] * np.repeat(S, 12, 0).reshape(k, 12, 3); s.nrm = unit((np.repeat(N, 12, 0).reshape(k, 12, 3) + side + np.repeat(T, 12, 0).reshape(k, 12, 3) * np.repeat(v, 3)[None, :, None] * 0.35).reshape(-1, 3))
    if (s.normals() * np.repeat(N, 12, 0)).sum() < 0:
        s.flip()
    return [s]


def spots(s, step, keep=None, seed=0):
    """Places spread evenly over a surface, with its normals."""
    r = np.random.default_rng(seed); T = s.tris(); A = np.linalg.norm(np.cross(s.P[T[:, 1]] - s.P[T[:, 0]], s.P[T[:, 2]] - s.P[T[:, 0]]), axis=1) / 2; n = int(A.sum() / step ** 2 * 3); i = r.choice(len(T), n, p=A / A.sum()); a, b = r.random((2, n)); f = a + b > 1; a[f], b[f] = 1 - a[f], 1 - b[f]; w = np.stack([1 - a - b, a, b], 1); P = (s.P[T[i]] * w[..., None]).sum(1); N = unit((s.normals()[T[i]] * w[..., None]).sum(1)); ok = []; seen = {}
    for j, p in enumerate(P):
        c = tuple((p // step).astype(int)); near = [q for x in (-1, 0, 1) for y in (-1, 0, 1) for z in (-1, 0, 1) for q in seen.get((c[0] + x, c[1] + y, c[2] + z), ())]
        if all(((P[q] - p) ** 2).sum() > step ** 2 for q in near):
            seen.setdefault(c, []).append(j); ok.append(j)
    P, N = P[ok], N[ok]
    if keep is not None:
        m = keep(P); P, N = P[m], N[m]
    return P, N


def cape(o, f, mat, on, z0=None, end=0.45, half=70, flare=0.20, ragged=0.0, seed=5, trim=0.0, full=1.15, a0=None, a1=None, up=0.006, h=0.02, steps=130, hem=True, gather=0.0, gap=0.010):
    """A cloak from the shoulders down the back: from height z0 to height end, half degrees to each side of the spine."""
    F = f.soft(0.03); L = f.torso; z0 = f.bone["neck_01"][2] - 0.035 if z0 is None else z0; a0 = 180 - half if a0 is None else a0; a1 = 180 + half if a1 is None else a1; m = int((z0 - end) / h) + 1; n = int(np.radians(a1 - a0) * 0.24 / h) + 1; a = np.linspace(a0, a1, n); z = np.linspace(z0, end, m)[:, None] * np.ones((1, n)); A = np.tile(a, (m, 1)); P0 = f.over(list(on), L, f.z(np.maximum(z, f.crotch + 0.02)), A, F, up, 2) if on else f.lay(L, f.z(np.maximum(z, f.crotch + 0.02)), A, up, F); C, _, Fr, O = L.frame(f.z(z)); D = Fr * np.cos(np.radians(A))[..., None] + O * np.sin(np.radians(A))[..., None]; r = np.maximum.accumulate(((P0 - C) * D).sum(-1), 0); r = np.maximum(r, r[0] + (z0 - z) * flare); r += 0.010 * np.sin(np.radians(A - 180) * 9) * smooth_step(0.05, 0.4, z0 - z); P = C + D * r[..., None]; s = grid(P, False, mat, trim=trim); s.own = True
    if (s.normals() * unit(D.reshape(-1, 3))).sum() < 0:
        s.flip()
    coats = [q for q in on or [] if getattr(q, "keep", None) is not None]; Fl = f.lower(0.02, 0.03); both = FD.Field(np.minimum(F.a, Fl.a), F.org); drape(s, both, f.clear(list(on), both, gap, 0.008) if on else 0.010, (1.0, full), pin=s.P[:, 2] > z0 - h * 0.6, steps=steps, inner=8, seed=seed, g=6, guard=f.outside(coats, C.reshape(-1, 3), gap) if coats else None)
    if ragged:
        s = clip(s_uv(s), s.P[:, 2] - rags(s.P, end + ragged, ragged, 14, seed, np.degrees(np.arctan2(s.P[:, 0], -s.P[:, 1])))); s.trim[:] = trim; pat(s, np.zeros(len(s.F), int), s.P[:, 2].copy())
    over = any(getattr(q, "keep", None) is not None for q in on); s.soft = 5 if over else 10; I = {q: i for i, q in enumerate(f.names)}; sp = [I[q] for q in ("spine_05", "spine_04", "spine_03", "spine_02", "spine_01", "pelvis")]; zs = np.array([f.bone[q][2] for q in ("spine_05", "spine_04", "spine_03", "spine_02", "spine_01", "pelvis")])

    def keep(s_, W):      # hangs from the shoulders: the spine's bones by height, the thighs a little at its foot
        o_ = np.zeros_like(W); q = np.clip(s_.P[:, 2], zs[-1] - 0.02, zs[0]); x = np.interp(-q, -zs, np.arange(6.0)); i = np.minimum(x.astype(int), 4); w = x - i; j = np.arange(len(q)); o_[j, np.array(sp)[i]] += 1 - w; o_[j, np.array(sp)[i + 1]] += w; k = smooth_step(f.crotch + 0.06, f.crotch - (0.03 if over else 0.22), s_.P[:, 2]) * (1.0 if over else 0.80); l = smooth_step(-0.052, 0.052, s_.P[:, 0]) if over else smooth_step(-0.12, 0.12, s_.P[:, 0]); c = (0.55 if over else 0.42) * smooth_step(f.bone["calf_l"][2] + (0.03 if over else 0.05), f.bone["calf_l"][2] - (0.10 if over else 0.15), s_.P[:, 2]); o_ *= (1 - k)[:, None]; o_[:, I["thigh_l"]] += k * l * (1 - c); o_[:, I["thigh_r"]] += k * (1 - l) * (1 - c); o_[:, I["calf_l"]] += k * l * c; o_[:, I["calf_r"]] += k * (1 - l) * c; return o_
    # (over a coat it goes with the legs just as the coat's skirt does, or a long stride has the coat come through it)
    s.keep = keep; out = [s]
    if hem and not ragged:
        out += o.hem(s, both, 0.012, 0.0045, trim=trim); [(setattr(q, "keep", keep), setattr(q, "soft", s.soft)) for q in out]
    return out


def tube(f, pts, r0, r1, mat, k=8, n=12, bump=None, rigid=True, **kw):
    """A horn, branch or spike: a curve through pts, thick r0 to r1."""
    P = np.asarray(pts, float); d = np.r_[0, np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))]; t = np.linspace(0, 1, n); Q = np.stack([np.interp(t * d[-1], d, P[:, c]) for c in range(3)], 1); Q = soften(Q, 4); s = lerp(r0, r1, t); s = s if bump is None else s * (1 + bump(t)); q = rope(Q, 1.0, mat, k=k, taper=s, rigid=rigid, **kw); q.wear = np.r_[np.repeat(t ** 2 * 0.6, k), np.zeros(len(q.P) - n * k)]; q.UV = q.UV * np.array([r0 * 1.0, 1.0]); return q


def shard(c, d, l, r, mat, k=6, seed=0, base=0.35, **kw):
    """A crystal: a prism along d with a cut point, faces flat."""
    g = np.random.default_rng(seed); d = unit(np.asarray(d, float)); u = unit(np.cross(d, V3(0.31, 0.2, 0.93))); w = np.cross(d, u); a = np.arange(k) / k * 2 * np.pi + g.uniform(0, 1); rr = r * g.uniform(0.78, 1.15, k); R = np.cos(a)[:, None] * u + np.sin(a)[:, None] * w; rows = [c + R * (rr * 0.8)[:, None] - d * l * 0.04, c + R * rr[:, None] + d * l * base, c + R * (rr * g.uniform(0.45, 0.8, k))[:, None] + d * (l * g.uniform(0.66, 0.84, k))[:, None], np.repeat((c + d * l)[None], k, 0) + R * r * 0.03]; s = grid(np.array(rows), True, mat, rigid=True, sharp=12, wear=np.repeat([0.0, 0.1, 0.5, 0.9], k + 1), **kw); s.own = True; s.UV = s.UV + g.uniform(0, 1, 2)
    if (s.normals()[k + 2] @ R[1]) < 0:
        s.flip()
    return s


# ---- for the land sets ----------------------------------------------------------------------------------------------

def run(f, surfs, limb, T, A, F, r=0.0016, mat="cord_trim", up=0.0012, k=5, soft=2, **kw):
    """A raised line (stitching, wire, a glowing seam) over what is worn, through (T, A) places."""
    T, A = np.asarray(T, float), np.asarray(A, float); P = f.over(surfs, limb, T, A, F, up, 1) if surfs else f.lay(limb, T, A, up + 0.004, F); return rope(P, r, mat, soft=soft, k=k, **kw)


def path(pts, n):
    """n even places along a bent line of (t, angle) pairs."""
    q = np.asarray(pts, float); k = np.linspace(0, len(q) - 1, n); return np.interp(k, np.arange(len(q)), q[:, 0]), np.interp(k, np.arange(len(q)), q[:, 1])


def collar(o, f, mat, h=0.075, open_=24, flare=0.30, up=0.010, on=(), F=None, thick=0.003, rim=0.003, rimmat=None, trim=0.0, rimtrim=0.0, back=1.25, drop=0.030, dip=0.4, soft=6, wave=0.0, seat=0.030):
    """A standing collar: open in front, higher behind, leaning away from the neck."""
    F = F or f.soft(0.016); a = np.linspace(open_, 360 - open_, 45); nk = f.bone["neck_01"]; c = np.cos(np.radians(a)); z0 = nk[2] - seat - drop * c; C = np.stack([0 * a, 0 * a + nk[1] + 0.004, z0], 1); D = np.stack([np.sin(np.radians(a)), -c, 0 * a], 1); r0 = F.ray(C, D, up, 0.25)
    if len(on):
        from mathutils.bvhtree import BVHTree
        V, T, n = [], [], 0
        for q in on:
            V.append(q.P); T.append(q.tris() + n); n += len(q.P)
        T = np.vstack(T); ok = (T[:, 0] != T[:, 1]) & (T[:, 1] != T[:, 2]) & (T[:, 0] != T[:, 2]); b = BVHTree.FromPolygons(np.vstack(V).tolist(), T[ok].tolist())
        for i in range(len(a)):
            x = b.ray_cast((C[i] + D[i] * (r0[i] + 0.06)).tolist(), (-D[i]).tolist(), 0.06)
            if x[0] is not None:
                r0[i] = max(r0[i], r0[i] + 0.06 - x[3] + 0.002)
    r0 = soften(np.stack([r0, r0, r0], 1), 3)[:, 0]; v = np.linspace(0, 1, 8)[:, None]; H = h * lerp(1.0, back, (1 - c) / 2) * (1 - dip * np.exp(-((np.minimum(a - open_, 360 - open_ - a)) / 20) ** 2)); P = C + D * (r0 + H * flare * v ** 1.4 + wave * np.sin(np.radians(a * 7)) * v ** 2)[..., None] + V3(0, 0, 1) * (H * v)[..., None]; q = plate(P[::-1], thick, mat, rim, rimmat, rimtrim, out=V3(0, 1, 0), rigid=False, soft=soft); q[0].trim[:] = trim; q[0].top = P[-1]; q[0].dirs = unit(D * flare + V3(0, 0, 1)); q[0].ang = a; q[0].stand = P; return q


def strips(o, f, mat, top, end, A, w, under=(), F=None, up=0.004, flare=0.12, shape=None, dome=0.10, m=12, trim=0.0, ripple=0.0, seed=0, jitter=0.0, tip=0.0, hips=True):
    """Separate strips hanging from the waist: leather, leaves, kelp. A: their middle angles; shape(v): their width."""
    F = F or f.lower(0.02, 0.03); L = f.torso; A = np.asarray(A, float); n = len(A); rr = np.random.default_rng(seed); z = np.linspace(top, end, m)[:, None] * np.ones((1, n)); e = rr.uniform(-1, 1, n) * jitter; z = top + (z - top) * (1 + e); zq = np.maximum(z, f.crotch - 0.30); P0 = f.over(list(under), L, f.z(zq), np.tile(A, (m, 1)), F, up, 0) if under else f.lay(L, f.z(zq), np.tile(A, (m, 1)), up, F); C, _, Fr, O = L.frame(f.z(z)); a = np.radians(A); D = Fr * np.cos(a)[None, :, None] + O * np.sin(a)[None, :, None]; r = np.maximum.accumulate(((P0 - C) * D).sum(-1), 0); r = np.maximum(r, r[0] + (top - z) * flare) + np.arange(n)[None] % 2 * 0.0025
    S = np.cross(np.broadcast_to(V3(0, 0, 1), D.shape), D); S = unit(S); v = np.linspace(0, 1, m); wf = np.ones(m) if shape is None else shape(v); out = []
    for i in range(n):
        c = np.array([-1.0, -0.4, 0.4, 1.0]); G = (C[:, i] + D[:, i] * r[:, i, None])[:, None] + S[:, i, None] * (c[None] * w / 2 * wf[:, None])[..., None] + D[:, i, None] * ((1 - c ** 2)[None] * dome * w * wf[:, None] + ripple * np.sin(v * 17 + i * 2 + c[None].T * 1.2).T * v[:, None])[..., None]; G = G + V3(0, 0, -1) * tip * (1 - np.abs(c))[None, :, None] * (v[:, None, None] == 1); s = grid(G, False, mat); s.UV = s.UV + rr.uniform(0, 1, 2); s.wear = np.repeat(v ** 2 * 0.5, 4) + np.tile(np.array([0.5, 0, 0, 0.5]), m); s.trim[:] = trim
        if (s.normals()[5] @ D[1, i]) < 0:
            s.flip()
        out.append(s)
    s = join(*out); s.mat = mat; s.own = True; s.group = None; s.soft = 2; s.keep = skirt_bones(f, top) if hips else None; return [s]


def leaf_shape(v):
    return np.clip(0.55 + 0.75 * np.sin(np.clip(v * 1.25, 0, 1) * np.pi * 0.62), 0, 1) * np.clip((1 - v) / 0.42, 0.03, 1) ** 0.8


def halfmask(o, f, mat, rim=0.0026, rimmat=None, low=-62, high=-3, span=64, nose=0.012, d=0.007, thick=0.0025, ridges=0):
    """A mask over nose, mouth and jaw."""
    F = f.closed("face", f.soft(0.006), 0.016, 0.004); u, v = np.meshgrid(np.linspace(-1, 1, 25), np.linspace(0, 1, 13)); e = lerp(high - 7 * np.abs(u) ** 1.5 + 5 * np.exp(-(u / 0.18) ** 2), low, v); P = ball(f, u * span, e, d + nose * np.exp(-(u / 0.16) ** 2) * np.sin(np.clip(1 - v * 0.9, 0, 1) * np.pi * 0.6) + 0.004 * v + 0.002 * ridges * np.sin(v * np.pi * 6) * (np.abs(u) > 0.2), F); return plate(P, thick, mat, rim, rimmat, out=V3(0, -1, 0))


def ringband(f, az, el, d, w, t, mat, F=None, trim=0.0, **kw):
    """A band round the head at angles el (its own function of az, degrees)."""
    F = F or f.skull(); az = np.asarray(az, float); P = ball(f, az, el(az) if callable(el) else el, d, F); N = F.grad(P); return sweep(P, N, flat(w, t, 0.001), True, mat, rigid=True, trim=trim, wear=0.4, **kw)


def revolve(c, axis, prof, mat, n=20, wob=None, **kw):
    """A shape turned on an axis: prof rows of (radius, along)."""
    ax = unit(np.asarray(axis, float)); u = unit(np.cross(ax, V3(0.31, 0.2, 0.93))); w = np.cross(ax, u); a = np.arange(n) / n * 2 * np.pi; R = np.cos(a)[:, None] * u + np.sin(a)[:, None] * w; P = np.array([c + R * (r * (1 if wob is None else 1 + wob * np.sin(a * 3 + 1.3)))[:, None] + ax * h if wob is not None else c + R * r + ax * h for r, h in prof]); s = grid(P, True, mat, **kw); s.own = True
    return s


def face_out(s, away):
    """Turn a closed shape's faces away from a point."""
    c = s.P[s.F].mean(1); P = s.P[s.F]; n = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0])
    if (n * (c - away)).sum() < 0:
        s.flip()
    return s


def cap_mushroom(c, axis, r, mat="cap", gill="gill", stem=0.0, seed=0, h=0.5, glow=1.0):
    """A mushroom's cap with its glowing gills underneath."""
    g = np.random.default_rng(seed); t = np.linspace(0.02, 1, 9); top = [(r * np.sin(x * np.pi / 2) ** 0.9, r * h * np.cos(x * np.pi / 2)) for x in t]; top += [(r * 1.02, -r * 0.06), (r * 0.95, -r * 0.10)]; s = revolve(c, axis, top, mat, 22, 0.03, rigid=True, sharp=70); face_out(s, c - unit(np.asarray(axis, float)) * r * 0.4); s.wear = np.repeat(np.r_[np.zeros(7), [0.2, 0.5, 0.8, 0.6]], 22)
    b = revolve(c, axis, [(r * 0.95, -r * 0.10), (r * 0.6, r * 0.02), (r * 0.16, r * 0.10)], gill, 22, 0.03, rigid=True, glow=glow); ax = unit(np.asarray(axis, float)); face_out(b, c + ax * r * 2.0); co = b.F % 22; co = np.where((np.ptp(co, axis=1) > 11)[:, None] & (co < 11), co + 22, co); b.UV = np.stack([co / 22 * 0.62, (b.F // 22) * r * 0.4], -1); out = [s, b]
    if stem:
        out.append(tube(None, [c + ax * r * 0.1, c - ax * stem * 0.5 + g.normal(size=3) * stem * 0.1, c - ax * stem], r * 0.17, r * 0.22, "stem", n=5)) 
    return out


def branch(c, d, l, r, mat, seed=0, depth=3, spread=0.75, up=0.15, k=6, taper=0.62):
    """A coral's arm: forks, each thinner."""
    g = np.random.default_rng(seed); out = []

    def grow(c, d, l, r, n):
        d = unit(d + V3(0, 0, up)); m = c + d * l * 0.5 + g.normal(size=3) * l * 0.10; e = c + d * l + g.normal(size=3) * l * 0.12; out.append(tube(None, [c, m, e], r, r * taper * (1 if n else 0.7), mat, k=k, n=5, bump=lambda t: 0.10 * np.sin(t * 19 + seed)))
        if n:
            for _ in range(2 if n < depth or depth < 3 else 3):
                grow(e, unit(d + g.normal(size=3) * spread), l * g.uniform(0.6, 0.85), r * taper, n - 1)
        else:
            out.append(revolve(e, d, [(r * 0.1, r * 0.7), (r * 0.62, r * 0.35), (r * 0.6, -r * 0.2)], mat, k, rigid=True)); face_out(out[-1], e - d * r)
    grow(np.asarray(c, float), np.asarray(d, float), l, r, depth); s = join(*[q for q in out]); s.group = None; s.rigid = True; s.own = True; s.mat = mat; return s


def one(*S):
    """Parts of one stuff as one rigid thing."""
    s = join(*S); s.group = None; s.rigid = True; s.own = True; return s


def ribs(f, on, F, zs, mat="bone", r=0.0065, a1=78, bow=0.030, sternum=True):
    """A cage of ribs laid over the chest."""
    out = []; z0 = np.asarray(zs, float)
    for i, z in enumerate(z0):
        for sg in (1, -1):
            u = np.linspace(0, 1, 13); a = lerp(3.5, a1 * (1 - 0.05 * i), u) * sg; h = z + 0.012 * np.sin(u * np.pi) - bow * u ** 1.6 * (1 if i < len(z0) - 1 else -0.3); P = f.over(on, f.torso, f.z(h), a, F, 0.0, 2); P = P + F.grad(P) * (r * 0.8 + 0.010 * np.sin(u * np.pi))[:, None]; q = rope(P, r, mat, k=7, taper=np.r_[1.25, np.linspace(1.1, 0.9, 10), 0.75, 0.42], soft=4); q.wear = np.full(len(q.P), 0.25); out.append(q)
    if sternum:
        h = np.linspace(z0[0] + 0.022, z0[-1] - 0.030, 9); P = f.over(on, f.torso, f.z(h), 0 * h, F, 0.0, 1); P = P + F.grad(P) * r * 1.1; out.append(sweep(P, F.grad(P), ring(r * 1.5, 8) * [1.5, 0.8], False, mat, scale=np.r_[1.25, 1.1, np.tile([0.85, 1.05], 3), 0.5], soft=4, wear=0.3))
    return out


def disc(c, n, r, mat, t=0.004, rays=0, k=40, up=(0, 0, 1), raymat=None):
    """A round boss facing n, with rays struck round its edge."""
    n = unit(np.asarray(n, float)); s = revolve(c, n, [(r * 0.02, t * 1.5), (r * 0.30, t * 1.45), (r * 0.36, t * 0.9), (r * 0.80, t * 0.7), (r * 0.86, t * 1.2), (r * 0.97, t * 1.1), (r, t * 0.4), (r * 0.98, -t * 0.3)], mat, k, rigid=True, sharp=35, wear=np.repeat([0, 0.3, 0.1, 0.1, 0.7, 0.8, 0.8, 0.2], k + 1)); face_out(s, c - n * r); out = [s]; u = unit(np.cross(np.asarray(up, float), n)); w = np.cross(n, u)
    for i in range(rays):
        a = i / rays * 2 * np.pi; d = u * np.sin(a) + w * np.cos(a); q = np.cross(n, d); l = r * (0.42 if i % 2 else 0.26); b = r * 0.98; G = np.array([[c + d * b - q * r * 0.09, c + d * b + n * t * 0.7, c + d * b + q * r * 0.09], [c + d * (b + l * 0.6) - q * r * 0.05, c + d * (b + l * 0.6) + n * t * 0.6, c + d * (b + l * 0.6) + q * r * 0.05], [c + d * (b + l) - q * 0.0003, c + d * (b + l) + n * t * 0.2, c + d * (b + l) + q * 0.0003]]); g = grid(G, False, raymat or mat, rigid=True, wear=0.4, sharp=20); g.own = True
        if (g.normals()[4] @ n) < 0:
            g.flip()
        out.append(g)
    return out


def shoulder_spots(f, on, k, T, A, F, up=0.0):
    """Places on a shoulder and the way out from it: metres down the arm, degrees round it (90 is up)."""
    P = f.over(on, f.arm[k], np.asarray(T, float), np.asarray(A, float), F, up, 0); return P, F.grad(P)


def mantle(o, f, on, pelt, hair, low=0.030, back=0.045, reach=0.055, neck=0.086, length=0.056, width=0.0105, step=0.0145, per=3, lift=0.38, seed=2, drop=0.55, gap=0.018, F=None):
    """A pelt over the shoulders: how far below the joints it comes in front and behind, and down the arm."""
    F = F or f.soft(0.018); J = f.bone; zs = J["upperarm_l"][2]; m = f.shell(f.soft(0.024), 0.021, 0.014, [lambda P: np.minimum(np.minimum(P[:, 2] - (zs - low - back * smooth_step(-0.05, 0.055, P[:, 1])), f.arm_side(P, reach, 0.02)), f.neck(P, neck))], pelt); m.P = F.project(m.P, f.clear(list(on), F, gap, 0.004)(m.P), 3); m.smooth(1, 0.4); m.soft = 4; P, N = spots(m, step, seed=seed); D = unit((P - (J["neck_01"] + V3(0, 0, 0.02))) * V3(1, 1, 0.4)) + V3(0, 0, -drop); return [m, *fur(f, P - N * 0.002, N, D, length, width, hair, per=per, seed=seed + 2, lift=lift, spread=0.5 * step)]


def shawl(o, f, mat, on, low=0.05, back=0.09, reach=0.075, neck=0.078, ease=(1.10, 1.10), seed=7, hem=True, ragged=0.0, **kw):
    """Loose cloth round the neck and shoulders."""
    F = f.soft(0.018); zs = f.bone["upperarm_l"][2]; edge = lambda P: P[:, 2] - (zs - low - back * smooth_step(-0.05, 0.055, P[:, 1])) - (ragged * (noise(P, 0.05, seed) + 0.4) if ragged else 0); s = f.shell(f.soft(0.024), 0.026, 0.013, [lambda P: np.minimum(np.minimum(edge(P), f.arm_side(P, reach, 0.02)), f.neck(P, neck))], mat, holes=0.15); n = f.neck(s.P, neck); drape(s, F, f.clear(list(on), F, 0.012, 0.005), ease, pin=n < 0.012, steps=80, inner=8, seed=seed, g=6); o.trunk_pattern(s); s.soft = 5; r = [s]
    return r + (o.hem(s, F, 0.010, 0.005, **kw) if hem else [])


def helm_closed(o, f, mat, keel=0.007, breaths=True, curtain_=None, d=0.016, brow=(24, 12), jut=0.010, rivet=None, slotmat="slot_dark", beak=0.012):
    """A closed helm: bowl, a visor plate below the eye slit and a brow plate above it."""
    low = lambda az: np.interp(np.abs(az), [0, 60, 100, 180], [15, 12, -30, -46]); r = bowl(o, f, mat, low, d, rim=0.0034, keel=keel); sk = f.skull(); u, v = np.meshgrid(np.linspace(-1, 1, 27), np.linspace(0, 1, 13)); e = lerp(6.5, -60, v); a = u * lerp(98, 92, v); nose = np.exp(-(u / 0.13) ** 2); P = ball(f, a, e - 1.5 * nose * (1 - v), d + 0.002 + beak * nose * np.sin(np.clip(v + 0.25, 0, 1) * np.pi) + jut * np.exp(-(u / 0.5) ** 2) * v); r += plate(P, 0.003, mat, 0.0034, out=V3(0, -1, 0)); r[-2].face = P; vis = r[-2]
    u, v = np.meshgrid(np.linspace(-1, 1, 27), np.linspace(0, 1, 4)); P = ball(f, u * 98, lerp(*brow, v) + 0.0, d + 0.0045 + 0.002 * v + 0.004 * np.exp(-(u / 0.13) ** 2)); r += plate(P, 0.003, mat, 0.003, out=V3(0, -1, 0)); r[-2].face = P
    if breaths:
        q = np.array([[s * a, e] for s in (1, -1) for e in (-22, -30, -38) for a in (22, 31, 40, 49)]); P = ball(f, q[:, 0], q[:, 1], d + 0.0065); N = sk.grad(P); r.append(Surf((P[:, None] + np.stack([unit(np.cross(N, V3(0, 0, 1))) * x + V3(0, 0, 1) * y + N * 0.0014 for x, y in ((-0.0024, -0.006), (0.0024, -0.006), (0.0024, 0.006), (-0.0024, 0.006))], 1)).reshape(-1, 3), np.arange(len(P) * 4).reshape(-1, 4), np.zeros((len(P), 4, 2)), slotmat, rigid=True, group=np.arange(len(P))))
    if curtain_:
        a = np.linspace(80, 280, 44); a = np.where(a > 180, a - 360, a); r += curtain(o, f, ball(f, a, low(a) + 2.5, d - 0.003), 0.12, 0.30, curtain_)
    P = ball(f, np.array([-98.0, 98.0]), np.array([2.0, 2.0]), d + 0.008); r.append(rivets(f, P, sk.grad(P), 0.009, rivet or mat)); return r, vis


def knuckles(o, f, mat, rows=4, t=0.0018, up_=0.0045):
    """Plates across the back of each hand."""
    r = []; FA = f.soft(0.006); J = f.bone
    for k, sg in (("l", 1), ("r", -1)):
        H = J["hand_" + k]; mid, idx, pk = J["middle_01_" + k], J["index_01_" + k], J["pinky_01_" + k]; ax = unit(mid - H); sd = unit(idx - pk); up = unit(np.cross(ax, sd)); up = up * np.sign(up @ V3(sg, 0, 0.5))
        for i in range(rows):
            v, u = np.meshgrid(np.linspace(0, 1, 4), np.linspace(-1, 1, 9), indexing="ij"); l = np.linalg.norm(mid - H); a0 = 0.10 + i * 0.94 / rows; P = H + ax * (l * (a0 + 1.2 / rows * v))[..., None] + sd * (u * (0.030 + 0.007 * a0))[..., None] + up * 0.045; tt = np.linspace(0, 0.06, 61); vv = FA.at(P[..., None, :] - up * tt[:, None]); hit = tt[(vv < up_ + 0.0012 * (rows - 1 - i)).argmax(-1)]; hit = np.where(hit == 0, 0.04, hit); r += plate(P - up * hit[..., None], t, mat, t * 0.95, out=up, rimk=5)
    return r


def crest_line(f, e0, e1, n, d):
    """n places over the crown from the brow (e0 degrees up from the front) back to e1, their normals and their run."""
    e = np.linspace(e0, e1, n); P = ball(f, np.where(e <= 90, 0.0, 180.0), np.where(e <= 90, e, 180 - e), d); return P, f.skull().grad(P), unit(np.gradient(P, axis=0))


def edgeglow(q, mat, r=0.0018, row=-1, glow=1.0, out=0.002):
    """A glowing line along one edge of a plate made by pauldron or cuirass."""
    P = q.face[row]; return rope(P + unit(np.gradient(q.face, axis=0))[row] * 0.0 + V3(0, 0, 0), r, mat, k=5, glow=glow, rigid=True)


def feathers(P, N, D, length, width, mat, seed=0, lift=0.22, curl=0.10, lean=0.10):
    """Feathers at points, lying along D: a long rounded vane bent over its quill, its barbs running out toward the tip."""
    r = np.random.default_rng(seed); P = np.asarray(P, float); k = len(P); N = unit(np.broadcast_to(N, P.shape)); D = np.broadcast_to(D, P.shape); T = unit(D - (D * N).sum(1, keepdims=True) * N + r.normal(size=P.shape) * lean); S = np.cross(N, T); l = length * r.uniform(0.85, 1.15, (k, 1)); w = width * r.uniform(0.85, 1.15, (k, 1))
    v = np.linspace(0, 1, 8); u = np.array([-1.0, -0.5, 0, 0.5, 1.0]); wd = np.clip(np.sin(np.clip(v * 1.02 + 0.10, 0, 1) * np.pi) ** 0.55, 0.05, 1) * lerp(0.62, 1.0, smooth_step(0, 0.5, v)); G = []
    for i in range(8):
        for j in range(5):
            G.append(P + T * l * (v[i] - 0.05 * abs(u[j]) * (1 - v[i])) + S * w * wd[i] * u[j] * 0.5 + N * (l * lift * np.sin(v[i] * 2.0) * 0.6 - l * curl * v[i] ** 2 - w * 0.16 * abs(u[j]) ** 1.5 + w * 0.05 * (j == 2)))
    V = np.stack(G, 1).reshape(-1, 3); F0 = np.array([[i * 5 + j, (i + 1) * 5 + j, (i + 1) * 5 + j + 1, i * 5 + j + 1] for i in range(7) for j in range(4)]); Fq = (F0[None] + (np.arange(k) * 40)[:, None, None]).reshape(-1, 4)
    x = np.tile(np.abs(u), 8)[None] * w * 0.5; y = np.repeat(v, 5)[None] * l; uv = np.stack([(x - y) * 0.7 + r.uniform(0, 1, (k, 1)), (x + y) * 0.7 + r.uniform(0, 1, (k, 1))], -1).reshape(-1, 2)
    s = Surf(V, Fq, uv[Fq], mat, wear=np.tile(np.repeat(np.clip(v * 1.5 - 0.6, 0, 1), 5), k), sharp=75, rigid=True, group=np.repeat(np.arange(k), 28)); s.own = True
    if (s.normals() * np.repeat(N, 40, 0)).sum() < 0:
        s.flip()
    return [s]
