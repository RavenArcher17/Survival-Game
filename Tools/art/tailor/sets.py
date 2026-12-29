"""The outfits: what each piece is, cut to whichever body it is given. The designs are Docs/design/cooks/hero.md 2.5 and
hero-look-2.md 3.5; what each is made of is its recipe (Data/recipes.json)."""
import numpy as np
from cloth import *
from parts import *
from book import SETS, outfit
import field as FD


# ---- tier 0: the survivor's rags ------------------------------------------------------------------------------------

@outfit
def wraps(o, f):
    F = f.soft(0.018); w = f.waist; M = f.sex == "M"; J = f.bone; zs = J["upperarm_l"][2]; kn, an = f.L["knee"], f.L["ankle"]
    # ---- legs: torn breeches caught in the shin bindings, feet in rawhide
    p = breeches(o, f, "wrap_breeches", end=kn + 0.12, ease=(1.03, 1.12), waist=0.007); o.add("Legs", p, *rag_shoes(o, f)); FL = f.lower(0.007)
    for k in "lr":
        dd = lambda t: np.interp(t, [kn + 0.05, kn + 0.13, kn + 0.16], [0.0145, 0.0125, 0.0045])
        o.add("Legs", bandage(f, "leg", k, kn + 0.065, an - 0.012, 0.034, 0.047, dd, FL, "wrap_linen_worn", seed=11 + (k == "r")), cord(f, f.leg[k], kn + 0.068, 0.0175, FL, 0.0028, "rope", 2, 2.0, knot=60))
    # ---- chest: a torn, sleeveless linen shirt, belted with rope, and a long strip wound from one shoulder
    hem = f.hip - 0.055 if M else f.hip - 0.03
    t = f.shell(F, 0.020, 0.015, [lambda P: P[:, 2] - rags(P, hem + 0.03, 0.045, 26, 3), lambda P: f.arm_side(P, 0.012, 0.012), lambda P: f.neck(P, 0.088, 0.12 if M else 0.085, 0.05)], "wrap_linen")
    zz = t.P[:, 2]; at = f.neck(t.P, 0.088) < 0.03; pin = at | (f.arm_side(t.P, 0.012, 0.012) < 0.006)
    drape(t, F, f.clear([p], F, 0.007), (1.0, 1.0 + 0.14 * smooth_step(zs - 0.06, w + 0.05, zz)), pin=pin & (zz > zs - 0.05), hold=np.where(np.abs(zz - w - 0.012) < 0.018, 0.0165, 9), steps=90, inner=8, seed=4, g=6)
    o.trunk_pattern(t); t.soft = 3; o.add("Chest", t, *o.hem(t, F, mat="wrap_linen", which=lambda c, r: c[2] > w))
    o.add("Chest", *cord(f, f.torso, f.z(w + 0.012), 0.0085, F, 0.0045, "rope", 3, 1.9, knot=28, on=[t]))
    n = unit(V3(-0.80, 0.0, 0.60)); c0 = V3(0.012, 0, (zs + w) / 2 + 0.015); q = lambda P: (P - c0) @ n      # the strip's middle runs from the left shoulder to the right hip
    b = f.shell(F, 0.0165, 0.012, [lambda P: 0.068 - np.abs(q(P)), lambda P: f.arm_side(P), lambda P: f.neck(P, 0.080), lambda P: P[:, 2] - w - 0.006], "wrap_linen_worn")
    v = q(b.P); b.P = F.project(b.P, f.clear([t], F, 0.0165, 0.002)(b.P) + 0.0045 * np.abs(np.sin(v / 0.017 * np.pi / 2 + 0.8 * np.sin(b.P[:, 0] * 9))), 3); b.smooth(1, 0.3)
    pat(b, o.side_front(b.P[b.F].mean(1)).astype(int), (b.P - c0) @ V3(0.6, 0, 0.8)); b.soft = 2; o.add("Chest", b, *o.hem(b, F, 0.007, 0.0036, soft=1, which=lambda c, r: True))
    # ---- hands: forearms and palms bound in strips, fingers bare
    FA = f.soft(0.008); wr = f.L["wrist"]
    for k in "lr":
        o.add("Hands", bandage(f, "arm", k, wr - 0.165, wr - 0.004, 0.026, 0.036, 0.0035, FA, "wrap_linen_worn", seed=5 + (k == "r")), cord(f, f.arm[k], wr - 0.158, 0.008, FA, 0.0024, "rope", 2, 2.0, knot=70), cord(f, f.arm[k], wr - 0.02, 0.0065, FA, 0.0022, "rope", 2, 2.0))


