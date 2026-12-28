"""The running water of the round island (WRRiver: the Forest's river and brooks, the Meadow's stream, the Graveyard's
winterbourne). Safe to re-run.

Run: UnrealEditor-Cmd Wildreach.uproject -run=pythonscript -script="Tools/terrain/build_river_material.py" -unattended -nullrhi

  M_RiverWater  single layer water: clear over its bed, going to its own colour with its true depth, mirroring what stands
                round it. UV0 = metres along the flow and across it; vertex colour R how steep it runs (white water), G how
                fast (x 4 m/s), B how deep (x 2.5 m). The ripples ride the flow (two passes of each, one fading in as the
                other starts over, so the fast middle never shears away from the slow banks); foam where it's steep, a thin
                lapping line at the shore and round anything standing in it; sunlight's net on the bed in the shallows.
                Parameters: Absorb, Scatter (per cm), Speed.
"""
import os
import unreal

_here = os.path.dirname(os.path.abspath(__file__))
_src = open(os.path.join(_here, "..", "make_build_materials.py"), encoding="utf-8").read()
exec(_src[: _src.index("# ================================================================ M_BuildWood")])

begin("/Game/Terrain/M_RiverWater")
# (clearing a material leaves its water output node behind, and with two it won't compile: the old one goes by hand)
for _old in unreal.ObjectIterator(unreal.MaterialExpressionSingleLayerWaterMaterialOutput):
    if _old.get_outer() == mat:
        mel.delete_material_expression(mat, _old)
mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)
mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
mat.set_editor_property("two_sided", False)
mat.set_editor_property("tangent_space_normal", True)
mat.set_editor_property("refraction_method", unreal.RefractionMode.RM_PIXEL_NORMAL_OFFSET)

COMMON = """
struct FN {
  float2 h2(float2 p) { float3 q = frac(float3(p.xyx) * float3(.1031, .1030, .0973)); q += dot(q, q.yzx + 33.33); return frac((q.xx + q.yz) * q.zy); }
  float vn(float2 p) { float2 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f); return lerp(lerp(h2(i).x, h2(i + float2(1, 0)).x, f.x), lerp(h2(i + float2(0, 1)).x, h2(i + float2(1, 1)).x, f.x), f.y); }
  float2 cell(float2 p, float t) { float2 i = floor(p), f = frac(p); float a = 8, b = 8;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { float2 g = float2(x, y), o = h2(i + g); o = 0.5 + 0.42 * sin(t + 6.2831 * o); float2 r = g + o - f; float d = dot(r, r); if (d < a) { b = a; a = d; } else if (d < b) b = d; }
    return sqrt(float2(a, b)); }
} N;
"""


def custom_node(name, out, code, ins):
    e = expr(unreal.MaterialExpressionCustom, output_type=out, description=name, code=COMMON + code)
    arr = []
    for k in ins:
        c = unreal.CustomInput()
        c.set_editor_property("input_name", k)
        arr.append(c)
    e.set_editor_property("inputs", arr)
    for k, (src, pin) in ins.items():
        link(src, e, k, pin)
    return e


F1, F3, F4 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3, unreal.CustomMaterialOutputType.CMOT_FLOAT4
uv = expr(unreal.MaterialExpressionTextureCoordinate)
t = expr(unreal.MaterialExpressionTime)
vc = expr(unreal.MaterialExpressionVertexColor)
wp = expr(unreal.MaterialExpressionWorldPosition)
cam = expr(unreal.MaterialExpressionCameraPositionWS)
dist = op(unreal.MaterialExpressionDistance, cam, wp)
cv = expr(unreal.MaterialExpressionCameraVectorWS)
behind = expr(unreal.MaterialExpressionSceneDepthWithoutWater)
behind.set_editor_property("fallback_depth", 100000.0)
pd = expr(unreal.MaterialExpressionPixelDepth)
speed = expr(unreal.MaterialExpressionScalarParameter, parameter_name="Speed", default_value=1.0)


def tex(path):
    a = unreal.load_asset(path)
    return expr(unreal.MaterialExpressionTextureObject, texture=a, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)


W = "/Game/WaterMaterials/Textures/"
n1, n2 = tex(W + "T_River_Waves01_Normals"), tex(W + "T_Water_Normal")

# how much water lies under this pixel, straight down, cm
under = custom_node("Under", F1, "return max(0, (B - D) * L / max(D, 1.0)) * abs(CV.z);",
                    {"B": (behind, ""), "D": (pd, ""), "L": (dist, ""), "CV": (cv, "")})

