// The Storm peaks' and the Desert's own data files moved onto the round island (slices 6 and 7): Data/storm_peaks.json
// (Tools/terrain/storm_peaks.mjs's, imported) -> Data/wildreach_storm_peaks.json and Data/desert.json ->
// Data/wildreach_desert.json, the same schemas (FWRStormData, FWRDesertData read either, the map picking its own), every
// position through Tools/terrain/storm_desert.mjs, as forest_swamp_content.mjs does for the forest and the Swamp:
//   - a point (an object's x, y or an array [x, y, (z, ...)] inside the old land's frame) moves with the map, its yaw
//     turned as the map turns there, its height kept at the same height over the ground (the old land's ground there ->
//     the round island's where it lands; Data/lands/island_ground.bin, so this runs after round_ground.mjs);
//   - the Desert's dressing (its decor rows [x, y, z, yaw, scale]) keeps its density where the map stretches the old land;
//     the Hourhold's rooms and the caves' rooms move whole about their middles (turned, not stretched); the Mother Dune
//     keeps its height and turns its arms; Ahrumet's gnomon keeps its meridian on the world's north-south line (the sun's);
//   - the zone grids are made again from the round island's own zones (the old letters), the camps are the round island's;
//   - the map's world file (Data/wildreach_world.json) gains both lands' shrines, their path masters (Vesna at
//     Strikerock's split, Amastan at the Broken Sun Gate) and their biome rows.
//   node Tools/terrain/storm_desert_content.mjs   (after round_ground.mjs and forest_swamp_content.mjs)
import fs from "fs";
import path from "path";
import zlib from "zlib";
import { fileURLToPath } from "url";
import * as RI from "./round_island.mjs";
import * as SD from "./storm_desert.mjs";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
const read = (p) => JSON.parse(fs.readFileSync(path.join(root, p), "utf8"));
const RAD = Math.PI / 180;
const r1 = (v) => Math.round(v * 10) / 10, r2 = (v) => Math.round(v * 100) / 100;

// ---- the round island's ground and zones ---------------------------------------------------------------------------
const LAND = read("Data/lands/island.json"), HF = LAND.heightfield, N = HF.samples;
const BIN = zlib.inflateSync(fs.readFileSync(path.join(root, "Data/lands", HF.file)));
const hAt = (x, y) => {
	const fx = Math.max(0, Math.min(N - 1.001, (x - HF.x0) / HF.step)), fy = Math.max(0, Math.min(N - 1.001, (y - HF.y0) / HF.step)), i = Math.floor(fx), j = Math.floor(fy), tx = fx - i, ty = fy - j;
	const s = (a, b) => { const k = b * N + a; return ((BIN[k * 2] | (BIN[k * 2 + 1] << 8)) - HF.offset) / HF.unitsPerMetre; };
	return s(i, j) * (1 - tx) * (1 - ty) + s(i + 1, j) * tx * (1 - ty) + s(i, j + 1) * (1 - tx) * ty + s(i + 1, j + 1) * tx * ty;
};
// A run-back stone where a survivor can stand (12-01, the creatures pass: the map carried Galvara's onto a needle's brink,
// 80 m drops within 3 m, and the test walker sent back to it fell to his death; Coilback's stood 15 m from a 33 m drop,
// Mother Maw's in 2.5 m of water): kept where its ground is level underfoot (within 2.5 m 6 m round), no cliff falls
// away within 12 m (no more than 1, 3, 6 m lower at 4, 8, 12 m) and it stands over Dry; else moved to the nearest such
// point within 150 m: on one of the land's own roads first (Routes: the way up to the fight, within 200 m; Galvara's on
// the Eyrie Road at the stair's foot), then at about its own height (within 12 m: the same side of the fight), then any.
const standable = (x, y, dry, onRoad = false) => {
	const g = hAt(x, y);
	if (g < dry) return false;
	for (let a = 0; a < 16; a++) {
		const c = Math.cos(a * Math.PI / 8), sn = Math.sin(a * Math.PI / 8);
		if (Math.abs(hAt(x + 6 * c, y + 6 * sn) - g) > 2.5) return false;
		// (on a road, level underfoot is enough: the road is the way, along a ridge as often as not)
		for (const [r, lower] of onRoad ? [[4, 1]] : [[4, 1], [8, 3], [12, 6]]) if (g - hAt(x + r * c, y + r * sn) > lower) return false;
	}
	return true;
};
const seatRunback = (p, dry = 2, routes = []) => {
	if (!Array.isArray(p) || standable(p[0], p[1], dry)) return p;
	const h0 = hAt(p[0], p[1]);
	const onRoad = routes.flatMap((r) => r.pts || []).map((q) => [q[0], q[1], Math.hypot(q[0] - p[0], q[1] - p[1])]).filter((q) => q[2] <= 200).sort((a, b) => a[2] - b[2]).find((q) => standable(q[0], q[1], dry, true));
	if (onRoad) { console.log(`run-back moved ${Math.round(onRoad[2])} m onto a road at ${r1(onRoad[0])},${r1(onRoad[1])} (${(hAt(onRoad[0], onRoad[1]) - h0).toFixed(1)} m)`); return [r1(onRoad[0]), r1(onRoad[1]), r2(hAt(onRoad[0], onRoad[1]))]; }
	for (const near of [12, Infinity]) for (let r = 4; r <= 150; r += 4) for (let a = 0; a < 360; a += 10) {
		const x = p[0] + r * Math.cos(a * Math.PI / 180), y = p[1] + r * Math.sin(a * Math.PI / 180);
		if (Math.abs(hAt(x, y) - h0) <= near && standable(x, y, dry)) { console.log(`run-back moved ${r} m to ${r1(x)},${r1(y)} (${(hAt(x, y) - h0).toFixed(1)} m)`); return [r1(x), r1(y), r2(hAt(x, y))]; }
	}
	return p;
};
const ZG = LAND.zoneGrid, zoneLetter = (x, y) => { const r = ZG.rows[Math.floor((y - ZG.y0) / ZG.cell)]; return r ? r[Math.floor((x - ZG.x0) / ZG.cell)] || "" : ""; };
// The round island's sub-zone letters (round_ground.mjs SUBLETTER) as the old lands' own: P7 the Crown's Foot as the Cliff
// Paths (grass giving way to scree), the White Pan as the old grid's "p", D6 the Reg as Oasis Reach (o).
const OWN = { storm_peaks: { "!": "1", "#": "2", $: "3", "%": "4", "&": "5", "*": "6", "+": "2" },
	desert: { "=": "s", "?": "e", "@": "o", "^": "p", "<": "c", ">": "w", "|": "o" } };
