# Foot slide test: every creature walked and run on the creature stage, how fast its planted foot (the lowest) moves
# over the ground while the body goes (wr.AnimFootSlide). Feet that keep up with the ground read near 0; feet that skate
# read as a good part of the body's speed. One game per batch (the command line holds about 30 creatures), each
# creature on the stage alone; bosses in their own runs, 6 at most a game (each raises arena walls that stay).
#   footslide.ps1 [-Ids glasstail,nullwing] [-Bosses] [-Out <file.csv>] [-FeetLog]
# (no ids: every creature with art, bosses left out unless -Bosses; -Bosses with no ids: every boss; -FeetLog: the
# feet's ground every half second in the game logs too, wr.CreatureFeetLog)
# Writes a table: id, set, the body's speed, the planted foot's slide, slide / speed; the worst first.
param([string[]]$Ids = @(), [switch]$Bosses, [string]$Out = '', [int]$Batch = 28, [switch]$FeetLog, [string]$Tune = '')
$ErrorActionPreference = 'Stop'
$env:UE_SKIP_UBT_SDK_SETUP = '1'
$ue = 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe'
$project = (Resolve-Path (Join-Path $PSScriptRoot '..\Wildreach.uproject')).Path
$root = Split-Path $project
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$logs = Join-Path $env:TEMP "wildreach-footslide-$stamp"
New-Item -ItemType Directory -Force $logs | Out-Null
if (-not $Out) { $Out = Join-Path $logs 'footslide.csv' }
$name = 'Slider'

$data = Get-Content (Join-Path $root 'Data\creatures.json') -Raw | ConvertFrom-Json
$bossIds = @($data.creatures | Where-Object { $_.archetype -eq 'boss' } | ForEach-Object { $_.id })
if ($Ids.Count -eq 1 -and $Ids[0] -match ',') { $Ids = $Ids[0] -split ',' }
if ($Ids.Count -eq 0) {
	$Ids = @($data.creatures | Where-Object { $_.mesh -and $_.archetype -ne 'dummy' -and (($_.archetype -eq 'boss') -eq [bool]$Bosses) } | ForEach-Object { $_.id })
}
# Bosses 6 a game (the stage's floor ends past x 18000), the rest $Batch a game.
$groups = @(); $cur = @(); $curBosses = 0
foreach ($id in $Ids) {
	$isBoss = $bossIds -contains $id
	if ($cur.Count -ge $Batch -or ($isBoss -and $curBosses -ge 6)) { $groups += , $cur; $cur = @(); $curBosses = 0 }
	$cur += $id; if ($isBoss) { $curBosses++ }
}
if ($cur.Count) { $groups += , $cur }

