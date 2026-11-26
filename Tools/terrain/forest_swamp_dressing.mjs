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
	// (a camp: its fire and tents within 9 m, the starter stations 25 m inland; cleared 26 m all round, each stood on a bare
	// lawn: its own ground comes up to the tents now)
	for (const c of D.camps || []) { const l = Math.hypot(c.x, c.y) || 1; CLEAR.push([c.x, c.y, 9.5], [c.x - c.x / l * 25, c.y - c.y / l * 25, 8]); }   // (round 12: at 14 m each camp still stood alone on a lawn)
	if (D.village) CLEAR.push([D.village.x, D.village.y, 40]);
}
const CELL = 64, grid = new Map();
for (const c of CLEAR) for (let i = Math.floor((c[0] - c[2]) / CELL); i <= Math.floor((c[0] + c[2]) / CELL); i++) for (let j = Math.floor((c[1] - c[2]) / CELL); j <= Math.floor((c[1] + c[2]) / CELL); j++) { const k = i + "," + j; if (!grid.has(k)) grid.set(k, []); grid.get(k).push(c); }
const onPlace = (x, y) => (grid.get(Math.floor(x / CELL) + "," + Math.floor(y / CELL)) || []).some(([cx, cy, r]) => Math.hypot(x - cx, y - cy) < r);
const meadow = (x, y) => Math.hypot(x, y) < RI.meadowR(RI.bearingOf(x, y)) + 30;

// ---- one piece: where it may stand --------------------------------------------------------------------------------------
const tall = (kind) => !/fern|moss|leaves|cover|reeds|knees|bones|pitcher|bramble|rock|stump/.test(kind);
function ok(id, kind, x, y) {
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
		// (the swamp's pieces stand on its ground: the old reeds and trees in its water stood at the water's level, over
		// its bed, and floated a metre or two where the new ground there is dry)
		const lift = id === "swamp" ? 0 : Math.min(z - OLDG[id](p), 3);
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
// (11-25) The old forest's pines were its "tundra neck" (its north edge ran into the Frozen tundra); they came over to the
// Streams and Falls, which here meet the Desert: snowy pines by the sand. Alders here (the kit's alder stands 18 m; a
// pine's scale is its height over 10 m).
if (out.forest_pine) {
	const a = out.forest_pine, al = out.forest_alder || (out.forest_alder = []);
	for (let i = 0; i + 4 < a.length; i += 5) al.push(a[i], a[i + 1], a[i + 2], a[i + 3], +(a[i + 4] * 1000 / 1800).toFixed(3));
	counts.forest_alder = al.length / 5;
	delete out.forest_pine; delete counts.forest_pine;
}

// ---- the new inner sub-zones' own dressing ---------------------------------------------------------------------------
// per hectare: [kind, count, scale lo, scale hi, clump (0 even .. 1 clumped)]
const NEW = {
	t: [["forest_oak", 2.2, 0.9, 1.35, 0.3], ["forest_beech", 1.0, 0.9, 1.25, 0.3], ["forest_lime", 0.5, 0.9, 1.2, 0.3], ["forest_hazel", 3.5, 0.8, 1.2, 0.6], ["forest_holly", 1.6, 0.8, 1.15, 0.6],
		["forest_bramble", 1.2, 0.8, 1.2, 0.7], ["forest_fern", 14, 0.7, 1.2, 0.8], ["forest_sapling", 1.2, 0.7, 1.1, 0.5], ["forest_rock", 0.6, 0.6, 1.4, 0.4], ["forest_stump", 0.25, 0.8, 1.2, 0.2]],
	// (the look pass: the carr was a lawn with an alder here and there; a wet wood of alder and willow scrub now)
	// (round 5: at 32 trees a hectare it still read as parkland from 12 m up; a wood is three times that)
	0: [["forest_alder", 50, 0.85, 1.25, 0.6], ["forest_alder_lean", 8, 0.85, 1.2, 0.6], ["forest_sapling", 16, 0.7, 1.1, 0.6], ["swamp_shrub", 22, 0.8, 1.3, 0.6],
		["swamp_reeds", 22, 0.8, 1.3, 0.8], ["swamp_deadcypress", 0.6, 0.8, 1.2, 0.4], ["forest_fern", 10, 0.7, 1.1, 0.7], ["forest_hazel", 7, 0.8, 1.2, 0.6]],
	// (the look pass, 11-25: the old swamp's trees and reeds moved over a land twice its size read as a park; each core
	// sub-zone gets more of its own on top: the Reed Flats their reed beds, the Mangrove Thickets their mangroves and
	// knees, the Boardwalks and the Murk Pools their cypress, the Bone Mounds their dead snags and bones)
	u: [["swamp_reeds", 45, 0.8, 1.3, 0.8], ["swamp_shrub", 2, 0.8, 1.2, 0.6], ["swamp_deadcypress", 0.3, 0.8, 1.2, 0.5]],
	v: [["swamp_mangrove", 18, 0.8, 1.25, 0.6], ["swamp_knees", 6, 0.8, 1.2, 0.7], ["swamp_reeds", 6, 0.8, 1.2, 0.8]],
	w: [["swamp_cypress", 2.5, 0.85, 1.3, 0.5], ["swamp_deadcypress", 1.2, 0.8, 1.2, 0.5], ["swamp_reeds", 10, 0.8, 1.2, 0.8], ["swamp_shrub", 3, 0.8, 1.2, 0.6]],
	x: [["swamp_cypress", 7, 0.85, 1.35, 0.5], ["swamp_knees", 12, 0.8, 1.2, 0.7], ["swamp_deadcypress", 0.8, 0.8, 1.2, 0.5], ["swamp_reeds", 8, 0.8, 1.2, 0.8]],
	z: [["swamp_deadcypress", 1.5, 0.8, 1.2, 0.5], ["swamp_shrub", 3, 0.8, 1.2, 0.6], ["swamp_bones", 1.5, 0.8, 1.2, 0.6]],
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
				if (!ok(id, kind, x, y)) continue;
				// the carr's reeds only in its wet hollows, its alders not in them
				if (z === "0" && kind === "swamp_reeds" && hAt(x, y) > SWAMP_Z + 1.4 + 2 * RI.fbm(x / 60, y / 60, 913, 2)) continue;
				(out[kind] ||= []).push(Math.round(x * 100), Math.round(y * 100), Math.round(hAt(x, y) * 100), Math.round(360 * rnd(ci, cj, 200 + k * 17 + q)), +(s0 + (s1 - s0) * rnd(ci, cj, 300 + k * 17 + q)).toFixed(3));
			}
		}
	}
	for (const k of Object.keys(out)) counts[k] = out[k].length / 5;
}

