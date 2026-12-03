// What the round island's underground layers share (Tools/terrain/crystal_content.mjs, fungal_content.mjs): moving an
// Old Island cave network into its outline under the round island's lands.
//   makeLayer(opts) -> { P, turnAt, rot, normYaw, T, zAt, hallMove, inHall, Gn, GnS, GnTrue, Go, GoS, limitGrade, check,
//                        extras, bearing, inOutline }
// The map: old (x, y) to the island's (X, Y) in polar terms round the island's middle: old x across to a radius
// (xa -> rA, xb -> rB, straight), old y along to a bearing (ya -> thA, ys -> thS, yb -> thB, two straight pieces). With
// rA > rB and thA > thS > thB it is a turn, never a mirror (opts.check: the caller says which hand it wants).
// Halls move whole (their size, shape and contents, turned by the map's rotation at them); everything else follows the
// map point by point, blending into its nearest hall's own move within opts.blend m of the hall, so tubes still meet.
// Heights: depth under the old ground (both grounds smoothed over ~400 m) kept from the island's ground, compressed past
// opts.compressFrom m (opts.compressK a metre), then pushed down by the caller's checks (extras).
import fs from "fs";
import path from "path";
import zlib from "zlib";
import { fileURLToPath } from "url";

export const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
export const read = (p) => JSON.parse(fs.readFileSync(path.join(root, p), "utf8"));
export const r1 = (v) => Math.round(v * 10) / 10, r2 = (v) => Math.round(v * 100) / 100;
export const DEG = Math.PI / 180;
export const rot = (dx, dy, deg) => { const c = Math.cos(deg * DEG), s = Math.sin(deg * DEG); return [dx * c - dy * s, dx * s + dy * c]; };
export const normYaw = (y) => Math.round(((y % 360) + 540) % 360 - 180);
export const bearing = (X, Y) => ((Math.atan2(X, -Y) / DEG) + 360) % 360;

export function heightfield(json, file) {
	const HF = json.heightfield, N = HF.samples;
	let B = fs.readFileSync(path.join(root, "Data/lands", file));
	if (HF.compressed === "zlib") B = zlib.inflateSync(B);
	const s = (i, j) => { i = Math.max(0, Math.min(N - 1, i)); j = Math.max(0, Math.min(N - 1, j)); const k = j * N + i; return ((B[k * 2] | (B[k * 2 + 1] << 8)) - HF.offset) / HF.unitsPerMetre; };
	return (x, y) => { const fx = (x - HF.x0) / HF.step, fy = (y - HF.y0) / HF.step, i = Math.floor(fx), j = Math.floor(fy), tx = fx - i, ty = fy - j; return s(i, j) * (1 - tx) * (1 - ty) + s(i + 1, j) * tx * (1 - ty) + s(i, j + 1) * (1 - tx) * ty + s(i + 1, j + 1) * tx * ty; };
}

// A way out's last stretch, where the tube's floor is within its height + 3 m of its mouth's (the ground there), as ramp
// points [x, y, z, open] for round_ground.mjs: a trench open to the sky down to where the ground is clear over the tube's
// roof (under a ground 2 m over the floor no body walked out; at 9 m the trench's end wall cut into a 8.4 m tube's roof).
// end: the mouth's end (the last point unless given); only the run of points from the mouth inward.
export const exitTrench = (t, end) => {
	if (!t) return [];
	const pts = end === 0 ? [...t.pts] : [...t.pts].reverse(), z0 = pts[0][2], open = 2 * (t.r || 4) + 3, out = [];
	for (const p of pts) { if (p[2] <= z0 - (open - 0.5)) break; out.push([p[0], p[1], p[2], r1(open)]); }
	return out;
};

// What a run grew from the ground (an extension up to it, a stair's top pinned to it) kept for the next: its trench is cut
// into the ground that run measures, so measured again it grew shorter each time. Kept while the end it grew from is where
// it was (within 1 m); prev: the cuts file's "ext", key: the tube's id.
export const keptGrowth = (prev, key, anchor) => { const g = prev && prev.ext && prev.ext[key]; return g && Math.hypot(g.anchor[0] - anchor[0], g.anchor[1] - anchor[1], (g.anchor[2] ?? 0) - (anchor[2] ?? 0)) < 1 ? g : null; };

