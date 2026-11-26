// The Storm peaks' dressing on the round island (slice 6): its wind-bent pines and krummholz, granite boulders, slate scree
// and grey-green shrubs (the storm_* kinds Tools/terrain/storm_peaks.mjs laid on the Old Island's continent,
// Data/island_dressing.json) moved through Tools/terrain/storm_desert.mjs into Data/wildreach_dressing.json, as
// forest_swamp_dressing.mjs moves the forest's and the Swamp's:
//   - each piece where the map puts its spot, its yaw turned with the map, at the round island's ground (its old height
//     over the ground kept: a scree heap's sink);
//   - where the map stretches the old land pieces are added beside the old ones (the same kind, within their own spacing)
//     and where it squeezes some are left out, so each place keeps the old land's density;
//   - nothing on the round island's roads, the old land's routes, its places, the meadow, out of the land, or too steep;
//   - P7 the Crown's Foot (new: the mountain front from the crest down to the meadow) gets its own: krummholz thinning
//     up the spurs, shrubs and thrift low down, boulders, scree under the steep faces.
// The Desert's dressing is its own (Data/wildreach_desert.json decor, drawn by its scenery: storm_desert_content.mjs).
//   node Tools/terrain/storm_desert_dressing.mjs   (after forest_swamp_dressing.mjs and storm_desert_content.mjs)
import fs from "fs";
import path from "path";
import zlib from "zlib";
import { fileURLToPath } from "url";
import * as RI from "./round_island.mjs";
import * as SD from "./storm_desert.mjs";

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
const STORM = new Set(["!", "#", "$", "%", "&", "*", "+"]), DESERT = new Set(["=", "?", "@", "^", "<", ">", "|"]);
const landOf = (x, y) => { const z = zoneLetter(x, y); return STORM.has(z) ? "storm_peaks" : DESERT.has(z) ? "desert" : null; };
// Surface classes nothing stands on: river bed, roads (a land's, a main road's), the lake's bed, cobbles, plaza, the Glass
// Scar's fulgurite, snow (round_ground.mjs SURF).
const BARE = new Set([1, 7, 10, 11, 12, 13, 92, 93]);

// ---- places kept clear (the content file's sites, shrines, kit, camps, bridges, routes) -----------------------------------
const CLEAR = [];
const SP = read("Data/wildreach_storm_peaks.json");
for (const s of SP.sites || []) CLEAR.push([s.x, s.y, s.kind === "camp" ? 26 : s.landmark ? 40 : 24]);
for (const k of SP.kit || []) CLEAR.push([k.x, k.y, 12]);
for (const c of SP.camps || []) CLEAR.push([c.x, c.y, 26]);
for (const r of SP.routes || []) for (let i = 0; i < r.pts.length; i++) CLEAR.push([r.pts[i][0], r.pts[i][1], (r.w || 5) / 2 + 4]);
for (const b of SP.bridges || []) for (let t = 0; t <= 1; t += 0.05) CLEAR.push([b.from[0] + (b.to[0] - b.from[0]) * t, b.from[1] + (b.to[1] - b.from[1]) * t, 8]);
for (const a of Object.values(SP.arenas || {})) if (typeof a.x === "number") CLEAR.push([a.x, a.y, 45]);
for (const r of read("Data/wildreach_world.json").shrines.list) if (r.biome === "storm_peaks" && Array.isArray(r.at)) CLEAR.push([r.at[0], r.at[1], 30]);
const CELL = 64, grid = new Map();
for (const c of CLEAR) for (let i = Math.floor((c[0] - c[2]) / CELL); i <= Math.floor((c[0] + c[2]) / CELL); i++) for (let j = Math.floor((c[1] - c[2]) / CELL); j <= Math.floor((c[1] + c[2]) / CELL); j++) { const k = i + "," + j; if (!grid.has(k)) grid.set(k, []); grid.get(k).push(c); }
const onPlace = (x, y) => (grid.get(Math.floor(x / CELL) + "," + Math.floor(y / CELL)) || []).some(([cx, cy, r]) => Math.hypot(x - cx, y - cy) < r);
const meadow = (x, y) => Math.hypot(x, y) < RI.meadowR(RI.bearingOf(x, y)) + 30;
// (the ways alone, for the crags: a landmark's own faces are rock too)
const WAYS = [];
for (const r of SP.routes || []) for (let i = 0; i < r.pts.length; i++) WAYS.push([r.pts[i][0], r.pts[i][1], (r.w || 5) / 2 + 3]);
for (const b of SP.bridges || []) for (let q = 0; q <= 1; q += 0.05) WAYS.push([b.from[0] + (b.to[0] - b.from[0]) * q, b.from[1] + (b.to[1] - b.from[1]) * q, 6]);
const wgrid = new Map();
for (const c of WAYS) { const k = Math.floor(c[0] / CELL) + "," + Math.floor(c[1] / CELL); if (!wgrid.has(k)) wgrid.set(k, []); wgrid.get(k).push(c); }
const onWay = (x, y) => { for (let a = -1; a <= 1; a++) for (let b = -1; b <= 1; b++) for (const [cx, cy, r] of wgrid.get((Math.floor(x / CELL) + a) + "," + (Math.floor(y / CELL) + b)) || []) if (Math.hypot(x - cx, y - cy) < r) return true; return false; };

