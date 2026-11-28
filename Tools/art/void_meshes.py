"""Generated meshes for the Corrupted wasteland's places on the round island (slice 9 look pass: the places were built
of engine cubes, cylinders and cones, and read as primitive). Safe to re-run: each asset is made again in /Game/Art/Gen
(our own geometry, no pack's). Uses make_meshes.py's helpers (Raw, tube, ellipsoid, prism, voxel, boolean, save...),
imported without making any of its meshes.
Run: UnrealEditor-Cmd Wildreach.uproject -run=pythonscript -script="<full path>/Tools/art/void_meshes.py"
     WR_VOID=horn,wall (comma list) makes only those; WR_OBJ / WR_OBJ_ONLY as make_meshes.py (OBJs to look over first).

Every mesh is at its real size (cm), origin at its foot on the ground unless said, its front +X. Stone is drawn in
M_Rock (its "Tint"), wood and cloth in M_BuildTinted (kit custom data), glass in M_Obsidian, where they're used
(WRLandSites.cpp, WRVoidBosses.cpp, WRVoidUnmade.cpp). The Choir's masonry is coursed in the geometry itself (each
course a shallow V-groove, every fourth a deeper chant-groove band): their towers read as built stone at any size.

  SM_VoidHorn_A       a Choir horn-tower 22 m tall, 10.4 m across at its foot narrowing to 7.6 m, a flared mouth; hollow
                      (walls 0.8 m), a square doorway 2.6 x 4.2 m at -X (the Black Beacon, the Null Gate's horns).
  SM_VoidHorn_B       the same broken off at 11-14 m, the top ragged course by course (the Nullwing roost, horn stubs).
  SM_VoidHornFlare_A  a horn's flared end 13 m tall, 7.2 m across at its foot opening to 10.4 m (the Hollow Fort).
  SM_VoidThroat_A     the Throat: 78 m of tapering horn (22 m across at its foot to 7.6 m), the last 12 m bending 9 m
                      toward +X as a widening mouth; hollow (its stair and gallery are the place's), a doorway at -X.
  SM_VoidColumn_A     a fluted column 11 m tall, 3.8 m across, a base and a capital, its top a hollow mouth.
  SM_VoidWall_A/B/C   a dolomite wall 4 m long (X, centred), 0.9 m thick, 3 m high, 0.4 m into the ground: A whole with a
                      coping course, B its top broken back unevenly, C a ruin with fallen blocks at its foot. Coursed
                      (50 cm) with staggered joints; drawn end to end along a wall, scaled to its length and height.
  SM_VoidCairn_A/B    a point-down cairn 1.5 m tall: a footing slab, the broad stone balanced on its point, two flat stones.
  SM_VoidCairnFoot_A  the footing and the point-down stone alone; SM_VoidCairnCap_A the two flat stones (origin under
                      them, 0.95 m up on the foot): the floating cairns' tops risen off them.
  SM_VoidSeated_A/B   one of the Choir's dead, seated (on a seat 0.42 m high, not part of it), shrouded, hood forward,
                      hands open in the lap; B drawn forward toward a tear. Faces +X.
  SM_GlassPlates_A/B/C  a 24 m patch of fused glass: plates 1-4 m across, cracked apart a few cm, edges rounded as the
                      heat left them, some heaved up (the Glass Sea).
  SM_VoidPortal_A     a cave's way down as the Choir marked it: two jamb stones and a lintel over a 5.6 x 5.2 m opening
                      (the passage along X), chant-grooves cut in the lintel.
  SM_VoidColossus_A   the Hollow Colossus, 45 m: a stepped plinth, the robe in deep folds, a hollow chest open at the
                      front in a tall arch, the stair cut up through the robe to it, arms hanging open, the head thrown
                      back mid-note, the hair down her back. Faces +X.
  SM_VoidFemur_A      the Broken Knee: a giant's thigh bone lying along X, 52 m, its two knuckles at -X, the shaft
                      sheared flat at x = +12.4 m. Origin on its axis (the place sinks it).
  SM_VoidPier_A       a viaduct pier 4.2 x 5.6 m with cutwaters (+-Y), battered, 34 m deep below its top (origin, z 0).
  SM_VoidSpan_A       one span between pier centres (x +-11 m): a round arch 17.8 m across, spandrels, the deck (its top
                      z 0, 5.2 m wide) and parapets.
  SM_VoidSpanStub_A   a span broken off 4-6 m from its pier (the pier's centre at x 0, the stub along -X).
  SM_VoidCrystalBar_A one of the Ash-cast cage's bars: a hexagonal crystal 11 m tall, 0.9 m across, a carved band.
  SM_VoidCantor_A     the Ash-cast Cantor, 6.5 m: tall, long-armed (to the knees), head back, mouth open. Faces +X.
  SM_VoidWatcher_A    a robed statue 3.4 m tall reaching forward (+X) with its left arm (+Y side) at shoulder height.
  SM_VoidHullBow_A, SM_VoidHullStern_A  make_meshes' longboat (19 m) broken in two near its middle, a ragged break.
"""
import math
import os
import random
import sys

import unreal

_ART = os.path.dirname(os.path.abspath(__file__)) if "__file__" in globals() else r"C:\Dev\Wildreach\Tools\art"
if not os.path.isdir(_ART):
    _ART = r"C:\Dev\Wildreach\Tools\art"
ONLY = [n.strip() for n in os.environ.get("WR_VOID", "").split(",") if n.strip()]
# make_meshes.py makes every mesh it has when imported unless WR_MESHES names some: name none of them.
_keep = os.environ.get("WR_MESHES")
os.environ["WR_MESHES"] = "-void-"
sys.path.insert(0, _ART)
sys.dont_write_bytecode = True   # (no __pycache__ beside the tools)
import make_meshes as mm  # noqa: E402
if _keep is None:
    del os.environ["WR_MESHES"]
else:
    os.environ["WR_MESHES"] = _keep

Raw, tube, ellipsoid, prism, voxel, boolean, append, save = mm.Raw, mm.tube, mm.ellipsoid, mm.prism, mm.voxel, mm.boolean, mm.append, mm.save
fbm, smooth, spline, noise, GS, XF, opts, xf = mm.fbm, mm.smooth, mm.spline, mm.noise, mm.GS, mm.XF, mm.opts, mm.xf
v_add, v_sub, v_mul, v_dot, v_cross, v_norm = mm.v_add, mm.v_sub, mm.v_mul, mm.v_dot, mm.v_cross, mm.v_norm
SUB = unreal.GeometryScriptBooleanOperation.SUBTRACT
PI = math.pi


def want(key):
    return not ONLY or key in ONLY


def h01(*a):
    """A hash of whole numbers to 0..1 (stable between runs)."""
    n = 0x9E3779B1
    for v in a:
        n = ((n ^ (int(v) & 0xFFFFFFFF)) * 0x85EBCA6B) & 0xFFFFFFFF
        n ^= n >> 13
    n = (n * 0xC2B2AE35) & 0xFFFFFFFF
    n ^= n >> 16
    return (n & 0xFFFF) / 65535.0


def run(key, fn, *args):
    if want(key):
        try:
            fn(*args)
        except Exception as e:
            import traceback
            unreal.log_error(f"[Wildreach] void mesh {args[0] if args else key} failed: {e}\n{traceback.format_exc()}")


# ================================================================================================ masonry

def course_relief(z, c, groove=2.5, band_every=4, band=6.0, seed=0, theta=0.0, wobble=1.2):
    """How far (cm, negative = in) a coursed face sits at height z: a V-groove at every course line (c cm courses), every
    band_every'th course a chant-groove band set in, each course its own slight wobble round (theta)."""
    k = math.floor(z / c)
    f = z / c - k
    d = 0.0
    e = min(f, 1.0 - f) * c                       # cm to the nearest course line
    if e < 4.5:
        d -= groove * (1.0 - e / 4.5)
    if band_every and k % band_every == band_every - 1:
        d -= band * smooth(0.0, 6.0, f * c) * smooth(0.0, 6.0, (1.0 - f) * c)
    d += wobble * fbm(theta * 1.7 + k * 3.1, k * 0.37, 0.0, seed + 5)
    return d


