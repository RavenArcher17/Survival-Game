// view.mjs <out.txt> <hour> name:x,y,eye,tx,ty,up ... : a command list for look.ps1. Each picture: the camera `eye` metres over
// the ground at x,y (metres on the map), looking at the point `up` metres over the ground at tx,ty.
//   node Tools/look/view.mjs Saved/v.txt 10 wall:-500,-3500,8,480,-3300,170 && powershell Tools\look\look.ps1 -Tag v -File Saved\v.txt
import fs from 'fs'; import zlib from 'zlib';
const [, , out, hour, ...views] = process.argv, N = 3301;
const raw = zlib.inflateSync(fs.readFileSync(new URL('../../Data/lands/island_ground.bin', import.meta.url))), H = new Uint16Array(raw.buffer.slice(raw.byteOffset, raw.byteOffset + N * N * 2));
const ground = (x, y) => (H[Math.round((y + 6600) / 4) * N + Math.round((x + 6600) / 4)] - 32768) / 16, deg = 180 / Math.PI;
const s = ['WRBotPause 1', 'waitready 90', '/god', '/unseen', `/time ${hour}`, '/weather clear']; let at = '';
for (const v of views) {
  const [name, c] = v.split(':'), [x, y, eye, tx, ty, up] = c.split(',').map(Number), z = ground(x, y) + eye, tz = ground(tx, ty) + up, here = `${Math.round(x / 300)},${Math.round(y / 300)}`;
  if (at !== here) { s.push(`WRTeleport ${x * 100} ${y * 100}`, 'wait 14'); at = here; }      // (the ground, plants and places near there come in)
  s.push(`wr.Cam ${x * 100} ${y * 100} ${Math.round(z * 100)} ${(Math.atan2(ty - y, tx - x) * deg).toFixed(1)} ${(Math.atan2(tz - z, Math.hypot(tx - x, ty - y)) * deg).toFixed(1)}`, 'wait 3', `WRShotSeq ${name} 1 0.1`, 'wait 0.5');
  console.log(`${name}: ground ${ground(x, y).toFixed(0)} m, target ground ${ground(tx, ty).toFixed(0)} m`);
}
fs.writeFileSync(out, s.join('\n') + '\n');
