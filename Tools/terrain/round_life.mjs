// The round island's creatures for the lands its map brings by their own files (the creatures pass, 12-01):
//   Data/wildreach_life.json   dens for the Ancient forest, the Swamp, the Storm peaks and the Graveyard, per sub-zone
//                              (beside the Volcanic's and the Tundra's, Tools/terrain/fire_frost_dressing.mjs), kinds from
//                              the Old Island's Data/spawn_regions.json tables given out by sub-zone. The Desert, the Ocean
//                              and the Corrupted wasteland bring out their own (UWRDesertLife, UWROceanLife, UWRVoidLife), the
//                              Graveyard's catacombs theirs (UWRGraveLife), so none of theirs here.
//   Data/wildreach_world.json  "invasions": one pair each way over every border on the ring (the Old Island's pairs were
//                              its own neighbours: Desert <-> Ocean, Storm <-> Swamp... aren't neighbours here), each land
//                              sending its own invasion party (its leader and day / night kinds, as its Old Island pair),
//                              through a crossing on the border (a main road's crossroads where one runs there).
//   Data/wildreach_world.json  "warHalls": where each endgame war hall's gate stands on this map (the Old Island's stood by
//                              a pass between its two lands; Fire and Frost don't meet on the ring: Raven 12-02, "At
//                              Hearthmoot", a door cut into the bank under the city's hill by the south-west road).
// Run after the content and dressing scripts (it reads the dressing's points of interest and the lands' files):
//   node Tools/terrain/round_life.mjs
import fs from "fs";
import path from "path";
import zlib from "zlib";
import { fileURLToPath } from "url";
import { trunks, pt } from "./round_island.mjs";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
const read = (p) => JSON.parse(fs.readFileSync(path.join(root, p), "utf8"));
const LAND = read("Data/lands/island.json"), LAYOUT = read("Tools/terrain/round_island_layout.json");
const HF = LAND.heightfield, N = HF.samples, STEP = HF.step, X0 = HF.x0, Y0 = HF.y0;
const BIN = zlib.inflateSync(fs.readFileSync(path.join(root, "Data/lands", HF.file)));
const hAt = (x, y) => {
	const fx = Math.max(0, Math.min(N - 1.001, (x - X0) / STEP)), fy = Math.max(0, Math.min(N - 1.001, (y - Y0) / STEP)), i = Math.floor(fx), j = Math.floor(fy), tx = fx - i, ty = fy - j;
	const s = (c, r) => { const k = r * N + c; return ((BIN[k * 2] | (BIN[k * 2 + 1] << 8)) - HF.offset) / HF.unitsPerMetre; };
	return s(i, j) * (1 - tx) * (1 - ty) + s(i + 1, j) * tx * (1 - ty) + s(i, j + 1) * (1 - tx) * ty + s(i + 1, j + 1) * tx * ty;
};
const surfAt = (x, y) => BIN[N * N * 2 + Math.round((y - Y0) / STEP) * N + Math.round((x - X0) / STEP)];
const slopeAt = (x, y) => Math.atan(Math.hypot(hAt(x + 3, y) - hAt(x - 3, y), hAt(x, y + 3) - hAt(x, y - 3)) / 6) * 180 / Math.PI;
const G = LAND.zoneGrid;
const ZONE = Object.fromEntries(LAND.zones.map((z) => [z.letter, z]));
const zoneAt = (x, y) => { const r = G.rows[Math.floor((y - G.y0) / G.cell)]; const z = r ? ZONE[r[Math.floor((x - G.x0) / G.cell)]] : undefined; return z; };
const zoneIdAt = (x, y) => zoneAt(x, y)?.id;
const landAt = (x, y) => zoneAt(x, y)?.biome;
const SURF = Object.fromEntries(LAND.surfaces.map((s) => [s.id, s.class]));
// Where no den lies: water, roads and paving, lava and ice, quag and quicksand, sheer rock.
const BARE = new Set(["bed", "bank", "road", "snow_road", "main_road", "plaza", "lake_bed", "cobble", "lava", "lava_crust", "lake_ice", "crevasse", "ice",
	"trail", "quag", "wall_rock", "d_brine", "d_quicksand", "d_slot", "d_plaza", "g_pave", "g_bed", "o_pool", "o_shallows", "o_road", "acid"].map((k) => SURF[k]).filter((v) => v !== undefined));
// A fixed hash (the same dens every run).
const rand = (a, b, s) => { let h = (Math.imul(a | 0, 374761393) + Math.imul(b | 0, 668265263) + Math.imul(s | 0, 2147483647)) | 0; h = Math.imul(h ^ (h >>> 13), 1274126177); h ^= h >>> 16; return (h >>> 0) / 4294967296; };

