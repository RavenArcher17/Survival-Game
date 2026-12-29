"""The twelve lands' outfits, each its element's (hero-look-2.md 3.5)."""
import numpy as np
from cloth import *
from parts import *
from book import outfit
import field as FD


def about(f):
    return f.soft(0.018), f.waist, f.bone["upperarm_l"][2], f.L["knee"], f.L["ankle"], f.torso


# ---- fire: basalt and embers ----------------------------------------------------------------------------------------

@outfit
def forgeplate(o, f):
    F, w, zs, kn, an, T = about(f); FL = f.lower(0.014, 0.03); up = V3(0, 0, 1)
    p = breeches(o, f, "leather_scorch", end=kn + 0.21, ease=(1.05, 1.05), cufflen=0.07); b = boots(o, f, kn + 0.16, "leather_scorch", "leather_dark", cap="forge_steel"); gv = greaves(o, f, "basalt", on=[p, *b], d=0.007, ridge=0.013, point=0.018, rimmat="forge_steel", strapmat="leather_scorch"); o.add("Legs", p, *b, *gv); th = []
    for k in "lr":
        u, v = np.meshgrid(np.linspace(-1, 1, 15), np.linspace(0, 1, 11)); P = f.over([p], f.leg[k], lerp(0.12, kn - 0.075, v) + 0.03 * np.abs(u) ** 2 * (1 - v), 22 + u * 74, FL, 0.006, 2); P = P + FL.grad(P) * (0.011 * np.exp(-(u / 0.16) ** 2))[..., None]; q = plate(P, 0.0028, "basalt", 0.0032, "forge_steel", out=V3(0, -1, 0)); th += q; o.add("Legs", *q)
        for a in (-30, 30):      # embers in the seams
            t = np.linspace(kn + 0.10, an - 0.05, 16); o.add("Legs", run(f, gv, f.leg[k], t, a + 5 * np.sin(t * 60), FL, 0.0017, "ember", glow=1.0, rigid=True))
    st = strips(o, f, "leather_scorch", w - 0.03, f.crotch - 0.12, np.arange(0, 360, 18) + 9, 0.055, [p, *th], tip=0.014, jitter=0.05); st2 = strips(o, f, "leather_scorch", w - 0.03, f.crotch - 0.02, np.arange(0, 360, 18), 0.056, [p, *th, *st], up=0.005, tip=0.014, jitter=0.05); o.add("Legs", *st, *st2)
    e = np.arange(0, 360, 18.0); P = f.over(st2, T, f.z(np.full(20, w - 0.085)), e, F, 0.001, 0); q = rivets(f, P, F.grad(P), 0.0055, "forge_steel"); q.keep = skirt_bones(f, w - 0.03); o.add("Legs", q); bl = belt(f, F, f.z(w - 0.03), w=0.052, mat="leather_dark", buckle="forge_steel", on=st2, up=0.001); o.add("Legs", *bl); low = [p, *st, *st2, bl[0]]
    g = tunic(o, f, "quilt_char", w - 0.035, (0.078, 0.0, 0.03), 0.235, low, None, loose=0.016, ease=(1.02, 1.04), thin=0.008); o.add("Chest", *g)
    cu = cuirass(o, f, "forge_steel", g[:1], bottom=w - 0.012, ridge=0.016, strapmat="leather_scorch", rimmat="forge_steel"); o.add("Chest", *cu)
    u, v = np.meshgrid(np.linspace(-1, 1, 21), np.linspace(0, 1, 12)); hz = lerp(zs - 0.035, w + 0.10, v); wd = lerp(52, 24, v ** 0.8) * (1 + 0.18 * np.sin(v * np.pi)); P = f.over(cu[:2], T, f.z(hz - 0.025 * (1 - np.abs(u)) * v), u * wd, F, 0.003, 2); P = P + F.grad(P) * (0.013 * np.exp(-(u / 0.12) ** 2))[..., None]; br = plate(P, 0.0035, "basalt", 0.0032, "forge_steel", out=V3(0, -1, 0)); o.add("Chest", *br)      # a basalt breast over the steel
    for s in (1, -1):
        for pts in ([(f.z(zs - 0.045), 40 * s), (f.z(zs - 0.10), 14 * s), (f.z(zs - 0.15), 17 * s), (f.z(w + 0.12), 6 * s)], [(f.z(zs - 0.085), 45 * s), (f.z(zs - 0.13), 30 * s), (f.z(w + 0.13), 15 * s)]):
            o.add("Chest", run(f, br[:1], T, *path(pts, 22), F, 0.0021, "ember", glow=1.0, rigid=True))
    sw = lambda i, u, v: (0.030 - 0.004 * i) * np.exp(-((u - 0.25) / 0.45) ** 2) * v ** 2.2
    pl = pauldron(o, f, "basalt", [g[0], *cu[:1]], 4, 0.011, 0.034, rimmat="forge_steel", flare=0.010, shape=sw, first=0.095, each=0.040, thick=0.0035); o.add("Chest", *pl)
    for q in pl:
        if hasattr(q, "lame"):
            o.add("Chest", edgeglow(q, "ember", 0.0019))
    for k, s in (("l", 1), ("r", -1)):      # swept horns on the shoulders
        for t, a, l in ((-0.030, 100, 0.13), (0.015, 98, 0.16), (0.058, 96, 0.12)):
            P, N = shoulder_spots(f, [x for x in pl if hasattr(x, "lame")], k, [t], [a], F); d = unit(N[0] + up * 0.5 + V3(s * 0.3, 0.55, 0)); o.add("Chest", tube(f, [P[0] - N[0] * 0.004, P[0] + d * l * 0.5, P[0] + d * l * 0.85 + up * l * 0.22 + V3(0, l * 0.12, 0)], 0.0135, 0.0012, "horn_black", 8, 9, bump=lambda t: 0.10 * np.sin(t * 40) * (1 - t), wear=0))
    gl = gloves(o, f, "leather_scorch", 0.05); br = bracer(o, f, "basalt", t0=f.L["elbow"] + 0.065, t1=f.L["wrist"] - 0.004, d=0.0145, span=140, lace=None, straps=2, strapmat="leather_scorch", buckle="forge_steel", ridge=0.012, rim=0.003, rimmat="forge_steel", flare=0.012); o.add("Hands", *gl, *br, *knuckles(o, f, "forge_steel"))
    for k in "lr":
        for a in (62, 118):
            t = np.linspace(f.L["elbow"] + 0.075, f.L["wrist"] - 0.02, 12); o.add("Hands", run(f, br, f.arm[k], t, a + 4 * np.sin(t * 90), f.soft(0.010), 0.0016, "ember", glow=1.0, rigid=True))
    h, vis = helm_closed(o, f, "forge_steel", keel=0.014, breaths=True, curtain_="leather_scorch", slotmat="ember", beak=0.020, jut=0.004); o.add("Head", *h); h[-3 if False else 6 if len(h) > 6 else -1].glow[:] = 0
    for q in h:
        if q.mat == "ember":
            q.glow[:] = 1
    for s in (1, -1):
        P = ball(f, np.array([64.0 * s]), np.array([34.0]), 0.014)[0]; N = f.skull().grad(P[None])[0]; o.add("Head", tube(f, [P, P + V3(s * 0.075, 0.0, 0.020), P + V3(s * 0.130, 0.02, 0.085), P + V3(s * 0.125, 0.055, 0.170), P + V3(s * 0.085, 0.085, 0.235)], 0.024, 0.0015, "horn_black", 11, 22, bump=lambda t: 0.055 * np.sin(t * 95) * (1 - t))); q = N; A = np.arange(18) / 18 * 2 * np.pi; o.add("Head", sweep(P + N * 0.006 + 0.027 * (np.cos(A)[:, None] * unit(np.cross(N, up)) + np.sin(A)[:, None] * unit(np.cross(N, np.cross(N, up)))), np.tile(N, (18, 1)), ring(0.0045, 6), True, "forge_steel", rigid=True, wear=0.7))


# ---- lightning: slate quilting, copper wire, stormglass -------------------------------------------------------------

