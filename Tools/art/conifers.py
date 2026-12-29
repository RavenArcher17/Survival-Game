"""The conifers' shapes (12-28: the old pines were low-poly lumps): spruce, Scots pine and a wind-bent pine, and the desert's umbrella thorn, every needle a
real sliver, in plain Python so both Blender (a quick look: conifer_preview.py) and Unreal (make_conifers.py) can grow them.

tree(kind, seed) -> {"bark": Buf, "needle": Buf}, in cm, foot at the origin, +Z up; the wind-bent pine streams along +X.
  Bark    uv0 the bark texture's tiling (round the stem, up it); colour R how high up the tree (the Scots pine's bark
          turns orange up there), G a number of the stem's own, B how much snow would lie there, A how far the wind moves it.
  Needles colour R root to tip, G a number of the shoot's own, B how much snow would lie there, A how open to the sky (deep in
          the crown 0); uv0.x how far the wind moves it. Their normals point out of the crown, so it is lit as one mass.
"""
import math
import random

UP = (0.0, 0.0, 1.0)


def add(a, b): return (a[0] + b[0], a[1] + b[1], a[2] + b[2])
def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def mul(a, k): return (a[0] * k, a[1] * k, a[2] * k)
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def lerp(a, b, t): return a + (b - a) * t
def mix(a, b, t): return (lerp(a[0], b[0], t), lerp(a[1], b[1], t), lerp(a[2], b[2], t))
def clamp(x, a=0.0, b=1.0): return a if x < a else b if x > b else x


def norm(a):
    n = math.sqrt(dot(a, a))
    return (a[0] / n, a[1] / n, a[2] / n) if n > 1e-9 else UP


def side_of(d):
    """A direction square to d, level where it can be."""
    s = cross(d, UP)
    return norm(s) if dot(s, s) > 1e-4 else (1.0, 0.0, 0.0)


class Buf:
    def __init__(self):
        self.p, self.n, self.uv, self.c, self.t = [], [], [], [], []

    def v(self, p, n, uv, c):
        self.p.append(p)
        self.n.append(n)
        self.uv.append(uv)
        self.c.append(c)
        return len(self.p) - 1