// ---- what dens keep clear of: every place, camp, shrine, arena, cave mouth and road of the four lands, and the map's
// points of interest (all lands)
const clear = [];
const keep = (x, y, r) => { if (Number.isFinite(x) && Number.isFinite(y) && Math.abs(x) < 7000 && Math.abs(y) < 7000) clear.push([x, y, r]); };
const keepLine = (pts, r) => { for (let i = 1; i < pts.length; i++) { const [ax, ay] = pts[i - 1], [bx, by] = pts[i], L = Math.hypot(bx - ax, by - ay); for (let t = 0; t <= L; t += r) keep(ax + (bx - ax) * t / L, ay + (by - ay) * t / L, r); } };
const RADIUS = { arenas: 90, camps: 70, camp: 70, village: 150, villages: 150, shrines: 40, sites: 45, landmarks: 45, caves: 35, crypts: 30, kit: 12, walkways: 10, hollow: 30, coven: 60, candle: 40, hexwalk: 40, gut: 40, bellwether: 30, rods: 15, bridges: 25 };
const sniff = (v, key, depth) => {
	if (depth > 6 || v === null || typeof v !== "object") return;
	if (Array.isArray(v)) {
		// a line of [x, y] points (a road, a route, a wall): kept clear 12 m either side
		if (v.length >= 3 && v.every((p) => Array.isArray(p) && p.length >= 2 && typeof p[0] === "number" && typeof p[1] === "number")) { keepLine(v, 12); return; }
		for (const e of v) sniff(e, key, depth + 1);
		return;
	}
	const r = (RADIUS[key] || 25) + (typeof v.radius === "number" && v.radius < 300 ? v.radius : 0);
	if (typeof v.x === "number" && typeof v.y === "number") keep(v.x, v.y, r);
	else if (Array.isArray(v.at) && typeof v.at[0] === "number") keep(v.at[0], v.at[1], r);
	for (const [k, e] of Object.entries(v)) if (k !== "zoneGrid" && k !== "water" && k !== "frame" && k !== "zones") sniff(e, RADIUS[k] ? k : key, depth + 1);
};
for (const f of ["wildreach_forest", "wildreach_swamp", "wildreach_storm_peaks", "wildreach_graveyard"]) sniff(read(`Data/${f}.json`), "", 0);
for (const p of read("Data/wildreach_dressing.json").pois || []) keep(p.x / 100, p.y / 100, p.kind === "village" ? 150 : p.kind === "camp" ? 70 : 50);
for (const r of LAYOUT.roads) { keepLine(r.points, 14); keep(...r.crossroads, 40); keep(...r.fort, 60); }
for (const L of LAYOUT.lands) if (L.road) keepLine(L.road, 12);
const CELL = 40, buckets = new Map();
for (const [x, y, r] of clear) {
	for (let i = Math.floor((x - r) / CELL); i <= Math.floor((x + r) / CELL); i++) for (let j = Math.floor((y - r) / CELL); j <= Math.floor((y + r) / CELL); j++) {
		const k = i + "," + j; if (!buckets.has(k)) buckets.set(k, []); buckets.get(k).push([x, y, r]);
	}
}
const isClear = (x, y, pad) => {
	for (let i = Math.floor((x - pad) / CELL); i <= Math.floor((x + pad) / CELL); i++) for (let j = Math.floor((y - pad) / CELL); j <= Math.floor((y + pad) / CELL); j++) {
		for (const [cx, cy, r] of buckets.get(i + "," + j) || []) if (Math.hypot(x - cx, y - cy) < r + pad) return false;
	}
	return true;
};
// The Swamp's water (8 m cells): dens only on its dry ground ('.').
const SW = read("Data/wildreach_swamp.json").water;
// (The lowest ground a den may lie on, m: well above the tide everywhere, but the Swamp's dry ground is all 0.7 to 2.2 m, so
// there the water map says what's dry. Until 12-28 it was 2 m there too, and most of the Swamp's herds had nowhere to go.)
const lowAt = (x, y) => landAt(x, y) === "swamp" ? 0.75 : 2;
const swampWet = (x, y) => { const r = SW.rows[Math.floor((y - SW.y0) / SW.cell)]; const c = r ? r[Math.floor((x - SW.x0) / SW.cell)] : "."; return c !== undefined && c !== "."; };

