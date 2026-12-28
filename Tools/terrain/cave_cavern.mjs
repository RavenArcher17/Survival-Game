// The caverns (12-27, Raven: "i want the caves to be like ARK caves i saw some caves that were just long tunnels and little
// bubbles with stuff in them"): what lies under a cave's mouth, laid by a seeded hand.
//
//   mouth > a way in that widens > the entry chamber > a broad winding gallery with an alcove > a balcony of rock high in
//   the wall of the great cavern (50-65 m across, 18-23 m high). A ramp goes down its wall to the floor, or a rock bridge
//   goes over to a terrace on its far side. Pillars, a sunken lake. From the floor a deep gallery goes on to the lair (the
//   den, the best ore, the great chest on its dais); from the terrace a second way goes round by a side chamber (and a
//   crawl to the hidden pocket) into the lair, so nothing is walked twice. 35-45 m down in all.
//
// round_ground.mjs sites the mouths with the small layout (cave_layout.mjs layoutCave: the ground, the mouths and all that
// stands round them stay as they were) and lays these under them. Shapes: cave_shape.mjs. Every one is walked by
// cave_check.mjs floodCave (every chamber reached from the mouth and back) or it is laid again.
//   node Tools/terrain/cave_cavern.mjs [caveId ...]   lays them on the land as it is and says how they came out (writes nothing)
import { rng, coverNeeds } from "./cave_layout.mjs";
import { floodCave, checkCave, caveFloorAt } from "./cave_check.mjs";
import { airTop } from "./cave_shape.mjs";

const V = (a) => [Math.cos(a), Math.sin(a)];
const add = (p, d, k) => [p[0] + d[0] * k, p[1] + d[1] * k];
const dist = (a, b) => Math.hypot(b[0] - a[0], b[1] - a[1]);
const ang = (a, b) => Math.atan2(b[1] - a[1], b[0] - a[0]);
/** A point of a hall by its ellipse: param t (rad, from its long axis), f its share of the way out. */
const onHall = (h, t, f) => { const a = h.yaw * Math.PI / 180, u = Math.cos(t) * h.r[0] * f, v = Math.sin(t) * h.r[1] * f; return [h.c[0] + u * Math.cos(a) - v * Math.sin(a), h.c[1] + u * Math.sin(a) + v * Math.cos(a)]; };
const paramOf = (h, p) => { const a = h.yaw * Math.PI / 180, x = p[0] - h.c[0], y = p[1] - h.c[1]; return Math.atan2((-x * Math.sin(a) + y * Math.cos(a)) / h.r[1], (x * Math.cos(a) + y * Math.sin(a)) / h.r[0]); };
const wall = (h, toward, f = 0.96) => { const a = ang(h.c, toward) - h.yaw * Math.PI / 180, r = f / Math.hypot(Math.cos(a) / h.r[0], Math.sin(a) / h.r[1]); return add(h.c, V(ang(h.c, toward)), r); };
const inside = (h, p) => { const a = h.yaw * Math.PI / 180, x = p[0] - h.c[0], y = p[1] - h.c[1]; return Math.hypot((x * Math.cos(a) + y * Math.sin(a)) / h.r[0], (-x * Math.sin(a) + y * Math.cos(a)) / h.r[1]); };
const run = (pts, i1 = pts.length - 1) => { let s = 0; for (let i = 1; i <= i1; i++) s += dist(pts[i - 1], pts[i]); return s; };
const GRADE = 0.31, FLAT = 3;

/** A passage from a to b, wandering: its points [x, y, floor, halfWidth, height]; level for its first and last FLAT m. */
function way(a, b, za, zb, w, h, bend, R, inA = null, inB = null) {
	const L = dist(a, b), d = V(ang(a, b)), n = [-d[1], d[0]], segs = Math.max(3, Math.round(L / 9)), pts = [a, add(a, d, FLAT)];
	const s1 = (R() < 0.5 ? -1 : 1) * bend * (0.6 + 0.4 * R()), s2 = -s1 * (0.3 + 0.7 * R());
	for (let i = 1; i < segs; i++) { const u = i / segs; pts.push(add(add(a, d, FLAT + (L - 2 * FLAT) * u), n, s1 * Math.sin(Math.PI * u) + s2 * Math.sin(2 * Math.PI * u) * 0.6)); }
	pts.push(add(b, d, -FLAT), b);
	const L0 = dist(pts[0], pts[1]), tot = run(pts, pts.length - 2) - L0; let s = 0;
	const out = pts.map((p, i) => { if (i > 1 && i < pts.length - 1) s += dist(pts[i - 1], p); const u = i <= 1 ? 0 : i >= pts.length - 2 ? 1 : s / tot, k = i > 1 && i < pts.length - 2 ? 0.85 + 0.4 * R() : 1; return [...p, za + (zb - za) * u, w * k, h * (i > 1 && i < pts.length - 2 ? 0.9 + 0.3 * R() : 1)]; });
	if (inA) out.unshift([...inA, za, w, h]);
	if (inB) out.push([...inB, zb, w, h]);
	return { p: out, grade: Math.abs(zb - za) / Math.max(1, tot) };
}

/** Lays a cavern from its mouth: { mouth: [x, y, floor], dir, seed, H(x, y), clear(x, y, r, zLow, zHigh) }; size 0.85-1.1.
 *  Null when it doesn't fit. */