// ---- reed beds along the swamp's water (round 11: at eye level its pools and channels met bare grass) ----------------
// On a jittered 4 m grid: where the ground is within a hand's breadth under to half a metre over the water and open water
// lies within 6 m, a clump of reeds, thick in the reed flats and the murk pools, thinner under the mangroves.
{
	const step = 3, before = (out.swamp_reeds || []).length / 5;
	const near = (x, y) => { for (let a = 0; a < 8; a++) { const ang = a * Math.PI / 4; if (hAt(x + Math.cos(ang) * 6, y + Math.sin(ang) * 6) < SWAMP_Z - 0.15) return true; } return false; };
	for (let gx = 0; gx < 6600; gx += step) for (let gy = -6600; gy < 6600; gy += step) {
		const ci = Math.round(gx / step), cj = Math.round(gy / step);
		const x = gx + step * rnd(ci, cj, 61), y = gy + step * rnd(ci, cj, 62);
		if (landOf(x, y) !== "swamp") continue;
		const above = hAt(x, y) - SWAMP_Z;
		if (above < -0.25 || above > 0.5) continue;
		const zw = { u: 0.95, x: 0.85, w: 0.75, z: 0.5, v: 0.35, 0: 0.65 }[zoneLetter(x, y)] ?? 0.4;
		if (rnd(ci, cj, 63) > zw || !near(x, y) || !ok("swamp", "swamp_reeds", x, y)) continue;
		(out.swamp_reeds ||= []).push(Math.round(x * 100), Math.round(y * 100), Math.round(hAt(x, y) * 100), Math.round(360 * rnd(ci, cj, 64)), +(1.25 + 0.8 * rnd(ci, cj, 65)).toFixed(3));
	}
	counts.swamp_reeds = out.swamp_reeds.length / 5;
	console.log(`reed beds: ${counts.swamp_reeds - before} clumps along the swamp's water`);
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
for (const k of Object.keys(W.counts)) if (/^(forest_|swamp_)/.test(k) && !out[k]) delete W.counts[k];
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
	// The Swamp's ground layer (the look pass: its ground was bare between the trees): sedge tussocks thick along every
	// water's edge and in the wet hollows, moss on the hummocks, dead leaves under its trees' crowns, a few herbs in the
	// carr; on a jittered 3 m grid, none in the water but the sedge in its shallows. Drawn as the forest's ground layer.
	const SED = SWAMP_Z, tree = (() => {
		const g = new Map();
		for (const k of ["swamp_cypress", "swamp_mangrove", "forest_alder"]) { const a = out[k] || []; for (let q = 0; q + 4 < a.length; q += 5) { const key = Math.floor(a[q] / 1600) + "," + Math.floor(a[q + 1] / 1600); (g.get(key) || g.set(key, []).get(key)).push([a[q] / 100, a[q + 1] / 100]); } }
		return (x, y) => { for (let di = -1; di <= 1; di++) for (let dj = -1; dj <= 1; dj++) for (const [tx, ty] of g.get((Math.floor(x / 16) + di) + "," + (Math.floor(y / 16) + dj)) || []) if (Math.hypot(x - tx, y - ty) < 7) return true; return false; };
	})();
	const add = (kind, x, y, z, s, q) => { const nm = normalAt(x, y); (kinds[kind] ||= []).push(Math.round(x * 100), Math.round(y * 100), Math.round(z * 100), Math.round(360 * rnd(q, 7, 41)), +s.toFixed(3), Math.round(nm[0] * 1000), Math.round(nm[1] * 1000)); gc[kind] = (gc[kind] || 0) + 1; };
	const ST = 2.5;   // (round 11: at 3 m the swamp's sedge still read as tufts dotting a lawn)
	for (let gx = 0; gx < 6600; gx += ST) for (let gy = -6600; gy < 6600; gy += ST) {
		const ci = Math.round(gx / ST), cj = Math.round(gy / ST);
		const x = gx + ST * rnd(ci, cj, 51), y = gy + ST * rnd(ci, cj, 52);
		if (landOf(x, y) !== "swamp") continue;
		const z = zoneLetter(x, y), g = hAt(x, y), above = g - SED, r = rnd(ci, cj, 53);
		if (above < -0.5 || meadow(x, y) || onPlace(x, y) || slopeDeg(x, y) > 30) continue;
		if (FS.fromRound("swamp", [x, y]).toLo < 85) continue;
		const edge = above < 1.1, zw = { u: 1, v: 0.8, w: 0.9, x: 1, z: 0.4, 0: 0.6 }[z] ?? 0.5;
		// (round 11: knee-high clumps one to 30 m2 read as a mown lawn dotted with weeds; tussock sedge covers a swamp's
		// ground: big clumps, thick at every water's edge and over most of the hummocks, thinner under the trees)
		if (above < 0.15) { if (r < 0.55 * zw) add("swamp_sedge", x, y, g, 1.5 + 0.9 * rnd(ci, cj, 54), ci * 7 + cj); continue; }
		if (edge && r < 0.8 * zw) { add("swamp_sedge", x, y, g, 1.4 + 1.0 * rnd(ci, cj, 54), ci * 7 + cj); continue; }
		if (tree(x, y) && r < 0.45) { add("forest_leaves", x, y, g, 0.9 + 0.4 * rnd(ci, cj, 55), ci * 7 + cj); continue; }
		if (r < 0.08 + 0.08 * zw) { add("forest_moss", x, y, g, 1.2 + 1.2 * rnd(ci, cj, 56), ci * 7 + cj); continue; }
		if (r < 0.45 + 0.2 * zw) { add("swamp_sedge", x, y, g, 1.2 + 0.9 * rnd(ci, cj, 54), ci * 7 + cj); continue; }
		if (z === "0" && r < 0.3) add("forest_cover", x, y, g, 0.9 + 0.4 * rnd(ci, cj, 57), ci * 7 + cj);
	}
	fs.writeFileSync(path.join(root, "Data/wildreach_forest_ground.json"), JSON.stringify({ _comment: `Generated by Tools/terrain/forest_swamp_dressing.mjs from Data/forest_ground.json (edit the scripts, not this file): the Ancient forest's ground layer on the round island (L_Wildreach), the same rows. ${G._comment}`, counts: gc, kinds }));
	console.log(`forest ground layer: ${Object.entries(gc).map(([k, v]) => `${k} ${v}`).join(", ")}`);
}
console.log(`forest and swamp dressing: ${Object.entries(counts).map(([k, v]) => `${k} ${v}`).join(", ")}; ${off} pieces of other lands' dressing off them; ${((Date.now() - t0) / 1000).toFixed(1)} s`);
