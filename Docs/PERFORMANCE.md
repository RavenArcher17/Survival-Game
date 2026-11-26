# Performance

Frame-time numbers for Wildreach, from `Tools\benchmark.ps1` (see its header for the route and options). Run it before
and after anything that could cost frames (animation, sound, effects, world detail, settings) and compare the rows.

## How the benchmark runs

- **Client runs**: a dedicated server and a rendered client at 1920x1080 windowed, frame rate uncapped, VSync off, sound
  on, the editor binary in `-game` (uncooked, so a little slower than a packaged build). Bot commands walk a fixed route,
  the walk test's WalkA: **camp** = 20 s looking around the north camp (WalkA's start, -100400 -129600), **walk** = 90 s
  east along WalkA's line toward the north pass (~400 m, the packs on the way come out, a Basaltback herd passes close),
  **move** = a 2.5 km teleport to the tundra's east camp and 25 s there (terrain and props streaming in). The client's
  CSV profiler (`csvprofile start` / `stop`) records every frame. Epic and Medium (`scalability 3` / `1`), each twice,
  interleaved, a fresh server and world each time.
- **Server runs**: the server with a headless player walking the same stretch (camp, then 60 s of the walk), once with
  the usual wildlife (a pack comes out within 250 m of a player, plus the always-on packs and cave colonies) and once with
  every island pack out (`wildlife.activationRadius` past the island: all 169 creatures, as on a server with players all
  over the island). It captures 5400 frames from boot and is cut to the time the player walked.
- **Machine load**: other agents' builds, editors and renders share this machine (i7-13700K, 24 threads, 32 GB, RTX
  4070 Ti). Each row says what else ran: CPU used by other programs during the run, GPU used by other programs (Windows'
  per-process GPU Engine counters, busiest named) next to this run's own share, and the other Unreal / game /
  shader-compiler / build / Python processes. Rendered runs take the same machine-wide lock as `Tools\uishots.ps1`.
  Numbers from a loaded machine are worse than the game's; compare rows taken under similar load and prefer the best
  consistent pair.

## What the columns mean

- **avg (fps), p95, p99**: frame time in ms over all frames (p95 = 95% of frames were at least this fast).
- **game / draw / GPU**: game thread, render thread and GPU time per frame (ms, averages). The slowest of the three
  sets the frame rate.
- **hitches**: frames over 50 ms / over 100 ms (visible stutters). **worst**: the longest frame.
- **GC**: the longest garbage-collection pause (ms) and how many frames ran GC.
- **memory**: the client's physical memory (peak, from the CSV).
- **phases**: average / p99 frame time in each part of the route; "streaming done" = seconds after the long move until
  nothing was still loading or becoming visible.
- **Max-iter**: `GetSimulationTimeStep() - Max iterations` warnings in the log during the run.
- **Server work**: the game thread's work per frame (sum of its exclusive CSV timings; a dedicated server sleeps the rest
  of each 33 ms frame at 30 Hz), the biggest categories (ms), and ticks per frame.

## Baseline (9c707cb, before the polish pass), what it showed

Read the rows taken on a quiet machine (low "GPU others"); the others show what other agents' renders and the local AI
mesh pipeline (python, up to 58% of the GPU) did to the numbers, not the game.

- **Client frame**: Epic about 8.5 ms (118 fps), p99 about 12 ms; the render thread is the critical path (draw is about
  the whole frame), GPU 7.5 ms at Epic and 4 ms at Medium, game thread 3 ms (1 ms of it Slate UI, 0.1 ms animation).
  About a third of the render thread is waiting for visibility work (`EventWait/Visibility`, 2-3 ms).
- **Hitches**: every run has the same two stalls on the walk, 70-300 ms each, at the same places: synchronous loads
  (`FlushAsyncLoading` in the client log) when Volcanic cave 2 comes within 250 m (the cave mesh is loaded by path when
  its actor arrives) and when the Basaltback herd comes within 150 m (a creature's mesh, clips and materials are loaded
  by path when it's first seen). The editor binary also waits for the mesh's render data there, so a packaged build
  stalls less, but it still loads on the spot.
- **Garbage collection**: one pass every 61 s (engine default `gc.TimeBetweenPurgingPendingKillObjects`), the longest
  12-19 ms. On its own that isn't a visible hitch at this frame rate.
- **Streaming**: after the 2.5 km jump the client had the new World Partition cells in within 0.1-0.25 s (landscape
  proxies 8 -> 15 in one quarter-second sample) and no frame over 36 ms on a quiet machine. Not slow in the editor
  binary; see the streaming notes below.
- **Server**: with the usual wildlife the server works 3-4 ms of each 33 ms frame. With every pack out (169 creatures)
  it's 10-14 ms average, p99 15-28 ms, worst 37-135 ms: TickActors (creature bodies and brains) 6-8 ms and character
  movement 2-3 ms are most of it, and 199 idle ride-camera arms sweep for collision every frame. Bringing all 81 sites
  out at once costs one 412 ms frame (169 spawns), which is what logs the server's `Max iterations` warnings.
- **`GetSimulationTimeStep() - Max iterations 8 hit`**: slow frames, not settings. Character movement splits a frame
  into steps of at most 0.05 s, 8 at most, so it warns when one frame is longer than about 0.4 s and drops the rest of
  that time. Every warning in the logs sits on such a frame: the client's own map load / join (creatures on the client,
  `WRCreature_N ... Walking`), the server catching up a player whose client stalled while loading (`WRCharacter_0
  ... Falling`), and the server's 169-spawn burst. Raising the iteration limit would only hide it and do more work in
  an already slow frame, so the fix is fewer slow frames.

## The perf pass (branch polish/perf): what changed and why

Gameplay is the same: no numbers, rules or behaviour near players changed.

