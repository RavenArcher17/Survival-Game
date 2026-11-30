// The Ocean & reefs' own data moved onto the round island (slice 10): Data/ocean.json -> Data/wildreach_ocean.json (the
// same schema, FWROceanData reads either, the map picking its own), every position through Tools/terrain/ocean_map.mjs,
// as grave_waste_content.mjs does:
//   - a point moves with the map, its yaw turned as the map turns there (the Ocean is mirrored: a yaw a turns to
//     turn - a), its height kept at the same height over the ground (the old land's ground there, as ocean_map.mjs stands
//     it in the wedge -> the round island's where it lands; Data/lands/island_ground.bin, so this runs after
//     round_ground.mjs);
//   - what is set by the sea's level keeps its height: the caves' floors and roofs, the Drowned Hall's rooms, the air
//     pockets, the gathering in the Hall and the caves, the Pound's flat;
//   - what is laid out about a middle in the world's axes turns with the map there (mirrored): the caves' rooms, mouths
//     and islands, the Hall's rooms, Old Barnacle's spares and rocks, the Pound's stairs, mirrors and sluices (their
//     bearings); each carries its turn ("turn", degrees) for the builders;
//   - the rips carry their seaward way ("dir", degrees: +X on the Old Island), the King Tide its bore's line ("bore": the
//     old line x 3000 m moved, the bore runs from it toward the shore) and the tide its region ("tide": the old tide box's
//     outline moved);
//   - the tsunami stones stand on the 6 m line of the new ground;
//   - the camps are the round island's; the zone grid is the round island's Ocean letters over its wedge and its sea;
//   - the map's world file (Data/wildreach_world.json) gains the Ocean's shrines, Hae-won and its biome row.
//   node Tools/terrain/ocean_content.mjs   (after round_ground.mjs)
import fs from "fs";
import path from "path";
import zlib from "zlib";
import { fileURLToPath } from "url";
import * as RI from "./round_island.mjs";
import * as OCM from "./ocean_map.mjs";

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
const ZG = LAND.zoneGrid, zoneLetter = (x, y) => { const r = ZG.rows[Math.floor((y - ZG.y0) / ZG.cell)]; return r ? r[Math.floor((x - ZG.x0) / ZG.cell)] || "" : ""; };
// The round island's Ocean letters (round_ground.mjs SUBLETTER O1..O7) as the old land's own (s the Strand, h the Shelf,
// t the Terraces, k the Kelp, r the Reef, p the Spine); O6 the Saltgate Vale is new: "v".
const OWN = { "1": "s", "2": "h", "3": "t", "4": "k", "5": "r", "6": "v", "7": "p" };