const camps = (id) => RI.byId[id].camps.map((c, i) => { const p = Array.isArray(c) ? c : c.at; return { id: `camp_${i + 1}`, x: r1(p[0]), y: r1(p[1]), z: r2(hAt(p[0], p[1])), yaw: Math.round(Math.atan2(p[1], p[0]) / RAD) }; });
const frame = () => ({ x0: HF.x0, y0: HF.y0, step: HF.step, samples: HF.samples, unitsPerMetre: HF.unitsPerMetre, map: "L_Wildreach", land: "island" });
// The zone grid again over the land's box on the round island: the old letter of each cell's round island sub-zone; "~"
// where the land isn't.
function zoneGrid(id, cell) {
	const xs = RI.byId[id].polygon.map((p) => p[0]), ys = RI.byId[id].polygon.map((p) => p[1]);
	const x0 = Math.floor(Math.min(...xs) / cell) * cell - cell, y0 = Math.floor(Math.min(...ys) / cell) * cell - cell;
	const w = Math.ceil((Math.max(...xs) - x0) / cell) + 2, h = Math.ceil((Math.max(...ys) - y0) / cell) + 2, rows = [];
	for (let j = 0; j < h; j++) { let row = ""; for (let i = 0; i < w; i++) row += OWN[id][zoneLetter(x0 + (i + 0.5) * cell, y0 + (j + 0.5) * cell)] || "~"; rows.push(row); }
	return { cell, x0, y0, width: w, height: h, rows };
}
const wedgeBox = (id) => { const xs = RI.byId[id].polygon.map((p) => p[0]), ys = RI.byId[id].polygon.map((p) => p[1]); return [Math.floor(Math.min(...xs)), Math.floor(Math.min(...ys)), Math.ceil(Math.max(...xs)), Math.ceil(Math.max(...ys))]; };

