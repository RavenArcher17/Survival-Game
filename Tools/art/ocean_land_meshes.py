"""Generated meshes for the Ocean shore's land places (slice 10 look pass: the Upper Town, the village and the places by
the shore were the Old Island's box kit: white boxes with pale gable roofs, a green-roofed shed for the Harpooners' Hall,
rails and discs for the mirrors). Each one carries its own colour per vertex (RGB linear albedo, A roughness) and is drawn
in M_OceanRock (Tools/art/ocean_meshes.py: the colour with the MW rock's grain and bumps over it), or, where it says
"kit", in the look kit's tinted material (bronze, gold, carved wood: WROceanLandParts.cpp OlGenKit).
Safe to re-run: each asset is made again in /Game/Art/Gen.

Run in the editor:   locked.ps1 -Script C:\\Dev\\Wildreach\\Tools\\art\\ocean_land_meshes.py   (WR_OLAND=house_a,jaw makes
                     only those)
Look them over first: python ocean_land_meshes.py --ply <folder> [names]   (PLY files with their colours, no editor)

Frames (cm; +X forward, Z up, the origin on the ground unless said):
  SM_OceanLandHouse_A..D  Saltkin houses, whole: rubble walls of ochre and coral limestone in lime mortar, dressed
                          quoins, patches of lime render, a plinth into the ground (to -160), flagged floor, a door and
                          windows (openings: WROceanLandParts.h OlHouseSpec has their places for the doors and shutters),
                          a tiled roof (fish-scale shell tiles or stone slabs) with its ridge along Y, a chimney on a
                          gable. The front (door) wall faces +X. A small (one room), B long with a heavy slab roof,
                          C a hut, D two storeys.
  SM_OceanLandRuin_A/B    the same broken: roofless, walls down to ragged tops, a gable standing (A), rubble inside.
  SM_OceanLandFloor_A..C  below the Tsunami Line: wave-scoured floors and wall stubs, stones strewn inland (-X).
  SM_OceanLandHall_A      the Harpooners' Hall: a longhouse 24 x 9 m (length along Y), buttressed, a big stone-slab roof,
                          its door in the +Y gable (2 x 3 m), slit windows; no chimney (a louvre on the ridge).
  SM_OceanLandTerrace_A   a house's flagged forecourt 6 x 3 m (the lookout ledge): its top at 0, a retaining wall down
                          to -260 on +X and the sides, a parapet along +X with a gap at +Y for the steps (OlHouse).
  SM_OceanLandDryWall_A   a dry-stone yard wall 5 m along Y, 1.1 m high, coping stones on edge.
  SM_OceanLandWell_A      a round well head (stone coping, dark water) on a flagged apron.
  SM_OceanLandJaw_A       a whale's jawbone 9 m tall standing on its foot at the origin, bowing over toward +X (its tip at
                          x 250, z 880): the Whalebone Arch is two, the Harpooners' Hall wears one pair over its door.
  SM_OceanLandCairn_A     a cairn of beach boulders 2.4 m across, 1.1 m high (a jawbone's foot).
  SM_OceanLandRib_A       a whale's rib, 5.5 m along its curve, rising from the origin and over toward +X to its tip at
                          (330, 0, 465) (WROceanSites.cpp's chapel lays its planks on this line).
  SM_OceanLandVertebra_A  a whale's vertebra 1.2 m across its wings (the chapel's altar), origin under its middle.
  SM_OceanLandShell_A     a cockle 12 cm across, hinge at the origin, opening toward +X, lying on its back.
  SM_OceanLandMirror_A    (kit) a Sunwatch bronze signal mirror 2.5 m across facing +X, its trunnions along Y.
  SM_OceanLandMirrorFace_A(kit) its polished face (the dish's front only), same frame.
  SM_OceanLandStand_A     the mirror's carved sandstone stand, its trunnion seats at z 360 (y +-140).
  SM_OceanLandStand_B     a broken one: the stump and its fallen fork.
  SM_OceanLandPath_A      4 m of the Sunwatch's paved way (3.6 m wide, along X), kerbed, flags missing, sand over it.
  SM_OceanLandSunDisc_A   (kit) a sun-disc standard's disc 2.1 m across its rays, facing +X.
  SM_OceanLandGauge_A     the Tide Clock: a 6 m limestone gauge, origin at its foot (the pool's floor, 150 under mean
                          sea): marks every 30 cm from z 30 to 270 (the mean at z 150), the King Tide's notch at z 570
                          with a wave cut over it, a slot down its +X face for the float, the tide-hour dial at z 430.
  SM_OceanLandBasin_A     the Tide Clock's carved basin round the gauge: kerbs 9 x 7 m, steps down on -X, its floor at
                          z -150 (the origin at the rim's top on its middle).
  SM_OceanLandKelpPit_A   a stone-lined kelp-burning pit 2.6 m across with its ash crust; _B its ash heap.
  SM_OceanLandSaltPans_A/B a terrace of salt pans 20 m along Y, 4.2 m deep, the retaining wall on +X down to -220.
  SM_OceanLandSaltHeap_A  a heap of raked salt.
  SM_OceanLandSlip_A      the Shipwright's stone slipway, 22 m along +X (down into the water), 5.2 m wide.
  SM_OceanLandShellWall_A the Gate of Shells' wall: 8 m along Y, 2.2 m thick, 4 m to its walk and a 1.2 m parapet on
                          the -X (outer) face, slits, shells set in the outer face; a footing to -300.
  SM_OceanLandGatehouse_A the gate: two towers and the gate between (a lintel 5.2 m long under a relieving panel
                          carved with a great scallop), the passage 3.6 m wide along X, the outer face -X.
  SM_OceanLandRockPool_A/B a rock pool's rim (2-3 m), weed and barnacles; its floor at -30 (water: the code's plane).
  SM_OceanLandBlowhole_A  a blowhole's collar of wet black rock round its throat, salt crust round it.
  SM_OceanLandWeir_A      6 m of a fish weir's curved dry-stone wall along Y.
  SM_OceanLandOysters_A   an oyster clump 70 cm across.
  SM_OceanLandNest_A      a turtle nest pit in the sand (a dished mound); SM_OceanLandTrack_A a turtle's track 10 m
                          along +X; SM_OceanLandTurtle_A (kit) a carved turtle 30 cm long for a fence post's top.
  SM_OceanLandBollard_A   (kit) a cast bronze bollard 3.8 m (the Chain Anchors), its eye at z 300 on +X; SM_OceanLandPlinth_A
                          its stepped stone plinth (top at z 90); SM_OceanLandLink_A / _B (kit) a stud-link 1 m long along
                          X, whole / snapped.
  Round 2: SM_OceanLandRib_B (the chapel's pointed rib, its tip at (255, 0, 630)), SM_OceanLandAshStain_A (a ragged ash
                          stain 4 m across), SM_OceanLandCarapace_A (a turtle's shell 1.6 m long, half sunk),
                          SM_OceanLandChannel_A (a brine channel 4 m along Y between blocks of pans).
  SM_OceanLandColossus_A  the Drowned Colossus: the Sunwatch's champion 40 m tall lying face-down along X (head +X, its
                          right cheek to -Y, the right arm reaching past the head to x 2980), the origin on the floor under
                          its hips; parts down to -150. Back eaten into coral-grown hollows, barnacles at the tide.
"""
import math
import os
import random
import sys

try:
    import unreal
    UE = True
except Exception:
    UE = False

PI = math.pi
ONLY = [n.strip() for n in os.environ.get("WR_OLAND", "").split(",") if n.strip()]


# ================================================================================================ maths

def add(a, b):
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def mul(a, k):
    return (a[0] * k, a[1] * k, a[2] * k)


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def norm(a):
    ln = math.sqrt(dot(a, a)) or 1.0
    return (a[0] / ln, a[1] / ln, a[2] / ln)


def lerp(a, b, t):
    return a + (b - a) * t


def clamp(x, a=0.0, b=1.0):
    return a if x < a else b if x > b else x


def smooth(a, b, x):
    t = clamp((x - a) / (b - a)) if b != a else (1.0 if x >= a else 0.0)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    t = clamp(t)
    return tuple(a[k] + (b[k] - a[k]) * t for k in range(len(a)))


def tone(c, k):
    return (c[0] * k, c[1] * k, c[2] * k, c[3])


def h01(*a):
    n = 0x9E3779B1
    for v in a:
        n = ((n ^ (int(v) & 0xFFFFFFFF)) * 0x85EBCA6B) & 0xFFFFFFFF
        n ^= n >> 13
    n = (n * 0xC2B2AE35) & 0xFFFFFFFF
    n ^= n >> 16
    return (n & 0xFFFF) / 65535.0


def fbm(x, y, z, seed, octaves=3):
    """Smooth value noise in -1..1 (make_meshes.py's)."""
    def h(i, j, k):
        n = (i * 73856093) ^ (j * 19349663) ^ (k * 83492791) ^ (seed * 2654435761)
        n = (n ^ (n >> 13)) * 1274126177
        return ((n ^ (n >> 16)) & 0xFFFF) / 32767.5 - 1.0

    def one(x, y, z):
        i, j, k = math.floor(x), math.floor(y), math.floor(z)
        fx, fy, fz = x - i, y - j, z - k
        sx, sy, sz = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy), fz * fz * (3 - 2 * fz)
        a0 = h(i, j, k) + (h(i + 1, j, k) - h(i, j, k)) * sx
        a1 = h(i, j + 1, k) + (h(i + 1, j + 1, k) - h(i, j + 1, k)) * sx
        b0 = h(i, j, k + 1) + (h(i + 1, j, k + 1) - h(i, j, k + 1)) * sx
        b1 = h(i, j + 1, k + 1) + (h(i + 1, j + 1, k + 1) - h(i, j + 1, k + 1)) * sx
        a = a0 + (a1 - a0) * sy
        b = b0 + (b1 - b0) * sy
        return a + (b - a) * sz
    total, amp, f, nrm = 0.0, 1.0, 1.0, 0.0
    for _ in range(octaves):
        total += amp * one(x * f, y * f, z * f)
        nrm += amp
        amp *= 0.5
        f *= 2.03
    return total / nrm


def spline(ctrl, n):
    """n points (ends included) on a Catmull-Rom curve through the control points."""
    P = [ctrl[0]] + list(ctrl) + [ctrl[-1]]
    segs = len(ctrl) - 1
    out = []
    for i in range(n):
        u = i / (n - 1) * segs
        k = min(int(u), segs - 1)
        t = u - k
        p0, p1, p2, p3 = P[k], P[k + 1], P[k + 2], P[k + 3]
        out.append(tuple(0.5 * (2 * p1[m] + (p2[m] - p0[m]) * t + (2 * p0[m] - 5 * p1[m] + 4 * p2[m] - p3[m]) * t * t
                                + (3 * p1[m] - p0[m] - 3 * p2[m] + p3[m]) * t * t * t) for m in range(3)))
    return out


# ================================================================================================ the mesh

class Mesh:
    """Points (each with the colour current when it was made), and triangles wound to the engine's front (Raw's rule:
    the DynamicMesh's front is cross(c - a, b - a))."""

    def __init__(self):
        self.pts, self.cols, self.tris = [], [], []
        self.cur = (0.5, 0.48, 0.42, 0.9)

    def pt(self, p, col=None):
        self.pts.append((float(p[0]), float(p[1]), float(p[2])))
        self.cols.append(col if col is not None else self.cur)
        return len(self.pts) - 1

    def face(self, a, b, c, out):
        pa, pb, pc = self.pts[a], self.pts[b], self.pts[c]
        u = (pb[0] - pa[0], pb[1] - pa[1], pb[2] - pa[2])
        v = (pc[0] - pa[0], pc[1] - pa[1], pc[2] - pa[2])
        n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
        self.tris.append((a, c, b) if n[0] * out[0] + n[1] * out[1] + n[2] * out[2] >= 0 else (a, b, c))

    def quad(self, a, b, c, d, out):
        self.face(a, b, c, out)
        self.face(a, c, d, out)

    def grid(self, ids, out_of, wrap=True):
        rows, cols = len(ids), len(ids[0])
        for i in range(rows - 1):
            for j in range(cols if wrap else cols - 1):
                a, b, c, d = ids[i][j], ids[i][(j + 1) % cols], ids[i + 1][(j + 1) % cols], ids[i + 1][j]
                ctr = [sum(self.pts[k][m] for k in (a, b, c, d)) / 4.0 for m in range(3)]
                o = out_of(ctr)
                self.face(a, b, c, o)
                self.face(a, c, d, o)

    def fan(self, ring, centre, out, col=None):
        c = self.pt(centre, col)
        for j in range(len(ring)):
            self.face(c, ring[j], ring[(j + 1) % len(ring)], out)

    def recolour(self, i0, fn):
        for k in range(i0, len(self.pts)):
            self.cols[k] = fn(self.pts[k], self.cols[k])

    def move(self, i0, fn):
        for k in range(i0, len(self.pts)):
            self.pts[k] = fn(self.pts[k])


def stone(m, c, half, ax=None, e=0.3, nu=5, nv=10, disp=None, col=None):
    """A rounded block (a superellipsoid: e small boxy with worn arrises, 1 an ellipsoid) at c, half sizes along its
    three axes."""
    ax = ax or ((1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0))
    if col is not None:
        m.cur = col
    sp = lambda v, p: math.copysign(abs(v) ** p, v)
    rings = []
    for i in range(1, nu):
        lat = -PI / 2 + PI * i / nu
        cl, sl = sp(math.cos(lat), e), sp(math.sin(lat), e)
        ring = []
        for j in range(nv):
            lon = 2 * PI * j / nv + (PI / nv if nv % 4 == 0 else 0.0)
            l0, l1, l2 = half[0] * cl * sp(math.cos(lon), e), half[1] * cl * sp(math.sin(lon), e), half[2] * sl
            off = (ax[0][0] * l0 + ax[1][0] * l1 + ax[2][0] * l2, ax[0][1] * l0 + ax[1][1] * l1 + ax[2][1] * l2, ax[0][2] * l0 + ax[1][2] * l1 + ax[2][2] * l2)
            p = (c[0] + off[0], c[1] + off[1], c[2] + off[2])
            if disp:
                d = disp(p)
                nn = norm(off)
                p = (p[0] + nn[0] * d, p[1] + nn[1] * d, p[2] + nn[2] * d)
            ring.append(m.pt(p))
        rings.append(ring)
    m.grid(rings, lambda q: sub(q, c))
    m.fan(rings[0], sub(c, mul(ax[2], half[2])), mul(ax[2], -1.0))
    m.fan(rings[-1], add(c, mul(ax[2], half[2])), ax[2])


def box(m, c, half, ax=None, col=None):
    """A plain box (cores, hidden fills), shared corners."""
    ax = ax or ((1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0))
    if col is not None:
        m.cur = col
    ids = []
    for sz in (-1, 1):
        for (sx, sy) in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            ids.append(m.pt(add(c, add(add(mul(ax[0], sx * half[0]), mul(ax[1], sy * half[1])), mul(ax[2], sz * half[2])))))
    for a, b, cc, d in ((0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)):
        ctr = mul(add(add(m.pts[ids[a]], m.pts[ids[b]]), add(m.pts[ids[cc]], m.pts[ids[d]])), 0.25)
        m.quad(ids[a], ids[b], ids[cc], ids[d], sub(ctr, c))


def tube(m, path, radius, na=12, side=None, disp=None, caps=True, colf=None):
    """A ring swept along a path; radius(t, th) the ring's radius at t (0..1 along) and angle th; side(p, T) the frame's
    first axis; disp(p, t, th) pushes each point out; colf(p, t, th) its colour."""
    n = len(path)
    T = [norm(sub(path[min(n - 1, i + 1)], path[max(0, i - 1)])) for i in range(n)]
    rings, prev = [], None
    for i in range(n):
        t = i / (n - 1)
        if side is not None:
            ref = side(path[i], T[i])
        elif prev is not None:
            ref = prev
        else:
            ref = (0.0, 0.0, 1.0) if abs(T[0][2]) < 0.9 else (1.0, 0.0, 0.0)
        A = norm(sub(ref, mul(T[i], dot(ref, T[i]))))
        prev = A
        B = cross(T[i], A)
        ring = []
        for j in range(na):
            th = 2 * PI * j / na
            ra, rb = radius(t, th)
            off = add(mul(A, math.cos(th) * ra), mul(B, math.sin(th) * rb))
            p = add(path[i], off)
            if disp:
                p = add(p, mul(norm(off), disp(p, t, th)))
            ring.append(m.pt(p, colf(p, t, th) if colf else None))
        rings.append(ring)

    def out_of(c):
        k = min(range(n), key=lambda q: (path[q][0] - c[0]) ** 2 + (path[q][1] - c[1]) ** 2 + (path[q][2] - c[2]) ** 2)
        return sub(c, path[k])
    m.grid(rings, out_of)
    if caps:
        m.fan(rings[0], path[0], mul(T[0], -1.0), m.cols[rings[0][0]])
        m.fan(rings[-1], path[-1], T[-1], m.cols[rings[-1][0]])
    return rings


def lathe(m, base, axis, prof, nseg, colf=None, disp=None, a0=0.0, a1=2 * PI, closed=True, caps=True):
    """Points (h, r) of a profile turned round an axis from base (h along it); colf(p, h, r, a) colours each point."""
    ax = norm(axis)
    ref = (1.0, 0.0, 0.0) if abs(ax[0]) < 0.9 else (0.0, 0.0, 1.0)
    u = norm(sub(ref, mul(ax, dot(ref, ax))))
    v = cross(ax, u)
    rings = []
    segs = nseg if closed else nseg + 1
    for (h, r) in prof:
        ring = []
        for j in range(segs):
            a = a0 + (a1 - a0) * j / nseg
            d = add(mul(u, math.cos(a)), mul(v, math.sin(a)))
            p = add(add(base, mul(ax, h)), mul(d, r))
            if disp:
                p = add(p, mul(d, disp(p, h, r, a)))
            ring.append(m.pt(p, colf(p, h, r, a) if colf else None))
        rings.append(ring)

    def out_of(c):
        h = dot(sub(c, base), ax)
        q = sub(sub(c, base), mul(ax, h))
        return q if dot(q, q) > 1e-6 else ax
    for i in range(len(rings) - 1):
        for j in range(nseg):
            a, b, c, d = rings[i][j], rings[i][(j + 1) % segs], rings[i + 1][(j + 1) % segs], rings[i + 1][j]
            ctr = mul(add(add(m.pts[a], m.pts[b]), add(m.pts[c], m.pts[d])), 0.25)
            # the outward hint: away from the axis, or along the profile's own turn where it is a face (a cap)
            h0, h1 = prof[i][0], prof[i + 1][0]
            r0, r1 = prof[i][1], prof[i + 1][1]
            radial = out_of(ctr)
            # (the profile's normal: (dr, -dh) turned into 3D)
            nh, nr = -(r1 - r0), (h1 - h0)
            o = add(mul(ax, nh), mul(norm(radial), nr))
            m.quad(a, b, c, d, o)
    if caps and closed:
        if prof[0][1] > 0.5:
            m.fan(rings[0], add(base, mul(ax, prof[0][0])), mul(ax, -1.0 if prof[1][0] >= prof[0][0] else 1.0), m.cols[rings[0][0]])
        if prof[-1][1] > 0.5:
            m.fan(rings[-1], add(base, mul(ax, prof[-1][0])), mul(ax, 1.0 if prof[-1][0] >= prof[-2][0] else -1.0), m.cols[rings[-1][0]])
    return rings


# ================================================================================================ palettes

MORTAR = (0.5, 0.48, 0.43, 0.95)
OCHRE = (0.55, 0.32, 0.12, 0.92)
LIME = (0.62, 0.49, 0.34, 0.9)
LIME_PALE = (0.68, 0.57, 0.43, 0.9)
GREY = (0.3, 0.29, 0.27, 0.92)
RENDER = (0.74, 0.63, 0.46, 0.95)
DAMP = (0.2, 0.21, 0.16, 0.8)
WEED = (0.07, 0.075, 0.04, 0.6)
BARNACLE = (0.5, 0.49, 0.44, 0.95)
LICHEN_O = (0.58, 0.4, 0.12, 0.95)
LICHEN_G = (0.42, 0.45, 0.36, 0.95)
MOSS = (0.1, 0.12, 0.05, 0.95)
SOOT = (0.05, 0.045, 0.04, 0.95)
SAND = (0.56, 0.5, 0.38, 0.95)
TIMBER = (0.13, 0.095, 0.065, 0.85)
BONE = (0.6, 0.56, 0.48, 0.8)
BONE_PALE = (0.7, 0.68, 0.61, 0.85)
SANDSTONE = (0.5, 0.34, 0.19, 0.9)
SALT = (0.82, 0.81, 0.77, 0.75)