// ---- moving the data -------------------------------------------------------------------------------------------------
const D = OCM.OLD_OCEAN, BBOX = [-650, -8000, 4450, -5600];
const inBox = (x, y) => x >= BBOX[0] && x <= BBOX[2] && y >= BBOX[1] && y <= BBOX[3];
const isPt = (a) => Array.isArray(a) && a.length >= 2 && a.length <= 5 && a.every((v) => typeof v === "number") && inBox(a[0], a[1]);
// (over the old land's own ground: the Spine's is scaled in the wedge (oceanOldHeight), and its rocks stood 100 m over it)
const lift = (x, y, z) => z - OCM.oceanRaw(x, y);
const xy = (x, y) => OCM.toRound([x, y]).map(r1);
const yaw = (x, y, a) => Math.round(OCM.yawToRound([x, y], a));
const mvPt = (a) => {
	const [X, Y] = OCM.toRound([a[0], a[1]]), out = [r1(X), r1(Y)];
	if (a.length >= 3) out.push(r2(hAt(X, Y) + lift(a[0], a[1], a[2])));
	for (let q = 3; q < a.length; q++) out.push(a[q]);
	return out;
};
const mvObj = (o, keepZ = false) => {
	const out = { ...o }, [X, Y] = OCM.toRound([o.x, o.y]);
	out.x = r1(X); out.y = r1(Y);
	if (typeof o.z === "number" && !keepZ) out.z = r2(hAt(X, Y) + lift(o.x, o.y, o.z));
	if (typeof o.yaw === "number") out.yaw = yaw(o.x, o.y, o.yaw);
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
/** The map's turn at an old point (degrees), and an old world-axis offset there mirrored and turned. */
const turnAt = (at) => OCM.turnAt(at);
const rigid = (at) => { const R = OCM.rigidAt(at); return (dx, dy) => R.offset(dx, dy).map(r1); };
/** An old point [x, y(, z...)] that belongs to something laid out about `at` (the Hall, a cave) moved whole with it:
 *  turned about its middle as the map turns there, not stretched point by point (the Bell Tower came out 32 m from its
 *  chamber, the Bell Chamber's air pocket 37 m from its room); heights kept. */
const rigidPt = (at) => { const R = OCM.rigidAt(at); return (p) => { const [X, Y] = R.place(p[0] - at[0], p[1] - at[1]); return [r1(X), r1(Y), ...p.slice(2)]; }; };
const HALL_PT = rigidPt(D.hall.at), CAVE_PT = Object.fromEntries(D.caves.map((c) => [c.id, rigidPt([c.x, c.y])]));
/** An old object with x/y moved whole by such a mover, its height kept (keepZ) or over the new ground as mvObj sets it. */
const mvWith = (o, mv, keepZ) => { const out = mvObj(o, keepZ), [X, Y] = mv([o.x, o.y]); out.x = X; out.y = Y; if (typeof o.z === "number" && !keepZ) out.z = r2(hAt(X, Y) + lift(o.x, o.y, o.z)); return out; };
/** An old yaw (degrees, game: 0 east, 90 south, at an old point) as the map turns it there; an old compass bearing
 *  (0 north, 90 east: the Pound's stairs, mirrors and sluices, the caves' mouths) is a yaw 90 less. */
const compass = (at, c) => bearing(at, c - 90);
const bearing = (at, a) => Math.round(((OCM.MIRROR ? turnAt(at) - a : turnAt(at) + a) % 360 + 360) % 360);

// (where round_ground.mjs laid the caves: Saved/RoundIsland/ocean_caves.json)
const OCF = (() => { try { return read("Saved/RoundIsland/ocean_caves.json"); } catch { return {}; } })(), CAVE_DZ = {};
const out = {};
const SPECIAL = ["frame", "caves", "hall", "airPockets", "arenas", "rips", "tsunami", "sites", "decor", "resources", "landmarks"];
// (cleanup 11-29: the old file's keys the game never reads are left out: its map scale, sea depth notes, zone names, the
// Sluiceway's line, the old routes and the portal slots)
const UNREAD = new Set(["yMap", "sea", "zones", "sluiceway", "routes", "portalSlots"]);
for (const [k, v] of Object.entries(D)) if (!SPECIAL.includes(k) && !UNREAD.has(k)) out[k] = walk(v);

// the places on the ground (the sea's on the sea floor) and the landmarks
out.landmarks = D.landmarks.map((l) => (l.id === "bell_tower" ? mvWith(l, HALL_PT) : mvObj(l)));
// (the bell window's secret is in the Bell Tower)
if (Array.isArray(out.secrets)) out.secrets = out.secrets.map((q, i) => (D.secrets[i].kind === "bell_window" ? { ...q, at: HALL_PT(D.secrets[i].at) } : q));
// (on land on the new ground itself: where the old land's edge was filled (the straits) the old ground under a site isn't
// its ground, the Mangrove Mouth stood 12 m under it)
out.sites = D.sites.map((s) => { const o = mvObj(s); if (!s.sea) o.z = r2(hAt(o.x, o.y)); return o; });
// (the Sluiceway Bridge stood 30 m off its channel on the Old Island too, spanning dry ground beside it: on the channel's
// line here, at its nearest point, spanning it)
{
	const b = out.sites.find((q) => q.id === "sluiceway_bridge"), L = D.sluiceway ? walk(D.sluiceway) : null;
	if (b && L && L.length > 1) {
		let best = null;
		for (let i = 1; i < L.length; i++) {
			const [ax, ay] = L[i - 1], [bx, by] = L[i], l2 = (bx - ax) ** 2 + (by - ay) ** 2 || 1e-6, t = Math.max(0, Math.min(1, ((b.x - ax) * (bx - ax) + (b.y - ay) * (by - ay)) / l2));
			const px = ax + t * (bx - ax), py = ay + t * (by - ay), d = Math.hypot(b.x - px, b.y - py);
			if (!best || d < best.d) best = { d, px, py, yaw: Math.atan2(by - ay, bx - ax) / RAD };
		}
		Object.assign(b, { x: r1(best.px), y: r1(best.py), z: r2(hAt(best.px, best.py)), yaw: Math.round(best.yaw) });
	}
}
// (look round 3) the Gullery is a sea cliff's colony: on the shore round_ground.mjs raised a headland behind it
// (Saved/RoundIsland/ocean_places.json), its front foot at the tide line, facing the sea.
{
	const g = out.sites.find((q) => q.id === "gullery"), P = (() => { try { return read("Saved/RoundIsland/ocean_places.json"); } catch { return {}; } })().gullery;
	if (g && P) Object.assign(g, { x: P.x, y: P.y, z: P.z, yaw: P.yaw });
	else console.log("gullery: no headland laid (Saved/RoundIsland/ocean_places.json): left where it maps");
}
// the camps: the round island's, nearest first, each facing the sea
{
	const C = RI.byId.ocean.camps.map((c) => { const p = Array.isArray(c) ? c : c.at; return { x: r1(p[0]), y: r1(p[1]), z: r2(hAt(p[0], p[1])), yaw: Math.round(Math.atan2(p[1], p[0]) / RAD), used: false }; });
	for (const s of out.sites.filter((q) => q.camp || q.kind === "camp")) {
		let best = null;
		for (const c of C) if (!c.used && (!best || Math.hypot(c.x - s.x, c.y - s.y) < Math.hypot(best.x - s.x, best.y - s.y))) best = c;
		if (!best) continue;
		best.used = true;
		Object.assign(s, { x: best.x, y: best.y, z: best.z, yaw: best.yaw });
	}
}
// the decor: [x, y, z, yaw, scale(, variant)] rows, the walls [x1, y1, z1, x2, y2, z2]
out.decor = Object.fromEntries(Object.entries(D.decor).map(([k, rows]) => [k, rows.map((r) => {
	if (k === "wall") { const a = mvPt([r[0], r[1], r[2]]), b = mvPt([r[3], r[4], r[5]]); return [...a, ...b]; }
	const [X, Y] = OCM.toRound([r[0], r[1]]);
	return [r1(X), r1(Y), r2(hAt(X, Y) + lift(r[0], r[1], r[2])), yaw(r[0], r[1], r[3]), ...r.slice(4)];
})]));
// (look round 5) mangroves grow in the tide's mud: 83 of the 104 moved onto dry dunes and terraces up to 8 m over the
// sea, so only those on ground within 0.8 m of the sea's level or under it stay (the Mangrove Mouth's mud flat,
// round_ground.mjs, has them)
if (out.decor.mangrove) out.decor.mangrove = out.decor.mangrove.filter((r) => hAt(r[0], r[1]) < 0.8);
// (cleanup 11-29) the tamarisk scrub is the map's dressing (ocean_dressing.mjs: Saved/RoundIsland/ocean_tamarisk.json):
// 1783 of them built as code meshes (4 stems and 4 sprays each) held 1.8 M vertices, a third of the Ocean's mesh memory,
// and read as lollipops; the dressing's instanced salt scrub draws them
if (out.decor.tamarisk) {
	fs.mkdirSync(path.join(root, "Saved/RoundIsland"), { recursive: true });
	fs.writeFileSync(path.join(root, "Saved/RoundIsland/ocean_tamarisk.json"), JSON.stringify(out.decor.tamarisk));
	delete out.decor.tamarisk;
}
// (look round 5) a terrace wall stands along a bench, level: the ones that came out running down a slope (more than 1 in
// 8) or into the water (an end under 2 m) stepped down it in white blocks like dominoes, one across the Gate Inlet's bank
if (out.decor.wall) out.decor.wall = out.decor.wall.filter((r) => Math.min(r[2], r[5]) >= 2 && Math.abs(r[5] - r[2]) / Math.max(1, Math.hypot(r[3] - r[0], r[4] - r[1])) <= 0.125);
// (look round 5) the Shipwright's Slip stood 120 m up the bank from the Gate Inlet, 7 m over the sea: set on the nearest
// shore within 300 m (ground 0.4-2 m up, the water 0.6 m deep 25 m one way (the inlet is shallow) and the land up 1.2 m 25 m the other), its
// slip running down into the water (the site turns itself to the inlet's line)
{
	const s = out.sites.find((q) => q.id === "shipwrights_slip");
	if (s) {
		let best = null;
		for (let r = 0; r <= 300 && !best; r += 4) {
			const n = r ? Math.max(8, Math.round(r / 3)) : 1;
			for (let k = 0; k < n; k++) {
				const a = k / n * 2 * Math.PI, x = s.x + r * Math.cos(a), y = s.y + r * Math.sin(a), z = hAt(x, y);
				if (z < 0.4 || z > 2) continue;
				for (let q = 0; q < 16; q++) {
					const b = q * Math.PI / 8, dx = Math.cos(b), dy = Math.sin(b);
					if (hAt(x + dx * 25, y + dy * 25) < -0.6 && hAt(x - dx * 25, y - dy * 25) > 1.2) { best = { x, y, z, r }; break; }
				}
				if (best) break;
			}
		}
		if (best) Object.assign(s, { x: r1(best.x), y: r1(best.y), z: r2(best.z) });
		console.log(best ? `shipwrights_slip: on the shore ${best.r} m from where it mapped` : "shipwrights_slip: no shore within 300 m: left where it maps");
	}
}
// the gathering: in the Hall and the caves at their own heights, the rest over the ground (the sea floor)
out.resources = D.resources.map((r) => (r.hall ? mvWith(r, HALL_PT, true) : r.cave && CAVE_PT[r.cave] ? mvWith(r, CAVE_PT[r.cave], true) : mvObj(r)));
// the caves: the first room's middle moved, the rooms, the mouth, the sea's way in and the islands turned about it; the
// floor and the roof kept
out.caves = D.caves.map((c) => {
	const at = [c.x, c.y], rot = rigid(at), o = { ...mvObj(c, true), turn: Math.round(turnAt(at)) };
	o.rooms = c.rooms.map(([dx, dy, r]) => [...rot(dx, dy), r]);
	if (c.mouth) { const [mx, my] = rot(c.mouth.dx, c.mouth.dy); o.mouth = { ...c.mouth, dx: mx, dy: my, yaw: compass(at, c.mouth.yaw) }; }
	if (c.sea) { const [sx, sy] = rot(c.sea.dx, c.sea.dy); o.sea = { ...c.sea, dx: sx, dy: sy }; }
	if (c.islands) o.islands = c.islands.map(([dx, dy, r]) => [...rot(dx, dy), r]);
	// (look round 2: each is a land cave now, laid by round_ground.mjs on these rooms (WRLandCaves builds its rock):
	// "landCave" its id there; its mouth the real opening (offset from x/y, its floor z, yaw the way it faces out), and
	// Siren's Hollow's sea way's opening the same)
	const L = OCF[c.id];
	if (L) {
		o.landCave = L.land;
		if (typeof L.floor === "number" && L.floor !== c.floor) { const dz = L.floor - c.floor; o.floor = r2(L.floor); if (typeof o.z === "number") o.z = r2(o.z + dz); CAVE_DZ[c.id] = dz; }
		o.mouth = { ...o.mouth, dx: r1(L.mouth[0] - o.x), dy: r1(L.mouth[1] - o.y), z: r2(L.mouth[2]), yaw: Math.round(Math.atan2(-L.dir[1], -L.dir[0]) / RAD) };
		if (L.sea && o.sea) o.sea = { ...o.sea, dx: r1(L.sea[0] - o.x), dy: r1(L.sea[1] - o.y), z: r2(L.sea[2]) };
	}
	return o;
});
// the Drowned Hall: its middle moved, its rooms turned about it, their heights kept; its ways as points
{
	const at = D.hall.at, rot = rigid(at), [X, Y] = OCM.toRound(at);
	out.hall = { ...walk(D.hall), at: [r1(X), r1(Y)], turn: Math.round(turnAt(at)), rooms: D.hall.rooms.map((r) => { const [dx, dy] = rot(r.dx, r.dy); return { ...r, dx, dy }; }),
		// (the Pearl culvert is left out: the Pearl Cave, its far end, is a land cave 450 m off on the round island)
		ways: D.hall.ways.filter((w) => !(typeof w.from === "string" && OCF[w.from])).map((w) => ({ ...walk(w), ...(Array.isArray(w.from) ? { from: HALL_PT(w.from) } : {}), ...(Array.isArray(w.at) ? { at: HALL_PT(w.at) } : {}) })) };
}
// (in a cave whose level moved, what stands in it moves with it)
out.resources = out.resources.map((r, i) => { const dz = CAVE_DZ[D.resources[i].cave]; return dz && typeof r.z === "number" ? { ...r, z: r2(r.z + dz) } : r; });
// (look round 3) what is gathered in a land cave stands at that cave's own ore spots (round_ground.mjs laid them on its
// floor by its walls; the old rooms' points moved whole could stand in rock or in the air), and two caves get what their
// names promise: rock salt in the Saltkin Mine, oysters in the Pearl Cave (under the sea there, like the Hall's clams)
{
	const EXTRA = { saltkin_mine: [["rock_salt", 3]], pearl_cave: [["oyster", 4]] }, byCave = {};
	out.resources.forEach((r, i) => { const c = D.resources[i]?.cave; if (c && OCF[c]) (byCave[c] ??= []).push(r); });
	for (const [c, list] of Object.entries(EXTRA)) if (OCF[c]) for (const [item, n] of list) for (let k = 0; k < n; k++) {
		const r = { item, x: 0, y: 0, z: 0, cave: c }; (byCave[c] ??= []).push(r); out.resources.push(r);
	}
	for (const [c, list] of Object.entries(byCave)) {
		const ore = LAND.caves.find((q) => q.id === OCF[c].land)?.spots?.ore ?? [];
		if (!ore.length) continue;
		list.forEach((r, k) => {
			const p = ore[k % ore.length], lap = Math.floor(k / ore.length), a = lap * 2.1;
			r.x = r1(p[0] + lap * 1.6 * Math.cos(a)); r.y = r1(p[1] + lap * 1.6 * Math.sin(a)); r.z = r2(p[2] + 0.2);
			if (r.item === "oyster" && r.z < 0) r.under = true;
		});
	}
}
// the air pockets: at their own heights
out.airPockets = D.airPockets.map((a) => (a.hall ? mvWith(a, HALL_PT, true) : a.cave && CAVE_PT[a.cave] ? mvWith(a, CAVE_PT[a.cave], true) : mvObj(a, true)))
	.map((a) => { const dz = CAVE_DZ[a.cave]; return dz ? { ...a, z: r2(a.z + dz), ...(typeof a.top === "number" ? { top: r2(a.top + dz) } : {}) } : a; });
// the arenas: the Pound's middle, its stairs', mirrors' and sluices' bearings turned (its "yaw" the turn), its flat kept;
// Old Barnacle's spares and rocks turned about his middle
{
	const A = D.arenas, T = A.thalassor, at = T.at, [X, Y] = OCM.toRound(at);
	out.arenas = walk(A);
	out.arenas.thalassor = { ...out.arenas.thalassor, at: [r1(X), r1(Y)], flat: T.flat, yaw: Math.round(turnAt(at)),
		stairs: T.stairs.map((a) => compass(at, a)), mirrors: T.mirrors.map((a) => compass(at, a)), sluices: T.sluices.map((a) => compass(at, a)) };
	if (A.old_barnacle) {
		const B = A.old_barnacle, rot = rigid(B.at), [bx, by] = OCM.toRound(B.at);
		out.arenas.old_barnacle = { ...B, at: [r1(bx), r1(by)], spares: (B.spares || []).map((s) => { const [dx, dy] = rot(s.dx, s.dy); return { ...s, dx, dy }; }), rocks: (B.rocks || []).map(([dx, dy]) => rot(dx, dy)) };
	}
}
// the rips: their seaward way (on the Old Island always +X)
out.rips = D.rips.map((r) => ({ ...mvObj(r), dir: bearing([r.x, r.y], r.dir || 0) }));
// the tsunami stones: on the new ground's 6 m line (the last rise to it before the sea), along the line in from the coast
{
	const C = D.tsunami.contour;
	out.tsunami = { ...D.tsunami, stones: D.tsunami.stones.map(([x, y, , a]) => {
		// (search along the old point's line, in from the old coast, for the ground's crossing of the contour nearest it)
		let best = null;
		for (let dx = -300; dx <= 300; dx += 2) {
			const P = OCM.toRound([x + dx, y]), Q = OCM.toRound([x + dx + 2, y]), hp = hAt(...P), hq = hAt(...Q);
			if ((hp - C) * (hq - C) <= 0 && (!best || Math.abs(dx) < Math.abs(best.dx))) best = { dx, P };
		}
		const P = best ? best.P : OCM.toRound([x, y]);
		return [r1(P[0]), r1(P[1]), r2(hAt(...P)), yaw(x, y, a)];
	}) };
}
// the King Tide's bore: the old line x 3000 m (its white line, the roar; the bore runs from it toward the shore)
{
	const line = [];
	for (let y = -7900; y <= -5800; y += 50) line.push(xy(3000, y));
	out.bore = { line, inland: bearing([3000, -6850], 180) };
}
// the tide's region: the old tide box (Data/tuning.json tide.box: x -300..4700, y -7955..-5700) cut to the old frame's
// sea and land as it maps, its outline every 50 m (round the wedge and out over its sea)
{
	const ring = [];
	const X0 = 300, X1 = 4400, Y0 = -7930, Y1 = -5800;
	for (let x = X0; x <= X1; x += 50) ring.push(xy(x, Y0));
	for (let y = Y0; y <= Y1; y += 50) ring.push(xy(X1, y));
	for (let x = X1; x >= X0; x -= 50) ring.push(xy(x, Y1));
	for (let y = Y1; y >= Y0; y -= 50) ring.push(xy(X0, y));
	out.tide = { outline: ring };
}
// the zone grid: the round island's Ocean letters over its wedge and its sea, as the old land's own
{
	const cell = 20, xs = RI.byId.ocean.polygon.map((p) => p[0]), ys = RI.byId.ocean.polygon.map((p) => p[1]);
	const x0 = Math.floor((Math.min(...xs) - 600) / cell) * cell, y0 = Math.floor(Math.min(...ys) / cell) * cell - cell;
	const x1 = Math.max(...xs) + 900, y1 = 6600;
	const w = Math.ceil((x1 - x0) / cell), h = Math.ceil((y1 - y0) / cell), rows = [];
	for (let j = 0; j < h; j++) { let row = ""; for (let i = 0; i < w; i++) row += OWN[zoneLetter(x0 + (i + 0.5) * cell, y0 + (j + 0.5) * cell)] || "~"; rows.push(row); }
	out.zoneGrid = { cell, x0, y0, width: w, height: h, rows };
}
out.mirrored = OCM.MIRROR;
out._comment = `Generated by Tools/terrain/ocean_content.mjs from Data/ocean.json (edit the scripts, not this file): the Ocean & reefs on the round island (L_Wildreach), the same schema, every x/y in the map's metres, z on its ground (the sea's own heights kept: caves, the Hall, air pockets, the Pound's flat); camps the round island's; zoneGrid the old letters over the wedge and its sea (v the Saltgate Vale); turn the map's turn at a thing laid out in world axes; rips' dir their seaward bearing; bore the King Tide's line; tide its region. ${D._comment || ""}`;
fs.writeFileSync(path.join(root, "Data/wildreach_ocean.json"), JSON.stringify(out));
const counts = { sites: out.sites.length, kit: out.kit.length, caves: out.caves.length, resources: out.resources.length, decor: Object.values(out.decor).reduce((a, r) => a + r.length, 0) };
console.log(`ocean: ${Object.entries(counts).map(([k, v]) => `${v} ${k}`).join(", ")}; hall at ${out.hall.at} turn ${out.hall.turn}; pound at ${out.arenas.thalassor.at} yaw ${out.arenas.thalassor.yaw}; zone grid ${out.zoneGrid.width} x ${out.zoneGrid.height}`);

// ---- the map's world file: the Ocean's shrines, Hae-won, its biome -----------------------------------------------------
{
	const WORLD = read("Data/world.json"), W = read("Data/wildreach_world.json");
	const ours = (row) => row && row.biome === "ocean";
	const place = (row) => {
		const { at, yaw: a, floor, land, _why, ...rest } = row, [X, Y] = OCM.toRound(at);
		const o = { ...rest, at: [r1(X), r1(Y)], map: "L_Wildreach", land: "island" };
		if (typeof a === "number") o.yaw = yaw(at[0], at[1], a);
		if (typeof floor === "number") o.floor = r2(hAt(X, Y) + lift(at[0], at[1], floor));
		return o;
	};
	W.shrines = W.shrines || { list: [] };
	W.shrines.list = (W.shrines.list || []).filter((r) => !ours(r));
	for (const r of WORLD.shrines.list) if (ours(r) && Array.isArray(r.at)) W.shrines.list.push(place(r));
	const MASTERS = ["haewon"];
	W.masters = (W.masters || []).filter((m) => !MASTERS.includes(m.id));
	// (Hae-won stands in her stilt house over the Mirror Pool: her floor goes with the house's ground, not the pool's bed
	// under her, which put her half a metre into its porch floor)
	const house = D.sites.find((q) => q.id === "haewon_house"), houseNew = out.sites.find((q) => q.id === "haewon_house");
	// (her quests' map marks, world.json quests.haewon "mark" on the Old Island: each the place it marks, moved: the site or
	// landmark of its name, else the nearest within 300 m; one per quest, null where there is none: WRWorld::QuestMark)
	const bare = (t) => String(t || "").toLowerCase().replace(/^the /, "").replace(/[^a-z]/g, "");
	const markOf = (mk, label) => {
		if (!Array.isArray(mk)) return null;
		const named = label && [...out.sites, ...out.landmarks].find((q) => bare(q.name) === bare(label));
		if (named) return [r1(named.x), r1(named.y), r2(named.z ?? hAt(named.x, named.y))];
		let best = null;
		for (const q of [...D.sites, ...D.landmarks]) { const d = Math.hypot(q.x - mk[0], q.y - mk[1]); if (d < 300 && (!best || d < best.d)) best = { d, id: q.id }; }
		const n = best && [...out.sites, ...out.landmarks].find((q) => q.id === best.id);
		if (n) return [r1(n.x), r1(n.y), r2(n.z ?? hAt(n.x, n.y))];
		const [X, Y] = OCM.toRound([mk[0], mk[1]]);
		return [r1(X), r1(Y), r2(hAt(X, Y))];
	};
	const marks = (id) => (WORLD.quests && WORLD.quests[id] || []).map((q) => markOf(q.mark, q.markName));
	for (const m of WORLD.masters) if (MASTERS.includes(m.id)) { const p = place(m); if (house && houseNew && typeof m.floor === "number") p.floor = r2(houseNew.z + (m.floor - house.z)); W.masters.push({ id: m.id, map: "L_Wildreach", at: p.at, yaw: p.yaw, land: "island", ...(p.floor !== undefined ? { floor: p.floor } : {}), marks: marks(m.id) }); }
	W.biomes = W.biomes || {};
	const row = WORLD.biomes.ocean, c = OCM.toRound(row.centre);
	W.biomes.ocean = { ...row, centre: [r1(c[0]), r1(c[1])], ...(row.land ? { land: "island" } : {}) };
	fs.writeFileSync(path.join(root, "Data/wildreach_world.json"), JSON.stringify(W, null, 1));
	console.log(`world file: ${W.shrines.list.filter(ours).length} ocean shrines, master haewon, centre ${W.biomes.ocean.centre}`);
}