// ---- moving one land's data -----------------------------------------------------------------------------------------
// (as forest_swamp_content.mjs moveLand; an array point may carry more after its x, y (z): a decor row's yaw and scale, a
// quicksand's radius, a ledge's side; they're kept, a decor row's yaw turned by its own walk)
function moveLand(id, oldGround, BBOX) {
	const inBox = (x, y) => x >= BBOX[0] && x <= BBOX[2] && y >= BBOX[1] && y <= BBOX[3];
	const isPt = (a) => Array.isArray(a) && a.length >= 2 && a.length <= 5 && a.every((v) => typeof v === "number") && inBox(a[0], a[1]);
	const lift = (x, y, z) => z - oldGround([x, y]);
	const mvPt = (a) => {
		const [X, Y] = SD.toRound(id, [a[0], a[1]]);
		const out = [r1(X), r1(Y)];
		if (a.length >= 3) out.push(r2(hAt(X, Y) + lift(a[0], a[1], a[2])));
		for (let q = 3; q < a.length; q++) out.push(a[q]);
		return out;
	};
	const mvObj = (o) => {
		const out = { ...o }, [X, Y] = SD.toRound(id, [o.x, o.y]);
		out.x = r1(X); out.y = r1(Y);
		if (typeof o.z === "number") out.z = r2(hAt(X, Y) + lift(o.x, o.y, o.z));
		if (typeof o.yaw === "number") out.yaw = Math.round(SD.yawToRound(id, [o.x, o.y], o.yaw));
		// heights of the same thing given as their own fields (a room's entry and roof, a cave's floor, a shrine's floor)
		const dz = typeof o.z === "number" ? out.z - o.z : hAt(X, Y) - oldGround([o.x, o.y]);
		for (const k of ["entry", "roof", "rim", "floor"]) if (typeof o[k] === "number" && Math.abs(o[k]) > 20) out[k] = r2(o[k] + dz);
		for (const [k, v] of Object.entries(o)) if (!["x", "y", "z", "yaw"].includes(k) && typeof v === "object" && v !== null) out[k] = walk(v);
		return out;
	};
	const walk = (v) => {
		if (isPt(v)) return mvPt(v);
		if (Array.isArray(v)) return v.map(walk);
		if (v && typeof v === "object") {
			if (typeof v.x === "number" && typeof v.y === "number" && inBox(v.x, v.y)) return mvObj(v);
			return Object.fromEntries(Object.entries(v).map(([k, w]) => [k, walk(w)]));
		}
		return v;
	};
	return { walk, mvPt, mvObj };
}
/** The map's stretch at an old point: the area of 1 old m² on the round island (m²). */
const stretch = (id, [x, y]) => { const a = SD.toRound(id, [x, y]), b = SD.toRound(id, [x + 4, y]), c = SD.toRound(id, [x, y + 4]); return Math.abs((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])) / 16; };
/** A rigid move about an old middle: its offsets turned by the map's turn there (degrees), not stretched. */
const turnOffset = (deg, dx, dy) => { const c = Math.cos(deg * RAD), s = Math.sin(deg * RAD); return [dx * c - dy * s, dx * s + dy * c]; };
/** A land's camp sites on the round island's camps (nearest first), each facing the sea, its ship or wreck (key) on the
 *  beach below it: out along the camp's line from the island's middle to the water's edge, 10 m back up the sand. */
function campSites(id, sites, key) {
	const C = camps(id).map((c) => ({ ...c, used: false }));
	for (const s of sites.filter((q) => q.kind === "camp")) {
		let best = null;
		for (const c of C) if (!c.used && (!best || Math.hypot(c.x - s.x, c.y - s.y) < Math.hypot(best.x - s.x, best.y - s.y))) best = c;
		if (!best) continue;
		best.used = true;
		const l = Math.hypot(best.x, best.y), ux = best.x / l, uy = best.y / l;
		Object.assign(s, { x: best.x, y: best.y, z: best.z, yaw: Math.round(Math.atan2(uy, ux) / RAD) });
		if (s[key] !== undefined) {
			let d = 0; while (d < 600 && hAt(best.x + ux * d, best.y + uy * d) > 0.6) d += 2;
			d = Math.max(20, d - 10);
			s[key] = [r1(best.x + ux * d), r1(best.y + uy * d)];
		}
	}
}
let seed = 9071;
const rnd = () => { seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0; return seed / 4294967296; };

