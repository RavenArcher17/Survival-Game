// Walks for Tools/gwtest.ps1 (the Graveyard and the Corrupted wasteland in play, slices 8-9) from Data/lands/island.json,
// the round island's layout and Data/wildreach_graveyard.json: each a teleport to its start and its waypoints in game cm
// ("x y r": how near counts as there), with the floor (cm) the walk should end on where it ends underground.
//   node Tools/terrain/gwtest_points.mjs -> JSON on stdout.
import fs from "fs";
import path from "path";
import { fileURLToPath } from "url";
import * as RI from "./round_island.mjs";
const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
const read = (p) => JSON.parse(fs.readFileSync(path.join(root, p), "utf8"));
const L = read("Data/lands/island.json"), G = read("Data/wildreach_graveyard.json"), W = read("Data/wildreach_wasteland.json");
const cm = (p) => `${Math.round(p[0] * 100)} ${Math.round(p[1] * 100)}`;
const to = (p, r = 150) => `${cm(p)} ${r}`;
const dist = (a, b) => Math.hypot(a[0] - b[0], a[1] - b[1]);
const every = (road, step) => { const out = []; let last = null; for (const p of road) if (!last || dist(p, last) >= step) { out.push(p); last = p; } if (dist(out[out.length - 1], road[road.length - 1]) > 1) out.push(road[road.length - 1]); return out; };
const walks = [];
// The Graveyard road from its middle camp up the Funeral Road to the Chapel of Nhal, through Rootgrave's pass in the
// Spine's face and down the Downs to the crossroads.
{
	const pts = every(RI.byId.graveyard.road, 120);
	walks.push({ name: "the Graveyard road from its camp by the chapel and the pass to the crossroads", start: cm(pts[0]), pts: pts.slice(1).map((p) => to(p, 300)) });
}
// The Wasteland road from its middle camp to the crossroads.
{
	const pts = every(RI.byId.wasteland.road, 120);
	walks.push({ name: "the Wasteland road from its camp to the crossroads", start: cm(pts[0]), pts: pts.slice(1).map((p) => to(p, 300)) });
}
// Down each crypt's stair into its catacomb room. (Only M1 was walked once; the stairs' foot is where the game ends the flight,
// WRGraveTypes: 2 m short of the room's near wall, no steeper than 1.15 along to 1 down.)
for (const c of G.crypts) {
	const r = G.catacombs.rooms.find((q) => q.id === c.room), a = c.yaw * Math.PI / 180;
	const rel = (r.yaw - c.yaw) * Math.PI / 180, near = (r.x - c.x) * Math.cos(a) + (r.y - c.y) * Math.sin(a) - (r.round ? r.w / 2 : Math.abs(Math.cos(rel)) * r.w / 2 + Math.abs(Math.sin(rel)) * r.l / 2);
	const run = Math.max(c.drop * 1.15, Math.min(c.run, near - 2));
	const foot = [c.x + Math.cos(a) * run, c.y + Math.sin(a) * run];
	walks.push({ name: `down the crypt ${c.id} into its room ${r.id}`, start: cm([c.x - Math.cos(a) * 6, c.y - Math.sin(a) * 6]), pts: [to([c.x, c.y], 200), to(foot, 250), to([r.x, r.y], 250)], floorCm: Math.round(r.z * 100) });
	// (and out of the room by each of its galleries, some 20 m on, and back: M3's stair and K3's galleries once walled each other shut)
	for (const L of G.catacombs.links.filter((l) => l.a === r.id || l.b === r.id)) {
		const P = L.a === r.id ? L.pts : [...L.pts].reverse(), out = P.slice(1, 5);
		if (out.length < 4) continue;
		walks.push({ name: `out of ${r.id} by its gallery ${L.a}-${L.b} and back (crypt ${c.id})`, start: `${cm([r.x, r.y])} ${Math.round(r.z * 100 + 120)}`, pts: [...out, ...out.slice(0, -1).reverse()].map((p) => to(p, 160)).concat(to([r.x, r.y], 250)), floorCm: Math.round(r.z * 100) });
	}
}
// Into the Wasteland's Listening Wells, down to its hall.
{
	const c = (L.caves || []).find((q) => q.site === "K1");
	if (c) {
		const shape = (role) => c.shapes.find((s) => s.role === role);
		const ent = shape("entrance"), slope = shape("slope") || shape("ramp"), hall = shape("hall");
		const pts = [...(ent ? ent.p.slice(1) : []), ...(slope && slope.p ? slope.p.slice(1) : []), hall.c];
		walks.push({ name: "into the Listening Wells, down to its hall", start: cm(c.mouth), pts: pts.map((p) => to(p)), floorCm: Math.round(hall.c[2] * 100) });
	}
}
// The frame rate looking up at the Spine's face from the Chapel, and over the Rift Fields from the Great Rift's lip.
const chapel = G.sites.find((s) => s.id === "L1"), rc = W.riftCentre, lipAt = [rc[0] + 230, rc[1]];
// (GW_ONLY=crypt: just the walks whose name holds the word, for a quick look at one thing)
const only = process.env.GW_ONLY;
console.log(JSON.stringify({ walks: only ? walks.filter((w) => w.name.includes(only)) : walks, frames: [{ at: cm([chapel.x, chapel.y]), look: "0 5" }, { at: cm(lipAt), look: "180 -5" }] }));
