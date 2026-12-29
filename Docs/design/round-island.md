# The round island: layout for sign-off (phase 3, step 1)

Plan phase 3 ("One big world") starts by laying the island out to scale for Raven's OK, before any ground is built.
This is that layout. The numbers come from `Tools/terrain/round_island.mjs`, which writes
`Tools/terrain/round_island_layout.json` (every number the build scripts will use: coast, land outlines, borders,
roads, camps, places) and `round_island_map.svg` beside this file. To change the layout, change the script's inputs and
run it again: `node Tools/terrain/round_island.mjs`.

![The round island to scale](round_island_map.svg)

## What it follows

- **Raven's answers (11-18, the plan doc):** a round island with Hearthmoot in the middle; nine surface lands sized like
  Aaron's lands; 10 to 12 km across, every land scaled up by the same amount (about double the area); open, blended
  borders; easy at the coast, harder inland, guarded roads to the city, bosses off the roads; the sky islands over the
  north, the Crystal caves under the north-east, the Fungal caverns under the south-west; the Ocean all round; Wind,
  Spore and Arcane players wake inside their layer; each land's half of its old pass becomes its road's works (fort,
  champion, mouth shrine); the Old Island stays its own map.
- **Raven 11-19:** the first layout (straight slices meeting at the city) looked too much like a pie. From four sketches
  Raven picked: borders that wander, a rugged coast, roads that join, and Hearthmoot in **a green meadow with a lake on
  the Ocean side**, so no land narrows to a point at the city.
- **Aaron's land sizes** (`Docs/design/cooks/world-map.md` 2.2), times two.

## The lands

Clockwise from the north-west. Bearings are degrees clockwise from north (where each land meets the coast); the bands
are equal depths between the meadow's edge and the coast.

| Land | Path | Aaron's km² | Now km² | Coast | Coast length | Coast / midlands / inland km² | Shares a main road with |
|---|---|---|---|---|---|---|---|
| Storm peaks | Lightning | 5.5 | 11.0 | 279–323° | 4.2 km | 5.1 / 3.3 / 2.5 | Desert |
| Desert | Sun | 6.5 | 13.0 | 323–16° | 5.1 km | 6.0 / 4.4 / 2.6 | Storm peaks |
| Ancient forest | Nature | 7.0 | 14.0 | 16–73° | 5.5 km | 6.8 / 4.7 / 2.5 | Frozen tundra |
| Frozen tundra | Frost | 5.0 | 10.0 | 73–113° | 3.8 km | 4.4 / 3.3 / 2.2 | Ancient forest |
| Swamp | Blood | 4.0 | 8.0 | 113–146° | 3.3 km | 3.8 / 2.5 / 1.8 | Ocean & reefs |
| Ocean & reefs (shore) | Tide | 3.0 | 6.0 | 146–174° | 2.6 km | 3.0 / 1.9 / 1.1 | Swamp |
| Graveyard | Necromancy | 2.5 | 5.0 | 174–196° | 2.0 km | 2.2 / 1.8 / 1.1 | Wasteland, Volcanic |
| Corrupted wasteland | Void | 6.0 | 12.0 | 196–248° | 4.9 km | 5.8 / 4.1 / 2.2 | Graveyard, Volcanic |
| Volcanic | Fire | 5.0 | 10.0 | 248–279° | 3.1 km | 4.2 / 3.7 / 2.1 | Graveyard, Wasteland |

- **Size:** 89 km² of land plus Hearthmoot's meadow (6.6 km²): **10.9 km across**, the coast 5.0 to 6.2 km from the
  centre. The volcano cape is the widest point (12.4 km across).
- **Borders wander:** each border bends along ridges, rivers and valleys instead of running straight to the city; the
  build blends the two lands over about 200 m either side (trees thinning into sand, snow patches into marsh). Every
  land keeps exactly its size.
- **A rugged coast:** the Volcanic juts out as a volcano cape; the Ocean shore curves into a reef bay with islets across
  its mouth; a cliff cape with sea stacks below the Storm peaks; an icy headland on the Tundra; the Swamp's muddy delta;
  the Desert's long dune coast; a forest inlet. Nine islets in all.
- **Why this order:** the sky is thickest over Storm, Desert and Forest, so they take the north; the Crystal caves lie
  under Forest and Tundra, the Fungal caverns under Graveyard and Wasteland; the Ocean keeps its shore in the south, by
  the meadow's lake. Opposites face each other across the city: Sun and Tide, Nature and Necromancy, Fire and Frost,
  Lightning and Blood (and the Wasteland faces the Crystal caves, Void and Arcane).

## Roads, camps and each land's places

- **Three wake-up camps** on each land's coast; the middle one starts the land's road.
- **Each land's own road** runs in down the middle of its land (3.2 to 5.2 km), past its **mouth shrine** where it
  leaves the coast band and its **champion** where it enters the inland band, then turns to a **crossroads** it shares
  with its neighbours, about 700 m out from the meadow.
- **Four main roads** run from the crossroads across the meadow to the city's four gates, each with its **fort** at the
  meadow's edge: Storm peaks + Desert (north-west), Forest + Tundra (east), Swamp + Ocean shore (south-east, passing
  east of the lake), Graveyard + Wasteland + Volcanic (south-west).
- **Each major boss** sits deep inland and off the roads: the spot in its land's inland band farthest from every road,
  its land's borders and the other bosses (370 to 750 m from the nearest road).

## Hearthmoot and its meadow

