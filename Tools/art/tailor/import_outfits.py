"""Put the tailored pieces (<work>/out/*.wrt, tailor.py) into the game: SKM_<Set>_<M|F>_<Slot> in Outfits/<Set>, three
lighter levels each, and the masks that hide the skin under them. Run in Unreal; WR_TAILOR_ARGS=sets=wraps,hidewear for some."""
import unreal, os, glob, re
eal = unreal.EditorAssetLibrary; at = unreal.AssetToolsHelpers.get_asset_tools(); sub = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
OUT = "/Game/Wildreach/Characters/Hero/Outfits"; SRC = "C:/Dev/WildreachArt/Tailor/out/"
args = dict(a.split("=", 1) for a in os.environ.get("WR_TAILOR_ARGS", "").split() if "=" in a); only = args.get("sets", "").split(",") if args.get("sets") else None
for f in sorted(glob.glob(SRC + "*.wrt")):
    m = re.match(r"(.+)_([MF])_(Head|Chest|Hands|Legs)\.wrt", os.path.basename(f)); st, sx, slot = m.groups()
    if only and st not in only or sx not in args.get("sexes", "MF"):
        continue
    name = f"SKM_{st.capitalize()}_{sx}_{slot}"; d = f"{OUT}/{st.capitalize()}"; p = f"{d}/{name}"; body = eal.load_asset(f"/Game/Wildreach/Characters/Hero/Unpacked/BP_Hero_{sx}1/Body/SKM_MH_Hero_{sx}1_BodyMesh")
    if not eal.does_asset_exist(p):
        seed = f"{OUT}/Wraps/SKM_Wraps_{sx}_Chest"   # (any piece on the hero's skeleton)
        if not eal.duplicate_asset(seed, p):
            unreal.log_error(f"[tailor] no copy {p}"); continue
    a = eal.load_asset(p); bad = unreal.WRTailorTools.build_piece(a, f, body)
    if bad:
        unreal.log_error(f"[tailor] {name}: {bad}"); continue
    ok = sub.regenerate_lod(a, 4, True, False); infos = []
    for i, (pct, size) in enumerate(((1.0, 1.0), (0.5, 0.45), (0.22, 0.2), (0.08, 0.09))):
        s = sub.get_lod_build_settings(a, i) if False else None
    k = sub.get_lod_count(a); ok = eal.save_loaded_asset(a); ok or unreal.log_error(f"[tailor] {name}: not saved (is a game or test holding the file?)"); unreal.log(f"[tailor] PIECE {name} levels {k} {[sub.get_num_verts(a, i) for i in range(k)]} mats {[str(x.material_slot_name) for x in a.materials]}")
    h = f[:-4] + "_hide.png"
    if slot != "Head" and os.path.exists(h):
        n = f"T_Hide_{st.capitalize()}_{sx}_{slot}"; t = unreal.AssetImportTask(); t.filename = h; t.destination_path = OUT + "/Masks"; t.destination_name = n; t.automated = True; t.replace_existing = True; t.save = False; at.import_asset_tasks([t]); x = eal.load_asset(f"{OUT}/Masks/{n}")
        ref = eal.load_asset(OUT + "/Masks/T_Hide_Ironmail_M_Chest")
        for q in ("srgb", "compression_settings", "mip_gen_settings", "lod_group", "filter"):
            x.set_editor_property(q, ref.get_editor_property(q))
        eal.save_loaded_asset(x) or unreal.log_error(f"[tailor] {n}: not saved (is a game or test holding the file?)")
unreal.log("[tailor] DONE")
