// Point every creature on a body of its own at the material creature_glow.py made for that body (MI_<Folder>Glow, else
// MI_<Folder>Skin: its baked fur / scales / feathers, its glowing parts).
//   node Tools/art/wire_skins.mjs Folder[:nightGlow] [Folder ...]
// Every creature whose mesh is in /Game/Creatures/<Folder>/ gets "materials": [that instance], except one painted with
// a look.tint (its tint material is made over the mesh's own at runtime: a boss in another creature's colours).
// :nightGlow sets "nightGlow" too: the glow's strength by full dark (nothing by day), for the ones that glow at night.
// Each creature is one line of Data/creatures.json (the line is rewritten, the rest of the file kept as it is).
// Run it after wire_creatures.mjs, which drops the materials of a borrowed body.
import fs from "fs";
import path from "path";
import { fileURLToPath } from "url";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..", "..");
const file = path.join(root, "Data/creatures.json");
const lines = fs.readFileSync(file, "utf8").split("\n");
const mats = new Map(), night = new Map();
for (const arg of process.argv.slice(2)) {
	const [folder, glow] = arg.split(":");
	if (glow) night.set(folder, Number(glow));
	const pick = ["Glow", "Skin"].find((k) => fs.existsSync(path.join(root, "Content/Creatures", folder, `MI_${folder}${k}.uasset`)));
	if (!pick) { console.log("no material made for", folder); continue; }
	mats.set(folder, `/Game/Creatures/${folder}/MI_${folder}${pick}.MI_${folder}${pick}`);
}
for (let i = 0; i < lines.length; i++) {
	const m = lines[i].match(/^(\s*)(\{.*\})(,?)(\r?)$/);
	if (!m) continue;
	let o;
	try { o = JSON.parse(m[2]); } catch { continue; }
	const folder = (o.mesh || "").match(/^\/Game\/Creatures\/([^/]+)\//)?.[1];
	if (!folder || !mats.has(folder) || !o.ownBody) continue;
	if (o.look && o.look.tint) { console.log(`  ${o.id}: keeps its tint`); continue; }
	o.materials = [mats.get(folder)];
	if (night.has(folder)) o.nightGlow = night.get(folder);
	lines[i] = m[1] + JSON.stringify(o) + m[3] + m[4];
	console.log("skinned", o.id, "->", mats.get(folder));
}
const text = lines.join("\n");
JSON.parse(text);
fs.writeFileSync(file, text);
