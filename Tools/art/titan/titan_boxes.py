# Blender (headless): fit the Kneeling Titan's collision boxes to its mesh, one box per "bone" given by hand (a segment
# along a limb, the torso, the cap), and draw them over the mesh to check.
#   blender -b -P titan_boxes.py -- <body.glb> <bones.json> <out dir> [--height 3500] [--lo 4] [--hi 96] [--plates plates.json]
# (the body without its gill plates: titan_finish.py --body.) --plates (titan_finish.py --plates: each plate's sections,
# inner and outer edge, in the game frame) fits thin boxes to the plates: their roots in two, their sprung ends in one,
# each box flat in the plate's own plane (its Y the plate's facing), so a climber stands on them and can't walk through.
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
plate_rows, plate_made = [], []
if "--plates" in opts:
    for pl in json.load(open(opts["--plates"])):
        NPv = np.array(pl["np"], float)
        t = pl["thick"]
        sm = np.array(pl["samples"], float)
        inner, outer = sm[:, :3], sm[:, 3:]
        peel = max(1, min(int(pl["peel"]), len(sm)))
        half = max(2, peel // 2)
        segs = [(0, min(half + 1, peel)), (min(half, peel - 1), peel)] if peel >= 4 else [(0, peel)]
        if peel < len(sm):
            segs.append((max(0, peel - 1), len(sm)))
        for a, b in segs:
            if b - a < 2:
                continue
            pts = np.concatenate([inner[a:b] + NPv * t / 2, inner[a:b] - NPv * t / 2, outer[a:b] + NPv * t / 2, outer[a:b] - NPv * t / 2])
            mid0, mid1 = (inner[a] + outer[a]) / 2, (inner[b - 1] + outer[b - 1]) / 2
            X = mid1 - mid0
            X = X - NPv * (X @ NPv)
            X /= np.linalg.norm(X)
            Y = NPv / np.linalg.norm(NPv)
            Z = np.cross(X, Y)
            c0 = pts.mean(0)
            lx, ly, lz = (pts - c0) @ X, (pts - c0) @ Y, (pts - c0) @ Z
            lo_ = np.array([lx.min(), ly.min(), lz.min()]); hi_ = np.array([lx.max(), ly.max(), lz.max()])
            cl = (lo_ + hi_) / 2
            hf = (hi_ - lo_) / 2
            c = c0 + X * cl[0] + Y * cl[1] + Z * cl[2]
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
