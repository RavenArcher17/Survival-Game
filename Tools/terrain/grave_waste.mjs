// The Graveyard and the Corrupted wasteland moved onto the round island (slices 8 and 9; Raven 11-27: "go ahead", the
// standing plan "start on any 2 slices that are above ground do them all the way through the same way we did the first
// couple"). Both are next to each other on the ring (the Ocean's side .. the Volcanic's). Each was a runtime land of its own
// on the Old Island's continent: the Graveyard a heightfield (Data/graveyard.json, Data/lands/graveyard.json +
// graveyard_ground.bin, Tools/terrain/graveyard.mjs), the Wasteland an island south of it across the Broken Race whose
// ground is a pure function (Data/lands/wasteland.json: height by distance from the Spine's crest, noise, its coast,
// features; WRLand.cpp FWRLandDef::BaseHeight / Height, ported here). As storm_desert.mjs: every old point is put in
// normalised terms, v across the land (0..1, between fixed edges) and u in from its coast (0 at the coast, 1 at the old
// land's inner edge, line by line from its zone grid), and lands at the same (v, u) of its wedge, u over DEPTH m in from
// the coast. Past u = 1 is new ground down to the meadow (G5, W6).
//   Graveyard: its west coast (the Grave Fields) to the coast, the Spine's crest inland: its west face is the
//     Graveyard's (the Lantern Stair cut up it, Rootgrave's pass through it, the Bone Giant in the pass), cut at the crest
//     row by row (its far side and the Neck, "n", are none of it); across south (0: the Ocean's side) .. north (1: the
//     Wasteland's side). A turn with no mirror, as the Storm peaks'. Past the crest, G5 the Downs fall to the meadow.
//   Wasteland: its south shore (the Grey Strand) to the coast, the Spine's crest inland (the land past the crest, falling
//     to its old north and east shores, is none of it; west of the crest's end the Withered Forest's north edge is the
//     inner edge); across west (0: the Graveyard's side) .. east (1: the Volcanic's side). MIRRORED (its west and east
//     swap sides): turned without a mirror its high east end, the crest's last stretch, stood against the Graveyard's
//     low Grave Fields as a 140 m wall; mirrored its low Withered Forest meets them and the Spine's end meets the
//     Volcanic's heights. (Anything moved whole by the map's turn is mirrored too: MIRROR.) Its old west and north shores
//     lie along its borders and its inner edge: the ground there keeps its height (only the south shore keeps its
//     beach), and the Grey Strand's west strip takes the zone beside it.
// Every place keeps its size; its position and its yaw follow the map (yaws turned by the local turn of the map).
//   node Tools/terrain/grave_waste.mjs   -> Tools/terrain/grave_waste_layout.json, Docs/design/grave_waste_map.svg
import fs from "fs";
import path from "path";
import zlib from "zlib";
import { fileURLToPath, pathToFileURL } from "url";
import * as RI from "./round_island.mjs";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
const read = (p) => JSON.parse(fs.readFileSync(path.join(root, p), "utf8"));
const { RAD, coastR, byId, bearingOf, pt, fbm, inPoly } = RI;
const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
const smoothC = (a, b, x) => { const t = clamp((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); };
const COAST_IN = 40;

// ---- the old lands --------------------------------------------------------------------------------------------------
const GL = read("Data/lands/graveyard.json"), WL = read("Data/lands/wasteland.json");
export const OLD_GRAVE = read("Data/graveyard.json"), OLD_WASTE = WL;

// The Wasteland's ground (WRLand.cpp FWRLandDef::Noise / BaseHeight / Height, the same numbers): value noise on the
// land's seed, the crest curve, the coast, then the features (flatten, road, ravine, gorge, pit, hole).
const W_SEED = WL.seed | 0;
const hashI = (x, y, seed) => {
	// (WRLand.cpp HashI: the same 32-bit mix)
	let h = (Math.imul(x | 0, 0x8da6b343) ^ Math.imul(y | 0, 0xd8163841) ^ Math.imul(seed | 0, 0xcb1ab31f)) >>> 0;
	h = (h ^ (h >>> 13)) >>> 0;
	h = Math.imul(h, 0x5bd1e995) >>> 0;
	return (h ^ (h >>> 15)) >>> 0;
};
const wNoise = (px, py) => {
	const x0 = Math.floor(px), y0 = Math.floor(py), fx = px - x0, fy = py - y0;
	const v = (x, y) => (hashI(x, y, W_SEED) & 0xffff) / 32767.5 - 1;
	const sx = fx * fx * (3 - 2 * fx), sy = fy * fy * (3 - 2 * fy);
	const a = v(x0, y0) + (v(x0 + 1, y0) - v(x0, y0)) * sx, b = v(x0, y0 + 1) + (v(x0 + 1, y0 + 1) - v(x0, y0 + 1)) * sx;
	return a + (b - a) * sy;
};
const segDist = ([px, py], [ax, ay], [bx, by]) => {
	const ex = bx - ax, ey = by - ay, l2 = ex * ex + ey * ey || 1, t = clamp(((px - ax) * ex + (py - ay) * ey) / l2, 0, 1);
	return { d: Math.hypot(px - ax - ex * t, py - ay - ey * t), t };
};
const polyDist = (p, line) => {
	let best = { d: 1e9, seg: 0, t: 0 };
	for (let i = 0; i + 1 < line.length; i++) { const r = segDist(p, line[i], line[i + 1]); if (r.d < best.d) best = { d: r.d, seg: i, t: r.t }; }
	return best;
};
const W_NOISE = WL.noise, W_CURVE = WL.heightCurve, W_CREST = WL.crest, W_COAST = WL.coast;
// (only the south shore keeps its beach: the old west, north and east shores lie along the wedge's borders and inner edge)
const W_SOUTH = [];
for (let i = 0, j = W_COAST.length - 1; i < W_COAST.length; j = i++) if (W_COAST[i][1] >= 5950 && W_COAST[j][1] >= 5950) W_SOUTH.push([W_COAST[j], W_COAST[i]]);
function wasteBase([x, y], southOnly = true) {
	const D = polyDist([x, y], W_CREST).d;
	let H = W_CURVE[W_CURVE.length - 1][1];
	for (let i = 0; i + 1 < W_CURVE.length; i++) if (D <= W_CURVE[i + 1][0]) { H = W_CURVE[i][1] + (W_CURVE[i + 1][1] - W_CURVE[i][1]) * smoothC(W_CURVE[i][0], W_CURVE[i + 1][0], D); break; }
	if (D < W_CURVE[0][0]) H = W_CURVE[0][1];
	const rough = 1 + clamp(H / 150, 0, 1.5);
	H += wNoise(x / W_NOISE.scale, y / W_NOISE.scale) * W_NOISE.amp * rough + wNoise(x / W_NOISE.fineScale + 37.1, y / W_NOISE.fineScale + 11.7) * W_NOISE.fineAmp;
	// the coast: a beach down to a metre over the sea, then the sea floor (the south shore's only)
	let S = 1e9;
	if (southOnly) for (const [a, b] of W_SOUTH) S = Math.min(S, segDist([x, y], a, b).d);
	else for (let i = 0, j = W_COAST.length - 1; i < W_COAST.length; j = i++) S = Math.min(S, segDist([x, y], W_COAST[j], W_COAST[i]).d);
	if (S < WL.coastBeach) {
		const inside = inPoly([x, y], W_COAST);
		H = inside ? 1 + (H - 1) * smoothC(0, WL.coastBeach, S) : 1 + (WL.seaFloor - 1) * smoothC(0, WL.coastSea, S);
	}
	return H;
}
// the features, their levels from the base ground at their own points (as WRLand's load)
const W_FEAT = (WL.features || []).map((f) => {
	const F = { kind: f.kind, id: f.id, A: f.at || f.a, B: f.b, points: f.points, r: f.r || 0, width: f.width || 0, depth: f.depth || 0, walls: f.walls ?? 20, blend: f.blend ?? 30, lipDrop: f.lipDrop || 0 };
	if (F.kind === "flatten") F.levels = [typeof f.level === "number" ? f.level : wasteBase(F.A)];
	else if (F.kind === "road") F.levels = F.points.map((p) => wasteBase(p));
	else if (F.kind === "gorge") { const fa = wasteBase(F.A) - F.depth; F.levels = [fa, Math.min(fa, wasteBase(F.B) - F.depth)]; }
	else if (F.kind === "hole") { let s = 0; for (let i = 0; i < 16; i++) { const a = 2 * Math.PI * i / 16; s += wasteBase([F.A[0] + Math.cos(a) * (F.r + 10), F.A[1] + Math.sin(a) * (F.r + 10)]); } F.levels = [s / 16]; }
	return F;
}).concat((WL.crust || []).map((c) => ({ kind: "pit", A: c.at, r: c.r ?? 8, depth: c.depth ?? 5 })));
export const WASTE_RIFT = W_FEAT.find((f) => f.kind === "hole");
/** The Wasteland's old ground at an old point (m), its Great Rift a hole to its floor (the rift's walls fall ~196 m).
 *  bare: without the rift's lip and the crust's pits (the round island cuts them again at their mapped spots, round:
 *  through the map they came out stretched). */
export function wasteOldRaw([x, y], bare = false) {
	let H = wasteBase([x, y]);
	for (const F of W_FEAT) {
		if (bare && (F.kind === "hole" || F.kind === "pit")) continue;
		if (F.kind === "flatten") { const D = Math.hypot(x - F.A[0], y - F.A[1]); if (D < F.r + F.blend) H = H + (F.levels[0] - H) * (1 - smoothC(F.r, F.r + F.blend, D)); }
		else if (F.kind === "road" && F.points && F.points.length >= 2) {
			const r = polyDist([x, y], F.points), half = F.width * 0.5;
			if (r.d < half + F.blend) { const lv = F.levels[r.seg] + (F.levels[r.seg + 1] - F.levels[r.seg]) * r.t; H = H + (lv - H) * (1 - smoothC(half, half + F.blend, r.d)); }
		} else if (F.kind === "ravine") { const r = segDist([x, y], F.A, F.B); if (r.d < F.width * 0.5) H -= F.depth * (1 - smoothC(F.width * 0.16, F.width * 0.5, r.d)); }
		else if (F.kind === "gorge") {
			const r = segDist([x, y], F.A, F.B), half = F.width * 0.5;
			if (r.d < half + F.walls) { const lv = Math.min(H, F.levels[0] + (F.levels[1] - F.levels[0]) * r.t); H = H + (lv - H) * (1 - smoothC(half, half + F.walls, r.d)); }
		} else if (F.kind === "pit") { const D = Math.hypot(x - F.A[0], y - F.A[1]); if (D < F.r) H -= F.depth * (1 - smoothC(F.r - 1.5, F.r, D)); }
		else if (F.kind === "hole") { const D = Math.hypot(x - F.A[0], y - F.A[1]); if (D < F.r + 12) H = F.levels[0] - F.lipDrop + (H - (F.levels[0] - F.lipDrop)) * smoothC(F.r, F.r + 12, D); }
	}
	return H;
}
/** The Wasteland's zone at an old point (WRLand ZoneAt: the first zone holding it, else the last), its sub-zone id;
 *  the Grey Strand only on the south shore (its west strip lies along the wedge's border: the zone beside it). */
const inBox = ([x, y], poly) => { const xs = poly.map((p) => p[0]), ys = poly.map((p) => p[1]); return x >= Math.min(...xs) && x <= Math.max(...xs) && y >= Math.min(...ys) && y <= Math.max(...ys); };
const W_ZONES = WL.zones;
export function wasteZoneRaw([x, y]) {
	for (const Z of W_ZONES) {
		if (Z.road) { if (polyDist([x, y], Z.road).d <= (Z.width || 90) * 0.5) return Z.id; continue; }
		if ((Z.polys || []).some((p) => inBox([x, y], p))) {
			if (Z.id === "V2" && y < 6000) continue;
			return Z.id;
		}
	}
	return W_ZONES[W_ZONES.length - 1].id;
}

// ---- the old lands' grids for the mapping: zone letters per 16 m cell, "~" not this land ---------------------------
const gridOf = (Z) => ({ ...Z, rows: Z.rows.map((r) => (Array.isArray(r) ? r.join("") : String(r))) });
// The Graveyard: its zone grid (1 the Grave Fields .. 4 Chapel Heights), and the Spine's west face (s; r, b, f
// Rootgrave's pass) up to its crest: per row the highest ground of the Spine's cells west of x -500 (where a row has no
// ridge over 350 m, Rootgrave's pass, the crest of the rows round it).
const GRAVE_RAWHF = (() => {
	const H = GL.heightfield, N = H.samples;
	let B = fs.readFileSync(path.join(root, "Data/lands", H.file));
	try { B = zlib.inflateSync(B); } catch { /* stored raw */ }
	return (x, y) => { const i = clamp(Math.round((x - H.x0) / H.step), 0, N - 1), j = clamp(Math.round((y - H.y0) / H.step), 0, N - 1), k = j * N + i; return ((B[k * 2] | (B[k * 2 + 1] << 8)) - H.offset) / H.unitsPerMetre; };
})();
const graveGrid = (() => {
	const G = gridOf(GL.zoneGrid), spine = /[srbf]/, crest = new Array(G.height).fill(null);
	for (let j = 0; j < G.height; j++) {
		const y = G.y0 + (j + 0.5) * G.cell;
		let best = -1e9, bx = null;
		for (let i = 0; i < G.width; i++) {
			const x = G.x0 + (i + 0.5) * G.cell;
			if (x > -500 || !spine.test(G.rows[j][i])) continue;
			const h = GRAVE_RAWHF(x, y);
			if (h > best) { best = h; bx = x; }
		}
		if (bx !== null && best > 350) crest[j] = bx;
	}
	// (the pass's rows: the crest of the nearest ridge rows either side, between them)
	for (let j = 0; j < G.height; j++) if (crest[j] === null) {
		let a = j - 1, b = j + 1;
		while (a >= 0 && crest[a] === null) a--;
		while (b < G.height && crest[b] === null) b++;
		crest[j] = a >= 0 && b < G.height ? crest[a] + (crest[b] - crest[a]) * (j - a) / (b - a) : a >= 0 ? crest[a] : b < G.height ? crest[b] : -1e9;
	}
	G.rows = G.rows.map((r, j) => r.split("").map((c, i) => spine.test(c) ? (G.x0 + (i + 0.5) * G.cell <= crest[j] ? c : "~") : c).join(""));
	return G;
})();
// The Wasteland: rasterised from its coast and zones, cut at the Spine's crest (the land past it is none of this wedge).
const wasteGrid = (() => {
	const cell = 16, x0 = -3104, y0 = 3792, width = Math.ceil((1808 - x0) / cell), height = Math.ceil((6512 - y0) / cell);
	// past the crest: the side of the crest polyline away from the land's south (signed by the segment's normal), only
	// along the crest's own reach
	const pastCrest = (x, y) => {
		const r = polyDist([x, y], W_CREST);
		if (r.t <= 0 && r.seg === 0) return false;   // west of the crest's start: the Withered Forest's north edge is the edge
		const [ax, ay] = W_CREST[r.seg], [bx, by] = W_CREST[r.seg + 1];
		return (bx - ax) * (y - ay) - (by - ay) * (x - ax) < 0;   // left of the crest's run (its north-east side)
	};
	const letter = { V1: "1", V2: "2", V3: "3", V4: "4", V5: "5", spine: "6" };
	const rows = [];
	for (let j = 0; j < height; j++) {
		let row = "";
		for (let i = 0; i < width; i++) {
			const x = x0 + (i + 0.5) * cell, y = y0 + (j + 0.5) * cell;
			row += !inPoly([x, y], W_COAST) || pastCrest(x, y) ? "~" : letter[wasteZoneRaw([x, y])];
		}
		rows.push(row);
	}
	return { cell, x0, y0, width, height, rows };
})();
const LAND = {
	graveyard: {
		grid: graveGrid, land: /[1234srbf]/,
		// local: s across = -y (north larger), t inward = x (east larger)
		local: (x, y) => [-y, x], world: (s, t) => [t, -s],
		// (across: y 4,500 .. 2,420, inside the old land's south and north shores: at its very edges the lines ran into the
		// filled sea, and drew stripes down the border and a fan where it meets the coast)
		S0: -4480, S1: -2480, DEPTH: +(process.env.GW_DEPTH_G || 2600), inset: [45, 45],
		letters: { 1: "G1", 2: "G2", 3: "G3", 4: "G4", s: "G6", r: "G6", b: "G6", f: "G6" }, inner: "G5",
	},
	wasteland: {
		grid: wasteGrid, land: /[12345]/,
		// local: s across = x (east larger), t inward = -y (north larger): a mirror
		local: (x, y) => [x, -y], world: (s, t) => [s, -t],
		// (across: x -2,950 (the west shore) .. 1,300 (the east end, short of the Severance's mouth on the old east shore))
		S0: -2950, S1: 1300, DEPTH: +(process.env.GW_DEPTH_W || 2700), inset: [45, 45],
		letters: { 1: "W1", 2: "W2", 3: "W3", 4: "W4", 5: "W5" }, inner: "W6",
	},
};
for (const id of Object.keys(LAND)) {
	const L = LAND[id], land = byId[id];
	L.mid = (land.coastFrom + land.coastTo) / 2;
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
	// The zone grid with its other cells filled from the nearest land cell (for points mapped just off the old land).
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
/** Whether an old point is on the old land's own ground (its zone grid, not filled: not the sea, not past the crest). */
export const isOldLand = (id, [x, y]) => {
	const G = LAND[id].grid, i = Math.floor((x - G.x0) / G.cell), j = Math.floor((y - G.y0) / G.cell);
	return i >= 0 && j >= 0 && i < G.width && j < G.height && LAND[id].land.test(G.rows[j][i]);
};
/** The old zone letter at an old point (filled: never sea). */
export const oldZone = (id, [x, y]) => {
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
			// (tested no further out than just inside the coast: where the coast swings in, the wedge's span at a radius
			// past it shrank to the bearings whose coast reached it, and the old land's lines fanned into that corner)
			const inside = inPoly(pt(b, Math.min(r, coastR(b) - 60)), land.polygon);
			if (inside && !cur) cur = [b, b];
			else if (inside) cur[1] = b;
			if ((!inside || b + 0.05 > land.coastTo + 20) && cur) { if (!best || cur[1] - cur[0] > best[1] - best[0]) best = cur; cur = null; }
		}
		rows.push(best);
	}
	for (let pass = 0; pass < 2; pass++) { let last = null; const order = pass ? rows.map((_, i) => rows.length - 1 - i) : rows.map((_, i) => i); for (const i of order) { if (rows[i]) last = rows[i]; else if (last) rows[i] = last; } }
	SPAN[id] = rows;
}
const unwrap = (id, b) => (byId[id].coastTo > 360 || byId[id].coastFrom > byId[id].coastTo) && b < 180 ? b + 360 : b;
const span = (id, r) => {
	const rows = SPAN[id], f = clamp((r - 900) / 20, 0, rows.length - 1.001), i = Math.floor(f), a = rows[i], b = rows[i + 1];
	const lo = a[0] + (b[0] - a[0]) * (f - i), hi = a[1] + (b[1] - a[1]) * (f - i), ins = LAND[id].inset[0] / Math.max(r, 300) / RAD, ins2 = LAND[id].inset[1] / Math.max(r, 300) / RAD;
	return [lo + ins, hi - ins2];
};

