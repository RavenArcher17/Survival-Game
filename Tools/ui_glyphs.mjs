// Vector glyphs for the journal's Paths, Skills and Map tabs (Data/UI/Glyphs/*.png), drawn from the mockups' SVG paths.
// Headless Edge rasterises them (canvas Path2D takes SVG path data as is) and hands back PNGs through the DOM.
//   node Tools/ui_glyphs.mjs
// Kinds:
//   duo   two white layers the UI tints per state: <id>_a.png (accent: t strokes, b and c fills) and <id>_p.png
//         (primary: s strokes, a fill, with c cut out so the accent shows through), as the mockups colour them.
//   mask  one white layer (+ fills / strokes, cut = punched out), tinted in the UI.
//   color one full-colour picture.
import fs from "fs";
import path from "path";
import os from "os";
import { execFileSync } from "child_process";

const root = path.resolve(path.dirname(new URL(import.meta.url).pathname.replace(/^\/([A-Za-z]:)/, "$1")), "..");
const out = path.join(root, "Data", "UI", "Glyphs");
fs.mkdirSync(out, { recursive: true });

// ---------- shape helpers (24-unit boxes, as in the mockups)
const fl = (x, y, k) => {
	const v = (m) => Math.round(m * k * 100) / 100;
	return "M" + x + " " + y + "c" + v(3) + " " + v(4) + " " + v(6) + " " + v(6) + " " + v(6) + " " + v(11) +
		"a" + v(6) + " " + v(6) + " 0 0 1 " + v(-12) + " 0c0 " + v(-3) + " " + v(2) + " " + v(-5) + " " + v(3) + " " + v(-6) +
		" 0 " + v(2) + " " + v(1) + " " + v(4) + " " + v(3) + " " + v(4) + " " + v(-1) + " " + v(-4) + " 0 " + v(-7) + " 0 " + v(-9) + "z";
};
const el = (cx, cy, rx, ry) => "M" + (cx - rx) + " " + cy + "a" + rx + " " + ry + " 0 1 0 " + (2 * rx) + " 0a" + rx + " " + ry + " 0 1 0 " + (-2 * rx) + " 0z";
const circ = (cx, cy, r) => el(cx, cy, r, r);
// A six-armed snowflake (strokes) of radius r with small chevrons on each arm.
const flake = (cx, cy, r) => {
	let d = "";
	for (let i = 0; i < 3; i++) {
		const a = (i * 60) * Math.PI / 180, dx = Math.sin(a) * r, dy = -Math.cos(a) * r;
		d += `M${(cx - dx).toFixed(2)} ${(cy - dy).toFixed(2)}L${(cx + dx).toFixed(2)} ${(cy + dy).toFixed(2)}`;
	}
	for (let i = 0; i < 6; i++) {
		const a = (i * 60) * Math.PI / 180, k = r * 0.62, w = r * 0.28;
		const px = cx + Math.sin(a) * k, py = cy - Math.cos(a) * k;
		const ox = Math.sin(a) * r * 0.82, oy = -Math.cos(a) * r * 0.82;
		const nx = Math.cos(a) * w, ny = Math.sin(a) * w;
		d += `M${(px - nx).toFixed(2)} ${(py - ny).toFixed(2)}L${(cx + ox).toFixed(2)} ${(cy + oy).toFixed(2)}L${(px + nx).toFixed(2)} ${(py + ny).toFixed(2)}`;
	}
	return d;
};
const shard = (cx, top, h, w) => `M${cx} ${top}l${w / 2} ${h * 0.32}l${-w / 2} ${h * 0.68}l${-w / 2} ${-h * 0.68}z`;