def course_rows(z0, z1, c, extra=()):
    """Row heights from z0 to z1 that land on every course line (and either side of it) and on the given extras."""
    zs = {z0, z1}
    k = math.ceil(z0 / c)
    while k * c < z1:
        for dz in (-4.5, 0.0, 4.5, c * 0.5):
            z = k * c + dz
            if z0 < z < z1:
                zs.add(z)
        k += 1
    for z in extra:
        if z0 < z < z1:
            zs.add(z)
    return sorted(zs)


def tower(name, H, prof, wall, c, seed, door=None, broken=None, skirt=60.0, segs=96, floor=True, path=None, chant=4):
    """A hollow Choir tower round Z, its foot at z 0 (a skirt runs on below). prof(t) = its outer radius at t = z / H
    (path(t) -> (centre offset x, tilt degrees toward +X) for a bend); wall(t) = its thickness; c = its courses (cm).
    door = (width, height): a square doorway at -X through the wall. broken = (lo, hi): the top broken off course by
    course between those fractions of H, ragged."""
    rnd = random.Random(seed)
    raw = Raw()
    # the columns round: evenly, plus the doorway's edges
    angs = [2 * PI * j / segs for j in range(segs)]
    da = None
    if door:
        da = door[0] * 0.5 / prof(0.0)
        angs = [a for a in angs if abs(a - PI) > da * 1.08] + [PI - da, PI + da]
        angs.sort()
    n = len(angs)
    # the broken top: a ragged line by course (whole courses lost in runs), its height per column
    if broken:
        tops = []
        lo, hi = broken
        for j, a in enumerate(angs):
            # by stones about 1.1 m long (three columns): each one there or lost whole
            b = j // 3
            ab = angs[min(len(angs) - 1, b * 3)]
            u = 0.5 + 0.5 * fbm(math.cos(ab) * 1.3, math.sin(ab) * 1.3, 0.0, seed + 11)
            zt = (lo + (hi - lo) * (0.75 * u + 0.25 * h01(b, seed, 7))) * H
            tops.append(max(c * 2, math.floor(zt / c) * c))
    else:
        tops = [H] * n
    top_max = max(tops)
    rows = course_rows(-skirt, top_max, c, [door[1]] if door else [])

    def centre(z):
        if path is None:
            return (0.0, 0.0, z), (1.0, 0.0, 0.0), 0.0
        off, tilt = path(min(1.0, max(0.0, z / H)))
        t = math.radians(tilt)
        return (off, 0.0, z), (math.cos(t), 0.0, -math.sin(t)), t

    def at(a, z, inner):
        t = min(1.0, max(0.0, z / H))
        ctr, u, _ = centre(z)
        r = prof(t)
        if inner:
            r -= wall(t)
            r += 1.5 * fbm(a * 2.0, z / 300.0, 0.0, seed + 3)
        else:
            r += course_relief(z, c, seed=seed, theta=a * r / 100.0)
            r += 3.0 * fbm(math.cos(a) * r / 260.0, math.sin(a) * r / 260.0, z / 260.0, seed + 1)
            # each stone of the course a little proud or sunk (stones ~1.1 m long, the courses' joints staggered)
            k = math.floor(z / c)
            nb = max(8, round(2 * PI * r / 110.0))
            r += 1.3 * (h01(k, math.floor(a / (2 * PI) * nb + 0.5 * (k % 2)), seed) - 0.5) * 2.0
        x, y = math.cos(a) * r, math.sin(a) * r
        return (ctr[0] + u[0] * x, y, ctr[2] + u[2] * x)

    def in_door(a, z):
        return door is not None and abs(a - PI) < da * 1.001 and -1.0 < z < door[1] - 0.5

    outer, inner = [], []
    for j, a in enumerate(angs):
        col_o, col_i = [], []
        for z in rows:
            zz = min(z, tops[j])
            col_o.append(raw.pt(at(a, zz, False)))
            col_i.append(raw.pt(at(a, zz, True)))
        outer.append(col_o)
        inner.append(col_i)
    nr = len(rows)
    # faces: outer (out), inner (in), skipping the doorway
    for j in range(n):
        j2 = (j + 1) % n
        am = (angs[j] + (angs[j2] if j2 else angs[j2] + 2 * PI)) * 0.5
        for i in range(nr - 1):
            zm = (rows[i] + rows[i + 1]) * 0.5
            if in_door(am, zm):
                continue
            for cols, sgn in ((outer, 1.0), (inner, -1.0)):
                a_, b_, c_, d_ = cols[j][i], cols[j2][i], cols[j2][i + 1], cols[j][i + 1]
                o = (math.cos(am) * sgn, math.sin(am) * sgn, 0.0)
                raw.face(a_, b_, c_, o)
                raw.face(a_, c_, d_, o)
    # the crown: from the outer top round to the inner (its own points: a sharp edge)
    ring_o = [raw.pt(raw.pts[outer[j][-1]]) for j in range(n)]
    ring_i = [raw.pt(raw.pts[inner[j][-1]]) for j in range(n)]
    for j in range(n):
        j2 = (j + 1) % n
        raw.face(ring_o[j], ring_o[j2], ring_i[j2], (0.0, 0.0, 1.0))
        raw.face(ring_o[j], ring_i[j2], ring_i[j], (0.0, 0.0, 1.0))
    # the doorway: its jambs, its lintel's underside, its threshold
    if door:
        jl = angs.index(PI - da)
        jr = angs.index(PI + da)
        idx = [i for i, z in enumerate(rows) if -0.5 <= z <= door[1] + 0.5]
        for jj, side in ((jl, 1.0), (jr, -1.0)):
            col = [(raw.pt(raw.pts[outer[jj][i]]), raw.pt(raw.pts[inner[jj][i]])) for i in idx]
            a = angs[jj]
            hint = (-math.sin(a) * side, math.cos(a) * side, 0.0)
            for k in range(len(col) - 1):
                raw.face(col[k][0], col[k + 1][0], col[k + 1][1], hint)
                raw.face(col[k][0], col[k + 1][1], col[k][1], hint)
        ih = rows.index(door[1]) if door[1] in rows else idx[-1]
        i0 = rows.index(0.0) if 0.0 in rows else idx[0]
        for ii, hint in ((ih, (0.0, 0.0, -1.0)), (i0, (0.0, 0.0, 1.0))):
            lo_o, lo_i = raw.pt(raw.pts[outer[jl][ii]]), raw.pt(raw.pts[inner[jl][ii]])
            hi_o, hi_i = raw.pt(raw.pts[outer[jr][ii]]), raw.pt(raw.pts[inner[jr][ii]])
            raw.face(lo_o, hi_o, hi_i, hint)
            raw.face(lo_o, hi_i, lo_i, hint)
    # a floor inside at the ground (packed earth and the Choir's flags)
    if floor:
        r_in = prof(0.0) - wall(0.0) + 10.0
        ring = [raw.pt((math.cos(a) * r_in, math.sin(a) * r_in, 2.0)) for a in angs]
        raw.fan(ring, (0.0, 0.0, 2.0), (0.0, 0.0, 1.0))
    return raw


def horn_whole(name, seed):
    H = 2200.0
    prof = lambda t: 520.0 + (380.0 - 520.0) * t ** 0.8 + 34.0 * smooth(0.955, 0.975, t)
    raw = tower(name, H, prof, lambda t: 80.0 - 20.0 * t, 60.0, seed, door=(260.0, 420.0))
    save(raw.mesh(), name, True)


def horn_broken(name, seed):
    H = 2200.0
    prof = lambda t: 520.0 + (380.0 - 520.0) * t ** 0.8
    raw = tower(name, H, prof, lambda t: 80.0 - 20.0 * t, 60.0, seed, door=(260.0, 420.0), broken=(0.5, 0.66))
    save(raw.mesh(), name, True)