export function layoutCavern({ mouth, dir, seed, H, clear, size = 1, reach = 0, wander = 1, tally = null }) {
	const no = (why) => { if (tally) tally[why] = (tally[why] || 0) + 1; return null; };
	const R = rng(seed), rr = (a, b) => a + (b - a) * R(), pick = (p) => R() < p;
	for (let k = 0; k < 6; k++) R();
	const shapes = [], [mx, my, z0] = mouth, head = Math.atan2(dir[1], dir[0]);
	const hall = (role, c, rx, ry, yaw, h, f) => { const s = { k: "hall", role, c: [c[0], c[1], f], r: [rx, ry], yaw: yaw * 180 / Math.PI, h }; shapes.push(s); return s; };
	const tube = (role, p) => { shapes.push({ k: "tube", role, p }); return p; };
	const roofed = (c, r, h, up) => { let m = Infinity; for (let u = -r; u <= r; u += 5) for (let v = -r; v <= r; v += 5) if (Math.hypot(u, v) <= r) m = Math.min(m, H(c[0] + u, c[1] + v)); return m - h - up; };

	// ---- the way in: the old mouth's first metres, then wider and down
	const m0 = add([mx, my], dir, -3), m1 = add([mx, my], dir, 4), hA = head + rr(-0.3, 0.3) * wander, m2 = add(m1, V(hA), 11), bendA = rr(-0.25, 0.25) * wander, m3 = add(m2, V(hA + bendA), 10 + 9 * reach);
	// (a mouth in a knoll on flat ground goes further and steeper before there is rock enough over a chamber)
	const steep = GRADE + 0.11 * reach;
	const rA = [rr(10.5, 13) * size, rr(8.5, 10.5) * size], h0 = rr(7, 8.5) - 1.2 * reach, hdA = ang(m2, m3) + rr(-0.3, 0.3) * wander, cA = add(m3, V(hdA), rA[0] + 3);
	const A = hall("entry", cA, rA[0], rA[1], hdA, h0, 0), eA = wall(A, m3), run0 = dist(m1, m2) + dist(m2, m3) + Math.max(0, dist(m3, eA) - 2);
	const zA = Math.min(z0 - steep * run0 * rr(0.86, 0.97), roofed(cA, rA[0] + 2, h0, 3.4));
	if (z0 - zA > run0 * (0.36 + 0.09 * reach)) return no("way in too steep");
	A.c[2] = zA;
	const zAt = (s) => z0 + (zA - z0) * s / run0, sA = dist(m1, m2);
	tube("entrance", [[...m0, z0, 2.3, 4.2], [...m1, z0, 2.5, 4.4], [...m2, zAt(sA), 2.7, 4.4], [...m3, zAt(sA + 10 + 9 * reach), 3.2, 5.2], [...eA, zA, 3.4, 5.6], [...cA, zA, 3.4, 5.6]]);

	// ---- the gallery to the great cavern's balcony
	const hB0 = hdA + rr(-0.6, 0.6) * wander, len1 = rr(34, 44) * size, rB = [rr(27, 32) * size, rr(21, 25.5) * size], hB = rr(18, 22.5) * size;
	const aOut = add(cA, V(hB0), 0.92 / Math.hypot(Math.cos(hB0 - hdA) / rA[0], Math.sin(hB0 - hdA) / rA[1]));
	const yawB = hB0 + rr(-0.35, 0.35) * wander, cB = add(add(aOut, V(hB0), len1), V(yawB), rB[0] * 0.92);
	const B = hall("hall", cB, rB[0], rB[1], yawB, hB, 0), eB = wall(B, add(aOut, V(hB0), len1 * 0.8), 0.93);
	const drop = rr(7, 9.5) * size;
	let zE = zA - GRADE * 0.92 * (dist(aOut, eB) - 2 * FLAT) * rr(0.8, 0.98), zB = zE - drop;
	const most = roofed(cB, rB[0] + 2, hB, 4.2);
	if (zB > most) return no("no roof over the great cavern");
	const G1 = way(aOut, eB, zA, zE, rr(3.7, 4.6), rr(6.4, 8), 5, R, add(aOut, V(hB0), -3), add(eB, V(ang(eB, cB)), 4));
	if (G1.grade > 0.36) return no("gallery too steep");
	tube("gallery", G1.p);
	B.c[2] = zB;
	// (an alcove off the gallery's side: level with it, a place to stop)
	{ const i = 3, p = G1.p[i], s = pick(0.5) ? 1 : -1, a = ang(G1.p[i - 1], G1.p[i + 1]) + s * Math.PI / 2, r = [rr(5.5, 7), rr(4.5, 5.5)], z = p[2]; hall("alcove", add(p, V(a), p[3] + r[0] * 0.62), r[0], r[1], a, rr(4.8, 6), z - 0.1); }

	// ---- the balcony and the ramp down its wall
	const side = pick(0.5) ? 1 : -1, tE = paramOf(B, eB), inw = V(ang(eB, cB)), bw = rr(4, 5);
	const lip = add(eB, inw, rr(6.5, 8.5));
	shapes.push({ k: "fill", role: "balcony", p: [[...add(eB, inw, -5), zE, bw, 0], [...eB, zE, bw, 0], [...lip, zE, bw * 0.8, 0]] });
	{
		const pts = [add(eB, inw, 2.5)], want = drop / 0.29; let t = tE + side * (0.1 + 3.2 / rB[1]), s = 0;
		pts.push(onHall(B, t, 0.83)); s = 0;
		while (s < want && Math.abs(t - tE) < 2.7) { t += side * 0.13; const p = onHall(B, t, 0.83); s += dist(pts[pts.length - 1], p); pts.push(p); }
		if (s < want) return no("ramp too long");
		const L = run(pts) - dist(pts[0], pts[1]); let q = 0;
		const p = pts.map((x, i) => { if (i > 1) q += dist(pts[i - 1], x); return [...x, i <= 1 ? zE : zE - (drop + 0.25) * Math.min(1, q / L), 2.5, 0]; });
		shapes.push({ k: "fill", role: "ramp", p });
	}

	// ---- the terrace on the other side: a lobe of the cavern 3.5-4.5 m up, its own ramp down
	const tL = tE - side * rr(1.35, 1.85), rL = [rr(13.5, 17) * size, rr(11, 13.5) * size], hL = rr(10, 13) * size, eL = onHall(B, tL, 1), zT = zB + rr(3.4, 4.4);
	const outL = V(ang(cB, eL)), cL = add(eL, outL, rL[1] * 0.5), Lb = hall("terrace", cL, rL[0], rL[1], Math.atan2(outL[1], outL[0]) + Math.PI / 2, hL, zT);
	if (zT > roofed(cL, rL[0] + 2, hL, 4)) return no("no roof over the terrace");
	{
		const top = add(eL, outL, 1.5), n = V(Math.atan2(outL[1], outL[0]) + side * Math.PI / 2), o = add(top, n, -side * 0 + 4), len = (zT - zB) / 0.29;
		const f = add(o, outL, -3.5), g = add(add(f, outL, -len * 0.75), n, len * 0.55);
		shapes.push({ k: "fill", role: "ramp", p: [[...add(o, outL, 2), zT, 2.5, 0], [...f, zT, 2.5, 0], [...g, zB - 0.25, 2.5, 0]] });
	}
	// ---- a bridge of rock from the balcony over to the terrace, over the floor
	let bridge = null;
	if (pick(0.62)) {
		const to = add(cL, V(ang(cL, lip)), Math.max(2, dist(cL, eL) * 0.6)), a = add(lip, V(ang(lip, to)), -2.5), L = dist(a, to), g = (zE - zT) / Math.max(1, L - 5);
		if (g < 0.3 && L > 16 && L < 48) {
			bridge = [[...a, zE, 2.4, 2.6]];
			for (let i = 1; i <= 5; i++) { const u = i / 6; bridge.push([...add(a, V(ang(a, to)), L * u), zE + (zT - zE) * Math.max(0, Math.min(1, (L * u - 2.5) / (L - 5))), 1.75 + 0.7 * Math.abs(u - 0.5), 2.4 + 2.4 * Math.abs(u - 0.5) * 2]); }
			bridge.push([...to, zT, 2.6, 3.4]);
			shapes.push({ k: "fill", role: "bridge", p: bridge });
		}
	}

	// ---- the deep gallery and the lair
	const tD = rr(-0.45, 0.45), bOut = onHall(B, tD, 0.95), hC0 = yawB + tD * 0.6 + rr(-0.25, 0.25), len2 = rr(30, 40) * size;
	const rC = [rr(16, 19.5) * size, rr(13, 16) * size], hC = rr(11.5, 14.5) * size, eEnd = add(bOut, V(hC0), len2), yawC = hC0 + rr(-0.4, 0.4), cC = add(eEnd, V(yawC), rC[0] * 0.95);
	const C = hall("deep", cC, rC[0], rC[1], yawC, hC, 0), eC = wall(C, bOut, 0.95);
	const zC = zB - GRADE * 0.9 * (dist(bOut, eC) - 2 * FLAT) * rr(0.65, 0.95);
	if (zC > roofed(cC, rC[0] + 2, hC, 4)) return no("no roof over the lair");
	C.c[2] = zC;
	const G2 = way(bOut, eC, zB, zC, rr(3.1, 3.8), rr(5.2, 6.4), 4.5, R, add(bOut, V(ang(bOut, cB)), 4), add(eC, V(ang(eC, cC)), 4));
	if (G2.grade > 0.36) return no("deep gallery too steep");
	tube("gallery", G2.p);
	// (the dais at the lair's far end: the great chest's)
	const dA = V(yawC + rr(-0.5, 0.5)), d0 = add(cC, dA, rC[1] * 0.52), dz = 1.35;
	shapes.push({ k: "fill", role: "dais", p: [[...add(d0, dA, -1), zC + dz, 3.4, 0], [...add(d0, dA, 2.5), zC + dz, 3.8, 0]] });
	shapes.push({ k: "fill", role: "step", p: [[...add(d0, dA, -2), zC + dz, 1.9, 0], [...add(d0, dA, -9), zC - 0.2, 1.9, 0]] });

	// ---- the other way round: the terrace, a side chamber, the lair
	const mid = [(cL[0] + cC[0]) / 2, (cL[1] + cC[1]) / 2], n0 = V(ang(cL, cC) - Math.PI / 2), away = (n0[0] * (cB[0] - mid[0]) + n0[1] * (cB[1] - mid[1])) > 0 ? -1 : 1;
	const rS = [rr(9.5, 12) * size, rr(8, 9.5) * size], hS = rr(7, 9), cS = add(mid, n0, away * rr(10, 20)), S = hall("side", cS, rS[0], rS[1], ang(cL, cC), hS, 0);
	const lOut = wall(Lb, cS, 0.95), sIn = wall(S, cL, 0.95), sOut = wall(S, cC, 0.95), cIn = wall(C, cS, 0.95);
	const l1 = dist(lOut, sIn), l2 = dist(sOut, cIn);
	if (l1 < 14 || l2 < 14) return no("no room for the side chamber");
	const zS = zT + (zC - zT) * (l1 - 6) / (l1 + l2 - 12);
	if (zS > roofed(cS, rS[0] + 2, hS, 3.4)) return no("no roof over the side chamber");
	S.c[2] = zS;
	const w3 = rr(2.3, 2.9), h3 = rr(4.2, 5.2);
	const G3 = way(lOut, sIn, zT, zS, w3, h3, 3, R, add(lOut, V(ang(lOut, cL)), 4), add(sIn, V(ang(sIn, cS)), 3)), G4 = way(sOut, cIn, zS, zC, w3, h3, 3, R, add(sOut, V(ang(sOut, cS)), 3), add(cIn, V(ang(cIn, cC)), 4));
	if (G3.grade > 0.38 || G4.grade > 0.38) return no("second way too steep");
	tube("passage", G3.p); tube("passage", G4.p);
	// ---- the hidden pocket off the side chamber, by a crawl
	{
		const a = Math.atan2(n0[1] * away, n0[0] * away) + rr(-0.5, 0.5), from = add(cS, V(a), 0.9 / Math.hypot(Math.cos(a - S.yaw * Math.PI / 180) / rS[0], Math.sin(a - S.yaw * Math.PI / 180) / rS[1]));
		const len = rr(9, 13), rP = [rr(4, 5), rr(3.4, 4.2)], end = add(from, V(a), len), cP = add(end, V(a), rP[0] * 0.8), zP = zS + rr(-0.6, 1.2), P = hall("pocket", cP, rP[0], rP[1], a, rr(3.6, 4.2), zP);
		if (zP > roofed(cP, 6, 4.2, 3)) return no("no roof over the pocket");
		const w = way(from, wall(P, from), zS, zP, 1.6, 3.1, 1.2, R, add(from, V(a), -3), cP);
		tube("crawl", w.p);
	}

	// ---- the floor of the great cavern: a sunken lake and the pillars, off every way
	const lanes = [];
	for (const s of shapes) if (s.k === "tube" || (s.k === "fill" && s.role !== "balcony" && s.role !== "bridge")) for (let i = 1; i < s.p.length; i++) lanes.push([s.p[i - 1], s.p[i], s.p[i][3]]);
	const ramp = shapes.find((s) => s.role === "ramp").p, foot = ramp[ramp.length - 1], foot2 = shapes.filter((s) => s.role === "ramp")[1].p[2];
	lanes.push([foot, G2.p[0], 2.5], [foot2, G2.p[0], 2.5], [foot, foot2, 2]);
	const seg = (x, y, a, b) => { const dx = b[0] - a[0], dy = b[1] - a[1], t = Math.max(0, Math.min(1, ((x - a[0]) * dx + (y - a[1]) * dy) / Math.max(1e-6, dx * dx + dy * dy))); return Math.hypot(x - a[0] - dx * t, y - a[1] - dy * t); };
	const free = (x, y) => lanes.reduce((m, [a, b, w]) => Math.min(m, seg(x, y, a, b) - w), Infinity);
	{
		let best = null;
		for (let k = 0; k < 160; k++) { const p = onHall(B, R() * Math.PI * 2, Math.sqrt(R()) * 0.62), room = Math.min(free(p[0], p[1]), (1 - inside(B, p)) * rB[1]); if (!best || room > best.room) best = { p, room }; }
		const r = Math.min(10.5, best.room + 1.2);
		if (r > 5) { shapes.push({ k: "dish", role: "lake", c: [...best.p, zB], r: [r, r * rr(0.72, 0.9)], yaw: rr(0, 180), d: Math.min(1.9, r * 0.2) }); lanes.push([best.p, best.p, r]); }
	}
	for (let k = 0, n = 0; k < 90 && n < 4; k++) {
		const r = rr(1.5, 2.7), p = onHall(B, R() * Math.PI * 2, 0.3 + 0.5 * R());
		if (free(p[0], p[1]) < r + 2.2) continue;
		if (bridge && bridge.some((q, i) => i && seg(p[0], p[1], bridge[i - 1], q) < r * 1.7 + 2.2)) continue;
		if (dist(p, lip) < 9 + r) continue;
		const u = inside(B, p), top = zB + 0.15 * hB + 0.85 * hB * Math.sqrt(Math.max(0, 1 - u * u));
		shapes.push({ k: "pillar", role: "pillar", c: p, r, z: [zB - 0.5, top + 0.6] }); lanes.push([p, p, r * 1.6]); n++;
	}
	for (let k = 0, n = 0; k < 40 && n < 2; k++) {   // (and in the lair)
		const r = rr(1.1, 1.8), p = onHall(C, R() * Math.PI * 2, 0.4 + 0.35 * R());
		if (free(p[0], p[1]) < r + 2.4 || dist(p, d0) < 8 + r || dist(p, cC) < 5 + r) continue;
		const u = inside(C, p), top = zC + 0.15 * hC + 0.85 * hC * Math.sqrt(Math.max(0, 1 - u * u));
		shapes.push({ k: "pillar", role: "pillar", c: p, r, z: [zC - 0.5, top + 0.6] }); lanes.push([p, p, r * 1.6]); n++;
	}

	// ---- nothing else's ground, and no part running into another it doesn't belong to
	for (const s of shapes) {
		if (s.k === "hall") { if (!clear(s.c[0], s.c[1], Math.max(...s.r) + 4, s.c[2] - 3, s.c[2] + s.h + 4)) return no("something else there"); }
		else if (s.k === "tube") for (const p of s.p.slice(s.role === "entrance" ? 3 : 0)) if (!clear(p[0], p[1], p[3] + 4, p[2] - 3, p[2] + p[4] + 4)) return no("something else there");
	}
	const joined = { gallery: ["entry", "hall", "deep", "alcove", "terrace"], passage: ["terrace", "side", "deep", "hall"], crawl: ["side", "pocket"], entrance: ["entry"] };
	for (const t of shapes) if (t.k === "tube") for (const h of shapes) if (h.k === "hall" && !joined[t.role].includes(h.role)) for (let i = 1; i < t.p.length; i++) for (let u = 0; u <= 1; u += 0.25) {
		const p = t.p[i - 1].map((v, j) => v + (t.p[i][j] - v) * u);
		if (p[2] < h.c[2] + h.h + 2 && p[2] + p[4] > h.c[2] - 2 && (inside(h, p) - 1) * Math.min(...h.r) < p[3] + 2) return no("a way through a chamber");
	}
	const halls = shapes.filter((s) => s.k === "hall");
	for (let i = 0; i < halls.length; i++) for (let j = i + 1; j < halls.length; j++) {
		const a = halls[i], b = halls[j];
		if ((a.role === "hall" && b.role === "terrace") || (a.c[2] > b.c[2] + b.h + 3) || (b.c[2] > a.c[2] + a.h + 3)) continue;
		if (dist(a.c, b.c) < (inside(a, b.c) > 0 ? dist(a.c, b.c) / inside(a, b.c) : 0) + (inside(b, a.c) > 0 ? dist(a.c, b.c) / inside(b, a.c) : 0) + 2.5) return no("chambers run together");
	}
	return { kind: "cave", cavern: true, mouth, dir, shapes, main: B, ledge: true, deepest: zC, dais: [...d0, zC + dz, yawC * 180 / Math.PI + 180], lip: [...lip, zE], bridged: !!bridge };
}

