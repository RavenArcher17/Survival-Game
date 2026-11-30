"""Generated meshes for the Ocean shore's places on the round island (slice 10 look round: its natural rock was lathed
cylinders and faceted domes and its towers plain boxes, next to the Graveyard's and the Wasteland's made places). Safe to
re-run: each asset is made again in /Game/Art/Gen (our own geometry). Uses make_meshes.py's helpers (Raw, fbm, smooth,
boolean, save), imported without making any of its meshes.
Run: locked.ps1 -Script C:\\Dev\\Wildreach\\Tools\\art\\ocean_meshes.py   (WR_OCEAN=stack,dyke makes only those)

Every mesh is at its real size (cm). Stone is drawn in M_Rock (its "Tint", world-projected) where it's used
(WROceanScenery.cpp / WROceanSites.cpp: OcGen); the radius profiles the code lays stairs and ledges on are written beside
each (keep them in step with BeaconR / StackR there).

  SM_OceanStack_A     the Beacon Stack: a sea stack of coral limestone, its origin at sea level on its axis. 69.4 m over
                      the sea, its foot 3.6 m under it, a skirt on to 25 m under (into the sea floor); round 15 m at its
                      foot narrowing to 9 m at its flat summit (BeaconR: 1500 - 600 (z + 360) / 7300). Beds 0.6-1.7 m,
                      the soft ones weathered back, the hard ones standing out as ledges; a wave-cut notch 1.4 m deep at
                      the tide's reach, a visor over it; vertical joints opened into clefts; the summit flat for the beacon.
  SM_OceanStack_B     a lesser stack (the Kelp Stack, the Spouting Horn's, the sea stacks offshore): origin at sea level,
                      14 m over it with a broken, stepped top, a skirt to 30 m under; 5.2 m round at the notch, 3.6 m at
                      the top, 7.6 m at the skirt's foot (StackR: z >= 0: 520 - 160 z / 1400; under: to 700 at -1380).
  SM_OceanStack_C     the same standing on the shore (the Spouting Horn's): its skirt only 1.5 m under the sea.
  SM_OceanHeadland_A  Siren's Hollow's headland: a rock mass round its 30 m hall, origin at the hall's floor on its middle,
                      38 m round (an oval, 0.95 across Y), 45 m high, its sea cliffs bedded and notched at the sea (20.6 m
                      over the floor), its top rounding over; a skirt 5 m under the floor.
  SM_OceanReefMound_A a reef mound (the Pearl Cave's rooms): 10 m round, 10 m high over its foot, lumped with coral heads
                      grown into it, a skirt 3 m under. Scaled to each room.
  SM_OceanReefMound_B the same lower (6 m) and broader-lumped: reef rubble heaped over a buried room or passage.
  SM_OceanDykeTower_A a Long Dyke stump: 8 m square of dressed limestone in 80 cm courses (stones 1.1-2 m long, the joints
                      broken course to course, each face pillowed, arrises worn), 32 m from its top (the origin, at the
                      middle of its top) down into the sea floor; the top worn, its edge rounded.
  SM_OceanGullCliff_A the Gullery: a sea-bird crag 26 m across (Y), its front (+X) stepping back in five beds whose tops
                      are the ledges (at 3, 7, 11, 15, 19 m; their faces at x -80, -200, -320, -440, -560, -680), its top
                      rounding back, its back falling to the ground 16 m behind; origin at the middle of its front foot.
  SM_OceanAditCut_A   a side of the open cut before it: granite 9 m long, 3 m thick, 16 m tall (scaled to the ground).
  SM_OceanAditFace_A  the Saltkin Mine's headwall: a granite face 16 m across (Y), 16 m tall, cut back 5 m into the slope
                      (-X), jointed; the drift's opening at its foot 5.4 m wide, 4.8 m tall through it. Origin at the
                      opening's floor in the face's plane, +X out of the face.
"""
import math
import os
import random
import sys

import unreal

_ART = os.path.dirname(os.path.abspath(__file__)) if "__file__" in globals() else r"C:\Dev\Wildreach\Tools\art"
if not os.path.isdir(_ART):
    _ART = r"C:\Dev\Wildreach\Tools\art"
ONLY = [n.strip() for n in os.environ.get("WR_OCEAN", "").split(",") if n.strip()]
# make_meshes.py makes every mesh it has when imported unless WR_MESHES names some: name none of them.
_keep = os.environ.get("WR_MESHES")
os.environ["WR_MESHES"] = "-ocean-"
sys.path.insert(0, _ART)
sys.dont_write_bytecode = True
import make_meshes as mm  # noqa: E402
if _keep is None:
    del os.environ["WR_MESHES"]
else:
    os.environ["WR_MESHES"] = _keep

Raw, fbm, smooth, save, boolean = mm.Raw, mm.fbm, mm.smooth, mm.save, mm.boolean
GS, opts, xf = mm.GS, mm.opts, mm.xf
SUB = unreal.GeometryScriptBooleanOperation.SUBTRACT
PI = math.pi


def want(key):
    return not ONLY or key in ONLY


def run(key, fn, *args):
    if want(key):
        try:
            fn(*args)
        except Exception as e:
            import traceback
            unreal.log_error(f"[Wildreach] ocean mesh {args[0] if args else key} failed: {e}\n{traceback.format_exc()}")


def h01(*a):
    n = 0x9E3779B1
    for v in a:
        n = ((n ^ (int(v) & 0xFFFFFFFF)) * 0x85EBCA6B) & 0xFFFFFFFF
        n ^= n >> 13
    n = (n * 0xC2B2AE35) & 0xFFFFFFFF
    n ^= n >> 16
    return (n & 0xFFFF) / 65535.0


# ================================================================================================ coloured rock
# (look round 3: the kit's rock pattern drew the stacks as smooth clay. The made rock now carries its own colour per
# vertex, drawn in the caves' M_CaveRock (WROceanScenery OcGenRock): the MW rock's grain and bumps over it, the colour
# and roughness from the mesh (RGB linear, A roughness): beds, darker joints and clefts, the wet and the weed at the tide,
# whitewash run down from the ledges and the top, lichen.)

def save_coloured(raw, cols, name, nanite=True):
    m = raw.mesh()
    lst = unreal.GeometryScript_List.convert_array_to_color_list([unreal.LinearColor(*c) for c in cols])
    unreal.GeometryScript_VertexColors.set_mesh_per_vertex_colors(m, lst)
    save(m, name, nanite)


def mix(a, b, t):
    t = max(0.0, min(1.0, t))
    return tuple(a[k] + (b[k] - a[k]) * t for k in range(len(a)))


class CRaw(Raw):
    """A Raw whose points each carry a colour (the colour set in cur when the point is made)."""

    def __init__(self):
        Raw.__init__(self)
        self.cols, self.cur = [], (0.6, 0.58, 0.5, 0.9)

    def pt(self, p):
        self.cols.append(self.cur)
        return Raw.pt(self, p)


# (the albedo itself: M_OceanRock draws the colour with the MW rock's grain about it, near 1x)
LIME_LO, LIME_HI = (0.46, 0.44, 0.38, 0.92), (0.62, 0.59, 0.51, 0.9)
WEED, BARNACLE, GUANO, LICHEN = (0.07, 0.075, 0.04, 0.6), (0.44, 0.43, 0.38, 0.95), (0.88, 0.88, 0.84, 0.95), (0.6, 0.42, 0.12, 0.95)
ISLE_LO, ISLE_HI = (0.13, 0.14, 0.12, 0.55), (0.21, 0.21, 0.19, 0.6)


def rock_colours(raw, rings, zs, seed, palette="lime", sea_z=0.0, guano=True):
    """A colour for every point of a column of rings (rings[i][j], row i at height zs[i]); the points not in a ring (the
    crown, the bottom fan) take the nearest ring's top or bottom colour."""
    rnd = random.Random(seed + 501)
    nr, na = len(rings), len(rings[0])
    R = [[math.hypot(raw.pts[k][0], raw.pts[k][1]) for k in ring] for ring in rings]
    lo, hi = (LIME_LO, LIME_HI) if palette == "lime" else (ISLE_LO, ISLE_HI)
    zmax = max(raw.pts[k][2] for k in rings[-1])
    # the whitewash: streaks from heads on the ledges and the top, broken, fading
    G = [[0.0] * na for _ in range(nr)]
    if guano:
        heads = []
        for i in range(2, nr - 1):
            if zs[i] - sea_z < 250.0:
                continue
            for j in range(0, na, 2):
                lip = R[i][j] - R[i + 1][j]                       # (the face above set back: this is a ledge's edge)
                top = zs[i] > zmax - 120.0
                if (lip > 14.0 and h01(i, j, seed, 1) < 0.16) or (top and h01(i, j, seed, 2) < 0.22):
                    heads.append((i, j))
        rnd.shuffle(heads)
        for (ih, jh) in heads[:70]:
            depth = rnd.uniform(120.0, 700.0) * (1.4 if zs[ih] > zmax - 120.0 else 1.0)
            w0 = rnd.uniform(0.6, 2.4)
            i = ih
            while i > 0 and zs[ih] - zs[i] < depth:
                t = (zs[ih] - zs[i]) / depth
                brk = 0.5 + 0.5 * fbm(jh * 0.37, zs[i] / 90.0, 0.0, seed + ih)     # (gaps: the run broken)
                val = (1.0 - t) ** 1.6 * (1.0 if brk > 0.32 else 0.15)
                w = w0 * (1.0 - 0.6 * t) + 0.3
                for dj in range(-int(w) - 1, int(w) + 2):
                    f = max(0.0, 1.0 - abs(dj) / (w + 0.5))
                    j = (jh + dj) % na
                    G[i][j] = max(G[i][j], val * f)
                i -= 1
            # (the ledge itself white round the head)
            for dj in range(-3, 4):
                G[ih][(jh + dj) % na] = max(G[ih][(jh + dj) % na], 0.85 * (1.0 - abs(dj) / 4.0))
    cols = [None] * len(raw.pts)
    for i in range(nr):
        z = zs[i]
        for j in range(na):
            k = rings[i][j]
            p = raw.pts[k]
            th = 2 * PI * j / na
            bed = 0.5 + 0.5 * math.sin(p[2] / 47.0 + 1.3 * fbm(math.cos(th) * 2.0, math.sin(th) * 2.0, p[2] / 600.0, seed + 11))
            n1 = fbm(p[0] / 380.0, p[1] / 380.0, p[2] / 380.0, seed + 12)
            c = mix(lo, hi, 0.25 + 0.5 * bed + 0.35 * n1)
            # joints and clefts darker (the face here set back from its neighbours)
            avg = (R[i][(j - 2) % na] + R[i][(j + 2) % na] + R[max(0, i - 1)][j] + R[min(nr - 1, i + 1)][j]) * 0.25
            cav = max(0.0, min(1.0, (avg - R[i][j]) / 22.0))
            c = tuple(c[m] * (1.0 - 0.5 * cav) for m in range(3)) + (c[3],)
            dz = p[2] - sea_z
            # wet and greener under the tide's reach; the weed and barnacle band over it, its top ragged
            wet = smooth(60.0, -90.0, dz)
            c = mix(c, (c[0] * 0.55, c[1] * 0.6, c[2] * 0.55, 0.5), wet)
            # (deeper, grown over dark: pale rock under clear water read as a pale slab round the stack)
            c = mix(c, (0.09, 0.11, 0.075, 0.55), 0.85 * smooth(-150.0, -450.0, dz))
            band_top = 150.0 + 70.0 * fbm(math.cos(th) * 4.0, math.sin(th) * 4.0, 0.0, seed + 13)
            if -150.0 < dz < band_top:
                wb = smooth(-150.0, -100.0, dz) * (1.0 - smooth(band_top - 40.0, band_top, dz))
                c = mix(c, WEED, 0.9 * wb)
                if dz > band_top - 90.0 and fbm(p[0] / 18.0, p[1] / 18.0, p[2] / 18.0, seed + 14) > 0.15:
                    c = mix(c, BARNACLE, 0.75)
            # lichen up the dry faces (orange-gold, sparse)
            if palette == "lime" and dz > 400.0:
                lk = smooth(0.35, 0.6, fbm(p[0] / 140.0, p[1] / 140.0, p[2] / 140.0, seed + 15))
                c = mix(c, LICHEN, 0.55 * lk)
            g = G[i][j] * (0.65 + 0.35 * (0.5 + 0.5 * fbm(p[0] / 40.0, p[1] / 40.0, p[2] / 40.0, seed + 16)))
            c = mix(c, GUANO, g)
            cols[k] = c
    # the rest (crown, fans): the top ring's mean or the bottom's
    top_c = cols[rings[-1][0]]
    for k in range(len(raw.pts)):
        if cols[k] is None:
            p = raw.pts[k]
            if p[2] > zs[-1] - 30.0:
                c = mix(lo, hi, 0.5 + 0.4 * fbm(p[0] / 200.0, p[1] / 200.0, 0.0, seed + 17))
                if guano and fbm(p[0] / 160.0, p[1] / 160.0, 1.0, seed + 18) > 0.0:
                    c = mix(c, GUANO, 0.7)
                cols[k] = c
            else:
                cols[k] = mix(lo, WEED, 0.5)
    return cols


# ================================================================================================ the rock's material

