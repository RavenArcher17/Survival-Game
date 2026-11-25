// The Ancient forest and the Swamp moved onto the round island (slices 4 and 5; Raven 11-25: "start on any 2 slices that
// are above ground do them all the way through the same way we did the first couple"). Each was a land of its own on
// the Old Island's continent: the forest a runtime land (Data/forest.json, Data/lands/forest.json + forest_ground.bin),
// the swamp a landscape (Data/swamp.json; its heightfield isn't kept). Every old point is put in normalised terms,
// v across the land (0..1, between fixed edges) and u in from its coast (0 at the coast, 1 at the old land's inner edge,
// measured line by line from its zone grid, so every line's coast lands on the round island's coast), and lands at the
// same (v, u) of its wedge: v across the wedge's own span at that radius (from its outline), u over DEPTH m in from the
// coast. Past u = 1 is new ground down to the meadow (F6 / S6), as the Volcanic's and the Tundra's inner sub-zones.
//   (Each land's across span, S0..S1, leaves out its short lines: the forest's neck north of y 2,380, the swamp's
//   last columns under the cliff and its old coast's eastern bulge; stretched to the full depth they drew long streaks.)
//   Forest: its east coast to the coast, the Spine's foot (F5's west edge) inland; across north (0) .. south (1): a
//     turn with no mirror, so the north (the Streams and Falls) lies on the Desert side, the south (the Grovekin
//     villages, the crystal roots) on the Tundra side, by the Severance and the Crystal caves.
//   Swamp: turned a quarter. Its north estuary to the coast (the delta), its south inland (the frost neck is left out);
//     across west (the Crown's cliff foot, 0) .. east (its old coast, 1): the cliff runs along the Frozen tundra's
//     border, the old reed-flat coast along the Ocean shore's.
// Every place keeps its size; its position and its yaw follow the map (yaws turned by the local turn of the map).
//   node Tools/terrain/forest_swamp.mjs   -> Tools/terrain/forest_swamp_layout.json, Docs/design/forest_swamp_map.svg
import fs from "fs";
import path from "path";
import { fileURLToPath, pathToFileURL } from "url";
import * as RI from "./round_island.mjs";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
const read = (p) => JSON.parse(fs.readFileSync(path.join(root, p), "utf8"));
const { RAD, coastR, byId, bearingOf, pt, fbm, inPoly } = RI;
const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
const lerp = (a, b, t) => a + (b - a) * t;
const smooth = (a, b, x) => { const t = clamp((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); };
const COAST_IN = 40;

// ---- the old lands: zone grids, their lines' extents ---------------------------------------------------------------
const OLD = { forest: read("Data/forest.json"), swamp: read("Data/swamp.json") };
const gridOf = (Z) => ({ ...Z, rows: Z.rows.map((r) => (Array.isArray(r) ? r.join("") : String(r))) });
const LAND = {
	forest: {
		data: OLD.forest, grid: gridOf(OLD.forest.zones), land: /[12345h]/,
		// local (s across, t inward) from old (x, y) and back: s = y (north .. south), t = -x (the coast is east)
		local: (x, y) => [y, -x], world: (s, t) => [-t, s],
		S0: 2380, S1: 4720, across: null, DEPTH: +(process.env.FS_DEPTH_F || 3400), mid: 42.6, inset: [45, 45],
		letters: { 1: "F1", 2: "F2", 3: "F3", 4: "F4", 5: "F5", h: "F5" }, inner: "F6",
	},
	swamp: {
		data: OLD.swamp, grid: gridOf(OLD.swamp.zones), land: /[12345]/,
		// local: s = x (the cliff's foot, west .. the old coast, east), t = y (the estuary, north .. inland, south)
		local: (x, y) => [x, y], world: (s, t) => [s, t],
		S0: 640, S1: 2880, across: [400, 3150], DEPTH: +(process.env.FS_DEPTH_S || 3300), mid: 129.8, inset: [80, 45],   // (low side: the Weeping Wall, round_ground.mjs WALL_W; its old cliff foot lands at the wall's foot)
		letters: { 1: "S1", 2: "S2", 3: "S3", 4: "S4", 5: "S5" }, inner: "S6",
	},
};
for (const [id, L] of Object.entries(LAND)) {
	const G = L.grid, isLand = (c) => L.land.test(c);
	// Every grid cell's (s, t) of its centre; per line (a fixed s bucket of one cell) the coast's t (the first land cell
	// in from the sea) and the inner t (the last land cell).
	const cellS = (i, j) => L.local(G.x0 + (i + 0.5) * G.cell, G.y0 + (j + 0.5) * G.cell);
	const lines = new Map();
	for (let j = 0; j < G.height; j++) for (let i = 0; i < G.width; i++) {
		if (!isLand(G.rows[j][i])) continue;
		const [s, t] = cellS(i, j), k = Math.round(s / G.cell);
		const e = lines.get(k) || { tc: 1e9, ti: -1e9, n: 0 };
		e.tc = Math.min(e.tc, t); e.ti = Math.max(e.ti, t); e.n++;
		lines.set(k, e);
	}
	// Smoothed over ~6 cells, gaps filled from their neighbours.
	const k0 = Math.round(L.S0 / G.cell), k1 = Math.round(L.S1 / G.cell);
	const raw = [];
	for (let k = k0 - 8; k <= k1 + 8; k++) raw.push(lines.get(clamp(k, k0, k1)) || null);
	let last = null;
	for (let i = 0; i < raw.length; i++) { if (raw[i] && raw[i].n >= 3) last = raw[i]; else raw[i] = last; }
	last = null;
	for (let i = raw.length - 1; i >= 0; i--) { if (raw[i]) last = raw[i]; else raw[i] = last; }
	const sm = (key) => raw.map((_, i) => { let a = 0, n = 0; for (let d = -6; d <= 6; d++) { const e = raw[clamp(i + d, 0, raw.length - 1)]; a += e[key]; n++; } return a / n; });
	L.tcArr = sm("tc"); L.tiArr = sm("ti"); L.kFirst = k0 - 8;
	const at = (arr, s) => { const f = clamp(s / G.cell - L.kFirst, 0, arr.length - 1.001), i = Math.floor(f); return arr[i] + (arr[i + 1] - arr[i]) * (f - i); };
	L.tCoast = (s) => at(L.tcArr, clamp(s, L.S0, L.S1)) - G.cell * 0.5;
	L.tInner = (s) => at(L.tiArr, clamp(s, L.S0, L.S1)) + G.cell * 0.5;
	// And per depth line (a fixed t bucket) the land's two edges across it (its old coasts or cliff foot either side;
	// held inside L.across, which leaves out the forest's neck and the swamp's bits beyond its cliff and its coast):
	// each line's own edges land on the wedge's borders. (The swamp only: its cliff's foot lands on the Weeping Wall.
	// The forest's inner edge runs aslant, and per line both ways its map folded there; its edges across are near straight.)
	const tl = new Map();
	for (let j = 0; j < G.height; j++) for (let i = 0; i < G.width; i++) {
		if (!isLand(G.rows[j][i])) continue;
		const [s, t] = cellS(i, j), k = Math.round(t / G.cell), e = tl.get(k) || { lo: 1e9, hi: -1e9, n: 0 };
		e.lo = Math.min(e.lo, clamp(s, ...(L.across || [L.S0, L.S1]))); e.hi = Math.max(e.hi, clamp(s, ...(L.across || [L.S0, L.S1]))); e.n++;
		tl.set(k, e);
	}
	const tk = [...tl.keys()].filter((k) => tl.get(k).n >= 3), tk0 = Math.min(...tk), tk1 = Math.max(...tk), rawT = [];
	for (let k = tk0; k <= tk1; k++) rawT.push(tl.get(k) && tl.get(k).n >= 3 ? tl.get(k) : null);
	last = null;
	for (let i = 0; i < rawT.length; i++) { if (rawT[i]) last = rawT[i]; else rawT[i] = last; }
	const smT = (key) => rawT.map((_, i) => { let a = 0, n = 0; for (let d = -6; d <= 6; d++) { a += rawT[clamp(i + d, 0, rawT.length - 1)][key]; n++; } return a / n; });
	const loArr = smT("lo"), hiArr = smT("hi");
	const atT = (arr, t) => { const f = clamp(t / G.cell - tk0, 0, arr.length - 1.001), i = Math.floor(f); return arr[i] + (arr[i + 1] - arr[i]) * (f - i); };
	L.sLo = L.across ? (t) => atT(loArr, t) - G.cell * 0.5 : () => L.S0;
	L.sHi = L.across ? (t) => atT(hiArr, t) + G.cell * 0.5 : () => L.S1;
	// The zone grid with its sea and frost/spine cells filled from the nearest land cell (for points mapped just off the
	// old land: a coast cove, the old sea beside a headland).
	const filled = G.rows.map((r) => r.split(""));
	let front = [];
	for (let j = 0; j < G.height; j++) for (let i = 0; i < G.width; i++) if (isLand(filled[j][i])) front.push([i, j]); else filled[j][i] = null;
	while (front.length) {
		const next = [];
		for (const [i, j] of front) for (const [di, dj] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) {
			const a = i + di, b = j + dj;
			if (a < 0 || b < 0 || a >= G.width || b >= G.height || filled[b][a] !== null) continue;
			filled[b][a] = filled[j][i]; next.push([a, b]);
		}
		front = next;
	}
	L.filled = filled;
}
/** The old zone letter at an old point (filled: never sea). */
const oldZone = (id, [x, y]) => {
	const G = LAND[id].grid, i = clamp(Math.floor((x - G.x0) / G.cell), 0, G.width - 1), j = clamp(Math.floor((y - G.y0) / G.cell), 0, G.height - 1);
	return LAND[id].filled[j][i];
};

// ---- the wedges: each land's span of bearings at every radius, from its outline -------------------------------------
const SPAN = {};
for (const id of Object.keys(LAND)) {
	const land = byId[id], rows = [];
	for (let r = 900; r <= 6600; r += 20) {
		let best = null, cur = null;
		for (let b = land.coastFrom - 20; b <= land.coastTo + 20; b += 0.05) {
			const inside = inPoly(pt(b, r), land.polygon);
			if (inside && !cur) cur = [b, b];
			else if (inside) cur[1] = b;
			if ((!inside || b + 0.05 > land.coastTo + 20) && cur) { if (!best || cur[1] - cur[0] > best[1] - best[0]) best = cur; cur = null; }
		}
		rows.push(best);
	}
	// radii with no span take the nearest one's
	for (let pass = 0; pass < 2; pass++) { let last = null; const order = pass ? rows.map((_, i) => rows.length - 1 - i) : rows.map((_, i) => i); for (const i of order) { if (rows[i]) last = rows[i]; else if (last) rows[i] = last; } }
	SPAN[id] = rows;
}
const span = (id, r) => {
	const rows = SPAN[id], f = clamp((r - 900) / 20, 0, rows.length - 1.001), i = Math.floor(f), a = rows[i], b = rows[i + 1];
	const lo = a[0] + (b[0] - a[0]) * (f - i), hi = a[1] + (b[1] - a[1]) * (f - i), ins = LAND[id].inset[0] / Math.max(r, 300) / RAD, ins2 = LAND[id].inset[1] / Math.max(r, 300) / RAD;
	return [lo + ins, hi - ins2];
};

// ---- the mapping ----------------------------------------------------------------------------------------------------
/** Old (x, y) m -> round island (x, y) m. */
export function toRound(id, [x, y]) {
	const L = LAND[id], [s, t] = L.local(x, y), v = clamp((s - L.sLo(t)) / (L.sHi(t) - L.sLo(t)), 0, 1);
	const tc = L.tCoast(s), ti = L.tInner(s), u = (t - tc) / (ti - tc);
	const din = u <= 1 ? Math.max(u, -0.02) * L.DEPTH : L.DEPTH + (t - ti);
	let b = L.mid, r = coastR(b) - COAST_IN - din;
	for (let k = 0; k < 4; k++) { const [lo, hi] = span(id, Math.max(r, 400)); b = lo + v * (hi - lo); r = coastR(b) - COAST_IN - din; }
	return pt(b, r);
}
/** Round island (x, y) m -> the old point; u (0 at the coast, 1 at the old inner edge), v (across), beyond (m of new
 *  ground past the old inner edge, 0 on the old land), inside (within the old land's span). */
export function fromRound(id, [X, Y]) {
	const L = LAND[id], r = Math.hypot(X, Y), b = bearingOf(X, Y), [lo, hi] = span(id, r);
	const v = (b - lo) / (hi - lo), vc = clamp(v, 0, 1), din = coastR(b) - COAST_IN - r, u = din / L.DEPTH;
	let s = L.S0 + vc * (L.S1 - L.S0), t = 0, tc = 0, ti = 0;
	// (s and t depend on each other where the land's edges run aslant: damped steps settle where plain ones bounced)
	for (let k = 0; k < 24; k++) {
		tc = L.tCoast(s); ti = L.tInner(s);
		t = u <= 1 ? tc + Math.max(u, -0.05) * (ti - tc) : ti + (din - L.DEPTH);
		const sn = L.sLo(t) + vc * (L.sHi(t) - L.sLo(t));
		if (Math.abs(sn - s) < 0.02) { s = sn; break; }
		s += 0.55 * (sn - s);
	}
	tc = L.tCoast(s); ti = L.tInner(s);
	t = u <= 1 ? tc + Math.max(u, -0.05) * (ti - tc) : ti + (din - L.DEPTH);
	// (edge: the old point on the inner edge at this point's line; toLo / toHi: m to the land's border on the lower and
	// the higher bearing side, along the arc)
	const ins = L.inset[0] / Math.max(r, 300) / RAD, ins2 = L.inset[1] / Math.max(r, 300) / RAD;
	return { at: L.world(s, t), edge: L.world(s, ti), u, v, beyond: Math.max(0, din - L.DEPTH), inside: v >= -0.02 && v <= 1.02 && u >= -0.05,
		toLo: (b - lo + ins) * RAD * r, toHi: (hi + ins2 - b) * RAD * r };
}
/** A round island point moved a little (~150 m bends over ~900 m, ~55 m tongues over ~160 m) before its zones are looked
 *  up, so the old grid's edges come out ragged (as fire_frost.mjs warpXY, its own seeds). */
export const warpXY = ([x, y]) => [
	x + 150 * fbm(x / 900, y / 900, 601, 3) + 55 * fbm(x / 160, y / 160, 603, 2),
	y + 150 * fbm(x / 900, y / 900, 602, 3) + 55 * fbm(x / 160, y / 160, 604, 2),
];
/** How far past the old inner edge (m; negative on the old ground), the line wandering ~220 m over ~1.3 km. */
export const beyondAt = (id, XY) => { const o = fromRound(id, warpXY(XY)); return (o.u - 1) * LAND[id].DEPTH - 220 * fbm(XY[0] / 1300, XY[1] / 1300, 605, 2); };
/** The sub-zone id at a round island point ("F1".."F6", "S1".."S6"). */
export function subZoneAt(id, XY) {
	const L = LAND[id];
	if (beyondAt(id, XY) > 0) return L.inner;
	const o = fromRound(id, warpXY(XY));
	return L.letters[oldZone(id, o.at)] || L.letters[1];
}
/** A yaw (degrees, game: 0 east, 90 south) at an old point turned as the map turns it there. */
export function yawToRound(id, at, yaw) {
	const a = toRound(id, at), d = 4, b = toRound(id, [at[0] + d * Math.cos(yaw * RAD), at[1] + d * Math.sin(yaw * RAD)]);
	return Math.atan2(b[1] - a[1], b[0] - a[0]) / RAD;
}

// ---- the forest's old heights: its runtime land's heightfield, the big rise halved, its local shapes kept -----------
const FL = read("Data/lands/forest.json"), FHF = FL.heightfield;
const FBIN = fs.readFileSync(path.join(root, "Data/lands", FHF.file)), FN = FHF.samples;
const FH = new Float32Array(FN * FN), FSURF = new Uint8Array(FN * FN);
for (let k = 0; k < FN * FN; k++) { FH[k] = ((FBIN[k * 2] | (FBIN[k * 2 + 1] << 8)) - FHF.offset) / FHF.unitsPerMetre; FSURF[k] = FBIN[FN * FN * 2 + k]; }
// Sea samples take the nearest land height (no cliffs into the old sea where a mapped point lands just off it).
{
	let front = [];
	const seen = new Uint8Array(FN * FN);
	for (let k = 0; k < FN * FN; k++) if (FH[k] > 0.4) { seen[k] = 1; front.push(k); }
	while (front.length) {
		const next = [];
		for (const k of front) { const i = k % FN, j = (k - i) / FN; for (const [di, dj] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { const a = i + di, b = j + dj; if (a < 0 || b < 0 || a >= FN || b >= FN) continue; const q = b * FN + a; if (seen[q]) continue; seen[q] = 1; FH[q] = Math.max(1.5, FH[k] * 0.9); next.push(q); } }
		front = next;
	}
}
// The low-passed ground (~250 m box, three passes): the land's big rise from the coast to the Spine's foot.
const FLP = (() => {
	let a = Float32Array.from(FH);
	const R = 21;
	for (let pass = 0; pass < 3; pass++) {
		const b = new Float32Array(FN * FN), c = new Float32Array(FN * FN);
		for (let j = 0; j < FN; j++) { let acc = 0; for (let i = -R; i <= R; i++) acc += a[j * FN + clamp(i, 0, FN - 1)]; for (let i = 0; i < FN; i++) { b[j * FN + i] = acc / (2 * R + 1); acc += a[j * FN + clamp(i + R + 1, 0, FN - 1)] - a[j * FN + clamp(i - R, 0, FN - 1)]; } }
		for (let i = 0; i < FN; i++) { let acc = 0; for (let j = -R; j <= R; j++) acc += b[clamp(j, 0, FN - 1) * FN + i]; for (let j = 0; j < FN; j++) { c[j * FN + i] = acc / (2 * R + 1); acc += b[clamp(j + R + 1, 0, FN - 1) * FN + i] - b[clamp(j - R, 0, FN - 1) * FN + i]; } }
		a = c;
	}
	return a;
})();
const bil = (arr, x, y) => {
	const fx = clamp((x - FHF.x0) / FHF.step, 0, FN - 1.001), fy = clamp((y - FHF.y0) / FHF.step, 0, FN - 1.001), i = Math.floor(fx), j = Math.floor(fy), tx = fx - i, ty = fy - j, k = j * FN + i;
	return arr[k] * (1 - tx) * (1 - ty) + arr[k + 1] * tx * (1 - ty) + arr[k + FN] * (1 - tx) * ty + arr[k + FN + 1] * tx * ty;
};
export const RISE = +(process.env.FS_RISE || 0.5), LOCAL = +(process.env.FS_LOCAL || 0.85);
/** The forest's ground at an old point, as the round island draws it (m): the low-passed rise x RISE, the shapes on it
 *  (the falls' step, the hills, the river channels, the ravine) x LOCAL. */
export const forestOldHeight = ([x, y]) => { const lp = bil(FLP, x, y); return 3 + RISE * lp + LOCAL * (bil(FH, x, y) - lp); };
/** The forest's old ground at an old point as its own land had it (m, its heights unchanged). */
export const forestRawHeight = ([x, y]) => bil(FH, x, y);
/** The forest's old surface class at an old point (1 bed, 2 bank, 3 sand, 4 dune, 5 marsh, 6 shore rock, 7 road,
 *  8 trail, 9 hollow; 0 none). */
export const forestOldSurface = ([x, y]) => { const i = Math.round(clamp((x - FHF.x0) / FHF.step, 0, FN - 1)), j = Math.round(clamp((y - FHF.y0) / FHF.step, 0, FN - 1)); return FSURF[j * FN + i]; };
export const SWAMP_SEA_Z = OLD.swamp.seaZ;

/** A forest river's line on the round island (round_ground.mjs cuts its bed along it, forest_swamp_content.mjs lays its
 *  water on it): its points the map places where they were (where it squeezes the old coast a stream's lower half came out
 *  up to 90 m from its valley: the longest run of placed points), from its high point at each end down to its lowest
 *  ground, the level never rising on the way (the old data lists some streams mouth first, and the map lays others over
 *  a rise). ground(X, Y): the round ground; lift(p): the water's height over it at an old point; keepEnds: every point
 *  and the last the lowest (the Alder: the Great Falls' lip and pool count along it); lipIndex: the upper Alder's lip
 *  (its line starts from its own high point before it). Returns { P: [{ i, X, Y, g }], Z: [level], lipAt }. */
export function forestRiverLine(rv, ground, { lift = () => 0, keepEnds = false, lipIndex = -1 } = {}) {
	const all = rv.pts.map((p, i) => {
		const [X, Y] = toRound("forest", [p[0], p[1]]), back = fromRound("forest", [X, Y]).at;
		return { i, X, Y, ok: Math.hypot(back[0] - p[0], back[1] - p[1]) < 8, g: ground(X, Y) + lift(p) };
	});
	let runA = 0, runB = -1;
	for (let s = 0; s < all.length;) { if (!all[s].ok) { s++; continue; } let e = s; while (e + 1 < all.length && all[e + 1].ok) e++; if (e - s > runB - runA) { runA = s; runB = e; } s = e + 1; }
	let P = keepEnds ? all : all.slice(runA, runB + 1);
	let sink = P.length - 1;
	if (!keepEnds) {
		let lo = Infinity; P.forEach((q, i) => { if (q.g < lo) { lo = q.g; sink = i; } });
		let hiA = 0, hiB = P.length - 1;
		for (let i = 0; i <= sink; i++) if (P[i].g > P[hiA].g) hiA = i;
		for (let i = sink; i < P.length; i++) if (P[i].g > P[hiB].g) hiB = i;
		if (sink - hiA >= 2 || hiB - sink >= 2) { P = P.slice(hiA, hiB + 1); sink -= hiA; }
	}
	// (an end stretch that runs through a ridge between its points is dropped: cut, it made a slot 29 m deep at the
	// Otter Steps' head)
	const ridge = (a, b) => { let m = -Infinity; const L = Math.hypot(b.X - a.X, b.Y - a.Y); for (let s = 1; s < Math.max(2, L / 4); s++) { const u = s / Math.max(2, L / 4); m = Math.max(m, ground(a.X + (b.X - a.X) * u, a.Y + (b.Y - a.Y) * u)); } return m - Math.max(a.g, b.g); };
	if (!keepEnds) {
		while (P.length > 3 && sink > 0 && ridge(P[0], P[1]) > 4) { P = P.slice(1); sink--; }
		while (P.length > 3 && sink < P.length - 1 && ridge(P[P.length - 2], P[P.length - 1]) > 4) P = P.slice(0, -1);
	}
	let lipAt = lipIndex;
	if (lipIndex >= 0) { let hi = 0; for (let i = 0; i <= Math.min(lipIndex, P.length - 1); i++) if (P[i].g > P[hi].g) hi = i; P = P.slice(hi); lipAt -= hi; sink = P.length - 1; }
	const Z = P.map((q) => q.g);
	for (let i = 1; i <= sink; i++) Z[i] = Math.min(Z[i - 1], Z[i]);
	for (let i = P.length - 2; i >= sink; i--) Z[i] = Math.min(Z[i + 1], Z[i]);
	return { P, Z, lipAt };
}

// ---- the swamp's old ground, made again on its own frame (its landscape's heightfield isn't kept; Tools/terrain/
// swamp.mjs needed the Storm peaks' cliff to run). The same rules, in the old map's metres, from Data/swamp.json: dry
// ground +1.1..+2.1 m in low hummocks, the water's floors where its 8 m water grid says water (the surface draws at seaZ,
// +0.6), the raised-bog domes, the bone mounds, the five pools, the cones (the Ossuary, the Tithe Mound, the Bloodmoss
// Dome), the levelled sites, the Mother's Throat and the causeways' ridges. The Crown's cliff is the round island's own
// (round_ground.mjs landS: the Weeping Wall along the Frozen tundra's border).
const SW = (() => {
	const D = OLD.swamp, G = LAND.swamp.grid, Wt = D.water, X0 = G.x0, Y0 = G.y0, STEPW = 4, NW = Math.round(G.width * G.cell / STEPW) + 1;
	const sstep = smooth, vn = (x, y) => 0.5 + 0.5 * fbm(x, y, 777, 1);
	const wrow = Wt.rows.map((r) => (Array.isArray(r) ? r.join("") : String(r)));
	const wetAt = (x, y) => {
		const i = Math.floor((x - Wt.x0) / Wt.cell), j = Math.floor((y - Wt.y0) / Wt.cell);
		if (i < 0 || j < 0 || i >= Wt.width || j >= Wt.height) return ".";
		return wrow[j][i] || ".";
	};
	// Wet fraction round a point (the 8 m cells bilinear): shores come out smooth rather than in 8 m steps.
	const wetFrac = (x, y) => {
		const fx = (x - Wt.x0) / Wt.cell - 0.5, fy = (y - Wt.y0) / Wt.cell - 0.5, i = Math.floor(fx), j = Math.floor(fy), tx = fx - i, ty = fy - j;
		const w = (a, b) => { const c = wetAt(Wt.x0 + (a + 0.5) * Wt.cell, Wt.y0 + (b + 0.5) * Wt.cell); return c !== "." && c !== "q" ? 1 : 0; };
		return w(i, j) * (1 - tx) * (1 - ty) + w(i + 1, j) * tx * (1 - ty) + w(i, j + 1) * (1 - tx) * ty + w(i + 1, j + 1) * tx * ty;
	};
	const HF = new Float32Array(NW * NW);
	for (let j = 0; j < NW; j++) for (let i = 0; i < NW; i++) {
		const x = X0 + i * STEPW, y = Y0 + j * STEPW, zone = oldZone("swamp", [x, y]);
		let h = 1.6 + 0.45 * fbm(x / 80, y / 80, 701, 4) + 0.22 * fbm(x / 18, y / 18, 702, 3);
		let floor = -1.2;
		if (zone === "3") floor = -0.8 - 0.8 * vn(x / 60, y / 60);
		if (zone === "4") floor = -1.0 - 1.5 * vn(x / 40, y / 40);
		if (zone === "5") floor = -0.6 - 0.8 * vn(x / 50, y / 50);
		if (zone === "2") floor = -2 - 2 * vn(x / 70, y / 70);
		if (zone === "1") floor = -1.5;
		const wf = wetFrac(x, y);
		h = lerp(h, floor, sstep(0.15, 0.85, wf));
		// More standing water than the old grid had (the look pass: two thirds of the swamp read as a lawn): pools in
		// blobs and, in the reed flats and the mangroves, winding channels, a share of each sub-zone's ground (ZW_*), the
		// new water shallow (0.6-1.2 m: you wade it) where the old was deeper.
		const zw = { "1": 0.3, "2": 0.45, "3": 0.42, "4": 0.48, "5": 0.16 }[zone] || 0;
		if (zw > 0 && wf < 0.85) {
			const blob = sstep(0.06, 0.16, fbm(x / 55, y / 55, 712, 3) - (0.2 - 0.42 * zw));
			const chan = zone === "1" || zone === "2" ? sstep(0.045, 0.02, Math.abs(fbm(x / 130, y / 130, 711, 3))) : 0;
			const extra = Math.max(blob, chan);
			if (extra > 0) h = Math.min(h, lerp(h, 0.0 - 0.6 * vn(x / 23, y / 23), extra));
		}
		if (wetAt(x, y) === "q") h = 0.75 + 0.15 * fbm(x / 20, y / 20, 703, 2);
		if (zone === "3" && wf < 0.5) { const dome = sstep(0.16, 0.4, fbm(x / 160 + 61, y / 160, 704, 3)); if (dome > 0) h = lerp(h, 1.4 + 3.0 * dome, sstep(0, 0.3, dome)); }
		if (zone === "5" && wf < 0.5) { const mound = sstep(0.26, 0.6, fbm(x / 70 + 71, y / 70, 705, 3)); if (mound > 0) h = lerp(h, 1.6 + 9 * Math.pow(mound, 1.6), sstep(0, 0.3, mound)); }
		if (zone === "4" && h > SWAMP_SEA_Z) h += 0.6 * Math.max(0, vn(x / 9, y / 9) - 0.55);
		if (zone === "2" && h > SWAMP_SEA_Z) h += 0.15 * vn(x / 9, y / 9);   // (round 10: at 3 m, under the 4 m samples, it aliased into rows of stripes across the mangroves)
		HF[j * NW + i] = h;
	}
	const around = (x, y, R, fn) => {
		const i0 = Math.max(0, Math.floor((x - R - X0) / STEPW)), i1 = Math.min(NW - 1, Math.ceil((x + R - X0) / STEPW));
		const j0 = Math.max(0, Math.floor((y - R - Y0) / STEPW)), j1 = Math.min(NW - 1, Math.ceil((y + R - Y0) / STEPW));
		for (let j = j0; j <= j1; j++) for (let i = i0; i <= i1; i++) { const sx = X0 + i * STEPW, sy = Y0 + j * STEPW, d = Math.hypot(sx - x, sy - y); if (d <= R) fn(j * NW + i, d, sx, sy); }
	};
	const site = Object.fromEntries(D.sites.map((s) => [s.id, s]));
	const level = (id, H, rc, rf) => { const s = site[id]; if (!s) return; around(s.x, s.y, rc + rf, (k, d, sx, sy) => { HF[k] = lerp(HF[k], H + (d < rc ? 0.12 * fbm(sx / 7, sy / 7, 706, 2) : 0), 1 - sstep(rc, rc + rf, d)); }); };
	const pool = (id, R, floor) => { const s = site[id]; if (!s) return; around(s.x, s.y, R * 1.25, (k, d, sx, sy) => { HF[k] = Math.min(HF[k], lerp(floor + 0.3 * fbm(sx / 11, sy / 11, 707, 2), Math.max(1.2, HF[k]), sstep(R * 0.55, R * 1.05, d))); }); };
	const cone = (x, y, Rb, Rt, top) => around(x, y, Rb, (k, d, sx, sy) => { HF[k] = Math.max(HF[k], d <= Rt ? top + 0.15 * fbm(sx / 6, sy / 6, 708, 2) : lerp(top, 1.4, Math.pow((d - Rt) / (Rb - Rt), 0.8)) + 0.4 * fbm(sx / 5, sy / 5, 709, 2)); });
	level("walking_house", 1.9, 14, 30); level("hanging_cypress", 2.2, 18, 30); level("peat_cut", 3.2, 70, 50);
	level("stilt_village", 1.4, 60, 50); level("clay_pit", 1.5, 30, 30); level("salt_lick", 0.85, 40, 40);
	level("rookery", 2.4, 50, 40); level("gar_weir", 1.3, 12, 20); level("estuary_wreck", -1.4, 18, 20);
	level("cage_yard", 1.6, 16, 20); level("house_yard", 1.6, 14, 20); level("cathedral_floor", 1.6, 30, 30);
	pool("maw_nest", 30, -2.4); pool("bloat_wallow", 25, -1.0); pool("corpse_mere", 150, -2.0); pool("leech_pond", 22, -1.2); pool("deep_pool", 20, -14);
	if (site.maw_nest) cone(site.maw_nest.x, site.maw_nest.y, 13, 4, 2.2);
	if (site.tithe_mound) cone(site.tithe_mound.x, site.tithe_mound.y, 26, 9, 3.0);
	if (site.bloodmoss_dome) cone(site.bloodmoss_dome.x, site.bloodmoss_dome.y, 120, 60, 3.6);
	if (site.ossuary) cone(site.ossuary.x, site.ossuary.y, 62, 18, 26.5);
	if (site.corpse_mere) cone(site.corpse_mere.x + 70, site.corpse_mere.y - 75, 14, 6, 1.3);
	// The Mother's Throat: a 110 m flooded sinkhole; a rim bank (+4 m, the west side a 7 m wall she anchors to), the upper
	// ring +1.5 (dry), the middle ring +0.4 (20 cm of water), the lower ring 0.0 (60 cm), the central pool to -8 m; four
	// ossuary mounds on the middle ring and six rod plinths between the rings.
	const T = site.mothers_throat;
	if (T) {
		around(T.x, T.y, 90, (k, d, sx, sy) => {
			const west = Math.max(0, -Math.cos(Math.atan2(sy - T.y, sx - T.x)));
			let v;
			if (d < 20) v = lerp(-8, 0, sstep(12, 20, d));
			else if (d < 32) v = 0.05 * fbm(sx / 5, sy / 5, 710, 2);
			else if (d < 45) v = lerp(0, 0.4, sstep(31, 33, d)) + 0.05 * fbm(sx / 5, sy / 5, 710, 2);
			else if (d < 55) v = lerp(0.4, 1.5, sstep(44, 46, d));
			else if (d < 62) v = lerp(1.5, 4 + 3 * west, sstep(55, 58, d));
			else v = lerp(4 + 3 * west, HF[k], sstep(62, 90, d));
			HF[k] = v;
		});
		const ring = (r, deg) => [T.x + Math.cos(deg * RAD) * r, T.y + Math.sin(deg * RAD) * r];
		for (const dg of [-110, -40, 40, 110]) { const [mx, my] = ring(38.5, dg); cone(mx, my, 7, 3, 3.6); }
		for (const [dg, r] of [[-150, 32.5], [-90, 45], [-30, 32.5], [30, 45], [90, 32.5], [150, 45]]) { const [px, py] = ring(r, dg); around(px, py, 3.2, (k, d) => { HF[k] = Math.max(HF[k], d < 2 ? 2.0 : lerp(2.0, HF[k], sstep(2, 3.2, d))); }); }
	}
	// The causeways (ground ridges +1.4 m, bone +1.8) along their routes.
	for (const r of D.routes || []) {
		if (!/^(causeway|bone|root)$/.test(r.kind)) continue;
		const top = r.kind === "bone" ? 1.8 : 1.4, hw = (r.w || 4) / 2;
		for (let q = 1; q < r.pts.length; q++) {
			const [ax, ay] = r.pts[q - 1], [bx, by] = r.pts[q], L = Math.hypot(bx - ax, by - ay);
			for (let s = 0; s <= L; s += 2) { const px = ax + (bx - ax) * s / L, py = ay + (by - ay) * s / L; around(px, py, hw + 3, (k, d) => { HF[k] = Math.max(HF[k], d < hw ? top : lerp(top, HF[k], sstep(hw, hw + 3, d))); }); }
		}
	}
	const at = (x, y) => {
		const fx = clamp((x - X0) / STEPW, 0, NW - 1.001), fy = clamp((y - Y0) / STEPW, 0, NW - 1.001), i = Math.floor(fx), j = Math.floor(fy), tx = fx - i, ty = fy - j, k = j * NW + i;
		return HF[k] * (1 - tx) * (1 - ty) + HF[k + 1] * tx * (1 - ty) + HF[k + NW] * (1 - tx) * ty + HF[k + NW + 1] * tx * ty;
	};
	return { at, wetAt };
})();
/** The swamp's ground at an old point (m; its water's surface is SWAMP_SEA_Z). */
export const swampOldHeight = ([x, y]) => SW.at(x, y);
/** The swamp's water kind at an old point: "." dry, m murk, d duckweed, b bleedwater, q quag, k brackish, g gas. */
export const swampOldWaterKind = ([x, y]) => SW.wetAt(x, y);

// ---- the layout: every old place at its round island spot ----------------------------------------------------------
const MAIN = process.argv[1] && import.meta.url === pathToFileURL(path.resolve(process.argv[1])).href;
if (MAIN) {
	const t0 = Date.now();
	const mapAt = (id, o, extra = {}) => {
		const at = toRound(id, [o.x, o.y]);
		return { id: o.id || o.kind, name: o.name, kind: o.kind, at: at.map((v) => +v.toFixed(1)), old: [o.x, o.y], yaw: o.yaw != null ? +yawToRound(id, [o.x, o.y], o.yaw).toFixed(1) : undefined, zone: subZoneAt(id, at), landmark: o.landmark || undefined, ...extra };
	};
	const layout = { _comment: "Generated by Tools/terrain/forest_swamp.mjs: the Ancient forest's and the Swamp's places at their round island spots (map metres; yaw turned with the map; zone = the round island sub-zone). A review listing beside the SVG map: the content builders map with toRound themselves.", lands: {} };
	for (const id of Object.keys(LAND)) {
		const D = OLD[id];
		layout.lands[id] = {
			depth: LAND[id].DEPTH,
			sites: (D.sites || []).map((o) => mapAt(id, o)),
			shrines: (D.shrines || []).map((o) => mapAt(id, o)),
			kit: (D.kit || []).map((o, i) => mapAt(id, { ...o, id: o.id || `${o.kind}_${i}` })),
		};
	}
	fs.writeFileSync(path.join(root, "Tools/terrain/forest_swamp_layout.json"), JSON.stringify(layout, null, 1));
	// The review map: both wedges' sub-zones every 30 m, their places, the layout's roads and camps.
	const COL = { F1: "#d9c27a", F2: "#7fb3d9", F3: "#a0c060", F4: "#4e8a3e", F5: "#2f5a2a", F6: "#8c9a5a", S1: "#c8b47a", S2: "#6fa3a9", S3: "#a0a060", S4: "#5a7a4a", S5: "#3a4a2a", S6: "#9aa06a" };
	const all = Object.keys(LAND).flatMap((id) => byId[id].polygon), bx0 = Math.min(...all.map((p) => p[0])), bx1 = Math.max(...all.map((p) => p[0])), by0 = Math.min(...all.map((p) => p[1])), by1 = Math.max(...all.map((p) => p[1]));
	const out = [], sc = 960 / Math.max(bx1 - bx0, by1 - by0), ox = 30 - bx0 * sc, oy = 50 - by0 * sc;
	const P = ([x, y]) => [(ox + x * sc).toFixed(1), (oy + y * sc).toFixed(1)];
	for (const id of Object.keys(LAND)) {
		const land = byId[id];
		const xs = land.polygon.map((p) => p[0]), ys = land.polygon.map((p) => p[1]);
		for (let x = Math.min(...xs); x < Math.max(...xs); x += 30) for (let y = Math.min(...ys); y < Math.max(...ys); y += 30) {
			if (!inPoly([x, y], land.polygon)) continue;
			const [px, py] = P([x, y]);
			out.push(`<rect x='${px}' y='${py}' width='${(30 * sc + 0.4).toFixed(1)}' height='${(30 * sc + 0.4).toFixed(1)}' fill='${COL[subZoneAt(id, [x, y])] || "#c0c"}'/>`);
		}
		out.push(`<path d='M${land.polygon.map((p) => P(p).join(" ")).join(" L")} Z' fill='none' stroke='#000' stroke-width='1.2'/>`);
		out.push(`<polyline points='${land.road.map((p) => P(p).join(",")).join(" ")}' fill='none' stroke='#d8c39a' stroke-width='3'/>`);
		for (const c of land.camps) { const [px, py] = P(c); out.push(`<circle cx='${px}' cy='${py}' r='4' fill='#fff' stroke='#000'/>`); }
		for (const s of layout.lands[id].sites) { const [px, py] = P(s.at); out.push(`<circle cx='${px}' cy='${py}' r='${s.landmark ? 4 : 2.4}' fill='${s.landmark ? "#e33" : "#fa0"}' stroke='#000' stroke-width='0.4'/>${s.landmark ? `<text x='${+px + 5}' y='${+py + 3}' font-size='8' font-family='Segoe UI'>${s.name || s.id}</text>` : ""}`); }
		for (const s of layout.lands[id].shrines) { const [px, py] = P(s.at); out.push(`<circle cx='${px}' cy='${py}' r='3.2' fill='#c0f' stroke='#000' stroke-width='0.4'/>`); }
	}
	let ly = 30;
	for (const [k, c] of Object.entries(COL)) { out.push(`<rect x='1010' y='${ly - 10}' width='12' height='12' fill='${c}'/><text x='1028' y='${ly}' font-size='11' font-family='Segoe UI'>${k}</text>`); ly += 16; }
	fs.writeFileSync(path.join(root, "Docs/design/forest_swamp_map.svg"), `<svg xmlns='http://www.w3.org/2000/svg' width='1080' height='1060' viewBox='0 0 1080 1060'><rect width='100%' height='100%' fill='#f4f1ea'/>${out.join("")}</svg>`);
	const zc = {}; for (const id of Object.keys(LAND)) for (const s of layout.lands[id].sites) zc[s.zone] = (zc[s.zone] || 0) + 1;
	console.log(`forest: ${layout.lands.forest.sites.length} sites, swamp: ${layout.lands.swamp.sites.length} sites; by zone ${JSON.stringify(zc)}; swamp across ${LAND.swamp.S0.toFixed(0)}..${LAND.swamp.S1.toFixed(0)}; ${((Date.now() - t0) / 1000).toFixed(1)} s`);
}
