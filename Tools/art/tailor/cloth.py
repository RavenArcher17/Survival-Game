"""The tailor's hands: shells cut from the soft body, cloth that hangs, hems, straps, plates, scales, fur.

A Surf is a set of points and faces (quads; a triangle repeats its last corner), with for each point a trim amount, a
glow seam, a wear amount, and for each face corner a place in the cloth (metres, V along the grain).
"""
import numpy as np
from mathutils.kdtree import KDTree
import body as B
import field as FD

V3 = lambda *a: np.array(a, float)
unit = lambda v: v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)
rnd = np.random.default_rng(7)


class Surf:
    def __init__(s, P, F, UV=None, mat="linen", trim=0.0, glow=0.0, wear=0.0, sharp=60, rigid=False, group=None, bob=0.0, soft=0, keep=None):
        s.P = np.asarray(P, float)
        F = np.asarray(F, np.int64).reshape(-1, np.shape(F)[-1])
        s.F = F if F.shape[1] == 4 else np.hstack([F, F[:, 2:3]])
        s.UV = None if UV is None else (UV if UV.shape[1] == 4 else np.concatenate([UV, UV[:, 2:3]], 1))
        s.mat, s.sharp, s.rigid, s.soft, s.keep = mat, sharp, rigid, soft, keep
        n = len(s.P)
        s.trim, s.glow, s.wear, s.bob = (np.broadcast_to(np.asarray(v, float), (n,)).copy() for v in (trim, glow, wear, bob))
        s.group = None if group is None else np.asarray(group)      # faces' own part number, for rigid parts
        s.W = None

    def tris(s):
        a = s.F[:, [0, 1, 2]]; q = s.F[:, 2] != s.F[:, 3]
        return np.vstack([a, s.F[q][:, [0, 2, 3]]])

    def normals(s):
        P, F = s.P, s.F
        n = np.cross(P[F[:, 2]] - P[F[:, 0]], P[F[:, 3]] - P[F[:, 1]])
        t = F[:, 2] == F[:, 3]
        n[t] = np.cross(P[F[t, 1]] - P[F[t, 0]], P[F[t, 2]] - P[F[t, 0]])
        out = np.zeros_like(P)
        for k in range(4):
            w = np.ones(len(F)) if k < 3 else (~t).astype(float)
            for c in range(3):
                out[:, c] += np.bincount(F[:, k], n[:, c] * w, len(P))
        return unit(out)

    def flip(s):
        q = s.F[:, 2] != s.F[:, 3]
        o = np.where(q[:, None], [[3, 2, 1, 0]], [[1, 0, 2, 2]])
        s.F = np.take_along_axis(s.F, o, 1)
        if s.UV is not None:
            s.UV = np.take_along_axis(s.UV, o[..., None], 1)
        return s

    def compact(s):
        used = np.unique(s.F); m = np.full(len(s.P), -1); m[used] = np.arange(len(used))
        s.P, s.F = s.P[used], m[s.F]
        s.trim, s.glow, s.wear, s.bob = s.trim[used], s.glow[used], s.wear[used], s.bob[used]
        if s.W is not None:
            s.W = s.W[used]
        return s

    def edges(s):
        """Each edge once, and how many faces it has."""
        F = s.F; e = np.vstack([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 3]], F[:, [3, 0]]])
        e = np.sort(e[e[:, 0] != e[:, 1]], 1)
        return np.unique(e, axis=0, return_counts=True)

    def smooth(s, it=1, k=0.5, keep=None):
        e, _ = s.edges(); n = len(s.P)
        deg = np.bincount(e.ravel(), minlength=n)
        w = np.full(n, k) if keep is None else np.where(keep, 0, k)
        for _ in range(it):
            a = np.stack([np.bincount(e[:, 0], s.P[e[:, 1], c], n) + np.bincount(e[:, 1], s.P[e[:, 0], c], n) for c in range(3)], 1)
            s.P += w[:, None] * (a / np.maximum(deg, 1)[:, None] - s.P)
        return s

    def loops(s):
        """The open edges as rings of points, in the faces' own direction."""
        F = s.F; d = np.vstack([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 3]], F[:, [3, 0]]]); d = d[d[:, 0] != d[:, 1]]
        key = np.sort(d, 1); _, back, c = np.unique(key, axis=0, return_inverse=True, return_counts=True)
        nxt = {int(a): int(b) for a, b in d[c[back.reshape(-1)] == 1]}
        out = []
        while nxt:
            a = next(iter(nxt)); r = [a]
            while r[-1] in nxt:
                b = nxt.pop(r[-1])
                if b == a:
                    break
                r.append(b)
            if len(r) > 5:
                out.append(np.array(r))
        return sorted(out, key=lambda r: -len(r))


