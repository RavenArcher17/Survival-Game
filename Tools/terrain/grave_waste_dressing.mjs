// The Graveyard's and the Wasteland's ground dressed (slices 8 and 9), every sub-zone (look round 1: only the new ground
// had any, and the old lands stood bare round their own content: the Graveyard's yews, hawthorns and elms, its fields,
// toro and walls, Data/wildreach_graveyard.json; the Wasteland's dead pines, cairns and grey grass, its zones' decor
// drawn by WRLandSites, which stay theirs). Into Data/wildreach_dressing.json, as storm_desert_dressing.mjs does P7:
//   - per hectare by kind, clumped (a noise field), thinning with height where it should;
//   - nothing on the round island's roads, the lands' places, the meadow, out of the land, or too steep.
//   node Tools/terrain/grave_waste_dressing.mjs   (after grave_waste_content.mjs and storm_desert_dressing.mjs)
import fs from "fs";
import path from "path";
import zlib from "zlib";
import { fileURLToPath } from "url";
import * as RI from "./round_island.mjs";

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
const ZG = LAND.zoneGrid, zoneLetter = (x, y) => { const r = ZG.rows[Math.floor((y - ZG.y0) / ZG.cell)]; return r ? r[Math.floor((x - ZG.x0) / ZG.cell)] || "" : ""; };
// Surface classes nothing stands on: river bed, roads, the lake's bed, cobbles, plaza, hidden (round_ground.mjs SURF).
const BARE = new Set([1, 7, 10, 11, 12, 13, 255]);

// ---- places kept clear ----------------------------------------------------------------------------------------------
const CLEAR = [];
const G = read("Data/wildreach_graveyard.json"), W = read("Data/wildreach_wasteland.json");
for (const s of G.sites || []) CLEAR.push([s.x, s.y, s.kind === "camp" ? 26 : s.landmark ? 50 : 26]);
for (const k of G.kit || []) CLEAR.push([k.x, k.y, 14]);
for (const r of G.roads || []) for (const p of r.pts) CLEAR.push([p[0], p[1], (r.w || 5) / 2 + 4]);
for (const p of G.stair || []) CLEAR.push([p[0], p[1], 6]);
for (const p of W.pois || []) CLEAR.push([p.at[0], p.at[1], p.landmark ? 60 : 30]);
for (const r of W.rifts.list || []) CLEAR.push([r.at[0], r.at[1], (r.zone || 25) + 5]);
CLEAR.push([W.riftCentre[0], W.riftCentre[1], 200]);
for (const c of [...(G.camps || []), ...(W.camps || [])]) CLEAR.push([c.x, c.y, 26]);
for (const r of read("Data/wildreach_world.json").shrines.list) if ((r.biome === "graveyard" || r.biome === "wasteland") && Array.isArray(r.at)) CLEAR.push([r.at[0], r.at[1], 30]);
// the Graveyard's own things on the old ground: its grave fields (their walls and rows), field walls, trees, toro, bone
// pits, crypt mouths, pits, the pond, the star mound
for (const f of G.fields || []) CLEAR.push([f.x, f.y, Math.hypot(f.hu || 30, f.hv || 30) + 6]);
for (const w of G.walls || []) for (let q = 1; q < w.pts.length; q++) for (let s = 0; s <= 1; s += 0.1) CLEAR.push([w.pts[q - 1][0] + (w.pts[q][0] - w.pts[q - 1][0]) * s, w.pts[q - 1][1] + (w.pts[q][1] - w.pts[q - 1][1]) * s, 4]);
for (const w of G.stream || []) CLEAR.push([w[0], w[1], (w[3] || 3) / 2 + 2.5]);
for (const tr of G.trees || []) CLEAR.push([tr[1], tr[2], 5]);
for (const o of G.toro || []) CLEAR.push([o[0], o[1], 2.5]);
for (const b of G.bonePits || []) CLEAR.push([b[0], b[1], b[2] + 4]);
for (const c of G.crypts || []) CLEAR.push([c.x, c.y, 14]);
for (const [x, y] of (G.hazards && G.hazards.subsidence) || []) CLEAR.push([x, y, 7]);
for (const [x, y, r] of (G.hazards && G.hazards.lime) || []) CLEAR.push([x, y, r + 4]);
if (G.pond) CLEAR.push([G.pond.x, G.pond.y, Math.max(G.pond.rx, G.pond.ry) + 6]);
if (G.starMound) CLEAR.push([G.starMound.x, G.starMound.y, 24]);
// the Wasteland's features (the Glass Sea, the stations, the bridgehead...) and the hollow crust's pits
for (const f of W.features || []) if (Array.isArray(f.at)) CLEAR.push([f.at[0], f.at[1], (f.r || 30) + 10]);
for (const c of W.crust || []) CLEAR.push([c.at[0], c.at[1], (c.r || 8) + 4]);
const CELL = 64, grid = new Map();
for (const c of CLEAR) for (let i = Math.floor((c[0] - c[2]) / CELL); i <= Math.floor((c[0] + c[2]) / CELL); i++) for (let j = Math.floor((c[1] - c[2]) / CELL); j <= Math.floor((c[1] + c[2]) / CELL); j++) { const k = i + "," + j; if (!grid.has(k)) grid.set(k, []); grid.get(k).push(c); }
const onPlace = (x, y) => (grid.get(Math.floor(x / CELL) + "," + Math.floor(y / CELL)) || []).some(([cx, cy, r]) => Math.hypot(x - cx, y - cy) < r);
const meadow = (x, y) => Math.hypot(x, y) < RI.meadowR(RI.bearingOf(x, y)) + 30;
const MAXSLOPE = { chalk_rock: 44, grave_shrub: 32, void_rock: 44, void_shrub: 32, char_tree: 30, forest_holly: 30, forest_hazel: 30, swamp_bones: 24 };
const ok = (kind, x, y) => !meadow(x, y) && hAt(x, y) > 1.5 && !BARE.has(surfAt(x, y)) && !onPlace(x, y) && slopeDeg(x, y) <= (MAXSLOPE[kind] || 35);
const rnd = (a, b, c) => { let h = Math.imul(a | 0, 374761393) ^ Math.imul(b | 0, 668265263) ^ Math.imul(c | 0, 1274126177); h = Math.imul(h ^ (h >>> 13), 1274126177); return ((h ^ (h >>> 16)) >>> 0) / 4294967296; };

