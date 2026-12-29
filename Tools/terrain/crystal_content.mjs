// The Crystal caves on the round island (Raven 12-02: "Build the sky islands, Crystal caves and Fungal caverns next"):
// the Old Island's network (Data/crystal.json, Tools/terrain/crystal.mjs) moved under the Forest and the Frozen tundra
// (Tools/terrain/round_island_layout.json layers.crystal: 22.6-108.4 degrees, 1.75-3.6 km out, about 8 km2).
//   Data/wildreach_crystal.json           the same schema as crystal.json, every x/y in the island's map metres, z
//                                         absolute metres under the island's ground; "turn" (top level, and per hall):
//                                         the map's rotation there, degrees (what was laid at world angles adds it)
//   Saved/RoundIsland/crystal_cuts.json   for round_ground.mjs: the Severance's gorge (its line, floor and width), the
//                                         holes over the descents, the Organ's vents and the light shafts, and the
//                                         underground ways (no rescue)
//   Data/wildreach_world.json             the five shrines, Saga Venn and the biome row
// How it moves:
//   - Across the outline: the old west (the Severance, the Spine's deep halls) to its outer edge, the plateau's east (the
//     shallow geodes) inward toward the meadow; old north to south along the arc from the Tundra's side (104 deg) round
//     to the Forest's (30 deg), with the Severance's line at the layout's spot (75 deg). A turn, never a mirror (the
//     prism ring, the spiral stairs and the Vault's rooms keep their hand).
//   - Each hall moves whole (its size, shape and everything in it, turned by the map's rotation at it); the tubes between
//     follow the map point by point, blending into each hall's own move within 25 m of it, so they still meet.
//   - Heights: each point keeps its depth under the old ground (smoothed over ~400 m), measured from the island's ground
//     (smoothed alike), the deepest compressed (past 80 m, 0.6 a metre); then pushed down wherever the rock over it would
//     be thinner than 6 m, or it would come within 12 m of a cave already under the Forest or the Tundra.
//   - Kept: everything underground; the descents, the Organ's vents and the light shafts as ways in from the ground; the
//     Prism Crown over the Prism Hall; the Severance's gorge, its shrine and the Hollowed Giantess. Dropped: what only the
//     old plateau had (its camps, wreck, split geode, wax fields, runs, chime garden, watch-cairns, roads, surface chimes
//     and kit, domes, vista and pool); their lore goes to the nearest cave site. Added: the Arcane players' waking hall
//     (layout starts.arcane, 60 m down under the north-east coast) and its way up to the ground.
//   node Tools/terrain/crystal_content.mjs
import fs from "fs";
import path from "path";
import { root, read, r1, r2, DEG, rot, normYaw, bearing, inPoly, limitGrade, makeLayer, exitTrench, keptGrowth, check as layerCheck } from "./layer_map.mjs";
const GROWN = {};   // what this run grew from the ground (keptGrowth), written into the cuts as "ext"

const C = read("Data/crystal.json"), LAYOUT = read("Tools/terrain/round_island_layout.json"), WORLD = read("Data/world.json");
const CUTS_FILE = path.join(root, "Saved/RoundIsland/crystal_cuts.json");

// ---- the map: old (x, y) to the island's (X, Y) (Tools/terrain/layer_map.mjs) --------------------------------------
const L = LAYOUT.layers.crystal, SEV = LAYOUT.layers.severance.at;
const OLD = { xa: 1400, xb: 2340, ya: 4700, ys: (C.gorge.y0 + C.gorge.y1) / 2, yb: 6260 };
const LM = makeLayer({
	oldLand: "Data/lands/crystal.json", oldBin: "crystal_ground.bin", cutsFile: CUTS_FILE, halls: C.halls,
	map: { ...OLD, rA: Math.hypot(...SEV), rB: L.r1 + 200, thA: L.to - 4.4, thS: bearing(...SEV), thB: L.from + 7.4 },
	compressFrom: 80, compressK: 0.6, blend: 25,
});
const { P, turnAt, T, zAt, hallFloor, hallMove, HALL, Gn, GnS, GnTrue, GoS, ISLAND } = LM;
const EXTRA = LM.extras;

