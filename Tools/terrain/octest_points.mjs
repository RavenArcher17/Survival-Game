// Walks for Tools/octest.ps1 (the Ocean shore in play, slice 10) from the round island's layout and
// Data/wildreach_ocean.json: each a teleport to its start and its waypoints in game cm ("x y r": how near counts as there),
// with the floor (cm) a walk should end on where it ends under the ground; dives (a drop into the sea and the depth to
// reach); frame-time spots.
//   node Tools/terrain/octest_points.mjs -> JSON on stdout.
import fs from "fs";
import path from "path";
import { fileURLToPath } from "url";
import * as RI from "./round_island.mjs";
const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
const read = (p) => JSON.parse(fs.readFileSync(path.join(root, p), "utf8"));
const O = read("Data/wildreach_ocean.json");
const cm = (p) => `${Math.round(p[0] * 100)} ${Math.round(p[1] * 100)}`;
const to = (p, r = 150) => `${cm(p)} ${r}`;
const dist = (a, b) => Math.hypot(a[0] - b[0], a[1] - b[1]);
const every = (road, step) => { const out = []; let last = null; for (const p of road) if (!last || dist(p, last) >= step) { out.push(p); last = p; } if (dist(out[out.length - 1], road[road.length - 1]) > 1) out.push(road[road.length - 1]); return out; };
const walks = [];
// The Ocean's road from its middle camp up the Gate Inlet and Saltgate's valley, through the gap in the Spine and down the
// Saltgate Vale to the crossroads.
{
	const pts = every(RI.byId.ocean.road, 120);
	walks.push({ name: "the Ocean road from its camp through Saltgate to the crossroads", start: cm(pts[0]), pts: pts.slice(1).map((p) => to(p, 300)) });
}
// Into the Saltkin Mine: from its porch on the Spine's face through the adit into its first room.
{
	const c = O.caves.find((q) => q.id === "saltkin_mine");
	if (c) {
		const mouth = [c.x + c.mouth.dx, c.y + c.mouth.dy], first = [c.x + c.rooms[0][0], c.y + c.rooms[0][1]];
		const ux = (mouth[0] - first[0]) / (dist(mouth, first) || 1), uy = (mouth[1] - first[1]) / (dist(mouth, first) || 1);
		walks.push({ name: "into the Saltkin Mine's first room", start: cm([mouth[0] + ux * 14, mouth[1] + uy * 14]), pts: [to(mouth, 200), to(first, 300)], floorCm: Math.round(c.floor * 100) });
	}
}
// Up the Pound's outer stair onto its wall walk (WROceanScenery Pound, look round 2: a flying stair straight out from the
// wall on the first stair's bearing, from the terrace over the ditch: its foot 19 m out of the wall's line, its top 4 m,
// the walk 2.5 m; the walk ends about 8 m up on the walkway).
{
	const T = O.arenas.thalassor, a = (T.stairs && T.stairs.length ? T.stairs[0] : 0) * Math.PI / 180, R = T.wall, rad = [Math.cos(a), Math.sin(a)], tan = [-Math.sin(a), Math.cos(a)];
	const P = (r, t) => [T.at[0] + rad[0] * r + tan[0] * t, T.at[1] + rad[1] * r + tan[1] * t];
	walks.push({ name: "up the Pound's outer stair to its wall walk", start: cm(P(R + 23, 0)), pts: [to(P(R + 19, 0), 120), to(P(R + 4, 0), 100), to(P(R + 2.5, 0), 80)], floorCm: Math.round(((T.wallTop ?? 30.9) - 0.3) * 100) });
}
// Dives: dropped into the sea at the Drowned Hall's Bell Chamber, the Whale Fall and the Kelp Cathedral, each must swim to
// within 6 m of its floor (WRDive logs the depth).
const site = (id) => O.sites.find((s) => s.id === id);
const dives = [];
for (const [name, s] of [["the Kelp Cathedral", site("kelp_cathedral")], ["the Whale Fall", site("whale_fall")]]) if (s) dives.push({ name, at: cm([s.x, s.y]), dropCm: Math.round((s.z + 4) * 100), floorCm: Math.round(s.z * 100) });
// The frame rate at the middle camp looking up at the Spine, and over the reef from the Bell Tower.
const camp = O.sites.find((s) => s.id === "camp_inlet") || O.sites.find((s) => s.camp), bell = O.landmarks.find((l) => l.id === "bell_tower");
console.log(JSON.stringify({ walks, dives, frames: [{ at: cm([camp.x, camp.y]), look: "-120 5" }, { at: cm([bell.x - 15, bell.y]), look: "0 -5" }] }));
