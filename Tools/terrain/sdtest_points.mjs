// Walks for Tools/sdtest.ps1 (the Storm peaks and the Desert in play, slices 6-7) from Data/lands/island.json, the
// round island's layout and Data/wildreach_storm_peaks.json: each a teleport to its start and its waypoints in game cm
// ("x y r": how near counts as there), with the floor (cm) the walk should end on where it ends underground.
//   node Tools/terrain/sdtest_points.mjs -> JSON on stdout.
import fs from "fs";
import path from "path";
import { fileURLToPath } from "url";
import * as RI from "./round_island.mjs";
const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
const read = (p) => JSON.parse(fs.readFileSync(path.join(root, p), "utf8"));
const L = read("Data/lands/island.json"), P = read("Data/wildreach_storm_peaks.json");
const cm = (p) => `${Math.round(p[0] * 100)} ${Math.round(p[1] * 100)}`;
const to = (p, r = 150) => `${cm(p)} ${r}`;
const dist = (a, b) => Math.hypot(a[0] - b[0], a[1] - b[1]);
/** The road's points from the one nearest a to the one nearest b, one every ~step m. */
const stretch = (road, a, b, step) => {
	const near = (p) => road.reduce((m, q, i) => (dist(q, p) < dist(road[m], p) ? i : m), 0);
	const i0 = near(a), i1 = near(b), out = [];
	let last = null;
	for (let i = i0; i0 <= i1 ? i <= i1 : i >= i1; i += i0 <= i1 ? 1 : -1) if (!last || dist(road[i], last) >= step || i === i1) { out.push(road[i]); last = road[i]; }
	return out;
};
const walks = [];
const storm = RI.byId.storm_peaks.road, desert = RI.byId.desert.road;
// The Storm road over the Bridge of Nine Spans (its planks: the walk crosses the bridge, 1 in 12 rotten, darker).
{
	const nine = P.bridges.find((b) => b.id === "nine_spans");
	const pts = stretch(storm, [nine.from[0] - 60, nine.from[1] - 40], [nine.to[0] + 60, nine.to[1] + 20], 25);
	walks.push({ name: "the Storm road over the Bridge of Nine Spans", start: cm(pts[0]), pts: pts.slice(1).map((p) => to(p)) });
}
// Through Stormgut and down the Crown's Foot to the crossroads.
{
	const pts = stretch(storm, [-2667, -2524], storm[storm.length - 1], 90);
	walks.push({ name: "the Storm road through Stormgut and down to the crossroads", start: cm(pts[0]), pts: pts.slice(1).map((p) => to(p, 300)) });
}
// The Desert road over the White Pan.
{
	const pts = stretch(desert, [-204, -3478], [-37, -2481], 90);
	walks.push({ name: "the Desert road over the White Pan", start: cm(pts[0]), pts: pts.slice(1).map((p) => to(p, 300)) });
}
// A cave each: the Storm's Halite Cave and the Desert's Ssarrok's Hollow, in at the mouth, down to the hall.
for (const [site, label] of [["halite_cave", "into the Halite Cave, down to its hall"], ["ssarroks_hollow", "into Ssarrok's Hollow, down to its hall"]]) {
	const c = (L.caves || []).find((q) => q.site === site);
	if (!c) continue;
	const shape = (role) => c.shapes.find((s) => s.role === role);
	const ent = shape("entrance"), slope = shape("slope") || shape("ramp"), hall = shape("hall");
	const pts = [...(ent ? ent.p.slice(1) : []), ...(slope && slope.p ? slope.p.slice(1) : []), hall.c];
	walks.push({ name: label, start: cm(c.mouth), pts: pts.map((p) => to(p)), floorCm: Math.round(hall.c[2] * 100) });
}
console.log(JSON.stringify({ walks }));
