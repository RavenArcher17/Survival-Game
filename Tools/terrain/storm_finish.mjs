// The Storm peaks' ground, finished (12-28). Run by round_ground.mjs last of all, on the whole island's samples:
//  - its coast: the map measures the land's width along circles round the island's middle, and the coast isn't one: near
//    the shore the circle meets only a sliver of the land, and the old land's whole width was squeezed into it (a combed
//    slope 3 km long, a pleated cape, a seam along it with blades up to 118 m high). Mended in the map itself, every
//    camp and road there would move; here the ground is smoothed over ~35 m wherever a step toward the sea slides more
//    than half a step across the old land, and given its own rolls and hollows.
//  - walls one or two samples (4-8 m) thick: a fin like a sheet of card, the ground low on both its sides. Each comes down
//    to 8 m over the higher side. The Nine Spans' piers stay.
//  - its ground's paint: a lone patch of bare rock, scree, lichen or snow (under 8 samples) on ground a walker can stand
//    on, and any left where the coast was smoothed, takes the grass round it (each stood out as a black diamond).
// None comes near a road, a cave's mouth, a camp or one of the land's places: the ground is as it was there.
// Alone, `node Tools/terrain/storm_finish.mjs <out.bin>` does it to Data/lands/island_ground.bin and writes it there (a try).
import fs from "fs";
import path from "path";
import zlib from "zlib";
import { fileURLToPath, pathToFileURL } from "url";
import * as SD from "./storm_desert.mjs";
import { bearingOf, byId, fbm } from "./round_island.mjs";

