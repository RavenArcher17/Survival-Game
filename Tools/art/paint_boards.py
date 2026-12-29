"""The game's own wood: three tiling textures of flat-sawn oak, 1.4 m to a tile, the grain running down them (V).

12-28: every wooden wall a player built wore a pack's "wood 3", rust-orange blotches over near black. These are painted
from scratch (our own, in git): growth rings as the contours of a long smooth field, bent round knots; fibres, pores and
drying cracks along the grain; weathered greyer in broad drifts. M_BuildWood gives each board its own patch and shade,
M_BuildTinted lends their light, dark and relief to every tinted wooden block (furniture, carts, barrels, the villages).

Paint:   blender -b -P Tools/art/paint_boards.py -- <folder>      (numpy only; writes T_Boards_C / _N / _R .png there)
Import:  UnrealEditor-Cmd Wildreach.uproject -run=pythonscript -script="<full path>/Tools/art/paint_boards.py"
         with WR_BOARDS=<folder>: into /Game/Building/.
"""
import os
import sys

FOLDER = "/Game/Building/"

try:
    import unreal
except ImportError:
    unreal = None

if unreal:
    src = os.environ.get("WR_BOARDS") or os.environ.get("WR_TAILOR_ARGS")
    tasks = []
    for n in ("T_Boards_C", "T_Boards_N", "T_Boards_R"):
        t = unreal.AssetImportTask()
        t.filename, t.destination_path, t.destination_name = f"{src}/{n}.png", FOLDER.rstrip("/"), n
        t.automated, t.replace_existing, t.save = True, True, False
        tasks.append(t)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    for n in ("T_Boards_C", "T_Boards_N", "T_Boards_R"):
        tex = unreal.load_asset(FOLDER + n)
        tex.set_editor_property("srgb", False)                       # (the materials take the colour's 2.2 themselves)
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP if n.endswith("_N") else unreal.TextureCompressionSettings.TC_DEFAULT)
        tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP if n.endswith("_N") else unreal.TextureGroup.TEXTUREGROUP_WORLD)
        unreal.EditorAssetLibrary.save_loaded_asset(tex)
        unreal.log(f"[tailor] {n} {tex.blueprint_get_size_x()}x{tex.blueprint_get_size_y()}")