// ---------- path nodes (fire from the Paths mockup; frost drawn to match)
const fire = {
	fire_bolt: { a: "M4 20c4-1 8-5 10-9l-3-1 6-7-1 6 3 1c-3 6-8 10-15 10z", b: "M4.6 13.2a1.4 1.4 0 1 1 0 2.8 1.4 1.4 0 0 1 0-2.8zM8.4 9.4a1 1 0 1 1 0 2 1 1 0 0 1 0-2z" },
	heat_capacity: { t: "M9.5 3h5M10.5 3v5.6a6.5 6.5 0 1 0 3 0V3", a: fl(12, 10.6, 0.46) },
	ignite_chance: { a: "M12 2l2.2 7.8L22 12l-7.8 2.2L12 22l-2.2-7.8L2 12l7.8-2.2z", c: "M12 9.6a2.4 2.4 0 1 1 0 4.8 2.4 2.4 0 0 1 0-4.8z" },
	flame_slash: { b: "M5 19L17 7l2-4-4 2L3 17z", a: "M13.5 13.5c3 .3 5.8 2.8 6.5 7-2.3-1.5-4.3-2.2-6.8-2.2 1-1.4 1.1-3.2.3-4.8z" },
	spreading_flames: { a: fl(12, 3, 0.78), b: fl(5, 11, 0.42) + fl(19, 11, 0.42), t: "M3.5 21h17" },
	searing_heat: { a: fl(12, 5.5, 0.8), t: "M4.5 4c1.3 1.3-1.3 2.7 0 4s-1.3 2.7 0 4M19.5 4c1.3 1.3-1.3 2.7 0 4s-1.3 2.7 0 4" },
	fire_wall: { a: "M3.5 15C3 12.4 4.6 10.8 5.8 9.4c.3 1.6 1 2.4 2 2.7-.2-2.8 1-5.2 3-6.8-.2 2.5.8 4.2 2 5.2.2-1.6 1-2.6 2.2-3.3-.2 2 .6 3.5 1.8 4.3.2-1 .8-1.8 1.6-2.2 1 1.6 1.9 3.5 1.6 5.7z", b: "M3 16h8.5v2.3H3zM12.5 16H21v2.3h-8.5zM3 19.2h4.2v2.3H3zM8.2 19.2h7.6v2.3H8.2zM16.8 19.2H21v2.3h-4.2z" },
	long_burn: { t: "M7 3h10M7 21h10M8 3c0 4.6 3.4 6 3.4 9S8 16.4 8 21M16 3c0 4.6-3.4 6-3.4 9s3.4 4.4 3.4 9", a: fl(12, 14.2, 0.36) },
	fuel_the_fire: { b: "M3.2 18.6l16.6-3.9.9 2.6-16.6 3.9zM20.8 18.6L4.2 14.7l-.9 2.6 16.6 3.9z", a: fl(12, 2.5, 0.72) },
	wildfire: { a: "M12 1.5l1.9 4.6 3.6-2.9-.4 4.6 4.6-.5-2.8 3.7 3.6 2.6-4.4 1.2 1.6 4.4-4.3-1.8L12 22.5l-1.4-5.1-4.3 1.8 1.6-4.4-4.4-1.2 3.6-2.6-2.8-3.7 4.6.5-.4-4.6 3.6 2.9z", c: fl(12, 8, 0.45) },
	explosive_bolt: { a: "M12 2l2 5.5 5-3-2.4 5.3L22 12l-5.4 2.2 2.4 5.3-5-3L12 22l-2-5.5-5 3 2.4-5.3L2 12l5.4-2.2L5 4.5l5 3z", c: "M12 9a3 3 0 1 1 0 6 3 3 0 0 1 0-6z" },
	shockwave: { t: "M4.5 19.5A10.6 10.6 0 0 1 4.5 4.5M19.5 4.5A10.6 10.6 0 0 1 19.5 19.5", s: "M6.5 17.5A7.8 7.8 0 0 1 6.5 6.5M17.5 6.5A7.8 7.8 0 0 1 17.5 17.5", a: "M12 9.6a2.4 2.4 0 1 1 0 4.8 2.4 2.4 0 0 1 0-4.8z" },
	lava_pool: { a: "M2.5 17.5a9.5 3.5 0 1 0 19 0 9.5 3.5 0 1 0-19 0z", b: "M8 10.5a1.7 1.7 0 1 1 0 3.4 1.7 1.7 0 0 1 0-3.4zM14.5 7.5a2.3 2.3 0 1 1 0 4.6 2.3 2.3 0 0 1 0-4.6zM11.2 3a1.2 1.2 0 1 1 0 2.4 1.2 1.2 0 0 1 0-2.4z" },
	crushing_blast: { t: "M2.5 20.5h19M8 18.2l-2.6-2M16 18.2l2.6-2", a: "M7.5 2.5h9V9H20l-8 8-8-8h3.5z" },
	overheat: { t: "M3.5 18a8.5 8.5 0 0 1 17 0M4.7 13.8l1.3.75M12 9.5V11M19.3 13.8l-1.3.75", s: "M12 18l5.5-5.5", a: "M12 16a2 2 0 1 1 0 4 2 2 0 0 1 0-4z", c: "M19.5 1l.9 2.5 2.6.9-2.6.9-.9 2.6-.9-2.6-2.6-.9 2.6-.9z" },
	meteor: { s: "M13 11.8L20.5 4.3M14.8 15.2L21 9M9.8 10.4L15.8 4.4", a: "M9 10.5a5.5 5.5 0 1 1 0 11 5.5 5.5 0 0 1 0-11z", c: "M7.3 14.2a1.3 1.3 0 1 1 0 2.6 1.3 1.3 0 0 1 0-2.6zM10.8 17.6a.9.9 0 1 1 0 1.8.9.9 0 0 1 0-1.8z" },
	heated_blade: { s: "M6 5c1.2 1.2-1.2 2.5 0 3.7s-1.2 2.5 0 3.7M18 5c1.2 1.2-1.2 2.5 0 3.7s-1.2 2.5 0 3.7", b: "M12 2l2 3v10.5h-4V5zM7 15.5h10v2H7zM11 17.5h2V22h-2z", a: "M12 6.5l.9 1.4v7.6h-1.8V7.9z" },
	molten_edge: { b: "M5 19L17 7l2-4-4 2L3 17z", a: "M13.2 12.6c.9 1.2 1.4 2 1.4 3a1.4 1.4 0 0 1-2.8 0c0-1 .5-1.8 1.4-3zM17.4 9.6c.7.9 1 1.5 1 2.2a1 1 0 0 1-2 0c0-.7.3-1.3 1-2.2zM9 16.6c.7.9 1 1.5 1 2.2a1 1 0 0 1-2 0c0-.7.3-1.3 1-2.2z" },
	bellows: { t: "M2.5 8.5H11a2.5 2.5 0 1 0-2.5-2.5M2.5 12.5h10M2.5 16.5H10a2.5 2.5 0 1 1-2.5 2.5", a: fl(18, 5, 0.55) },
	tempered: { a: "M2.5 6.5h13c1.2 2.4 3.4 3.5 6 3.5v1.5H16c-1 0-1.5.7-1.5 1.5v2.5H9V13c0-1-.7-1.5-1.5-1.5C4.7 11.5 2.8 9.5 2.5 6.5zM6.5 15.5h11l1.5 5.5H5z", c: "M19.5 1.5l.8 2 2 .8-2 .8-.8 2-.8-2-2-.8 2-.8z" },
	searing_parry: { b: "M12 2.5l8 3V11c0 5.5-3.5 9-8 10.5-4.5-1.5-8-5-8-10.5V5.5z", a: fl(12, 7, 0.55) },
	molten_cleave: { t: "M4 21L14.5 8", b: "M10.5 6.5L14 3c2.5 1 5.5 1 8-.5-.5 3.5-2 6.5-4.5 8.5z", a: "M11 20.2a5.5 1.8 0 1 0 11 0 5.5 1.8 0 1 0-11 0zM17.5 11.5c.8 1.1 1.3 1.9 1.3 2.8a1.3 1.3 0 0 1-2.6 0c0-.9.5-1.7 1.3-2.8z" },
};
const frost = {
	frost_shard: { a: shard(13, 2, 20, 8), b: shard(6, 9, 10, 4.4), t: "M13 2v20" },
	chill_capacity: { t: "M9.5 3h5M10.5 3v5.6a6.5 6.5 0 1 0 3 0V3", a: shard(12, 11, 9, 5.2) },
	frostbite: { s: flake(12, 12, 8.5), t: "M3 4c1.3 1.3-1.3 2.7 0 4s-1.3 2.7 0 4M21 4c1.3 1.3-1.3 2.7 0 4s-1.3 2.7 0 4" },
	ice_slash: { b: "M5 19L17 7l2-4-4 2L3 17z", a: shard(17, 11, 11, 5.5) },
	deep_freeze: { t: "M12 2.5a9.5 9.5 0 1 1 0 19 9.5 9.5 0 0 1 0-19z", s: flake(12, 12, 6) },
	brittle: { a: shard(12, 2, 20, 11), c: "M12.6 5.5l-2 5 2.4 2.6-2 4.4.5.2 2.4-4.6-2.3-2.6 1.6-4.8z" },
	ice_lance: { t: "M3.5 20.5L14 10", a: "M12.5 8.5L21.5 2.5l-6 9z", b: "M10 9l5 5-1.4 1.4-5-5z" },
	hard_break: { t: "M2.5 20.5h19M8 18.2l-2.6-2M16 18.2l2.6-2", a: shard(12, 1.5, 15, 9) },
	cold_return: { s: "M18.5 8.5A7.5 7.5 0 1 0 19.5 13", b: "M15 3.5l5.5.5-.5 5.5z", a: shard(12, 8, 9, 5) },
	chain_shatter: { a: "M12 1.5l1.9 4.6 3.6-2.9-.4 4.6 4.6-.5-2.8 3.7 3.6 2.6-4.4 1.2 1.6 4.4-4.3-1.8L12 22.5l-1.4-5.1-4.3 1.8 1.6-4.4-4.4-1.2 3.6-2.6-2.8-3.7 4.6.5-.4-4.6 3.6 2.9z", c: shard(12, 7.5, 9, 5) },
	frost_nova: { a: "M12 2l2 5.5 5-3-2.4 5.3L22 12l-5.4 2.2 2.4 5.3-5-3L12 22l-2-5.5-5 3 2.4-5.3L2 12l5.4-2.2L5 4.5l5 3z", c: shard(12, 8.5, 7, 4.4) },
	biting_cold: { t: "M2.5 8.5H11a2.5 2.5 0 1 0-2.5-2.5M2.5 12.5h10M2.5 16.5H10a2.5 2.5 0 1 1-2.5 2.5", s: flake(17.5, 12, 4.5) },
	wide_storm: { t: "M4.5 19.5A10.6 10.6 0 0 1 4.5 4.5M19.5 4.5A10.6 10.6 0 0 1 19.5 19.5", s: "M6.5 17.5A7.8 7.8 0 0 1 6.5 6.5M17.5 6.5A7.8 7.8 0 0 1 17.5 17.5", a: shard(12, 8, 8, 4.6) },
	ice_wall: { a: "M3.5 15l2.2-7 2.2 7zM9.7 15L12 3.5l2.3 11.5zM16.1 15l2.2-7 2.2 7z", b: "M3 16h8.5v2.3H3zM12.5 16H21v2.3h-8.5zM3 19.2h4.2v2.3H3zM8.2 19.2h7.6v2.3H8.2zM16.8 19.2H21v2.3h-4.2z" },
	whiteout: { s: "M2.5 12c2.5-4 5.8-6 9.5-6s7 2 9.5 6c-2.5 4-5.8 6-9.5 6s-7-2-9.5-6z", a: "M12 9.5a2.5 2.5 0 1 1 0 5 2.5 2.5 0 0 1 0-5z", b: circ(4, 4, 1.3) + circ(19.5, 3.5, 1) + circ(20, 20, 1.3) + circ(4.5, 20.5, 1) },
	blizzard: { t: "M2.5 7h9.5a2.5 2.5 0 1 0-2.5-2.5M2.5 11h6M2.5 15h9.5a2.5 2.5 0 1 1-2.5 2.5", s: flake(17.5, 13, 4.5) + flake(19.5, 4, 2.2) },
	keen_edge: { b: "M12 2l2 3v10.5h-4V5zM7 15.5h10v2H7zM11 17.5h2V22h-2z", a: "M12 6.5l.9 1.4v7.6h-1.8V7.9z", c: "M19.5 1.5l.8 2 2 .8-2 .8-.8 2-.8-2-2-.8 2-.8zM4.5 6l.6 1.5 1.5.6-1.5.6-.6 1.5-.6-1.5-1.5-.6 1.5-.6z" },
	flurry: { s: "M4 13.5L13.5 4M5.5 18.5L18.5 5.5M10.5 20L20 10.5", b: shard(19, 14, 8, 4) },
	light_step: { a: "M20 3.5c-6 .5-11 4.5-12.5 10.5L6 20l1 .5 2.6-4.3c5.4-1 9.4-6.2 10.4-12.7z", t: "M3 21h10" },
	chilling_touch: { a: "M8 21v-6.5L5.5 11c-.8-1.1.8-2.4 1.7-1.4L9 11.5V4.5a1.2 1.2 0 0 1 2.4 0V10h.6V3.2a1.2 1.2 0 0 1 2.4 0V10h.6V4.5a1.2 1.2 0 0 1 2.4 0V11h.4V7a1.2 1.2 0 0 1 2.4 0v7.5c0 3.5-2 6.5-5 6.5z", c: shard(14.2, 12, 6, 3.6) },
	cold_riposte: { b: "M12 2.5l8 3V11c0 5.5-3.5 9-8 10.5-4.5-1.5-8-5-8-10.5V5.5z", a: shard(12, 6, 11, 6.4) },
	frozen_moment: { t: "M7 3h10M7 21h10M8 3c0 4.6 3.4 6 3.4 9S8 16.4 8 21M16 3c0 4.6-3.4 6-3.4 9s3.4 4.4 3.4 9", a: shard(12, 13.5, 6.5, 4) },
};
// ---------- life skills (Skills mockup)
const skills = {
	skill_mining: { t: "M16 8L3.5 20.5", a: "M8 3Q20.5 2.5 21 16Q16 8 8 3z" },
	skill_woodcutting: { t: "M4 21L15.2 3.8", a: "M14.4 4.9L21.6 6.5Q21.5 11.5 16.8 14.1L12.3 8.2z" },
	skill_fishing: { s: "M14.5 2v10.5a4.75 4.75 0 0 1-9.5 0V11M5 11l2.4 2.4", t: "M3 21.5c1.5 0 2-1 3.5-1s2 1 3.5 1 2-1 3.5-1 2 1 3.5 1 2-1 3.5-1" },
	skill_tracking: { a: el(8, 19.5, 1.9, 2.7) + el(13, 15, 1.9, 2.7) + el(9.5, 9.8, 1.9, 2.7) + el(14.5, 5, 1.9, 2.7) },
	skill_smithing: { a: "M2.5 6.5h13c1.2 2.4 3.4 3.5 6 3.5v1.5H16c-1 0-1.5.7-1.5 1.5v2.5H9V13c0-1-.7-1.5-1.5-1.5C4.7 11.5 2.8 9.5 2.5 6.5zM6.5 15.5h11l1.5 5.5H5z", c: "M19.5 1.5l.8 2 2 .8-2 .8-.8 2-.8-2-2-.8 2-.8z" },
	skill_armorcraft: { a: "M7 3l2.5 1.5h5L17 3l4 3-2 4.5V20c-2 1-4.5 1.5-7 1.5S7 21 5 20V10.5L3 6z", c: "M11.2 8h1.6v10.5h-1.6z" },
	skill_alchemy: { t: "M9.5 2.5h5M10.5 2.5v6.2L4.6 19.5c-.8 1.6.3 3.3 2.1 3.3h10.6c1.8 0 2.9-1.7 2.1-3.3l-5.9-10.8V2.5", a: "M7.2 15h9.6l2.6 4.6c.7 1.4-.3 3-1.9 3H6.5c-1.6 0-2.6-1.6-1.9-3z", c: "M11 11.5a1 1 0 1 1 0 2 1 1 0 0 1 0-2zM13.4 9.2a.8.8 0 1 1 0 1.6.8.8 0 0 1 0-1.6z" },
	skill_cooking: { t: "M9.5 4c-.8-.8.8-1.6 0-2.4M14.5 4c-.8-.8.8-1.6 0-2.4", a: "M3 6h18v1.8H3zM4.5 7.8h15V9c0 3.8-3.2 6.8-7.5 6.8S4.5 12.8 4.5 9z", c: "M8 18c.8 1 1.5 1.6 1.5 2.4a1.5 1.5 0 0 1-3 0c0-.8.7-1.4 1.5-2.4zM12 17.3c1 1.2 1.8 1.9 1.8 2.9a1.8 1.8 0 0 1-3.6 0c0-1 .8-1.7 1.8-2.9zM16 18c.8 1 1.5 1.6 1.5 2.4a1.5 1.5 0 0 1-3 0c0-.8.7-1.4 1.5-2.4z" },
	skill_farming: { t: "M12 21.5V11", a: "M12 13C12 8.2 8.6 5.5 3.5 5.5c0 4.5 3.5 7.5 8.5 7.5zM12 11c0-4.5 3.5-7.5 8.5-7.5 0 4.5-3.5 7.5-8.5 7.5z", b: "M5 21.5c1.5-2 4-3 7-3s5.5 1 7 3z" },
	skill_husbandry: { a: "M12 3c3 0 5.5 4.5 5.5 8.5S15 17 12 17s-5.5-1.5-5.5-5.5S9 3 12 3z", c: "M3 15.5c2 3.5 5.5 5 9 5s7-1.5 9-5c-3 1.2-6 1.8-9 1.8s-6-.6-9-1.8z" },
	skill_building: { a: "M3 11L12 3.5 21 11v1.5h-2V21H5v-8.5H3z", c: "M10 15h4v6h-4z" },
	skill_engineering: { a: "M10.5 2h3l.5 2.6 1.8.8 2.2-1.5 2.1 2.1-1.5 2.2.8 1.8L22 10.5v3l-2.6.5-.8 1.8 1.5 2.2-2.1 2.1-2.2-1.5-1.8.8-.5 2.6h-3l-.5-2.6-1.8-.8-2.2 1.5-2.1-2.1 1.5-2.2-.8-1.8L2 13.5v-3l2.6-.5.8-1.8-1.5-2.2 2.1-2.1 2.2 1.5 1.8-.8zM12 8.5a3.5 3.5 0 1 1 0 7 3.5 3.5 0 0 1 0-7z" },
	skill_taming: { a: "M12 12.5c3 0 5.5 2.6 5.5 5.2 0 2-1.8 2.9-3.2 2.5-1-.3-1.6-.6-2.3-.6s-1.3.3-2.3.6c-1.4.4-3.2-.5-3.2-2.5 0-2.6 2.5-5.2 5.5-5.2z" + el(6, 10.5, 1.9, 2.5) + el(9.8, 6.3, 1.9, 2.5) + el(14.2, 6.3, 1.9, 2.5) + el(18, 10.5, 1.9, 2.5) },
	skill_swimming: { s: "M2.5 9c2 0 2.5-1.5 4.75-1.5S9.75 9 12 9s2.5-1.5 4.75-1.5S19.25 9 21.5 9M2.5 14c2 0 2.5-1.5 4.75-1.5S9.75 14 12 14s2.5-1.5 4.75-1.5S19.25 14 21.5 14M2.5 19c2 0 2.5-1.5 4.75-1.5S9.75 19 12 19s2.5-1.5 4.75-1.5S19.25 19 21.5 19" },
	skill_sneaking: { s: "M2.5 12c2.5-4 5.8-6 9.5-6s7 2 9.5 6c-2.5 4-5.8 6-9.5 6s-7-2-9.5-6z", a: "M12 9.5a2.5 2.5 0 1 1 0 5 2.5 2.5 0 0 1 0-5z", c: "M3.6 19.2L19.2 3.6l1.2 1.2L4.8 20.4z" },
};