def clip(s, f):
    """Keep the part where f >= 0, its edge exactly on f = 0."""
    f = np.asarray(f, float).copy()
    e, _ = s.edges()
    c = e[(f[e[:, 0]] > 0) != (f[e[:, 1]] > 0)]
    if len(c):
        c = np.vstack([c, c[:, ::-1]]); t = f[c[:, 0]] / (f[c[:, 0]] - f[c[:, 1]])
        o = np.lexsort((t, c[:, 0])); c, t = c[o], t[o]
        first = np.r_[True, c[1:, 0] != c[:-1, 0]]; c, t = c[first], t[first]
        ok = t < 0.42; c, t = c[ok], t[ok]
        s.P[c[:, 0]] += (s.P[c[:, 1]] - s.P[c[:, 0]]) * t[:, None]; f[c[:, 0]] = 0
    v = f[s.F]
    whole = (v >= 0).all(1) & (v > 0).any(1); mixed = (v > 0).any(1) & (v < 0).any(1)
    m = s.F[mixed]; T = np.vstack([m[:, [0, 1, 2]], m[m[:, 2] != m[:, 3]][:, [0, 2, 3]]])
    P = [s.P]; at = {}; F = [s.F[whole]]; n0 = len(s.P); new = []; ex = []

    def cut(a, b):
        k = (min(a, b), max(a, b))
        if k not in at:
            t = f[a] / (f[a] - f[b]); at[k] = n0 + len(new); new.append(s.P[a] + (s.P[b] - s.P[a]) * t)
        return at[k]
    for t in T:
        r = []
        for i in range(3):
            a, b = int(t[i]), int(t[(i + 1) % 3])
            if f[a] >= 0:
                r.append(a)
            if f[a] * f[b] < 0:
                r.append(cut(a, b))
        if len(r) >= 3 and max(f[x] if x < n0 else 0 for x in r) > 0:
            ex.append(r[:4] if len(r) > 3 else r + [r[2]])
    if new:
        P.append(np.array(new))
    if ex:
        F.append(np.array(ex))
    o = Surf(np.vstack(P), np.vstack(F), mat=s.mat, sharp=s.sharp)
    return o.compact()


# ---- sweeps: belts, cords, hems, rims -------------------------------------------------------------------------------

def flat(w, t, r=0.0012):
    """A strap's cross-section, w wide and t thick, its edges rounded; its outside at +t."""
    a, b = w / 2, t
    return np.array([[-a, 0], [-a, b - r], [-a + r, b], [a - r, b], [a, b - r], [a, 0]])


def lip(w, t, k=8):
    """A turned edge's cross-section: flat and round, both sides of the cloth."""
    a = -np.arange(k) / k * 2 * np.pi + np.pi / k; c, s = np.cos(a), np.sin(a)
    return np.stack([np.sign(c) * np.abs(c) ** 0.6 * w / 2, np.sign(s) * np.abs(s) ** 0.8 * t / 2], 1)


def ring(r, k=6):
    a = -np.arange(k) / k * 2 * np.pi + np.pi / k
    return np.stack([np.cos(a) * r, np.sin(a) * r], 1)


