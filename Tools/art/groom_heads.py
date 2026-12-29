"""The shapes groom_fit.py works from: the four template heads the MetaHuman hairstyles were made on, our twelve faces
(with their texture layout) and every hairstyle's cards, written to %TEMP%/wildreach_heads.json. Run in the editor:

  UnrealEditor-Cmd.exe Wildreach.uproject -run=pythonscript -script=Tools/art/groom_heads.py -unattended -nullrhi
"""
import json
import os
import tempfile

import unreal

OUT = os.path.join(tempfile.gettempdir(), "wildreach_heads.json")
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../.."))
def log(s): unreal.log("[tailor] " + s)
art = json.load(open(os.path.join(ROOT, "Data/player_art.json"), encoding="utf-8"))
want = {"T_face": "/MetaHumanCharacter/Face/SKM_Face", "T_low": "/MetaHumanCharacter/Optional/Grooms/GroomMesh/MH_Groom_Head", "T_leg1": "/MetaHumanCharacter/Optional/Grooms/GroomMesh/SKM_Groom_Head_Legacy01", "T_leg2": "/MetaHumanCharacter/Optional/Grooms/GroomMesh/SKM_Groom_Head_Legacy02"}
grooms = {}
for sex in ("m", "f"):
    for i, f in enumerate(art["hero"][sex]["faces"]):
        want["%s%d" % (sex, i)] = f["face"].split(".")[0]
        for sl, os_ in f.get("options", {}).items():
            for k, o in os_.items():
                if o.get("groom"): grooms[o["groom"].split("/")[-1].split(".")[0]] = o["groom"].split(".")[0]
        for slot, g in f["grooms"].items():
            if g.get("groom"): grooms[g["groom"].split("/")[-1].split(".")[0]] = g["groom"].split(".")[0]
GS = unreal.GeometryScript_AssetUtils
MQ = unreal.GeometryScript_MeshQueries
def pick(r, kind):
    for q in (r if isinstance(r, tuple) else (r,)):
        if isinstance(q, kind): return q
    raise Exception("no %s in %s" % (kind, [type(q) for q in r]))
def uvs(dm, n):
    out, mats = [], []
    for i in range(n):
        r = MQ.get_triangle_u_vs(dm, 0, i)
        q = [x for x in r if isinstance(x, unreal.Vector2D)]
        out.append([round(c, 5) for p in q for c in (p.x, p.y)])
        m = unreal.GeometryScript_Materials.get_triangle_material_id(dm, i)
        mats.append(int([x for x in (m if isinstance(m, tuple) else (m,)) if isinstance(x, int) and not isinstance(x, bool)][0]))
    return out, mats
def verts(asset, full=False):
    dm = unreal.DynamicMesh()
    if isinstance(asset, unreal.SkeletalMesh):
        GS.copy_mesh_from_skeletal_mesh(asset, dm, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD(unreal.GeometryScriptLODType.RENDER_DATA, 0))
    else:
        GS.copy_mesh_from_static_mesh(asset, dm, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD(unreal.GeometryScriptLODType.SOURCE_MODEL, 0))
    vl = pick(MQ.get_all_vertex_positions(dm, False), unreal.GeometryScriptVectorList)
    ps = pick(unreal.GeometryScript_List.convert_vector_list_to_array(vl), (list, unreal.Array))
    tl = pick(MQ.get_all_triangle_indices(dm, False), unreal.GeometryScriptTriangleList)
    ts = pick(unreal.GeometryScript_List.convert_triangle_list_to_array(tl), (list, unreal.Array))
    if full:
        u, m = uvs(dm, len(ts))
        return [[round(p.x, 3), round(p.y, 3), round(p.z, 3)] for p in ps], [[t.x, t.y, t.z] for t in ts], u, m
    return [[round(p.x, 3), round(p.y, 3), round(p.z, 3)] for p in ps], [[t.x, t.y, t.z] for t in ts]
data = {}
for k, p in want.items():
    a = unreal.load_asset(p)
    if not a: log("missing " + p); continue
    try:
        v, t, u, mt = verts(a, True); data[k] = {"v": v, "t": t, "u": u, "m": mt}
        b = a.get_imported_bounds() if hasattr(a, "get_imported_bounds") else a.get_bounds()
        log("%s %d verts z %.1f..%.1f bounds %s %s" % (k, len(v), min(q[2] for q in v), max(q[2] for q in v), b.origin, b.box_extent))
    except Exception as e: log("fail %s %s" % (k, e))
for k, p in grooms.items():
    a = unreal.load_asset(p)
    if not a: log("missing " + p); continue
    try:
        n = 0
        for c in a.get_editor_property("hair_groups_cards"):
            m = c.get_editor_property("imported_mesh")
            if m and "G_" + k not in data:
                v, t = verts(m); data["G_" + k] = {"v": v, "t": t}
                log("%s cards %d verts z %.1f..%.1f lod %s" % (k, len(v), min(q[2] for q in v), max(q[2] for q in v), c.get_editor_property("lod_index")))
            n += 1
        if "G_" + k not in data: log("%s has %d card rows, no mesh" % (k, n))
    except Exception as e: log("fail %s %s" % (k, e))
json.dump(data, open(OUT, "w"))
log("written %d" % len(data))
