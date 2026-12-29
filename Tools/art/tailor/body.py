"""The hero's bodies, read once from the game's own meshes (export_bodies.py) and kept as arrays (<work>/body_<sex>.npz).

Blender space: metres, Z up, facing -Y, the body's left at +X. Each holds
  P, T, UV        the body's welded points, triangles, each corner's place in the skin's own UV layout
  WI, WV, bones   eight bones and weights a point, and the bones' names
  HP, HT          the head's skin, eyes and lids (its own mesh in the game), for helms, hoods and collars
  B_<bone>        where each bone starts
Run: blender -b -P body.py
"""
import os, sys
import numpy as np

WORK = os.environ.get("WR_TAILOR", "C:/Dev/WildreachArt/Tailor")


def weld(P, tol=1e-5):
    key = np.round(P / tol).astype(np.int64)
    _, first, back = np.unique(key, axis=0, return_index=True, return_inverse=True)
    return P[first], back.reshape(-1), first


def read(path):
    import bpy
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=path)
    o = next(o for o in bpy.data.objects if o.type == "MESH")
    a = next(o for o in bpy.data.objects if o.type == "ARMATURE")
    me = o.data
    me.calc_loop_triangles()
    n = len(me.vertices)
    P = np.empty(n * 3); me.vertices.foreach_get("co", P); P = P.reshape(-1, 3)
    M = np.array(o.matrix_world); P = P @ M[:3, :3].T + M[:3, 3]
    k = len(me.loop_triangles)
    T = np.empty(k * 3, np.int32); me.loop_triangles.foreach_get("vertices", T); T = T.reshape(-1, 3)
    L = np.empty(k * 3, np.int32); me.loop_triangles.foreach_get("loops", L)
    MI = np.empty(k, np.int32); me.loop_triangles.foreach_get("material_index", MI)
    uv = np.empty(len(me.loops) * 2); me.uv_layers[0].data.foreach_get("uv", uv); uv = uv.reshape(-1, 2)[L].reshape(-1, 3, 2)
    names = [g.name for g in o.vertex_groups]
    WI = np.zeros((n, 8), np.int32); WV = np.zeros((n, 8))
    for v in me.vertices:
        g = sorted(((e.weight, e.group) for e in v.groups if e.weight > 0), reverse=True)[:8]
        for i, (w, b) in enumerate(g):
            WI[v.index, i] = b; WV[v.index, i] = w
    WV /= np.maximum(WV.sum(1, keepdims=True), 1e-9)
    bones = {b.name: np.array(a.matrix_world @ b.head_local) for b in a.data.bones}
    mats = [m.name if m else "" for m in me.materials]
    return P, T, uv, MI, mats, WI, WV, names, bones


def make(sex):
    P, T, uv, _, _, WI, WV, names, bones = read(f"{WORK}/src/{sex}_Athletic.fbx")
    Q, back, first = weld(P)
    out = dict(P=Q, T=back[T], UV=uv, WI=WI[first], WV=WV[first], bones=np.array(names))
    for b, h in bones.items():
        out["B_" + b] = h
    P, T, uv, MI, mats, *_ = read(f"{WORK}/src/{sex}_face.fbx")
    print("HEADMATS", mats)
    keep = np.array([any(k in m.lower() for k in ("head", "eyel_", "eyer_", "teeth")) for m in mats])[MI]
    Q, back, first = weld(P)
    t = back[T[keep]]
    used, t = np.unique(t, return_inverse=True)
    out["HP"] = Q[used]; out["HT"] = t.reshape(-1, 3)
    np.savez_compressed(f"{WORK}/body_{sex}.npz", **out)
    print("BODY", sex, len(out["P"]), len(out["T"]), "head", len(out["HP"]), len(out["HT"]), "z", out["HP"].min(0).round(3), out["HP"].max(0).round(3))


def load(sex):
    d = dict(np.load(f"{WORK}/body_{sex}.npz"))
    d["bone"] = {k[2:]: d[k] for k in d if k.startswith("B_")}
    d["names"] = [str(b) for b in d["bones"]]
    return d


if __name__ == "__main__":
    for s in ("M", "F"):
        make(s)
