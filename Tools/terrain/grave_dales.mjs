// The Graveyard's dales (12-27). The map squeezes the old Graveyard's width about 2x onto the round island and keeps its
// heights, so its coombes came out as five or six trenches side by side from the Rows to the sea, 30-50 m deep with walls
// of 40-60 degrees: a land you couldn't cross on foot, its walled graveyards hung over the edges. Here the trenches are
// filled most of the way: over the ground lies the smooth sheet its ridges hold up (a soft maximum of the ground round
// each spot), and every spot is raised toward it, keeping `keep` of its depth. The ridges stay where they were, so the
// catacombs keep their chalk; the coombes are shallow dales. Toward the sea the fill thins out over `shore` metres, so
// each dale still comes out on its beach, down a slope and not over a wall.
//   fillDales({ H, N, step, inLand, weight, seaLevel }) changes H; returns { filled, most }.
export function fillDales({ H, N, step, inLand, weight = () => 1, seaLevel = 0, keep = 0.2, sigma = 90, soft = 9, shore = 190, shoreFrom = 15 }) {
	let i0 = N, i1 = 0, j0 = N, j1 = 0;
	for (let j = 0; j < N; j++) for (let i = 0; i < N; i++) if (inLand(j * N + i)) { if (i < i0) i0 = i; if (i > i1) i1 = i; if (j < j0) j0 = j; if (j > j1) j1 = j; }
	const pad = Math.ceil(3 * sigma / step);
	i0 = Math.max(0, i0 - pad); j0 = Math.max(0, j0 - pad); i1 = Math.min(N - 1, i1 + pad); j1 = Math.min(N - 1, j1 + pad);
	const w = i1 - i0 + 1, h = j1 - j0 + 1, at = (i, j) => (j + j0) * N + i + i0;
	// The land only (the sea's floor under the sheet would pull it down at the cliffs), and how far each spot is inland.
	const land = new Float32Array(w * h), far = new Float32Array(w * h).fill(1e9);
	for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) { const z = H[at(i, j)]; if (z > seaLevel + 0.6) land[j * w + i] = 1; else far[j * w + i] = 0; }
	const relax = (k, n, d) => { if (far[n] + d < far[k]) far[k] = far[n] + d; }, D = Math.SQRT2 * step;
	for (let j = 1; j < h - 1; j++) for (let i = 1; i < w - 1; i++) { const k = j * w + i; relax(k, k - 1, step); relax(k, k - w, step); relax(k, k - w - 1, D); relax(k, k - w + 1, D); }
	for (let j = h - 2; j > 0; j--) for (let i = w - 2; i > 0; i--) { const k = j * w + i; relax(k, k + 1, step); relax(k, k + w, step); relax(k, k + w + 1, D); relax(k, k + w - 1, D); }
	const R = pad, G = new Float32Array(R + 1);
	for (let r = 0; r <= R; r++) G[r] = Math.exp(-0.5 * (r * step / sigma) ** 2);
	const blur = (src) => {   // the weighted mean over the land samples only
		const pass = (V, W) => {
			const V1 = new Float32Array(w * h), W1 = new Float32Array(w * h), V2 = new Float32Array(w * h), W2 = new Float32Array(w * h);
			for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) { let v = 0, m = 0; for (let r = -R; r <= R; r++) { const q = i + r; if (q < 0 || q >= w) continue; const g = G[r < 0 ? -r : r]; v += g * V[j * w + q]; m += g * W[j * w + q]; } V1[j * w + i] = v; W1[j * w + i] = m; }
			for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) { let v = 0, m = 0; for (let r = -R; r <= R; r++) { const q = j + r; if (q < 0 || q >= h) continue; const g = G[r < 0 ? -r : r]; v += g * V1[q * w + i]; m += g * W1[q * w + i]; } V2[j * w + i] = v; W2[j * w + i] = m; }
			return [V2, W2];
		};
		const V = new Float32Array(w * h);
		for (let k = 0; k < w * h; k++) V[k] = src[k] * land[k];
		const [A, B] = pass(V, land);
		for (let k = 0; k < w * h; k++) A[k] = B[k] > 1e-6 ? A[k] / B[k] : 0;
		return A;
	};
	const Z = new Float32Array(w * h);
	for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) Z[j * w + i] = H[at(i, j)];
	const mean = blur(Z), up = new Float32Array(w * h);
	for (let k = 0; k < w * h; k++) up[k] = Math.exp(Math.min(20, (Z[k] - mean[k]) / soft));
	const top = blur(up);
	const ease = (a, b, v) => { const t = Math.min(1, Math.max(0, (v - a) / (b - a))); return t * t * (3 - 2 * t); };
	let filled = 0, most = 0;
	for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) {
		const k = j * w + i, n = at(i, j);
		if (!land[k] || !inLand(n)) continue;
		const sheet = mean[k] + soft * Math.log(Math.max(1e-6, top[k]));
		const deep = sheet - Z[k], f = weight(n) * ease(shoreFrom, shore, far[k]);
		if (f <= 0) continue;
		// (a ridge over the sheet comes down by a quarter of what it stands over it: its own flanks were as steep)
		const add = deep > 0 ? deep * (1 - keep) * f : deep * 0.25 * f;
		H[n] += add;
		if (add > 0.5) filled++;
		most = Math.max(most, add);
	}
	return { filled, most };
}

