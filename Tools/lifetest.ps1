# The round island's creatures in play (the creatures pass, 12-01): a dedicated server on L_Wildreach and a rendered
# walker. The walker stands at a couple of dens in each land (Data/wildreach_life.json), at two camps in each land that
# brings out its own population (the Desert, the Ocean, the Corrupted wasteland) and by every boss's arena or lair on the
# surface (Tools/terrain/lifetest_points.mjs), and asks the server what is out within 300 m ("wildlife").
# Then two of the ring's invasions are started with the walker at the attacking land's mouth.
# Checks: something is out at every den, camp and cave, each boss is by its arena, each invasion's party comes out, no
# errors, ensures or creature rescues in the logs.
#   lifetest.ps1 [-Port 7889] [-Hour 12] [-Shots]     (-Shots: a picture at each spot, in the log folder)
param([int]$Port = 7889, [double]$Hour = 12, [switch]$Shots, [int]$Wait = 25)
$env:UE_SKIP_UBT_SDK_SETUP = '1'
$lock = New-Object System.Threading.Mutex($false, 'Global\WildreachUIShots')
try { [void]$lock.WaitOne() } catch [System.Threading.AbandonedMutexException] { }
$ue = 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe'
$project = (Resolve-Path (Join-Path $PSScriptRoot '..\Wildreach.uproject')).Path
$root = Split-Path $project
$logs = Join-Path $env:TEMP ('wildreach-life-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Force $logs | Out-Null
$db = Join-Path $root 'Saved\Worlds\lifetest'
Remove-Item -Recurse -Force $db -ErrorAction SilentlyContinue

$plan = node (Join-Path $PSScriptRoot 'terrain\lifetest_points.mjs') | ConvertFrom-Json
$shotDir = Join-Path $root 'Saved\Screenshots\WindowsEditor'
$prefix = 'life' + (Get-Date -Format 'HHmmss') + '_'
$cmds = @('WRBotPause 1', 'WRFlow quiet on', 'WRFlow hints off', 'wait 20', "WRHour $Hour", 'wait 2')
$i = 0
foreach ($s in $plan.spots) {
	$cmds += @("WRSay life-$i", "WRTeleport $($s.at)", "wait $Wait", 'WRCmd heal', 'WRWildlife', 'wait 2')
	# (each spot is 30-70 m east of what it's for: looking west at it, the walker hidden)
	if ($Shots) { $cmds += @('WRHideMe 1', 'WRLook 180 -12', 'wait 1', "HighResShot 1280x720 filename=$prefix$i", 'wait 1', 'WRHideMe 0') }
	$i++
}
# Two invasions (the ring's pairs, Data/wildreach_world.json): started now, the walker at the attacking land's mouth as
# the party comes out (10 s), asked what is there, then sent home.
$inv = @()
if ($plan.invasions) { $inv = @($plan.invasions) }
foreach ($v in $inv) {
	$cmds += @("WRSay life-inv-$($v.index)", "WRTeleport $($v.at)", 'wait 20', "WRCmd world dev invasion $($v.index)", 'wait 16', 'WRCmd heal', 'WRWildlife', 'wait 2', 'WRCmd world dev invasion end', 'wait 3')
}
$cmds += @('WRSay life-done', 'wait 3')

$s = Start-Process $ue -ArgumentList "`"$project`" /Game/Maps/L_Wildreach -server -wrtests -nullrhi -unattended -nosound -port=$Port -wrworld=lifetest -wrstore=json -wrdefaultpreset=playtest -abslog=`"$logs\server.log`"" -PassThru
Start-Sleep -Seconds 30
$w = Start-Process $ue -ArgumentList "`"$project`" 127.0.0.1:${Port}?Path=fire?WRName=Warden -game -windowed -ResX=1280 -ResY=720 -unattended -nosound -wrbot `"-ExecCmds=r.MotionBlurQuality 0`" `"-wrbotcmds=$($cmds -join '|')`" -abslog=`"$logs\walker.log`"" -PassThru
$deadline = (Get-Date).AddSeconds(120 + ($Wait + 8) * $plan.spots.Count)
while ((Get-Date) -lt $deadline -and -not $w.HasExited) {
	Start-Sleep -Seconds 5
	if (Select-String -Path "$logs\walker.log" -Pattern 'chat Warden: life-done' -Quiet -ErrorAction SilentlyContinue) { Start-Sleep -Seconds 4; break }
}
foreach ($p in $w, $s) { if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force } }
Start-Sleep -Seconds 2
$lock.ReleaseMutex()

$fail = 0
function Check([string]$what, [bool]$ok, [string]$detail) { if ($ok) { "  ok    $what  ($detail)" } else { "  FAIL  $what  ($detail)"; $script:fail++ } }
# The server's answers, in order: one "wildlife" line per spot.
$answers = @(Get-Content "$logs\server.log" -ErrorAction SilentlyContinue | Where-Object { $_ -match 'CMD [^:]+: wildlife -> ' } | ForEach-Object { $_ -replace '.*CMD [^:]+: wildlife -> ', '' })
$nearOf = @{}
for ($k = 0; $k -lt $plan.spots.Count; $k++) {
	$a = if ($k -lt $answers.Count) { $answers[$k] } else { '' }
	$nearOf[$k] = if ($a -match 'within 300 m: (.*); nearest quiet') { $Matches[1] } else { 'no answer' }
}
# (a land that brings out its own population does it round a player, by the hour and by chance: one of its spots with
# something out is enough)
$popLands = @{}
for ($k = 0; $k -lt $plan.spots.Count; $k++) { if ($plan.spots[$k].kind -eq 'population' -and $nearOf[$k] -ne 'none' -and $nearOf[$k] -ne 'no answer') { $popLands[$plan.spots[$k].land] = $true } }
for ($k = 0; $k -lt $plan.spots.Count; $k++) {
	$spot = $plan.spots[$k]
	$near = $nearOf[$k]
	$ok = $near -ne 'none' -and $near -ne 'no answer'
	if ($spot.kind -eq 'boss') { $ok = $near -match "\b$($spot.name)\b" }
	if ($spot.kind -eq 'population' -and -not $ok -and $popLands[$spot.land]) { $ok = $true; $near += " (its land's other spot had some)" }
	Check "$($spot.kind) $($spot.name)" $ok $near
	if ($Shots) { $f = Join-Path $shotDir "$prefix$k.png"; if (Test-Path $f) { Move-Item $f (Join-Path $logs ('{0:d2}_{1}.png' -f $k, ($spot.name -replace '[^A-Za-z0-9_]+', '_'))) -Force } }
}
# The invasions: started, and their party out at the mouth.
$started = @(Get-Content "$logs\server.log" -ErrorAction SilentlyContinue | Where-Object { $_ -match 'INVASION .* -> ' })
for ($k = 0; $k -lt $inv.Count; $k++) {
	$v = $inv[$k]
	$a = if ($plan.spots.Count + $k -lt $answers.Count) { $answers[$plan.spots.Count + $k] } else { '' }
	$near = if ($a -match 'within 300 m: (.*); nearest quiet') { $Matches[1] } else { 'no answer' }
	Check "invasion $($v.name)" ($k -lt $started.Count -and $near -ne 'none' -and $near -ne 'no answer') ("{0}; out: {1}" -f $(if ($k -lt $started.Count) { $started[$k] -replace '.*INVASION ', '' } else { 'not started' }), $near)
}
$errs = @(Get-Content "$logs\server.log", "$logs\walker.log" -ErrorAction SilentlyContinue | Where-Object { $_ -match 'Error:|Ensure condition failed|Assertion failed|LogWildreach: Warning' -and $_ -notmatch 'RESCUE WRCharacter_' } | Select-Object -Unique)   # (the walker dropped by a teleport before the ground under it is solid: the test's own)
Check 'no errors or warnings' ($errs.Count -eq 0) ("{0} lines" -f $errs.Count)
$errs | Select-Object -First 40 | ForEach-Object { "    $_" }
Get-Content "$logs\server.log" -ErrorAction SilentlyContinue | Where-Object { $_ -match 'ROUND life|VOID .*dens|DESERT|OCEAN life|BOSS |arena|invasion' } | Select-Object -First 60 | ForEach-Object { "    $_" }
"lifetest: $fail failed (logs $logs)"
