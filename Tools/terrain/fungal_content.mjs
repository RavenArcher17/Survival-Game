// The Fungal caverns on the round island (Raven 12-02: "Build the sky islands, Crystal caves and Fungal caverns next"):
// the Old Island's network (Data/fungal.json, Tools/terrain/fungal.mjs) moved under the Graveyard and the Corrupted
// wasteland (Tools/terrain/round_island_layout.json layers.fungal: 168-247 degrees, 1.75-4.4 km out, about 12 km2).
//   Data/wildreach_fungal.json           the same schema as fungal.json, every x/y in the island's map metres, z absolute
//                                        metres under its ground; "turn" (top level and per hall), degrees
//   Saved/RoundIsland/fungal_cuts.json   for round_ground.mjs: the dolines' and shafts' holes, the Great Doline's bowl,
//                                        the mouths (the Sea Cave's, the Long Stair's, the waking hall's), the ways
//   Data/wildreach_world.json            the shrines, Ilmari and the biome row
// How it moves (Tools/terrain/layer_map.mjs): the old west (the sea cliff, the Sea Cave) to the outline's outer edge, the
// old east (the Flue) inward to the Flue's bearing in the layout (203 degrees) but 2.1 km out (at its 2.7 km the old
// network's width would have had to squeeze to 0.7); old north to south along the arc from 222 degrees (short of the
// Great Rift, at 231) round to the Graveyard's 174. Halls whole, tubes blended into them; one height offset for all
// (-30 m: the grades as built; following the ground's depth bent them on the Spine's flank); pushed down under 6 m of rock everywhere and 12 m clear of the island's own caves,
// the Graveyard's catacombs and the Great Rift.
// Kept: everything underground; the six dolines open to the sky, the Great Doline's bowl with the Ancestor Cap and its
// spiral down, the Cloud Room's mouth, the Springcap Shaft, the Long Stair and the Sea Cave as ways in; the Ring of Caps
// with its stair and door, the breath vents, the Kneeling Titan, the Down-Stair Terraces, the Knocker Cairn. Dropped: the
// old rim's camps, drying yard, grain towers, puffball cliffs, fallen kite and paths, its surface dens (the rim's F1: the
// Graveyard and the Wasteland have their own), the Sand Falls' sieves (the Desert isn't next to it here). The Flue: its
// shaft up through the island's ground (a hole in the ground the throat's width; the wall is the Sky's scenery, WRSkyScenery2,
// up to the ground round it), its floor (the Fall Field, its shrine, the fallen champion, the breath vents), the Floating
// Shrines over it (Tools/terrain/sky_content.mjs). Added: the Spore players' waking hall (layout starts.spore, 60 m down
// under the south-west coast) and its way up.
//   node Tools/terrain/fungal_content.mjs
import fs from "fs";
import path from "path";
import { root, read, r1, r2, DEG, rot, normYaw, bearing, inPoly, limitGrade, makeLayer, exitTrench, keptGrowth, check as layerCheck } from "./layer_map.mjs";

const C = read("Data/fungal.json"), LAYOUT = read("Tools/terrain/round_island_layout.json"), WORLD = read("Data/world.json");
const CUTS_FILE = path.join(root, "Saved/RoundIsland/fungal_cuts.json");
const L = LAYOUT.layers.fungal, FLUE = LAYOUT.layers.flue.at;
const GRAVE = read("Data/wildreach_graveyard.json"), WASTE = read("Data/wildreach_wasteland.json");

// the Graveyard's catacombs and the Great Rift, kept clear of: [x, y, z0, z1, r]
const more = [];
for (const r of (GRAVE.catacombs && GRAVE.catacombs.rooms) || []) more.push([r.x, r.y, r.z - 2, r.z + (r.h || 6) + 2, Math.max(r.w || 8, r.l || 8) / 2 + 2]);
if (Array.isArray(WASTE.riftCentre)) more.push([WASTE.riftCentre[0], WASTE.riftCentre[1], -140, 600, 190]);
const OLD = { xa: -2330, xb: 0, ya: -9400, ys: C.flue.y, yb: -7740 };
// One height offset for the whole network (layer_map.mjs offset): the old rim stood ~30 m higher than the Graveyard's and the
// Wasteland's ground it lies under now; its pushes then make room where the ground is lower.
const FUNGAL_OFFSET = -30;
const LM = makeLayer({
	oldLand: "Data/lands/fungal.json", oldBin: "fungal_ground.bin", cutsFile: CUTS_FILE, halls: C.halls,
	map: { ...OLD, rA: L.r2 - 100, rB: 2100, thA: 222, thS: bearing(...FLUE), thB: L.from + 5.2 },
	offset: FUNGAL_OFFSET, blend: 25, moreExisting: more,
});
const { P, turnAt, T, zAt, hallFloor, hallMove, HALL, Gn, GnS, GnTrue, Go, GoS } = LM;