export function inPoly([x, y], o) {
	let c = false;
	for (let i = 0, j = o.length - 1; i < o.length; j = i++) if ((o[i][1] > y) !== (o[j][1] > y) && x < (o[j][0] - o[i][0]) * (y - o[i][1]) / (o[j][1] - o[i][1]) + o[i][0]) c = !c;
	return c;
}

// A tube's floor smoothed along it (its ends held) until no stretch is steeper than maxDeg: where a push meets a tube the
// map bent it (G4-J3 to 29 degrees); the stretched tubes have room to spread the drop.
export function limitGrade(pts, maxDeg = 22) {
	const lim = Math.tan(maxDeg * DEG), n = pts.length;
	if (n < 3) return pts;
	const z = pts.map((p) => p[2]), d = pts.map((p, i) => (i ? Math.hypot(p[0] - pts[i - 1][0], p[1] - pts[i - 1][1]) : 0));
	for (let pass = 0; pass < 400; pass++) {
		let worst = 0;
		for (let i = 1; i < n; i++) if (d[i] > 0.3) worst = Math.max(worst, Math.abs(z[i] - z[i - 1]) / d[i]);
		if (worst <= lim) break;
		for (let i = 1; i < n - 1; i++) z[i] = (z[i - 1] + 2 * z[i] + z[i + 1]) / 4;
	}
	return pts.map((p, i) => [p[0], p[1], z[i]]);
}

