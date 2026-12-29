// The Sky islands on the round island (Raven 12-02: "Build the sky islands, Crystal caves and Fungal caverns next"): the
// Old Island's sky (Tools/terrain/sky.mjs, Data/sky.json) moved over the round island's north (round_island_layout.json
// layers.sky: 303-43 degrees, 1.9-3.9 km out, over the Storm peaks, the Desert and the Forest) and its Floating Shrines
// round the Flue (layers.flue: the shaft up from the Fungal caverns, Data/wildreach_fungal.json's flue).
//   Data/wildreach_sky_islands.json         the same schema as Data/sky.json (FWRSkyIsleData, WRSkyIsleTypes.cpp), map metres,
//                                           z absolute; "area": where the Sky's air is (the band, the Flue's disc, the waking
//                                           isle's) and how far over the ground it starts
//   Saved/RoundIsland/sky_islands_cuts.json for round_ground.mjs: the Wind players' waking camp on the waking isle (start)
//   Data/wildreach_world.json               the shrines on their islands, Aeolith's... the biome row
// How it moves: each old zone is a rigid cluster (its bridges, stepping stones, glide lines and Kyrra's loop kept), turned
// and set down along the band, its spacing and its islands x S and its heights spread x S too (so every glide line keeps its
// ratio), its lowest island OVER m above the highest ground under any of its islands. The Cloud Gardens and the Undercloud
// move as one (the Last Kite's line and the gap under the Kitefield join them). The Floating Shrines keep their old size
// round the Flue, set over its rim. Between the clusters, the Drift: wild islands of every zone's kinds filling the band
// (Raven's layout: 4 km2 of islands in ~10 km2 of air), each the height of its neighbours over its own ground. The Wind
// players wake on a low island off the north coast (layout starts.wind: 350 m over the ground) with a line, ledges and
// a column down. Ground things: the three lift-keepers' camps and their cages stand on the island's own ground under the
// Lift Steps, the levistone shards and the copper lie on the ground under them; the cliff road, the ridge lift and the
// cape's own land are gone (thermal columns off the ground take the ridge's place).
//   node Tools/terrain/sky_content.mjs
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { read, heightfield, bearing } from './layer_map.mjs';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..', '..');
const SEED = 7711;

// ---------------------------------------------------------------- noise (deterministic)
const hash = (x, y) => { let h = (x * 374761393 + y * 668265263 + SEED * 2147483647) | 0; h = (h ^ (h >>> 13)) * 1274126177; return ((h ^ (h >>> 16)) >>> 0) / 4294967295; };
const smooth = t => t * t * (3 - 2 * t);
function vnoise(x, y) {
	const xi = Math.floor(x), yi = Math.floor(y), xf = smooth(x - xi), yf = smooth(y - yi);
	const a = hash(xi, yi), b = hash(xi + 1, yi), c = hash(xi, yi + 1), d = hash(xi + 1, yi + 1);
	return (a + (b - a) * xf) + ((c + (d - c) * xf) - (a + (b - a) * xf)) * yf;
}
const fbm = (x, y, oct = 5) => { let s = 0, a = 0.5, f = 1, n = 0; for (let i = 0; i < oct; i++) { s += a * (vnoise(x * f, y * f) * 2 - 1); n += a; a *= 0.5; f *= 2.03; } return s / n; };
const lerp = (a, b, t) => a + (b - a) * t;
let rngState = 90717;
const rnd = () => { rngState = (rngState * 1103515245 + 12345) & 0x7fffffff; return rngState / 0x7fffffff; };
const r1 = v => +v.toFixed(1);
const DEG = Math.PI / 180;

// ---------------------------------------------------------------- the round island's ground
const LAYOUT = read('Tools/terrain/round_island_layout.json'), BAND = LAYOUT.layers.sky, START = LAYOUT.layers.starts.wind;
const ISLAND = read('Data/lands/island.json'), Gn = heightfield(ISLAND, 'island_ground.bin');
// The ground's height (the sea's surface over the sea floor: an island over the sea keeps its height over the water).
const hAt = (x, y) => Math.max(0, Gn(x, y));
// The highest ground within r of a point (25 m steps).
const highUnder = (x, y, r) => { let m = hAt(x, y); for (let dy = -r; dy <= r; dy += 25) for (let dx = -r; dx <= r; dx += 25) if (dx * dx + dy * dy <= r * r) m = Math.max(m, hAt(x + dx, y + dy)); return m; };
const polar = (th, r) => [r * Math.sin(th * DEG), -r * Math.cos(th * DEG)];
const rotv = (dx, dy, deg) => { const c = Math.cos(deg * DEG), s = Math.sin(deg * DEG); return [dx * c - dy * s, dx * s + dy * c]; };
// The Flue (fungal_content.mjs moved it with the caverns: the old (0, -8800) to the layout's bearing, 2.1 km out). Its rim
// is the highest of the island's ground round the hole (fungal_content cuts it 8 m past the shaft's radius; the shaft's
// wall stands up to the ground all round: WRSkyScenery2).
const FUN = read('Data/wildreach_fungal.json');
if (!FUN.flue) throw new Error('sky_content: Data/wildreach_fungal.json has no flue (run fungal_content.mjs first)');
const FLUE = { x: FUN.flue.x, y: FUN.flue.y, throat: FUN.flue.r - 8, floor: FUN.flue.floor, rim: 0 };
for (let a = 0; a < 360; a += 10) FLUE.rim = Math.max(FLUE.rim, highUnder(FLUE.x + Math.cos(a * DEG) * (FUN.flue.r + 14), FLUE.y + Math.sin(a * DEG) * (FUN.flue.r + 14), 6));
FLUE.rim = r1(FLUE.rim);
const OLD_FLUE = { x: 0, y: -8800, rim: 700 };

// ---------------------------------------------------------------- the islands (SKY 2.2 table; centres placed for the rules)
// id, name, zone, x, y, top altitude (m), size (longest axis, m), aspect (long/short), yaw, kind, extras.
// Kinds: turf (green, grazed), garden (terraced beds gone wild), rock (bare granite, bridge islands), temple (white stone
// paving), lagoon (a rain-filled basin), barrow (the Undercloud: wet, grey), crown (Titan's Crown).
const ISLANDS = [
	// W1 the Lift Steps (over the Windward Cliffs; low, green, gentle; Kitewright farm terraces)
	['first_isle', 'the First Isle', 'W1', 1662, -8205, 520, 140, 1.25, 20, 'turf', { terraces: 1 }],
	['still_pool', 'Still Pool Isle', 'W1', 1555, -8880, 560, 120, 1.15, 70, 'turf', { pool: 1 }],
	['terrace_isle', 'Terrace Isle', 'W1', 1080, -9255, 600, 260, 1.5, 35, 'garden', { terraces: 4 }],
	['larder_isle', 'Larder Isle', 'W1', 1690, -8400, 620, 90, 1.2, -30, 'turf', {}],
	['ewe_isle', 'Ewe Isle', 'W1', 1540, -8560, 640, 70, 1.1, 10, 'turf', {}],
	['gap_rock', 'Gap Rock', 'W1', 1600, -8700, 660, 50, 1.3, 55, 'rock', {}],
	['chainfoot', 'Chainfoot', 'W1', 1300, -9030, 690, 110, 1.3, -10, 'turf', {}],
	['tumble', 'Tumble', 'W1', 1440, -8740, 720, 60, 1.4, 80, 'rock', {}],
	['highstep', 'Highstep', 'W1', 1260, -9150, 745, 150, 1.35, 25, 'turf', {}],
	// W2 the Cloud Gardens (over the sea east of the cape)
	['weeping_isle', 'the Weeping Isle', 'W2', 2500, -8600, 880, 420, 1.35, 15, 'garden', { terraces: 3, falls: 3, caves: 3, beard: 60 }],
	['flax_isle', 'Flax Isle', 'W2', 1980, -8340, 640, 200, 1.4, -20, 'garden', { terraces: 3 }],
	['silk_isle', 'Silk Isle', 'W2', 2190, -8180, 700, 180, 1.3, 40, 'garden', {}],
	['rain_lagoon', "Gulper's Bight", 'W2', 2850, -8420, 760, 240, 1.2, 0, 'lagoon', { lagoon: 1 }],
	['kitefield', 'Kitefield', 'W2', 2760, -9010, 820, 300, 1.45, -25, 'turf', { hill: 1 }],
	['berry_isle', 'Berry Isle', 'W2', 2010, -8560, 660, 90, 1.2, 5, 'garden', {}],
	['nets', 'Nets', 'W2', 2160, -8800, 690, 70, 1.3, 60, 'garden', {}],
	['twin_east', 'Twin Pools (east)', 'W2', 3160, -8620, 730, 60, 1.1, 0, 'turf', { pool: 1 }],
	['twin_west', 'Twin Pools (west)', 'W2', 3120, -8710, 730, 55, 1.15, 30, 'turf', { pool: 1 }],
	['moss_stair', 'Moss Stair', 'W2', 2330, -8930, 790, 110, 1.6, -45, 'garden', { terraces: 4 }],
	['drift_rock', 'Drift Rock', 'W2', 3040, -8880, 850, 45, 1.2, 15, 'rock', {}],
	// W3 the Ruined Sky-bridges (east to west along the north, rocky and narrow)
	['eyrie_rock', 'Eyrie Rock', 'W3', 2960, -9480, 900, 120, 1.3, 10, 'rock', {}],
	['tollgate', 'Tollgate', 'W3', 2790, -9690, 795, 160, 1.4, -35, 'rock', {}],
	['winch_isle', 'Winch Isle', 'W3', 2595, -9790, 760, 70, 1.2, 0, 'rock', {}],
	['span_north', 'Span North', 'W3', 2440, -9905, 805, 90, 1.25, -30, 'rock', {}],
	['span_south', 'Span South', 'W3', 2245, -10010, 805, 85, 1.25, -30, 'rock', {}],
	['mane_ledges', 'Mane Ledges', 'W3', 1985, -10075, 960, 200, 1.5, -10, 'rock', { ledges: 1 }],
	['long_deck', 'Long Deck', 'W3', 1745, -10140, 930, 60, 1.8, 0, 'rock', {}],
	['needle', 'Needle', 'W3', 1560, -10120, 990, 40, 1.1, 0, 'rock', { spire: 1 }],
	['last_toll', 'Last Toll', 'W3', 1340, -10090, 1020, 130, 1.3, 15, 'rock', {}],
	['brink', 'Brink', 'W3', 1130, -10030, 1040, 75, 1.35, 40, 'rock', {}],
	// W4 the Floating Shrines (round the Flue; high, cold, bright)
	['lid_gate', 'Lid Gate', 'W4', 0, -8655, 1230, 110, 1.15, 90, 'temple', {}],
	['titans_crown', "Titan's Crown", 'W4', 580, -9260, 1300, 230, 1.3, 30, 'crown', {}],
	['wheel_isle', 'Wheel Isle', 'W4', 300, -8545, 1150, 140, 1.25, -15, 'temple', {}],
	['vane_east', 'Vane Rocks (east)', 'W4', 470, -8420, 1120, 70, 1.4, 35, 'rock', {}],
	['vane_west', 'Vane Rocks (west)', 'W4', 560, -8530, 1120, 60, 1.3, -20, 'rock', {}],
	['rose_temple', 'Rose Temple', 'W4', 60, -9070, 1180, 120, 1.1, 0, 'temple', {}],
	['spore_scar', 'Spore Scar', 'W4', -255, -8620, 1080, 150, 1.3, 50, 'garden', { spore: 1 }],
	['bell_rock', 'Bell Rock', 'W4', 330, -9110, 1260, 50, 1.2, 0, 'temple', {}],
	// W5 the Undercloud (inside the bank at (+2,600, -9,600), 500-600 m)
	['kite_barrow', 'Kite Barrow', 'W5', 2470, -9570, 540, 160, 1.3, 20, 'barrow', {}],
	['tube_isle', 'Tube Isle', 'W5', 2700, -9440, 560, 90, 1.3, -40, 'barrow', {}],
	['bonebell', 'Bonebell', 'W5', 2830, -9640, 520, 70, 1.2, 10, 'barrow', {}],
	['lantern_shelf', 'Lantern Shelf', 'W5', 2660, -9790, 580, 80, 1.4, 70, 'barrow', { overhang: 1 }],
	['drowned_garden', 'the Drowned Garden', 'W5', 2330, -9760, 510, 120, 1.3, -15, 'barrow', { tilt: 30 }],
	['last_kite', 'the Last Kite', 'W5', 2690, -9250, 540, 60, 1.2, 0, 'barrow', {}],
];

