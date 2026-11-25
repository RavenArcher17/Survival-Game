// The Ancient forest's and the Swamp's dressing on the round island (slices 4 and 5): their trees, shrubs, ferns, reeds,
// rocks and bones (the forest_* and swamp_* kinds Tools/terrain/forest_dressing.mjs and swamp.mjs laid on the Old Island's
// continent, Data/island_dressing.json) moved through Tools/terrain/forest_swamp.mjs into Data/wildreach_dressing.json,
// and the forest's ground layer (moss, leaves, cover: Data/forest_ground.json) into Data/wildreach_forest_ground.json.
//   - Each piece lands where the map puts its spot, its yaw turned with the map, at the round island's ground (its old
//     height over the ground kept: a log's lift, a root's).
//   - The map stretches the old land in places and squeezes it in others: where it stretches, pieces are added beside
//     the old ones (the same kind, jittered within their own spacing) and where it squeezes some are left out, so each
//     place keeps the old land's density.
//   - Nothing on the round island's roads, the old land's routes and river beds, the swamp's water, steep ground, the
//     Weeping Wall, the meadow, out of the land, or on a place (each site's and shrine's ground kept clear).
//   - The new inner sub-zones get their own: F6 the Wood Pasture (old oaks and beeches standing apart in grass, hazel
//     and holly, a few brambles), S6 the Willow Carr (alder carr, saplings, sedge and reeds in its wet hollows).
//   - What fire_frost_dressing.mjs laid on these lands' ground before (the Old Island's shore pebbles and dune grass on
//     the swamp's delta, the Tundra's pines spilling over its border) is taken off them.
//   node Tools/terrain/forest_swamp_dressing.mjs   (after fire_frost_dressing.mjs and forest_swamp_content.mjs)
import fs from "fs";
import path from "path";
import zlib from "zlib";
import { fileURLToPath } from "url";
import * as RI from "./round_island.mjs";
import * as FS from "./forest_swamp.mjs";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
const read = (p) => JSON.parse(fs.readFileSync(path.join(root, p), "utf8"));
const RAD = Math.PI / 180;
const t0 = Date.now();

// ---- the round island's ground, surfaces and zones ------------------------------------------------------------------
const LAND = read("Data/lands/island.json"), HF = LAND.heightfield, N = HF.samples;
const BIN = zlib.inflateSync(fs.readFileSync(path.join(root, "Data/lands", HF.file)));
const hRaw = (i, j) => { const k = j * N + i; return ((BIN[k * 2] | (BIN[k * 2 + 1] << 8)) - HF.offset) / HF.unitsPerMetre; };
const hAt = (x, y) => {
	const fx = Math.max(0, Math.min(N - 1.001, (x - HF.x0) / HF.step)), fy = Math.max(0, Math.min(N - 1.001, (y - HF.y0) / HF.step)), i = Math.floor(fx), j = Math.floor(fy), tx = fx - i, ty = fy - j;
	return hRaw(i, j) * (1 - tx) * (1 - ty) + hRaw(i + 1, j) * tx * (1 - ty) + hRaw(i, j + 1) * (1 - tx) * ty + hRaw(i + 1, j + 1) * tx * ty;
};
const surfAt = (x, y) => { const i = Math.round((x - HF.x0) / HF.step), j = Math.round((y - HF.y0) / HF.step); return i < 0 || j < 0 || i >= N || j >= N ? 0 : BIN[N * N * 2 + j * N + i]; };
const slopeDeg = (x, y) => { const gx = (hAt(x + 2, y) - hAt(x - 2, y)) / 4, gy = (hAt(x, y + 2) - hAt(x, y - 2)) / 4; return Math.atan(Math.hypot(gx, gy)) / RAD; };
const normalAt = (x, y) => { const gx = (hAt(x + 2, y) - hAt(x - 2, y)) / 4, gy = (hAt(x, y + 2) - hAt(x, y - 2)) / 4, l = Math.hypot(gx, gy, 1); return [-gx / l, -gy / l]; };
const ZG = LAND.zoneGrid, zoneLetter = (x, y) => { const r = ZG.rows[Math.floor((y - ZG.y0) / ZG.cell)]; return r ? r[Math.floor((x - ZG.x0) / ZG.cell)] || "" : ""; };
const LETTERS = { forest: new Set(["o", "p", "q", "r", "s", "t"]), swamp: new Set(["u", "v", "w", "x", "z", "0"]) };
const landOf = (x, y) => { const z = zoneLetter(x, y); return LETTERS.forest.has(z) ? "forest" : LETTERS.swamp.has(z) ? "swamp" : null; };
// Surface classes nothing stands on: river bed, roads (a land's, a main road's), the forest's trails, the swamp's mud
// (under its water) and quag, the lake's bed, cobbles and plaza (round_ground.mjs SURF).
const BARE = new Set([1, 7, 10, 11, 12, 13, 62, 63, 64]);
const SWAMP_Z = FS.SWAMP_SEA_Z;