const root = path.join(path.dirname(fileURLToPath(import.meta.url)), "../..");
const clamp = (v, a, b) => Math.max(a, Math.min(b, v)), smooth = (a, b, v) => { const t = clamp((v - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }, lerp = (a, b, t) => a + (b - a) * t;

/** H: heights (m), S: surface bytes, N x N samples STEP m apart from (-HALF, -HALF); own(k): the land's id there;
 *  roads: the surface numbers left as they are; rock: those of bare rock and the like, only found up high; log(text). */
export function finishStorm({ H, S, N, STEP, HALF, own, roads, rock, log }) {
	const j0 = Math.floor((-4500 + HALF) / STEP), j1 = Math.ceil((-300 + HALF) / STEP), i0 = Math.floor((-5900 + HALF) / STEP), i1 = Math.ceil((-1200 + HALF) / STEP), W = i1 - i0 + 1, T = j1 - j0 + 1;
	// how near a road or a hidden sample is (samples, up to 12): the ground there stays
	const road = new Float32Array(W * T).fill(12);
	for (let b = 0; b < T; b++) for (let a = 0; a < W; a++) { const c = S[(b + j0) * N + a + i0]; if (c === 255 || roads.has(c)) road[b * W + a] = 0; }
	for (const back of [false, true]) for (let q = 0; q < W * T; q++) {
		const m = back ? W * T - 1 - q : q, a = m % W, b = (m - a) / W, d = back ? 1 : -1;
		if (a + d >= 0 && a + d < W) road[m] = Math.min(road[m], road[m + d] + 1);
		if (b + d >= 0 && b + d < T) { road[m] = Math.min(road[m], road[m + d * W] + 1); for (const e of [-1, 1]) if (a + e >= 0 && a + e < W) road[m] = Math.min(road[m], road[m + d * W + e] + 1.41); }
	}
	// --- the coast
	const KEEP = [...byId.storm_peaks.camps.map((c) => [...(Array.isArray(c) ? c : c.at).slice(0, 2), 38]), ...SD.OLD_STORM.sites.filter((q) => q.kind !== "camp").map((q) => [...SD.toRound("storm_peaks", [q.x, q.y]), 24])];
	/** 0 at one of its places, 1 well clear of them all. */
	const clear = (x, y) => { let v = 1; for (const [px, py, r] of KEEP) { const d = Math.hypot(x - px, y - py); if (d < r + 30) v = Math.min(v, smooth(r, r + 30, d)); } return v; };
	const blur = (A, R) => {
		for (let pass = 0; pass < 3; pass++) {
			const B = new Float32Array(W * T), C = new Float32Array(W * T);
			for (let b = 0; b < T; b++) { let s = 0; for (let a = -R; a <= R; a++) s += A[b * W + clamp(a, 0, W - 1)]; for (let a = 0; a < W; a++) { B[b * W + a] = s / (2 * R + 1); s += A[b * W + clamp(a + R + 1, 0, W - 1)] - A[b * W + clamp(a - R, 0, W - 1)]; } }
			for (let a = 0; a < W; a++) { let s = 0; for (let b = -R; b <= R; b++) s += B[clamp(b, 0, T - 1) * W + a]; for (let b = 0; b < T; b++) { C[b * W + a] = s / (2 * R + 1); s += B[clamp(b + R + 1, 0, T - 1) * W + a] - B[clamp(b - R, 0, T - 1) * W + a]; } }
			A = C;
		}
		return A;
	};
	let A = new Float32Array(W * T);
	for (let b = 0; b < T; b++) for (let a = 0; a < W; a++) A[b * W + a] = Math.max(-3, H[(b + j0) * N + a + i0]);
	A = blur(A, 8);
	let M = new Float32Array(W * T);
	for (let b = 0; b < T; b++) for (let a = 0; a < W; a++) {
		const k = (b + j0) * N + a + i0, x = -HALF + (a + i0) * STEP, y = -HALF + (b + j0) * STEP, q = Math.hypot(x, y);
		if (q < 4300 || H[k] < -2 || own(k) !== "storm_peaks") continue;
		const o = SD.fromRound("storm_peaks", [x, y]), p = SD.fromRound("storm_peaks", [x * (1 - 16 / q), y * (1 - 16 / q)]);
		// (3,240 m: the old land's width)
		M[b * W + a] = smooth(0.35, 0.8, Math.abs(clamp(o.v, 0, 1) - clamp(p.v, 0, 1)) * 3240 / 16) || (o.v < 0 || o.v > 1 ? 1 : 0);
	}
	for (let q = 0; q < W * T; q++) M[q] = Math.min(1, M[q] * 3);
	M = blur(M, 5);
	/** The middle height of the 5 x 5 samples round one: one low sample alone isn't shore (it stayed a pit in the grass). */
	const middle = (k) => { const v = []; for (let b = -2; b <= 2; b++) for (let a = -2; a <= 2; a++) v.push(G[k + b * N + a]); return v.sort((p, q) => p - q)[12]; };
	const G = H.slice();
	let coast = 0, most = 0;
	for (let b = 0; b < T; b++) for (let a = 0; a < W; a++) {
		const k = (b + j0) * N + a + i0, x = -HALF + (a + i0) * STEP, y = -HALF + (b + j0) * STEP;
		if (own(k) !== "storm_peaks") continue;
		if (M[b * W + a] < 0.02) continue;
		const mid = middle(k);
		if (mid < 1.5) continue;
		const w = smooth(0.05, 0.5, M[b * W + a]) * smooth(1.5, 3.5, mid) * smooth(2, 9, road[b * W + a]) * clear(x, y);
		if (w <= 0) continue;
		const rise = smooth(3, 25, A[b * W + a]);
		const h = lerp(H[k], Math.max(1.5, A[b * W + a] + rise * (9 * fbm(x / 210, y / 210, 1771, 3) + 3 * fbm(x / 60, y / 60, 1772, 2))), w);
		most = Math.max(most, Math.abs(h - H[k])); H[k] = h; coast++;
		if (w > 0.2 && rock.has(S[k])) S[k] = 0;
	}
	log(`the Storm's coast past its outline smoothed: ${coast} samples (the most ${most.toFixed(0)} m)`);
	// --- the fins
	const NINE = SD.OLD_STORM.bridges.find((q) => q.id === "nine_spans"), p0 = SD.toRound("storm_peaks", NINE.from), p1 = SD.toRound("storm_peaks", NINE.to);
	const onNine = (x, y) => { const dx = p1[0] - p0[0], dy = p1[1] - p0[1], t = clamp(((x - p0[0]) * dx + (y - p0[1]) * dy) / (dx * dx + dy * dy), 0, 1); return Math.hypot(x - p0[0] - dx * t, y - p0[1] - dy * t) < 45; };
	let fins = 0, worst = 0, worstAt = "";
	const DIR = [1, N, N + 1, N - 1];
	for (let pass = 0; pass < 12; pass++) {
		let m = 0;
		for (let b = 3; b < T - 3; b++) for (let a = 3; a < W - 3; a++) {
			const k = (b + j0) * N + a + i0;
			if (H[k] < 8 || S[k] === 255) continue;
			let side = 1e9;
			for (const d of DIR) side = Math.min(side, Math.max(Math.min(H[k - d], H[k - 2 * d]), Math.min(H[k + d], H[k + 2 * d])));
			if (H[k] - side < 14) continue;
			const l = own(k);
			if (l !== "storm_peaks" && l !== "desert") continue;
			const x = -HALF + (a + i0) * STEP, y = -HALF + (b + j0) * STEP;
			if (onNine(x, y) || clear(x, y) < 0.5) continue;
			if (H[k] - side > worst) { worst = H[k] - side; worstAt = `${x}, ${y}`; }
			H[k] = side + 8; m++;
		}
		fins += m;
		if (!m) break;
	}
	log(`the Storm's fins taken down: ${fins} samples (the worst ${worst.toFixed(0)} m at ${worstAt})`);
	// --- the paint
	const seen = new Uint8Array(W * T);
	let lone = 0;
	for (let q = 0; q < W * T; q++) {
		const k0 = (Math.floor(q / W) + j0) * N + (q % W) + i0;
		if (seen[q] || !rock.has(S[k0])) continue;
		const list = [q]; seen[q] = 1;
		for (let n = 0; n < list.length; n++) {
			const a = list[n] % W, b = (list[n] - a) / W;
			for (let db = -1; db <= 1; db++) for (let da = -1; da <= 1; da++) {
				if (a + da < 0 || a + da >= W || b + db < 0 || b + db >= T) continue;
				const m = (b + db) * W + a + da;
				if (!seen[m] && rock.has(S[(b + db + j0) * N + a + da + i0])) { seen[m] = 1; list.push(m); }
			}
		}
		if (list.length >= 8 || own(k0) !== "storm_peaks") continue;
		for (const m of list) {
			const k = (Math.floor(m / W) + j0) * N + (m % W) + i0, sx = (H[k + 1] - H[k - 1]) / (2 * STEP), sy = (H[k + N] - H[k - N]) / (2 * STEP);
			if (Math.hypot(sx, sy) < 0.7) { S[k] = 0; lone++; }
		}
	}
	log(`the Storm's lone patches of rock painted over: ${lone} samples`);
}

if (process.argv[1] && import.meta.url === pathToFileURL(path.resolve(process.argv[1])).href) {
	const N = 3301, STEP = 4, HALF = 6600, raw = zlib.inflateSync(fs.readFileSync(path.join(root, "Data/lands/island_ground.bin")));
	const H = new Float32Array(N * N), S = raw.subarray(N * N * 2);
	for (let k = 0; k < N * N; k++) H[k] = ((raw[k * 2] | (raw[k * 2 + 1] << 8)) - 32768) / 16;
	const own = (k) => { const x = -HALF + (k % N) * STEP, y = -HALF + Math.floor(k / N) * STEP, b = bearingOf(x, y); return b > 281.5 && b < 322 ? "storm_peaks" : b >= 322 ? "desert" : ""; };   // (roughly: round_ground.mjs knows)
	const t = Date.now();
	finishStorm({ H, S, N, STEP, HALF, own, roads: new Set([7, 10, 11, 57, 58, 62]), rock: new Set([89, 90, 91, 92]), log: (s) => console.log(s) });
	for (let k = 0; k < N * N; k++) { const v = clamp(Math.round(32768 + H[k] * 16), 0, 65535); raw[k * 2] = v & 255; raw[k * 2 + 1] = v >> 8; }
	fs.writeFileSync(process.argv[2], zlib.deflateSync(raw, { level: 6 }));
	console.log(((Date.now() - t) / 1000).toFixed(1) + " s");
}
