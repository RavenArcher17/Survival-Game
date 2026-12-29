"""The tailor's own stuffs, drawn from numbers: hammered metal, quilting, twill, hair, croc hide, bark, coral, gills and
padding. Each is a tiling pair T_Ta_<name>_BC / _N (green down) in tex/, its colour kept near neutral so one picture serves
many fabrics by tint. Heights are in units of the tile's width.  blender -b -P make_textures.py [-- name,name]"""
import bpy, sys, numpy as np
D = "C:/Dev/WildreachArt/Tailor/tex/"; N = 1024
y, x = np.meshgrid((np.arange(N) + 0.5) / N, (np.arange(N) + 0.5) / N, indexing="ij")
fx, fy = np.meshgrid(np.fft.fftfreq(N) * N, np.fft.fftfreq(N) * N); K = np.hypot(fx, fy)


def noise(seed, lo, hi, p=1.0, sx=1.0, sy=1.0):
    r = np.random.default_rng(seed); k = np.hypot(fx * sx, fy * sy); a = np.real(np.fft.ifft2(np.fft.fft2(r.normal(size=(N, N))) * np.where((k > lo) & (k < hi), 1 / np.maximum(k, 1) ** p, 0))); return (a - a.mean()) / a.std()


def blur(a, px):
    return np.real(np.fft.ifft2(np.fft.fft2(a) * np.exp(-2 * (np.pi * K / N * px) ** 2)))


def cells(P, k=2, ax=1.0, ay=1.0):
    """Distance to the nearest k of points P (on a torus), and which is nearest."""
    d1 = np.full((N, N), 9.0); d2 = d1.copy(); w = np.zeros((N, N), int)
    for i, (px, py) in enumerate(P):
        dx = np.abs(x - px); dx = np.minimum(dx, 1 - dx); dy = np.abs(y - py); dy = np.minimum(dy, 1 - dy); d = np.hypot(dx * ax, dy * ay); n = d < d1; d2 = np.where(n, d1, np.minimum(d2, d)); w[n] = i; d1 = np.where(n, d, d1)
    return d1, d2, w


def save(name, h, c, amp=1.0):
    gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * N / 2 * amp; gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * N / 2 * amp; n = np.stack([-gx, -gy, np.ones_like(h)], -1); n /= np.linalg.norm(n, axis=-1, keepdims=True)
    # (rows run up in a Blender picture and down in the game: green points down the page there)
    n[..., 1] *= -1
    for sfx, a in (("BC", np.clip(c, 0, 1)), ("N", n * 0.5 + 0.5)):
        a = np.broadcast_to(a[..., None], a.shape + (3,)) if a.ndim == 2 else a; im = bpy.data.images.new("o", N, N); im.colorspace_settings.name = "sRGB" if sfx == "BC" else "Non-Color"; o = np.ones((N, N, 4), np.float32); o[..., :3] = a; im.pixels.foreach_set(o.ravel()); im.filepath_raw = f"{D}T_Ta_{name}_{sfx}.png"; im.file_format = "PNG"; im.save()
    print("TEX", name, "colour", np.round(np.mean(c), 3), "slope", np.round(np.abs(gx).mean(), 3))


def metal():      # planished plate: overlapping shallow hammer marks, fine scratches
    r = np.random.default_rng(1); g = 11; P = (np.stack(np.meshgrid(np.arange(g), np.arange(g)), -1).reshape(-1, 2) + r.uniform(-0.42, 0.42, (g * g, 2)) + 0.5) / g; d1, d2, w = cells(P % 1); t = r.normal(size=g * g)[w]
    h = 0.5 * d1 ** 2 * 1.6 + 0.0002 * noise(2, 2, 30, 1.2); s = np.maximum(noise(3, 40, 400, 0.4, 0.06, 1.0) - 2.2, 0) + np.maximum(noise(4, 40, 400, 0.4, 1.0, 0.07) - 2.4, 0); h = blur(h, 1.5) - s * 0.00035
    save("Metal", h, 0.84 + 0.012 * t + 0.02 * noise(5, 2, 12, 1) - 0.05 * np.clip(noise(6, 5, 120, 0.9) - 1.2, 0, 2) + 0.05 * s)