/** The best of many seeds: the least ground still wanted over it, everything walkable. */
export function bestCavern(o, tries = 1600) {
	let best = null, laid = 0, walked = 0;
	// (o.first: the try that won last time, taken again when it still holds: the search is most of the time)
	for (let n = o.first >= 0 ? -1 : 0; n < tries; n++) {
		const k = n < 0 ? o.first : n;
		const size = k < tries * 0.45 ? 1 : k < tries * 0.75 ? 0.88 : 0.78, seed = o.seed + 7919 * k, c = layoutCavern({ ...o, seed, size, reach: [0, 0.35, 0.7, 1][k % 4], wander: k % 8 < 4 ? 1 : 0.45 });
		if (!c) continue;
		if (walked > 14) break;
		laid++;
		const need = coverNeeds(c, 7).reduce((m, [x, y, z]) => Math.max(m, z - o.H(x, y)), 0), score = Math.max(0, need) * 3 - size * 6 - (c.bridged ? 1.5 : 0) - (c.shapes.some((s) => s.role === "lake") ? 1 : 0);
		if (need > 0.4) { if (o.tally) o.tally["thin roof"] = (o.tally["thin roof"] || 0) + 1; continue; }
		if (best && score >= best.score) continue;
		walked++;
		const bad = [...floodCave(c), ...checkCave(c).filter((i) => !/grade/.test(i))];
		if (bad.length) { o.why?.push(bad.join("; ")); continue; }
		best = Object.assign(c, { score, need, seed, size, k });
		if (need <= 0 && size === 1 && c.bridged) break;
	}
	return best && Object.assign(best, { laid, walked });
}