// ---------------------------------------------------------------- the clusters: each old zone set down whole over the island
// The old sky's four zones over the sea and the cliffs move as one (the Lift Steps west of the Cloud Gardens, the bridges
// north of both, the Undercloud's bank under Eyrie Rock: every bridge, cloud bridge, glide line and Kyrra's loop as they
// were). at: [bearing, metres out] of its middle; turn: degrees on top of the band's own there (0: the old east runs
// clockwise along the band, the old north outward, to the coast); s: its spacing, its sizes and its heights' spread; over:
// its lowest island's height over the highest ground under any of its islands (m). The Floating Shrines: round the Flue at
// their old size, up m higher over its rim than they stood over the old one.
const GROUPS = {
	MAIN: { zones: ['W1', 'W2', 'W3', 'W5'], at: [0, 2800], turn: 0, s: 1.3, over: 330 },
	W4: { zones: ['W4'], flue: true, s: 1, up: 250 },
};
const groupOf = (zone) => Object.keys(GROUPS).find(g => GROUPS[g].zones.includes(zone));
const OLD = ISLANDS.map(([id, name, zone, x, y, z, size, aspect, yaw, kind, ex], idx) => ({ id, name, zone, x, y, z, size, aspect, yaw, kind, ex, idx }));
for (const G of Object.values(GROUPS)) {
	const mine = OLD.filter(I => G.zones.includes(I.zone));
	G.px = G.flue ? OLD_FLUE.x : mine.reduce((t, I) => t + I.x, 0) / mine.length;
	G.py = G.flue ? OLD_FLUE.y : mine.reduce((t, I) => t + I.y, 0) / mine.length;
	G.zmin = Math.min(...mine.map(I => I.z));
	G.rot = G.flue ? (FUN.flue.turn ?? 0) : G.at[0] + G.turn;
	[G.cx, G.cy] = G.flue ? [FLUE.x, FLUE.y] : polar(G.at[0], G.at[1]);
	G.xy = (x, y) => { const [dx, dy] = rotv((x - G.px) * G.s, (y - G.py) * G.s, G.rot); return [r1(G.cx + dx), r1(G.cy + dy)]; };
	G.ground = G.flue ? FLUE.rim : Math.max(...mine.map(I => { const [X, Y] = G.xy(I.x, I.y); return highUnder(X, Y, I.size * G.s / 2 + 40); }));
	G.z = G.flue ? (z) => r1(FLUE.rim + G.up + (z - OLD_FLUE.rim)) : (z) => r1(G.ground + G.over + (z - G.zmin) * G.s);
}
const W1xy = GROUPS.MAIN.xy;
const normDeg = (a) => Math.round(((a % 360) + 540) % 360 - 180);
const islands = OLD.map(I => {
	const g = groupOf(I.zone), G = GROUPS[g], [x, y] = G.xy(I.x, I.y), size = r1(I.size * G.s);
	return { id: I.id, name: I.name, zone: I.zone, x, y, z: G.z(I.z), size, aspect: I.aspect, yaw: normDeg(I.yaw + G.rot), kind: I.kind, seed: 101 + I.idx * 37,
		r: size / 2, rMin: size / 2 / I.aspect, claim: I.size >= 120, ...I.ex, group: g };
});
// The waking isle (layout starts.wind): low over the north coast, its long axis along the shore; ledges round its flanks.
{
	const [x, y] = START.at, size = 150, g = highUnder(x, y, size / 2 + 40);
	islands.push({ id: 'waking_isle', name: 'the Waking Isle', zone: 'W1', x, y, z: r1(g + START.height), size, aspect: 1.3, yaw: normDeg(bearing(x, y)), kind: 'turf', seed: 101 + islands.length * 37,
		r: size / 2, rMin: size / 2 / 1.3, claim: true, ledges: 1, group: 'wake' });
	// Two steps in from it toward the band (the first glides and climbs: each a little higher, a thermal off the ground at
	// each, as at every Lift Steps island).
	const W = islands.at(-1), L = Math.hypot(W.x, W.y), ux = -W.x / L, uy = -W.y / L;
	[[240, 120, 70, 'the First Step'], [500, 150, 140, 'the Second Step']].forEach(([d, sz, up, name], k) => {
		const sx = r1(W.x + ux * d), sy = r1(W.y + uy * d), sg = highUnder(sx, sy, sz / 2 + 40);
		islands.push({ id: `waking_step${k + 1}`, name, zone: 'W1', x: sx, y: sy, z: r1(Math.max(sg + START.height, W.z) + up), size: sz, aspect: 1.25, yaw: normDeg(W.yaw + (k ? -30 : 30)), kind: 'turf',
			seed: 101 + islands.length * 37, r: sz / 2, rMin: sz / 2 / 1.25, claim: true, group: 'wake' });
	});
}
// ---------------------------------------------------------------- the Drift: wild islands filling the band between the clusters
// Darts thrown over the band (by area, its middle half at least 60 m in from its edges) until the band holds DRIFT.target
// m2 of island tops: landmasses, the biggest first (DRIFT.max m long, falling to DRIFT.min as the band fills: 12-03, Raven:
// "more larger land masses and less small ones"; they were 110-440 m, more small than big, 77 of them), DRIFT.gap m clear of
// every island's outline, off every bridge's, stepping-stone line's, cloud bridge's and Kyrra's line (its own radius + 50 m)
// and out of the Undercloud's bank. Its zone and kind are its nearest
// cluster island's (the Lift Steps' turf, the Cloud Gardens' gardens, the bridges' rock); its height over its own ground
// the average of its three nearest cluster islands' heights over theirs, +-40 m.
const DRIFT = { target: 3.2e6, gap: 70, reach: 190, tries: 200000, max: 680, min: 240 };
// The gap between two islands' outlines along the line between them: each ellipse's own radius toward the other (k: a
// margin on the radii, the outline's wobble), not the short radius (a long island's ends stood "too far" from everything).
const radiusToward = (I, ang, k = 1) => { const t = ang - I.yaw * DEG, a = I.r * k, b = I.rMin * k; return (a * b) / Math.hypot(b * Math.cos(t), a * Math.sin(t)); };
const edgeGap = (A, B, k = 1) => { const ang = Math.atan2(B.y - A.y, B.x - A.x); return Math.hypot(B.x - A.x, B.y - A.y) - radiusToward(A, ang, k) - radiusToward(B, ang + Math.PI, k); };
{
	const lines = [['tollgate', 'span_north'], ['span_south', 'mane_ledges'], ['long_deck', 'needle'], ['needle', 'last_toll'], ['last_toll', 'brink'], ['mane_ledges', 'long_deck'],
		['eyrie_rock', 'tollgate'], ['span_north', 'span_south'], ['still_pool', 'gap_rock'], ['ewe_isle', 'larder_isle'], ['flax_isle', 'silk_isle'], ['twin_east', 'twin_west'],
		['winch_isle', 'span_north'], ['last_kite', 'kitefield'], ['berry_isle', 'nets'], ['silk_isle', 'weeping_isle'], ['moss_stair', 'nets'], ['twin_west', 'drift_rock'],
		['first_isle', 'highstep'], ['flax_isle', 'weeping_isle'], ['tollgate', 'last_toll'], ['chainfoot', 'highstep'],
		['eyrie_rock', 'tollgate', 'span_north', 'span_south', 'mane_ledges', 'long_deck', 'last_toll', 'brink', 'last_toll', 'mane_ledges', 'winch_isle', 'eyrie_rock']];
	const byId = Object.fromEntries(islands.map(I => [I.id, I]));
	const segs = lines.flatMap(L => L.slice(1).map((b, i) => [byId[L[i]], byId[b]]));
	const segDist = (x, y, A, B) => { const dx = B.x - A.x, dy = B.y - A.y, L2 = dx * dx + dy * dy || 1, t = Math.max(0, Math.min(1, ((x - A.x) * dx + (y - A.y) * dy) / L2)); return Math.hypot(x - A.x - t * dx, y - A.y - t * dy); };
	const bank = (() => { const G = GROUPS.MAIN, [x, y] = G.xy(2600, -9600); return { x, y, r: 500 * G.s + 150 }; })();
	const cluster = islands.filter(I => I.group === 'MAIN');
	const overOf = new Map(cluster.map(I => [I.id, I.z - highUnder(I.x, I.y, I.r + 40)]));
	const A1 = ['Thrift', 'Lark', 'Kestrel', 'Sorrel', 'Heather', 'Bracken', 'Wren', 'Gannet', 'Rook', 'Thistle', 'Harebell', 'Merlin', 'Plover', 'Tansy', 'Yarrow', 'Linnet',
		'Fulmar', 'Campion', 'Brindle', 'Lantern', 'Whistle', 'Feather', 'Spindle', 'Halyard', 'Kite-tail', 'Saltire', 'Cloudberry', 'Tern', 'Puffin', 'Skua', 'Sedge', 'Barley',
		'Hollow', 'Long', 'Little', 'Old', 'Twisted', 'Grey', 'White', 'Leaning'];
	const N1 = { W1: ['Isle', 'Holm', 'Knoll', 'Ait'], W2: ['Isle', 'Garden', 'Holm', 'Bower'], W3: ['Rock', 'Tor', 'Stack', 'Crag'] };
	const used = new Set(islands.map(I => I.name));
	const area = () => islands.reduce((t, I) => t + Math.PI * I.r * I.rMin, 0);
	let total = area(), n = 0;
	for (let k = 0; k < DRIFT.tries && total < DRIFT.target; k++) {
		// (its size first: the biggest while the band is empty, smaller as the darts go on, each 0.68-1.28 of that; long and
		// lobed, 1.15-1.8)
		const size = Math.round((DRIFT.max - (DRIFT.max - DRIFT.min) * (k / DRIFT.tries) ** 0.5) * (0.68 + 0.6 * rnd())), aspect = +(1.15 + 0.65 * rnd()).toFixed(2), r = size / 2;
		const yaw = Math.round(rnd() * 360 - 180);
		const u = rnd(), th = (BAND.from + (((BAND.to - BAND.from) % 360) + 360) % 360 * rnd()) % 360;
		const in0 = BAND.r1 + 60 + r * 0.5, in1 = BAND.r2 - 60 - r * 0.5;
		if (in1 <= in0) continue;
		const R = Math.sqrt(in0 ** 2 + u * (in1 ** 2 - in0 ** 2));
		const [x, y] = polar(th, R);
		// DRIFT.gap clear of every outline (+5%: their wobble), and within a glide (DRIFT.reach) of one already there
		const me = { x, y, r, rMin: r / aspect, yaw };
		if (islands.some(J => edgeGap(me, J, 1.05) < DRIFT.gap)) continue;
		if (!islands.some(J => J.zone !== 'W5' && edgeGap(me, J, 0.95) <= DRIFT.reach)) continue;
		if (segs.some(([A, B]) => segDist(x, y, A, B) < r + 50)) continue;
		if (Math.hypot(x - bank.x, y - bank.y) < bank.r + r) continue;
		const near = cluster.map(I => [I, Math.hypot(I.x - x, I.y - y)]).sort((a, b) => a[1] - b[1]).slice(0, 3);
		const zone = near[0][0].zone === 'W5' ? 'W2' : near[0][0].zone;
		const over = near.reduce((t, [I]) => t + overOf.get(I.id), 0) / near.length + (rnd() * 80 - 40);
		const kind = zone === 'W3' ? 'rock' : zone === 'W2' ? (rnd() < 0.5 ? 'garden' : 'turf') : 'turf';
		let name = '';
		for (let t = 0; t < 30 && (!name || used.has(name)); t++) name = `${A1[Math.floor(rnd() * A1.length)]} ${N1[zone][Math.floor(rnd() * N1[zone].length)]}`;
		used.add(name);
		const ex = {};
		if (kind === 'garden') ex.terraces = 3 + Math.floor(rnd() * 2);
		if (kind === 'turf' && rnd() < 0.3) ex.pool = 1;
		if (kind === 'rock' && rnd() < 0.2) ex.ledges = 1;
		islands.push({ id: `drift_${++n}`, name, zone, x: r1(x), y: r1(y), z: r1(highUnder(x, y, r + 40) + over), size, aspect, yaw, kind, seed: 101 + islands.length * 37,
			r, rMin: r / aspect, claim: size >= 120, ...ex, group: 'drift' });
		total = area();
	}
	console.error(`the Drift: ${n} islands, ${(total / 1e6).toFixed(2)} km2 of tops in all`);
}
const isl = Object.fromEntries(islands.map(i => [i.id, i]));
// A point on an island's top at local (u along its long axis, v across), as fractions of its half-axes.
const onIsland = (id, u, v) => {
	const I = isl[id], c = Math.cos(I.yaw * DEG), s = Math.sin(I.yaw * DEG), a = u * I.r, b = v * I.rMin;
	return [r1(I.x + a * c - b * s), r1(I.y + a * s + b * c)];
};
// ---------------------------------------------------------------- the lift-keepers' camps (world-map 2.5): on the ground under the Lift Steps
const CAMPS = [{ x: 1600, y: -8300 }, { x: 1500, y: -8900 }, { x: 1000, y: -9300 }].map(c => { const [x, y] = W1xy(c.x, c.y); return { x, y, z: hAt(x, y) }; });


