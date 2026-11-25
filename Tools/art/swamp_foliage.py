# The Swamp's leaves and bark on the Electric Dreams hornbeams (round island slice 5): the swamp's trees are the forest's
# scanned hornbeams standing in for bald cypress and mangrove (cooks/biome-swamp.md 2.2: cypress grey-green under its moss,
# mangrove deep glossy green), so their materials are children of the hornbeam's own with a swamp tint. Made in the
# hornbeam's (git-ignored) material folder, beside their parents: without the Electric Dreams kit there is neither.
#   UnrealEditor-Cmd.exe Wildreach.uproject -run=pythonscript -script="Tools/art/swamp_foliage.py" -unattended -nosplash
# Then Tools/art/electric_dreams_forest.py writes the swamp kinds into Data/forest_art.json with these.
import unreal

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
HBM = "/Game/Megascans/3D_Plants/EuropeanHornbeam/Materials/SimpleWind/"
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log("SWAMPFOLIAGE " + msg)


def params(mi):
    out = {}
    for p in mi.get_editor_property("vector_parameter_values"):
        v = p.get_editor_property("parameter_value")
        out[str(p.get_editor_property("parameter_info").get_editor_property("name"))] = (v.r, v.g, v.b)
    return out


def child(parent_name, name, tints):
    parent = EAL.load_asset(HBM + parent_name)
    if not parent:
        log("missing parent %s" % parent_name)
        return
    log("%s: %s" % (parent_name, params(parent)))
    path = HBM + name
    mi = EAL.load_asset(path) if EAL.does_asset_exist(path) else TOOLS.create_asset(name, HBM.rstrip("/"), unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, parent)
    have = params(parent)
    for key, rgb in tints.items():
        # (the parameter as the parent names it, whatever its case and spacing)
        match = [k for k in have if k.replace(" ", "").lower() == key.replace(" ", "").lower()]
        if not match:
            log("%s has no %s (has %s)" % (parent_name, key, ", ".join(have)))
            continue
        MEL.set_material_instance_vector_parameter_value(mi, match[0], unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    EAL.save_loaded_asset(mi, only_if_is_dirty=False)
    log("made %s: %s" % (name, params(mi)))


# Bald cypress: its feathery leaves a dull grey-olive (the moss over them), darker than the forest's oaks.
child("MI_EuropeanHornbeam_TwoSided_ColorVar_05", "MI_EuropeanHornbeam_TwoSided_Swamp", {"Albedo Tint": (0.15, 0.2, 0.13)})
# Mangrove: deep, glossy, a little blue.
child("MI_EuropeanHornbeam_TwoSided_ColorVar_05", "MI_EuropeanHornbeam_TwoSided_Mangrove", {"Albedo Tint": (0.1, 0.26, 0.2)})
# Their bark: the cypress grey and stringy, the mangrove red-brown.
child("MI_EuropeanHornbeam_Trunk_01", "MI_EuropeanHornbeam_Trunk_Swamp", {"Albedo Tint": (0.62, 0.6, 0.55)})
child("MI_EuropeanHornbeam_Trunk_01", "MI_EuropeanHornbeam_Trunk_Mangrove", {"Albedo Tint": (0.75, 0.5, 0.4)})

# The dead cypress: a hornbeam with its leaf cards hidden (a masked material with nothing kept) and its bark bleached
# silver-grey, so the scan's own branching stands bare. M_Hidden is plain (no textures, tracked in git); the bark child
# lives with its parent in the hornbeam's folder.
HIDDEN = "/Game/Terrain/M_Hidden"
if not EAL.does_asset_exist(HIDDEN):
    m = TOOLS.create_asset("M_Hidden", "/Game/Terrain", unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    m.set_editor_property("two_sided", True)
    zero = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -300, 0)
    zero.set_editor_property("r", 0.0)
    MEL.connect_material_property(zero, "", unreal.MaterialProperty.MP_OPACITY_MASK)
    for u in (unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES, unreal.MaterialUsage.MATUSAGE_NANITE):
        try:
            MEL.set_material_usage(m, u)
        except Exception:
            pass
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m)
    log("made M_Hidden")
child("MI_EuropeanHornbeam_Trunk_01", "MI_EuropeanHornbeam_Trunk_Dead", {"Albedo Tint": (0.95, 0.94, 0.9)})

# The swamp's sedge tussocks (its ground layer): the MW pack's grass clumps in an olive-tawny sedge, their material's
# colour correction (as Hearthmoot's lake reeds tint theirs at runtime), a child beside the pack's own material.
GRASS = "/Game/MWLandscapeAutoMaterial/Meshes/Plants/SM_MWAM_GrassA"
g = EAL.load_asset(GRASS)
if g:
    base = g.get_material(0)
    folder = base.get_path_name().rsplit("/", 1)[0]
    path = folder + "/MI_SwampSedge"
    mi = EAL.load_asset(path) if EAL.does_asset_exist(path) else TOOLS.create_asset("MI_SwampSedge", folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, base)
    MEL.set_material_instance_vector_parameter_value(mi, "MW_BaseColorCorrection", unreal.LinearColor(0.16, 0.15, 0.07, 1.0))
    EAL.save_loaded_asset(mi, only_if_is_dirty=False)
    log("made %s (parent %s)" % (path, base.get_path_name()))
else:
    log("no MW grass")