@outfit
def stormweave(o, f):
    F, w, zs, kn, an, T = about(f); up = V3(0, 0, 1); p = breeches(o, f, "wool_slate", end=kn + 0.19, ease=(1.05, 1.05), cufflen=0.07); b = boots(o, f, kn + 0.13, "leather_dark", "leather_dark", straps=(an - 0.05, kn + 0.215), strapmat="leather", buckle="copper"); o.add("Legs", p, *b)
    g = tunic(o, f, "quilt_slate", w - 0.02, (0.080, 0.05, 0.035), f.L["wrist"] - 0.075, [p], w + 0.004, loose=0.016, ease=(1.03, 1.05), hold=0.017); o.add("Chest", *g); sk = skirt(o, f, "quilt_slate", w + 0.004, f.crotch - 0.27, 13, 347, 0.17, [p, g[0]], full=1.08, up=0.003, steps=90); o.add("Chest", *sk); KS = skirt_bones(f, w)
    zz = lambda n, lo, hi: np.where(np.arange(n) % 2 == 0, lo, hi)
    a = np.linspace(17, 343, 47); q = run(f, sk[:1], T, f.z(zz(47, f.crotch - 0.245, f.crotch - 0.205)), a, f.lower(0.02, 0.03), 0.0021, "copper", soft=6); q.keep = KS; q2 = run(f, sk[:1], T, f.z(np.full(60, f.crotch - 0.195)), np.linspace(17, 343, 60), f.lower(0.02, 0.03), 0.0017, "copper", soft=6); q2.keep = KS; o.add("Chest", q, q2)
    for s in (1, -1):      # a bolt down each breast
        o.add("Chest", run(f, g[:1], T, *path([(f.z(zs - 0.035), 40 * s), (f.z(zs - 0.105), 24 * s), (f.z(zs - 0.095), 33 * s), (f.z(zs - 0.175), 15 * s), (f.z(zs - 0.165), 25 * s), (f.z(w + 0.045), 9 * s)], 26), F, 0.0023, "copper", soft=4))
    for k in "lr":
        L = f.arm[k]; t = f.L["wrist"] - 0.095; FA = f.soft(0.018)
        for t0 in (0.20, 0.215):
            o.add("Chest", run(f, g[:1], L, np.full(25, t0), np.linspace(0, 360, 25), FA, 0.0020, "copper", soft=6))
        o.add("Chest", run(f, g[:1], L, zz(25, t - 0.03, t), np.linspace(0, 360, 25), FA, 0.0020, "copper", soft=6))
    o.add("Chest", *belt(f, F, f.z(w + 0.004), w=0.054, mat="leather_dark", buckle="copper", on=[g[0], sk[0]], up=0.001)); o.add("Chest", strap(f, [f.over(g[:1], T, f.z(h), np.array([x]), F)[0] for h, x in ((zs + 0.045, 38), (zs - 0.05, 30), (zs - 0.14, 5), (w + 0.05, -35), (w + 0.01, -70))], F, 0.032, 0.004, "leather_dark", on=g[:1], up=0.002))
    m = mantle(o, f, g[:1], "fur_grey", "fur_grey", low=0.012, back=0.03, reach=0.022, length=0.050, step=0.0140, width=0.010); o.add("Chest", *m); cp = cape(o, f, "wool_slate", [g[0], sk[0], m[0]], end=0.52, a0=118, a1=205, ragged=0.13, trim=0.0, flare=0.16, up=0.010); o.add("Chest", *cp)
    r = np.random.default_rng(5)
    for k, s in (("l", 1), ("r", -1)):      # stormglass on the shoulders
        t = np.array([-0.020, 0.022, 0.062, 0.100, 0.004, 0.046, 0.086]); a = np.array([112, 106, 100, 96, 72, 70, 70.0]); P, N = shoulder_spots(f, [g[0], m[0]], k, t, a, F)
        for i in range(7):
            d = unit(N[i] + up * 0.45 + V3(s * 0.25, 0, 0) + r.normal(size=3) * 0.12); o.add("Chest", shard(P[i] - d * 0.012, d, (0.17, 0.21, 0.15, 0.10, 0.10, 0.12, 0.08)[i], (0.016, 0.018, 0.014, 0.011, 0.011, 0.012, 0.009)[i], "stormglass", 6, i, glow=0.55))
    gl = gloves(o, f, "leather_dark", 0.04, open_=True); br = bracer(o, f, "leather", span=146, d=0.0125, rigid=False, thick=0.003, lace="hide_lace"); o.add("Hands", *gl, *br)
    for k in "lr":
        for t in np.linspace(f.L["elbow"] + 0.075, f.L["wrist"] - 0.03, 5):
            o.add("Hands", run(f, br, f.arm[k], np.full(21, t), 90 + np.linspace(-140, 140, 21), f.soft(0.010), 0.0020, "copper"))
    h = hood(o, f, "wool_slate", brow=0.060, peak=0.022); o.add("Head", *h); sk_ = f.skull()
    for s in (1, -1):      # goggles pushed up on the brow
        c = ball(f, np.array([15.5 * s]), np.array([25.0]), 0.040)[0]; n = unit(sk_.grad(c[None])[0] + V3(0, -0.5, 0)); q = revolve(c, n, [(0.0225, -0.016), (0.0245, 0.0), (0.0245, 0.007), (0.0200, 0.0085), (0.0190, 0.004)], "copper", 20, rigid=True, sharp=40, wear=0.5); o.add("Head", face_out(q, c - n * 0.004)); q = revolve(c, n, [(0.0198, 0.004), (0.012, 0.0065), (0.0004, 0.0075)], "lens", 20, rigid=True, glow=0.4); o.add("Head", face_out(q, c - n * 0.03))
    az = np.r_[np.linspace(27, 180, 16), np.linspace(-164, -27, 15)]; o.add("Head", *[sweep(P, unit(P - f.headC), flat(0.020, 0.003), False, "leather_dark", rigid=True) for P in [f.headC + unit(ball(f, az, 25 - 17 * (np.abs(az) - 27) / 153, 0.03) - f.headC) * (np.linalg.norm(ball(f, az, 25 - 17 * (np.abs(az) - 27) / 153, 0.034) - f.headC, axis=1))[:, None]]])


# ---- sun: sand linen and gold ---------------------------------------------------------------------------------------

@outfit
def dunewrap(o, f):
    F, w, zs, kn, an, T = about(f); p = breeches(o, f, "dune_linen", end=an - 0.045, loose=0.020, ease=(1.10, 1.16), cuff=0.010, cufflen=0.030); b = boots(o, f, an - 0.030, "leather", "leather_dark", d=0.0070, flare=-0.001, straps=(an - 0.008,), strapmat="leather_dark", buckle="gold", sw=0.016); o.add("Legs", *b, p)
    g = tunic(o, f, "dune_linen", f.crotch - 0.06, (0.082, 0.10, 0.05), 0.24, [p], w, loose=0.018, ease=(1.05, 1.13), hold=0.019); o.add("Chest", *g)
    tb = []
    for c in (0, 180):
        q = skirt(o, f, "dune_ochre", w - 0.005, f.crotch - 0.27, c - 25, c + 25, 0.10, [p, g[0]], full=1.05, up=0.005, gap=0.008, steps=70); tb += q[:1]; o.add("Chest", *q); K = skirt_bones(f, w)
        for h in (0.242, 0.252):
            r = run(f, q[:1], T, f.z(np.full(17, f.crotch - h)), np.linspace(c - 21, c + 21, 17), f.lower(0.02, 0.03), 0.0018, "gold", soft=5); r.keep = K; o.add("Chest", r)
    # a broad sash, wound twice, its ends hanging
    for i, (h, wd, mt) in enumerate(((w + 0.006, 0.095, "dune_umber"), (w - 0.012, 0.050, "dune_ochre"))):
        P = f.over([g[0], *tb], T, f.z(h + (0.012 - 0.030 * i) * np.sin(np.radians(np.arange(56) / 56 * 360 + 40))), np.arange(56) / 56 * 360, F, 0.002 + 0.005 * i, 2); pr = flat(wd, 0.005, 0.002); pr = np.vstack([pr[:2], [[-wd * 0.2, 0.0035], [0, 0.0062], [wd * 0.22, 0.0032]], pr[2:]]) if False else pr; o.add("Chest", sweep(P, F.grad(P), pr, True, mt, soft=4, wear=0.3))
    q = strips(o, f, "dune_ochre", w - 0.015, f.crotch - 0.12, [62, 76], 0.048, [g[0], *tb], up=0.012, ripple=0.006, jitter=0.12, seed=4); o.add("Chest", *q)
    s1 = shawl(o, f, "dune_ochre", g[:1], low=0.045, back=0.10, reach=0.065); o.add("Chest", *s1); s2 = shawl(o, f, "dune_umber", [g[0], s1[0]], low=-0.004, back=0.05, reach=0.020, neck=0.072, seed=9); o.add("Chest", *s2)
    c = f.over([g[0], s1[0], s2[0]], T, f.z(np.array([zs - 0.055])), np.array([0.0]), F, 0.004)[0]; n = unit(F.grad(c[None])[0]); o.add("Chest", *disc(c, n, 0.040, "gold", 0.006, 16), *[face_out(revolve(c, n, [(0.013, 0.006), (0.0115, 0.0125), (0.0005, 0.0150)], "sunstone", 14, rigid=True, glow=0.8), c)])
    for s in (1, -1):      # the chain it hangs by
        t, a = path([(f.z(zs - 0.045), 9 * s), (f.z(zs - 0.005), 30 * s), (f.z(zs + 0.045), 48 * s)], 13); P = f.over([g[0], s1[0], s2[0]], T, t, a, F, 0.004, 1); o.add("Chest", rope(P, 0.0030, "gold", k=6, taper=np.tile([1.0, 0.55], 7)[:13], soft=3))
    FA = f.soft(0.010); wr = f.L["wrist"]
    for k in "lr":
        o.add("Hands", bandage(f, "arm", k, f.L["elbow"] + 0.045, wr + 0.012, 0.026, 0.040, 0.0085, FA, "dune_linen", seed=1, slope=0.07))
        for t0, t1 in ((f.L["elbow"] + 0.055, f.L["elbow"] + 0.085), (wr - 0.030, wr - 0.004)):
            a = np.arange(32) / 32 * 360; P = f.lay(f.arm[k], np.linspace(t0, t1, 4)[:, None], a[None], 0.0150 + 0.002 * np.array([1, 0, 0, 1])[:, None], FA); o.add("Hands", grid(P, True, "gold", rigid=True, wear=0.2, sharp=40), *[sweep(q, FA.grad(q), ring(0.0022, 5), True, "gold", rigid=True, wear=0.8) for q in (P[0], P[-1])])
        P = f.lay(f.arm[k], wr - 0.017, np.array([90.0]), 0.0165, FA)[0]; N = FA.grad(P[None])[0]; o.add("Hands", face_out(revolve(P, N, [(0.0085, 0), (0.007, 0.004), (0.0004, 0.0058)], "sunstone", 10, rigid=True, glow=0.8), P - N * 0.01))
    o.add("Hands", *gloves(o, f, "leather", 0.02, open_=True, flare=0.001))
    h = hood(o, f, "dune_linen", d=0.030, brow=0.058, peak=0.020, open_=(0.088, 0.122), ease=(1.07, 1.12), deep=0.012); o.add("Head", *h); o.add("Head", *halfmask(o, f, "dune_ochre", rim=0.0022, d=0.010, nose=0.010, low=-66, span=74, ridges=1))
    from mathutils.bvhtree import BVHTree
    bv = BVHTree.FromPolygons(h[0].P.tolist(), h[0].tris().tolist()); az = np.linspace(-180, 180, 48, endpoint=False); el = 30 - 14 * (1 - np.cos(np.radians(az))) / 2; D = np.stack([np.sin(np.radians(az)) * np.cos(np.radians(el)), -np.cos(np.radians(az)) * np.cos(np.radians(el)), np.sin(np.radians(el))], 1); R = np.array([(bv.ray_cast((f.headC + d * 0.4).tolist(), (-d).tolist(), 0.4)[3] or 0.27) for d in D]); R = 0.4 - R; R = np.maximum(R, soften(np.stack([R] * 3, 1), 6, True)[:, 0]); P = f.headC + D * (R + 0.0015)[:, None]; o.add("Head", sweep(P, D, flat(0.013, 0.0032), True, "gold", rigid=True, wear=0.4)); i = np.abs(az).argmin(); o.add("Head", *disc(P[i] + D[i] * 0.003, D[i], 0.017, "gold", 0.004, 12), face_out(revolve(P[i] + D[i] * 0.004, D[i], [(0.0075, 0.003), (0.0062, 0.007), (0.0004, 0.0085)], "sunstone", 10, rigid=True, glow=0.8), P[i]))