// ---------------------------------------------------------------- what stands in them

/** Each land's glow (rgb), what gives it (crystal clusters, or glowing caps) and what fills the sunken lake. */
const LOOK = {
	volcanic: { glow: [1, 0.45, 0.14], what: "crystal", lake: "lava" },
	tundra: { glow: [0.45, 0.72, 1], what: "crystal", lake: "ice" },
	forest: { glow: [0.36, 1, 0.62], what: "cap", lake: "water" },
	swamp: { glow: [0.3, 0.86, 0.78], what: "cap", lake: "water" },
	storm_peaks: { glow: [0.66, 0.6, 1], what: "crystal", lake: "water" },
	desert: { glow: [1, 0.7, 0.34], what: "crystal", lake: "water" },
	wasteland: { glow: [0.68, 0.34, 1], what: "crystal", lake: "dark" },
};

/** A cavern's formations, lights and the contents' spots, from the final ground (as cave_layout.mjs dressCave gives them).
 *  More kinds: crystal (A long, B its lean 0 up .. 1 level, toward yaw), cap (a glowing mushroom A tall, its cap B across
 *  its half), worms (glow-worm threads: A the patch's half, B long), lake (A x B its half-axes; what fills it by the land),
 *  bones (a great beast's, A long). Spots, more: veins (ore over the seven), packs [x, y, z, 0 a small pack | 1 the lair's
 *  guardian], chests [x, y, z, yaw, 1 a chest | 2 the great chest]. */
