// The Ancient forest's and the Swamp's own data files moved onto the round island (slices 4 and 5): Data/forest.json ->
// Data/wildreach_forest.json and Data/swamp.json -> Data/wildreach_swamp.json, the same schemas (FWRForestData,
// FWRSwampData read either, the map picking its own), every position through Tools/terrain/forest_swamp.mjs:
//   - a point (an object's x, y or an [x, y(, z)] array inside the old land's frame) moves with the map, its yaw turned
//     as the map turns there, its height kept at the same height over the ground (the old land's ground there -> the round
//     island's ground where it lands; Data/lands/island_ground.bin, so this runs after round_ground.mjs);
//   - a fallen giant keeps its length (turned about its middle); a boardwalk's plank stations are laid again every 2.4 m
//     along its moved line (its rotten and broken planks kept in proportion); the Sunken Coven's rooms (built up in the
//     sky) move whole about its pool;
//   - the zone grid (the old letters per cell, the forest's 16 m, the swamp's 32 m) and the swamp's 8 m water grid are made
//     again from the round island's own zones and ground; the camps are the round island's;
//   - the swamp's falls stand on the Weeping Wall (round_ground.mjs writes where: Saved/RoundIsland/forest_swamp_
//     features.json); things the old swamp had up the Crown's cliff come down onto the ground (its ground is made again
//     without the cliff: a height over it is kept only up to 3 m).
//   - the map's world file (Data/wildreach_world.json, fire_frost_dressing.mjs writes it first) gains both lands' shrines
//     (world.json's rows for this map; their spots come from each file's shrines), their path masters (Rowan, Ruslana:
//     placed from the Grove Circle and the Tithe Mound) and their biome rows (the Bloom's and the Red Tide's centres).
//   node Tools/terrain/forest_swamp_content.mjs   (after round_ground.mjs and fire_frost_dressing.mjs)
import fs from "fs";
import path from "path";
import zlib from "zlib";
import { fileURLToPath } from "url";
import * as RI from "./round_island.mjs";
import * as FS from "./forest_swamp.mjs";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
const read = (p) => JSON.parse(fs.readFileSync(path.join(root, p), "utf8"));
const RAD = Math.PI / 180;
const r1 = (v) => Math.round(v * 10) / 10, r2 = (v) => Math.round(v * 100) / 100;
const lerp = (a, b, t) => a + (b - a) * t, smooth = (a, b, x) => { const t = Math.max(0, Math.min(1, (x - a) / (b - a))); return t * t * (3 - 2 * t); };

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
// A land's own caves laid underground (round_ground.mjs: island.json caves with a "site"): the site stands on its mouth,
// facing out (its scenery dresses the ground there: WRForestSceneryVillages Mouth, WRSwampScenery's karst mouth).
const onCaveMouths = (sites) => { for (const c of LAND.caves || []) { const s = c.site && sites.find((q) => q.id === c.site); if (!s) continue;
	s.x = r1(c.mouth[0]); s.y = r1(c.mouth[1]); s.z = r2(c.mouth[2]); s.yaw = Math.round(Math.atan2(-c.dir[1], -c.dir[0]) / RAD); } };
const OWN = { forest: { o: "1", p: "2", q: "3", r: "4", s: "5", t: "1" }, swamp: { u: "1", v: "2", w: "3", x: "4", z: "5", 0: "4" } };
let FEAT = {};
try { FEAT = read("Saved/RoundIsland/forest_swamp_features.json"); } catch { /* none yet */ }

