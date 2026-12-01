# Vharra's skin tile: quilts a seamless N x N patch of the Mountain Dragon's own body scales (albedo + normal together,
# min-cut seams, no blending) so her grown parts (trunk, hood, nape, sacs, disc) wear the drake's skin.
#   blender -b -P skin_quilt.py -- <albedo.png> <normal.png> <out_dir> [N] [x0 y0 x1 y1 source window] [seed]
# The pack textures come out of the editor as PNGs (AssetExportTask on T_MOUNTAIN_DRAGON_ALBEDO / _NRM). Art/Creatures/Vharra
# was made with: 1024 3340 2420 3820 3480 11 (the torso's medium scales, clear of the small dense ones by the belly);
# Tools/art/vharra_skin.py imports it.
import bpy, sys, numpy as np
a = sys.argv[sys.argv.index("--") + 1:]
alb_p, nrm_p, out = a[0], a[1], a[2]
N = int(a[3]) if len(a) > 3 else 1024
win = tuple(int(v) for v in a[4:8]) if len(a) > 7 else (3240, 2420, 3820, 3480)
seed = int(a[8]) if len(a) > 8 else 7
rng = np.random.default_rng(seed)

def load(p):
    img = bpy.data.images.load(p)
    img.colorspace_settings.name = "Non-Color"
    w, h = img.size
    px = np.empty(w * h * 4, dtype=np.float32)
    img.pixels.foreach_get(px)
    return px.reshape(h, w, 4)[::-1].copy()

def save(arr, p):
    h, w = arr.shape[:2]
    img = bpy.data.images.new("o", w, h, alpha=False)
    img.colorspace_settings.name = "Non-Color"
    rgba = np.ones((h, w, 4), dtype=np.float32)
    rgba[..., :3] = np.clip(arr[..., :3], 0, 1)
    img.pixels.foreach_set(rgba[::-1].ravel())
    img.filepath_raw = p
    img.file_format = "PNG"
    img.save()

A = load(alb_p)
Nm = load(nrm_p)
x0, y0, x1, y1 = win
A = A[y0:y1, x0:x1, :3]
Nm = Nm[y0:y1, x0:x1, :3]
H, W = A.shape[:2]
lum = A @ np.array([0.3, 0.59, 0.11], dtype=np.float32)
mask = lum > 0.04
for _ in range(14):
    mask = mask & np.roll(mask, 1, 0) & np.roll(mask, -1, 0) & np.roll(mask, 1, 1) & np.roll(mask, -1, 1)

def box(img, r):
    # box blur of radius r along both axes via cumulative sums (edge-clamped)
    out = img
    for axis in (0, 1):
        pad = [(0, 0)] * out.ndim
        pad[axis] = (r + 1, r)
        c = np.cumsum(np.pad(out, pad, mode="edge"), axis=axis, dtype=np.float64)
        n = out.shape[axis]
        hi = np.take(c, np.arange(2 * r + 1, 2 * r + 1 + n), axis=axis)
        lo = np.take(c, np.arange(0, n), axis=axis)
        out = ((hi - lo) / (2 * r + 1)).astype(np.float32)
    return out

def masked_blur(img, r):
    m = mask.astype(np.float32)
    if img.ndim == 3:
        m3 = m[..., None]
        num = img * m3
        for _ in range(3): num = box(num, r)
        den = m3
        for _ in range(3): den = box(den, r)
        return num / np.maximum(den, 1e-4)
    num = img * m
    for _ in range(3): num = box(num, r)
    den = m
    for _ in range(3): den = box(den, r)
    return num / np.maximum(den, 1e-4)

# Even out the big blotches (they'd show the tiling): most of the low-frequency light removed, the scales kept.
mean = float(lum[mask].mean())
bl = masked_blur(lum, 40)
A = A * (mean / np.maximum(bl, 1e-3))[..., None] ** 0.8
n = Nm * 2 - 1
nb = masked_blur(n[..., :2], 40)
n[..., :2] -= nb * 0.85
n[..., 2] = np.sqrt(np.clip(1 - n[..., 0] ** 2 - n[..., 1] ** 2, 0.02, 1))
n /= np.linalg.norm(n, axis=-1, keepdims=True)
lum = A @ np.array([0.3, 0.59, 0.11], dtype=np.float32)
print("Q mean lum before %.3f after %.3f" % (mean, float(lum[mask].mean())))

