// The journal's map picture for the round island (L_Wildreach): Data/UI/map_L_Wildreach.png, one pixel per ground sample
// (4 m), drawn as the Old Island's (Tools/terrain/world_map.py): a navy sea darkening with depth and a pale glow along
// the coast, the land in its own ground colours (each sample's surface, or its zone's ground) shaded from the north-west,
// contours every 50 m, the lake, the Swamp's open water and the rivers in blue. North (-Y) up, east (+X) right; pixel
// (i, j) is sample (i, j), so the picture's corner is the grid's less half a sample: tuning ui.maps.L_Wildreach (min,
// size cm, pixels; WRMapPicture in WRMapReveal.cpp reads them).
//   node Tools/terrain/round_map.mjs   (after round_ground.mjs and the chain: it reads their files)
import fs from "fs";
import path from "path";
import zlib from "zlib";
import { fileURLToPath } from "url";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
const read = (p) => JSON.parse(fs.readFileSync(path.join(root, p), "utf8"));
const LAND = read("Data/lands/island.json"), HF = LAND.heightfield, N = HF.samples, STEP = HF.step;
const BIN = zlib.inflateSync(fs.readFileSync(path.join(root, "Data/lands", HF.file)));
const H = new Float32Array(N * N), SF = new Uint8Array(N * N);
for (let k = 0; k < N * N; k++) { H[k] = ((BIN[k * 2] | (BIN[k * 2 + 1] << 8)) - HF.offset) / HF.unitsPerMetre; SF[k] = BIN[N * N * 2 + k]; }
const X = (i) => HF.x0 + i * STEP, Y = (j) => HF.y0 + j * STEP;
const smooth = (a, b, x) => { const t = Math.min(1, Math.max(0, (x - a) / (b - a))); return t * t * (3 - 2 * t); };
const mix = (a, b, t) => [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t];

// ---- the land's colours: a sample's surface, or its zone's ground -------------------------------------------------
const SURF = new Map(LAND.surfaces.map((s) => [s.class, s.color]));
const ZONE = new Map(LAND.zones.map((z) => [z.letter, z.ground]));
const ZG = LAND.zoneGrid;
const zoneAt = (x, y) => { const r = ZG.rows[Math.floor((y - ZG.y0) / ZG.cell)]; return r ? r[Math.floor((x - ZG.x0) / ZG.cell)] || "" : ""; };

// ---- the open sea (Data/sea_mask_L_Wildreach.json: run lengths, sea first, on this same 4 m grid) -----------------
const SEA = new Uint8Array(N * N).fill(1);
{
	const M = read("Data/sea_mask_L_Wildreach.json");
	const i0 = Math.round((M.originX / 100 - HF.x0) / STEP), j0 = Math.round((M.originY / 100 - HF.y0) / STEP), cs = M.cell / 100 / STEP;
	M.rows.forEach((row, r) => {
		const runs = String(row).split(" ").map(Number);
		let c = 0, sea = true;
		for (const n of runs) {
			for (let q = 0; q < n; q++, c++) {
				for (let dj = 0; dj < cs; dj++) for (let di = 0; di < cs; di++) {
					const i = i0 + c * cs + di, j = j0 + r * cs + dj;
					if (i >= 0 && j >= 0 && i < N && j < N) SEA[j * N + i] = sea ? 1 : 0;
				}
			}
			sea = !sea;
		}
	});
}

