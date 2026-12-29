# The Graveyard and the Corrupted wasteland in play (round island slices 8-9): a dedicated server on L_Wildreach and a rendered
# walker. The walker walks the Graveyard road from its camp up past the Chapel of Nhal, through Rootgrave's pass and down
# the Downs, walks the Wasteland road to its crossroads, goes down a crypt into its catacomb room and into the Listening
# Wells down to its hall, and measures the frame rate under the Spine's face and over the Rift Fields. The
# walks' points come from the lands' own data (Tools/terrain/gwtest_points.mjs).
# Checks: every walk arrives, each underground walk ends on its cave's floor (not on the ground over it), the frame
# times, no errors in the logs.
#   gwtest.ps1 [-Port 7886]
param([int]$Port = 7886)
$env:UE_SKIP_UBT_SDK_SETUP = '1'
$lock = New-Object System.Threading.Mutex($false, 'Global\WildreachUIShots')
try { [void]$lock.WaitOne() } catch [System.Threading.AbandonedMutexException] { }
$ue = 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe'
$project = (Resolve-Path (Join-Path $PSScriptRoot '..\Wildreach.uproject')).Path
$root = Split-Path $project
$logs = Join-Path $env:TEMP ('wildreach-gw-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Force $logs | Out-Null
$db = Join-Path $root 'Saved\Worlds\gwtest'
Remove-Item (Join-Path $db 'players\Walker.json') -ErrorAction SilentlyContinue
Remove-Item (Join-Path $db 'world.json') -ErrorAction SilentlyContinue

$plan = node (Join-Path $PSScriptRoot 'terrain\gwtest_points.mjs') | ConvertFrom-Json
# (WRCmd unhurt: the walker takes no harm and nothing hunts it: the bosses that roam here killed it, 12-07.)
$cmds = @('WRBotPause 1', 'WRFlow quiet on', 'WRFlow hints off', 'waitready 120', 'wait 5', 'WRCmd unhurt', 'WRHour 12', 'WRCmd weather graveyard clear', 'WRCmd weather wasteland clear', 'stat unit', 'wait 2')
$i = 0
foreach ($w in $plan.walks) {
	# (a start with a height is under the ground: WRTeleport would put the walker on top of it)
	$tp = if (@($w.start -split ' ').Count -gt 2) { "WRCmd tp $($w.start)" } else { "WRTeleport $($w.start)" }
	$cmds += @("WRSay gw-walk-$i", $tp, 'wait 15', 'WRCmd heal')
	foreach ($p in $w.pts) { $cmds += @("WRWalkTo $p", 'waitwalk 45') }
	$i++
}
# The frame rate at the Chapel of Nhal looking up at the Spine's face, and on the Great Rift's lip looking over the Rift
# Fields (gwtest_points.mjs frames).
$cmds += @('WRSay gw-frames')
foreach ($f in $plan.frames) { $cmds += @("WRTeleport $($f.at)", 'wait 15', "WRLook $($f.look)", 'wait 3', 'wr.FrameStats 6', 'wait 8') }
$cmds += @('WRSay gw-done', 'wait 3')

$s = Start-Process $ue -ArgumentList "`"$project`" /Game/Maps/L_Wildreach -server -wrtests -nullrhi -unattended -nosound -port=$Port -wrworld=gwtest -wrstore=json -wrdefaultpreset=playtest -abslog=`"$logs\server.log`"" -PassThru
Start-Sleep -Seconds 30
$w = Start-Process $ue -ArgumentList "`"$project`" 127.0.0.1:${Port}?Path=fire?WRName=Walker -game -windowed -ResX=1600 -ResY=900 -unattended -nosound -wrbot `"-ExecCmds=t.MaxFPS 0`" `"-wrbotcmds=$($cmds -join '|')`" -abslog=`"$logs\walker.log`"" -PassThru
$deadline = (Get-Date).AddSeconds(3600)
while ((Get-Date) -lt $deadline -and -not $w.HasExited) {
	Start-Sleep -Seconds 5
	if (Select-String -Path "$logs\walker.log" -Pattern 'chat Walker: gw-done' -Quiet -ErrorAction SilentlyContinue) { Start-Sleep -Seconds 4; break }
}
foreach ($p in $w, $s) { if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force } }
Start-Sleep -Seconds 2

$fail = 0
function Check([string]$what, [bool]$ok, [string]$detail) { if ($ok) { "  ok    $what  ($detail)" } else { "  FAIL  $what  ($detail)"; $script:fail++ } }
# Each walk's WALK lines, between its marker and the next.
$lines = @(Get-Content "$logs\walker.log" -ErrorAction SilentlyContinue | Where-Object { $_ -match 'chat Walker: gw-|WALK (arrived|stuck)' })
for ($k = 0; $k -lt $plan.walks.Count; $k++) {
	$walk = $plan.walks[$k]
	$from = [array]::FindIndex([string[]]$lines, [Predicate[string]] { param($l) $l -match "chat Walker: gw-walk-$k\b" })
	$mine = @()
	if ($from -ge 0) { for ($n = $from + 1; $n -lt $lines.Count -and $lines[$n] -notmatch 'chat Walker: gw-'; $n++) { $mine += $lines[$n] } }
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
Check 'frame times measured under the Spine and over the Rift Fields' ($frames.Count -ge 2) ($frames -join ' | ')
$errors = @(Select-String -Path "$logs\server.log", "$logs\walker.log" -Pattern 'Error:|Ensure condition failed|Accessed None' -ErrorAction SilentlyContinue |
	Where-Object { $_.Line -notmatch 'FDataflowToolNodeSnapshot|UnifiedErrorTest|Error test|Error with|FError that' } | Select-Object -First 5)
Check 'no errors in the logs' ($errors.Count -eq 0) $(if ($errors.Count) { ($errors | ForEach-Object { $_.Line.Trim() }) -join ' | ' } else { 'none' })
"{0} failed (logs: {1})" -f $fail, $logs
$lock.ReleaseMutex()
exit $fail