// ---- the mapping ----------------------------------------------------------------------------------------------------
/** Old (x, y) m -> round island (x, y) m. */
export function toRound(id, [x, y]) {
	const L = LAND[id], [s, t] = L.local(x, y), v = clamp((s - L.S0) / (L.S1 - L.S0), 0, 1);
	const tc = L.tCoast(s), ti = L.tInner(s), u = (t - tc) / (ti - tc);
	const din = u <= 1 ? Math.max(u, -0.02) * L.DEPTH : L.DEPTH + (t - ti);
	let b = L.mid, r = coastR(b) - COAST_IN - din;
	for (let k = 0; k < 4; k++) { const [lo, hi] = span(id, Math.max(r, 400)); b = lo + v * (hi - lo); r = coastR(b) - COAST_IN - din; }
	return pt(b, r);
}
/** Round island (x, y) m -> the old point; u (0 at the coast, 1 at the old inner edge), v (across), beyond (m of new
 *  ground past the old inner edge, 0 on the old land), inside (within the old land's span), toLo / toHi (m to the
 *  land's border on its lower and higher bearing side, along the arc). */
export function fromRound(id, [X, Y]) {
	const L = LAND[id], r = Math.hypot(X, Y), b = unwrap(id, bearingOf(X, Y)), [lo, hi] = span(id, r);
	const v = (b - lo) / (hi - lo), vc = clamp(v, 0, 1), din = coastR(b) - COAST_IN - r, u = din / L.DEPTH;
	const s = L.S0 + vc * (L.S1 - L.S0), tc = L.tCoast(s), ti = L.tInner(s);
	const t = u <= 1 ? tc + Math.max(u, -0.05) * (ti - tc) : ti + (din - L.DEPTH);
	const ins = L.inset[0] / Math.max(r, 300) / RAD, ins2 = L.inset[1] / Math.max(r, 300) / RAD;
	return { at: L.world(s, t), edge: L.world(s, ti), u, v, beyond: Math.max(0, din - L.DEPTH), inside: v >= -0.02 && v <= 1.02 && u >= -0.05,
		toLo: (b - lo + ins) * RAD * r, toHi: (hi + ins2 - b) * RAD * r };
}
/** A round island point moved a little before its zones are looked up, so the old grid's edges come out ragged (as
 *  storm_desert.mjs warpXY, its own seeds). */