// ---- what's kept ------------------------------------------------------------------------------------------------------
const DROP_SITES = new Set(["S3", "S4", "S5", "S6"]);
const keepSite = (s) => s.kind !== "camp" && !DROP_SITES.has(s.id);
// on the old rim (its ground), not under it
const surfaceOld = (x, y, z) => z > Go(x, y) - 4;
const keptSurface = () => C.sites.filter((s) => keepSite(s) && surfaceOld(s.x, s.y, s.z));
const nearKeptSurface = (x, y, r = 80) => keptSurface().some((s) => Math.hypot(s.x - x, s.y - y) < r) || C.descents.some((d) => Math.hypot(d.x - x, d.y - y) < r) || Math.hypot(C.great.x - x, C.great.y - y) < C.great.r + 40 || Math.hypot(C.ringOfCaps.x - x, C.ringOfCaps.y - y) < C.ringOfCaps.r + 40 || Math.hypot(C.breathVents.x - x, C.breathVents.y - y) < C.breathVents.r + 40;
const OPEN_TUBES = new Set(["D5", "D2"]);
const GROWN = {};   // what this run grew from the ground (keptGrowth), written into the cuts as "ext"
const DOLINE = (h) => h.kind === "doline";

// the Great Doline: a bowl in the ground, as deep under its rim as it was
const greatDepth = (() => { const g = C.great; let t = 0, n = 0; for (let a = 0; a < 360; a += 30) { t += Go(g.x + Math.cos(a * DEG) * (g.r + 30), g.y + Math.sin(a * DEG) * (g.r + 30)); n++; } return t / n - g.floor; })();