# ---- nature: bark, leaf, antler -------------------------------------------------------------------------------------

@outfit
def heartguard(o, f):
    F, w, zs, kn, an, T = about(f); up = V3(0, 0, 1); FF = f.foot(); top = kn + 0.15; p = breeches(o, f, "wool_moss", end=top + 0.05, ease=(1.05, 1.05), cufflen=0.07); b = boots(o, f, top, "leather", "leather_dark"); gv = greaves(o, f, "bark", on=[p, *b], d=0.007, ridge=0.012, point=0.012, strapmat="leather_dark"); o.add("Legs", p, *b, *gv)
    for k in "lr":
        for i, t in enumerate((an - 0.085, an - 0.098)):
            a = np.arange(0, 360, 10.0) + 5 * i; P = f.lay(f.leg[k], t, a, 0.013, FF); o.add("Legs", fur(f, P, FF.grad(P), -up, 0.026, 0.008, "moss", per=4, spread=0.006, seed=i, lift=0.6))
    lv = strips(o, f, "leaf", w - 0.025, f.crotch - 0.17, np.arange(0, 360, 20) + 10, 0.088, [p], shape=leaf_shape, dome=0.16, jitter=0.08, seed=1, flare=0.14); lv2 = strips(o, f, "leaf", w - 0.025, f.crotch - 0.055, np.arange(0, 360, 20), 0.088, [p, *lv], up=0.006, shape=leaf_shape, dome=0.18, jitter=0.10, seed=2, flare=0.18); o.add("Legs", *lv, *lv2); bl = belt(f, F, f.z(w - 0.028), w=0.050, mat="leather", buckle="antler", on=lv2, up=0.001); o.add("Legs", *bl); low = [p, *lv, *lv2, bl[0]]
    g = tunic(o, f, "wool_moss", w - 0.035, (0.080, 0.05, 0.03), 0.27, low, None, loose=0.016, ease=(1.03, 1.05)); o.add("Chest", *g); cu = cuirass(o, f, "bark", g[:1], bottom=w - 0.012, ridge=0.012, point=0.045, strapmat="leather_dark", belly=0.010, thick=0.005, rim=0.004); o.add("Chest", *cu)
    # shingles of bark over the breast, and the amber that runs down between them
    sh = scales(o, f, T, f.z(zs - 0.070), f.z(w + 0.030), -60, 60, 0.070, 0.092, on=cu[:1], up=0.003, mat="bark", seed=4); o.add("Chest", *sh)
    t, a = path([(f.z(zs - 0.045), 0), (f.z(zs - 0.09), 5), (f.z(zs - 0.14), -5), (f.z(w + 0.11), 4), (f.z(w + 0.03), 0)], 22); o.add("Chest", run(f, [cu[0], *sh], T, t, a, F, 0.0048, "amber", glow=0.7, taper=np.interp(np.linspace(0, 1, 22), [0, 0.2, 0.5, 0.8, 1], [0.4, 1.3, 0.7, 1.5, 0.3]), up=0.001, k=7, rigid=True))
    lf = lambda i, u, v: 0.012 * np.exp(-(u / 0.10) ** 2) + 0.016 * v ** 2
    for k, s in (("l", 1), ("r", -1)):      # shoulders of great leaves over bark
        q = pauldron(o, f, "bark", [g[0], *cu[:1]], 1, 0.009, 0.026, sides=k, thick=0.004, rim=0.0036, flare=0.004); o.add("Chest", *q); on = [x for x in q if hasattr(x, "lame")]
        for i, (t0, l, wd, a0) in enumerate(((0.075, 0.115, 0.090, 60), (0.075, 0.115, 0.090, 120), (0.040, 0.130, 0.10, 90), (-0.005, 0.110, 0.088, 66), (-0.005, 0.110, 0.088, 114), (-0.045, 0.110, 0.085, 90))):
            v, c = np.meshgrid(np.linspace(0, 1, 10), np.linspace(-1, 1, 7), indexing="ij"); P = f.over([g[0], *on], f.arm[k], t0 + l * v, np.degrees(c * wd / 2 * leaf_shape(v) / 0.085) + a0, F, 0.005 + 0.0035 * i, 1); P = P + F.grad(P) * (0.010 * np.exp(-(c / 0.25) ** 2) * (1 - v) ** 0.5 + 0.020 * v ** 2)[..., None]; x = grid(P, False, "leaf", rigid=True, wear=(np.abs(c) ** 3 * 0.6 + 0.5 * v ** 4).ravel()); x.own = True; ok = (x.normals()[31] @ F.grad(P[4, 3][None])[0]) > 0
            if not ok:
                x.flip()
            o.add("Chest", x)
    o.add("Chest", *mantle(o, f, [g[0], *cu[:1]], "moss", "moss", low=-0.022, back=0.015, reach=-0.028, neck=0.078, length=0.030, width=0.008, step=0.012, gap=0.012))
    gl = gloves(o, f, "leather", 0.045, open_=True); br = bracer(o, f, "bark", d=0.0125, span=138, thick=0.004, rim=0.0032, ridge=0.008, lace="hide_lace", flare=0.010); o.add("Hands", *gl, *br)
    for k in "lr":
        t = np.linspace(f.L["elbow"] + 0.08, f.L["wrist"] - 0.04, 9); o.add("Hands", run(f, br, f.arm[k], t, 90 + 9 * np.sin(t * 70), f.soft(0.010), 0.0034, "amber", glow=0.7, k=6, taper=np.r_[0.4, 1, 1.3, 0.8, 1.2, 1.4, 0.9, 1, 0.3], rigid=True))
    low_ = lambda az: np.interp(np.abs(az), [0, 25, 60, 90, 135, 180], [13, 16, -2, -14, -26, -32]); h = bowl(o, f, "bark", low_, 0.014, rim=0.0042, keel=0.010); o.add("Head", *h); sk = f.skull()
    P = ball(f, 0.0, 27.0, 0.021); N = sk.grad(P[None])[0]; o.add("Head", face_out(revolve(P, N, [(0.016, -0.002), (0.0145, 0.005), (0.0004, 0.010)], "amber", 14, rigid=True, glow=0.8), P - N * 0.02))
    az = np.r_[np.linspace(18, 178, 12), np.linspace(-178, -18, 12)]; E = low_(az) + 7; P = ball(f, az, E, 0.017); N = sk.grad(P); D = unit(np.stack([np.sign(az) * 0.4 * np.abs(P[:, 0]) / 0.1, 0.8 + 0 * az, 0 * az], 1) + up * 0.5); D = unit(D - (D * N).sum(1, keepdims=True) * N); q = place(P, D, np.cross(N, D), N, 0.036, 0.060, 0.012, "leaf", "leaf", jitter=0.12); o.add("Head", *q)
    r = np.random.default_rng(3)
    for s in (1, -1):      # antlers
        c = ball(f, 52.0 * s, 48.0, 0.012); m = lambda *v: c + V3(v[0] * s, v[1], v[2]); B = [m(0, 0, 0), m(0.045, 0.010, 0.045), m(0.105, 0.045, 0.095), m(0.150, 0.060, 0.175), m(0.155, 0.040, 0.265), m(0.125, 0.005, 0.330)]; A = [tube(f, B, 0.0155, 0.004, "antler", 9, 20, bump=lambda t: 0.06 * np.sin(t * 60))]
        for i, d in ((1, (0.02, -0.095, 0.055)), (2, (0.030, -0.085, 0.085)), (3, (0.075, -0.02, 0.085)), (4, (0.060, 0.030, 0.070)), (4, (-0.045, -0.030, 0.085))):
            e = V3(d[0] * s, d[1], d[2]); A.append(tube(f, [B[i], B[i] + e * 0.5 + up * -0.006, B[i] + e], 0.0095 - 0.0008 * i, 0.0016, "antler", 7, 8))
        o.add("Head", one(*A))
        for i in (2, 3):
            q = np.tile(B[i], (5, 1)) + r.normal(size=(5, 3)) * 0.004; o.add("Head", fur(f, q, unit(r.normal(size=(5, 3))), -up, 0.040, 0.007, "moss", per=3, seed=i, lift=0.1))


# ---- wind: pale silk, feathers, floating stones ---------------------------------------------------------------------

