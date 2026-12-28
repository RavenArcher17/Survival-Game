"""The conifers (conifers.py's shapes): their bark texture, two materials, and nine Nanite trees in /Game/Art/Gen. Safe to
re-run.

Run: blender -b -P Tools/art/pine_bark.py -- <folder>          (only to draw the bark again)
     UnrealEditor-Cmd Wildreach.uproject -run=pythonscript -script="<full path>/Tools/art/make_conifers.py" -unattended -nullrhi
     WR_BARK=<folder> imports the bark from there; WR_TREES=Spruce_A,Pine_B makes only those (none: only the materials).

  SM_Spruce_A..C    12 m, branches from near the ground to a spire       MI_SpruceBark, MI_SpruceNeedle
  SM_Pine_A..C      13 m, a tall trunk, orange up high, an open crown    MI_PineBark, MI_PineNeedle
  SM_WindPine_A..C  8 m, swept over by the wind along +X                 MI_PineBark, MI_PineNeedle
Parameters: Snow (0..1, both), Wind (cm at the branches' ends), Low / High (needles: root and tip colour), Trans, and the
bark's Tint, Orange (how orange it turns up the trunk).
"""
import importlib
import os
import sys
import unreal

_here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, _here)
import conifers
importlib.reload(conifers)
_src = open(os.path.join(_here, "..", "make_build_materials.py"), encoding="utf-8").read()
exec(_src[: _src.index("# ================================================================ M_BuildWood")])
P = unreal.MaterialProperty
GEN = "/Game/Art/Gen/"


def import_bark(folder):
    for name, normal in (("pine_bark_d", False), ("pine_bark_n", True)):
        t = unreal.AssetImportTask()
        t.set_editor_property("filename", os.path.join(folder, name + ".png"))
        t.set_editor_property("destination_path", GEN[:-1])
        t.set_editor_property("destination_name", "T_PineBark_N" if normal else "T_PineBark_D")
        t.set_editor_property("automated", True)
        t.set_editor_property("replace_existing", True)
        t.set_editor_property("save", False)
        asset_tools.import_asset_tasks([t])
        tex = unreal.load_asset(GEN + ("T_PineBark_N" if normal else "T_PineBark_D"))
        tex.set_editor_property("srgb", not normal)
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP if normal else unreal.TextureCompressionSettings.TC_DEFAULT)
        eal.save_loaded_asset(tex)