export function makeLayer(o) {
	const ISLAND = read("Data/lands/island.json");
	const Go = heightfield(read(o.oldLand), o.oldBin), Gn = heightfield(ISLAND, "island_ground.bin");
	// The previous run's cuts: the island's ground there is ours, not the ground to measure from.
	const PREV = fs.existsSync(o.cutsFile) ? JSON.parse(fs.readFileSync(o.cutsFile, "utf8")) : null;
	const lines = PREV ? [PREV.gorge, ...(PREV.trenches || [])].filter(Boolean) : [];
	const cutAt = (X, Y) => {
		if (!PREV) return false;
		// (a hole only hides the ground, its height stays: no need; a bowl is eased out over 80 m past its radius)
		for (const b of PREV.bowls || []) if (Math.hypot(X - b[0], Y - b[1]) < b[2] + 85) return true;
		for (const g of lines) for (let i = 1; i < g.pts.length; i++) { const [ax, ay] = g.pts[i - 1], [bx, by] = g.pts[i], L2 = (bx - ax) ** 2 + (by - ay) ** 2 || 1, t = Math.max(0, Math.min(1, ((X - ax) * (bx - ax) + (Y - ay) * (by - ay)) / L2)); if (Math.hypot(X - ax - t * (bx - ax), Y - ay - t * (by - ay)) < g.half + g.wallOut + 10) return true; }
		return false;
	};
	// smoothed grounds over ~400 m: a regional surface, so things near each other keep the heights they were laid at
	// against each other (at ~100 m the old Severance's own floor bent the passages round it to 30 degrees)
	const ring = []; for (let dy = -4; dy <= 4; dy++) for (let dx = -4; dx <= 4; dx++) ring.push([dx * 100, dy * 100]);
	const GoS = (x, y) => ring.reduce((t, [dx, dy]) => t + Go(x + dx, y + dy), 0) / ring.length;
	const GnS = (X, Y) => { let t = 0, n = 0; for (const [dx, dy] of ring) { if (cutAt(X + dx, Y + dy)) continue; t += Gn(X + dx, Y + dy); n++; } return n ? t / n : Gn(X, Y); };
	const GnTrue = (X, Y) => (cutAt(X, Y) ? GnS(X, Y) : Gn(X, Y));
	const M = o.map;
	const thetaOf = (y) => (y <= M.ys ? M.thA + (y - M.ya) / (M.ys - M.ya) * (M.thS - M.thA) : M.thS + (y - M.ys) / (M.yb - M.ys) * (M.thB - M.thS));
	const rOf = (x) => M.rA + (x - M.xa) / (M.xb - M.xa) * (M.rB - M.rA);
	const P = (x, y) => { const th = thetaOf(y) * DEG, r = rOf(x); return [r * Math.sin(th), -r * Math.cos(th)]; };
	const turnAt = (x, y) => { const a = P(x - 1, y), b = P(x + 1, y); return Math.atan2(b[1] - a[1], b[0] - a[0]) / DEG; };
	// hand check: old +y must come out 90 degrees round from old +x (a turn)
	{ const a = P(M.xa, M.ya), bx = P(M.xa + 1, M.ya), by = P(M.xa, M.ya + 1); const cross = (bx[0] - a[0]) * (by[1] - a[1]) - (bx[1] - a[1]) * (by[0] - a[0]); if (cross <= 0) throw new Error("layer_map: the map is a mirror"); }
	const compress = (d) => (d <= o.compressFrom ? d : o.compressFrom + (d - o.compressFrom) * o.compressK);
	const extras = [];   // [X, Y, metres down, radius]
	const extraAt = (X, Y) => extras.reduce((m, [ex, ey, a, r]) => { const d = Math.hypot(X - ex, Y - ey); if (d >= r) return m; const t = d / r; return Math.max(m, a * (1 - t * t * (3 - 2 * t))); }, 0);
	// (opts.offset: one height offset for the whole network instead (its grades kept exactly; the Fungal caverns cross the
// Spine's flank, where depth under a ground that changes 100 m in 200 m bent their tubes to 70 degrees))
	const zAt = typeof o.offset === "number" ? (z, ax, ay) => { const [AX, AY] = P(ax, ay); return z + o.offset - extraAt(AX, AY); } : (z, ax, ay) => { const [AX, AY] = P(ax, ay); return GnS(AX, AY) - compress(GoS(ax, ay) - z) - extraAt(AX, AY); };
	const HALL = new Map(o.halls.map((h) => [h.id, h]));
	const outside = (h, x, y) => { const [u, v] = rot(x - h.x, y - h.y, -(h.yaw || 0)); const e = Math.hypot(u / h.rx, v / h.ry); return (e - 1) * Math.min(h.rx, h.ry); };
	// A hall that overlaps a bigger one (a cup under a dome, an alcove off a hall) moves with that one, as part of it:
	// the map stretches distances, so each moved by itself drifted 12-23 m off the tubes joining them (blended into the
	// bigger hall's frame).
	const parentOf = new Map();
	for (const h of o.halls) { let best = null; for (const q of o.halls) if (q !== h && Math.max(q.rx, q.ry) > Math.max(h.rx, h.ry) && outside(q, h.x, h.y) < Math.min(h.rx, h.ry) && (!best || Math.max(q.rx, q.ry) < Math.max(best.rx, best.ry))) best = q; if (best) parentOf.set(h, best); }
	// (and keeps its depth against the same ground: its floor and the tubes into it measured from the outer hall's middle)
	const zRef = (h) => { let r = h; while (parentOf.has(r)) r = parentOf.get(r); return r; };
	const hallFloor = (h) => zAt(h.floor, zRef(h).x, zRef(h).y);
	const hallMove = (h) => { const p = parentOf.get(h); if (p) { const m = hallMove(p), [dx, dy] = rot(h.x - p.x, h.y - p.y, m.t); return { X: m.X + dx, Y: m.Y + dy, t: m.t }; } const [X, Y] = P(h.x, h.y), t = turnAt(h.x, h.y); return { X, Y, t }; };
	const nearestHall = (x, y) => { let best = null; for (const h of o.halls) { const q = outside(h, x, y); if (!best || q < best.o) best = { h, o: q }; } return best; };
	const inHall = (h, x, y) => { const m = hallMove(h), [dx, dy] = rot(x - h.x, y - h.y, m.t); return [m.X + dx, m.Y + dy]; };
	const BLEND = o.blend ?? 25;
	const T = (x, y, z, hallId) => {
		const own = hallId ? HALL.get(hallId) : null;
		const nh = own ? { h: own, o: -1 } : nearestHall(x, y);
		const w = nh && nh.o < BLEND ? Math.min(1, Math.max(0, 1 - nh.o / BLEND)) : 0;
		const [mx, my] = P(x, y);
		if (w <= 0) return [mx, my, z === undefined ? undefined : zAt(z, x, y)];
		const [hx, hy] = inHall(nh.h, x, y), s = w * w * (3 - 2 * w);
		return [hx * s + mx * (1 - s), hy * s + my * (1 - s), z === undefined ? undefined : zAt(z, zRef(nh.h).x, zRef(nh.h).y) * s + zAt(z, x, y) * (1 - s)];
	};
	// The island's own caves (its land caves), for keeping clear of them: [x, y, z0, z1, r]
	const existing = [];
	for (const c of ISLAND.caves || []) for (const q of c.shapes || []) {
		if (q.k === "hall" && q.c) existing.push([q.c[0], q.c[1], q.c[2] - 2, q.c[2] + (q.h || 12) + 2, Math.max(...(Array.isArray(q.r) ? q.r : [q.r || 12]))]);
		if (q.p) for (const p of q.p) existing.push([p[0], p[1], p[2] - 2, p[2] + (p[4] || 5) + 2, p[3] || 3]);
	}
	for (const e of o.moreExisting || []) existing.push(e);
	return { P, turnAt, T, zAt, hallFloor, hallMove, inHall, HALL, Gn, GnS, GnTrue, Go, GoS, extras, existing, ISLAND, PREV };
}

