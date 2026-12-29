"""M_MushroomSkin: the caverns' caps, stipes and brackets (WRMushroom.cpp). Safe to re-run.
Run: UnrealEditor-Cmd Wildreach.uproject -run=pythonscript -script="Tools/art/make_mushroom_material.py"

Vertex colour (linear, as stored) is the flesh's own colour, vertex alpha how thin it is there: light passes through a
cap's rim and a veil's skirt. A fine fibre runs along V (up a stipe, out from a cap's middle), with a relief to match.
"""
import os
import unreal

_here = os.path.dirname(os.path.abspath(__file__))
_src = open(os.path.join(_here, "..", "make_build_materials.py"), encoding="utf-8").read()
exec(_src[: _src.index("# ================================================================ M_BuildWood")])

VAR = "/Game/MWLandscapeAutoMaterial/Textures/Extra/TEX_MWAM_Variation_msk"
begin("/Game/Terrain/M_MushroomSkin")
mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
mat.set_editor_property("two_sided", True)
vc = expr(unreal.MaterialExpressionVertexColor)
rgb = mask(vc, "r", "g", "b")
thin = mask(vc, "a")
uv = expr(unreal.MaterialExpressionTextureCoordinate)
u, v = mask(uv, "r"), mask(uv, "g")
fibre = mask(tex(VAR, append(mul(u, k=1.9), mul(v, k=0.16))), "g")
fibre2 = mask(tex(VAR, append(mul(u, k=5.3), mul(v, k=0.45))), "b")
blot = mask(tex(VAR, append(mul(u, k=0.31), mul(v, k=0.53))), "r")
shade = mul(lerp(const(0.72), const(1.24), add(mul(fibre, k=0.6), mul(fibre2, k=0.4))), lerp(const(0.8), const(1.18), blot))
base = mul(rgb, shade)
bark_n = mask(tex("/Game/Art/Gen/T_PineBark_N", append(mul(u, k=0.9), mul(v, k=0.4))), "r", "g", "b")
flat = const3((0.0, 0.0, 1.0))
normal = normalized(lerp(flat, bark_n, const(0.45)))
mel.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
mel.connect_material_property(mul(mul(base, thin), k=0.9), "", unreal.MaterialProperty.MP_SUBSURFACE_COLOR)
mel.connect_material_property(lerp(const(0.52), const(0.82), fibre), "", unreal.MaterialProperty.MP_ROUGHNESS)
mel.connect_material_property(const(0.35), "", unreal.MaterialProperty.MP_SPECULAR)
mel.connect_material_property(normal, "", unreal.MaterialProperty.MP_NORMAL)
mel.recompile_material(mat)
eal.save_loaded_asset(mat)
unreal.log(f"[Wildreach] built {mat.get_name()} ({col[0]} expressions)")