@outfit
def skysilk(o, f):
    F, w, zs, kn, an, T = about(f); up = V3(0, 0, 1); top = kn + 0.09; p = breeches(o, f, "silk_pale", end=top + 0.05, ease=(1.10, 1.13), loose=0.014, cufflen=0.05); b = boots(o, f, top, "leather_white", "leather", straps=(an - 0.055, kn + 0.175), strapmat="leather", buckle="silver", sw=0.016); o.add("Legs", p, *b)
    g = tunic(o, f, "silk_pale", w - 0.03, (0.080, 0.08, 0.04), f.L["wrist"] - 0.085, [p], w, loose=0.017, ease=(1.08, 1.12), hold=0.0165, cuff=0.009); o.add("Chest", *g); sk = skirt(o, f, "silk_pale", w, f.crotch - 0.10, 0, 360, 0.13, [p, g[0]], full=1.13, up=0.003, steps=90); o.add("Chest", *sk); s2 = skirt(o, f, "silk_teal", w + 0.004, f.crotch - 0.34, 34, 326, 0.20, [p, g[0], *sk], full=1.13, up=0.007, gap=0.011, steps=100); o.add("Chest", *s2)
    K = skirt_bones(f, w); q = run(f, s2[:1], T, f.z(np.full(60, f.crotch - 0.315)), np.linspace(38, 322, 60), f.lower(0.02, 0.03), 0.0020, "silver", soft=6); q.keep = K; o.add("Chest", q)
    P = f.over([g[0], sk[0], s2[0]], T, f.z(w + 0.002 + 0.008 * np.sin(np.radians(np.arange(56) / 56 * 360))), np.arange(56) / 56 * 360, F, 0.001, 2); o.add("Chest", sweep(P, F.grad(P), flat(0.070, 0.005, 0.002), True, "silk_teal", soft=4)); P = P + F.grad(P) * 0.005; o.add("Chest", rope(P, 0.0034, "silver", True, k=6, soft=4)); c = f.over([g[0], sk[0], s2[0]], T, f.z(np.array([w])), np.array([0.0]), F, 0.008)[0]; o.add("Chest", *disc(c, F.grad(c[None])[0], 0.026, "silver", 0.005, 10))
    m = shawl(o, f, "silk_teal", g[:1], low=-0.004, back=0.05, reach=0.012, neck=0.076); o.add("Chest", *m)
    for k, s in (("l", 1), ("r", -1)):      # feathers over the shoulders, in rows
        for i, (t, n) in enumerate(((0.120, 13), (0.090, 13), (0.060, 12), (0.030, 11), (0.0, 10), (-0.030, 9), (-0.055, 7))):
            a = 90 + np.linspace(-1, 1, n) * (84 - 4 * i) + (i % 2) * 5; P, N = shoulder_spots(f, [g[0], m[0]], k, np.full(n, t), a, F, 0.004 + 0.0022 * i); D = f.arm[k].frame(np.full(n, t))[1]; o.add("Chest", *feathers(P, N, D + V3(0, 0.25, 0), 0.105, 0.034, "feather", seed=i))
    o.add("Chest", *cape(o, f, "silk_pale", [g[0], sk[0], *s2, *m], end=0.40, a0=158, a1=202, flare=0.22, up=0.012, steps=110, full=1.2, gap=0.022))
    r = np.random.default_rng(2)
    for i, (a, h, d) in enumerate(((118, 0.115, 0.17), (150, 0.185, 0.20), (180, 0.225, 0.21), (210, 0.185, 0.20), (242, 0.115, 0.17))):      # five stones that never settle
        c = V3(np.sin(np.radians(a)) * (d + 0.06), -np.cos(np.radians(a)) * d + f.bone["neck_01"][1], zs + h); o.add("Chest", *[one(shard(c, V3(0.1 * r.normal(), 0.1 * r.normal(), 1), 0.060, 0.017, "levistone", 6, i, glow=0.6, bob=0.35 + 0.13 * i), shard(c, V3(0, 0, -1), 0.045, 0.017, "levistone", 6, i, glow=0.6, bob=0.35 + 0.13 * i))])
    gl = gloves(o, f, "leather_white", 0.03, open_=True, flare=0.002); br = bracer(o, f, "silver", d=0.0135, t0=f.L["elbow"] + 0.10, span=120, lace=None, straps=2, strapmat="leather", buckle="silver", ridge=0.004, rim=0.0024); o.add("Hands", *gl, *br)
    h = hood(o, f, "silk_pale", brow=0.056, peak=0.016, ease=(1.07, 1.12), deep=0.010); o.add("Head", *h); az = np.linspace(-78, 78, 27); P = ball(f, az, 20 - 9 * np.cos(np.radians(az)) ** 3 + 0 * az, 0.012); o.add("Head", sweep(P, f.skull().grad(P), flat(0.010, 0.003), False, "silver", rigid=True, wear=0.4)); c = ball(f, 0.0, 14.5, 0.016); o.add("Head", shard(c - up * 0.020, up, 0.040, 0.0085, "levistone", 6, 3, glow=0.7))
    for s in (1, -1):
        P = ball(f, np.array([84.0, 84.0, 84.0]) * s, np.array([26.0, 20.0, 14.0]), 0.050); N = np.tile(V3(s, 0, 0.1), (3, 1)); o.add("Head", *feathers(P, N, V3(s * 0.22, 0.9, 0.55), 0.135, 0.030, "feather", seed=5))


# ---- arcane: violet cloth, runes, ward crystal ----------------------------------------------------------------------

@outfit
def wardcloth(o, f):
    F, w, zs, kn, an, T = about(f); up = V3(0, 0, 1); FL = f.lower(0.02, 0.03); top = kn + 0.16; p = breeches(o, f, "ward_dark", end=top + 0.05, ease=(1.05, 1.05), cufflen=0.05); b = boots(o, f, top, "ward_leather", "leather_dark", straps=(an - 0.055, kn + 0.145), strapmat="leather_dark", buckle="silver", sw=0.018); o.add("Legs", p, *b)
    g = tunic(o, f, "ward_violet", w - 0.03, (0.078, 0.0, 0.03), f.L["wrist"] - 0.065, [p], w, loose=0.016, ease=(1.04, 1.06), hold=0.0165); o.add("Chest", *g); fr = skirt(o, f, "ward_dark", w, f.crotch - 0.40, -30, 30, 0.11, [p, g[0]], full=1.04, up=0.003, steps=80); o.add("Chest", *fr); sk = skirt(o, f, "ward_violet", w + 0.004, f.crotch - 0.50, 15, 345, 0.18, [p, g[0], *fr], full=1.10, up=0.005, gap=0.006, steps=110, hemmat="silver"); o.add("Chest", *sk); K = skirt_bones(f, w)

    def rune(on, limb, T0, A0, FF, r=0.0015, keep=None):      # angular letters in light
        for i, (t, a) in enumerate(zip(T0, A0)):
            g_ = np.random.default_rng(i * 7 + 3); e = 0.011; s = [[(-1, 0), (1, 0)], [(-1, 0), (-0.1, 0.8), (0.9, 0.1)], [(0.2, -0.8), (1, 0.2)], [(-0.6, -0.7), (0.3, 0.5)], [(-0.2, 0.7), (0.7, -0.7)]]; pk = g_.choice(5, 2, replace=False)
            for j in pk:
                q = np.array(s[j]); d = max(0.05, float(np.linalg.norm(f.over(on, limb, np.array([t]), np.array([a]), FF)[0] - limb.frame(np.array(t))[0]))); P = f.over(on, limb, t + q[:, 0] * e, a + np.degrees(q[:, 1] * e / d), FF, 0.0018, 0); P = even(P, 0.006)[0] if len(P) > 1 else P; x = rope(P, r, "rune", k=4, glow=1.0, soft=5); x.keep = keep; o.add("Chest", x)
    rune(sk, T, f.z(np.full(15, f.crotch - 0.455)), np.linspace(24, 336, 15), FL, 0.0019, K)
    for h in (0.430, 0.480):
        q = run(f, sk[:1], T, f.z(np.full(70, f.crotch - h)), np.linspace(19, 341, 70), FL, 0.0014, "rune", glow=0.8, soft=6); q.keep = K; o.add("Chest", q)
    for s in (1, -1):      # the coat's front edges, in silver
        o.add("Chest", run(f, g[:1], T, *path([(f.z(zs + 0.028), 26 * s), (f.z(zs - 0.06), 15 * s), (f.z(w + 0.035), 13 * s)], 22), F, 0.0022, "silver", soft=4))
    rune(g[:1], T, f.z(np.linspace(zs - 0.045, w + 0.065, 5)), np.zeros(5), F, 0.0019)
    o.add("Chest", *belt(f, F, f.z(w + 0.004), w=0.066, mat="ward_leather", buckle=None, on=[g[0], fr[0], *sk], up=0.004)); c = f.over([g[0], sk[0], fr[0]], T, f.z(np.array([w + 0.004])), np.array([0.0]), F, 0.007)[0]; n = F.grad(c[None])[0]; o.add("Chest", *disc(c, n, 0.030, "silver", 0.005), shard(c - up * 0.02 + n * 0.006, up, 0.042, 0.0095, "ward_crystal", 6, 1, glow=0.7))
    m = shawl(o, f, "ward_dark", g[:1], low=0.010, back=0.05, reach=0.038, neck=0.080, ease=(1.03, 1.03)); o.add("Chest", *m); cl = collar(o, f, "ward_violet", 0.105, 26, 0.36, on=[g[0], m[0]], rimmat="silver", rim=0.0028, seat=0.022); o.add("Chest", *cl)
    q = cl[0]
    for i in range(3, len(q.ang) - 2, 5):      # ward crystals on the collar's points
        o.add("Chest", shard(q.top[i] - q.dirs[i] * 0.012, q.dirs[i], 0.050 + 0.018 * (1 - np.cos(np.radians(q.ang[i]))) / 2, 0.0088, "ward_crystal", 6, i, glow=0.7))
    for k, s in (("l", 1), ("r", -1)):
        P, N = shoulder_spots(f, [g[0], m[0]], k, [0.012, 0.048, 0.082], [95, 92, 90], F)
        for i in range(3):
            o.add("Chest", shard(P[i] - N[i] * 0.008, unit(N[i] + up * 0.5), 0.085 - 0.018 * i, 0.0135 - 0.002 * i, "ward_crystal", 6, i + 9, glow=0.6))
        o.add("Chest", *[run(f, g[:1], f.arm[k], np.full(25, t), np.linspace(0, 360, 25), f.soft(0.018), 0.0019, mt, glow=gg, soft=5) for t, mt, gg in ((f.L["wrist"] - 0.075, "silver", 0), (f.L["wrist"] - 0.092, "rune", 0.8))])
    gl = gloves(o, f, "ward_leather", 0.045); br = bracer(o, f, "ward_leather", t0=f.L["elbow"] + 0.115, d=0.0135, span=142, rigid=False, thick=0.003, rimmat="silver", lace="hide_lace"); o.add("Hands", *gl, *br)
    for k in "lr":
        P = f.over(br, f.arm[k], np.array([f.L["wrist"] - 0.048]), np.array([90.0]), f.soft(0.010), 0.001)[0]; N = f.soft(0.010).grad(P[None])[0]; A = f.arm[k].frame(np.array(f.L["wrist"]))[1]; o.add("Hands", *disc(P, N, 0.017, "silver", 0.004, up=-A), shard(P + N * 0.004 + A * 0.016, -A, 0.034, 0.0072, "ward_crystal", 6, 4, glow=0.7))
    h = hood(o, f, "ward_violet", brow=0.052, peak=0.040, deep=0.030, ease=(1.05, 1.09), d=0.027, open_=(0.085, 0.120)); o.add("Head", *h); lp = min(h[0].loops(), key=lambda q: h[0].P[q][:, 1].mean()); L, _ = even(h[0].P[lp], 0.012, True); L = soften(L, 3, True); n = unit(L - f.headC); o.add("Head", rope(L + n * 0.004 + V3(0, 0.014, 0), 0.0017, "rune", True, k=5, glow=0.9, soft=4)); c = L[L[:, 2].argmax()]; o.add("Head", shard(c + V3(0, -0.002, 0.012), V3(0, -0.45, -1), 0.048, 0.0085, "ward_crystal", 6, 2, glow=0.8))