// ---------------------------------------------------------------- Aeolith's ring (L1, SKY 2.11)
const RING = { x: FLUE.x, y: FLUE.y, z: GROUPS.W4.z(1250), radius: 28, platforms: [] };
for (let p = 0; p < 8; p++) {
	const a = -90 + p * 45;   // platform 1 due south (toward the Lid Gate), going round clockwise seen from above
	RING.platforms.push({ a: (a + 360) % 360 + 90, size: [16, 14, 18, 15, 17, 14, 16, 18][p] });
}
// Platform 1 is the one toward the Lid Gate (south = +y): angle 90 deg.
RING.platforms = RING.platforms.map((p, k) => ({ a: (((90 + k * 45 + GROUPS.W4.rot) % 360) + 360) % 360, size: p.size }));   // (turned with the shrines round the Flue)

// ---------------------------------------------------------------- the Undercloud (SKY 2.7)
// (moved with the Cloud Gardens and its own islands: the bank's x S, its floor and top on their heights)
const UNDER = (() => { const G = GROUPS.MAIN, [x, y] = G.xy(2600, -9600); return { x, y, r: r1(500 * G.s), bottom: G.z(500), top: G.z(600), gap: G.xy(2700, -9130), gapR: 10 }; })();

// ---------------------------------------------------------------- sites: landmarks, hand sites, shrines, camps, Undercloud
const sites = [];
// (a site's yaw turns with its cluster: its island's, or the nearest island's on the ground)
const rotNear = (at, id) => { const I = id ? isl[id] : islands.reduce((b, J) => (!b || Math.hypot(J.x - at[0], J.y - at[1]) < Math.hypot(b.x - at[0], b.y - at[1]) ? J : b), null); return GROUPS[I.group]?.rot ?? 0; };
const site = (id, kind, name, at, extra = {}) => { sites.push({ id, kind, name, x: r1(at[0]), y: r1(at[1]), island: extra.island ?? null, ...extra, yaw: normDeg((extra.yaw ?? 0) + rotNear(at, extra.island)) }); };
// Camps on the cliff tops.
CAMPS.forEach((c, k) => site(`camp${k + 1}`, 'camp', ['the Chain Cliffs camp', 'the Still Pool camp', 'the Terrace camp'][k], [c.x, c.y], { camp: true, yaw: 0 }));
// Landmarks.
site('L1', 'serpents_ring', "the Serpent's Ring", [RING.x, RING.y], { landmark: true, z: RING.z });
site('L2', 'weeping_falls', 'the Weeping Isle', onIsland('weeping_isle', 0.15, 0.55), { landmark: true, island: 'weeping_isle', yaw: 105 });
site('L3', 'fallen_span', 'the Fallen Span', [(isl.span_north.x + isl.span_south.x) / 2, (isl.span_north.y + isl.span_south.y) / 2], { landmark: true, z: isl.span_north.z });
site('L4', 'paper_titan', 'the Paper Titan', onIsland('titans_crown', -0.1, 0), { landmark: true, island: 'titans_crown', yaw: 200, hand: 'H15' });
site('L5', 'great_kite', 'the Great Kite', onIsland('titans_crown', 0.55, 0.1), { landmark: true, island: 'titans_crown' });
site('L6', 'chain_cliffs', 'the Chain Cliffs', W1xy(1600, -7990), { landmark: true });   // (the First Isle's anchor chains, down to the ground under it)
// Hand sites (H1-H16; H15 is L4).
// (the old cliff foot under the Lift Steps' east edge: on the ground under them here)
site('H1', 'shard_fall', 'the Shard Fall', W1xy(1740, -8650), { hand: true, yaw: 0 });
site('H2', 'lift_wreck', 'the Lift Wreck', W1xy(1250, -9050), { hand: true, yaw: 30 });
site('H3', 'larder_tree', 'the Larder Tree', onIsland('larder_isle', 0.1, 0.1), { hand: true, island: 'larder_isle' });
site('H4', 'feather_rookery', 'the Feather Rookery', onIsland('ewe_isle', 0, 0), { hand: true, island: 'ewe_isle' });
site('H5', 'lift_station', 'the Lift Station', onIsland('chainfoot', 0.5, 0.2), { hand: true, island: 'chainfoot', yaw: 300, to: onIsland('highstep', -0.55, 0.2), toIsland: 'highstep' });
site('H6', 'cloud_garden', 'the Cloud Garden', onIsland('flax_isle', -0.1, 0), { hand: true, island: 'flax_isle' });
site('H7', 'silk_house', 'the Silk-House', onIsland('silk_isle', 0.05, -0.1), { hand: true, island: 'silk_isle', yaw: 220 });
site('H8', 'kite_field', 'the Kite Field', onIsland('kitefield', 0, 0), { hand: true, island: 'kitefield', yaw: 155 });
site('H9', 'gulpers_bight', "Gulper's Bight", onIsland('rain_lagoon', 0, 0), { hand: true, island: 'rain_lagoon' });
site('H10', 'toll_house', 'the Toll House', onIsland('tollgate', -0.5, 0.1), { hand: true, island: 'tollgate', yaw: 205 });
site('H11', 'harriers_eyrie', "the Harrier's Eyrie", onIsland('eyrie_rock', 0.1, 0), { hand: true, island: 'eyrie_rock' });
site('H12', 'glider_graves', 'the Glider Graves', onIsland('brink', 0.35, 0.1), { hand: true, island: 'brink', yaw: 100 });
site('H13', 'wind_wheel', 'the Wind Wheel', onIsland('wheel_isle', 0.05, 0), { hand: true, island: 'wheel_isle', yaw: 200 });
site('H13b', 'wheel_vanes', 'the Fallen Vanes', [(isl.vane_east.x + isl.vane_west.x) / 2, (isl.vane_east.y + isl.vane_west.y) / 2], { hand: true, island: 'vane_east', yaw: 300 });
site('H14', 'spore_scar', 'the Spore Scar', onIsland('spore_scar', 0, 0), { hand: true, island: 'spore_scar' });
site('H16', 'serpent_door', 'the Serpent Door', onIsland('lid_gate', 0, 0), { hand: true, island: 'lid_gate', yaw: 270 });
// Shrine settings (the shrine stone itself is world.json's; these are the places round it).
site('S_still_pool', 'great_shrine', 'the Great Shrine of the Still Pool', onIsland('still_pool', -0.37, 0), { island: 'still_pool', yaw: 90, shrine: 'sky_still_pool' });   // (-0.1 stood it, its workshop and Yara on the bottom of the pool, 2.5 m down: the shore is 0.27 out)
site('S_gardens', 'shrine_gardens', 'the Gardens Shrine', onIsland('moss_stair', 0.45, 0), { island: 'moss_stair', yaw: 0, shrine: 'sky_gardens' });
site('S_toll', 'shrine_toll', 'the Toll Shrine', onIsland('last_toll', 0, 0.1), { island: 'last_toll', yaw: 90, shrine: 'sky_toll' });
site('S_rose', 'shrine_rose', 'the Rose Shrine', onIsland('rose_temple', 0, 0), { island: 'rose_temple', yaw: 0, shrine: 'sky_rose' });
site('S_barrow', 'shrine_barrow', 'the Barrow Shrine', onIsland('kite_barrow', 0.4, 0.2), { island: 'kite_barrow', yaw: 0, shrine: 'sky_barrow' });
// The Undercloud (U1-U8).
site('U1', 'kite_graveyard', 'the Kite Graveyard', onIsland('kite_barrow', -0.15, -0.1), { hand: true, island: 'kite_barrow' });
site('U2', 'bone_tubes', 'the Bone Tubes', onIsland('tube_isle', 0, 0), { hand: true, island: 'tube_isle', yaw: 130 });
site('U3', 'bonebell', 'the Bonebell', onIsland('bonebell', 0, 0), { hand: true, island: 'bonebell' });
site('U4', 'hushwing_roost', 'the Hushwing Roost', onIsland('lantern_shelf', 0.3, 0), { hand: true, island: 'lantern_shelf', yaw: 250 });
site('U5', 'gardeners_grave', "the Gardener's Grave", onIsland('drowned_garden', 0, 0), { hand: true, island: 'drowned_garden', yaw: 60 });
site('U6', 'first_kite', 'the First Kite', onIsland('last_kite', 0, 0), { hand: true, island: 'last_kite' });
site('U7', 'newcomers_kite', "the Newcomer's Kite", onIsland('kite_barrow', 0.7, -0.35), { hand: true, island: 'kite_barrow', yaw: 330 });
site('U8', 'keel_vault', 'the Keel Vault', onIsland('tube_isle', 0.2, 0), { hand: true, island: 'tube_isle', under: true });
// The Weeping Isle's three caves (SKY 2.6, 2.8): mouths in the south lip; the third behind the middle fall.
site('C1', 'weeping_cave', 'the Weeping Isle, the first cave', onIsland('weeping_isle', -0.55, 0.75), { island: 'weeping_isle', yaw: 110, cave: 1 });
site('C2', 'weeping_cave', 'the Weeping Isle, the second cave', onIsland('weeping_isle', 0.6, 0.72), { island: 'weeping_isle', yaw: 100, cave: 2 });
site('C3', 'weeping_cave', 'behind the falls', onIsland('weeping_isle', 0.15, 0.82), { island: 'weeping_isle', yaw: 105, cave: 3, secret: true });

