# The Kneeling Titan's left arm thrust down into the ground (fungal 2.3: "one arm sunk to the shoulder"), for
# titan_finish.py (imported from it; also runs alone in Blender to draw clay pictures of the result).
#   blender -b -P titan_pose.py -- <in_textured.glb> <out dir>
# Works on a welded bmesh in the game frame (Unreal cm at 35 m, +X the way it faces, Unreal Y = -Blender Y, bottom 0).
# The arm (grown over the mesh from the fingertips, within a radius of its chain, its surface facing away from the chain:
# not the ribs it was pressed to) swings forward about the shoulder and straightens at the elbow into one line down to
# the ground ahead of the knee, the forearm drawn out so the wrist goes under. Where it had grown onto the ribs and the
# knee it tears away: the faces stretched across the gap are dropped and both holes closed (pose_left_arm), then broken
# into rough hollows of fractured stone (break_patches); close_holes shuts anything left open. Its end under the bottom
# is cut off there (buried; keeps the bounds).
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
    # (a vertex of the region nearly all of whose neighbours are not, or the other way round, follows its neighbours:
    # one left behind or dragged along stood out of the shoulder as a thin flap)
    for _ in range(3):
        flip = []
        for v in bm.verts:
            nb = [e.other_vert(v).index for e in v.link_edges]
            if not nb:
                continue
            frac = sum(region[i] for i in nb) / len(nb)
            if region[v.index] and frac < 0.34:
                flip.append((v.index, False))
            elif not region[v.index] and frac > 0.66 and a[v.index] >= 120:
                flip.append((v.index, True))
        for i, val in flip:
            region[i] = val
    # Thin tongues of the region round the shoulder (a strip of the arm's skin draped over the ribs: eased in by the swing
    # it stood off them as a fin): what an opening of three rings takes away is cut out, the hole closed with the rest.
    nbrs = [[e.other_vert(v).index for e in v.link_edges] for v in bm.verts]
    shoulder = a < 900
    er = region.copy()
    for _ in range(3):
        er = np.array([er[i] and (not shoulder[i] or all(er[j] for j in nbrs[i])) for i in range(len(er))])
    op = er.copy()
    for _ in range(3):
        op = np.array([op[i] or (region[i] and any(op[j] for j in nbrs[i])) for i in range(len(op))])
    tongue = region & ~op & shoulder
    region &= ~tongue
    log(f"POSE arm region {int(region.sum())} verts ({int(tongue.sum())} in thin tongues cut out)")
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
    tongue_faces = {f for i in np.where(tongue)[0] for f in bm.verts[int(i)].link_faces}
    bmesh.ops.delete(bm, geom=list(tongue_faces), context="FACES_ONLY")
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
    # Folds and fins round the shoulder (where the swing eased in, a face turned over against its neighbours, or a sliver
    # stood out of the ribs): they go too, and their holes are closed with the rest.
    near = set(int(i) for i in np.where(d <= r + 300)[0])
    folds = drop_folds(bm, lambda f: any(v.index in near for v in f.verts))
    # Thin sheets left standing (a strip of the arm's skin that had grown onto the ribs, now a fin): a face with the
    # surface's other side within 20 cm behind it goes.
    from mathutils.bvhtree import BVHTree
    bm.normal_update()
    tree = BVHTree.FromBMesh(bm)
    sheet = []
    for f in bm.faces:
        if not any(v.index in near for v in f.verts):
            continue
        c = f.calc_center_median()
        hit = tree.ray_cast(c - f.normal * 0.5, -f.normal, 20.0)
        if hit[0] is not None and hit[2] != f.index:
            sheet.append(f)
    bmesh.ops.delete(bm, geom=sheet, context="FACES_ONLY")
    log(f"POSE dropped {folds} folded or sliver faces round the shoulder, {len(sheet)} faces of thin sheets")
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
    # (each hole fanned from its middle: a beauty triangulation of a crooked outline stood fins out of the ribs)
    tris0 = [f for f in made if len(f.verts) == 3]
    tri = bmesh.ops.poke(bm, faces=[f for f in made if len(f.verts) > 3])["faces"] + tris0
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



def _folded(f):
    """A face turned over against a neighbour (their facings over 120 degrees apart), or a long sliver (over 70 cm, under
    15 cm across: a strip of skin the swing drew out)."""
    f.normal_update()
    L = [e.calc_length() for e in f.edges]
    if max(L) > 70 and 2 * f.calc_area() / max(L) < 15:
        return True
    for e in f.edges:
        for g in e.link_faces:
            if g is not f and f.normal.dot(g.normal) < -0.5:
                return True
    return False


def drop_folds(bm, keep_if, rounds=3):
    """Deletes folded faces (and slivers) for which keep_if(face) holds, a few rounds (a fold's neighbour can be one too)."""
    total = 0
    for _ in range(rounds):
        bm.normal_update()
        bad = [f for f in bm.faces if keep_if(f) and _folded(f)]
        if not bad:
            break
        bmesh.ops.delete(bm, geom=bad, context="FACES_ONLY")
        total += len(bad)
    bmesh.ops.delete(bm, geom=[e for e in bm.edges if not e.link_faces], context="EDGES")
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context="VERTS")
    return total