// Lightning (cooks/biome-lightning.md 2.18.3), drawn to match: a bolt is the path's mark.
const boltPts = [[13, 1], [5, 13], [11, 13], [9, 23], [19, 10], [13, 10], [15, 1]];
const bolt = (cx, cy, k) => "M" + boltPts.map(([x, y]) => `${(cx + (x - 12) * k).toFixed(2)} ${(cy + (y - 12) * k).toFixed(2)}`).join("L") + "z";
const sword = "M5 19L17 7l2-4-4 2L3 17z";
const lightning = {
	spark: { a: bolt(12, 12, 0.9), b: circ(4.5, 6, 1.3) + circ(19.5, 18, 1.3) + circ(20, 5, 0.9) },
	charge_capacity: { t: "M9.5 3h5M10.5 3v5.6a6.5 6.5 0 1 0 3 0V3", a: bolt(12, 15.2, 0.38) },
	shock_chance: { a: "M12 2l2.2 7.8L22 12l-7.8 2.2L12 22l-2.2-7.8L2 12l7.8-2.2z", c: bolt(12, 12, 0.3) },
	static_strike: { b: sword, a: bolt(18, 15.5, 0.4) },
	chain_lightning: { s: "M4 5l5.5 5L7 14l7.5 2.5L13 20", a: circ(4, 5, 2.2) + circ(9.5, 10, 1.8) + circ(14.5, 16.5, 1.8), c: circ(20, 20, 1.6) },
	arc: { t: "M3 19A9.5 9.5 0 0 1 21 19", s: "M6.5 19a5.5 5.5 0 0 1 11 0", a: bolt(12, 9, 0.38) },
	conductive: { a: "M12 2.5c3.8 4.8 6.5 8.4 6.5 12a6.5 6.5 0 0 1-13 0c0-3.6 2.7-7.2 6.5-12z", c: bolt(12, 14.5, 0.38) },
	thunderclap: { t: "M4.5 19.5A10.6 10.6 0 0 1 4.5 4.5M19.5 4.5A10.6 10.6 0 0 1 19.5 19.5", s: "M7 17A7 7 0 0 1 7 7M17 7A7 7 0 0 1 17 17", a: bolt(12, 12, 0.42) },
	overcharge: { t: "M3.5 18a8.5 8.5 0 0 1 17 0M4.7 13.8l1.3.75M12 9.5V11M19.3 13.8l-1.3.75", s: "M12 18l6-5", a: "M12 16a2 2 0 1 1 0 4 2 2 0 0 1 0-4z", c: bolt(19.5, 4.5, 0.28) },
	tempest: { a: "M6 13a4 4 0 0 1 .5-8 5.5 5.5 0 0 1 10.5 1.5 3.3 3.3 0 0 1 1 6.5z", b: bolt(9, 18, 0.32) + bolt(15.5, 18.5, 0.3) },
	bolt_dash: { s: "M2 8h5M1.5 12h6M2 16h5", a: bolt(15, 12, 0.85) },
	swift: { s: "M4 6l6 6-6 6M11 6l6 6-6 6", b: circ(20.5, 12, 1.4) },
	afterimage: { t: circ(8, 6.5, 2.8) + "M2.5 20c0-4 2.5-7 5.5-7s5.5 3 5.5 7", a: circ(15, 6.5, 3) + "M9 21c0-4.2 2.7-7.5 6-7.5s6 3.3 6 7.5z" },
	rapid_fire: { s: "M3 7l5 5-5 5M8.5 7l5 5-5 5", a: bolt(18, 12, 0.5) },
	recharge: { t: "M19.5 12a7.5 7.5 0 1 1-2.2-5.3M19.5 3.5v4h-4", a: bolt(12, 12.5, 0.42) },
	lightning_step: { a: bolt(5, 13, 0.42) + bolt(12, 11, 0.5) + bolt(19, 9, 0.58) },
	charged_weapon: { b: sword, a: bolt(9, 9, 0.55), c: circ(19, 19, 1.4) },
	capacitor: { t: "M2 12h6M16 12h6", s: "M8 4v16M16 4v16", a: bolt(12, 12, 0.3) },
	static_field: { a: "M2.5 17.5a9.5 3.5 0 1 0 19 0 9.5 3.5 0 1 0-19 0z", b: bolt(8, 9, 0.32) + bolt(15.5, 7, 0.36) },
	discharge: { b: "M12 2.5l8 3V11c0 5.5-3.5 9-8 10.5-4.5-1.5-8-5-8-10.5V5.5z", a: bolt(12, 12, 0.5) },
	field_strength: { t: "M1.5 16a10.5 4.5 0 1 0 21 0 10.5 4.5 0 1 0-21 0z", a: "M6 16a6 2.4 0 1 0 12 0 6 2.4 0 1 0-12 0z", b: bolt(12, 7, 0.36) },
	thunder_god: { a: "M3 19l1.8-9 4.6 4 2.6-7 2.6 7 4.6-4L21 19z", b: "M3 20.5h18v2H3z", c: bolt(12, 15, 0.26) },
};

// Blood & curse (cooks/biome-swamp.md 2.17): a drop of blood is the path's mark; the Hex nodes draw the curse's eye.
const f2 = (v) => Math.round(v * 100) / 100;
const drop = (cx, cy, k) => `M${f2(cx)} ${f2(cy - 9 * k)}c${f2(3.5 * k)} ${f2(4.5 * k)} ${f2(6 * k)} ${f2(7.5 * k)} ${f2(6 * k)} ${f2(10.5 * k)}a${f2(6 * k)} ${f2(6 * k)} 0 0 1 ${f2(-12 * k)} 0c0 ${f2(-3 * k)} ${f2(2.5 * k)} ${f2(-6 * k)} ${f2(6 * k)} ${f2(-10.5 * k)}z`;
const blood = {
	blood_bolt: { a: drop(13, 12.5, 0.85), s: "M2.5 20.5l4-4M5.5 22l3-3", b: circ(19.5, 4.5, 1.3) },
	blood_reserve: { t: "M9.5 3h5M10.5 3v5.6a6.5 6.5 0 1 0 3 0V3", a: drop(12, 16.2, 0.4) },
	bleed_chance: { a: "M12 2l2.2 7.8L22 12l-7.8 2.2L12 22l-2.2-7.8L2 12l7.8-2.2z", c: drop(12, 12.6, 0.32) },
	crimson_slash: { b: sword, a: drop(18.5, 16, 0.42) },
	blood_spear: { s: "M3 21L16 8", a: "M14.5 5.5L21 3l-2.5 6.5-2.4.4-1.9-1.9z", b: drop(6.5, 17.5, 0.3) },
	sanguine_power: { a: drop(12, 12.5, 0.9), c: "M11.1 10h1.8v7h-1.8zM8.5 12.6h7v1.8h-7z" },
	blood_boil: { a: drop(12, 14, 0.62), b: circ(5, 7, 1.6) + circ(19, 6, 1.3) + circ(18, 19, 1.4) + circ(5.5, 19, 1.1) },
	clotting: { a: drop(12, 12, 0.85), c: "M7.8 13.2l1.3-1.3 2.2 2.2 4.2-4.2 1.3 1.3-5.5 5.5z" },
	transfusion: { s: "M8 12h8.5", t: "M14 8.5l3.5 3.5-3.5 3.5", a: drop(4.5, 12.5, 0.42) + drop(20, 12.5, 0.42) },
	crimson_tide: { s: "M2.5 7c2 0 2.5-1.5 4.75-1.5S9.75 7 12 7s2.5-1.5 4.75-1.5S19.25 7 21.5 7", a: "M2.5 13c2 0 2.5-1.5 4.75-1.5S9.75 13 12 13s2.5-1.5 4.75-1.5S19.25 13 21.5 13V21H2.5z" },
	hex_of_weakness: { a: "M2.5 12c2.5-4 5.8-6 9.5-6s7 2 9.5 6c-2.5 4-5.8 6-9.5 6s-7-2-9.5-6z", c: circ(12, 12, 2.6) },
	lingering_hex: { t: "M19.5 12a7.5 7.5 0 1 1-2.2-5.3M19.5 3.5v4h-4", a: "M6.5 12.5c1.3-2 3.2-3 5.5-3s4.2 1 5.5 3c-1.3 2-3.2 3-5.5 3s-4.2-1-5.5-3z", c: circ(12, 12.5, 1.2) },
	misfortune: { s: "M2.5 12h8", t: "M13.5 9l1.5 6M16.5 8.5l1.5 7", a: "M19 8.5l3 3.5-3 3.5z" },
	doom: { a: "M12 3c-5 0-8 3.5-8 8 0 3 1.5 4.5 3 5.5V20h10v-3.5c1.5-1 3-2.5 3-5.5 0-4.5-3-8-8-8z", c: circ(9, 11, 1.9) + circ(15, 11, 1.9) },
	contagion: { s: "M6 18l6-11.5 6 11.5", a: circ(6, 18, 2.4) + circ(18, 18, 2.4), b: circ(12, 6, 2.6) },
	ruin: { t: circ(12, 12, 9.5), a: "M12 5l2 5h5l-4 3.2 1.6 5L12 15l-4.6 3.2 1.6-5L5 10h5z" },
	leech_strike: { b: sword, a: drop(18, 8, 0.42), t: "M14.5 13.5c2 1 3 2.8 3 5" },
	lifesteal: { a: "M12 21s-8-4.8-8-11a4.5 4.5 0 0 1 8-2.8A4.5 4.5 0 0 1 20 10c0 6.2-8 11-8 11z", c: drop(12, 12, 0.36) },
	blood_frenzy: { s: "M3 7l5 5-5 5M8.5 7l5 5-5 5", a: drop(18, 12.8, 0.52) },
	hemorrhage: { a: drop(9, 10, 0.58), b: drop(17, 15.5, 0.45) + circ(14, 21.5, 1.1) },
	feast: { a: "M5 9h14l-1.5 9a3 3 0 0 1-3 2.5h-5a3 3 0 0 1-3-2.5z", b: drop(12, 4.6, 0.32) },
	sanguine_lord: { a: "M3 19l1.8-9 4.6 4 2.6-7 2.6 7 4.6-4L21 19z", b: "M3 20.5h18v2H3z", c: drop(12, 15.2, 0.28) },
};