// ---- what's kept ------------------------------------------------------------------------------------------------------
const SURFACE_SITES = new Set(["K1", "K2", "K3", "L3", "S1", "S2", "S3", "S4", "S5", "S6"]);
const keepSite = (s) => !SURFACE_SITES.has(s.id);

// ---- build: everything moved, then checked and pushed down until it fits ------------------------------------------
function build() {
	const out = { _comment: "", land: "island", turn: 0 };
	const g = { x: (OLD.xa + OLD.xb) / 2, y: OLD.ys };
	out.turn = Math.round(turnAt(g.x, g.y));
	out.frame = { x0: -6600, y0: -6600, x1: 6600, y1: 6600, step: 4 };
	// (a geode's keystone chime moves with its hall)
	out.halls = C.halls.map((h) => { const m = hallMove(h); return { ...h, x: r1(m.X), y: r1(m.Y), floor: r2(hallFloor(h)), yaw: normYaw((h.yaw || 0) + m.t), turn: Math.round(m.t), ...(Array.isArray(h.keystone) ? { keystone: T(h.keystone[0], h.keystone[1], h.keystone[2], h.id).map(r2) } : {}) }; });
	out.tubes = C.tubes.map((t) => ({ ...t, pts: limitGrade(t.pts.map(([x, y, z]) => T(x, y, z)), t.kind === "ramp" ? 26 : 22).map(([X, Y, Z]) => [r1(X), r1(Y), r2(Z)]) }));
	// The rind ramp (D3) came up to the old plateau's ground; here the ground is ~55 m over its top. It carries on the way it
	// was going, rising at 16 degrees, until it comes out (as the Fungal caverns' Sea Cave does); its last stretch is a
	// trench (the cuts' ramp).
	{
		const t = out.tubes.find((q) => q.kind === "ramp");
		if (t) {
			const a = t.pts[1], b = t.pts[0], L0 = Math.hypot(b[0] - a[0], b[1] - a[1]) || 1, dx = (b[0] - a[0]) / L0, dy = (b[1] - a[1]) / L0;
			let [x, y, z] = b;
			const kept = keptGrowth(LM.PREV, t.id, b), add = kept ? kept.add.map((q) => [...q]) : [];
			if (!kept) for (let k = 0; k < 200 && z < GnTrue(x, y) - 0.4; k++) { x += dx * 3; y += dy * 3; z += 3 * Math.tan(16 * DEG); add.push([r1(x), r1(y), r2(Math.min(z, GnTrue(x, y) - 0.4))]); }
			GROWN[t.id] = { anchor: [...b], add: add.map((q) => [...q]) };
			t.pts = [...add.reverse(), ...t.pts];
		}
	}
	out.shafts = C.shafts.map((s) => {
		const [X, Y, Z0] = T(s.x, s.y, s.z0, s.hall || undefined);
		const top = s.kind === "descent" || s.kind === "vent" || s.kind === "light" ? GnTrue(X, Y) - (s.kind === "light" ? 1.2 : 0) : T(s.x, s.y, s.z1, s.hall || undefined)[2];
		return { ...s, x: r1(X), y: r1(Y), z0: r2(Z0), z1: r2(top) };
	});
	out.descents = C.descents.map((d) => { const [X, Y] = T(d.x, d.y, undefined, d.hall); return { ...d, x: r1(X), y: r1(Y), z: r2(GnTrue(X, Y)) }; });
	out.vents = C.vents.map((v) => { const [X, Y] = T(v.x, v.y); return { ...v, x: r1(X), y: r1(Y), z: r2(GnTrue(X, Y)) }; });
	out.domes = [];
	out.pool = null;
	out.vista = null;
	const placeRow = (o, zKey = "z") => { const [X, Y, Z] = T(o.x, o.y, o[zKey], o.hall || undefined); const r = { ...o, x: r1(X), y: r1(Y) }; if (typeof o[zKey] === "number") r[zKey] = r2(Z); if (typeof o.yaw === "number") r.yaw = normYaw(o.yaw + turnAt(o.x, o.y)); return r; };
	// (the Prism Crown's spires move with their site: as the light shafts round it do)
	out.sites = C.sites.filter(keepSite).map((s) => { const r = placeRow(s); if (Array.isArray(s.spires)) r.spires = s.spires.map((q) => placeRow(q)); return r; });
	out.shrines = C.shrines.map((s) => placeRow(s));
	out.runback = C.runback.map((s) => placeRow(s));
	out.kit = C.kit.filter((k) => !k.surface).map((k) => placeRow(k));
	out.roads = [];
	out.chimes = C.chimes.filter((c) => !c.surface).map((c) => placeRow(c));
	out.chandeliers = C.chandeliers.map((c) => { const r = placeRow(c, "floor"); r.top = r2(r.floor + (c.top - c.floor)); return r; });
	out.pools = C.pools.map((p) => placeRow(p));
	out.beams = C.beams.map((b) => ({ ...b, a: T(...b.a, b.hall).map(r2), b: T(...b.b, b.hall).map(r2) }));
	out.thin = C.thin.map((t) => placeRow(t));
	out.wards = C.wards.map((w) => { const r = placeRow(w); if (Array.isArray(w.key)) r.key = T(...w.key).map(r2); return r; });
	out.resources = Object.fromEntries(Object.entries(C.resources).map(([k, rows]) => [k, rows.filter(([x, y, z, of]) => (of && HALL.has(of)) || z < GoS(x, y) - 4).map(([x, y, z, of]) => { const [X, Y, Z] = T(x, y, z, of && HALL.has(of) ? of : undefined); return [r1(X), r1(Y), r2(Z), of]; })]));
	// lore at a dropped site: the nearest kept cave site
	const kept = out.sites.filter((s) => !s.surface);
	out.lore = C.lore.map((l) => {
		if (!l.site || keepSite({ id: l.site })) return l;
		const old = C.sites.find((s) => s.id === l.site);
		const near = C.sites.filter((s) => keepSite(s) && /^[HV]/.test(s.id)).sort((a, b) => Math.hypot(a.x - old.x, a.y - old.y) - Math.hypot(b.x - old.x, b.y - old.y))[0];
		return { ...l, site: near ? near.id : l.site, movedFrom: l.site };
	});
	// the Severance's gorge, laid from the gate: on the old map the gate passage left the gorge's north wall foot (36 m
	// off its middle line) into the Severance Gate (W1); the map's stretch across the gorge (2.6) would leave its line 160 m
	// off the gate. So: from the layout's Severance spot on the Forest-Tundra border (its outer end, at the ground) down to
	// the middle of the gorge's floor in front of the gate's mouth, then on as a valley up to its head 350 m beyond. The
	// floor: down from the ground over the way in, level at the gate's floor for 50 m either side of the gate, up to the
	// ground at the head.
	const gate = out.tubes.find((t) => t.id === "gate"), w1 = out.halls.find((h) => h.id === "W1");
	const G0 = gate.pts[0], gateFloor = G0[2], half = 18;
	const inL = Math.hypot(w1.x - G0[0], w1.y - G0[1]) || 1, inX = (w1.x - G0[0]) / inL, inY = (w1.y - G0[1]) / inL;
	const Q = [G0[0] - inX * (half + 3), G0[1] - inY * (half + 3)];
	const A = SEV, AL = Math.hypot(Q[0] - A[0], Q[1] - A[1]), ux = (Q[0] - A[0]) / AL, uy = (Q[1] - A[1]) / AL;
	const headL = 350, total = AL + headL;
	const top0 = GnS(A[0], A[1]), topN = GnS(Q[0] + ux * headL, Q[1] + uy * headL);
	const ss = (t) => { t = Math.max(0, Math.min(1, t)); return t * t * (3 - 2 * t); };
	const floorAt = (d) => (d < AL - 50 ? top0 + (gateFloor - top0) * ss(d / (AL - 50)) : d <= AL + 50 ? gateFloor : gateFloor + (topN - gateFloor) * ss((d - AL - 50) / (headL - 50)));
	const pts = [];
	for (let d = 0; d <= total + 0.1; d += 10) pts.push([A[0] + ux * d, A[1] + uy * d, floorAt(d)]);
	const gorge = { pts: pts.map(([X, Y, Z]) => [r1(X), r1(Y), r2(Z)]), half, wallOut: 30, gate: [r1(G0[0]), r1(G0[1])] };
	out.gorge = { ...C.gorge, line: gorge.pts };
	return { out, gorge };
}