def stone_colour(rnd, mixo=0.45):
    """A rubble stone of the coast: pale coral limestone or ochre, now and then a grey one, each its own shade."""
    r = rnd.random()
    c = mix(LIME, OCHRE, rnd.random() * 1.2) if r < mixo else mix(LIME, LIME_PALE, rnd.random())
    if rnd.random() < 0.18:
        c = mix(c, (0.64, 0.42, 0.33, 0.9), 0.7)                      # (coral limestone, pinkish)
    if rnd.random() < 0.1:
        c = mix(c, GREY, 0.7)
    return tone(c, 0.82 + 0.3 * rnd.random())


# ================================================================================================ masonry

def course_heights(keys, ch):
    ks = sorted(set(round(k, 1) for k in keys))
    zs = [ks[0]]
    for a, b in zip(ks, ks[1:]):
        n = max(1, int(round((b - a) / ch)))
        for i in range(1, n + 1):
            zs.append(a + (b - a) * i / n)
    return zs


def cut(ivs, a, b):
    out = []
    for (x0, x1) in ivs:
        if b <= x0 or a >= x1:
            out.append((x0, x1))
            continue
        if a > x0:
            out.append((x0, a))
        if b < x1:
            out.append((b, x1))
    return out


class Run:
    """A straight wall: its centre line from o (x, y) along t for L, outward n, T thick."""

    def __init__(self, o, t, n, L, T):
        self.o, self.t, self.n, self.L, self.T = o, t, n, L, T

    def at(self, u, out, z):
        return (self.o[0] + self.t[0] * u + self.n[0] * out, self.o[1] + self.t[1] * u + self.n[1] * out, z)

    def axes(self):
        return ((self.t[0], self.t[1], 0.0), (self.n[0], self.n[1], 0.0), (0.0, 0.0, 1.0))


def lay(m, rnd, run, zs, top=None, obst=(), trim=lambda k: (0.0, 0.0), quoin=(True, True), lens=(26.0, 58.0), e=0.27,
        colf=None, seed=0, wear=1.0, plinth_out=5.0, keep=None, core=MORTAR, gap=1.6, rubble=0.3):
    """Stones over a run, course by course (zs the course boundaries): each course from trim(k) at its ends, cut round
    the obstacles (u0, u1, z0, z1) and under the top(u) line; the corner stones dressed (quoins); a mortar core behind
    the joints. keep(u, zc, k) False leaves a stone out (a ruin's gaps)."""
    ax = run.axes()
    for k in range(len(zs) - 1):
        zc0, zc1 = zs[k], zs[k + 1]
        a0, a1 = trim(k)
        u0, u1 = -a0, run.L + a1
        ivs = [(u0, u1)]
        if top is not None:
            zm = zc0 + (zc1 - zc0) * 0.55
            segs, cur = [], None
            steps = max(2, int((u1 - u0) / 4.0))
            for i in range(steps + 1):
                u = u0 + (u1 - u0) * i / steps
                ok = top(u) >= zm
                if ok and cur is None:
                    cur = u
                if not ok and cur is not None:
                    segs.append((cur, u))
                    cur = None
            if cur is not None:
                segs.append((cur, u1))
            ivs = segs
        for (ou0, ou1, oz0, oz1) in obst:
            if min(zc1, oz1) - max(zc0, oz0) > 1.0:
                ivs = cut(ivs, ou0, ou1)
        ivs = [iv for iv in ivs if iv[1] - iv[0] > 8.0]
        hz = (zc1 - zc0) * 0.5
        under = zc1 <= 0.5
        for (a, b) in ivs:
            pieces = []
            u = a
            # the corner stones (quoins) where this course reaches the run's own ends
            q0 = quoin[0] and a0 > -0.5 and abs(a - u0) < 0.5
            q1 = quoin[1] and a1 > -0.5 and abs(b - u1) < 0.5
            ql0 = run.T + rnd.uniform(22.0, 40.0)
            ql1 = run.T + rnd.uniform(22.0, 40.0)
            if q0 and b - a > ql0 + 10.0:
                pieces.append((a, a + ql0, True))
                u = a + ql0
            end = b - ql1 if (q1 and b - u > ql1 + 10.0) else b
            while u < end - 1.0:
                ln = rnd.uniform(*lens) * (1.25 if under else 1.0)
                if end - (u + ln) < lens[0] * 0.55:
                    ln = end - u
                pieces.append((u, u + ln, False))
                u += ln
            if end < b - 0.5:
                pieces.append((end, b, True))
            for (s0, s1, isq) in pieces:
                uc, zc = (s0 + s1) * 0.5, (zc0 + zc1) * 0.5
                if keep is not None and not keep(uc, zc, k):
                    continue
                g = gap * (0.6 if isq else 1.0) + rnd.uniform(0.0, 1.2) * wear
                hl = (s1 - s0) * 0.5 - g * 0.5
                shrink = 0.0 if isq else rnd.uniform(0.0, hz * rubble) * wear
                hh = hz - g * 0.5 - shrink
                out = rnd.uniform(-1.0, 1.4) + (plinth_out if under else 0.0)
                hd = run.T * 0.5 + (plinth_out * 0.5 if under else 0.0) - rnd.uniform(0.0, 1.5)
                c = run.at(uc, out * 0.5, zc + rnd.uniform(-1.0, 1.0) * shrink)
                col = colf(uc, zc, isq, rnd) if colf else stone_colour(rnd)
                ee = (0.16 + 0.12 * wear) if isq else e + rnd.uniform(-0.04, 0.1) * wear
                sd = rnd.randrange(997)
                amp = (1.1 if isq else 1.8) * wear
                sax = ax
                if not isq and rubble > 0.1:
                    # (rubble: each stone a little off true, rolled in the wall's face)
                    a = math.radians(rnd.uniform(-5.0, 5.0) * rubble * 3.0)
                    t0, up = ax[0], ax[2]
                    sax = (add(mul(t0, math.cos(a)), mul(up, math.sin(a))), ax[1], add(mul(t0, -math.sin(a)), mul(up, math.cos(a))))
                stone(m, c, (hl, hd, hh), sax, e=ee, nu=5, nv=10, col=col,
                      disp=lambda p, s=sd, a=amp: a * fbm(p[0] / 26.0, p[1] / 26.0, p[2] / 26.0, seed + s, 2))
            # the core behind the joints
            if core is not None and b - a > 2.0:
                kept = [pc for pc in pieces if keep is None or keep((pc[0] + pc[1]) * 0.5, (zc0 + zc1) * 0.5, k)]
                if kept:
                    ca, cb = min(pc[0] for pc in kept), max(pc[1] for pc in kept)
                    box(m, run.at((ca + cb) * 0.5, 0.0, (zc0 + zc1) * 0.5), ((cb - ca) * 0.5 - 1.0, run.T * 0.5 - 6.0, hz), ax, col=core)


def render_patch(m, run, u0, u1, z0, z1, field, obst=(), top=None, step=9.0, seed=0, colf=None, proud=3.2):
    """Lime render over part of a run's outer face: a sheet proud of the stones where field(u, z) > 0, its edges
    ragged and turned back to the wall, cut round the openings."""
    nu, nz = int((u1 - u0) / step) + 1, int((z1 - z0) / step) + 1

    def inside(i, j):
        u, z = u0 + (i + 0.5) * step, z0 + (j + 0.5) * step
        if top is not None and z > top(u) - 6.0:
            return False
        for (a, b, c, d) in obst:
            if a - 3.0 < u < b + 3.0 and c - 3.0 < z < d + 3.0:
                return False
        return field(u, z) > 0.0
    cells = {(i, j) for i in range(nu) for j in range(nz) if inside(i, j)}
    if not cells:
        return
    front, back = {}, {}
    used = set()
    for (i, j) in cells:
        for (di, dj) in ((0, 0), (1, 0), (0, 1), (1, 1)):
            used.add((i + di, j + dj))

    def node(i, j):
        if (i, j) in front:
            return front[(i, j)], back[(i, j)]
        edge = not all(c in cells for c in ((i - 1, j - 1), (i, j - 1), (i - 1, j), (i, j)))
        u = u0 + i * step + (fbm(i * 0.9, j * 0.9, 3.0, seed + 41) * step * 0.9 if edge else 0.0)
        z = z0 + j * step + (fbm(i * 0.9, j * 0.9, 9.0, seed + 43) * step * 0.9 if edge else 0.0)
        bump = 0.7 * fbm(u / 20.0, z / 20.0, 1.0, seed + 47, 2)
        col = colf(u, z) if colf else RENDER
        f = m.pt(run.at(u, run.T * 0.5 + proud + bump, z), col)
        b = m.pt(run.at(u, run.T * 0.5 - 1.0, z), tone(col, 0.8))
        front[(i, j)], back[(i, j)] = f, b
        return f, b
    nrm = (run.n[0], run.n[1], 0.0)
    for (i, j) in cells:
        a, b, c, d = node(i, j)[0], node(i + 1, j)[0], node(i + 1, j + 1)[0], node(i, j + 1)[0]
        m.quad(a, b, c, d, nrm)
        # the sheet's edge where the next cell is bare
        for (di, dj, e0, e1) in ((-1, 0, (0, 0), (0, 1)), (1, 0, (1, 0), (1, 1)), (0, -1, (0, 0), (1, 0)), (0, 1, (0, 1), (1, 1))):
            if (i + di, j + dj) not in cells:
                fa, ba = node(i + e0[0], j + e0[1])
                fb, bb = node(i + e1[0], j + e1[1])
                ctr = run.at(u0 + (i + 0.5 + di * 0.5) * step, 0.0, z0 + (j + 0.5 + dj * 0.5) * step)
                o = (run.t[0] * di, run.t[1] * di, float(dj))
                m.quad(fa, fb, bb, ba, o)


# ================================================================================================ roofs