// Nature (cooks/biome-forest.md 2.17): a leaf is the path's mark; thorns for the Thorn branch, blooms and sprouts for
// Grove and Bloom.
const rot = (cx, cy, x, y, a) => { const c = Math.cos(a), s = Math.sin(a); return [f2(cx + x * c - y * s), f2(cy + x * s + y * c)]; };
// A leaf of length len and width w centred on (cx, cy), its tip pointing at angle deg (0 = up), its midrib cut out.
const leaf = (cx, cy, len, w, deg) => {
	const a = (deg || 0) * Math.PI / 180, h = len / 2;
	const P = (x, y) => rot(cx, cy, x, y, a).join(" ");
	return `M${P(0, -h)}C${P(w * 0.62, -h * 0.55)} ${P(w * 0.6, h * 0.45)} ${P(0, h)}C${P(-w * 0.6, h * 0.45)} ${P(-w * 0.62, -h * 0.55)} ${P(0, -h)}z`;
};
const midrib = (cx, cy, len, deg) => { const a = (deg || 0) * Math.PI / 180, h = len / 2; return `M${rot(cx, cy, 0, -h * 0.75, a).join(" ")}L${rot(cx, cy, 0, h * 0.95, a).join(" ")}`; };
// A curved thorn: base centred at (cx, cy), width w, length len, pointing at deg (0 = up), hooked a little clockwise.
const thornG = (cx, cy, len, w, deg) => {
	const a = (deg || 0) * Math.PI / 180;
	const P = (x, y) => rot(cx, cy, x, y, a).join(" ");
	return `M${P(-w / 2, 0)}Q${P(-w * 0.2, -len * 0.6)} ${P(w * 0.35, -len)}Q${P(w * 0.15, -len * 0.45)} ${P(w / 2, 0)}z`;
};
const flower = (cx, cy, r) => { let d = ""; for (let i = 0; i < 5; i++) { const a = i * 72 * Math.PI / 180; d += circ(f2(cx + Math.sin(a) * r), f2(cy - Math.cos(a) * r), f2(r * 0.72)); } return d; };
const nature = {
	thorn_shot: { a: thornG(13, 19, 15, 5.5, 40), s: "M2.5 21.5l3-3M2.5 16l2-2", b: circ(20, 4.5, 1.2) },
	growth_capacity: { t: "M9.5 3h5M10.5 3v5.6a6.5 6.5 0 1 0 3 0V3", a: leaf(12, 15.4, 7.4, 4.6, 20), c: midrib(12, 15.4, 7.4, 20) },
	entangle_chance: { a: "M12 2l2.2 7.8L22 12l-7.8 2.2L12 22l-2.2-7.8L2 12l7.8-2.2z", c: leaf(12, 12, 5.6, 3.6, 30) },
	briar_strike: { b: sword, a: thornG(15.5, 13.5, 5, 2.4, 45) + thornG(11.5, 17.5, 5, 2.4, 45) + thornG(19.5, 9.5, 4.5, 2.2, 45) },
	regrowth: { t: "M19.5 12a7.5 7.5 0 1 1-2.2-5.3M19.5 3.5v4h-4", a: leaf(12, 12.5, 9, 6, 25), c: midrib(12, 12.5, 9, 25) },
	lifebloom: { a: flower(12, 10.5, 4), c: circ(12, 10.5, 2), t: "M12 16.5v6M12 20c-1.5-1.5-3.5-2-5-1.5" },
	sanctuary: { a: "M2.5 17.5a9.5 3.5 0 1 0 19 0 9.5 3.5 0 1 0-19 0z", b: leaf(8, 8.5, 6.5, 4, -25) + leaf(16, 7, 7.5, 4.6, 25) + "M11.1 2h1.8v6.5h-1.8zM8.75 4.35h6.5v1.8h-6.5z" },
	sap: { a: drop(11, 13, 0.85), b: leaf(19, 6, 6, 3.8, 35), c: "M8 13.5a3 3 0 0 0 3 3" },
	purify: { a: drop(12, 12.5, 0.9), c: "M7.8 13.2l1.3-1.3 2.2 2.2 4.2-4.2 1.3 1.3-5.5 5.5z", b: circ(4, 5, 1.1) + circ(20, 4, 1.3) },
	world_tree: { a: circ(12, 8, 5.5) + circ(6.5, 11, 3.8) + circ(17.5, 11, 3.8), b: "M10.6 13.5h2.8V20h-2.8z", t: "M4 21.5c2.5-1.5 5-2 8-2s5.5.5 8 2M12 19.5l-3 2M12 19.5l3 2" },
	vine_lash: { s: "M3 20c3-1 3.5-5 6.5-6S14 16 16.5 12 19 6 21.5 4", a: leaf(8, 10.5, 5.5, 3.6, -40) + leaf(16.5, 17, 5.5, 3.6, 120) + leaf(18.5, 7.5, 5, 3.2, -20) },
	barbs: { a: thornG(6, 20, 9, 4, 20) + thornG(12.5, 20, 12, 4.6, 15) + thornG(19, 20, 8, 3.6, 25), b: drop(18.5, 6.5, 0.38) },
	root_snare: { t: "M12 3v6M12 9c-3 1-5 3-6 6M12 9c3 1 5 3 6 6M12 9v6M9 12c-2.5.5-5 0-6.5-1.5M15 12c2.5.5 5 0 6.5-1.5", a: "M2.5 18.5a9.5 3 0 1 0 19 0 9.5 3 0 1 0-19 0z" },
	thorned_skin: { b: "M12 2.5l8 3V11c0 5.5-3.5 9-8 10.5-4.5-1.5-8-5-8-10.5V5.5z", a: thornG(12, 4, 4, 2.6, 0) + thornG(19, 8, 4, 2.6, 70) + thornG(5, 8, 4, 2.6, -70) + thornG(17, 17, 4, 2.6, 130) + thornG(7, 17, 4, 2.6, -130) },
	briar_spread: { t: circ(12, 12, 9.5), a: thornG(12, 9, 6.5, 3, 0) + thornG(15, 13.5, 6.5, 3, 120) + thornG(9, 13.5, 6.5, 3, -120) },
	strangling_vines: { s: "M6 20c0-3 12-2 12-5S6 13 6 10s12-2 12-5S9 2.5 8 2.5", a: leaf(18.5, 19.5, 5, 3.2, 110) + leaf(5, 6.5, 5, 3.2, -60) },
	sprout_turret: { a: el(12, 7.5, 5.5, 3.6) + "M11 10.5h2V18h-2z", b: circ(19.5, 5, 1.1) + circ(22, 9.5, 0.9), t: "M4.5 21.5c1.5-2.5 4.5-3.5 7.5-3.5s6 1 7.5 3.5" },
	deep_roots: { a: leaf(9, 5.5, 6, 3.8, -35) + leaf(15, 5.5, 6, 3.8, 35) + "M11.1 7h1.8v5.5h-1.8z", t: "M12 12.5v9M12 15c-2 .5-4.5 2-6 5M12 15c2 .5 4.5 2 6 5M12 18c-1 1-2 2.5-2.5 3.5M12 18c1 1 2 2.5 2.5 3.5" },
	pollen: { a: flower(10, 13, 3.6), c: circ(10, 13, 1.7), b: circ(18, 5, 1.3) + circ(20.5, 9.5, 1) + circ(15, 3.5, 0.9) + circ(19.5, 15.5, 1.1) + circ(4, 4.5, 1) },
	overgrowth: { a: leaf(6.5, 9, 7, 4.4, -30) + leaf(12, 7, 8, 5, 10) + leaf(17.5, 9.5, 7, 4.4, 40), t: "M3 21h18M6.5 13v8M12 12v9M17.5 13v8" },
	fertile: { t: "M7 3h10M7 21h10M8 3c0 4.6 3.4 6 3.4 9S8 16.4 8 21M16 3c0 4.6-3.4 6-3.4 9s3.4 4.4 3.4 9", a: leaf(12, 15.8, 5, 3.2, 0) },
	ancient_guardian: { a: circ(12, 5, 3.6) + circ(8.5, 6.5, 2.4) + circ(15.5, 6.5, 2.4) + "M8.5 9.5h7l1 6h-1.8l-.7 6.5h-1.6l-.4-4h-1l-.4 4H9.1l-.7-6.5H6.5zM8.5 10l-4 5.5 1.3 1 3.4-3.6zM15.5 10l4 5.5-1.3 1-3.4-3.6z", c: circ(10.8, 11.8, 0.7) + circ(13.2, 11.8, 0.7) },
};