class Tree:
    def __init__(self, seed):
        self.r = random.Random(seed)
        self.bark, self.needle = Buf(), Buf()
        self.H = 1000.0
        self.heart = (0.0, 0.0, 500.0)   # the crown's middle: its needles' normals point away from it

    def f(self, a, b): return self.r.uniform(a, b)

    # ---- wood
    def stem(self, path, radii, sides, wind, tile=70.0, rough=0.0, flare=None):
        """A tube along path (its radius at each point); wind: how far each point sways. flare(ring, angle) -> x radius."""
        b, own = self.bark, self.r.random()
        d = norm(sub(path[1], path[0]))
        s = side_of(d) if abs(d[2]) < 0.95 else (1.0, 0.0, 0.0)
        round_ = max(1, int(round(2.0 * math.pi * radii[0] / tile)))
        run, rings = 0.0, []
        for i, p in enumerate(path):
            if i:
                run += math.sqrt(dot(sub(p, path[i - 1]), sub(p, path[i - 1])))
            d = norm(sub(path[min(i + 1, len(path) - 1)], path[max(i - 1, 0)]))
            s = norm(sub(s, mul(d, dot(s, d))))
            q = cross(d, s)
            ring = []
            for j in range(sides + 1):
                a = 2.0 * math.pi * j / sides
                n = add(mul(s, math.cos(a)), mul(q, math.sin(a)))
                rad = radii[i] * (flare(i, a) if flare else 1.0)
                if rough and j < sides:
                    rad *= 1.0 + rough * (self.r.random() - 0.5)
                if j == sides:
                    pt = b.p[ring[0]]
                else:
                    pt = add(p, mul(n, rad))
                ring.append(b.v(pt, n, (round_ * j / sides, run / tile), (clamp(p[2] / self.H), own, clamp(n[2]), wind[i])))
            rings.append(ring)
        for i in range(len(rings) - 1):
            for j in range(sides):
                a, c, e, g = rings[i][j], rings[i][j + 1], rings[i + 1][j + 1], rings[i + 1][j]
                b.t.append((a, e, c))
                b.t.append((a, g, e))

    # ---- needles
    def sliver(self, base, d, w, length, width, n, own, snow, open_, wind):
        """One needle: a long thin triangle."""
        b = self.needle
        h = mul(w, width * 0.5)
        i = b.v(sub(base, h), n, (wind, 0.0), (0.0, own, snow, open_))
        b.v(add(base, h), n, (wind, 0.0), (0.0, own, snow, open_))
        b.v(add(base, mul(d, length)), n, (wind, 0.0), (1.0, own, snow, open_))
        b.t.append((i, i + 1, i + 2))

    def crown_normal(self, p, up=0.45, flat=1.0):
        o = sub(p, self.heart)
        o = norm((o[0], o[1], o[2] * flat))
        return norm(add(o, (self.f(-0.25, 0.25), self.f(-0.25, 0.25), up + self.f(-0.15, 0.25))))

    def spray(self, a, d, length, step, needle, width, open_, wind, droop=0.0):
        """A spruce's shoot: needles down both sides of it and along its top, laid forward."""
        own = self.r.random()
        s = side_of(d)
        u = norm(cross(s, d))
        n = max(3, int(length / step))
        for k in range(n):
            t = (k + self.r.random() * 0.6) / n
            p = add(a, add(mul(d, length * t), (0.0, 0.0, -droop * length * t * t)))
            l = needle * (0.75 + 0.35 * self.r.random()) * (1.0 - 0.45 * t * t)
            nn = self.crown_normal(p)
            for row in range(3):
                if row < 2:
                    q = 1.0 if row else -1.0
                    dd = norm(add(add(mul(d, self.f(0.45, 0.8)), mul(s, q * self.f(0.7, 1.0))), mul(u, self.f(-0.25, 0.35))))
                    snow = 0.3
                    w = d
                else:
                    dd = norm(add(add(mul(d, self.f(0.6, 1.0)), mul(u, self.f(0.45, 0.9))), mul(s, self.f(-0.4, 0.4))))
                    snow = 1.0
                    w = s
                self.sliver(p, dd, w, l, width, nn, own, snow, open_, wind)
        self.sliver(add(a, add(mul(d, length * 0.92), (0.0, 0.0, -droop * length))), d, s, needle * 1.2, width, self.crown_normal(a), own, 1.0, open_, wind)

    def tuft(self, p, d, n, needle, width, open_, wind, snow=1.0):
        """A pine's shoot end: a brush of long needles round it, the most of them at its tip."""
        own = self.r.random()
        s = side_of(d)
        u = cross(s, d)
        back = needle * 1.1
        nn0 = self.crown_normal(p, 0.55)
        for k in range(n):
            t = self.r.random() ** 0.6
            a = 2.0 * math.pi * self.r.random()
            o = add(mul(s, math.cos(a)), mul(u, math.sin(a)))
            lay = lerp(1.15, 0.25, t) * self.f(0.7, 1.25)
            dd = norm(add(d, mul(o, lay)))
            nn = norm(add(nn0, mul(o, 0.35)))
            self.sliver(add(p, mul(d, (t - 1.0) * back)), dd, norm(cross(dd, nn0)) if abs(dot(dd, nn0)) < 0.95 else s, needle * self.f(0.75, 1.15), width, nn, own,
                        clamp(snow * (0.35 + 0.65 * o[2] + 0.3)), open_, wind)


def _leaf(self, p, d, length, n, leaflet, width, open_, wind):
    """A thorn tree's leaf: a rib with small leaflets in pairs down it, lying nearly level."""
    own = self.r.random()
    s = side_of(d)
    nn = self.crown_normal(p, 0.8)
    for k in range(n):
        t = (k + 1.0) / n
        q = add(p, add(mul(d, length * t), (0.0, 0.0, -0.18 * length * t * t)))
        l = leaflet * (1.0 - 0.45 * abs(t - 0.45)) * self.f(0.85, 1.2)
        for v in (-1.0, 1.0):
            self.sliver(q, norm(add(add(mul(d, 0.35), mul(s, v)), (0.0, 0.0, self.f(-0.1, 0.35)))), d, l, width, nn, own, 0.6, open_, wind)


Tree.leaf = _leaf