# ---- the surface: xyz its normal (x down the flow), w the foam
surf = custom_node("Surface", F4, """
// (a steep reach breaks and smooths by turns, a run then a riffle, not one long white sheet)
float rapid = VC.r * (0.3 + 0.95 * smoothstep(0.25, 0.75, N.vn(float2(UV.x * 0.075, UV.y * 0.03 + 3.7)))), v = VC.g * 4.0 * Sp;
float2 g = 0; float foam = 0;
float off = N.vn(UV * 0.35) * 1.0;
float near = saturate(1.2 - L / 5200.0), mid = saturate(1.15 - L / 16000.0);
for (int i = 0; i < 2; i++)
{
    float ph = frac(T * 0.37 + off + i * 0.5), w = 1 - abs(2 * ph - 1);
    float2 u = UV - float2(v * (ph - 0.5) * 2.7, 0) + i * float2(3.71, 1.37);
    float2 a = UnpackNormalMap(Texture2DSample(NA, NASampler, u * float2(0.21, 0.27))).xy;
    float2 b = UnpackNormalMap(Texture2DSample(NB, NBSampler, u * float2(0.55, 0.72) + 0.31)).xy;
    float2 c = UnpackNormalMap(Texture2DSample(NB, NBSampler, u.yx * float2(0.115, 0.09) + 0.63)).xy;
    g += w * (a * 0.5 * mid + b * 0.5 * near + c.yx * 0.2);
    // white water: a lace of cells drawn out down the flow, whole where it breaks
    float2 q = N.cell(u * float2(1.15, 2.3) + 1.7 * N.vn(u * 0.9), T * 0.6 + i);
    float lace = 1 - smoothstep(0.03, 0.2 + 0.25 * rapid, q.y - q.x);
    float fine = 1 - smoothstep(0.02, 0.24, N.cell(u * float2(3.1, 5.3), T + i).x - 0.1);
    foam += w * saturate(lace * 0.7 + fine * 0.3 * rapid);
}
float calm = 0.3 + 0.5 * saturate(v * 0.5);
g *= calm * (1.0 + 1.3 * rapid);
// where the foam lies: the steep runs in streaks, not all over; and the shore's lapping line
float streak = N.vn(UV * float2(0.13, 0.7) - float2(T * v * 0.05, 0)) * 0.65 + N.vn(UV * float2(0.4, 1.9) - float2(T * v * 0.16, 0)) * 0.35;
float cover = smoothstep(0.98 - 0.6 * rapid, 1.3 - 0.55 * rapid, streak);
float white = cover * lerp(foam, 1, saturate(cover * 1.4 - 0.7) * 0.3);
float lap = 3.0 + 2.2 * sin(T * 1.3 + N.vn(UV * 0.8) * 9.0) + 5.0 * N.vn(UV * 2.3 + T * 0.1);
float shore = (1 - smoothstep(lap * 0.25, lap, D)) * foam * smoothstep(0.35, 0.75, N.vn(UV * 1.3 + T * 0.05)) * (0.12 + 0.5 * rapid);
float f = saturate(white + shore) * lerp(0.75, 1.0, near);
return float4(normalize(float3(g, 1.0)), f);
""", {"UV": (uv, ""), "T": (t, ""), "VC": (vc, ""), "Sp": (speed, ""), "L": (dist, ""), "D": (under, ""), "NA": (n1, ""), "NB": (n2, "")})
nrm, foam = mask(surf, "r", "g", "b"), mask(surf, "a")

# ---- the bed under it: the sun's net of light in the shallows
net = custom_node("Caustics", F1, """
float ray = max(0, (B - D) * L / max(D, 1.0));
float2 p = (P.xy - CV.xy * ray) * 0.01;
p += 0.12 * float2(sin(p.y * 3.1 + T), cos(p.x * 2.7 - T * 0.8));
float a = N.cell(p * 2.2, T * 0.9).x, b = N.cell(p * 3.4 + 7.3, -T * 1.1).x;
float c = saturate(min(a, b) * 1.35);
float k = smoothstep(4, 22, H) * (1 - smoothstep(90, 190, H)) * saturate(1.3 - L / 4000.0);
return 1 + k * (c * c * c * 2.4 - 0.22);
""", {"P": (wp, ""), "CV": (cv, ""), "B": (behind, ""), "D": (pd, ""), "L": (dist, ""), "T": (t, ""), "H": (under, "")})

absorb = expr(unreal.MaterialExpressionVectorParameter, parameter_name="Absorb", default_value=unreal.LinearColor(0.011, 0.0042, 0.0055, 0))
scatter = expr(unreal.MaterialExpressionVectorParameter, parameter_name="Scatter", default_value=unreal.LinearColor(0.0005, 0.001, 0.00075, 0))
out = expr(unreal.MaterialExpressionSingleLayerWaterMaterialOutput)
# (white water is full of air: it throws back light all through)
link(add(mask(scatter, "r", "g", "b"), mul(foam, k=0.006)), out, "ScatteringCoefficients")
link(mask(absorb, "r", "g", "b"), out, "AbsorptionCoefficients")
link(const(0.2), out, "PhaseG")
link(net, out, "ColorScaleBehindWater")

mel.connect_material_property(const3((0.72, 0.76, 0.77)), "", unreal.MaterialProperty.MP_BASE_COLOR)
mel.connect_material_property(nrm, "", unreal.MaterialProperty.MP_NORMAL)
mel.connect_material_property(add(mul(foam, k=0.5), lerp(const(0.05), const(0.16), sat(mul(dist, k=1.0 / 20000.0)))), "", unreal.MaterialProperty.MP_ROUGHNESS)
# (thinning out to a wet film at its edge, not a sheet of glass cut off where it meets the bank)
film = custom_node("Film", F1, "return smoothstep(0.0, 9.0, D);", {"D": (under, "")})
mel.connect_material_property(mul(film, k=0.255), "", unreal.MaterialProperty.MP_SPECULAR)
mel.connect_material_property(mul(foam, k=0.85), "", unreal.MaterialProperty.MP_OPACITY)
mel.connect_material_property(const(1.18), "", unreal.MaterialProperty.MP_REFRACTION)
mel.recompile_material(mat)
eal.save_loaded_asset(mat)
unreal.log(f"[Wildreach] built {mat.get_name()} ({col[0]} expressions)")