def quilt():
    n = 6; u = (x + y) * n / 1.0; v = (x - y) * n / 1.0; a = np.abs(np.sin(np.pi * u / 1)) ** 0.55 * np.abs(np.sin(np.pi * v / 1)) ** 0.55; e = np.minimum(np.abs((u + 0.5) % 1 - 0.5), np.abs((v + 0.5) % 1 - 0.5)); q = np.where(np.abs((u + 0.5) % 1 - 0.5) < np.abs((v + 0.5) % 1 - 0.5), v, u); st = (e < 0.035) & ((q * 7) % 1 < 0.62)
    wv = np.sin(2 * np.pi * x * 170) * np.sin(2 * np.pi * y * 170); h = 0.020 * a + 0.0016 * noise(7, 3, 24, 1.0) * a + 0.00025 * wv + 0.0022 * blur(st.astype(float), 1.5); save("Quilt", blur(h, 0.8), 0.70 + 0.09 * a + 0.03 * wv + 0.12 * blur(st.astype(float), 1) + 0.02 * noise(8, 2, 60, 0.8))


def twill():
    n = 64; u, v = x * n, y * n; i = np.floor(u).astype(int); j = np.floor(v).astype(int); warp = ((i + j) % 4) < 2; a = np.where(warp, np.sin(np.pi * (u % 1)), np.sin(np.pi * (v % 1))); l = np.where(warp, np.sin(np.pi * (((v - (-i)) % 4) / 2 % 1)), np.sin(np.pi * (((u + j - 2) % 4) / 2 % 1)))
    f = noise(9, 60, 500, 0.3, 1, 0.3) * 0.5 + noise(10, 60, 500, 0.3, 0.3, 1) * 0.5; h = 0.0042 * a * (0.55 + 0.45 * l) + 0.0006 * f; save("Twill", blur(h, 0.9), 0.66 + 0.13 * (a - 0.6) + 0.045 * f + 0.02 * noise(11, 2, 14, 1) + 0.03 * noise(12, 0.5, 200, 0.2, 40, 0.2) * 0.4)


def hair():      # strands running down the page
    a = noise(13, 6, 480, 0.35, 1.0, 14.0); b = noise(14, 3, 60, 0.6, 1.0, 9.0); h = 0.0030 * a + 0.0045 * b; save("Hair", blur(h, 0.7), 0.62 + 0.10 * a + 0.09 * b + 0.03 * noise(15, 1, 6, 1))


def croc():
    r = np.random.default_rng(16); P = []
    for j in range(9):
        k = 7
        for i in range(k):
            P.append(((i + 0.5 * (j % 2) + r.uniform(-0.14, 0.14)) / k, (j + 0.5 + r.uniform(-0.14, 0.14)) / 9))
    d1, d2, w = cells(np.array(P) % 1, ax=1.0, ay=1.25); e = np.clip((d2 - d1) / 0.045, 0, 1); dome = (1 - (1 - e) ** 2.5); t = r.normal(size=len(P))[w]; f = noise(17, 14, 200, 0.9); keel = np.exp(-(((x * 7 - 0.5 * ((np.floor(y * 9)) % 2)) % 1 - 0.5) / 0.09) ** 2) * e
    h = 0.020 * dome + 0.0035 * keel + 0.0009 * f * dome; save("Croc", blur(h, 1.2), 0.34 + 0.32 * e ** 0.7 + 0.035 * t + 0.03 * f)


def bark():
    a = np.abs(noise(18, 3, 26, 1.0, 1.0, 4.5)); r = 1 - np.exp(-a * 2.6); f = noise(19, 20, 300, 0.8, 1.0, 3.0); c = np.clip(np.abs(noise(20, 4, 20, 1.0, 4.0, 1.0)) * 4, 0, 1); h = 0.030 * r * (0.8 + 0.2 * c) + 0.003 * f; save("Bark", blur(h, 1.0), 0.30 + 0.42 * r + 0.045 * f + 0.04 * noise(21, 1, 8, 1))


def coral():
    r = np.random.default_rng(22); g = 20; P = (np.stack(np.meshgrid(np.arange(g), np.arange(g)), -1).reshape(-1, 2) + r.uniform(-0.38, 0.38, (g * g, 2)) + 0.5) / g; d1, d2, w = cells(P % 1); b = np.clip(1 - d1 / 0.024, 0, 1); cup = b ** 0.5 - 1.1 * np.clip(1 - d1 / 0.009, 0, 1); f = noise(23, 10, 160, 1.0); h = 0.012 * cup + 0.003 * f; save("Coral", blur(h, 1.0), 0.62 + 0.20 * np.clip(cup, -0.3, 1) + 0.04 * f)


