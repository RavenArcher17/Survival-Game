"""The clothes' material: M_WR_Tailor and one MI_<fabric> for each of fabrics.py's stuffs, in Outfits/Tailor (run in
Unreal; the flattened pictures come from flatten_textures.py). What the points carry (tailor.py): vertex colour R how far
into the element's trim colour, G a glowing seam, B an Ascendant inlay, A how far a floating piece bobs; the second UV
set, how open the point is to the light and how worn it is. The runtime sets TrimColor, PathTint, PathGlow, InlayColor,
InlayNits and SeamPulse by name (WRHeroLook.cpp)."""
import unreal, sys, os, importlib
sys.path.insert(0, "C:/Dev/Wildreach/Tools/art/tailor")
import fabrics
importlib.reload(fabrics)
eal, mel, at = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary, unreal.AssetToolsHelpers.get_asset_tools()
OUT = "/Game/Wildreach/Characters/Hero/Outfits"; D = OUT + "/Tailor"; ART = "C:/Dev/WildreachArt/Tailor/tex/"
E = unreal


def texture(name, srgb, comp):
    """The tailor's own picture, brought in once (again when the file is newer)."""
    p = f"{D}/{name}"; f = ART + name + ".png"
    if not os.path.exists(f):
        return None
    t = unreal.AssetImportTask(); t.filename = f; t.destination_path = D; t.destination_name = name; t.automated = True; t.replace_existing = True; t.save = False
    at.import_asset_tasks([t]); a = eal.load_asset(p); a.set_editor_property("srgb", srgb); a.set_editor_property("compression_settings", comp); a.set_editor_property("lod_group", E.TextureGroup.TEXTUREGROUP_CHARACTER_NORMAL_MAP if not srgb else E.TextureGroup.TEXTUREGROUP_CHARACTER)
    if comp == E.TextureCompressionSettings.TC_NORMALMAP:
        a.set_editor_property("flip_green_channel", False)
    eal.save_loaded_asset(a); return a


def find(name):
    for d in (OUT + "/Armor/", OUT + "/Common/"):
        if eal.does_asset_exist(d + name):
            return eal.load_asset(d + name)


