# Blender (headless): rig a humanoid body ourselves when Mixamo's auto-rigger won't ("Unknown error while generating
# motion" on arms held tight to a coat, a robe or a ribcage). A skeleton Mixamo made for another boss (the donor: its
# bone names, its axes, its T-pose) is refitted to this body from the same eight markers the Mixamo page takes, the skin
# is weighted by Blender's bone heat on a closed remeshed copy, and the result is written the way a Creature Pack
# download is, so survivor_build.py makes the game FBX with the donor's clips:
#   blender -b -P local_rig.py -- <model.fbx> <donor rigged.fbx> <donor clip.fbx> <page.obj> <out dir>
#       chin=cx,cy groin=cx,cy wrists=cx,cy,cx,cy elbows=cx,cy,cx,cy knees=cx,cy,cx,cy [remesh=0.012]
#   -> <out dir>/rigged.fbx (body in its own pose, weighted) and <out dir>/rest.fbx (its T-pose: the donor's bone
#      directions at this body's bone lengths); then
#   blender -b -P survivor_build.py -- <out>/rigged.fbx <model.fbx> <donor anims dir> --out <game.fbx> --rest-from <out>/rest.fbx
# Markers are Mixamo marker-canvas pixels (690 x 500, the page copy <page.obj> fitted the way the page fits it): the
# numbers read off the canvas rows for a Mixamo try carry over. Left and right come from where they fall (the body's
# right is -X), not from the order given.
# Every bone's own-pose axes are the donor's T-pose axes swung onto this body's bone, so the move to the T-pose (and so
# every clip) bends each bone and never twists it.
import bpy, sys
import numpy as np
from mathutils import Vector, Matrix

args = sys.argv[sys.argv.index("--") + 1:]
pos = [a for a in args if "=" not in a]
opt = dict(a.split("=", 1) for a in args if "=" in a)
model, donor_rig, donor_clip, page_obj, out_dir = pos[:5]
remesh = float(opt.get("remesh", "0.012"))
nums = lambda k: [float(x) for x in opt[k].split(",")]


def imported(fn):
    before = set(bpy.data.objects)
    fn()
    return [o for o in bpy.data.objects if o not in before]


bpy.ops.wm.read_factory_settings(use_empty=True)
# The donor's T-pose (its clips' rest skeleton) and its own-pose rig (the armature that gets refitted).
objs = imported(lambda: bpy.ops.import_scene.fbx(filepath=donor_clip, automatic_bone_orientation=False))
tarm = next(o for o in objs if o.type == "ARMATURE")
TPOSE = {b.name: b.matrix_local.copy() for b in tarm.data.bones}
for o in objs:
    bpy.data.objects.remove(o)
for a in list(bpy.data.actions):
    bpy.data.actions.remove(a)
objs = imported(lambda: bpy.ops.import_scene.fbx(filepath=donor_rig, automatic_bone_orientation=False))
arm = next(o for o in objs if o.type == "ARMATURE")
for o in objs:
    if o.type == "MESH":
        bpy.data.objects.remove(o)
DOWN = {b.name: b.matrix_local.copy() for b in arm.data.bones}   # the donor in its own pose
NAMES = [b.name for b in arm.data.bones]                          # parents before children
PARENT = {b.name: (b.parent.name if b.parent else None) for b in arm.data.bones}
Mi = arm.matrix_world.inverted()
pre = "mixamorig:"

# The body, in metres, feet at 0, facing -Y.
body = next(o for o in imported(lambda: bpy.ops.import_scene.fbx(filepath=model)) if o.type == "MESH")
V = np.array([body.matrix_world @ v.co for v in body.data.vertices])
Z0 = V[:, 2].min()
H = V[:, 2].max() - Z0

# The page copy's box sets how the marker canvas maps back to metres.
px, pz = [], []
for line in open(page_obj):
    if line.startswith("v "):
        p = line.split()
        px.append(float(p[1]))
        pz.append(float(p[3]))
w, h = max(px) - min(px), max(pz) - min(pz)
ppm = 487.0 / max(w, h)
xc, zmin, feet = (max(px) + min(px)) * 0.5, min(pz), 249.5 + h * ppm * 0.5


