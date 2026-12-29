"""What the townspeople wear: a belted tunic over hose, a workman's jerkin and apron, and a laced gown. Colours are swapped
by slot name in Data/player_art.json (looks.townwear_c, looks.towngown_b)."""
import numpy as np
from cloth import *
from parts import *
from book import outfit


def pouch(f, F, on, z, a, mat="town_leather"):
    """A purse hanging from the belt."""
    c = f.over(on, f.torso, f.z(np.array([z])), np.array([float(a)]), F, 0.020, 0)[0]; N = F.grad(c[None])[0]; N = unit(N * V3(1, 1, 0)); S = np.cross(V3(0, 0, 1), N); q = []
    for h, w, d in ((0.020, 0.020, 0.008), (0.012, 0.026, 0.012), (0.0, 0.034, 0.018), (-0.022, 0.040, 0.023), (-0.045, 0.036, 0.022), (-0.060, 0.022, 0.013), (-0.064, 0.002, 0.002)):
        t = np.arange(14) / 14 * 2 * np.pi; q.append(c + S * (np.cos(t) * w)[:, None] + N * (np.sin(t) * d)[:, None] + V3(0, 0, h))
    s = grid(np.array(q), True, mat, rigid=True, wear=0.25); s.own = True; face_out(s, c - V3(0, 0, 0.02)); return [s, rope(np.array(q[1]) + (np.array(q[1]) - q[1].mean(0)) * 0.05, 0.0026, "rope", True, k=6, rigid=True)]


def shoes(o, f, mat="town_shoe"):
    """Low turnshoes with a strap."""
    an = f.L["ankle"]; b = boots(o, f, an - 0.055, mat, "leather_dark", d=0.0075, flare=0.002, straps=(an - 0.022,), strapmat="town_leather", buckle="brass", sw=0.014); return b


@outfit
def townwear(o, f):
    F, w, kn, an, wr = f.soft(0.018), f.waist, f.L["knee"], f.L["ankle"], f.L["wrist"]; p = breeches(o, f, "town_hose", end=kn + 0.20, ease=(1.04, 1.06), cufflen=0.13, cuff=0.0055); o.add("Legs", *shoes(o, f), p)
    for k in "lr":
        o.add("Legs", bandage(f, "leg", k, kn + 0.085, an - 0.035, 0.030, 0.044, 0.0115, f.lower(0.012), "town_wrap", seed=4, slope=0.05))
    s = tunic(o, f, "town_shirt", w - 0.02, (0.074, 0.05, 0.035), wr - 0.02, [p], w, loose=0.012, ease=(1.05, 1.12), hold=0.013, cuff=0.006, steps=70, h=0.018); o.add("Chest", *s)
    c = tunic(o, f, "town_coat", w - 0.03, (0.086, 0.10, 0.045), 0.30, [p, s[0]], w, loose=0.020, ease=(1.05, 1.08), hold=0.0185, thin=0.010, steps=70, h=0.018, trim=0.0); o.add("Chest", *c); k = skirt(o, f, "town_coat", w, f.crotch - 0.19, 0, 360, 0.17, [p, c[0]], full=1.10, up=0.003, steps=80, h=0.020); o.add("Chest", *k)
    q = run(f, k[:1], f.torso, f.z(np.full(64, f.crotch - 0.165)), np.arange(64) / 64 * 360, f.lower(0.02, 0.03), 0.0024, "town_trim", soft=5, up=0.001); q.keep = skirt_bones(f, w); o.add("Chest", q); [o.add("Chest", run(f, c[:1], f.arm[a], np.full(25, 0.285), np.linspace(0, 360, 25), F, 0.0022, "town_trim", soft=5, up=0.001)) for a in "lr"]
    b = belt(f, F, f.z(w), w=0.040, mat="town_leather", buckle="brass", on=[c[0], k[0]], up=0.001); o.add("Chest", *b, *pouch(f, F, [b[0], k[0]], w - 0.045, 58))