def tex(name, normal=False):
    e = expr(unreal.MaterialExpressionTextureSample, texture=unreal.load_asset(GEN + name),
             sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL if normal else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    link(expr(unreal.MaterialExpressionTextureCoordinate, coordinate_index=0), e, "UVs")
    return e


def rgb_p(name, rgb):
    return mask(expr(unreal.MaterialExpressionVectorParameter, parameter_name=name, default_value=unreal.LinearColor(*rgb, 1.0)), "r", "g", "b")


def wind(weight, flutter=None):
    """The sway of a branch, the same for its wood and its needles: slow gusts rolling over the land."""
    wp = expr(unreal.MaterialExpressionWorldPosition, world_position_shader_offset=unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    t = expr(unreal.MaterialExpressionTime)
    x, y, z = mask(wp, "r"), mask(wp, "g"), mask(wp, "b")
    sine = lambda v: unary(unreal.MaterialExpressionSine, v, period=6.2831853)
    a = sine(sub(add(add(mul(x, k=1.0 / 1700.0), mul(y, k=1.0 / 2300.0)), mul(z, k=1.0 / 2600.0)), mul(t, k=1.15)))
    b = sine(sub(add(mul(x, k=1.0 / 640.0), mul(y, k=-1.0 / 520.0)), mul(t, k=2.3)))
    amp = mul(mul(weight, scalar_p("Wind", 7.0)), add(add(mul(a, k=0.55), mul(b, k=0.35)), k=0.35))
    push = append(append(mul(amp, k=0.86), mul(amp, k=0.5)), mul(amp, k=0.22))
    return push if flutter is None else add(push, flutter(t))


def snow(catch, edge):
    """How much of it lies here: where it would settle (catch), more of it as Snow rises."""
    s = scalar_p("Snow", 0.0)
    return mul(sat(mul(add(add(catch, mul(edge, k=0.25)), add(mul(s, k=0.75), k=-1.05)), k=3.5)), sat(mul(s, k=8.0)))


def bark_material():
    begin(GEN + "M_ConiferBark")
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    mat.set_editor_property("used_with_nanite", True)
    vc = expr(unreal.MaterialExpressionVertexColor)
    d = tex("T_PineBark_D")
    rgb = mask(d, "r", "g", "b")
    g = mask(d, "g")
    up = sat(mul(add(mask(vc, "r"), k=-0.30), k=2.8))
    low = mul(rgb, rgb_p("Tint", (1.0, 1.0, 1.0)))
    high = mul(add(mul(g, k=0.8), k=0.05), const3((2.3, 1.12, 0.52)))
    colour = lerp(low, high, mul(up, scalar_p("Orange", 0.0)))
    colour = mul(colour, lerp(const(0.86), const(1.14), mask(vc, "g")))
    s = snow(mask(vc, "b"), g)
    mel.connect_material_property(lerp(colour, const3((0.80, 0.84, 0.90)), s), "", P.MP_BASE_COLOR)
    mel.connect_material_property(tex("T_PineBark_N", True), "RGB", P.MP_NORMAL)
    mel.connect_material_property(const(0.88), "", P.MP_ROUGHNESS)
    mel.connect_material_property(const(0.25), "", P.MP_SPECULAR)
    mel.connect_material_property(sat(add(mul(g, k=5.0), k=0.25)), "", P.MP_AMBIENT_OCCLUSION)
    mel.connect_material_property(wind(mask(vc, "a")), "", P.MP_WORLD_POSITION_OFFSET)
    done()


def needle_material():
    begin(GEN + "M_ConiferNeedle")
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("tangent_space_normal", False)
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    mat.set_editor_property("used_with_nanite", True)
    vc = expr(unreal.MaterialExpressionVertexColor)
    tip, own, open_ = mask(vc, "r"), mask(vc, "g"), mask(vc, "a")
    colour = lerp(rgb_p("Low", (0.024, 0.044, 0.02)), rgb_p("High", (0.075, 0.12, 0.05)), add(mul(tip, k=0.65), mul(open_, k=0.35)))
    # (each shoot its own shade, a few of them yellowing; deep in the crown the old needles brown)
    colour = mul(colour, lerp(const3((0.82, 0.86, 0.95)), const3((1.25, 1.14, 0.95)), own))
    colour = lerp(mul(colour, const3((1.15, 0.80, 0.62))), colour, sat(mul(open_, k=2.2)))
    s = snow(mask(vc, "b"), own)
    colour = lerp(colour, const3((0.80, 0.84, 0.90)), s)
    n = expr(unreal.MaterialExpressionVertexNormalWS)
    weight = mask(expr(unreal.MaterialExpressionTextureCoordinate, coordinate_index=0), "r")

    def flutter(t):
        a = mul(mul(tip, unary(unreal.MaterialExpressionSine, add(mul(t, k=4.6), mul(own, k=41.0)), period=6.2831853)), k=0.9)
        return append(append(mul(a, k=0.5), mul(a, k=-0.4)), a)
    mel.connect_material_property(colour, "", P.MP_BASE_COLOR)
    mel.connect_material_property(n, "", P.MP_NORMAL)
    mel.connect_material_property(const(0.72), "", P.MP_ROUGHNESS)
    mel.connect_material_property(const(0.25), "", P.MP_SPECULAR)
    mel.connect_material_property(mul(colour, scalar_p("Trans", 0.5)), "", P.MP_SUBSURFACE_COLOR)
    mel.connect_material_property(lerp(const(0.35), const(1.0), open_), "", P.MP_AMBIENT_OCCLUSION)
    mel.connect_material_property(wind(weight, flutter), "", P.MP_WORLD_POSITION_OFFSET)
    done()


def done():
    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    unreal.log(f"[Wildreach] built {mat.get_name()} ({col[0]} expressions)")


def instance(name, parent, vectors, scalars):
    path = GEN + name
    mi = unreal.load_asset(path) if eal.does_asset_exist(path) else asset_tools.create_asset(name, GEN[:-1], unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, unreal.load_asset(GEN + parent))
    for k, v in vectors.items():
        mel.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(*v, 1.0))
    for k, v in scalars.items():
        mel.set_material_instance_scalar_parameter_value(mi, k, v)
    mel.update_material_instance(mi)
    eal.save_loaded_asset(mi)
    return mi


def buffers(b):
    o = unreal.GeometryScriptSimpleMeshBuffers()
    V, C = unreal.Vector, unreal.LinearColor
    o.set_editor_property("vertices", [V(*p) for p in b.p])
    o.set_editor_property("normals", [V(*n) for n in b.n])
    o.set_editor_property("uv0", [unreal.Vector2D(*u) for u in b.uv])
    o.set_editor_property("vertex_colors", [C(*c) for c in b.c])
    o.set_editor_property("triangles", [unreal.IntVector(*t) for t in b.t])
    return o


def build(kind, i, bark, needle):
    name = f"SM_{kind}_{'ABC'[i]}"
    only = os.environ.get("WR_TREES")
    if only is not None and name[3:] not in [n.strip() for n in only.split(",")]:
        return
    T = conifers.tree(kind, i)
    m = unreal.DynamicMesh()
    ed = unreal.GeometryScript_MeshEdits
    ed.append_buffers_to_mesh(m, buffers(T.bark), 0)
    ed.append_buffers_to_mesh(m, buffers(T.needle), 1)
    path = GEN + name
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    o = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
    o.set_editor_property("enable_recompute_normals", False)
    o.set_editor_property("enable_recompute_tangents", True)
    o.set_editor_property("enable_collision", False)
    o.set_editor_property("enable_nanite", True)
    n = o.get_editor_property("nanite_settings")
    n.set_editor_property("enabled", True)
    # (far off, needles would thin away to nothing: their area is kept)
    n.set_editor_property("shape_preservation", unreal.NaniteShapePreservation.PRESERVE_AREA)
    n.set_editor_property("fallback_target", unreal.NaniteFallbackTarget.PERCENT_TRIANGLES)
    n.set_editor_property("fallback_percent_triangles", 0.03)
    n.set_editor_property("fallback_relative_error", 0.0)
    o.set_editor_property("nanite_settings", n)
    sm, how = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(m, path, o)
    if not sm:
        unreal.log_error(f"[Wildreach] {name}: {how}")
        return
    sm.set_material(0, bark)
    sm.set_material(1, needle)
    # no distance field: a crown's would be one solid lump, and everything in it black
    b = unreal.EditorStaticMeshLibrary.get_lod_build_settings(sm, 0)
    b.set_editor_property("distance_field_resolution_scale", 0.0)
    b.set_editor_property("generate_lightmap_u_vs", False)
    b.set_editor_property("recompute_normals", False)
    unreal.EditorStaticMeshLibrary.set_lod_build_settings(sm, 0, b)
    eal.save_loaded_asset(sm)
    bb = sm.get_bounding_box()
    unreal.log(f"[Wildreach] {name}: bark {len(T.bark.t)}, needles {len(T.needle.t)} triangles, {bb.max.z - bb.min.z:.0f} cm tall, fallback {sm.get_num_triangles(0)}")


if os.environ.get("WR_BARK"):
    import_bark(os.environ["WR_BARK"])
bark_material()
needle_material()
pb = instance("MI_PineBark", "M_ConiferBark", {"Tint": (1.05, 0.95, 0.88)}, {"Orange": 1.0})
sb = instance("MI_SpruceBark", "M_ConiferBark", {"Tint": (0.72, 0.68, 0.68)}, {"Orange": 0.0})
pn = instance("MI_PineNeedle", "M_ConiferNeedle", {"Low": (0.032, 0.055, 0.022), "High": (0.10, 0.145, 0.06)}, {})
sn = instance("MI_SpruceNeedle", "M_ConiferNeedle", {"Low": (0.022, 0.042, 0.021), "High": (0.07, 0.118, 0.055)}, {})
for i in range(3):
    build("Spruce", i, sb, sn)
    build("Pine", i, pb, pn)
    build("WindPine", i, pb, pn)
