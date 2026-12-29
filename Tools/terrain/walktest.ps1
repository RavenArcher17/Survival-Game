# Walk test on L_Island: real character movement from spawns to the passes, and into the ridge wall.
# WalkA (north spawn) and WalkB (middle spawn) must reach their pass; WalkC walks east into the ridge
# wall, which must stop it. Ends early once every walker has arrived or got stuck.
# No creatures but bosses (no roaming packs, no map packs): this tests the ground, and a hunter that happens to catch a
# walker sends it back to a camp; a grazer on the line stops it.
param([int]$Seconds = 420)
$ue = 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe'
$project = (Resolve-Path (Join-Path $PSScriptRoot '..\..\Wildreach.uproject')).Path
$out = Join-Path $env:TEMP ("wildreach-walk-" + (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Force $out | Out-Null
# A fresh world each run, not just world.json: the portals it opened run to run were kept (portals.json, 44 of them by
# 12-07) and their escaped bosses roamed the middle spawn; one stood in WalkB's way.
Remove-Item (Join-Path (Split-Path $project) 'Saved\Worlds\walktest\*') -Recurse -Force -ErrorAction SilentlyContinue

# (WalkA goes over the pass and 530 m down the far side. Its old end, x 600 m, is 40 m past a small pingo that 0.8's Frost
# places put on the line (Data/island_places.json kit small_pingo at 560, -1296 m: a solid ice mound), so it stops 80 m short.)
# (WRCmd clearcreatures all: the creatures the map places itself go too, as the packs and the roamers are kept out; one
# fled a hunter onto WalkB's line and stood in its way, 12-08. Each walker asks: whichever comes in first clears the map.)
$walkers = @(
	@{ Name = 'WalkA_NorthPass'; Cmds = 'WRBotPause 1|WRTeleport -100400 -129600|wait 3|WRCmd clearcreatures all|wait 1|WRWalkTo 52000 -129600' },
	@{ Name = 'WalkB_MiddleSpawn'; Cmds = 'WRBotPause 1|WRTeleport -131200 -51600|wait 3|WRCmd clearcreatures all|wait 1|WRWalkTo -1300 -129600' },
	@{ Name = 'WalkC_RidgeWall'; Cmds = 'WRBotPause 1|WRTeleport -60000 0|wait 3|WRCmd clearcreatures all|wait 1|WRWalkTo 60000 0' }
)
$procs = @()
$procs += Start-Process $ue -ArgumentList "`"$project`" /Game/Maps/L_Island -server -wrtests -nullrhi -unattended -nosound -port=7800 -wrworld=walktest -wrstore=json -wrdefaultpreset=playtest -wrtune=wildlife.enabled:0,creature.mapSpawners:0,shrines.guards:0 -abslog=`"$out\server.log`"" -PassThru -WindowStyle Hidden
Start-Sleep -Seconds 30
foreach ($w in $walkers) {
	$procs += Start-Process $ue -ArgumentList "`"$project`" 127.0.0.1:7800?Path=fire?WRName=$($w.Name) -game -nullrhi -unattended -nosound -wrbot `"-ExecCmds=t.MaxFPS 60`" `"-wrbotcmds=$($w.Cmds)`" -abslog=`"$out\$($w.Name).log`"" -PassThru -WindowStyle Hidden
	Start-Sleep -Seconds 2
}
function Walk([string]$name) {
	$log = "$out\$name.log"
	if (Test-Path $log) { @(Select-String -Path $log -Pattern 'WALK ' | ForEach-Object { ($_.Line -replace '^.*LogWildreach: ', '').Trim() }) } else { @() }
}
function Finished([string]$name) { @(Walk $name | Where-Object { $_ -match '^WALK (arrived|stuck) ' }).Count -ge 1 }
$deadline = (Get-Date).AddSeconds($Seconds)
while ((Get-Date) -lt $deadline -and @($walkers | Where-Object { -not (Finished $_.Name) }).Count -gt 0) { Start-Sleep -Seconds 5 }
foreach ($p in $procs) { if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force } }
foreach ($w in $walkers) { "--- $($w.Name)"; Walk $w.Name }

# ---- results
$results = @()
function Check([string]$what, [bool]$ok, [string]$detail = '') { $script:results += [pscustomobject]@{ ok = $ok; what = $what; detail = $detail } }
# A walk's end is its "arrived" or "stuck" line (the "blocked by" lines after a stuck one name what stopped it).
function Last([string]$name) { Walk $name | Where-Object { $_ -match '^WALK (arrived|stuck) ' } | Select-Object -Last 1 }
function Blocker([string]$name) { (Walk $name | Where-Object { $_ -match '^WALK blocked ' } | Select-Object -Last 1) -replace '^WALK blocked \(\S+ cm\) by ', 'blocked by ' }
$tps = @(Select-String -Path "$out\server.log" -Pattern 'CMD .*: tp .*\(ground found\)' | ForEach-Object { $_.Line -replace '^.*LogWildreach: ', '' })
Check 'every spawn teleport finds the ground' ($tps.Count -eq $walkers.Count) "$($tps.Count) of $($walkers.Count)"
Check 'WalkA walks from the north spawn to the north pass' ((Last 'WalkA_NorthPass') -match '^WALK arrived ') ("{0} {1}" -f (Last 'WalkA_NorthPass'), (Blocker 'WalkA_NorthPass'))
Check 'WalkB walks from the middle spawn to the pass' ((Last 'WalkB_MiddleSpawn') -match '^WALK arrived ') ("{0} {1}" -f (Last 'WalkB_MiddleSpawn'), (Blocker 'WalkB_MiddleSpawn'))
$c = Last 'WalkC_RidgeWall'
Check 'the ridge wall stops WalkC well short of the far side' (@(Walk 'WalkC_RidgeWall' | Where-Object { $_ -match '^WALK arrived ' }).Count -eq 0 -and $c -match ', (\d+) m from target' -and [int]$Matches[1] -ge 500) $c
$logs = @("$out\server.log") + @($walkers | ForEach-Object { "$out\$($_.Name).log" } | Where-Object { Test-Path $_ })
$errors = @(Select-String -Path $logs -Pattern 'Error:|Ensure condition failed|Accessed None')
# The engine's Dataflow plugin logs a struct warning as an error on some starts: not the game's.
$errors = @($errors | Where-Object { $_.Line -notmatch 'FDataflowToolNodeSnapshot' })
Check 'no errors in the logs' ($errors.Count -eq 0) (($errors | Select-Object -First 3 | ForEach-Object { $_.Line.Trim() }) -join ' | ')

foreach ($r in $results) { "{0,-5} {1}{2}" -f $(if ($r.ok) { 'PASS' } else { 'FAIL' }), $r.what, $(if ($r.detail) { "  ($($r.detail))" } else { '' }) }
$failed = @($results | Where-Object { -not $_.ok }).Count
"{0} checks, {1} failed (logs: {2})" -f $results.Count, $failed, $out
if ($failed -gt 0) { exit 1 }