export function dressCavern(c, H, biome, seed) {
	const R = rng(seed ^ 0x77c1), rr = (a, b) => a + (b - a) * R(), L = LOOK[biome] || LOOK.volcanic;
	const ice = biome === "tundra", forest = biome === "forest", swamp = biome === "swamp", desert = biome === "desert", hot = biome === "volcanic";
	const feats = [], lights = [], spots = { ore: [], veins: [], packs: [], chests: [] }, r2 = (v) => Math.round(v * 100) / 100;
	const feat = (kind, x, y, z, a, b, yaw = 0) => feats.push([kind, r2(x), r2(y), r2(z), r2(a), r2(b), Math.round(yaw)]);
	const light = (x, y, z, col, intensity, radius, day = 0) => lights.push([r2(x), r2(y), r2(z), ...col, Math.round(intensity), r2(radius), ...(day ? [1] : [])]);
	const halls = c.shapes.filter((s) => s.k === "hall"), tubes = c.shapes.filter((s) => s.k === "tube"), role = (r) => halls.find((h) => h.role === r);
	const A = role("entry"), B = role("hall"), T = role("terrace"), D = role("deep"), S = role("side"), P = role("pocket"), Al = role("alcove"), lake = c.shapes.find((s) => s.role === "lake");
	const sky = c.shapes.find((s) => s.k === "shaft" && s.talus);
	// the floor there with the rock's noise and all; NaN where there is none within a few metres of the chamber's
	const floor = (h, x, y) => { const z = caveFloorAt(c, x, y, h.c[2]); return isNaN(z) || Math.abs(z - h.c[2]) > 3 ? NaN : z; };
	const lanes = [], seg = (x, y, a, b) => { const dx = b[0] - a[0], dy = b[1] - a[1], t = Math.max(0, Math.min(1, ((x - a[0]) * dx + (y - a[1]) * dy) / Math.max(1e-6, dx * dx + dy * dy))); return Math.hypot(x - a[0] - dx * t, y - a[1] - dy * t); };
	for (const s of c.shapes) if (s.k === "tube" || (s.k === "fill" && s.role !== "bridge")) for (let i = 1; i < s.p.length; i++) lanes.push([s.p[i - 1], s.p[i], s.k === "fill" ? s.p[i][3] : 0]);
	for (const h of halls) for (const t of tubes) for (const p of [t.p[0], t.p[t.p.length - 1]]) if (inside(h, p) < 1.05) lanes.push([p, h.role === "hall" ? add(p, V(ang(p, h.c)), 8) : h.c, 0]);
	const lane = (x, y) => lanes.reduce((m, [a, b, w]) => Math.min(m, seg(x, y, a, b) - w), Infinity);
	const used = c.shapes.filter((s) => s.k === "pillar").map((s) => [...s.c, s.r * 1.4]);
	if (lake) used.push([lake.c[0], lake.c[1], Math.max(...lake.r) + 0.6]);
	if (sky) used.push([sky.c[0], sky.c[1], sky.talus[2]]);
	const free = (x, y, r) => used.every(([a, b, q]) => Math.hypot(x - a, y - b) > r + q);
	const inHall = (h, f0, f1) => onHall(h, R() * Math.PI * 2, f0 + (f1 - f0) * Math.sqrt(R()));
	/** A free place on a chamber's floor, off the ways: [x, y, floor], taken; null if none in 60 tries. */
	const place = (h, f0, f1, off, r) => { for (let k = 0; k < 60; k++) { const [x, y] = inHall(h, f0, f1); if (lane(x, y) < off || !free(x, y, r)) continue; const z = floor(h, x, y); if (isNaN(z)) continue; used.push([x, y, r]); return [x, y, z]; } return null; };
	const must = (h, f0, f1, off, r) => place(h, f0, f1, off, r) || place(h, 0.1, 0.92, off * 0.5, r * 0.6) || [h.c[0], h.c[1], floor(h, h.c[0], h.c[1]) || h.c[2]];

	// ---- the contents first (they get the room), the best deepest
	const [dx, dy, dz, dyaw] = c.dais;
	used.push([dx, dy, 4.5]);
	spots.chests.push([dx, dy, dz + 0.02, dyaw, 2]);
	spots.den = [...D.c.slice(0, 2), floor(D, D.c[0], D.c[1]) || D.c[2]];
	for (const h of [D, D, B, B, B, A, A]) spots.ore.push(must(h, 0.62, 0.9, 1.4, 1.5));
	spots.star = must(D, 0.5, 0.85, 1.4, 1.5);
	spots.hazard = must(B, 0.35, 0.8, ice ? 1 : 3.4, 3);
	for (const [h, n] of [[D, 3], [B, 3], [T, 2], [S, 2], [Al, 1]]) for (let k = 0; k < n; k++) { const p = place(h, 0.6, 0.9, 1.2, 1.4); if (p) spots.veins.push(p); }
	{ const p = must(P, 0, 0.35, 0, 1); spots.cache = [...p, Math.round(ang(P.c, S.c) * 180 / Math.PI)]; }
	{ const p = must(S, 0.5, 0.8, 1.4, 1.6); spots.chests.push([...p, Math.round(ang(p, S.c) * 180 / Math.PI), 1]); }
	{ const p = must(T, 0.5, 0.8, 1.6, 1.6); spots.chests.push([...p, Math.round(ang(p, T.c) * 180 / Math.PI), 1]); }
	spots.packs.push([...spots.den, 1]);
	for (const h of [B, T, S]) { const p = place(h, 0.2, 0.7, 1.5, 2.2) || must(h, 0.1, 0.8, 0, 1); spots.packs.push([...p, 0]); used.pop(); }

	// ---- the lake
	if (lake) {
		// (its level a hand under the floor's lowest edge round it, so no edge of it stands proud)
		let low = Infinity;
		const a = lake.yaw * Math.PI / 180;
		for (let k = 0; k < 24; k++) { const t = k * Math.PI / 12, u = Math.cos(t) * lake.r[0] * 1.06, v = Math.sin(t) * lake.r[1] * 1.06, z = floor(B, lake.c[0] + u * Math.cos(a) - v * Math.sin(a), lake.c[1] + u * Math.sin(a) + v * Math.cos(a)); if (!isNaN(z)) low = Math.min(low, z); }
		const level = Math.min(lake.c[2] - 0.1, low - 0.06);
		feat("lake", lake.c[0], lake.c[1], level, lake.r[0], lake.r[1], lake.yaw);
		const col = L.lake === "lava" ? [1, 0.36, 0.08] : L.glow, big = L.lake === "lava" ? 16000 : L.lake === "ice" ? 7000 : 5000;
		light(lake.c[0], lake.c[1], level + (L.lake === "lava" ? 3 : 1.6), col, big, Math.min(34, lake.r[0] * 3.2));
		for (let k = 0; k < 11; k++) { const t = k * Math.PI * 2 / 11 + rr(-0.2, 0.2), [x, y] = [lake.c[0] + Math.cos(t + a) * lake.r[0] * 1.08, lake.c[1] + Math.sin(t + a) * lake.r[1] * 1.12], s = rr(0.5, 1.5); if (R() < 0.7) { const z = floor(B, x, y); if (!isNaN(z)) feat("rock", x, y, z, s, s * rr(0.4, 0.7), R() * 360); } }
	}

	// ---- the light that lives in it: clusters of crystal, or groves of glowing caps, each with its light
	const glowAt = (h, p, size, lightK = 1) => {
		const [x, y, z] = p, out = ang(h.c, p), face = out + Math.PI;
		if (L.what === "crystal") {
			feat("crystal", x, y, z, size, rr(0.12, 0.4), face * 180 / Math.PI);
			for (let k = 1 + Math.floor(R() * 2.6); k > 0; k--) { const q = add(p, V(R() * 6.28), size * rr(0.45, 0.8)), qz = floor(h, q[0], q[1]); if (!isNaN(qz)) feat("crystal", q[0], q[1], qz, size * rr(0.25, 0.5), rr(0, 0.5), R() * 360); }
		} else {
			feat("cap", x, y, z, size, size * rr(0.34, 0.46), R() * 360);
			for (let k = 3 + Math.floor(R() * 5); k > 0; k--) { const q = add(p, V(R() * 6.28), size * rr(0.4, 1.1)), qz = floor(h, q[0], q[1]); if (!isNaN(qz) && lane(q[0], q[1]) > 0.8) { const s = size * rr(0.12, 0.55); feat("cap", q[0], q[1], qz, s, s * rr(0.32, 0.5), R() * 360); } }
		}
		const q = add(p, V(face), 1 + size * 0.4);
		light(q[0], q[1], z + 0.6 + size * 0.75, L.glow, (900 + 900 * size) * lightK, 7 + size * 4.2);
	};
	for (const [h, n, s0, s1] of [[A, 2, 1.1, 1.9], [Al, 2, 1.3, 2.2], [B, 7, 2.0, 4.2], [T, 3, 1.5, 2.8], [S, 3, 1.3, 2.4], [D, 5, 1.6, 3.2], [P, 1, 0.6, 0.9]])
		for (let k = 0; k < n; k++) { const s = rr(s0, s1), p = place(h, h === P ? 0.4 : 0.72, h === P ? 0.8 : 0.93, 0.9, s * 0.5); if (p) glowAt(h, p, s); }
	// (and at the feet of the great pillars, so they stand out of the dark)
	for (const q of c.shapes.filter((s) => s.k === "pillar")) { const h = inside(B, q.c) < 1 ? B : D, t = R() * 6.28, p = add(q.c, V(t), q.r * 1.55 + 0.3), z = floor(h, p[0], p[1]); if (!isNaN(z) && lane(p[0], p[1]) > 0.6) glowAt({ c: q.c }, [...p, z], rr(1.0, 1.8), 0.8); }
	// along the galleries: a small one every 12-16 m, by the wall
	for (const t of tubes) {
		if (t.role === "crawl") continue;
		let next = t.role === "entrance" ? 14 : 8, s = 0;
		for (let i = 1; i < t.p.length; i++) {
			const a = t.p[i - 1], b = t.p[i], len = dist(a, b);
			for (; next < s + len; next += rr(12, 16)) {
				const u = (next - s) / Math.max(0.01, len), x = a[0] + (b[0] - a[0]) * u, y = a[1] + (b[1] - a[1]) * u, z0 = a[2] + (b[2] - a[2]) * u, w = a[3] + (b[3] - a[3]) * u, side = R() < 0.5 ? -1 : 1, n = V(ang(a, b) + side * Math.PI / 2);
				if (halls.some((h) => inside(h, [x, y]) < 1)) continue;
				const p = add([x, y], n, w * 0.78), z = caveFloorAt(c, p[0], p[1], z0);
				if (isNaN(z) || Math.abs(z - z0) > 1.5) continue;
				const size = rr(0.7, 1.3);
				if (L.what === "crystal") { feat("crystal", p[0], p[1], z, size, rr(0.25, 0.55), (ang(a, b) - side * Math.PI / 2) * 180 / Math.PI); feat("crystal", p[0] + rr(-0.4, 0.4), p[1] + rr(-0.4, 0.4), z, size * 0.5, rr(0.2, 0.7), R() * 360); }
				else for (let k = 0; k < 4; k++) { const q = add(p, V(R() * 6.28), rr(0, 0.6)), zq = caveFloorAt(c, q[0], q[1], z0), k2 = size * rr(0.3, 0.9); if (!isNaN(zq) && Math.abs(zq - z0) < 1.5) feat("cap", q[0], q[1], zq, k2, k2 * rr(0.32, 0.5), R() * 360); }
				light(p[0] - n[0] * 0.8, p[1] - n[1] * 0.8, z + 1.3, L.glow, 1500, 10);
			}
			s += len;
		}
	}
	// a cool or warm fill high in the great chambers, very low: the far walls and the roof are seen, not lit
	light(B.c[0], B.c[1], B.c[2] + B.h * 0.55, L.glow, 6500, B.r[0] * 1.5);
	light(D.c[0], D.c[1], D.c[2] + D.h * 0.5, L.glow, 3200, D.r[0] * 1.5);

	// ---- rock: great stalactites, stalagmites, boulders; the higher the chamber the bigger
	const tall = (h) => Math.min(1, (h.h - 5) / 14);
	for (const h of halls) {
		const area = Math.PI * h.r[0] * h.r[1], k2 = tall(h);
		for (let k = Math.round(area * (desert ? 0.012 : swamp ? 0.05 : 0.036)) + 2; k > 0; k--) {
			const [x, y] = inHall(h, 0, 0.88), top = airTop(c, x, y, h.c[2] + 0.5);
			if (!(top > -Infinity) || top - h.c[2] < 3.2 || top > H(x, y) - 1.5) continue;
			if (sky && Math.hypot(x - sky.c[0], y - sky.c[1]) < sky.r + 2) continue;
			const room = top - h.c[2], over = lane(x, y) < 1 ? 0.35 : 1;
			// (roots only where the ground is near over the roof: no tree's roots go down thirty metres)
			if (forest && H(x, y) - top < 9) { feat("root", x, y, top + 0.6, rr(0.8, Math.min(5, room * 0.55)) + 0.6, rr(0.03, 0.08), R() * 360); continue; }
			const big = R() < 0.18 + 0.2 * k2, len = (big ? rr(0.22, 0.4) : rr(0.06, 0.2)) * room * over + 0.3, r = big ? rr(0.28, 0.5) + 0.35 * k2 * R() : rr(0.09, 0.26);
			feat(ice ? "icicle" : "drip", x, y, top + 0.9, len + 0.9, r);
			// what drips from a great one has built a spire under it
			if (big && lane(x, y) > 2 && free(x, y, r + 0.6)) { const z = floor(h, x, y); if (!isNaN(z)) { used.push([x, y, r + 0.4]); feat(ice ? "icemite" : "mite", x, y, z - 0.3, Math.min(room - len - 1.5, len * rr(0.5, 0.95)) + 0.3, r * rr(0.9, 1.3)); } }
		}
		for (let k = Math.round(area * 0.012) + 1; k > 0; k--) { const r = rr(0.22, 0.42) + 0.35 * k2 * R(), p = place(h, 0.35, 0.93, 1.6 + r, r + 0.4); if (p) feat(ice ? "icemite" : "mite", p[0], p[1], p[2] - 0.3, rr(0.6, 2.0) + 3.0 * k2 * R() * R() + 0.3, r); }
		// breakdown: great blocks off the roof, and heaps of rubble against the walls
		for (let k = Math.round(area * 0.007) + 1; k > 0; k--) { const s = rr(1.1, 2.2) + 2.2 * k2 * R(), p = place(h, 0.4, 0.95, 1.4 + s * 0.5, s * 0.55); if (p) { feat("rock", p[0], p[1], p[2], s, s * rr(0.45, 0.75), R() * 360); for (let q = 0; q < 3; q++) { const e = add(p, V(R() * 6.28), s * rr(0.6, 0.95)), z = floor(h, e[0], e[1]), t = s * rr(0.15, 0.35); if (!isNaN(z)) feat("rock", e[0], e[1], z, t, t * rr(0.5, 0.8), R() * 360); } } }
		for (let cl = Math.round(3 + 5 * k2); cl > 0; cl--) { const [x, y] = inHall(h, 0.9, 0.99); for (let k = 4 + Math.floor(R() * 4); k > 0; k--) { const s = rr(0.4, 1.3), px = x + rr(-2, 2), py = y + rr(-2, 2); if (lane(px, py) < 1 + s * 0.5) continue; const z = floor(h, px, py); if (!isNaN(z)) feat("rock", px, py, z, s, s * rr(0.5, 0.8), R() * 360); } }
		for (let k = Math.round(area * 0.09); k > 0; k--) { const [x, y] = inHall(h, 0.05, 0.96), s = rr(0.08, 0.3); if (lake && Math.hypot(x - lake.c[0], y - lake.c[1]) < Math.min(...lake.r)) continue; feat("pebble", x, y, floor(h, x, y) || h.c[2], s, s * rr(0.45, 0.8), R() * 360); }
	}
	for (const t of tubes) for (let i = 1; i < t.p.length; i++) {
		const [ax, ay, af, aw] = t.p[i - 1], [bx, by, bf] = t.p[i], len = Math.hypot(bx - ax, by - ay);
		if (len < 0.5) continue;
		const nx = -(by - ay) / len, ny = (bx - ax) / len;
		for (let d = rr(0, 1.5); d < len; d += rr(0.8, 2)) { const side = R() < 0.5 ? -1 : 1, off = side * aw * rr(0.5, 0.86), k = d / len, s = R() < 0.16 ? rr(0.35, 0.9) : rr(0.08, 0.26); feat(s > 0.34 ? "rock" : "pebble", ax + (bx - ax) * k + nx * off, ay + (by - ay) * k + ny * off, af + (bf - af) * k, s, s * rr(0.45, 0.8), R() * 360); }
	}
	// ---- the lair: a great beast's bones, and more of them under the balcony
	{ const p = place(D, 0.35, 0.7, 2, 3.2) || must(D, 0.3, 0.8, 1, 2); feat("bones", p[0], p[1], p[2], rr(4.5, 6), 0, R() * 360); }
	{ const p = place(B, 0.55, 0.85, 1.6, 2.4); if (p) feat("bones", p[0], p[1], p[2], rr(2.6, 3.6), 1, R() * 360); }
	// ---- each land's own
	if (swamp) for (const [h, n] of [[A, 1], [B, 6], [T, 2], [S, 2], [D, 3]]) for (let k = 0; k < n; k++) {
		const [x, y] = inHall(h, 0.1, 0.75), top = airTop(c, x, y, h.c[2] + 0.5);
		if (!(top > -Infinity)) continue;
		feat("worms", x, y, top, rr(2, 4), rr(0.5, 1.4), R() * 360); light(x, y, top - 1.6, [0.3, 0.8, 0.9], 1500, 11);
	}
	if (hot) for (const [h, n] of [[A, 1], [B, 4], [D, 2], [S, 1], [T, 1]]) for (let q = 0; q < n; q++) {
		const p = place(h, 0.15, 0.8, 1.6, 2.2); if (!p) continue;
		let [x, y] = p, a = R() * 360;
		for (let k = 0; k < 6; k++) { const l = rr(1, 1.8), x1 = x + Math.cos(a * Math.PI / 180) * l, y1 = y + Math.sin(a * Math.PI / 180) * l; if (sky && Math.hypot(x1 - sky.c[0], y1 - sky.c[1]) < sky.talus[2] + 1.2) break; const z = floor(h, x, y); if (!isNaN(z)) feat("crack", x, y, z + 0.04, l, rr(0.06, 0.12), a); x = x1; y = y1; a += rr(-55, 55); }
		light(p[0], p[1], p[2] + 1.2, [1, 0.42, 0.12], 2600, 11);
	}
	if (hot) for (let k = 3 + Math.floor(R() * 3); k > 0; k--) feat("sulfur", spots.hazard[0] + rr(-2.5, 2.5), spots.hazard[1] + rr(-2.5, 2.5), spots.hazard[2] + 0.03, rr(0.4, 0.9), 0);
	if (ice) {
		// frozen falls down the great cavern's walls, and something old in the ice of the lair
		for (let n = 0; n < 4; n++) {
			const t = R() * 6.28, w = onHall(B, t, 0.9), top = airTop(c, ...onHall(B, t, 0.84), B.c[2] + 0.5), z = floor(B, ...onHall(B, t, 0.84));
			if (!(top > -Infinity) || isNaN(z) || lane(w[0], w[1]) < 2.5) continue;
			for (let k = 0; k < 6; k++) feat("icefall", w[0] + rr(-1.8, 1.8), w[1] + rr(-1.8, 1.8), z - 0.3, top - z + 1.4, rr(0.45, 1.0));
			light(...add(w, V(ang(w, B.c)), 2.5), z + 3, L.glow, 3000, 15);
		}
		const t = R() * 6.28, [tx, ty] = onHall(D, t, 0.88); if (lane(tx, ty) > 1.5) feat("trapped", tx, ty, D.c[2], 1, 0, ang([tx, ty], D.c) * 180 / Math.PI);
	}
	if (!ice && !desert) for (const h of [B, B, B, D, S, T]) {
		const p = place(h, 0.15, 0.85, 1.2, 2); if (!p) continue;
		const a = rr(1.2, 2.6), b = a * rr(0.6, 0.85), yaw = R() * 360, ya = yaw * Math.PI / 180, fl = [];
		for (let i = -3; i <= 3; i++) for (let j = -3; j <= 3; j++) { const u = i / 3, v = j / 3; if (u * u + v * v > 1) continue; const z = floor(h, p[0] + Math.cos(ya) * u * a - Math.sin(ya) * v * b, p[1] + Math.sin(ya) * u * a + Math.cos(ya) * v * b); if (!isNaN(z)) fl.push(z); }
		fl.sort((q, w) => q - w);
		if (fl.length) feat("puddle", p[0], p[1], fl[Math.floor(fl.length * 0.5)] + 0.02, a, b, yaw);
	}
	if (forest) for (let k = 0; k < 5; k++) { const p = place(k < 3 ? B : D, 0.5, 0.9, 1.2, 1); if (p) feat("foxfire", p[0], p[1], p[2], rr(0.5, 0.9), 0, R() * 360); }

	// ---- under a skylight: the fallen roof's rubble, ferns, the rim's rocks up on the ground (cave_layout.mjs dressCave's)
	if (sky) {
		const [tf, th, tr] = sky.talus, cone = (d) => tf + th * Math.max(0, 1 - d / tr), on = (x, y, d) => { const z = caveFloorAt(c, x, y, cone(d)); return isNaN(z) ? cone(d) : z; };
		light(sky.c[0], sky.c[1], tf + th + 1.4, [1, 0.9, 0.78], 9000, sky.r + 12, 1);
		const drop = (kind, d0, d1, s0, s1, h0, h1, sink) => { const a = R() * 6.28, d = d0 + (d1 - d0) * Math.sqrt(R()), x = sky.c[0] + Math.cos(a) * d, y = sky.c[1] + Math.sin(a) * d, s = rr(s0, s1); feat(kind, x, y, on(x, y, d) - sink * s, s, s * rr(h0, h1), R() * 360); };
		for (let k = 0; k < 5; k++) drop("rock", 0, tr * 0.8, 1.0, 1.7, 0.45, 0.7, 0.18);
		for (let k = 0; k < 10; k++) drop("rock", 0, tr, 0.35, 0.85, 0.4, 0.75, 0.05);
		for (let k = 0; k < 30; k++) drop("pebble", 0, tr + 0.8, 0.1, 0.32, 0.45, 0.8, 0);
		if (!hot && !ice) for (let k = 0; k < 9; k++) { const a = R() * 6.28, d = rr(0.3, 1.2) * sky.r, x = sky.c[0] + Math.cos(a) * d, y = sky.c[1] + Math.sin(a) * d; feat("fern", x, y, on(x, y, d), rr(0.55, 1.05), 0, R() * 360); }
		for (let k = 0; k < 9; k++) { const a = k * 6.283 / 9 + rr(-0.2, 0.2), d = sky.r + rr(0.8, 2.2), x = sky.c[0] + Math.cos(a) * d, y = sky.c[1] + Math.sin(a) * d; feat("rimrock", x, y, H(x, y), rr(0.7, 1.6), rr(0.5, 0.9), R() * 360); }
	}
	return { feats, lights, spots };
}