def horn_flare(name, seed):
    H = 1300.0
    prof = lambda t: 360.0 + 160.0 * t ** 2.2 + 30.0 * smooth(0.93, 0.97, t)
    raw = tower(name, H, prof, lambda t: 70.0, 55.0, seed, floor=False)
    save(raw.mesh(), name, True)


def throat(name, seed):
    """The Throat: 78 m straight, then 12 m bending toward +X (9 m over at the top, tilting 30 degrees), the mouth
    widening from 3.8 to 5.2 m. Its courses 1.2 m (it is that big)."""
    H = 9000.0
    S = 7800.0 / H

    def prof(t):
        if t <= S:
            return 1100.0 + (380.0 - 1100.0) * (t / S) ** 0.8
        u = (t - S) / (1.0 - S)
        return 380.0 + 140.0 * u ** 1.5 + 40.0 * smooth(0.9, 0.96, u)

    def path(t):
        if t <= S:
            return 0.0, 0.0
        u = (t - S) / (1.0 - S)
        return 900.0 * u * u, 30.0 * u
    raw = tower(name, H, prof, lambda t: max(40.0, 0.09 * prof(t)), 120.0, seed, door=(260.0, 420.0), path=path, segs=88, skirt=120.0)
    save(raw.mesh(), name, True)


def column(name, seed):
    """A fluted column: a two-step base, eight shallow flutes up its drums (a joint every 0.9 m), a capital, the top a
    hollow mouth (it moans in the wind)."""
    raw = Raw()
    H, R = 1100.0, 190.0
    segs = 64
    rows = course_rows(-40.0, H, 90.0, [60.0, H - 70.0])

    def r_at(a, z):
        r = R
        if z < 60.0:
            r = R * 1.32 if z < 28.0 else R * 1.18
        elif z > H - 70.0:
            r = R * (1.04 + 0.12 * smooth(H - 70.0, H - 20.0, z))
        else:
            r -= 9.0 * max(0.0, math.cos(8 * a)) ** 0.5
            r += course_relief(z, 90.0, groove=2.0, band_every=0, seed=seed, theta=a, wobble=0.8)
        return r + 2.0 * fbm(math.cos(a) * 2, math.sin(a) * 2, z / 200.0, seed)
    cols = [[raw.pt((math.cos(a) * r_at(a, z), math.sin(a) * r_at(a, z), z)) for z in rows] for a in [2 * PI * j / segs for j in range(segs)]]
    rings = [[cols[j][i] for j in range(segs)] for i in range(len(rows))]
    raw.grid(rings, lambda p: (p[0], p[1], 0.0))
    top = [raw.pt(raw.pts[i]) for i in rings[-1]]
    mouth = [raw.pt((math.cos(2 * PI * j / segs) * R * 0.55, math.sin(2 * PI * j / segs) * R * 0.55, H)) for j in range(segs)]
    raw.grid([top, mouth], lambda p: (0.0, 0.0, 1.0))
    deep = [raw.pt((math.cos(2 * PI * j / segs) * R * 0.52, math.sin(2 * PI * j / segs) * R * 0.52, H - 160.0)) for j in range(segs)]
    raw.grid([mouth, deep], lambda p: (-p[0], -p[1], 0.0))
    raw.fan(deep, (0.0, 0.0, H - 160.0), (0.0, 0.0, 1.0))
    save(raw.mesh(), name, True)


def wall_seg(name, seed, kind):
    """One 4 m length of Choir wall (X -200..200), 0.9 m thick, 3 m high, 0.4 m into the ground, laid stone by stone:
    50 cm courses of dressed blocks 60-115 cm long (each through the wall, its edges worn round, a little off true),
    the joints staggered course to course. Cut square at x +-200 so lengths join end to end. kind 'whole' (a coping
    course on top), 'broken' (its top lost unevenly, stone by stone), 'ruin' (lower, blocks fallen at its foot)."""
    rnd = random.Random(seed)
    raw = Raw()
    L, T, c = 400.0, 90.0, 50.0
    if kind == "whole":
        top = lambda x: 300.0
    elif kind == "broken":
        top = lambda x: 300.0 * (0.62 + 0.3 * (0.5 + 0.5 * fbm(x / 170.0, 0.0, 0.0, seed)))
    else:
        top = lambda x: 300.0 * (0.25 + 0.42 * (0.5 + 0.5 * fbm(x / 150.0, 0.0, 0.0, seed)))
    k = -1
    while k * c < 300.0:
        z0 = k * c
        x = -L / 2 - rnd.uniform(0.0, 90.0)
        while x < L / 2:
            ln = rnd.uniform(60.0, 115.0)
            xa, xb = max(x, -L / 2), min(x + ln, L / 2)
            x += ln
            if xb - xa < 18.0:
                continue
            xm = (xa + xb) / 2
            if k >= 0 and z0 + c * 0.5 > top(xm):
                continue        # lost (or never laid)
            if k >= 0 and kind != "whole" and z0 + c * 1.5 > top(xm) and rnd.random() < 0.35:
                continue        # the top course gap-toothed
            wide = 8.0 if k < 0 else 0.0
            sy = rnd.uniform(-2.0, 2.0)
            ax = yaw_axes(rnd.uniform(-1.2, 1.2), rnd.uniform(-1.0, 1.0), rnd.uniform(-1.0, 1.0))
            stone(raw, (xm, sy, z0 + c / 2), ((xb - xa) / 2 + 1.0, T / 2 + wide + rnd.uniform(-1.5, 1.5), c / 2 + 1.0), ax, e=0.16, nu=8, nv=16,
                  disp=rough(seed + k * 31 + int(xm), 1.1, 22.0))
        k += 1
    if kind == "whole":
        x = -L / 2
        while x < L / 2:
            ln = min(rnd.uniform(80.0, 125.0), L / 2 - x)
            stone(raw, (x + ln / 2, 0.0, 300.0 + 8.0), (ln / 2 + 1.0, T / 2 + 9.0, 9.0), yaw_axes(rnd.uniform(-0.8, 0.8)), e=0.2, nu=6, nv=16,
                  disp=rough(seed + int(x), 0.8, 20.0))
            x += ln
    if kind == "ruin":
        for j in range(8):
            side = 1.0 if j % 2 else -1.0
            sx, sz = rnd.uniform(30, 55), rnd.uniform(20, 26)
            stone(raw, (rnd.uniform(-180, 180), side * rnd.uniform(75, 170), sz * 0.5), (sx, rnd.uniform(28, 45), sz),
                  yaw_axes(rnd.uniform(0, 360), rnd.uniform(-20, 20), rnd.uniform(-25, 25)), e=0.2, nu=6, nv=12, disp=rough(seed + 70 + j, 1.5, 20.0))
    save(raw.mesh(), name, True)


# ================================================================================================ stones and figures

def stone(raw, c, half, axes=None, e=0.3, nu=10, nv=18, disp=None):
    """A rounded block (a superellipsoid: e small = boxy, 1 = an ellipsoid) at c, half sizes half along axes."""
    ax = axes or ((1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0))
    sgnpow = lambda v, p: math.copysign(abs(v) ** p, v)
    rings = []
    for i in range(1, nu):
        lat = -PI / 2 + PI * i / nu
        ring = []
        for j in range(nv):
            lon = 2 * PI * j / nv
            l3 = (half[0] * sgnpow(math.cos(lat), e) * sgnpow(math.cos(lon), e), half[1] * sgnpow(math.cos(lat), e) * sgnpow(math.sin(lon), e), half[2] * sgnpow(math.sin(lat), e))
            off = v_add(v_add(v_mul(ax[0], l3[0]), v_mul(ax[1], l3[1])), v_mul(ax[2], l3[2]))
            p = v_add(c, off)
            if disp:
                p = v_add(p, v_mul(v_norm(off), disp(p)))
            ring.append(raw.pt(p))
        rings.append(ring)
    raw.grid(rings, lambda q: v_sub(q, c))
    raw.fan(rings[0], v_sub(c, v_mul(ax[2], half[2])), v_mul(ax[2], -1.0))
    raw.fan(rings[-1], v_add(c, v_mul(ax[2], half[2])), ax[2])


