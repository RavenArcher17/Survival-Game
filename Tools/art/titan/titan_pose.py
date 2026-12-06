# The Kneeling Titan's left arm thrust down into the ground (fungal 2.3: "one arm sunk to the shoulder"), for
# titan_finish.py (imported from it; also runs alone in Blender to draw clay pictures of the result).
#   blender -b -P titan_pose.py -- <in_textured.glb> <out dir>
# Works on a welded bmesh in the game frame (Unreal cm at 35 m, +X the way it faces, Unreal Y = -Blender Y, bottom 0).
# The arm (grown over the mesh from the fingertips, within a radius of its chain, its surface facing away from the chain:
# not the ribs it was pressed to) swings forward about the shoulder and straightens at the elbow into one line down to
# the ground ahead of the knee, the forearm drawn out so the wrist goes under. Where it had grown onto the ribs and the
# knee it tears away: the faces stretched across the gap are dropped and both holes closed with flat patches (their
# texture a plain stone spot, PATCH_UV). Its end under the bottom is cut off there (buried; keeps the bounds).
import bmesh, math
import numpy as np
from mathutils import Vector, Matrix, Quaternion

# The chain (shoulder, elbow, wrist, fingertips) and its radius at each, measured off the mesh (arm_probe*.py).
CHAIN = np.array([[300, -770, 2150], [20, -800, 1120], [500, -480, 350], [1200, -420, 200]], float)
RADII = np.array([380, 330, 230, 260], float) * 1.3
# Where the straightened arm points: a spot 1 m under the ground ahead of and outside the left knee.
AIM = np.array([900.0, -1150.0, -100.0])
STRETCH = 1.4


def smooth(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0.0, 1.0)
    return t * t * (3 - 2 * t)


def chain_coords(P):
    """Distance to the chain, arc length along it (cm from the shoulder), the radius there, the nearest chain point."""
    cum = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(CHAIN, axis=0), axis=1))])
    bd = np.full(len(P), 1e9); ba = np.zeros(len(P)); br = np.zeros(len(P)); bq = np.zeros_like(P)
    for i in range(len(CHAIN) - 1):
        a, b = CHAIN[i], CHAIN[i + 1]
        ab = b - a
        t = np.clip(((P - a) @ ab) / (ab @ ab), 0, 1)
        q = a + t[:, None] * ab
        d = np.linalg.norm(P - q, axis=1)
        k = d < bd
        bd[k] = d[k]; ba[k] = cum[i] + t[k] * (cum[i + 1] - cum[i]); br[k] = RADII[i] + t[k] * (RADII[i + 1] - RADII[i]); bq[k] = q[k]
    return bd, ba, br, bq, cum


def arc_rot(a, b):
    a = Vector(a).normalized(); b = Vector(b).normalized()
    return a.rotation_difference(b).to_matrix()