def ocean_rock_material():
    """M_OceanRock: the made rock's own colour (vertex RGB, linear; A roughness) with the MW rock's grain over it at two
    scales projected from three sides in world space, and its bumps (the caves' M_CaveRock darkened it to a quarter:
    its colour times the grain's dark luminance)."""
    mel, eal = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary
    path = "/Game/Art/Gen/M_OceanRock"
    if eal.does_asset_exist(path):
        m = unreal.load_asset(path)
        mel.delete_all_material_expressions(m)
    else:
        m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_OceanRock", "/Game/Art/Gen", unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("tangent_space_normal", False)
    for u in (unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES, unreal.MaterialUsage.MATUSAGE_NANITE):
        try:
            mel.set_material_usage(m, u)
        except Exception:
            pass
    mw = "/Game/MWLandscapeAutoMaterial/Textures/Ground/"
    k = [0]

    def ex(cls, **props):
        k[0] += 1
        e = mel.create_material_expression(m, cls, -1800 + (k[0] % 10) * 180, (k[0] // 10) * 150)
        for a, v in props.items():
            e.set_editor_property(a, v)
        return e

    def ln(a, b, pin="", out=""):
        mel.connect_material_expressions(a, out, b, pin)

    def op(cls, a, b=None, **c):
        e = ex(cls, **c)
        if a is not None:
            ln(a, e, "A")
        if b is not None:
            ln(b, e, "B")
        return e

    mulk = lambda a, kk: op(unreal.MaterialExpressionMultiply, a, const_b=kk)
    mul = lambda a, b: op(unreal.MaterialExpressionMultiply, a, b)
    add = lambda a, b: op(unreal.MaterialExpressionAdd, a, b)

    def msk(src, chans, out=""):
        e = ex(unreal.MaterialExpressionComponentMask, r="r" in chans, g="g" in chans, b="b" in chans, a="a" in chans)
        ln(src, e, "", out)
        return e

    def app(a, b):
        return op(unreal.MaterialExpressionAppendVector, a, b)

    def tex(name, uv, normal=False):
        t = unreal.load_asset(mw + name)
        e = ex(unreal.MaterialExpressionTextureSample, texture=t, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL if normal else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR,
               sampler_source=unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
        ln(uv, e, "UVs")
        return e
    wp = ex(unreal.MaterialExpressionWorldPosition)
    n = ex(unreal.MaterialExpressionVertexNormalWS)
    an = ex(unreal.MaterialExpressionAbs)
    ln(n, an)
    p4 = mul(mul(an, an), mul(an, an))
    w = op(unreal.MaterialExpressionDivide, p4, add(add(msk(p4, "r"), msk(p4, "g")), msk(p4, "b")))
    x, y, z = msk(wp, "r"), msk(wp, "g"), msk(wp, "b")

    def uvs(cm):
        return mulk(app(y, z), 1.0 / cm), mulk(app(x, z), 1.0 / cm), mulk(app(x, y), 1.0 / cm)

    def tri(name, u):
        a, b, c = [tex(name, q) for q in u]
        return add(add(mul(a, msk(w, "r")), mul(b, msk(w, "g"))), mul(c, msk(w, "b")))

    def bump(name, u, s):
        a, b, c = [msk(tex(name, q, True), "rg") for q in u]
        zero = ex(unreal.MaterialExpressionConstant, r=0.0)
        vx = app(zero, a)
        vy = app(app(msk(b, "r"), zero), msk(b, "g"))
        vz = app(c, zero)
        return mulk(add(add(mul(vx, msk(w, "r")), mul(vy, msk(w, "g"))), mul(vz, msk(w, "b"))), s)
    big, small = uvs(300.0), uvs(90.0)
    grain = op(unreal.MaterialExpressionLinearInterpolate, tri("TEX_MWAM_Rock_col", big), tri("TEX_MWAM_Rock_col", small), const_a=0.0)
    alpha = ex(unreal.MaterialExpressionConstant, r=0.45)
    ln(alpha, grain, "Alpha")
    lum = ex(unreal.MaterialExpressionDotProduct)
    ln(grain, lum, "A")
    ln(ex(unreal.MaterialExpressionConstant3Vector, constant=unreal.LinearColor(0.3, 0.59, 0.11, 1.0)), lum, "B")
    # (the grain's own luminance runs about 0.15-0.4: a factor about 1 round it)
    fac = ex(unreal.MaterialExpressionClamp, min_default=0.55, max_default=1.35)
    ln(op(unreal.MaterialExpressionAdd, mulk(lum, 2.2), const_b=0.35), fac)
    vc = ex(unreal.MaterialExpressionVertexColor)
    base = mul(msk(vc, "rgb"), fac)
    va = ex(unreal.MaterialExpressionComponentMask, r=True)
    ln(vc, va, "", "A")
    rough = op(unreal.MaterialExpressionLinearInterpolate, None, None, const_a=0.55, const_b=1.0)
    ln(va, rough, "Alpha")
    nrm = ex(unreal.MaterialExpressionNormalize)
    ln(add(add(n, bump("TEX_MWAM_Rock_nrm", big, 1.0)), bump("TEX_MWAM_Rock_nrm", small, 0.55)), nrm, "VectorInput")
    mel.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(nrm, "", unreal.MaterialProperty.MP_NORMAL)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    unreal.log(f"[Wildreach] built M_OceanRock ({k[0]} expressions)")


# ================================================================================================ bedded rock

def beds(rnd, z0, z1, tmin, tmax):
    """Bed boundaries from z0 up past z1, each bed (bottom, top, hardness -1..1)."""
    out, z = [], z0
    while z < z1:
        t = rnd.uniform(tmin, tmax)
        out.append((z, z + t, rnd.uniform(-1.0, 1.0)))
        z += t
    return out


def bed_relief(z, bs, amp, groove=9.0, th=0.0, seed=0):
    """How far (cm) a bedded face stands out at z: a hard bed proud, a soft one weathered back, a bedding plane's groove
    where two meet (each bed's line wandering a little round the rock: th)."""
    wob = 18.0 * fbm(th * 1.3, z / 900.0, 0.0, seed + 71)
    zz = z + wob
    lo, hi = 0, len(bs) - 1
    while lo < hi:
        mid = (lo + hi) // 2
        if bs[mid][1] < zz:
            lo = mid + 1
        else:
            hi = mid
    b0, b1, hard = bs[lo]
    e = min(zz - b0, b1 - zz)
    d = hard * amp
    if e < 14.0:
        d -= groove * (1.0 - e / 14.0) + abs(hard) * amp * (1.0 - e / 14.0) * 0.6
    return d


def column(raw, zs, na, r_at, ex=1.0, ey=1.0, z_at=None, bottom=True):
    """Rings of points round Z at heights zs (na round, radius r_at(th, z), squashed to an oval ex x ey; z_at(th, z) a
    column's own height, for a ragged top). Faces out; the bottom ring closed by a fan facing down. Returns the rings."""
    rings = []
    for z in zs:
        ring = []
        for j in range(na):
            th = 2 * PI * j / na
            r = r_at(th, z)
            zz = z_at(th, z) if z_at else z
            ring.append(raw.pt((math.cos(th) * r * ex, math.sin(th) * r * ey, zz)))
        rings.append(ring)
    raw.grid(rings, lambda p: (p[0], p[1], 0.0))
    if bottom:
        raw.fan(rings[0], (0.0, 0.0, zs[0] - 10.0), (0.0, 0.0, -1.0))
    return rings


def crown(raw, top_ring, centre_z, rise, seed, steps=(0.78, 0.5, 0.24)):
    """Closes a column's top: rings stepping in from its top ring to a middle point, risen `rise` and roughened."""
    prev = top_ring
    pts = [raw.pts[k] for k in top_ring]
    for f in steps:
        ring = []
        for p in pts:
            x, y = p[0] * f, p[1] * f
            z = p[2] * f + centre_z * (1.0 - f) + rise * (1.0 - f * f) + 18.0 * fbm(x / 240.0, y / 240.0, 3.0, seed + 41) + 6.0 * fbm(x / 60.0, y / 60.0, 1.0, seed + 42)
            ring.append(raw.pt((x, y, z)))
        rows = [prev, ring]
        raw.grid(rows, lambda q: (0.0, 0.0, 1.0))
        prev = ring
    raw.fan(prev, (0.0, 0.0, centre_z + rise + 10.0 * fbm(0.0, 0.0, 5.0, seed + 43)), (0.0, 0.0, 1.0))


def rows_from(z0, z1, fine_lo, fine_hi, step, fine):
    zs, z = [], z0
    while z < z1:
        zs.append(z)
        z += fine if fine_lo <= z <= fine_hi else step
    zs.append(z1)
    return zs


def stack_rock(rnd, seed, base_r, z0, z1, notch_z, notch_d, lobes, joints, bed_amp, tmin, tmax, faces=0, extra=None, seaward=False):
    """The radius of a bedded limestone stack at (th, z): its profile base_r(z), lobed, bedded, notched at the tide's
    reach (notch_z; seaward: only on the faces toward +X), split by vertical joints, roughened. faces > 0 (look round 2:
    round in plan it read as a lathe-turned drum): a jointed polygon of that many faces, each face's beds standing out
    or set back on their own (blocky ledges, overhangs), clefts opened down its corners. extra(th, z): more cut in."""
    bs = beds(rnd, z0 - 50, z1 + 200, tmin, tmax)
    corners = []
    if faces:
        a = rnd.uniform(0, 2 * PI)
        steps = [rnd.uniform(0.6, 1.4) for _ in range(faces)]
        tot = sum(steps)
        for st_ in steps:
            corners.append(a % (2 * PI))
            a += 2 * PI * st_ / tot
        corners.sort()

    def poly(th, z):
        if not corners:
            return 1.0, 0.0, 0
        n = len(corners)
        k = 0
        while k + 1 < n and corners[k + 1] <= th:
            k += 1
        if th < corners[0]:
            k = n - 1
        a0, a1 = corners[k], corners[(k + 1) % n] + (2 * PI if k == n - 1 else 0.0)
        t = th if th >= a0 else th + 2 * PI
        half = (a1 - a0) * 0.5
        m = a0 + half
        f = math.cos(half) / max(0.2, math.cos(t - m))
        dc = min(t - a0, a1 - t)
        bi = int((z + 6000.0) // (tmin + tmax) * 2.0)
        return f / ((1.0 + math.cos(half)) * 0.5), dc, k * 131 + bi
    jts = []
    for _ in range(joints):
        a = rnd.uniform(0, 2 * PI)
        jts.append((a, rnd.uniform(0.03, 0.065), rnd.uniform(45.0, 110.0), rnd.uniform(z0 * 0.2, z1 * 0.3), rnd.uniform(z1 * 0.55, z1 * 1.05)))

    def r_at(th, z):
        r = base_r(z)
        ct, st = math.cos(th), math.sin(th)
        pf, dc, key = poly(th % (2 * PI), z)
        r *= pf * (1.0 + lobes * fbm(ct * 1.3, st * 1.3, z / 2200.0, seed + 1))
        if corners:
            r += 34.0 * (h01(key, seed, 9) - 0.5) * 2.0                        # the beds blocky, face by face
            if dc < 0.06 and z > notch_z - 200.0:
                r -= 75.0 * (1.0 - dc / 0.06) ** 1.3                          # a cleft down each corner
        r += bed_relief(z, bs, bed_amp, th=th, seed=seed)
        if extra:
            r -= extra(th, z)
        dz = z - notch_z
        if -300.0 < dz < 420.0 and (not seaward or ct > -0.3):
            # the wave-cut notch (deepest a hand over the mean tide), the visor of harder rock left over it
            sea = smooth(-0.3, 0.45, ct) if seaward else 1.0
            r -= sea * notch_d * math.exp(-((dz - 40.0) / 105.0) ** 2) * (0.7 + 0.3 * (0.5 + 0.5 * fbm(ct * 3.0, st * 3.0, 0.0, seed + 3)))
            r += 0.25 * sea * notch_d * math.exp(-((dz - 260.0) / 60.0) ** 2)
        for (ja, jw, jd, jz0, jz1) in jts:
            d = abs((th - ja + PI) % (2 * PI) - PI)
            if d < jw and jz0 < z < jz1:
                r -= jd * (1.0 - d / jw) ** 1.4 * smooth(jz0, jz0 + 200.0, z) * (1.0 - smooth(jz1 - 200.0, jz1, z))
        rr = max(r, 50.0)
        r += 26.0 * fbm(ct * rr / 520.0, st * rr / 520.0, z / 520.0, seed + 6) + 9.0 * fbm(ct * rr / 130.0, st * rr / 130.0, z / 130.0, seed + 5)
        if dz < -150.0:
            # under the water: rougher, pitted by the borers
            r += 7.0 * fbm(ct * rr / 45.0, st * rr / 45.0, z / 45.0, seed + 8)
        return r
    return r_at


def stack_a(name, seed):
    rnd = random.Random(seed)
    above, below = 6940.0, 2500.0

    def base_r(z):
        if z >= -360.0:
            return 1500.0 - 600.0 * (z + 360.0) / 7300.0
        return 1500.0 + 200.0 * smooth(-360.0, -below, z)
    def groove(th, z):
        # the keeper's stair (WROceanScenery BeaconStack: step k at angle pi + 5pi T, 2 m + 67.4 m T over the sea, in the
        # mesh's own frame): a ledge 1.5 m deep cut back into the rock, 2.7 m of headroom over each tread
        u = (th - PI) % (2 * PI)
        zh0 = 200.0 + 6740.0 * u / (5 * PI)
        k = round((z - zh0 - 120.0) / 2696.0)
        zh = zh0 + k * 2696.0
        if zh < 150.0 or zh > above - 50.0:
            return 0.0
        dz = z - zh
        return 150.0 * smooth(-40.0, -5.0, dz) * (1.0 - smooth(250.0, 290.0, dz))
    r_at = stack_rock(rnd, seed, base_r, -below, above, 0.0, 140.0, 0.03, 7, 16.0, 60.0, 170.0, faces=8, extra=groove, seaward=True)
    zs = rows_from(-below, above - 40.0, -320.0, 480.0, 36.0, 20.0)
    zs += [above - 15.0, above]
    raw = Raw()

    def r_top(th, z):
        r = r_at(th, z)
        return r - 25.0 * smooth(above - 60.0, above, z)       # the summit's edge worn round
    rings = column(raw, zs, 160, r_top)
    crown(raw, rings[-1], above, 8.0, seed, steps=(0.85, 0.6, 0.35, 0.12))
    save_coloured(raw, rock_colours(raw, rings, zs, seed), name)


def stack_b(name, seed, below=3000.0, palette="lime"):
    rnd = random.Random(seed)
    above = 1400.0

    def base_r(z):
        if z >= 0.0:
            return 520.0 - 160.0 * z / 1400.0
        return 520.0 + 180.0 * smooth(0.0, -1380.0, z) + 60.0 * smooth(-1380.0, -below, z)
    r_at = stack_rock(rnd, seed, base_r, -below, above, 0.0, 95.0, 0.05, 5, 12.0, 45.0, 140.0, faces=7, seaward=True)

    def z_top(th, z):
        # the top broken in steps: whole beds lost round part of it
        if z < above - 420.0:
            return z
        u = 0.5 + 0.5 * fbm(math.cos(th) * 1.1, math.sin(th) * 1.1, 7.0, seed + 21)
        cut = above - 380.0 * smooth(0.45, 0.85, u) - 90.0 * h01(int(th / (2 * PI) * 9.0), seed, 3)
        return min(z, cut)
    zs = rows_from(-below, above, -300.0, 460.0, 40.0, 18.0)
    raw = Raw()
    rings = column(raw, zs, 112, r_at, z_at=z_top)
    crown(raw, rings[-1], above - 160.0, 40.0, seed, steps=(0.8, 0.5, 0.2))
    save_coloured(raw, rock_colours(raw, rings, zs, seed, palette, guano=palette == "lime"), name)


def headland(name, seed):
    """Siren's Hollow's headland. Its plan only ever bulges out from a 36 m core (its hall is 30 m round inside it):
    buttresses and stacks half-free of it, clefts between; its top a broken skyline of knolls (round 2: a round,
    lobed-in drum read as a cake)."""
    rnd = random.Random(seed)
    R, top, below, sea = 3600.0, 4500.0, 500.0, 2060.0

    def base_r(z):
        if z < 3900.0:
            return R + 120.0 * (1.0 - z / 3900.0)
        t = (z - 3900.0) / (top - 3900.0)
        return R * max(0.04, (1.0 - t ** 2.4)) ** 0.5
    inner = stack_rock(rnd, seed, base_r, -below, top, sea, 180.0, 0.0, 12, 26.0, 70.0, 210.0)

    def r_at(th, z):
        ct, st = math.cos(th), math.sin(th)
        # buttresses: outward-only lobes, sharper at a few bearings, fading toward the crown
        b = max(0.0, fbm(ct * 1.6, st * 1.6, z / 4000.0, seed + 31)) * 1.8
        b = b ** 1.4 * 1100.0 + max(0.0, fbm(ct * 4.5, st * 4.5, z / 1500.0, seed + 32)) * 260.0
        return inner(th, z) + b * (1.0 - smooth(3600.0, 4400.0, z))

    def z_top(th, z):
        # the cliff's edge and crown: knolls and saddles round it, the cliff lower where a saddle comes down to it
        u = 0.5 + 0.5 * fbm(math.cos(th) * 2.6, math.sin(th) * 2.6, 3.0, seed + 33)
        edge = 2900.0 + 1000.0 * u
        if z <= edge:
            return z
        return edge + (z - edge) * (0.35 + 0.9 * u)
    zs = rows_from(-below, top - 30.0, sea - 320.0, sea + 480.0, 55.0, 24.0)
    raw = Raw()
    rings = column(raw, zs, 168, r_at, 1.0, 0.95, z_at=z_top)
    crown(raw, rings[-1], top * 0.92, 60.0, seed, steps=(0.7, 0.4, 0.15))
    save(raw.mesh(), name, True)


def reef_mound(name, seed, H, lump):
    rnd = random.Random(seed)
    R, below = 1000.0, 300.0
    heads = [(rnd.uniform(0, 2 * PI), rnd.uniform(0.05, 0.85), rnd.uniform(120.0, 260.0), rnd.uniform(60.0, 160.0)) for _ in range(22)]

    def r_at(th, z):
        t = max(0.0, z) / H
        r = R * (1.0 - min(1.0, t) ** 2.2) ** 0.55 if z >= 0.0 else R * (1.0 + 0.06 * min(1.0, -z / below))
        ct, st = math.cos(th), math.sin(th)
        # coral heads grown into it: rounded lumps standing out of its flanks
        for (a, zt, w, amp) in heads:
            d = abs((th - a + PI) % (2 * PI) - PI) * max(r, 200.0)
            dz = z - zt * H
            r += amp * math.exp(-(d * d + dz * dz) / (w * w))
        rr = max(r, 60.0)
        r += lump * fbm(ct * rr / 330.0, st * rr / 330.0, z / 330.0, seed + 2) + 0.35 * lump * fbm(ct * rr / 90.0, st * rr / 90.0, z / 90.0, seed + 3)
        # the brain-coral grooves and the polyps' pits: fine ridges
        r += 6.0 * math.sin((ct * rr + z * 0.7) / 22.0 + 4.0 * fbm(ct * rr / 160.0, st * rr / 160.0, z / 160.0, seed + 4))
        return max(r, 20.0)
    zs = rows_from(-below, H * 0.97, 0.0, 0.0, 30.0, 30.0)
    raw = Raw()
    # (no bottom: laid over a buried room its flat underside was the room's ceiling, the Archive's and the Air Dome's)
    rings = column(raw, zs, 120, r_at, bottom=False)
    crown(raw, rings[-1], H, 10.0, seed, steps=(0.6, 0.3))
    save(raw.mesh(), name, True)


# ================================================================================================ dressed stone

def stone(raw, c, half, axes=None, e=0.3, nu=8, nv=16, disp=None):
    """A rounded block (a superellipsoid: e small = boxy, 1 = an ellipsoid) at c, half sizes along axes (void_meshes')."""
    ax = axes or ((1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0))
    sgnpow = lambda v, p: math.copysign(abs(v) ** p, v)
    rings = []
    for i in range(1, nu):
        lat = -PI / 2 + PI * i / nu
        ring = []
        for j in range(nv):
            lon = 2 * PI * j / nv
            l3 = (half[0] * sgnpow(math.cos(lat), e) * sgnpow(math.cos(lon), e), half[1] * sgnpow(math.cos(lat), e) * sgnpow(math.sin(lon), e), half[2] * sgnpow(math.sin(lat), e))
            off = mm.v_add(mm.v_add(mm.v_mul(ax[0], l3[0]), mm.v_mul(ax[1], l3[1])), mm.v_mul(ax[2], l3[2]))
            p = mm.v_add(c, off)
            if disp:
                p = mm.v_add(p, mm.v_mul(mm.v_norm(off), disp(p)))
            ring.append(raw.pt(p))
        rings.append(ring)
    raw.grid(rings, lambda q: mm.v_sub(q, c))
    raw.fan(rings[0], mm.v_sub(c, mm.v_mul(ax[2], half[2])), mm.v_mul(ax[2], -1.0))
    raw.fan(rings[-1], mm.v_add(c, mm.v_mul(ax[2], half[2])), ax[2])


def dyke_tower(name, seed, broken=False, wet_from=-500.0, pale=False):
    """An 8 m square stump of dressed limestone laid stone by stone (round 2: its joints cut 3 cm into one surface were
    lost under the rock texture, a plain box again): 80 cm courses of stones 1.1-2 m long and 45 cm deep, each a little
    off true, its arrises worn round, the joints broken course to course and the corners bonded (each course's corner
    stone runs past the end of the face's alternately), on a core set back 6 cm (the joints show dark). 32 m from its
    top (z 0, the middle of its top) down into the sea floor, the top course the coping."""
    rnd = random.Random(seed)
    half, H, c, deep = 400.0, 3200.0, 80.0, 45.0
    raw = CRaw()
    raw.cur = (0.3, 0.28, 0.25, 0.95) if pale else (0.18, 0.17, 0.15, 0.95)   # (the core: dark in the joints)
    # the core: a box set back behind the stones' faces
    core = half - 6.0
    cz0, cz1 = -H, -4.0 - (3 * c if broken else 0.0)
    ids = [raw.pt((sx * core, sy * core, z)) for z in (cz0, cz1) for (sx, sy) in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    for a, b, cc, d, out in ((0, 1, 2, 3, (0, 0, -1)), (4, 5, 6, 7, (0, 0, 1)), (0, 1, 5, 4, (0, -1, 0)), (1, 2, 6, 5, (1, 0, 0)), (2, 3, 7, 6, (0, 1, 0)), (3, 0, 4, 7, (-1, 0, 0))):
        raw.face(ids[a], ids[b], ids[cc], out)
        raw.face(ids[a], ids[cc], ids[d], out)
    courses = int(H / c)
    for k in range(courses):
        z0 = -H + k * c
        top = k == courses - 1 and not broken
        for side in range(4):
            nx, ny = [(1, 0), (0, 1), (-1, 0), (0, -1)][side]
            tx, ty = -ny, nx
            # this face's run: from -half to +half along t, the corner stones alternately running past the corners
            run0 = -half - (deep if (k + side) % 2 == 0 else 0.0)
            run1 = half - (0.0 if (k + side) % 2 == 0 else deep)
            u = run0
            while u < run1 - 10.0:
                ln = rnd.uniform(110.0, 200.0)
                if run1 - (u + ln) < 60.0:
                    ln = run1 - u
                um = u + ln * 0.5
                if broken:
                    # (lost from the broken top: a ragged break line stepping down across each face, not stones picked out
                    # one by one, which left loose blocks sitting about the top like cushions)
                    brk = courses - 0.6 - 3.6 * (0.5 + 0.5 * math.sin(um / 260.0 + side * 1.9 + seed * 0.37)) * (0.55 + 0.45 * h01(side, seed, 4))
                    if k > brk + 0.35 * (h01(k, side * 977 + int(um), seed) - 0.5):
                        u += ln
                        continue
                centre_out = half - deep * 0.5 + rnd.uniform(-1.5, 1.5)
                cx = nx * centre_out + tx * um
                cy = ny * centre_out + ty * um
                hz = c * 0.5 - 1.2
                cz = z0 + c * 0.5
                yaw = math.degrees(math.atan2(ty, tx)) + rnd.uniform(-0.6, 0.6)
                ax = (mm.v_norm((tx, ty, 0.0)), mm.v_norm((nx, ny, 0.0)), (0.0, 0.0, 1.0))
                # (look round 3: each stone its own shade of the pale limestone, a few darker or greener, the lower courses
                # stained green-grey by the sea's spray, lichen on some high up, the top ones salt-whitened)
                hfrac = (z0 + H) / H
                tone = 0.82 + 0.26 * rnd.random() - (0.18 if rnd.random() < 0.08 else 0.0)
                cst = mix(LIME_LO, LIME_HI, rnd.random())
                cst = tuple(cst[m] * tone for m in range(3)) + (cst[3],)
                if pale:
                    # (round 6: the Dyke Head on the strand still read near black, its shadowed face most: wind-bleached
                    # limestone like the Pound's, pale over all its height; grey lichen rosettes and a few orange ones,
                    # a spray stain only over its last 4 m, dark and weedy only at its wet foot)
                    cst = mix((0.68, 0.66, 0.6, 0.92), (0.82, 0.8, 0.74, 0.9), rnd.random())
                    cst = tuple(cst[m] * (0.9 + 0.16 * rnd.random()) for m in range(3)) + (cst[3],)
                    lk = rnd.random()
                    if lk < 0.12:
                        cst = mix(cst, (0.52, 0.55, 0.5, 0.95), 0.5)
                    elif lk < 0.17:
                        cst = mix(cst, LICHEN, 0.4)
                    cst = mix(cst, (0.4, 0.41, 0.35, 0.8), 0.4 * smooth(wet_from + 400.0, wet_from - 100.0, z0 + c * 0.5))
                else:
                    cst = mix(cst, (0.28, 0.31, 0.25, 0.7), 0.55 * smooth(0.55, 0.2, hfrac))
                if not pale and hfrac > 0.7 and rnd.random() < 0.18:
                    cst = mix(cst, LICHEN, 0.45)
                if hfrac > 0.93:
                    cst = mix(cst, (0.8, 0.79, 0.75, 0.95), 0.35)
                # (look round 4: under the sea (its line 2-9 m under the top) dark with weed and wrack: pale stone half a
                # metre under a sunlit sea read as a bright turquoise band)
                cst = mix(cst, (0.08, 0.09, 0.055, 0.6), 0.9 * smooth(wet_from, wet_from - 450.0, z0 + c * 0.5))
                raw.cur = cst
                if top:
                    # the coping: worn, rounder, a little proud
                    stone(raw, (cx + nx * 3.0, cy + ny * 3.0, cz + 2.0), (ln * 0.5 - 1.5, deep * 0.5 + 3.0, hz + 2.0), ax, e=0.34, nu=6, nv=14,
                          disp=lambda p, s=k * 977 + int(um): 2.5 * fbm(p[0] / 40.0, p[1] / 40.0, p[2] / 40.0, seed + s % 97))
                else:
                    stone(raw, (cx, cy, cz), (ln * 0.5 - 1.5, deep * 0.5, hz), ax, e=0.2, nu=6, nv=14,
                          disp=lambda p, s=k * 977 + int(um): 1.6 * fbm(p[0] / 35.0, p[1] / 35.0, p[2] / 35.0, seed + s % 97) + 0.8 * fbm(p[0] / 9.0, p[1] / 9.0, p[2] / 9.0, seed + 5))
                u += ln
    # the top inside the coping: worn flags
    ftop = -2.0 - (3 * c if broken else 0.0)
    raw.cur = (0.36, 0.34, 0.3, 0.95)
    ring = [raw.pt((sx * (half - deep + 2.0), sy * (half - deep + 2.0), ftop)) for (sx, sy) in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    if broken:
        # the fallen top's rubble over its core: broken stones and spalls heaped toward the walls
        rr = random.Random(seed + 3)
        for _ in range(34):
            a, d = rr.uniform(0, 2 * PI), (half - deep) * math.sqrt(rr.uniform(0.05, 1.0))
            sz = rr.uniform(18.0, 52.0)
            yaw = rr.uniform(0, 2 * PI)
            ax = ((math.cos(yaw), math.sin(yaw), 0.0), (-math.sin(yaw), math.cos(yaw), 0.0), (0.0, 0.0, 1.0))
            raw.cur = mix(LIME_LO, LIME_HI, rr.random())
            stone(raw, (math.cos(a) * d, math.sin(a) * d, ftop + sz * 0.3 + 40.0 * (d / (half - deep)) ** 2), (sz, sz * rr.uniform(0.5, 0.9), sz * rr.uniform(0.35, 0.6)), ax, e=0.45, nu=5, nv=8,
                  disp=lambda p, s=rr.randrange(97): 3.0 * fbm(p[0] / 20.0, p[1] / 20.0, p[2] / 20.0, seed + s))
    raw.face(ring[0], ring[1], ring[2], (0, 0, 1))
    raw.face(ring[0], ring[2], ring[3], (0, 0, 1))
    save_coloured(raw, raw.cols, name)


# ================================================================================================ the gullery

def gull_cliff(name, seed):
    """A sea-bird crag standing on open ground: its front stepped back bed by bed, the beds' tops the ledges."""
    rnd = random.Random(seed)
    W, SINK = 2600.0, 300.0
    ledges = [300.0, 700.0, 1100.0, 1500.0, 1900.0]
    faces = [-80.0, -200.0, -320.0, -440.0, -560.0, -680.0]
    top_z, back_x = 2150.0, -1600.0
    ny_ = 110
    raw = Raw()
    slices = []
    for i in range(ny_ + 1):
        y = -W / 2 + W * i / ny_
        a = abs(y) / (W / 2)
        end = smooth(0.62, 1.0, a)
        hsc = 1.0 - 0.72 * end ** 1.25                       # the ends fall away
        pull = -260.0 * end ** 1.6
        wav = 45.0 * fbm(y / 600.0, 0.0, 0.0, seed + 1)     # the beds' lines undulate along it
        poly = []
        # the front, from under the ground up, bed by bed (a ledge's top a little out-tilted, its lip rounded)
        poly.append((faces[0] + pull, -SINK))
        for l, zl in enumerate(ledges):
            z = zl * hsc + wav + 70.0 * fbm(y / 380.0, l * 3.1, 0.0, seed + 11)
            if z > top_z * hsc - 120.0:
                break
            sh = 30.0 * fbm(y / 300.0, l * 2.3, 1.0, seed + 12)    # each bed's face standing out or set back along it
            xf0, xf1 = faces[l] + pull + sh, faces[l + 1] + pull + 30.0 * fbm(y / 300.0, (l + 1) * 2.3, 1.0, seed + 12)
            poly.append((xf0 + 10.0, z - 70.0))
            poly.append((xf0 + 35.0, z - 20.0))              # the lip, a little proud
            poly.append((xf0 + 20.0, z))
            poly.append((xf1 + 30.0, z + 6.0))              # the shelf, sloping back to the next face
            poly.append((xf1, z + 30.0))
        # the top rounding back, then the back down to the ground
        zt = top_z * hsc + 60.0 * fbm(y / 380.0, 1.0, 0.0, seed + 2)
        xl = poly[-1][0]
        for k in range(1, 7):
            t = k / 7.0
            poly.append((xl - 520.0 * t + pull * 0.2, poly[-1][1] + (zt - poly[-1][1]) * (1.0 - (1.0 - t) ** 2)))
        for k in range(1, 9):
            t = k / 9.0
            poly.append((xl - 520.0 + (back_x - (xl - 520.0)) * t, zt + (-SINK - zt) * (t ** 1.4)))
        # the bottom back to the front
        poly.append((faces[0] + pull - 300.0, -SINK - 20.0))
        # resample the polygon to an even spacing (every slice the same count, so the faces join slice to slice)
        L = [0.0]
        for k in range(1, len(poly)):
            L.append(L[-1] + math.hypot(poly[k][0] - poly[k - 1][0], poly[k][1] - poly[k - 1][1]))
        n = 360
        pts = []
        for m in range(n):
            s = L[-1] * m / n
            k = 1
            while k < len(L) - 1 and L[k] < s:
                k += 1
            f = (s - L[k - 1]) / max(1e-3, L[k] - L[k - 1])
            x = poly[k - 1][0] + (poly[k][0] - poly[k - 1][0]) * f
            z = poly[k - 1][1] + (poly[k][1] - poly[k - 1][1]) * f
            pts.append((x, z))
        slices.append((y, pts))
    rings = []
    for y, pts in slices:
        ring = []
        for (x, z) in pts:
            # rough: the face's own surface, the weathering's runnels down it
            d = 22.0 * fbm(y / 260.0, z / 260.0, x / 260.0, seed + 4) + 8.0 * fbm(y / 70.0, z / 70.0, x / 70.0, seed + 5)
            d -= 10.0 * max(0.0, math.sin(y / 85.0 + 3.0 * fbm(y / 300.0, z / 500.0, 0.0, seed + 6))) ** 6
            ring.append(raw.pt((x + d, y + 0.0, z + 0.3 * d)))
        rings.append(ring)
    n = len(rings[0])
    # faces: quad (slice i..i+1, point j..j+1); the outward hint from the profile's edge (it runs counter-clockwise in X-Z)
    for i in range(len(rings) - 1):
        _, pts = slices[i]
        for j in range(n):
            j2 = (j + 1) % n
            dx, dz = pts[j2][0] - pts[j][0], pts[j2][1] - pts[j][1]
            hint = (dz, 0.0, -dx)
            a, b, c, d = rings[i][j], rings[i][j2], rings[i + 1][j2], rings[i + 1][j]
            raw.face(a, b, c, hint)
            raw.face(a, c, d, hint)
    for idx, out in ((0, (0.0, -1.0, 0.0)), (len(rings) - 1, (0.0, 1.0, 0.0))):
        cx = sum(raw.pts[k][0] for k in rings[idx]) / n
        cz = sum(raw.pts[k][2] for k in rings[idx]) / n
        raw.fan(rings[idx], (cx, slices[idx][0], cz), out)
    # (look round 3: its whitewash was a skin of white ribbons that read as icicles, its lowest shelf in white squares)
    # The crag in its own colours (M_CaveRock): the beds, darker in the joints, the foot wet and weeded where the sea
    # comes in, the whitewash along the busiest ledges and run down under their lips in broken, fading streaks.
    ns, npf = len(slices), len(slices[0][1])
    G = [[0.0] * npf for _ in range(ns)]
    normals = []
    for i, (y, pts) in enumerate(slices):
        nl = []
        for j in range(npf):
            a_, b_ = pts[(j - 1) % npf], pts[(j + 1) % npf]
            dx, dz = b_[0] - a_[0], b_[1] - a_[1]
            ln = math.hypot(dx, dz) or 1.0
            nl.append((dz / ln, -dx / ln))
        normals.append(nl)
    # (look round 4: from any distance the lips' whitewash read as icing on every ledge. The birds keep to a few
    # colonies: patches along the lips with gaps between them, heaviest at the colonies, greyer; streaks only under them.)
    cr = random.Random(seed + 21)
    colonies = [(cr.uniform(-850.0, 850.0), cr.uniform(110.0, 240.0), cr.randrange(0, 5)) for _ in range(6)]

    def colony(y, z=None):
        best = 0.0
        for (yc, hw, lv) in colonies:
            near = max(0.0, 1.0 - abs(y - yc) / hw)
            if z is not None:
                near *= max(0.0, 1.0 - abs(z - (300.0 + lv * 400.0)) / 650.0)
            best = max(best, near)
        return best
    lips_of = []
    for i, (y, pts) in enumerate(slices):
        xl = max(q[0] for q in pts)
        busy = 0.5 + 0.5 * fbm(y / 420.0, 1.0, 0.0, seed + 33)
        lips = []
        for j in range(3, npf - 3):
            nx, nz = normals[i][j]
            if nz > 0.55 and pts[j][1] > 120.0 and pts[j][0] > xl - 700.0 and abs(y) < 950.0:
                s_ = 0.5 + 0.5 * fbm(y / 230.0, j / 6.0, 0.0, seed + 34)
                cn = colony(y, pts[j][1])
                G[i][j] = max(G[i][j], 0.6 * smooth(0.78 - 0.35 * cn, 0.95, s_) * (0.25 + 0.75 * cn))
                if normals[i][j - 2][0] > 0.5 and cn > 0.2:
                    lips.append(j)
        lips_of.append(lips)
    gr = random.Random(seed + 9)
    for st in range(160):
        i0 = gr.randrange(6, ns - 6)
        if not lips_of[i0]:
            continue
        j0 = gr.choice(lips_of[i0]) - 1
        steps = gr.randint(3, 13)
        w = gr.uniform(0.5, 2.0)
        drift = gr.uniform(-0.35, 0.35)
        for k in range(steps + 1):
            t = k / steps
            jj = j0 - k
            if jj < 0:
                break
            brk = 0.5 + 0.5 * fbm(i0 * 0.31, k * 0.47, 0.0, seed + st)
            val = 0.8 * (1.0 - t) ** 1.5 * (1.0 if brk > 0.3 else 0.1)
            hw = w * (1.0 - 0.55 * t) + 0.3
            ic = i0 + drift * k
            for di in range(-int(hw) - 2, int(hw) + 3):
                ii = int(round(ic)) + di
                if 0 <= ii < ns:
                    f = max(0.0, 1.0 - abs(ii - ic) / (hw + 0.5))
                    G[ii][jj] = max(G[ii][jj], val * f)
    cols = [None] * len(raw.pts)
    for i, (y, pts) in enumerate(slices):
        for j in range(npf):
            k = rings[i][j]
            q = raw.pts[k]
            bed = 0.5 + 0.5 * math.sin(q[2] / 52.0 + 1.2 * fbm(y / 500.0, q[2] / 700.0, 0.0, seed + 41))
            n1 = fbm(q[0] / 380.0, y / 380.0, q[2] / 380.0, seed + 42)
            c = mix(LIME_LO, LIME_HI, 0.25 + 0.5 * bed + 0.35 * n1)
            q0, q1 = pts[(j - 2) % npf], pts[(j + 2) % npf]
            nx, nz = normals[i][j]
            depth = ((q0[0] + q1[0]) * 0.5 - pts[j][0]) * nx + ((q0[1] + q1[1]) * 0.5 - pts[j][1]) * nz
            cav = max(0.0, min(1.0, depth / 15.0))
            c = tuple(c[m] * (1.0 - 0.45 * cav) for m in range(3)) + (c[3],)
            front = 1.0 if nx > 0.2 else 0.5
            wet = smooth(160.0, -20.0, q[2]) * front
            c = mix(c, (c[0] * 0.55, c[1] * 0.6, c[2] * 0.55, 0.5), wet)
            band_top = 60.0 + 60.0 * fbm(y / 200.0, 0.0, 0.0, seed + 43)
            if q[2] < band_top:
                c = mix(c, WEED, 0.85 * front * smooth(band_top, band_top - 60.0, q[2]))
            if q[2] > 400.0:
                c = mix(c, LICHEN, 0.5 * smooth(0.35, 0.6, fbm(q[0] / 140.0, y / 140.0, q[2] / 140.0, seed + 44)))
            # (look round 4: each shelf's top, pale stone in the noon sun, read as a white line under icing: the shelves
            # hold soil, thrift and old nest litter, dark, the stone showing through in places)
            if nz > 0.45 and q[2] > 100.0:
                shelf = smooth(0.45, 0.75, nz) * (0.55 + 0.45 * smooth(-0.3, 0.3, fbm(q[0] / 90.0, y / 90.0, 0.0, seed + 46)))
                soil = mix((0.17, 0.15, 0.1, 0.95), (0.2, 0.24, 0.11, 0.95), 0.5 + 0.5 * fbm(q[0] / 60.0, y / 60.0, 1.0, seed + 47))
                c = mix(c, soil, 0.85 * shelf)
            g = G[i][j] * (0.7 + 0.3 * (0.5 + 0.5 * fbm(q[0] / 40.0, y / 40.0, q[2] / 40.0, seed + 45)))
            cols[k] = mix(c, (0.7, 0.7, 0.66, 0.95), g)   # (greyer: old whitewash weathered)
    for k in range(len(raw.pts)):
        if cols[k] is None:
            cols[k] = mix(LIME_LO, LIME_HI, 0.5)
    save_coloured(raw, cols, name)
    marks = None
    # the nests: rough bowls of weed and sticks along the ledges (on the shelf itself, where it is wide enough)
    nraw = Raw()
    nr = random.Random(seed + 5)
    placed = 0
    for _ in range(400):
        if placed >= 26:
            break
        i = nr.randrange(8, len(slices) - 8)
        y, pts = slices[i]
        if abs(y) > 1050.0 or colony(y) < 0.25:
            continue
        xl = max(q[0] for q in pts)
        shelf = []
        n_ = len(pts)
        for j in range(n_):
            a_, b_ = pts[(j - 1) % n_], pts[(j + 1) % n_]
            dx, dz = b_[0] - a_[0], b_[1] - a_[1]
            ln = math.hypot(dx, dz) or 1.0
            if -dx / ln > 0.8 and pts[j][1] > 150.0 and pts[j][0] > xl - 700.0:
                shelf.append(j)
        if not shelf:
            continue
        j = nr.choice(shelf)
        q = raw.pts[rings[i][j]]
        r = nr.uniform(22.0, 34.0)
        h = r * nr.uniform(0.4, 0.55)
        cx, cy, cz = q[0] - nr.uniform(10.0, 40.0), q[1], q[2] - 4.0
        rs = [(1.0, 0.0), (0.96, 0.55), (0.78, 1.0), (0.5, 0.62)]
        ring_ids = []
        for (f, zf) in rs:
            ring = []
            for k in range(10):
                t = 2 * PI * k / 10
                jit = 1.0 + 0.3 * (h01(placed, k, int(zf * 10), seed) - 0.5) * 2.0   # (ragged: sticks and weed)
                ring.append(nraw.pt((cx + math.cos(t) * r * f * jit, cy + math.sin(t) * r * f * jit, cz + h * zf * jit)))
            ring_ids.append(ring)
        nraw.grid(ring_ids, lambda p, cx=cx, cy=cy, cz=cz: (p[0] - cx, p[1] - cy, (p[2] - cz) * 1.5))
        nraw.fan(ring_ids[-1], (cx, cy, cz + h * 0.35), (0.0, 0.0, 1.0))
        placed += 1
    if nraw.tris:
        save(nraw.mesh(), name + "_Nests", True)


# ================================================================================================ the mine's headwall

def granite_slab(raw, seed, W, H, D, SINK, end_lo, end_drop):
    """A slab of jointed granite W across (Y, centred), its front at X 0 facing +X, D deep, H over its foot (SINK under),
    its top ragged, its ends falling away from end_lo of its half-width by end_drop of its height."""
    NS, NR = max(24, int(W / 20.0)), 56
    rings, cs = [], []
    for i in range(NS + 1):
        y = -W / 2 + W * i / NS
        a = abs(y) / (W / 2)
        end = smooth(end_lo, 1.0, a)
        top = H * (1.0 - end_drop * end ** 1.4) + 90.0 * fbm(y / 300.0, 0.0, 0.0, seed + 1) + 35.0 * fbm(y / 90.0, 0.0, 0.0, seed + 2)
        front = -120.0 * end ** 1.5
        hx, hz = (D + front) / 2.0, (top + SINK) / 2.0
        cx, cz = -D + hx, -SINK + hz
        ring = []
        for j in range(NR):
            th = 2 * PI * j / NR
            ct, st = math.cos(th), math.sin(th)
            e = 6.0
            sx = math.copysign(abs(ct) ** (2 / e), ct)
            sz = math.copysign(abs(st) ** (2 / e), st)
            px, pz = cx + sx * hx, cz + sz * hz
            # jointed granite: sheeting joints across the face, blocks a little proud or back, drill-scored where cut
            blk = h01(int((pz + 400.0) // 150.0), int((y + 900.0) // 210.0), seed) - 0.5
            d = 30.0 * blk + 16.0 * fbm(y / 240.0, pz / 240.0, px / 240.0, seed + 3) + 6.0 * fbm(y / 60.0, pz / 60.0, px / 60.0, seed + 4)
            px += sx * d
            pz += max(0.0, sz) * d * 0.4
            ring.append(raw.pt((px, y, pz)))
        rings.append(ring)
        cs.append((cx, y, cz))

    def out_of(p):
        best = min(cs, key=lambda q: abs(q[1] - p[1]))
        return (p[0] - best[0], 0.0, p[2] - best[2])
    raw.grid(rings, out_of)
    raw.fan(rings[0], cs[0], (0.0, -1.0, 0.0))
    raw.fan(rings[-1], cs[-1], (0.0, 1.0, 0.0))


def adit_face(name, seed):
    """The Saltkin Mine's headwall: granite cut back square round the drift's portal (round 2: a slab whose ends fell
    to half its height read as a pale heart-shaped boulder). 16 m across, 16 m over the drift's floor, 5 m deep."""
    raw = Raw()
    granite_slab(raw, seed, 1600.0, 1600.0, 500.0, 200.0, 0.88, 0.12)
    mesh = raw.mesh()
    # the drift's opening through it (5.4 m wide, 4.8 m tall, its floor at the origin), its edges a little rough
    tool = unreal.DynamicMesh()
    GS.append_box(tool, opts(), xf((-250.0, 0.0, -60.0), (0.0, 0.0, 0.0)), 1100.0, 540.0, 540.0, 2, 4, 4, unreal.GeometryScriptPrimitiveOriginMode.BASE)
    mm.noise(tool, 9.0, 0.02, seed + 9)
    boolean(mesh, tool, SUB)
    save(mesh, name, True)


def adit_cut(name, seed):
    """A side of the open cut in front of the portal: a granite wall 9 m long (Y), 3 m thick, 16 m over its foot (the
    place scales its height to the ground it is cut through), its face (+X) toward the cut."""
    raw = Raw()
    granite_slab(raw, seed, 900.0, 1600.0, 300.0, 200.0, 0.7, 0.25)
    save(raw.mesh(), name, True)


# ================================================================================================ make them

ellipsoid = mm.ellipsoid


# ================================================================================================ the sea places (look round 5)
# Generated shapes with their own colours in the vertex (RGB linear, A roughness; under 0.45 it glows a little: a clam's
# mantle, the kelp's lit blades) drawn in M_OceanPaint (smooth, two-sided: blades, sails, a hull seen from inside) or, for
# stone, M_OceanRock. Every one at its real size, its origin where the C++ stands it (noted per shape).

def ocean_paint_material(name="M_OceanPaint", sway=False):
    """M_OceanPaint: the vertex colour as it is (RGB), roughness from its alpha (0.3..1), two-sided; a glow of its own
    colour where the alpha is under 0.45 (the clams' mantles, the kelp's blades lit from above). M_OceanKelp (sway): the
    same, and the plant leans in the swell, nothing at the holdfast, most at the canopy, the wave running up the stipe."""
    mel, eal = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary
    path = "/Game/Art/Gen/" + name
    if eal.does_asset_exist(path):
        m = unreal.load_asset(path)
        mel.delete_all_material_expressions(m)
    else:
        m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, "/Game/Art/Gen", unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("two_sided", True)
    if sway:
        try:
            m.set_editor_property("max_world_position_offset_displacement", 120.0)
        except Exception:
            pass
    for u in (unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES, unreal.MaterialUsage.MATUSAGE_NANITE):
        try:
            mel.set_material_usage(m, u)
        except Exception:
            pass
    k = [0]

    def ex(cls, **props):
        k[0] += 1
        e = mel.create_material_expression(m, cls, -1200 + (k[0] % 8) * 180, (k[0] // 8) * 150)
        for a, v in props.items():
            e.set_editor_property(a, v)
        return e

    def ln(a, b, pin="", out=""):
        mel.connect_material_expressions(a, out, b, pin)
    # (every mask names all four channels: a new mask has R and G on, and a mask left at that took two channels where
    # one was meant: the material failed to compile and the default drew in its place)
    vc = ex(unreal.MaterialExpressionVertexColor)
    rgb = ex(unreal.MaterialExpressionComponentMask, r=True, g=True, b=True, a=False)
    ln(vc, rgb)
    va = ex(unreal.MaterialExpressionComponentMask, r=True, g=False, b=False, a=False)
    ln(vc, va, "", "A")
    rough = ex(unreal.MaterialExpressionLinearInterpolate, const_a=0.3, const_b=1.0)
    ln(va, rough, "Alpha")
    # glow = saturate((0.45 - A) * 4) * 1.4 * rgb
    sub = ex(unreal.MaterialExpressionSubtract, const_a=0.45)
    ln(va, sub, "B")
    mul4 = ex(unreal.MaterialExpressionMultiply, const_b=4.0)
    ln(sub, mul4, "A")
    sat = ex(unreal.MaterialExpressionSaturate)
    ln(mul4, sat)
    g14 = ex(unreal.MaterialExpressionMultiply, const_b=1.4)
    ln(sat, g14, "A")
    em = ex(unreal.MaterialExpressionMultiply)
    ln(rgb, em, "A")
    ln(g14, em, "B")
    mel.connect_material_property(rgb, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    if sway:
        # h = saturate(height over the holdfast / 1600); w = h*h + 0.15h; phase = t*0.55 + instance xy . (0.0021, 0.0017) + dz*0.0012
        wp = ex(unreal.MaterialExpressionWorldPosition)
        op = ex(unreal.MaterialExpressionObjectPositionWS)
        d = ex(unreal.MaterialExpressionSubtract)
        ln(wp, d, "A")
        ln(op, d, "B")
        dz = ex(unreal.MaterialExpressionComponentMask, r=False, g=False, b=True, a=False)
        ln(d, dz)
        hdiv = ex(unreal.MaterialExpressionMultiply, const_b=1.0 / 1600.0)
        ln(dz, hdiv, "A")
        h = ex(unreal.MaterialExpressionSaturate)
        ln(hdiv, h)
        hh = ex(unreal.MaterialExpressionMultiply)
        ln(h, hh, "A")
        ln(h, hh, "B")
        h15 = ex(unreal.MaterialExpressionMultiply, const_b=0.15)
        ln(h, h15, "A")
        w = ex(unreal.MaterialExpressionAdd)
        ln(hh, w, "A")
        ln(h15, w, "B")
        t = ex(unreal.MaterialExpressionTime)
        tk = ex(unreal.MaterialExpressionMultiply, const_b=0.55)
        ln(t, tk, "A")
        oxy = ex(unreal.MaterialExpressionComponentMask, r=True, g=True, b=False, a=False)
        ln(op, oxy)
        kxy = ex(unreal.MaterialExpressionConstant2Vector, r=0.0021, g=0.0017)
        dot = ex(unreal.MaterialExpressionDotProduct)
        ln(oxy, dot, "A")
        ln(kxy, dot, "B")
        dzk = ex(unreal.MaterialExpressionMultiply, const_b=0.0012)
        ln(dz, dzk, "A")
        p1 = ex(unreal.MaterialExpressionAdd)
        ln(tk, p1, "A")
        ln(dot, p1, "B")
        ph = ex(unreal.MaterialExpressionAdd)
        ln(p1, ph, "A")
        ln(dzk, ph, "B")
        s1 = ex(unreal.MaterialExpressionSine, period=6.2831853)
        ln(ph, s1)
        ph2 = ex(unreal.MaterialExpressionMultiply, const_b=0.77)
        ln(ph, ph2, "A")
        ph2b = ex(unreal.MaterialExpressionAdd, const_b=1.3)
        ln(ph2, ph2b, "A")
        s2 = ex(unreal.MaterialExpressionSine, period=6.2831853)
        ln(ph2b, s2)
        ax = ex(unreal.MaterialExpressionMultiply, const_b=70.0)
        ln(s1, ax, "A")
        ay = ex(unreal.MaterialExpressionMultiply, const_b=45.0)
        ln(s2, ay, "A")
        xy = ex(unreal.MaterialExpressionAppendVector)
        ln(ax, xy, "A")
        ln(ay, xy, "B")
        zero = ex(unreal.MaterialExpressionConstant, r=0.0)
        xyz = ex(unreal.MaterialExpressionAppendVector)
        ln(xy, xyz, "A")
        ln(zero, xyz, "B")
        off = ex(unreal.MaterialExpressionMultiply)
        ln(xyz, off, "A")
        ln(w, off, "B")
        mel.connect_material_property(off, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    unreal.log(f"[Wildreach] built {name} ({k[0]} expressions)")


def vsub3(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def vdot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def strip(raw, pts_a, pts_b):
    """Quads between two point lists (made with raw.pt), one side's normal hint up (two-sided material: either works)."""
    for i in range(len(pts_a) - 1):
        a, b, c, d = pts_a[i], pts_a[i + 1], pts_b[i + 1], pts_b[i]
        pa, pb, pd = raw.pts[a], raw.pts[b], raw.pts[d]
        n = mm.v_cross(mm.v_sub(pb, pa), mm.v_sub(pd, pa))
        raw.face(a, b, c, n)
        raw.face(a, c, d, n)


def vadd(a, b):
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def vmul(a, k):
    return (a[0] * k, a[1] * k, a[2] * k)


def vnorm(a):
    l = math.sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]) or 1.0
    return (a[0] / l, a[1] / l, a[2] / l)


def vcross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


# ------------------------------------------------------------------------------------------------ giant kelp

KELP_STIPE, KELP_BLADE, KELP_TIP, KELP_FLOAT, KELP_HOLD = (0.1, 0.075, 0.028, 0.5), (0.22, 0.15, 0.04, 0.4), (0.33, 0.25, 0.065, 0.39), (0.27, 0.2, 0.06, 0.42), (0.08, 0.06, 0.03, 0.8)


def kelp_blade(raw, root, out, up, length, width, seed, k, lie=False, tone=1.0):
    """A blade from root along out (unit): a short stalk off the bladder, then a long lance, broadest a third along,
    its edges ruffled and its face corrugated, its tip drooping; dark at the stalk to golden at the tip (tone scales it)."""
    side = vnorm(vcross(out, up))
    nrm = vnorm(vcross(side, out))
    segs = 7
    a_ids, b_ids = [], []
    for s in range(segs + 1):
        t = s / segs
        w = width * (0.12 + 0.88 * math.sin(math.pi * min(1.0, 0.08 + t * 1.25)) ** 0.6) * (1.0 - 0.75 * t ** 3)
        droop = (-0.3 if not lie else 0.02) * length * t * t
        c = vadd(vadd(root, vmul(out, length * t)), vmul(nrm, droop))
        ruff = 0.22 * width * math.sin(t * 13.0 + seed * 0.7 + k * 1.9) * min(1.0, t * 4.0)
        twist = 0.35 * math.sin(t * 2.2 + k)
        sd = vnorm(vadd(side, vmul(nrm, twist)))
        col = mix(KELP_BLADE, KELP_TIP, t * 0.9)
        raw.cur = (col[0] * tone, col[1] * tone, col[2] * tone, col[3]) if s else KELP_STIPE
        a_ids.append(raw.pt(vadd(vadd(c, vmul(sd, w * 0.5)), vmul(nrm, ruff))))
        b_ids.append(raw.pt(vadd(vadd(c, vmul(sd, -w * 0.5)), vmul(nrm, -ruff * 0.6))))
    strip(raw, a_ids, b_ids)


def kelp(name, seed, H=1000.0, stipes=8, node=14.0):
    """A giant kelp plant (origin its holdfast on the floor, the canopy at z H lying along +X: the C++ scales Z to the
    water's depth): a holdfast of branching haptera, a bundle of fronds rising from it, leaning a little down the drift
    and parting as they go up, each a thin stipe with a blade on a gas bladder at every node (bare near the holdfast,
    the blades shorter low down); at the top each frond turns over along the surface, its blades lying out on the water."""
    rnd = random.Random(seed)
    raw = CRaw()
    raw.cur = KELP_HOLD
    # the holdfast: a low mound of haptera, root over root, gripping the floor (a squat lumpy dome under a tangle)
    ellipsoid(raw, (0.0, 0.0, 6.0), (26.0, 24.0, 18.0), nu=6, nv=10, disp=lambda p: 3.5 * math.sin(p[0] * 0.31 + seed) * math.cos(p[1] * 0.27 + p[2] * 0.4))
    for r in range(26):
        a = 2 * PI * r / 26 + rnd.uniform(-0.2, 0.2)
        h0 = rnd.uniform(4.0, 22.0)
        r0 = 24.0 * math.sqrt(max(0.05, 1.0 - (h0 - 6.0) ** 2 / 18.0 ** 2)) * 0.8
        reach = r0 + rnd.uniform(14.0, 34.0)
        p0 = (math.cos(a) * r0 * 0.7, math.sin(a) * r0 * 0.7, h0)
        p1 = (math.cos(a) * (r0 + reach) * 0.5, math.sin(a) * (r0 + reach) * 0.5, h0 * 0.75 + 4.0)
        p2 = (math.cos(a + 0.12) * reach, math.sin(a + 0.12) * reach, -3.0)
        mm.tube(raw, [p0, p1, p2], lambda t: (2.4 - 1.1 * t, 2.2 - 1.0 * t), na=5)
        if r % 2:
            q = (p1[0] * 1.1, p1[1] * 1.1, p1[2] * 0.8)
            mm.tube(raw, [q, (math.cos(a - 0.35) * reach * 0.9, math.sin(a - 0.35) * reach * 0.9, -3.0)], lambda t: (1.4 - 0.6 * t, 1.4 - 0.6 * t), na=4)
    for s in range(stipes):
        ph = rnd.uniform(0, 2 * PI)
        ang = 2 * PI * s / stipes + rnd.uniform(-0.3, 0.3)
        spread = rnd.uniform(40.0, 110.0)
        sway = rnd.uniform(20.0, 55.0)
        top_h = H - rnd.uniform(0.0, 0.08) * H if s % 3 else H   # (a few fronds stop short of the surface)
        short = top_h < H - 1.0
        n_up = max(8, int(top_h / node))
        path = []
        for i in range(n_up + 1):
            t = i / n_up
            z = 24.0 + (top_h - 24.0) * t
            turn = smooth(0.8, 1.0, t) if not short else 0.0
            x = math.cos(ang) * spread * math.sqrt(t) + sway * math.sin(t * 4.1 + ph) * t + 0.12 * z * t + 170.0 * turn * turn
            y = math.sin(ang) * spread * math.sqrt(t) + sway * 0.7 * math.cos(t * 3.3 + ph) * t
            path.append((x, y, z - 30.0 * turn * (1.0 - turn) * 4.0 * 0.25))
        canopy = []
        if not short:
            # the turn over at the surface: a short arc, then the frond lying along +X, fanning out
            top = path[-1]
            L = rnd.uniform(220.0, 420.0)
            cy = rnd.uniform(-0.5, 0.5)
            nc = max(6, int(L / (node * 1.2)))
            for i in range(1, nc + 1):
                t = i / nc
                canopy.append((top[0] + L * t, top[1] + L * cy * t * t + 45.0 * math.sin(t * 4.0 + ph) * t, H - 8.0 * math.sin(min(1.0, t * 2.0) * PI * 0.5) + 5.0 * math.sin(t * 9.0 + ph)))
        allp = path + canopy
        raw.cur = KELP_STIPE
        mm.tube(raw, allp, lambda t: (1.1 - 0.3 * t, 1.1 - 0.3 * t), na=4)
        for i in range(3, len(allp) - 1):
            p = allp[i]
            on_canopy = i >= len(path)
            tz = p[2] / H
            if tz < 0.05:
                continue
            tan = vnorm(vsub3(allp[i + 1], allp[i - 1]))
            a = ph + i * 2.39996   # (the golden angle: the blades spiral round the stipe)
            rad = vnorm(vcross(tan, (math.cos(a), math.sin(a), 0.3)))
            if on_canopy:
                rad = vnorm((0.25 * rnd.uniform(-1, 1), 1.0 if i % 2 else -1.0, 0.0))
                out = vnorm(vadd(vmul(rad, 0.55), vmul(tan, 0.85)))
                up = (0.0, 0.0, 1.0)
            else:
                out = vnorm(vadd(vmul(rad, 0.75), vmul(tan, 0.62 + 0.2 * rnd.random())))
                up = vnorm(vcross(out, vcross(tan, out))) if abs(vdot(out, tan)) < 0.98 else (0.0, 0.0, 1.0)
            low = min(1.0, 0.45 + tz * 1.6)
            ln_ = rnd.uniform(38.0, 62.0) * low
            wd = rnd.uniform(8.0, 13.0) * (0.7 + 0.3 * low)
            tone = rnd.uniform(0.82, 1.15)
            raw.cur = KELP_FLOAT
            bl = vadd(p, vmul(rad, 1.5))
            ellipsoid(raw, vadd(bl, vmul(out, 3.0)), (1.8, 1.8, 3.6), axes=(rad, vnorm(vcross(out, rad)), out), nu=3, nv=4)
            kelp_blade(raw, vadd(bl, vmul(out, 6.0)), out, up, ln_, wd, seed, i * 3 + s, lie=on_canopy, tone=tone)
    save_coloured(raw, raw.cols, name, True)


# ------------------------------------------------------------------------------------------------ giant clams

def clam(name, seed, mantle):
    """A giant clam 1 m long (origin on the sand, its hinge buried a third down): two heavy bowl valves opening upward,
    each folded in five great radial ribs from the hinge to the lip, so the two lips meet in a deep zigzag; the gape half
    the shell's breadth, filled by the mantle, domed and ruffled, spilling over the lips, its colour in spots and streaks
    round a dark siphon slit down its middle, the exhalent siphon a little chimney near one end; a little glowing."""
    rnd = random.Random(seed)
    raw = CRaw()
    L, W, zb, zl = 100.0, 74.0, -26.0, 30.0
    Hh = (zl - zb) / 1.87
    zc = zb + Hh
    nu, nv = 40, 14
    shell_lo, shell_hi = (0.46, 0.44, 0.38, 0.9), (0.66, 0.63, 0.55, 0.85)
    lips = {}
    for s in (1, -1):
        rows = []
        lip = []
        for i in range(nu + 1):
            u = -1.0 + 2.0 * i / nu
            pu = math.sqrt(max(0.0, 1.0 - u * u)) ** 0.7
            fold = math.sin((u + 1.0) * 2.5 * PI) * s
            row = []
            for j in range(nv + 1):
                v = j / nv
                ph = math.radians(-90.0 + 150.0 * v)
                rib = 6.5 * fold * v ** 1.3 * pu
                ny, nz = math.cos(ph), math.sin(ph)
                y = s * (W * 0.5 * pu * ny + rib * ny)
                z = zc + Hh * (0.55 + 0.45 * pu) * nz + rib * nz + 5.0 * fold * smooth(0.6, 1.0, v) * pu
                x = L * 0.5 * u * (1.0 - 0.06 * (1.0 - v))
                band = 0.5 + 0.5 * math.sin(v * 26.0 + fbm(u * 2.0, v * 3.0, s, seed + 1) * 3.0)
                c = mix(shell_lo, shell_hi, 0.4 * band + 0.3 + 0.3 * fbm(u * 4.0, v * 4.0, s, seed + 2))
                c = mix(c, (0.62, 0.6, 0.53, 0.9), 0.35 * max(0.0, fold))          # the ribs' crests paler
                if fbm(u * 3.0, v * 3.0, s + 2.0, seed + 3) > 0.3:
                    c = mix(c, (0.24, 0.27, 0.18, 0.9), 0.65)                         # encrusted, weeded
                if v < 0.35:
                    c = mix(c, (0.3, 0.27, 0.2, 0.95), 0.5)                           # the sand-stained foot
                if v > 0.94:
                    c = mix(c, (0.78, 0.75, 0.66, 0.8), 0.7)                          # the worn lip
                raw.cur = c
                row.append(raw.pt((x, y, z)))
            rows.append(row)
            lip.append((L * 0.5 * u * 0.995, raw.pts[row[-1]][1], raw.pts[row[-1]][2]))
        raw.grid(rows, lambda q: (0.0, q[1], q[2] - zc), wrap=False)
        lips[s] = lip
    # the mantle: across the gape from lip to lip, domed, spilling a ruffled edge over each lip
    # (round 6: their glow down, so they don't shine like lamps on the dark sand at depth: alpha 0.36-0.4 is a faint glow)
    m_hi = tuple(min(1.0, c * 1.8) for c in mantle[:3]) + (0.36,)
    m_lo = tuple(c * 0.45 for c in mantle[:3]) + (0.45,)
    nm = 10
    rows = []
    for i in range(nu + 1):
        u = -1.0 + 2.0 * i / nu
        pu = math.sqrt(max(0.0, 1.0 - u * u))
        lp, ln = lips[1][i], lips[-1][i]
        row = []
        for k in range(nm + 1):
            w = k / nm
            p = (lp[0], ln[1] + (lp[1] - ln[1]) * w, ln[2] + (lp[2] - ln[2]) * w)
            edge = abs(w - 0.5) * 2.0
            spill = smooth(0.75, 1.0, edge) * (3.5 + 2.0 * math.sin(u * 17.0 + seed))
            side = 1.0 if w > 0.5 else -1.0
            dome = (1.0 - edge * edge) * 9.0 * pu - smooth(0.85, 1.0, edge) * 4.0
            slit = -2.5 * max(0.0, 1.0 - abs(w - 0.5) * 14.0) * pu
            p = (p[0], p[1] + side * spill, p[2] + dome + slit + 1.0 * math.sin(u * 23.0 + w * 9.0 + seed))
            spot = fbm(u * 10.0, w * 6.0, 0.0, seed + 7)
            streak = 0.5 + 0.5 * math.sin(u * 30.0 + w * 4.0 + spot * 4.0)
            c = mix(mantle, m_hi, max(0.0, min(1.0, 0.25 + 0.6 * spot + 0.3 * streak)))
            if spot > 0.45:
                c = mix(c, (0.75, 0.8, 0.6, 0.4), 0.45)                                 # pale spots
            if abs(w - 0.5) < 0.08:
                c = mix(c, m_lo, 0.8)                                                   # the siphon slit
            if edge > 0.9:
                c = mix(c, m_lo, 0.35)
            raw.cur = c
            row.append(raw.pt(p))
        rows.append(row)
    raw.grid(rows, lambda q: (0.0, 0.0, 1.0), wrap=False)
    # the exhalent siphon: a little chimney near one end
    raw.cur = mix(mantle, m_lo, 0.4)
    ex = rows[int(nu * 0.78)][nm // 2]
    p0 = raw.pts[ex]
    mm.tube(raw, [(p0[0], p0[1], p0[2] - 2.0), (p0[0] + 1.0, p0[1], p0[2] + 6.0)], lambda t: (5.0 - 1.5 * t, 4.0 - 1.0 * t), na=8)
    save_coloured(raw, raw.cols, name, True)


# ------------------------------------------------------------------------------------------------ the whale fall

BONE_LO, BONE_HI, MAT_W, MAT_O, WORM = (0.24, 0.21, 0.16, 0.85), (0.4, 0.36, 0.28, 0.8), (0.7, 0.69, 0.62, 0.9), (0.6, 0.32, 0.11, 0.9), (0.42, 0.1, 0.07, 0.95)


def bone_col(p, seed):
    c = mix(BONE_LO, BONE_HI, 0.5 + 0.5 * fbm(p[0] / 60.0, p[1] / 60.0, p[2] / 60.0, seed + 1))
    m = fbm(p[0] / 45.0, p[1] / 45.0, p[2] / 45.0, seed + 2)
    if m > 0.3:
        c = mix(c, MAT_W, min(1.0, (m - 0.3) * 4.0))
    elif m < -0.42:
        c = mix(c, MAT_O, min(1.0, (-0.42 - m) * 5.0))
    if fbm(p[0] / 25.0, p[1] / 25.0, p[2] / 25.0, seed + 3) > 0.5:
        c = mix(c, WORM, 0.7)
    return c


class BRaw(CRaw):
    """Bones: each point coloured by where it is (mats, worms)."""

    def __init__(self, seed):
        CRaw.__init__(self)
        self.seed = seed

    def pt(self, p):
        self.cur = bone_col(p, self.seed)
        return CRaw.pt(self, p)


def whale_fall(name, seed):
    """A baleen whale's skeleton 18 m long on the floor (origin the floor at its middle, the skull toward +X): the skull
    a broad bowed shield (the braincase domed behind, its occipital crest, the wings over the eyes standing out to the
    sides, the long flat rostrum of the jaws' upper bones narrowing forward), the two great lower jaws bowed apart, the
    spine's vertebrae in a slow curve, their spines and long side processes, the ribs fallen and splayed, one flipper
    (shoulder blade, arm, the finger bones), a low drift of silt round it whose edge sinks into the floor; the bones
    grey-brown, white and orange with bacterial mats, red with worms; the silt pale with the mats' white about the bones."""
    rnd = random.Random(seed)
    raw = BRaw(seed)
    bump = lambda k: (lambda p, t, th: k * fbm(p[0] / 45.0, p[1] / 45.0, p[2] / 45.0, seed + 4))
    # (round 6: the skull read as a flat arrowhead between two hoops. Now it lies tilted on its side, half sunk, nose
    # down into the silt, the braincase standing up behind the rostrum where it reads from the front)
    skull0 = len(raw.pts)
    # the braincase: a domed shield, its back the occipital crest
    ellipsoid(raw, (560.0, 0.0, 50.0), (130.0, 140.0, 88.0), nu=10, nv=18, disp=lambda p: 5.0 * fbm(p[0] / 40.0, p[1] / 40.0, p[2] / 40.0, seed + 5))
    mm.tube(raw, [(470.0, -125.0, 55.0), (450.0, 0.0, 128.0), (470.0, 125.0, 55.0)], lambda t: (18.0, 10.0), na=8, disp=bump(3.0))
    # the foramen magnum: a dark hole in the back of the braincase
    raw.cur = (0.04, 0.035, 0.03, 0.9)
    ellipsoid(raw, (438.0, 0.0, 52.0), (10.0, 26.0, 22.0), nu=4, nv=8)
    # the wings over the eyes (supraorbital processes): flat bony plates standing out to each side
    for sd in (1, -1):
        mm.tube(raw, [(640.0, sd * 60.0, 40.0), (650.0, sd * 170.0, 34.0), (630.0, sd * 245.0, 24.0)], lambda t: (34.0 - 14.0 * t, 9.0 - 3.0 * t), na=8,
                side=lambda p, T: (1.0, 0.0, 0.0), disp=bump(3.0))
        # the zygomatic arch under the eye, back to the braincase
        mm.tube(raw, [(620.0, sd * 230.0, 16.0), (540.0, sd * 150.0, 18.0)], lambda t: (8.0, 7.0), na=6)
    # the rostrum: one broad flat shield of the upper jaw's bones, bowing a little and narrowing to the snout, the
    # premaxillae a low ridge down its middle
    pts = []
    for i in range(15):
        t = i / 14
        pts.append((640.0 + 560.0 * t, 6.0 * math.sin(t * 3.0), 30.0 + 14.0 * math.sin(PI * t * 0.8) - 20.0 * t * t))
    mm.tube(raw, pts, lambda t: (118.0 * (1.0 - t) ** 0.85 + 16.0, 17.0 * (1.0 - 0.55 * t)), na=14, side=lambda p, T: (0.0, 1.0, 0.0), disp=bump(2.5))
    mm.tube(raw, [(q[0], q[1], q[2] + 13.0 * (1.0 - 0.5 * k / 14)) for k, q in enumerate(pts)], lambda t: (11.0 - 5.0 * t, 6.0 - 3.0 * t), na=8, side=lambda p, T: (0.0, 1.0, 0.0))
    # tilt the skull onto its side (roll 19 deg), nose down 5 deg into the silt, turned 24 deg off the spine's line,
    # sunk 22 cm
    cr, sr, cp, sp_ = math.cos(math.radians(19.0)), math.sin(math.radians(19.0)), math.cos(math.radians(5.0)), math.sin(math.radians(5.0))
    cy_, sy_ = math.cos(math.radians(24.0)), math.sin(math.radians(24.0))
    for q in range(skull0, len(raw.pts)):
        x, y, z = raw.pts[q]
        y, z = y * cr - (z - 20.0) * sr, y * sr + (z - 20.0) * cr + 20.0
        x, z = 560.0 + (x - 560.0) * cp + (z - 20.0) * sp_, 20.0 - (x - 560.0) * sp_ + (z - 20.0) * cp
        x, y = 500.0 + (x - 500.0) * cy_ - y * sy_, (x - 500.0) * sy_ + y * cy_
        raw.pts[q] = (x, y, z - 22.0)
    # the lower jaws: two great bowed bones fallen from the skull, lying on their sides on the sand, half buried; the left
    # still alongside the skull, the right fallen away and turned
    for (bx, by, ang, bow, sd) in ((520.0, 215.0, 0.32, 150.0, 1), (430.0, -330.0, -0.62, 120.0, -1)):
        jaw = []
        ca, sa = math.cos(ang), math.sin(ang)
        for i in range(13):
            t = i / 12
            u, w = 720.0 * t, sd * bow * math.sin(PI * t * 0.9)
            jaw.append((bx + u * ca - w * sa, by + u * sa + w * ca, 7.0 + 4.0 * math.sin(PI * t) - 4.0 * t))
        mm.tube(raw, jaw, lambda t: (26.0 - 12.0 * t, 19.0 - 8.0 * t), na=10, disp=bump(2.0))
        # the jaw's back end, its knob (the condyle)
        ellipsoid(raw, jaw[0], (26.0, 22.0, 20.0), nu=5, nv=8)
    # the spine
    nv = 36
    sp = []
    for v in range(nv):
        t = v / (nv - 1)
        x = 440.0 - 1520.0 * t
        y = 110.0 * math.sin(t * 2.6 + 0.5) - 50.0 * t
        sp.append((x, y))
    for v in range(nv):
        t = v / (nv - 1)
        x, y = sp[v]
        x2, y2 = sp[min(nv - 1, v + 1)]
        d = vnorm((x - x2, y - y2, 0.0)) if v < nv - 1 else vnorm((sp[v - 1][0] - x, sp[v - 1][1] - y, 0.0))
        r = 25.0 * (1.0 - 0.72 * t ** 1.3) + 4.0
        jitter = (rnd.uniform(-10, 10), rnd.uniform(-10, 10)) if rnd.random() < 0.25 else (0.0, 0.0)
        roll = rnd.uniform(-0.25, 0.25) if rnd.random() < 0.3 else 0.0
        c = (x + jitter[0], y + jitter[1], r * 0.85)
        side = (-d[1], d[0], 0.0)
        up = vnorm(vadd((0.0, 0.0, 1.0), vmul(side, roll)))
        mm.tube(raw, [vadd(c, vmul(d, -r * 0.6)), vadd(c, vmul(d, r * 0.6))], lambda tt: (r, r * 0.95), na=10, side=lambda p, T: (0.0, 0.0, 1.0), disp=bump(1.5))
        if t < 0.88:
            sh = 50.0 * (1.0 - t) + 8.0
            mm.tube(raw, [vadd(c, vmul(up, r * 0.7)), vadd(c, vadd(vmul(d, -sh * 0.3), vmul(up, r + sh)))], lambda tt: (8.0 * (1.0 - 0.5 * tt) + 1.5, 4.0), na=6)
            reach = (40.0 + 30.0 * math.sin(PI * min(1.0, t * 1.6))) * (1.0 - t) + 8.0
            for sd in (1, -1):
                mm.tube(raw, [vadd(c, vmul(side, sd * r * 0.8)), vadd(c, vadd(vmul(side, sd * (r + reach)), vmul(up, -r * 0.35)))], lambda tt: (7.0 - 3.5 * tt, 3.5), na=6)
    # the ribs, collapsed sideways: the carcass lay on its right side, so the right ribs lie flat on the sand fanned
    # out from the spine, and the left ribs fell over the spine onto them, crossing it in low arches; some broken
    for k in range(14):
        v = 2 + k
        x, y = sp[v]
        for sd in (1, -1):
            if rnd.random() < 0.1:
                continue
            L = 260.0 + 130.0 * math.sin(PI * k / 14) + rnd.uniform(-30, 30)
            broken = rnd.random() < 0.22
            pts = []
            n = 12
            if sd == -1:
                a0 = -PI * 0.5 + rnd.uniform(-0.45, 0.35) - 0.25
                bend = -rnd.uniform(0.3, 0.7)
                for i in range(n + 1):
                    t = i / n * (0.55 if broken else 1.0)
                    a = a0 + bend * t
                    pts.append((x + math.cos(a) * L * t * 0.95 + rnd.uniform(-3, 3), y - 22.0 + math.sin(a) * L * t, 7.0 + 4.0 * math.sin(PI * t)))
            else:
                a0 = -PI * 0.5 + rnd.uniform(-0.35, 0.35) - 0.15
                bend = -rnd.uniform(0.2, 0.55)
                for i in range(n + 1):
                    t = i / n * (0.6 if broken else 1.0)
                    a = a0 + bend * t
                    over = 42.0 * math.sin(PI * min(1.0, t * 2.2)) if t < 0.45 else 0.0
                    pts.append((x + math.cos(a) * L * t * 0.9 + rnd.uniform(-3, 3), y + 30.0 + math.sin(a) * L * t, 12.0 + over + 10.0 * (1.0 - min(1.0, t * 2.2)) + 3.0 * math.sin(PI * t)))
            mm.tube(raw, pts, lambda tt: (10.0 - 4.0 * tt, 7.0 - 3.0 * tt), na=7, disp=bump(1.2))
    # one flipper (left): the shoulder blade's fan, the arm, the finger bones splayed on the silt
    sc = [(330.0, 190.0, 14.0), (300.0, 260.0, 16.0), (285.0, 330.0, 14.0)]
    mm.tube(raw, sc, lambda t: (20.0 + 45.0 * math.sin(PI * t * 0.9), 8.0), na=8, side=lambda p, T: (1.0, 0.0, 0.0), disp=bump(2.0))
    mm.tube(raw, [(285.0, 340.0, 14.0), (270.0, 440.0, 14.0)], lambda t: (22.0 - 6.0 * t, 18.0 - 4.0 * t), na=8)
    for b in (-1, 1):
        mm.tube(raw, [(268.0 + b * 14, 445.0, 13.0), (255.0 + b * 20, 580.0, 11.0)], lambda t: (12.0, 10.0), na=6)
    for f in range(4):
        p = (230.0 + f * 26, 595.0, 10.0)
        for j in range(5 - f // 2):
            q = (p[0] - 8.0 + f * 5.0 + rnd.uniform(-5, 5), p[1] + 42.0 - j * 3.0, 9.0)
            mm.tube(raw, [p, q], lambda t, f=f, j=j: (7.5 - f * 0.6 - j * 0.6, 6.0 - j * 0.5), na=6)
            p = vadd(q, (0.0, 7.0, 0.0))
    # the silt: a low drift round the bones, in rings; its edge sinks under the floor, so it has none
    silt = CRaw()
    rows = []
    nr, na_ = 14, 48
    for i in range(nr + 1):
        e = i / nr
        row = []
        for j in range(na_):
            a = 2 * PI * j / na_
            rx, ry = 1050.0 * e * (1.0 + 0.1 * math.sin(a * 3.0 + seed)), 380.0 * e * (1.0 + 0.15 * math.cos(a * 2.0 + seed))
            x, y = 60.0 + math.cos(a) * rx, math.sin(a) * ry - 30.0 * math.sin(math.cos(a) * rx / 400.0)
            z = 16.0 * (1.0 - e * e) + 6.0 * fbm(x / 160.0, y / 160.0, 0.0, seed + 9) * (1.0 - e) - 70.0 * smooth(0.3, 0.9, e)
            mat = fbm(x / 70.0, y / 70.0, 2.0, seed + 11) * (1.0 - e) * (1.0 - e)
            silt.cur = mix((0.15, 0.145, 0.115, 0.95), (0.21, 0.195, 0.155, 0.95), 0.5 + 0.5 * fbm(x / 90.0, y / 90.0, 1.0, seed + 10))
            if mat > 0.2:
                silt.cur = mix(silt.cur, MAT_W, min(0.55, (mat - 0.2) * 3.0))
            elif mat < -0.25:
                silt.cur = mix(silt.cur, MAT_O, min(0.45, (-0.25 - mat) * 3.0))
            row.append(silt.pt((x, y, z)))
        rows.append(row)
    silt.grid(rows, lambda q: (0.0, 0.0, 1.0), wrap=True)
    # (both in one mesh)
    off = len(raw.pts)
    raw.pts.extend(silt.pts)
    raw.cols.extend(silt.cols)
    raw.tris.extend([(a + off, b + off, c + off) for (a, b, c) in silt.tris])
    save_coloured(raw, raw.cols, name, True)


# ------------------------------------------------------------------------------------------------ the Colossus's hand

SAND_LO, SAND_HI = (0.4, 0.3, 0.19, 0.9), (0.56, 0.43, 0.28, 0.88)


class HRaw(CRaw):
    def __init__(self, seed):
        CRaw.__init__(self)
        self.seed = seed

    def pt(self, p):
        s = self.seed
        c = mix(SAND_LO, SAND_HI, 0.5 + 0.5 * fbm(p[0] / 120.0, p[1] / 120.0, p[2] / 120.0, s + 1))
        up = p[2]
        if up > 60.0:
            g = fbm(p[0] / 70.0, p[1] / 70.0, p[2] / 70.0, s + 2)
            if g > 0.25:
                pick = int((fbm(p[0] / 200.0, p[1] / 200.0, 0.0, s + 3) + 1.0) * 1.5) % 3
                coral = [(0.6, 0.24, 0.12, 0.85), (0.6, 0.3, 0.34, 0.85), (0.62, 0.58, 0.46, 0.85)][pick]
                c = mix(c, coral, min(1.0, (g - 0.25) * 3.0))
            elif g < -0.35:
                c = mix(c, (0.14, 0.18, 0.08, 0.8), 0.75)          # weed
        if up < 20.0:
            c = mix(c, (0.22, 0.22, 0.16, 0.95), 0.6)               # sand-stained at the bed
        self.cur = c
        return CRaw.pt(self, p)


def colossus_hand(name, seed):
    """The fallen Colossus's right hand, a man's hand forty times over (origin the sand under the palm's middle, the
    fingers toward +X): lying on its back, the palm up and a little cupped, its heel and the ball of the thumb standing
    up from it, the four fingers half closed (each in three joints, its knuckles swelling, its creases cut, the little
    finger curled furthest), the thumb across toward them; the wrist and a stump of the forearm broken off rough; its
    lower third in the sand; coral and weed on its upper faces."""
    rnd = random.Random(seed)
    raw = HRaw(seed)
    disp = lambda p: 4.0 * fbm(p[0] / 50.0, p[1] / 50.0, p[2] / 50.0, seed + 5) + 1.5 * fbm(p[0] / 14.0, p[1] / 14.0, p[2] / 14.0, seed + 6)
    Z0 = -45.0   # (the back of the hand under the sand)

    def section(x, w, h, cup, bulge_l, bulge_r, n=20):
        ring = []
        for j in range(n):
            th = 2 * PI * j / n
            c, s_ = math.cos(th), math.sin(th)
            y = w * 0.5 * math.copysign(abs(c) ** 0.55, c)
            z = h * 0.5 * math.copysign(abs(s_) ** 0.55, s_)
            if s_ > 0:
                u = y / (w * 0.5)
                z -= cup * (1.0 - u * u) * s_
                z += bulge_l * max(0.0, u) ** 2 * s_ + bulge_r * max(0.0, -u) ** 2 * s_
            p = (x, y, z + Z0 + h * 0.5)
            p = vadd(p, vmul(vnorm((0.0, c, s_)), disp(p)))
            ring.append(raw.pt(p))
        return ring
    # the forearm's stump, the wrist, the palm to the knuckles: rounded sections lofted along X
    rows = []
    stations = [(-330.0, 250.0, 190.0, 0.0, 0.0, 0.0), (-200.0, 240.0, 175.0, 0.0, 0.0, 0.0), (-80.0, 230.0, 150.0, 0.0, 10.0, 6.0),
                (20.0, 300.0, 150.0, 18.0, 42.0, 26.0), (120.0, 330.0, 140.0, 30.0, 34.0, 22.0), (220.0, 345.0, 125.0, 26.0, 16.0, 12.0),
                (300.0, 345.0, 115.0, 14.0, 6.0, 6.0), (340.0, 330.0, 108.0, 4.0, 0.0, 0.0)]
    for k in range(len(stations) - 1):
        A_, B_ = stations[k], stations[k + 1]
        for i in range(4):
            t = i / 4
            t = t * t * (3 - 2 * t)
            rows.append(section(*[A_[m] + (B_[m] - A_[m]) * t for m in range(6)], n=28))
    rows.append(section(*stations[-1], n=28))
    raw.grid(rows, lambda q: (0.0, q[1], q[2] - (Z0 + 70.0)), wrap=True)
    # the wrist broken off: a rough face over the stump's end
    ctr = raw.pt((-345.0, 0.0, Z0 + 95.0))
    for j in range(len(rows[0])):
        a_, b_ = rows[0][j], rows[0][(j + 1) % len(rows[0])]
        raw.face(ctr, a_, b_, (-1.0, 0.0, 0.0))
    raw.pts[ctr] = (-345.0 - 30.0, 10.0, Z0 + 90.0)
    # the knuckle end: a rounded cap under the fingers
    ctr2 = raw.pt((370.0, 0.0, Z0 + 58.0))
    for j in range(len(rows[-1])):
        a_, b_ = rows[-1][j], rows[-1][(j + 1) % len(rows[-1])]
        raw.face(ctr2, a_, b_, (1.0, 0.0, 0.0))

    def finger(base, yaw, r0, lens, bends, n_per=6):
        """A finger from its knuckle at base: phalanges lens long, flexed up by bends (radians) at each joint, its
        section a little square (carved), swelling at the knuckles, a crease cut round each joint."""
        pts, rad = [], []
        p = base
        pitch = 0.0
        for k, (L, bnd) in enumerate(zip(lens, bends)):
            pitch += bnd
            d = (math.cos(pitch) * math.cos(yaw), math.cos(pitch) * math.sin(yaw), math.sin(pitch))
            for i in range(n_per):
                t = i / n_per
                q = vadd(p, vmul(d, L * t))
                taper = 1.0 - 0.22 * (k + t) / len(lens)
                joint = 1.0 + 0.07 * math.cos(PI * t) ** 8 - 0.06 * (1.0 if i == 0 and k > 0 else 0.0)
                pts.append(q)
                rad.append(r0 * taper * joint)
            p = vadd(p, vmul(d, L))
        pts.append(p)
        rad.append(r0 * 0.72)
        # the tip, rounded
        pts.append(vadd(p, vmul(d, r0 * 0.45)))
        rad.append(r0 * 0.45)
        n = len(pts)
        mm.tube(raw, pts, lambda t: (rad[min(n - 1, int(round(t * (n - 1))))] * 1.0, rad[min(n - 1, int(round(t * (n - 1))))] * 0.9), na=12,
                disp=lambda q, t, th: disp(q) * 0.7)
        return pts
    # the four fingers: index (+Y, the thumb's side) to little (-Y)
    fingers = [(118.0, 40.0, [175.0, 105.0, 78.0], [0.62, 0.95, 0.5]),
               (40.0, 43.0, [190.0, 118.0, 82.0], [0.7, 1.0, 0.55]),
               (-40.0, 41.0, [180.0, 112.0, 80.0], [0.8, 1.05, 0.6]),
               (-115.0, 35.0, [140.0, 88.0, 68.0], [0.95, 1.1, 0.65])]
    for (y, r0, lens, bends) in fingers:
        jit = [b_ + rnd.uniform(-0.05, 0.05) for b_ in bends]
        finger((345.0, y, Z0 + 60.0 + r0 * 0.6), math.radians(-y * 0.04), r0, lens, jit)
    # the thumb: from the ball of the thumb out over the palm toward the index finger
    tb = (95.0, 115.0, Z0 + 100.0)
    th_pts = [tb]
    p = tb
    for (L, yaw, pitch) in ((160.0, 0.62, 0.28), (115.0, 0.12, 0.5), (85.0, -0.55, 0.3)):
        d = (math.cos(pitch) * math.cos(yaw), math.cos(pitch) * math.sin(yaw), math.sin(pitch))
        for i in range(1, 6):
            th_pts.append(vadd(p, vmul(d, L * i / 5)))
        p = th_pts[-1]
    th_pts.append(vadd(p, (20.0, -14.0, 6.0)))
    nt = len(th_pts)
    mm.tube(raw, th_pts, lambda t: (58.0 - 18.0 * t, 52.0 - 16.0 * t), na=12, disp=lambda q, t, th: disp(q) * 0.7)
    save_coloured(raw, raw.cols, name, True)


# ------------------------------------------------------------------------------------------------ mooring stone

def mooring_stone(name, seed):
    """A Saltkin mooring stone (origin at the mean sea on its axis; its foot 4 m down in the floor): tapered from its foot
    to a neck under a rounded head, a rope groove under the head, a carved wave band, worn and cracked; salt-white on its
    head, wet and darker under the tide, weed and barnacles in the band the tide works."""
    rnd = random.Random(seed)
    raw = CRaw()
    # (round 6: the rounded head read as a mushroom. A dressed bollard head now: a block a little wider than the neck,
    # its top edge chamfered, the top flat and worn, the rope groove cut under it)
    zs = [float(z) for z in range(-400, 80, 20)] + [float(z) for z in range(80, 147, 3)]
    na = 32
    rings = []
    cracks = [(rnd.uniform(0, 2 * PI), rnd.uniform(-200.0, 40.0), rnd.uniform(60.0, 130.0)) for _ in range(3)]
    chips = [(rnd.uniform(0, 2 * PI), rnd.uniform(-60.0, 120.0), rnd.uniform(6.0, 11.0)) for _ in range(4)]
    for z in zs:
        ring = []
        for j in range(na):
            th = 2 * PI * j / na
            if z <= 84.0:
                r = 70.0 - 18.0 * (z + 400.0) / 484.0
            elif z <= 101.0:
                r = 52.0 - 7.0 * math.sin((z - 84.0) / 17.0 * PI)                # the rope groove
            elif z <= 106.0:
                r = 52.0 + 5.0 * (z - 101.0) / 5.0                               # the head's underside, a short bevel
            elif z <= 131.0:
                r = 57.0
            else:
                r = 57.0 - (z - 131.0) * 0.95                                    # the chamfer round its top
            # (dressed to eight faces, their arrises worn round)
            oct_ = math.cos(PI / 8) / math.cos(((th + PI / 8) % (PI / 4)) - PI / 8)
            r *= 0.3 + 0.7 * oct_ if z > 101.0 else 0.35 + 0.65 * oct_
            if z > 101.0:
                r -= 2.5 * max(0.0, fbm(math.cos(th) * 4.0, math.sin(th) * 4.0, z / 14.0, seed + 6))   # weathered pits
            if 0.0 < z < 30.0:
                r += 3.0 * math.sin(th * 6.0 + z / 6.0)                      # the carved wave band
            for (ha, hz, hd) in chips:
                d2 = ((th - ha + PI) % (2 * PI) - PI) ** 2 / 0.05 + (z - hz) ** 2 / 300.0
                if d2 < 1.0:
                    r -= hd * (1.0 - d2)                                        # chipped
            r += 3.0 * fbm(math.cos(th) * 2.0, math.sin(th) * 2.0, z / 60.0, seed + 1)
            crack = 0.0
            for (ca, cz, cl) in cracks:
                d = abs((th - ca + PI) % (2 * PI) - PI)
                if d < 0.06 and cz < z < cz + cl:
                    crack = 1.0 - d / 0.06
                    r -= 2.5 * crack
            c = mix(LIME_LO, LIME_HI, 0.5 + 0.5 * fbm(math.cos(th) * 3.0, math.sin(th) * 3.0, z / 80.0, seed + 2))
            if z > 105:
                c = mix(c, (0.72, 0.71, 0.66, 0.9), 0.5)
            c = mix(c, (c[0] * 0.55, c[1] * 0.6, c[2] * 0.55, 0.5), smooth(30.0, -40.0, z))
            if -90.0 < z < 40.0:
                c = mix(c, WEED, 0.8 * smooth(-90.0, -60.0, z) * (1.0 - smooth(10.0, 40.0, z + 15.0 * fbm(th, 0.0, 0.0, seed + 3))))
            if -20.0 < z < 60.0 and fbm(math.cos(th) * 8.0, math.sin(th) * 8.0, z / 12.0, seed + 4) > 0.2:
                c = mix(c, BARNACLE, 0.7)
            c = mix(c, (0.12, 0.11, 0.1, 0.9), 0.7 * crack)
            raw.cur = c
            ring.append(raw.pt((math.cos(th) * r, math.sin(th) * r, float(z))))
        rings.append(ring)
    raw.grid(rings, lambda q: (q[0], q[1], 0.0))
    raw.cur = (0.66, 0.65, 0.6, 0.9)
    raw.fan(rings[-1], (0.0, 0.0, 147.5), (0.0, 0.0, 1.0))
    save_coloured(raw, raw.cols, name, True)


# ------------------------------------------------------------------------------------------------ wrecks

TAR_LO, TAR_HI, WOOD_GREY = (0.1, 0.075, 0.05, 0.8), (0.19, 0.14, 0.09, 0.8), (0.24, 0.215, 0.18, 0.85)


def hull_section(x, L, beam, depth, v):
    """A point on a hull's side at length x (-L/2 stern .. +L/2 bow) and girth v (0 the keel .. 1 the sheer), y >= 0."""
    t = x / (L * 0.5)
    fine = (1.0 - abs(t) ** (2.2 if t > 0 else 3.5)) ** 0.5
    b = beam * 0.5 * max(0.04, fine)
    d = depth * (1.0 + 0.25 * max(0.0, t) ** 2 + 0.1 * max(0.0, -t) ** 2)
    a = v * PI * 0.5
    y = b * math.sin(a) ** 0.85
    z = d * (1.0 - math.cos(a)) ** 0.9
    return y, z


def hull_wreck(name, seed, L, beam, depth, stove=True, strakes=9, keep=1.0, cedar=False):
    """A planked hull (origin at its keel's middle, the bow toward +X): clinker strakes each a band lapped over the one
    under it, frames inside every 60 cm, the keel, gunwales; stove: a breach in the starboard side where the strakes are
    gone and the frames show, the plank ends broken ragged. keep < 1: only the lower strakes (a wreck on the bottom, the
    frames standing broken at their own heights)."""
    rnd = random.Random(seed)
    raw = CRaw()
    lo, hi = ((0.2, 0.1, 0.05, 0.8), (0.3, 0.16, 0.08, 0.8)) if cedar else (TAR_LO, TAR_HI)
    nx = 60
    xs = [-L * 0.5 + L * i / nx for i in range(nx + 1)]
    for s in (1, -1):
        for k in range(strakes):
            v0, v1 = k / strakes, (k + 1) / strakes
            if keep < 1.0 and v0 >= keep:
                continue
            a_ids, b_ids = [], []
            segs = []
            for i, x in enumerate(xs):
                gone = False
                if stove and s == 1 and 2 <= k <= 6 and -0.12 * L < x < 0.2 * L + 30.0 * math.sin(k * 1.7):
                    gone = True
                if keep < 1.0 and v1 > keep * (0.6 + 0.4 * (0.5 + 0.5 * fbm(x / 300.0, k, 0.0, seed + 5))):
                    gone = True
                segs.append(gone)
            run_a, run_b = [], []

            def flush():
                if len(run_a) >= 2:
                    strip(raw, run_a, run_b)
            for i, x in enumerate(xs):
                if segs[i]:
                    flush()
                    run_a, run_b = [], []
                    continue
                y0, z0 = hull_section(x, L, beam, depth, v0)
                y1, z1 = hull_section(x, L, beam, depth, min(1.0, v1 + 0.015))
                lap = 2.5
                weather = 0.5 + 0.5 * fbm(x / 200.0, k * 0.7, s, seed + 1)
                c = mix(lo, hi, weather)
                c = mix(c, WOOD_GREY, smooth(0.5, 1.0, v1) * 0.6)
                if z0 < depth * 0.35:
                    c = mix(c, (0.1, 0.13, 0.07, 0.8), 0.5)                # weed below the waterline
                raw.cur = c
                run_a.append(raw.pt((x, s * (y0 + lap * 0.5), z0)))
                raw.cur = mix(c, (0.04, 0.035, 0.03, 0.8), 0.5)              # the lap's shadow line
                run_b.append(raw.pt((x, s * (y1 + lap), z1)))
            flush()
    # frames inside
    for i in range(0, nx + 1, 2):
        x = xs[i]
        top = 1.0
        if keep < 1.0:
            top = rnd.uniform(0.25, 0.85)
            if rnd.random() < 0.25:
                continue
        for s in (1, -1):
            pts = []
            for j in range(9):
                v = top * j / 8
                y, z = hull_section(x, L, beam, depth, v)
                pts.append((x, s * max(0.0, y - 6.0), z + 2.0))
            raw.cur = mix(lo, WOOD_GREY, 0.3)
            mm.tube(raw, pts, lambda t: (9.0, 11.0 - 3.0 * t), na=4)
    # the keel and the gunwales
    raw.cur = lo
    mm.tube(raw, [(x, 0.0, -8.0) for x in xs[::4]], lambda t: (10.0, 14.0), na=6)
    if keep >= 1.0:
        for s in (1, -1):
            pts = []
            for x in xs[::3]:
                y, z = hull_section(x, L, beam, depth, 1.0)
                pts.append((x, s * y, z + 4.0))
            raw.cur = WOOD_GREY
            mm.tube(raw, pts, lambda t: (6.0, 7.0), na=5)
    if keep < 1.0:
        # planks fallen from her sides, lying in the silt beside her, half buried
        for p_ in range(10):
            s = 1 if p_ % 2 else -1
            x = rnd.uniform(-L * 0.4, L * 0.4)
            y = s * (beam * 0.5 + rnd.uniform(20.0, 220.0))
            ln_ = rnd.uniform(160.0, 420.0)
            yaw = rnd.uniform(-0.5, 0.5)
            d = (math.cos(yaw), math.sin(yaw), 0.0)
            raw.cur = mix(lo, WOOD_GREY, rnd.uniform(0.2, 0.6))
            a_ = vadd((x, y, 22.0), vmul(d, -ln_ * 0.5))
            b_ = vadd((x, y, 22.0 + rnd.uniform(-8.0, 8.0)), vmul(d, ln_ * 0.5))
            mm.tube(raw, [a_, b_], lambda t: (14.0, 3.5), na=8, side=lambda p, T: (-T[1], T[0], 0.0))
    if cedar:
        # the sun-barque's high curved prow: the stem rising off the keel's end (round 6: it stood off the frames, in the
        # air over the bow), sweeping forward and up, its head curling back (tip at (L/2 - 114, 0, 552))
        pts = []
        for j in range(16):
            s_ = j / 15
            pts.append((L * 0.5 - 140.0 + 190.0 * math.sin(PI * s_ * 0.85) - 60.0 * s_ ** 3, 0.0, -8.0 + 560.0 * s_ ** 1.2))
        raw.cur = (0.26, 0.13, 0.06, 0.8)
        mm.tube(raw, pts, lambda t: (15.0 - 7.0 * t, 24.0 - 12.0 * t), na=6)
    save_coloured(raw, raw.cols, name, True)


SHIP_WET, SHIP_WEED, SHIP_BARN = (0.032, 0.028, 0.022, 0.55), (0.05, 0.08, 0.025, 0.7), (0.42, 0.41, 0.36, 0.95)
SHIP_WOOD, SHIP_GREY, SHIP_SEAM, SHIP_NAIL = (0.075, 0.058, 0.04, 0.85), (0.16, 0.145, 0.12, 0.9), (0.008, 0.007, 0.006, 0.9), (0.3, 0.26, 0.19, 0.9)


def ship_wreck(name, seed, L=2600.0, beam=676.0, depth=260.0, wl0=172.0, wl_k=-0.158):
    """The Impaled Ship (origin at its keel's middle, the bow toward +X; the waterline where it lies is z = wl0 + wl_k x):
    a clinker hull of eleven strakes a side, each lapped over the one below with a black seam under its lap, butt joints
    staggered strake to strake, the treenails pale dots down every frame; near black and wet at and under the waterline
    with green weed and white barnacles in a band there, dark wet a hand over it, grey-brown and salt-bleached higher;
    stove in to starboard (the strakes broken off ragged, the frames showing, some snapped); the gunwale broken; a deck
    of planks with its hatch (a cover board knocked askew, the hold black under it), stove in over the breach; the mast a
    tapered spar split where it broke, the yard hanging from it into the sea, the shrouds and halyards slack and trailing
    in the water, the sail's rags hanging off the yard."""
    rnd = random.Random(seed)
    raw = CRaw()
    strakes = 11
    nx = 130
    xs = [-L * 0.5 + L * i / nx for i in range(nx + 1)]
    wl = lambda x: wl0 + wl_k * x

    def wood_col(x, z, s, k, j):
        h = z - wl(x)
        c = mix(SHIP_WOOD, SHIP_GREY, smooth(40.0, 220.0, h) * (0.55 + 0.45 * fbm(x / 160.0, k * 0.6, s, seed + 1)))
        c = mix(c, (c[0] * 0.55, c[1] * 0.5, c[2] * 0.45, c[3]), 0.5 * smooth(0.25, 0.7, fbm(x / 23.0, z / 160.0, s, seed + 2)))  # rain streaks
        c = mix(c, SHIP_WET, smooth(45.0, 0.0, h))
        if -70.0 < h < 25.0:
            w = fbm(x / 40.0, z / 30.0, s + 4.0, seed + 3)
            if w > 0.05:
                c = mix(c, SHIP_WEED, min(0.85, (w - 0.05) * 3.0))
            elif fbm(x / 9.0, z / 9.0, s + 8.0, seed + 4) > 0.42:
                c = mix(c, SHIP_BARN, 0.75)
        return c
    # the strakes
    butt = {}
    for s in (1, -1):
        for k in range(strakes):
            butt[(s, k)] = [rnd.uniform(-L * 0.5, -L * 0.5 + 600.0) + 620.0 * m + 180.0 * ((k * 3 + (s > 0)) % 4) for m in range(5)]
    for s in (1, -1):
        for k in range(strakes):
            v0, v1 = k / strakes, (k + 1) / strakes
            ragged = 90.0 * math.sin(k * 2.3 + seed) + 40.0 * math.sin(k * 5.1)
            gone = [s == 1 and 3 <= k <= 9 and -0.02 * L + ragged * 0.6 < x < 0.3 * L + ragged for x in xs]
            rows = [[], [], [], []]

            def flush():
                if len(rows[0]) >= 2:
                    for q in range(3):
                        strip(raw, rows[q], rows[q + 1])
            for i, x in enumerate(xs):
                if gone[i]:
                    flush()
                    rows = [[], [], [], []]
                    continue
                for j, (v, lap) in enumerate(((v0, 1.2), (v0 + 0.16 * (v1 - v0), 1.5), ((v0 + v1) * 0.5, 2.0), (min(1.0, v1 + 0.02), 2.6))):
                    y, z = hull_section(x, L, beam, depth, v)
                    c = wood_col(x, z, s, k, j)
                    if j == 0:
                        c = mix(c, SHIP_SEAM, 0.9)                                    # the black seam under the lap
                    elif j == 2:
                        if any(abs(x - b) < L / nx * 0.6 for b in butt[(s, k)]):
                            c = mix(c, SHIP_SEAM, 0.8)                                # a butt joint
                        elif i % 4 == 0 and z > wl(x) - 20.0 and h01(i, k, s, seed) > 0.35:
                            c = mix(c, SHIP_NAIL, 0.25)                               # a treenail
                    raw.cur = c
                    rows[j].append(raw.pt((x, s * (y + lap), z)))
            flush()
    # the frames inside, every 60 cm; at the breach some snapped short
    for i in range(0, nx + 1, 3):
        x = xs[i]
        for s in (1, -1):
            top = 0.97
            if s == 1 and -0.02 * L < x < 0.3 * L and rnd.random() < 0.45:
                top = rnd.uniform(0.35, 0.8)
            pts = []
            for j in range(9):
                y, z = hull_section(x, L, beam, depth, top * j / 8)
                pts.append((x, s * max(0.0, y - 7.0), z + 2.0))
            raw.cur = mix(SHIP_WOOD, SHIP_WET, 0.3)
            mm.tube(raw, pts, lambda t: (8.0, 10.0 - 2.0 * t), na=4, jag=(rnd, 6.0) if top < 0.9 else None)
    # the keel, the stem and the sternpost
    raw.cur = SHIP_WET
    mm.tube(raw, [(x, 0.0, -10.0) for x in xs[::5]], lambda t: (11.0, 15.0), na=6)
    stem = []
    for j in range(9):
        t = j / 8
        a = t * PI * 0.5
        stem.append((L * 0.5 - 60.0 + math.sin(a) * 90.0, 0.0, -10.0 + (1.0 - math.cos(a)) * (depth * 1.25 + 30.0)))
    raw.cur = mix(SHIP_WOOD, SHIP_GREY, 0.4)
    mm.tube(raw, stem, lambda t: (12.0, 14.0), na=6)
    raw.cur = SHIP_WET
    mm.tube(raw, [(-L * 0.5 + 10.0, 0.0, -10.0), (-L * 0.5 - 20.0, 0.0, depth * 1.12)], lambda t: (12.0, 14.0), na=6)
    # the gunwales, broken: to starboard gone over the breach, to port snapped in two with its ends hanging
    for s in (1, -1):
        segs = [(-L * 0.47, -0.04 * L), (0.33 * L, L * 0.47)] if s == 1 else [(-L * 0.47, -0.05 * L), (0.04 * L, L * 0.47)]
        for (xa, xb) in segs:
            pts = []
            n = 16
            for j in range(n + 1):
                x = xa + (xb - xa) * j / n
                y, z = hull_section(x, L, beam, depth, 1.0)
                pts.append((x, s * (y + 4.0), z + 6.0))
            raw.cur = mix(SHIP_GREY, SHIP_WOOD, 0.35)
            mm.tube(raw, pts, lambda t: (7.0, 8.0), na=5, jag=(rnd, 8.0))
        if s == -1:
            # the broken ends of the port rail sagging toward each other
            y, z = hull_section(-0.05 * L, L, beam, depth, 1.0)
            mm.tube(raw, [(-0.05 * L, -(y + 4.0), z + 6.0), (-0.02 * L, -(y + 18.0), z - 40.0)], lambda t: (6.5, 7.5), na=5, jag=(rnd, 6.0))
    # the deck: planks fore and aft at zd under the sheer, beams under them; stove in over the breach, a hole by the mast
    zd = depth * 0.84
    hx0, hx1, hy = -420.0, -170.0, 105.0
    raw.cur = SHIP_WOOD
    for bx in range(int(-L * 0.42), int(L * 0.4), 120):
        y, _ = hull_section(float(bx), L, beam, depth, 0.9)
        raw.cur = mix(SHIP_WOOD, SHIP_WET, 0.3)
        mm.tube(raw, [(float(bx), -y + 6.0, zd - 9.0), (float(bx), y - 6.0, zd - 9.0)], lambda t: (6.0, 6.0), na=4)
    n_pl = 16
    for p in range(n_pl):
        u0, u1 = -1.0 + 2.0 * p / n_pl + 0.006, -1.0 + 2.0 * (p + 1) / n_pl - 0.006
        tone = rnd.uniform(0.75, 1.15)
        run = [[], []]

        def flush_deck():
            if len(run[0]) >= 2:
                strip(raw, run[0], run[1])
                # the plank's edges (6 cm down), so a broken end shows its thickness
                strip(raw, run[0], [raw.pt((raw.pts[q][0], raw.pts[q][1], raw.pts[q][2] - 6.0)) for q in run[0]])
        for i, x in enumerate(xs):
            if not (-L * 0.42 < x < L * 0.4):
                continue
            y, _ = hull_section(x, L, beam, depth, 0.9)
            ya, yb = u0 * (y - 4.0), u1 * (y - 4.0)
            mid = 0.5 * (ya + yb)
            hole = (mid > 0.0 and 0.0 * L + 60.0 * math.sin(p * 1.9) < x < 0.27 * L + 70.0 * math.sin(p * 2.7))
            hole = hole or (hx0 < x < hx1 and abs(mid) < hy)                              # the hatch
            hole = hole or (380.0 + 40.0 * math.sin(p) < x < 640.0 + 50.0 * math.cos(p * 1.3) and -60.0 < mid < 150.0)
            if hole:
                flush_deck()
                run = [[], []]
                continue
            c = mix(SHIP_GREY, SHIP_WOOD, 0.35 + 0.3 * fbm(x / 90.0, p, 0.0, seed + 6))
            c = (c[0] * tone, c[1] * tone, c[2] * tone, c[3])
            raw.cur = c
            run[0].append(raw.pt((x, ya, zd)))
            raw.cur = mix(c, SHIP_SEAM, 0.25)
            run[1].append(raw.pt((x, yb, zd)))
        flush_deck()
    # the hatch: its coaming, the hold black under it, a cover board knocked askew
    raw.cur = mix(SHIP_GREY, SHIP_WOOD, 0.5)
    for (a_, b_) in (((hx0, -hy), (hx1, -hy)), ((hx1, -hy), (hx1, hy)), ((hx1, hy), (hx0, hy)), ((hx0, hy), (hx0, -hy))):
        mm.tube(raw, [(a_[0], a_[1], zd + 14.0), (b_[0], b_[1], zd + 14.0)], lambda t: (4.0, 15.0), na=4)
    raw.cur = (0.008, 0.007, 0.006, 0.95)
    strip(raw, [raw.pt((hx0, -hy, zd - 120.0)), raw.pt((hx1, -hy, zd - 120.0))], [raw.pt((hx0, hy, zd - 120.0)), raw.pt((hx1, hy, zd - 120.0))])
    raw.cur = mix(SHIP_GREY, SHIP_WOOD, 0.3)
    mm.tube(raw, [(hx1 + 10.0, hy - 40.0, zd + 22.0), (hx1 + 230.0, hy + 40.0, zd + 4.0)], lambda t: (30.0, 3.0), na=4, side=lambda p, T: (-T[1], T[0], 0.0))
    mm.tube(raw, [(hx0 + 30.0, -hy + 20.0, zd + 28.0), (hx1 - 20.0, -hy - 10.0, zd + 30.0)], lambda t: (28.0, 3.0), na=4, side=lambda p, T: (-T[1], T[0], 0.0))
    # the mast: a spar tapered from the keel step, split where it broke; a splinter standing from the break
    mx, top = 250.0, zd + 430.0
    raw.cur = mix(SHIP_GREY, SHIP_WOOD, 0.45)
    mast = [(mx, 0.0, 0.0), (mx - 6.0, 0.0, zd), (mx - 18.0, 4.0, zd + 220.0), (mx - 30.0, 8.0, top)]
    mm.tube(raw, mast, lambda t: (17.0 - 5.0 * t, 17.0 - 5.0 * t), na=10, jag=(rnd, 26.0))
    mm.tube(raw, [(mx - 26.0, 14.0, top - 30.0), (mx - 36.0, 16.0, top + 70.0)], lambda t: (5.0 - 4.0 * t, 3.0 - 2.5 * t), na=4)
    mm.tube(raw, [(mx - 33.0, 2.0, top - 20.0), (mx - 40.0, 0.0, top + 35.0)], lambda t: (4.0 - 3.5 * t, 2.5 - 2.0 * t), na=4)
    # the yard, hung by one end from the mast, its other end in the sea
    ya_ = (mx - 20.0, -60.0, top - 150.0)
    yb_ = (mx + 430.0, 470.0, wl(mx + 430.0) - 40.0)
    raw.cur = mix(SHIP_GREY, SHIP_WOOD, 0.5)
    mm.tube(raw, [ya_, vmul(vadd(ya_, yb_), 0.5), yb_], lambda t: (5.5 + 2.5 * math.sin(PI * t), 5.5 + 2.5 * math.sin(PI * t)), na=8)
    # the rigging, slack: shrouds from the masthead to the rail (two broken and trailing in the sea), halyards off the yard
    raw.cur = (0.07, 0.06, 0.045, 0.9)

    def rope(a_, b_, sag, n=10):
        pts = []
        for j in range(n + 1):
            t = j / n
            p = vadd(vmul(a_, 1.0 - t), vmul(b_, t))
            pts.append((p[0], p[1], p[2] - sag * 4.0 * t * (1.0 - t)))
        mm.tube(raw, pts, lambda t: (1.8, 1.8), na=4)
    for s in (1, -1):
        for k, dx in enumerate((-160.0, 0.0, 160.0)):
            y, z = hull_section(mx + dx, L, beam, depth, 1.0)
            end = (mx + dx, s * (y + 4.0), z + 6.0)
            if (s == 1 and k == 1) or (s == -1 and k == 0):
                end = (mx + dx - 140.0, s * (y + 160.0), wl(mx + dx - 140.0) - 60.0)            # broken, trailing in the water
            rope((mx - 28.0, s * 6.0, top - 40.0), end, 40.0 + 30.0 * k)
    t_ = vmul(vadd(ya_, yb_), 0.5)
    rope(t_, (t_[0] - 200.0, t_[1] + 260.0, wl(t_[0] - 200.0) - 80.0), 60.0)
    rope(yb_, (yb_[0] - 300.0, yb_[1] + 180.0, wl(yb_[0] - 300.0) - 90.0), 30.0)
    rope((mx - 28.0, 0.0, top - 30.0), ya_, 6.0, 4)                                       # the halyard it hangs by
    # the sail's rags hanging off the yard: torn strips, stained, a few dipping into the sea
    d_ = vnorm(vsub3(yb_, ya_))
    for r in range(7):
        t = 0.08 + 0.12 * r + rnd.uniform(-0.03, 0.03)
        if t > 0.92:
            break
        top_p = vadd(ya_, vmul(vsub3(yb_, ya_), t))
        wdt = rnd.uniform(35.0, 70.0)
        hang = rnd.uniform(140.0, 320.0)
        side = vnorm((d_[0], d_[1], 0.0)) if abs(d_[2]) < 0.99 else (1.0, 0.0, 0.0)
        a_ids, b_ids = [], []
        for j in range(7):
            u = j / 6
            sway = (35.0 * u * u * math.sin(r + 1.3), 50.0 * u * u * math.cos(r * 0.7), 0.0)
            w = wdt * (1.0 - 0.55 * u) * (0.8 + 0.4 * fbm(u * 4.0, r, 0.0, seed + 9))
            c0 = vadd(vadd(top_p, (0.0, 0.0, -hang * u)), sway)
            c = mix((0.3, 0.27, 0.19, 0.95), (0.15, 0.13, 0.09, 0.95), 0.4 + 0.5 * fbm(u * 3.0, r * 1.7, 0.0, seed + 10))
            if c0[2] < wl(c0[0]) + 20.0:
                c = mix(c, SHIP_WET, 0.6)
            raw.cur = c
            a_ids.append(raw.pt(vadd(c0, vmul(side, w * 0.5))))
            b_ids.append(raw.pt(vadd(vadd(c0, vmul(side, -w * 0.5)), (0.0, 0.0, -18.0 * u * fbm(r, u * 5.0, 1.0, seed + 11)))))
        strip(raw, a_ids, b_ids)
    save_coloured(raw, raw.cols, name, True)


def market_floor(name, seed, size=2600.0):
    """The market's paved square (origin its middle on the reef): flags of the pale stone laid in rows, each its own size
    and shade, worn round; here and there one lifted and tipped, one broken in two, one gone (the sand under it); silt
    drifted over its edges and against the stalls in smooth banks; weed on the flags in patches."""
    rnd = random.Random(seed)
    raw = CRaw()
    half = size * 0.5
    y = -half
    while y < half:
        h = rnd.uniform(110.0, 170.0)
        x = -half + rnd.uniform(-60.0, 0.0)
        while x < half:
            w = rnd.uniform(110.0, 200.0)
            cx, cy = x + w * 0.5, y + h * 0.5
            x += w
            if max(abs(cx), abs(cy)) > half - 40.0:
                continue
            roll = rnd.random()
            if roll < 0.05:
                continue                                                   # gone
            drift = 0.5 + 0.5 * fbm(cx / 500.0, cy / 500.0, 0.0, seed + 4)
            edge = max(abs(cx), abs(cy)) / half
            if drift + 0.4 * edge > 1.05:
                continue                                                   # under the silt
            tone = rnd.uniform(0.85, 1.1)
            c = mix(LIME_LO, LIME_HI, rnd.random())
            c = tuple(c[m] * tone for m in range(3)) + (c[3],)
            if fbm(cx / 300.0, cy / 300.0, 2.0, seed + 5) > 0.2:
                c = mix(c, (0.16, 0.2, 0.1, 0.8), 0.55)                   # weed
            c = mix(c, (0.35, 0.34, 0.27, 0.9), 0.3)                       # the sea's film
            raw.cur = c
            tilt = (0.0, 0.0)
            lift = 0.0
            if roll > 0.9:
                tilt = (rnd.uniform(-12.0, 12.0), rnd.uniform(-12.0, 12.0))
                lift = rnd.uniform(6.0, 22.0)
            ax = (vnorm((math.cos(math.radians(tilt[0])), 0.0, math.sin(math.radians(tilt[0])))), vnorm((0.0, math.cos(math.radians(tilt[1])), math.sin(math.radians(tilt[1])))), (0.0, 0.0, 1.0))
            ax = (ax[0], ax[1], vnorm(vcross(ax[0], ax[1])))
            if 0.8 < roll <= 0.9:
                # broken in two, the halves a little apart and tipped
                for s in (-1, 1):
                    raw.cur = c
                    stone(raw, (cx + s * w * 0.26, cy + rnd.uniform(-4, 4), -2.0 + rnd.uniform(0, 6)), (w * 0.24, h * 0.5 - 3.0, 9.0), ax, e=0.35, nu=4, nv=8,
                          disp=lambda p: 1.5 * fbm(p[0] / 30.0, p[1] / 30.0, p[2] / 30.0, seed + 6))
            else:
                stone(raw, (cx, cy, -2.0 + lift), (w * 0.5 - 3.0, h * 0.5 - 3.0, 9.0), ax, e=0.3, nu=4, nv=8,
                      disp=lambda p: 1.5 * fbm(p[0] / 30.0, p[1] / 30.0, p[2] / 30.0, seed + 6))
        y += h
    # the silt banks: a sheet over the square, under the flags where they lie, drifted up over its edges
    rows = []
    n = 52
    for i in range(n + 1):
        row = []
        for j in range(n + 1):
            x = -half - 300.0 + (size + 600.0) * i / n
            yy = -half - 300.0 + (size + 600.0) * j / n
            drift = 0.5 + 0.5 * fbm(x / 500.0, yy / 500.0, 0.0, seed + 4)
            edge = max(abs(x), abs(yy)) / half
            z = -14.0 + 40.0 * max(0.0, drift + 0.4 * edge - 0.9) + 6.0 * fbm(x / 90.0, yy / 90.0, 1.0, seed + 7) - 30.0 * max(0.0, edge - 1.05)
            raw.cur = mix((0.26, 0.26, 0.2, 0.95), (0.36, 0.35, 0.27, 0.95), 0.5 + 0.5 * fbm(x / 140.0, yy / 140.0, 3.0, seed + 8))
            row.append(raw.pt((x, yy, z)))
        rows.append(row)
    raw.grid(rows, lambda q: (0.0, 0.0, 1.0), wrap=False)
    save_coloured(raw, raw.cols, name, True)


def stall(name, seed, fallen=False):
    """A market stall's frame of the pale stone (origin the floor at its middle, the lintel along Y): two posts and a
    lintel, every face worn round and pitted, weed at the foot, coral on the lintel; fallen: one post broken off at a
    third, the lintel down at a slant against the other."""
    rnd = random.Random(seed)
    raw = HRaw(seed + 50) if False else CRaw()
    disp = lambda p: 4.0 * fbm(p[0] / 25.0, p[1] / 25.0, p[2] / 25.0, seed + 1) + 2.0 * fbm(p[0] / 8.0, p[1] / 8.0, p[2] / 8.0, seed + 2)

    def col(z, base):
        c = mix(LIME_LO, LIME_HI, base)
        c = mix(c, (0.35, 0.34, 0.27, 0.9), 0.25)
        if z < 50.0:
            c = mix(c, (0.15, 0.19, 0.09, 0.8), 0.6 * (1.0 - z / 50.0))
        return c
    for s in (-1, 1):
        h = 220.0 if not (fallen and s == -1) else 80.0
        raw.cur = col(0.0, rnd.random())
        stone(raw, (0.0, s * 100.0, h * 0.5), (22.0, 22.0, h * 0.5), e=0.3, nu=8, nv=12, disp=disp)
    raw.cur = col(230.0, rnd.random())
    if not fallen:
        stone(raw, (0.0, 0.0, 240.0), (30.0, 140.0, 18.0), e=0.3, nu=6, nv=14, disp=disp)
    else:
        a = math.radians(28.0)
        ax = ((1.0, 0.0, 0.0), (0.0, math.cos(a), math.sin(a)), (0.0, -math.sin(a), math.cos(a)))
        stone(raw, (10.0, 20.0, 120.0), (30.0, 140.0, 18.0), ax, e=0.3, nu=6, nv=14, disp=disp)
    save_coloured(raw, raw.cols, name, True)


def fountain(name, seed):
    """The market's fountain (origin the floor at its middle): a round basin of carved stone 4 m across, its rim worn and
    broken in one place, and on a fluted pedestal in its middle a leaping fish carved in the round, its mouth up."""
    rnd = random.Random(seed)
    raw = CRaw()
    disp = lambda p: 3.0 * fbm(p[0] / 25.0, p[1] / 25.0, p[2] / 25.0, seed + 1)
    # the basin's kerb: twelve dressed stones round it, each its own shade, a worn chamfer on their arrises, the joints
    # between them open a finger's breadth; one stone gone and another cracked across
    sec = [(-22.0, 2.0), (22.0, 2.0), (22.0, 56.0), (17.0, 64.0), (-17.0, 64.0), (-22.0, 56.0)]
    gone = rnd.randrange(12)
    for k in range(12):
        if k == gone:
            continue
        raw.cur = mix(LIME_LO, LIME_HI, rnd.uniform(0.3, 0.9))
        rows = []
        for i in range(7):
            a = 2 * PI * (k + 0.02 + 0.96 * i / 6) / 12
            row = []
            for (dr, z) in sec:
                r = 200.0 + dr
                p = (math.cos(a) * r, math.sin(a) * r, z)
                p = vadd(p, (0.0, 0.0, disp(p) * 0.6 - (2.5 if z > 60.0 and (i in (0, 6)) else 0.0)))
                row.append(raw.pt(p))
            rows.append(row)
        raw.grid(rows, lambda q: ((1.0 - 200.0 / max(1.0, math.hypot(q[0], q[1]))) * q[0], (1.0 - 200.0 / max(1.0, math.hypot(q[0], q[1]))) * q[1], q[2] - 32.0), wrap=True)
        for rr, o, a in ((rows[0], -1.0, 2 * PI * (k + 0.02) / 12), (rows[-1], 1.0, 2 * PI * (k + 0.98) / 12)):
            cc = [sum(raw.pts[j][m] for j in rr) / len(rr) for m in range(3)]
            raw.fan(rr, tuple(cc), (-math.sin(a) * o, math.cos(a) * o, 0.0))
    raw.cur = mix(LIME_LO, (0.3, 0.3, 0.24, 0.9), 0.5)
    ellipsoid(raw, (0.0, 0.0, 6.0), (190.0, 190.0, 8.0), nu=4, nv=24)
    raw.cur = mix(LIME_LO, LIME_HI, 0.4)
    mm.tube(raw, [(0.0, 0.0, 0.0), (0.0, 0.0, 120.0)], lambda t: (34.0 - 10.0 * t, 34.0 - 10.0 * t), na=16,
            disp=lambda p, t, th: 4.0 * abs(math.sin(th * 4.0)) + disp(p))
    # the fish (round 6: it read as a blob): a carp leaping out of the pedestal, carved in the round, its tail fin spread
    # on the pedestal's top, its body arched forward, laterally flat, its head up with the mouth open to the sky; eyes,
    # gill covers, a dorsal fin along its back, the pectoral and pelvic fins, rows of scales cut down its flanks
    stone_c, stone_d = mix(LIME_LO, LIME_HI, 0.75), mix(LIME_LO, (0.3, 0.29, 0.24, 0.9), 0.35)
    nb = 24
    spine = []
    for i in range(nb + 1):
        t = i / nb
        spine.append((-30.0 + 52.0 * math.sin(PI * t) - 10.0 * t, 0.0, 150.0 + 165.0 * t))

    def depth_at(t):      # half the body's depth (in its arch's plane)
        return 7.0 + 26.0 * math.sin(PI * min(1.0, 0.04 + t * 1.05)) ** 0.75 if t < 0.93 else 7.0 + 26.0 * math.sin(PI * 0.9) ** 0.75 * (1.0 - (t - 0.93) / 0.07 * 0.55)

    rings = mm.tube(raw, spine, lambda t: (depth_at(t) * 0.52, depth_at(t)), na=16, side=lambda p, T: (0.0, 1.0, 0.0), caps=False,
                    disp=lambda p, t, th: 0.8 * fbm(p[0] / 12.0, p[1] / 12.0, p[2] / 12.0, seed + 3))
    raw.cur = stone_c
    raw.fan(rings[0], vsub3(spine[0], (0.0, 0.0, 5.0)), (0.0, 0.0, -1.0))
    # its colours: the scales' rows cut down its flanks (dark lines between them), the gill cover's edge, paler belly
    for i, ring in enumerate(rings):
        t = i / nb
        for j, q in enumerate(ring):
            c = stone_c
            if 0.12 < t < 0.8 and (i % 2 == 0) != (j % 2 == 0):
                c = mix(c, stone_d, 0.55)
            if 0.79 < t < 0.83:
                c = mix(c, stone_d, 0.85)
            raw.cols[q] = c
    # the open mouth at the top: a dark hollow ringed by its lips
    top, tdir = spine[-1], vnorm(vsub3(spine[-1], spine[-2]))
    raw.cur = (0.12, 0.11, 0.09, 0.9)
    raw.fan(rings[-1], vsub3(top, vmul(tdir, 9.0)), vmul(tdir, -1.0))
    raw.cur = stone_c
    mm.tube(raw, [vsub3(top, vmul(tdir, 2.0)), vadd(top, vmul(tdir, 2.0))], lambda t: (8.5, 13.5), na=12, side=lambda p, T: (0.0, 1.0, 0.0), caps=False)
    # the eyes, the gill covers' curve
    for s in (-1, 1):
        e = spine[int(nb * 0.9)]
        raw.cur = (0.06, 0.055, 0.05, 0.6)
        ellipsoid(raw, vadd(e, (8.0, s * depth_at(0.9) * 0.5, 4.0)), (4.5, 3.5, 4.5), nu=4, nv=8)
        raw.cur = stone_d
        g = spine[int(nb * 0.8)]
        mm.tube(raw, [vadd(g, (-18.0, s * depth_at(0.8) * 0.5, -10.0)), vadd(g, (-2.0, s * (depth_at(0.8) * 0.53 + 1.5), 6.0)), vadd(g, (16.0, s * depth_at(0.8) * 0.5, 10.0))],
                lambda t: (1.6, 1.6), na=4)
    raw.cur = stone_c
    # the tail fin: two broad lobes spread on the pedestal, ribbed
    tb = spine[0]
    for (dx, dz) in ((-1.0, -0.55), (1.0, -0.55)):
        d = vnorm((dx, 0.0, dz))
        tip = vadd(tb, vmul(d, 62.0))
        n_ = vnorm(vcross(d, (0.0, 1.0, 0.0)))
        ellipsoid(raw, vadd(tb, vmul(d, 32.0)), (34.0, 3.5, 17.0), axes=(d, (0.0, 1.0, 0.0), n_), nu=5, nv=10)
        raw.cur = stone_d
        for r in range(3):
            rr = vnorm(vadd(d, vmul(n_, (r - 1) * 0.35)))
            mm.tube(raw, [vadd(tb, vmul(rr, 8.0)), vadd(tb, vmul(rr, 58.0))], lambda t: (1.6, 1.4), na=4)
        raw.cur = stone_c
    # the dorsal fin along the back (the arch's outer side, +X), the pelvic pair under, the pectorals behind the gills
    # (each fin: its root along the body's surface between t0 and t1 at angle ang round the body (0 the back, PI the
    # belly, +-PI/2 the flanks), standing out along the surface's normal, swept back)
    for (t0, t1, ang, hgt) in ((0.35, 0.65, 0.0, 22.0), (0.3, 0.42, PI * 0.72, 12.0), (0.3, 0.42, -PI * 0.72, 12.0), (0.72, 0.8, PI * 0.58, 17.0), (0.72, 0.8, -PI * 0.58, 17.0)):
        ia, ib = int(nb * t0), int(nb * t1)
        a_ids, b_ids = [], []
        for i in range(ia, ib + 1):
            t = i / nb
            p = spine[i]
            tan = vnorm(vsub3(spine[min(nb, i + 1)], spine[max(0, i - 1)]))
            back = vnorm(vcross((0.0, 1.0, 0.0), tan))
            if back[0] < 0.0:
                back = vmul(back, -1.0)
            nrm = vnorm(vadd(vmul(back, math.cos(ang)), (0.0, math.sin(ang), 0.0)))
            surf = vadd(p, vadd(vmul(back, math.cos(ang) * depth_at(t) * 0.92), (0.0, math.sin(ang) * depth_at(t) * 0.5, 0.0)))
            u = (i - ia) / max(1, ib - ia)
            h = hgt * math.sin(PI * min(1.0, 0.08 + u * 1.0)) ** 0.7
            a_ids.append(raw.pt(surf))
            b_ids.append(raw.pt(vadd(vadd(surf, vmul(nrm, h)), vmul(tan, -h * 0.55))))
        strip(raw, a_ids, b_ids)
        side_off = vmul(vnorm(vcross(tan, nrm)), 2.5)
        strip(raw, b_ids, [raw.pt(vadd(raw.pts[q], side_off)) for q in a_ids])
    raw.cur = (0.6, 0.26, 0.14, 0.85)
    for c in range(5):
        p = spine[rnd.randrange(4, 18)]
        ellipsoid(raw, vadd(p, (rnd.uniform(-14, 14), rnd.choice((-1, 1)) * 14.0, rnd.uniform(-5, 10))), (7.0, 7.0, 5.0), nu=4, nv=6)
    save_coloured(raw, raw.cols, name, True)


# ------------------------------------------------------------------------------------------------ boulders for the aprons

def boulder(name, seed):
    """A fallen block of the stacks' bedded limestone 2 m across (origin its foot's middle): its beds stepping, its arrises
    broken, dark and wet with weed and barnacles on its lower half, a little paler and dry over it."""
    rnd = random.Random(seed)
    raw = CRaw()
    beds = [rnd.uniform(-0.3, 0.3) for _ in range(6)]

    def disp(p):
        k = int((p[2] + 100.0) // 45.0)
        return 14.0 * beds[k % 6] + 10.0 * fbm(p[0] / 60.0, p[1] / 60.0, p[2] / 60.0, seed + 1) + 4.0 * fbm(p[0] / 18.0, p[1] / 18.0, p[2] / 18.0, seed + 2)

    class BCol(CRaw):
        def pt(self_, p):
            u = (p[2] + 20.0) / 140.0
            c = mix((0.3, 0.29, 0.24, 0.6), mix(LIME_LO, LIME_HI, 0.5 + 0.5 * fbm(p[0] / 50.0, p[1] / 50.0, p[2] / 30.0, seed + 6)), smooth(0.15, 0.55, u))
            c = mix(c, (0.4, 0.38, 0.32, 0.85), 0.25 * (0.5 + 0.5 * fbm(p[0] / 40.0, p[1] / 40.0, p[2] / 40.0, seed + 3)))
            if u < 0.3 and fbm(p[0] / 30.0, p[1] / 30.0, p[2] / 30.0, seed + 4) > 0.0:
                c = mix(c, WEED, 0.7)
            elif u < 0.7 and fbm(p[0] / 12.0, p[1] / 12.0, p[2] / 12.0, seed + 5) > 0.35:
                c = mix(c, BARNACLE, 0.6)
            self_.cur = c
            return CRaw.pt(self_, p)
    raw = BCol()
    sx, sy, sz = rnd.uniform(80.0, 120.0), rnd.uniform(60.0, 95.0), rnd.uniform(55.0, 80.0)
    stone(raw, (0.0, 0.0, sz - 20.0), (sx, sy, sz), e=0.55, nu=22, nv=36, disp=disp)
    # (round 5 second pass: a smooth loaf. Broken off the stack: five fracture planes shear its sides and top flat, so
    # it stands in sharp-edged faces like the stacks' fallen blocks)
    planes = []
    for k in range(7):
        a = 2 * PI * k / 7 + rnd.uniform(-0.5, 0.5)
        tilt = rnd.uniform(-0.35, 0.7) if k < 6 else rnd.uniform(0.75, 1.0)
        n = vnorm((math.cos(a) * (1.0 - abs(tilt) * 0.5), math.sin(a) * (1.0 - abs(tilt) * 0.5), tilt))
        ext = abs(n[0]) * sx + abs(n[1]) * sy + abs(n[2]) * sz
        planes.append((n, ext * rnd.uniform(0.55, 0.85) + (sz - 20.0) * n[2]))
    bands = [rnd.uniform(-10.0, sz * 1.6) for _ in range(3)]
    for i, p in enumerate(raw.pts):
        q = p
        for (n, d) in planes:
            h = q[0] * n[0] + q[1] * n[1] + q[2] * n[2] - d
            if h > 0.0:
                q = vsub3(q, vmul(n, h - 1.5 * fbm(q[0] / 14.0, q[1] / 14.0, q[2] / 14.0, seed + 7)))
        rd = vnorm((q[0], q[1], (q[2] - (sz - 20.0)) * 0.4))
        g = 5.0 * fbm(q[0] / 26.0, q[1] / 26.0, q[2] / 26.0, seed + 8) + 2.0 * fbm(q[0] / 8.0, q[1] / 8.0, q[2] / 8.0, seed + 9)
        for bz in bands:
            g -= 6.0 * max(0.0, 1.0 - abs(q[2] - bz) / 6.0)             # the beds' soft partings, weathered back
        raw.pts[i] = vadd(q, vmul(rd, g))
    save_coloured(raw, raw.cols, name, True)


# ------------------------------------------------------------------------------------------------ mangroves

BARK_LO, BARK_HI, LEAF_LO, LEAF_HI = (0.09, 0.075, 0.058, 0.9), (0.18, 0.155, 0.12, 0.88), (0.03, 0.065, 0.022, 0.55), (0.075, 0.12, 0.038, 0.5)
LEAF_OLD = (0.32, 0.27, 0.06, 0.6)


def mangrove_leaves(raw, tip, out, rnd, n=16, size=1.0):
    """A rosette of leaves at a twig's tip: elliptic blades on short stalks, fanned round the twig in two whorls (the
    inner ones held up, the outer spread), each blade folded along its midrib and arched, glossy (round 6: flat cards
    read only from one side: folded and in whorls they read from the side and from above)."""
    out = vnorm(out)
    side = vnorm(vcross(out, (0.0, 0.0, 1.0))) if abs(out[2]) < 0.95 else (1.0, 0.0, 0.0)
    up = vnorm(vcross(side, out))
    for k in range(n):
        inner = k % 3 == 0
        a = 2 * PI * k / n + rnd.uniform(-0.25, 0.25)
        ring = vnorm(vadd(vmul(side, math.cos(a)), vmul(up, math.sin(a))))
        lift = 0.75 if inner else 0.25
        d = vnorm(vadd(vadd(vmul(ring, 0.55 if inner else 0.85), vmul(out, 0.45 + 0.3 * rnd.random())), (0.0, 0.0, lift)))
        L = rnd.uniform(18.0, 26.0) * size
        W = L * rnd.uniform(0.38, 0.48)
        base = vadd(vadd(tip, vmul(out, rnd.uniform(-14.0, 6.0) * size)), vmul(d, 3.0))
        nrm = vnorm(vcross(vcross(d, (0.0, 0.0, 1.0)), d)) if abs(d[2]) < 0.97 else (1.0, 0.0, 0.0)
        sd = vnorm(vcross(d, nrm))
        c = mix(LEAF_LO, LEAF_HI, rnd.random())
        if rnd.random() < 0.03:
            c = LEAF_OLD
        a_ids, m_ids, b_ids = [], [], []
        fold = rnd.uniform(0.28, 0.45)
        for i in range(5):
            t = i / 4
            w = W * 0.5 * math.sin(PI * min(1.0, 0.06 + t * 0.94)) ** 0.8
            q = vadd(vadd(base, vmul(d, L * t)), vmul(nrm, 0.1 * L * math.sin(PI * t) - 0.22 * L * t * t))
            raw.cur = mix(c, (c[0] * 0.7, c[1] * 0.8, c[2] * 0.6, c[3]), 0.5)
            m_ids.append(raw.pt(q))
            raw.cur = c
            a_ids.append(raw.pt(vadd(vadd(q, vmul(sd, w)), vmul(nrm, -fold * w))))
            b_ids.append(raw.pt(vadd(vadd(q, vmul(sd, -w)), vmul(nrm, -fold * w))))
        strip(raw, a_ids, m_ids)
        strip(raw, m_ids, b_ids)


def mangrove(name, seed, H=620.0):
    """A red mangrove 6 m tall (origin the mud at its trunk): its trunk standing on a cage of prop roots that arch out
    and down into the mud (some forking on the way), its limbs forking into a rounded crown, drop roots hanging straight
    from the limbs, some into the mud; each twig ends in a rosette of dark glossy leaves, a few yellowed; grey-brown bark."""
    rnd = random.Random(seed)
    raw = CRaw()
    base_z, top_z = H * 0.22, H * 0.52
    lean = (rnd.uniform(-25, 25), rnd.uniform(-25, 25))
    trunk_top = (lean[0], lean[1], top_z)
    raw.cur = BARK_LO
    mm.tube(raw, [(0.0, 0.0, base_z - 20.0), (lean[0] * 0.4, lean[1] * 0.4, (base_z + top_z) * 0.5), trunk_top], lambda t: (17.0 - 5.0 * t, 16.0 - 5.0 * t), na=9,
            disp=lambda p, t, th: 1.5 * fbm(p[0] / 8.0, p[1] / 8.0, p[2] / 8.0, seed + 3))
    # the prop roots: arching out from the trunk's lower half, down into the mud; a few fork on the way
    n_roots = 16
    for r in range(n_roots):
        a = 2 * PI * r / n_roots + rnd.uniform(-0.18, 0.18)
        z0 = rnd.uniform(base_z - 10.0, top_z * 0.85)
        reach = rnd.uniform(150.0, 260.0) * (0.7 + 0.5 * z0 / top_z)
        lift = rnd.uniform(25.0, 60.0)
        pts = []
        for j in range(11):
            t = j / 10
            rr = 10.0 + reach * t
            z = z0 + lift * math.sin(PI * t * 0.6) - (z0 + 25.0) * smooth(0.0, 1.0, t) ** 1.6
            pts.append((math.cos(a) * rr + lean[0] * (1.0 - t) * z0 / top_z, math.sin(a) * rr + lean[1] * (1.0 - t) * z0 / top_z, z))
        raw.cur = mix(BARK_LO, BARK_HI, rnd.random() * 0.8)
        rad0 = rnd.uniform(5.0, 7.5)
        mm.tube(raw, pts, lambda t, rad0=rad0: (rad0 - 2.2 * t, rad0 - 2.2 * t), na=6)
        if rnd.random() < 0.45:
            k = rnd.randint(4, 6)
            q = pts[k]
            a2 = a + rnd.choice((-1, 1)) * rnd.uniform(0.35, 0.6)
            r2 = rnd.uniform(60.0, 110.0)
            sub = []
            for j in range(7):
                t = j / 6
                sub.append((q[0] + math.cos(a2) * r2 * t, q[1] + math.sin(a2) * r2 * t, q[2] + 15.0 * math.sin(PI * t * 0.5) - (q[2] + 22.0) * t * t))
            mm.tube(raw, sub, lambda t: (3.6 - 1.4 * t, 3.6 - 1.4 * t), na=5)
    # the limbs: forking twice into the crown; each twig's end a leaf rosette; drop roots from the limbs
    tips = []

    def branch(p0, d, L, rad, depth):
        p1 = vadd(p0, vmul(vnorm(d), L))
        mid = vadd(vmul(vadd(p0, p1), 0.5), (rnd.uniform(-12, 12), rnd.uniform(-12, 12), rnd.uniform(-6, 10)))
        raw.cur = mix(BARK_LO, BARK_HI, 0.3 + 0.5 * rnd.random())
        mm.tube(raw, [p0, mid, p1], lambda t: (rad * (1.0 - 0.35 * t), rad * (1.0 - 0.35 * t)), na=6 if depth < 2 else 4)
        if depth < 1 and rnd.random() < 0.7:
            raw.cur = BARK_LO
            g = vadd(mid, (rnd.uniform(-8, 8), rnd.uniform(-8, 8), 0.0))
            mm.tube(raw, [g, (g[0] + rnd.uniform(-10, 10), g[1] + rnd.uniform(-10, 10), -18.0 if rnd.random() < 0.6 else g[2] * rnd.uniform(0.35, 0.6))], lambda t: (2.4, 2.0), na=4)
        if depth >= 2:
            tips.append((mid, d, 0.8))
        if depth >= 3:
            tips.append((p1, d, 1.0))
            return
        for k in range(2 if depth < 2 else 3):
            yaw = math.atan2(d[1], d[0]) + rnd.uniform(-0.7, 0.7)
            pitch = math.asin(max(-1.0, min(1.0, vnorm(d)[2]))) * 0.6 + rnd.uniform(-0.15, 0.25)
            nd = (math.cos(pitch) * math.cos(yaw), math.cos(pitch) * math.sin(yaw), math.sin(pitch))
            branch(p1, nd, L * rnd.uniform(0.58, 0.75), rad * 0.62, depth + 1)
    n_limbs = 4
    for b in range(n_limbs):
        a = 2 * PI * b / n_limbs + rnd.uniform(-0.35, 0.35)
        pitch = rnd.uniform(0.45, 0.8)
        d = (math.cos(pitch) * math.cos(a), math.cos(pitch) * math.sin(a), math.sin(pitch))
        branch(trunk_top, d, rnd.uniform(95.0, 125.0), 10.0, 0)
    branch(trunk_top, (0.05, 0.0, 1.0), 95.0, 9.0, 1)
    for (p, d, k) in tips:
        mangrove_leaves(raw, p, d, rnd, n=16, size=1.45 * k)
        for m in range(2):
            q = vadd(p, (rnd.uniform(-40, 40), rnd.uniform(-40, 40), rnd.uniform(-15, 25)))
            mangrove_leaves(raw, q, vadd(d, (rnd.uniform(-0.7, 0.7), rnd.uniform(-0.7, 0.7), 0.35)), rnd, n=12, size=1.3 * k)
    save_coloured(raw, raw.cols, name, True)


# ------------------------------------------------------------------------------------------------ terrace walls (decor)

TW_LO, TW_HI, TW_LICH_G, TW_DARK = (0.25, 0.225, 0.185, 0.92), (0.37, 0.335, 0.275, 0.9), (0.42, 0.44, 0.37, 0.95), (0.1, 0.09, 0.075, 0.95)


def terrace_wall(name, seed, L=400.0, H=85.0):
    """A dry-stone terrace wall 4 m along Y (round 6: the decor's walls read as rows of white blocks): origin the ground
    at the middle of its foot, its face toward +X (downhill), H high over the ground and 25 cm into it, battered back;
    rubble stones of the land's weathered grey-brown laid in rough courses without mortar, each its own size and shade,
    grey-green and orange lichen on the top ones, dark in the gaps; its top course uneven with a stone or two gone; the
    back a rougher face into the bank; a few stones fallen at the foot."""
    rnd = random.Random(seed)
    raw = CRaw()
    # the hearting: dark between the stones
    raw.cur = TW_DARK
    hb = [raw.pt((x - (z + 25.0) * 0.12 if x > 0 else x, y, z)) for z in (-25.0, H - 14.0) for (x, y) in ((-26.0, -L * 0.5), (4.0, -L * 0.5), (4.0, L * 0.5), (-26.0, L * 0.5))]
    for a, b, c, d, out in ((0, 1, 2, 3, (0, 0, -1)), (4, 5, 6, 7, (0, 0, 1)), (1, 2, 6, 5, (1, 0, 0)), (3, 0, 4, 7, (-1, 0, 0))):
        raw.face(hb[a], hb[b], hb[c], out)
        raw.face(hb[a], hb[c], hb[d], out)

    def col(top):
        c = mix(TW_LO, TW_HI, rnd.random())
        c = tuple(c[m] * (0.88 + 0.22 * rnd.random()) for m in range(3)) + (c[3],)
        r_ = rnd.random()
        if r_ < (0.3 if top else 0.12):
            c = mix(c, TW_LICH_G, 0.55)
        elif r_ < (0.4 if top else 0.16):
            c = mix(c, LICHEN, 0.4)
        return c
    z = -25.0
    k = 0
    while z < H - 6.0:
        ch = rnd.uniform(17.0, 26.0)
        if z + ch > H:
            ch = H - z
        top = z + ch >= H - 6.0
        for face in (1.0, -1.0):
            y = -L * 0.5 - rnd.uniform(0.0, 25.0)
            while y < L * 0.5 - 6.0:
                ln = rnd.uniform(24.0, 54.0)
                y1 = min(L * 0.5, y + ln)
                if top and face > 0 and rnd.random() < 0.08:
                    y = y1 + 1.5                                                   # a stone gone from the top
                    continue
                if y1 - y > 8.0:
                    batter = (z + 25.0 + ch * 0.5) * 0.12
                    dp = rnd.uniform(16.0, 24.0)
                    cx = (16.0 - batter - dp * 0.5 + rnd.uniform(-2.5, 2.5)) if face > 0 else (-24.0 - dp * 0.5 + 6.0)
                    hh = ch * rnd.uniform(0.78, 1.0)
                    yaw, roll = rnd.uniform(-0.1, 0.1), rnd.uniform(-0.08, 0.08)
                    ax = ((math.cos(yaw), math.sin(yaw), 0.0), (-math.sin(yaw) * math.cos(roll), math.cos(yaw) * math.cos(roll), math.sin(roll)), (0.0, -math.sin(roll), math.cos(roll)))
                    raw.cur = col(top)
                    stone(raw, (cx, (y + y1) * 0.5, z + hh * 0.5 + rnd.uniform(-1.0, 1.5)), (dp * 0.5, (y1 - y) * 0.5 - 1.2, hh * 0.5 - 0.8), ax,
                          e=rnd.uniform(0.35, 0.6), nu=5, nv=10,
                          disp=lambda p, s=k * 131 + int(y): 2.2 * fbm(p[0] / 16.0, p[1] / 16.0, p[2] / 16.0, seed + s % 97))
                y = y1 + rnd.uniform(0.5, 2.5)
                k += 1
        z += ch
    # the top: a few cap stones laid across, uneven
    y = -L * 0.5 + rnd.uniform(0.0, 30.0)
    while y < L * 0.5 - 20.0:
        w = rnd.uniform(18.0, 30.0)
        if rnd.random() < 0.75:
            raw.cur = col(True)
            yaw = rnd.uniform(-0.15, 0.15)
            ax = ((math.cos(yaw), math.sin(yaw), 0.0), (-math.sin(yaw), math.cos(yaw), 0.0), (0.0, 0.0, 1.0))
            stone(raw, (-6.0 + rnd.uniform(-3, 3), y + w * 0.5, H + rnd.uniform(4.0, 8.0)), (24.0, w * 0.5 - 1.0, rnd.uniform(5.0, 9.0)), ax, e=0.45, nu=5, nv=10,
                  disp=lambda p, s=int(y): 1.8 * fbm(p[0] / 14.0, p[1] / 14.0, p[2] / 14.0, seed + s % 89))
        y += w + rnd.uniform(1.0, 4.0)
    # stones fallen at the foot
    for f in range(rnd.randint(2, 4)):
        raw.cur = col(rnd.random() < 0.4)
        yaw = rnd.uniform(0, PI)
        ax = ((math.cos(yaw), math.sin(yaw), 0.0), (-math.sin(yaw), math.cos(yaw), 0.0), (0.0, 0.0, 1.0))
        sz = rnd.uniform(10.0, 22.0)
        stone(raw, (rnd.uniform(40.0, 110.0), rnd.uniform(-L * 0.45, L * 0.45), sz * 0.35), (sz * 1.3, sz, sz * 0.75), ax, e=0.45, nu=5, nv=10,
              disp=lambda p, s=f: 2.0 * fbm(p[0] / 14.0, p[1] / 14.0, p[2] / 14.0, seed + 50 + s))
    save_coloured(raw, raw.cols, name, True)


# ------------------------------------------------------------------------------------------------ a thatched roof

def thatch_roof(name, seed, L=700.0, W=560.0, rise=260.0):
    """A thatched gable roof (origin the middle of its eaves' plane, the ridge along X): reed laid in courses, each
    course's butt ends standing out over the one below in a ragged step, the eaves 30 cm thick and cut ragged, the
    ridge capped with a roll bound down; weathered grey-gold, the reed's stalks in fine streaks down the slope, darker
    and mossed low down where the rain runs, the butt ends dark."""
    rnd = random.Random(seed)
    raw = CRaw()
    nx = 64
    courses = 7
    for s in (1, -1):
        for k in range(courses):
            v0, v1 = k / courses, min(1.0, (k + 1) / courses + 0.06)
            lift = 9.0 * (courses - k) / courses   # (each course stands proud of the one above)
            rows = []
            for i in range(nx + 1):
                x = -L * 0.5 - 30.0 + (L + 60.0) * i / nx
                row = []
                for j in range(4):
                    v = v0 + (v1 - v0) * j / 3
                    y = s * (W * 0.5 + 40.0) * (1.0 - v)
                    z = rise * v + 30.0 + lift * (1.0 - j / 3) + 4.0 * fbm(x / 50.0, y / 50.0, k, seed + 1)
                    if j == 0:
                        rag = fbm(x / 9.0, s * 3.0 + k, 0.0, seed + 2)
                        z -= 6.0 * (0.5 + 0.5 * rag)
                        y += s * 7.0 * (0.5 + 0.5 * fbm(x / 14.0, s + k, 1.0, seed + 3))
                    streak = 0.5 + 0.5 * math.sin(x / 3.1 + 5.0 * fbm(x / 40.0, k, 0.0, seed + 4))
                    tone = 0.5 + 0.5 * fbm(x / 120.0, v * 3.0, s, seed + 5)
                    c = mix((0.3, 0.25, 0.15, 0.95), (0.5, 0.43, 0.27, 0.95), 0.25 + 0.45 * streak * (0.6 + 0.4 * tone) + 0.2 * v)
                    if j == 0:
                        c = mix(c, (0.15, 0.12, 0.07, 0.95), 0.45)
                    moss = fbm(x / 70.0, v * 4.0, s + 9.0, seed + 6) * (1.0 - v)
                    if moss > 0.25:
                        c = mix(c, (0.13, 0.15, 0.06, 0.9), min(0.7, (moss - 0.25) * 3.0))
                    raw.cur = c
                    row.append(raw.pt((x, y, z)))
                rows.append(row)
            raw.grid(rows, lambda q: (0.0, q[1] * 0.3, 1.0), wrap=False)
            # the course's butt ends: a ragged face down to the course below
            butt = []
            for i in range(nx + 1):
                p = raw.pts[rows[i][0]]
                raw.cur = (0.12, 0.1, 0.06, 0.95)
                butt.append(raw.pt((p[0], p[1] - s * 3.0, p[2] - (14.0 if k else 32.0))))
            strip(raw, [rows[i][0] for i in range(nx + 1)], butt)
        # the underside under the eaves (a flat dark soffit)
        raw.cur = (0.14, 0.11, 0.07, 0.95)
        a_ids = [raw.pt((-L * 0.5 - 30.0 + (L + 60.0) * i / 8, s * (W * 0.5 + 40.0), -2.0)) for i in range(9)]
        b_ids = [raw.pt((-L * 0.5 - 30.0 + (L + 60.0) * i / 8, s * (W * 0.5 - 40.0), 20.0)) for i in range(9)]
        strip(raw, a_ids, b_ids)
    # the gables' edges: a rolled verge of thatch down each end
    for e in (-1, 1):
        x = e * (L * 0.5 + 30.0)
        for s in (1, -1):
            raw.cur = (0.28, 0.23, 0.14, 0.95)
            mm.tube(raw, [(x, s * (W * 0.5 + 40.0), 18.0), (x, 0.0, rise + 34.0)], lambda t: (14.0, 12.0), na=7)
    # the ridge: a capping roll bound down with withies
    raw.cur = (0.26, 0.21, 0.13, 0.95)
    mm.tube(raw, [(-L * 0.5 - 34.0, 0.0, rise + 36.0), (L * 0.5 + 34.0, 0.0, rise + 36.0)], lambda t: (30.0, 20.0), na=10)
    for i in range(9):
        x = -L * 0.5 + L * i / 8
        raw.cur = (0.16, 0.13, 0.08, 0.95)
        mm.tube(raw, [(x, -31.0, rise + 30.0), (x, 0.0, rise + 57.0), (x, 31.0, rise + 30.0)], lambda t: (3.0, 3.0), na=4)
    save_coloured(raw, raw.cols, name, True)


# ------------------------------------------------------------------------------------------------ coral heads
# (the coral optimization: the decor's 3292 coral heads were limbs, balls and lathes in each cell's code mesh, 1.48 M
# vertices; now one made shape per kind and colour (WROceanScenery OcCoral, M_OceanPaint, instanced))

CORAL_COLS = {
    "Orange": ((0.447, 0.117, 0.047, 0.82), (0.62, 0.3, 0.16, 0.8)),
    "Pink": ((0.484, 0.211, 0.235, 0.82), (0.66, 0.42, 0.44, 0.8)),
    "Cream": ((0.51, 0.457, 0.358, 0.84), (0.7, 0.66, 0.56, 0.82)),
    "FanPink": ((0.43, 0.15, 0.2, 0.8), (0.6, 0.3, 0.36, 0.78)),
    "FanPurple": ((0.25, 0.08, 0.3, 0.8), (0.42, 0.2, 0.48, 0.78)),
    "FanRed": ((0.5, 0.1, 0.05, 0.8), (0.66, 0.24, 0.12, 0.78)),
}


class CoralRaw(CRaw):
    """A coral's points coloured by where they are: its colour darker at the foot, paler toward the tips (Up the height
    over which it pales), patches of shade and a scatter of polyp dots."""

    def __init__(self, base, tip, seed, up):
        CRaw.__init__(self)
        self.base, self.tip, self.seed, self.up = base, tip, seed, up
        self.tipk = None    # set while a branch is laid: 0..1 along it (its tip paler)

    def pt(self, p):
        s = self.seed
        h = max(0.0, min(1.0, p[2] / self.up))
        k = h if self.tipk is None else max(h * 0.5, self.tipk)
        c = mix(self.base, self.tip, k ** 1.5)
        c = mix(c, tuple(v * 0.7 for v in c[:3]) + (c[3],), 0.5 * smooth(0.1, 0.5, fbm(p[0] / 18.0, p[1] / 18.0, p[2] / 18.0, s + 1)))
        if fbm(p[0] / 3.5, p[1] / 3.5, p[2] / 3.5, s + 2) > 0.38:
            c = mix(c, tuple(v * 0.55 for v in c[:3]) + (c[3],), 0.7)            # a polyp's cup
        c = mix(c, (0.16, 0.15, 0.1, 0.9), 0.55 * smooth(6.0, 0.0, p[2]))       # the sand-dark foot
        self.cur = c
        return CRaw.pt(self, p)


def coral_branch(raw, p0, d, length, r0, r1, rnd, k0=0.0, k1=1.0, n=6, wob=0.15):
    """A tapered branch from p0 along d (bending a little up), its tip rounded; returns its end and direction."""
    pts = []
    dd = vnorm(d)
    p = p0
    step = length / n
    for i in range(n + 1):
        pts.append(p)
        dd = vnorm(vadd(dd, (rnd.uniform(-wob, wob), rnd.uniform(-wob, wob), 0.06)))
        p = vadd(p, vmul(dd, step))
    raw.tipk = None

    def rad(t):
        raw.tipk = k0 + (k1 - k0) * t
        return (r0 + (r1 - r0) * t, r0 + (r1 - r0) * t)
    mm.tube(raw, pts, rad, na=7)
    raw.tipk = None
    return pts[-1], dd


def coral_head(name, seed, variant, colour):
    """A coral head at Scale 1 (S = 1 m; origin on the sand at its foot): 0 a staghorn thicket of forking branches, 1 a
    brain coral's ridged and grooved dome, 2 a table coral's scalloped plate on its stalk, 3 a clump of knobbly pillars,
    4 a sea fan (a lattice of branches in one plane on a short stalk), 5 a knot of finger coral."""
    rnd = random.Random(seed)
    lo, hi = CORAL_COLS[colour]
    S = 100.0
    if variant == 0:
        raw = CoralRaw(lo, hi, seed, 90.0)
        raw.tipk = 0.0
        ellipsoid(raw, (0.0, 0.0, 3.0), (16.0, 16.0, 9.0), nu=5, nv=10)
        raw.tipk = None
        nb = 9
        for b in range(nb):
            a = 2 * PI * b / nb + rnd.uniform(-0.3, 0.3)
            el = math.radians(rnd.uniform(28.0, 68.0))
            d = (math.cos(el) * math.cos(a), math.cos(el) * math.sin(a), math.sin(el))
            p1, d1 = coral_branch(raw, (math.cos(a) * 6.0, math.sin(a) * 6.0, 4.0), d, S * rnd.uniform(0.45, 0.65), 7.0, 5.0, rnd, 0.0, 0.5)
            for f in range(rnd.randint(1, 3)):
                side = vnorm(vcross(d1, (0.0, 0.0, 1.0))) if abs(d1[2]) < 0.95 else (1.0, 0.0, 0.0)
                d2 = vnorm(vadd(vadd(d1, vmul(side, rnd.uniform(-0.7, 0.7))), (0.0, 0.0, rnd.uniform(0.3, 0.7))))
                coral_branch(raw, vsub3(p1, vmul(d1, 4.0)), d2, S * rnd.uniform(0.3, 0.5), 5.2, 1.8, rnd, 0.5, 1.0, n=5)
    elif variant == 1:
        raw = CoralRaw(lo, hi, seed, 60.0)
        raw.tipk = None
        # the dome, its meandering ridges and grooves (the grooves darker)
        nu, nv = 44, 110
        R, Hh, zc = 55.0, 36.0, 14.0
        rows = []
        for i in range(nu + 1):
            lat = -0.12 * PI + 0.62 * PI * i / nu
            row = []
            for j in range(nv):
                lon = 2 * PI * j / nv
                x, y = math.cos(lat) * math.cos(lon) * R, math.cos(lat) * math.sin(lon) * R
                z = zc + math.sin(lat) * Hh
                w = fbm(x / 26.0, y / 26.0, z / 26.0, seed + 5) * 5.0
                g = math.sin(x * 0.42 + y * 0.16 + z * 0.2 + w * 2.6)
                g = math.tanh(2.5 * g)
                lump = 3.0 * fbm(x / 40.0, y / 40.0, z / 40.0, seed + 6)
                n_ = vnorm((x, y, (z - zc) * (R / Hh) ** 2))
                dr = 3.2 * g * smooth(-0.1, 0.25, math.sin(lat)) + lump
                p = vadd((x, y, z), vmul(n_, dr))
                if i == 0:
                    p = (p[0], p[1], min(p[2], 2.0))
                raw.pt(p)
                if g < -0.35:
                    raw.cols[-1] = mix(raw.cols[-1], tuple(v * 0.5 for v in lo[:3]) + (lo[3],), 0.6)
                elif g > 0.5:
                    raw.cols[-1] = mix(raw.cols[-1], hi, 0.35)
                row.append(len(raw.pts) - 1)
            rows.append(row)
        raw.grid(rows, lambda q: (q[0], q[1], q[2] - zc))
        raw.fan(rows[-1], (0.0, 0.0, zc + Hh + 1.0), (0.0, 0.0, 1.0))
    elif variant == 2:
        raw = CoralRaw(lo, hi, seed, 90.0)
        coral_branch(raw, (0.0, 0.0, -2.0), (0.04, 0.02, 1.0), 72.0, 10.0, 7.0, rnd, 0.0, 0.3, n=5, wob=0.04)
        # the plate: cupped a little, its rim scalloped, radial ridges over it; the underside darker
        nr, na = 10, 48
        Rp, zt = 96.0, 72.0
        top, bot = [], []
        for i in range(nr + 1):
            rr = Rp * i / nr
            rt, rb = [], []
            for j in range(na):
                a = 2 * PI * j / na
                sc = 1.0 + 0.07 * math.sin(a * 7.0 + seed) + 0.04 * math.sin(a * 17.0 + seed * 2) if i == nr else 1.0
                r_ = rr * sc
                x, y = math.cos(a) * r_, math.sin(a) * r_
                lift = 9.0 * (rr / Rp) ** 2 + 2.0 * fbm(x / 30.0, y / 30.0, 0.0, seed + 3)
                ridge = 1.2 * math.sin(a * 36.0) * (rr / Rp)
                raw.tipk = 0.3 + 0.7 * (rr / Rp)
                rt.append(raw.pt((x, y, zt + 6.0 + lift + ridge)))
                raw.tipk = 0.0
                rb.append(raw.pt((x * 0.98, y * 0.98, zt - 2.0 + lift * 0.9)))
            top.append(rt)
            bot.append(rb)
        raw.tipk = None
        raw.grid(top, lambda q: (0.0, 0.0, 1.0))
        raw.grid(bot, lambda q: (0.0, 0.0, -1.0))
        a_ids, b_ids = top[-1] + [top[-1][0]], bot[-1] + [bot[-1][0]]
        strip(raw, a_ids, b_ids)
    elif variant == 3:
        raw = CoralRaw(lo, hi, seed, 120.0)
        n = rnd.randint(4, 6)
        for p_ in range(n):
            a = 2 * PI * p_ / n + rnd.uniform(-0.4, 0.4)
            rr = rnd.uniform(8.0, 22.0)
            base = (math.cos(a) * rr, math.sin(a) * rr, -2.0)
            hgt = S * rnd.uniform(0.7, 1.3)
            pts = [vadd(base, (math.cos(a) * 3.0 * t, math.sin(a) * 3.0 * t, hgt * t)) for t in (0.0, 0.25, 0.5, 0.75, 1.0)]
            r0 = rnd.uniform(8.0, 10.0)
            mm.tube(raw, pts, lambda t, r0=r0: (r0 * (1.0 - 0.3 * t), r0 * (1.0 - 0.3 * t)), na=10,
                    disp=lambda p, t, th: 1.6 * fbm(p[0] / 6.0, p[1] / 6.0, p[2] / 6.0, seed + 7) + 0.8 * math.sin(p[2] * 0.4 + th * 3.0))
            ellipsoid(raw, pts[-1], (r0 * 0.72, r0 * 0.72, r0 * 0.6), nu=5, nv=10)
    elif variant == 4:
        raw = CoralRaw(lo, hi, seed, 95.0)
        # the fan's branches in the XZ plane, forking as they rise, the tips joined by fine cross links
        tips = []

        def fanb(p, ang, length, r, depth):
            d = (math.cos(ang), rnd.uniform(-0.04, 0.04), math.sin(ang))
            end, _ = coral_branch(raw, p, d, length, r, r * 0.7, rnd, depth * 0.25, depth * 0.25 + 0.25, n=4, wob=0.05)
            if depth >= 4 or length < 7.0:
                tips.append(end)
                return
            for s_ in (-1, 1):
                fanb(end, ang + s_ * rnd.uniform(0.25, 0.45), length * rnd.uniform(0.62, 0.78), r * 0.72, depth + 1)
        coral_branch(raw, (0.0, 0.0, -2.0), (0.0, 0.0, 1.0), 16.0, 2.2, 1.8, rnd, 0.0, 0.1, n=3, wob=0.02)
        for k in range(3):
            fanb((0.0, 0.0, 14.0), math.radians(55.0 + 35.0 * k + rnd.uniform(-8, 8)), 30.0, 1.5, 0)
        # cross links between neighbouring branch tips and mid-points (the lattice)
        tips.sort(key=lambda q: math.atan2(q[2] - 14.0, q[0]))
        raw.tipk = 0.8
        for i in range(len(tips) - 1):
            a_, b_ = tips[i], tips[i + 1]
            if vdot(vsub3(a_, b_), vsub3(a_, b_)) < 30.0 ** 2:
                mm.tube(raw, [a_, vadd(vmul(vadd(a_, b_), 0.5), (0.0, 0.0, 3.0)), b_], lambda t: (0.45, 0.45), na=4)
            m1 = vmul(vadd(a_, (0.0, 0.0, 14.0)), 0.5)
            m2 = vmul(vadd(b_, (0.0, 0.0, 14.0)), 0.5)
            mm.tube(raw, [vadd(vmul(a_, 0.7), vmul(m1, 0.3)), vadd(vmul(b_, 0.7), vmul(m2, 0.3))], lambda t: (0.4, 0.4), na=4)
        raw.tipk = None
    else:
        raw = CoralRaw(lo, hi, seed, 60.0)
        raw.tipk = 0.0
        ellipsoid(raw, (0.0, 0.0, 2.0), (30.0, 30.0, 10.0), nu=5, nv=12, disp=lambda p: 2.0 * fbm(p[0] / 10.0, p[1] / 10.0, p[2] / 10.0, seed + 3))
        raw.tipk = None
        n = rnd.randint(13, 18)
        for f in range(n):
            a = 2 * PI * f / n + rnd.uniform(-0.25, 0.25)
            rr = rnd.uniform(4.0, 28.0)
            base = (math.cos(a) * rr, math.sin(a) * rr, 4.0)
            hgt = S * rnd.uniform(0.25, 0.6)
            lean = rr / 28.0 * 0.35
            d = vnorm((math.cos(a) * lean, math.sin(a) * lean, 1.0))
            end, _ = coral_branch(raw, base, d, hgt, 4.2, 3.0, rnd, 0.1, 0.9, n=4, wob=0.08)
            raw.tipk = 1.0
            ellipsoid(raw, end, (3.1, 3.1, 3.4), nu=4, nv=7)
            raw.tipk = None
    save_coloured(raw, raw.cols, name, True)


CORAL_KINDS = ("Branch", "Brain", "Table", "Pillar", "Fan", "Finger")


def coral_set():
    for v, kind in enumerate(CORAL_KINDS):
        cols = ("FanPink", "FanPurple", "FanRed") if v == 4 else ("Orange", "Pink", "Cream")
        for ci, col in enumerate(cols):
            nm = "SM_OceanCoral_%s_%s" % (kind, ("Orange", "Pink", "Cream")[ci])
            try:
                coral_head(nm, 5400 + v * 10 + ci, v, col)
            except Exception as e:
                import traceback
                unreal.log_error(f"[Wildreach] coral {nm} failed: {e}\n{traceback.format_exc()}")


def material_usage_check():
    """Make sure the made shapes' materials carry 'Used with Instanced Static Meshes' (else instanced parts draw grey)."""
    mel, eal = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary
    for p in ("/Game/Art/Gen/M_OceanPaint", "/Game/Art/Gen/M_OceanRock", "/Game/Art/Gen/M_OceanKelp"):
        if not eal.does_asset_exist(p):
            continue
        m = unreal.load_asset(p)
        had = m.get_editor_property("used_with_instanced_static_meshes")
        if not had:
            m.set_editor_property("used_with_instanced_static_meshes", True)
            mel.recompile_material(m)
            eal.save_loaded_asset(m)
        unreal.log(f"[Wildreach] {p}: used_with_instanced_static_meshes was {had}, now {m.get_editor_property('used_with_instanced_static_meshes')}")


run("material", ocean_rock_material)
run("stack", stack_a, "SM_OceanStack_A", 5101)
run("stack", stack_b, "SM_OceanStack_B", 5102)
run("stack", stack_b, "SM_OceanStack_C", 5103, 150.0)
run("stack", stack_b, "SM_OceanIsle_A", 5104, 3000.0, "isle")
run("headland", headland, "SM_OceanHeadland_A", 5111)
run("mound", reef_mound, "SM_OceanReefMound_A", 5121, 1000.0, 90.0)
run("mound", reef_mound, "SM_OceanReefMound_B", 5122, 600.0, 120.0)
run("dyke", dyke_tower, "SM_OceanDykeTower_A", 5131)
run("dyke", dyke_tower, "SM_OceanDykeTower_B", 5132, True)
run("gull", gull_cliff, "SM_OceanGullCliff_A", 5141)
run("adit", adit_face, "SM_OceanAditFace_A", 5151)
run("adit", adit_cut, "SM_OceanAditCut_A", 5152)
run("dykehead", dyke_tower, "SM_OceanDykeHead_A", 5133, True, -2500.0, True)
run("paint", ocean_paint_material)
run("kelpmat", ocean_paint_material, "M_OceanKelp", True)
run("kelp", kelp, "SM_OceanKelp_A", 5201, 1000.0, 8, 14.0)
run("kelp", kelp, "SM_OceanKelp_B", 5202, 1000.0, 10, 14.0)
run("kelp", kelp, "SM_OceanKelp_Tall", 5203, 2600.0, 11, 30.0)
run("clam", clam, "SM_OceanClam_Blue", 5211, (0.05, 0.16, 0.42, 0.38))
run("clam", clam, "SM_OceanClam_Green", 5212, (0.07, 0.3, 0.17, 0.38))
run("clam", clam, "SM_OceanClam_Purple", 5213, (0.24, 0.08, 0.34, 0.38))
run("whale", whale_fall, "SM_OceanWhaleFall_A", 5221)
run("hand", colossus_hand, "SM_OceanColossusHand_A", 5231)
run("mooring", mooring_stone, "SM_OceanMooringStone_A", 5241)
run("mooring", mooring_stone, "SM_OceanMooringStone_B", 5242)
run("wreck", ship_wreck, "SM_OceanHull_A", 5251)
run("wreck", hull_wreck, "SM_OceanBarqueWreck_A", 5252, 2000.0, 520.0, 200.0, False, 9, 0.45, True)
run("market", market_floor, "SM_OceanMarketFloor_A", 5261)
run("market", stall, "SM_OceanStall_A", 5262)
run("market", stall, "SM_OceanStall_B", 5263, True)
run("market", fountain, "SM_OceanFountain_A", 5264)
run("boulder", boulder, "SM_OceanBoulder_A", 5271)
run("boulder", boulder, "SM_OceanBoulder_B", 5272)
run("boulder", boulder, "SM_OceanBoulder_C", 5273)
run("mangrove", mangrove, "SM_OceanMangrove_A", 5281)
run("mangrove", mangrove, "SM_OceanMangrove_B", 5282, 540.0)
run("thatch", thatch_roof, "SM_OceanThatchRoof_A", 5291)
run("terrace", terrace_wall, "SM_OceanTerraceWall_A", 5301)
run("terrace", terrace_wall, "SM_OceanTerraceWall_B", 5302)
run("matcheck", material_usage_check)
run("coral", coral_set)