def yaw_axes(yaw, pitch=0.0, roll=0.0):
    """Unit axes of a frame turned yaw (about Z), then pitch (nose up, about Y), then roll (about X), degrees."""
    cy, sy = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    cp, sp = math.cos(math.radians(pitch)), math.sin(math.radians(pitch))
    cr, sr = math.cos(math.radians(roll)), math.sin(math.radians(roll))
    X = (cy * cp, sy * cp, sp)
    Y0 = (-sy, cy, 0.0)
    Z0 = v_cross(X, Y0)
    Y = v_add(v_mul(Y0, cr), v_mul(Z0, sr))
    Z = v_cross(X, Y)
    return X, Y, Z


def rough(seed, amp, scale):
    return lambda p: amp * (fbm(p[0] / scale, p[1] / scale, p[2] / scale, seed) + 0.4 * fbm(p[0] / (scale * 0.35), p[1] / (scale * 0.35), p[2] / (scale * 0.35), seed + 1))


def cairn_foot(raw, rnd, seed, H=150.0):
    base = H * 0.38
    stone(raw, (0.0, 0.0, 6.0), (base * 0.68, base * 0.56, 9.0), yaw_axes(rnd.uniform(0, 360)), e=0.35, disp=rough(seed, 5.0, 30.0))
    # the broad stone balanced point-down: a faceted rock narrowing to its tip in a little socket
    corners = []
    m = rnd.randint(5, 7)
    for k in range(m):
        a = 2 * PI * (k + rnd.uniform(-0.25, 0.25)) / m
        corners.append((math.cos(a) * base * rnd.uniform(0.85, 1.1) * 0.62, math.sin(a) * base * rnd.uniform(0.8, 1.05) * 0.62))
    prism(raw, rnd, seed + 3, corners, H * 0.04, lambda x, y: H * 0.62 + 4.0 * mm.fbm(x / 20, y / 20, 0, seed), nz=8, nw=3, mag=9.0,
          profile=lambda t: 0.08 + 0.92 * t ** 0.75, cap_jag=4.0)


def cairn_cap(raw, rnd, seed, H=150.0):
    base = H * 0.38
    stone(raw, (0.0, 0.0, H * 0.07), (base * 0.62, base * 0.5, H * 0.07), yaw_axes(rnd.uniform(0, 360), rnd.uniform(-4, 4), rnd.uniform(-4, 4)), e=0.4, disp=rough(seed + 5, 4.5, 22.0))
    stone(raw, (rnd.uniform(-6, 6), rnd.uniform(-6, 6), H * 0.19), (base * 0.42, base * 0.35, H * 0.055), yaw_axes(rnd.uniform(0, 360), rnd.uniform(-5, 5), rnd.uniform(-5, 5)), e=0.45, disp=rough(seed + 6, 3.5, 18.0))


def cairn(name, seed, part):
    rnd = random.Random(seed)
    raw = Raw()
    if part in ("whole", "foot"):
        cairn_foot(raw, rnd, seed)
    if part == "whole":
        cap = Raw()
        cairn_cap(cap, random.Random(seed + 1), seed)
        off = len(raw.pts)
        raw.pts += [(p[0], p[1], p[2] + 150.0 * 0.62 - 2.0) for p in cap.pts]
        raw.tris += [(a + off, b + off, c + off) for a, b, c in cap.tris]
    if part == "cap":
        cairn_cap(raw, rnd, seed)
    save(raw.mesh(), name, True)


def seated(name, seed, drawn):
    """A seated, shrouded figure: the shroud over the thighs and down the shins, the body leaning forward (drawn: far
    forward), the hood, the hands open in the lap; voxel-merged into one drape, the face a shadow in the hood."""
    rnd = random.Random(seed)
    raw = Raw()
    lean = math.radians(8.0 + 40.0 * drawn)
    seat = 42.0
    E = lambda c, r, ax=None: ellipsoid(raw, c, r, axes=ax or ((1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0)), nu=10, nv=16)
    # thighs and lap on the seat, knees forward, shins down to the feet
    E((10.0, 0.0, seat + 9.0), (34.0, 26.0, 12.0))
    for s in (-1, 1):
        tube(raw, [(-10.0, s * 11.0, seat + 9.0), (30.0, s * 12.0, seat + 10.0), (44.0, s * 12.0, seat + 6.0)], lambda t: (11.0, 10.0), na=10)
        tube(raw, [(44.0, s * 12.0, seat + 4.0), (46.0, s * 12.5, 22.0), (48.0, s * 12.5, 4.0)], lambda t: (9.5 - 2.0 * t, 9.0 - 1.5 * t), na=10)
        E((54.0, s * 12.5, 4.0), (12.0, 6.0, 5.0))
    # the shroud's fall from the knees to the ground in front (one sheet over both shins)
    E((47.0, 0.0, 26.0), (7.0, 22.0, 24.0))
    # the body: hips on the seat's back, the torso leaning forward, the shoulders
    hip = (-14.0, 0.0, seat + 14.0)
    up = (math.sin(lean), 0.0, math.cos(lean))
    chest = v_add(hip, v_mul(up, 44.0))
    E(hip, (20.0, 22.0, 18.0))
    tube(raw, [hip, v_add(hip, v_mul(up, 22.0)), chest], lambda t: (19.0 - 2.0 * t, 21.0 - 3.0 * t), na=14)
    E(v_add(chest, (0.0, 0.0, 2.0)), (14.0, 24.0, 11.0))
    # the hood: a head under cloth, bowed
    head = v_add(chest, v_add(v_mul(up, 22.0), (7.0 + 6.0 * drawn, 0.0, -2.0)))
    E(head, (14.0, 12.5, 15.0))
    E(v_add(head, (-6.0, 0.0, 2.0)), (14.0, 14.0, 16.0))
    # arms in the shroud from the shoulders down to the hands open in the lap
    for s in (-1, 1):
        sh = v_add(chest, (0.0, s * 20.0, 0.0))
        el = (chest[0] + 6.0, s * 22.0, seat + 30.0 + 8.0 * (1 - drawn))
        wr = (24.0 + 8.0 * drawn, s * 10.0, seat + 18.0)
        tube(raw, [sh, el, wr], lambda t: (7.5 - 2.0 * t, 7.0 - 2.0 * t), na=10)
        E((wr[0] + 7.0, s * 8.0, wr[2] - 1.0), (8.0, 5.5, 2.4), yaw_axes(s * 12.0))
    # the shroud's back and sides hanging to the seat
    E((-22.0, 0.0, seat + 30.0), (12.0, 22.0, 30.0))
    mesh = raw.mesh()
    voxel(mesh, 2.2, close=5.0, smooth_n=2)
    cut = Raw()
    ellipsoid(cut, v_add(head, (11.0, 0.0, -2.0)), (8.0, 8.0, 10.5), nu=8, nv=12)
    boolean(mesh, cut.mesh(), SUB)
    noise(mesh, 0.9, 0.06, seed)
    unreal.GeometryScript_MeshSimplification.apply_simplify_to_triangle_count(mesh, 5000, unreal.GeometryScriptSimplifyMeshOptions())
    save(mesh, name, True)


# ================================================================================================ the Glass Sea

def voronoi_cells(pts, box):
    """Each point's cell (a convex polygon) inside box (x0, y0, x1, y1), by clipping the box by bisectors."""
    cells = []
    for i, p in enumerate(pts):
        poly = [(box[0], box[1]), (box[2], box[1]), (box[2], box[3]), (box[0], box[3])]
        for j, q in enumerate(pts):
            if i == j or (q[0] - p[0]) ** 2 + (q[1] - p[1]) ** 2 > (650.0 ** 2):
                continue
            mx, my = (p[0] + q[0]) / 2, (p[1] + q[1]) / 2
            nx, ny = q[0] - p[0], q[1] - p[1]
            out = []
            for k in range(len(poly)):
                a, b = poly[k], poly[(k + 1) % len(poly)]
                da = (a[0] - mx) * nx + (a[1] - my) * ny
                db = (b[0] - mx) * nx + (b[1] - my) * ny
                if da <= 0:
                    out.append(a)
                if (da < 0) != (db < 0):
                    t = da / (da - db)
                    out.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t))
            poly = out
            if not poly:
                break
        cells.append(poly)
    return cells


