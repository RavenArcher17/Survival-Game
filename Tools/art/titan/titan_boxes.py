# Blender (headless): fit the Kneeling Titan's collision boxes to its mesh, one box per "bone" given by hand (a segment
# along a limb, the torso, the cap), and draw them over the mesh to check.
#   blender -b -P titan_boxes.py -- <body.glb> <bones.json> <out dir> [--height 3500] [--lo 4] [--hi 96] [--plates plates.json]
#     [--plate-off 10]
# (the body without its gill plates: titan_finish.py --body.) --plates (titan_finish.py --plates: each plate's sections,
# inner and outer edge, in the game frame) fits thin boxes to the plates, each flat in the plate's own plane (its Y the
# plate's facing, as thick as the plate), so a climber stands on them and can't walk through: each plate cut along its
# curve into the longest boxes that stand no more than --plate-off cm (default 10) off it anywhere (and leave no more of
# it bare), its root in at least three (plate_box, plate_boxes below).
# Those rows: { centre x, y, z, half x, y, z, X axis x, y, z, Y axis x, y, z } (Unreal: FRotationMatrix::MakeFromXY).
# Frame: Unreal cm in the mesh's own frame at the game height (x, -y, z of the model; bottom at 0), as titan_finish.py.
# Each vertex goes to its nearest bone; a bone's box is the lo..hi percentile of its vertices in the bone's own frame
# (X along the bone, Y level and across it, Z the third axis: Unreal's FRotator of the bone's direction, roll 0).
# Prints one row per box for the code: { centre x, y, z, half x, y, z, pitch, yaw }.
import bpy, bmesh, sys, math, json, os
import numpy as np
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index("--") + 1:]
src, bones_path, outdir = argv[0], argv[1], argv[2]
opts = {"--height": "3500", "--lo": "4", "--hi": "96"}
for i in range(3, len(argv) - 1, 2):
    opts[argv[i]] = argv[i + 1]
H, PLO, PHI = float(opts["--height"]), float(opts["--lo"]), float(opts["--hi"])
os.makedirs(outdir, exist_ok=True)
bones = json.load(open(bones_path))

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
o = [o for o in bpy.context.scene.objects if o.type == "MESH"][0]
bm = bmesh.new()
bm.from_mesh(o.data)
bm.transform(o.matrix_world)
zs = [v.co.z for v in bm.verts]
s = H / (max(zs) - min(zs))
bm.transform(Matrix.Diagonal((s, -s, s, 1.0)))
bmesh.ops.reverse_faces(bm, faces=bm.faces)
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.5)
P = np.array([v.co[:] for v in bm.verts])

def frame(p0, p1):
    d = np.array(p1, float) - np.array(p0, float)
    yaw = math.atan2(d[1], d[0])
    pitch = math.atan2(d[2], math.hypot(d[0], d[1]))
    X = np.array([math.cos(pitch) * math.cos(yaw), math.cos(pitch) * math.sin(yaw), math.sin(pitch)])
    Y = np.array([-math.sin(yaw), math.cos(yaw), 0.0])
    Z = np.array([-math.sin(pitch) * math.cos(yaw), -math.sin(pitch) * math.sin(yaw), math.cos(pitch)])
    return X, Y, Z, math.degrees(pitch), math.degrees(yaw)

def seg_dist(p, a, b):
    ab = b - a
    t = np.clip(((p - a) @ ab) / (ab @ ab), 0, 1)
    return np.linalg.norm(p - (a + t[:, None] * ab), axis=1)