// ---- inland water: the lake, the Swamp's open water, the rivers ----------------------------------------------------
const WATER = new Uint8Array(N * N);   // 1 lake / pond, 2 the Swamp's, 3 a river
{
	const L = LAND.lake;
	if (L && L.outline) {
		const P = L.outline;
		let x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9;
		for (const [x, y] of P) { x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y); }
		for (let j = Math.max(0, Math.floor((y0 - HF.y0) / STEP)); j <= Math.min(N - 1, Math.ceil((y1 - HF.y0) / STEP)); j++) {
			const y = Y(j), xs = [];
			for (let a = 0, b = P.length - 1; a < P.length; b = a++) {
				const [xa, ya] = P[a], [xb, yb] = P[b];
				if ((ya > y) !== (yb > y)) xs.push(xa + (y - ya) / (yb - ya) * (xb - xa));
			}
			xs.sort((p, q) => p - q);
			for (let q = 0; q + 1 < xs.length; q += 2)
				for (let i = Math.max(0, Math.ceil((xs[q] - HF.x0) / STEP)); i <= Math.min(N - 1, Math.floor((xs[q + 1] - HF.x0) / STEP)); i++) WATER[j * N + i] = 1;
		}
	}
	try {
		const W = read("Data/wildreach_swamp.json").water;
		for (let r = 0; r < W.height; r++) {
			const row = W.rows[r];
			for (let c = 0; c < W.width; c++) {
				if (row[c] === "." || row[c] === undefined) continue;
				const xa = W.x0 + c * W.cell, ya = W.y0 + r * W.cell;
				for (let j = Math.floor((ya - HF.y0) / STEP); j < Math.ceil((ya + W.cell - HF.y0) / STEP); j++)
					for (let i = Math.floor((xa - HF.x0) / STEP); i < Math.ceil((xa + W.cell - HF.x0) / STEP); i++)
						if (i >= 0 && j >= 0 && i < N && j < N) WATER[j * N + i] = 2;
			}
		}
	} catch { /* no Swamp yet */ }
	const stamp = (x, y, r) => {
		for (let j = Math.floor((y - r - HF.y0) / STEP); j <= Math.ceil((y + r - HF.y0) / STEP); j++)
			for (let i = Math.floor((x - r - HF.x0) / STEP); i <= Math.ceil((x + r - HF.x0) / STEP); i++)
				if (i >= 0 && j >= 0 && i < N && j < N && Math.hypot(X(i) - x, Y(j) - y) <= r) WATER[j * N + i] = Math.max(WATER[j * N + i], 3);
	};
	const line = (pts, widthAt) => {
		for (let q = 1; q < pts.length; q++) {
			const [xa, ya] = pts[q - 1], [xb, yb] = pts[q], L = Math.hypot(xb - xa, yb - ya), r = Math.max(STEP * 0.6, widthAt(q) / 2);
			for (let d = 0; d <= L; d += STEP * 0.5) stamp(xa + (xb - xa) * d / L, ya + (yb - ya) * d / L, r);
		}
	};
	if (LAND.lake && LAND.lake.stream) line(LAND.lake.stream, () => 6);
	try { for (const r of read("Data/wildreach_forest.json").rivers || []) line(r.pts, (q) => (r.widths && r.widths[q]) || 6); } catch { /* no forest */ }
	try { const G = read("Data/wildreach_graveyard.json").pond; if (G) for (let a = 0; a < 64; a++) stamp(G.x + Math.cos(a / 64 * 2 * Math.PI) * G.rx * 0.5, G.y + Math.sin(a / 64 * 2 * Math.PI) * G.ry * 0.5, Math.min(G.rx, G.ry) * 0.6); } catch { /* none */ }
}