// ---- the new ground's own -------------------------------------------------------------------------------------------
// per hectare: [kind, count, scale lo, scale hi, clump]; by zone letter (round_ground.mjs SUBLETTER): the Graveyard's "("
// G1 the Grave Fields, ")" G2 the Mausoleum Rows, "[" G3 the Bone Pits, "]" G4 Chapel Heights, "{" G5 the Downs, "-" G6
// the Spine's face; the Wasteland's "}" W1 the Withered Forest, ";" W2 the Grey Strand, ":" W3 the Quire, "," W4 the Rift
// Fields, "." W5 the Gauntlet Road, "/" W6 the Spine's foot. Scrub thins out with height (wind on the crest); trees in
// clumps (holly round the graves, hazel thickets on the Downs, charred stands in the Withered Forest).
const PLAN = {
	"(": [["grave_shrub", 16, 0.55, 1.1, 0.65], ["forest_holly", 1.2, 0.6, 1.0, 0.85], ["chalk_rock", 1.5, 0.45, 1.1, 0.6]],
	")": [["grave_shrub", 12, 0.55, 1.05, 0.6], ["forest_holly", 1.5, 0.6, 1.0, 0.85], ["chalk_rock", 1, 0.45, 1.1, 0.6]],
	"[": [["grave_shrub", 8, 0.5, 1.0, 0.6], ["chalk_rock", 3, 0.5, 1.3, 0.6], ["swamp_bones", 3, 0.7, 1.2, 0.75]],
	"]": [["grave_shrub", 12, 0.55, 1.05, 0.6], ["forest_holly", 1, 0.6, 1.0, 0.85], ["chalk_rock", 2, 0.45, 1.2, 0.6]],
	"{": [["grave_shrub", 24, 0.55, 1.1, 0.65], ["forest_hazel", 0.8, 0.6, 1.0, 0.9], ["chalk_rock", 2.5, 0.45, 1.25, 0.7]],
	"-": [["chalk_rock", 9, 0.5, 1.5, 0.6], ["grave_shrub", 8, 0.5, 0.95, 0.6]],
	"}": [["char_tree", 7.5, 0.6, 1.05, 0.9], ["void_shrub", 10, 0.5, 1.0, 0.6], ["void_rock", 1.5, 0.5, 1.2, 0.6]],
	";": [["void_rock", 2, 0.5, 1.3, 0.6], ["void_shrub", 3, 0.5, 0.9, 0.6]],
	":": [["void_shrub", 6, 0.5, 1.0, 0.6], ["void_rock", 3, 0.5, 1.3, 0.65]],
	",": [["void_rock", 4, 0.5, 1.4, 0.65], ["void_shrub", 5, 0.5, 1.0, 0.6], ["swamp_bones", 0.8, 0.7, 1.2, 0.7]],
	// (the Gauntlet Road: its flats read bare for hundreds of metres; more scrub and stone, a few bones and burnt stumps)
	".": [["void_rock", 3.5, 0.5, 1.3, 0.6], ["void_shrub", 8, 0.5, 0.95, 0.65], ["swamp_bones", 0.5, 0.6, 1.0, 0.5], ["char_tree", 0.4, 0.45, 0.8, 0.8]],
	"/": [["void_rock", 4, 0.5, 1.4, 0.65], ["void_shrub", 9, 0.5, 1.0, 0.6], ["char_tree", 0.5, 0.6, 1.0, 0.85]],
};
const KINDS = [...new Set(Object.values(PLAN).flatMap((p) => p.map((q) => q[0])))];
const out = Object.fromEntries(KINDS.map((k) => [k, []]));
{
	const step = 25;
	const box = (id) => { const xs = RI.byId[id].polygon.map((p) => p[0]), ys = RI.byId[id].polygon.map((p) => p[1]); return [Math.min(...xs), Math.min(...ys), Math.max(...xs), Math.max(...ys)]; };
	const B = [box("graveyard"), box("wasteland")].reduce((a, b) => [Math.min(a[0], b[0]), Math.min(a[1], b[1]), Math.max(a[2], b[2]), Math.max(a[3], b[3])]);
	for (let gx = B[0]; gx < B[2]; gx += step) for (let gy = B[1]; gy < B[3]; gy += step) {
		const cx = gx + step / 2, cy = gy + step / 2, zl = zoneLetter(cx, cy), plan = PLAN[zl];
		if (!plan) continue;
		const ci = Math.round(gx / step), cj = Math.round(gy / step), field = 0.5 + 0.5 * RI.fbm(cx / 150, cy / 150, 951, 3), hc = hAt(cx, cy);
		for (let k = 0; k < plan.length; k++) {
			const [kind, perHa, s0, s1, clump] = plan[k];
			const alt = /shrub|holly|hazel|char_tree/.test(kind) ? Math.max(0.2, 1 - Math.max(0, hc - 250) / 400) : 1;
			const want = perHa * alt * step * step / 1e4 * (1 - clump + clump * 2 * field), n = Math.floor(want) + (rnd(ci, cj, 71 + k) < want - Math.floor(want) ? 1 : 0);
			for (let q = 0; q < n; q++) {
				const x = gx + step * rnd(ci, cj, 700 + k * 17 + q * 3), y = gy + step * rnd(ci, cj, 701 + k * 17 + q * 3);
				if (zoneLetter(x, y) !== zl || !ok(kind, x, y)) continue;
				const sc = s0 + (s1 - s0) * rnd(ci, cj, 800 + k * 17 + q);
				out[kind].push(Math.round(x * 100), Math.round(y * 100), Math.round(hAt(x, y) * 100 - (kind.endsWith("rock") ? 25 : /tree|holly|hazel|dead/.test(kind) ? 15 : 0)), Math.round(360 * rnd(ci, cj, 900 + k * 17 + q)), +sc.toFixed(3));
			}
		}
	}
}