// The checks: rock over every shape (cover m), room from the island's own caves (gap m). floorAt(X, Y): the lowest the
// ground is cut to there by the layer's own cuts (a gorge's floor), Infinity elsewhere. Returns dips [X, Y, down, r, what].
export function check(L, out, { cover = 6, gap = 12, exempt = new Set(), floorAt = () => Infinity } = {}) {
	const dips = [];
	const need = (X, Y, top, what, r) => { const g = Math.min(L.GnTrue(X, Y), floorAt(X, Y)); if (top > g - cover) dips.push([X, Y, top - (g - cover) + 1, r, what]); };
	const clash = (X, Y, z0, z1, r, what) => { for (const [ex, ey, e0, e1, er] of L.existing) { if (Math.hypot(X - ex, Y - ey) > r + er + gap) continue; if (z1 + gap > e0 && z0 - gap < e1) dips.push([X, Y, z1 - (e0 - gap) + 1, Math.max(r, er) + 60, what + " near a cave"]); } };
	for (const h of out.halls) {
		if (exempt.has(h.id) || h.open) continue;
		const top = h.floor + (h.h || 10);
		for (const [u, v] of [[0, 0], [0.8, 0], [-0.8, 0], [0, 0.8], [0, -0.8]]) { const [dx, dy] = rot(u * h.rx, v * h.ry, h.yaw || 0); need(h.x + dx, h.y + dy, top, h.id, Math.max(h.rx, h.ry) + 80); }
		clash(h.x, h.y, h.floor, top, Math.max(h.rx, h.ry), h.id);
	}
	for (const t of out.tubes) {
		if (exempt.has(t.id) || t.kind === "ramp" || t.open) continue;
		const up = t.kind === "passage" || t.kind === "crawl" || t.kind === "stair" ? (t.h || 2 * (t.r || 3)) : 1.55 * (t.r || 4);
		for (let i = 0; i < t.pts.length; i += 4) { const [X, Y, Z] = t.pts[i]; need(X, Y, Z + up, t.id, 90); clash(X, Y, Z, Z + up, t.r || t.w / 2 || 4, t.id); }
	}
	return dips;
}