// ---- one piece: where it may stand --------------------------------------------------------------------------------------
const MAXSLOPE = { storm_pine: 32, storm_shrub: 36, granite_rock: 42, slate_scree: 62 };
function ok(kind, x, y) {
	if (landOf(x, y) !== "storm_peaks" || meadow(x, y) || hAt(x, y) < 1.5) return false;
	if (BARE.has(surfAt(x, y)) || onPlace(x, y)) return false;
	const sl = slopeDeg(x, y);
	if (sl > (MAXSLOPE[kind] || 35)) return false;
	if (kind === "slate_scree" && sl < 22) return false;
	return true;
}
const rnd = (a, b, c) => { let h = Math.imul(a | 0, 374761393) ^ Math.imul(b | 0, 668265263) ^ Math.imul(c | 0, 1274126177); h = Math.imul(h ^ (h >>> 13), 1274126177); return ((h ^ (h >>> 16)) >>> 0) / 4294967296; };
const areaScale = (p) => { const a = SD.toRound("storm_peaks", p), b = SD.toRound("storm_peaks", [p[0] + 2, p[1]]), c = SD.toRound("storm_peaks", [p[0], p[1] + 2]); return Math.abs((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])) / 4; };

// ---- moving the old kinds -------------------------------------------------------------------------------------------------
const OLD = read("Data/island_dressing.json");
const out = {}, counts = {};
for (const kind of ["storm_pine", "granite_rock", "slate_scree", "storm_shrub"]) {
	const arr = OLD.instances[kind] || [], n = arr.length / 5, res = [];
	const spacing = Math.sqrt(9.5e6 / Math.max(1, n));
	for (let q = 0; q < n; q++) {
		const b = q * 5, p = [arr[b] / 100, arr[b + 1] / 100], z = arr[b + 2] / 100, yaw = arr[b + 3], sc = arr[b + 4];
		const o = SD.fromRound("storm_peaks", SD.toRound("storm_peaks", p));
		if (!o.inside) continue;
		const lift = Math.max(-2, Math.min(z - SD.stormOldRaw(p), 2));
		// (at most 4 for one: where the old coast folds the map stretches a strip of it hundreds of times)
		const A = Math.min(4, areaScale(p)), keep = Math.min(1, A), extra = Math.max(0, A - 1);
		const nCopies = (rnd(q, 7, kind.length) < keep ? 1 : 0) + Math.floor(extra) + (rnd(q, 11, kind.length) < extra - Math.floor(extra) ? 1 : 0);
		const [X, Y] = SD.toRound("storm_peaks", p), Yaw = SD.yawToRound("storm_peaks", p, yaw);
		for (let c = 0; c < nCopies; c++) {
			const j = c === 0 && rnd(q, 7, kind.length) < keep ? 0 : 1;
			const ang = rnd(q, 13 + c, 3) * 2 * Math.PI, rad = j * spacing * (0.35 + 0.65 * rnd(q, 17 + c, 5));
			const x = X + Math.cos(ang) * rad, y = Y + Math.sin(ang) * rad;
			if (!ok(kind, x, y)) continue;
			// (pines lean with the east wind, their yaw near east on the old land: turned with the map, kept)
			const Z = hAt(x, y) + lift;
			res.push(Math.round(x * 100), Math.round(y * 100), Math.round(Z * 100), Math.round(j && kind !== "storm_pine" ? Yaw + 360 * rnd(q, 19 + c, 7) : Yaw + (j ? 25 * (rnd(q, 19 + c, 7) - 0.5) : 0)), +(sc * (j ? 0.85 + 0.3 * rnd(q, 23 + c, 9) : 1)).toFixed(3));
		}
	}
	out[kind] = res;
}