# ---- tier 1: hide and fur -------------------------------------------------------------------------------------------

@outfit
def hidewear(o, f):
    F = f.soft(0.018); w = f.waist; J = f.bone; zs = J["upperarm_l"][2]; kn, an = f.L["knee"], f.L["ankle"]; M = f.sex == "M"
    # legs: soft hide leggings tucked into boots with a fur cuff
    top = kn + 0.13; p = breeches(o, f, "hide_soft", end=top + 0.05, ease=(1.05, 1.04), cufflen=0.07); b = boots(o, f, top, "hide_boot", "leather_dark", d=0.0095, flare=0.006); o.add("Legs", p, *b)
    for k in "lr":
        L = f.leg[k]; FF = f.foot(); a = np.arange(0, 360, 11.0)
        for i, t in enumerate((top + 0.036, top + 0.012, top - 0.012)):
            P = f.lay(L, t, a + i * 5, 0.017 - 0.002 * i, FF); o.add("Legs", fur(f, P, FF.grad(P), V3(0, 0, -1), 0.044, 0.010, "hide_fur", per=4, spread=0.008, seed=i, lift=0.45))
        o.add("Legs", *cord(f, L, an - 0.075, 0.0135, FF, 0.0026, "hide_lace", 3, 2.1, knot=70), *cord(f, L, top + 0.075, 0.0135, FF, 0.0026, "hide_lace", 2, 2.1, knot=70))
    # chest: a thick vest laced up the front, belted, a pelt across the shoulders
    hem = lambda P: f.hip + 0.005 + 0.018 * noise(P, 0.13, 2)
    t = tunic(o, f, "hide_vest", hem, (0.090, 0.10, 0.045), None, [p], w + 0.005, loose=0.017, ease=(1.0, 1.05), thin=0.010, front=0.011, arm=(0.022, 0.010), hold=0.0185, back=1); o.add("Chest", *t)
    o.add("Chest", *lace(o, f, t[:1], f.torso, f.z(np.linspace(w + 0.05, zs - 0.095, 7)), -7.5, 7.5, F, 0.001, 0.0024), *belt(f, F, f.z(w + 0.005), w=0.058, t=0.0045, mat="leather_dark", buckle="bone", on=[t[0]], at=0))
    sh = lambda P: (P[:, 2] > zs - 0.028 - 0.03 * (P[:, 0] > 0) - 0.045 * (P[:, 1] > J["upperarm_l"][1])) & (f.arm_side(P, 0.050, 0.02) > 0) & (f.neck(P, 0.088) > 0)
    m = f.shell(f.soft(0.024), 0.021, 0.014, [lambda P: np.where(sh(P), 1.0, -1.0) * 0.01 if False else np.minimum(np.minimum(P[:, 2] - (zs - 0.030 - 0.045 * smooth_step(-0.05, 0.10, P[:, 1])), f.arm_side(P, 0.055, 0.02)), f.neck(P, 0.086))], "hide_pelt"); m.P = F.project(m.P, f.clear([t[0]], F, 0.018, 0.004)(m.P), 3); m.smooth(1, 0.4); m.soft = 4; o.add("Chest", m)
    P, N = spots(m, 0.0145, seed=2); D = unit((P - (J["neck_01"] + V3(0, 0, 0.02))) * V3(1, 1, 0.4)) + V3(0, 0, -0.55); o.add("Chest", fur(f, P - N * 0.002, N, D, 0.056, 0.0105, "hide_fur", per=3, seed=4, lift=0.38, spread=0.007))
    # hands: laced bracers with a fur edge
    o.add("Hands", *bracer(o, f, "hide_boot", span=142, rigid=False, thick=0.003, rim=0.0022, lace="hide_lace"))
    for k in "lr":
        a = np.arange(0, 360, 13.0); FA = f.soft(0.010)
        for i in (0, 1):
            P = f.lay(f.arm[k], f.L["elbow"] + 0.052 + 0.013 * i, a + 6 * i, 0.0125, FA); C, A, _, _ = f.arm[k].frame(np.array(f.L["elbow"] + 0.05)); o.add("Hands", fur(f, P, FA.grad(P), A if i else -A * 0.6 + V3(0, 0, 0), 0.030, 0.009, "hide_fur", per=4, spread=0.005, seed=8 + i, lift=0.5))
    # head: a hood edged with fur
    o.add("Head", *hood(o, f, "hide_vest", fur_="hide_fur", brow=0.064, peak=0.012, edge=0.005))