// ---- moving one land's data -----------------------------------------------------------------------------------------
function moveLand(id, oldGround, BBOX, maxLift, post = null) {
	const inBox = (x, y) => x >= BBOX[0] && x <= BBOX[2] && y >= BBOX[1] && y <= BBOX[3];
	const isPt = (a) => Array.isArray(a) && (a.length === 2 || a.length === 3) && a.every((v) => typeof v === "number") && inBox(a[0], a[1]);
	const lift = (x, y, z) => Math.min(maxLift, z - oldGround([x, y]));
	// (post: a land's own last move of its points in a place: the forest's Great Falls group turned onto its new lip)
	const place = (x, y) => { const XY = FS.toRound(id, [x, y]); return post ? post([x, y], XY) : [XY, 0]; };
	const mvPt = (a) => {
		const [[X, Y]] = place(a[0], a[1]);
		return a.length === 3 ? [r1(X), r1(Y), r2(hAt(X, Y) + lift(a[0], a[1], a[2]))] : [r1(X), r1(Y)];
	};
	const mvObj = (o) => {
		const out = { ...o }, [[X, Y], turn] = place(o.x, o.y);
		out.x = r1(X); out.y = r1(Y);
		if (typeof o.z === "number") out.z = r2(hAt(X, Y) + lift(o.x, o.y, o.z));
		if (typeof o.yaw === "number") out.yaw = Math.round(FS.yawToRound(id, [o.x, o.y], o.yaw) + turn / RAD);
		// heights of the same thing given as their own fields (a room's entry and roof, a sinkhole's rim and floor)
		const dz = typeof o.z === "number" ? out.z - o.z : hAt(X, Y) - oldGround([o.x, o.y]);
		for (const k of ["entry", "roof", "rim", "floor"]) if (typeof o[k] === "number") out[k] = r2(o[k] + dz);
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

// The zone grid again over the land's box on the round island: the old letter of each cell's round island sub-zone;
// "~" where the land isn't.
function zoneGrid(id, cell) {
	const xs = RI.byId[id].polygon.map((p) => p[0]), ys = RI.byId[id].polygon.map((p) => p[1]);
	const x0 = Math.floor(Math.min(...xs) / cell) * cell - cell, y0 = Math.floor(Math.min(...ys) / cell) * cell - cell;
	const w = Math.ceil((Math.max(...xs) - x0) / cell) + 2, h = Math.ceil((Math.max(...ys) - y0) / cell) + 2, rows = [];
	for (let j = 0; j < h; j++) { let row = ""; for (let i = 0; i < w; i++) row += OWN[id][zoneLetter(x0 + (i + 0.5) * cell, y0 + (j + 0.5) * cell)] || "~"; rows.push(row); }
	return { cell, x0, y0, width: w, height: h, rows };
}
const camps = (id) => RI.byId[id].camps.map((c, i) => { const p = Array.isArray(c) ? c : c.at; return { id: `camp_${i + 1}`, x: r1(p[0]), y: r1(p[1]), z: r2(hAt(p[0], p[1])), yaw: Math.round(Math.atan2(p[1], p[0]) / RAD) }; });
const frame = () => ({ x0: HF.x0, y0: HF.y0, step: HF.step, samples: HF.samples, unitsPerMetre: HF.unitsPerMetre, map: "L_Wildreach", land: "island" });

// ---- the Ancient forest -------------------------------------------------------------------------------------------------
{
	const D = read("Data/forest.json");
	// The Great Falls stand where the Alder leaves the scarp's plateau (round_ground.mjs cuts the bowl there: FEAT.
	// greatFalls), not where the map put the old lip (the foot of a smeared ramp). The falls' own things (the pool's
	// platform and its shrine, the grotto, the glowworms, the landmark) are turned about the old lip onto the new one, the
	// turn fading out from 45 m (old metres) to 150 m round the old lip; so they keep their places about the falls.
	const GF = FEAT.greatFalls;
	let post = null;
	if (GF) {
		const mL = FS.toRound("forest", GF.oldLip), mB = FS.toRound("forest", GF.oldBottom);
		const th = Math.atan2(GF.flow[1], GF.flow[0]) - Math.atan2(mB[1] - mL[1], mB[0] - mL[0]), c = Math.cos(th), s = Math.sin(th);
		post = (old, XY) => {
			const w = 1 - smooth(45, 150, Math.hypot(old[0] - GF.oldLip[0], old[1] - GF.oldLip[1]));
			if (w <= 0) return [XY, 0];
			const dx = XY[0] - mL[0], dy = XY[1] - mL[1], G = [GF.lip[0] + c * dx - s * dy, GF.lip[1] + s * dx + c * dy];
			return [[lerp(XY[0], G[0], w), lerp(XY[1], G[1], w)], th * w];
		};
	}
	const M = moveLand("forest", FS.forestRawHeight, [-1500, 1650, 2650, 5800], 1e9, post);
	const out = { ...D };
	for (const k of Object.keys(D)) if (!["_comment", "frame", "zones", "canopy", "counts", "fallen", "camps"].includes(k)) out[k] = M.walk(D[k]);
	// The rivers' surface from the round island's own channel: its bed (the lowest ground within 6 m) and the old water's
	// depth over the old bed (0.3-0.9 m), never rising downstream. (Kept as a height over the ground like the rest, a river
	// ending on the Great Falls' lip floated 41 m up: the old 4 m ground there lay halfway down the step.) The rivers move
	// with the map alone (not turned with the falls' group): the upper Alder ends on the new lip, level to it; the lower
	// starts in the plunge pool and leaves the bowl down its outlet to its own line.
	{
		const minNear = (h, x, y) => { let m = Infinity; for (let a = -6; a <= 6; a += 3) for (let b = -6; b <= 6; b += 3) m = Math.min(m, h(x + a, y + b)); return m; };
		// (The mill's leat, a race kept level along a contour on the old continent, is none here: the map laid it over a
		// hill and down a valley, its water climbing 25 m up to the mill. The mill stands dry, as its story has it: its
		// flume and tailrace are the site's own.)
		out.rivers = D.rivers.filter((rv) => rv.kind !== "race").map((rv) => {
			// (round 7: the line and its level, FS.forestRiverLine: only the points the map places, down from both ends to its
			// lowest ground, never rising; round_ground.mjs cut its bed along the same line)
			const keepEnds = GF && (rv.id === "alder_lower" || rv.id === "alder_upper");
			const { P, Z, lipAt } = FS.forestRiverLine(rv, hAt, { keepEnds, lipIndex: GF && rv.id === "alder_upper" ? GF.lipIndex : -1,
				lift: (p) => Math.max(0.3, Math.min(0.9, p[2] - minNear((a, b) => FS.forestRawHeight([a, b]), p[0], p[1]))) });
			let pts = P.map((q, i) => [r1(q.X), r1(q.Y), r2(Z[i])]);
			if (rv.widths && P.length !== rv.pts.length) rv = { ...rv, widths: P.map((q) => rv.widths[Math.min(rv.widths.length - 1, q.i)]) };
			let widths = rv.widths;
			if (GF && rv.id === "alder_upper") {
				pts = pts.slice(0, lipAt + 1);
				pts[pts.length - 1][2] = pts[pts.length - 2][2];
				if (widths) widths = widths.slice(0, pts.length);
			}
			if (GF && rv.id === "alder_lower") {
				const mid = [r1((GF.pool[0] + GF.bowl[0]) / 2), r1((GF.pool[1] + GF.bowl[1]) / 2)];
				const zs = Math.min(GF.poolZ, pts[0][2] + 1.4);
				pts = [[...GF.pool, r2(GF.poolZ)], [...mid, r2(GF.poolZ)], [...GF.bowl, r2(Math.min(GF.poolZ, zs))], ...pts.map((p) => [p[0], p[1], Math.min(p[2], GF.poolZ)])];
				if (widths) widths = [2 * (GF.poolR + 5), 2 * (GF.poolR + 3), widths[0], ...widths];
			}
			return widths ? { ...rv, pts, widths } : { ...rv, pts };
		});
		// each fall from the river it ends to the one it feeds: the Great Falls from the upper Alder's level on the lip to
		// the pool's; the small ones (the Otter Steps) from the ground's extremes round them (top the plateau over the
		// lip, foot the pool under it: the old 4 m ground smears a step over a few metres)
		const ext = (P, fn) => { let m = fn === Math.max ? -Infinity : Infinity; for (let a = -10; a <= 10; a += 2.5) for (let b = -10; b <= 10; b += 2.5) if (a * a + b * b <= 100) m = fn(m, hAt(P[0] + a, P[1] + b)); return m; };
		out.falls = D.falls.map((f) => {
			if (!Array.isArray(f.top)) return f;
			if (GF && f.id === "great_falls") {
				const up = out.rivers.find((r) => r.id === "alder_upper"), lz = up.pts[up.pts.length - 1][2];
				return { ...f, top: [...GF.lip, r2(lz)], bottom: [...GF.pool, r2(GF.poolZ)] };
			}
			const T = FS.toRound("forest", f.top), B = FS.toRound("forest", f.bottom);
			const top = r2(ext(T, Math.max) + 0.3), bot = r2(Math.min(ext(B, Math.min) + 0.5, top - 1));
			return { ...f, top: [r1(T[0]), r1(T[1]), top], bottom: [r1(B[0]), r1(B[1]), bot] };
		});
	}
	// A fallen giant keeps its length: moved by its middle, turned with the map there.
	out.fallen = D.fallen.map((f) => {
		const mid = [(f.a[0] + f.b[0]) / 2, (f.a[1] + f.b[1]) / 2], L = Math.hypot(f.b[0] - f.a[0], f.b[1] - f.a[1]), yaw = Math.atan2(f.b[1] - f.a[1], f.b[0] - f.a[0]) / RAD;
		const [MX, MY] = FS.toRound("forest", mid), ny = FS.yawToRound("forest", mid, yaw) * RAD, ex = Math.cos(ny) * L / 2, ey = Math.sin(ny) * L / 2;
		const end = (P, X, Y) => [r1(X), r1(Y), r2(hAt(X, Y) + (P[2] - FS.forestRawHeight([P[0], P[1]])))];
		return { ...f, a: end(f.a, MX - ex, MY - ey), b: end(f.b, MX + ex, MY + ey) };
	});
	onCaveMouths(out.sites);
	// Sites on their water (the map moved them and their streams apart): the Otter Steps stood on the bank 19 m off and
	// 14 m over the water, their falls on dry grass; Herne's Ford 71 m from the Alder, its shallows a sheet of water on
	// the grass. Each on its stream's nearest point, at its water, turned downstream (Herne's Ford's river runs along its
	// local Y: a quarter turn less).
	for (const [id, river, turn] of [["otter_steps", "otter_steps", 0], ["hernes_ford", "alder_lower", -90]]) {
		const s = out.sites.find((q) => q.id === id), rv = (out.rivers || []).find((r) => r.id === river);
		if (s && rv && rv.pts.length > 1) {
			let best = null;
			for (let i = 1; i < rv.pts.length; i++) {
				const [ax, ay, az] = rv.pts[i - 1], [bx, by, bz] = rv.pts[i], dx = bx - ax, dy = by - ay, L2 = dx * dx + dy * dy || 1;
				const u = Math.max(0, Math.min(1, ((s.x - ax) * dx + (s.y - ay) * dy) / L2)), x = ax + dx * u, y = ay + dy * u, d = Math.hypot(s.x - x, s.y - y);
				if (!best || d < best.d) best = { d, x, y, z: az + (bz - az) * u, yaw: Math.atan2(dy, dx) / RAD + (bz > az ? 180 : 0) };
			}
			s.x = r1(best.x); s.y = r1(best.y); s.z = r2(best.z); s.yaw = Math.round(best.yaw + turn);
		}
	}
	// The Sinkroot is the land's own hole (round_ground.mjs, island.json cave "forest_sinkroot"): its site (the torn lip) on
	// the shaft's middle at the ground, its data the hole's rim and floor.
	{
		const C = (LAND.caves || []).find((c) => c.id === "forest_sinkroot"), sh = C && C.shapes.find((q) => q.k === "shaft"), s = out.sites.find((q) => q.id === "sinkroot");
		if (sh && s) {
			s.x = r1(sh.c[0]); s.y = r1(sh.c[1]); s.z = r2(hAt(sh.c[0], sh.c[1]));
			if (out.sinkroot) Object.assign(out.sinkroot, { x: s.x, y: s.y, rim: s.z, floor: r2(C.hall[2]), rFloor: r1(sh.r) });
		}
	}
	// The Hollow Root's rooms and ways where round_ground.mjs laid them underground (island.json cave "hollow": a room
	// its chamber, a way its passage's points; the door its mouth, the Heart Root's spot its room)
	{
		const H = (LAND.caves || []).find((c) => c.id === "hollow");
		if (H) {
			const hall = (id) => H.shapes.find((s) => s.k === "hall" && s.role === id);
			out.hollow = out.hollow.map((r) => { const s = hall(r.id); return s ? { ...r, x: r1(s.c[0]), y: r1(s.c[1]), z: r2(s.c[2]), entry: r2(s.c[2]), roof: r2(s.c[2] + s.h), hx: r1(s.r[0]), hy: r1(s.r[1]), yaw: Math.round(s.yaw) } : r; });
			// (a pool in a room, the Drowned Root's, at its old depth over the room's floor: kept as a height over the ground like
			// the streams, it stood 3 m over the room's roof)
			for (const rv of out.rivers || []) {
				if (rv.kind !== "pool") continue;
				const room = out.hollow.find((r) => r.id === rv.id), old = (D.hollow || []).find((r) => r.id === rv.id), oldRv = D.rivers.find((r) => r.id === rv.id);
				if (room && old && oldRv) { const z = r2(room.z + (oldRv.pts[0][2] - old.z)); rv.pts = rv.pts.map((p) => [p[0], p[1], z]); }
			}
			const way = H.shapes.find((s) => s.k === "tube" && s.role === "way"), climb = H.shapes.find((s) => s.k === "tube" && s.role === "climb");
			out.routes = out.routes.map((rt) => rt.id === "hollow_way" && way ? { ...rt, pts: way.p.map((p) => [r1(p[0]), r1(p[1]), r2(p[2])]) } : rt.id === "heart_root" && climb ? { ...rt, pts: climb.p.map((p) => [r1(p[0]), r1(p[1]), r2(p[2])]) } : rt);
			const heart = hall("heart_root");
			out.spots = out.spots.map((s) => s.kind === "hollow_door" ? { ...s, x: r1(H.mouth[0]), y: r1(H.mouth[1]), z: r2(H.mouth[2]) } : s.kind === "hollow_heart" && heart ? { ...s, x: r1(heart.c[0]), y: r1(heart.c[1]), z: r2(heart.c[2]) } : s);
		}
	}
	// The falls' own places on the new falls (the turn about the lip stretches with the map: the landmark ended 85 m off
	// up on the plateau, past the scenery's reach of its falls row): the landmark on the pool; the Grovekin fishing
	// platform in the pool's edge beside the jet, its duckboards (its -X) out to the beach; the Falls Shrine on it.
	if (GF) {
		const gs = out.sites.find((s) => s.id === "great_falls"), fp = out.sites.find((s) => s.id === "falls_pool"), sh = out.shrines.find((s) => s.id === "falls");
		const [fx, fy] = GF.flow, P = [GF.pool[0] - fy * 6 + fx * 3, GF.pool[1] + fx * 6 + fy * 3];
		if (gs) Object.assign(gs, { x: r1(GF.pool[0]), y: r1(GF.pool[1]), z: r2(GF.poolZ), yaw: Math.round(Math.atan2(fy, fx) / RAD) });
		if (fp) Object.assign(fp, { x: r1(P[0]), y: r1(P[1]), z: r2(GF.poolZ), yaw: Math.round(Math.atan2(GF.pool[1] - P[1], GF.pool[0] - P[0]) / RAD) });
		if (sh && fp) Object.assign(sh, { x: fp.x, y: fp.y, z: fp.z });
	}
	out.camps = camps("forest");
	out.frame = frame();
	out.zones = zoneGrid("forest", D.zones.cell);
	out._comment = `Generated by Tools/terrain/forest_swamp_content.mjs from Data/forest.json (edit the scripts, not this file): the Ancient forest on the round island (L_Wildreach), the same schema, every x/y in the map's metres, z on its ground. ${D._comment}`;
	// (11-25) The Wasp Ravine's nests (depth 1: glued under its overhangs) hung 12-15 m up in the air: the round island has
	// no ravine there, the scenery's shelves are capstones on its boulders (WRForestScenerySites WaspRavine: six a side
	// along its local X every 6 m from -15 m, at +-6.8 m, their undersides 3.3 m over the ground at the wall's line). Each
	// under its nearest free shelf.
	{
		const R = out.sites.find((q) => q.kind === "wasp_ravine");
		if (R) {
			const ya = (R.yaw || 0) * RAD, ca = Math.cos(ya), sa = Math.sin(ya), shelves = [];
			for (let r = 0; r < 6; r++) for (const sd of [-1, 1]) {
				const X = (-1500 + 600 * r + 75) / 100, Yw = sd * 7, Ys = sd * 6.8;
				const w = (Y) => [R.x + X * ca - Y * sa, R.y + X * sa + Y * ca];
				const [gx, gy] = w(Yw), [nx, ny] = w(Ys);
				shelves.push({ x: nx, y: ny, z: hAt(gx, gy) + 3.25, used: false });
			}
			out.spots = out.spots.map((s) => {
				if (s.kind !== "wasp_nest" || !(s.depth > 0)) return s;
				let best = null;
				for (const q of shelves) if (!q.used && (!best || Math.hypot(q.x - s.x, q.y - s.y) < Math.hypot(best.x - s.x, best.y - s.y))) best = q;
				if (!best) return { ...s, depth: 0, z: r2(hAt(s.x, s.y) + 5.5) };
				best.used = true;
				return { ...s, x: r1(best.x), y: r1(best.y), z: r2(best.z) };
			});
		}
	}
	fs.writeFileSync(path.join(root, "Data/wildreach_forest.json"), JSON.stringify(out));
	console.log(`forest: ${out.sites.length} sites, ${out.kit.length} kit, ${out.giants.length} giants, ${out.routes.length} routes, zones ${out.zones.width}x${out.zones.height}`);
}

// ---- the Swamp -----------------------------------------------------------------------------------------------------------
{
	const D = read("Data/swamp.json");
	const M = moveLand("swamp", FS.swampOldHeight, [200, -5650, 4350, -1500], 3);
	const out = { ...D };
	for (const k of Object.keys(D)) if (!["_comment", "frame", "seaZ", "zones", "water", "camps", "routes", "coven", "falls", "boundary", "neck"].includes(k)) out[k] = M.walk(D[k]);
	delete out.boundary; delete out.neck;
	// A boardwalk's planks every 2.4 m along its moved line (the rotten and broken ones in proportion).
	out.routes = D.routes.map((r) => {
		const moved = M.walk(r);
		if (r.kind !== "boardwalk") return moved;
		const P = moved.pts, cum = [0];
		for (let i = 1; i < P.length; i++) cum.push(cum[i - 1] + Math.hypot(P[i][0] - P[i - 1][0], P[i][1] - P[i - 1][1]));
		const L = cum[cum.length - 1], n = Math.max(2, Math.round(L / 2.4) + 1), pts = [];
		for (let q = 0, i = 0; q < n; q++) {
			const s = L * q / (n - 1);
			while (i < P.length - 2 && cum[i + 1] < s) i++;
			const t = (s - cum[i]) / Math.max(1e-6, cum[i + 1] - cum[i]), a = P[i], b = P[i + 1];
			pts.push([r1(a[0] + (b[0] - a[0]) * t), r1(a[1] + (b[1] - a[1]) * t), r2(a[2] + (b[2] - a[2]) * t)]);
		}
		const sc = (arr) => arr && [...new Set(arr.map((k) => Math.min(n - 1, Math.round(k * (n - 1) / Math.max(1, P.length - 1)))))];
		return { ...moved, pts, rotten: sc(r.rotten), broken: sc(r.broken) };
	});
	// The Sunken Coven: its ways in move with the map; its rooms (built up in the sky) move whole about its pool.
	{
		const C = D.coven, A = C.deepPool, [AX, AY] = FS.toRound("swamp", [A[0], A[1]]), rot = FS.yawToRound("swamp", [A[0], A[1]], 0) * RAD;
		const rigid = (x, y) => { const dx = x - A[0], dy = y - A[1]; return [r1(AX + dx * Math.cos(rot) - dy * Math.sin(rot)), r1(AY + dx * Math.sin(rot) + dy * Math.cos(rot))]; };
		out.coven = { ...M.walk(C), rooms: C.rooms.map((rm) => { const [x, y] = rigid(rm.x, rm.y); return { ...rm, x, y, yaw: rm.yaw != null ? Math.round(rm.yaw + rot / RAD) : undefined }; }) };
	}
	// The falls on the Weeping Wall (round_ground.mjs found the wall's foot and top for each).
	out.falls = D.falls.map((f, i) => {
		const w = (FEAT.swampFalls || [])[i];
		if (!w) { const p = M.walk({ x: f.x, y: f.y, z: 0 }); return { ...f, x: p.x, y: p.y, pool: M.mvPt(f.pool) }; }
		// (x, y: the lip, on the wall's top edge; WRSwampScenery finds the face from there toward the pool)
		return { ...f, x: w.topAt[0], y: w.topAt[1], top: w.top, bottom: D.seaZ, pool: w.pool, yaw: w.yaw };
	});
	// The Gullet (a cave behind the third fall, its ledge climbing to it): on the wall's face behind that fall, where the
	// face reaches the old ledge's top (27 m up) or 6 m under the wall's top on a lower wall.
	{
		const w = (FEAT.swampFalls || [])[2], g = out.sites.find((q) => q.id === "gullet"), old = D.sites.find((q) => q.id === "gullet");
		if (w && g) {
			const want = Math.min(old.z, w.top - 6);
			for (let t = 0; t <= 1; t += 0.01) {
				const x = w.foot[0] + (w.topAt[0] - w.foot[0]) * t, y = w.foot[1] + (w.topAt[1] - w.foot[1]) * t;
				if (hAt(x, y) >= want) { g.x = r1(x); g.y = r1(y); g.z = r2(hAt(x, y)); g.yaw = w.yaw; break; }
			}
		}
	}
	onCaveMouths(out.sites);
	out.camps = camps("swamp");
	out.frame = frame();
	out.zones = zoneGrid("swamp", D.zones.cell);
	// The water grid again from the round island's ground: water where the ground is under the surface (its old kind where
	// the old land had water there, murk where it didn't), quag where the old land had it and the ground is just over it.
	{
		const W = D.water, cell = W.cell, xs = RI.byId.swamp.polygon.map((p) => p[0]), ys = RI.byId.swamp.polygon.map((p) => p[1]);
		const x0 = Math.floor(Math.min(...xs) / cell) * cell - cell, y0 = Math.floor(Math.min(...ys) / cell) * cell - cell;
		const w = Math.ceil((Math.max(...xs) - x0) / cell) + 2, h = Math.ceil((Math.max(...ys) - y0) / cell) + 2, rows = [];
		const counts = {};
		for (let j = 0; j < h; j++) {
			let row = "";
			for (let i = 0; i < w; i++) {
				const x = x0 + (i + 0.5) * cell, y = y0 + (j + 0.5) * cell;
				let c = ".";
				if (OWN.swamp[zoneLetter(x, y)]) {
					// (round 10: water where any of the cell is under the surface, the planes clipped by the ground: decided at the
					// cell's middle, ground hovering at the water's level drew the water in diagonal stripes from afar)
					const o = FS.fromRound("swamp", [x, y]), old = o.beyond > 0 ? "." : FS.swampOldWaterKind(o.at), h4 = cell * 0.5;
					const g = Math.min(hAt(x, y), hAt(x - h4, y - h4), hAt(x + h4, y - h4), hAt(x - h4, y + h4), hAt(x + h4, y + h4));
					// (new water, the look pass's pools and channels: murk, and in the Rotting Boardwalks and the Murk Pools a
					// carpet of duckweed over some of it)
					const weed = (zoneLetter(x, y) === "w" || zoneLetter(x, y) === "x") && Math.sin(x * 0.013) + Math.sin(y * 0.017 + 1.3) + Math.sin((x + y) * 0.009 + 0.7) > 0.8;
					if (g < D.seaZ - 0.05) c = old !== "." && old !== "q" ? old : weed ? "k" : "m";
					else if (old === "q" && g < D.seaZ + 0.6) c = "q";
				}
				row += c; counts[c] = (counts[c] || 0) + 1;
			}
			rows.push(row);
		}
		// (round 10: the old grid's kinds sampled through the map came out in stripes a row wide where it stretches, rows of
		// blue and black across the swamp from afar: each water cell takes the commonest kind of the water round it, 5 x 5)
		{
			const src = rows.map((r) => r.split(""));
			for (let j = 0; j < h; j++) {
				const row = src[j].slice();
				for (let i = 0; i < w; i++) {
					const c0 = src[j][i];
					if (c0 === "." || c0 === "q") continue;
					const n = {};
					for (let b = -2; b <= 2; b++) for (let a2 = -2; a2 <= 2; a2++) { const c = (src[j + b] || [])[i + a2]; if (c && c !== "." && c !== "q") n[c] = (n[c] || 0) + 1; }
					let best = c0, bn = 0;
					for (const [k, v] of Object.entries(n)) if (v > bn) { bn = v; best = k; }
					row[i] = best;
				}
				rows[j] = row.join("");
			}
		}
		out.water = { cell, x0, y0, width: w, height: h, rows };
		console.log(`swamp water: ${Object.entries(counts).map(([k, v]) => `${k} ${(v * cell * cell / 1e6).toFixed(2)} km2`).join(", ")}`);
	}
	out._comment = `Generated by Tools/terrain/forest_swamp_content.mjs from Data/swamp.json (edit the scripts, not this file): the Swamp on the round island (L_Wildreach), the same schema, every x/y in the map's metres, z on its ground; no boundary (its land is its zones). ${D._comment}`;
	for (const v of Object.values(out.arenas || {})) if (v && Array.isArray(v.runback)) v.runback = seatRunback(v.runback, (D.seaZ ?? 0.6) + 0.3);
	fs.writeFileSync(path.join(root, "Data/wildreach_swamp.json"), JSON.stringify(out));
	console.log(`swamp: ${out.sites.length} sites, ${out.kit.length} kit, ${out.routes.length} routes, ${out.falls.length} falls (${FEAT.swampFalls ? "on the wall" : "NOT on the wall yet"}), zones ${out.zones.width}x${out.zones.height}`);
}

// ---- the map's world file: both lands' shrines, path masters and biome rows ------------------------------------------------
{
	const WORLD = read("Data/world.json"), W = read("Data/wildreach_world.json");
	const ours = (row) => row && (row.biome === "forest" || row.biome === "swamp");
	W.shrines = W.shrines || { list: [] };
	W.shrines.list = (W.shrines.list || []).filter((r) => !ours(r));
	for (const r of WORLD.shrines.list) if (ours(r)) { const { at, yaw, ...rest } = r; W.shrines.list.push({ ...rest, map: "L_Wildreach" }); }
	W.masters = (W.masters || []).filter((m) => m.id !== "rowan" && m.id !== "ruslana").concat([{ id: "rowan", map: "L_Wildreach" }, { id: "ruslana", map: "L_Wildreach" }]);
	W.biomes = W.biomes || {};
	for (const id of ["forest", "swamp"]) {
		const row = WORLD.biomes[id], c = FS.toRound(id, row.centre);
		W.biomes[id] = { ...row, centre: [r1(c[0]), r1(c[1])] };
	}
	fs.writeFileSync(path.join(root, "Data/wildreach_world.json"), JSON.stringify(W, null, 1));
	console.log(`world file: ${W.shrines.list.filter(ours).length} forest and swamp shrines, masters rowan + ruslana, centres forest ${W.biomes.forest.centre} swamp ${W.biomes.swamp.centre}`);
}
