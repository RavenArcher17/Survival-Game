"""The Desert's plants (12-28: they were tubes, squashed balls and blobs), grown as conifers.py's trees are and built by
make_conifers.py:

  DatePalm  10-12 m: a leaning trunk armoured in cut leaf bases, some fifty feather fronds from upright to hanging, the
            lowest dry, bunches of dates under the crown
  Pear      1.2-1.6 m: a prickly pear, oval pads growing out of each other, spines, magenta fruit along the top rims
  Saltbush  0.7 m: a low silver-grey dome of small leaves on pale twigs

Buffers: "bark" and "needle" as conifers.tree; "straw" (dry fronds, spines) and "fruit" (dates, pears) in T.more.
"""
import math
from conifers import Tree, Buf, KINDS, add, at, clamp, cross, curve, lerp, mul, norm, side_of, sub
from waterside import blade


def ball(T, buf, c, rx, ry, rz, axes, nu, nv, tone, open_, wind, own=None):
    """An oval: axes = its x, y, z directions; tone 0..1 from its foot to its top."""
    own = T.r.random() if own is None else own
    rows = []
    for v in range(nv + 1):
        ph = math.pi * v / nv
        row = []
        for u in range(nu + 1):
            th = 2.0 * math.pi * u / nu
            q = (math.sin(ph) * math.cos(th), math.sin(ph) * math.sin(th), -math.cos(ph))
            p = add(add(mul(axes[0], q[0] * rx), mul(axes[1], q[1] * ry)), mul(axes[2], q[2] * rz))
            n = norm(add(add(mul(axes[0], q[0] / rx), mul(axes[1], q[1] / ry)), mul(axes[2], q[2] / rz)))
            row.append(buf.v(add(c, p), n, (wind, 0.0), (clamp(lerp(tone[0], tone[1], v / nv)), own, 0.3, open_)))
        rows.append(row)
    for v in range(nv):
        for u in range(nu):
            a, b, d, e = rows[v][u], rows[v][u + 1], rows[v + 1][u + 1], rows[v + 1][u]
            buf.t.append((a, d, b))
            buf.t.append((a, e, d))


