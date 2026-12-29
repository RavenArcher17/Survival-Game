// The Otter Steps on the round island (12-28): the stream's bed runs down evenly there, while its falls (kept from the
// Old Island's valley) stood 3 m over the water, some facing up the hill and two of them off the stream altogether:
// white boards in the air. This lays the stream's level in low steps down its steepest stretch, each a pool held level
// behind a sill and a drop to the next, and puts the five otter_N falls on those sills facing down the stream. WRRiver
// draws the water (white where it is steep), WRForestSceneryLandmarks' Fall the sill's boulders and the pour between.
// The bed is not touched. Worked out from the ground each time: safe to re-run.
//
//   node Tools/terrain/otter_steps.mjs        (after round_ground.mjs and forest_swamp_content.mjs)
import fs from "fs";
import path from "path";
import zlib from "zlib";
import { fileURLToPath } from "url";

const root = path.join(path.dirname(fileURLToPath(import.meta.url)), "../..");
const N = 3301, raw = zlib.inflateSync(fs.readFileSync(path.join(root, "Data/lands/island_ground.bin"))), H = new Uint16Array(raw.buffer.slice(raw.byteOffset, raw.byteOffset + N * N * 2));
const ground = (x, y) => {
	const fx = (x + 6600) / 4, fy = (y + 6600) / 4, i = Math.floor(fx), j = Math.floor(fy), u = fx - i, v = fy - j, q = (a, b) => H[b * N + a];
	return ((q(i, j) * (1 - u) + q(i + 1, j) * u) * (1 - v) + (q(i, j + 1) * (1 - u) + q(i + 1, j + 1) * u) * v) / 16 - 2048;
};
const DEPTH = 0.9, UP = 0.42, DOWN = 0.38, POOL = 11, RUN = 7, APART = 24, STEPS = 5;
const file = path.join(root, "Data/wildreach_forest.json"), text = fs.readFileSync(file, "utf8"), D = JSON.parse(text);
const r = D.rivers.find((q) => q.id === "otter_steps");
// its line as forest_swamp_content.mjs laid it (kept beside the stepped one, so a second run starts from the same)
if (!r.plain) r.plain = { pts: r.pts, widths: r.widths };
const line = r.plain.pts.map((p) => [p[0], p[1]]);
const dist = (a, b) => Math.hypot(a[0] - b[0], a[1] - b[1]);
const S = [0];
for (let i = 1; i < line.length; i++) S.push(S[i - 1] + dist(line[i], line[i - 1]));
const at = (s) => { let i = 1; while (i < line.length - 1 && S[i] < s) i++; const t = Math.max(0, Math.min(1, (s - S[i - 1]) / (S[i] - S[i - 1] || 1))), a = line[i - 1], b = line[i]; return [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]; };
const wide = (s) => { const w = r.plain.widths; return w[Math.min(w.length - 1, Math.round((s / S.at(-1)) * (w.length - 1)))]; };
const total = S.at(-1), fine = [];
for (let s = 0; s <= total; s += 2) { const p = at(s); fine.push({ s, p, w: wide(s), z: ground(p[0], p[1]) + DEPTH }); }
// the bed's level eased over 14 m (the ground is laid in 4 m squares)
const base = fine.map((f, i) => { let a = 0, n = 0; for (let k = -3; k <= 3; k++) if (fine[i + k]) { a += fine[i + k].z; n++; } return a / n; });
// the steepest stretch long enough for the steps by the place named for them (the water runs up the line's index or down)
const site = D.sites.find((s) => /otter_steps/.test(s.id || s.kind || "")), NEAR = 70;
const span = Math.round((APART * (STEPS + 0.5)) / 2);
let best = null;
for (let i = 0; i + span < fine.length; i++) { const d = base[i + span] - base[i], m = fine[i + (span >> 1)].p; if (site && dist(m, [site.x ?? site.at[0], site.y ?? site.at[1]]) > NEAR) continue; if (!best || Math.abs(d) > Math.abs(best.d)) best = { i, d }; }
const down = best.d > 0 ? -1 : 1;                      // +1: the line runs downstream
const lips = [];
for (let k = 0; k < STEPS; k++) lips.push(best.i + Math.round((APART * (k + 0.6)) / 2));
const z = base.map((b, i) => {
	let o = 0;
	for (const l of lips) {
		const up = (i - l) * -down * 2;                // metres upstream of this lip (negative: below it)
		if (up >= 0 && up < POOL) o = Math.max(o, UP * (1 - up / POOL));
		else if (up < 0 && -up < RUN) o = Math.min(o || 0, -DOWN * (1 - -up / RUN));
	}
	return b + o;
});
// each drop within 40 cm of the line, half way between two of its points: WRRiver keeps it sharp there (its sills)
const sills = new Set(lips.map((l) => Math.min(l, l + down))), pts = [], widths = [];
fine.forEach((f, i) => {
	pts.push([+f.p[0].toFixed(1), +f.p[1].toFixed(1), +z[i].toFixed(2)]); widths.push(+f.w.toFixed(1));
	if (!sills.has(i)) return;
	for (const [s, k] of [[0.8, i], [1.2, i + 1]]) { const p = at(f.s + s); pts.push([+p[0].toFixed(2), +p[1].toFixed(2), +z[k].toFixed(2)]); widths.push(+f.w.toFixed(1)); }
});
r.pts = pts; r.widths = widths;
lips.sort((a, b) => (b - a) * down);                   // otter_1 the lowest, as they were
lips.forEach((l, k) => {
	const F = D.falls.find((q) => q.id === "otter_" + (k + 1)), a = fine[l], b = fine[l + down];
	const dx = (b.p[0] - a.p[0]) / 2, dy = (b.p[1] - a.p[1]) / 2;
	F.top = [+(a.p[0] + dx).toFixed(2), +(a.p[1] + dy).toFixed(2), +z[l].toFixed(2)];
	F.bottom = [+(a.p[0] + dx * 1.9).toFixed(2), +(a.p[1] + dy * 1.9).toFixed(2), +z[l + down].toFixed(2)];
	F.width = Math.max(4, Math.round(a.w * 10) / 10);
	console.log(F.id, F.top.join(" "), "->", F.bottom.join(" "), "width", F.width);
});
fs.writeFileSync(file, JSON.stringify(D) + (text.endsWith("\n") ? "\n" : ""));