- Walls **600 m across** on a low hill in the middle of **the meadow**: green, open, guarded ground about 2.9 km
  across with an uneven edge. It is the Commons: no wild creatures, fully safe, nothing owned inside (Raven's answers).
  The four main roads cross it to the gates.
- **The lake** (0.44 km²) sits in the meadow on the Ocean side, south of the walls. Its stream runs 4 km out through the
  Ocean shore into the reef bay.
- **Twelve quarters**, one per path, 30° each, in the ring's order so each land's quarter lies towards its land where
  it can: Lightning, Wind, Sun, Nature, Arcane, Frost, Blood, Tide, Necromancy, Spore, Void, Fire. Wind's, Arcane's and
  Spore's quarters sit between the lands their layers lie over or under. Each quarter opens when its land's boss falls.

## The layers

| Layer | Where | Size | Ways in |
|---|---|---|---|
| Sky islands | Over Storm, Desert and Forest (303–43°), 1.9 to 3.9 km from the centre, 500 to 1,300 m up; a few over other lands | 4 km² of islands in ~10 km² of air | Updrafts, gliding, flying mounts |
| Crystal caves | Under Forest and Tundra (23–108°), 1.75 to about 3.6 km from the centre (inland band into the midlands) | 8 km² | The Severance (a rift-cut gorge on the Forest–Tundra border), crystal rifts |
| Fungal caverns | Under Graveyard and Wasteland, reaching under the edges of the Ocean shore and the Volcanic (168–247°), 1.75 to about 4.4 km from the centre | 12 km² | Cave mouths, sinkholes; the Flue rises from its floor to the surface, a sky island anchored over it |

- **Bigger caverns (Raven 11-19):** both are twice the size they were (Aaron's 2 and 3 km², x4), with uneven outlines and
  rounded ends instead of straight-edged slices, kept at least 400 m in from the coast.

- **Starts inside the layers (Raven Q18):** Wind on a low starter sky island over the north coast (ropes, ledges and
  updrafts down); Spore in a shallow cavern under the south-west coast; Arcane in a shallow crystal hall under the
  north-east coast. No markings out of the two caverns.
- No sea or rain inside caverns; a dim glow that pulses with the day above.

## The sea

Calm shallows 300 m out from every coast (by the camps), reefs out to 1.2 km, then deep water; Thalassor's waters past
the reef bay south of the Ocean's shore; the level is 16 km square. Open sea counts as Ocean & reefs.

## After the OK

The build goes land by land, each checked against its land's design and its landmark checklist from the same camera
spots, with pictures for Raven at each land. Proposed first: Hearthmoot with its meadow, lake and main roads, then
Volcanic and Frozen tundra (their content and creatures exist on the Old Island, so the method is proven on known
ground), then the rest round the ring.

## Slices 2 and 3: the Volcanic and the Frozen tundra (from 11-19)

Step 1 (this): both lands laid out and their ground built. Step 2: their content and creatures brought over, then the
alive-and-explorable pass, as slice 1.

- **The Old Island's halves at true proportions:** `Tools/terrain/fire_frost.mjs` maps every Old Island point onto its
  wedge. It keeps its distance in from its own coast (x 1.1) and its place north or south of the half's middle (x 0.75,
  as arc round the wedge's middle bearing). The old ground fills the outer ~2 km of each wedge; the new inner ground
  past the old ridge is a sub-zone of its own, **V6 the Cinder Terraces** and **T6 the Thaw**. Zone edges are looked up
  through a two-scale warp (`warpXY`) and the inner line wanders at km scale (`beyondAt`), so no edge runs straight.
  It writes `fire_frost_layout.json` (every place, site, cave, shrine, village and boss at its round-island spot, the
  lava river, the Smith's crossing) and the review map `Docs/design/fire_frost_map.svg`. Hand moves (`NUDGE`): Ignessa
  and the Pale Hunter off the roads, the Fallen Smith at the crossing.
- **Roads:** `round_island.mjs` `ROAD_VIA` routes the Volcanic's road round the volcano and the Tundra's down the
  land's middle past Rimehold; a land's mouth shrine and champion stand at least 80 m inside its own land.
- **The ground** (`round_ground.mjs` `landV` / `landT`, run order unchanged: `round_island.mjs`, `fire_frost.mjs`,
  `round_ground.mjs`, `hearthmoot.mjs`):
  - V1 ash dunes and black sand beaches; V2 lava flow sheets with steep fronts and tumuli; V3 sharp obsidian ridges;
    V4 a sunken solfatara basin with fumarole mounds, sulfur and rust in patches on pale steaming ground; V5 the
    volcano (a crater with a steep inner wall, a flat floor for Vulkarn and a walkable breach toward the crater stair;
    radial gullies down its flanks); V6 crisp terraces stepping down to the meadow; ten cinder cones on the flanks, the
    lava fields and the terraces.
  - T1 snow flats with frost polygons; T2 rolling pine hollows with kettle holes; T3 the Great Frozen Lake (a flat
    basin with pressure ridges and drifts on its ice); T4 raised ice shelves ending in cliffs or ramps, crossed by
    crevasse fields; T5 Skaldrith's cirque (headwall on the inland side, open to the coast) on its glacier plateau;
    T6 the Thaw's moss hummocks, braided gravel channels and frozen ponds; eight pingos (the Fox Pingo the biggest).
  - Where they stand (for step 2's content): `Saved/RoundIsland/fire_frost_features.json` (cones, pingos, the lava's
    head, the bowl, the lake, the volcano), rewritten each run.
- **Sub-biome sizes (11-20):** each land's old ground is stretched in (`SIDE.depth`: Volcanic 1.75, Tundra 1.5) so the
  five old sub-biomes fill about 70%; `ZONE_FIX` widens the Obsidian Ridges and the Glacier Plateau; the new ground
  splits at `SIDE.split` m past the old ridge (wandering) into V7 the Ashfall Woods / T7 the Mammoth Steppe (outer) and
  V6 the Cinder Terraces / T6 the Thaw (inner). Zone letters m and n.
- **Dressing:** `node Tools/terrain/fire_frost_dressing.mjs` (after `round_ground.mjs`) writes
  `Data/wildreach_dressing.json` from the finished ground: each sub-zone's kinds per hectare (`PLAN`), clumped, kept
  off roads, lava, ice, steep ground, villages, camps and every place; its hazard cells (lava burns, ice slips;
  `drawCells: false`, as WRRoundIsland draws the lava and the ground the ice). Run order now: `round_island.mjs`,
  `fire_frost.mjs`, `round_ground.mjs`, `fire_frost_dressing.mjs`, `hearthmoot.mjs`.
- **Landform sizes (11-20, read from the air):** cinder cones 54-100 m with craters, maars 33-45 m deep (`MAARS`),
  obsidian ridges 90 m, solfatara basin 32 m; ice shelves 58 m with crevasses 18 m deep, the ice cap +85 m, the cirque
  95 m deep (breached east), nunataks 36-44 m, pingos 26-45 m. Positions in `Saved/RoundIsland/fire_frost_features.json`
  (cones, maars, pingos). A relief check: contours and hill shade from island_ground.bin, by eye.
- **Creatures (11-20):** `fire_frost_dressing.mjs` also writes `Data/wildreach_life.json`: `dens` [x, y, day kind,
  night kind, sub-zone] (map metres; per sub-zone kinds and counts in its `LIFE` table, from spawn_regions.json's
  Volcanic and Tundra kinds) and `roam` (the roaming minis' loops, moved whole into their home sub-biome).
  `AWRRoundIsland::PlaceLife` (server) spawns an `AWRCreatureSpawner` per pack (Shift 1 day / 2 night) and gives
  `FWRCreatureRegistry::SetMapRoam` the loops; on a map with lands of its own a roaming mini without a loop there
  stays in. `AWRCreatureSpawner::GroundAt` uses the land's height there.
- **Places, villages, shrines, camps (11-20):** `fire_frost_dressing.mjs` also writes `Data/wildreach_places.json`
  (the Old Island's places file format at round island spots; its sub-zones carry no shapes: `WRIsle::ZoneAt` answers
  the land's zone id on a map with lands of its own), `Data/wildreach_world.json` (villages and shrines with
  `"map": "L_Wildreach"`; `UWRWorldSystems` reads `<map>_world.json` after world.json, a row with `map` is live only
  there, a row with `land` stands on the land's height) and the dressing's `pois` (camps, bosses, minis: the map and
  the world systems' start). `UWRIslandPlaces` loads `<map>_places.json` on any map that has one and finds the ground
  from the land's height. island.json `camps.groups`: each built land's three camps, tagged with its biome.
- **Caves, tubes, bosses, nodes (11-20):** `fire_frost_dressing.mjs` part 3 fits the caves (`Tools/terrain/cave_hollows.json`,
  as the Old Island's dressing does) near their mapped spots into the dressing's `caves`, and writes `wildreach_life.json`
  `bosses` (`[id, at, altar?, altarAt?]`: `PlaceLife` spawns each as a spawner of 1, tag `round_boss`, and the altar
  with its path) and `nodes` (`[x, y, item, yaw]` → `AWRResourceNode`), and `wildreach_world.json` `hidden` (the tubes
  on `fire_frost.mjs` `HIDDEN_ROUTE`) and `biomes` (each land's centre for its event). `round_ground.mjs` raises a
  ridge over each tube (`TUBE`: nothing within 7.5 m of the line, so the corridor's floor is the ground as it was, full
  height by 9.5 m over `AWRHiddenTube`'s deeper walls on a map with lands, falling to its foot by ~34 m; open past
  both ends and beside each room) and the places kit's small pingos as mounds (after the roads' passes).
- **Cave networks (11-20, "Build them"):** `Tools/terrain/cave_layout.mjs` lays each cave from its mouth with a seed:
  `layoutCave` (entrance, entry chamber, slope or ledge + ramp to the hall, crawl to a pocket, squeeze to the deep
  chamber; a room: entrance, room, crawl, pocket; chamber floors no higher than the ground over them allows and no
  steeper than GRADE between), `coverNeeds` (round_ground.mjs `raiseCave` lifts the ground over thin rock),
  `addSkylight` (a shaft over a chamber where the fall is 14 m at most), `dressCave` (formations
  `[kind, x, y, z, a, b, yaw]`, lights `[x, y, z, r, g, b, intensity, radius m]`, spots `{ ore[], star, hazard, den,
  cache }`). island.json `caves` carry `shapes` (tube `p` [x, y, floor, halfWidth, height]; hall `c`, `r`, `yaw`,
  `h`; shaft `c`, `r`, `z`), `feats`, `lights`, `spots` and a `name`. WRLandCaves builds the formations (the look
  kit's spikes, rods and slabs, the rock set's rocks; capsules make the pillars solid) and the lights. The Tundra's
  walls are vertex-coloured ice (M_HeldTool). AWRCave `CaveId` puts its ores, hazard and den at the spots, and
  `UWRWorldSystems::PlaceCaveCaches` puts a chest in each pocket. Survivors are underground by the cave's air itself
  (`WRLand::InLandCave`).
  - Walkable by construction: passage floors are graded by the length walked (`graded`), level for FLAT m where
    they meet a chamber, and a slope has a level landing where its crawl leaves. The capsule climbs 0.45 m steps
    and ~44° slopes; keep slope runs at GRADE (0.36) or less, noise included. Only the ledge's drop is one-way.
  - The rock's look (WRLandCaves ComputeCube, 0.6 m cells): skin in a band from 0.5 m over to 0.9 m under the
    ground's surface is the lip, drawn as the land (its material, its vertex data with per-triangle UVs and
    tangents; a cut sample borrows its nearest drawn neighbour's ground). It is cut exactly along the band's edges,
    so the change is a smooth line. The rest is the cave's own rock: M_CaveRock (basalt) or M_CaveIce (glacier ice),
    built by `Tools/terrain/build_terrain_materials.py` (WR_MATERIALS=caverock,caveice). Both are world-space
    triplanar with tangent_space_normal off, because the mesh has no tangents. Per vertex they get only smooth values:
    - the colour and roughness (vertex colour);
    - basalt UV1 = (the height above the passage's floor: its flow lines; a puddle's depth under its waterline
      + 0.3 m), UV2 = (heat round a seam still glowing, the signed distance across the seam's zig-zag, m);
    - ice UV1 = (ice 0..1, thin cover 0..1), UV2 = (deep 0..1, clear 0..1).
    The ice's strata are drawn per pixel (worked out per vertex, they broke into triangles). Its glow is the "Glow"
    parameter, set each second from the daylight.
  - Lava benches: a cave's `bench` [height, depth] narrows its wide shapes below that height (cave_shape.mjs
    `benchCut`, the same in FWRLandCaveShape::Air).
  - Crags: a cave's `brow` [x, y, z, along, across, up, yaw] is a rough solid (two eggs, the rock noise and ridged
    creases) joined to the ground. The cave's air is carved through ground and crag alike, so the way in is an arch.
  - Formations are grown in code (LcLathe: profile, two-wave section, bend) into one mesh in the cave materials.
    Pillars stop you by capsules. Rocks and pebbles (instanced, no collision) and puddles snap to the real floor.
  - The weather's fog layer fades out underground (WRSky).
  - Skylights (only where there's 3 m of rock over the chamber, so the hole's rim isn't paper-thin):
    - A shaft's `talus` [floor, height, radius] is a debris cone of rock added into the air (cave_shape.mjs
      `talusCut`, the same in FWRLandCave::Air): 2.2-2.8 m high at about 30 deg (walkable), its foot allowed over
      the walking lines. Slabs, stones and gravel lie on it at the game's real floor (`caveFloorAt`, cave_check.mjs),
      moss is in its vertex colours, and "fern" feats are the forest's Megascans ferns (none without the pack).
    - The beam: WRSky puts a local fog volume of dust in each skylit chamber (`BuildSkylightDust`: a sphere over the
      cone, its height term a mask cut off a metre up the hole). It's shown, with the volumetric fog on and the sun's
      scattering raised, only near a skylight by day (`SkylitCave` x daylight): drawn without the volumetric fog it
      isn't shadowed. r.LocalFogVolume.GlobalStartDistance is lowered on the round island, or the dust began 10 m off.
      Cave lights scatter none of it (day lights) or little (landCaves.lightHaze): they made balls of fog.
    - A light flagged as day (9th value 1) is the sun bounced about the chamber: WRLandCaves scales it by the
      daylight.
    - WRSky raises the exposure floor near a skylight (`WRLand::SkylightNear`, sky.skylitCaveMinEV100) and turns on
      local exposure (sky.skylitHighlightContrast, sky.skylitShadowContrast), so the sunlit floor keeps its texture.
  - Puddles are the floor itself: a puddle feat's z is its waterline (the game floor's median over its footprint).
    UV1.y changes linearly across each triangle, so M_CaveRock finds the exact line where the level water meets the
    rock (bent a few cm by noise). Under it: the rock a little darker, a flat normal and roughness 0.02, so it mirrors
    the cave; over it a narrow satin wet band.
  - Seams still glowing ("crack" feats, kept off the debris cones): heat round the zig-zag and the signed distance
    across it (UV2). M_CaveRock draws the fissure on that line, jagged by noise, a Voronoi net of finer cracks round
    it (a Custom node), deep red to yellow, at a steady on-screen brightness (EyeAdaptationInverse).
  - Sulfur round a gas vent is a crust in the vertex colours with a scatter of small needles.
  - Checking: probe the air with the game's noise (LcAir's hash noise ported to JS) along every passage before
    building. Then walk a bot through with `WRWalkTo x y 120` + `waitwalk`. A 4 m arrival radius cuts the corners
    of narrow passages and gets the bot "stuck" on walls a player would never touch.
- **Caverns (12-27/28, after Raven's play test):** `Tools/terrain/cave_cavern.mjs` lays what is under each cave's mouth:
  a way in that widens, an entry chamber, a winding gallery, then a balcony high in the wall of a great cavern (50-65 m
  across, 18-23 m high) with a ramp down, or a rock bridge over to a terrace, pillars, a sunken lake (lava in the
  Volcanic); a deep gallery to the lair (its guardian, the best ore, the great chest) and a second way round into it, so
  nothing is walked twice. round_ground.mjs sites the mouths with cave_layout.mjs as before and lays these under them;
  each is walked by cave_check.mjs or laid again (`cavern_tries.json`: the seed each came to). `AWRLandCaves` builds a
  cave's rock only near a player and holds anyone whose cave floor isn't in yet.
- **Running water (12-28):** `WRRiver::Build` (WRRiver.cpp) lays the Forest's river and brooks, the Meadow's stream and
  the winterbourne as a sheet reaching into each bank until the ground stands over it, each vertex carrying how steep,
  fast and deep the water is there for `M_RiverWater` (`Tools/terrain/build_river_material.py`); looks in tuning.json
  `rivers`. `Tools/terrain/clear_rivers.mjs` runs after the dressing scripts and before far_canopy.mjs: it moves trees
  and bushes standing in the water up their bank (never removes one: saves know a tree by its number).
  `otter_steps.mjs` runs after forest_swamp_content.mjs: it cuts the Otter Steps into their stream as five steps of ~0.8 m
  (its line before is kept in `rivers[otter_steps].plain`, so it can run again). A fall under 1.5 m is a step in the
  stream (boulders with the water pouring between, and the river keeps its level each side: `Sills`); taller ones are
  `FWRFallSheet`s laid down the rock from lip to pool.
- **The Storm's coast and its cliffs** (12-28): `Tools/terrain/storm_finish.mjs`, called by round_ground.mjs last of all.
  SD.fromRound squeezes the old land's whole width into the sliver of land a circle round the middle meets near the shore,
  so the coast was combed; mending the map would move every camp and road there, so the ground is smoothed where it
  squeezes instead, fins one or two samples thick come down to 8 m over the higher side (not the Nine Spans' piers), and
  lone samples of rock paint go. The faces themselves are shaped when the ground's pieces are built (WRLand.cpp
  `WRLandCliff`: heights never change, so nothing walks differently): `Tools/terrain/cliff_keep.mjs` writes
  `Data/cliff_keep.json`, the places whose ground must stay as drawn. Run it after anything is moved (it goes last, after
  far_canopy.mjs and before round_map.mjs).
- **Underground caves (11-20):** a land file's `caves` (`FWRLandCave`; `Tools/terrain/cave_shape.mjs` is the same
  formula) each a flat-floored passage along `pts` [x, y, floor] going down from its `mouth` into a `hall` (a
  flat-floored ellipsoid, `hallR` along and across `dir`), joined smoothly. `round_ground.mjs` sites them (near the
  mapped spot, an easy way up to the mouth, scored by the knoll it needs plus distance), raises a knoll where the hall
  or passage lack cover (hall 2.2 m, passage 1.8 m), and last cuts the land's ground (surface 255) wherever the cave's
  air comes within 1.2 m of it. `underground.ways` mark them rightly underground (no rescue). `AWRLandCaves`
  (spawned by `AWRRoundIsland` on every machine) meshes the caves' air unioned with the air over the ground by
  surface nets (1 m cells, 20 m cubes, workers). The ground's part of that skin is dropped where the land draws its
  own; round the hole it is drawn with the land's material and vertex data on the land's own triangles. The rest is
  the biome's rock (M_Rock basalt; ice). `AWRCave` `bUnderground` (dressing `"underground": true`) stands on the hall's
  floor with no shell. A tube's rooms are caves `<tube>_r<room>` whose passage starts in the corridor:
  `AWRHiddenTube` puts a lintel over the doorway and lights the hall, and `PlaceTubes` puts the room's things there.
- **Weather on the round island:** the weather's fog is the second fog layer, its floor on the ground under the camera
  (eased), falloff `sky.roundWeatherFalloff` (low: the air overhead as thick as round you), density the look's x
  `sky.roundWeatherDensity` or `sky.roundWeather.<kind>` "r,g,b,density" where the round island has its own look (the
  eruption). Thick weather there tints the sky atmosphere toward the weather's colour and stops the sky adding to
  the fog (`sky.weatherSkyFullAt`, `weatherSkyTint`, `weatherSkyLevel`, `weatherSkyHorizon`). The eruption's column
  (fx `eruption.column`) is drawn by every machine from the event's state (`AWRWorldState::Tick`).
- **The lava river:** island.json `lava` (width, points with the lava's level, ending at the shore); its channel and
  levees are cut into the ground, and `WRRoundIsland::BuildLava` draws it with `M_Lava` (molten in the middle, crust at
  the rims) and warm lights along its banks (`roundIsland.lavaGlow`, `lavaLight`, `lavaLightEvery`, `lavaLightRadius`).
- **Steep ground per zone:** a zone's `slopeRock` colours its own cliffs (basalt and obsidian black in the Volcanic,
  blue ice on the glacier) instead of the island's grey.
- **Exposure:** `sky.volcanicDayMinEV100` (by day the eye may not open far on black rock) and `sky.tundraNightMinEV100`
  (by night moonlit snow stays night), eased by the biome under the camera (WRSky::UpdateExposure).
- **Each zone carries its own biome** (island.json zones[].biome): `zoneBiomes` is a JSON object and the game matches
  its keys without case, so letters that differ only in case (c / C, d / D) can't share it.
- **Ground quads split along their flatter diagonal** (WRLand chunk build): no staircase on steep faces.
- **Dark ground stays dark:** `M_IslandGround` (`build_forest_ground.py --island`) takes nearly all of a dark ground's
  colour from the land, so pale textures can't lift basalt, obsidian or black sand to grey.

## Slices 4 and 5: the Ancient forest and the Swamp (from 11-25)

Raven 11-25: "start on any 2 slices that are above ground do them all the way through the same way we did the first
couple ... Leave the creatures for after that is all done". The two lands either side of the finished Tundra, so the
whole east side is done and the Forest + Tundra main road has both its lands. Each was a land of its own on the Old
Island's continent with its own systems (the forest about 30k lines reading Data/forest.json, the swamp Data/swamp.json):
those systems run on the round island too, from map files of their own; their creatures stay off until the creatures pass.

- **The map** (`Tools/terrain/forest_swamp.mjs`): every old point goes to normalised terms (u in from its coast, 0..1 to
  the old land's inner edge, line by line from its zone grid; v across between its edges) and lands at the same (u, v)
  of its wedge (u over DEPTH m in from the coast, v across the wedge's span at that radius from its outline). A turn, no
  mirror, so every place keeps its relation to its own landforms.
  - Forest: its east coast to the coast, the Spine's foot inland; north (the Streams and Falls) on the Desert side,
    south (the Grovekin villages, the crystal roots) on the Tundra side, by the Severance. Across between fixed edges
    (y 2,380..4,720: the neck to the Old Island is left out; per line both ways its map folded at the Spine's slant).
  - Swamp: turned a quarter. Its north estuary to the coast (the delta), its south inland; its west (the Crown's cliff
    foot) on the Frozen tundra's side, each depth line's own edges on the borders, so the cliff foot lands at the foot of
    the Weeping Wall; its old reed-flat coast along the Ocean shore's border.
  - New ground past the old inner edge: F6 the Wood Pasture (falling from the Elder Canopy to the meadow), S6 the
    Willow Carr (rising from the swamp to the meadow).
- **The ground** (`round_ground.mjs` `landF`, `landS`): the forest samples its old heightfield (Data/lands/forest_ground
  .bin) through the map, its big rise halved (`RISE` 0.5) and its local shapes kept (`LOCAL` 0.85: the Great Falls' step,
  the hills, the river channels, the ravine). The swamp's landscape isn't kept, so its old ground is made again on its own
  frame (forest_swamp.mjs: hummocks, its water's floors from its 8 m water grid, domes, bone mounds, the five pools, the
  Ossuary, the Mother's Throat, the causeways). The swamp's water is its own (surface +0.6 m, drawn by the swamp): past its
  first ~100 m in from the coast none of it is sea. The **Weeping Wall**: along the Tundra border the swamp's ground
  climbs to the Tundra's own over 70 m (the two lands aren't blended there), a scarp with the old land's five falls on it
  (found on each fall's line, a plunge pool at each foot; `Saved/RoundIsland/forest_swamp_features.json`).
- **Sub-zones:** F1-F6 letters o-t, S1-S6 letters u, v, w, x, z, 0 (no other letter is free of case clashes).
- **Their data** (`Tools/terrain/forest_swamp_content.mjs`, after round_ground.mjs): Data/wildreach_forest.json and
  Data/wildreach_swamp.json, the old schemas, every point moved, yaws turned, heights kept over the ground; fallen giants
  keep their length; boardwalk planks laid again every 2.4 m; the Coven's rooms move whole; zone and water grids made again
  from the round island's zones and ground; the camps the round island's.
- **Their dressing** (`Tools/terrain/forest_swamp_dressing.mjs`, after fire_frost_dressing.mjs): the forest_* and swamp_*
  kinds moved into Data/wildreach_dressing.json, density kept where the map stretches or squeezes, kept off roads,
  routes, places, steep ground and the wall; F6 and S6 their own; the forest's ground layer into
  Data/wildreach_forest_ground.json.
- **The Great Falls** (round_ground.mjs `GREAT_FALLS`): the old 4 m ground smeared its 45 m step into a 50 m ramp, and
  the map put the old lip at the ramp's foot (9 m of drop). The lip is now where the Alder's moved line leaves the scarp's
  plateau (walking up the river from its end, the first point 12 m over the end where the climb stops); the falls face
  the way the river was going there. A squared-off bowl (a superellipse in the falls' own frame, 24 m out and 32 m
  across, its back wall straight across the lip for ~25 m each side, falling over 7.5 m from 3.5 m behind the lip) is cut
  into the scarp: a plunge pool deep under the jet (3.5 m under the pool's surface), a beach round it just over the
  water, basalt walls, and an outlet channel to the lower Alder's head. 35 m of drop. Written to
  forest_swamp_features.json `greatFalls`; the content turns the falls' own things about the old lip onto the new one
  (fading out from 45 to 150 old m), ends the upper Alder on the lip, starts the lower in the pool (its first widths the
  pool's), and stands the landmark on the pool, the Grovekin platform in the pool's edge and the Falls Shrine on it.
- **Caves underground** (round_ground.mjs, after the Volcanic's and the Tundra's): the forest's four (the Root-Mine, the
  Badger Sett, the Alder Grotto, the Foxfire Cellar) and the swamp's four
  (Reedmouth, the Eel Hole, the Peat Cellar, the Gullet) laid by cave_layout.mjs like theirs: near the moved site, on
  ground 10 m up (forest) or dry ground (swamp, a hummock raised over the network), only walkable layouts kept. The Alder
  Grotto opens at the bowl wall's foot beside the curtain, into the plateau; the Gullet beside the Weeping Wall's third
  fall, into the wall; the Eel Hole low by the estuary (its tide fills its hall, AWRSwampCaveTide). island.json `caves`
  rows carry `site` and `theme`; `WRLand::FindCaveBySite` lets the forest's and the swamp's own spawns stand their
  AWRCave underground on the hall (`bUnderground`, `CaveId`), and the content stands each cave site on its mouth
  facing out (the mouths' dressings: WRForestSceneryVillages `MouthXOf`, WRSwampScenery's karst mouth). Their rock
  (WRLandCaves): the forest's brown sandstone and packed earth with roots hanging through the roof (`root`) and foxfire
  on rotten roots (`foxfire`, green lights); the swamp's wet grey karst limestone, dripstone, black water standing in
  the hall and a sump in the deep chamber, a blue-green glow. No lava flow lines, no gas. The Peat Cellar's wall of cut
  peat closes its crawl into the pocket (the sealed gallery's cache behind it).
- **The Sinkroot** (round_ground.mjs, after the Hollow Root; island.json cave `forest_sinkroot`, site `sinkroot_cave`):
  the land's own hole, a shaft 22 m across open to the sky with a ledge cut into its wall spiralling 0.7 turns down to
  the floor, the fallen ground's rubble heaped in the middle; a nook at the ledge's foot; the cave proper (the deep
  chamber, the Mossmaul's den, a pocket off it) toward the Iron Seam and the squeeze (F-S3, 28 m, stooping) up into it:
  one network with the Hollow Root. 26 m deep, not the old continent's 60: the Iron Seam lies ~15 m under the ground
  here and the squeeze climbs no steeper than the caves' grade. The `sinkroot` site (the torn lip, its three great roots
  across the hole, the young beech slid in) stands on the shaft's middle at the land shaft's radius; the cave mouth site
  has no dressing of its own (its mouth is the ledge's top). (`roundIsland.forestSinkroot` is gone.)
- **The giants' crowns near you** (`AWRDressing::GiantCrowns`): within `forestWorld.giantCrownNear` (110 m: further off the scanned crowns read near-black, whatever their tint; the kit's green crowns hold the skyline) a giant's
  crown is ten of the scanned hornbeams' leaf masses (their trunks hidden, M_Hidden) heaped into the kit crown's dome
  over its bare branches; the kit's own leaf cards draw only from there out (`M_TreeKitLeafFar`, faded in over
  `giantCrownFade` 50 m, dithered). The skyline keeps the kit's crowns.
- **The far canopy** (`Tools/terrain/far_canopy.mjs`, `AWRFarCanopy`, `M_FarCanopy`): the trees cull at ~650-750 m,
  past which the forest was open grass from the meadow, the sea and the peaks. An 8 m grid of the crowns' tops of the
  very trees the dressing places (each a dome of its drawn height and crown; lone trees dropped, one-cell gaps filled),
  drawn on clients in 512 m tiles with a skirt to the ground, faded in with distance (`canopy.fadeStart` 500 m over
  `canopy.fadeLength` 150 m, dithered). No collision, no shadow.
- **The forest's streams** (`FS.forestRiverLine`, shared by round_ground.mjs and forest_swamp_content.mjs): each
  stream's points the map places where they were (the longest run: where it squeezes the old coast a stream's lower half
  came out off its valley), from its high point at each end down to its lowest ground, the level never rising; its bed
  cut 0.7 m under that level, its banks sloping up to the ground at 1 in 1.7 however far that is (up to 30 m), an end
  stretch through a ridge dropped; the lower Alder's first 300 m from the Great Falls' pool cut last. A "pool" row (the
  Drowned Root's, the Hollow Root's) is no stream: its level is its room's floor and its old depth.
- **The swamp's squeezed coast** (round_ground.mjs landS): where the map squeezes the old land (up to 8 times along its
  coast) the old ground is averaged over each sample's footprint and past 1.4 times blended to a swamp's own (pools and
  hummocks round the water's level); its causeways raised again on the island along their own lines; its low ground eased.
  Its water (forest_swamp_content.mjs) is water where any of an 8 m cell dips under the surface, its kind the commonest
  round each cell, drawn a square to a cell, still (WRSwampWorld SwwLakeMat: the lake material's ripples, glints,
  per-piece variations and edge ripples down; `swampWorld.matsCull` 3.5 km).
- **The swamp's ground cover** (forest_swamp_dressing.mjs): reed beds along every water's edge (a 3 m grid, from 25 cm
  under to 50 cm over the water with open water within 6 m), tussock sedge on a 2.5 m grid; the camps cleared 9.5 m.
- **Rock walls on the forest's cliffs only** (slopeRock `rockWallFrom` 52, its basalt keeping the land caves' 44): from
  44 degrees its banks and slopes took ~1,000 rock cubes (Docs/PERFORMANCE.md, 11-25).
- **Light:** under the canopy the eye's exposure floor is EV100 2.8 by day (`sky.forestCanopyMinEV100`); down a big open
  hole (the Sinkroot: a shaft 6 m+ across, open to the sky) it is open ground, not a cave, its exposure opening up as
  under a roof with depth (`WRLand::OpenHoleDepth`).
- **The forest's site trees on the round island** (WRForestSceneryKit.h `FBuild::Tree`): a species the forest has
  scans of (oak, beech, lime, ash, alder, holly, hazel, sapling, fern) is drawn as one, fitted as the dressing's are; a
  tree something is built round (a house, a hive, claw marks: `bKitShape` or a forced radius) keeps the kit's trunk
  and wears the hornbeams' leaf masses through the box its leaves filled (`ScanCrown`, `WRTreeKit::CrownBox`), as
  the orchard's apple trees (`LeafMass`) and the ringfort's pleached hedge. The old forest's pines (its tundra neck) are alders here (the Desert's
  border).
- **Streams' water** (WRForestHazards `AWRForestWater`): run 1.5 m + half the width past a free end (not a fall's
  lip); U turned at the lowest point (a stream the map laid high at both ends). round_ground.mjs raises a bank whose
  ground falls under the water to a lip 25 cm over it (not by the sea). The mill race is none on the round island.
- **The swamp's places on the round island:** the Weeping Wall is a ~45 degree slope, not a sheer wall (no rock walls
  in the swamp: they'd cost as much memory as the forest's), so its falls are drawn as the forest's river water down a
  ribbon a point every 3 m along the slope (WRSwampScenery BuildFalls, `D.bMapFile`), no stain strips; the Bloodmoss
  Dome's carpet is a ground surface (round_ground.mjs `bloodmoss`, class 65), its discs only off the round island.
- **The Weeping Wall's falls** (11-26): within ~50 m of four of the five falls the wall climbs over 32 m, not 70, and
  its steep ground is `wall_rock` (class 66), which grows rock walls in any biome (slopeRock `rockWallAnywhere`,
  `FWRLandDef::RockWallAnywhere`); the third keeps its slope (the Gullet opens beside it).
- **Kit trees on the round island** (WRTreeKit `ScanBark`, Tools/art/make_tree_kit_material.py): M_TreeKit's `Scan`
  laid on with the hornbeam scans' tileable bark (`roundIsland.kitBark*`): its luminance carves the vertex colour, its
  normal the relief; a whole number of 1.5 m repeats round every limb and bole. The kit mesh cache keys on it.
  Lone giants (arenas, sites past 45 m) crowned by `WRForestArt::GiantCrown`, as the dressing's giants.
- **The swamp's water mats** (WRSwampWorld AWRSwampWaterMats): per kind and chunk one procedural surface, marching
  squares over the kind's indicator smoothed 1-2-1, texture by world position (a cell a repeat). The swamp's site
  grounds (round_ground.mjs SWAMP_PATCHES): bloodmoss 65, salt_crust 67, bog_ice 68, guano 69.
- **No needles** (round_ground.mjs, after the stream beds): in the forest and the swamp, more than 12 m from their caves,
  a ground sample (or a pair of them) more than 2.5 m over both its neighbours across either axis or diagonal comes down
  to 1 m over the higher (the old lands resampled to 4 m left single samples standing, by the Great Falls' pool a blade
  up to 35 m high; the old mill leat's banks ran diagonally as green pyramids). A cliff's edge has its high side: it stays.
- **Caves a survivor fits through:** `cave_check.mjs` wants 2.4 m of roof over every passage's floor (the game draws
  the rock in 0.6 m cells: a 2.3-2.5 m roof came to 1.7 m in places); the Sinkroot's squeeze 1.5 x 3 m like the
  others'. Scenery keeps out of a land cave's air (`WRLand::CaveAir`: the Great Falls' columns, drums and rim
  boulders by the Alder Grotto's way in).
- **Test:** `Tools/wildtest.ps1` walks the Sinkroot into the Hollow Root, the Hollow Root's door, the Alder Grotto and
  the swamp's causeways (points from the land's data, `wildtest_points.mjs`) and measures the frame rate in both lands.
- **Run order now:** `round_island.mjs` (layout changes only), `fire_frost.mjs`, `forest_swamp.mjs`, `round_ground.mjs`,
  `fire_frost_dressing.mjs`, `forest_swamp_content.mjs`, `forest_swamp_dressing.mjs`, `hearthmoot.mjs`, `far_canopy.mjs`.

## Slices 6 and 7: the Storm peaks and the Desert (from 11-26)

Raven 11-26: "keep going" (the standing plan: two above-ground lands at a time, all the way through, creatures last). The
two lands that share the north-west main road and close the north between the finished Volcanic and the Forest. Each was a
land of its own north of the Old Island with its own systems (the Storm peaks a landscape in L_Island, Tools/terrain/
storm_peaks.mjs; the Desert a runtime land, Data/desert.json, Data/lands/desert.json): they run on the round island from
map files of their own (WRBiome::FromMapFile), creatures held off.

- **The map** (`Tools/terrain/storm_desert.mjs`, as forest_swamp.mjs): both old lands have their coast to the west and
  their inland to the east; a turn with no mirror (the old north on the left facing inland, the higher bearing), so each
  keeps its neighbours: the Storm peaks the Volcanic on its south (the old Ash Sound shore) and the Desert on its north
  (the Rope Bridges' gorges, Stormgut); the Desert the Storm peaks on its south (the Red Canyons against the rib) and the
  Forest on its north (the Haboob Wall's belt). `storm_peaks.mjs` is imported for its ground, zones and data (written
  only when run itself).
  - Storm peaks: from its west coast to the Crown's crest (its sheer east face down to the old sea, "e", is none of it),
    DEPTH 2,900 m; its heights x 0.7 (the Spire 1,120 m, not 1,630); past the crest P7 the Crown's Foot, the mountain
    front falling in spurs to the meadow, steep under the crest and easing out (round_ground.mjs `landP`, P_FOOT 980 m).
  - Desert: from its west coast to the Spine (the Saltgate's ramp), DEPTH 3,200 m, its heights as they were (+1 m); past
    the Spine D6 the Reg, a stony plain falling gently to the meadow (`landD`).
  - Sub-zones P1-P7, D1-D6 and DP (the White Pan); no letter or digit is left, so their zone letters are marks:
    ! # $ % & * + and = ? @ ^ < > | (round_ground.mjs SUBLETTER).
  - The sea along each old land's edges is filled from its nearest land (each 8 m step out 0.985 of the last): the Storm
    peaks' north cliffs lie along the Desert's border, its south shore along the Volcanic's.
  - The new inner ground falls from the old inner edge's height averaged over 120 m across (one line's 4 m bumps
    stretched down the fall drew radial streaks).
- **The Storm road** (round_island.mjs ROAD_VIA.storm_peaks): the layout's road ran over the Spire, and the Bridge of
  Nine Spans hangs broken by design (its fifth span down the gorge wall, the secret ST-S1). It runs up from the middle camp
  round the heads of Thundergorge and Kitecut on the ridge by the Desert's border, into Stormgut's mouth, east through
  the slot and down the Crown's Foot to the crossroads (5.1 km, steepest 16%: round_ground.mjs lets this road climb 0.16,
  a mountain road; found by a least-cost search over the ground before the roads). Neither land's road lowers the ground
  beside it (the passes step): they keep to their land's valleys.
- **Their ground** (round_ground.mjs): the Desert's old surface classes as its own (d_wetsand 70 .. d_spine 88, plain
  sand its sub-zones' ground); the Storm peaks' by the old landscape's bands (M_StormAuto): grass low, slate scree
  (p_scree 89) from 240 m old, granite (p_granite 90) and lichen (p_lichen 91) from 600 m, snow in the flat hollows over
  1,180 m (p_snow 92), the Glass Scar's fulgurite groove (p_glass 93), the rye terraces (p_rye 94), the Copperfall's
  verdigris pools. M_IslandGround's snow is cool now (Tools/terrain/build_forest_ground.py: blue under red by more than
  0.06 linear keeps the land's own layers): the Desert's sand and salt pan were as bright as snow.
- **Caves underground** (round_ground.mjs, with the forest's and the swamp's): the Halite Cave, the Copper Adit, the
  Thundergorge Grotto (granite: WRLandCaves bGranite, seep water, a stormglass seam's violet glow); the Nitre Caves, the
  Qanat, Ssarrok's Hollow, the Sieve Throats (red sandstone in bands, drifted sand, a sunglass glint). A mouth is chosen
  walkable with its brow over it (a mountainside mouth came out a 40 degree step).
- **The Hourhold** (round_ground.mjs HOURHOLD): the buried city moves whole about its middle (turned 95 degrees, not
  stretched) at its old depth under its surface there; sand drifts up to 3 m over any room the moved city's roof stood near
  or out of; the ground is cut where its three ways come up through it; its rooms, links and ways are underground (no
  rescue). Its placement: Saved/RoundIsland/storm_desert_features.json.
- **Their data** (`Tools/terrain/storm_desert_content.mjs`, after round_ground.mjs): Data/wildreach_storm_peaks.json
  and Data/wildreach_desert.json, the old schemas, every point moved, yaws turned (the Storm's rockfall faces too), heights
  kept over the ground; the zone grids made again with the old letters; the camps the round island's, each camp site on
  its camp with its wreck or ship on the beach below; the Desert's decor rows keep their density where the map stretches
  (at most 4 for one: where the old coast folds the map), the Reg its own; its caves and the Hourhold moved whole;
  Ahrumet's gnomon keeps its meridian on the world's north-south line; the belt's line (the Haboob Wall's foot) and outer
  edge moved; the world file's shrines, Vesna and Amastan, and both biome rows.
- **Their dressing** (`Tools/terrain/storm_desert_dressing.mjs`): the Storm's pines, granite, scree and shrubs moved
  (density kept, at most 4 for one), P7 its own (krummholz thinning up the spurs); the Desert's is its own decor.
- **The Storm peaks' rock** (look rounds 1-6): at the island's 4 m its cliffs, gorge walls and needles were smooth grey
  felt. Rounds 1-4 laid the Tundra's crag panels over every face over 42 degrees (`storm_crag`, up to ~41k); from the
  survey they read as stacked boxes, the Volcanic's verdict on its own panels, and round 5 took them off. The rock is the
  ground's own now, as the Volcanic's and the Tundra's: round_ground.mjs `stormRock` (in the old land's metres, steep
  ground taken from a point wandered up to 9 m, so cliff lines and crests run jagged; broken ledges in bands 7-12 m thick;
  ridged roughness), the round 14 gully pass carried on to the Storm (runnels ~26 m apart down every face over 34 degrees),
  both clear of what stood on the old ground (`P_KEEP`, 34 m off routes, sites, the kit, rods, bridges, overhangs,
  shrines and gust paths), and the ground material's layered rock. Its granite greys sit under the snow gate (round 5: at
  ~0.42 and bluer than red, the gorges' floors drew as snow; ~0.33 now). A dressing kind is drawn only if
  WRWorldDressing.cpp's fallback shape table has a row for it (the Tundra's `granite_cliff` has none, so it has never
  been drawn). The Bridge of Nine Spans stands on eight pillars (storm_desert.mjs `nineCut`: the old pinnacles merged
  into a fin 30 m thick, the gaps cut to the gorge floor).
- **The Storm's places made again** (look rounds 5-6): Strikerock a granite tor 21 m high split by its 8 m notch
  (round_ground.mjs `strikerock`; the old 18 m tor, stretched, was a trench in a shelf), its glass laid on the notch's
  faces; the Thunderstone Arch a natural arch of jointed granite (Tools/art/make_meshes.py `granite_arch`,
  SM_GraniteArch_A; 13 masonry blocks read as a built ring); level ledges under the rust pools and the Hanging
  Monastery's cells (`ledges`); the Copperfall's water a sheet level across each row (each edge on its own wall, the
  narrow fall folded it into streaks). The map's own numbers for the game come from storm_desert_content.mjs
  (heightScale, the monastery's cells, the Ring's Grovekin pillar, Stormgut's music point): the runtime fit of the old
  file against the map (FitAt/TurnAt/MoveOffset/OldPoint) is gone. At the Volcanic's border the zone letters' border
  wanders 170 m more than the ground's lands (`zoneLand`): past it the Volcanic paints the Storm's scree, not its
  Solfatara's steam ground.
- **The Desert's dunes** (round_ground.mjs, look rounds 2-3): the Erg's crescents made again in the island's metres
  (`ergDunes`: the old field was one to a jittered 200 x 170 m cell, rows from any height; now scattered, 6-28 m, their
  horns downwind with the old east wind turned by the map, on the old ground's low points, in the old field's own box);
  the Mother Dune a star dune again (`motherDune`: the 140 m cone, three sinuous razor arms turned with the map; the old,
  stretched, a plain cone). The Desert's steep ground (slipfaces, canyon walls) takes its zones' own sand tones as its
  slope colour, not grey rock.
- **The Haboob Wall** (WRDesertScenery, map files): a chain of tall dust-coloured local fog volumes along `belt.line`,
  leaning out over the belt (`desertWorld.wallFog*`: thin, 0.05; at 0.9 they stood as solid brown domes), each on the
  ground and its height wandering 0.7-1.3x along the line (round 5: all one height, 75 m up, they read from afar as a band
  floating in the sky), its foot's dust low and in the fog's own brown (fx.json `desert.haboob_foot`;
  `desertWorld.wallFootFx`, `wallFogCentre`, `wallFogFalloff`, `wallFogOffset` to try its shape); inside the belt
  the sky's light is the dust's (WRSky BeltThick: its blue made the ochre purple).
- **The Desert's ground and rock** (look rounds 5-6): the Wreck Strand's and Oasis Reach's grass and oasis ground
  sand-coloured again (they drew as olive grassland; the Old Island had them sand with a speck of green); the Red
  Canyons' steep ground in sandstone beds 3.5-6 m thick (round_ground.mjs `desertRock`, clear of the old places,
  `D_KEEP`, and the slots) and gullied; the Desert's sand settles to 33 degrees (its salt flats' 40-55 degree banks drew
  as stretched walls); the Hands Wall and the Kite Cliffs given their rock behind them again (`cliffBacks`) and their
  faces sunk deep. Natural rock in the look kit (M_BuildTinted pattern 11, `FSurf::Rock`) has no ashlar courses: the
  canyon walls, hoodoos' caps and crusts drew as brick. The Glass Canyon's sheets and the Nitre Canyon's crusts find
  their walls (or lie as small crusts on the ground); the Salt Cathedral a hollow salt dome worn open in six arches
  (make_meshes.py `salt_dome`, SM_SaltDome_A).
- **Look round 7 (both lands):** anything lying on the ground as a flat disc (salt crusts, the Jaw's quicksand, brine
  crusts, the rust and verdigris pools) is a patch of the ground's own surface now (WRGroundTrail::Patch:
  WRDesertParts `DsGroundPatch`, AWRStormScenery's `GroundPatch`), so it follows any slope and fades into the land; sand
  drifted against things is a half-sunk dome (WRDesertLook `DsDrift`), not a drum. The Hands Wall and the Kite Cliffs
  stand on a sandstone face (make_meshes.py `cliff_face`, SM_CliffFace_A: its central panel under 6 cm of relief, set
  back only, so the hands and nests sit on it). M_Rock's texture is dark: tints on it run 2-3x a colour's own value
  (`DsRockTint`, the Storm's `GraniteRock`/`SlateRock`, `storm_granite`, the Halite Cave's salt, the Salt Cathedral's
  3.4x). The Hourhold's ways go down a stair at the door, 7 m in 12 m, under a paved forecourt (round_ground.mjs cuts
  the ground over the stair only: at 4 m a cut square can't be hidden by a 5 m gallery; the Jaw's way ran 3% down from
  the Pan and its cut was a trench 150 m long). The Copperfall's water walks down the steepest way from its lip (it was
  laid straight to the bowl, across its slot). The Last Stair crosses the summit's rim through a saddle (`summitNotch`),
  the gullies on the Storm's and the Desert's faces wander in spacing (18-36 m) and come and go (a pleated curtain), the
  Glass Canyon's steep ground is glass (`p_glass`), and the Storm's high zones get their own scrub, boulders and
  granite pebble patches (`storm_pebbles`), the Erg's low flats and the Haboob's ground tufts and gravel.