def _hash(i, k):
    return (math.sin(i * 12.9898 + k * 78.233) * 43758.5453) % 1.0


def break_patches(bm, faces, log=print):
    """The flat patches over the torn holes rebuilt as broken stone: each patch's outline kept (it meets the body there),
    its inside stepped down in rings toward its middle (recessed up to 55 cm, a fifth of its size), every ring point chipped
    deeper by its own amount, so the break reads as a rough hollow of fractured faces (drawn flat-shaded). Returns the
    faces (to draw as patches) and each patch's outline, middle, facing and size (for the cracks running into it)."""
    faces = [f for f in faces if f.is_valid]
    fset = set(faces)
    groups, seen = [], set()
    for f0 in faces:
        if f0 in seen:
            continue
        g, stack = [], [f0]
        seen.add(f0)
        while stack:
            f = stack.pop()
            g.append(f)
            for e in f.edges:
                for h in e.link_faces:
                    if h in fset and h not in seen:
                        seen.add(h)
                        stack.append(h)
        groups.append(g)
    made, info, rebuilt = [], [], 0
    for gi, g in enumerate(groups):
        gset = set(g)
        outline = list({e for f in g for e in f.edges if sum(1 for h in e.link_faces if h in gset) == 1})
        nbr = {}
        for e in outline:
            a, b = e.verts
            nbr.setdefault(a, []).append(b)
            nbr.setdefault(b, []).append(a)
        area_n = Vector()
        for f in g:
            area_n += f.normal * f.calc_area()
        if not outline or any(len(v) != 2 for v in nbr.values()) or area_n.length < 1e-6:
            made += g
            continue
        start = outline[0].verts[0]
        loop, prev, cur = [start], None, start
        while len(loop) <= len(nbr):
            nxt = nbr[cur][0] if nbr[cur][0] is not prev else nbr[cur][1]
            if nxt is start:
                break
            loop.append(nxt)
            prev, cur = cur, nxt
        if len(loop) != len(nbr) or len(loop) < 4:
            made += g
            continue
        n = area_n.normalized()
        C = sum((v.co for v in loop), Vector()) / len(loop)
        R = sum((v.co - C).length for v in loop) / len(loop)
        K = max(2, min(7, round(R / 45)))
        recess = min(55.0, 0.22 * R)
        bmesh.ops.delete(bm, geom=g, context="FACES_ONLY")
        rings = [loop]
        for k in range(1, K):
            t = k / K
            ring = []
            for i, v in enumerate(loop):
                chip = _hash(gi * 131 + i, k) ** 2 * 0.35 * recess
                ring.append(bm.verts.new(v.co.lerp(C, t) - n * (recess * math.sin(math.pi / 2 * t) ** 0.8 + chip)))
            rings.append(ring)
        centre = bm.verts.new(C - n * recess * 1.05)
        m = len(loop)
        new = []
        for a, b in zip(rings[:-1], rings[1:]):
            for i in range(m):
                j = (i + 1) % m
                new.append(bm.faces.new((a[i], a[j], b[j], b[i])))
        for i in range(m):
            new.append(bm.faces.new((rings[-1][i], rings[-1][(i + 1) % m], centre)))
        new[0].normal_update()
        if new[0].normal.dot(n) < 0:
            bmesh.ops.reverse_faces(bm, faces=new)
        tris = bmesh.ops.triangulate(bm, faces=new, quad_method="BEAUTY", ngon_method="BEAUTY")["faces"]
        made += tris
        rebuilt += 1
        info.append(([v.co.copy() for v in loop], C.copy(), n.copy(), R))
    log(f"POSE {rebuilt} of {len(groups)} patches broken into rough hollows")
    return made, info


def close_holes(bm, log=print):
    """Any hole left in the surface closed (holes_fill, then a beauty triangle fill for a loop that touches itself)."""
    made = []
    for attempt in range(3):
        border = [e for e in bm.edges if len(e.link_faces) == 1]
        if not border:
            break
        new = bmesh.ops.holes_fill(bm, edges=border, sides=0)["faces"]
        if not new:
            new = [g for g in bmesh.ops.triangle_fill(bm, use_beauty=True, use_dissolve=False, edges=border)["geom"] if isinstance(g, bmesh.types.BMFace)]
        if not new:
            break
        new = bmesh.ops.triangulate(bm, faces=new, quad_method="BEAUTY", ngon_method="BEAUTY")["faces"]
        bmesh.ops.recalc_face_normals(bm, faces=new)
        made += new
    left = [e for e in bm.edges if len(e.link_faces) == 1]
    wild = [e for e in bm.edges if len(e.link_faces) > 2]
    log(f"POSE closed {len(made)} faces of small holes; {len(left)} border edges open, {len(wild)} edges with 3+ faces")
    return made, left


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