def glass_plates(name, seed):
    """Fused glass in plates: a 24 m patch, cells 1-4 m (Voronoi), each shrunk from its neighbours by a crack of 3-9 cm,
    its top rounded down to the crack (the heat let it sag), a little tipped or heaved up; ragged at the patch's edge."""
    rnd = random.Random(seed)
    raw = Raw()
    R = 1200.0
    pts = []
    while len(pts) < 150:
        x, y = rnd.uniform(-R * 1.1, R * 1.1), rnd.uniform(-R * 1.1, R * 1.1)
        if all((x - q[0]) ** 2 + (y - q[1]) ** 2 > 150.0 ** 2 for q in pts):
            pts.append((x, y))
    cells = voronoi_cells(pts, (-R * 1.2, -R * 1.2, R * 1.2, R * 1.2))
    for k, (p, poly) in enumerate(zip(pts, cells)):
        if len(poly) < 3:
            continue
        cx = sum(q[0] for q in poly) / len(poly)
        cy = sum(q[1] for q in poly) / len(poly)
        rr = math.hypot(cx, cy) / R
        if rr > 0.95 + 0.12 * fbm(cx / 500, cy / 500, 0, seed):
            continue
        size = max(math.hypot(q[0] - cx, q[1] - cy) for q in poly)
        gap = rnd.uniform(3.0, 9.0)
        shrink = max(0.6, 1.0 - gap / max(40.0, size))
        poly = [(cx + (q[0] - cx) * shrink, cy + (q[1] - cy) * shrink) for q in poly]
        # its tilt (heaved at one edge) and its height
        ta = rnd.uniform(0, 2 * PI)
        tilt = math.tan(math.radians(rnd.uniform(0.0, 1.5) if rnd.random() < 0.8 else rnd.uniform(2.0, 4.5)))
        top0 = rnd.uniform(4.0, 9.0)
        zt = lambda x, y: top0 + tilt * ((x - cx) * math.cos(ta) + (y - cy) * math.sin(ta)) + 1.2 * fbm(x / 90, y / 90, k, seed)
        # rings in from the edge: the rounded edge (sagging to the crack), then the flat top
        rings = []
        for f, dz in ((1.0, -14.0), (1.0, -5.0), (0.985, -1.5), (0.95, 0.0), (0.6, 0.6), (0.25, 0.9)):
            ring = []
            for q in poly:
                x, y = cx + (q[0] - cx) * f, cy + (q[1] - cy) * f
                ring.append(raw.pt((x, y, zt(x, y) + dz)))
            rings.append(ring)
        raw.grid(rings, lambda c, cx=cx, cy=cy: (c[0] - cx, c[1] - cy, 60.0))
        raw.fan(rings[-1], (cx, cy, zt(cx, cy) + 1.0), (0.0, 0.0, 1.0))
    save(raw.mesh(), name)


# ================================================================================================ a cave's portal

def portal(name, seed):
    """Two jamb stones and a lintel over a cave's way down: the opening 5.6 m wide (+-Y 2.8 m), 5.2 m high, the stones
    1.7 m deep along X (the passage), the jambs 1.5 m into the ground. Chant-grooves along the lintel's face."""
    rnd = random.Random(seed)
    raw = Raw()
    for s in (-1, 1):
        y = s * 360.0
        stone(raw, (0.0, y, 190.0), (85.0, 78.0, 345.0), yaw_axes(rnd.uniform(-3, 3), 0.0, s * rnd.uniform(1.0, 2.5)), e=0.22, nu=16, nv=20,
              disp=lambda p, s=s: 8.0 * fbm(p[0] / 70, p[1] / 70, p[2] / 70, seed + 1 + s) + 3.0 * fbm(p[0] / 20, p[1] / 20, p[2] / 20, seed + 5 + s) - 3.0 * max(0.0, 1.0 - abs(((p[2] + 20.0) % 62.0) - 31.0) / 3.0))
    stone(raw, (0.0, 0.0, 600.0), (92.0, 500.0, 70.0), yaw_axes(rnd.uniform(-2, 2), 0.0, rnd.uniform(-1.5, 1.5)), e=0.2, nu=14, nv=24,
          disp=lambda p: 7.0 * fbm(p[0] / 60, p[1] / 60, p[2] / 60, seed + 4) + 2.5 * fbm(p[0] / 18, p[1] / 18, p[2] / 18, seed + 8) - (4.5 if abs(((p[2] - 600.0) % 34.0) - 17.0) < 3.5 and p[0] > 70 else 0.0))
    mesh = raw.mesh()
    save(mesh, name, True)


# ================================================================================================ figures (voxel-made)