function build() {
	const out = { _comment: "", land: "island" };
	out.turn = Math.round(turnAt((OLD.xa + OLD.xb) / 2, OLD.ys));
	// The Flue: where the old one stood (the map's own point: the caverns' east edge at the layout's bearing), its floor on the
	// same offset as the halls round it; turn: the map's rotation there (the Sky's Floating Shrines turn with it).
	{
		const f = C.flue, [X, Y] = P(f.x, f.y), t = turnAt(f.x, f.y);
		out.flue = { ...f, x: r1(X), y: r1(Y), floor: r2(zAt(f.floor, f.x, f.y)), mouthYaw: r1(((f.mouthYaw + t) % 360 + 360) % 360), turn: Math.round(t) };   // (mouthTop stays metres over the floor: the river's gap in the wall)
	}
	// the Great Doline first (its floor is where its descent and its Ancestor Cap stand)
	// (moved as the halls under it are, the Heart chamber 28 m off its middle: its spiral down (D6) and the tube from that
	// to the Silk Larders keep their places against it; the map alone put the bowl 180 m from its own stair)
	const [GX, GY] = T(C.great.x, C.great.y);
	const rimG = (() => { let t = 0, n = 0; for (let a = 0; a < 360; a += 30) { t += GnTrue(GX + Math.cos(a * DEG) * (C.great.r + 90), GY + Math.sin(a * DEG) * (C.great.r + 90)); n++; } return t / n; })();
	// (and never above its lowest rim: on the Spine's west flank the ground falls 200 m across it, and the old depth under
	// the rim's average left the floor 40 m over the downhill side, a shelf, not a pit; 30 m under the lowest rim instead,
	// the uphill side a cliff)
	const rimMin = (() => { let m = Infinity; for (let a = 0; a < 360; a += 15) m = Math.min(m, GnTrue(GX + Math.cos(a * DEG) * (C.great.r + 90), GY + Math.sin(a * DEG) * (C.great.r + 90))); return m; })();
	out.great = { ...C.great, x: r1(GX), y: r1(GY), floor: r2(Math.min(rimG - greatDepth, rimMin - 30)) };
	const inGreat = (X, Y) => Math.hypot(X - GX, Y - GY) < C.great.r;
	const groundAt = (X, Y) => (inGreat(X, Y) ? out.great.floor : GnTrue(X, Y));
	out.halls = C.halls.map((h) => {
		const m = hallMove(h), o = { ...h, x: r1(m.X), y: r1(m.Y), floor: r2(hallFloor(h)), yaw: normYaw((h.yaw || 0) + m.t), turn: Math.round(m.t) };
		if (DOLINE(h)) { o.top = r2(groundAt(m.X, m.Y) + 6); o.open = true; }
		return o;
	});
	out.tubes = C.tubes.map((t) => ({ ...t, ...(OPEN_TUBES.has(t.id) ? { open: true } : {}), pts: limitGrade(t.pts.map(([x, y, z]) => T(x, y, z)), t.kind === "stair" ? 40 : 22).map(([X, Y, Z]) => [r1(X), r1(Y), r2(Z)]) }));
	// The Sea Cave's and the Long Stair's mouths at the ground: on the old map the Sea Cave opened at the sea, here the
	// ground is ~80 m over its cave, so its tube carries on out from the cave at 16 degrees until it comes up to the ground
	// (pinning its end there made 68 degrees); the Long Stair (a stair) likewise, from where it is 3 m under the ground, at 35.
	for (const id of OPEN_TUBES) {
		const t = out.tubes.find((q) => q.id === id), o = C.tubes.find((q) => q.id === id);
		if (!t) continue;
		const depthOld = (p) => Go(p[0], p[1]) - p[2];
		// (the mouth is the end by its descent's own place: the Sea Cave's mouth was in the sea cliff's face, under its top, and
		// by depth under the old ground the Cloud Room's end looked the shallower: grown from there, its way out climbed through
		// the Cloud Room's air and dropped whoever walked in 24 m to its floor)
		const dsc = C.descents.find((d) => d.id === id), dd = (p) => Math.hypot(p[0] - dsc.x, p[1] - dsc.y);
		const end = (dsc ? dd(o.pts[0]) <= dd(o.pts.at(-1)) : depthOld(o.pts[0]) < depthOld(o.pts.at(-1))) ? 0 : t.pts.length - 1;
		// (from the mouth's end back, the part not 3 m under the ground goes: the Long Stair's top climbed 15 m over the
		// ground, its treads in the air, the old plateau's height over this lower ground)
		const pts = end === 0 ? [...t.pts].reverse() : [...t.pts];
		while (pts.length > 4 && pts.at(-1)[2] > groundAt(pts.at(-1)[0], pts.at(-1)[1]) - 3) pts.pop();
		const a = pts.at(-2), b = pts.at(-1), L0 = Math.hypot(b[0] - a[0], b[1] - a[1]) || 1;
		let dx = (b[0] - a[0]) / L0, dy = (b[1] - a[1]) / L0, [x, y, z] = b;
		// (a stair climbs at a stair's pitch, 35 degrees)
		const rise = 3 * Math.tan((t.kind === "stair" ? 35 : 16) * DEG), kept = keptGrowth(LM.PREV, id, b), from = pts.length;
		if (kept) pts.push(...kept.add.map((q) => [...q]));
		else for (let k = 0; k < 140 && z < groundAt(x, y) - 0.4; k++) { x += dx * 3; y += dy * 3; z += rise; pts.push([r1(x), r1(y), r2(Math.min(z, groundAt(x, y) - 0.4))]); }
		GROWN[id] = { anchor: [...b], add: pts.slice(from) };
		t.pts = end === 0 ? pts.reverse() : pts;
		t.mouthEnd = end === 0 ? 0 : t.pts.length - 1;
	}
	out.shafts = C.shafts.filter((s) => s.kind !== "sieve").map((s) => {
		// (by the hall it stands in or beside, not the one its way leads to: the Great Doline's spiral leads to the Silk
		// Larders 470 m off, and moving it with them put it 180 m from its doline)
		const [X, Y, Z0] = T(s.x, s.y, s.z0);
		return { ...s, x: r1(X), y: r1(Y), z0: r2(Z0), z1: r2(groundAt(X, Y)) };
	});
	out.descents = C.descents.map((d) => { const [X, Y] = T(d.x, d.y); return { ...d, x: r1(X), y: r1(Y), z: r2(groundAt(X, Y)) }; });
	const placeRow = (o, zKey = "z") => {
		const surf = typeof o[zKey] === "number" && surfaceOld(o.x, o.y, o[zKey]) && !(o.hall && HALL.has(o.hall));
		const [X, Y, Z] = T(o.x, o.y, surf ? undefined : o[zKey], o.hall && HALL.has(o.hall) ? o.hall : undefined);
		const r = { ...o, x: r1(X), y: r1(Y) };
		if (typeof o[zKey] === "number") r[zKey] = r2(surf ? groundAt(X, Y) + (o[zKey] - Go(o.x, o.y)) : Z);
		if (typeof o.yaw === "number") r.yaw = normYaw(o.yaw + turnAt(o.x, o.y));
		return r;
	};
	// (the Kneeling Titan's bowl [x, y, r] moves with it)
	out.sites = C.sites.filter(keepSite).map((s) => { const r = placeRow(s); if (Array.isArray(s.bowl)) { const [X, Y] = T(s.bowl[0], s.bowl[1]); r.bowl = [r1(X), r1(Y), s.bowl[2]]; } return r; });
	out.shrines = C.shrines.map((s) => placeRow(s));
	out.runback = C.runback.map((s) => placeRow(s));
	out.kit = C.kit.filter((k) => !k.surface || nearKeptSurface(k.x, k.y)).map((k) => placeRow(k));
	out.routes = [];
	const keptKit = new Set(out.kit.map((k) => k.id)), keptSites = new Set(out.sites.map((s) => s.id));
	const keptOf = (of) => !of || HALL.has(of) || keptKit.has(of) || keptSites.has(of);
	out.resources = Object.fromEntries(Object.entries(C.resources).map(([k, rows]) => [k, rows.filter(([x, y, z, of]) => keptOf(of) && (!surfaceOld(x, y, z) || nearKeptSurface(x, y))).map(([x, y, z, of]) => { const r = placeRow({ x, y, z, hall: HALL.has(of) ? of : undefined }); return [r.x, r.y, r.z, of]; })]));
	// (a cloud that was under the old ground stays under the new: the Great Doline's spiral ledges hung theirs down its shaft
	// from under its old floor, and with the floor 100 m lower the top one floated 45 m over it: all of it, its radius too)
	out.clouds = C.clouds.filter((c) => keptOf(c.of) && (!surfaceOld(c.x, c.y, c.z) || nearKeptSurface(c.x, c.y))).map((c) => ({ c, r: placeRow(c) })).filter(({ c, r }) => surfaceOld(c.x, c.y, c.z) || r.z < groundAt(r.x, r.y) - 2 - (r.r || 0)).map(({ r }) => r);
	out.lines = C.lines.map((l) => placeRow(l, "floor")).map((l, i) => ({ ...l, roof: r2(l.floor + (C.lines[i].roof - C.lines[i].floor)) }));
	out.springcaps = C.springcaps.map((s) => placeRow(s));
	out.capfalls = C.capfalls.map((c, i) => { const r = placeRow(c); r.roof = r2(r.z + (c.roof - c.z)); return r; });
	out.foul = C.foul.map((f) => placeRow(f));
	out.vents = C.vents.map((v) => placeRow(v));
	out.water = C.water.map((w) => { const [X, Y, Z] = T(w.x, w.y, w.top, w.hall && HALL.has(w.hall) ? w.hall : undefined); return { ...w, x: r1(X), y: r1(Y), top: r2(Z), bottom: r2(Z + (w.bottom - w.top)), yaw: normYaw((w.yaw || 0) + turnAt(w.x, w.y)) }; });
	out.dens = C.dens.filter((d) => d.zone !== "F1").map((d) => placeRow(d));
	out.denTables = C.denTables;
	out.secrets = C.secrets.map((s) => placeRow(s));
	out.sieves = [];
	{ const [X, Y] = P(C.ringOfCaps.x, C.ringOfCaps.y); out.ringOfCaps = { ...C.ringOfCaps, x: r1(X), y: r1(Y) }; }
	{ const [X, Y] = P(C.breathVents.x, C.breathVents.y); out.breathVents = { ...C.breathVents, x: r1(X), y: r1(Y) }; }
	{ const s = out.shafts.find((q) => q.id === "cloud_mouth"); out.cloudMouth = { ...C.cloudMouth, x: s.x, y: s.y }; }
	// the arenas: every point in them moved with their hall (the Weaver's route through the map)
	const walk = (v, hall) => {
		if (Array.isArray(v)) {
			if (v.length >= 2 && v.length <= 3 && v.every((q) => typeof q === "number")) { const [X, Y, Z] = T(v[0], v[1], v[2], hall); return v.length === 3 ? [r1(X), r1(Y), r2(Z)] : [r1(X), r1(Y)]; }
			return v.map((q) => walk(q, hall));
		}
		if (v && typeof v === "object") {
			const o = {};
			for (const [k, q] of Object.entries(v)) o[k] = k === "x" || k === "y" || k === "z" || k === "edges" ? q : walk(q, hall);   // edges: index pairs, not points
			if (typeof v.x === "number" && typeof v.y === "number") { const [X, Y, Z] = T(v.x, v.y, typeof v.z === "number" ? v.z : undefined, hall); o.x = r1(X); o.y = r1(Y); if (typeof v.z === "number") o.z = r2(Z); }
			return o;
		}
		return v;
	};
	out.arenas = Object.fromEntries(Object.entries(C.arenas).map(([id, a]) => [id, walk(a, a.hall && HALL.has(a.hall) ? a.hall : undefined)]));
	// lore at a dropped site: the nearest kept cave site
	out.lore = C.lore.map((l) => {
		if (!l.site || keptSites.has(l.site)) return l;
		const old = C.sites.find((s) => s.id === l.site);
		const near = C.sites.filter((s) => keepSite(s) && !surfaceOld(s.x, s.y, s.z)).sort((a, b) => Math.hypot(a.x - old.x, a.y - old.y) - Math.hypot(b.x - old.x, b.y - old.y))[0];
		return { ...l, site: near ? near.id : l.site, movedFrom: l.site };
	});
	return { out };
}

