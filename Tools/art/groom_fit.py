"""How every hairstyle, beard and brow sits on each of our faces (12-28): Data/groom_fit.json, read by AWRCharacter.

The MetaHuman grooms were made on four different template heads, and all were fitted as if made on one: some sat 1-3 cm
low or narrow, under the scalp (bald crowns with a few braids over them). For each groom: which head it was made on (the one
its cards lie on), then for each face the pitch, scale and move that best carry the skin under it to the same skin on the
face (found by the texture layout, which all share), then out until no more of it is under the skin than was there.

  1. Tools/art/groom_heads.py in the editor (needs the MetaHumanCharacter plugin)     2. blender -b -P Tools/art/groom_fit.py
Run both again when a face's mesh or its hairstyles change.
"""
import json
import math
import os
import tempfile

import numpy as np
from mathutils.bvhtree import BVHTree
from mathutils import Vector
from mathutils.geometry import barycentric_transform
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../.."))
D = json.load(open(os.path.join(tempfile.gettempdir(), "wildreach_heads.json")))
ART = json.load(open(os.path.join(ROOT, "Data/player_art.json"), encoding="utf-8"))
heads = [k for k in D if not k.startswith("G_")]
S = {}
for k in heads:
    v = np.array(D[k]["v"]); t = np.array(D[k]["t"]); m = np.array(D[k]["m"]); u = np.array(D[k]["u"]).reshape(-1, 3, 2)
    topv = int(np.argmax(v[:, 2])); mid = m[np.where((t == topv).any(axis=1))[0][0]]
    keep = m == mid
    tt, uu = t[keep], u[keep]
    # the skin's triangles laid out in the texture, to look a spot up by where it is on it
    pts = [Vector((a[0], a[1], 0)) for tri in uu for a in tri]
    uvt = BVHTree.FromPolygons(pts, [(3 * i, 3 * i + 1, 3 * i + 2) for i in range(len(tt))])
    vu = {}
    for tri, q in zip(tt, uu):
        for a, b in zip(tri, q): vu.setdefault(int(a), b)
    top = v[:, 2].max(); s = v[v[:, 2] > top - 12]
    S[k] = dict(v=v, t=tt, u=uu, uvt=uvt, pts=pts, vu=vu, top=top, c=Vector((0, (s[:, 1].max() + s[:, 1].min()) / 2, top - 9)), bvh=BVHTree.FromPolygons([Vector(p) for p in v], [tuple(int(x) for x in q) for q in tt]))
    print("HEAD", k, "skin section", mid, "of", sorted(set(m.tolist())), len(tt), "tris, uv", uu.min(axis=(0, 1)).round(3), uu.max(axis=(0, 1)).round(3))
def lookup(k, uv):
    h = S[k]; co, n, i, d = h["uvt"].find_nearest(Vector((uv[0], uv[1], 0)))
    if co is None or d > 0.003: return None
    a, b, c = h["pts"][3 * i:3 * i + 3]; p, q, r = [Vector(h["v"][x]) for x in h["t"][i]]
    w = barycentric_transform(co, a, b, c, p, q, r)
    return None if any(math.isnan(x) for x in w) else np.array(w)
def solve(P, Q, W=None):
    best = None
    for th in np.arange(-14, 14.01, 0.5):
        c, s = math.cos(math.radians(th)), math.sin(math.radians(th)); R = np.array([[1, 0, 0], [0, c, -s], [0, s, c]])
        Y = Q @ R                                       # R^-1 y
        sc, tr = np.zeros(3), np.zeros(3)
        for a in range(3):
            pm, ym = P[:, a].mean(), Y[:, a].mean(); d = P[:, a] - pm
            sc[a] = np.clip((d @ (Y[:, a] - ym)) / max(d @ d, 1e-6), 0.8, 1.3); tr[a] = ym - sc[a] * pm
        tr[0] = 0
        E = P * sc + tr - Y; e = math.sqrt((E * E).sum(axis=1).mean())
        if best is None or e < best[0] - 1e-6: best = (e, th, sc, R @ tr, R)
    return best
def signed(k, P):
    h = S[k]; out = np.zeros(len(P))
    for i, p in enumerate(P):
        co, n, idx, d = h["bvh"].find_nearest(Vector(p)); out[i] = d if (Vector(p) - co).dot(n) > 0 else -d
    return out
rng = np.random.default_rng(1)
TEM = [k for k in heads if k.startswith("T_")]
# (the faces' normals point out?)
for k in heads:
    co, n, i, d = S[k]["bvh"].find_nearest(S[k]["c"] + Vector((0, 0, 30))); S[k]["flip"] = n.z < 0
    if S[k]["flip"]: print("flip", k)