// ---- the winterbourne ------------------------------------------------------------------------------------------------
// The Graveyard's chalk stream had nine points strung straight over the land (its old bed went with the squeeze), so its
// water lay on hillsides. Here it finds the dale's floor from its spring to the sea: the cheapest way down over an 8 m
// grid, where climbing and running along a dale's side cost dear. Returns the line, smoothed, a point every `every` m.
export function routeStream({ height, from, to, box, seaLevel = 0, cell = 8, every = 6 }) {
	const [x0, y0, x1, y1] = box, w = Math.ceil((x1 - x0) / cell) + 1, h = Math.ceil((y1 - y0) / cell) + 1;
	const Z = new Float32Array(w * h), LO = new Float32Array(w * h);
	for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) Z[j * w + i] = height(x0 + i * cell, y0 + j * cell);
	const R = Math.round(72 / cell);
	for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) {
		let lo = 1e9;
		for (let b = -R; b <= R; b++) for (let a = -R; a <= R; a++) { const p = i + a, q = j + b; if (p < 0 || q < 0 || p >= w || q >= h || a * a + b * b > R * R) continue; const f = Z[q * w + p] + Math.hypot(a, b) * cell * 0.06; if (f < lo) lo = f; }
		LO[j * w + i] = lo;
	}
	const at = ([x, y]) => Math.max(0, Math.min(h - 1, Math.round((y - y0) / cell))) * w + Math.max(0, Math.min(w - 1, Math.round((x - x0) / cell)));
	const S = at(from), T = at(to), cost = new Float64Array(w * h).fill(Infinity), back = new Int32Array(w * h).fill(-1);
	// (a heap of [cost, spot])
	const heap = [[0, S]]; cost[S] = 0;
	const push = (e) => { let n = heap.push(e) - 1; while (n > 0) { const p = (n - 1) >> 1; if (heap[p][0] <= heap[n][0]) break; [heap[p], heap[n]] = [heap[n], heap[p]]; n = p; } };
	const pop = () => { const top = heap[0], last = heap.pop(); if (heap.length) { heap[0] = last; let n = 0; for (;;) { const a = 2 * n + 1, b = a + 1; let m = n; if (a < heap.length && heap[a][0] < heap[m][0]) m = a; if (b < heap.length && heap[b][0] < heap[m][0]) m = b; if (m === n) break; [heap[m], heap[n]] = [heap[n], heap[m]]; n = m; } } return top; };
	while (heap.length) {
		const [c, k] = pop();
		if (c > cost[k]) continue;
		if (k === T) break;
		const i = k % w, j = (k - i) / w;
		for (let b = -1; b <= 1; b++) for (let a = -1; a <= 1; a++) {
			if (!a && !b) continue;
			const p = i + a, q = j + b; if (p < 0 || q < 0 || p >= w || q >= h) continue;
			const n = q * w + p, d = Math.hypot(a, b) * cell, up = Math.max(0, Z[n] - Z[k]), side = Math.max(0, Z[n] - LO[n]);
			const v = c + d * (1 + side * 0.9) + up * 40 + (Z[n] < seaLevel - 0.5 ? d * 3 : 0);
			if (v < cost[n]) { cost[n] = v; back[n] = k; push([v, n]); }
		}
	}
	let line = []; for (let k = T; k >= 0; k = back[k]) { const i = k % w; line.push([x0 + i * cell, y0 + (k - i) / w * cell]); if (k === S) break; }
	line.reverse();
	// Smoothed (the grid's corners gone), its ends kept, then a point every `every` metres, wandering a little as a stream does.
	for (let r = 0; r < 14; r++) line = line.map((p, i) => i === 0 || i === line.length - 1 ? p : [(line[i - 1][0] + 2 * p[0] + line[i + 1][0]) / 4, (line[i - 1][1] + 2 * p[1] + line[i + 1][1]) / 4]);
	const out = [line[0]]; let left = every, run = 0;
	for (let i = 1; i < line.length; i++) {
		let [ax, ay] = line[i - 1]; const [bx, by] = line[i]; let L = Math.hypot(bx - ax, by - ay);
		while (L >= left) { const t = left / L; ax += (bx - ax) * t; ay += (by - ay) * t; L -= left; left = every; out.push([ax, ay]); }
		left -= L;
	}
	const n = out.length;
	return out.map(([x, y], i) => {
		const a = out[Math.max(0, i - 1)], b = out[Math.min(n - 1, i + 1)], L = Math.hypot(b[0] - a[0], b[1] - a[1]) || 1; run = i * every;
		const m = Math.min(1, i / 8, (n - 1 - i) / 8) * (2.6 * Math.sin(run / 17) + 1.8 * Math.sin(run / 7.3 + 1.1));
		return [x - (b[1] - a[1]) / L * m, y + (b[0] - a[0]) / L * m];
	});
}

