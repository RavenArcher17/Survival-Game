# look.ps1: play the uncooked game off screen from a list of commands and bring back pictures. No package or cook needed,
# so it is the quickest way to see a change (about a minute to load, then as long as the list takes).
#   Tools\look\look.ps1 -Tag camp -Commands "WRBotPause 1|waitready 90|/god|/time 10|/tp desert|wait 12|WRShotSeq camp 1 0.1"
#   Tools\look\look.ps1 -Tag camp -File my_commands.txt        (one command a line, # for notes; view.mjs writes these)
# Pictures and the log: Saved\Look\<tag>\, and Saved\Look\<tag>.png with all of them side by side.
param([Parameter(Mandatory)][string]$Tag, [string]$File, [string]$Commands, [int]$Seconds = 300, [string]$Path = 'fire', [string]$Look = '', [string]$World = 'look', [switch]$Fresh,
	[int]$W = 1920, [int]$H = 1080, [int]$Cols = 3, [int]$SheetW = 800, [string]$Extra = '')
$root = Split-Path (Split-Path $PSScriptRoot); $out = Join-Path $root "Saved\Look\$Tag"; $log = Join-Path $out 'game.log'; $done = "LOOK DONE $Tag"
New-Item -ItemType Directory -Force $out | Out-Null; Get-ChildItem $out -File | Remove-Item -Confirm:$false
$list = if ($File) { Get-Content $File } else { $Commands.Split('|') }
$list = @($list | ForEach-Object { $_.Split('|') } | ForEach-Object { $_.Trim() } | Where-Object { $_ -and -not $_.StartsWith('#') }) + 'wait 1', "echo $done"
$bot = Join-Path $out 'commands.txt'; [IO.File]::WriteAllLines($bot, $list)       # (a file: the engine's own command line holds 16,384 characters)
$save = Join-Path $root "Saved\Worlds\$World"; if ($Fresh -and (Test-Path $save)) { Remove-Item $save -Recurse -Force -Confirm:$false }
$lock = New-Object Threading.Mutex($false, 'Global\WildreachUIShots')               # one rendered game, or build, at a time
try { [void]$lock.WaitOne() } catch [Threading.AbandonedMutexException] { }
try {
	$t = Get-Date; $url = "/Game/Maps/L_Wildreach?listen?WRName=Look`?Path=$Path`?World=$World$Look"
	$game = Start-Process 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe' -PassThru -ArgumentList "`"$root\Wildreach.uproject`" $url -game -RenderOffscreen -ForceRes -windowed -resx=$W -resy=$H -nosound -unattended $Extra -wrbot `"-wrbotfile=$bot`" -abslog=`"$log`""
	while (((Get-Date) - $t).TotalSeconds -lt $Seconds -and -not $game.HasExited) { Start-Sleep -Milliseconds 500; if ((Test-Path $log) -and (Select-String -Path $log -Pattern "not recognized: echo $done" -Quiet)) { break } }
	$finished = (Test-Path $log) -and (Select-String -Path $log -Pattern "not recognized: echo $done" -Quiet)
	"$Tag`: $([int]((Get-Date) - $t).TotalSeconds) s, " + $(if ($finished) { 'every command ran' } elseif ($game.HasExited) { 'the game CLOSED before the end' } else { "stopped at the $Seconds s limit" })
	Start-Sleep -Milliseconds 800; if (-not $game.HasExited) { Stop-Process -Id $game.Id -Force; [void]$game.WaitForExit(15000) }
	Get-ChildItem (Join-Path $root 'Saved\Screenshots\WindowsEditor') -Filter *.png -ErrorAction SilentlyContinue | Where-Object { $_.LastWriteTime -gt $t } | Move-Item -Destination $out -Force
} finally { $lock.ReleaseMutex(); $lock.Dispose() }
Select-String -Path $log -Pattern 'DEVICE_HUNG|Fatal error|Ensure condition|Assertion failed' | Select-Object -First 6 | ForEach-Object { $_.Line }
if (Get-ChildItem $out -Filter *.png) { & (Join-Path $PSScriptRoot 'sheet.ps1') $out "$out.png" $Cols $SheetW; "$out.png" } else { 'no pictures' }