// ---------------------------------------------------------------- kit POIs (SKY 2.4: 37 by kind, then the fill rule)
const kit = [];
const kitAt = (kind, island, u, v, extra = {}) => { const at = island ? onIsland(island, u, v) : [u, v]; kit.push({ id: `K${kit.length + 1}`, kind, x: at[0], y: at[1], island, yaw: Math.round(rnd() * 360), variant: Math.floor(rnd() * 4), ...extra }); };
// Kitewright round houses (6)
kitAt('round_house', 'terrace_isle', 0.35, -0.3, { variant: 0 });
kitAt('round_house', 'tumble', 0, 0, { variant: 2 });
kitAt('round_house', 'berry_isle', -0.3, 0.2, { variant: 1 });
kitAt('round_house', 'long_deck', 0.2, 0, { variant: 3 });
kitAt('round_house', 'highstep', 0.3, 0.25, { variant: 1 });
kitAt('round_house', 'mane_ledges', -0.4, 0.1, { variant: 2 });
// Wind-pole cairns (7): island lips and the ground's cliff road
kitAt('wind_cairn', 'gap_rock', 0.2, 0, { variant: 0 });
kitAt('wind_cairn', 'needle', 0, 0, { variant: 2 });
kitAt('wind_cairn', 'drift_rock', 0, 0, { variant: 1 });
kitAt('wind_cairn', 'nets', -0.55, 0.1, { variant: 0 });
kitAt('wind_cairn', 'bell_rock', 0.1, 0.2, { variant: 2 });
kitAt('wind_cairn', null, ...W1xy(1430, -8460), { variant: 1, ground: true });
kitAt('wind_cairn', null, ...W1xy(1180, -9470), { variant: 0, ground: true });
// Keel outcrops (6): under islands (the node hangs under the rim; reached from a ledge or a hover)
for (const [id, v] of [['terrace_isle', 0], ['weeping_isle', 1], ['mane_ledges', 1], ['tollgate', 0], ['titans_crown', 1], ['spore_scar', 2]]) kitAt('keel_outcrop', id, 0.55, -0.4, { variant: v, under: true });
// Gossamer drifts (3)
kitAt('gossamer', 'nets', 0.2, 0, { variant: 1 });
kitAt('gossamer', 'silk_isle', -0.55, 0.3, { variant: 0 });
kitAt('gossamer', 'moss_stair', -0.35, 0.1, { variant: 0 });
// Galeharrier nests (3)
kitAt('harrier_nest', 'highstep', -0.4, -0.3, { variant: 0 });
kitAt('harrier_nest', 'tollgate', 0.45, -0.1, { variant: 1 });
kitAt('harrier_nest', 'needle', 0.1, 0.4, { variant: 0 });
// Windmane ledges (2)
kitAt('mane_ledge', 'mane_ledges', 0.6, 0.6, { variant: 0 });
kitAt('mane_ledge', 'mane_ledges', 0.1, -0.7, { variant: 1 });
// Waterfall pools (4)
kitAt('fall_pool', 'twin_east', 0, 0, { variant: 0 });
kitAt('fall_pool', 'twin_west', 0, 0, { variant: 1 });
kitAt('fall_pool', 'terrace_isle', -0.45, 0.35, { variant: 0 });
kitAt('fall_pool', 'flax_isle', 0.55, 0.3, { variant: 1 });
// Kill set-pieces (2)
kitAt('kill_scene', 'gap_rock', -0.3, 0.2, { variant: 0 });
kitAt('kill_scene', 'berry_isle', 0.35, -0.2, { variant: 1 });
// Vista stones (2)
kitAt('vista', 'moss_stair', -0.75, 0, { variant: 0 });
kitAt('vista', 'last_toll', 0.55, -0.2, { variant: 1 });
// Hazard teachers (2): W1 a gust lane on the cliff lip with three poles and a 5 m drop onto turf; W2 a sinking stone
kitAt('teacher_gust', null, ...W1xy(1690, -9180), { variant: 0, ground: true });
kitAt('teacher_stone', 'flax_isle', 0.85, -0.2, { variant: 0 });