else:
    import bpy
    import numpy as np

    out = sys.argv[sys.argv.index("--") + 1]
    N, CM = 2048, 140.0
    rng = np.random.default_rng(1228)
    fu = np.fft.fftfreq(N, 1.0 / N)[None, :]                         # cycles per tile across (u) and along (v)
    fv = np.fft.fftfreq(N, 1.0 / N)[:, None]

    def field(cu, cv, lo=0.0):
        """Smooth tiling noise, mean 0, spread 1: features about 1/cu of a tile across and 1/cv along."""
        w = np.exp(-0.5 * ((fu / cu) ** 2 + (fv / cv) ** 2))
        if lo:
            w = w * (1.0 - np.exp(-0.5 * (fu / lo) ** 2))
        a = np.fft.ifft2(np.fft.fft2(rng.standard_normal((N, N))) * w).real
        a -= a.mean()
        return a / a.std()

    def blur(a, su, sv):
        return np.fft.ifft2(np.fft.fft2(a) * np.exp(-2.0 * (np.pi / N) ** 2 * ((fu * su) ** 2 + (fv * sv) ** 2))).real

    def sm(a, b, x):
        t = np.clip((x - a) / (b - a), 0.0, 1.0)
        return t * t * (3.0 - 2.0 * t)

    U, V = np.meshgrid(np.arange(N) * CM / N, np.arange(N) * CM / N)  # cm

    def wrap(d):
        return (d + CM / 2) % CM - CM / 2

    # ---- the rings: contours of a field long down the grain
    F = 1.15 * field(3.2, 0.55) + 0.2 * field(9.0, 1.4) + 0.035 * field(30.0, 3.0)
    knot, ring, hug = np.zeros((N, N)), np.zeros((N, N)), np.zeros((N, N))
    for _ in range(9):
        cu, cv, r = rng.uniform(0, CM), rng.uniform(0, CM), rng.uniform(0.7, 1.9)
        du, dv = wrap(U - cu), wrap(V - cv)
        a = np.arctan2(dv, du)
        wob = 1.0 + 0.12 * np.sin(2 * a + rng.uniform(0, 6)) + 0.03 * np.sin(3 * a + rng.uniform(0, 6)) + 0.012 * np.sin(11 * a + rng.uniform(0, 6))
        d = np.hypot(du, dv / 1.25) / (r * wob)
        F += rng.choice((-1.0, 1.0)) * 0.75 * np.exp(-0.5 * (np.hypot(du, dv / 3.2) / (r * 1.9)) ** 2)
        k = 1.0 - sm(0.8, 1.05, d)
        knot = np.maximum(knot, k)
        ring = np.where(k > 0.01, 0.5 + 0.5 * np.sin(d * 13.0), ring)
        hug = np.maximum(hug, 0.8 * np.exp(-0.5 * ((d - 1.04) / 0.11) ** 2))      # the dark collar round it
    ph = F * 6.5
    saw = ph - np.floor(ph)
    late = sm(0.35, 0.93, saw) * (1.0 - sm(0.94, 1.0, saw))                 # pale early wood darkening to a sharp late edge
    late = blur(late, 1.6, 4.0)
    late *= 0.62 + 0.38 * sm(-1.0, 1.0, field(4.0, 0.8))                     # (bolder here, fainter there)
    # ---- fibres, pores, cracks, weather
    fib = 0.6 * field(260.0, 5.0, 40.0) + 0.4 * field(90.0, 2.5, 14.0)
    pores = sm(1.7, 2.9, field(420.0, 22.0, 120.0)) * (0.4 + 0.6 * late)
    crack = np.zeros((N, N))
    for _ in range(19):
        cu, cv, ln, wd = rng.uniform(0, CM), rng.uniform(0, CM), rng.uniform(9, 38), rng.uniform(0.05, 0.13)
        du, dv = wrap(U - cu), wrap(V - cv)
        path = 0.35 * np.sin(dv * 0.11 + rng.uniform(0, 6)) + 0.12 * np.sin(dv * 0.5 + rng.uniform(0, 6))
        w = wd * np.clip(1.0 - (np.abs(dv) / (ln / 2)) ** 2, 0.0, 1.0)
        crack = np.maximum(crack, np.where(w > 0.004, np.exp(-0.5 * ((du - path) / np.maximum(w, 0.02)) ** 2) * np.minimum(1.0, w / 0.05), 0.0))
    crack *= 1.0 - knot
    grey = sm(-0.7, 1.6, field(3.0, 1.0) + 0.35 * field(16.0, 2.0))          # sun-bleached drifts
    stain = sm(0.6, 2.4, field(6.0, 1.6))
    # ---- colour (as the eye sees it, 0..1)
    pale, dark = np.array([0.655, 0.525, 0.385]), np.array([0.455, 0.335, 0.225])
    ash, kn = np.array([0.565, 0.515, 0.445]), np.array([0.30, 0.195, 0.12])
    t = np.clip(0.14 + 0.58 * late + 0.13 * fib, 0.0, 1.0)[..., None]
    C = pale * (1 - t) + dark * t
    C = C * (1 - 0.42 * grey[..., None]) + (ash * (1.06 - 0.3 * t)) * 0.42 * grey[..., None]
    C *= (1.0 - 0.13 * stain)[..., None]
    C *= (1.0 - 0.3 * pores)[..., None]
    kk = knot[..., None]
    C = C * (1 - kk) + kn * (0.85 + 0.45 * ring[..., None]) * kk
    C *= (1.0 - 0.4 * hug)[..., None]
    C *= (1.0 - 0.72 * crack)[..., None]
    # ---- relief (cm) and roughness
    H = 0.035 * (1.0 - late) * -1.0 + 0.012 * fib - 0.03 * pores - 0.16 * crack + 0.03 * knot * ring - 0.05 * hug
    px = CM / N
    H = blur(H, 0.8, 0.8)
    du = (np.roll(H, -1, 1) - np.roll(H, 1, 1)) / (2 * px)
    dv = (np.roll(H, -1, 0) - np.roll(H, 1, 0)) / (2 * px)
    nn = np.stack([-du, -dv, np.ones_like(H)], -1)
    nn /= np.linalg.norm(nn, axis=-1, keepdims=True)
    R = np.clip(0.62 + 0.12 * grey - 0.1 * late + 0.02 * fib + 0.25 * crack - 0.18 * knot, 0.0, 1.0)

    def save(name, a):
        if a.ndim == 2:
            a = np.repeat(a[..., None], 3, -1)
        rgba = np.ones((N, N, 4), np.float32)
        rgba[..., :3] = np.clip(a, 0.0, 1.0)[::-1]                    # (Blender keeps the bottom row first)
        im = bpy.data.images.new(name, N, N)
        im.colorspace_settings.name = "Non-Color"
        im.pixels.foreach_set(rgba.ravel())
        im.filepath_raw, im.file_format = os.path.join(out, name + ".png"), "PNG"
        im.save()

    os.makedirs(out, exist_ok=True)
    save("T_Boards_C", C)
    save("T_Boards_N", nn * 0.5 + 0.5)
    save("T_Boards_R", R)
    lum = (np.clip(C, 0, 1) ** 2.2) @ np.array([0.3, 0.59, 0.11])
    print(f"[tailor] boards: colour mean {C.mean((0, 1)).round(3)}, linear lum mean {lum.mean():.3f} spread {lum.std():.3f}, steepest {np.abs(du).max():.2f}")
