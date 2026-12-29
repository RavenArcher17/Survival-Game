"""M_TreeKit, M_TreeKitLeaf, M_TreeKitGlow: the materials of the Ancient forest's code-built trees
(Source/Wildreach/WRTreeKit.cpp). Run once (headless, all six packs present):
    UnrealEditor-Cmd Wildreach.uproject -run=pythonscript -script="Tools/art/make_tree_kit_material.py"
Safe to re-run. Only engine content is used, so a fresh clone builds them.

The tree meshes carry their surface in vertex colour: RGB the colour, stored sRGB-encoded (the static-mesh build
encodes it, which keeps dark bark from banding), A the roughness (0..1, linear). Every material decodes RGB with
pow 2.2. They are drawn instanced (HISM dressing, thousands of trees), so each is flagged for instanced static meshes:
a cooked build only has the shaders for the usages saved here.
  M_TreeKit      bark, roots, logs, fungus: grain stretched along U (the meshes lay U up a trunk / along a root, in
                 1.5 m units), so furrows run with the wood; a finer grit so smooth beech doesn't read as plastic.
  M_TreeKitLeaf  leaf sprays and fronds: a slow world-space mottle so neighbouring clusters differ, lower specular.
                 One-sided: the meshes build both faces of every leaf card.
  M_TreeKitGlow  the strips a caller lights: the heart-trees' amber sap in the bark cracks, foxfire streaks, the
                 Eldest's base cracks. Emissive = colour x Tint x Glow (scalar, default 2); MIDs set Glow for night
                 and the Bloom (WRTreeKit::GlowMaterial).
"""
import os
import unreal

mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
NOISE = "/Engine/EngineMaterials/Good64x64TilingNoiseHighFreq"
mat = None
col = [0]