def palm(seed):
    T = Tree(seed)
    r = T.r
    T.more = {"straw": Buf(), "fruit": Buf()}
    H = r.uniform(960, 1180)
    T.H = H
    la, lean = r.random() * 6.28, r.uniform(60, 170)
    ts = [i / 14.0 for i in range(15)]
    trunk = [(math.cos(la) * lean * (t ** 0.75) * (1.25 - 0.25 * t), math.sin(la) * lean * (t ** 0.75) * (1.25 - 0.25 * t), H * t - (14.0 if t == 0 else 0.0)) for t in ts]
    rad = [lerp(24.0, 17.0, min(1.0, t * 3.0)) + (7.0 * (1.0 - t * 12.0) if t < 0.083 else 0.0) for t in ts]
    T.stem(trunk, rad, 14, [0.0] * 8 + [0.02 * i for i in range(7)], 60.0, 0.10)
    n = 420
    for k in range(n):
        # the cut leaf bases, in their spiral: worn away low down, long and shaggy under the crown
        t = 0.012 + 0.983 * k / n
        p, d = at(trunk, t)
        s = side_of(d) if abs(d[2]) < 0.99 else (1.0, 0.0, 0.0)
        q = cross(d, s)
        a = k * 2.39996
        o = add(mul(s, math.cos(a)), mul(q, math.sin(a)))
        R = lerp(24.0, 17.0, min(1.0, t * 3.0)) - 2.0
        L = lerp(8.0, 15.0, t) * r.uniform(0.7, 1.25) + (16.0 if t > 0.93 else 0.0)
        b0 = add(p, mul(o, R))
        T.stem([b0, add(b0, add(mul(o, L * 0.55), mul(d, L)))], [8.6, 4.6], 4, [0.03 * t, 0.05 * t], 40.0)
    crown = trunk[-1]
    T.heart = add(crown, (0.0, 0.0, -190.0))
    nf = 54
    for f in range(nf):
        dry = f < 9
        u = clamp((f - 9) / (nf - 10.0))                    # 0 the oldest living frond, 1 the newest
        az = f * 2.39996 + r.uniform(-0.2, 0.2)
        el = r.uniform(-1.25, -0.9) if dry else lerp(-0.15, 1.42, u ** 0.85) + r.uniform(-0.12, 0.12)
        L = r.uniform(330, 400) if dry else r.uniform(390, 470) * (1.0 - 0.35 * max(0.0, u - 0.8) / 0.2)
        d0 = (math.cos(az) * math.cos(el), math.sin(az) * math.cos(el), math.sin(el))
        base = add(crown, (math.cos(az) * 12.0, math.sin(az) * 12.0, lerp(-34.0, 10.0, u)))
        rach = curve(base, d0, L, 10, (0.0, 0.0, -0.45 if dry else -lerp(0.95, 0.55, u)), 0.02, r)
        own_buf = T.more["straw"] if dry else T.needle
        T.stem(rach, [3.6 * (1.0 - 0.85 * i / 10.0) + 0.3 for i in range(11)], 5, [0.05 + 0.9 * (i / 10.0) ** 1.5 for i in range(11)], 40.0)
        m = 32 if dry else 58
        for k in range(m):
            t = 0.16 + 0.84 * (k + 0.5) / m
            p, d = at(rach, t)
            s = side_of(d)
            up = norm(cross(s, d))
            if up[2] < 0:
                up = mul(up, -1.0)
            ll = (52.0 * math.sin(math.pi * (0.16 + 0.76 * t)) + 8.0) * r.uniform(0.88, 1.1)
            for v in (-1.0, 1.0):
                if dry and r.random() < 0.3:
                    continue
                dd = norm(add(add(mul(d, r.uniform(0.55, 0.85)), mul(s, v)), mul(up, r.uniform(0.2, 0.6) * (0.2 if dry else 1.0))))
                blade(T, own_buf, p, dd, ll, 3.3, r.uniform(1.0, 1.8) if dry else r.uniform(0.25, 0.6), 2, 0.5 + 0.5 * u if not dry else 0.7, 0.2 + 0.9 * t * t, 0.15)
    for b in range(r.randint(3, 6)):
        # a bunch of dates on its orange stalk
        az = b * 1.9 + r.uniform(-0.3, 0.3)
        o = (math.cos(az), math.sin(az), 0.0)
        st = curve(add(crown, add(mul(o, 14.0), (0.0, 0.0, -18.0))), norm(add(o, (0.0, 0.0, 0.35))), 92.0, 6, (0.0, 0.0, -2.2), 0.0, r)
        T.stem(st, [2.0, 1.8, 1.6, 1.4, 1.2, 1.0, 0.8], 5, [0.05 * i for i in range(7)], 40.0)
        for k in range(120):
            a, q = r.random() * 6.28, r.random() ** 0.5
            p = add(st[-1], (math.cos(a) * 15.0 * q, math.sin(a) * 15.0 * q, 10.0 - 58.0 * r.random() * (1.0 - 0.35 * q)))
            ball(T, T.more["fruit"], p, 1.7, 1.7, 2.6, ((1, 0, 0), (0, 1, 0), (0, 0, 1)), 5, 3, (0.2, 0.9), 0.5 + 0.5 * q, 0.25)
    return T