// the checks (layer_map.mjs): rock over every shape (6 m, measured from the gorge's floor under it), room from the caves
// already there (12 m); the gate, the Severance's door and the gate hall (at the gorge), the rind ramp (open) left out
function check(out, gorge) {
	const gorgeFloorAt = (X, Y) => { if (!gorge) return Infinity; let best = Infinity; const g = gorge.pts; for (let i = 1; i < g.length; i++) { const [ax, ay, az] = g[i - 1], [bx, by, bz] = g[i], L2 = (bx - ax) ** 2 + (by - ay) ** 2 || 1, t = Math.max(0, Math.min(1, ((X - ax) * (bx - ax) + (Y - ay) * (by - ay)) / L2)); if (Math.hypot(X - ax - t * (bx - ax), Y - ay - t * (by - ay)) < gorge.half + gorge.wallOut) best = Math.min(best, az + (bz - az) * t); } return best; };
	return layerCheck(LM, out, { cover: 6, gap: 12, exempt: new Set(["gate", "severance_door", "D3", "W1"]), floorAt: gorgeFloorAt });
}

let res = build(), dips = check(res.out, res.gorge), pass = 0;
while (dips.length && pass < 8) {
	for (const d of dips) EXTRA.push([d[0], d[1], d[2], d[3] + 60]);
	res = build(); dips = check(res.out, res.gorge); pass++;
}
const { out, gorge } = res;
out._comment = "Generated by Tools/terrain/crystal_content.mjs from Data/crystal.json (edit the scripts, not this file): the Crystal caves under the round island's Forest and Frozen tundra (L_Wildreach), the same schema, every x/y in the map's metres, z absolute metres under its ground; turn (top level and per hall): the map's rotation there, degrees. " + (C._comment || "");