A = [np.array(b["a"], float) for b in bones]
B = [np.array(b["b"], float) for b in bones]
dist = np.stack([seg_dist(P, a, b) for a, b in zip(A, B)], 1)
owner = dist.argmin(1)
rows, made = [], []
for k, b in enumerate(bones):
    pts = P[owner == k]
    X, Y, Z, pitch, yaw = frame(A[k], B[k])
    if len(pts) < 20:
        print("BONE", b["name"], "has", len(pts), "vertices: skipped")
        continue
    lx, ly, lz = pts @ X, pts @ Y, pts @ Z
    plo, phi = b.get("lo", PLO), b.get("hi", PHI)
    lo = np.array([np.percentile(lx, plo), np.percentile(ly, plo), np.percentile(lz, plo)])
    hi = np.array([np.percentile(lx, phi), np.percentile(ly, phi), np.percentile(lz, phi)])
    # (optional per-bone trims: "grow" adds cm to every half size; "shrink" scales the half sizes across the bone (Y, Z)
    # about the box's middle, for a round part whose square box stood out at its corners: the cap)
    g = b.get("grow", 0.0)
    lo -= g
    hi += g
    c_local = (lo + hi) / 2
    half = (hi - lo) / 2
    sh = b.get("shrink", 1.0)
    half[1] *= sh
    half[2] *= sh
    c = X * c_local[0] + Y * c_local[1] + Z * c_local[2]
    print(f"BONE {b['name']}: {len(pts)} verts, centre {c[0]:.0f} {c[1]:.0f} {c[2]:.0f} half {half[0]:.0f} {half[1]:.0f} {half[2]:.0f} pitch {pitch:.1f} yaw {yaw:.1f}")
    rows.append(f"{{ {c[0]:.0f}.f, {c[1]:.0f}.f, {c[2]:.0f}.f, {half[0]:.0f}.f, {half[1]:.0f}.f, {half[2]:.0f}.f, {pitch:.1f}f, {yaw:.1f}f }}")
    made.append((c, half, X, Y, Z))
print("BOXROWS " + ", ".join(rows))
def plate_off(G, poly):
    """How far each 2D point of G stands off the polygon poly (0 inside)."""
    A, B = poly, np.roll(poly, -1, 0)
    yi, yj = A[:, 1][None], B[:, 1][None]
    xi, xj = A[:, 0][None], B[:, 0][None]
    px, py = G[:, 0][:, None], G[:, 1][:, None]
    dy = np.where(yj - yi == 0, 1e-9, yj - yi)
    inside = (((yi > py) != (yj > py)) & (px < (xj - xi) * (py - yi) / dy + xi)).sum(1) % 2 == 1
    AB = (B - A)[None]
    AP = G[:, None, :] - A[None]
    tt = np.clip((AP * AB).sum(-1) / np.maximum((AB * AB).sum(-1), 1e-9), 0, 1)
    d = np.sqrt(((AP - tt[..., None] * AB) ** 2).sum(-1)).min(1)
    return np.where(inside, 0.0, d)