const glyphs = [];
for (const [id, g] of Object.entries(blood)) glyphs.push({ id: "path_" + id, kind: "duo", px: 64, g, tw: 1.8, sw: 1.8 });
for (const [id, g] of Object.entries(fire)) glyphs.push({ id: "path_" + id, kind: "duo", px: 64, g, tw: 1.8, sw: 1.8 });
for (const [id, g] of Object.entries(frost)) glyphs.push({ id: "path_" + id, kind: "duo", px: 64, g, tw: 1.8, sw: 1.8 });
for (const [id, g] of Object.entries(lightning)) glyphs.push({ id: "path_" + id, kind: "duo", px: 64, g, tw: 1.8, sw: 1.8 });
// Void (cooks/biome-void.md 2.17): the tear (a lens standing on its point) is the path's mark; the Devour nodes draw the
// four-petal maw, the Hollow nodes the body that isn't there.
const tear = (cx, top, h, w) => `M${f2(cx)} ${f2(top)}c${f2(w * 0.5)} ${f2(h * 0.25)} ${f2(w * 0.5)} ${f2(h * 0.75)} 0 ${f2(h)}c${f2(-w * 0.5)} ${f2(-h * 0.25)} ${f2(-w * 0.5)} ${f2(-h * 0.75)} 0 ${f2(-h)}z`;
const maw = (cx, cy, r) => { let d = ""; for (let i = 0; i < 4; i++) { const a = (i * 90 + 45) * Math.PI / 180, b = a + 0.62, c2 = a - 0.62; d += `M${f2(cx + Math.cos(b) * r)} ${f2(cy + Math.sin(b) * r)}L${f2(cx + Math.cos(a) * r * 0.32)} ${f2(cy + Math.sin(a) * r * 0.32)}L${f2(cx + Math.cos(c2) * r)} ${f2(cy + Math.sin(c2) * r)}z`; } return d; };
const voidp = {
	void_bolt: { a: tear(14, 3, 14, 6), s: "M2.5 20.5l4-4M5.5 22l3-3", b: circ(19.5, 4.5, 1.3) },
	void_tolerance: { t: "M9.5 3h5M10.5 3v5.6a6.5 6.5 0 1 0 3 0V3", a: tear(12, 11, 9, 4) },
	unravel_chance: { a: "M12 2l2.2 7.8L22 12l-7.8 2.2L12 22l-2.2-7.8L2 12l7.8-2.2z", c: tear(12, 8.6, 6.8, 2.8) },
	null_strike: { b: sword, t: circ(17.5, 16.5, 3.6), a: tear(17.5, 13.6, 5.8, 2.6) },
	void_rift: { a: tear(12, 2.5, 15, 6), b: el(12, 19.5, 8.5, 2.2) },
	abyssal_power: { a: tear(12, 2, 20, 10), c: "M11.1 9h1.8v7h-1.8zM8.5 11.6h7v1.8h-7z" },
	collapse: { s: "M2.5 2.5l5 5M21.5 2.5l-5 5M2.5 21.5l5-5M21.5 21.5l-5-5", t: "M5.5 7.5h2v-2M18.5 7.5h-2v-2M5.5 16.5h2v2M18.5 16.5h-2v2", a: circ(12, 12, 3.2) },
	dark_matter: { a: "M12 2.5l8 3v6c0 5-3.4 8.6-8 10-4.6-1.4-8-5-8-10v-6z", c: tear(12, 7, 10, 4.4) },
	event_horizon: { t: circ(12, 12, 9.5), a: circ(12, 12, 4.2), s: "M12 2.5v3.2M21.5 12h-3.2M12 21.5v-3.2M2.5 12h3.2" },
	black_hole: { a: circ(12, 12, 4.6), t: "M12 3.2a8.8 8.8 0 0 1 8.8 8.8M20.2 15.2A8.8 8.8 0 0 1 8.8 20.2M3.8 8.8A8.8 8.8 0 0 1 12 3.2", b: circ(19, 19.5, 1.2) },
	blink: { a: tear(18, 5, 14, 5.6), t: "M3 15.5c2.5-5 7-7 11.5-6.5", s: "M3 19h2.5M7 19h2" },
	fade: { a: tear(12, 3, 16, 7), t: "M3 6h3M2 12h4M3 18h3M18 6h3M18 12h4M18 18h3" },
	phase: { a: circ(12, 5.5, 2.8) + "M7 21l1.2-8.5c.3-1.6 1.6-2.7 3.8-2.7s3.5 1.1 3.8 2.7L17 21z", c: "M4 13h16v1.6H4zM4 16.6h16v1.6H4z" },
	shadow_step: { a: circ(15.5, 5.5, 2.5) + "M11.5 21l1-7.5c.3-1.4 1.4-2.4 3-2.4s2.7 1 3 2.4l1 7.5z", t: "M2.5 13c2-3 4.5-4 7-3.5", b: tear(5, 15, 7, 3) },
	unseen: { s: "M2.5 12c2.5-4 5.8-6 9.5-6s7 2 9.5 6c-2.5 4-5.8 6-9.5 6s-7-2-9.5-6z", a: circ(12, 12, 2.6), t: "M4 20L20 4" },
	nowhere: { b: circ(12, 3.5, 1.2) + circ(18, 6, 1.1) + circ(20.5, 12, 1.2) + circ(18, 18, 1.1) + circ(12, 20.5, 1.2) + circ(6, 18, 1.1) + circ(3.5, 12, 1.2) + circ(6, 6, 1.1), a: tear(12, 6.5, 11, 5) },
	consume: { a: maw(12, 12, 9.5), c: circ(12, 12, 1.6) },
	gluttony: { a: "M5 9h14l-1.5 9a3 3 0 0 1-3 2.5h-5a3 3 0 0 1-3-2.5z", b: tear(12, 1.5, 6, 3) },
	sacrifice: { a: "M12 21s-8-4.8-8-11a4.5 4.5 0 0 1 8-2.8A4.5 4.5 0 0 1 20 10c0 6.2-8 11-8 11z", c: tear(12, 7.5, 9, 3.6) },
	feed: { a: "M5 9h14l-1.5 9a3 3 0 0 1-3 2.5h-5a3 3 0 0 1-3-2.5z", c: "M11.1 11h1.8v6h-1.8zM9 13.1h6v1.8H9z", b: maw(12, 4.2, 3.4) },
	insatiable: { a: maw(10.5, 12.5, 8), t: "M19 3v6M16 6h6" },
	maw_of_the_void: { a: maw(12, 12, 10.5), s: "M2 21.5h20", c: circ(12, 12, 2.2) },
};
for (const [id, g] of Object.entries(voidp)) glyphs.push({ id: "path_" + id, kind: "duo", px: 64, g, tw: 1.8, sw: 1.8 });
// Arcane (cooks/biome-crystal.md 2.17): the hexafoil (six circles on a seventh's rim, one compass setting: the
// Wardcarvers' mark) is the path's mark; Ward nodes draw the shield, Sorcery the cut crystal and its light, Rune the
// rosette on the ground.
const hexf = (cx, cy, r) => { let d = circ(cx, cy, r); for (let i = 0; i < 6; i++) { const a = i * Math.PI / 3; d += circ(f2(cx + Math.cos(a) * r / 2), f2(cy + Math.sin(a) * r / 2), f2(r / 2)); } return d; };
const hexa = (cx, cy, r) => { let d = ""; for (let i = 0; i < 6; i++) { const a = (i * 60 + 30) * Math.PI / 180; d += (i ? "L" : "M") + f2(cx + Math.cos(a) * r) + " " + f2(cy + Math.sin(a) * r); } return d + "z"; };
const gem = (cx, top, h, w) => `M${f2(cx)} ${f2(top)}l${f2(w / 2)} ${f2(h * 0.3)}l${f2(-w / 2)} ${f2(h * 0.7)}l${f2(-w / 2)} ${f2(-h * 0.7)}z`;
const ward = "M12 2.5l8 3v6c0 5-3.4 8.6-8 10-4.6-1.4-8-5-8-10v-6z";
const star = (cx, cy, r) => { let d = ""; for (let i = 0; i < 8; i++) { const a = i * Math.PI / 4 - Math.PI / 2, rr = i % 2 ? r * 0.42 : r; d += (i ? "L" : "M") + f2(cx + Math.cos(a) * rr) + " " + f2(cy + Math.sin(a) * rr); } return d + "z"; };
const arcanep = {
	arcane_missile: { a: "M20.5 3.5l-1.6 7.2-8.6 8.6-5.6-5.6 8.6-8.6z", c: hexa(14.4, 9.6, 1.8), s: "M2.5 21.5l4-4M6 22l2.5-2.5M2 18l2.5-2.5" },
	mana_capacity: { t: "M9.5 3h5M10.5 3v5.6a6.5 6.5 0 1 0 3 0V3", a: gem(12, 10.8, 9, 6) },
	mark_chance: { t: hexf(12, 12, 6.4), a: circ(12, 12, 1.5), s: "M12 1.5v2.6M12 19.9v2.6M1.5 12h2.6M19.9 12h2.6" },
	runic_strike: { b: sword, t: hexf(17.5, 16.5, 3.8) },
	barrier: { a: ward, c: hexa(12, 11.5, 3.6) },
	hardened_ward: { a: ward, c: "M12 5.4l5.4 2v4.1c0 3.5-2.3 6-5.4 7-3.1-1-5.4-3.5-5.4-7V7.4z", b: hexa(12, 11.5, 2.4) },
	reflect: { a: "M12 2.5l8 3v6c0 5-3.4 8.6-8 10z", t: "M2.5 5l7.5 6.5M10 11.5L3 18", b: "M2 16.2l1.6 2.6 2.6-1.4z" },
	ward_allies: { a: circ(7, 6.5, 2.6) + "M2.5 17c0-3.2 2-5.6 4.5-5.6s4.5 2.4 4.5 5.6z", b: "M16.5 6l5 1.9v3.8c0 3.2-2.1 5.4-5 6.3-2.9-.9-5-3.1-5-6.3V7.9z", t: "M2.5 21h19" },
	absorb: { a: ward, c: gem(12, 6.5, 10, 6), s: "M1.5 4l3 2M22.5 4l-3 2" },
	aegis: { a: "M2.5 18.5a9.5 9.5 0 0 1 19 0z", c: star(12, 13.5, 4.6), t: "M1.5 21h21" },
	arcane_blast: { a: "M12 2l2 5.5 5-3-2.4 5.3L22 12l-5.4 2.2 2.4 5.3-5-3L12 22l-2-5.5-5 3 2.4-5.3L2 12l5.4-2.2L5 4.5l5 3z", c: hexa(12, 12, 3.2) },
	focus: { t: circ(10.5, 10.5, 7), s: "M15.6 15.6l5.9 5.9", a: gem(10.5, 6, 9, 5.6) },
	echo: { a: gem(9, 3, 16, 9), t: "M15 3l4.5 4.8-4.5 11.2-4.5-11.2z" },
	quick_cast: { t: "M7 3h10M7 21h10M8 3c0 4.6 3.4 6 3.4 9S8 16.4 8 21M16 3c0 4.6-3.4 6-3.4 9s3.4 4.4 3.4 9", a: gem(12, 13, 7, 4) },
	mana_burn: { a: fl(12, 3, 0.8), c: gem(12, 11.5, 7, 4.4), b: hexa(19.5, 4.5, 1.6) },
	starfall: { a: star(15, 8, 6), b: star(6, 17, 3.4) + star(19, 19, 2.6), s: "M2.5 2.5l4.5 4.5M9 2l2.5 2.5M2 9l2.5 2.5" },
	rune_trap: { a: el(12, 18, 9.5, 3.2), t: hexf(12, 9, 5.4), b: circ(12, 9, 1.2) },
	inscribe: { b: sword, t: "M7.5 16.5l2-2M10.5 13.5l2-2M13.5 10.5l2-2", a: hexa(18.5, 5.5, 2.2) },
	glyph_power: { t: hexf(12, 12, 6.6), a: circ(12, 12, 2), s: "M3 3l2.4 2.4M21 3l-2.4 2.4M3 21l2.4-2.4M21 21l-2.4-2.4" },
	rune_link: { t: hexf(5.8, 12, 3.8) + hexf(18.2, 12, 3.8), a: "M9.6 11.2h4.8v1.6H9.6z" },
	lasting_runes: { t: "M7 3h10M7 21h10M8 3c0 4.6 3.4 6 3.4 9S8 16.4 8 21M16 3c0 4.6-3.4 6-3.4 9s3.4 4.4 3.4 9", a: hexa(12, 15.8, 2.6) },
	rune_circle: { t: circ(12, 12, 9.6) + hexf(12, 12, 4), b: circ(12, 2.4, 1.3) + circ(21.6, 12, 1.3) + circ(12, 21.6, 1.3) + circ(2.4, 12, 1.3), a: circ(12, 12, 1.2) },
};
for (const [id, g] of Object.entries(arcanep)) glyphs.push({ id: "path_" + id, kind: "duo", px: 64, g, tw: 1.6, sw: 1.8 });
for (const [id, g] of Object.entries(nature)) glyphs.push({ id: "path_" + id, kind: "duo", px: 64, g, tw: 1.8, sw: 1.8 });
// Tide (cooks/biome-ocean.md 2.17): waves, the harpoon and its line, the whirlpool's spiral, the healing swell.
const wave = (y, amp, x0 = 2, x1 = 22) => { let d = "M" + x0 + " " + y; const n = 4, w = (x1 - x0) / n; for (let i = 0; i < n; i++) d += "q" + f2(w / 4) + " " + f2(i % 2 ? amp : -amp) + " " + f2(w / 2) + " 0t" + f2(w / 2) + " 0"; return d; };
const crest = "M2 17c3-1 4.5-6 9-6.5 3.4-.4 5 2 4 3.8-1 1.6-3.4 1-3.2-.7 2.6 0 4.2-3.6 2.4-6-2-2.6-7.6-1.6-10.6 3.2C2.6 13 2 15 2 17z";
const spiral = (cx, cy, r) => { let d = ""; for (let i = 0; i <= 40; i++) { const t = i / 40, a = t * Math.PI * 4.5, rr = r * (1 - t * 0.9); d += (i ? "L" : "M") + f2(cx + Math.cos(a) * rr) + " " + f2(cy + Math.sin(a) * rr); } return d; };
const harpoon = "M3 21L16.6 7.4l-1.6-1.6 6.5-3.3-3.3 6.5-1.6-1.6L3 21zM14.2 5.2l1.4-3 1.4 1.4zM18.8 9.8l3-1.4-1.4-1.4z";
const tdrop = (cx, cy, r) => `M${f2(cx)} ${f2(cy - r * 1.7)}c${f2(r * 0.6)} ${f2(r * 0.9)} ${f2(r)} ${f2(r * 1.3)} ${f2(r)} ${f2(r * 1.9)}a${f2(r)} ${f2(r)} 0 1 1 ${f2(-2 * r)} 0c0 ${f2(-r * 0.6)} ${f2(r * 0.4)} ${f2(-r)} ${f2(r)} ${f2(-r * 1.9)}z`;
const tidep = {
	water_bolt: { a: tdrop(13, 11, 4.2), s: "M2.5 21.5l5-5M5 22l3-3M2 19l3-3" },
	flow_capacity: { t: "M9.5 3h5M10.5 3v5.6a6.5 6.5 0 1 0 3 0V3", a: wave(15.5, 1.6, 6.5, 17.5) + "v4h-11z" },
	soak_chance: { a: tdrop(8, 10, 3.4) + tdrop(16.5, 14, 2.6), s: "M3 21h18" },
	wave_cut: { b: sword, s: wave(19, 1.8, 2, 22) },
	riptide_pull: { s: "M21 6c-6 0-9 3-9 6s3 6 9 6", a: "M3 12l5-3.2v6.4z", t: wave(4, 1, 6, 18) },
	drag: { s: "M21 7c-6 0-9 2.5-9 5s3 5 9 5", a: "M2.5 12l4-2.6v5.2zM8 12l3.4-2.2v4.4z" },
	drowning: { a: circ(12, 7.5, 4.6), t: wave(15.5, 1.4) + wave(20, 1.4), c: circ(14, 5.5, 1.2) },
	whirlpool: { t: spiral(12, 12, 9.4) },
	heavy_water: { a: tdrop(12, 11, 5.2), s: "M5 21h14M8 18.5h8" },
	maelstrom: { t: spiral(12, 12, 10.2), a: circ(12, 12, 1.6), s: "M2 4l3 2M22 4l-3 2M2 20l3-2M22 20l-3-2" },
	harpoon_throw: { a: harpoon },
	barbed_tip: { a: harpoon, s: "M18.5 2.5l3 3M15 1.5l1 2" },
	quick_reel: { t: circ(9, 15, 5.4) + circ(9, 15, 2), s: "M14 10l7.5-7.5", a: "M19 2.5h3v3z" },
	anchor: { t: circ(12, 4.5, 2.2), s: "M12 6.7V21M7.5 10.5h9M3.5 14.5c0 4 3.8 6.5 8.5 6.5s8.5-2.5 8.5-6.5", a: "M2 14.5l3-2.2v4.4zM22 14.5l-3-2.2v4.4z" },
	tow: { s: "M3 20L19 4", t: "M19 4l-4 .6M19 4l-.6 4", a: circ(5, 18, 2.6) + "M2 22l2.4-.8-1.6-1.6z" },
	leviathans_hook: { a: "M15 2.5h3v8.5a6 6 0 0 1-12 0V8.5l-2.5 2.6L3 7.5l4.5-1v4.6a3.2 3.2 0 0 0 6.4 0z", t: "M16.5 2.5V1" },
	healing_wave: { a: crest, b: "M17.4 4.4h1.8v1.8H21v1.8h-1.8v1.8h-1.8V8h-1.8V6.2h1.8z" },
	mending_tide: { t: wave(9, 1.6) + wave(15, 1.6), a: "M11 18h2v2h2v2h-2v2h-2v-2H9v-2h2z" },
	cleanse: { a: tdrop(12, 12, 5), c: "M9.6 12.2l1.8 1.8 3.4-3.6", s: "M3 5l1.5 1.5M21 5l-1.5 1.5" },
	tidal_shield: { a: "M12 2.5l8 3v6c0 5-3.4 8.6-8 10-4.6-1.4-8-5-8-10v-6z", c: wave(11.5, 1.4, 6.5, 17.5) + "v2.6h-11z" },
	current: { s: "M2.5 8h12M5 12h14.5M2.5 16h12", a: "M14.5 8l3-2v4zM19.5 12l3-2v4zM14.5 16l3-2v4z" },
	high_tide: { a: "M1.5 20c2.5-.5 4-8 9.5-10.5C16.8 7 21 9.8 21.4 12.4c.4 2.4-2.6 3.4-4 1.6 2.4-.4 2.4-3.6-.4-4.2-3.6-.8-6.4 4-8 9.2z", t: "M1.5 22h21" },
};
for (const [id, g] of Object.entries(tidep)) glyphs.push({ id: "path_" + id, kind: "duo", px: 64, g, tw: 1.6, sw: 1.8 });