// ---- the dens --------------------------------------------------------------------------------------------------------
// Per sub-zone: [dens wanted, the day table, the night table] (weights). The Old Island's regions (spawn_regions.json
// forest_f1..f5, swamp_m1..m5, storm_*, graveyard_g1..g4) given to the sub-zones of the same name; the round island's own
// sub-zones (F6 the Wood Pasture, S6 the Willow Carr, P6 the Spire, P7 the Crown's Foot, G5 the Downs, G6 the Spine's
// face) from the nearest in kind. Counts by area at the Volcanic's and the Tundra's density (fewer on the heights).
// (Not in dens: the bosses' own kinds, their young and the risen, the Raiju (it comes with a thunderstorm), the
// Bramblewasp's swarms (the nests' own), the Murkjaw young (the channel mouths: WRSwampCreatures).)
const LIFE = {
	F1: [1.0, { fernsheep: 4, dappledoe: 3, glimmerfinch: 2, truffler: 2, hiveback: 1 }, { dappledoe: 2, truffler: 2, thornlynx: 1 }],
	F2: [1.0, { elderelk: 3, dappledoe: 3, truffler: 2, glimmerfinch: 2, rootcoil: 1 }, { rootcoil: 2, thornlynx: 2, elderelk: 1 }],
	F3: [0.8, { hiveback: 3, bramblewasp: 2, truffler: 2, glimmerfinch: 2, thornlynx: 1 }, { thornlynx: 2, truffler: 2, mossmaul: 1 }],
	F4: [0.8, { burlbeast: 3, thornlynx: 2, mossmaul: 2, rootcoil: 2, bramblewasp: 1 }, { thornlynx: 3, mossmaul: 2, rootcoil: 2 }],
	F5: [0.7, { thornlynx: 3, mossmaul: 3, rootcoil: 2, bramblewasp: 1 }, { thornlynx: 3, mossmaul: 2, rootcoil: 2 }],
	F6: [1.0, { fernsheep: 3, elderelk: 3, dappledoe: 3, truffler: 1 }, { dappledoe: 2, elderelk: 2, thornlynx: 1 }],
	S1: [1.0, { reedfowl: 4, slimeshell: 3, bogsnout: 3, mudhulk: 1 }, { lanterntoad: 3, bogsnout: 2, gorgeleech: 1 }],
	S2: [0.9, { mirestrider: 3, reedfowl: 2, hexcrow: 2, murkjaw: 1 }, { murkjaw: 2, gorgeleech: 2, lanterntoad: 2 }],
	S3: [0.9, { mirestrider: 3, mudhulk: 2, hexcrow: 2, bogstalker: 1 }, { bogstalker: 2, gorgeleech: 2, lanterntoad: 2 }],
	S4: [0.8, { bogstalker: 2, gorgeleech: 2, slimeshell: 2, murkjaw: 2 }, { gorgeleech: 2, murkjaw: 2, bogstalker: 2 }],
	S5: [0.7, { hexcrow: 3, murkjaw: 2, gorgeleech: 2 }, { murkjaw: 2, gorgeleech: 2, hexcrow: 1 }],
	S6: [1.0, { reedfowl: 3, mirestrider: 3, bogsnout: 3, mudhulk: 1 }, { lanterntoad: 3, bogsnout: 2, bogstalker: 1 }],
	P1: [1.0, { puffram: 4, rodcrest: 3, galeback: 2, voltfang: 1 }, { puffram: 2, voltfang: 3, rodcrest: 1 }],
	P2: [0.9, { galeback: 3, cragstrider: 3, puffram: 2, coilburrow: 1 }, { voltfang: 3, cragstrider: 2, coilburrow: 1 }],
	P3: [0.8, { stormkite: 3, cragstrider: 3, coilburrow: 2 }, { voltfang: 3, stormkite: 2 }],
	P4: [0.7, { coilburrow: 3, stormkite: 2, cragstrider: 2, thunderhorn: 1 }, { voltfang: 2, coilburrow: 2, thunderhorn: 1 }],
	P5: [0.7, { thunderhorn: 2, stormkite: 2, cragstrider: 2 }, { thunderhorn: 2, voltfang: 2 }],
	P6: [0.5, { thunderhorn: 3, stormkite: 2 }, { thunderhorn: 2, stormkite: 1 }],
	P7: [1.0, { puffram: 4, rodcrest: 3, galeback: 3 }, { puffram: 3, voltfang: 2 }],
	G1: [1.0, { mournhare: 4, marrowgoat: 3, gloamcrow: 2, palestrider: 2, gravehound: 1 }, { gravehound: 3, wraithmoth: 2, mournhare: 2 }],
	G2: [0.9, { palestrider: 3, tombback: 3, gloamcrow: 2, wickbeetle: 2 }, { gravehound: 2, wraithmoth: 2, tombback: 1, wickbeetle: 1 }],
	G3: [0.9, { tombback: 3, marrowgoat: 2, gloamcrow: 2, gravehound: 2 }, { gravehound: 3, tombback: 1, wraithmoth: 2 }],
	G4: [0.8, { palestrider: 3, gloamcrow: 2, gravehound: 2, cryptstalker: 1 }, { cryptstalker: 2, wraithmoth: 2, gravehound: 2 }],
	G5: [1.0, { mournhare: 3, marrowgoat: 4, palestrider: 2, gloamcrow: 2 }, { gravehound: 2, wraithmoth: 2, mournhare: 1 }],
	G6: [0.6, { palestrider: 2, gloamcrow: 2, cryptstalker: 2, marrowgoat: 2 }, { cryptstalker: 2, wraithmoth: 2 }],
};
// The Old Island's kinds must all be creatures still.
{
	const CRE = read("Data/creatures.json"), rows = Array.isArray(CRE.creatures || CRE) ? (CRE.creatures || CRE) : Object.values(CRE.creatures || CRE);
	const ids = new Set(rows.filter(Boolean).map((c) => c.id));
	for (const [z, [, day, night]] of Object.entries(LIFE)) for (const k of [...Object.keys(day), ...Object.keys(night)]) if (!ids.has(k)) throw new Error(`round_life: ${z} names ${k}, not a creature`);
}
const LIFE_FILE = read("Data/wildreach_life.json");
const OURS = new Set(Object.keys(LIFE));
// The density the Volcanic and the Tundra were given (their dens over their ground), applied to these.
const area = {};
for (let gx = -6600; gx < 6600; gx += 20) for (let gy = -6600; gy < 6600; gy += 20) { const z = zoneIdAt(gx + 10, gy + 10); if (z) area[z] = (area[z] || 0) + 400; }
LIFE_FILE.dens = LIFE_FILE.dens.filter((d) => !d[5]);   // the packs between the dens (below) are made afresh
const vtDens = LIFE_FILE.dens.filter((d) => !OURS.has(d[4])).length;
const vtArea = Object.entries(area).filter(([z]) => /^[VT][1-7]$/.test(z)).reduce((t, [, a]) => t + a, 0);
const perKm2 = vtDens / (vtArea / 1e6);
const GAP = 170;
const roll = (table, r) => { const e = Object.entries(table), tot = e.reduce((t, [, w]) => t + w, 0); let p = r * tot; for (const [k, w] of e) { p -= w; if (p <= 0) return k; } return e.at(-1)[0]; };
const cand = {};
for (let gx = -6600; gx < 6600; gx += 20) for (let gy = -6600; gy < 6600; gy += 20) {
	const z = zoneIdAt(gx + 10, gy + 10); if (!LIFE[z]) continue;
	(cand[z] ||= []).push([gx + 10, gy + 10, rand(Math.round(gx / 20), Math.round(gy / 20), 1201)]);
}
const dens = [], denCount = {}, why = {};
const taken = LIFE_FILE.dens.filter((d) => !OURS.has(d[4])).map((d) => [d[0], d[1]]);
const fail = (k) => (why[k] = (why[k] || 0) + 1);
for (const [z, [k, day, night]] of Object.entries(LIFE)) {
	const want = Math.max(3, Math.round(perKm2 * (area[z] || 0) / 1e6 * k));
	const list = (cand[z] || []).sort((a, b) => a[2] - b[2]);
	let n = 0;
	for (const [x, y] of list) {
		if (n >= want) break;
		const h = hAt(x, y);
		if (h < lowAt(x, y)) { fail("low"); continue; }
		if (BARE.has(surfAt(x, y))) { fail("bare"); continue; }
		if (slopeAt(x, y) > 28) { fail("steep"); continue; }
		if (landAt(x, y) === "swamp" && [[0, 0], [12, 0], [-12, 0], [0, 12], [0, -12]].some(([dx, dy]) => swampWet(x + dx, y + dy))) { fail("water"); continue; }
		if (!isClear(x, y, 25)) { fail("place"); continue; }
		// Not by a drop: the ground within 45 m all round keeps within 10 m of the den's (no cliff, gorge or crypt hole).
		if ([0, 1, 2, 3, 4, 5, 6, 7].some((q) => [20, 45].some((r) => Math.abs(hAt(x + r * Math.cos(q * Math.PI / 4), y + r * Math.sin(q * Math.PI / 4)) - h) > 10))) { fail("drop"); continue; }
		if (taken.some(([tx, ty]) => Math.hypot(tx - x, ty - y) < GAP)) { fail("gap"); continue; }
		taken.push([x, y]);
		const d = roll(day, rand(Math.round(x), Math.round(y), 31)), nt = roll(night, rand(Math.round(x), Math.round(y), 37));
		dens.push([Math.round(x), Math.round(y), d, nt, z]);
		n++;
	}
	denCount[z] = `${n}/${want}`;
}
// ---- the packs between the dens (Raven 12-27: "i see no creatures around me ... styled off of the game ark survival
// evolved"). ARK's way: animals everywhere you look, whatever land you start in; the plant eaters in numbers and in
// herds, a hunter or two among them, near water and in the open alike. So the ground between the dens is filled too, at
// about PER_KM2 animals (~20 within 200 m of you), each spot tested as a den's is, no two neighbours the same kind if it
// can be helped, and nothing that hunts within CALM metres of a camp or a village you can start at. Rows end in 1.
const PER_KM2 = 150, PACK_GAP = 78, CALM = 230;
{
	const CRE = read("Data/creatures.json"), rows = (Array.isArray(CRE.creatures || CRE) ? (CRE.creatures || CRE) : Object.values(CRE.creatures || CRE)).filter(Boolean);
	const DEF = Object.fromEntries(rows.map((c) => [c.id, c]));
	const mean = (k) => { const p = DEF[k]?.pack || [1, 1]; return (p[0] + p[1]) / 2; };
	const hunts = (k) => DEF[k]?.behavior === "aggressive";
	// The Volcanic's and the Tundra's tables (fire_frost_dressing.mjs LIFE), and the meadow's round Hearthmoot: grazers only.
	const FILL = {
		V1: [1, { pumicehog: 5, ashstrider: 4, cinderfang: 1 }, { cinderfang: 3, glowmoth: 2, pumicehog: 2 }],
		V2: [1, { ashstrider: 3, kilnmite: 3, basaltback: 2, emberhorn: 2 }, { cinderfang: 2, glowmoth: 3, kilnmite: 1, basaltback: 1 }],
		V3: [0.8, { kilnmite: 4, scorchwing: 2, basaltback: 2 }, { scorchwing: 2, basaltback: 2, glowmoth: 1 }],
		V4: [0.8, { kilnmite: 3, scorchwing: 3, ashstrider: 2 }, { glowmoth: 3, scorchwing: 2 }],
		V5: [0.6, { magmaw: 1, basaltback: 4, scorchwing: 2 }, { magmaw: 2, basaltback: 1 }],
		V6: [1, { pumicehog: 3, emberhorn: 3, ashstrider: 2 }, { cinderfang: 2, glowmoth: 2, emberhorn: 1 }],
		V7: [1, { emberhorn: 3, pumicehog: 3, cinderfang: 1 }, { cinderfang: 2, glowmoth: 3, pumicehog: 1 }],
		T1: [1, { snowpuff: 5, floeback: 3, aurora_fox: 2 }, { gloomhowl: 2, aurora_fox: 3, floeback: 2 }],
		T2: [1, { frostantler: 4, aurora_fox: 2, snowpuff: 2 }, { gloomhowl: 3, frostantler: 2, aurora_fox: 1 }],
		T3: [0.8, { floeback: 4, rimeshell: 3, snowpuff: 2 }, { floeback: 3, glacimaw: 2 }],
		T4: [0.6, { rimeshell: 3, glacimaw: 1, woolly_drudge: 2 }, { glacimaw: 2, rimeshell: 1 }],
		T5: [0.5, { rimeclaw: 1, glacimaw: 1, rimeshell: 2 }, { rimeclaw: 2, rimeshell: 1 }],
		T6: [1, { woolly_drudge: 4, frostantler: 3, snowpuff: 2 }, { gloomhowl: 2, frostantler: 2, woolly_drudge: 1 }],
		T7: [1, { woolly_drudge: 5, frostantler: 3, aurora_fox: 1 }, { gloomhowl: 2, woolly_drudge: 2 }],
		M: [0.5, { fernsheep: 4, dappledoe: 3, puffram: 1, truffler: 1 }, { dappledoe: 3, fernsheep: 3, truffler: 1 }],
	};
	for (const [z, [k, day, night]] of Object.entries(LIFE)) FILL[z] = [k, day, night];
	for (const [z, [, day, night]] of Object.entries(FILL)) for (const id of [...Object.keys(day), ...Object.keys(night)]) if (!DEF[id]) throw new Error(`round_life: ${z} names ${id}, not a creature`);
	const calm = (read("Data/wildreach_dressing.json").pois || []).filter((p) => p.kind === "camp" || p.kind === "village").map((p) => [p.x / 100, p.y / 100]);
	const LAVA = new Set(["lava", "lava_crust", "acid", "quag", "d_quicksand"].map((k) => SURF[k]).filter((v) => v !== undefined));
	const zoneArea = {}, spots = {};
	for (let gx = -6600; gx < 6600; gx += 15) for (let gy = -6600; gy < 6600; gy += 15) {
		const x = gx + 7.5, y = gy + 7.5, zz = zoneAt(x, y), z = zz && (zz.biome === "meadow" ? (zz.id === "meadow" ? "M" : undefined) : zz.id);
		if (!z || !FILL[z]) continue;
		zoneArea[z] = (zoneArea[z] || 0) + 225;
		(spots[z] ||= []).push([x, y, rand(Math.round(gx / 15), Math.round(gy / 15), 4127)]);
	}
	const all = [...LIFE_FILE.dens.filter((d) => !OURS.has(d[4])), ...dens].map((d) => [d[0], d[1], d[2], d[3]]);
	const grid = new Map(), GC = 100, put = (d) => { const q = Math.floor(d[0] / GC) + "," + Math.floor(d[1] / GC); if (!grid.has(q)) grid.set(q, []); grid.get(q).push(d); };
	all.forEach(put);
	const near = (x, y, r) => { const out = []; for (let i = Math.floor((x - r) / GC); i <= Math.floor((x + r) / GC); i++) for (let j = Math.floor((y - r) / GC); j <= Math.floor((y + r) / GC); j++) for (const d of grid.get(i + "," + j) || []) if (Math.hypot(d[0] - x, d[1] - y) < r) out.push(d); return out; };
	const counts = {};
	let packs = 0;
	// First the welcome: two or three herds that don't hunt in plain sight of each camp and village you can start at, in
	// different directions, WELCOME metres out (12-28: the Graveyard's, the Forest's and the Swamp's starts had nothing
	// within 120 m). The camp's own ground is kept clear only as far as its fire's ring.
	const WELCOME = [42, 100], HERDS = 3, APART = 75;
	const clearBut = (x, y, pad, cx, cy) => clear.every(([kx, ky, kr]) => Math.hypot(kx - cx, ky - cy) < 10 || Math.hypot(x - kx, y - ky) >= Math.min(kr, 45) + pad);
	const met = [];
	for (const [cx, cy] of calm) {
		const zz = zoneAt(cx, cy), home = zz && FILL[zz.id] ? zz.id : undefined;
		const at = [];
		if (home) for (let r = WELCOME[0]; r <= WELCOME[1]; r += 6) for (let a = 0; a < 360; a += 10) {
			const x = cx + r * Math.cos(a * Math.PI / 180), y = cy + r * Math.sin(a * Math.PI / 180);
			const z = zoneIdAt(x, y), h = hAt(x, y);
			if (!z || !FILL[z] || h < lowAt(x, y) || BARE.has(surfAt(x, y)) || slopeAt(x, y) > 24 || Math.abs(h - hAt(cx, cy)) > 22) continue;
			if (landAt(x, y) === "swamp" && [[0, 0], [6, 0], [-6, 0], [0, 6], [0, -6]].some(([dx, dy]) => swampWet(x + dx, y + dy))) continue;
			if ([0, 1, 2, 3, 4, 5, 6, 7].some((q) => { const c = Math.cos(q * Math.PI / 4), s = Math.sin(q * Math.PI / 4); return Math.abs(hAt(x + 9 * c, y + 9 * s) - h) > 5 || LAVA.has(surfAt(x + 14 * c, y + 14 * s)); })) continue;
			if (!clearBut(x, y, 6, cx, cy)) continue;
			// (nearest to 65 m out, shuffled a little)
			at.push([x, y, z, Math.abs(r - 65) / 40 + rand(Math.round(x), Math.round(y), 911)]);
		}
		at.sort((p, q) => p[3] - q[3]);
		const got = near(cx, cy, 110).map((d) => [d[0], d[1], d[2]]);
		for (const [x, y, z] of at) {
			if (got.length >= HERDS) break;
			if (got.some((g) => Math.hypot(g[0] - x, g[1] - y) < APART)) continue;
			const [, day, night] = FILL[z];
			const mild = (tb) => Object.fromEntries(Object.entries(tb).filter(([id]) => !hunts(id)));
			const dayT = mild(day), nightT = Object.keys(mild(night)).length ? mild(night) : dayT;
			if (!Object.keys(dayT).length) break;
			let id = roll(dayT, rand(Math.round(x), Math.round(y), 913));
			for (let q = 1; q < 6 && got.some((g) => g[2] === id); q++) id = roll(dayT, rand(Math.round(x), Math.round(y), 913 + 50 * q));
			const d = [Math.round(x), Math.round(y), id, roll(nightT, rand(Math.round(x), Math.round(y), 917)), z, 1];
			got.push([d[0], d[1], d[2]]); dens.push(d); put(d); packs++;
		}
		met.push(got.length);
	}
	console.log("herds within 110 m of each camp: " + met.join(" "));
	for (const [z, [k, day, night]] of Object.entries(FILL)) {
		const avg = (t) => { const e = Object.entries(t), w = e.reduce((a, [, v]) => a + v, 0); return e.reduce((a, [id, v]) => a + v * mean(id), 0) / w; };
		const want = Math.round(PER_KM2 * k * (zoneArea[z] || 0) / 1e6 / avg(day)) - all.filter((d) => zoneIdAt(d[0], d[1]) === z).length;
		let n = 0;
		for (const [x, y] of (spots[z] || []).sort((a, b) => a[2] - b[2])) {
			if (n >= want) break;
			const h = hAt(x, y);
			if (h < lowAt(x, y) || BARE.has(surfAt(x, y)) || slopeAt(x, y) > 24) continue;
			if (landAt(x, y) === "swamp" && [[0, 0], [12, 0], [-12, 0], [0, 12], [0, -12]].some(([dx, dy]) => swampWet(x + dx, y + dy))) continue;
			if (!isClear(x, y, 12)) continue;
			if ([0, 1, 2, 3, 4, 5, 6, 7].some((q) => { const c = Math.cos(q * Math.PI / 4), t = Math.sin(q * Math.PI / 4); return Math.abs(hAt(x + 12 * c, y + 12 * t) - h) > 6 || Math.abs(hAt(x + 28 * c, y + 28 * t) - h) > 12 || LAVA.has(surfAt(x + 14 * c, y + 14 * t)) || LAVA.has(surfAt(x + 30 * c, y + 30 * t)); })) continue;
			if (near(x, y, PACK_GAP).length) continue;
			const quiet = calm.some(([cx, cy]) => Math.hypot(cx - x, cy - y) < CALM);
			const by = near(x, y, 150);
			const pick = (table, col, salt) => {
				let t = quiet ? Object.fromEntries(Object.entries(table).filter(([id]) => !hunts(id))) : table;
				if (!Object.keys(t).length) t = quiet ? Object.fromEntries(Object.entries(day).filter(([id]) => !hunts(id))) : table;
				if (!Object.keys(t).length) return "";
				let id = roll(t, rand(Math.round(x), Math.round(y), salt));
				for (let q = 1; q < 4 && by.some((d) => d[col] === id); q++) id = roll(t, rand(Math.round(x), Math.round(y), salt + 100 * q));
				return id;
			};
			const d = [Math.round(x), Math.round(y), pick(day, 2, 61), pick(night, 3, 67), z, 1];
			if (!d[2] && !d[3]) continue;
			dens.push(d); put(d); n++; packs++;
		}
		counts[z] = `${n}/${want}`;
	}
	console.log(`packs between the dens: ${packs}: ${Object.entries(counts).map(([z, c]) => z + " " + c).join(", ")}`);
	const beside = calm.map(([cx, cy]) => { const nb = near(cx, cy, 200).concat(dens.filter(() => false)); return nb.reduce((a, d) => a + (d[2] ? mean(d[2]) : 0), 0); });
	console.log(`animals by day within 200 m of each camp: ${beside.map((v) => Math.round(v)).join(" ")}`);
}
LIFE_FILE.dens = [...LIFE_FILE.dens.filter((d) => !OURS.has(d[4])), ...dens];
LIFE_FILE._comment = "Generated by Tools/terrain/fire_frost_dressing.mjs (the Volcanic's and the Frozen tundra's dens, roaming loops, bosses, nodes) and Tools/terrain/round_life.mjs (the Ancient forest's, the Swamp's, the Storm peaks' and the Graveyard's dens): the creature dens on the round island (map metres; each den a day pack and a night pack, kinds from spawn_regions.json given out by sub-zone) and the roaming minis' loops moved onto their lands. Read by WRRoundIsland (server). The Desert, the Ocean and the Corrupted wasteland bring out their own creatures (their land files).";
LIFE_FILE.noWalk = ["bed", "lake_bed", "lava", "lava_crust", "acid", "crevasse", "ice", "quag", "wall_rock", "d_brine", "d_quicksand", "d_slot", "g_bed", "g_cliff", "o_pool", "o_shallows"].map((k) => SURF[k]).filter((v) => v !== undefined);
fs.writeFileSync(path.join(root, "Data/wildreach_life.json"), JSON.stringify(LIFE_FILE));
console.log(`life: ${dens.length} dens for the brought lands (${perKm2.toFixed(2)}/km2): ${Object.entries(denCount).map(([z, c]) => z + " " + c).join(", ")} | skipped ${JSON.stringify(why)}`);