def plate_box(inner, outer, a, b, NPv, t, limit):
    """The box over a plate from section a to section b: flat in the plate's plane (its Y the plate's facing, as thick as
    the plate), its ends square across the plate at the middles of those two sections (the next box carries on from the
    same line: no gap and no step at the joint; at the plate's own two ends pulled in until it stands no more than the
    limit past the slanted end), its sides halfway between where the plate's edges run nearest and farthest in that
    stretch (so a plate widening or bending under it leaves it standing off by half the change, and bare by the other
    half). Tried along a few directions, the best kept. Returns (worst cm, off cm, bare cm, centre, half, X, Y): off = a
    point of the box off the plate, bare = a point of the plate in the stretch off the box."""
    n = len(inner)
    Y = NPv / np.linalg.norm(NPv)
    m0, m1 = (inner[a] + outer[a]) / 2, (inner[b] + outer[b]) / 2
    X0 = m1 - m0
    X0 = X0 - Y * (X0 @ Y)
    X0 /= np.linalg.norm(X0)
    Z0 = np.cross(X0, Y)
    a0, b0 = max(0, a - 1), min(n - 1, b + 1)
    ring = np.concatenate([inner[a0:b0 + 1], outer[a0:b0 + 1][::-1]])
    c0 = (m0 + m1) / 2
    best = None
    for ang in np.radians(np.arange(-12, 12.1, 2.0)):
        X = X0 * math.cos(ang) + Z0 * math.sin(ang)
        Z = np.cross(X, Y)
        poly = np.stack([(ring - c0) @ X, (ring - c0) @ Z], 1)
        P, Q = poly, np.roll(poly, -1, 0)
        xm0, xm1 = (m0 - c0) @ X, (m1 - c0) @ X
        if xm1 - xm0 < 10:
            continue
        # how far in the box's ends may go at the plate's own ends: to the end section's inmost point
        xi0 = max((inner[a] - c0) @ X, (outer[a] - c0) @ X) if a == 0 else xm0
        xi1 = min((inner[b] - c0) @ X, (outer[b] - c0) @ X) if b == n - 1 else xm1
        for f in (0.0, 0.25, 0.5, 0.75, 1.0):
            x0 = xm0 + (max(xi0, xm0) - xm0) * f
            x1 = xm1 + (min(xi1, xm1) - xm1) * f
            if x1 - x0 < 10:
                break
            xs = np.linspace(x0, x1, max(2, int((x1 - x0) / 3) + 1))
            lo_z, hi_z = [], []
            for x in xs:
                s = (P[:, 0] - x) * (Q[:, 0] - x) <= 0
                dx = Q[s, 0] - P[s, 0]
                safe = np.where(np.abs(dx) < 1e-9, 1.0, dx)
                zz = P[s, 1] + (Q[s, 1] - P[s, 1]) * np.where(np.abs(dx) < 1e-9, 0.0, (x - P[s, 0]) / safe)
                if len(zz):
                    lo_z.append(zz.min())
                    hi_z.append(zz.max())
            if len(lo_z) < 2:
                break
            lo_z, hi_z = np.array(lo_z), np.array(hi_z)
            zl, zh = (lo_z.min() + lo_z.max()) / 2, (hi_z.min() + hi_z.max()) / 2
            if zh - zl < 20:
                break
            gx = np.linspace(x0, x1, max(2, int((x1 - x0) / 3) + 1))
            gz = np.linspace(lo_z.min(), hi_z.max(), max(2, int((hi_z.max() - lo_z.min()) / 3) + 1))
            G = np.stack(np.meshgrid(gx, gz, indexing="ij"), -1).reshape(-1, 2)
            dpl = plate_off(G, poly)
            inbox = (G[:, 1] >= zl) & (G[:, 1] <= zh)
            off = float(dpl[inbox].max()) if inbox.any() else 0.0
            onpl = dpl <= 0
            bare = float((np.maximum(zl - G[onpl, 1], 0) + np.maximum(G[onpl, 1] - zh, 0)).max()) if onpl.any() else 0.0
            if off <= limit or f == 1.0:
                worst = max(off, bare)
                if best is None or worst < best[0]:
                    cx, cz = (x0 + x1) / 2, (zl + zh) / 2
                    best = (worst, off, bare, c0 + X * cx + Z * cz, np.array([(x1 - x0) / 2, t / 2, (zh - zl) / 2]), X, Y)
                break
    return best


def plate_boxes(pl, limit):
    """A plate cut into the longest boxes along it that stand no more than limit cm off it (and leave no more of it bare),
    greedily from its root; its root (sections 0..peel) in at least three. Returns (first, last section, plate_box) rows
    (sections counted on the halved spacing)."""
    NPv = np.array(pl["np"], float)
    t = pl["thick"]
    sm = np.array(pl["samples"], float)
    # (a section halfway between each two, so a short box can end mid-way where the plate bends or widens fast)
    sm = np.concatenate([np.stack([sm[:-1], (sm[:-1] + sm[1:]) / 2], 1).reshape(-1, sm.shape[1]), sm[-1:]])
    inner, outer = sm[:, :3], sm[:, 3:]
    n = len(sm)
    segs, a = [], 0
    while a < n - 1:
        b = a + 1
        cur = plate_box(inner, outer, a, b, NPv, t, limit)
        while b < n - 1:
            nxt = plate_box(inner, outer, a, b + 1, NPv, t, limit)
            if nxt is None or nxt[0] > limit:
                break
            b, cur = b + 1, nxt
        if cur is not None:
            segs.append((a, b, cur))
        a = b
    peel = max(1, min(2 * int(pl["peel"]), n - 1))
    while sum(1 for s in segs if s[0] < peel) < 3:
        root = [i for i, s in enumerate(segs) if s[0] < peel and s[1] - s[0] >= 2]
        if not root:
            break
        k = max(root, key=lambda i: segs[i][1] - segs[i][0])
        a, b, _ = segs[k]
        m = (a + b) // 2
        segs[k:k + 1] = [(a, m, plate_box(inner, outer, a, m, NPv, t, limit)), (m, b, plate_box(inner, outer, m, b, NPv, t, limit))]
    return segs


