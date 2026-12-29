"""The solid body as a distance field, and shells cut from it.

Clothes are cut from a softened copy of the body, so no muscle, toe or navel shows through them: the body's distance
field on a 5 mm grid, blurred, read at the cloth's distance. The two legs are separate solids below the crotch (a wide
trouser leg stops at the middle, it never grows into the other), and so are the feet.
Distances in metres, outside positive.
"""
import numpy as np
import openvdb as vdb

VOX = 0.005


def _blur1(a, s, axis):
    """Gaussian along one axis: three box passes."""
    if s < 0.3:
        return a
    w = max(1, int(round(np.sqrt(12 * s * s / 3 + 1)) // 2))
    for _ in range(3):
        n = a.shape[axis]
        pad = [(0, 0)] * 3; pad[axis] = (w + 1, w)
        c = np.cumsum(np.pad(a, pad, mode="edge"), axis=axis, dtype=np.float64)
        hi = [slice(None)] * 3; lo = [slice(None)] * 3
        hi[axis] = slice(2 * w + 1, 2 * w + 1 + n); lo[axis] = slice(0, n)
        a = ((c[tuple(hi)] - c[tuple(lo)]) / (2 * w + 1)).astype(np.float32)
    return a


class Field:
    def __init__(self, a, org, vox=VOX):
        self.a, self.org, self.vox = a, np.asarray(org, float), vox

    def at(self, P):
        P = np.asarray(P, float)
        q = (P.reshape(-1, 3) - self.org) / self.vox
        hi = np.array(self.a.shape) - 1.001
        c = np.clip(q, 0, hi); i = c.astype(np.int64); f = (c - i).astype(np.float32)
        a, (x, y, z) = self.a, i.T
        fx, fy, fz = f.T
        r = 0
        for dx in (0, 1):
            wx = fx if dx else 1 - fx
            for dy in (0, 1):
                wy = fy if dy else 1 - fy
                for dz in (0, 1):
                    r = r + wx * wy * (fz if dz else 1 - fz) * a[x + dx, y + dy, z + dz]
        return (r + np.linalg.norm(q - c, axis=1) * self.vox).reshape(P.shape[:-1])

    def grad(self, P, h=0.004):
        P = np.asarray(P, float)
        g = np.stack([self.at(P + h * np.eye(3)[k]) - self.at(P - h * np.eye(3)[k]) for k in range(3)], -1)
        return g / np.maximum(np.linalg.norm(g, axis=-1, keepdims=True), 1e-9)

    def project(self, P, d, it=4):
        """Move points onto the surface at distance d (a number or one each)."""
        for _ in range(it):
            P = P - self.grad(P) * (self.at(P) - d)[..., None]
        return P

    def blur(self, s):
        a = self.a
        for k in range(3):
            a = _blur1(a, s / self.vox, k)
        return Field(a, self.org, self.vox)

    def grid(self):
        """Every sample's place."""
        n = self.a.shape
        return [self.org[k] + self.vox * np.arange(n[k]).reshape([-1 if j == k else 1 for j in range(3)]) for k in range(3)]

    def ray(self, O, D, d, far=0.6, step=0.006):
        """How far along each ray from O (inside) the surface at distance d is left for the first time."""
        t = np.arange(0, far, step)
        O = np.asarray(O, float); D = np.asarray(D, float)
        v = self.at(O[..., None, :] + D[..., None, :] * t[:, None]) - np.asarray(d)[..., None]
        out = v >= 0; out[..., 0] = False
        k = np.where(out.any(-1), out.argmax(-1), len(t) - 1) - 1
        a = np.take_along_axis(v, k[..., None], -1)[..., 0]; b = np.take_along_axis(v, k[..., None] + 1, -1)[..., 0]
        return t[k] + step * np.clip(a / np.minimum(a - b, -1e-9), 0, 1)


def solid(P, T, pad=0.22, half=0.2):
    """The distance field of a closed-enough mesh."""
    lo = np.floor((P.min(0) - pad) / VOX) * VOX; hi = P.max(0) + pad
    n = np.ceil((hi - lo) / VOX).astype(int)
    tr = vdb.createLinearTransform(voxelSize=VOX)
    g = vdb.FloatGrid.createLevelSetFromPolygons((P - lo).astype(np.float32), triangles=T.astype(np.uint32), transform=tr, halfWidth=half / VOX)
    a = np.full(tuple(n), half, np.float32)
    g.copyToArray(a)
    return Field(a, lo)


def smin(a, b, k):
    h = np.clip(0.5 + 0.5 * (b - a) / k, 0, 1)
    return b * (1 - h) + a * h - k * h * (1 - h)


def quads(f, d, h):
    """The surface of f at distance d as quads about h across."""
    s = h / f.vox
    n = (np.array(f.a.shape) - 1) / s
    idx = [np.arange(int(k)) * s for k in n]
    G = np.stack(np.meshgrid(*idx, indexing="ij"), -1) * f.vox + f.org
    v = Field.at(f, G).astype(np.float32) - d
    g = vdb.FloatGrid(10.0)
    g.copyFromArray(v)
    g.transform = vdb.createLinearTransform(voxelSize=h)
    P, Q = g.convertToQuads(isovalue=0.0)
    return np.asarray(P, float) + f.org, np.asarray(Q, np.int64)