def sweep(L, N, prof, closed=False, mat="leather", scale=None, shut=None, cap=True, **kw):
    """Carry a cross-section (across, out) along a line with the surface's normals N. shut: the section closes on itself."""
    L = np.asarray(L, float); N = np.asarray(N, float); n, k = len(L), len(prof)
    shut = len(prof) != 6 or prof[0, 1] != prof[-1, 1] or abs(prof[0, 1]) > 0.002 if shut is None else shut      # (a strap needs no underside)
    T = np.roll(L, -1, 0) - np.roll(L, 1, 0)
    if not closed:
        T[0], T[-1] = L[1] - L[0], L[-1] - L[-2]
    T = unit(T); N = unit(N - (N * T).sum(1, keepdims=True) * T); S = np.cross(T, N)
    sc = np.ones(n) if scale is None else np.asarray(scale, float)
    P = L[:, None] + (S[:, None] * prof[None, :, :1] + N[:, None] * prof[None, :, 1:]) * sc[:, None, None]
    F, UV = [], []
    d = np.r_[0, np.cumsum(np.linalg.norm(np.diff(L, axis=0), axis=1))]
    end = d[-1] + (np.linalg.norm(L[0] - L[-1]) if closed else 0)
    w = np.r_[0, np.cumsum(np.linalg.norm(np.diff(np.vstack([prof, prof[:1]]), axis=0), axis=1))]
    i = np.arange(n if closed else n - 1); j = np.arange(k if shut else k - 1)
    I, J = np.meshgrid(i, j, indexing="ij"); I2, J2 = (I + 1) % n, (J + 1) % k
    F = np.stack([I * k + J, I * k + J2, I2 * k + J2, I2 * k + J], -1).reshape(-1, 4)
    da, db = d[I], np.where(I + 1 == n, end, d[I2])
    UV = np.stack([np.stack([w[J], da], -1), np.stack([w[J + 1], da], -1), np.stack([w[J + 1], db], -1), np.stack([w[J], db], -1)], -2).reshape(-1, 4, 2)
    P = P.reshape(-1, 3)
    if cap and not closed and shut:
        for a, rev in ((0, True), ((n - 1) * k, False)):
            c = len(P); P = np.vstack([P, P[a:a + k].mean(0)])
            r = np.arange(k); f = np.stack([r + a, (r + 1) % k + a, np.full(k, c)], 1)
            f = f[:, ::-1][:, [1, 2, 0]] if rev else f
            f = np.hstack([f, f[:, 2:]]); F = np.vstack([F, f])
            q = np.vstack([prof - prof.mean(0), [[0, 0]]]); m = f.copy(); m[m >= c] = k + a
            UV = np.concatenate([UV, q[m - a]])
    return Surf(P, F, UV, mat=mat, **kw)


def even(L, step, closed=False):
    """A line walked in even steps, with how far along each old point is."""
    Q = np.vstack([L, L[:1]]) if closed else np.asarray(L, float)
    d = np.r_[0, np.cumsum(np.linalg.norm(np.diff(Q, axis=0), axis=1))]
    n = max(3 if closed else 2, int(round(d[-1] / step)) + (0 if closed else 1))
    t = np.linspace(0, d[-1], n, endpoint=not closed)
    return np.stack([np.interp(t, d, Q[:, c]) for c in range(3)], 1), t


def soften(L, it, closed=False):
    L = L.copy()
    for _ in range(it):
        M = (np.roll(L, 1, 0) + np.roll(L, -1, 0)) / 2
        if not closed:
            M[0], M[-1] = L[0], L[-1]
        L = (L + M) / 2
    return L