/** The stream's bed cut along its line: the water never climbs, its bed `deep` m under it, its banks up at `bank` (1 in
 *  about 3, a chalk stream's), a hand of lip where the ground beside it lies lower. ford: [x, y], a level reach there,
 *  wider and shallow. Returns the points with their water: [x, y, water level, width]. */
export function cutStream({ H, S, N, step, half: HF, line, widthAt, sampleH, ford = null, deep = 0.55, bank = 0.34, seaLevel = 0, bed = 0, side = 0, keep = null }) {
	const n = line.length, W = line.map((_, i) => widthAt(i / (n - 1))), Z = [];
	let fi = -1;
	if (ford) { let best = 1e9; line.forEach((p, i) => { const d = Math.hypot(p[0] - ford[0], p[1] - ford[1]); if (d < best) { best = d; fi = i; } }); }
	const gap = Math.hypot(line[1][0] - line[0][0], line[1][1] - line[0][1]) || 6, reach = Math.ceil(9 / gap);
	const low = (i) => { const a = line[Math.max(0, i - 1)], b = line[Math.min(n - 1, i + 1)], L = Math.hypot(b[0] - a[0], b[1] - a[1]) || 1, nx = -(b[1] - a[1]) / L, ny = (b[0] - a[0]) / L; let z = 1e9; for (const o of [-0.5, 0, 0.5]) z = Math.min(z, sampleH(line[i][0] + nx * o * W[i], line[i][1] + ny * o * W[i])); return z; };
	let lv = 1e9;
	for (let i = 0; i < n; i++) { lv = Math.min(lv, low(i) - 0.12); Z.push(Math.max(lv, seaLevel + 0.02)); }
	// (steps in it eased over 30 m, still never climbing)
	{ const R = Math.ceil(15 / gap), Q = Z.slice(); for (let i = 0; i < n; i++) { let s = 0, m = 0; for (let r = -R; r <= R; r++) { const q = Math.min(n - 1, Math.max(0, i + r)); s += Q[q]; m++; } Z[i] = Math.min(Q[i], s / m); } for (let i = 1; i < n; i++) Z[i] = Math.min(Z[i], Z[i - 1]); }
	if (fi >= 0) { const a = Math.max(0, fi - reach), b = Math.min(n - 1, fi + reach), z = Z[b]; for (let i = a; i <= b; i++) { Z[i] = z; const t = 1 - Math.abs(i - fi) / (reach + 1); W[i] = Math.max(W[i], W[i] + 5 * Math.sqrt(t)); } for (let i = b + 1; i < n; i++) Z[i] = Math.min(Z[i], z); }
	let cut = 0, deepest = 0, lips = 0;
	const D = new Map();   // (each sample by its nearest stretch)
	for (let i = 1; i < n; i++) {
		const [ax, ay] = line[i - 1], [bx, by] = line[i], L2 = (bx - ax) ** 2 + (by - ay) ** 2 || 1e-6, R = 34 + W[i] / 2;
		for (let j = Math.floor((Math.min(ay, by) - R + HF) / step); j <= Math.ceil((Math.max(ay, by) + R + HF) / step); j++) for (let q = Math.floor((Math.min(ax, bx) - R + HF) / step); q <= Math.ceil((Math.max(ax, bx) + R + HF) / step); q++) {
			if (q < 0 || j < 0 || q >= N || j >= N) continue;
			const x = -HF + q * step, y = -HF + j * step, u = Math.max(0, Math.min(1, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / L2)), d = Math.hypot(x - ax - (bx - ax) * u, y - ay - (by - ay) * u);
			if (d > R) continue;
			const k = j * N + q, was = D.get(k);
			if (!was || d < was[0]) D.set(k, [d, Z[i - 1] + (Z[i] - Z[i - 1]) * u, (W[i - 1] + (W[i] - W[i - 1]) * u) / 2, i]);
		}
	}
	for (const [k, [d, wl, hw, i]] of D) {
		if (keep && keep(k)) continue;
		const dp = fi >= 0 && Math.abs(i - fi) <= reach + 1 ? deep * 0.6 : deep, want = d < hw ? wl - dp : wl - dp + (d - hw) * bank;
		if (want < H[k] - 0.02) { deepest = Math.max(deepest, H[k] - want); H[k] = want; cut++; if (S && d < hw + 0.8) S[k] = bed; else if (S && d < hw + 3.2) S[k] = side; }
		else if (d >= hw && d <= hw + 5 && wl > seaLevel + 1) { const lip = Math.min(wl + 0.22, wl - dp + (d - hw) * 0.8); if (H[k] < lip && lip - H[k] < 2.2) { H[k] = lip; lips++; } }
		else if (d < hw && wl > seaLevel + 1 && H[k] < wl - dp && wl - dp - H[k] < 2.2) H[k] = wl - dp;
	}
	return { points: line.map((p, i) => [+p[0].toFixed(1), +p[1].toFixed(1), +Z[i].toFixed(2), +W[i].toFixed(1)]), cut, deepest, lips, ford: fi };
}