// ---- into the map's dressing file -----------------------------------------------------------------------------------------
const D = read("Data/wildreach_dressing.json");
// (what earlier passes laid on these lands that isn't theirs comes off: the first pass's and the neighbours' over the border)
const OURS = new Set(["(", ")", "[", "]", "{", "-", "}", ";", ":", ",", ".", "/"]);
const KEEP_ON = /^(driftwood|wrack|beach_pebbles|dune_grass|black_pebbles)$/;
let off = 0;
for (const [kind, arr] of Object.entries(D.instances)) {
	const keep = [];
	for (let q = 0; q + 4 < arr.length; q += 5) {
		const x = arr[q] / 100, y = arr[q + 1] / 100;
		if (OURS.has(zoneLetter(x, y)) && !KEEP_ON.test(kind)) { off++; continue; }
		keep.push(arr[q], arr[q + 1], arr[q + 2], arr[q + 3], arr[q + 4]);
	}
	D.instances[kind] = keep;
	D.counts[kind] = keep.length / 5;
}
// (shared kinds, char_tree, forest_holly, forest_hazel, swamp_bones, keep the other lands' and gain these; no forest_dead:
// its smooth bare trunks on spiked roots read as untextured poles among the char trees and the churchyard's graves)
for (const [k, v] of Object.entries(out)) { D.instances[k] = [...(D.instances[k] || []), ...v]; D.counts[k] = D.instances[k].length / 5; }
// the map's points of interest: the two lands' landmarks and camps at their round island spots
D.pois = (D.pois || []).filter((p) => p.biome !== "graveyard" && p.biome !== "wasteland");
for (const s of G.sites || []) if (s.landmark || s.kind === "camp") D.pois.push({ name: s.name || s.id, kind: s.kind === "camp" ? "camp" : "landmark", x: Math.round(s.x * 100), y: Math.round(s.y * 100), z: Math.round((s.z || hAt(s.x, s.y)) * 100), biome: "graveyard" });
for (const p of W.pois || []) if (p.landmark) D.pois.push({ name: p.name || p.id, kind: "landmark", x: Math.round(p.at[0] * 100), y: Math.round(p.at[1] * 100), z: Math.round(hAt(p.at[0], p.at[1]) * 100), biome: "wasteland" });
(W.camps || []).forEach((c, i) => D.pois.push({ name: `Wasteland camp ${i + 1}`, kind: "camp", x: Math.round(c.x * 100), y: Math.round(c.y * 100), z: Math.round(c.z * 100), biome: "wasteland" }));
fs.writeFileSync(path.join(root, "Data/wildreach_dressing.json"), JSON.stringify(D));
console.log(`grave/waste dressing: ${Object.entries(out).map(([k, v]) => `${k} ${v.length / 5}`).join(", ")}; ${off} pieces of other dressing off them; ${((Date.now() - t0) / 1000).toFixed(1)} s`);