# ---- tier 2: copper scale -------------------------------------------------------------------------------------------

@outfit
def copperscale(o, f):
    F = f.soft(0.018); w = f.waist; J = f.bone; zs = J["upperarm_l"][2]; kn, an = f.L["knee"], f.L["ankle"]
    top = kn + 0.12; p = breeches(o, f, "wool_umber", end=top + 0.05, ease=(1.05, 1.06), cufflen=0.07); b = boots(o, f, top, "leather", "leather_dark", straps=(an - 0.05, top + 0.05), strapmat="leather_dark", buckle="copper"); o.add("Legs", p, *b)
    FL = f.lower(0.014, 0.03)
    for k in "lr":      # knee cups of copper on a leather pad
        L = f.leg[k]; u, v = np.meshgrid(np.linspace(-1, 1, 13), np.linspace(-1, 1, 11)); r = np.sqrt(u * u + v * v); s1 = np.where(r > 0, np.maximum(np.abs(u), np.abs(v)) / np.maximum(r, 1e-6), 1); u2, v2 = u * s1, v * s1
        for sc, up, dm, mt, rm in ((1.0, 0.003, 0.004, "leather_dark", 0.0022), (0.74, 0.007, 0.015, "copper", 0.0026)):
            P = f.over([p], L, kn + v2 * 0.078 * sc, u2 * 72 * sc, FL, up, 1); P = P + FL.grad(P) * (dm * (1 - np.clip(u2 ** 2 + v2 ** 2, 0, 1)))[..., None]; o.add("Legs", *plate(P, 0.0025, mt, rm, out=V3(0, -1, 0)))
        for h in (-0.045, 0.045):
            o.add("Legs", strap(f, f.over([p], L, np.full(9, kn + h), np.linspace(62, 298, 9), FL, 0.0, 1), FL, 0.018, 0.003, "leather_dark", on=[p], n=14))
    # chest: a quilted shirt, a leather jack, and scales laid over it in rows
    g = tunic(o, f, "quilt_flax", f.hip - 0.035, (0.080, 0.05, 0.03), 0.17, [p], None, loose=0.015, ease=(1.03, 1.05), thin=0.006); o.add("Chest", *g)
    j = tunic(o, f, "leather_dark", lambda P: np.full(len(P), f.hip + 0.03), (0.098, 0.05, 0.05), None, [p, g[0]], w, loose=0.024, ease=(1.0, 1.02), thin=0.012, arm=(0.018, 0.010), hold=0.020, steps=50); o.add("Chest", *j)
    edge = lambda P: (f.arm_side(P, 0.004, 0.018) > 0.004) & (f.neck(P, 0.108, 0.05, 0.05) > 0)
    top_ = f.z(zs + 0.052); o.add("Chest", *scales(o, f, f.torso, top_, f.z(w + 0.032), 0, 360, 0.0265, 0.037, on=[j[0]], edge=edge, seed=1), *scales(o, f, f.torso, f.z(w - 0.03), f.z(f.hip + 0.02), 0, 360, 0.0265, 0.037, on=[j[0]], seed=2))
    o.add("Chest", *belt(f, F, f.z(w), w=0.05, mat="leather", buckle="copper", on=[j[0]], up=0.003))
    pl = []
    for k in "lr":      # shoulders: leather caps with scales sewn on
        L = f.arm[k]; u, v = np.meshgrid(np.linspace(-1, 1, 15), np.linspace(0, 1, 9)); T = lerp(-0.045, 0.125, v) - 0.012 * u ** 2; a = 90 + u * lerp(62, 88, v ** 0.6); P = f.over([g[0], j[0]], L, T, a, f.soft(0.022), 0.006, 2); q = plate(P, 0.003, "leather_dark", 0.0028, out=V3(1 if k == "l" else -1, 0, 1)); pl += q[:1]; o.add("Chest", *q, *scales(o, f, L, -0.036, 0.118, 90 - 62, 90 + 62, 0.0265, 0.036, on=q[:1], seed=3, F=f.soft(0.022)))
    # hands: bracers with copper studs
    q = bracer(o, f, "leather", span=145, rim=0.0024, rimmat="leather_dark", lace="hide_lace"); o.add("Hands", *q); FA = f.soft(0.010); wr = f.L["wrist"]; el = f.L["elbow"]
    for k in "lr":
        P = np.concatenate([f.over([x for x in q if x.mat == "leather"], f.arm[k], np.full(5, h), 90 + np.linspace(-92, 92, 5) + s0, FA, 0.0005, 0) for h, s0 in ((el + 0.085, 0), (el + 0.125, 18), (wr - 0.045, 0))]); o.add("Hands", rivets(f, P, FA.grad(P), 0.0068, "copper"))
    # head: a leather cap, a copper band and a ridge of it over the crown
    low = lambda az: np.interp(np.abs(az), [0, 45, 75, 105, 135, 180], [17, 14, -16, -20, -12, -14]); c = bowl(o, f, "leather", low, 0.012, rim=0.003, rimmat="leather_dark", keel=0.0); o.add("Head", *c)
    az = np.arange(48) / 48 * 360 - 180; mk = lambda e, d: ball(f, az, low(az) + e, d); u = np.stack([mk(12.5, 0.0135), mk(7, 0.0145), mk(1.5, 0.0135)]); s = grid(u, True, "copper", rigid=True, wear=0.3); o.add("Head", s, sweep(u[0], f.skull().grad(u[0]), ring(0.002, 5), True, "copper", wear=0.8, rigid=True), sweep(u[2], f.skull().grad(u[2]), ring(0.0022, 5), True, "copper", wear=0.8, rigid=True)); P = mk(7, 0.0148)[::4]; o.add("Head", rivets(f, P, f.skull().grad(P), 0.0045, "copper"))
    for y in (0, 90):
        e = np.linspace(26, 154, 24) if y == 0 else np.linspace(0, 180, 24); E = np.where(e <= 90, e, 180 - e); Z = np.where(e <= 90, y - (90 if False else 0), y + 180.0); P = ball(f, Z, E, 0.0135); o.add("Head", sweep(P, f.skull().grad(P), flat(0.022, 0.003), False, "copper", rigid=True, wear=0.4))


