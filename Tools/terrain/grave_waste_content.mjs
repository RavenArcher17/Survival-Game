// The Graveyard's and the Corrupted wasteland's own data moved onto the round island (slices 8 and 9): Data/graveyard.json
// -> Data/wildreach_graveyard.json (the same schema, FWRGraveData reads either, the map picking its own) and the
// Wasteland's land file's content (Data/lands/wasteland.json: its places, rifts, features, zones, dens, bosses, the
// Unmade Place, its hazards and gathering) -> Data/wildreach_wasteland.json (the same schema as a land file, its ground
// left out: on the round island it is the island land's own), every position through Tools/terrain/grave_waste.mjs, as
// storm_desert_content.mjs does:
//   - a point moves with the map, its yaw turned as the map turns there (the Wasteland is mirrored: a yaw a turns to
//     turn - a), its height kept at the same height over the ground (the old land's ground there -> the round island's
//     where it lands; Data/lands/island_ground.bin, so this runs after round_ground.mjs);
//   - the Graveyard's catacombs keep their depth under the ground room by room and point by point along their passages;
//     its toro, trees, grave rows, bone pits and subsidence keep their own shapes (their arrays aren't plain points);
//   - the Great Rift and what is in it (the Unmade Place's pois, Vorhollow's dais and lip) move whole about its middle
//     (mirrored and turned, not stretched): round_ground.mjs cuts it a round hole at its mapped middle;
//   - the zone polygons are traced every 25 m before they move (a box moved by its four corners is not the box);
//   - the camps are the round island's;
//   - the map's world file (Data/wildreach_world.json) gains both lands' shrines, their path masters (Morwen, Maren) and
//     their biome rows.
//   node Tools/terrain/grave_waste_content.mjs   (after round_ground.mjs)
import fs from "fs";
import path from "path";
import zlib from "zlib";
import { fileURLToPath } from "url";
import * as RI from "./round_island.mjs";
import * as GW from "./grave_waste.mjs";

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
// The round island's sub-zone letters (round_ground.mjs SUBLETTER) as the old lands' own: the Graveyard's zone letters
// (G5 the Downs as the Grave Fields' grass, G6 the Spine's face as the Spine), the Wasteland's zone ids.
const OWN_G = { "(": "1", ")": "2", "[": "3", "]": "4", "{": "1", "-": "s" };
// (the Wasteland's one letter a cell: its zones carry these as "letter")
const OWN_W = { "}": "1", ";": "2", ":": "3", ",": "4", ".": "5", "/": "6" };
const W_LETTER = { V1: "1", V2: "2", V3: "3", V4: "4", V5: "5", spine: "6" };
const camps = (id) => RI.byId[id].camps.map((c, i) => { const p = Array.isArray(c) ? c : c.at; return { id: `camp_${i + 1}`, x: r1(p[0]), y: r1(p[1]), z: r2(hAt(p[0], p[1])), yaw: Math.round(Math.atan2(p[1], p[0]) / RAD) }; });
const frame = () => ({ x0: HF.x0, y0: HF.y0, x1: HF.x0 + (HF.samples - 1) * HF.step, y1: HF.y0 + (HF.samples - 1) * HF.step, step: HF.step, map: "L_Wildreach", land: "island" });
function zoneGrid(id, cell, own) {
	const xs = RI.byId[id].polygon.map((p) => p[0]), ys = RI.byId[id].polygon.map((p) => p[1]);
	const x0 = Math.floor(Math.min(...xs) / cell) * cell - cell, y0 = Math.floor(Math.min(...ys) / cell) * cell - cell;
	const w = Math.ceil((Math.max(...xs) - x0) / cell) + 2, h = Math.ceil((Math.max(...ys) - y0) / cell) + 2, rows = [];
	for (let j = 0; j < h; j++) { let row = ""; for (let i = 0; i < w; i++) row += own[zoneLetter(x0 + (i + 0.5) * cell, y0 + (j + 0.5) * cell)] || "~"; rows.push(row); }
	return { cell, x0, y0, width: w, height: h, rows };
}