def rope(L, r, mat="rope", closed=False, k=6, step=None, taper=None, **kw):
    L = np.asarray(L, float)
    if step:
        L, _ = even(L, step, closed)
    T = np.gradient(L, axis=0) if not closed else np.roll(L, -1, 0) - np.roll(L, 1, 0)
    T = unit(T); N = np.zeros_like(L); up = V3(0.13, 0.2, 1); u = unit(np.cross(T[0], up if abs(T[0] @ unit(up)) < 0.9 else V3(1, 0, 0)))
    for i in range(len(L)):
        u = unit(u - (u @ T[i]) * T[i]); N[i] = u
    return sweep(L, N, ring(r, k), closed, mat, scale=taper, sharp=80, **kw)


def join(*S):
    """Several surfaces of one cloth as one (each keeps its own part number)."""
    S = [s for s in S if s is not None and len(s.F)]
    o = S[0]; n = 0; g = 0; P, F, U, G = [], [], [], []; A = {k: [] for k in ("trim", "glow", "wear", "bob")}
    for s in S:
        P.append(s.P); F.append(s.F + n); U.append(s.UV if s.UV is not None else np.zeros((len(s.F), 4, 2)))
        h = s.group if s.group is not None else np.zeros(len(s.F), int); G.append(h + g); g += int(h.max()) + 1; n += len(s.P)
        for k in A:
            A[k].append(getattr(s, k))
    return Surf(np.vstack(P), np.vstack(F), np.concatenate(U), mat=o.mat, sharp=o.sharp, rigid=o.rigid, group=np.concatenate(G), soft=o.soft, **{k: np.concatenate(v) for k, v in A.items()})


# ---- grids: plates, skirts, capes -----------------------------------------------------------------------------------

def grid(P, closed=False, mat="linen", **kw):
    """A sheet from a (rows, columns, 3) array; rows run down, columns run to the body's left seen from its front."""
    m, n = P.shape[:2]
    if closed:
        P = np.concatenate([P, P[:, :1]], 1); n += 1
    u = np.r_[[np.zeros(m)], np.cumsum(np.linalg.norm(np.diff(P, axis=1), axis=2), 1).T].T
    v = np.r_[[np.zeros(n)], np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=2), 0)]
    u = u - u.mean(1, keepdims=True); u = u * 0.5 + u.mean(0, keepdims=True) * 0.5; v = np.broadcast_to(v.mean(1, keepdims=True), v.shape) * 0.6 + v * 0.4
    uv = np.stack([u, -v], -1).reshape(-1, 2)
    i, j = np.meshgrid(np.arange(m - 1), np.arange(n - 1), indexing="ij")
    F = np.stack([i * n + j, (i + 1) * n + j, (i + 1) * n + j + 1, i * n + j + 1], -1).reshape(-1, 4)
    UV = uv[F]
    if closed:
        F = np.where(F % n == n - 1, F - (n - 1), F)
        s = Surf(P.reshape(-1, 3), F, UV, mat=mat, **kw).compact()
    else:
        s = Surf(P.reshape(-1, 3), F, UV, mat=mat, **kw)
    s.shape = (m, n - 1 if closed else n)
    return s