// ---- the Arcane players' waking hall: a shallow geode 60 m down under the north-east coast and its way up ------------
{
	const S = LAYOUT.layers.starts.arcane, [X, Y] = S.at, g = GnTrue(X, Y), floor = r2(g - (S.depth || 60));
	out.halls.push({ id: "AS", kind: "geode", zone: "C2", name: "the Waking Geode", x: X, y: Y, floor, rx: 16, ry: 13, h: 14, yaw: normYaw(bearing(X, Y)), cup: false, alcove: false, site: "", shrine: "", arena: "", lair: "", gallery: "", landmark: "", lake: false, keystone: null, turn: 0, start: "arcane" });
	// up to the ground: a winding tube to the nearest gentle ground about 250 m off, rising 1 in 5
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
	const n = 60;
	for (let i = 0; i <= n; i++) {
		const t = i / n, w = Math.sin(t * Math.PI) * 18;
		const px = X + (best.MX - X) * t - Math.sin(best.a * DEG) * w, py = Y + (best.MY - Y) * t + Math.cos(best.a * DEG) * w;
		pts.push([r1(px), r1(py), r2(floor + (best.gm - 0.5 - floor) * (t * t * (3 - 2 * t)))]);
	}
	out.tubes.push({ id: "AS-out", kind: "tube", zone: "C2", r: 4.2, w: 0, h: 0, benches: false, blend: "", door: "", descent: "", gallery: "", pts });
	out.sites.push({ id: "AS", kind: "start", name: "the Waking Geode", x: X, y: Y, z: floor, yaw: 0, hall: "AS" });
	out.start = { biome: "crystal", at: [X, Y], floor, mouth: [r1(best.MX), r1(best.MY), r2(best.gm)] };
	// Its own crystal, as every geode has (the Hall of the Geode Shrine's six resonant growths, its dust, its outcrop): four
	// growths and two drifts of dust round its sides, the outcrop at the end away from the way out; the camp's stations
	// keep its middle.
	const yawR = normYaw(bearing(X, Y)) * DEG, at = (u, v) => [r1(X + Math.cos(yawR) * u * 16 - Math.sin(yawR) * v * 13), r1(Y + Math.sin(yawR) * u * 16 + Math.cos(yawR) * v * 13)];
	const away = Math.cos(yawR) * (best.MX - X) + Math.sin(yawR) * (best.MY - Y) > 0 ? -1 : 1;
	for (const [u, v] of [[-0.55, 0.55], [0.55, 0.55], [-0.55, -0.55], [0.55, -0.55]]) out.resources.resonant.push([...at(u, v), floor, "AS"]);
	for (const v of [0.7, -0.7]) out.resources.dust.push([...at(0.1 * away, v), floor, "AS"]);
	const [ox, oy] = at(0.72 * away, 0);
	out.kit.push({ id: "k_resonant_outcrop_AS", kind: "resonant_outcrop", x: ox, y: oy, z: floor, hall: "AS", cave: true });
}