# ---- frost: pale steel, white fur, ice ------------------------------------------------------------------------------

@outfit
def rimeguard(o, f):
    F, w, zs, kn, an, T = about(f); up = V3(0, 0, 1); FF = f.foot(); top = kn + 0.16; p = breeches(o, f, "wool_ice", end=top + 0.05, ease=(1.05, 1.05), cufflen=0.07); b = boots(o, f, top, "leather_white", "leather_dark", cap="rime_steel"); gv = greaves(o, f, "rime_steel", on=[p, *b], d=0.007, ridge=0.009, strapmat="leather"); o.add("Legs", p, *b, *gv)
    for k in "lr":
        for i, t in enumerate((an - 0.055, an - 0.072)):
            a = np.arange(0, 360, 10.0) + 5 * i; P = f.lay(f.leg[k], t, a, 0.012, FF); o.add("Legs", fur(f, P, FF.grad(P), -up, 0.034, 0.010, "fur_white", per=4, spread=0.007, seed=i, lift=0.55))
        P = f.over(gv, f.leg[k], np.array([kn - 0.035, kn - 0.012, kn - 0.012]), np.array([0.0, 26, -26]), f.lower(0.014, 0.03), 0.0, 0); N = f.lower(0.014, 0.03).grad(P); [o.add("Legs", shard(P[i] - N[i] * 0.004, unit(N[i] + up * 0.9), (0.055, 0.036, 0.036)[i], (0.011, 0.008, 0.008)[i], "ice", 5, i, glow=0.35)) for i in range(3)]
    sk = skirt(o, f, "wool_ice", w - 0.02, f.crotch - 0.13, 0, 360, 0.15, [p], full=1.06, steps=70); sc = []
    for c in (0, 90, 180, 270):
        s = scales(o, f, T, f.z(w - 0.045), f.z(f.crotch - 0.10), c - 45, c + 45, 0.028, 0.040, on=sk[:1], up=0.0035, mat="rime_scale", seed=c); [setattr(x, "keep", skirt_bones(f, w - 0.02)) for x in s]; sc += s
    bl = belt(f, F, f.z(w - 0.03), w=0.052, mat="leather", buckle="rime_steel", on=[sk[0]], up=0.001); o.add("Legs", *sk, *sc, *bl); low = [p, sk[0], *sc, bl[0]]
    g = tunic(o, f, "wool_ice", w - 0.035, (0.080, 0.05, 0.03), 0.235, low, None, loose=0.015, ease=(1.02, 1.04)); o.add("Chest", *g); cu = cuirass(o, f, "rime_steel", g[:1], bottom=w - 0.012, ridge=0.012, strapmat="leather"); o.add("Chest", *cu); o.add("Chest", *scales(o, f, T, f.z(w + 0.085), f.z(w - 0.005), -70, 70, 0.028, 0.040, on=cu[:1], up=0.002, mat="rime_scale", seed=8))
    pl = pauldron(o, f, "rime_steel", [g[0], *cu[:1]], 3, 0.011, 0.028, flare=0.008); o.add("Chest", *pl); on = [x for x in pl if hasattr(x, "lame")]; r = np.random.default_rng(4)
    for k, s in (("l", 1), ("r", -1)):
        P, N = shoulder_spots(f, on, k, [0.000, 0.036, 0.074, 0.012, 0.056, 0.100], [112, 104, 100, 80, 80, 90], F)
        for i in range(6):
            d = unit(N[i] + up * 0.55 + V3(s * 0.15, 0.1, 0) + r.normal(size=3) * 0.12); o.add("Chest", shard(P[i] - d * 0.012, d, (0.150, 0.185, 0.135, 0.085, 0.095, 0.080)[i], (0.017, 0.020, 0.016, 0.012, 0.013, 0.011)[i], "ice", 6, i + 20, glow=0.35))
    m = mantle(o, f, [g[0], *cu[:1], *on], "fur_white", "fur_white", low=0.020, back=0.055, reach=0.000, neck=0.074, length=0.072, width=0.013, step=0.0150, per=3, lift=0.62, drop=0.35, gap=0.020); o.add("Chest", *m); q = cape(o, f, "wool_ice", [g[0], *cu, sk[0], *sc, m[0]], end=0.36, half=62, flare=0.20, up=0.012); o.add("Chest", *q)
    L = [x for x in q[0].loops()][0]; P = q[0].P[L]; k_ = (P[:, 2] < zs - 0.12); E, _ = even(P[k_], 0.016) if k_.sum() > 3 else (P, 0); N = np.tile(V3(0, 1, 0), (len(E), 1)); x = fur(f, E, N, V3(0, 0.05, -1), 0.042, 0.012, "fur_white", per=5, spread=0.010, seed=11, lift=0.4); [setattr(y, "keep", q[0].keep) for y in x]; o.add("Chest", *x)
    gl = gloves(o, f, "leather_white", 0.05); br = bracer(o, f, "rime_steel", t0=f.L["elbow"] + 0.07, t1=f.L["wrist"] - 0.004, d=0.0145, span=142, lace=None, straps=2, strapmat="leather", buckle="rime_steel", ridge=0.005, flare=0.010); o.add("Hands", *gl, *br, *knuckles(o, f, "rime_steel")); FA = f.soft(0.010)
    for k in "lr":
        for i in (0, 1):
            a = np.arange(0, 360, 13.0) + 6 * i; P = f.lay(f.arm[k], f.L["elbow"] + 0.060 + 0.011 * i, a, 0.020, FA); A = f.arm[k].frame(np.array(0.3))[1]; o.add("Hands", fur(f, P, FA.grad(P), A if i else -A * 0.6, 0.032, 0.010, "fur_white", per=4, spread=0.005, seed=8 + i, lift=0.5))
    low_ = lambda az: np.interp(np.abs(az), [0, 14, 30, 60, 90, 130, 180], [9, 13, 13, -4, -12, -24, -30]); h = bowl(o, f, "rime_steel", low_, 0.015, rim=0.0036, keel=0.008); o.add("Head", *h); sk_ = f.skull(); v, u = np.meshgrid(np.linspace(0, 1, 8), np.linspace(-1, 1, 5), indexing="ij"); P = ball(f, u * lerp(7, 4.5, v), lerp(16, -16, v), 0.017 + 0.022 * np.sin(v * 1.9)); o.add("Head", *plate(P, 0.003, "rime_steel", 0.0026, out=V3(0, -1, 0)))
    for s in (1, -1):
        u, v = np.meshgrid(np.linspace(0, 1, 9), np.linspace(0, 1, 11)); a = (lerp(42, 90, u) - 9 * np.sin(v * np.pi) * (1 - u) - 10 * v * u) * s; P = ball(f, a if s > 0 else a[:, ::-1], lerp(-1, -58, v), 0.014 + 0.006 * v); o.add("Head", *plate(P, 0.0026, "rime_steel", 0.0026, out=V3(s, -0.3, 0)))
    P, N, D = crest_line(f, 32, 165, 11, 0.020)
    for i in range(11):
        l = 0.055 + 0.075 * np.sin((i + 1.5) / 12 * np.pi) ** 1.3 * (1.0 if i % 2 == 0 else 0.68); o.add("Head", shard(P[i], unit(N[i] + D[i] * 0.45), l, 0.0125, "ice", 6, i + 40, glow=0.35))
    a = np.linspace(84, 276, 40); a = np.where(a > 180, a - 360, a); L = ball(f, a, low_(a) + 1.5, 0.014); L = np.vstack([L[a > 0], L[a <= 0]]); N = sk_.grad(L); o.add("Head", fur(f, L, N, -up, 0.060, 0.013, "fur_white", per=5, spread=0.009, seed=6, lift=0.5))


# ---- blood: croc hide, spines, bloodmoss ----------------------------------------------------------------------------

