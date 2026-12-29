"""Reeds and marram grass (12-28: they were the ground pack's grass cards pulled tall), grown the way conifers.py grows its
trees and built by make_conifers.py: every stem, leaf and plume a shape of its own.

  Reed    1.9-2.5 m: a stand of common reed, each stem with arching leaves up it and a brown plume at its head
  Marram  0.9 m: a tussock of dune grass, long rolled blades fountaining out of one crown, straw among the green

Buffers as conifers.tree: "needle" the leaves, "bark" the plumes and dead blades (here drawn in a leaf material of their own).
"""
import math
from conifers import Tree, KINDS, add, clamp, lerp, mul, norm, sub, cross, side_of, UP


def blade(T, buf, p, d, length, width, sag, segs, open_, wind, base_c=0.0, twist=0.0):
    """A leaf: a strip along a curve that starts along d and falls over by sag; widest a third of the way up, to a point."""
    r = T.r
    own = r.random()
    s = side_of(d) if abs(d[2]) < 0.98 else norm((math.cos(own * 6.28), math.sin(own * 6.28), 0.0))
    i0 = None
    for k in range(segs + 1):
        t = k / segs
        w = width * 0.5 * (0.55 + 1.6 * t) * (1.0 if t < 0.3 else ((1.0 - t) / 0.7) ** 0.8) / 1.03
        a = twist * t
        nn = norm(cross(s, d))
        side = add(mul(s, math.cos(a)), mul(nn, math.sin(a)))
        lit = norm(add(mul(nn if nn[2] > 0 else mul(nn, -1.0), 0.5), (d[0] * 0.3, d[1] * 0.3, 0.8)))
        c = (clamp(base_c + (1.0 - base_c) * t), own, 0.4, clamp(open_ * (0.35 + 0.65 * t) + 0.1))
        if k < segs:
            a0 = buf.v(sub(p, mul(side, w)), lit, (wind * t * t, 0.0), c)
            buf.v(add(p, mul(side, w)), lit, (wind * t * t, 0.0), c)
        else:
            a0 = buf.v(p, lit, (wind, 0.0), c)
        if i0 is not None:
            if k < segs:
                buf.t.append((i0, i0 + 1, a0 + 1))
                buf.t.append((i0, a0 + 1, a0))
            else:
                buf.t.append((i0, i0 + 1, a0))
        i0 = a0
        p = add(p, mul(d, length / segs))
        d = norm(add(d, (0.0, 0.0, -sag * (0.4 + 1.2 * t) / segs)))


def reed(seed):
    T = Tree(seed)
    r = T.r
    T.H = 240.0
    for _ in range(46):
        a, q = r.random() * 6.28, 92.0 * math.sqrt(r.random())
        x, y = q * math.cos(a), q * math.sin(a)
        h = r.uniform(150, 240) * (1.0 - 0.18 * q / 92.0)
        lean = norm((0.10 * math.cos(a) + r.uniform(-0.09, 0.09) + 0.05, 0.10 * math.sin(a) + r.uniform(-0.09, 0.09), 1.0))
        old = r.random() < 0.22
        buf = T.bark if old else T.needle
        # the stem: two crossed strips, thin as a finger
        blade(T, buf, (x, y, -12.0), lean, h, 1.7, 0.04, 4, 0.6, 1.6, 0.15)
        blade(T, buf, (x, y, -12.0), lean, h, 1.7, 0.04, 4, 0.6, 1.6, 0.15, 1.57)
        turn = r.random() * 6.28
        for k in range(r.randint(6, 9)):
            t = 0.18 + 0.72 * k / 8.0
            turn += math.pi + r.uniform(-0.5, 0.5)
            out = (math.cos(turn), math.sin(turn), 0.0)
            p = add((x, y, -12.0), mul(lean, h * t))
            blade(T, buf, p, norm(add(mul(out, r.uniform(0.35, 0.6)), (0.0, 0.0, 1.0))), r.uniform(38, 66) * (1.15 - 0.4 * t), r.uniform(2.2, 3.4), r.uniform(0.9, 2.0), 5, 0.35 + 0.65 * t, 0.6 + 1.2 * t, 0.2, r.uniform(-0.6, 0.6))
        if r.random() < 0.72:
            # the plume: a loose brush drooping to the lee
            top = add((x, y, -12.0), mul(lean, h * 0.985))
            own = r.random()
            for k in range(34):
                t = r.random()
                b = r.random() * 6.28
                q = add(top, (6.0 * t * t, 1.5 * t * t, 24.0 * t))
                d = norm((0.5 * math.cos(b) + 0.35 * t, 0.5 * math.sin(b), 1.0 - 0.7 * t * r.random()))
                T_ = T.needle
                T.needle = T.bark
                T.sliver(q, d, side_of(d), r.uniform(7, 13) * (1.1 - 0.6 * t), 1.5, norm((d[0], d[1], 0.7)), own, 0.4, 0.5 + 0.5 * t, 1.6)
                T.needle = T_
    return T


def marram(seed):
    T = Tree(seed)
    r = T.r
    T.H = 95.0
    for c in range(3):
        cx, cy = r.uniform(-20, 20), r.uniform(-20, 20)
        for _ in range(105):
            a = r.random() * 6.28
            q = 9.0 * math.sqrt(r.random())
            out = r.random() ** 0.7
            d = norm((math.cos(a) * 0.75 * out + 0.12, math.sin(a) * 0.75 * out, 1.0))
            old = r.random() < 0.3
            blade(T, T.bark if old else T.needle, (cx + q * math.cos(a), cy + q * math.sin(a), -6.0), d, r.uniform(55, 108) * (0.7 if old else 1.0), r.uniform(0.7, 1.15), r.uniform(0.5, 1.9), 5, 0.4 + 0.6 * out, r.uniform(0.8, 1.6), 0.0, r.uniform(-0.8, 0.8))
        for _ in range(3):
            # a flowering stem or two, straw-pale
            a = r.random() * 6.28
            d = norm((0.16 * math.cos(a) + 0.08, 0.16 * math.sin(a), 1.0))
            L = r.uniform(85, 118)
            blade(T, T.bark, (cx, cy, -6.0), d, L, 0.9, 0.12, 4, 0.8, 1.6, 0.3)
            blade(T, T.bark, add((cx, cy, -6.0), mul(d, L * 0.84)), d, 17.0, 3.0, 0.1, 4, 1.0, 1.6, 0.4)
            blade(T, T.bark, add((cx, cy, -6.0), mul(d, L * 0.84)), d, 17.0, 3.0, 0.1, 4, 1.0, 1.6, 0.4, 1.57)
    return T


KINDS["Reed"] = (reed, (2, 9, 21))
KINDS["Marram"] = (marram, (6, 13, 29))
