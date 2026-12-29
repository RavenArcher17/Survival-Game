# build.ps1 [target]: build the editor (what the uncooked game and the tests run) or the game, and print only the errors and
# the result. Waits its turn: a build can't replace the DLL while a test or picture run has it loaded.
param([string]$Target = 'WildreachEditor', [string]$Config = 'Development')
$root = Split-Path $PSScriptRoot; $log = Join-Path $root 'Saved\Logs\build.log'; New-Item -ItemType Directory -Force (Split-Path $log) | Out-Null
$lock = New-Object Threading.Mutex($false, 'Global\WildreachUIShots')
try { [void]$lock.WaitOne() } catch [Threading.AbandonedMutexException] { }
try { $env:UE_SKIP_UBT_SDK_SETUP = '1'; & 'C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat' $Target Win64 $Config "-Project=$root\Wildreach.uproject" -WaitMutex | Out-File $log -Encoding utf8; $code = $LASTEXITCODE }
finally { $lock.ReleaseMutex(); $lock.Dispose() }
Select-String -Path $log -Pattern '\berror\b|warning C|Result:' | ForEach-Object { $_.Line.Trim() } | Select-Object -Unique -First 40
exit $code
