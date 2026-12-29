"""The cloth textures without their large blotches (they showed as a pattern every 9 cm): each picture over its own
blurred self, times its mean. The large variation comes from the material's own slow map instead. Writes tex/T_*_BC.png
in place (from tex/orig)."""
import bpy, os, shutil, numpy as np
D = "C:/Dev/WildreachArt/Tailor/tex/"; os.makedirs(D + "orig", exist_ok=True)
for n in ("T_Linen", "T_Shroud", "T_Silk", "T_Leather", "T_HammeredBronze", "T_HammeredCopper", "T_HammeredIron", "T_Rope", "T_QuiltedWool"):
    p = D + n + "_BC.png"; q = D + "orig/" + n + "_BC.png"
    if not os.path.exists(q):
        shutil.copy(p, q)
    im = bpy.data.images.load(q); w, h = im.size; a = np.array(im.pixels[:], np.float32).reshape(h, w, 4); c = a[..., :3]
    fx, fy = np.meshgrid(np.fft.fftfreq(w) * w, np.fft.fftfreq(h) * h); k = np.exp(-(fx ** 2 + fy ** 2) / (2 * 7.0 ** 2))
    lo = np.stack([np.real(np.fft.ifft2(np.fft.fft2(c[..., i]) * k)) for i in range(3)], -1); a[..., :3] = np.clip(c / np.maximum(lo, 0.02) * c.mean((0, 1)), 0, 1)
    o = bpy.data.images.new("o", w, h); o.pixels.foreach_set(a.ravel()); o.filepath_raw = p; o.file_format = "PNG"; o.save(); print("FLAT", n, c.mean((0, 1)).round(2))