def ymid(x, z, r=None):
    """Depth of the body at (x, z): halfway through it, front to back."""
    r = r or 0.035 * H
    for k in (1.0, 2.0, 4.0):
        m = (np.abs(V[:, 0] - x) < r * k) & (np.abs(V[:, 2] - z) < r * k)
        if m.sum() >= 5:
            ys = V[m, 1]
            return float((np.percentile(ys, 10) + np.percentile(ys, 90)) * 0.5)
    return float(np.median(V[:, 1]))


def at(cx, cy):
    x, z = xc + (cx - 345.0) / ppm, zmin + (feet - cy) / ppm
    return Vector((x, ymid(x, z), z))


def pair(k):
    v = nums(k)
    a, b = at(v[0], v[1]), at(v[2], v[3])
    return (a, b) if a.x < b.x else (b, a)   # (right, left): the body's right is -X


chin, groin = at(*nums("chin")), at(*nums("groin"))
wR, wL = pair("wrists")
eR, eL = pair("elbows")
kR, kL = pair("knees")

# Joints in metres (world). The eight markers fix the limbs; the spine, shoulders, hips and feet follow body proportions.
J = {}
hips = Vector((groin.x, groin.y, groin.z + 0.03 * H))
neck_z = chin.z - 0.055 * H
neck = Vector((chin.x, ymid(chin.x, neck_z), neck_z))
J["Hips"] = hips
for n, t in (("Spine", 0.18), ("Spine1", 0.42), ("Spine2", 0.66)):
    p = hips.lerp(neck, t)
    J[n] = Vector((p.x, ymid(p.x, p.z), p.z))
J["Neck"] = neck
J["Head"] = Vector((chin.x, ymid(chin.x, chin.z), chin.z + 0.01 * H))
m = (np.abs(V[:, 0] - chin.x) < 0.08 * H) & (V[:, 2] > chin.z)
J["HeadTop_End"] = Vector((chin.x, J["Head"].y, float(V[m, 2].max()) if m.sum() else chin.z + 0.12 * H))
for side, s, e, wr, kn in (("Right", -1.0, eR, wR, kR), ("Left", 1.0, eL, wL, kL)):
    sp2 = J["Spine2"]
    J[side + "Shoulder"] = Vector((sp2.x + s * 0.03 * H, neck.y, neck_z - 0.025 * H))
    ax = sp2.x + s * max(0.08 * H, min(abs(e.x - sp2.x), 0.15 * H))
    J[side + "Arm"] = Vector((ax, ymid(ax, neck_z - 0.04 * H), neck_z - 0.04 * H))
    J[side + "ForeArm"], J[side + "Hand"] = e, wr
    J[side + "UpLeg"] = Vector((hips.x + (kn.x - hips.x) * 0.8, hips.y, hips.z - 0.04 * H))
    J[side + "Leg"] = kn
    ank = Vector((kn.x, ymid(kn.x, Z0 + 0.045 * H), Z0 + 0.045 * H))
    J[side + "Foot"] = ank
    J[side + "ToeBase"] = ank + Vector((0.0, -0.055 * H, -0.03 * H))
    J[side + "Toe_End"] = J[side + "ToeBase"] + Vector((0.0, -0.035 * H, 0.0))

# Everything in the armature's own space from here (Mixamo's centimetres under a turned, scaled object).
HEAD = {}
for n in NAMES:
    short = n[len(pre):] if n.startswith(pre) else n
    if short in J:
        HEAD[n] = Mi @ J[short]
CHAIN = {"Hips": "Spine", "Spine": "Spine1", "Spine1": "Spine2", "Spine2": "Neck", "Neck": "Head", "Head": "HeadTop_End"}
for side in ("Left", "Right"):
    CHAIN.update({side + "Shoulder": side + "Arm", side + "Arm": side + "ForeArm", side + "ForeArm": side + "Hand",
                  side + "UpLeg": side + "Leg", side + "Leg": side + "Foot", side + "Foot": side + "ToeBase",
                  side + "ToeBase": side + "Toe_End"})
    for f in ("Thumb", "Index", "Middle", "Ring", "Pinky"):
        for i in (1, 2, 3):
            CHAIN[f"{side}Hand{f}{i}"] = f"{side}Hand{f}{i + 1}"