- **Memory (slices 6-7):** procedural meshes keep a CPU copy of every vertex (`obj list -countsort`: 7,723 of them,
  3.0 GB). The Desert's decoration cells built each plant's lumps and stubs as unique geometry, 6.3 million vertices;
  they're the look kit's instanced shapes now (WRDesertLook `DsBlob`, palm leaf-scars as blocks): 1.05 million, client
  private bytes 20.7 -> 19.3 GB with both lands live (18.2 GB without their content). `-wrscenerycost` logs each
  Desert scenery kind's vertices and blocks. Repeated small shapes belong in the kit's blocks, not the mesh builder.
  The Haboob Wall's fog volumes darken at night (UWRDesertWorld::StepLights); arena props on steep map ground need a
  wide ground search (AWRStormProp veins: 80 m up, 120 m down) or they draw level in the air.
- **Run order now:** `round_island.mjs` (layout changes only), `fire_frost.mjs`, `forest_swamp.mjs`,
  `storm_desert.mjs`, `round_ground.mjs`, `fire_frost_dressing.mjs`, `forest_swamp_content.mjs`,
  `storm_desert_content.mjs`, `forest_swamp_dressing.mjs`, `storm_desert_dressing.mjs`, `hearthmoot.mjs`,
  `far_canopy.mjs`.