@outfit
def mirehide(o, f):
    F, w, zs, kn, an, T = about(f); up = V3(0, 0, 1); FL = f.lower(0.02, 0.03); FF = f.foot(); top = kn - 0.105; p = breeches(o, f, "wool_blood", end=top + 0.05, ease=(1.04, 1.04), cufflen=0.04, loose=0.008); b = boots(o, f, top, "croc_dark", "leather_dark", d=0.0135, straps=(an - 0.055, kn + 0.095), strapmat="leather_dark", buckle="spine", crease=1.4); o.add("Legs", p, *b)
    g = tunic(o, f, "croc", w - 0.03, (0.078, 0.06, 0.035), f.L["wrist"] - 0.075, [p], w, loose=0.017, ease=(1.02, 1.03), hold=0.018); o.add("Chest", *g); sk = skirt(o, f, "croc", w + 0.003, f.crotch - 0.40, 16, 344, 0.17, [p, g[0], *[x for x in b if x.mat == "croc_dark"]], full=1.06, up=0.003, steps=90); o.add("Chest", *sk); K = skirt_bones(f, w)
    a = np.linspace(18, 342, 74); P = f.over(sk[:1], T, f.z(np.full(74, f.crotch - 0.375)), a, FL, 0.002, 1); x = fur(f, P, FL.grad(P), -up, 0.060, 0.010, "bloodmoss", per=4, spread=0.009, seed=1, lift=0.25); [setattr(y, "keep", K) for y in x]; o.add("Chest", *x)
    o.add("Chest", *belt(f, F, f.z(w + 0.002), w=0.044, mat="leather_dark", buckle="spine", on=[g[0], sk[0]], up=0.001, tilt=0.004), *belt(f, F, f.z(w - 0.042), w=0.030, mat="croc_dark", buckle="spine", on=[g[0], sk[0]], up=0.002, tilt=-0.010, at=24))
    for s in (1, -1):      # ridge scutes down the breast, as on the animal's back
        h = np.linspace(zs - 0.06, w + 0.055, 6); P = f.over(g[:1], T, f.z(h), np.full(6, 27.0 * s), F, 0, 0); N = F.grad(P); [o.add("Chest", *[one(*[face_out(revolve(P[i] - N[i] * 0.003, unit(N[i] - up * 0.35), [(0.017, 0), (0.0135, 0.006), (0.005, 0.014), (0.0004, 0.019)], "croc_dark", 7, rigid=True, sharp=30), P[i] - N[i] * 0.02)])]) for i in range(6)]
    m = mantle(o, f, g[:1], "bloodmoss", "bloodmoss", low=0.030, back=0.050, reach=0.050, neck=0.086, length=0.052, width=0.0095, step=0.0145, per=3, lift=0.26); o.add("Chest", *m); cl = collar(o, f, "croc_dark", 0.090, 30, 0.42, on=[g[0], m[0]], thick=0.004, rim=0.0034, seat=0.018); o.add("Chest", *cl); q = cl[0]
    for i in range(2, len(q.ang) - 1, 4):
        o.add("Chest", tube(f, [q.top[i] - q.dirs[i] * 0.02, q.top[i] + q.dirs[i] * 0.022, q.top[i] + q.dirs[i] * 0.045 + up * 0.010], 0.0072, 0.0007, "spine", 7, 6))
    for k, s in (("l", 1), ("r", -1)):
        P, N = shoulder_spots(f, [g[0], m[0]], k, [-0.005, 0.034, 0.072, 0.108], [102, 98, 94, 92], F)
        for i in range(4):
            d = unit(N[i] + up * 0.35 + V3(0, 0.25, 0)); o.add("Chest", tube(f, [P[i] - d * 0.01, P[i] + d * 0.045, P[i] + d * 0.085 + V3(s * 0.012, 0.02, -0.008)], 0.0125 - 0.0015 * i, 0.0009, "spine", 8, 8, bump=lambda t: 0.05 * np.sin(t * 40)))
    gl = gloves(o, f, "croc_dark", 0.05); br = bracer(o, f, "croc", t0=f.L["elbow"] + 0.10, d=0.0145, span=140, rigid=False, thick=0.0035, lace=None, straps=3, strapmat="leather_dark", buckle="spine"); o.add("Hands", *gl, *br)
    for k in "lr":
        P = f.over(br, f.arm[k], np.linspace(f.L["elbow"] + 0.115, f.L["wrist"] - 0.035, 4), np.full(4, 90.0), f.soft(0.010), 0, 0); N = f.soft(0.010).grad(P); A = f.arm[k].frame(np.array(0.4))[1]; [o.add("Hands", tube(f, [P[i], P[i] + N[i] * 0.018 - A * 0.006, P[i] + N[i] * 0.028 - A * 0.020], 0.0072, 0.0007, "spine", 7, 6)) for i in range(4)]
    h = hood(o, f, "wool_blood", brow=0.058, peak=0.028, deep=0.012); o.add("Head", *h); mk = halfmask(o, f, "croc_dark", 0.003, nose=0.022, d=0.010, high=-5, thick=0.0035); o.add("Head", *mk); a = np.linspace(-40, 40, 10); P = ball(f, a, -36 + 0 * a, 0.026 - 0.006 * (np.abs(a) / 40) ** 2 + 0.010 * np.exp(-(a / 10) ** 2)); N = unit((P - f.headC) * V3(1, 1, 0.2)); [o.add("Head", tube(f, [P[i], P[i] + N[i] * 0.004 - up * 0.008, P[i] - up * 0.019], 0.0045, 0.0005, "spine", 6, 5)) for i in range(10)]


# ---- tide: shell, coral, kelp, pearl --------------------------------------------------------------------------------

@outfit
def reefmail(o, f):
    F, w, zs, kn, an, T = about(f); up = V3(0, 0, 1); FL = f.lower(0.014, 0.03); top = kn + 0.16; p = breeches(o, f, "wool_tide", end=top + 0.05, ease=(1.05, 1.05), cufflen=0.07); b = boots(o, f, top, "leather_dark", "leather_dark"); gv = greaves(o, f, "shell", on=[p, *b], d=0.007, ridge=0.010, point=0.015, rimmat="shell"); o.add("Legs", p, *b, *gv)
    sk = skirt(o, f, "wool_tide", w - 0.02, f.crotch - 0.13, 0, 360, 0.15, [p], full=1.06, steps=70); s = scales(o, f, T, f.z(w - 0.045), f.z(f.crotch - 0.105), 0, 360, 0.030, 0.042, on=sk[:1], up=0.0035, mat="tide_scale", kind="scale", seed=5, F=f.lower(0.02, 0.03)); K = skirt_bones(f, w - 0.02); [setattr(x, "keep", K) for x in s]; kp = strips(o, f, "kelp", w - 0.03, f.crotch - 0.24, [28, 41, -34, 84, 97, -88, 150, 164, 205, -140], 0.044, [p, sk[0], *s], up=0.006, ripple=0.007, jitter=0.25, seed=3, shape=lambda v: 0.6 + 0.4 * np.sin(v * 3) - 0.75 * v ** 5); bl = belt(f, F, f.z(w - 0.03), w=0.050, mat="leather", buckle=None, on=[sk[0], *kp], up=0.001); o.add("Legs", *sk, *s, *kp, *bl)
    a = np.arange(0, 360, 20.0); P = f.over(bl[:1], T, f.z(np.full(18, w - 0.03)), a, F, 0.0, 0); N = F.grad(P); [o.add("Legs", face_out(revolve(P[i] - N[i] * 0.001, N[i], [(0.0075, 0), (0.0082, 0.004), (0.0055, 0.0095), (0.0004, 0.0112)], "pearl", 10, rigid=True), P[i] - N[i] * 0.02)) for i in range(18)]; low = [p, sk[0], *s, *kp, bl[0]]
    g = tunic(o, f, "wool_tide", w - 0.035, (0.080, 0.05, 0.03), 0.235, low, None, loose=0.015, ease=(1.02, 1.04)); o.add("Chest", *g); j = tunic(o, f, "leather_dark", w - 0.050, (0.100, 0.03, 0.05), None, [*low, g[0]], None, loose=0.022, ease=(1.0, 1.0), thin=0.012, arm=(0.004, 0.022), steps=40); o.add("Chest", *j); edge = lambda P: (f.arm_side(P, -0.006, 0.026) > 0.004) & (f.neck(P, 0.110, 0.03, 0.05) > 0); o.add("Chest", *scales(o, f, T, f.z(zs + 0.040), f.z(w - 0.055), 0, 360, 0.030, 0.042, on=j[:1], mat="tide_scale", edge=edge, seed=6))
    # a breast of three great shell plates, ribbed like a fan
    for i, (h0, h1, wd) in enumerate(((zs - 0.115, w + 0.045, 40), (zs - 0.070, zs - 0.150, 50), (zs - 0.015, zs - 0.105, 56))):
        u, v = np.meshgrid(np.linspace(-1, 1, 25), np.linspace(0, 1, 9)); P = f.over(j[:1], T, f.z(lerp(h0, h1, v) + 0.024 * u ** 2 * (0.3 + v)), u * wd * lerp(0.86, 1.0, v), F, 0.010 + 0.004 * i, 2); P = P + F.grad(P) * (0.010 * np.sin(v * np.pi * 0.8 + 0.3) + 0.0028 * np.cos(u * 22) * v)[..., None]; o.add("Chest", *plate(P, 0.0032, "shell", 0.0034, out=V3(0, -1, 0)))
    c = f.over([j[0]], T, f.z(np.array([zs - 0.022])), np.array([0.0]), F, 0.030)[0]; n = F.grad(c[None])[0]; o.add("Chest", *disc(c - n * 0.004, n, 0.022, "coral", 0.004, 0), face_out(revolve(c, n, [(0.0125, 0.0), (0.0142, 0.006), (0.0100, 0.0155), (0.0004, 0.0190)], "pearl", 14, rigid=True), c - n * 0.02))
    pl = pauldron(o, f, "shell", [g[0], j[0]], 2, 0.012, 0.034, flare=0.010, shape=lambda i, u, v: 0.0030 * np.cos(u * 17) * v, thick=0.0035); o.add("Chest", *pl); on = [x for x in pl if hasattr(x, "lame")]
    for k, s in (("l", 1), ("r", -1)):
        P, N = shoulder_spots(f, on, k, [-0.010, 0.040, 0.080], [106, 96, 100], F)
        for i in range(3):
            o.add("Chest", branch(P[i] - N[i] * 0.004, unit(N[i] + V3(s * 0.25, 0.05, 0.3)), (0.082, 0.070, 0.046)[i], (0.0115, 0.0100, 0.0078)[i], "coral", seed=i + (3 if s > 0 else 11), depth=2, spread=0.55))
    gl = gloves(o, f, "leather_dark", 0.045); br = bracer(o, f, "shell", d=0.0145, t0=f.L["elbow"] + 0.075, span=135, lace="hide_lace", ridge=0.006, thick=0.003, flare=0.010); o.add("Hands", *gl, *br)
    for k, s in (("l", 1), ("r", -1)):
        P = f.over(br, f.arm[k], np.array([f.L["elbow"] + 0.095]), np.array([90.0]), f.soft(0.010), 0, 0)[0]; N = f.soft(0.010).grad(P[None])[0]; A = f.arm[k].frame(np.array(0.4))[1]; o.add("Hands", branch(P - N * 0.004, unit(N - A * 0.9), 0.030, 0.0062, "coral", seed=5, depth=2, spread=0.5))
    low_ = lambda az: np.interp(np.abs(az), [0, 30, 60, 90, 130, 180], [13, 12, -4, -10, -24, -30]); h = bowl(o, f, "shell", low_, 0.015, rim=0.0038, keel=0.012); o.add("Head", *h); sk_ = f.skull()
    for s_ in (1, -1):
        u, v = np.meshgrid(np.linspace(0, 1, 9), np.linspace(0, 1, 11)); a = (lerp(44, 92, u) - 8 * np.sin(v * np.pi) * (1 - u) - 12 * v * u) * s_; P = ball(f, a if s_ > 0 else a[:, ::-1], lerp(-1, -52, v), 0.015 + 0.007 * v + 0.0016 * np.cos(u * 14)); o.add("Head", *plate(P, 0.003, "shell", 0.003, out=V3(s_, -0.3, 0)))
    for i, (az, el, l) in enumerate(((0, 30, 0.062), (34, 34, 0.074), (-34, 34, 0.074), (68, 38, 0.082), (-68, 38, 0.082), (104, 40, 0.070), (-104, 40, 0.070), (142, 42, 0.055), (-142, 42, 0.055))):
        P = ball(f, float(az), float(el), 0.015); N = sk_.grad(P[None])[0]; o.add("Head", branch(P, unit(N * 0.8 + up), l, 0.0088, "coral", seed=i + 21, depth=2, spread=0.42))
    a = np.arange(-60, 61, 15.0); P = ball(f, a, low_(a) + 6.5, 0.019); N = sk_.grad(P); [o.add("Head", face_out(revolve(P[i], N[i], [(0.0055, 0), (0.0062, 0.003), (0.0042, 0.0072), (0.0003, 0.0085)], "pearl", 9, rigid=True), P[i] - N[i] * 0.02)) for i in range(len(a))]