CHILD = {pre + k: pre + v for k, v in CHAIN.items()}
ydir = lambda m: Vector(m.col[1][:3]).normalized()
DIR = {}
for n in NAMES:   # this body's direction for each bone placed by the markers
    c = CHILD.get(n)
    if n in HEAD and c in HEAD:
        DIR[n] = (HEAD[c] - HEAD[n]).normalized()
DIR[pre + "RightHand"] = (HEAD[pre + "RightHand"] - HEAD[pre + "RightForeArm"]).normalized()
DIR[pre + "LeftHand"] = (HEAD[pre + "LeftHand"] - HEAD[pre + "LeftForeArm"]).normalized()
# The rest (fingers, chain ends) from the donor's own pose: its offset from the parent, swung with the parent and
# scaled by how much longer this body's parent bone is.
hn, nn = pre + "Head", pre + "Hips"
sc = (HEAD[hn] - HEAD[nn]).length / max(1e-6, (DOWN[hn].translation - DOWN[nn].translation).length)
for n in NAMES:
    p = PARENT[n]
    if n in HEAD or p is None:
        continue
    pd = ydir(DOWN[p])
    sw = pd.rotation_difference(DIR.get(p, pd)).to_matrix()
    HEAD[n] = HEAD[p] + sw @ (DOWN[n].translation - DOWN[p].translation) * sc
    DIR.setdefault(n, (sw @ ydir(DOWN[n])).normalized())
LEN = {}
for n in NAMES:
    c = CHILD.get(n)
    if c in HEAD:
        DIR[n] = (HEAD[c] - HEAD[n]).normalized()
        LEN[n] = (HEAD[c] - HEAD[n]).length
    else:
        p = PARENT[n]
        LEN[n] = max(LEN.get(p, 1.0) * 0.5, 1e-3)
        DIR.setdefault(n, DIR.get(p, Vector((0, 1, 0))))


def frame(rot, head, length):
    m = rot.to_4x4()
    m.translation = head
    return m, length


# Own pose: the donor's T-pose axes swung onto this body's bones.
OWN = {}
for n in NAMES:
    rt = TPOSE[n].to_3x3().normalized()
    OWN[n] = frame(ydir(TPOSE[n]).rotation_difference(DIR[n]).to_matrix() @ rt, HEAD[n], LEN[n])
# T-pose: the donor's directions, this body's distances (hips stay where they are).
THEAD = {}
for n in NAMES:
    p = PARENT[n]
    if p is None:
        THEAD[n] = HEAD[n].copy()
    else:
        d = TPOSE[n].translation - TPOSE[p].translation
        THEAD[n] = THEAD[p] + (d.normalized() * (HEAD[n] - HEAD[p]).length if d.length > 1e-6 else Vector())
TP = {n: frame(TPOSE[n].to_3x3().normalized(), THEAD[n], LEN[n]) for n in NAMES}


def set_bones(ob, frames):
    bpy.context.view_layer.objects.active = ob
    bpy.ops.object.mode_set(mode="EDIT")
    for n in NAMES:
        eb = ob.data.edit_bones[n]
        eb.use_connect = False
    for n in NAMES:
        eb = ob.data.edit_bones[n]
        m, length = frames[n]
        eb.matrix = m
        eb.length = length
    bpy.ops.object.mode_set(mode="OBJECT")


set_bones(arm, OWN)
for n in NAMES:   # chain ends hold no skin (Mixamo's don't either)
    if n not in CHILD:
        arm.data.bones[n].use_deform = False

# The skinned copy: a closed voxel remesh of the body (bone heat needs one solid), thinned.
bpy.ops.object.select_all(action="DESELECT")
body.select_set(True)
bpy.context.view_layer.objects.active = body
bpy.ops.object.duplicate()
proxy = bpy.context.active_object
proxy.name = "Body"
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
rm = proxy.modifiers.new("vox", "REMESH")
rm.mode, rm.voxel_size, rm.adaptivity = "VOXEL", H * remesh, 0.0
bpy.ops.object.modifier_apply(modifier="vox")
# Loose bits (shards floating round the hands) make the bone-heat solve fail for the whole body: the skinned copy keeps
# its big pieces; the full mesh's loose bits take the weights of the surface nearest them in survivor_build.
import bmesh
bm = bmesh.new()
bm.from_mesh(proxy.data)
bm.verts.ensure_lookup_table()
seen, parts = set(), []
for v in bm.verts:
    if v in seen:
        continue
    part, stack = [], [v]
    seen.add(v)
    while stack:
        x = stack.pop()
        part.append(x)
        for e in x.link_edges:
            y = e.other_vert(x)
            if y not in seen:
                seen.add(y)
                stack.append(y)
    parts.append(part)
