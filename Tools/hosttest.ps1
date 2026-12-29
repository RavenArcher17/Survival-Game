# Playing alone (a listen host, the way most people play) on the round island: what the host set as the place they wake is
# still so when the world is loaded again. A host's save is read before the world's own things stand, which a dedicated
# server's never is: their bed was forgotten at every load, and shrine-stones were never saved at all (12-28).
# Run 1: a bed in the meadow, slept in; the world is left. Run 2: killed, they wake at that bed; then they rest at a
# shrine-stone and leave. Run 3: killed, they wake by the stone, clear of it and able to walk off. Nothing with a home
# more than 200 m away in any of them (creatures that fell out of where they live).
#   hosttest.ps1
$ue = 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe'
$project = (Resolve-Path (Join-Path $PSScriptRoot '..\Wildreach.uproject')).Path
$out = Join-Path $env:TEMP ("wildreach-host-" + (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Force $out | Out-Null
$world = Join-Path (Split-Path $project) 'Saved\Worlds\hosttest'
if (Test-Path $world) { Remove-Item $world -Recurse -Force }

# Hosts the world with a bot at the keys until it says $n-done (or $seconds pass).
function Play($n, $cmds, $seconds) {
	$log = Join-Path $out "$n.log"
	$all = (@('WRBotPause 1', 'waitready 150', 'wait 2') + $cmds + @("echo HOSTTEST-$n-DONE")) -join '|'
	$g = Start-Process $ue -ArgumentList "`"$project`" /Game/Maps/L_Wildreach?listen?Path=fire?WRName=Hostbot?World=hosttest -game -nullrhi -unattended -nosound -wrbot `"-ExecCmds=t.MaxFPS 60`" `"-wrbotcmds=$all`" -abslog=`"$log`"" -PassThru -WindowStyle Hidden
	$deadline = (Get-Date).AddSeconds($seconds)
	while ((Get-Date) -lt $deadline -and -not $g.HasExited) {
		Start-Sleep -Seconds 1
		if ((Test-Path $log) -and (Select-String -Path $log -Pattern "not recognized: echo HOSTTEST-$n-DONE" -Quiet)) { break }
	}
	if (-not $g.HasExited) { Stop-Process -Id $g.Id -Force }
	Start-Sleep -Seconds 1
	$log
}
# (15 s at the end: the save comes every ten)
$bed = Play 'bed' @('WRTeleport -180400 82300', 'wait 6', 'WRGive wood 40', 'WRGive hide 8', 'WRGive fiber 12', 'WRGive hide_armor 1', 'WREquip hide_armor', 'WRPlace bed -180400 82600 8412 0', 'wait 2', 'WRTeleport -180400 82460', 'wait 2', 'WRInteract', 'wait 15', 'WRNear 100') 260
$again = Play 'again' @('WRKillMe', 'wait 15', 'dead:WRClick Wake at', 'wait 6', 'WRProbe', 'WRShrines 1', 'wait 15', 'WRNear 100') 260
$stone = Play 'stone' @('WRKillMe', 'wait 15', 'dead:WRClick Wake at', 'wait 6', 'WRShrines', 'WRNear 100') 260

# ---- results
$results = @()
function Check([string]$what, [bool]$ok, [string]$detail = '') { $script:results += [pscustomobject]@{ ok = $ok; what = $what; detail = $detail } }
function Lines($file, $pattern) { if (Test-Path $file) { @(Select-String -Path $file -Pattern $pattern | ForEach-Object { ($_.Line -replace '^.*LogWildreach: ', '').Trim() }) } else { @() } }
foreach ($r in @(@('bed', $bed), @('again', $again), @('stone', $stone))) {
	$near = Lines $r[1] 'NEAR \d+ creatures in the world' | Select-Object -Last 1
	Check "run '$($r[0])' ran to its end, no creature far from its home" ($near -match ', 0 far from home') $near
}
$set = Lines $bed 'BEDS Hostbot set their bed' | Select-Object -Last 1
Check 'the host sets a bed as where they wake' ([bool]$set) $set
$kept = Lines $again 'BEDS Hostbot will wake at their bed' | Select-Object -Last 1
Check 'loaded again, the world still knows it' ([bool]$kept) $kept
# (12-28: a host's saved armour was on them but not drawn, the starting wraps in its place)
$wears = Lines $again 'LOOK \S+ wears ' | Select-Object -First 1
Check 'loaded again, they are drawn in the armour they had on' ($wears -match 'hide') $wears
$woke = Lines $again 'BEDS Hostbot woke at their bed' | Select-Object -Last 1
Check 'killed, they wake at it' ([bool]$woke) $woke
$rest = Lines $again 'SHRINE 1 ' | Select-Object -Last 1
$name = if ($rest -match 'SHRINE 1 (.*?) stone') { $Matches[1] }
$by = Lines $stone 'BEDS Hostbot ' | Select-Object -Last 3
Check "loaded again, they wake by the shrine-stone they rested at ($name)" ($name -and [bool]($by -match ('woke by the shrine-stone of ' + [regex]::Escape($name)))) ($by -join ' | ')
$errors = @(Select-String -Path $bed, $again, $stone -Pattern 'Error:|Ensure condition failed|Accessed None' | Where-Object { $_.Line -notmatch 'FDataflowToolNodeSnapshot' })
Check 'no errors in the logs' ($errors.Count -eq 0) (($errors | Select-Object -First 3 | ForEach-Object { $_.Line.Trim() }) -join ' | ')

foreach ($r in $results) { "{0,-5} {1}{2}" -f $(if ($r.ok) { 'PASS' } else { 'FAIL' }), $r.what, $(if ($r.detail) { "  ($($r.detail))" } else { '' }) }
$failed = @($results | Where-Object { -not $_.ok }).Count
"{0} checks, {1} failed (logs: {2})" -f $results.Count, $failed, $out
if ($failed -gt 0) { exit 1 }
