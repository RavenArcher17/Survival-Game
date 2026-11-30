// The Ocean & reefs' ground dressed on the round island (slice 10), into Data/wildreach_dressing.json, as
// grave_waste_dressing.mjs does:
//   - its old land (O1..O5 and the Spine: the round island's zone letters 1..5 and 7) has its own decor, moved with it
//     (Data/wildreach_ocean.json decor: dune grass, driftwood, the Spine's granite, kelp, coral...; drawn by
//     WROceanScenery), so the first pass's and the neighbours' dressing comes off it, but the shore's wrack and pebbles;
//   - its tamarisk scrub is the dressing's salt scrub (storm_shrub), where ocean_content.mjs moved it;
//   - O6 the Saltgate Vale is new ground: wind-bent scrub and the Spine's granite tumbled down its inner face, thinning
//     with height, clumped; nothing on the roads, the stream, the Ocean's places, the meadow, or too steep;
//   - the map's points of interest gain the Ocean's landmarks and camps.
//   node Tools/terrain/ocean_dressing.mjs   (after ocean_content.mjs and the other dressing scripts)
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
// Surface classes nothing stands on: river bed, bank, roads, the lake's bed, cobbles, plaza, hidden (round_ground.mjs SURF).
const BARE = new Set([1, 2, 7, 10, 11, 12, 13, 255]);

// ---- places kept clear ----------------------------------------------------------------------------------------------
const O = read("Data/wildreach_ocean.json"), CLEAR = [];
for (const s of [...(O.sites || []), ...(O.landmarks || [])]) CLEAR.push([s.x, s.y, s.camp || s.kind === "camp" ? 26 : Math.max(26, (s.size || 0) / 2 + 10)]);
for (const k of O.kit || []) CLEAR.push([k.x, k.y, 14]);
for (const r of read("Data/wildreach_world.json").shrines.list) if (r.biome === "ocean" && Array.isArray(r.at)) CLEAR.push([r.at[0], r.at[1], 30]);
for (const c of O.caves || []) CLEAR.push([c.x, c.y, 40]);
const CELL = 64, grid = new Map();
for (const c of CLEAR) for (let i = Math.floor((c[0] - c[2]) / CELL); i <= Math.floor((c[0] + c[2]) / CELL); i++) for (let j = Math.floor((c[1] - c[2]) / CELL); j <= Math.floor((c[1] + c[2]) / CELL); j++) { const k = i + "," + j; if (!grid.has(k)) grid.set(k, []); grid.get(k).push(c); }
const onPlace = (x, y) => (grid.get(Math.floor(x / CELL) + "," + Math.floor(y / CELL)) || []).some(([cx, cy, r]) => Math.hypot(x - cx, y - cy) < r);
const meadow = (x, y) => Math.hypot(x, y) < RI.meadowR(RI.bearingOf(x, y)) + 30;
const MAXSLOPE = { storm_shrub: 34, storm_granite: 46 };
const ok = (kind, x, y) => !meadow(x, y) && hAt(x, y) > 1.5 && !BARE.has(surfAt(x, y)) && !onPlace(x, y) && slopeDeg(x, y) <= (MAXSLOPE[kind] || 35);
const rnd = (a, b, c) => { let h = Math.imul(a | 0, 374761393) ^ Math.imul(b | 0, 668265263) ^ Math.imul(c | 0, 1274126177); h = Math.imul(h ^ (h >>> 13), 1274126177); return ((h ^ (h >>> 16)) >>> 0) / 4294967296; };