// ---- the graveyards --------------------------------------------------------------------------------------------------
// (Raven 12-27: "the graveyard wall on a hill looks like a mess, graveyards are commonly placed on flat ground") The old
// plots went over corner by corner: their rows sheared, their walls ran up 55 m of hillside. Each is now moved whole, as
// it was, turned as the map turns there, to the flattest free ground near its spot, and its ground laid level (at most
// `tilt`), eased out into the land round it.
//   layPlots({...}) changes H; returns [{ id, ox, oy, hu, hv, x, y, yaw }]: the old middle and the new one, the turn.
export function layPlots({ H, N, step, half: HF, fields, toRound, turnAt, sampleH, clear, lines, look = 130, tilt = 0.035, ease: EASE = 58, wallPad = 6, inLand }) {
	const RAD = Math.PI / 180, plots = [], smooth = (a, b, v) => { const t = Math.min(1, Math.max(0, (v - a) / (b - a))); return t * t * (3 - 2 * t); };
	const size = (f) => (f.wall ? 1e6 : 0) + (f.rows && f.rows.length ? 1e5 : 0) + f.hu * f.hv;
	// (a spot's distance outside the plot, 0 in it)
	const outside = (P, x, y, pad = 0) => { const dx = x - P.x, dy = y - P.y, c = P.c, s = P.s, u = Math.abs(dx * c + dy * s) - P.hu - pad, v = Math.abs(-dx * s + dy * c) - P.hv - pad; return u <= 0 && v <= 0 ? 0 : Math.hypot(Math.max(0, u), Math.max(0, v)); };
	const plane = (P) => {   // the least-squares plane of its ground, and how far that ground stands off it
		let n = 0, sz = 0, su = 0, sv = 0, uu = 0, vv = 0; const Q = [];
		for (let a = -4; a <= 4; a++) for (let b = -4; b <= 4; b++) { const u = a / 4 * (P.hu + wallPad), v = b / 4 * (P.hv + wallPad), z = sampleH(P.x + u * P.c - v * P.s, P.y + u * P.s + v * P.c); Q.push([u, v, z]); n++; sz += z; su += u * z; sv += v * z; uu += u * u; vv += v * v; }
		let gu = su / uu, gv = sv / vv; const g = Math.hypot(gu, gv), full = g; if (g > tilt) { gu *= tilt / g; gv *= tilt / g; }
		const z0 = sz / n; let off = 0; for (const [u, v, z] of Q) off = Math.max(off, Math.abs(z - z0 - gu * u - gv * v));
		// (and the ground round it, 40 m out: what its banks have to meet)
		let ring = 0; for (let a = 0; a < 16; a++) { const t = a * Math.PI / 8, u = Math.cos(t) * (P.hu + wallPad + 40), v = Math.sin(t) * (P.hv + wallPad + 40); ring = Math.max(ring, Math.abs(sampleH(P.x + u * P.c - v * P.s, P.y + u * P.s + v * P.c) - z0 - gu * u - gv * v)); }
		return { z0, gu, gv, off, ring, full, low: Math.min(...Q.map((q) => q[2])) };
	};
	for (const f of [...fields].sort((a, b) => size(b) - size(a))) {
		const [mx, my] = toRound([f.x, f.y]), base = turnAt([f.x, f.y]);
		let best = null;
		for (const turn of [0, 12, -12, 24, -24]) for (let dy = -look; dy <= look; dy += 10) for (let dx = -look; dx <= look; dx += 10) {
			const far = Math.hypot(dx, dy); if (far > look) continue;
			const yaw = base + turn, P = { x: mx + dx, y: my + dy, hu: f.hu, hv: f.hv, c: Math.cos(yaw * RAD), s: Math.sin(yaw * RAD) };
			if (!inLand(P.x, P.y)) continue;
			let bad = 0;
			for (const [x, y, r] of clear) { const d = outside(P, x, y, wallPad); if (d < r) bad += 1 + (r - d) / 8; }
			for (const [L, r] of lines) for (const p of L) if (Math.abs(p[0] - P.x) < 150 && Math.abs(p[1] - P.y) < 150) { const d = outside(P, p[0], p[1], wallPad); if (d < r) bad += 0.6 + (r - d) / 10; }
			for (const O of plots) { const d = Math.hypot(P.x - O.x, P.y - O.y); if (d > 230) continue; let m = 1e9; for (const [a, b] of [[-1, -1], [-1, 1], [1, -1], [1, 1], [0, 1], [0, -1], [1, 0], [-1, 0], [0, 0]]) { const u = a * P.hu, v = b * P.hv; m = Math.min(m, outside(O, P.x + u * P.c - v * P.s, P.y + u * P.s + v * P.c, 0)); const u2 = a * O.hu, v2 = b * O.hv; m = Math.min(m, outside(P, O.x + u2 * O.c - v2 * O.s, O.y + u2 * O.s + v2 * O.c, 0)); } if (m < 26) bad += 3 + (26 - m) / 6; }
			const g = plane(P); if (g.low < 4) bad += 6;
			const score = g.off + 0.5 * g.ring + bad * 6 + far * 0.03 + Math.abs(turn) * 0.02;
			if (!best || score < best.score) best = { ...P, ...g, yaw, score, bad, far };
		}
		if (!best) continue;
		plots.push({ id: f.id, ox: f.x, oy: f.y, wall: !!f.wall, ...best });
		// its ground level, eased out
		const P = best, R = Math.hypot(P.hu, P.hv) + wallPad + EASE;
		for (let j = Math.floor((P.y - R + HF) / step); j <= Math.ceil((P.y + R + HF) / step); j++) for (let i = Math.floor((P.x - R + HF) / step); i <= Math.ceil((P.x + R + HF) / step); i++) {
			if (i < 0 || j < 0 || i >= N || j >= N) continue;
			const x = -HF + i * step, y = -HF + j * step, d = outside(P, x, y, wallPad); if (d >= EASE) continue;
			const dx = x - P.x, dy = y - P.y, cl = (v, m) => Math.max(-m, Math.min(m, v)), u = cl(dx * P.c + dy * P.s, P.hu + wallPad), v = cl(-dx * P.s + dy * P.c, P.hv + wallPad), k = j * N + i;
			const flat = P.z0 + P.gu * u + P.gv * v;
			H[k] = flat + (H[k] - flat) * smooth(3, EASE, d);
		}
	}
	return plots.map((p) => ({ id: p.id, ox: p.ox, oy: p.oy, wall: p.wall, hu: p.hu, hv: p.hv, x: +p.x.toFixed(1), y: +p.y.toFixed(1), yaw: +p.yaw.toFixed(1), off: +p.off.toFixed(1), ring: +p.ring.toFixed(1), was: +(Math.atan(p.full) / RAD).toFixed(1), moved: +p.far.toFixed(0), bad: +p.bad.toFixed(1) }));
}
/** An old spot in (or within pad m of) a plot, moved with it: [X, Y, yaw turn], else null. And the other way. */
export const withPlot = (plots, [x, y], pad = 6) => { for (const p of plots || []) { const dx = x - p.ox, dy = y - p.oy; if (Math.abs(dx) > p.hu + pad || Math.abs(dy) > p.hv + pad) continue; const c = Math.cos(p.yaw * Math.PI / 180), s = Math.sin(p.yaw * Math.PI / 180); return [p.x + dx * c - dy * s, p.y + dx * s + dy * c, p.yaw]; } return null; };
export const inPlot = (plots, [X, Y], pad = 0) => { for (const p of plots || []) { const dx = X - p.x, dy = Y - p.y, c = Math.cos(p.yaw * Math.PI / 180), s = Math.sin(p.yaw * Math.PI / 180), u = dx * c + dy * s, v = -dx * s + dy * c; if (Math.abs(u) <= p.hu + pad && Math.abs(v) <= p.hv + pad) return [p.ox + u, p.oy + v, p]; } return null; };
/** Whether a subsidence pit stands: with its own graveyard, or clear of every other and of the stream. */
export const pitStands = (plots, stream, old, [X, Y]) => { const own = withPlot(plots, old, 0); if (!own && inPlot(plots, [X, Y], 10)) return false; return !stream.some((p) => Math.hypot(p[0] - X, p[1] - Y) < 12); };
