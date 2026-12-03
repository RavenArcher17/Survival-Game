// The round island's map places, last of the chain (after every land's dressing has written its own pois into
// Data/wildreach_dressing.json): every land cave with a way in from the surface, at its mouth, as a "cave" poi (the map,
// the compass and the discovery banner). Each dressing script wrote its own land's landmarks and camps, but only the
// Volcanic's and the Tundra's caves (fire_frost_dressing.mjs): the other lands' 24 caves were on no map. Left off: the
// underground ways' rooms (reached from below, not the surface) and the Hollow Root (the forest's hidden sub-biome).
// Also, as the last writer of the dressing file: nothing of any land's dressing stands in the layers' ways out (the
// Crystal caves' and the Fungal caverns' trenches, cut in the ground last of round_ground.mjs, from
// Saved/RoundIsland/<layer>_cuts.json) or over their holes (a snow pine stood on the Waking Geode's trench floor, in
// front of its portal): each land's dressing script reads the finished ground but not the layers' cuts.
//   node Tools/terrain/round_pois.mjs   (after ocean_dressing.mjs)
import fs from "fs";
import path from "path";
import { fileURLToPath } from "url";
import { heightfield } from "./layer_map.mjs";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
const read = (p) => JSON.parse(fs.readFileSync(path.join(root, p), "utf8"));
const LAND = read("Data/lands/island.json"), D = read("Data/wildreach_dressing.json");
const HIDDEN = new Set(["hollow"]);
const caves = (LAND.caves || []).filter((c) => !c.room && !HIDDEN.has(c.id) && Array.isArray(c.mouth));
const name = (c) => (c.name || c.id).replace(/^the /, "The ");
D.pois = (D.pois || []).filter((p) => p.kind !== "cave").concat(caves.map((c) => ({
	name: name(c), kind: "cave", x: Math.round(c.mouth[0] * 100), y: Math.round(c.mouth[1] * 100), z: Math.round(c.mouth[2] * 100), biome: c.biome,
})));
{
	// a way's point is open where its floor is within its open metres of the ground (round_ground.mjs's test, on the cut
	// ground): clear 9 m round it (the trench's flat floor is 6 m either side); a hole: its radius and 3 m
	const G = heightfield(LAND, "island_ground.bin"), clear = [];
	for (const layer of ["crystal", "fungal"]) {
		const p = path.join(root, `Saved/RoundIsland/${layer}_cuts.json`);
		if (!fs.existsSync(p)) continue;
		const C = JSON.parse(fs.readFileSync(p, "utf8"));
		for (const [x, y, z, open] of C.ramp || []) if (z >= G(x, y) - (open ?? 3) - 0.5) clear.push([x, y, 9]);
		for (const [x, y, r] of C.holes || []) clear.push([x, y, r + 3]);
	}
	const CELL = 32, grid = new Map(), key = (i, j) => i * 100003 + j;
	for (const c of clear) for (let i = Math.floor((c[0] - c[2]) / CELL); i <= Math.floor((c[0] + c[2]) / CELL); i++) for (let j = Math.floor((c[1] - c[2]) / CELL); j <= Math.floor((c[1] + c[2]) / CELL); j++) { const k = key(i, j); if (!grid.has(k)) grid.set(k, []); grid.get(k).push(c); }
	const inside = (x, y) => (grid.get(key(Math.floor(x / CELL), Math.floor(y / CELL))) || []).some(([cx, cy, r]) => (x - cx) ** 2 + (y - cy) ** 2 < r * r);
	let cut = 0;
	for (const [kind, arr] of Object.entries(D.instances || {})) {
		const keep = [];
		for (let i = 0; i + 4 < arr.length; i += 5) { if (inside(arr[i] / 100, arr[i + 1] / 100)) { cut++; continue; } keep.push(arr[i], arr[i + 1], arr[i + 2], arr[i + 3], arr[i + 4]); }
		D.instances[kind] = keep;
		if (D.counts) D.counts[kind] = keep.length / 5;
	}
	console.log(`the layers' ways out and holes cleared of ${cut} dressing pieces (${clear.length} spots)`);
}
fs.writeFileSync(path.join(root, "Data/wildreach_dressing.json"), JSON.stringify(D));
const by = {};
for (const p of D.pois) by[p.kind] = (by[p.kind] || 0) + 1;
console.log(`map places: ${caves.length} caves; ${Object.entries(by).map(([k, v]) => `${v} ${k}`).join(", ")}`);