# ---- necromancy: grave cloth, bone, soulstone -----------------------------------------------------------------------

@outfit
def gravecloth(o, f):
    F, w, zs, kn, an, T = about(f); up = V3(0, 0, 1); FL = f.lower(0.02, 0.03); top = kn + 0.09; p = breeches(o, f, "grave_black", end=top + 0.05, ease=(1.05, 1.05), cufflen=0.05); b = boots(o, f, top, "leather_dark", "leather_dark", straps=(an - 0.055, an - 0.115, kn + 0.18), strapmat="leather_dark", buckle="bone_old", sw=0.018); o.add("Legs", p, *b)
    g = tunic(o, f, "grave_black", w - 0.03, (0.078, 0.0, 0.03), f.L["wrist"] - 0.055, [p], w, loose=0.016, ease=(1.05, 1.07), hold=0.0165); o.add("Chest", *g); s1 = skirt(o, f, "shroud", w, f.crotch - 0.44, 0, 360, 0.13, [p, g[0]], full=1.12, up=0.003, steps=90, ragged=0.17, seed=3); o.add("Chest", *s1); s2 = skirt(o, f, "grave_black", w + 0.004, f.crotch - 0.50, 22, 338, 0.19, [p, g[0], s1[0]], full=1.12, up=0.005, gap=0.006, steps=100, ragged=0.13, seed=8); o.add("Chest", *s2)
    o.add("Chest", *belt(f, F, f.z(w + 0.004), w=0.050, mat="leather_dark", buckle="bone_old", on=[g[0], s1[0], s2[0]], up=0.001)); o.add("Chest", *ribs(f, g[:1], F, np.linspace(zs - 0.060, w + 0.075, 5), "bone_old", r=0.0100))
    c = f.over(g[:1], T, f.z(np.array([zs - 0.030])), np.array([0.0]), F, 0.020)[0]; n = F.grad(c[None])[0]; o.add("Chest", shard(c - up * 0.026, up, 0.054, 0.0125, "soulstone", 6, 1, glow=0.8), *disc(c - n * 0.008, n, 0.020, "bone_old", 0.005))
    cp = cape(o, f, "shroud", [g[0], s1[0], s2[0]], end=0.30, half=76, ragged=0.20, flare=0.20, up=0.010, full=1.2); o.add("Chest", *cp); m = mantle(o, f, [g[0], cp[0]] if False else g[:1], "fur_black", "fur_black", low=0.026, back=0.050, reach=0.052, neck=0.084, length=0.062, width=0.0105, step=0.0150, lift=0.45, gap=0.024); o.add("Chest", *m); cl = collar(o, f, "grave_black", 0.125, 30, 0.30, on=[g[0], m[0]], rimmat="bone_old", rim=0.0030, seat=0.020, thick=0.0035, back=1.2); o.add("Chest", *cl)
    for s in (1, -1):      # clasps that hold the shroud
        P = f.over([g[0], m[0]], T, f.z(np.array([zs - 0.005])), np.array([40.0 * s]), F, 0.022)[0]; N = F.grad(P[None])[0]; o.add("Chest", *disc(P, N, 0.021, "bone_old", 0.005), face_out(revolve(P + N * 0.003, N, [(0.0115, 0.002), (0.0095, 0.0085), (0.0004, 0.0115)], "soulstone", 8, rigid=True, glow=0.8, sharp=20), P - N * 0.02))
    t, a = path([(f.z(zs - 0.012), 34), (f.z(zs - 0.034), 17), (f.z(zs - 0.040), 0), (f.z(zs - 0.034), -17), (f.z(zs - 0.012), -34)], 21); P = f.over([g[0], m[0]], T, t, a, F, 0.016, 1); o.add("Chest", rope(P, 0.0034, "bone_old", k=6, taper=np.tile([1.15, 0.6], 11)[:21], soft=3))
    gl = gloves(o, f, "leather_dark", 0.045); o.add("Hands", *gl); FA = f.soft(0.010)
    for k in "lr":      # splints of bone along the forearm
        for a in (30, 60, 90, 120, 150):
            t = np.linspace(f.L["elbow"] + 0.085 + 0.012 * abs(a - 90) / 60, f.L["wrist"] - 0.016, 8); P = f.lay(f.arm[k], t, a, 0.0195, FA); o.add("Hands", rope(P, 0.0078, "bone_old", k=7, taper=np.r_[0.6, 1.15, 0.9, 0.8, 0.8, 0.9, 1.15, 0.6], soft=2))
        for t in (f.L["elbow"] + 0.11, f.L["wrist"] - 0.045):
            o.add("Hands", *cord(f, f.arm[k], t, 0.0245, FA, 0.0022, "hide_lace", 2, 2.0, knot=250))
    h = hood(o, f, "grave_black", d=0.030, brow=0.054, peak=0.058, deep=0.050, open_=(0.086, 0.126), ease=(1.05, 1.10)); o.add("Head", *h); o.add("Head", *halfmask(o, f, "bone_old", 0.0028, d=0.010, nose=0.016, high=-4, low=-60, thick=0.003))
    for s in (1, -1):      # the mask's teeth
        for i in range(5):
            P = ball(f, 5.5 * (i + 0.5) * s, -33.0, 0.0285 - 0.0009 * i ** 1.5); o.add("Head", one(face_out(revolve(P, up, [(0.0004, -0.0085), (0.0040, -0.0065), (0.0043, 0.0060), (0.0004, 0.0080)], "bone_old", 6, rigid=True), P)))
    P = ball(f, 0.0, 30.0, 0.058); o.add("Head", shard(P - up * 0.02, V3(0, -0.25, 1), 0.042, 0.0085, "soulstone", 6, 6, glow=0.8))


# ---- spore: mycelium cloth and glowing caps -------------------------------------------------------------------------

@outfit
def sporeweave(o, f):
    F, w, zs, kn, an, T = about(f); up = V3(0, 0, 1); FL = f.lower(0.02, 0.03); p = breeches(o, f, "spore_wool", end=kn + 0.16, ease=(1.06, 1.06), cufflen=0.05); b = boots(o, f, an - 0.085, "leather", "leather_dark"); o.add("Legs", *b, p)
    for k in "lr":
        o.add("Legs", bandage(f, "leg", k, kn + 0.085, an - 0.03, 0.028, 0.042, lambda t: np.interp(t, [kn + 0.085, kn + 0.16, kn + 0.20, an - 0.03], [0.0150, 0.0150, 0.0125, 0.0125]), f.lower(0.012), "mycelium", seed=2, slope=0.06))
        for i, (t, a, r) in enumerate(((kn + 0.03, 62, 0.030), (kn + 0.055, 84, 0.021), (kn + 0.075, 58, 0.016))):
            P = f.over([p], f.leg[k], np.array([t]), np.array([float(a)]), FL, 0.0, 0)[0]; N = FL.grad(P[None])[0]; d = unit(N * 0.45 + up * 0.7); o.add("Legs", *cap_mushroom(P + N * 0.012, d, r, stem=0.022, seed=i))
    g = tunic(o, f, "mycelium", w - 0.03, (0.080, 0.06, 0.04), 0.30, [p], w, loose=0.018, ease=(1.06, 1.10), hold=0.018, ragged=None); o.add("Chest", *g); s1 = skirt(o, f, "spore_wool", w, f.crotch - 0.25, 0, 360, 0.15, [p, g[0]], full=1.12, up=0.003, ragged=0.11, seed=5); s2 = skirt(o, f, "mycelium", w + 0.004, f.crotch - 0.13, 0, 360, 0.20, [p, g[0], s1[0]], full=1.15, up=0.005, gap=0.006, ragged=0.10, seed=12); o.add("Chest", *s1, *s2)
    o.add("Chest", *belt(f, F, f.z(w + 0.004), w=0.050, mat="leather", buckle="stem", on=[g[0], s1[0], s2[0]], up=0.001)); s3 = shawl(o, f, "mycelium", g[:1], low=0.03, back=0.08, reach=0.05, ease=(1.14, 1.16), ragged=0.022, hem=False); o.add("Chest", *s3); cl = collar(o, f, "mycelium", 0.062, 30, 0.62, on=[g[0], s3[0]], wave=0.006, rim=0.0026, seat=0.016); o.add("Chest", *cl); r = np.random.default_rng(6)
    for k, s in (("l", 1), ("r", -1)):      # the shoulders are a growth of caps
        for i, (t, a, rr, h, st) in enumerate(((0.022, 92, 0.098, 0.46, 0.045), (0.105, 86, 0.062, 0.5, 0.030), (0.062, 138, 0.058, 0.5, 0.034), (0.070, 44, 0.050, 0.5, 0.030), (0.140, 100, 0.034, 0.55, 0.022), (-0.035, 60, 0.034, 0.55, 0.050))):
            P, N = shoulder_spots(f, [g[0], s3[0]], k, [t], [a], F); d = unit(N[0] * 0.75 + up * 0.85 + r.normal(size=3) * 0.08); o.add("Chest", *cap_mushroom(P[0] + d * st, d, rr, stem=st, seed=i, h=h))
    for i, (a, h, rr) in enumerate(((58, -0.030, 0.021), (72, -0.012, 0.015), (-64, -0.020, 0.018), (12, 0.075, 0.014), (22, 0.092, 0.019), (30, 0.070, 0.012))):
        P = f.over([g[0], s1[0], s2[0]], T, f.z(np.array([w + h])), np.array([float(a)]), F, 0.0, 0)[0]; N = F.grad(P[None])[0]; o.add("Chest", *cap_mushroom(P + N * 0.013, unit(N * 0.5 + up * 0.6), rr, stem=0.018, seed=i))
    o.add("Hands", *gloves(o, f, "spore_wool", 0.03, open_=True)); FA = f.soft(0.010)
    for k in "lr":
        o.add("Hands", bandage(f, "arm", k, f.L["elbow"] + 0.05, f.L["wrist"] - 0.005, 0.026, 0.040, 0.0125, FA, "mycelium", seed=5, slope=0.07)); 
        for i, (t, a, rr) in enumerate(((0.10, 92, 0.026), (0.130, 70, 0.018), (0.150, 104, 0.014))):
            P = f.lay(f.arm[k], np.array([f.L["elbow"] + t]), np.array([float(a)]), 0.014, FA)[0]; N = FA.grad(P[None])[0]; o.add("Hands", *cap_mushroom(P + N * 0.012, unit(N + up * 0.3), rr, stem=0.016, seed=i + 3))
    h = hood(o, f, "mycelium", brow=0.055, peak=0.010); o.add("Head", *h); c = f.headC + V3(0, 0.012, 0.128); q = cap_mushroom(c - up * 0.045, unit(V3(0, 0.10, 1)), 0.185, seed=2, h=0.52, glow=0.9); o.add("Head", *q); o.add("Head", *halfmask(o, f, "stem", 0.0024, d=0.009, nose=0.012, ridges=1))
    for i, (x, y, z, rr) in enumerate(((0.115, -0.045, 0.036, 0.034), (0.090, 0.075, 0.052, 0.026), (-0.120, 0.030, 0.034, 0.030))):
        o.add("Head", *cap_mushroom(c + V3(x, y, z - 0.035), unit(V3(x * 3, y * 3, 0.7)), rr, stem=0.03, seed=i + 7))


