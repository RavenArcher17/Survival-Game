# The Ancient forest and the Swamp in play (round island slices 4-5): a dedicated server on L_Wildreach and a rendered
# walker. The walker climbs down the Sinkroot's spiral ledge to its floor, crosses to its deep chamber and crawls the
# squeeze up into the Hollow Root's Iron Seam (one network); goes in at the Hollow Root's door down to the Root Hall;
# walks into the Alder Grotto by the Great Falls and down to its hall; walks the swamp's coast causeway and its bone
# causeway; and measures the frame rate in the old growth and on the swamp's boardwalks. The walks' points come from
# the land's own data (Tools/terrain/wildtest_points.mjs), so a regenerated cave or causeway is walked as it is now.
# Checks: every walk arrives, each underground walk ends on its cave's floor (not on the ground over it), the frame
# times, no errors in the logs.
#   wildtest.ps1 [-Port 7882]
param([int]$Port = 7882)
$env:UE_SKIP_UBT_SDK_SETUP = '1'
$lock = New-Object System.Threading.Mutex($false, 'Global\WildreachUIShots')
try { [void]$lock.WaitOne() } catch [System.Threading.AbandonedMutexException] { }
$ue = 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe'
$project = (Resolve-Path (Join-Path $PSScriptRoot '..\Wildreach.uproject')).Path
$root = Split-Path $project
$logs = Join-Path $env:TEMP ('wildreach-wild-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Force $logs | Out-Null
$db = Join-Path $root 'Saved\Worlds\wildtest'
Remove-Item (Join-Path $db 'players\Walker.json') -ErrorAction SilentlyContinue
Remove-Item (Join-Path $db 'world.json') -ErrorAction SilentlyContinue

$plan = node (Join-Path $PSScriptRoot 'terrain\wildtest_points.mjs') | ConvertFrom-Json
# (WRCmd unhurt: the walker takes no harm and nothing hunts it; the creatures live on the round island now and a
# Rootcoil killed it at the forest's second walk, 12-07, the rest walking on from the Volcanic camp it woke at.)
$cmds = @('WRBotPause 1', 'WRFlow quiet on', 'WRFlow hints off', 'wait 20', 'WRCmd unhurt', 'WRHour 12', 'WRCmd weather forest clear', 'WRCmd weather swamp clear', 'stat unit', 'wait 2')
$i = 0
foreach ($w in $plan.walks) {
	# (a start with a height drops from there: "tp x y z", under a Sky island)
	$tp = if (("$($w.start)" -split ' ').Count -ge 3) { "WRCmd tp $($w.start)" } else { "WRTeleport $($w.start)" }
	$cmds += @("WRSay wild-walk-$i", $tp, 'wait 15', 'WRCmd heal')
	foreach ($p in $w.pts) { $cmds += @("WRWalkTo $p", 'waitwalk 45') }
	$i++
}
# The frame rate in the old growth (on its road) and on the swamp's boardwalks.
$cmds += @('WRSay wild-frames', 'WRTeleport 278600 -334700', 'wait 15', 'WRLook 94 0', 'wait 3', 'wr.FrameStats 6', 'wait 8',
	'WRTeleport 295000 215000', 'wait 15', 'WRLook 45 -3', 'wait 3', 'wr.FrameStats 6', 'wait 8', 'WRSay wild-done', 'wait 3')

$s = Start-Process $ue -ArgumentList "`"$project`" /Game/Maps/L_Wildreach -server -wrtests -nullrhi -unattended -nosound -port=$Port -wrworld=wildtest -wrstore=json -wrdefaultpreset=playtest -abslog=`"$logs\server.log`"" -PassThru
Start-Sleep -Seconds 30
$w = Start-Process $ue -ArgumentList "`"$project`" 127.0.0.1:${Port}?Path=fire?WRName=Walker -game -windowed -ResX=1600 -ResY=900 -unattended -nosound -wrbot `"-ExecCmds=t.MaxFPS 0`" `"-wrbotcmds=$($cmds -join '|')`" -abslog=`"$logs\walker.log`"" -PassThru
$deadline = (Get-Date).AddSeconds(1500)
while ((Get-Date) -lt $deadline -and -not $w.HasExited) {
	Start-Sleep -Seconds 5
	if (Select-String -Path "$logs\walker.log" -Pattern 'chat Walker: wild-done' -Quiet -ErrorAction SilentlyContinue) { Start-Sleep -Seconds 4; break }
}
foreach ($p in $w, $s) { if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force } }
Start-Sleep -Seconds 2

$fail = 0
function Check([string]$what, [bool]$ok, [string]$detail) { if ($ok) { "  ok    $what  ($detail)" } else { "  FAIL  $what  ($detail)"; $script:fail++ } }
# Each walk's WALK lines, between its marker and the next.
$lines = @(Get-Content "$logs\walker.log" -ErrorAction SilentlyContinue | Where-Object { $_ -match 'chat Walker: wild-|WALK (arrived|stuck)' })
for ($k = 0; $k -lt $plan.walks.Count; $k++) {
	$walk = $plan.walks[$k]
	$from = [array]::FindIndex([string[]]$lines, [Predicate[string]] { param($l) $l -match "chat Walker: wild-walk-$k\b" })
	$mine = @()
	if ($from -ge 0) { for ($n = $from + 1; $n -lt $lines.Count -and $lines[$n] -notmatch 'chat Walker: wild-'; $n++) { $mine += $lines[$n] } }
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
$frames = @(Select-String -Path "$logs\walker.log" -Pattern 'LogWildreach: FRAMESTATS' | ForEach-Object { $_.Line -replace '.*FRAMESTATS ', '' })
Check 'frame times measured in the old growth and on the boardwalks' ($frames.Count -ge 2) ($frames -join ' | ')
$errors = @(Select-String -Path "$logs\server.log", "$logs\walker.log" -Pattern 'Error:|Ensure condition failed|Accessed None' -ErrorAction SilentlyContinue |
	Where-Object { $_.Line -notmatch 'FDataflowToolNodeSnapshot|UnifiedErrorTest|Error test|Error with|FError that' } | Select-Object -First 5)
Check 'no errors in the logs' ($errors.Count -eq 0) $(if ($errors.Count) { ($errors | ForEach-Object { $_.Line.Trim() }) -join ' | ' } else { 'none' })
"{0} failed (logs: {1})" -f $fail, $logs
$lock.ReleaseMutex()
exit $fail
