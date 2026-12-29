# Wildreach (working title)

Multiplayer open-world survival, first + third person, UE 5.8, C++. Twelve lands on one round
island, twelve magic paths, taming, building, clans, caves and bosses. See `CHANGELOG.md` for what's built and its known gaps.

## Working on the game on a new PC

This is for building and changing the game. To just play it, download the installer (next section).

**What the PC needs**

| What | Notes |
|---|---|
| Windows 10 or 11, 64-bit, a DirectX 12 gaming GPU | the island uses Nanite and virtual shadow maps |
| About 100 GB free | engine ~30 GB, the project with its build files ~20 GB, shader cache and packaged builds the rest |
| **Unreal Engine 5.8.4** | Epic Games Launcher > Unreal Engine > Library > +. Leave it in its default folder, `C:\Program Files\Epic Games\UE_5.8`: the scripts in `Tools\` look for it there. Then the arrow beside 5.8 > Options: tick **MetaHuman Creator Core Data** (about 5 GB): the hero's hair, brows and lashes come from it, and packaging fails without it |
| **Visual Studio 2022 Community** (17.8 or later; VS 2026 works too) | in the Visual Studio Installer tick the workloads **Game development with C++**, **Desktop development with C++** and **.NET desktop development**, plus a **Windows 11 SDK** (10.0.22621 is the one Unreal 5.8 prefers) |
| **Git for Windows** (includes **Git LFS**) | run `git lfs install` once, before cloning |
| **The six Fab art packs below** | not in git (their licence doesn't allow sharing them publicly) |
| **Epic's Electric Dreams forest kit**, optional | not in git either (a Fab sample). Without it the Ancient forest draws stand-in trees. `Tools\art\electric_dreams_forest.ps1 -From <an Electric Dreams project>` copies it in (Fab: "Electric Dreams Environment", Create Project in the launcher); `Tools\check_setup.ps1` says PASS when it's in place. Then run `Tools\art\fix_substrate_materials.py` once (its first lines say how): the kit's materials were saved for Substrate and draw black without it |
| GitHub CLI (`gh`), optional | only to publish a release: `gh auth login` as an account with write access to the repo |
| Node.js, optional | only for the island scripts in `Tools\terrain` |
| Claude Code, optional | on this PC (desktop app or terminal), not a cloud session: Unreal has to run here |

**The art packs.** Each must end up in `Content\` under exactly this folder name, because the game loads them by path.
Add each from Fab to the project (Fab > the listing > Add to My Library, then in the Epic Games Launcher: Unreal Engine >
Library > Fab Library > the pack > Add to project > Wildreach), or copy the folders from Raven's PC if the pack's licence
allows sharing it with someone on your project. The other pack folders in Raven's `Content` aren't used.

| Folder in `Content\` | Fab listing (seller) | Size | Used for |
|---|---|---|---|
| `GV_FreeShrubsPack` | Free Shrubs Pack (Ultra Realistic Wind) (Greenleaf Vision) | 1.4 GB | the island's shrubs |
| `LavaMat` | Lava Material (Stone Material): the one whose folder is `LavaMat` | 1.7 GB | the lava |
| `QuadrapedCreatures` | Quadruped Fantasy Creatures (PROTOFACTOR INC) | 0.6 GB | Gloomhowl, Scorchwing, Skaldrith |
| `SimpleRocks` | Simple Rocks (Orangujanusz Store) | 0.3 GB | rocks, boulders, ore nodes |
| `WaterMaterials` | Water Materials (tharlevfx) | 0.1 GB | the sea |
| `MWLandscapeAutoMaterial` | MW Landscape Auto Material (MAWI United) | 0.7 GB | ground, cliff and ice textures |

After adding **Quadruped Fantasy Creatures**, move its four mane and tail files out of `Content` (packaging crashes on
them; `check_setup.ps1` names them). Without a pack the game still builds, but the terrain, sea or creatures lose their
look, and an asset saved in that state loses its link to the pack for everyone, so add all six before the first
editor start.

**Steps**

1. Clone outside OneDrive: `git clone https://github.com/RavenArcher17/Survival-Game.git C:\Dev\Wildreach` (about
   0.75 GB of art comes down through Git LFS).
2. Add the six packs, then run `powershell -ExecutionPolicy Bypass -File Tools\check_setup.ps1` until everything passes.
3. Build (the command under **Build** below), or double-click `Wildreach.uproject` and let it build. The first editor
   start compiles shaders for a long time (can be an hour).
4. Check it: `Tools\alltests.ps1 -SkipBuild -Only unit,survival` should pass. Then `Tools\play.ps1 listen` to play.
5. To push your changes, Raven adds your GitHub account under the repo's Settings > Collaborators.

