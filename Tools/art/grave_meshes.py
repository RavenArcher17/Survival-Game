"""Generated meshes for the Graveyard's places (slice 8, the round island's look pass: its places were boxes and sticks
next to the finished lands). Safe to re-run: each asset is made again in /Game/Art/Gen. Built with make_meshes.py's
helpers (Raw, tube, ellipsoid, fbm, spline, save: imported with nothing of its own made).
Run: locked.ps1 -Script C:\\Dev\\Wildreach\\Tools\\art\\grave_meshes.py   (WR_GRAVE=rib,root makes only those)

  SM_GraveRib_A           a transverse rib of the Chapel of Nhal's vault, the whole arch: a pointed arch 26 m across
                          (its springing points at Y = +-1300, Z = 0), 15 m to the apex; a moulded rib
                          85 cm wide and 1.2 m deep (a chamfered keel), cut in voussoirs (no grooves at its joints: on the smoothed rib even faint ones read as a twisted rope; the kit's stone carries the joints).
                          The arch stands in the YZ plane, its width along X. The rib's line is the arch's own line.
  SM_GraveRib_B / _C      the stubs left when a rib fell: the same rib from its -Y springing to 30% / 16% of the way
                          round, the broken end ragged. (Mirrored in Y for the other side.)
  SM_GraveVault_A         what's left of the vault's web between two ribs on one side (-Y): a shell 30 cm thick lying
                          on the ribs' backs from the springing up to a ragged edge a fifth of the way round, one bay
                          (5.8 m) along X centred on the origin. In the rib's frame.
                          (The arch: two arcs of radius 15 m, a blunt point 15 m over the springing.)
  SM_GraveGable_A         a triangular prism fitting a 100 cm box centred like the engine cube: its base along Y at
                          Z = -50, its ridge along X at Z = +50 (gables, pediments, a ramp's bank).
  SM_GravePyramid_A       a square pyramid fitting the same box, its apex at Z = +50 (tower roofs, pinnacles).
  SM_GraveRoot_A          a great root heaving up out of the ground and back down: in at the origin (under the ground),
                          arching 1.9 m high, down again 6 m along +X; flattened tall where it's thick, knotted, its
                          bark furrowed, rootlets running off it into the ground.
  SM_GraveRoot_B          a root creeping along the ground 7 m, half in and half out of it.
  Round 2, the yews: SM_YewClump_A..C (one clump of a yew's dense near-black needle mass, 3.4 m across: crowns are
                          heaped of them), SM_YewBole_A (the Great Yew's hollow split bole 9.5 m across and its limbs),
                          SM_YewTrunk_A (a young churchyard yew's trunk, the yew nodes), SM_YewLimb_A (a great limb
                          fallen and propped on crutches).
Materials are set where they're used (the look kit's M_BuildTinted, one instance in the shape's own space).
"""
import math
import os
import random
import sys

import unreal

# make_meshes.py makes everything it knows when it's imported unless WR_MESHES names only some: name none of them.
_HERE = os.path.dirname(os.path.abspath(__file__)) if "__file__" in globals() else "C:/Dev/Wildreach/Tools/art"
if _HERE not in sys.path:
    sys.path.insert(0, _HERE)
_saved = os.environ.get("WR_MESHES")
os.environ["WR_MESHES"] = "__none__"
import make_meshes as mm  # noqa: E402
if _saved is None:
    del os.environ["WR_MESHES"]
else:
    os.environ["WR_MESHES"] = _saved

Raw, fbm, spline, save = mm.Raw, mm.fbm, mm.spline, mm.save
v_add, v_sub, v_mul, v_dot, v_cross, v_norm = mm.v_add, mm.v_sub, mm.v_mul, mm.v_dot, mm.v_cross, mm.v_norm
ONLY = [n.strip() for n in os.environ.get("WR_GRAVE", "").split(",") if n.strip()]


def want(key):
    return not ONLY or key in ONLY


