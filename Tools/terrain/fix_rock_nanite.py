# Give existing materials the Nanite usage flag without rebuilding every terrain material: a material drawn on a Nanite
# mesh without it renders in the default material in a cooked game (the editor sets it on the fly, logging "missing usage
# flag Nanite"). build_terrain_materials.py sets it too. M_Rock (the cave boulders) by default; WR_NANITE_MATS="a,b" for
# others (12-09: /Game/Terrain/M_IceBlock, the seracs and ice blocks).
#   UnrealEditor-Cmd.exe Wildreach.uproject -run=pythonscript -script=Tools/terrain/fix_rock_nanite.py
import os
import unreal

mel = unreal.MaterialEditingLibrary
for path in [p.strip() for p in os.environ.get("WR_NANITE_MATS", "/Game/Terrain/M_Rock").split(",") if p.strip()]:
    mat = unreal.load_asset(path)
    if mat is None:
        raise RuntimeError(f"{path} not found")
    mel.set_material_usage(mat, unreal.MaterialUsage.MATUSAGE_NANITE)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)
    unreal.log(f"FIXROCK {path} used_with_nanite={mat.get_editor_property('used_with_nanite')}")