def master():
    p = D + "/M_WR_Tailor"
    m = eal.load_asset(p) if eal.does_asset_exist(p) else at.create_asset("M_WR_Tailor", D, E.Material, E.MaterialFactoryNew())
    mel.delete_all_material_expressions(m); m.set_editor_property("two_sided", True); m.set_editor_property("used_with_skeletal_mesh", True)
    n = [0]

    def ex(c, **k):
        x = mel.create_material_expression(m, c, -1800 + (n[0] % 9) * 200, -900 + (n[0] // 9) * 170); n[0] += 1
        for a, v in k.items():
            x.set_editor_property(a, v)
        return x

    def con(a, b, i="", o=""):
        assert mel.connect_material_expressions(a, o, b, i), (a.get_name(), o, b.get_name(), i)

    def S(name, v, g="Fabric"):
        return ex(E.MaterialExpressionScalarParameter, parameter_name=name, default_value=v, group=g)

    def V(name, v, g="Fabric"):
        return ex(E.MaterialExpressionVectorParameter, parameter_name=name, default_value=E.LinearColor(*v), group=g)

    def op(c, a, b, oa="", ob=""):
        x = ex(c); con(a, x, "A", oa)
        if isinstance(b, (int, float)):
            x.set_editor_property("const_b", float(b))
        else:
            con(b, x, "B", ob)
        return x
    Mul, Add, Sub = E.MaterialExpressionMultiply, E.MaterialExpressionAdd, E.MaterialExpressionSubtract

    def lerp(a, b, t, oa="", ob="", ot=""):
        x = ex(E.MaterialExpressionLinearInterpolate)
        for v, i, o in ((a, "A", oa), (b, "B", ob), (t, "Alpha", ot)):
            if isinstance(v, (int, float)):
                x.set_editor_property({"A": "const_a", "B": "const_b", "Alpha": "const_alpha"}[i], float(v))
            else:
                con(v, x, i, o)
        return x
    # (trim, glow, inlay and bob ride in UV sets 2 and 3: the lighter levels lose vertex colours)
    def part(i, r):
        a = ex(E.MaterialExpressionTextureCoordinate, coordinate_index=i); b = ex(E.MaterialExpressionComponentMask, r=r, g=not r, b=False, a=False); con(a, b); return b
    vR, vG, vB, vA = part(2, True), part(2, False), part(3, True), part(3, False); uv = ex(E.MaterialExpressionTextureCoordinate); u1 = ex(E.MaterialExpressionTextureCoordinate, coordinate_index=1)
    ao = ex(E.MaterialExpressionComponentMask, r=True, g=False, b=False, a=False); con(u1, ao); wear = ex(E.MaterialExpressionComponentMask, r=False, g=True, b=False, a=False); con(u1, wear)
    st = op(Mul, uv, S("Tile", 1.0)); bc = ex(E.MaterialExpressionTextureSampleParameter2D, parameter_name="BaseTex", texture=find("T_Linen_BC")); con(st, bc, "UVs")
    nt = ex(E.MaterialExpressionTextureSampleParameter2D, parameter_name="NormalTex", texture=find("T_Linen_N"), sampler_type=E.MaterialSamplerType.SAMPLERTYPE_NORMAL); con(st, nt, "UVs")
    # the slow stain: the same linen picture's green, read a hundred times larger and twice over
    mc = ex(E.MaterialExpressionTextureSampleParameter2D, parameter_name="StainTex", texture=eal.load_asset(D + "/T_Stain"), sampler_type=E.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE); con(op(Mul, uv, 0.21), mc, "UVs")
    stain = lerp(1.0, op(Mul, mc, 2.0, "R"), S("Stain", 0.35))
    ds = ex(E.MaterialExpressionDesaturation); con(bc, ds, "", "RGB"); con(S("Desaturate", 0.0), ds, "Fraction")
    col = op(Mul, op(Mul, ds, V("Tint", (1, 1, 1, 1))), stain)
    # trim: the element's colour, its weave kept
    lum = ex(E.MaterialExpressionDesaturation); con(bc, lum, "", "RGB"); lum1 = ex(E.MaterialExpressionComponentMask, r=True, g=False, b=False, a=False); con(lum, lum1)
    tr = op(Mul, op(Mul, V("TrimColor", (0.35, 0.06, 0.05, 1), "Set by the game"), lum1), op(Mul, S("TrimTexBoost", 2.2), stain))
    col = lerp(col, tr, op(Mul, vR, S("TrimAmount", 0.4)))
    # worn edges: paler cloth, bright metal
    w2 = op(Mul, wear, S("Wear", 0.5)); w2 = op(Mul, w2, op(Mul, mc, 2.0, "R")); col = lerp(col, op(Mul, col, V("WearTint", (1.7, 1.65, 1.6, 1))), w2)
    shade = lerp(S("Shade", 0.42), 1.0, ao); col = op(Mul, col, shade)
    # cloth fuzz: a little light at glancing angles
    fr = ex(E.MaterialExpressionFresnel, exponent=4.0, base_reflect_fraction=0.0); fz = op(Mul, op(Mul, fr, S("Fuzz", 0.0)), col); col = op(Add, col, fz)
    mel.connect_material_property(col, "", E.MaterialProperty.MP_BASE_COLOR)
    ro = ex(E.MaterialExpressionSaturate); con(op(Add, op(Add, S("Roughness", 0.8), op(Mul, op(Sub, op(Mul, mc, 1.0, "R"), S("Half", 0.5)), S("RoughVary", 0.0))), op(Add, op(Mul, op(Sub, 1.0, ao) if False else op(Mul, ao, -1.0), S("CreviceRough", 0.12)), op(Mul, w2, S("WearRough", 0.0)))), ro); mel.connect_material_property(ro, "", E.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(lerp(S("Metallic", 0.0), S("TrimMetallic", 0.0), vR), "", E.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(ao, "", E.MaterialProperty.MP_AMBIENT_OCCLUSION)
    fl = ex(E.MaterialExpressionConstant3Vector, constant=E.LinearColor(0, 0, 1)); mel.connect_material_property(lerp(fl, nt, S("NormalStrength", 1.0), ob="RGB"), "", E.MaterialProperty.MP_NORMAL)
    # light: seams of its own, the path's colour in them, Ascendant inlay
    t = ex(E.MaterialExpressionTime); sn = ex(E.MaterialExpressionSine, period=1.0); con(op(Mul, t, S("SeamPulseHz", 0.4, "Glow")), sn); beat = op(Add, 1.0 if False else op(Mul, sn, op(Mul, S("SeamPulse", 0.0, "Set by the game"), 0.35)), 1.0)
    g = op(Mul, op(Mul, op(Mul, V("SeamColor", (0.89, 0.33, 0.1, 1), "Glow"), S("SeamNits", 0.0, "Glow")), beat), vG)
    pg = op(Mul, op(Mul, V("PathTint", (0.56, 0.06, 0.12, 1), "Set by the game"), S("PathGlow", 0.0, "Set by the game")), vG)
    ig = op(Mul, op(Mul, V("InlayColor", (0.89, 0.33, 0.1, 1), "Set by the game"), S("InlayNits", 0.0, "Set by the game")), vB)
    bg = op(Mul, col, S("BodyGlow", 0.0, "Glow")); mel.connect_material_property(op(Add, op(Add, g, pg), op(Add, ig, bg)), "", E.MaterialProperty.MP_EMISSIVE_COLOR)
    # floating pieces bob
    t2 = ex(E.MaterialExpressionTime); s2 = ex(E.MaterialExpressionSine, period=1.0); con(op(Add, op(Mul, t2, S("BobHz", 0.5, "Bob")), op(Mul, vA, 3.0)), s2); up = ex(E.MaterialExpressionConstant3Vector, constant=E.LinearColor(0, 0, 1))
    bob = op(Mul, op(Mul, op(Mul, s2, S("BobCm", 1.2, "Bob")), vA), up)
    # what the legs wear under a long coat is drawn in toward its leg, as tailor.py's covered() does (Cover: the hem's
    # height, the waist's, how far out the leg's middle is, the crotch's; cm on the standing body), or a wide stance has
    # the thighs come through the cloth
    cu = ex(E.MaterialExpressionCustom, output_type=E.CustomMaterialOutputType.CMOT_FLOAT1, description="Covered", code="""
if (Cm <= 0) return 0;
float m = smoothstep(Cover.x, Cover.x + 8, P.z) * (1 - smoothstep(Cover.y - 6, Cover.y, P.z));
float2 r = P.xy - float2(sign(P.x) * Cover.z * (1 - smoothstep(Cover.w - 4, Cover.w + 6, P.z)), 0);
return -dot(N.xy, r / max(length(r), 0.001)) * m * Cm;""")
    q = []
    for i in ("P", "N", "Cover", "Cm"):
        c = E.CustomInput(); c.set_editor_property("input_name", i); q.append(c)
    cu.set_editor_property("inputs", q); cv = V("Cover", (0, 0, 0, 0), "Set by the game")
    con(ex(E.MaterialExpressionPreSkinnedPosition), cu, "P"); con(ex(E.MaterialExpressionPreSkinnedNormal), cu, "N"); con(cv, cu, "Cover", "RGBA"); con(S("CoverCm", 0.0, "Set by the game"), cu, "Cm")
    mel.connect_material_property(op(Add, bob, op(Mul, ex(E.MaterialExpressionVertexNormalWS), cu)), "", E.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    mel.recompile_material(m); eal.save_loaded_asset(m); return m


def main():
    only = [a[5:] for a in os.environ.get("WR_TAILOR_ARGS", "").split() if a.startswith("only=")]
    texture("T_Stain", False, E.TextureCompressionSettings.TC_GRAYSCALE)
    M = master() if not only or not eal.does_asset_exist(D + "/M_WR_Tailor") else eal.load_asset(D + "/M_WR_Tailor"); done = {}
    for k, f in fabrics.F.items():
        if only and not any(k.startswith(o) for o in only[0].split(",")):
            continue
        for sfx, srgb, comp in (("BC", True, E.TextureCompressionSettings.TC_DEFAULT), ("N", False, E.TextureCompressionSettings.TC_NORMALMAP)):
            t = f["tex"] + "_" + sfx
            if t not in done:
                own = t.startswith("T_Ta_") or os.path.exists(ART + "orig/" + t + ".png")
                done[t] = texture(t, srgb, comp) if own else find(t)
        p = f"{D}/MI_{k}"; mi = eal.load_asset(p) if eal.does_asset_exist(p) else at.create_asset("MI_" + k, D, E.MaterialInstanceConstant, E.MaterialInstanceConstantFactoryNew())
        mel.set_material_instance_parent(mi, M)
        for n, v in (("BaseTex", done[f["tex"] + "_BC"]), ("NormalTex", done[f["tex"] + "_N"])):
            mel.set_material_instance_texture_parameter_value(mi, n, v)
        sc = dict(Tile=10 / f["cm"], Roughness=f["rough"], Metallic=f["metal"], NormalStrength=f["norm"], Desaturate=f["desat"], TrimAmount=f["trim"]); sc.update(f.get("sc", {}))
        for n, v in sc.items():
            mel.set_material_instance_scalar_parameter_value(mi, n, float(v))
        vec = dict(Tint=f["tint"]); vec.update(f.get("vec", {}))
        for n, v in vec.items():
            mel.set_material_instance_vector_parameter_value(mi, n, E.LinearColor(*v, 1))
        mel.update_material_instance(mi); eal.save_loaded_asset(mi); unreal.log(f"[tailor] MI {k} {done[f['tex'] + '_BC'].get_path_name() if done[f['tex'] + '_BC'] else None}")


main()