// ---- the Storm peaks ------------------------------------------------------------------------------------------------------
{
	const D = SD.OLD_STORM;
	const M = moveLand("storm_peaks", SD.stormOldRaw, [-2960, -5990, 1180, -1850]);
	const out = { ...D };
	for (const k of Object.keys(D)) if (!["_comment", "frame", "zones"].includes(k)) out[k] = M.walk(D[k]);
	out.camps = camps("storm_peaks");
	campSites("storm_peaks", out.sites, "wreck");
	// (look round 4: the map widens the gorges, and a rope bridge's ends moved with it came to lie in its walls, up to 58 m
	// under the ground: its ropes ran through the rock as stray lines; the Nine Spans' ends hung 7-13 m up) Each bridge
	// re-seated on its gorge's rims: along its line out from its middle, each end where the ground first comes up to that
	// side's rim (the highest ground round the old end), the deck at its ground; the Nine Spans' (its piers stand in the
	// middle) each end moved out along its line to where the ground meets its deck.
	out.bridges = out.bridges.map((br) => {
		const [ax, ay] = br.from, [bx, by] = br.to, L = Math.hypot(bx - ax, by - ay), ux = (bx - ax) / L, uy = (by - ay) / L;
		const mid = [(ax + bx) / 2, (ay + by) / 2], along = (s) => [mid[0] + ux * s, mid[1] + uy * s], h = (s) => hAt(...along(s));
		const end = (sg) => {
			if (br.id === "nine_spans") {
				const deck = Math.max(br.from[2], br.to[2]) - 4;
				let s = L / 2;
				while (s < L / 2 + 60 && h(sg * s) < deck - 0.3) s += 1;
				const p = along(sg * Math.min(s, L / 2 + 60));
				return [r1(p[0]), r1(p[1]), r2(Math.max(hAt(...p), deck - 0.3) + 0.2)];
			}
			let rim = -1e9;
			for (let s = L * 0.35; s <= L * 0.6; s += 2) rim = Math.max(rim, h(sg * s));
			let s = 4;
			while (s < L * 0.6 && h(sg * s) < rim - 1.2) s += 1;
			const p = along(sg * s);
			return [r1(p[0]), r1(p[1]), r2(hAt(...p) + 0.2)];
		};
		return { ...br, from: end(-1), to: end(1) };
	});
	// (a site with no yaw of its own faced the old land's +X: it faces as the map turns it there, so its scenery keeps its
	// lie on its ground)
	out.sites = out.sites.map((s, i) => (typeof D.sites[i].yaw === "number" || s.kind === "camp" ? s : { ...s, yaw: Math.round(SD.turnAt("storm_peaks", [D.sites[i].x, D.sites[i].y])) }));
	// (a rockfall's face is a compass bearing: turned with the map)
	out.overhangs = out.overhangs.map((o, i) => ({ ...o, face: Math.round(((D.overhangs[i].face + SD.turnAt("storm_peaks", [D.overhangs[i].x, D.overhangs[i].y])) % 360 + 360) % 360) }));
	// (the summit's bowl is as wide as the map makes it there: Kharvox's rim rods and the arena's reach with it, cm)
	{
		const K = D.arenas.kharvox, s = Math.sqrt(stretch("storm_peaks", [K.x, K.y]));
		out.arenas.kharvox = { ...out.arenas.kharvox, radius: Math.round(K.radius * s), rodRadius: Math.round(K.rodRadius * s) };
	}
	for (const v of Object.values(out.arenas || {})) if (v && Array.isArray(v.runback)) v.runback = seatRunback(v.runback, 2, out.routes || []);
	// The map's own numbers for the game (WRStormWorld.cpp reads them on a map file): its heights against the Old Island's
	// (the Spire's), the Hanging Monastery's cells on their ledges where the map carried them ([x, y, yaw] map metres, yaw
	// against the site's own), the Grovekin pillar on the Ring (old: 14 m, 11 m out from the Ring's stone, the
	// hazards.bloom.pillarOffset tuning) and Stormgut's pass, the middle of its music (old -300, -4900).
	{
		const id = "storm_peaks", siteOf = (sid) => out.sites.find((s) => s.id === sid), r3 = (v) => Math.round(v * 1000) / 1000;
		out.heightScale = r3(out.arenas.kharvox.z / D.arenas.kharvox.z);
		const mon = siteOf("hanging_monastery");
		if (mon) mon.cells = [[-830, -3300, 180], [-760, -3290, 185], [-800, -3330, 180], [-700, -3330, 175]].map(([x, y, yaw]) => {
			const [X, Y] = SD.toRound(id, [x, y]);
			return [r1(X), r1(Y), Math.round((((SD.yawToRound(id, [x, y], yaw) - mon.yaw) % 360) + 540) % 360 - 180)];
		});
		const ring = siteOf("ring_terrace"), oldRing = D.sites.find((s) => s.id === "ring_terrace");
		const T = JSON.parse(fs.readFileSync(path.join(root, "Data/tuning.json"), "utf8")), bloom = (T.hazards && T.hazards.bloom) || {};
		if (ring && oldRing) ring.pillar = SD.toRound(id, [oldRing.x + (bloom.pillarOffsetX ?? 1400) / 100, oldRing.y + (bloom.pillarOffsetY ?? 1100) / 100]).map(r1);
		out.stormgut = SD.toRound(id, [-300, -4900]).map(r1);
	}
	out.frame = frame();
	out.zones = zoneGrid("storm_peaks", D.zones.cell);
	out._comment = `Generated by Tools/terrain/storm_desert_content.mjs from Tools/terrain/storm_peaks.mjs's data (edit the scripts, not this file): the Storm peaks on the round island (L_Wildreach), the same schema, every x/y in the map's metres, z on its ground; camps the round island's. ${D._comment}`;
	fs.writeFileSync(path.join(root, "Data/wildreach_storm_peaks.json"), JSON.stringify(out));
	console.log(`storm: ${out.sites.length} sites, ${out.kit.length} kit, ${out.rods.length} rods, ${out.bridges.length} bridges, ${out.routes.length} routes, zones ${out.zones.width}x${out.zones.height}`);
}

