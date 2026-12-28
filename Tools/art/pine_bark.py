"""The conifers' bark (make_conifers.py): long plates of pine bark with deep dark fissures between them, tiling both ways.
Our own, drawn from noise. Run: blender -b -P Tools/art/pine_bark.py -- <folder>   (writes pine_bark_d.png, pine_bark_n.png)"""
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


edge, own = plates(8, 5, 3, 2.1)
edge2, own2 = plates(17, 13, 9, 1.2)
s = lambda a, b, x: np.clip((x - a) / (b - a), 0, 1) ** 2 * (3 - 2 * np.clip((x - a) / (b - a), 0, 1))
crack = s(0.0, 0.17, edge)                      # 0 in a fissure
flake = s(0.0, 0.16, edge2)
grain = fbm(48, 12, 60)
fine = fbm(96, 64, 80, 3)
h = crack * (0.55 + 0.25 * own + 0.16 * own2 * flake + 0.10 * flake) + 0.10 * grain + 0.05 * fine
# colour (linear): dark red-brown in the fissures, grey-brown plates, each a little its own, paler where they've flaked
plate = np.stack([0.215 + 0.09 * own + 0.07 * own2, 0.165 + 0.075 * own + 0.055 * own2, 0.13 + 0.06 * own + 0.05 * own2], -1)
deep = np.array([0.082, 0.052, 0.038])
k = (crack * (0.55 + 0.45 * flake))[..., None]
c = deep * (1 - k) + plate * k
c *= (0.72 + 0.56 * grain)[..., None] * (0.85 + 0.3 * fine)[..., None]
gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * N / 2 * 0.055
gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * N / 2 * 0.055
n = np.stack([-gx, -gy, np.ones_like(h)], -1)
n /= np.linalg.norm(n, axis=-1, keepdims=True)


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
save("pine_bark_d", np.where(c <= 0.0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - 0.055))
save("pine_bark_n", n * 0.5 + 0.5)
print("BARK mean", c.mean((0, 1)))
