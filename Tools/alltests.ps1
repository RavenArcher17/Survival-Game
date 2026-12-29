# Runs every Wildreach test, one after another, and prints a summary: the automation tests (Tools\test.ps1), then each
# bot test (a headless server + scripted client). A bot test passes when it exits 0 and ends with its "N checks, M failed"
# line; one that prints no checks is reported as RAN, not passed. Each test's full output goes to the run folder.
#   alltests.ps1                     build, then everything (about 40 minutes)
#   alltests.ps1 -SkipBuild          use the current build
#   alltests.ps1 -Jobs 3             up to three at a time, as many as memory holds (a game in a window or off screen runs
#                                    alone among its kind, and two tests on one port never meet)
#   alltests.ps1 -Only ranged,tame   just those (names as in the table: unit, mp, persist, craft, build, survival, house,
#                                    sky, tame, boss, social, menus, flow, worlds, rules, spell, ranged, ai, combat, wildlife, roam, version, access, updater, walk, hazard, water,
#                                    gather, demolish, base, raid, crafttime, flicker, cave)
param([switch]$SkipBuild, [string[]]$Only = @(), [int]$Jobs = 1)
# Every Unreal start otherwise runs UnrealBuildTool's platform check, which waits for any build running on the machine.
$env:UE_SKIP_UBT_SDK_SETUP = '1'
$root = Split-Path $PSScriptRoot
$run = Join-Path $env:TEMP ("wildreach-alltests-" + (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Force $run | Out-Null
$tests = @(
	@{ name = 'unit'; script = 'test.ps1'; what = 'automation tests: rules, combat scenarios, ranged, taming, creatures, clock, wildlife regions, versions' },
	@{ name = 'mp'; alone = $true; script = 'mptest.ps1'; what = 'server + bots, PvE' },
	@{ name = 'persist'; script = 'persisttest.ps1'; what = 'save, restart, load' },
	@{ name = 'craft'; script = 'crafttest.ps1'; what = 'stations, Hearth tiers, sockets, every ranged weapon and ammo, bow wear and repair' },
	@{ name = 'build'; script = 'buildtest.ps1'; what = 'claims, locks, raids, collapse, world save' },
	@{ name = 'survival'; script = 'survivaltest.ps1'; what = 'a fresh player: gather, crude tools, hut, workbench' },
	@{ name = 'house'; script = 'housetest.ps1'; what = 'a two-storey house' },
	@{ name = 'buildaim'; script = 'buildaimtest.ps1'; what = 'placing: follows the camera, turns freely, real shapes, finer snaps, foundations at an angle' },
	@{ name = 'sky'; script = 'skytest.ps1'; what = 'day and night, the clock, lights' },
	@{ name = 'tame'; script = 'tametest.ps1'; what = 'food, riding, tranq knockout, narcotic, kibble, eggs, waking, saved tames' },
	@{ name = 'follow'; script = 'followtest.ps1'; what = 'a following tame finds its way out of a walled pocket round to its owner, and on past the walls' },
	@{ name = 'boss'; script = 'bosstest.ps1'; what = 'the six bosses' },
	@{ name = 'bosschase'; script = 'bosschasetest.ps1'; what = 'a boss chases you past its arena floor, then walks home when you leave' },
	@{ name = 'social'; script = 'socialtest.ps1'; what = 'PvP preset, clans, death bags, life skills' },
	@{ name = 'menus'; script = 'menutest.ps1'; what = 'the menus by mouse and keyboard, host and a friend who joins: tabs, crafting, settings, build bar' },
	@{ name = 'flow'; alone = $true; script = 'flowtest.ps1'; what = 'death screen and respawn: killer, bag, back at the camp; a bed respawn; a hint remembered' },
	@{ name = 'worlds'; script = 'worldstest.ps1'; what = 'worlds by clicks on the main menu: two stay separate, rename, delete, back again; the old save copied into Island; the settings screens' },
	@{ name = 'rules'; script = 'rulestest.ps1'; what = 'a world''s settings change the game: clock, hunger and thirst, creature numbers and difficulty' },
	@{ name = 'spell'; script = 'spelltest.ps1'; what = 'the Paths menu and tree spells' },
	@{ name = 'aim'; script = 'aimtest.ps1'; what = 'spells through the crosshair; lock-on: in the open only, never the buried, hits what''s running' },
	@{ name = 'ranged'; script = 'rangedtest.ps1'; what = 'every ranged weapon at a Cinderfang' },
	@{ name = 'ai'; script = 'aitest.ps1'; what = 'hunting, sleeping, fleeing, special attacks' },
	@{ name = 'combat'; script = 'combattest.ps1'; what = 'attacking out of a held block, creature attack wind-ups, the starter spell on wheel 1' },
	@{ name = 'wildlife'; script = 'wildlifetest.ps1'; what = 'island wildlife: packs come out near players, go quiet, come back' },
	@{ name = 'roam'; script = 'roamtest.ps1'; what = 'wildlife regions fill a new world with small packs; packs roam, rest, hunt out of sight; an emptied region refills away from players and buildings; wounds and numbers kept through a restart' },
	@{ name = 'version'; script = 'versiontest.ps1'; what = 'another version can''t join and is told why; the menu offers a newer release' },
	@{ name = 'access'; script = 'accesstest.ps1'; what = 'someone else''s world is safe: another key for a name, one person twice, no name, a guest renaming, the host''s console, testing commands' },
	@{ name = 'updater'; script = 'updatertest.ps1'; what = 'auto-update end to end with fake releases (no Unreal): only what changed, every fallback, interrupted, a file in use, the updater from 0.6.0' },
	@{ name = 'walk'; script = 'terrain\walktest.ps1'; what = 'island traversal' },
	@{ name = 'hazard'; script = 'terrain\hazardtest.ps1'; what = 'lava and ice gear checks' },
	@{ name = 'water'; script = 'watertest.ps1'; what = 'swim in the sea and walk back up the beach, drink in it and at its edge, the fall-through rescue, wildlife stays out of deep water' },
	@{ name = 'gather'; script = 'gathertest.ps1'; what = 'tools held to gather (yield by tool, durability, break and repair), harvestable creature bodies' },
	@{ name = 'demolish'; script = 'demolishtest.ps1'; what = 'demolish mode by real input: build, aim, demolish with a refund, refused on another builder''s piece' },
	@{ name = 'base'; script = 'basetest.ps1'; what = 'a base by real input at 16:10: build bar pages and the Claim tab, the Hearth hint, a broken Hearth repaired, a chest renamed, a map waypoint' },
	@{ name = 'raid'; script = 'raidtest.ps1'; what = 'creature raids: the warning, region hunters by Hearth level bite the base and fight, held or timed out, a due raid waits for someone home' },
	@{ name = 'crafttime'; script = 'crafttimetest.ps1'; what = 'crafting time by clicks at a forge: an order of five one at a time, walked off into the tray and taken, cancelled, saved' },
	@{ name = 'clan'; script = 'clantest.ps1'; what = 'clans by the Clan tab: found, invite from the players here and by name, remove, take back, leave; turn down and accept' },
	@{ name = 'door'; script = 'doortest.ps1'; what = 'code-lock doors by their keypad: a code entered (wrong, then right), your own set, kept out, removed' },
	@{ name = 'coop'; script = 'cooptest.ps1'; what = 'two players at one base, the friend at 4:3: a shared forge queue, then a raid with its card and tracker' },
	@{ name = 'flicker'; script = 'uiflickertest.ps1'; what = 'no panel jumps or flashes frame to frame in any journal tab or the build bar' },
	@{ name = 'cave'; script = 'terrain\cavetest.ps1'; what = 'walk into all six caves and mine inside' },
	@{ name = 'host'; script = 'hosttest.ps1'; what = 'a listen host: their bed and shrine-stone remembered when the world is loaded again; nothing far from its home' },
	@{ name = 'round'; script = 'roundtest.ps1'; what = 'the round island: the city walked, trade, an inn, a fort, the lake, a second player; frame times' },
	@{ name = 'life'; script = 'lifetest.ps1'; what = 'the round island: something is out at every den, camp, cave and arena; two invasions' },
	@{ name = 'sd'; script = 'sdtest.ps1'; what = 'the Storm and the Desert: roads and caves walked, frame times' },
	@{ name = 'gw'; script = 'gwtest.ps1'; what = 'the Graveyard and the Wasteland: roads and caves walked, frame times' },
	@{ name = 'oc'; script = 'octest.ps1'; what = 'the Ocean: road, mine, dives; frame times' }
)
if ($Only.Count -gt 0) { $Only = $Only | ForEach-Object { $_ -split ',' } | Where-Object { $_ }; $tests = $tests | Where-Object { $Only -contains $_.name } }

function Stamp($text) { "[{0}] {1}" -f (Get-Date -Format 'HH:mm:ss'), $text }
if (-not $SkipBuild) {
	Stamp 'building WildreachEditor'
	$buildLog = Join-Path $run 'build.log'
	& 'C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat' WildreachEditor Win64 Development "-Project=$root\Wildreach.uproject" -WaitMutex *> $buildLog
	if ($LASTEXITCODE -ne 0) { Stamp "BUILD FAILED (see $buildLog)"; exit 1 }
}

# What a script needs to itself: the screen (it draws: a window, or off screen under the shared lock) and its port.
function Needs($script) {
	$text = Get-Content $script -Raw
	$needs = @([regex]::Matches($text, '(?<=port=|Port = |:)7[0-9]{3}\b') | ForEach-Object { $_.Value } | Select-Object -Unique)
	$draws = $text -match 'Global\\WildreachUIShots' -or ($text -split "`n" | Where-Object { $_ -match '-windowed|-RenderOffScreen' -and $_ -notmatch 'if \(\$Shots\)' })
	if ($draws) { $needs += 'screen' }
	,$needs
}
$rows = @()
$waiting = [System.Collections.ArrayList]@($tests)
$running = [System.Collections.ArrayList]@()
$lastStart = [datetime]::MinValue
# The screen's lock (one rendered game or build at a time on this PC): most scripts that draw take it themselves; for the
# others it's held here while they run.
$screen = New-Object System.Threading.Mutex($false, 'Global\WildreachUIShots')
function TakeScreen { try { $screen.WaitOne(0) } catch [System.Threading.AbandonedMutexException] { $true } }
# (short of memory the games crawl at 2 frames a second and checks fail that are fine: another only with room for its three)
function Room { (Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory / 1MB -gt 9 }
while ($waiting.Count -gt 0 -or $running.Count -gt 0) {
	# Start what fits: as many as asked for, none that needs something a running one has.
	foreach ($t in @($waiting)) {
		if ($running.Count -ge [math]::Max(1, $Jobs)) { break }
		if ($running.Count -gt 0 -and (((Get-Date) - $lastStart).TotalSeconds -lt 40 -or -not (Room))) { break }
		if ($running.Count -gt 0 -and ($t.alone -or ($running | Where-Object { $_.test.alone }))) { continue }   # (alone: its checks are about timing)
		$script = Join-Path $PSScriptRoot $t.script
		if (-not (Test-Path $script)) { $rows += [pscustomobject]@{ test = $t.name; result = 'MISSING'; checks = ''; minutes = 0; what = $t.what }; $waiting.Remove($t); continue }
		$needs = Needs $script
		if ($running | Where-Object { $r = $_; $needs | Where-Object { $r.needs -contains $_ } }) { continue }
		$holds = $needs -contains 'screen' -and -not (Select-String -Path $script -Pattern 'WildreachUIShots' -Quiet)
		if ($holds -and -not (TakeScreen)) { continue }
		Stamp "$($t.name): $($t.what)"
		$log = Join-Path $run "$($t.name).log"
		$p = Start-Process powershell -ArgumentList "-NoProfile -ExecutionPolicy Bypass -Command `"& '$script' *> '$log'; exit `$LASTEXITCODE`"" -PassThru -WindowStyle Hidden
		$null = $p.Handle   # (or its exit code is lost)
		[void]$running.Add([pscustomobject]@{ test = $t; proc = $p; log = $log; start = Get-Date; needs = $needs; holds = $holds })
		$waiting.Remove($t)
		$lastStart = Get-Date
	}
	Start-Sleep -Milliseconds 700
	foreach ($r in @($running | Where-Object { $_.proc.HasExited })) {
		$running.Remove($r)
		if ($r.holds) { $screen.ReleaseMutex() }
		$t = $r.test
		$code = $r.proc.ExitCode
		$text = Get-Content $r.log -ErrorAction SilentlyContinue
		$summary = $text | Where-Object { $_ -match '^\d+ (checks|tests), \d+ failed' } | Select-Object -Last 1
		if (-not $summary) { $summary = $text | Where-Object { $_ -match '^(\w+: )?\d+ failed' } | Select-Object -Last 1 | ForEach-Object { $_ -replace '^\w+: ', '' } | ForEach-Object { "$(@($text | Where-Object { $_ -match '^\s+(ok|FAIL)\s' }).Count) checks, $_" } }   # (the round island's five)
		$failedChecks = $text | Where-Object { $_ -match '^\s*FAIL ' }
		$result = if ($code -ne 0) { 'FAIL' } elseif ($summary) { 'PASS' } else { 'RAN' }
		$rows += [pscustomobject]@{ test = $t.name; result = $result; checks = $(if ($summary) { ($summary -replace ' \((log|logs): .*\)$', '') } else { '' }); minutes = [math]::Round(((Get-Date) - $r.start).TotalMinutes, 1); what = $t.what }
		Stamp "$($t.name): $result $summary"
		foreach ($f in $failedChecks) { "    $f" }
	}
}

''
$rows | Format-Table test, result, checks, minutes, what -AutoSize | Out-String -Width 200
$bad = @($rows | Where-Object { $_.result -eq 'FAIL' -or $_.result -eq 'MISSING' })
$ran = @($rows | Where-Object { $_.result -eq 'RAN' })
"{0} passed, {1} failed, {2} ran without checks (outputs: {3})" -f @($rows | Where-Object { $_.result -eq 'PASS' }).Count, $bad.Count, $ran.Count, $run
if ($bad.Count -gt 0) { exit 1 }