// ---- the Desert -----------------------------------------------------------------------------------------------------------
{
	const D = SD.OLD_DESERT, id = "desert";
	const M = moveLand(id, SD.desertOldRaw, [-3200, -8050, -150, -5500]);
	const out = {};
	const skip = ["_comment", "xMap", "yMap", "frame", "pan", "zones", "surfaces", "mother", "belt", "devils", "decor", "caves", "hourhold", "arenas"];
	for (const k of Object.keys(D)) out[k] = skip.includes(k) ? D[k] : M.walk(D[k]);
	delete out.xMap; delete out.yMap;
	const panLift = SD.desertOldHeight([-800, -6900]) - SD.desertOldRaw([-800, -6900]);
	out.pan = r2(D.pan + panLift);
	out.frame = wedgeBox(id);
	// The Mother Dune: its height kept, its arms turned with the map.
	{
		const [x, y, h, arms] = D.mother, [X, Y] = SD.toRound(id, [x, y]), turn = SD.turnAt(id, [x, y]);
		out.mother = [r1(X), r1(Y), h, arms.map((a) => Math.round(a + turn))];
	}
	// The sandstorm belt (D5) on the round island lies along the Forest's border: its old box is the land's frame (the game
	// asks the zones, "w"), and its line (the Haboob Wall's foot, old y -7,478) and its outer edge move with the map.
	{
		const line = (yy) => { const pts = []; for (let x = D.belt.west - 800; x <= D.belt.east; x += 60) pts.push(SD.toRound(id, [x, yy]).map(r1)); return pts; };
		out.belt = { ...D.belt, line: line(D.belt.south), outer: line(-7790), wall: { size: 300 } };
	}
	out.devils = { ...D.devils, poly: M.walk(D.devils.poly), level: r2(D.devils.level + panLift) };
	// The dressing: each row moved and turned; where the map stretches the old land a row gets company (the same kind,
	// within its own spacing), so the Desert keeps its density.
	{
		out.decor = {};
		const counts = {};
		for (const [kind, rows] of Object.entries(D.decor)) {
			const outRows = [];
			for (const row of rows) {
				// (at most 4 for one: where the old coast folds the map stretches a strip of it hundreds of times)
				const [x, y, z, yaw, s] = row, k = Math.min(4, stretch(id, [x, y])), n = Math.floor(k) + (rnd() < k - Math.floor(k) ? 1 : 0);
				const turn = SD.turnAt(id, [x, y]), lift = z - SD.desertOldRaw([x, y]);
				for (let c = 0; c < n; c++) {
					// (a copy: within ~5 m of the old spot in the old land, so it lands among its own)
					const jx = c ? (rnd() - 0.5) * 10 : 0, jy = c ? (rnd() - 0.5) * 10 : 0, [X, Y] = SD.toRound(id, [x + jx, y + jy]);
					outRows.push([r1(X), r1(Y), r2(hAt(X, Y) + lift), Math.round((yaw + turn + (c ? rnd() * 60 - 30 : 0) + 360) % 360), c ? r2(s * (0.85 + 0.3 * rnd())) : s]);
				}
			}
			out.decor[kind] = outRows;
			counts[kind] = `${rows.length}->${outRows.length}`;
		}
		// D6 the Reg (new: the stony plain past the Spine, down to the meadow): its own, per hectare, sparse as a reg is:
		// pebble spreads and boulders on the gravel, saltbush in the swales, an acacia here and there, tufts of grass.
		const REG = { pebbles: [9, 0.9, 1.6], rock: [5, 0.5, 1.2], saltbush: [5, 0.8, 1.3], grass: [6, 0.7, 1.1], acacia: [0.5, 0.7, 1.0] };
		const xs = RI.byId[id].polygon.map((p) => p[0]), ys = RI.byId[id].polygon.map((p) => p[1]), step = 20;
		for (let gx = Math.min(...xs); gx < Math.max(...xs); gx += step) for (let gy = Math.min(...ys); gy < Math.max(...ys); gy += step) {
			if (zoneLetter(gx + step / 2, gy + step / 2) !== "|") continue;
			for (const [kind, [perHa, s0, s1]] of Object.entries(REG)) {
				const want = perHa * step * step / 1e4, n = Math.floor(want) + (rnd() < want - Math.floor(want) ? 1 : 0);
				for (let q = 0; q < n; q++) {
					const x = gx + step * rnd(), y = gy + step * rnd();
					if (zoneLetter(x, y) !== "|" || Math.hypot(x, y) < RI.meadowR(RI.bearingOf(x, y)) + 30) continue;
					out.decor[kind].push([r1(x), r1(y), r2(hAt(x, y)), Math.round(rnd() * 360), r2(s0 + (s1 - s0) * rnd())]);
				}
			}
		}
		for (const k of Object.keys(REG)) counts[k] += `+${out.decor[k].length}`;
		// (look round 7: between its dunes the Erg's flats were bare orange sand from any height, and the Haboob Wall's
		// ground bare but for pebbles) Their low gentle ground (under 10 degrees, lower than the ground 40 m round it): dry
		// tufts in clumps, a gravel lag, a saltbush now and then; on the Wall's ground a few tufts.
		const ERG = { "?": { grass: [5, 0.6, 1.0], pebbles: [2, 0.8, 1.3], saltbush: [0.7, 0.7, 1.1], rock: [0.3, 0.5, 0.9] }, ">": { grass: [2, 0.6, 0.9] } };
		const slope = (x, y) => Math.atan(Math.hypot((hAt(x + 3, y) - hAt(x - 3, y)) / 6, (hAt(x, y + 3) - hAt(x, y - 3)) / 6)) * 180 / Math.PI;
		const low = (x, y) => { const h = hAt(x, y); let m = 0; for (let a = 0; a < 6; a++) m += hAt(x + 40 * Math.cos(a * Math.PI / 3), y + 40 * Math.sin(a * Math.PI / 3)); return h < m / 6 - 0.5; };
		const before = Object.fromEntries(Object.keys(out.decor).map((k) => [k, out.decor[k].length]));
		for (let gx = Math.min(...xs); gx < Math.max(...xs); gx += step) for (let gy = Math.min(...ys); gy < Math.max(...ys); gy += step) {
			const zl = zoneLetter(gx + step / 2, gy + step / 2), plan = ERG[zl];
			if (!plan) continue;
			const clump = 0.5 + 0.5 * RI.fbm((gx + 10) / 90, (gy + 10) / 90, 977, 2);
			for (const [kind, [perHa, s0, s1]] of Object.entries(plan)) {
				const want = perHa * 2 * clump * step * step / 1e4, n = Math.floor(want) + (rnd() < want - Math.floor(want) ? 1 : 0);
				for (let q = 0; q < n; q++) {
					const x = gx + step * rnd(), y = gy + step * rnd();
					if (zoneLetter(x, y) !== zl || hAt(x, y) < 1.5 || slope(x, y) > 10 || (zl === "?" && !low(x, y))) continue;
					out.decor[kind].push([r1(x), r1(y), r2(hAt(x, y)), Math.round(rnd() * 360), r2(s0 + (s1 - s0) * rnd())]);
				}
			}
		}
		console.log("desert erg fill:", Object.keys(out.decor).filter((k) => out.decor[k].length > before[k]).map((k) => k + " +" + (out.decor[k].length - before[k])).join(", "));
		console.log("desert decor:", JSON.stringify(counts));
	}
	// The caves: each moved whole about its mouth (its rooms' offsets and its mouth turned with the map).
	out.caves = D.caves.map((c) => {
		const turn = SD.turnAt(id, [c.x, c.y]), mv = M.mvObj({ ...c, rooms: undefined, mouth: undefined, flooded: undefined });
		const o = { ...mv, rooms: (c.rooms || []).map(([dx, dy, r]) => { const [a, b] = turnOffset(turn, dx, dy); return [r1(a), r1(b), r]; }) };
		// (a flooded run: from one offset to another, both turned)
		if (c.flooded) o.flooded = c.flooded.map((f) => { const [a, b] = turnOffset(turn, f[0], f[1]), [e, g] = turnOffset(turn, f[2], f[3]); return [r1(a), r1(b), r1(e), r1(g), ...f.slice(4)]; });
		if (c.mouth) { const [a, b] = turnOffset(turn, c.mouth.dx || 0, c.mouth.dy || 0); o.mouth = { ...c.mouth, dx: r1(a), dy: r1(b), yaw: Math.round((c.mouth.yaw || 0) + turn) }; }
		if (typeof c.floor === "number") o.floor = r2(c.floor + (mv.z - c.z || 0));
		delete o.rooms_; return o;
	});
	// The Hourhold: its rooms move whole about its middle (turned, a room's width and depth swapped where it turns past 45
	// degrees: the game draws them square to the world), its rooms' floors kept as deep under its surface; its ways' doors
	// on the ground where the map puts them, their far ends in their rooms.
	{
		// (where round_ground.mjs laid it: its ground cut at the ways, its rooms under the ground there)
		const FEAT = (() => { try { return read("Saved/RoundIsland/storm_desert_features.json").hourhold; } catch { return null; } })();
		const H = D.hourhold, [hx, hy] = H.at, [HX, HY] = FEAT ? FEAT.at : SD.toRound(id, [hx, hy]), turn = FEAT ? FEAT.turn : SD.turnAt(id, [hx, hy]);
		const surface = FEAT ? FEAT.surface : hAt(HX, HY) + (H.surface - SD.desertOldRaw([hx, hy])), dz = surface - H.surface, swap = Math.abs(Math.sin(turn * RAD)) > 0.707;
		const inside = (p) => { const [a, b] = turnOffset(turn, p[0] - hx, p[1] - hy); return [r1(HX + a), r1(HY + b), r2(p[2] + dz)]; };
		out.hourhold = { ...H, at: [r1(HX), r1(HY)], surface: r2(surface),
			rooms: H.rooms.map((rm) => { const [a, b] = turnOffset(turn, rm.dx || 0, rm.dy || 0); const o = { ...rm, dx: r1(a), dy: r1(b), z: r2(rm.z + dz) }; if (swap) { o.w = rm.d; o.d = rm.w; }
				if (Array.isArray(rm.well)) { const [wa, wb] = turnOffset(turn, rm.well[0], rm.well[1]); o.well = [r1(wa), r1(wb)]; } return o; }),
			ways: H.ways.map((w) => ({ ...w, from: Array.isArray(w.from) ? M.mvPt(w.from) : w.from, toAt: Array.isArray(w.toAt) ? inside(w.toAt) : w.toAt })) };
		// What lies in its rooms (the tablets, the mirrors' spots, the vaults' caches, the hall's ore: an old point inside a
		// room's box, or a resource marked hall) moves with the city, not with the land over it.
		const inRoom = (x, y, z) => H.rooms.some((rm) => Math.abs(x - (hx + (rm.dx || 0))) <= rm.w / 2 + 2 && Math.abs(y - (hy + (rm.dy || 0))) <= rm.d / 2 + 2 && z <= rm.z + (rm.h || 6) + 1 && z >= rm.z - 3);
		let moved = 0;
		for (const key of ["spots", "caches", "resources"]) out[key] = out[key].map((o, i) => {
			const old = D[key][i];
			if (!old || typeof old.x !== "number" || !(old.hall || inRoom(old.x, old.y, old.z ?? 0))) return o;
			moved++;
			const [X, Y, Z] = inside([old.x, old.y, old.z ?? 0]);
			return { ...o, x: X, y: Y, z: Z, ...(typeof old.yaw === "number" ? { yaw: Math.round(old.yaw + turn) } : {}) };
		});
		console.log(`the Hourhold: ${moved} spots, caches and ores moved with its rooms`);
	}
	// The arenas: moved; Ahrumet's plaza keeps its gnomon's meridian on the world's north-south line (the noon shadow is
	// the sun's), so its throne, meridian and stelae ring stand about the gnomon as they did.
	{
		out.arenas = M.walk(D.arenas);
		// (the Mirage Matriarch's pools are [x, y, radius]: their radius kept, not taken for a height)
		if (D.arenas.mirage_matriarch && D.arenas.mirage_matriarch.pools) out.arenas.mirage_matriarch.pools = D.arenas.mirage_matriarch.pools.map(([x, y, r]) => [...SD.toRound(id, [x, y]).map(r1), r]);
		const A = D.arenas.ahrumet, B = out.arenas.ahrumet;
		if (A && B) {
			const [gx, gy] = A.gnomon, G = SD.toRound(id, [gx, gy]), rel = (p) => [r1(G[0] + p[0] - gx), r1(G[1] + p[1] - gy)];
			B.gnomon = [r1(G[0]), r1(G[1])];
			if (A.throne) B.throne = rel(A.throne);
			if (A.meridian) B.meridian = A.meridian.map(rel);
			if (Array.isArray(A.at)) B.at = [r1(G[0] + A.at[0] - gx), r1(G[1] + A.at[1] - gy), r2(hAt(G[0], G[1]) + (A.at[2] - SD.desertOldRaw([gx, gy])))];
		}
	}
	out.camps = camps(id);
	campSites(id, out.sites, "ship");
	out.zoneGrid = zoneGrid(id, DL_CELL());
	out._comment = `Generated by Tools/terrain/storm_desert_content.mjs from Data/desert.json (edit the scripts, not this file): the Desert on the round island (L_Wildreach), the same schema, every x/y in the map's metres, z on its ground; frame the land's box (its zones say where it is: zoneGrid, the old letters), pan its White Pan's level here, belt.line the Haboob Wall's foot. ${D._comment}`;
	fs.writeFileSync(path.join(root, "Data/wildreach_desert.json"), JSON.stringify(out));
	console.log(`desert: ${out.sites.length} sites, ${out.landmarks.length} landmarks, ${out.kit.length} kit, ${out.caves.length} caves, ${out.hourhold.rooms.length} hourhold rooms, ${out.resources.length} nodes, pan ${out.pan} m`);
}
function DL_CELL() { return read("Data/lands/desert.json").zoneGrid.cell; }