# Features the seams are judged on: brightness and the normal's slope.
F = np.concatenate([lum[..., None] * 2.0, n[..., :2]], axis=-1).astype(np.float32)
P, O = 128, 32
S = P - O
# valid patch corners: the whole patch on the skin
ii = np.pad(np.cumsum(np.cumsum(mask.astype(np.int32), 0), 1), ((1, 0), (1, 0)))
full = ii[P:, P:] - ii[:-P, P:] - ii[P:, :-P] + ii[:-P, :-P]
vy, vx = np.nonzero(full == P * P)
print("Q valid corners", len(vy))
cnt = int(np.ceil((N + O - O) / S)) + 1
C = cnt * S + O
canvF = np.zeros((C, C, 3), dtype=np.float32)
srcY = np.zeros((C, C), dtype=np.int32)
srcX = np.zeros((C, C), dtype=np.int32)
K = 700

def cut_path(err):
    # vertical min-cut through err (rows x cols): for each row, the column where the new patch starts
    r, c = err.shape
    E = err.copy()
    back = np.zeros((r, c), dtype=np.int32)
    for y in range(1, r):
        prev = E[y - 1]
        left = np.concatenate([[np.inf], prev[:-1]])
        right = np.concatenate([prev[1:], [np.inf]])
        stack = np.stack([left, prev, right])
        k = stack.argmin(0)
        E[y] += stack.min(0)
        back[y] = np.arange(c) + k - 1
    path = np.zeros(r, dtype=np.int32)
    path[-1] = int(E[-1].argmin())
    for y in range(r - 1, 0, -1):
        path[y - 1] = back[y, path[y]]
    return path

for gy in range(cnt):
    for gx in range(cnt):
        ty, tx = gy * S, gx * S
        pick = rng.integers(0, len(vy), K)
        cy, cx = vy[pick], vx[pick]
        err = np.zeros(K, dtype=np.float64)
        if gx > 0:
            idx_y = cy[:, None, None] + np.arange(P)[None, :, None]
            idx_x = cx[:, None, None] + np.arange(O)[None, None, :]
            d = F[idx_y, idx_x] - canvF[ty:ty + P, tx:tx + O][None]
            err += (d ** 2).sum(axis=(1, 2, 3))
        if gy > 0:
            idx_y = cy[:, None, None] + np.arange(O)[None, :, None]
            idx_x = cx[:, None, None] + np.arange(P)[None, None, :]
            d = F[idx_y, idx_x] - canvF[ty:ty + O, tx:tx + P][None]
            err += (d ** 2).sum(axis=(1, 2, 3))
        if gx == 0 and gy == 0:
            k = 0
        else:
            ok = np.nonzero(err <= err.min() * 1.08 + 1e-6)[0]
            k = int(rng.choice(ok))
        py, px = int(cy[k]), int(cx[k])
        patch = F[py:py + P, px:px + P]
        take = np.ones((P, P), dtype=bool)
        if gx > 0:
            e = ((patch[:, :O] - canvF[ty:ty + P, tx:tx + O]) ** 2).sum(-1)
            path = cut_path(e)
            take[:, :O] &= np.arange(O)[None, :] >= path[:, None]
        if gy > 0:
            e = ((patch[:O, :] - canvF[ty:ty + O, tx:tx + P]) ** 2).sum(-1)
            path = cut_path(e.T)
            take[:O, :] &= np.arange(O)[:, None] >= path[None, :]
        ys, xs = np.nonzero(take)
        canvF[ty + ys, tx + xs] = patch[ys, xs]
        srcY[ty + ys, tx + xs] = py + ys
        srcX[ty + ys, tx + xs] = px + xs

# Wrap: the strip past the right edge continues column N-1; cut it into the first columns so the tile repeats seamlessly.
def wrap_cols(cF, sY, sX, rows):
    e = ((cF[:rows, N:N + O] - cF[:rows, 0:O]) ** 2).sum(-1)
    path = cut_path(e)
    for y in range(rows):
        c = path[y]
        cF[y, 0:c] = cF[y, N:N + c]
        sY[y, 0:c] = sY[y, N:N + c]
        sX[y, 0:c] = sX[y, N:N + c]

wrap_cols(canvF, srcY, srcX, N + O)
tF, tY, tX = canvF.transpose(1, 0, 2).copy(), srcY.T.copy(), srcX.T.copy()
wrap_cols(tF, tY, tX, N)
srcY, srcX = tY.T[:N, :N], tX.T[:N, :N]
alb = A[srcY, srcX]
nrm = n[srcY, srcX] * 0.5 + 0.5
save(alb, out + "/T_VharraSkin.png")
save(nrm, out + "/T_VharraSkin_N.png")
save(np.tile(alb, (2, 2, 1)), out + "/preview_alb_2x2.png")
save(np.tile(nrm, (2, 2, 1)), out + "/preview_nrm_2x2.png")
l2 = alb @ np.array([0.3, 0.59, 0.11], dtype=np.float32)
print("Q done", alb.shape, "lum mean %.3f p10 %.3f p90 %.3f" % (float(l2.mean()), float(np.percentile(l2, 10)), float(np.percentile(l2, 90))))