def sweep(raw, path, frame, profile, caps=True, jag=None):
    """A closed profile swept along a path. frame(i) gives (A, B) at point i (two unit vectors square to the path);
    profile(i) the profile's points (u, v) there (u along A, v along B), going round. jag = (rnd, cm): the far end
    broken off unevenly (its ring pushed along the path)."""
    n = len(path)
    T = [v_norm(v_sub(path[min(n - 1, i + 1)], path[max(0, i - 1)])) for i in range(n)]
    rings = []
    for i in range(n):
        A, B = frame(i)
        ring = []
        for (u, v) in profile(i):
            p = v_add(path[i], v_add(v_mul(A, u), v_mul(B, v)))
            if jag and i == n - 1:
                p = v_add(p, v_mul(T[i], jag[0].uniform(-jag[1], jag[1] * 0.4)))
            ring.append(raw.pt(p))
        rings.append(ring)

    def out_of(c):
        k = min(range(n), key=lambda q: (path[q][0] - c[0]) ** 2 + (path[q][1] - c[1]) ** 2 + (path[q][2] - c[2]) ** 2)
        return v_sub(c, path[k])
    raw.grid(rings, out_of)
    if caps:
        raw.fan(rings[0], path[0], v_mul(T[0], -1.0))
        raw.fan(rings[-1], path[-1], T[-1])
    return rings


# ---------------------------------------------------------------- the chapel's vault
SPAN = 2600.0          # the nave's width between the walls' inner faces (WRGraveChapel NaveHalfY * 2)
RIB_W, RIB_D, RIB_C = 85.0, 120.0, 24.0   # the rib's width (X), depth (radial), its chamfers
RAD = SPAN * 0.58      # each half's radius: a blunt pointed arch (an equilateral one stood 22 m over the walls' tops)
CEN = RAD - SPAN * 0.5                    # each half's centre, off the middle toward the far side
TOP = math.degrees(math.acos(-CEN / RAD))  # the -Y half's angle at the apex
ARC = RAD * math.radians(180.0 - TOP) * 2.0   # the whole arch's length along its line


def arch_point(t):
    """The pointed arch (two arcs of radius RAD, their centres CEN either side of the middle): t 0 at the -Y springing,
    0.5 the apex, 1 the +Y springing. Returns the point (Y, Z) and the unit vector out from its arc's centre."""
    if t <= 0.5:
        th = math.radians(180.0 - (180.0 - TOP) * 2.0 * t)
        cy = CEN
    else:
        th = math.radians((180.0 - TOP) * (2.0 - 2.0 * t))
        cy = -CEN
    return (cy + RAD * math.cos(th), RAD * math.sin(th)), (math.cos(th), math.sin(th))


def rib_profile(scale):
    """A moulded rib's section (u radial out, v along X), round 2 (the plain keel read as a bent pipe): a broad back with
    arrised edges; down each side a fillet, then a deep hollow (a concave cavetto) cut in to a narrow neck; under it a
    keeled roll (a half round with a little point). The hollows throw the lines of shadow along the rib that read as
    Gothic mouldings."""
    w, d = RIB_W * 0.5 * scale, RIB_D * 0.5 * scale
    half = [(d, 0.0), (d, w - 6.0), (d - 6.0, w)]  # the back, its arris
    uf, vf = d * 0.3, w                           # the side's fillet down to here
    half.append((uf, vf))
    r = w * 0.5
    for k in range(1, 6):                         # the hollow: a concave quarter circle in to the neck
        a = math.radians(90.0 * k / 5.0)
        half.append((uf - r + r * math.cos(a), vf - r * math.sin(a)))
    un, vn = half[-1]
    for k in range(1, 6):                         # the roll: a convex quarter circle from the neck to the keel
        a = math.radians(90.0 * k / 5.0)
        half.append((un - vn * math.sin(a), vn * math.cos(a)))
    half[-1] = (half[-1][0] - 7.0, 0.0)          # the keel's point
    right = half
    left = [(u, -v) for (u, v) in reversed(half[1:-1])]
    return right + left


def rib(name, seed, t1):
    """The rib from its -Y springing to t1 of the way round (1: the whole arch), its rings set at the voussoirs' joints
    (95 cm along the arc); weathered (a little noise); a stub's broken end ragged."""
    rnd = random.Random(seed)
    raw = Raw()
    arc = ARC
    L = arc * t1
    nv = max(1, int(round(L / 95.0)))
    # rings: at each joint a groove (two rings drawn in), between them the voussoir's face
    ts, sc = [], []
    for k in range(nv):
        a0, a1 = L * k / nv, L * (k + 1) / nv
        for a, s in ((a0 + 0.1, 1.0), (a0 + 3.0, 1.0), ((a0 + a1) * 0.5, 1.0), (a1 - 3.0, 1.0)):
            ts.append(a / arc)
            sc.append(s)
    ts.append(L / arc - 0.0001)
    sc.append(1.0)
    path, frames = [], []
    for t in ts:
        (y, z), (ry, rz) = arch_point(min(1.0, t))
        path.append((0.0, y, z))
        frames.append(((0.0, ry, rz), (1.0, 0.0, 0.0)))
    wob = [1.0 + 0.04 * fbm(t * 40.0, 0.0, 0.0, seed) for t in ts]

    def prof(i):
        return [(u * wob[i], v) for (u, v) in rib_profile(sc[i])]
    sweep(raw, path, lambda i: frames[i], prof, jag=(rnd, 40.0) if t1 < 0.999 else None)
    mesh = raw.mesh()
    mm.noise(mesh, 1.5, 0.02, seed)
    save(mesh, name)


