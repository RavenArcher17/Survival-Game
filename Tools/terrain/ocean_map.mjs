// The Ocean & reefs moved onto the round island (slice 10, the last land above ground; the standing plan, Raven 11-25:
// "start on any 2 slices that are above ground do them all the way through the same way we did the first couple").
// On the Old Island it is a strip of the east coast (Tools/terrain/ocean.mjs; Data/lands/ocean.json + ocean_ground.bin,
// Data/ocean.json): the Spine's ridge at its back (crest 430-480 m at x 0-100 m), the Salt Terraces falling east in
// benches, the Blowhole Shelf and the White Strand at the coast (x ~1850), then its sea, as much of it as its land: the
// kelp shelf, the reef crest, the slope, the Blue Wall and the abyss to x 4400 (-90 m). Most of its places are in that
// sea (the Drowned Hall, the Kelp Cathedral, the Whale Fall, Lazarus Deep), so here the sea moves too, not only the land.
// As grave_waste.mjs: every old point is put in normalised terms, v across the land (0..1 between fixed edges) and u in
// from its coast (0 at the coast, 1 at the Spine's crest, row by row), and lands at the same (v, u) of its wedge, u over
// DEPTH m in from the coast; past u = 1 is new ground, O6 the Saltgate Vale, down to the meadow. Out from the coast
// (u < 0) the old sea lands as far out as it was for its first SEA_KEEP m (the kelp, the reef crest and its lagoons),
// the rest (the slope, the Blue Wall, the abyss) pressed into the room left inside the island's ground (its heightfield
// ends 6.6 km out).
//   Across: the old south (the Mangrove Mouth, the estuary; v 0) on the Swamp's side, the old north (the Blowhole Shelf,
//   Barnacle Cove, Siren's Hollow under the Chain Cliffs; v 1) on the Graveyard's: MIRRORED (turned without a mirror its
//   north would sit against the Swamp's delta and its mangroves against the Graveyard's chalk).
//   Heights: the Spine's excess over its 60 m foot is scaled by SPINE_K (its crest ~320 m, the Graveyard's Spine face
//   beside it 312 m) and eased away toward the Swamp's side (its 2-10 m ground there); the terraces, the shore and the
//   sea keep their heights (the places on them are set by the sea's level).
//   The lake's stream (round_island.mjs) leaves the meadow down the Vale and runs to the sea through Saltgate, the pass
//   in the Spine, cut down to a water gap, and out by the Gate Inlet: its way from the gap is written here
//   (Tools/terrain/ocean_stream.json, read by round_island.mjs).
//   node Tools/terrain/ocean_map.mjs   -> Tools/terrain/ocean_stream.json (and a summary)
import fs from "fs";
import path from "path";
import zlib from "zlib";
import { fileURLToPath, pathToFileURL } from "url";
import * as RI from "./round_island.mjs";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
const read = (p) => JSON.parse(fs.readFileSync(path.join(root, p), "utf8"));
const { RAD, coastR, byId, bearingOf, pt } = RI;
const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
const smoothC = (a, b, x) => { const t = clamp((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); };
const COAST_IN = 40;
export const SPINE_K = 0.62, SPINE_FOOT = 60;
const SEA_KEEP = 1000, OLD_SEA = 2550, HALF = 6600, EDGE_MARGIN = 60;

// ---- the old land -----------------------------------------------------------------------------------------------------
const OL = read("Data/lands/ocean.json");
export const OLD_OCEAN = read("Data/ocean.json");
const HF = OL.heightfield, HN = HF.samples;
let BIN = fs.readFileSync(path.join(root, "Data/lands", HF.file));
try { BIN = zlib.inflateSync(BIN); } catch { /* stored raw */ }
const RAW = new Float32Array(HN * HN);
for (let k = 0; k < HN * HN; k++) RAW[k] = ((BIN[k * 2] | (BIN[k * 2 + 1] << 8)) - HF.offset) / HF.unitsPerMetre;
const SURFB = HF.surface ? BIN.subarray(HN * HN * 2, HN * HN * 3) : null;
/** The old ground's raw height (m) at an old point, bilinear on its 5 m samples. */
export function oceanRaw(x, y) {
	const fx = clamp((x - HF.x0) / HF.step, 0, HN - 1.001), fy = clamp((y - HF.y0) / HF.step, 0, HN - 1.001), i = Math.floor(fx), j = Math.floor(fy), a = fx - i, b = fy - j, k = j * HN + i;
	return (RAW[k] * (1 - a) + RAW[k + 1] * a) * (1 - b) + (RAW[k + HN] * (1 - a) + RAW[k + HN + 1] * a) * b;
}
/** The old surface id (Data/lands/ocean.json surfaces: 1 sand .. 20 dune; 0 none, 255 hidden) at an old point. */
export function oceanOldSurface(x, y) {
	if (!SURFB) return 0;
	const i = clamp(Math.round((x - HF.x0) / HF.step), 0, HN - 1), j = clamp(Math.round((y - HF.y0) / HF.step), 0, HN - 1);
	return SURFB[j * HN + i];
}

// ---- the old zone grid, cut at the Spine's crest ----------------------------------------------------------------------
// Letters: p the Spine, t O3 the Salt Terraces, h O2 the Blowhole Shelf, s O1 the White Strand, k O4 the Kelp Forest,
// r O5 the Reef and the Drop; "~" none (the straits north and south, the west sea past the Spine).
const Z0 = OL.zoneGrid;
const GRID = (() => {
	const G = { ...Z0, rows: Z0.rows.map((r) => (Array.isArray(r) ? r.join("") : String(r))) };
	const crest = new Array(G.height).fill(null);
	for (let j = 0; j < G.height; j++) {
		const y = G.y0 + (j + 0.5) * G.cell;
		let best = -1e9, bx = null;
		for (let i = 0; i < G.width; i++) {
			if (G.rows[j][i] !== "p") continue;
			const x = G.x0 + (i + 0.5) * G.cell, h = oceanRaw(x, y);
			if (h > best) { best = h; bx = x; }
		}
		if (bx !== null && best > 250) crest[j] = bx;
	}
	// (Saltgate's rows, the pass: the crest of the ridge rows either side, between them)
	const has = crest.map((c, j) => c !== null || G.rows[j].includes("p"));
	for (let j = 0; j < G.height; j++) if (crest[j] === null && has[j]) {
		let a = j - 1, b = j + 1;
		while (a >= 0 && crest[a] === null) a--;
		while (b < G.height && crest[b] === null) b++;
		crest[j] = a >= 0 && b < G.height && crest[b] !== null ? crest[a] + (crest[b] - crest[a]) * (j - a) / (b - a) : a >= 0 ? crest[a] : crest[b];
	}
	G.crest = crest;
	G.rows = G.rows.map((r, j) => r.split("").map((c, i) => (c === "p" && G.x0 + (i + 0.5) * G.cell < crest[j] ? "~" : c)).join(""));
	return G;
})();
const LANDRX = /[pthskr]/, ONLAND = /[pths]/;
/** The old zone letter at an old point ("~" outside). */
export function oceanOldLetter([x, y]) {
	const i = Math.floor((x - GRID.x0) / GRID.cell), j = Math.floor((y - GRID.y0) / GRID.cell);
	return i >= 0 && j >= 0 && i < GRID.width && j < GRID.height ? GRID.rows[j][i] : "~";
}

// ---- the old coast and the crest per line ---------------------------------------------------------------------------
// Local terms: s across = -y (north larger), t inward = -x (west larger): a mirror. The coast is the old file's own
// coast line (x by y), the crest the zone grid's, both smoothed along the land.
const local = (x, y) => [-y, -x], world = (s, t) => [-t, -s];
const S0 = 5815, S1 = 7915;
const COAST = OLD_OCEAN.coast.slice().sort((a, b) => a[1] - b[1]);
const coastXAt = (y) => {
	if (y <= COAST[0][1]) return COAST[0][0];
	for (let i = 1; i < COAST.length; i++) if (y <= COAST[i][1]) { const [ax, ay] = COAST[i - 1], [bx, by] = COAST[i]; return ax + (bx - ax) * (y - ay) / (by - ay); }
	return COAST[COAST.length - 1][0];
};
const LINE = 10, NL = Math.ceil((S1 - S0) / LINE) + 1, TC = new Float32Array(NL), TI = new Float32Array(NL);
{
	const rawC = new Float32Array(NL), rawI = new Float32Array(NL);
	for (let n = 0; n < NL; n++) {
		const s = S0 + n * LINE, y = -s, j = clamp(Math.floor((y - GRID.y0) / GRID.cell), 0, GRID.height - 1);
		rawC[n] = -coastXAt(y);
		rawI[n] = -(GRID.crest[j] ?? GRID.x0);
	}
	// (the coast over +-40 m, the crest over +-150 m: a ragged crest line drew the Vale's fall in stripes across it)
	const sm = (src, w, dst) => { for (let n = 0; n < NL; n++) { let a = 0, c = 0; for (let d = -w; d <= w; d++) { a += src[clamp(n + d, 0, NL - 1)]; c++; } dst[n] = a / c; } };
	sm(rawC, 4, TC); sm(rawI, 15, TI);
}
const lineAt = (arr, s) => { const f = clamp((s - S0) / LINE, 0, NL - 1.001), n = Math.floor(f); return arr[n] + (arr[n + 1] - arr[n]) * (f - n); };
const tCoast = (s) => lineAt(TC, s), tInner = (s) => lineAt(TI, s);
export const DEPTH = +(process.env.OC_DEPTH || 2200);

// ---- the wedge: its span of bearings at a radius (as grave_waste.mjs), and the room for the sea ---------------------
const LAND = byId.ocean;
const SPAN = [];
for (let r = 900; r <= 6600; r += 20) {
	let best = null, cur = null;
	for (let b = LAND.coastFrom - 20; b <= LAND.coastTo + 20; b += 0.05) {
		const inside = RI.inPoly(pt(b, Math.min(r, coastR(b) - 60)), LAND.polygon);
		if (inside && !cur) cur = [b, b];
		else if (inside) cur[1] = b;
		if ((!inside || b + 0.05 > LAND.coastTo + 20) && cur) { if (!best || cur[1] - cur[0] > best[1] - best[0]) best = cur; cur = null; }
	}
	SPAN.push(best);
}
for (let pass = 0; pass < 2; pass++) { let last = null; const order = pass ? SPAN.map((_, i) => SPAN.length - 1 - i) : SPAN.map((_, i) => i); for (const i of order) { if (SPAN[i]) last = SPAN[i]; else if (last) SPAN[i] = last; } }
const INSET = 45;
const span = (r) => {
	const f = clamp((r - 900) / 20, 0, SPAN.length - 1.001), i = Math.floor(f), a = SPAN[i], b = SPAN[i + 1];
	const lo = a[0] + (b[0] - a[0]) * (f - i), hi = a[1] + (b[1] - a[1]) * (f - i), ins = INSET / Math.max(r, 300) / RAD;
	return [lo + ins, hi - ins];
};
/** How far out from the wedge's mapped coast (the old coast's place, COAST_IN in from the island's) the island's ground
 *  reaches along a bearing, less a margin: the room for the old sea. */
const ROOM = new Map();
const roomAt = (b) => {
	const key = Math.round(b * 4);
	let v = ROOM.get(key);
	if (v === undefined) {
		const [cx, cy] = pt(b, 1000), dx = cx / 1000, dy = cy / 1000, lim = HALF - EDGE_MARGIN;
		const rEdge = Math.min(Math.abs(dx) > 1e-6 ? lim / Math.abs(dx) : 1e9, Math.abs(dy) > 1e-6 ? lim / Math.abs(dy) : 1e9);
		v = rEdge - (coastR(b) - COAST_IN);
		ROOM.set(key, v);
	}
	return v;
};
/** The old sea's distance out (m from its coast) pressed into the room along a bearing, and back. */
const seaK = (b) => clamp((roomAt(b) - SEA_KEEP - 30) / (OLD_SEA - SEA_KEEP), 0.15, 1);
const seaOut = (d, b) => (d <= SEA_KEEP ? d : SEA_KEEP + (d - SEA_KEEP) * seaK(b));
const seaIn = (d, b) => (d <= SEA_KEEP ? d : SEA_KEEP + (d - SEA_KEEP) / seaK(b));

// ---- the mapping ------------------------------------------------------------------------------------------------------
/** Old (x, y) m -> round island (x, y) m. */
export function toRound([x, y]) {
	const [s, t] = local(x, y), v = clamp((s - S0) / (S1 - S0), 0, 1), tc = tCoast(s), ti = tInner(s);
	let b = (LAND.coastFrom + LAND.coastTo) / 2, r = 0;
	for (let k = 0; k < 5; k++) {
		const din = t >= tc ? (t <= ti ? (t - tc) / (ti - tc) * DEPTH : DEPTH + (t - ti)) : -seaOut(tc - t, b);
		r = coastR(b) - COAST_IN - din;
		const [lo, hi] = span(Math.max(r, 400));
		b = lo + v * (hi - lo);
	}
	const din = t >= tc ? (t <= ti ? (t - tc) / (ti - tc) * DEPTH : DEPTH + (t - ti)) : -seaOut(tc - t, b);
	return pt(b, coastR(b) - COAST_IN - din);
}
/** Round island (x, y) m -> { at: the old point, u (0 at the coast, 1 at the crest; negative out at sea), v, beyond (m of
 *  new ground past the crest, 0 on the old land), out (m out at sea from the old coast's place, 0 on land) }. */
export function fromRound([X, Y]) {
	const r = Math.hypot(X, Y), b = bearingOf(X, Y), [lo, hi] = span(r);
	const v = (b - lo) / (hi - lo), vc = clamp(v, 0, 1), din = coastR(b) - COAST_IN - r;
	const s = S0 + vc * (S1 - S0), tc = tCoast(s), ti = tInner(s);
	let t, u;
	if (din >= 0) { u = din / DEPTH; t = u <= 1 ? tc + u * (ti - tc) : ti + (din - DEPTH); }
	else { const d = seaIn(-din, b); t = tc - d; u = -d / (ti - tc); }
	return { at: world(s, t), u, v, beyond: Math.max(0, din - DEPTH), out: Math.max(0, -din) };
}
/** A yaw (degrees, game: 0 east, 90 south) at an old point turned as the map turns it there (mirrored: -yaw, turned). */
export function yawToRound(at, yaw) {
	const a = toRound(at), d = 4, b = toRound([at[0] + d * Math.cos(yaw * RAD), at[1] + d * Math.sin(yaw * RAD)]);
	return Math.atan2(b[1] - a[1], b[0] - a[0]) / RAD;
}
export const turnAt = (at) => { const d = yawToRound(at, 0); return ((d % 360) + 540) % 360 - 180; };
export const MIRROR = true;
/** A thing laid out about an old middle moves whole (the caves' and the Hall's rooms, the Pound): its middle by the map,
 *  an old world-axis offset mirrored and turned by the map's turn there (the map itself stretches the land ~1.2x in from
 *  the coast: a round thing mapped point by point comes out oval). offset(dx, dy) -> the new offset, place(dx, dy) -> the
 *  new point, back(X, Y) -> the old point a new one stands for. */
export function rigidAt(at) {
	const [CX, CY] = toRound(at), t = turnAt(at) * RAD, c = Math.cos(t), s = Math.sin(t), m = MIRROR ? -1 : 1;
	const offset = (dx, dy) => { const ey = dy * m; return [dx * c - ey * s, dx * s + ey * c]; };
	return {
		centre: [CX, CY], offset,
		place: (dx, dy) => { const [ox, oy] = offset(dx, dy); return [CX + ox, CY + oy]; },
		back: (X, Y) => { const DX = X - CX, DY = Y - CY; return [at[0] + DX * c + DY * s, at[1] + (-DX * s + DY * c) * m]; },
	};
}

// ---- the old ground as it stands in the wedge ------------------------------------------------------------------------
/** The old ground's height (m) at an old point as it stands on the round island: the Spine's excess over its foot
 *  scaled (SPINE_K) and eased away toward the old south end (the Swamp's side), its straits filled from the land beside
 *  them, the sea past the old frame at the abyss's depth. */
export function oceanOldHeight([x, y]) {
	let h = oceanRaw(clamp(x, HF.x0, 4395), clamp(y, -7930, -5800));
	// (the old south end, y -5800: the Spine stood 410 m at its foot against the strait; the Swamp's side is 2-10 m. Eased
	// over 1.2 km of the old land: over 600 m it ended in a blunt lobe)
	if (h > SPINE_FOOT) h = SPINE_FOOT + (h - SPINE_FOOT) * SPINE_K * smoothC(-5830, -7000, y);
	return h;
}
/** The old zone at a round island point: "s" "h" "t" "k" "r" "p" as the old grid (filled from the nearest of the old land
 *  at its very edges), or "6" past the crest (O6, the Vale). */
const FILLED = (() => {
	const G = GRID, f = G.rows.map((r) => r.split(""));
	let front = [];
	for (let j = 0; j < G.height; j++) for (let i = 0; i < G.width; i++) if (LANDRX.test(f[j][i])) front.push([i, j]); else f[j][i] = null;
	while (front.length) {
		const next = [];
		for (const [i, j] of front) for (const [di, dj] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) {
			const a = i + di, b = j + dj;
			if (a < 0 || b < 0 || a >= G.width || b >= G.height || f[b][a] !== null) continue;
			f[b][a] = f[j][i]; next.push([a, b]);
		}
		front = next;
	}
	return f;
})();
export function oldZoneFilled([x, y]) {
	const G = GRID, i = clamp(Math.floor((x - G.x0) / G.cell), 0, G.width - 1), j = clamp(Math.floor((y - G.y0) / G.cell), 0, G.height - 1);
	return FILLED[j][i] || "r";
}
/** The sub-zone id at a round island point (O1..O7; O6 the Vale past the crest, O7 the Spine). */
const ZONE_OF = { s: "O1", h: "O2", t: "O3", k: "O4", r: "O5", p: "O7" };
export function subZoneAt(XY) {
	const o = fromRound(XY);
	if (o.beyond > 60 * (1 + RI.fbm(XY[0] / 700, XY[1] / 700, 731, 2))) return "O6";
	return ZONE_OF[oldZoneFilled(o.at)] || "O3";
}
/** The crest's height along the old inner edge (just inside it), smoothed over +-spread m along the land: the Vale
 *  falls from it. */
const PROFILES = new Map();
export function edgeMean(XY, spread = 150) {
	let P = PROFILES.get(spread);
	if (!P) {
		const n = Math.ceil((S1 - S0) / 4) + 1, raw = new Float32Array(n), out = new Float32Array(n);
		for (let i = 0; i < n; i++) { const s = S0 + i * 4; let a = 0; for (const back of [10, 25, 45]) a += oceanOldHeight(world(s, tInner(s) - back)); raw[i] = a / 3; }
		const w = Math.max(1, Math.round(spread / 4));
		for (let i = 0; i < n; i++) { let a = 0, c = 0; for (let d = -w; d <= w; d++) { a += raw[clamp(i + d, 0, n - 1)]; c++; } out[i] = a / c; }
		P = (s) => { const f = clamp((s - S0) / 4, 0, n - 1.001), i = Math.floor(f); return out[i] + (out[i + 1] - out[i]) * (f - i); };
		PROFILES.set(spread, P);
	}
	const o = fromRound(XY);
	return P(S0 + clamp(o.v, 0, 1) * (S1 - S0));
}

// ---- the stream's way from Saltgate to the sea ------------------------------------------------------------------------
// From the pass's saddle (on the crest) down Saltgate's valley to the Gate Inlet's head, along the inlet to the old
// coast and on out over the reef flat (300 m), in round island metres, every ~12 m.
export function streamWay() {
	const SG = OLD_OCEAN.saltgate, IN = OLD_OCEAN.inlet;
	const saddle = SG.reduce((m, p) => (p[2] > m[2] ? p : m), SG[0]);
	const pts = SG.filter((p) => p[0] >= saddle[0]).map((p) => [p[0], p[1]]);
	for (const p of IN) if (p[0] > pts[pts.length - 1][0] + 5) pts.push([p[0], p[1]]);
	const last = pts[pts.length - 1];
	pts.push([last[0] + 300, last[1]]);
	const out = [];
	for (let i = 1; i < pts.length; i++) {
		const [ax, ay] = pts[i - 1], [bx, by] = pts[i], n = Math.max(1, Math.ceil(Math.hypot(bx - ax, by - ay) / 12));
		for (let k = i === 1 ? 0 : 1; k <= n; k++) out.push(toRound([ax + (bx - ax) * k / n, ay + (by - ay) * k / n]).map((v) => +v.toFixed(1)));
	}
	return { gap: toRound([saddle[0], saddle[1]]).map((v) => +v.toFixed(1)), way: out };
}

const isMain = process.argv[1] && pathToFileURL(process.argv[1]).href === import.meta.url;
if (isMain) {
	const W = streamWay();
	fs.writeFileSync(path.join(root, "Tools/terrain/ocean_stream.json"), JSON.stringify({ _comment: "Written by Tools/terrain/ocean_map.mjs: the lake's stream's way from Saltgate's saddle (gap) down its valley and the Gate Inlet to the sea, round island metres (round_island.mjs bends the stream to it).", ...W }));
	const r = (p) => p.map((v) => Math.round(v)).join(",");
	console.log(`ocean map: depth ${DEPTH} m, spine x${SPINE_K}; sea kept ${SEA_KEEP} m, pressed x${seaK(LAND.coastFrom + 2).toFixed(2)} (Swamp side) .. x${seaK((LAND.coastFrom + LAND.coastTo) / 2).toFixed(2)} .. x${seaK(LAND.coastTo - 2).toFixed(2)} (Graveyard side)`);
	console.log(`stream way: gap ${r(W.gap)}, ${W.way.length} points to ${r(W.way[W.way.length - 1])}`);
	for (const [id, at] of [["saddle", [73.8, -6786]], ["inlet head", [960, -6839]], ["pound", [1000, -7348]], ["drowned hall", [2600, -6654]], ["reef lighthouse", [2700, -7261]], ["whale fall", [3620, -6300]], ["mangrove mouth", [1500, -5850]], ["barnacle cove", [1840, -7700]]]) {
		const p = toRound(at), back = fromRound(p);
		console.log(`  ${id.padEnd(16)} old ${r(at)} -> ${r(p)} (bearing ${bearingOf(...p).toFixed(1)}, back ${r(back.at)}, u ${back.u.toFixed(2)})`);
	}
}