/** A hole in the entry chamber's roof (a player who falls in lives): the day falls in on its heap of fallen rock, off the
 *  ways. Null where the roof is too thick. */
export function cavernSkylight(c, H, seed, chance) {
	const R = rng(seed ^ 0x2f17); for (let k = 0; k < 5; k++) R();
	if (R() > chance) return null;
	const lanes = []; for (const s of c.shapes) if (s.k === "tube") for (let i = 1; i < s.p.length; i++) lanes.push([s.p[i - 1], s.p[i], s.p[i][3] * 0.5]);
	const seg = (x, y, a, b) => { const dx = b[0] - a[0], dy = b[1] - a[1], t = Math.max(0, Math.min(1, ((x - a[0]) * dx + (y - a[1]) * dy) / Math.max(1e-6, dx * dx + dy * dy))); return Math.hypot(x - a[0] - dx * t, y - a[1] - dy * t); };
	for (const role of ["entry", "side", "terrace"]) {
		const h = c.shapes.find((s) => s.role === role);
		for (let k = 0; k < 40; k++) {
			const [x, y] = onHall(h, R() * 6.28, 0.3 + 0.4 * R()), r = 2.3 + 0.9 * R(), th = 2.2 + 0.6 * R(), tr = Math.max(r + 1.6, th * 1.75), g = H(x, y), top = airTop(c, x, y, h.c[2] + 0.3);
			if (!(top > -Infinity) || g - (h.c[2] + th) > 14 || g - top < 3 || lanes.some(([a, b, w]) => seg(x, y, a, b) < tr - 0.8 + w * 0.5)) continue;
			let lo = Infinity; for (let q = 0; q < 8; q++) lo = Math.min(lo, H(x + Math.cos(q * Math.PI / 4) * (r + 2), y + Math.sin(q * Math.PI / 4) * (r + 2)));
			const s = { k: "shaft", role: "skylight", under: role, c: [x, y], r, z: [top - 1.5, Math.max(g, lo) + 3], talus: [h.c[2], +th.toFixed(2), +tr.toFixed(2)] };
			c.shapes.push(s);
			if (floodCave(c).length) { c.shapes.pop(); continue; }
			return s;
		}
	}
	return null;
}

