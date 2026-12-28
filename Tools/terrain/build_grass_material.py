"""The ground cover's one material (WRGroundCover: grass, tussocks, leaf mats, flowers, pebbles and leaves grown round you
on every land of the round island). Safe to re-run.

Run: UnrealEditor-Cmd Wildreach.uproject -run=pythonscript -script="Tools/terrain/build_grass_material.py" -unattended -nullrhi

  M_GroundGrass  opaque blades, both sides, light through them. The colour is the ground's own under each patch (custom
                 data 0-2, linear), dark at the root and light at the tip, going over to a second colour (3-5: straw tips,
                 petals) by custom data 6 and the vertex alpha. Vertex colour: R how far up the blade, G a number of its
                 own, B how far the wind bends it, A petals. The normals point up with the ground's, so a lawn is lit as
                 the ground is and reads the same colour near and far. Parameters: FadeFrom / FadeTo (cm: past them the
                 blades sink into the ground), Wind (cm at the tip), Trans (light through the blades).
"""
import os
import unreal

_here = os.path.dirname(os.path.abspath(__file__))
_src = open(os.path.join(_here, "..", "make_build_materials.py"), encoding="utf-8").read()
exec(_src[: _src.index("# ================================================================ M_BuildWood")])

begin("/Game/Terrain/M_GroundGrass")
mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
mat.set_editor_property("two_sided", True)
mat.set_editor_property("tangent_space_normal", False)
mat.set_editor_property("used_with_instanced_static_meshes", True)

vc = expr(unreal.MaterialExpressionVertexColor)
up, rnd, bend = mask(vc, "r"), mask(vc, "g"), mask(vc, "b")
petal = expr(unreal.MaterialExpressionComponentMask, r=True, g=False, b=False, a=False)
link(vc, petal, "", "A")


def rgb3(i, d):
    return append(append(custom(i, d[0]), custom(i + 1, d[1])), custom(i + 2, d[2]))


base = rgb3(0, (0.09, 0.16, 0.04))
tip = rgb3(3, (0.3, 0.26, 0.1))
tip_amount = custom(6, 0.3)
wp = expr(unreal.MaterialExpressionWorldPosition, world_position_shader_offset=unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
cam = expr(unreal.MaterialExpressionCameraPositionWS)
dist = op(unreal.MaterialExpressionDistance, cam, wp)

# ---- colour
body = mul(base, lerp(const(0.5), const(1.3), up))
top = mul(tip, lerp(const(0.65), const(1.25), up))
to_tip = sat(add(petal, mul(mul(mul(up, up), tip_amount), lerp(const(0.4), const(1.6), rnd))))
colour = mul(lerp(body, top, to_tip), lerp(const(0.8), const(1.18), rnd))
# far off the blades ease to the ground's own flat colour, so the edge of the grass doesn't show
far_k = sat(mul(add(dist, k=-2500.0), k=1.0 / 4000.0))
colour = lerp(colour, mul(base, k=0.92), mul(mul(far_k, k=0.6), sub(const(1.0), petal)))

# ---- wind: slow gusts rolling over the land and a flutter of each blade's own
t = expr(unreal.MaterialExpressionTime)
wx, wy = mask(wp, "r"), mask(wp, "g")
roll = add(mul(wx, k=1.0 / 900.0), mul(wy, k=1.0 / 1500.0))
sine = lambda x: unary(unreal.MaterialExpressionSine, x, period=6.2831853)
gust = add(mul(sine(sub(roll, mul(t, k=1.25))), k=0.5), k=0.5)
gust2 = add(mul(sine(sub(add(mul(wx, k=1.0 / 310.0), mul(wy, k=-1.0 / 420.0)), mul(t, k=2.1))), k=0.5), k=0.5)
flutter = mul(sine(add(mul(t, k=5.3), mul(rnd, k=37.0))), k=0.16)
sway = add(add(mul(mul(gust, gust), k=0.75), mul(gust2, k=0.25)), flutter)
wind = scalar_p("Wind", 11.0)
amp = mul(mul(mul(mul(up, up), bend), wind), sway)
push = append(append(mul(amp, k=0.86), mul(amp, k=0.5)), mul(amp, k=-0.28))
# ---- and past the edge of the range it sinks away, each blade at its own distance
fade_from, fade_to = scalar_p("FadeFrom", 5200.0), scalar_p("FadeTo", 6800.0)
d2 = add(dist, mul(rnd, k=600.0))
k = sat(op(unreal.MaterialExpressionDivide, sub(d2, fade_from), sub(fade_to, fade_from)))
sink = append(append(const(0.0), const(0.0)), mul(k, k=-75.0))
wpo = add(push, sink)

# ---- lit as the ground is: the mesh's normals (up) on both faces (a world-space normal isn't flipped on the back)
n = expr(unreal.MaterialExpressionVertexNormalWS)
trans = scalar_p("Trans", 0.55)

mel.connect_material_property(colour, "", unreal.MaterialProperty.MP_BASE_COLOR)
mel.connect_material_property(n, "", unreal.MaterialProperty.MP_NORMAL)
mel.connect_material_property(const(0.78), "", unreal.MaterialProperty.MP_ROUGHNESS)
mel.connect_material_property(const(0.22), "", unreal.MaterialProperty.MP_SPECULAR)
mel.connect_material_property(mul(mul(colour, trans), up), "", unreal.MaterialProperty.MP_SUBSURFACE_COLOR)
mel.connect_material_property(wpo, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
mel.connect_material_property(lerp(const(0.45), const(1.0), up), "", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
mel.recompile_material(mat)
eal.save_loaded_asset(mat)
unreal.log(f"[Wildreach] built {mat.get_name()} ({col[0]} expressions)")