// ---- the map's world file: both lands' shrines, path masters and biome rows ------------------------------------------------
{
	const WORLD = read("Data/world.json"), W = read("Data/wildreach_world.json");
	const ours = (row) => row && (row.biome === "storm_peaks" || row.biome === "desert");
	const place = (row, id) => {
		const { at, yaw, floor, land, _why, ...rest } = row, [X, Y] = SD.toRound(id, at);
		const o = { ...rest, at: [r1(X), r1(Y)], map: "L_Wildreach", land: "island" };
		if (typeof yaw === "number") o.yaw = Math.round(SD.yawToRound(id, at, yaw));
		if (typeof floor === "number") o.floor = r2(hAt(X, Y) + (floor - SD.desertOldRaw(at)));
		return o;
	};
	W.shrines = W.shrines || { list: [] };
	W.shrines.list = (W.shrines.list || []).filter((r) => !ours(r));
	for (const r of WORLD.shrines.list) if (ours(r) && Array.isArray(r.at)) W.shrines.list.push(place(r, r.biome));
	W.masters = (W.masters || []).filter((m) => m.id !== "vesna" && m.id !== "amastan");
	// (their quests' map marks, world.json quests.<id> "mark" on the Old Island, moved with their land: one per quest, null
	// where there is none: WRWorld::QuestMark)
	const marks = (m) => (WORLD.quests && WORLD.quests[m.id] || []).map((q) => {
		if (!Array.isArray(q.mark)) return null;
		const [X, Y] = SD.toRound(m.biome, q.mark);
		return [r1(X), r1(Y), r2(m.biome === "desert" ? hAt(X, Y) + (q.mark[2] - SD.desertOldRaw(q.mark)) : hAt(X, Y))];
	});
	for (const m of WORLD.masters) if (m.id === "vesna" || m.id === "amastan") { const p = place(m, m.biome); W.masters.push({ id: m.id, map: "L_Wildreach", at: p.at, yaw: p.yaw, land: "island", ...(p.floor !== undefined ? { floor: p.floor } : {}), marks: marks(m) }); }
	W.biomes = W.biomes || {};
	for (const id of ["storm_peaks", "desert"]) {
		// (the Desert's centre was its middle camp's: the land's middle, the Pan's west edge)
		const row = WORLD.biomes[id], c = SD.toRound(id, id === "desert" ? [-1500, -6700] : row.centre);
		W.biomes[id] = { ...row, centre: [r1(c[0]), r1(c[1])], ...(row.land ? { land: "island" } : {}) };
	}
	fs.writeFileSync(path.join(root, "Data/wildreach_world.json"), JSON.stringify(W, null, 1));
	console.log(`world file: ${W.shrines.list.filter(ours).length} storm and desert shrines, masters vesna + amastan, centres storm ${W.biomes.storm_peaks.centre} desert ${W.biomes.desert.centre}`);
}
