// The rooms inside Hearthmoot's houses (Raven 12-27: "only some of the houses are enterable"). Every house that was a
// solid box is four walls round a room now: a doorway you walk through with its door swung open, windows that are real
// openings, a floor, a hearth with its chimney, and the furniture of whoever lives or works there. hearthmoot.mjs hands
// over its own block helpers (makeRooms) and calls one builder a kind from building(); everything random here comes from
// this file's own stream, so no house, tree or person in the town moves.
// Furniture goes into roomBlocks (drawn only near: WRRoundIsland.cpp), walls and roofs into the town's own blocks.
export function makeRooms(k) {
	const { block, solidBox, wall, openRoof, frame, fire, FIRE, floorBox, pal, inRoom, C } = k, R = k.rng;
	const { CUBE, CYL, SPH, WOOD, STONE, TINT, beam, darkWood, floorWood, iron, soot, straw, lanternGlow } = C;
	const T = 0.35;   // a house wall's thickness
	const pick = (a) => a[Math.floor(R() * a.length)];
	const linen = pal([196, 184, 158], 0, 0.95, 0, 9), pot = pal([150, 92, 62], 0, 0.75, 0, 0), glazed = pal([96, 108, 92], 0, 0.45, 0, 3), pewter = pal([128, 128, 124], 0.7, 0.4, 0, 2);
	const bread = pal([158, 104, 56], 0, 0.9), herb = pal([88, 92, 52], 0, 0.95, 0, 9), wax = pal([226, 214, 184], 0, 0.6), rope = pal([150, 128, 92], 0, 0.95), sackCol = pal([150, 132, 98], 0, 0.97, 0, 9);
	const wools = [[112, 44, 36], [52, 74, 96], [84, 92, 54], [140, 104, 48], [92, 62, 84], [70, 66, 60]].map((c) => pal(c, 0, 0.97, 0, 9));
	const N = { nosink: true };
	const cube = (F, c, s, colour, o = {}) => block(F, CUBE, TINT, c, s, { colour, nosink: true, ...o });
	const cyl = (F, c, s, colour, o = {}) => block(F, CYL, TINT, c, s, { colour, nosink: true, ...o });
	const ball = (F, c, s, colour, o = {}) => block(F, SPH, TINT, c, s, { colour, nosink: true, ...o });

	// ---- the shell: walls with a doorway and window openings ---------------------------------------------------------
	/** Four walls (outer size w x d, h tall): the front (+y) has the doorway and its windows, the back its own. opens:
	 *  [{ x, w, z0, z1 }] in the house's own metres. up: an upper storey (its walls start on the floor below's). */
	function shell(F, w, d, h, { mat, colour = -1, front = [], back = [], up = false }) {
		const o = { mat, colour, up }, at = (list) => list.map((q) => ({ at: q.x + w / 2, w: q.w, z0: q.z0, z1: q.z1 }));
		wall(F, [-w / 2, d / 2 - T / 2], [w / 2, d / 2 - T / 2], T, h, at(front), o);
		wall(F, [-w / 2, -d / 2 + T / 2], [w / 2, -d / 2 + T / 2], T, h, at(back), o);
		for (const s of [-1, 1]) wall(F, [s * (w / 2 - T / 2), -d / 2 + T], [s * (w / 2 - T / 2), d / 2 - T], T, h, [], o);
	}
	/** A plastered house's stone footing, as a course round the walls with a gap at the door. */
	function footing(F, w, d, doorX, doorW) {
		const a = doorX - doorW / 2 - 0.1, b = doorX + doorW / 2 + 0.1, H = 0.56;
		block(F, CUBE, STONE, [(-w / 2 - 0.05 + a) / 2, d / 2, H / 2], [a + w / 2 + 0.05, 0.1, H]);
		block(F, CUBE, STONE, [(b + w / 2 + 0.05) / 2, d / 2, H / 2], [w / 2 + 0.05 - b, 0.1, H]);
		block(F, CUBE, STONE, [0, -d / 2, H / 2], [w + 0.1, 0.1, H]);
		for (const s of [-1, 1]) block(F, CUBE, STONE, [s * w / 2, 0, H / 2], [0.1, d - 0.1, H]);
	}
	/** A doorway: jambs, a lintel, a worn step, and the door swung right back against the wall inside (to = which side). */
	function openDoor(F, x, yFace, w, h, to = 1, leaves = 1) {
		for (const s of [-1, 1]) cube(F, [x + s * (w / 2 + 0.05), yFace - T / 2 + 0.05, h / 2], [0.12, T + 0.14, h], beam);
		cube(F, [x, yFace + 0.02, h + 0.1], [w + 0.4, 0.18, 0.2], beam);
		block(F, CUBE, STONE, [x, yFace + 0.28, 0.05], [w + 0.4, 0.75, 0.1]);
		inRoom(() => {
			for (const s of leaves === 2 ? [-1, 1] : [to]) {
				const lw = w / leaves, cx = x + s * (w / 2 + lw / 2 + 0.06), y = yFace - T - 0.1, n = Math.max(3, Math.round(lw / 0.28)), bw = lw / n;
				for (let i = 0; i < n; i++) cube(F, [cx - lw / 2 + bw * (i + 0.5), y, h / 2], [bw - 0.012, 0.06, h - 0.06], darkWood);
				for (const z of [0.35, h - 0.4]) cube(F, [cx, y - 0.045, z], [lw - 0.1, 0.03, 0.14], beam);
				cube(F, [cx + s * lw * 0.34, y - 0.05, h * 0.48], [0.05, 0.05, 0.14], iron);
			}
		});
	}
	/** The floor: boards (or stone flags) a hand over the ground, and no grass through it. */
	function floor(F, w, d, stone = false) {
		block(F, CUBE, stone ? STONE : TINT, [0, 0, -0.04], [w - 2 * T + 0.1, d - 2 * T + 0.1, 0.2], { colour: stone ? -1 : floorWood, nosink: true, solid: true });
		floorBox(F, 0, 0, w / 2 - T / 2, d / 2 - T / 2);
	}

	// ---- the furniture ------------------------------------------------------------------------------------------------
	/** A hearth on a wall: G stands on the wall's inner face with +y into the room. top: where its breast ends. */
	function hearth(G, top) {
		for (const s of [-1, 1]) block(G, CUBE, STONE, [s * 0.65, 0.36, 0.65], [0.38, 0.72, 1.3], N);
		block(G, CUBE, STONE, [0, 0.36, 1.46], [1.68, 0.72, 0.34], N);
		cube(G, [0, 0.46, 1.67], [1.9, 0.72, 0.09], darkWood);
		block(G, CUBE, STONE, [0, 0.26, (1.7 + top) / 2], [1.4, 0.52, top - 1.7], N);
		cube(G, [0, 0.05, 0.65], [0.94, 0.08, 1.3], soot);
		block(G, CUBE, STONE, [0, 0.95, 0.06], [1.9, 0.6, 0.1], N);
		for (let i = 0; i < 3; i++) cyl(G, [(i - 1) * 0.16, 0.42, 0.17 + (i === 1 ? 0.09 : 0)], [0.13, 0.13, 0.7], beam, { pitch: 90, yawAdd: (i - 1) * 16 });
		// a pot on its crane, or a spit
		if (R() < 0.7) {
			cube(G, [0.1, 0.5, 1.2], [0.62, 0.03, 0.03], iron); cube(G, [0, 0.5, 1.03], [0.02, 0.02, 0.32], iron);
			ball(G, [0, 0.5, 0.76], [0.36, 0.36, 0.3], iron); cyl(G, [0, 0.5, 0.89], [0.3, 0.3, 0.04], iron);
		}
		for (let i = 0; i < 3; i++) if (R() < 0.7) { const x = -0.6 + i * 0.6 + (R() - 0.5) * 0.2; if (i === 1 && R() < 0.5) { cyl(G, [x, 0.55, 1.8], [0.06, 0.06, 0.16], wax); cyl(G, [x, 0.55, 1.72], [0.13, 0.13, 0.02], pewter); } else cyl(G, [x, 0.55, 1.79], [0.13, 0.13, 0.15 + R() * 0.08], pick([pot, glazed, pewter])); }
		solidBox(G, [0, 0.36, top / 2], [1.7, 0.72, top]);
		fire(FIRE.home, G.at(0, 0.42, 0.28), 0.34);
	}
	const wallFrame = (F, side, w, y) => frame(...F.at(side * (w / 2 - T), y, 0).slice(0, 2), F.z, F.yaw + side * 90);
	/** Its chimney over the roof, straight above the breast. */
	function chimney(F, side, w, y, z0, z1) {
		const x = side * (w / 2 - T - 0.26);
		block(F, CUBE, STONE, [x, y, (z0 + z1) / 2], [0.62, 1.1, z1 - z0], N);
		block(F, CUBE, STONE, [x, y, z1 + 0.06], [0.78, 1.26, 0.14], N);
		for (const s of [-1, 1]) cyl(F, [x, y + s * 0.26, z1 + 0.3], [0.26, 0.26, 0.4], pot);
	}
	function bed(F, x, y, yaw) {
		const G = frame(...F.at(x, y, 0).slice(0, 2), F.z, F.yaw + yaw), wool = pick(wools);
		cube(G, [0, 0, 0.3], [2.0, 1.02, 0.14], beam);
		for (const sx of [-1, 1]) for (const sy of [-1, 1]) cube(G, [sx * 0.96, sy * 0.47, sx < 0 ? 0.5 : 0.34], [0.09, 0.09, sx < 0 ? 1.0 : 0.68], darkWood);
		cube(G, [-0.97, 0, 0.76], [0.05, 0.9, 0.36], beam);
		cube(G, [0.02, 0, 0.44], [1.86, 0.92, 0.16], linen);
		cube(G, [0.3, 0, 0.5], [1.3, 1.04, 0.13], wool);
		cube(G, [-0.33, 0, 0.545], [0.16, 1.04, 0.07], linen);
		ball(G, [-0.7, 0, 0.56], [0.36, 0.68, 0.2], linen);
		solidBox(G, [0, 0, 0.3], [2.0, 1.02, 0.6]);
	}
	function chest(F, x, y, yaw) {
		const G = frame(...F.at(x, y, 0).slice(0, 2), F.z, F.yaw + yaw);
		cube(G, [0, 0, 0.24], [0.92, 0.5, 0.42], beam);
		cyl(G, [0, 0, 0.45], [0.48, 0.48, 0.92], darkWood, { pitch: 90 });
		for (const s of [-0.3, 0.3]) { cube(G, [s, 0, 0.24], [0.05, 0.53, 0.43], iron); cyl(G, [s, 0, 0.45], [0.51, 0.51, 0.05], iron, { pitch: 90 }); }
		cube(G, [0, 0.27, 0.42], [0.12, 0.04, 0.14], iron);
		solidBox(G, [0, 0, 0.33], [0.92, 0.5, 0.66]);
	}
	function tableFor(F, x, y, yaw, len, wid, seats = "stools") {
		const G = frame(...F.at(x, y, 0).slice(0, 2), F.z, F.yaw + yaw);
		cube(G, [0, 0, 0.76], [len, wid, 0.07], darkWood);
		for (const sx of [-1, 1]) { cube(G, [sx * (len / 2 - 0.22), 0, 0.38], [0.09, wid - 0.18, 0.7], beam); cube(G, [sx * (len / 2 - 0.22), 0, 0.05], [0.12, wid - 0.06, 0.08], beam); }
		cube(G, [0, 0, 0.3], [len - 0.4, 0.06, 0.1], beam);
		solidBox(G, [0, 0, 0.4], [len, wid, 0.8]);
		if (seats === "stools") for (let i = 0; i < 3; i++) if (R() < 0.85) stool(G, -len / 3 + i * len / 3 + (R() - 0.5) * 0.2, (i % 2 ? -1 : 1) * (wid / 2 + 0.28));
		if (seats === "benches") for (const s of [-1, 1]) { cube(G, [0, s * (wid / 2 + 0.3), 0.44], [len - 0.2, 0.3, 0.05], beam); for (const sx of [-1, 1]) cube(G, [sx * (len / 2 - 0.35), s * (wid / 2 + 0.3), 0.21], [0.06, 0.26, 0.42], darkWood); }
		return G;
	}
	function stool(F, x, y) {
		cyl(F, [x, y, 0.45], [0.36, 0.36, 0.05], beam);
		for (let i = 0; i < 3; i++) { const a = i * 120 + 20, q = a * Math.PI / 180; cube(F, [x + Math.cos(q) * 0.12, y + Math.sin(q) * 0.12, 0.22], [0.045, 0.045, 0.45], darkWood, { yawAdd: a, pitch: 9 }); }
	}
	/** A meal on a table G (its top at 0.8). */
	function meal(G, len) {
		const n = 2 + Math.floor(R() * 2);
		for (let i = 0; i < n; i++) {
			const x = -len / 2 + len * (i + 0.5) / n + (R() - 0.5) * 0.1, y = (i % 2 ? -1 : 1) * 0.2;
			cyl(G, [x, y, 0.805], [0.24, 0.24, 0.015], R() < 0.5 ? pewter : darkWood);
			if (R() < 0.6) ball(G, [x, y, 0.84], [0.13, 0.1, 0.07], bread);
			cyl(G, [x + 0.19, y * 0.5, 0.86], [0.085, 0.085, 0.13], R() < 0.5 ? pewter : darkWood);
		}
		ball(G, [0.05, 0.02, 0.86], [0.32, 0.18, 0.15], bread, { yawAdd: R() * 90 });
		cyl(G, [-0.18, 0.04, 0.81], [0.12, 0.12, 0.02], pewter); cyl(G, [-0.18, 0.04, 0.89], [0.045, 0.045, 0.15], wax);
	}
	/** Shelves on a wall: G on the wall's face with +y into the room, L long, boards at zs, their wares. */
	function shelves(G, L, zs, wares = "kitchen") {
		for (const s of [-1, 1]) cube(G, [s * (L / 2 - 0.05), 0.15, (zs[0] + zs[zs.length - 1]) / 2 + 0.05], [0.06, 0.28, zs[zs.length - 1] - zs[0] + 0.5], beam);
		for (const z of zs) {
			cube(G, [0, 0.16, z], [L, 0.3, 0.05], darkWood);
			for (let x = -L / 2 + 0.22; x < L / 2 - 0.15; x += 0.24 + R() * 0.12) {
				const r = R();
				if (r < 0.14) continue;
				if (wares === "cloth") cyl(G, [x, 0.17, z + 0.1], [0.15, 0.15, 0.28], pick(wools), { pitch: 90, yawAdd: 90 });
				else if (wares === "bread") ball(G, [x, 0.17, z + 0.09], [0.24, 0.2, 0.14], bread);
				else if (r < 0.4) { ball(G, [x, 0.16, z + 0.12], [0.18, 0.18, 0.2], pick([pot, glazed])); cyl(G, [x, 0.16, z + 0.22], [0.09, 0.09, 0.06], pick([pot, linen])); }
				else if (r < 0.62) cyl(G, [x, 0.08, z + 0.15], [0.24, 0.24, 0.02], pewter, { pitch: 78, yawAdd: 90 });
				else if (r < 0.85) cyl(G, [x, 0.16, z + 0.1], [0.1, 0.1, 0.15], pick([pewter, pot, darkWood]));
				else cube(G, [x, 0.16, z + 0.09], [0.18, 0.2, 0.13], pick([beam, linen]));
			}
		}
	}
	function barrel(F, x, y, lid = true) {
		// (12-28: a bare cylinder with rings; mesh 8 its staves, 9 its hoops)
		const turn = Math.round(((x * 7.31 + y * 3.77) % 1) * 360);
		block(F, 8, 4, [x, y, 0.45], [0.66, 0.66, 0.9], { colour: R() < 0.5 ? beam : darkWood, nosink: true, yawAdd: turn });
		block(F, 9, 4, [x, y, 0.45], [0.66, 0.66, 0.9], { colour: iron, nosink: true, yawAdd: turn });
		if (lid && R() < 0.4) cyl(F, [x, y, 0.97], [0.12, 0.12, 0.16], pewter);
		solidBox(F, [x, y, 0.45], [0.58, 0.58, 0.9]);
	}
	function sacks(F, x, y, n = 2) { for (let i = 0; i < n; i++) { const a = i * 2.2 + R(); block(F, 12, 4, [x + Math.cos(a) * 0.3 * (i ? 1 : 0), y + Math.sin(a) * 0.3 * (i ? 1 : 0), 0.3], [0.5, 0.44, 0.6], { colour: sackCol, yawAdd: R() * 90, nosink: true }); } }
	function rug(F, x, y, sx, sy) { const a = pick(wools), b = pick(wools); cube(F, [x, y, 0.066], [sx, sy, 0.014], a); cube(F, [x, y, 0.072], [sx - 0.3, sy - 0.3, 0.014], b === a ? linen : b); }
	function hangings(F, x, y, z, n = 3) { for (let i = 0; i < n; i++) { const q = x + (i - (n - 1) / 2) * 0.35; cube(F, [q, y, z - 0.15], [0.015, 0.015, 0.3], rope); for (let b = 0; b < 2; b++) cyl(F, [q + (b - 0.5) * 0.07, y, z - 0.42], [0.08, 0.08, 0.3], herb, { roll: (b - 0.5) * 20 }); } }
	/** A lantern hung from the ceiling at z (its own small light, day and night). */
	function lantern(F, x, y, z) {
		cube(F, [x, y, z + 0.32], [0.02, 0.02, 0.4], iron);
		cyl(F, [x, y, z + 0.13], [0.24, 0.24, 0.04], iron); cyl(F, [x, y, z - 0.13], [0.24, 0.24, 0.03], iron);
		for (let i = 0; i < 4; i++) { const a = i * Math.PI / 2; cube(F, [x + Math.cos(a) * 0.1, y + Math.sin(a) * 0.1, z], [0.02, 0.02, 0.26], iron); }
		cyl(F, [x, y, z - 0.03], [0.08, 0.08, 0.16], lanternGlow);
		fire(FIRE.roomLamp, F.at(x, y, z - 0.25), 1);
	}
	function dresser(F, x, y, yaw) {
		const G = frame(...F.at(x, y, 0).slice(0, 2), F.z, F.yaw + yaw);
		cube(G, [0, 0, 0.45], [1.3, 0.44, 0.88], beam); cube(G, [0, 0, 0.91], [1.4, 0.5, 0.05], darkWood);
		for (const s of [-1, 1]) { cube(G, [s * 0.32, 0.23, 0.45], [0.56, 0.03, 0.72], darkWood); cube(G, [s * 0.08, 0.26, 0.5], [0.04, 0.03, 0.08], iron); }
		for (let i = 0; i < 4; i++) if (R() < 0.8) { const q = -0.48 + i * 0.32; if (R() < 0.5) { ball(G, [q, 0, 1.03], [0.2, 0.2, 0.2], pick([pot, glazed])); cyl(G, [q, 0, 1.14], [0.1, 0.1, 0.06], pot); } else cyl(G, [q, 0, 1.0], [0.11, 0.11, 0.14], pewter); }
		solidBox(G, [0, 0, 0.45], [1.36, 0.46, 0.94]);
	}

	// ---- the rooms, a kind each -----------------------------------------------------------------------------------------
	/** Joists under a ceiling at z across a room. */
	function joists(F, w, d, z) { const n = Math.max(3, Math.round((w - 2 * T) / 0.95)); for (let i = 0; i <= n; i++) cube(F, [-w / 2 + T + 0.1 + (w - 2 * T - 0.2) * i / n, 0, z - 0.1], [0.14, d - 2 * T, 0.2], darkWood); }

	/** A cottage's one room (the L-shaped houses' main room too): fire at the +side end, bed at the other. */
	function cottageRoom(F, w, d, h, doorX, side) {
		inRoom(() => {
			floor(F, w, d);
			const x0 = -w / 2 + T, x1 = w / 2 - T, y0 = -d / 2 + T, y1 = d / 2 - T;
			hearth(wallFrame(F, side, w, 0.2), h + 0.5);
			bed(F, -side * (w / 2 - T - 1.08), y0 + 0.58, side > 0 ? 0 : 180);
			chest(F, -side * (w / 2 - T - 2.75), y0 + 0.36, 0);
			dresser(F, side * (w / 4 - 0.1), y0 + 0.3, 0);
			const tx = side * w * 0.09 + (doorX * side > 0 ? -side * 0.4 : 0), G = tableFor(F, tx, -0.25, R() < 0.5 ? 0 : 8 * (R() - 0.5), 1.5, 0.8);
			meal(G, 1.5);
			rug(F, side * (w / 2 - T - 1.75), 0.2, 1.1, 1.7);
			barrel(F, side * (w / 2 - T - 0.42), y1 - 0.42);
			if (R() < 0.7) sacks(F, side * (w / 2 - T - 1.15), y1 - 0.42, 1 + Math.floor(R() * 2));
			if (R() < 0.8) hangings(F, side * (w / 2 - T - 1.5), y0 + 1.0, h - 0.3, 3);
			// a second bed where there is room, a wool wheel or a broom where there isn't
			if (w > 8.4) bed(F, -side * (w / 2 - T - 0.58), y1 - 1.5 < 0.2 ? 0.4 : 0.6, -90);
			cube(F, [side * (w / 2 - T - 0.1), -d / 2 + T + 0.5, 0.75], [0.035, 0.035, 1.5], beam, { roll: 6 });
			cyl(F, [side * (w / 2 - T - 0.1), -d / 2 + T + 0.42, 0.14], [0.2, 0.1, 0.28], straw);
			void x0; void x1;
		});
	}
	/** A two-storey house: the hall below (fire, table, a stair along the back wall), the bedroom above it. */
	function houseRooms(F, w, d, h1, h2) {
		const D = d + 0.5, x0 = -w / 2 + T, y0 = -d / 2 + T, run = 4.3, sx = x0 + 0.75, wide = 1.0;
		const hx0 = sx + 0.9, hx1 = sx + run + 0.02, hy0 = y0, hy1 = y0 + wide + 0.06, th = 0.2, zc = h1 - th / 2;
		// The floor above, round the stair's opening (solid: you walk on it and it keeps the rain off).
		const slab = (ax, bx, ay, by) => { if (bx - ax > 0.02 && by - ay > 0.02) cube(F, [(ax + bx) / 2, (ay + by) / 2, zc], [bx - ax, by - ay, th], floorWood, { solid: true }); };
		slab(-w / 2 + 0.02, w / 2 - 0.02, hy1, D / 2 - 0.02); slab(-w / 2 + 0.02, w / 2 - 0.02, -D / 2 + 0.02, hy0);
		slab(-w / 2 + 0.02, hx0, hy0, hy1); slab(hx1, w / 2 - 0.02, hy0, hy1);
		const U = frame(F.x, F.y, F.z + h1, F.yaw);
		inRoom(() => {
			floor(F, w, d);
			// the stair: treads on two strings, one smooth ramp to walk on
			const n = 14, rise = h1 / n, tread = run / n, deg = Math.atan2(h1, run) * 180 / Math.PI, L = Math.hypot(h1, run);
			for (let i = 0; i < n; i++) cube(F, [sx + tread * (i + 0.5), y0 + wide / 2, rise * (i + 1) - 0.03], [tread + 0.05, wide - 0.08, 0.05], beam);
			for (const s of [0.03, wide - 0.03]) cube(F, [sx + run / 2 + 0.05, y0 + s, h1 / 2 - 0.12], [L, 0.06, 0.3], darkWood, { pitch: deg });
			solidBox(F, [sx + run / 2 + 0.1 * Math.sin(deg * Math.PI / 180), y0 + wide / 2, h1 / 2 - 0.1 * Math.cos(deg * Math.PI / 180)], [L, wide, 0.2], { pitch: deg });
			for (let i = 0; i < 4; i++) cube(F, [sx + run * (i + 0.6) / 4.2, y0 + wide - 0.03, h1 * (i + 0.6) / 4.2 + 0.45], [0.05, 0.05, 0.95], beam);
			cube(F, [sx + run / 2 - 0.1, y0 + wide - 0.03, h1 / 2 + 0.82], [L * 0.86, 0.07, 0.06], darkWood, { pitch: deg });
			// the room below
			hearth(wallFrame(F, 1, w, 0.5), h1 - 0.2);
			for (let i = 0; i <= Math.round(w / 1.1); i++) { const x = -w / 2 + T + 0.1 + (w - 2 * T - 0.2) * i / Math.round(w / 1.1); const a = x > hx0 - 0.1 && x < hx1 + 0.1 ? hy1 + 0.05 : y0; cube(F, [x, (a + d / 2 - T) / 2, h1 - th - 0.09], [0.14, d / 2 - T - a, 0.18], darkWood); }
			const G = tableFor(F, w * 0.1, 0.55, 0, 1.9, 0.85, "benches"); meal(G, 1.9);
			dresser(F, w / 2 - T - 1.6, y0 + 0.3, 0);
			rug(F, w / 2 - T - 1.7, 0.5, 1.1, 1.8);
			barrel(F, sx + run - 0.35, y0 + 0.42, false); barrel(F, sx + run - 1.05, y0 + 0.42, false);
			sacks(F, x0 + 0.5, -0.2, 2);
			shelves(frame(...F.at(x0, 0.7, 0).slice(0, 2), F.z, F.yaw - 90), 1.4, [1.25, 1.7]);
			if (R() < 0.7) barrel(F, w / 2 - T - 0.42, d / 2 - T - 0.42);
			if (R() < 0.7) hangings(F, w * 0.28, y0 + 1.5, h1 - th - 0.15, 4);
			lantern(F, -w * 0.12, 0.7, h1 - 1.05);
			// the bedroom above: the rail round the stair, two beds, a chest, the chimney breast warming it
			for (let i = 0; i <= 3; i++) cube(U, [hx0 + (hx1 - hx0) * i / 3, hy1 + 0.05, 0.47], [0.06, 0.06, 0.94], beam);
			cube(U, [(hx0 + hx1) / 2, hy1 + 0.05, 0.95], [hx1 - hx0 + 0.1, 0.09, 0.06], darkWood); cube(U, [(hx0 + hx1) / 2, hy1 + 0.05, 0.5], [hx1 - hx0, 0.04, 0.05], beam);
			cube(U, [hx0 - 0.02, (hy0 + hy1) / 2, 0.95], [0.09, hy1 - hy0, 0.06], darkWood);
			solidBox(U, [(hx0 + hx1) / 2, hy1 + 0.05, 0.5], [hx1 - hx0 + 0.1, 0.08, 1.0]); solidBox(U, [hx0 - 0.02, (hy0 + hy1) / 2, 0.5], [0.08, hy1 - hy0, 1.0]);
			block(U, CUBE, STONE, [w / 2 - T - 0.26, 0.5, h2 / 2 + 0.3], [0.52, 1.4, h2 + 0.6], N); solidBox(U, [w / 2 - T - 0.26, 0.5, h2 / 2], [0.52, 1.4, h2]);
			bed(U, -w / 2 + T + 1.08, D / 2 - T - 0.62, 0);
			if (R() < 0.8) bed(U, w / 2 - T - 1.08, D / 2 - T - 0.62, 180);
			chest(U, -w / 2 + T + 2.75, D / 2 - T - 0.36, 180);
			dresser(U, w / 2 - T - 1.2, -D / 2 + T + 0.3, 0);
			rug(U, 0, 0.6, 2.0, 1.3);
			lantern(U, -0.3, 0.6, h2 - 1.05);
			shelves(frame(...U.at(x0, 0.4, 0).slice(0, 2), U.z, U.yaw - 90), 1.3, [1.0, 1.45], R() < 0.4 ? "cloth" : "kitchen");
		});
	}
	/** A tall townhouse's ground floor: a shop, its counter across the room, wares on the back wall. */
	function shopRoom(F, w, d, h, doorX) {
		const trade = pick(["bread", "cloth", "kitchen", "kitchen"]), y0 = -d / 2 + T;
		inRoom(() => {
			floor(F, w, d, R() < 0.5);
			joists(F, w, d, h);
			const cw = w - 2 * T - 1.15, cx = -w / 2 + T + cw / 2;
			cube(F, [cx, -0.4, 0.5], [cw, 0.55, 0.94], beam); cube(F, [cx + 0.03, -0.38, 1.0], [cw + 0.12, 0.72, 0.07], darkWood);
			for (let i = 0; i < Math.round(cw / 0.7); i++) cube(F, [cx - cw / 2 + 0.35 + i * (cw - 0.7) / Math.max(1, Math.round(cw / 0.7) - 1), -0.1, 0.52], [0.07, 0.04, 0.8], darkWood);
			solidBox(F, [cx, -0.4, 0.52], [cw + 0.1, 0.7, 1.04]);
			for (let i = 0; i < 5; i++) {
				const x = cx - cw / 2 + 0.4 + i * (cw - 0.8) / 4;
				if (trade === "bread") ball(F, [x, -0.38, 1.1], [0.32, 0.2, 0.15], bread, { yawAdd: R() * 40 });
				else if (trade === "cloth") cube(F, [x, -0.38, 1.08], [0.4, 0.34, 0.1], pick(wools), { yawAdd: (R() - 0.5) * 14 });
				else if (R() < 0.8) { ball(F, [x, -0.38, 1.14], [0.2, 0.2, 0.22], pick([pot, glazed])); cyl(F, [x, -0.38, 1.26], [0.1, 0.1, 0.06], pot); }
			}
			const B = frame(...F.at(0, y0, 0).slice(0, 2), F.z, F.yaw);
			shelves(B, w - 2 * T - 0.5, [0.6, 1.15, 1.7, 2.2], trade);
			for (const s of [-1, 1]) if (R() < 0.8) shelves(frame(...F.at(s * (w / 2 - T), d / 4, 0).slice(0, 2), F.z, F.yaw + s * 90), 1.5, [1.2, 1.7], trade);
			barrel(F, w / 2 - T - 0.4, d / 2 - T - 0.45, false); sacks(F, -w / 2 + T + 0.5, d / 2 - T - 0.5, 2);
			if (R() < 0.6) chest(F, -w / 2 + T + 0.7, y0 + 1.3, 0);
			rug(F, doorX, d / 4 + 0.2, 1.2, 1.9);
			lantern(F, 0, 0.9, h - 0.95); lantern(F, 0, -d / 4, h - 0.95);
		});
	}
	/** A workshop: one open room under its roof; a smith's, a joiner's or a cooper's. */
	function workRoom(F, w, d, h, doorX) {
		const trade = pick(["smith", "joiner", "cooper"]), y0 = -d / 2 + T;
		inRoom(() => {
			floor(F, w, d, true);
			hearth(wallFrame(F, -1, w, 0), h + 0.8);
			const G = tableFor(F, -w * 0.12, y0 + 0.65, 0, 3.0, 0.85, "none");
			for (let i = 0; i < 6; i++) { const x = -1.3 + i * 0.5; if (R() < 0.8) { cube(G, [x, (R() - 0.5) * 0.3, 0.82], [0.05, 0.36, 0.035], beam, { yawAdd: R() * 40 }); cube(G, [x + 0.02, 0.12, 0.83], [0.15, 0.07, 0.07], iron, { yawAdd: R() * 40 }); } }
			// the tools on the wall over it: a board of pegs, hammers, a saw, tongs
			cube(F, [-w * 0.12, y0 + 0.03, 1.55], [3.0, 0.04, 0.75], beam);
			for (let i = 0; i < 8; i++) { const x = -w * 0.12 - 1.3 + i * 0.37; cube(F, [x, y0 + 0.07, 1.52], [0.035, 0.03, 0.42], darkWood); cube(F, [x, y0 + 0.08, i % 3 ? 1.74 : 1.35], [i % 3 ? 0.16 : 0.05, 0.045, i % 3 ? 0.07 : 0.3], iron); }
			if (trade === "smith") {
				cyl(F, [-w / 2 + T + 2.4, 0.5, 0.3], [0.55, 0.55, 0.6], darkWood); cube(F, [-w / 2 + T + 2.4, 0.5, 0.68], [0.3, 0.2, 0.16], iron); cube(F, [-w / 2 + T + 2.4, 0.5, 0.8], [0.62, 0.22, 0.12], iron); block(F, C.CONE, TINT, [-w / 2 + T + 2.8, 0.5, 0.8], [0.12, 0.2, 0.3], { colour: iron, pitch: -90, nosink: true });
				solidBox(F, [-w / 2 + T + 2.4, 0.5, 0.43], [0.5, 0.45, 0.86]);
				barrel(F, -w / 2 + T + 1.3, d / 2 - T - 0.5, false);
			} else {
				// boards leaning in a corner, trestles with a plank across, shavings; a cooper's half-made barrels
				for (let i = 0; i < 6; i++) cube(F, [-w / 2 + T + 0.35 + i * 0.16, d / 2 - T - 0.35, 1.35], [0.13, 0.04, 2.7], i % 2 ? beam : floorWood, { roll: 7 });
				for (const s of [-0.7, 0.7]) { cube(F, [s, 0.4, 0.62], [0.09, 0.9, 0.09], beam); for (const q of [-1, 1]) cube(F, [s, 0.4 + q * 0.28, 0.31], [0.06, 0.06, 0.64], beam, { roll: q * 14 }); }
				cube(F, [0, 0.4, 0.69], [2.4, 0.26, 0.05], floorWood); solidBox(F, [0, 0.4, 0.36], [2.0, 0.5, 0.72]);
				for (let i = 0; i < 7; i++) cube(F, [(R() - 0.5) * 2, 0.4 + (R() - 0.5) * 1.3, 0.075], [0.14, 0.05, 0.02], straw, { yawAdd: R() * 180, pitch: R() * 12 });
				if (trade === "cooper") for (let i = 0; i < 3; i++) barrel(F, w / 2 - T - 0.5 - i * 0.72, y0 + 0.45, false);
			}
			shelves(frame(...F.at(w / 2 - T, -0.4, 0).slice(0, 2), F.z, F.yaw + 90), 2.4, [0.9, 1.45, 2.0]);
			for (let i = 0; i < 3; i++) if (R() < 0.75) cube(F, [w / 2 - T - 0.5 - i * 0.1, d / 2 - T - 0.5, 0.3 + i * 0.56], [0.8 - i * 0.12, 0.7 - i * 0.1, 0.54], i % 2 ? darkWood : beam, { yawAdd: (R() - 0.5) * 14 });
			solidBox(F, [w / 2 - T - 0.5, d / 2 - T - 0.5, 0.5], [0.8, 0.7, 1.0]);
			sacks(F, w / 2 - T - 0.6, d / 4 - 0.2, 2);
			lantern(F, -1.5, 0, h - 1.0); lantern(F, w / 4, 0, h - 1.0);
			void doorX;
		});
	}
	/** A tower house's round room: a ring of wall lengths with the doorway in it; the tower stands on it from z. */
	function towerRoom(F, D, z, doorW, doorH) {
		const n = 16, t = 0.45, r = D / 2 - t / 2, L = 2 * (D / 2) * Math.tan(Math.PI / n) + 0.02;
		for (let i = 0; i < n; i++) {
			const deg = i * 360 / n + 90 + 180 / n;   // (the door between two lengths, at +y)
			if (i === 0 || i === n - 1) continue;
			const a = deg * Math.PI / 180;
			block(F, CUBE, STONE, [Math.cos(a) * r, Math.sin(a) * r, z / 2], [L, t, z], { yawAdd: deg - 90, solid: true });
		}
		// the doorway fills those two lengths: a jamb either side and the wall over it
		const half = L * Math.cos(Math.PI / n), side = half - doorW / 2;
		for (const s of [-1, 1]) block(F, CUBE, STONE, [s * (doorW / 2 + side / 2), r, z / 2], [side + 0.12, t + 0.1, z], { solid: true });
		block(F, CUBE, STONE, [0, r, (doorH + z) / 2], [doorW + 0.1, t + 0.1, z - doorH], { solid: true, nosink: true });
		block(F, CYL, STONE, [0, 0, z + 0.1], [D + 0.36, D + 0.36, 0.3], { nosink: true });
		for (const s of [-1, 1]) cube(F, [s * (doorW / 2 + 0.02), r + 0.05, doorH / 2], [0.12, t + 0.2, doorH], beam);
		cube(F, [0, r + 0.12, doorH + 0.08], [doorW + 0.4, t + 0.16, 0.18], beam);
		block(F, CUBE, STONE, [0, D / 2 + 0.35, 0.05], [doorW + 0.4, 0.8, 0.1]);
		inRoom(() => {
			block(F, CYL, STONE, [0, 0, -0.04], [D - t, D - t, 0.2], { nosink: true });
			solidBox(F, [0, 0, -0.04], [D * 0.68, D * 0.68, 0.2]); solidBox(F, [0, D * 0.4, -0.04], [doorW, D * 0.2, 0.2]);
			floorBox(F, 0, 0, D / 2 - 0.3, D / 2 - 0.3);
			// the door, swung in along the wall
			{ const a = (90 + 38) * Math.PI / 180, q = D / 2 - t - 0.35; cube(F, [Math.cos(a) * q, Math.sin(a) * q, doorH / 2], [doorW - 0.05, 0.07, doorH - 0.05], darkWood, { yawAdd: 38 + 4 }); }
			for (let i = -2; i <= 2; i++) cube(F, [i * 1.05, 0, z - 0.12], [0.2, 2 * Math.sqrt(Math.max(0.1, (D / 2 - t) ** 2 - (i * 1.05) ** 2)), 0.22], darkWood);
			bed(F, -0.3, -D / 2 + t + 0.8, 0);
			const G = tableFor(F, D / 2 - t - 1.15, 0.3, 90, 1.3, 0.7); meal(G, 1.3);
			chest(F, -D / 2 + t + 0.75, 0.1, 90);
			// a ladder up to the hatch, spears in a rack
			const lx = 0.9, ly = -D / 2 + t + 0.55;
			for (const s of [-0.22, 0.22]) cube(F, [lx + 0.65 + s, ly + 0.25, z / 2], [0.07, 0.07, z + 0.1], beam, { roll: 6 });
			for (let i = 1; i < 11; i++) cube(F, [lx + 0.65, ly + 0.25 + (z / 2 - i * z / 11) * -0.1, i * z / 11], [0.46, 0.04, 0.05], darkWood);
			for (let i = 0; i < 4; i++) { const a = (200 + i * 5) * Math.PI / 180, q = D / 2 - t - 0.2; cube(F, [Math.cos(a) * q, Math.sin(a) * q, 1.15], [0.04, 0.04, 2.2], beam); block(F, C.CONE, TINT, [Math.cos(a) * q, Math.sin(a) * q, 2.36], [0.09, 0.09, 0.26], { colour: iron, nosink: true }); }
			lantern(F, 0, 0.2, z - 1.05);
		});
	}
	return { T, shell, footing, openDoor, chimney, cottageRoom, houseRooms, shopRoom, workRoom, towerRoom };
}
