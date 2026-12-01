"""Vharra's grown skin: the Mountain Dragon's own body scales as a seamless tile, and the material her trunk, hood plates,
nape, sacs and disc wear so they match the drake front (her body's M_CreatureTint colour sum, tiled instead of mapped
through the pack's atlas). Safe to re-run.
Run: UnrealEditor-Cmd Wildreach.uproject -run=pythonscript -script="Tools/art/vharra_skin.py"

  Art/Creatures/Vharra/T_VharraSkin(.png, _N.png)   the tile (Tools/art/skin_quilt.py, Blender, from the pack's albedo and
                                                    normal): 1024 px = 342 game cm on her (the drake's 320 px per asset m
                                                    at her rig scale 1.07), so her grown scales are the drake's size.
  /Game/Creatures/Vharra/T_VharraSkin, T_VharraSkin_N
  /Game/Creatures/M_CreatureSkinTile   master for runtime meshes (WRSwampVharra.cpp):
      skin   = lerp(tex, lum, Desaturation) * lerp(Tint, TintLight, sat((lum - LightFrom) * TwoTone)) * Brightness
               (exactly M_CreatureTint's, the same parameters as her body's material)
      paint  = vertex colour RGB (linear) * lerp(1, lum * DetailScale, vertex alpha)   (alpha: how much of the scale
               pattern shows through the paint; DetailScale = 1 / the tile's mean brightness)
      UV0    = the tile; UV1.x = paint amount (0 her skin, 1 the paint), UV1.y = wet (normal flattened, roughness to
               WetRoughness: the mouth's lining, the sucker's face)
      glow   = paint * GlowStrength (her sacs' own instances: brighter as they fill)
"""
import os
import unreal

mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
MASTER = "/Game/Creatures/M_CreatureSkinTile"
FOLDER = "/Game/Creatures/Vharra"
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
SRC = os.path.join(ROOT, "Art", "Creatures", "Vharra")


def import_tex(name, normal):
    task = unreal.AssetImportTask()
    task.filename = os.path.join(SRC, name + ".png")
    task.destination_path = FOLDER
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = True
    tools.import_asset_tasks([task])
    path = f"{FOLDER}/{name}"
    t = unreal.load_asset(path)
    if normal:
        t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        t.set_editor_property("srgb", False)
        t.set_editor_property("flip_green_channel", False)  # the pack's own normal, as its body reads it
        group = getattr(unreal.TextureGroup, "TEXTUREGROUP_WORLD_NORMAL_MAP", None)
        if group is not None:
            t.set_editor_property("lod_group", group)
    else:
        t.set_editor_property("srgb", True)
    eal.save_loaded_asset(t)
    unreal.log(f"[Wildreach] imported {path}")
    return t


alb = import_tex("T_VharraSkin", False)
nrm = import_tex("T_VharraSkin_N", True)

if eal.does_asset_exist(MASTER):
    mat = unreal.load_asset(MASTER)
    mel.delete_all_material_expressions(mat)
else:
    folder, name = MASTER.rsplit("/", 1)
    mat = tools.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
n = [0]


def expr(cls, **props):
    n[0] += 1
    e = mel.create_material_expression(mat, cls, -1400 + (n[0] % 7) * 200, (n[0] // 7) * 160)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


def link(a, b, pin="", out=""):
    mel.connect_material_expressions(a, out, b, pin)


def scalar(name, v):
    return expr(unreal.MaterialExpressionScalarParameter, parameter_name=name, default_value=v)


def vector(name, rgb):
    return expr(unreal.MaterialExpressionVectorParameter, parameter_name=name, default_value=unreal.LinearColor(*rgb, 1.0))


def op(cls, a, b):
    e = expr(cls)
    link(a, e, "A")
    link(b, e, "B")
    return e


def lerp(a, b, alpha):
    e = expr(unreal.MaterialExpressionLinearInterpolate)
    link(a, e, "A")
    link(b, e, "B")
    link(alpha, e, "Alpha")
    return e


def mask(src, chan, out=""):
    e = expr(unreal.MaterialExpressionComponentMask, r=chan == "r", g=chan == "g", b=chan == "b", a=chan == "a")
    link(src, e, "", out)
    return e


base_t = expr(unreal.MaterialExpressionTextureSampleParameter2D, parameter_name="BaseColorTex", texture=alb,
              sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
norm_t = expr(unreal.MaterialExpressionTextureSampleParameter2D, parameter_name="NormalTex", texture=nrm,
              sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
# Her body's colour sum (M_CreatureTint, Tools/art/creature_tints.py), node for node.
lum = op(unreal.MaterialExpressionDotProduct, base_t, expr(unreal.MaterialExpressionConstant3Vector, constant=unreal.LinearColor(0.3, 0.59, 0.11, 1)))
desat = lerp(base_t, lum, scalar("Desaturation", 1.0))
tone = op(unreal.MaterialExpressionSubtract, lum, scalar("LightFrom", 0.0))
tone_k = op(unreal.MaterialExpressionMultiply, tone, scalar("TwoTone", 0.0))
tone_s = expr(unreal.MaterialExpressionSaturate)
link(tone_k, tone_s)
mix = lerp(vector("Tint", (1, 1, 1)), vector("TintLight", (1, 1, 1)), tone_s)
skin = op(unreal.MaterialExpressionMultiply, op(unreal.MaterialExpressionMultiply, desat, mix), scalar("Brightness", 1.0))
# Paint from the vertex colour, the scales showing through it as much as its alpha says.
vc = expr(unreal.MaterialExpressionVertexColor)
vc_a = mask(vc, "r", "A")   # (a Vertex Color node's main output is RGB only: alpha from its own A output)
detail = lerp(expr(unreal.MaterialExpressionConstant, r=1.0), op(unreal.MaterialExpressionMultiply, lum, scalar("DetailScale", 2.96)), vc_a)
painted = op(unreal.MaterialExpressionMultiply, vc, detail)
uv1 = expr(unreal.MaterialExpressionTextureCoordinate, coordinate_index=1)
paint = mask(uv1, "r")
wet = mask(uv1, "g")
base = lerp(skin, painted, paint)
flat = expr(unreal.MaterialExpressionConstant3Vector, constant=unreal.LinearColor(0, 0, 1, 1))
normal = lerp(norm_t, flat, wet)
rough = lerp(scalar("Roughness", 0.45), scalar("WetRoughness", 0.22), wet)
mel.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
mel.connect_material_property(normal, "", unreal.MaterialProperty.MP_NORMAL)
mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
# The paint glows by GlowStrength (a blood sac filling as she drains; 0 on everything else).
glow = op(unreal.MaterialExpressionMultiply, op(unreal.MaterialExpressionMultiply, painted, paint), scalar("GlowStrength", 0.0))
mel.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
mel.recompile_material(mat)
eal.save_loaded_asset(mat)
unreal.log(f"[Wildreach] built {MASTER} ({n[0]} expressions)")