fs.writeFileSync(path.join(root, "Data/wildreach_crystal.json"), JSON.stringify(out));
// the cuts for round_ground.mjs
{
	const holes = [];
	for (const d of out.descents) { const s = out.shafts.find((q) => q.id === d.id); holes.push([d.x, d.y, s ? s.r : d.r, "descent " + d.id]); }
	for (const v of out.vents) holes.push([v.x, v.y, v.r, "vent " + v.id]);
	for (const s of out.shafts) if (s.kind === "light") holes.push([s.x, s.y, s.r || 1.5, "light " + s.id]);
	const ramp = out.tubes.find((t) => t.kind === "ramp");
	const ways = [];
	for (const h of out.halls) ways.push([h.x, h.y, h.x + 0.1, h.y, Math.max(h.rx, h.ry) + 6]);
	for (const t of out.tubes) for (let i = 1; i < t.pts.length; i += 3) { const a = t.pts[i - 1], b = t.pts[Math.min(t.pts.length - 1, i + 2)]; ways.push([a[0], a[1], b[0], b[1], (t.r || 4) + 3]); }
	for (const s of out.shafts) ways.push([s.x, s.y, s.x + 0.1, s.y, (s.r || 2) + 3]);
	ways.push(...gorge.pts.slice(1).map((p, i) => [gorge.pts[i][0], gorge.pts[i][1], p[0], p[1], gorge.half + 4]));
	fs.mkdirSync(path.dirname(CUTS_FILE), { recursive: true });
	fs.writeFileSync(CUTS_FILE, JSON.stringify({ _comment: "Generated by Tools/terrain/crystal_content.mjs for round_ground.mjs: the Crystal caves' cuts in the island's ground (map metres): gorge {pts [x, y, floor], half (floor's half width), wallOut (how far its walls reach)}, holes [x, y, r, what], ramp: the ways out's last stretches [x, y, z, open] (the waking hall's, the rind ramp's, the gate's: trenches cut in the ground where the floor is within open m of it, their portals hidden), ways [x1, y1, x2, y2, r] (underground: no rescue), mouth: the waking hall's way out", gorge, holes, // (the rind ramp's own points no longer: its last stretch is a trench like the others, cut in the ground)
		ext: GROWN, ramp: [...exitTrench(out.tubes.find((t) => t.id === "AS-out")), ...(ramp ? exitTrench(ramp, 0) : []),
		// (the gate's passage leaves the gorge 3 m into its wall: open where it is within 12 m of the ground, a notch for its mouth)
		...out.tubes.find((t) => t.id === "gate").pts.map((p) => [p[0], p[1], p[2], 12])], mouth: out.start.mouth, start: { tag: "crystal", at: out.start.at, floor: out.start.floor, yaw: Math.round(Math.atan2(out.start.mouth[1] - out.start.at[1], out.start.mouth[0] - out.start.at[0]) * 180 / Math.PI) }, ways: ways.map((w) => w.map((v) => (typeof v === "number" ? r1(v) : v))) }));
}