Before changing anything, read `Docs/HANDOFF.md`: how two people share this repo, how a release goes out, and the
known traps. The design docs are in `Docs/design/`. Claude Code reads `CLAUDE.md` by itself, which points to both.

## Play with friends

```
Tools\package.ps1          # -> C:\Dev\WildreachBuild\Windows\Wildreach.exe (+ README.txt for players)
Tools\make_installer.ps1   # -> C:\Dev\WildreachBuild\Wildreach-Setup.exe (one file to send friends) + release\ (what to publish)
```

Players download `Wildreach-Setup.exe` from the latest GitHub release
(https://github.com/RavenArcher17/Survival-Game/releases/latest/download/Wildreach-Setup.exe). Since 0.8.0 the Setup is over GitHub's
2 GiB file limit, so that file is a small program that downloads the Setup in parts (~3.6 GB) and runs it. Double-clicking
it installs to the player's own folder (no admin), adds Desktop and Start Menu shortcuts, installs the VC++ runtime only
if it's missing, and starts the game; a newer Setup updates in place and keeps saves. The shortcuts start
`WildreachUpdater.exe`, which installs any newer GitHub release by itself before starting the game (the main menu
offers **Update now** too), so players only download Setup once. It fetches only the blocks that changed, from the
release's Setup, over 4 connections at once. It isn't code-signed, so Windows may show "Windows
protected your PC": More info, then Run anyway. Everyone runs the game, types a name, picks a
Male or Female body and Fire or Frost. One person clicks **Host** and chooses a world or makes a new one (their PC is the
server; over the internet they forward UDP 7777 to their PC). Everyone else types the host's IP and clicks **Join**. Saves
live on the host, a folder per world (`Wildreach\Saved\Worlds\<world>`: its buildings, characters, clans and settings;
0.5's `Saved\ServerDB` is copied into a world called Island once and kept as the backup). F10 goes back to the menu.

A packaged **dedicated server** needs Unreal built from source: `Tools\build_engine.ps1` (several hours,
~200 GB; log `C:\Dev\UE5Source-build.log`). Until then the host plays and hosts at once.

**Releasing an update:** bump `ProjectVersion` in `Config/DefaultGame.ini` (e.g. 0.2.1), run `Tools\package.ps1` and
`Tools\make_installer.ps1`, then publish a GitHub release tagged `v0.2.1` with every file in `release\` attached
(`gh release create v0.2.1 C:\Dev\WildreachBuild\release\* --target <full commit id> --latest`). Installed copies
update on their next start. Clients and hosts must be on the same version to play together. The full steps, with the
checks before and after publishing, are in `Docs/HANDOFF.md` ("Releasing an update").

Server settings: a world's preset and rules are set on the New world form, and by the host in game (Esc > World). They live
in `Saved/Worlds/<world>/settings.json`: the preset alone, or `{"preset": "custom", "base": "pve", "settings": {...}}` with
what differs from it (the keys in `Data/server_presets.json`, plus `dayMinutes`, `hungerMultiplier`, `creatureNumbers` and
`creatureDifficulty`). A server with no settings file plays `pve` (`-wrdefaultpreset=playtest` makes that 10x XP, as the tests do). `-wrpreset=pvp_standard` (or
`pve`, `casual_coop`) overrides either, and `-wrworld=<name>` picks a dedicated server's world (without it: the map's, so
`Island` on L_Island).

## Build

```
"C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" WildreachEditor Win64 Development -Project="C:\Dev\Wildreach\Wildreach.uproject" -WaitMutex
```

Or double-click `Wildreach.uproject` (it offers to build if binaries are missing).

## Play from the editor build

```
Tools\play.ps1 local -Clients 2   # dedicated server + 2 windowed clients
Tools\play.ps1 listen             # host-and-play
Tools\play.ps1 server             # dedicated server only (port 7777)
Tools\play.ps1 client             # join 127.0.0.1:7777
```

The default map is `/Game/Maps/L_Island`, the 4 × 4 km island. Combat testing happens on `L_CombatArena`
(`play.ps1 -Map arena`). `play.ps1 -Path frost -Name You` picks your main path and keeps your save
(`?Path=` / `?WRName=` / `?Body=f` on the join URL). The main menu only appears when the game runs on its own (`-nomenu` skips it).

Rebuild the island: `Tools\terrain\build_island.ps1 -Force`. Change the trees/rocks/caves/hazards without a rebuild:
`node Tools/terrain/dressing.mjs` (writes `Data/island_dressing.json`). Re-balance the wildlife without a rebuild: edit
`Data/spawn_regions.json` (six regions, each a side and band of the island with a weighted creature list and a population
target; new packs fill a short region away from players and buildings) and the pack sizes in `Data/creatures.json`; a pack
comes out when a player is within 250 m, `wildlife` in `tuning.json`.

### Controls

Every key below is a default: **Esc → Controls** rebinds any of them (saved in `GameUserSettings.ini`,
`[Wildreach.Keys]`), and **H** shows the current ones in game.

| Key | Action |
|---|---|
| WASD / mouse | move / look |
| LMB / R | light / heavy attack |
| RMB (hold) | block; the first moment of a block is a parry |
| C | dodge roll (i-frames) |
| 1–8 / mouse wheel | item hotbar: equip or use what's on the key (drag items onto it in the inventory); the wheel steps along it |
| Q / Z (hold) | ability wheel 1 / 2: pick an ability with the mouse, release to keep it; a tap casts the picked one. Esc → Controls can give each ability its own key instead (or both) |
| Tab | lock on |
| E | interact: stations, chests, doors, beds, crops, pens, Hearth, claim totem, loot bags; on a knocked-out creature, the Taming panel; hold E on your tame for its order wheel |
| I / J / P / K / M | the journal: inventory / crafting / paths (learn nodes, fill the wheels) / life skills (perks) / map (right-click sets a waypoint, shown on the compass; right-click it again clears it) |
| B | build bar: click a piece, then LMB place, R rotate (45° with snap off), F snap on/off, RMB cancel, B leave; the ghost is red with the reason when it won't go. A tab's cards go three at a time (the ‹ › arrows or the wheel); the claim totem and the Hearth are on the Claim tab. Demolish from the bar: aim at your piece, LMB removes it for half back |
| LMB at a tree / rock / shrub | gather wood / stone / fiber (a hatchet or pick in your bag gathers more) |
| G | swap sword-and-shield for the ranged weapon (bow, crossbow, blowgun, spears, bolas) and back |
| with it out: RMB (hold) / LMB / wheel | aim over the shoulder / fire or throw at the crosshair / next ammo (stone, tranq) |
| Shift / Space / V | sprint / jump / first-third person |
| T | chat |
| Esc | close what's open; with nothing open, the game menu (Controls, Video, main menu, quit) |
| F10 | back to the main menu |

### Dev commands (console)
`WRGivePoints fire 30`, `WRAutoSpend fire 30`, `WRLearn fire fire_wall`, `WRCast 3`, `WRSpawn cinderfang 3`,
`WRSpawn vulkarn 1`, `WRBossDmgPct 30 frost`, `WRGive iron_ore 20`, `WREquip copper_sword`, `WRWeapon iron fine 6`,
`WRSkill mining 50`, `WRTameStat`, `WRTorpor 100`, `WRTameGive kibble`, `WRNarcotic`, `WRClan create Name`, `WRHazard`, `WRHeal`, `WRTeleport x y`,
`WRGather tree` (bot gathers: tree / rock / shrub / node / any / off), `WRHour 21` (jump the clock), `WRSpawnAt cinderfang X Y`, `WRCreatureHP rimeclaw 0.3`, `WRTameAll stay`, `WRSky` (log the sky), `WRWildlife` (packs out, what's near),
`WRGive hunting_bow 1`, `WRGive tranq_arrow 20`, `WRRanged 1`, `WRHold 30` (root nearby creatures), `WRClearCreatures`, `WRMenu inventory 3` (open a menu on a line: inventory / build / skills / paths / map / confirm / none),
`WR.ReloadTuning` (re-read `Data/tuning.json` live). Tests can override numbers: `-wrtune=key:value,key:value`.
UI (screenshots and tests): `WRWheel 0 2` (hold a wheel open on a wedge; 2 = tame orders, -1 closes), `WRHelp`,
`WRMenu crafting|settings|hearth 0`, `WRSettings video|controls|listen|key G|cancel`, `WRMainMenu [settings]`,
`WRUISelect ranged`, `WRUIMouse click|rclick|drag ...` (real Slate input), `WRCmd <server command>`,
`WRCmd raid now [warn s] [from bearing]|due|status|plan|end` (creature raids on the nearest claim), `WRCmd craft <recipe> none <times>` (an order at
the station you're at), `WRCmd craftcancel <n>`, `WRCmd crafttake`, `WRCmd saveworld`; `-wrtune=craft.timeScale:0` makes stations instant,
`WRFlow preview death|loading|island|levelup|point|recipe|discover <place>|boss <id>|tame <id>|hint <id>` (the moments between play),
`WRFlow forget` / `hints on|off` / `quiet on|off` (this player's discoveries and hints; moments off for other screenshots), `WRFlow shotondeath 3`,
`WRFlow near tree`, `WRFlow cam X Y Z Yaw Pitch` (try a view, e.g. for the menu backdrop). `-oldui` keeps the
old text HUD.
Sound (`Data/Audio/sounds.json`, WRSound.h): `wr.SoundLog 1` or `-wrsoundlog` (log every sound: event, file, volume,
where; 2 also logs what the minimum gap held back), `WRSoundPlay <event> [2d] [times]`, `WRSoundFootstep` (logs the
surface), `WRSoundStats [reset]` (plays per event + the mixer's state), `WRMusic menu|explore|combat|boss|auto`,
`WRVolume music 0.5`, `WRSoundRecord start|stop <name>` (the mixed output to `Saved/BouncedWavFiles`), `WRSettings audio`.

## Test

`Tools\alltests.ps1` builds and runs everything below in turn (about 90 minutes) and prints a PASS / FAIL table
(`-SkipBuild`, `-Only ranged,tame`). Each bot test ends with its checks (`PASS` / `FAIL` lines) and exits 1 on a failure.
Tests give their server `-wrworld=<name>`, so each keeps its own world folder (`Saved/Worlds/<name>`, off the menu's list
as it has no `info.json`) and they can run side by side.

```
Tools\test.ps1          # automation tests (rules, combat scenarios, ranged items, taming food, creature behaviour, clock, wildlife regions, versions)
Tools\mptest.ps1        # headless server + bots, PvE (-Scenario pvp for duels)
Tools\persisttest.ps1   # save -> server restart -> load
Tools\crafttest.ps1     # smelt, craft, infuse, upgrade, Hearth tiers, sockets, every ranged weapon + ammo, bow wear + repair
Tools\buildtest.ps1     # claims, code locks, raids, collapse, world save
Tools\housetest.ps1     # a two-room, two-storey house through the build ghost: snapping, refusals, stairs, doors, roof
Tools\survivaltest.ps1  # fresh player on the island: gather bare-handed, crude tools, hut + workbench, stone tools
Tools\skytest.ps1       # day and night: sun, moon and exposure at noon / sunset / midnight, clock rate, time kept over a restart (-Shots, -Arena)
Tools\tametest.ps1      # offer food, ride, tranq knockout + effectiveness + narcotic + kibble, eggs, orders, waking loses progress, tames saved (-Shots)
Tools\aitest.ps1        # creature AI: a pack hunt, sleep by day / hunt at night, a hurt creature fleeing, charge / stomp / spit / lunge (-Shots)
Tools\rangedtest.ps1    # every ranged weapon at a rooted Cinderfang: hits, tranq knockout, bola, spear pickup (-Body f)
Tools\wildlifetest.ps1  # island wildlife: a herd comes out when a player arrives (each side), goes quiet, comes back (-Shots)
Tools\updatertest.ps1   # auto-update end to end with fake releases and a local GitHub stand-in (no Unreal needed)
Tools\versiontest.ps1   # another version can't join and the menu says why; the menu offers a newer release (local feed)
Tools\bosstest.ps1      # all six bosses: phases, counterplay, party scaling, 10% loot rule
Tools\bosschasetest.ps1 # a boss chases you well past its arena floor, then resets and walks home when you leave
Tools\socialtest.ps1    # PvP preset, clans, Souls-like death bags, life skills + perks
Tools\flowtest.ps1      # death by creatures: death note, death screen, back after the countdown at your camp; a bed respawn; a hint remembered
Tools\worldstest.ps1    # worlds by clicks on the main menu: two stay separate, rename, delete, back again; the old save copied into Island; the settings screens
Tools\rulestest.ps1     # a world's settings change the game: clock, hunger and thirst, creature numbers and difficulty
Tools\roamtest.ps1      # wildlife regions fill a new world; packs roam, rest, hunt out of sight; an emptied region refills away from players and buildings; wounds and numbers kept through a restart
Tools\spelltest.ps1     # Paths menu learn + the four tree spells
Tools\basetest.ps1      # a base by real input at 16:10: build bar pages and the Claim tab, the Hearth hint, a broken Hearth repaired, a chest renamed, a map waypoint (-Shots)
Tools\raidtest.ps1      # creature raids: the warning, region hunters by Hearth level bite the base and fight, held or timed out, a due raid waits for someone home (-Shots)
Tools\crafttimetest.ps1 # crafting time by clicks at a forge: an order of five one at a time, walked off into the tray and taken, cancelled, saved (-Shots)
Tools\clantest.ps1      # clans by the journal's Clan tab (O), a host and a friend: found, invite (from the players here, by name), remove, take back, leave; an invite turned down, then accepted (-Shots)
Tools\doortest.ps1      # code-lock doors by their keypad, a host and a friend: a code entered (wrong, then right), your own door's code set by holding E, kept out, removed (-Shots); WRKey E hold 0.6 holds a key
Tools\cooptest.ps1      # two players at one base (the friend at 4:3): a shared forge queue, then a raid with its card and tracker (-Shots); bots keep in step with "waitchat <text>"
Tools\terrain\walktest.ps1 / hazardtest.ps1 / island_shots.ps1   # island traversal, lava + ice, screenshots
Tools\audiotest.ps1     # the sound pass played through with sound on: every event logged and checked, beds + music by place / time / fight, the output recorded (-MainMenu)
Tools\uishots.ps1       # a screenshot of every stone-and-leather screen (HUD, wheels, journal tabs, build, storage, Hearth, claim, taming, settings, then the moments between play: death, loading, banners, hints; -MainMenu: the front end; -Flow: just the moments)
Tools\menushots.ps1     # the same for the old text menus (-oldui)
Tools\animshots.ps1     # frame sequences from two angles: blocking, strafing, walking back, attacks and casts on the move, turns, creatures (contact sheets)
Tools\fxshots.ps1       # the effects by day and night: hits, parries, spells, gathering, building, Hearth, lava embers, snow and ash
Tools\worldshots.ps1    # the sea, both biomes at noon / dusk / dawn / night, a base of every piece, the stations, the camera (-Only <section>; all ~35 min)
Tools\benchmark.ps1     # frame time on a fixed walk at Epic and Medium + server load with all wildlife out; appends to Docs\PERFORMANCE.md
```

## Layout

| Path | What |
|---|---|
| `Data/tuning.json` | every gameplay number (starting numbers + placeholders) |
| `Data/server_presets.json` | server settings presets |
| `Data/paths/*.json`, `lifeskills.json` | skill trees, life skills |
| `Data/creatures.json`, `items.json`, `recipes.json`, `pieces.json` | roster + bosses, items, recipes, building pieces |
| `Data/island_dressing.json` | trees, rocks, caves, lava/ice cells (generated) |
| `Data/spawn_regions.json` | wildlife regions: side and band, weighted creatures, population target, the hunters that raid a base there |
| `Data/island_spawns.json` | the old wildlife sites (generated by `Tools/terrain/spawns.mjs`): used by the walk map and tests as good ground |
| `Tools/installer/` | `WildreachSetup.cs` (the one-file installer), `WildreachUpdater.cs` (the shortcut: auto-update) |
| `Source/Wildreach/WRCombatLibrary` | the damage pipeline (block/parry/statuses/combos) |
| `Source/Wildreach/WRAbilities` | all GAS abilities |
| `Source/Wildreach/WRPathTypes`, `WRPathComponent` | trees, rules, progress, grants |
| `Source/Wildreach/WRCreature`, `WRBoss` | creatures, taming, mounts; bosses |
| `Source/Wildreach/WRCrafting`, `WRInventory`, `WRBuilding` | stations + Hearth, items + equipment, building + claims |
| `Source/Wildreach/WRLifeSkills`, `WRSocial` | life skills; clans, PvP rules, safe zones, death penalty |
| `Source/Wildreach/WRWorldDressing` | decoration, caves, biome hazards |
| `Source/Wildreach/WRMainMenu`, `WRPlayerMenus`, `WRHUD` | front end, in-game menu commands, world-space bars and damage numbers |
| `Source/Wildreach/WRUIFlow`, `WRFlowDeath`, `WRUIMotion` | the moments between play: death screen + fades, loading screens, banners, toasts, hints; UI motion |
| `Source/Wildreach/WRPlayerUI`, `WRUI*` | the stone-and-leather Slate UI: style + widget kit (`WRUIStyle`, `WRUIWidgets`), key bindings (`WRKeyBindings`), HUD, wheels, journal tabs, screens (each registers itself by name) |
| `Source/Wildreach/Tests/` | automation tests |
| `Docs/` | technical plan, milestone plans, design review, terrain layout |

## Networking rules

- Server owns gameplay state. Clients send intent (input, RPCs), never results.
- Health/poise/buildup replicate to all; stamina/hunger/thirst/Heat/Chill owner-only.
- Anything that changes movement speed for the player goes through the CMC saved-move flags or runs the same
  deterministic check on the server and the owning client (ice friction).
- Server settings replicate through `AWRGameState`, so client-side rules (lock-on, PvP) match the host.