// Spore (cooks/biome-fungal.md 2.17): puffs and caps, the planted nodules and their bursts, the colony, the coat.
const capShape = (cx, cy, w, h) => `M${f2(cx - w)} ${f2(cy)}a${f2(w)} ${f2(h)} 0 0 1 ${f2(2 * w)} 0z`;
const stem = (cx, cy, w, h) => `M${f2(cx - w)} ${f2(cy)}h${f2(2 * w)}v${f2(h)}h${f2(-2 * w)}z`;
const shroom = (cx, cy, w, h) => capShape(cx, cy, w, h) + stem(cx, cy, w * 0.28, h * 0.9);
const puffs = circ(8, 12, 4) + circ(13, 9, 4.6) + circ(16.5, 14, 3.6) + circ(11, 15, 3);
const rays = (cx, cy, r0, r1, n) => { let d = ""; for (let i = 0; i < n; i++) { const a = (i / n) * Math.PI * 2; d += `M${f2(cx + Math.cos(a) * r0)} ${f2(cy + Math.sin(a) * r0)}L${f2(cx + Math.cos(a) * r1)} ${f2(cy + Math.sin(a) * r1)}`; } return d; };
const body = "M12 2.5a2.6 2.6 0 1 1 0 5.2 2.6 2.6 0 0 1 0-5.2zM8.2 9h7.6l1.4 6.4-2.2.4-.9-3.6-.5 9.3h-2.2L11.9 16l-.5 5.5H9.2l-.5-9.3-.9 3.6-2.2-.4z";
const sporep = {
	spore_cloud: { a: puffs, s: "M4 20.5h16" },
	detonate: { a: circ(12, 12, 3.2), s: rays(12, 12, 5.4, 10, 8) },
	spore_capacity: { t: "M9.5 3h5M10.5 3v5.6a6.5 6.5 0 1 0 3 0V3", a: circ(10, 15, 1.6) + circ(14, 16.5, 1.4) + circ(12, 12.5, 1.2) },
	rot_chance: { a: tdrop(12, 12, 4.6), s: "M4 21l3-3M17 7l3-3" },
	infect_strike: { b: sword, a: circ(17, 13, 2) + circ(19.5, 17, 1.5) + circ(14.5, 18, 1.4) },
	decay: { a: circ(12, 11, 7), c: circ(9.5, 9.5, 1.6) + circ(14.5, 12, 1.3) + circ(11, 14.5, 1.1) },
	corrode: { t: "M12 2.5l8 3v6c0 5-3.4 8.6-8 10-4.6-1.4-8-5-8-10v-6z", a: circ(10, 10, 1.6) + circ(14, 13, 1.3) + circ(11, 16, 1.1) },
	blight: { a: puffs, s: "M2.5 5l3 2M21.5 5l-3 2M2.5 20l3-2M21.5 20l-3-2" },
	lingering: { t: "M6 3h12M6 21h12M7 3c0 6 10 6 10 9s-10 3-10 9M17 3c0 6-10 6-10 9s10 3 10 9", a: circ(12, 17.5, 1.6) },
	burst: { a: circ(12, 12, 2.6) + circ(5, 6, 1.4) + circ(19, 7, 1.2) + circ(18, 18, 1.4) + circ(5.5, 18, 1.2), s: rays(12, 12, 4.4, 7.4, 6) },
	pandemic: { a: circ(5, 17, 2.6) + circ(12, 6, 2.6) + circ(19, 17, 2.6), s: "M6.6 15l4-7M13.4 8l4 7M7.6 17h8.8" },
	sporeling: { a: shroom(12, 12, 7.5, 6.5), s: "M10 18.5l-2 3M14 18.5l2 3" },
	swarm: { a: shroom(6, 13, 4, 3.6) + shroom(18, 13, 4, 3.6) + shroom(12, 8, 4, 3.6) },
	host: { a: "M2.5 19.5h19v2h-19z" + shroom(12, 13, 5.5, 5), s: "M5 18c2-1 4-1 6 0" },
	hive_mind: { t: "M2.5 12c2.5-4 5.8-6 9.5-6s7 2 9.5 6c-2.5 4-5.8 6-9.5 6s-7-2-9.5-6z", a: circ(12, 12, 3) },
	thick_spores: { a: shroom(10, 13, 7.5, 7), s: "M19 3v6M16 6h6" },
	fungal_behemoth: { a: body, s: "M5 8a7 4 0 0 1 14 0" },
	spore_armor: { a: "M12 2.5l8 3v6c0 5-3.4 8.6-8 10-4.6-1.4-8-5-8-10v-6z", c: circ(10, 9, 1.4) + circ(14, 11.5, 1.4) + circ(11, 15, 1.3) },
	regrowth_spores: { a: "M11 4h2v7h7v2h-7v7h-2v-7H4v-2h7z", s: circ(5, 5, 1) + circ(19, 19, 1) },
	toxic_blood: { a: tdrop(12, 12, 4.8), c: circ(12, 15, 1.6) },
	adrenal: { a: "M13 2L6 13h5l-1 9 8-12h-5z" },
	bloom_body: { a: body, c: circ(10.6, 11, 0.9) + circ(13.4, 12.5, 0.9) + circ(12, 4.4, 0.7) },
	living_colony: { a: body, s: circ(12, 12, 10.4) },
};
for (const [id, g] of Object.entries(sporep)) glyphs.push({ id: "path_" + id, kind: "duo", px: 64, g, tw: 1.6, sw: 1.8 });

// Necromancy (cooks/biome-graveyard.md 2.17; cookpass-ui, LATER-COOKS build-biome-graveyard): a skull is the path's
// mark, its eyes the accent (cut from the bone); souls are wisps (a drop with two eyes); the Reaper draws the scythe,
// the Lich the crown. Same 24-unit duo glyphs as every path (a primary bone, b / c / t the accent).
const skullP = (cx, cy, k) => `M${f2(cx)} ${f2(cy - 8 * k)}c${f2(-5 * k)} 0 ${f2(-8 * k)} ${f2(3.5 * k)} ${f2(-8 * k)} ${f2(8 * k)} 0 ${f2(3 * k)} ${f2(1.5 * k)} ${f2(4.5 * k)} ${f2(3 * k)} ${f2(5.5 * k)}V${f2(cy + 9 * k)}h${f2(10 * k)}v${f2(-3.5 * k)}c${f2(1.5 * k)} ${f2(-1 * k)} ${f2(3 * k)} ${f2(-2.5 * k)} ${f2(3 * k)} ${f2(-5.5 * k)} 0 ${f2(-4.5 * k)} ${f2(-3 * k)} ${f2(-8 * k)} ${f2(-8 * k)} ${f2(-8 * k)}z`;
const skullEyes = (cx, cy, k) => circ(f2(cx - 3 * k), f2(cy + 0.5 * k), f2(1.9 * k)) + circ(f2(cx + 3 * k), f2(cy + 0.5 * k), f2(1.9 * k));
const wispEyes = (cx, cy, k) => circ(f2(cx - 1.6 * k), f2(cy + 1.2 * k), f2(0.9 * k)) + circ(f2(cx + 1.6 * k), f2(cy + 1.2 * k), f2(0.9 * k));
const scytheBlade = "M14 4c3.5-.2 6.5 1.2 8 4-2.8-1.3-5.6-1.5-8.6-.7z";
const heartP = (cx, cy, k) => `M${f2(cx)} ${f2(cy + 4.5 * k)}s${f2(-4 * k)} ${f2(-2.4 * k)} ${f2(-4 * k)} ${f2(-5.5 * k)}a${f2(2.25 * k)} ${f2(2.25 * k)} 0 0 1 ${f2(4 * k)} ${f2(-1.4 * k)} ${f2(2.25 * k)} ${f2(2.25 * k)} 0 0 1 ${f2(4 * k)} ${f2(1.4 * k)}c0 ${f2(3.1 * k)} ${f2(-4 * k)} ${f2(5.5 * k)} ${f2(-4 * k)} ${f2(5.5 * k)}z`;
const necrop = {
	raise_dead: { a: skullP(12, 9.5, 0.7), c: skullEyes(12, 9.5, 0.7), t: "M3 21h18M8.5 21l1.2-2.6M15.5 21l-1.2-2.6M12 21v-1.4" },
	soul_capacity: { t: "M9.5 3h5M10.5 3v5.6a6.5 6.5 0 1 0 3 0V3", a: drop(12, 16.2, 0.42), c: wispEyes(12, 16.2, 0.42) },
	wither_chance: { a: "M12 2l2.2 7.8L22 12l-7.8 2.2L12 22l-2.2-7.8L2 12l7.8-2.2z", c: skullP(12, 11.9, 0.3) },
	grave_strike: { b: sword, a: skullP(18, 15.5, 0.42), c: skullEyes(18, 15.5, 0.42) },
	second_wave: { a: skullP(8, 9.5, 0.5) + skullP(16, 12.5, 0.5), c: skullEyes(8, 9.5, 0.5) + skullEyes(16, 12.5, 0.5), t: "M2.5 21.5h19" },
	restless_dead: { a: skullP(10.5, 10.5, 0.7), c: skullEyes(10.5, 10.5, 0.7), b: heartP(19, 17, 0.75) },
	dead_march: { s: "M2.5 7l4.5 5-4.5 5M7.5 7l4.5 5-4.5 5", a: skullP(17.5, 11.5, 0.55), c: skullEyes(17.5, 11.5, 0.55) },
	corpse_explosion: { a: "M12 2l2 5.5 5-3-2.4 5.3L22 12l-5.4 2.2 2.4 5.3-5-3L12 22l-2-5.5-5 3 2.4-5.3L2 12l5.4-2.2L5 4.5l5 3z", c: skullP(12, 11.8, 0.33) },
	shared_pain: { a: skullP(6, 11.5, 0.45), c: skullEyes(6, 11.5, 0.45), s: "M10.5 12h3.5", t: "M10.5 9.5l3.5 2.5-3.5 2.5", b: heartP(18.5, 12, 0.95) },
	army_of_the_dead: { a: skullP(12, 7.5, 0.55) + skullP(5.5, 12.5, 0.42) + skullP(18.5, 12.5, 0.42), c: skullEyes(12, 7.5, 0.55) + skullEyes(5.5, 12.5, 0.42) + skullEyes(18.5, 12.5, 0.42), t: "M2 21.5h20M6 21.5v-3M12 21.5v-4M18 21.5v-3" },
	scythe_sweep: { s: "M4 21.5L14 4", a: scytheBlade, t: "M3.5 13a9 9 0 0 1 5.8-7.6M2.5 17.5a12 12 0 0 1 1.2-3" },
	harvest: { s: "M4 21.5L14 4", a: scytheBlade, b: drop(18.5, 16.5, 0.45) + drop(13.5, 20, 0.28) },
	soul_siphon: { a: "M12 21s-8-4.8-8-11a4.5 4.5 0 0 1 8-2.8A4.5 4.5 0 0 1 20 10c0 6.2-8 11-8 11z", c: skullP(12, 11.4, 0.32) },
	death_mark: { t: circ(12, 12, 9.5) + "M12 1v3M12 20v3M1 12h3M20 12h3", a: skullP(12, 11.5, 0.5), c: skullEyes(12, 11.5, 0.5) },
	reaping_stride: { s: "M2.5 7l4.5 5-4.5 5M7.5 7l4.5 5-4.5 5", a: drop(17.5, 13, 0.62), c: wispEyes(17.5, 13, 0.62) },
	final_harvest: { a: skullP(8.5, 13, 0.62), c: skullEyes(8.5, 13, 0.62), t: "M14 21.5L19 3", b: "M19 3c-3.2 0-6 1.3-7.5 3.8 2.6-1 5.2-1.1 7.9-.4z" },
	shadow_bolt: { a: drop(13, 12.5, 0.85), c: wispEyes(13, 12.5, 0.85), s: "M2.5 20.5l4-4M5.5 22l3-3" },
	necrotic_power: { a: skullP(11, 12, 0.8), c: skullEyes(11, 12, 0.8), b: "M18.1 1.5h1.8V8h-1.8zM15.75 3.85h6.5v1.8h-6.5z" },
	curse_of_weakness: { a: skullP(10, 11, 0.62), c: skullEyes(10, 11, 0.62), t: "M19.5 4v14M16.5 15l3 3.5 3-3.5" },
	soul_shield: { a: "M12 2.5l8 3V11c0 5.5-3.5 9-8 10.5-4.5-1.5-8-5-8-10.5V5.5z", c: drop(12, 12.6, 0.48) },
	life_drain: { a: skullP(6.5, 8.5, 0.45), c: skullEyes(6.5, 8.5, 0.45), t: "M9.5 12c1.5 1 1.2 2.4 2.7 3.3s2.8.2 3.8 1.4", b: heartP(18, 18.2, 0.85) },
	lich_form: { a: skullP(12, 13.5, 0.62) + "M6.5 7.2l1.4-4.6 2.4 2.7L12 2l1.7 3.3 2.4-2.7 1.4 4.6z", c: skullEyes(12, 13.5, 0.62) },
};
for (const [id, g] of Object.entries(necrop)) glyphs.push({ id: "path_" + id, kind: "duo", px: 64, g, tw: 1.8, sw: 1.8 });