# ---- void: black glass and stones that forgot to fall ---------------------------------------------------------------

@outfit
def hollowplate(o, f):
    F, w, zs, kn, an, T = about(f); up = V3(0, 0, 1); FL = f.lower(0.014, 0.03); top = kn + 0.16; p = breeches(o, f, "void_hide", end=top + 0.05, ease=(1.04, 1.04), cufflen=0.07); b = boots(o, f, top, "void_hide", "leather_dark", cap="star_iron"); gv = greaves(o, f, "voidglass", on=[p, *b], d=0.007, ridge=0.020, point=0.035, rimmat="star_iron", strapmat="void_hide"); o.add("Legs", p, *b, *gv); th = []; r = np.random.default_rng(1)

    def crack(slot, on, limb, t0, t1, a, FF, n=11, amp=9, rr=0.0017, seed=0):
        q = np.random.default_rng(seed); t = np.linspace(t0, t1, n); o.add(slot, run(f, on, limb, t, a + q.uniform(-1, 1, n) * amp, FF, rr, "voidlight", glow=1.0, soft=0, rigid=True, taper=np.interp(np.linspace(0, 1, n), [0, 0.3, 0.7, 1], [0.3, 1.2, 0.8, 0.2])))
    for k in "lr":
        u, v = np.meshgrid(np.linspace(-1, 1, 15), np.linspace(0, 1, 11)); P = f.over([p], f.leg[k], lerp(0.12, kn - 0.070 + 0.03 * 0, v) + 0.03 * np.abs(u) ** 2 * (1 - v) + 0.022 * v * (1 - np.abs(u)), 22 + u * 70, FL, 0.006, 2); P = P + FL.grad(P) * (0.015 * np.exp(-(u / 0.22) ** 2))[..., None]; q = plate(P, 0.003, "voidglass", 0.0030, "star_iron", out=V3(0, -1, 0)); th += q; o.add("Legs", *q); crack("Legs", gv, f.leg[k], kn + 0.09, an - 0.05, 18, FL, seed=3); crack("Legs", q[:1], f.leg[k], 0.15, kn - 0.10, 40, FL, seed=4)
    st = strips(o, f, "void_hide", w - 0.03, f.crotch - 0.20, np.arange(0, 360, 24) + 12, 0.070, [p, *th], tip=0.03, jitter=0.30, seed=6, shape=lambda v: 1 - 0.55 * v ** 2); bl = belt(f, F, f.z(w - 0.03), w=0.050, mat="leather_dark", buckle="star_iron", on=st, up=0.001); o.add("Legs", *st, *bl); low = [p, *st, bl[0]]
    g = tunic(o, f, "void_hide", w - 0.035, (0.078, 0.0, 0.03), 0.30, low, None, loose=0.015, ease=(1.02, 1.03)); o.add("Chest", *g); cu = cuirass(o, f, "voidglass", g[:1], bottom=w - 0.005, ridge=0.024, point=0.060, belly=0.004, strapmat="void_hide", rimmat="star_iron", thick=0.0035); o.add("Chest", *cu); crack("Chest", cu[:1], T, f.z(zs - 0.06), f.z(w + 0.05), 20, F, 13, 8, 0.0021, 7); crack("Chest", cu[:1], T, f.z(zs - 0.09), f.z(w + 0.10), -34, F, 9, 10, 0.0017, 8); crack("Chest", cu[:1], T, f.z(zs - 0.13), f.z(zs - 0.15), 0, F, 9, 40, 0.0016, 9)
    pl = pauldron(o, f, "star_iron", [g[0], *cu[:1]], 2, 0.010, 0.020, sides="l"); o.add("Chest", *pl); jag = lambda i, u, v: 0.030 * np.abs(((u * 2.5 + i * 0.5) % 1) - 0.5) * 2 * v ** 1.5 + 0.012 * v; pr = pauldron(o, f, "voidglass", [g[0], *cu[:1]], 3, 0.012, 0.046, sides="r", shape=jag, rimmat="voidglass", thick=0.004, first=0.115); o.add("Chest", *pr); on = [x for x in pr if hasattr(x, "lame")]; P, N = shoulder_spots(f, on, "r", [-0.030, 0.006, 0.040, 0.078, 0.020, 0.060], [116, 108, 100, 96, 76, 74], F)
    for i in range(6):
        d = unit(N[i] + up * 0.65 + V3(-0.25, 0.12, 0) + r.normal(size=3) * 0.12); o.add("Chest", shard(P[i] - d * 0.015, d, (0.17, 0.25, 0.20, 0.13, 0.12, 0.10)[i], (0.020, 0.026, 0.022, 0.017, 0.015, 0.013)[i], "voidglass", 5, i + 60))
        o.add("Chest", edgeglow(on[min(i, len(on) - 1)], "voidlight", 0.0017)) if i < len(on) else None
    P, N = shoulder_spots(f, [x for x in pl if hasattr(x, "lame")], "l", [0.0, 0.045], [104, 98], F); [o.add("Chest", shard(P[i] - N[i] * 0.008, unit(N[i] + up * 0.6), 0.08 - 0.02 * i, 0.014, "voidglass", 5, i + 80)) for i in range(2)]
    for i in range(9):      # nine stones on a slow ring behind the shoulders
        a = (i + 0.5) / 9 * 2 * np.pi; c = V3(np.sin(a) * 0.31, f.bone["neck_01"][1] + 0.185 + 0.02 * np.sin(i * 2.4), zs + 0.10 + np.cos(a) * 0.31); s = 0.026 + 0.014 * r.random(); q = one(shard(c, r.normal(size=3), s * 1.15, s * 0.8, "rubble", 5, i, glow=0.5), shard(c, -r.normal(size=3) * 0.4 + V3(0, 0, -1), s, s * 0.8, "rubble", 5, i + 30, glow=0.5)); q.bob[:] = 0.30 + 0.07 * i; q.keep = lambda s_, W, n=f.names: np.eye(W.shape[1])[np.full(len(s_.P), n.index("spine_05"))]; o.add("Chest", q)
    gl = gloves(o, f, "void_hide", 0.05); br = bracer(o, f, "voidglass", t0=f.L["elbow"] + 0.055, t1=f.L["wrist"] - 0.004, d=0.0145, span=136, lace=None, straps=2, strapmat="void_hide", buckle="star_iron", ridge=0.014, rimmat="star_iron", flare=0.014); o.add("Hands", *gl, *br, *knuckles(o, f, "star_iron")); FA = f.soft(0.010)
    for k in "lr":
        crack("Hands", br, f.arm[k], f.L["elbow"] + 0.075, f.L["wrist"] - 0.03, 116, FA, 9, 9, 0.0015, 5); P = f.over(br, f.arm[k], np.array([f.L["elbow"] + 0.075, f.L["elbow"] + 0.11]), np.array([90.0, 90.0]), FA, 0, 0); N = FA.grad(P); A = f.arm[k].frame(np.array(0.4))[1]; [o.add("Hands", shard(P[i] - N[i] * 0.004, unit(N[i] - A * 1.1), 0.085 - 0.025 * i, 0.013, "voidglass", 5, i + 90)) for i in range(2)]
    h, vis = helm_closed(o, f, "voidglass", keel=0.018, breaths=False, curtain_="void_hide", beak=0.030, jut=0.0, rivet="star_iron"); o.add("Head", *h); sk_ = f.skull(); az = np.linspace(-70, 70, 25); P = ball(f, az, 9.3 + 0 * az, 0.012); o.add("Head", sweep(P, sk_.grad(P), flat(0.012, 0.002), False, "voidlight", rigid=True, glow=1.0))
    for i, (a, e, l, w_) in enumerate(((0, 34, 0.12, 0.016), (24, 36, 0.085, 0.013), (-24, 36, 0.095, 0.013), (50, 36, 0.15, 0.018), (-50, 36, 0.11, 0.016), (82, 34, 0.10, 0.015), (-82, 34, 0.17, 0.019), (118, 34, 0.085, 0.014), (-118, 34, 0.09, 0.014))):
        P = ball(f, float(a), float(e), 0.015); N = sk_.grad(P[None])[0]; o.add("Head", shard(P - N * 0.004, unit(N * 0.55 + up + V3(0, 0.25, 0)), l, w_, "voidglass", 5, i + 100))
