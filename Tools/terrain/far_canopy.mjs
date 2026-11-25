// The far canopy (slices 4 and 5): the round island's woods as they read from far off. The forest's and the swamp's
// trees are drawn to ~650-750 m (their kinds' cull x world.decorationDistanceScale); past that the Ancient forest was
// open grass from the meadow, the sea and the peaks (only its giants stood, the skyline). This lays a blanket over
// the crowns of the very trees the dressing places: an 8 m grid, each cell the highest crown top over it (each tree a
// dome of its drawn height and crown, its kind's colour), drawn by AWRFarCanopy past the trees' reach (its material
// fades it in with distance, M_FarCanopy) with a skirt down to the ground round its edges.
//   node Tools/terrain/far_canopy.mjs   (after forest_swamp_dressing.mjs)
// Writes Data/lands/island_canopy.bin (deflated: per cell a uint16 crown top, 16 units a metre over -2048 m, 0 for
// none; then a byte per cell, the kind: 1 broadleaf, 2 alder, 3 holly, 4 cypress, 5 mangrove) and its header in
// Data/wildreach_canopy.json.
import fs from "fs";
import path from "path";
import zlib from "zlib";
import { fileURLToPath } from "url";
import * as RI from "./round_island.mjs";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
const read = (p) => JSON.parse(fs.readFileSync(path.join(root, p), "utf8"));
const DRESS = read("Data/wildreach_dressing.json").instances, ART = read("Data/forest_art.json").kinds;
const CELL = 8, UNITS = 16, OFFSET = 2048;

// Each tree kind: its look's drawn height (m) and crown radius (m) from the instance's scale, and its canopy kind.
// (The scans as WRForestArt::Place fits them: scale x the tree kit's species height over the scan's own, at most
// maxFit x the scan; the crown the scan's width at that fit. The swamp's trees are the same scans: cypress as alder,
// mangrove as holly, WRWorldDressing ForestDressKinds.)
const KIT_H = { oak: 22, beech: 28, lime: 30, alder: 18, ash: 26, holly: 9 };
const scan = (kind, species) => (S, i) => {
	const A = ART[kind], M = A.meshes[i % A.meshes.length], mh = M.height / 100, mw = M.width / 100;
	const fit = Math.min(S * KIT_H[species] / mh, A.maxFit || Infinity);
	return [mh * fit, mw * fit * 0.5];
};
const TREES = {
	forest_oak: [scan("forest_oak", "oak"), 1], forest_beech: [scan("forest_beech", "beech"), 1], forest_lime: [scan("forest_lime", "lime"), 1],
	forest_ash: [scan("forest_ash", "ash"), 1],
	forest_alder: [scan("forest_alder", "alder"), 2], forest_alder_lean: [scan("forest_alder_lean", "alder"), 2],
	forest_holly: [scan("forest_holly", "holly"), 3],
	swamp_cypress: [scan("swamp_cypress", "alder"), 4], swamp_mangrove: [scan("swamp_mangrove", "holly"), 5],
};