1. **Wildlife cost by distance** (`UWRSignificanceSubsystem`, `Source/Wildreach/WRSignificance.*`, numbers in
   `Data/tuning.json` "significance"). On the authority (dedicated server, listen-server host, or a game on its own) a
   creature further than 200 m from every remote player (350 m from a player on the server's own machine, who has the
   whole island loaded and can see further) ticks its body, its movement and its brain every 0.25 s instead of every
   frame, moves in steps of up to 0.1 s (so a quarter-second tick stays inside the engine's 8 steps), and replication
   looks at it 4 times a second. Inside 180 m it's back to every frame. Why those radii: clients are only sent creatures
   within 150 m (the default net cull distance), so a far creature can't be seen or reached by anyone; it keeps doing
   the same things (wandering, hunting other creatures, sleeping, taming progress) in coarser steps. Bosses and ridden
   creatures always run every frame. Creatures are looked at a slice per frame (each once every 8 frames), which also
   spreads their slow ticks over different frames: the first version switched them all in one frame and they then all
   ticked together, average 5.7 ms but p95 16.7 ms (rows "first version"). On a dedicated server their unused skeletal
   meshes tick at the same slow rate. Results, same build and session, all 169 creatures out: off 14.6 ms average /
   p95 23.6 / p99 30.3 / worst 60 / 6 `Max iterations` warnings, on 6.8 / 10.5 / 12.1 / 50 / none (the base measured
   10.4-13.6 average, p99 14.7-28.5). With the usual wildlife (most packs out are near the player; the always-on packs
   and cave colonies elsewhere are what goes far) 3.2 -> 3.0 ms. Players host games themselves (listen server), so on
   the host this work comes out of the frame they're playing in. `-wrtune=significance.enabled:0` turns it off.
2. **Ride cameras only tick while ridden** (same subsystem, every machine): each creature's ride-camera arm swept for
   collision every frame even with nobody on it, 199 sweeps a frame on the all-out server; now only a creature a player
   controls ticks its arm and camera (checked every frame, so mounting gets its camera at once).
3. **Background preload** (`UWRPreloadSubsystem`, `Source/Wildreach/WRPreload.*`, `Data/preload.json`, tuning
   `preload.enabled`). At map start (behind the main menu or the join) every "/Game/..." path in creatures.json,
   player_art.json and items.json, plus the three cave meshes, is requested as one background load and kept for the
   life of the world: 178 assets, loaded in about 6 s. When a creature, a cave, another player's body or a held weapon
   first shows up, its art is already in memory, so the synchronous loads that stalled the walk are gone. Cost: that art stays in memory for the session (about 220 MB of source assets in the editor; less
   cooked, and textures still stream by mip).

**Result on the client** (rows "perf pass", a quiet machine: GPU used by others 0-1%): no frame over 50 ms in any of
the four runs, and no `FlushAsyncLoading` on the walk any more. Epic 7.7 ms (130 fps) both runs, p99 9.3-9.8, worst
frame 23-28 ms; Medium 5.0-5.3 ms (188-201 fps), p99 6.1-7.5, worst 24-37 ms. The base had 2-6 frames over 50 ms on
every run, at the same two spots on the walk (78 ms on its best Epic run, 43 ms on its quietest Medium run, 150-260 ms
when the machine was busy). The steady frame rate is the same as the base on a quiet machine (none of this is
rendering): the base's best Epic run was 8.45 ms with 23% of the GPU used by others; its Medium 5.0 ms quiet.

**Config settings changed: none.** Each candidate below was checked and left at the engine default because the numbers
didn't call for it or it couldn't be verified in this pass.

## Checked, not changed

- **`Max iterations` warnings**: explained above (slow frames). Fewer slow frames is the fix: the preload removes the
  walk's load stalls, and the significance pass took the all-out server from 4-11 warnings per run to none. The one
  412 ms server frame when all 81 sites come out at once only happens in the stress test (in play a player brings a few
  sites out at a time); spreading spawns over frames would mean changing the spawner in WRCreature.cpp, so it's left.
- **Garbage collection**: incremental reachability (`gc.AllowIncrementalReachability`) is off by default and still
  experimental in 5.8 (it needs every object reference to be tracked; a missed one is a crash), and the measured pauses
  (11-20 ms once a minute) don't justify that risk. Not changed. Note for packaged builds: a packaged *Development*
  build (what `Tools\package.ps1` makes) also runs `gc.VerifyAssumptions` on every pass, which the editor binary in this
  benchmark doesn't; a Shipping build or `gc.VerifyAssumptions=0` drops that cost.
- **World Partition streaming**: L_Island uses the 5.8 default runtime hash (one grid, 128 m cells, loading range
  256 m). In every run the new cells were in within 0.1-0.25 s after the 2.5 km jump, with no frame over ~36 ms on a
  quiet machine, so there was nothing to tune here (`wp.Runtime.MaxLoadingStreamingCells`, the level-streaming time
  slices) without a measurement that shows a problem; raising them blindly trades a later pop-in for bigger frame
  spikes. What does look late after a long move: art loaded on the spot (now preloaded), and in packaged builds PSO
  precaching (below), which holds a mesh back until its shaders are compiled the first time. Beyond 256 m clients draw
  no terrain at all until HLODs are built (an open item already).
- **Far views (0.7)**: a server loads every cell (server streaming is off), so a host always had the whole island; a
  player who joined loaded what was within `world.streamingRangeScale` x 256 m (x4 then: 1 km; at 1.3 km from the
  middle a friend had 59 of the 257 landscape pieces, and the far peaks were missing from their view). Measured on a
  quiet machine, Epic, a joined client (the rows "far views" below): x4 8.33 ms / p99 10.7 / 4,361 MB against x24
  (6 km: the whole island from anywhere) 8.38 ms / p99 10.7 / 4,654 MB, and nothing left to stream in after the 2.5 km
  move. So x24 is the default: the whole island for everyone for about 0.3 GB, and HLODs aren't needed for it.
- **The ice sheet (0.7)** costs nothing measurable: three Epic runs with it at 8.35-8.42 ms (rows "hang check without
  the ash coat") against 8.38 before it, with the tundra camp in the route's "move" part unchanged (7.6 ms).
- **Ash-grey shrubs still hang the GPU (0.7)**: `world.ashCoatMin` 0.85 hung 2 of 3 Epic runs (rows "ash-grey shrubs
  hang check", `DXGI_ERROR_DEVICE_HUNG`, the virtual shadow maps' Nanite `NodeAndClusterCull`), as it hung 4 of 4 in
  0.4; the 5 runs without it that day were all clean. It stays at 0. The same hang turns up now and then elsewhere
  (the menus test's host with two game windows on the GPU, the creature-video and portrait tools), always in that step
  and with the GPU heavily loaded. Looked into 11-19 (phase 2): the NVIDIA Aftermath dumps in all 22 GPU crash folders
  (10-25 to 11-17) say the same thing, and it isn't `NodeAndClusterCull` (that is only in flight beside it): a page
  fault (an MMU read at 0xfffff000, 0x100000000 and the like) in `CullPerPageDrawCommandsCs`, the virtual shadow maps'
  culling of non-Nanite meshes (breadcrumb `RenderVirtualShadowMaps(Non-Nanite) > Batched > CullingPasses`), most
  within the first seconds after a map loads. The root cause is still open (an instance or primitive id out of range,
  the engine's own range check there is debug-only). The workaround: Settings > Video > Shadow method (Classic = no
  virtual shadow maps), turned on by itself at the start after a run whose crash folder says `GPUCrash`
  (`WRReport::ClassicShadows`). Next to try for the cause: `r.Shadow.Virtual.NonNanite.Batch 0`, and moving the
  code-built meshes (land chunks, caves, boss bodies) off the dynamic path.
- **Shader pipeline (PSO) cache for packaged builds**: UE 5.8 already precaches PSOs on D3D12 and holds a mesh back
  until its PSOs are ready (`r.PSOPrecache.ProxyCreationStrategy=1`), so a first-time compile shows as an object
  appearing a moment late rather than a stutter. A bundled cache would cover the rest, but it has to be recorded from
  play and re-recorded whenever materials or effects change, which five agents are doing right now: a cache recorded on
  the base would be stale at merge. Recommended once at release time, after everything is merged:
  1. `Config/DefaultEngine.ini`: `[DevOptions.Shaders]` `NeedsShaderStableKeys=true` (the cook then writes stable
     shader keys, `*.shk`, under `Saved/Cooked/Windows/Wildreach/Metadata/PipelineCaches`), and optionally
     `[ConsoleVariables]` `r.ShaderPipelineCacheTools.IncludeComputePSODuringCook=1` (bundles every compute PSO from
     those keys with no recording; the default 2 bundles only Niagara's).
  2. `Tools\package.ps1`, then play the packaged game with `-logPSO` around the island (camps, the walk, caves, a fight, the menus); it
     writes `Saved/CollectedPSOs/*.rec.upipelinecache`.
  3. `UnrealEditor-Cmd.exe Wildreach.uproject -run=ShaderPipelineCacheTools expand <rec files> <shk files>
     Build/Windows/PipelineCaches/Wildreach_PCD3D_SM6.spc` (and `_SM5`), commit the `.spc` (small), package again: the
     cook builds the bundled cache from it automatically.
  Not set up in this pass because it changes the cook and I couldn't verify a package from this worktree under the
  other agents' load.
- **Cheaper animation for far creatures on clients** (update-rate optimisation): animation is 0.1 ms of the client's
  game thread (clients only have creatures within 150 m), so there's nothing to gain, and it would touch WRCreature,
  which the anim agent is rewriting. Skipped; no WRCreature edit.
- **Client render thread**: the client is render-thread bound and a third of that thread is `EventWait/Visibility`
  (2-3 ms, waiting for the culling / dynamic-mesh tasks). Not changed here (it's the world's content); worth checking
  when the world detail lands: non-Nanite instanced meshes are culled per view on the CPU, Nanite ones on the GPU.
- Seen in the client logs, not mine to fix: `Material /Game/Terrain/M_Rock missing usage flag Nanite! Default Material
  will be used in game` (the cave boulders), and the Slate UI is about 1 ms of the client's game thread.

## Cook pass 2026-11-16: Medium on an 8 GB card, the PSO cache, loading

Research and plan: showcase-notes cooks/cookpass-performance.md. Built and compiled, not measured yet: run the client
benchmark (Epic and Medium) before and after on the same machine and add the rows; an 8 GB card at Medium is the case
this pass is for.

- **First launch**: `UWRPerfSubsystem::TickFirstRun` (the first time the main menu is up; never with `-wrbot`,
  `-unattended`, `-wrnoautoperf` or in the editor) runs the hardware benchmark, then caps by the card's memory
  (`perf.vramTiers`), applies the quality levels only, and saves `[Wildreach.Perf] Picked=1` in GameUserSettings. A
  player whose levels aren't the untouched Epic everywhere keeps them. The benchmark tools never reach it (they pass
  `-wrbot -unattended` and set `scalability` themselves).
- **Texture pool**: `r.Streaming.PoolSize` (set by code, so it outranks the scalability file) = card MB x
  `perf.texturePool.share[level]`, clamped to `min` / `max`; logged as `PERF texture pool N MB`. An 8 GB card: 491 /
  737 / 983 / 1228 MB at Low / Medium / High / Epic (engine: 400 / 600 / 800 / 1000 whatever the card).
- **Graphics memory**: DXGI `QueryVideoMemoryInfo` (local segment) on the adapter the RHI names: `CurrentUsage` of
  `Budget`. Video page meter and the frame time readout (`wr.perfoverlay`, or Settings > Video > Show frame time).
- **Loading cover**: holds for `WRPerf::Ready` = preload done + warm-up drawn + `PipelineStateCache::NumActivePrecacheRequests()
  + FShaderPipelineCache::NumPrecompilesRemaining() == 0`; cells get `flow.streamMaxSeconds`, the rest up to
  `perf.readyMaxSeconds` on a world's first wait, `perf.rewaitMaxSeconds` on later ones (a death, a jump). The client log says which: `FLOW island streamed in, art and shaders ready after N s` or
  `... in, N shaders / art still coming (gave up waiting)`. Under the black cover the pipeline cache runs its fast batch
  size and precache requests the highest priority; in play the background batch size.
- **Warm-up**: `PERF warm-up: drawing N materials behind the cover`, then `PERF warm-up: N materials, F frames, S s
  (done)`. Procedural meshes don't precache PSOs (the plugin has no `CollectPSOPrecacheData`), so this is what keeps
  their first draw of each material out of play. `perf.warmup.enabled 0` turns it off for a comparison.
- **Code-loaded art**: `Data/preload_code.json` (generated by `node Tools/perf/scan_code_assets.mjs`, 44 paths) is in
  preload.json's scan.

### PSO cache

- Per machine (done): `r.ShaderPipelineCache.SaveUserCache=1` (Config/DefaultEngine.ini). A packaged game writes the
  pipeline states it had to compile on the spot to its Saved folder and precompiles them at the next launch, behind
  the menu. Shipping builds had this already; our packages are Development.
- Bundled (set up, not recorded): `NeedsShaderStableKeys=true` makes the cook write `*.shk` under
  `Saved/Cooked/Windows/Wildreach/Metadata/PipelineCaches`. To record: package (`Tools\package.ps1`), run the
  packaged `Wildreach.exe -logPSO`, play the route in `Tools\perf\pso_cache.ps1`'s header (menu and look picker, host, the
  north camp, the herd, a fight with both paths' abilities, a cave, build mode, every screen, a death, the tundra camp,
  each land), quit from the menu, then `Tools\perf\pso_cache.ps1 -Build <package folder>` (expands into
  `Build/Windows/PipelineCaches/Wildreach_PCD3D_SM6.spc` / `_SM5.spc`, which `.gitignore` lets through), commit them and
  package again: the cook bundles them. A stale cache only misses states; it never breaks anything.

## Round island pass 2026-11-24 (L_Wildreach, the first two slices)

Measured in the editor's game, 1600x900, Epic, `t.MaxFPS 0`, at Hearthmoot's plaza looking west and on the meadow
(the scratch scripts behind it: a dedicated server and one bot, `csvprofile` 12 s per spot, `memreport`; a listen-host
variant for playing alone; Unreal Insights traces exported with `UnrealInsights.exe -OpenTraceFile=<utrace> -NoUI
-AutoQuit -ExecOnAnalysisCompleteCmd="TimingInsights.ExportTimerStatistics <csv> -threads=* -sortBy=TotalInclusiveTime
-sortOrder=Descending"`, no quotes round the csv path).

| | city frame / GPU | meadow frame / GPU | memory |
|---|---|---|---|
| joined client, before | 16.06 / 15.12 ms | 12.55 / 11.61 ms | 12.7 GB |
| joined client, after | 10.18 / 9.19 ms | 9.79 / 8.86 ms | 11.9 GB |
| host playing alone, before | 17.66 ms (game thread 17.6) | 15.27 ms | 13.4 GB |
| host playing alone, after | 10.11 ms (game thread 8.8) | 9.94 ms | 12.6 GB |

- **Lumen's card refresh** (`r.LumenScene.SurfaceCache.CardCaptureRefreshFraction=0`, Config/DefaultEngine.ini): the
  surface cache spent an eighth of its capture budget re-capturing cards it had, every frame; with ~118,000 primitive
  groups (every instance of the city's blocks and the dressing) the captures cost 5-7 ms of GPU. `r.LumenScene.DumpStats
  1` shows the counts; `r.LumenScene.SurfaceCache.Freeze 1` gives the most there is to win. 0.02 cost 0.5 ms more than
  0. The "draw" (render thread) time follows the GPU: it waits on it in `EventWait/Visibility`.
- **The city's people** (`AWRWorldNpc` BeginPlay / StepCrowdCost): the survivor's cameras, camera boom (a sweep a
  frame) and dive component off for every NPC; every skinned piece and groom of a townsperson ticks at the body's own
  rate (set together, so they tick in the same frames), not at all when empty or hidden; on the authority the
  movement ticks at the actor's rate for a walker (its input comes from the actor's tick) and at 0.25 s standing.
  Ticks a frame on the host in the city 2,219 -> 460 (skeletal meshes 775 -> 54, grooms 530, cameras 212, booms 106,
  dives 106 -> 0).
- **Cave meshes, one copy of each vertex** (`AWRLandCaves::FinishCube`): the rock section and the ground's lip section
  each got the whole vertex list; split, 3.56 million fewer vertices held (0.8 GB).
- **Checked, not changed**: a static-path proxy for the procedural meshes (ground chunks, caves): same frame time and
  memory, GPU-bound; the people's hair simulation (`r.HairStrands.Simulation 0`): no change; hiding all the people:
  0.4 ms. What's left on the GPU is the renderer's own (Lumen screen probes, TSR, virtual shadow maps, clouds).
  The procedural meshes still keep their vertices on the CPU (~0.9 GB with ~0.3 GB of collision); runtime static
  meshes would drop that but need their collision cooked another way.

## Round island pass 2026-11-25 (the Ancient forest and the Swamp, slices 4-5)

Measured in the editor's game (listen host playing alone), 1600x900, Epic, `t.MaxFPS 0`, `r.VSync 0`, `wr.FrameStats 6`
(frame / GPU ms, 6 s each; the scratch spot list behind it stands the survivor at each place and looks one way):

| spot | before | after |
|---|---|---|
| Hearthmoot's plaza | 10.40 / 9.44 | 9.85 / 8.89 |
| among the forest giants | 13.27 / 12.40 | 12.39 / 11.52 |
| the Great Falls | 9.13 / 8.20 | 8.97 / 8.05 |
| the old growth, on its road | 16.17 / 15.24 | 12.94 / 12.03 |
| the swamp's boardwalks | 11.00 / 9.99 | 9.98 / 9.03 |
| the Hanging Cypress | 13.39 / 12.48 | 11.59 / 10.65 |

- **The sun's shadow pages** (`Config/DefaultScalability.ini`, ShadowQuality@3): `ProfileGPU` on the old growth's
  road put 6.2 of its 15.3 ms in ShadowDepths, nearly all of it Nanite's software rasteriser drawing the scanned trees
  into the virtual shadow maps. The engine's Epic sets `r.Shadow.Virtual.ResolutionLodBiasDirectional` -1.5; at -1 /
  -0.5 / 0 the road was 13.4 / 12.1 / 11.3 ms GPU, and side by side under the canopy the four read the same: -0.5.
- **The scans' sway** (`AWRDressing::MakeMeshPart`, `world.swayDistance` 50 m): a swaying mesh redraws its shadow
  pages every frame; still past 50 m: 0.8 ms on the road.
- **Memory**: the forest's rock walls on its cliffs only (slopeRock `rockWallFrom` 52; its basalt keeps 44): 14.28 GB
  -> 12.62 GB in the forest (procedural meshes 1.98 -> 1.22 GB, body setups 462 -> 278 MB), as before the two slices.

## Round island finish 2026-11-26 (the Ancient forest and the Swamp, slices 4-5)

Tools/wildtest.ps1 (a dedicated server and a rendered walker, 1600x900, Epic; frame / GPU ms over 6 s), the GPU to
itself: the old growth's road 13.13 / 12.22 (13.57 / 12.65 the day before), the swamp's boardwalks 9.95 / 9.02 (10.19 /
9.21). Memory (`memreport -full` on a client): the forest 12.78 GB (12.62: the scanned crowns out to 140 m, the kit
bark's texture held whole); the swamp, walked to from the forest, 13.90 GB (most of the rise the ground's collision for
both lands, BodySetup 268 -> 432 MB).
- **No non-Nanite meshes in the sun's coarse shadow pages** (`Config/DefaultEngine.ini`
  `r.Shadow.Virtual.NonNanite.IncludeInCoarsePages=0`): the shadows' non-Nanite culling page-faulted the GPU looking
  out over the swamp from a height (twice in four spots); 53 + 30 + 14 views in a row ran clean after, and the coarse
  pages are cheaper.
- **The swamp's water mats** as one contour surface a kind and chunk (WRSwampWorld): 137k triangles in 46 parts (53k
  square planes, 106k triangles, in 44 instanced parts before).

## Client runs

| Date | Build | Level | Run | avg ms (fps) | p95 | p99 | game | draw | GPU | hitches >50 / >100 | worst ms | GC worst ms (frames) | memory | phases avg/p99 ms | Max-iter | load |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 2026-10-26 23:53 | baseline 9c707cb | epic | 1 | 8.45 (118 fps) | 10.3 | 11.7 | 3.3 | 8.4 | 7.5 | 2 / 0 | 78 | 16.6 (9) | 4406 MB | camp 8.0/10.0, walk 8.7/11.9, move 8.0/10.5 (streaming done 0.1 s) | 0 | CPU others 41%, GPU others 23% (Wildreach 13, python 11) (this run 59%); other: 1 UE, 2 game, 0 SCW, 1 build, 2 py |
| 2026-10-26 23:53 | baseline 9c707cb | medium | 1 | 10.94 (91 fps) | 10.3 | 20.2 | 3.1 | 10.9 | 8.2 | 127 / 65 | 1,482 | 17.3 (9) | 4774 MB | camp 955.2/1,057.7, walk 13.8/80.7, move 6.7/11.3 (streaming done 23.2 s) | 0 | CPU others 34%, GPU others 55% (python 26, pid 12332 14, Wildreach 12) (this run 34%); other: 0 UE, 2 game, 0 SCW, 1 build, 2 py |
| 2026-10-26 23:53 | baseline 9c707cb | epic | 2 | 39.35 (25 fps) | 187.1 | 388.2 | 3.2 | 39.3 | 35.7 | 420 / 260 | 4,918 | 14.9 (12) | 5300 MB | camp 28.5/199.7, walk 27.6/356.9, move 207.1/403.5 (streaming done 25.1 s) | 0 | CPU others 31%, GPU others 68% (python 51, Wildreach 8, pid 2492 7) (this run 23%); other: 0 UE, 2 game, 0 SCW, 1 build, 2 py |
| 2026-10-26 23:53 | baseline 9c707cb | medium | 2 | 13.64 (73 fps) | 15.6 | 23.0 | 3.1 | 13.6 | 4.4 | 0 / 0 | 46 | 12.1 (7) | 4560 MB | camp 13.0/23.0, walk 13.8/23.1, move 13.6/17.4 (streaming done 0.2 s) | 0 | CPU others 17%, GPU others 64% (python 58, Wildreach 5) (this run 32%); other: 0 UE, 2 game, 0 SCW, 0 build, 2 py |
| 2026-10-27 03:44 | baseline 9c707cb, quiet re-run | epic | 1 | 13.30 (75 fps) | 17.9 | 22.1 | 3.3 | 13.3 | 12.0 | 6 / 1 | 152 | 19.7 (8) | 3703 MB | camp 8.9/19.2, walk 14.9/22.5, move 13.5/20.5 (streaming done 0.2 s) | 0 | CPU others 44%, GPU others 20% (UnrealEditor 19) (this run 43%); other: 2 UE, 1 game, 0 SCW, 0 build, 2 py |
| 2026-10-27 03:44 | baseline 9c707cb, quiet re-run | medium | 1 | 6.16 (162 fps) | 11.6 | 13.5 | 2.9 | 6.2 | 4.7 | 5 / 1 | 258 | 13.8 (7) | 3659 MB | camp 5.0/6.2, walk 6.0/13.6, move 8.5/13.8 (streaming done 0.1 s) | 0 | CPU others 23%, GPU others 15% (UnrealEditor 9, pid 25636 5) (this run 59%); other: 2 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 03:44 | baseline 9c707cb, quiet re-run | epic | 2 | 13.85 (72 fps) | 17.1 | 22.2 | 3.1 | 13.8 | 12.5 | 5 / 0 | 91 | 18.1 (7) | 3776 MB | camp 10.8/22.4, walk 14.9/22.4, move 13.5/18.0 (streaming done 0.2 s) | 0 | CPU others 27%, GPU others 24% (UnrealEditor 22) (this run 47%); other: 2 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 03:44 | baseline 9c707cb, quiet re-run | medium | 2 | 5.02 (199 fps) | 5.7 | 6.2 | 2.8 | 5.0 | 3.9 | 0 / 0 | 43 | 10.8 (6) | 3591 MB | camp 4.9/6.1, walk 5.1/6.3, move 4.9/6.0 (streaming done 0.1 s) | 0 | CPU others 16%, GPU others 0% (this run 67%); other: 0 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 08:40 | perf pass | epic | 1 | 7.71 (130 fps) | 8.8 | 9.8 | 3.1 | 7.7 | 7.0 | 0 / 0 | 28 | 11.9 (6) | 4135 MB | camp 7.5/9.2, walk 7.9/10.0, move 7.3/9.0 (streaming done 0.1 s) | 0 | CPU others 21%, GPU others 0% (this run 73%); other: 1 UE, 1 game, 0 SCW, 1 build, 0 py |
| 2026-10-27 08:40 | perf pass | medium | 1 | 4.97 (201 fps) | 5.7 | 6.1 | 2.8 | 5.0 | 3.9 | 0 / 0 | 24 | 11.8 (6) | 3923 MB | camp 4.9/6.0, walk 5.0/6.2, move 4.9/6.0 (streaming done 0.1 s) | 0 | CPU others 14%, GPU others 0% (this run 64%); other: 0 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 08:40 | perf pass | epic | 2 | 7.68 (130 fps) | 8.6 | 9.3 | 2.9 | 7.7 | 7.0 | 0 / 0 | 23 | 11.2 (6) | 4085 MB | camp 7.6/9.1, walk 7.8/9.4, move 7.3/8.7 (streaming done 0.1 s) | 0 | CPU others 21%, GPU others 1% (this run 70%); other: 0 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 08:40 | perf pass | medium | 2 | 5.32 (188 fps) | 6.5 | 7.5 | 3.0 | 5.3 | 3.9 | 0 / 0 | 37 | 19.1 (5) | 4043 MB | camp 5.2/7.4, walk 5.4/7.7, move 5.2/6.7 (streaming done 0.1 s) | 0 | CPU others 25%, GPU others 0% (this run 64%); other: 0 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 10:03 | 0.4.0 merged polish | epic | 1 | 8.26 (121 fps) | 9.3 | 9.9 | 3.4 | 8.2 | 7.5 | 0 / 0 | 24 | 11.1 (5) | 4175 MB | camp 8.2/9.8, walk 8.4/10.0, move 7.8/9.3 (streaming done 0.2 s) | 0 | CPU others 13%, GPU others 0% (this run 68%); other: 0 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 10:03 | 0.4.0 merged polish | medium | 1 | 5.65 (177 fps) | 6.5 | 7.0 | 3.2 | 5.6 | 4.2 | 0 / 0 | 24 | 12.6 (6) | 4077 MB | camp 5.6/7.0, walk 5.7/7.0, move 5.6/7.0 (streaming done 0.1 s) | 0 | CPU others 14%, GPU others 0% (this run 59%); other: 0 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 10:03 | 0.4.0 merged polish | epic | 2 | 8.24 (121 fps) | 9.3 | 9.9 | 3.4 | 8.2 | 7.5 | 0 / 0 | 26 | 13.5 (5) | 4159 MB | camp 8.2/9.7, walk 8.4/10.0, move 7.8/9.4 (streaming done 0.2 s) | 0 | CPU others 13%, GPU others 0% (this run 67%); other: 0 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 10:03 | 0.4.0 merged polish | medium | 2 | 5.67 (176 fps) | 6.5 | 7.0 | 3.2 | 5.7 | 4.2 | 0 / 0 | 25 | 13.8 (5) | 4088 MB | camp 5.6/6.9, walk 5.7/7.1, move 5.6/7.1 (streaming done 0.1 s) | 0 | CPU others 15%, GPU others 0% (this run 59%); other: 0 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 11:50 | 0.4.0 + distance, exposure, rescue | epic | 1 | 8.21 (122 fps) | 9.4 | 10.3 | 3.5 | 8.2 | 7.5 | 0 / 0 | 32 | 12.9 (14) | 4330 MB | camp 8.2/9.8, walk 8.4/10.4, move 7.7/10.2 (streaming done 0.6 s) | 0 | CPU others 13%, GPU others 0% (this run 69%); other: 0 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 11:50 | 0.4.0 + distance, exposure, rescue | medium | 1 | 5.74 (174 fps) | 6.5 | 7.2 | 3.4 | 5.7 | 4.1 | 0 / 0 | 41 | 10.7 (12) | 4206 MB | camp 5.7/7.0, walk 5.8/7.1, move 5.8/7.4 (streaming done 0.6 s) | 0 | CPU others 14%, GPU others 0% (this run 58%); other: 0 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 22:45 | feedback pass (0.5.0), quiet machine | epic | 1 | 0.86 (1,159 fps) | 8.0 | 9.0 | 80.2 | 136.7 | 65.4 | 0 / 0 | 12 | 0.0 (0) | 19145 MB | camp 0.9/9.0, walk -/-, move -/- (streaming done - s) | 0 | CPU others 6%, GPU others 1% (this run 55%); other: 0 UE, 0 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 22:45 | feedback pass (0.5.0), quiet machine | epic | 2 | 8.44 (118 fps) | 9.8 | 10.8 | 3.4 | 8.4 | 7.7 | 0 / 0 | 39 | 11.9 (12) | 4303 MB | camp 8.2/9.7, walk 8.7/11.0, move 7.7/10.1 (streaming done 0.6 s) | 0 | CPU others 6%, GPU others 0% (this run 70%); other: 0 UE, 0 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 22:45 | feedback pass (0.5.0), quiet machine | epic | 3 | 0.86 (1,160 fps) | 8.1 | 8.9 | 58.2 | 87.4 | 146.0 | 0 / 0 | 14 | 0.0 (0) | 19280 MB | camp 0.9/8.9, walk -/-, move -/- (streaming done - s) | 0 | CPU others 7%, GPU others 1% (this run 53%); other: 0 UE, 0 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 22:59 | r.Nanite.Tessellation=0 (GPU hang check) | epic | 1 | 8.34 (120 fps) | 9.7 | 10.7 | 3.4 | 8.3 | 7.6 | 0 / 0 | 39 | 18.1 (13) | 4382 MB | camp 8.1/9.7, walk 8.6/10.9, move 7.7/9.8 (streaming done 0.6 s) | 0 | CPU others 6%, GPU others 0% (this run 70%); other: 0 UE, 0 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 22:59 | r.Nanite.Tessellation=0 (GPU hang check) | epic | 2 | 8.31 (120 fps) | 9.7 | 10.7 | 3.5 | 8.3 | 7.6 | 0 / 0 | 38 | 10.6 (12) | 4395 MB | camp 8.0/9.5, walk 8.6/10.8, move 7.6/9.9 (streaming done 0.6 s) | 0 | CPU others 8%, GPU others 0% (this run 68%); other: 0 UE, 0 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 22:59 | r.Nanite.Tessellation=0 (GPU hang check) | epic | 3 | 8.36 (120 fps) | 9.7 | 10.7 | 3.4 | 8.3 | 7.6 | 0 / 0 | 45 | 17.1 (12) | 4349 MB | camp 8.2/9.7, walk 8.6/10.8, move 7.7/10.1 (streaming done 0.7 s) | 0 | CPU others 6%, GPU others 0% (this run 68%); other: 0 UE, 0 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 22:59 | r.Nanite.Tessellation=0 (GPU hang check) | epic | 4 | 8.34 (120 fps) | 9.7 | 10.8 | 3.5 | 8.3 | 7.6 | 0 / 0 | 38 | 12.9 (14) | 4429 MB | camp 8.1/9.7, walk 8.6/10.9, move 7.7/10.1 (streaming done 0.6 s) | 0 | CPU others 6%, GPU others 0% (this run 67%); other: 0 UE, 0 game, 0 SCW, 0 build, 0 py |
| 2026-11-06 10:10 | 0.6 roaming wildlife, herds up to 12 | epic | 1 | 8.38 (119 fps) | 9.8 | 10.8 | 3.7 | 8.4 | 7.7 | 0 / 0 | 43 | 12.2 (14) | 4344 MB | camp 8.1/9.9, walk 8.7/10.9, move 7.7/10.2 (streaming done 0.7 s) | 0 | CPU others 6%, GPU others 0% (this run 71%); other: 0 UE, 0 game, 0 SCW, 0 build, 0 py |
| 2026-11-06 10:10 | 0.6 roaming wildlife, herds up to 12 | medium | 1 | 5.44 (184 fps) | 6.3 | 6.9 | 3.3 | 5.4 | 4.2 | 1 / 1 | 141 | 15.8 (13) | 4320 MB | camp 5.4/6.8, walk 5.5/6.8, move 5.3/7.1 (streaming done 0.6 s) | 0 | CPU others 7%, GPU others 1% (this run 67%); other: 0 UE, 0 game, 0 SCW, 0 build, 0 py |
| 2026-11-06 10:10 | 0.6 roaming wildlife, herds up to 12 | epic | 2 | 8.35 (120 fps) | 9.7 | 10.8 | 3.6 | 8.3 | 7.6 | 0 / 0 | 36 | 11.4 (11) | 4357 MB | camp 8.1/9.6, walk 8.6/10.9, move 7.7/9.8 (streaming done 0.7 s) | 0 | CPU others 6%, GPU others 1% (this run 67%); other: 0 UE, 0 game, 0 SCW, 0 build, 0 py |
| 2026-11-06 10:10 | 0.6 roaming wildlife, herds up to 12 | medium | 2 | 5.56 (180 fps) | 6.4 | 7.0 | 3.4 | 5.5 | 4.2 | 0 / 0 | 33 | 11.0 (14) | 4385 MB | camp 5.4/6.8, walk 5.6/7.0, move 5.5/7.4 (streaming done 0.6 s) | 0 | CPU others 11%, GPU others 1% (this run 61%); other: 0 UE, 0 game, 0 SCW, 0 build, 1 py |
| 2026-11-06 10:13 | 0.6 stress: packs out within 600 m (wildlife.activationRadius:60000) | epic | 1 | 10.90 (92 fps) | 10.3 | 15.9 | 3.8 | 10.9 | 9.8 | 88 / 76 | 1,073 | 20.1 (13) | 4361 MB | camp 13.1/145.3, walk 11.9/19.0, move 8.1/11.0 (streaming done 7.8 s) | 0 | CPU others 22%, GPU others 22% (pid 20840 8, pid 7424 7, UnrealEditor 7) (this run 50%); other: 1 UE, 0 game, 0 SCW, 0 build, 0 py |
| 2026-11-07 23:18 | far views: before, ground to 1 km (x4) | epic | 1 | 8.33 (120 fps) | 9.7 | 10.7 | 3.7 | 8.3 | 7.6 | 0 / 0 | 39 | 11.0 (13) | 4361 MB | camp 8.1/9.6, walk 8.6/10.9, move 7.6/9.9 (streaming done 0.6 s) | 0 | CPU others 7%, GPU others 0% (this run 70%); other: 0 UE, 0 game, 0 SCW, 0 build, 0 py |
| 2026-11-07 23:21 | far views: whole island (x24) (world.streamingRangeScale:24) | epic | 1 | 8.38 (119 fps) | 9.7 | 10.7 | 3.7 | 8.4 | 7.7 | 0 / 0 | 24 | 12.9 (3) | 4654 MB | camp 8.2/9.8, walk 8.7/10.8, move 7.7/9.4 (streaming done 0.0 s) | 0 | CPU others 6%, GPU others 1% (this run 71%); other: 0 UE, 0 game, 0 SCW, 0 build, 0 py |
| 2026-11-08 00:16 | ash-grey shrubs hang check (with the new ice) (world.ashCoatMin:0.85) | epic | 1 | 8.35 (120 fps) | 9.7 | 10.6 | 3.9 | 8.3 | 7.6 | 0 / 0 | 24 | 13.0 (4) | 4697 MB | camp 8.1/9.6, walk 8.7/10.8, move 7.6/9.5 (streaming done 0.0 s) | 0 | CPU others 6%, GPU others 0% (this run 72%); other: 0 UE, 0 game, 0 SCW, 0 build, 0 py |
| 2026-11-08 00:16 | ash-grey shrubs hang check (with the new ice) (world.ashCoatMin:0.85) | epic | 2 | 0.37 (2,673 fps) | 0.0 | 8.3 | 4.6 | 5.9 | 11.2 | 0 / 0 | 12 | 0.0 (0) | 18809 MB | camp 0.4/8.3, walk -/-, move -/- (streaming done - s) | 0 | CPU others 8%, GPU others 0% (this run 56%); other: 0 UE, 0 game, 0 SCW, 0 build, 0 py |
| 2026-11-08 00:16 | ash-grey shrubs hang check (with the new ice) (world.ashCoatMin:0.85) | epic | 3 | - (- fps) | - | - | - | - | - |  /  | - | - () |  MB | camp -/-, walk -/-, move -/- (streaming done - s) | 0 | CPU others 6%, GPU others 1% (this run 60%); other: 0 UE, 0 game, 0 SCW, 0 build, 0 py |
| 2026-11-08 00:25 | hang check without the ash coat (the new ice in) | epic | 1 | 8.40 (119 fps) | 9.7 | 10.7 | 3.8 | 8.4 | 7.7 | 0 / 0 | 26 | 12.7 (4) | 4566 MB | camp 8.2/9.7, walk 8.7/10.8, move 7.6/9.4 (streaming done 0.0 s) | 0 | CPU others 5%, GPU others 0% (this run 71%); other: 0 UE, 0 game, 0 SCW, 0 build, 0 py |
| 2026-11-08 00:25 | hang check without the ash coat (the new ice in) | epic | 2 | 8.42 (119 fps) | 9.8 | 10.7 | 4.0 | 8.4 | 7.7 | 0 / 0 | 23 | 12.2 (5) | 4814 MB | camp 8.2/9.8, walk 8.7/11.0, move 7.7/9.4 (streaming done 0.0 s) | 0 | CPU others 7%, GPU others 0% (this run 68%); other: 0 UE, 0 game, 0 SCW, 0 build, 0 py |
| 2026-11-08 00:25 | hang check without the ash coat (the new ice in) | epic | 3 | 8.35 (120 fps) | 9.7 | 10.6 | 3.8 | 8.3 | 7.6 | 0 / 0 | 23 | 12.2 (5) | 4751 MB | camp 8.1/10.0, walk 8.6/10.8, move 7.6/9.5 (streaming done 0.0 s) | 0 | CPU others 6%, GPU others 0% (this run 69%); other: 0 UE, 0 game, 0 SCW, 0 build, 0 py |
<!-- client rows -->

## Server runs

| Date | Build | Scenario | Creatures out | work avg ms | p95 | p99 | worst | frames >50 ms | top categories (ms) | ticks | memory | Max-iter | load |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 2026-10-26 22:40 | baseline 9c707cb, first run | usual wildlife (packs within 250 m) | 7 in 3 packs | 2.97 | 3.97 | 5.03 | 41 | 0 | TickActors 0.94, ServerReplicateActors 0.36, CharacterMovement 0.34, HandleRPC 0.28, Physics 0.25, NetworkIncoming 0.11 | ticks/frame 272 (creature 26, movement 33, spring arm 33) | 2036 MB | 0 | CPU others not sampled; other: 0 UE, 2 game, 0 SCW, 0 build, 3 py |
| 2026-10-26 22:40 | baseline 9c707cb, first run | every pack out (169 creatures) | 169 in 81 packs | 13.63 | 20.80 | 28.47 | 135 | 4 | TickActors 7.84, CharacterMovement 2.87, ServerReplicateActors 0.72, Physics 0.44, QueueTicks 0.4, HandleRPC 0.31 | ticks/frame 1,597 (creature 192, movement 199, spring arm 199) | 1999 MB | 11 | CPU others not sampled; other: 2 UE, 2 game, 0 SCW, 0 build, 2 py |
| 2026-10-26 23:53 | baseline 9c707cb | usual wildlife (packs within 250 m) | 7 in 3 packs | 3.82 | 6.26 | 10.45 | 72 | 5 | TickActors 1.33, CharacterMovement 0.52, ServerReplicateActors 0.42, HandleRPC 0.36, Physics 0.24, NetworkIncoming 0.14 | ticks/frame 272 (creature 26, movement 33, spring arm 33) | 1991 MB | 0 | CPU others 26%; other: 0 UE, 2 game, 0 SCW, 0 build, 2 py |
| 2026-10-26 23:53 | baseline 9c707cb | every pack out (169 creatures) | 169 in 81 packs | 10.42 | 13.28 | 14.74 | 37 | 0 | TickActors 5.91, CharacterMovement 2.15, ServerReplicateActors 0.54, Physics 0.37, QueueTicks 0.31, HandleRPC 0.26 | ticks/frame 1,597 (creature 192, movement 199, spring arm 199) | 2010 MB | 4 | CPU others 29%; other: 0 UE, 2 game, 0 SCW, 0 build, 2 py |
| 2026-10-27 04:03 | perf pass, first version (slow ticks not spread) | usual wildlife (packs within 250 m) | 7 in 3 packs | 2.62 | 4.05 | 5.90 | 29 | 0 | TickActors 0.66, ServerReplicateActors 0.38, HandleRPC 0.31, Physics 0.23, CharacterMovement 0.23, NetworkIncoming 0.12 | ticks/frame 108 (creature 0, movement 7, spring arm 1) | 0 MB | 0 | CPU others 22%; other: 2 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 04:03 | perf pass, first version (slow ticks not spread) | every pack out (169 creatures) | 169 in 81 packs | 5.65 | 16.68 | 27.92 | 54 | 1 | TickActors 2.62, CharacterMovement 0.77, ServerReplicateActors 0.41, HandleRPC 0.31, Physics 0.29, QueueTicks 0.24 | ticks/frame 439 (creature 0, movement 7, spring arm 1) | 2037 MB | 0 | CPU others 27%; other: 2 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 04:10 | perf pass build, systems off (significance.enabled:0,preload.enabled:0) | usual wildlife (packs within 250 m) | 17 in 7 packs | 3.18 | 6.03 | 8.02 | 47 | 3 | TickActors 0.99, CharacterMovement 0.51, ServerReplicateActors 0.37, HandleRPC 0.26, Physics 0.23, QueueTicks 0.11 | ticks/frame 310 (creature 36, movement 43, spring arm 1) | 2047 MB | 0 | CPU others 24%; other: 2 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 04:10 | perf pass build, systems off (significance.enabled:0,preload.enabled:0) | every pack out (169 creatures) | 169 in 81 packs | 14.56 | 23.56 | 30.28 | 60 | 1 | TickActors 7.61, CharacterMovement 3.75, ServerReplicateActors 0.75, QueueTicks 0.5, Physics 0.47, HandleRPC 0.34 | ticks/frame 1,399 (creature 192, movement 199, spring arm 1) | 2023 MB | 6 | CPU others 21%; other: 2 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 04:17 | perf pass (sliced) | usual wildlife (packs within 250 m) | 17 in 7 packs | 2.97 | 4.53 | 5.05 | 31 | 0 | TickActors 0.82, ServerReplicateActors 0.38, CharacterMovement 0.34, HandleRPC 0.32, Physics 0.23, NetworkIncoming 0.13 | ticks/frame 128 (creature 0, movement 7, spring arm 1) | 0 MB | 0 | CPU others 21%; other: 2 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 04:17 | perf pass (sliced) | every pack out (169 creatures) | 169 in 81 packs | 6.82 | 10.47 | 12.12 | 50 | 1 | TickActors 3.15, CharacterMovement 1.11, ServerReplicateActors 0.47, HandleRPC 0.35, QueueTicks 0.28, Physics 0.28 | ticks/frame 439 (creature 0, movement 7, spring arm 1) | 0 MB | 0 | CPU others 28%; other: 2 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 10:03 | 0.4.0 merged polish | usual wildlife (packs within 250 m) | 7 in 3 packs | 2.03 | 2.43 | 3.28 | 24 | 0 | TickActors 0.44, ServerReplicateActors 0.29, HandleRPC 0.23, Physics 0.22, CharacterMovement 0.17, WorldTickMisc 0.09 | ticks/frame 76 (creature 0, movement 7, spring arm 0) | 0 MB | 0 | CPU others 12%; other: 0 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 10:03 | 0.4.0 merged polish | every pack out (169 creatures) | 169 in 81 packs | 4.23 | 5.26 | 7.33 | 27 | 0 | TickActors 1.77, CharacterMovement 0.6, ServerReplicateActors 0.32, Physics 0.26, HandleRPC 0.24, WorldTickMisc 0.21 | ticks/frame 241 (creature 0, movement 7, spring arm -) | 0 MB | 0 | CPU others 12%; other: 0 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 11:50 | 0.4.0 + distance, exposure, rescue | usual wildlife (packs within 250 m) | 7 in 3 packs | 2.05 | 2.48 | 3.50 | 24 | 0 | TickActors 0.44, ServerReplicateActors 0.3, HandleRPC 0.23, Physics 0.23, CharacterMovement 0.16, WorldTickMisc 0.09 | ticks/frame 76 (creature 0, movement 7, spring arm 0) | 0 MB | 0 | CPU others 11%; other: 0 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 11:50 | 0.4.0 + distance, exposure, rescue | every pack out (169 creatures) | 169 in 81 packs | 4.21 | 5.32 | 6.70 | 27 | 0 | TickActors 1.77, CharacterMovement 0.57, ServerReplicateActors 0.32, Physics 0.25, HandleRPC 0.23, WorldTickMisc 0.21 | ticks/frame 241 (creature 0, movement 7, spring arm 0) | 0 MB | 0 | CPU others 10%; other: 0 UE, 1 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 22:45 | feedback pass (0.5.0), quiet machine | usual wildlife (packs within 250 m) | 20 in 9 packs | 2.16 | 2.90 | 3.98 | 24 | 0 | TickActors 0.59, ServerReplicateActors 0.31, HandleRPC 0.22, Physics 0.19, CharacterMovement 0.17, WorldTickMisc 0.09 | ticks/frame 90 (creature 1, movement 8, spring arm 0) | 0 MB | 0 | CPU others 6%; other: 0 UE, 0 game, 0 SCW, 0 build, 0 py |
| 2026-10-27 22:45 | feedback pass (0.5.0), quiet machine | every pack out (169 creatures) | 328 in 156 packs | 6.46 | 9.15 | 10.51 | 32 | 0 | TickActors 3.54, CharacterMovement 0.93, ServerReplicateActors 0.33, WorldTickMisc 0.28, Physics 0.23, HandleRPC 0.21 | ticks/frame 404 (creature 1, movement 8, spring arm 0) | 0 MB | 0 | CPU others 5%; other: 0 UE, 0 game, 0 SCW, 0 build, 0 py |
| 2026-11-06 10:10 | 0.6 roaming wildlife, herds up to 12 | usual wildlife (packs within 250 m) | 29 in 8 packs | 2.37 | 2.92 | 4.21 | 24 | 0 | TickActors 0.63, ServerReplicateActors 0.32, CharacterMovement 0.24, HandleRPC 0.22, Physics 0.21, WorldTickMisc 0.11 | ticks/frame 98 (creature 1, movement 8, spring arm 0) | 0 MB | 0 | CPU others 10%; other: 0 UE, 0 game, 0 SCW, 0 build, 1 py |
| 2026-11-06 10:10 | 0.6 roaming wildlife, herds up to 12 | every pack out | 432 in 156 packs | 8.35 | 11.30 | 14.03 | 29 | 0 | TickActors 4.55, CharacterMovement 1.5, ServerReplicateActors 0.37, WorldTickMisc 0.36, Physics 0.27, RecordTickCountsToCSV 0.26 | ticks/frame 504 (creature 0, movement 7, spring arm 0) | 0 MB | 1 | CPU others 10%; other: 0 UE, 0 game, 0 SCW, 0 build, 1 py |
<!-- server rows -->