if (process.argv[1]?.replace(/\\/g, "/").endsWith("/cave_cavern.mjs")) {
	const fs = await import("fs"), zlib = await import("zlib");
	const L = JSON.parse(fs.readFileSync(new URL("../../Data/lands/island.json", import.meta.url), "utf8")), hf = L.heightfield, N = hf.samples;
	const raw = zlib.inflateSync(fs.readFileSync(new URL("../../Data/lands/" + hf.file, import.meta.url)));
	const G = (i, j) => (raw.readUInt16LE((Math.min(N - 1, Math.max(0, j)) * N + Math.min(N - 1, Math.max(0, i))) * 2) - hf.offset) / hf.unitsPerMetre;
	const H = (x, y) => { const u = (x - hf.x0) / hf.step, v = (y - hf.y0) / hf.step, i = Math.floor(u), j = Math.floor(v), a = u - i, b = v - j; return (G(i, j) * (1 - a) + G(i + 1, j) * a) * (1 - b) + (G(i, j + 1) * (1 - a) + G(i + 1, j + 1) * a) * b; };
	const want = process.argv.slice(2);
	for (const c of L.caves) {
		if (!/^[vtfspdw]\d$/.test(c.id) || (want.length && !want.includes(c.id))) continue;
		const why = [], tally = {}, t = Date.now(); let b = bestCavern({ mouth: c.mouth, dir: c.dir, seed: 4241 + c.id.charCodeAt(0) * 131 + c.id.charCodeAt(1) * 17, H, clear: () => true, why, tally });
		if (b) { const sky = cavernSkylight(b, H, b.seed, 1), d = dressCavern(b, H, c.biome, b.seed), n = {}; for (const q of d.feats) n[q[0]] = (n[q[0]] || 0) + 1; console.log("   ", c.id, sky ? "skylight over " + sky.under : "no skylight", d.lights.length, "lights", d.spots.veins.length, "veins", JSON.stringify(n), d.feats.some((q) => q.slice(1).some((v) => isNaN(v))) ? "NaN!" : ""); }
		console.log(`${c.id} ${c.name}: ${b ? `size ${b.size}, need ${b.need.toFixed(1)} m, ${(c.mouth[2] - b.deepest).toFixed(0)} m deep, ${b.bridged ? "bridge" : "no bridge"}, ${b.shapes.filter((s) => s.k === "pillar").length} pillars, lake ${b.shapes.find((s) => s.role === "lake")?.r.map((v) => v.toFixed(0)).join("x") || "none"}, laid ${b.laid}, walked ${b.walked}` : "NONE " + JSON.stringify(tally)} (${((Date.now() - t) / 1000).toFixed(1)} s)${why.length ? "\n     " + why.slice(0, 3).join("\n     ") : ""}`);
	}
}