@outfit
def townwork(o, f):
    F, w, kn, an, wr = f.soft(0.018), f.waist, f.L["knee"], f.L["ankle"], f.L["wrist"]; p = breeches(o, f, "town_hose", end=kn + 0.17, ease=(1.07, 1.10), loose=0.013, cufflen=0.07); o.add("Legs", *boots(o, f, kn + 0.12, "town_shoe", "leather_dark", fold=0.035, foldmat="town_leather"), p)
    s = tunic(o, f, "town_shirt", w - 0.02, (0.080, 0.11, 0.04), f.L["elbow"] + 0.045, [p], w, loose=0.017, ease=(1.10, 1.12), hold=0.015, cuff=0.009, steps=80, h=0.018); o.add("Chest", *s)
    for k in "lr":      # sleeves rolled above the elbow's end
        a = np.arange(30) / 30 * 360; P = f.over(s[:1], f.arm[k], np.full(30, f.L["elbow"] + 0.038), a, F, 0.004, 2); o.add("Chest", rope(P, 0.0095, "town_shirt", True, k=8, soft=4))
    c = tunic(o, f, "town_coat", w - 0.11, (0.094, 0.12, 0.05), None, [p, s[0]], w, loose=0.022, ease=(1.0, 1.03), thin=0.009, front=0.012, arm=(0.012, 0.010), hold=0.019, steps=60, h=0.018, back=1); o.add("Chest", *c); o.add("Chest", *lace(o, f, c[:1], f.torso, f.z(np.linspace(w + 0.05, f.bone["upperarm_l"][2] - 0.10, 5)), -8.5, 8.5, F, 0.001, 0.0022))
    k = skirt(o, f, "town_apron", w + 0.002, f.crotch - 0.25, -52, 52, 0.10, [p, c[0]], full=1.04, up=0.007, gap=0.008, steps=70, h=0.020); o.add("Chest", *k); b = belt(f, F, f.z(w + 0.002), w=0.034, mat="town_leather", buckle="brass", on=[c[0], k[0]], up=0.001, at=30); o.add("Chest", *b, *pouch(f, F, [b[0], c[0]], w - 0.045, -72))


@outfit
def towngown(o, f):
    F, w, kn, an, wr = f.soft(0.018), f.waist, f.L["knee"], f.L["ankle"], f.L["wrist"]; zs = f.bone["upperarm_l"][2]; p = breeches(o, f, "town_hose", end=kn + 0.20, ease=(1.03, 1.03), cufflen=0.13, cuff=0.0055); o.add("Legs", *shoes(o, f), p, *[q for k in "lr" for q in [bandage(f, "leg", k, kn + 0.085, an - 0.035, 0.034, 0.050, 0.0105, f.lower(0.012), "town_hose", seed=4, slope=0.03)]])
    s = tunic(o, f, "town_shirt", w - 0.02, (0.078, 0.05, 0.04), wr - 0.015, [p], w, loose=0.013, ease=(1.10, 1.12), hold=0.012, cuff=0.006, steps=80, h=0.018); o.add("Chest", *s)
    c = tunic(o, f, "town_coat", w - 0.03, (0.094, 0.055, 0.045), 0.115, [p, s[0]], w, loose=0.018, ease=(1.0, 1.03), hold=0.0165, thin=0.008, steps=60, h=0.018, front=0.012); o.add("Chest", *c); o.add("Chest", *lace(o, f, c[:1], f.torso, f.z(np.linspace(w + 0.035, zs - 0.085, 7)), -8, 8, F, 0.001, 0.0020))
    k = skirt(o, f, "town_coat", w + 0.004, 0.115, 0, 360, 0.24, [p, c[0]], full=1.10, up=0.003, steps=110, h=0.024); o.add("Chest", *k); q = run(f, k[:1], f.torso, f.z(np.full(80, 0.145)), np.arange(80) / 80 * 360, f.lower(0.02, 0.03), 0.0026, "town_trim", soft=5, up=0.001); q.keep = skirt_bones(f, w); o.add("Chest", q)
    a = skirt(o, f, "town_apron", w + 0.008, 0.33, -34, 34, 0.17, [p, c[0], k[0]], full=1.05, up=0.010, gap=0.011, steps=80, h=0.022); o.add("Chest", *a); P = f.over([c[0], k[0], a[0]], f.torso, f.z(np.full(56, w + 0.006)), np.arange(56) / 56 * 360, F, 0.001, 2); o.add("Chest", sweep(P, F.grad(P), flat(0.040, 0.004, 0.0015), True, "town_trim", soft=4))
    m = shawl(o, f, "town_wrap", [c[0], s[0]], low=0.030, back=0.12, reach=0.050, neck=0.092, ease=(1.05, 1.08)); o.add("Chest", *m)