def pose_left_arm(bm, log=print):
    """Moves the arm in bm (game frame, welded). Returns the faces made to close the torn holes, and where the arm's
    line goes into the ground (its axis 1 m over the bottom: the low side's ground)."""
    bm.verts.ensure_lookup_table(); bm.faces.ensure_lookup_table()
    bm.normal_update()
    P = np.array([v.co[:] for v in bm.verts])
    N = np.array([v.normal[:] for v in bm.verts])
    d, a, r, q, cum = chain_coords(P)
    radial = P - q
    radial /= np.maximum(np.linalg.norm(radial, axis=1), 1e-6)[:, None]
    facing = (N * radial).sum(1)
    ok = (d <= r) & (a >= 120) & (facing > -0.05)
    seed = int(np.argmin(np.linalg.norm(P - CHAIN[3], axis=1) + (~ok) * 1e9))
    region = np.zeros(len(P), bool)
    region[seed] = True
    stack = [seed]
    while stack:
        v = bm.verts[stack.pop()]
        for e in v.link_edges:
            w = e.other_vert(v).index
            if not region[w] and ok[w]:
                region[w] = True
                stack.append(w)
    log(f"POSE arm region {int(region.sum())} verts")
    S, E, W = CHAIN[0], CHAIN[1], CHAIN[2]
    Lu, Lf = cum[1], cum[2] - cum[1]
    u1 = AIM - S
    u1 /= np.linalg.norm(u1)
    Ru = np.array(arc_rot(E - S, u1))
    Rf = np.array(arc_rot(W - E, u1))
    E1 = S + Ru @ (E - S)
    idx = np.where(region)[0]
    p = P[idx]; ai = a[idx]
    Tu = S + (p - S) @ Ru.T
    qf = (p - E) @ Rf.T
    along = qf @ u1
    we = smooth(Lu - 300, Lu + 300, ai)
    qf = qf + u1[None, :] * ((STRETCH - 1) * np.maximum(along, 0) * we)[:, None]
    Tf = E1 + qf
    fk = Tu * (1 - we)[:, None] + Tf * we[:, None]
    ws = smooth(120, 700, ai)
    newp = p * (1 - ws)[:, None] + fk * ws[:, None]
    old_len = {e.index: e.calc_length() for e in bm.edges}
    for k, i in enumerate(idx):
        bm.verts[i].co = Vector(newp[k])
    log(f"POSE elbow {E1[0]:.0f} {E1[1]:.0f} {E1[2]:.0f}; wrist {(E1 + u1 * Lf * STRETCH)[2]:.0f} high")
    # Tear: faces stretched across the gap (an edge 2.2 times its old length and over 60 cm) go.
    bm.edges.ensure_lookup_table()
    bad = set()
    for e in bm.edges:
        L0 = old_len[e.index]
        L1 = e.calc_length()
        if L1 > 60 and L1 > 2.2 * max(L0, 1e-3):
            for f in e.link_faces:
                bad.add(f)
    bmesh.ops.delete(bm, geom=list(bad), context="FACES_ONLY")
    # Buried: the arm's end under the bottom cut off there (what lay wholly under it goes; the rest is pressed onto it),
    # so the bounds stay the statue's own.
    for v in bm.verts:
        if v.co.z < 0:
            v.co.z = 0.0
    under = [f for f in bm.faces if all(v.co.z <= 0.5 for v in f.verts)]
    bmesh.ops.delete(bm, geom=under, context="FACES_ONLY")
    bmesh.ops.delete(bm, geom=[e for e in bm.edges if not e.link_faces], context="EDGES")
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context="VERTS")
    border = [e for e in bm.edges if len(e.link_faces) == 1]
    log(f"POSE tore {len(bad)} faces, cut {len(under)} under the bottom; {len(border)} border edges to close")
    made = bmesh.ops.holes_fill(bm, edges=border, sides=0)["faces"]
    tri = bmesh.ops.triangulate(bm, faces=made, quad_method="BEAUTY", ngon_method="BEAUTY")["faces"]
    bmesh.ops.recalc_face_normals(bm, faces=tri)
    left = [e for e in bm.edges if len(e.link_faces) == 1]
    if left:
        # (a loop that touches itself defeats holes_fill: those get a beauty triangle fill of their own edges)
        more = bmesh.ops.triangle_fill(bm, use_beauty=True, use_dissolve=False, edges=left)["geom"]
        more = [g for g in more if isinstance(g, bmesh.types.BMFace)]
        bmesh.ops.recalc_face_normals(bm, faces=more)
        tri = list(tri) + more
        left = [e for e in bm.edges if len(e.link_faces) == 1]
        log(f"POSE {len(more)} more faces close the awkward holes; {len(left)} border edges left open")
    # Scraps the tear and the cut left (bits of the old hand and forearm skin not grown into the arm): every piece but
    # the body itself goes.
    bm.faces.ensure_lookup_table()
    seen, pieces = set(), []
    for f0 in bm.faces:
        if f0.index in seen:
            continue
        piece, stack = [], [f0]
        seen.add(f0.index)
        while stack:
            f = stack.pop()
            piece.append(f)
            for e in f.edges:
                for g in e.link_faces:
                    if g.index not in seen:
                        seen.add(g.index)
                        stack.append(g)
        pieces.append(piece)
    pieces.sort(key=len, reverse=True)
    scraps = [f for piece in pieces[1:] for f in piece]
    log(f"POSE dropped {len(pieces) - 1} scraps ({len(scraps)} faces)")
    keep = set(tri) - set(scraps)
    bmesh.ops.delete(bm, geom=scraps, context="FACES")
    tri = [f for f in keep if f.is_valid]
    entry = S + u1 * ((S[2] - 100.0) / -u1[2])
    log(f"POSE arm goes in at {entry[0]:.0f} {entry[1]:.0f}")
    return tri, entry


if __name__ == "__main__":
    import bpy, sys, os
    argv = sys.argv[sys.argv.index("--") + 1:]
    src, outdir = argv[0], argv[1]
    os.makedirs(outdir, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=src)
    o = [o for o in bpy.context.scene.objects if o.type == "MESH"][0]
    me = o.data
    me.transform(o.matrix_world); o.matrix_world = Matrix.Identity(4)
    me.transform(Matrix.Rotation(math.radians(180), 4, "Z"))
    co = np.array([v.co[:] for v in me.vertices]); lo, hi = co.min(0), co.max(0)
    me.transform(Matrix.Translation(Vector((-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -lo[2]))))
    s = 3500.0 / (hi[2] - lo[2])
    bm = bmesh.new(); bm.from_mesh(me)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
    bm.transform(Matrix.Diagonal((s, -s, s, 1.0)))
    bmesh.ops.reverse_faces(bm, faces=bm.faces)
    made = set(pose_left_arm(bm)[0])
    me2 = bpy.data.meshes.new("t"); bm.to_mesh(me2)
    ob = bpy.data.objects.new("t", me2); bpy.context.scene.collection.objects.link(ob); bpy.data.objects.remove(o)
    for poly in me2.polygons:
        poly.use_smooth = True
    attr = me2.color_attributes.new("c", "FLOAT_COLOR", "CORNER")
    bm2 = bmesh.new(); bm2.from_mesh(me2)
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.color_type = "SINGLE"
    scene.display.shading.show_cavity = True
    scene.render.resolution_x = scene.render.resolution_y = 600
    scene.world = bpy.data.worlds.new("w")
    # A ground plane at 100 cm (the low side's ground over the sunk bottom).
    bpy.ops.mesh.primitive_plane_add(size=8000, location=(0, 0, 100))
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam")); scene.collection.objects.link(cam); scene.camera = cam
    cam.data.lens = 50; cam.data.clip_end = 100000
    views = [("fl", (0, 0, 1500), (0.8, -0.6, 0.15), 9500), ("left", (0, 0, 1500), (0.05, -1, 0.1), 9500),
             ("front", (0, 0, 1500), (1, 0.05, 0.1), 9500), ("bl", (0, 0, 1500), (-0.7, -0.7, 0.3), 9500),
             ("flank", (0, -800, 1400), (0.25, -1, 0.15), 4500), ("entry", (600, -900, 600), (0.9, -0.5, 0.35), 4000)]
    for name, cc, dv, dist in views:
        c = Vector(cc)
        cam.location = c + Vector(dv).normalized() * dist
        cam.rotation_euler = (c - cam.location).to_track_quat("-Z", "Y").to_euler()
        scene.render.filepath = os.path.join(outdir, f"pose_{name}.png")
        bpy.ops.render.render(write_still=True)
