// Walks for Tools/wildtest.ps1 (the Ancient forest and the Swamp in play, slices 4-5) from Data/lands/island.json and
// Data/wildreach_swamp.json: each a teleport to its start and its waypoints in game cm ("x y", and how near counts as
// there, cm: "x y r"), with the floor (cm) the walk should end on where it ends underground. node Tools/terrain/wildtest_points.mjs -> JSON on stdout.
import fs from "fs";
import path from "path";
import { fileURLToPath } from "url";
const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
const read = (p) => JSON.parse(fs.readFileSync(path.join(root, p), "utf8"));
const L = read("Data/lands/island.json"), S = read("Data/wildreach_swamp.json");
const cave = (id) => L.caves.find((c) => c.id === id);
const shape = (c, role) => c.shapes.find((s) => s.role === role);
const cm = (p) => `${Math.round(p[0] * 100)} ${Math.round(p[1] * 100)}`;
const to = (p, r = 150) => `${cm(p)} ${r}`;
// A start dropped from just over a point (wildtest.ps1: "tp x y z"): a Sky island floats 750 m over the Hollow Root's
// door, and a teleport dropped from the sky stood the walker on it (12-07).
const cmz = (p, up = 4) => `${cm(p)} ${Math.round((p[2] + up) * 100)}`;
// every k-th point of a line, and its last
const every = (pts, k) => pts.filter((_, i) => i % k === 0 || i === pts.length - 1);
const walks = [];
// The Sinkroot: from the ledge's top down its spiral to the floor, across to the deep chamber, through the squeeze and up
// into the Hollow Root's Iron Seam (one network): it ends underground, on the Iron Seam's floor.
{
	const c = cave("forest_sinkroot"), ledge = shape(c, "ledge"), way = shape(c, "way"), sq = shape(c, "squeeze");
	const pts = [...every(ledge.p, 3), ...way.p.slice(1), ...sq.p.slice(1)];
	walks.push({ name: "the Sinkroot's ledge, the squeeze and into the Iron Seam", start: cm(ledge.p[0]), pts: pts.map((p) => to(p)), floorCm: Math.round(sq.p[sq.p.length - 1][2] * 100) });
}
// The Hollow Root: from the Eldest's door down its way to the Root Hall.
{
	const c = cave("hollow"), way = shape(c, "way"), hall = shape(c, "root_hall");
	const n = way.p.findIndex((p) => Math.hypot(p[0] - hall.c[0], p[1] - hall.c[1]) < 3);
	const pts = way.p.slice(1, (n > 0 ? n : 8) + 1);
	// (into the hall, past its doorway, is there: a pillar of roots stands across the way to its middle)
	walks.push({ name: "the Hollow Root's door down to the Root Hall", start: cmz(c.mouth), pts: pts.map((p, i) => to(p, i === pts.length - 1 ? Math.round(Math.min(hall.r[0], hall.r[1]) * 85) : 150)), floorCm: Math.round(hall.c[2] * 100) });
}
// The Alder Grotto: in at its mouth by the Great Falls, down to its hall.
{
	const c = cave("f3"), ent = shape(c, "entrance"), slope = shape(c, "slope"), hall = shape(c, "hall");
	const pts = [...ent.p.slice(1), ...slope.p.slice(1), hall.c];
	walks.push({ name: "into the Alder Grotto, down to its hall", start: cm(c.mouth), pts: pts.map((p) => to(p)), floorCm: Math.round(hall.c[2] * 100) });
}
// The swamp: along the start of its coast causeway, and the bone causeway.
for (const id of ["coast_causeway", "bone_causeway"]) {
	const r = S.routes.find((q) => q.id === id);
	if (!r) continue;
	const pts = every(r.pts.slice(0, 24), 4);
	walks.push({ name: `the swamp's ${id.replace("_", " ")}`, start: cm(r.pts[0]), pts: pts.slice(1).map((p) => to(p)) });
}
console.log(JSON.stringify({ walks }));