def vault_web(name, seed):
    """The web's last piece on one side between two ribs: a shell on the ribs' backs (its underside at the rib's line
    plus 20 cm, 30 cm thick) from the springing to a ragged edge, across one bay (-290..290 along X)."""
    rnd = random.Random(seed)
    raw = Raw()
    nu, nv = 14, 12
    tops = []
    for i in range(nu + 1):
        # the broken edge: lower toward the bay's middle (the web fell from its crown first), ragged
        x = -290.0 + 580.0 * i / nu
        mid = 1.0 - abs(x) / 290.0
        tops.append(0.16 - 0.045 * mid + 0.025 * fbm(x / 60.0, 0.0, 0.0, seed) + rnd.uniform(-0.01, 0.01))
    inner, outer = [], []
    for j in range(nv + 1):
        ri, ro = [], []
        for i in range(nu + 1):
            t = tops[i] * j / nv
            (y, z), (ry, rz) = arch_point(t)
            x = -290.0 + 580.0 * i / nu
            # the web dips a little between the ribs (a cell's curve): deepest midway
            sag = 18.0 * math.sin(math.pi * i / nu) * (0.3 + 0.7 * j / nv)
            n = 3.0 * fbm(x / 50.0, y / 50.0, z / 50.0, seed + 5)
            base = (x, y, z)
            ri.append(v_add(base, v_mul((0.0, ry, rz), RIB_D * 0.5 - 30.0 + sag + n)))
            ro.append(v_add(base, v_mul((0.0, ry, rz), RIB_D * 0.5 + 0.0 + sag + n)))
        inner.append(ri)
        outer.append(ro)
    I = [[raw.pt(p) for p in row] for row in inner]
    O = [[raw.pt(p) for p in row] for row in outer]
    # the outer face looks out (away from the -Y half's arc centre), the inner face in
    arc_c = (0.0, CEN, 0.0)
    raw.grid(O, lambda c: v_sub(c, arc_c), wrap=False)
    raw.grid(I, lambda c: v_sub(arc_c, c), wrap=False)
    # the edges: the springing (row 0), the broken top (last row: on along the arch), the two ends at the ribs
    raw.grid([O[0], I[0]], lambda c: (0.0, 0.0, -1.0), wrap=False)
    raw.grid([O[-1], I[-1]], lambda c: (0.0, 0.5, 1.0), wrap=False)
    raw.grid([[r[0] for r in O], [r[0] for r in I]], lambda c: (-1.0, 0.0, 0.0), wrap=False)
    raw.grid([[r[-1] for r in O], [r[-1] for r in I]], lambda c: (1.0, 0.0, 0.0), wrap=False)
    save(raw.mesh(), name)


# ---------------------------------------------------------------- simple solids
def gable(name):
    raw = Raw()
    p = [raw.pt(q) for q in ((-50, -50, -50), (-50, 50, -50), (-50, 0, 50), (50, -50, -50), (50, 50, -50), (50, 0, 50))]
    raw.face(p[0], p[1], p[2], (-1, 0, 0))
    raw.face(p[3], p[4], p[5], (1, 0, 0))
    for a, b, c, d, o in ((0, 1, 4, 3, (0, 0, -1)), (0, 2, 5, 3, (0, -1, 1)), (1, 2, 5, 4, (0, 1, 1))):
        raw.face(p[a], p[b], p[c], o)
        raw.face(p[a], p[c], p[d], o)
    save(raw.mesh(), name)


def pyramid(name):
    raw = Raw()
    b = [raw.pt(q) for q in ((-50, -50, -50), (50, -50, -50), (50, 50, -50), (-50, 50, -50))]
    apex = raw.pt((0, 0, 50))
    raw.face(b[0], b[1], b[2], (0, 0, -1))
    raw.face(b[0], b[2], b[3], (0, 0, -1))
    for k in range(4):
        a, c = b[k], b[(k + 1) % 4]
        mid = v_mul(v_add(raw.pts[a], raw.pts[c]), 0.5)
        raw.face(a, c, apex, (mid[0], mid[1], 30.0))
    save(raw.mesh(), name)