def plate(P, thick=0.0025, mat="iron", rim=0.0028, rimmat=None, rimtrim=0.0, out=None, dish=0.0, wear=0.0, rigid=True, rimk=6, rimin=0.0, **kw):
    """A hard plate from a grid of points: its face, its thickness behind, and a rolled edge."""
    s = grid(P, mat=mat, wear=wear, rigid=rigid, **kw); N = s.normals(); m, n = P.shape[:2]
    if out is not None and (N.reshape(m, n, 3)[m // 2, n // 2] @ out) < 0:
        N = -N; s.flip()
    G = P + N.reshape(m, n, 3) * thick; s.P = G.reshape(-1, 3)
    b = np.r_[np.arange(n), np.arange(1, m) * n + n - 1, (m - 1) * n + np.arange(n - 2, -1, -1), np.arange(m - 2, 0, -1) * n]
    e = np.zeros(m * n); e[b] = 1; s.wear = np.maximum(s.wear, e * 0.9)
    L = P.reshape(-1, 3)[b] + N[b] * (thick * 0.5)
    inner = (P.reshape(-1, 3).mean(0) - L)
    parts = [s]
    if rim:
        L2 = soften(L, 1, True)
        parts.append(sweep(L2 + N[b] * rimin, N[b], ring(max(rim, thick * 0.62), rimk), True, rimmat or mat, sharp=80, trim=rimtrim, wear=0.75, rigid=rigid))
    return parts


def tether(n, e, L, held):
    """For each point the nearest held one, and how far it is along the cloth."""
    import heapq
    nb = [[] for _ in range(n)]
    for (a, b), l in zip(e.tolist(), L.tolist()):
        nb[a].append((b, l)); nb[b].append((a, l))
    d = np.full(n, np.inf); r = np.full(n, -1); q = []
    for i in np.where(held)[0].tolist():
        d[i] = 0; r[i] = i; q.append((0.0, i))
    heapq.heapify(q)
    while q:
        x, i = heapq.heappop(q)
        if x > d[i]:
            continue
        for j, l in nb[i]:
            if x + l < d[j]:
                d[j] = x + l; r[j] = r[i]; heapq.heappush(q, (x + l, j))
    r[held] = -1
    return r, d


# ---- cloth that hangs -----------------------------------------------------------------------------------------------

def drape(s, F, thick=0.006, ease=(1.0, 1.0), grain=None, pin=None, hold=None, steps=90, inner=6, g=9.8, stiff=0.55, bend=0.12, damp=0.93, rub=0.35, wind=None, seed=1, most=None, guard=None):
    """Let a sheet settle on the body field F. ease: how much longer the cloth is than its first shape, along the grain
    (a direction for each point, or None: down) and across it. pin: points that stay. hold: a (points, distance) cap:
    cloth no farther than that from the body (a belt, a cuff). most: how far it may hang from the body anywhere.
    guard: puts points back where they may be (the front edges of an open coat never pass each other)."""
    n = len(s.P); X = s.P.copy(); Vv = np.zeros_like(X)
    e, _ = s.edges()
    fq = s.F[s.F[:, 2] != s.F[:, 3]]; dg = np.vstack([fq[:, [0, 2]], fq[:, [1, 3]]])
    # bending: points two edges apart, across each shared edge's faces
    nb = {}
    F4 = fq; opp = []
    ed = np.vstack([np.hstack([F4[:, [0, 1]], F4[:, [3, 2]]]), np.hstack([F4[:, [1, 2]], F4[:, [0, 3]]]), np.hstack([F4[:, [2, 3]], F4[:, [1, 0]]]), np.hstack([F4[:, [3, 0]], F4[:, [2, 1]]])])
    sw = ed[:, 0] > ed[:, 1]; ed[sw] = ed[sw][:, [1, 0, 3, 2]]
    o = np.lexsort((ed[:, 1], ed[:, 0])); ed = ed[o]; same = np.where((ed[1:, 0] == ed[:-1, 0]) & (ed[1:, 1] == ed[:-1, 1]))[0]
    bd = np.vstack([np.stack([ed[same, 2], ed[same + 1, 2]], 1), np.stack([ed[same, 3], ed[same + 1, 3]], 1)]); bd = bd[bd[:, 0] != bd[:, 1]]
    gr = np.broadcast_to(V3(0, 0, 1), X.shape) if grain is None else grain

    def rest(E):
        d = X[E[:, 1]] - X[E[:, 0]]; a = (gr[E[:, 0]] + gr[E[:, 1]]) / 2; a = unit(a)
        l = (d * a).sum(1); c = np.linalg.norm(d - l[:, None] * a, axis=1)
        ea = np.broadcast_to(np.asarray(ease[0], float), (n,)); ec = np.broadcast_to(np.asarray(ease[1], float), (n,))
        return np.sqrt((l * (ea[E[:, 0]] + ea[E[:, 1]]) / 2) ** 2 + (c * (ec[E[:, 0]] + ec[E[:, 1]]) / 2) ** 2)
    sets = [(e, rest(e), stiff), (dg, rest(dg), stiff * 0.35), (bd, rest(bd), bend)]
    E = np.vstack([a for a, _, _ in sets]); R = np.concatenate([r for _, r, _ in sets]); K = np.concatenate([np.full(len(r), k) for _, r, k in sets])
    fixed = np.zeros(n, bool) if pin is None else np.asarray(pin, bool); w = np.where(fixed, 0.0, 1.0)
    cap = None if hold is None else np.broadcast_to(np.asarray(hold, float), (n,)); belt = np.zeros(n, bool) if cap is None else cap < 1
    clear = thick if callable(thick) else None; thick = clear(X) if clear else np.broadcast_to(np.asarray(thick, float), (n,))
    if belt.any():      # what a belt or a cuff holds is held from the start (never tighter than what is worn under it)
        for _ in range(4):
            p = F.at(X[belt]); X[belt] -= F.grad(X[belt]) * np.maximum(p - np.maximum(cap, thick + 0.001)[belt], 0)[:, None]
        thick = clear(X) if clear else thick
    cap = cap if most is None else np.minimum(most, 9 if cap is None else cap)
    root, reach = tether(n, e, rest(e), fixed | belt)      # (cloth can't hang farther from where it is held than it is long)
    tied = np.where(root >= 0)[0]; tr = root[tied]; tl = reach[tied] * 1.015
    wa, wb = w[E[:, 0]], w[E[:, 1]]; ws = np.maximum(wa + wb, 1e-6)
    cnt = np.maximum(np.bincount(E.ravel(), np.repeat(K, 2), n), 1e-6)
    r0 = np.random.default_rng(seed); dt = 1 / 60
    X += (r0.normal(size=X.shape) * 0.0012) * w[:, None]
    for st in range(steps):
        if st == 4 and belt.any():      # what a belt holds stays put
            w = np.where(fixed | belt, 0.0, 1.0); wa, wb = w[E[:, 0]], w[E[:, 1]]; ws = np.maximum(wa + wb, 1e-6)
        X0 = X.copy()
        if clear and st % 6 == 5:
            thick = clear(X)
        a = V3(0, 0, -g) + (0 if wind is None else wind(X, st))
        X = X + (Vv * damp + a * dt) * dt * w[:, None]
        for it in range(inner):
            d = X[E[:, 1]] - X[E[:, 0]]; l = np.linalg.norm(d, axis=1); c = (K * (l - R) / np.maximum(l, 1e-9) / ws)[:, None] * d
            C = np.stack([np.bincount(E[:, 0], c[:, k] * wa, n) - np.bincount(E[:, 1], c[:, k] * wb, n) for k in range(3)], 1)
            X = X + C / np.maximum(cnt, 1.0)[:, None] * 1.6
            d = X[tied] - X[tr]; l = np.linalg.norm(d, axis=1); far = l > tl; X[tied[far]] -= d[far] * (1 - tl[far] / l[far])[:, None] * w[tied[far]][:, None]
            if it % 2 == 1 or it == inner - 1:
                ph = F.at(X); lo = ph < thick
                top = None if cap is None else np.maximum(cap, thick + 0.001); far = np.zeros(n, bool) if cap is None else ph > top
                t = lo | far
                if t.any():
                    gd = F.grad(X[t]); to = np.where(lo[t], thick[t], top[t] if cap is not None else 0)
                    X[t] += gd * ((to - ph[t]) * w[t])[:, None]
                    mv = X[t] - X0[t]; tn = mv - (mv * gd).sum(1, keepdims=True) * gd
                    X[t] -= tn * rub * w[t][:, None]
                if guard:
                    X = np.where(w[:, None] > 0, guard(X), X)
        Vv = (X - X0) / dt; sp = np.linalg.norm(Vv, axis=1, keepdims=True); Vv *= np.minimum(1, 1.2 / np.maximum(sp, 1e-6))
    s.P = X
    return s


def smooth_step(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
