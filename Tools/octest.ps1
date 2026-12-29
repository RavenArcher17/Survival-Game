# The Ocean shore in play (round island slice 10): a dedicated server on L_Wildreach and a rendered walker. The walker
# walks the Ocean road from its middle camp up Saltgate's valley, through the gap in the Spine and down the Saltgate
# Vale to the crossroads, goes into the Saltkin Mine through its adit, climbs onto the Pound's wall walk, dives to the
# Kelp Cathedral and the Whale Fall, and measures the frame rate at the middle camp and over the reef. The points come
# from the land's own data (Tools/terrain/octest_points.mjs).
# Checks: every walk arrives, the mine walk ends on its floor, each dive swims at its depth (not lifted out), the frame
# times, no errors in the logs.
#   octest.ps1 [-Port 7887]
param([int]$Port = 7887)
$env:UE_SKIP_UBT_SDK_SETUP = '1'
$lock = New-Object System.Threading.Mutex($false, 'Global\WildreachUIShots')
try { [void]$lock.WaitOne() } catch [System.Threading.AbandonedMutexException] { }
$ue = 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe'
$project = (Resolve-Path (Join-Path $PSScriptRoot '..\Wildreach.uproject')).Path
$root = Split-Path $project
$logs = Join-Path $env:TEMP ('wildreach-oc-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Force $logs | Out-Null
$db = Join-Path $root 'Saved\Worlds\octest'
Remove-Item (Join-Path $db 'players\Walker.json') -ErrorAction SilentlyContinue
Remove-Item (Join-Path $db 'world.json') -ErrorAction SilentlyContinue

$plan = node (Join-Path $PSScriptRoot 'terrain\octest_points.mjs') | ConvertFrom-Json
$cmds = @('WRBotPause 1', 'WRFlow quiet on', 'WRFlow hints off', 'wait 20', 'WRHour 12', 'WRCmd weather ocean clear', 'stat unit', 'wait 2')
$i = 0
foreach ($w in $plan.walks) {
	$cmds += @("WRSay oc-walk-$i", "WRTeleport $($w.start)", 'wait 15', 'WRCmd heal')
	foreach ($p in $w.pts) { $cmds += @("WRWalkTo $p", 'waitwalk 45') }
	$i++
}
# The dives: dropped in a few metres over the floor, a while to settle, then the dive's state logged.
$k = 0
foreach ($d in $plan.dives) { $cmds += @("WRSay oc-dive-$k", "WRCmd tp $($d.at) $($d.dropCm)", 'wait 10', 'WRCmd heal', "wr.Dive dive$k", 'wait 2'); $k++ }
# The frame rate at the middle camp looking up at the Spine, and over the reef from the Bell Tower (octest_points.mjs).
$cmds += @('WRSay oc-frames')
foreach ($f in $plan.frames) { $cmds += @("WRTeleport $($f.at)", 'wait 15', "WRLook $($f.look)", 'wait 3', 'wr.FrameStats 6', 'wait 8') }
$cmds += @('WRSay oc-done', 'wait 3')

$s = Start-Process $ue -ArgumentList "`"$project`" /Game/Maps/L_Wildreach -server -wrtests -nullrhi -unattended -nosound -port=$Port -wrworld=octest -wrstore=json -wrdefaultpreset=playtest -abslog=`"$logs\server.log`"" -PassThru
Start-Sleep -Seconds 30
$w = Start-Process $ue -ArgumentList "`"$project`" 127.0.0.1:${Port}?Path=fire?WRName=Walker -game -windowed -ResX=1600 -ResY=900 -unattended -nosound -wrbot `"-ExecCmds=t.MaxFPS 0`" `"-wrbotcmds=$($cmds -join '|')`" -abslog=`"$logs\walker.log`"" -PassThru
$deadline = (Get-Date).AddSeconds(2700)
while ((Get-Date) -lt $deadline -and -not $w.HasExited) {
	Start-Sleep -Seconds 5
	if (Select-String -Path "$logs\walker.log" -Pattern 'chat Walker: oc-done' -Quiet -ErrorAction SilentlyContinue) { Start-Sleep -Seconds 4; break }
}
foreach ($p in $w, $s) { if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force } }
Start-Sleep -Seconds 2

$fail = 0
function Check([string]$what, [bool]$ok, [string]$detail) { if ($ok) { "  ok    $what  ($detail)" } else { "  FAIL  $what  ($detail)"; $script:fail++ } }
# Each walk's WALK lines, between its marker and the next.
$lines = @(Get-Content "$logs\walker.log" -ErrorAction SilentlyContinue | Where-Object { $_ -match 'chat Walker: oc-|WALK (arrived|stuck)' })
for ($k = 0; $k -lt $plan.walks.Count; $k++) {
	$walk = $plan.walks[$k]
	$from = [array]::FindIndex([string[]]$lines, [Predicate[string]] { param($l) $l -match "chat Walker: oc-walk-$k\b" })
	$mine = @()
	if ($from -ge 0) { for ($n = $from + 1; $n -lt $lines.Count -and $lines[$n] -notmatch 'chat Walker: oc-'; $n++) { $mine += $lines[$n] } }
	$arrived = @($mine | Where-Object { $_ -match 'WALK arrived' }).Count
	$stuck = @($mine | Where-Object { $_ -match 'WALK stuck' } | Select-Object -First 1)
	$detail = "{0} of {1} arrived{2}" -f $arrived, $walk.pts.Count, $(if ($stuck.Count) { '; ' + ($stuck[0] -replace '.*WALK ', '') } else { '' })
	if ($walk.floorCm -ne $null -and $mine.Count -and $mine[-1] -match 'Z=([-\d.]+)') {
		$z = [double]$Matches[1]
		# (the body's middle stands ~0.9 m over the floor; the ground over a cave is metres higher)
		$under = [math]::Abs($z - ([double]$walk.floorCm + 90)) -lt 350
		$detail += ("; ends at {0:N0} cm, its floor {1} cm" -f $z, $walk.floorCm)
		Check $walk.name (($arrived -eq $walk.pts.Count) -and $under) $detail
	} else {
		Check $walk.name ($arrived -eq $walk.pts.Count) $detail
	}
}
foreach ($k in 0..($plan.dives.Count - 1)) {
	$d = $plan.dives[$k]
	$line = @(Select-String -Path "$logs\walker.log" -Pattern "DIVE \[dive$k\]" | Select-Object -First 1)
	$ok = $false; $detail = 'no dive logged'
	if ($line.Count -and $line[0].Line -match 'Z=([-\d.]+)\).*mode (\w+).*head-water (\S+)') {
		$z = [double]$Matches[1]; $mode = $Matches[2]; $head = $Matches[3]
		$ok = ($mode -eq 'Swimming') -and ($head -ne 'none') -and ($z -lt [double]$d.floorCm + 1200)
		$detail = "{0} at {1:N0} cm, its floor {2} cm, head in {3}" -f $mode, $z, $d.floorCm, $head
	}
	Check "dives to $($d.name)" $ok $detail
}
$frames = @(Select-String -Path "$logs\walker.log" -Pattern 'LogWildreach: FRAMESTATS' | ForEach-Object { $_.Line -replace '.*FRAMESTATS ', '' })
Check 'frame times measured at the middle camp and over the reef' ($frames.Count -ge 2) ($frames -join ' | ')
$errors = @(Select-String -Path "$logs\server.log", "$logs\walker.log" -Pattern 'Error:|Ensure condition failed|Accessed None' -ErrorAction SilentlyContinue |
	Where-Object { $_.Line -notmatch 'FDataflowToolNodeSnapshot|UnifiedErrorTest|Error test|Error with|FError that' } | Select-Object -First 5)
Check 'no errors in the logs' ($errors.Count -eq 0) $(if ($errors.Count) { ($errors | ForEach-Object { $_.Line.Trim() }) -join ' | ' } else { 'none' })
"{0} failed (logs: {1})" -f $fail, $logs
$lock.ReleaseMutex()
exit $fail
