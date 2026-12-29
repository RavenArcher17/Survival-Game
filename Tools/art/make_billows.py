"""Clouds with a shape (billows.py): the Haboob Wall's M_Haboob and SM_Haboob_A..C, the Undercloud's SM_CloudBank_A
(MI_CloudBank on the same material), all in /Game/Art/Gen. Safe to re-run.

Run: blender -b -P Tools/art/billows.py -- C:/Dev/WildreachArt/Haboob
     UnrealEditor-Cmd Wildreach.uproject -run=pythonscript -script="<full path>/Tools/art/make_billows.py" -unattended -nullrhi
     WR_HABOOB=material makes only the materials; WR_HABOOB=sky the sky's one and the materials.
The material: dust, dark and red in its creases, pale on its billows; it boils slowly; its edges and everything nearer than
Near..Near+Fade cm dissolve (you walk into fog, not through a surface); Flash / FlashAt light it from within (lightning).
"""
import array
import os
import unreal

_here = os.path.dirname(os.path.abspath(__file__))
_src = open(os.path.join(_here, "..", "make_build_materials.py"), encoding="utf-8").read()
exec(_src[: _src.index("# ================================================================ M_BuildWood")])
P = unreal.MaterialProperty
GEN = "/Game/Art/Gen/"
SRC, PART = "C:/Dev/WildreachArt/Haboob", os.environ.get("WR_HABOOB") or "all"


def rgb_p(name, rgb):
    return mask(expr(unreal.MaterialExpressionVectorParameter, parameter_name=name, default_value=unreal.LinearColor(*rgb, 1.0)), "r", "g", "b")