def curve(p0, d0, length, n, bend=(0.0, 0.0, 0.0), wander=0.0, r=None):
    """Points along a branch that starts at p0 along d0 and turns toward bend as it goes."""
    out, p, d = [p0], p0, norm(d0)
    for i in range(n):
        d = norm(add(d, mul(bend, 1.0 / n)))
        if wander:
            d = norm(add(d, (r.uniform(-wander, wander), r.uniform(-wander, wander), r.uniform(-wander, wander))))
        p = add(p, mul(d, length / n))
        out.append(p)
    return out


def at(path, t):
    x = clamp(t) * (len(path) - 1)
    i = min(int(x), len(path) - 2)
    return mix(path[i], path[i + 1], x - i), norm(sub(path[i + 1], path[i]))


def root_flare(rnd, k=0.55, lobes=5):
    ph = rnd.random() * 6.28
    return lambda i, a: 1.0 + (k * (1.0 + 0.6 * math.sin(lobes * a + ph)) if i == 0 else 0.35 * k * (1.0 + 0.6 * math.sin(lobes * a + ph)) if i == 1 else 0.0)


def spruce(seed, full=1.0):
    """12 m: whorls of branches from near the ground to a spire, each sagging and turned up at its end."""
    T = Tree(seed)
    r, H = T.r, 1200.0
    T.H = H
    T.heart = (0.0, 0.0, H * 0.30)
    lean = (r.uniform(-14, 14), r.uniform(-14, 14))
    trunk = [(lean[0] * (t ** 2) + 3.0 * math.sin(t * 9 + seed), lean[1] * (t ** 2) + 3.0 * math.cos(t * 7 + seed), H * t - (12.0 if t == 0 else 0.0)) for t in [0, 0.012, 0.04, 0.12, 0.25, 0.4, 0.55, 0.7, 0.85, 0.985]]
    T.stem(trunk, [16.0 * (1.0 - 0.97 * (k / H)) + 0.6 for k in [0, 12, 48, 144, 300, 480, 660, 840, 1020, 1182]], 14, [0.0] * 6 + [0.05, 0.1, 0.2, 0.35], 44.0, 0.05, root_flare(r))
    trunk_at = lambda z: at(trunk[1:], 0.0)[0] if z < 14 else next((mix(trunk[i], trunk[i + 1], (z - trunk[i][2]) / (trunk[i + 1][2] - trunk[i][2])) for i in range(1, len(trunk) - 1) if trunk[i + 1][2] >= z), trunk[-1])
    z, turn = H * r.uniform(0.07, 0.1), r.random() * 6.28
    while z < H * 0.965:
        t = z / H
        n = 6 if t < 0.8 else 5
        reach = 258.0 * full * ((1.0 - t) ** 0.82) * (1.0 if t > 0.16 else lerp(0.72, 1.0, t / 0.16)) + 9.0
        turn += 2.4
        for k in range(n + (2 if t < 0.7 else 0)):
            between = k >= n
            a = turn + 2 * math.pi * k / n + r.uniform(-0.28, 0.28)
            L = reach * r.uniform(0.74, 1.12) * (0.62 if between else 1.0)
            if r.random() < 0.05 and t < 0.6:
                continue   # (a gap where one broke off)
            zz = z + (r.uniform(-6, 6) if not between else r.uniform(12, 30))
            rise = lerp(-0.22, 0.95, t ** 1.6) + r.uniform(-0.1, 0.1)
            d = (math.cos(a), math.sin(a), rise)
            limb = curve(trunk_at(zz), d, L, 6, (0.0, 0.0, 0.42 - 0.2 * t), 0.03, r)
            # (sagging out of the trunk, then the end turned up)
            limb = [add(p, (0.0, 0.0, -0.20 * L * math.sin(math.pi * min(1.0, i / 5.0)) * (1.0 - t))) for i, p in enumerate(limb)]
            T.stem(limb, [max(0.35, (L * 0.011 + 0.5) * (1.0 - 0.93 * i / 6.0)) for i in range(7)], 5 if L > 90 else 4, [clamp(0.15 + 0.85 * i / 6.0) * (0.35 + 0.65 * t) for i in range(7)], 40.0)
            step = 10.5
            m = max(2, int(L * 0.86 / step))
            for q in range(m):
                s = 0.14 + 0.86 * (q + 0.5 * r.random()) / m
                p, dd = at(limb, s)
                sd = side_of(dd)
                for w in (-1.0, 1.0):
                    l2 = (0.46 * L * (1.0 - s) ** 0.7 + 17.0) * r.uniform(0.75, 1.12)
                    e = norm(add(add(mul(dd, 0.75), mul(sd, w * 0.85)), (0.0, 0.0, r.uniform(-0.28, 0.02))))
                    open_ = clamp(0.18 + 0.82 * (s ** 0.9)) * (0.8 + 0.2 * t)
                    wd = clamp(0.2 + 0.8 * s) * (0.35 + 0.65 * t)
                    if l2 > 42.0:
                        # a long side shoot: its own little ones along it
                        T.spray(p, e, l2, 6.4 * thin(open_), 10.5, 1.9 * thin(open_), open_, wd, 0.16)
                        for g in range(int(l2 / 17.0)):
                            u = 0.25 + 0.68 * (g + r.random() * 0.5) / max(1, int(l2 / 17.0))
                            pp = add(p, add(mul(e, l2 * u), (0.0, 0.0, -0.16 * l2 * u * u)))
                            es = side_of(e)
                            for ww in (-1.0, 1.0):
                                T.spray(pp, norm(add(add(mul(e, 0.8), mul(es, ww * 0.75)), (0, 0, -0.12))), (l2 * 0.42 * (1.0 - u) + 13.0), 6.6 * thin(open_), 9.6, 1.9 * thin(open_), open_, wd, 0.1)
                    else:
                        T.spray(p, e, l2, 6.2 * thin(open_), 10.0, 1.9 * thin(open_), open_, wd, 0.12)
            T.spray(at(limb, 0.9)[0], at(limb, 1.0)[1], 0.12 * L + 13.0, 3.6, 9.5, 1.8, 1.0, 0.35 + 0.65 * t)
        z += lerp(46.0, 17.0, t ** 0.8) * r.uniform(0.85, 1.15)
    top = trunk_at(H * 0.97)
    T.spray(top, UP, H * 0.045, 3.0, 8.5, 1.8, 1.0, 1.0)
    return T