# ---- tier 3: bronze -------------------------------------------------------------------------------------------------

@outfit
def bronze(o, f):
    F = f.soft(0.018); w = f.waist; J = f.bone; zs = J["upperarm_l"][2]; kn, an = f.L["knee"], f.L["ankle"]; T = f.torso
    top = kn + 0.16; p = breeches(o, f, "wool_dark", end=top + 0.05, ease=(1.04, 1.05), cufflen=0.07); b = boots(o, f, top, "leather_dark", "leather_dark"); gv = greaves(o, f, "bronze", on=[p, *b], d=0.006); o.add("Legs", p, *b, *gv)
    # the lamellar skirt: laced rows on a dyed wool kilt, split at the front, back and sides
    sk = skirt(o, f, "wool_ochre", w - 0.02, f.crotch - 0.10, flare=0.16, under=[p], full=1.06, steps=70); kilt = []; o.add("Legs", *sk)
    for c in (0, 90, 180, 270):
        s = scales(o, f, T, f.z(w - 0.045), f.z(f.crotch - 0.055), c - 41, c + 41, 0.0245, 0.062, step=0.86, on=[sk[0]], up=0.0035, mat="bronze_lam", kind="lam", lace="cord_trim", seed=c); [setattr(x, "keep", skirt_bones(f, w - 0.02)) for x in s]; kilt += s[:1]; o.add("Legs", *s)
    bl = belt(f, F, f.z(w - 0.03), w=0.052, mat="leather", buckle="bronze", on=[sk[0]], up=0.001); o.add("Legs", *bl); low = [p, sk[0], *kilt, bl[0]]
    # chest: a dyed tunic, lamellar round the trunk, plates on the shoulders
    g = tunic(o, f, "wool_ochre", w - 0.035, (0.080, 0.05, 0.03), 0.20, low, None, loose=0.015, ease=(1.02, 1.03)); o.add("Chest", *g)
    j = tunic(o, f, "leather_dark", w - 0.048, (0.100, 0.03, 0.06), None, [*low, g[0]], None, loose=0.023, ease=(1.0, 1.0), thin=0.012, arm=(0.004, 0.022), steps=40); o.add("Chest", *j); edge = lambda P: (f.arm_side(P, -0.008, 0.028) > 0.006) & (f.neck(P, 0.112, 0.02, 0.06) > 0.0)
    o.add("Chest", *scales(o, f, T, f.z(zs + 0.030), f.z(w - 0.066), 0, 360, 0.0245, 0.062, step=0.88, on=[j[0]], up=0.003, mat="bronze_lam", kind="lam", lace="cord_trim", edge=edge, seed=3)); o.add("Chest", *pauldron(o, f, "bronze", [g[0], j[0]], 2, 0.010, 0.018, rimmat="bronze", strapmat="leather"))
    # a round gorget plate at the throat, the strap that carries the shoulders
    o.add("Chest", *belt(f, F, f.z(w + 0.012), w=0.040, mat="leather", buckle="bronze", on=[j[0]], up=0.007, at=0))
    # hands: gloves, bronze cuffs
    gl = gloves(o, f, "leather", 0.05); br = bracer(o, f, "bronze", t0=f.L["elbow"] + 0.075, t1=f.L["wrist"] - 0.010, d=0.0145, span=128, lace=None, straps=2, strapmat="leather_dark", buckle="bronze", ridge=0.004, rim=0.003); o.add("Hands", *gl, *br)
    # head: a bowl drawn up to a ridge, hinged cheek guards, laced lamellae over the nape
    low = lambda az: np.interp(np.abs(az), [0, 30, 60, 90, 130, 180], [14, 12, -4, -8, -16, -20]); h = bowl(o, f, "bronze", low, 0.014, rim=0.0036, keel=0.012); o.add("Head", *h); sk_ = f.skull(); C = f.headC
    for sg in (1, -1):
        u, v = np.meshgrid(np.linspace(0, 1, 9), np.linspace(0, 1, 11)); e = lerp(-1, -58, v); a = (lerp(40, 88, u) + 9 * np.sin(v * np.pi) * (1 - u) * -1 - 10 * v * u) * sg; P = ball(f, a if sg > 0 else a[:, ::-1], e, 0.013 + 0.006 * v); o.add("Head", *plate(P, 0.0026, "bronze", 0.0026, out=V3(sg, -0.3, 0))); q = ball(f, np.array([50.0, 78.0]) * sg, np.array([-4.0, -5.0]), 0.018); o.add("Head", rivets(f, q, sk_.grad(q), 0.0045, "bronze"))
    a = np.linspace(86, 274, 40); a = np.where(a > 180, a - 360, a); L = ball(f, a, low(a) + 1.5, 0.013); L = np.vstack([L[a > 0], L[a <= 0]]); o.add("Head", *curtain(o, f, L, 0.115, 0.42, "bronze_lam", lam=(0.0235, 0.046, 3), lace="cord_trim"))