big = max(len(p) for p in parts)
bmesh.ops.delete(bm, geom=[x for p in parts if len(p) < big * 0.05 for x in p], context="VERTS")
bm.to_mesh(proxy.data)
bm.free()
dec = proxy.modifiers.new("dec", "DECIMATE")
dec.ratio = min(1.0, 12000.0 / max(1, len(proxy.data.polygons)))
bpy.ops.object.modifier_apply(modifier="dec")
proxy.data.materials.clear()
bpy.data.objects.remove(body)
bpy.ops.object.select_all(action="DESELECT")
proxy.select_set(True)
arm.select_set(True)
bpy.context.view_layer.objects.active = arm
bpy.ops.object.parent_set(type="ARMATURE_AUTO")
wsum = np.zeros(len(proxy.data.vertices))
for v in proxy.data.vertices:
    wsum[v.index] = sum(g.weight for g in v.groups)
# Whatever bone heat left bare (a failed solve leaves the whole body bare) takes its two nearest bones, by the distance
# to each bone's segment.
bare = np.nonzero(wsum <= 1e-6)[0]
if len(bare):
    mw = arm.matrix_world
    segs = [(b.name, mw @ b.head_local, mw @ b.tail_local) for b in arm.data.bones if b.use_deform]
    A = np.array([s[1] for s in segs])
    Bv = np.array([s[2] for s in segs])
    P = np.array([proxy.matrix_world @ proxy.data.vertices[i].co for i in bare])
    D = Bv - A
    t = np.clip(np.einsum("pk,bk->pb", P, D) - np.einsum("bk,bk->b", A, D)[None, :], 0, None) / np.maximum(np.einsum("bk,bk->b", D, D), 1e-9)[None, :]
    t = np.clip(t, 0.0, 1.0)
    near = A[None, :, :] + t[:, :, None] * D[None, :, :]
    dist = np.linalg.norm(P[:, None, :] - near, axis=2)
    groups = {s[0]: (proxy.vertex_groups.get(s[0]) or proxy.vertex_groups.new(name=s[0])) for s in segs}
    for row, vi in enumerate(bare):
        o = np.argsort(dist[row])[:2]
        wts = 1.0 / np.maximum(dist[row, o], 1e-4) ** 2
        wts /= wts.sum()
        for j, wt in zip(o, wts):
            groups[segs[j][0]].add([int(vi)], float(wt), "REPLACE")
    print(f"local rig: {len(bare)} verts bone heat left bare took their nearest bones")
print(f"local rig: {len(NAMES)} bones, skin {len(proxy.data.vertices)} verts, unweighted {(wsum <= 1e-6).sum()}, "
      f"H {H:.2f} m, hands R {J['RightHand'].x:.2f} L {J['LeftHand'].x:.2f}")

import os
os.makedirs(out_dir, exist_ok=True)
fbx = dict(use_selection=True, add_leaf_bones=False, bake_anim=False, primary_bone_axis="Y", secondary_bone_axis="X",
           armature_nodetype="NULL", use_armature_deform_only=False)
bpy.ops.object.select_all(action="DESELECT")
arm.select_set(True)
proxy.select_set(True)
bpy.ops.export_scene.fbx(filepath=os.path.join(out_dir, "rigged.fbx"), object_types={"ARMATURE", "MESH"}, **fbx)
# The T-pose skeleton alone (survivor_build --rest-from).
bpy.ops.object.select_all(action="DESELECT")
tp = arm.copy()
tp.data = arm.data.copy()
bpy.context.scene.collection.objects.link(tp)
set_bones(tp, TP)
bpy.ops.object.select_all(action="DESELECT")
tp.select_set(True)
bpy.ops.export_scene.fbx(filepath=os.path.join(out_dir, "rest.fbx"), object_types={"ARMATURE"}, **fbx)
print("wrote", os.path.join(out_dir, "rigged.fbx"), "and rest.fbx")