// ---------------------------------------------------------------- lifts (2.5): each camp's cage up to the island above it
// The headframe stands on the island's lip right over the stage on the cliff top; the chains hang plumb.
function lipPointToward(id, tx, ty, inset = 6) {
	const I = isl[id];
	// March from the centre toward the target until the island's ellipse ends.
	const c = Math.cos(I.yaw * DEG), s = Math.sin(I.yaw * DEG);
	const dx = tx - I.x, dy = ty - I.y, L = Math.hypot(dx, dy) || 1;
	let t = 0;
	for (; t < 1000; t += 0.5) {
		const px = dx / L * t, py = dy / L * t, a = px * c + py * s, b = -px * s + py * c;
		if ((a / I.r) ** 2 + (b / I.rMin) ** 2 > 0.82) break;   // the outline's safe inner edge (its noise stays outside 0.9)
	}
	t = Math.max(0, t - inset);
	return [I.x + dx / L * t, I.y + dy / L * t];
}
const lifts = [];
const LIFT_TO = ['first_isle', 'still_pool', 'terrace_isle'];
CAMPS.forEach((c, k) => {
	const id = LIFT_TO[k], I = isl[id];
	// The stage stands on the ground off the island's lip on the camp's side: its shaft rises clear of the island's rim and
	// root (1.2 times the outline out, + 3 m: up inside the outline the cage rose into the rock and threw its rider off near
	// the top, on both islands), and lip: where the gangway from the shaft's top lands on the island (4 m in from its edge).
	const lip = lipPointToward(id, c.x, c.y, 4), edge = lipPointToward(id, c.x, c.y, 0);
	const ox = edge[0] - I.x, oy = edge[1] - I.y, oL = Math.hypot(ox, oy) || 1, out = oL * 1.2 + 3;
	const stage = [I.x + ox / oL * out, I.y + oy / oL * out];
	const z = hAt(stage[0], stage[1]);
	lifts.push({ id: `lift${k + 1}`, camp: `camp${k + 1}`, island: id, foot: [r1(stage[0]), r1(stage[1]), r1(z)], top: I.z, lip: [r1(lip[0]), r1(lip[1])] });
});
// Paths from each camp to its lift's stage.

// The cliff road linking the camps (and the Chain Cliffs' head).
const ROAD = [];

// ---------------------------------------------------------------- bridges, chain walks, lines (SKY 2.2-2.4, 2.8, 2.10)
// kind: deck (Kitewright stone deck on chains, standing), planks (plank span on chains), stub (a broken end: a 20-45 m
// stump over nothing), hanging (the Fallen Span's half on its chains), chainwalk (one heavy chain to walk), ladder (a chain
// ladder up an island's flank), line (the Last Kite's silk-and-chain line, climbable).
const bridges = [];
const lip = (a, b, inset = 3) => lipPointToward(a, isl[b].x, isl[b].y, inset);
const bridge = (kind, a, b, ex = {}) => {
	const pa = ex.pa ?? lip(a, b), pb = ex.pb ?? lip(b, a);
	bridges.push({ id: ex.id ?? `${a}-${b}`, kind, a: [r1(pa[0]), r1(pa[1]), ex.za ?? isl[a].z], b: [r1(pb[0]), r1(pb[1]), ex.zb ?? isl[b].z], width: ex.width ?? 4, from: a, to: b, ...ex.more });
};
bridge('deck', 'tollgate', 'span_north', { id: 'sentinel_deck', width: 8, more: { weak: [0.18, 0.34, 0.5, 0.66, 0.82] } });
bridge('planks', 'span_south', 'mane_ledges', { width: 3 });
bridge('planks', 'long_deck', 'needle', { width: 2.5 });
bridge('planks', 'needle', 'last_toll', { width: 2.5 });
bridge('deck', 'last_toll', 'brink', { width: 5 });
bridge('stub', 'mane_ledges', 'long_deck', { width: 3, more: { reach: 0.35 } });        // broken: each end a stub
bridge('stub', 'long_deck', 'mane_ledges', { width: 3, more: { reach: 0.3 } });
bridge('stub', 'eyrie_rock', 'tollgate', { width: 4, more: { reach: 0.4 } });
// The Fallen Span: Span North's half hangs straight down 120 m on its chains; Span South's half is a stub.
bridge('hanging', 'span_north', 'span_south', { id: 'fallen_span', width: 6, more: { hang: 120 } });
bridge('stub', 'span_south', 'span_north', { id: 'fallen_span_stub', width: 6, more: { reach: 0.42 } });
// W1 and W2's garden bridges (planks on chains between the farm islands)
bridge('planks', 'still_pool', 'gap_rock', { width: 2.5 });
bridge('planks', 'ewe_isle', 'larder_isle', { width: 2.5 });
bridge('planks', 'flax_isle', 'silk_isle', { width: 3 });
bridge('planks', 'twin_east', 'twin_west', { width: 2 });
// The Wheel's chain (secret: a 180 m chain walk from Wheel Isle onto the Lid Gate)
bridge('chainwalk', 'wheel_isle', 'lid_gate', { id: 'wheel_chain', width: 0.6 });
// The Lid Gate's chain walk to platform 1 (the arena's way in): to the platform's outer rim.
{
	const p1 = RING.platforms[0], a = p1.a * DEG, pr = RING.radius + p1.size / 2;
	const pb = [RING.x + Math.cos(a) * pr, RING.y + Math.sin(a) * pr];
	bridges.push({ id: 'ring_walk', kind: 'chainwalk', a: [...lipPointToward('lid_gate', pb[0], pb[1], 2).map(r1), isl.lid_gate.z], b: [r1(pb[0]), r1(pb[1]), RING.z], width: 1.2, from: 'lid_gate', to: 'ring' });
}
// Winch Isle's chain ladder back up to the deck's west end (the Sentinel's fall; 20 s climb)
bridges.push({ id: 'winch_ladder', kind: 'ladder', a: [...onIsland('winch_isle', -0.3, 0), isl.winch_isle.z], b: [...lip('span_north', 'winch_isle', 1), isl.span_north.z], width: 0.8, from: 'winch_isle', to: 'span_north' });
// The Last Kite's line: from the Last Kite island up through the bank's top to the Kitefield's lip (a 260-280 m climb)
bridges.push({ id: 'last_kite_line', kind: 'line', a: [...onIsland('last_kite', 0.2, 0), isl.last_kite.z + 1], b: [...lip('kitefield', 'last_kite', 2), isl.kitefield.z], width: 0.3, from: 'last_kite', to: 'kitefield' });
// The Keel Vault's ledge under Tube Isle (chain bolts over the lip lead to it)
bridges.push({ id: 'keel_vault_ledge', kind: 'ladder', a: [...lip('tube_isle', 'bonebell', 1), isl.tube_isle.z], b: [...onIsland('tube_isle', 0.35, 0.3), isl.tube_isle.z - 22], width: 0.8, from: 'tube_isle', to: 'tube_isle' });

// The waking isle's line: a silk-and-chain line from its landward lip plumb down to the ground (a 350 m climb or slide).
{
	const W = isl.waking_isle, lp = lipPointToward('waking_isle', 0, 0, 1), dx = lp[0] - W.x, dy = lp[1] - W.y, L = Math.hypot(dx, dy) || 1;
	const foot = [r1(lp[0] + dx / L * 4), r1(lp[1] + dy / L * 4)];
	bridges.push({ id: 'waking_line', kind: 'line', a: [...foot, r1(hAt(foot[0], foot[1]))], b: [r1(lp[0]), r1(lp[1]), W.z], width: 0.3, from: 'waking_isle', to: 'waking_isle' });
}

// ---------------------------------------------------------------- updrafts (world-map 2.5): ridge lift, island columns, the Flue
const updrafts = [];
updrafts.push({ kind: 'flue', x: FLUE.x, y: FLUE.y, r: FLUE.throat, lift: 12, base: FLUE.floor, top: r1(RING.z + 50) });
// Island columns: big islands get 3-5 on their windward (east) side, the rest one; every column's top is 150 m over its island.
for (const I of islands) {
	if (I.zone === 'W5') continue;
	// (the Lift Steps' and the waking isle's are thermals off the ground: the way up from the land)
	const low = I.zone === 'W1';
	const n = Math.max(low ? 1 : 0, I.size > 250 ? 5 : I.size > 150 ? 3 : I.size >= 90 ? 1 : 0);
	for (let k = 0; k < n; k++) {
		const ang = (-60 + (n === 1 ? 60 : k * 120 / (n - 1))) * DEG;   // spread over the east half
		const d = I.r * 1.1 + 25;
		updrafts.push({ kind: 'column', x: r1(I.x + Math.cos(ang) * d), y: r1(I.y + Math.sin(ang) * d), r: 22, lift: 10, base: low ? r1(hAt(I.x + Math.cos(ang) * d, I.y + Math.sin(ang) * d)) : I.z - 250, top: I.z + 150, island: I.id });
	}
}
// The Undercloud: the gap (+6, keeps the hole open under the Kitefield's lip) and two columns out (+10, 150 m over the bank).
// (their old points and heights moved with the cluster)
{
	const G = GROUPS.MAIN, [kx, ky] = G.xy(2560, -9450), [lx, ly] = G.xy(2760, -9720);
	updrafts.push({ kind: 'gap', x: UNDER.gap[0], y: UNDER.gap[1], r: 14, lift: 6, base: G.z(480), top: G.z(640) });
	updrafts.push({ kind: 'column', x: kx, y: ky, r: 22, lift: 10, base: G.z(480), top: r1(UNDER.top + 150), island: 'kite_barrow' });
	updrafts.push({ kind: 'column', x: lx, y: ly, r: 22, lift: 10, base: G.z(480), top: r1(UNDER.top + 150), island: 'lantern_shelf' });
}