// ---- P7 the Crown's Foot: its own ------------------------------------------------------------------------------------------
// per hectare: [kind, count, scale lo, scale hi, clump]; the pines thin out with height (krummholz), the shrubs low down.
{
	const plan = [["storm_pine", 5, 0.45, 0.85, 0.6], ["storm_shrub", 34, 0.6, 1.1, 0.5], ["granite_rock", 5, 0.5, 1.4, 0.5], ["slate_scree", 4, 0.6, 1.4, 0.3]];
	const windYaw = (() => { const pts = out.storm_pine; let sx = 0, sy = 0; for (let q = 0; q + 4 < pts.length; q += 5) { sx += Math.cos(pts[q + 3] * RAD); sy += Math.sin(pts[q + 3] * RAD); } return Math.atan2(sy, sx) / RAD; })();
	const step = 25, xs = RI.byId.storm_peaks.polygon.map((p) => p[0]), ys = RI.byId.storm_peaks.polygon.map((p) => p[1]);
	for (let gx = Math.min(...xs); gx < Math.max(...xs); gx += step) for (let gy = Math.min(...ys); gy < Math.max(...ys); gy += step) {
		const cx = gx + step / 2, cy = gy + step / 2;
		if (zoneLetter(cx, cy) !== "+") continue;
		const ci = Math.round(gx / step), cj = Math.round(gy / step), field = 0.5 + 0.5 * RI.fbm(cx / 160, cy / 160, 931, 3), hc = hAt(cx, cy);
		for (let k = 0; k < plan.length; k++) {
			const [kind, perHa, s0, s1, clump] = plan[k];
			const alt = kind === "storm_pine" ? Math.max(0, 1 - Math.max(0, hc - 300) / 350) : kind === "storm_shrub" ? Math.max(0.25, 1 - Math.max(0, hc - 200) / 500) : 1;
			const want = perHa * alt * step * step / 1e4 * (1 - clump + clump * 2 * field), n = Math.floor(want) + (rnd(ci, cj, 31 + k) < want - Math.floor(want) ? 1 : 0);
			for (let q = 0; q < n; q++) {
				const x = gx + step * rnd(ci, cj, 100 + k * 17 + q * 3), y = gy + step * rnd(ci, cj, 101 + k * 17 + q * 3);
				if (!ok(kind, x, y)) continue;
				const h = hAt(x, y), yaw = kind === "storm_pine" ? windYaw + 25 * (rnd(ci, cj, 200 + k * 17 + q) - 0.5) : 360 * rnd(ci, cj, 200 + k * 17 + q);
				const sc = kind === "storm_pine" ? (h > 350 ? s0 : s0 + (s1 - s0) * rnd(ci, cj, 300 + k * 17 + q)) : s0 + (s1 - s0) * rnd(ci, cj, 300 + k * 17 + q);
				out[kind].push(Math.round(x * 100), Math.round(y * 100), Math.round(h * 100 - (kind === "slate_scree" ? 120 : 0)), Math.round(yaw), +sc.toFixed(3));
			}
		}
	}
}
// ---- the steep faces: rock ------------------------------------------------------------------------------------------------
// (11-26 first look: at the round island's 4 m the Storm's cliffs, gorge walls and needles were smooth grey felt) Its
// faces over 42 degrees wear the Tundra's crag panels at twice their size (storm_crag, 10-24 m across), facing down the
// slope, about one to every 230 m2 of face; none on a road, a place, a bridge or in front of a cave's mouth.
{
	const CAVES = (LAND.caves || []).filter((c) => landOf(c.mouth[0], c.mouth[1]) === "storm_peaks");
	const STEP = 6, DEG = 42, AREA = 230;
	let n = 0;
	const xs = RI.byId.storm_peaks.polygon.map((p) => p[0]), ys = RI.byId.storm_peaks.polygon.map((p) => p[1]);
	for (let gx = Math.min(...xs); gx < Math.max(...xs); gx += STEP) for (let gy = Math.min(...ys); gy < Math.max(...ys); gy += STEP) {
		const ci = Math.round(gx / STEP), cj = Math.round(gy / STEP), sl0 = slopeDeg(gx + STEP / 2, gy + STEP / 2);
		if (sl0 < DEG - 3) continue;
		// (the sheerest faces closer: between panels 230 m2 apart a gorge's wall showed the ground's own stretched face)
		const want = STEP * STEP / Math.max(0.12, Math.cos(Math.min(83, sl0) * RAD)) / (AREA * (sl0 > 60 ? 0.65 : 1)), tries = Math.floor(want) + (rnd(ci, cj, 905) < want - Math.floor(want) ? 1 : 0);
		for (let q = 0; q < tries; q++) {
			const x = gx + STEP * rnd(ci, cj, 901 + q * 11), y = gy + STEP * rnd(ci, cj, 902 + q * 11);
			if (landOf(x, y) !== "storm_peaks" || slopeDeg(x, y) < DEG || hAt(x, y) < 2 || BARE.has(surfAt(x, y)) || onWay(x, y)) continue;
			if (CAVES.some((c) => Math.hypot(x - c.mouth[0], y - c.mouth[1]) < 26)) continue;
			const gxh = hAt(x + 3, y) - hAt(x - 3, y), gyh = hAt(x, y + 3) - hAt(x, y - 3), gl = Math.hypot(gxh, gyh) || 1;
			// (on a thin feature, a pier or a needle's top, the big panels stood off it as stacked boxes: their size follows how
			// much steep face there is round them, a third of the ring 14 m out)
			let steep = 0; for (let a2 = 0; a2 < 8; a2++) if (slopeDeg(x + 14 * Math.cos(a2 * Math.PI / 4), y + 14 * Math.sin(a2 * Math.PI / 4)) > DEG - 6) steep++;
			const big = Math.min(1, steep / 4);
			(out.storm_crag ||= []).push(Math.round(x * 100), Math.round(y * 100), Math.round(hAt(x, y) * 100), Math.round(Math.atan2(-gyh / gl, -gxh / gl) / RAD + (rnd(ci, cj, 903 + q * 11) - 0.5) * 18), +((0.8 + 0.8 * big) + (0.4 + 0.4 * big) * rnd(ci, cj, 904 + q * 11)).toFixed(3));
			n++;
		}
	}
	console.log(`storm crags: ${n} panels on faces over ${DEG} degrees`);
}
// (its boulders lichened, not snowed on: storm_granite)
out.storm_granite = out.granite_rock; delete out.granite_rock;
for (const k of Object.keys(out)) counts[k] = out[k].length / 5;