// ---- the map's world file: the five shrines, Saga Venn, the biome row ------------------------------------------------
{
	const W = read("Data/wildreach_world.json");
	const mine = (row) => row && row.biome === "crystal";
	const place = (row) => {
		const { at, yaw, floor, land, _why, ...rest } = row;
		// a shrine in a hall: where the content row put it (the shrine's own row is the same place)
		const s = out.shrines.find((q) => q.id === row.id) || (row.id === "saga_venn" ? (() => { const [X, Y, Z] = T(at[0], at[1], floor, "W2"); return { x: X, y: Y, z: Z }; })() : null);
		const [X, Y] = s ? [s.x, s.y] : T(at[0], at[1]);
		const o = { ...rest, at: [r1(X), r1(Y)], map: "L_Wildreach", land: "island" };
		if (typeof yaw === "number") o.yaw = normYaw(yaw + turnAt(at[0], at[1]));
		// (the Severance Shrine stands on the open ground by the caged Giantess: with the old gorge's floor it was built 105 m under it)
		if (!(s && s.cage) && (typeof floor === "number" || (s && typeof s.z === "number" && s.z < GnTrue(X, Y) - 3))) o.floor = r2(s && typeof s.z === "number" ? s.z : T(at[0], at[1], floor)[2]);
		return o;
	};
	W.shrines = W.shrines || { list: [] };
	W.shrines.list = (W.shrines.list || []).filter((r) => !mine(r));
	for (const r of WORLD.shrines.list) if (mine(r) && Array.isArray(r.at)) W.shrines.list.push(place(r));
	W.masters = (W.masters || []).filter((m) => m.id !== "saga_venn");
	for (const m of WORLD.masters) if (m.id === "saga_venn") { const p = place(m); W.masters.push({ id: m.id, map: "L_Wildreach", at: p.at, yaw: p.yaw, land: "island", ...(p.floor !== undefined ? { floor: p.floor } : {}) }); }
	W.biomes = W.biomes || {};
	{ const row = WORLD.biomes.crystal, h = out.halls.find((q) => q.id === "W5"); W.biomes.crystal = { ...row, centre: [h.x, h.y], land: "island" }; }
	fs.writeFileSync(path.join(root, "Data/wildreach_world.json"), JSON.stringify(W, null, 1));
}

// ---- report -----------------------------------------------------------------------------------------------------------
{
	const pts = [...out.halls.map((h) => [h.x, h.y]), ...out.tubes.flatMap((t) => t.pts)];
	const xs = pts.map((p) => p[0]), ys = pts.map((p) => p[1]);
	const zs = out.halls.map((h) => h.floor);
	const tubeLen = out.tubes.reduce((t, q) => t + q.pts.slice(1).reduce((a, p, i) => a + Math.hypot(p[0] - q.pts[i][0], p[1] - q.pts[i][1]), 0), 0);
	const inOutline = pts.filter((p) => inPoly(p, L.outline)).length / pts.length;
	console.log(`crystal: ${out.halls.length} halls, ${out.tubes.length} tubes (${(tubeLen / 1000).toFixed(1)} km), ${out.shafts.length} shafts, ${out.sites.length} sites, ${out.shrines.length} shrines, turn ${out.turn}; box x ${Math.min(...xs).toFixed(0)}..${Math.max(...xs).toFixed(0)} y ${Math.min(...ys).toFixed(0)}..${Math.max(...ys).toFixed(0)}; ${(inOutline * 100).toFixed(0)}% inside the outline; floors ${Math.min(...zs).toFixed(0)}..${Math.max(...zs).toFixed(0)} m; push passes ${pass}, ${EXTRA.length} dips, ${dips.length} still short: ${dips.slice(0, 6).map((d) => d[4] + " " + d[2].toFixed(1)).join(", ")}`);
	console.log(`crystal: gorge ${gorge.pts.length} points, floor ${Math.min(...gorge.pts.map((p) => p[2])).toFixed(1)}..${Math.max(...gorge.pts.map((p) => p[2])).toFixed(1)} m, from ${gorge.pts[0].slice(0, 2)} to ${gorge.pts.at(-1).slice(0, 2)}; start hall at ${out.start.at} floor ${out.start.floor}, its mouth ${out.start.mouth}`);
}