const check = (out) => layerCheck(LM, out, { cover: 6, gap: 12, exempt: new Set(OPEN_TUBES) });
let res = build(), dips = check(res.out), pass = 0;
while (dips.length && pass < 8) { for (const d of dips) LM.extras.push([d[0], d[1], d[2], d[3] + 60]); res = build(); dips = check(res.out); pass++; }
const { out } = res;
out._comment = "Generated by Tools/terrain/fungal_content.mjs from Data/fungal.json (edit the scripts, not this file): the Fungal caverns under the round island's Graveyard and Corrupted wasteland (L_Wildreach), the same schema, every x/y in the map's metres, z absolute metres under its ground; turn (top level and per hall): the map's rotation there, degrees; flue: the shaft up to the Sky's Floating Shrines (x, y, floor, r; turn: the map's rotation there). " + (C._comment || "");

// ---- the Spore players' waking hall: a shallow cavern 60 m down under the south-west coast, and its way up -----------
{
	const S = LAYOUT.layers.starts.spore, [X, Y] = S.at, g = GnTrue(X, Y), floor = r2(g - (S.depth || 60));
	out.halls.push({ id: "SS", kind: "hall", zone: "F2", name: "the Waking Hollow", x: X, y: Y, floor, rx: 18, ry: 14, h: 12, yaw: normYaw(bearing(X, Y)), light: "glow", turn: 0, start: "spore" });
	// (the mouth the first run chose keeps its place: its trench is cut into the ground the next run measures)
	let best = null;
	const kept = LM.PREV && Array.isArray(LM.PREV.mouth) && LM.PREV.mouth.length >= 3 && Math.hypot(LM.PREV.mouth[0] - X, LM.PREV.mouth[1] - Y) < 400 ? LM.PREV.mouth : null;
	if (kept) best = { MX: kept[0], MY: kept[1], gm: kept[2], score: 0, a: Math.round(Math.atan2(kept[1] - Y, kept[0] - X) / DEG) };
	if (!best) for (let a = 0; a < 360; a += 10) for (const d of [220, 260, 300]) {
		const MX = X + Math.cos(a * DEG) * d, MY = Y + Math.sin(a * DEG) * d, gm = Gn(MX, MY);
		if (gm < 4) continue;
		const sl = Math.hypot(Gn(MX + 4, MY) - Gn(MX - 4, MY), Gn(MX, MY + 4) - Gn(MX, MY - 4)) / 8;
		const score = sl * 40 + Math.abs(gm - floor - d * 0.2);
		if (!best || score < best.score) best = { MX, MY, gm, score, a };
	}
	const pts = [];
	for (let i = 0; i <= 60; i++) { const t = i / 60, w = Math.sin(t * Math.PI) * 18; pts.push([r1(X + (best.MX - X) * t - Math.sin(best.a * DEG) * w), r1(Y + (best.MY - Y) * t + Math.cos(best.a * DEG) * w), r2(floor + (best.gm - 0.5 - floor) * (t * t * (3 - 2 * t)))]); }
	out.tubes.push({ id: "SS-out", kind: "tube", zone: "F2", r: 4.5, river: false, sealed: false, mole: false, street: false, landings: false, flue: false, pts, open: true });
	out.sites.push({ id: "SS", kind: "start", name: "the Waking Hollow", x: X, y: Y, z: floor, yaw: 0, hall: "SS" });
	out.start = { biome: "fungal", at: [X, Y], floor, mouth: [r1(best.MX), r1(best.MY), r2(best.gm)] };
}

