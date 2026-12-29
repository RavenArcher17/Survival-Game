"""T_LeafMass: a tiling patch of leafy boughs seen from far off, for the tree kit's leaf cards on the skyline
(M_TreeKitLeafFar). 12-28: the Ancient forest's giants past 200 m were a few dozen plain green polygons.

R how solid the leaves are there (cut higher toward a card's edge, so it ends in ragged leaves), G their light and dark
(each bough lit on top, dark beneath), B a slow drift of tone. Boughs are about an eighth of a tile, so they last down
the mips. The tile's top is up.

Paint:   blender -b -P Tools/art/paint_leafmass.py -- <folder>
Import:  UnrealEditor-Cmd Wildreach.uproject -run=pythonscript -script="<full path>/Tools/art/paint_leafmass.py"
         with WR_LEAFMASS=<folder>: into /Game/Wildreach/Materials/. Then make_tree_kit_material.py.
"""
import os
import sys

try:
    import unreal
except ImportError:
    unreal = None

if unreal:
    src = os.environ.get("WR_LEAFMASS") or os.environ.get("WR_TAILOR_ARGS")
    t = unreal.AssetImportTask()
    t.filename, t.destination_path, t.destination_name = f"{src}/T_LeafMass.png", "/Game/Wildreach/Materials", "T_LeafMass"
    t.automated, t.replace_existing, t.save = True, True, False
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    tex = unreal.load_asset("/Game/Wildreach/Materials/T_LeafMass")
    tex.set_editor_property("srgb", False)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    unreal.EditorAssetLibrary.save_loaded_asset(tex)
    unreal.log(f"[tailor] T_LeafMass {tex.blueprint_get_size_x()}")
else:
    import bpy
    import numpy as np

    out = sys.argv[sys.argv.index("--") + 1]
    N = 512
    rng = np.random.default_rng(77)
    U, V = np.meshgrid((np.arange(N) + 0.5) / N, (np.arange(N) + 0.5) / N)   # V up
    wrap = lambda d: (d + 0.5) % 1.0 - 0.5
    solid, light, top = np.zeros((N, N)), np.full((N, N), 0.25), np.full((N, N), -1.0)
    # boughs back to front: each a loose heap of leaves, the ones on its upper side catching the light
    for b in range(74):
        bu, bv, br = rng.uniform(0, 1), rng.uniform(0, 1), rng.uniform(0.05, 0.085)
        depth = b / 74.0
        for k in range(46):
            a, r = rng.uniform(0, 2 * np.pi), br * np.sqrt(rng.uniform(0, 1))
            lu, lv = bu + np.cos(a) * r * 1.25, bv + np.sin(a) * r * 0.8
            s, w, th = rng.uniform(0.012, 0.021), rng.uniform(0.4, 0.6), rng.uniform(0, np.pi)
            du, dv = wrap(U - lu), wrap(V - lv)
            x, y = du * np.cos(th) + dv * np.sin(th), -du * np.sin(th) + dv * np.cos(th)
            d = np.hypot(x / s, y / (s * w))
            m = np.clip(1.6 - d * 1.3, 0.0, 1.0)
            up = np.clip(np.sin(a) * r / (br * 0.8), -1, 1)
            lit = 0.52 + 0.3 * up + 0.16 * depth + rng.uniform(-0.09, 0.09)
            light = light * (1 - (m > 0.3)) + lit * (m > 0.3)
            solid = np.maximum(solid, m)
    f = np.fft.fftfreq(N, 1.0 / N)
    blur = lambda a, s: np.fft.ifft2(np.fft.fft2(a) * np.exp(-2.0 * (np.pi * s) ** 2 * (f[None, :] ** 2 + f[:, None] ** 2))).real
    # (solidity: the leaves, softened a little so that a higher cut eats the thin places first)
    cover = 0.45 * solid + 0.55 * np.clip(blur(solid, 0.02) * 1.25 - 0.1, 0, 1)
    tone = blur(rng.standard_normal((N, N)), 0.09)
    tone = np.clip(0.5 + 0.22 * tone / tone.std(), 0, 1)
    rgba = np.ones((N, N, 4), np.float32)
    rgba[..., 0], rgba[..., 1], rgba[..., 2] = np.clip(cover, 0, 1), np.clip(light, 0, 1), tone
    im = bpy.data.images.new("T_LeafMass", N, N)
    im.colorspace_settings.name = "Non-Color"
    im.pixels.foreach_set(rgba.ravel())
    os.makedirs(out, exist_ok=True)
    im.filepath_raw, im.file_format = os.path.join(out, "T_LeafMass.png"), "PNG"
    im.save()
    print("[tailor] leaf mass: over 0.35", (cover > 0.35).mean().round(3), "over 0.6", (cover > 0.6).mean().round(3), "light", light.mean().round(3))