plate_rows, plate_made = [], []
if "--plates" in opts:
    LIMIT = float(opts.get("--plate-off", "10"))
    for pi, pl in enumerate(json.load(open(opts["--plates"]))):
        segs = plate_boxes(pl, LIMIT)
        print(f"PLATE {pi}: {len(segs)} boxes ({sum(1 for s in segs if s[0] < 2 * int(pl['peel']))} on the root), "
              f"off the plate at worst {max(s[2][1] for s in segs):.1f} cm, bare at worst {max(s[2][2] for s in segs):.1f} cm")
        for a, b, (worst, off, bare, c, hf, X, Y) in segs:
            Z = np.cross(X, Y)
            plate_rows.append(f"{{ {c[0]:.0f}.f, {c[1]:.0f}.f, {c[2]:.0f}.f, {hf[0]:.0f}.f, {hf[1]:.0f}.f, {hf[2]:.0f}.f, "
                              f"{X[0]:.3f}f, {X[1]:.3f}f, {X[2]:.3f}f, {Y[0]:.3f}f, {Y[1]:.3f}f, {Y[2]:.3f}f }}")
            plate_made.append((c, hf, X, Y, Z))
    print(f"PLATEBOXES {len(plate_rows)}")
    open(os.path.join(outdir, "plateboxes.txt"), "w").write(",\n".join(plate_rows) + "\n")

open(os.path.join(outdir, "boxes.txt"), "w").write(",\n".join(rows) + "\n")

# Draw: the mesh in grey, each box as a wireframe.
me = bpy.data.meshes.new("titan")
bm.to_mesh(me)
ob = bpy.data.objects.new("titan", me)
bpy.context.scene.collection.objects.link(ob)
bpy.data.objects.remove(o)
for c, half, X, Y, Z in made + plate_made:
    bpy.ops.mesh.primitive_cube_add(size=2)
    cube = bpy.context.active_object
    m = Matrix(((X[0] * half[0], Y[0] * half[1], Z[0] * half[2], c[0]),
                (X[1] * half[0], Y[1] * half[1], Z[1] * half[2], c[1]),
                (X[2] * half[0], Y[2] * half[1], Z[2] * half[2], c[2]),
                (0, 0, 0, 1)))
    cube.matrix_world = m
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    mod = cube.modifiers.new("w", "WIREFRAME")
    mod.thickness = 12
    cube.color = (1, 0.2, 0.1, 1)
scene = bpy.context.scene
scene.render.engine = "BLENDER_WORKBENCH"
scene.display.shading.light = "STUDIO"
scene.display.shading.color_type = "OBJECT"
ob.color = (0.75, 0.75, 0.75, 1)
scene.render.resolution_x = scene.render.resolution_y = 700
scene.world = bpy.data.worlds.new("w")
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam")); scene.collection.objects.link(cam); scene.camera = cam
cam.data.type = "ORTHO"
cam.data.ortho_scale = 4200
cam.data.clip_end = 100000
mid = Vector((0, 0, 1750))
for name, d in [("side", Vector((0, -1, 0))), ("front", Vector((1, 0, 0))), ("top", Vector((0.001, 0, 1))), ("back3q", Vector((-0.7, 0.7, 0.35))), ("front3q", Vector((0.7, -0.7, 0.35)))]:
    cam.location = mid + d.normalized() * 8000
    cam.rotation_euler = (mid - cam.location).to_track_quat("-Z", "Y").to_euler()
    scene.render.filepath = os.path.join(outdir, f"boxes_{name}.png")
    bpy.ops.render.render(write_still=True)
print("rendered", outdir)