fs.writeFileSync(path.join(root, "Data/wildreach_fungal.json"), JSON.stringify(out));
// the cuts for round_ground.mjs
{
	const holes = [];
	for (const h of out.halls) if (h.open) holes.push([h.x, h.y, Math.max(h.rx, h.ry), "doline " + h.id]);
	for (const s of out.shafts) holes.push([s.x, s.y, s.r || 3, s.kind + " " + s.id]);
	// (the Sea Cave's and the Long Stair's mouths: their trenches open them, round_ground.mjs's ramp; nothing hidden there)
	// the Flue's throat (the old land hid its samples 8 m past the wall too: the wall stands in the hole's edge)
	holes.push([out.flue.x, out.flue.y, out.flue.r + 8, "flue"]);
	const ways = [];
	for (const h of out.halls) ways.push([h.x, h.y, h.x + 0.1, h.y, Math.max(h.rx, h.ry) + 6]);
	for (const t of out.tubes) for (let i = 1; i < t.pts.length; i += 3) { const a = t.pts[i - 1], b = t.pts[Math.min(t.pts.length - 1, i + 2)]; ways.push([a[0], a[1], b[0], b[1], (t.r || (t.w || 6) / 2) + 3]); }
	for (const s of out.shafts) ways.push([s.x, s.y, s.x + 0.1, s.y, (s.r || 2) + 3]);
	ways.push([out.flue.x, out.flue.y, out.flue.x + 0.1, out.flue.y, out.flue.r + 3]);
	fs.mkdirSync(path.dirname(CUTS_FILE), { recursive: true });
	fs.writeFileSync(CUTS_FILE, JSON.stringify({ _comment: "Generated by Tools/terrain/fungal_content.mjs for round_ground.mjs: the Fungal caverns' cuts in the island's ground (map metres): holes [x, y, r, what], ramp: the waking hall's way out's last stretch [x, y, z, 9] (a trench open where within 9 m of the ground), bowls [x, y, r, floor] (the Great Doline), mouth: the waking hall's way out, ways [x1, y1, x2, y2, r] (underground: no rescue)", ext: GROWN, holes, ramp: [...exitTrench(out.tubes.find((t) => t.id === "SS-out")), ...[...OPEN_TUBES].flatMap((id) => { const t = out.tubes.find((q) => q.id === id); return t ? exitTrench(t, t.mouthEnd === 0 ? 0 : undefined) : []; })], bowls: [[out.great.x, out.great.y, out.great.r, out.great.floor]], mouth: out.start.mouth, start: { tag: "fungal", at: out.start.at, floor: out.start.floor, yaw: Math.round(Math.atan2(out.start.mouth[1] - out.start.at[1], out.start.mouth[0] - out.start.at[0]) * 180 / Math.PI) }, ways: ways.map((w) => w.map((v) => r1(v))) }));
}