def material():
    begin(GEN + "M_Haboob")
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    mat.set_editor_property("tangent_space_normal", False)
    mat.set_editor_property("used_with_nanite", True)
    mat.set_editor_property("max_world_position_offset_displacement", 900.0)
    uv = expr(unreal.MaterialExpressionTextureCoordinate, coordinate_index=0)
    own = mask(expr(unreal.MaterialExpressionTextureCoordinate, coordinate_index=1), "r")
    open_, high = mask(uv, "r"), mask(uv, "g")
    n = expr(unreal.MaterialExpressionVertexNormalWS)
    wp = expr(unreal.MaterialExpressionWorldPosition, world_position_shader_offset=unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    x, y, z = mask(wp, "r"), mask(wp, "g"), mask(wp, "b")
    t = expr(unreal.MaterialExpressionTime)
    # (a cloud has a floor: what faces down is one even grey, whole however flat you look at it. Without this the Undercloud
    # from below was loose popcorn, then crumpled paper, each billow's cut its own shade, 12-28)
    flat = mul(sat(mul(mask(n, "b"), k=-1.6)), sat(scalar_p("Floor", 0.0)))
    open_, high, own = lerp(open_, const(0.55), flat), lerp(high, const(0.0), flat), lerp(own, const(0.5), flat)
    sine = lambda v: unary(unreal.MaterialExpressionSine, v, period=6.2831853)
    # the dust: each billow its own shade, redder and darker low down and in the creases
    colour = lerp(rgb_p("Deep", (0.225, 0.128, 0.064)), rgb_p("Lit", (0.50, 0.338, 0.200)), mul(open_, add(mul(high, k=0.35), k=0.65)))
    colour = mul(colour, lerp(scalar_p("Base", 1.0), const(1.0), sat(mul(high, k=1.6))))      # (a cloud's base is in its own shade)
    colour = mul(colour, lerp(const3((0.86, 0.84, 0.82)), const3((1.12, 1.10, 1.06)), own))
    # it boils: swells and sinks over some twenty seconds, the swells climbing and running along it
    a = sine(add(add(mul(x, k=1.0 / 2900.0), mul(y, k=1.0 / 2500.0)), sub(mul(z, k=1.0 / 2100.0), mul(t, k=0.42))))
    b = sine(add(sub(mul(y, k=1.0 / 1500.0), mul(x, k=1.0 / 1700.0)), sub(mul(z, k=1.0 / 1300.0), mul(t, k=0.67))))
    push = mul(add(mul(a, k=0.62), mul(b, k=0.38)), scalar_p("Boil", 420.0))
    # soft edges, and gone close by
    v = expr(unreal.MaterialExpressionCameraVectorWS)
    d = expr(unreal.MaterialExpressionDotProduct)
    link(n, d, "A")
    link(v, d, "B")
    edge = sat(add(mul(d, scalar_p("Edge", 1.9)), mul(flat, k=1.3)))
    # dust scatters the light about inside it: no billow has a dark side as a stone would, so its light is taken half from
    # the billow, half from the bank as a whole (toward you and up)
    soft = unary(unreal.MaterialExpressionNormalize, add(mul(lerp(n, const3((0.0, 0.0, -1.0)), flat), scalar_p("Relief", 0.52)), add(mul(v, k=0.22), const3((0.0, 0.0, 0.34)))))
    near = sat(mul(sub(expr(unreal.MaterialExpressionPixelDepth), scalar_p("Near", 4500.0)), k=1.0 / 11000.0))
    f = expr(unreal.MaterialExpressionMaterialFunctionCall)
    f.set_editor_property("material_function", unreal.load_asset("/Engine/Functions/Engine_MaterialFunctions02/Utility/DitherTemporalAA"))
    link(mul(edge, near), f, "Alpha Threshold")
    # lightning inside: the creases and the thin places let most of it out
    at = sub(wp, rgb_p("FlashAt", (0.0, 0.0, 0.0)))
    q = expr(unreal.MaterialExpressionDotProduct)
    s = mul(at, k=1.0 / 9000.0)
    link(s, q, "A")
    link(s, q, "B")
    glow = mul(unary(unreal.MaterialExpressionExponential, mul(q, k=-1.0)), scalar_p("Flash", 0.0)) if hasattr(unreal, "MaterialExpressionExponential") else mul(op(unreal.MaterialExpressionDivide, const(1.0), add(mul(mul(q, q), k=1.6), k=1.0)), scalar_p("Flash", 0.0))
    glow = mul(mul(glow, add(mul(open_, k=-0.72), k=1.0)), const3((1.0, 0.80, 0.60)))
    mel.connect_material_property(colour, "", P.MP_BASE_COLOR)
    mel.connect_material_property(soft, "", P.MP_NORMAL)
    mel.connect_material_property(const(1.0), "", P.MP_ROUGHNESS)
    mel.connect_material_property(const(0.0), "", P.MP_SPECULAR)
    mel.connect_material_property(mul(colour, mul(open_, scalar_p("Trans", 0.45))), "", P.MP_SUBSURFACE_COLOR)
    mel.connect_material_property(add(mul(open_, k=0.55), k=0.45), "", P.MP_AMBIENT_OCCLUSION)
    mel.connect_material_property(glow, "", P.MP_EMISSIVE_COLOR)
    mel.connect_material_property(f, "Result", P.MP_OPACITY_MASK)
    mel.connect_material_property(mul(n, push), "", P.MP_WORLD_POSITION_OFFSET)
    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    unreal.log(f"[Wildreach] built {mat.get_name()} ({col[0]} expressions)")


def read(path, kind):
    a = array.array(kind)
    with open(path, "rb") as fh:
        a.frombytes(fh.read())
    return a


def instance(name, vectors, scalars):
    path = GEN + name
    mi = unreal.load_asset(path) if eal.does_asset_exist(path) else asset_tools.create_asset(name, GEN[:-1], unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, unreal.load_asset(GEN + "M_Haboob"))
    for k, v in vectors.items():
        mel.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(*v, 1.0))
    for k, v in scalars.items():
        mel.set_material_instance_scalar_parameter_value(mi, k, v)
    mel.update_material_instance(mi)
    eal.save_loaded_asset(mi)