def gill():      # the underside of a cap: blades running down the page
    u = x * 26 + 0.12 * noise(24, 1, 5, 1); a = np.abs(np.sin(np.pi * u)); h = 0.012 * a ** 0.7; save("Gill", blur(h, 0.8), 0.35 + 0.5 * a + 0.02 * noise(25, 10, 200, 0.5, 1, 5))


def scute():      # spine-crab shell: warts and growth lines
    r = np.random.default_rng(26); P = r.uniform(0, 1, (90, 2)); R = r.uniform(0.006, 0.02, 90)[..., None, None]; h = np.zeros((N, N))
    for (px, py), q in zip(P, R[:, 0, 0]):
        dx = np.abs(x - px); dx = np.minimum(dx, 1 - dx); dy = np.abs(y - py); dy = np.minimum(dy, 1 - dy); h = np.maximum(h, q * 0.7 * np.sqrt(np.clip(1 - (dx * dx + dy * dy) / q ** 2, 0, 1)))
    l = np.sin(2 * np.pi * (y * 9 + 0.35 * noise(27, 1, 5, 1))); f = noise(28, 6, 120, 1.0); save("Shell", blur(h + 0.0016 * l + 0.0016 * f, 1.0), 0.60 + 9 * h + 0.05 * l + 0.035 * f)


def mail():      # four rings through each: rows leaning left and right by turns
    n = 12; dx = 1 / n; dy = dx * 0.62; m = int(round(1 / dy / 2)) * 2; dy = 1 / m; h = np.full((N, N), -0.012); R, t = dx * 0.56, dx * 0.125
    for j in range(-1, m + 1):
        for i in range(-1, n + 1):
            cx, cy = (i + 0.5 * (j % 2) + 0.25) * dx, (j + 0.5) * dy; a, b = max(int((cy - R - 2 * t) * N), 0), min(int((cy + R + 2 * t) * N) + 1, N); c, d = max(int((cx - R - 2 * t) * N), 0), min(int((cx + R + 2 * t) * N) + 1, N)
            if a >= b or c >= d:
                continue
            u, v = x[a:b, c:d] - cx, y[a:b, c:d] - cy; q = np.hypot(u, v) - R; z = np.sqrt(np.clip(t * t - q * q, 0, None)); lean = (1 if j % 2 else -1) * u * 0.42; h[a:b, c:d] = np.maximum(h[a:b, c:d], np.where(np.abs(q) < t, z + lean, -0.012))
    k = np.clip((h + 0.012) / 0.03, 0, 1); save("Mail", blur(h, 0.9), 0.10 + 0.78 * k ** 0.6 + 0.02 * noise(31, 2, 40, 0.8))


def cracked():      # black glass and basalt: conchoidal facets with sharp edges
    r = np.random.default_rng(29); P = r.uniform(0, 1, (46, 2)); d1, d2, w = cells(P); a = r.uniform(-1, 1, (46, 2))[w]; dx = (x - P[w][..., 0] + 0.5) % 1 - 0.5; dy = (y - P[w][..., 1] + 0.5) % 1 - 0.5; h = (a[..., 0] * dx + a[..., 1] * dy) * 0.16 + 0.12 * d1 ** 2 + 0.00025 * np.sin(d1 * 420 + 5 * a[..., 0]) * np.clip(d1 * 14, 0, 1); e = np.clip((d2 - d1) / 0.012, 0, 1); save("Glass", blur(h, 0.9), 0.52 + 0.12 * r.normal(size=46)[w] * 0.5 + 0.30 * (1 - e) + 0.03 * noise(30, 8, 200, 0.8))


ALL = dict(metal=metal, quilt=quilt, twill=twill, hair=hair, croc=croc, bark=bark, coral=coral, gill=gill, scute=scute, mail=mail, cracked=cracked)
a = sys.argv[sys.argv.index("--") + 1].split(",") if "--" in sys.argv else list(ALL)
for k in a:
    ALL[k]()
