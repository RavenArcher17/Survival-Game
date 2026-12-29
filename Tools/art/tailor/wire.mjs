// Point the looks in Data/player_art.json at the tailored pieces: node wire.mjs [set,set...] (default: every set with files
// in <work>/out). A look's own text is rewritten; the rest of the file keeps its hand formatting.
import fs from 'fs';
const F = 'C:/Dev/Wildreach/Data/player_art.json', W = 'C:/Dev/WildreachArt/Tailor/out/', R = '/Game/Wildreach/Characters/Hero/Outfits/';
let s = fs.readFileSync(F, 'utf8'); const files = fs.readdirSync(W).filter(f => f.endsWith('.wrt')).map(f => f.match(/^(.+)_([MF])_(\w+)\.wrt$/));
const only = process.argv[2] ? process.argv[2].split(',') : [...new Set(files.map(m => m[1]))]; const cap = t => t[0].toUpperCase() + t.slice(1);
// Looks that are another set's cut in other colours (slot name -> fabric), and looks named differently from their cut.
const cloth = m => Object.fromEntries(Object.entries(m).map(([k, v]) => [k, `${R}Tailor/MI_${v}.MI_${v}`]));
const ALSO = {
  cinderhide: ['hidewear', { hide_soft: 'cinder_soft', hide_vest: 'cinder_vest', hide_boot: 'leather_scorch', hide_pelt: 'cinder_fur', hide_fur: 'cinder_fur' }],
  snowhide: ['hidewear', { hide_soft: 'snow_soft', hide_vest: 'snow_vest', hide_boot: 'leather_white', hide_pelt: 'fur_white', hide_fur: 'fur_white' }],
  townwear_b: ['townwork', { town_coat: 'town_coat_brown' }],
  townwear_c: ['townwear', { town_coat: 'town_coat_russet', town_hose: 'town_hose_grey', town_shirt: 'town_shirt_ochre' }],
  towngown: ['towngown', { town_coat: 'town_coat_green' }],
  towngown_b: ['towngown', { town_coat: 'town_coat_plum', town_wrap: 'town_wrap_red', town_apron: 'town_apron_linen' }],
};
const at = (k, from, ind) => s.indexOf(`\n${' '.repeat(ind)}"${k}": {`, from), looks = at('looks', 0, 2);
const jobs = [...only.filter(x => !ALSO[x]).map(x => [x, x, null]), ...Object.entries(ALSO).filter(([, a]) => only.includes(a[0])).map(([k, a]) => [k, ...a])];
for (const [look, set, mats] of jobs) {
  const i = at(look, looks, 4); if (i < 0) { if (!Object.values(ALSO).some(a => a[0] === set)) console.log('!! no look', look); continue; }
  const j = s.indexOf('\n    }', i) + 6, o = JSON.parse('{' + s.slice(i, j) + '}')[look], C = cap(set), has = (x, p) => files.some(m => m[1] === set && m[2] === x && m[3] === p);
  delete o.hem; for (const x of 'MF') { const h = fs.existsSync(`${W}${set}_${x}_hem.json`) && JSON.parse(fs.readFileSync(`${W}${set}_${x}_hem.json`, 'utf8')); if (h) (o.hem ??= {})[x.toLowerCase()] = [h.z, h.top, h.leg, h.crotch]; }
  delete o.materials; delete o._materials; delete o.shoes; o.meshes = {}; o.hide = {};
  for (const x of 'MF') {
    const m = {}; for (const p of ['Head', 'Chest', 'Hands', 'Legs']) if (has(x, p)) { const n = `SKM_${C}_${x}_${p}`; m[p] = `${R}${C}/${n}.${n}`; }
    for (const b of ['Lean', 'Athletic', 'Strong']) o.meshes[`${x}_${b}`] = m;
    const h = o.hide[x.toLowerCase()] = {}; for (const p of ['Chest', 'Hands', 'Legs']) if (has(x, p)) { const n = `T_Hide_${C}_${x}_${p}`; h[p] = `${R}Masks/${n}.${n}`; }
  }
  if (mats) o.materials = cloth(mats);
  if (has('M', 'Head')) o.hidesHair = true;
  s = s.slice(0, i) + `\n    "${look}": ` + JSON.stringify(o, null, 2).replace(/\[\s+([^\]]+?)\s+\]/g, (q, a) => `[${a.replace(/\s+/g, ' ')}]`).replace(/\n/g, '\n    ') + s.slice(j); console.log('wired', look);
}
JSON.parse(s); fs.writeFileSync(F, s);