def build(k, name, look):
    b = f"{SRC}/{k}"
    p, n, u, t = read(b + ".p", "f"), read(b + ".n", "f"), read(b + ".u", "f"), read(b + ".t", "i")
    V, V2 = unreal.Vector, unreal.Vector2D
    o = unreal.GeometryScriptSimpleMeshBuffers()
    o.set_editor_property("vertices", [V(p[i] * 100, p[i + 1] * 100, p[i + 2] * 100) for i in range(0, len(p), 3)])
    o.set_editor_property("normals", [V(n[i], n[i + 1], n[i + 2]) for i in range(0, len(n), 3)])
    o.set_editor_property("uv0", [V2(u[i], u[i + 1]) for i in range(0, len(u), 3)])
    o.set_editor_property("uv1", [V2(u[i + 2], 0.0) for i in range(0, len(u), 3)])
    # (a face's front is the side its corners turn clockwise on, seen from outside: against the first face's own normal)
    e = [[p[t[c] * 3 + j] for j in range(3)] for c in range(3)]
    r, s = [e[2][j] - e[0][j] for j in range(3)], [e[1][j] - e[0][j] for j in range(3)]
    c = (r[1] * s[2] - r[2] * s[1], r[2] * s[0] - r[0] * s[2], r[0] * s[1] - r[1] * s[0])
    flip = sum(c[j] * n[t[0] * 3 + j] for j in range(3)) < 0
    I = unreal.IntVector
    o.set_editor_property("triangles", [I(t[i], t[i + 2], t[i + 1]) if flip else I(t[i], t[i + 1], t[i + 2]) for i in range(0, len(t), 3)])
    m = unreal.DynamicMesh()
    unreal.GeometryScript_MeshEdits.append_buffers_to_mesh(m, o, 0)
    path = GEN + name
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    q = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
    q.set_editor_property("enable_recompute_normals", False)
    q.set_editor_property("enable_recompute_tangents", True)
    q.set_editor_property("enable_collision", False)
    q.set_editor_property("enable_nanite", True)
    g = q.get_editor_property("nanite_settings")
    g.set_editor_property("enabled", True)
    g.set_editor_property("fallback_target", unreal.NaniteFallbackTarget.PERCENT_TRIANGLES)
    g.set_editor_property("fallback_percent_triangles", 0.02)
    g.set_editor_property("fallback_relative_error", 0.0)
    q.set_editor_property("nanite_settings", g)
    sm, how = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(m, path, q)
    if not sm:
        unreal.log_error(f"[Wildreach] {name}: {how}")
        return
    sm.set_material(0, unreal.load_asset(GEN + look))
    s = unreal.EditorStaticMeshLibrary.get_lod_build_settings(sm, 0)
    s.set_editor_property("distance_field_resolution_scale", 0.0)
    s.set_editor_property("generate_lightmap_u_vs", False)
    s.set_editor_property("recompute_normals", False)
    unreal.EditorStaticMeshLibrary.set_lod_build_settings(sm, 0, s)
    eal.save_loaded_asset(sm)
    bb = sm.get_bounding_box()
    unreal.log(f"[Wildreach] {name}: {len(t) // 3} triangles, {(bb.max.x - bb.min.x) / 100:.0f} x {(bb.max.y - bb.min.y) / 100:.0f} x {(bb.max.z - bb.min.z) / 100:.0f} m, turned {flip}")


material()
instance("MI_CloudBank", {"Deep": (0.44, 0.49, 0.57), "Lit": (0.78, 0.79, 0.81)}, {"Boil": 160.0, "Trans": 0.4, "Edge": 1.25, "Relief": 0.34, "Base": 0.5, "Floor": 1.3})
if PART == "all":
    for k in "ABC":
        build("haboob_" + k, "SM_Haboob_" + k, "M_Haboob")
if PART != "material":
    build("cloudbank", "SM_CloudBank_A", "MI_CloudBank")
