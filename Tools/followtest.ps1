# A following tame finds its way round walls (WRTameWay, 12-09). On the arena: a U of palisades with its open side away
# from the owner, the tame tamed inside it, the owner teleported behind the back wall (straight at its owner it would
# stand pushing into the wall); then the owner teleported 85 m on the far side, past the walls again (further than one
# search reaches: it goes part of the way and looks again). -Off runs it with tame.way.enabled 0 (the old straight walk:
# the first check should fail). -Shots takes pictures from above with a windowed client.
param([switch]$Off, [switch]$Shots, [int]$Port = 7823)
$ue = 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe'
$project = (Resolve-Path (Join-Path $PSScriptRoot '..\Wildreach.uproject')).Path
$out = Join-Path $env:TEMP ("wildreach-follow-" + (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Force $out | Out-Null
Remove-Item (Join-Path (Split-Path $project) 'Saved\Worlds\followtest') -Recurse -Force -ErrorAction SilentlyContinue
$tune = if ($Off) { '-wrtune=tame.way.enabled:0' } else { '' }
$shot = if ($Shots) { 'wr.Cam rel 0 0 2600 0 -89|wait 2|HighResShot 1600x900|wait 1|wr.Cam off' } else { 'wait 0.1' }

# Pocket around (0, 0): back wall along y = -400 (x -660..660), sides along x = +-690 (y -400..480), open toward +y.
$walls = @('0 -400 0 0', '-440 -400 0 0', '440 -400 0 0', '-690 -180 0 90', '-690 260 0 90', '690 -180 0 90', '690 260 0 90') |
	ForEach-Object { "WRPlace palisade_wall $_", 'wait 0.5' }
$cmds = @('WRBotPause 1', 'wait 3', 'WRCmd unhurt', 'WRGive wood 400', 'WRTeleport 0 200', 'wait 2') + $walls + @(
	'WRSpawnAt ashstrider 0 0', 'wait 2', 'WRTameDev now', 'wait 1', 'WRTameStat', 'wait 1',
	'WRTeleport 0 -2500', 'wait 1', $shot, 'wait 30', 'WRSay behind-the-wall', 'WRTameStat', 'wait 1', $shot,
	'WRTeleport 0 6000', 'wait 45', 'WRSay far-side', 'WRTameStat', 'wait 1', $shot, 'WRSay done', 'wait 2'
) -join '|'

$s = Start-Process $ue -ArgumentList "`"$project`" /Game/Maps/L_CombatArena -server -wrtests -nullrhi -unattended -nosound -port=$Port -wrworld=followtest -wrstore=json -wrdefaultpreset=playtest $tune -abslog=`"$out\server.log`"" -PassThru -WindowStyle Hidden
Start-Sleep -Seconds 20
$view = if ($Shots) { '-windowed -ResX=1600 -ResY=900' } else { '-nullrhi' }
$c = Start-Process $ue -ArgumentList "`"$project`" 127.0.0.1:$($Port)?Path=fire?WRName=Tamer -game $view -unattended -nosound -wrbot `"-ExecCmds=t.MaxFPS 60`" `"-wrbotcmds=$cmds`" -abslog=`"$out\client.log`"" -PassThru -WindowStyle $(if ($Shots) { 'Normal' } else { 'Hidden' })
$deadline = (Get-Date).AddSeconds(200)
while ((Get-Date) -lt $deadline -and -not $c.HasExited) {
	Start-Sleep -Seconds 5
	if (Select-String -Path "$out\client.log" -Pattern 'chat Tamer: done' -Quiet -ErrorAction SilentlyContinue) { Start-Sleep -Seconds 2; break }
}
foreach ($p in $c, $s) { if ($p -and -not $p.HasExited) { Stop-Process -Id $p.Id -Force } }

$results = @()
function Check([string]$what, [bool]$ok, [string]$detail = '') { $script:results += [pscustomobject]@{ ok = $ok; what = $what; detail = $detail } }
$lines = @(Get-Content "$out\client.log" -ErrorAction SilentlyContinue)
$notices = @($lines | Select-String -Pattern 'NOTICE (.*)' | ForEach-Object { $_.Matches[0].Groups[1].Value.Trim() })
# Where the tame was at the first stat after a mark ("at V(X=.. Y=.. Z=..)"), or nothing in reach of its owner.
function TameAfter([string]$mark) {
	$i = [array]::IndexOf($notices, "chat Tamer: $mark")
	if ($i -lt 0) { return $null }
	foreach ($n in $notices[($i + 1)..($notices.Count - 1)]) {
		if ($n -match "^Tamer's .* at V\(X=(-?[\d.]+), Y=(-?[\d.]+)") { return [pscustomobject]@{ x = [double]$Matches[1]; y = [double]$Matches[2] } }
		if ($n -match ' torpor |no creature nearby') { return $null }   # (the nearest creature to its owner is some other one)
	}
	return $null
}
function Near($t, [double]$x, [double]$y, [double]$within) { $t -and [Math]::Sqrt(($t.x - $x) * ($t.x - $x) + ($t.y - $y) * ($t.y - $y)) -le $within }
function TameSpot($t) { if ($t) { 'tame at {0:N0}, {1:N0}' -f $t.x, $t.y } else { 'no tame within 15 m of its owner' } }
$built = @($notices | Where-Object { $_ -match '^Built Palisade wall' }).Count
Check 'the seven palisades stand' ($built -eq 7) "$built built"
Check 'an Ashstrider is tamed inside them' (@($notices | Where-Object { $_ -match '^tamed ' }).Count -eq 1)
$behind = TameAfter 'behind-the-wall'
Check 'it comes out of the walled pocket round to its owner behind the back wall' (Near $behind 0 -2500 600) (TameSpot $behind)
$ways = @(Select-String -Path "$out\server.log" -Pattern 'TAMEWAY (.*)' | ForEach-Object { $_.Matches[0].Groups[1].Value })
Check 'it searched for its way round' (@($ways | Where-Object { $_ -match 'a way round|part of a way' }).Count -ge 1) (($ways | Select-Object -First 2) -join ' / ')
$far = TameAfter 'far-side'
Check 'it follows on 85 m past the walls the other way' (Near $far 0 6000 600) (TameSpot $far)
$errors = @(Select-String -Path "$out\server.log", "$out\client.log" -Pattern 'Error:|Ensure condition failed|Accessed None' | Where-Object { $_.Line -notmatch 'FDataflowToolNodeSnapshot' })
Check 'no errors in the logs' ($errors.Count -eq 0) (($errors | Select-Object -First 3 | ForEach-Object { $_.Line.Trim() }) -join ' | ')

foreach ($r in $results) { "{0,-5} {1}{2}" -f $(if ($r.ok) { 'PASS' } else { 'FAIL' }), $r.what, $(if ($r.detail) { "  ($($r.detail))" } else { '' }) }
if ($Shots) { Select-String -Path "$out\client.log" -Pattern 'screenshot saved as (.*\.png)' | ForEach-Object { $_.Matches[0].Groups[1].Value } }
$failed = @($results | Where-Object { -not $_.ok }).Count
"{0} checks, {1} failed (logs: {2})" -f $results.Count, $failed, $out
if ($failed -gt 0) { exit 1 }
