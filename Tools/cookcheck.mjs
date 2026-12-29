// After a package: is every asset the game loads BY NAME in it? The cook takes what the maps reference and the
// DirectoriesToAlwaysCook folders (Config/DefaultGame.ini); an asset only C++ or Data/*.json names (LoadObject on a
// path) is left out otherwise, and the shipped game quietly draws nothing there (0.8.2 went out without M_Lake and
// M_River: lakes, rivers, falls and pond scum had no material in players' copies; and from 0.8.0 on without the hero
// face rig, Data's /MetaHumanCharacter/Face/ABP_Face). Reads the literal asset paths (/Game/, /Engine/ and every
// plugin's mount, e.g. /MetaHumanCharacter/) in Source/Wildreach (TEXT("...")) and in every Data/**/*.json string, and
// looks each up in the package's IoStore containers (UnrealPak <utoc> -List).
//   node Tools/cookcheck.mjs C:\Dev\WildreachBuild<N>     exit 1 and a list when any is missing
// Paths built with a format string (a "%") can't be checked here; packs not installed on this PC show as missing too.
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const build = process.argv[2];
const engine = process.env.UE_ROOT || 'C:\\Program Files\\Epic Games\\UE_5.8';
const paks = build && path.join(build, 'Windows', 'Wildreach', 'Content', 'Paks');
if (!paks || !fs.existsSync(paks)) { console.log('usage: node Tools/cookcheck.mjs <package folder, e.g. C:\\Dev\\WildreachBuild11>'); process.exit(2); }

// Content roots: /Game, /Engine and every plugin with content (engine and project), mounted at /<plugin name>/.
const roots = new Set(['Game', 'Engine']);
const skipDirs = new Set(['Content', 'Source', 'Binaries', 'Intermediate', 'Resources', 'Config', 'Shaders', 'Saved']);
function plugins(dir, depth) {
	if (depth > 6 || !fs.existsSync(dir)) return;
	for (const e of fs.readdirSync(dir, { withFileTypes: true })) {
		if (e.isFile() && e.name.endsWith('.uplugin') && fs.existsSync(path.join(dir, 'Content'))) roots.add(e.name.slice(0, -'.uplugin'.length));
		else if (e.isDirectory() && !skipDirs.has(e.name)) plugins(path.join(dir, e.name), depth + 1);
	}
}
plugins(path.join(engine, 'Engine', 'Plugins'), 0);
plugins(path.join(root, 'Plugins'), 0);

// What the package holds, by package path: every .uasset/.umap in its containers (the project's Content as /Game/, the
// engine's as /Engine/, a plugin's Content as /<plugin>/).
const have = new Set();
const unrealPak = path.join(engine, 'Engine', 'Binaries', 'Win64', 'UnrealPak.exe');
const listed = /"\.\.\/\.\.\/\.\.\/([^"]+)\.(?:uasset|umap)"/g;
for (const f of fs.readdirSync(paks).filter((n) => n.endsWith('.utoc') && n !== 'global.utoc')) {
	const out = execFileSync(unrealPak, [path.join(paks, f), '-List'], { encoding: 'utf8', maxBuffer: 1 << 28 });
	for (const m of out.matchAll(listed)) {
		const rel = m[1];
		let g;
		if ((g = rel.match(/^Wildreach\/Content\/(.+)$/))) have.add('/Game/' + g[1]);
		else if ((g = rel.match(/^Engine\/Content\/(.+)$/))) have.add('/Engine/' + g[1]);
		else if ((g = rel.match(/\/Plugins\/(?:.+\/)?([^/]+)\/Content\/(.+)$/))) have.add('/' + g[1] + '/' + g[2]);
	}
}

const wanted = new Map(); // package path -> { where: first place that names it, whole: named as a full object path }
function note(p, where) {
	// "/Game/A/B.B" or "/Game/A/B" or "/Game/A/B.B_C" -> package "/Game/A/B"; folders ("/Game/A/") are not assets; only
	// content roots count (not "/Script/...", file paths or URLs).
	if (p.endsWith('/') || p.includes('%') || p.includes('*')) return;
	const pkg = p.split('.')[0].replace(/:.*$/, '');
	const g = pkg.match(/^\/([A-Za-z0-9_]+)\/[A-Za-z0-9_\-/ ]+$/);
	if (!g || !roots.has(g[1])) return;
	const whole = p.includes(".");
	if (!wanted.has(pkg)) wanted.set(pkg, { where, whole });
	else if (whole) wanted.get(pkg).whole = true;
}
function walk(dir, test, read) {
	for (const e of fs.readdirSync(dir, { withFileTypes: true })) {
		const p = path.join(dir, e.name);
		if (e.isDirectory()) { if (e.name !== 'Tests' && e.name !== 'node_modules') walk(p, test, read); }
		else if (test.test(e.name)) read(p, fs.readFileSync(p, 'utf8'));
	}
}
walk(path.join(root, 'Source', 'Wildreach'), /\.(cpp|h)$/, (file, text) => {
	for (const m of text.matchAll(/TEXT\("(\/[A-Za-z0-9_]+\/[^"]+)"\)/g)) note(m[1], path.relative(root, file));
});
walk(path.join(root, 'Data'), /\.json$/, (file, text) => {
	for (const m of text.matchAll(/"(\/[A-Za-z0-9_]+\/[^"]+)"/g)) note(m[1], path.relative(root, file));
});

// A name the code finishes itself (WRTreeKit's ".../T_EuropeanHornbeam_Tileable" + "_Albedo") counts when any package
// in the build starts with it and "_" (WRSkyDecor's "SM_EuropeanHornbeam_" brings its own); never a full object path
// ("/X/ABP_Face.ABP_Face_C" is not ABP_Face_PostProcess).
const haveList = [...have];
const inBuild = (pkg, w) => have.has(pkg) || (!w.whole && haveList.some((h) => h.startsWith(pkg.endsWith('_') ? pkg : pkg + '_')));
const missing = [...wanted].filter(([pkg, w]) => !inBuild(pkg, w)).sort((a, b) => a[0].localeCompare(b[0]));
console.log(`${have.size} packages in the build; ${wanted.size} named by code/data, ${wanted.size - missing.length} in it, ${missing.length} missing`);
for (const [pkg, w] of missing) console.log(`  MISSING ${pkg}   (named in ${w.where})`);
process.exit(missing.length ? 1 : 0);