// ---- the map's world file: the shrines, Ilmari, the biome row ------------------------------
{
	const W = read("Data/wildreach_world.json");
	const mine = (row) => row && row.biome === "fungal";
	const place = (row) => {
		const { at, yaw, floor, land, _why, ...rest } = row;
		const s = out.shrines.find((q) => q.id === row.id);
		const p = s || (() => { const r = placeRowStatic({ x: at[0], y: at[1], z: floor ?? Go(at[0], at[1]) }); return r; })();
		const o = { ...rest, at: [r1(p.x), r1(p.y)], map: "L_Wildreach", land: "island" };
		if (typeof yaw === "number") o.yaw = normYaw(yaw + turnAt(at[0], at[1]));
		if (typeof p.z === "number" && p.z < GnTrue(p.x, p.y) - 3) o.floor = r2(p.z);
		return o;
	};
	const placeRowStatic = (o) => { const surf = surfaceOld(o.x, o.y, o.z); const [X, Y, Z] = T(o.x, o.y, surf ? undefined : o.z); return { x: X, y: Y, z: surf ? GnTrue(X, Y) : Z }; };
	W.shrines = W.shrines || { list: [] };
	W.shrines.list = (W.shrines.list || []).filter((r) => !mine(r));
	for (const r of WORLD.shrines.list) if (mine(r) && Array.isArray(r.at)) W.shrines.list.push(place(r));
	W.masters = (W.masters || []).filter((m) => m.id !== "ilmari");
	// (her quests' map marks, world.json quests.ilmari "mark" on the Old Island: the place each marks, by its site, where
	// it stands here; one per quest, null for a quest with none. Missing till 12-08: the map showed nothing for them.)
	const MARK_SITE = { cold_light: "C5" };
	const marks = (WORLD.quests && WORLD.quests.ilmari || []).map((q) => {
		if (!q.mark) return null;
		const s = out.sites.find((t) => t.id === MARK_SITE[q.id]);
		if (!s) throw new Error(`ilmari's mark for ${q.id}: no site ${MARK_SITE[q.id]} here`);
		return [r1(s.x), r1(s.y), r1(s.z)];
	});
	for (const m of WORLD.masters) if (m.id === "ilmari") { const p = place(m); W.masters.push({ id: m.id, map: "L_Wildreach", at: p.at, yaw: p.yaw, land: "island", ...(p.floor !== undefined ? { floor: p.floor } : {}), marks }); }
	W.biomes = W.biomes || {};
	W.biomes.fungal = { ...WORLD.biomes.fungal, centre: [out.great.x, out.great.y], land: "island" };
	fs.writeFileSync(path.join(root, "Data/wildreach_world.json"), JSON.stringify(W, null, 1));
}