def colossus(name, seed):
    """The Hollow Colossus (45 m), facing +X: a stepped plinth; the robe from the hem to the breast in deep pleats,
    falling straight and spilling onto the plinth; the bust lifted, shoulders round; arms hanging a little away from
    her, palms forward; the head thrown back 40 degrees, mouth open; the hair one broad fall down her back. Made one
    stone by voxels; then the chamber in her chest, its arch, the stair's cut up the robe and the open mouth cut away."""
    raw = Raw()
    E = lambda c, r, ax=None, nu=14, nv=22: ellipsoid(raw, c, r, axes=ax or ((1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0)), nu=nu, nv=nv)
    for r, z0, z1 in ((1250.0, -100.0, 110.0), (1140.0, 100.0, 210.0), (1030.0, 200.0, 310.0)):
        tube(raw, [(0.0, 0.0, z0), (0.0, 0.0, z1)], lambda t, r=r: (r, r), na=48)
    # the robe: hem (z 300) to breast (z 2500)
    rings = []
    zs = [300.0 + 2200.0 * i / 44 for i in range(45)]
    for z in zs:
        t = (z - 300.0) / 2200.0
        R = 900.0 - 280.0 * smooth(0.0, 0.62, t) - 60.0 * smooth(0.62, 1.0, t) + 90.0 * (1.0 - smooth(0.0, 0.08, t))
        depth = 0.11 * (1.0 - t) ** 1.2 + 0.025
        ring = []
        for j in range(120):
            a = 2 * PI * j / 120
            ph = 0.5 * math.sin(2 * a + t * 2.0) + 0.3 * fbm(a * 2.0, t * 3.0, 0.0, seed)
            fold = (0.5 + 0.5 * math.cos(18 * a + ph)) ** 1.4
            rr = R * (1.0 - depth * fold) + 10.0 * fbm(math.cos(a) * 4, math.sin(a) * 4, z / 260.0, seed + 1)
            ring.append(raw.pt((math.cos(a) * rr - 40.0 * t, math.sin(a) * rr * 0.86, z)))
        rings.append(ring)
    raw.grid(rings, lambda p: (p[0], p[1], 0.0))
    raw.fan(rings[0], (0.0, 0.0, 300.0), (0.0, 0.0, -1.0))
    raw.fan(rings[-1], (-40.0, 0.0, 2500.0), (0.0, 0.0, 1.0))
    # the bust, lifted and leaning back a little; the shoulders round
    tube(raw, [(-40.0, 0.0, 2400.0), (-60.0, 0.0, 2850.0), (-100.0, 0.0, 3220.0)], lambda t: (560.0 - 40.0 * t, 470.0 - 40.0 * t), na=32)
    E((-90.0, 0.0, 3230.0), (300.0, 640.0, 230.0))
    for s in (-1, 1):
        E((-70.0, s * 650.0, 3180.0), (240.0, 230.0, 250.0))
        sh = (-50.0, s * 690.0, 3120.0)
        el = (90.0, s * 880.0, 2120.0)
        wr = (300.0, s * 850.0, 1300.0)
        tube(raw, spline([sh, (10.0, s * 800.0, 2620.0), el], 12), lambda t: (195.0 - 30.0 * t, 185.0 - 30.0 * t), na=20)
        tube(raw, spline([el, (200.0, s * 880.0, 1700.0), wr], 12), lambda t: (160.0 - 35.0 * t, 145.0 - 30.0 * t), na=20)
        # the hand open, its palm forward, the fingers down together, the thumb out
        hax = yaw_axes(s * -6.0, -82.0)
        E((350.0, s * 840.0, 1090.0), (210.0, 150.0, 55.0), hax, nu=10, nv=16)
        for f in range(4):
            y = s * (780.0 + 38.0 * f)
            tube(raw, [(372.0, y, 930.0), (384.0, y, 820.0), (392.0, y, 730.0 + 18.0 * abs(f - 1.5))], lambda t: (24.0 - 6.0 * t, 22.0 - 6.0 * t), na=8)
        tube(raw, [(360.0, s * 745.0, 1120.0), (400.0, s * 700.0, 1010.0)], lambda t: (30.0, 26.0), na=8)
    # the neck, and the head thrown back (its frame: X out of the face, Z to the crown)
    tube(raw, [(-100.0, 0.0, 3280.0), (-150.0, 0.0, 3520.0), (-200.0, 0.0, 3700.0)], lambda t: (215.0, 205.0), na=20)
    hax = yaw_axes(0.0, 40.0)
    head = (-250.0, 0.0, 3980.0)
    hp = lambda fx, fz, fy=0.0: v_add(head, v_add(v_add(v_mul(hax[0], fx), v_mul(hax[2], fz)), v_mul(hax[1], fy)))
    E(head, (260.0, 225.0, 300.0), hax)
    E(hp(215.0, 115.0), (70.0, 200.0, 55.0), hax)             # the brow
    E(hp(255.0, 10.0), (75.0, 48.0, 85.0), hax)               # the nose
    for s in (-1, 1):
        E(hp(190.0, -25.0, s * 120.0), (95.0, 85.0, 85.0), hax)   # the cheeks
    E(hp(165.0, -200.0), (130.0, 165.0, 115.0), hax)          # the jaw and chin
    # the hair: three heavy locks from the back of her head, falling close down her back and parting over the shoulder
    # blades, each grooved along its length, their ends uneven (one broad sheet read as a plank)
    for k, (yo, end, rr) in enumerate(((0.0, 2350.0, 150.0), (-170.0, 2600.0, 120.0), (170.0, 2500.0, 125.0))):
        lock = spline([hp(-150.0, 150.0, yo * 0.6), hp(-250.0, -40.0, yo * 0.8), (-540.0, yo * 1.1, 3380.0), (-610.0, yo * 1.35, 2950.0), (-600.0, yo * 1.5, end)], 20)
        tube(raw, lock, lambda t, rr=rr: (rr * (1.0 - 0.35 * t * t), rr * 0.85 * (1.0 - 0.3 * t * t)), na=18,
             disp=lambda p, t, th, k=k: 16.0 * math.cos(5.0 * th + k) ** 2 + 8.0 * fbm(p[0] / 120, p[1] / 120, p[2] / 120, seed + 3 + k))
    mesh = raw.mesh()
    voxel(mesh, 24.0, close=40.0, smooth_n=3)
    cut = Raw()
    tube(cut, [(-30.0, 0.0, 1960.0), (-50.0, 0.0, 2950.0)], lambda t: (430.0, 370.0), na=28)
    stone(cut, (600.0, 0.0, 2280.0), (430.0, 260.0, 320.0), e=0.18)
    tube(cut, [(200.0, 0.0, 2600.0), (1000.0, 0.0, 2600.0)], lambda t: (260.0, 260.0), na=24, side=lambda p, T: (0.0, 1.0, 0.0))
    a0, a1 = (1250.0, 0.0, 300.0), (230.0, 0.0, 1980.0)
    d = v_norm(v_sub(a1, a0))
    nrm = v_norm(v_cross((0.0, 1.0, 0.0), d))
    sl = Raw()
    stone(sl, ((a0[0] + a1[0]) / 2 + nrm[0] * 400, 0.0, (a0[2] + a1[2]) / 2 + nrm[2] * 400), (math.dist(a0, a1) * 0.5 + 160.0, 200.0, 480.0),
          (d, (0.0, 1.0, 0.0), nrm), e=0.12, nu=8, nv=12)
    mo = Raw()
    ellipsoid(mo, hp(250.0, -95.0), (95.0, 105.0, 70.0), axes=hax, nu=10, nv=14)
    tool = cut.mesh()
    append(tool, sl)
    append(tool, mo)
    voxel(tool, 20.0)
    boolean(mesh, tool, SUB)
    noise(mesh, 6.0, 0.004, seed)
    noise(mesh, 1.5, 0.02, seed + 1)
    unreal.GeometryScript_MeshSimplification.apply_simplify_to_triangle_count(mesh, 150000, unreal.GeometryScriptSimplifyMeshOptions())
    save(mesh, name, True)


def femur(name, seed):
    """The Broken Knee's bone along X: the two knuckles (condyles) at -X, the shaft east to its sheared end at +1240."""
    raw = Raw()
    x0, x1 = -2500.0, 1800.0
    path = [(x0 + (x1 - x0) * i / 30, 0.0, 0.0) for i in range(31)]
    rad = lambda t: (950.0 - 430.0 * smooth(0.0, 0.45, t) + 40.0 * fbm(t * 6, 0, 0, seed),) * 2
    tube(raw, path, lambda t: (rad(t)[0], rad(t)[0] * 0.88), na=40,
         disp=lambda p, t, th: 25.0 * fbm(p[0] / 600, p[1] / 600, p[2] / 600, seed) + 60.0 * max(0.0, math.cos(th - 1.9)) ** 8)
    for s in (-1, 1):
        ellipsoid(raw, (-2700.0, s * 640.0, -60.0), (900.0, 720.0, 820.0), nu=18, nv=28)
    ellipsoid(raw, (-2950.0, 0.0, 120.0), (500.0, 600.0, 620.0), nu=14, nv=22)
    mesh = raw.mesh()
    voxel(mesh, 40.0, close=120.0, smooth_n=3)
    cut = Raw()
    stone(cut, (1240.0 + 1500.0, 0.0, 0.0), (1500.0, 2500.0, 2500.0), e=0.1, nu=6, nv=8)
    boolean(mesh, cut.mesh(), SUB)
    noise(mesh, 14.0, 0.003, seed)
    noise(mesh, 2.5, 0.015, seed + 1)
    unreal.GeometryScript_MeshSimplification.apply_simplify_to_triangle_count(mesh, 80000, unreal.GeometryScriptSimplifyMeshOptions())
    save(mesh, name, True)


def figure_parts(raw, H, seed, arms, head_back=0.0, gaunt=1.0):
    """A standing robed figure H tall facing +X: the robe to the ground, torso, shoulders, head (tilted back by head_back
    degrees), arms given as lists of points per side (None: the default hanging arms). Returns the head's centre and axes."""
    k = H / 650.0
    tube(raw, [(0.0, 0.0, -20.0 * k), (0.0, 0.0, 200.0 * k), (0.0, 0.0, 380.0 * k)], lambda t: ((95.0 - 30.0 * t) * k * gaunt, (80.0 - 25.0 * t) * k * gaunt), na=20,
         disp=lambda p, t, th: 7.0 * k * (0.5 + 0.5 * math.cos(9 * th + t)) ** 2)
    tube(raw, [(0.0, 0.0, 380.0 * k), (0.0, 0.0, 470.0 * k), (-5.0 * k, 0.0, 530.0 * k)], lambda t: ((62.0 - 6.0 * t) * k * gaunt, (52.0 + 4.0 * t) * k * gaunt), na=18)
    ellipsoid(raw, (-5.0 * k, 0.0, 535.0 * k), (40.0 * k, 78.0 * k * gaunt, 26.0 * k), nu=10, nv=16)
    tube(raw, [(-5.0 * k, 0.0, 545.0 * k), (-10.0 * k, 0.0, 580.0 * k)], lambda t: (18.0 * k, 18.0 * k), na=12)
    hax = yaw_axes(0.0, head_back)
    head = (-14.0 * k, 0.0, 612.0 * k)
    ellipsoid(raw, head, (30.0 * k, 25.0 * k, 34.0 * k), axes=hax, nu=10, nv=16)
    for s in (-1, 1):
        pts = arms(s, k) if arms else [(-5.0 * k, s * 70.0 * k, 530.0 * k), (8.0 * k, s * 86.0 * k, 400.0 * k), (14.0 * k, s * 84.0 * k, 260.0 * k)]
        tube(raw, spline(pts, 12), lambda t: ((20.0 - 6.0 * t) * k, (18.0 - 5.0 * t) * k), na=12)
        ellipsoid(raw, v_add(pts[-1], (4.0 * k, 0.0, -14.0 * k)), (8.0 * k, 5.0 * k, 16.0 * k), nu=8, nv=10)
    return head, hax