def sg(k, P): return -signed(k, P) if S[k]["flip"] else signed(k, P)
grooms = {}
for g in [k for k in D if k.startswith("G_")]:
    P = np.array(D[g]["v"]); P = P[rng.choice(len(P), min(2500, len(P)), replace=False)]
    best = None
    for t in TEM:
        d = sg(t, P); near = np.percentile(d, 3); score = abs(np.percentile(d, 3)) + (d < -0.15).mean() * 3 + abs(np.percentile(d, 25))
        if best is None or score < best[0]: best = (score, t, d)
    grooms[g[2:]] = (P, best[1], best[2]); print("MADE", g[2:], "on", best[1], "p3 %.2f p25 %.2f p50 %.2f in %.0f%%" % (*np.percentile(best[2], [3, 25, 50]), 100 * (best[2] < -0.15).mean()))
OUT = {}
cache = {}
for sex in ("m", "f"):
    for i, f in enumerate(ART["hero"][sex]["faces"]):
        F = sex + str(i); names = set()
        for g in f["grooms"].values(): names.add(g.get("groom", "").split("/")[-1].split(".")[0])
        for o in f.get("options", {}).values():
            for g in o.values(): names.add((g.get("groom") or "").split("/")[-1].split(".")[0])
        row = {}
        for n in sorted(names):
            if n not in grooms: continue
            P, T, d0 = grooms[n]; h = S[T]
            # the template's skin under and just round this groom, and where the same skin is on this face
            vs = np.array(sorted(h["vu"].keys())); V = h["v"][vs]
            lo, hi = P.min(axis=0) - 1.0, P.max(axis=0) + 1.0
            ok = ((V > lo) & (V < hi)).all(axis=1); idx = vs[ok]
            if len(idx) > 1500: idx = rng.choice(idx, 1500, replace=False)
            dm = np.array([np.min(((P - h["v"][j]) ** 2).sum(axis=1)) for j in idx]); idx = idx[dm < 1.5 ** 2]
            A, Bq = [], []
            for j in idx:
                q = cache.get((F, T, int(j)), 0)
                if isinstance(q, int): q = cache[(F, T, int(j))] = lookup(F, h["vu"][int(j)])
                if q is not None: A.append(h["v"][j]); Bq.append(q)
            A, Bq = np.array(A), np.array(Bq)
            if len(A) < 60: print("few", F, n, len(A)); continue
            e, th, sc, tr, R = solve(A, Bq)
            # out until no more of it is under the skin than was on the head it was made on
            C = np.array(S[F]["c"]); near = d0 < 0.8; want = np.percentile(d0[near], 4) if near.any() else 0
            grow = 0.0
            for it in range(12):
                Y = ((P * sc) @ R.T + tr); Y = C + (Y - C) * (1 + grow); d = sg(F, Y)
                if np.percentile(d[near], 4) >= want - 0.12 or n.startswith("Eyebrows"): break
                grow += 0.006
            if n.startswith("Eyebrows"):
                tr = tr + np.array([0, max(0.0, min(0.35, want - np.percentile(d[near], 4))), 0])   # brows: just forward
            # y = R S p + T, then grown about C: scale and T both times (1+grow)
            sc2, tr2 = sc * (1 + grow), C + (tr - C) * (1 + grow)
            row[n] = [round(float(x), 4) for x in (*sc2, th, tr2[1], tr2[2])]
            print("FIT", F, n, T, "n %d rms %.2f pitch %.1f scale %.3f %.3f %.3f move %.2f %.2f grow %.3f | under skin %.0f%% (was %.0f%%) p4 %.2f want %.2f" % (len(A), e, th, *sc, tr2[1], tr2[2], grow, 100 * (d < -0.15).mean(), 100 * (d0 < -0.15).mean(), np.percentile(d[near], 4), want))
        OUT[f["id"]] = row
with open(os.path.join(ROOT, "Data/groom_fit.json"), "w", newline="\n") as o:
    o.write('{ "_comment": "Generated by Tools/art/groom_fit.py: each face\'s fit of each groom: scale x, y, z, then pitch (deg about X), then move y, z (cm), from the head it was made on to the face\'s own space.",\n')
    o.write(",\n".join('  "%s": { %s }' % (k, ", ".join('"%s": %s' % (n, json.dumps(v)) for n, v in r.items())) for k, r in OUT.items()))
    o.write("\n}\n")