# ---------------------------------------------------------------- roots
def root(name, seed, ctrl, r0, r1, flat0, rootlets=3, flare=0.0):
    """A root along control points: its section an oval tall by flat0 at the thick end (r0 cm half-width), round at the
    thin end (r1), twisting a little, knotted (noise) and furrowed along its length (the bark's grain). rootlets: thin
    roots off its underside into the ground (none on the arches: straight and thin, they read as spider's legs).
    flare: a buttress's plank height added near its start (cm)."""
    rnd = random.Random(seed)
    raw = Raw()
    path = spline(ctrl, 60)
    n = len(path)
    na = 14
    T = [v_norm(v_sub(path[min(n - 1, i + 1)], path[max(0, i - 1)])) for i in range(n)]
    along = [0.0]
    for i in range(1, n):
        along.append(along[-1] + math.dist(path[i], path[i - 1]))

    def frame(i):
        up = (0.0, 0.0, 1.0)
        A = v_norm(v_sub(up, v_mul(T[i], v_dot(up, T[i]))))   # "tall" axis: up, square to the root
        return A, v_cross(T[i], A)

    def prof(i):
        t = i / (n - 1)
        w = r0 + (r1 - r0) * t ** 0.8
        h = w * (flat0 + (1.0 - flat0) * min(1.0, t * 1.6)) + flare * max(0.0, 1.0 - t * 2.2) ** 1.5
        tw = 0.6 * math.sin(along[i] / 180.0 + seed)
        out = []
        for j in range(na):
            th = 2 * math.pi * j / na + tw
            k = 1.0 + 0.1 * fbm(along[i] / 45.0, math.cos(th) * 2.0, math.sin(th) * 2.0, seed) + 0.04 * math.sin(th * 7.0 + along[i] / 23.0)
            # a buttress's plank: narrow above its middle, a foot spreading at its base
            hh = h if math.sin(th) > -0.2 else h * 0.85
            out.append((math.sin(th) * hh * k, math.cos(th) * w * k))
        return out
    sweep(raw, path, frame, prof)
    # the rootlets: off the underside toward the ground (Z < -30), a few knotted thin roots
    for k in range(rootlets):
        i = int(n * rnd.uniform(0.25, 0.85))
        p = path[i]
        if p[2] < -20:
            continue
        side = rnd.choice((-1.0, 1.0))
        d = (rnd.uniform(-0.4, 0.4), side * rnd.uniform(0.5, 1.0), 0.0)
        far = (p[0] + d[0] * 160, p[1] + d[1] * 160, -60.0)
        mid = (p[0] + d[0] * 70, p[1] + d[1] * 80, max(-10.0, p[2] * 0.4))
        mm.tube(raw, spline([p, mid, far], 10), lambda t, rr=rnd.uniform(9, 14): (rr * (1 - 0.7 * t), rr * 0.85 * (1 - 0.7 * t)), na=8,
                disp=lambda q, t, th, sd=seed + k: 2.0 * fbm(q[0] / 20, q[1] / 20, q[2] / 20, sd))
    mesh = raw.mesh()
    mm.noise(mesh, 3.0, 0.025, seed)
    save(mesh, name)


# ---------------------------------------------------------------- yews (round 2)
YEW_GREEN = None   # (the colour is the place's: M_BuildTinted, set where they're drawn)


def yew_clump(name, seed):
    """One clump of a churchyard yew's foliage, the dense near-black mass of needles (round 2: the tree kit's yew was a
    red trunk under sparse star-shaped cards): a dozen sprays heaped into a rounded clump about 3.4 m across and 2.2 m
    high, its underside flatter, merged by voxels so it reads as one mass; its skin knobbed by the sprays and rough with
    needles (two noises). Origin at its middle."""
    rnd = random.Random(seed)
    raw = Raw()
    for k in range(rnd.randint(11, 15)):
        a = rnd.uniform(0, 2 * math.pi)
        r = 115.0 * math.sqrt(rnd.random())
        z = rnd.uniform(-30.0, 55.0) * (1.0 - r / 160.0)
        sx = rnd.uniform(48.0, 78.0)
        ellipsoid(raw_or(raw), (math.cos(a) * r, math.sin(a) * r, z), (sx, sx * rnd.uniform(0.8, 1.0), sx * rnd.uniform(0.62, 0.85)), nu=8, nv=12)
    mesh = raw.mesh()
    mm.voxel(mesh, 7.0, close=18.0, smooth_n=2, tris=2400)
    mm.noise(mesh, 9.0, 0.025, seed)
    mm.noise(mesh, 3.5, 0.09, seed + 1)
    save(mesh, name)