const warpXY = ([x, y]) => [
	x + 150 * fbm(x / 900, y / 900, 721, 3) + 55 * fbm(x / 160, y / 160, 723, 2),
	y + 150 * fbm(x / 900, y / 900, 722, 3) + 55 * fbm(x / 160, y / 160, 724, 2),
];
/** How far past the old inner edge (m; negative on the old ground), the line wandering ~220 m over ~1.3 km. */
const beyondAt = (id, XY) => { const o = fromRound(id, warpXY(XY)); return (o.u - 1) * LAND[id].DEPTH - 220 * fbm(XY[0] / 1300, XY[1] / 1300, 725, 2); };
/** The sub-zone id at a round island point ("G1".."G5", "W1".."W6"). (The Gauntlet Road, W5, and the Grey Strand, W2,
 *  keep their own edges: a road and a shore, not ground covers.) */
export function subZoneAt(id, XY) {
	const L = LAND[id];
	if (beyondAt(id, XY) > 0) return L.inner;
	const z = oldZone(id, fromRound(id, XY).at);
	if (id === "wasteland" && (z === "5" || z === "2")) return L.letters[z];
	return L.letters[oldZone(id, fromRound(id, warpXY(XY)).at)] || Object.values(L.letters)[0];
}
/** The old ground's height along the old inner edge (just inside it, 20-60 m, where its own ground ends ragged), every
 *  4 m across, smoothed over +-spread m: one profile per land, height function and spread (a few samples per point,
 *  moving with it along a ragged edge, drew the fall to the new ground in fine stripes). */