// ---- report -----------------------------------------------------------------------------------------------------------
{
	const pts = [...out.halls.map((h) => [h.x, h.y]), ...out.tubes.flatMap((t) => t.pts)];
	const zs = out.halls.map((h) => h.floor);
	const tubeLen = out.tubes.reduce((t, q) => t + q.pts.slice(1).reduce((a, p, i) => a + Math.hypot(p[0] - q.pts[i][0], p[1] - q.pts[i][1]), 0), 0);
	const inside = pts.filter((p) => inPoly(p, L.outline)).length / pts.length;
	let steep = [];
	// (grades over 3 m stretches: where blended points bunch up a 0.3 m step read 30 degrees)
	const grade3 = (pts) => { let mx = 0; for (let i = 0; i < pts.length; i++) { let j = i, d = 0; while (j + 1 < pts.length && d < 3) { d += Math.hypot(pts[j + 1][0] - pts[j][0], pts[j + 1][1] - pts[j][1]); j++; } if (d >= 2.5) mx = Math.max(mx, Math.abs(pts[j][2] - pts[i][2]) / d); } return mx; };
	const OLDG = new Map(C.tubes.map((q) => [q.id, grade3(q.pts)]));
	for (const t of out.tubes) { const g = grade3(t.pts), og = OLDG.get(t.id) ?? 0; if (g > 0.45 && t.kind !== "stair" && g > og + 0.1) steep.push(t.id + " " + (Math.atan(g) / DEG).toFixed(0) + " (was " + (Math.atan(og) / DEG).toFixed(0) + ")"); }
	console.log(`fungal: ${out.halls.length} halls, ${out.tubes.length} tubes (${(tubeLen / 1000).toFixed(1)} km), ${out.shafts.length} shafts, ${out.sites.length} sites, ${out.shrines.length} shrines, ${out.dens.length} dens, turn ${out.turn}; ${(inside * 100).toFixed(0)}% inside the outline; floors ${Math.min(...zs).toFixed(0)}..${Math.max(...zs).toFixed(0)} m; push passes ${pass}, ${LM.extras.length} dips, ${dips.length} still short: ${dips.slice(0, 6).map((d) => d[4] + " " + d[2].toFixed(1)).join(", ")}; steep: ${steep.join(", ") || "none"}`);
	console.log(`fungal: the Great Doline at ${out.great.x},${out.great.y} floor ${out.great.floor} (${greatDepth.toFixed(1)} m under its rim's average at most, 30 m under its lowest); start hall at ${out.start.at} floor ${out.start.floor}, mouth ${out.start.mouth}`);
}