def thin(open_):
    """Deep in the crown the needles are fewer and broader (nobody sees them singly)."""
    return 1.0 if open_ > 0.5 else 1.9


def limb_of_pine(T, p, d, L, bend, open0, tuft_n, needle, width, thick, flat=0.0):
    """A pine's limb: it forks, its forks fork, and each end carries brushes of needles in a pad."""
    r = T.r
    limb = curve(p, d, L, 7, bend, 0.09, r)
    zt = clamp(p[2] / T.H)
    T.stem(limb, [max(0.8, thick * (1.0 - 0.85 * i / 7.0)) for i in range(8)], 7 if thick > 4 else 5, [clamp(0.1 + 0.6 * i / 7.0) * (0.3 + 0.7 * zt) for i in range(8)], 46.0)
    n = max(5, int(L / 15.0))
    for k in range(n):
        s = 0.22 + 0.78 * (k + 0.6 * r.random()) / n
        q, dd = at(limb, s)
        sd = side_of(dd)
        w = 1.0 if k & 1 else -1.0
        l2 = (0.46 * L * (1.0 - 0.74 * s) + 20.0) * r.uniform(0.6, 1.2)
        e = norm(add(add(mul(dd, 0.65), mul(sd, w * r.uniform(0.5, 1.0))), (0.0, 0.0, r.uniform(-0.05, 0.5) * (1.0 - 0.6 * flat))))
        twig = curve(q, e, l2, 4, (0.0, 0.0, 0.45 * (1.0 - 0.7 * flat)), 0.10, r)
        T.stem(twig, [max(0.45, thick * 0.34 * (1.0 - 0.8 * i / 4.0)) for i in range(5)], 4, [clamp(0.3 + 0.7 * i / 4.0) * (0.3 + 0.7 * zt) for i in range(5)], 40.0)
        m = max(3, int(l2 / 8.0))
        for g in range(m):
            u = 0.28 + 0.72 * (g + r.random()) / m
            pp, ee = at(twig, u)
            es = side_of(ee)
            v = r.choice((-1.0, 1.0)) * r.uniform(0.2, 1.0)
            dirn = norm(add(add(mul(ee, 0.6), mul(es, v)), (0.0, 0.0, r.uniform(0.25, 0.95))))
            tip = add(pp, mul(dirn, r.uniform(8.0, 24.0)))
            T.tuft(tip, dirn, tuft_n, needle, width, clamp(open0 + (1.0 - open0) * (0.35 * s + 0.65 * u)), clamp(0.4 + 0.6 * s) * (0.3 + 0.7 * zt))
        T.tuft(twig[-1], at(twig, 1.0)[1], tuft_n + 8, needle, width, 1.0, 0.3 + 0.7 * zt)
    T.tuft(limb[-1], at(limb, 1.0)[1], tuft_n + 10, needle, width, 1.0, 0.3 + 0.7 * zt)