const PROFILES = new Map();
function edgeProfile(id, height, spread) {
	const key = id + "|" + spread + "|" + (height.name || "h");
	let P = PROFILES.get(key);
	if (P) return P;
	const L = LAND[id], n = Math.ceil((L.S1 - L.S0) / 4) + 1, raw = new Float32Array(n);
	for (let i = 0; i < n; i++) { const s = L.S0 + i * 4; let a = 0; for (const back of [20, 40, 60]) a += height(L.world(s, L.tInner(s) - back)); raw[i] = a / 3; }
	const w = Math.max(1, Math.round(spread / 4)), out = new Float32Array(n);
	for (let i = 0; i < n; i++) { let a = 0, c = 0; for (let d = -w; d <= w; d++) { a += raw[clamp(i + d, 0, n - 1)]; c++; } out[i] = a / c; }
	P = (s) => { const f = clamp((s - L.S0) / 4, 0, n - 1.001), i = Math.floor(f); return out[i] + (out[i + 1] - out[i]) * (f - i); };
	PROFILES.set(key, P);
	return P;
}
/** The old ground's height on the old inner edge at a round island point's line (edgeProfile). */
export function edgeMean(id, XY, height, spread = 60) {
	const L = LAND[id], o = fromRound(id, XY), [s] = L.local(...o.edge);
	return edgeProfile(id, height, spread)(s);
}
/** The inner edge's profile at an old point's line (for blending the old ground into it near the edge). */
export function edgeAtOld(id, at, height, spread = 60) { const [s] = LAND[id].local(...at); return edgeProfile(id, height, spread)(s); }
/** A yaw (degrees, game: 0 east, 90 south) at an old point turned as the map turns it there. */
export function yawToRound(id, at, yaw) {
	const a = toRound(id, at), d = 4, b = toRound(id, [at[0] + d * Math.cos(yaw * RAD), at[1] + d * Math.sin(yaw * RAD)]);
	return Math.atan2(b[1] - a[1], b[0] - a[0]) / RAD;
}
/** The map's turn at an old point (degrees added to an old yaw; on a mirrored land the old yaw is mirrored first, -yaw,
 *  then turned: yawToRound(id, at, a) = MIRROR[id] ? turnAt - a : turnAt + a). */