// ---- the picture ---------------------------------------------------------------------------------------------------
const SEA_DEEP = [20, 31, 41], SEA_SHALLOW = [34, 54, 68], LAKE = [46, 78, 96], SWAMPW = [44, 66, 66], RIVER = [52, 92, 116];
const RGB = new Uint8Array(N * N * 3);
const land = new Float32Array(N * N);
for (let j = 0; j < N; j++) for (let i = 0; i < N; i++) {
	const k = j * N + i, h = H[k];
	let c;
	if (SEA[k] && h < 0.5) {
		c = mix(SEA_DEEP, SEA_SHALLOW, smooth(-30, -1, h));
	} else {
		land[k] = 1;
		c = SURF.get(SF[k]) || ZONE.get(zoneAt(X(i), Y(j))) || [120, 120, 100];
		// shaded from the north-west (the light from -X, -Y, high): a slope rising east or south faces it
		const hx = (H[j * N + Math.min(N - 1, i + 1)] - H[j * N + Math.max(0, i - 1)]) / 2, hy = (H[Math.min(N - 1, j + 1) * N + i] - H[Math.max(0, j - 1) * N + i]) / 2;
		const shade = Math.max(0.42, Math.min(1.3, 0.95 + (hx + hy) * 0.45));
		c = c.map((v) => v * shade);
		if (WATER[k] === 1) c = mix(LAKE, [24, 40, 52], smooth(0, 8, (LAND.lake ? LAND.lake.level : 0) - h));
		else if (WATER[k] === 2) c = SWAMPW;
		else if (WATER[k] === 3) c = RIVER;
		// contours every 50 m
		if (!WATER[k] && h > 2 && i + 1 < N && j + 1 < N && (Math.floor(h / 50) !== Math.floor(H[k + 1] / 50) || Math.floor(h / 50) !== Math.floor(H[k + N] / 50))) c = c.map((v) => v * 0.8);
	}
	RGB[k * 3] = Math.max(0, Math.min(255, c[0])); RGB[k * 3 + 1] = Math.max(0, Math.min(255, c[1])); RGB[k * 3 + 2] = Math.max(0, Math.min(255, c[2]));
}
// a pale glow along the coast on the sea (three box blurs of the land, ~5 px)
{
	let a = land, b = new Float32Array(N * N);
	const R = 3;
	for (let pass = 0; pass < 3; pass++) {
		for (let j = 0; j < N; j++) { let s = 0; for (let i = -R; i < N; i++) { if (i + R < N) s += a[j * N + i + R]; if (i - R - 1 >= 0) s -= a[j * N + i - R - 1]; if (i >= 0) b[j * N + i] = s / (2 * R + 1); } }
		for (let i = 0; i < N; i++) { let s = 0; for (let j = -R; j < N; j++) { if (j + R < N) s += b[(j + R) * N + i]; if (j - R - 1 >= 0) s -= b[(j - R - 1) * N + i]; if (j >= 0) a[j * N + i] = s / (2 * R + 1); } }
	}
	for (let k = 0; k < N * N; k++) if (!land[k] && a[k] > 0) {
		const t = Math.min(1, a[k] * 1.6) * 0.55;
		for (let c = 0; c < 3; c++) RGB[k * 3 + c] = RGB[k * 3 + c] + (120 - RGB[k * 3 + c]) * t;
	}
}

// ---- a PNG (RGB, 8 bits) -------------------------------------------------------------------------------------------
const CRC = new Int32Array(256).map((_, n) => { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1; return c; });
const crc32 = (buf) => { let c = -1; for (let k = 0; k < buf.length; k++) c = CRC[(c ^ buf[k]) & 255] ^ (c >>> 8); return (c ^ -1) >>> 0; };
const chunk = (type, data) => {
	const len = Buffer.alloc(4); len.writeUInt32BE(data.length);
	const td = Buffer.concat([Buffer.from(type, "ascii"), data]), crc = Buffer.alloc(4); crc.writeUInt32BE(crc32(td));
	return Buffer.concat([len, td, crc]);
};
const ihdr = Buffer.alloc(13); ihdr.writeUInt32BE(N, 0); ihdr.writeUInt32BE(N, 4); ihdr[8] = 8; ihdr[9] = 2; ihdr[10] = 0; ihdr[11] = 0; ihdr[12] = 0;
const raw = Buffer.alloc(N * (N * 3 + 1));
for (let j = 0; j < N; j++) { raw[j * (N * 3 + 1)] = 0; Buffer.from(RGB.buffer, j * N * 3, N * 3).copy(raw, j * (N * 3 + 1) + 1); }
const png = Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk("IHDR", ihdr), chunk("IDAT", zlib.deflateSync(raw, { level: 9 })), chunk("IEND", Buffer.alloc(0))]);
const OUT = path.join(root, "Data/UI/map_L_Wildreach.png");
fs.writeFileSync(OUT, png);
console.log(`map_L_Wildreach.png: ${N} x ${N} px (${(png.length / 1048576).toFixed(1)} MB); tuning ui.maps.L_Wildreach min ${(HF.x0 - STEP / 2) * 100} size ${N * STEP * 100} pixels ${N}`);
