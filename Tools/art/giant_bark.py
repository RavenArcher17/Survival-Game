"""The giants' bark (M_TreeKit on the round island, WRTreeKit's SetScanBark): long braided ridges with deep furrows between,
tiling both ways, 1.5 m a side. Our own, drawn from noise (as pine_bark.py).
Run: blender -b -P Tools/art/giant_bark.py -- <folder>   (writes giant_bark_d.png, giant_bark_h.png)
then: UnrealEditor-Cmd ... make_tree_kit_material.py with WR_GIANTBARK=<folder> (imports them, T_GiantBark_D/_H)"""
import os
import sys
import bpy
import numpy as np

N = 1024
out = sys.argv[sys.argv.index("--") + 1]
rng = np.random.default_rng(7)
yy, xx = np.mgrid[0:N, 0:N] / N


def noise(fx, fy, seed):
    """Tiling value noise, eased, 0..1."""
    r = np.random.default_rng(seed).random((fy, fx))
    x, y = xx * fx, yy * fy
    i, j = np.floor(x).astype(int), np.floor(y).astype(int)
    u, v = x - i, y - j
    u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v)
    g = lambda a, b: r[b % fy, a % fx]
    return (g(i, j) * (1 - u) + g(i + 1, j) * u) * (1 - v) + (g(i, j + 1) * (1 - u) + g(i + 1, j + 1) * u) * v


def fbm(fx, fy, seed, o=4):
    s, a, t = 0, 0.5, 0
    for k in range(o):
        s, t, a = s + a * noise(fx << k, fy << k, seed + k), t + a, a * 0.5
    return s / t


def plates(nx, ny, seed, warp):
    """Cells nx across and ny up, their edges wandering: (how far inside its plate, the plate's own number)."""
    r = np.random.default_rng(seed)
    jx, jy, own = r.random((ny, nx)) * 0.8, r.random((ny, nx)) * 0.9, r.random((ny, nx))
    x = xx * nx + warp * (fbm(4, 6, seed + 11) - 0.5) + 0.35 * warp * (fbm(16, 20, seed + 23) - 0.5)
    y = yy * ny + warp * (fbm(5, 4, seed + 37) - 0.5) + 0.35 * warp * (fbm(18, 14, seed + 41) - 0.5)
    i, j = np.floor(x).astype(int), np.floor(y).astype(int)
    f1, f2, id_ = np.full((N, N), 9.0), np.full((N, N), 9.0), np.zeros((N, N))
    for dj in (-2, -1, 0, 1, 2):
        for di in (-2, -1, 0, 1, 2):
            a, b = i + di, j + dj
            m, n = b % ny, a % nx
            d = np.hypot(a + 0.1 + jx[m, n] - x, b + 0.05 + jy[m, n] - y)
            near = d < f1
            f2 = np.where(near, f1, np.minimum(f2, d))
            id_ = np.where(near, own[m, n], id_)
            f1 = np.minimum(f1, d)
    return f2 - f1, id_


# long ridges, braided: cells far taller than wide, their edges drawn out up the trunk, three to four fingers across
edge, own = plates(11, 3, 5, 1.25)
edge2, own2 = plates(23, 9, 19, 1.0)
s = lambda a, b, x: np.clip((x - a) / (b - a), 0, 1) ** 2 * (3 - 2 * np.clip((x - a) / (b - a), 0, 1))
ridge = s(0.0, 0.42, edge)                      # 0 at the bottom of a furrow, a round back
flake = s(0.0, 0.14, edge2)
fibre = fbm(120, 7, 60, 3)
fine = fbm(200, 30, 80, 2)
wide = fbm(3, 2, 90, 3)
h = ridge * (0.62 + 0.18 * own + 0.10 * own2 * flake + 0.08 * flake) + 0.13 * fibre * (0.4 + 0.6 * ridge) + 0.05 * fine
h = np.clip(h, 0, 1)
# colour (linear, about 1 on average: it shades the tree's own): the furrows near black, the ridges' backs paler, fibres along
v = 0.13 + 1.15 * ridge ** 0.8 * (0.86 + 0.14 * flake) * (0.80 + 0.34 * own) * (0.72 + 0.56 * fibre) * (0.88 + 0.24 * fine) * (0.8 + 0.4 * wide)
v *= 0.30 / v.mean()
c = v[..., None] * np.array([1.05, 1.0, 0.94])


def save(name, rgb):
    im = bpy.data.images.new(name, N, N, alpha=False)
    im.colorspace_settings.name = "Non-Color"
    px = np.ones((N, N, 4), np.float32)
    px[..., :3] = np.clip(rgb, 0, 1)[::-1]
    im.pixels.foreach_set(px.ravel())
    im.filepath_raw = os.path.join(out, name + ".png")
    im.file_format = "PNG"
    im.save()


os.makedirs(out, exist_ok=True)
c = np.clip(c, 0, 1)
save("giant_bark_d", np.where(c <= 0.0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - 0.055))
save("giant_bark_h", np.repeat(h[..., None], 3, -1))
print("BARK mean", c.mean((0, 1)), "height", h.mean())