// The grid over the forest's and the swamp's wedges.
const polys = ["forest", "swamp"].map((id) => RI.byId[id].polygon);
const xs = polys.flat().map((p) => p[0]), ys = polys.flat().map((p) => p[1]);
const x0 = Math.floor(Math.min(...xs) / CELL) * CELL - CELL * 4, y0 = Math.floor(Math.min(...ys) / CELL) * CELL - CELL * 4;
const W = Math.ceil((Math.max(...xs) - x0) / CELL) + 8, H = Math.ceil((Math.max(...ys) - y0) / CELL) + 8;
const TOP = new Float32Array(W * H).fill(-Infinity), KIND = new Uint8Array(W * H);
let trees = 0;
for (const [kind, [size, k]] of Object.entries(TREES)) {
	const A = DRESS[kind];
	if (!A) continue;
	for (let n = 0, i = 0; i + 4 < A.length; i += 5, n++) {
		const x = A[i] / 100, y = A[i + 1] / 100, g = A[i + 2] / 100, [h, r] = size(A[i + 4], n);
		if (h < 4) continue;
		trees++;
		// a dome: the crown's top over the trunk, falling a third of the crown's depth to its rim
		const ci = (x - x0) / CELL, cj = (y - y0) / CELL, rc = r / CELL;
		for (let j = Math.floor(cj - rc); j <= Math.ceil(cj + rc); j++) for (let ii = Math.floor(ci - rc); ii <= Math.ceil(ci + rc); ii++) {
			if (ii < 0 || j < 0 || ii >= W || j >= H) continue;
			const d = Math.hypot(ii + 0.5 - ci, j + 0.5 - cj) * CELL / r;
			if (d > 1.15) continue;
			const top = g + h * (1 - 0.3 * Math.min(1, d) * Math.min(1, d));
			const c = j * W + ii;
			if (top > TOP[c]) { TOP[c] = top; KIND[c] = k; }
		}
	}
}
// Woods, not trees: a cell is canopy where the crowns cover at least 40% of the 7 x 7 cells round it (lone trees and
// small clumps read as nothing at that range; a cell alone drew a pointed cone, a clump a heap of them), and a gap
// inside the woods (covered round it at 60%) closes over with its neighbours' tops. Then the tops eased with their
// neighbours' (crowns read as rounded masses from far off, not as peaks).
const R3 = 3, has = (c) => TOP[c] !== -Infinity;
const cover = new Float32Array(W * H);
for (let j = R3; j < H - R3; j++) for (let i = R3; i < W - R3; i++) {
	let n = 0;
	for (let b = -R3; b <= R3; b++) for (let a = -R3; a <= R3; a++) if (has((j + b) * W + i + a)) n++;
	cover[j * W + i] = n / ((2 * R3 + 1) * (2 * R3 + 1));
}
const top = new Float32Array(W * H).fill(-Infinity), kinds = new Uint8Array(W * H);
for (let j = 1; j < H - 1; j++) for (let i = 1; i < W - 1; i++) {
	const c = j * W + i;
	if (has(c) && cover[c] >= 0.4) { top[c] = TOP[c]; kinds[c] = KIND[c]; continue; }
	if (!has(c) && cover[c] >= 0.6) {
		let s = 0, w = 0, k = 0;
		for (let b = -1; b <= 1; b++) for (let a = -1; a <= 1; a++) { const q = c + b * W + a; if (has(q)) { s += TOP[q]; w++; k = KIND[q]; } }
		if (w) { top[c] = s / w - 1; kinds[c] = k; }
	}
}
const out = new Uint16Array(W * H);
let cells = 0;
for (let j = 1; j < H - 1; j++) for (let i = 1; i < W - 1; i++) {
	const c = j * W + i;
	if (top[c] === -Infinity) continue;
	let s = 0, w = 0;
	for (let b = -1; b <= 1; b++) for (let a = -1; a <= 1; a++) { const q = c + b * W + a; if (top[q] !== -Infinity) { const k = a || b ? 1 : 2; s += top[q] * k; w += k; } }
	out[c] = Math.max(1, Math.round((s / w + OFFSET) * UNITS));
	cells++;
}
const bin = zlib.deflateSync(Buffer.concat([Buffer.from(out.buffer), Buffer.from(kinds.buffer)]), { level: 9 });
fs.writeFileSync(path.join(root, "Data/lands/island_canopy.bin"), bin);
fs.writeFileSync(path.join(root, "Data/wildreach_canopy.json"), JSON.stringify({
	_comment: "Generated by Tools/terrain/far_canopy.mjs (edit the script, not this file): the round island's woods as a blanket over their crowns, drawn past the trees' own reach (AWRFarCanopy). file: per cell a uint16 crown top (units a metre over -offset m, 0 none), then a byte per cell, its kind (1 broadleaf, 2 alder, 3 holly, 4 cypress, 5 mangrove). x0, y0, cell: map metres.",
	map: "L_Wildreach", file: "island_canopy.bin", x0, y0, cell: CELL, width: W, height: H, unitsPerMetre: UNITS, offset: OFFSET,
}));
console.log(`far canopy: ${trees} trees, ${cells} cells (${(cells * CELL * CELL / 1e6).toFixed(2)} km2) on ${W} x ${H}, ${(bin.length / 1024).toFixed(0)} KB`);
