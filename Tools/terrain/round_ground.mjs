// The round island's ground (plan phase 3 "One big world", step 2: the first slice, Hearthmoot with its meadow, lake and
// main roads, on a first pass of the whole island). Reads the signed-off layout from round_island.mjs (the same coast,
// wandering borders, meadow, lake, stream, roads and forts) and writes one runtime heightfield land for the new map:
//   Data/lands/island.json            the land (WRLand: map L_Wildreach, zone letters per land, surfaces, far detail levels)
//   Data/lands/island_ground.bin      4 m samples over ±6.6 km, zlib: uint16 heights (offset + m x 16) then a surface byte each
//   Data/sea_mask_L_Wildreach.json    where the open sea is (the sea and the water you swim in are drawn from it)
//   Saved/RoundIsland/ground.png      a shaded picture of it from above, to check by eye
// Every land's ground here is a first pass (its broad shape: Storm's peaks, the Desert's dunes and mesas, the Tundra's
// plateau, the Swamp's pools, the volcano); each land's slice replaces its part with its own design later.
//   node Tools/terrain/round_ground.mjs
import fs from "fs";
import path from "path";
import zlib from "zlib";
import { fileURLToPath } from "url";
import * as RI from "./round_island.mjs";
import * as PLAN from "./hearthmoot_plan.mjs";
import * as FF from "./fire_frost.mjs";
import * as FS from "./forest_swamp.mjs";
import * as SD from "./storm_desert.mjs";
import * as GWM from "./grave_waste.mjs";
import * as OCM from "./ocean_map.mjs";
import * as GD from "./grave_dales.mjs";
import { caveAir } from "./cave_shape.mjs";
import { layoutCave, coverNeeds, addSkylight, dressCave } from "./cave_layout.mjs";
import { checkCave, checkMouth, floodCave } from "./cave_check.mjs";
import { bestCavern, cavernSkylight, dressCavern } from "./cave_cavern.mjs";
import { finishStorm } from "./storm_finish.mjs";
import { levelPlaces } from "./level_places.mjs";

const { LANDS, lands, coastR, meadowR, warpDeg, fbm, pt, bearingOf, norm, gauss, RAD, CITY_WALL, lakeOutline, stream, trunks, islets, edgeOf, FIRST_DEG, inPoly } = RI;
const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
const t0 = Date.now();
const log = (...a) => console.log(`[${((Date.now() - t0) / 1000).toFixed(1)} s]`, ...a);

// ---- inputs ------------------------------------------------------------------------------------------------------
const STEP = 4, HALF = 6600, N = HALF * 2 / STEP + 1;       // samples 4 m apart over ±6.6 km
const UNITS = 16, OFFSET = 32768;
const MAP = "L_Wildreach";
const LAKE_LEVEL = 16;          // m: the meadow lake's water
const MEADOW_H = 18;            // m: the meadow's floor
const CITY_TOP = 41;            // m: the hill Hearthmoot's walls stand on
const CITY_FLAT = 345;          // m: the flat top (the walls are at 300)
const BLEND_W = 250;            // m either side of a border where the two lands' shapes mix
const MEADOW_RISE = 450;        // m: from the meadow's edge up into the lands
const ROAD_W = 4, TRUNK_W = 6;  // m: half widths
const ROAD_TRACK = 0.6;          // a main road's worn track: its share of the bed (the rest its verge, round 9; a land's road
                                // is 8 m of gravel already, narrower steps along the 4 m samples)
const ROAD_GRADE = 0.11;        // steepest a road climbs
const SEA_FLOOR = -30;          // m: open sea floor below this isn't built (the sea covers it; the deep floor is dark)
const SEA_LEVEL = -0.2;         // m: the sea's surface (tuning sea.level -20 cm): the shore's profile passes through it
const LAND_ABOVE = 1.5;         // m: a sea-mask cell whose lowest corner is above this is dry land
const OCEAN_LAND_ABOVE = 2.8;   // m: the same in the Ocean, whose tide stands 1.2 m over the mean (slice 10)
// Each land's first-pass character (its own slice redoes it): a base, a highland peak inland, and its own shapes.
const LAND_INDEX = Object.fromEntries(LANDS.map((l, i) => [l.id, i]));
const CLIFFS = [[315.3, 6], [266.6, 7], [94.2, 7]];          // bearings (and widths) where the coast is cliff, not beach
// The Volcanic's volcano where Vulkarn's crater maps (Tools/terrain/fire_frost.mjs): a steep cone on a broad low shield.
// The crater: a steep inner wall (power wallPower) down to a flat floor (Vulkarn's ground), craterDepth below the cone
// at the rim, with a lip; breached on the side facing breachTo (the crater stair, Emberwick), where the wall runs out
// into a ramp a body can walk.
const VOLCANO = { bearing: 266.6, inFromCoast: FF.CRATER_IN, height: 330, radius: 700, crater: 165, craterDepth: 80, lip: 12, wallPower: 2.5,
	breachTo: [-5098, 205], shield: 1300, shieldHeight: 32 };

// ---- helpers --------------------------------------------------------------------------------------------------------
const smooth = (a, b, x) => { const t = Math.min(1, Math.max(0, (x - a) / (b - a))); return t * t * (3 - 2 * t); };
const lerp = (a, b, t) => a + (b - a) * t;
const TAB = 7200;
const tab = (f) => { const a = new Float32Array(TAB + 1); for (let i = 0; i <= TAB; i++) a[i] = f(i * 360 / TAB); return a; };
const look = (a, deg) => { const f = norm(deg) / 360 * TAB, i = Math.floor(f); return a[i] + (a[i + 1] - a[i]) * (f - i); };
const coastTab = tab(coastR), meadowTab = tab(meadowR);
const coastAt = (deg) => look(coastTab, deg), meadowAt = (deg) => look(meadowTab, deg);
const cum = [...LANDS.map((_, i) => norm(edgeOf(i) - FIRST_DEG)), 360];
const cliffAt = (deg) => Math.max(...CLIFFS.map(([b, w]) => gauss(deg, b, w)));
const volcano = pt(VOLCANO.bearing, coastR(VOLCANO.bearing) - VOLCANO.inFromCoast);

// The Volcanic and the Frozen tundra (slices 2 and 3): each sub-zone's own ground, blended by where the point maps on
// the Old Island (old x is how far from the ridge, old y north or south; Tools/terrain/fire_frost.mjs), so the sub-zones
// run into each other with no seams. The new inner ground past the old ridge (V6, T6) steps down to the meadow.
const BOWL = FF.toRound("tundra", [804, 0]), GREAT_LAKE = FF.toRound("tundra", [900, -1250]);
// A soft minimum (k m of rounding where a and b cross): crater crests and cone rims without a knife edge.
const smin = (a, b, k) => { const t = Math.max(0, Math.min(1, 0.5 + 0.5 * (b - a) / k)); return lerp(b, a, t) - k * t * (1 - t); };
const FFL = JSON.parse(fs.readFileSync(path.join(root, "Tools/terrain/fire_frost_layout.json"), "utf8"));
// Where nothing big may rise: the roads, the lava river, villages, camps, every place, site, cave and shrine.
const KEEP_CLEAR = (() => {
	const pts = [];
	const add = (p, r) => p && pts.push([p[0], p[1], r]);
	for (const id of ["volcanic", "tundra"]) {
		const L = FFL.lands[id];
		for (let i = 0; i < L.road.length; i += 2) add(L.road[i], 70);
		add(L.village, 170); add(L.mouthShrine, 80); add(L.champion, 80);
		for (const c of L.camps) add(c, 120);
	}
	for (const p of FF.LAVA_RIVER) add(p, 90);
	for (const h of FFL.hidden || []) for (const p of h.route) add(p, 60);
	for (const k of ["places", "sites", "caves", "shrines"]) for (const o of FFL[k] || []) if (Array.isArray(o.at)) add(o.at, k === "sites" ? 160 : 70);
	return pts;
})();
const clearOf = (x, y, r) => KEEP_CLEAR.every(([px, py, pr]) => Math.hypot(x - px, y - py) > pr + r);
const rng = (seed) => () => { seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0; return seed / 4294967296; };
const inLand = (id, x, y) => { const d = bearingOf(x, y), S = FF.SIDE[id], r = Math.hypot(x, y); return d > S.lo + 1.5 && d < S.hi - 1.5 && r < coastAt(d) - 140 && r > meadowAt(d) + MEADOW_RISE; };
/** Scattered round features (cinder cones, pingos): n of them in a land's sub-zones, clear of KEEP_CLEAR and of each other. */
function scatter(id, zones, n, seed, make) {
	const R = rng(seed), out = [];
	for (let tries = 0; out.length < n && tries < 6000; tries++) {
		const x = FF.SIDE[id].side * (1200 + R() * 5200), y = -2600 + R() * 5200;
		if (!inLand(id, x, y) || !zones.includes(FF.subZoneAt(id, [x, y]))) continue;
		const f = make(R, [x, y]);
		if (!clearOf(x, y, f.r * 0.8) || out.some((o) => Math.hypot(o.at[0] - x, o.at[1] - y) < (o.r + f.r) * 1.15)) continue;
		if (Math.hypot(x - volcano[0], y - volcano[1]) < VOLCANO.radius * 0.62) continue;
		out.push(f);
	}
	return out;
}
// Cinder cones: on the volcano's lower flanks and out on the lava fields and the terraces (the volcano's children).
const CONES = [
	...scatter("volcanic", ["V5", "V2"], 4, 71, (R, at) => { const r = 170 + R() * 70; return { at, r, h: r * (0.4 + R() * 0.08), cr: r * 0.34, cd: 0 }; }),
	...scatter("volcanic", ["V6", "V7"], 5, 72, (R, at) => { const r = 150 + R() * 80; return { at, r, h: r * (0.34 + R() * 0.1), cr: r * 0.33, cd: 0 }; }),
].map((c) => ({ ...c, cd: c.h * 0.55 }));
// Maars: explosion craters sunk below the ground, a low ring of ejecta round each (the terraces and the ash woods).
// (Kept well in from the coast, so no crater sinks below the sea.)
const MAARS = scatter("volcanic", ["V6", "V7", "V2"], 6, 74, (R, at) => { const r = 130 + R() * 70; return { at, r, depth: 30 + R() * 18 }; })
	.filter((m) => Math.hypot(...m.at) < coastAt(bearingOf(...m.at)) - m.r - 450).slice(0, 4);
function maarH(m, x, y) {
	const d = Math.hypot(x - m.at[0], y - m.at[1]);
	if (d > m.r + 120) return 0;
	const bowl = d < m.r ? -m.depth * (1 - Math.pow(d / m.r, 3)) : 0;
	return bowl + 9 * Math.exp(-(((d - m.r) / 45) ** 2));
}
function coneH(c, x, y) {
	const d = Math.hypot(x - c.at[0], y - c.at[1]);
	if (d >= c.r) return 0;
	const outer = c.h * Math.pow(1 - d / c.r, 1.25), rim = c.h * Math.pow(1 - c.cr / c.r, 1.25);
	return Math.max(0, smin(outer, rim - c.cd + c.cd * Math.pow(d / c.cr, 2.4), 5));
}
// Pingos: ice-cored hills on the snow flats and the thaw, a few with their tops fallen in. The Fox Pingo is the biggest.
const FOX = (FFL.places.find((p) => p.id === "fox_pingo") || {}).at;
const PINGOS = [
	...(FOX ? [{ at: [FOX[0] + 40, FOX[1] - 30], r: 150, h: 45, cr: 34, cd: 14 }] : []),
	...scatter("tundra", ["T1", "T6", "T7"], 7, 81, (R, at) => { const r = 80 + R() * 60; const fallen = R() < 0.4; return { at, r, h: r * (0.3 + R() * 0.1), cr: fallen ? r * 0.24 : 0, cd: fallen ? 12 : 0 }; }),
];
function pingoH(p, x, y) {
	const d = Math.hypot(x - p.at[0], y - p.at[1]);
	if (d >= p.r) return 0;
	let h = p.h * Math.pow(1 - (d / p.r) ** 2, 1.6);
	if (p.cr && d < p.cr) h -= p.cd * (1 - (d / p.cr) ** 2);
	return h;
}
// The lava breaks out of the volcano's roots: a rocky rise at the river's head, the channel cut into its west face.
const LAVA_HEAD = (() => { const [a, b] = FF.LAVA_RIVER, L = Math.hypot(a[0] - b[0], a[1] - b[1]); return [a[0] + (a[0] - b[0]) / L * 55, a[1] + (a[1] - b[1]) / L * 55]; })();
// Voronoi edges (patterned ground: frost polygons ~cell m across): 0 on an edge, 1 well inside a polygon.
function polyEdge(x, y, cell, seed) {
	const gx = Math.floor(x / cell), gy = Math.floor(y / cell);
	let d1 = 1e9, d2 = 1e9;
	for (let j = -1; j <= 1; j++) for (let i = -1; i <= 1; i++) {
		const cx = gx + i, cy = gy + j;
		let hsh = (Math.imul(cx, 374761393) + Math.imul(cy, 668265263) + seed) | 0;
		hsh = Math.imul(hsh ^ (hsh >>> 13), 1274126177);
		const px = (cx + ((hsh & 1023) / 1023) * 0.8 + 0.1) * cell, py = (cy + (((hsh >>> 10) & 1023) / 1023) * 0.8 + 0.1) * cell;
		const d = Math.hypot(x - px, y - py);
		if (d < d1) { d2 = d1; d1 = d; } else if (d < d2) d2 = d;
	}
	return Math.min(1, (d2 - d1) / 5);
}
// The Thaw's braided meltwater channels and frozen ponds, and the Great Frozen Lake's pressure ridges (0..1), shared
// with the surfaces below.
const thawChan = (x, y) => Math.max(0, 1 - Math.abs(fbm(x / 380, y / 240, 1068 + 30, 3)) * 40);
const thawPond = (x, y) => smooth(-0.58, -0.66, fbm(x / 60, y / 60, 1068 + 31, 2));
const lakeRidge = (x, y) => Math.max(0, 1 - Math.abs(Math.sin((x * 0.8 - y * 0.6) / 70 + 1.2 * fbm(x / 400, y / 400, 1068 + 34, 2))) / 0.05) * smooth(0.0, 0.25, fbm(x / 300, y / 300, 1068 + 49, 2));
// The Volcanic's middle sub-zones (the lava fields, the obsidian ridges, the solfatara) shape the ground where those
// zones really lie: each zone's share of the ground round a point, from a 16 m grid of the zones blurred over ~130 m and
// read smoothly, so a zone's shapes fade in across its edge instead of stepping.
const VZONES = (() => {
	const cell = 16, x0 = -6640, y0 = -3200, nx = Math.ceil(5800 / cell) + 1, ny = Math.ceil(6400 / cell) + 1, keys = ["V2", "V3", "V4"];
	const g = keys.map(() => new Float32Array(nx * ny));
	for (let j = 0; j < ny; j++) for (let i = 0; i < nx; i++) {
		const k = keys.indexOf(FF.subZoneAt("volcanic", [x0 + i * cell, y0 + j * cell]));
		if (k >= 0) g[k][j * nx + i] = 1;
	}
	const blur = (a, R) => {
		const t = new Float32Array(a.length);
		for (let j = 0; j < ny; j++) { let acc = 0; for (let i = -R; i <= R; i++) acc += a[j * nx + Math.max(0, Math.min(nx - 1, i))]; for (let i = 0; i < nx; i++) { t[j * nx + i] = acc / (2 * R + 1); acc += a[j * nx + Math.min(nx - 1, i + R + 1)] - a[j * nx + Math.max(0, i - R)]; } }
		for (let i = 0; i < nx; i++) { let acc = 0; for (let j = -R; j <= R; j++) acc += t[Math.max(0, Math.min(ny - 1, j)) * nx + i]; for (let j = 0; j < ny; j++) { a[j * nx + i] = acc / (2 * R + 1); acc += t[Math.min(ny - 1, j + R + 1) * nx + i] - t[Math.max(0, j - R) * nx + i]; } }
	};
	for (const a of g) { blur(a, 4); blur(a, 4); }
	return (x, y) => {
		const fx = Math.max(0, Math.min(nx - 1.001, (x - x0) / cell)), fy = Math.max(0, Math.min(ny - 1.001, (y - y0) / cell)), i = Math.floor(fx), j = Math.floor(fy), tx = fx - i, ty = fy - j;
		return g.map((a) => { const k = j * nx + i; return a[k] * (1 - tx) * (1 - ty) + a[k + 1] * tx * (1 - ty) + a[k + nx] * (1 - tx) * ty + a[k + nx + 1] * tx * ty; });
	};
})();
// Hornitos: small spatter cones on the lava fields, a few metres high with a throat at the top.
const HORNITOS = scatter("volcanic", ["V2"], 16, 73, (R, at) => { const r = 20 + R() * 12; return { at, r, h: r * (0.32 + R() * 0.12), cr: r * 0.28, cd: r * 0.2 }; });
// Nunataks: dark rock knobs standing out of the glacier plateau's ice.
const NUNATAKS = [40, 150, 230, 320].map((a, i) => { const t = a * Math.PI / 180, d = 330 + 60 * (i % 2); return { at: [BOWL[0] + Math.cos(t) * d, BOWL[1] + Math.sin(t) * d], r: 70 + 12 * (i % 3), h: 36 + 8 * (i % 2) }; });
// The Frozen Lakes are lakes: flat basins of ice in the hollows (0..1), besides the Great Frozen Lake.
// The Great Frozen Lake's shore: an ellipse bent by noise into bays and points (not a ring from above).
const lakeD = (x, y) => Math.hypot((x - GREAT_LAKE[0]) / 1.25, y - GREAT_LAKE[1]) + 75 * fbm(x / 230, y / 230, 1068 + 47, 2) + 22 * fbm(x / 70, y / 70, 1068 + 48, 2);
const t3Lake = (x, y) => smooth(-0.2, -0.28, fbm(x / 430, y / 430, 1068 + 42, 2));
// Where the new ground's outer sub-zone meets its inner one (same line as fire_frost.mjs subZoneAt): 0 outer, 1 inner.
const innerOf = (id, x, y, b) => smooth(-120, 120, b - (FF.SIDE[id].split + 180 * fbm(x / 1100, y / 1100, 507, 2)));
function landV(x, y, c) {
	const o = FF.fromRound("volcanic", FF.warpXY([x, y])), ax = Math.abs(o.at[0]), s = 1240;
	const base = 8 + 40 * smooth(0, 0.35, c) * (1 - 0.65 * smooth(0.75, 1, c));
	const b = FF.beyondAt("volcanic", [x, y]), wNew = smooth(0, 320, b), rest = 1 - wNew, inner = innerOf("volcanic", x, y, b);
	const w6 = wNew * inner, w7 = wNew * (1 - inner);
	const wc = smooth(1150, 1400, ax) * rest, rem = rest - wc;
	const zw = VZONES(x, y);
	const w2 = rem * zw[0], w3 = rem * zw[1], w4 = rem * zw[2], w5 = Math.max(0, rem - w2 - w3 - w4);
	// V1 the Ash Plains: wind-built ash dunes, a long windward slope and a steep lee, over a slow swell.
	const ph = (x * 0.6 + y * 0.8) / 18 + 3 * fbm(x / 300, y / 300, s, 2), fr = ph / (2 * Math.PI) - Math.floor(ph / (2 * Math.PI));
	const ash = 7 * smooth(0, 0.78, fr) * (1 - smooth(0.78, 1, fr)) * (0.55 + 0.45 * fbm(x / 260, y / 260, s + 11, 2)) + 6 * fbm(x / 500, y / 500, s + 1, 3);
	// V2 the Lava Fields: overlapping flow sheets, each ending in a steep front a few metres high (elongated down the
	// slope, west to the sea), with tumuli (pressure blisters) on them.
	const wx = x + 140 * fbm(x / 300, y / 300, s + 20, 2), wy = y + 140 * fbm(x / 300, y / 300, s + 25, 2);
	// (round 14: each front one smooth contour, a constant 7 m riser: from the ground a dam wall across the land. Now
	// lobed (toes 30-60 m across pushed out of it) and its height wandering 2.5-10 m along it, lower where it thins)
	const F = fbm(wx / 460, wy / 250, s + 21, 3) + 0.035 * fbm(x / 45, y / 45, s + 28, 2);
	let lobes = 0, ti = 0;
	// (each sheet its own thickness along it, 0.5-1.35 of 7 m, on a noise of its own: together they don't heap up)
	for (const t of [-0.3, -0.12, 0.06, 0.24]) lobes += smooth(t - 0.007, t + 0.007, F) * (0.5 + 0.85 * smooth(-0.45, 0.45, fbm(x / 130, y / 130, s + 29 + 3 * ti++, 2)));
	const tum = 2.6 * Math.pow(Math.max(0, fbm(x / 34, y / 34, s + 22, 2) - 0.18) / 0.82, 1.3);
	const flow = 7 * lobes + 1.6 * tum + 5 * fbm(x / 400, y / 400, s + 3, 3);
	// V3 the Obsidian Ridges: tall, sharp-crested ridges with glassy faces, smaller blades between them.
	const rn = fbm(x / 270, y / 270, s + 4, 4);
	const ridges = 92 * Math.pow(Math.max(0, 1 - Math.abs(rn) * 2.6), 2.6) + 7 * Math.pow(Math.max(0, 1 - Math.abs(fbm(x / 80, y / 80, s + 23, 2)) * 2.8), 2) + 3 * fbm(x / 120, y / 120, s + 5, 2);
	// V4 the Solfatara: a sunken, steaming basin dotted with fumarole mounds and boiling pools.
	const mounds = 8 * Math.pow(Math.max(0, fbm(x / 46, y / 46, s + 24, 2) - 0.16) / 0.84, 1.1);
	const solf = -32 * smooth(0.15, 0.85, zw[2]) + mounds + 5 * fbm(x / 350, y / 350, s + 6, 3) - 1.5 * smooth(-0.42, -0.5, fbm(x / 60, y / 60, s + 27, 2));
	// V6 the Cinder Terraces: broad steps down toward the meadow, each with a crisp riser.
	// (round 14: their risers ran on in long even lines; now lobed a little, and each riser's top broken back in
	// places, slumped)
	const v = (fbm(x / 1100, y / 1100, s + 8, 3) + 1) * 2.5 + o.beyond / 500 + 0.05 * fbm(x / 60, y / 60, s + 43, 2), vf = v - Math.floor(v);
	const slump = 0.02 + 0.05 * smooth(-0.2, 0.5, fbm(x / 110, y / 110, s + 44, 2));
	const terraces = 16 * (Math.floor(v) + smooth(0.5 - slump, 0.5 + slump, vf)) - 16 * o.beyond / 500 + 4 * fbm(x / 160, y / 160, s + 9, 2);
	// V7 the Ashfall Woods: an old forest smothered by a fall of ash: soft drifted swells, hummocks over fallen trunks.
	const woods = 6 * fbm(x / 340, y / 340, s + 40, 3) + 1.3 * Math.abs(fbm(x / 40, y / 40, s + 41, 2)) + 1.6 * Math.max(0, 1 - Math.abs(fbm(x / 90, y / 160, s + 42, 2)) * 9);
	let h = base + wc * ash + w2 * flow + w3 * ridges + w4 * solf + w5 * 5 * fbm(x / 300, y / 300, s + 10, 3) + w6 * terraces + w7 * woods;
	for (const cn of CONES) h += coneH(cn, x, y);
	for (const hn of HORNITOS) h += coneH(hn, x, y);
	for (const m of MAARS) h += maarH(m, x, y);
	h = Math.max(h, 2.5);   // hollows never sink below the sea
	const dh = Math.hypot(x - LAVA_HEAD[0], y - LAVA_HEAD[1]);
	if (dh < 170) h += 26 * Math.pow(1 - dh / 170, 1.4) * (1 + 0.25 * fbm(x / 30, y / 30, s + 26, 2));
	return h;
}
function landT(x, y, c) {
	const o = FF.fromRound("tundra", FF.warpXY([x, y])), ax = Math.abs(o.at[0]), oy = o.at[1], s = 1068;
	const base = 10 + 46 * smooth(0, 0.35, c) * (1 - 0.6 * smooth(0.75, 1, c));
	const b = FF.beyondAt("tundra", [x, y]), wNew = smooth(0, 320, b), rest = 1 - wNew, inner = innerOf("tundra", x, y, b);
	const w6 = wNew * inner, w7 = wNew * (1 - inner);
	const wc = smooth(1150, 1400, ax) * rest, rem = rest - wc;
	// (The bands are bent a little more than the zones, so the ice shelves' fronts wander instead of running straight.)
	const oyb = oy + 220 * fbm(x / 1300, y / 1300, s + 46, 2), north = smooth(-450, -650, oyb), south = smooth(350, 550, oyb);
	const w3 = rem * north, w2 = rem * south, w4 = Math.max(0, rem * (1 - north - south));
	// T1 the Snow Flats: wind-smoothed swells, wind-scoured rock knolls (erratics), frost polygons.
	const flats = 3 * fbm(x / 400, y / 400, s, 3) + 4 * Math.max(0, fbm(x / 45, y / 45, s + 1, 2) - 0.25);
	// T2 the Pine Hollows: rolling ground with kettle hollows among the trees.
	const pines = 24 * fbm(x / 320, y / 320, s + 2, 4) - 14 * smooth(0.12, 0.34, fbm(x / 170, y / 170, s + 9, 2));
	// T3 the Frozen Lakes: low ground with lakes of ice in its hollows.
	const lakes = 16 * fbm(x / 520, y / 520, s + 3, 3);
	// T4 the Ice Shelves: raised, smooth ice that ends in cliffs here and ramps there, crossed by crevasse fields
	// running across its flow (it flows to the coast).
	const across = (x * Math.cos(0.2) + y * Math.sin(0.2)) / 22 + 2.2 * fbm(x / 240, y / 240, s + 4, 2);
	const crev = smooth(0, 1, 1 - Math.abs(Math.sin(across)) / 0.28) * smooth(0.02, 0.3, fbm(x / 260, y / 260, s + 5, 2));
	const ramp = smooth(0.05, 0.35, fbm(x / 320, y / 320, s + 10, 2)), wq = w4 / Math.max(rem, 1e-3);
	const shelfOn = smooth(0.5 - lerp(0.08, 0.3, ramp), 0.5 + lerp(0.08, 0.3, ramp), wq);
	const shelf = (58 + 6 * fbm(x / 600, y / 600, s + 6, 3)) * shelfOn - 18 * crev * shelfOn;
	// T6 the Thaw: hummocky moss, braided meltwater channels of gravel, frozen ponds in the hollows.
	const chan = thawChan(x, y), pond = thawPond(x, y);
	const thaw = 9 * fbm(x / 450, y / 450, s + 7, 3) + 1.6 * Math.abs(fbm(x / 26, y / 26, s + 32, 2)) - 2.2 * chan - 1.8 * pond;
	// T7 the Mammoth Steppe: long, low, wind-laid swells of loess under dry grass, cut by a few shallow dry gullies.
	const gully = Math.max(0, 1 - Math.abs(fbm(x / 520, y / 300, s + 43, 3)) * 22);
	const steppe = 14 * fbm(x / 700, y / 700, s + 40, 3) + 3.5 * Math.sin((x * 0.3 - y * 0.95) / 60 + 2 * fbm(x / 400, y / 400, s + 41, 2)) - 9 * gully;
	let h = base + wc * flats + w2 * pines + w3 * lakes + rem * shelf + w6 * thaw + w7 * steppe;
	// The lakes of the Frozen Lakes: flat ice a metre over the land's base.
	const tl = t3Lake(x, y) * smooth(0.35, 0.75, w3);
	if (tl > 0) h = lerp(h, base + 1, tl);
	// Frost polygons on the flats and the thaw: their cracks sink a little.
	if (wc + w6 > 0.2) h -= 1.0 * (1 - polyEdge(x, y, 26, 401)) * smooth(0.0, 0.3, fbm(x / 240, y / 240, s + 33, 2)) * (wc + w6);
	for (const p of PINGOS) h += pingoH(p, x, y);
	// The glacier plateau round Skaldrith's bowl, and the bowl: a cirque, its headwall on the inland (west) side, open
	// to the east where the ice spills toward the coast; dark nunataks stand out of its ice.
	const db = Math.hypot(x - BOWL[0], y - BOWL[1]), cosE = db > 1 ? (x - BOWL[0]) / db : 0;
	h += 85 * (1 - smooth(320, 620, db)) * rest;
	{
		const east = Math.max(0, cosE) ** 2, R = 255 * (1 + 0.9 * east), p = 4 - 2.4 * east;
		if (db < R) h -= 95 * (1 - Math.pow(db / R, p));
	}
	h += 45 * Math.exp(-(((db - 262) / 45) ** 2)) * Math.max(0, -cosE) ** 1.2 * rest;
	for (const n of NUNATAKS) { const d = Math.hypot(x - n.at[0], y - n.at[1]); if (d < n.r) h += n.h * Math.pow(1 - (d / n.r) ** 2, 1.4) * (1 + 0.2 * fbm(x / 14, y / 14, s + 44, 2)); }
	// The Great Frozen Lake: a flat basin; pressure ridges where the ice pushed up.
	const dl = lakeD(x, y);
	if (dl < 300) h = lerp(h, Math.min(h, base + 2), 1 - smooth(200, 300, dl));
	if (dl < 205) h += 0.9 * lakeRidge(x, y);
	return Math.max(h, 2.5);   // kettle hollows never sink below the sea
}

// The Ancient forest (slice 4): the old land's own ground where it maps (Data/lands/forest_ground.bin through
// Tools/terrain/forest_swamp.mjs: its big rise from the coast to the Spine's foot halved, its own shapes kept: the Great
// Falls' step, the hills, the river channels, Wasp Ravine, the Sinkroot); past the Spine's foot, F6 the Wood Pasture:
// rolling ground falling from the Elder Canopy's height toward the meadow (the meadow's rise takes the last of it).
function landF(x, y) {
	const o = FS.fromRound("forest", [x, y]);
	if (o.beyond <= 0) return FS.forestOldHeight(o.at);
	const s = 1201, he = FS.forestOldHeight(o.edge), fall = smooth(0, 700, o.beyond);
	return lerp(he, 34, fall) + 7 * fbm(x / 260, y / 260, s, 3) * smooth(0, 120, o.beyond) + 1.6 * fbm(x / 60, y / 60, s + 1, 2);
}
// The Swamp (slice 5): its old ground made again on its own frame (forest_swamp.mjs: hummocks, its water's floors under
// the surface at +0.6 m, domes, bone mounds, the five pools, the Ossuary, the Mother's Throat, the causeways) where it
// maps; past its old south edge, S6 the Willow Carr rises gently to the meadow. Along the Frozen tundra's border the
// swamp ends at the Weeping Wall: its ground climbs to the Tundra's own over ~70 m (step 1 doesn't blend the two), so
// the Tundra's edge stands over the swamp as a scarp (the Crown's foot of the old land, its falls).
const WALL_W = 70;
// (11-26) Where the Weeping Wall's five falls come down, the wall stands as a cliff the water has scoured to the rock
// (wall_rock below; rock walls grow on it): its climb over 30 m within ~50 m of each fall's line, not 70 (a ~45 degree
// grass slope, the falls running down it like water down a lawn). The wall runs out from the meadow, so "along it" is
// a point's distance from the island's middle; the falls cross it at their own radius.
const FALL_R = JSON.parse(fs.readFileSync(path.join(root, "Data/swamp.json"), "utf8")).falls.map((f) => Math.hypot(...FS.toRound("swamp", [f.x, f.y])));
// (not the third: the Gullet opens into the wall beside it at the wall's foot, its way in up the gentle slope; its cliff
// moved the foot into the wall and the Gullet's mouth 13 m up it)
const fallBand = (x, y) => { const r = Math.hypot(x, y); let n = 0; FALL_R.forEach((fr, i) => { if (i !== 2) n = Math.max(n, 1 - smooth(30, 75, Math.abs(r - fr))); }); return n; };
function landS(x, y, c) {
	const o = FS.fromRound("swamp", [x, y]);
	let h;
	if (o.beyond <= 0) {
		// (round 10: where the map squeezes the old land, along its coast up to 7 times, one point of the old ground per
		// sample folded its pools and hummocks into stripes; there the old ground is averaged over the sample's footprint)
		const ox = FS.fromRound("swamp", [x + STEP, y]).at, oy = FS.fromRound("swamp", [x, y + STEP]).at;
		const jx = [ox[0] - o.at[0], ox[1] - o.at[1]], jy = [oy[0] - o.at[0], oy[1] - o.at[1]];
		const sq = Math.max(Math.hypot(jx[0], jx[1]), Math.hypot(jy[0], jy[1])) / STEP;
		if (sq > 1.3) {
			const n = Math.min(6, Math.ceil(sq * 1.5));
			let sum = 0;
			for (let a = 0; a < n; a++) for (let b = 0; b < n; b++) { const u = (a + 0.5) / n - 0.5, v = (b + 0.5) / n - 0.5; sum += FS.swampOldHeight([o.at[0] + jx[0] * u + jy[0] * v, o.at[1] + jx[1] * u + jy[1] * v]); }
			h = sum / (n * n);
			// (squeezed past 2 times, its hummocks and pools still came out as thin parallel bands, rows of stripes from
			// afar: there the ground is a swamp's of its own, pools and hummocks round the water's level, in the island's metres)
			const own = FS.SWAMP_SEA_Z - 0.05 + 0.95 * fbm(x / 48, y / 48, 1311, 3) + 0.3 * fbm(x / 16, y / 16, 1312, 2);
			h = lerp(h, own, smooth(1.4, 2.6, sq));
		} else h = FS.swampOldHeight(o.at);
	}
	else {
		const he = Math.max(1.4, FS.swampOldHeight(o.edge)), rise = smooth(0, 800, o.beyond);
		h = lerp(he, 9, rise) + 0.5 * fbm(x / 70, y / 70, 1301, 3) + 1.5 * fbm(x / 300, y / 300, 1302, 2) * rise;
	}
	const dT = o.toLo + 18 * fbm(x / 140, y / 140, 1303, 2), WW = lerp(WALL_W, 32, fallBand(x, y));
	if (dT < WW) {
		const top = landT(x, y, c), t = 1 - Math.max(0, dT - 15) / (WW - 15);
		h = Math.max(h, lerp(h, top, Math.pow(t, 1.8)));
	}
	return h;
}

// The Storm peaks (slice 6): the old landscape's own ground where it maps (Tools/terrain/storm_desert.mjs: its heights
// x HEIGHT_P, its gorges, needles, cliffs and the Crown kept) up to its crest; past the crest, P7 the Crown's Foot: the
// mountain front falling to the meadow, steep under the crest and easing out (a mountain's concave foot), in spurs and
// gullies, the old crest's gaps (Stormgut) running on down it as valleys.
const P_FOOT = 980;   // m from the crest to the foot
// (look round 5: Strikerock, the old 18 m tor and its 6 m notch at 0.7x and stretched, came out a trench in a flat shelf)
// Made again in the island's metres: a granite tor 21 m over the ground round it, 52 x 40 m, its sides steep and lumpy,
// split end to end by the strike's 8 m notch (along the old land's N-S, turned with the map) down to the ground; the old
// bump taken off first. The shrine (old x -1,872) stands on the east half's top, as it did.
const TOR_OLD = [-1880, -3350], TOR_C = SD.toRound("storm_peaks", TOR_OLD), TOR_AX = SD.yawToRound("storm_peaks", TOR_OLD, 90) * RAD;
const TOR_BASE = (() => { let s = 0; for (let k = 0; k < 16; k++) s += SD.stormOldHeight([TOR_OLD[0] + 62 * Math.cos(k * Math.PI / 8), TOR_OLD[1] + 62 * Math.sin(k * Math.PI / 8)]); return s / 16; })();
function strikerock(x, y, h, at) {
	const rOld = Math.hypot(at[0] - TOR_OLD[0], at[1] - TOR_OLD[1]);
	if (rOld > 64) return h;
	h = lerp(h, TOR_BASE, 1 - smooth(48, 64, rOld));
	const dx = x - TOR_C[0], dy = y - TOR_C[1], u = dx * Math.cos(TOR_AX) + dy * Math.sin(TOR_AX), v = -dx * Math.sin(TOR_AX) + dy * Math.cos(TOR_AX);
	const e = Math.hypot(u / 26, v / 20);
	if (e >= 1) return h;
	let z = TOR_BASE + 21 * (1 - Math.pow(smooth(0.5, 1, e), 1.6)) + (0.4 + 1.6 * smooth(0.4, 0.9, e)) * fbm(x / 7, y / 7, 1471, 2);
	z = lerp(TOR_BASE + 0.8, z, smooth(3.4, 4.8, Math.abs(v)));
	return Math.max(h, z);
}
// (look round 5: the old landscape's faces, stretched across the wedge and drawn on a 4 m grid, read as smooth grey putty:
// knife-edged crests, melted horns, cliffs combed into stripes.) The Storm's rock, in the old land's metres: steep ground
// (over ~37 degrees there) taken from a point wandered up to ~9 m (so a cliff's line and a crest's edge run jagged in
// buttresses and gullies), laid in rock bands 7-12 m thick whose heights wander (broken ledges on the faces), and roughened in
// ridges. None of it within ~30 m of what was placed on the old ground (routes, sites, the kit, rods, bridges, overhangs,
// shrines, gust paths), so those still stand where they stood on it.
const P_KEEP = (() => {
	const D = SD.OLD_STORM, X0 = D.frame.x0, Y0 = D.frame.y0, C = 8, n = Math.ceil((D.frame.samples - 1) * D.frame.step / C) + 1;
	const dist = new Float32Array(n * n).fill(1e9), front = [];
	const seed = (x, y, r) => {
		const i0 = Math.floor((x - r - X0) / C), i1 = Math.ceil((x + r - X0) / C), j0 = Math.floor((y - r - Y0) / C), j1 = Math.ceil((y + r - Y0) / C);
		for (let j = Math.max(0, j0); j <= Math.min(n - 1, j1); j++) for (let i = Math.max(0, i0); i <= Math.min(n - 1, i1); i++) {
			if (Math.hypot(X0 + i * C - x, Y0 + j * C - y) > r) continue;
			const k = j * n + i;
			if (dist[k] > 0) { dist[k] = 0; front.push(k); }
		}
	};
	const line = (pts, r) => { for (let p = 0; p + 1 < pts.length; p++) { const [ax, ay] = pts[p], [bx, by] = pts[p + 1], L = Math.hypot(bx - ax, by - ay); for (let s = 0; s <= L; s += 4) seed(ax + (bx - ax) * s / L, ay + (by - ay) * s / L, r); } if (pts.length === 1) seed(pts[0][0], pts[0][1], r); };
	for (const r of D.routes) line(r.pts, (r.w || 6) / 2 + 4);
	for (const g of D.gusts || []) if (g.pts) line(g.pts, (g.w || 6) / 2 + 4);
	const siteR = { summit_nest: 70, camp: 60, rodfield: 90, fort: 45, monastery: 45, ring_west: 40, bridge_nine: 30 };
	for (const s of D.sites) seed(s.x, s.y, siteR[s.kind] || 25);
	for (const s of D.kit) seed(s.x, s.y, 12);
	for (const r of D.rods) seed(r.x, r.y, 6);
	for (const o of D.overhangs) seed(o.x, o.y, 16);
	for (const s of D.shrines || []) seed(s.x ?? s[0], s.y ?? s[1], 14);
	for (const b of D.bridges) line([b.from, b.to], 14);
	// (8-neighbour chamfer distance out from them, metres)
	let cur = front;
	while (cur.length) {
		const next = [];
		for (const k of cur) {
			const i = k % n, j = (k - i) / n;
			for (let dj = -1; dj <= 1; dj++) for (let di = -1; di <= 1; di++) {
				if (!di && !dj) continue;
				const p = i + di, q = j + dj;
				if (p < 0 || q < 0 || p >= n || q >= n) continue;
				const m = q * n + p, d = dist[k] + (di && dj ? C * 1.414 : C);
				if (d < dist[m]) { dist[m] = d; next.push(m); }
			}
		}
		cur = next;
	}
	return (x, y) => {
		const i = Math.round((x - X0) / C), j = Math.round((y - Y0) / C);
		return i < 0 || j < 0 || i >= n || j >= n ? 1 : smooth(6, 34, dist[j * n + i]);
	};
})();
function stormRock(at) {
	const H = SD.stormOldHeight, [x, y] = at, e = 4;
	const h = H(at), keep = P_KEEP(x, y);
	if (keep <= 0) return h;
	const g = Math.hypot(H([x + e, y]) - H([x - e, y]), H([x, y + e]) - H([x, y - e])) / (2 * e);
	const k = smooth(0.75, 1.5, g) * keep;
	if (k <= 0.01) return h;
	const wx = 9 * fbm(x / 46, y / 46, 1481, 3), wy = 9 * fbm(x / 46 + 5.2, y / 46 - 1.3, 1482, 3);
	let z = H([x + wx * k, y + wy * k]);
	// (the ledges break off within tens of metres and thicken and thin: at one height for hundreds of metres they read as
	// terraced fields)
	const band = 7 + 5 * (0.5 + 0.5 * fbm(x / 210, y / 210, 1485, 2)), off = 8 * fbm(x / 55, y / 55, 1483, 2), t = (z + off) / band, f = t - Math.floor(t);
	z = lerp(z, (Math.floor(t) + smooth(0.3, 0.7, f)) * band - off, 0.38 * k);
	return z + k * 2.4 * (0.5 - Math.abs(fbm(x / 17, y / 17, 1484, 2)));
}
// (look round 5: the rust pools' ledge under the Spire, stretched, came out a gully's side, the pools tilted discs over it;
// round 6: two of the Hanging Monastery's four cells stood on 26-32 degree slopes, half in the face) Their ledges levelled
// again: round each (old metres) at its own height, eased out over 6 more. [x, y, flat radius]
const LEDGES = (() => {
	const out = [];
	const rust = SD.OLD_STORM.sites.find((s) => s.id === "rust_pools");
	if (rust) out.push([rust.x, rust.y, 12]);
	// (the cells' ledges, WRStormWorld.cpp's monastery: storm_desert_content.mjs writes them onto the map)
	for (const [x, y] of [[-830, -3300], [-760, -3290], [-800, -3330], [-700, -3330]]) out.push([x, y, 5]);
	return out.map(([x, y, r]) => ({ x, y, r, z: SD.stormOldHeight([x, y]) }));
})();
const ledges = (at, h) => {
	for (const L of LEDGES) {
		const r = Math.hypot(at[0] - L.x, at[1] - L.y);
		if (r < L.r + 6) h = lerp(h, L.z, 1 - smooth(L.r, L.r + 6, r));
	}
	return h;
};
// (Storm look round 7: the Last Stair came over the Summit Nest's rim through a slot as deep as the lip, its walls sheer:
// from the bowl a striped panel, the rock's strata drawn down a vertical face) Its notch through the rim opened out into
// a saddle, its sides falling at 40 degrees to the stair's line (old metres; the stair's own heights, raw, as the land's).
const LAST_STAIR = ((SD.OLD_STORM.routes || []).find((r) => r.id === "last_stair") || { pts: [] }).pts.slice(-24);
function summitNotch(at, h) {
	const dn = Math.hypot(at[0] + 200, at[1] + 3300);
	if (dn < 16 || dn > 75 || LAST_STAIR.length < 2) return h;
	let best = 1e9, bz = 0;
	for (let q = 1; q < LAST_STAIR.length; q++) {
		const [ax, ay, az] = LAST_STAIR[q - 1], [bx, by, bzz] = LAST_STAIR[q];
		const ex = bx - ax, ey = by - ay, l2 = ex * ex + ey * ey || 1, u = Math.max(0, Math.min(1, ((at[0] - ax) * ex + (at[1] - ay) * ey) / l2));
		const d = Math.hypot(at[0] - ax - ex * u, at[1] - ay - ey * u);
		if (d < best && typeof az === "number" && typeof bzz === "number") { best = d; bz = az + (bzz - az) * u; }
	}
	if (best > 40) return h;
	const cap = 2 + SD.HEIGHT_P * bz + 0.4 + Math.max(0, best - 3) * 0.84;
	return h > cap ? lerp(h, cap, smooth(75, 55, dn)) : h;
}
function landP(x, y) {
	const o = SD.fromRound("storm_peaks", [x, y]);
	if (o.beyond <= 0) return summitNotch(o.at, strikerock(x, y, ledges(o.at, stormRock(o.at)), o.at));
	const he = SD.edgeMean("storm_peaks", [x, y], SD.stormOldHeight), b = Math.min(1, o.beyond / P_FOOT), foot = 34;
	const spur = (1 - Math.abs(fbm(x / 210, y / 210, 1401, 3)) * 2.2) * (1 - b) * b * 4;   // ridges and gullies, none at the crest or the foot
	return foot + (he - foot) * Math.pow(1 - b, 2) + Math.max(-0.5, spur) * 0.18 * (he - foot) * (1 - b) + 1.8 * fbm(x / 60, y / 60, 1402, 2);
}
// The Desert (slice 7): its old runtime land's ground where it maps (the Erg's dunes and the Mother Dune, the White Pan
// at its 26 m, the Red Canyons' mesas and slots, the wadis, the Spine); past the Spine, D6 the Reg: a stony plain in
// low swells, falling gently to the meadow.
// (look round 2: the old Erg's crescent dunes stand one to a jittered 200 x 170 m cell, and stretched across the wedge
// they read as rows from any height.) The Erg's field made again in the island's own metres: the old ground under its
// dunes (the lowest of it round each point) and new crescents on it, scattered (one to a 230 x 190 m cell, jittered most of
// the way across it, every eighth cell bare), 6-28 m high, their horns downwind (the old east wind, turned with the map);
// none round the Mother Dune, whose arms are its own. ergK: how much of a point is the field.
const MOTHER_OLD = SD.OLD_DESERT.mother;
const ERG_WIND = (() => { const tn = SD.turnAt("desert", [-1600, -6900]) * RAD; return [Math.cos(Math.PI + tn), Math.sin(Math.PI + tn)]; })();
// (the old field's own box: old x -2,300 .. -1,120 (the Wreck Strand's dunes to the Pan's rim), y -7,450 .. -6,300)
const ergK = ([ox, oy]) => smooth(-2380, -2180, ox) * (1 - smooth(-1320, -1180, ox)) * smooth(-7520, -7400, oy) * (1 - smooth(-6420, -6260, oy))
	* smooth(450, 900, Math.hypot(ox - MOTHER_OLD[0], oy - MOTHER_OLD[1]));
const ehash = (i, j, s) => { let h = (Math.imul(i, 374761393) + Math.imul(j, 668265263) + Math.imul(s, 1442695041)) | 0; h = Math.imul(h ^ (h >>> 13), 1274126177); return ((h ^ (h >>> 16)) >>> 0) / 4294967296; };
function ergDunes(x, y) {
	// (the wind frame: X against the wind, so the old barchan's shape holds: its slipface on the -X side, its horns -X)
	const X = -(x * ERG_WIND[0] + y * ERG_WIND[1]), Y = -x * ERG_WIND[1] + y * ERG_WIND[0], CX = 230, CY = 190;
	const ci = Math.floor(X / CX), cj = Math.floor(Y / CY);
	let best = 0, lee = false;
	for (let a = -1; a <= 1; a++) for (let b = -1; b <= 1; b++) {
		const i = ci + a, j = cj + b;
		if (ehash(i, j, 7) < 0.125) continue;
		const cx = (i + 0.1 + 0.8 * ehash(i, j, 1)) * CX, cy = (j + 0.1 + 0.8 * ehash(i, j, 2)) * CY;
		const H = 6 + 22 * Math.pow(ehash(i, j, 3), 1.4), W = 50 + 70 * ehash(i, j, 4) * (0.6 + H / 40);
		const ly = (Y - cy) / W;
		if (Math.abs(ly) >= 1) continue;
		const lx = (X - cx) + (0.45 + 0.2 * ehash(i, j, 5)) * W * ly * ly;
		const A = H * Math.pow(1 - ly * ly, 0.7);
		const z = lx < 0 ? A + lx * 0.62 : A - lx * 0.19;
		if (z > best) { best = z; lee = lx < 0 && z > 1.5; }
	}
	return { h: best, lee };
}
// (look round 3: the Mother Dune, stretched across the wedge, came out a plain smooth cone, its arms flattened) Made again
// in the island's metres: the 140 m peak, a 23-degree cone, and its three razor arms (30-degree sides) turned with the
// map, each bending as it runs out and its crest rising and falling; the old dune taken off the ground under it first.
const MOTHER_C = SD.toRound("desert", [MOTHER_OLD[0], MOTHER_OLD[1]]), MOTHER_H = MOTHER_OLD[2];
const MOTHER_ARMS = MOTHER_OLD[3].map((a) => a + SD.turnAt("desert", [MOTHER_OLD[0], MOTHER_OLD[1]]));
const MOTHER_BASE = (() => { let s = 0; for (let k = 0; k < 16; k++) s += SD.desertOldHeight([MOTHER_OLD[0] + 680 * Math.cos(k * Math.PI / 8), MOTHER_OLD[1] + 680 * Math.sin(k * Math.PI / 8)]); return s / 16; })();
function motherDune(x, y) {
	const dx = x - MOTHER_C[0], dy = y - MOTHER_C[1], r = Math.hypot(dx, dy);
	let h = MOTHER_H - r * 0.42 + 1.5 * fbm(x / 40, y / 40, 1461, 2) * smooth(20, 80, r);
	MOTHER_ARMS.forEach((a0, i) => {
		const a = (a0 + 22 * Math.sin(r / 210 + i * 2.1)) * RAD, s = dx * Math.cos(a) + dy * Math.sin(a), n = Math.abs(-dx * Math.sin(a) + dy * Math.cos(a));
		if (s < 0 || s > 620) return;
		const z = MOTHER_H * Math.pow(1 - s / 660, 1.3) + 3 * Math.sin(s / 41 + i * 1.7) * smooth(40, 120, s) - n * 0.58;
		if (z > h) h = z;
	});
	return Math.max(0, h);
}
const ergBase = (at) => { let m = SD.desertOldHeight(at); for (let a = 0; a < 8; a++) m = Math.min(m, SD.desertOldHeight([at[0] + 70 * Math.cos(a * Math.PI / 4), at[1] + 70 * Math.sin(a * Math.PI / 4)])); return m; };
// (look round 5: the Red Canyons' mesas, buttes and canyon walls, stretched, read as smooth pink putty.) Their rock, in the
// old land's metres: steep canyon ground (over ~30 degrees there, in D4) laid in sandstone beds 3.5-6 m thick, each a
// ledge over a steeper face (so the walls step as layered rock does), the wall's line wandering up to ~4 m; none within
// ~25 m of what stood on the old ground (sites, landmarks, the kit, caves, routes, the stelae) or in the slots.
const D_KEEP = (() => {
	const D = SD.OLD_DESERT, X0 = -3104, Y0 = -7960, C = 8, n = Math.ceil(2840 / C) + 1;
	const near = new Uint8Array(n * n);
	const seed = (x, y, r) => {
		for (let j = Math.max(0, Math.floor((y - r - Y0) / C)); j <= Math.min(n - 1, Math.ceil((y + r - Y0) / C)); j++) for (let i = Math.max(0, Math.floor((x - r - X0) / C)); i <= Math.min(n - 1, Math.ceil((x + r - X0) / C)); i++) {
			const d = Math.hypot(X0 + i * C - x, Y0 + j * C - y);
			if (d < r) near[j * n + i] = Math.max(near[j * n + i], Math.round(255 * (1 - smooth(r * 0.6, r, d))));
		}
	};
	for (const s of [...D.sites, ...D.landmarks]) seed(s.x, s.y, 40);
	for (const s of D.kit || []) if (typeof s.x === "number") seed(s.x, s.y, 18);
	for (const c of D.caves || []) seed(c.x, c.y, 45);
	for (const r of Object.values(D.routes || {})) if (Array.isArray(r)) for (let p = 0; p + 1 < r.length; p++) { const [ax, ay] = r[p], [bx, by] = r[p + 1], L = Math.hypot(bx - ax, by - ay); for (let s = 0; s <= L; s += 6) seed(ax + (bx - ax) * s / L, ay + (by - ay) * s / L, 14); }
	for (const t of D.tilted || []) for (const p of [t.stela, t.cache]) if (p) seed(p[0], p[1], 16);
	return (x, y) => { const i = Math.round((x - X0) / C), j = Math.round((y - Y0) / C); return i < 0 || j < 0 || i >= n || j >= n ? 1 : 1 - near[j * n + i] / 255; };
})();
function desertRock(at) {
	const H = SD.desertOldHeight, [x, y] = at, e = 4;
	const h = H(at);
	let canyon = 0;
	for (const [dx, dy] of [[0, 0], [24, 0], [-24, 0], [0, 24], [0, -24]]) if (SD.oldZone("desert", [x + dx, y + dy]) === "c") canyon += 0.2;
	if (canyon <= 0) return h;
	const keep = D_KEEP(x, y) * canyon;
	if (keep <= 0.01) return h;
	for (let a = 0; a < 6; a++) if (SD.desertOldSurface([x + 10 * Math.cos(a * 1.047), y + 10 * Math.sin(a * 1.047)]) === 14) return h;
	const g = Math.hypot(H([x + e, y]) - H([x - e, y]), H([x, y + e]) - H([x, y - e])) / (2 * e);
	const k = smooth(0.45, 1.0, g) * keep;
	if (k <= 0.01) return h;
	let z = H([x + 4 * k * fbm(x / 30, y / 30, 1491, 2), y + 4 * k * fbm(x / 30 + 3.1, y / 30 - 7.7, 1492, 2)]);
	const band = 3.5 + 2.5 * (0.5 + 0.5 * fbm(x / 260, y / 260, 1493, 2)), off = 1.5 * fbm(x / 400, y / 400, 1494, 2), t = (z + off) / band, f = t - Math.floor(t);
	z = lerp(z, (Math.floor(t) + smooth(0.45, 0.8, f)) * band - off, 0.65 * k);
	return z;
}
// (look round 5: the Hands Wall's and the Kite Cliffs' rock faces stood alone on the open ground: on the Old Island they
// were faces of the canyon, which the map didn't bring to them) The rock behind each made again: from just behind its face
// (1 m back), along its length and 12 m past each end, 25 m deep, at its top's height (the face's top), then falling off
// over 20 m. [old site id, half length m, its back (local y m), which way the rock lies (+-1 along local y), top over the
// ground m, local x of its middle] (the Hands face -Y, the kites' nests +Y)
const CLIFF_BACKS = [["S25", 14, 0.5, 1, 7.6, -1], ["S28", 10, -5, -1, 22.5, 0]].map(([id, half, back, dir, top, cx]) => {
	const s = SD.OLD_DESERT.sites.find((q) => q.id === id);
	if (!s) return null;
	const [X, Y] = SD.toRound("desert", [s.x, s.y]), yaw = SD.yawToRound("desert", [s.x, s.y], s.yaw || 0) * RAD;
	return { X, Y, c: Math.cos(yaw), s: Math.sin(yaw), half, back, dir, top, cx, base: SD.desertOldHeight([s.x, s.y]) };
}).filter(Boolean);
function cliffBacks(x, y, at, h) {
	for (const B of CLIFF_BACKS) {
		const dx = x - B.X, dy = y - B.Y, u = dx * B.c + dy * B.s - B.cx, v = (-dx * B.s + dy * B.c - B.back) * B.dir + B.back;
		if (v < B.back + 1 || v > B.back + 46 || Math.abs(u) > B.half + 12) continue;
		const along = 1 - smooth(B.half, B.half + 12, Math.abs(u)), deep = 1 - smooth(B.back + 26, B.back + 46, v);
		const top = B.base + B.top + 0.8 * fbm(x / 9, y / 9, 1497, 2);
		h = Math.max(h, lerp(h, top, Math.min(along, deep)));
	}
	return h;
}
function landD(x, y) {
	const o = SD.fromRound("desert", [x, y]);
	if (o.beyond <= 0) {
		let h = desertRock(o.at);
		const k = ergK(o.at), rOld = Math.hypot(o.at[0] - MOTHER_OLD[0], o.at[1] - MOTHER_OLD[1]);
		if (k > 0) h = lerp(h, ergBase(o.at) + ergDunes(x, y).h, k);
		if (rOld < 640) h = lerp(h, MOTHER_BASE, 1 - smooth(500, 640, rOld));
		const m = motherDune(x, y);
		return cliffBacks(x, y, o.at, m > 0 ? Math.max(h, MOTHER_BASE - 1 + m) : h);
	}
	const he = SD.edgeMean("desert", [x, y], SD.desertOldHeight), fall = smooth(0, 800, o.beyond);
	return lerp(he, 28, fall) + 3.5 * fbm(x / 300, y / 300, 1411, 3) * smooth(0, 150, o.beyond) + 0.8 * fbm(x / 50, y / 50, 1412, 2);
}

// The Graveyard (slice 8): its old runtime land's ground where it maps (the Grave Fields by the sea, the Mausoleum Rows,
// the Bone Pits and Chapel Heights, the Spine's west face up to its crest, Rootgrave's pass through it); past the crest,
// G5 the Downs: chalk spurs falling to the meadow.
const G_FOOT = 1100;   // m from the Spine's crest to the meadow's level
function landG(x, y) {
	const o = GWM.fromRound("graveyard", [x, y]);
	// (the crest is cut row by row: over its last few % eased into the edge's own smoothed height)
	if (o.beyond <= 0) return lerp(GWM.graveOldHeight(o.at), GWM.edgeAtOld("graveyard", o.at, GWM.graveOldHeight, 120), smooth(0.95, 1, o.u));
	const he = GWM.edgeMean("graveyard", [x, y], GWM.graveOldHeight, 120), b = Math.min(1, o.beyond / G_FOOT), foot = 34;
	const spur = (1 - Math.abs(fbm(x / 220, y / 220, 1501, 3)) * 2.2) * (1 - b) * b * 4;   // spurs and coombes, none at the crest or the foot
	return foot + (he - foot) * Math.pow(1 - b, 1.8) + Math.max(-0.5, spur) * 0.16 * Math.max(0, he - foot) * (1 - b) + 1.4 * fbm(x / 70, y / 70, 1502, 2);
}
// The Corrupted wasteland (slice 9): its old island's ground (the crest curve, its noise, its south shore, the Great
// Rift's lip, the Severance, the viaduct's ravine, the flattened squares); past the Spine's crest, W6 the Spine's foot
// falling in grey spurs to the meadow (west of the crest's end, from the Withered Forest's edge).
const W_FOOT = 1000;
function landW(x, y) {
	const o = GWM.fromRound("wasteland", [x, y]);
	if (o.beyond <= 0) return GWM.wasteOldHeight(o.at);
	const he = GWM.edgeMean("wasteland", [x, y], GWM.wasteOldHeight, 160), b = Math.min(1, o.beyond / W_FOOT), foot = 34;
	const spur = (1 - Math.abs(fbm(x / 230, y / 230, 1511, 3)) * 2.2) * (1 - b) * b * 4;
	return foot + (he - foot) * Math.pow(1 - b, 2) + Math.max(-0.5, spur) * 0.14 * Math.max(0, he - foot) * (1 - b) + 1.5 * fbm(x / 60, y / 60, 1512, 2);
}

// The Ocean & reefs (slice 10, Tools/terrain/ocean_map.mjs): its old ground where it maps, its sea with it (the kelp
// shelf, the reef crest and its lagoons as they were; the slope, the Blue Wall and the abyss pressed into the room left
// inside the island's ground); past the Spine's crest, O6 the Saltgate Vale falling to the meadow, the stream's valley
// down it and through Saltgate (section 3).
const O_FOOT = 950;
// (the Pound, Thalassor's walled lagoon, stands round: mapped point by point its ground came out oval, the terraces
// poking 9-22 m inside its wall; within 145 m of its middle the old ground is read moved whole, eased to the map's by 175)
const O_POUND = OCM.rigidAt(OCM.OLD_OCEAN.arenas.thalassor.at);
function landO(x, y) {
	const dp = Math.hypot(x - O_POUND.centre[0], y - O_POUND.centre[1]);
	if (dp < 145) return OCM.oceanOldHeight(O_POUND.back(x, y));
	const h = landOMapped(x, y);
	return dp < 175 ? lerp(OCM.oceanOldHeight(O_POUND.back(x, y)), h, smooth(145, 175, dp)) : h;
}
function landOMapped(x, y) {
	const o = OCM.fromRound([x, y]);
	// (the crest is cut row by row: over its last few % eased into the edge's own smoothed height)
	if (o.beyond <= 0) { const h = OCM.oceanOldHeight(o.at); return o.u > 0.95 ? lerp(h, OCM.edgeMean([x, y], 150), smooth(0.95, 1, o.u)) : h; }
	const he = OCM.edgeMean([x, y], 150), b = Math.min(1, o.beyond / O_FOOT), foot = 30;
	const spur = (1 - Math.abs(fbm(x / 240, y / 240, 1601, 3)) * 2.2) * (1 - b) * b * 4;   // spurs and coombes, none at the crest or the foot
	return foot + (he - foot) * Math.pow(1 - b, 1.7) + Math.max(-0.5, spur) * 0.15 * Math.max(0, he - foot) * (1 - b) + 1.3 * fbm(x / 70, y / 70, 1602, 2);
}

// Land k's height at (x, y): c = 0 at the coast, 1 at the meadow's edge.
const prof = (c) => smooth(0, 0.6, c) * (1 - 0.85 * smooth(0.65, 1, c));
function landH(k, x, y, c) {
	const p = prof(c);
	switch (LANDS[k].id) {
		case "storm_peaks": return landP(x, y);
		case "desert": return landD(x, y);
		case "forest": return landF(x, y);
		case "tundra": return landT(x, y, c);
		case "swamp": return landS(x, y, c);
		case "ocean": return landO(x, y);
		case "graveyard": return landG(x, y);
		case "wasteland": return landW(x, y);
		case "volcanic": return landV(x, y, c);
	}
	return 10 + 50 * p;
}

// ---- 1. every sample's shape: the lands blended across their borders, the meadow, the coast and the sea floor ------
const H = new Float32Array(N * N), S = new Uint8Array(N * N), OWN = new Int8Array(N * N);
// (the land a sample is blended with across its nearest border, -1 past BLEND_W: the walls' talus reaches into it)
const NBR = new Int8Array(N * N).fill(-1);
const SURF = { bed: 1, bank: 2, sand: 3, shore_rock: 6, road: 7, main_road: 10, plaza: 11, lake_bed: 12, cobble: 13,
	wheat: 14, wheat2: 15, barley: 16, barley2: 17, greens: 18, greens2: 19, ploughed: 20, ploughed2: 21, fallow: 22, fallow2: 23,
	// The Volcanic's and the Tundra's (slices 2 and 3).
	ash: 24, black_sand: 25, pahoehoe: 26, aa: 27, obsidian: 28, sulfur: 29, steam_ground: 30, acid: 31, basalt: 32, scoria: 33,
	cinder: 34, cinder_grass: 35, kipuka: 36, lava: 37, lava_crust: 38, snow: 39, snow_forest: 40, lake_ice: 41, glacier: 42,
	crevasse: 43, thaw_moss: 44, shingle: 45, ice: 46, oxide: 47, snow_crack: 48, moss_crack: 49,
	// The Ashfall Woods and the Mammoth Steppe (11-20), and each old sub-zone's own touches.
	steppe: 50, ash_pale: 51, charcoal: 52, lichen_rock: 53, pumice: 54, moraine: 55, copper: 56, snow_road: 57,
	// (round 9) a road's grassy verge: its bed keeps its width, the worn track down its middle narrower
	verge: 58,
	// (round 14) the rim of an old snow patch on the Steppe and the Thaw: thinning, dirtied, the ground showing through
	old_snow: 59,
	// The Ancient forest's and the Swamp's (slices 4 and 5): the forest's old surfaces (its dunes, marsh, roads and trails
	// worn into the ground), the swamp's mud under its water and its quag.
	dune: 60, marsh: 61, trail: 62, mud: 63, quag: 64, bloodmoss: 65, wall_rock: 66, salt_crust: 67, bog_ice: 68, guano: 69,
	// The Desert's (slice 7): its old land's ground classes (WRDesertTypes EWRDesertSurf 2..22; its plain sand is each
	// sub-zone's own ground), and the Storm peaks' (slice 6): its scree, granite, lichen, high snow, the Glass Scar's
	// fulgurite and the rye terraces.
	d_wetsand: 70, d_salt: 71, d_brine: 72, d_grass: 73, d_softsand: 74, d_slipface: 75, d_shellgrit: 76, d_quicksand: 77,
	d_oasis: 78, d_gravel: 79, d_hardpan: 80, d_redrock: 81, d_slot: 82, d_glass: 83, d_pavement: 84, d_blown: 85,
	d_nitre: 86, d_plaza: 87, d_spine: 88, p_scree: 89, p_granite: 90, p_lichen: 91, p_snow: 92, p_glass: 93, p_rye: 94,
	// (look round 1) the White Pan's crust cracked into polygons
	d_crack: 95,
	// The Graveyard's (slice 8): its old land's ground classes (Data/lands/graveyard.json surfaces 1..12), and the
	// Wasteland's (slice 9): the glass at its rifts and the Glass Sea, the burned stand, the Grey Strand's black sand.
	g_chalk: 96, g_soil: 97, g_bone: 99, g_lime: 100, g_pave: 101, g_shingle: 102, g_cliff: 103, g_bed: 104,
	g_asphodel: 105, g_grey: 106, g_litter: 107, w_glass: 108, w_burnt: 109, w_blacksand: 110, w_crack: 111, w_shingle: 112,
	// The Ocean's (slice 10): its old land's ground classes with none of the island's to stand for them (Data/lands/ocean.json
	// surfaces; its sand, mud, marsh, road and dune are the island's own).
	o_wetsand: 113, o_shelf: 114, o_wetrock: 115, o_pool: 116, o_terrace: 117, o_salt: 118, o_shallows: 119, o_kelp: 120,
	o_barren: 121, o_reef: 122, o_slope: 123, o_wall: 124, o_ooze: 125, o_granite: 126, o_oyster: 127, o_road: 128 };
// The Graveyard's old surface classes as the round island's (3, the flags, never painted: none).
const GRAVE_SURF = [0, SURF.g_chalk, SURF.g_soil, 0, SURF.g_bone, SURF.g_lime, SURF.g_pave, SURF.g_shingle, SURF.g_cliff,
	SURF.g_bed, SURF.g_asphodel, SURF.g_grey, SURF.g_litter];
// The Desert's old surface classes (desert.mjs SURF) as the round island's.
const DESERT_SURF = [0, 0, SURF.d_wetsand, SURF.d_salt, SURF.d_brine, SURF.d_grass, SURF.d_softsand, SURF.d_slipface, SURF.d_shellgrit,
	SURF.d_quicksand, SURF.d_oasis, SURF.d_gravel, SURF.d_hardpan, SURF.d_redrock, SURF.d_slot, SURF.d_glass, SURF.d_pavement,
	SURF.d_blown, SURF.road, SURF.d_nitre, SURF.d_plaza, 0, SURF.d_spine];
// The Ocean's old surface classes (ocean.mjs: 1 sand .. 20 dune) as the round island's.
const OCEAN_SURF = [0, SURF.sand, SURF.o_wetsand, SURF.o_shelf, SURF.o_wetrock, SURF.o_pool, SURF.o_terrace, SURF.o_salt, SURF.o_shallows,
	SURF.o_kelp, SURF.o_barren, SURF.o_reef, SURF.o_slope, SURF.o_wall, SURF.o_ooze, SURF.mud, SURF.marsh, SURF.o_road, SURF.o_granite,
	SURF.o_oyster, SURF.dune];
for (let j = 0; j < N; j++) {
	const y = -HALF + j * STEP;
	for (let i = 0; i < N; i++) {
		const x = -HALF + i * STEP, r = Math.hypot(x, y), deg = bearingOf(x, y), k = j * N + i;
		const cR = coastAt(deg), mR = meadowAt(deg);
		const dc = cR - r + 40 * fbm(x / 300, y / 300, 9, 3);           // metres inland of the coast (a ragged line)
		const c = Math.min(1, Math.max(0, 1 - (r - mR) / (cR - mR)));
		// The two lands either side of the nearest border, mixed over BLEND_W.
		const wd = norm(deg + warpDeg(x, y, Math.max(r, 1)) - FIRST_DEG);
		let a = 0; while (a < 8 && wd >= cum[a + 1]) a++;
		const toLow = (wd - cum[a]) * RAD * r, toHigh = (cum[a + 1] - wd) * RAD * r;
		let h = landH(a, x, y, c);
		const near = Math.min(toLow, toHigh);
		const nb = toLow < toHigh ? (a + 8) % 9 : (a + 1) % 9;
		const wall = (LANDS[a].id === "swamp" && LANDS[nb].id === "tundra") || (LANDS[a].id === "tundra" && LANDS[nb].id === "swamp");
		if (near < BLEND_W && r > 300 && !wall) {
			const b = nb;
			h = lerp(h, landH(b, x, y, c), 0.5 * (1 - near / BLEND_W));
			NBR[k] = b;
		}
		OWN[k] = a;
		// The volcano rises out of the Volcanic near its cape (and its flanks run onto the neighbours').
		const dv = Math.hypot(x - volcano[0], y - volcano[1]);
		if (dv < VOLCANO.shield) {
			h += VOLCANO.shieldHeight * Math.pow(1 - dv / VOLCANO.shield, 1.2);
			if (dv < VOLCANO.radius) {
				const cone = (d) => VOLCANO.height * Math.pow(Math.max(0, 1 - d / VOLCANO.radius), 1.6), R = VOLCANO.crater;
				const ba = Math.atan2(VOLCANO.breachTo[1] - volcano[1], VOLCANO.breachTo[0] - volcano[0]);
				const breach = Math.pow(Math.max(0, Math.cos(Math.atan2(y - volcano[1], x - volcano[0]) - ba)), 10);
				const floor = cone(R) - VOLCANO.craterDepth, rim = cone(R) + VOLCANO.lip;
				const lip = VOLCANO.lip * Math.exp(-(((dv - R) / 70) ** 2)) * (1 - breach);
				const wall = floor + (rim - floor) * Math.pow(dv / (R * (1 + 1.2 * breach)), VOLCANO.wallPower - 1.7 * breach);
				// Radial gullies down its flanks (rain on loose cinder), wandering a little.
				const th = Math.atan2(y - volcano[1], x - volcano[0]) + 0.3 * fbm(x / 260, y / 260, 91, 2);
				const gully = Math.pow(1 - Math.abs(Math.sin(th * 13)), 3.5) * (5 + 4 * fbm(th * 3, 1.7, 92, 2))
					* smooth(R + 25, R + 110, dv) * (1 - smooth(VOLCANO.radius * 0.72, VOLCANO.radius * 1.02, dv));
				h += (smin(cone(dv) + lip, wall, 12) - gully) * (1 + 0.07 * fbm(x / 110, y / 110, 77, 3));
			}
		}
		// The meadow: a green basin round the city's hill; the lands rise out of it over MEADOW_RISE.
		if (r < mR + MEADOW_RISE) {
			let hm = MEADOW_H + 2.2 * fbm(x / 420, y / 420, 21, 3) + 22 * (1 - smooth(250, 700, r));
			hm = lerp(hm, CITY_TOP, 1 - smooth(CITY_FLAT, CITY_FLAT + 40, r));
			h = lerp(hm, h, smooth(0, MEADOW_RISE, r - mR));
		}
		// The coast: beaches, cliffs where the land wants them, then the shelving sea floor and the reefs. One profile
		// through the sea's level (SEA_LEVEL) at the coastline, so the water meets the sand along that ragged line: it
		// stepped from +0.9 m to -0.5 m between two samples there, and the water's edge followed the 4 m grid in jogs.
		const cliff = cliffAt(deg), beachW = 70 * (1 - cliff) + 8, hIn = h;
		if (dc >= 0) {
			const beach = SEA_LEVEL + (1.1 + 0.4 * fbm(x / 60, y / 60, 5, 2)) * smooth(0, 16 + 10 * (1 - cliff), dc);
			h = lerp(beach, h, smooth(0, beachW, dc));
			if (dc < beachW * 0.8 && cliff < 0.5) S[k] = SURF.sand;
			else if (dc < 14 && cliff >= 0.5) S[k] = SURF.shore_rock;
		} else {
			const o = -dc, fall = 1 + 2 * cliff;
			h = SEA_LEVEL - (0.6 * smooth(0, 14, o) + 2.5 * fall * smooth(0, 300, o) + 7 * smooth(300, 1200, o) + 30 * smooth(1200, 2600, o));
			if (o > 250 && o < 1250) h += 2.2 * Math.max(0, fbm(x / 80, y / 80, 31, 3));   // the reefs
			if (o < 300) S[k] = SURF.sand;
		}
		// (slice 10) The Ocean has its own shore and sea (landO): the generic beach and sea floor only at its borders, eased
		// out over BLEND_W into its wedge, so its neighbours' coasts run into it without a step.
		if (LANDS[a].id === "ocean") {
			const wo = smooth(0, BLEND_W, near);
			h = lerp(h, hIn, wo);
			if (wo > 0.5) S[k] = 0;
		}
		H[k] = h;
	}
}
// The islets off the coast.
for (const s of islets) {
	const [ix, iy] = s.at, R = s.radius;
	for (let j = Math.max(0, Math.floor((iy - 1.6 * R + HALF) / STEP)); j < N; j++) {
		const y = -HALF + j * STEP; if (y > iy + 1.6 * R) break; if (y < iy - 1.6 * R) continue;
		for (let i = Math.max(0, Math.floor((ix - 1.6 * R + HALF) / STEP)); i < N; i++) {
			const x = -HALF + i * STEP; if (x > ix + 1.6 * R) break;
			const d = Math.hypot(x - ix, y - iy) / (R * (1 + 0.3 * fbm(x / 60, y / 60, 55, 2)));
			if (d < 1) { const k = j * N + i; H[k] = Math.max(H[k], 6 * (1 - d * d) + 0.5); if (d > 0.6) S[k] = SURF.shore_rock; }
		}
	}
}
// (Desert look round 5: the Wreck Strand's salt flats lie 10 m under its sand terrace in banks of 40-55 degrees, steeper
// than sand stands; on the 4 m grid they read as stretched walls) The Desert's sand settles: wherever two neighbouring
// samples differ by more than 33 degrees' worth, each moves half the excess toward the other (the bank's top slumps, its
// foot fills), until none do. Not the Red Canyons' rock, nor within D_KEEP of what stood on the old ground, nor the sea.
{
	const T = Math.tan(33 * RAD) * STEP, xs = RI.byId.desert.polygon.map((p) => p[0]), ys = RI.byId.desert.polygon.map((p) => p[1]);
	const i0 = Math.max(1, Math.floor((Math.min(...xs) + HALF) / STEP)), i1 = Math.min(N - 2, Math.ceil((Math.max(...xs) + HALF) / STEP));
	const j0 = Math.max(1, Math.floor((Math.min(...ys) + HALF) / STEP)), j1 = Math.min(N - 2, Math.ceil((Math.max(...ys) + HALF) / STEP));
	const may = new Map();
	const mayAt = (k) => {
		let r = may.get(k);
		if (r !== undefined) return r;
		r = false;
		if (OWN[k] === LAND_INDEX.desert && H[k] > SEA_LEVEL + 0.5) {
			const i = k % N, j = (k - i) / N, o = SD.fromRound("desert", [-HALF + i * STEP, -HALF + j * STEP]);
			r = o.beyond > 0 || (SD.oldZone("desert", o.at) !== "c" && D_KEEP(o.at[0], o.at[1]) > 0.5);
		}
		may.set(k, r);
		return r;
	};
	// (look round 7: at 150 passes it stopped short: the Wreck Strand's 13 m banks still stood at 50-60 degrees)
	let moved = 0, it = 0;
	for (; it < 500; it++) {
		let n = 0;
		for (let j = j0; j <= j1; j++) for (let i = i0; i <= i1; i++) {
			const k = j * N + i;
			if (OWN[k] !== LAND_INDEX.desert) continue;
			for (const d of [1, N]) {
				const m = k + d, diff = H[k] - H[m];
				if (Math.abs(diff) <= T + 0.05 || !mayAt(k) || !mayAt(m)) continue;
				const e = (Math.abs(diff) - T) * 0.5 * Math.sign(diff);
				H[k] -= e; H[m] += e; n++;
			}
		}
		moved += n;
		if (!n) break;
	}
	log(`desert sand settled: ${moved} moves in ${it} passes`);
}
log("shapes done");
// (RG_PROBE="x,y;x,y": the ground's height at those points after each stage, to find which one moved it)
const PROBES = (process.env.RG_PROBE || "").split(";").filter(Boolean).map((s) => s.split(",").map(Number));
const probe = (stage) => { if (PROBES.length) log(`probe ${stage}: ${PROBES.map(([x, y]) => H[Math.round((y + HALF) / STEP) * N + Math.round((x + HALF) / STEP)].toFixed(1)).join(" ")}`); };
probe("shapes");
// The Graveyard's walls eased (slice 8, look round 1): the map squeezes the Graveyard's width about 2x near its inner
// edge (2 km of old coast into ~1 km of wedge), so the Spine's face and Rootgrave's slopes came out as walls (half of
// the face over 45 degrees, a fifth over 65) drawn as smooth stretched stripes, and the crest's cut stood up as sheer
// faces over the Downs. Every pair of neighbours steeper than GR_TALUS degrees gives earth from the higher to the lower
// (a talus: the crest comes down, the foot fills, the face keeps its form), until none is. (A mean of a cut-only and a
// fill-only envelope was quicker but left flat pyramid facets.)
// (and the Wasteland's: its flattened squares cut 100 m walls into the Hollow's slopes, and the Spine's west face
// is its ground; earth crosses the two lands' border)
// (42: at 50 the eased faces still drew the ground's texture stretched down them in stripes, read as walls)
const GR_TALUS = 42;
// (fixed: samples that neither give nor take: the second pass, after the roads, holds their beds, the hidden ground and
// the caves laid since)
function easeWalls(label, fixed = null) {
	// (the two lands, and their neighbours' ground blended with them: the Downs against the Ocean's, the Wasteland's west
	// against the Volcanic's, stood as walls where only one side was eased)
	const TL = new Uint8Array(N * N), LT = new Uint8Array(LANDS.length); LT[LAND_INDEX.graveyard] = LT[LAND_INDEX.wasteland] = 1;
	for (let k = 0; k < N * N; k++) TL[k] = LT[OWN[k]] || (NBR[k] >= 0 && LT[NBR[k]]) ? 1 : 0;
	const OFF = new Int32Array([1, -1, N, -N, N + 1, N - 1, -N + 1, -N - 1]), MAX = new Float32Array(8);
	for (let q = 0; q < 8; q++) MAX[q] = Math.tan(GR_TALUS * RAD) * STEP * (q < 4 ? 1 : Math.SQRT2);
	// each pass over the samples that gave or took earth the pass before, and their neighbours
	let act = [];
	for (let k = 0; k < N * N; k++) if (TL[k] && H[k] > SEA_LEVEL && !(fixed && fixed[k])) act.push(k);
	const total = act.length, mark = new Int32Array(N * N);
	let it = 0;
	for (; it < 3000 && act.length; it++) {
		const next = [], stamp = it + 1;
		for (let a = 0; a < act.length; a++) {
			const k = act[a];
			for (let q = 0; q < 8; q++) {
				const n = k + OFF[q], d = H[k] - H[n];
				if (d <= MAX[q] || !TL[n] || (fixed && (fixed[k] || fixed[n]))) continue;
				const m = (d - MAX[q]) * 0.45;
				H[k] -= m; H[n] += m;
				if (m > 0.01) {
					if (mark[k] !== stamp) { mark[k] = stamp; next.push(k); }
					if (mark[n] !== stamp) { mark[n] = stamp; next.push(n); }
					for (let p = 0; p < 8; p++) { const r = n + OFF[p]; if (mark[r] !== stamp && TL[r]) { mark[r] = stamp; next.push(r); } }
				}
			}
		}
		act = next;
	}
	log(`the Graveyard's and the Wasteland's walls eased to ${GR_TALUS} degrees (${label}): ${total} samples, ${it} passes`);
}
// The Graveyard's trenches filled to shallow dales, before the walls are eased (12-27, Raven: "the biome i spawned in as a
// necromancer looks impossible to traverse just a bunch of deep grooves"): grave_dales.mjs. None on the Spine's face, and
// thinning out over 160 m at the land's borders.
{
	const GL = LAND_INDEX.graveyard, M = new Uint8Array(N * N), W = new Float32Array(N * N), F = new Float32Array(N * N).fill(1e9);
	for (let k = 0; k < N * N; k++) {
		if (OWN[k] !== GL) { if (H[k] > SEA_LEVEL + 0.6) F[k] = 0; continue; }
		const o = GWM.fromRound("graveyard", [-HALF + (k % N) * STEP, -HALF + Math.floor(k / N) * STEP]);
		if (o.beyond > 0) continue;
		M[k] = 1; W[k] = 1 - smooth(0.62, 0.8, o.u);
	}
	const A = STEP, B = STEP * Math.SQRT2;
	for (let k = N + 1; k < N * N - 1; k++) F[k] = Math.min(F[k], F[k - 1] + A, F[k - N] + A, F[k - N - 1] + B, F[k - N + 1] + B);
	for (let k = N * N - N - 2; k > 0; k--) F[k] = Math.min(F[k], F[k + 1] + A, F[k + N] + A, F[k + N + 1] + B, F[k + N - 1] + B);
	for (let k = 0; k < N * N; k++) if (M[k]) W[k] *= smooth(0, 160, F[k]);
	const r = GD.fillDales({ H, N, step: STEP, inLand: (k) => M[k], weight: (k) => W[k], seaLevel: SEA_LEVEL });
	log(`the Graveyard's trenches filled to dales: ${r.filled} samples raised, by ${r.most.toFixed(1)} m at most`);
}
easeWalls("their shapes");
probe("talus");
// The winterbourne's line down its dale, then the graveyards, each whole and square on level ground clear of it, of the
// roads and of the other places (grave_dales.mjs). Written for the content (grave_waste_content.mjs moves each plot's
// rows, walls and what lies in it the same way): Saved/RoundIsland/grave_ground.json, with the stream's water below.
const GRAVE_TO = (p) => GWM.toRound("graveyard", p);
let GRAVE_STREAM = [], GRAVE_PLOTS = [];
{
	const G = GWM.OLD_GRAVE, at = (x, y) => { const fi = (x + HALF) / STEP, fj = (y + HALF) / STEP, i = Math.max(0, Math.min(N - 2, Math.floor(fi))), j = Math.max(0, Math.min(N - 2, Math.floor(fj))), u = fi - i, v = fj - j, k = j * N + i; return (H[k] * (1 - u) + H[k + 1] * u) * (1 - v) + (H[k + N] * (1 - u) + H[k + N + 1] * u) * v; };
	const P = G.stream.map(GRAVE_TO), xs = P.map((p) => p[0]), ys = P.map((p) => p[1]);
	GRAVE_STREAM = GD.routeStream({ height: at, from: P[0], to: P[P.length - 1], box: [Math.min(...xs) - 320, Math.min(...ys) - 160, Math.max(...xs) + 320, Math.max(...ys) + 130], seaLevel: SEA_LEVEL });
	const to = (o) => GRAVE_TO([o.x, o.y]);
	// (the camps stand where the island's do: grave_waste_content.mjs campSites)
	const clear = [...G.sites.filter((q) => q.kind !== "camp").map((q) => [...to(q), q.landmark ? 55 : 26]), ...G.kit.map((q) => [...to(q), 12]), ...G.crypts.map((q) => [...to(q), 14]), ...RI.byId.graveyard.camps.map((c) => [...(Array.isArray(c) ? c : c.at), 40])];
	const dense = (pts) => { const o = []; for (let i = 1; i < pts.length; i++) { const [ax, ay] = pts[i - 1], [bx, by] = pts[i], n = Math.max(1, Math.ceil(Math.hypot(bx - ax, by - ay) / 8)); for (let q = i === 1 ? 0 : 1; q <= n; q++) o.push([ax + (bx - ax) * q / n, ay + (by - ay) * q / n]); } return o; };
	const lines = [...G.roads.map((r) => [dense(r.pts.map((p) => GRAVE_TO([p[0], p[1]]))), (r.w || 5) / 2 + 5]), [dense(RI.byId.graveyard.road), 11], [GRAVE_STREAM, 12]];
	GRAVE_PLOTS = GD.layPlots({ H, N, step: STEP, half: HALF, fields: G.fields, toRound: GRAVE_TO, turnAt: (p) => GWM.turnAt("graveyard", p), sampleH: at, clear, lines,
		inLand: (x, y) => { const k = Math.round((y + HALF) / STEP) * N + Math.round((x + HALF) / STEP); return OWN[k] === LAND_INDEX.graveyard; } });
	log(`the graveyards laid level: ${GRAVE_PLOTS.length} (the ground each was levelled from stood up to ${Math.max(...GRAVE_PLOTS.map((p) => p.off))} m off it; ${GRAVE_PLOTS.filter((p) => p.bad > 0).map((p) => p.id).join(", ") || "none"} touching something); the winterbourne ${GRAVE_STREAM.length} points`);
}
probe("plots");
// The Graveyard's and the Wasteland's ground cut at their mapped spots, round and square to themselves (slices 8 and 9;
// through the map their old cuts came out stretched): the crypt mouths' porches flat and their holes hidden (the old
// generator's numbers: a 9 x 7 m yard, the hole over the stair's first 7 m), the subsidence pits dug 3 m (their lids lie
// flush, WRGraveHazards), the two subsidence holes' shafts; the Great Rift's round hole with its worn lip, the hollow
// crust's pits. GW_UNDER: where a body is rightly under the ground there (the catacombs, the crypt stairs, the shafts,
// the rift), for the island land's underground ways.
const GW_UNDER = [], OC_UNDER = [];
{
	const G = GWM.OLD_GRAVE, DEG = Math.PI / 180;
	const at = (x, y) => { const i = Math.round((x + HALF) / STEP), j = Math.round((y + HALF) / STEP); return i < 0 || j < 0 || i >= N || j >= N ? -1 : j * N + i; };
	const around = (cx, cy, r, f) => { for (let j = Math.floor((cy - r + HALF) / STEP); j <= Math.ceil((cy + r + HALF) / STEP); j++) for (let i = Math.floor((cx - r + HALF) / STEP); i <= Math.ceil((cx + r + HALF) / STEP); i++) { if (i < 0 || j < 0 || i >= N || j >= N) continue; const x = -HALF + i * STEP, y = -HALF + j * STEP, d = Math.hypot(x - cx, y - cy); if (d <= r) f(j * N + i, d, x, y); } };
	const inRect = (cx, cy, yawDeg, hw, hl, f) => { const c = Math.cos(yawDeg * DEG), s = Math.sin(yawDeg * DEG); around(cx, cy, Math.hypot(hw, hl) + STEP, (k, d, x, y) => { const u = (x - cx) * c + (y - cy) * s, v = -(x - cx) * s + (y - cy) * c; if (Math.abs(u) <= hw && Math.abs(v) <= hl) f(k, u, v); }); };
	let crypts = 0, pits = 0;
	for (const c of G.crypts) {
		const [X, Y] = GWM.toRound("graveyard", [c.x, c.y]), yaw = GWM.yawToRound("graveyard", [c.x, c.y], c.yaw), k0 = at(X, Y);
		if (k0 < 0) continue;
		const top = H[k0];
		// the porch's yard flat (9 x 7 m, eased out over 10 m), then the hole over the flight's first part
		around(X, Y, 20, (k, d) => { H[k] = lerp(top, H[k], smooth(6, 16, d)); });
		const cs = Math.cos(yaw * DEG), sn = Math.sin(yaw * DEG);
		inRect(X + cs * 2.5, Y + sn * 2.5, yaw, 5.5, 2.6, (k) => { S[k] = 255; });
		GW_UNDER.push([X, Y, X + cs * (c.run + 4), Y + sn * (c.run + 4), 3]);
		// (and on from the flight's foot to its room: the level passage there was over the rescue's line)
		const room = G.catacombs.rooms.find((r) => r.id === c.room);
		if (room) { const [RX, RY] = GWM.toRound("graveyard", [room.x, room.y]); GW_UNDER.push([X + cs * (c.run + 2), Y + sn * (c.run + 2), RX, RY, 3.5]); }
		crypts++;
	}
	for (const h of G.holes) {
		const [X, Y] = GWM.toRound("graveyard", [h.x, h.y]), k0 = at(X, Y);
		if (k0 < 0) continue;
		const top = H[k0];
		inRect(X, Y, 0, 2.2, 2.2, (k) => { S[k] = 255; });
		around(X, Y, 14, (k, d) => { if (d > 3) H[k] = Math.min(H[k], lerp(top - 1.6, H[k], smooth(3, 14, d))); });
		GW_UNDER.push([X, Y, X + 0.1, Y, 4]);
	}
	// the chapel's crypt stair (the C12S shaft from the chapel's floor), moved whole with the chapel: its sample hidden
	{
		const L1 = G.sites.find((s) => s.id === "L1"), [CX, CY] = GWM.toRound("graveyard", [L1.x, L1.y]);
		const turn = GWM.turnAt("graveyard", [L1.x, L1.y]) * DEG, m = GWM.MIRROR.graveyard ? -1 : 1, dx = G.chapelStair.x - L1.x, dy = (G.chapelStair.y - L1.y) * m;
		const SX = CX + dx * Math.cos(turn) - dy * Math.sin(turn), SY = CY + dx * Math.sin(turn) + dy * Math.cos(turn);
		inRect(SX, SY, 0, 2.5, 2.5, (k) => { S[k] = 255; });
		GW_UNDER.push([SX, SY, SX + 0.1, SY, 6]);
	}
	// the lime pits levelled at their middles (through the map they lay on 3-7 m slopes, the slurry floating downhill)
	for (const [x, y, r] of G.hazards.lime || []) {
		const [X, Y] = GWM.toRound("graveyard", [x, y]), k0 = at(X, Y);
		if (k0 < 0) continue;
		const lv = H[k0];
		around(X, Y, r + 8, (k, d) => { H[k] = lerp(lv, H[k], smooth(r + 1, r + 8, d)); });
	}
	for (const [x, y] of G.hazards.subsidence || []) {
		// (one among a graveyard's graves goes with it; one that would fall in another's or in the stream isn't dug)
		const [X, Y] = GD.withPlot(GRAVE_PLOTS, [x, y], 0) || GWM.toRound("graveyard", [x, y]), k0 = at(X, Y);
		if (k0 < 0 || !GD.pitStands(GRAVE_PLOTS, GRAVE_STREAM, [x, y], [X, Y])) continue;
		const top = H[k0];
		around(X, Y, 9, (k, d) => { H[k] = d < 3.2 ? top - 3 : lerp(top, H[k], smooth(5, 9, d)); });
		pits++;
	}
	// the catacombs: every room along its length and every passage, mapped (round_ground keeps the old ground's heights,
	// so their chalk over them is the old)
	for (const r of G.catacombs.rooms) {
		const [X, Y] = GWM.toRound("graveyard", [r.x, r.y]), yaw = GWM.yawToRound("graveyard", [r.x, r.y], r.yaw) * DEG, hl = Math.max(r.w, r.spiral ? 12 : 0) / 2;
		GW_UNDER.push([X - Math.cos(yaw) * hl, Y - Math.sin(yaw) * hl, X + Math.cos(yaw) * hl, Y + Math.sin(yaw) * hl, Math.max(r.l, r.spiral ? 12 : 0) / 2 + 2]);
	}
	for (const L of G.catacombs.links) for (let q = 0; q < L.pts.length - 1; q += 3) {
		const a = GWM.toRound("graveyard", L.pts[q]), b = GWM.toRound("graveyard", L.pts[Math.min(L.pts.length - 1, q + 3)]);
		GW_UNDER.push([a[0], a[1], b[0], b[1], 3]);
	}
	// the Great Rift: round about its mapped middle, its lip the ground round it less its drop, inside hidden
	const RF = GWM.WASTE_RIFT, [RX, RY] = GWM.toRound("wasteland", RF.A);
	let ring = 0; for (let q = 0; q < 16; q++) { const k = at(RX + Math.cos(q * Math.PI / 8) * (RF.r + 10), RY + Math.sin(q * Math.PI / 8) * (RF.r + 10)); ring += H[k]; }
	const lip = ring / 16;
	around(RX, RY, RF.r + 12, (k, d) => { H[k] = lerp(lip - RF.lipDrop, H[k], smooth(RF.r, RF.r + 12, d)); if (d < RF.r - 2) S[k] = 255; });
	GW_UNDER.push([RX, RY, RX + 0.1, RY, RF.r + 4]);
	// the hollow crust's pits (WRVoidHazards lays the crust over each)
	for (const c of GWM.OLD_WASTE.crust || []) {
		const [X, Y] = GWM.toRound("wasteland", c.at), k0 = at(X, Y), r = c.r ?? 8, dp = c.depth ?? 5;
		if (k0 < 0) continue;
		const top = H[k0];
		around(X, Y, r + 4, (k, d) => { H[k] = d < r ? lerp(top - dp, top, smooth(r - 1.5, r, d)) : lerp(top, H[k], smooth(r, r + 4, d)); });
	}
	// The Ocean's (slice 10, ocean_map.mjs): its caves' and the Drowned Hall's rooms as its content moves them (whole, about
	// the first room / the Hall's middle), for the underground ways, a room's its radius + 6 m as on the Old Island (without
	// them the rescue lifted a diver out of the Hall and out of Lazarus Deep); the Saltkin Mine's adit (a porch cut into the
	// Spine's face at its floor, the hole over its first metres: it was buried 26 m under the face) and Lazarus Deep's mouth
	// in the Blue Wall the same; the Spouting Horn's vent hidden.
	{
		const O = OCM.OLD_OCEAN;
		// (its caves are laid with the land's own caves below, slice 10 look round 2)
		const RH = OCM.rigidAt(O.hall.at), HP = (p) => RH.place(p[0] - O.hall.at[0], p[1] - O.hall.at[1]);
		const hallRoom = (id) => { const r = O.hall.rooms.find((q) => q.id === id); return r && { ...r, at: RH.place(r.dx, r.dy) }; };
		for (const r of O.hall.rooms) { const [X, Y] = RH.place(r.dx, r.dy); OC_UNDER.push([X, Y, X + 0.1, Y, r.r + 6]); }
		// The Hall's ways in (look round 2: the ground covered all three): the Bell Tower's stairwell open under the tower
		// (4 x 4 m, square to the Hall); the Low Gate's sill 2-3 m under the sea floor, so the floor scoured out in front of it,
		// a trench 7 m wide falling to its sill over 16 m, its sides eased over 5 m; the Sluice Works' culvert coming up
		// under the Long Dyke's 7th stump (a hole there). Each held as underground.
		const turn = OCM.turnAt(O.hall.at);
		for (const w of O.hall.ways) {
			if (w.id === "bell_dive" && Array.isArray(w.from)) {
				const [X, Y] = HP(w.from), rm = hallRoom(w.to);
				inRect(X, Y, turn, 2.0, 2.0, (k) => { S[k] = 255; });
				if (rm) OC_UNDER.push([X, Y, rm.at[0], rm.at[1], 3]);
			} else if (w.id === "low_gate" && Array.isArray(w.at)) {
				const [X, Y] = HP(w.at), rm = hallRoom(w.to), sill = w.at[2] - 0.3;
				if (!rm) continue;
				const L0 = Math.hypot(X - rm.at[0], Y - rm.at[1]) || 1, ux = (X - rm.at[0]) / L0, uy = (Y - rm.at[1]) / L0;
				around(X + ux * 8, Y + uy * 8, 26, (k, d) => {
					const x = -HALF + (k % N) * STEP, y = -HALF + Math.floor(k / N) * STEP, sAl = (x - X) * ux + (y - Y) * uy, lat = Math.abs(-(x - X) * uy + (y - Y) * ux);
					if (sAl < -1) return;
					const floor = sill + Math.max(0, sAl) * 0.18, w8 = 1 - smooth(3.5, 8.5, lat);
					if (w8 > 0 && H[k] > floor) H[k] = lerp(H[k], floor, w8);
				});
				OC_UNDER.push([X, Y, rm.at[0], rm.at[1], 4]);
			} else if (w.id === "sluice_door" && Array.isArray(w.to)) {
				const [X, Y] = OCM.toRound([w.to[0], w.to[1]]), rm = hallRoom(w.from);
				inRect(X, Y, 0, 1.6, 1.6, (k) => { S[k] = 255; });
				if (rm) OC_UNDER.push([X, Y, rm.at[0], rm.at[1], 3]);
			}
		}
	}
	// (for grave_waste_content.mjs: the rift's lip as cut here)
	fs.mkdirSync(path.join(root, "Saved/RoundIsland"), { recursive: true });
	fs.writeFileSync(path.join(root, "Saved/RoundIsland/grave_waste_features.json"), JSON.stringify({ rift: { ring: lip } }, null, 1));
	log(`the Ocean's cuts: ${OC_UNDER.length} underground ways`);
	log(`the Graveyard's and the Wasteland's cuts: ${crypts} crypt mouths, ${G.holes.length} shafts, ${pits} subsidence pits, the Great Rift at ${RX.toFixed(0)}, ${RY.toFixed(0)} (lip ${lip.toFixed(1)} m), ${(GWM.OLD_WASTE.crust || []).length} crust pits`);
}
probe("cuts");
// The layers' cuts (12-02): Tools/terrain/crystal_content.mjs and fungal_content.mjs move the Old Island's networks under
// the Forest and the Tundra / the Graveyard and the Wasteland and say where they meet the ground
// (Saved/RoundIsland/<layer>_cuts.json, from their last run: run them, this, then them again; they measure the ground
// leaving these cuts out, so their numbers stay put). The Crystal caves': The Severance: a
// rift-cut gorge on the Forest-Tundra border, its floor along its line (down from the ground to the gate's floor and up
// again to its head), its walls near sheer (75 degrees) up to the ground, scree on its floor; the holes over the
// descents, the Organ's vents and the light shafts (hidden: the caves' rock is the ground there); the Sinking Geode's rind
// ramp open to the sky (a trench to its floor where it runs within 3 m of the ground); the waking hall's way out. The
// Fungal caverns': the dolines' and shafts' holes, the Great Doline's bowl (dished to its floor, its rim eased out over
// 40 m), the Sea Cave's and the Long Stair's mouths, its waking hall's. CR_UNDER: both networks' ways, for the island's
// underground (no rescue).
const CR_UNDER = [];
// (the cuts themselves come last of the ground's shaping: see "the layers' cuts, last")
probe("layer cuts");
// Rootgrave's pass, the Downs' side (slice 8): the Downs fall from the Spine's crest at 25-28% (their profile from the
// crest), and the pass is the crest's one low point (~230 m; the rest 300-680), so the Graveyard's road, even at its 16%,
// cut 50-100 m into the pass to reach the coombe below. The coombe's floor is raised along the road's line below the pass
// to fall at the road's grade from GR_PASS.cut under the pass's top (the road's own cutting takes the top down to it),
// its sides at GR_PASS.side: a ramp between the spurs, gone where the ground is already above it. (The walls' talus
// raises the pass's notch ~50 m, the spurs' faces settling into it.)
// The way up to it likewise (the talus raised it ~80 m in ~270 m from the plateau, where the road cut 42 m): from
// GR_PASS.foot a notch cut along the road at its grade, its sides GR_PASS.notchSide (40 degrees, under the talus: steeper
// they were walls; they meet the spurs well inside notchReach, no step where it stops), cut only (the cleft keeps its
// hollow). Where the notch meets the top, the ramp down begins.
const GR_PASS = { top: [-185, 2614], foot: [-60, 2900], cut: 15, grade: 0.16, crest: 10, side: 0.4, reach: 260, len: 1300, notchSide: 0.85, notchReach: 400, bench: 15 };
{
	const road = lands.find((l) => l.id === "graveyard").road;
	const along = [0]; for (let q = 1; q < road.length; q++) along.push(along[q - 1] + Math.hypot(road[q][0] - road[q - 1][0], road[q][1] - road[q - 1][1]));
	let q0 = 0; for (let q = 1; q < road.length; q++) if (Math.hypot(road[q][0] - GR_PASS.top[0], road[q][1] - GR_PASS.top[1]) < Math.hypot(road[q0][0] - GR_PASS.top[0], road[q0][1] - GR_PASS.top[1])) q0 = q;
	let raised = 0, most = 0, cut = 0, deepest = 0;
	const hAtR = (p) => H[Math.round((p[1] + HALF) / STEP) * N + Math.round((p[0] + HALF) / STEP)];
	let qf = 0; for (let q = 1; q < q0; q++) if (Math.hypot(road[q][0] - GR_PASS.foot[0], road[q][1] - GR_PASS.foot[1]) < Math.hypot(road[qf][0] - GR_PASS.foot[0], road[qf][1] - GR_PASS.foot[1])) qf = q;
	const FOOT = hAtR(road[qf]), TOP = Math.min(hAtR(road[q0]) - GR_PASS.cut, FOOT + GR_PASS.grade * (along[q0] - along[qf]));
	// the notch up from the plateau
	{
		const R = GR_PASS.notchReach, DROP = new Float32Array(N * N).fill(1e9);
		for (let q = qf + 1; q <= q0 + 2 && q < road.length; q++) {
			const [ax, ay] = road[q - 1], [bx, by] = road[q], L = Math.hypot(bx - ax, by - ay) || 1e-6;
			// (look round 3: the notch runs along the cleft's side, and cut with the same 40-degree walls both ways it left
			// the ground between it and the cleft's floor as a 3-4 m lip over the road, a levee down the cleft. On the
			// cleft's side (the lower ground 25 m out) its first GR_PASS.bench m out from the crest stay within a metre or two
			// of the road, the ground falling away past them as it did.)
			const nx = -(by - ay) / L, ny = (bx - ax) / L, mx = (ax + bx) / 2, my = (ay + by) / 2;
			const hS = (x, y) => H[Math.round((y + HALF) / STEP) * N + Math.round((x + HALF) / STEP)];
			const downLeft = hS(mx + nx * 25, my + ny * 25) < hS(mx - nx * 25, my - ny * 25);
			for (let j = Math.floor((Math.min(ay, by) - R + HALF) / STEP); j <= Math.ceil((Math.max(ay, by) + R + HALF) / STEP); j++) for (let i = Math.floor((Math.min(ax, bx) - R + HALF) / STEP); i <= Math.ceil((Math.max(ax, bx) + R + HALF) / STEP); i++) {
				const x = -HALF + i * STEP, y = -HALF + j * STEP, tt = Math.min(1, Math.max(0, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / (L * L)));
				const d = Math.hypot(x - (ax + tt * (bx - ax)), y - (ay + tt * (by - ay)));
				if (d > R) continue;
				const e = Math.max(0, d - GR_PASS.crest), down = ((x - ax) * nx + (y - ay) * ny > 0) === downLeft;
				const rise = down ? 0.1 * Math.min(e, GR_PASS.bench) + GR_PASS.notchSide * Math.max(0, e - GR_PASS.bench) : GR_PASS.notchSide * e;
				const s = Math.min(along[q0], along[q - 1] + tt * L) - along[qf], level = Math.min(TOP, FOOT + GR_PASS.grade * s) + rise;
				const k = j * N + i; if (level < DROP[k]) DROP[k] = level;
			}
		}
		for (let k = 0; k < N * N; k++) if (DROP[k] < H[k] && S[k] !== 255 && OWN[k] === LAND_INDEX.graveyard) { deepest = Math.max(deepest, H[k] - DROP[k]); H[k] = DROP[k]; cut++; }
	}
	// (and cut where the talus left the coombe's head over it, its sides as the notch's)
	const R = GR_PASS.reach, LIFT = new Float32Array(N * N).fill(-1e9), CAP = new Float32Array(N * N).fill(1e9);
	// (only on the Downs side of the top: behind it lies Rootgrave's cleft, the road's way up)
	const ux = road[q0 + 1][0] - road[q0 - 1][0], uy = road[q0 + 1][1] - road[q0 - 1][1], ahead = (x, y) => (x - road[q0][0]) * ux + (y - road[q0][1]) * uy > 0;
	for (let q = q0 + 1; q < road.length && along[q - 1] - along[q0] < GR_PASS.len; q++) {
		const [ax, ay] = road[q - 1], [bx, by] = road[q], L = Math.hypot(bx - ax, by - ay) || 1e-6;
		const i0 = Math.max(0, Math.floor((Math.min(ax, bx) - R + HALF) / STEP)), i1 = Math.min(N - 1, Math.ceil((Math.max(ax, bx) + R + HALF) / STEP));
		const j0 = Math.max(0, Math.floor((Math.min(ay, by) - R + HALF) / STEP)), j1 = Math.min(N - 1, Math.ceil((Math.max(ay, by) + R + HALF) / STEP));
		for (let j = j0; j <= j1; j++) for (let i = i0; i <= i1; i++) {
			const x = -HALF + i * STEP, y = -HALF + j * STEP, tt = Math.min(1, Math.max(0, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / (L * L)));
			const d = Math.hypot(x - (ax + tt * (bx - ax)), y - (ay + tt * (by - ay)));
			if (d > R || !ahead(x, y)) continue;
			const s = along[q - 1] + tt * L - along[q0], e = Math.max(0, d - GR_PASS.crest), floor = TOP - GR_PASS.grade * s, level = floor - GR_PASS.side * e, cap = floor + GR_PASS.notchSide * e;
			const k = j * N + i; if (level > LIFT[k]) LIFT[k] = level; if (cap < CAP[k]) CAP[k] = cap;
		}
	}
	for (let k = 0; k < N * N; k++) {
		if (S[k] === 255) continue;
		if (LIFT[k] > H[k]) { most = Math.max(most, LIFT[k] - H[k]); H[k] = LIFT[k]; raised++; }
		else if (CAP[k] < H[k] && OWN[k] === LAND_INDEX.graveyard) { deepest = Math.max(deepest, H[k] - CAP[k]); H[k] = CAP[k]; cut++; }
	}
	log(`Rootgrave's pass: the notch up from ${FOOT.toFixed(0)} m to ${TOP.toFixed(0)} m, ${cut} samples cut (deepest ${deepest.toFixed(1)} m); the Downs' side ${raised} samples raised (most ${most.toFixed(1)} m)`);
}
probe("pass");
if (process.env.RG_PRE) { fs.writeFileSync(process.env.RG_PRE, Buffer.from(H.buffer)); log("pre-road ground written to " + process.env.RG_PRE); process.exit(0); }
// (round 10) The swamp's low ground eased: its old ground, sampled through the map where it stretches, came out with a
// fine moire right at the water's level, and its water planes cut by it drew rows of stripes across the swamp from afar.
// Two passes of a 3 x 3 mean over the swamp's ground under 1.2 m over its water (its hummocks' tops, domes and causeways
// stand over that and keep their shape).
{
	const SI = LANDS.findIndex((l) => l.id === "swamp"), top = FS.SWAMP_SEA_Z + 1.2;
	for (let pass = 0; pass < 2; pass++) {
		const src = H.slice();
		for (let j = 1; j < N - 1; j++) for (let i = 1; i < N - 1; i++) {
			const k = j * N + i;
			if (OWN[k] !== SI || src[k] > top) continue;
			let s = 0, n = 0;
			for (let b = -1; b <= 1; b++) for (let a2 = -1; a2 <= 1; a2++) { const q = k + b * N + a2; if (OWN[q] === SI) { s += Math.min(src[q], top); n++; } }
			H[k] = s / n;
		}
	}
}
// (round 10) The swamp's causeways (ridges +1.4 m over the old ground, bone ones +1.8) raised again along their lines on the
// island: where the ground is the swamp's own (squeezed) the old ridges went with it, and a bone causeway's paving lay as a
// yellow line at the water's edge.
{
	const SI = LANDS.findIndex((l) => l.id === "swamp"), SD = JSON.parse(fs.readFileSync(path.join(root, "Data/swamp.json"), "utf8"));
	for (const r of SD.routes || []) {
		if (!/^(causeway|bone|root)$/.test(r.kind)) continue;
		const top = r.kind === "bone" ? 1.8 : 1.4, hw = (r.w || 4) / 2, P = r.pts.map((p) => FS.toRound("swamp", [p[0], p[1]]));
		for (let q = 1; q < P.length; q++) {
			const [ax, ay] = P[q - 1], [bx, by] = P[q], L = Math.hypot(bx - ax, by - ay) || 1;
			for (let j = Math.floor((Math.min(ay, by) - hw - 4 + HALF) / STEP); j <= Math.ceil((Math.max(ay, by) + hw + 4 + HALF) / STEP); j++)
				for (let i = Math.floor((Math.min(ax, bx) - hw - 4 + HALF) / STEP); i <= Math.ceil((Math.max(ax, bx) + hw + 4 + HALF) / STEP); i++) {
					const k = j * N + i;
					if (OWN[k] !== SI) continue;
					const x = -HALF + i * STEP, y = -HALF + j * STEP, u = Math.max(0, Math.min(1, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / (L * L))), d = Math.hypot(x - ax - (bx - ax) * u, y - ay - (by - ay) * u);
					if (d < hw + 4) H[k] = Math.max(H[k], d < hw ? top : lerp(top, H[k], smooth(hw, hw + 4, d)));
				}
		}
	}
}

// ---- 2. rasterised lines: distance and position along every road and the stream ----------------------------------
// For each polyline, the samples within `reach` of it learn their distance and how far along (metres) the line they are.
function raster(points, reach, D, A) {
	let along0 = 0;
	for (let s = 1; s < points.length; s++) {
		const [ax, ay] = points[s - 1], [bx, by] = points[s], L = Math.hypot(bx - ax, by - ay) || 1e-6;
		const i0 = Math.max(0, Math.floor((Math.min(ax, bx) - reach + HALF) / STEP)), i1 = Math.min(N - 1, Math.ceil((Math.max(ax, bx) + reach + HALF) / STEP));
		const j0 = Math.max(0, Math.floor((Math.min(ay, by) - reach + HALF) / STEP)), j1 = Math.min(N - 1, Math.ceil((Math.max(ay, by) + reach + HALF) / STEP));
		for (let j = j0; j <= j1; j++) for (let i = i0; i <= i1; i++) {
			const x = -HALF + i * STEP, y = -HALF + j * STEP;
			const t = Math.min(1, Math.max(0, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / (L * L)));
			const d = Math.hypot(x - (ax + t * (bx - ax)), y - (ay + t * (by - ay)));
			const k = j * N + i;
			if (d < reach && d < D[k]) { D[k] = d; A[k] = along0 + t * L; }
		}
		along0 += L;
	}
	return along0;
}
const lengthOf = (pts) => pts.reduce((t, p, i) => i ? t + Math.hypot(p[0] - pts[i - 1][0], p[1] - pts[i - 1][1]) : 0, 0);
const sampleH = (x, y) => {
	const fi = (x + HALF) / STEP, fj = (y + HALF) / STEP, i = Math.max(0, Math.min(N - 2, Math.floor(fi))), j = Math.max(0, Math.min(N - 2, Math.floor(fj)));
	const u = fi - i, v = fj - j, k = j * N + i;
	return (H[k] * (1 - u) + H[k + 1] * u) * (1 - v) + (H[k + N] * (1 - u) + H[k + N + 1] * u) * v;
};

// The Swamp's falls (slice 5): the old land's five rust-red falls off the Crown, now off the Weeping Wall. Each keeps its
// spot's radius and is found along the arc toward the Tundra: the wall's foot where the ground starts to climb, its top
// where the climb stops; a plunge pool is dug in front of its foot. Written for the content (forest_swamp_content.mjs:
// Saved/RoundIsland/forest_swamp_features.json).
const SWAMP_FALLS = [];
{
	const D = JSON.parse(fs.readFileSync(path.join(root, "Data/swamp.json"), "utf8"));
	for (const f of D.falls) {
		const [x0, y0] = FS.toRound("swamp", [f.x, f.y]), r = Math.hypot(x0, y0), b0 = bearingOf(x0, y0);
		const at = (s) => pt(b0 - s / r / RAD, r);
		let foot = null, top = null, prev = sampleH(x0, y0);
		for (let s = 2; s < 600; s += 2) {
			const p = at(s), h = sampleH(p[0], p[1]);
			if (!foot && h > prev + 0.35 && h > FS.SWAMP_SEA_Z + 1.2) foot = { s: s - 2, p: at(s - 2), h: prev };
			if (foot && s - foot.s > 8 && h - prev < 0.15) { top = { s, p, h }; break; }
			prev = h;
		}
		if (!foot || !top) { SWAMP_FALLS.push(null); continue; }
		// out from the wall: toward the higher bearing
		const o = at(foot.s - 4), dx = o[0] - foot.p[0], dy = o[1] - foot.p[1], dl = Math.hypot(dx, dy);
		const ux = dx / dl, uy = dy / dl, pool = [foot.p[0] + ux * 14, foot.p[1] + uy * 14], PR = 12 + (f.width || 14) * 0.35;
		for (let j = Math.floor((pool[1] - PR * 1.4 + HALF) / STEP); j <= Math.ceil((pool[1] + PR * 1.4 + HALF) / STEP); j++) for (let i = Math.floor((pool[0] - PR * 1.4 + HALF) / STEP); i <= Math.ceil((pool[0] + PR * 1.4 + HALF) / STEP); i++) {
			const x = -HALF + i * STEP, y = -HALF + j * STEP, d = Math.hypot(x - pool[0], y - pool[1]) / (PR * (1 + 0.15 * fbm(x / 9, y / 9, 1311, 2)));
			if (d < 1.35) { const k = j * N + i; H[k] = Math.min(H[k], lerp(-2.8, H[k], smooth(0.55, 1.3, d))); }
		}
		SWAMP_FALLS.push({ id: f.id, foot: [+foot.p[0].toFixed(1), +foot.p[1].toFixed(1)], footZ: +foot.h.toFixed(2), top: +top.h.toFixed(2), topAt: [+top.p[0].toFixed(1), +top.p[1].toFixed(1)], pool: [+pool[0].toFixed(1), +pool[1].toFixed(1), -2.8], yaw: Math.round(Math.atan2(uy, ux) / RAD) });
	}
	log(`the Weeping Wall's falls: ${SWAMP_FALLS.map((w) => (w ? `${(w.top - w.footZ).toFixed(0)} m` : "none")).join(", ")}`);
	// the cliff round each fall bare rock where it is steep (rock walls grow on it: island.json slopeRock rockWallAnywhere)
	let bare = 0;
	for (let j = 1; j < N - 1; j++) for (let i = 1; i < N - 1; i++) {
		const k = j * N + i;
		if (OWN[k] !== LAND_INDEX.swamp) continue;
		const x = -HALF + i * STEP, y = -HALF + j * STEP;
		if (fallBand(x, y) < 0.35) continue;
		const sl = Math.atan(Math.hypot(H[k + 1] - H[k - 1], H[k + N] - H[k - N]) / (2 * STEP)) / RAD;
		if (sl > 34) { S[k] = SURF.wall_rock; bare++; }
	}
	log(`the Weeping Wall's rock round its falls: ${bare} samples`);
}

// Every road: each land's own road from its middle camp to its crossroads, and the four main roads to the gates.
const roads = [
	...lands.map((l) => ({ id: l.id, pts: l.road, half: ROAD_W, main: false, trunk: trunks.findIndex((t) => t.lands.includes(l.id)) })),
	...trunks.map((t, i) => ({ id: "main_" + t.lands.join("_"), pts: t.points, half: TRUNK_W, main: true, trunk: i })),
];
// Passes: within 380 m of a road the high ground is lowered (the road finds a way between the peaks).
{
	const D = new Float32Array(N * N).fill(1e9), A = new Float32Array(N * N);
	// (not by the Storm peaks' and the Desert's own roads: they keep to their land's valleys, the Stormgut slot, the Pan;
	// lowered, the Eyrie's needle and Thundergorge's walls came down round the Nine Spans)
	// (nor the Graveyard's and the Wasteland's: lowered, the Spine's face and the Rift Fields came down round them)
	for (const rd of roads) if (!["storm_peaks", "desert", "graveyard", "wasteland", "ocean"].includes(rd.id)) raster(rd.pts, 380, D, A);
	for (let k = 0; k < N * N; k++) if (D[k] < 380) { const v = 1 - smooth(30, 380, D[k]); H[k] = lerp(H[k], Math.min(H[k], 30 + 0.35 * H[k]), v); }
	log("passes done");
}

// ---- 3. the lake in the meadow and its stream to the sea ----------------------------------------------------------
const lakeBox = lakeOutline.reduce((b, [x, y]) => [Math.min(b[0], x), Math.min(b[1], y), Math.max(b[2], x), Math.max(b[3], y)], [1e9, 1e9, -1e9, -1e9]);
const lakeEdgeDist = (x, y) => {
	let best = 1e9;
	for (let s = 0; s < lakeOutline.length; s++) {
		const [ax, ay] = lakeOutline[s], [bx, by] = lakeOutline[(s + 1) % lakeOutline.length], L2 = (bx - ax) ** 2 + (by - ay) ** 2 || 1e-6;
		const t = Math.min(1, Math.max(0, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / L2));
		best = Math.min(best, Math.hypot(x - ax - t * (bx - ax), y - ay - t * (by - ay)));
	}
	return best;
};
{
	const P = 160;
	for (let j = Math.floor((lakeBox[1] - P + HALF) / STEP); j <= Math.ceil((lakeBox[3] + P + HALF) / STEP); j++) for (let i = Math.floor((lakeBox[0] - P + HALF) / STEP); i <= Math.ceil((lakeBox[2] + P + HALF) / STEP); i++) {
		const x = -HALF + i * STEP, y = -HALF + j * STEP, k = j * N + i, d = lakeEdgeDist(x, y);
		// One profile through the water's level at the outline (it stepped from +0.3 m to -0.6 m between two samples, so
		// the water's edge followed the 4 m grid): shelving gently in, a soft bank out.
		if (inPoly([x, y], lakeOutline)) { H[k] = LAKE_LEVEL - Math.min(6, 0.07 * d + 0.0012 * d * d); S[k] = SURF.lake_bed; }
		else if (d < P) {
			H[k] = Math.max(H[k], LAKE_LEVEL + 0.5 + d * 0.012);   // the meadow never dips under the lake beside it
			if (d < 9) H[k] = lerp(LAKE_LEVEL + 0.07 * d, H[k], smooth(0, 9, d));
			if (d < 5) S[k] = SURF.bank;
		}
	}
}
const streamLen = lengthOf(stream);
{
	const D = new Float32Array(N * N).fill(1e9), A = new Float32Array(N * N);
	raster(stream, 560, D, A);
	for (let k = 0; k < N * N; k++) {
		if (D[k] >= 560) continue;
		const s = A[k] / streamLen, bed = LAKE_LEVEL - 0.6 - (LAKE_LEVEL - 0.6 + 1.2) * Math.pow(s, 0.85), d = D[k];
		// (slice 10) Down the Ocean's Vale and through Saltgate's gap in the Spine the stream has a valley of its own: its
		// banks 7 degrees at first, steepening until they meet the ground (they reach 480 m over its bed by 560 m out, over
		// any of the ridge, so the valley never ends in a step); elsewhere the banks as they were.
		const ocean = OWN[k] === LAND_INDEX.ocean;
		if (!ocean && d >= 240) continue;
		const cut = d < 3.5 ? bed : d < 12 ? bed + 0.5 + (d - 3.5) * 0.3 : ocean ? bed + 3 + 0.12 * (d - 12) + 0.0016 * (d - 12) * (d - 12) : bed + 3 + (d - 12) * 0.17;
		// (round 9: a bank band to 9 m read as two bright stripes stepped along the stream; now the bed, its muddy edge one
		// sample wide, and the meadow's own grass down the banks)
		if (cut < H[k]) { H[k] = cut; if (d < 3.5) S[k] = SURF.bed; else if (d < 5.5) S[k] = SURF.bank; }
	}
	log("lake and stream done");
}
// The lava river (fire_frost.mjs LAVA_RIVER): its surface level down along it (from the tube mouth at its inner end to
// the sea, never rising), a channel under it with low levees of crust, its banks cut back.
const lavaLine = (() => {
	const pts = FF.LAVA_RIVER, out = [];
	let lv = 1e9;
	for (let i = 0; i < pts.length; i++) {
		const g = sampleH(...pts[i]), along = i ? Math.hypot(pts[i][0] - pts[i - 1][0], pts[i][1] - pts[i - 1][1]) : 0;
		lv = Math.min(lv - 0.015 * along, g - 1.2);
		// (down to just over the sea at its mouth: held at 0.6 m it stood over the beach on raised banks)
		const inland = coastAt(bearingOf(...pts[i])) - Math.hypot(...pts[i]);
		out.push([pts[i][0], pts[i][1], Math.max(lerp(SEA_LEVEL + 0.25, 0.6, smooth(0, 120, inland)), lv)]);
	}
	return out;
})();
{
	const D = new Float32Array(N * N).fill(1e9), A = new Float32Array(N * N), half = FF.LAVA_WIDTH / 2;
	const len = raster(FF.LAVA_RIVER, 90, D, A);
	const cum = [0]; for (let i = 1; i < lavaLine.length; i++) cum.push(cum[i - 1] + Math.hypot(lavaLine[i][0] - lavaLine[i - 1][0], lavaLine[i][1] - lavaLine[i - 1][1]));
	const levelAt = (a) => { let i = 1; while (i < cum.length - 1 && cum[i] < a) i++; const t = Math.min(1, Math.max(0, (a - cum[i - 1]) / (cum[i] - cum[i - 1] || 1))); return lerp(lavaLine[i - 1][2], lavaLine[i][2], t); };
	for (let k = 0; k < N * N; k++) {
		if (D[k] >= 90) continue;
		const d = D[k], lv = levelAt(A[k]);
		const want = d < half ? lv - 0.8 : d < half + 6 ? lv + 0.5 + (d - half) * 0.12 : lv + 1.2 + (d - half - 6) * 0.32;
		const xk = -HALF + (k % N) * STEP, yk = -HALF + Math.floor(k / N) * STEP;
		const inland = coastAt(bearingOf(xk, yk)) - Math.hypot(xk, yk);
		const seaward = inland < 4;
		if (seaward) { H[k] = Math.min(H[k], want); continue; }
		// The banks are built up to the channel only away from the shore: over the last 40 m they fade into the beach
		// (they stopped dead 4 m short of it, a raised shelf with walls standing over the sand).
		if (d < half + 6 || want < H[k]) H[k] = d < half + 6 ? lerp(Math.min(H[k], want), want, smooth(4, 44, inland)) : Math.min(H[k], want);
		if (d < half) S[k] = SURF.lava; else if (d < half + 7) S[k] = SURF.lava_crust;
	}
	log(`lava river: ${Math.round(len)} m, ${lavaLine[0][2].toFixed(1)} m at its mouth down to ${lavaLine[lavaLine.length - 1][2].toFixed(1)} m`);
}
// The two lands' ground by sub-zone (where nothing more particular lies yet: beds, sand and the lava keep theirs).
// The Cinder Terraces green over as they step down to the meadow.
const grassy = (x, y) => { const deg = bearingOf(x, y), cc = Math.min(1, Math.max(0, 1 - (Math.hypot(x, y) - meadowAt(deg)) / (coastAt(deg) - meadowAt(deg)))); return fbm(x / 140, y / 140, 85, 3) > 0.1 + 0.4 * (1 - smooth(0.7, 1, cc)); };
const KIPUKA = FF.toRound("volcanic", [-1285, 610]), ACID = FF.toRound("volcanic", [-704, -1166]);
// The swamp's places whose ground is their look (in the old land's metres): the Bloodmoss Dome's sphagnum, the Salt
// Lick's crust, the Frozen Bog's ice, the Hexcrow Rookery's droppings (as flat discs and plates on the ground they read
// as plastic, paper and paving: WRSwampScenery draws them only off the round island).
const SWAMP_PATCHES = (() => {
	const sites = JSON.parse(fs.readFileSync(path.join(root, "Data/swamp.json"), "utf8")).sites;
	const at = (k) => { const s = sites.find((q) => q.kind === k); return s ? [s.x, s.y] : null; };
	return [["bloodmoss_dome", "bloodmoss", 100, 1601, 0.55], ["salt_lick", "salt_crust", 16, 1602, 0.35], ["frozen_bog", "bog_ice", 15, 1603, 0.25], ["rookery", "guano", 33, 1604, 0.65]]
		.map(([k, surf, r, seed, thin]) => ({ at: at(k), surf, r, seed, thin })).filter((p) => p.at);
})();
// The land the zone letters give a point (section 6: their border wanders 170 m of noise more than the ground's).
const zoneLand = (x, y) => {
	const r = Math.hypot(x, y), wd = norm(bearingOf(x, y) + warpDeg(x, y, r) + 170 * fbm(x / 420, y / 420, 31, 3) / Math.max(r, 1000) / RAD - FIRST_DEG);
	let a = 0; while (a < 8 && wd >= cum[a + 1]) a++;
	return a;
};
// The Wasteland's rifts and its Glass Sea at their round island spots (the rift's ring and the Great Rift moved whole).
const W_RIFTS = GWM.OLD_WASTE.rifts.list.map((r) => ({ at: GWM.toRound("wasteland", r.at), large: r.size === "large" }));
const W_GLASS_SEA = (() => { const f = (GWM.OLD_WASTE.features || []).find((q) => q.id === "glass_sea"); return f ? { at: GWM.toRound("wasteland", f.at), r: f.r } : null; })();
// The Storm peaks' sites by id (old metres), for the ground they paint; the Desert's Glass Canyon (old metres).
const GLASS_CANYON = (SD.OLD_DESERT.landmarks || []).find((l) => l.id === "glass_canyon" || l.kind === "glass_canyon");
const STORM_SITES = Object.fromEntries((SD.OLD_STORM.sites || []).map((s) => [s.id, [s.x, s.y]]));
const VOLC_AT = (() => { const r = coastAt(VOLCANO.bearing) - VOLCANO.inFromCoast; return pt(VOLCANO.bearing, r); })();
for (let j = 0; j < N; j++) for (let i = 0; i < N; i++) {
	const k = j * N + i, own = OWN[k];
	if (own === LAND_INDEX.forest || own === LAND_INDEX.swamp) {
		const x = -HALF + i * STEP, y = -HALF + j * STEP;
		if (H[k] < -0.5 || Math.hypot(x, y) < meadowAt(bearingOf(x, y))) continue;
		const cur = S[k];
		if (cur !== 0 && cur !== SURF.bed && cur !== SURF.bank) continue;
		if (own === LAND_INDEX.forest) {
			const o = FS.fromRound("forest", [x, y]);
			if (o.beyond > 0) continue;
			const c = FS.forestOldSurface(o.at);
			S[k] = c === 1 ? SURF.bed : c === 2 ? SURF.bank : c === 3 ? SURF.sand : c === 4 ? SURF.dune : c === 5 ? SURF.marsh : c === 6 ? SURF.shore_rock : c === 7 || c === 8 ? SURF.trail : cur;
		} else {
			const o = FS.fromRound("swamp", [x, y]);
			if (o.beyond > 0) continue;
			const w = FS.swampOldWaterKind(o.at);
			S[k] = w === "q" ? SURF.quag : w !== "." && H[k] < FS.SWAMP_SEA_Z + 0.1 ? SURF.mud : cur;
			// its places' own ground (SWAMP_PATCHES): in patches, thinning out to the edge
			if (S[k] === cur) for (const p of SWAMP_PATCHES) {
				const dd = Math.hypot(o.at[0] - p.at[0], o.at[1] - p.at[1]) / p.r;
				if (dd < 1 && fbm(o.at[0] / (p.r / 11), o.at[1] / (p.r / 11), p.seed, 3) > -0.15 + p.thin * dd * dd) { S[k] = SURF[p.surf]; break; }
			}
		}
		continue;
	}
	if (own === LAND_INDEX.ocean) {
		const x = -HALF + i * STEP, y = -HALF + j * STEP;
		if (Math.hypot(x, y) < meadowAt(bearingOf(x, y))) continue;
		const cur = S[k];
		if (cur === SURF.bed || cur === SURF.bank || cur === SURF.main_road || cur === SURF.verge) continue;
		const o = OCM.fromRound([x, y]), sl = Math.hypot(H[k + 1] - H[k - 1], H[k + N] - H[k - N]) / (2 * STEP);
		// (its old surfaces looked up a little off the point, so their lines wander: the old land's were straight lines of x
		// and y (the shelf, the strand and the terraces met in a right-angled corner, a hard L on the ground))
		const wx = o.at[0] + 24 * fbm(x / 140, y / 140, 1621, 3) + 8 * fbm(x / 30, y / 30, 1623, 2), wy = o.at[1] + 24 * fbm(x / 140, y / 140, 1622, 3) + 8 * fbm(x / 30, y / 30, 1624, 2);
		const os = OCM.oceanOldSurface(wx, wy);
		// (the round island's road over the old sand, the Strand: a pale track, soft-edged, as the old coast road; in the
		// island's dark road class its 4 m cells drew a jagged dark band across the white sand)
		if (cur === SURF.road) { if (o.beyond <= 0 && (os === 1 || os === 2 || os === 20 || os === 17)) S[k] = SURF.o_road; continue; }
		// O6 the Saltgate Vale: grass, granite where it steepens (the Spine's inner face)
		if (o.beyond > 0) { S[k] = sl > 0.62 + 0.1 * fbm(x / 22, y / 22, 1611, 2) ? SURF.o_granite : cur; continue; }
		S[k] = os > 0 && os < OCEAN_SURF.length ? OCEAN_SURF[os] || cur : cur;
		continue;
	}
	if (own === LAND_INDEX.desert || own === LAND_INDEX.storm_peaks) {
		const x = -HALF + i * STEP, y = -HALF + j * STEP;
		if (H[k] < -0.5 || Math.hypot(x, y) < meadowAt(bearingOf(x, y))) continue;
		const cur = S[k];
		if (cur !== 0 && cur !== SURF.bed && cur !== SURF.bank) continue;
		if (own === LAND_INDEX.desert) {
			const o = SD.fromRound("desert", [x, y]);
			if (o.beyond > 0) {
				// D6 the Reg: gravel in patches, desert pavement on the swells
				const n = fbm(x / 70, y / 70, 1431, 3);
				S[k] = n > 0.22 ? SURF.d_pavement : n > -0.05 ? SURF.d_gravel : cur;
				continue;
			}
			S[k] = DESERT_SURF[SD.desertOldSurface(o.at)] || cur;
			// (the Erg's new dunes: their slipfaces, soft sand over their crests)
			if (ergK(o.at) > 0.5 && (S[k] === SURF.d_slipface || S[k] === SURF.d_softsand || S[k] === cur)) { const e = ergDunes(x, y); S[k] = e.lee ? SURF.d_slipface : e.h > 4 ? SURF.d_softsand : cur; }
			// (look round 7: its walls lined with sheets of glass laid on them read as planks in a row) the Glass Canyon's walls
			// fused to glass, the ground's own: its steep ground within 50 m of its line, as desert.mjs cut it (old metres:
			// 220 m in from its mouth, 180 m out), in patches
			if (GLASS_CANYON) {
				const dx = o.at[0] - GLASS_CANYON.x, dy = o.at[1] - GLASS_CANYON.y;
				if (-dx > -180 && -dx < 220 && Math.abs(dy + 0.15 * dx) < 50) {
					const sl = Math.hypot((H[k + 1] - H[k - 1]) / (2 * STEP), (H[k + N] - H[k - N]) / (2 * STEP));
					if (sl > 0.5 && fbm(o.at[0] / 14, o.at[1] / 14, 1433, 2) > -0.35) S[k] = SURF.p_glass;
					// (its floor wet sand and old glass mirrored the sky, a white sheet) the floor fused glass too, dulled
					else if (Math.abs(dy + 0.15 * dx) < 16 && -dx > -150 && -dx < 200) S[k] = SURF.d_glass;
				}
			}
			// (the White Pan's hardpan crust in big polygons, its cracks darker: a white sheet a kilometre across from the air)
			if (S[k] === SURF.d_hardpan && polyEdge(x, y, 17, 451) < 0.28 + 0.1 * fbm(x / 40, y / 40, 1432, 2)) S[k] = SURF.d_crack;
			continue;
		}
		const o = SD.fromRound("storm_peaks", [x, y]);
		const gx = (H[k + 1] - H[k - 1]) / (2 * STEP), gy = (H[k + N] - H[k - N]) / (2 * STEP), sl = Math.hypot(gx, gy);
		const n = fbm(x / 90, y / 90, 1421, 3), n2 = fbm(x / 35, y / 35, 1422, 2);
		if (o.beyond > 0) { S[k] = n > 0.18 ? SURF.p_scree : cur; continue; }
		const raw = SD.stormOldRaw(o.at), at = o.at;
		// (the old landscape's bands, M_StormAuto: grass low, slate scree from 180-320 m, granite with ochre lichen from
		// 560-680 m, snow in the flat hollows over 1,200 m)
		let s = cur;
		// (not on the summit's arena floor, Kharvox's nest: a white bowl; nor the rust pools' ledge: iron-red mud on snow
		// drew pink)
		const rp = STORM_SITES.rust_pools;
		if (raw > 1250 + 40 * n && sl < 0.45 && Math.hypot(at[0] + 200, at[1] + 3300) > 80 && !(rp && Math.hypot(at[0] - rp[0], at[1] - rp[1]) < 45)) s = SURF.p_snow;
		else if (raw > 600 + 60 * n) s = n2 > 0.28 ? SURF.p_lichen : SURF.p_granite;
		else if (raw > 240 + 70 * n) s = n2 > 0.35 && sl < 0.5 ? cur : SURF.p_scree;
		else if (raw > 120 && sl > 0.55) s = SURF.p_scree;
		// the Glass Scar's fulgurite: a groove of fused glass down its slab (old x -1,000, y -3,050 .. -2,650)
		if (Math.abs(at[0] + 1000 + 8 * fbm(at[1] / 40, 1.3, 1423, 2)) < 9 + 4 * n2 && at[1] > -3060 && at[1] < -2640) s = SURF.p_glass;
		// the rye terraces' strips (look round 7: the Copperfall's verdigris here, on its slot's few gentle samples, drew as
		// thin green lines down it: the fall's wet stain and pools are its scenery's, WRStormWorld, on the ground)
		const rye = STORM_SITES.rye_terraces;
		if (rye && Math.hypot(at[0] - rye[0], at[1] - rye[1]) < 75 && sl < 0.3 && Math.sin((at[1] - rye[1]) / 3.2) > -0.4) s = SURF.p_rye;
		S[k] = s;
		continue;
	}
	if (own === LAND_INDEX.graveyard || own === LAND_INDEX.wasteland) {
		const x = -HALF + i * STEP, y = -HALF + j * STEP;
		if (H[k] < -0.5 || Math.hypot(x, y) < meadowAt(bearingOf(x, y))) continue;
		const cur = S[k];
		// (the beach's sand stops where the shore steepens: up the Graveyard's chalk cliffs and the Strand's banks it drew
		// its ripples as stripes; there the cliff's own rock)
		if (cur === SURF.sand && Math.hypot(H[k + 1] - H[k - 1], H[k + N] - H[k - N]) / (2 * STEP) > 0.6) { S[k] = own === LAND_INDEX.graveyard ? SURF.g_cliff : SURF.lichen_rock; continue; }
		if (cur !== 0 && cur !== SURF.bed && cur !== SURF.bank) continue;
		if (own === LAND_INDEX.graveyard) {
			const o = GWM.fromRound("graveyard", [x, y]);
			// G5 the Downs: grass, the chalk showing grey through it on the swells
			if (o.beyond > 0) { S[k] = fbm(x / 90, y / 90, 1531, 3) > 0.38 ? SURF.g_grey : cur; continue; }
			// (a graveyard's own soil goes with it; and the coombes' chalk cliffs only where it's still steep: on the filled
			// dales they were white patches on a lawn)
			const pl = GD.inPlot(GRAVE_PLOTS, [x, y], 6), os = GRAVE_SURF[GWM.graveOldSurface(pl ? pl : o.at)];
			const steep = Math.hypot(H[k + 1] - H[k - 1], H[k + N] - H[k - N]) / (2 * STEP);
			S[k] = os === SURF.g_cliff && steep < 0.62 ? (steep > 0.42 ? SURF.g_grey : cur) : os || cur;
			continue;
		}
		const o = GWM.fromRound("wasteland", [x, y]);
		const n = fbm(x / 70, y / 70, 1546, 3), n2 = fbm(x / 22, y / 22, 1547, 2), sl = Math.hypot(H[k + 1] - H[k - 1], H[k + N] - H[k - N]) / (2 * STEP);
		// W6 the Spine's foot: grey grass in swathes, lichened rock where it steepens
		if (o.beyond > 0) { S[k] = sl > 0.55 + 0.1 * n2 ? SURF.lichen_rock : fbm(x / 80, y / 80, 1541, 3) > 0.3 ? SURF.g_grey : cur; continue; }
		const at = o.at;
		// (WRLand Ground: glass rings round the rifts and the Glass Sea, the burned stand dark; round about their mapped
		// middles, as the game draws them: painted through the map they came out stretched and off their rings)
		let s = cur;
		for (const R of W_RIFTS) {
			const ring = R.large ? 9 : 5, d = Math.hypot(x - R.at[0], y - R.at[1]);
			if (d < ring + 6 && 1 - smooth(ring - 1.5, ring + 6, d + 1.5 * fbm(x / 3, y / 3, 1542, 2)) > 0.5) s = SURF.w_glass;
		}
		if (W_GLASS_SEA && Math.hypot(x - W_GLASS_SEA.at[0], y - W_GLASS_SEA.at[1]) < W_GLASS_SEA.r + 4 * fbm(x / 6, y / 6, 1543, 2)) s = SURF.w_glass;
		for (const p of GWM.OLD_WASTE.pois) if (p.kind === "burned_stand" && Math.hypot(at[0] - p.at[0], at[1] - p.at[1]) < (p.r || 100) - 15 + 10 * fbm(at[0] / 9, at[1] / 9, 1544, 2)) s = SURF.w_burnt;
		// the Grey Strand: black glass sand at the water
		const zw = GWM.subZoneAt("wasteland", [x, y]);
		if (s === cur && coastAt(bearingOf(x, y)) - Math.hypot(x, y) < 70 + 20 * fbm(x / 40, y / 40, 1545, 2) && zw === "W2") s = SURF.w_blacksand;
		// (look round 1: one tan from shore to rift. Each sub-zone's own ground in patches: the Withered Forest's charred
		// litter, the Quire's cracked pale flats, the Rift Fields' ash darkening toward the rifts, the Grey Strand's
		// shingle, lichened rock wherever it steepens)
		if (s === cur) {
			let rift = 1e9;
			if (zw === "W4") for (const R of W_RIFTS) rift = Math.min(rift, Math.hypot(x - R.at[0], y - R.at[1]));
			if (sl > 0.6 + 0.1 * n2) s = SURF.lichen_rock;
			else if (zw === "W1") s = n > 0.22 ? SURF.charcoal : n < -0.28 ? SURF.g_litter : n2 > 0.42 ? SURF.g_grey : cur;
			// (W3's cracked flats were the Desert's d_crack: its sand-pale tan read as beach sand in blotches on the Quire)
			else if (zw === "W3") s = n > 0.26 ? SURF.w_crack : n < -0.3 ? SURF.ash_pale : cur;
			else if (zw === "W4") s = rift < 45 + 15 * n2 ? SURF.ash : n > 0.18 ? SURF.ash_pale : n2 > 0.45 ? SURF.charcoal : cur;
			// (look round 3: the shore's hard-edged shingle stood on the Grey Strand's pale ground as dark blots with stepped
			// 4 m edges, read as shadows by the Black Beacon: its own soft shingle, sandier, blends out)
			else if (zw === "W2") s = n > 0.28 ? SURF.w_shingle : cur;
			// (the Gauntlet Road's flats were one pale tan for hundreds of metres: grey crust and char in drifts across them)
			else if (zw === "W5") s = n2 > 0.35 ? SURF.ash_pale : n > 0.3 ? SURF.w_crack : n < -0.38 ? SURF.charcoal : cur;
		}
		S[k] = s;
		continue;
	}
	if (own !== LAND_INDEX.volcanic && own !== LAND_INDEX.tundra) continue;
	const x = -HALF + i * STEP, y = -HALF + j * STEP;
	if (H[k] < 0) continue;
	// (round 8: not the meadow, though the lands' wedges reach into it: its lawns by the lake and round the walls were
	// painted thaw moss and cinder, so no grass grew there and their colour striped)
	if (Math.hypot(x, y) < meadowAt(bearingOf(x, y))) continue;
	const cur = S[k];
	if (cur === SURF.sand) { S[k] = own === LAND_INDEX.volcanic ? SURF.black_sand : SURF.shingle; continue; }
	if (cur === SURF.shore_rock) continue;
	if (cur !== 0 && cur !== SURF.bed && cur !== SURF.bank) continue;
	if (own === LAND_INDEX.volcanic) {
		// (Storm look round 6: the zone letters' border wanders, 170 m of noise, where the ground's lands don't: past it,
		// in the Storm peaks' zones, the Volcanic's Solfatara painted its steam ground and sulfur as a pale field with
		// yellow rings on the Storm's slopes. There the Storm's scree.)
		if (zoneLand(x, y) === LAND_INDEX.storm_peaks) { S[k] = SURF.p_scree; continue; }
		const z = FF.subZoneAt("volcanic", [x, y]);
		if (Math.hypot(x - KIPUKA[0], y - KIPUKA[1]) < 150 + 25 * fbm(x / 60, y / 60, 81, 2)) { S[k] = SURF.kipuka; continue; }
		if (Math.hypot(x - ACID[0], y - ACID[1]) < 26) { S[k] = SURF.acid; H[k] -= 1.2; continue; }
		const n = fbm(x / 90, y / 90, 83, 3), dv = Math.hypot(x - VOLC_AT[0], y - VOLC_AT[1]);
		S[k] = z === "V1" ? (fbm(x / 70, y / 70, 97, 2) > 0.55 ? SURF.pumice : SURF.ash) : z === "V2" ? (n > 0.12 ? SURF.aa : SURF.pahoehoe)
			: z === "V3" ? (fbm(x / 50, y / 50, 98, 2) > 0.55 ? SURF.copper : SURF.obsidian)
			: z === "V4" ? (fbm(x / 60, y / 60, 1240 + 27, 2) < -0.6 ? SURF.acid
				// (round 14: at 0.2 a quarter of the Solfatara was flat yellow, a desert from any height; on a finer noise of
				// its own, polka dots. Now a broken crust on the fumarole mounds' tops, the mounds' own field, round_island
				// V4, the clay showing through it)
				: ((mf) => mf > 0.26 && fbm(x / 7, y / 7, 98, 2) > 0.15 - (mf - 0.26) * 2.2)(fbm(x / 46, y / 46, 1240 + 24, 2)) ? SURF.sulfur
				: Math.abs(fbm(x / 160, y / 38, 94, 2)) < 0.035 ? SURF.oxide : SURF.steam_ground)
			: z === "V5" ? (dv < VOLCANO.crater + 40 ? SURF.scoria : SURF.basalt)
			: z === "V7" ? (Math.abs(fbm((x * 0.8 + y * 0.6) / 30, (y * 0.8 - x * 0.6) / 110, 99, 2)) < 0.025 ? SURF.charcoal : SURF.ash_pale)
			: grassy(x, y) ? SURF.cinder_grass : SURF.cinder;
		for (const hn of HORNITOS) if (Math.hypot(x - hn.at[0], y - hn.at[1]) < hn.r * 0.95) { S[k] = SURF.scoria; break; }
		// (round 14: a near circle of red, a disc of paint round each cone from the air; now ragged, in tongues down its
		// gullies and breaking up at its foot)
		for (const cn of CONES) { const d = Math.hypot(x - cn.at[0], y - cn.at[1]) / cn.r; if (d < 0.62 + 0.3 * fbm(x / 26, y / 26, 95, 3) + 0.18 * Math.max(0, fbm(Math.atan2(y - cn.at[1], x - cn.at[0]) * 3, d * 2, 96, 2)) && (d < 0.55 || fbm(x / 9, y / 9, 97, 2) > -0.2)) { S[k] = SURF.scoria; break; } }
		// Where the old ground gives way to the terraces, its dark rock breaks up in patches over ~400 m.
		if (z === "V7") { const b = FF.beyondAt("volcanic", [x, y]); if (fbm(x / 70, y / 70, 89, 2) > -0.35 + 0.95 * smooth(60, 260, b)) S[k] = n > 0.1 ? SURF.aa : SURF.basalt; }
	} else {
		const z = FF.subZoneAt("tundra", [x, y]), n = fbm(x / 110, y / 110, 87, 3);
		const dlk = lakeD(x, y);
		if (dlk < 210 && (lakeRidge(x, y) > 0.35 || (dlk > 175 && fbm(x / 40, y / 40, 96, 2) > 0.1))) { S[k] = SURF.snow; continue; }   // pressure ridges, and drifts along the shore   // pressure ridges and drifts on the ice
		// (round 12: a flat grey sheet) snow blown across the great lake's ice in long drifts along the wind, as on T3's lakes
		if (dlk < 210) { S[k] = fbm((x * 0.94 + y * 0.34) / 26, (y * 0.94 - x * 0.34) / 150, 1068 + 61, 3) > 0.22 ? SURF.snow : SURF.lake_ice; continue; }
		S[k] = z === "T1" ? (fbm(x / 45, y / 45, 1068 + 1, 2) > 0.45 ? SURF.lichen_rock : SURF.snow) : z === "T2" ? SURF.snow_forest
			// (round 12: the frozen lakes were flat grey sheets) dark clear ice, the snow on it blown into long drifts along
			// the wind (an elongated noise, turned 20 degrees) and heaped along pressure ridges (thin noise contours)
			: z === "T3" ? (t3Lake(x, y) > 0.5 ? (fbm((x * 0.94 + y * 0.34) / 26, (y * 0.94 - x * 0.34) / 150, 1068 + 61, 3) > 0.22 || Math.abs(fbm(x / 210, y / 210, 1068 + 62, 2)) < 0.03 ? SURF.snow : SURF.lake_ice) : SURF.snow)
			: z === "T4" ? SURF.glacier
			: z === "T5" ? (() => {   // the cirque floor one sheet of blue ice (Skaldrith's arena), the ice cap glacier
				const db = Math.hypot(x - BOWL[0], y - BOWL[1]);
				// (No polished streaks down the walls: drawn 4 m at a time a thin streak read as a jagged dark band, and blended
				// soft, round 11, as big dark smudges.)
				return db < 205 + 15 * fbm(x / 40, y / 40, 1068 + 50, 2) ? SURF.ice : SURF.glacier;
			})()
			: z === "T7" ? (Math.max(0, 1 - Math.abs(fbm(x / 520, y / 300, 1068 + 43, 3)) * 22) > 0.4 ? SURF.shingle
				// old snow lies in its hollows (round 14: white to its edge it lay on the grass like paint; its rim now thins
				// and dirties over a few metres)
				: ((t) => n > t ? SURF.steppe : n > t - 0.14 ? SURF.old_snow : SURF.snow)(-0.25 + 0.9 * (1 - smooth(60, 200, FF.beyondAt("tundra", [x, y])))))
			: ((t) => n > t ? SURF.thaw_moss : n > t - 0.14 ? SURF.old_snow : SURF.snow)(-0.15 - 0.75 * (1 - smooth(90, 340, Math.hypot(x, y) - meadowAt(bearingOf(x, y)))));
		if (z === "T6" && thawPond(x, y) > 0.5) S[k] = SURF.lake_ice;
		else if (z === "T6" && thawChan(x, y) > 0.35) S[k] = SURF.shingle;
		// (round 14: narrower troughs, in fewer patches: 0.6 and 0.05 drew one network over half the Snow Flats)
		// (and never across the bare rock: white chevrons on it)
		else if ((z === "T1" || z === "T6") && S[k] !== SURF.lichen_rock && polyEdge(x, y, 26, 401) < 0.4 && fbm(x / 240, y / 240, 1068 + 33, 2) > 0.2 && Math.hypot(x, y) - meadowAt(bearingOf(x, y)) > 140) S[k] = S[k] === SURF.thaw_moss ? SURF.moss_crack : SURF.snow_crack;
		if (z === "T4" && clearOf(x, y, 0) && (H[k] < sampleH(x + 8, y) - 2 || H[k] < sampleH(x - 8, y) - 2) && (H[k] < sampleH(x, y + 8) - 1 || H[k] < sampleH(x, y - 8) - 1)) S[k] = SURF.crevasse;
		// (round 14) Along the meadow's edge a ragged band (15-55 m) is left to the zone's own ground, so the zones' 40 m
		// blend carries the meadow's green into the Thaw and the Steppe: the moss and the steppe grass began right at
		// the meadow's line, blended over 7 m, a hard line across the land from any height.
		if ((z === "T6" || z === "T7") && S[k] !== SURF.lake_ice && S[k] !== SURF.shingle) {
			const dm = Math.hypot(x, y) - meadowAt(bearingOf(x, y));
			if (dm < 35 + 40 * fbm(x / 18, y / 18, 1068 + 81, 2)) S[k] = 0;
		}
	}
}
// (slices 4-5 look pass) The forest's roads come over from the old land's surface grid three or more samples wide (12 m
// and up for a 6 m road, then blended out): each band loses its edge sample on a side where it runs on two more samples
// inward, so a road is one or two samples (4-8 m) and a village green keeps all but its rim; a two-sample band stays.
{
	const T = SURF.trail, drop = [];
	for (let j = 3; j < N - 3; j++) for (let i = 3; i < N - 3; i++) {
		const k = j * N + i;
		if (S[k] !== T) continue;
		for (const d of [1, -1, N, -N]) if (S[k - d] !== T && S[k + d] === T && S[k + 2 * d] === T) { drop.push(k); break; }
	}
	for (const k of drop) S[k] = 0;
	log(`forest roads trimmed: ${drop.length} edge samples`);
}
// The landforms content may stand on (vents on the cones, a den in a pingo, the tube mouth at the lava head).
fs.mkdirSync(path.join(root, "Saved/RoundIsland"), { recursive: true });
fs.writeFileSync(path.join(root, "Saved/RoundIsland/fire_frost_features.json"), JSON.stringify({ cones: CONES.map((c) => ({ at: c.at.map(Math.round), r: Math.round(c.r), h: Math.round(c.h) })), maars: MAARS.map((m) => ({ at: m.at.map(Math.round), r: Math.round(m.r), depth: Math.round(m.depth) })), pingos: PINGOS.map((p) => ({ at: p.at.map(Math.round), r: Math.round(p.r), h: Math.round(p.h), fallen: !!p.cr })), lavaHead: LAVA_HEAD.map(Math.round), bowl: BOWL.map(Math.round), greatLake: GREAT_LAKE.map(Math.round), volcano: volcano.map(Math.round) }, null, 1));
log(`fire and frost ground done: ${CONES.length} cinder cones (${CONES.map((c) => Math.round(c.h) + " m").join(", ")}), ${MAARS.length} maars, ${PINGOS.length} pingos (${PINGOS.map((p) => Math.round(p.h) + " m").join(", ")})`);

// ---- 4. flat ground where things will stand: the city's top, the forts, the crossroads, the camps -----------------
// Flat ground of radius at level, its cut and fill sloping back at no more than CUT_SLOPE (never a wall), eased.
const CUT_SLOPE = 0.4;
function pad([px, py], radius, blend, level) {
	const L = level ?? sampleH(px, py), reach = radius + Math.max(blend, 160);
	for (let j = Math.floor((py - reach + HALF) / STEP); j <= Math.ceil((py + reach + HALF) / STEP); j++) for (let i = Math.floor((px - reach + HALF) / STEP); i <= Math.ceil((px + reach + HALF) / STEP); i++) {
		if (i < 0 || j < 0 || i >= N || j >= N) continue;
		const x = -HALF + i * STEP, y = -HALF + j * STEP, k = j * N + i, d = Math.hypot(x - px, y - py);
		if (d >= reach) continue;
		const s = Math.max(0, d - radius) * CUT_SLOPE;
		const held = Math.min(Math.max(H[k], L - s), L + s);
		H[k] = lerp(L, held, smooth(radius, radius + blend, d));
	}
	return L;
}
for (let j = 0; j < N; j++) for (let i = 0; i < N; i++) { const x = -HALF + i * STEP, y = -HALF + j * STEP, r = Math.hypot(x, y), k = j * N + i; if (r < CITY_FLAT + 40) H[k] = lerp(CITY_TOP, H[k], smooth(CITY_FLAT, CITY_FLAT + 40, r)); if (r < PLAN.PLAZA_R) S[k] = SURF.plaza; }
// The city's streets cobbled (Tools/terrain/hearthmoot_plan.mjs); the rest of the hilltop is grass yards (zone Y).
for (const st of PLAN.streets) {
	const pts = st.pts;
	for (let s = 1; s < pts.length; s++) {
		const [ax, ay] = pts[s - 1], [bx, by] = pts[s], reach = st.half;
		for (let j = Math.floor((Math.min(ay, by) - reach + HALF) / STEP); j <= Math.ceil((Math.max(ay, by) + reach + HALF) / STEP); j++) for (let i = Math.floor((Math.min(ax, bx) - reach + HALF) / STEP); i <= Math.ceil((Math.max(ax, bx) + reach + HALF) / STEP); i++) {
			const x = -HALF + i * STEP, y = -HALF + j * STEP, k = j * N + i;
			if (S[k] !== SURF.plaza && PLAN.segDist([x, y], [ax, ay], [bx, by]).d < reach) S[k] = SURF.cobble;
		}
	}
}
// The fields: each its crop in rows (two shades, 2.5 m apart, across its width).
for (const f of PLAN.fields) {
	const xs = f.poly.map((p) => p[0]), ys = f.poly.map((p) => p[1]);
	for (let j = Math.floor((Math.min(...ys) + HALF) / STEP); j <= Math.ceil((Math.max(...ys) + HALF) / STEP); j++) for (let i = Math.floor((Math.min(...xs) + HALF) / STEP); i <= Math.ceil((Math.max(...xs) + HALF) / STEP); i++) {
		const x = -HALF + i * STEP, y = -HALF + j * STEP, k = j * N + i;
		if (!inPoly([x, y], f.poly)) continue;
		const row = Math.floor(((x - f.poly[0][0]) * f.v[0] + (y - f.poly[0][1]) * f.v[1]) / 2.5) % 2;
		S[k] = SURF[f.crop + (row ? "2" : "")];
	}
}
// The lake's beach: a sand strip on the city side, sloping gently into the water.
for (const p of PLAN.beach) {
	for (let j = Math.floor((p[1] - 20 + HALF) / STEP); j <= Math.ceil((p[1] + 20 + HALF) / STEP); j++) for (let i = Math.floor((p[0] - 20 + HALF) / STEP); i <= Math.ceil((p[0] + 20 + HALF) / STEP); i++) {
		const x = -HALF + i * STEP, y = -HALF + j * STEP, k = j * N + i, d = Math.hypot(x - p[0], y - p[1]);
		if (d < 18 && !inPoly([x, y], lakeOutline)) { S[k] = SURF.sand; H[k] = Math.min(H[k], LAKE_LEVEL + 0.25 + d * 0.06); }
	}
}
const fortLevels = trunks.map((t) => pad(t.fort, 45, 30));
// Each crossroads sits in a pass: no higher than its fort plus a gentle climb (CROSS_CLIMB of the way), the ground
// round it lowered into a bowl whose sides rise out at CROSS_SIDE, so the main road and the lands' roads can reach it.
const CROSS_CLIMB = 0.06, CROSS_SIDE = 0.28;
const crossLevels = trunks.map((t, n) => {
	const [cx, cy] = t.crossroads, level = Math.min(sampleH(cx, cy), fortLevels[n] + CROSS_CLIMB * Math.hypot(cx - t.fort[0], cy - t.fort[1]));
	for (let j = Math.floor((cy - 400 + HALF) / STEP); j <= Math.ceil((cy + 400 + HALF) / STEP); j++) for (let i = Math.floor((cx - 400 + HALF) / STEP); i <= Math.ceil((cx + 400 + HALF) / STEP); i++) {
		const x = -HALF + i * STEP, y = -HALF + j * STEP, d = Math.hypot(x - cx, y - cy), k = j * N + i;
		if (d < 400) H[k] = Math.min(H[k], level + Math.max(0, d - 35) * CROSS_SIDE);
	}
	return pad(t.crossroads, 25, 25, level);
});
// (each camp's level kept: a land's road starts at its middle camp, and the road's pass would otherwise lay its own
// smoothed grade through the camp, a 2 m bank across it with the tents and logs standing off it, 11-22)
const campLevels = [];
for (const l of lands) for (const c of l.camps) campLevels.push({ at: c, level: pad(c, 30, 25, Math.max(2.2, sampleH(...c))) });
const campLevelAt = ([x, y]) => { const c = campLevels.find((q) => Math.hypot(q.at[0] - x, q.at[1] - y) < 6); return c ? c.level : null; };
for (const v of Object.values(FF.VILLAGES)) pad(v.at, 48, 90);   // a long, easy blend: no cut face round the village
// The Fire and Frost places that sit on open ground get a little level floor (their builders lay flat crusts, rings and
// camps); the ones made to sit in a landform keep it (the plume in the crater, the seracs and the whaler in the ice, the
// stair up the cone, the ridge glass, the pingo, the arch, the moulin, the smith in the lava, the kipuka's own rise).
{
	const KEEP = new Set(["crater_plume", "crater_stair", "weeping_seracs", "frozen_whaler", "glasswall", "fox_pingo", "ice_arch", "moulin", "fallen_smith", "kipuka", "crevasse_maze", "claw_scars", "ridge_watch", "wardens_quarry", "steam_ground", "acid_pool"]);
	let n = 0;
	const WIDE = { blue_fire: 34, bellows_stacks: 26, miners_camp: 24, hunter_camp: 24, fishing_camp: 24 };   // places whose crusts or camps spread wider
	for (const p of FFL.places) if (!KEEP.has(p.kind) && Array.isArray(p.at)) { pad(p.at, WIDE[p.kind] || 18, 26); n++; }
	// The Glasswall stands against the ridge's inner face (11-22): a level apron at its foot's height in front of it, so
	// the geyser's spout and the ledge 9 m up sit as built (its 1600 cm/s throw reaches the ledge only from the foot).
	for (const p of FFL.places) if (p.kind === "glasswall") {
		const a = (p.yaw || 0) * Math.PI / 180, foot = [p.at[0] - Math.cos(a) * 6, p.at[1] - Math.sin(a) * 6];
		// (not pad(): its slope clamp reaches 168 m and would cut the ridge down; just this apron, blended out by 18 m)
		const L = sampleH(...foot);
		for (let j = Math.floor((p.at[1] - 18 + HALF) / STEP); j <= Math.ceil((p.at[1] + 18 + HALF) / STEP); j++) for (let i = Math.floor((p.at[0] - 18 + HALF) / STEP); i <= Math.ceil((p.at[0] + 18 + HALF) / STEP); i++) {
			if (i < 0 || j < 0 || i >= N || j >= N) continue;
			const d = Math.hypot(-HALF + i * STEP - p.at[0], -HALF + j * STEP - p.at[1]);
			if (d < 18) H[j * N + i] = lerp(L, H[j * N + i], smooth(8, 18, d));
		}
	}
	log(`places levelled: ${n}`);
	probe("places");
}
// Gullies down the steep rock (round 14): the Volcanic's ridges, cone flanks and risers and the Tundra's rock faces were
// one smooth draped face each, a dam wall from the ground (panels laid over them read as brick walls, and no colour on
// them carried: on near-black rock the exposure took it). Runnels ~26 m apart are carved down every face steeper than
// 38 degrees, 1.5-4 m deep by how steep, their line wandering, fading out over its top and foot; clear of the places and
// of the city, and never on ice (the Tundra's ice faces grow their own flutes, WRLandCaves). The heightfield's own
// relief: lit and shadowed by the sun, no meshes.
{
	const H0 = Float32Array.from(H);
	const placesAt = FFL.places.filter((p) => Array.isArray(p.at)).map((p) => p.at);
	// (slices 6-7, look round 6: the Storm peaks' faces and the Red Canyons' walls, smooth stretched putty, carved the same
	// way: clear of what stood on their old ground, P_KEEP / D_KEEP, and the Desert's only in its canyons)
	const keepAt = (own, x, y) => {
		const o = SD.fromRound(own, [x, y]);
		if (o.beyond > 0) return own === "storm_peaks";
		return own === "storm_peaks" ? P_KEEP(o.at[0], o.at[1]) > 0.5 : SD.oldZone("desert", o.at) === "c" && D_KEEP(o.at[0], o.at[1]) > 0.5;
	};
	let carved = 0;
	for (let j = 2; j < N - 2; j++) for (let i = 2; i < N - 2; i++) {
		const k = j * N + i, x = -HALF + i * STEP, y = -HALF + j * STEP;
		const own = LANDS[OWN[k]] && LANDS[OWN[k]].id;
		if (own !== "volcanic" && own !== "tundra" && own !== "storm_peaks" && own !== "desert") continue;
		if (H0[k] < 1) continue;
		const gx = (H0[k + 1] - H0[k - 1]) / (2 * STEP), gy = (H0[k + N] - H0[k - N]) / (2 * STEP), gl = Math.hypot(gx, gy);
		const slope = Math.atan(gl) * 180 / Math.PI;
		if (slope < 34) continue;
		if (own === "tundra" && FF.subZoneAt("tundra", [x, y]) !== "T1" && FF.subZoneAt("tundra", [x, y]) !== "T2" && FF.subZoneAt("tundra", [x, y]) !== "T7") {
			// (the shelves, the plateau, the lakes, the Thaw: their steep ground is ice or snow)
			continue;
		}
		if (placesAt.some(([px, py]) => Math.hypot(x - px, y - py) < 70)) continue;
		if (Math.hypot(x, y) < CITY_WALL + 120) continue;
		if ((own === "storm_peaks" || own === "desert") && !keepAt(own, x, y)) continue;
		// across the face (along its contour) and down it
		const tx = -gy / gl, ty = gx / gl, dx = gx / gl, dy = gy / gl;
		const u = x * tx + y * ty, v = x * dx + y * dy;
		// (at 13 m apart and 2 m deep the 4 m grid lost them: 26 m apart, up to 4 m deep, each gully ~10 m across)
		// (Storm look round 7: on its long, even faces the even runnels read as a pleated curtain hung on the mountain: there
		// their spacing wanders 18-36 m, their lines wander more, and they come and go, whole faces without, a runnel
		// breaking off down its length)
		const wild = own === "storm_peaks" || own === "desert";
		const P = wild ? 26 * (0.7 + 0.35 * (1 + fbm(x / 320, y / 320, 1068 + 94, 2))) : 26;
		const ph = u / P + (wild ? 1.3 : 0.7) * fbm(v / 60, u / 120, 1068 + 91, 2) + 0.25 * fbm(x / 40, y / 40, 1068 + 92, 2);
		const run = Math.pow(1 - Math.abs(Math.sin(Math.PI * ph)), 1.6);
		const come = wild ? smooth(-0.35, 0.25, fbm(x / 150, y / 150, 1068 + 95, 2)) * (0.45 + 0.55 * smooth(-0.4, 0.2, fbm(v / 40, u / 30, 1068 + 96, 2))) : 1;
		const depth = (1.5 + 2.5 * smooth(38, 62, slope)) * smooth(34, 44, slope) * (0.65 + 0.35 * fbm(x / 90, y / 90, 1068 + 93, 2)) * come;
		H[k] = H0[k] - depth * run;
		carved++;
	}
	log(`gullies carved down ${carved} samples of steep rock`);
	probe("gullies");
}
// The Great Falls (slice 4, the forest's L3): the Alder leaves the scarp's plateau over a sheer basalt lip into a round
// bowl cut back into the scarp, its plunge pool deep under the lip, the river out of the bowl to its lower run. (The old
// land's 4 m ground had smeared the 45 m step into a 50 m ramp, and the map put the old falls at the ramp's foot: 9 m
// of drop.) The lip is where the Alder's moved line leaves the plateau, the falls facing the way the river was going.
// The content moves the falls' own things onto it (forest_swamp_content.mjs: the pool's platform and shrine, the
// grotto, the glowworms, turned about the lip) and starts the lower river in the pool.
let GREAT_FALLS = null;
{
	const D = JSON.parse(fs.readFileSync(path.join(root, "Data/forest.json"), "utf8"));
	const f = D.falls.find((r) => r.id === "great_falls"), up = D.rivers.find((r) => r.id === "alder_upper"), dn = D.rivers.find((r) => r.id === "alder_lower");
	const P = up.pts.map((p) => FS.toRound("forest", p)), Hs = P.map((p) => sampleH(p[0], p[1])), e = P.length - 1;
	let li = -1;
	for (let i = e - 1; i > 0; i--) {
		const d = Math.hypot(P[i - 1][0] - P[i][0], P[i - 1][1] - P[i][1]);
		if (Hs[i] - Hs[e] > 12 && Hs[i - 1] - Hs[i] < 0.1 * d) { li = i; break; }
	}
	if (li < 0) log("THE GREAT FALLS: NO LIP FOUND (the Alder never leaves a plateau)");
	else {
		const lip = P[li];
		let k2 = li;
		while (k2 < e && Math.hypot(P[k2][0] - lip[0], P[k2][1] - lip[1]) < 12) k2++;
		let fx = P[k2][0] - lip[0], fy = P[k2][1] - lip[1];
		const fl = Math.hypot(fx, fy); fx /= fl; fy /= fl;
		// The bowl in the falls' own frame (a out along the flow from the lip, s across): a squared-off round (a
		// superellipse), its back wall straight across the lip for ~25 m each side (the scenery's basalt columns stand along
		// it, the lip's cap juts over it), curving round to its sides. The wall falls over ~12 m from its top 3.5 m behind
		// the lip (under the cap) to the floor (3 samples: over 7.5 m it was one stretched facet, and the rim's noise left
		// single samples standing as 35 m needles); the pool deep under the jet, the floor round it a pebble beach just over
		// the water, rising to the walls' foot.
		const A_TOP = -3.5, RA = 26, RS = 34, WALL = 12, POOL_R = 11, POOL_OUT = 12, sx = -fy, sy = fx, AC = A_TOP + RA;
		const C = [lip[0] + fx * AC, lip[1] + fy * AC], pool = [lip[0] + fx * POOL_OUT, lip[1] + fy * POOL_OUT];
		const head = FS.toRound("forest", dn.pts[0]), headG = sampleH(head[0], head[1]), poolZ = headG + 1.4, lipG = sampleH(lip[0], lip[1]);
		// the outlet: from the bowl's middle to the lower river's head, its floor easing down to the head's ground
		const ox = head[0] - C[0], oy = head[1] - C[1], OL = Math.hypot(ox, oy), OHALF = 11;
		let cut = 0;
		const R = Math.max(RA, RS) + 6, i0 = Math.floor((Math.min(C[0], head[0]) - R + HALF) / STEP), i1 = Math.ceil((Math.max(C[0], head[0]) + R + HALF) / STEP);
		const j0 = Math.floor((Math.min(C[1], head[1]) - R + HALF) / STEP), j1 = Math.ceil((Math.max(C[1], head[1]) + R + HALF) / STEP);
		for (let j = j0; j <= j1; j++) for (let i = i0; i <= i1; i++) {
			const k = j * N + i, x = -HALF + i * STEP, y = -HALF + j * STEP;
			let h = H[k];
			const a = (x - lip[0]) * fx + (y - lip[1]) * fy, s = (x - lip[0]) * sx + (y - lip[1]) * sy;
			const rho = Math.pow(Math.pow((a - AC) / RA, 4) + Math.pow(s / RS, 4), 0.25) * (1 + 0.02 * fbm(x / 40, y / 40, 1401, 2));
			if (rho < 1) {
				const rP = Math.hypot(x - pool[0], y - pool[1]);
				const floor = lerp(poolZ - 3.5, poolZ + 0.5, smooth(POOL_R * 0.35, POOL_R + 5, rP)), t = smooth(1 - WALL / RA, 1, rho);
				const nh = lerp(floor, h, t);
				if (nh < h - 0.05) {
					h = nh; cut++;
					S[k] = rP < POOL_R + 3 ? SURF.bed : t > 0.1 ? SURF.basalt : SURF.bank;
				}
			}
			// the outlet channel
			const u = Math.max(0, Math.min(1, ((x - C[0]) * ox + (y - C[1]) * oy) / (OL * OL))), d = Math.hypot(x - C[0] - ox * u, y - C[1] - oy * u);
			if (d < OHALF + 7) {
				const floor = lerp(poolZ - 1.2, headG - 0.2, smooth(0, 1, u)), nh = lerp(floor, h, smooth(OHALF - 2, OHALF + 7, d));
				if (nh < h - 0.05) { h = nh; if (d < OHALF) S[k] = SURF.bed; else if (S[k] !== SURF.basalt) S[k] = SURF.bank; }
			}
			H[k] = h;
		}
		// No sample left standing alone off the wall (or sunk alone in it): each kept within 3 m of its neighbours' range.
		for (let j = j0 + 1; j < j1; j++) for (let i = i0 + 1; i < i1; i++) {
			const k = j * N + i, nb = [H[k - 1], H[k + 1], H[k - N], H[k + N]], hi = Math.max(...nb), lo = Math.min(...nb);
			if (H[k] > hi + 3) H[k] = hi; else if (H[k] < lo - 3) H[k] = lo;
		}
		GREAT_FALLS = { lip: [+lip[0].toFixed(1), +lip[1].toFixed(1)], flow: [+fx.toFixed(4), +fy.toFixed(4)], bowl: [+C[0].toFixed(1), +C[1].toFixed(1)],
			pool: [+pool[0].toFixed(1), +pool[1].toFixed(1)], poolR: POOL_R, poolZ: +poolZ.toFixed(2), oldLip: f.top.slice(0, 2), oldBottom: f.bottom.slice(0, 2), lipIndex: li };
		log(`the Great Falls: lip ${GREAT_FALLS.lip.join(", ")} at ${lipG.toFixed(1)} m over a pool at ${poolZ.toFixed(1)} m (${(lipG - poolZ).toFixed(1)} m), ${cut} samples cut, outlet ${OL.toFixed(0)} m`);
	}
	fs.mkdirSync(path.join(root, "Saved/RoundIsland"), { recursive: true });
	fs.writeFileSync(path.join(root, "Saved/RoundIsland/forest_swamp_features.json"), JSON.stringify({ swampFalls: SWAMP_FALLS, greatFalls: GREAT_FALLS }));
}

// The caves (11-20, Raven: "make them like real caves that go into the ground", then "Build them": caves worth
// exploring): each a small network (cave_layout.mjs: an entry chamber, the big hall down a slope or off a ledge with a
// ramp back up, a crawl to a hidden pocket, a squeeze to the deep chamber) laid from a mouth at the foot of a rise.
// Each is sited near its mapped spot where the ground in front of the mouth is easy and the ground over the network
// already stands high (scored by the most ground it still needs, plus distance); where it's thin the ground is raised
// over it (each shape's ceiling + 2.2 m of rock, a passage's + 1.8 m) in a smooth hump, its brow over the mouth. The
// skylights, the formations and the mouths' cuts come at the end, from the final ground.
const CAVES = [];
const CAVE_NAMES = { volcanic: ["the Cinder Gullet", "the Ember Vaults", "Slagfall Hollow"], tundra: ["the Hollow Ice", "Rimefang Grotto", "the Frozen Throat"] };
/** Raises the ground over a laid cave where its rock is thin: each cover need's shortfall spread over 14 m (a plateau
 *  over the network), nothing in front of the mouth (the brow from brow0 m in), nothing over a tube's corridor. */
function raiseCave(c, brow0, keepOff) {
	const defs = coverNeeds(c, brow0 + 5.5).map(([x, y, z]) => [x, y, z - sampleH(x, y) + 0.4]).filter((d) => d[2] > 0.4);
	if (!defs.length) return 0;
	const [mx, my] = c.mouth, [dx, dy] = c.dir, xs = defs.map((d) => d[0]), ys = defs.map((d) => d[1]), M = 16;
	let top = 0;
	for (let j = Math.floor((Math.min(...ys) - M + HALF) / STEP); j <= Math.ceil((Math.max(...ys) + M + HALF) / STEP); j++) for (let i = Math.floor((Math.min(...xs) - M + HALF) / STEP); i <= Math.ceil((Math.max(...xs) + M + HALF) / STEP); i++) {
		if (i < 0 || j < 0 || i >= N || j >= N) continue;
		const x = -HALF + i * STEP, y = -HALF + j * STEP;
		let K = 0;
		for (const [px, py, d] of defs) { const r = Math.hypot(x - px, y - py); if (r < 14) K = Math.max(K, d * (1 - smooth(2, 14, r))); }
		if (K <= 0.01) continue;
		const sAl = (x - mx) * dx + (y - my) * dy, lat = -(x - mx) * dy + (y - my) * dx;
		K *= smooth(brow0, brow0 + 5.5, sAl + Math.max(0, Math.abs(lat) - 4) * 0.8) * (1 + 0.1 * Math.abs(fbm(x / 30, y / 30, 1068 + 71, 2)));
		if (keepOff) { let d = Infinity; const P = keepOff.pts; for (let q = 1; q < P.length; q++) { const [ax, ay] = P[q - 1], [bx, by] = P[q], ex = bx - ax, ey = by - ay, t = Math.max(0, Math.min(1, ((x - ax) * ex + (y - ay) * ey) / (ex * ex + ey * ey))); d = Math.min(d, Math.hypot(x - ax - ex * t, y - ay - ey * t)); } K *= smooth(keepOff.r, keepOff.r + 2, d); }
		H[j * N + i] += K;
		top = Math.max(top, K);
	}
	return top;
}
const caveDeficit = (c, brow0) => coverNeeds(c, brow0 + 5.5).reduce((m, [x, y, z]) => Math.max(m, z - sampleH(x, y)), 0);
const caveRoadDist = (x, y) => { let d = Infinity; for (const rd of roads) for (let q = 1; q < rd.pts.length; q++) { const [ax, ay] = rd.pts[q - 1], [bx, by] = rd.pts[q], dx = bx - ax, dy = by - ay, t = Math.max(0, Math.min(1, ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy))); d = Math.min(d, Math.hypot(x - ax - dx * t, y - ay - dy * t)); } return d; };
/** Clear of every cave already laid (their chambers and passages, 30 m). */
const clearOfCaves = (x, y, r) => CAVES.every((c) => c.shapes.every((s) => s.k === "hall" ? Math.hypot(x - s.c[0], y - s.c[1]) > r + Math.max(...s.r) + 30 : s.k !== "tube" || s.p.every((p) => Math.hypot(x - p[0], y - p[1]) > r + 30)));
{
	const SITE = { clear: 28, road: 140 };
	FFL.caves.forEach((c0, n) => {
		const clear = (x, y, r) => KEEP_CLEAR.every(([px, py, pr]) => (px === c0.at[0] && py === c0.at[1]) || Math.hypot(x - px, y - py) > pr + r);
		const id = `${c0.biome === "volcanic" ? "v" : "t"}${n % 3 + 1}`;
		const ok = (x, y, r) => inLand(c0.land, x, y) && clear(x, y, r + 6) && caveRoadDist(x, y) > SITE.road && sampleH(x, y) > 8 && clearOfCaves(x, y, r);
		let best = null;
		for (let r = 0; r <= 260; r += 20) for (let k = 0; k < (r ? 16 : 1); k++) {
			const mx = c0.at[0] + r * Math.cos(k * Math.PI / 8), my = c0.at[1] + r * Math.sin(k * Math.PI / 8);
			if (!inLand(c0.land, mx, my) || !clear(mx, my, SITE.clear) || caveRoadDist(mx, my) < SITE.road || !clearOfCaves(mx, my, 10)) continue;
			const z0 = sampleH(mx, my);
			if (z0 < 12) continue;
			for (let h = 0; h < 12; h++) {
				const a = h * Math.PI / 6, dx = Math.cos(a), dy = Math.sin(a);
				// An easy way up to the mouth: the ground in front neither drops away nor climbs, nor leans across.
				if (Math.abs(sampleH(mx - dx * 6, my - dy * 6) - z0) > 2 || Math.abs(sampleH(mx - dx * 12, my - dy * 12) - z0) > 3.5) continue;
				if (Math.abs(sampleH(mx - dy * 6, my + dx * 6) - sampleH(mx + dy * 6, my - dx * 6)) > 3) continue;
				for (let sd = 0; sd < 2; sd++) {
					const c = layoutCave({ kind: "cave", mouth: [mx, my, z0], dir: [dx, dy], seed: 7919 * (n + 1) + 31 * sd + 5, H: sampleH, ok });
					if (!c) continue;
					const need = caveDeficit(c, 1.5), score = need + r / 25;
					if (!best || score < best.score) best = { score, c, r, sd };
				}
			}
		}
		if (!best) { log(`cave ${id} NO SITE near`, c0.at); return; }
		const c = Object.assign(best.c, { id, biome: c0.biome, name: CAVE_NAMES[c0.biome][n % 3], seed: 7919 * (n + 1) + 31 * best.sd + 5 });
		const raised = raiseCave(c, 1.5, null), left = caveDeficit(c, 1.5);
		CAVES.push(c);
		const roles = c.shapes.map((q) => q.role).join(",");
		log(`cave ${id} (${c.name}): ${best.r} m from its spot, mouth at ${c.mouth.map((v) => v.toFixed(0)).join(", ")}, ${c.ledge ? "ledge" : "slope"}, ${roles}; raised ${raised.toFixed(1)} m${left > 0.05 ? ` -- STILL ${left.toFixed(1)} M SHORT` : ""}`);
	});
}
// The Ancient forest's and the Swamp's caves (slices 4 and 5): their old caves (forest.json / swamp.json sites with a
// cave theme: the Badger Sett, the Alder Grotto, the Foxfire Cellar, the Root-Mine; Reedmouth, the Eel Hole, the Peat
// Cellar, the Gullet) laid underground the same way, each near its moved spot (the forest's on ground 10 m up or more,
// the swamp's on its dry ground, a hummock raised over the network where the marsh is thin), clear of the land's own
// sites. The Alder Grotto opens in the Great Falls' bowl wall beside the curtain and runs back under the plateau. (The
// Sinkroot's cave is its own hole, laid after the Hollow Root.) And the Storm peaks' and the Desert's (slices 6 and 7):
// the Halite Cave, the Copper Adit and the Thundergorge Grotto; the Nitre Caves, the Qanat, Ssarrok's Hollow and the
// Sieve Throats (desert.json "caves"), the same way; and the Wasteland's (slice 9: its land file's cave pois, the
// Listening Wells, Sea Throat, the Undercroft and the Hollow Ground). (The Graveyard's underground is its catacombs.)
{
	const FS_CAVE_LANDS = [
		{ id: "forest", data: "Data/forest.json", map: FS, pick: (s) => s.cave && s.cave !== "sinkroot", minZ: 10, prefix: "f" },
		{ id: "swamp", data: "Data/swamp.json", map: FS, pick: (s) => s.kind === "cave", minZ: 2.6, prefix: "s" },
		{ id: "storm_peaks", data: () => SD.OLD_STORM, map: SD, pick: (s) => s.kind === "cave_mouth", minZ: 10, prefix: "p" },
		{ id: "desert", data: () => ({ ...SD.OLD_DESERT, sites: [...SD.OLD_DESERT.sites, ...SD.OLD_DESERT.landmarks, ...SD.OLD_DESERT.caves.map((c) => ({ ...c, kind: "desert_cave" }))] }), map: SD,
			pick: (s) => s.kind === "desert_cave", minZ: 6, prefix: "d" },
		{ id: "wasteland", data: () => ({ sites: GWM.OLD_WASTE.pois.map((p) => ({ ...p, x: p.at[0], y: p.at[1] })) }), map: GWM,
			pick: (s) => s.kind === "cave", minZ: 6, prefix: "w" },
	];
	const ownAt = (x, y) => { const i = Math.round((x + HALF) / STEP), j = Math.round((y + HALF) / STEP); return i < 0 || j < 0 || i >= N || j >= N ? -1 : OWN[j * N + i]; };
	for (const L of FS_CAVE_LANDS) {
		const D = typeof L.data === "function" ? L.data() : JSON.parse(fs.readFileSync(path.join(root, L.data), "utf8")), li = LAND_INDEX[L.id];
		const keep = D.sites.filter((s) => !L.pick(s) && typeof s.x === "number").map((s) => [...L.map.toRound(L.id, [s.x, s.y]), s.landmark ? 70 : 40]);
		// (and the forest's thorn brakes: a mouth inside one was walled in by it)
		for (const b of D.brakes || []) keep.push([...L.map.toRound(L.id, [b.x, b.y]), (b.ring ? b.r + b.depth : Math.max(b.length || 0, b.depth || 0) * 0.6) + 8]);
		// well inside the land: its own ground 40 m round, no other land's
		const inside = (x, y) => [[0, 0], [40, 0], [-40, 0], [0, 40], [0, -40]].every(([a, b]) => ownAt(x + a, y + b) === li);
		const clearHere = (x, y, r) => keep.every(([px, py, pr]) => Math.hypot(x - px, y - py) > pr + r) && (!GREAT_FALLS || Math.hypot(x - GREAT_FALLS.bowl[0], y - GREAT_FALLS.bowl[1]) > 60 + r);
		D.sites.filter(L.pick).forEach((s, n) => {
			const theme = s.cave || s.id, id = `${L.prefix}${n + 1}`, seed0 = 6271 * (n + 1) + ({ swamp: 977, storm_peaks: 1553, desert: 2131, wasteland: 2711 }[L.id] || 0);
			// (the Gullet runs back into the Weeping Wall, under the Tundra's edge)
			const inLandHere = theme === "gullet" ? (x, y) => [[0, 0], [20, 0], [-20, 0], [0, 20], [0, -20]].every(([a, b]) => [li, LAND_INDEX.tundra].includes(ownAt(x + a, y + b))) : inside;
			const ok = (x, y, r) => inLandHere(x, y) && caveRoadDist(x, y) > 60 && clearOfCaves(x, y, r) && (theme === "alder_grotto" || theme === "gullet" || clearHere(x, y, r));
			let best = null;
			const tryAt = (mx, my, dx, dy, r) => {
				const z0 = sampleH(mx, my);
				for (let sd = 0; sd < 3; sd++) {
					const c = layoutCave({ kind: "cave", mouth: [mx, my, z0], dir: [dx, dy], seed: seed0 + 31 * sd, H: sampleH, ok });
					if (!c) continue;
					// (walkable both ways, checked only for a layout that would be the best yet: the check walks it all)
					const need = caveDeficit(c, 1.5), score = need + r / 25;
					// (and its mouth walkable on the ground as it is: on the Storm peaks' mountainsides a mouth under a steep brow
					// came out a 40 degree step)
					const withBrow = { ...c, brow: [mx + dx * 3.4, my + dy * 3.4, z0 + 1.6, 3.3, 5.0, 3.7, Math.round(Math.atan2(dy, dx) * 180 / Math.PI)] };
					if ((!best || score < best.score) && !checkCave(c).length && !checkMouth(withBrow, sampleH).length) best = { score, c, r, seed: seed0 + 31 * sd };
				}
			};
			if (theme === "alder_grotto" && GREAT_FALLS) {
				// at the bowl wall's foot beside the curtain, into the plateau (the side where the plateau goes on)
				const G = GREAT_FALLS, [fx, fy] = G.flow, side = [-fy, fx];
				for (const sg of [1, -1]) for (const s0 of [14, 17]) for (const a of [10, 12]) {
					const mx = G.lip[0] + fx * a + side[0] * s0 * sg, my = G.lip[1] + fy * a + side[1] * s0 * sg;
					tryAt(mx, my, -fx, -fy, 0);
				}
			} else if (theme === "gullet" && SWAMP_FALLS[2]) {
				// beside the third of the Weeping Wall's falls, at the wall's foot, into the wall
				const W = SWAMP_FALLS[2], ix = W.topAt[0] - W.foot[0], iy = W.topAt[1] - W.foot[1], il = Math.hypot(ix, iy), dx = ix / il, dy = iy / il;
				for (const sg of [1, -1]) for (const s0 of [24, 28, 32]) for (const a of [-1.5, 0]) if (sampleH(W.foot[0] + dx * a - dy * s0 * sg, W.foot[1] + dy * a + dx * s0 * sg) > FS.SWAMP_SEA_Z + 1.2) tryAt(W.foot[0] + dx * a - dy * s0 * sg, W.foot[1] + dy * a + dx * s0 * sg, dx, dy, 0);
			} else {
				const [sx0, sy0] = L.map.toRound(L.id, [s.x, s.y]);
				// (the Eel Hole floods with the tide: low by the estuary's water, as near its spot as the dry ground allows)
				const minZ = theme === "eel_hole" ? 1.8 : L.minZ, reach = theme === "eel_hole" ? 800 : 320;
				for (let r = 0; r <= reach; r += 20) for (let k = 0; k < (r ? 16 : 1); k++) {
					const mx = sx0 + r * Math.cos(k * Math.PI / 8), my = sy0 + r * Math.sin(k * Math.PI / 8);
					if (!inside(mx, my) || !clearHere(mx, my, 24) || caveRoadDist(mx, my) < 60 || !clearOfCaves(mx, my, 10)) continue;
					const z0 = sampleH(mx, my);
					if (z0 < minZ) continue;
					for (let h = 0; h < 12; h++) {
						const a = h * Math.PI / 6, dx = Math.cos(a), dy = Math.sin(a);
						// an easy way up to the mouth (the ground in front neither drops away nor climbs, nor leans across), and
						// in the swamp dry ground in front of it
						if (Math.abs(sampleH(mx - dx * 6, my - dy * 6) - z0) > 2 || Math.abs(sampleH(mx - dx * 12, my - dy * 12) - z0) > 3.5) continue;
						if (Math.abs(sampleH(mx - dy * 6, my + dx * 6) - sampleH(mx + dy * 6, my - dx * 6)) > 3) continue;
						if (L.id === "swamp" && Math.min(sampleH(mx - dx * 6, my - dy * 6), sampleH(mx - dx * 12, my - dy * 12)) < FS.SWAMP_SEA_Z + 1.2) continue;
						tryAt(mx, my, dx, dy, r);
					}
				}
			}
			if (!best) { log(`cave ${id} (${s.name}) NO SITE near its spot`); return; }
			const c = Object.assign(best.c, { id, biome: L.id, name: s.name, seed: best.seed, site: s.id, theme });
			const raised = raiseCave(c, 1.5, null), left = caveDeficit(c, 1.5);
			if (theme === "badger_sett") {
				// the badgers' spoil heaps of dug earth fanned out either side of the way in (the way itself kept clear; in
				// the beach's sand they read as a sandbox laid on the grass)
				const [mx, my] = c.mouth, [dx, dy] = c.dir;
				for (let k = 0; k < 4; k++) {
					const sg = k % 2 ? 1 : -1, cx = mx - dx * (4 + 2.5 * k) - dy * sg * (4 + 1.2 * k), cy = my - dy * (4 + 2.5 * k) + dx * sg * (4 + 1.2 * k);
					const r = 4.6 - 0.4 * k, h = 1.0 - 0.15 * k;
					for (let j = Math.floor((cy - r + HALF) / STEP); j <= Math.ceil((cy + r + HALF) / STEP); j++) for (let i = Math.floor((cx - r + HALF) / STEP); i <= Math.ceil((cx + r + HALF) / STEP); i++) {
						const d = Math.hypot(-HALF + i * STEP - cx, -HALF + j * STEP - cy) / r;
						if (d < 1) { H[j * N + i] += h * (1 - d * d) * (1 - d * d); if (d < 0.8) S[j * N + i] = SURF.ploughed; }
					}
				}
			}
			CAVES.push(c);
			log(`cave ${id} (${c.name}): ${best.r} m from its spot, mouth at ${c.mouth.map((v) => v.toFixed(0)).join(", ")}, ${c.ledge ? "ledge" : "slope"}, ${c.shapes.map((q) => q.role).join(",")}; raised ${raised.toFixed(1)} m${left > 0.05 ? ` -- STILL ${left.toFixed(1)} M SHORT` : ""}`);
		});
	}
}
// (look round 5) The Blowhole Shelf's rock pools were cut in the Old Island's 5 m ground: steep-rimmed, a 15-25 m pool on
// a few samples, and the sea's line round each ran as a hexagon. The Ocean's low ground (within 3 m of the sea's level,
// clear of the Pound) is softened three times over its 3 x 3 neighbours, so the pools' rims slope and their shores run
// round: not at a cliff's foot (its neighbours over 4 m apart) and no more than 0.4 m a pass, so the coast stays where it
// was; not within 70 m of the Ocean's places, shrines and Hae-won's house either (the Mirror Pool and its hollows were
// filled); the caves and the Gullery are laid on it after.
{
	const ks = [], keepPts = [];
	try {
		const OJ = JSON.parse(fs.readFileSync(path.join(root, "Data/wildreach_ocean.json"), "utf8"));
		for (const q of [...(OJ.sites || []), ...(OJ.landmarks || [])]) keepPts.push([q.x, q.y]);
		const WJ = JSON.parse(fs.readFileSync(path.join(root, "Data/wildreach_world.json"), "utf8"));
		for (const r of (WJ.shrines && WJ.shrines.list) || []) if (r.biome === "ocean" && Array.isArray(r.at)) keepPts.push(r.at);
	} catch { /* the first run: no content yet */ }
	const KEEP = 70, keepCell = new Map();
	for (const [x, y] of keepPts) for (let a = -1; a <= 1; a++) for (let b = -1; b <= 1; b++) {
		const key = (Math.floor(x / KEEP) + a) + "," + (Math.floor(y / KEEP) + b);
		if (!keepCell.has(key)) keepCell.set(key, []);
		keepCell.get(key).push([x, y]);
	}
	const kept = (x, y) => (keepCell.get(Math.floor(x / KEEP) + "," + Math.floor(y / KEEP)) || []).some(([px, py]) => Math.hypot(x - px, y - py) < KEEP);
	for (let j = 1; j < N - 1; j++) for (let i = 1; i < N - 1; i++) {
		const k = j * N + i;
		if (OWN[k] !== LAND_INDEX.ocean || Math.abs(H[k] - SEA_LEVEL) > 3) continue;
		const x = -HALF + i * STEP, y = -HALF + j * STEP;
		if (Math.hypot(x - O_POUND.centre[0], y - O_POUND.centre[1]) < 200 || kept(x, y)) continue;
		ks.push(k);
	}
	let most = 0;
	for (let pass = 0; pass < 3; pass++) {
		const nh = new Float32Array(ks.length);
		ks.forEach((k, q) => {
			let lo = H[k], hi = H[k];
			for (const d of [-N - 1, -N, -N + 1, -1, 1, N - 1, N, N + 1]) { lo = Math.min(lo, H[k + d]); hi = Math.max(hi, H[k + d]); }
			if (hi - lo > 4) { nh[q] = H[k]; return; }
			nh[q] = (4 * H[k] + 2 * (H[k - 1] + H[k + 1] + H[k - N] + H[k + N]) + H[k - N - 1] + H[k - N + 1] + H[k + N - 1] + H[k + N + 1]) / 16;
		});
		ks.forEach((k, q) => { const d = Math.max(-0.4, Math.min(0.4, nh[q] - H[k])); most = Math.max(most, Math.abs(d)); H[k] += d; });
	}
	log(`the Ocean's low ground softened (its rock pools round): ${ks.length} samples (most ${most.toFixed(2)} m a pass)`);
}
// The Ocean's caves (slice 10, look round 2): the Saltkin Mine, the Pearl Cave, Siren's Hollow, the Blowhole Grotto and
// Lazarus Deep laid underground as every other land's caves are (WRLandCaves' rock, formations and lights; their room
// shells in WROceanScenery were plain boxes and domes), on their own rooms: each moved whole with the map about its first
// room (ocean_map.mjs rigidAt), a chamber per old room at the old floor (the sea's heights kept: the Ocean's content stands
// in them, ocean_content.mjs), the ways between them, and the way in from a real opening:
//   - the Saltkin Mine's adit level from the foot of the Spine's face (its old mouth was 4 m up the face, the porch cut
//     into it undone by the later passes), a level porch of spoil in front of it;
//   - the sea caves' ways rising out of the sea floor (the Pearl Cave's mouth was 8 m under it, Siren's Hollow's 11 m, the
//     Blowhole Grotto's under the shelf), swum, not walked (left out of the walkability check);
//   - Siren's Hollow's at the sea's level in the flank of the headland over it, half drowned, and its sea way from the deep
//     side; its lagoon at the sea's level inside, a ledge round its walls 4 m over it (the cave's bench), a niche off the
//     ledge its cache; Lazarus Deep's side passage up to its chamber 20 m over the floor.
// The cover is raised over them where it is thin, as for every cave: the Pearl Cave's rooms under a reef mound of the
// sea floor, the Blowhole Grotto's under a knoll on the shelf (the Spouting Horn's vent a shaft up out of its hall), Siren's
// Hollow's great hall (36 m high) under a headland of its own, the raised ground's surface rock where steep, turf on top,
// wet rock at the tide. Saved/RoundIsland/ocean_caves.json gives ocean_content.mjs their openings.
// (look round 4) A raised headland's steep ground laid in rock, as the Graveyard's faces are: taken from a point wandered
// up to 8 m (its brows and feet run jagged), in beds 4-8 m thick whose heights wander (ledges breaking off within tens of
// metres), roughened, with low spurs; only ever raised, so the cave under it and the crag on it keep their ground. The
// raised domes read as smooth clay mounds with tabs of rock stuck on.
function rockHeadland(ks, seed) {
	const H0 = new Map();
	for (const k of ks) for (let dj = -3; dj <= 3; dj++) for (let di = -3; di <= 3; di++) { const q = k + dj * N + di; if (!H0.has(q)) H0.set(q, H[q]); }
	const h0 = (i, j) => { const q = j * N + i; return H0.has(q) ? H0.get(q) : H[q]; };
	const at0 = (x, y) => {
		const fi = (x + HALF) / STEP, fj = (y + HALF) / STEP, i = Math.floor(fi), j = Math.floor(fj), u = fi - i, v = fj - j;
		return (h0(i, j) * (1 - u) + h0(i + 1, j) * u) * (1 - v) + (h0(i, j + 1) * (1 - u) + h0(i + 1, j + 1) * u) * v;
	};
	let n = 0, most = 0;
	for (const k of ks) {
		const i = k % N, j = (k - i) / N;
		if (i < 4 || j < 4 || i > N - 5 || j > N - 5) continue;
		const g = Math.hypot(h0(i + 1, j) - h0(i - 1, j), h0(i, j + 1) - h0(i, j - 1)) / (2 * STEP);
		const f = smooth(0.35, 0.8, g), fw = smooth(0.15, 0.45, g);
		if (fw <= 0.01) continue;
		const x = -HALF + i * STEP, y = -HALF + j * STEP;
		let z = at0(x + 8 * fw * fbm(x / 40, y / 40, seed, 3), y + 8 * fw * fbm(x / 40 + 5.2, y / 40 - 1.3, seed + 1, 3));
		const band = 4 + 4 * (0.5 + 0.5 * fbm(x / 120, y / 120, seed + 2, 2)), off = 6 * fbm(x / 35, y / 35, seed + 3, 2), t = (z + off) / band, fr = t - Math.floor(t);
		z = lerp(z, (Math.floor(t) + smooth(0.3, 0.7, fr)) * band - off, 0.45 * f);
		z += f * (1.6 * (0.5 - Math.abs(fbm(x / 12, y / 12, seed + 4, 2))) + 4 * fbm(x / 60, y / 60, seed + 5, 3)) + fw * 0.6 * (0.5 - Math.abs(fbm(x / 7, y / 7, seed + 6, 2)));
		const z0 = h0(i, j);
		if (z <= z0 + 0.02) continue;
		H[k] = z; n++; most = Math.max(most, z - z0);
	}
	return { n, most };
}
const OC_CAVES = {};
{
	const O = OCM.OLD_OCEAN, PLAN = {
		saltkin_mine: { id: "o1", kind: "cave", roles: ["entry", "gallery", "hall", "deep"], pocketOff: 1 },
		pearl_cave: { id: "o2", kind: "ocean", roles: ["entry", "hall", "deep"], pocketOff: 1 },
		sirens_hollow: { id: "o3", kind: "room", roles: ["room"] },
		blowhole_grotto: { id: "o4", kind: "ocean", roles: ["hall", "deep", "entry"], pocketOff: 1 },
		lazarus_deep: { id: "o5", kind: "ocean", roles: ["entry", "hall", "deep"] },
	};
	const unit = (a, b) => { const L = Math.hypot(b[0] - a[0], b[1] - a[1]) || 1; return [(b[0] - a[0]) / L, (b[1] - a[1]) / L]; };
	const R2 = (v) => +v.toFixed(2);
	/** A point inside a room's wall (its narrow radius, inset) on the line toward a point. */
	const inWall = (q, to, k = 0.8) => { const [ux, uy] = unit([q.X, q.Y], to); return [q.X + ux * q.r * k, q.Y + uy * q.r * k]; };
	/** A way rising from P0 (floor f0) out along `out` at `grade` until its floor reaches the ground: its points every 2 m,
	 *  then 3 m on at the ground's level (the land caves' opening: the passage's floor running out onto the ground). */
	const rampOut = (P0, f0, out, grade, hw, th) => {
		const pts = [];
		for (let t = 0; t <= 90; t += 2) {
			const x = P0[0] + out[0] * t, y = P0[1] + out[1] * t, z = f0 + grade * t, g = sampleH(x, y);
			if (z >= g - 0.4) { const zg = Math.min(z, g); pts.push([x, y, zg, hw, th], [x + out[0] * 3, y + out[1] * 3, zg, hw, th]); return { pts, open: [x, y, zg] }; }
			pts.push([x, y, z, hw, th]);
		}
		const e = pts[pts.length - 1];
		return { pts, open: [e[0], e[1], e[2]] };
	};
	for (const c0 of O.caves) {
		const P = PLAN[c0.id];
		if (!P) continue;
		const R = OCM.rigidAt([c0.x, c0.y]), seed = 9173 + 131 * Object.keys(PLAN).indexOf(c0.id), Rg = rng(seed);
		const rooms = c0.rooms.map(([dx, dy, r], k) => { const [X, Y] = R.place(dx, dy); return { X, Y, r, k }; });
		const h = Math.max(4.5, c0.roof);
		// The Saltkin Mine's level: the old floor (60 m) lies 26 m under the new ground at its old mouth (the Spine's side
		// came out higher and even here, a 25-degree hillside), so its adit is driven in from the old mouth at the hillside's
		// own height there (the mean of the ground 6 m round it) and its rooms keep their places at that level
		// (ocean_content.mjs moves what stands in them by the same); its porch is a terrace of spoil tipped out in front.
		let f = c0.floor, adit = null;
		if (c0.kind === "adit") {
			const M0 = R.place(c0.mouth.dx, c0.mouth.dy);
			let z = 0;
			for (let k = 0; k < 8; k++) z += sampleH(M0[0] + 6 * Math.cos(k * Math.PI / 4), M0[1] + 6 * Math.sin(k * Math.PI / 4)) / 8;
			adit = { at: M0, z0: z, score: 0 };
			f = +z.toFixed(2);
		}
		const shapes = [], held = [];
		const halls = rooms.map((q, k) => ({ k: "hall", role: P.roles[k] || "hall", c: [q.X, q.Y, f], r: [q.r * 1.05, q.r * (0.82 + 0.1 * Rg())], yaw: Math.round(Rg() * 180), h }));
		shapes.push(...halls);
		// the ways between the rooms (none where two overlap: they open into each other), wandering a little
		for (let k = 1; k < rooms.length; k++) {
			const a = rooms[k - 1], b = rooms[k], L = Math.hypot(b.X - a.X, b.Y - a.Y);
			if (L < 0.85 * (a.r + b.r)) continue;
			const A = inWall(a, [b.X, b.Y]), B = inWall(b, [a.X, a.Y]), [ux, uy] = unit(A, B), off = (Rg() < 0.5 ? -1 : 1) * (1.5 + 2 * Rg());
			const M = [(A[0] + B[0]) / 2 - uy * off, (A[1] + B[1]) / 2 + ux * off], hw = c0.dry ? 2.2 : 2.6, th = c0.dry ? 4.0 : 4.6;
			shapes.push({ k: "tube", role: "way", p: [[...A, f, hw, th], [...M, f, hw, th], [...B, f, hw, th]] });
		}
		// the way in
		let mouth, dir;
		const Mold = R.place(c0.mouth.dx, c0.mouth.dy), near = rooms.reduce((m, q) => (Math.hypot(q.X - Mold[0], q.Y - Mold[1]) - q.r < Math.hypot(m.X - Mold[0], m.Y - Mold[1]) - m.r ? q : m), rooms[0]);
		const out = unit([near.X, near.Y], Mold), W0 = inWall(near, Mold), hwM = (c0.mouth.w || 6) / 2, thM = c0.mouth.h || 5;
		if (c0.kind === "adit") {
			// from the spot found at the face's foot, straight in to the first room
			const F = adit ? adit.at : Mold, o1 = unit([rooms[0].X, rooms[0].Y], F), W1 = inWall(rooms[0], F);
			shapes.push({ k: "tube", role: "entrance", p: [[F[0] + o1[0] * 3, F[1] + o1[1] * 3, f, hwM, thM], [...F, f, hwM, thM], [...W1, f, hwM, thM]] });
			out[0] = o1[0]; out[1] = o1[1];
			mouth = [F[0], F[1], f];
			// its porch: level at the floor 9 m out and 5 m either side, eased over 17 m out and 10 m to the sides (the spoil
			// tipped down the hillside in front, walkable off its edges)
			for (let j = Math.floor((F[1] - 30 + HALF) / STEP); j <= Math.ceil((F[1] + 30 + HALF) / STEP); j++) for (let i = Math.floor((F[0] - 30 + HALF) / STEP); i <= Math.ceil((F[0] + 30 + HALF) / STEP); i++) {
				const k = j * N + i, x = -HALF + i * STEP, y = -HALF + j * STEP, sAl = (x - F[0]) * out[0] + (y - F[1]) * out[1], lat = Math.abs(-(x - F[0]) * out[1] + (y - F[1]) * out[0]);
				if (sAl < -0.5) continue;
				const w = (1 - smooth(9, 26, sAl)) * (1 - smooth(5, 15, lat));
				if (w > 0) H[k] += (f - H[k]) * w;
			}
		} else if (c0.kind === "wall") {
			// out of the wall's foot onto the deep floor
			shapes.push({ k: "tube", role: "entrance", p: [[Mold[0] + out[0] * 3, Mold[1] + out[1] * 3, f, hwM, thM], [...Mold, f, hwM, thM], [...W0, f, hwM, thM]] });
			mouth = [Mold[0], Mold[1], f];
		} else if (c0.id === "sirens_hollow") {
			// at the sea's level, half drowned, in the headland's flank (the bench narrows every way below the ledge by its
			// depth: its widths allow for it)
			const zm = Math.min(-1.5, sampleH(...Mold));
			shapes.push({ k: "tube", role: "entrance", p: [[Mold[0] + out[0] * 3, Mold[1] + out[1] * 3, zm, hwM + 3, thM], [...Mold, zm, hwM + 3, thM], [...inWall(near, Mold, 0.7), zm, hwM + 3, thM]] });
			mouth = [Mold[0], Mold[1], zm];
		} else {
			const ramp = rampOut(Mold, f, out, 0.5, hwM, thM);
			shapes.push({ k: "tube", role: "entrance", p: [[...ramp.pts[ramp.pts.length - 1].slice(0, 2), ramp.open[2], hwM, thM], ...ramp.pts.slice(0, -1).reverse(), [...W0, f, hwM, thM]] });
			mouth = ramp.open;
		}
		dir = unit(mouth, [near.X, near.Y]);
		// Siren's Hollow's sea way, from the deep side up out of the sea floor (raised over by nothing: held out of the cover)
		if (c0.sea) {
			const S0 = R.place(c0.sea.dx, c0.sea.dy), o2 = unit([rooms[0].X, rooms[0].Y], S0), ramp = rampOut(S0, c0.sea.z, o2, 0.5, (c0.sea.w || 8) / 2 + 3, c0.sea.h || 6);
			held.push({ k: "tube", role: "seaway", p: [...ramp.pts.slice().reverse(), [...inWall(rooms[0], S0, 0.8), c0.sea.z, (c0.sea.w || 8) / 2 + 3, c0.sea.h || 6]] });
		}
		// Lazarus Deep's side passage: a chimney up from its middle chamber to a small chamber 20 m over the floor (the cache)
		if (Array.isArray(c0.side)) {
			const [sx, sy] = R.place(c0.side[0], c0.side[1]), zt = c0.side[2], m = rooms[1] || rooms[0], A = inWall(m, [sx, sy]), [ux, uy] = unit(A, [sx, sy]);
			shapes.push({ k: "tube", role: "chimney", p: [[...A, f, 1.8, 3.2], [(A[0] + sx) / 2, (A[1] + sy) / 2, (f + zt) / 2, 1.8, 3.2], [sx - ux * 2.5, sy - uy * 2.5, zt, 1.8, 3.2]] });
			shapes.push({ k: "hall", role: "pocket", c: [sx, sy, zt], r: [3.4, 2.8], yaw: Math.round(Math.atan2(uy, ux) * 180 / Math.PI), h: 3.6 });
		}
		// the cache's pocket: off a chamber, square to the way on, through a crawl (Siren's Hollow's a niche off its ledge)
		if (P.pocketOff !== undefined || c0.id === "sirens_hollow") {
			const q = rooms[P.pocketOff ?? 0], nx = rooms[(P.pocketOff ?? 0) + 1] || rooms[0];
			let [ux, uy] = nx === q ? [1, 0] : unit([q.X, q.Y], [nx.X, nx.Y]);
			if (c0.id === "sirens_hollow") { const a = Math.atan2(out[1], out[0]) + Math.PI / 2; ux = Math.cos(a); uy = Math.sin(a); }
			const side = Rg() < 0.5 ? 1 : -1, px = -uy * side, py = ux * side;
			const ledge = c0.id === "sirens_hollow", zp = ledge ? 4 : f, rr = ledge ? [1.65, 1.6] : [3.0, 2.4], d = q.r * 1.05 + (ledge ? 3.2 : 6.5);
			const C = [q.X + px * d, q.Y + py * d], A = [q.X + px * q.r * 0.8, q.Y + py * q.r * 0.8];
			shapes.push({ k: "tube", role: "crawl", p: [[...A, zp, 1.5, 2.9], [C[0] - px * 1.2, C[1] - py * 1.2, zp, 1.5, 2.9]] });
			shapes.push({ k: "hall", role: "pocket", c: [...C, zp], r: rr, yaw: Math.round(Math.atan2(py, px) * 180 / Math.PI), h: 2.6 });
		}
		const c = { kind: P.kind, id: P.id, biome: "ocean", name: c0.name.replace(/^the /, "The "), site: c0.id, theme: c0.id, seed, mouth: mouth.map(R2), dir, shapes, swim: !c0.dry };
		c.main = halls.reduce((m, q) => (q.r[0] * q.r[1] > m.r[0] * m.r[1] ? q : m), halls[0]);
		if (c0.id === "sirens_hollow") { c.bench = [+(4 - f).toFixed(2), 3]; c.room = undefined; }
		// the cover raised where it is thin (the ground it changes given its surfaces after)
		const xs = [], ys = [];
		for (const q of [...shapes, ...held]) { if (q.k === "tube") for (const p of q.p) { xs.push(p[0]); ys.push(p[1]); } else { xs.push(q.c[0]); ys.push(q.c[1]); } }
		const B0 = [Math.floor((Math.min(...xs) - 60 + HALF) / STEP), Math.ceil((Math.max(...xs) + 60 + HALF) / STEP), Math.floor((Math.min(...ys) - 60 + HALF) / STEP), Math.ceil((Math.max(...ys) + 60 + HALF) / STEP)];
		const before = new Map();
		for (let j = Math.max(1, B0[2]); j <= Math.min(N - 2, B0[3]); j++) for (let i = Math.max(1, B0[0]); i <= Math.min(N - 2, B0[1]); i++) before.set(j * N + i, H[j * N + i]);
		const raised = raiseCave(c, 1.5, null);
		c.shapes.push(...held);
		// (look round 4) Siren's Hollow's headland stood as a smooth dome over its great hall: its top flattened and its sea
		// sides steepened into cliffs (the raise brought most of the way to its top from 45 % of it), then laid in rock;
		// nothing within 16 m of the mouth or the sea way changed, nothing lowered.
		if (c0.id === "sirens_hollow") {
			const keep = [[c.mouth[0], c.mouth[1]], ...held.flatMap((q) => q.k === "tube" ? q.p.map((p) => [p[0], p[1]]) : [])];
			const keepAt = (x, y) => smooth(8, 22, Math.min(...keep.map((p) => Math.hypot(x - p[0], y - p[1]))));
			const ks = [];
			let top = 0;
			for (const [k, z0] of before) if (H[k] - z0 >= 0.25) top = Math.max(top, H[k] - z0);
			for (const [k, z0] of before) {
				const r = H[k] - z0;
				if (r < 0.25) continue;
				const x = -HALF + (k % N) * STEP, y = -HALF + Math.floor(k / N) * STEP, kp = keepAt(x, y);
				const mesa = top * smooth(0, 0.45, r / top) + 1.2 * fbm(x / 30, y / 30, 1941, 2);
				if (mesa > r) H[k] = z0 + r + (mesa - r) * kp;
				if (kp > 0.5) ks.push(k);
			}
			const rk = rockHeadland(ks, 1950);
			log(`Siren's Hollow's headland made a cliffed mesa (${ks.length} samples), rock over ${rk.n} (most ${rk.most.toFixed(1)} m)`);
		}
		// the Spouting Horn's vent: a shaft up out of the Blowhole Grotto's hall (its first room) through the knoll
		if (c0.id === "blowhole_grotto") {
			const q = rooms[0];
			c.shapes.push({ k: "shaft", role: "vent", under: halls[0].role, c: [q.X, q.Y], r: 1.4, z: [f + h - 1.5, sampleH(q.X, q.Y) + 3] });
		}
		let re = 0;
		for (const [k, z0] of before) {
			if (H[k] - z0 < 0.25) continue;
			const z = H[k];
			if (z < -1.5) continue;
			const sl = Math.hypot(H[k + 1] - H[k - 1], H[k + N] - H[k - N]) / (2 * STEP);
			S[k] = z < 1.4 ? SURF.o_wetrock : sl > 0.62 + 0.1 * fbm((k % N) / 6, Math.floor(k / N) / 6, 1612, 2) ? SURF.o_granite : SURF.o_terrace;
			re++;
		}
		CAVES.push(c);
		OC_CAVES[c0.id] = { land: c.id, floor: f, mouth: c.mouth, dir: c.dir.map((v) => +v.toFixed(4)), ...(c0.sea ? { sea: held[0].p[0].slice(0, 3).map(R2) } : {}) };
		log(`cave ${c.id} (${c0.name}): ${rooms.length} rooms at ${f} m, mouth at ${c.mouth.map((v) => v.toFixed(0)).join(", ")} (ground ${sampleH(c.mouth[0], c.mouth[1]).toFixed(1)})${adit ? `, its level ${f} m (was ${c0.floor})` : ""}, raised ${raised.toFixed(1)} m over ${re} samples`);
	}
	fs.mkdirSync(path.join(root, "Saved/RoundIsland"), { recursive: true });
	fs.writeFileSync(path.join(root, "Saved/RoundIsland/ocean_caves.json"), JSON.stringify(OC_CAVES, null, 1));
}
// The Gullery (slice 10, look round 3): a sea-bird crag belongs to a sea cliff, and it stood alone on the shelf's flat
// turf. It is set on the nearest real open-sea shore to its spot (the sea shelving away before it, the land up behind and
// on both sides: not the flats' channels, not a spit; clear of the other places and the caves' mouths), its front foot
// (SM_OceanGullCliff_A's origin) at the tide line facing the sea, and a headland raised behind it to its top (19 m): a
// rolling turf top falling back to the ground over 110 m inland and to its sides from 13 to 42 m out (steep: bare rock),
// the sea let in to its foot. Saved/RoundIsland/ocean_places.json gives ocean_content.mjs its spot.
{
	const O = OCM.OLD_OCEAN, g0 = O.sites.find((q) => q.id === "gullery"), places = {};
	if (g0) {
		const [sx, sy] = OCM.toRound([g0.x, g0.y]);
		const others = [...O.sites.filter((q) => q.id !== "gullery"), ...O.landmarks].map((q) => OCM.toRound([q.x, q.y]));
		const mouths = Object.values(OC_CAVES).map((c) => c.mouth);
		let best = null;
		for (let r = 0; r <= 1200 && !best; r += 6) {
			const n = r ? Math.max(8, Math.round(r / 4)) : 1;
			for (let k = 0; k < n; k++) {
				const a = k / n * 2 * Math.PI, x = sx + r * Math.cos(a), y = sy + r * Math.sin(a), z = sampleH(x, y);
				if (z < 0.3 || z > 2.5) continue;
				if (OWN[Math.round((y + HALF) / STEP) * N + Math.round((x + HALF) / STEP)] !== LAND_INDEX.ocean) continue;
				if (others.some(([ox, oy]) => Math.hypot(x - ox, y - oy) < 90) || mouths.some((m) => Math.hypot(x - m[0], y - m[1]) < 120)) continue;
				// facing the deepest water 30 and 80 m off; the open sea shelving away before it (1 m deep 30 m out, 2 m 60 m
				// out, 3 m 100 m out, 1 m 35 m to each side 50 m out: not an inlet or a channel through the flats, where it
				// stood until look round 5), the land up 1.2 m 30 m behind
				let d = null;
				for (let q = 0; q < 36; q++) { const b = q * Math.PI / 18, z2 = sampleH(x + 30 * Math.cos(b), y + 30 * Math.sin(b)) + sampleH(x + 80 * Math.cos(b), y + 80 * Math.sin(b)); if (!d || z2 < d.z) d = { b, z: z2 }; }
				const ux = Math.cos(d.b), uy = Math.sin(d.b), vx = -uy, vy = ux;
				if (sampleH(x + ux * 30, y + uy * 30) > -1 || sampleH(x + ux * 60, y + uy * 60) > -2 || sampleH(x + ux * 100, y + uy * 100) > -3 || sampleH(x - ux * 30, y - uy * 30) < 1.2) continue;
				if (sampleH(x + ux * 50 + vx * 35, y + uy * 50 + vy * 35) > -1 || sampleH(x + ux * 50 - vx * 35, y + uy * 50 - vy * 35) > -1) continue;
				if (sampleH(x + vx * 24 - ux * 14, y + vy * 24 - uy * 14) < 0.5 || sampleH(x - vx * 24 - ux * 14, y - vy * 24 - uy * 14) < 0.5) continue;
				if (!best || r < best.r) best = { x, y, ux, uy, vx, vy, r, zf: z };
			}
		}
		if (best) {
			const { x: gx, y: gy, ux, uy, vx, vy, zf } = best, TOP = 19, R = 130;
			let up = 0, down = 0;
			const raised = [];
			for (let j = Math.max(1, Math.floor((gy - R + HALF) / STEP)); j <= Math.min(N - 2, Math.ceil((gy + R + HALF) / STEP)); j++)
				for (let i = Math.max(1, Math.floor((gx - R + HALF) / STEP)); i <= Math.min(N - 2, Math.ceil((gx + R + HALF) / STEP)); i++) {
					const k = j * N + i, x = -HALF + i * STEP, y = -HALF + j * STEP, dx = x - gx, dy = y - gy;
					const u = dx * ux + dy * uy, v = dx * vx + dy * vy, av = Math.abs(v) + 6 * fbm(x / 30, y / 30, 1931, 2);
					if (u < -3) {
						// the headland: its top rolling, falling back inland; its sides steep from the crag's ends (13 m out:
						// its ends fall away from 8 m) so the crag is the promontory's face, not a cliff set in a broad mound;
						// the crag's own faces (0.8 to 6.8 m back) hide the step up behind its front
						const top = zf + TOP * (1 - smooth(25, 110, -u)) + 1.6 * fbm(x / 40, y / 40, 1932, 3);
						const w = (1 - smooth(10, 24, av)) * smooth(3, 7, -u), z = H[k] + (top - H[k]) * w;
						if (z > H[k] + 0.05) { H[k] = z; up++; raised.push(k); }
					} else {
						// the sea let in to its foot
						const w = smooth(0.5, 2.5, u) * (1 - smooth(14, 26, Math.abs(v))) * (1 - smooth(22, 36, u)), z = H[k] + (zf - 2.2 - H[k]) * w;
						if (z < H[k] - 0.05) { H[k] = z; down++; if (z > -1.5) S[k] = SURF.o_wetrock; }
					}
				}
			// (look round 4) its sides laid in rock (they stood as smooth dark slopes either side of the crag), not under the
			// crag's own body (its 26 m width, 10 m back from its foot)
			const rk = rockHeadland(raised.filter((k) => {
				const dx = -HALF + (k % N) * STEP - gx, dy = -HALF + Math.floor(k / N) * STEP - gy;
				return !(Math.abs(dx * vx + dy * vy) < 14 && dx * ux + dy * uy > -10);
			}), 1960);
			log(`gullery: its headland's sides in rock over ${rk.n} samples (most ${rk.most.toFixed(1)} m)`);
			// its ground once it stands (the slopes read with every neighbour raised): bare granite where steep, the land's
			// own cover behind it over its top, or turf (the shelf's flats it was raised from drew it a dark mound, the
			// urchin barrens' purple-grey a dark ramp)
			const bi = Math.round((gx - ux * 140 + HALF) / STEP), bj = Math.round((gy - uy * 140 + HALF) / STEP), back = S[bj * N + bi];
			const cover = back === SURF.o_road || back === SURF.o_wetsand || back === SURF.o_wetrock || back === SURF.o_pool || back === SURF.o_shelf || back === SURF.o_barren ? SURF.o_terrace : back;
			for (const k of raised) {
				const x = -HALF + (k % N) * STEP, y = -HALF + Math.floor(k / N) * STEP;
				const sl = Math.hypot(H[k + 1] - H[k - 1], H[k + N] - H[k - N]) / (2 * STEP);
				S[k] = sl > 0.62 + 0.1 * fbm(x / 22, y / 22, 1933, 2) ? SURF.o_granite : H[k] > zf + 2.5 ? cover : S[k];
			}
			const yaw = Math.round(Math.atan2(uy, ux) * 180 / Math.PI);
			places.gullery = { x: +gx.toFixed(1), y: +gy.toFixed(1), z: +sampleH(gx, gy).toFixed(2), yaw };
			log(`gullery: on the shore ${best.r} m from its spot, facing ${yaw}, a headland raised over ${up} samples (its top in surface ${cover}), the sea let in over ${down}`);
		} else log("gullery: NO SHORE within 1200 m of its spot");
	}
	fs.writeFileSync(path.join(root, "Saved/RoundIsland/ocean_places.json"), JSON.stringify(places, null, 1));
}
// (Ocean look round 5) The Mangrove Mouth stood on the dunes 1 m over the sea beside the Swamp's delta, its mangroves on
// dry sand: the ground round it (95 m, its edge wandering) laid down to a tidal mud flat, from 0.5 m under the sea's level
// to 0.4 m over it with creeks wandering through, in grey-brown silt (the Swamp's mud read black under the tide); only
// ever lowered (the roads are laid over it after).
{
	const m0 = OCM.OLD_OCEAN.sites.find((q) => q.id === "mangrove_mouth");
	if (m0) {
		const [mx, my] = OCM.toRound([m0.x, m0.y]), R = 100;
		let n = 0;
		for (let j = Math.floor((my - R - 30 + HALF) / STEP); j <= Math.ceil((my + R + 30 + HALF) / STEP); j++)
			for (let i = Math.floor((mx - R - 30 + HALF) / STEP); i <= Math.ceil((mx + R + 30 + HALF) / STEP); i++) {
				const k = j * N + i, x = -HALF + i * STEP, y = -HALF + j * STEP;
				const d = Math.hypot(x - mx, y - my) + 32 * fbm(x / 70, y / 70, 1971, 3) + 10 * fbm(x / 18, y / 18, 1974, 2);
				const w = 1 - smooth(R - 25, R + 20, d);
				if (w <= 0.01) continue;
				const creek = 1 - smooth(0.04, 0.14, Math.abs(fbm(x / 70, y / 70, 1972, 3)));
				const flat = SEA_LEVEL + 0.25 + 0.3 * fbm(x / 25, y / 25, 1973, 2) - 0.55 * creek;
				const z = H[k] + (flat - H[k]) * w;
				if (z >= H[k] - 0.02) continue;
				H[k] = z; n++;
				if (w > 0.5) S[k] = SURF.o_oyster;
			}
		log(`the Mangrove Mouth laid down to a tidal mud flat: ${n} samples`);
	}
}
// The Hollow Root (the forest's hidden sub-biome, slice 4): its fourteen rooms under the Eldest and the ways between
// them (forest.json "hollow" and its "hollow" routes) laid as one underground network like the caves: each room a
// chamber at its old depth under the ground where it maps (its old size, turned with the map), the ways passages along
// their routes, the door at the Eldest's foot the mouth. Every way kept walkable both ways: a stretch steeper than the
// caves' grade is eased by moving the floors after it (the Glowworm Chasm's 25 m drop is a slope down now, and the climb
// to the Heart Root comes up short of the clearing: it opens on its own skylight). The Hollow Root's actor dresses the
// rooms (AWRHollowRoot: its roofs and walls are this rock now). island.json caves "hollow", site "hollow_root".
{
	const D = JSON.parse(fs.readFileSync(path.join(root, "Data/forest.json"), "utf8"));
	const rooms = D.hollow || [], routes = (D.routes || []).filter((r) => r.kind === "hollow");
	const toR = (p) => FS.toRound("forest", p);
	const depthOld = (p, z) => FS.forestRawHeight(p) - z;
	const GR = 0.3;
	if (rooms.length && routes.length) {
		const way = routes.find((r) => r.id === "hollow_way") || routes[0];
		// the room at an old route point (its centre within 3 m)
		const roomAt = (p) => rooms.find((r) => Math.hypot(r.x - p[0], r.y - p[1]) < 3);
		const tubes = [], halls = new Map();
		// a room's radius toward a point (its ellipse, turned)
		const roomR = (q, toX, toY) => { const r = [Math.max(5, q.rm.hx * 0.75), Math.max(4.5, q.rm.hy * 0.75)], yaw = FS.yawToRound("forest", [q.rm.x, q.rm.y], q.rm.yaw || 0) * Math.PI / 180, a = Math.atan2(toY - q.Y, toX - q.X); return 1 / Math.hypot(Math.cos(a - yaw) / r[0], Math.sin(a - yaw) / r[1]); };
		const layRoute = (rt, z0) => {
			const P = rt.pts.map((p) => { const [X, Y] = toR([p[0], p[1]]); const rm = roomAt(p); return { X, Y, rm, z: sampleH(X, Y) - Math.max(rm ? 8 : 5, depthOld([p[0], p[1]], rm ? rm.z : p[2])) }; });
			if (z0 !== undefined) P[0].z = z0;
			else P[0].z = sampleH(P[0].X, P[0].Y) - 0.3;   // the door, at the ground
			// each stretch's climb from wall to wall (a passage meets a room's floor at its wall, 2.5 m in: a passage still
			// up off it there left a step), eased to the grade, the floors after it following
			const wallIn = (q, o) => (q.rm ? roomR(q, o.X, o.Y) + 2.5 : 0);
			// each point no higher than its cover allows under the lowest ground round it (a room its roof and 2.5 m of rock,
			// a passage 6 m), then the floors eased to the grade both ways, only ever down (the map's valleys cross the old
			// routes: kept at their old depth the ways ran out under a valley's floor and needed a hill 20 m high over them)
			const cap = [0];
			for (let i = 1; i < P.length; i++) { const L = Math.hypot(P[i].X - P[i - 1].X, P[i].Y - P[i - 1].Y); cap.push(GR * Math.max(1, L - wallIn(P[i - 1], P[i]) - wallIn(P[i], P[i - 1]))); }
			const lowGround = (q, r) => { let m = Infinity; for (let u = -r; u <= r; u += 4) for (let v = -r; v <= r; v += 4) if (u * u + v * v <= r * r) m = Math.min(m, sampleH(q.X + u, q.Y + v)); return m; };
			const U = P.map((q, i) => (i === 0 && z0 === undefined ? q.z : lowGround(q, q.rm ? Math.max(q.rm.hx, q.rm.hy) * 0.8 : 6) - (q.rm ? Math.min(12, Math.max(5, (q.rm.roof - q.rm.z) * 0.6)) + 2.5 : 6)));
			for (let i = 0; i < P.length; i++) P[i].z = Math.min(P[i].z, U[i]);
			for (let pass = 0; pass < 6; pass++) {
				for (let i = 1; i < P.length; i++) if (P[i].z > P[i - 1].z + cap[i]) P[i].z = P[i - 1].z + cap[i];
				for (let i = 1; i < P.length; i++) if (P[i].z < P[i - 1].z - cap[i]) { if (i - 1 === 0 && z0 === undefined) P[i].z = P[i - 1].z - cap[i]; else P[i - 1].z = P[i].z + cap[i]; }
				for (let i = P.length - 1; i > 0; i--) if (P[i - 1].z > P[i].z + cap[i] && !(i - 1 === 0)) P[i - 1].z = P[i].z + cap[i];
			}
			const pts = [];
			for (let i = 0; i < P.length; i++) {
				const q = P[i];
				pts.push([q.X, q.Y, q.z, 2.6, 3.6]);
				if (i + 1 < P.length) {
					const n = P[i + 1], L = Math.hypot(n.X - q.X, n.Y - q.Y), ux = (n.X - q.X) / L, uy = (n.Y - q.Y) / L, a = wallIn(q, n), b = wallIn(n, q);
					if (a > 0 && a < L) pts.push([q.X + ux * a, q.Y + uy * a, q.z, 2.6, 3.6]);
					if (b > 0 && L - b > a) pts.push([n.X - ux * b, n.Y - uy * b, n.z, 2.6, 3.6]);
				}
			}
			tubes.push({ k: "tube", role: rt.id === "hollow_way" ? "way" : "climb", p: pts });
			for (const q of P) if (q.rm && !halls.has(q.rm.id)) {
				const yaw = FS.yawToRound("forest", [q.rm.x, q.rm.y], q.rm.yaw || 0);
				halls.set(q.rm.id, { k: "hall", role: q.rm.id, c: [q.X, q.Y, q.z], r: [Math.max(5, q.rm.hx * 0.75), Math.max(4.5, q.rm.hy * 0.75)], yaw, h: Math.min(12, Math.max(5, (q.rm.roof - q.rm.z) * 0.6)) });
			}
			return P;
		};
		const W = layRoute(way);
		const last = W[W.length - 1];
		for (const rt of routes) if (rt !== way) layRoute(rt, last.z);
		const door = W[0], dx = W[1].X - door.X, dy = W[1].Y - door.Y, dl = Math.hypot(dx, dy) || 1;
		const c = { kind: "hollow", id: "hollow", biome: "forest", name: "The Hollow Root", site: "hollow_root", theme: "hollow_root", seed: 4211,
			mouth: [door.X, door.Y, tubes[0].p[0][2]], dir: [dx / dl, dy / dl], shapes: [...tubes, ...halls.values()] };
		c.main = halls.get("root_hall") || [...halls.values()][0];
		// The Heart Root opens on the clearing over it (nothing raised over it; a shaft of daylight down onto it, the
		// rubble of the fallen ground its cone): only its room's roof the ground's, not a hill.
		const heart = halls.get("heart_root");
		if (heart) c.shapes = c.shapes.filter((s) => s !== heart);
		if (process.env.HOLLOW_DEBUG) { const worst = coverNeeds(c, 7.5).map(([x, y, z]) => [x, y, z - sampleH(x, y)]).sort((p, q) => q[2] - p[2]).slice(0, 5); log("hollow cover short: " + worst.map((w) => w.map((v) => v.toFixed(0)).join("/")).join(" ")); }
		const raised = raiseCave(c, 2, null);
		if (heart) {
			c.shapes.push(heart);
			const g = sampleH(heart.c[0], heart.c[1]), top = heart.c[2] + heart.h * 0.85;
			if (g - top > 1.5) c.shapes.push({ k: "shaft", role: "skylight", under: heart.role, c: [heart.c[0], heart.c[1]], r: Math.min(heart.r[0], heart.r[1]) * 0.7, z: [top - 1.5, g + 3], talus: [heart.c[2], 1.6, Math.min(heart.r[0], heart.r[1]) * 0.9] });
		}
		const bad = checkCave(c);
		CAVES.push(c);
		log(`the Hollow Root: ${halls.size} rooms, ${tubes.length} ways, mouth at ${c.mouth.map((v) => v.toFixed(0)).join(", ")}, floors ${Math.min(...[...halls.values()].map((h) => h.c[2])).toFixed(0)}..${Math.max(...[...halls.values()].map((h) => h.c[2])).toFixed(0)} m, raised ${raised.toFixed(1)} m${bad.length ? `; NOT WALKABLE: ${bad.slice(0, 4).join("; ")}` : ""}`);
	}
}
// The Sinkroot (DC 2.4 #35, C5; slice 4): the forest's deepest cave, a hole where the roots pulled the ground apart. A
// shaft open to the sky with a ledge cut into its wall spiralling down to the floor (the caves' grade both ways: the old
// land's 0.85 turns), the fallen ground's rubble heaped in the middle of the floor; a nook at the ledge's foot, and toward
// the Iron Seam the cave proper (the deep chamber, the Mossmaul's den; a pocket off it) and from it the squeeze (F-S3: a
// stooping crawl) up into the Hollow Root's Iron Seam: one network with it (the land's caves are drawn as one rock). On
// the old continent it was 60 m deep; here the Iron Seam lies only ~15 m under the ground, and the squeeze can climb a
// 30 m run's worth, so the shaft is as deep as that lets it be (~25 m). AWRCave (theme sinkroot) stands on the floor:
// its site "sinkroot_cave"; the torn lip is the "sinkroot" site's (WRForestLook Sinkroot, at the shaft's middle).
{
	const D = JSON.parse(fs.readFileSync(path.join(root, "Data/forest.json"), "utf8"));
	const sk = D.sinkroot, hollow = CAVES.find((c) => c.id === "hollow");
	const iron = hollow && hollow.shapes.find((s) => s.k === "hall" && s.role === "iron_seam");
	if (sk && iron) {
		const [SX, SY] = FS.toRound("forest", [sk.x, sk.y]);
		const RS = 11, RL = RS + 2.2, GRADE = 0.45, SQ = 0.28;
		const ring = (r) => { let m = Infinity; for (let k = 0; k < 24; k++) m = Math.min(m, sampleH(SX + Math.cos(k * Math.PI / 12) * r, SY + Math.sin(k * Math.PI / 12) * r)); return m; };
		const g = ring(RL + 3);
		const ux0 = iron.c[0] - SX, uy0 = iron.c[1] - SY, dI = Math.hypot(ux0, uy0), ux = ux0 / dI, uy = uy0 / dI, px = -uy, py = ux;
		// the Iron Seam's radius toward the shaft (its ellipse, turned)
		const ya = iron.yaw * Math.PI / 180, aI = Math.atan2(-uy, -ux), rI = 1 / Math.hypot(Math.cos(aI - ya) / iron.r[0], Math.sin(aI - ya) / iron.r[1]);
		// the deep chamber toward the seam, its far wall where the squeeze leaves; the squeeze's run wall to wall
		const DR = [8, 6], dOff = Math.min(RS + 13, Math.max(RS + 6, dI - rI - 2.5 - DR[0] - 2.5 - 24));
		const run = dI - dOff - DR[0] - 2.5 - (rI + 2.5);
		const deepZ = iron.c[2] - SQ * Math.max(0, run), F = deepZ;   // (one floor: the chambers abut, a step between them was a ledge)
		const hall = { k: "hall", role: "hall", c: [SX, SY, F], r: [RS + 1.5, RS + 1.5], yaw: 0, h: 9 };
		const deep = { k: "hall", role: "deep", c: [SX + ux * dOff, SY + uy * dOff, deepZ], r: DR, yaw: Math.atan2(uy, ux) * 180 / Math.PI, h: 6 };
		const pk = [deep.c[0] + px * (DR[1] + 4.5), deep.c[1] + py * (DR[1] + 4.5), deepZ];
		const pocket = { k: "hall", role: "pocket", c: pk, r: [3.5, 3], yaw: deep.yaw + 90, h: 3.6 };
		// the ledge: from the lip, down the wall, ending at the floor round from the deep chamber
		const aE = Math.atan2(uy, ux) + 0.75 * Math.PI;
		const lip = (a) => sampleH(SX + Math.cos(a) * RL, SY + Math.sin(a) * RL) - 0.3;
		let turns = 0.6;
		for (let k = 0; k < 6; k++) turns = (lip(aE - turns * 2 * Math.PI) - F) / (GRADE * 2 * Math.PI * RL);
		const aS = aE - turns * 2 * Math.PI, z0 = lip(aS), n = Math.max(8, Math.ceil(turns * 36));
		const ledge = { k: "tube", role: "ledge", p: [] };
		for (let i = 0; i <= n; i++) { const t = i / n, a = aS + (aE - aS) * t; ledge.p.push([SX + Math.cos(a) * RL, SY + Math.sin(a) * RL, z0 + (F - z0) * t, 2.6, 3.8]); }
		// (on to the floor's middle from the ledge's foot)
		ledge.p.push([SX + Math.cos(aE) * (RS - 3), SY + Math.sin(aE) * (RS - 3), F, 2.6, 3.8]);
		// (the nook round past the ledge's foot: over it, the ledge still a metre up came out over the nook's floor, a step)
		const aN = aE + 0.9, entry = { k: "hall", role: "entry", c: [SX + Math.cos(aN) * (RS + 1), SY + Math.sin(aN) * (RS + 1), F], r: [5, 4], yaw: aN * 180 / Math.PI + 90, h: 5 };
		const way = { k: "tube", role: "way", p: [[SX + ux * (RS - 3), SY + uy * (RS - 3), F, 2.6, 3.6], [SX + ux * (RS + 4), SY + uy * (RS + 4), F, 2.6, 3.6], [deep.c[0], deep.c[1], deepZ, 2.6, 3.6]] };
		const nook = { k: "tube", role: "nook", p: [[...deep.c, 1.8, 3], [...pk, 1.8, 3]] };
		// the squeeze: a stooping crawl, bending a little, climbing to the seam's floor (1.5 x 3 m like the other caves'
		// squeezes: at 1.4 x 2.5 the rock's 0.6 m cells left 1.7 m in places, under a survivor's height)
		const sq = { k: "tube", role: "squeeze", p: [] };
		const s0 = dOff + DR[0] + 2.5, s1 = dI - rI - 2.5;
		sq.p.push([deep.c[0], deep.c[1], deepZ, 1.5, 3]);
		for (let i = 0; i <= 4; i++) {
			const t = i / 4, s = s0 + (s1 - s0) * t, w = Math.sin(t * Math.PI) * 3.5 * (i % 2 ? 1 : -0.6);
			sq.p.push([SX + ux * s + px * w, SY + uy * s + py * w, deepZ + (iron.c[2] - deepZ) * t, 1.5, 3]);
		}
		sq.p.push([iron.c[0], iron.c[1], iron.c[2], 1.5, 3]);
		const shaft = { k: "shaft", role: "sink", c: [SX, SY], r: RS, z: [F + 2, Math.max(g, ring(RS)) + 3], talus: [F, 1.8, RS * 0.7] };
		const c = { kind: "sinkroot", id: "forest_sinkroot", biome: "forest", name: "The Sinkroot", site: "sinkroot_cave", theme: "sinkroot", seed: 5113,
			mouth: ledge.p[0].slice(0, 3), dir: (() => { const [a, b] = ledge.p; const l = Math.hypot(b[0] - a[0], b[1] - a[1]); return [(b[0] - a[0]) / l, (b[1] - a[1]) / l]; })(),
			shapes: [shaft, hall, entry, deep, pocket, ledge, way, nook, sq] };
		c.main = hall;
		const short = caveDeficit({ ...c, shapes: [deep, pocket, nook, sq] }, 2);
		const bad = checkCave(c);
		CAVES.push(c);
		log(`the Sinkroot: ${(g - F).toFixed(1)} m deep (rim ${g.toFixed(1)}, floor ${F.toFixed(1)}), ledge ${turns.toFixed(2)} turns, deep chamber ${dOff.toFixed(0)} m off, squeeze ${run.toFixed(0)} m to the Iron Seam (${iron.c[2].toFixed(1)}), cover short ${short.toFixed(1)} m${bad.length ? `; NOT WALKABLE: ${bad.slice(0, 4).join("; ")}` : ""}`);
	}
}
// The places kit's small pingos (WRIslandPlacesKit SmallPingo: on the Old Island a stack of snow discs; here the ground
// itself, the kit adding only its cracked blue top), their size by the kit's variant; raised after the roads' passes,
// which would flatten them to a third near a road.
{
	let n = 0;
	for (const kp of FFL.kit.filter((k) => k.kind === "small_pingo")) {
		const sc = 1 + 0.25 * (kp.v % 3), p = { at: kp.at, r: 16 * sc, h: 5.5 * sc, cr: 3 * sc, cd: 1.2 * sc };
		for (let j = Math.floor((p.at[1] - p.r + HALF) / STEP); j <= Math.ceil((p.at[1] + p.r + HALF) / STEP); j++) for (let i = Math.floor((p.at[0] - p.r + HALF) / STEP); i <= Math.ceil((p.at[0] + p.r + HALF) / STEP); i++) {
			if (i < 0 || j < 0 || i >= N || j >= N) continue;
			H[j * N + i] += pingoH(p, -HALF + i * STEP, -HALF + j * STEP);
		}
		n++;
	}
	log(`kit pingos raised: ${n}`);
}
// Shelves for the places the eased walls left on 40-degree slopes (the old ground's level spots and flattened squares,
// moved and eased): the Wasteland's Ash-cast Cage (L7) and its watchers (S30), its plinth a 12 m drum out of the slope;
// the Hollow Fort (L5) and its war rack (S29) on their ridge; the Graveyard's Root-split Tombs
// (H12). Each levelled at its ground's mean over the flat (cut into the slope above, filled below), eased out; and cut
// again at that level after the second talus (it filled the cage's shelf back in from its cut face, 16 m at 18 m out;
// held fixed through it instead, the eased slope above stood over the shelf's edge in an 80-degree step).
// The tombs sit on a 30-degree flank: levelled at the mean, the fill stood out below as a 10 m drum with steep sides, so
// their shelf is set into the slope (4 m under the mean: a terrace, cut above, little fill) and eased out over 22 m.
// [x, y, flat radius, ease, set down by (m)]
const SHELVES = [[-2483.7, 1733.4, 26, 30], [-2640, 1959, 34, 22], [-142.2, 2738.8, 12, 22, 4]];
const SHELF_Z = SHELVES.map(([px, py, pr, , down = 0]) => { let z = 0, c = 0; for (let a = 0; a < 360; a += 20) for (let r = 0; r <= pr; r += 4) { z += sampleH(px + r * Math.cos(a * RAD), py + r * Math.sin(a * RAD)); c++; } return z / c - down; });
function cutShelves(label) { SHELVES.forEach(([px, py, pr, pe], n) => {
	const R = pr + pe, z0 = SHELF_Z[n];
	let moved = 0;
	for (let j = Math.floor((py - R + HALF) / STEP); j <= Math.ceil((py + R + HALF) / STEP); j++) for (let i = Math.floor((px - R + HALF) / STEP); i <= Math.ceil((px + R + HALF) / STEP); i++) {
		if (i < 0 || j < 0 || i >= N || j >= N) continue;
		const k = j * N + i, d = Math.hypot(-HALF + i * STEP - px, -HALF + j * STEP - py);
		if (d >= R) continue;
		const was = H[k];
		H[k] = lerp(H[k], z0, 1 - smooth(pr, R, d));
		moved = Math.max(moved, Math.abs(H[k] - was));
	}
	log(`a shelf at ${px},${py} (${label}): level ${z0.toFixed(1)} m, the ground moved up to ${moved.toFixed(1)} m`);
}); }
cutShelves("its places");
// The hidden tubes under ridges of their own (a lava tube's roof; an esker over the ice tunnel): the corridor's floor is
// the ground as it was (|d| < TUBE.core), the ridge rises over its boulder walls (AWRHiddenTube: 7.6 m deep on a map with
// lands, their tops 6.3 m up) to TUBE.top and falls away to its foot, so from outside it reads as a ridge with the roof
// slabs as its rocky crest, not a wall on the snow. It opens at both mouths (the flanks run on past the end, tapering)
// and its rooms are underground halls off the corridor's left (a passage going down from a doorway in its wall, sited as
// the caves are: round_ground.mjs caves, id <tube>_r<room>), the ridge's flank raised over them where it isn't high
// enough.
{
	const TUBE = { h: 6.6, core: 7.5, top: 9.5, foot: 34, end: 24 };
	const WORLD_ROWS = JSON.parse(fs.readFileSync(path.join(root, "Data/world.json"), "utf8")).hidden || [];
	for (const tube of FFL.hidden || []) {
		const pts = tube.route, row = WORLD_ROWS.find((q) => q.id === tube.id) || {};
		const segs = pts.slice(1).map((b, s) => { const a = pts[s], L = Math.hypot(b[0] - a[0], b[1] - a[1]); return { a, L, ux: (b[0] - a[0]) / L, uy: (b[1] - a[1]) / L }; });
		const rooms = (row.rooms || []).map((r) => {
			const i = Math.max(0, Math.min(pts.length - 1, r.at | 0)), p0 = pts[Math.max(i - 1, 0)], p1 = pts[Math.min(i + 1, pts.length - 1)];
			const l = Math.hypot(p1[0] - p0[0], p1[1] - p0[1]);
			return { c: pts[i], ax: (p1[0] - p0[0]) / l, ay: (p1[1] - p0[1]) / l };
		});
		const xs = pts.map((p) => p[0]), ys = pts.map((p) => p[1]), M = TUBE.foot + 12 + TUBE.end;
		let raised = 0, peak = 0;
		for (let j = Math.floor((Math.min(...ys) - M + HALF) / STEP); j <= Math.ceil((Math.max(...ys) + M + HALF) / STEP); j++) for (let i = Math.floor((Math.min(...xs) - M + HALF) / STEP); i <= Math.ceil((Math.max(...xs) + M + HALF) / STEP); i++) {
			if (i < 0 || j < 0 || i >= N || j >= N) continue;
			const x = -HALF + i * STEP, y = -HALF + j * STEP, k = j * N + i;
			// The nearest point of the route: the across distance, and how far past an end (the mouths' approaches).
			let best = Infinity, d = 0, beyond = 0;
			segs.forEach((g, s) => {
				const t = (x - g.a[0]) * g.ux + (y - g.a[1]) * g.uy, across = -(x - g.a[0]) * g.uy + (y - g.a[1]) * g.ux;
				const past = s === 0 && t < 0 ? -t : s === segs.length - 1 && t > g.L ? t - g.L : 0;
				const tc = Math.max(0, Math.min(g.L, t)), dist = past > 0 ? Math.abs(across) : Math.hypot(x - g.a[0] - g.ux * tc, y - g.a[1] - g.uy * tc);
				if (dist + past < best) { best = dist + past; d = dist; beyond = past; }
			});
			const foot = TUBE.foot + 8 * fbm(x / 90, y / 90, 1068 + 61, 2);
			let h = TUBE.h * (1 + 0.15 * fbm(x / 70, y / 70, 1068 + 62, 2)) * smooth(TUBE.core, TUBE.top, d) * (1 - smooth(TUBE.top + 1, foot, d)) * (1 - smooth(0, TUBE.end, beyond));
			if (h <= 0.01) continue;
			H[k] += h;
			raised++;
			peak = Math.max(peak, h);
		}
		// A road crossing the ridge would be cut through it later (the roads' pass): say so.
		let road = Infinity;
		for (const rd of roads) for (let s = 1; s < rd.pts.length; s++) { const [ax, ay] = rd.pts[s - 1], [bx, by] = rd.pts[s], L = Math.hypot(bx - ax, by - ay); for (let t = 0; t <= L; t += 5) { const x = ax + (bx - ax) * t / L, y = ay + (by - ay) * t / L; for (const g of segs) { const u = Math.max(0, Math.min(g.L, (x - g.a[0]) * g.ux + (y - g.a[1]) * g.uy)); road = Math.min(road, Math.hypot(x - g.a[0] - g.ux * u, y - g.a[1] - g.uy * u)); } } }
		log(`tube ridge ${tube.id}: ${raised} samples raised (peak ${peak.toFixed(1)} m), nearest road ${road.toFixed(0)} m${road < TUBE.foot + 20 ? " -- THE ROAD CUTS THE RIDGE" : ""}`);
		// The rooms: a passage from the corridor's middle through a doorway in its left wall (AWRHiddenTube leaves the wall
		// out there under a lintel), winding down into the room, and a crawl from it to a pocket (the room's cache).
		rooms.forEach((r, n) => {
			const dx = r.ay, dy = -r.ax, z0 = sampleH(r.c[0], r.c[1]);
			const routeDist = (x, y) => { let d = Infinity; for (let q = 1; q < pts.length; q++) { const [ax, ay] = pts[q - 1], [bx, by] = pts[q], ex = bx - ax, ey = by - ay, t = Math.max(0, Math.min(1, ((x - ax) * ex + (y - ay) * ey) / (ex * ex + ey * ey))); d = Math.min(d, Math.hypot(x - ax - ex * t, y - ay - ey * t)); } return d; };
			const ok = (x, y, rad) => routeDist(x, y) > rad + 9 && sampleH(x, y) > 4 && clearOfCaves(x, y, rad);
			let c = null, sd = 0;
			for (; sd < 8 && !c; sd++) c = layoutCave({ kind: "room", mouth: [r.c[0], r.c[1], z0], dir: [dx, dy], seed: 104729 + 977 * n + 13 * sd + (tube.id.length * 7), H: sampleH, ok });
			if (!c) { log(`  room ${tube.id}_r${n}: NO LAYOUT`); return; }
			Object.assign(c, { id: `${tube.id}_r${n}`, biome: tube.land, name: (row.rooms[n] || {}).name || "", room: { tube: tube.id, index: n }, seed: 104729 + 977 * n + 13 * (sd - 1) + (tube.id.length * 7) });
			const raised = raiseCave(c, 8, { pts, r: 7.5 }), left = caveDeficit(c, 8);
			CAVES.push(c);
			log(`  room ${c.id} (${c.name}): raised ${raised.toFixed(1)} m${left > 0.05 ? ` -- STILL ${left.toFixed(1)} M SHORT` : ""}`);
		});
	}
}
log("pads done");
probe("pads");

// ---- 5. the roads: each one's grade smoothed along it (never steeper than ROAD_GRADE), the ground flattened to it --
const roadInfo = [];
for (const rd of roads) {
	// Dense points along the road, the ground's height under each, smoothed over 160 m, then held to the grade both ways.
	const dense = [];
	for (let s = 1; s < rd.pts.length; s++) {
		const [ax, ay] = rd.pts[s - 1], [bx, by] = rd.pts[s], L = Math.hypot(bx - ax, by - ay), n = Math.max(1, Math.ceil(L / 8));
		for (let q = s === 1 ? 0 : 1; q <= n; q++) dense.push([ax + (bx - ax) * q / n, ay + (by - ay) * q / n]);
	}
	const raw = dense.map(([x, y]) => sampleH(x, y));
	const at = [0]; for (let q = 1; q < dense.length; q++) at.push(at[q - 1] + Math.hypot(dense[q][0] - dense[q - 1][0], dense[q][1] - dense[q - 1][1]));
	// (the Storm peaks' road climbs as a mountain road, its land's own ways did)
	// (and the Graveyard's over Rootgrave's pass and down the Downs: GR_PASS)
	const grade = rd.id === "storm_peaks" || rd.id === "graveyard" ? 0.16 : ROAD_GRADE;
	const sm = raw.map((_, q) => { let s2 = 0, w = 0; for (let o = q; o >= 0 && at[q] - at[o] < 80; o--) { s2 += raw[o]; w++; } for (let o = q + 1; o < raw.length && at[o] - at[q] < 80; o++) { s2 += raw[o]; w++; } return s2 / w; });
	// The road ends where it must: a land's road on its crossroads' pad; a main road starts there and ends on the
	// city's top at its gate. Each end eased in over the last few hundred metres, then held there.
	const last = sm.length - 1, ease = (from, to, q) => smooth(from, to, at[q]);
	const pinEnd = (level, over) => { const d = level - sm[last]; for (let q = 0; q <= last; q++) sm[q] += d * ease(at[last] - over, at[last], q); };
	const pinStart = (level, over) => { const d = level - sm[0]; for (let q = 0; q <= last; q++) sm[q] += d * (1 - ease(0, over, q)); };
	if (rd.main) { pinStart(crossLevels[rd.trunk], 250); pinEnd(CITY_TOP, 250); } else pinEnd(crossLevels[rd.trunk], 300);
	// A land's road leaves its middle camp at the camp's own level (held flat over the camp, then eased up).
	const campLevel = rd.main ? null : campLevelAt(rd.pts[0]);
	if (campLevel !== null) { pinStart(campLevel, 160); for (let q = 0; q <= last && at[q] < 34; q++) sm[q] = campLevel; }
	const ends = [sm[0], sm[last]];
	for (let q = 1; q < sm.length; q++) sm[q] = Math.min(sm[q], sm[q - 1] + grade * (at[q] - at[q - 1]));
	for (let q = sm.length - 2; q >= 0; q--) sm[q] = Math.min(sm[q], sm[q + 1] + grade * (at[q + 1] - at[q]));
	for (let q = 0; q < sm.length; q++) sm[q] = Math.max(sm[q], 1.2);
	if (rd.main || campLevel !== null) sm[0] = ends[0];
	sm[last] = ends[1];
	// (how deep it cuts and how high it banks, worst along its middle, and where: a road run over a ridge shows here)
	let cut = 0, cutAt = 0, fill = 0;
	for (let q = 0; q < sm.length; q++) { if (raw[q] - sm[q] > cut) { cut = raw[q] - sm[q]; cutAt = q; } fill = Math.max(fill, sm[q] - raw[q]); }
	roadInfo.push({ ...rd, cut, cutAt: dense[cutAt], fill, dense, grade: sm, at, length: at[at.length - 1], climb: sm.reduce((m, v, q) => q ? Math.max(m, Math.abs(v - sm[q - 1]) / Math.max(1e-6, at[q] - at[q - 1])) : 0, 0) });
}
// (slices 8-9: the Graveyard's and the Wasteland's roads reach further and fade out over their last 50 m: on the
// Graveyard's plateau its bank held the talus's slopes down for 94 m and stopped, a 15-20 m cliff along a straight line)
const ROAD_FADE = new Set(["graveyard", "wasteland", "ocean"]), ROAD_REACH = (rd) => ROAD_FADE.has(rd.id) ? 160 : 90;
const ROAD_BED = new Uint8Array(N * N);
{
	const D = new Float32Array(N * N).fill(1e9), A = new Float32Array(N * N), WHO = new Int16Array(N * N).fill(-1);
	roadInfo.forEach((rd, n) => {
		// Each road's own pass so a sample takes the nearest road's grade.
		for (let s = 1; s < rd.dense.length; s++) {
			const [ax, ay] = rd.dense[s - 1], [bx, by] = rd.dense[s], L = Math.hypot(bx - ax, by - ay) || 1e-6, reach = rd.half + ROAD_REACH(rd);
			const i0 = Math.max(0, Math.floor((Math.min(ax, bx) - reach + HALF) / STEP)), i1 = Math.min(N - 1, Math.ceil((Math.max(ax, bx) + reach + HALF) / STEP));
			const j0 = Math.max(0, Math.floor((Math.min(ay, by) - reach + HALF) / STEP)), j1 = Math.min(N - 1, Math.ceil((Math.max(ay, by) + reach + HALF) / STEP));
			for (let j = j0; j <= j1; j++) for (let i = i0; i <= i1; i++) {
				const x = -HALF + i * STEP, y = -HALF + j * STEP, t = Math.min(1, Math.max(0, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / (L * L)));
				const d = Math.hypot(x - (ax + t * (bx - ax)), y - (ay + t * (by - ay))), k = j * N + i;
				if (d < reach && d - rd.half < D[k] - (WHO[k] >= 0 ? roadInfo[WHO[k]].half : 0)) { D[k] = d; A[k] = lerp(rd.grade[s - 1], rd.grade[s], t); WHO[k] = n; }
			}
		}
	});
	const SNOWY = new Set([SURF.snow, SURF.snow_forest, SURF.glacier, SURF.snow_crack, SURF.ice, SURF.crevasse, SURF.lake_ice]);
	for (let k = 0; k < N * N; k++) {
		if (WHO[k] < 0) continue;
		// The road's bed at its grade; beside it the ground held within CUT_SLOPE of it (cuttings and banks, not walls).
		const rd = roadInfo[WHO[k]], d = D[k], s = Math.max(0, d - rd.half) * CUT_SLOPE, h0 = H[k];
		H[k] = lerp(A[k], Math.min(Math.max(H[k], A[k] - s), A[k] + s), smooth(rd.half, rd.half + 6, d));
		if (ROAD_FADE.has(rd.id)) H[k] = lerp(H[k], h0, smooth(rd.half + ROAD_REACH(rd) - 50, rd.half + ROAD_REACH(rd), d));
		if (d < rd.half + 8) ROAD_BED[k] = 1;
		// Over the Tundra's snow and ice the road is packed snow (a gravel road's dark band on the snow showed every 4 m
		// step of its edge); where it reaches the meadow's grass it's the land's road again.
		// (round 9: the main roads read 12 m of gravel, twice a cart's width: their worn track down the middle is
		// ROAD_TRACK of the bed, grass and trodden soil the rest, the bed's width and grade unchanged)
		if (d < rd.half && Math.hypot(-HALF + (k % N) * STEP, -HALF + Math.floor(k / N) * STEP) >= CITY_FLAT) S[k] = SNOWY.has(S[k]) || S[k] === SURF.snow_road ? SURF.snow_road : rd.main && d > rd.half * ROAD_TRACK ? SURF.verge : rd.main ? SURF.main_road : SURF.road;
	}
	log("roads done");
	// (Ocean look round 6) on the Ocean's sand a road is its pale trodden track (the Ocean's own pass makes the first ones
	// so, but a road laid here after, the Inlet camp's path, drew the island's dark gravel class: a jagged dark band
	// zigzagging over the white sand): where some of the ground 8-12 m round it is sand
	{
		const SANDY = new Set([SURF.sand, SURF.dune, SURF.o_wetsand, SURF.o_shallows, SURF.o_shelf]);
		let n = 0;
		for (let j = 3; j < N - 3; j++) for (let i = 3; i < N - 3; i++) {
			const k = j * N + i;
			if (OWN[k] !== LAND_INDEX.ocean || S[k] !== SURF.road) continue;
			let sandy = 0;
			for (const [di, dj] of [[3, 0], [-3, 0], [0, 3], [0, -3], [2, 2], [-2, 2], [2, -2], [-2, -2]]) if (SANDY.has(S[k + dj * N + di])) sandy++;
			if (sandy >= 2) { S[k] = SURF.o_road; n++; }
		}
		log(`the Ocean's roads over sand a pale track: ${n} samples`);
	}
}
// (the walls eased again where the roads' banks, the pass's notch and ramp left them steeper than the talus, the beds kept)
// (the hidden ground and every land cave's rooms and passages, 15 m round, held too: the caves were laid on the first
// talus's ground, their cover raised over them)
for (let k = 0; k < N * N; k++) if (S[k] === 255) ROAD_BED[k] = 1;
for (const c of CAVES) for (const q of c.shapes) {
	const pts = q.k === "tube" ? q.p.map((p) => [p[0], p[1], p[3]]) : [[q.c[0], q.c[1], Array.isArray(q.r) ? q.r[0] : q.r]];
	for (const [px, py, pr] of pts) {
		const R = (pr || 4) + 15;
		for (let j = Math.max(0, Math.floor((py - R + HALF) / STEP)); j <= Math.min(N - 1, Math.ceil((py + R + HALF) / STEP)); j++) for (let i = Math.max(0, Math.floor((px - R + HALF) / STEP)); i <= Math.min(N - 1, Math.ceil((px + R + HALF) / STEP)); i++)
			if (Math.hypot(-HALF + i * STEP - px, -HALF + j * STEP - py) < R) ROAD_BED[j * N + i] = 1;
	}
}
easeWalls("after the roads", ROAD_BED);
cutShelves("after the talus");

// (Graveyard and Wasteland look round 2: the eased faces came out 42-degree planes, the Downs' tops cones, the Spine's
// face a dam's: smooth brown ramps from every side, as the Storm's faces were before its rock.) Their steep ground given
// rock the same way: taken from a point wandered up to 10 m (the crests and feet run jagged in buttresses and gullies),
// laid in beds 6-10 m thick whose heights wander (ledges that break off within tens of metres), roughened, with low spurs.
// None of it within 6 m of a road's bed, a cave, the hidden ground, or the lands' places, camps and fields, and eased in
// over 28 m more, so all of those still stand where they stood.
// (Ocean look round 5: the Ocean's steep ground too, the Spine's face, Saltgate's gap, the Sluiceway's banks and the
// terraces' risers, which stood as smooth striped slopes beside the Graveyard's rock; its places, caves and headlands
// kept. Its crests are not rounded: that is the chalk's.)
{
	const LT = new Uint8Array(LANDS.length); LT[LAND_INDEX.graveyard] = LT[LAND_INDEX.wasteland] = LT[LAND_INDEX.ocean] = 1;
	const LR = new Uint8Array(LANDS.length); LR[LAND_INDEX.graveyard] = LR[LAND_INDEX.wasteland] = 1;
	const TL = (k) => LT[OWN[k]] || (NBR[k] >= 0 && LT[NBR[k]]);
	let i0 = N, i1 = -1, j0 = N, j1 = -1;
	for (let k = 0; k < N * N; k++) if (TL(k)) { const i = k % N, j = (k - i) / N; if (i < i0) i0 = i; if (i > i1) i1 = i; if (j < j0) j0 = j; if (j > j1) j1 = j; }
	const W = i1 - i0 + 1, Hh = j1 - j0 + 1, dist = new Float32Array(W * Hh).fill(1e9);
	const seed = (x, y, r) => {
		for (let j = Math.max(j0, Math.floor((y - r + HALF) / STEP)); j <= Math.min(j1, Math.ceil((y + r + HALF) / STEP)); j++) for (let i = Math.max(i0, Math.floor((x - r + HALF) / STEP)); i <= Math.min(i1, Math.ceil((x + r + HALF) / STEP)); i++)
			if (Math.hypot(-HALF + i * STEP - x, -HALF + j * STEP - y) < r) dist[(j - j0) * W + (i - i0)] = 0;
	};
	// (and the other lands' ground: the rock eases out toward the two lands' outer borders as toward a road, else it stopped
	// there in a step up to 16 m high)
	for (let j = j0; j <= j1; j++) for (let i = i0; i <= i1; i++) if (ROAD_BED[j * N + i] || !TL(j * N + i)) dist[(j - j0) * W + (i - i0)] = 0;
	// (the lands' content as the last chain made it: its places don't move with the ground, only their heights)
	const readJ = (f) => { try { return JSON.parse(fs.readFileSync(path.join(root, f), "utf8")); } catch { return null; } };
	const GJ = readJ("Data/wildreach_graveyard.json"), WJ = readJ("Data/wildreach_wasteland.json"), OJ = readJ("Data/wildreach_ocean.json");
	if (GJ) {
		for (const s of GJ.sites || []) seed(s.x, s.y, s.landmark ? 70 : 40);
		for (const s of GJ.kit || []) seed(s.x, s.y, 16);
		for (const c of GJ.camps || []) seed(c.x, c.y, 30);
		for (const c of GJ.crypts || []) seed(c.x, c.y, 20);
		for (const f of GJ.fields || []) seed(f.x, f.y, Math.hypot(f.hu || 30, f.hv || 30) + 8);
		for (const p of GJ.stair || []) seed(p[0], p[1], 10);
		for (const r of GJ.roads || []) for (const p of r.pts) seed(p[0], p[1], (r.w || 5) / 2 + 3);
		if (GJ.pond) seed(GJ.pond.x, GJ.pond.y, Math.max(GJ.pond.rx, GJ.pond.ry) + 10);
		for (const w of GJ.walls || []) for (const p of w.pts) seed(p[0], p[1], 6);
	}
	if (WJ) {
		for (const p of WJ.pois || []) seed(p.at[0], p.at[1], p.landmark ? 60 : 30);
		for (const c of WJ.camps || []) seed(c.x, c.y, 30);
		for (const f of WJ.features || []) if (Array.isArray(f.at)) seed(f.at[0], f.at[1], (f.r || 30) + (f.kind === "hole" ? 40 : 10));
		for (const r of (WJ.rifts && WJ.rifts.list) || []) seed(r.at[0], r.at[1], (r.zone || 25) + 5);
		for (const c of WJ.crust || []) seed(c.at[0], c.at[1], (c.r || 8) + 4);
	}
	if (OJ) {
		for (const q of OJ.sites || []) seed(q.x, q.y, 45);
		for (const q of OJ.landmarks || []) seed(q.x, q.y, q.size ? q.size / 2 + 40 : 70);
		for (const q of OJ.kit || []) seed(q.x, q.y, 16);
		for (const q of OJ.spots || []) seed(q.x, q.y, 10);
		for (const p of OJ.road || []) seed(p[0], p[1], 8);
	}
	// (the Ocean's land caves whole, and its headlands: shaped and laid in rock by their own passes)
	for (const c of CAVES) if (c.biome === "ocean") {
		seed(c.mouth[0], c.mouth[1], 30);
		for (const q of c.shapes) if (q.k === "tube") for (const p of q.p) seed(p[0], p[1], 18); else if (q.c) seed(q.c[0], q.c[1], (Array.isArray(q.r) ? Math.max(...q.r) : q.r || 10) + 30);
	}
	{ const g = (() => { try { return JSON.parse(fs.readFileSync(path.join(root, "Saved/RoundIsland/ocean_places.json"), "utf8")).gullery; } catch { return null; } })(); if (g) seed(g.x, g.y, 150); }
	// (two-pass chamfer distance, metres)
	const D1 = STEP, D2 = STEP * Math.SQRT2;
	for (let j = 0; j < Hh; j++) for (let i = 0; i < W; i++) {
		const k = j * W + i; let d = dist[k];
		if (i > 0) d = Math.min(d, dist[k - 1] + D1);
		if (j > 0) { d = Math.min(d, dist[k - W] + D1); if (i > 0) d = Math.min(d, dist[k - W - 1] + D2); if (i < W - 1) d = Math.min(d, dist[k - W + 1] + D2); }
		dist[k] = d;
	}
	for (let j = Hh - 1; j >= 0; j--) for (let i = W - 1; i >= 0; i--) {
		const k = j * W + i; let d = dist[k];
		if (i < W - 1) d = Math.min(d, dist[k + 1] + D1);
		if (j < Hh - 1) { d = Math.min(d, dist[k + W] + D1); if (i < W - 1) d = Math.min(d, dist[k + W + 1] + D2); if (i > 0) d = Math.min(d, dist[k + W - 1] + D2); }
		dist[k] = d;
	}
	const H0 = H.slice();
	// (round 2c: the talus left the Downs' tops and the Spine's crest as sharp cones and knife edges, a heap's outline from
	// the meadow. A crest is rounded first: where the ground stands more than 1.5 m over its 40 m mean it comes most of the
	// way down to it, as chalk weathers; hollows and even slopes are left.)
	{
		const RB = 10, tmp = new Float32Array(W * Hh), B = new Float32Array(W * Hh);
		for (let j = 0; j < Hh; j++) { let s = 0, c = 0; const row = (j + j0) * N + i0; for (let i = -RB; i < W; i++) { if (i + RB < W) { s += H0[row + i + RB]; c++; } if (i - RB - 1 >= 0) { s -= H0[row + i - RB - 1]; c--; } if (i >= 0) tmp[j * W + i] = s / c; } }
		for (let i = 0; i < W; i++) { let s = 0, c = 0; for (let j = -RB; j < Hh; j++) { if (j + RB < Hh) { s += tmp[(j + RB) * W + i]; c++; } if (j - RB - 1 >= 0) { s -= tmp[(j - RB - 1) * W + i]; c--; } if (j >= 0) B[j * W + i] = s / c; } }
		let rounded = 0, most = 0;
		for (let j = j0; j <= j1; j++) for (let i = i0; i <= i1; i++) {
			const k = j * N + i, q = (j - j0) * W + (i - i0);
			if (!TL(k) || !LR[OWN[k]] || ROAD_BED[k] || H0[k] < SEA_LEVEL + 2) continue;
			const over = H0[k] - B[q] - 1.5;
			if (over <= 0) continue;
			const d = 0.8 * over * smooth(6, 34, dist[q]);
			if (d <= 0.01) continue;
			H0[k] -= d; rounded++; most = Math.max(most, d);
		}
		log(`crests rounded: ${rounded} samples (most ${most.toFixed(1)} m)`);
		H.set(H0);   // (the gentle ones the rock below leaves keep their rounding too)
	}
	const at0 = (x, y) => {
		const fi = (x + HALF) / STEP, fj = (y + HALF) / STEP, i = Math.max(0, Math.min(N - 2, Math.floor(fi))), j = Math.max(0, Math.min(N - 2, Math.floor(fj)));
		const u = fi - i, v = fj - j, k = j * N + i;
		return (H0[k] * (1 - u) + H0[k + 1] * u) * (1 - v) + (H0[k + N] * (1 - u) + H0[k + N + 1] * u) * v;
	};
	let n = 0, most = 0;
	for (let j = Math.max(1, j0); j <= Math.min(N - 2, j1); j++) for (let i = Math.max(1, i0); i <= Math.min(N - 2, i1); i++) {
		const k = j * N + i;
		if (!TL(k) || ROAD_BED[k] || H0[k] < SEA_LEVEL + 2) continue;
		const g = Math.hypot(H0[k + 1] - H0[k - 1], H0[k + N] - H0[k - N]) / (2 * STEP), keep = smooth(6, 34, dist[(j - j0) * W + (i - i0)]);
		// (the rock's beds from ~24 degrees; the wander, the roughness and the spurs from ~11, so the pass's 22-degree ramp
		// and the banks' planes aren't left as smooth fans of facets beside it)
		const f = smooth(0.42, 0.8, g) * keep, fw = smooth(0.2, 0.5, g) * keep;
		if (fw <= 0.01) continue;
		const x = -HALF + i * STEP, y = -HALF + j * STEP;
		let z = at0(x + 10 * fw * fbm(x / 50, y / 50, 1611, 3), y + 10 * fw * fbm(x / 50 + 5.2, y / 50 - 1.3, 1612, 3));
		// (round 2b: beds of one thickness at one offset ringed the Downs' cones and the Spine's face in even contour
		// terraces; their offset now wanders 11 m within 45 m and they are laid more lightly, and the steep ground gets
		// spurs and gullies 160 m across, up to 10 m, so a cone's or a dam's even face doesn't read through)
		const band = 6 + 5 * (0.5 + 0.5 * fbm(x / 230, y / 230, 1615, 2)), off = 11 * fbm(x / 45, y / 45, 1613, 2), t = (z + off) / band, fr = t - Math.floor(t);
		z = lerp(z, (Math.floor(t) + smooth(0.3, 0.7, fr)) * band - off, 0.3 * f);
		z += f * (2.2 * (0.5 - Math.abs(fbm(x / 16, y / 16, 1614, 2))) + 10 * fbm(x / 160, y / 160, 1618, 3)) + fw * (0.8 * (0.5 - Math.abs(fbm(x / 9, y / 9, 1617, 2))) + 4 * fbm(x / 90, y / 90, 1616, 2));
		most = Math.max(most, Math.abs(z - H0[k]));
		H[k] = z;
		n++;
	}
	log(`the Graveyard's, the Wasteland's and the Ocean's faces given rock: ${n} samples (most ${most.toFixed(1)} m)`);
}
probe("faces");

// ---- 6. zone letters (16 m cells): each land's letter with a ragged blended border, the meadow, the city, the sea ---
// The Volcanic's and the Tundra's sub-zones have letters of their own (their zone ids V1-V6, T1-T6: the sub-zone
// banners and the ambient beds go by them).
const SUBLETTER = { V1: "a", V2: "b", V3: "c", V4: "d", V5: "e", V6: "f", T1: "g", T2: "h", T3: "i", T4: "j", T5: "k", T6: "l", V7: "m", T7: "n",
	// The Ancient forest's and the Swamp's (slices 4 and 5; "0" as no letter is left that doesn't clash in case).
	F1: "o", F2: "p", F3: "q", F4: "r", F5: "s", F6: "t", S1: "u", S2: "v", S3: "w", S4: "x", S5: "z", S6: "0",
	// The Storm peaks' and the Desert's (slices 6 and 7): no letter or digit is left, so marks (none has a case).
	P1: "!", P2: "#", P3: "$", P4: "%", P5: "&", P6: "*", P7: "+", D1: "=", D2: "?", D3: "@", DP: "^", D4: "<", D5: ">", D6: "|",
	// The Graveyard's and the Wasteland's (slices 8 and 9): marks again.
	G1: "(", G2: ")", G3: "[", G4: "]", G5: "{", G6: "-", W1: "}", W2: ";", W3: ":", W4: ",", W5: ".", W6: "/",
	// The Ocean's (slice 10): the digits again (each land had one before its sub-zones; only the Ocean's 6 was still drawn).
	O1: "1", O2: "2", O3: "3", O4: "4", O5: "5", O6: "6", O7: "7" };
const CELL = 16, GW = Math.ceil(HALF * 2 / CELL);
const rows = [];
for (let gj = 0; gj < GW; gj++) {
	let row = "";
	for (let gi = 0; gi < GW; gi++) {
		const x = -HALF + (gi + 0.5) * CELL, y = -HALF + (gj + 0.5) * CELL, r = Math.hypot(x, y), deg = bearingOf(x, y);
		if (r < CITY_FLAT - 45) { row += "Y"; continue; }   // inside the walls: grass yards (the streets are cobbled surfaces)
		if (r < CITY_FLAT + 10) { row += "C"; continue; }
		if (r < meadowAt(deg) + 60 * fbm(x / 140, y / 140, 23, 3)) { row += "M"; continue; }
		const wd = norm(deg + warpDeg(x, y, r) + 170 * fbm(x / 420, y / 420, 31, 3) / Math.max(r, 1000) / RAD - FIRST_DEG);
		let a = 0; while (a < 8 && wd >= cum[a + 1]) a++;
		// (slice 10: the Ocean's sea is its own, the kelp and the reef and the drop, out to the island's edge)
		if (r > coastAt(deg) + 40 && a === LAND_INDEX.ocean) { row += SUBLETTER[OCM.subZoneAt([x, y])]; continue; }
		if (r > coastAt(deg) + 1100) { row += "D"; continue; }   // the deep floor past the reefs: dark, so where it stops building never shows
		if (r > coastAt(deg) + 40) { row += "~"; continue; }
		if (a === LAND_INDEX.volcanic || a === LAND_INDEX.tundra) { row += SUBLETTER[FF.subZoneAt(LANDS[a].id, [x, y])]; continue; }
		if (a === LAND_INDEX.forest || a === LAND_INDEX.swamp) { row += SUBLETTER[FS.subZoneAt(LANDS[a].id, [x, y])]; continue; }
		if (a === LAND_INDEX.storm_peaks || a === LAND_INDEX.desert) { row += SUBLETTER[SD.subZoneAt(LANDS[a].id, [x, y])]; continue; }
		if (a === LAND_INDEX.graveyard || a === LAND_INDEX.wasteland) { row += SUBLETTER[GWM.subZoneAt(LANDS[a].id, [x, y])]; continue; }
		row += SUBLETTER[OCM.subZoneAt([x, y])];
	}
	rows.push(row);
}
log("zone letters done");
probe("zones");

// (round 7) The lower Alder's first run after the Great Falls' outlet climbed over the pool's level for ~50 m (its
// water lay up to 3.4 m under the ground there, the ground lifted after the falls were cut): its channel cut through its
// first 300 m from the pool's level, easing down at 1 in 100, wherever the ground stands over it. Last, after the pads,
// the roads and the caves, before the caves are dressed from the final ground.
if (GREAT_FALLS) {
	const D = JSON.parse(fs.readFileSync(path.join(root, "Data/forest.json"), "utf8")), dn = D.rivers.find((r) => r.id === "alder_lower");
	const line = dn.pts.map((p) => FS.toRound("forest", [p[0], p[1]]));
	let lv = GREAT_FALLS.poolZ - 1.2, run = 0, cutRun = 0;
	for (let n = 1; n < line.length && run < 300; n++) {
		const [ax, ay] = line[n - 1], [bx, by] = line[n], L = Math.hypot(bx - ax, by - ay) || 1;
		lv -= 0.01 * L; run += L;
		if (sampleH(bx, by) < lv + 0.4 && sampleH(ax, ay) < lv + 0.4) continue;
		for (let j = Math.floor((Math.min(ay, by) - 14 + HALF) / STEP); j <= Math.ceil((Math.max(ay, by) + 14 + HALF) / STEP); j++)
			for (let i = Math.floor((Math.min(ax, bx) - 14 + HALF) / STEP); i <= Math.ceil((Math.max(ax, bx) + 14 + HALF) / STEP); i++) {
				const k = j * N + i, x = -HALF + i * STEP, y = -HALF + j * STEP;
				const u = Math.max(0, Math.min(1, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / (L * L))), d = Math.hypot(x - ax - (bx - ax) * u, y - ay - (by - ay) * u);
				if (d > 14) continue;
				const want = d < 4 ? lv - 0.6 : lv - 0.6 + (d - 4) * 0.45;
				if (want < H[k] - 0.05) { H[k] = want; cutRun++; if (d < 4) S[k] = SURF.bed; else if (d < 6) S[k] = SURF.bank; }
			}
	}
	log(`the lower Alder's channel cut on from the outlet: ${cutRun} samples`);
}
// (round 9) The forest's streams in beds of their own: their water lay on the ground as a sheet over the grass (the old
// land's channels went with its 4 m resampling, or the map moved them off their lines). Along each stream's line
// (FS.forestRiverLine, as the content lays its water) its bed cut 0.7 m under a level just under the ground, its banks
// sloping out at 1 in 1.7; the Alder's falls stretch left to the falls (the upper Alder to its lip, the lower from
// 320 m past its head, its first run cut above).
{
	const D = JSON.parse(fs.readFileSync(path.join(root, "Data/forest.json"), "utf8"));
	let cutN = 0, deepest = 0, deepAt = "", lipN = 0;
	for (const rv of D.rivers || []) {
		if (rv.kind === "pool") continue;   // (the Drowned Root's pool is the Hollow Root's, underground)
		if (rv.kind === "race") continue;   // (the mill's leat: see forest_swamp_content.mjs)
		const upper = rv.id === "alder_upper", lower = rv.id === "alder_lower";
		const { P, Z, lipAt } = FS.forestRiverLine(rv, sampleH, { keepEnds: !!GREAT_FALLS && (upper || lower), lipIndex: GREAT_FALLS && upper ? GREAT_FALLS.lipIndex : -1 });
		const end = upper && GREAT_FALLS ? Math.min(P.length - 1, lipAt - 1) : P.length - 1;
		let along = 0;
		for (let n = 1; n <= end; n++) {
			const a = P[n - 1], b = P[n], L = Math.hypot(b.X - a.X, b.Y - a.Y) || 1;
			along += L;
			if (lower && along < 320) continue;
			const half = Math.max(1.5, ((rv.widths && rv.widths[Math.min(rv.widths.length - 1, b.i)]) || 4) / 2);
			// (the banks run up to the ground however far that is: stopped 6 m out, a cut through a rise left a sheer step
			// of 15-20 m, which the land drew as a hole)
			const wa = Z[n - 1] - 0.3, wb = Z[n] - 0.3;
			let over = 0;
			for (let s = 0; s <= 4; s++) for (const o of [-1, 1]) { const u = s / 4, x = a.X + (b.X - a.X) * u - (b.Y - a.Y) / L * o * (half + 6), y = a.Y + (b.Y - a.Y) * u + (b.X - a.X) / L * o * (half + 6); over = Math.max(over, sampleH(x, y) - Math.min(wa, wb)); }
			const R = half + Math.min(30, Math.max(6, (over + 0.7) / 0.6 + 3));
			for (let j = Math.floor((Math.min(a.Y, b.Y) - R + HALF) / STEP); j <= Math.ceil((Math.max(a.Y, b.Y) + R + HALF) / STEP); j++)
				for (let i = Math.floor((Math.min(a.X, b.X) - R + HALF) / STEP); i <= Math.ceil((Math.max(a.X, b.X) + R + HALF) / STEP); i++) {
					const k = j * N + i, x = -HALF + i * STEP, y = -HALF + j * STEP;
					const u = Math.max(0, Math.min(1, ((x - a.X) * (b.X - a.X) + (y - a.Y) * (b.Y - a.Y)) / (L * L))), d = Math.hypot(x - a.X - (b.X - a.X) * u, y - a.Y - (b.Y - a.Y) * u);
					if (d > R) continue;
					const wl = wa + (wb - wa) * u, want = d < half ? wl - 0.7 : wl - 0.7 + (d - half) * 0.6;
					if (want < H[k] - 0.05) {
						if (H[k] - want > deepest) { deepest = H[k] - want; deepAt = `${rv.id} at ${x.toFixed(0)}, ${y.toFixed(0)} (point ${b.i})`; }
						H[k] = want; cutN++;
						if (d < half) S[k] = SURF.bed; else if (d < half + 2 && S[k] !== SURF.basalt) S[k] = SURF.bank;
					}
					// (11-25) A lip along a bank whose ground falls under the water (a stream along a slope, its downhill side):
					// the water's surface runs 1.5 m into each bank, and there its straight edge lay on the grass. Raised to a
					// hand over the water from 0.5 m past the bed's edge to 3 m out, never more than 1.5 m. (Not where it meets
					// the sea: a lip round its mouth dammed it.)
					if (d >= half && d <= half + 3 && wl > 1) {
						const lip = Math.min(wl + 0.25, wl - 0.7 + (d - half) * 1.9);
						if (H[k] < lip && lip - H[k] < 1.5) { H[k] = lip; lipN++; if (S[k] === SURF.bed) S[k] = SURF.bank; }
					}
				}
		}
	}
	log(`the forest's stream beds cut: ${cutN} samples, deepest ${deepest.toFixed(1)} m (${deepAt}); ${lipN} raised to a lip`);
}
// (12-27) The Graveyard's winterbourne in its bed down the dale (its line above), wide and level at the Ford of Washing.
{
	const H4 = GWM.OLD_GRAVE.sites.find((s) => s.id === "H4"), ford = GRAVE_TO([H4.x, H4.y]);
	const r = GD.cutStream({ H, S, N, step: STEP, half: HALF, line: GRAVE_STREAM, widthAt: (s) => 2.4 + 2.4 * s, sampleH, ford, seaLevel: SEA_LEVEL, bed: SURF.bed, side: SURF.g_shingle, keep: (k) => S[k] === 255 });
	const f = r.points[r.ford];
	log(`the winterbourne's bed cut: ${r.cut} samples, deepest ${r.deepest.toFixed(1)} m, ${r.lips} raised to a lip; the ford at ${f[0]}, ${f[1]} (water ${f[2]} m)`);
	fs.writeFileSync(path.join(root, "Saved/RoundIsland/grave_ground.json"), JSON.stringify({ plots: GRAVE_PLOTS, stream: r.points, ford: r.ford }, null, 1));
}
probe("winterbourne");
// (11-25) No needles: the old lands resampled to 4 m (and cuts either side of a narrow rise) left single samples standing
// over both their neighbours along a line, up to 36 m (by the Great Falls' pool a jagged blade 8-35 m high, which the
// land drew as a streaked wall). In the forest and the swamp, away from their caves, a sample (or a pair of samples) more
// than 2.5 m over both its neighbours across either axis or diagonal comes down to 1 m over the higher of them, until
// none is left (a pair left standing by the pool came out as a pointed rock 8 m high; the old mill leat's banks, running
// diagonally, as green pyramids). A cliff's edge always has its high side, so it stays.
{
	const own = new Set("opqrstuvwxz0"), boxes = [];
	for (const c of CAVES) {
		if (c.biome !== "forest" && c.biome !== "swamp") continue;
		const xs = [], ys = [];
		for (const q of c.shapes) { if (q.k === "tube") for (const p of q.p) { xs.push(p[0]); ys.push(p[1]); } else { xs.push(q.c[0]); ys.push(q.c[1]); } }
		boxes.push([Math.min(...xs) - 12, Math.max(...xs) + 12, Math.min(...ys) - 12, Math.max(...ys) + 12]);
	}
	let n = 0, worst = 0, worstAt = "";
	for (let pass = 0; pass < 6; pass++) {
		let m = 0;
		for (let j = 2; j < N - 2; j++) {
			const row = rows[Math.floor(j * STEP / CELL)];
			for (let i = 2; i < N - 2; i++) {
				if (!own.has(row[Math.floor(i * STEP / CELL)])) continue;
				const k = j * N + i, x = -HALF + i * STEP, y = -HALF + j * STEP;
				const away = (dk = 0) => { const px = -HALF + ((k + dk) % N) * STEP, py = -HALF + Math.floor((k + dk) / N) * STEP; return !boxes.some(([x0, x1, y0, y1]) => px > x0 && px < x1 && py > y0 && py < y1); };
				const top = Math.min(Math.max(H[k - 1], H[k + 1]), Math.max(H[k - N], H[k + N]), Math.max(H[k - N - 1], H[k + N + 1]), Math.max(H[k - N + 1], H[k + N - 1]));
				if (H[k] > top + 2.5 && away()) {
					if (H[k] - top > worst) { worst = H[k] - top; worstAt = `${x}, ${y}`; }
					H[k] = top + 1; m++;
					continue;
				}
				// a pair: this sample and the next along an axis, both over the samples either side of the two
				for (const d of [1, N, N + 1, N - 1]) {
					const lo = Math.min(H[k], H[k + d]), side = Math.max(H[k - d], H[k + 2 * d]);
					if (lo <= side + 2.5 || !away() || !away(d)) continue;
					if (lo - side > worst) { worst = lo - side; worstAt = `${x}, ${y}`; }
					H[k] = Math.min(H[k], side + 1); H[k + d] = Math.min(H[k + d], side + 1); m += 2;
				}
			}
		}
		n += m;
		if (!m) break;
	}
	log(`the forest's and the swamp's needles taken down: ${n} samples (the worst ${worst.toFixed(1)} m at ${worstAt})`);
}
// The lands' caves are caverns (12-27, Raven: "like ARK caves", not "long tunnels and little bubbles"): under each small
// cave's mouth, its few little rooms give way to a great cavern with its galleries, terrace, bridge, lake and lair
// (cave_cavern.mjs), deep enough that the ground over it stays as it is. Kept clear of everything else under the ground:
// the Crystal and Fungal layers, the Hourhold, the catacombs, the Ocean's ways, the other caves.
{
	const UNDER = [], cap = (a, b, r, lo = -1e4, hi = 1e4) => UNDER.push([a[0], a[1], b[0], b[1], r, lo, hi]);
	for (const layer of ["crystal", "fungal"]) {
		const D = JSON.parse(fs.readFileSync(path.join(root, `Data/wildreach_${layer}.json`), "utf8"));
		for (const h of D.halls) cap([h.x, h.y], [h.x, h.y], Math.max(h.rx, h.ry) + 2, h.floor - 3, h.h && !h.open ? h.floor + h.h + 3 : 1e4);
		for (const t of D.tubes) for (let i = 1; i < t.pts.length; i++) cap(t.pts[i - 1], t.pts[i], (t.r || 4) + 2, Math.min(t.pts[i - 1][2], t.pts[i][2]) - 3, Math.max(t.pts[i - 1][2], t.pts[i][2]) + 2 * (t.r || 4) + 3);
		for (const h of [...D.shafts, ...D.descents]) cap([h.x, h.y], [h.x, h.y], (h.r || 6) + 8);
	}
	for (const w of [...GW_UNDER, ...OC_UNDER]) cap([w[0], w[1]], [w[2], w[3]], w[4]);
	{
		const Hh = SD.OLD_DESERT.hourhold, [hx, hy] = Hh.at, [HX, HY] = SD.toRound("desert", [hx, hy]), t = SD.turnAt("desert", [hx, hy]) * RAD, at = (x, y) => [HX + x * Math.cos(t) - y * Math.sin(t), HY + x * Math.sin(t) + y * Math.cos(t)];
		for (const q of Hh.rooms || []) { const p = at(q.dx || 0, q.dy || 0); cap(p, p, Math.hypot(q.w, q.d) / 2 + 3); }
		for (const w of Hh.ways || []) cap(SD.toRound("desert", [w.from[0], w.from[1]]), at(w.toAt[0] - hx, w.toAt[1] - hy), 6);
	}
	const own = (c) => { for (const q of c.shapes) { if (q.k === "tube") for (let i = 1; i < q.p.length; i++) cap(q.p[i - 1], q.p[i], Math.max(q.p[i - 1][3], q.p[i][3]) + 2, Math.min(q.p[i - 1][2], q.p[i][2]) - 3, Math.max(q.p[i - 1][2] + q.p[i - 1][4], q.p[i][2] + q.p[i][4]) + 3); else if (q.k === "hall") cap(q.c, q.c, Math.max(...q.r) + 2, q.c[2] - 3, q.c[2] + q.h + 3); else if (q.k === "shaft") cap(q.c, q.c, q.r + 6); } };
	const small = (c) => /^[vtfspdw]\d$/.test(c.id);
	for (const c of CAVES) if (!small(c)) own(c);
	const clear = (x, y, r, lo, hi) => UNDER.every(([ax, ay, bx, by, q, a, b]) => { if (hi < a || lo > b) return true; const dx = bx - ax, dy = by - ay, t = Math.max(0, Math.min(1, ((x - ax) * dx + (y - ay) * dy) / Math.max(1e-6, dx * dx + dy * dy))); return Math.hypot(x - ax - dx * t, y - ay - dy * t) > r + q; });
	const triesFile = path.join(root, "Tools/terrain/cavern_tries.json"), won = fs.existsSync(triesFile) ? JSON.parse(fs.readFileSync(triesFile, "utf8")) : {};
	for (const c of CAVES) {
		if (!small(c)) continue;
		const tally = {}, b = bestCavern({ first: won[c.id] ?? -1, mouth: c.mouth, dir: c.dir, seed: 4241 + c.id.charCodeAt(0) * 131 + c.id.charCodeAt(1) * 17, H: sampleH, clear, tally });
		if (!b) { log(`  cavern ${c.id} (${c.name}): NO LAYOUT, the small cave kept ${JSON.stringify(tally)}`); own(c); continue; }
		won[c.id] = b.k;
		Object.assign(c, { shapes: b.shapes, main: b.main, cavern: true, dais: b.dais, seed: b.seed, bench: undefined });
		own(c);
		log(`  cavern ${c.id} (${c.name}): size ${b.size}, ${(c.mouth[2] - b.deepest).toFixed(0)} m deep, ${b.bridged ? "a bridge, " : ""}${b.shapes.filter((q) => q.k === "pillar").length} pillars`);
	}
	fs.writeFileSync(triesFile, JSON.stringify(won) + "\n");
}
// The caves' skylights (a collapsed roof over the big hall where its fall is under 13 m: the Volcanic's lava tubes
// often, the Tundra's less), their formations, lights and contents' spots, all from the final ground; then the hole at
// each mouth and skylight: every sample whose ground the cave's air reaches (or comes within 1.2 m of, the rock's noise
// allowed for) has no ground of the land's; the cave's own rock draws the ground round the lip (WRLandCaves).
{
	let n = 0, skies = 0;
	for (const c of CAVES) {
		// The Volcanic's are lava tubes: a bench (a shelf) along their walls where the flow's level stood, 1-1.4 m up.
		if (c.biome === "volcanic" && !c.cavern) { const R = rng(c.seed ^ 0xbe7c); c.bench = [+(1.0 + 0.4 * R()).toFixed(2), +(0.3 + 0.12 * R()).toFixed(2)]; }
		const odds = { volcanic: 0.85, tundra: 0.55, forest: 0.45, swamp: 0.3 }[c.biome] ?? 0.5;
		if (c.kind === "cave" && (c.cavern ? cavernSkylight(c, sampleH, c.seed, odds) : addSkylight(c, sampleH, c.seed, odds))) skies++;
		// (the Hollow Root's rooms are dressed by its own actor, AWRHollowRoot)
		Object.assign(c, c.kind === "hollow" ? { feats: [], lights: [], spots: { ore: [] } } : c.cavern ? dressCavern(c, sampleH, c.biome, c.seed) : dressCave(c, sampleH, c.biome, c.seed));
		if (c.kind === "cave") {
			// The mouth opens into the slope under a crag: a rough mass of rock (a solid the cave's rock is drawn round,
			// WRLandCaves) over the way in, its underside 3.4 m over it, its back in the hillside;
			// and boulders either side framing the opening, half sunk.
			const [mx, my, z0] = c.mouth, [dx, dy] = c.dir, Rb = rng(c.seed ^ 0xb40);
			// (A crag reaching down into the ground: the passage's arch is cut through it, so there is rock over the way in
			// and either side of it; one perched over the mouth looked like a balanced boulder.)
			const along = 3.0 + 0.6 * Rb(), across = 4.6 + 0.8 * Rb(), up = 3.4 + 0.6 * Rb();
			// (Its face starts at the mouth: reaching out over the lower ground in front, it filled the space under the way
			// in and left a 1 m step up into the cave.)
			c.brow = [+(mx + dx * (along + 0.1)).toFixed(2), +(my + dy * (along + 0.1)).toFixed(2), +(z0 + 1.6).toFixed(2), +along.toFixed(2), +across.toFixed(2), +up.toFixed(2), Math.round(Math.atan2(dy, dx) * 180 / Math.PI)];
			for (const side of [-1, 1]) for (let k = 0; k < 2; k++) {
				const u = -1.2 + 1.8 * k + Rb() * 0.6, v = side * (3.6 + Rb() * 1.0), s = 1.0 + Rb() * 1.0;
				const x = mx + dx * u - dy * v, y = my + dy * u + dx * v;
				c.feats.push(["rock", +x.toFixed(2), +y.toFixed(2), +sampleH(x, y).toFixed(2), +s.toFixed(2), +(s * (0.7 + 0.4 * Rb())).toFixed(2), Math.round(Rb() * 360)]);
			}
		}
		const xs = [], ys = [];
		for (const q of c.shapes) { if (q.p) for (const p of q.p) { xs.push(p[0]); ys.push(p[1]); } else { xs.push(q.c[0]); ys.push(q.c[1]); } }
		const M = c.cavern ? 34 : 20;
		for (let j = Math.floor((Math.min(...ys) - M + HALF) / STEP); j <= Math.ceil((Math.max(...ys) + M + HALF) / STEP); j++) for (let i = Math.floor((Math.min(...xs) - M + HALF) / STEP); i <= Math.ceil((Math.max(...xs) + M + HALF) / STEP); i++) {
			if (i < 0 || j < 0 || i >= N || j >= N) continue;
			const k = j * N + i;
			if (caveAir(c, -HALF + i * STEP, -HALF + j * STEP, H[k] - 0.2) < 1.2) { S[k] = 255; n++; }
		}
	}
	log(`caves: ${CAVES.length} (${skies} skylights), ${CAVES.reduce((t, c) => t + c.feats.length, 0)} formations, ${n} samples of ground cut`);
	// Every passage walkable both ways, with the game's rock noise (cave_check.mjs).
	// (the Ocean's sea caves are swum: left out)
	const bad = CAVES.filter((c) => !c.swim).map((c) => [c, [...checkCave(c).filter((q) => !c.cavern || !/: grade/.test(q)), ...(c.cavern ? floodCave(c).map((q) => `the ${q} is out of reach`) : []), ...(c.brow ? checkMouth(c, sampleH) : [])]]).filter(([, i]) => i.length);
	log(bad.length ? `CAVES NOT WALKABLE:${bad.map(([c, i]) => `\n  ${c.id}: ${i.join("; ")}`).join("")}` : "caves walkable: every passage and mouth, both ways");
}
// ---- the Crevasse Maze's crevasses (round 14) ----------------------------------------------------------------------
// Round 12-13 stood the maze up as rows of ice on a plane fitted to the slope: from the air a raised slab with its edge
// stepped along the 4 m ground. Now the crevasses are cut into the glacier itself as the caves' mouths are: five slots
// 4.4 m wide and 4.5 m deep running down the slope 8.4 m apart, their floors ramping up to the surface at both ends (you
// walk out); the glacier between them is the ground. The ground over the field is cut (WRLandCaves draws it, the
// slots' ice walls, and the lip in the land's own look); the maze's builder lays the bridges across them.
const CREVASSES = [];
{
	const mz = FFL.places.find((p) => p.kind === "crevasse_maze");
	if (mz) {
		const [cx, cy] = mz.at;
		// the slope under the field: a plane fitted over 30 m round it
		let sxx = 0, syy = 0, sxz = 0, syz = 0, sxy = 0, n0 = 0, sz = 0;
		for (let i = -6; i <= 6; i++) for (let j = -6; j <= 6; j++) { const x = i * 5, y = j * 5, z = sampleH(cx + x, cy + y); sxx += x * x; syy += y * y; sxy += x * y; sxz += x * z; syz += y * z; sz += z; n0++; }
		const det = sxx * syy - sxy * sxy, gx = (sxz * syy - syz * sxy) / det, gy = (syz * sxx - sxz * sxy) / det;
		// down the slope; on near flat ground the place's own frame (its local Y)
		const ya = (mz.yaw || 0) * Math.PI / 180, ly = [-Math.sin(ya), Math.cos(ya)];
		let v = Math.hypot(gx, gy) > 0.04 ? [-gx / Math.hypot(gx, gy), -gy / Math.hypot(gx, gy)] : ly;
		if (v[0] * ly[0] + v[1] * ly[1] < 0) v = [-v[0], -v[1]];
		const u = [v[1], -v[0]];
		// (the ramps 16 m: on the 24 degree slope the floor climbing out at the top end came to 43 degrees over 9 m, and
		// a bot stuck on it over 12)
		const HALF_LEN = 20.5, HALF_W = 2.2, DEPTH = 4.5, RAMP = 16;
		const slots = [-16.8, -8.4, 0, 8.4, 16.8].map((o) => [+(cx + u[0] * o).toFixed(2), +(cy + u[1] * o).toFixed(2), HALF_LEN, HALF_W, DEPTH, RAMP]);
		CREVASSES.push({ id: "crevasse_maze", at: [cx, cy], u: u.map((q) => +q.toFixed(5)), v: v.map((q) => +q.toFixed(5)), slots });
		// the ground cut over the whole field (the slots and the ice between them, with a margin the land's squares need)
		let cut = 0;
		for (let j = Math.floor((cy - 40 + HALF) / STEP); j <= Math.ceil((cy + 40 + HALF) / STEP); j++) for (let i = Math.floor((cx - 40 + HALF) / STEP); i <= Math.ceil((cx + 40 + HALF) / STEP); i++) {
			const x = -HALF + i * STEP - cx, y = -HALF + j * STEP - cy;
			const a = x * v[0] + y * v[1], l = x * u[0] + y * u[1];
			if (Math.abs(l) < 16.8 + HALF_W + 4.5 && Math.abs(a) < HALF_LEN + RAMP + 3) { S[j * N + i] = 255; cut++; }
		}
		log(`crevasse maze: 5 slots down the slope (${(Math.atan(Math.hypot(gx, gy)) * 180 / Math.PI).toFixed(1)} deg), ${cut} samples of ground cut`);
	}
}
// The Desert's Hourhold (its hidden sub-biome, slice 7): the Sunwatch's buried city under the Mother Dune's flank, its
// twenty rooms and their passages built by the Desert's own scenery (WRDesertScenery) at their old depth under the ground
// where its middle maps, moved whole (turned with the map, not stretched); the round island's ground is cut where its
// three ways come up through it, and the rooms, links and ways are where a body is rightly under the ground. Its
// placement goes to Saved/RoundIsland/storm_desert_features.json for storm_desert_content.mjs.
const HOURHOLD = (() => {
	const D = SD.OLD_DESERT, Hh = D.hourhold;
	if (!Hh || !Hh.rooms) return null;
	const [hx, hy] = Hh.at, [HX, HY] = SD.toRound("desert", [hx, hy]), turn = SD.turnAt("desert", [hx, hy]), c = Math.cos(turn * RAD), s = Math.sin(turn * RAD);
	const surface = sampleH(HX, HY) + (Hh.surface - SD.desertOldRaw([hx, hy])), dz = surface - Hh.surface, swap = Math.abs(s) > 0.707;
	const inside = (x, y) => { const ox = x - hx, oy = y - hy; return [HX + ox * c - oy * s, HY + ox * s + oy * c]; };
	const rooms = Hh.rooms.map((r) => { const [X, Y] = inside(hx + (r.dx || 0), hy + (r.dy || 0)); return { id: r.id, X, Y, z: r.z + dz, w: swap ? r.d : r.w, d: swap ? r.w : r.d, h: r.h || 6 }; });
	const byId = Object.fromEntries(rooms.map((r) => [r.id, r]));
	// (sand drifted over a room the moved city's roof stood near or out of: the ground raised to 3 m over its roof across
	// its footprint, easing out over 30 m; the map warps the dune it lay under, the city moves whole)
	let drift = 0;
	for (const r of rooms) {
		const top = r.z + r.h + 3, hw = r.w / 2, hd = r.d / 2, M = 30;
		for (let j = Math.floor((r.Y - hd - M + HALF) / STEP); j <= Math.ceil((r.Y + hd + M + HALF) / STEP); j++) for (let i = Math.floor((r.X - hw - M + HALF) / STEP); i <= Math.ceil((r.X + hw + M + HALF) / STEP); i++) {
			const x = -HALF + i * STEP, y = -HALF + j * STEP, k = j * N + i, out = Math.hypot(Math.max(0, Math.abs(x - r.X) - hw), Math.max(0, Math.abs(y - r.Y) - hd));
			// (a soft dome: a straight fall from the roof drew a sharp-edged cone)
			const want = top + 0.6 * fbm(x / 25, y / 25, 1441, 2), w = 1 - smooth(0, M, out);
			if (out < M && H[k] < want) { const nh = Math.max(H[k], lerp(H[k], want, w * w * (3 - 2 * w))); drift = Math.max(drift, nh - H[k]); H[k] = nh; }
		}
	}
	const ways = Hh.ways.map((w) => { const [FX, FY] = SD.toRound("desert", [w.from[0], w.from[1]]); const [TX, TY] = inside(w.toAt[0], w.toAt[1]); return { id: w.id, from: [FX, FY, sampleH(FX, FY)], to: [TX, TY, w.toAt[2] + dz] }; });
	// (look round 7: cut until its straight run from the door was 1.5 m under the ground, the Jaw's falling 3 in 100 across
	// the Pan was a jagged trench 150 m long, black round the gallery in it where the 4 m squares were cut) Each way goes
	// down a stair at its door, 7 m in its first 12 m (WRDesertScenery's HourholdWay, which paves a forecourt over the
	// cut's ragged edge), then on to its room; the ground is cut over the stair only, and wherever beyond it the passage
	// (4.9 m to its roof's top) still runs within 1.6 m of the surface, sand is heaped over it.
	let cut = 0, heaped = 0;
	const STAIR = 12, DROP = 7;
	for (const w of ways) {
		const L = Math.hypot(w.to[0] - w.from[0], w.to[1] - w.from[1]) || 1, ux = (w.to[0] - w.from[0]) / L, uy = (w.to[1] - w.from[1]) / L;
		const floor = (a) => a <= STAIR ? w.from[2] - 0.6 - DROP * a / STAIR : lerp(w.from[2] - 0.6 - DROP, w.to[2], (a - STAIR) / Math.max(1, L - STAIR));
		for (let a = 0; a <= STAIR; a += 1) {
			const x = w.from[0] + ux * a, y = w.from[1] + uy * a;
			for (let j = Math.floor((y - 4 + HALF) / STEP); j <= Math.ceil((y + 4 + HALF) / STEP); j++) for (let i = Math.floor((x - 4 + HALF) / STEP); i <= Math.ceil((x + 4 + HALF) / STEP); i++) {
				if (Math.hypot(-HALF + i * STEP - x, -HALF + j * STEP - y) < 4 && S[j * N + i] !== 255) { S[j * N + i] = 255; cut++; }
			}
		}
		for (let a = STAIR + 4; a <= L; a += 2) {
			const x = w.from[0] + ux * a, y = w.from[1] + uy * a, top = floor(a) + 4.9 + 1.6;
			if (sampleH(x, y) >= top) continue;
			for (let j = Math.floor((y - 14 + HALF) / STEP); j <= Math.ceil((y + 14 + HALF) / STEP); j++) for (let i = Math.floor((x - 14 + HALF) / STEP); i <= Math.ceil((x + 14 + HALF) / STEP); i++) {
				const k = j * N + i, d = Math.hypot(-HALF + i * STEP - x, -HALF + j * STEP - y), want = top + 0.4 * fbm((-HALF + i * STEP) / 20, (-HALF + j * STEP) / 20, 1447, 2) - Math.max(0, d - 3) * 0.55;
				if (d < 14 && S[k] !== 255 && H[k] < want) { H[k] = want; heaped++; }
			}
		}
	}
	const thin = rooms.filter((r) => sampleH(r.X, r.Y) < r.z + r.h + 2).map((r) => `${r.id} ${(sampleH(r.X, r.Y) - r.z - r.h).toFixed(1)} m`);
	log(`the Hourhold: ${rooms.length} rooms about ${HX.toFixed(0)}, ${HY.toFixed(0)} (turned ${turn.toFixed(0)} deg, surface ${surface.toFixed(1)} m), sand drifted up to ${drift.toFixed(1)} m over it, ${cut} samples cut at its ${ways.length} ways' stairs, ${heaped} heaped over shallow passage${thin.length ? "; rock thin over: " + thin.join(", ") : ""}`);
	const caps = [];
	for (const r of rooms) { const e = Math.max(0, Math.max(r.w, r.d) - Math.min(r.w, r.d)) / 2, ax = r.w >= r.d ? [1, 0] : [0, 1]; caps.push([r.X - ax[0] * e, r.Y - ax[1] * e, r.X + ax[0] * e, r.Y + ax[1] * e, Math.min(r.w, r.d) / 2 + 2]); }
	for (const [a, b] of Hh.links || []) if (byId[a] && byId[b]) caps.push([byId[a].X, byId[a].Y, byId[b].X, byId[b].Y, 4]);
	for (const w of ways) caps.push([w.from[0], w.from[1], w.to[0], w.to[1], 4]);
	return { at: [HX, HY], surface, turn, dz, caps };
})();
{
	const F = path.join(root, "Saved/RoundIsland/storm_desert_features.json");
	fs.mkdirSync(path.dirname(F), { recursive: true });
	fs.writeFileSync(F, JSON.stringify({ hourhold: HOURHOLD && { at: HOURHOLD.at, surface: HOURHOLD.surface, turn: HOURHOLD.turn, dz: HOURHOLD.dz } }, null, 1));
}
// ---- out --------------------------------------------------------------------------------------------------------------
// The layers' cuts, last (12-02): after every pass that shapes the ground (Rootgrave's pass raised the Downs round the
// Fungal caverns' holes and skipped them, and the talus after the roads eased the Great Doline's cliff and the trenches'
// sides away: they pulled the Spine's ground down 50 m round them).
for (const layer of ["crystal", "fungal"]) {
	const file = path.join(root, `Saved/RoundIsland/${layer}_cuts.json`);
	if (fs.existsSync(file)) {
		const before = CR_UNDER.length;
		const CC = JSON.parse(fs.readFileSync(file, "utf8"));
		const at = (x, y) => { const i = Math.round((x + HALF) / STEP), j = Math.round((y + HALF) / STEP); return i < 0 || j < 0 || i >= N || j >= N ? -1 : j * N + i; };
		const around = (cx, cy, r, fn) => { for (let j = Math.floor((cy - r + HALF) / STEP); j <= Math.ceil((cy + r + HALF) / STEP); j++) for (let i = Math.floor((cx - r + HALF) / STEP); i <= Math.ceil((cx + r + HALF) / STEP); i++) { if (i < 0 || j < 0 || i >= N || j >= N) continue; const x = -HALF + i * STEP, y = -HALF + j * STEP, d = Math.hypot(x - cx, y - cy); if (d <= r) fn(j * N + i, d, x, y); } };
		let gorgeCut = 0, deepest = 0, hidden = 0;
		const g = CC.gorge;
		if (g && g.pts.length > 1) {
			const tan75 = Math.tan(75 * Math.PI / 180);
			// each sample's nearest point on the line: its floor there and how far across
			const lo = [Infinity, Infinity], hi = [-Infinity, -Infinity];
			for (const p of g.pts) { lo[0] = Math.min(lo[0], p[0]); lo[1] = Math.min(lo[1], p[1]); hi[0] = Math.max(hi[0], p[0]); hi[1] = Math.max(hi[1], p[1]); }
			const reach = g.half + g.wallOut + 4;
			for (let j = Math.floor((lo[1] - reach + HALF) / STEP); j <= Math.ceil((hi[1] + reach + HALF) / STEP); j++) for (let i = Math.floor((lo[0] - reach + HALF) / STEP); i <= Math.ceil((hi[0] + reach + HALF) / STEP); i++) {
				if (i < 0 || j < 0 || i >= N || j >= N) continue;
				const x = -HALF + i * STEP, y = -HALF + j * STEP, k = j * N + i;
				let best = Infinity, floor = 0, endish = 1;
				for (let q = 1; q < g.pts.length; q++) {
					const [ax, ay, az] = g.pts[q - 1], [bx, by, bz] = g.pts[q], L2 = (bx - ax) ** 2 + (by - ay) ** 2 || 1, t = Math.max(0, Math.min(1, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / L2));
					const d = Math.hypot(x - ax - t * (bx - ax), y - ay - t * (by - ay));
					if (d < best) { best = d; floor = az + (bz - az) * t; endish = (q === 1 && t === 0) || (q === g.pts.length - 1 && t === 1) ? 0 : 1; }
				}
				if (best > g.half + g.wallOut) continue;
				// (its ends close round: a wall there too, not a slot cut out of the ground's edge)
				const wall = floor + Math.max(0, best - g.half) * tan75 + (endish ? 0 : 0);
				// its floor and round the gate's mouth scree (no wall grows there: one closed the gate's passage), its sides bare
				// rock that grows the land's rock walls (all scree, its 75-degree sides drew the ground's texture in streaks)
				const nearGate = g.gate && Math.hypot(x - g.gate[0], y - g.gate[1]) < 24;
				if (wall < H[k]) { deepest = Math.max(deepest, H[k] - wall); H[k] = wall; gorgeCut++; if (SURF.p_scree) S[k] = best <= g.half + 2 || nearGate || !SURF.wall_rock ? SURF.p_scree : SURF.wall_rock; }
			}
			for (let q = 1; q < g.pts.length; q++) CR_UNDER.push([g.pts[q - 1][0], g.pts[q - 1][1], g.pts[q][0], g.pts[q][1], g.half + 4]);
		}
		for (const [x, y, r] of CC.holes || []) around(x, y, r, (k) => { if (S[k] !== 255) hidden++; S[k] = 255; });
		// the ramp: [x, y, z] the rind ramp's points, open to the sky where its floor is within 3 m of the ground (hidden: its
		// floor the caves' rock), a trench to it; [x, y, z, open] a way out's last stretch (layer_map exitTrench): where its
		// floor is within open m of the ground the ground itself is cut down to it, flat 6 m either side, its sides eased up
		// over 8 m, in the ground's own look (scree on the Forest's sides, where a steep side grows a rock wall; scree all
		// over stained the Tundra's snow dark), and only its portal is hidden: round its innermost open point and on
		// along the tube 14 m, 5.5 m either side (the trench's floor hidden drew as a sheet of cave rock with stepped edges).
		// (Covers measured before any cut: cut first, the next point in looked shallower and the trench crept inward.)
		{
			const R = CC.ramp || [], openAt = R.map(([x, y, z, open]) => { const k0 = at(x, y); return k0 >= 0 && z >= H[k0] - (open ?? 3); });
			// (how deep each point lay under the ground before any cut, and which way its way runs on: inward, to the next)
			const depthAt = R.map(([x, y, z]) => { const k0 = at(x, y); return k0 >= 0 ? Math.max(0, H[k0] - z) : 0; });
			const near12 = (a, b) => a && b && Math.hypot(a[0] - b[0], a[1] - b[1]) <= 12;
			const dirAt = (q) => { const p = R[q], f = near12(R[q + 1], p) ? R[q + 1] : null, b = near12(R[q - 1], p) ? R[q - 1] : null; let ux = f ? f[0] - p[0] : b ? p[0] - b[0] : 1, uy = f ? f[1] - p[1] : b ? p[1] - b[1] : 0; const L = Math.hypot(ux, uy) || 1; return [ux / L, uy / L]; };
			for (let q = 0; q < R.length; q++) {
				if (!openAt[q]) continue;
				const [x, y, z, open] = R[q];
				if (open === undefined) { around(x, y, 7, (k, d) => { if (H[k] > z) { H[k] = lerp(z, H[k], smooth(5, 7, d)); if (SURF.p_scree && S[k] !== 255) S[k] = SURF.p_scree; } if (d < 5) { S[k] = 255; hidden++; } }); continue; }
				// its sides eased over twice its depth (at least 8 m) behind and beside it, the old 8 m ahead of it (over the
				// tube going on under the ground: eased wide there, its roof came up through the ground); a notch in a wall
				// (the gate's, open 12) keeps its steep sides
				const wide = open >= 12 ? 14 : 6 + Math.max(8, 2 * depthAt[q]), [ux, uy] = dirAt(q);
				around(x, y, wide, (k, d, px, py) => {
					const reach = lerp(wide, 14, smooth(-6, 6, (px - x) * ux + (py - y) * uy));
					if (d > reach) return;
					const want = d < 6 ? z : lerp(z, H[k], smooth(6, reach, d));
					if (want < H[k]) { H[k] = want; if (SURF.p_scree && S[k] !== 255 && d >= 6 && OWN[k] === LAND_INDEX.forest) S[k] = SURF.p_scree; }
				});
			}
			// the portals: the last open point of each way (the next point on, 12 m or less off, still under the ground)
			for (let q = 0; q < R.length; q++) {
				if (!openAt[q] || R[q][3] === undefined) continue;
				const nx = R[q + 1], near = (p) => p && Math.hypot(p[0] - R[q][0], p[1] - R[q][1]) <= 12;
				if (near(nx) && openAt[q + 1] && nx[3] !== undefined) continue;
				const [x, y] = R[q], from = near(nx) ? nx : null, back = near(R[q - 1]) ? R[q - 1] : null;
				let ux = from ? from[0] - x : back ? x - back[0] : 1, uy = from ? from[1] - y : back ? y - back[1] : 0;
				const L = Math.hypot(ux, uy) || 1; ux /= L; uy /= L;
				around(x, y, 16, (k, d, px, py) => { const along = (px - x) * ux + (py - y) * uy, side = Math.abs(-(px - x) * uy + (py - y) * ux); if ((d < 6 || (along > 0 && along < 14 && side < 5.5)) && S[k] !== 255) { S[k] = 255; hidden++; } });
				// (no rock walls grown on the face over a portal: even 8 m clear of the way, its walls spread into the Long Stair's
				// and the Waking Geode's trenches and closed them)
			}
		}
		// (the waking halls' mouths: their trenches open them now, nothing hidden there)
		// a bowl: the ground down to its floor, flat over its radius (the Great Doline's floor, where its Ancestor Cap, its
		// spiral's mouth and its kit stand: dished, the spiral's mouth 85 m out opened in its slope over nothing), its sides
		// eased back out over 80 m (over 40 the uphill side, 120 m over the floor, drew as a stair-stepped cliff)
		let bowled = 0;
		for (const [x, y, r, fl] of CC.bowls || []) around(x, y, r + 80, (k, d) => { const z = d < r ? fl : lerp(fl, H[k], smooth(r, r + 80, d)); if (z < H[k]) { H[k] = z; bowled++; } });
		for (const w of CC.ways || []) CR_UNDER.push(w);
		log(`the ${layer} layer's cuts: ${g ? `its gorge ${gorgeCut} samples cut (${deepest.toFixed(0)} m at the most), ` : ""}${hidden} samples hidden (${(CC.holes || []).length} holes${(CC.ramp || []).length ? ", the ramp" : ""}, the waking hall's mouth)${bowled ? `, ${bowled} samples bowled` : ""}, ${CR_UNDER.length - before} underground ways`);
	} else log(`the ${layer} layer's cuts: none yet (run Tools/terrain/${layer}_content.mjs, then this again)`);
}
finishStorm({ H, S, N, STEP, HALF, own: (k) => LANDS[OWN[k]] && LANDS[OWN[k]].id, roads: new Set([SURF.road, SURF.snow_road, SURF.main_road, SURF.plaza, SURF.verge, SURF.trail]), rock: new Set([SURF.p_scree, SURF.p_granite, SURF.p_lichen, SURF.p_snow]), log });
// (and what must stand level: a walled garden on a dune)
levelPlaces({ H, N, STEP, HALF, log });
const bytes = Buffer.alloc(N * N * 3);
let lo = 1e9, hi = -1e9;
for (let k = 0; k < N * N; k++) {
	const v = Math.max(0, Math.min(65535, Math.round(OFFSET + H[k] * UNITS)));
	bytes[k * 2] = v & 255; bytes[k * 2 + 1] = v >> 8;
	bytes[N * N * 2 + k] = S[k];
	lo = Math.min(lo, H[k]); hi = Math.max(hi, H[k]);
}
const packed = zlib.deflateSync(bytes, { level: 9 });
fs.writeFileSync(path.join(root, "Data/lands/island_ground.bin"), packed);
const ZONES = [
	// The Ocean's sub-zones (slice 10; its old land's colours, the whites kept warm of the snow gate). The digits were each
	// land's own letter before its sub-zones came; only the Ocean's 6 was still drawn.
	{ id: "O1", letter: "1", name: "the White Strand", slopeRock: [150, 132, 104], ground: [224, 216, 198], groundAlt: [214, 204, 184], layers: { sand: 0.95, stones: 0.05 } },
	{ id: "O2", letter: "2", name: "the Blowhole Shelf", slopeRock: [150, 132, 104], ground: [201, 164, 106], groundAlt: [184, 148, 94], layers: { stones: 0.6, sand: 0.4 } },
	// (first look: at the old land's 185,138,82 the terraces read rust-orange from across the Swamp; a dry tan)
	{ id: "O3", letter: "3", name: "the Salt Terraces", slopeRock: [150, 132, 104], ground: [158, 134, 100], groundAlt: [146, 124, 92], layers: { soil: 0.5, grass: 0.3, stones: 0.2 } },
	{ id: "O4", letter: "4", name: "the Kelp Forest", slopeRock: [150, 132, 104], ground: [206, 196, 168], groundAlt: [192, 182, 150], layers: { sand: 0.8, stones: 0.2 } },
	{ id: "O5", letter: "5", name: "the Reef and the Drop", slopeRock: [120, 112, 100], ground: [222, 210, 186], groundAlt: [210, 194, 168], layers: { sand: 0.6, stones: 0.4 } },
	{ id: "O6", letter: "6", name: "the Saltgate Vale", slopeRock: [142, 138, 130], ground: [118, 136, 84], groundAlt: [138, 146, 98], layers: { grass: 0.65, soil: 0.2, sand: 0.15 } },
	{ id: "O7", letter: "7", name: "the Spine", slopeRock: [142, 138, 130], ground: [142, 138, 130], groundAlt: [164, 156, 140], layers: { stones: 0.7, soil: 0.2, grass: 0.1 } },
	{ id: "wasteland", letter: "8", name: "the Corrupted wasteland", ground: [104, 88, 112], groundAlt: [86, 72, 96], layers: { soil: 0.5, stones: 0.5 } },
	{ id: "volcanic", letter: "9", name: "the Volcanic", ground: [82, 80, 82], groundAlt: [100, 90, 84], layers: { stones: 0.7, soil: 0.3 } },
	// (round 14: the warm sun and the exposure over a screen of dark ground drew the ash plains as beige sand; a cooler
// grey lands on ash grey)
// (and the beige sand texture's share of the colour tinted it; grey stones carry the texture now)
{ id: "V1", letter: "a", name: "the Ash Plains", slopeRock: [80, 78, 80], ground: [74, 80, 94], groundAlt: [66, 72, 86], layers: { stones: 0.55, sand: 0.3, soil: 0.15 } },
	{ id: "V2", letter: "b", name: "the Lava Fields", slopeRock: [70, 68, 70], ground: [76, 74, 78], groundAlt: [90, 84, 82], layers: { stones: 0.9, soil: 0.1 } },
	{ id: "V3", letter: "c", name: "the Obsidian Ridges", slopeRock: [58, 56, 66], ground: [66, 64, 74], groundAlt: [84, 80, 92], layers: { stones: 1 } },
	// (round 14: its second colour a sandy yellow, in big soft patches: a desert; now bleached clay)
{ id: "V4", letter: "d", name: "the Solfatara", slopeRock: [150, 128, 96], ground: [168, 166, 158], groundAlt: [180, 176, 164], layers: { sand: 0.5, stones: 0.5 } },
	{ id: "V5", letter: "e", name: "the Crater Highlands", slopeRock: [80, 74, 72], ground: [84, 78, 78], groundAlt: [112, 84, 72], layers: { stones: 0.8, soil: 0.2 } },
	{ id: "V6", letter: "f", name: "the Cinder Terraces", slopeRock: [86, 78, 72], ground: [94, 84, 76], groundAlt: [80, 86, 56], layers: { soil: 0.5, stones: 0.4, grass: 0.1 } },
	{ id: "V7", letter: "m", name: "the Ashfall Woods", slopeRock: [70, 66, 62], ground: [118, 118, 122], groundAlt: [104, 104, 108], layers: { soil: 0.5, stones: 0.25, sand: 0.25 } },
	{ id: "T1", letter: "g", name: "the Snow Flats", slopeRock: [138, 146, 156], ground: [236, 240, 244], groundAlt: [220, 228, 236], layers: { sand: 0.9, stones: 0.1 } },
	{ id: "T2", letter: "h", name: "the Pine Hollows", slopeRock: [128, 136, 146], ground: [210, 218, 220], groundAlt: [196, 206, 204], layers: { sand: 0.6, litter: 0.4 } },
	{ id: "T3", letter: "i", name: "the Frozen Lakes", slopeRock: [150, 160, 172], ground: [222, 232, 240], groundAlt: [190, 214, 228], layers: { sand: 1 } },
	{ id: "T4", letter: "j", name: "the Ice Shelves", slopeRock: [170, 196, 220], ground: [196, 218, 236], groundAlt: [176, 204, 228], layers: { sand: 0.8, stones: 0.2 } },
	{ id: "T5", letter: "k", name: "the Glacier Plateau", slopeRock: [176, 200, 224], ground: [224, 234, 244], groundAlt: [206, 222, 238], layers: { sand: 0.9, stones: 0.1 } },
	// (round 14: its own ground now shows in a band along the meadow, between the meadow's grass and the moss; it was pale,
// with snow-white patches)
{ id: "T6", letter: "l", name: "the Thaw", slopeRock: [104, 102, 96], ground: [100, 106, 66], groundAlt: [106, 104, 70], layers: { moss: 0.55, grass: 0.25, soil: 0.2 } },
	{ id: "T7", letter: "n", name: "the Mammoth Steppe", slopeRock: [120, 110, 92], ground: [166, 148, 100], groundAlt: [150, 136, 96], layers: { grass: 0.7, soil: 0.3 } },
	// The Ancient forest (slice 4): its old land's zone colours; F6 the Wood Pasture new, open grass under old oaks.
	{ id: "F1", letter: "o", name: "the Meadows and Farmland", slopeRock: [96, 92, 84], ground: [127, 163, 74], groundAlt: [154, 165, 82], layers: { grass: 0.72, soil: 0.14, litter: 0.14 } },
	{ id: "F2", letter: "p", name: "the Streams and Falls", slopeRock: [72, 76, 70], ground: [62, 96, 44], groundAlt: [72, 86, 50], layers: { moss: 0.5, litter: 0.28, soil: 0.14, stones: 0.08 } },
	{ id: "F3", letter: "q", name: "the Grovekin Villages", slopeRock: [86, 84, 76], ground: [94, 140, 49], groundAlt: [138, 132, 120], layers: { grass: 0.34, soil: 0.36, litter: 0.3 } },
	// (the look pass, 11-25: under the groves the litter read as pale sand in the dappled sun; more moss and soil, darker)
	{ id: "F4", letter: "r", name: "the Old-Growth Groves", slopeRock: [70, 70, 64], ground: [46, 38, 26], groundAlt: [56, 46, 30], layers: { litter: 0.4, moss: 0.38, soil: 0.22 } },
	{ id: "F5", letter: "s", name: "the Elder Canopy", slopeRock: [64, 62, 59], ground: [38, 52, 24], groundAlt: [50, 46, 32], layers: { moss: 0.58, litter: 0.27, soil: 0.15 } },
	{ id: "F6", letter: "t", name: "the Wood Pasture", slopeRock: [92, 88, 80], ground: [104, 138, 62], groundAlt: [122, 140, 70], layers: { grass: 0.7, litter: 0.2, soil: 0.1 } },
	// The Swamp (slice 5): its sub-zones; S6 the Willow Carr new, wet woodland rising to the meadow.
	// (the look pass, 11-25: the reed flats and the carr read as mown lawn, the mangroves as bare soil; more moss,
	// litter and mud through them)
	{ id: "S1", letter: "u", name: "the Reed Flats", slopeRock: [96, 92, 80], ground: [98, 90, 58], groundAlt: [86, 88, 54], layers: { soil: 0.42, litter: 0.24, moss: 0.22, grass: 0.12 } },   // (round 11: a mown lawn from eye level; wet peat and dead stems)
	{ id: "S2", letter: "v", name: "the Mangrove Thickets", slopeRock: [80, 78, 70], ground: [70, 72, 50], groundAlt: [84, 78, 56], layers: { moss: 0.4, soil: 0.35, litter: 0.25 } },
	{ id: "S3", letter: "w", name: "the Rotting Boardwalks", slopeRock: [86, 80, 70], ground: [80, 74, 50], groundAlt: [70, 74, 46], layers: { soil: 0.42, moss: 0.36, litter: 0.22 } },
	{ id: "S4", letter: "x", name: "the Murk Pools", slopeRock: [76, 76, 66], ground: [60, 68, 42], groundAlt: [70, 74, 46], layers: { moss: 0.42, litter: 0.3, soil: 0.28 } },
	{ id: "S5", letter: "z", name: "the Bone Mounds", slopeRock: [104, 96, 84], ground: [112, 104, 86], groundAlt: [96, 92, 74], layers: { soil: 0.6, stones: 0.25, moss: 0.15 } },
	{ id: "S6", letter: "0", name: "the Willow Carr", slopeRock: [90, 88, 76], ground: [62, 74, 42], groundAlt: [74, 80, 48], layers: { moss: 0.42, litter: 0.3, soil: 0.2, grass: 0.08 } },   // (round 5: still a mown lawn under the alders; wet wood floor)
	// The Storm peaks (slice 6): its five sub-zones' palettes (cooks/biome-lightning.md 2.2), the Spire, P7 the Crown's
	// east face and its foothills down to the meadow.
	// (Storm look round 5: grey granite over ~0.4 linear and bluer than it is red is snow to M_IslandGround; the gorges' floors
	// and the Struck Crags drew white; at ~0.42 their granite read as pale concrete in the gorges, round 6. Granite's own
	// greys, ~0.33, no bluer than red.)
	{ id: "P1", letter: "!", name: "the Wind Passes", slopeRock: [70, 74, 82], ground: [124, 138, 106], groundAlt: [138, 146, 112], layers: { grass: 0.62, soil: 0.2, stones: 0.18 } },
	{ id: "P2", letter: "#", name: "the Cliff Paths", slopeRock: [58, 64, 72], ground: [76, 80, 80], groundAlt: [84, 84, 76], layers: { stones: 0.5, soil: 0.32, grass: 0.18 } },
	{ id: "P3", letter: "$", name: "the Rope Bridges", slopeRock: [72, 74, 78], ground: [86, 88, 86], groundAlt: [84, 86, 80], layers: { stones: 0.75, grass: 0.15, soil: 0.1 } },
	{ id: "P4", letter: "%", name: "the Struck Crags", slopeRock: [84, 84, 84], ground: [92, 90, 86], groundAlt: [106, 96, 76], layers: { stones: 1 } },
	{ id: "P5", letter: "&", name: "the Cliff Shrines", slopeRock: [80, 80, 82], ground: [88, 86, 82], groundAlt: [88, 84, 78], layers: { stones: 0.75, soil: 0.25 } },
	{ id: "P6", letter: "*", name: "the Spire", slopeRock: [56, 58, 64], ground: [70, 72, 78], groundAlt: [84, 86, 92], layers: { stones: 1 } },
	{ id: "P7", letter: "+", name: "the Crown's Foot", slopeRock: [84, 88, 94], ground: [112, 122, 96], groundAlt: [106, 108, 100], layers: { grass: 0.45, stones: 0.35, soil: 0.2 } },
	// The Desert (slice 7): its old land's sub-zones (Data/lands/desert.json zones), the White Pan apart; D6 the Reg new,
	// a stony plain down to the meadow.
	// (look round 1: from the air the old palette read as paint, a white pan, an orange erg, a red slab: toned to sand)
	{ id: "D1", letter: "=", name: "the Wreck Strand", slopeRock: [196, 174, 136], ground: [220, 204, 170], groundAlt: [204, 188, 154], layers: { sand: 0.88, stones: 0.12 } },
	{ id: "D2", letter: "?", name: "the Erg", slopeRock: [188, 148, 100], ground: [206, 166, 112], groundAlt: [194, 152, 98], layers: { sand: 1 } },
	{ id: "D3", letter: "@", name: "Oasis Reach", slopeRock: [176, 142, 100], ground: [201, 164, 110], groundAlt: [184, 148, 94], layers: { sand: 0.75, soil: 0.15, grass: 0.1 } },
	{ id: "DP", letter: "^", name: "the White Pan", slopeRock: [196, 186, 168], ground: [216, 208, 192], groundAlt: [204, 194, 176], layers: { sand: 0.9, stones: 0.1 } },
	{ id: "D4", letter: "<", name: "the Red Canyons", slopeRock: [150, 92, 66], ground: [158, 92, 64], groundAlt: [176, 112, 78], layers: { stones: 0.6, sand: 0.4 } },
	{ id: "D5", letter: ">", name: "the Haboob Wall", slopeRock: [150, 120, 90], ground: [140, 110, 82], groundAlt: [122, 94, 70], layers: { sand: 0.6, stones: 0.4 } },
	{ id: "D6", letter: "|", name: "the Reg", slopeRock: [160, 138, 106], ground: [176, 150, 112], groundAlt: [160, 136, 100], layers: { stones: 0.55, sand: 0.45 } },
	// The Graveyard (slice 8): its old land's sub-zones (Data/lands/graveyard.json zones), G5 the Downs new; its steep
	// ground chalk. The Wasteland (slice 9): its old island's (Data/lands/wasteland.json; ids W1.. as the Volcanic has
	// V1..), W6 the Spine's foot new; its greys kept a little warm of the snow gate.
	// (look round 1: the slopes turf-grey, the Spine's face a weathered chalk; at 201, 194, 178, twice the other lands', the
	// slope rock's strata drew every slope over 33 degrees as pale rippled stripes)
	{ id: "G1", letter: "(", name: "the Grave Fields", slopeRock: [104, 106, 92], ground: [110, 122, 94], groundAlt: [124, 132, 102], layers: { grass: 0.7, soil: 0.2, stones: 0.1 } },
	{ id: "G2", letter: ")", name: "the Mausoleum Rows", slopeRock: [104, 106, 92], ground: [102, 112, 90], groundAlt: [79, 91, 58], layers: { grass: 0.55, soil: 0.25, stones: 0.2 } },
	{ id: "G3", letter: "[", name: "the Bone Pits", slopeRock: [104, 106, 92], ground: [142, 144, 120], groundAlt: [154, 148, 136], layers: { stones: 0.45, sand: 0.3, soil: 0.25 } },
	{ id: "G4", letter: "]", name: "Chapel Heights", slopeRock: [104, 106, 92], ground: [94, 102, 80], groundAlt: [74, 80, 64], layers: { grass: 0.5, stones: 0.3, soil: 0.2 } },
	{ id: "G6", letter: "-", name: "the Spine's face", slopeRock: [128, 124, 114], ground: [138, 133, 124], groundAlt: [110, 106, 98], layers: { stones: 0.65, soil: 0.25, grass: 0.1 } },
	{ id: "G5", letter: "{", name: "the Downs", slopeRock: [104, 106, 92], ground: [112, 120, 92], groundAlt: [104, 112, 86], layers: { grass: 0.75, soil: 0.2, stones: 0.05 } },
	{ id: "W1", letter: "}", name: "the Withered Forest", slopeRock: [104, 100, 95], ground: [118, 112, 104], groundAlt: [104, 99, 92], layers: { litter: 0.45, stones: 0.25, soil: 0.3 } },
	{ id: "W2", letter: ";", name: "the Grey Strand", slopeRock: [104, 100, 95], ground: [210, 202, 186], groundAlt: [168, 162, 152], layers: { sand: 0.8, stones: 0.2 } },
	{ id: "W3", letter: ":", name: "the Quire", slopeRock: [104, 100, 95], ground: [168, 164, 156], groundAlt: [150, 146, 140], layers: { stones: 0.5, sand: 0.2, soil: 0.2, grass: 0.1 } },
	{ id: "W4", letter: ",", name: "the Rift Fields", slopeRock: [98, 94, 98], ground: [150, 146, 148], groundAlt: [132, 128, 134], layers: { stones: 0.6, sand: 0.25, soil: 0.15 } },
	{ id: "W5", letter: ".", name: "the Gauntlet Road", slopeRock: [104, 100, 95], ground: [201, 194, 181], groundAlt: [188, 181, 168], layers: { stones: 0.7, sand: 0.3 } },
	{ id: "W6", letter: "/", name: "the Spine's foot", slopeRock: [104, 100, 95], ground: [128, 123, 116], groundAlt: [110, 105, 98], layers: { stones: 0.6, soil: 0.4 } },
	{ id: "meadow", letter: "M", name: "Hearthmoot's meadow", ground: [92, 132, 62], groundAlt: [106, 140, 67], layers: { grass: 0.93, soil: 0.07 } },
	{ id: "city", letter: "C", name: "Hearthmoot's walls", ground: [92, 130, 62], groundAlt: [104, 137, 65], layers: { grass: 0.9, soil: 0.1 } },
	{ id: "yards", letter: "Y", name: "Hearthmoot's yards", ground: [90, 126, 62], groundAlt: [101, 132, 65], layers: { grass: 0.93, soil: 0.07 } },
	{ id: "seabed", letter: "~", name: "the sea floor", ground: [176, 164, 124], groundAlt: [150, 144, 112], layers: { sand: 0.9, stones: 0.1 } },
	{ id: "deep", letter: "D", name: "the deep sea floor", ground: [34, 46, 56], groundAlt: [30, 40, 50], layers: { sand: 0.6, stones: 0.4 } },
];
// Which biome each zone letter is (the lands' first-pass letters, the Volcanic's and the Tundra's sub-zones, the meadow,
// the city, the yards, the sea floor).
const ZONE_BIOME = { "1": "ocean", "2": "ocean", "3": "ocean", "4": "ocean", "5": "ocean", "6": "ocean", "7": "ocean", "8": "wasteland", "9": "volcanic",
	a: "volcanic", b: "volcanic", c: "volcanic", d: "volcanic", e: "volcanic", f: "volcanic", g: "tundra", h: "tundra", i: "tundra", j: "tundra", k: "tundra", l: "tundra", m: "volcanic", n: "tundra",
	o: "forest", p: "forest", q: "forest", r: "forest", s: "forest", t: "forest", u: "swamp", v: "swamp", w: "swamp", x: "swamp", z: "swamp", "0": "swamp",
	"!": "storm_peaks", "#": "storm_peaks", "$": "storm_peaks", "%": "storm_peaks", "&": "storm_peaks", "*": "storm_peaks", "+": "storm_peaks",
	"=": "desert", "?": "desert", "@": "desert", "^": "desert", "<": "desert", ">": "desert", "|": "desert",
	"(": "graveyard", ")": "graveyard", "[": "graveyard", "]": "graveyard", "{": "graveyard", "-": "graveyard",
	"}": "wasteland", ";": "wasteland", ":": "wasteland", ",": "wasteland", ".": "wasteland", "/": "wasteland", M: "meadow", C: "meadow", Y: "meadow", "~": "ocean", D: "ocean" };
const land = {
	_comment: "Generated by Tools/terrain/round_ground.mjs from the signed-off layout (Tools/terrain/round_island.mjs; edit the scripts, not this file). The round island as one runtime heightfield land on its own map (map): 4 m samples in island_ground.bin (zlib: uint16 heights = offset + m x unitsPerMetre, then a surface byte each), built as procedural-mesh chunks, full detail near you and coarser far off (lod), with collision only near players. Zones by letter: one per land (each land's slice replaces its first-pass ground later), the meadow (M), Hearthmoot's hill top (C), the sea floor (~); zoneBiomes says which biome each letter is.",
	id: "island", biome: "meadow", name: "the round island", map: MAP,
	origin: [0, 0, 0], mapCentre: [0, 0], seed: 11, grid: STEP, chunk: 200, drawDistance: 1400000, chunksPerFrame: 6, seaFloor: SEA_FLOOR, edgeFall: [600, -60],
	heightfield: { file: "island_ground.bin", x0: -HALF, y0: -HALF, step: STEP, samples: N, unitsPerMetre: UNITS, offset: OFFSET, surface: true, compressed: "zlib", rawBytes: bytes.length },
	lod: { _comment: "Far detail levels (WRLand): a chunk this far (m) from your view uses every 2nd, 4th, 8th sample; collision only within collisionRange m of a player.", ranges: [700, 1600, 3600], collisionRange: 600 },
	zoneGrid: { cell: CELL, x0: -HALF, y0: -HALF, width: GW, height: GW, rows },
	zoneBlend: 40,
	// soft patches of the zones' second colours (WRLand HfGround; the default 34 m switch read as camouflage from the air)
	groundPatch: { scale: 80, soft: 0.55, farBlend: 1 },
	// the wet band along the shores (WRLand HfGround: m over the sea / the lake's level, how dark at the water's edge)
	// (shown: the sea draws its edge ~0.75 m over its level, its material's lift and waves: the band runs from there up
	// the beach past the strand line)
	wetShore: { sea: 0.9, shown: 0.75, lake: 0.5, dark: 0.55 },
	// (round 9) moss on the dry ground beside the stream and the lake's bank: one sample out, a little (WRLand HfLayers;
	// at 2 samples and 0.7 it drew a pale lime band stepped along both sides of the stream)
	dampMoss: [1, 0.25],
	// (round 10) the soft surfaces (areas: snow, moss, cinder; the stream's bed and bank) blended over a ragged ring this
	// many metres round each sample (WRLand HfSoftRing): their edges stepped along the 4 m samples.
	surfaceBlend: 7,
	zoneBiomes: ZONE_BIOME,
	groundMaterial: "/Game/Terrain/M_IslandGround.M_IslandGround",
	// Each zone carries its own biome: zoneBiomes is a JSON object, and the game matches its keys without case ("c" = "C").
	zones: ZONES.map((z) => ({ id: z.id, letter: z.letter, name: z.name, biome: ZONE_BIOME[z.letter], ground: z.ground, groundAlt: z.groundAlt, ...(z.slopeRock ? { slopeRock: z.slopeRock } : {}), rough: 0.9, ...(z.speck ? { speck: z.speck } : {}), layers: z.layers })),
	surfaces: [
		{ id: "bed", class: SURF.bed, soft: 1, color: [176,168,146], rough: 0.55, layers: { stones: 0.85, sand: 0.15 } },
		// (round 9: its moss layer drew a lime stripe round the lake and down the stream: the water's edge mud and trodden grass)
		{ id: "bank", class: SURF.bank, soft: 1, color: [152,146,108], rough: 0.75, layers: { grass: 0.45, soil: 0.2, stones: 0.25, sand: 0.1 } },
		{ id: "sand", class: SURF.sand, color: [182, 168, 134], rough: 0.8, layers: { sand: 1 } },
		{ id: "shore_rock", class: SURF.shore_rock, color: [110, 106, 100], rough: 0.8, layers: { stones: 0.9, sand: 0.1 } },
		{ id: "verge", class: SURF.verge, color: [104, 112, 70], rough: 0.85, layers: { grass: 0.55, soil: 0.3, stones: 0.15 } },
		{ id: "road", class: SURF.road, color: [118, 104, 79], rough: 0.9, layers: { soil: 0.5, stones: 0.5 } },
		{ id: "snow_road", class: SURF.snow_road, color: [204, 210, 218], rough: 0.8, layers: { sand: 0.85, stones: 0.15 } },
		{ id: "main_road", class: SURF.main_road, color: [132, 124, 108], rough: 0.85, layers: { stones: 0.8, soil: 0.2 } },
		{ id: "plaza", class: SURF.plaza, color: [150, 142, 124], rough: 0.85, layers: { stones: 0.9, sand: 0.1 } },
		{ id: "lake_bed", class: SURF.lake_bed, color: [92, 96, 74], rough: 0.5, layers: { soil: 0.5, moss: 0.3, sand: 0.2 } },
		{ id: "cobble", class: SURF.cobble, color: [128, 122, 112], rough: 0.8, layers: { stones: 0.95, sand: 0.05 } },
		{ id: "wheat", class: SURF.wheat, color: [206, 176, 86], rough: 0.9, layers: { grass: 0.6, soil: 0.4 } },
		{ id: "wheat2", class: SURF.wheat2, color: [178, 148, 70], rough: 0.9, layers: { grass: 0.5, soil: 0.5 } },
		{ id: "barley", class: SURF.barley, color: [178, 178, 104], rough: 0.9, layers: { grass: 0.7, soil: 0.3 } },
		{ id: "barley2", class: SURF.barley2, color: [150, 154, 88], rough: 0.9, layers: { grass: 0.6, soil: 0.4 } },
		{ id: "greens", class: SURF.greens, color: [70, 124, 46], rough: 0.9, layers: { grass: 0.8, soil: 0.2 } },
		{ id: "greens2", class: SURF.greens2, color: [86, 70, 50], rough: 0.95, layers: { soil: 0.9, grass: 0.1 } },
		{ id: "ploughed", class: SURF.ploughed, color: [96, 72, 50], rough: 0.95, layers: { soil: 1 } },
		{ id: "ploughed2", class: SURF.ploughed2, color: [78, 58, 42], rough: 0.95, layers: { soil: 1 } },
		{ id: "fallow", class: SURF.fallow, color: [126, 146, 72], rough: 0.9, layers: { grass: 0.8, soil: 0.2 } },
		{ id: "fallow2", class: SURF.fallow2, color: [118, 136, 66], rough: 0.9, layers: { grass: 0.8, soil: 0.2 } },
		{ id: "ash", class: SURF.ash, soft: 1, color: [74, 80, 94], rough: 0.95, layers: { stones: 0.55, sand: 0.3, soil: 0.15 } },
		{ id: "black_sand", class: SURF.black_sand, color: [56, 54, 57], rough: 0.85, layers: { sand: 0.7, stones: 0.3 } },
		{ id: "pahoehoe", class: SURF.pahoehoe, soft: 1, color: [72, 70, 74], rough: 0.55, layers: { stones: 0.8, soil: 0.2 } },
		{ id: "aa", class: SURF.aa, soft: 1, color: [84, 78, 76], rough: 0.95, layers: { stones: 1 } },
		{ id: "obsidian", class: SURF.obsidian, soft: 1, color: [58, 56, 66], rough: 0.55, layers: { stones: 1 } },
		// (round 14: bright enough that M_IslandGround took it for snow and drew the snow's texture, smooth pale sand; a
		// crust of stones, just under that)
		{ id: "sulfur", class: SURF.sulfur, soft: 1, color: [192, 168, 72], rough: 0.85, layers: { stones: 0.65, sand: 0.35 } },
		// (round 14) altered clay, bleached pale by the steam
		{ id: "steam_ground", class: SURF.steam_ground, soft: 1, color: [170, 168, 160], rough: 0.8, layers: { sand: 0.5, soil: 0.5 } },
		{ id: "acid", class: SURF.acid, color: [60, 118, 108], rough: 0.25, layers: { sand: 1 } },
		{ id: "basalt", class: SURF.basalt, soft: 1, color: [80, 78, 80], rough: 0.85, layers: { stones: 0.9, soil: 0.1 } },
		{ id: "scoria", class: SURF.scoria, soft: 1, color: [98, 50, 38], rough: 0.95, layers: { stones: 0.7, sand: 0.3 } },
		{ id: "cinder", class: SURF.cinder, soft: 1, color: [94, 84, 76], rough: 0.95, layers: { soil: 0.5, stones: 0.5 } },
		{ id: "cinder_grass", class: SURF.cinder_grass, soft: 1, color: [80, 90, 54], rough: 0.9, layers: { grass: 0.6, soil: 0.4 } },
		{ id: "kipuka", class: SURF.kipuka, soft: 1, color: [72, 90, 60], rough: 0.9, layers: { litter: 0.5, moss: 0.3, grass: 0.2 } },
		// (round 11: the lava ground was flat salmon orange, a painted pad at the river's head and on the beach at its mouth;
		// the river's own sheet glows, its ground is the dark crust it cooled to)
		{ id: "lava", class: SURF.lava, color: [66, 36, 30], rough: 0.6, layers: { stones: 1 } },
		{ id: "lava_crust", class: SURF.lava_crust, color: [66, 60, 58], rough: 0.95, layers: { stones: 1 } },
		{ id: "snow", class: SURF.snow, soft: 1, color: [238, 242, 245], rough: 0.8, layers: { sand: 0.9, stones: 0.1 } },
		{ id: "snow_forest", class: SURF.snow_forest, soft: 1, color: [214, 222, 224], rough: 0.85, layers: { sand: 0.6, litter: 0.4 } },
		{ id: "old_snow", class: SURF.old_snow, soft: 1, color: [176, 176, 170], rough: 0.88, layers: { sand: 0.55, soil: 0.25, grass: 0.1, stones: 0.1 } },
		// (round 12: pale grey-blue, the ground took it for snow and drew the snow texture on it; its stones showed as
		// gravel) dark clear ice, smooth (round 14: at 0.22 the ground ignored it and drew the sand's grain matte, grey
		// concrete; under 0.14 M_IslandGround draws it as black ice, glossy, cracked)
		{ id: "lake_ice", class: SURF.lake_ice, soft: 1, color: [74, 110, 138], rough: 0.06, layers: { sand: 1 } },
		{ id: "glacier", class: SURF.glacier, soft: 1, color: [198, 222, 238], rough: 0.3, layers: { sand: 0.8, stones: 0.2 } },
		{ id: "crevasse", class: SURF.crevasse, color: [92, 148, 200], rough: 0.4, layers: { stones: 1 } },
		{ id: "thaw_moss", class: SURF.thaw_moss, soft: 1, color: [104, 106, 72], rough: 0.9, layers: { moss: 0.6, grass: 0.2, soil: 0.2 } },
		{ id: "shingle", class: SURF.shingle, color: [120, 124, 126], rough: 0.85, layers: { stones: 1 } },
		// (round 11: its stones showed through the blue in dark blotches across Skaldrith's cirque floor) smooth blue ice
		// (round 14: matte, the far wash dappled it in dark blotches) polished: M_IslandGround's clear ice (rough under 0.14)
		{ id: "ice", class: SURF.ice, soft: 1, color: [140, 184, 216], rough: 0.08, layers: { sand: 1 } },
		{ id: "dune", class: SURF.dune, soft: 1, color: [190, 176, 128], rough: 0.88, layers: { sand: 0.85, grass: 0.15 } },
		{ id: "marsh", class: SURF.marsh, soft: 1, color: [94, 104, 68], rough: 0.6, layers: { moss: 0.5, soil: 0.5 } },
		// (slices 4-5: the forest's roads and trails, packed earth under leaves; blended over a third of the ring, as wide as
		// they are: over the whole ring a 6 m road was a pale band 20 m across)
		{ id: "trail", class: SURF.trail, soft: 0.35, color: [60, 50, 34], rough: 0.92, layers: { soil: 0.62, litter: 0.38 } },
		// (round 9: glossy brown, it took the sky's colour and read purple across the swamp from afar)
		{ id: "mud", class: SURF.mud, soft: 1, color: [56, 62, 38], rough: 0.78, layers: { soil: 0.6, moss: 0.25, litter: 0.15 } },
		{ id: "quag", class: SURF.quag, soft: 1, color: [96, 96, 88], rough: 0.18, layers: { soil: 0.8, sand: 0.2 } },
		// (11-25: the Bloodmoss Dome's garnet sphagnum in the ground itself; as raised red discs it read as plastic)
		{ id: "bloodmoss", class: SURF.bloodmoss, soft: 1, color: [104, 34, 32], rough: 0.92, layers: { moss: 0.75, soil: 0.25 } },
		// (11-26: the Weeping Wall's cliff round its falls, wet dark rock, stained with the falls' iron)
		{ id: "wall_rock", class: SURF.wall_rock, color: [74, 60, 52], rough: 0.6, layers: { stones: 0.75, soil: 0.25 } },
		// (11-26: the swamp's places in the ground: the Salt Lick's grey crust, the Frozen Bog's dark ice, the rookery's
		// droppings staining the mud)
		{ id: "salt_crust", class: SURF.salt_crust, color: [150, 144, 128], rough: 0.85, layers: { sand: 0.7, soil: 0.3 } },
		{ id: "bog_ice", class: SURF.bog_ice, color: [92, 104, 112], rough: 0.12, layers: { sand: 0.6, soil: 0.4 } },
		// The Desert's ground (slice 7), its old land's colours (Data/lands/desert.json surfaces): sand it is (the island's
		// ground keeps warm bright ground off its snow, M_IslandGround's SnowCool).
		{ id: "d_wetsand", class: SURF.d_wetsand, soft: 1, color: [168, 151, 122], rough: 0.35, layers: { sand: 1 } },
		{ id: "d_salt", class: SURF.d_salt, soft: 1, color: [212, 206, 192], rough: 0.6, layers: { sand: 0.9, stones: 0.1 } },
		{ id: "d_brine", class: SURF.d_brine, soft: 1, color: [184, 178, 164], rough: 0.4, layers: { sand: 1 } },
		// (Desert look round 5: the Wreck Strand's and Oasis Reach's wide grass and oasis ground drew as olive and green
		// grassland; the Old Island had them sand with a speck of green. Sand-coloured again, the grass a thin share.)
		{ id: "d_grass", class: SURF.d_grass, soft: 1, color: [210, 194, 154], rough: 0.92, layers: { sand: 0.8, grass: 0.2 } },
		{ id: "d_softsand", class: SURF.d_softsand, soft: 1, color: [206, 166, 112], rough: 0.94, layers: { sand: 1 } },
		{ id: "d_slipface", class: SURF.d_slipface, soft: 1, color: [190, 150, 98], rough: 0.96, layers: { sand: 1 } },
		{ id: "d_shellgrit", class: SURF.d_shellgrit, soft: 1, color: [216, 200, 168], rough: 0.9, layers: { sand: 0.7, stones: 0.3 } },
		{ id: "d_quicksand", class: SURF.d_quicksand, soft: 1, color: [122, 100, 70], rough: 0.22, layers: { sand: 0.6, soil: 0.4 } },
		{ id: "d_oasis", class: SURF.d_oasis, soft: 1, color: [184, 154, 104], rough: 0.88, layers: { sand: 0.6, soil: 0.25, grass: 0.15 } },
		{ id: "d_gravel", class: SURF.d_gravel, soft: 1, color: [168, 150, 122], rough: 0.9, layers: { stones: 0.8, sand: 0.2 } },
		{ id: "d_hardpan", class: SURF.d_hardpan, soft: 1, color: [214, 206, 190], rough: 0.6, layers: { sand: 0.8, stones: 0.2 } },
		{ id: "d_crack", class: SURF.d_crack, color: [168, 158, 140], rough: 0.8, layers: { sand: 0.6, stones: 0.4 } },
		{ id: "d_redrock", class: SURF.d_redrock, soft: 1, color: [150, 86, 60], rough: 0.86, layers: { stones: 0.8, sand: 0.2 } },
		{ id: "d_slot", class: SURF.d_slot, soft: 1, color: [200, 138, 90], rough: 0.92, layers: { sand: 0.7, stones: 0.3 } },
		// (look round 7: at 0.18 it mirrored the sky, a white sheet down the canyon's floor) dull, sand-scoured
		{ id: "d_glass", class: SURF.d_glass, color: [40, 50, 40], rough: 0.6, layers: { stones: 1 } },
		{ id: "d_pavement", class: SURF.d_pavement, soft: 1, color: [110, 90, 72], rough: 0.7, layers: { stones: 0.9, sand: 0.1 } },
		{ id: "d_blown", class: SURF.d_blown, soft: 1, color: [176, 138, 96], rough: 0.94, layers: { sand: 1 } },
		{ id: "d_nitre", class: SURF.d_nitre, soft: 1, color: [206, 202, 192], rough: 0.7, layers: { sand: 0.7, stones: 0.3 } },
		{ id: "d_plaza", class: SURF.d_plaza, color: [204, 196, 178], rough: 0.7, layers: { stones: 0.8, sand: 0.2 } },
		{ id: "d_spine", class: SURF.d_spine, soft: 1, color: [154, 140, 120], rough: 0.86, layers: { stones: 0.7, sand: 0.3 } },
		// The Storm peaks' ground (slice 6), as its old landscape's bands (M_StormAuto).
		// (look round 7: pale and mottled in the sun on the open ground, it read as wet sand) darker, soil and a little grass
		// in it
		{ id: "p_scree", class: SURF.p_scree, soft: 1, color: [64, 68, 72], rough: 0.9, layers: { stones: 0.55, soil: 0.3, grass: 0.15 } },
		{ id: "p_granite", class: SURF.p_granite, soft: 1, color: [88, 85, 80], rough: 0.85, layers: { stones: 1 } },
		{ id: "p_lichen", class: SURF.p_lichen, soft: 1, color: [120, 108, 80], rough: 0.88, layers: { stones: 0.85, moss: 0.15 } },
		{ id: "p_snow", class: SURF.p_snow, soft: 1, color: [206, 214, 222], rough: 0.8, layers: { sand: 0.9, stones: 0.1 } },
		// (look round 7: at 0.16-0.32 its steep faces caught the sky as a white sheen) dark, dulled by the wind's sand
		{ id: "p_glass", class: SURF.p_glass, color: [44, 50, 56], rough: 0.55, layers: { stones: 1 } },
		{ id: "p_rye", class: SURF.p_rye, soft: 1, color: [190, 170, 100], rough: 0.9, layers: { grass: 0.7, soil: 0.3 } },
		// The Graveyard's ground (slice 8; its old land's colours, the whites kept warm of the snow gate)
		// (look round 1: chalk, bone, lime and the cliffs in stone and soil, a shade darker: in the sand layer, at 210-230, they
		// drew the sand's ripples as pale stripes over every bank and slope they lay on)
		{ id: "g_chalk", class: SURF.g_chalk, soft: 1, color: [196, 190, 174], rough: 0.9, layers: { stones: 0.6, soil: 0.3, grass: 0.1 } },
		{ id: "g_soil", class: SURF.g_soil, soft: 1, color: [59, 53, 48], rough: 0.95, layers: { soil: 0.9, litter: 0.1 } },
		{ id: "g_bone", class: SURF.g_bone, soft: 1, color: [190, 182, 162], rough: 0.9, layers: { stones: 0.7, soil: 0.3 } },
		{ id: "g_lime", class: SURF.g_lime, soft: 1, color: [214, 210, 198], rough: 0.95, layers: { stones: 0.5, soil: 0.5 } },
		{ id: "g_pave", class: SURF.g_pave, color: [180, 174, 160], rough: 0.86, layers: { stones: 0.85, moss: 0.15 } },
		{ id: "g_shingle", class: SURF.g_shingle, soft: 1, color: [156, 150, 136], rough: 0.8, layers: { stones: 0.8, sand: 0.2 } },
		{ id: "g_cliff", class: SURF.g_cliff, soft: 1, color: [176, 172, 160], rough: 0.88, layers: { stones: 1 } },
		{ id: "g_bed", class: SURF.g_bed, soft: 1, color: [122, 119, 108], rough: 0.45, layers: { stones: 0.6, soil: 0.4 } },
		{ id: "g_asphodel", class: SURF.g_asphodel, soft: 1, color: [124, 132, 102], rough: 0.9, layers: { grass: 0.85, soil: 0.15 } },
		{ id: "g_grey", class: SURF.g_grey, soft: 1, color: [154, 148, 136], rough: 0.95, layers: { soil: 0.5, stones: 0.3, grass: 0.2 } },
		{ id: "g_litter", class: SURF.g_litter, soft: 1, color: [42, 36, 32], rough: 0.95, layers: { litter: 0.8, soil: 0.2 } },
		// The Wasteland's (slice 9)
		{ id: "w_glass", class: SURF.w_glass, color: [11, 10, 16], rough: 0.2, layers: { stones: 1 } },
		{ id: "w_burnt", class: SURF.w_burnt, soft: 1, color: [40, 38, 37], rough: 0.95, layers: { soil: 0.6, litter: 0.4 } },
		{ id: "w_blacksand", class: SURF.w_blacksand, soft: 1, color: [44, 44, 48], rough: 0.4, layers: { sand: 1 } },
		{ id: "w_crack", class: SURF.w_crack, soft: 1, color: [124, 121, 118], rough: 0.95, layers: { stones: 0.6, soil: 0.4 } },
		{ id: "w_shingle", class: SURF.w_shingle, soft: 1, color: [122, 124, 124], rough: 0.85, layers: { stones: 0.65, sand: 0.35 } },
		// The Ocean's ground (slice 10; its old land's colours, the whites kept warm of the snow gate)
		{ id: "o_wetsand", class: SURF.o_wetsand, soft: 1, color: [200, 192, 174], rough: 0.4, layers: { sand: 1 } },
		{ id: "o_shelf", class: SURF.o_shelf, soft: 1, color: [196, 160, 104], rough: 0.82, layers: { stones: 0.7, sand: 0.3 } },
		{ id: "o_wetrock", class: SURF.o_wetrock, color: [46, 46, 44], rough: 0.35, layers: { stones: 1 } },
		// (survey 1: the old teal read as paint on the dry shelf: its pools are wet hollows in the rock, the sea's water in them
		// at high tide)
		{ id: "o_pool", class: SURF.o_pool, soft: 1, color: [70, 88, 84], rough: 0.3, layers: { stones: 0.7, sand: 0.3 } },
		{ id: "o_terrace", class: SURF.o_terrace, soft: 1, color: [156, 130, 96], rough: 0.9, layers: { soil: 0.5, stones: 0.3, grass: 0.2 } },
		{ id: "o_salt", class: SURF.o_salt, soft: 1, color: [226, 220, 206], rough: 0.6, layers: { sand: 1 } },
		{ id: "o_shallows", class: SURF.o_shallows, soft: 1, color: [226, 218, 200], rough: 0.9, layers: { sand: 1 } },
		{ id: "o_kelp", class: SURF.o_kelp, soft: 1, color: [152, 144, 102], rough: 0.9, layers: { sand: 0.6, stones: 0.4 } },
		{ id: "o_barren", class: SURF.o_barren, soft: 1, color: [118, 104, 120], rough: 0.85, layers: { stones: 1 } },
		{ id: "o_reef", class: SURF.o_reef, soft: 1, color: [222, 210, 188], rough: 0.8, layers: { stones: 0.6, sand: 0.4 } },
		{ id: "o_slope", class: SURF.o_slope, soft: 1, color: [186, 176, 152], rough: 0.85, layers: { sand: 0.6, stones: 0.4 } },
		{ id: "o_wall", class: SURF.o_wall, color: [62, 68, 72], rough: 0.8, layers: { stones: 1 } },
		{ id: "o_ooze", class: SURF.o_ooze, soft: 1, color: [30, 36, 42], rough: 0.95, layers: { soil: 1 } },
		{ id: "o_granite", class: SURF.o_granite, color: [140, 136, 128], rough: 0.85, layers: { stones: 1 } },
		{ id: "o_oyster", class: SURF.o_oyster, soft: 1, color: [94, 88, 72], rough: 0.55, layers: { soil: 0.6, stones: 0.4 } },
		// (survey 1: the old coast road was the island's dark road class, a jagged dark band across the White Strand: a pale
		// trodden track in the sand, soft-edged)
		{ id: "o_road", class: SURF.o_road, soft: 1, color: [196, 184, 156], rough: 0.92, layers: { sand: 0.6, stones: 0.4 } },
		{ id: "guano", class: SURF.guano, color: [128, 124, 112], rough: 0.9, layers: { soil: 0.6, sand: 0.4 } },
		{ id: "steppe", class: SURF.steppe, soft: 1, color: [168, 148, 96], rough: 0.92, layers: { grass: 0.75, soil: 0.25 } },
		{ id: "ash_pale", class: SURF.ash_pale, soft: 1, color: [118, 118, 122], rough: 0.95, layers: { soil: 0.5, stones: 0.25, sand: 0.25 } },
		{ id: "charcoal", class: SURF.charcoal, color: [78, 74, 72], rough: 0.95, layers: { soil: 0.6, litter: 0.4 } },
		// (round 14: tan, and blended into the snow through brown, each patch read as a burn mark from the air) grey stone,
		// lichen on it
		{ id: "lichen_rock", class: SURF.lichen_rock, soft: 1, color: [146, 145, 138], rough: 0.85, layers: { stones: 0.85, moss: 0.15 } },
		{ id: "pumice", class: SURF.pumice, soft: 1, color: [112, 109, 104], rough: 0.9, layers: { stones: 0.6, sand: 0.4 } },
		{ id: "moraine", class: SURF.moraine, soft: 1, color: [170, 172, 176], rough: 0.85, layers: { stones: 0.7, sand: 0.3 } },
		{ id: "copper", class: SURF.copper, soft: 1, color: [52, 84, 72], rough: 0.6, layers: { stones: 1 } },
		{ id: "oxide", class: SURF.oxide, color: [116, 66, 40], rough: 0.85, layers: { sand: 0.5, stones: 0.5 } },
		// (round 14: a blue-grey network across the Snow Flats, a tiled floor from the air) the frost cracks' troughs a
		// shade under the snow, a little grit in them
		{ id: "snow_crack", class: SURF.snow_crack, color: [200, 210, 222], rough: 0.8, layers: { sand: 0.85, stones: 0.15 } },
		{ id: "moss_crack", class: SURF.moss_crack, color: [86, 90, 62], rough: 0.9, layers: { moss: 0.5, soil: 0.5 } },
	],
	// (ice: the steep faces of these surfaces, glacier and ice, show ice not the zone's rock: WRLand SlopeIce; round 11 a
	// little brighter, so the ground material keeps its snow and ice texture there: darker, the cirque's walls took the
	// rock texture in dark smudges)
	slopeRock: { color: [88, 84, 80], fromDeg: 33, toDeg: 47, ledge: [96, 112, 70], ice: [196, 218, 236], iceClasses: [SURF.lake_ice, SURF.glacier, SURF.crevasse, SURF.ice],
		// (the forest's steep ground grown as rock walls like the Tundra's ice, WRLandCaves: every surface there, 255; the
		// basalt ones, the Great Falls' bowl, dark basalt, the rest its earth and sandstone)
		rockWallClasses: [255], rockWallBasalt: [SURF.basalt], rockWallBiome: "forest",
		// (the Weeping Wall's scoured cliff round its falls grows rock walls in the swamp too, from the land caves' 44 degrees)
		rockWallAnywhere: [SURF.wall_rock],
		// (the memory pass, 11-25: from 44 degrees the forest's steep banks and slopes took ~1,000 rock cubes, 1 GB on a
		// client with the new caves; its cliffs are steeper)
		rockWallFrom: 52,
		// (12-02: no wall out of the Severance's floor, round its gate nor the layers' trenches: one closed the gate's passage)
		noWallClasses: [SURF.p_scree] },
	// The Volcanic's lava river (WRRoundIsland draws it, molten): its points with the surface level (m), and its width.
	lava: { width: FF.LAVA_WIDTH, river: lavaLine.filter((p) => Math.hypot(p[0], p[1]) < coastAt(bearingOf(p[0], p[1])) - 10).map((p) => [Math.round(p[0]), Math.round(p[1]), +p[2].toFixed(2)]) },
	lake: { level: LAKE_LEVEL, at: RI.lakeAt.map(Math.round), outline: lakeOutline.map((p) => p.map(Math.round)),
		// The stream's points with its water's level (m): 0.4 m over its bed, down from the lake to the sea.
		stream: (() => { let L = 0; return stream.map((p, i) => { if (i) L += Math.hypot(p[0] - stream[i - 1][0], p[1] - stream[i - 1][1]); const s = L / streamLen; return [Math.round(p[0]), Math.round(p[1]), +(LAKE_LEVEL - 0.6 - (LAKE_LEVEL - 0.6 + 1.2) * Math.pow(s, 0.85) + 0.4).toFixed(2)]; }); })() },
	buildFirst: [[0, 0], ...trunks.map((t) => t.gate.map(Math.round))],
	// Until each land's own camps are built (its slice), everyone starts in Hearthmoot (WRGameMode: world.cityStartTag).
	// Hearthmoot's camps (everyone whose path's land isn't built yet starts there), then each built land's three wake-up camps
	// on its coast (tagged with its biome: WRGameMode starts a new player of its path there), each looking out to sea, the
	// middle one with the starter stations.
	caves: CAVES.map((c) => {
		const R2 = (v) => Math.round(v * 100) / 100;
		const shape = (q) => q.k === "tube" ? { k: "tube", role: q.role, p: q.p.map((p) => p.map(R2)) } : q.k === "hall" ? { k: "hall", role: q.role, c: q.c.map(R2), r: q.r.map(R2), yaw: R2(q.yaw), h: R2(q.h) } : q.p ? { k: q.k, role: q.role, p: q.p.map((p) => p.map(R2)) } : q.k === "pillar" ? { k: "pillar", role: q.role, c: q.c.map(R2), r: R2(q.r), z: q.z.map(R2) } : q.k === "dish" ? { k: "dish", role: q.role, c: q.c.map(R2), r: q.r.map(R2), yaw: R2(q.yaw), d: R2(q.d) } : { k: "shaft", role: q.role, under: q.under, c: q.c.map(R2), r: R2(q.r), z: q.z.map(R2), ...(q.talus ? { talus: q.talus.map(R2) } : {}) };
		return { id: c.id, name: c.name, biome: c.biome, ...(c.room ? { room: c.room } : {}), ...(c.site ? { site: c.site, theme: c.theme } : {}), dir: c.dir.map((v) => +v.toFixed(4)), mouth: c.mouth.map(R2), hall: c.main.c.map(R2),
			...(c.cavern ? { cavern: true } : {}), ...(c.bench ? { bench: c.bench } : {}), ...(c.brow ? { brow: c.brow } : {}), shapes: c.shapes.map(shape), feats: c.feats, lights: c.lights, spots: c.spots };
	}),
	// (round 14) open crevasses cut into the ground (WRLandCaves draws them): each field's frame (u across, v down the
	// slope) and its slots [x, y, half length, half width, depth, ramp] (m)
	crevasses: CREVASSES,
	underground: { _comment: "Where a body is rightly under the ground (no rescue): every cave's passages, chambers and skylights, [x1, y1, x2, y2, r] m.", ways: CAVES.flatMap((c) => c.shapes.flatMap((q) => {
		if (q.k === "fill" || q.k === "pillar" || q.k === "dish") return [];
		if (q.k === "tube") return q.p.slice(1).map((p, i) => [q.p[i][0], q.p[i][1], p[0], p[1], p[3] + 1.5]);
		if (q.k === "hall") { const a = q.yaw * Math.PI / 180, e = Math.max(0, q.r[0] - q.r[1]); return [[q.c[0] - Math.cos(a) * e, q.c[1] - Math.sin(a) * e, q.c[0] + Math.cos(a) * e, q.c[1] + Math.sin(a) * e, q.r[1] + 1.5]]; }
		return [[q.c[0], q.c[1], q.c[0], q.c[1], q.r + 1]];
	}).map((w) => w.map((v) => +v.toFixed(1)))).concat(CREVASSES.flatMap((f) => f.slots.map(([x, y, L, W, , R]) =>
		// (round 14: a crevasse's floor is under the ground's own level)
		[x - f.v[0] * (L + R), y - f.v[1] * (L + R), x + f.v[0] * (L + R), y + f.v[1] * (L + R), W + 1.5].map((q) => +q.toFixed(1)))))
		.concat(HOURHOLD ? HOURHOLD.caps.map((w) => w.map((v) => +v.toFixed(1))) : [])
		.concat(GW_UNDER.map((w) => w.map((v) => +v.toFixed(1))))
		.concat(OC_UNDER.map((w) => w.map((v) => +v.toFixed(1))))
		.concat(CR_UNDER.map((w) => w.map((v) => +v.toFixed(1)))) },
	camps: { tag: "hearthmoot", safeRadius: 40, stationsAt: -1, list: [[0, 34, 0], [30, -17, 120], [-30, -17, 240]],
		// (slices 8-9 left the Graveyard and the Wasteland out: Necromancy and Void players woke at Hearthmoot, their camps
		// with no starts, safe zones or stations)
		groups: ["volcanic", "tundra", "forest", "swamp", "storm_peaks", "desert", "graveyard", "wasteland", "ocean"].map((id) => ({ tag: id, safeRadius: 40, stationsAt: -1,
			list: RI.byId[id].camps.map((c) => { const p = Array.isArray(c) ? c : c.at; return [Math.round(p[0]), Math.round(p[1]), Math.round(Math.atan2(p[1], p[0]) * 180 / Math.PI)]; }) }))
			// (12-02, the layers: the Arcane and the Spore players wake in a hall under the ground, the content scripts' "start"
			// in their cuts files: a 4th number, the floor; no starter stations: 12-27, every camp had a forge, an armourer, an alchemy table and a workbench standing free, and a survivor should build their own; the Wind players on the
			// waking isle over the north coast, sky_content.mjs's, its floor the isle's top)
			.concat(["crystal", "fungal", "sky_islands"].map((layer) => { const f = path.join(root, `Saved/RoundIsland/${layer}_cuts.json`); const st = fs.existsSync(f) ? JSON.parse(fs.readFileSync(f, "utf8")).start : null; return st && { tag: st.tag, safeRadius: 18, stationsAt: -1, list: [[Math.round(st.at[0]), Math.round(st.at[1]), Math.round(st.yaw + 180), st.floor + 0.5]] }; }).filter(Boolean)) },
};
fs.writeFileSync(path.join(root, "Data/lands/island.json"), JSON.stringify(land));

// The sea mask: 4 m cells whose lowest corner is under LAND_ABOVE, flood-filled in from the edge (the Swamp's
// water past its coast is its own, not the sea's).
{
	const W = N - 1, sea = new Uint8Array(W * W), low = new Uint8Array(W * W);
	for (let j = 0; j < W; j++) for (let i = 0; i < W; i++) {
		const k = j * N + i;
		// (slice 10: the Ocean's tide rises 1.2 m over the mean and its beaches are flat: at LAND_ABOVE the sea's mesh ended on
		// the sand under the high water in 4 m steps; there it reaches the highest tide's line, the sand hides the rest)
		low[j * W + i] = Math.min(H[k], H[k + 1], H[k + N], H[k + N + 1]) < (OWN[k] === LAND_INDEX.ocean ? OCEAN_LAND_ABOVE : LAND_ABOVE) ? 1 : 0;
		// (slice 5: the Swamp's water is its own, its surface at +0.6 m drawn by the swamp, not the sea's; past the first
		// ~100 m in from its coast none of it is sea)
		if (low[j * W + i] && LANDS[OWN[k]].id === "swamp" && FS.fromRound("swamp", [-HALF + (i + 0.5) * STEP, -HALF + (j + 0.5) * STEP]).u > 0.03) low[j * W + i] = 0;
	}
	const stack = [];
	for (let i = 0; i < W; i++) { stack.push(i, (W - 1) * W + i, i * W, i * W + W - 1); }
	while (stack.length) { const c = stack.pop(); if (!low[c] || sea[c]) continue; sea[c] = 1; const i = c % W, j = (c - i) / W; if (i > 0) stack.push(c - 1); if (i < W - 1) stack.push(c + 1); if (j > 0) stack.push(c - W); if (j < W - 1) stack.push(c + W); }
	const mrows = [];
	for (let j = 0; j < W; j++) { const runs = []; let cur = 1, n = 0; for (let i = 0; i < W; i++) { const v = sea[j * W + i]; if (v === cur) n++; else { runs.push(n); cur = v; n = 1; } } runs.push(n); mrows.push(runs.join(" ")); }
	fs.writeFileSync(path.join(root, `Data/sea_mask_${MAP}.json`), JSON.stringify({ _comment: "The open sea on a 4 m grid for the round island's map (Tools/terrain/round_ground.mjs, generated: edit the script, not this file). Each row (south to north, -Y first) is run lengths west to east (-X first), alternating sea, land, sea... starting with sea. Outside the grid is all sea.", map: MAP, cell: STEP * 100, originX: -HALF * 100, originY: -HALF * 100, width: W, height: W, rows: mrows }));
	log(`sea mask: ${sea.reduce((s, v) => s + v, 0)} sea cells`);
}

// A picture from above (Saved/RoundIsland/ground.png, 1 px = 12 m): zone colours, lit from the north-west, the sea blue.
{
	const P = 1100, step = HALF * 2 / P, img = Buffer.alloc(P * P * 3);
	const zc = Object.fromEntries(ZONES.map((z) => [z.letter, z.ground]));
	for (let py = 0; py < P; py++) for (let px = 0; px < P; px++) {
		const x = -HALF + (px + 0.5) * step, y = -HALF + (py + 0.5) * step, h = sampleH(x, y);
		const dx = sampleH(x + 8, y) - sampleH(x - 8, y), dy = sampleH(x, y + 8) - sampleH(x, y - 8);
		const shade = Math.max(0.35, Math.min(1.3, 0.85 + (-dx - dy) * 0.04));
		let col;
		const gi = Math.min(GW - 1, Math.floor((x + HALF) / CELL)), gj = Math.min(GW - 1, Math.floor((y + HALF) / CELL));
		const s = S[Math.round((y + HALF) / STEP) * N + Math.round((x + HALF) / STEP)];
		if (h < 0 && rows[gj][gi] === "~") col = h > -3 ? [120, 196, 200] : h > -10 ? [70, 150, 172] : [40, 92, 128];
		else if (inPoly([x, y], lakeOutline)) col = [80, 160, 205];
		else if (s === SURF.bed) col = [70, 140, 200];
		else if (s === SURF.road || s === SURF.main_road || s === SURF.snow_road) col = [92, 70, 40];
		else if (h < 0 && rows[gj][gi] === "5") col = [70, 110, 120];
		else col = (zc[rows[gj][gi]] || [128, 128, 128]).map((v) => v * shade);
		const o = (py * P + px) * 3; img[o] = Math.min(255, col[0]); img[o + 1] = Math.min(255, col[1]); img[o + 2] = Math.min(255, col[2]);
	}
	const crcT = new Int32Array(256).map((_, n) => { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1; return c; });
	const crc = (b) => { let c = -1; for (const v of b) c = crcT[(c ^ v) & 255] ^ (c >>> 8); return (c ^ -1) >>> 0; };
	const chunk = (type, data) => { const len = Buffer.alloc(4); len.writeUInt32BE(data.length); const td = Buffer.concat([Buffer.from(type), data]); const c = Buffer.alloc(4); c.writeUInt32BE(crc(td)); return Buffer.concat([len, td, c]); };
	const raw = Buffer.alloc(P * (P * 3 + 1)); for (let y = 0; y < P; y++) { raw[y * (P * 3 + 1)] = 0; img.copy(raw, y * (P * 3 + 1) + 1, y * P * 3, (y + 1) * P * 3); }
	const ihdr = Buffer.alloc(13); ihdr.writeUInt32BE(P, 0); ihdr.writeUInt32BE(P, 4); ihdr[8] = 8; ihdr[9] = 2;
	fs.mkdirSync(path.join(root, "Saved/RoundIsland"), { recursive: true });
	fs.writeFileSync(path.join(root, "Saved/RoundIsland/ground.png"), Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk("IHDR", ihdr), chunk("IDAT", zlib.deflateSync(raw)), chunk("IEND", Buffer.alloc(0))]));
}
log(`ground ${N} x ${N} samples, ${lo.toFixed(1)} to ${hi.toFixed(1)} m; file ${(packed.length / 1e6).toFixed(1)} MB (raw ${(bytes.length / 1e6).toFixed(1)} MB)`);
for (const rd of roadInfo) log(`road ${rd.id}: ${(rd.length / 1000).toFixed(2)} km, steepest ${(rd.climb * 100).toFixed(1)}%, ends at ${rd.grade[rd.grade.length - 1].toFixed(1)} m; cuts ${rd.cut.toFixed(0)} m deep at ${rd.cutAt.map(Math.round)}, banks ${rd.fill.toFixed(0)} m`);
log(`forts at ${fortLevels.map((v) => v.toFixed(1)).join(", ")} m; the lake at ${LAKE_LEVEL} m; the city's top at ${CITY_TOP} m`);
