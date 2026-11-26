// The Storm peaks and the Desert moved onto the round island (slices 6 and 7; Raven 11-26: "keep going", the standing plan
// "start on any 2 slices that are above ground do them all the way through the same way we did the first couple"). Each
// was a land of its own on the Old Island's continent, north of the island: the Storm peaks a landscape
// (Tools/terrain/storm_peaks.mjs, imported here for its ground, zones and data), the Desert a runtime land (Data/desert.json,
// Data/lands/desert.json + desert_ground.bin). As Tools/terrain/forest_swamp.mjs: every old point is put in normalised
// terms, v across the land (0..1, between fixed edges) and u in from its coast (0 at the coast, 1 at the old land's inner
// edge, line by line from its zone grid), and lands at the same (v, u) of its wedge, u over DEPTH m in from the coast.
// Past u = 1 is new ground down to the meadow (P7's foot, D6).
//   Both old lands have their coast to the west and their inland to the east: a turn with no mirror (facing inland, the
//   old north on the left, the higher bearing), so each keeps its neighbours:
//   Storm peaks: its west coast to the coast, the Crown's crest inland (its sheer east face down to the old sea, "e", is
//     none of it: past the crest P7 the Crown's Foot falls in spurs to the meadow, Stormgut its way down); across
//     south (0: the Ash Sound shore, the Volcanic's side) .. north (1: the Rope Bridges' gorges, Stormgut, the Desert's
//     side). Its heights x HEIGHT_P (the Spire 1,630 m on the old continent).
//   Desert: its west coast (the Wreck Strand) to the coast, the Spine (the Saltgate's ramp, the White Pan's east)
//     inland; across south (0: the Red Canyons against the Storm peaks' rib) .. north (1: the Haboob Wall, the Forest's
//     side).
// Every place keeps its size; its position and its yaw follow the map (yaws turned by the local turn of the map).
//   node Tools/terrain/storm_desert.mjs   -> Tools/terrain/storm_desert_layout.json, Docs/design/storm_desert_map.svg
import fs from "fs";
import path from "path";
import { fileURLToPath, pathToFileURL } from "url";
import * as RI from "./round_island.mjs";
import { stormHeight, stormZone, stormData } from "./storm_peaks.mjs";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
const read = (p) => JSON.parse(fs.readFileSync(path.join(root, p), "utf8"));
const { RAD, coastR, byId, bearingOf, pt, fbm, inPoly } = RI;
const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
const smooth = (a, b, x) => { const t = clamp((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); };
const COAST_IN = 40;

// ---- the old lands: zone grids, their lines' extents ---------------------------------------------------------------
const DL = read("Data/lands/desert.json");
const OLD = { storm_peaks: stormData, desert: read("Data/desert.json") };
export const OLD_STORM = stormData, OLD_DESERT = OLD.desert;
const gridOf = (Z) => ({ ...Z, rows: Z.rows.map((r) => (Array.isArray(r) ? r.join("") : String(r))) });
// (local: s across = -y, north larger; t inward = x, east larger. world: back.)
const LOCAL = (x, y) => [-y, x], WORLD = (s, t) => [t, -s];
const LAND = {
	storm_peaks: {
		grid: gridOf(stormData.zones), land: /[123456]/, local: LOCAL, world: WORLD,
		// (across: the Ash Sound's shore at y -2,420 .. the north coast at -5,660; the neck to the Old Island south of it is left out)
		S0: 2420, S1: 5660, DEPTH: +(process.env.SD_DEPTH_P || 2900), mid: 302.6, inset: [45, 45],
		letters: { 1: "P1", 2: "P2", 3: "P3", 4: "P4", 5: "P5", 6: "P6", e: "P7" }, inner: "P7",
	},
	desert: {
		grid: gridOf(DL.zoneGrid), land: /[seopcw]/, local: LOCAL, world: WORLD,
		// (across: the Red Canyons' south edge at y -5,680 .. the Haboob Wall's north at -7,790)
		S0: 5680, S1: 7790, DEPTH: +(process.env.SD_DEPTH_D || 3200), mid: 349.3, inset: [45, 45],
		letters: { s: "D1", e: "D2", o: "D3", p: "DP", c: "D4", w: "D5" }, inner: "D6",
	},
};
for (const L of Object.values(LAND)) {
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
	// The zone grid with its sea cells filled from the nearest land cell (for points mapped just off the old land).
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
/** The old zone letter at an old point as the old land had it ("~" for its sea). */
export const oldZoneRaw = (id, [x, y]) => {
	const G = LAND[id].grid, i = Math.floor((x - G.x0) / G.cell), j = Math.floor((y - G.y0) / G.cell);
	return i < 0 || j < 0 || i >= G.width || j >= G.height ? "~" : G.rows[j][i];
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
	for (let pass = 0; pass < 2; pass++) { let last = null; const order = pass ? rows.map((_, i) => rows.length - 1 - i) : rows.map((_, i) => i); for (const i of order) { if (rows[i]) last = rows[i]; else if (last) rows[i] = last; } }
	SPAN[id] = rows;
}
// (the Desert's span runs over north, 323 .. 376 degrees: bearings kept continuous across 0)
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
/** A round island point moved a little (~150 m bends over ~900 m, ~55 m tongues over ~160 m) before its zones are looked
 *  up, so the old grid's edges come out ragged (as forest_swamp.mjs warpXY, its own seeds). */
const warpXY = ([x, y]) => [
	x + 150 * fbm(x / 900, y / 900, 621, 3) + 55 * fbm(x / 160, y / 160, 623, 2),
	y + 150 * fbm(x / 900, y / 900, 622, 3) + 55 * fbm(x / 160, y / 160, 624, 2),
];
/** How far past the old inner edge (m; negative on the old ground), the line wandering ~220 m over ~1.3 km. */
const beyondAt = (id, XY) => { const o = fromRound(id, warpXY(XY)); return (o.u - 1) * LAND[id].DEPTH - 220 * fbm(XY[0] / 1300, XY[1] / 1300, 625, 2); };
/** The sub-zone id at a round island point ("P1".."P7", "D1".."D6", "DP" the White Pan). */
export function subZoneAt(id, XY) {
	const L = LAND[id];
	if (beyondAt(id, XY) > 0) return L.inner;
	// (the Pan and the Spire keep their own edges: they are landforms, not ground covers)
	const o = fromRound(id, id === "desert" || id === "storm_peaks" ? XY : warpXY(XY));
	const z = oldZone(id, o.at);
	if ((id === "desert" && z === "p") || (id === "storm_peaks" && (z === "6" || z === "5"))) return L.letters[z];
	return L.letters[oldZone(id, fromRound(id, warpXY(XY)).at)] || Object.values(L.letters)[0];
}
/** The old ground's height on the old inner edge at a round island point's line, averaged over +-spread m across (the
 *  new inner ground falls from it: one line's own 4 m bumps, stretched down the fall, drew radial streaks). */
export function edgeMean(id, XY, height, spread = 60) {
	const L = LAND[id], o = fromRound(id, XY), [s] = L.local(...o.edge);
	let a = 0, n = 0;
	for (let d = -spread; d <= spread; d += spread / 3) { const q = clamp(s + d, L.S0, L.S1); a += height(L.world(q, L.tInner(q) - 6)); n++; }
	return a / n;
}
/** A yaw (degrees, game: 0 east, 90 south) at an old point turned as the map turns it there. */
export function yawToRound(id, at, yaw) {
	const a = toRound(id, at), d = 4, b = toRound(id, [at[0] + d * Math.cos(yaw * RAD), at[1] + d * Math.sin(yaw * RAD)]);
	return Math.atan2(b[1] - a[1], b[0] - a[0]) / RAD;
}
/** The map's turn at an old point (degrees added to an old yaw). */
export const turnAt = (id, at) => { const d = yawToRound(id, at, 0); return ((d % 360) + 540) % 360 - 180; };

// ---- the old grounds ------------------------------------------------------------------------------------------------
// The Storm peaks: the old landscape's heights x HEIGHT_P (its shapes kept: the gorges, the needles, the Crown). Its sea
// (-14 m) where a point maps just off the old coast takes the land's height a little inland (no pits behind the beach).
export const HEIGHT_P = +(process.env.SD_HEIGHT_P || 0.7);
export const stormOldRaw = ([x, y]) => stormHeight(x, y);
// (its sea filled from the nearest land on an 8 m grid, each step out 0.9 of the last: its north coast's cliffs lie
// along the Desert's border, its south shore along the Volcanic's)
const PF = (() => {
	const X0 = stormData.frame.x0, Y0 = stormData.frame.y0, S = 8, n = Math.floor((stormData.frame.samples - 1) * stormData.frame.step / S) + 1;
	const a = new Float32Array(n * n), seen = new Uint8Array(n * n);
	let front = [];
	for (let j = 0; j < n; j++) for (let i = 0; i < n; i++) { const k = j * n + i, h = stormHeight(X0 + i * S, Y0 + j * S); if (h >= 1.5) { a[k] = h; seen[k] = 1; front.push(k); } }
	while (front.length) {
		const next = [];
		for (const k of front) { const i = k % n, j = (k - i) / n; for (const [di, dj] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { const p = i + di, q = j + dj; if (p < 0 || q < 0 || p >= n || q >= n) continue; const m = q * n + p; if (seen[m]) continue; seen[m] = 1; a[m] = Math.max(1.5, a[k] * 0.985); next.push(m); } }
		front = next;
	}
	return { a, n, X0, Y0, S };
})();
const pfill = (x, y) => { const { a, n, X0, Y0, S } = PF, fx = clamp((x - X0) / S, 0, n - 1.001), fy = clamp((y - Y0) / S, 0, n - 1.001), i = Math.floor(fx), j = Math.floor(fy), tx = fx - i, ty = fy - j, k = j * n + i;
	return a[k] * (1 - tx) * (1 - ty) + a[k + 1] * tx * (1 - ty) + a[k + n] * (1 - tx) * ty + a[k + n + 1] * tx * ty; };
// (look round 1: the Bridge of Nine Spans' eight pier pinnacles stood in one fin of rock 30 m thick, the gaps between them
// only half way down: under the bridge it read as a wavy wall. The gaps cut down to the gorge's floor, each pier a pillar
// 9 m round with a little foot.)
const NINE = stormData.bridges.find((b) => b.id === "nine_spans");
const nineCut = (x, y, h) => {
	if (!NINE) return h;
	const [ax, ay] = NINE.from, [bx, by] = NINE.to, L = Math.hypot(bx - ax, by - ay), ux = (bx - ax) / L, uy = (by - ay) / L;
	const s = (x - ax) * ux + (y - ay) * uy, d = Math.abs(-(x - ax) * uy + (y - ay) * ux);
	if (s < 12 || s > L - 12 || d > 26) return h;
	const step = L / NINE.spans, k = Math.round(s / step), dp = Math.hypot(s - k * step, d);
	if (k <= 0 || k >= NINE.spans || dp < 9) return h;
	const floor = Math.min(stormHeight(x + uy * 40, y - ux * 40), stormHeight(x - uy * 40, y + ux * 40));
	const w = Math.min(1, (dp - 9) / 6) * Math.min(1, (26 - d) / 6);
	return h + (Math.min(h, floor) - h) * w;
};
export function stormOldHeight([x, y]) {
	const h = nineCut(x, y, stormHeight(x, y));
	return 2 + HEIGHT_P * (h >= 1.5 ? h : Math.max(h, pfill(x, y)));
}
// The Desert: its runtime land's heightfield and surfaces (1 sand .. 22 the Spine; 255 none: outside, or under a cave's
// mouth or the Hourhold's ways, where the old land cut its ground away for their meshes).
const DHF = DL.heightfield, DN = DHF.samples, DBIN = fs.readFileSync(path.join(root, "Data/lands", DHF.file));
const DH = new Float32Array(DN * DN), DSURF = new Uint8Array(DN * DN);
for (let k = 0; k < DN * DN; k++) { DH[k] = ((DBIN[k * 2] | (DBIN[k * 2 + 1] << 8)) - DHF.offset) / DHF.unitsPerMetre; DSURF[k] = DBIN[DN * DN * 2 + k]; }
const dbil = (x, y) => {
	const fx = clamp((x - DHF.x0) / DHF.step, 0, DN - 1.001), fy = clamp((y - DHF.y0) / DHF.step, 0, DN - 1.001), i = Math.floor(fx), j = Math.floor(fy), tx = fx - i, ty = fy - j, k = j * DN + i;
	return DH[k] * (1 - tx) * (1 - ty) + DH[k + 1] * tx * (1 - ty) + DH[k + DN] * (1 - tx) * ty + DH[k + DN + 1] * tx * ty;
};
export const HEIGHT_D = +(process.env.SD_HEIGHT_D || 1);
export const desertOldRaw = ([x, y]) => dbil(x, y);
// (outside its land, the old sea and its neighbours' ground, filled from the nearest of its own, each step out 0.9 of the last)
{
	const DZ = DL.zoneGrid, isLand = (i, j) => { const x = DHF.x0 + i * DHF.step, y = DHF.y0 + j * DHF.step, zi = Math.floor((x - DZ.x0) / DZ.cell), zj = Math.floor((y - DZ.y0) / DZ.cell); const r = DZ.rows[zj]; const c = r ? (Array.isArray(r) ? r[zi] : r[zi]) : "~"; return c && c !== "~"; };
	const seen = new Uint8Array(DN * DN);
	let front = [];
	for (let j = 0; j < DN; j++) for (let i = 0; i < DN; i++) { const k = j * DN + i; if (isLand(i, j) && DH[k] > 0.8) { seen[k] = 1; front.push(k); } }
	while (front.length) {
		const next = [];
		for (const k of front) { const i = k % DN, j = (k - i) / DN; for (const [di, dj] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { const p = i + di, q = j + dj; if (p < 0 || q < 0 || p >= DN || q >= DN) continue; const m = q * DN + p; if (seen[m]) continue; seen[m] = 1; DH[m] = Math.max(0.8, DH[k] * 0.97); next.push(m); } }
		front = next;
	}
}
export function desertOldHeight([x, y]) {
	return 1 + HEIGHT_D * dbil(x, y);
}
/** The Desert's old surface class at an old point (WRDesertTypes EWRDesertSurf: 1 sand .. 22 the Spine; 0 none). */
export const desertOldSurface = ([x, y]) => { const i = Math.round(clamp((x - DHF.x0) / DHF.step, 0, DN - 1)), j = Math.round(clamp((y - DHF.y0) / DHF.step, 0, DN - 1)); const s = DSURF[j * DN + i]; return s === 255 ? 0 : s; };

// ---- the layout: every old place at its round island spot ----------------------------------------------------------
const MAIN = process.argv[1] && import.meta.url === pathToFileURL(path.resolve(process.argv[1])).href;
if (MAIN) {
	const t0 = Date.now();
	const mapAt = (id, o, extra = {}) => {
		const at = toRound(id, [o.x, o.y]);
		return { id: o.id || o.kind, name: o.name, kind: o.kind, at: at.map((v) => +v.toFixed(1)), old: [o.x, o.y], yaw: o.yaw != null ? +yawToRound(id, [o.x, o.y], o.yaw).toFixed(1) : undefined, zone: subZoneAt(id, at), landmark: o.landmark || undefined, ...extra };
	};
	const layout = { _comment: "Generated by Tools/terrain/storm_desert.mjs: the Storm peaks' and the Desert's places at their round island spots (map metres; yaw turned with the map; zone = the round island sub-zone). A review listing beside the SVG map: the content builders map with toRound themselves.", lands: {} };
	for (const id of Object.keys(LAND)) {
		const D = OLD[id];
		const sites = [...(D.sites || []), ...(D.landmarks || []).map((o) => ({ ...o, landmark: true }))];
		layout.lands[id] = {
			depth: LAND[id].DEPTH,
			sites: sites.filter((o) => typeof o.x === "number").map((o) => mapAt(id, o)),
			shrines: (D.shrines || []).filter((o) => typeof o.x === "number").map((o) => mapAt(id, o)),
			kit: (D.kit || []).filter((o) => typeof o.x === "number").map((o, i) => mapAt(id, { ...o, id: o.id || `${o.kind}_${i}` })),
		};
	}
	fs.writeFileSync(path.join(root, "Tools/terrain/storm_desert_layout.json"), JSON.stringify(layout, null, 1));
	// The review map: both wedges' sub-zones every 30 m, their places, the layout's roads and camps.
	const COL = { P1: "#9aa27a", P2: "#5a626e", P3: "#8a8d91", P4: "#b0b4bc", P5: "#d9d5cc", P6: "#3a3e48", P7: "#7a8070",
		D1: "#e4d3ae", D2: "#d9a85b", D3: "#c9a46e", DP: "#ede6d6", D4: "#a8462e", D5: "#8c6e52", D6: "#c0a070" };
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
		for (const s of layout.lands[id].sites) { const [px, py] = P(s.at); out.push(`<circle cx='${px}' cy='${py}' r='${s.landmark ? 4 : 2.4}' fill='${s.landmark ? "#e33" : "#fa0"}' stroke='#000' stroke-width='0.4'/>${s.landmark ? `<text x='${+px + 5}' y='${+py + 3}' font-size='8' font-family='Segoe UI'>${s.name || s.id}</text>` : ""}`); }
		for (const s of layout.lands[id].shrines) { const [px, py] = P(s.at); out.push(`<circle cx='${px}' cy='${py}' r='3.2' fill='#c0f' stroke='#000' stroke-width='0.4'/>`); }
	}
	let ly = 30;
	for (const [k, c] of Object.entries(COL)) { out.push(`<rect x='1010' y='${ly - 10}' width='12' height='12' fill='${c}'/><text x='1028' y='${ly}' font-size='11' font-family='Segoe UI'>${k}</text>`); ly += 16; }
	fs.writeFileSync(path.join(root, "Docs/design/storm_desert_map.svg"), `<svg xmlns='http://www.w3.org/2000/svg' width='1080' height='1060' viewBox='0 0 1080 1060'><rect width='100%' height='100%' fill='#f4f1ea'/>${out.join("")}</svg>`);
	const zc = {}; for (const id of Object.keys(LAND)) for (const s of layout.lands[id].sites) zc[s.zone] = (zc[s.zone] || 0) + 1;
	console.log(`storm: ${layout.lands.storm_peaks.sites.length} sites, desert: ${layout.lands.desert.sites.length} sites; by zone ${JSON.stringify(zc)}; ${((Date.now() - t0) / 1000).toFixed(1)} s`);
}
