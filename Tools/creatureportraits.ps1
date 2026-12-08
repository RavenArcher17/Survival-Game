# Art review: each creature alone on L_CreatureStage (grey 1 m checker floor), held still with its AI off, shot
# straight from the front and from its right side, then one picture per creature with both views stacked (phone-sized).
# Standalone game, so the camera always finds the creature it was asked for and the survivor stays hidden.
#   powershell -File Tools\creatureportraits.ps1 [-Out <dir>] [-Hour 10] [-Frame 2.2] [id1 id2 ...]
#   (no ids: every creature with art; -Frame: the camera's distance in model sizes for every one of them, wider for a
#   giant: the frame's fixed margin is a smaller share of a big model)
# -> <Out>\<nn>_<id>.png, the paths printed at the end. One run at a time machine-wide (shares uishots' lock).
# -Icons: the UI's portraits instead (the death screen's killer, banners: WRUIStyle::Portrait): one three-quarter view
# each, cut out by its custom-depth mask (WRArtMask), framed by its own outline and laid on a soft grey backdrop with a
# shadow, as the painted ones are, 256 x 256 -> <Out>\<id>.png; with -Install, copied to Data\UI\Portraits where a
# creature has none yet (a hand-made one is never replaced). -Missing: only the creatures with no portrait.
[CmdletBinding(PositionalBinding = $false)]
param([string]$Out = '', [double]$Hour = 10, [double]$Frame = 0, [switch]$Icons, [switch]$Install, [switch]$Missing, [switch]$Keep,
	[Parameter(ValueFromRemainingArguments = $true)][string[]]$Ids)
$lock = New-Object System.Threading.Mutex($false, 'Global\WildreachUIShots')
try { [void]$lock.WaitOne() } catch [System.Threading.AbandonedMutexException] { }
$env:UE_SKIP_UBT_SDK_SETUP = '1'
$ue = 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe'
$project = (Resolve-Path (Join-Path $PSScriptRoot '..\Wildreach.uproject')).Path
$root = Split-Path $project
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$logs = Join-Path $env:TEMP "wildreach-portraits-$stamp"
if (-not $Out) { $Out = Join-Path $logs 'portraits' }
New-Item -ItemType Directory -Force $logs, $Out | Out-Null
$Out = (Resolve-Path $Out).Path
$shotDir = Join-Path $root 'Saved\Screenshots\WindowsEditor'
$name = 'Portraits'

$data = Get-Content (Join-Path $root 'Data\creatures.json') -Raw | ConvertFrom-Json
if (-not $Ids -or $Ids.Count -eq 0) {
	$Ids = @($data.creatures | Where-Object { $_.mesh } | ForEach-Object { $_.id })
}
$portraits = Join-Path $root 'Data\UI\Portraits'
if ($Missing) { $Ids = @($Ids | Where-Object { -not (Test-Path (Join-Path $portraits "$_.png")) }) }
if ($Ids.Count -eq 0) { 'nothing to shoot'; $lock.ReleaseMutex(); exit 0 }
# The upright Mixamo bosses hunch, and the default frame cuts off their heads.
$Wide = @{ vulkarn = 2.2; grimjaw = 2.2; obsidian_warden = 2.2; hornwarden = 3.2
	# (12-08: their heads were cut off at the portrait's top, Frostbound Thurs's shoulder at its side too)
	ahrumet = 2.2; brannoch = 2.2; bodvildr = 2.2; hrimgerdr = 2.2; rime_witch = 2.2; frostbound_thurs = 2.5; old_tusker = 1.9
	null_warden = 2.2; echo_warden = 2.2; bridge_sentinel = 2.0; bell_ringer = 2.0; ossuary_lord = 2.0
	# (the Sailbell floats well over where its model's middle is: framed close, only its shadow was in the picture)
	sailbell = 3.5 }