// ---- moving one land's data (as storm_desert_content.mjs moveLand) ----------------------------------------------------
function moveLand(id, oldGround, BBOX) {
	const inBox = (x, y) => x >= BBOX[0] && x <= BBOX[2] && y >= BBOX[1] && y <= BBOX[3];
	const isPt = (a) => Array.isArray(a) && a.length >= 2 && a.length <= 5 && a.every((v) => typeof v === "number") && inBox(a[0], a[1]);
	const lift = (x, y, z) => z - oldGround([x, y]);
	const xy = (x, y) => GW.toRound(id, [x, y]).map(r1);
	const mvPt = (a) => {
		const [X, Y] = GW.toRound(id, [a[0], a[1]]);
		const out = [r1(X), r1(Y)];
		if (a.length >= 3) out.push(r2(hAt(X, Y) + lift(a[0], a[1], a[2])));
		for (let q = 3; q < a.length; q++) out.push(a[q]);
		return out;
	};
	const yaw = (x, y, a) => Math.round(GW.yawToRound(id, [x, y], a));
	const mvObj = (o) => {
		const out = { ...o }, [X, Y] = GW.toRound(id, [o.x, o.y]);
		out.x = r1(X); out.y = r1(Y);
		if (typeof o.z === "number") out.z = r2(hAt(X, Y) + lift(o.x, o.y, o.z));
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
	return { walk, mvPt, mvObj, xy, yaw, lift };
}
/** A rigid move about an old middle: an old offset mirrored (on a mirrored land) and turned by the map's turn there. */
const rigid = (id, at) => {
	const turn = GW.turnAt(id, at) * RAD, m = GW.MIRROR[id] ? -1 : 1, c = Math.cos(turn), s = Math.sin(turn);
	return (dx, dy) => { const ex = dx, ey = dy * m; return [ex * c - ey * s, ex * s + ey * c]; };
};
/** A land's camp sites on the round island's camps (nearest first), each facing the sea. */
function campSites(id, sites) {
	const C = camps(id).map((c) => ({ ...c, used: false }));
	for (const s of sites.filter((q) => q.kind === "camp")) {
		let best = null;
		for (const c of C) if (!c.used && (!best || Math.hypot(c.x - s.x, c.y - s.y) < Math.hypot(best.x - s.x, best.y - s.y))) best = c;
		if (!best) continue;
		best.used = true;
		Object.assign(s, { x: best.x, y: best.y, z: best.z, yaw: best.yaw });
	}
}

// ---- the Graveyard --------------------------------------------------------------------------------------------------
{
	const id = "graveyard", D = GW.OLD_GRAVE, GL = read("Data/lands/graveyard.json");
	const M = moveLand(id, GW.graveOldRaw, [D.frame.x0, D.frame.y0, D.frame.x1, D.frame.y1]);
	// (the fields of everything that isn't a plain point or an object with x, y: moved by hand below)
	const SPECIAL = ["frame", "cut", "borders", "crypts", "bonePits", "toro", "trees", "fields", "hazards", "catacombs", "resources", "sites", "kit", "roads", "stair", "chapelStair"];
	// (a height over the old ground kept where the old point was on the old land's own ground, a little either way;
	// off it (the neck, the Spine past the crest, the filled sea) its old ground isn't the land's: on the island's ground)
	const onGround = (x, y, z, keep = 1.5) => { const [X, Y] = M.xy(x, y), l = GW.isOldLand(id, [x, y]) ? Math.max(-keep, Math.min(keep, M.lift(x, y, z))) : 0; return r2(hAt(X, Y) + l); };
	const inLand = (X, Y) => "()[]{-".includes(zoneLetter(X, Y));
	const out = {};
	for (const [k, v] of Object.entries(D)) out[k] = SPECIAL.includes(k) ? v : M.walk(v);
	out.frame = frame();
	out.cut = null;
	out.borders = null;
	// sites on the island's ground (the old ground under some, the Bone Giant's and the Root-Split Tombs' in the pass, is
	// the forest's cut: they stood 15 and 42 m over the moved ground)
	out.sites = D.sites.map((s) => { const o = M.mvObj(s); o.z = r2(hAt(o.x, o.y)); return o; });
	// (the Foot of the Stair's gate faces up the stair road it stands on: the map turned it 25 degrees off it, its passage
	// across the way; on the Old Island too it stood 41 off. It stays at the road's foot, 140 m below the Stair proper.)
	{
		const H13 = out.sites.find((s) => s.id === "H13"), rd = (D.roads || []).find((r) => r.id === "stair_road");
		if (H13 && rd) {
			const P = rd.pts.map((p) => M.xy(p[0], p[1]));
			let best = null;
			for (let i = 1; i < P.length; i++) {
				const [ax, ay] = P[i - 1], [bx, by] = P[i], l2 = (bx - ax) ** 2 + (by - ay) ** 2 || 1e-6, s = Math.max(0, Math.min(1, ((H13.x - ax) * (bx - ax) + (H13.y - ay) * (by - ay)) / l2));
				const d = Math.hypot(H13.x - ax - s * (bx - ax), H13.y - ay - s * (by - ay));
				if (!best || d < best.d) best = { d, yaw: Math.atan2(by - ay, bx - ax) / RAD };
			}
			if (best.d < 6) H13.yaw = Math.round(best.yaw);
		}
	}
	// the kit on the ground, none off the Graveyard's own ground (two of the Neck's landed in the Ocean's wedge)
	out.kit = D.kit.map((k) => { const o = M.mvObj(k); o.z = r2(hAt(o.x, o.y)); return o; }).filter((k) => inLand(k.x, k.y));
	// roads and the Lantern Stair (graded polylines [x, y, z]) on the ground as above
	out.roads = D.roads.map((r) => ({ ...r, pts: r.pts.map(([x, y, z]) => [...M.xy(x, y), onGround(x, y, z)]) }));
	// and the island's own road through the land (8 m wide, a point every 8 m), so what the land builds keeps off it as
	// off the old ones (the chapel's new churchyard wall crossed it whole and the walker met the wall): the wall opens
	// for it between gate piers, the graves keep their 3 m from it
	{
		const R = RI.byId.graveyard.road, pts = [];
		for (let i = 1; i < R.length; i++) {
			const [ax, ay] = R[i - 1], [bx, by] = R[i], n = Math.max(1, Math.ceil(Math.hypot(bx - ax, by - ay) / 8));
			for (let q = i === 1 ? 0 : 1; q <= n; q++) { const x = ax + (bx - ax) * q / n, y = ay + (by - ay) * q / n; pts.push([r1(x), r1(y), r2(hAt(x, y))]); }
		}
		out.roads.push({ id: "island_road", name: "The island's road", w: 8, pts });
	}
	// the catacombs: each room at its middle's spot, turned, as deep under the ground as it was (its spiral's bottom with
	// it); the passages point by point the same
	const rooms = D.catacombs.rooms.map((r) => { const o = M.mvObj(r); if (typeof r.bottom === "number") o.bottom = r2(r.bottom + (o.z - r.z)); return o; });
	const roomOld = Object.fromEntries(D.catacombs.rooms.map((r) => [r.id, r])), roomNew = Object.fromEntries(rooms.map((r) => [r.id, r]));
	// the chapel's crypt stair and its shaft room move with the chapel, whole (stretched, it stood off the chapel's floor)
	{
		const L1 = D.sites.find((s) => s.id === "L1"), N1 = out.sites.find((s) => s.id === "L1"), rot = rigid(id, [L1.x, L1.y]);
		const move = (p) => { const [a, b] = rot(p.x - L1.x, p.y - L1.y); return [r1(N1.x + a), r1(N1.y + b)]; };
		const [sx, sy] = move(D.chapelStair), sz = r2(hAt(sx, sy));
		out.chapelStair = { ...D.chapelStair, x: sx, y: sy, z: sz };
		const S = roomOld.C12S, NS = roomNew.C12S;
		if (S && NS) { NS.x = sx; NS.y = sy; NS.z = sz; NS.yaw = Math.round(GW.yawToRound(id, [L1.x, L1.y], S.yaw)); if (typeof S.bottom === "number") NS.bottom = r2(sz - (S.z - S.bottom)); }
	}
	out.catacombs = { ...D.catacombs, rooms, links: D.catacombs.links.map((l) => ({ ...l, pts: l.pts.map((p) => M.mvPt(p)) })) };
	// crypts: the mouth on the ground (x, y, z, yaw), its drop to its room's floor and its flight's run at 33 degrees, the
	// hole the land cuts for it in the mouth's own frame (2.5 m on along the flight; round_ground.mjs cuts the same)
	out.crypts = D.crypts.map((c) => {
		const o = M.mvObj({ ...c, hole: undefined }), room = roomNew[c.room], a = o.yaw * RAD;
		o.z = r2(hAt(o.x, o.y));
		if (room) { o.drop = r2(o.z - room.z); o.run = r2(o.drop / Math.tan(33 * RAD)); }
		if (Array.isArray(c.hole)) o.hole = [r1(o.x + Math.cos(a) * 2.5), r1(o.y + Math.sin(a) * 2.5), c.hole[2], c.hole[3]];
		return o;
	});
	// the Lantern Stair's flights: through the map one ran 18 m up in 16 m across (48 degrees), others gentler; its rise
	// spread over the moved path by length (each landing level), its foot and its broken top where they were
	{
		const P = D.stair.map(([x, y, z]) => [...M.xy(x, y), z]), seg = P.map((p, i) => (i ? Math.hypot(p[0] - P[i - 1][0], p[1] - P[i - 1][1]) : 0));
		const rises = D.stair.map((p, i) => (i ? p[2] - D.stair[i - 1][2] : 0)), flights = seg.filter((s, i) => i && rises[i] > 0.01).reduce((s, v) => s + v, 0);
		// (its top on the ground at its broken end: the eased and rounded Spine stands lower than the old one there, and
		// the old rise left the break 172 m in the air over it)
		const z0 = onGround(D.stair[0][0], D.stair[0][1], D.stair[0][2], 0.5), last = P[P.length - 1], total = Math.max(0, hAt(last[0], last[1]) - z0);
		let z = z0;
		out.stair = P.map((p, i) => { if (i && rises[i] > 0.01) z += total * seg[i] / flights; return [p[0], p[1], r2(z)]; });
	}
	// the gathering: a row owned by a room, a kit piece or a site moves with its owner, whole; the rest on the ground
	{
		const kitOld = Object.fromEntries(D.kit.map((k) => [k.id, k])), kitNew = Object.fromEntries(out.kit.map((k) => [k.id, k]));
		const siteOld = Object.fromEntries(D.sites.map((s) => [s.id, s])), siteNew = Object.fromEntries(out.sites.map((s) => [s.id, s]));
		out.resources = Object.fromEntries(Object.entries(D.resources).map(([kind, rows]) => [kind, !Array.isArray(rows) ? rows : rows.map((row) => {
			const [x, y, z, owner] = row;
			const o = owner && (roomOld[owner] ? [roomOld[owner], roomNew[owner]] : kitOld[owner] ? [kitOld[owner], kitNew[owner]] : siteOld[owner] ? [siteOld[owner], siteNew[owner]] : null);
			if (o && o[1]) {
				const [a, b] = rigid(id, [o[0].x, o[0].y])(x - o[0].x, y - o[0].y);
				return [r1(o[1].x + a), r1(o[1].y + b), r2(z + (o[1].z - o[0].z)), owner];
			}
			const [X, Y] = M.xy(x, y);
			return [X, Y, onGround(x, y, z), ...(owner ? [owner] : [])];
		}).filter((r) => !(r[3] && kitOld[r[3]] && !kitNew[r[3]]))]));
	}
	// bone pits [x, y, r, depth, z]
	out.bonePits = D.bonePits.map(([x, y, r, d, z]) => { const [X, Y] = M.xy(x, y); return [X, Y, r, d, r2(hAt(X, Y) + M.lift(x, y, z))]; });
	// toro [x, y, z, yaw, flag] on the ground (the neck road's were 45 m under it, Rootgrave's up to 188 m over)
	out.toro = D.toro.map(([x, y, z, yw, f]) => { const [X, Y] = M.xy(x, y); return [X, Y, onGround(x, y, z, 0.5), M.yaw(x, y, yw), f]; });
	// (the ones the island's road runs over stand on its verge instead: they lined the old funeral road, which the land's
	// road follows only roughly, and 39 stood in it, some on its middle)
	{
		const R = RI.byId.graveyard.road, VERGE = 6.5;
		let moved = 0;
		for (const T of out.toro) {
			let best = null;
			for (let i = 1; i < R.length; i++) {
				const [ax, ay] = R[i - 1], [bx, by] = R[i], l2 = (bx - ax) ** 2 + (by - ay) ** 2 || 1e-6, s = Math.max(0, Math.min(1, ((T[0] - ax) * (bx - ax) + (T[1] - ay) * (by - ay)) / l2));
				const px = ax + s * (bx - ax), py = ay + s * (by - ay), d = Math.hypot(T[0] - px, T[1] - py);
				if (!best || d < best.d) best = { d, px, py, nx: -(by - ay) / Math.sqrt(l2), ny: (bx - ax) / Math.sqrt(l2) };
			}
			if (best.d >= VERGE) continue;
			// out to the side it stood on (its left if on the middle)
			const side = (T[0] - best.px) * best.nx + (T[1] - best.py) * best.ny >= 0 ? 1 : -1;
			T[0] = r1(best.px + side * VERGE * best.nx); T[1] = r1(best.py + side * VERGE * best.ny); T[2] = r2(hAt(T[0], T[1]));
			moved++;
		}
		if (moved) console.log(`graveyard: ${moved} toro moved off the road to its verge`);
	}
	// trees [kind, x, y, z, height, yaw, flag]
	out.trees = D.trees.map(([k, x, y, z, h, yw, f]) => { const [X, Y] = M.xy(x, y); return [k, X, Y, r2(hAt(X, Y) + M.lift(x, y, z)), h, M.yaw(x, y, yw), f]; });
	// fields: the field's middle and its grave rows [x0, y0, x1, y1, n] (each end moved)
	out.fields = D.fields.map((f) => { const o = M.mvObj({ ...f, rows: undefined }); o.rows = (f.rows || []).map(([a, b, c, d, n]) => [...M.xy(a, b), ...M.xy(c, d), n]); return o; });
	// hazards: subsidence [x, y, top, floor, flag] (round_ground.mjs digs each 3 m at its mapped spot's ground), lime pits
	// [x, y, r, surface] (round_ground.mjs levels each at its mapped spot's ground)
	out.hazards = { ...D.hazards,
		// (its rim: 4 m out, where round_ground.mjs left the ground at the top it dug down from)
		subsidence: (D.hazards.subsidence || []).map(([x, y, z, f, g]) => { const [X, Y] = M.xy(x, y); let top = 0; for (let q = 0; q < 8; q++) top += hAt(X + 4 * Math.cos(q * Math.PI / 4), Y + 4 * Math.sin(q * Math.PI / 4)); top /= 8; return [X, Y, r2(top), r2(top - (z - f)), g]; }),
		lime: (D.hazards.lime || []).map(([x, y, r, s]) => { const [X, Y] = M.xy(x, y); return [X, Y, r, r2(hAt(X, Y))]; }) };
	campSites(id, out.sites);
	out.camps = camps(id);
	out.zoneGrid = zoneGrid(id, GL.zoneGrid.cell, OWN_G);
	out._comment = `Generated by Tools/terrain/grave_waste_content.mjs from Data/graveyard.json (edit the scripts, not this file): the Graveyard on the round island (L_Wildreach), the same schema, every x/y in the map's metres, z on its ground; frame the island land's, camps the round island's, zoneGrid the old letters over the wedge. ${D._comment}`;
	fs.writeFileSync(path.join(root, "Data/wildreach_graveyard.json"), JSON.stringify(out));
	console.log(`graveyard: ${out.sites.length} sites, ${out.kit.length} kit, ${out.catacombs.rooms.length} catacomb rooms, ${out.crypts.length} crypts, ${out.toro.length} toro, ${out.trees.length} trees`);
}

// ---- the Wasteland --------------------------------------------------------------------------------------------------
{
	const id = "wasteland", W = GW.OLD_WASTE;
	const M = moveLand(id, GW.wasteOldRaw, [-3200, 3700, 1900, 6600]);
	const RIFT = GW.WASTE_RIFT, RC = M.xy(RIFT.A[0], RIFT.A[1]), rot = rigid(id, RIFT.A);
	// (in the rift's reach: moved whole with it)
	const inRift = (p) => Math.hypot(p[0] - RIFT.A[0], p[1] - RIFT.A[1]) < RIFT.r + 40;
	const whole = (p) => { const [a, b] = rot(p[0] - RIFT.A[0], p[1] - RIFT.A[1]); return [r1(RC[0] + a), r1(RC[1] + b)]; };
	const pt = (p) => (inRift(p) ? whole(p) : M.xy(p[0], p[1]));
	// a polygon traced every 25 m along its edges, then moved
	const trace = (poly) => { const o = []; for (let i = 0; i < poly.length; i++) { const a = poly[i], b = poly[(i + 1) % poly.length], L = Math.hypot(b[0] - a[0], b[1] - a[1]), n = Math.max(1, Math.ceil(L / 25)); for (let k = 0; k < n; k++) o.push(M.xy(a[0] + (b[0] - a[0]) * k / n, a[1] + (b[1] - a[1]) * k / n)); } return o; };
	const mvAny = (v) => {
		if (Array.isArray(v) && v.length >= 2 && v.length <= 3 && v.every((q) => typeof q === "number") && v[0] > -3300 && v[0] < 2000 && v[1] > 3600 && v[1] < 6700) return [...pt(v), ...v.slice(2)];
		if (Array.isArray(v)) return v.map(mvAny);
		if (v && typeof v === "object") return Object.fromEntries(Object.entries(v).map(([k, w]) => [k, mvAny(w)]));
		return v;
	};
	const yawAt = (p, a) => (inRift(p) ? Math.round(a * (GW.MIRROR[id] ? -1 : 1) + GW.turnAt(id, RIFT.A)) : M.yaw(p[0], p[1], a));
	const out = {};
	// what the content reads (its ground, coast and crest are the island's: left out)
	const KEEP = ["_comment", "id", "biome", "name", "seed", "zones", "slopeRock", "crossing", "rifts", "pois", "kitPois", "unmade", "resources", "mandrake", "spawns", "bosses", "crust", "riftStorm", "features"];
	for (const k of KEEP) if (W[k] !== undefined) out[k] = W[k];
	out.pois = W.pois.map((p) => { const o = { ...p, at: pt(p.at) }; if (Array.isArray(p.face)) o.face = pt(p.face); if (typeof p.yaw === "number") o.yaw = yawAt(p.at, p.yaw); return o; });
	out.rifts = { ...W.rifts, list: W.rifts.list.map((r) => ({ ...r, at: pt(r.at) })) };
	out.features = W.features.map((f) => {
		const o = { ...f };
		for (const k of ["at", "a", "b"]) if (Array.isArray(f[k])) o[k] = pt(f[k]);
		if (Array.isArray(f.points)) o.points = f.points.map(pt);
		// (the rift's lip: its level the round island's ground round its mapped middle)
		if (f.kind === "hole") {
			// (round_ground.mjs cut it: its lip's ring level as it was before the lip dropped; Saved/RoundIsland/grave_waste_features.json)
			let ring = null;
			try { ring = read("Saved/RoundIsland/grave_waste_features.json").rift.ring; } catch { /* the ground not made yet */ }
			if (ring === null) { let s = 0; for (let i = 0; i < 16; i++) { const a = 2 * Math.PI * i / 16; s += hAt(RC[0] + Math.cos(a) * (f.r + 10), RC[1] + Math.sin(a) * (f.r + 10)); } ring = s / 16; }
			o.level = r2(ring);
		}
		return o;
	});
	out.zones = W.zones.map((z) => { const o = { ...z, letter: W_LETTER[z.id] }; if (z.polys) o.polys = z.polys.map(trace); if (z.road) o.road = z.road.map(pt); return o; });
	out.unmade = { ...W.unmade, pois: W.unmade.pois.map((p) => ({ ...p, at: pt(p.at) })) };
	out.bosses = mvAny(W.bosses);
	for (const [k, b] of Object.entries(W.bosses)) if (b && typeof b === "object" && typeof b.yaw === "number" && Array.isArray(b.at)) out.bosses[k].yaw = yawAt(b.at, b.yaw);
	out.crust = W.crust.map((c) => ({ ...c, at: pt(c.at) }));
	out.riftStorm = mvAny(W.riftStorm);
	out.resources = mvAny(W.resources);
	out.spawns = mvAny(W.spawns);
	out.crossing = { ...W.crossing, land: pt(W.crossing.land), landFace: yawAt(W.crossing.land, W.crossing.landFace) };
	out.map = "L_Wildreach";
	out.groundFrom = "island";
	out.mirrored = !!GW.MIRROR[id];
	out.riftCentre = RC;
	out.camps = camps(id);
	// the lines the seeded kit places keep off (WRLandSites: their half width and `margin` m): the island's road (a
	// vista's steps stood on its edge and the walker met them)
	out.keepOff = { _comment: "Lines the seeded kit POIs keep off: each line's half width (w, m) plus margin m from it.", margin: 22, lines: [{ id: "island_road", w: 8, pts: RI.byId.wasteland.road.map(([x, y]) => [r1(x), r1(y)]) }] };
	out.zoneGrid = zoneGrid(id, 16, OWN_W);
	out._comment = `Generated by Tools/terrain/grave_waste_content.mjs from Data/lands/wasteland.json (edit the scripts, not this file): the Corrupted wasteland's content on the round island (L_Wildreach), every position in the map's metres (the island land's: origin 0, mapCentre 0); its ground is the island land's (groundFrom), so its coast, crest and height curve are left out. The Great Rift and the Unmade Place in it moved whole (mirrored: mirrored true, a yaw a turns to turn - a). zoneGrid: one letter a cell over the wedge, the zones' "letter" (1-5 V1-V5, 6 the spine; "~" not this land). ${W._comment}`;
	fs.writeFileSync(path.join(root, "Data/wildreach_wasteland.json"), JSON.stringify(out));
	console.log(`wasteland: ${out.pois.length} pois, ${out.rifts.list.length} rifts, ${out.features.length} features, ${out.crust.length} crust, the rift at ${RC}, lip ${out.features.find((f) => f.kind === "hole").level} m`);
}

// ---- the map's world file: both lands' shrines, path masters and biome rows ------------------------------------------------
{
	const WORLD = read("Data/world.json"), W = read("Data/wildreach_world.json");
	const ours = (row) => row && (row.biome === "graveyard" || row.biome === "wasteland");
	const old = (id) => (id === "graveyard" ? GW.graveOldRaw : GW.wasteOldRaw);
	const place = (row, id) => {
		const { at, yaw, floor, land, _why, ...rest } = row, [X, Y] = GW.toRound(id, at);
		const o = { ...rest, at: [r1(X), r1(Y)], map: "L_Wildreach", land: "island" };
		if (typeof yaw === "number") o.yaw = Math.round(GW.yawToRound(id, at, yaw));
		if (typeof floor === "number") o.floor = r2(hAt(X, Y) + (floor - old(id)(at)));
		return o;
	};
	W.shrines = W.shrines || { list: [] };
	W.shrines.list = (W.shrines.list || []).filter((r) => !ours(r));
	for (const r of WORLD.shrines.list) if (ours(r) && Array.isArray(r.at)) W.shrines.list.push(place(r, r.biome));
	const MASTERS = ["morwen", "maren"];
	W.masters = (W.masters || []).filter((m) => !MASTERS.includes(m.id));
	for (const m of WORLD.masters) if (MASTERS.includes(m.id)) { const p = place(m, m.biome); W.masters.push({ id: m.id, map: "L_Wildreach", at: p.at, yaw: p.yaw, land: "island", ...(p.floor !== undefined ? { floor: p.floor } : {}) }); }
	W.biomes = W.biomes || {};
	for (const id of ["graveyard", "wasteland"]) {
		// (the Wasteland's centre was off its own island's map: its Rift Fields' middle)
		const row = WORLD.biomes[id], c = GW.toRound(id, id === "wasteland" ? [-400, 5400] : row.centre);
		W.biomes[id] = { ...row, centre: [r1(c[0]), r1(c[1])], ...(row.land ? { land: "island" } : {}) };
	}
	fs.writeFileSync(path.join(root, "Data/wildreach_world.json"), JSON.stringify(W, null, 1));
	console.log(`world file: ${W.shrines.list.filter(ours).length} graveyard and wasteland shrines, masters ${MASTERS.join(" + ")}, centres graveyard ${W.biomes.graveyard.centre} wasteland ${W.biomes.wasteland.centre}`);
}