// ---- the invasions over the ring's borders ---------------------------------------------------------------------------
{
	const WORLD = read("Data/world.json"), WW = read("Data/wildreach_world.json");
	// Each land's party, as its Old Island pair sends it (the Wasteland's toward the Crystal caves).
	const party = {};
	for (const p of WORLD.invasions.pairs) if (!party[p.from]) party[p.from] = p;
	const ESSENCE = { volcanic: "ember_essence", tundra: "frost_essence", storm_peaks: "storm_essence", swamp: "blood_essence", forest: "verdant_essence", graveyard: "grave_essence", wasteland: "void_essence", desert: "radiant_essence", ocean: "tide_essence" };
	const NAME = Object.fromEntries(LAYOUT.lands.map((L) => [L.id, L.name]));
	const COMPASS = ["north", "north-east", "east", "south-east", "south", "south-west", "west", "north-west"];
	const compass = ([x, y]) => COMPASS[Math.round((((Math.atan2(x, -y) * 180 / Math.PI) + 360) % 360) / 45) % 8];
	// A mouth: ~150 m into the land from the crossing, on the gentlest dry ground there (a road will do), leaning toward
	// the land's middle (its world row's centre).
	const ROADS = new Set(["road", "snow_road", "main_road", "trail", "cobble", "plaza", "o_road", "g_pave", "d_plaza"].map((k) => SURF[k]));
	const mouth = (c, land) => {
		const m = WW.biomes?.[land]?.centre, L = m ? Math.hypot(m[0] - c[0], m[1] - c[1]) || 1 : 1;
		const toward = m ? [(m[0] - c[0]) / L, (m[1] - c[1]) / L] : [0, 0];
		let best = null;
		for (let a = 0; a < 360; a += 10) for (const r of [120, 150, 180, 210]) {
			const x = c[0] + r * Math.cos(a * Math.PI / 180), y = c[1] + r * Math.sin(a * Math.PI / 180), s = surfAt(x, y);
			if (landAt(x, y) !== land || hAt(x, y) < 3 || (BARE.has(s) && !ROADS.has(s))) continue;
			if (land === "swamp" && swampWet(x, y)) continue;
			const inward = ((x - c[0]) * toward[0] + (y - c[1]) * toward[1]) / r;   // 1 straight in, -1 back out
			const score = slopeAt(x, y) + 0.04 * Math.abs(r - 150) - 6 * inward;
			if (!best || score < best[2]) best = [Math.round(x), Math.round(y), score];
		}
		return best;
	};
	// The worst slope walking straight between two points (the sea counts as a wall).
	const worst = (a, b) => { let w = 0; const L = Math.hypot(b[0] - a[0], b[1] - a[1]); for (let t = 0; t <= L; t += 8) { const x = a[0] + (b[0] - a[0]) * t / L, y = a[1] + (b[1] - a[1]) * t / L; w = Math.max(w, slopeAt(x, y)); if (hAt(x, y) < 1) w = 90; } return w; };
	// The borders as the ground has them (the zone grid: the layout's lines are from before the borders wandered), every
	// ~40 m, inland of the coast and outside the meadow; a crossing on a road is better (the invaders walk it).
	const border = {};
	for (let j = 0; j + 1 < G.rows.length; j += 2) for (let i = 0; i + 1 < G.rows[j].length; i += 2) {
		const x = G.x0 + (i + 0.5) * G.cell, y = G.y0 + (j + 0.5) * G.cell, a = landAt(x, y);
		if (!a) continue;
		for (const [dx, dy] of [[G.cell * 2, 0], [0, G.cell * 2]]) {
			const b = landAt(x + dx, y + dy);
			if (!b || b === a || !ESSENCE[a] || !ESSENCE[b]) continue;
			const k = [a, b].sort().join("|"), r = Math.hypot(x, y);
			if (r < 1800 || r > 3800) continue;
			(border[k] ||= []).push([x + dx / 2, y + dy / 2]);
		}
	}
	const roadPts = [];
	for (const r of LAYOUT.roads) for (const p of r.points) roadPts.push(p);
	for (const L of LAYOUT.lands) for (const p of L.road || []) roadPts.push(p);
	const nearRoad = (c) => roadPts.some((p) => Math.hypot(p[0] - c[0], p[1] - c[1]) < 60);
	const pairs = [], crossings = [];
	for (const [k, pts] of Object.entries(border).sort()) {
		const [A, Bl] = k.split("|");
		if (pts.length < 20) continue;   // a corner touch, not a border
		let best = null;
		for (let q = 0; q < pts.length; q += 3) {
			const c = pts[q], ma = mouth(c, A), mb = mouth(c, Bl);
			if (!ma || !mb) continue;
			const w = worst(ma, mb), road = nearRoad(c), score = w + 0.004 * Math.abs(Math.hypot(...c) - 2600) - (road ? 8 : 0);
			if (!best || score < best.score) best = { c, ma, mb, w, score, road };
		}
		if (!best) { console.log(`invasions: no crossing between ${A} and ${Bl}`); continue; }
		const name = best.road ? `${compass(best.c)} road` : `${compass(best.c)} marches`;
		crossings.push(`${A}|${Bl} ${name} at ${best.c.map(Math.round)} (worst ${best.w.toFixed(0)} deg)`);
		for (const [from, to, mf, mt] of [[A, Bl, best.ma, best.mb], [Bl, A, best.mb, best.ma]]) {
			const P = party[from];
			if (!P) { console.log(`invasions: no party for ${from}`); continue; }
			const row = { from, to, leader: P.leader, mouths: { [from]: mf.slice(0, 2), [to]: mt.slice(0, 2) }, passName: name, day: P.day, night: P.night, pays: { [ESSENCE[from]]: 3, [ESSENCE[to]]: 3 } };
			if (P.bringsWeather) row.bringsWeather = P.bringsWeather;
			if (P.puddles) row.puddles = P.puddles;
			row._why = `The round island (12-01): ${NAME[from] || from} into ${NAME[to] || to} over their border; the party as its Old Island pair's (Data/world.json).`;
			pairs.push(row);
		}
	}
	WW.invasions = {
		_comment: "Generated by Tools/terrain/round_life.mjs: this map's invasion pairs (they stand in for Data/world.json's, whose lands aren't neighbours here): one each way over every border on the ring, the attacking land's own party, mouths in map metres either side of the crossing. perWeekScale: the per-pair rate (world.json invasions.perWeek) times this, so the ring's 18 pairs come as often in all as the Old Island's 12.",
		perWeekScale: +(12 / Math.max(1, pairs.length)).toFixed(3),
		pairs,
	};
	fs.writeFileSync(path.join(root, "Data/wildreach_world.json"), JSON.stringify(WW, null, 1));
	console.log(`invasions: ${pairs.length} pairs over ${crossings.length} borders:\n  ${crossings.join("\n  ")}`);
}