// ---- the Vale's own ---------------------------------------------------------------------------------------------------
// per hectare: [kind, count, scale lo, scale hi, clump]; "6" O6 the Saltgate Vale (round_ground.mjs SUBLETTER). The scrub
// thins out up the Spine's inner face; the granite thickens up it (fallen from the crest).
const PLAN = { "6": [["storm_shrub", 14, 0.55, 1.05, 0.65], ["storm_granite", 2.5, 0.45, 1.2, 0.7]] };
const KINDS = [...new Set(Object.values(PLAN).flatMap((p) => p.map((q) => q[0])))];
const out = Object.fromEntries(KINDS.map((k) => [k, []]));
{
	const step = 25, xs = RI.byId.ocean.polygon.map((p) => p[0]), ys = RI.byId.ocean.polygon.map((p) => p[1]);
	for (let gx = Math.min(...xs); gx < Math.max(...xs); gx += step) for (let gy = Math.min(...ys); gy < Math.max(...ys); gy += step) {
		const cx = gx + step / 2, cy = gy + step / 2, zl = zoneLetter(cx, cy), plan = PLAN[zl];
		if (!plan) continue;
		const ci = Math.round(gx / step), cj = Math.round(gy / step), field = 0.5 + 0.5 * RI.fbm(cx / 150, cy / 150, 961, 3), hc = hAt(cx, cy);
		for (let k = 0; k < plan.length; k++) {
			const [kind, perHa, s0, s1, clump] = plan[k];
			const alt = kind === "storm_shrub" ? Math.max(0.25, 1 - Math.max(0, hc - 120) / 260) : 0.6 + Math.min(1.4, Math.max(0, hc - 60) / 150);
			const want = perHa * alt * step * step / 1e4 * (1 - clump + clump * 2 * field), n = Math.floor(want) + (rnd(ci, cj, 91 + k) < want - Math.floor(want) ? 1 : 0);
			for (let q = 0; q < n; q++) {
				const x = gx + step * rnd(ci, cj, 710 + k * 17 + q * 3), y = gy + step * rnd(ci, cj, 711 + k * 17 + q * 3);
				if (zoneLetter(x, y) !== zl || !ok(kind, x, y)) continue;
				const sc = s0 + (s1 - s0) * rnd(ci, cj, 810 + k * 17 + q);
				out[kind].push(Math.round(x * 100), Math.round(y * 100), Math.round(hAt(x, y) * 100 - (kind.endsWith("granite") ? 25 : 0)), Math.round(360 * rnd(ci, cj, 910 + k * 17 + q)), +sc.toFixed(3));
			}
		}
	}
}

// ---- the old land's tamarisk scrub (ocean_content.mjs moves it out of the Ocean's decor: as code meshes it held a third of
// the Ocean's mesh memory): the dressing's grey-green salt scrub where it stood, but off places, roads and the meadow ---
{
	let rows = [];
	try { rows = read("Saved/RoundIsland/ocean_tamarisk.json"); } catch { /* none */ }
	let n = 0;
	for (const [x, y, z, yaw, sc] of rows) {
		if (meadow(x, y) || BARE.has(surfAt(x, y)) || onPlace(x, y) || hAt(x, y) < 0.8 || slopeDeg(x, y) > MAXSLOPE.storm_shrub) continue;
		out.storm_shrub.push(Math.round(x * 100), Math.round(y * 100), Math.round(hAt(x, y) * 100), Math.round(yaw), +(1.3 * (sc || 1)).toFixed(3));
		n++;
	}
	console.log(`ocean dressing: ${n} of the old land's ${rows.length} tamarisks as salt scrub`);
}

// ---- into the map's dressing file -----------------------------------------------------------------------------------------
const D = read("Data/wildreach_dressing.json");
// (the old land's own decor is the Ocean's: what earlier passes laid there comes off, but the shore's wrack and pebbles)
const OLD = new Set(["1", "2", "3", "4", "5", "7"]), VALE = "6", KEEP_ON = /^(wrack|beach_pebbles)$/;
let off = 0;
for (const [kind, arr] of Object.entries(D.instances)) {
	const keep = [];
	for (let q = 0; q + 4 < arr.length; q += 5) {
		const zl = zoneLetter(arr[q] / 100, arr[q + 1] / 100);
		if ((OLD.has(zl) && !KEEP_ON.test(kind)) || (zl === VALE && !KINDS.includes(kind))) { off++; continue; }
		keep.push(arr[q], arr[q + 1], arr[q + 2], arr[q + 3], arr[q + 4]);
	}
	D.instances[kind] = keep;
	D.counts[kind] = keep.length / 5;
}
for (const [k, v] of Object.entries(out)) { D.instances[k] = [...(D.instances[k] || []), ...v]; D.counts[k] = D.instances[k].length / 5; }
// the map's points of interest: the Ocean's landmarks and camps
D.pois = (D.pois || []).filter((p) => p.biome !== "ocean");
for (const l of O.landmarks || []) D.pois.push({ name: l.name || l.id, kind: "landmark", x: Math.round(l.x * 100), y: Math.round(l.y * 100), z: Math.round(hAt(l.x, l.y) * 100), biome: "ocean" });
for (const s of O.sites || []) if (s.camp || s.kind === "camp") D.pois.push({ name: s.name || "camp", kind: "camp", x: Math.round(s.x * 100), y: Math.round(s.y * 100), z: Math.round(s.z * 100), biome: "ocean" });
fs.writeFileSync(path.join(root, "Data/wildreach_dressing.json"), JSON.stringify(D));
console.log(`ocean dressing: ${Object.entries(out).map(([k, v]) => `${k} ${v.length / 5}`).join(", ")}; ${off} pieces of other dressing off it; ${((Date.now() - t0) / 1000).toFixed(1)} s`);