export const turnAt = (id, at) => { const d = yawToRound(id, at, 0); return ((d % 360) + 540) % 360 - 180; };
/** Whether a land is mirrored by the map (a shape moved whole flips its across axis: its old local y). */
export const MIRROR = { graveyard: false, wasteland: true };
/** The map's stretch at an old point (round island m2 per old m2: how many times a scatter's density there grows). */
export const stretch = (id, p) => { const a = toRound(id, p), b = toRound(id, [p[0] + 2, p[1]]), c = toRound(id, [p[0], p[1] + 2]); return Math.abs((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])) / 4; };

// ---- the old grounds ------------------------------------------------------------------------------------------------
// The Graveyard: its runtime land's heightfield and surfaces (1 chalk .. 12 litter; 0 none). Outside its own zones (the
// sea, the Spine, the Neck) its ground is filled from the nearest of its own, each step out 0.97 of the last (its Spine
// side climbs no higher than its foot).
const GHF = GL.heightfield, GN = GHF.samples;
let GBIN = fs.readFileSync(path.join(root, "Data/lands", GHF.file));
try { GBIN = zlib.inflateSync(GBIN); } catch { /* stored raw */ }
const GH = new Float32Array(GN * GN), GSURF = new Uint8Array(GN * GN);
for (let k = 0; k < GN * GN; k++) { GH[k] = ((GBIN[k * 2] | (GBIN[k * 2 + 1] << 8)) - GHF.offset) / GHF.unitsPerMetre; GSURF[k] = GBIN[GN * GN * 2 + k]; }
{
	const GZ = LAND.graveyard.grid, letterAt = (i, j) => { const x = GHF.x0 + i * GHF.step, y = GHF.y0 + j * GHF.step, zi = Math.floor((x - GZ.x0) / GZ.cell), zj = Math.floor((y - GZ.y0) / GZ.cell); const r = GZ.rows[zj]; return (r && r[zi]) || "~"; };
	const own = (i, j) => /[1234srbf]/.test(letterAt(i, j));
	const seen = new Uint8Array(GN * GN);
	let front = [];
	for (let j = 0; j < GN; j++) for (let i = 0; i < GN; i++) { const k = j * GN + i; if (own(i, j) && GH[k] > 0.8) { seen[k] = 1; front.push(k); } }
	while (front.length) {
		const next = [];
		// (out over the sea each step 0.97 of the last; over the Spine and the Neck nearly level, 0.997: at 0.97 their
		// fill fell in grid-aligned steps from the foot's 200-600 m and drew as jagged teeth where the map read it)
		for (const k of front) { const i = k % GN, j = (k - i) / GN; for (const [di, dj] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { const p = i + di, q = j + dj; if (p < 0 || q < 0 || p >= GN || q >= GN) continue; const m = q * GN + p; if (seen[m]) continue; seen[m] = 1; GH[m] = Math.max(0.8, GH[k] * (letterAt(p, q) === "~" ? 0.97 : 0.997)); GSURF[m] = 0; next.push(m); } }
		front = next;
	}
	// (the fill copies along the grid's rows and columns: blurred over the filled cells, 24 3 x 3 passes, so it drew no
	// stripes where the mapping reads it)
	const filled = new Uint8Array(GN * GN);
	for (let j = 0; j < GN; j++) for (let i = 0; i < GN; i++) filled[j * GN + i] = own(i, j) ? 0 : 1;
	const tmp = new Float32Array(GN * GN);
	for (let pass = 0; pass < 24; pass++) {
		tmp.set(GH);
		for (let j = 1; j < GN - 1; j++) for (let i = 1; i < GN - 1; i++) {
			const k = j * GN + i;
			if (!filled[k]) continue;
			let a = 0;
			for (let dj = -1; dj <= 1; dj++) for (let di = -1; di <= 1; di++) a += tmp[k + dj * GN + di];
			GH[k] = a / 9;
		}
	}
}
const gbil = (x, y) => {
	const fx = clamp((x - GHF.x0) / GHF.step, 0, GN - 1.001), fy = clamp((y - GHF.y0) / GHF.step, 0, GN - 1.001), i = Math.floor(fx), j = Math.floor(fy), tx = fx - i, ty = fy - j, k = j * GN + i;
	return GH[k] * (1 - tx) * (1 - ty) + GH[k + 1] * tx * (1 - ty) + GH[k + GN] * (1 - tx) * ty + GH[k + GN + 1] * tx * ty;
};
export const HEIGHT_G = +(process.env.GW_HEIGHT_G || 1), HEIGHT_W = +(process.env.GW_HEIGHT_W || 1);
export const graveOldRaw = ([x, y]) => gbil(x, y);
// (the subsidence pits (3 m deep, 3.2 m round, eased out to 9 m) filled to their rims: the round island digs them again at
// their mapped spots, round; through the map they came out as troughs)
const SUBS = (OLD_GRAVE.hazards.subsidence || []).map(([x, y, top]) => ({ x, y, top }));
const SUB_GRID = new Map();
for (const s of SUBS) { const k = Math.floor(s.x / 20) + "," + Math.floor(s.y / 20); (SUB_GRID.get(k) || SUB_GRID.set(k, []).get(k)).push(s); }
export function graveOldHeight([x, y]) {
	let h = gbil(x, y);
	for (let dj = -1; dj <= 1; dj++) for (let di = -1; di <= 1; di++) for (const s of SUB_GRID.get((Math.floor(x / 20) + di) + "," + (Math.floor(y / 20) + dj)) || []) {
		const d = Math.hypot(x - s.x, y - s.y);
		if (d < 9) h = Math.max(h, s.top + (h - s.top) * smoothC(5, 9, d));
	}
	return 1 + HEIGHT_G * h;
}
/** The Graveyard's old surface class at an old point (1 chalk, 2 soil, 3 flag, 4 bone, 5 lime, 6 pave, 7 shingle, 8 cliff,
 *  9 bed, 10 asphodel, 11 grey, 12 litter; 0 none: its zone's own ground). */
export const graveOldSurface = ([x, y]) => { const i = Math.round(clamp((x - GHF.x0) / GHF.step, 0, GN - 1)), j = Math.round(clamp((y - GHF.y0) / GHF.step, 0, GN - 1)); const s = GSURF[j * GN + i]; return s === 255 ? 0 : s; };
// The Wasteland: its function's ground; past its south shore, the sea's floor is the round island's (its ground there is
// the beach's metre).
export function wasteOldHeight([x, y]) { return Math.max(1, 1 + HEIGHT_W * (wasteOldRaw([x, y], true) - 1)); }

// ---- the layout: every old place at its round island spot ----------------------------------------------------------
const MAIN = process.argv[1] && import.meta.url === pathToFileURL(path.resolve(process.argv[1])).href;
if (MAIN) {
	const t0 = Date.now();
	const mapAt = (id, o) => {
		const at = toRound(id, o.at);
		return { id: o.id, name: o.name, kind: o.kind, at: at.map((v) => +v.toFixed(1)), old: o.at, yaw: o.yaw != null ? +yawToRound(id, o.at, o.yaw).toFixed(1) : undefined, zone: subZoneAt(id, at), landmark: o.landmark || undefined };
	};
	const G = OLD_GRAVE, W = OLD_WASTE;
	const layout = { _comment: "Generated by Tools/terrain/grave_waste.mjs: the Graveyard's and the Wasteland's places at their round island spots (map metres; yaw turned with the map; zone = the round island sub-zone). A review listing beside the SVG map: the content builders map with toRound themselves.", lands: {
		graveyard: {
			depth: LAND.graveyard.DEPTH,
			sites: G.sites.map((s) => mapAt("graveyard", { id: s.id, name: s.name, kind: s.kind, at: [s.x, s.y], yaw: s.yaw, landmark: s.landmark })),
			shrines: (G.shrines || []).filter((s) => typeof s.x === "number").map((s) => mapAt("graveyard", { id: s.id, name: s.name, kind: s.kind || "shrine", at: [s.x, s.y], yaw: s.yaw })),
			kit: (G.kit || []).filter((s) => typeof s.x === "number").map((s, i) => mapAt("graveyard", { id: s.id || `${s.kind}_${i}`, kind: s.kind, at: [s.x, s.y], yaw: s.yaw })),
			camps: GL.camps.list.map((c, i) => mapAt("graveyard", { id: `camp_${i + 1}`, kind: "camp", at: [c[0], c[1]], yaw: c[2] })),
		},
		wasteland: {
			depth: LAND.wasteland.DEPTH,
			pois: W.pois.map((p) => mapAt("wasteland", { id: p.id, name: p.name, kind: p.kind, at: p.at, landmark: p.landmark })),
			rifts: W.rifts.list.map((r) => mapAt("wasteland", { id: r.id, kind: "rift", at: r.at })),
		},
	} };
	fs.writeFileSync(path.join(root, "Tools/terrain/grave_waste_layout.json"), JSON.stringify(layout, null, 1));
	const COL = { G1: "#8a9a6a", G2: "#6f7a5c", G3: "#cfc6ae", G4: "#5e6650", G5: "#9aa07c", G6: "#b8b2a4",
		W1: "#5a5560", W2: "#2c2c30", W3: "#8c8594", W4: "#6e5a80", W5: "#c9c3b8", W6: "#7a6e84" };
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
		for (const c of land.camps) { const [px, py] = P(Array.isArray(c) ? c : c.at); out.push(`<circle cx='${px}' cy='${py}' r='4' fill='#fff' stroke='#000'/>`); }
		const L2 = layout.lands[id];
		for (const s of [...(L2.sites || []), ...(L2.pois || [])]) { const [px, py] = P(s.at); out.push(`<circle cx='${px}' cy='${py}' r='${s.landmark ? 4 : 2.4}' fill='${s.landmark ? "#e33" : "#fa0"}' stroke='#000' stroke-width='0.4'/>${s.landmark ? `<text x='${+px + 5}' y='${+py + 3}' font-size='8' font-family='Segoe UI'>${s.name || s.id}</text>` : ""}`); }
		for (const s of [...(L2.camps || [])]) { const [px, py] = P(s.at); out.push(`<rect x='${+px - 3}' y='${+py - 3}' width='6' height='6' fill='#0af' stroke='#000' stroke-width='0.4'/>`); }
		for (const s of [...(L2.rifts || [])]) { const [px, py] = P(s.at); out.push(`<circle cx='${px}' cy='${py}' r='2' fill='#40f'/>`); }
	}
	let ly = 30;
	for (const [k, c] of Object.entries(COL)) { out.push(`<rect x='1010' y='${ly - 10}' width='12' height='12' fill='${c}'/><text x='1028' y='${ly}' font-size='11' font-family='Segoe UI'>${k}</text>`); ly += 16; }
	fs.writeFileSync(path.join(root, "Docs/design/grave_waste_map.svg"), `<svg xmlns='http://www.w3.org/2000/svg' width='1080' height='1060' viewBox='0 0 1080 1060'><rect width='100%' height='100%' fill='#f4f1ea'/>${out.join("")}</svg>`);
	const zc = {}; for (const id of Object.keys(LAND)) for (const s of [...(layout.lands[id].sites || []), ...(layout.lands[id].pois || [])]) zc[s.zone] = (zc[s.zone] || 0) + 1;
	console.log(`graveyard: ${layout.lands.graveyard.sites.length} sites, ${layout.lands.graveyard.kit.length} kit; wasteland: ${layout.lands.wasteland.pois.length} pois; by zone ${JSON.stringify(zc)}; ${((Date.now() - t0) / 1000).toFixed(1)} s`);
}