# ---- tier 4: iron ---------------------------------------------------------------------------------------------------

@outfit
def ironmail(o, f):
    F = f.soft(0.018); w = f.waist; J = f.bone; zs = J["upperarm_l"][2]; kn, an = f.L["knee"], f.L["ankle"]; T = f.torso
    top = kn + 0.16; p = breeches(o, f, "wool_dark", end=top + 0.05, ease=(1.04, 1.05), cufflen=0.07); b = boots(o, f, top, "leather_dark", "leather_dark", cap="iron"); gv = greaves(o, f, "iron", on=[p, *b], d=0.006); o.add("Legs", p, *b, *gv)
    FL = f.lower(0.014, 0.03)
    th = []
    for k in "lr":      # thigh plates
        u, v = np.meshgrid(np.linspace(-1, 1, 15), np.linspace(0, 1, 11)); Tt = lerp(0.12, kn - 0.075, v) + 0.03 * np.abs(u) ** 2 * (1 - v); P = f.over([p], f.leg[k], Tt, 22 + u * 78, FL, 0.006, 2); P = P + FL.grad(P) * (0.006 * np.exp(-(u / 0.14) ** 2))[..., None]; q = plate(P, 0.0025, "iron", 0.0028, out=V3(0, -1, 0)); th += q; o.add("Legs", *q)
        for h in (0.25, 0.8):
            o.add("Legs", strap(f, f.over([p], f.leg[k], np.full(9, lerp(0.12, kn - 0.075, h)), np.linspace(92, 312, 9), FL, 0, 1), FL, 0.02, 0.003, "leather", on=[p], n=14))
    # chest: a mail shirt to the thigh, the breast and back plates, a tabard strip in the clan's colour, the shoulders
    g = tunic(o, f, "mail", f.hip - 0.02, (0.078, 0.0, 0.03), 0.235, [p], w - 0.004, loose=0.017, ease=(1.02, 1.05), thin=0.008, hold=0.0165, h=0.014); o.add("Chest", *g)
    sk = skirt(o, f, "mail", w - 0.02, f.crotch - 0.055, flare=0.14, under=[p, g[0], *th], full=1.06, steps=70, up=0.003, gap=0.006); o.add("Chest", *sk)
    for c in (0, 180):
        tb = skirt(o, f, "tabard", w - 0.01, f.crotch - 0.16, c - 26, c + 26, 0.13, under=[p, g[0], *th, *sk], full=1.03, up=0.006, gap=0.009, steps=70, trim=1.0); o.add("Chest", *tb)
    cu = cuirass(o, f, "iron", [g[0]], bottom=w + 0.030, strapmat="leather_dark"); o.add("Chest", *cu); o.add("Chest", *belt(f, F, f.z(w - 0.004), w=0.046, mat="leather", buckle="iron", on=[g[0], sk[0], tb[0]], up=0.002)); o.add("Chest", *pauldron(o, f, "iron", [g[0], *cu[:1]], 3, 0.009, 0.024, rimtrim=0.0, flare=0.008))
    # faulds: two hoops of plate below the waist
    for i in range(2):
        for c in (0, 180):
            u, v = np.meshgrid(np.linspace(-1, 1, 17), np.linspace(0, 1, 4)); z0 = w - 0.035 - 0.038 * i; P = f.over([g[0], sk[0]], T, f.z(z0 - 0.052 * v), c + u * 74, f.lower(0.02, 0.03), 0.009 - 0.002 * i + 0.006 * v, 2); q = plate(P, 0.0025, "iron", 0.0026, out=V3(0, -1 if c == 0 else 1, 0)); [setattr(x, "keep", None) for x in q]; o.add("Chest", *q)
    # hands: gauntlets, plates over the fingers' roots and a flared cuff
    gl = gloves(o, f, "leather_dark", 0.05); br = bracer(o, f, "iron", t0=f.L["elbow"] + 0.07, t1=f.L["wrist"] - 0.004, d=0.0145, span=150, lace=None, straps=2, strapmat="leather", buckle="iron", ridge=0.003, rim=0.003, flare=0.012); o.add("Hands", *gl, *br); FA = f.soft(0.006)
    for k, sg in (("l", 1), ("r", -1)):
        H = J["hand_" + k]; mid, idx, pk = J["middle_01_" + k], J["index_01_" + k], J["pinky_01_" + k]; ax = unit(mid - H); sd = unit(idx - pk); up = unit(np.cross(ax, sd)); up = up * np.sign(up @ V3(sg, 0, 0.5))
        for i in range(4):
            v, u = np.meshgrid(np.linspace(0, 1, 4), np.linspace(-1, 1, 9), indexing="ij"); l = np.linalg.norm(mid - H); a0 = 0.10 + i * 0.235; P = H + ax * (l * (a0 + 0.30 * v))[..., None] + sd * (u * (0.030 + 0.007 * a0))[..., None] + up * 0.045; D = np.broadcast_to(-up, P.shape); tt = np.linspace(0, 0.06, 61); vv = FA.at(P[..., None, :] + D[..., None, :] * tt[:, None]); hit = tt[(vv < 0.0045 + 0.0012 * (3 - i)).argmax(-1)]; hit = np.where(hit == 0, 0.04, hit); P = P + D * hit[..., None]; o.add("Hands", *plate(P, 0.0018, "iron", 0.0017, out=up, rimk=5))
    # head: a closed helm, its eye slit and breaths, a crest in the clan's colour
    low = lambda az: np.interp(np.abs(az), [0, 60, 100, 180], [15, 12, -30, -46]); h = bowl(o, f, "iron", low, 0.016, rim=0.0034, keel=0.007); o.add("Head", *h); sk_ = f.skull()
    u, v = np.meshgrid(np.linspace(-1, 1, 27), np.linspace(0, 1, 13)); e = lerp(6.5, -60, v) + 0; a = u * lerp(98, 92, v); nose = np.exp(-(u / 0.13) ** 2); P = ball(f, a, e - 1.5 * nose * (1 - v), 0.018 + 0.012 * nose * np.sin(np.clip(v + 0.25, 0, 1) * np.pi) + 0.010 * np.exp(-(u / 0.5) ** 2) * v); o.add("Head", *plate(P, 0.003, "iron", 0.0034, out=V3(0, -1, 0))); vis = o.slots["Head"][-2]
    u, v = np.meshgrid(np.linspace(-1, 1, 27), np.linspace(0, 1, 4)); P = ball(f, u * 98, lerp(24, 12, v), 0.0205 + 0.002 * v + 0.004 * np.exp(-(u / 0.13) ** 2)); o.add("Head", *plate(P, 0.003, "iron", 0.003, out=V3(0, -1, 0)))
    q = np.array([[a, e] for e in (-22, -30, -38) for a in (22, 31, 40, 49)] + [[-a, e] for e in (-22, -30, -38) for a in (22, 31, 40, 49)]); P = ball(f, q[:, 0], q[:, 1], 0.0225); N = sk_.grad(P); o.add("Head", Surf((P[:, None] + np.stack([unit(np.cross(N, V3(0, 0, 1))) * x + V3(0, 0, 1) * y + N * 0.0014 for x, y in ((-0.0024, -0.006), (0.0024, -0.006), (0.0024, 0.006), (-0.0024, 0.006))], 1)).reshape(-1, 3), np.arange(len(P) * 4).reshape(-1, 4), np.zeros((len(P), 4, 2)), "slot_dark", rigid=True, group=np.arange(len(P))))
    a = np.linspace(80, 280, 44); a = np.where(a > 180, a - 360, a); L = ball(f, a, low(a) + 2.5, 0.013); o.add("Head", *curtain(o, f, L, 0.12, 0.30, "mail"))
    P = ball(f, np.array([-98.0, 98.0]), np.array([2.0, 2.0]), 0.024); o.add("Head", rivets(f, P, sk_.grad(P), 0.009, "iron"))
    e = np.linspace(28, 168, 30); E = np.where(e <= 90, e, 180 - e); P = ball(f, np.where(e <= 90, 0.0, 180.0), E, 0.0235); o.add("Head", sweep(P, sk_.grad(P), flat(0.014, 0.008), False, "iron", rigid=True)); N = sk_.grad(P); T_ = unit(np.gradient(P, axis=0)); R = np.repeat(np.linspace(0, 29, 46), 2); PP = np.stack([np.interp(R, np.arange(30), P[:, c]) for c in range(3)], 1) + np.tile(V3(0.003, 0, 0) * np.array([[1], [-1]]), (46, 1)); NN = unit(np.stack([np.interp(R, np.arange(30), N[:, c]) for c in range(3)], 1)); TT = unit(np.stack([np.interp(R, np.arange(30), T_[:, c]) for c in range(3)], 1)); o.add("Head", fur(f, PP + NN * 0.006, np.tile(np.array([[1.0, 0, 0], [-1.0, 0, 0]]), (46, 1)) , NN * 1.0 + TT * 0.55, 0.075, 0.018, "crest_hair", seed=3, lift=0.12, curl=0.0, trim=1.0, spread=0.002))


import sets_lands
import sets_town