# Every creature up and about on the stage: burrowers out of the ground, a Gravehound not lying in the soil by day, a
# Raiju staying without a storm (each went unmeasured, 12-08).
# (-Tune adds more, e.g. anim.autoReverse:0; PowerShell's names ignore case, so the game's is $gameTune)
$gameTune = 'creature.burrowHide:0,graveyardLife.duskHour:0,creatureAI.raiju.leavesWithoutStorm:0,skyLife.sailbell.takeIn:0' + $(if ($Tune) { ",$Tune" } else { '' })
$rows = @()
$g = 0
foreach ($group in $groups) {
	$g++
	$cmds = @('WRBotPause 1', 'wr.AnimFootSlide 1', 'wait 1', 'WRHideMe 1', 'WRHour 10', 'wait 3')
	if ($FeetLog) { $cmds = @('wr.CreatureFeetLog 1') + $cmds }
	# (The stage's floor is 400 m square, x and y -20000 .. 20000.)
	$bossX = -15000
	foreach ($id in $group) {
		$boss = $bossIds -contains $id
		# Others start far back on the stage and have 60 m ahead of them; a boss gets its own spot (its walls stay), a
		# shorter walk and run (its arena's walls are 20-odd metres out; the 6th ends 16 m short of the floor's edge), and
		# the survivor parked to the side, outside its aggro, on the floor.
		if ($boss) { $x = $bossX; $bossX += 6000 } else { $x = -18000 }
		$y = 8000
		$park = if ($boss) { "$x $($y + 4500)" } else { "$x $($y + 2700)" }
		$walk = if ($boss) { 4 } else { 6 }
		$run = if ($boss) { 3 } else { 4.5 }
		$settle = if ($boss) { 'wait 6' } else { 'wait 2.5' }
		# The art camera rides beside it: a body off screen doesn't update its pose, its feet ride along with it, and every
		# walk read as sliding at the body's own speed (12-08).
		$cmds += "WRTeleport $park", 'wait 0.8', "WRSpawnAt $id $x $y", 'wait 0.5', "WRCreatureFace $id 0", "WRArtCam $id 90", $settle,
			"WRCreatureDrive $id 0 $walk 0.4", "wait $($walk + 0.2)", "WRCreatureDrive $id 0 $run 1.0", "wait $($run + 0.4)",
			'WRCmd clearcreatures all', 'wait 0.8'
	}
	$cmds += 'wait 1', 'WRCmd clearcreatures all', 'wait 1'
	$log = Join-Path $logs "game$g.log"
	$gameArgs = "`"$project`" /Game/Maps/L_CreatureStage?WRName=$name -game -windowed -ResX=960 -ResY=540 -unattended -nosound -nosplash -wrbot " +
		"-wrworld=footslide -wrtune=$gameTune `"-ExecCmds=r.MotionBlurQuality 0`" `"-wrbotcmds=$($cmds -join '|')`" -abslog=`"$log`""
	if ($gameArgs.Length + $ue.Length -gt 32000) { throw "footslide: batch $g makes a $($gameArgs.Length)-character command line, over Windows' limit: use a smaller -Batch" }
	$lock = New-Object System.Threading.Mutex($false, 'Global\WildreachUIShots')
	try { [void]$lock.WaitOne() } catch [System.Threading.AbandonedMutexException] { }
	try {
		Remove-Item (Join-Path $root "Saved\Worlds\footslide") -Recurse -ErrorAction SilentlyContinue
		$game = Start-Process $ue -ArgumentList $gameArgs -PassThru
		"batch ${g}/$($groups.Count): $($group.Count) creatures - game pid $($game.Id), log $log"
		$secs = ($group | ForEach-Object { if ($bossIds -contains $_) { 22 } else { 20 } } | Measure-Object -Sum).Sum
		$deadline = (Get-Date).AddSeconds(150 + $secs * 1.5)
		$lastId = $group[-1]
		while ((Get-Date) -lt $deadline -and -not $game.HasExited) {
			Start-Sleep -Seconds 4
			# Done once the last creature has been cleared away (its spawn, then a clear after it).
			if (Test-Path $log) {
				$text = Get-Content $log -Raw -ErrorAction SilentlyContinue
				$at = $text.LastIndexOf("spawnat $lastId ")
				if ($at -ge 0 -and $text.IndexOf('clearcreatures all', $at) -ge 0 -and ([regex]::Matches($text.Substring($at), 'clearcreatures all')).Count -ge 2) { Start-Sleep -Seconds 2; break }
			}
		}
		if (-not $game.HasExited) { Stop-Process -Id $game.Id -Force }
		Start-Sleep -Seconds 2
		Remove-Item (Join-Path $root "Saved\Worlds\footslide") -Recurse -ErrorAction SilentlyContinue
	} finally { $lock.ReleaseMutex(); $lock.Dispose() }

	# Which actor each id spawned as, then its FOOTSLIDE lines (one per 2 s of moving, the set it played).
	$actorOf = @{}
	foreach ($m in (Select-String -Path $log -Pattern 'CMD .*: spawnat (\S+) \S+ \S+ -> (\S+) at' -ErrorAction SilentlyContinue)) {
		$actorOf[$m.Matches[0].Groups[2].Value] = $m.Matches[0].Groups[1].Value
	}
	foreach ($m in (Select-String -Path $log -Pattern 'FOOTSLIDE (\S+) set (\S+) moving (\d+) cm/s: planted foot slides (\d+) cm/s \(median of (\d+)\)(?:, clips at rate ([\d.]+))?' -ErrorAction SilentlyContinue)) {
		$gr = $m.Matches[0].Groups
		$id = $actorOf[$gr[1].Value]
		if (-not $id) { continue }
		$speed = [double]$gr[3].Value; $slide = [double]$gr[4].Value
		$rows += [pscustomobject]@{ id = $id; set = $gr[2].Value; speed = $speed; slide = $slide; ratio = [Math]::Round($slide / [Math]::Max(1, $speed), 2); samples = [int]$gr[5].Value; rate = $(if ($gr[6].Success) { [double]$gr[6].Value } else { $null }) }
	}
	$missing = @($group | Where-Object { -not $actorOf.ContainsValue($_) })
	if ($missing.Count) { "  never spawned: $($missing -join ', ')" }
}
$rows | Sort-Object ratio -Descending | Export-Csv $Out -NoTypeInformation
$measured = @($rows | ForEach-Object { $_.id } | Select-Object -Unique)
$none = @($Ids | Where-Object { $measured -notcontains $_ })
"$($rows.Count) measurements of $($measured.Count) creatures -> $Out"
if ($none.Count) { "no measurement (never moved over 50 cm/s on the ground, or never spawned): $($none -join ', ')" }
"worst (slide / speed):"
$rows | Sort-Object ratio -Descending | Select-Object -First 25 | Format-Table -AutoSize | Out-String