def stubs(T, trunk, radii, lo, hi, n):
    """Dead branches snapped short on the bare trunk."""
    r = T.r
    for _ in range(n):
        t = r.uniform(lo, hi)
        p, d = at(trunk, t)
        a = r.random() * 6.28
        o = norm((math.cos(a), math.sin(a), r.uniform(-0.25, 0.35)))
        L = r.uniform(14, 70)
        path = curve(p, o, L, 3, (0, 0, r.uniform(-0.3, 0.1)), 0.12, r)
        T.stem(path, [2.6, 2.0, 1.5, 0.7], 5, [0.0] * 4, 40.0)


def scots(seed):
    """13 m: a tall bare trunk, its bark orange up high, and a rounded open crown of layered pads."""
    T = Tree(seed)
    r, H = T.r, 1300.0
    T.H = H
    T.heart = (0.0, 0.0, H * 0.62)
    ax, ay = r.uniform(20, 60) * r.choice((-1, 1)), r.uniform(20, 60) * r.choice((-1, 1))
    ts = [0, 0.012, 0.04, 0.12, 0.22, 0.33, 0.45, 0.57, 0.69, 0.8, 0.9, 0.96]
    trunk = [(ax * math.sin(t * 3.0) + 9 * math.sin(t * 11 + seed), ay * math.sin(t * 2.4) + 9 * math.sin(t * 9 + 2 * seed), H * t - (12.0 if t == 0 else 0.0)) for t in ts]
    trunk = [sub(p, (trunk[0][0], trunk[0][1], 0.0)) for p in trunk]
    rad = [21.0 * (1.0 - 0.9 * t) + 0.8 for t in ts]
    T.stem(trunk, rad, 16, [0.0] * 6 + [0.03, 0.06, 0.12, 0.2, 0.3, 0.4], 48.0, 0.06, root_flare(r, 0.45))
    stubs(T, trunk, rad, 0.2, 0.52, 9)
    lo = r.uniform(0.36, 0.46)
    n, turn = 23, r.random() * 6.28
    for k in range(n):
        t = lo + (0.95 - lo) * (k + 0.5 * r.random()) / n
        u = (t - lo) / (0.96 - lo)
        p = next((mix(trunk[i], trunk[i + 1], (H * t - trunk[i][2]) / (trunk[i + 1][2] - trunk[i][2])) for i in range(len(trunk) - 1) if trunk[i + 1][2] >= H * t), trunk[-1])
        turn += 2.4 + r.uniform(-0.35, 0.35)
        L = 300.0 * (math.sin(math.pi * (0.30 + 0.62 * u)) ** 0.8) * r.uniform(0.62, 1.12)
        d = (math.cos(turn), math.sin(turn), lerp(-0.05, 1.0, u ** 1.5) + r.uniform(-0.22, 0.3))
        limb_of_pine(T, p, d, L, (0.0, 0.0, 0.55 * (1.0 - u) + 0.15), 0.3, 32, 20.0, 1.7, 2.4 + L * 0.018, 0.25)
    limb_of_pine(T, trunk[-1], (0.05, 0.05, 1.0), 110.0, (0, 0, 0.3), 0.5, 32, 19.0, 1.7, 2.8)
    return T