// ---- the war halls' gates (WRWarHall: the hall is in its own space, only its gate stands on the island) ---------------
// The Fire and Frost hall (thaw_hall): its gate is a door into the hill, so it stands at the foot of the bank that rings
// Hearthmoot's hill (about 6 m high, 360-400 m out), its back into the bank and its door looking out over the meadow,
// a few degrees round from the south-west road (the one toward the Volcanic) so it is in view from the road; level
// ground in front for its steps and run-back stone (the bank is about 11 degrees: 2+ m up within 7 m behind it, the
// gate's own heaped rock making the hillside); clear of the city's buildings, plants and fires and of the island's
// dressing.
{
	const HM = read("Data/hearthmoot.json"), DR = read("Data/wildreach_dressing.json"), WW = read("Data/wildreach_world.json");
	const things = [];
	for (const b of HM.blocks || []) things.push([b[2] / 100, b[3] / 100]);
	for (const q of HM.solids || []) things.push([q[0] / 100, q[1] / 100]);
	for (const q of HM.plants || []) things.push([q[2] / 100, q[3] / 100]);
	for (const q of HM.fires || []) things.push([q[1] / 100, q[2] / 100]);
	const dressed = [];
	for (const arr of Object.values(DR.instances || {})) for (let q = 0; q + 4 < arr.length; q += 5) dressed.push([arr[q] / 100, arr[q + 1] / 100]);
	const near = (list, x, y, r) => list.some(([a, b]) => Math.abs(a - x) < r && Math.abs(b - y) < r && Math.hypot(a - x, b - y) < r);
	const road = trunks.find((t) => (t.lands || []).includes("volcanic"));
	let best = null;
	for (const off of [6, -6, 7, -7, 5, -5, 8, -8, 9, -9, 10, -10]) {
		const deg = road.bearing + off, top = hAt(...pt(deg, 345));
		// the bank's foot: the first point out from the hilltop 5 m under it
		let r = 345;
		while (r < 440 && hAt(...pt(deg, r)) > top - 5) r += 1;
		if (r >= 440) continue;
		const [x, y] = pt(deg, r + 1.5), g = hAt(x, y);
		const behind = hAt(...pt(deg, r - 7)) - g, front = Math.abs(hAt(...pt(deg, r + 14)) - g);
		const roadD = Math.min(...road.points.map((p) => Math.hypot(p[0] - x, p[1] - y)));
		if (behind < 2 || front > 2.5 || roadD < 25 || near(things, x, y, 18) || near(dressed, x, y, 9)) continue;
		best = { off, r, x, y, behind, front, roadD, yaw: Math.atan2(y, x) * 180 / Math.PI };
		break;
	}
	if (!best) throw new Error("round_life: no place for the Fire and Frost war hall's gate under Hearthmoot's hill");
	WW.warHalls = {
		_comment: "Generated by Tools/terrain/round_life.mjs: where each war hall's gate stands on this map (WRWarHall::Start; the Old Island's stood by a pass between the hall's two lands, raids.json halls[].pass). at: map metres, the gate's foot; yaw: degrees, the way its door looks.",
		thaw_hall: { at: [Math.round(best.x * 10) / 10, Math.round(best.y * 10) / 10], yaw: Math.round(best.yaw), why: "Raven 12-02: at Hearthmoot. A door into the bank under the city's hill, by the south-west road." },
	};
	fs.writeFileSync(path.join(root, "Data/wildreach_world.json"), JSON.stringify(WW, null, 1));
	console.log(`war hall thaw_hall: gate at ${best.x.toFixed(1)},${best.y.toFixed(1)} yaw ${best.yaw.toFixed(0)} (${best.off} deg off the road, ${best.r} m out, bank ${best.behind.toFixed(1)} m behind, front ${best.front.toFixed(1)} m, ${best.roadD.toFixed(0)} m from the road)`);
}