// ---- places kept clear (the content files' sites, shrines, kit, camps) ---------------------------------------------------
const CLEAR = [];
for (const [id, file] of [["forest", "Data/wildreach_forest.json"], ["swamp", "Data/wildreach_swamp.json"]]) {
	const D = read(file);
	for (const s of D.sites || []) CLEAR.push([s.x, s.y, s.landmark ? 34 : 22]);
	for (const s of D.shrines || []) CLEAR.push([s.x, s.y, 12]);
	for (const k of D.kit || []) CLEAR.push([k.x, k.y, 5]);
	for (const c of D.camps || []) CLEAR.push([c.x, c.y, 40]);
	if (D.village) CLEAR.push([D.village.x, D.village.y, 40]);
}
const CELL = 64, grid = new Map();
for (const c of CLEAR) for (let i = Math.floor((c[0] - c[2]) / CELL); i <= Math.floor((c[0] + c[2]) / CELL); i++) for (let j = Math.floor((c[1] - c[2]) / CELL); j <= Math.floor((c[1] + c[2]) / CELL); j++) { const k = i + "," + j; if (!grid.has(k)) grid.set(k, []); grid.get(k).push(c); }
const onPlace = (x, y) => (grid.get(Math.floor(x / CELL) + "," + Math.floor(y / CELL)) || []).some(([cx, cy, r]) => Math.hypot(x - cx, y - cy) < r);
const meadow = (x, y) => Math.hypot(x, y) < RI.meadowR(RI.bearingOf(x, y)) + 30;

// ---- one piece: where it may stand --------------------------------------------------------------------------------------
const tall = (kind) => !/fern|moss|leaves|cover|reeds|knees|bones|pitcher|bramble|rock|stump/.test(kind);
function ok(id, kind, x, y, z) {
	if (landOf(x, y) !== id || meadow(x, y)) return false;
	const sf = surfAt(x, y), wetKind = id === "swamp" && /reeds|knees|mangrove|cypress|deadcypress/.test(kind);
	// (the swamp's mud under its water and its quag are bare for all but what grows in its water)
	if ((BARE.has(sf) && !(wetKind && (sf === 63 || sf === 64))) || onPlace(x, y)) return false;
	const sl = slopeDeg(x, y);
	if (sl > (tall(kind) ? 30 : 38)) return false;
	if (id === "swamp") {
		// the swamp's water: reeds, knees, mangroves and cypress may stand in its shallows; nothing else in it
		const wet = hAt(x, y) < SWAMP_Z - 0.05;
		if (wet && !/reeds|knees|mangrove|cypress|deadcypress/.test(kind)) return false;
		if (wet && hAt(x, y) < SWAMP_Z - (/reeds/.test(kind) ? 1.4 : 3.2)) return false;
		// not up the Weeping Wall
		if (FS.fromRound("swamp", [x, y]).toLo < 85 && sl > 12) return false;
	}
	return true;
}
// A seeded random per piece (the same every run).
const rnd = (a, b, c) => { let h = Math.imul(a | 0, 374761393) ^ Math.imul(b | 0, 668265263) ^ Math.imul(c | 0, 1274126177); h = Math.imul(h ^ (h >>> 13), 1274126177); return ((h ^ (h >>> 16)) >>> 0) / 4294967296; };
/** The map's area scale at an old point (round island m2 per old m2). */
const areaScale = (id, p) => { const a = FS.toRound(id, p), b = FS.toRound(id, [p[0] + 2, p[1]]), c = FS.toRound(id, [p[0], p[1] + 2]); return Math.abs((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])) / 4; };