def windpine(seed):
    """8.5 m: an old pine the wind has bent: the trunk swept over along +X, its limbs streaming that way in flat pads, the
    windward side nearly bare."""
    T = Tree(seed)
    r, H = T.r, 850.0
    T.H = H
    sweep = r.uniform(0.36, 0.56)
    T.heart = (H * sweep * 0.55, 0.0, H * 0.45)
    ts = [0, 0.02, 0.06, 0.15, 0.27, 0.4, 0.53, 0.66, 0.78, 0.9]
    kink = r.uniform(22, 46)
    ts = [0, 0.02, 0.05, 0.1, 0.16, 0.23, 0.3, 0.37, 0.44, 0.52, 0.6, 0.68, 0.77, 0.86, 0.94]
    trunk = [(H * sweep * (t ** 1.7) - kink * 1.5 * math.sin(t * 6.4) + 9 * math.sin(t * 19 + seed) * min(1.0, t * 8), kink * (math.sin(t * 7.4 + seed) - math.sin(seed)) + 6 * math.sin(t * 23) , H * (t - 0.16 * t * t) - (12.0 if t == 0 else 0.0)) for t in ts]
    rad = [27.0 * (1.0 - 0.88 * (t ** 0.8)) * (1.0 + 0.10 * math.sin(t * 31 + seed)) + 1.0 for t in ts]
    T.stem(trunk, rad, 16, [0.3 * max(0.0, t - 0.35) for t in ts], 50.0, 0.12, root_flare(r, 0.6, 4))
    stubs(T, trunk, rad, 0.2, 0.75, 10)
    n = 24
    for k in range(n):
        t = 0.33 + 0.65 * (k + 0.5 * r.random()) / n
        u = (t - 0.33) / 0.65
        p = at(trunk, t)[0]
        # (mostly downwind, fanned out; the odd short one against it)
        a = r.gauss(0.0, 0.85) if r.random() < 0.85 else math.pi + r.gauss(0.0, 0.5)
        down = 0.5 + 0.5 * math.cos(a)
        L = lerp(105.0, 310.0, down) * (math.sin(math.pi * (0.28 + 0.62 * u)) ** 0.7) * r.uniform(0.6, 1.12)
        d = (math.cos(a), math.sin(a), lerp(0.15, 0.85, u) + r.uniform(-0.2, 0.3))
        limb_of_pine(T, p, d, L, (0.85, 0.0, -0.12), 0.3, 32, 17.5, 1.65, 2.8 + L * 0.018, 0.7)
    limb_of_pine(T, trunk[-1], (0.9, r.uniform(-0.3, 0.3), 0.45), 170.0, (0.5, 0, 0.0), 0.5, 32, 17.5, 1.65, 3.4, 0.7)
    return T


def bow(p, q, lift, n, wander, r):
    """A branch from p to q that climbs first and then runs out level (lift: how much of the climb comes early)."""
    c = (lerp(p[0], q[0], 0.38), lerp(p[1], q[1], 0.38), lerp(p[2], q[2], lift))
    out = []
    for i in range(n + 1):
        t = i / n
        k = wander * math.sin(math.pi * t)
        a = mix(mix(p, c, t), mix(c, q, t), t)
        out.append(add(a, (r.uniform(-k, k), r.uniform(-k, k), r.uniform(-k, k) * 0.6)) if 0 < i < n else a)
    return out


def disc(n, R, r, jitter=0.35):
    """n places spread evenly over a disc."""
    s = R / math.sqrt(n)
    return [(R * math.sqrt((k + 0.5) / n) * math.cos(k * 2.39996) + r.uniform(-s, s) * jitter * 2, R * math.sqrt((k + 0.5) / n) * math.sin(k * 2.39996) + r.uniform(-s, s) * jitter * 2) for k in range(n)]