$Sunk = @('sylvaroth', 'rodcrest', 'lanterntoad')
$Matte = @('sailbell')
$bosses = @($data.creatures | Where-Object { $_.archetype -eq 'boss' } | ForEach-Object { $_.id })
$prefix = "pt$($stamp -replace '-', '')_"
$cmds = @('WRBotPause 1', 'wait 1', 'WRHideMe 1', "WRHour $Hour", 'wait 3')
# (A first masked shot comes out with no mask, its alpha a copy of the red: a throwaway one first. 12-08: Nullwing, first
# in two runs, came out as the whole frame both times.)
if ($Icons) { $cmds += 'WRArtMask 1', "HighResShot 640x360 0 0 0 0 1 filename=${prefix}warmup", 'wait 1.5' }
# Where each one stands (away from the ramp, which runs along y < 0). Creatures share one spot, each removed before the
# next (the clear reaches 30 m round the hidden survivor). A boss raises arena walls that stay, so each boss gets its own
# spot, every one further toward +X: the front camera looks toward +X, so earlier walls stay behind it.
$bossX = -12000
# The stage's floor ends past x 18000: a 7th boss would stand over nothing (it hangs at the spawn height, all sky).
$bossCount = @($Ids | Where-Object { $bosses -contains $_ }).Count
if ($bossCount -gt 6) { throw "creatureportraits: $bossCount bosses in one run; the stage has room for 6 (run them in batches)" }
foreach ($id in $Ids) {
	$boss = $bosses -contains $id
	if ($boss) { $x = $bossX; $bossX += 6000 } else { $x = -18000 }
	$y = 8000
	# A boss takes a few seconds to rise into its arena before the camera can find it. HighResShot captures on the next
	# rendered frame: wait before moving the camera again.
	$settle = if ($boss) { 'wait 6' } else { 'wait 2.5' }
	# Any model that needs a wider frame: id = sizes (the art camera's distance in model sizes).
	$frame = if ($Frame -gt 0) { $Frame } elseif ($Wide.ContainsKey($id)) { $Wide[$id] } else { 1.5 }
	# A boss wakes when anyone alive comes within its aggro radius (up to 2500), hidden or not, and fights through the
	# shots: park the survivor well outside it, and bring it back for the clear (which reaches 30 m round it). Others park
	# past the HUD's 25 m nameplate range: a small creature's nameplate sits inside the frame (Glowmoth's did).
	# (Beside it, not behind: 27 m behind x -18000 was off the 400 m floor, and the hidden survivor fell into the void
	# for every creature, 12-08.)
	$park = if ($boss) { "$x $($y + 4500)" } else { "$x $($y + 2700)" }
	$cmds += 'WRHideMe 1', "WRTeleport $park", 'wait 0.8', "WRSpawnAt $id $x $y", 'wait 0.5', "WRCreatureFace $id 0", $settle, 'WRHideMe 1', "WRTuneSet artCam.sizes $frame"
	if ($Icons) {
		# (three-quarters from the front-left; the 6th number turns the mask on: the creature alone in the picture's alpha)
		# A see-through body draws nothing into the mask (custom depth takes only solid materials: Sailbell's glass float
		# came out with no mask): it's shot bare, and cut out by where the bare shot differs from the plate below.
		# A creature with parts sunk into the ground: the mask takes them in anyway (custom depth isn't hidden by the floor),
		# and Sylvaroth's roots, Rodcrest's tail and the Lanterntoad's sac came out as checker floor in their shapes (12-08).
		# A plate from the same camera with the creature not drawn, its shadow kept: where the two match, it's the floor.
		# The view is frozen for both (WRArtCamFix 2: Sylvaroth's root mass changed its size between them and the camera
		# reframed). (Then a throwaway masked shot: the next creature's mask must not be the first after an unmasked one.)
		$plated = $Sunk -contains $id -or $Matte -contains $id
		$cmds += "WRArtCam $id -35", $(if ($plated) { 'wait 2.5' } else { 'wait 1.5' })
		# (and the creature held still for both: Sylvaroth's idle moved its shadow and its foxfire pulsed on the floor between
		# them, and patches of floor stayed)
		if ($plated) { $cmds += 'WRArtCamFix 2', 'WRArtHold 1', 'wait 0.3' }
		$cmds += "HighResShot 1600x900 $(if ($Matte -contains $id) { '' } else { '0 0 0 0 1 ' })filename=$prefix${id}_icon", 'wait 1'
		if ($plated) {
			$cmds += 'WRArtGhost 1', 'wait 0.8', "HighResShot 1600x900 filename=$prefix${id}_plate", 'wait 1', 'WRArtGhost 0', 'WRArtHold 0', 'WRArtCamFix 0',
				"HighResShot 640x360 0 0 0 0 1 filename=${prefix}warm_$id", 'wait 1'
		}
	} else {
		$cmds += "WRArtCam $id 0", 'wait 1.2', "HighResShot 1600x900 filename=$prefix${id}_front", 'wait 1',
			"WRArtCam $id 90", 'wait 1.5', "HighResShot 1600x900 filename=$prefix${id}_side", 'wait 1'
	}
	$cmds += "WRTeleport $($x - 1200) $y", 'wait 0.3', 'WRClearCreatures', 'wait 0.5'
}
$cmds += 'wait 2'
# Tighter framing than the art camera's default; burrowers stay up out of the ground.
# (and a Gravehound doesn't lie down in the soil by day: the graveyard's night starts at 0 h)
# (a Raiju stays though there's no storm: it left in a flash before its picture)
$tune = 'artCam.sizes:1.5,artCam.extra:60,creature.burrowHide:0,graveyardLife.duskHour:0,creatureAI.raiju.leavesWithoutStorm:0'
$gameArgs = "`"$project`" /Game/Maps/L_CreatureStage?WRName=$name -game -windowed -ResX=1600 -ResY=900 -unattended -nosound -nosplash -wrbot " +
	"-wrworld=portraits -wrtune=$tune `"-ExecCmds=r.MotionBlurQuality 0`" `"-wrbotcmds=$($cmds -join '|')`" -abslog=`"$logs\game.log`""
# (Windows takes a command line of 32,767 characters at most: 117 creatures at once came to more, the game never
# started and every shot was missing, 12-08. About 30 creatures a run fit.)
if ($gameArgs.Length + $ue.Length -gt 32000) { $lock.ReleaseMutex(); throw "creatureportraits: $($Ids.Count) creatures make a $($gameArgs.Length)-character command line, over Windows' limit: run them in batches of 30 or so" }
$game = Start-Process $ue -ArgumentList $gameArgs -PassThru
"shooting $($Ids.Count) creatures - game pid $($game.Id), log $logs\game.log"
$last = Join-Path $shotDir "$prefix$($Ids[-1])_$(if (-not $Icons) { "side" } elseif ($Sunk -contains $Ids[-1] -or $Matte -contains $Ids[-1]) { "plate" } else { "icon" }).png"
$deadline = (Get-Date).AddSeconds(120 + 16 * $Ids.Count)
while ((Get-Date) -lt $deadline -and -not $game.HasExited -and -not (Test-Path $last)) { Start-Sleep -Seconds 3 }
Start-Sleep -Seconds 3
if (-not $game.HasExited) { Stop-Process -Id $game.Id -Force }
Start-Sleep -Seconds 2
Remove-Item (Join-Path $root 'Saved\Worlds\portraits\world.json'), (Join-Path $root "Saved\Worlds\portraits\players\$name.json") -ErrorAction SilentlyContinue

Add-Type -AssemblyName System.Drawing
if ($Icons) {
	# Each portrait: the creature cut out by the shot's alpha (its mask), a square round its outline with a little room,
	# on a grey backdrop lighter in the middle, a soft shadow at its feet, 256 x 256 as the hand-made ones.
	Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System; using System.Drawing; using System.Drawing.Drawing2D; using System.Drawing.Imaging; using System.Runtime.InteropServices;
public static class WRPortraitMaker {
	public static string Make(string src, string dst, int size, string plate, bool matte) {
		using (var img = new Bitmap(src)) {
			int w = img.Width, h = img.Height;
			var bits = img.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
			var px = new byte[w * h * 4];
			Marshal.Copy(bits.Scan0, px, 0, px.Length);
			img.UnlockBits(bits);
			// The plate (the same view without the creature drawn): a masked pixel that matches it is the floor in front of
			// a sunk part, not the creature.
			if (plate != null && System.IO.File.Exists(plate)) {
				using (var pl = new Bitmap(plate)) {
					if (pl.Width != w || pl.Height != h) return "the plate isn't the shot's size";
					var pb = pl.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
					var pp = new byte[w * h * 4];
					Marshal.Copy(pb.Scan0, pp, 0, pp.Length);
					pl.UnlockBits(pb);
					// Each pixel against the nearest-matching plate pixel within one either way (the two renders' edges, a
					// checker's lines, land a pixel apart), then averaged over its 3 x 3 so their noise leaves no speckles. Only
					// pixels of the mask count in the average: the masked shot paints the rest green (12-08: the sunk parts' rims
					// and Sylvaroth's checker lines stayed).
					var diff = new int[w * h];
					for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
						int i = y * w + x, best = int.MaxValue;
						if (px[i * 4 + 3] == 0 && !matte) continue;
						for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
							int nx = x + dx, ny = y + dy;
							if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
							int q = ny * w + nx;
							int d = Math.Abs(px[i * 4] - pp[q * 4]) + Math.Abs(px[i * 4 + 1] - pp[q * 4 + 1]) + Math.Abs(px[i * 4 + 2] - pp[q * 4 + 2]);
							if (d < best) best = d;
						}
						diff[i] = best;
					}
					var gone = new bool[w * h];
					for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
						int i = y * w + x;
						if (px[i * 4 + 3] == 0 && !matte) continue;
						int sum = 0, n = 0;
						for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
							int nx = x + dx, ny = y + dy;
							if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
							int q = ny * w + nx;
							if (px[q * 4 + 3] == 0 && !matte) continue;
							sum += diff[q]; n++;
						}
						gone[i] = n > 0 && sum < 30 * n;
					}
					// Crumbs: a kept pixel in a 9 x 9 that's mostly floor goes too (Sylvaroth's checker corners came through as a
					// grid of dots where his roots sink). Counted with summed-area tables.
					if (!matte) {
						var sg = new int[(w + 1) * (h + 1)];
						var sm = new int[(w + 1) * (h + 1)];
						for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
							int i = y * w + x, at = (y + 1) * (w + 1) + x + 1;
							sg[at] = (gone[i] ? 1 : 0) + sg[at - 1] + sg[at - (w + 1)] - sg[at - (w + 1) - 1];
							sm[at] = (px[i * 4 + 3] > 0 ? 1 : 0) + sm[at - 1] + sm[at - (w + 1)] - sm[at - (w + 1) - 1];
						}
						var crumb = new bool[w * h];
						for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
							int i = y * w + x;
							if (gone[i] || px[i * 4 + 3] == 0) continue;
							int ax = Math.Max(0, x - 4), ay = Math.Max(0, y - 4), bx = Math.Min(w, x + 5), by = Math.Min(h, y + 5);
							int g = sg[by * (w + 1) + bx] - sg[ay * (w + 1) + bx] - sg[by * (w + 1) + ax] + sg[ay * (w + 1) + ax];
							int mm = sm[by * (w + 1) + bx] - sm[ay * (w + 1) + bx] - sm[by * (w + 1) + ax] + sm[ay * (w + 1) + ax];
							crumb[i] = mm > 0 && g > mm * 0.6f;
						}
						for (int i = 0; i < w * h; i++) if (crumb[i]) gone[i] = true;
					}
					// (A matte: no mask to start from, the shot was bare; what differs from the plate is the creature.)
					for (int i = 0; i < w * h; i++) px[i * 4 + 3] = gone[i] ? (byte)0 : matte ? (byte)255 : px[i * 4 + 3];
				}
			}
			// The creature is the biggest patch of the mask; patches well clear of it go (a Glimmerfinch is a flock: the
			// lead bird and its flock round it, and the frame took in the whole flock, the lead bird small in the middle).
			var label = new int[w * h];
			var sizes = new System.Collections.Generic.List<int> { 0 };
			var boxes = new System.Collections.Generic.List<int[]> { null };
			var stack = new System.Collections.Generic.Stack<int>();
			for (int i = 0; i < w * h; i++) {
				if (label[i] != 0 || px[i * 4 + 3] < 128) continue;
				int id = sizes.Count, n = 0;
				var box = new int[] { w, h, -1, -1 };
				label[i] = id; stack.Push(i);
				while (stack.Count > 0) {
					int p = stack.Pop(), x = p % w, y = p / w; n++;
					if (x < box[0]) box[0] = x; if (y < box[1]) box[1] = y; if (x > box[2]) box[2] = x; if (y > box[3]) box[3] = y;
					for (int d = 0; d < 8; d++) {
						int nx = x + (d == 0 || d == 4 || d == 5 ? 1 : d == 1 || d == 6 || d == 7 ? -1 : 0);
						int ny = y + (d == 2 || d == 4 || d == 6 ? 1 : d == 3 || d == 5 || d == 7 ? -1 : 0);
						if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
						int q = ny * w + nx;
						if (label[q] == 0 && px[q * 4 + 3] >= 128) { label[q] = id; stack.Push(q); }
					}
				}
				sizes.Add(n); boxes.Add(box);
			}
			if (sizes.Count < 2) return "no mask";
			int main = 1;
			for (int c = 2; c < sizes.Count; c++) if (sizes[c] > sizes[main]) main = c;
			var mb = boxes[main];
			int pad = (int)(Math.Max(mb[2] - mb[0], mb[3] - mb[1]) * 0.15f);
			var keep = new bool[sizes.Count];
			for (int c = 1; c < sizes.Count; c++) {
				var b = boxes[c];
				keep[c] = b[2] >= mb[0] - pad && b[0] <= mb[2] + pad && b[3] >= mb[1] - pad && b[1] <= mb[3] + pad;
			}
			int x0 = w, y0 = h, x1 = -1, y1 = -1, solid = 0, dropped = 0;
			for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
				int i = y * w + x;
				if (px[i * 4 + 3] < 128) {
					// a soft edge pixel takes its nearest patch's verdict: off unless it touches a kept one
					bool near = false;
					for (int d = 0; d < 4 && !near; d++) {
						int nx = x + (d == 0 ? 1 : d == 1 ? -1 : 0), ny = y + (d == 2 ? 1 : d == 3 ? -1 : 0);
						if (nx >= 0 && ny >= 0 && nx < w && ny < h && keep[label[ny * w + nx]]) near = true;
					}
					if (!near) px[i * 4 + 3] = 0;
					continue;
				}
				if (!keep[label[i]]) { px[i * 4 + 3] = 0; dropped++; continue; }
				solid++;
				if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y;
			}
			if (solid > w * h * 0.9) return "mask covers the whole picture";
			// A mask that's a picture, not a shape (half its pixels neither in nor out): the mask wasn't ready for this shot.
			int soft = 0;
			for (int i = 0; i < w * h; i++) { byte a = px[i * 4 + 3]; if (a > 24 && a < 232) soft++; }
			if (soft > w * h * 0.25) return "the mask is soft all over (not ready when the shot was taken)";
			bits = img.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
			Marshal.Copy(px, 0, bits.Scan0, px.Length);
			img.UnlockBits(bits);
			float bw = x1 - x0 + 1, bh = y1 - y0 + 1;
			float side = Math.Max(bw, bh) * 1.2f;
			float cx = (x0 + x1) / 2f, cy = (y0 + y1) / 2f + side * 0.03f;
			var from = new RectangleF(cx - side / 2f, cy - side / 2f, side, side);
			float k = size / side;
			using (var pic = new Bitmap(size, size, PixelFormat.Format32bppArgb))
			using (var g = Graphics.FromImage(pic)) {
				g.SmoothingMode = SmoothingMode.AntiAlias; g.InterpolationMode = InterpolationMode.HighQualityBicubic; g.PixelOffsetMode = PixelOffsetMode.HighQuality;
				g.Clear(Color.FromArgb(58, 58, 60));
				using (var path = new GraphicsPath()) {
					path.AddEllipse(-size * 0.35f, -size * 0.45f, size * 1.7f, size * 1.7f);
					using (var b = new PathGradientBrush(path)) {
						b.CenterPoint = new PointF(size * 0.5f, size * 0.42f);
						b.CenterColor = Color.FromArgb(150, 150, 152);
						b.SurroundColors = new[] { Color.FromArgb(58, 58, 60) };
						g.FillRectangle(b, 0, 0, size, size);
					}
				}
				float feet = (y1 - from.Y) * k, sw = bw * k * 0.85f, sh = Math.Max(6f, sw * 0.16f);
				using (var path = new GraphicsPath()) {
					path.AddEllipse(size / 2f - sw / 2f + (cx - (from.X + side / 2f)) * k, feet - sh * 0.6f, sw, sh);
					using (var b = new PathGradientBrush(path)) {
						b.CenterColor = Color.FromArgb(120, 0, 0, 0);
						b.SurroundColors = new[] { Color.FromArgb(0, 0, 0, 0) };
						g.FillPath(b, path);
					}
				}
				g.DrawImage(img, new RectangleF(0, 0, size, size), from, GraphicsUnit.Pixel);
				pic.Save(dst, ImageFormat.Png);
			}
		}
		return null;
	}
}
'@
	$made = @()
	foreach ($id in $Ids) {
		$src = Join-Path $shotDir "$prefix${id}_icon.png"
		if (-not (Test-Path $src)) { "missing shot for $id"; continue }
		$file = Join-Path $Out "$id.png"
		$plate = Join-Path $shotDir "$prefix${id}_plate.png"
		$err = [WRPortraitMaker]::Make($src, $file, 256, $(if (Test-Path $plate) { $plate } else { $null }), ($Matte -contains $id -and (Test-Path $plate)))
		if ($err) { "$id`: $err"; continue }
		$made += $file
		if ($Install -and -not (Test-Path (Join-Path $portraits "$id.png"))) { Copy-Item $file (Join-Path $portraits "$id.png") }
	}
	if (-not $Keep) { Remove-Item (Join-Path $shotDir "$prefix*.png") -ErrorAction SilentlyContinue }   # -Keep: the raw shots stay (a mask to look at)
	"$($made.Count) of $($Ids.Count) portraits in $Out$(if ($Install) { ' (new ones copied to Data\UI\Portraits)' })"
	$lock.ReleaseMutex()
	exit 0
}
# One picture per creature: its name, the front view, then the side view.
$W = 1200; $H = 675; $bar = 64
$font = New-Object System.Drawing.Font 'Segoe UI', 26, ([System.Drawing.FontStyle]::Bold)
$small = New-Object System.Drawing.Font 'Segoe UI', 20
$made = @()
for ($i = 0; $i -lt $Ids.Count; $i++) {
	$id = $Ids[$i]
	$views = @('front', 'side') | ForEach-Object { Join-Path $shotDir "$prefix${id}_$_.png" }
	if (-not ((Test-Path $views[0]) -and (Test-Path $views[1]))) { "missing shots for $id"; continue }
	$pic = New-Object System.Drawing.Bitmap $W, ($bar + 2 * $H)
	$g = [System.Drawing.Graphics]::FromImage($pic)
	$g.InterpolationMode = 'HighQualityBicubic'
	$g.Clear([System.Drawing.Color]::FromArgb(18, 18, 18))
	$g.DrawString(('{0}. {1}' -f ($i + 1), $id), $font, [System.Drawing.Brushes]::White, 14, 10)
	for ($k = 0; $k -lt 2; $k++) {
		$img = [System.Drawing.Image]::FromFile($views[$k])
		$cw = $img.Width; $ch = [int]($cw * $H / $W)
		$src = New-Object System.Drawing.Rectangle ([int](($img.Width - $cw) / 2)), ([int](($img.Height - $ch) * 0.55)), $cw, $ch
		$dst = New-Object System.Drawing.Rectangle 0, ($bar + $k * $H), $W, $H
		$g.DrawImage($img, $dst, $src, [System.Drawing.GraphicsUnit]::Pixel)
		$g.FillRectangle((New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(150, 0, 0, 0))), 0, ($bar + $k * $H), 110, 40)
		$g.DrawString(@('Front', 'Side')[$k], $small, [System.Drawing.Brushes]::Yellow, 10, ($bar + $k * $H + 4))
		$img.Dispose()
	}
	$file = Join-Path $Out ('{0:D2}_{1}.png' -f ($i + 1), $id)
	$pic.Save($file, [System.Drawing.Imaging.ImageFormat]::Png)
	$g.Dispose(); $pic.Dispose()
	$made += $file
}
if (-not $Keep) { Remove-Item (Join-Path $shotDir "$prefix*.png") -ErrorAction SilentlyContinue }   # -Keep: the raw shots stay (a mask to look at)
$made
"$($made.Count) of $($Ids.Count) creatures in $Out"