// ---- moving one land's kinds ------------------------------------------------------------------------------------------
const OLD = read("Data/island_dressing.json");
const OLDG = { forest: (p) => FS.forestRawHeight(p), swamp: (p) => FS.swampOldHeight(p) };
const out = {}, counts = {};
function moveKind(id, kind, arr, stride, extraFields) {
	const res = [], n = arr.length / stride;
	// typical spacing of this kind (m): from its count over the land's old area (about 8 km2 forest, 6 km2 swamp)
	const spacing = Math.sqrt((id === "forest" ? 8e6 : 6e6) / Math.max(1, n));
	for (let q = 0; q < n; q++) {
		const b = q * stride, p = [arr[b] / 100, arr[b + 1] / 100], z = arr[b + 2] / 100, yaw = arr[b + 3], sc = arr[b + 4];
		const o = FS.fromRound(id, FS.toRound(id, p));
		if (!o.inside) continue;
		const lift = Math.min(z - OLDG[id](p), 3);
		const A = areaScale(id, p), keep = Math.min(1, A), extra = Math.max(0, A - 1);
		const nCopies = (rnd(q, 7, kind.length) < keep ? 1 : 0) + Math.floor(extra) + (rnd(q, 11, kind.length) < extra - Math.floor(extra) ? 1 : 0);
		const [X, Y] = FS.toRound(id, p), Yaw = FS.yawToRound(id, p, yaw);
		for (let c = 0; c < nCopies; c++) {
			// the first one where the old one maps; the rest jittered within the kind's own spacing
			const j = c === 0 && rnd(q, 7, kind.length) < keep ? 0 : 1;
			const ang = rnd(q, 13 + c, 3) * 2 * Math.PI, rad = j * spacing * (0.35 + 0.65 * rnd(q, 17 + c, 5));
			const x = X + Math.cos(ang) * rad, y = Y + Math.sin(ang) * rad;
			if (!ok(id, kind, x, y, z)) continue;
			const Z = hAt(x, y) + (j ? Math.max(0, Math.min(lift, 0.3)) : lift);
			const row = [Math.round(x * 100), Math.round(y * 100), Math.round(Z * 100), Math.round(j ? Yaw + 360 * rnd(q, 19 + c, 7) : Yaw), +(sc * (j ? 0.85 + 0.3 * rnd(q, 23 + c, 9) : 1)).toFixed(3)];
			if (extraFields) { const nm = normalAt(x, y); row.push(Math.round(nm[0] * 1000), Math.round(nm[1] * 1000)); }
			res.push(...row);
		}
	}
	return res;
}
for (const [kind, arr] of Object.entries(OLD.instances)) {
	const id = kind.startsWith("forest_") ? "forest" : kind.startsWith("swamp_") ? "swamp" : null;
	if (!id) continue;
	out[kind] = moveKind(id, kind, arr, 5, false);
	counts[kind] = out[kind].length / 5;
}

// ---- the new inner sub-zones' own dressing ---------------------------------------------------------------------------
// per hectare: [kind, count, scale lo, scale hi, clump (0 even .. 1 clumped)]
const NEW = {
	t: [["forest_oak", 2.2, 0.9, 1.35, 0.3], ["forest_beech", 1.0, 0.9, 1.25, 0.3], ["forest_lime", 0.5, 0.9, 1.2, 0.3], ["forest_hazel", 3.5, 0.8, 1.2, 0.6], ["forest_holly", 1.6, 0.8, 1.15, 0.6],
		["forest_bramble", 1.2, 0.8, 1.2, 0.7], ["forest_fern", 14, 0.7, 1.2, 0.8], ["forest_sapling", 1.2, 0.7, 1.1, 0.5], ["forest_rock", 0.6, 0.6, 1.4, 0.4], ["forest_stump", 0.25, 0.8, 1.2, 0.2]],
	0: [["forest_alder", 7, 0.85, 1.25, 0.6], ["forest_alder_lean", 1.2, 0.85, 1.2, 0.6], ["forest_sapling", 4, 0.7, 1.1, 0.6], ["swamp_shrub", 9, 0.8, 1.3, 0.6],
		["swamp_reeds", 22, 0.8, 1.3, 0.8], ["swamp_deadcypress", 0.5, 0.8, 1.2, 0.4], ["forest_fern", 6, 0.7, 1.1, 0.7]],
};
{
	const step = 25;   // a 25 m grid: each cell's expected count, its pieces placed at hashed spots
	for (let gx = 0; gx < 6600; gx += step) for (let gy = -6600; gy < 6600; gy += step) {
		const cx = gx + step / 2, cy = gy + step / 2, z = zoneLetter(cx, cy);
		const plan = NEW[z];
		if (!plan) continue;
		const id = z === "t" ? "forest" : "swamp", ci = Math.round(gx / step), cj = Math.round(gy / step);
		// clumps: a slow field the clumped kinds follow (more in its highs, none in its lows)
		const field = 0.5 + 0.5 * RI.fbm(cx / 160, cy / 160, 911, 3);
		for (let k = 0; k < plan.length; k++) {
			const [kind, perHa, s0, s1, clump] = plan[k];
			const want = perHa * step * step / 1e4 * (1 - clump + clump * 2 * field), n = Math.floor(want) + (rnd(ci, cj, 31 + k) < want - Math.floor(want) ? 1 : 0);
			for (let q = 0; q < n; q++) {
				const x = gx + step * rnd(ci, cj, 100 + k * 17 + q * 3), y = gy + step * rnd(ci, cj, 101 + k * 17 + q * 3);
				if (!ok(id, kind, x, y, 0)) continue;
				// the carr's reeds only in its wet hollows, its alders not in them
				if (z === "0" && kind === "swamp_reeds" && hAt(x, y) > SWAMP_Z + 1.4 + 2 * RI.fbm(x / 60, y / 60, 913, 2)) continue;
				(out[kind] ||= []).push(Math.round(x * 100), Math.round(y * 100), Math.round(hAt(x, y) * 100), Math.round(360 * rnd(ci, cj, 200 + k * 17 + q)), +(s0 + (s1 - s0) * rnd(ci, cj, 300 + k * 17 + q)).toFixed(3));
			}
		}
	}
	for (const k of Object.keys(out)) counts[k] = out[k].length / 5;
}

