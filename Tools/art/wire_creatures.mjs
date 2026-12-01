// Point creatures in Data/creatures.json at their imported meshes + animations (a body of their own).
//   node Tools/art/wire_creatures.mjs id=Folder[:meshYaw[:meshScale]] [id=Folder ...]
// meshScale: a multiplier on the fit (the fit makes the model 2 x halfHeight tall; a lying worm wants its thickness).
// Assumes the rig_quadruped.py / rig_special.py naming: mesh <base>, animations <base>Rig_<Action>, base = lower-case
// Folder. A Mixamo-rigged humanoid boss (survivor_build.py: <base>Armature_Mutant<Clip>) keeps the clip it had for
// each slot when it borrowed another Mixamo body, or gets the Creature Pack set (meshYaw -90 for these). Several ids may share one Folder (a species' young, alpha or elder on its body).
// Each creature is one line of the file (the line is rewritten, the rest of the file kept as it is). What only made a
// borrowed body pass for this one goes: procBody (a code-built body), shape (head/neck/tail morphs), meshScale, the
// borrowed mesh's materials, a portal boss's overlay (M_TameMorph paint for a shared rig), meshWiden, poseLift / legs / animUpper (its pack rig's bones), and the
// look's tint / flatten / stretch / length (the cook's palette painted over another creature's texture, its squash
// and stretch), hideMesh (a body drawn wholly in code over a hidden rig) and hideBones (the borrowed rig's extra bones). look.kind stays (the rules key on it); any other look keys are listed for a look at the land's code.
import fs from "fs";
import path from "path";
import { fileURLToPath } from "url";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..", "..");
const file = path.join(root, "Data/creatures.json");
const lines = fs.readFileSync(file, "utf8").split("\n");
const want = new Map();
for (const arg of process.argv.slice(2)) {
	const [id, rest] = arg.split("=");
	const [folder, yaw = "0", scale = ""] = rest.split(":");
	want.set(id, { folder, yaw: Number(yaw), scale: scale ? Number(scale) : null });
}
const done = new Set();
for (let i = 0; i < lines.length; i++) {
	const m = lines[i].match(/^(\s*)(\{.*\})(,?)(\r?)$/);
	if (!m) continue;
	let o;
	try { o = JSON.parse(m[2]); } catch { continue; }
	const w = want.get(o.id);
	if (!w) continue;
	const base = w.folder.toLowerCase();
	const dir = `/Game/Creatures/${w.folder}/`;
	if (!fs.existsSync(path.join(root, "Content/Creatures", w.folder, `${base}.uasset`))) { console.log("skip (not imported):", o.id); done.add(o.id); continue; }
	const anim = (a) => `${dir}${base}Rig_${a}.${base}Rig_${a}`;
	const mixamo = fs.existsSync(path.join(root, "Content/Creatures", w.folder, `${base}Armature_MutantBreathingIdle.uasset`));
	const clip = (a) => `${dir}${base}Armature_Mutant${a}.${base}Armature_Mutant${a}`;
	const had = o.anims && Object.values(o.anims).every((p) => /Armature_Mutant\w+\./.test(p)) ? o.anims : null;
	delete o.procBody; delete o.shape; delete o.ownBody; delete o.meshScale; delete o.mesh; delete o.meshYaw; delete o.anims;
	// and what fitted the borrowed mesh: its material overrides, its widening, its pack rig's leg and pose bones
	delete o.materials; delete o.meshWiden; delete o.poseLift; delete o.legs; delete o.animUpper; delete o.overlay;
	if (o.look) {
		for (const k of ["tint", "flatten", "stretch", "length", "hideMesh", "hideBones"]) delete o.look[k];
		const left = Object.keys(o.look).filter((k) => k !== "kind" && !k.startsWith("_"));
		if (left.length) console.log(`  ${o.id}: look keeps ${left.join(", ")}`);
		if (!Object.keys(o.look).length) delete o.look;
	}
	o.mesh = `${dir}${base}.${base}`;
	o.meshYaw = w.yaw;
	if (w.scale) o.meshScale = w.scale;
	o.anims = { idle: anim("Idle"), walk: anim("Walk"), run: anim("Run"), attack: anim("Attack"), hit: anim("Hit"), death: anim("Death") };
	if (mixamo) o.anims = had
		? Object.fromEntries(Object.entries(had).map(([k, p]) => [k, clip(p.match(/Armature_Mutant(\w+)\./)[1])]))
		: { idle: clip("BreathingIdle"), walk: clip("Walking"), run: clip("Run"), attack: clip("Swiping"), attack2: clip("Punch"),
			attack3: clip("JumpAttack"), roar: clip("Roaring"), death: clip("Dying") };
	// A bird rigged with flight wings (rig_quadruped.py --wings) has Fly and Hover too: the game flies it on them.
	for (const [key, a] of [["fly", "Fly"], ["hover", "Hover"]]) {
		if (fs.existsSync(path.join(root, "Content/Creatures", w.folder, `${base}Rig_${a}.uasset`))) o.anims[key] = anim(a);
	}
	o.ownBody = true;
	lines[i] = m[1] + JSON.stringify(o) + m[3] + m[4];
	done.add(o.id);
	console.log("wired", o.id, "->", dir);
}
for (const id of want.keys()) if (!done.has(id)) console.log("no such creature:", id);
const text = lines.join("\n");
JSON.parse(text);
fs.writeFileSync(file, text);