def expr(cls, **props):
    col[0] += 1
    e = mel.create_material_expression(mat, cls, -1600 + (col[0] % 8) * 220, (col[0] // 8) * 170)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


def link(a, b, pin="", out=""):
    # A pin name that doesn't exist fails silently and leaves the input empty (the material then fails to compile in
    # the cook and the game draws the default material). UE 5.8 names a single input "" (Clamp, OneMinus...), so
    # "Input" falls back to it; anything else that won't connect stops the script.
    if mel.connect_material_expressions(a, out, b, pin):
        return
    if pin == "Input" and mel.connect_material_expressions(a, out, b, ""):
        return
    raise RuntimeError(f"couldn't connect {a.get_name()}:{out!r} -> {b.get_name()}:{pin!r}")


def op(cls, a, b=None, **consts):
    e = expr(cls, **consts)
    if a is not None:
        link(a, e, "A")
    if b is not None:
        link(b, e, "B")
    return e


def mul(a, b=None, k=None):
    return op(unreal.MaterialExpressionMultiply, a, b) if k is None else op(unreal.MaterialExpressionMultiply, a, const_b=k)


def add(a, b=None, k=None):
    return op(unreal.MaterialExpressionAdd, a, b) if k is None else op(unreal.MaterialExpressionAdd, a, const_b=k)


def mask(src, *chans):
    # A Vertex Color node's main output is RGB only (UE 5.8): its alpha comes from its own "A" output.
    if isinstance(src, unreal.MaterialExpressionVertexColor) and "a" in chans:
        if len(chans) != 1:
            raise RuntimeError("vertex colour alpha goes alone (its main output has no alpha)")
        e = expr(unreal.MaterialExpressionComponentMask, r=True, g=False, b=False, a=False)
        link(src, e, "", "A")
        return e
    e = expr(unreal.MaterialExpressionComponentMask, r="r" in chans, g="g" in chans, b="b" in chans, a="a" in chans)
    link(src, e)
    return e


def const(v):
    return expr(unreal.MaterialExpressionConstant, r=v)


def lerp(a, b, alpha):
    e = expr(unreal.MaterialExpressionLinearInterpolate)
    link(a, e, "A")
    link(b, e, "B")
    link(alpha, e, "Alpha")
    return e


def clamp(x, lo, hi):
    e = expr(unreal.MaterialExpressionClamp, min_default=lo, max_default=hi)
    link(x, e, "Input")
    return e


def noise(uv):
    tex = unreal.load_asset(NOISE)
    cs = tex.get_editor_property("compression_settings")
    srgb = tex.get_editor_property("srgb")
    if cs in (unreal.TextureCompressionSettings.TC_GRAYSCALE, unreal.TextureCompressionSettings.TC_ALPHA):
        st = unreal.MaterialSamplerType.SAMPLERTYPE_GRAYSCALE if srgb else unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE
    elif cs == unreal.TextureCompressionSettings.TC_MASKS:
        st = unreal.MaterialSamplerType.SAMPLERTYPE_MASKS
    else:
        st = unreal.MaterialSamplerType.SAMPLERTYPE_COLOR if srgb else unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    e = expr(unreal.MaterialExpressionTextureSample, texture=tex, sampler_type=st,
             sampler_source=unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    link(uv, e, "UVs")
    return mask(e, "r")


def begin(path):
    global mat
    if eal.does_asset_exist(path):
        mat = unreal.load_asset(path)
        mel.delete_all_material_expressions(mat)
    else:
        folder, name = path.rsplit("/", 1)
        mat = asset_tools.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    u = unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES
    mel.set_base_material_usage(mat, u) if hasattr(mel, "set_base_material_usage") else mel.set_material_usage(mat, u)
    mat.set_editor_property("two_sided", False)
    col[0] = 0


def sampler_for(t):
    cs = t.get_editor_property("compression_settings")
    srgb = t.get_editor_property("srgb")
    if cs == unreal.TextureCompressionSettings.TC_NORMALMAP:
        return unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
    if cs == unreal.TextureCompressionSettings.TC_MASKS:
        return unreal.MaterialSamplerType.SAMPLERTYPE_MASKS
    if cs in (unreal.TextureCompressionSettings.TC_GRAYSCALE, unreal.TextureCompressionSettings.TC_ALPHA):
        return unreal.MaterialSamplerType.SAMPLERTYPE_GRAYSCALE if srgb else unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE
    return unreal.MaterialSamplerType.SAMPLERTYPE_COLOR if srgb else unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR


def tex_param(name, default_path, uv, like=None):
    """A texture a MID sets at run time (a pack's, on a machine that has it); the default, engine content, fixes the
    sampler type, which must match the texture set later (like: that texture, when this machine has it)."""
    d = unreal.load_asset(default_path)
    st = sampler_for(d)
    if like is not None and sampler_for(like) != st:
        raise RuntimeError(f"{name}: default {default_path} samples as {st}, the pack's texture as {sampler_for(like)}")
    e = expr(unreal.MaterialExpressionTextureSampleParameter2D, parameter_name=name, texture=d, sampler_type=st,
             sampler_source=unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    link(uv, e, "UVs")
    return e


def scalar_p(name, v):
    return expr(unreal.MaterialExpressionScalarParameter, parameter_name=name, default_value=v)


def finish(base, rough, emissive=None, specular=None, normal=None):
    if normal is not None:
        mel.connect_material_property(normal, "", unreal.MaterialProperty.MP_NORMAL)
    mel.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    if emissive is not None:
        mel.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    if specular is not None:
        mel.connect_material_property(specular, "", unreal.MaterialProperty.MP_SPECULAR)
    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    unreal.log(f"[Wildreach] built {mat.get_name()} ({col[0]} expressions)")


def vertex_surface():
    """(linear rgb, roughness) from the vertex colour: RGB decoded from sRGB."""
    vc = expr(unreal.MaterialExpressionVertexColor)
    rgb = expr(unreal.MaterialExpressionPower, const_exponent=2.2)  # pins: Base, Exponent (not A/B)
    link(mask(vc, "r", "g", "b"), rgb, "Base")
    return rgb, mask(vc, "a")


GEN = "/Game/Art/Gen/"


def import_giant_bark(folder):
    """giant_bark.py's pictures: the colour (shades the tree's own) and the height. Never streamed: the runtime-built kit
    meshes give the streamer no measure of how close they are, and it kept the smallest mips."""
    for name, asset, srgb in (("giant_bark_d", "T_GiantBark_D", True), ("giant_bark_h", "T_GiantBark_H", False)):
        t = unreal.AssetImportTask()
        t.set_editor_property("filename", os.path.join(folder, name + ".png"))
        t.set_editor_property("destination_path", GEN[:-1])
        t.set_editor_property("destination_name", asset)
        t.set_editor_property("automated", True)
        t.set_editor_property("replace_existing", True)
        t.set_editor_property("save", False)
        asset_tools.import_asset_tasks([t])
        x = unreal.load_asset(GEN + asset)
        x.set_editor_property("srgb", srgb)
        x.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT if srgb else unreal.TextureCompressionSettings.TC_GRAYSCALE)
        x.set_editor_property("never_stream", True)
        eal.save_loaded_asset(x)


if os.environ.get("WR_GIANTBARK"):
    import_giant_bark(os.environ["WR_GIANTBARK"])


def cross(a, b):
    e = expr(unreal.MaterialExpressionCrossProduct)
    link(a, e, "A")
    link(b, e, "B")
    return e


def dot(a, b):
    return op(unreal.MaterialExpressionDotProduct, a, b)


def one(cls, a):
    e = expr(cls)
    mel.connect_material_expressions(a, "", e, "")
    return e


# ---------------------------------------------------------------- bark
begin("/Game/Wildreach/Materials/M_TreeKit")
rgb, rough = vertex_surface()
uv = expr(unreal.MaterialExpressionTextureCoordinate, coordinate_index=0)
u, v = mask(uv, "r"), mask(uv, "g")
grain_uv = expr(unreal.MaterialExpressionAppendVector)
link(mul(u, k=0.4), grain_uv, "A")
link(mul(v, k=3.0), grain_uv, "B")
grain = noise(grain_uv)
grit = noise(mul(uv, k=5.0))
shade = add(lerp(const(0.72), const(1.14), grain), mul(add(grit, k=-0.5), k=0.14))
old_base = mul(rgb, shade)
old_rough = clamp(add(rough, mul(add(grain, k=-0.5), k=-0.12)), 0.1, 1.0)
# (11-26) A real bark (WRTreeKit SetScanBark, the round island; Scan 0 everywhere else, the look above unchanged): its
# brightness carves the vertex colour (moss bands, cracks, heartwood keep their colours). Sampled (V, U) x BarkRepeats so
# the grain runs up the wood (U along it, V round it, both in 1.5 m units; the meshes lay a whole number of repeats round
# each part). (12-28: our own long furrowed ridges, giant_bark.py: it was the hornbeam scan's, a smooth bark, and every
# giant stood there like a length of pipe.) Smooth-barked kinds (roughness under 0.7: beech) keep most of their skin.
alb = unreal.load_asset(GEN + "T_GiantBark_D")
hgt = unreal.load_asset(GEN + "T_GiantBark_H")
scan = scalar_p("Scan", 0.0)
buv = expr(unreal.MaterialExpressionAppendVector)
link(v, buv, "A")
link(u, buv, "B")
buv = mul(buv, scalar_p("BarkRepeats", 1.0))
coarse = clamp(mul(add(rough, k=-0.62), k=5.0), 0.15, 1.0)
rel = op(unreal.MaterialExpressionDivide, mask(tex_param("BarkColor", GEN + "T_GiantBark_D", buv, alb), "g"), scalar_p("BarkMeanLum", 0.30))
scan_shade = clamp(lerp(const(1.0), clamp(rel, 0.0, 3.0), mul(coarse, scalar_p("BarkDetail", 1.0))), 0.12, 2.0)
tint = expr(unreal.MaterialExpressionVectorParameter, parameter_name="Tint", default_value=unreal.LinearColor(1, 1, 1, 1))
# (a slow change over the whole tree, so the repeats don't line up)
wpos = expr(unreal.MaterialExpressionWorldPosition)
slow = lerp(const(0.86), const(1.16), noise(mul(add(mask(wpos, "r", "g"), mul(mask(wpos, "g", "b"), k=0.63)), k=1.0 / 1700.0)))
base = mul(lerp(old_base, mul(mul(old_base, scan_shade), slow), scan), mask(tint, "r", "g", "b"))


def height(uv):
    e = expr(unreal.MaterialExpressionTextureSample, texture=hgt, sampler_type=sampler_for(hgt), sampler_source=unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    link(uv, e, "UVs")
    return mask(e, "r")


# The relief, from the height itself in world space (the kit meshes' tangents don't carry a normal map: every trunk lit
# near-black under one): how the height and the place change from this pixel to the next (Mikkelsen's surface gradient).
mat.set_editor_property("tangent_space_normal", False)
DX, DY = unreal.MaterialExpressionDDX, unreal.MaterialExpressionDDY
nws = expr(unreal.MaterialExpressionVertexNormalWS)
dpx, dpy = one(DX, wpos), one(DY, wpos)
h0 = height(buv)
depth = mul(mul(coarse, scan), scalar_p("BarkDepth", 4.0))
hx = mul(op(unreal.MaterialExpressionSubtract, height(add(buv, one(DX, buv))), h0), depth)
hy = mul(op(unreal.MaterialExpressionSubtract, height(add(buv, one(DY, buv))), h0), depth)
r1, r2 = cross(dpy, nws), cross(nws, dpx)
det = dot(dpx, r1)
grad = mul(add(mul(r1, hx), mul(r2, hy)), one(unreal.MaterialExpressionSign, det))
bent = one(unreal.MaterialExpressionNormalize, op(unreal.MaterialExpressionSubtract, mul(nws, one(unreal.MaterialExpressionAbs, det)), grad))
normal = lerp(nws, bent, scan)
finish(base, lerp(old_rough, clamp(add(rough, mul(h0, k=-0.06)), 0.3, 1.0), scan), specular=lerp(const(0.35), mul(clamp(mul(h0, k=1.6), 0.1, 1.0), k=0.3), scan), normal=normal)

# ---------------------------------------------------------------- leaves
begin("/Game/Wildreach/Materials/M_TreeKitLeaf")
rgb, rough = vertex_surface()
wp = expr(unreal.MaterialExpressionWorldPosition)
mottle = noise(mul(mask(wp, "r", "g"), k=1.0 / 900.0))
fine = noise(mul(mask(wp, "r", "b"), k=1.0 / 120.0))
shade = add(lerp(const(0.82), const(1.12), mottle), mul(add(fine, k=-0.5), k=0.1))
finish(mul(rgb, shade), clamp(rough, 0.2, 1.0), specular=const(0.3))

# ---------------------------------------------------------------- glow strips
begin("/Game/Wildreach/Materials/M_TreeKitGlow")
rgb, rough = vertex_surface()
tint = expr(unreal.MaterialExpressionVectorParameter, parameter_name="Tint", default_value=unreal.LinearColor(1, 1, 1, 1))
glow = expr(unreal.MaterialExpressionScalarParameter, parameter_name="Glow", default_value=2.0)
finish(mul(rgb, k=0.4), clamp(rough, 0.2, 1.0), emissive=mul(mul(rgb, mask(tint, "r", "g", "b")), glow))

# ---------------------------------------------------------------- leaves, seen from far off only
# The forest giants' crowns on the round island (WRWorldDressing): near you they are scanned hornbeam crowns (the
# kit's leaf cards read as low-poly paper there); this draws the kit's own crown from FadeStart cm on, faded in over
# FadeLength cm by a dither, so the skyline stays. Masked. The cards wear T_LeafMass (paint_leafmass.py): boughs of
# leaves laid on in the world (LeafTile cm a tile, along the card and up), the card's edge eaten into leaves by a cut that
# climbs toward it. (12-28: as plain polygons in one flat green, the skyline's giants looked cut from paper.)
begin("/Game/Wildreach/Materials/M_TreeKitLeafFar")
mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
rgb, rough = vertex_surface()
wp = expr(unreal.MaterialExpressionWorldPosition)
mottle = noise(mul(mask(wp, "r", "g"), k=1.0 / 900.0))
fine = noise(mul(mask(wp, "r", "b"), k=1.0 / 120.0))
shade = add(lerp(const(0.82), const(1.12), mottle), mul(add(fine, k=-0.5), k=0.1))
cam = expr(unreal.MaterialExpressionCameraPositionWS)
dist = expr(unreal.MaterialExpressionDistance)
link(wp, dist, "A")
link(cam, dist, "B")
start = expr(unreal.MaterialExpressionScalarParameter, parameter_name="FadeStart", default_value=16000.0)
length = expr(unreal.MaterialExpressionScalarParameter, parameter_name="FadeLength", default_value=5000.0)
fade = clamp(op(unreal.MaterialExpressionDivide, op(unreal.MaterialExpressionSubtract, dist, start), length), 0.0, 1.0)
# The fade dithered by hand: a pixel shows where the fade passes the noise at that screen pixel (64 px tiles), clip at
# 0.5. (DitherTemporalAA, fed the fade, let about one card in six through at fade 0: the giants' low-poly leaves stood
# all through their scanned crowns near you, near-black.)
mat.set_editor_property("opacity_mask_clip_value", 0.5)
spos = expr(unreal.MaterialExpressionScreenPosition)
pix = expr(unreal.MaterialExpressionMultiply, const_b=1.0 / 64.0)
link(spos, pix, "A", "PixelPosition")
dn = noise(pix)
dither = clamp(add(mul(op(unreal.MaterialExpressionSubtract, fade, dn), k=1000.0), k=0.5), 0.0, 1.0)
tile = expr(unreal.MaterialExpressionScalarParameter, parameter_name="LeafTile", default_value=1500.0)
along = op(unreal.MaterialExpressionDotProduct, wp, expr(unreal.MaterialExpressionVertexTangentWS))
luv = expr(unreal.MaterialExpressionAppendVector)
link(op(unreal.MaterialExpressionDivide, along, tile), luv, "A")
link(mul(op(unreal.MaterialExpressionDivide, mask(wp, "b"), tile), k=-1.0), luv, "B")
leaf = expr(unreal.MaterialExpressionTextureSample, texture=unreal.load_asset("/Game/Wildreach/Materials/T_LeafMass"),
            sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
link(luv, leaf, "UVs")
card = expr(unreal.MaterialExpressionTextureCoordinate)
out_r = expr(unreal.MaterialExpressionDistance)
link(card, out_r, "A")
link(expr(unreal.MaterialExpressionConstant2Vector, r=0.5, g=0.5), out_r, "B")
edge = clamp(mul(add(out_r, k=-0.12), k=1.0 / 0.33), 0.0, 1.0)   # (0.5 is a lobe's tip)
cut = lerp(scalar_p("LeafCut", 0.2), scalar_p("LeafCutEdge", 0.72), mul(edge, edge))
leafy = clamp(add(mul(op(unreal.MaterialExpressionSubtract, mask(leaf, "r"), cut), k=6.0), k=0.5), 0.0, 1.0)
dither = mul(dither, leafy)
shade = mul(shade, mul(lerp(const(0.4), const(1.75), mask(leaf, "g")), lerp(const(0.86), const(1.14), mask(leaf, "b"))))
# No shadow from these cards: in the shadow pass the camera is the light's, far off, so the fade let the whole kit crown
# cast its shadow while hidden, and every scanned crown inside it stood in that shadow (navy, lit by the sky alone).
# The scanned crowns near you cast the giants' shadows.
# (the editor's Shadow Pass Switch: MaterialExpressionShadowReplace)
shadow_sw = expr(unreal.MaterialExpressionShadowReplace)
link(dither, shadow_sw, "Default")
link(const(0.0), shadow_sw, "Shadow")
mel.connect_material_property(shadow_sw, "", unreal.MaterialProperty.MP_OPACITY_MASK)
# (Tint: the kit crown toned to the scanned crowns that stand in for it near you; its own greens read brighter)
far_tint = expr(unreal.MaterialExpressionVectorParameter, parameter_name="Tint", default_value=unreal.LinearColor(1, 1, 1, 1))
finish(mul(mul(rgb, shade), mask(far_tint, "r", "g", "b")), clamp(rough, 0.2, 1.0), specular=const(0.3))