// ---- into the map's dressing file -----------------------------------------------------------------------------------------
const W = read("Data/wildreach_dressing.json");
// what the earlier pass laid on these lands that isn't theirs (the shore's pebbles, grass and wrack on the swamp's mud,
// the Tundra's pines over the border) comes off; the forest keeps its beaches' pebbles, wrack and driftwood
let off = 0;
for (const [kind, arr] of Object.entries(W.instances)) {
	if (/^(forest_|swamp_)/.test(kind)) { delete W.instances[kind]; continue; }
	const keep = [];
	for (let q = 0; q + 4 < arr.length; q += 5) {
		const x = arr[q] / 100, y = arr[q + 1] / 100, L = landOf(x, y);
		const drop = (L === "swamp" && !/^(driftwood|wrack)$/.test(kind)) || (L === "forest" && /^(snow_pine|frost_shrub|pine|granite_rock|ice_boulder)$/.test(kind));
		if (drop) { off++; continue; }
		keep.push(arr[q], arr[q + 1], arr[q + 2], arr[q + 3], arr[q + 4]);
	}
	W.instances[kind] = keep;
	W.counts[kind] = keep.length / 5;
}
for (const [k, v] of Object.entries(out)) { W.instances[k] = v; W.counts[k] = v.length / 5; }
// the map's points of interest: the old lands' landmarks at their round island spots (the content files say where)
const P = (W.pois || []).filter((p) => p.biome !== "forest" && p.biome !== "swamp");
for (const [id, file] of [["forest", "Data/wildreach_forest.json"], ["swamp", "Data/wildreach_swamp.json"]]) {
	const D = read(file);
	for (const s of D.sites || []) if (s.landmark) P.push({ name: s.name || s.id, kind: "landmark", x: Math.round(s.x * 100), y: Math.round(s.y * 100), z: Math.round((s.z || hAt(s.x, s.y)) * 100), biome: id, [id]: true });
	(D.camps || []).forEach((c, i) => P.push({ name: `${id === "forest" ? "Forest" : "Swamp"} camp ${i + 1}`, kind: "camp", x: Math.round(c.x * 100), y: Math.round(c.y * 100), z: Math.round(c.z * 100), biome: id }));
	if (D.village) P.push({ name: D.village.name, kind: "village", x: Math.round(D.village.x * 100), y: Math.round(D.village.y * 100), z: Math.round(D.village.z * 100), biome: id });
}
W.pois = P;
fs.writeFileSync(path.join(root, "Data/wildreach_dressing.json"), JSON.stringify(W));

// ---- the forest's ground layer -------------------------------------------------------------------------------------------
{
	const G = read("Data/forest_ground.json"), kinds = {}, gc = {};
	for (const [kind, arr] of Object.entries(G.kinds)) { kinds[kind] = moveKind("forest", kind, arr, 7, true); gc[kind] = kinds[kind].length / 7; }
	fs.writeFileSync(path.join(root, "Data/wildreach_forest_ground.json"), JSON.stringify({ _comment: `Generated by Tools/terrain/forest_swamp_dressing.mjs from Data/forest_ground.json (edit the scripts, not this file): the Ancient forest's ground layer on the round island (L_Wildreach), the same rows. ${G._comment}`, counts: gc, kinds }));
	console.log(`forest ground layer: ${Object.entries(gc).map(([k, v]) => `${k} ${v}`).join(", ")}`);
}
console.log(`forest and swamp dressing: ${Object.entries(counts).map(([k, v]) => `${k} ${v}`).join(", ")}; ${off} pieces of other lands' dressing off them; ${((Date.now() - t0) / 1000).toFixed(1)} s`);
