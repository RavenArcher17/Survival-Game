# Blender (headless): cut thin strands that hang off a creature's body (the image model's tack tassels, cords and drool)
# and paint over a strap colour it laid across the hide.
#   blender -b -P trim_strands.py -- <model_textured.glb> <out_textured.glb> [--thin 0.022] [--zone z0,z1]
#       [--keep-rear 0.15] [--repaint r,g,b] [--tolerance 0.2] [--magenta] [--preview out.png]
# A strand is where the mesh is thinner than --thin (a share of the height), measured straight through from each vertex
# against its normal, inside --zone (shares of the height: below the back, above the hooves) and not in the rear
# --keep-rear of the body's length (the tail, as thin as a tassel). What is left hanging free of the body after the
# strands go (a tassel's knot, a cord's end) goes too. --repaint: texels within --tolerance of that colour (sRGB 0-1)
# take the colour of the hide round them; --magenta takes every texel bluer than it is green and much redder (pink
# and violet straps on a tan hide, whose colours run red > green > blue), whatever its shade. Rig the output as the original was rigged (Dromad: rig_quadruped.py --head
# -x --front-wrist 0.11, then anim_creature.py --build heavy --attack ram --swing-foot level --with-mesh).
import bpy, bmesh, sys
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

args = sys.argv[sys.argv.index("--") + 1:]
src, out = args[0], args[1]


def opt(name, default):
    return type(default)(args[args.index(name) + 1]) if name in args else default


thin = opt("--thin", 0.022)
zone = [float(v) for v in opt("--zone", "0.12,0.62").split(",")]
keep_rear = opt("--keep-rear", 0.15)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
me = next(o for o in bpy.context.scene.objects if o.type == "MESH")
me.data.transform(me.matrix_world)
me.matrix_world.identity()
bm = bmesh.new()
bm.from_mesh(me.data)
bm.verts.ensure_lookup_table()
bm.faces.ensure_lookup_table()
co = np.array([v.co[:] for v in bm.verts])
lo, hi = co.min(0), co.max(0)
H = hi[2] - lo[2]
# the body's long axis: the wider of x and y; its rear end is the end with less mass above the knees (the head end
# carries the neck): the tail is kept by skipping the far rear --keep-rear of the length on both ends' guess below
ax = 0 if (hi[0] - lo[0]) >= (hi[1] - lo[1]) else 1
tree = BVHTree.FromBMesh(bm)


def thickness(v):
    n = v.normal
    if n.length < 1e-6:
        return 1e9
    o = v.co - n * (H * 1e-3)
    hit = tree.ray_cast(o, -n, H)
    return (hit[3] + H * 1e-3) if hit[0] is not None else 1e9


# which end is the rear: the head end has the higher mass (the neck and head) near the top
top = co[:, 2] > lo[2] + 0.6 * H
mid = (lo[ax] + hi[ax]) / 2
rear_sign = -1.0 if co[top, ax].mean() > mid else 1.0
rear_lim = (lo[ax] + keep_rear * (hi[ax] - lo[ax])) if rear_sign < 0 else (hi[ax] - keep_rear * (hi[ax] - lo[ax]))
strand = set()
for v in bm.verts:
    z = (v.co.z - lo[2]) / H
    if not (zone[0] <= z <= zone[1]):
        continue
    if (rear_sign < 0 and v.co[ax] < rear_lim) or (rear_sign > 0 and v.co[ax] > rear_lim):
        continue
    if thickness(v) < thin * H:
        strand.add(v)
print(f"strands: {len(strand)} of {len(bm.verts)} vertices thinner than {thin:.3f} of the height")
bmesh.ops.delete(bm, geom=list(strand), context="VERTS")
# pieces left floating (a tassel's knot): keep only what joins the biggest piece (vertices at one place count as one: a
# glTF mesh is split at its UV seams)
bm.verts.ensure_lookup_table()
eps = H * 1e-4
key = lambda v: tuple(np.round(np.array(v.co) / eps).astype(np.int64))
at = {}
for v in bm.verts:
    at.setdefault(key(v), []).append(v)
seen, parts = set(), []
for v in bm.verts:
    if v in seen:
        continue
    part, st = [], [v]
    seen.add(v)
    while st:
        x = st.pop()
        part.append(x)
        for y in [e.other_vert(x) for e in x.link_edges] + at[key(x)]:
            if y not in seen:
                seen.add(y)
                st.append(y)
    parts.append(part)
parts.sort(key=len, reverse=True)
loose = [v for p in parts[1:] if len(p) < 0.02 * len(parts[0]) for v in p]
print(f"loose: {len(loose)} vertices in {sum(1 for p in parts[1:] if len(p) < 0.02 * len(parts[0]))} pieces")
bmesh.ops.delete(bm, geom=loose, context="VERTS")
bm.to_mesh(me.data)
bm.free()

if "--repaint" in args or "--magenta" in args:
    img = next(n.image for m in me.data.materials if m and m.use_nodes for n in m.node_tree.nodes if n.type == "TEX_IMAGE" and n.image)
    w, h = img.size
    px = np.array(img.pixels[:], dtype=np.float32).reshape(h, w, 4)
    rgb = px[..., :3]
    if "--magenta" in args:
        left = (rgb[..., 2] > rgb[..., 1] - 0.02) & (rgb[..., 0] > rgb[..., 1] + 0.1)
    else:
        want = np.array([float(x) for x in opt("--repaint", "0,0,0").split(",")])
        left = np.linalg.norm(rgb - want, axis=-1) < opt("--tolerance", 0.2)
    print(f"repaint: {left.mean() * 100:.1f}% of the texture is the strap colour")
    fill = rgb.copy()
    for _ in range(96):  # grow the hide's colour inward, a ring at a time
        if not left.any():
            break
        acc = np.zeros_like(fill)
        cnt = np.zeros(left.shape, np.float32)
        for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1), (2, 0), (-2, 0), (0, 2), (0, -2)):
            ok = ~np.roll(np.roll(left, dy, 0), dx, 1)
            acc += np.roll(np.roll(fill, dy, 0), dx, 1) * ok[..., None]
            cnt += ok
        grow = left & (cnt > 0)
        fill[grow] = acc[grow] / cnt[grow][:, None]
        left &= ~grow
    px[..., :3] = fill
    img.pixels[:] = px.ravel()
    img.update()
    img.pack()

if "--preview" in args:
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.color_type = "TEXTURE"
    scene.render.resolution_x, scene.render.resolution_y = 800, 600
    scene.world = bpy.data.worlds.new("w")
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    scene.collection.objects.link(cam)
    scene.camera = cam
    c = Vector(((lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2))
    for i, d in enumerate([Vector((0, -1, 0.15)), Vector((0.8, -0.7, 0.3)), Vector((-0.8, 0.7, 0.3))]):
        cam.location = c + d.normalized() * 2.4 * H
        cam.rotation_euler = (c - cam.location).to_track_quat("-Z", "Y").to_euler()
        scene.render.filepath = opt("--preview", "").replace(".png", f"_{i}.png")
        bpy.ops.render.render(write_still=True)

bpy.ops.export_scene.gltf(filepath=out, export_format="GLB")
print("wrote", out)