// ---------------------------------------------------------------- the island rules' check (printed, not enforced)
const report = [];
const gap = (a, b) => edgeGap(a, b, 0.95);
for (const I of islands) if (I.size < 40) report.push(`${I.id} under 40 m`);
for (const I of islands) {
	const near = islands.filter(J => J !== I && J.zone !== 'W5' === (I.zone !== 'W5')).map(J => [J, gap(I, J)]).sort((a, b) => a[1] - b[1])[0];
	if (near && near[1] > 220) report.push(`${I.id}: nearest island ${near[0].id} is ${Math.round(near[1])} m away`);
	// Glide reach: a higher island or a column top within 9 m of glide per 1 m of height (the levistone glider's 5.5:1 is
	// the best; the crude glider's 3:1 is the rule here).
	const fromAbove = islands.some(J => J !== I && J.z > I.z && Math.max(0, gap(I, J)) < (J.z - I.z) * 3)
		|| updrafts.some(u => (u.kind === 'column' || u.kind === 'flue' || u.kind === 'ridge' || u.kind === 'gap') && u.top > I.z && Math.max(0, Math.hypot(u.x - I.x, u.y - I.y) - I.rMin) < (u.top - I.z) * 3);
	if (!fromAbove) report.push(`${I.id}: no glide line from a higher island or a column`);
}

// ---------------------------------------------------------------- the decoration and kit fill rule (on the ground: 125 m)
const poiPts = () => [...sites.map(s => [s.x, s.y]), ...kit.map(k => [k.x, k.y]), ...lifts.map(l => [l.foot[0], l.foot[1]])];
{
	// Islands: >= 1 POI each, >= 3 on islands over 150 m (tops up with round houses, cairns and pools).
	for (const I of islands) {
		const own = [...sites, ...kit].filter(s => s.island === I.id).length;
		const want = I.size > 150 ? 3 : 1;
		for (let k = own; k < want; k++) kitAt(k % 2 ? 'wind_cairn' : 'round_house', I.id, [-0.5, 0.45, -0.1][k % 3], [0.3, -0.35, 0.5][k % 3], { variant: k % 4, fill: true });
	}
}

// ---------------------------------------------------------------- wind-poles: every 150 m along bridges and on island lips
const poles = [];
for (const b of bridges) {
	if (b.kind === 'line' || b.kind === 'ladder') continue;
	const L = Math.hypot(b.b[0] - b.a[0], b.b[1] - b.a[1]);
	poles.push([b.a[0], b.a[1], b.a[2], Math.round(Math.atan2(b.b[1] - b.a[1], b.b[0] - b.a[0]) / DEG)]);
	if (b.kind !== 'stub' && b.kind !== 'hanging') for (let t = 150; t < L - 30; t += 150) poles.push([r1(lerp(b.a[0], b.b[0], t / L)), r1(lerp(b.a[1], b.b[1], t / L)), r1(lerp(b.a[2], b.b[2], t / L)), Math.round(Math.atan2(b.b[1] - b.a[1], b.b[0] - b.a[0]) / DEG)]);
}

// ---------------------------------------------------------------- gust lanes (SKY 2.5): island lips, bridges, the ground's ridge
// Each lane: points [x, y, z] along it and its drop side (a unit vector, map metres).
const gustLanes = [];
for (const b of bridges) {
	if (!['deck', 'planks'].includes(b.kind)) continue;
	const dx = b.b[0] - b.a[0], dy = b.b[1] - b.a[1], L = Math.hypot(dx, dy);
	// The drop side is downwind (the wind blows from the east: toward -x) across the bridge.
	let nx = -dy / L, ny = dx / L;
	if (nx > 0) { nx = -nx; ny = -ny; }
	gustLanes.push({ id: `lane_${b.id}`, points: [b.a, [r1((b.a[0] + b.b[0]) / 2), r1((b.a[1] + b.b[1]) / 2), r1((b.a[2] + b.b[2]) / 2)], b.b], drop: [r1(nx), r1(ny)], width: b.width / 2 + 3 });
}
for (const I of islands) {
	if (I.zone === 'W5' || I.size < 60) continue;
	// The west (lee) lip: a lane along it, the drop outward.
	const pts = [];
	for (const a of [150, 180, 210]) {
		const ang = a * DEG;
		const t = lipPointToward(I.id, I.x + Math.cos(ang) * 1000, I.y + Math.sin(ang) * 1000, 3);
		pts.push([r1(t[0]), r1(t[1]), I.z]);
	}
	gustLanes.push({ id: `lane_${I.id}`, points: pts, drop: [-1, 0], width: 8, island: I.id });
}
// The W1 teacher: three poles along the cliff lip and a 5 m drop onto turf (a step cut in the lip: see the dressing).
{
	const T = kit.find(k => k.kind === 'teacher_gust');
	gustLanes.push({ id: 'lane_teacher', points: [[T.x, T.y - 18, r1(hAt(T.x, T.y - 18))], [T.x, T.y, r1(hAt(T.x, T.y))], [T.x, T.y + 18, r1(hAt(T.x, T.y + 18))]], drop: [-1, 0], width: 7, teacher: true });
}

// ---------------------------------------------------------------- micro-hazards (SKY 2.5)
// Lee rotors (W1): on the lee (west) side of every Lift Steps island, and over the cliff lips' lee.
const rotors = [];
for (const I of islands.filter(I => I.zone === 'W1')) rotors.push({ x: r1(I.x - I.r - 35), y: I.y, z: I.z - 20, r: 40, h: 70, island: I.id });
// Sinking stones (W2): stepping-stone lines between garden islands (5-9 m stones, 8-14 m apart, a gentle climb).
const stones = [];
const stoneLine = (a, b) => {
	const pa = lip(a, b, 2), pb = lip(b, a, 2), za = isl[a].z, zb = isl[b].z;
	const L = Math.hypot(pb[0] - pa[0], pb[1] - pa[1]), n = Math.max(2, Math.round(L / 11));
	const pts = [];
	for (let k = 1; k < n; k++) { const t = k / n; pts.push([r1(lerp(pa[0], pb[0], t) + 2 * Math.sin(k * 1.7)), r1(lerp(pa[1], pb[1], t) + 2 * Math.cos(k * 2.3)), r1(lerp(za, zb, t) - 0.6), 5 + Math.round(rnd() * 4)]); }
	stones.push({ id: `${a}-${b}`, from: a, to: b, stones: pts });
};
stoneLine('berry_isle', 'nets');
stoneLine('silk_isle', 'weeping_isle');
stoneLine('moss_stair', 'nets');
stoneLine('twin_west', 'drift_rock');
// The teacher stone: one stone 4 m over the turf by Flax Isle's east lip.
{ const T = kit.find(k => k.kind === 'teacher_stone'); stones.push({ id: 'teacher', from: 'flax_isle', to: 'flax_isle', teacher: true, stones: [[T.x, T.y, isl.flax_isle.z + 4, 6]] }); }
// Downbursts (W3): over the glide lines between the bridge islands.
const downbursts = [];
const midOf = (a, b) => [r1((isl[a].x + isl[b].x) / 2), r1((isl[a].y + isl[b].y) / 2), r1(Math.max(isl[a].z, isl[b].z) + 60)];
for (const [a, b] of [['eyrie_rock', 'tollgate'], ['mane_ledges', 'long_deck'], ['span_south', 'mane_ledges'], ['last_toll', 'brink'], ['tollgate', 'span_north']]) downbursts.push({ at: midOf(a, b), r: 15, from: a, to: b });

// ---------------------------------------------------------------- waterfalls (L2 + the pools' falls)
const falls = [];
for (const [u, v, w] of [[-0.25, 1, 14], [0.15, 1, 18], [0.55, 1, 12]]) { const p = onIsland('weeping_isle', u, v * 0.98); falls.push({ island: 'weeping_isle', x: p[0], y: p[1], z: isl.weeping_isle.z - 2, width: w, drop: 250, yaw: isl.weeping_isle.yaw + 90 }); }
for (const [id, u, v, w, d] of [['terrace_isle', -0.6, 0.6, 6, 170], ['flax_isle', 0.7, 0.6, 5, 160], ['twin_east', 0.6, 0.6, 4, 150], ['twin_west', -0.6, 0.6, 3, 150], ['moss_stair', -0.6, 0.7, 4, 180]]) { const p = onIsland(id, u, v * 0.98); falls.push({ island: id, x: p[0], y: p[1], z: isl[id].z - 1, width: w, drop: d, yaw: isl[id].yaw + Math.atan2(v, u) / DEG }); }