def pear(seed):
    T = Tree(seed)
    r = T.r
    T.more = {"straw": Buf(), "fruit": Buf()}
    T.H = 150.0
    pads = []

    def grow(p, up, face, size, gen):
        """A pad standing on p along up, its flat looking along face."""
        rz, rx, ry = size * r.uniform(0.92, 1.1), size * r.uniform(0.70, 0.84), size * 0.17
        face = norm(sub(face, mul(up, up[0] * face[0] + up[1] * face[1] + up[2] * face[2])))
        side = cross(face, up)
        c = add(p, mul(up, rz * 0.93))
        pads.append((c, side, face, up, rx, ry, rz, gen))
        if gen >= 3:
            return
        kids = 1 if gen == 0 and r.random() < 0.3 else r.choice((1, 2, 2, 3) if gen < 2 else (0, 1, 1, 2))
        spread = [0.0] if kids == 1 else [-0.75, 0.75] if kids == 2 else [-1.05, 0.0, 1.05]
        for a in spread[:kids]:
            a += r.uniform(-0.25, 0.25)
            foot = add(c, add(mul(side, math.sin(a) * rx * 0.94), mul(up, math.cos(a) * rz * 0.94)))
            nu = norm(add(add(add(mul(up, math.cos(a * 0.8)), mul(side, math.sin(a * 0.8))), mul(face, r.uniform(-0.35, 0.35))), (0.0, 0.0, 0.25)))
            w = r.uniform(-1.1, 1.1)
            nf = add(mul(face, math.cos(w)), mul(side, math.sin(w)))
            grow(foot, nu, nf, size * r.uniform(0.78, 0.96), gen + 1)
    for k in range(r.randint(3, 4)):
        a = r.random() * 6.28
        q = r.uniform(8, 48)
        grow((math.cos(a) * q, math.sin(a) * q, -8.0), norm((math.cos(a) * 0.35, math.sin(a) * 0.35, 1.0)), (math.cos(a * 3.1), math.sin(a * 3.1), 0.0), r.uniform(23, 29), 0)
    for c, side, face, up, rx, ry, rz, gen in pads:
        ball(T, T.needle, c, rx, ry, rz, (side, face, up), 12, 8, (0.15 + 0.12 * gen, 0.45 + 0.15 * gen), 1.0, 0.02 * gen)
        for k in range(26):
            # the spines, in threes, on both faces
            t = r.uniform(0.15, 0.95)
            a, q = r.random() * 6.28, math.sqrt(r.random()) * 0.93
            v = r.choice((-1.0, 1.0))
            x, z = math.cos(a) * q, math.sin(a) * q
            y = v * math.sqrt(max(0.0, 1.0 - q * q))
            p = add(c, add(add(mul(side, x * rx), mul(face, y * ry)), mul(up, z * rz)))
            n = norm(add(add(mul(side, x / rx), mul(face, y / ry)), mul(up, z / rz)))
            for _ in range(3):
                d = norm(add(n, (r.uniform(-0.6, 0.6), r.uniform(-0.6, 0.6), r.uniform(-0.6, 0.6))))
                T_ = T.needle
                T.needle = T.more["straw"]
                T.sliver(p, d, side_of(d), r.uniform(2.6, 5.0), 0.30, n, t, 0.3, 1.0, 0.0)
                T.needle = T_
        if gen >= 2 or (gen == 1 and r.random() < 0.4):
            m = r.randint(2, 6)
            for k in range(m):
                if r.random() < 0.2:
                    continue
                a = lerp(-0.85, 0.85, (k + 0.5) / m)
                d = norm(add(mul(side, math.sin(a) * 0.8), mul(up, math.cos(a))))
                p = add(c, add(mul(side, math.sin(a) * rx * 0.98), mul(up, math.cos(a) * rz * 0.98)))
                s = side_of(d)
                ball(T, T.more["fruit"], add(p, mul(d, 2.6)), 2.2, 2.2, 3.6, (s, cross(d, s), d), 8, 5, (0.2, 1.0), 1.0, 0.02)
    return T


def saltbush(seed):
    T = Tree(seed)
    r = T.r
    T.H = 75.0
    T.heart = (0.0, 0.0, 5.0)
    rx, ry = r.uniform(52, 66), r.uniform(44, 58)
    for k in range(120):
        a = k * 2.39996
        q = math.sqrt((k + 0.5) / 120.0)
        end = (math.cos(a) * q * rx, math.sin(a) * q * ry, 66.0 * math.sqrt(max(0.05, 1.0 - q * q * 0.94)) * r.uniform(0.78, 1.08))
        L = math.sqrt(end[0] ** 2 + end[1] ** 2 + end[2] ** 2)
        tw = curve((math.cos(a) * 3.0, math.sin(a) * 3.0, -4.0), norm(add(end, (0.0, 0.0, 14.0))), L, 5, (0.0, 0.0, -0.25), 0.10, r)
        T.stem(tw, [1.1, 0.9, 0.7, 0.5, 0.4, 0.25], 4, [0.04 * i for i in range(6)], 30.0)
        for g in range(44):
            t = 0.3 + 0.7 * (g + r.random()) / 44.0
            p, d = at(tw, t)
            s = side_of(d)
            b = r.random() * 6.28
            o = add(mul(s, math.cos(b)), mul(cross(s, d), math.sin(b)))
            dd = norm(add(mul(d, 0.55), o))
            T.sliver(p, dd, norm(cross(dd, (0.3, 0.2, 1.0))), r.uniform(4.5, 8.0), r.uniform(2.4, 3.8), T.crown_normal(p, 0.55), r.random(), 0.4, clamp(0.35 + 0.75 * t * (0.5 + 0.5 * q)), 0.25 * t)
    return T


KINDS["DatePalm"] = (palm, (7, 16, 33))
KINDS["Pear"] = (pear, (3, 12, 27))
KINDS["Saltbush"] = (saltbush, (8, 18, 39))