for (const [id, g] of Object.entries(skills)) glyphs.push({ id, kind: "duo", px: 64, g, tw: 2.2, sw: 2 });

// ---------- single-colour marks (tinted in the UI)
const F = (d, rule) => ({ d, fill: rule || "nonzero" });
const S = (d, w) => ({ d, stroke: w });
const CUT = (op) => ({ ...op, cut: true });
const masks = {
	flame: [F("M12 2c3 4 6 6 6 11a6 6 0 0 1-12 0c0-3 2-5 3-6 0 2 1 4 3 4-1-4 0-7 0-9z")],
	snowflake: [S("M12 3v18M4.2 7.5l15.6 9M4.2 16.5l15.6-9M9.5 4.5L12 7l2.5-2.5M9.5 19.5L12 17l2.5 2.5", 2)],
	lock: [S("M8 11V8a4 4 0 0 1 8 0v3", 2.8), F("M5.5 11h13v10h-13z")],
	check: [S("M5 12.5l4.5 4.5L19 7.5", 3.4)],
	plus: [S("M12 5v14M5 12h14", 3.6)],
	diamond: [F("M12 1.5l10.5 10.5L12 22.5 1.5 12z")],
	diamond_line: [S("M12 2.5l9.5 9.5L12 21.5 2.5 12z", 2.2)],
	camp: [F("M3 20L12 4l9 16z"), CUT(F("M12 12l-3 8h6z"))],
	cave: [F("M2 21v-8a10 10 0 0 1 20 0v8h-6v-6a4 4 0 0 0-8 0v6z")],
	skull: [F("M12 3c-5 0-8 3.5-8 8 0 3 1.5 4.5 3 5.5V20h10v-3.5c1.5-1 3-2.5 3-5.5 0-4.5-3-8-8-8z"), CUT(F(circ(9, 11, 1.9) + circ(15, 11, 1.9))), CUT(S("M10 17v3.5M14 17v3.5", 1.2))],
	house: [F("M2.5 11.5L12 3.5l9.5 8V21h-6.5v-6h-6v6H2.5z")],
	paw: [F(circ(6.5, 10, 2.3) + circ(10.5, 5.8, 2.3) + circ(15.5, 6, 2.3) + circ(19, 10.4, 2.2)), F("M7.5 17.5c0-3.2 2.4-6 5-6s5 2.8 5 5.6c0 2.6-1.9 3.6-3.5 3.1-1-.3-1.5-.6-1.5-.6s-.6.4-1.7.7c-1.6.4-3.3-.4-3.3-2.8z")],
	person: [F(circ(12, 7.5, 4)), F("M4 21c0-4.5 3.6-8 8-8s8 3.5 8 8z")],
	mountain: [F("M3 20l6-11 4 6 2.5-3.5L21 20z")],
	flag: [S("M6 3v18.5", 2.2), F("M7 3.5h12l-3.2 4.5L19 12.5H7z")],
	target: [S(circ(12, 12, 6), 2), F(circ(12, 12, 2)), S("M12 2v4M12 18v4M2 12h4M18 12h4", 2)],
	mouse_left: [S("M12 2.5a6 6 0 0 1 6 6v7a6 6 0 0 1-12 0v-7a6 6 0 0 1 6-6zM6 10h12M12 2.5V10", 1.6), F("M12 2.8a5.7 5.7 0 0 0-5.7 5.7V10H12z")],
	mouse_wheel: [S("M12 2.5a6 6 0 0 1 6 6v7a6 6 0 0 1-12 0v-7a6 6 0 0 1 6-6zM6 10h4.6M13.4 10H18", 1.6), F("M12 5a1.4 1.4 0 0 1 1.4 1.4v2.7a1.4 1.4 0 0 1-2.8 0V6.4A1.4 1.4 0 0 1 12 5z")],
	mouse_right: [S("M12 2.5a6 6 0 0 1 6 6v7a6 6 0 0 1-12 0v-7a6 6 0 0 1 6-6zM6 10h12M12 2.5V10", 1.6), F("M12 2.8a5.7 5.7 0 0 1 5.7 5.7V10H12z")],
	ring: [S(circ(12, 12, 10.5), 1.2)],
	blood_drop: [F(drop(12, 13, 1))],
	void_eye: [S("M2.5 12c2.5-4 5.8-6 9.5-6s7 2 9.5 6c-2.5 4-5.8 6-9.5 6s-7-2-9.5-6z", 1.9), F(circ(12, 12, 4.2))],
	leaf: [F(leaf(12, 12.5, 19, 12, 30)), CUT(S(midrib(12, 12.5, 19, 30), 1.3))],
	// The Arcane path's mark (cooks/biome-crystal.md 2.17): the Wardcarvers' hexafoil.
	hexafoil: [S(hexf(12, 12, 9.4), 1.5), F(circ(12, 12, 1.4))],
	// The Tide path's mark (cooks/biome-ocean.md 2.17): a cresting wave over a swell.
	tide_wave: [F("M2 15.5c3-1 4.5-6.5 9-7 3.4-.4 5 2 4 3.8-1 1.6-3.4 1-3.2-.7 2.6 0 4.2-3.6 2.4-6-2-2.6-7.6-1.6-10.6 3.2C2.6 11 2 13.2 2 15.5z"), S("M2 19.5q2.5-2 5 0t5 0 5 0 5 0", 1.6)],
	// The Spore path's mark (cooks/biome-fungal.md 2.17): a deepcap's puff of spores.
	spore_puff: [F(circ(12, 13.5, 6.2)), F(circ(5.5, 6.5, 2.4) + circ(18.5, 5.5, 2) + circ(19.5, 15.5, 1.6) + circ(4.5, 17.5, 1.8) + circ(12, 3.5, 1.4))],
	// The Sun & sand path's mark (Data/paths/sun.json; 12-07: named but never drawn, so the main menu's grid showed the
	// path with no glyph): the sun's disc and its rays over a dune's crest.
	sun_disc: [F(circ(12, 10, 4.4)), S("M12 1.5v2.6M1.6 10h2.6M19.8 10h2.6M4.5 2.5l1.9 1.9M19.5 2.5l-1.9 1.9", 1.8), S("M2 21.2c3.2-2.8 6.6-3.8 10-2.4 3.2 1.3 6.6.4 10-1.8", 1.9)],
};
// Survival (WRSurvival): Rested, unlit, corruption and each weather on the HUD and its toasts.
const cloud = (dx, dy, k) => `M${6 * k + dx} ${14 * k + dy}a${4 * k} ${4 * k} 0 0 1 ${0.5 * k} ${-8 * k}a${5.5 * k} ${5.5 * k} 0 0 1 ${10.5 * k} ${1.5 * k}a${3.3 * k} ${3.3 * k} 0 0 1 ${1 * k} ${6.5 * k}z`;
const smallFlake = (cx, cy, r) => `M${cx} ${cy - r}v${2 * r}M${cx - r * 0.87} ${cy - r / 2}l${r * 1.73} ${r}M${cx - r * 0.87} ${cy + r / 2}l${r * 1.73} ${-r}`;
Object.assign(masks, {
	rested: [F("M14.5 3.2a8.8 8.8 0 1 0 6.3 14.9A7.6 7.6 0 0 1 14.5 3.2z"), S("M15.5 5.5h4l-4 4.4h4", 1.7)],
	dark: [S("M2.5 12c2.5-4 5.8-6 9.5-6s7 2 9.5 6c-2.5 4-5.8 6-9.5 6s-7-2-9.5-6z", 1.9), F(circ(12, 12, 2.6)), S("M4 20L20 4", 2.2)],
	corruption: [S("M12 2.8a9.2 9.2 0 1 1-9.2 9.2", 2), S("M12 6.6a5.4 5.4 0 1 1-5.4 5.4 3.2 3.2 0 0 1 3.2-3.2 2 2 0 0 1 2 2", 1.9), F(circ(12, 12, 1.3))],
	weather_ashfall: [F(cloud(0, -1.5, 1)), F(circ(8, 17.2, 1.15) + circ(12, 18.6, 1.15) + circ(16, 17.2, 1.15) + circ(10, 21.6, 0.95) + circ(14.2, 22, 0.95))],
	weather_blizzard: [S("M2 8.5h10.5a2.8 2.8 0 1 0-2.8-2.8M2 13h14.5a3 3 0 1 1-3 3M2 17.5h6", 1.9), S(smallFlake(19, 6, 3.2), 1.4), S(smallFlake(18.5, 19.5, 2.4), 1.3)],
	weather_storm: [F(cloud(0, -2.5, 1)), F("M12.6 12.5l-3.6 5.4h3l-1.8 5 5.6-6.6h-3l1.9-3.8z")],
	weather_heat: [F(circ(12, 9, 4.2)), S("M12 1.5v2.2M12 14.3v2.2M4.5 9h2.2M17.3 9h2.2M6.7 3.7l1.5 1.5M15.8 12.8l1.5 1.5M17.3 3.7l-1.5 1.5M8.2 12.8l-1.5 1.5", 1.6), S("M4 20c2-1.6 4-1.6 6 0s4 1.6 6 0 4-1.6 4-1.6", 1.6)],
	weather_rain: [F(cloud(0, -2.5, 1)), S("M8 16l-1.4 3.6M12.2 16l-1.4 3.6M16.4 16l-1.4 3.6M10 20.2l-0.9 2.2M14.2 20.2l-0.9 2.2", 1.6)],
	weather_fog: [S("M3 7.5h12M17.5 7.5H21M3 12h4.5M10 12h11M3 16.5h9M14.5 16.5H21", 2)],
	weather_gale: [S("M2.5 8h11a3 3 0 1 0-3-3M2.5 12.5h16a3.2 3.2 0 1 1-3.2 3.2M2.5 17h8", 2.1)],
	weather_snow: [F(cloud(0, -3, 1)), S(smallFlake(8, 18.5, 2.3) + smallFlake(16, 18.5, 2.3), 1.3)],
	weather_spores: [F(circ(8, 9, 3.2) + circ(15.5, 7.5, 2.4) + circ(16, 15.5, 3.6) + circ(8.5, 17, 2.2)), CUT(F(circ(8, 9, 1.2) + circ(16, 15.5, 1.4)))],
	weather_wind: [S("M3 7h9.5a2.6 2.6 0 1 0-2.6-2.6M3 11.5h15a3 3 0 1 1-3 3M3 16h6.5M12 19.5h5", 2)],
	weather_overcast: [F(cloud(-2.5, -3, 0.9)), F(cloud(3.5, 2.5, 0.85))],
});
const maskPx = { flame: 48, snowflake: 48, blood_drop: 48, void_eye: 48, leaf: 48, hexafoil: 48, tide_wave: 48, spore_puff: 48, sun_disc: 48, lock: 32, check: 32, plus: 32, diamond: 32, diamond_line: 32, ring: 96, mouse_left: 40, mouse_wheel: 40, mouse_right: 40 };
for (const [id, ops] of Object.entries(masks)) glyphs.push({ id: id, kind: "mask", px: maskPx[id] || 40, ops });

