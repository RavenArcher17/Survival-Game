// Places that must stand level (12-28): a walled garden with pools can't lie on a dune's side (the Sevenfold Wells hung over
// theirs, the ground rising 7 m across it). Each is cut or filled to the height of its middle, out to `level` m, and eased into
// the land round it over `ease` m more.
//
// round_ground.mjs runs levelPlaces last of all, on the whole island's samples (the content scripts then read the level ground).
// Alone, `node Tools/terrain/level_places.mjs <id> ...`, it does the ones named (new to the list) to
// Data/lands/island_ground.bin and moves whatever the data files stand there up or down with the ground. Name only new ones:
// a place done before would have its easing eased again, a little steeper each time.
import fs from "fs";
import path from "path";
import zlib from "zlib";
import { fileURLToPath, pathToFileURL } from "url";

export const PLACES = [
	{ id: "sevenfold_wells", x: -1048.6, y: -3459.4, level: 44, ease: 34 },
	// The shrines that stood on a slope (12-28: the Glass Scar's had 22 m of mountain across its stones): a ledge each.
	...[["glass_scar", -3634.5, -1098.8, 16], ["glasswall", -5003, -376, 16], ["strikerock", -4325.3, -1822.1, 14], ["ring_shrine", -460.5, 3344.4, 14], ["kipuka", -4770, 770, 12],
		["craterrim", -4987, 108, 12], ["greywood_shrine", -1279, 3251.1, 12], ["crevasse", 3526, 230, 12], ["ocean_gate", 1814.8, 3889.4, 12], ["glacier", 4443, 548, 12],
		["east_gate_shrine", -2800.6, 3643.2, 12], ["windgap", -4093.7, -2841, 12], ["gy_lantern", -251.1, 4660.2, 12], ["desert_canyon", -1741.5, -3004.4, 10]].map(([id, x, y, ease]) => ({ id, x, y, level: 9, ease })),
];
const smooth = (t) => { t = Math.min(1, Math.max(0, t)); return t * t * (3 - 2 * t); };

/** H: heights (m), N x N samples STEP m apart from (-HALF, -HALF). Returns each place's [lowest, highest] change (m). */
export function levelPlaces({ H, N, STEP, HALF, log = () => {}, only = null }) {
	const at = (x, y) => { const fx = (x + HALF) / STEP, fy = (y + HALF) / STEP, i = Math.floor(fx), j = Math.floor(fy), u = fx - i, v = fy - j; return (H[j * N + i] * (1 - u) + H[j * N + i + 1] * u) * (1 - v) + (H[(j + 1) * N + i] * (1 - u) + H[(j + 1) * N + i + 1] * u) * v; };
	for (const p of PLACES) {
		if (only && !only.includes(p.id)) continue;
		const to = at(p.x, p.y), R = p.level + p.ease;
		let lo = 0, hi = 0;
		for (let j = Math.floor((p.y - R + HALF) / STEP); j <= Math.ceil((p.y + R + HALF) / STEP); j++) for (let i = Math.floor((p.x - R + HALF) / STEP); i <= Math.ceil((p.x + R + HALF) / STEP); i++) {
			const d = Math.hypot(i * STEP - HALF - p.x, j * STEP - HALF - p.y), w = 1 - smooth((d - p.level) / p.ease);
			if (w <= 0) continue;
			const was = H[j * N + i], now = was + (to - was) * w;
			H[j * N + i] = now; lo = Math.min(lo, now - was); hi = Math.max(hi, now - was);
		}
		log(`level ground for ${p.id}: ${to.toFixed(1)} m, cut up to ${(-lo).toFixed(1)}, filled up to ${hi.toFixed(1)}`);
	}
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
	const root = path.join(path.dirname(fileURLToPath(import.meta.url)), "../.."), file = path.join(root, "Data/lands/island_ground.bin");
	const N = 3301, STEP = 4, HALF = 6600, raw = zlib.inflateSync(fs.readFileSync(file)), Q = new Uint16Array(raw.buffer.slice(raw.byteOffset, raw.byteOffset + N * N * 2)), H = new Float32Array(N * N);
	for (let k = 0; k < N * N; k++) H[k] = (Q[k] - 32768) / 16;
	const old = H.slice(), read = (A, x, y) => { const fx = (x + HALF) / STEP, fy = (y + HALF) / STEP, i = Math.floor(fx), j = Math.floor(fy), u = fx - i, v = fy - j; return (A[j * N + i] * (1 - u) + A[j * N + i + 1] * u) * (1 - v) + (A[(j + 1) * N + i] * (1 - u) + A[(j + 1) * N + i + 1] * u) * v; };
	const only = process.argv.slice(2);
	if (!only.length) { console.log("Name the places to level: " + PLACES.map((p) => p.id).join(" ")); process.exit(1); }
	levelPlaces({ H, N, STEP, HALF, log: console.log, only });
	for (let k = 0; k < N * N; k++) if (H[k] !== old[k]) Q[k] = Math.round(H[k] * 16 + 32768);
	for (let k = 0; k < N * N; k++) H[k] = (Q[k] - 32768) / 16;
	Buffer.from(Q.buffer).copy(raw, 0);
	const inside = (x, y) => PLACES.some((p) => Math.hypot(x - p.x, y - p.y) < p.level + p.ease + 4);
	for (const f of fs.readdirSync(path.join(root, "Data")).filter((n) => /^wildreach_.*\.json$/.test(n))) {
		const text = fs.readFileSync(path.join(root, "Data", f), "utf8"), J = JSON.parse(text);
		let moved = 0;
		/** z's change if x, y, z (m, or cm) stands on the ground there: 0 if it doesn't. */
		const shift = (x, y, z) => {
			if (![x, y, z].every((v) => typeof v === "number")) return 0;
			for (const s of [1, 100]) if (inside(x / s, y / s) && Math.abs(z / s - read(old, x / s, y / s)) < 6) return (read(H, x / s, y / s) - read(old, x / s, y / s)) * s;
			return 0;
		};
		const walk = (q) => {
			if (Array.isArray(q)) {
				if (q.length > 40 && typeof q[0] === "number") { for (const n of [5, 7]) if (q.length % n === 0) { for (let i = 0; i < q.length; i += n) { const d = shift(q[i], q[i + 1], q[i + 2]); if (Math.abs(d) > 0.02) { q[i + 2] = Math.round(q[i + 2] + d); moved++; } } break; } return; }
				if (q.length >= 3 && typeof q[0] === "number") { const d = shift(q[0], q[1], q[2]); if (Math.abs(d) > 0.02) { q[2] = +(q[2] + d).toFixed(2); moved++; } return; }
				q.forEach(walk); return;
			}
			if (!q || typeof q !== "object") return;
			const d = shift(q.x, q.y, q.z);
			if (Math.abs(d) > 0.02) { q.z = +(q.z + d).toFixed(2); moved++; }
			for (const k in q) walk(q[k]);
		};
		walk(J);
		if (!moved) continue;
		const out = JSON.stringify(J), same = JSON.stringify(JSON.parse(text)) === text.trimEnd();
		if (!same) { console.log(`${f}: ${moved} would move, but it isn't one line of plain JSON: re-run its content script`); continue; }
		fs.writeFileSync(path.join(root, "Data", f), out + (text.endsWith("\n") ? "\n" : ""));
		console.log(`${f}: ${moved} moved with the ground`);
	}
	fs.writeFileSync(file, zlib.deflateSync(raw, { level: 9 }));
}