def raw_or(raw):
    return raw


def ellipsoid(raw, c, r, nu=10, nv=16):
    mm.ellipsoid(raw, c, r, nu=nu, nv=nv)


def stems_mesh(rnd, seed, n, ring, base_r, top_r, top_z, lean, flare):
    """Fused stems of an old yew: n stems from a ring round the middle, leaning out as they rise, merged with a flared
    root plate."""
    raw = Raw()
    for k in range(n):
        a = 2 * math.pi * k / n + rnd.uniform(-0.25, 0.25)
        r0 = ring * rnd.uniform(0.8, 1.1)
        p0 = (math.cos(a) * r0 * 0.6, math.sin(a) * r0 * 0.6, -60.0)
        p1 = (math.cos(a) * r0, math.sin(a) * r0, top_z * 0.45)
        p2 = (math.cos(a) * (r0 + lean), math.sin(a) * (r0 + lean), top_z * rnd.uniform(0.9, 1.08))
        rb = base_r * rnd.uniform(0.85, 1.1)
        mm.tube(raw, spline([p0, p1, p2], 12), lambda t, rb=rb: (rb + (top_r - rb) * t, (rb + (top_r - rb) * t) * 0.85), na=14,
                disp=lambda p, t, th, sd=seed + k: 9.0 * fbm(p[0] / 70, p[1] / 70, p[2] / 140, sd))
    ellipsoid(raw, (0.0, 0.0, 0.0), (flare, flare, flare * 0.3), nu=10, nv=24)
    return raw


def limb_tubes(raw, rnd, seed, starts, n_per, length, r0, rise):
    """Limbs from the stems' tops out and up into the crown, each with a fork."""
    for i, s0 in enumerate(starts):
        for j in range(n_per):
            a = math.atan2(s0[1], s0[0]) + rnd.uniform(-0.6, 0.6)
            L = length * rnd.uniform(0.75, 1.1)
            up = rise * rnd.uniform(0.6, 1.2)
            p1 = (s0[0] + math.cos(a) * L * 0.4, s0[1] + math.sin(a) * L * 0.4, s0[2] + up * 0.55)
            p2 = (s0[0] + math.cos(a) * L, s0[1] + math.sin(a) * L, s0[2] + up)
            path = spline([s0, p1, p2], 14)
            mm.tube(raw, path, lambda t: (r0 * (1 - 0.65 * t), r0 * 0.9 * (1 - 0.65 * t)), na=12,
                    disp=lambda p, t, th, sd=seed + i * 7 + j: 5.0 * fbm(p[0] / 60, p[1] / 60, p[2] / 60, sd))
            b = a + rnd.choice((-1, 1)) * rnd.uniform(0.5, 0.9)
            q2 = (p1[0] + math.cos(b) * L * 0.5, p1[1] + math.sin(b) * L * 0.5, p1[2] + up * 0.7)
            mm.tube(raw, spline([p1, ((p1[0] + q2[0]) / 2, (p1[1] + q2[1]) / 2, (p1[2] + q2[2]) / 2 + 40), q2], 10),
                    lambda t: (r0 * 0.5 * (1 - 0.6 * t), r0 * 0.45 * (1 - 0.6 * t)), na=10)


def yew_bole(name, seed):
    """The Great Yew's bole and limbs (round 2: the tree kit's yew at 26 m read as a modest tree): six stems fused into
    one fluted bole 9.5 m across, its root plate flared; hollow inside (a room 5.6 m across and 7 m high) and split open
    on its +X side (an opening 2.4 m wide and 4.6 m high); its limbs out of the stems' tops at 6-7 m reaching 11-13 m out
    and up into the crown. Origin on the ground at its middle; bark noise. The crown is the clumps (drawn by the place)."""
    rnd = random.Random(seed)
    raw = stems_mesh(rnd, seed, 6, 320.0, 170.0, 120.0, 680.0, 120.0, 520.0)
    mesh = raw.mesh()
    mm.voxel(mesh, 12.0, close=40.0, smooth_n=2)
    cut = Raw()
    mm.ellipsoid(cut, (0.0, 0.0, 260.0), (280.0, 280.0, 420.0), nu=12, nv=20)
    mm.ellipsoid(cut, (420.0, 0.0, 150.0), (260.0, 120.0, 310.0), nu=12, nv=20)
    tool = cut.mesh()
    mm.voxel(tool, 10.0)
    mm.boolean(mesh, tool, unreal.GeometryScriptBooleanOperation.SUBTRACT)
    mm.noise(mesh, 7.0, 0.018, seed)
    mm.noise(mesh, 2.5, 0.07, seed + 1)
    limbs = Raw()
    tops = []
    for k in range(6):
        a = 2 * math.pi * k / 6 + 0.3
        tops.append((math.cos(a) * 400.0, math.sin(a) * 400.0, 650.0))
    limb_tubes(limbs, rnd, seed + 50, tops, 2, 1000.0, 95.0, 700.0)
    mm.append(mesh, limbs)
    save(mesh, name)