// ---------------------------------------------------------------- resources (SKY 2.6, build plan 2.8)
const resources = { levistone_shard: [], keel: [], core: [], gossamer: [], cloudpine: [], iron: [], tin: [], copper: [], windflax: [], cloudberry: [], feather: [], water: [] };
// Shard fields at the cliff foot (W1 ground): nodes along the apron where the fields are.
// (the old fields lay along the cliff foot at the Lift Steps' east edge: on the ground under them here)
const SHARD_FIELDS = [[-8650, 120], [-8950, 70], [-9300, 80], [-8300, 60], [-9600, 50]];
for (const [sy, w] of SHARD_FIELDS) for (let k = 0; k < Math.round(w / 18); k++) { const y = sy - w + (2 * w) * (k + 0.5) / Math.round(w / 18); const [x, Y] = W1xy(1745 - 25 * (0.3 + 0.4 * rnd()), y); resources.levistone_shard.push([x, Y, r1(hAt(x, Y))]); }
// Keels under the islands (on the keel outcrops, plus one under every big island)
for (const k of kit.filter(k => k.kind === 'keel_outcrop')) resources.keel.push([k.x, k.y, k.island]);
for (const I of islands) if (I.size >= 150 && I.zone !== 'W5' && !kit.some(k => k.kind === 'keel_outcrop' && k.island === I.id)) { const p = onIsland(I.id, -0.4, 0.5); resources.keel.push([p[0], p[1], I.id]); }
// Cores in the Weeping Isle's caves (2 per cave)
for (const c of sites.filter(s => s.kind === 'weeping_cave')) { resources.core.push([c.x, c.y, 'weeping_isle', c.cave, 0]); resources.core.push([c.x, c.y, 'weeping_isle', c.cave, 1]); }
// Iron and tin in the caves (the deeper the better), copper on the W1 ground
for (const c of sites.filter(s => s.kind === 'weeping_cave')) { resources.iron.push([c.x, c.y, 'weeping_isle', c.cave, 2]); if (c.cave >= 2) resources.tin.push([c.x, c.y, 'weeping_isle', c.cave, 3]); }
for (const [x, y] of [[1230, -8420], [1320, -8690], [1120, -9020], [1420, -9370], [1050, -9620], [1480, -8180]].map(([x, y]) => W1xy(x, y))) resources.copper.push([x, y, r1(hAt(x, y))]);
// Gossamer: on the drifts + on W2 cedars
for (const k of kit.filter(k => k.kind === 'gossamer')) resources.gossamer.push([k.x, k.y, k.island]);
for (const id of ['weeping_isle', 'silk_isle', 'flax_isle', 'kitefield']) { const p = onIsland(id, 0.4, -0.45); resources.gossamer.push([p[0], p[1], id]); }
// Wild Windflax and Cloudberry on W2's terraces (and the Cloud Garden's beds)
for (const id of ['flax_isle', 'weeping_isle', 'moss_stair', 'berry_isle', 'silk_isle']) for (let k = 0; k < 4; k++) { const p = onIsland(id, -0.5 + k * 0.33, 0.25 * ((k % 2) * 2 - 1)); resources[k % 3 === 2 ? 'cloudberry' : 'windflax'].push([p[0], p[1], id]); }
for (const id of ['berry_isle', 'drowned_garden', 'twin_east']) { const p = onIsland(id, 0.3, 0.3); resources.cloudberry.push([p[0], p[1], id]); }
// Cloudpine: a felling tree per island (the island's decoration trees are scenery; these are the axe nodes)
for (const I of islands) if (I.kind !== 'temple' && I.size >= 60) { const p = onIsland(I.id, 0.55, 0.45); resources.cloudpine.push([p[0], p[1], I.id]); if (I.size > 150) { const q = onIsland(I.id, -0.6, -0.3); resources.cloudpine.push([q[0], q[1], I.id]); } }
// Puffwing feathers at the rookery, water at the pools
{ const R = sites.find(s => s.id === 'H4'); for (let k = 0; k < 3; k++) resources.feather.push([r1(R.x + 8 * Math.cos(k * 2.1)), r1(R.y + 8 * Math.sin(k * 2.1)), 'ewe_isle']); }
for (const k of kit.filter(k => k.kind === 'fall_pool')) resources.water.push([k.x, k.y, k.island]);

// ---------------------------------------------------------------- the sky graph (flyers: SKY 2.9 flyer rule)
const nodes = [], edges = [];
for (const I of islands) {
	nodes.push([I.x, I.y, I.z + 30, I.id, 'top']);
	for (let a = 0; a < 360; a += 90) { const p = lipPointToward(I.id, I.x + Math.cos(a * DEG) * 900, I.y + Math.sin(a * DEG) * 900, -18); nodes.push([r1(p[0]), r1(p[1]), I.z - 10, I.id, 'lip']); }
}
for (const u of updrafts) if (u.kind !== 'ridge') nodes.push([u.x, u.y, r1(u.top - 20), u.island ?? u.kind, 'column']);
for (let a = 0; a < nodes.length; a++) for (let b = a + 1; b < nodes.length; b++) {
	const d = Math.hypot(nodes[a][0] - nodes[b][0], nodes[a][1] - nodes[b][1], nodes[a][2] - nodes[b][2]);
	if (d < 420 && (nodes[a][3] !== nodes[b][3] || d > 30)) edges.push([a, b]);
}

// ---------------------------------------------------------------- arenas and routes (SKY 2.10, 2.11)
const lidFront = lipPointToward('lid_gate', RING.x, RING.y, 8);
const arenas = {
	aeolith: { x: RING.x, y: RING.y, z: RING.z, radius: 90, runback: [r1(isl.lid_gate.x + 12), r1(isl.lid_gate.y + 20), isl.lid_gate.z], altar: [r1(isl.lid_gate.x - 10), r1(isl.lid_gate.y), isl.lid_gate.z], door: [r1(lidFront[0]), r1(lidFront[1]), isl.lid_gate.z] },
	bridge_sentinel: { x: isl.tollgate.x, y: isl.tollgate.y, z: isl.tollgate.z, radius: 65, runback: [...onIsland('tollgate', 0.7, 0.2), isl.tollgate.z], fallTo: [isl.winch_isle.x, isl.winch_isle.y, isl.winch_isle.z] },
	old_gulper: { x: isl.rain_lagoon.x, y: isl.rain_lagoon.y, z: isl.rain_lagoon.z + 4, radius: 65, runback: [...onIsland('rain_lagoon', -0.95, 0), isl.rain_lagoon.z] },
	kyrra: { x: isl.eyrie_rock.x, y: isl.eyrie_rock.y, z: isl.eyrie_rock.z, radius: 65 },
};
// Kyrra's loop over W3 (2.4 km): Tollgate to Brink and back over Eyrie Rock, 60-120 m over the islands.
const KYRRA = ['eyrie_rock', 'tollgate', 'span_north', 'span_south', 'mane_ledges', 'long_deck', 'last_toll', 'brink', 'last_toll', 'mane_ledges', 'winch_isle', 'eyrie_rock'];
const kyrraRoute = KYRRA.map((id, k) => [isl[id].x, isl[id].y, isl[id].z + 70 + 30 * Math.sin(k)]);
const kyrraLand = ['mane_ledges', 'tollgate', 'last_toll'];

// ---------------------------------------------------------------- the Turning Wind (SKY 2.15)
// Drift splines for islands under 120 m: 40-120 m downwind-reversed (east, the event's wind is from the west), then hold.
const drift = [];
for (const I of islands) {
	// Chained islands hold: a bridge, a lift, a chain walk or a stepping-stone line ends on them (SKY 2.15: the free ones drift).
	if (I.claim || I.zone === 'W5' || bridges.some(b => b.from === I.id || b.to === I.id) || stones.some(s => s.from === I.id || s.to === I.id) || lifts.some(l => l.island === I.id) || ['vane_east', 'vane_west', 'chainfoot'].includes(I.id)) continue;   // the Fallen Vanes lie across both Vane Rocks; Chainfoot's lift station faces its twin
	const len = 40 + Math.round(rnd() * 80), ang = (-25 + rnd() * 50) * DEG;   // eastward, +-25 deg
	drift.push({ island: I.id, to: [r1(I.x + Math.cos(ang) * len), r1(I.y + Math.sin(ang) * len), I.z + Math.round(rnd() * 12 - 6)] });
}
const cloudBridges = [['first_isle', 'highstep'], ['flax_isle', 'weeping_isle'], ['kitefield', 'gap'], ['tollgate', 'last_toll'], ['last_toll', islands.filter(J => J.group === 'MAIN' && (J.zone === 'W1' || J.zone === 'W2')).sort((a, b) => Math.hypot(a.x - isl.last_toll.x, a.y - isl.last_toll.y) - Math.hypot(b.x - isl.last_toll.x, b.y - isl.last_toll.y))[0].id], ['wheel_isle', 'lid_gate']].map(([a, b]) => {
	const A = isl[a], B = b === 'gap' ? { x: UNDER.gap[0], y: UNDER.gap[1], z: UNDER.top + 2 } : isl[b];
	const pa = lipPointToward(a, B.x, B.y, 2), pb = b === 'gap' ? [B.x, B.y] : lipPointToward(b, A.x, A.y, 2);
	return { from: a, to: b, a: [r1(pa[0]), r1(pa[1]), A.z], b: [r1(pb[0]), r1(pb[1]), B.z], width: 4 };
});
const shardFalls = [];
for (let k = 0; k < 20; k++) { const I = islands.filter(i => i.zone !== 'W5')[Math.floor(rnd() * 38)]; const p = onIsland(I.id, rnd() * 1.2 - 0.6, rnd() * 1.2 - 0.6); shardFalls.push([p[0], p[1], I.id]); }

// ---------------------------------------------------------------- secrets and lore (SKY 2.7, 2.8, 2.14)
const secrets = [
	{ id: 'keel_vault', kind: 'cache', at: sites.find(s => s.id === 'U8') && [isl.tube_isle.x, isl.tube_isle.y], island: 'tube_isle', under: 22, gives: { levistone_core: 6, kitewright_glaive: 1 } },
	{ id: 'third_cave', kind: 'cave', island: 'weeping_isle', site: 'C3' },
	{ id: 'wind_rose', kind: 'rose', island: 'still_pool', gives: { bronze_ingot: 10, bp_gale_arrow: 1 } },
	{ id: 'bonebell_echo', kind: 'echo', island: 'bonebell', gives: { talisman_last_kite: 1 } },
	{ id: 'wheel_chain', kind: 'walk', bridge: 'wheel_chain' },
	{ id: 'pearl_lagoon', kind: 'cache', island: 'rain_lagoon', depth: 12, gives: { bronze_ingot: 8, levistone: 6, skysilk: 2 } },
];
const lore = [
	['kitewright_bowl', 'H1'], ['kite_of_the_given', 'H2'], ['bone_tube', 'H8'], ['wheelwrights_plan', 'H13'], ['gardeners_mask', 'H14'],
	['unfinished_kite', 'U5'], ['serpent_anchor_rubbing', 'U6'], ['bone_tube', 'U2'],
];

// ---------------------------------------------------------------- where the Sky's air is (WRSkyIsles::Contains on a map file)
// The layout's band, a disc round every island outside it (its outline + 200 m) and round the Floating Shrines; the air
// there from AREA.over m above the ground up is the Sky's (under it, the land's own).
const inBand = (x, y) => {
	const th = bearing(x, y), r = Math.hypot(x, y);
	return (BAND.from > BAND.to ? th >= BAND.from || th <= BAND.to : th >= BAND.from && th <= BAND.to) && r >= BAND.r1 && r <= BAND.r2;
};
const discs = islands.filter(I => I.group !== 'W4' && !inBand(I.x, I.y)).map(I => [I.x, I.y, r1(I.r + 200)]);
discs.push([FLUE.x, FLUE.y, r1(Math.max(...islands.filter(I => I.group === 'W4').map(I => Math.hypot(I.x - FLUE.x, I.y - FLUE.y) + I.r)) + 200)]);
const AREA = { band: { from: BAND.from, to: BAND.to, r1: BAND.r1, r2: BAND.r2 }, discs, over: 250 };