// ---- into the map's dressing file -----------------------------------------------------------------------------------------
const W = read("Data/wildreach_dressing.json");
// what the earlier passes laid on these lands that isn't theirs (the Volcanic's char trees, ember shrubs and rubble over
// its border, the meadow's and the tundra's kinds) comes off; their beaches keep their pebbles, wrack, driftwood and marram
let off = 0;
for (const [kind, arr] of Object.entries(W.instances)) {
	if (/^(storm_pine|slate_scree|storm_shrub|storm_granite|storm_crag)$/.test(kind)) { delete W.instances[kind]; continue; }
	const keep = [];
	for (let q = 0; q + 4 < arr.length; q += 5) {
		const x = arr[q] / 100, y = arr[q + 1] / 100, L = landOf(x, y);
		const drop = L && !/^(driftwood|wrack|beach_pebbles|dune_grass|black_pebbles)$/.test(kind);
		if (drop) { off++; continue; }
		keep.push(arr[q], arr[q + 1], arr[q + 2], arr[q + 3], arr[q + 4]);
	}
	W.instances[kind] = keep;
	W.counts[kind] = keep.length / 5;
}
for (const [k, v] of Object.entries(out)) { W.instances[k] = (W.instances[k] || []).concat(v); W.counts[k] = W.instances[k].length / 5; }
// the map's points of interest: the two lands' landmarks and camps at their round island spots
const P = (W.pois || []).filter((p) => p.biome !== "storm_peaks" && p.biome !== "desert");
for (const s of SP.sites || []) if (s.landmark || s.kind === "camp") P.push({ name: s.name || s.id, kind: s.kind === "camp" ? "camp" : "landmark", x: Math.round(s.x * 100), y: Math.round(s.y * 100), z: Math.round((s.z || hAt(s.x, s.y)) * 100), biome: "storm_peaks" });
{
	const D = read("Data/wildreach_desert.json");
	for (const s of [...(D.landmarks || []), ...(D.sites || []).filter((q) => q.kind === "camp")]) if (typeof s.x === "number") P.push({ name: s.name || s.id, kind: s.kind === "camp" ? "camp" : "landmark", x: Math.round(s.x * 100), y: Math.round(s.y * 100), z: Math.round((s.z || hAt(s.x, s.y)) * 100), biome: "desert" });
}
W.pois = P;
fs.writeFileSync(path.join(root, "Data/wildreach_dressing.json"), JSON.stringify(W));
console.log(`storm dressing: ${Object.entries(counts).map(([k, v]) => `${k} ${v}`).join(", ")}; ${off} pieces of other lands' dressing off them; ${((Date.now() - t0) / 1000).toFixed(1)} s`);