def thorn(seed):
    """6-7 m tall and 9-11 m across: an umbrella thorn (Vachellia tortilis): two or three trunks leaning apart from one foot,
    forking and forking again up to a flat, open crown of fine leaves with the sky showing through it."""
    T = Tree(seed)
    r = T.r
    H, R = r.uniform(560, 690), r.uniform(440, 560)
    T.H = H
    T.heart = (0.0, 0.0, H * 0.22)
    ex, ey, ea = r.uniform(0.86, 1.0), r.uniform(1.0, 1.14), r.random() * 3.14      # (never a true circle)
    lump = [r.random() * 6.28 for _ in range(3)]

    def place(q, under):
        a = math.atan2(q[1], q[0])
        k = 1.0 + 0.10 * math.sin(2 * a + lump[0]) + 0.08 * math.sin(3 * a + lump[1]) + 0.05 * math.sin(5 * a + lump[2])
        x, y = q[0] * ex * k, q[1] * ey * k
        x, y = x * math.cos(ea) - y * math.sin(ea), x * math.sin(ea) + y * math.cos(ea)
        rho = math.hypot(x, y) / R
        return (x, y, H * (1.0 - 0.15 * rho * rho) + 16.0 * math.sin(x / 95.0 + lump[0]) * math.cos(y / 110.0 + lump[1]) - under)
    nt = r.choice((2, 3, 3))
    turn = r.random() * 6.28
    tops = []
    for k in range(nt):
        a = turn + 6.283 * k / nt + r.uniform(-0.3, 0.3)
        out = r.uniform(70, 135)
        q = (math.cos(a) * out, math.sin(a) * out, H * r.uniform(0.36, 0.48))
        path = bow((math.cos(a) * 9.0, math.sin(a) * 9.0, -14.0), q, 0.42, 9, 5.0, r)
        rad0 = r.uniform(12.5, 16.5)
        T.stem(path, [rad0 * (1.0 - 0.42 * i / 9.0) for i in range(10)], 12, [0.0] * 6 + [0.01, 0.02, 0.03, 0.05], 48.0, 0.16, root_flare(r, 0.55, 3))
        tops.append((path, rad0 * 0.58))
    mains = [place(q, r.uniform(70, 125)) for q in disc(5 * nt, R * 0.66, r)]
    boughs = []
    for m in mains:
        path, rad = min(tops, key=lambda s: dot(sub(s[0][-1], m), sub(s[0][-1], m)) * r.uniform(0.8, 1.2))
        s = r.uniform(0.80, 1.0)
        b = bow(at(path, s)[0], m, r.uniform(0.62, 0.8), 8, 9.0, r)
        th = min(rad * 0.8, 3.4 + 0.012 * math.hypot(m[0], m[1]))
        T.stem(b, [th * (1.0 - 0.62 * i / 8.0) for i in range(9)], 8, [0.05 + 0.18 * i / 8.0 for i in range(9)], 46.0, 0.10)
        boughs.append((b, th * 0.38))
    for q in disc(64, R, r):
        g = place(q, r.uniform(24, 44))
        b, th = min(boughs, key=lambda s: dot(sub(s[0][-1], g), sub(s[0][-1], g)))
        b = bow(at(b, r.uniform(0.55, 1.0))[0], g, r.uniform(0.55, 0.9), 6, 7.0, r)
        T.stem(b, [max(0.9, th * (1.0 - 0.55 * i / 6.0)) for i in range(7)], 5, [0.22 + 0.3 * i / 6.0 for i in range(7)], 42.0)
        a0 = r.random() * 6.28
        for k in range(8):
            a = a0 + 6.283 * k / 8 + r.uniform(-0.35, 0.35)
            l = r.uniform(42, 88)
            e = add(g, (math.cos(a) * l, math.sin(a) * l, 0.0))
            rho = math.hypot(e[0], e[1]) / R
            e = (e[0], e[1], H * (1.0 - 0.15 * rho * rho) + 16.0 * math.sin(e[0] / 95.0 + lump[0]) * math.cos(e[1] / 110.0 + lump[1]) + r.uniform(-14, 8))
            tw = bow(at(b, r.uniform(0.6, 1.0))[0], e, 0.7, 4, 3.0, r)
            T.stem(tw, [0.95, 0.8, 0.65, 0.5, 0.35], 4, [0.5, 0.58, 0.66, 0.74, 0.82], 40.0)
            m = max(5, int(l / 6.5))
            for j in range(m):
                u = 0.22 + 0.78 * (j + r.random()) / m
                pp, dd = at(tw, u)
                sd = side_of(dd)
                v = 1.0 if j & 1 else -1.0
                dirn = norm(add(add(mul(dd, 0.45), mul(sd, v * r.uniform(0.5, 1.0))), (0.0, 0.0, r.uniform(0.0, 0.5))))
                T.leaf(add(pp, mul(dirn, 1.0)), dirn, r.uniform(17.0, 27.0), 8, 7.0, 3.3, clamp(0.55 + 0.45 * u), 0.5 + 0.4 * u)
    return T


KINDS = {"Spruce": (spruce, (11, 23, 37)), "Pine": (scots, (5, 19, 42)), "WindPine": (windpine, (3, 14, 28)), "Thorn": (thorn, (4, 17, 31))}


def tree(name, i):
    fn, seeds = KINDS[name]
    T = fn(seeds[i])
    return T