def cantor(name, seed):
    """The Ash-cast Cantor: gaunt, very tall, the long arms hanging past the knees, the head back, mouth open."""
    raw = Raw()
    H = 650.0
    arms = lambda s, k: [(-5.0 * k, s * 64.0 * k, 530.0 * k), (10.0 * k, s * 82.0 * k, 360.0 * k), (22.0 * k, s * 80.0 * k, 200.0 * k), (30.0 * k, s * 74.0 * k, 90.0 * k)]
    head, hax = figure_parts(raw, H, seed, arms, head_back=30.0, gaunt=0.8)
    mesh = raw.mesh()
    voxel(mesh, 4.5, close=9.0, smooth_n=2)
    cut = Raw()
    ellipsoid(cut, v_add(head, v_add(v_mul(hax[0], 26.0), v_mul(hax[2], -10.0))), (12.0, 10.0, 14.0), axes=hax, nu=8, nv=12)
    boolean(mesh, cut.mesh(), SUB)
    noise(mesh, 1.5, 0.04, seed)
    unreal.GeometryScript_MeshSimplification.apply_simplify_to_triangle_count(mesh, 12000, unreal.GeometryScriptSimplifyMeshOptions())
    save(mesh, name, True)


def watcher(name, seed):
    """A Choir statue 3.4 m tall reaching forward with its left arm (+Y) at shoulder height; the other hangs."""
    raw = Raw()
    H = 340.0

    def arms(s, k):
        if s > 0:
            return [(-5.0 * k, s * 70.0 * k, 530.0 * k), (80.0 * k, s * 70.0 * k, 520.0 * k), (190.0 * k, s * 55.0 * k, 500.0 * k)]
        return [(-5.0 * k, s * 70.0 * k, 530.0 * k), (8.0 * k, s * 86.0 * k, 400.0 * k), (14.0 * k, s * 84.0 * k, 260.0 * k)]
    figure_parts(raw, H, seed, arms, head_back=-12.0)
    mesh = raw.mesh()
    voxel(mesh, 3.0, close=6.0, smooth_n=2)
    noise(mesh, 1.0, 0.05, seed)
    unreal.GeometryScript_MeshSimplification.apply_simplify_to_triangle_count(mesh, 8000, unreal.GeometryScriptSimplifyMeshOptions())
    save(mesh, name, True)


# ================================================================================================ the viaduct

def pier(name, seed):
    """A pier: 4.2 m along X, 5.6 m along Y with pointed cutwaters, battered 2 percent, an impost course 0.5 m under the
    springing, coursed 60 cm. Its top at z 0, 34 m deep."""
    raw = Raw()
    D = 3400.0
    c = 60.0
    hx, hy, nose = 210.0, 200.0, 90.0
    base = [(hx, -hy), (hx, hy), (0.0, hy + nose), (-hx, hy), (-hx, -hy), (0.0, -hy - nose)]
    zs = course_rows(-D, 0.0, c, [-1100.0, -1050.0])
    per = []
    # points round the outline, every 25 cm, the corners kept
    ring2 = []
    for k in range(len(base)):
        a, b = base[k], base[(k + 1) % len(base)]
        n = max(2, int(math.hypot(b[0] - a[0], b[1] - a[1]) / 25.0))
        for i in range(n):
            ring2.append((a[0] + (b[0] - a[0]) * i / n, a[1] + (b[1] - a[1]) * i / n, k))
    for z in zs:
        imp = 14.0 if -1100.0 <= z <= -1050.0 else 0.0
        ring = []
        for (x, y, k) in ring2:
            a, b = base[k], base[(k + 1) % len(base)]
            ex, ey = b[0] - a[0], b[1] - a[1]
            ln = math.hypot(ex, ey)
            nx, ny = ey / ln, -ex / ln
            if nx * x + ny * y < 0:
                nx, ny = -nx, -ny
            d = course_relief(z, c, groove=2.0, band_every=0, seed=seed, theta=(x + y) / 100.0, wobble=1.0) + imp
            d += 2.5 * fbm(x / 120, y / 120, z / 120, seed) + 0.02 * (-z)      # battered: 2 cm out for every metre down
            ring.append(raw.pt((x + nx * d, y + ny * d, z)))
        per.append(ring)
    raw.grid(per, lambda p: (p[0], p[1], 0.0))
    raw.fan([raw.pt(raw.pts[i]) for i in per[-1]], (0.0, 0.0, 0.0), (0.0, 0.0, 1.0))
    save(raw.mesh(), name, True)