// ---------- full colour
glyphs.push({ id: "map_player", kind: "color", px: 64, box: 24, ops: [
	{ d: "M12 1.5l7.5 20-7.5-4.6-7.5 4.6z", fill: "#f0c878", stroke: "#2a1a08", w: 1.4 },
	{ d: "M12 1.5v15.4l7.5 4.6z", fill: "#b8873e" },
] });
glyphs.push({ id: "map_compass", kind: "color", px: 200, box: 100, ops: [
	{ d: circ(50, 50, 31), fill: "rgba(12,14,16,0.72)", stroke: "#8e6b38", w: 2 },
	{ d: circ(50, 50, 25), stroke: "#8e6b38", w: 1, dash: [1.5, 3] },
	{ d: "M50 50L61 39M50 50L61 61M50 50L39 61M50 50L39 39", stroke: "#6e5530", w: 2.4, cap: "round" },
	{ d: "M50 14L55 45L50 50z", fill: "#f0c878" }, { d: "M50 14L45 45L50 50z", fill: "#b8873e" },
	{ d: "M50 86L55 55L50 50z", fill: "#8e6b38" }, { d: "M50 86L45 55L50 50z", fill: "#5a4426" },
	{ d: "M86 50L55 45L50 50z", fill: "#8e6b38" }, { d: "M86 50L55 55L50 50z", fill: "#5a4426" },
	{ d: "M14 50L45 45L50 50z", fill: "#8e6b38" }, { d: "M14 50L45 55L50 50z", fill: "#5a4426" },
	{ d: circ(50, 50, 3.5), fill: "#cfa35e", stroke: "#1a1206", w: 1 },
] });
glyphs.push({ id: "map_pin", kind: "color", px: 48, box: 30, ops: [
	{ d: "M15 1.5a8.5 8.5 0 0 0-8.5 8.5c0 6.5 8.5 18.5 8.5 18.5s8.5-12 8.5-18.5A8.5 8.5 0 0 0 15 1.5z", fill: "#cfa35e", stroke: "#1a1206", w: 1.4 },
	{ d: circ(15, 10, 3.2), fill: "#1a1206" },
] });

// ---------- item icons drawn the same way (Data/UI/Icons, 128 px): the survival lights and their fuel
const ink = "#1a1006";
glyphs.push({ id: "hand_torch", dir: "Icons", kind: "color", px: 128, box: 24, ops: [
	{ d: "M10.4 22.6l2.6-11.2 1.8.5-2.6 11.1z", fill: "#8a5a2e", stroke: ink, w: 0.8 },
	{ d: "M11.7 17.2l1.6.4", stroke: "#5a3a1c", w: 0.5 },
	{ d: "M11.4 9.2c.2-1.8 3.8-1.4 4.6.4l-.6 3.3c-.8 1.2-3.6.6-4.6-.6z", fill: "#2a1d12", stroke: ink, w: 0.8 },
	{ d: "M11.6 11.2l4.2 1M11.9 9.9l4 .9", stroke: "#a88a52", w: 0.55 },
	{ d: "M13.6 1.4c2.4 2.4 3.6 4.2 2.6 6.4-.6 1.4-2 2-3.4 1.6-1.6-.4-2.2-2-1.4-3.6.2 1 .8 1.6 1.4 1.4-.6-1.8.2-3.8.8-5.8z", fill: "#f39a2c", stroke: "#7a2d06", w: 0.6 },
	{ d: "M13.8 5.4c1 1 1.4 2 .8 3-.4.6-1.2.7-1.6.2-.4-.6 0-1.4.8-3.2z", fill: "#ffe08a" },
] });
glyphs.push({ id: "horn_lantern", dir: "Icons", kind: "color", px: 128, box: 24, ops: [
	{ d: "M8.8 4.6a3.2 3.2 0 0 1 6.4 0", stroke: "#8e6b38", w: 1.1 },
	{ d: "M7 7.4l1.8-2.4h6.4L17 7.4z", fill: "#a87a3c", stroke: ink, w: 0.8 },
	{ d: "M7.4 7.4h9.2v11.2H7.4z", fill: "#e3a24a", stroke: ink, w: 0.8 },
	{ d: "M8.4 8.6h7.2v9H8.4z", fill: "#f6c870" },
	{ d: "M10.4 15.4h3.2v2.2h-3.2z", fill: "#efe3c2", stroke: "#8a7a5a", w: 0.4 },
	{ d: "M12 10.6c1.2 1.4 1.4 2.6.6 3.6-.4.5-1 .5-1.3 0-.5-.8-.2-1.8.7-3.6z", fill: "#fff2b8", stroke: "#e07a1e", w: 0.35 },
	{ d: "M7.4 7.4v11.2M16.6 7.4v11.2M12 7.4v1.2", stroke: "#6e4f24", w: 1.1 },
	{ d: "M6.4 18.6h11.2l-.8 2.2H7.2z", fill: "#a87a3c", stroke: ink, w: 0.8 },
] });
glyphs.push({ id: "tallow", dir: "Icons", kind: "color", px: 128, box: 24, ops: [
	{ d: "M4.5 13.5l7.5-4 7.5 4v4.2l-7.5 4-7.5-4z", fill: "#d9cba2", stroke: ink, w: 0.8 },
	{ d: "M4.5 13.5l7.5 4 7.5-4M12 17.5v4.2", stroke: "#9c8c62", w: 0.6 },
	{ d: "M4.5 13.5l7.5-4 7.5 4-7.5 4z", fill: "#efe5c6" },
	{ d: "M8 12.8c1.4-.6 2.6-.3 3.4.4M13.4 11.6c.9-.2 1.8 0 2.4.6", stroke: "#fffaf0", w: 0.6 },
	{ d: "M12 3c1.6 1.8 2.4 3 2.4 4.2a2.4 2.4 0 0 1-4.8 0c0-1.2.8-2.4 2.4-4.2z", fill: "#e7d7aa", stroke: "#9c8c62", w: 0.5 },
] });

// ---------- render in headless Edge
const page = `<!doctype html><html><body><pre id="out"></pre><script>
const G = ${JSON.stringify(glyphs)};
const res = {};
function canvas(px) { const c = document.createElement("canvas"); c.width = px; c.height = px; return c; }
function draw(g, ops, box) {
	g.save(); g.scale(g.canvas.width / box, g.canvas.height / box);
	for (const o of ops) {
		const p = new Path2D(o.d);
		g.globalCompositeOperation = o.cut ? "destination-out" : "source-over";
		g.lineCap = o.cap || "round"; g.lineJoin = "round";
		if (o.fill !== undefined && o.fill !== null) { g.fillStyle = typeof o.fill === "string" && o.fill[0] !== "n" && o.fill[0] !== "e" ? o.fill : "#fff"; g.fill(p, o.fill === "evenodd" || o.rule === "evenodd" ? "evenodd" : "nonzero"); }
		if (o.stroke !== undefined) { g.setLineDash(o.dash || []); g.strokeStyle = typeof o.stroke === "string" ? o.stroke : "#fff"; g.lineWidth = typeof o.stroke === "number" ? o.stroke : o.w; g.stroke(p); g.setLineDash([]); }
	}
	g.restore();
}
for (const s of G) {
	if (s.kind === "duo") {
		const g = s.g;
		const a = canvas(s.px), p = canvas(s.px);
		const opsA = [], opsP = [];
		if (g.t) opsA.push({ d: g.t, stroke: s.tw });
		if (g.b) opsA.push({ d: g.b, fill: "nonzero" });
		if (g.c) opsA.push({ d: g.c, fill: "nonzero" });
		if (g.s) opsP.push({ d: g.s, stroke: s.sw });
		if (g.a) opsP.push({ d: g.a, fill: "evenodd" });
		if (g.c) opsP.push({ d: g.c, fill: "nonzero", cut: true });
		draw(a.getContext("2d"), opsA, 24); draw(p.getContext("2d"), opsP, 24);
		res[s.id + "_a"] = a.toDataURL("image/png"); res[s.id + "_p"] = p.toDataURL("image/png");
	} else if (s.kind === "mask") {
		const c = canvas(s.px); draw(c.getContext("2d"), s.ops, 24); res[s.id] = c.toDataURL("image/png");
	} else {
		const c = canvas(s.px); draw(c.getContext("2d"), s.ops.map((o) => ({ ...o, stroke: o.stroke || (o.w ? o.stroke : undefined) })), s.box); res[s.id] = c.toDataURL("image/png");
	}
}
document.getElementById("out").textContent = JSON.stringify(res);
</script></body></html>`;
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), "wr-glyphs-"));
const html = path.join(tmp, "glyphs.html");
fs.writeFileSync(html, page);
const edge = ["C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe", "C:/Program Files/Google/Chrome/Application/chrome.exe"].find((p) => fs.existsSync(p));
const dom = execFileSync(edge, ["--headless=new", "--disable-gpu", "--no-first-run", "--user-data-dir=" + path.join(tmp, "profile"), "--dump-dom", "file:///" + html.replace(/\\/g, "/")], { encoding: "utf8", maxBuffer: 64 << 20 });
const json = dom.slice(dom.indexOf('<pre id="out">') + 14, dom.indexOf("</pre>")).replace(/&quot;/g, '"').replace(/&amp;/g, "&");
const res = JSON.parse(json);
// node Tools/ui_glyphs.mjs [id ...]: only those (the rest stay as they are on disk).
const only = process.argv.slice(2);
const dirOf = Object.fromEntries(glyphs.map((g) => [g.id, g.dir]));
let n = 0;
for (const [id, url] of Object.entries(res)) {
	const base = id.replace(/_[ap]$/, "");
	if (only.length && !only.includes(id) && !only.includes(base)) continue;
	const dir = dirOf[base] || dirOf[id] ? path.join(root, "Data", "UI", dirOf[base] || dirOf[id]) : out;
	fs.writeFileSync(path.join(dir, id + ".png"), Buffer.from(url.split(",")[1], "base64"));
	n++;
}
fs.rmSync(tmp, { recursive: true, force: true });
console.log(`${n} glyph images in ${out}`);
