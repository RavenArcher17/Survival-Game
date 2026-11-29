// The round island's map places, last of the chain (after every land's dressing has written its own pois into
// Data/wildreach_dressing.json): every land cave with a way in from the surface, at its mouth, as a "cave" poi (the map,
// the compass and the discovery banner). Each dressing script wrote its own land's landmarks and camps, but only the
// Volcanic's and the Tundra's caves (fire_frost_dressing.mjs): the other lands' 24 caves were on no map. Left off: the
// underground ways' rooms (reached from below, not the surface) and the Hollow Root (the forest's hidden sub-biome).
//   node Tools/terrain/round_pois.mjs   (after ocean_dressing.mjs)
import fs from "fs";
import path from "path";
import { fileURLToPath } from "url";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
const read = (p) => JSON.parse(fs.readFileSync(path.join(root, p), "utf8"));
const LAND = read("Data/lands/island.json"), D = read("Data/wildreach_dressing.json");
const HIDDEN = new Set(["hollow"]);
const caves = (LAND.caves || []).filter((c) => !c.room && !HIDDEN.has(c.id) && Array.isArray(c.mouth));
const name = (c) => (c.name || c.id).replace(/^the /, "The ");
D.pois = (D.pois || []).filter((p) => p.kind !== "cave").concat(caves.map((c) => ({
	name: name(c), kind: "cave", x: Math.round(c.mouth[0] * 100), y: Math.round(c.mouth[1] * 100), z: Math.round(c.mouth[2] * 100), biome: c.biome,
})));
fs.writeFileSync(path.join(root, "Data/wildreach_dressing.json"), JSON.stringify(D));
const by = {};
for (const p of D.pois) by[p.kind] = (by[p.kind] || 0) + 1;
console.log(`map places: ${caves.length} caves; ${Object.entries(by).map(([k, v]) => `${v} ${k}`).join(", ")}`);
