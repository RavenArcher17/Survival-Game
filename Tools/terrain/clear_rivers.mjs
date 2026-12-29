// Trees and bushes out of the running water (12-28): the forest's dressing was laid before its river's shores were what
// they are now, and trunks stood in midstream. Each that stands in a river, a brook or the Meadow's stream goes straight
// out to dry ground on its side of it, a few metres up the bank, on the ground there. None is taken away and none changes
// its place in its list (a world's save knows a felled tree by its number). Rocks stay where they are. Safe to re-run.
//
//   node Tools/terrain/clear_rivers.mjs        (after round_ground.mjs and the dressing scripts, before far_canopy.mjs)
import fs from "fs";
import path from "path";
import zlib from "zlib";
import { fileURLToPath } from "url";

const root = path.join(path.dirname(fileURLToPath(import.meta.url)), "../..");
const read = (f) => JSON.parse(fs.readFileSync(path.join(root, f), "utf8"));
const N = 3301, raw = zlib.inflateSync(fs.readFileSync(path.join(root, "Data/lands/island_ground.bin"))), H = new Uint16Array(raw.buffer.slice(raw.byteOffset, raw.byteOffset + N * N * 2));
const ground = (x, y) => {
	const fx = (x + 6600) / 4, fy = (y + 6600) / 4, i = Math.max(0, Math.min(N - 2, Math.floor(fx))), j = Math.max(0, Math.min(N - 2, Math.floor(fy))), u = fx - i, v = fy - j, q = (a, b) => H[b * N + a];
	return ((q(i, j) * (1 - u) + q(i + 1, j) * u) * (1 - v) + (q(i, j + 1) * (1 - u) + q(i + 1, j + 1) * u) * v) / 16 - 2048;
};
const lines = read("Data/wildreach_forest.json").rivers.filter((r) => r.pts.length > 3).map((r) => ({ pts: r.pts, w: r.widths }));
lines.push({ pts: read("Data/lands/island.json").lake.stream, w: [7] });
// the lines' segments by 40 m cell
const cells = new Map();
for (const l of lines) for (let i = 0; i + 1 < l.pts.length; i++) {
	const s = { a: l.pts[i], b: l.pts[i + 1], w: l.w[Math.min(i, l.w.length - 1)] }, mx = (s.a[0] + s.b[0]) / 2, my = (s.a[1] + s.b[1]) / 2;
	for (let b = -1; b <= 1; b++) for (let a = -1; a <= 1; a++) { const k = (Math.floor(mx / 40) + a) + "," + (Math.floor(my / 40) + b); if (!cells.has(k)) cells.set(k, []); cells.get(k).push(s); }
}
/** The nearest running water a point stands in (m): the way out of it, or null. */
function wet(x, y) {
	let best = null;
	for (const s of cells.get(Math.floor(x / 40) + "," + Math.floor(y / 40)) || []) {
		const dx = s.b[0] - s.a[0], dy = s.b[1] - s.a[1], l2 = dx * dx + dy * dy || 1, t = Math.max(0, Math.min(1, ((x - s.a[0]) * dx + (y - s.a[1]) * dy) / l2)), px = s.a[0] + dx * t, py = s.a[1] + dy * t, d = Math.hypot(x - px, y - py);
		if (d < s.w / 2 + 3.5 && (!best || d < best.d)) best = { d, px, py, level: s.a[2] + (s.b[2] - s.a[2]) * t, nx: d > 0.05 ? (x - px) / d : -dy / Math.sqrt(l2), ny: d > 0.05 ? (y - py) / d : dx / Math.sqrt(l2) };
	}
	return best && best.level > ground(x, y) - 0.15 ? best : null;
}
const file = path.join(root, "Data/wildreach_dressing.json"), D = JSON.parse(fs.readFileSync(file, "utf8")), moved = {};
for (const [kind, a] of Object.entries(D.instances)) {
	if (/rock|boulder|rubble|column|blade|serac|stone|pebble/.test(kind)) continue;
	for (let i = 0; i + 4 < a.length; i += 5) {
		const w = wet(a[i] / 100, a[i + 1] / 100);
		if (!w) continue;
		for (const s of [1, -1]) {
			let ok = false;
			for (let r = w.d + 1; r < w.d + 40; r += 0.5) {
				const x = w.px + w.nx * r * s, y = w.py + w.ny * r * s, g = ground(x, y);
				if (g < w.level + 0.5 || wet(x, y)) continue;
				const e = r + 1 + ((i * 7919) % 100) / 100 * 4, ex = w.px + w.nx * e * s, ey = w.py + w.ny * e * s;
				if (wet(ex, ey)) continue;
				a[i + 2] = Math.round(a[i + 2] + (ground(ex, ey) - ground(a[i] / 100, a[i + 1] / 100)) * 100); a[i] = Math.round(ex * 100); a[i + 1] = Math.round(ey * 100);
				ok = true; moved[kind] = (moved[kind] || 0) + 1; break;
			}
			if (ok) break;
		}
	}
}
fs.writeFileSync(file, JSON.stringify(D));
console.log("moved out of the water:", JSON.stringify(moved));
// The forest floor's own pieces (fallen leaves, moss, low plants: drawing only, no save knows them) that lay on the water go.
const gf = path.join(root, "Data/wildreach_forest_ground.json"), G = JSON.parse(fs.readFileSync(gf, "utf8")), gone = {};
for (const [kind, a] of Object.entries(G.kinds)) {
	const keep = [];
	for (let i = 0; i + 6 < a.length; i += 7) {
		const w = wet(a[i] / 100, a[i + 1] / 100);
		if (w && w.level > ground(a[i] / 100, a[i + 1] / 100) + 0.05) gone[kind] = (gone[kind] || 0) + 1;
		else for (let k = 0; k < 7; k++) keep.push(a[i + k]);
	}
	G.kinds[kind] = keep;
}
if (Object.keys(gone).length) fs.writeFileSync(gf, JSON.stringify(G));
console.log("floor pieces taken off the water:", JSON.stringify(gone));
