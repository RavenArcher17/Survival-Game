// Points for Tools/lifetest.ps1 (the round island's creatures in play): per land a couple of its dens (Data/
// wildreach_life.json) or, for the lands that bring out their own populations (the Desert, the Ocean, the Corrupted
// wasteland), a couple of their camps; then every boss's arena or lair on the surface. World cm, "x y".
import fs from "fs";
import path from "path";
import zlib from "zlib";
import { fileURLToPath } from "url";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
const read = (p) => JSON.parse(fs.readFileSync(path.join(root, p), "utf8"));
const cm = (x, y) => `${Math.round(x * 100)} ${Math.round(y * 100)}`;
const LIFE = read("Data/wildreach_life.json");
// The island's ground (a spot the walker can stand on: not lava, a rift, a gorge's edge or the sea).
const LAND = read("Data/lands/island.json"), HF = LAND.heightfield, N = HF.samples;
const BIN = zlib.inflateSync(fs.readFileSync(path.join(root, "Data/lands", HF.file)));
const hAt = (x, y) => { const i = Math.max(0, Math.min(N - 1, Math.round((x - HF.x0) / HF.step))), j = Math.max(0, Math.min(N - 1, Math.round((y - HF.y0) / HF.step))), k = j * N + i; return ((BIN[k * 2] | (BIN[k * 2 + 1] << 8)) - HF.offset) / HF.unitsPerMetre; };
const SURF = Object.fromEntries(LAND.surfaces.map((s) => [s.id, s.class]));
const BAD = new Set(["lava", "lava_crust", "acid", "crevasse", "bed", "lake_bed", "quag", "d_quicksand", "d_brine", "w_crack"].map((k) => SURF[k]));
const surfAt = (x, y) => BIN[N * N * 2 + Math.round((y - HF.y0) / HF.step) * N + Math.round((x - HF.x0) / HF.step)];
const rough = (x, y) => { const h = hAt(x, y); let w = 0; for (let a = 0; a < 8; a++) for (const r of [10, 25, 40]) w = Math.max(w, Math.abs(hAt(x + r * Math.cos(a * Math.PI / 4), y + r * Math.sin(a * Math.PI / 4)) - h)); return w; };
// The gentlest dry ground d m from a point (of 16 ways round).
const standOff = (x, y, d) => {
	let best = null;
	for (let a = 0; a < 16; a++) {
		const px = x + d * Math.cos(a * Math.PI / 8), py = y + d * Math.sin(a * Math.PI / 8);
		if (hAt(px, py) < 3 || BAD.has(surfAt(px, py))) continue;
		const r = rough(px, py);
		if (!best || r < best[2]) best = [px, py, r];
	}
	return best || [x + d, y, 0];
};
const spots = [];
// Dens: the first and a middle one of each land's (zone letters F, S, P, G), stood 30 m off.
for (const [land, re] of [["forest", /^F/], ["swamp", /^S/], ["storm_peaks", /^P/], ["graveyard", /^G/], ["volcanic", /^V/], ["tundra", /^T/]]) {
	const d = LIFE.dens.filter((r) => re.test(r[4]));
	for (const r of [d[0], d[Math.floor(d.length / 2)]].filter(Boolean)) spots.push({ kind: "den", land, name: `${land} den ${r[4]} (${r[2]} / ${r[3]})`, at: cm(r[0] + 30, r[1]), expect: [r[2], r[3]] });
}
// The populations' lands: two camps each (their creatures come out round a player in their zones).
{
	const pois = read("Data/wildreach_dressing.json").pois || [];
	for (const land of ["desert", "ocean"]) {
		for (const c of pois.filter((p) => p.biome === land && p.kind === "camp").slice(0, 2)) spots.push({ kind: "population", land, name: `${land}: ${c.name}`, at: cm(c.x / 100 + 70, c.y / 100 + 70) });
	}
}
// The Wasteland's dens keep off its camps: two of its sub-zones' middles (the Withered Forest, the Quire; the Rift
// Fields' middle is the rift), on standing ground near them.
{
	const L = read("Data/lands/island.json"), G = L.zoneGrid;
	for (const [letter, name] of [["}", "the Withered Forest"], [":", "the Quire"]]) {
		let sx = 0, sy = 0, n = 0;
		G.rows.forEach((r, j) => { for (let i = 0; i < r.length; i++) if (r[i] === letter) { sx += G.x0 + (i + 0.5) * G.cell; sy += G.y0 + (j + 0.5) * G.cell; n++; } });
		if (n) { const [x, y] = standOff(sx / n, sy / n, 30); spots.push({ kind: "population", land: "wasteland", name: `wasteland: ${name}`, at: cm(x, y) }); }
	}
}
// Caves with packs of their own (the Forest's and the Swamp's, WRWorldDressing): the walker at the mouth, the pack
// inside comes out as he arrives (12-01: they came out at world start, far from everyone, and fell through).
{
	const pois = read("Data/wildreach_dressing.json").pois || [];
	for (const [name, expect] of [["The Badger Sett", ["truffler"]], ["The Foxfire Cellar", ["rootcoil"]], ["Reedmouth", ["lanterntoad", "slimeshell"]], ["Peat Cellar", ["bogstalker", "gorgeleech"]]]) {
		const c = pois.find((p) => p.kind === "cave" && p.name === name);
		if (c) spots.push({ kind: "cave", land: c.biome, name: `${c.biome} cave ${name}`, at: cm(c.x / 100, c.y / 100), expect });
	}
}
// Bosses: arenas (x/y or at), lairs, the surface graveyard ones. The walker at the arena's run-back stone where it has one,
// else on the gentlest dry ground 150 m off (nearer, a boss engages and kills him before he is asked; a fixed offset put
// him in the rift, in lava or over a gorge's edge; arenas are placed within 300 m).
const boss = (land, id, p, back) => {
	if (!p || typeof p[0] !== "number") return;
	const [x, y] = back && typeof back[0] === "number" && Math.hypot(back[0] - p[0], back[1] - p[1]) > 60 ? back : standOff(p[0], p[1], 150);
	spots.push({ kind: "boss", land, name: id, at: cm(x, y), expect: [id] });
};
for (const land of ["forest", "swamp", "storm_peaks", "desert", "wasteland", "ocean"]) {
	const D = read(`Data/wildreach_${land}.json`);
	for (const [id, v] of Object.entries(D.arenas || {})) if (!id.startsWith("_")) boss(land, id, Array.isArray(v.at) ? v.at : [v.x, v.y], v.runback);
	// (Vorhollow's island hangs in the rift: the walker on the lip, 15 m back from its edge, where the chain bridge starts)
	const lipBack = (lip, at) => { const d = Math.hypot(lip[0] - at[0], lip[1] - at[1]) || 1; return [lip[0] + (lip[0] - at[0]) / d * 15, lip[1] + (lip[1] - at[1]) / d * 15]; };
	for (const [id, v] of Object.entries(D.bosses || {})) if (!id.startsWith("_") && v && typeof v === "object") { const at = Array.isArray(v.at) ? v.at : [v.x, v.y]; boss(land, id, at, v.runback || (Array.isArray(v.lip) ? lipBack(v.lip, at) : null)); }
}
{
	const G = read("Data/wildreach_graveyard.json");
	for (const s of G.sites || []) if (s.arena) { const b = (G.runback || []).find((r) => r.boss === s.arena); boss("graveyard", s.arena, [s.x, s.y], b ? [b.x, b.y] : null); }
	if (G.gravedigger?.lair) boss("graveyard", "gravedigger", G.gravedigger.lair);
	const S = read("Data/wildreach_swamp.json");
	if (S.arenas?.bloat?.lair) boss("swamp", "bloat", S.arenas.bloat.lair, S.arenas.bloat.runback);
}
for (const b of LIFE.bosses || []) boss(b.id === "vulkarn" || b.id === "obsidian_warden" || b.id === "ignessa" ? "volcanic" : "tundra", b.id, b.at);
// Two of the ring's invasions (Data/wildreach_world.json): one over a road, one over open ground; the walker waits at the
// attacking land's mouth, 30 m off.
const invasions = [];
{
	const pairs = read("Data/wildreach_world.json").invasions?.pairs || [];
	for (const re of [/road/, /marches/]) {
		const i = pairs.findIndex((p) => re.test(p.passName));
		if (i >= 0) { const m = pairs[i].mouths[pairs[i].from]; invasions.push({ index: i, name: `${pairs[i].from} into ${pairs[i].to} by the ${pairs[i].passName}`, at: cm(m[0] + 30, m[1]), leader: pairs[i].leader }); }
	}
}
const seen = new Set();
console.log(JSON.stringify({ spots: spots.filter((s) => { const k = s.kind + s.name; if (seen.has(k)) return false; seen.add(k); return true; }), invasions }));