def yew_trunk(name, seed):
    """A young churchyard yew's trunk (the yew nodes): three stems fused low into one fluted trunk 1.3 m across, rising
    to 3.6 m with short limbs into the crown. Origin on the ground at its middle."""
    rnd = random.Random(seed)
    raw = stems_mesh(rnd, seed, 3, 34.0, 34.0, 18.0, 360.0, 50.0, 85.0)
    mesh = raw.mesh()
    mm.voxel(mesh, 5.0, close=14.0, smooth_n=2, tris=6000)
    mm.noise(mesh, 2.5, 0.05, seed)
    limbs = Raw()
    limb_tubes(limbs, rnd, seed + 9, [(40.0 * math.cos(a), 40.0 * math.sin(a), 330.0) for a in (0.4, 2.5, 4.6)], 1, 260.0, 18.0, 260.0)
    mm.append(mesh, limbs)
    save(mesh, name)


def yew_limb(name, seed):
    """A great limb fallen from the Great Yew and still alive, lying out along +X from its torn butt (origin, on the
    ground) for 14 m, rising a little toward its end, three branches off it going up; propped on crutches by the place."""
    rnd = random.Random(seed)
    raw = Raw()
    path = spline([(0, 0, 70), (450, 30, 80), (900, -40, 140), (1400, 20, 260)], 30)
    mm.tube(raw, path, lambda t: (78 - 50 * t, 70 - 46 * t), na=14,
            disp=lambda p, t, th: 6.0 * fbm(p[0] / 70, p[1] / 70, p[2] / 70, seed), jag=(rnd, 45.0))
    for k, t0 in enumerate((0.3, 0.55, 0.8)):
        p0 = path[int(t0 * 29)]
        sd = (-1, 1, -1)[k]
        mm.tube(raw, spline([p0, (p0[0] + 120, p0[1] + sd * 160, p0[2] + 180), (p0[0] + 220, p0[1] + sd * 220, p0[2] + 420)], 10),
                lambda t: (30 - 18 * t, 27 - 16 * t), na=10)
    mesh = raw.mesh()
    mm.noise(mesh, 2.0, 0.05, seed + 3)
    save(mesh, name)


def run(key, fn, *args):
    if want(key):
        try:
            fn(*args)
        except Exception as e:
            import traceback
            unreal.log_error(f"[Wildreach] grave mesh {args[0] if args else key} failed: {e}\n{traceback.format_exc()}")


run("rib", rib, "SM_GraveRib_A", 3101, 1.0)
run("rib", rib, "SM_GraveRib_B", 3102, 0.30)
run("rib", rib, "SM_GraveRib_C", 3103, 0.16)
run("vault", vault_web, "SM_GraveVault_A", 3111)
run("solid", gable, "SM_GraveGable_A")
run("solid", pyramid, "SM_GravePyramid_A")
run("root", root, "SM_GraveRoot_A", 3201, [(-60, 0, -80), (20, 0, 40), (150, 15, 150), (300, -20, 190), (440, 15, 120), (550, -5, 20), (640, 0, -90)], 56.0, 18.0, 1.35, 0)
run("root", root, "SM_GraveRoot_B", 3202, [(-40, 0, -50), (90, 0, 15), (240, 35, -8), (400, -25, 22), (560, 10, -10), (700, 0, -55)], 42.0, 14.0, 1.15, 0)
for i, n in enumerate("ABC"):
    run("yew", yew_clump, "SM_YewClump_" + n, 3301 + i)
run("yew", yew_bole, "SM_YewBole_A", 3311)
run("yew", yew_trunk, "SM_YewTrunk_A", 3312)
run("yew", yew_limb, "SM_YewLimb_A", 3313)