// ---------------------------------------------------------------- write Data/wildreach_sky_islands.json
const xs = islands.flatMap(I => [I.x - I.r, I.x + I.r]), ys = islands.flatMap(I => [I.y - I.r, I.y + I.r]);
const out = {
	_comment: 'Generated by Tools/terrain/sky_content.mjs from the Old Island\'s sky (Tools/terrain/sky.mjs; edit the scripts, not this file): the Sky islands over the round island (L_Wildreach), the same schema as Data/sky.json (FWRSkyIsleData, WRSkyIsleTypes.cpp). Map metres (x east, y south, z up, absolute; game cm = m x 100). area: where the Sky\'s air is on this map (band: bearings from/to clockwise from north and radii r1/r2 from the island\'s centre; discs [x, y, r]; over: metres over the ground it starts). flue: the Fungal caverns\' shaft (throat radius, rim = the ground round it, floor). camps: the lift-keepers\' camps on the ground; road: none. Everything else as in Data/sky.json.',
	frame: { x0: Math.floor(Math.min(...xs) - 500), y0: Math.floor(Math.min(...ys) - 500), x1: Math.ceil(Math.max(...xs) + 500), y1: Math.ceil(Math.max(...ys) + 500) },
	area: AREA,
	flue: FLUE,
	islands: islands.map(I => ({ id: I.id, name: I.name, zone: I.zone, x: I.x, y: I.y, z: I.z, size: I.size, aspect: I.aspect, yaw: I.yaw, kind: I.kind, seed: I.seed, claim: I.claim, terraces: I.terraces ?? 0, falls: I.falls ?? 0, caves: I.caves ?? 0, beard: I.beard ?? 0, pool: I.pool ?? 0, lagoon: I.lagoon ?? 0, hill: I.hill ?? 0, tilt: I.tilt ?? 0, spore: I.spore ?? 0, spire: I.spire ?? 0, overhang: I.overhang ?? 0, ledges: I.ledges ?? 0 })),
	ring: RING,
	undercloud: UNDER,
	camps: CAMPS.map(c => [c.x, c.y, r1(c.z)]),
	road: ROAD,
	sites, kit, lifts, bridges, poles, updrafts, gustLanes, rotors, stones, downbursts, falls, resources,
	graph: { nodes, edges },
	arenas,
	kyrra: { route: kyrraRoute.map(p => p.map(r1)), lands: kyrraLand },
	event: { drift, cloudBridges, shardFalls },
	secrets, lore,
};
// (SKY_DRY=1: only Saved/RoundIsland/sky_dry.json, for a look; the map's files untouched)
const DRY = !!process.env.SKY_DRY;
fs.mkdirSync(path.join(root, 'Saved', 'RoundIsland'), { recursive: true });
fs.writeFileSync(DRY ? path.join(root, 'Saved', 'RoundIsland', 'sky_dry.json') : path.join(root, 'Data', 'wildreach_sky_islands.json'), JSON.stringify(out) + '\n');

// ---------------------------------------------------------------- the Wind players' waking camp (round_ground.mjs: the camps)
if (!DRY) {
	const W = isl.waking_isle, dome = Math.min(12, Math.max(3, W.size * 0.03)), at = onIsland('waking_isle', -0.15, 0);
	const start = { tag: 'sky_islands', at, floor: r1(W.z + dome * (1 - 0.15 * 0.15)), yaw: W.yaw };
	fs.mkdirSync(path.join(root, 'Saved', 'RoundIsland'), { recursive: true });
	fs.writeFileSync(path.join(root, 'Saved', 'RoundIsland', 'sky_islands_cuts.json'), JSON.stringify({ _comment: 'Generated by Tools/terrain/sky_content.mjs for round_ground.mjs: the Wind players\' waking camp on the waking isle (start: at, floor m, yaw).', start }));
}

// ---------------------------------------------------------------- the map's world file: the shrines on their islands, Yara, the biome row
if (!DRY) {
	const WORLD = read('Data/world.json'), W = read('Data/wildreach_world.json');
	const mine = (row) => row && row.biome === 'sky_islands';
	const place = (row) => {
		const I = isl[row.island], G = GROUPS[I.group], [x, y] = G.xy(row.at[0], row.at[1]);
		const { at, land, _why, yaw, ...rest } = row;
		const o = { ...rest, at: [x, y], map: 'L_Wildreach', land: 'island' };
		if (typeof yaw === 'number') o.yaw = normDeg(yaw + G.rot);
		return o;
	};
	W.shrines = W.shrines || { list: [] };
	W.shrines.list = (W.shrines.list || []).filter(r => !mine(r));
	for (const r of WORLD.shrines.list) if (mine(r)) W.shrines.list.push(place(r));
	W.masters = (W.masters || []).filter(m => m.id !== 'yara');
	// (her quests' map marks, world.json quests.yara "mark" on the Old Island, moved as the islands round them were: by the
	// group of the old island nearest each (the Cloud Gardens' among the garden isles, the Lid Gate's on its own); one per
	// quest, null for a quest with none. Missing till 12-08: the map showed nothing for them.)
	const marks = (WORLD.quests && WORLD.quests.yara || []).map((q) => {
		if (!q.mark) return null;
		const near = OLD.reduce((b, I) => (!b || Math.hypot(I.x - q.mark[0], I.y - q.mark[1]) < Math.hypot(b.x - q.mark[0], b.y - q.mark[1]) ? I : b), null);
		const G = GROUPS[groupOf(near.zone)];
		return [...G.xy(q.mark[0], q.mark[1]), r1(G.z(q.mark[2]))];
	});
	for (const m of WORLD.masters) if (m.id === 'yara') { const p = place(m); W.masters.push({ id: m.id, map: 'L_Wildreach', at: p.at, yaw: p.yaw, land: 'island', island: m.island, marks }); }
	W.biomes = W.biomes || {};
	W.biomes.sky_islands = { ...WORLD.biomes.sky_islands, centre: (() => { const w1 = islands.filter(I => I.zone === 'W1' && I.group === 'MAIN'); return [Math.round(w1.reduce((t, I) => t + I.x, 0) / w1.length), Math.round(w1.reduce((t, I) => t + I.y, 0) / w1.length)]; })(), land: 'island' };
	fs.writeFileSync(path.join(root, 'Data', 'wildreach_world.json'), JSON.stringify(W, null, 1));
}

// ---------------------------------------------------------------- the map's place list (wildreach_dressing.json "pois"): the
// landmarks and the camps (the lift-keepers' and the waking isle's), as sky.mjs listed them on the Old Island
if (!DRY) {
	const dressPath = path.join(root, 'Data', 'wildreach_dressing.json');
	const dress = JSON.parse(fs.readFileSync(dressPath, 'utf8'));
	dress.pois = (dress.pois || []).filter(p => p.biome !== 'sky_islands');
	const topOf = (I) => I.z + Math.min(12, Math.max(3, I.size * 0.03));
	for (const s of sites) {
		const kind = s.camp ? 'camp' : s.landmark ? 'landmark' : null;
		if (!kind) continue;
		const z = s.island ? topOf(isl[s.island]) : (s.z ?? hAt(s.x, s.y));
		dress.pois.push({ name: s.name, kind, x: Math.round(s.x * 100), y: Math.round(s.y * 100), z: Math.round(z * 100), biome: 'sky_islands' });
	}
	{ const I = isl.waking_isle; dress.pois.push({ name: I.name, kind: 'camp', x: Math.round(I.x * 100), y: Math.round(I.y * 100), z: Math.round(topOf(I) * 100), biome: 'sky_islands' }); }
	fs.writeFileSync(dressPath, JSON.stringify(dress));
}

// ---------------------------------------------------------------- report
{
	const area = (I) => Math.PI * I.r * I.rMin;
	const by = {};
	for (const I of islands) { const q = (by[I.group] ??= { n: 0, a: 0, z0: 1e9, z1: -1e9, o0: 1e9, o1: -1e9 }); const o = I.z - highUnder(I.x, I.y, I.r); q.n++; q.a += area(I); q.z0 = Math.min(q.z0, I.z); q.z1 = Math.max(q.z1, I.z); q.o0 = Math.min(q.o0, o); q.o1 = Math.max(q.o1, o); }
	for (const [g, q] of Object.entries(by)) console.error(`  ${g}: ${q.n} islands, ${(q.a / 1e6).toFixed(3)} km2, tops ${Math.round(q.z0)}..${Math.round(q.z1)} m, over their ground ${Math.round(q.o0)}..${Math.round(q.o1)} m`);
	console.error(`sky: ${islands.length} islands, ${(islands.reduce((t, I) => t + area(I), 0) / 1e6).toFixed(2)} km2 of tops; ${islands.filter(I => inBand(I.x, I.y)).length} in the band; the Flue at ${FLUE.x},${FLUE.y} rim ${FLUE.rim} floor ${FLUE.floor}; the ring at ${RING.z} m`);
}
console.error(`islands ${islands.length}, sites ${sites.length}, kit ${kit.length}, bridges ${bridges.length}, updrafts ${updrafts.length}, lanes ${gustLanes.length}, poles ${poles.length}, graph ${nodes.length}/${edges.length}`);
console.error(`lifts: ${lifts.map(l => `${l.island} from ${l.foot[2]} m to ${l.top} m (${Math.round(l.top - l.foot[2])} m)`).join('; ')}`);
for (const k of Object.keys(resources)) console.error(`  ${k}: ${resources[k].length}`);
if (report.length) console.error('ISLAND RULES:\n  ' + report.join('\n  ')); else console.error('island rules: all hold');