## Slices 8 and 9: the Graveyard and the Corrupted wasteland (from 11-27)

Raven 11-27: "go ahead" (the standing plan). The two lands between the Ocean and the Volcanic, sharing the south-west
crossroads with the Volcanic. Each was a land of its own on the Old Island's continent: the Graveyard a heightfield land
(Data/graveyard.json, Data/lands/graveyard.json, Tools/terrain/graveyard.mjs), the Wasteland an island south of it across
the Broken Race whose ground is a pure function and whose content is all in its land file (Data/lands/wasteland.json).
They run on the round island from map files of their own (WRBiome::FromMapFile), creatures held off.

- **The map** (`Tools/terrain/grave_waste.mjs`, as storm_desert.mjs):
  - Graveyard: from its west coast (the Grave Fields) to the Spine's crest: its west face is the Graveyard's (the Lantern
    Stair cut up it, Rootgrave's pass through it, the Bone Giant in the pass), cut at the crest row by row (the highest
    ground of the Spine's cells west of x -500; the pass's rows take the crest either side); a turn with no mirror; DEPTH
    2,600 m; its heights as they were (+1 m). Past the crest G5 the Downs fall in chalk spurs to the meadow (`landG`,
    G_FOOT 1,100 m). Across, its lines run y 4,480 .. 2,480 (inside its south and north shores: at its very edges the
    lines ran into the filled sea and drew stripes down the border). Outside its zones its ground is filled over the
    sea at 0.97 a step, over the Spine and the Neck at 0.997 (at 0.97 the Spine's fill fell in grid steps: jagged teeth),
    then blurred.
  - Wasteland: from its south shore (the Grey Strand) to the Spine's crest (the land past the crest, falling to its old
    north and east shores, is none of it; west of the crest's end the Withered Forest's north edge is the inner edge);
    MIRRORED (its west and east swap: turned without a mirror its high east end stood against the Graveyard's Grave
    Fields as a 140 m wall); DEPTH 2,700 m. Its ground is WRLand.cpp's own function ported (`wasteOldRaw`: the crest
    curve, HashI noise on its seed, the south shore's beach only, the features); past the crest W6 the Spine's foot.
    Anything moved whole by the map is mirrored too (`MIRROR`: an old yaw a becomes turn - a).
  - The new inner ground falls from the old inner edge's profile (`edgeProfile`: just inside the edge, every 4 m across,
    smoothed; a few samples moving along a ragged edge drew fine stripes). A wedge's span is tested just inside the coast
    (past the coast it shrank where the coast swings in, and the old lines fanned into that corner).
  - Sub-zones G1-G6 and W1-W6, letters ( ) [ ] { - and } ; : , . / (round_ground.mjs SUBLETTER); surfaces g_* 96-107
    (the Graveyard's old classes) and w_glass, w_burnt, w_blacksand 108-110.
- **Cut at their mapped spots, round** (round_ground.mjs, after the shapes): the crypt mouths' porches and holes, the
  subsidence pits (filled in the old ground before the map: they came out as troughs), the two shafts; the Great Rift's
  round hole with its worn lip, the hollow crust's pits (both left out of the old ground, `wasteOldRaw(at, true)`). The
  catacombs, crypt stairs, shafts and the rift are underground ways in the island land. Neither land's road lowers the
  ground (the passes step skips them); the Graveyard road follows the old Funeral Road to the Chapel of Nhal and the
  Rootgrave Road through the pass (ROAD_VIA.graveyard). The Wasteland's four caves are land caves (w1-w4).
- **Content** (`Tools/terrain/grave_waste_content.mjs`): Data/wildreach_graveyard.json (Data/graveyard.json's schema;
  the catacombs keep their depth room by room and point by point; toro, trees, grave rows, bone pits and subsidence by
  hand), Data/wildreach_wasteland.json (the land file's content without its ground: groundFrom "island"; zone polygons
  traced every 25 m before they move; the Great Rift and the Unmade Place moved whole about its middle), and both lands'
  shrines, path masters (Morwen, Maren) and biome rows in Data/wildreach_world.json. Dressing on the new ground
  (`grave_waste_dressing.mjs`): chalk_rock and grave_shrub on the Downs and the face, void_rock and void_shrub on W6.
- **Walk test:** Tools/gwtest.ps1 (points from Tools/terrain/gwtest_points.mjs).
- **The roads** (round_ground.mjs logs each road's worst cut and bank): the Rootgrave pass is the Spine crest's one low
  point (~230 m; the rest 300-680), and past the crest the Downs fell at 25-28%, so the Graveyard road (on the old line
  down Rootgrave's cleft, an 80 m dip before the pass) was graded through the pass in a trench 100-170 m deep. It now
  keeps east of the cleft, climbs at 16% (as the Storm's), up a notch cut along it from the plateau (GR_PASS: cut only,
  its sides steepening outward so they meet the spurs), and down a ramp raised under the coombe below the pass (fill
  only, ahead of the top); round the Lychgate Chapel's yard (it ran through the chapel) and 38 m off the Chapel of Nhal's
  side (it ran through its nave). Toro the road runs over stand on its verge. Past the Chapel it swings north round the
  Flue (12-08: it ran 113 m from the Flue's axis, over its hole, and the walk test's walker fell to the Fall Field), 176 m
  from the axis at the nearest, 35 m clear of the hole. The Wasteland road keeps to the Spine's
  foot (the low valley at x -900 .. -1150) rather than the Withered Forest's 130-140 m shoulder.
- **The walls eased** (look round 1): the map squeezes the Graveyard's width about 2x near its inner edge, so the Spine's
  face and Rootgrave came out as walls drawn as stretched stripes (half the face over 45 degrees, a fifth over 65), and
  the Wasteland's flattened squares cut 100 m walls into the Hollow. A talus over both lands (GR_TALUS 42 degrees: each
  pair of neighbours steeper gives earth from the higher to the lower until none is; earth crosses their border; at
  50 the faces still drew the ground's texture stretched down them as walls). A mean of a cut-only and a fill-only
  envelope was quicker but left flat pyramid facets. The talus raises Rootgrave's narrow notch (the spurs settle into
  it), so the pass is carved: a notch up from the plateau and a ramp down the coombe, each cut and filled to the
  road's 16% (sides 40 degrees cut, 22 filled).
- **Look round 1, ground:** the Graveyard's slope rock turf-grey (the Spine's face a weathered chalk); at twice the other
  lands' brightness its strata drew every slope over 33 degrees as pale rippled stripes. The Wasteland's sub-zones paint
  their own ground in patches (charred litter, cracked flats, ash toward the rifts, shingle, lichened rock on steep) and
  their colours part (it was one tan from shore to rift). Dressing over every sub-zone (holly round the graves, hazel on
  the Downs, bones in the Bone Pits, charred stands in the Withered Forest), shared kinds added to the other lands'.
- **Fixes in play:** the crypt apron has a floor round its stairwell (the ground's hole drops 4 m cells round it: the walk
  test's walker stepped back off the porch and fell through); the Rift's "the black took you" only within voidReach of
  the rift (tuning voidBosses; it took any body in any ground hole on the island below 16 m); catacomb doors 60 cm off
  their galleries on both islands.
- **Look round 2, ground:** the eased faces came out 42-degree planes (the Downs' tops cones, the Spine's face a dam's),
  so after the second talus their steep ground is given rock as the Storm's was ("faces", round_ground.mjs): taken from a
  point wandered up to 10 m, beds 6-11 m thick laid lightly at a wandering offset (ledges that break off), roughness,
  spurs and gullies 160 m across on the steep ground, and the wander, fine roughness and 90 m spurs from ~11 degrees (the
  pass's ramp and the banks' planes were smooth fans of facets). A chamfer distance keeps it 6 m off (eased over 28 m
  more) the road beds, caves, hidden ground, the other lands and both lands' places as the last chain wrote them. Crests
  are rounded first (over 1.5 m above their 40 m mean, most of the way down to it): the Downs' cones are domes.
- **Shelves** (SHELVES): the places the talus left on 40-degree slopes stand on level shelves cut at their ground's mean,
  eased out: the Ash-cast Cage (L7) and its watchers, the Hollow Fort (L5) and its war rack, the Root-split Tombs (H12).
  Cut again after the second talus (it filled the cage's shelf back in from its cut face; held fixed through it, the
  eased slope stood over the shelf's edge in an 80-degree step). The Last Pilgrim (S23) stands at the viaduct's gorge by
  design: no shelf.
- **Look round 2, the roads kept clear:** the island road is in the Graveyard's content as `island_road` (8 m), so the
  places keep off it as off the old roads (the chapel's new churchyard wall crossed it; its wall now opens for it between
  gate piers); the Wasteland's content has `keepOff` lines (the road, 4 + 22 m) that the seeded kit places skip
  (WRLandSites: a vista's steps stood on its edge). forest_dead left both lands' dressing (bare untextured poles).
- `RG_PROBE="x,y;x,y" node Tools/terrain/round_ground.mjs` logs the ground's height there after each stage (found the
  passes step lowering the Graveyard's mounds by 35 m; stages shapes, talus, cuts, pass, places, gullies, pads, faces,
  zones).
- **Look round 3:** the Root-split Tombs' shelf, levelled at its ground's mean on a 30-degree flank, stood out below as
  a 10 m drum with steep sides: a shelf can be set down into its slope (SHELVES' fifth value, 4 m there; a terrace cut
  above, little fill) and eased out wider (22 m). Rootgrave's notch runs along the cleft's side, and cut with 40-degree
  walls both ways it left a 3-4 m levee between the road and the cleft's floor: on the downhill side (the lower ground
  25 m out) its first GR_PASS.bench (15 m) stay within 1.5 m of the road, the ground falling away past them. The yews'
  generated clumps under the scanned leaves are smaller (0.58) and near-black, plain (they showed as pale pillows
  between the leaves). `wr.MeshMem` logs what the procedural meshes hold on the CPU by actor class and the 25 biggest
  actors (the memory budget).
- **Memory (look round 3):** the client's private bytes were 22.2 GB with both lands live (19.3 before them);
  `wr.MeshMem`: procedural meshes 3.2 GB, of it the Graveyard's scenery 1.1 GB (7.1M vertices) and the island's caves
  1.2 GB. `-wrscenerycost` (as the Desert's) put 5.8M of the Graveyard's in the catacombs: the Chandelier Hall's (C5)
  three skull bands and four skull pyramids (~2,300 skulls) and the Ossuary's bone-walled galleries, each skull six
  lathe balls and two jaw limbs, ~870 vertices. A skull is now ~200 (fewer sides on its small parts) and a long bone half
  what it was; FBuild::Ball takes its sides and rings and leaves its 0.5 cm poles open (FWRToolMesh::Lathe bCaps: the two
  cap fans were nearly half of every ball's vertices, in every land). The Graveyard's scenery is 2.1M vertices (339 MB);
  all procedural meshes 2.4 GB; the client's private bytes 20.8-21.0 GB (memG / memW spots). The caves (7.7M vertices)
  are the next budget item.
- **Nights (look round 3):** the Wasteland reads by moonlight, its crystals, the Beacon's beam and the camps' fires;
  the Graveyard is moonless by design (cooks/biome-graveyard.md 2.7, WRSky GraveMoonless): only its lanterns, chapel
  windows, shrines and grave-lights. The Grey Strand (W2) has its own soft shingle (w_shingle, class 112, a third sand):
  the shore's hard-edged shingle drew stepped 4 m outlines on its pale ground, read as blocky shadows by the Beacon.
- **The catacombs (look round 4):**
  - **Air:** under the ground the air is its own (AWRSky GraveUnder, eased off WRGrave::InCatacombs). The fog is near-black and thin at the camera at any depth (`graveyardWorld.sky.underFogColor`, `underFogDensity`, with code defaults). The sky's ambient light and the sun's glow are out of it, and there's no ground mist.
  - **Light:** candles and lanterns, every one an `UnderLamp`, which isn't drawn past 50 m (a hundred and more burn all day).
  - **Seams:** every coursed wall has a backing slab, so its joints are grooves, not slits onto the ground's culled underside.
  - **Gallery ends:** `grave_waste_content.mjs` levels each one to its room's floor, square to its wall for 3 m. Each kit room sits on its stub's floor and turns square to its gallery.
  - **Stubs:** each runs from StubFoot, where its line leaves the gallery's inner face (or a corridor room's), to its room's wall. That gallery's wall gets a cut door with a lintel.
  - **Rooms:** a niche wall leaves out the niches across a door (the room's gaps). Where a gallery meets a room square, its vault starts 15 cm past the wall with a door head over the lintel's height.
  - **Bends:** a gallery's bend is closed by a slab only as long as the wedge it covers (not a round one 3 m across). A sharp turn onto a long stair has the turn on the level, with the stair starting a landing on.
  - **Watchers' Vault:** its shrine stands on the room's floor (SiteGroundZ under the land's ground traces to the floor, not the downs' grass), and its runes and fire are dimmed underground (`AWRShrine::RuneScale`, `world.shrineUnderLight`).
  - **Shrines:** the Graveyard's shrines have their own dressing, guttered candles round the dais.

## Slice 10: the Ocean shore (from 11-28)

The last land above ground (the standing plan: every above-ground land all the way through, creatures last with
Raven). The Old Island's Ocean & reefs (Tools/terrain/ocean.mjs: Data/ocean.json, Data/lands/ocean.json +
ocean_ground.bin) is a strip of its east coast and as much sea: the Spine's ridge at its back (430-480 m), the Salt
Terraces in benches, the Blowhole Shelf and the White Strand, then the kelp, the reef crest (650-950 m out), the slope,
the Blue Wall (-35 to -70 m) and the abyss (-90 m) 2.55 km out; most of its places are in that sea.

- **Map (Tools/terrain/ocean_map.mjs):** as grave_waste.mjs, v across and u in from the coast to the Spine's crest
  (DEPTH 2200 m), **mirrored** (its old south, the Mangrove Mouth and the estuary, beside the Swamp's delta; its north,
  the Blowhole Shelf and Siren's Hollow, by the Graveyard). New: **the sea maps too** (u < 0): its first SEA_KEEP
  1000 m as it was, the rest pressed into the room inside the island's heightfield (x0.26 by the Graveyard .. x0.64 by
  the Swamp). Heights: the Spine's excess over its 60 m foot x SPINE_K 0.62 (crest ~320 m, the Graveyard's Spine face
  312 m), eased away over 1.2 km of the old land toward the Swamp's side; the terraces, shore and sea keep theirs.
  Things laid out about a middle move whole (`rigidAt`: the caves', the Hall's rooms, the Pound).
- **Ground (round_ground.mjs landO):** the old ground and sea floor where they map; past the crest **O6 the Saltgate
  Vale** falls to the meadow (O_FOOT 950). The Ocean has its own coast and sea: the generic beach and floor only at its
  borders, eased out over BLEND_W. The Pound's ground is stamped round (rigid, 145 m). Underground ways for the Hall's
  rooms (`OC_UNDER`, a room's radius + 6 m) and its ways in; its caves are land caves (below). Sub-zones O1-O7 on the digits 1-7 (each land's own letter before
  its sub-zones; only the Ocean's 6 was still drawn), its sea sector O4/O5 out to the island's edge; surfaces o_* 113-127.
- **The stream (round_island.mjs + ocean_stream.json):** the Spine stands across the lake's stream's way, and Saltgate (the
  pass, its saddle at 61 m) lands where the stream met the bay, so the stream now runs straight from the lake's outlet down
  the Vale to Saltgate's mapped saddle and on down its valley and the Gate Inlet (ocean_map.mjs streamWay); in the Ocean
  its valley is its own (banks 7 degrees, steepening to meet any ground by 560 m: the old 0.17 bank ended in a step
  against the Spine), carving the saddle to ~7 m: a water gap. The Ocean's road (ROAD_VIA.ocean) climbs the valley's east
  bank and runs 60 m east of the stream down the Vale; it keeps its ground (no pass lowering).
- **Layout changes:** the reef bay's four islets are gone (the Drowned Hall lay under one, the Reef Lighthouse on another);
  BOSS_AT.ocean is Thalassor's Pound.
- **Content (ocean_content.mjs -> Data/wildreach_ocean.json):** the same schema; heights over the ground except what the
  sea's level sets (caves' floors and roofs, the Hall's rooms, air pockets, the Pound's flat, nodes in the Hall and caves);
  land sites on the new ground; `turn` on the caves and the Hall (their offsets already turned), the Pound's stairs,
  mirrors and sluices as world yaws (the old file wrote compass bearings: yaw = bearing - 90), rips' seaward `dir`, the
  King Tide's `bore` line and inland bearing, the tide region's `tide.outline`, `mirrored`; Hae-won's floor from her
  house's ground. World rows: 5 shrines, Hae-won, the biome row. Dressing (ocean_dressing.mjs): the old land keeps only
  its own decor (WROceanScenery) and the shore's wrack and pebbles; the Vale gets wind-bent scrub and granite.
- **Code:** FWROceanData per map (WRBiome::DataFile, the zone grid for Contains/ZoneAt/InSea, BelowTsunamiLine without
  Old Island x), the world gated by LandHere and waiting for the map's land, caves and Hall turned with their data, the
  Pound's bearings shared by its builder and the boss's mirrors, rips by `dir`, the King Tide by its bore, creatures held
  (Life, the King Tide's strandings, the boss spawners; the arena's props stand). The tide region per map
  (WRTide: the outline's distance field, a still volume to -110 m and moving bands over it, one volume a frame), the sea's
  detail following it, underwater sight by the island's zones on a map file, sea-floor chunks kept under the Ocean's sea
  (34 more), and the deep rescue (WRGameMode) skips a body over a land's own ground.
- **Look round 1 (11-28):** underwater grade and fog by the camera's point (WRUnderwater::ViewUnder); the Ocean's sea mask
  to the high tide (OCEAN_LAND_ABOVE 2.8 m); o_road a pale soft track, o_pool wet rock, the old surfaces sampled with a
  wander; heights over the old raw ground (oceanRaw); the Sluiceway Bridge snapped to its channel. Tools/octest.ps1
  (octest_points.mjs): the road, the mine, the Pound's stair, two dives, the frame rate at the camp and over the reef.
- **The evening's shadows (look round 2, island-wide):** at a low sun every ground chunk between the sun and the sea floor
  in view was drawn into the virtual shadow pages (the reef from the Bell Tower 24.9 ms of draw at 18:00). Config
  DefaultScalability [ShadowQuality@3] r.Shadow.RadiusThreshold=0.03 (the engine's Epic 0.01): 8.0 ms there, ~6.5
  elsewhere; side by side at 1/3/6% the ridges' and houses' shadows read the same.
- **Caves are land caves (look round 2):** the five Ocean caves are laid by round_ground.mjs with every land's caves
  (island.json caves o1-o5, biome ocean, theme = the old id; WRLandCaves builds their rock) on their old rooms: each moved
  whole (rigidAt about its first room), a hall per room at the old floor (radius x1.05 by x0.82-0.92, turned at random),
  tubes between rooms that don't overlap, a pocket (the cache) off a chamber. Ways in: the Saltkin Mine's adit from its old
  mouth at the hillside's height there (87.4 m: the old 60 m floor was 26 m under the new ground; ocean_content.mjs moves
  its nodes and pockets by the same) with a spoil terrace in front; the sea caves' ways rise out of the sea floor at a
  grade of 0.5 (swum: `swim`, out of the walk check); Siren's Hollow under its own headland (raiseCave: ~22 m), its
  mouth at the sea's level in the flank, its sea way from the deep side, its ledge the cave's bench [24, 3] (z +4, every
  way below it widened by the bench's depth), its cache a niche off the ledge; the Blowhole Grotto under a knoll with the
  Spouting Horn's vent a shaft (no talus: dressCave's skylight dressing only for a shaft with one); Lazarus Deep's
  side chimney up to a pocket at -40 m. The raised ground is given surfaces (wet rock under 1.4 m, granite where steep,
  terrace turf on top). Saved/RoundIsland/ocean_caves.json -> wildreach_ocean.json caves[].landCave, mouth (the opening:
  offset, z, facing out), floor.
- **The Drowned Hall moves whole:** its ways' own points, its air pockets, the Bell Tower and its bell window, and the
  nodes in its rooms and in the caves turn with the rooms (ocean_content.mjs rigidPt; point by point the tower stood 32 m
  from its chamber). Its ways in are open: a 4 x 4 m hole at the Bell Tower's stairwell, a trench scoured to the Low
  Gate's sill (7 m wide, rising 0.18 over 16 m), a hole under the Long Dyke's 7th stump for the Sluice culvert; each held
  as underground (OC_UNDER).
- **The Gullery (look round 3, 5)** is a sea cliff's: round_ground.mjs sets it on the nearest real open-sea shore to
  where it maps (its foot 0.3-2.5 m up; facing the deepest water 30 and 80 m off, the sea shelving away before it, 1 m
  deep 30 m out, 2 m 60 m out, 3 m 100 m out and 1 m 35 m to each side; the land 1.2 m up 30 m behind and 24 m to both
  sides; 90 m clear of the other places, 120 m of the caves' mouths). Until look round 5 it stood on a channel through
  the tidal flats; it is now on the north coast over the reef bay, ~430 m from where it maps. A headland is raised behind
  it to the crag's top (19 m, a rolling turf top falling back to the ground over 25-110 m inland and to its sides
  steeply from 10 to 24 m out, so the crag is the promontory's face; its sides laid in rock by rockHeadland, bare granite
  where steep), the sea let in to its foot (2.2 m under it, out to 36 m). Its spot goes to ocean_content.mjs in
  Saved/RoundIsland/ocean_places.json.
- **The caves' dressing (look round 3):** cave_layout.mjs has the Ocean's own set (it gave them the Volcanic's cracks,
  embers, lava benches and sulfur): a chamber under the sea lit blue-green from its water (Lazarus Deep's cold blue,
  faint), one over it with tide pools in its floor's hollows; the Saltkin Mine's lamps, warm, in each chamber and every
  16 m along its drift. What is gathered in the caves stands at the land cave's ore spots, with rock salt in the Saltkin
  Mine (3) and oysters in the Pearl Cave (4, under the sea). The Pearl culvert (to the Hall's Pearl Beds) is left out: the
  Pearl Cave is 450 m from the Hall on the round island.
- **The headlands in rock (look round 4):** round_ground.mjs rockHeadland() lays a raised headland's steep ground in
  rock as the Graveyard's faces are (wandered 8 m, beds 4-8 m thick, roughened, spurs), only ever raising it. Siren's
  Hollow's cover is first made a mesa (its raise brought most of the way to its top from 45 % of it, nothing within
  22 m of the mouth or the sea way changed), then rocked; the Gullery's headland is rocked beside its crag, not under it.
- **The sea's shallows (look round 4):** the sea material (the WaterMaterials pack's M_Ocean) colours its water by depth
  and view angle from Colour (shallow) to ColourDeep, so anything a metre under took the shallow colour as a pale halo.
  tuning sea: Colour 18,64,80, ColourVariation 14,50,64, Opacity 0.6, FadeDistance 100 (darker, clearer: the floor
  shows through). WRSea's mesh has no vertex colours (white), so the pack's edge-foam branch is off and its shore waves
  are drawn everywhere (sea.scalars OceanShore_*). wr.SeaParam / wr.SeaColour set its numbers and colours live.
- **Under water in a skylit cave:** WRUnderwater::ApplyFog holds the sky's volumetric fog off while the camera is under
  water (a skylit cave turns it on by day for its beam, and it is lit only by lights: the Blowhole Grotto drew black).
- **The journal map (11-28):** the map tab and the death screen's wake map drew the Old Island's picture (Data/UI/map.png)
  on the round island. `Tools/terrain/round_map.mjs` draws Data/UI/map_L_Wildreach.png from the ground (one pixel a
  4 m sample: the navy sea darkening with depth and a pale glow on the coast, the land in its own surface or zone colours
  shaded from the north-west, contours every 50 m, the lake, the Swamp's open water and the rivers), and
  `WRMapPicture` (WRMapReveal.cpp) picks a map's own picture and bounds from tuning ui.maps.<map> (min, size cm,
  pixels), the fill-in map's grid with it. Quest map marks (world.json quests "mark", the Old Island's) show on the round
  island only as its own: each master's row in Data/wildreach_world.json carries "marks", moved with its land by the
  land's content script (`WRWorld::QuestMark`). `Tools/terrain/round_pois.mjs` puts every land cave with a surface
  way in on the map (only the Volcanic's and the Tundra's were); the Wasteland's camps are named.
- **The Ocean's cleanup (11-29):** its tamarisk scrub is the map's dressing (ocean_content.mjs writes the moved rows to
  Saved/RoundIsland/ocean_tamarisk.json, ocean_dressing.mjs lays them as storm_shrub x1.3 off places, roads and the
  meadow): as WROceanScenery code meshes its 1783 bushes held 1.8 M vertices. wildreach_ocean.json leaves out the old
  keys nothing reads (yMap, sea, zones, sluiceway, routes, portalSlots; the Sluiceway Bridge is seated from the moved
  line in ocean_content.mjs itself). The C++ dropped its stand-ins for generated meshes (all are in Content/Art/Gen:
  the mesh loaders warn if one is missing), its unused builders, parameters and parsed fields.
- **Corals (11-29):** the six coral heads (branch, brain, table, pillar, fan, finger) are generated meshes
  (`Tools/art/ocean_meshes.py` coral_head, `WR_OCEAN=coral`: SM_OceanCoral_<Kind>_<Orange|Pink|Cream>, 1 m at scale 1,
  vertex-coloured) drawn by `OcCoral` (WROceanScenery.cpp) through OcGenPaint (M_OceanPaint) as instanced parts, the
  colour slot `(Seed + Variant) % 3` as before; OcCoralHead (WROceanLook.h) stays as the fallback if a mesh is missing.
  Ocean code meshes 276 -> 55 MB at the strand camp, client private 22.3 -> 21.8 GB; reef frame 12.82 ms.
- **The front end (11-29):** GameDefaultMap is L_Wildreach (the menu's island: no world, nothing saved); its camera
  is tuning flow.menuCameras.L_Wildreach (the lake, over to the volcano and Hearthmoot); leaving a world opens the
  GameDefaultMap; Tools/package.ps1 cooks both maps; Tools/uishots.ps1 -MainMenu starts on the GameDefaultMap. A world's
  first 2 s / 20 frames aren't drawn (Wildreach.cpp WRFirstDraw, flow.firstDrawSeconds/Frames): its first frames
  faulted the GPU in Nanite's VSM culling about one world load in two (standalone or hosted, either map).
- **Run order now:** `round_island.mjs` (layout changes only), `fire_frost.mjs`, `forest_swamp.mjs`,
  `storm_desert.mjs`, `grave_waste.mjs`, `round_ground.mjs`, `fire_frost_dressing.mjs`, `forest_swamp_content.mjs`,
  `storm_desert_content.mjs`, `grave_waste_content.mjs`, `ocean_content.mjs`, `forest_swamp_dressing.mjs`,
  `storm_desert_dressing.mjs`, `grave_waste_dressing.mjs`, `ocean_dressing.mjs`, `round_pois.mjs`, `hearthmoot.mjs`,
  `far_canopy.mjs`, `round_map.mjs`.

## The creatures (12-01, after the creatures pass)

- **On:** tuning roundIsland.landCreatures 1. Until now the seven lands the map brings by their own files held their
  creatures off (WRBiome::CreaturesHeld); the Volcanic and the Tundra had theirs since slices 2-3.
- **Dens:** Tools/terrain/round_life.mjs (run after the dressing scripts) adds dens for the Ancient forest, the Swamp, the
  Storm peaks and the Graveyard to Data/wildreach_life.json beside the Volcanic's and the Tundra's (WRRoundIsland
  PlaceLife: a day pack and a night pack each, out within 120 m of a player). The Old Island's spawn regions
  (spawn_regions.json, WRWildlife) only run on its walk map; their tables are given out by sub-zone here, the new
  sub-zones (F6, S6, P6, P7, G5, G6) from the nearest in kind, at the Volcanic's and the Tundra's density (6.2 per km2,
  fewer on the heights): 207 dens. The Desert, the Ocean and the Wasteland bring out their own populations and the
  Graveyard's catacombs their dens, as on the Old Island.
- **Invasions:** the ring's own pairs in Data/wildreach_world.json "invasions" (round_life.mjs): one each way over
  every border, the attacking land's Old Island party, mouths about 150 m either side of a crossing found on the
  zone grid (a road's where one runs there), named by compass ("the east road", "the west marches");
  perWeekScale 12/18. UWRWorldSystems::InvasionPairs reads them on a map with lands of its own.
- **Far from players:** a far-detail land is solid only under bodies (LodTick, every 0.4 s), and caves and the underground
  ways only near players. So on this map a spawner that would put its pack out at once (the Forest's and the Swamp's
  cave packs) waits for a player within roundIsland.packActivation (120 m) like a den, and a creature put on the ground
  makes its chunk solid first (WRLand::SolidAt). Before, the cave packs fell for kilometres between rescues and the
  Wasteland's bosses dropped 16 m at world start. The Hollow Root's sleepers (WRForestHollow) likewise come out only
  near a player and are put away after everyone goes; the rescue leaves bodies that are rightly underground (the
  catacombs, caves) where they are, as it does under a landscape.
- **Run-back stones:** storm_desert_content.mjs and forest_swamp_content.mjs seat each arena's run-back where the ground
  is level underfoot, no cliff falls away within 12 m and it stands dry (a road point first, then about its own height,
  then any, within 150-200 m); the map had carried Galvara's onto a needle's brink. Unchanged where already fine.
- **Invasions into the Volcanic and the Tundra:** their creatures are the map's own (not WRBiome::IsLive), so the
  invasion check counts a land of the map's own world file whose creatures aren't held (WInvadable).
- **The layers' creatures** (12-02): the Crystal caves' and the Fungal caverns' dens and bosses fill as their rock
  streams in near players; the Sky islands' populations by zone over all their islands (the Drift's too).
- **The war hall (12-02, Raven: "At Hearthmoot"):** the Fire and Frost hall's gate stood by the Old Island's North pass;
  here it is a door into the bank under Hearthmoot's hill by the south-west road (wildreach_world.json "warHalls",
  round_life.mjs; WRWarHall::Start), in a knoll of the cliffs' basalt panels. Its hall is in its own space, as before.
- **Check:** Tools/lifetest.ps1 (points: Tools/terrain/lifetest_points.mjs).
- **Run order now:** as above, with `round_life.mjs` after `ocean_dressing.mjs` (before `round_pois.mjs`).

## The layers: the Crystal caves, the Fungal caverns, the Sky islands (12-02)

Raven: "Build the sky islands, Crystal caves and Fungal caverns next". Each is the Old Island's own layer moved onto the
round island by a content script (its map file, the same schema as the Old Island's file), its C++ reading the map file
where the map brings it (WRFarm's brought list: `crystal`, `fungal`, `sky_islands`).

- **How a cave layer moves** (Tools/terrain/layer_map.mjs, shared): a polar map (old x to the distance out, old y to the
  bearing, turned, never mirrored) for points; each hall moves whole, turned by the map's turn at its middle, and the
  tubes bend into the halls within 25 m. A hall overlapping a bigger one (a cup under a dome, an alcove) moves with
  that one and keeps its depth against the same ground (moved alone, the map's stretch put them 12-23 m off their
  tubes). Heights: the Crystal caves keep their depth under a ground smoothed over 400 m (compressed ×0.6 past 80 m);
  the Fungal caverns take one offset (-30 m: the Spine's flank bent depth-following tubes to 70 degrees). Then pushed
  down where any shape would have under 6 m of rock over it or come within 12 m of the island's own caves, the
  catacombs or the Great Rift; tubes no steeper than 22 degrees (stairs 40). The scripts write `Saved/RoundIsland/<layer>_cuts.json`
  for `round_ground.mjs`, which applies them **last**, after every pass that shapes the ground (before: Rootgrave's
  pass skipped their holes and the talus after the roads eased the Great Doline's cliff away, pulling the Spine down
  50 m round it).
- **What a run grows from the ground stays put**: each waking hall's mouth, the ways grown up to the ground (the rind
  ramp, the Sea Cave) and the Long Stair's pinned top are kept in the cuts file (`mouth`, `ext`) and reused while what
  they grew from hasn't moved; measured again on the trench they had cut, they shrank each run.
- **The Crystal caves** (`crystal_content.mjs` -> `Data/wildreach_crystal.json`): under the Forest and the Tundra, 44
  halls, 49 tubes (13.6 km), floors -114..33 m. **The Severance**: a gorge from [3358, -892] on the Forest-Tundra border
  down to the Severance Gate, walls at 75 degrees in scree (`slopeRock.noWallClasses`: no ice or rock wall grown out of
  them over the gate's passage), the gate's passage opening from its wall through a notch. The rind ramp (D3) carries
  on up at 16 degrees to the ground. Keystone chimes and the Prism Crown's spires move with their halls.
- **The Fungal caverns** (`fungal_content.mjs` -> `Data/wildreach_fungal.json`): under the Graveyard and the Wasteland,
  58 halls, 71 tubes (14.1 km), floors -250..71 m; the six dolines open to the sky. **The Great Doline** on the Spine's
  west flank: its floor 30 m under its lowest rim (on the slope the old depth under the rim's average left a shelf),
  its uphill side a cliff; its spiral stair (D6) and the tube from it to the Silk Larders placed by the hall they stand
  in (by the Silk Larders they had been 180 m from the doline). The Sea Cave's and the Long Stair's mouths come up
  through trenches. **The Flue**: the shaft up from the caverns' floor (-70 m) through the ground at [-834, 1928], 266 m
  across (the ground hidden within 141 m), its Fall Field, shrine, fallen champion and breath vents; its wall rises to the
  ground at each bearing and a collar in the land's own material covers the hole's stepped edge (WRSkyScenery2). The
  Great Doline's floor is flat over its radius (130 m; its spiral's mouth stands on it), its sides eased back out over
  80 m (its rim measured 90 m out).
- **The Sky islands** (`sky_content.mjs` -> `Data/wildreach_sky_islands.json`): the Old Island's W1, W2, W3 and W5 as
  one piece over the Desert and the Forest (bearing 0, 2.8 km out, ×1.3 in spacing, size and height spread: every glide
  line keeps its ratio, every bridge, stepping-stone line, cloud bridge, the Undercloud's bank and Kyrra's loop as they
  were), its lowest island 330 m over the highest ground under it; the Floating Shrines round the Flue at their old
  size, ~800 m over its rim (Aeolith's ring at 888 m, the Flue's updraft up to it). **The Drift** (12-03, Raven: "more
  larger land masses and less small ones"): 12 wild landmasses, 446-831 m long, the biggest placed first, each 70 m
  clear of every outline and within a glide (190 m between outlines) of an island placed before it, so they grow out
  from the clusters; off every bridge's and Kyrra's lines and the bank, each of its nearest island's zone and kind, as
  high over its own ground as its neighbours. Gaps are measured between the ellipses (each one's radius toward the
  other), not their short radii. A big plain top rolls in low hills (up to 3% of its size over 300 m, faded at the lip and
  round a pool: `FIsland::TopZ`); its trees, shrubs and outcrops keep the small islands' density (caps 420 / 1800 / 40);
  its top grid goes to 120 x 560. 59 islands, 3.3 km² of tops (it was 77 small ones, 124 in all, 2.8 km²); the sky's
  build ~+500 MB (was ~+414). **The Sky's air** on this map
  (`area`): the band and a disc round each island outside it, from 250 m over the ground up; under it the land's own
  biome (`WRSkyIsles::Contains`, asked by `WRBiome::At` before the land). **The lifts**: the lift-keepers' camps and
  cages on the island's ground under the Lift Steps; each shaft stands off its island (1.2 × the outline + 3 m) with a
  gangway from its top stage to the island's lip (`lifts[].lip`; inside the outline the cage rose into the rock and
  threw its rider). **The undersides** (WRSkyIsland, both islands): knuckled, lobed, stepped or broken roots, a second
  keel on a third of them, strata bands of white granite, grey, sandstone and limestone darkening to the keel, grass
  and vines over the lip, a crown of levistone at the keel.
- **The layers' starts** (Raven Q18, layout `starts`): Arcane in the Waking Geode 60 m under the north-east coast (its
  resonant growths, dust and outcrop; a tunnel up to a trench in the ground), Spore in the Waking Hollow under the
  south-west coast, Wind on the Waking Isle 350 m over the north coast (two stepping islands toward the band, a line to
  the ground, a thermal off the ground at each; the three build first, collision cooked, before anyone spawns). The
  camps come from each cuts file's `start` (island.json camp rows with a 4th number, the floor). A listen host logs in
  while the map loads, before the land's camps stand: the game mode moves them to their own start once they do.
- **Streaming**: both cave layers build their rock only near players (`crystalCaves.*`, `fungalCaves.*` streamIn
  30000 / streamOut 42000 cm / linger 20 s), building at once under a body standing where none is built yet; the sky
  builds all its islands at load (~9 s over 149 frames on a server; its lamps only within `skyWorld.lampCull`).
- **Checks**: the walks out of both waking halls and down the Severance through the gate, a listen host's first spawn
  (Wind on the waking isle, Arcane in its geode, Fire at a Volcanic camp), teleports onto islands, a ride up a lift and
  onto its island, a fall into the Flue ending on its floor; the Old Island's counts unchanged.
- **The look round (12-03):** the cave layers' rock in their own materials (M_CrystalRock, M_FungalRock, built by
  Tools/terrain/build_cave_rock_materials.py), smooth normals; a lip in the ground's look round every hole (WRCaveSkin);
  the Great Doline's steep sides in a limestone wall (M_LayerWall); the Hall of Beams' selenite prisms. The ways out
  (round_ground.mjs ramp entries with a 4th number) are cut in the island's own ground, flat 6 m either side and eased
  up over twice their depth behind and beside each point (8 m at least, and ahead of a portal), only their portals
  hidden; a way grown up to the ground first drops what isn't 3 m under it (the Long Stair). round_pois.mjs (the last
  writer of the dressing file) clears the dressing out of the trenches and off the holes. The Severance's sides are
  wall_rock (rock walls grow), scree only on its floor and within 24 m of the gate. The fungal ways down a doline or a
  shaft (WRFungalScenery Helix, Embed) follow the rock's real wall (the caverns' Air). The sky islands' tops are one model (WRSkyTop: paths, terraces, beds, turf layers) that the ground, the
  dressing (WRSkyDecor) and the near grass (WRSkyCover) read; skyWorld.topStep (3 m), decor.*, cover.* tune them.
- **The conifers** (12-28): `SM_Spruce_A..C`, `SM_Pine_A..C`, `SM_WindPine_A..C` in /Game/Art/Gen, Nanite, made by us:
  `Tools/art/conifers.py` (the shapes), `pine_bark.py` (the bark, drawn in Blender), `make_conifers.py` (run in the
  editor: bark, materials, meshes), `conifer_preview.py` (a picture without the editor). Wind pines stream along their
  own +X. M_ConiferNeedle / M_ConiferBark take Snow 0..1 (`world.pineSnow` in the Tundra).
- **Run order now:** as above, with `crystal_content.mjs`, `fungal_content.mjs` and `sky_content.mjs` after
  `ocean_content.mjs` (the sky reads the Fungal caverns' flue); each cuts file is applied by the next `round_ground.mjs`.

## How it is built (from slice 1, 11-19)

- **Its own map:** `L_Wildreach` (sky, sun, fog and clouds only; everything else is built by code at runtime). The Old
  Island keeps `L_Island`. A world remembers its map (`info.json` "map"); the New world form chooses it.
- **The ground:** `node Tools/terrain/round_ground.mjs` turns this layout into one heightfield land,
  `Data/lands/island.json` + `island_ground.bin` (4 m samples over ±6.6 km, zlib), with a zone letter per land (its
  biome via `zoneBiomes`), the meadow (M), the city's hilltop (C) and the sea floor (~, D). Its far detail levels and
  collision-near-bodies keep 95 km² of runtime ground cheap. Each land's slice replaces that land's first-pass shape in
  the same script, so borders stay crack-free (one ground).
- **The sea:** `Data/sea_mask_L_Wildreach.json` from the same script; the sea and the water you swim in pick the mask
  named after their map.
- **The city plan:** `Tools/terrain/hearthmoot_plan.mjs` holds the streets (avenues, ring, alleys, lanes), the beach,
  jetty, reeds, footbridge, farms, fields, windmills and meadow trees. Both scripts import it: the ground cobbles the
  streets and stripes the fields, the city script puts houses on plots facing their street. Run order:
  `round_island.mjs` (only when the layout changes), `round_ground.mjs`, `hearthmoot.mjs`.
- **Ground cover and the safe meadow:** `WRRoundIsland.cpp` grows low grass near the camera on the meadow and yards
  (`roundIsland.cover*`) and puts one safe zone over the meadow (`roundIsland.safeRadius`, 1.3 km).
- **Playtest:** `Tools/roundtest.ps1` (server + a rendered walker + a second player; walks, swim, frame times).
- **Lights:** `fires` (hearth, braziers, lantern lights, torches) and `nightBlocks` (lit windows, lantern glass) in
  Data/hearthmoot.json; WRRoundIsland's `StepLights` shows them with the clock.
- **Only the round island's own things on its map:** `WRLand::OwnLandMap()` is true on a map with a land of its own;
  `WRBiome::IsLive` is then false for every Old Island biome (nothing of theirs is placed there), while
  `WRBiome::IsContentLive` (recipes, crops, dishes, factions) is unchanged. Each land's slice brings its content here.
- **People:** hearthmoot.json "people" (walks + walkers, sellers, standers) spawned by WRRoundIsland on the server
  as AWRWorldNpc townsfolk / seller / guard; a seller trades from its TradeTable (world.json trade). Plain faces, net
  cull 90 m, pose and tick throttled by distance (StepCrowdCost); `wr.HidePeople 1` hides them for frame checks.
- **Rooms you walk into:** `hallInside` and the inn in hearthmoot.mjs (`wall` with openings, `openRoof`, `table`,
  `lampHang`); their floors in "floors" keep the grass out; fires kind 4 / 5 light them.
- **Sound:** sounds.json ambient beds on the island's zones (zone.yards / zone.city / zone.meadow, .day / .night).
- **Each slice is finished before the next** (Raven, 11-19): audit it from many angles, day and night, fix everything
  in it, make it alive (people or creatures that belong there) and explorable (key places you walk into), and list
  only what truly belongs to a later slice.
- **Hearthmoot and the forts:** `node Tools/terrain/hearthmoot.mjs` -> `Data/hearthmoot.json`, built on every machine
  by `WRRoundIsland.cpp` from the building look's blocks (no replication); its solids are hidden boxes.
- **Pictures:** `Tools/terrain/spotshots.ps1 -Map L_Wildreach` (camera spots in game cm: map metres x 100), or
  `Tools/look/look.ps1` (the game played off screen).

## After the play test (12-27, 12-28)

Raven's aim: a game like ARK or Valheim that people would pay for. What changed on the island, and which script owns it:

- **The Graveyard is walkable:** broad dales in place of deep grooves, the graveyards on level plots, a winterbourne in a
  bed by Washing Cove (`grave_ground.json`, grave_waste.mjs).
- **Nobody starts beside free stations** in any land; the workbench is 30 wood. A Wind start's camp stands on first_isle.
- **Hearthmoot's houses are walked into**, all of them (hearthmoot_rooms.mjs); furniture is drawn within reach only.
- **Ground cover** (`Data/ground_cover.json`): by land and zone, within 68 m, never on roads, floors, camps' trodden ground
  or a player's base. The sky islands use it too (`WRSkyCover`).
- **Rivers** have beds, foam and flow (`WRRiver`); trees moved out of them by clear_rivers.mjs.
- **Caves:** each of the 25 has a great cavern, a lair with its Great guardian, treasure and a second way back
  (cave_cavern.mjs).
- **The Storm's cliffs and coast:** storm_finish.mjs (rims, faces, the cape), cliff_keep.mjs (what stands on them keeps its
  ground).
- **The Desert's boss garden** (Sevenfold Wells) stands on level ground: level_places.mjs, called by round_ground.mjs. So do
  fourteen shrines (12-28). Alone it takes the places to level by name: `node Tools/terrain/level_places.mjs glass_scar`; never
  twice over the same one (the easing would ease itself).
- **The giants' bark** is `Tools/art/giant_bark.py` (`T_GiantBark_D/_H`; `roundIsland.bark*`).
- **Our own plants:** conifers.py (pines, spruces, thorn trees), dryland.py (date palms, prickly pears, saltbush),
  waterside.py (reeds, dune grass), all made into Nanite meshes by make_conifers.py. Names: SM_<Kind>_A..C in Art/Gen.
- **Building the places:** the seven lands share one allowance of time a frame (`WRPerf::FBuildSlice`, tuning
  `perf.buildLoadMs` before the world is first drawn, `buildShare` and `buildMinMs` after). The world is not drawn until
  its art is in (`WRFirstDraw` in Wildreach.cpp, tuning `flow.firstDraw*`).
- **How many creatures are near you:** `WRNear 120` in the console, by kind and distance.
- **Over the land:** islands cast shadows only for someone up among them; falls, stairs and runes end where their island
  does; the Undercloud is a sculpted bank with ~55 m of sight inside; the desert's dust wall is built the same way
  (billows.py).
