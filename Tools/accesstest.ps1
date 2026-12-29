# Someone else's world is safe: what a changed game could try on a host is refused, and the host lives through it.
# A dedicated server started as a player's would be (no -wrtests) holds Owner; then another PC's key asks for that name in
# other letters, Owner comes a second time while in, somebody comes with no name at all, and a guest who is let in tries to
# become Owner, to use the engine's console on the host, the testing commands, and to build at "not a number".
#   accesstest.ps1        about two minutes
param([int]$Port = 7892)
$env:UE_SKIP_UBT_SDK_SETUP = '1'
$ue = 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe'
$project = (Resolve-Path (Join-Path $PSScriptRoot '..\Wildreach.uproject')).Path
$out = Join-Path $env:TEMP ("wildreach-access-" + (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Force $out | Out-Null
$world = Join-Path (Split-Path $project) 'Saved\Worlds\accesstest'
if (Test-Path $world) { Remove-Item $world -Recurse -Force -Confirm:$false }
$slog = "$out\server.log"
function Has([string]$file, [string]$pattern) { (Test-Path $file) -and (Select-String -Path $file -Pattern $pattern -Quiet) }
function Until([string]$file, [string]$pattern, [int]$seconds) { $end = (Get-Date).AddSeconds($seconds); while ((Get-Date) -lt $end -and -not (Has $file $pattern)) { Start-Sleep -Milliseconds 700 } }
$procs = @()
function Join([string]$log, [string]$options, [string]$cmds) {
	$bot = if ($cmds) { "-wrbot `"-wrbotcmds=$cmds`"" } else { '' }
	$p = Start-Process $ue -ArgumentList "`"$project`" 127.0.0.1:$Port`?Path=fire$options -game -nullrhi -unattended -nosound $bot `"-ExecCmds=t.MaxFPS 30`" -abslog=`"$out\$log.log`"" -PassThru -WindowStyle Hidden
	$script:procs += $p
	$p
}
$s = Start-Process $ue -ArgumentList "`"$project`" /Game/Maps/L_CombatArena -server -nullrhi -unattended -nosound -port=$Port -wrworld=accesstest -abslog=`"$slog`"" -PassThru -WindowStyle Hidden
Until $slog 'Engine is initialized|IpNetDriver listening on port' 90
[void](Join 'owner' '?WRName=Owner?WRKey=key-one' 'WRBotPause 1|waitready 60|wait 400')
Until $slog 'Join succeeded: Owner' 90
# Everyone after: they need nothing from each other.
[void](Join 'thief' '?WRName=OWNER?WRKey=key-two' '')
[void](Join 'twice' '?WRName=owner?WRKey=key-one' '')
[void](Join 'nameless' '?Name=Owner' '')
[void](Join 'guest' '?WRName=Guest?WRKey=key-three' 'WRBotPause 1|waitready 60|wait 2|SetName Owner|wait 1|ServerExec wr.NoSuchThing 1|wait 1|WRGive gold_ingot 50|wait 1|WRCmd place wood_foundation nan nan nan nan|wait 1|WRCmd place wood_foundation 0 0 0 inf|wait 1|WRSay guest-done|wait 200')
Until $slog 'guest-done' 150
Until "$out\nameless.log" 'NetworkFailure|network failure' 20
$alive = -not $s.HasExited
foreach ($p in @($procs) + $s) { if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force } }
Start-Sleep -Seconds 1
if (Test-Path $world) { Remove-Item $world -Recurse -Force -Confirm:$false -ErrorAction SilentlyContinue }

$results = @()
function Check([string]$what, [bool]$ok, [string]$detail = '') { $script:results += [pscustomobject]@{ ok = $ok; what = $what; detail = $detail } }
$joins = @(Select-String -Path $slog -Pattern 'Join succeeded: (\S+)' | ForEach-Object { $_.Matches[0].Groups[1].Value })
Check 'the owner and the guest are in, nobody else' (($joins -join ',') -eq 'Owner,Guest') ($joins -join ',')
Check "another PC's key doesn't get the name in other letters" ((Has $slog "IDENTITY refused 'OWNER'") -and (Has "$out\thief.log" 'belongs to someone else'))
Check 'one person is in a world once' ((Has $slog 'ACCESS refused owner: already in this world') -and (Has "$out\twice.log" 'already in this world'))
Check 'no name, no way in' (Has "$out\nameless.log" 'sent no name')
Check "a guest can't take another name" (Has $slog "ACCESS Guest asked to be called 'Owner': refused")
Check "a guest can't use the host's console" (Has $slog "ACCESS refused console line 'wr.NoSuchThing 1' from Guest")
Check "a guest can't give themselves things" ((Has $slog "GOD refused 'give gold_ingot 50' from Guest"))
Check 'the host lives through it all' ($alive -and (Has $slog 'guest-done'))
$errors = @(Select-String -Path $slog -Pattern 'Error:|Ensure condition failed|Accessed None' | Where-Object { $_.Line -notmatch 'FDataflowToolNodeSnapshot' })
Check 'no errors in the log' ($errors.Count -eq 0) (($errors | Select-Object -First 3 | ForEach-Object { $_.Line.Trim() }) -join ' | ')
foreach ($r in $results) { "{0,-5} {1}{2}" -f $(if ($r.ok) { 'PASS' } else { 'FAIL' }), $r.what, $(if ($r.detail) { "  ($($r.detail))" } else { '' }) }
$failed = @($results | Where-Object { -not $_.ok }).Count
"{0} checks, {1} failed (logs: {2})" -f $results.Count, $failed, $out
if ($failed -gt 0) { exit 1 }