def span(name, seed, stub=0.0):
    """The span between two piers' centres (x -1100..1100): the arch's ring (voussoirs as radial joints), the spandrels
    coursed, the barrel under the arch, the deck and its parapets. stub > 0: only the stub cm out from the +X pier's
    centre is left, broken off raggedly, moved so the pier's centre is the origin (the stub runs toward -X)."""
    rnd = random.Random(seed)
    raw = Raw()
    W = 260.0
    spring, rad, ring_t = -1050.0, 890.0, 85.0
    deck = 0.0
    c = 60.0
    x_from, x_to = (1100.0 - stub, 1100.0) if stub else (-1100.0, 1100.0)

    def intrados(x):
        if abs(x) >= rad:
            return spring - 300.0
        return spring + math.sqrt(rad * rad - x * x)

    def rag(z):
        # how far back the break has eaten at height z (whole voussoirs and courses lost)
        return 60.0 + 60.0 * (0.5 + 0.5 * fbm(z / 150.0, 0.0, 0.0, seed)) + 50.0 * h01(int((z + 3000) // 55), seed) if stub else 0.0

    nx = 64 if not stub else 24
    xs = [x_from + (x_to - x_from) * i / nx for i in range(nx + 1)]
    NZ = 40
    faces = {}
    for side in (1.0, -1.0):
        cols = []
        for j, x in enumerate(xs):
            zb = intrados(x)
            col = []
            for i in range(NZ + 1):
                z = zb + (deck - zb) * i / NZ
                xx = x + (rag(z) if stub and j == 0 else 0.0)
                rr = math.hypot(xx, z - spring)
                if abs(xx) < rad + ring_t and rr < rad + ring_t + 2 and z > spring:
                    ang = math.atan2(z - spring, xx)
                    vou = (ang / PI) * 26.0
                    e = min(vou - math.floor(vou), 1.0 - (vou - math.floor(vou)))
                    d = -2.5 * max(0.0, 1.0 - e * rad * PI / 26.0 / 3.0) + (3.0 if rr > rad + 4 else 0.0)
                else:
                    d = course_relief(z, c, groove=2.0, band_every=0, seed=seed, theta=xx / 100.0, wobble=0.8)
                d += 2.0 * fbm(xx / 100, side, z / 100, seed + 2)
                col.append(raw.pt((xx, side * (W + d), z)))
            cols.append(col)
        rows = [[cols[j][i] for j in range(len(xs))] for i in range(NZ + 1)]
        raw.grid(rows, lambda p, s=side: (0.0, s, 0.0), wrap=False)
        faces[side] = cols
    # the barrel under the arch and the deck's top (their own points)
    xb = [x for x in xs if abs(x) < rad]
    if stub and xb:
        xb[0] = xb[0] + rag(intrados(xb[0]))
    if len(xb) > 1:
        under = [[raw.pt((x, y, intrados(x) + 0.5)) for x in xb] for y in (-W, 0.0, W)]
        raw.grid(under, lambda p: (0.0, 0.0, -1.0), wrap=False)
    top = [[raw.pt((x + (rag(deck) if stub and j == 0 else 0.0), y, deck)) for j, x in enumerate(xs)] for y in (-W, 0.0, W)]
    raw.grid(top, lambda p: (0.0, 0.0, 1.0), wrap=False)
    if stub:
        # the break: from the front face's ragged edge across to the back's (rubble core showing)
        fr = [raw.pt(raw.pts[i]) for i in faces[1.0][0]]
        bk = [raw.pt(raw.pts[i]) for i in faces[-1.0][0]]
        mid = [raw.pt((raw.pts[a][0] - 25.0 * h01(k, seed, 5), 0.0, raw.pts[a][2])) for k, a in enumerate(fr)]
        for i in range(NZ):
            for a, b in ((fr, mid), (mid, bk)):
                raw.face(a[i], a[i + 1], b[i + 1], (-1.0, 0.0, 0.0))
                raw.face(a[i], b[i + 1], b[i], (-1.0, 0.0, 0.0))
    mesh = raw.mesh()
    p0 = x_from + (140.0 if stub else 0.0)
    for s in (-1, 1):
        n = max(1, int(round((x_to - p0) / 300.0)))
        for i in range(n):
            x0 = p0 + (x_to - p0) * i / n
            L = (x_to - p0) / n - 6.0
            h = rnd.uniform(25.0, 70.0) if stub and i == 0 else 90.0
            GS.append_box(mesh, opts(), xf((x0 + L / 2 + 3.0, s * (W - 22.0), deck), (0.0, rnd.uniform(-0.6, 0.6), 0.0)), L, 40.0, h, 4, 1, 2, unreal.GeometryScriptPrimitiveOriginMode.BASE)
    noise(mesh, 1.2, 0.03, seed)
    if stub:
        XF.translate_mesh(mesh, unreal.Vector(-1100.0, 0.0, 0.0))
    save(mesh, name, True)


def crystal_bar(name, seed):
    """A bar of the Ash-cast cage: a hexagonal crystal 11 m tall, turning a little as it rises, its facets uneven; a
    carved band (a raised ring with a hexafoil's six lobes) at mid height; the top a low point."""
    rnd = random.Random(seed)
    raw = Raw()
    H, R = 1100.0, 55.0
    base = [(math.cos(2 * PI * k / 6) * R * rnd.uniform(0.92, 1.06), math.sin(2 * PI * k / 6) * R * rnd.uniform(0.92, 1.06)) for k in range(6)]
    prism(raw, rnd, seed, base, -40.0, lambda x, y: H - 60.0 + 25.0 * h01(int(x), int(y)), nz=16, nw=2, mag=2.0,
          profile=lambda t: 1.0 - 0.06 * t, lean=(0.0, 0.0), cap_jag=60.0)
    # the band: a ring of six lobes standing proud of the bar
    for k in range(6):
        a = 2 * PI * (k + 0.5) / 6
        ellipsoid(raw, (math.cos(a) * R * 0.9, math.sin(a) * R * 0.9, H * 0.48), (22.0, 22.0, 30.0), axes=yaw_axes(math.degrees(a)), nu=8, nv=10)
    tube(raw, [(0.0, 0.0, H * 0.48 - 26.0), (0.0, 0.0, H * 0.48 + 26.0)], lambda t: (R * 1.12, R * 1.12), na=18)
    save(raw.mesh(), name)


# ================================================================================================ the broken hull

def mesh_lists(mesh):
    """A DynamicMesh's vertex positions and triangles (as lists), in its own winding."""
    Q, L = unreal.GeometryScript_MeshQueries, unreal.GeometryScript_List

    def pick(r, kind):
        return next(x for x in (r if isinstance(r, tuple) else (r,)) if isinstance(x, kind))
    vs = L.convert_vector_list_to_array(pick(Q.get_all_vertex_positions(mesh, False), unreal.GeometryScriptVectorList))
    ts = L.convert_triangle_list_to_array(pick(Q.get_all_triangle_indices(mesh, True), unreal.GeometryScriptTriangleList))
    return [(v.x, v.y, v.z) for v in vs], [(t.x, t.y, t.z) for t in ts]


def hull_halves(name_bow, name_stern, seed):
    """make_meshes' longboat (19 m, its prow +X) broken in two about 1.5 m forward of amidships: each half keeps the
    triangles on its side of a ragged line (planks and ribs snapped at different places, the strakes' ends open)."""
    got = {}
    orig = mm.save
    mm.save = lambda mesh, name, nanite=False: got.__setitem__(name, mesh)
    try:
        mm.longboat("_hull", 1201)
    finally:
        mm.save = orig
    vs, ts = mesh_lists(got["_hull"])

    def brk(x, y, z):
        return 150.0 + 70.0 * fbm(z / 80.0, y / 120.0, 0.0, seed) + 45.0 * (h01(int((z + 400) // 30), int((y + 400) // 40), seed) - 0.5)
    for which, nm in ((1, name_bow), (-1, name_stern)):
        keep = []
        for t in ts:
            cx = sum(vs[k][0] for k in t) / 3
            cy = sum(vs[k][1] for k in t) / 3
            cz = sum(vs[k][2] for k in t) / 3
            if (cx - brk(cx, cy, cz)) * which > 0:
                keep.append(t)
        used = sorted({k for t in keep for k in t})
        remap = {k: i for i, k in enumerate(used)}
        raw = Raw()
        raw.pts = [vs[k] for k in used]
        raw.tris = [(remap[a], remap[b], remap[c]) for a, b, c in keep]
        save(raw.mesh(), nm)


# ================================================================================================ make them

run("horn", horn_whole, "SM_VoidHorn_A", 3101)
run("horn", horn_broken, "SM_VoidHorn_B", 3102)
run("horn", horn_flare, "SM_VoidHornFlare_A", 3103)
run("throat", throat, "SM_VoidThroat_A", 3111)
run("column", column, "SM_VoidColumn_A", 3121)
run("wall", wall_seg, "SM_VoidWall_A", 3131, "whole")
run("wall", wall_seg, "SM_VoidWall_B", 3132, "broken")
run("wall", wall_seg, "SM_VoidWall_C", 3133, "ruin")
run("cairn", cairn, "SM_VoidCairn_A", 3141, "whole")
run("cairn", cairn, "SM_VoidCairn_B", 3142, "whole")
run("cairn", cairn, "SM_VoidCairnFoot_A", 3143, "foot")
run("cairn", cairn, "SM_VoidCairnCap_A", 3144, "cap")
run("seated", seated, "SM_VoidSeated_A", 3151, 0.0)
run("seated", seated, "SM_VoidSeated_B", 3152, 0.85)
run("glass", glass_plates, "SM_GlassPlates_A", 3161)
run("glass", glass_plates, "SM_GlassPlates_B", 3162)
run("glass", glass_plates, "SM_GlassPlates_C", 3163)
run("portal", portal, "SM_VoidPortal_A", 3171)
run("colossus", colossus, "SM_VoidColossus_A", 3181)
run("femur", femur, "SM_VoidFemur_A", 3191)
run("viaduct", pier, "SM_VoidPier_A", 3201)
run("viaduct", span, "SM_VoidSpan_A", 3202)
run("viaduct", span, "SM_VoidSpanStub_A", 3203, 520.0)
run("crystal", crystal_bar, "SM_VoidCrystalBar_A", 3211)
run("cantor", cantor, "SM_VoidCantor_A", 3221)
run("watcher", watcher, "SM_VoidWatcher_A", 3231)
run("hull", hull_halves, "SM_VoidHullBow_A", "SM_VoidHullStern_A", 3241)