def tile_roof(m, rnd, L, D, H, pitch, over_e=34.0, over_v=26.0, kind="shell", seed=0, hole=None, sag=0.0, mossy=0.5):
    """Two pitches over a D x L house (ridge along Y), courses of tiles laid from the eaves up: fish-scale shell tiles
    (cream to peach, round-bottomed) or stone slabs (grey-brown, diminishing up the roof); the ridge capped; sarking
    under. hole = (v0, v1, y0, y1, side): a patch left as bare laths (the village's sailcloth goes over it)."""
    tp = math.tan(math.radians(pitch))
    cp, sp_ = math.cos(math.radians(pitch)), math.sin(math.radians(pitch))
    ze = H + 8.0 - over_e * tp
    span = (D * 0.5 + over_e) / cp
    ridge = H + 8.0 + D * 0.5 * tp
    y0, y1 = -L * 0.5 - over_v, L * 0.5 + over_v
    shell = kind == "shell"
    thick = 3.2 if shell else 5.5
    for s in (1, -1):
        eave = (s * (D * 0.5 + over_e), 0.0, ze)
        up = (-s * cp, 0.0, sp_)
        nn = (s * sp_, 0.0, cp)

        def P(v, y, lift):
            sg = sag * math.sin(PI * clamp((y - y0) / (y1 - y0))) * math.sin(PI * clamp(v / span))
            return (eave[0] + up[0] * v + nn[0] * (lift - sg), y, eave[2] + up[2] * v + nn[2] * (lift - sg))
        # the sarking under the tiles (dark boards), seen from inside and under the eaves
        a, b, c, d = m.pt(P(0, y0, -0.5), TIMBER), m.pt(P(0, y1, -0.5), TIMBER), m.pt(P(span, y1, -0.5), TIMBER), m.pt(P(span, y0, -0.5), TIMBER)
        m.quad(a, b, c, d, mul(nn, -1.0))
        # the verge boards at the gable ends
        for yy, o in ((y0, (0, -1, 0)), (y1, (0, 1, 0))):
            a, b, c, d = m.pt(P(0, yy, -6.0), TIMBER), m.pt(P(span, yy, -6.0), TIMBER), m.pt(P(span, yy, thick + 1.0), TIMBER), m.pt(P(0, yy, thick + 1.0), TIMBER)
            m.quad(a, b, c, d, o)
        # (the fascia along the eave)
        a, b, c, d = m.pt(P(0, y0, -6.0), TIMBER), m.pt(P(0, y1, -6.0), TIMBER), m.pt(P(0, y1, 0.5), TIMBER), m.pt(P(0, y0, 0.5), TIMBER)
        m.quad(a, b, c, d, mul(up, -1.0))
        v = 0.0
        ci = 0
        while v < span - 4.0:
            t = v / span
            expo = (18.0 if shell else lerp(34.0, 22.0, t)) * rnd.uniform(0.94, 1.06)
            v1 = min(span, v + expo)
            y = y0 + (0.0 if ci % 2 == 0 else -rnd.uniform(4.0, 9.0))
            while y < y1 - 2.0:
                w = (rnd.uniform(17.0, 21.0) if shell else rnd.uniform(28.0, 62.0))
                ya, yb = max(y0, y), min(y1, y + w)
                y += w
                if yb - ya < 5.0:
                    continue
                yc = (ya + yb) * 0.5
                if hole and hole[4] == s and hole[0] < (v + v1) * 0.5 < hole[1] and hole[2] < yc < hole[3]:
                    continue
                # each tile's colour: the roof's own mix, lichen and moss in patches, dirt toward the eaves
                if shell:
                    base = mix((0.7, 0.58, 0.44, 0.55), (0.72, 0.46, 0.32, 0.55), rnd.random() * 0.9)
                    if rnd.random() < 0.15:
                        base = mix(base, (0.58, 0.46, 0.46, 0.5), 0.6)
                else:
                    base = mix((0.36, 0.31, 0.25, 0.85), (0.5, 0.41, 0.3, 0.85), rnd.random())
                base = tone(base, 0.86 + 0.24 * rnd.random())
                lk = fbm(yc / 90.0, v / 90.0, s * 3.0, seed + 5)
                if lk > 0.18:
                    base = mix(base, LICHEN_O if (h01(seed, int(yc), int(v)) < 0.5) else LICHEN_G, 0.55 * smooth(0.18, 0.5, lk))
                mk = fbm(yc / 70.0, v / 60.0, s * 7.0, seed + 9) + (0.25 if s < 0 else 0.0) * mossy + 0.35 * smooth(80.0, 0.0, v) * mossy
                if mk > 0.35:
                    base = mix(base, (0.2, 0.22, 0.12, 0.95), 0.5 * smooth(0.4, 0.8, mk))
                base = mix(base, (0.2, 0.19, 0.16, 0.9), 0.35 * smooth(60.0, 0.0, v))
                lift = thick * rnd.uniform(0.85, 1.2)
                tw = rnd.uniform(-0.8, 0.8) * (1.0 if shell else 2.0)
                g = 0.6 if shell else 1.4
                ya2, yb2 = ya + g, yb - g
                n_e = 5 if shell else 2
                bot, topp, lip = [], [], []
                for q in range(n_e):
                    f = q / (n_e - 1)
                    yy = lerp(ya2, yb2, f)
                    scal = (4.5 * (1.0 - (2.0 * f - 1.0) ** 2)) if shell else 0.0
                    vb = max(0.0, v - scal)
                    l0 = lift + tw * (f - 0.5)
                    bot.append(m.pt(P(vb, yy, l0), base))
                    lip.append(m.pt(P(vb + 0.5, yy, l0 - thick - 1.0), tone(base, 0.6)))
                    topp.append(m.pt(P(min(span + 3.0, v1 + 6.0), yy, 0.4), tone(base, 0.9)))
                for q in range(n_e - 1):
                    m.quad(bot[q], bot[q + 1], topp[q + 1], topp[q], nn)
                    m.quad(lip[q], lip[q + 1], bot[q + 1], bot[q], mul(up, -1.0))
                # the tile's sides (a sliver of shadow between tiles)
                for (q, sgn) in ((0, -1.0), (n_e - 1, 1.0)):
                    sb = m.pt(P(v, lerp(ya2, yb2, q / (n_e - 1)), 0.0), tone(base, 0.5))
                    m.face(bot[q], topp[q], sb, (0.0, sgn, 0.0))
            v = v1
            ci += 1
        if hole and hole[4] == s:
            # the bare laths over the hole
            for k in range(int((hole[1] - hole[0]) / 26.0) + 1):
                vv = hole[0] + k * 26.0
                lat = [m.pt(P(vv, hole[2], 1.0), TIMBER), m.pt(P(vv, hole[3], 1.0), TIMBER), m.pt(P(vv + 5.0, hole[3], 1.0), TIMBER), m.pt(P(vv + 5.0, hole[2], 1.0), TIMBER)]
                m.quad(lat[0], lat[1], lat[2], lat[3], nn)
    # the ridge: half-round ridge tiles along it, each overlapping the last
    ry = y0 - 4.0
    rc = (0.42, 0.38, 0.32, 0.8) if not shell else (0.55, 0.5, 0.43, 0.6)
    while ry < y1 + 4.0:
        ln = rnd.uniform(30.0, 36.0)
        r = 11.0 if shell else 13.0
        col = tone(mix(rc, MOSS, 0.4 * smooth(0.3, 0.7, fbm(ry / 80.0, 0.0, 2.0, seed + 13))), 0.85 + 0.25 * rnd.random())
        rings = []
        for yy in (ry, ry + ln):
            ring = []
            for q in range(9):
                a = PI * q / 8
                ring.append(m.pt((math.cos(a) * r * 1.05, yy, ridge + thick - 2.0 + math.sin(a) * r * 0.85 + (yy - ry) * 0.03), col))
            rings.append(ring)
        for q in range(8):
            mid = ((rings[0][q] + rings[0][q + 1]) // 2)
            ctr = mul(add(m.pts[rings[0][q]], m.pts[rings[1][q + 1]]), 0.5)
            m.quad(rings[0][q], rings[0][q + 1], rings[1][q + 1], rings[1][q], sub(ctr, (0.0, ctr[1], ridge)))
        m.fan(rings[0], (0.0, ry, ridge + thick - 2.0), (0, -1, 0), tone(col, 0.6))
        ry += ln - 3.0
    return ridge


# ================================================================================================ houses

class HouseSpec:
    def __init__(self, **kw):
        self.L, self.D, self.H, self.T = 720.0, 520.0, 280.0, 55.0
        self.pitch, self.roof = 36.0, "shell"
        self.door = [("front", 0.0, 110.0, 210.0)]          # (wall, u offset from its middle, width, height)
        self.windows = [("front", -200.0), ("front", 200.0)]  # (wall, u offset), 62 x 80 at sill 88
        self.upper = []                                      # windows over a first floor (sill 300)
        self.chimney = -1                                    # the gable (-1 / +1 Y) its stack stands on, 0 none
        self.render = 0.3                                    # how much of the walls is rendered (0..1)
        self.state = "whole"                                 # whole / ruin / stub
        self.buttress = 0.0                                  # buttress spacing on the long walls (0 none)
        self.louvre = False
        self.hole = None
        self.mixo = 0.72
        self.lens = (24.0, 50.0)
        self.ch = 23.0
        self.gable_window = 0                                # a window in a gable (-1 / +1), 0 none
        self.slits = []                                      # (wall, u offset): narrow slit windows
        self.__dict__.update(kw)


def house_mesh(spec, seed):
    rnd = random.Random(seed)
    m = Mesh()
    L, D, H, T = spec.L, spec.D, spec.H, spec.T
    tp = math.tan(math.radians(spec.pitch))
    apex = H + 8.0 + D * 0.5 * tp
    # the runs on their centre lines: front +X, back -X (along Y), the gables -Y, +Y (along X)
    runs = {
        "front": Run((D * 0.5 - T * 0.5, -L * 0.5), (0.0, 1.0), (1.0, 0.0), L, T),
        "back": Run((-D * 0.5 + T * 0.5, L * 0.5), (0.0, -1.0), (-1.0, 0.0), L, T),
        "gable-": Run((-D * 0.5, -L * 0.5 + T * 0.5), (1.0, 0.0), (0.0, -1.0), D, T),
        "gable+": Run((D * 0.5, L * 0.5 - T * 0.5), (-1.0, 0.0), (0.0, 1.0), D, T),
    }
    obst = {k: [] for k in runs}
    keys = [-160.0, 0.0, H]
    sills = []
    for (w, off, wd, ht) in spec.door:
        u = runs[w].L * 0.5 + off
        obst[w].append((u - wd * 0.5, u + wd * 0.5, -1.0, ht))
        obst[w].append((u - wd * 0.5 - 22.0, u + wd * 0.5 + 22.0, ht, ht + 26.0))
        keys += [ht, ht + 26.0]
    win = [(w, off, 88.0, 168.0, 62.0) for (w, off) in spec.windows] + [(w, off, 300.0, 380.0, 58.0) for (w, off) in spec.upper]
    if spec.gable_window:
        win.append(("gable-" if spec.gable_window < 0 else "gable+", 0.0, H + 30.0, H + 100.0, 50.0))
    for (w, off) in spec.slits:
        win.append((w, off, 120.0, 220.0, 16.0))
    for (w, off, zb, zt, wd) in win:
        u = runs[w].L * 0.5 + off
        obst[w].append((u - wd * 0.5, u + wd * 0.5, zb, zt))
        obst[w].append((u - wd * 0.5 - 16.0, u + wd * 0.5 + 16.0, zt, zt + 22.0))
        keys += [zb, zt, zt + 22.0]
        sills.append((w, u, zb, wd))
    if spec.state == "whole":
        keys.append(apex + 30.0)
    zs = course_heights(sorted(set(keys)), spec.ch)
    # the walls' tops: whole (the gables to the roof), a ruin (ragged, a gable left standing), the stubs
    sd = seed * 7 + 3

    def top_for(name):
        r = runs[name]
        gable = name.startswith("gable")
        if spec.state == "whole":
            if gable:
                return lambda u: H + 4.0 + (D * 0.5 - abs(u - D * 0.5)) * tp
            return lambda u: H
        if spec.state == "ruin":
            standing = gable and ((name == "gable-") == (seed % 2 == 0))
            hk = {"front": 0.0, "back": 3.0, "gable-": 6.0, "gable+": 9.0}[name]
            if standing:
                return lambda u: (H + 4.0 + (D * 0.5 - abs(u - D * 0.5)) * tp) * (0.82 + 0.18 * (0.5 + 0.5 * fbm(u / 60.0, hk, 1.0, sd))) - 25.0 * max(0.0, fbm(u / 35.0, hk, 4.0, sd))
            return lambda u: H * clamp(0.32 + 0.75 * (0.5 + 0.55 * fbm(u / 170.0, hk, 0.0, sd)), 0.12, 1.0) - 18.0 * abs(fbm(u / 30.0, hk, 2.0, sd))
        hk = {"front": 0.0, "back": 3.0, "gable-": 6.0, "gable+": 9.0}[name]
        return lambda u: 95.0 * clamp(0.15 + 0.85 * (0.5 + 0.6 * fbm(u / 150.0, hk, 0.0, sd)), 0.0, 1.0)
    wear = {"whole": 1.0, "ruin": 1.5, "stub": 2.6}[spec.state]

    def colf_for(name):
        def f(u, z, isq, r):
            c = stone_colour(r, spec.mixo)
            if isq:
                c = tone(mix(c, LIME_PALE, 0.5), 1.05)
            if z < 40.0:
                c = mix(c, DAMP, 0.5 * smooth(40.0, -10.0, z))
            if spec.state == "stub":
                c = mix(c, WEED, 0.55 * smooth(70.0, 0.0, z) * (0.6 + 0.4 * r.random()))
                if r.random() < 0.25:
                    c = mix(c, BARNACLE, 0.4)
            if spec.state != "stub" and z > 120.0 and r.random() < 0.12:
                c = mix(c, LICHEN_O if r.random() < 0.5 else LICHEN_G, 0.35)
            return c
        return f
    for name, r in runs.items():
        front_back = name in ("front", "back")

        def trim(k, fb=front_back):
            # corners bonded: odd courses the gables run through the corner, even ones the long walls
            full = (k % 2 == 0) == fb
            return (0.0, 0.0) if full else (-T, -T)
        tf = top_for(name)

        def keepf(uc, zc, k, nm=name):
            if spec.state == "stub":
                return h01(seed, int(uc), int(zc), 77) > 0.12 + 0.25 * smooth(20.0, 90.0, zc)
            if spec.state == "ruin":
                return h01(seed, int(uc), int(zc), 78) > 0.03
            return True
        lay(m, rnd, r, zs, top=tf, obst=obst[name], trim=trim, quoin=(True, True), lens=spec.lens, colf=colf_for(name),
            seed=seed + len(name), wear=wear, keep=keepf)
        if spec.render > 0.0 and spec.state != "stub":
            rs = seed * 13 + len(name) * 5

            def field(u, z, rs=rs):
                return fbm(u / 160.0, z / 120.0, 5.0, rs) + (spec.render - 0.5) * 1.1 - 0.25 * smooth(60.0, 0.0, z)

            def rcol(u, z, rs=rs, nm=name):
                c = mix(RENDER, (0.7, 0.55, 0.4, 0.95), 0.5 + 0.5 * fbm(u / 50.0, z / 50.0, 2.0, rs))
                # grime: green at the foot, streaks down from the sills and the eaves
                c = mix(c, (0.3, 0.32, 0.24, 0.9), 0.55 * smooth(70.0, 0.0, z))
                for (w, us, zb, wd) in sills:
                    if w == nm and abs(u - us) < wd * 0.5 + 10.0 and z < zb:
                        c = mix(c, (0.38, 0.36, 0.3, 0.95), 0.4 * smooth(zb - 120.0, zb, z))
                if z > H - 60.0:
                    c = mix(c, (0.42, 0.4, 0.34, 0.95), 0.35 * smooth(H - 60.0, H, z) * (0.5 + 0.5 * fbm(u / 12.0, 0.0, 3.0, rs)))
                return c
            render_patch(m, r, 0.0, r.L, 0.0, (apex if name.startswith("gable") else H) + 10.0, field, obst=obst[name], top=tf,
                         seed=rs, colf=rcol)
        # buttresses on the long walls
        if spec.buttress and front_back:
            nb = int(r.L / spec.buttress)
            for b in range(1, nb):
                ub = r.L * b / nb
                if any(o[0] - 60.0 < ub < o[1] + 60.0 for o in obst[name]):
                    continue
                for k in range(len(zs) - 1):
                    zc0, zc1 = zs[k], zs[k + 1]
                    if zc1 > H - 50.0:
                        break
                    proj = 80.0 if zc1 < H * 0.45 else 48.0
                    hz = (zc1 - zc0) * 0.5 - 0.9
                    stone(m, r.at(ub + rnd.uniform(-1, 1), r.T * 0.5 + proj * 0.5 - 4.0, (zc0 + zc1) * 0.5), (42.0, proj * 0.5 + 4.0, hz), r.axes(),
                          e=0.18, col=colf_for(name)(ub, (zc0 + zc1) * 0.5, True, rnd),
                          disp=lambda p: 1.2 * fbm(p[0] / 30.0, p[1] / 30.0, p[2] / 30.0, seed + 61, 2))
                # the set-offs' sloping caps
                for (zc, proj) in ((H * 0.45, 80.0), (H - 50.0, 48.0)):
                    ax = r.axes()
                    tilt = norm(add(ax[1], (0.0, 0.0, 1.6)))
                    stone(m, r.at(ub, r.T * 0.5 + proj * 0.5 - 6.0, zc + 8.0), (46.0, proj * 0.5 + 4.0, 7.0), (ax[0], norm(cross(tilt, ax[0])), tilt), e=0.15, col=tone(LIME_PALE, 0.9))
    # sills under the windows, the door's step
    for (w, us, zb, wd) in sills:
        r = runs[w]
        if spec.state == "stub":
            continue
        stone(m, r.at(us, 5.0, zb - 5.0), (wd * 0.5 + 12.0, r.T * 0.5 + 5.0, 5.5), r.axes(), e=0.12, col=tone(LIME_PALE, 0.95))
    for (w, off, wd, ht) in spec.door:
        r = runs[w]
        u = r.L * 0.5 + off
        stone(m, r.at(u, r.T * 0.5 + 18.0, -6.0), (wd * 0.5 + 18.0, 26.0, 10.0), r.axes(), e=0.14, col=tone(LIME, 0.85),
              disp=lambda p: 1.0 * fbm(p[0] / 20.0, p[1] / 20.0, p[2] / 20.0, seed + 5, 2))
    # the floor: flags inside the walls
    ix, iy = D * 0.5 - T, L * 0.5 - T
    x = -ix
    while x < ix - 4.0:
        dx = min(ix - x, rnd.uniform(50.0, 85.0))
        y = -iy + rnd.uniform(-20.0, 0.0)
        while y < iy - 4.0:
            dy = min(iy - y, rnd.uniform(45.0, 90.0))
            ya = max(-iy, y)
            c = tone(mix((0.36, 0.34, 0.3, 0.9), (0.46, 0.43, 0.37, 0.9), rnd.random()), 1.0)
            if spec.state == "stub":
                c = mix(c, SAND, 0.75 * smooth(-0.1, 0.4, fbm(x / 140.0, ya / 140.0, 1.0, seed + 3)))
                c = mix(c, WEED, 0.35 * rnd.random())
            elif spec.state == "ruin":
                c = mix(c, (0.2, 0.22, 0.12, 0.95), 0.6 * smooth(0.0, 0.5, fbm(x / 120.0, ya / 120.0, 1.0, seed + 3)))
            if y + dy - ya > 8.0:
                stone(m, (x + dx * 0.5, (ya + y + dy) * 0.5, 2.0 + rnd.uniform(-0.8, 0.8)), (dx * 0.5 - 1.2, (y + dy - ya) * 0.5 - 1.2, 6.0), e=0.12, nu=4, nv=8, col=c)
            y += dy
        x += dx
    box(m, (0.0, 0.0, -10.0), (ix, iy, 8.0), col=MORTAR)
    if spec.state == "whole":
        tile_roof(m, rnd, L, D, H, spec.pitch, kind=spec.roof, seed=seed, hole=spec.hole, sag=1.2 if spec.roof == "shell" else 2.0)
        if spec.chimney:
            s = spec.chimney
            cy = s * (L * 0.5 - 30.0)
            ch = Run((-36.0, cy - 32.0), (1.0, 0.0), (0.0, -1.0), 72.0, 64.0)
            ztop = apex + 105.0
            czs = course_heights([H - 20.0, ztop], 24.0)
            lay(m, rnd, ch, czs, quoin=(True, True), lens=(22.0, 40.0), colf=lambda u, z, q, r: mix(stone_colour(r, spec.mixo), SOOT, 0.55 * smooth(ztop - 60.0, ztop, z)), seed=seed + 31)
            stone(m, (0.0, cy, ztop + 6.0), (46.0, 40.0, 7.0), e=0.14, col=tone(LIME, 0.8))
            stone(m, (0.0, cy, ztop + 17.0), (14.0, 14.0, 9.0), e=0.6, nu=4, nv=8, col=SOOT)
        if spec.louvre:
            # a smoke louvre on the ridge: a little gabled hood on posts
            for yy in (-90.0, 90.0):
                for xx in (-40.0, 40.0):
                    stone(m, (xx, yy, apex + 40.0), (5.0, 5.0, 34.0), e=0.3, nu=4, nv=8, col=TIMBER)
            for s in (1, -1):
                a = math.radians(spec.pitch)
                ax = ((0.0, 1.0, 0.0), (math.cos(a) * s, 0.0, -math.sin(a)), (math.sin(a) * s, 0.0, math.cos(a)))
                stone(m, (s * 32.0, 0.0, apex + 66.0), (120.0, 40.0, 4.0), ax, e=0.15, col=(0.36, 0.33, 0.28, 0.85))
    else:
        # rubble: fallen stones heaped inside and along the walls, a fallen lintel
        n = 70 if spec.state == "ruin" else 40
        for i in range(n):
            if spec.state == "ruin":
                a = rnd.uniform(0, 2 * PI)
                px, py = rnd.uniform(-ix, ix) * 0.95, rnd.uniform(-iy, iy) * 0.95
                if rnd.random() < 0.6:
                    side = rnd.randrange(4)
                    px = [ix - 25.0, -ix + 25.0, px, px][side]
                    py = [py, py, iy - 25.0, -iy + 25.0][side]
                pz = 4.0 + rnd.uniform(0.0, 30.0)
            else:
                # (the stubs: their stones strewn inland, -X, by the wave)
                px = rnd.uniform(-D * 0.5 - 500.0, D * 0.5)
                py = rnd.uniform(-L * 0.5 - 80.0, L * 0.5 + 80.0)
                pz = 4.0
            sz = rnd.uniform(14.0, 30.0)
            yaw = rnd.uniform(0, 2 * PI)
            ax = ((math.cos(yaw), math.sin(yaw), 0.0), (-math.sin(yaw), math.cos(yaw), 0.0), (0.0, 0.0, 1.0))
            c = stone_colour(rnd, spec.mixo)
            if spec.state == "stub":
                c = mix(c, WEED, 0.4 * rnd.random())
            stone(m, (px, py, pz + sz * 0.3), (sz * rnd.uniform(1.0, 1.8), sz, sz * rnd.uniform(0.55, 0.8)), ax, e=0.4 + 0.2 * rnd.random(), nu=4, nv=8, col=c,
                  disp=lambda p, s=i: 2.0 * fbm(p[0] / 20.0, p[1] / 20.0, p[2] / 20.0, seed + s, 2))
    return m


HOUSES = {
    "SM_OceanLandHouse_A": (HouseSpec(L=720.0, D=520.0, H=280.0, chimney=-1, render=0.35), 11),
    "SM_OceanLandHouse_B": (HouseSpec(L=940.0, D=560.0, H=290.0, pitch=33.0, roof="slab", chimney=1, render=0.6,
                                      door=[("front", -150.0, 110.0, 210.0)], windows=[("front", -380.0), ("front", 90.0), ("front", 300.0), ("back", 150.0)], gable_window=-1), 23),
    "SM_OceanLandHouse_C": (HouseSpec(L=520.0, D=440.0, H=250.0, pitch=38.0, chimney=0, render=0.1, mixo=0.7,
                                      door=[("front", 80.0, 100.0, 200.0)], windows=[("front", -140.0)], gable_window=1), 37),
    "SM_OceanLandHouse_D": (HouseSpec(L=760.0, D=580.0, H=500.0, pitch=38.0, chimney=1, render=0.5,
                                      windows=[("front", -230.0), ("front", 230.0)], upper=[("front", -230.0), ("front", 0.0), ("front", 230.0)], gable_window=-1), 41),
    "SM_OceanLandRuin_A": (HouseSpec(L=720.0, D=520.0, H=280.0, state="ruin", render=0.25, gable_window=1), 53),
    "SM_OceanLandRuin_B": (HouseSpec(L=600.0, D=480.0, H=260.0, state="ruin", render=0.15, door=[("front", 60.0, 100.0, 200.0)], windows=[("front", -150.0), ("back", 0.0)]), 59),
    "SM_OceanLandFloor_A": (HouseSpec(L=720.0, D=520.0, H=280.0, state="stub", render=0.0), 61),
    "SM_OceanLandFloor_B": (HouseSpec(L=600.0, D=480.0, H=260.0, state="stub", render=0.0, door=[("front", 60.0, 100.0, 200.0)]), 67),
    "SM_OceanLandFloor_C": (HouseSpec(L=880.0, D=540.0, H=280.0, state="stub", render=0.0, door=[("front", -120.0, 110.0, 210.0)]), 71),
    "SM_OceanLandHall_A": (HouseSpec(L=2400.0, D=900.0, H=330.0, T=75.0, pitch=42.0, roof="slab", chimney=0, render=0.15, buttress=400.0, louvre=True,
                                     door=[("gable+", 0.0, 200.0, 300.0)], windows=[], lens=(40.0, 80.0), ch=28.0, mixo=0.55,
                                     slits=[("front", -900.0), ("front", -500.0), ("front", 300.0), ("front", 700.0), ("back", -700.0), ("back", -100.0), ("back", 500.0)]), 83),
}


# ================================================================================================ registry and output

MESHES = {}


def mesh_fn(name):
    def reg(fn):
        MESHES[name] = fn
        return fn
    return reg


for _n, (_spec, _seed) in HOUSES.items():
    MESHES[_n] = (lambda s=_spec, sd=_seed: house_mesh(s, sd))


# ================================================================================================ yards and terraces

def dry_run(m, rnd, run, z0, z1, seed, coping=True, colf=None, wear=1.4, e=0.42, lens=(22.0, 46.0), ch=20.0):
    """Dry-stone walling over a run (no mortar: dark gaps), its coping stones set on edge along the top."""
    zs = course_heights([z0, 0.0, z1] if z0 < 0.0 < z1 else [z0, z1], ch)
    lay(m, rnd, run, zs, quoin=(True, True), lens=lens, e=e, colf=colf, seed=seed, wear=wear, core=(0.12, 0.11, 0.1, 0.95), gap=2.6, rubble=0.6, plinth_out=0.0)
    if coping:
        u = 4.0
        while u < run.L - 6.0:
            w = rnd.uniform(9.0, 15.0)
            lean = math.radians(rnd.uniform(-12.0, 12.0))
            ax = run.axes()
            up = add(mul(ax[0], math.sin(lean)), mul(ax[2], math.cos(lean)))
            t0 = add(mul(ax[0], math.cos(lean)), mul(ax[2], -math.sin(lean)))
            hgt = rnd.uniform(15.0, 22.0)
            c = colf(u, z1, False, rnd) if colf else stone_colour(rnd)
            stone(m, run.at(u + w * 0.5, 0.0, z1 + hgt * 0.8), (w * 0.5, run.T * 0.5 - 2.0, hgt), (t0, ax[1], up), e=0.4, nu=4, nv=8, col=c,
                  disp=lambda p: 1.5 * fbm(p[0] / 15.0, p[1] / 15.0, p[2] / 15.0, seed + 3, 2))
            u += w + rnd.uniform(0.5, 2.5)


def yard_colour(u, z, isq, rnd):
    c = stone_colour(rnd, 0.35)
    c = mix(c, GREY, 0.25)
    if rnd.random() < 0.3:
        c = mix(c, LICHEN_G if rnd.random() < 0.6 else LICHEN_O, 0.4)
    return mix(c, DAMP, 0.4 * smooth(30.0, -20.0, z))


def flags(m, rnd, x0, x1, y0, y1, z, seed, colf, skip=None, tilt=0.0, thick=7.0, size=(45.0, 85.0)):
    """Flagstones over a rectangle, laid in rows; skip(x, y) leaves one out."""
    x = x0
    while x < x1 - 4.0:
        dx = min(x1 - x, rnd.uniform(*size))
        y = y0 - rnd.uniform(0.0, 25.0)
        while y < y1 - 4.0:
            dy = rnd.uniform(*size)
            ya, yb = max(y0, y), min(y1, y + dy)
            y += dy
            if yb - ya < 10.0:
                continue
            cx, cy = x + dx * 0.5, (ya + yb) * 0.5
            if skip and skip(cx, cy):
                continue
            a = math.radians(rnd.uniform(-tilt, tilt))
            b = math.radians(rnd.uniform(-tilt, tilt))
            ax = ((math.cos(a), 0.0, math.sin(a)), (0.0, math.cos(b), math.sin(b)), norm((-math.sin(a), -math.sin(b), 1.0)))
            stone(m, (cx, cy, z - thick * 0.5 + rnd.uniform(-0.6, 0.6) + (abs(a) + abs(b)) * 20.0), (dx * 0.5 - 1.3, (yb - ya) * 0.5 - 1.3, thick * 0.5), ax, e=0.13, nu=4, nv=8,
                  col=colf(cx, cy, rnd), disp=lambda p: 0.8 * fbm(p[0] / 18.0, p[1] / 18.0, 1.0, seed, 2))
        x += dx


def terrace(seed=101):
    rnd = random.Random(seed)
    m = Mesh()
    W2, D2, T = 300.0, 150.0, 60.0
    front = Run((D2 - T * 0.5, -W2), (0.0, 1.0), (1.0, 0.0), W2 * 2.0, T)
    side_m = Run((-D2, -W2 + T * 0.5), (1.0, 0.0), (0.0, -1.0), D2 * 2.0, T)
    side_p = Run((D2, W2 - T * 0.5), (-1.0, 0.0), (0.0, 1.0), D2 * 2.0, T)
    zs = course_heights([-260.0, 0.0], 24.0)
    for i, r in enumerate((front, side_m, side_p)):
        lay(m, rnd, r, zs, trim=(lambda k, i=i: (0.0, 0.0) if (k % 2 == 0) == (i == 0) else (-T, -T)), lens=(28.0, 60.0), colf=yard_colour, seed=seed + i, wear=1.3, rubble=0.5)
    # the parapet along the front, a gap at +Y for the steps
    par = Run((D2 - 22.0, -W2), (0.0, 1.0), (1.0, 0.0), W2 * 2.0 - 120.0, 44.0)
    dry_run(m, rnd, par, 0.0, 52.0, seed + 7, colf=yard_colour)
    # flags on top
    flags(m, rnd, -D2 + 2.0, D2 - 46.0, -W2 + T, W2 - T, 2.0, seed, lambda x, y, r: tone(mix((0.38, 0.36, 0.31, 0.9), (0.5, 0.47, 0.4, 0.9), r.random()), 1.0))
    flags(m, rnd, D2 - 46.0, D2, W2 - 120.0, W2 - T, 2.0, seed + 1, lambda x, y, r: tone((0.42, 0.4, 0.35, 0.9), 0.9 + 0.2 * r.random()))
    box(m, (0.0, 0.0, -14.0), (D2 - 4.0, W2 - 4.0, 9.0), col=MORTAR)
    # the steps down from the gap, forward of the front
    for k in range(6):
        x = D2 + 18.0 + k * 34.0
        z = -k * 30.0 - 16.0
        stone(m, (x, W2 - 62.0, z), (19.0, 56.0, 16.0 + k * 0.0), e=0.16, col=tone(yard_colour(0, 0, False, rnd), 1.05),
              disp=lambda p: 1.2 * fbm(p[0] / 20.0, p[1] / 20.0, p[2] / 20.0, seed + 9, 2))
        box(m, (x, W2 - 62.0, z - 90.0), (17.0, 50.0, 75.0), col=MORTAR)
    return m


def dry_wall(seed=113):
    rnd = random.Random(seed)
    m = Mesh()
    r = Run((0.0, -250.0), (0.0, 1.0), (1.0, 0.0), 500.0, 62.0)
    dry_run(m, rnd, r, -40.0, 96.0, seed, colf=yard_colour)
    return m


def well(seed=127):
    rnd = random.Random(seed)
    m = Mesh()
    # the shaft: dark walls down, the water far below
    lathe(m, (0.0, 0.0, -160.0), (0, 0, 1), [(0.0, 52.0), (150.0, 52.0)], 20, colf=lambda p, h, r, a: (0.05, 0.05, 0.045, 0.9), caps=False)
    lathe(m, (0.0, 0.0, -60.0), (0, 0, 1), [(0.0, 0.0), (0.0, 53.0)], 20, colf=lambda p, h, r, a: (0.02, 0.035, 0.04, 0.1), caps=False)
    for course, (z0, z1, n) in enumerate(((-40.0, 20.0, 11), (20.0, 62.0, 12), (62.0, 84.0, 9))):
        for i in range(n):
            a0 = 2 * PI * (i + 0.5 * (course % 2)) / n
            a1 = a0 + 2 * PI / n
            am = (a0 + a1) * 0.5
            rr = 74.0
            t = (-math.sin(am), math.cos(am), 0.0)
            nn = (math.cos(am), math.sin(am), 0.0)
            ln = rr * (a1 - a0) * 0.5 - 1.5
            top = course == 2
            c = tone(mix(LIME, LIME_PALE, rnd.random()) if top else stone_colour(rnd, 0.4), 0.9 + 0.2 * rnd.random())
            if not top:
                c = mix(c, DAMP, 0.4 * smooth(10.0, -30.0, z0))
            stone(m, (math.cos(am) * rr, math.sin(am) * rr, (z0 + z1) * 0.5), (ln, 22.0 if not top else 26.0, (z1 - z0) * 0.5 - 1.0), (t, nn, (0.0, 0.0, 1.0)),
                  e=0.16 if top else 0.28, col=c, disp=lambda p: 1.3 * fbm(p[0] / 22.0, p[1] / 22.0, p[2] / 22.0, seed + i, 2))
    # the apron
    for ring, (r0, r1, n) in enumerate(((100.0, 150.0, 14), (150.0, 200.0, 18))):
        for i in range(n):
            am = 2 * PI * (i + 0.5 * ring) / n
            t = (-math.sin(am), math.cos(am), 0.0)
            nn = (math.cos(am), math.sin(am), 0.0)
            rm = (r0 + r1) * 0.5
            c = tone(mix((0.36, 0.34, 0.3, 0.9), (0.48, 0.45, 0.38, 0.9), rnd.random()), 1.0)
            stone(m, (math.cos(am) * rm, math.sin(am) * rm, 0.0), (rm * PI / n - 1.5, (r1 - r0) * 0.5 - 1.5, 5.0), (t, nn, (0, 0, 1)), e=0.12, nu=4, nv=8, col=c)
    return m


# ================================================================================================ bone

def bone_colour(p, seed, base_z=0.0, wet=True):
    """Weathered bone: cream-grey, bleached paler up top, green-dark at the foot, lichen, pits darker."""
    c = mix(BONE, BONE_PALE, 0.5 + 0.5 * fbm(p[0] / 120.0, p[1] / 120.0, p[2] / 120.0, seed + 1))
    c = mix(c, (0.48, 0.44, 0.36, 0.85), 0.45 * smooth(0.1, 0.6, fbm(p[0] / 35.0, p[1] / 35.0, p[2] / 35.0, seed + 2)))
    if wet:
        c = mix(c, (0.2, 0.22, 0.14, 0.8), 0.75 * smooth(base_z + 90.0, base_z, p[2]))
    lk = fbm(p[0] / 25.0, p[1] / 25.0, p[2] / 25.0, seed + 3)
    if lk > 0.35:
        c = mix(c, LICHEN_G if fbm(p[0] / 60.0, p[1] / 60.0, 0.0, seed + 4) > 0 else LICHEN_O, 0.6 * smooth(0.35, 0.6, lk))
    pit = fbm(p[0] / 6.0, p[1] / 6.0, p[2] / 6.0, seed + 5)
    if pit > 0.42:
        c = tone(c, 0.55)
    return c


def bone_disp(p, seed, k=1.0):
    pit = fbm(p[0] / 6.0, p[1] / 6.0, p[2] / 6.0, seed + 5)
    d = 1.8 * k * fbm(p[0] / 40.0, p[1] / 40.0, p[2] / 40.0, seed + 6, 2)
    if pit > 0.42:
        d -= 2.2 * k * smooth(0.42, 0.6, pit)
    return d


def jaw(seed=131):
    """A whale's lower jawbone stood on its foot: bowed toward +X, a D section (flatter on -Y), the condyle knob at the
    foot, cracked along its length, pitted, bleached on top and green at the foot."""
    m = Mesh()
    ctrl = [(-15.0, 0.0, -70.0), (0.0, 0.0, 0.0), (22.0, 0.0, 260.0), (75.0, 0.0, 520.0), (150.0, 0.0, 730.0), (225.0, 0.0, 860.0), (262.0, 0.0, 895.0)]
    path = spline(ctrl, 90)

    def rad(t, th):
        a = lerp(44.0, 13.0, t ** 0.85) * (1.0 + 0.3 * smooth(0.08, 0.0, t))
        b = lerp(30.0, 10.0, t ** 0.85) * (1.0 + 0.35 * smooth(0.08, 0.0, t))
        if math.sin(th) < 0.0:
            b *= 0.66
        return a, b

    def disp(p, t, th):
        d = bone_disp(p, seed)
        # the cracks down its length
        cr = abs(math.sin(th * 3.0 + 0.6 * fbm(p[2] / 90.0, 0.0, 0.0, seed + 9)))
        if cr < 0.05:
            d -= 1.8
        return d

    def colf(p, t, th):
        c = bone_colour(p, seed)
        cr = abs(math.sin(th * 3.0 + 0.6 * fbm(p[2] / 90.0, 0.0, 0.0, seed + 9)))
        if cr < 0.07:
            c = tone(c, 0.5)
        return c
    tube(m, path, rad, na=22, side=lambda p, T: (0.0, 1.0, 0.0), disp=disp, colf=colf)
    return m


def cairn(seed=137):
    rnd = random.Random(seed)
    m = Mesh()
    for i in range(46):
        a = rnd.uniform(0, 2 * PI)
        r = 38.0 + 85.0 * math.sqrt(rnd.random())
        z = 95.0 * (1.0 - (r - 30.0) / 100.0) * rnd.uniform(0.6, 1.0)
        sz = rnd.uniform(22.0, 40.0) * (1.15 - 0.3 * z / 100.0)
        yaw = rnd.uniform(0, 2 * PI)
        ax = ((math.cos(yaw), math.sin(yaw), 0.0), (-math.sin(yaw), math.cos(yaw), 0.0), (0.0, 0.0, 1.0))
        c = tone(mix((0.34, 0.33, 0.3, 0.9), (0.5, 0.47, 0.41, 0.9), rnd.random()), 1.0)
        if rnd.random() < 0.35:
            c = mix(c, LICHEN_G if rnd.random() < 0.6 else LICHEN_O, 0.45)
        c = mix(c, DAMP, 0.4 * smooth(25.0, 0.0, z))
        stone(m, (math.cos(a) * r, math.sin(a) * r, z + sz * 0.25 - 10.0), (sz, sz * rnd.uniform(0.7, 0.95), sz * rnd.uniform(0.55, 0.75)), ax, e=0.7, nu=5, nv=10, col=c,
              disp=lambda p, s=i: 2.5 * fbm(p[0] / 20.0, p[1] / 20.0, p[2] / 20.0, seed + s, 2))
    return m


def rib(seed=139):
    m = Mesh()
    path = spline([(0.0, 0.0, -20.0), (15.0, 0.0, 150.0), (60.0, 0.0, 290.0), (140.0, 0.0, 390.0), (250.0, 0.0, 450.0), (330.0, 0.0, 465.0)], 60)
    tube(m, path, lambda t, th: (lerp(16.0, 7.0, t) * (1.0 + 0.4 * smooth(0.05, 0.0, t)), lerp(9.0, 5.0, t)), na=12, side=lambda p, T: (0.0, 1.0, 0.0),
         disp=lambda p, t, th: bone_disp(p, seed, 0.6), colf=lambda p, t, th: bone_colour(p, seed, -20.0))
    return m


def vertebra(seed=149):
    m = Mesh()
    cf = lambda p, *a: bone_colour(p, seed, 0.0, False)
    # the drum (centrum) along X, the wings out along Y, the spine up
    lathe(m, (-24.0, 0.0, 34.0), (1, 0, 0), [(0.0, 0.0), (0.0, 26.0), (3.0, 31.0), (24.0, 28.0), (45.0, 31.0), (48.0, 26.0), (48.0, 0.0)], 24, colf=lambda p, h, r, a: cf(p),
          disp=lambda p, h, r, a: bone_disp(p, seed, 0.6))
    for sgn in (-1, 1):
        tube(m, spline([(0.0, sgn * 22.0, 40.0), (0.0, sgn * 45.0, 42.0), (2.0, sgn * 66.0, 36.0)], 12), lambda t, th: (lerp(16.0, 8.0, t), lerp(5.0, 4.0, t)), na=10,
             side=lambda p, T: (1.0, 0.0, 0.0), disp=lambda p, t, th: bone_disp(p, seed, 0.5), colf=lambda p, t, th: cf(p))
    tube(m, spline([(0.0, 0.0, 58.0), (-4.0, 0.0, 80.0), (-10.0, 0.0, 104.0)], 12), lambda t, th: (lerp(14.0, 6.0, t), lerp(6.0, 3.0, t)), na=10,
         side=lambda p, T: (1.0, 0.0, 0.0), disp=lambda p, t, th: bone_disp(p, seed, 0.5), colf=lambda p, t, th: cf(p))
    lathe(m, (0.0, 0.0, 56.0), (1, 0, 0), [(-14.0, 0.0), (-14.0, 13.0), (14.0, 13.0), (14.0, 0.0)], 12, colf=lambda p, h, r, a: cf(p))
    return m


def shell(seed=151):
    """A cockle: ribbed, round, its hinge at the origin, lying on its back (hollow up)."""
    m = Mesh()
    rings = []
    nr, na = 7, 18
    for i in range(nr + 1):
        r = 6.0 * i / nr
        ring = []
        for j in range(na):
            a = -PI * 0.42 + PI * 0.84 * j / (na - 1)
            rib_h = 0.35 * (1.0 if j % 2 == 0 else 0.0) * (i / nr)
            x, y = r * math.cos(a) + 0.5, r * math.sin(a)
            z = 2.6 * (1.0 - (r / 6.0) ** 2) * (1.0 - 0.0) - 0.0 + rib_h
            c = mix((0.72, 0.68, 0.6, 0.5), (0.68, 0.48, 0.4, 0.5), (j % 5) / 5.0 * 0.6)
            ring.append(m.pt((x, y, -z + 2.8), c))
        rings.append(ring)
    m.grid(rings, lambda q: (0.0, 0.0, 1.0), wrap=False)
    # its back (the outside, underneath)
    rings2 = [[m.pt((p[0], p[1], p[2] - 0.5), tone(m.cols[k], 0.8)) for k in ring for p in [m.pts[k]]] for ring in rings]
    m.grid(rings2, lambda q: (0.0, 0.0, -1.0), wrap=False)
    return m


# ================================================================================================ the Sunwatch

def mirror(seed=157, face_only=False):
    """A bronze signal mirror 2.5 m across facing +X: a shallow dish, its thick rim, rays raised on its back, a boss, the
    trunnions along Y."""
    m = Mesh()
    R = 118.0
    if face_only:
        prof = [(1.0 - 10.0 * (1.0 - (r / R) ** 2) + 0.4, r) for r in [R * k / 12.0 for k in range(13)]]
        lathe(m, (0.0, 0.0, 0.0), (1, 0, 0), [(h, r) for (h, r) in prof], 48, caps=False)
        return m
    prof = [(1.0 - 10.0, 0.0)] + [(1.0 - 10.0 * (1.0 - (r / R) ** 2), r) for r in [R * k / 10.0 for k in range(1, 11)]]
    prof += [(6.0, R + 2.0), (6.0, R + 9.0), (0.0, R + 11.0), (-10.0, R + 9.0), (-14.0, R - 6.0), (-14.0, 70.0), (-17.0, 66.0), (-17.0, 58.0), (-14.0, 54.0), (-14.0, 26.0), (-24.0, 20.0), (-24.0, 0.0)]
    lathe(m, (0.0, 0.0, 0.0), (1, 0, 0), prof, 48)
    # the rays on its back
    for i in range(16):
        a = 2 * PI * i / 16
        d = (0.0, math.cos(a), math.sin(a))
        t = (0.0, -math.sin(a), math.cos(a))
        r0, r1 = 30.0, R - 6.0 if i % 2 == 0 else R - 30.0
        stone(m, add((-16.0, 0.0, 0.0), mul(d, (r0 + r1) * 0.5)), ((r1 - r0) * 0.5, 4.5 if i % 2 == 0 else 3.0, 3.5), (d, t, (-1.0, 0.0, 0.0)), e=0.3, nu=4, nv=8)
    # trunnions
    for sgn in (-1, 1):
        lathe(m, (-4.0, sgn * (R + 6.0), 0.0), (0, sgn, 0), [(0.0, 0.0), (0.0, 13.0), (8.0, 13.0), (8.0, 8.0), (30.0, 8.0), (30.0, 0.0)], 14)
    return m


def sandstone(rnd, p, seed, z_top):
    c = mix(SANDSTONE, (0.6, 0.44, 0.27, 0.9), 0.5 + 0.5 * fbm(p[0] / 60.0, p[1] / 60.0, p[2] / 30.0, seed))
    c = mix(c, (0.68, 0.6, 0.48, 0.95), 0.35 * smooth(z_top - 40.0, z_top, p[2]))     # sand-scoured, salted up top
    c = mix(c, (0.26, 0.2, 0.13, 0.9), 0.45 * smooth(40.0, 0.0, p[2]))
    return c


def grid_face(m, org, du, dv, us, vs, nrm, disp=None, colf=None):
    """A face over a grid: org + du*u + dv*v for u in us, v in vs (cm), pushed along nrm by disp(u, v)."""
    ids = []
    for v in vs:
        row = []
        for u in us:
            d = disp(u, v) if disp else 0.0
            p = add(add(org, add(mul(du, u), mul(dv, v))), mul(nrm, d))
            row.append(m.pt(p, colf(p, u, v) if colf else None))
        ids.append(row)
    m.grid(ids, lambda c: nrm, wrap=False)
    return ids


def prism(m, x0, x1, y0, y1, z0, z1, step, dispf=None, colf=None, top=True):
    """A box drawn as four gridded faces (+X, -X, +Y, -Y) and a top: dispf(face, u, z) pushes a face in or out."""
    zs = [z0 + (z1 - z0) * k / max(1, int((z1 - z0) / step)) for k in range(int((z1 - z0) / step) + 1)]
    for face, org, du, nrm, ln in (("+x", (x1, y0, 0.0), (0.0, 1.0, 0.0), (1.0, 0.0, 0.0), y1 - y0), ("-x", (x0, y1, 0.0), (0.0, -1.0, 0.0), (-1.0, 0.0, 0.0), y1 - y0),
                                   ("+y", (x1, y1, 0.0), (-1.0, 0.0, 0.0), (0.0, 1.0, 0.0), x1 - x0), ("-y", (x0, y0, 0.0), (1.0, 0.0, 0.0), (0.0, -1.0, 0.0), x1 - x0)):
        n = max(1, int(ln / step))
        us = [ln * k / n for k in range(n + 1)]
        grid_face(m, org, du, (0.0, 0.0, 1.0), us, zs, nrm, (lambda u, v, f=face: dispf(f, u, v)) if dispf else None, colf)
    if top:
        a, b, c, d = m.pt((x0, y0, z1)), m.pt((x1, y0, z1)), m.pt((x1, y1, z1)), m.pt((x0, y1, z1))
        m.quad(a, b, c, d, (0.0, 0.0, 1.0))


def stand(seed=163, broken=False):
    """The mirror's stand of Sunwatch sandstone: a stepped plinth, a tapering shaft carved with sun-ray chevrons, a
    capital, the fork whose arms hold the trunnions at z 360, y +-140."""
    rnd = random.Random(seed)
    m = Mesh()
    cf = lambda p, *a: sandstone(rnd, p, seed, 400.0)
    stone(m, (0.0, 0.0, 15.0), (75.0, 75.0, 30.0), e=0.15, col=cf((0, 0, 10)), disp=lambda p: 1.5 * fbm(p[0] / 25.0, p[1] / 25.0, p[2] / 25.0, seed, 2))
    stone(m, (0.0, 0.0, 58.0), (55.0, 55.0, 16.0), e=0.15, col=cf((0, 0, 50)), disp=lambda p: 1.2 * fbm(p[0] / 25.0, p[1] / 25.0, p[2] / 25.0, seed + 1, 2))
    shaft_top = 120.0 if broken else 250.0
    i0 = len(m.pts)

    def chevron(face, u, z):
        w = 44.0
        s = (u - w * 0.5)
        k = ((z + abs(s) * 0.9) / 16.0) % 1.0
        d = -2.2 if k < 0.3 else 0.0
        d += 0.8 * fbm(u / 12.0, z / 12.0, len(face), seed, 2)
        if broken and z > shaft_top - 25.0:
            d -= 6.0 * max(0.0, fbm(u / 10.0, z / 10.0, 3.0, seed + 7))
        return d
    prism(m, -22.0, 22.0, -22.0, 22.0, 70.0, shaft_top, 4.0, dispf=chevron, colf=cf, top=not broken)
    m.move(i0, lambda p: (p[0] * (1.0 + 0.18 * (1.0 - (p[2] - 70.0) / 180.0)), p[1] * (1.0 + 0.18 * (1.0 - (p[2] - 70.0) / 180.0)), p[2]))
    if broken:
        # the broken top: a jagged cap, the fork fallen beside the stump
        lathe(m, (0.0, 0.0, shaft_top - 2.0), (0, 0, 1), [(0.0, 25.0), (5.0, 17.0), (11.0, 6.0), (8.0, 0.0)], 8, colf=lambda p, h, r, a: tone(cf(p), 0.85),
              disp=lambda p, h, r, a: 2.5 * fbm(p[0] / 8.0, p[1] / 8.0, p[2] / 8.0, seed + 3))
        base = (120.0, 70.0, 18.0)
        ax = (norm((0.2, 1.0, 0.0)), norm((-1.0, 0.2, 0.0)), (0.0, 0.0, 1.0))
        stone(m, base, (150.0, 22.0, 16.0), ax, e=0.2, col=cf((0, 0, 300)), disp=lambda p: 2.0 * fbm(p[0] / 20.0, p[1] / 20.0, p[2] / 20.0, seed + 4, 2))
        for sgn in (-1, 1):
            stone(m, add(base, add(mul(ax[0], sgn * 136.0), (0.0, 0.0, 30.0 if sgn > 0 else 8.0))), (20.0, 20.0, 44.0 if sgn > 0 else 20.0), (ax[0], ax[1], norm((0.0, 0.3 * sgn, 1.0))), e=0.2, col=cf((0, 0, 330)))
        return m
    stone(m, (0.0, 0.0, 262.0), (38.0, 38.0, 14.0), e=0.14, col=cf((0, 0, 262)))
    stone(m, (0.0, 0.0, 284.0), (26.0, 158.0, 12.0), e=0.18, col=cf((0, 0, 284)), disp=lambda p: 1.2 * fbm(p[0] / 25.0, p[1] / 25.0, p[2] / 25.0, seed + 5, 2))
    for sgn in (-1, 1):
        stone(m, (0.0, sgn * 140.0, 330.0), (19.0, 15.0, 50.0), e=0.2, col=cf((0, 0, 330)), disp=lambda p: 1.0 * fbm(p[0] / 20.0, p[1] / 20.0, p[2] / 20.0, seed + 6, 2))
        lathe(m, (0.0, sgn * 154.0, 360.0), (0, sgn, 0), [(0.0, 0.0), (0.0, 16.0), (5.0, 13.0), (5.0, 0.0)], 12, colf=lambda p, h, r, a: cf(p))
        lathe(m, (0.0, sgn * 140.0, 380.0), (0, 0, 1), [(0.0, 0.0), (0.0, 12.0), (16.0, 2.0)], 8, colf=lambda p, h, r, a: (0.55, 0.42, 0.18, 0.4))
    return m


def path_section(seed=167):
    rnd = random.Random(seed)
    m = Mesh()
    L, Wd = 400.0, 180.0

    def colf(x, y, r):
        c = sandstone(r, (x, y, 1.0), seed, 400.0)
        c = tone(c, 0.85 + 0.25 * r.random())
        sand = smooth(-0.1, 0.4, fbm(x / 160.0, y / 120.0, 2.0, seed + 3)) * 0.8 + 0.5 * smooth(Wd - 70.0, Wd, abs(y))
        return mix(c, SAND, 0.75 * clamp(sand))
    flags(m, rnd, -L * 0.5, L * 0.5, -Wd + 30.0, Wd - 30.0, 3.0, seed, colf, skip=lambda x, y: h01(seed, int(x), int(y)) < 0.08, tilt=3.5, thick=12.0, size=(50.0, 95.0))
    for sgn in (-1, 1):
        x = -L * 0.5
        while x < L * 0.5 - 5.0:
            ln = min(L * 0.5 - x, rnd.uniform(70.0, 120.0))
            stone(m, (x + ln * 0.5, sgn * (Wd - 15.0), 6.0), (ln * 0.5 - 1.5, 14.0, 16.0), e=0.18, col=colf(x, sgn * Wd, rnd),
                  disp=lambda p: 1.5 * fbm(p[0] / 20.0, p[1] / 20.0, p[2] / 20.0, seed + 5, 2))
            x += ln
    box(m, (0.0, 0.0, -10.0), (L * 0.5, Wd - 20.0, 6.0), col=SAND)
    return m


def sun_disc(seed=173):
    m = Mesh()
    lathe(m, (0.0, 0.0, 0.0), (1, 0, 0), [(-3.0, 0.0), (-3.0, 60.0), (3.0, 62.0), (6.0, 56.0), (6.0, 48.0), (3.5, 46.0), (5.0, 20.0), (8.0, 0.0)], 40)
    for i in range(16):
        a = 2 * PI * i / 16
        d = (0.0, math.cos(a), math.sin(a))
        t = (0.0, -math.sin(a), math.cos(a))
        if i % 2 == 0:
            # straight: a long blade
            pts = [add(mul(d, 58.0 + k * 6.0), (0.0, 0.0, 0.0)) for k in range(9)]
            tube(m, pts, lambda tt, th: (lerp(7.0, 0.8, tt), 2.0), na=6, side=lambda p, T, t=t: t)
        else:
            pts = [add(mul(d, 58.0 + k * 5.0), mul(t, 5.0 * math.sin(k * 1.3))) for k in range(9)]
            tube(m, pts, lambda tt, th: (lerp(5.0, 0.8, tt), 1.8), na=6, side=lambda p, T, t=t: t)
    for sgn in (-1, 1):
        stone(m, (7.0, sgn * 16.0, 10.0), (3.0, 7.0, 4.0), e=0.6, nu=4, nv=8)
    stone(m, (8.0, 0.0, -2.0), (3.0, 4.0, 10.0), e=0.6, nu=4, nv=8)
    stone(m, (7.0, 0.0, -20.0), (2.0, 12.0, 2.5), e=0.5, nu=4, nv=8)
    return m


# ================================================================================================ the Tide Clock

GAUGE_MEAN = 15.0


def gauge(seed=179):
    """The Tide Clock's gauge (see the header): one dressed limestone shaft 70 cm square drawn as gridded faces, its +X
    face carved: the slot, the ticks either side (10 cm, every third long), the King Tide's deep notch and its wave, the
    tide-hour dial; drum joints every 65 cm; a stepped foot and a capital."""
    rnd = random.Random(seed)
    m = Mesh()
    h = 34.0
    marks = [GAUGE_MEAN + 10.0 * k for k in range(13)]
    king = GAUGE_MEAN + 420.0
    dial_z, dial_r = 520.0, 30.0

    def colf(p, u, z):
        c = mix(LIME, LIME_PALE, 0.5 + 0.5 * fbm(p[0] / 40.0, p[1] / 40.0, p[2] / 60.0, seed))
        c = tone(c, 0.92 + 0.12 * h01(int(p[2] / 65.0), seed))
        c = mix(c, (0.16, 0.19, 0.12, 0.6), 0.8 * smooth(GAUGE_MEAN + 140.0, GAUGE_MEAN + 20.0, p[2]))     # the tide's wet and weed
        c = mix(c, BARNACLE, 0.5 * smooth(0.3, 0.5, fbm(p[0] / 6.0, p[1] / 6.0, p[2] / 6.0, seed + 2)) * smooth(GAUGE_MEAN + 120.0, GAUGE_MEAN + 60.0, p[2]))
        lk = fbm(p[0] / 30.0, p[1] / 30.0, p[2] / 30.0, seed + 3)
        if p[2] > 250.0 and lk > 0.3:
            c = mix(c, LICHEN_O, 0.5 * smooth(0.3, 0.55, lk))
        return c

    def carve(face, u, z):
        d = 0.6 * fbm(u / 15.0, z / 15.0, len(face), seed, 2)
        if (z % 65.0) < 1.2:
            d -= 1.2
        if face != "+x":
            return d
        y = u - h          # across the face, -h..h
        if abs(y) < 11.0 and z < GAUGE_MEAN + 150.0:
            d -= 9.0                                           # the slot
        for k, zm in enumerate(marks):
            ln = 22.0 if k % 3 == 0 else 11.0
            if 12.0 < abs(y) < 12.0 + ln and abs(z - zm) < 1.3:
                d -= 2.4
        if abs(z - king) < 3.0 and 10.0 < abs(y) < 33.0:
            d -= 5.0                                           # the King Tide's notch
        wz = king + 14.0 + 5.0 * math.sin(y / 5.0)
        if abs(z - wz) < 1.6 and abs(y) < 30.0:
            d += 1.6                                           # its wave
        dr = math.hypot(y, z - dial_z)
        if abs(dr - dial_r) < 1.6:
            d -= 2.0
        if dr < dial_r - 3.0 and dr > 18.0:
            ang = math.atan2(z - dial_z, y)
            if abs(((ang / (2 * PI) * 12.0) % 1.0) - 0.5) > 0.45:
                d -= 2.0
        if dr < 4.0:
            d += 2.5
        # the hand
        ha = math.radians(60.0)
        along = (y * math.cos(ha) + (z - dial_z) * math.sin(ha))
        acr = (-y * math.sin(ha) + (z - dial_z) * math.cos(ha))
        if 0.0 < along < 16.0 and abs(acr) < 1.6:
            d += 1.4
        return d
    # the face grid needs rows at the carving's edges: a fine step
    prism(m, -h, h, -h, h, 20.0, 600.0, 2.2, dispf=carve, colf=colf, top=False)
    stone(m, (0.0, 0.0, 6.0), (62.0, 62.0, 16.0), e=0.14, col=tone(LIME, 0.6))
    stone(m, (0.0, 0.0, 612.0), (46.0, 46.0, 13.0), e=0.14, col=tone(LIME_PALE, 0.95))
    lathe(m, (0.0, 0.0, 624.0), (0, 0, 1), [(0.0, 36.0), (14.0, 24.0), (34.0, 6.0), (40.0, 0.0)], 4, colf=lambda p, *a: tone(LIME_PALE, 0.9))
    return m


def basin(seed=181):
    """The Tide Clock's basin: an oval stone tank round the gauge, its coping 1.3 m over the ground, its floor at -10,
    steps up its -X side and down inside, a culvert mouth to seaward (+X)."""
    rnd = random.Random(seed)
    m = Mesh()
    rx, ry, T = 430.0, 330.0, 68.0
    zs = course_heights([-80.0, 0.0, 130.0], 24.0)

    def colf(p, z, wet):
        c = stone_colour(rnd, 0.3)
        c = mix(c, (0.16, 0.19, 0.12, 0.6), (0.85 if wet else 0.3) * smooth(110.0, 10.0, z))
        return mix(c, DAMP, 0.4 * smooth(10.0, -30.0, z))
    per = 2 * PI * math.sqrt((rx * rx + ry * ry) * 0.5)
    for k in range(len(zs) - 1):
        z0, z1 = zs[k], zs[k + 1]
        a = rnd.uniform(0, 0.2)
        while a < 2 * PI + 1e-3:
            ln = rnd.uniform(40.0, 75.0)
            da = ln / per * 2 * PI
            if a + da > 2 * PI:
                da = 2 * PI - a
                if da < 0.02:
                    break
            am = a + da * 0.5
            p = (math.cos(am) * rx, math.sin(am) * ry)
            tng = norm((-math.sin(am) * rx, math.cos(am) * ry, 0.0))
            nrm = (tng[1], -tng[0], 0.0)
            # (the culvert's mouth to seaward: a gap at the foot)
            if abs(am) < 0.07 and z1 <= 50.0:
                a += da
                continue
            ln2 = da / (2 * PI) * per * 0.5 - 1.2
            stone(m, (p[0], p[1], (z0 + z1) * 0.5), (ln2, T * 0.5, (z1 - z0) * 0.5 - 1.0), (tng, nrm, (0, 0, 1)), e=0.27, col=colf(p, (z0 + z1) * 0.5, True),
                  disp=lambda q, s=k: 1.5 * fbm(q[0] / 24.0, q[1] / 24.0, q[2] / 24.0, seed + s, 2))
            box(m, (p[0], p[1], (z0 + z1) * 0.5), (ln2, T * 0.5 - 7.0, (z1 - z0) * 0.5), (tng, nrm, (0, 0, 1)), col=MORTAR)
            a += da
    # the coping: dressed, worn, one ring
    n = 34
    for i in range(n):
        am = 2 * PI * (i + 0.5) / n
        p = (math.cos(am) * rx, math.sin(am) * ry)
        tng = norm((-math.sin(am) * rx, math.cos(am) * ry, 0.0))
        nrm = (tng[1], -tng[0], 0.0)
        stone(m, (p[0], p[1], 138.0), (per / n * 0.5 - 1.2, T * 0.5 + 6.0, 9.0), (tng, nrm, (0, 0, 1)), e=0.2, col=tone(mix(LIME, LIME_PALE, rnd.random()), 0.95),
              disp=lambda q: 1.2 * fbm(q[0] / 20.0, q[1] / 20.0, q[2] / 20.0, seed + 7, 2))
    # the floor inside, weed-dark
    flags(m, rnd, -rx + 30.0, rx - 30.0, -ry + 30.0, ry - 30.0, -10.0, seed, lambda x, y, r: mix((0.2, 0.22, 0.15, 0.6), (0.34, 0.34, 0.28, 0.7), r.random()),
          skip=lambda x, y: (x / (rx - 40.0)) ** 2 + (y / (ry - 40.0)) ** 2 > 1.0)
    # the culvert's arch over its mouth
    for sgn in (-1, 1):
        stone(m, (rx, sgn * 32.0, 25.0), (36.0, 14.0, 26.0), e=0.2, col=tone(LIME, 0.75))
    stone(m, (rx, 0.0, 58.0), (38.0, 50.0, 9.0), e=0.15, col=tone(LIME, 0.8))
    box(m, (rx - 10.0, 0.0, 20.0), (30.0, 20.0, 22.0), col=(0.03, 0.04, 0.04, 0.4))
    # steps up the outside on -X, down the inside
    for k in range(5):
        z = 13.0 + k * 26.0
        x = -rx - 40.0 - (4 - k) * 34.0
        stone(m, (x, 0.0, z), (19.0, 70.0, 13.0), e=0.16, col=tone(LIME, 0.85 + 0.15 * rnd.random()), disp=lambda q: 1.3 * fbm(q[0] / 20.0, q[1] / 20.0, q[2] / 20.0, seed + 8, 2))
        box(m, (x, 0.0, z * 0.5 - 20.0), (17.0, 66.0, z * 0.5 + 20.0), col=MORTAR)
    for k in range(5):
        z = 117.0 - k * 28.0
        x = -rx + 52.0 + k * 34.0
        stone(m, (x, 0.0, z), (19.0, 64.0, 13.0), e=0.16, col=mix(tone(LIME, 0.8), (0.16, 0.19, 0.12, 0.6), smooth(110.0, 20.0, z)))
        box(m, (x, 0.0, z * 0.5 - 10.0), (17.0, 60.0, z * 0.5 + 5.0), col=MORTAR)
    return m


# ================================================================================================ kelp and salt

def kelp_pit(seed=191, heap=False):
    rnd = random.Random(seed)
    m = Mesh()
    if heap:
        # the soda ash heap: grey-blue lumps on a grey mound
        lathe(m, (0.0, 0.0, -10.0), (0, 0, 1), [(0.0, 120.0), (20.0, 100.0), (45.0, 60.0), (60.0, 20.0), (62.0, 0.0)], 24,
              colf=lambda p, h, r, a: mix((0.32, 0.32, 0.31, 0.95), (0.5, 0.5, 0.48, 0.95), 0.5 + 0.5 * fbm(p[0] / 30.0, p[1] / 30.0, p[2] / 30.0, seed)),
              disp=lambda p, h, r, a: 4.0 * fbm(p[0] / 25.0, p[1] / 25.0, p[2] / 25.0, seed + 1))
        for i in range(26):
            a = rnd.uniform(0, 2 * PI)
            r = rnd.uniform(0.0, 95.0)
            z = 50.0 * (1.0 - r / 115.0) - 5.0
            sz = rnd.uniform(9.0, 22.0)
            c = mix((0.42, 0.44, 0.46, 0.8), (0.68, 0.69, 0.7, 0.8), rnd.random())
            stone(m, (math.cos(a) * r, math.sin(a) * r, z + sz * 0.3), (sz, sz * 0.8, sz * 0.6), e=0.5, nu=4, nv=8, col=c, disp=lambda p, s=i: 2.0 * fbm(p[0] / 8.0, p[1] / 8.0, p[2] / 8.0, seed + s, 2))
        return m
    # the spoil bank round the pit
    lathe(m, (0.0, 0.0, -12.0), (0, 0, 1), [(0.0, 230.0), (16.0, 200.0), (26.0, 175.0), (22.0, 150.0)], 32,
          colf=lambda p, h, r, a: mix(SAND, (0.3, 0.28, 0.24, 0.95), 0.5 + 0.4 * fbm(p[0] / 40.0, p[1] / 40.0, 0.0, seed)),
          disp=lambda p, h, r, a: 3.0 * fbm(p[0] / 30.0, p[1] / 30.0, 0.0, seed + 1), caps=False)
    # the lining: a ring of set stones
    for course, (rr, z, n) in enumerate(((140.0, 4.0, 15), (132.0, 20.0, 14))):
        for i in range(n):
            am = 2 * PI * (i + 0.5 * course) / n
            t = (-math.sin(am), math.cos(am), 0.0)
            nn = (math.cos(am), math.sin(am), 0.0)
            c = tone(stone_colour(rnd, 0.3), 0.75)
            c = mix(c, SOOT, 0.55 * rnd.random())
            stone(m, (math.cos(am) * rr, math.sin(am) * rr, z), (rr * PI / n - 1.5, 17.0, 11.0), (t, nn, (0, 0, 1)), e=0.4, col=c,
                  disp=lambda p, s=i: 2.0 * fbm(p[0] / 15.0, p[1] / 15.0, p[2] / 15.0, seed + s, 2))
    # the ash crust inside: black, a grey bloom, white soda lumps
    def ash(p, h, r, a):
        c = mix(SOOT, (0.3, 0.3, 0.3, 0.95), smooth(0.0, 0.5, fbm(p[0] / 30.0, p[1] / 30.0, 0.0, seed + 3)))
        if fbm(p[0] / 9.0, p[1] / 9.0, 2.0, seed + 4) > 0.45:
            c = (0.6, 0.6, 0.58, 0.9)
        return c
    lathe(m, (0.0, 0.0, 0.0), (0, 0, 1), [(4.0, 0.0), (4.0, 40.0), (6.0, 80.0), (12.0, 118.0), (20.0, 126.0)], 32, colf=ash,
          disp=lambda p, h, r, a: 2.0 * fbm(p[0] / 12.0, p[1] / 12.0, 0.0, seed + 5), caps=False)
    m.tris = [t for t in m.tris]
    return m


def salt_pans(seed=193):
    """A terrace of salt pans 20 m along Y: five pans of uneven shape edged in kerbs of set stones, their crust white
    with grey and the brine's dark wet; the terrace's retaining wall on +X down to -220, gaps for the sluices."""
    rnd = random.Random(seed)
    m = Mesh()
    Lh, D = 1000.0, 420.0
    # the pans: boundaries along Y jittered, each pan's back and front edges wavering
    ys = [-Lh + 40.0]
    while ys[-1] < Lh - 260.0:
        ys.append(ys[-1] + rnd.uniform(250.0, 470.0))
    ys.append(Lh - 40.0)
    xb, xf = -D * 0.5 + 95.0, D * 0.5 - 70.0
    # (round 2: each pan stepped a little lower than the last, the brine let down pan to pan; their kerbs at their own heights)
    zp = 0.0
    zps = []
    for i in range(len(ys) - 1):
        zps.append(zp)
        zp -= rnd.uniform(5.0, 12.0)
    zps = [z - min(zps) + 4.0 for z in zps]
    # the retaining wall, its top over the highest pan
    r = Run((D * 0.5 - 30.0, -Lh), (0.0, 1.0), (1.0, 0.0), Lh * 2.0, 60.0)
    lay(m, rnd, r, course_heights([-220.0, 0.0, max(zps) + 12.0], 22.0), lens=(28.0, 60.0), colf=lambda u, z, q, r_: mix(stone_colour(r_, 0.55), (0.55, 0.54, 0.5, 0.9), 0.3 * smooth(-60.0, 10.0, z)),
        seed=seed, wear=1.3, rubble=0.5)
    for i in range(len(ys) - 1):
        zi = zps[i]
        y0, y1 = ys[i], ys[i + 1]
        sk = rnd.uniform(-90.0, 90.0)
        corners = [(xb + rnd.uniform(0, 40), y0 + sk * 0.5 + rnd.uniform(-30, 30)), (xf - rnd.uniform(0, 50), y0 - sk * 0.5 + rnd.uniform(-30, 30)),
                   (xf - rnd.uniform(0, 50), y1 + rnd.uniform(-40, 40)), (xb + rnd.uniform(0, 40), y1 + rnd.uniform(-40, 40))]
        # the crust: a grid over the quad
        nu_, nv_ = 10, 12
        ids = []
        sd = seed + i * 7
        for a in range(nu_ + 1):
            row = []
            for b in range(nv_ + 1):
                fu, fv = a / nu_, b / nv_
                p0 = (lerp(corners[0][0], corners[1][0], fu), lerp(corners[0][1], corners[1][1], fu))
                p1 = (lerp(corners[3][0], corners[2][0], fu), lerp(corners[3][1], corners[2][1], fu))
                x, y = lerp(p0[0], p1[0], fv), lerp(p0[1], p1[1], fv)
                f = fbm(x / 90.0, y / 90.0, 1.0, sd)
                c = mix(SALT, (0.55, 0.55, 0.52, 0.7), smooth(0.1, 0.5, f))
                if fbm(x / 60.0, y / 60.0, 3.0, sd + 1) > 0.35:
                    c = (0.22, 0.25, 0.26, 0.15)                  # brine, wet and dark
                if i % 4 == 3:
                    c = mix(c, (0.5, 0.42, 0.36, 0.8), 0.6)      # a pan left to the weather
                row.append(m.pt((x, y, zi + 0.8 * f), c))
            ids.append(row)
        m.grid(ids, lambda c: (0.0, 0.0, 1.0), wrap=False)
        # the kerbs round it
        for k in range(4):
            a, b = corners[k], corners[(k + 1) % 4]
            ln = math.hypot(b[0] - a[0], b[1] - a[1])
            t = ((b[0] - a[0]) / ln, (b[1] - a[1]) / ln, 0.0)
            nn = (t[1], -t[0], 0.0)
            u = 0.0
            while u < ln - 4.0:
                sl = min(ln - u, rnd.uniform(26.0, 44.0))
                if k in (0, 2) and abs(u + sl * 0.5 - ln * 0.7) < 25.0:
                    u += sl
                    continue                                       # the sluice gap
                c = tone(stone_colour(rnd, 0.6), 0.95)
                c = mix(c, SALT, 0.35 * rnd.random())
                stone(m, (a[0] + t[0] * (u + sl * 0.5), a[1] + t[1] * (u + sl * 0.5), zi + 5.0 + rnd.uniform(-1.5, 3.0)), (sl * 0.5 - 1.5, 10.0, 9.0 + rnd.uniform(0.0, 3.0)), (t, nn, (0, 0, 1)), e=0.4, nu=4, nv=8, col=c,
                      disp=lambda p, s=k: 1.2 * fbm(p[0] / 12.0, p[1] / 12.0, p[2] / 12.0, sd + s, 2))
                u += sl
    # the feeder channel along the back: a stone-lined runnel of dark brine stepping down with the pans, a board in it
    xc = -D * 0.5 + 52.0
    rows = []
    for k in range(41):
        y = -Lh + 2.0 * Lh * k / 40.0
        zc = lerp(zps[0], zps[-1], k / 40.0) - 6.0
        rows.append([m.pt((xc - 20.0, y, zc), (0.06, 0.08, 0.08, 0.1)), m.pt((xc + 20.0, y, zc), (0.06, 0.08, 0.08, 0.1))])
    m.grid([[r[0] for r in rows], [r[1] for r in rows]], lambda c: (0.0, 0.0, 1.0), wrap=False)
    for side in (-1, 1):
        y = -Lh
        while y < Lh - 4.0:
            sl = min(Lh - y, rnd.uniform(28.0, 46.0))
            zc = lerp(zps[0], zps[-1], (y + sl * 0.5 + Lh) / (2.0 * Lh))
            c = mix(tone(stone_colour(rnd, 0.6), 0.9), SALT, 0.25 * rnd.random())
            stone(m, (xc + side * 31.0, y + sl * 0.5, zc + 2.0), (11.0, sl * 0.5 - 1.5, 9.0), e=0.4, nu=4, nv=8, col=c)
            y += sl
    # the terrace's fill under the pans, stepping with them
    for i in range(len(ys) - 1):
        box(m, (0.0, (ys[i] + ys[i + 1]) * 0.5, zps[i] - 12.0), (D * 0.5 - 20.0, (ys[i + 1] - ys[i]) * 0.5 + 40.0, 10.0), col=(0.4, 0.38, 0.33, 0.95))
    return m


def channel(seed=199):
    """(round 2) A brine channel 4 m along Y between blocks of pans: stone-lined, dark brine in it, a low wall of set
    stones on its -X side, a sluice board across it at +Y."""
    rnd = random.Random(seed)
    m = Mesh()
    rows = []
    for k in range(11):
        y = -200.0 + 40.0 * k
        rows.append([m.pt((-24.0, y, -2.0), (0.06, 0.08, 0.08, 0.1)), m.pt((24.0, y, -2.0), (0.06, 0.08, 0.08, 0.1))])
    m.grid([[r[0] for r in rows], [r[1] for r in rows]], lambda c: (0.0, 0.0, 1.0), wrap=False)
    for side in (-1, 1):
        y = -200.0
        while y < 196.0:
            sl = min(200.0 - y, rnd.uniform(28.0, 46.0))
            c = mix(tone(stone_colour(rnd, 0.6), 0.9), SALT, 0.25 * rnd.random())
            stone(m, (side * 36.0, y + sl * 0.5, 6.0 + (12.0 if side < 0 else 0.0)), (12.0, sl * 0.5 - 1.5, 10.0 + (12.0 if side < 0 else 0.0)), e=0.4, nu=4, nv=8, col=c,
                  disp=lambda p: 1.2 * fbm(p[0] / 12.0, p[1] / 12.0, p[2] / 12.0, seed, 2))
            y += sl
    box(m, (0.0, 0.0, -10.0), (48.0, 200.0, 8.0), col=(0.3, 0.29, 0.26, 0.9))
    return m


def salt_heap(seed=197):
    m = Mesh()
    lathe(m, (0.0, 0.0, -8.0), (0, 0, 1), [(0.0, 120.0), (8.0, 112.0), (40.0, 75.0), (78.0, 30.0), (90.0, 8.0), (92.0, 0.0)], 28,
          colf=lambda p, h, r, a: mix(mix(SALT, (0.66, 0.65, 0.62, 0.8), 0.5 + 0.5 * fbm(p[0] / 20.0, p[1] / 20.0, p[2] / 20.0, seed)), (0.42, 0.4, 0.36, 0.9), smooth(20.0, 0.0, p[2])),
          disp=lambda p, h, r, a: 3.5 * fbm(p[0] / 18.0, p[1] / 18.0, p[2] / 18.0, seed + 1))
    return m


# ================================================================================================ the slip

def slip(seed=199):
    """The Shipwright's slipway: setts 22 m along +X in rows across its 5.2 m, kerbs, the low end weed-slick."""
    rnd = random.Random(seed)
    m = Mesh()
    L, Wd = 2200.0, 260.0

    def colf(x, y, r):
        c = tone(mix((0.42, 0.4, 0.35, 0.9), (0.56, 0.53, 0.46, 0.9), r.random()), 1.0)
        c = mix(c, (0.13, 0.16, 0.08, 0.5), 0.85 * smooth(L * 0.15, L * 0.5, x))
        c = mix(c, SAND, 0.5 * smooth(0.2, 0.6, fbm(x / 150.0, y / 150.0, 2.0, seed)) * smooth(L * 0.2, -L * 0.3, x))
        return c
    flags(m, rnd, -L * 0.5, L * 0.5, -Wd + 26.0, Wd - 26.0, 3.0, seed, colf, size=(34.0, 62.0), thick=14.0, tilt=1.5)
    for sgn in (-1, 1):
        x = -L * 0.5
        while x < L * 0.5 - 5.0:
            ln = min(L * 0.5 - x, rnd.uniform(80.0, 130.0))
            stone(m, (x + ln * 0.5, sgn * (Wd - 13.0), 8.0), (ln * 0.5 - 1.5, 13.0, 20.0), e=0.2, col=colf(x, Wd, rnd),
                  disp=lambda p: 1.5 * fbm(p[0] / 20.0, p[1] / 20.0, p[2] / 20.0, seed + 5, 2))
            box(m, (x + ln * 0.5, sgn * (Wd - 13.0), -100.0), (ln * 0.5 - 1.0, 12.0, 95.0), col=MORTAR)
            x += ln
    box(m, (0.0, 0.0, -60.0), (L * 0.5, Wd - 24.0, 55.0), col=MORTAR)
    return m


# ================================================================================================ the Gate of Shells

def shells_on(m, rnd, run, u0, u1, z0, z1, density, seed, obst=()):
    """Shells set in a run's outer face: cockles, limpets, oysters, white to pink and blue-grey, thickest in drifts."""
    area = (u1 - u0) * (z1 - z0)
    n = int(area * density / 1000.0)
    ax = run.axes()
    for i in range(n):
        u, z = rnd.uniform(u0, u1), rnd.uniform(z0, z1)
        if fbm(u / 140.0, z / 120.0, 1.0, seed) < -0.15 + 0.4 * smooth(z1 - 80.0, z1, z):
            continue
        if any(a - 6.0 < u < b + 6.0 and c - 6.0 < z < d + 6.0 for (a, b, c, d) in obst):
            continue
        k = rnd.random()
        col = (0.76, 0.73, 0.66, 0.45) if k < 0.45 else (0.72, 0.52, 0.48, 0.45) if k < 0.7 else (0.45, 0.47, 0.5, 0.4) if k < 0.85 else (0.62, 0.56, 0.44, 0.5)
        sz = rnd.uniform(4.0, 9.0)
        a = rnd.uniform(0, 2 * PI)
        t = add(mul(ax[0], math.cos(a)), mul(ax[2], math.sin(a)))
        b = add(mul(ax[0], -math.sin(a)), mul(ax[2], math.cos(a)))
        c = run.at(u, run.T * 0.5 + 2.2, z)
        stone(m, c, (sz, sz * 0.85, sz * 0.32), (t, b, ax[1]), e=0.8, nu=3, nv=6, col=col)


def shell_wall(seed=211):
    """The Gate of Shells' wall (see the header)."""
    rnd = random.Random(seed)
    m = Mesh()
    L, T = 800.0, 220.0
    r = Run((0.0, -L * 0.5), (0.0, 1.0), (-1.0, 0.0), L, T)
    slits = []
    for k in range(3):
        u = L * (k + 0.5) / 3.0 + rnd.uniform(-30, 30)
        slits.append((u - 8.0, u + 8.0, 170.0, 280.0))
    zs = course_heights([-300.0, 0.0, 170.0, 280.0, 400.0], 40.0)

    def colf(u, z, isq, r_):
        c = mix((0.58, 0.55, 0.48, 0.9), (0.62, 0.52, 0.46, 0.9), r_.random() * 0.7)
        c = tone(c, 0.82 + 0.25 * r_.random())
        if r_.random() < 0.12:
            c = mix(c, (0.48, 0.47, 0.44, 0.9), 0.6)
        return mix(c, DAMP, 0.45 * smooth(50.0, -20.0, z))
    lay(m, rnd, r, zs, obst=slits + [(s[0] - 14.0, s[1] + 14.0, 280.0, 300.0) for s in slits], quoin=(False, False), lens=(60.0, 110.0), colf=colf, seed=seed, wear=1.2, rubble=0.15)
    # the parapet on the outer face, its slits, coping
    par = Run((-T * 0.5 + 32.0, -L * 0.5), (0.0, 1.0), (-1.0, 0.0), L, 64.0)
    pslits = [(L * (k + 0.5) / 5.0 - 7.0, L * (k + 0.5) / 5.0 + 7.0, 430.0, 500.0) for k in range(5)]
    lay(m, rnd, par, course_heights([400.0, 430.0, 500.0, 520.0], 30.0), obst=pslits, quoin=(False, False), lens=(50.0, 90.0), colf=colf, seed=seed + 3, wear=1.1)
    u = 0.0
    while u < L - 4.0:
        ln = min(L - u, rnd.uniform(70.0, 110.0))
        stone(m, par.at(u + ln * 0.5, 0.0, 530.0), (ln * 0.5 - 1.2, 38.0, 10.0), par.axes(), e=0.2, col=tone(LIME_PALE, 0.9 + 0.1 * rnd.random()))
        u += ln
    # the walk's flags
    flags(m, rnd, -T * 0.5 + 64.0, T * 0.5, -L * 0.5, L * 0.5, 404.0, seed + 5, lambda x, y, r_: tone((0.44, 0.42, 0.37, 0.9), 0.9 + 0.2 * r_.random()))
    shells_on(m, rnd, r, 0.0, L, 10.0, 395.0, 2.6, seed + 9, obst=slits)
    shells_on(m, rnd, Run((-T * 0.5 + 32.0, -L * 0.5), (0.0, 1.0), (-1.0, 0.0), L, 64.0), 0.0, L, 405.0, 515.0, 2.0, seed + 11, obst=pslits)
    return m


def gatehouse(seed=223):
    """The Gate of Shells' gate (see the header): two towers 4 m square, the gate between them under a great lintel and a
    relieving panel carved with a scallop shell, the passage 3.6 m wide along X; merlons; shells over the outer face."""
    rnd = random.Random(seed)
    m = Mesh()
    T = 420.0   # depth along X

    def colf(u, z, isq, r_):
        c = mix((0.58, 0.55, 0.48, 0.9), (0.62, 0.52, 0.46, 0.9), r_.random() * 0.7)
        c = tone(c, 0.82 + 0.25 * r_.random())
        if isq:
            c = tone(c, 1.06)
        return mix(c, DAMP, 0.45 * smooth(50.0, -20.0, z))
    zs = course_heights([-300.0, 0.0, 340.0, 420.0, 700.0], 40.0)
    zt = course_heights([-300.0, 0.0, 340.0, 420.0, 700.0, 780.0], 40.0)
    for sgn in (-1, 1):
        yc = sgn * (180.0 + 200.0)
        # a tower: its four faces as runs (outer -X, inner +X, its sides)
        runs = [Run((-T * 0.5 + 30.0, yc - 200.0), (0.0, 1.0), (-1.0, 0.0), 400.0, 60.0), Run((T * 0.5 - 30.0, yc + 200.0), (0.0, -1.0), (1.0, 0.0), 400.0, 60.0),
                Run((-T * 0.5, yc - 200.0 + 30.0), (1.0, 0.0), (0.0, -1.0), T, 60.0), Run((T * 0.5, yc + 200.0 - 30.0), (-1.0, 0.0), (0.0, 1.0), T, 60.0)]
        for i, r in enumerate(runs):
            fb = i < 2
            slit = [(170.0, 186.0, 200.0, 300.0)] if i == 0 else []
            lay(m, rnd, r, zt, obst=slit, trim=(lambda k, fb=fb: (0.0, 0.0) if (k % 2 == 0) == fb else (-60.0, -60.0)), lens=(55.0, 100.0), colf=colf, seed=seed + i, wear=1.15, rubble=0.12)
            if i == 0:
                shells_on(m, rnd, r, 0.0, 400.0, 10.0, 760.0, 2.6, seed + 20 + sgn, obst=slit)
        box(m, (0.0, yc, 240.0), (T * 0.5 - 50.0, 150.0, 540.0), col=MORTAR)
        # merlons round its top
        for k in range(12):
            side = k // 3
            f = (k % 3 + 0.5) / 3.0
            pts = [(-T * 0.5 + 30.0, yc - 200.0 + 400.0 * f), (T * 0.5 - 30.0, yc - 200.0 + 400.0 * f), (-T * 0.5 + T * f, yc - 170.0), (-T * 0.5 + T * f, yc + 170.0)][side]
            stone(m, (pts[0], pts[1], 815.0), (34.0 if side < 2 else 30.0, 30.0 if side < 2 else 34.0, 36.0), e=0.2, col=colf(0, 800, True, rnd))
    # the gate's middle: the walls of the passage are the towers' sides; over it the lintel, the panel, the walling to 700
    stone(m, (0.0, 0.0, 380.0), (T * 0.5 - 4.0, 262.0, 40.0), e=0.12, col=tone((0.6, 0.56, 0.48, 0.9), 0.95),
          disp=lambda p: 2.0 * fbm(p[0] / 40.0, p[1] / 40.0, p[2] / 40.0, seed + 31, 2))
    mid = Run((-T * 0.5 + 40.0, -180.0), (0.0, 1.0), (-1.0, 0.0), 360.0, 80.0)
    lay(m, rnd, mid, course_heights([420.0, 700.0], 40.0), obst=[(60.0, 300.0, 430.0, 600.0)], quoin=(False, False), lens=(50.0, 90.0), colf=colf, seed=seed + 40, wear=1.1)
    mid2 = Run((T * 0.5 - 40.0, 180.0), (0.0, -1.0), (1.0, 0.0), 360.0, 80.0)
    lay(m, rnd, mid2, course_heights([420.0, 700.0], 40.0), quoin=(False, False), lens=(50.0, 90.0), colf=colf, seed=seed + 41, wear=1.1)
    box(m, (0.0, 0.0, 560.0), (T * 0.5 - 70.0, 178.0, 140.0), col=MORTAR)
    # the scallop panel: a fan of ribs carved in relief on a slab set back in the opening
    panel_x = -T * 0.5 + 36.0
    stone(m, (panel_x + 14.0, 0.0, 515.0), (14.0, 122.0, 87.0), e=0.1, col=(0.62, 0.58, 0.5, 0.85))
    for i in range(13):
        a = math.radians(-78.0 + 156.0 * i / 12.0)
        d = (0.0, math.sin(a), math.cos(a))
        pts = [add((panel_x, 0.0, 440.0), mul(d, 14.0 + 136.0 * k / 8.0 * (0.92 + 0.08 * math.cos(a * 2.0)))) for k in range(9)]
        tube(m, pts, lambda t, th: (lerp(3.0, 7.5, t), lerp(3.0, 6.0, t)), na=8, side=lambda p, T_: (1.0, 0.0, 0.0), colf=lambda p, t, th: tone((0.66, 0.62, 0.54, 0.85), 0.9 + 0.15 * t))
    stone(m, (panel_x - 2.0, 0.0, 444.0), (8.0, 26.0, 12.0), e=0.4, col=(0.62, 0.58, 0.5, 0.85))
    # the walk over the gate, its merlons
    flags(m, rnd, -T * 0.5 + 60.0, T * 0.5 - 40.0, -180.0, 180.0, 704.0, seed + 50, lambda x, y, r_: tone((0.44, 0.42, 0.37, 0.9), 0.9 + 0.2 * r_.random()))
    for k in range(3):
        stone(m, (-T * 0.5 + 40.0, -120.0 + k * 120.0, 735.0), (38.0, 30.0, 35.0), e=0.2, col=colf(0, 730, True, rnd))
    shells_on(m, rnd, mid, 0.0, 360.0, 425.0, 700.0, 2.6, seed + 60, obst=[(60.0, 300.0, 430.0, 600.0)])
    return m


# ================================================================================================ the shore's small things

def rock_pool(seed=229, R=180.0):
    """A rock pool's rim: an uneven ring of rough rock, its crest weed-dark and barnacled, anemones in its inner face,
    the floor at -30 (the water is the code's plane at -8)."""
    m = Mesh()
    na, nr = 40, 9
    rows = []
    for i in range(nr + 1):
        f = i / nr
        row = []
        for j in range(na):
            a = 2 * PI * j / na
            wob = 1.0 + 0.22 * fbm(math.cos(a) * 1.5, math.sin(a) * 1.5, 0.0, seed)
            rr = lerp(R * 0.55, R * 1.35, f) * wob
            crest = math.sin(PI * clamp((f - 0.05) / 0.9)) ** 0.7
            z = -32.0 + 32.0 * smooth(0.0, 0.25, f) + 34.0 * crest * (0.6 + 0.5 * fbm(math.cos(a) * 3.0, math.sin(a) * 3.0, f, seed + 1)) - 22.0 * smooth(0.75, 1.0, f)
            z += 6.0 * fbm(math.cos(a) * rr / 20.0, math.sin(a) * rr / 20.0, 1.0, seed + 2)
            p = (math.cos(a) * rr, math.sin(a) * rr, z)
            c = mix((0.07, 0.07, 0.065, 0.55), (0.17, 0.165, 0.15, 0.8), 0.5 + 0.5 * fbm(p[0] / 40.0, p[1] / 40.0, 0.0, seed + 3))
            c = mix(c, (0.04, 0.05, 0.025, 0.4), 0.8 * smooth(5.0, -20.0, z))
            if z > 4.0 and fbm(p[0] / 7.0, p[1] / 7.0, 0.0, seed + 4) > 0.3:
                c = mix(c, (0.36, 0.35, 0.32, 0.95), 0.6)
            if -22.0 < z < -6.0 and f < 0.3 and fbm(p[0] / 9.0, p[1] / 9.0, 3.0, seed + 5) > 0.45:
                c = (0.5, 0.16, 0.12, 0.5) if h01(i, j, seed) < 0.6 else (0.18, 0.4, 0.26, 0.5)    # anemones
            row.append(m.pt(p, c))
        rows.append(row)
    m.grid(rows, lambda c: (0.0, 0.0, 1.0))
    m.fan(rows[0], (0.0, 0.0, -32.0), (0.0, 0.0, 1.0), (0.1, 0.12, 0.07, 0.5))
    return m


def blowhole(seed=233):
    """A blowhole's collar: a ring of rough wet black rock heaped round its throat (weed in its lip, barnacles on its
    crest), the shelf round it falling away, salt crust only in thin broken flakes on the far side of the ring."""
    m = Mesh()
    na = 56
    prof = [(28.0, -260.0), (32.0, -140.0), (38.0, -60.0), (46.0, -12.0), (58.0, 18.0), (72.0, 36.0), (90.0, 44.0), (110.0, 40.0), (132.0, 28.0),
            (158.0, 14.0), (190.0, 4.0), (225.0, -2.0), (265.0, -8.0), (310.0, -16.0)]
    rows = []
    for i, (r, z) in enumerate(prof):
        row = []
        for j in range(na):
            a = 2 * PI * j / na
            wob = 1.0 + 0.18 * fbm(math.cos(a) * 1.7, math.sin(a) * 1.7, 0.3, seed)
            lump = (14.0 * fbm(math.cos(a) * 4.0 * r / 90.0, math.sin(a) * 4.0 * r / 90.0, 2.0, seed + 1) + 6.0 * fbm(math.cos(a) * 11.0, math.sin(a) * 11.0, i * 0.7, seed + 7)) if 3 <= i <= 10 else 0.0
            p = (math.cos(a) * r * wob, math.sin(a) * r * wob, z + lump * smooth(46.0, 80.0, r) * (1.0 - smooth(170.0, 230.0, r)))
            c = (0.012, 0.012, 0.014, 0.25) if i < 3 else mix((0.025, 0.026, 0.026, 0.3), (0.05, 0.05, 0.048, 0.35), 0.5 + 0.5 * fbm(p[0] / 25.0, p[1] / 25.0, 0.0, seed + 3))
            if 2 <= i <= 4:
                c = mix(c, (0.03, 0.045, 0.02, 0.3), 0.6)                                        # weed in its lip
            if 6 <= i <= 8 and fbm(p[0] / 6.0, p[1] / 6.0, 1.0, seed + 4) > 0.3:
                c = mix(c, (0.3, 0.29, 0.26, 0.9), 0.6)                                          # barnacles on the crest
            if i >= 10:
                c = mix(c, (0.16, 0.15, 0.13, 0.85), smooth(10.0, 13.0, float(i)))               # the dry shelf beyond
                fl = fbm(p[0] / 14.0, p[1] / 14.0, 4.0, seed + 5)
                if 10 <= i <= 12 and fl > 0.42:
                    c = mix(c, SALT, 0.75)                                                       # thin broken salt
            row.append(m.pt(p, c))
        rows.append(row)
    m.grid(rows, lambda c: (-c[0], -c[1], 0.0) if c[2] < -30.0 else (0.0, 0.0, 1.0))
    return m


def weir(seed=239):
    rnd = random.Random(seed)
    m = Mesh()
    r = Run((0.0, -300.0), (0.0, 1.0), (1.0, 0.0), 600.0, 80.0)

    def colf(u, z, isq, r_):
        c = mix((0.3, 0.29, 0.26, 0.8), (0.46, 0.44, 0.38, 0.9), r_.random())
        c = mix(c, (0.09, 0.11, 0.06, 0.55), 0.8 * smooth(55.0, 5.0, z))
        if r_.random() < 0.4:
            c = mix(c, BARNACLE, 0.5)
        return c
    lay(m, rnd, r, course_heights([-40.0, 0.0, 70.0], 22.0), quoin=(False, False), lens=(26.0, 52.0), e=0.55, colf=colf, seed=seed, wear=1.3, core=(0.12, 0.13, 0.09, 0.6), gap=2.4, rubble=0.4)
    for i in range(16):
        u = rnd.uniform(10.0, 590.0)
        stone(m, r.at(u, rnd.uniform(-30, 30), 82.0), (rnd.uniform(16, 26), rnd.uniform(14, 22), 11.0), r.axes(), e=0.6, nu=4, nv=8, col=colf(u, 80.0, False, rnd))
    return m


def oysters(seed=241):
    rnd = random.Random(seed)
    m = Mesh()
    for i in range(30):
        a = rnd.uniform(0, 2 * PI)
        r = 30.0 * math.sqrt(rnd.random())
        z = 28.0 * (1.0 - r / 34.0) * rnd.uniform(0.5, 1.0)
        sz = rnd.uniform(6.0, 12.0)
        tilt = norm((rnd.uniform(-0.8, 0.8), rnd.uniform(-0.8, 0.8), 1.0))
        t0 = norm(cross(tilt, (math.cos(a), math.sin(a), 0.0)))
        t1 = cross(tilt, t0)
        c = mix((0.46, 0.44, 0.42, 0.7), (0.58, 0.55, 0.53, 0.7), rnd.random())
        if rnd.random() < 0.3:
            c = mix(c, (0.36, 0.3, 0.38, 0.6), 0.5)
        stone(m, (math.cos(a) * r, math.sin(a) * r, z), (sz * 1.4, sz, sz * 0.35), (t0, t1, tilt), e=0.75, nu=4, nv=8, col=c,
              disp=lambda p, s=i: 1.2 * fbm(p[0] / 4.0, p[1] / 4.0, p[2] / 4.0, seed + s, 2))
    lathe(m, (0.0, 0.0, -6.0), (0, 0, 1), [(0.0, 40.0), (12.0, 30.0), (20.0, 0.0)], 14, colf=lambda p, h, r, a: (0.08, 0.09, 0.07, 0.6))
    return m


def nest(seed=251):
    m = Mesh()
    lathe(m, (0.0, 0.0, -8.0), (0, 0, 1), [(0.0, 150.0), (10.0, 120.0), (22.0, 85.0), (20.0, 55.0), (10.0, 30.0), (8.0, 0.0)], 32,
          colf=lambda p, h, r, a: mix((0.62, 0.56, 0.43, 0.95), (0.5, 0.44, 0.33, 0.9), smooth(60.0, 25.0, r) * 0.7 + 0.25 * (0.5 + 0.5 * fbm(p[0] / 20.0, p[1] / 20.0, 0.0, seed))),
          disp=lambda p, h, r, a: 2.0 * fbm(p[0] / 15.0, p[1] / 15.0, 0.0, seed + 1))
    return m


def track(seed=257):
    """A turtle's track up the sand 10 m along +X: a dragged furrow, the flippers' scoops either side."""
    m = Mesh()
    L, Wd = 1000.0, 60.0
    xs = [L * k / 200.0 for k in range(201)]
    ys = [-Wd + 2 * Wd * k / 16.0 for k in range(17)]
    ids = []
    for y in ys:
        row = []
        for x in xs:
            z = -3.5 * math.exp(-(y / 9.0) ** 2)
            ph = (x / 32.0 + (0.5 if y > 0 else 0.0)) % 1.0
            side = smooth(20.0, 35.0, abs(y)) * (1.0 - smooth(48.0, 58.0, abs(y)))
            z += side * (2.6 * math.sin(ph * 2 * PI) - 0.8)
            z -= 2.0 * smooth(0.0, 6.0, x) * 0.0
            fade = smooth(0.0, 60.0, x) * smooth(L, L - 60.0, x) * smooth(Wd, Wd - 12.0, abs(y))
            col = mix((0.36, 0.32, 0.24, 0.95), (0.25, 0.21, 0.15, 0.9), clamp(-z / 3.0) * 0.8)
            row.append(m.pt((x, y, z * fade + 1.0 - 1.5 * (1.0 - fade)), col))
        ids.append(row)
    m.grid(ids, lambda c: (0.0, 0.0, 1.0), wrap=False)
    return m


def turtle(seed=263):
    m = Mesh()
    ellipsoid_pts = None
    stone(m, (0.0, 0.0, 6.0), (16.0, 12.0, 6.0), e=0.9, nu=6, nv=14, disp=lambda p: 0.8 * math.sin(p[0] * 0.7) * math.sin(p[1] * 0.7))
    stone(m, (19.0, 0.0, 6.0), (5.0, 4.0, 3.5), e=0.9, nu=4, nv=8)
    for sx, sy, ln in ((8.0, 1, 12.0), (8.0, -1, 12.0), (-10.0, 1, 7.0), (-10.0, -1, 7.0)):
        a = math.radians(35.0 * sy if sx > 0 else 130.0 * sy)
        d = (math.cos(a), math.sin(a), 0.0)
        stone(m, add((sx, sy * 9.0, 3.0), mul(d, ln * 0.6)), (ln, 3.5, 1.2), (d, (-d[1], d[0], 0.0), (0.0, 0.0, 1.0)), e=0.8, nu=4, nv=8)
    return m


for _n, _f in (("SM_OceanLandTerrace_A", terrace), ("SM_OceanLandDryWall_A", dry_wall), ("SM_OceanLandWell_A", well), ("SM_OceanLandJaw_A", jaw),
               ("SM_OceanLandCairn_A", cairn), ("SM_OceanLandRib_A", rib), ("SM_OceanLandVertebra_A", vertebra), ("SM_OceanLandShell_A", shell),
               ("SM_OceanLandMirror_A", mirror), ("SM_OceanLandMirrorFace_A", lambda: mirror(face_only=True)), ("SM_OceanLandStand_A", stand),
               ("SM_OceanLandStand_B", lambda: stand(broken=True)), ("SM_OceanLandPath_A", path_section), ("SM_OceanLandSunDisc_A", sun_disc),
               ("SM_OceanLandGauge_A", gauge), ("SM_OceanLandBasin_A", basin), ("SM_OceanLandKelpPit_A", kelp_pit), ("SM_OceanLandKelpPit_B", lambda: kelp_pit(heap=True)),
               ("SM_OceanLandSaltPans_A", salt_pans), ("SM_OceanLandSaltPans_B", lambda: salt_pans(seed=307)), ("SM_OceanLandSaltHeap_A", salt_heap),
               ("SM_OceanLandSlip_A", slip), ("SM_OceanLandChannel_A", channel), ("SM_OceanLandShellWall_A", shell_wall), ("SM_OceanLandGatehouse_A", gatehouse),
               ("SM_OceanLandRockPool_A", rock_pool), ("SM_OceanLandRockPool_B", lambda: rock_pool(seed=311, R=120.0)), ("SM_OceanLandBlowhole_A", blowhole),
               ("SM_OceanLandWeir_A", weir), ("SM_OceanLandOysters_A", oysters), ("SM_OceanLandNest_A", nest), ("SM_OceanLandTrack_A", track),
               ("SM_OceanLandTurtle_A", turtle)):
    MESHES[_n] = _f


# ================================================================================================ the Drowned Colossus

def colossus(seed=271):
    """The Sunwatch's champion lying face-down in the Gate Inlet (see the header): a sandstone figure 40 m tall lying
    along X, its head at +X turned so its right cheek shows (-Y), its right arm reaching on past the head toward the pass,
    its left pinned under it, the legs trailing, toes dug in. Origin on the inlet floor under its hips; the parts go 1.5 m
    under. Its back eaten into hollows grown with coral, barnacles and weed at the tide, the stone sun-scoured above."""
    rnd = random.Random(seed)
    m = Mesh()

    def col(p):
        z = p[2]
        c = mix((0.34, 0.24, 0.15, 0.9), (0.5, 0.37, 0.24, 0.9), 0.5 + 0.5 * fbm(p[0] / 300.0, p[1] / 300.0, p[2] / 200.0, seed))
        c = tone(c, 0.85 + 0.2 * fbm(p[0] / 60.0, p[1] / 60.0, p[2] / 60.0, seed + 1, 2))
        c = mix(c, (0.62, 0.55, 0.44, 0.95), 0.35 * smooth(260.0, 430.0, z) * (0.5 + 0.5 * fbm(p[0] / 150.0, p[1] / 150.0, 0.0, seed + 2)))   # sun and salt
        streak = fbm(p[0] / 18.0, p[1] / 18.0, z / 260.0, seed + 11)
        c = tone(c, 1.0 - 0.45 * smooth(0.15, 0.55, streak) * smooth(400.0, 120.0, z))                        # run-off streaks down its sides
        alg = smooth(0.05, 0.45, fbm(p[0] / 220.0, p[1] / 220.0, z / 160.0, seed + 12))
        c = mix(c, (0.16, 0.18, 0.11, 0.7), 0.55 * alg * smooth(330.0, 150.0, z))                            # green-black weed films
        if fbm(p[0] / 40.0, p[1] / 40.0, p[2] / 40.0, seed + 13) > 0.38:
            c = mix(c, (0.42, 0.43, 0.36, 0.9), 0.6)                                                      # lichen crusts
        c = mix(c, (0.09, 0.1, 0.06, 0.55), 0.9 * smooth(70.0, 0.0, z))                                       # under the tide
        band = smooth(40.0, 90.0, z) * (1.0 - smooth(150.0, 210.0, z + 40.0 * fbm(p[0] / 200.0, p[1] / 200.0, 0.0, seed + 3)))
        if band > 0.0:
            c = mix(c, (0.13, 0.14, 0.07, 0.6), 0.6 * band)
            if fbm(p[0] / 9.0, p[1] / 9.0, p[2] / 9.0, seed + 4) > 0.1:
                c = mix(c, BARNACLE, 0.7 * band)
        return c

    def erode(p, k=1.0):
        d = 6.0 * fbm(p[0] / 120.0, p[1] / 120.0, p[2] / 120.0, seed + 5, 2) + 2.5 * fbm(p[0] / 25.0, p[1] / 25.0, p[2] / 25.0, seed + 6, 2)
        return d * k

    def hollow(p):
        # the back eaten through: pits on the upper surfaces, coral in them
        if p[2] < 230.0:
            return 0.0
        h = fbm(p[0] / 260.0, p[1] / 260.0, 3.0, seed + 7)
        return -90.0 * smooth(0.18, 0.5, h) * smooth(230.0, 320.0, p[2])

    def body_col(p):
        c = col(p)
        h = fbm(p[0] / 260.0, p[1] / 260.0, 3.0, seed + 7)
        if p[2] > 200.0 and h > 0.2:
            k = fbm(p[0] / 30.0, p[1] / 30.0, p[2] / 30.0, seed + 8)
            cc = (0.66, 0.34, 0.2, 0.7) if k > 0.15 else (0.68, 0.52, 0.5, 0.7) if k > -0.2 else (0.7, 0.66, 0.56, 0.7)
            c = mix(c, cc, smooth(0.2, 0.45, h))
        return c

    def limb(pts, radii, na=28, ring_n=None, flat=1.0, extra=None, hol=True):
        path = spline(pts, ring_n or max(12, len(pts) * 10))

        def rad(t, th):
            k = t * (len(radii) - 1)
            i = min(int(k), len(radii) - 2)
            r = lerp(radii[i], radii[i + 1], k - i)
            sq = lerp(1.0, (abs(math.cos(th)) ** 3 + abs(math.sin(th)) ** 3) ** (-1.0 / 3.0), 0.45)
            return r * sq, r * flat * sq

        def disp(p, t, th):
            d = erode(p)
            if hol:
                d += hollow(p)
            if extra:
                d += extra(p, t, th)
            return d
        tube(m, path, rad, na=na, side=lambda p, T: (0.0, 0.0, 1.0) if abs(T[2]) < 0.9 else (1.0, 0.0, 0.0), disp=disp, colf=lambda p, t, th: body_col(p))

    def blob(c, r, ax=None, k=1.0, hol=True, colf=None, nu=14, nv=28):
        ax = ax or ((1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0))
        i0 = len(m.pts)
        stone(m, c, r, ax, e=0.95, nu=nu, nv=nv, disp=lambda p: erode(p, k) + (hollow(p) if hol else 0.0))
        m.recolour(i0, lambda p, c0: (colf or body_col)(p))

    # the torso: a long lofted mass, the spine's groove down its back
    def spine(p, t, th):
        return -22.0 * math.exp(-(p[1] / 70.0) ** 2) * smooth(200.0, 330.0, p[2])
    path = [(-150.0, 0.0, 110.0), (300.0, 0.0, 100.0), (700.0, 0.0, 115.0), (1050.0, 0.0, 130.0), (1300.0, 0.0, 120.0)]
    sp = spline(path, 60)

    def trad(t, th):
        b = lerp(lerp(420.0, 360.0, smooth(0.0, 0.4, t)), 500.0, smooth(0.4, 1.0, t))
        a = lerp(lerp(230.0, 200.0, smooth(0.0, 0.4, t)), 245.0, smooth(0.4, 1.0, t))
        # (its side: across; up: its thickness, the belly flat on the floor; squared off like dressed stone)
        sq = (abs(math.cos(th)) ** 3 + abs(math.sin(th)) ** 3) ** (-1.0 / 3.0)
        return a * lerp(1.0, sq, 0.6), b * lerp(1.0, sq, 0.6)
    tube(m, sp, trad, na=48, side=lambda p, T: (0.0, 0.0, 1.0), disp=lambda p, t, th: erode(p) + hollow(p) + spine(p, t, th), colf=lambda p, t, th: body_col(p))
    # the pleated kilt round its hips, its belt
    def pleat(p, t, th):
        return 9.0 * (1.0 if math.sin(th * 46.0) > 0.0 else -1.0) * smooth(0.1, 0.3, t) + erode(p, 0.7) + hollow(p)
    tube(m, spline([(-420.0, 0.0, 115.0), (-150.0, 0.0, 118.0), (130.0, 0.0, 112.0)], 24), lambda t, th: (lerp(262.0, 245.0, t), lerp(470.0, 400.0, t)), na=64,
         side=lambda p, T: (0.0, 0.0, 1.0), disp=pleat, colf=lambda p, t, th: tone(body_col(p), 0.92 if math.sin(th * 46.0) > 0.0 else 1.0))
    tube(m, spline([(110.0, 0.0, 112.0), (190.0, 0.0, 114.0)], 6), lambda t, th: (232.0, 395.0), na=48, side=lambda p, T: (0.0, 0.0, 1.0),
         disp=lambda p, t, th: erode(p, 0.5), colf=lambda p, t, th: tone(body_col(p), 0.8))
    # the buttocks, the shoulder blades
    for s in (-1, 1):
        blob((1080.0, s * 250.0, 255.0), (200.0, 180.0, 90.0))
    # the legs trailing back, the toes dug in
    def turn(i_from, pivot, yaw, off, roll=0.0):
        cy, sy = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
        cr, sr = math.cos(math.radians(roll)), math.sin(math.radians(roll))

        def f(q):
            x, y, z = q[0] - pivot[0], q[1] - pivot[1], q[2] - pivot[2]
            y, z = y * cr - z * sr, y * sr + z * cr
            x, y = x * cy - y * sy, x * sy + y * cy
            return (x + pivot[0] + off[0], y + pivot[1] + off[1], z + pivot[2] + off[2])
        m.move(i_from, f)
    legs_from = len(m.pts)
    for s in (-1, 1):
        if s < 0:
            limb([(-100.0, s * 210.0, 120.0), (-600.0, s * 240.0, 110.0), (-1050.0, s * 255.0, 95.0), (-1500.0, s * 250.0, 95.0), (-1950.0, s * 240.0, 75.0)],
                 [230.0, 200.0, 150.0, 140.0, 90.0], na=32)
            blob((-1500.0, s * 250.0, 150.0), (330.0, 130.0, 110.0))                  # the calf
            blob((-2040.0, s * 240.0, 60.0), (120.0, 105.0, 230.0), ax=((1.0, 0.0, 0.0), (0.0, 1.0, 0.0), norm((-0.3, 0.0, 1.0))))   # the foot, heel up
            continue
        # the left leg broken at the knee, its shin and foot lying apart, rolled onto its side
        limb([(-100.0, s * 210.0, 120.0), (-600.0, s * 240.0, 110.0), (-1060.0, s * 255.0, 95.0)], [230.0, 200.0, 152.0], na=32)
        i1 = len(m.pts)
        limb([(-1090.0, s * 255.0, 95.0), (-1500.0, s * 250.0, 95.0), (-1950.0, s * 240.0, 75.0)], [150.0, 140.0, 90.0], na=32)
        blob((-1500.0, s * 250.0, 150.0), (330.0, 130.0, 110.0))
        blob((-2040.0, s * 240.0, 60.0), (120.0, 105.0, 230.0), ax=((1.0, 0.0, 0.0), (0.0, 1.0, 0.0), norm((-0.3, 0.0, 1.0))))
        turn(i1, (-1090.0, 255.0, 95.0), 22.0, (-260.0, 340.0, -40.0), 70.0)
    # (the legs half sunk into the inlet's sand: the code sets the statue's depth; these sink a further metre)
    m.move(legs_from, lambda q: (q[0], q[1], q[2] - 70.0 * smooth(-200.0, -900.0, q[0])))
    # the right arm reaching on past the head toward the pass, the left pinned along its side
    # (round 2: broken as a fallen statue is) the right arm snapped at the elbow, its forearm and hand lying apart,
    # turned and sunk; rubble at the break
    limb([(1150.0, -430.0, 180.0), (1450.0, -560.0, 150.0), (1760.0, -660.0, 128.0)], [175.0, 155.0, 132.0], na=28)
    i0 = len(m.pts)
    limb([(1790.0, -665.0, 128.0), (2100.0, -650.0, 105.0), (2420.0, -610.0, 85.0)], [128.0, 115.0, 95.0], na=28)
    blob((2600.0, -610.0, 55.0), (200.0, 160.0, 60.0))
    for f in range(4):
        y = -700.0 + f * 62.0
        limb([(2700.0, y, 55.0), (2850.0, y - 10.0 + f * 6.0, 45.0), (2980.0, y - 20.0 + f * 10.0, 25.0)], [42.0, 36.0, 28.0], na=12, flat=0.8, hol=False)
    limb([(2600.0, -460.0, 60.0), (2700.0, -370.0, 45.0), (2790.0, -330.0, 30.0)], [45.0, 38.0, 30.0], na=12, flat=0.8, hol=False)

    turn(i0, (1790.0, -665.0, 128.0), -28.0, (220.0, -380.0, -50.0), 14.0)
    for k in range(10):
        a = rnd.uniform(0, 2 * PI)
        r = rnd.uniform(60.0, 260.0)
        sz = rnd.uniform(25.0, 55.0)
        stone(m, (1900.0 + math.cos(a) * r, -800.0 + math.sin(a) * r, 0.0), (sz, sz * 0.8, sz * 0.6), e=0.5, nu=4, nv=8, col=col((0.0, 0.0, 120.0)),
              disp=lambda q, s=k: 4.0 * fbm(q[0] / 15.0, q[1] / 15.0, q[2] / 15.0, seed + s, 2))
    limb([(1150.0, 470.0, 160.0), (850.0, 640.0, 80.0), (600.0, 690.0, 30.0), (300.0, 560.0, 0.0)], [170.0, 140.0, 120.0, 100.0], na=28)
    # bracelets and armlets (gold once: the leaf long gone, a darker band)
    for (c0, c1, r) in (((2250.0, -640.0, 98.0), (2330.0, -630.0, 93.0), 128.0), ((1350.0, -520.0, 160.0), (1420.0, -550.0, 152.0), 182.0)):
        tube(m, [c0, c1], lambda t, th, r=r: (r, r), na=24, side=lambda p, T: (0.0, 0.0, 1.0), disp=lambda p, t, th: erode(p, 0.4),
             colf=lambda p, t, th: mix(body_col(p), (0.42, 0.3, 0.14, 0.6), 0.5))
    # the neck and the head, turned so its right cheek shows (-Y), the striped headcloth
    limb([(1250.0, 0.0, 150.0), (1500.0, -20.0, 180.0)], [200.0, 180.0], na=28, hol=False)

    # the head: one mass, the striped headcloth over its crown and back framing the face carved in relief on its -Y side
    # (round 2: the face had been lumps stuck on a ball): brow, almond eyes in their sockets (the upper one gold-leafed),
    # the nose's ridge, lips, chin; the face's coords a along it (+ to the brow), b across (+ up: its right side)
    hc, hr = (1760.0, 0.0, 285.0), (400.0, 300.0, 315.0)

    def face_h(a, b):
        h = 18.0 * math.exp(-((a - 118.0) / 26.0) ** 2) * smooth(190.0, 110.0, abs(b)) * (1.0 - 0.6 * math.exp(-(b / 30.0) ** 2))
        for sb in (1.0, -1.0):
            eb = sb * 88.0
            h -= 26.0 * math.exp(-(((a - 74.0) / 30.0) ** 2 + ((b - eb) / 60.0) ** 2) * 1.2)
            h += 15.0 * math.exp(-(((a - 72.0) / 13.0) ** 2 + ((b - eb) / 42.0) ** 2) * 2.0)
            h += 5.0 * math.exp(-(((a - 92.0) / 5.0) ** 2 + ((b - eb) / 50.0) ** 2))      # the lid's line
        t = clamp((135.0 - a) / 180.0)
        h += (8.0 + 62.0 * t * t) * math.exp(-(b / (16.0 + 22.0 * t)) ** 2) * smooth(-52.0, -28.0, a) * smooth(150.0, 110.0, a)
        h += 14.0 * math.exp(-(((a + 32.0) / 18.0) ** 2 + ((abs(b) - 36.0) / 16.0) ** 2))
        lip = math.exp(-(b / 80.0) ** 4)
        h += 15.0 * lip * math.exp(-((a + 88.0) / 12.0) ** 2) + 17.0 * lip * math.exp(-((a + 118.0) / 13.0) ** 2)
        h -= 9.0 * lip * math.exp(-((a + 103.0) / 4.0) ** 2)
        h += 20.0 * math.exp(-(((a + 172.0) / 30.0) ** 2 + (b / 68.0) ** 2))
        h += 10.0 * math.exp(-(((a - 10.0) / 60.0) ** 2 + ((abs(b) - 122.0) / 50.0) ** 2))
        return h

    def face_w(p):
        o = norm(sub(p, hc))
        return smooth(-0.35, -0.75, o[1])

    def head_disp(p):
        w = face_w(p)
        a, b = p[0] - hc[0], p[2] - hc[2]
        cloth = 5.0 * (1.0 if math.sin((p[0] - hc[0]) / 24.0) > 0.0 else -1.0)
        edge = 12.0 * math.exp(-((w - 0.12) / 0.07) ** 2)
        return (1.0 - w) * cloth + edge + erode(p, 0.35 * (1.0 - w))

    def head_col(p):
        w = face_w(p)
        c = body_col(p)
        if w < 0.3 and math.sin((p[0] - hc[0]) / 24.0) > 0.0:
            c = tone(mix(c, (0.38, 0.27, 0.16, 0.9), 0.4), 1.0)
        a, b = p[0] - hc[0], p[2] - hc[2]
        if w > 0.6:
            c = mix(c, (0.62, 0.48, 0.32, 0.85), 0.35)                       # the face's dressed stone, paler
            if math.exp(-(((a - 72.0) / 15.0) ** 2 + ((b - 88.0) / 44.0) ** 2) * 2.0) > 0.5 and fbm(p[0] / 9.0, p[1] / 9.0, p[2] / 9.0, seed + 31) > -0.25:
                c = (0.86, 0.62, 0.18, 0.3)                                   # the gold leaf on its eye
            if -110.0 < a < -95.0 and abs(b) < 70.0:
                c = tone(c, 0.7)
        return c
    head_from = len(m.pts)
    i0 = len(m.pts)
    stone(m, hc, hr, e=0.95, nu=48, nv=96, disp=head_disp)
    m.recolour(i0, lambda p, c0: head_col(p))
    # the face itself: a fine relief laid over the head's -Y side, its edges fading into the headcloth's frame
    ids = []
    A0, A1, B0, B1, st = -235.0, 195.0, -195.0, 195.0, 4.0
    na_, nb_ = int((A1 - A0) / st), int((B1 - B0) / st)
    for ia in range(na_ + 1):
        row = []
        for ib in range(nb_ + 1):
            a, b = A0 + ia * st, B0 + ib * st
            q = 1.0 - (a / hr[0]) ** 2 - (b / hr[2]) ** 2
            y = -hr[1] * math.sqrt(max(0.02, q))
            n_ = norm((a / hr[0] ** 2, y / hr[1] ** 2, b / hr[2] ** 2))
            win = smooth(0.0, 0.18, min(ia / na_, 1.0 - ia / na_, ib / nb_, 1.0 - ib / nb_))
            hgt = 1.5 + 1.7 * face_h(a, b) * win + 0.8 * fbm(a / 30.0, b / 30.0, 1.0, seed + 41, 2)
            pnt = add((hc[0] + a, y, hc[2] + b), mul(n_, hgt))
            cc = head_col(pnt) if win > 0.5 else body_col(pnt)
            # (the relief read flat in the sun: its hollows darkened, its high places sun-bleached, so the face reads)
            hn = 1.7 * face_h(a, b) * win
            cc = tone(cc, clamp(0.62 + 0.016 * (hn + 12.0), 0.45, 1.15))
            if hn < -12.0:
                cc = mix(cc, (0.12, 0.09, 0.06, 0.8), smooth(-12.0, -22.0, hn))
            row.append(m.pt(pnt, cc))
        ids.append(row)
    m.grid(ids, lambda c: (0.0, -1.0, 0.0), wrap=False)
    # (round 2) the head rolled so the face turns up out of the water toward the sky and the shore, not into the sea
    turn(head_from, hc, 0.0, (0.0, 0.0, 30.0), -38.0)
    # the lappets of the headcloth falling on the shoulders, the queue down the back
    for s in (-1, 1):
        limb([(1600.0, s * 210.0, 270.0), (1450.0, s * 290.0, 235.0), (1300.0, s * 330.0, 210.0)], [125.0, 112.0, 96.0], na=16, flat=0.45, hol=False,
             extra=lambda p, t, th: 4.0 * (1.0 if math.sin(p[0] / 22.0) > 0.0 else -1.0))
    limb([(1500.0, 130.0, 440.0), (1350.0, 70.0, 400.0), (1200.0, 30.0, 360.0)], [74.0, 58.0, 42.0], na=14, hol=False)
    # coral heads grown in the back's hollows
    for i in range(90):
        x = rnd.uniform(-1600.0, 1350.0)
        y = rnd.uniform(-330.0, 330.0)
        if fbm(x / 260.0, y / 260.0, 3.0, seed + 7) < 0.18:
            continue
        r = rnd.uniform(40.0, 110.0)
        k = rnd.random()
        cc = (0.52, 0.24, 0.13, 0.7) if k < 0.4 else (0.46, 0.3, 0.36, 0.7) if k < 0.6 else (0.34, 0.2, 0.32, 0.7) if k < 0.8 else (0.62, 0.58, 0.48, 0.7)
        i0 = len(m.pts)
        stone(m, (x, y, 286.0 + rnd.uniform(-30.0, 10.0)), (r, r * rnd.uniform(0.6, 0.95), r * 0.38), (norm((math.cos(i), math.sin(i), 0.0)), norm((-math.sin(i), math.cos(i), 0.0)), (0.0, 0.0, 1.0)), e=0.95, nu=6, nv=14,
              disp=lambda p, s=i, r=r: 0.3 * r * fbm(p[0] / 7.0, p[1] / 7.0, p[2] / 7.0, seed + s, 2))
        m.recolour(i0, lambda p, c0, cc=cc: tone(cc, 0.85 + 0.3 * (0.5 + 0.5 * fbm(p[0] / 8.0, p[1] / 8.0, p[2] / 8.0, seed + 9))))
    return m


MESHES["SM_OceanLandColossus_A"] = colossus


# ================================================================================================ the Pound's chains

def bollard(seed=281):
    """(kit) A cast bronze mooring bollard 4 m tall: a flared foot, the waisted barrel with its cast rings, a broad
    mushroom head, the eye cast through near its top on +X. Origin at its foot."""
    m = Mesh()
    prof = [(0.0, 0.0), (0.0, 72.0), (14.0, 70.0), (22.0, 60.0), (40.0, 56.0), (44.0, 60.0), (52.0, 60.0), (56.0, 55.0), (160.0, 50.0), (166.0, 55.0),
            (176.0, 55.0), (182.0, 50.0), (280.0, 47.0), (300.0, 52.0), (318.0, 66.0), (340.0, 78.0), (362.0, 80.0), (372.0, 74.0), (380.0, 56.0), (384.0, 0.0)]
    lathe(m, (0.0, 0.0, 0.0), (0, 0, 1), prof, 40, disp=lambda p, h, r, a: 1.2 * fbm(p[0] / 30.0, p[1] / 30.0, p[2] / 30.0, seed, 2))
    # the eye: a thick ring standing out of its side
    path = [(52.0 + 30.0 * math.cos(2 * PI * k / 24.0) * 0.0 + 30.0 + 26.0 * math.cos(2 * PI * k / 24.0), 0.0, 300.0 + 26.0 * math.sin(2 * PI * k / 24.0)) for k in range(25)]
    tube(m, path, lambda t, th: (11.0, 11.0), na=12, side=lambda p, T: (0.0, 1.0, 0.0), caps=False)
    return m


def plinth(seed=283):
    """A bollard's stepped plinth of dressed limestone 2.4 m square, its top at z 90, a footing to -60."""
    rnd = random.Random(seed)
    m = Mesh()
    for (half, z0, z1) in ((120.0, -60.0, 45.0), (92.0, 45.0, 90.0)):
        n = 3 if half > 100 else 2
        for i in range(n):
            for j in range(n):
                w = 2 * half / n
                c = tone(mix(LIME, LIME_PALE, rnd.random()), 0.85 + 0.2 * rnd.random())
                c = mix(c, (0.3, 0.33, 0.24, 0.8), 0.35 * smooth(20.0, -20.0, z0))
                if rnd.random() < 0.3:
                    c = mix(c, LICHEN_O, 0.3)
                stone(m, (-half + w * (i + 0.5), -half + w * (j + 0.5), (z0 + z1) * 0.5), (w * 0.5 - 1.2, w * 0.5 - 1.2, (z1 - z0) * 0.5 - 0.8), e=0.16, col=c,
                      disp=lambda p, s=i * 7 + j: 1.4 * fbm(p[0] / 22.0, p[1] / 22.0, p[2] / 22.0, seed + s, 2))
    return m


def link(seed=287, broken=False):
    """(kit) A stud-link of a great chain 100 cm long, 60 wide, its bar 14 cm thick, the stud across its middle; along X
    in the XY plane. Broken: one side snapped through, the ends ragged."""
    m = Mesh()
    pts = []
    n = 40
    for k in range(n + 1):
        a = 2 * PI * k / n
        x = math.cos(a) * 36.0 + (14.0 if math.cos(a) > 0 else -14.0)
        y = math.sin(a) * 23.0
        pts.append((x, y, 0.0))
    if broken:
        pts = pts[3:n - 2]
    tube(m, pts, lambda t, th: (7.5, 7.5), na=12, side=lambda p, T: (0.0, 0.0, 1.0), caps=broken,
         disp=lambda p, t, th: 0.6 * fbm(p[0] / 8.0, p[1] / 8.0, p[2] / 8.0, seed, 2))
    if not broken:
        tube(m, [(0.0, -20.0, 0.0), (0.0, 20.0, 0.0)], lambda t, th: (5.0, 5.0), na=10, side=lambda p, T: (0.0, 0.0, 1.0))
    return m


MESHES["SM_OceanLandBollard_A"] = bollard
MESHES["SM_OceanLandPlinth_A"] = plinth
MESHES["SM_OceanLandLink_A"] = link
MESHES["SM_OceanLandLink_B"] = lambda: link(broken=True)


# ================================================================================================ round 2

def rib_pointed(seed=141):
    """(round 2) A chapel rib: a whale's rib set so a pair meet in a point, rising steep from its foot at the origin and
    leaning in toward +X to its tip at (255, 0, 630)."""
    m = Mesh()
    path = spline([(0.0, 0.0, -30.0), (10.0, 0.0, 150.0), (40.0, 0.0, 300.0), (95.0, 0.0, 430.0), (165.0, 0.0, 540.0), (255.0, 0.0, 630.0)], 64)
    tube(m, path, lambda t, th: (lerp(21.0, 9.0, t) * (1.0 + 0.4 * smooth(0.05, 0.0, t)), lerp(12.0, 6.0, t)), na=12, side=lambda p, T: (0.0, 1.0, 0.0),
         disp=lambda p, t, th: bone_disp(p, seed, 0.7), colf=lambda p, t, th: bone_colour(p, seed, -30.0))
    return m


def ash_stain(seed=293):
    """(round 2) A ragged stain of kelp ash and charcoal 4 m across lying on the ground (z 0 to 3), darkest at its middle."""
    m = Mesh()
    na, nr = 48, 8
    rows = []
    for i in range(nr + 1):
        f = i / nr
        row = []
        for j in range(na):
            a = 2 * PI * j / na
            edge = 200.0 * (1.0 + 0.35 * fbm(math.cos(a) * 1.8, math.sin(a) * 1.8, 0.0, seed))
            r = edge * f
            x, y = math.cos(a) * r, math.sin(a) * r
            k = 0.5 + 0.5 * fbm(x / 40.0, y / 40.0, 1.0, seed + 1)
            c = mix((0.03, 0.028, 0.026, 0.95), (0.2, 0.19, 0.18, 0.95), clamp(f * 0.8 + 0.4 * k - 0.2))
            if fbm(x / 12.0, y / 12.0, 2.0, seed + 2) > 0.45:
                c = (0.5, 0.5, 0.49, 0.9)                                  # soda ash flecks
            row.append(m.pt((x, y, 2.5 * (1.0 - f) + 0.6), c))
        rows.append(row)
    m.grid(rows, lambda c: (0.0, 0.0, 1.0))
    m.fan(rows[0], (0.0, 0.0, 3.2), (0.0, 0.0, 1.0), (0.03, 0.028, 0.026, 0.95))
    return m


def carapace(seed=297):
    """(round 2) A great sea turtle's shell left on the sand, 1.6 m long: its domed back in scutes, bleached and cracked,
    half sunk (origin on the sand under its middle, its long axis X)."""
    m = Mesh()
    cs = {}

    def scute(p):
        # a hex grid of plates over the back; returns (cell id, distance to the nearest groove)
        q = (p[0] / 34.0, p[1] / 30.0)
        best, second, cid = 9.0, 9.0, (0, 0)
        for gx in range(int(math.floor(q[0])) - 1, int(math.floor(q[0])) + 2):
            for gy in range(int(math.floor(q[1])) - 1, int(math.floor(q[1])) + 2):
                cx = gx + 0.5 * (gy % 2) + 0.25 * (h01(gx, gy, seed) - 0.5)
                cy = gy + 0.25 * (h01(gy, gx, seed + 1) - 0.5)
                d = math.hypot(q[0] - cx, q[1] - cy)
                if d < best:
                    second, best, cid = best, d, (gx, gy)
                elif d < second:
                    second = d
        return cid, second - best

    def disp(p):
        if p[2] < 0.0:
            return 0.0
        cid, g = scute(p)
        ridge = 4.0 * math.exp(-(p[1] / 10.0) ** 2) * smooth(0.0, 20.0, p[2])
        return -5.0 * smooth(0.14, 0.0, g) + ridge + 1.0 * fbm(p[0] / 15.0, p[1] / 15.0, p[2] / 15.0, seed, 2)
    i0 = len(m.pts)
    stone(m, (0.0, 0.0, 0.0), (82.0, 64.0, 30.0), e=0.8, nu=40, nv=96, disp=disp)

    def col(p):
        cid, g = scute(p)
        c = mix((0.3, 0.24, 0.16, 0.6), (0.6, 0.52, 0.4, 0.7), h01(cid[0], cid[1], seed + 5) * 0.75 + 0.25 * smooth(-10.0, 30.0, p[2]))
        if g < 0.08:
            c = tone(c, 0.4)
        return mix(c, (0.46, 0.4, 0.3, 0.9), smooth(4.0, -6.0, p[2]))
    m.recolour(i0, lambda p, c0: col(p))
    return m


MESHES["SM_OceanLandRib_B"] = rib_pointed
MESHES["SM_OceanLandAshStain_A"] = ash_stain
MESHES["SM_OceanLandCarapace_A"] = carapace


def to_srgb(c):
    c = clamp(c)
    return c * 12.92 if c <= 0.0031308 else 1.055 * c ** (1 / 2.4) - 0.055


def write_ply(m, path):
    """A preview for Blender: Y mirrored (Blender is right-handed: the engine's winding reads front-facing there)."""
    with open(path, "wb") as f:
        f.write(("ply\nformat binary_little_endian 1.0\nelement vertex %d\nproperty float x\nproperty float y\nproperty float z\n"
                 "property uchar red\nproperty uchar green\nproperty uchar blue\nelement face %d\nproperty list uchar int vertex_indices\nend_header\n"
                 % (len(m.pts), len(m.tris))).encode())
        import struct
        buf = bytearray()
        for p, c in zip(m.pts, m.cols):
            buf += struct.pack("<fffBBB", p[0] / 100.0, -p[1] / 100.0, p[2] / 100.0, int(to_srgb(c[0]) * 255), int(to_srgb(c[1]) * 255), int(to_srgb(c[2]) * 255))
        for t in m.tris:
            buf += struct.pack("<Biii", 3, t[0], t[1], t[2])
        f.write(buf)


def save_ue(m, name, nanite=True, collide=True):
    lib = unreal.GeometryScript_MeshEdits
    dm = unreal.DynamicMesh()
    lib.add_vertices_to_mesh(dm, unreal.GeometryScript_List.convert_array_to_vector_list([unreal.Vector(*p) for p in m.pts]))
    lib.add_triangles_to_mesh(dm, unreal.GeometryScript_List.convert_array_to_triangle_list([unreal.IntVector(*t) for t in m.tris]), 0)
    lst = unreal.GeometryScript_List.convert_array_to_color_list([unreal.LinearColor(*c) for c in m.cols])
    unreal.GeometryScript_VertexColors.set_mesh_per_vertex_colors(dm, lst)
    path = "/Game/Art/Gen/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    o = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
    o.set_editor_property("enable_recompute_normals", True)
    o.set_editor_property("enable_recompute_tangents", True)
    o.set_editor_property("enable_collision", collide)
    if collide:
        o.set_editor_property("collision_mode", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    if nanite:
        o.set_editor_property("enable_nanite", True)
    sm, outcome = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm, path, o)
    if sm:
        unreal.EditorAssetLibrary.save_loaded_asset(sm)
    unreal.log(f"[Wildreach] ocean land mesh {name}: {outcome} ({len(m.tris)} tris, {len(m.pts)} points)")


def build_all(names, out_dir=None):
    import time
    for name in names:
        fn = MESHES[name]
        t0 = time.time()
        try:
            m = fn()
        except Exception as e:
            import traceback
            msg = f"[Wildreach] ocean land mesh {name} failed: {e}\n{traceback.format_exc()}"
            if UE:
                unreal.log_error(msg)
            else:
                print(msg)
            continue
        if out_dir:
            write_ply(m, os.path.join(out_dir, name + ".ply"))
            print(f"{name}: {len(m.pts)} points, {len(m.tris)} tris, {time.time() - t0:.1f} s")
        else:
            save_ue(m, name)


def wanted():
    keys = list(MESHES.keys())
    if not ONLY:
        return keys
    return [k for k in keys if any(o.lower() in k.lower() for o in ONLY)]


if __name__ == "__main__" and not UE and "--ply" in sys.argv:
    i = sys.argv.index("--ply")
    out = sys.argv[i + 1]
    names = sys.argv[i + 2].split(",") if len(sys.argv) > i + 2 else []
    os.makedirs(out, exist_ok=True)
    sel = [k for k in MESHES if not names or any(n.lower() in k.lower() for n in names)]
    build_all(sel, out)
elif UE:
    build_all(wanted())
