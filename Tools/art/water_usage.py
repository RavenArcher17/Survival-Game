# The water pack's materials the game draws on instanced planes (the Swamp's water and duckweed, WRSwampWorld: one
# instanced plane per 8 m cell) need the instanced-static-mesh usage; without it a game run draws the engine's grey
# checker in their place (the round island look pass found the Swamp's water a checkerboard). The pack is git-ignored,
# so this is run once on each PC that has it:
#   UnrealEditor-Cmd.exe Wildreach.uproject -run=pythonscript -script="Tools/art/water_usage.py" -unattended -nosplash
import unreal

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
for path in ["/Game/WaterMaterials/Materials/M_Lake", "/Game/WaterMaterials/Materials/M_Lake_Cheaper", "/Game/WaterMaterials/Materials/M_PondScum",
             "/Game/WaterMaterials/Materials/M_PondScum_Cheaper", "/Game/WaterMaterials/Materials/M_Water_Opaque"]:
    m = EAL.load_asset(path)
    if not m or not isinstance(m, unreal.Material):
        unreal.log("WATERUSAGE missing " + path)
        continue
    changed = MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m, only_if_is_dirty=False)
    unreal.log("WATERUSAGE %s: instanced usage set (%s)" % (path, changed))
