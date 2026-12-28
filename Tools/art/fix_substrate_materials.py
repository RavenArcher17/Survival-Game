"""Materials saved by a project with Substrate on, drawn by this one with it off. Safe to re-run.

Run: UnrealEditor-Cmd Wildreach.uproject -run=pythonscript -script="Tools/art/fix_substrate_materials.py" -unattended -nullrhi
     (-script="... --list" only names them)

The Electric Dreams forest kit (Megascans, MSPresets: README "the forest kit") comes from a Substrate project: its materials
feed only the root's Front Material, through a Substrate Legacy Conversion. With r.Substrate off Unreal reads the old pins
instead, and those are empty: every scanned tree, sapling, fern and stone drew pure black (base colour 0, 12-27: "the trees
look dead"). This joins what the conversion was fed to the old pins. Run it once after copying the kit in (check_setup.ps1
says so), then cook.
"""
import sys
import unreal

mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
MP = unreal.MaterialProperty
PINS = {
    "BaseColor": MP.MP_BASE_COLOR, "Metallic": MP.MP_METALLIC, "Specular": MP.MP_SPECULAR, "Roughness": MP.MP_ROUGHNESS,
    "Anisotropy": MP.MP_ANISOTROPY, "Emissive Color": MP.MP_EMISSIVE_COLOR, "EmissiveColor": MP.MP_EMISSIVE_COLOR, "Normal": MP.MP_NORMAL, "Tangent": MP.MP_TANGENT,
    "Subsurface Color": MP.MP_SUBSURFACE_COLOR, "SubSurfaceColor": MP.MP_SUBSURFACE_COLOR, "Opacity": MP.MP_OPACITY,
}
only_list = "--list" in sys.argv[1:]
reg = unreal.AssetRegistryHelpers.get_asset_registry()
flt = unreal.ARFilter(class_paths=[unreal.TopLevelAssetPath("/Script/Engine", "Material")], package_paths=["/Game"], recursive_paths=True)
seen = fixed = 0
for a in reg.get_assets(flt):
    m = a.get_asset()
    if not m:
        continue
    seen += 1
    front = mel.get_material_property_input_node(m, MP.MP_FRONT_MATERIAL)
    if not front:
        continue
    if mel.get_material_property_input_node(m, MP.MP_MATERIAL_ATTRIBUTES) or mel.get_material_property_input_node(m, MP.MP_BASE_COLOR) or mel.get_material_property_input_node(m, MP.MP_EMISSIVE_COLOR):
        continue
    names = [str(n) for n in mel.get_material_expression_input_names(front)]
    nodes = list(mel.get_inputs_for_material_expression(m, front))
    fed = {n: i for n, i in zip(names, nodes) if i}
    short = lambda e: e.get_name().replace("MaterialExpression", "")
    unreal.log(f"SUBSTRATE {m.get_path_name()}: {short(front)} " + "; ".join(n + " < " + short(i) for n, i in fed.items()))
    if only_list:
        continue
    done = False
    whole = fed.get("BaseColor")
    if isinstance(whole, unreal.MaterialExpressionBreakMaterialAttributes):
        # everything out of one set of material attributes: the set itself goes to the root
        src = mel.get_inputs_for_material_expression(m, whole)
        src = [s for s in src if s]
        if src:
            m.set_editor_property("use_material_attributes", True)
            out = ""
            try:
                out = mel.get_input_node_output_name_for_material_expression(whole, src[0])
            except Exception:
                pass
            done = mel.connect_material_property(src[0], out, MP.MP_MATERIAL_ATTRIBUTES)
    else:
        for n, i in fed.items():
            if n not in PINS:
                continue
            try:
                out = mel.get_input_node_output_name_for_material_expression(front, i)
            except Exception:
                out = ""
            ok = mel.connect_material_property(i, out, PINS[n])
            done = done or ok
            unreal.log(f"   {n} <- {i.get_name()}:{out!r} {'ok' if ok else 'NOT CONNECTED'}")
        # (the shading model's own pin isn't open to Python: the one it named becomes the material's)
        model = fed.get("Single Shading Model")
        if isinstance(model, unreal.MaterialExpressionShadingModel):
            m.set_editor_property("shading_model", model.get_editor_property("shading_model"))
    if not done:
        unreal.log_warning(f"SUBSTRATE couldn't fix {m.get_path_name()}")
        continue
    mel.recompile_material(m)
    eal.save_loaded_asset(m, False)
    fixed += 1
unreal.log(f"SUBSTRATE looked at {seen} materials, fixed {fixed}")
if not only_list:   # (what Tools/check_setup.ps1 looks for)
    with open(unreal.Paths.project_saved_dir() + "substrate_fixed.txt", "w") as f:
        f.write("%d materials looked at, %d repaired\n" % (seen, fixed))
