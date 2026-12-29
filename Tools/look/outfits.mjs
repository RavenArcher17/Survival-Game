// outfits.mjs <out.txt> <yaws> set...: a command list for look.ps1 that puts each set of armour on the survivor and
// photographs it from each yaw (20,200 = front and back). Up to 5 sets a run: the bag is full after that.
import fs from 'fs';
const [, , out, yaws, ...sets] = process.argv;
if (sets.length > 5) { console.error('5 sets a run at most: the bag fills up'); process.exit(1); }
const s = ['WRBotPause 1', 'waitready 90', '/god', '/unseen', '/time 10', '/weather clear', 'WRTuneSet artCam.sizes 2.5', 'WRTuneSet artCam.extra 0', 'WRTeleport -180900 82900', 'wait 14', 'wr.HidePeople 1'];
for (const q of sets) {
  if (q !== 'wraps') for (const p of ['head', 'armor', 'hands', 'legs']) s.push(`WRGive ${q}_${p} 1`, `WREquip ${q}_${p}`);
  s.push('wait 2.5'); for (const y of yaws.split(',')) s.push(`WRArtCam me ${y}`, 'wait 0.8', `WRShotSeq ${q}_${y} 1 0.1`, 'wait 0.4');
}
fs.writeFileSync(out, s.join('\n') + '\n');
