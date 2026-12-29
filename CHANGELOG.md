# Changelog

## 0.9.0 (2026-12-29): the round island

Everything below down to 0.8.2: the round island (all twelve lands, the three layers, Hearthmoot), every creature's
own body, the look and polish rounds, and the fixes since. Released on Raven's OK (12-28).

### Raven's play test (12-27)

The goal from here: a game people would pay money for (ARK, Valheim).

- **The square in Hearthmoot runs smoothly**: ~47 ms a frame to ~20 on Raven's PC, no more 100 ms bursts when you turn.
  Causes, largest first: the bounced light photographing tens of thousands of small blocks at once (small blocks are out
  of its scene now, and it takes 48 pieces a frame: Config/DefaultEngine.ini); every settings lookup walking the JSON
  again (`WRTune` remembers per thread); the island's caves being built at 4 ms a frame for minutes (1 ms unless there
  is rock missing near you, collision cooked in the background); townspeople running a survivor's whole tick; rifts,
  wards, chandeliers, spore clouds, springcaps, sky spots and the Vorhollow stage running at full rate kilometres away
  (`WRRest::Far`, WRSignificance.h); the ground asking every body about every chunk.
- **Every house in Hearthmoot can be walked into** (it was the hall and the inn): 526 of them with rooms, doors, windows,
  hearths and lamps, a stair and a bedroom in the two-storey ones (Tools/terrain/hearthmoot_rooms.mjs). The furniture is
  drawn only near you.
- **The sword is back in your hand**: start-up code put the placeholder weapon's size on the real one, a sliver beside the hip.
- **Minecraft-style hotbar**: the wheel and the number keys pick a slot, food goes in the hand and is eaten by holding
  the left button. The HUD stays up when you stand still.
- **Bows are drawn, held and let go** (a short pull is let down and keeps the arrow), with the string and the arrow in the
  hands; arrows shot on the move no longer hit the archer.
- **Simple commands** in the ~ console and the chat, the same word again turns it off: /fly /ghost /speed /tp /back
  /places /god /onehit /unseen /freeze /heal /unstuck /kill /give /spawn /time /weather /help.
- **? leaves a note** for whoever works on the game: a picture, where you stand, how you look at it and your words
  (Saved/Reports; F8 also sends it).
- **Bushes are gathered ARK's way**: E picks whichever bush you look at (it was only what your body faced), you turn to it, bend once and pull, hands only, nothing wears. Creatures come in round you more as ARK's do.
- The Graveyard: broad dales in place of the deep grooves, its graveyards on level plots; the floating puddle by Washing
  Cove is a stream in a bed.
- Travelling to a shrine (and `/tp`) sets you on its steps facing the fire: some put you in the fire bowl, up on a roof over
  it, or in the lake. Three shrines are out of trouble: the Still Pool's stood on the bottom of its pool with Yara
  (now on the shore), the Tithe Mound's was buried under a paved dome (real bone heaps ring it now), and the Severance
  Shrine was built 105 m underground.
- Waking at a shrine-stone puts you beside it, not in it; a new start has no free stations (every land); a Wind start's
  camp stands on its isle; roof panels on slanted roofs lie the right way.
- Townspeople's trousers move with their legs (UWROutfitMesh asks the body for the bones it needs).
- **Names and health bars only where they matter**: a creature shows its plate when you look at it, when it's hurt, when it
  is after you or while you tame it, never through a wall, fading in and out; two plates no longer lie over each other.
  They are in the game's own letters and colours, sized with the screen (they were always on, within 25 m, in the
  engine's test font). `ui.names.lookDegrees`.
- The souls counter stays on its panel; Settings names the ability in each slot with its own icon; the desert's dust wall
  no longer flashes five balls of light.
- **Grass and ground cover for every land** (`WRGroundCover`, `Data/ground_cover.json`, `WR.CoverReload`): blades, tussocks, moss mats, flowers, pebbles and fallen leaves within 68 m of you, coloured by the ground they stand on, with real detail up close instead of losing it. Camps have trodden ground round their fires, and nothing grows through floors, roads or your base. About 2 ms of graphics time.
- **Every scanned tree, bush and fern had been drawing black**: the forest kit's materials were saved for Substrate. `Tools/art/fix_substrate_materials.py` repairs them (run once after copying the kit in; `check_setup.ps1` says so).
- **The graphics-card crash right after a world loads, its cause** (`DXGI_ERROR_DEVICE_HUNG`, a page fault in Nanite's
  shadow culling; the "known flake" of the two-window tests, the ash coat's and the tessellation's hangs before it): Unreal
  5.8 keeps the scene's instance data in buffers only partly backed by memory, and its culling reads past the backed part,
  which faults instead of reading zero. `r.GPUScene.UseReservedResources=0` and `InstanceDataTileSizeLog2=-1`
  (Config/DefaultEngine.ini) make them whole buffers. The Old Island loaded side by side with another game: 3 crashes in 5
  loads before, none in 10 after. A second cause is an open bug of Epic's (UE-230827: Nanite's shadow culling racing Lumen on
  the async queue in a map's first frames): `r.Lumen.DiffuseIndirect.AsyncCompute=0` keeps them apart, at no cost we could
  measure. Neither is proven by a long run of play yet.
- **A new map's first moments**: the new map stays undrawn, behind the loading cover, until the art is in and frames run evenly (it was a fixed two seconds), however long that takes: it gives up only when loading has stood still for ten seconds (a flat 25 s limit drew slow loads too early, and one of last night's test runs crashed on it). The shader warm-up now really draws while the cover is down.
- **Arriving is smoother**: the lands build their scenery out of one allowance a frame, large while nobody is in the world yet, small once you play (`WRPerf::FBuildSlice`, tuning `perf.build*`); each had built a fixed few places a frame, all seven at once.
- **Caves like ARK's** (Raven: "long tunnels and little bubbles with stuff in them"): all 25 open into a great cavern 50-65 m across (a balcony, a ramp or a rock bridge, a lake or lava, crystals or glowing mushrooms, formations floor to roof), with a lair and its Great guardian at the end, chests with treasure and a second way back (`Tools/terrain/cave_cavern.mjs`). Bots walked all of them from the mouth to the chest and back. The rock is built only near a player, and nobody falls through a floor still loading. New rock and ice materials, `M_CaveGlow`.
- **Rivers are running water** (`WRRiver`, `M_RiverWater`, tuning `rivers`): a clear bed you see into, flow that follows the banks, foam where it is steep or shallow, in place of a blue sheet; `Tools/terrain/clear_rivers.mjs` moves the trees that stood in them up the bank.
- **The "strings" under the floating islands** were waterfall streams, stairs and shrine runes reaching for the land far below: they end where their island does. **The giant round shadow by the Sun Colossus** was a floating island's own: islands cast shadows only when you are up among them.
- **The sky islands grow the same grass as the land**, blade by blade in their own turf's colours; their bushes had been wearing bark for leaves (black).
- **Waterfalls are falling water** (`WRFallSheet`): sheets that hug the rock they run down, three deep, breaking white over
  the pool. The Great Falls; the Otter Steps, now five real steps in the stream bed (`Tools/terrain/otter_steps.mjs`);
  Copperfall, which had no water at all. The white discs in the pools and the glow-worm strings hanging in open air are gone.
- **Hair sits on the head it is worn on**: MetaHuman hairstyles are made round four different heads and all were fitted as
  if round one, so a third of the styles lay under the scalp (bald crowns). `Data/groom_fit.json` has each style's own
  fit on each face, measured skin to skin (`Tools/art/groom_heads.py`, `Tools/art/groom_fit.py`).
- **Hands and weapon in first person**: held up in front of the eye, swaying with your steps, laid over at a sprint, across
  you in a guard; a torch in the left hand; and swings of their own (a slash, the slash back, an overhead chop, a spear's
  thrust, a punch, a throw, the free hand out for a spell), timed to the blow (`AWRCharacter::FillViewHands`, tuning
  `fp.hold`). Nothing could be seen before: the body's own animation swings below the eye or through it.
- **Fists close round what they hold**, on everyone's screen (`FWRHeroAnimProxy::CloseHand`, `FWRBladePaths::GripIn`,
  tuning `anim.grip`): fingers bent about the knuckles, the thumb over them, the haft in the bend of the fingers. Every
  weapon, tool and torch had lain across an open palm. Weapons are turned in the fist so you see their face, and hang at
  your side when you stand (`player.weaponRestDip`).
- **Every melee weapon is a new model** (`WRWeaponMesh`, `M_HeldWeapon`; six classes in five metals and every named one): ground
  bevels, fullers, wrapped grips, real steel. The iron axe and the Sexton's pick had been invisible. A round shield of
  painted boards with an iron boss, seen in first person at your left.
- **First person no longer jitters**: the view was set before the frame's pose, so it trailed the head by a frame, the hands
  shook at speed and a shield or an arm flashed across the view after a blow (`AWRCharacter::EyeAfterPose`).
- **Arrows, bolts, darts, the crossbow, the blowgun, throwing spears and the harpoon are modelled** (`WRRangedMesh`, named
  `made:<what>` in items.json): each arrow with its own head, shaft and feathers; a crossbow with a steel prod, a nut, a
  stirrup and a string that is forward until it's drawn back. Two hands hold it in both views: carried low, raised to the
  eye, dipped to reload while the left hand draws the string and lays the bolt (`FillGunHands`). A thrown spear leaves the hand.
- **What you build is saved within ten seconds** (`AWRGameMode::WorldChanged`: built, torn down, put in or taken from a
  chest). The world was saved once a minute and you every ten seconds, so a crash took the wall and kept the wood spent.
- **The armour you had on is drawn when you load your own world again** (it was the starting wraps until you changed).
- Awnings, windbreaks and kites hang like cloth and let the light through, in every land's camps and markets.
- **New pines, of our own making**: full spruces (snow lying on their boughs in the Tundra), Scots pines with orange trunks, and pines swept over by
  the wind in the Storm peaks and on the sky islands, where young hornbeams and elder now grow among them. Every needle
  is modelled; the old low-poly pines, nearly black, are gone from all five lands.
- Shaded sides of things are lighter by day (`sky.daySkyLight`). The Desert and Ocean camps' fires are ash, charred logs and coals instead of a glowing white plate, the storm camp's crate no longer hangs in the air, and /tp to a camp lands beside its fire, not in it.
- **The Storm peaks' cliffs are rock**: smooth rims in place of comb teeth, faces with ribs, ledges and strata (the ground's
  own steep faces, WRLand.cpp `WRLandCliff`; `land.cliffs` 0 = as before), a rock texture at two sizes on every steep
  slope of the island. Its coast and cape are a coast (they were pleated like a skirt, with a wall like a sheet of card
  118 m high along them: Tools/terrain/storm_finish.mjs); what stands on a cliff keeps its ground (cliff_keep.mjs).
- The Storm's sheepfolds, terraces and the Bellwether's fold: laid stone by stone, solid, with a gate, trough and lean-to.
- Steam where the lava meets the sea is a plume (from the hills it was a white ball on the horizon).
- **New clothes and armour, cut to the body** (Raven: "the armor/ clothing still doesnt look right"): 20 sets for both
  bodies, each made by our own tailoring tool from a pattern (`Tools/art/tailor`): cloth with folds and hems, plates
  with thickness, straps, buckles and fur, moved by the same bones as the body under them, four levels of detail. The
  old ones were the body's own skin pushed out and painted, with metal textures nearly black. Townspeople have clothes
  of their own (tunics, work clothes, gowns).
- **Lean, Athletic and Strong are three builds**: all three had been the same body (`FWRHeroBuild`, tuning `anim.build`).
- **The Desert's and the water's plants are our own models too** (`Tools/art/conifers.py` thorn trees, `dryland.py` date palms, prickly pears and saltbush, `waterside.py` reeds and dune grass): discs, tubes and squashed balls before. The Desert's sand carries wind ripples, and pale stony ground no longer looks like asphalt.
- The floating islands' rock is the grey-brown stone it was meant to be, streaked by rain and lime with moss under the rims (a texture mix-up had it near black). Kites are sewn, bowed cloth with tails instead of dark squares.
- **Animals in sight of every start** (Raven: "i see no creatures around me i started as a necromancer"): two or three
  herds that don't hunt stand 50 to 90 m from every camp and village you can start at, in different directions
  (`WELCOME` in Tools/terrain/round_life.mjs; the Wasteland's own in `UWRVoidLife::PlaceDens`). The Swamp had
  half its herds missing (a den needed ground 2 m over the sea, and the Swamp's dry land is 0.7 to 2.2 m), and the
  Wasteland's dens bunched mid-map and came out only within 120 m: spread evenly now, 581 for 122, out within 200 m.
  `WRNear <m>` counts what is around you and names anything far from its home.
- **The Sunken Coven has its creatures**: its rooms hang 3 km over the Swamp and are built only while someone is in them,
  but its 19 creatures were made with the world, so they fell to the ground. They come and go with the rooms now.
- More animals around you in the Desert and the Ocean, over a wider circle (`desertLife`, `oceanLife`: 16 and 18 each player).
- **The desert's dust wall** is a wall of churning dust a kilometre long with its lightning inside it (`SM_Haboob_A..C`,
  `M_Haboob`): it was a row of soft balls. **The Undercloud** is a sculpted bank with a level floor, and inside it you
  see about 55 m (`sky.undercloud*`).
- **The shrine-stone you rested at is remembered** when the world is loaded again, and so is your bed: the host's own bed
  had been forgotten at every load (their save was read before the world's beds stood).
- A creature that falls out of the world is put back or let go instead of falling for ever.
- **You can't fall under the land**: a teleport or a respawn onto steep ground could set you inside it, and you fell for good.
  You are set on the ground, and anyone who does end up under it is lifted back.
- **Everything you gather has its own model** (`WRNodeLooks`): ores with veins through broken rock, copper, tin, iron, silver,
  gems, salt, clay, bones, herbs, coral; look at them with `wr.NodeRack`.
- **The shrines are carved stone**: a round dais with steps, a bowl of fire and standing stones with runes cut into them, each in
  its land's own rock. Fourteen that hung off slopes stand on ledges cut for them (Tools/terrain/level_places.mjs).
- **Every mushroom is grown anew** (`WRMushroom`, `M_MushroomSkin`): gills, veils, warts and rings, from ankle-high to the
  90 m Ancestor Cap, the mushroom houses too.
- **Alderhaven is a village**: its cottages and hall can be walked into, with real window openings, furniture, a fire that
  lights the room, plaster, thatch, a field-stone chimney, and lanes of stones let into the grass. The abandoned farmstead
  and the Graveyard's burned cottage are built the same way.
- **Dry-stone walls are laid of field stones** (`FKit::Rubble`) in every land's farms and folds; they were boxes.
- **Your own wooden walls, doors and floors are oak boards** (painted by `Tools/art/paint_boards.py`); they were a blotched
  orange and black. Boards everywhere else use the same.
- Barrels, crates, sacks, baskets, jars, carts and market stalls are modelled.
- The Leviathan, the whales, the skull shrine and the Desert's giant skeleton are real bones; half of each rib cage had been
  drawn inside out.
- The forest's giants keep their leaves far away instead of turning into flat green shapes, and wear furrowed bark; fallen
  giants lie on the ground, torn open at the end with their amber heartwood. Moss is moss, not green slabs.
- **Light**: rooms are no longer black by day, streets under eaves no longer burn white, and leaves and grass are less neon
  (`sky.sunlit*`, `sky.indoorLeak`, `groundCover.light`).
- **Fires glow softly**: the glow round every flame, spark and spell ended in a hard-edged ball. Chimney smoke leaves the
  chimney; it began in mid-air above it.
- **Every crypt in the Graveyard can be walked down**, and its catacombs walked on from there. Levelling the plots had lifted
  M1's mouth 18 m and run its stair through its room's roof (a room too deep for its stair now comes up to meet it); at the
  foot of M4's steep stair your head met the passage's roof; M3's passage and two galleries walled each other shut. The walk
  test only ever went down M1: it goes down all six now, and out by every gallery. The stairs' vaults, whose stones stood
  on edge with the sky between them, are closed, and candles burn all the way down.
- Tests wait for the world, not the clock (`waitready`, `waitat X Y`): with another suite running beside them, `house`,
  `base` and `coop` acted before their world was drawn or their teleport had landed. A dedicated server no longer preloads the
  survivors' clothes, which it never draws (it stood still 4 s in the middle of `aim`).
- The lands' caches are timber chests standing on the ground; every one had hung a foot or more over it.
- The Swamp's shoreline, the Storm's glass scar, the Wasteland's grass, the skull shrine's stair and the town's plaster (black
  joints between its panels) are put right; the white disc over the Ring is gone.
- 534 old outfit assets (600 MB) that nothing uses any more are deleted.

**Bugs and holes found by reading the code** (three reviews of the ~26,000 lines since 0.8.2, 12-28):

- *Someone else's game was not safe.* A changed client could take another player's name in play and with it their saves,
  chests and admin rights (`AWRGameMode::ChangeName`), join past the ban list by leaving the name out, join as a name in
  other letters ("RAVEN") without its key, join twice as one person and keep both copies of everything, or run the
  engine's console on the host. All closed. Names now match whatever the case, and one person is in a world once.
- *Things could be made from nothing*: leaving a clan kept a copy of everything in its shared rift chests. The clan keeps
  it now, and what a new member's rift chest held comes out in a bag.
- *A bad message could stop the host*: a building piece placed at "not a number", an endless command, a floor scan with
  no step. Commands from other machines have a length and a pace; five wrong door codes make you wait a minute; clan
  invites, notes and held places in the queue have limits.
- The bow: a stagger no longer ends a friend's draw for good, a bow drawn as you mount or man a siege engine is let
  down, the first arrow after a crossbow isn't lost, and you see other people's bowstrings loose.
- Bread held as you took a siege post was eaten to the end; a potion knocked from your lips starts again; getting off a
  creature you had made ghostly left it a ghost; a friend who joined while the host was writing a note stood frozen.
- The Wasteland's rifts and salt doubled with every world opened in one sitting; the Old Island's bosses walked the round
  island's paths; some rocks and house walls in the Fungal caverns stood elsewhere for a friend than for the host; cave
  ferns piled up each time you came back; the Ocean caves had pillars only a dedicated server knew of.
- Tests: `alltests.ps1` runs the round island's five as well (round, life, sd, gw, oc) and `host` (a listen host's bed and
  shrine-stone, remembered over a reload). `alltests.ps1 -Jobs 3` runs suites side by side; test servers say `-wrtests` (a dedicated server run from the
  editor's binary no longer takes testing commands from anyone who joins).
- `Tools\look\look.ps1`: the uncooked game off screen from a list of commands, pictures back in about two minutes;
  `Tools\build.ps1`: a build that waits for a running test. The wildreach-look skill tells Claude how to use both.

### The packaged game checked (12-09, Raven: "What's next")

Nothing had been packaged since 0.8.2: a Development package of everything since (C:\Dev\WildreachBuild11..14) and the
boot check on a copy of it found these.

- **Lakes, rivers, falls and pond scum have their water in a packaged game**: the code loads them by name
  (`/Game/WaterMaterials/Materials/M_Lake`, `M_River`, `MIC_Waterfall_Arc`, `MIC_PondScum`, the round island's lake
  `M_Water_Opaque`) and no map holds them, so the cook left them out: 0.8.2 went to players with only `M_Ocean` from
  that pack. The swamp's sedge (`MI_SwampSedge`, named in Data/forest_art.json) likewise. Both folders are in
  `DirectoriesToAlwaysCook` now (the package grew ~0.1 GB).
- **Every package checks itself for that**: the new `Tools/cookcheck.mjs <package folder>` reads every literal asset path
  (`/Game/`, `/Engine/`, a plugin's mount) in Source/Wildreach and Data/*.json and looks each up in the package's
  IoStore containers (`UnrealPak -List`); `package.ps1` runs it after the cook and fails with the list when any is
  missing (2346 named, all in now).
- **Seracs and ice blocks in their ice**: `M_IceBlock` had no Nanite usage, so on the Nanite serac and ice-block meshes a
  cooked game drew the default material (the editor's logs said so in 73 runs). It has the flag now
  (`Tools/terrain/fix_rock_nanite.py` takes `WR_NANITE_MATS`; `build_terrain_materials.py` sets it when it rebuilds).
- **The boot check plays the round island**: `WRWorlds::Create` with no map made the world on the Old Island, and the
  Freedom35 boot check (`-F35Boot`) is the one caller that gives none, so it never tested the map players start on. It
  takes `world.newWorldMap` now, as the New world form does.
- **Packaged survivors' faces move**: the hero face rig (`/MetaHumanCharacter/Face/ABP_Face`, Data/player_art.json
  `faceAnim`) was never in a package since 0.8.0 (its `PAL_HeroRuntime` label didn't get it cooked), so a packaged
  head only followed the body (no blinks, no jaw). Its folder is cooked now, without the 110 MB ARKit capture
  mapping (16 packages, no visible size change).
- The Old Island no longer logs "Data file missing: island_world.json" on every start (only the round island has a
  per-map world file).

### Going over it all again (12-08, Raven: "go until its all perfect")

- **The Graveyard road goes round the Flue**: it ran 113 m from the Flue's axis, over its open hole, and the walk test's
  walker dropped 177 m to the Fall Field. It swings north round it now, 35 m clear of the hole at the nearest
  (Tools/terrain/round_island.mjs; the ground, map and every land's content re-run in the doc's order).
- **The sea has a floor past the map's edge**: the edge's fall went unbuilt where it was under the shallow floor's
  cut-off, and past the grid there was no floor at all, so the see-through sea showed a straight-sided slab from high up.
  The whole edge band is built now, and a ring of floor runs on from it 25 km out under the rest of the sea, from the
  edge's own depth down to 420 m (`sea.farFloorDepth`, `sea.farFloorEase`, `sea.farFloorReach`; its first build faced
  down and was never drawn). The band's fall is gentle now (`edgeFall` 30 m over 600 m): 130 m over 240 m was a slope
  shaded darker than the flat floor either side, a straight dark stripe along the edge in its own right.
- **Hornwarden's mane keeps its size**: his rage raised it toward a bare scale of 1, but the bone it hangs off isn't
  at scale 1, and it grew kilometres wide (a green wall across half his portrait). It rises from its own built size
  now, as Sylvaroth's seed pods swell from theirs.
- **The map's small names and the crafting stations read as words**: Alegreya Sans ExtraBold's space is 0.145 em, a pixel
  and a half at 1280x720, and "Volcanic camp 1", "Obsidian Warden" and "Alchemy table" read as one word each. Those names
  keep a wider space. The crafting page's category names are a size smaller in a little more room ("Materials" ran into
  its 131), and a longer one would end in "..." short of its count.
- **Creatures' feet that don't agree on a way say so quietly**: a run whose planted feet each slide a few centimetres
  their own way (Glass Empress's walk and run, Glasstail's and Nullwing's runs) added up to nothing and read as 70-107
  degrees off, a warning every run. When the slides cancel to under half their sum the way can't be told, the clip
  plays as filed, and the log says so once (with each foot's slide, as the warning now does too).
- **Five generated creatures walk the right way round**: the measure that turns a gait whose feet cycle backward read
  some generated gaits wrong (its planted frames catch the wrong part of their stride). Played as filed and reversed,
  their feet slid as fast as the body moved or nearly twice it; creatures.json `gaitWay` now says which way for the
  Webspinner (backward: its feet slid at 2.7 times its speed, now 1.4), Mycomite, Stormkite, Sandhen and Gallowshrike
  (as filed, about 1.2 down to 0.8-0.9). They and about twenty more generated spiders, bugs and birds still skate: their
  strides are short for how fast they move, and their clips play at the fastest rate there is (`anim.maxRate`).
- **Portraits for every creature and boss**: the ones without a painted portrait have one from the game's own body
  now (Data/UI/Portraits). creatureportraits.ps1 refuses a run whose command line would pass Windows' 32,767
  characters (117 creatures at once never started); the tall bosses get wider frames (their heads were cut off). The
  mask takes a part with any solid material slot (Raiju's and Sailbell's first slot is their see-through glow, and
  their masks were empty), a Gravehound stays up out of the soil for its picture, and a creature with parts sunk into
  the ground (Sylvaroth's roots, Rodcrest's tail, the Lanterntoad's sac) gets a second shot from the same camera with
  it not drawn but its shadow kept (WRArtGhost): where the two match, it's the floor in front of a sunk part, and
  those pixels go (they came out as checker floor in the parts' shapes). Both shots are of one moment: the camera's
  view frozen (WRArtCamFix 2) and the creature held still (WRArtHold: its pose, look parts and lights). The Raiju stays
  without a storm for its picture (`creatureAI.raiju.leavesWithoutStorm 0`). The hidden survivor parks beside each
  creature, on the stage (27 m behind it was off the 400 m floor, and it fell into the void every time). A Sailbell out
  of the Sky isn't taken in for its picture (`skyLife.sailbell.takeIn 0`: it was gone before the camera found it, and
  the picture was the hidden survivor's view of its shadow); the art camera says when it finds none of a creature.
- **No bar across the sea from the Eyrie**: the sea's tiles and the effects' sprites are all see-through, sorted object
  by object, so a nearer sea tile drew over Galvara's cloud and a further one under it, and the cloud came out cut in
  the tiles' straight edges: a long pale bar on the sea. The sea draws first now, and sprites under its surface go in
  batches of their own: the side of the water you're on draws after the sea, the other side before it (a blood cloud
  under the water stays under its tint; from under the water, smoke above it shows through the surface). Galvara's cloud
  is a flat bank kept 15 m over the ground under her (`bosses.galvara.cloudClear`; a 43 m ball of it sat half in her
  crag).
- **Big effect sprites fade into what they meet**: over a quarter of their size (`fx.softPerSize`), not 25 cm, so a
  20-130 m smoke or dust card doesn't end in a hard line on the ground; and every sprite keeps 4% in from its atlas cell's
  edges (far off, the atlas's small mips blend each cell with the next).
- **Hearthmoot runs about 4 ms a frame faster**: 16.1 ms settled at the plaza, 12.3 now (the game thread; the GPU was
  10). The Sky's five lines of falling stones moved every stone, its block and its look, every frame for a hand's-width
  bob, 40 km off; a stone at rest keeps still now unless someone is within 200 m (`hazards.sky.stone.bobRange`), and
  set off it always drops and rises. The Sky's vanes, kites, banners and the Fallen Span stepped every frame from any
  range; past 300 m from everyone they step twice a second (`skyWorld.nearTickRange`, `skyWorld.farTickSeconds`).
  Each was about 1.5 ms (found by stopping each kind's ticks in turn, wr.TickClass).
- **A grab holds you at your own height, and lets you go on the floor**: a held body's collision is off, and an actor's
  collision size reads 0 while it's off, so every grab that placed you by your own size placed you as if you were no
  height at all. The Rootcoil's coils held you with your middle 20 cm over its feet, your legs 65 cm into the floor; in
  the Sinkroot the floor (one-sided, as all the caves' rock is) let the walker through when it let go, and it was
  stuck in the rock beside the squeeze for good (the wild suite's one failure). The Mossmaul's hug, the swamp's jaws
  and their spitting out, Kharvox's carry, the storm kites' snatch, a Hiveback's cling and getting off a mount (your
  middle 5 cm over the ground) all read the body's own capsule now. And whatever lets go of you (the hugs and coils,
  the swamp's mouths and holds, Vharra, Lyrathis, Kharvox, the kites, the Graveyard's and the Forest's bosses) sets you
  down out from the last place you stood free: as far toward where it let go as a body gets before rock, and standing
  on the floor under you (`grab.setDownReach`; let go in the rock where the walker was stuck, it comes out 2.2 m back
  on the hall's floor and walks on). The coils draw you in only as far as there's room (`forest.holdRoom`).
- **The world's masters don't walk at a wall all night**: one that 4 s bring no nearer its spot (a slope it can't climb,
  a wall, a player in the way) rests where it stands a minute and tries again (`world.masterStuckSeconds`,
  `world.masterRetrySeconds`). Saga Venn walked at the Great Hexafoil's wall from the moment she was placed, "stuck and
  failed to move" in the server log every second (300 lines in five minutes): her place in the world file was across
  the hall from her bench, on a resonant crystal's spot (on the Old Island too), and she leaned on the crystal by the
  wall. By day she now stands at her bench's long side facing the plate she carves, worked out from the same hall the
  bench is drawn in so the two can't part (`crystalWorld.venn.benchStand`), set down as a master is at spawn (held
  until the cave floor there is built). A master whose spot isn't floor to stand on works from the nearest that is
  within 3 m (`world.masterFloorSlope`), and Venn's place at the hexafoil's edge at night comes in toward its middle to
  floor she can stand on (`crystalWorld.venn.floorSlope`), the clear line to it drawn from outside the shrine's own
  stones (drawn from its middle it began inside them, every place was "walled", and she sat at her bench all night;
  `crystalWorld.venn.shrineClear`). The masters carry no sword or shield (the hero body's own: no master is drawn with
  one, and Venn carved with a shield on her arm).
- **The Sun mirror can be built**: Hae-won's "The stones say" taught a recipe that pointed at nothing, and the Sunwatch's
  tablet (Recipe: Sun mirror, in the Archive and the mirror line's cache) taught nothing, the piece never having been
  made. It's a piece now (utility, Hearth tier 3, bronze 8, tidecoral 2, a polished bronze sheet; the tablet teaches it
  and the quest pays the tablet): a dressed-stone drum with the Pound's own mirror on top. Take it (E) and it throws the
  sun where you look, or 30 s for each sunstone you load, a base's signal seen a kilometre off (`ocean.mirrorSeenFrom`).
  Every mirror now stands on a yoke-and-trunnion: a turntable, a crossbar, two arms the dish pitches between, turning
  with its aim (the Pound's three hung their dishes in the air 1.7 m over their drums, a fixed bar under them). Its sun
  is the weather where it stands: Overcast halves it, fog, rain and squalls, and any land's weather that cuts the view
  or waters the crops (a sandstorm, a blizzard, ashfall) stop it, and there's none underground. Every mirror's beam is a
  see-through gold shaft now (it drew as a solid cream pole, white in the noon sun) and follows the turn of your view,
  not the camera's place. A base's says "A Sun mirror", the Pound's "A Sunwatch mirror".
- **The bone altar is built, and the Necromancer's dead can be bound for good** (survival-crafting 2.22; Morwen's "Count
  the bones" taught a piece that didn't exist): a utility piece (Hearth tier 3, stone 30, bone 30, soulstone 4), a grey
  slab on two stones, long bones laid on it, two skulls and a soulstone burning with the grave-light. Bring one of your
  raised dead to it (Raise dead's minion follows you), or kill something by it and take its body while it's fresh, and E
  begins the rite: 60 s held still, the HUD's hold bar filling, grave-light threads at it as it knits; moving or being
  hurt breaks it with nothing spent, E again stops it. At its end it costs Souls 10 / 20 / 30 by the creature's taming
  difficulty (the design's 25 and 60 were over the Souls bar's top, 20 and 5 a Soul capacity rank: a hard one wants two
  ranks or an amethyst), 3 soulstone and 2 asphodel, and the creature stands bound to you: a tame in full (it counts
  against your limit, is saved, has its card and orders), keeping the raised dead's look (bone grey, grave-light threads,
  pale-green eyes, and no living colours). It bites with the dead's element, eats nothing but soulstone dust (its hunger
  bar is its grave-light, a real day from full to out: one dust from its packs or the card fills it), can't mate, and when
  it falls it goes to bones for good (no collar, no Dadeni draught). A body bound is the same animal: it keeps its genes
  (level, stats, sex; it rose a fresh roll, a Lv 10 Marrowgoat back at Lv 6 to 8), and one that lay against the altar
  and rose on its slab steps down beside it; a minion held for its rite stays put and chases nothing, and a body's own
  time is only ever lengthened by it. The bound breed in no pen either, and one let go (Release) falls back to bones
  rather than staying undead for the next to tame. The altar's skulls have faces (sockets, a nose, a jaw), its bones knuckles,
  its stones plinths and its slab a lip. `necromancy.altar.*`, `tame.undead.*`.
- **The tame card's care, feed and packs, the incubator and a laid egg find your bag**: each asked for it by the player's
  state where the lookup only took a body, so there was never a bag: care food and feed said you had none, packs
  wouldn't fill, an egg wouldn't go in the incubator and a laid egg said "Inventory full". The lookup takes either now.
- **A raised creature's eyes stay on its head**: on every body made for its kind the two grave-light eyes swelled into
  glowing blocks a metre across, metres off its head (their pulse set their scale against the head bone, which carries
  a scale on those bodies). Seen on the altar's bound Marrowgoat; every raised minion of those kinds had them.
- **A craft clicked as a swing ends waits for it**: crafting by hand a quarter second after a blow ("can't craft now")
  now starts the moment the swing is done (up to `craft.hand.swingWait`, 1.5 s); staggered, frozen or dodging still
  can't. (The survival test made no crude hatchet: its craft came 0.25 s after the last blow on a rock.)
- **The masters' marked quests mark the round island's map**: Ilmari's "Cold light" (the Lure Gallery) and Yara's "Read
  the wind" (the Cloud Gardens) and "The first kite" (the Lid Gate) showed nothing on the round island's map once done:
  their marks were the Old Island's. They're carried over as their halls and islands were (Tools/terrain
  fungal_content.mjs, sky_content.mjs). (Hae-won's, Amastan's and the Saltgate invasions were moved before: the round
  island has its own eighteen pairs.)
- **New worlds start on the round island**: the New world form starts on it (`world.newWorldMap`); the Old Island is
  one click away on the same row.
- **A spit still in the air when its creature goes no longer crashes the server**: a thrown blow kept who threw it
  where the garbage collector couldn't see, so a creature removed mid-flight (a test clearing them; a despawn) left a
  pointer to freed memory, and a fire spit landing near a spore cloud called through it. The projectile's blow is
  watched now and its thrower clears when they go, and so are the Forest bosses' lobs, the thorn shots and the Swamp
  bosses' shots; a blow held back for a laggy player's defence keeps its thrower as a weak pointer.
- **The roaming wildlife spends at most 5 ms a step finding ways** (`wildlife.searchBudgetMs`): packs that would look
  for a way after that choose next step instead (from a different pack each step, so it's never the same ones), and
  a hunt under way keeps its old way meanwhile. Many choosing at once (a fast clock, the step after a world loads)
  cost one step 32-58 ms; the step log counts the ways found and the choices held over. Each way is far quicker to
  find too: a search no longer clears the whole 365 x 365 walk map first (a cell counts only if this search reached
  it), skips the dearer copies of a cell it has already reached, and a hunter looks over the packs from one list made
  at the step's start (each pack's kind looked up once a step, not once per hunter; the nearest first). The roam
  test's fast clock: 10.6 ms a step on average and 32 at most before, 1.1 and 2.1 now, nothing held over.
- **Tames come back whole after a restart**: the world save wrote each tame's kind, owner and place, and nothing else.
  Its genes, level, bond, role tree, saddle, barding, packs, growth, care, breeding, name and the undead mark were lost
  every time (since 11-14): the loop copying them read an object already freed (a temporary from `SaveTame`, gone before
  the loop ran in C++20), and every tame came back with fresh wild genes. The stable's and the fallen ledger's copies
  (`WholeTame`) had the same fault. The tame test now checks that each saved tame has its genes, bond and care.
- **Saved tames on the round island wait for its ground**: put out at world start, before the land's ground was built,
  a bound Marrowgoat fell through by its altar into a cave 46 m down and wandered off under the Graveyard. They wait now
  until every land's ground is in (a minute at most), the ground under each made solid first; a world save in the
  meantime keeps them as they were read.
- **The Old Island has its Crevasse Maze again**: round 14 cut the round island's crevasses into its glacier, and the
  Old Island, whose land has none to cut, was left with only a warning where the maze stood. It has round 13's rows of
  fluted ice there again, with their ice and snow bridges, poles, drifts and seracs. The island's trees stood in its
  crevasses (the Old Island's dressing was laid out before its places): the field and its tails are cleared of them now
  (`places.mazeTreeClearing` 38 m; a place can ask for its own clearing once the dressing is built).
- **Tames find their way round walls** (Raven: "Yes, path round walls"): following you, walking back to where they were
  told to stay, or called, a tame went straight at the spot and stood pushing into the first wall, fence or rock between
  (left in a walled yard, it never came out to you at camp). Now it looks ahead as it walks: when something steep is in
  the stretch it will walk, or it makes no headway for a moment, it searches a small grid over the ground around it
  (WRTameWay: cells tested as the search reaches them, the ground under each, room for its body, a sweep in from the
  cell before so a boulder's inside doesn't read as open; a climb or a drop it can walk) and walks the way found corner
  to corner. A goal past the grid gets the edge cell nearest it and it looks again from there; a spot where it got stuck
  is kept out of its searches for a while; a tame shut in goes straight as before for a few seconds at a time. A slice of
  each search per tick (2 ms a tame, 4 ms a frame for all of them). Its owner and what they hold aren't in its way, nor a
  low stone it steps over. Flying and swimming tames go straight. On the arena, out of a U of palisades facing away
  from its owner: 0.9 thousand cells, 4 ms; round Hearthmoot's great hall to its door: 1.3 thousand cells, 20 ms over a
  third of a second; a walk through the old growth: no searches, it kept 3.2 to 3.4 m behind at every stop
  (`tame.way.*`, `enabled 0` for the old straight walk).
- Tests: the walk test clears every creature on the way, bosses too (`WRCmd clearcreatures all`: one the Old Island's
  map places itself stood in WalkB's way), and its walker steps round something small (a boss's 70 cm shrine-stone on
  the way stopped it for good); four tries, a wall or a cliff still stops it. No shrine guards come in the walk test
  (`shrines.guards 0`: the Bluefire shrine's three stood in WalkB's way). The crafting-time test waits for the
  loading cover (it timed a craft across the island's load, 8.7 s). New: Tools/followtest.ps1 (in alltests as follow): a tame
  tamed inside a U of palisades, its owner behind the back wall, must come out and round to them, then follow 85 m on
  past the walls the other way (with `-Off` the first check fails, as it would have before). Tools/footslide.ps1 walks and runs every
  creature on the stage, the art camera beside it (a body off screen doesn't update its pose), and lists how fast each
  one's planted feet slide over the ground and at what play rate (wr.AnimFootSlide), the worst first; -Tune passes
  tuning (`anim.autoReverse 0` plays every gait as filed, `anim.forceReverse 1` every one backward). The gait measure
  logs each clip's stride pace and its swing's way beside its planted way. wr.CreatureFeetLog names what a foot found
  well off the floor, and the portraits' mask log each part it takes in (scale, bone). Effects: wr.FxOnly draws only
  those whose name has a word in, wr.FxList logs each one near the view (sprites, nearest, size), wr.FxAt plays one at a
  point; each sprite knows its effect. The round island test takes the city's frame times 30 s after arriving and again
  after its rooms, about 2.5 min in (in an editor run the first minute is still building the far lands' scenery and
  compiling the people's bodies: 55 ms with a second player joining; settled, about 13). `WRCmd learnbp <blueprint>` and
  `WRCmd souls <n>` for tests ("learn" stays the Paths menu's), and god mode's blueprints teach the pieces' too.
  WRClick looks again for up to 2 s when a click wouldn't land on its label's button yet (a slow client hasn't drawn the
  panel since it changed: the friend's Craft button, 5 frames a second just after joining), and a row out of sight in a
  list is scrolled to first, as a player does (the New world form's Day length, under the fold since the menus were made
  to fit 1280x720). `wr.Cam rel dx dy dz yaw pitch` looks from off the survivor; `WRGoTo <piece id>` stands by a built
  piece; `WRCmd spawn <id> <n> [cm ahead]`; `wr.Mirrors` logs each Sun mirror as this machine has it. `WRKey E hold`
  lets go that long after the game has read the key down (timed from the press, a hitch over the hold, the
  Graveyard's scenery building, read as a tap: the door test's keypad never came). wr.TickClass Name 0|1 stops and starts the
  ticks of every actor whose class name holds Name (and its components'), to see what they cost. `WRCmd setdown x y z`
  lets the survivor go there as a grab does (the nearest creature the holder) and logs what the queries there see;
  `WRCmd floorscan x y z [m] [step]` drops a ray and a body-sized sweep over a grid and logs each point where a body would
  pass a floor the ray finds.

### Menus that overlapped, and the test triage (12-07/08, Raven: "fix whatever the round island suites turn up ... i saw some overlapping buttons on a few menus like a back button was ontop of another")

- **A new world's Back no longer sits on the Map choice**: the left column (name, the four kinds of world, the map)
  ran on past the window's foot at 1280x720 and the footer's Back drew over the Map button. The map is a two-way choice
  ("The round island" / "The Old Island") at the head of the right column now, over the rules; the left column scrolls
  if a big interface size ever makes it too tall. The map lines say what each is today (the round island's read "So far:
  Hearthmoot ... the first shape of the nine lands").
- **No button's label draws over its neighbour**: a label wider than its button ran out past both its sides (the
  portal card's Enter button took the refusal as its label: "All folds are full (8 of 8): one frees when a run ends"
  lay over Back). Labels end in an ellipsis inside their own face; the portal card says why you can't go in on a line of
  its own over the buttons.
- **The journal's tabs no longer run under your name**: with Quests, Artifacts and Deeds the tabs were nine, and at
  1280x720 Clan's key sat under "Snapper · Level 3 · Fire". The tabs keep their width; the name line takes what's left
  and ends in an ellipsis when that's too little.
- **The Paths tab's subclass line fits**: with no subclass yet it listed all eleven other paths as long "Arcane ·
  subclass, locked: offer at a boss altar" chips that ran on under the node panel. One chip now ("No subclass yet:
  offer at a boss altar") with each path's glyph in it, its name on hover.
- **The map's place card and the claim window scroll**: a boss's card (portrait, drops, their note) ran taller than the
  map's side panel and its Show on map / Whole island buttons drew over the mouse hints; the claim window's upkeep
  warning hung below its edge. Both scroll now, the buttons kept at the foot.
- **Map names keep clear of each other**: the journal's map put every camp's, shrine's and boss's name under its marker
  whatever was there (zoomed out on the Old Island, Vulkarn's and Skaldrith's ran into one and three camps' names lay on
  Emberwick's). Names take the first clear spot round their marker, the ones that matter most first (what you point at,
  great bosses, bosses, people and tames, shrines, camps); a lesser one that finds none waits for the pointer. The scale
  bar steps on to 2, 5 and 10 km (it stopped at 1 km, 40 px long on the whole island, "500 m" and "1 km" run together)
  and drops its half mark when there's no room.
- **A boss's name shows once in its fight**: its floating nameplate sat on top of the boss bar. It hides while the bar
  is up.
- **The inventory's light slot fits its column**: "A torch or lantern goes here" was cut to "A torch or l"; it wraps.
- **The quests page says where every master is**: ten of the twelve keep no village, and their line read "Find Vesna
  Groza at the Great Shrine in ." (and "lightning path ·  · 0/11"). It names their land now ("Find Vesna Groza in the
  Storm peaks"), "go back to" them by name, and each name is in its path's colour (all but Frost's were Fire's).
- **Two log errors gone**: the crafting page read items.json's comment rows as items (8 "Field id was not found" each
  time the journal first opened), and the quests page read the factions' own settings as factions ("Json Value of type
  'Number' used as a 'Object'").
- **Sun & sand has its glyph** on the main menu's path grid (Data/paths/sun.json named `sun_disc`, never drawn): a sun
  over a dune's crest (Tools/ui_glyphs.mjs).
- **The menu pictures cover every screen**: uishots.ps1 shoots the world list and its Hosting, Backups, Delete and New
  world pages, the main menu's Video and Look pages, and the journal's Clan, Quests, Artifacts and Deeds tabs and the
  testers' panel; -ResX/-ResY shoot a small window (1280x720 shows what crowds). (WRMenu quests/artifacts/deeds.)
- **Switching worlds no longer crashes**: the Ocean's scenery kept its materials in static pointers the garbage collector
  didn't know about; after a world change they pointed at freed memory (the worlds test died on its second world). They
  are rooted now (OcKeptMat).
- **The Old Island's cliff panels are soft again**: the round island's cliff crags became solid (11-22), and the same
  kinds on the Old Island, laid over its steep ground as looks only, some across walked passes, became walls too (a
  24 m crag stood between the middle spawn and the pass). They collide on the round island only, as its scripts keep
  them off its roads.
- **Creature numbers count on the round island**: its 207 dens (most of its animals) never read the world's Creature
  numbers; each den's pack scales with it now (x2 a pair is four, x0.5 one, a lone animal's den empty half the time).
- **Desert palms have real fronds**: each frond a comb of 16 slender leaflets a side folded up in a V and drooping at
  the tips (they were five broad planks a side, a broken umbrella's ribs).
- **Portraits from the game's own bodies**: creatureportraits.ps1 -Icons cuts each creature out by a custom-depth mask
  (WRArtMask), frames it by its own outline and lays it on the painted portraits' grey backdrop with a soft shadow
  (-Install fills only the missing ones; -Missing shoots only those).
- **The scenery takes 0.75 GB less memory**: the round island's generated meshes kept 3.5 GB on the CPU (a procedural
  mesh keeps every vertex for good, in doubles), 1.5 GB of it the lands' finished scenery (desert, graveyard, fungal, sky,
  forest, ocean and crystal pieces, which never change once built). Those are built as static meshes at runtime now
  (FWRToolMesh::ToStaticMesh): 0.75 GB for the same 8 million vertices, the pictures the same from every spot checked
  (old growth, palms, acacias). `perf.freezeLooks 0` builds them the old way to compare; wr.MeshMem counts them too.
- **The sea floor falls away at the map's edge**: the ground's grid stops 6.6 km out, over a sea floor only 30 m down,
  and from high up (the Storm peaks' Eyrie, a Sky island) its edge showed out at sea as a pale flat slab with a straight
  side. Its last 240 m now fall away to 160 m deep (`edgeFall` in the land file), so the edge sinks into the dark water.
- **The Reef Tyrant starts in the water**: its route's first point lay under the sea floor there, and it began each world
  inside the rock (a warning every run). It starts 6 m under the surface, at least 2 m over the floor.
- **The settings' rule captions fit**: a long one ran on under its slider ("...waits this long unattac"); they end in
  "..." when there's no room, the whole line on hover, and that one is shorter ("A raided base can't be attacked again for
  this long").
- **The quests page's lands read right**: "Find Ilmari in the Crystal" names the Crystal caves (the world's own land
  names), and a master whose path colour is too dark to read on the page (Ruslana's Blood red) is lifted toward white.
- **Creatures' feet read the right way**: the check that finds which way a walk clip's planted feet slide counted every
  sampled step the same, so a slow waddle's jitter swung it (Nullwing's walk read as 105 degrees off and warned every
  run); each step counts by how far the foot moved. Nullwing's walk now plays the right way round.
- **Portraits**: creatureportraits.ps1 -Icons takes a throwaway shot first (the first masked shot of a run came out
  with no mask, its alpha a copy of the red: Nullwing's icon was the whole frame twice), keeps only the creature's own
  patch of the mask (a Glimmerfinch is a flock, and its icon took in the whole flock round a tiny lead bird), and refuses
  a mask that's soft all over. The mask leaves out see-through parts (a glow card put its whole square in).
- **The crash card waits for a person**: after a test run that crashed, the next bot run's main menu opened on "Wildreach
  closed unexpectedly" and every menu picture showed it. Bot runs don't ask; the next run you start does.
- Cleanup: 14 functions nothing called (the layers' and older lands'), Data/preload_code.json regenerated (113 assets),
  HANDOFF's round island section brought to today, two deprecated engine calls (GetMovementBase), wr.Pick takes a reach.
- Tests: the sky test's noon check reads the ground's own exposure floor (the Volcanic's is 3.5); the walk test names
  what blocked a walker and keeps the map's packs out (`creature.mapSpawners 0`: a basaltback stood in WalkB's way); the
  boss test's Vulkarn and Skaldrith steps match their phases; the round island and alltests runners no longer hold the
  shared lock around suites that take it themselves (it deadlocked demolish for 90 minutes). The round island's walk
  suites keep their walker unhurt (`WRCmd unhurt`, a dev command for editor and bot runs: no harm, nothing hunts it):
  with the creatures living there now a Rootcoil, Ssarrok and Nhal killed it mid-run and its walks went on from the
  Volcanic camp it woke at. The Hollow Root's walk drops in from just over its door: a Sky island floats 750 m above
  it, and the teleport stood the walker on that. The walk test starts on a fresh world (the one it reused had kept 44
  portals and 8 bosses that had walked off from their arenas). uishots.ps1 waits for the loading cover to lift
  (`waitready`) before its first picture; creatureportraits.ps1 -Keep keeps the raw shots; spotshots.ps1 -Tune passes
  tuning to both server and client.

### Every item has an icon (12-07, the same loop)

- **597 item icons drawn**: 605 of the 1161 items had no picture and showed the unknown "?" in every bag, chest, trade
  and recipe (every dagger, spear, greatsword, hammer and scythe tier, the Desert's and the layers' materials, eggs, lore,
  blueprints, potions, rings, cores, lanterns...). The hand-drawn sets made 38 of them (run again, they had fallen
  behind the items); Tools/art/make_missing_icons.py draws the rest in the same flat style, its shape from what the item
  is (category, weapon class, armour slot, ranged and ammo kind, words in its id) and its colour from the colour words
  in its name and note, else its material, else its land. Only fills what has no icon; the hand-drawn sets win.
  (+~4.8 MB LFS.)

### Steam and cloud at night (12-07, the same loop)

- **Lit effects follow the daylight**: a lit sprite's self-glow (smoke, steam, mist, cloud: their colour lifted so they
  read in shade) dims at night outdoors to `fx.litNightGlow` (0.25) of itself; underground the hour changes nothing;
  additive sprites (fire, sparks, spore motes) glow as ever. Constant, every steam vent, campfire's smoke, fall's mist and
  the Undercloud's bank glowed white in the dark like ghosts (the Bellows Stacks' steam by night).

### The missing effects, and the layers' dark halls (12-07, Raven: "keep going for the next few hours")

- **Twenty effects that drew nothing now draw**: the code named them but Data/fx.json had no recipe, so each was
  silent (logged once). The Undercloud's bank is a cloud bank at last (a white wall round its rim and a sea of flat
  cloud over its top, placed once and kept, so it never fades in as you come); a lenticular cap stands over the Ring;
  the sky falls break into strands and mist at their ends and throw spray where a tier lands; spores drift at the
  Titans' roots and over the Spore Scar; the Kitefield's wind runs across it; gossamer glints in its frames; the wind
  harps shimmer; sky caves drip; the glide streams wind off your shoulders; the fungal camps' fires smoke. All eight
  Spore Path visuals (the cast in the hand, Blight's burst, the rot thread between bodies, a planted spore, its burst,
  Spore Armour's fuzz, the Living Colony's halo, Infect Strike's furred weapon). Scratchpad check: no effect named in
  code is missing now.
- **Nine sound events that had no entry** play stand-ins (`_standin`): a full charge's ping, a rune fizzling in a
  claim, a body freezing, Mycelorn's vein bulging, the Gale flask, Live Water's arc, the sea's water shock; and two
  masters' work sounds named in world.json (Morwen trimming a wick, Yara knotting kite lines).
- **Every crystal hall has a light under the middle of its roof** (its floor and far walls; unitless, so it is the
  square of the hall's size stronger, tuning `crystalWorld.light.middleShare`): the cluster lights stand 2.2 m off the
  wall and lit only the wall round them, and a hall with no clusters had no light at all. The Tyrant's Wallow (B4)
  stood black but for its points; the geode floors were near-black navy (lifted too).
- **The Silent Vault's forty carvers** sit as people: a robe spreading over the seat and narrowing to the shoulders,
  bowed a little, a pointed hood with the dry face under it, arms bent to hands on the knees (8-sided tubes and a ball
  read as blocks with cones).
- **The Drowned Garden leans whole**: its top tilts 30 degrees (58 m up and down at its ends) but only the rim's first
  row followed it; the rest of the wall stayed level, so on the low side a 55 m fin of wall stood up out of the slope,
  black inside: an open black cup seen from the Undercloud's barrows. The rim and the root's top now lean with the top,
  the lean fading out down to the keel.
- **The sky band keeps its own air**: up among the islands no land's haze, mist or canopy reaches (the Graveyard's
  bruise-violet painted the whole sea lilac from the Ring 900 m up; the Forest's canopy dimmed the islands' sky light
  over it; the Swamp's and the desert belt's likewise).
- **From the game's own log**: the Storm peaks' rope bridges' planks and the rod field's shafts, collars and tips made
  dynamic instances of the shared scanned-boards instance, which can't be a parent ("not a valid parent", 75 times a
  run), and set a "Color" the tinted material doesn't read: they drew with no colour (white once the parent was fixed).
  They wear the tinted material itself now with their colour per instance, as the look kit's blocks do. The
  forest thickets' fourth shrub (the pack names E's whole shrub "_full_type1_A") never loaded. The sword's and shield's
  metal lacked the Nanite usage flag, so the game drew them with the default material; set on their base material.
- **Ssarrok starts on the erg**: he began at his lair's point, the cave floor's height as the Old Island had it; on the
  round island his Hollow is sunk 17.6 m and that point lay inside the dune (placed at 51 m, the erg at 61 m), so he
  dropped under the ground and the rescue lifted him out five times a run. He roams the Erg loop on the surface, so he
  starts on it. And the Desert's caves (with the Hourhold) and the Ocean's sea caves and Drowned Hall count as
  underground at last (their headers said "the rescue leaves you alone"; the check never asked them).
- **Ilmari Kask stays on the Garden Doline's floor**: a master is held at their work spot until there's ground under it
  (a layer's floor is built after them). He fell through it and on for ever, 10 km under the map in three runs of five:
  the Spore Path had no master.
- **No hitch as gathering nodes stream in**: a client built each node's look twice (its first item's OnRep, then
  BeginPlay), the second under the first's component names, and the engine stalled on the render thread to replace each
  ("Gamethread hitch waiting for resource cleanup", up to 10 ms a node, 120 a run). Built once per item now.
- **The umbrella thorns' crowns** are one flat, ragged layer (a clump on each limb tip, two smaller pushed out from it),
  and no blob wears brick courses any more: the desert's blobs (crowns, dates), the land caves' salt crusts and the
  Ocean's rounded heaps used the dressed-stone surface, whose default is ashlar; natural rock's relief now.
- **The Strikerock's glass is dark and smoky** (at 0.08 roughness each pane mirrored the sky and read as white paper),
  and **the Impaled Ship's reef** is the reef's dark rock (its pale coral-stone boulders read as ice floes).
- **The Blue Fire's sulphur crust** is broken matt plates heaped round each vent, the ground between them (twelve
  glossy 9 m discs of flat yellow lay on the slope like stickers).
- **Glacier ice's strata** come in two widths, bent further and softer (one band every 95 cm at full contrast read as
  zebra stripes on the seracs and the Frozen Whaler's ice). M_BuildTinted rebuilt (Tools/make_build_materials_tinted.py).
- **The Archive of Wards' pillars** have a plinth, a bronze band and a capital under the roof (bare 1.8 m boxes).
- **The Long Stair's treads** are worn brown-grey slabs, a step each with its middle trough lower, a little askew and
  inside the floor (two pale halves 86% of the tube wide ran into its walls as grey paper trapezoids).
- (Also in this batch, from the 12-06 tour: the crystal halls' rest light, the mineral sinter's colour, the vault's
  figures and lamps lifted out of black, the fungal tool meshes' grain streaks at landmark scale, the Elders' Tower's
  knotted trunk.)

### The Titan's hand and the falls' streams (12-06, Raven: "keep going")

- **The Paper Titan's raised hand clean up close**: a blade of skin standing by the hand (a sheet the surface's other
  side within 15 cm of) and drawn-out slivers go; every hole is closed, the model's own as well (900-odd open edges
  on the image-to-3D mesh, some the arm had lain over), and each patch takes one colour from the stone beside it
  (carried corner by corner the texture smeared stripes across them). Asset and its tables refreshed.
- **The falls' streams are water**: a strip of the river material laid 6 cm over the turf, wandering a little and
  widening to the lip, stones half sunk along its banks; it was a run of flat lagoon-blue boxes as wide as the fall
  (14 m), a blue plate on the grass from above. The foam roll at the lip (it read as a white plank) is gone: the
  sheet's own top is white water.
- **The streams run from springs**: each is part of its island top's plan (WRSkyTop: FPlan::Streams, StreamAt), at
  least 15 m long from a spring among stones, narrow there and opening out to the fall's width at the lip; the top
  paints its bed dark wet stone under the water and keeps the grass and shrubs out of it, and a path comes to the
  spring. (They began 4.5 m short of where the data put the fall, 7 m of water starting from nothing, grass through
  it.)

### The layers' last two rough spots (12-06, Raven: "keep going")

- **The Paper Titan reaches for the sky**: the arm that reached down to the ground ahead of its knee swings up past
  the cap's rim, its hand open at the top, as the design has it ("the last thing it did"). No concept would draw it
  (16 asked, and inpainting would not either), so Tools/art/titan/paper_titan_finish.py --raise-arm cuts the arm free
  (the vertices within a radius of its line, facing away from it, grown from the fingertips), swings it rigidly about
  the shoulder and sinks its root in, and closes only the cut's holes. Its collision, spears and kite line measured
  again; the line now pulled taut round its neck (the slab's convex hull). (+~4.4 MB LFS: the asset replaced.)
- **The descents' collars lie flat**: the paper-white sheets round the Bell Throat were the kerb's salt crust, one
  flat box a stone (1.4 m on the 4.6 m collar), white in the sun with the eye's adaptation off too; gone (as small
  flakes they still read as scattered paper). The wide collar round a descent is paving now, near flush with the
  ground and closed at its outer edge, not a ring of half-metre wedge blocks; the narrow kerb inside stays raised.
- Checked: all eight sky falls pictured at their new lips; a bot walked round the Titan 24 m out and up to its knee
  (11 of 11 arrivals, none stuck) and along the Weeping Isle's middle fall's stream (5 of 5); no deaths.

### The layers' last rough spots (12-06, Raven: "Still rough:", the list left after the look round)

- **The Chandelier Gallery lit**: each of its five crowns hangs with its own soft lilac light, 24 m across (it
  trembles as the crown shivers, comes down with it, and lies dim among its shards once it has fallen; tuning
  `hazards.crystal.chandelier.light` / `.lightReach`), and the fallen chandelier's shards glow a little. Lit only by
  noise, the gallery was black round five floating crowns. (Lights made in code are unitless: the forge's glow is 7000
  at 70 cm; a light 8 m up needs about a hundred times that to make a pool.)
- **The Bell Throat's walls**: a shaft is bored through the plateau's basalt, but it took the geode's look from its
  own floor up, so its walls were the agate's cream-and-rust bands in swirls. Shafts are the tubes' grey lava glaze
  now (a little paler up high); the Severance's stair shaft dressed basalt in courses, as its hall.
- **A work lamp in the Waking Geode**: a Wardcarvers' crystal lamp in a bronze cage hangs on a chain from the dome over
  the yard the starter stations stand round (they were black shapes, the alchemy table's bottles black cut-outs).
- **The sky's waterfalls**: the islands grew when the sky's landmasses were made larger (12-03), and every fall still
  hung where the data put its lip, up to 29 m inside the outline: the sheets ran down inside the rim and through the
  roots (the Weeping Isle's middle fall showed as a short glassy stub). Each fall now starts on its island's real
  outline along its own bearing, a stream cut across the turf to it. Each island records how far its rim and root reach by bearing and depth (AWRSkyScenery::RockOut), and the water
  keeps 1.8 m clear of it: where a root bellies out under the lip, the fall lands on the ledge and pours off its edge
  as a second tier, spray where it lands. The water is a material of its own (M_SkyFall: white streaks streaming down
  a grey-blue body at about 9 m/s, thinning at its sides and away into strands at its foot; the water pack's waterfall
  drew nothing up there) on a curtain of nine columns that bows out, spreads and frays, a veil in front and one
  behind, a foam roll on the lip.
- **The Sentinel's deck**: its slabs in a dressed stone of their own (M_SkyDeck: the rock's grain gentle, a little of
  the day's light off the clouds, set with the roots'), not the boulders' deep bump that read as dark water, navy in
  an island's shadow.
- **The Great Kite**: six silk panels (faded red, yellow, green, blue) from the hub to a cedar rim, three spars, a
  white eye at the hub, a bridle to the line, a 22-bow tail off its bottom corner; by day the sun shines through the
  silk (its colour glows on the shaded side too; `skyWorld.greatKite.silkGlow`), by night plain cloth. Its back was a
  black octagon of overlapping boards.
- **The Paper Titan**: a sculpted 40 m statue of a Deepfarmer mushroom giant kneeling under its broad gilled cap, its
  ridged body wind-dried to grey paper (Content/Props/PaperTitan; a concept from the art workspace's batch_paper_titan.json
  made 3D by the art pipeline, finished by Tools/art/titan/paper_titan_finish.py). It rests a metre into the crown's
  ground on its knees and feet, collides as its body in 3 m slabs of 2 m boxes (you can climb its knee, not walk into
  it), six Kitewright spears stand out of its back and flanks, and the broken kite line hugs its shoulders under the
  cap. Built from limbs and a lathed cap, it read as a grey robot in a lampshade. (+4.7 MB LFS.)

### The layers' look round, again (12-06, Raven: "Do another look round of the layers")

70 new pictures of the three layers: halls, tubes and descents not pictured before, the sky's lifts, bridges, falls
and temples. Then the fixes below were shot again.

- **The caves' rock lights with its own look**: the faint light of their own the Crystal caves' and the Fungal caverns'
  rock give was of the mesh's flat colour. Lit mostly by it wherever a hall's lamps are weak, every geode's floor was
  one flat grey, the gypsum tubes looked like fog, and the Heart Grotto's walls had no texture. Now it carries
  everything the material draws (grain, bands, joints, moss). The crystal rock's light is a little stronger (0.085).
- **The geodes' floors**: a darker quartz sand with grit and fallen crystal stones in it, darker in the gaps, two sizes.
  It read as a pale lilac plain of cloud.
- **The agate and gypsum bands** are finer, more bent and quieter, now that they show. The agate ran round every geode's
  foot in 55 cm stripes of saturated rust, cream and blue, and the Sinking Geode's tubes were zebra-striped.
- **The Vault's and the Severance's floors** are polished basalt flagstones, 90 cm rows staggered. With the rock's grain
  for relief at a high gloss they read as choppy dark water.
- **The crystal caves' fittings in a grey you can see**: stair treads, chime arches, pillars, kerbs, benches and the
  Prism Hall's rubble are dressed basalt and timber at the brightness of the caves' rock. At 1-4% they read as black
  paper cut-outs. Underground they also give the rock's faint light of their own (crystalWorld.kitCaveGlow,
  fungalWorld.kitCaveGlow). The code-grown boulders and the resonant crystal's rind took a tint about a third of what
  the rock material wants, and lay in the Waking Geode as black slabs.
- **The Fungal caverns**:
  - The Halls' roof fades in up the walls by height alone. Keyed to which way a face turned, every bump of a lumpy
    roof stayed pale flowstone, in hard-edged patches like static over the Sand Falls' roof.
  - The starthread is one cell in five, not three in eight: past 20 m its pixels ran together into grey static.
  - There is less floor moss, and its glow is down to 0.22. The Lure Gallery's and the Sand Falls' floors still read as
    a cyan camouflage carpet. The Waking Hollow's roof has fewer cyan flecks.
  - The fissures crack along only some of their cells' edges. Every edge drawn, they read as a honeycomb of cracked glass.
  - The grottos' teal waterline glows only where there is water (a lake's shore, a river's banks), soft over metres. A
    1.2 m band 1.5 m up every grotto's wall, water or none, its edges stepped by the skin's cells, read as a jagged neon
    strip round the Steeping Vats and the Toad Leaps.
  - The Heart Grotto's membrane is a paler cream, its honey light low and in patches, and two warm lamps light each room
    off its middle. Walls, lamps and glow were all one amber: a flat orange haze, no shape to a wall, every stall
    black. The one lamp stood inside the Elders' Tower.
  - The stalagmites are grown drip by drip: a broad foot, rings that swell and pinch, a rounded top, a little lean, each
    its own shade from cream to ochre. Five rings to a point read as smooth cones.
  - The Titan Nursery's clay moulds take the shape of the titans inside them (hips, chest, shoulders, head). They were
    faceted clay crates.
  - The giant caps' stalks are stained with earth at the foot, and a parasol's stalk is faintly banded. They read as
    white pipes.
  - The Nitre Gallery's crust is thin flakes set into the rock. It was white slabs, 30 cm thick and up to 5 m across,
    floating off the curved walls like brick panels.
- **The sky islands' rock** has its own material, M_SkyRoot: the rock projected along the three axes under the strata's
  colours, fine bedding lines, and the light thrown up from the land below, which follows the day
  (skyWorld.rootBounceDay/Night). In the land's ground material the roots' texture smeared down every face in tan and
  white blotches.
- **Light from below the horizon**: the sky light gives a dim earth colour underneath (sky.lowerHemisphere). With the
  engine's black lower half, every face turned down high over the land (the plank bridges' undersides) drew black.
- **The lagoon and the still pools** fill their basins to the shore, along the island's own outline. A disc 0.74 of the
  short radius stood over the basin's floor where the outline runs long: a raised turquoise plate with a dark rim.
- **The Sentinel's deck** is paler worn slabs with grit in their hollows.

### The layers made playable (12-05, Raven: "Make sure the underground and sky biomes are playable and look good"; "You can rebuild the titan")

Each fix below came out of bot play tests: the three starts, the lifts, the bridge chain, the descents, every boss hall and the five layer walks.

- **The Crystal caves' stairs**: every crystal descent's stair (the North Dome, the Bell Throat, the South Steam Vent) was
  built from under the sea up into its hall's floor, buried in rock. The ground height under the piece was taken off the
  piece's height twice. Each descent now has its stair, from its lip down into its hall.
- **The North Dome's mouth**: half of it was lidded by a slab of cave rock. The shaft's air stopped flat at its recorded
  top, and the ground round it stands higher on one side. A descent's shaft now runs on up past its top.
- **Rails that hold**: the spiral stairs' open inner edge has a rail (rope flights) or a knee-high parapet (stone flights);
  the last 1.5 m down stay open so you can step off. The Garden Doline's spiral path has a continuous parapet on its drop
  side, where before a kerb was drawn every other step. The sky bridges' hand chains hold from post to post: a gust lane's
  push (12 m/s for 0.8 s) used to put a survivor over the chains of a 2.5 m plank bridge even braced.
- **Bridge heads clear**: a gust lane's wind-pole that stood in a bridge's mouth (the Needle's) now stands beside it,
  outside the rail.
- **Terraced islands' rims**: the terraces cut the lip's 60 cm roll-over into a whole step down, a 50-degree bank 2-2.7 m
  high round the First Isle, Terrace Isle, the Weeping Isle, Flax Isle, Moss Stair and drift_2. The lift's gangway on the
  First Isle ran into it and you could not climb onto the island. The roll now comes after the terraces. All three lifts
  were ridden up and their gangways walked onto their islands.
- **The cave bosses**: none of the crystal or fungal arenas ever set up on the round island. Their floor check stopped at
  the first character standing over the hall's centre. Every arena now places when you come near (the Mirrored Twins,
  Lyrathis, the Echo Warden, the Geode Tyrant; the Sporemother, the Rot King, Mycelorn). Each logs why it is waiting.
- **Mycelorn's veins**: the arena's vein graph had its links turned as if they were points (indices in the thousands), so the
  fight's paths along them were empty. `fungal_content.mjs` leaves the links alone.
- **The land's pines and boulders** keep out of the layers' open mouths. Dead pines grew out of the Garden Doline's wall,
  across its spiral path (a walker stuck on one), and on its floor.
- **The Prism Hall**: its walls' up-facing ledges were painted the floor's near-black, in jagged blots all over the violet.
  The floor colour is now only on the floor. The walls carry pale gypsum bands, not agate, whose near-black band, bent by
  its noise, lay over the violet in worms.
- **The Silent Vault**: lilac lamps in its rooms (two over the Lake), and its basalt a visible grey. The Lake was black
  walls over black water.
- **The caves' fog**: deep in the Crystal caves and the Fungal caverns the height fog is thinned to what it is at the
  camera, dark, as in the catacombs. Its falloff had thickened 100-250 m down into a wall of lilac haze, and the Shoestring
  Chasm was fog and nothing else.
- **The Silk Larders**: sheets hang only between cables close enough to carry them.
- **The Prism Crown**: twin crystals lean out of each spire's foot, and shards break the snow inside the ring. The eight
  lone poles read plain from the tundra.
- **The Kneeling Titan**: a sculpted stone statue 35 m tall (Content/Props/KneelingTitan; Tools/art/titan has its finishing
  and collision scripts). A mushroom-capped giant on its knees, head bowed under its split cap, the spear through it,
  foxfire in its cracks at night. Its 13 collision boxes let you climb its knees, hands and back. The limb build stays as
  the fallback.
- **The Titan's polish** (Raven: "Polish the Titan"):
  - Its left arm plunges straight into the ground beside its knee, in a pit of heaved slabs. The design's "to the
    shoulder" would need a slumped torso, since its shoulder stands 21 m up.
  - Six broken gill plates on each flank spring out like a broken birdcage, where a human ribcage was.
  - Its face reads in the cap's shadow, no longer a painted-black hole. A foxfire line glows under the cap's rim at night.
  - The cap's pale blotches are gone, and its stone is a greyer, darker shade that sits with the scorched slope.
  - Its collision boxes are refitted to the new pose, about 1 m proud at most (the cap's corners stood 2-3 m out).
  - Its LFS size went down from 4.3 to 3.8 MB. Tools/art/titan has titan_pose.py and bones.json.
- **The Titan's rough edges** (Raven circled the "still rough" list):
  - The flat patches where the arm tore away are rough hollows of chipped stone in a fracture texture, with cracks
    running out of them (glowing at night). The mesh is closed: no holes.
  - The arm's pit is no longer a dark disc. The ground heaves up round the arm in a low ring of earth in the land's own
    ground material, which you can walk on, with ten slabs tipped up against the arm and cracks running out over the
    earth. It is dark only in the throat at the arm.
  - The gill plates are rounded and smooth-shaded, their tops shelves at 32 degrees, with 35 thin collision boxes so you
    can stand on their roots.
  - The design docs now give the spear as about 19 m, right through the 13 m cap, and the arm plunged into heaved ground
    (Docs/design/cooks/biome-fungal.md, build-biome-fungal.md).
  - The asset is about 4.0 MB (LFS, +0.24 MB).
- **The Titan's last three** (Raven circled "A few things remain"):
  - The heaved earth reads from afar. It is fresh red-brown turned soil on its crest and inner face, torn to pale clay
    down toward the arm. The slabs are pale clay (the rock material's dark texture had drawn them black). 40 clods and
    stones are thrown up to 14 m out, and the crest rises 1.85 m.
  - The cracks are real troughs, 50 cm wide at the arm and narrowing outward, under broken raised lips. Seen nearly
    edge-on they are dark gaps in the ground, not painted lines.
  - The gill plates' collision follows their curve: 117 short boxes, none more than about 11 cm off its plate, so you
    stand on the plate itself mid-span.
- **What was left** (Raven circled it, 12-06):
  - The heave stands 3.2 m at the arm, where it stood 1.85 m, and runs out to 14 m, with its clods thrown to 21 m. The
    slope round the arm is convex: from 60-100 m a standing survivor's sightline clears the ground there by only 0-1.4 m.
    The old crest sank under that line from the east approach and from uphill; now its heaped earth and slabs stand clear
    of the brow from both.
  - The Titan's belly and chest collision is drawn in 22 cm at the sides. It stood 20 cm proud of the flank under the
    gill plates' roots, so on a root's inner half you stood on the body's box, not the plate.

### The cave halls' look round (12-05, Raven: "Yes, fix them", after a tour of the Crystal caves and the Fungal caverns)

- **The caves read in the dark**: both rock materials give a faint light of their own (CaveAmbient: M_CrystalRock 0.06,
  M_FungalRock 0.018 x its glow), so a hall's floor and far walls show at rest. The Hall of Beams' selenite read as
  sticks floating in black (its walls unseen); the geodes' floors were dark navy.
- **The glow-moss** glows in specks, dimmer and less saturated, and there is less of it on the Gardens' hall walls and
  roofs and on the Halls' floors (the Cloud Room and Starfall Hall were splashed in cyan like camouflage paint).
- **The amber fissures** come in patches, thinner and dimmer, and only a share of the Webs' and the Heart Grotto's rock
  carries them (every wall and floor of the Silk Larders and the Heart chamber read as cracked glass).
- **The Prism Hall's walls**: violet points over agate bands, glossy no more, their colour even (smeared melted glass).
- **The lava tubes' glaze** (the Guano Mines) is dark grey, not black (~2% back: the hall was black space round its
  crystals); the Vault's dressed basalt a little lighter.
- **The North Dome**: a paved collar over the hole's edge round every crystal descent's mouth (the ground is cut on its
  4 m grid, and the dome's sunlight fell through the gaps in a saw-toothed patch).
- **The Fall Field** under the Flue: dark rock under pale mycelium mats and fallen stones (one pale disc in a woven look
  read as a tiled floor).
- **The Silk Larders' sheets** sag with their span (8-12%) and ripple (they hung as flat panes).
- **The Lantern Street's cap-houses**: lit as their shapes, rounder, their caps domed and spotted, a lantern by each door.
- **The Kneeling Titan**: its cap head on its neck (it floated 3 m over it), its trunk and limbs a titan's girth,
  shoulders, its gill-ribs out past its trunk.

### The sky's larger landmasses (12-03, Raven: "Can we make the sky islands have more larger land masses and less small ones")

- **The Drift** (the wild islands between the named clusters) is 12 landmasses, 446-831 m long, where it was 77 islands
  of 110-440 m: placed biggest first, each 70 m clear of every outline and within a glide (190 m between outlines) of
  an island already placed, so the band fills outward from the clusters and every island has a neighbour to glide to.
  59 islands in all (was 124), 3.3 km² of tops (was 2.8). The named islands (the Lift Steps, the Cloud Gardens, the
  bridges, the Undercloud, the Floating Shrines, the Waking Isle) are as they were, with their bridges, lifts and lines.
- **Gaps between islands** are measured between their outlines (each ellipse's radius toward the other), in the Drift's
  placement and the island rules' check (the short radii made a long island's ends look too far from everything).
- **A big plain top rolls** in low hills and hollows, up to 3% of its size over 300 m (15 m on an 800 m island), none at
  the lip or round a pool, none on terraces, lagoons or tilted islands (a 12 m dome over 800 m read as a flat plate).
- **Their trees, shrubs and outcrops** keep the small islands' density (caps 420 / 1,800 / 40, were 140 / 700 / 14), and
  their tops are drawn up to 120 rings x 560 round (was 76 x 340: 6-8 m a step on an 800 m top).
- **Cost**: the sky's build about +501 MB (was about +414), 16.6 s over 95 frames, its worst frame 103 ms (was 67).

### The layers' look round (12-03, Raven: "Yes, look round")

- **The Crystal caves' rock** is drawn in its own material (new M_CrystalRock, Tools/terrain/build_cave_rock_materials.py):
  crystal points, agate bands, courses and glitter per pixel in the biome's palette, smooth normals across cubes. Before,
  the generic tool material's top-down texture smeared down every wall and striped the floors (the Waking Geode was a
  pale smeared dome). The geodes' linings carry twice the clusters, none small.
- **The Hall of Beams' selenite beams** are hexagonal prisms with uneven faces, a faint band every few metres and
  pointed or splintered ends, lit by sound like the hall's crystal (they were segmented white boxes).
- **The Fungal caverns' rock** (new M_FungalRock): limestone grey with its glow-moss in clumps, starthread specks and amber
  cracks per pixel, smooth normals; the ceilings no longer a cyan-white wash of flat triangles.
- **Where a layer's hole meets the island's ground** (the dolines' rims, the shafts, the vents, the gate's notch, the
  portals): a lip in the ground's own look, material, colours and layers covers the ground's stepped edge (new
  WRCaveSkin, as the island's own caves have): no saw-tooth, no slivers of sky.
- **The Great Doline's steep sides** wear a limestone wall (new M_LayerWall) where the ground's texture had stretched into
  stripes.
- **The ways out are cut in the island's own ground**: the waking halls' tunnels, the rind ramp, the Sea Cave and the Long
  Stair come up through dips of the land's own ground (scree on the Forest's steep sides), only their portals open (their
  trenches had been sheets of cave rock with stepped edges). The Long Stair runs under the ground all the way to its
  mouth (its top had climbed 15 m over the ground, its treads in the air). The rind ramp's white blocks are rock boulders,
  none in the open trench.
- **The sky islands' tops** (new WRSkyTop, WRSkyDecor, WRSkyCover): the round island's textured ground with worn paths
  between each top's places, terraces and beds gone wild on the gardens, lichened granite on the rock islands, paved
  courts on the temples, a bone-white lagoon shore; cloudpine groves leaning downwind, shrubs, ferns, outcrops, retaining
  walls, reeds; wind-combed grass, wildflowers, flax and cloudberry near the camera. The lip: grass clumps hanging over,
  vine curtains and roots down the face. (Memory: the sky's build ~+415-485 MB, from ~+250; skyWorld.topStep 500 brings
  it back to ~+230 with softer paths.)
- **The Flue's rim**: a dark wedge where the wall's lip ring crossed a hollow in the rim is gone (192 columns, the lip
  in four eased rings).
- **The lifts**: the gangways rest on a stone sill just inside the lip (they hung 1 m over the turf), the foot winch on
  the ground; a client no longer stacks a new frame each time a lift comes back into view.
- **Old Island**: the same rock materials, beams, island tops and lifts (its counts unchanged but the decoration).
- **Round 2**: nothing of any land's dressing stands in a way out's trench or over a layer's hole (round_pois.mjs, last
  writer of the dressing file: a snow pine stood in front of the Waking Geode's portal; 54 pieces cleared). A deep
  trench's sides are eased over twice its depth (the Long Stair's 10 m trench drew the ground's texture in streaks down
  8 m sides); ahead of a portal, over the tube going on underground, the old 8 m. The Severance's cut sides grow the
  land's rock walls (wall_rock), scree only on its floor and within 24 m of the gate (all scree, its 75-degree sides were
  the ground's texture stretched). The Garden Doline's spiral path, the Brood Doline's rope stair and the shafts' ledges
  and shelves follow the rock's real wall (its treads were swallowed by the wall's bulges in places, hung 2 m off it in
  others, its top a slab sticking out over the drop). A doline's moss is moss in the daylight, unlit (its glow-moss read
  as cyan paint down the Garden Doline's walls; M_FungalRock: a negative Moss). The fungal mushrooms are lit as the
  shapes they are (FWRToolMesh::bProfileNormals: every turned part was lit as a cylinder) and the big ones rounder (the
  giant parasols' caps were cones of flat facets). The Long Stair's old lip slabs left off the round island (they poked
  out of its trench's wall).
- **Round 3**: the Crystal halls' lights stand 2.2 m out from the wall (at the wall each lit the nearest face of its
  cluster white-hot: glowing white flakes on every geode's wall); the geodes' quartz sand is dry and paler (at 0.45 gloss
  it mirrored the dark dome: wet navy slate). The sky islands' levistone beards and crowns are six-sided crystals with
  points, pale glass barely lit by day (glowing cones: white paper teeth under every island); the terraces' dry-stone
  walls are field stone half as bright, lichened (white dotted lines round the gardens from the air). The Sea Cave's
  river glow stays underground (a teal disc lay on its trench's floor).
- **No white flakes in the cave layers' walls**: each triangle of the Crystal caves' and the Fungal caverns' rock faces
  the air on its own, judged by the surface's normal at its corners, as the island's caves already did (judged per quad
  by its first triangle against its edge's axis, a folded quad turned whole or half: the sky showed through the wall as
  white flakes, dozens in every geode and doline). A vertex with no normal at all is given up (none found). New look-check
  commands: `wr.Pick FracX FracY` logs what lies along the view's ray through that point of the screen (the trace's hit,
  then every visible code mesh, instance or component it crosses, nearest first); `wr.HideClass Name [1]` hides (or shows)
  everything drawn by a class whose name holds Name.
- **Round 4**: no creature den fills within 50 m of a path's start (WRBiome::NearStart, world.startSafeRadius; the
  Crystal caves' and the Fungal caverns' dens): every crystal hall is a den, the Waking Geode's own too, and it filled
  round a new Arcane player as they woke (4 to 14 creatures there after 40 s; once a Druseback killed them; now none).
  The crystal halls' resting light share is tuning (crystalWorld.light.restShare, 0.3 as before). Tried and left off:
  rock walls grown on the steep face over a way out's portal (even 8 m clear of the way they spread into the Long
  Stair's and the Waking Geode's trenches and closed them); a rough rock material for the sky islands' roots (they
  read pale only by the ground material's mirror gloss: rough, they drew near black, too high for the land's light);
  a brighter resting light in the geodes (10x made no difference to their dark floors).

### The three layers on the round island: the Crystal caves, the Fungal caverns, the Sky islands (12-02, Raven: "Build the sky islands, Crystal caves and Fungal caverns next")

- **The Crystal caves under the Forest and the Tundra** (22.6-108.4 degrees, 1.75-3.6 km out): the Old Island's whole
  network (44 halls, 49 tubes, 13.6 km of ways, the Vault, the Hall of Beams, the Prism Hall and their bosses) moved by
  Tools/terrain/crystal_content.mjs into Data/wildreach_crystal.json. Halls move whole, tubes bend into them; the depth
  under the ground is kept (compressed past 80 m), pushed down wherever a shape would have under 6 m of rock over it or
  come within 12 m of the island's own caves. Way in: **the Severance**, a rift-cut gorge on the Forest-Tundra border
  from [3358, -892] down to the Severance Gate, its walls sheer cut rock (no ice or rock wall grown out of them: one
  closed the gate's passage), the gate's passage opening from its wall through a notch. The rind ramp (D3) carries on
  up at 16 degrees to the ground and ends in a trench.
- **The Fungal caverns under the Graveyard and the Wasteland** (168-247 degrees): the Old Island's 58 halls and 71 tubes
  (Tools/terrain/fungal_content.mjs, Data/wildreach_fungal.json), one height offset for all (-30 m), clear of the
  catacombs and the Great Rift. The six dolines open to the sky. **The Great Doline** on the Spine's west flank is a
  real pit (30 m under its lowest rim, its uphill side a cliff; the old depth under the rim's average had left a shelf
  over the downhill ground), its spiral stair and the tube from it to the Silk Larders where they belong (moved by the
  Silk Larders, the stair had stood 180 m from its doline). The Sea Cave's and the Long Stair's mouths come up through
  trenches. **The Flue**: the shaft up from the caverns' floor through the ground at [-834, 1928], 266 m across, its
  Fall Field, shrine, fallen champion and breath vents, its wall lining the hole up to the ground at every bearing, a
  collar of the ground's own look over the hole's edge (the ground ended there in 4 m steps, a saw-tooth ring with the
  shaft showing between the teeth). The Great Doline's floor is flat over its radius, its spiral's mouth on it (dished, the mouth opened in the slope over
  nothing), its sides eased over 80 m (over 40 the uphill side drew as a stair-stepped cliff); the spore clouds that hung
  down its spiral from under the old floor stay under the new one.
- **The Sky islands over the north** (303-43 degrees, 1.9-3.9 km out): the Old Island's sky moved as one piece over the
  Desert and the Forest at 1.3 times its size (every bridge, stepping-stone line, cloud bridge, the Undercloud's bank
  and Kyrra's loop as they were), the Floating Shrines round the Flue at their old size ~800 m over it (Aeolith's ring
  at 888 m), and **the Drift**: 77 wild islands of the zones' kinds filling the band (over the Storm peaks the
  highest): 124 islands, 2.8 km2 of tops (Tools/terrain/sky_content.mjs, Data/wildreach_sky_islands.json). The Sky's air
  on this map is the band and discs round the islands outside it, from 250 m over the ground up (under it, the land's
  own biome). The lifts stand on the ground under the Lift Steps, each shaft clear of its island with a gangway from
  its top stage to the island's lip (on both islands the cage had risen into the island's rock and thrown its rider
  off near the top). **The islands' undersides** (both islands): no longer one smooth dark cone each but knuckled,
  lobed, stepped or broken roots, a second keel on a third of them, strata of white granite, grey, sandstone and
  limestone darkening toward the keel, grass and vines over the lip, a crown of levistone at the keel.
- **The layers' players wake in their layers** (Raven Q18): Arcane in the Waking Geode 60 m under the north-east coast
  (its own resonant growths, dust and outcrop; a tunnel up to a trench in the ground), Spore in the Waking Hollow under
  the south-west coast, Wind on the Waking Isle 350 m over the north coast (two stepping islands toward the band, a
  line down to the ground, a thermal at each; the three islands build first, collision and all, before anyone spawns).
  A listen host logs in while the map loads, before the land's camps stand, and had woken at Hearthmoot's own start
  whatever their path: the game mode moves them to their own start once the camps stand.
- **The layers' cuts come last of the ground's shaping** (round_ground.mjs): applied before Rootgrave's pass and the
  talus after the roads, they had pulled the Spine's ground down 50 m round the Great Doline; now only the doline, the
  gorge and the trenches change the ground. What a run grows from the ground (the waking halls' mouths, the ways up to
  it, the Long Stair's top) is kept in the cuts files for the next run. Halls overlapping bigger ones (a cup under a
  dome, an alcove) move with them (they had drifted 12-23 m off their tubes); keystone chimes, the Prism Crown's spires,
  the Kneeling Titan's bowl and the Undercloud's columns move with their own.
- **C++**: the three biomes read their map file (a parse per map, the map's own land for every ground question, the
  caves' rock streamed near players with crystalCaves / fungalCaves stream* tuning), WRBiome::At answers the cave layers
  and the Sky before the land under them, the sky's light dims under any layer's rock, the lift-keepers' camps and
  ground things stand on the island's ground (slopeRock.noWallClasses: ground that never grows a wall).
- **Old Island changes**: the Silent Vault's door now spawns (it never did), the lift's pawl counts anyone on the cage as
  a rider, the sky islands' new undersides.
- **Checks**: walks out of both waking halls and down the Severance through the gate, a listen host's first spawn (Wind
  on the waking isle, Arcane in its geode, Fire at a Volcanic camp), teleports onto islands, a ride up a lift and over
  its gangway onto the island, a fall into the Flue ending on its floor; the Old Island's counts unchanged.

### The Fire and Frost war hall's gate at Hearthmoot (12-02, Raven: "At Hearthmoot")

- **The war hall is back in the game on the round island.** Its gate stood by the Old Island's North pass, between the
  Volcanic and the Tundra, which don't meet on the ring, so the endgame raid had nowhere to open. Its gate is now a
  door into the bank under Hearthmoot's hill, 378 m out from the city's middle and 48 m off the south-west road, looking
  out over the meadow, its run-back stone and record tablet in front (Data/wildreach_world.json "warHalls", chosen by
  Tools/terrain/round_life.mjs: the bank's foot, level in front, clear of the city's buildings and plants and the
  island's dressing; WRWarHall::Start reads it where the hall's pass isn't on the map, on the land's height).
- **The gate's look**, which never had a look pass: the hill it's cut into is now the island's jointed basalt (the
  cliffs' own rock panels, round and behind it, colliding on every machine) instead of seven smooth blobs; the basalt
  half cool dark stone instead of warm brown brick and the ice half the kit's glacier ice instead of flat pale-blue
  plastic; the round head over the door stands clear of the courses (they ran through it in a jumble), a dark
  tympanum over the door, the facade two courses taller so head and lintel sit inside it, and the head's ice and
  basalt stones on their own sides (they were swapped). The meadow's grass stays off its steps and forecourt
  (AWRRoundIsland::KeepGrassOff). The Old Island's gate wears the same look.

### The creatures live on the round island (12-01, Raven: "Creatures on the island")

- **Every land on the round island has its creatures now**, not only the Volcanic and the Frozen tundra. The seven lands
  the map brings by their own files (the Ancient forest, the Swamp, the Storm peaks, the Desert, the Graveyard, the
  Corrupted wasteland, the Ocean shore) held theirs off since their slices were built (tuning
  roundIsland.landCreatures 0); it is 1 now, so their boss fights, shrine guards, cave and catacomb packs, nest swarms,
  living-world beats, the Desert's, the Ocean's and the Wasteland's own populations and the roaming minis (the
  Bellwether, the Hornwarden) all run there from the map's files.
- **Dens for the Forest, the Swamp, the Storm peaks and the Graveyard** (new Tools/terrain/round_life.mjs, into
  Data/wildreach_life.json): on the Old Island their animals came from its spawn regions, which only work on its walk
  map. Now each sub-zone gets dens the way the Volcanic and the Tundra have them (a day pack and a night pack each, out
  when a player comes near): the Old Island's tables given out by sub-zone, the round island's own sub-zones (the Wood
  Pasture, the Willow Carr, the Spire, the Crown's Foot, the Downs, the Spine's face) from the nearest in kind, as
  many per km2 as the Volcanic and the Tundra, fewer on the heights; none on water, roads, steep ground, by a drop or
  near a place, camp, shrine or arena.
- **Invasions follow the ring.** The Old Island's pairs were its own neighbours (the Desert and the Ocean, the Storm
  peaks and the Swamp...), which aren't neighbours here. The round island has its own (Data/wildreach_world.json
  "invasions"): one each way over each of its nine borders, each land sending its own party (the leader and kinds of
  its Old Island pair), through a crossing found on the border (a road's where one runs there), paying both lands'
  essences, at a rate that keeps the ring's 18 pairs as frequent in all as the Old Island's 12
  (UWRWorldSystems::InvasionPairs; 'world dev invasion end' sends one home, for testing).
- **Nothing falls through the round island any more.** Its ground is solid only under bodies (a few times a second),
  and its caves and underground ways only near players. The Forest's and the Swamp's cave packs came out at world
  start, far from everyone, and fell for kilometres between rescues (respawning and falling again), and the
  Wasteland's bosses dropped 16 m before being put back. On this map a spawner that would put its creatures out at
  once now waits for a player within 120 m, as the dens do (not a boss's), and a creature put on the ground makes the
  ground under it solid first (WRLand::SolidAt).
- **The Hollow Root's residents** (the root hall's two Rootcoils, the den's Mossmaul) were put out at world start in
  rooms whose floors are solid only near a player, and fell through. On this map they come out when a player is within
  120 m and are put away (not as a death) a while after everyone has gone.
- **Creatures rightly underground stay there.** On this map the rescue for bodies under the ground didn't ask whether
  one belongs there, so a cryptstalker in a catacomb gallery was put up on the grave fields; it asks now (the
  catacombs, caves, folds, war-halls), as it always did under the Old Island's landscape.
- **Invasions reach the Volcanic and the Frozen tundra.** Their creatures came by the map's own files, which the
  invasion check didn't count, so no invasion could start into or out of them.
- **Run-back stones you can stand at.** The map carried Galvara's onto a needle's brink (drops of 80 m within 3 m: a
  survivor sent back to it fell to his death), Kharvox's onto the summit's slope and Mother Maw's into 2.5 m of water.
  Each land's content script now keeps a stone where the ground is level underfoot with no cliff falling away within
  12 m and it stands dry, else moves it to the nearest such point: a road first (Galvara's onto the Eyrie Road at the
  foot of its stair, 77 m from the fight), then at about its own height, then any (storm_desert_content.mjs,
  forest_swamp_content.mjs; every other stone was already fine and is unchanged).
- **Tools/lifetest.ps1**: a server on L_Wildreach and a walker who stands at dens and camps in every land and by every
  surface boss, and starts two invasions, asking each time what is out (points: Tools/terrain/lifetest_points.mjs).

### Vharra's skin matches (12-01, Raven: "fix the texturing so it matches")

- **Her trunk, hood, nape, gullet, sacs and sucker disc now wear the drake front's own skin.** They were flat vertex
  colours (smooth glossy olive with bright orange stripes and bright red domes) next to the drake's scaled texture, so
  she read as two creatures. Now they're the Mountain Dragon's own body scales in exactly her body's tint: the same
  colour sum as M_CreatureTint (same parameters, read from her look row), on a tiling texture instead of the pack's
  atlas, at the drake's own scale size (320 px per asset metre at her rig scale: one 1024 tile = 342 cm), lit by the
  drake's own normal map through real tangents.
- **The skin tile** (`Art/Creatures/Vharra/T_VharraSkin(_N).png`, imported to `/Game/Creatures/Vharra`) is quilted
  from the drake's torso scales, albedo and normal together with min-cut seams, so it repeats without a seam or a
  blend (`Tools/art/skin_quilt.py`, Blender). Its blotches are evened out so the repeat doesn't show.
- **`M_CreatureSkinTile`** (`Tools/art/vharra_skin.py`): M_CreatureTint's colour sum over UV0, plus paint from
  the vertex colour (how much scale shows through in its alpha) by UV1.x, wet by UV1.y (normal flattened, glossier), and
  the paint glowing by GlowStrength. Her runtime meshes get tangents from their UVs (`FVhMesh::Tangents`; the trunk
  works its own out every frame as it moves).
- **The leech's pattern is paint over her skin**: the paired rust stripes (spotted black on alternate annuli) faint
  down the trunk, the flanks darkening to the belly margin, a paler belly, dark grooves between annuli; none of it near
  the drake, where the trunk is only her skin. The hood plates are her skin, darker at the seams and growth ridges, the
  lining and lips still wet oxblood. The gullet's outside is her skin at its base turning to wet flesh at the lip (a
  glossy red tube stood out of the open hood).
- **The blood sacs and the disc are real meshes now** (they were build-kit blocks, which can't wear her skin): each sac
  is her scaled skin round its edge stretched smooth, thin and wet over the blood toward the crown (scales all over the
  red read as a strawberry), veins still raised over it, its glow still following its fill (its own material,
  `sacGlow`); the disc is turned, her skin on the back and rim, the oxblood face and the pit wet, muscle and teeth as
  before. Tuning: `skinTile`, `sacGlow`.
- Checked on the creature stage from 8 angles and close up, with the hood open while reared, and in the Mother's
  Throat on the old island map. Pictures: `C:DevWildreachShotsVharraSkinFinal`.

### Vharra made whole (12-01, Raven: "looks wrong and disconnected")

- **Her trunk is one smooth ringed leech body** grown out of the drake: it leaves her from inside the pelvis along her
  body's own line with her own section there (125 x 155 cm on the rig, measured), droops to the water over 5 m and
  lies there 18 m to the sucker disc, flattened like a leech, ringed with fine annuli, glossy black-olive with the
  paired rust stripes spotted black and a paler belly. It was 14 separate rounded segments laid at the waterline,
  starting at water level under hips that stood 3 m up, so the drake and the trunk never met. It is rebuilt every
  frame (`UWRSwampBossBody::PlaceTrunk`), follows her when she rears or lashes, and draws in straight behind her when
  she holds still or turns where she lies. Thicker too (250 cm at the hips, 110 at the tip).
- **Away from her Throat she trails free**: the wall anchor counted from anywhere, so on the portrait stage her trunk
  aimed at the Throat's wall 400 km off and only one stretched ring showed, lying apart from her.
- **The hood is three smooth plates** of dark horn-bone (keeled, growth ridges across them, the rust stripes, ten
  red eyes along the top plate, teeth along every seam, an oxblood lining), growing out of a nape that swells from
  her neck. It was stacked boxes and discs that read as a stepped drill. Open, a fleshy funnel ringed with two rows of
  hooked teeth fills the middle (a capped rod read as a red pipe).
- **The blood sacs sit on her**: one on each flank behind the shoulders and one on the rump where the trunk begins,
  placed from the rig's bones and its measured girth (they were placed from her capsule and stood off her). Each is a
  dark blood-filled blister pushing through her skin with veins following its curve (they were bright stacked discs).
- The rust bars and spines that floated a metre over her neck are gone, and the drake's skin is less glittery
  (roughness 0.45, was 0.25).
- Art checks: `-wrtune=swampVharra.lookOpen:1` holds the hood open, `swampVharra.lookRise:1` holds her reared.

### Creatures: the polish pass, round 3 (12-01, Raven's circled spots)

- **Wavecharger**: a new body. The old one came out of the 3D build with two crossed legs that tangled at the hips
  and a curled tail dragged on the ground; it is a four-legged sea-horse now (ring-plated neck, a mane of seadragon
  fronds), rigged and animated like the other four-legged mounts. Its rider sits on its back (`seat` 0.1, 0.15).
- **Lyrathis** (and her copies): the two crystal staffs her model held out at her hands are cut from the mesh (on her
  rig they hung off her shoulders and floated beside her in every pose).
- **Dromad**: the slit the girth strap's cut left down its side is closed, its throat smoothed where the tassels hung,
  and the last of the tack's paint (pink and red on the throat and chest, the strap's line) is hide colour.
- **The Gravedigger's cage** sits against his back (it stood a body's width behind him), the lantern on its pole's
  tip; the server's lantern and cage points moved with them.
- **The Risen Bearer** carries its coffin on its back, strapped over its shoulders and leaning with its stoop (held
  in a hand placed off the arms-out pose, it hung a metre in front of it), and its outline runs straight now.
- **The Riftmaw**: its own toothed jaws are its mouth (the code's bone petals hung off its snout like a pale flower)
  and the two violet eye-socket discs that floated over its head are gone.
- **The Bloat**'s veins lie on its flanks (they floated beside it) and its lip sits on its snout.
- **Vharra**'s trunk is a leech's olive-brown with a wet sheen, slimmer at her hips (190 cm, was 300), its stripes
  and belly lying on the rings (they were black glossy capsules with orange rods on them).
- **The Geode Tyrant**'s crystal rows keep to its back between shoulders and hips (the hind rows hung in the air past
  its tail), and the white disc of its clouded eye no longer floats before its face.

### Creatures: the polish pass, round 2 (12-01)

- Every creature shot again, front and side, and what still read rough fixed:
  - **Dromad**: its harness tassels, cords and the pink tack painted on its hide are gone (it was a wild camel in
    bridle). **Thunderhorn** (and the Bellwether on its body): its smooth vest of a neck ruff is shaggy wool now.
  - **The Crypt Mother's young** ride her abdomen again, set on it as her body moves.
  - **Vharra**: her three blood sacs sit on her flanks and back (they floated metres off her); her trunk is a chain of
    swollen rings, not barrels.
  - **The Bloat**: its sucker has a fleshy lip round a dark throat with the jaws set in it, its veins rise on swellings.
  - **Galvara's thunderhead cores** are knots of storm cloud round a glowing heart, sparking (they were flat lilac
    discs). The **Stormkite**'s stray tail strips are gone.
  - **The rift hearts**: the Void heart is a lobed glossy mass with violet light in its folds, a storm rift's heart a
    cluster of voidglass shards, a brood rift a smooth lit lens (all were stacks of black boxes). The **Riftmaw**'s jaw
    petals are rounded bone, not a white box on its snout.
  - **The Risen Bearer's coffin** is coffin-shaped (wide at the shoulders, a lid, iron bands, handles); **the
    Gravedigger's spade** has a spade's blade; **the Ossuary Lord**'s keystones are clusters of soulstone grown from its
    bones (block skulls sat over its face).
  - **The Geode Tyrant**'s geodes are deep half-shells; **Lyrathis's copies** in her fight take her shape (they were
    the Ignessa fairy's); **the Puffball** is round (it was a faceted lemon); **the Thornlynx**'s ear spikes stay on
    its ears in every pose.
  - Baked scales on the **Reefjaw** (and the Reef Tyrant), the **Driftback** and the **Wavecharger**; a fur bake on the
    cleaned Dromad.

### Creatures: the polish pass (12-01)

- **Fur, scales and feathers** baked into 55 of the new bodies, as the first creatures have them (Magmaw's scales,
  Snowpuff's feathers, the Aurora fox's fur): a fine grain in the surface and shaded into the colour. Fur on the
  mammals (Mossmaul to the Capling), scales on the reptiles and serpents (Murkjaw, Dunejaw, Aeolith, Prismback...),
  feathers on the birds (Reedfowl to Kharvox, the Alicanto's wings now read as plumage).
- **Glow** where the creature is made to glow, most of them only after dark: the Webspinner's teal spots, the
  Sporestalker's mane, the Rotmaw's cap, the Glowray's spots, the stars in the Riftback's shell and the Skyray's wings,
  the Lumenhorn's antlers, the Driftmote's and Sailbell's arms, the Glass Empress's glass, the Alicanto's gold, the
  Wickbeetle's wax, the Lanterntoad's lantern sac; always: the crystal spines and druse of the Prismback, Geode Tyrant, Druseback and Geodemite, the
  Raiju's lightning marks.
- **Hair**: Windmane's lumpy mane is a real one now, flowing back off its neck and chest; the Fernsheep's fleece is
  grown in fern leaves (it was a smooth green slab with odd raised marks).
- **Old parts gone from new bodies**: the Cryptstalker's and Crypt Mother's whip legs and palps (they lay before them
  like spiked logs; her clinging young too, which would not stay on her new abdomen), Galvara's lilac wing strips (big
  discs about her; the discs left round her in a fight are her thunderhead cores), the Hushwing's gape (a red slab by
  its feet), the Starving One's drawn jaw (a plank by its legs), the Grey Matron's ear tuft.
- **Fixed**: the Hiveback flies upright (it lay on its side); the Tombback's grave slab lies on its back (it stood up
  through its shell like a signpost); the Geode Tyrant's geodes are stone, not black plates; the Thornlynx has its ear
  spikes again; the Glimmerfinch's flock is little Glimmerfinches (they were green leaf shapes).

### Creatures: the humanoid bosses get bodies of their own (12-01)

- Rigged on Mixamo and given the Creature Pack moves (breathing idle, walk, run, swipe, punch, jump attack, roar,
  death): **Old Gnarl** (the walking oak, its axes and pale wood kept, the old bark boards gone), **Sylvaroth** (a
  root mass of ten roots under it), the **Mould-Born**, **Bödvildr**, **Brannoch**, the **Frostbound Thurs**, the
  **Rime-Witch**, the **Fallen Smith**, **Ahrumet** (a gold pharaoh colossus, its 6 m sun-disc ring behind its head),
  the **Null Warden** (his black bronze bell kept, gripped short), the **Unravelled** (its lit voidglass heart and
  tuning-staff kept), the **Bridge Sentinel** (its ring of wind-vanes behind it, still turning and spinning in the
  fight), the **Fungal Behemoth** (its cap rides its head, stiff), the **Ossuary Lord** (the three soulstone
  keystones, its bone pile and bone wave kept) and the **Echo** (its own tail feathers; the drawn lyre of plumes gone).
- Portal bosses on their own bodies drop the paint that dressed a shared one.
- `Tools/creatureportraits.ps1` refuses more than six bosses in one run (the 7th stood past the stage's floor).
- Rigged here where Mixamo's rigger failed (arms held tight to a coat, a robe or a ribcage), with the same Creature
  Pack moves (`Tools/art/local_rig.py`): the **Gravedigger** (spade, mortsafe cage and lantern kept), the
  **Bell-Ringer** (hand-bell and rope kept; her pointed hood is her headgear), the **Risen Mourner** (a clean
  skeleton, its lantern-pole kept) and the **Risen Bearer** on the same skeleton (its coffin and fused second skull
  kept), **Lyrathis** (crystal arcs at her hands, her turning heart and Prism ward kept), **Hrimgerdr**, the
  **Mirrored Twins** and its double (a crystal-and-bronze knight; sword, shield ward and floor reflection kept) and
  **Nhal** (a crowned skull queen in black veils; the lifted swarm, the jaw and the 8 m scythe kept).
- Every humanoid boss now has a body of its own.

### Creatures: the last bodies (11-30)

- **Aeolith, the Sky Serpent**: a 60 m jade serpent with red saddles and a hood of feathered wings behind its head.
- **The Riftmaw** (and the Mother of Rifts on it), a black-glass lamprey eel whose bone jaw-plates now sit on its
  own snout, the **Glowgrub** and the **Nullwing** (a starry violet vulture).
- Every non-humanoid creature now has a body of its own. Still on their old bodies: the humanoid bosses (to be
  rigged on Mixamo), and by choice Vharra (her code hood is her opening mouth), the Spindleglass (its code legs break
  in a fight) and the Puffball (a code-drawn sac by design).

### Creatures: bodies of their own, the Desert, Ocean, Sky islands and Storm peaks (11-30)

- **Desert**: the Dunejaw (and Ssarrok on it), Duskjackal, Gildback, Shimmerbuck (and the Mirage Matriarch and her
  mirages), Wellfrog, Dromad, Scarab digger, Glasstail, the Glass Empress, Carrion kite and Sandhen. These were code-
  built bodies: their moves now play on the meshes (sunk into the sand when buried or diving, belly up when beached,
  couched asleep), and the Shimmerbuck's mirage is a still, shadowless copy of its own body.
- **Ocean**: the Reefjaw (and the Reef Tyrant), Thalassor, the Siren eel, Tidecoil, Spinecrab, Old Barnacle,
  Gullraider, Wavecharger, Driftback, Glowray, Pearldiver, Kelpgrazer and Tidefowl (a Spinecrab sinks into the sand, a
  Tidecoil draws into its hole, a flipped or stranded one lies belly up).
- **Sky islands**: the Windmane, Galeharrier (and Kyrra), Mistlark, Puffwing, Gallowshrike, Hushwing, Skyray, Sailbell
  and the Cloudback (and Old Gulper); the birds have flight wings that open as they take off.
- **Storm peaks**: the Voltfang, Thunderhorn (and the Bellwether), Raiju, Cragstrider, Galeback, Coilburrow, Rodcrest,
  Puffram, Coilback, Stormkite, Galvara and Kharvox.

### Creatures: bodies of their own, the Graveyard, the Fungal caves and the Wasteland (11-30)

- **Graveyard**: the Gravehound (a gaunt grey-green hound, skin thin over its ribs), the Risen hound (a clean skeleton
  laced with grave-light green), the Palestrider (a white horse with a skull-pale face), the Mournhare, the Marrowgoat,
  the Cryptstalker (with the Crypt Mother and her pale young on its body), the Tombback (its gravestone set on its own
  back), the Wickbeetle (its tail glowing candle-yellow), the Wraithmoth and the Gloamcrow (wings that open to fly).
- **Fungal caves**: the Sporestalker (cyan cordyceps crest, orange gill ruff), the Rotmaw (a snapping turtle under a
  mound of caps, its lure kept), the Tunnel toad, the Shroomback, the Truffle mole, the Capling, the Mycomite, the
  Webspinner (with the Weaver on it), the Sporeling, the Sporemother and the Rot King.
- **Wasteland**: the Hollowfang, the Gnawer, the Voidstrider (violet filament mane), the Riftback (a starfield shell),
  the Withergoat, the Hush, the Driftmote, and the bosses the Starving One and Vorhollow.
- Fixes found on the way: a Graveyard creature with nothing drawn on it rebuilt its look every frame; the Wickbeetle's,
  Lumenhorn's and Alicanto's lights sat metres off their bodies; the hounds' drawn eyes floated off the new heads.
- Still on their old bodies: the humanoid bosses (Mixamo), the Puffball and Glowgrub, the Riftmaw, Nullwing and
  Mother of Rifts.

### Creatures: bodies of their own, the Crystal caves (11-30)

- **Nine Crystal creatures have their own bodies**: the Prismback (a lizard under a violet crystal sail), the Lumenhorn
  (an elk with palmate crystal antlers, its rider light kept), the Gemsniffer, the Geodemite (an ant with a violet
  honeypot abdomen), the Druseback (an isopod grown with crystal spines), the Chimecrab (a crab in its geode), the
  Echobat (a pale long-eared bat with lilac wings) and the Alicanto (a silver bird with fanned wings).
- **Bosses**: the Geode Tyrant is a Prismback grown huge, its breakable geode rows still on its back; the Echo Warden
  is a bronze heron construct wearing its tuning fork. The Spindleglass (its breakable glass legs), the Mirrored Twins
  and Lyrathis keep their old bodies for now.

### Creatures: bodies of their own, the Swamp (11-30)

- **The Swamp's creatures have their own bodies now**: the Murkjaw (a false gharial, teeth splayed outside its shut
  jaws, blood-red moss on its back plates) and its young, the Gorgeleech (a glossy ringed leech), the Hexcrow (a rook
  with a bone-white face and a ragged white crest, and real wings that open when it takes off), the horned Bogstalker,
  the Mirestrider (a slate-blue stilt bird with a shoebill's bill), the red-sweating Mudhulk, the tusked Bogsnout, the
  Lanterntoad, the Reedfowl and the Slimeshell (a banded snail that glides with its shell riding level).
- **The bosses on them**: Mother Maw is a Murkjaw grown huge (her arrows, bone hook and duckweed mat on her own back),
  the Bloat a Gorgeleech gorged fat (its veins on its flanks, the stolen blood glowing through), Vharra's brood and the
  latch leeches small red Gorgeleeches, and the Hex-Warden has her own body (crow-skull mask, feather cloak and wings).
  Vharra keeps her old body for now.

### Creatures: bodies of their own, the Ancient forest (11-29)

- **Every Forest creature has its own body now** (they wore other creatures' meshes with painted-on colour and bolted-on
  horns and plates): the Mossmaul with its mossy hump and hooked claws, the sabre-toothed Thornlynx, the Rootcoil (a
  12 m bark-scaled python with moss saddles), the Bramblewasp and Hiveback, the Elderelk under its ivy-hung antler
  crown, the bark-humped Burlbeast, the Truffler, the curly-fleeced Fernsheep, the spotted Dappledoe and the
  Glimmerfinch. Made the same way as the Volcanic and Tundra creatures (concept pictures, a 3D model, a rig, walking,
  running and attack clips).
- **The Forest's bosses** stand on those bodies: the Bramblequeen is a giant Bramblewasp, the Grey Matron an old
  Thornlynx (her torn ear still added), and the Hornwarden an Elderelk bull with his own breakable crown.

### Round island: the journal map and loose ends (11-28)

- **The map shows the round island:** the journal's map and the death screen's wake map drew the Old Island's
  picture on the round island. It has its own now, drawn from its ground (each land in its own colours, shaded relief,
  contours, the lake, the rivers and the Swamp's water), and the explored-map fog lines up with it.
- **Quest map marks** (the places a master shows you) point at the round island's places, not where they were on the
  Old Island.
- **Every cave is on the map:** only the Volcanic's and the Tundra's six were; all 31 with a way in from the surface are.
  The Wasteland's camps have names (they were "camp").
- **The Haboob Wall no longer hangs over the horizon as orange domes** from the meadow and Hearthmoot: seen from
  outside the Desert it thins out past 1 km and is gone by 1.8 (from inside, 4 and 5.5 km).
- **A new loading screen:** the lake at golden hour with the round island's peaks behind it (it was the Old Island's
  tundra).
- **The main menu is on the round island:** the game starts on it, the menu looking over the lake to the volcano, the
  Ember spires and Hearthmoot's walls (it was the Old Island's tundra shore). Leaving a world comes back to it, and a
  package cooks both maps.
- **Fixed: a crash loading a world** (hosting one or playing one alone, either map): about one load in two crashed the
  graphics driver in its first frames, drawing the world while its assets were still coming in. The world isn't drawn
  for its first 2 seconds and 20 frames, behind the loading cover.
- **The Ocean shore cleaned up and lighter:** its tamarisk scrub is drawn as the dressing's instanced salt scrub (each of
  its 1,783 bushes was its own generated mesh: 1.8 million vertices, a third of the Ocean's mesh memory, and they read
  as lollipops). The stand-ins kept for generated meshes that might be missing, builders and helpers nothing calls, and
  data nothing reads are gone (344 lines), with two unused meshes.
- **The Ocean's corals are made shapes:** staghorn thickets, brain corals with meandering ridges, scalloped table
  corals on a stalk, knobbly pillars, lattice sea fans and finger coral, darker and sand-stained at the foot, paler at
  the tips (they were plain tubes and discs). They cost a fifth of the memory they did (the Ocean's code meshes 276 MB
  -> 55 MB) and draw no slower.
- **Fixed: the Sun & sand path's numbers in tuning.json were never read** (they sat inside the tide's block since 11-15;
  the game used its built-in values, the same numbers, so nothing changes in play).
- **The Ocean's shrines** have the tide's wrack, shells and driftwood at their foot (they had the volcano's sulfur crust,
  drawn in the Ocean's sea-green as cyan tiles).

### Round island: the Ocean shore (11-28, first stage)

The last land above ground on the round island: the Old Island's Ocean & reefs moved into its wedge between the Swamp
and the Graveyard with everything in it, its sea too. Its creatures stay off until the creatures pass.
- **The land:** the Spine's ridge across the wedge (scaled to meet the Graveyard's Spine face, easing down toward the
  Swamp), the Salt Terraces with the Pound and the salt pans, the Blowhole Shelf and the White Strand at the coast, the
  Mangrove Mouth beside the Swamp's delta. Behind the Spine, the Saltgate Vale falls to the meadow.
- **The lake's stream** runs down the Vale and through Saltgate, cut down into a water gap in the Spine, and out by the
  Gate Inlet to the sea; the Ocean's road climbs beside it.
- **The sea:** the kelp forest, the reef crest and its lagoons, the slope, the Blue Wall and the abyss to 90 m, with the
  Drowned Hall under the reef, the Kelp Cathedral, the Whale Fall, Lazarus Deep and Siren's Hollow. The tide rises and
  falls over it and the King Tide comes in from the reef.
- **Its five shrines, Hae-won at her stilt house, and its camps:** Tide players wake on its coast.
- **The reef bay's four islets are gone:** they stood on the Ocean's own reef crest (the Drowned Hall under one); the
  reef's stacks and its lighthouse stand across the bay's mouth.
- **Diving deep works:** the water goes all the way down to the abyss's floor, and a diver deeper than 50 m is no
  longer lifted back up as if fallen out of the world. Underwater sight is right off every coast (east of 3.5 km it
  was the deep sea's 12 m).
- **Fixed:** Necromancy and Void players wake at their own land's camps (they woke at Hearthmoot); Siren's Hollow's rock
  islands stood 44 m tall at a hundred times their spots (on the Old Island too); the Pound's wall had end caps roofing
  its lagoon and its walkway's paving and parapets turned crosswise.
- **Looked over and fixed (round 1):**
  - Under water, the colour and fog follow the camera, not the survivor: a camera just under the surface looked out of
    clear air, one just over it through blue.
  - The sea reaches the high tide's line on the flat beaches (it ended there in 4 m steps).
  - The coast road and the island road over the sand are a pale trodden track (they were a dark band across the White
    Strand); the rock pools are wet dark hollows (they were teal paint); the old ground's straight surface lines wander.
  - The Spine's rocks stand on its ground (they floated up to 100 m over it); the Sluiceway Bridge spans its channel,
    its deck level with the banks (it stood 30 m off, over dry ground, on the Old Island too).
  - The Ocean road's first stretch runs on the bank, not through the Gate Inlet's water.
- **The evening's cost:** at sundown the low sun drew the round island's thousands of ground pieces into the shadows
  over the whole sea floor in view (over the reef 25 ms a frame, everywhere else about 10). Small far shapes are left out
  of the shadows now: 8 ms over the reef, 6.5 elsewhere, and the ridges' and houses' shadows look the same.
- **A walk and dive test** (Tools/octest.ps1): the Ocean road from the middle camp to the crossroads, into the Saltkin
  Mine, up the Pound's stair, dives to the Kelp Cathedral and the Whale Fall, and the frame rate at the camp and over
  the reef.
- **Looked over and fixed (round 2):**
  - **The Ocean's five caves are real caves in the ground**, like every other land's: the Saltkin Mine driven into the
    Spine's hillside behind a timbered portal (its rails curving out to a spoil heap, a tipped cart), the Pearl Cave
    under a reef mound, the Blowhole Grotto under the shelf with the Spouting Horn's vent up out of its hall, Siren's
    Hollow half drowned in its headland (its lagoon inside at the sea's level, a ledge round its walls, its sea way in
    from the deep side), and Lazarus Deep in the Blue Wall. Their rock is bedded cream-grey limestone, wet and dark under
    the sea with a band of weed where the tide works; the sea stands in them and rises and falls with the tide; coral
    and sponge grow where other caves hang drips. The Saltkin Mine is crusted with salt, and Lazarus Deep is dark.
  - The Drowned Hall moves as one piece: the Bell Tower stands over its stairwell again (it stood 32 m off), and its
    ways in open into it (the Bell Tower's stair, the Low Gate's trench, the Sluice door's shaft).
  - **The stacks** are jointed limestone: blocky beds, clefts, a notch on the sea side, guano and a tide band, turf on
    their broken tops, fallen blocks round their feet. The Beacon's stair runs in a groove cut into its rock, and the
    offshore stacks vary from 6 to 24 m.
  - **The Pound** is pale ashlar on a battered plinth: buttresses, merlons, drain spouts, its lagoon face wet and weedy,
    five stretches broken down. The Long Dyke's stumps are the same ashlar, every third one broken and taller.
  - **The Drowned Hall's rooms** have coursed walls, pilasters, cornices and ribbed vaults. The flooded rooms are darker
    and greener, with weed, barnacles, silt and fallen columns. The Air Dome holds still water. The Bell Tower is rebuilt
    with quoins, belfry arches, pinnacles and a stepped spire.
- **Looked over and fixed (round 3):**
  - **The Ocean's caves have their own dressing** (they had the Volcanic's): sea glow coming up through the water in
    the flooded chambers (Lazarus Deep's a faint cold blue), with glinting things on the floor; tide pools in the dry
    chambers' hollows; no stalactites over the water. The Saltkin Mine has its miners' lanterns on chains and posts in
    every chamber and along the drift, with halite crusting the rock round them.
  - **The caves' ores lie on their floors** at their spots, with rock salt in the Saltkin Mine (a grey boss crusted with
    halite, not the dark ore lump) and oysters in the Pearl Cave. The Pearl Cave's culvert to the Drowned Hall is gone:
    on the round island the two lie 450 m apart.
  - **The Gullery stands on a sea cliff**: a headland raised behind it on the nearest real shore, its foot in the sea
    (it stood alone on the shelf's flat turf). Its whitewash is in the rock's own colours, its nests fewer and ragged.
  - **The stacks** carry their own colours: beds, darker joints, the tide's wet, a weed and barnacle band, lichen,
    guano streaks under their ledges; dark weedy blocks at their feet. Siren's islands are dark wet rock.
  - The Spouting Horn throws a column of spray, not a ball. The shore waves' foam is a narrow edge, not a lace over the
    flats and a grid over the far sea. The kelp's fronds stop at the surface and lie along it.
  - The Pound's outer stair stands on a coursed wall; its sluices are real openings through the wall, one burst and
    choked; its broken stretches have lost their parapet and walkway. The Long Dyke's head is a broken stump.
  - The Air Dome's water lies still; the Archive has pigeonhole racks of charts and tablets; the Sluice Works' wheels
    have hubs, rims, spokes and teeth turned the right way.
  - The Saltgate Vale plays the Salt Terraces' music (it played the reef's); bubbles rise from a diver's mouth; the
    water under the other seas goes down to 52 m (it stopped at 15).
- **Looked over and fixed (round 4):**
  - **No more pale ice-blue round things just under the sea** (the stacks' feet, the Bell Tower's rock, the Long Dyke):
    the sea's shallow colour lay over them. The shallows are darker and clearer now, so the sand and rock under them
    show through; beaches keep their teal.
  - **The Blowhole Grotto's water is no longer black:** the Spouting Horn's shaft made it a skylit cave, whose beam fog
    is lit only by lights. Under water the sea's own murk now fills it.
  - **The Gullery stands on a narrow promontory** with rocky sides, not in a broad dark mound; its whitewash is six
    colonies' patches and streaks, not a white line along every ledge. **Siren's Hollow's headland** is a cliffed,
    bedded rock, not a smooth dome.
  - The Drowned Hall's passages are laid stone with arched doorways (they were pale faceted placeholder tubes). The
    Saltkin Mine's salt crystals are small and grey-pink, set in the rock (they were white boxes), its lamps brighter.
  - The kelp reads as dark olive-brown masses under the surface, not poles with flags; the man o' war fleet's tentacles
    curl. The barnacle clumps on the flats are dark wet rock with barnacles, not white discs.
  - The Long Dyke's sunken courses are laid true along its wall and dark with weed (a stair-stepped pale band showed
    through the water). The Pearl Cave's water no longer lies over the open sea outside its mouth.
- **The Ocean's places made real (rounds 5-6):** every place on the shore and under the sea was still the Old Island's kit
  of boxes, discs and cylinders. Now:
  - **The Saltkin towns:** the Upper Town's terraced rows and the village are rubble-stone houses in ochre and coral
    limestone with shell-tile or slab roofs, chimneys, shutters, yards, net and fish racks; the village lived in again,
    with smoke, sailcloth patches and market stalls round a well. Below the Tsunami Line only wall stubs and a wrecked
    boat are left.
  - **The Harpooners' Hall** is a buttressed longhouse with a whale-jaw door; **the Gate of Shells** a towered gatehouse
    in shell-crusted walls; **the Sunwatch Mirrors** bronze mirrors on carved stands along a paved way, sun discs on poles;
    **the Tide Clock** a carved tide gauge in a basin that fills and drains with the real tide; **the Driftwood Chapel** a
    vault of whale ribs; **the Whalebone Arch** a pair of real jawbones in cairns; the salt pans, the kelp pits (one
    still burning), the Shipwright's Slip (now on the Gate Inlet's shore), Turtle Beach and the Mangrove Mouth (now a
    tidal mud flat) and the small places along the coast.
  - **The fallen Colossus** is a 40 m sandstone figure lying face down in the lagoon, chained, its carved face turned up
    (it was an inflatable-looking toy with a striped ball for a head).
  - **Under the sea:** giant kelp with bladders and a canopy, swaying (the Kelp Cathedral a forest of columns); giant
    clams in clusters; a whale's skeleton on the bottom; the Colossus's hand; dressed mooring stones; the Impaled Ship a
    clinker-built wreck run onto the rocks, the Sunwatch Barque's keel and frames in the silt; the Sunken Market's laid
    flags, stalls and a fountain with a carved fish.
  - Real mangroves with prop roots, only where the tide reaches; Hae-won's stilt house of driftwood boards and thatch;
    the stacks' fallen blocks in their own stone; dry-stone terrace walls that follow the ground (the ones running
    downhill stepped like white dominoes and are gone).

### Round island: the Graveyard and the Corrupted wasteland (11-27)

The next two lands on the round island, between the Ocean and the Volcanic, each the Old Island's own land moved into
its wedge with everything in it; their creatures stay off until the creatures pass.
- **The Graveyard:** the Grave Fields' burial mounds by the sea, the Mausoleum Rows, the Bone Pits and Chapel Heights,
  with the Spine's west face standing at its back (the Lantern Stair cut up it, Rootgrave's pass through it, the Bone
  Giant lying in the pass); past the crest the Downs fall in chalk spurs to the meadow. The catacombs lie under it as they
  did, their crypt mouths and shafts open in the ground. Its road climbs the old Funeral Road past the Chapel of Nhal
  and goes through Rootgrave's pass.
- **The Corrupted wasteland:** the Withered Forest beside the Graveyard, the Grey Strand along the sea, the Quire, the
  Rift Fields with the Great Rift (a round hole, the Unmade Place hanging in it), the Glass Sea, the Gauntlet Road; past
  the Spine's crest its grey foot falls to the meadow. Its four caves run underground.
- **Their shrines and path masters:** Morwen at the Lychgate Chapel and Maren at the Quiet Rift.
- **Looked over from 81 spots and fixed:**
  - **Ground:**
    - The Spine's face and Rootgrave were stretched walls; they're eased into slopes now, then given rock: jagged edges, broken ledges, spurs and gullies.
    - The Downs' tops are rounded chalk domes (they were sharp cones).
    - Rootgrave's pass is carved to the road's grade.
    - The Ash-cast Cage, the Hollow Fort and the Root-split Tombs stand on level shelves (the Tombs' set into its slope as a terrace).
    - The road up Rootgrave's cleft no longer has a levee along its downhill edge.
    - The Grey Strand's shingle blends into its sand (its patches had hard, stepped edges that read as shadows by the Black Beacon).
    - The Wasteland's flats are grey crust, char and ash in drifts (it was one tan from shore to rift, with sand-pale blotches).
  - **The Graveyard's places:**
    - The Chapel of Nhal is a roofless ruin with moulded vault ribs, set in a walled churchyard of graves, tombs and yews.
    - The Great Yew is a hollow giant, split open, its fallen limb on crutches, inside a ring wall.
    - Churchyard yews are dense and near-black, leafy all the way into the crown.
    - The chalk stream runs to the sea, with water at the Ford of Washing and in the Lantern Pond.
    - The Lantern Stair is a stone stair laid up the slope.
    - The Bone Giant lies sunk into the pass among its offerings.
    - Grave clusters and paths surround the hand sites.
    - Lamps make the chapel and the lychgate read by night.
  - **The Wasteland's places:**
    - Built from carved meshes: the Throat's bent horn, the Colossus, the Broken Knee's femur, the viaduct's piers and arches, the Ash Cage's crystal bars, the Glass Sea's fused plates, and stone laid wall by wall.
    - The camps are beached hulls.
    - The Great Rift's walls are lined in strata, with its stair cut into them and the Beacon's beam by night.
  - **The catacombs:**
    - Their air is their own: near-black and thin, with no daylight or ground mist in it (the deep rooms were flat grey-lilac boxes in the land's haze).
    - Candles to see by: two corners lit in every room; candle stands by the skull walls and round the Starfall meteorite; lanterns over the sorting tables and at the quarry face; candles down the bone river's banks and in the cisterns' halls.
    - The Starfall Pit's shaft rises 15 m to its plug, with boulders jammed under it. The meteorite is a heaved black mass with the floor broken round it and star iron glinting.
    - No more lines of light through the walls, along their feet, round the shafts or at the gallery bends.
    - Every gallery meets its room's floor, the Chandelier Hall's included.
    - Every kit room opens off its gallery through a door with a lintel and threshold stones. 33 of the 72 were walled off or stood askew.
    - Niche walls are rows of dark niches with a shelf for the bones (they were black blocks jutting out of the wall), and none stand across a door.
    - Doors are square-headed where a gallery meets a room, with no vault stones showing in their corners and no stone shelf over the Chandelier Hall's doors.
    - The floor at a gallery's turn is no longer a round landing over the stairs. Where a long stair met a sharp turn, the turn is on the level.
    - The Watchers' Vault's shrine keeps its standing stones in the room, where they used to stand on the grass 40 m above. Its runes are dimmed underground.
    - The Graveyard's shrines have guttered candles round the dais instead of the volcano's sulfur crust.
  - **Play:** both roads walk clear end to end (the churchyard wall and a seeded kit place stood in them); the crypt M1 has a floor round its stairwell; the Rift's void takes a body only in the rift.
  - **Their camps start their paths:** Necromancy and Void players wake at their land's camps, which have their safe zones and starter stations (they woke at Hearthmoot).
  - **Memory:** the catacombs' skulls and bones are a quarter of the geometry they were (the ossuary's walls hold thousands), and every land's rounded shapes drop their hidden end caps: the generated meshes went from 3.2 GB to 2.4 GB, the game's memory from 22.2 to about 20.9 GB.
  - **Dev:** `wr.MeshMem` logs what the generated meshes hold by actor; `-wrscenerycost` logs each Graveyard place's cost; `WRCmd tp x y z` drops you from a height (into a room under the ground).
  - **Cleanup:** dead code is out of both lands' code and generators: unused helpers and parameters, map-file mends the generator made redundant, and copied helpers shared. The generated ground, places and dressing are byte-identical, apart from four data keys nothing read.

### Round island: the Storm peaks and the Desert (11-26)

The next two lands on the round island (Raven: "keep going", the standing plan: two above-ground lands at a time, all the
way through, creatures last): the Storm peaks and the Desert, the north between the Volcanic and the Forest, each the
Old Island's own land moved into its wedge with everything in it; their creatures stay off until the creatures pass.
- **The Storm peaks:** the Crown 1,120 m over the island (the Spire's horn, Kharvox's nest on top), the Wind Passes'
  grass by the sea, the Cliff Paths' slate, the Rope Bridges' gorges and needles, the Struck Crags' granite and the Glass
  Scar, the Hanging Monastery up the Crown's face, the Bell Rod on its headland; the Crown's Foot falls in spurs to the
  meadow. Its road climbs round the gorges' heads into Stormgut and down to the crossroads (the Bridge of Nine Spans
  still hangs broken, its secret below). Its steep faces are rock, its pines wind-bent and green.
- **The Desert:** the Wreck Strand's salt flats and ships, the Erg and the Mother Dune, the White Pan cracked into its
  crust round Ahrumet's gnomon, the Sevenfold Wells, the Red Canyons and the Needles, the Haboob Wall a standing wall of
  dust along the Forest's border, the Reg's stony plain down to the meadow; the Hourhold buried under the dune with its
  three ways in.
- **Seven caves underground:** the Halite Cave, the Copper Adit and the Thundergorge Grotto in granite; the Nitre Caves,
  the Qanat, Ssarrok's Hollow and the Sieve Throats in red sandstone.
- **Their camps, shrines and path masters:** three camps each on their coasts, the eleven shrines, Vesna at Strikerock's
  split and Amastan at the Broken Sun Gate.
- **Lightning works on the round island** (the Lightning path's bolts and the storms' strikes): the Storm peaks are live
  there now.
- **Looked over from 104 spots and fixed:** the Storm's cliffs, gorges and needles in rock of their own, jagged, ledged
  and gullied (they were smooth grey putty, and the rock panels laid over them read as stacked boxes, so they're gone);
  its granite grey, not snow-white, in the gorges; Strikerock a granite tor split by its notch, the glass down its faces;
  the Thunderstone Arch a natural arch of jointed granite; the rust pools and the Hanging Monastery's cells on level
  ledges; the Copperfall's water one sheet (it fell as coloured streaks); the Volcanic's steam field no longer painted
  over the Storm's slopes by the Neck road. The Desert sand-coloured where it was olive grassland, the Red Canyons in
  layered sandstone, its sand banks no steeper than sand stands, the Hands Wall and the Kite Cliffs on their cliffs
  again, its canyon rock no longer drawn as brick, the Glass Canyon's glass and the Nitre Canyon's crusts on their walls,
  the Salt Cathedral a salt dome worn into arches, the Haboob Wall standing on the ground with a billowing top (from afar
  it floated as a band in the sky).
- **Looked over again and fixed:** the Hands Wall and the Kite Cliffs on sandstone faces (they were red boxes); salt
  crusts, quicksand and the rust and verdigris pools in the ground itself, on any slope (they were flat discs); sand
  drifted against wrecks, towers and caravans as mounds, not discs; the Salt Cathedral salt-white, the sunken greenhouse
  a dark glass dome; the Glass Canyon's walls fused to glass, its glass broken; the Hourhold's ways go down a stair
  under a paved forecourt (the Jaw's ran on near the surface in a trench 150 m long); the Copperfall's water down its
  slot; the Storm's boulders, arch and the Halite Cave's salt no longer black; its limewashed cells, its fort and the
  Warden Door weathered (they read as white boxes and a yellow board); the Last Stair over the summit's rim through a
  saddle (it was a sheer slot); the gullies on its faces irregular (a pleated curtain); scrub, boulders and broken
  granite over its high ground, tufts and gravel between the Erg's dunes.
- **Last fixes and the memory pass:** the Copperfall arena's copper seams lie in the rock (they hung across its slot as
  dashed coloured lines, and their boss glow showed at rest); the Kite Cliffs' face meets the slope under it, no red
  panels on it; the Copper Drift's malachite bands on a rock face; the Neck road's ash, the fulgurite glass and the
  kill scene's blood in the ground, not discs; the Warden Door old dark bronze; the Glass Canyon dull glass, not a
  white sheen; no snow under the rust pools; the Haboob Wall's dust darkens at night (it stood tan against the night
  sky). The Desert's palms, thorn trees, saltbush and prickly pear are drawn instanced (6.3 million unique vertices
  down to 1.05 million): the game uses about 1.4 GB less memory, the same look. Frame times 8.7-9.0 ms on both lands.

### Round island: the Ancient forest and the Swamp, finished (11-25)

The forest and the swamp surveyed from many spots, day and night, and fixed round after round until nothing rough was
left (Raven: "Keep fixing everything you find until we can move onto the next biome", then "keep going until its
done"); then the dead code out and the two lands made as light and fast as the first slices. Their creatures stay off
until the creatures pass with Raven.
- **Waterfalls and rock:** the Great Falls and the Weeping Wall's falls drawn as streaming water (the swamp's rust-red);
  the forest's steep ground grown as rock walls like the Tundra's ice, dark basalt in the Great Falls' bowl.
- **The swamp's trees and ground:** bald cypress, mangrove and dead cypress on scanned trees in the swamp's own leaves
  and bark (they were parasol shapes); a third of the swamp under water, duckweed in the still pools, reeds and sedge,
  the carr a wet wood; its water no longer a grey checkerboard. The landmark cypresses reworked: heavy trunks with
  flared roots, spreading limbs forking into feathery tiers hung with moss; the dead ones bare, broken-topped, twigged.
  The causeways' edges bundles of bound reed, not rows of tan boxes.
- **The Hollow Root underground:** its fourteen rooms and two ways one walkable network under the forest, the Heart
  Root open on its clearing by a shaft of daylight.
- **The Sinkroot:** a hole 22 m across where the roots tore the ground apart, a ledge spiralling down its wall to the
  floor 26 m below, the cave off it, and the squeeze from it up into the Hollow Root's Iron Seam.
- **The forest giants:** up close their crowns are heaps of scanned leaves over their branches, past 110 m their own
  green crowns hold the skyline; bark and leaves toned to the scans.
- **The forest floor and roads:** the fallen leaves no longer mirror the sky (they lay as blue-black blobs in the
  shade); the roads as wide as they are, packed earth under leaves (they were pale bands three times their width).
- **The Paper Hollow:** a hanging wasps' nest round its dead oak, banded in a load of grey-tan paper at a time (it was a
  dark checkered drum).
- **The forest's streams** run in beds of their own, their banks sloping up to the ground (they lay as sheets of water
  on the grass, or under it: the Otter Steps' 17 m under their bank); the Otter Steps' falls in their stream, the
  lower Alder in a gorge below the Great Falls. The Drowned Root's pool sits in its room.
- **The swamp from afar** reads as pools, mudflats and red bleedwater (it was rows of stripes, then a grid of panels:
  its squeezed coast's ground, its water's ripples and edges, each fixed); still, murky water; reed beds along every
  water's edge; tussock sedge over the hummocks; wet peat, not a mown lawn.
- **Light under the trees:** the forest floor and its roads read as earth, not pale sand (the eye no longer opens up as
  far under the canopy); the Sinkroot lit as open ground, its great roots grown, not rails.
- **The Walking House** stands on legs as thick as a hen's drumsticks; the camps sit in their land, not on a lawn.
- **Lighter and faster:** memory back to 12.6 GB in the forest (it was 14.3: the forest's rock walls on its cliffs only);
  the old growth 12.9 ms a frame (was 16.2) and Hearthmoot 9.9 (10.4) with the sun's shadows a little softer on Epic.
- **The Great Falls' pool:** a jagged blade of old ground beside it (one sample wide, up to 35 m high, drawn as a
  streaked wall) gone, and the needles like it across both lands taken down.
- **Every site looked at:** the ringfort's hedge is leaves, not a green box wall on posts; Herne's Ford on the Alder (its
  shallows lay as a sheet of water on the grass 71 m off); no frost on the ferns by the Desert; moss a muted green on
  logs, roofs and stones (it read as lime boards); the badgers' spoil heaps dug earth, not beach sand; the old mill
  leat's banks and other narrow ridges (diagonal ones too) no longer stand as pyramids; the Wasp Ravine's shelves rest
  on their boulders and its nests hang from boughs and snags (they floated 12-15 m up, glued to overhangs that aren't
  there); the nurse log's saplings in scanned leaf, the fallen giants' moss in patches; the giants' far crowns olive,
  not lime; the Weeping Wall's falls without the red boards that stood off the cliff beside them.
- **The last rough edges (11-26):** the Weeping Wall stands as a rock cliff where four of its falls come down (it was a
  grass slope); the boss arenas' giant oaks and the forest's lone giants crowned in scanned leaves near you; every
  code-built trunk (giants, the strangler arch, the bell tree, house trees, the Grovekin hall's oaks) in the scanned
  trees' bark with its relief (they read as smooth plastic tubes), no seam down the wood; Grovekin hut roofs grown over
  with moss, the long hall's roof the trees' own leaves; the doubled mist at the Great Falls gone (it whited out the
  Alder Grotto's way in); the far giants' crowns a deeper green. The swamp's water drawn as one surface a kind with
  edges that wander between its cells (it was 8 m squares: stair-stepped edges, a grid of repeating texture, thin
  lines across the water); the Salt Lick's crust, the Frozen Bog's ice and the rookery's droppings in the ground itself
  (they were paper sheets, white discs and paving); the bog iron's rust and the bloodmoss hummocks darker; the bone
  paving the colour of the mud it's set in.
- **No more graphics-card crash looking over the swamp** from a height: the sun's shadows keep the ordinary meshes out
  of their far pages (the shadows' culling faulted; 53 views in a row ran clean).
- **Dead code out** (an inventory of everything the two slices left unused): members, colours, a tuning key read
  twice, keys no code reads, unused script fields; the generators' output byte for byte the same.
- **The swamp's places looked at too:** the Weeping Wall's five falls show (their sheets were buried in the slope, 20 m
  between points, and the pack's curtain faded out against it): river water running down a ribbon along the slope;
  the Bloodmoss Dome's sphagnum is garnet in the ground itself (it was red plastic discs); the bone causeways and the
  Throat Stair paved in old bone with mud in the joints (white planks with gaps read as a road crossing); the
  rookery's droppings, the salt lick's crust and the frozen bog's ice muted (white discs and sheets of paper); the
  duckweed olive, not lime.
- **Roofs the right way up:** Alderhaven's cottages and meeting hall, the farmstead and the field ruin's byre had every
  roof slope standing up from its eaves in a V; they meet at the ridge now.
- **Trees, not toys:** the sites' own trees (the trail trees on every road, the hanging oak, the orchard's apple trees,
  the kill sites' and the hedges' trees) wear scanned leaves like the rest of the forest (they were the tree kit's
  bright low-poly leaves and leaf balls); the snowy pines along the Desert's border are alders.
- **Streams:** the old mill's leat (laid by the map over a hill, its water climbing 25 m to the mill) is gone, the mill
  dry; a stream's water runs into its banks at its ends (it stopped square in mid-bed) and its banks have a lip where
  the ground fell under the water; a stream high at both ends runs down to its lowest point from each.
- **The Hollow Root:** its roots grown along curves, fluted and tapering to points (they were straight 8-sided pipes
  with flat ends); its lamps a dim foxfire light on bark, the foxfire's threads faint; the Iron Seam's fall dark rock.
- **The caves walk through:** the Sinkroot's squeeze as roomy as the other caves' (it pinched to 1.7 m, under a
  survivor's height); the Iron Seam's fallen wall at its far end, its iron no longer fencing the squeeze off; the Great
  Falls' basalt columns kept out of the Alder Grotto's way in.
- **A test for the two lands** (Tools/wildtest.ps1): down the Sinkroot, through the squeeze into the Hollow Root, into
  the Alder Grotto, along the swamp's causeways, and the frame rate in both; a walk that sticks logs what stopped it.

### Round island: the Ancient forest and the Swamp, first stage (11-25)

Raven: "start on any 2 slices that are above ground do them all the way through the same way we did the first couple
... Leave the creatures for after". The two lands either side of the Tundra, so the whole east side is built. Not
finished yet: their look rounds come next (the Swamp's trees, water and props, the forest's giants and thorn brakes,
the Great Falls' water, the Hollow Root and the Sinkroot underground). Their creatures stay off until the creatures
pass (tuning roundIsland.landCreatures).
- **Both lands on the island:** the old continent's forest and swamp mapped into their wedges (every place keeps its
  place among its own landforms), the forest's own ground (its big rise halved, its hills, rivers and ravine kept),
  the swamp's made again from its old zones and water (hummocks, domes, bone mounds, pools, causeways), the Wood
  Pasture and the Willow Carr new between them and the meadow. Along the Tundra the swamp ends at the **Weeping Wall**,
  a scarp with the old land's five rust-red falls on it.
- **Their content and dressing:** both lands' own data files for the round island (sites, villages, shrines, rivers,
  boardwalks, the Coven, routes, nodes, events), their trees, ferns, reeds and ground layer, and the forest's and the
  swamp's systems running on the round island from those files.
- **The Great Falls:** 35 m off a basalt scarp into a round plunge pool cut back into the plateau, the Alder ending on
  the lip and leaving the pool down an outlet (it had been a 9 m step down a ramp). The fishing platform and the Falls
  Shrine stand in its pool.
- **Eight caves that go into the ground:** the forest's four (earth and sandstone, roots hanging through the roof,
  foxfire glowing on rotten roots) and the swamp's four (wet karst limestone, dripstone, black water in the halls).
  The Alder Grotto opens beside the Great Falls' curtain; the Gullet beside the Weeping Wall's third fall; the Eel
  Hole's hall floods with the tide; the Peat Cellar's pocket is sealed behind its wall of cut peat; the Badger Sett has
  its spoil heaps of yellow sand. No swamp mist inside the caves.
- **The forest from far off:** its trees are drawn to about 650 m, so from the meadow, the sea and the peaks it was
  open grass. A canopy over the very trees' crowns now stands in past their reach, fading in with distance.

### Round island: the first two slices cleaned up and made faster (11-24)

Raven: "If you think these 2 slices are perfect then clean up any dead code and optimize what's there and once
that's good we'll move on". Measured in the editor's game at 1600x900, Epic, frame rate uncapped.
- **Faster everywhere on the island, most in the city:** Lumen re-captured an eighth of its lighting cache's cards
  every frame in case their materials changed, and with the island's hundred thousand instanced pieces (the city's
  blocks, the dressing) that took 5-7 ms of the graphics card's time a frame. It now captures each card when it
  comes into view and keeps it (lighting is still worked out every frame; only a material changing, wet ground in
  rain, isn't caught up). A joined player in the city: 16.4 -> 10.0 ms a frame (61 -> 100 fps); on the meadow 12.3 ->
  9.7 ms. Pictures before and after are the same (under 1.4 / 255 apart).
- **The city's people cost a third of what they did on the host:** each of the hundred people was a whole survivor:
  two cameras, a camera boom testing for walls every frame, the breath-under-water check, and every piece of the body
  (head, clothes, hair, brows, lashes, empty outfit slots) updating every frame even far off, where the body itself
  only moves a few times a second. People now drop the cameras, the boom and the breath check, their pieces keep the
  body's own pace and the empty ones don't update at all, and someone standing still moves four times a second.
  Playing alone (the host runs the people too): 17.7 -> 10.1 ms a frame in the city (2,219 -> 460 things updating each
  frame), 15.3 -> 9.9 ms on the meadow.
- **Walkers far off walk at their pace on the host:** away from you a walker took its step toward the next point a
  few times a second but moved every frame, so it had the step one frame in several and crept. Now its movement keeps
  the same pace as its steps: all 32 walkers covered 11-15 m in 10 s, near or 260 m off.
- **0.8 GB less memory:** a cave or ice wall mesh with both its rock and the ground's skin handed each part every
  vertex of the other as well, held twice over and twice in its collision; each part now has only its own (3.6
  million vertices: 12.7 -> 11.9 GB on a client, 13.4 -> 12.6 GB on the host).
- **Dead code out:** the Volcanic's rock walls (off since they cost 12 GB), the old ice-face panel pass, the lake's
  look-tuning command, functions and fields nothing called, a deprecated engine call (the build's one warning), unused
  helpers in the ground, dressing and city scripts. The data the scripts write came out the same, byte for byte (the
  city's file one unused colour shorter). `wr.FarActors` takes a class filter.
- Tried and left out: drawing the ground's and the caves' meshes on the renderer's static path (no difference: the
  graphics card, not the render thread, sets the pace), switching off the people's hair simulation (no difference).
- Checked: round-island tests 0 failed (the test's city 17.0 -> 11.4 ms, meadow 10.7 -> 8.5 ms at its 120 fps cap);
  Tundra cave walks 131 of 132 (as before), the maze's walks all arrive; people close up with their faces, hair and
  clothes.

### Round island: the look pass, thirteenth round: the Tundra finished, the Volcanic's cliffs and ground (11-24)

Raven: "Keep fixing everything you find until we can move onto the next biome". A fresh survey of the Tundra (35
spots) and the Volcanic (34), and everything they turned up.
- **Ice cliffs grow out of the land:** the ice shelves', the glacier's, the cirque's and the ice cap's faces were panels
  of fluted ice stood along them. From the air they read as rows of striped slabs, on the cirque's terraces like
  radiators, a lone one on a big wall like a door. Now the steep ice itself grows out of the land, built the way the
  caves' mouths are (WRLandCaves): each face stands a metre or two proud of the ground in fluted ice, ribs top to
  bottom, set back in steps, snow on its ledges, the glacier's strata faint in it and bluer down the runnels; its top
  and foot roll back into the snow. The panels are gone.
- **The Crevasse Maze is cut into the glacier:** rows of ice stood on a plane fitted to the slope, and from the air
  the field was a raised slab whose edge stepped along the ground. The five crevasses are now cut into the glacier
  itself (4.4 m wide, 4.5 m deep, ice walls, snow over their lips, their floors climbing out at both ends); the ice
  between them is the ground. Bridges, the safe line's poles and the snow bridges' drop work as before. A bot crossed
  the safe line over all five and walked a crevasse's floor out of both ends.
- **Frozen lakes are black ice:** the lakes (and the Thaw's ponds) were matte grey, concrete. They're now clear ice:
  dark and glossy, mirroring the sky and the shore, white cracks and bubbles in it. Skaldrith's cirque floor is
  polished blue ice the same way.
- **The Hollow Ice's hairlines:** two dark hairlines ran across the snow in front of its mouth, where the land's cut
  edge stood over the cave's floor. The land now hangs a short skirt round every cut, and the cave's skin reaches
  under the land's edge.
- **Seracs:** slim leaning prisms in groups read as gravestones, and the Weeping Seracs as a palisade. Now chunks as
  wide as they're tall, broken off in a step, a second block fused on, their tops lying on the break (not a
  pinwheel of snowy facets); the Weeping Seracs broad, shouldering into each other, lower.
- **The Pine Hollows' trees:** a red-trunked bonsai pine and a crumpled low-poly birch grew among the snowy spruces.
  The Tundra now grows the snow-laden spruce and the dark fir; the kipuka keeps its green pines.
- **The Snow Flats:** the wind-scoured rock patches were tan and blended through brown, burn marks from the air: now
  grey stone. The frost cracks drew a blue-grey network over half the flats, a tiled floor: now narrower, fainter,
  in fewer patches, and never across the rock.
- **Old snow on the Steppe and the Thaw** thins and dirties at its rim instead of lying white to the edge.
- **Mammoths** came out of a den inside each other: a den's pack spreads by the animal's size, and each animal comes
  out clear of the others.
- **The Pale Hunter's pines** were straight white rods with pencil stubs, a ring of telephone poles: now snags that
  bend and taper, roots flared, thick broken stubs and a few long dead limbs, the tops splintered or fallen beside them.
- **Berry bushes:** their berries were 3-4 cm specks you couldn't find from a few metres; now a size you can see. (The
  bush stays green in the Tundra: frosting it was tried, and the shrub pack's coat doesn't reach its leaves; a green
  bush on the snow is easy to spot anyway.)
- **The Volcanic's cliffs:** rock panels laid close up every ridge, terrace and lava front read as brick walls. They're
  gone; its steep ground (and the Tundra's rock) draws layered rock, flows laid one on another in bands lighter and
  darker, in the ground's own material. (Growing the
  Volcanic's cliffs out of the land as the Tundra's ice is grown was tried: 10,000 more pieces of mesh and 12 GB more
  memory on a client, for little on its dark ridges. It's there, off: landCaves.rockWalls.)
- **The ash plains** read as beige sand from any height: now grey ash, grey stones in its texture.
- **The Solfatara** was a quarter flat yellow, a desert (its yellow bright enough that the ground drew it as snow's
  smooth texture): now bleached clay, the sulfur a broken stony crust on the fumarole mounds' tops.
- **Cinder cones'** red scoria lay round each in a near circle, a disc of paint from the air: now ragged, in tongues
  down its gullies, breaking up at its foot.
- **The lava river's head** was cut straight across, a flat red triangle on the ash: it now wells out of its vent
  narrow and spreads to its width over the first 60 m.
- **The kipuka** grew the Tundra's snow-laden spruce: now its green pines, with an old gnarled one here and there.
- **The Thaw and the Steppe** grow green pines (snow-laden spruce stood on their green grass).
- **The meadow and Hearthmoot** (surveyed again, 29 and 34 spots): mostly sound. The crates in the forts' and the
  city's yards were bare cubes: now boards with a batten up each corner and round the top and foot. Each crossroads'
  waymark was two blocks of coursed wall stone on a ring of them, a black chimney stack: now a grey field stone with
  lichen, tapering and leaning, on a cairn of rounded stones.
- **Gullies down the steep rock:** the Volcanic's ridges, cone flanks and risers and the Tundra's rock faces were each
  one smooth draped face, a dam wall from the ground. Runnels about 26 m apart, 1.5-4 m deep by how steep, are now
  carved into the ground itself down every face over 38 degrees (not near the places or the city, never on ice).
  It's the ground's own relief, so low sun picks the faces out; no meshes, no memory. (Colour alone couldn't do it:
  on near-black rock the exposure evens it out.)
- **Lava fronts and terraces:** each lava field's flow front was one smooth contour with a 7 m riser, a dam wall
  across the land: now lobed, its height wandering 3.5-9.5 m along it. The Cinder Terraces' risers are lobed and
  slumped in places.
- **The lava river meets the sea:** it ended on the beach 3 m over the water, cut square; it now runs down into the
  sea under its steam.
- **The meadow's edge with the Thaw and the Steppe:** the moss and the steppe grass began right at the meadow's line,
  a hard line across the land; a ragged band 15-55 m wide of each zone's own ground now blends them, with its grass.
- **The lake's bank** grows a few tufts instead of the meadow's grass to the water.
- **Emberwick's paths** are packed grey ash (brown, they still drew lines on the greyed ash).
- **Checked again:** the coast surveyed (36 spots; the unbuilt lands seen from it are left for their slices), a night
  pass over all three lands (fires, lamps, the lava's glow, the black-ice lakes and the maze all read in the dark),
  the round-island tests (0 failed; the city 18.1 ms, the meadow 11.1 ms), the Tundra cave walks (131 of 132).
- **Memory:** the ice walls cost about 2.3 GB on a client and 1.6 GB on the server (measured in the editor's game);
  each cube of cave or wall now keeps only the vertices it draws.
- **Checked:** the round-island tests pass (0 failed; the city 17.3 ms a frame, the meadow 9.8 ms). The Tundra's
  busiest spots hold the 60 fps cap with the walls. A bot walked the three Tundra caves (131 of 132 legs, as before),
  crossed the maze's safe line and walked a crevasse's floor out of both ends.

### Round island: the look pass, twelfth round: the Tundra's cave mouths, worn ground, the fishing camp, two collars (11-24)

The eleventh round's rough edges (Raven: "Keep going").
- **The Tundra's cave mouths:**
  - **The grey square:** every Tundra cave had a flat, glossy grey square on the snow in front of it. The cave's lip
    is the ground round its mouth, drawn in the island's ground material, and it put map coordinates in the
    material's first UV, which that material reads as how wet the shore is. Every lip east of the island's middle
    drew as soaked ground. It now carries the land's own wetness there, as the land does (WRLandCaves).
  - **The ice crags:** the crag over each mouth was bare banded blue ice, a jelly on the snow. Its outside is now old
    ice plastered with snow and rime, the clean blue kept for inside the arch and the cave.
  - A crag's skin lying on ground the land already draws is left to the land.
- **Worn ground** (`WRGroundTrail`, new): trails and trodden patches drawn in the land's own ground material, the
  trail's look along the middle fading to the ground's own at the edges.
  - In Emberwick and Rimehold the yard round the shrine is trodden, with a path from every door to it. The outer
    huts' paths join their neighbours' (straight to the middle, they were spokes on a wheel from the air), and a
    way leads out past the stall along the flagstones.
  - The ground is trodden ash in Emberwick and packed, dirtied snow in Rimehold.
- **The ice-fishing camp:** it was three holes and a rack on bare ice. Now there's a ridge tent in the lee of the
  windbreak, the sledge, a log seat at each hole with the morning's catch on the ice beside it, the snow trodden
  between them, and a track out toward the shore.
- **Rimeguard's and Dunewrap's collars** (`Tools/art/fix_collars.py`): both came from the hero lab as rings round the
  neck, a swim ring from any side.
  - Rimeguard's white fur ring is now a mantle that drapes over the shoulders and down the back, deepest behind,
    in tufts, with a trim on the chest.
  - Dunewrap's lowered hood is now bunched in folds behind the neck, gathering round the sides to a thin V in front.
  - Only those pieces moved, on every build and LOD; bone weights are kept.
- **Checked:** the round-island tests pass (0 failed; the city 16.0 ms a frame, the meadow 10.0 ms). A bot walked through all three Tundra caves (131 of 132 legs arrived, as before).

### Round island: the look pass, eleventh round: the villages, the Crevasse Maze, the frozen lakes (11-23)

From the tenth round's survey of the coast, the Volcanic and the Tundra (Raven: "go ahead and push what's next").
- **Villages people live in:** Emberwick and Rimehold were five huts in one perfect ring of the same hut on bare ash or
  snow, a toy camp. Eight households now (the round island's rows, `fire_frost_dressing.mjs`) in two loose rings,
  every other one further out, each hut its own size and a little off its place (AWRVillage::BuildLook); by each door a
  woodpile against the wall, a chopping block with its axe, and clay water jars (Emberwick) or a sled (Rimehold); round
  the back, open to the path, a dry-stone wall with gaps (Emberwick) or windbreaks of cut snow blocks (Rimehold), both
  solid.
- **The Crevasse Maze, a real crevasse field** (Raven: "The maze looks like shit"): it was a 6 x 5 grid of the same
  cubes standing on the snow, a pile of dice from any angle. It lies on ground falling 1 m in 2.2, so the field now
  lies on the slope's own plane, its rows running down it. Each row is one length of glacier ice 41 m long: fluted
  walls stepped where their layers end, broken into planes, wider at the foot, so each crevasse is a V; the lips
  rounded over, with a cornice of snow here and there; the tops crowned with snow. The walls are blue, the tops white.
  Each crevasse narrows to a lens at its ends, where drifted snow fills it in a ramp (fall in and you climb out up it).
  Past the ends, and along the outer rows, the glacier swells up to the field in one smooth snow slope, scalloped by
  the wind; the rows share one surface there, so no seams show. The bridges are arches thin in the middle that thicken
  down the walls: old blue ice on the safe line, wind-packed snow pinched in the middle elsewhere. The snow bridges
  each sit at their own place along their crevasse (the decoys had all fallen on one column: the maze's seeded
  randoms hashed row numbers into one 5 cm cell). A snow bridge also waits for the column straight below it to be empty
  before it grows back: on the slope its own frame's column leaned, missed whoever fell in, and the bridge grew back
  over them. Played by a bot: the safe line crossed all five crevasses, a snow bridge dropped it 4.2 m when it stood on
  one, it walked out of a crevasse up the drift, and it walked up the outer slope onto the first row.
  (`make_meshes.py` crevasse_row / crevasse_fill / snow_bridge; CrevasseMaze in WRIslandPlacesLook2.cpp.)
- **Frozen lakes with snow on them:** the Tundra's great lake and the Frozen Lakes were flat grey sheets. Their ice darker
  and smooth (`lake_ice`), snow blown across it in long drifts along the wind and heaped on pressure ridges
  (`round_ground.mjs`).
- Round-island tests 0 failed (twice); the city 18.4 ms a frame, inside the north-west fort 10.4 ms.

### Every armour set the right way out and in its own colours (11-23)

Raven: "Keep at it until they look perfect/correct". Every set worn by the bot, front and back, men and women.
- **Inside-out armour, everywhere:** the kilt wasn't alone. Of the 408 outfit meshes (16 sets x head, chest, hands, legs
  x six bodies, and the starter clothes), 270 had parts wound inside out: helmets, plates, scale, laces, fur, coats. Seen
  through their near side, each showed the shadowed inside of its far side: black tights, dark plates, hollow helmets.
  `Tools/art/check_outfit_winding.py` finds them piece by piece (triangles joined by shared vertices, so a coat's tail
  is judged on its own) and with WR_FIX=1 turns them, normals and bone weights kept, every detail level; a second scan
  finds none.
- **Trim as a tint, not paint:** the lab's meshes mark whole garments as "trim", which drew them flat in the set's
  element colour: Wardcloth's and Rimeguard's tights neon purple, Skysilk's cyan, the bronze and copper sets' cloth red.
  M_WR_Armor and M_WR_Garment now blend trim by `TrimAmount` (0.4; `Tools/art/fix_outfit_trim.py`): the element colour
  tints each set over its own stuff.
- **Per-material corrections** (`Tools/art/tune_outfit_materials.py`): Forgeplate's molten cracks fewer, larger and
  dimmer (they glowed small and even all over, a leopard print); Rimeguard's fur pale frost grey (the brown fur x4 drew
  a tan ring like a bread roll at the neck); Dunewrap's gold collar worked gold, its sash and headcloth unbleached linen
  (they were paper-white).
- The look check equips four pieces at a time from `WRGive` and `WREquip`; past about eight sets the bag fills and
  the rest silently don't go on, so the checks run eight sets per game.
- Round-island tests 0 failed; the city 18.2 ms a frame, inside the north-west fort 9.8 ms.
- Open: Rimeguard's and Dunewrap's collars are smooth rings standing off the neck (their mesh's shape, the lab's).

### Your clothes and gear; women's hair (11-23)

Raven: "Also fix the cloths and stuff on the player".
- **The Survivor Wraps:** the starter outfit's pieces (Aaron's lab, refitted) are all trim on M_WR_Garment, so every part
  drew in its shared slot's dark trim colour: the chest strap a flat dark-brown sticker, the shin wraps brown tubes. Each
  part has its own stuff now (`Tools/art/make_wraps_look.py`; the wraps look's `materials`): a tanned leather strap
  (the woman's band too), a weathered sailcloth kilt, pale linen shin wraps tiled so the wrapping shows, hemp belt and
  bracers, dark rawhide sandal soles.
- **The kilt the right way out:** it was black even in full sun. Every one of its triangles was wound inward (its
  normals outward), so the camera saw the inside of its far side, in the body's shadow. Reversed on all six builds,
  normals and bone weights kept (`Tools/art/fix_wraps_kilt.py`, run once): a grey-brown cloth kilt with its folds lit.
- **Steel that reads as steel:** the sword and shield were one painted texture on a plain matte material, the blade a
  glaring near-white. `M_PropMetal` finds the metal in the texture (grey and bright: metallic, smoother; warm wood and
  leather as before); the sword and shield wear it (MI_Sword_Metal, MI_Shield_Metal).
- **Women's hair:** the MetaHuman hairstyles come made round two heads, SKM_Face and MH_Groom_Head (the same head 11 cm
  lower): every woman's hairstyle, some brows and lashes. The tenth round's fit took them all for the first, so the women's
  hair sat 11 cm low: bald on top, the hair at the nape. Each groom's own top now tells its head (a split per slot), the
  lower ones raised by `hero.groomLowShift` before the fit; the eyelashes fit by the eyes from SKM_Face's.
- Round-island tests 0 failed; the city 16.7 ms a frame, inside the north-west fort 10.3 ms.

### Round island: the look pass, the tenth round's loose ends: eyelashes, the far stream, the cirque floor (11-23)

Raven: "Fix it" (the three things the tenth round left).
- **Eyelashes back:** they are made round another head than the rest of the hair (MH_Groom_Head, its eyes 11 cm lower),
  so the crown fit put them in the cheeks and they were hidden. Now fitted by the eyes: from that head's eyes
  (`hero.lashTemplate`) to each face's FACIAL_L/R_Eye, scaled by their spacing (measured: centred between the eyes, at the
  lids). Fine strands: they show close up.
- **The stream's far banks:** far ground takes one sample in two (four, eight); a channel two samples wide was caught by
  one vertex and missed by the next, its banks notched along it seen from afar. A far vertex whose square holds any river
  or stream bed now takes that bed's lowest point (WRLand BuildLodChunk): the channel runs on unbroken to the horizon.
- **The cirque floor:** its ice was 40% stones under the blue, and the pebbles showed through in dark blotches; smooth
  paler blue ice now (the arena's floor at eye level a clean sheet; a few faint patches from above).
- Round-island tests 0 failed; the city 15.7 ms a frame, inside the north-west fort 9.9 ms.

### Round island: the look pass, tenth round: hair on everyone, the lava, ground seen from afar (11-23)

From round 10's open hair and a fresh survey of the coast, the Volcanic and the Tundra (96 pictures, Raven: "Keep
going").
- **Hair where it grows:** every man's beard hung at his throat and his hair sat at his nape, hidden by his collar; the
  player's too. The MetaHuman grooms' bindings had no source head, so each hair root was only projected onto the nearest
  point of our faces, reduced meshes whose crowns stand ~11 cm higher and ~10% wider than the template head the grooms
  were made on (the women's 1-2 cm). Each groom now rides the head bone, unbound, moved from the template's crown to the
  face's and widened to it (WRCharacter; `hero.groomTemplate`, `hero.groomFit` 0 puts the binding back). Beards on
  chins, hair on heads.
- **The lava crusts over:** it was molten all across, a strip of orange paint. Now a molten streak down its middle
  cooling to dark crust toward its banks, with rafts of crust drifting in it (`roundIsland.lavaCrust`, `lavaRafts`).
  Its ground is the dark crust it cooled to (it was flat salmon orange, a painted pad at its head and on the beach).
- **Steam where the lava meets the sea:** a white column boils off its mouth (`lava.sea_steam`).
- **Ground that doesn't repeat from afar:** each ground texture (2.5-4 m tiles) seen from a hundred metres repeated into a
  regular grid of its own speckles: the solfatara and the Thaw read as graph paper from the air. Past ~25 m each layer
  eases into a 90 m copy of itself (M_IslandGround). The moss's two extra sizes are smaller and turned at odd angles;
  the soil keeps one.
- **The cirque's walls clean ice:** steep ice is a little brighter (slopeRock.ice), so the ground keeps its ice texture
  there (dark rock smudges ran down Skaldrith's cirque); no polished streaks down its walls.
- Round-island tests 0 failed; the city 16.5 ms a frame, inside the north-west fort 10.3 ms (last round 18.0 and 10.6:
  unbound hair costs less).
- Open (then): the stream's far banks, the cirque floor's blotches, the eyelashes hidden (all three fixed next).

### Round island: the look pass, ninth round: the lake, the edges between grounds, shoes and the inn's bar (11-23)

From round 9's open list and a fresh look at the lake, the south-east fort, the stream and Hearthmoot's people (Raven:
"Keep going").
- **The lake mirrors its shores:** it was the sea's translucent water lit through the translucency volume, a flat teal
  sheet that reflected nothing round it. It is the water pack's opaque water now (Lumen reflects the trees, the clouds and
  the sun on it), drawn at the lake's own level (`roundIsland.lakeLift` 0: the sea's material lifted its surface a
  metre, which had left a broad strip of bare mud round the shore), deep blue-green (`roundIsland.lakeVectors`, new:
  a material's colours by name), with no painted cubemap sky (it glowed pale at night). Golden hour and night mirror the
  sky's own colours. `wr.Lake param` takes names with spaces.
- **Edges between grounds that don't follow the grid:** a surface the land file marks `soft` (snow, moss, cinder, the
  lands' ash and lava fields, the stream's bed and bank) is blended over a ragged ring of samples (`surfaceBlend` 7 m,
  WRLand HfSoftRing, only at an edge: a sample with one surface all round skips it; a road, a field or a crack keeps its
  sharp edge). A snowfield's edge stepped along the 4 m samples in a staircase, and 2 m of stream bank between 4 m
  samples came and went, so notches stepped down both banks.
- **Grass that fades across an edge:** which grass a tuft is asks a few metres off, a different way for each tuft
  (`roundIsland.coverEdgeJitter` 9 m), and a land's own grass (the Thaw's sedge, the Steppe's) grows wherever its ground
  lies: the meadow's grass stopped at the zone grid's 16 m squares and cut into the sedge in steps.
- **The south-east fort out of the snow:** it stands where the Thaw meets the meadow, in a stepped snowfield up to its
  gate, under falling snow. The Thaw's snow now lies from 90-340 m beyond the meadow's edge (its cracks past 140 m), so the
  fort stands on moss and sedge. The snow and ash that fall round you follow how deep into the Tundra or the Volcanic you
  are on the round island (the share of 24 points on rings 250-900 m round the camera in the same land,
  `fx.weather.roundDeepFrom/Full`), not the Old Island's x (it snowed out of a clear sky at the meadow's edge).
- **No lime blotches by the forest fort:** the Forest land's first-pass ground traded moss and litter in hard patches
  (bright lime from the air); grass, litter and soil until its own slice.
- **No stripes in the moss:** the island ground's moss and soil are drawn at three sizes, turned, in shifting shares (as
  its grass, round 8); one 2.5 m repeat ran across the Thaw in fine diagonal stripes.
- **Shoes:** Hearthmoot's people went barefoot under their clothes. Town looks have `shoes` (a turnshoe, Nanite,
  `make_meshes.py` shoe, its colour in its vertices on M_HeldTool), set on each foot bone from the body's own bind pose
  and sized to its foot (WRHeroLook ApplyShoes).
- **Plain shirts:** the oatmeal neck panel's cut has jagged edges that read as a torn costume; each panel is dyed as its
  shirt.
- **The inn's bar:** a slab of a counter and one floating shelf of plain cylinders. Now a boarded back bar on uprights
  under a cornice, jugs and bottles that read as jugs and bottles, rows of pewter tankards, a panelled counter front over a
  kick board, tankards and a tap keg on the counter, a board over the bar (their own random stream: nothing else moved).
- Round-island tests 0 failed; the city 18.0 ms a frame, inside the north-west fort 10.6 ms (last round 18.5 and 10.5).
  One run of four hit the known GPU fault in the shadow maps' non-Nanite culling (the shoes are Nanite, out of that pass).
- Open (then): everyone's hair drawn a hand too low (fixed in the tenth round). The stream's banks still step a little far
  off, where the ground is drawn from every second sample.

### Round island: the look pass, eighth round: the forts, the stream, the roads and the rooms (11-23)

From a fresh survey of the forts, the lake, the stream, the main roads, the inn and a hall (31 pictures, Raven: "Keep
going").
- **Four forts, each its own:** they were one box fort four times (the same square of walls, cones on round towers, a
  barracks box and a pole in an empty yard). Each keeps its square and the road through its two gates, and is built for
  the lands its road runs to (`hearthmoot.mjs` fortAt): the Storm Peaks and Desert road's of warm sandstone with square
  towers and a keep with a beacon on its roof; the Forest and Tundra road's of grey granite under timber hoardings and
  shingle cones, with a log barracks, a stable and woodpiles; the Swamp and Ocean road's with low drum towers of pale
  stone, a slender beacon tower lit at night, nets drying and a boat over on trestles; the Graveyard, Wasteland and
  Volcanic road's of dark basalt, tall square towers with turrets on their corners, a smithy at its forge, spear racks and
  a stake palisade. Every one: corbelled parapets and battered feet, gates 5.4 m high under a portcullis's teeth, the
  fort's banners over the arch, barracks with doors, windows, chimneys and a bench, a stair you can climb to the wall
  walk, a well, and the watch: two at each gate and one on the walls (five more guards a fort; the basalt fort's smith).
- **Stone in its own colour:** a stone block with a colour is tinted stone now (`M_BuildStone` custom data 3-5,
  `FWRLookBlock::bStoneTint`); only the round island's blocks ask, so every other stone keeps its own.
- **The stream meanders:** it ran near straight from the lake to the sea between two bright lime stripes stepped along
  it, a canal. Its line bends now either side of the old one (up to ~30 m, loops of a few hundred metres, points every
  12 m: `round_island.mjs`), its muddy edge is one sample wide and the meadow's own grass runs down its banks; pebbles in
  patches at its water's edge (`fire_frost_dressing.mjs`), reed stands and bulrushes along it (`hearthmoot.mjs`, their
  own random stream). The pale lime band either side (and round the lake) was the moss WRLand grows on dry ground within
  two samples of a bed or bank, stepped along the 4 m samples: a land sets its reach now (`dampMoss`, the round island one
  sample and a little), and the bank surface is mud and trodden grass. The forts' yards are kept clear of the lands'
  trees and scrub.
- **The main roads narrower:** 12 m of gravel, twice a cart's width; their worn track is 7 m now, a grassy verge either
  side (a new `verge` surface, thin grass growing on it; the road's bed, grade and the lands' roads unchanged).
- **The rooms:** the inn's and the halls' roofs show their trusses inside (tie beams, king posts, rafters, purlins); their
  walls are panelled to dado height; candles on the tables (lit after dusk); the halls have a runner down the floor, a
  sideboard of plates, the quarter's shields on the walls; the inn hams and herbs hung from its beams, a hearthstone and
  a rag rug before the fire, a cask on its cradle.
- **Shirts that read as shirts:** the town's clothes were undyed linen, the colour of skin: a skin-tight shirt read as a
  bare chest (the hall's steward, the innkeeper). Dyed wools now (`make_wool.py`: woad blue, oatmeal, madder russet, weld
  green). On these cuts the coat slot is the shirt and its sleeves, the bodice the panel in its neck: the shirts and the
  gown are dyed, an oatmeal undershirt in the neck.
- Round-island tests 0 failed; the city 18.5 ms a frame, inside the north-west fort 10.5 ms (last round 15.0 and 9.0;
  the city has measured 15-21.5 ms across rounds). A first run with another game on the card measured 79 ms at the fort.

### Round island: the look pass, seventh round: the meadow, the fields and the town's details (11-23)

From a fresh survey of the city and the meadow (63 pictures, Raven: "Keep going with the next round").
- **The meadow's lawns were Tundra ground:** the Volcanic's and the Tundra's ground painting ran over every sample their
  wedges owned, and those reach in to the walls: a third of the meadow round the city and the lake was thaw moss and
  cinder, so no grass grew there and its colour striped. They stop at the meadow's edge now (`round_ground.mjs`), and the
  meadow is grass to the walls and the lake (heights unchanged).
- **No mowing stripes:** the grass texture repeated every 4 m in rows; it's mixed now with two more scales of itself, turned
  (9.7 m, 6.3 m, `M_IslandGround`), and the ground's colour noises that were finer than its 4 m samples (6-7 m) are
  coarser, so they no longer alias into bands. The meadow's two greens are closer (it read as camouflage from above).
- **Real crops:** each crop was eight to twelve 1 cm boxes with a box for an ear, a field of sticks. Now clumps of the crop
  itself (`make_meshes.py` crop()): ripe wheat (~50 stalks with ears and leaves, 0.9 m across), barley with nodding bearded
  ears, cabbages in rosettes of leaves; fallow is long rough grass (`WRRoundIsland` StepCover).
- **The town's details:** a market stall's canvas sags between its posts with a scalloped valance (it was a slab and a
  strip, `SM_Awning_A`); the barns' haystacks are beehives of hay (`SM_Haystack_A`, they were yellow cylinders); the
  rowboat at the jetty is a clinker boat with thwarts (`SM_Rowboat_A`, it was three boxes): new look shapes 5-7
  (`EWRLookMesh` Awning, Haystack, Rowboat). Houses have windows on their backs and gable ends too, some lit at night
  (every house showed only its street face windows; the rest of the town was blank walls). No house moved.
- **The steward has a shirt:** a man drawn one of the gowns (the gravecloth cut, a bare-chested wrap on a man) wears a coat
  instead; nobody else in town changed.
- Round-island tests 0 failed; the city 15.0 ms a frame, the meadow 9.0 ms (with another game on the card).

### Round island: the look pass, sixth round: the beaches, the ice walls, the moon on the lake (11-22)

The round's open list, finished (Raven: "Finish everything that's still open before you ask to push").
- **Beaches:** they ran bare sand to the water. The whole island's coast is dressed now (`fire_frost_dressing.mjs` coast
  pass, every land): strips of sea-worn pebbles along the swash where a stretch is stony (`SM_Pebbles`, generated:
  stones worn round and flat, a strip along the shore; grey on the beaches, black on the Volcanic's, frosted on the
  Tundra's shingle), the tide's strand line of dark weed with kelp straps lying out of it (`SM_Wrack`), drift logs
  silvered by the sea lying along the beach (`SM_Driftwood`: grooved along the grain, a root plate or a snapped end;
  you bump into them), tussocks of pale marram over the back of the sandy beaches, and stranded ice floes on the
  Tundra's shingle; the meadow lake's banks get pebbles away from its beach, the jetty and the reeds. All of it measured
  from where the sea's edge is drawn: its material lifts and waves its surface about 0.75 m over its level, and the first
  try laid the pebbles and the strand line under the water.
- **The wet band at the water's edge shows:** the shore's wet band (round 2) never showed: measured up from the sea's level
  it lay under the drawn water, and this ground takes its brightness from its textures, so a darker vertex colour barely
  darkened the sand (even black darkened it a third). It is measured from the drawn edge now (`wetShore.shown`) and
  carried to the ground's material on its own (`WRLand` HfWet, the first UV; `M_IslandGround` darkens and shines it
  as rain does), round the lake too.
- **Ice walls:** laid by the area of the face, the rounded panels stood in rows up a tall wall, each row's top a ledge:
  a wall read as stacked slabs, the wall's own dark ground between them. Each ice wall is now followed from its foot to
  its top and gets one row of fluted ice faces (`SM_IceFace`, generated: ribs from top to bottom, set back where its
  layers end, the top rounding over with icicles here and there, its sides thinning to nothing), each stretched to the
  wall's whole height (the Ice Shelves' wall is 60 m) and leaning as the wall's steep middle does, so the Ice Shelves
  and the glacier fronts read as one fluted ice cliff. Only on ice, only on a real wall (its middle steeper than 60
  degrees, 6 m or more, running on to either side, ice at its top); steep faces in snow are rock showing through
  (granite panels), and steep glacier ice is drawn as ice: coloured as ice, not the zone's grey rock (`slopeRock.ice`),
  and in the ice's own texture streaking down the face with half the rock's relief (`M_IslandGround`: it was the rock
  texture on every steep face, so a glacier's knob read as grey stone with ice stuck on it).
- **The moon on the lake:** at night the lake mirrored nothing (its water, the sea's pack material, is lit through the
  translucency volume: no light's highlight ever shows on it). A second sheet over the lake draws the moon's path of
  glints (`M_WaterGlint`: the view reflected off rippling water against the moon, the wave trains wandering so they
  never line up, fading where the water is shallow), shown while the moon is up and the sky clear (`AWRSky`
  GetMoonDirection / GetMoonGlint).
- **NaN bounds:** the forest boss, the forest arenas and landmarks, the sky beast and the tree kit built profiles as
  `Pow(Sin(PI * t), e)`: at t = 1 sin is a hair below 0 and the power NaN, a NaN vertex, NaN bounds (an ensure; the
  nest's eggs had the same, fixed in 377054d). Clamped.
- **The GPU crash (still open):** every crash report since phase 2 is the same graphics-card page fault, a bad read in the
  engine's culling of non-Nanite meshes for the virtual shadow maps (CullPerPageDrawCommandsCs). It hits every map, not
  only this one, mostly in the first minute. A soak of 20 starts with the batched path off
  (r.Shadow.Virtual.NonNanite.Batch 0) had no crash, but neither had 11 starts without it, so the soak can't yet tell a
  fix from luck: nothing is changed. Shadow method Classic (Settings > Video) still avoids it.
- Round-island tests 0 failed (twice); the city 20.0-21.5 ms a frame, the meadow 8.7-9.2 ms (the higher with another game starting on the card).

### Round island: the look pass, fifth round: shores, cliffs, windows (11-22)

- **The sea meets the land along the coast, not the ground's grid:** the shore's profile stepped from +0.9 m to -0.5 m
  between two 4 m samples at the coastline, so the water's edge ran in straight lines and jogs along the grid with a
  lip of sand standing over it. The ground now passes through the sea's level (-0.2 m) at the coastline and shelves
  gently out (`round_ground.mjs` SEA_LEVEL): the waterline follows the ragged coast in a smooth curve, the surf
  breaking in the shallows. The meadow lake's shore the same (it stepped from +0.3 m to -0.6 m): a soft bank, the bed
  shelving in. Where the lava river reaches the sea its banks no longer stand on a raised shelf with walls over the
  beach: the lava runs down to just over the sea and its banks fade into the sand over the last 40 m.
- **Cliffs are rock:** the 4 m ground drew a steep face as its texture smeared down a smooth wall (a few stretched
  boulders a hectare on it). Every face steeper than 40 degrees in the Volcanic and the Tundra is now covered in panels
  of jointed rock (`SM_Crag`, generated: columns of blocks, each face set back its own way, ragged stepped tops,
  fallen blocks at the foot), one to every 55 m2 of the face itself, each set on the face by its middle, facing down
  it and leaning back most of the way to it so its top stands proud as a ledge (`WRWorldDressing` Laid,
  `fire_frost_dressing.mjs` cliff pass: 25,700 panels): basalt on the Volcanic's faces, red-brown scoria on its cones
  and cinder, granite in the Tundra, and on the Tundra's ice and snow the same blocks with snow and ice built up over
  them (`SM_CragSoft`, rounded) in snow-crusted glacier ice. You bump into them; none stand within 10 m of a road, 16 m
  of a place, 32 m of the Glasswall (the geyser's ride is as it was).
- **Lit windows read as rooms:** each was one flat panel glowing at full strength, so the town's windows were glowing
  boxes. Now a dim warm glow fills the pane with the lamp's side brighter, and now and then a curtain half drawn
  (`hearthmoot.mjs` windows; their own random stream, so no house moved).
- Still open: the beaches have no pebbles, wrack or reeds along the waterline; the cliff panels' blocky edges show on
  the Tundra's sheer ice faces; at night the lake doesn't mirror the moon. During this round's runs the game twice hit
  the known GPU crash (virtual shadow maps' non-Nanite culling, as in phase 2), against none in the twelve runs before:
  the cliffs are Nanite, so likely unrelated, but watch for it.

### Round island: the look pass, fourth round: light (11-22)

- **Golden hour reads golden:** the hour before dusk (the sun under 22 degrees, it was 18) warms the sunlight itself
  toward a low sun's orange (the sky's own reddening is faint a few degrees up), the haze glows warmer toward it and the
  grade warms a touch and takes a little more colour: walls and roofs catch gold, clouds light up, shadows run long. It
  read as a pale, hazy afternoon (`sky.goldenSun*`, `goldenWhiteTemp`, `goldenSaturation`, `sunGlow` 1.1).
- **Night reads as night:** the moonlit sky is held darker than the ground it lights (`sky.nightSkyLuminance`), so it's
  navy with the stars out, not a pale blue evening; the grade cools a little and takes some colour out by moonlight (firelight
  stays warm) and the exposure sits a third of a stop lower; the moon a little brighter, so the ground and lake still
  read. Hearthmoot's street lanterns, braziers and hearth burn two to five times as strong and reach further (pools of warm
  light on the street and the plaza; `roundIsland.lanternLight` etc.).
- **Daylight keeps its detail:** by day local exposure eases the contrast of highlights and shadows, so the Volcanic's
  black rock and a street in a wall's shade keep their surfaces under a bright sky (they sank to murk while the sky and
  white plaster clipped); the black-ground exposure floor eased (`sky.dayHighlightContrast` / `dayShadowContrast`,
  `volcanicDayMinEV100` 3.5).
- **The Glasswall's geyser throws you onto the ledge again:** its sideways push was gone in 20 cm (the survivor's
  braking friction in the air), so it dropped you back on the spout from 13 m, and a second ride killed the test
  survivor. The launch now carries you (`UWRCharacterMovementComponent::Carry`: no air braking for
  `hazards.ff.geyser.carrySeconds`): you meet the wall and land on the ledge by the Mirror Room's door (bot: 5.4 m
  across, standing 9 m up).
- **The Frozen Whaler is locked in the ice:** pitched 34 degrees with its middle 4 m up, it hung in the air over two
  seracs; now its stern is sunk in the shelf to the gunwale, its bow heaved up on a pressure ridge, slabs of glacier ice
  shoved up against its sides, the serac behind its stern. It stood 20 m from the foot of the ice shelf's 55 m cliff, in
  its shadow all day: moved 40 m out into the sun (`fire_frost.mjs` hand move; no ground heights changed).
- **Warden's Quarry's second golem** is a half-carved figure lying face up in its block, its legs still in the uncut
  stone (`SM_GolemRough_A`), in the outcrop's dull rock, clear of the cut blocks (it was glass boxes on a block, two
  blocks lying across it).
- Still open: Hearthmoot's lit windows are glowing boxes; the lake shore and the sea's edge still follow the 4 m ground
  cells; at night the lake doesn't mirror the moon.

### Round island: the look pass, third round (11-22)

- **People** (skin drawing again, wool hose) and **level camps** (tents no longer float): see the second round's
  People and wake-up camps notes.
- **The Tundra's and the Volcanic's places as real shapes** (generated meshes, `Tools/art/make_meshes.py`, placed by
  `FWRIsleSite::Shape`): the Ice Arch is one sweep of blocky ice 72 m across with icicles under it (it was 18 boxes
  end to end, a flat slab from below; you walk on it, it collides as its shape); the Fox Circle Pingo is a snow mound
  with a cracked crown and one flank broken open on its ice (it was stacked discs, a flying saucer); the Crevasse Maze's
  rows are blocks of glacier ice with slanted, split tops over dark blue crevasse floors (white and blue boxes over grey
  paving), its safe bridges old ice, its snow bridges sagging drifts; the Weeping Seracs are a ragged wall of seventeen
  towers of every height leaning over the bowl with a fused mass of ice behind (eleven of one size in a row, like
  totems); the Bellows Stacks and the Volcanic's hornitos are lumpy chimneys of welded spatter with open throats (rings
  of boxes, stacks of black crates).
- **The last box-built places as real shapes** (more generated meshes; `FWRIsleSite::ShapeKit` draws one in the
  look kit's own material, so bone and wood match the kit round them, `ShapeMat` in a named one):
  - **The Fallen Smith** is a skeleton: a skull with deep eye sockets, brow, cheekbones and teeth, face up and half
    sunk, its jaw hanging open, the frost crack and spearheads in its crown; eighteen vertebrae; nine pairs of ribs
    rising round him and in over the chest, 10 m up, a cage you walk under, three on one side snapped with the fallen
    pieces lying beside them; the hips, thigh and shin bones, the arm reaching to the hammer (it was boxes and sticks,
    the ribs a row of straight stakes). His hammer's bridge points had stayed where the river ran on the Old Island,
    4.5 km off, so his arm and haft ran across the map: the haft now spans the round island's river beside him
    (`fire_frost_dressing.mjs`), his frame turned to it.
  - **The Glasswall** is a 46 m cliff of fused black glass slabs leaning out, scalloped faces, a ragged top, the
    ledge door 9 m up. It had been mapped onto a ridge's crest, where it sank into the slope behind and showed nothing
    (fifteen black boxes before that): it now stands at the foot of the ridge's inner face, its ends running into the
    slope, a level apron at its foot so the geyser still throws you onto the ledge (`fire_frost.mjs` hand move,
    `round_ground.mjs` apron; 60 ground cells).
  - **The Wisp Spire** is nine hexagonal drums of basalt, each turned on the last, worn at the joints, a split crown,
    three glassy ribs spiralling up it (it was a twist of boxes); its scorched ground is patches on the ground (the
    rings stood up as dashed arches).
  - **Warden's Quarry** is an outcrop of dull obsidian cut back in three benches, scored with drill channels, the
    glossy cut blocks before it (chisel grooves, wedge holes), one on the first bench, one stacked, one on the sledge
    (black crates on a hill).
  - **The Frozen Whaler** is a clinker boat: lapped strakes, ribs and thwarts inside, the prow curled into a scroll,
    in weathered grey wood, ice grown up its lower hull (boards stuck out like fins over striped cubes).
  - **The seracs** (the ice shelves' and the glacier's pillars, the Weeping Seracs, the whaler's ice) are one leaning
    tower each, sheared faces and a slanted broken top, four of them (stacked cubes like chess pieces); the shelves'
    stand in broken clusters, a big one with lesser ones crowded round it (`fire_frost_dressing.mjs` group).
- Still open: the cut blocks read as dark boxes from afar, the chimneys dark against the sky (the fourth round's daylight
  eases both); the whaler's hull was in its cliff's shadow most of the day (moved in the fourth round).

### Round island: the look pass, second round (11-22)

The first round's pictures, graded against the caves again, and what they still showed.
- **Buildings are mapped from each face:** every piece of the city, the places and the bases took its texture along
  the world's axes, so anything turned (every house round the plaza) wore its stone and boards sheared across the
  face, and a piece made of one big block (a hall's wall, a floor) showed no joints at all: one giant stone, one board.
  Now each face is mapped along the piece itself, big walls show their courses and mortar, big floors their boards,
  and roof undersides boards and rafters. Round towers, logs and cone roofs measure their texture round them (it ran
  in streaks like bark). The building stone is calmer (its dark blotches read as marble): smaller courses of their own
  lengths, grey and warmer sandstone mixed softly, each stone's edge rounded into the joint. Plaster shows stains and
  rain streaks, plastered houses stand on a stone footing, doors are boards on ledges in a frame with a latch (they were
  a slab on the wall), benches have legs, the plaza's flagstones are worn grey, near flush with tight joints, and canvas
  shows its sewn seams.
- **Interiors:** the inn's stools are three-legged with round seats, its tables round on a post and crossed feet, with
  tankards and plates; barrels have iron hoops; the hall's benches stand on trestles (they were cylinders and boxes).
  The market's loaves are domed and its fruit round (they were cylinders on their sides).
- **The wake-up camps' tents** are real ridge tents (a generated mesh: sagging canvas, the hem pegged into the ground,
  a doorway open toward the fire, dark inside); they were a cube turned on its edge. The starter stations stand round
  a work yard (they were a row across the plain). The middle camps (the ones with stations) lie level: the land's road laid its own
  grade through them, a 2 m bank across the camp, and the tents and the log seat hung in the air off it (Raven's picture);
  the road now leaves the camp at its level, and each tent, log and crate sits on the lowest ground under it.
- **People:** everyone's skin drew shiny black (every townsperson's face and neck, and every survivor's body where
  the clothes don't cover it: the brown "skin" on the townsfolk was their leggings). The path marks' material function
  (MF_PathMarks) had been built more than once and carried three BaseColor inputs: the skin material fed one, the code
  that draws the marks over the skin read another that nothing fed, so the skin's colour was black under every mark.
  It reads the fed one now and the strays are gone (Tools/art/fix_pathmarks_input.py). Faces show their skin, freckles,
  lips and stubble at every distance. (Every face's far skin material also lacked its specular map; set.) The town
  clothes' leggings (skin-tight, and in the tunic's tan linen they read as bare legs) are dark wool hose, charcoal or
  brown (MI_Wool_Dark / MI_Wool_Brown, Tools/art/make_wool.py; a look's material swap can name the piece now,
  "Legs/Ward_Bodice", since the hose share the bodice's slot with the tunic). Some townsfolk still go barefoot.
- **The Volcanic:** the ground was darker than charcoal and read as black; it is now real basalt and ash, the lava
  fields wear pahoehoe's ropy folds and aa's clinker (the LavaMat pack's flows), broken basalt lies in patches across
  the lava fields, ridges and crater highlands, the Ash Plains are rippled grey ash, and the colour grade is less
  orange. Ash falls as fine grey flakes (they were dark blots on the lens). Emberwick's huts have heather thatch with
  smoke from the hole (a flame sat on every peak, the roofs looked on fire); Rimehold's tents smoke at the top too.
- **Generated shapes:** the basalt columns stood tipped 30 degrees and the obsidian blades end over end (Python's
  rotation order); they stand as they should. Skaldrith's ice pillars are seracs (they were blue tubes).
- **Ground and water:** the meadow is a less saturated green with more, taller grass; the far ground no longer breaks
  into camouflage blotches from the air (far squares average their ground); shores show a wet band at the water; the
  beach sand is sand-coloured (it wore the snow texture and blew out white), black sand is black; the lake is a deeper
  water (it was flat teal); the snow's texture no longer repeats in a cell pattern; the tundra's cliffs show grey rock
  and blue ice (a floor on bright ground's brightness made them flat white walls); granite rocks read as rock on snow
  (they read black); the solfatara's ground is sulfur crust, not flat yellow. Snowflakes are small (they were discs
  on the lens).
- **Night:** stars and a faint Milky Way, turning with the hours, behind the clouds.
- The townsfolk far off no longer log a warning every frame (the hidden fangs looked for a socket on a body with no mesh).

### Round island: the look pass, first round (11-22)

Raven: "I want everything in this game to look as good as these caves look. Use sub agents as you need to." Subagents
traced how everything is drawn, catalogued the art packs on disk, wrote a 183-picture survey of the island and graded
the city and meadow against the caves. This round fixes what they found first.
- **Real surfaces on every built thing:** the city, forts, villages, shrines, places and player bases are made of
  blocks whose materials were procedural noise. Now:
  - stone is dressed rock (SimpleRocks' scanned rock) in courses, each block its own;
  - wood is scanned boards (WoodMaterialPack2, when it's installed; the old planks without it);
  - metal is hammered iron;
  - plaster is limewashed render;
  - roofs are clay pantiles, thatch, wooden shingles or slate, each drawn in courses down the slope, and boards seen
    from inside;
  - cloth is woven.
  Each of the city's twelve quarters roofs with its own material in natural colours (they were flat sheets of the path's
  colour), and plaster is a shade under paper white (it blew out in the sun).
- **Real grass:** wind-swayed grass clumps over the meadow and the steppe, cinder grass, thaw and kipuka (they were
  cubes); flower heads are discs, grain ears rounded; reeds are tall reed grass with bulrushes.
- **The city:**
  - the plaza is paved with flagstones of their own sizes (they were 1.7 m slabs in even rings);
  - the market stalls stand a little off their ring, with plank counters on trestles, canvas awnings with valances,
    and their trade's goods (bread, produce, tools, fish, cloth, pots, arrows, herbs);
  - street lanterns are iron frames with glass panes and a candle (they were iron boxes);
  - towers are round under their cone roofs, the forts' too;
  - wells have an open roof, a windlass and a bucket (a cube balanced on its edge);
  - jettied houses overhang only their long sides, so the roof's hidden half no longer shows as a white wedge, and the
    barn's roof no longer sticks out of its gables;
  - the halls have fireplaces with jambs, a lintel and a mantel;
  - the footbridge stands on piles and stone abutments.
- **People:** five of the twelve faces (F1, F2, F3, F6, M3) had a mid-distance skin material with no textures and went
  black from about 4 to 12 m, for townsfolk and survivors alike; fixed (Tools/art/fix_face_lod3.py). The townsfolk wear
  everyday clothes, linen, wool and leather (they wore adventurers' armour sets that showed skin), and pick from the six
  faces there are.
- **Water:** the lake was drawn a metre above where it really is (the sea's material lifts its surface), so the jetty's
  deck and the reeds stood under it; the stream's water faced down, a dry ditch from above.
- **The lands:**
  - generated shapes (Tools/art/make_meshes.py): hexagonal basalt columns, obsidian blades in glossy volcanic glass,
    seracs broken off the glacier in pale glacier ice (they were stretched boulders and flat blue blocks);
  - rocks: snow on the tundra's, ash on the volcanic's, less repetition;
  - snow wears the snow texture with its wind ripples (it was sand, tinted white);
  - the borders between grounds wander instead of following the 4 m grid;
  - the boss altars are stepped stone with an iron fire bowl and a real fire (they were the engine's plain cylinder
    and a ball);
  - the wake-up camps have a fire ring with its fire, tents, bedrolls, a log seat, crates and a barrel;
  - sulfur nodes are a yellow crust with small crystals, lichen nodes a lichened rock, berries small and in bunches;
  - the meadow's trees' leaves let the light through (they read near-black).

### Round island: skylights, water, glowing seams and nests, second pass (11-22)

Raven asked whether I was happy with the caves. I wasn't, and listed six things that still looked off; "Keep going then".
- **Sunbeams you can see:** by day near a skylight the chamber's air holds a little dust, and the sun's beam shows in
  it, shaped by the hole and cut by the rock's shadow; it moves with the sun. The eye holds the sunlit rock back (local
  exposure) so it keeps its texture while the dim chamber round it stays seen. (About 0.4 ms of GPU, only there.)
- **A real heap under each skylight:** the fallen roof is a cone 2.2-2.8 m high at the angle loose rock lies at (still
  walkable), with big slabs half sunk in it, stones and gravel down its sides, and ferns where the light falls. It
  used to be a low, flat cone, and the sunlit patch on it read as a sheet of paper.
- **Thick roofs over skylights:** a skylight needs 3 m of rock over the chamber. With 1.5 m the hole's rim, mostly the
  ground's own skin, looked as thin as torn paper from below.
- **Puddles are water:** 1-2 m across, each stands level in the floor's hollows at its own waterline, with a ragged,
  crisp edge wherever the rock rises out of it, a flat mirror-smooth top that reflects the cave, and a satin wet band
  just above it. Wet, bumpy rock used to glitter like sparks and read as a burnt patch.
- **Glowing seams are fissures in the floor:** a jagged crack along each seam's zig-zag, wider and brighter at its
  middle, a net of finer cracks round it, deep red to orange to yellow. It used to be a lit strip lying on the floor,
  which read as a neon tube. Seams stay off the skylights' heaps.
- **No balls of fog:** the cave lights don't light the dust (they stood in it as glowing balls).
- **Sulfur:** a yellow-and-white crust stains the floor round each gas vent, with small pale needles on it. It used to
  be four fat yellow cones that read as candy corn.
- **Nests look woven:** a few thick sticks and many thin ones, curved, some kinked or forked, a few fallen out round
  it, and the hollow lined with fine dry grass. They used to be straight, even rods (matchsticks) on a flat disc.

### Round island: skylights, puddles and nests (11-21)

Raven: "Fix them" (the sunlit patch under a skylight that looked like a paper cut-out, and a puddle like a metal plate).
- **Under a skylight lies the roof that fell:** a debris cone of rubble and gravel, mossy where the light reaches.
  - By day the chamber is lit a little by the sun bouncing off it.
  - Your eyes don't open all the way while the sunbeam is in view, so the sunlit floor keeps its stones and texture.
    It used to blow out to a flat white shape in a black chamber.
- **Puddles are wet floor:** seep water stands in the floor's low spots, so its edge is as ragged as the floor, and
  the rock round it is damp. Puddles stay in the dark parts of the lava tubes. They used to be glassy discs that read
  as metal plates.
- **Nests are nests:** a bowl of crossed sticks on a bed of dry grass, with eggs in it while there are eggs to take.
  Every creature nest in the world used to be an untextured flattened sphere.

### Round island: caves that look real (11-21)

Raven: "Go ahead and do the caves until they look perfect" (after I said they played like caves but didn't look like
them).
- **Walls of real rock.**
  - The Volcanic's lava tubes are dark basalt with the rock's grain and relief. They're satin where the flow glazed
    them, with rusty patches where the iron weathered, and dustier on the floor.
  - The Tundra's caves are glacier ice: level layers of pale and deep blue, deeper blue knots, now and then a band of
    grit, scalloped like a real ice cave's walls, with snow drifted on the floors. Where the ice over you is thin it
    glows with the daylight.
  - The walls used to be smooth and flat-coloured, and the ice broke into sharp triangles. The rock mesh is also finer
    (0.6 m, was 1 m), so the facets no longer show.
- **Lava benches:** a shelf runs along the lava tubes' walls, 1-1.4 m up, where the flow's level once stood.
- **Formations grow; they aren't placed.**
  - Clusters of lavacicles (short, knobbly, glazed) and icicles (long, ringed), one long and a few shorter, never quite
    round.
  - Lumpy dribble spires and stalagmites on broad feet.
  - Columns flared at both ends and waisted where they met.
  - Frozen falls of fused ropes of ice.
  - They used to be plain cones.
- **Floors:**
  - blocks fallen from the roof lie in the big chambers;
  - gravel covers every floor and the sides of the passages;
  - seep water pools in a hollow here and there in the lava tubes.
  - Everything sits on the real, uneven floor; pebbles used to hang over the hollows.
- **Mouths:** each cave opens through an arch in a crag (basalt, or glacier ice under a cap of snow), with boulders
  either side. They used to be holes in a mound.

### Round island: cave mouths smoothed (11-21)

Raven: "Yes, smooth it" (the stepped edge just inside the Tundra caves' mouths).
- **The ground gives way to the cave's rock along a smooth line,** a little under the surface. It used to change in
  metre-sized steps, which showed as a stair of pale snow against the ice inside every Tundra mouth and round the
  Blue Below's doorways.
- **The ice's grain lies in level layers,** like glacier ice. It used to run down every wall in streaks.
- **No more smeared streaks on the ground at a mouth's rim:** steep faces there take the ground's texture from the
  side.
- **Weather stays outside.** In a blizzard or an eruption, the weather's fog used to fill the caves too, because its
  floor sat on the ground above the roof. It now fades out as you go underground, as the sky already did.

### Round island: caves worth exploring (11-20)

Raven: "Build them" (after "Do you think the caves feel like real exploitable caves or just some rooms connected").
- **Each of the six caves is a small network, and each has a name.** The Volcanic's are the Cinder Gullet, the Ember
  Vaults and Slagfall Hollow; the Tundra's are the Hollow Ice, Rimefang Grotto and the Frozen Throat. Each has:
  - an entrance winding down to an entry chamber;
  - the big hall beyond, reached either down a slope or off a ledge (a 3-3.6 m drop) with a ramp that loops round
    outside the hall's wall and back up to the ledge;
  - a crawl off the way to a hidden pocket;
  - a squeeze from the hall down into the deep chamber.
- **Every cave is laid differently.** Chamber sizes, heights, turns and depths come from each cave's own seed, and the
  depths follow the ground over them.
- **Skylights:** all three Volcanic caves have a collapsed roof. Daylight comes down a shaft onto the fallen rubble,
  and a ring of rocks marks the hole up on the ground. You can drop in that way (it hurts).
- **Formations in every chamber:**
  - the Volcanic's: dark lava drips from the ceilings, stubby stalagmites, a column or two in the big chambers, rubble
    against the walls, a lava bench along one wall of the hall, cracks in the floor still glowing, and small ochre
    sulfur crystals round the gas vents;
  - the Tundra's: icicles, ice stalagmites and columns, a frozen fall down the hall's far wall with its frozen pool
    (the slick ice), and a clear-ice wall in the deep chamber with an old tusk and ribs in it. Their walls are
    banded glacier ice, pale and deep blue, with snow on the floors; they used to be one flat blue.
  - Stalagmites, columns, falls and rocks are solid.
- **The light comes from the cave itself:** the glowing cracks and an ember in the pocket, blue glows by the frozen
  fall and in the deep chamber. The ways between are dark.
- **Contents placed by the layout:**
  - the best ore (iron) is in the deep chamber, the other ores in the hall and the entry chamber;
  - the gas or the slick ice is in the hall, off the ways;
  - the burrowers' den is in the deep chamber;
  - each cave's pocket holds a chest: iron ingots, a ruby and ember essence in the Volcanic, bronze, hides and a
    topaz in the Tundra, refilling every 96 hours.
- **The hidden tubes' rooms:** each room now has a crawl from it to a pocket, and the room's cache is hidden there.
  The Sealed Vault's slab now stands across its crawl. A room's ore stands along its walls; it used to stand in two
  rows across the middle, with one node in the way in from the door.
- **Every way in is a way out.** A test bot walked every passage of every cave and room both ways. It found two
  traps, now fixed:
  - a squeeze that dropped 2.9 m in 2 m: easy to fall down, impossible to climb back up. Squeezes are now longer, and
    every passage's slope is spread evenly along its length;
  - a crawl leaving a sloping passage cut a lip too steep to climb. Slopes now level out into a landing where the
    crawl leaves.
- **Mouths, doorways and skylights:**
  - a tube room's doorway in the Blue Below used to show squares of bare ground and ice in the corridor's floor; the
    ground there now matches the corridor;
  - steep faces at a mouth's lip no longer show the ground's texture run down them in streaks;
  - no drips hang under a skylight's shaft (one stood up out of the ground beside the hole).
- **For testing:** `WRWalkTo <x> <y> [radius]` takes an arrival radius, and the bot command `waitwalk <max s>` waits for
  a walk to end.

### Round island: caves that go into the ground (11-20)

Raven: "Now's probably a good time to fix caves and make them like real caves that go into the ground".
- **The Volcanic's and the Tundra's six caves go into the ground.** Each has a mouth at the foot of a hill or a rise,
  then a passage going down 6 m into a hall under the ground (about 23 by 20 m, 6.6 m high) with at least 2 m of
  rock over it.
  - Each is sited near its mapped spot. Three sit in natural hillsides; for the other three a low rise (2-4.5 m)
    comes up over the cave, its flanks curving round the mouth.
  - The rock is built from the cave's shape on worker threads, as the Fungal caverns' is (WRLandCaves): dark basalt
    in the Volcanic, ice in the Tundra.
  - The land's ground is cut only where the passage breaks the surface. The ground round the lip is drawn exactly as
    the land's (same material, same triangles), so there is no seam.
  - Each hall holds its ore, its burrowers and its light. The sky's light fades as you go in.
  - The Volcanic halls' sulfur gas now breathes from vents at the side of the hall. It used to lie on the way in, and
    a survivor who stopped there burned. It no longer draws as a flat yellow disc.
  - Before, the caves were sculpted domes standing on top of the ground.
- **The hidden tubes' rooms are underground halls too.** A doorway in the corridor's wall, under a lintel, leads down
  a passage into a hall under the ridge's flank, and each room's cache, ore and creatures are in its hall. The ridges
  run unbroken now; the dome caves that stood in gaps beside them are gone.
- Checked: a bot walked into every cave and tube room and back out, with no rescues and no falls.

### Phase 3, slices 2 and 3, step 2 (content), part 3: caves, hidden tubes, bosses, resource nodes and events (11-20)

Raven: "If you think it's perfect keep going".
- **Caves:** the six Fire and Frost caves (three a land), each the measured cave mesh fitted to the land's ground near
  its mapped spot (you walk in from outside to the back with headroom, its walls reach into the ground all round), the
  dressing cleared from them; what's inside stands on the land's height. The Tundra's caves are ice (both maps): their pale
  tint on the dark rock texture had read as black domes on the snow.
- **Bosses:** Vulkarn in the crater and Skaldrith in the cirque at their arenas, their altars 40 m east on the arena
  floor; the Obsidian Warden, Ignessa, Grimjaw and the Pale Hunter at their lairs; summoning stones for all eight
  (Cinderhorn and Old Tusker roam).
- **Resource nodes:** 88: copper 20, tin 12 and iron 12 (better metal deeper in), sulfur 14 in the sulfur fields,
  lichen 14 and berries 16, on gentle, clear ground in their sub-zones.
- **The hidden tubes,** the Kiln Roads and the Blue Below, on routes of their own on gentle ground (the mapped ones
  ran over the crater's wall and through the Weeping Seracs), each under a ridge the ground raises over it (a lava
  tube's roof; an esker over the ice tunnel). From outside: a ridge with a rocky crest, a mouth at each end, a gap by
  each room's cave. Before, both were long boulder walls standing on the open ground. The Blue Below is ice now
  (blue-white walls, icicles), not dark rock on the snow; the drift under a skylight is a low heap, not a drum.
  Fixed for both maps: the roof slabs were turned the wrong way (3.8 m across, short of the walls) and now rest on both.
- **The Eruption and the Whiteout** start on the round island (each land's centre in wildreach_world.json). Their
  weather is a fog layer of its own on the ground under the camera, reaching high: the lands lie from the sea to 300
  m up, far from the haze's height. Thick weather closes the sky too: no clear blue sky over a fog wall, no hard line
  at the horizon. The eruption's ash was pink (the sky's blue added to its brown) and is ash-brown now. You see about
  300 m in it (sky.roundWeather.eruption), not 50, and about 80 m in the whiteout. Every machine draws the eruption's
  column over the crater while it's on, about 800 m tall and seen from Hearthmoot. Before, a broadcast reached only the
  players by the crater as it started.
- **Fixed on the way:** the Tundra's road is packed snow over the snow and ice (the gravel road's dark band showed
  every 4 m step of its edge). The places kit's 13 small pingos are real mounds in the ground with their cracked blue
  tops; they were stacks of white discs.

### Phase 3, slices 2 and 3, step 2 (content), part 2: landmarks, camps, villages and shrines (11-20)

Raven: "These creatures had a quality pass already in the play test so we can move on to part 2".
- **Every Fire and Frost place is on the round island** (Data/wildreach_places.json, made by fire_frost_dressing.mjs):
  all 41 named places, 171 kit pieces, 16 ground features and the micro-hazards (fumaroles, geysers, thin ice on the
  frozen lakes, the katabatic gusts round Skaldrith's cirque) at their round island spots: the Fallen Smith beside the
  lava river, Glasswall, the Blue Fire, the Bellows Stacks, the Kipuka, the Slag Light, the Wisp Spire, the crater's
  plume; the Tusk Gate, the Great Inuksuk, the Frozen Whaler, the Weeping Seracs, the Fox Pingo, the Pale Pines, the Ice
  Arch, the crevasse maze and the rest. They build on the land's own ground (no trace, so they stand even far from
  players), and the places on open ground stand on a small level floor.
- **Wake-up camps:** three on each land's coast; a new player of the Fire path wakes in a Volcanic camp, Frost in a
  Tundra one (the middle camp has the forge, armourer, alchemy table and workbench). Other paths still start in
  Hearthmoot until their land is built.
- **Emberwick and Rimehold** with their Great Shrines, Sigrun and Áilu, and the eight shrines out in the lands
  (Data/wildreach_world.json): the world systems now start on the round island.
- **Sound:** the Volcanic and the Tundra play their own beds (volcanic and tundra air, lava, wind, each sub-zone's bed),
  not the Wasteland's Void beds whose zone ids they share; the new sub-zones take their neighbours'.
- **Fixed on the way:** a jagged dark band across the snow by Rimehold (a polished-ice streak drawn 4 m at a time; now
  only on the cirque's own walls), crevasse ground along the village's edge, the Blue Fire's crusts on a slope.

### Phase 3, slices 2 and 3, step 2 (content), part 1: the Volcanic's and the Tundra's creatures (11-20)

Raven: "If you think it's perfect how it is then you can start bringing content over".
- **125 creature dens** across the 14 sub-biomes (Data/wildreach_life.json, made by fire_frost_dressing.mjs; placed by
  WRRoundIsland on the server): each a day pack and a night pack of its sub-zone's kinds, out when a player comes
  within 120 m. Ash striders and pumice hogs on the ash plains, basaltbacks, kilnmites and emberhorns on the lava
  fields, scorchwings over the obsidian ridges and the solfatara, magmaws on the crater highlands, emberhorns and
  cinderfangs in the Ashfall Woods; snowpuffs and aurora foxes on the snow flats, frostantlers in the pine hollows,
  floebacks and rimeshells on the frozen lakes, glacimaws in the ice shelves, rimeclaws on the glacier plateau, woolly
  drudges on the steppe and the thaw; gloomhowls, glowmoths and cinderfangs hunt at night. Dens keep off roads,
  villages, camps, places, lava and ice, and away from cliff edges.
- **The roaming minis on their own lands:** Cinderhorn walks his loop on the Ash Plains, Old Tusker on the Mammoth
  Steppe, each 450 m clear of roads, villages and camps.
- **Fixed:** on the round island the roaming minis used the Old Island's loops, so Old Tusker could come out in
  Hearthmoot's meadow; only a loop the map gives counts there now. Spawned packs, the roaming minis and the `tp`
  command find the round island's ground from its height (its collision is built only near players).

### Phase 3, slices 2 and 3: landforms you can see from the air (11-20)

Raven: "Take pictures of the terrain from a Birds Eye view I don't see any major elevation changes like craters or the
ice shelf's". They were there but 10-40 m high, so from above both lands read flat. Now:
- **The Volcanic:** nine cinder cones 54-100 m high, each with a deep summit crater (were 22-40 m); four maars,
  explosion craters 33-45 m deep with a ring of ejecta, in the terraces, the ash woods and the lava fields; the
  obsidian ridges 90 m (were 44); the solfatara sunk into a 32 m basin (was 13); lava flow fronts 7 m; terrace risers
  16 m; ash dunes 7 m; bigger hornitos. The volcano and its crater as before (300 m, 80 m deep).
- **The Frozen tundra:** the ice shelves are a 60 m raised block with sheer ice-cliff fronts (were 20 m) and crevasses
  18 m deep; the ice cap round Skaldrith's cirque stands 85 m higher (was 42), the cirque 95 m deep with a flat floor,
  a 45 m headwall and a walkable mouth to the east; nunataks 36-44 m rock horns; pingos 26-45 m (the Fox Pingo 45 m);
  rolling pine hollows with deeper kettles; steppe ravines; the Great Frozen Lake's shore in bays and points, not a ring.
- **From the air:** the Volcanic's black-rock exposure eases a little with height (`sky.groundFloorAirKeep` 0.8 from
  200 m up), so from a flying mount it is neither a black blot nor washed out.
- Hollows never sink below the sea; maars keep well in from the coast.
- **Finishing touches:** the solfatara's sulfur crusts round its vents with rust streaks running downhill and a few acid
  pools (not camouflage blotches); the ash woods' ground sooty grey with charcoal lines of fallen trunks; ice cliffs pale
  glacier blue (bright ground keeps its own colour on steep faces in `M_IslandGround`, so they read as ice, not a dark
  trench); Skaldrith's cirque floor one sheet of blue ice with polished streaks down the ice cap; the Great Frozen Lake's
  ice clean, a few long pressure ridges, drifts along its shore. Checked walkable: onto the ice shelf from both sides,
  into the cirque from the shelf and from Rimehold, into the volcano's crater, the ridges and the solfatara (40 degrees).

### Phase 3, slices 2 and 3: every sub-biome its own size and look (11-20)

Raven, on the sub-biomes: "Your choice make sure they look like they are supposed to".
- **Rebalanced:** the Old Island's five sub-biomes per land are stretched in to fill about 70% of each land (no more
  slivers: the Obsidian Ridges and the Glacier Plateau were under the world-map's 0.6 km² floor, now 0.95 and 0.78 km²);
  the new inner ground is two sub-biomes each: the Volcanic's **Ashfall Woods** (a ghost forest of charred snags on
  pale ash) and **Cinder Terraces**, the Tundra's **Mammoth Steppe** (tawny grass, erratic boulders, old snow in the
  hollows) and **the Thaw**. Every sub-biome is 0.8 to 2.5 km². The volcano sits further in, its lava river 2.4 km.
  Roads re-routed round the new spots; the bosses stay off them.
- **Dressed as designed** (`Tools/terrain/fire_frost_dressing.mjs` -> `Data/wildreach_dressing.json`, the Old Island's
  dressing builder, harvests and ledger): charred trees and dead scrub on the ash plains, basalt boulders and pumice;
  a green kipuka of pines in the lava fields; black obsidian blades on the ridges; bare steaming solfatara; basalt
  columns on the crater highlands; 5,000 standing dead trees in the Ashfall Woods; erratics and frosted scrub on the
  snow flats; 8,000 snowy pines in the pine hollows; seracs of blue ice on the ice shelves; willow scrub in the thaw.
  New kinds: obsidian blades (obsidian), seracs and ice boulders (ice), basalt columns and pumice (stone), frosted and
  green scrub (fibre).
- **Each sub-biome's ground:** dark grey ash with pumice, ropy and spiky lava with hornitos (spatter cones), black
  glass with copper stains, sulfur, rust and acid pools, pale ash and charcoal under the dead woods; lichen-patched
  rock on the snow flats, lakes of ice in the Frozen Lakes, wind-polished ice on the glacier plateau, dry grass on the
  steppe. Near the camera, grass grows on the steppe, the terraces, the thaw and the kipuka.
- **Lava burns and ice slips:** the lava river's cells burn, the lake and glacier ice is slick (the dressing's hazards).
- **Fixed:** the lava river was drawn face down (only its glow lights showed); it is molten now. Black lava fields and
  the volcano no longer open up to grey by day (Volcanic floor EV 5.5).

### Phase 3, slices 2 and 3, step 1: the Volcanic and the Frozen tundra laid out and their ground built (11-19)

Raven: "Move on" (to the Volcanic and Frozen tundra slices, done the same way as slice 1). This step lays out both lands and
builds their ground; their content (creatures, villages, caves, shrines, people) is step 2, after Raven's OK.
- **The Old Island's halves carried over at true proportions** (`Tools/terrain/fire_frost.mjs`): each Old Island point
  keeps its distance in from its own coast (x 1.1) and its place north or south of the half's middle (x 0.75). The old
  ground fills the outer ~2 km of each wedge; the new inner ground is a sub-zone of its own: **V6 the Cinder Terraces**
  and **T6 the Thaw**. Zone edges wander (no straight lines). Every place, site, cave, shrine, village and boss has its
  round-island spot in `fire_frost_layout.json`; the review map is `Docs/design/fire_frost_map.svg`.
- **The Volcanic:** Vulkarn's volcano on the cape: a crater with a steep inner wall, a flat floor ~80 m down for
  Vulkarn's fight and a breach toward the crater stair you can walk through; radial gullies down its flanks; ten cinder
  cones on its flanks, the lava fields and the terraces. The lava river runs 1.7 km from a rocky rise where it breaks
  out (the Kiln Roads' tube mouth) west to the sea, in its own channel with levees, molten in the middle and crusting at
  its rims, glowing at night with warm light on its banks; the road crosses it where the Fallen Smith lies. Ash dunes
  on the coast, lava flow sheets with steep fronts and tumuli, sharp black obsidian ridges, the solfatara's sunken
  basin with fumarole mounds and sulfur and rust on pale steaming ground, the kipuka, and terraces stepping down to
  the meadow.
- **The Frozen tundra:** snow flats with frost polygons; rolling pine hollows with kettle holes; the Great Frozen Lake
  (pressure ridges and drifts on its ice); raised ice shelves ending in blue ice cliffs or ramps, crossed by crevasse
  fields; Skaldrith's cirque (a headwall on the inland side, open to the coast) on its glacier plateau; the Thaw's moss
  and snow patches, braided gravel channels and a few frozen ponds; eight pingos (the Fox Pingo the biggest).
- **Roads:** the Volcanic's goes round the volcano and crosses the lava at the Smith's bridge; the Tundra's runs down
  the land's middle past Rimehold. Mouth shrines and champions stand well inside their own land; the bosses stay off
  the roads (Ignessa and the Pale Hunter moved a little further off).
- **Light:** by day the Volcanic's black rock isn't opened up to grey (`sky.volcanicDayMinEV100`); by night moonlit snow
  is a dark blue night, not daylight (`sky.tundraNightMinEV100`). Dark ground keeps its colour (`M_IslandGround`), and
  each zone's cliffs have their own colour (black basalt and obsidian, blue ice) instead of the island's grey.
- **Fixed on the way:** the island's zone letters "c" and "C", "d" and "D" were one key in island.json's zoneBiomes (the game
  matches JSON keys without case), so the obsidian ridges counted as Hearthmoot's meadow and the solfatara as the sea;
  each zone now carries its own biome. The ground's quads split along their flatter diagonal, so a steep face (the
  crater wall, a sea cliff, an ice cliff) has no staircase in its edge.

### Phase 3, slice 1: Hearthmoot alive and open: its people, a market that trades, halls and an inn you walk into (11-19)

Raven: "Do those two now and anything else and we'll do the rest of the slices the same way" (after I said the city was
empty and every building a closed box).
- **The city's people** (Data/hearthmoot.json "people", spawned by WRRoundIsland on the server; AWRWorldNpc roles
  townsfolk / seller / guard): 82 of them. 32 stroll the plaza, the ring street, the alleys, the avenues and lanes; 14
  sellers stand behind the market stalls and an innkeeper behind the inn's bar; two of the watch at each gate (iron,
  armed); people warm themselves at the hearth, neighbours stand by the wells, a steward at each hall's dais, patrons
  at the inn's tables. Dressed in the cloth and hide sets, some hooded, unarmed but the watch; they can't be hurt; their
  names show within 8 m, no health bars. Out while a player is within 900 m of the city (a few at a time, so no
  hitch), in again 30 s after the last one leaves.
- **What a crowd costs:** plain faces (no face rig), sent only to players within 90 m, and past 15 m their pose and
  tick update a few times a second (`roundIsland.people*`); 82 people cost about 1 ms of game thread where they first
  cost 16.
- **The market trades:** each stall's seller and the innkeeper barter from their own table (world.json trade
  market_bread, _produce, _tools, _fish, _cloth, _food, _fletcher, _potter, _herbs, inn; tier 0, no faction, the same
  price for all): E at the stall opens the trade screen ("Market stall · Hearthmoot").
- **Walk-in halls:** each quarter's hall is one long room you walk into: door and windows open to the street, a
  timber floor, two long tables with benches, a fireplace, a dais with the steward's chair, banners in the path's
  colour, two hanging lamps, and a real pitched roof over you (two slabs and gable ends, not a solid block).
- **The inn, the Hearth and Kettle,** on the plaza's north edge: the bar with barrels and jugs on its shelves, round
  tables and stools, a fireplace, lamps; its sign, lanterns and a bench outside.
- **Rooms light themselves** day and night (fires kind 4 fireplace, 5 lamp); no grass grows through a floor
  (hearthmoot.json "floors").
- **And the rest of what I said bothered me:** every roof has tile courses and a ridge cap; carts, crates and a notice
  board on the plaza; the hearth's fire shows by day (a bright core among the logs); the meadow's grass is denser, the
  wheat finer and thicker; the city has its sound: the town about its business in the yards and on the walls by day,
  crickets at night, birds over the meadow (sounds.json beds on the island's zones; a zone bed may now be .day or
  .night), and the hearth crackles when you're near it.
- Playtest (`Tools/roundtest.ps1`, points from `Tools/terrain/roundtest_points.mjs`): the walker buys bread at the
  first stall, walks into the inn and out, into a hall and out, then the avenue, the fort and the lake as before; all
  82 people out; 14.7 ms a frame looking across the plaza with everyone in view (11.6 before the people and the rooms),
  9.3 ms on the meadow; no errors.

### Phase 3, slice 1 finished: every rough edge out of Hearthmoot, the meadow and the lake (11-19)

Raven: "Make each slice as we go perfect". An audit of the slice from the ground, the walls, the air, by day, at dusk
and at night (over 60 views across the passes), and everything it found fixed:
- **The hearth burns:** a low stone hearth with a kerb, an ember bed and split logs leaning in, and the game's own
  hearth fire on it day and night with its light; four iron braziers round it lit at dusk.
- **The plaza paved:** rings of flagstones in six stone tones round the hearth (it was bare dirt).
- **Lights after dark:** about two in five windows glow (shown only after dusk), 58 street lanterns along the avenues
  and the ring street, lamps either side of each gate passage, torches on the gates and the forts, braziers on the
  fort gates. A few lights each, the rest glass that glows (`fires` and `nightBlocks` in Data/hearthmoot.json,
  `StepLights` in WRRoundIsland.cpp; `roundIsland.*Light`, `fireReach`).
- **Calmer colours:** the quarters' roofs in weathered, earthy versions of their paths' colours, plaster mostly
  limewash (purple, lilac and ice-blue streets were loud).
- **Wall and gates:** the curtain wall's town side has buttresses, a plinth and string courses (it was one flat sunlit
  sheet); gatehouses have merlons, arrow slits and a string course on both faces, a proud arch, open oak gates and a
  raised portcullis.
- **The meadow:** the smeared flower specks painted into the ground are gone; real wildflowers (white, yellow, purple,
  blue, pink) grow among the grass round you. The ring of different green round the city's hill is gone.
- **The fields grow crops:** wheat and barley with their ears, rows of greens, rough fallow, round you in the fields.
- **Farm, windmill, fort, waymark:** weatherboarded barns with doors and a thatch roof; the windmills rebuilt (tapered
  tower, gallery, cap, four lattice sails that actually meet at the hub); forts with gates, arrow slits, pennants and
  torches; each waymark a standing stone on a cairn and a signpost with an arm down every road, off the roads.
- **The lake is a lake:** the sea's surf, foam glow and swell taken off it (they drew white breakers and a tiled
  pattern), gentle ripples, and next to no refraction (seen low across the water it showed the lake bed over the whole
  surface): calm teal water from the shore and from a swimmer's eye.
- **Nothing of the Old Island on the round island's map:** a green light column in the north sky was an Old Island
  portal standing in the air 450 m off the meadow, and the Ocean land's tide waters and markers were spawning 6 km
  out. The Old Island's lands and what is placed on them now stay off a map with a land of its own
  (`WRLand::OwnLandMap`; `WRBiome::IsLive` is false there, while `WRBiome::IsContentLive` keeps recipes, crops,
  dishes and factions as before; the Ocean, Desert and Sky isles' live checks are per map now; portals don't open there).
  Old Island maps, the combat arena and the creature stage are unchanged.
- **The map's scaffold removed:** a 4 km grid floor and four grid cubes from before the round island, buried under it.
- **Look-check commands:** `wr.Lake` (try the lake's settings live), `wr.Ahead`, `wr.FarActors`, `wr.ActorCensus`,
  `wr.FindTall` (what is in view, far out, or in the world).
- Playtest (`Tools/roundtest.ps1`): all walks arrive, the walker swims at the lake's surface, 11.6 ms a frame over the
  city and 9.0 ms on the meadow at 1600x900, a second player joins, no errors. Unit tests 33/33.

### Phase 3, slice 1 quality pass: a lived-in Hearthmoot, a natural meadow and lake, a playtest (11-19)

Raven: "Go ahead with what you recommend" (the three items after slice 1's first look).
- **The city plan** (`Tools/terrain/hearthmoot_plan.mjs`, shared by the ground and the city scripts): a 44 m market
  plaza with stalls round the hearth, avenues out to the gates, a ring street, alleys and lanes between
  them; houses stand on plots along the street they face. Seven kinds (cottages, half-timbered houses, tall townhouses with
  jettied upper floors, L-shaped houses, workshops, towers, garden plots) in their quarter's colours, weathered roof
  tones, gable roofs that fit their walls; each quarter's hall faces a green; trees on the avenues and greens. Streets
  are cobbled (the ground's own cobble), yards grassy. 554 buildings, 12 greens.
- **The meadow and the lake made natural:** trees in clumps and alone over the meadow, hedgerows, farms with striped
  fields (wheat, barley, greens, ploughed, fallow), windmills; the lake's shore is uneven (still 0.44 km²) with a sand beach, reeds, a jetty with a
  boat, and a footbridge over the stream by its outlet. Low grass grows round you on the meadow and the city's yards
  (`StepCover` in `WRRoundIsland.cpp`: 24 m cells of thin blades near the camera only).
- **The meadow is the Commons:** one safe zone 1.3 km round Hearthmoot (`roundIsland.safeRadius`).
- **Playtest:** `Tools/roundtest.ps1`, a dedicated server on `L_Wildreach` with a rendered walker and a second
  player. The walker walks the north-west avenue out through its gate, into a fort, and wades into the lake off the
  beach; the visitor joins and walks to the market. All six walks arrive, the walker swims at the lake's surface, 10.0
  ms a frame looking over the city and 8.3 ms on the meadow (1600x900), no errors.

### Phase 3, slice 1: the round island's map, its first ground, Hearthmoot, the meadow and the lake (11-19)

Raven OK'd the layout ("Ok build it"). The round island is its own map (`L_Wildreach`, which until now held only the
sky and lights); the Old Island keeps `L_Island` and plays exactly as before.
- **One runtime ground for the whole island** (`node Tools/terrain/round_ground.mjs` from the signed-off layout):
  `Data/lands/island.json` + `island_ground.bin` (4 m samples over ±6.6 km, zlib-packed to 7.6 MB), a heightfield land
  like Aaron's, with a `map` of its own. Every land has a first-pass shape (Storm's peaks, the Desert's dunes and
  mesas, the Forest's hills, the Tundra's plateau, the Swamp's pools, the volcano, the Wasteland's terraces and rifts)
  that its own slice replaces; the coast has beaches and cliffs, shelving sea floor, reefs and the nine islets.
- **Far detail levels** (`WRLand.cpp`, land `lod`): each 200 m chunk is built at the detail its distance wants (every
  sample near you, every 2nd / 4th / 8th further off), with a skirt under its edge so no crack shows, and has
  collision only near bodies (players within 600 m, anyone else on their own chunk and the next); a dedicated server
  builds only the ground under bodies. The whole island comes in in about 4 s.
- **The island's ground material** `M_IslandGround` (`build_forest_ground.py --island`): the forest's six textured
  layers, but each land's colour comes from the ground data, so one ground can be snow, basalt, dune sand and meadow.
- **The new map's own air** (`sky.roundAir`: each land's haze, eased across borders) and sea (`Data/sea_mask_L_Wildreach.json`,
  the Swamp's pools included); the Old Island's valley mist and old lands' fogs stay off it.
- **Hearthmoot, first pass** (`node Tools/terrain/hearthmoot.mjs` -> `Data/hearthmoot.json`, built on every machine by
  `WRRoundIsland.cpp` from the building look's blocks, nothing replicated): the curtain wall 600 m across with 12
  towers and four gatehouses where the main roads arrive, the hearth on the central plaza, a ring street, and 12
  quarters of 420 houses roofed in their path's colour, each with its hall. A fort on each main road at the meadow's
  edge, a waymark at each crossroads. Everyone starts on the plaza for now (`world.cityStartTag`).
- **The meadow, the lake and the stream**: the green basin round the city's hill, the 0.44 km² lake (the sea's water,
  swimmable) and its 4 km stream to the reef bay. Roads join at crossroads in passes no steeper than 11%; cuts and
  fills slope back instead of standing as walls.
- **Worlds have a map**: the New world form's Map choice (the Old Island, or the round island while it's built); a
  world's `info.json` keeps it and Host opens it. Worlds from before stay on the Old Island.
- Tools: `spotshots.ps1 -Map L_Wildreach` takes pictures on the new map.

### Phase 3, step 1: the round island laid out to scale, for Raven's OK (11-19)

Nothing built yet: the layout the slices will be built to, for Raven's sign-off (the plan doc's "Round island layout"
tab, and `Docs/design/round-island.md`). `node Tools/terrain/round_island.mjs` makes it from Aaron's land sizes
(world-map.md 2.2, each doubled) and Raven's answers, and writes `Tools/terrain/round_island_layout.json` (every number the
build scripts will use) and `Docs/design/round_island_map.svg`.
- **Redrawn after Raven's look (11-19):** the first version (straight slices meeting at the city) looked too much like
  a pie. From four sketches Raven picked wandering borders, a rugged coast, roads that join, and Hearthmoot in a green
  meadow with a lake on the Ocean side.
- **10.9 km across:** nine lands round Hearthmoot's meadow, clockwise from the north-west Storm peaks, Desert, Ancient
  forest, Frozen tundra, Swamp, Ocean & reefs (shore), Graveyard, Corrupted wasteland, Volcanic; opposites face each
  other across the city. Borders bend along ridges, rivers and valleys and blend over about 200 m; every land keeps
  exactly Aaron's size x2 (the script fits the borders to it).
- **The coast:** a volcano cape (the widest point, 12.4 km across), a reef bay with islets on the Ocean shore, a cliff
  cape with sea stacks, an icy headland, the Swamp's delta, a long dune coast, a forest inlet; nine islets.
- **Each land:** three wake-up camps on its coast; its own road runs in down its middle past its mouth shrine and
  champion to a crossroads it shares with its neighbours; four main roads cross the meadow to the city's four gates,
  each with its fort at the meadow's edge; its major boss deep inland, clear of roads, borders and the other bosses;
  coast, midlands and inland bands of equal depth.
- **Bigger caverns (Raven 11-19):** the Crystal caves are 8 km² (under the Forest and Tundra, out into the midlands) and
  the Fungal caverns 12 km² (under the Graveyard and Wasteland, reaching under the Ocean shore's and the Volcanic's
  edges), twice what they were, with uneven outlines kept 400 m in from the coast.
- **Hearthmoot:** walls 600 m across in the middle of the meadow (the guarded Commons, about 2.9 km across); a 0.44 km²
  lake on the Ocean side, its stream running 4 km out to the reef bay; 12 quarters in the ring's order.
- **Layers:** the sky islands over Storm, Desert and Forest; the Crystal caves under Forest and Tundra (the Severance
  leads down); the Fungal caverns under Graveyard and Wasteland (the Flue rises out); Wind, Spore and Arcane starts
  inside their layers. **The sea:** shallows 300 m, reefs to 1.2 km, then deep; Thalassor's waters south.

### Phase 2, part 6: a way round the graphics-card crash, normal XP by default, the twelve lands on the menu (Raven, 11-19)

- **The graphics-card crash, looked into.** All 22 GPU crash folders on Raven's PC (10-25 to 11-17) hold NVIDIA
  Aftermath dumps that say the same thing, and it isn't the Nanite `NodeAndClusterCull` pass the notes blamed (that was
  only in flight beside it): a memory fault in `CullPerPageDrawCommandsCs`, the virtual shadow maps' culling of
  non-Nanite meshes, mostly in the first seconds after a map loads. The cause inside the engine is still open (the plan
  leaves it for later; `Docs/PERFORMANCE.md` has what to try next). **The way round it:** Settings > Video > Shadow
  method, Virtual or Classic (classic shadow maps don't run that pass). A run that ends in a graphics-card crash
  (its crash folder says `GPUCrash`) turns Classic on by itself at the next start, once, and the crash card says so and
  where to switch back (`WRReport::ClassicShadows`). Bot runs (`-wrbot`) never change it or use it.
- **Normal XP by default** (Raven's answer, 11-18): a world with no settings of its own plays `pve`, not `playtest`
  (`server_presets.json` "default"; the New world form already started on PvE). The tests keep playtest's 10x XP and
  taming through a new `-wrdefaultpreset=playtest` on their command lines, which only fills in for a world with no
  settings (the worlds and rules tests' own settings still win).
- **The main menu says "A survival island of twelve lands"**, not "of fire and frost" (from the two-land first playable).
- **Log noise:** the 140 `LogJson` warnings at every start are gone (two boss lookups read `id` from creatures.json's five
  note rows). The loading screens' island picture tries again when Slate isn't ready for it yet (it was dropped for the
  whole run with "missing or unreadable"). A new unit test, `Wildreach.Data.UIImages`, decodes every picture in Data/UI
  as the game does.
- **Tests:** the rules test compares a creature's health before its wild genes (the `spawn` readout says it now): the
  genes move it up to 10% either way, so a doubled difficulty read 137 against 140 now and then. Checked on this build:
  unit (33), menus, flicker, worlds, rules, flow, tame, spell, mp all pass; the Video page and main menu in pictures;
  classic shadows switched on by the row and by a stand-in GPU crash folder, drawn in a new world.
- **Test build for Raven (not released):** `C:\Dev\WildreachBuild10\Windows` (Development: the console and the log stay
  on; still labelled 0.8.2; 3.45 GB, from 8fa0b92). A copy of it played through: the main menu, a new world hosted by
  clicks (pve), Shadow method switched to Classic (shadows still drawn in the cooked game; about a 3 s hitch while its
  shaders compile the first time), no loading-picture or `LogJson` warnings; the only error is the engine's known
  PSO-precache ensure.

### Phase 2, part 5: the bot tests guard again, and the seven bugs they found (Raven, 11-18/19)

The bot tests hadn't been run since 0.8 (14 of 39 passed on 11-18). Each failure was traced to either a game bug or a
test that still expected the 0.7 island; no check was loosened just to pass. On the final build all 39 suites ran
together: 36 passed, and the last three (door, walk, updater) were slow-machine timing, fixed below and rerun.

**Game bugs fixed:**
- **Creatures stood just out of their own bite range.** The AI stopped at half its attackRange (up to 1.2 m) past the
  two bodies, which is further than many close rows reach: a Cinderfang stood 1.2 m off with a 0.7 m bite and never bit
  a survivor who stood still. It now walks in to 70% of its longest contact row (`creatureAI.closeIn`).
- **Lunges and pounces missed in the air.** Their hit window was the row's 0.25 s active part, closed before a 3-6 m
  leap landed; it now lasts the flight (`creatureAI.lunge.maxAir`, 1.2 s; landing ends it).
- **Spore, Sun and Tide passives couldn't be bought.** Stat nodes with no `ranks` loaded as zero ranks; they're one-off
  passives now (Corrode, Burst, Host, Hive mind, Toxic blood, Adrenal, Dawn, Gleam, Zenith, Drowning, Anchor, Tow), and
  Spore's free Detonate keeps its cost of 0. The 24 LogJson warnings this made at every start are gone. The unit test
  now checks all twelve paths' trees and starter spells, not two.
- **A held guard stayed down after a stagger or a roll** until the button was pressed again, so the next bite landed in
  full. It now goes back up as soon as it can while Block is held.
- **Hand crafts were thrown away on a slow host.** The craft's hold ran out 0.15 s after the item, in the same frame
  its finish was due, so any frame over 150 ms cancelled it as "Interrupted". It holds 1 s longer
  (`craft.hand.holdMargin`) and is cleared when the craft ends.
- **Holding E on your own door during a hitch opened the door instead of its keypad.** The hold was only seen by a
  frame while E was still down; let go after a long frame, it counted as a tap. Letting go past `ui.doorHoldSeconds`
  is now a hold.
- **A whole-Setup update could leave the Setup (up to 1.7 GB) in Temp until the next start.** It was deleted once,
  straight after it ran, while a virus scanner may still hold it; the updater now tries for up to 3 s (the same for
  the small update's `.update` folder).

**Test tools:** the bot's held buttons count as held (`AWRCharacter::BotInput`), as a real key's do. `WRWalkTo`
counts from where the server put the walker when a teleport reaches the client after the walk began. `WRClick` picks
only text a click can reach: the settings window's World page is built behind the main menu, and its rows were matched
under the New world form's. The UI state readout names every screen (it said `menu=?` for the ten added since 0.7). New readouts: `GUARD ... up but not blocking`
(Verbose), `grounded` on the hazard command, and the wildlife step's time split into choosing, walking and regions.

**Tests updated for 0.8** (every change follows a 0.8 rule): the twelve lands' join (a client builds their ground at a
few frames a second for ~25 s first), ~390 wildlife packs instead of ~140 and the regions' night and storm tables, lava
at 20 a second, diving holding depth, PvP hits waiting for the defender's lag, a backstab crit when stepping in behind a
creature, the longer World page and New world form, Esc's "Leave this world?", thrown boss attacks landing after their
strike window, Phase 3 needing a hit after the artifact. Suites: aim, ai, base, boss, build, buildaim, craft, crafttime,
demolish, gather, hazard, house, menus, mp, roam, social, spell, survival, tame, uiflicker, walk, water, worlds.

**Found, not fixed:** joining is heavy (the client runs at 3-5 frames a second for ~25 s building eleven lands' ground,
and a teleport right after lags 8-10 s); the wildlife step costs ~10 ms for ~390 packs at the test's 3x pace, 90% of it
packs choosing where to go, with spikes to 23-36 ms (~3-4 ms per 20 s step in the game); the settings window is built,
laid out and drawn behind the main menu; crit warps and step-ins get corrected under lag.

### Phase 2, part 4: four silent combos, creature looks, the Floeback, moving water, Storm creatures under the rock (Raven, 11-18)

- **Combos that did nothing now work:** Desert bloom (a Nature path's plants on sand or in a sandstorm wither sooner,
  new `nature.plants.sandLifetime`; the combo exempts them, and sand counts as Normal ground); **Sacrifice to the sun**
  is a quick-slot action (`UWRGA_SunSacrifice`: 20 HP for 40 Radiance, on a cooldown; combos.json kind "action", slot
  `combo.<id>`); Desert graves (Raise dead on sand with no body raises a half-strength copy of the last thing killed
  nearby); Reaper's cyclone (the Scythe sweep spins twice at x0.8 with hyperarmor). Soul wind's range was unread too.
- **Creature textures:** 16 rows pointed at textures renamed in the 0.6 rebuilds; repointed (0 "Failed to find object").
- **Rime-Witch and Hrímgerðr are pale:** their overlay drew but too weakly over Ignessa's fire texture (data).
- **The risen dead show as animated skeletons:** their body was hidden before its bones were looked up, and a hidden
  mesh's bones never update (`AWRCreature::SetRigUnseen`; the grave look waits for a posed skeleton).
- **The Floeback spawns:** the 40-cell minimum habitat dropped every tundra shore strip (longest 11 cells); shore kinds
  keep strips of 4+ (`WRWildlife.cpp`). A fresh world spawned 9 packs.
- **Moving water:** the Sky lagoons' swim volumes and the Swamp's cave tide are Movable, so they follow their island
  and rise (10 warnings to 0).
- **Storm peaks' creatures under the rock:** 330 of 332 rescues were Galvara's three cores orbiting 8 m under her while
  she idles low; they stay above ground now, and cave creatures aren't lifted onto the cliff: same 13-spot run,
  **332 rescues to 0**. Left: a Gullet cave creature can still stick where the Storm landscape cuts through that cave's
  chamber (a terrain or cave placement fix, with the world rebuild).

Built, unit tests 32 of 32; checked in portrait and picture runs; Desert graves, Reaper's cyclone and Desert bloom
**not played yet**.

### Phase 2, part 3: the server back to 30 frames a second, and the 29 gear stats that did nothing (Raven, 11-18)

**Server speed.** The 11-18 benchmark found the server doing 104 ms of work a frame (it was 3-4 ms at 0.7), so it ran at
about 7.5 frames a second and joining players got constant small corrections. An Unreal Insights trace of the server
(game thread, 60 s with one player walking) showed where:
- **The cave rock (61 ms a frame for the server's first ten minutes):** the Crystal caves' and the Fungal caverns'
  rock cubes were built on the game thread, each blocking the frame on its field. They're now worked out on worker
  threads, a few in flight, and the game thread only turns finished ones into meshes inside its budget
  (`WRCaveBuild.h`, `WRCrystalCaves`, `WRFungalCaves`). Built on the server in 45 s and 88 s (were 3.6 min and over 8).
- **The Graveyard's grave lids (10 ms) and the Crystal caves' ward fields (4 ms)** each scanned every character in the
  world 10-20 times a second; they now sleep while no player is within 60 m.
- **After:** the server runs at its 30 Hz cap (1,794 frames in 60 s; was 528). The net walk test's corrections stop
  once the caverns are built (one in the last minute). Left: creature AI and statuses (about 2 ms each).

**Gear stats.** All 29 worn, set, gem and rune stats that no code read now work (a helper pass; `WRGearPerks.h/.cpp` for
the ones that hang on a moment: a dodge's next blow and its mirage, a parry's ward, a kill's heal and stacks, a blow
landing twice or splitting, a spell from a full bar, the Gale plume's gust, standing still, the amethyst's bar room;
the plain multipliers where their number is worked out). Also found: **rings only counted the gem in the band, never
their own worn stats**, so every boss-part ring did nothing (`RingStat`), and a weapon's own worn stats now count.
Simplified: the mirage makes the creatures on you lose you for its seconds (no decoy body; 5 s cooldown, never
bosses); the Tooth of Ssarrok's bonus works after any dodge, not only on sand; the Mourner's lantern has no visual; the
amethyst doesn't widen the Void bar; Wardcloth doesn't cut Blood's health cost; two Prism-heart rings cap at x2;
Stormweave's 4 pieces now also ground you (it shares the charm's stat). 15 new `gear.*` numbers in `tuning.json`.

Built, unit tests 32 of 32, net walk test PASS; the gear perks are **not played yet**.

### Phase 2, part 2: joining players keep the server's movement corrections on the new lands (Raven, 11-18)

The new lands' ground, the island places and the Ocean and Sky scenery are built at runtime on each machine, so their
pieces have no network name. A joining player standing on one sent its position relative to it (the server couldn't
resolve it and read it as a world position), and threw away every correction the server sent relative to it
("could not resolve the new relative movement base actor, ignoring server correction": 160 to 1,600 a run). Both
ends now send world positions with no base when the base can't be named over the network
(`WRCharacterMovementComponent`: `FWRNetworkMoveData`, `FWRMoveResponseDataContainer`).

- New `Tools\netwalktest.ps1`: three joining players walk 150 m and back on the Desert, the Forest and the Graveyard.
  11-18: **0 corrections thrown away** on all three (PASS).
- Still open: the server (uncooked editor, `-server -nullrhi`) ran at about 7.5 frames a second with three players and
  no wildlife, so walking players still get small corrections (10-40 cm, about 7 a second). Next: measure where the
  server's frame goes, then the packaged server.

### Phase 2, part 1: the progression, data and landmark bugs, and the unit tests green again (Raven, 11-18)

From the 11-18 audits (the whole-game one and the landmarks-and-looks one, notes in `C:\Dev\WildreachAudit-20261118`).
Built and unit-tested (32 of 32 pass); the landmark fixes checked in game pictures (spotshots); **not played yet**.

Progression
- **The Hearth takes every major boss's core**, not only Vulkarn's and Skaldrith's (`WRCrafting.cpp`): tech levels 4
  and 5 (steel, starsteel, the 12 land armour sets and building sets, siege, 165 recipes) can be reached.
- **Ahrumet and Thalassor are major bosses** (`creatures.json` role): phases, blueprints, artifacts, their bar.
- **Morwen's quest chain goes past quest 2:** raising a Gravehound, or butchering one to the bones, counts
  (`first_raise`, `WRNecroPath.cpp`, `WRCarcass.cpp`).
- **Achievements:** the Sky and Void rows name the game's land ids (`sky_islands`, `wasteland`); the five new belts list
  their mini-bosses, and a belt's `minis:` need is understood (`WRDeedsAchieve.cpp`).
- **All 12 monuments can be built:** every major has `trophy_head_<boss>` (four renamed, four new), dropped on the kill
  as before; the monuments' `liveWith` use the game's land ids.

Lands and data
- **The Desert has wildlife:** its three settings blocks were inside the Ocean's in `tuning.json`; moved out.
- **The Wasteland has sound:** its 64 sound events were in the voices section of `sounds.json`; moved to the events.
- Two settings written twice in `tuning.json` merged (`lifeSkills.xp.place`, `creatureAI.stomp`).
- **Dead ends opened:** the Puffram gives Puffram wool (the Stormweave set); the Desert minis drop their trophies (the
  three talismans); the Graveyard's bosses drop grave essence (Nhal's scythe, the Decay turret); the Blind turret ammo
  is radiant essence; the puffwing, slimeshell and mournhare pens give real items; the Sun-Vault's sunglass ring and
  the Updraft lift and Gale arrow blueprints exist; three blueprints are learnable; the yew longbow's blueprint id
  fixed; two quest rewards unlock their recipes; the shock-resist potion no longer waits for the Swamp; digging clay
  in the Desert turns up beetle grubs (Wellfrog and Scarab food).
- **Eggs:** 4 nest eggs and 58 fertilised eggs are items now (no more "Inventory full" at a nest).
- **Packs of 4 at most everywhere** (Raven 11-18): 39 creatures' packs capped.
- Storm lowland bases get night raiders (a Voltfang). The other six lands' raiders come with the population rebuild.
- Ten timed effects now emit (the lightning warning, the bell's Toll, the Long Noon's column...); six "streak" layers
  draw as sparks.

Landmarks (checked in pictures)
- **The Unmade pocket only drains inside the Great Rift** (`WRVoidUnmade.cpp`): it drained anyone in any land's caves
  and killed explorers of the Crystal and Fungal caverns in about 30 s.
- **The Old Island's ash and snow stay on the Old Island** (`WRFxAmbient.cpp`): keyed on x alone, they fell in every land.
- **Landmark effects draw out to their own reach** (each particle carries its effect's `cull`, `WRFx.cpp`): the crater's
  plume, the Haboob Wall, the falls' mist no longer stop at 250 m. Lava and ice sheets draw to 1.5 km, place lamps to
  600 m, night place effects start from 1.2 km (`tuning.json`).
- **Sky islands face outward** (`WRSkyIsland.cpp`): their sides and roots were inside out (black cones, hollow below).
- **The Great Rift's walls face inward** (`WRLand.cpp`): from inside it showed open sea and sky.
- **The Bridge of Nine Spans and the Sky's sinking stones reach joining players** (always relevant): spawned at the
  world origin with a range from there, a client never got them.
- The Erg and Canyon shrines' braziers stand on their skull and spire tops (`world.json`), so they can be lit.

Engine errors and saves
- The Sky's sailbell clean-up no longer changes the creature list while walking it (`WRSkyCreatureAI.cpp`).
- A boss-look part with a NaN point is left out and logged instead of breaking the mesh's bounds (Sylvaroth).
- Players are saved every 10 s each, not every second when fewer than 10 are on (`WRGameMode.cpp`).
- Comment rows in `attacks.json` and `sounds.json` are skipped before they're read as objects: the 39 + 4 `LogJson`
  errors every start are gone (they failed every bot test's "no errors" check).

Tests
- Unit tests updated to the 0.8 design (audio, combat scenarios, crafting, creatures, spawn regions, walk map, build
  pieces); the obsolete `island_spawns.json` test removed. New `Wildreach.Data.*` checks: every item id used exists,
  the lands' settings are where their code reads them, majors have a core and a head, land ids are live, belts list
  minis, eggs exist, effect sprites and loops, sound rows in the right section.
- Every bot test's world keeps JSON save files (`-wrstore=json`), as the tests read them; the version test reads the
  menu's new `MENU card` line.

### The Electric Dreams forest kit is out of git again (Raven, 11-18)

The kit pushed in 29d9fb7 (190 files, 1.57 GB of LFS under `Content/Megascans`, `MSPresets`, `Custom` and
`PhysicalMaterials`) is untracked again, and its four folders are back in `.gitignore`. Why: the repo is public and Fab
content may not be shared publicly (README), and every clone and pull of it counts against the Git LFS allowance.
Raven's PC keeps its copy, so builds packaged there have the real trees.

**Pulling this commit deletes the kit from your `Content` folder.** Copy the four folders aside before you pull and put
them back after, or re-run `Tools\art\electric_dreams_forest.ps1 -From <an Electric Dreams project>`.
`Tools\check_setup.ps1` says PASS when it's in place. The files are still in the history of 29d9fb7 and the two
commits after it.

## 0.8.2 (2026-11-17): a smaller game, Shipping for players, Freedom35 installs

### 0.8.2 on GitHub too (Raven's PC)

**Released** https://github.com/RavenArcher17/Survival-Game/releases/tag/v0.8.2 (Latest; tag on 77d7bc1; uploaded as a
draft, published once every asset's digest equalled its local SHA-256). The first playtest's page
(playtest-2026-10-25) now says the game has moved on and links the newest download.

Why: Raven 11-17: "people installing from github need the newest version aswell untill further notice". So until Raven
says otherwise, every version goes out on GitHub as well as Freedom35 (HANDOFF "Releasing an update").

- **v0.8.2 on GitHub** is the 0.8.2.2 game (commit 260820f), packaged on Raven's PC into `C:\Dev\WildreachBuild9`
  (Shipping, store github, 2,946 files, 2,709 MB; Setup 2,454 MB in two parts plus the download program). The game
  calls itself 0.8.2 (`ProjectVersion`), so the tag is v0.8.2 and 0.8.1 copies see it as newer; Freedom35's ".2"
  is the site's own build number.
- **Not in it: the Electric Dreams forest kit** (not on Raven's PC either), so GitHub copies show the Ancient forest's
  tree-kit look; Freedom35's 0.8.2.2 has the scans. Same version, so the two still play together.
- **Setup check: the MetaHuman optional grooms.** The first package on Raven's PC failed with 582 errors, "The binding
  asset (Hair_...) has missing cooked platform data": every hero groom binding points at
  `/MetaHumanCharacter/Optional/Grooms/...`, which the launcher installs only with the engine option **MetaHuman
  Creator Core Data** (4.97 GB). `Tools\check_setup.ps1` now FAILs without it; README's PC table names it.

Checked: the editor builds; `Tools\updatertest.ps1` 44 of 44; the whole Setup installed to a test folder and the
boot check passed twice (new world, then continue, both `F35READY play`, exit 0 on quit) with `-userdir=` keeping its
saves out of the real `%LOCALAPPDATA%\Wildreach` (0 files changed there); a 0.7.1 install (Build8's Setup) updated
itself to 0.8.2 through its own updater from a local stand-in for the release (the download program, the parts list,
the parts by range) and booted.

**Not passing (from the 0.8.0 passes, not 0.8.2): the old bot and unit tests.** `alltests -Only unit,survival,version`
on 260820f: unit 11 of 30 failed (the sound table's limits, combat, crafting, raids, spawn regions, walk map, build
pieces), survival 18 of 25 (no fiber from shrubs, then "can't craft now" while a swing is still on), version 1 of 5
("the menu says why"). No commit since 0.7.1 ran the suite; these need their own pass.

### Wildreach on Freedom35 Studios: a smaller package, every file under 64 MB, updates through Freedom35 (lane wild-f35; cooks/wild-f35.md in showcase-notes)

Why: Aaron 11-16: "get wildreach listed on freedom 35, Raven is the author. Create a store page too" / "maybe we need to
redesign the installer so it isnt that big" / "no reason for an installer to be that big"; and "Just don't show the
github anywhere". The 0.8.1 package was 4.3 GB (Setup 3.58 GB): a 499 MB debug-symbol file went to every player, the
exe was a Development build, 477 MB of shrubs nothing places and the packs' 4K textures were in it, and the content was
one 3 GB file (the site's file store takes up to 64 MB a file).

- **Players get the Shipping build** (`Tools/package.ps1`: `-Config Shipping` is the default now, Development on
  request). The exe goes from 350 MB to 184 MB. Shipping has no log and no console: the testers' tools are all in the God
  mode window, and the boot check's lines are written by `WRBootMark::Line` (`WRBootMark.h`) into the `-abslog=` file
  itself (only when the site's check starts it that way; a player's start writes nothing). The old Shipping-only list of
  allowed server commands (`AWRPlayerController::ServerCommand`) went: it predated most screens (deeds, portal, hearth,
  artifacts... would have been dead), and every packaged build already refuses the testing commands by name
  (`WRGod::IsDevCommand`).
- **No debug symbols ship**: the `.pdb` is moved to `<Out>\Symbols\<version>-<config>` (kept for crash dumps).
- **Only what the game uses is cooked**: the four shrubs the game places (`Shrub_A`-`D`) instead of the whole GV Wind
  folder; MetaHuman's face detector (`/MetaHumanCoreTech/GenericTracker`) never cooked; a Windows device profile
  (`Config/DefaultDeviceProfiles.ini`) caps world, character, weapon, effect and sky textures at 2K as the rest of the
  project is (the Fab packs' 4K maps cook at 2K, the pack assets themselves untouched).
- **Every file under 64 MB except the exe**: the content is cut into 60 MB IoStore partitions
  (`MaxIoStorePartitionSizeMB=60`, the biggest single chunk is a MetaHuman hair at 51.6 MB, so 48 could not be used).
  The 184 MB exe goes up in parts the site's updater joins and checks.
- **A Freedom35 install updates only through Freedom35** (`WRMainMenu.cpp` `WRMenuUpdate`): `f35-update.json` beside
  the game marks it; the main menu asks the site's `/api/games/wildreach/latest` (public) and compares with the
  installed version (`f35-files.json`); Update now starts `F35Update.exe` beside the game and closes, F35Update fetches
  only the changed files and starts Wildreach again. GitHub is never asked there. `package.ps1 -Store freedom35` leaves
  out `WildreachUpdater.exe` and writes a README that says updates come through Freedom35. Nothing a player sees names
  GitHub (menus, update lines, crash card, README); copies installed from GitHub keep the GitHub path.

| Package (0.8.1 Development -> 0.8.2 Shipping, Freedom35) | 0.8.1 | 0.8.2 |
|---|---|---|
| On disk | 4,368 MB | 3,086 MB (2,953 files) |
| Debug symbols (`Wildreach.pdb`) | 499 MB shipped | 0 (344 MB kept in Symbols) |
| Exe | 350 MB | 184 MB |
| Cooked content | 3,082 MB in one file | 2,545 MB in 47 files of up to 60 MB |
| - GV shrubs | 643 MB | 127 MB (E-I out) |
| - MetaHuman (hair, heads) | 868 MB | 765 MB (2K) |
| - MW landscape / SimpleRocks / Barghest+Dragon / LavaMat | 199 / 103 / 66 / 26 MB | 52 / 32 / 18 / 6 MB (2K) |
| - MetaHuman face detector | 22 MB | 0 |
| - Electric Dreams forest kit (new since 0.8.1) | 0 | 364 MB |
| Data (sound, UI, JSON) | 300 MB | 293 MB |
| What a Freedom35 player downloads first | Setup 3.58 GB | installer + 3.09 GB of files |

### Quitting no longer crashes (0.8.2.2 on Freedom35)

Why: every quit, from the menu or from a world, ended in `0xC0000374` (heap corruption) after "Log file closed", in
0.8.1 too, so F35Update sent a crash report each time a player closed the game. Under cdb the stack was the C runtime's
exit table destroying `SWRMainMenu::Instance` (a static `TSharedPtr<SWidget>`), whose text blocks' BiDi layouts freed
ICU memory after ICU had shut down. `SWRMainMenu::ReleaseAtExit` (bound to `FCoreDelegates::OnEnginePreExit` in
`Wildreach.cpp`, before any core module shuts down) now drops the menu and chat box widgets and the update download's
request and file while the engine is up.

Checked: the editor compiles; the 0.8.2.2 Shipping package under cdb (break on `c0000374`): no break, normal
termination; without the debugger, quit from the main menu exit 0, quit from a hosted world (`F35READY play`) exit 0;
the installed Freedom35 copy updated 0.8.2.1 -> 0.8.2.2 (6 of 2,953 files, 184.9 MB) and its next quit logged `game
exited 0` in F35Update's log.

Checked (0.8.2): the editor compiles; the Shipping package's playable gate, run 1:
`F35READY menu`, `F35BOOT new world 'Boot_check'`, `F35READY play`; run 2: `F35READY menu`, `F35BOOT continue world
'Boot_check'`, `F35READY play`; the container list has no Shrub_E-I and no FaceDetector; no file over 64 MB but the exe.

## 0.8.1 (2026-11-16): every screen fits every screen, Update now never opens a web page

Released https://github.com/RavenArcher17/Survival-Game/releases/tag/v0.8.1 from b420575 (package E:\Dev\WildreachBuild6 on the desktop). Playable gate on the installed package: F35READY menu, F35BOOT new / continue, F35READY play at 2560x1600 and at 1920x1080; a fresh 0.8.0 install updated itself from the release (19 of 2,929 files, 286 MB) and reached play. Every asset digest equals its local SHA-256. Not in it: the Electric Dreams forest kit (not on the packaging PC), so the Ancient forest ships its tree-kit look.

### Every screen fits every screen; Update now never opens a web page (lane wild-hotfix-menus; cooks/wild-hotfix-menus.md in showcase-notes)

Why: Aaron 11-16 on the laptop with 0.8.0 (2560x1600 16:10 at high Windows scaling): "I can't even start the game,
the character covers up the character preview, and the continue button is off the screen." And at the desktop:
"I clicked to install [the update]. But then it opened the git repo. This is wrong."

- **The interface canvas keeps its width** (`WRUIFit.h`, `Config/DefaultEngine.ini` UserInterfaceSettings): the stock
  rule scaled by height only, so a 16:10 screen laid out on 1728 x 1080 and a 4:3 one on 1440 x 1080, narrower than
  the biggest windows (the journal is 1728 wide). The game's own rule `UWRDPIScalingRule` keeps a canvas at least
  1760 x 1080 (`ui.canvas`): 16:9 and 21:9 are unchanged, 16:10 is 1760 x 1100, 4:3 1760 x 1320. Windows' display
  scaling never multiplies it (the window is in real pixels; written out as `bAllowHighDPIInGameMode=False`).
- **Nothing runs off the screen**: `SWRFit` ("fit, down only", edges kept) wraps every viewport root: each screen, the
  HUD (outside its HUD-size scaler), the wheel, the death / loading covers and moments, the main menu's layout, card and
  settings, the controls page, the F8 report, the pad keyboard. A screen bigger than the space (a big interface size,
  an odd window) is laid out bigger and drawn smaller, never larger; corner pieces stay in their corners.
- **The main menu is laid out by flow, not fixed offsets**: title row (the tip at its right, hidden when it can't fit),
  then the character panel, the look picker beside it, and the stage. The 12 paths are a 3-across grid (four short rows
  instead of a column of twelve that pushed Host / Join / Settings / Quit below the screen); the line under them names
  the land you wake in; Settings and Quit share a row. The look picker frames the survivor full length **into the stage**
  (the measured free space right of the panels, above the update banner), so no panel ever covers the body.
- **Update now**: finds the updater beside the game, up from the running exe, or in the installed copy's folder; says
  "Updating to 0.8.1: Wildreach closes, installs it and starts again (your saves are kept)", closes the game, and the
  updater installs and starts the new version. With no updater anywhere it downloads the release's
  `Wildreach-Setup.exe` itself (progress on the banner), starts it with `--update --wait <game pid> --dir <this folder>`
  and closes; the Setup now waits for that process before installing. It never opens a web page. Every package now
  carries `WildreachUpdater.exe` and `version.txt` (`Tools/package.ps1`), not only the installed copy.
- Screens checked by rendering them (editor `-game`, `shot showui`, every journal tab, settings pages, build bar, storage,
  taming, claim, hearth, clan, the moments, death and respawn, the main menu with its settings, look picker and world
  chooser) at 1440x900 (the 2560x1600 laptop's 16:10 canvas), 1024x768 (4:3) and 1920x1080 at 130% interface size. Fixed
  what they showed: the **Hearth**'s level list ran out of the window (it scrolls now) and its ten boss cores overran
  their column (round tokens in centred rows, the name and where it comes from on hover; two cores keep their cards);
  **Crafting**'s category list ran under the window's foot (it scrolls above the skill card); Settings' section list is
  262 wide ("Look and controller" was cut at 200); the path grid's names at 12 px so "Blood & curse" clears its cell.
- The "Wildreach closed unexpectedly" card no longer takes a handled engine ensure for the crash (they write a folder in
  Saved\Crashes on most starts): after a run that didn't quit cleanly it only offers a real crash's report.
- Test hooks for the shots: `WRMainMenu look` (the look picker open) and `WRMainMenu worlds` (Host a game's chooser);
  `WRMenu god` in editor runs. A unity-build clash in `WRGarrison.cpp` (`Num`) renamed.

Compiled (editor target, no warnings). Checked in the packaged 0.8.1 (see the release notes and the lane's proof).

### 100 players on a server (lane build-wild-100players; cooks/build-wild-100players.md in showcase-notes)

Compiled (editor target, no warnings); not played or load-tested here (Aaron tests). No map or asset change.

- **A dedicated server takes up to 100 players.** Why: Aaron 11-16 (after talking to Raven): "Up to 100 players at a
  time in a server." The default cap on a dedicated server is 100 (was 32); `-MaxPlayers=N` sets it for one run, and
  the host (or a Freedom35 moderator) changes it while the world runs with `admin cap N` or the - / + on the Clan tab
  (lower than the players in sends nobody away: new joins wait). Old access.json files that only held the old default
  come up at 100. Listen worlds stay 2-16 (default 8): a home PC uploads to everyone and draws its own game.
- **Replication built for 100** (research in the cook doc: Fortnite's Replication Graph, Rust's network grid, ARK's and
  Conan's per-actor relevancy and save freezes, DayZ's login queue). Dedicated servers run a **Replication Graph**: a
  100 m grid, so each player's connection only looks at the cells near them; the always-relevant things (game and
  world states, Hearths, claim totems) in one list; and a **people node**: your own player state every frame, people
  within 150 m every frame (their health bars), everyone else's every 2 s (the players list). The 100 Hz player
  state to 100 players every frame was the wall. Listen servers keep the engine's own replication (`net.graph.mode`,
  `-wrrepgraph=on|off`).
- **Budgets per kind of thing, as data** (`net.classes`): players 60 Hz out to 250 m, creatures 20 Hz / 150 m, bosses
  300 m, projectiles 30 Hz / 200 m, siege engines, the garrison. **Build pieces, loot bags, resource nodes, rubble and
  eggs doze**: sent once, then nothing until one of their fields changes (the server's watcher looks at each every
  0.25 s); doors and blows go out the same frame, a tracking turret stays awake while its head turns. **Idle tames**
  at a base drop to 4 updates a second until they move, are hit or take a target.
- **Effects only reach the players near them** (200 m): every spark used to go to every player on the map.
- **A full world has a queue.** The joiner's card says "You're 3rd in the queue (5 waiting; 100 of 100 playing). Your
  place is kept while this card is open." and asks again every 8 s, with Leave the queue / Try now (mouse, keys, pad).
  A freed slot goes to the first in line; a place lapses after 30 s without a try; at most 200 wait. A slot is held for
  each joiner while they load, so a crowd arriving at once can't push 99 past 100. The world's admins skip the queue
  into 2 extra places.
- **The players list at 100** (Clan tab, right): "Players in this game 37 / 100" (and how many wait, for the host and
  admins), a search box (name or clan), Everyone / My clan / Staff, your clanmates first, then the host and admins,
  then by name, in its own scroll; someone coming or going redraws only the list. "Clanmates share" moved to the left.
  Past 24 players, "Mira is back / left" goes only to her clan and the admins.
- **Saves don't hitch at 100**: the autosave saves a tenth of the players each second (each still every 10 s; it used
  to save everyone in one frame), and the minute's world save turns 1,500 pieces a frame into its document.
- The server logs one `NET` line a minute (players, routed actors, dozing, woken, frame time) to measure a full server.
- Not finished: nothing was measured (no load test); the limits are estimates written in HANDOFF (about 20 Mbit/s up
  at 100, a rented box rather than a home line). A packaged dedicated server still needs Unreal built from source
  (`Source/WildreachServer.Target.cs` added for it); today a dedicated server runs as the editor with `-server`.

### The NPC strongholds as Elden Ring forts, with a garrison in three tiers (lane build-wild-strongholds; cooks/build-wild-strongholds.md in showcase-notes)

Compiled (editor target); not played here (Aaron tests). The fort layout data was regenerated
(`node Tools/terrain/strongholds.mjs`); no map or asset change.

- **Emberwatch and Rimehold are laid out like Elden Ring's forts and held by people.** Why: Aaron (q-stronghold-garrison,
  11-16): "make the NPC strongholds designed like elden ring areas, with small, medium, and boss enemies." Before, each
  was a ring of palisade with two turreted towers, a small keep and four of the land's beasts in the yard. Now each is
  layered the way Stormveil, Fort Haight and Castle Morne are (research in the cook doc), in the game's own build
  pieces so every siege rule still works on all of it:
  - **An outpost on the approach** (a guard tower 29 m in front of the gate, a ladder up it): an archer on its deck and
    the **horn-blower** at its foot. **The gate front**: the gate between its two towers (the bolt turrets as before),
    archers on both **front corner towers** and on the **wall walk** either side of the gate (plank floors on posts
    2.3 m up, the palisade's points a parapet at chest height; ladders up from the yard, and from the walk to the
    corner decks). The obvious way in is the one defended hardest.
  - **The side path**: two palisade segments down at the rear of the far side (**the breach**), rubble across the gap,
    the **kennel** just inside (three of the land's beasts kept as war-hounds, asleep), one archer on the rear corner
    tower covering it.
  - **The yard**: the campfire with its benches (three footmen at their ease), the **barracks** (two wood cells, beds),
    the land's work (Emberwatch's forge and the basalt anvil table; Rimehold's try-pots and the flensing table), a
    second horn-blower at the barracks door, the **captain** walking his round.
  - **The keep**, in the land's own building set (`basalt_hall` / `rime_lodge`): the hall below behind a **barred
    door** (the siege door: ram it, charge it, stone it), the upper floor reached by a **ladder to a landing and a
    doorway** on its side (the on-foot way in), where the **keep warden** guards the **war chest**; stairs down to the
    hall and up to the **roof**, a parapet round it, the **beacon** (a brazier, lit while the fort is held) and the
    warband's banner: the vantage over the approach and down into the ward.
  - **The inner ward** behind the keep (20 x 20 m of the set's walls and floor, lamps at its corners, the warlord's
    seat at the back): the **boss arena at the heart**, entered from the hall through the boss door. Its **postern**
    opens only from inside ("Barred from the other side"; inside, E: "Lift the bar"), and stays open until the fort
    stands again: 10 m outside it is a **run-back stone** (die to the warlord, wake there, walk straight back in).
    **The gate opens from inside too**: get round by the breach and lift its bar for your friends and your engines.
  - The keep and the ward share one level floor on a plinth of the set's foundations; the bailey follows the ground.
    The siting script now tests the whole 46 x 22 m footprint, the outpost and the ground behind the ward.
- **The garrison** (`WRGarrison.cpp`, `AWRGarrison`): people on the hero's own body (MetaHuman, the real clips, armour
  piece by piece: hide and iron on the ranks, forgeplate / rimeguard on the elites), driven by a server brain that
  presses the same ability inputs a survivor does, so **every soldier uses a survivor's real move set** from
  `Data/weapons.json` (light chains, heavies, charged heavies, the guard, the roll, the critical) and every blow goes
  through `ApplyHit` with the whole hit stack. Small: **footmen** (sword and shield, axe, spear: posts, and a patrol
  pair walking a round outside the walls), **archers** (the hunting bow: a 1.1 s draw in the aim pose with the creak,
  then an arrow with drop at where you stand as it leaves, never homing; inside 4 m the dagger), **horn-blowers**
  (they see you: the horn comes up for 2 s with a shout; kill or stagger them first, or the war horn rouses the whole
  fort: the footmen come, the hounds are loosed), **hounds**. Medium: the **captain** (sword and shield, guards more,
  kicks a guard held too long: the kick empties the shield) and the **keep warden** (greatsword at Emberwatch, great
  hammer at Rimehold: hyperarmoured heavies and charged heavies). Boss: the **warlord** (below). They see in a cone
  (half the range on a crouching survivor) through what's in the way, turn to look before they commit, call their
  fellows within hearing when hit, search where they last saw you, then walk back to their post or their round;
  nobody waits a turn to attack (CAL). Names: "Reaver footman", "Varro, Reaver captain", "Ysolde of the Anvil"...
  Ranks are `ranks` in `Data/strongholds.json`.
- **The warlords, with phases** (`warlords` in `Data/strongholds.json`): **Hask, the Forge-Reeve** (Emberwatch, great
  hammer, fire) and **Skarde, the Wreck-Queen** (Rimehold, whaler's spear, frost). Each fights with its weapon's whole
  move set plus its own rows (CAL 1.13 grammar: wind-up, hold with the final glint 0.2 s before contact, active,
  punish, flags): Hask's **anvil leap** onto where you stood (it goes for the furthest tame first) and **bellows
  kick**; Skarde's **harpoon cast** (thrown at where you stand, straight, never homing, never inside 4 m) and low
  **ice hook** (jump it). At half health the change is an attack (**quench flare** / **whiteout**: an unblockable
  4.5 m burst on a crimson ring; it waits out a crit or a stance break); phase 2 puts his element on every blow
  (embers / rime on the weapon), speeds him up and adds delayed moves and a combo (**cinder sweep** leaving burning
  ground, **forge combo**, the leap held longer; **flense**, the **tide drag** lunge, two harpoons). The boss bar
  shows the warlord like any boss (name, phase, fighters); health scales +80% a fighter (each tame counts); nobody in
  the ward for 8 s and he walks back whole, phase 1. He never leaves his ward.
- **Respawn and loot, for a survival game**: while a fort stands, a dead soldier comes back after 2 game hours and
  only with nobody within 150 m (never in front of you). The warlord's fall **takes the fort**: the beacon goes dark,
  the banners come down, the war chest unbars, a knell; nothing comes back until it **stands again whole** 12 game
  hours after the last survivor left (pieces, garrison, warlord, a full chest). A fort broken anywhere (a gate rammed,
  a tower down) mends the same way. The keep breached by siege still opens the chest. A broken gate or keep door
  sounds the alarm (the sally). Each soldier's loot goes to its killer (arrows, iron, flint; the captain a shard and
  maybe his sword, the warden shards and maybe her cuirass); the warlord pays everyone who did a tenth of his health
  (shards, iron) and, the first time, his own weapon (steel great hammer / steel spear) as a first-kill drop. Saved
  with the world (`strongholds` document v2: broken, unbarred, dead and their return hours, warlord down, the chest);
  an old v1 save stands whole.
- Plumbing: `FWRWeapons::ClassFor` gives a body with no bag the class of the weapon in its hand; a fort's hounds and
  its garrison are one side (`FWRStrongholds::HoldOf`, `AWRCreature::IsHostileTo`); fort doors go through
  `UWRStrongholdSubsystem::UseDoor` (prompt `FWRStrongholds::DoorPrompt`); the run-back stone names the fort. Tuning
  `strongholds.kitHealthScale` (the set's pieces at half health), `respawnHours`, `alarmSeconds`, `ladderHealth`,
  `strongholds.garrison.*`; sounds `hold.horn`, `hold.horn_raise`, `hold.bar`, `hold.taken` (existing files).
- Not finished: soldiers steer in straight lines with a sidestep when blocked (the island has no navmesh), so one can
  stall at a corner of the keep until it gives up and walks home; the soldiers use the existing human voice set.

### Answers 11-16 (lane build-wild-answers-1116; cooks/wild-answers-1116.md in showcase-notes)

Compiled (editor target); not played here (Aaron tests).

- **Map pins are shared with your clan; "Clan pins" on the map's legend shows theirs** (Aaron: "allow players to share
  this info across clans, but players have an option to 'see clan pins' but only see their own by default"). Why: pins
  were each PC's own file, so a clan couldn't mark a den or an ore field for each other (Rust's team markers, ARK's
  tribe markers). Every pin you make goes to the server (`ServerMapPins`, at most once a second; it fills in who made it
  and clamps the list), which keeps everyone's pins in the world's store (`map_pins`), so an offline clanmate's pins
  still show, and sends each player their clanmates' pins when one changes, someone joins, or a clan gains or loses a
  member (`WRClanPins.cpp`). On your map they stay hidden until you tick **Clan pins** on the legend (off by default,
  kept between runs; its line says "join a clan to share" with no clan): a sage-ringed badge with the owner's initial
  (never mistaken for your brass ones, Valheim's shared-pin rule), "Kara · Den" when zoomed in or hovered, and the same
  badges on the compass. Right-click one (pad X) for its card: Waypoint here, or **Copy to my pins**. Leaving a clan takes
  theirs off your map at once. Tuning: `ui.pins.sendSeconds`.
- **The Fire and Frost places that were moved to "the nearest ground" are placed by what they are** (Aaron: "they need a
  redesign so they are placed with clear intention instead of just placed wherever the nearest land is"). Why: where a
  fire-frost.md spot was sea or cliff on the built island, the last pass took the flattest ground within a radius,
  whatever it was. `Tools/terrain/island_places.mjs` now has site rules: each place is searched for round its design
  spot by the landform its story needs, scored, faced by the rule, and its reason is written in its row (`why`):
  - **The Slag Light** on the west headland's tip, the most open sea round it, at the water's edge (a battered basalt
    footing under it where the rock falls away seaward, `WRIslandPlacesLook.cpp`); its doc spot is open sea.
  - **The Acid Pool** in a closed pan on the Solfatara's floor (its doc spot is the ridge face); **the Miners' Grave**
    on the line from the Blue Fire's pits to the nearest shore (they died running for it), bodies facing the sea;
    **the Miners' Camp** on the flat lower ground below the pits, facing them.
  - **The Ridge Watch** and **the Watch Cairn**: the crest on each side of the Spine with an unbroken sight line from the
    tower to the north pass, 250-800 m off (the doc spots are cliffs), facing it.
  - **The Charred Caravan** on the Slag-Cairn road (wagons burn where they travel), guards facing the pass;
    **the Shard Field** on the apron under the steepest obsidian face, spread downhill.
  - **The Fox Circle Pingo** on flat permafrost lowland; **the Tusk Midden** banked against a slope; **the Sledge Wreck
    Line** 60-160 m in from the coast, pointing at it; **the Ice-Fishing Camp** on lake ice a short walk from shore;
    **the Drowned Sledge** under lake ice, its dogs pointing at the nearest thin ice; **the Moulin** in the shelf's
    meltwater low; **the Glacimaw Boneyard** on the flattest snow disc; **the Fallen Giant Pine** across a real
    ravine, bank to bank, its root plate on the higher bank.
  - Each keeps its own clear radius off every place before it; a rule that finds nothing falls back to the spot the last
    pass settled (the tool says so; none do now). The places pinned by bosses, villages and loops keep their spots,
    with their reason in the row.
- **The Ancient forest is drawn with Epic's Electric Dreams scans** (Aaron: "Yes do the better forest"). Why: the pack
  wasn't on the desktop for 11-15's forest ground pass; it is on the laptop, so the forest now uses it, with Electric
  Dreams' and Trails' lessons (cooks/wild-answers-1116.md 2.2):
  - **The canopy**: oak, beech, lime and ash are the pack's eight European hornbeam scans (Nanite, wind), each "species"
    a set of crown shapes chosen by their measured spread (oak the broadest, ash the narrowest) and its own leaf colour
    from the hornbeam's colour variations (oak deep green, beech yellow-green, lime warm, ash plain): one real
    oak-hornbeam wood with species tone steps (Kingdom Come 2's Bohemian woods, Tsushima's tint). Each is scaled to the
    height the generator gave it, at most 1.75x the scan (real hornbeams reach 25-30 m; leaves stay leaf-sized).
  - **Saplings** are the hornbeam saplings, **ferns** the lady and male fern scans, **boulders** the mossy and lichened
    forest boulders pressed 15% into the ground (Electric Dreams' embed).
  - **A ground layer** (new, `Data/forest_ground.json`, ~80,000 pieces laid on the slope): moss tufts round the foot of
    every boulder, stump and giant and along both flanks of every fallen log (the contact line hidden, as Electric
    Dreams does), leaf-litter patches under the canopy, thickest in hollows and never on a trail, and wood anemone,
    herbs and young elder at the light gaps' rims, along the streams and in drifts on the old groves' floor.
  - Every tree still gives wood, every fern fiber, every boulder stone; felling hides the right scan. Collision is the
    capsules measured off each scan (`Data/forest_art.json`: trunk centre and radius from its vertices, a boulder's
    capsule along its long axis), read by the server and every client from the data, so a PC without the kit (and a
    dedicated server) agrees; without the kit a kind draws its old tree-kit look.
  - The kit is 190 packages (1.6 GB) of the ~35 GB sample, copied with their paths by
    `Tools/art/electric_dreams_forest.ps1` (git-ignored like the Fab packs; `Tools/check_setup.ps1` reports it), textures
    capped at 2K by `Tools/art/electric_dreams_forest.py`, cooked from `/Game/Megascans`, preloaded and shader-warmed
    behind the loading cover (`Data/preload.json` scans `forest_art.json`).
  - Still the tree kit's: the giants and landmark trees (designed shapes), the alders leaning over the streams, holly,
    hazel and bramble (the pack has no scan of those species at those sizes; its elder is 0.5-1.2 m, used as ground
    cover).

## 0.8.0 (2026-11-16): shipping it (the boot check, the Setup in parts, a packaged game that starts, ten materials that compile)

Released 2026-11-16 as https://github.com/RavenArcher17/Survival-Game/releases/tag/v0.8.0 (target ff115f9; every
section from here down to 0.7.1 is in it). Lane ship-7. Playable gate on the installed copy of that package (whole
Setup, `--silent` into a fresh folder, started with `-F35Boot`): `F35READY menu`, `F35BOOT new world 'Boot_check'`,
`F35READY play` 35 s after launch, still running 4 min later; again on that save: `F35BOOT continue world
'Boot_check'`, `F35READY play` after 30 s, running 2 min later. Cook: 0 errors, 0 material failures. Assets'
SHA-256 digests on the release match the files.

- **0.8.0** (`Config/DefaultGame.ini`, `Docs/release-notes/v0.8.0.md`): everything since 0.7.1, the full game.
- **The boot check markers.** Why: the Freedom35 site publishes a download only with a boot proof
  (`tools/bootcheck-pc.mjs` launches the packaged game with `-F35Boot` and reads its log). The main menu logs
  `F35READY menu` when it opens (`SWRMainMenu::Open`); the loading cover logs `F35READY play` when it lifts on a hosted
  or joined world with the survivor possessed (`FWRFlow::TickCover`). With `-F35Boot` only, the menu plays on by itself
  after `flow.bootCheckMenuSeconds` (4): the last played world when the PC has one (Continue, logged
  `F35BOOT continue`), else a new PvE world "Boot check" (New Game, `F35BOOT new`). Without the switch nothing changes.
- **build.json beside the packaged game** (`Tools/package.ps1`). Why: F8 reports already carry it (`WRReport.cpp`)
  but nothing wrote it. Version, config, full commit id, whether the tree had uncommitted changes, when it was built,
  and what's in it counted from the data (lands, paths, creatures, items, recipes, build pieces).
- **`-Engine <UE_5.8 folder>`** on `Tools/package.ps1` and `Tools/make_installer.ps1` (default unchanged: the launcher
  folder), for a PC whose engine lives elsewhere.
- **The Setup goes up in parts when it's over GitHub's 2 GiB file limit.** Why: 0.8.0's Setup is 3.6 GB (0.7.1's was
  1.7 GB) and GitHub refuses any release file over 2 GiB, so the release couldn't be published as one file.
  `Tools/make_installer.ps1` now also writes `<build>\release\`, exactly what to attach: the Setup alone when it fits
  (`-PartMB`, 1,900), else `Wildreach-Setup.001`, `.002`... with their list `Wildreach-Setup.parts` (sizes, SHA-256 of
  each part and of the whole) and, as `Wildreach-Setup.exe`, a 28 KB download program (`installer/WildreachBootstrap.cs`)
  that fetches the parts over 4 connections (a window with MB and time left, Cancel), checks the whole SHA-256, and
  runs the Setup with the arguments it was given. The download link stays the same for new players.
  - Updaters from 0.8.0 on read a release in parts as one Setup (`SetupSource` / `SetupParts` in `WildreachPack.cs`:
    every range read spans the parts it crosses), so small updates still fetch only what changed.
  - The updater every player has now (0.7.1) finds no index on the download program, downloads it whole and runs it
    with `--silent --update`: it fetches the parts and installs over that folder as a whole Setup always has, so 0.7.1
    players update by themselves (the whole game, once).
  - Tested offline (a stand-in GitHub serving a two-version stand-in game in 1 MB parts): the new updater's small update
    over parts (1 MB of 25 fetched, never touching `Wildreach-Setup.exe`), its whole download from parts, **0.7.1's
    real updater (built from the v0.7.1 tag) updating through the download program**, a fresh install through it, and a
    damaged part refused (8 of 8); `Tools/updatertest.ps1` still passes 44 of 44 (one-file releases unchanged).
- **630 MB less to download:** `Config/DefaultGame.ini` never cooks `/MetaHuman/GenericTracker` (MetaHuman Animator's
  face-tracking models, a capture tool: 530 MB) or `/NNEDenoiser` (the path tracer's denoiser: 98 MB); the game loads
  neither.
- **The packaged game started at all, and stays up in play** (found by the playable gate; the editor never showed them):
  - It crashed before its first log line (exit 777006, a fatal error during static init): `WRUIMap.cpp` read the map's
    tuning (`ui.mapMin` / `ui.mapSize`) into file-scope constants, which in a packaged exe runs before the game can read
    `Data/`. They're read when used now. A scan of every file-scope initializer found no other.
  - 11 s into a new world: `WRForestCreatures.cpp` added `M.Verts[i]` back into `M.Verts` (the add can move the array
    under the reference: an assertion in a packaged build); the same in `WRUIMap.cpp`'s map glyph lines. Both copy first.
  - 13 s in: `WRDeedsAchieve.cpp` walked an array inside a JSON object that was a temporary, already freed (an access
    violation). The file is held while it's read. A scan found no other.
  - The crystal caves' thin floors made their glowing cracks, then attached them to the crust after they were
    registered (an engine ensure in every run, and the cracks stayed floating when the crust gave way). They're made
    on the crust now, so they go with it (`WRCrystalHazards.cpp`).
- **Ten materials that never compiled now do.** Why: the cook logged "Failed to compile Material ... Default Material
  will be used in game" for every tree (`M_TreeKit`, `M_TreeKitLeaf`, `M_TreeKitGlow`), the borrowed lands' ground
  (`M_LandGround`), held tools (`M_HeldTool`), tames' looks (`M_TameMorph`), fungal glow and veil, and the hero's armour
  (`M_WR_Armor`) and hair cards (`M_WR_HairCards`); they drew grey in the editor too. Causes: on UE 5.8 a Vertex Color
  node's main output is RGB only (alpha masks and the armour's HLSL `VC.a` failed), Clamp's input pin is `""`, not
  `"Input"` (so every scripted Clamp was left empty), pre-skinned position read in the pixel shader, and hair UV read in
  the hair cards' vertex offset. The scripts' `link()` now raises when a connection fails instead of leaving the pin
  empty, alpha comes from the node's `A` output, the tame look carries its position through a vertex interpolator, and
  `Tools/art/fix_hero_materials_58.py` repairs the two hero materials in place (their lab script isn't in the repo).
  Rebuilt with `make_tree_kit_material.py`, `make_held_tool_material.py`, `make_tame_morph_material.py`,
  `build_fungal_materials.py`, `build_void_materials.py`.
- **README.txt beside the game** no longer says anyone can use the console: since the god mode lane the test commands
  need a verified tester in packaged builds.

## 0.8.0: the performance cook pass (Medium on an 8 GB card, the shader cache, loading)

Research, requirement ledger and plan: showcase-notes cooks/cookpass-performance.md. Compiled (editor target); not
played or measured here (Aaron tests; `Tools\benchmark.ps1` is the before/after measure).

- **The first launch picks the graphics levels for this computer.** Why: the game started on Epic everywhere until the
  player found Auto-detect, so an 8 GB card at 1440p started on settings it can't hold. As Fortnite, Lyra and Valorant
  do: the first time the main menu is up, the hardware benchmark picks the levels, then the card's own memory caps
  them (Fortnite's rule; `perf.vramTiers`: under 4.5 GB textures Low and shadows / GI / effects Medium, under 6.5 GB
  textures Medium, under 8.5 GB textures High), and a toast says so once ("Graphics set to Medium for this computer ·
  Measured on this 8 GB graphics card. Change it any time in Settings, Video."). Someone who already chose levels
  keeps them; bots, `-unattended` tools and the editor never trigger it (`-wrnoautoperf` too). Auto-detect on the
  Video page runs the same pick. Only the quality levels change: the window and resolution stay. `WRPerf::AutoPick`,
  `UWRPerfSubsystem::TickFirstRun`.
- **The texture pool is sized to the card.** Why: the engine's Medium pool is a fixed 600 MB whatever the card (a big
  share of a 4 GB card, needlessly blurry on a 12 GB one), and on 8 GB cards it's running out of graphics memory that
  stutters (The Last of Us Part I, Hogwarts Legacy), not shading. `r.Streaming.PoolSize` is now the card's memory x a
  share per texture level, kept within a range (`perf.texturePool`): an 8 GB card gets 491 / 737 / 983 / 1228 MB at
  Low / Medium / High / Epic. Re-applied when the texture level changes. Not in the editor's own process.
- **Graphics memory on the Video page.** Why: Resident Evil's, Doom Eternal's and Forza's meters: on an 8 GB card the
  levels that fit are the ones to pick. A "Graphics memory" row under the quality levels: "5.2 of 7.6 GB" (this game's
  use of the budget Windows gives it, read from DXGI) over a bar that turns amber at 85% and red at 95%, with a mark at
  the line to stay under, live as levels change. Display only: the pad moves past it.
- **A frame time readout** for testing Medium: Video page "Show frame time" (mouse and pad, like every switch; kept
  between runs) or `wr.perfoverlay`. A small glass strip at the top-left edge: fps and frame ms, CPU (game thread),
  Draw (render thread) and GPU ms, with the slowest of the three in brass so the side holding the frame back reads at a
  glance, graphics memory (amber / red near the budget), and "shaders N" while any are compiling.
- **Shaders compile behind the cover, not in play.**
  - Each player's machine now remembers the pipeline states a run had to compile on the spot and precompiles them at
    the next launch (`r.ShaderPipelineCache.SaveUserCache=1`: the engine turns it on only in Shipping builds, and ours
    are Development).
  - Procedural meshes (most of the game's built-at-runtime look: 62 source files) have no PSO precaching, so the first
    frame one drew a material compiled it in play. Now, once the world's preload is in, every surface material it
    brought is drawn once on small boxes just ahead of the camera while the cover is black, for 6 rendered frames, then
    they go (`UWRPerfWarmup`, Unity's shader warm-up). If the cover has already lifted it's skipped, never seen.
  - Under a black cover shader compiling runs at the fast batch size and precache requests at the highest priority; in
    play, the background batch size (`WRPerf::NoteCovered`, Lyra's loading screen does the same).
  - The bundled cache is set up: the cook writes stable shader keys (`NeedsShaderStableKeys=true`) and
    `Tools\perf\pso_cache.ps1 -Build <package>` expands a `-logPSO` recording into
    `Build/Windows/PipelineCaches/*.spc` (un-ignored in `.gitignore`), which the next package bundles. Not recorded yet
    (it needs a package and a play session: Docs/PERFORMANCE.md has the route).
- **The loading cover waits for the art and the shaders.** Why: it lifted as soon as the island's cells were in, so the
  first minute after joining was where the preload (6 s) and first shader compiles landed (Lies of P and Hi-Fi Rush,
  praised for no stutter, finish both before the reveal). It now holds until the cells are in, the preload is done,
  the warm-up has drawn and no shaders are compiling; the cells still get `flow.streamMaxSeconds` (15), the rest up to
  `perf.readyMaxSeconds` (30) on joining and up to `perf.rewaitMaxSeconds` (4) after a death or a long jump. Its line says what it is waiting for: "Loading the island…", "Unpacking the island's
  creatures and gear…", "Preparing shaders for this computer… 214" (the waking line on the death screen too). The main
  menu is above the cover, so it can be used while this runs (Call of Duty's shader step).
- **Art the code loads by path is preloaded too.** `Tools/perf/scan_code_assets.mjs` writes `Data/preload_code.json`
  (44 paths: build, creature, effect and terrain materials, the caves, the trees and rocks the C++ loads by literal
  path), and preload.json scans it, so those loads no longer stall the frame that first needs one. Re-run it after
  adding a path.
- **Music: checked, nothing on screen.** No UI shows music (every WRUI*, HUD and player UI file searched; the breath
  ring's 1.6 Hz pulse is a heartbeat, not the music) and nothing asks you to play to it: `UWRAudioDirector` waits for a
  beat or bar line only to switch pieces smoothly (`WRAudioDirector.cpp` 872-948).
- Not done here: recording the bundled PSO cache (needs a package and a play session), and measuring the pass on an
  8 GB card (`Tools\benchmark.ps1`).

## 0.8.0: Aaron's answers to the 11-15 question cards (wild-answers-1115)

Aaron answered the 20-card page wildreach-questions-1115 on 11-16. The cards' full text, the requirement ledger, the
research and the plan are in showcase-notes cooks/wild-answers-1115.md. Compiled (editor target); not played here
(Aaron tests).

- **God mode is entered with `god-mode` in the chat line.** Why: Aaron (r-colin): "Make it a command we need to enter
  in-game 'god-mode' in the existing command line." A verified tester (still only Aaron, Raven and Colin, proven by their
  Freedom35 accounts) types `god-mode` (or `/god-mode`, also behind a channel chip) and the server turns god mode on for
  that connection (`WRGod::ChatLine`, `UWRGodComponent::bArmed`); typed again, every power goes off, flight lets go
  where you are and the creatures wake unless another tester froze them. From anyone else it is an ordinary chat line,
  so nothing shows there's anything behind it. The panel (F9, the pad's last journal page), the badge, the GOD tag, every
  `god ...` command and the old testing commands in a packaged game wait for it; F9 before it tells a tester "Type
  god-mode in the chat line first". Tuning `god.gateWord`.
- **Mod mode on public servers.** Why: Aaron (r-pubserver): "We need Mod Mode still available for us in public
  servers." God mode no longer refuses public dedicated servers. A tester in god mode also moderates any world as its
  host (`WRAccess::RoleOf` 2: kick, ban, unban, make admins from the Clan tab), and a kick or ban reads "by a Freedom35
  developer (Aaron)". On a public server the panel's chip reads "Public server: mod mode" and its banner says everyone
  sees GOD while a power is on and that world changes mark the world tested.
- **Wet is off for now.** Why: Aaron (r-wet) chose "leave it for a later status pass": "We will do more design passes to
  make it really good." `tuning wet.enabled` 0: rain and water set nothing, `IsWet` is false (no fire / burn / frost /
  shock multipliers), no HUD line. Setting it to 1 brings all of it back unchanged for the design pass.
- **Flint.** Why: Aaron (r-flint): "Add flint as a material that can be mined and collected, occasionally getting a
  stack along with the stone you mine." New item `flint` (bag icon `Tools/art/make_answer_icons.py`). Every hit that
  gives stone (a rock or a stone node) has a 15% chance of turning up 1-3 flint with it (x1.5 on a heavy blow, x1.4
  with a pick in hand; never from ice rocks), with its own "+2 Flint" line and a glassy click (`gather.flint`, the knap
  recordings pitched up). Hush arrows now take flint x2 as the sky spec says (they cost stone because flint didn't
  exist), and new **flint arrows** (by hand: wood, flint, fiber -> 3; 8 damage, between stone 6 and a crossbow bolt) are
  knapped in the hands. Tuning `gather.flint`.
- **Levistone moss on the keels.** Why: Aaron (r-moss): "Yes add the moss to collect. Make it look good." Beside every
  keel outcrop's levistone a lump of the same stone floats on its own lift over open air, overgrown with moss
  (`WRSkyMoss.cpp`): velvet cushions crowding its top (26, set by the golden angle so they never fall in rows), a ragged
  skirt round its waist, 22 old-man's-beard strands hanging under it with side strands, blue crystal points on its
  keel. It bobs and turns slowly and its beards swing under it, every frame near a camera; at night the beard tips, a
  few flecks and the crystal glow cyan and a dim cyan light falls under it. Hold E 2 s to peel a mat: 4 levistone moss,
  ripe again for you after a game day. It is the Cloudback's favourite food (first in its list, each lasts x1.5 as
  long: `creatures.json foodValue`). Tuning `skyWorld.moss`.
- **Food is eaten with the right hand, from the quick-use bar.** Why: Aaron (r-lefthand) chose the other choice,
  Monster Hunter's: "Food should be on the item quick use or other toolbar. Not equipped in one of the hands to eat."
  The right arm now brings the food to the mouth (the eat pose mirrored, `WRHeroAnimInstance.cpp`; the food at
  `hand_r`, its far end tipped toward the left); the weapon or tool in that hand is put away for the use and comes back
  after (`WRHeldFood.cpp`), and the left keeps its shield or lit torch (the torch stays carried at the chest through a
  meal). Food, drink and potions go on the quick-use bar by themselves when picked up (as before, while a key is free),
  are used with one press of their key, the pad's belt button or the item wheel, and are never equipped. The item card
  now says where: "Key 4 on your bar to eat it", on a pad "Belt slot 4: D-pad down picks it, Y to eat (or hold D-pad
  right: the item wheel)", or "Not on your bar: drag it onto a slot below".
- **Packing up a siege engine is a held Interact.** Why: Aaron (r-packup): "Figure it out and make sure it's the best
  cook it can be." Dodge twice was a dodge button doing a building job, easy to fire by reflex and invisible on a pad.
  Research (Rust's pickup, ARK's and Conan's hold-E menus, Valheim's deconstruct, Fortnite's and Palworld's held
  destructive actions; our own tap/hold Interact on tames and code-lock doors): now at your own (or your clan's) engine,
  on a post or beside it, a tap of Interact still takes a post or steps off, and holding it 1.5 s packs it up, with a
  brass bar filling under the prompt (`FWRPlayerUI::SiegeKey`, `siege.packHoldSeconds`). The prompt says it before you
  try ("Take the left handle · Hold: pack up", or the reason: "Too damaged to pack up (62%, needs 90%)", "Someone else
  is on it", "Under attack: not now"). The server times the hold itself (`siege packbegin` / `pack` / `packcancel`,
  `AWRSiegeEngine::PackBlock`): letting go early, walking off, a hit on the engine since the hold began
  (`LastHitAt`, replicated) or being staggered or in a fight packs nothing. Dodge on a post no longer packs. Same on
  mouse and keyboard (E) and pad (X).
- **Siege engines on PvE worlds, and NPC strongholds to practise on.** Why: Aaron (r-siege-pve): "Allow it to practice
  siegeing on NPC strongholds." Every engine can now be built on any world. On a PvE world engines still never hurt
  players, their tames or their buildings (a trebuchet stone skips players; `MayRaid` keeps the PvP rule for player
  pieces), and players can't hurt engines; what they can break is a stronghold. Two forts stand on the Old Island
  (`Data/strongholds.json`, sited by `Tools/terrain/strongholds.mjs` on the flattest open ground near their design
  point, clear of camps, arenas, shrines, villages, places and kit, off lava and ice, with a gentle 40 m approach in
  front of the gate for engines; every piece's ground height written from the heightmap):
  **Emberwatch** on the Ash Plains (the Forge-wardens' watch, cinderfangs and a magmaw in its yard) and **Rimehold** on
  the Snow Flats (the whalers' winter fort, gloomhowls and a rimeclaw). Each is built of the game's own pieces
  (`WRStronghold.cpp`): a 16-segment palisade ring (11 m) with a barred gate, two gate towers with a **bolt turret on
  each deck** (no power or bolts needed; it shoots survivors and their tames within its 30 m on every world, never the
  beasts, so a trebuchet stands off at 40 m and a ram's crew gets under the walls), a stone keep on four foundations
  with a reinforced door and a **war chest** inside. Gates and doors are barred ("break it down"); the chest opens
  once the keep's door, a keep wall or its floor falls ("Emberwatch's keep is breached: its war chest is open", dust
  and a crash). A tower falling brings its turret down; a foundation falling brings what stood on it down. The beasts
  come back while it stands and nobody is near; once it has fallen and nobody has come within 150 m for 12 game hours
  it stands again whole, its chest refilled. What is broken, when it fell and what's left in its chest are saved
  (`strongholds` world document). Each fort is on the map and the discovery banner as a landmark, tells its story to
  whoever first comes up to it, clears the island's trees and rocks off its ground on every machine
  (`AWRDressing::ClearCircle`), and nobody may build within 15 m of it. Tuning `strongholds`, `siege._pack`.
- **The Ancient forest's ground is real forest floor.** Why: Aaron (r-forest-ground) switched from the flat-colour
  runtime ground: "We already have the electric dreams env pack. Can't we use that to create an incredible forest biome?
  Or take some lessons we learned from Trails?" The Electric Dreams pack is not on this PC (it was studied on the
  laptop and removed; its lessons are in TrailsResume/ELECTRIC-DREAMS-NOTES.md), so its lessons and Trails' own forest
  scans are used, on the runtime ground (a 64 MB landscape import can't cut the Hollow Root's openings and would cost
  Raven's LFS for no visible gain: the card's "better ground texture" is the material). `M_ForestGround`
  (`Tools/terrain/build_forest_ground.py`) mixes six textured layers per vertex: **leaf litter, forest soil and moss**
  (Trails' CC0 ambientCG scans, 1K colour + height + normal, `Content/Terrain/Forest`) and the MW pack's **grass, stones
  and sand**, **height-blended** so moss fills the litter's hollows and stones stand out of the sand at every border
  (not an alpha fade), with a second litter scale and a 31 m wash so nothing tiles, MW rock on the steep ground
  (33-47 degrees, side-projected), the sub-zone's palette kept as a gentle tint, and the land's rain (Wet). **Every
  contact is hidden** the way Electric Dreams hides it with dirt and moss decals, but for every mesh at once: within
  70 cm of a boulder, root, log or trunk (the global distance field) the ground goes to damp moss. The mix comes from
  the data (`Tools/terrain/forest.mjs` zone and surface `layers`, e.g. Old-Growth Groves litter 62 / moss 28 / soil 10,
  the Meadows grass 72, river beds stones 85, trails trodden soil 82; `FWRLandDef::HfLayers` blends them across sub-zone
  edges like the colours, trades litter and moss in noise patches so no stretch is one even mix (Electric Dreams'
  clustering), and grows moss on the damp ground beside water (Trails' creek-bank strip), into UV channels 1-3 of each
  chunk). The heightfield is unchanged (`forest_ground.bin` byte-identical). Credits in `Docs/CREDITS.md`.
- **Kyrra's Tempest stoop is a real stoop.** Why: Aaron (r-kyrra) kept the built dive: "Try it, make it good." Before,
  she dropped from wherever she hovered (often low and shallow). Now, as a peregrine does: through the wind-up she climbs
  to a fold point 9 m up (at least 18 m over you) and 6 m back off her line, eased in and out with her wings beating
  hard (`FWRSkyBoss::TickWindup`, wired into `AWRBoss::TickAttack`); at the fold (72% of the wind-up) the line locks on
  where you stand (it never homes after), her wings fold, she screams and a streak leaves her head; she hangs aimed for
  the last moment, then comes down the locked line steep onto her shadow. On the ground the 4 m dust ring rolls out
  and she **mantles**, wings spread low (the Grounded and Mantle looks), for her 1.6 s bring-down window (x1.25 taken),
  then lifts. Tuning `bosses.kyrra.stoop*`.
- **The Sunwatch lens stays in the bag, and the compass says what the storm is doing.** Why: Aaron (r-lens) kept it
  in the pack: "Figure it out, best user experience is priority 1." No slot juggling for a passive tool (Breath of
  the Wild's sensor); and the compass no longer just vanishes in the belt or a sandstorm: its ribbon gives way to
  "Sandstorm: no sun to read · A Sunwatch lens in your bag shows the sun through it", and while the lens (or your
  Scarab digger) is what keeps it, a small gold line under it says so ("Sunwatch lens: the sun through the sand"):
  `WRDesertHz::CompassState`.
- **Kept and checked:** wall recoil (r-recoil, "Try it.") is on (`WRAbilities.cpp` BladeSweep's wall test, one switch
  `combat.recoil.enabled` turns it off if the corridors feel bad); the sky trophy talismans keep one clear effect each
  (r-talisman, "Choose what's best": 50 of the 56 talismans have one effect, each wired: `vsAirborne`
  `WRCombatLibrary.cpp`, `stillPoise` `WRCombatLibrary.cpp`, `glideStamina` `WRSkyAir.cpp`). Nothing in this lane shows
  music or asks you to play to it.


## 0.8.0: the crafting cook pass (hands-on crafting, the workshop at work, crafting from your chests)

Aaron (lane cookpass-crafting: requirement ledger, research, grades and plan in showcase-notes cooks/cookpass-crafting.md).
Compiled (editor target); not played here (Aaron and the testers test, F8).

- **Crafting by hand is a timed work in the hands.** Why: hand recipes were made instantly and invisibly, mid-swing and
  mid-roll (grade G1; RDR2 crafts in Arthur's hands). Now each takes its recipe seconds (`craft.hand`), committed like
  eating (`State.Drinking`: no guard, roll or swing, a slow walk), its inputs taken as it starts and given back if a
  stagger, freeze or death interrupts it; an order of N is worked one after another, with a Stop button on the crafting
  screen (`craftstop`). The hero knaps (a hammerstone on a flint core, two blows a second, a click and stone chips each)
  or twists fibre between the hands; every machine sees it (`AWRCharacter::Work`, `FWRCraftWork`, `WRCraftWorkLook.cpp`,
  the `Work` pose layer in `FWRHeroAnimProxy::PostLayers`).
- **Your hands at the station.** Why: ordering at a station was a menu click; nobody ever worked anything (G3; Palworld's
  work, Valheim's crafting motion). Order at a forge, armorer, workbench or alchemy table (or open its screen) with your
  order first in its queue and the hero walks to its work spot (real locomotion, your stick takes over) and works it:
  hand hammer and tongs at the forge's anvil (1.5 blows a second, a ring and sparks on each), a quicker planishing hammer
  on the armorer's block, a plane along the board on the bench (shavings), a pestle round the mortar at the alchemy
  table. While you work it the order runs x1.25 (`craft.work.handsOn`; the screen says "Your hands at it: +25%"); walking
  off, a hit, a swing or someone else's order next ends it, and the station carries on by itself.
- **The workshop shows its work.** Why: a forge glowed the same idle at noon as working at night, nothing lay on an
  anvil or bench, finished goods waited invisibly, the alchemy "table" was a tray on the dirt and the forge had no anvil
  (G2, G4, G5). Now (`WRStationShow.cpp`, measured on the station models): the forge has its **anvil on an oak stump**
  a long step from the fire (collides, shown in the build ghost); its coals are **banked** idle (a low breathing glow),
  **roar** at work (full light with a flicker, sparks off the bed, smoke from the flue); the **piece being made** (a blade
  blank, a head, a spearhead, an ingot, a ring, a cog...) glows in the coals, or on the anvil under your hammer cooling
  from orange to cherry red and flaring at each blow, and is quenched with a hiss and steam as each one finishes; finished
  goods wait on the anvil, the armorer's block (plates, domes, cuffs, greaves, hide panels, talismans), the bench (tools,
  arrows, boards) and the alchemy table (potions in their vials). The alchemy table now **stands on an oak trestle**
  with a stone mortar and pestle on its front, steam and a simmer while it brews. The charcoal kiln and the bloomery
  smoke while they burn.
- **Crafting pulls from your chests.** Why: building already paid from your chests within 20 m in your claim; crafting
  made you carry ore to the forge by hand (LATER-COOKS 17; Enshrouded's base chests). Recipes now count and take your
  bag first, then your chests near the station (by hand: near you) in a claim you share (`WRBuildStock::InChestsExact /
  TakeExact`, `FWRCrafting::Have`); each cost on the crafting screen says how many are in chests. Repair and upgrade
  costs pay the same way.
- Checked (no change needed): no music is shown or played to anywhere (Aaron 11-15); the set-complete moment
  (LATER-COOKS 147) was already built (`gear.setComplete`, the doll's flash).
- Data: `tuning craft.hand`, `craft.work`, `craft.show`, `farm.show.smoke.charcoal_kiln / bloomery`; `recipes.json "work"`
  (knap / twist) overrides the hand kind; fx `forge.bed`, `craft.sparks`, `craft.chips`, `craft.shavings`,
  `craft.quench`, `alchemy.steam`; sounds `craft.anvil`, `craft.tap`, `craft.knap`, `craft.plane`, `craft.grind`,
  `craft.quench`, `forge.roar` (Freesound CC0 recordings cut by `Tools/audio/build_craft_audio.py`, credited in
  `Docs/CREDITS.md`).

## 0.8.0: the multiplayer cook pass (cookpass-multiplayer)

Aaron 11-13: built features get the full cook pass. The requirement ledger, research, grades and plan are in
showcase-notes cooks/cookpass-multiplayer.md. The editor target was compiled after each part; nothing was played here (Aaron tests).

- **Part A: doors swing on their hinges.** Why: the leaf jumped 90° in one frame (the BAR's "never snap"), always
  to the same side even into the person opening it, it could be walked through when open, and the shutting sound
  played on the press. Now the leaf turns about its hinge on every machine (`AWRBuildPiece::OnRep_Door` / `Tick`,
  tuning `door`). Pushed open, it slows into its stop at 90°, a little past it, and settles back. Pushed shut, it
  speeds into the frame, and the latch sound plays as it meets it, with a 1.5° rebound. A gate leaf takes 1.6 s, a
  door 0.9 s. A door turned back mid-swing goes from where it is. It **swings away from whoever opens it** (the keypad
  and the code breaker too). If someone stands on that side it swings the other way, and if both sides are taken it
  says "Someone's in the way". It won't shut on a body in its swing or in the doorway ("Someone's in the doorway" /
  "Step back: you're in the door's way"). It collides when at rest, open or shut, never while it moves. Doors seen
  for the first time are drawn as they are. Tested by compiling.
- **Part B: offline raid protection arms instead of switching on.** Why: protection started the instant the last
  clanmate logged off, so logging out mid-raid shielded the base (ARK's lesson: its protection waits 15 min). Now a
  claim is protected only once none of its owners is on, `server.offlineArmMinutes` (15) have passed since the last
  of them left, and `server.offlineQuietMinutes` (10) since its last attack. It ends the moment one logs in
  (`FWRSocialRules::ProtectionFor`). Leaving times come from this session or the account's last seen (now also written
  on logout, `WRIdentity::NoteLeft`), never earlier than the world's start, so a restart isn't a free arm. Any hit from
  outside the owners restarts the quiet time (the totem's `LastAttackedUtc`, saved). Upkeep decay is no longer reduced
  by protection. The Claim tab says the live state ("Unprotected: one of you is home", "Arming: protected in 11 min",
  "Protected: 75% less damage while you're all away"). A raider hitting a protected claim is told so once a minute,
  "Protected (75%): its owners are away". Two new rows in the world settings (Protection arms after, Quiet time after
  an attack), and both keys are in every preset. Tested by compiling.
- **Part C: chat channels.** Why: chat was one global channel with an 8-line memory and no limit: no clan talk, no
  whisper, no talk to the people beside you, and a client could flood everyone. Now there are **Everyone**, **Nearby**
  (40 m, `chat.localRangeCm`), **Clan** and **whispers** (`/w name`, `/r` replies), in `AWRPlayerController::ServerChat`
  (the channel rides at the line's start, so the pad keyboard types them too). The chat line has a channel chip: click
  it or press Tab for the next channel, which is remembered. Each channel's lines have their own colour on the HUD
  (`chat.colors`, sRGB): "[Nearby] Mira: ...", "[Clan] Mira: ...", "Mira whispers: ...", "To Mira: ...". The server
  keeps a line a second (5 at once) per player, and refuses with a reason: not in a clan, nobody by that name, nobody
  near enough to hear. 50 lines are kept. Tested by compiling.
- **Part D: who may come in, and who runs the world.** Why: a world had no password, no player cap, no admin, no
  kick and no ban (`PreLogin` checked only the name's key). When the host left, everyone read "Lost the connection",
  and nobody was told who came or went. Now:
  - **`Saved/Worlds/<id>/access.json`** (`WRAccess`, written whole then swapped in): the player cap (2 to 16 on a
    listen world, default 8, `net.listen*`), a **password** (kept as a salted hash; the joiner's game sends a hash,
    never what was typed), admins and bans. `AWRGameMode::PreLogin` refuses, in order, a banned name or address
    ("Banned from this world (21 h left)"), a full world ("World full (8/8)") and a missing or wrong password. Three
    wrong passwords from one address in 60 s lock it out for the rest of that minute. The engine's own cap is set to match.
  - **The Hosting page** in Choose a world (a new Hosting button): players with − / +, password Set / Remove, admins
    (Remove) and bans (Unban), then Save.
  - **Joining:** when a world asks for its password, the Disconnected card shows a password box and Join (Enter
    works; on a pad A opens the keyboard). The password is kept only for this run, for Rejoin. A refusal reads as the
    world said it, and only a ban has no Rejoin.
  - **The players list** (the Clan tab's right column): each player's live ping (green / amber / red), Host and Admin
    chips, and for the host or an admin **Kick**, **Ban** (24 h / For good / Cancel), plus **Make admin / Remove
    admin** for the host, and a **Banned** list with Unban (`admin ...` commands, all checked on the server: nobody
    kicks the host, admins can't remove admins). A kicked or banned player's card says so and by whom.
  - **Arrivals:** everyone else reads "Mira washed ashore" (new to the world), "Mira is back" or "Mira left".
  - **The host leaving** (Main menu or Quit) with others here tells each of them first and saves everyone. Their card
    reads "The host closed the world. Everything was saved", with no Rejoin. Tested by compiling.
- **Part E: what a death leaves is a satchel, not a ball.** Why: every dropped bag (a death's belongings, a broken
  chest's contents, loot, overflow) was an engine sphere with the basic-shape material (a primitive). A souls bag had
  no light, the compass didn't say how long it would wait, and a restart lost it. Now `AWRLootBag` is modelled in code
  (`WRLootLook`, the tool kit's lathe, loft and tube; no engine shapes) by kind:
  - **a death**: a rolled fur bedroll whose layers spiral at its ends, two straps with bronze buckles (one fallen loose
    across the ground), a hide satchel slumped against it with its flap shut by a bone toggle, and a cord-tied pouch
    and a stoppered waterskin spilled beside it;
  - **a broken chest**: a nailed crate with its front stove in (boards fallen out, one hanging from a nail), its lid
    leaning on its back, a burlap sack against its end and a few lumps rolled out;
  - **anything else**: a hide sack tied at the neck, with a rolled fur bundle.
  Each settles onto whatever is under it (floor, rock or ground), tilted to the slope, with a turn of its own. A souls
  satchel's owner, and only its owner, sees a soft column of light 6 m tall over it, in their main path's colour,
  breathing slowly, out to 200 m, with a small light at its foot (`death.beacon*`). The compass marker says how long
  the belongings will wait ("Your belongings · 40 m · 24 min left"). A death's belongings are saved with the world
  (doc `bags`) and come back after a clean restart with the time they had left. Taking from one saves the taker and
  the bag at once, so a crash can't hand them out twice. Tested by compiling.
- **Part F: wake at your Hearth.** Why: FULL-GAME lists the Hearth as a place to come back to, but you could only
  wake at beds and camps. Now every unbroken Hearth of yours or your clan's is on the death screen's list (after your
  beds, before the camps, with the flame glyph): "Your Hearth at Ashen Ford" or "Mira's Hearth". You stand up 1.6 m from
  the fire, facing it, on the first of eight spots around it that has room and ground (else on top of its piece).
  After you wake there it rests 5 min for you (`beds.hearthRestSeconds`). A broken Hearth is cold and isn't offered. Tested by compiling.
- **Part G: claims keep their distance and have names; worlds can be put back.** Why: claims could nest, and an
  upgrade could grow into a neighbour's (only the current radius was checked), claims had no name, and the hourly
  backups existed with no way to use them.
  - Totems now stand at least two full-upgrade radii plus 10 m apart (`AWRClaimTotem::SpacingWhy`, `claims.gapCm`),
    checked by the server and on the build ghost before you place ("Too close to a claim").
  - The Claim tab has the claim's **Name** (owner and clan type it: Enter or Save name; `claimname`). The name is
    used on the Hearth's wake line and in raid alerts ("Raid: Brann is attacking Ashen Ford, 120 m north of you").
  - **Backups** in Choose a world lists the world's snapshots, newest first (when, kind, size). **Restore** asks
    once, keeps the world as it is now as a "before a restore" backup, then puts the snapshot back
    (`WRStore::ListBackups` / `RestoreBackup`; refused while the world runs).
  - Shipping builds now let the `admin` and `claimname` commands through (the list of allowed gameplay commands). Tested by compiling.
- **Spot-check fix:** a dedicated server's default cap is `net.dedicatedDefaultPlayers` (32) until its `access.json`
  sets one; a listen world's is still 8. Tested by compiling.

## 0.8.0: building and raids cook pass (cookpass-building)

Aaron 11-13: built features get the full cook pass. Research, grade, requirement ledger and plan in showcase-notes
cooks/cookpass-building.md. Compiled (editor target) after each part; not played here (Aaron tests).

- **Part A, the build mode.** Why: on a pad RB placed and RT turned (the spec is RT place, LB / RB turn), the D-pad still
  fired abilities while placing, nothing copied a piece, the bar always opened on Foundations, its chip said
  "need 3 wood" (an item id), and costs counted only the bag. Now: the pad's build mode (RT place, LB / RB turn 22.5 deg
  or the grid's step, held they repeat every 0.12 s; D-pad left / right the previous / next piece of the category, up
  the next category, X copy; the keys panel shows them); copy for everyone (middle mouse / `BuildCopy`: the piece you aim
  at, turned as it is, or why you can't build it); a **Survival** tab first (workbench, storage chest, lean-to, bedroll,
  torch, campfire, claim totem) that the bar opens on until you own a claim, then the tab you used last; the chip says why
  in 1 to 4 words ("Needs support", "Missing 3 Wood", "Someone's claim", "Blocked"...) with the whole reason under it;
  **your chests within 20 m inside your claim pay** toward a piece (cards say "you have 12 (30 in chests)"; the server
  takes the bag first, then the nearest chest). New piece: the **lean-to** (wood 10, fiber 8: two forked uprights, a
  lashed ridge pole, five rafters dug in, seven rows of conifer boughs laid bottom-up, a wind-block log; you crawl in under
  its sloped roof, and it counts as a roof for a bedroll's rest and comfort). Tested by compiling.
- **Part B, every path raids.** Why: only Fire/Frost spells and bolts touched buildings, so the raid table's lightning
  x1.5 on metal, spore x1.5 on wood, void x1.25 and arcane x1.25 on stone did nothing for area casts. Thunderclap, Arcane
  blast, every Starfall star, Corpse explosion, Collapse, Maw of the void, the Sunburst column and each second of Blight's
  rot now hit the buildings in them too (`FWRRaiding::SplashPieces`: spell share x the path's multiplier, never your own
  or your clan's, nothing on PvE worlds, the claim's bell rings). Blood boil (it bursts inside wounds) and the healing /
  pulling water fields stay off walls by design. Tested by compiling.
- **Part C, the body on a ladder, and hot springs.** Why: a climber hung in the idle pose on a siege ladder; the bath
  could only go by lava though the tundra has the Steam Ground. Now the climber goes hand over hand: one hand reaches a
  rung while the other foot steps up, one cycle every two rungs, timed by height so it stops when you stop (tuning
  `anim.climb`); the same pose layer has push / crank / aim poses for siege crews (used by part D). The hot spring bath
  also stands inside a hot spring (the Steam Ground, `building.hotSpringKinds`). Tested by compiling.
- **Part D, siege engines.** Why: FULL-GAME 7's "explosives, raid tools, siege weapons" row and biome-crystal 2.21.5 had
  no siege engines, so stone and metal bases could only be blown with charges and haulers had no ram to push. Three
  engines, each an item you stand in front of you (workbench at Hearth 4) and crew at its posts (Interact; the stick,
  Attack, Block and Dodge work the engine; on a pad the same buttons), every part modelled and moving on its mechanism
  (`WRSiegeLook.cpp`; real rams, trebuchets and ballistae measured, cooks/cookpass-building.md 1.3):
  - **Battering ram** (steel plate 6, heartwood 10, hide 8, rope 4; 2,000 HP, wet-hide roof 800): a heartwood log with a
    steel cap hung on two parallel chains from the ridge of a wheeled shed (solid plank wheels on iron axles in bearing
    blocks, rafters, lapped hides); two at the rear handles (or one with a harnessed hauler, Block) push it at 1 m/s, its
    wheels turning by the ground covered and its body pitching to them; hold Attack to draw the log back 35 deg on its
    chains, let go and it swings as a damped pendulum: 250 at a full draw to a door or gate at the bottom of the arc
    (walls refuse), and it bounces back off what it hits. Blows from above land on the roof first.
  - **Trebuchet** (wood 60, steel plate 6, rope 10; 1,500 HP): base timbers, a turntable on rollers, two A-frame towers,
    a 7.5 m arm on an iron axle, a hinged box of stones, a sling on a release pin, a winch with capstan wheels and a
    ratchet whose pawl clicks every tooth. The winch crew holds Attack 10 s to wind the arm down; the aimer turns it
    (10 deg/s), sets the pin (20 / 40 / 60 m), loads a siege stone (workbench: 25 stone) and throws: the weight falls,
    the arm swings up past upright and rocks back, the sling whips round and lets go at the pin's angle. The stone's
    whole flight is drawn for everyone within 150 m while it's cocked and loaded and in flight; it never homes. 500 to the
    piece it hits, half to others in its 2 m footprint, 80 to anyone under it (ApplyHit; the crew's clan spared); a stone
    breaks an Aegis dome.
  - **Ballista** (steel plate 8, wood 30; 800 HP; any world): a steel bow on a stock on a swivelling yoke over a tripod.
    Look to aim (it follows at 60 / 30 deg/s), hold Attack to draw with the windlass (2 s, a bolt goes in the groove),
    let go: a red aim line for 0.9 s that everyone sees, then a straight bolt at 60 m/s, never homing, 220 (players
    take the PvP share); Aegis stops it.
  Engines are broken by weapons (a quarter), charges, fire pots, spells, stones; they leave a third of their materials;
  the owner packs one up (Dodge twice, at 90% health); unattended for two hours one falls apart; they're saved with the
  world. Siege engineer (Engineering 100) is live: engines you build hit 20% harder. The ladder climber and the crews
  use part C's poses (push, crank with the crank's real angle, aim). Tested by compiling.
## 0.8.0: the survival cook pass (eating and drinking in the hand, waterskins that fill, the body's warnings, the kitchen at work)

Aaron (lane cookpass-survival: requirement ledger, research, grades and plan in showcase-notes cooks/cookpass-survival.md).
Compiled (editor target); not played here (Aaron and the testers test, F8).

- **Survival (1): eating and drinking are a committed use, with the food in your hand.** Why: food was eaten instantly from
  the bag with only a sound, mid-swing, mid-roll, invisible to everyone (grade G1); potions played the spell-cast clip with
  no bottle (G6). Elden Ring's flask and Monster Hunter's two bites make using an item a decision you can see.
  - `UWRInventoryComponent::StartConsume` (food and drink): the potion's frame: refused riding, staggered, frozen or rolling;
    `State.Drinking` for `food.eat.seconds` 1.5 / `food.drink.seconds` 1.1 (no guard, roll or swing, slow walk; creatures
    that read item use read it); taken as it starts, its worth (hunger, water, Sated, brew, the shared meal) lands at the
    swallow (`landsAt`), lost if a stagger, freeze or death comes first. `ApplyConsumable` holds what eating gives.
  - `AWRCharacter::MulticastConsume` (`WRHeldFood.cpp`): the food itself in the left hand, modelled in code from
    `Data/food_look.json` (`FWRFoodLook::Build`: a roast haunch on its bone, a fish in its own colours, a full wooden bowl,
    a scored loaf / flatbread / lidded pie, a handful of berries, a fruit or root, a skewer, a dried strip, an egg, a cake,
    a mushroom, the stitched waterskin, a clay jar, a corked potion vial); the hero's left arm brings it to the mouth
    (`FWRHeroAnimProxy::PostLayers`, tuning `food.pose`): two bites with the head dipping to meet them, or a long pull with
    the head tipped back; a shield or torch in that hand is set out of sight meanwhile. Recorded bites, chews and a
    swallow (Freesound CC0: Anthousai, stevielematt, Stasser; `Tools/audio/build_survival_audio.py`).
- **Survival (2): the waterskin fills at water.** Why: it was a one-use item made from hide; the spec's first hour fills it
  at the river (G2; Conan Exiles' skins, Green Hell's bottle). Drinking a waterskin leaves an `empty_waterskin`
  (`items.json "returns"`); the workbench makes an empty one; recipes and the cooking pot that use a waterskin as water
  give the skin back. At the sea's edge, a well or a running irrigation channel, E drinks while you're thirsty and, once
  you've drunk your fill, fills every empty skin you carry (`UWRWaterSubsystem::DrinkHere`, `items.json "fills"`, a kneel,
  `water.fill` glugging from asagatov's CC0 recording); the prompt says which ("Drink" / "Fill 3 waterskins"). The eel-skin
  waterskin works the same. New icons for the empty and eel skins (`Tools/art/make_waterskin_icons.py`).
- **Survival (3): the body warns before it harms.** Why: hunger and thirst ran down silently and the two-minute grace before
  health drains was invisible (G3; Red Dead's growl, Don't Starve's "I'm hungry", Subnautica's warnings). Notices at 25
  ("You're getting hungry"), at empty ("Starving: eat within 2 minutes or you start losing health") and when health starts
  going, once per crossing (`UWRStatusComponent::TickSurvival`, tuning `food.warn`); under 20 your own stomach growls and
  your dry throat swallows every 45-75 s, heard only by you (`AWRCharacter::TickBodyNeeds`, Freesound CC0: Breviceps,
  UnderASpell, Stasser); an empty meter's ring pulses on the HUD.
- **Survival (4): a sleeper breathes; a torch is carried at the chest.** Why: a sleeper held the death clip's last frame (a
  body on the bed) and a torch hung by the knee (LATER-COOKS 134, 139). The held lying pose now breathes (the chest rising
  at `rest.breathHz` 0.22) with the head turned to one side; a lit torch is carried with the left arm raised (tuning
  `lights.carry`), lowered for swings, aiming, guarding, swimming and riding. A real lie-down clip is still wanted.
- **Survival (5): the kitchen shows its work.** Why: the spit stayed bare while meat cooked, the pot never steamed, the
  smokehouse and oven never smoked and a finished dish waited invisibly (G4, LATER-COOKS 140; Valheim's cooking station).
  `AWRStation::TickKitchenShow` (`WRKitchenShow.cpp`, every machine that draws, from the replicated queue and tray): the
  meat, fish or skewer being cooked hangs skewered on the campfire's spit, turning (`farm.show.spitTurn`) and browning from
  raw to cooked in eight shades as the job runs; what's done waits on a flat river stone beside the fire ring (the oven's on
  its hearth slab by the mouth); the pot's copper lid sits on the rim under a new arched iron bail (the chain now hangs
  from the tripod to the bail's crown) and chatters up on its steam while it cooks, steam leaving at its edge
  (`fx kitchen.steam`) over a simmer (`cook.bubble`); a working smokehouse breathes smoke from its ridge vent and an oven
  from its chimney (`fx kitchen.smoke`). Only within `farm.show.range` 40 m of the camera; no server cost.
- **Survival (6): crops move in the wind.** Why: plants stood rigid in a calm or a thunderstorm (G5). Each of a plot's nine
  plants is its own mesh about its base (`AWRBuildPiece::PlantMeshes`); `FWRFarmLook::TickSway` leans them downwind by their
  growth, a gust rolling across the plot by position, a slow second wave, harder in a thunderstorm, blizzard or gale
  (tuning `farm.sway`); only plots within 30 m of the camera move.
- **Survival (7): a pen reads at a glance.** Why: a penned animal at an empty trough looked exactly like a fed one
  (LATER-COOKS 140; Stardew's animals). New creature mood `Hungry` (head hung low, shoulders sagging, a slow listless sway);
  `TickPen` marks its animals each pass and `AWRCreature::SetMood` turns their idle mood into the pen's: hungry at an empty
  trough, a 4 s graze in every 16 at a full one (`farm.pen.grazeEvery / grazeSeconds`).
- **Survival (8): wet.** Why: rain and swimming did nothing to you (LATER-COOKS 135, world-map W1). Open rain or the water
  you're in makes you Wet until `wet.drySeconds` 60 after (8 s by a warding fire); while wet, fire damage x0.8 (`ApplyHit`),
  a burn builds x0.7, frostbite x1.15, shock x1.2 (`AddStatusBuildup`); the HUD's conditions show "Wet · dry in 0:42" with
  what it does. No temperature meter (Raven's rule): it's a short condition with a clear counter (a roof, a fire).
- **Survival (9): greenhouse glass.** Why: the glazing wore the ice material (LATER-COOKS 140). `M_WindowGlass`
  (`Tools/terrain/build_glass_material.py`, `/Game/Wildreach/Materials`): old crown glass, a faint green-grey cast rippling
  across the pane, nearly clear face-on and mirror-bright toward grazing angles, smooth with a sharp glint; tuning
  `farm.glassMaterial` (ice if it's missing).
- **Music check (Aaron 11-15):** nothing in the game shows the music or asks you to play to it (no staff, notes, beat
  markers or rhythm prompts exist); the soundtrack's smooth switching stays as it is.

## 0.8.0: the testers' god mode (Aaron, Raven and Colin only)

Aaron 11-15: "I need to have a god mode in Wildreach so I can test everything. This is something that should only be
available to Aaron, Raven and Colin and just for testing." (lane build-godmode: research, requirement ledger and plan in
showcase-notes cooks/build-godmode.md). Compiled (editor target); not played here (Aaron tests).

- **Who** (`WRGodAuth`, `WRGod::Challenge / ReceiveProof`). Why: god powers must exist only for Freedom35's three
  developers, decided by their Freedom35 accounts, never by a name, a PC, a file or a flag anyone could copy. At login
  the server sends each connection a nonce (`ClientGodChallenge`); a tester's game reads the PC link Freedom35's
  updater already keeps (`%LOCALAPPDATA%\Freedom35\pc-link.bin`, DPAPI, the same sign-in You're the Cupcake uses: no new
  button or code) and asks the site (`POST /api/pc/tester`, freedom35-studios `_lib/testers.js`) for a proof: an Ed25519
  signature over the account's opaque key, the tester's first name, a hash of this PC's identity token and that nonce,
  10 minutes. The server checks it against the public key compiled into the game (the engine's OpenSSL) and marks the
  player a tester (`UWRGodComponent::bTester`, replicated). The allow list is the site's `game_testers` table (Aaron,
  Raven and Colin's two accounts; `node tools/testers.mjs` there). A game not run through Freedom35 asks nothing.
- **Everyone else**: no panel, no key (the F9 row shows only to a tester), no pad stop, no badge; `god ...` commands are
  refused and logged (`GOD refused ...`). **The old testing commands** (`tp`, `give`, `spawn`, `hour`, every
  `<system> dev ...`; `WRGod::IsDevCommand`) now need a verified tester in a packaged game too (until now any player's
  console could run them); editor runs and the test scripts are unchanged.
- **The powers** (`WRGod::Run`, every one a server command that re-checks the flag): invulnerable (blows land, no
  health lost, death refused: `ApplyHit`, `AWRCharacterBase::Die`), endless vitals (stamina, the path bars abilities spend,
  hunger, thirst; corruption and build-ups empty), one-hit kill, fly (camera pitch, Jump rises, Dive / B sinks, Sprint
  doubles, speed x0.5-10) and pass through walls, unseen (`PickTarget`, the bosses' pick and wake), heal, clear
  statuses, revive where you fell, kill everything within 40 m (as your kills), travel to any land, boss arena, shrine,
  village, camp, portal, cave, pass, landmark, hidden tube or player (built by the server from the world's data) or your
  map waypoint, spawn any of the 207 creatures and bosses (x1-10, tamed to you), any item in any amount, an armour set
  (or its Ascendant), any recipe's result or materials, every blueprint, a builder's kit, the Hearth's tech level, any
  path as main / subclass with points / max / unlearn, life skill levels, the hour, each land's weather, every event and
  invasion, freeze every creature's mind, quest steps (back, complete, reset, finish) and every shrine found;
  hitboxes and aggro lines on your screen. Seasons aren't in the game (Dream tier), so nothing shows for them.
- **The panel** (`WRUIGod.cpp`, F9; the pad's last journal page): the stone window, seven pages (Self, Travel,
  Creatures, Items, Progress, World, Quests), search boxes and chips, every piece a button for the pad. **The badge**: a
  GOD tab on the left edge over every screen listing what's on; others see "GOD · <name>" over a tester's head.
- **Just for testing**: using anything marks the character a test character for good, and world changes mark the world
  (`Saved/Worlds/<world>/tested.json`, `UWRGodWorld`): no achievements (`Unlock`) and no kill-time records
  (`WRRecords::Note`) from a test character. Public worlds (a dedicated server not on a `god.privatePresets` preset,
  unless started with `-wrtestworld`) refuse god and testing commands. F8 reports carry `godMode` in their context.
  Numbers in `tuning.json god`.

## 0.8.0: the combat cook pass (the blade's real path, hit feel, bars, tells, fronts, projectiles)

Aaron (lane cookpass-combat: requirement ledger, research, grades and plan in showcase-notes cooks/cookpass-combat.md).
Compiled (editor target); not played here (Aaron and the testers test, F8).

- **Combat (1): the blade's real path.** Why: a survivor's swing hit with a straight 45 cm tube from the body's middle for
  its whole strike, so a slash that visibly passed a wolf at your side missed it, a body ahead was hit on the first
  frame though the blade reached it last, and a spear's point or a hammer's head was no different from the haft (grade
  G1; combat.md 2.4.3 had called for the blade path but it was never built). Elden Ring's blades hit along their animation.
  - `FWRBladePaths` (`WRBladePath.cpp`) samples the hero's own light / heavy clip (16 poses across its strike frames,
    `anim_windows.json` trace, the frames the clip warp fits onto the active window) for the weapon socket's fist frame,
    on any machine that judges a blow (a dedicated server loads the body mesh and clips for it).
  - `weapons.json blade` per class: the live part of the modelled weapon (sword 20-95 cm r24, dagger the seax, spear the
    point only, axe / pick-hammer / great hammer the head only, greatsword 25-130 cm, scythe the curved blade off the
    snath top, fists the knuckles).
  - `UWRGA_Melee::BladeSweep`: each 30 ms sweep tests the edge from the last strike fraction to this one (the tip never
    jumping more than `combat.blade.stepCm` 20 cm) against capsules, rewound for a remote survivor; the impact point is
    where the edge touched (sparks, head strikes, parts). Jump attacks, creatures and world things keep the reach tube;
    a clip with no usable path falls back to it and says so in the log.
- **Combat (2): wall recoil.** Why: a light swing passed through stone; in Elden Ring and Dark Souls a swing clanks off a
  wall and fighting in a corridor is a choice (G2). A chain light (not a thrust) whose blade meets a wall (not the floor,
  not a node, tree, build piece, fold thing or arena piece) in the first 70% of its strike before touching a body stops:
  orange sparks and grit off the face (`fx.json hit.recoil`), a ringing clang over the block's knock (`sounds.json
  hit.recoil`), the hit clip and a pad knock, held 0.35 s (`combat.recoil`). No damage; heavies, charged, run, roll,
  jump attacks and Wildbrands carry through.
- **Combat (3): the clip you see.** Why: a swing next to a tree or node played a chop even with a wolf in front (G6). The
  chop / gather clip now plays only with no enemy within 4 m ahead.
- **Combat (4): every blow at its weight.** Why: spells, arrows, lucky crits, biome creature specials and turrets all
  landed as light blows (0.06 s stop, a 0.07 s flash, no FOV punch), and one-off bursts (frostbite, hemorrhage, shock
  arcs, the giant's-ember wave, barbs, falls) were treated as ticks with no stack at all (grades G7, G8).
  - `ApplyHit`: a blow of impact 3+ or that takes a fifth of the body's health (`fx.heavyShare`) lands heavy; a random /
    gem crit lands crit tier. A drawn and aimed shot is heavy (`WRRanged.cpp`).
  - `FWRHit::bBurst`: a burst keeps a tick's rules (no guard, i-frames or poise) but gets a heavy blow's whole stack.
- **Combat (5): hitstop and camera.** Why: a shot landing froze its archer 30 m away, chained hits stretched one freeze
  past 0.3 s, and camera trauma was squared twice so anything under a crit moved the view 0.01-0.04 degrees (G10-G12).
  Only a melee blow freezes its wielder; a freeze is capped at 0.3 s from its start; `fx.trauma` 0.17 + 0.45 w^2
  (light 0.11 degrees, heavy 0.27, crit 0.96).
- **Combat (6): you feel where you were hit.** Why: no direction cue and no hurt read at all with packs attacking freely
  from behind (G9; God of War's off-screen arcs, Ghost of Tsushima's edge). A dark-red edge (#7A0A14) on the side the
  blow came from (the bottom for behind), by its share of your health, fading over 0.6 s; ticks pulse every edge
  faintly (`fx.hud.hurt*`; off with Camera shake at 0).
- **Combat (7): the size of a blow on the bars.** Why: bars jumped straight to the new value and nothing showed your
  damage on a boss (G3, G4; Elden Ring's chunk and boss number). `SWRBar` `.Trail`: the lost part stays as a pale chunk
  0.5 s, then drains (`ui.bar`) on every vital row and the boss bar; the canvas enemy bars too. Your running damage sits
  at the boss bar's right (and the enemy bar's end) while your blows keep landing (`fx.hud.tallySeconds` 2.5 s), always
  on.
- **Combat (8): the lock mark.** Why: gold corners framed the body's middle while the camera held a lock point, so
  flicking from a head to a wing showed nothing (G5). A small warm dot on the exact point held, with a ring closing onto
  it whenever the lock lands or moves (`AWRPlayerController::GetLockAimLocation`).
- **Combat (9): fronts, so every blow lands where something is.** Why: boss rows aimed at a far spot burst a ring there
  with nothing at it (echo_warden's fork slam up to 30 m off, the avalanche at 24 m, burrow eruptions, Vulkarn's
  overhead slam past his arm), and creature bursts did the same from a body standing in plain sight (G13, G22; Elden
  Ring's ground eruptions, Monster Hunter's slam waves).
  - `AWRStrikeFront` (`WRStrikeFront.cpp`, server only, fx rows on every machine): rings (out, or closing in), lines
    running on the ground and limb arcs, hitting only where the front is, once per body; a body in the air over a ground
    front clears it.
  - A point slam aimed past the boss's reach comes down at its reach and the ground splits to the aim point
    (`bosses.eruptionSpeed` 1500 cm/s, 160 cm wide), then the row's ring bursts there; burrowing rows run a mound the same
    way. A creature `burst` from a visible body splits the ground from its feet.
- **Combat (10): tells.** Why: repeats of a string came with no glint (gaps of 0.0-0.3 s), every thrown row and dive
  laid a dark mark from the start of its wind-up, ice spikes a full frost circle, glints on buried bodies showed
  nothing, four rows coiled in under 0.34 s, and throwing rows with no glint gave no sign where the shot came from
  (G14, G15, G23-G25).
  - Every repeat shows its own glint and voice, its gap at least `bosses.repeatMinGap` 0.4 s (0 stays a volley).
  - A throw casts its shadow from the moment it leaves the hand, a dive from the drop; ice spikes show a small frost at
    the spot. A buried body's cue plays at the surface over it. Glints grow with distance past 10 m so they read at
    15 m (`creatureAI.glintNear`). Throwing rows always glint.
  - attacks.json: thornlynx paw_swipe2 0.36 s, raiju claw2 0.36, bogstalker gulp 0.4, hex_warden sickle_b 0.4.
- **Combat (11): projectiles.** Why: close spits arrived in 0.5-0.7 s (gemsniffer, wickbeetle, dromad), the Echo mimic
  flew at 1600 cm/s at where you were at release, an arcane or void spitter threw a burning glob, a void boss's lobs
  were fire, boss globs and nets couldn't be reflected while stones could, and needle_fan was one lob (G16-G19).
  - At least `creatureAI.minWarning` 0.9 s from tell to hit: a close shot flies slower (at least 250 cm/s), never faster.
  - Spits and boss lobs carry the body's own element and colour; burn / frost buildup only for fire / frost.
  - One reflect rule (`AWRProjectile::IsEnemyShot`): every enemy shot reflects except a modelled heavy lob (a boulder,
    a headstone); a survivor's own shots keep their rule.
  - The Echo mimic aims where you stood at its wind-up, at the shot cap; a thrown cone fans `bosses.coneLobs` 5 lobs.
- **Combat (12): the bosses' own moves.** Why: a dozen bespoke moves still hit everyone in an area in one tick, some with
  no tell at all (G20, G21). Each is now a front, a real body or a warned moment:
  - Ahrumet: the gnomon uproot gets a 1.2 s tell (crimson glint, the sand cracking) and swings round as an arc; the
    Noon Lock pulse gets 2 s of warning (the sun gathering, the sting, his eye flaring).
  - Thalassor's sluice surge runs across the Pound (600 cm/s). Mycelorn's root lash runs along the vein (2000 cm/s), his
    cap-falls are real slabs falling from the roof with their shadow, his rot belch follows his mouth.
  - Graveyard: the toll rolls out as a ring; the Gravedigger's clod is really thrown and buries where it lands; the
    spade's crack runs out; grave hands and lay-to-rest lose their painted circles (the soil cracking is the cue); the
    keen travels as a wave of sound.
  - Sky: Aeolith's lash shows its tail glint 0.9 s before; the barnacles are real lobs off the hump; the downburst and
    Kyrra's landing roll out as rings.
  - Lyrathis: her copies glint and strike where they aimed; the sundering flare sweeps out as a ring of light.
  - Sylvaroth's heart-trees sweep their limbs round as arcs. Vharra's heave runs along her body, her coil closes in
    from the mound's rim. Bloat's burst sprays out as a ring. The Vorhollow Gullet's walls give 2 s of visible warning
    and press inward. Vulkarn's phase-2 flood is warned 2 s ahead (the rim welling, his glint).
  - The Swamp flop, the Storm discharge and the tunnel toad's croak roll out as rings.
  - Marks: the Grey Matron's leap lane is gone, her canopy shadow and Vharra's clot shadows show from the drop / spit,
    Kharvox's dive shadow is his body's size; Kharvox's eye bolt shows its leader 0.9 s (`boltLead`), its double 1.0 s
    apart; the Hex-Warden's bolt and Vharra's clots can be reflected.
- **Combat (13): one rule for summons.** Why: the forest and fungal lanes asked the combat lane for one rule for every
  summon and boss health (LATER-COOKS). No summon counts as a tame toward a boss's health: the Spore path's summons and
  the Necromancy path's raised dead are left out of `AWRBoss::UpdateParticipants` (plants were never creatures).

## 0.8.0: the audio cook pass (all sound and music)

Aaron (lane cookpass-audio: requirement ledger, research, grades and plan in showcase-notes cooks/cookpass-audio.md).
Compiled (editor target); not played here (Aaron and the testers test, F8).

- **Audio (1): the music director.** Why: the island played 2-5 minute silences between tunes (FULL-GAME 3.3: music is
  always audible), any critter that turned on you started battle music, every change cut on whatever frame it came, a
  boss's fall faded into a minute of nothing, and boss.intro ducked the score 16 dB (the rule is 4 dB at most).
  - Always audible: `music.gap` / `firstGap` / `afterCombatGap` are breaths of a few seconds everywhere (the swamp and
    forest special cases folded into the one rule); planned silences (Dead calm, the Silent Vault, the Fall Field) stay.
  - Every duck capped at 4 dB (`music.duckMax`, `UWRAudioDirector::Duck`); dead or between lives the music dips by the
    cap and waits.
  - Threat-gated combat music (BotW): creatures on you add a weight by size and role (`music.threat.*`, a critter 0.25,
    a mini 3); combat music from `music.combatThreat` 1.0, or a blow taken while hunted, or any blow between you and
    another player (`AWRCharacterBase::HitSourceShown`, set by the hit multicast).
  - On the beat and the bar (Hades): pool rows may carry `bpm` / `beats` / `lead`; the director keeps each piece's own
    play time (paused time not counted) and holds a change until the piece's next beat (into a fight, with a drum-hit
    entry stinger `music.sting.combat[.<land>]`) or next bar line (out of a fight, the next explore piece, a boss's
    phase), capped at `music.syncMax`.
  - A boss's fall: its piece ends on the bar, `music.sting.boss_fall` plays and the land holds a 12 s planned hush
    (`music.bossHush`) before its own music returns (Dark Souls / Monster Hunter).
  - Fire and Frost places: `sub.kilnroads` / `sub.bluebelow` (`sub.<tube id>`) inside the hidden tubes (`AWRHiddenTube` route within
    `music.tubeReach`), `explore.volcanic.c` in V4 and `explore.tundra.c` in T4 / T5, and the Eruption / Whiteout
    event layers (`layer.eruption`, `layer.whiteout`) from the event's five-minute warning to its end.
- **Audio (2): spaces, mix, tells, spots, sleep.**
  - Reverb by where you are (TLOU2 / Valheim): sounds.json `spaces` (underwater, the Silent Vault dry, the Drowned
    Hall, the Coven, the Hollow Root, the Fungal halls / webs / caves, the Crystal caves, the hidden tubes, portal folds,
    caves, a built room under your own roof), applied with `ActivateReverbEffect` (`UWRAudioDirector::UpdateSpace`);
    3D sounds send to it more the farther they are, music / beds / UI stay dry; open air has none.
  - The master chain (CAL L13): a limiter at -1 dB always and, with Settings > Audio > Dynamic range on Night, a
    compressor with make-up gain ahead of it (`UWRAudioSubsystem::ApplyDynamics`, sounds.json `dynamics`).
  - Tells rise toward the strike (CAL "sound before sight"): event rows may carry `rise: [from, to, seconds]`
    (`creature.windup` and the Fire / Frost hazard tells), `creature.windup` 3 dB up over the bed.
  - Spot sounds are rows (`ambient.spots`: layers, day / night, every, distance, height, or from a fixed place within
    reach); the night owl is the first row.
  - Sleeping creatures breathe (`creature.<size>.sleep`, heard within `ambient.sleepRange`, slower the bigger the body).
- **Audio (3): sound captions.** Settings > Audio > Sound captions: Off / Important / All. sounds.json rows carry
  `caption` ("{who} snarls") and `danger`; creature calls get theirs by kind from `captionDefaults`. The HUD shows up to
  four lines bottom centre with an arrow toward the sound (`WRUICaptions.cpp`), merged when repeated ("x2"), dimmer
  when far; never for your own sounds. The audio page's hint and music line now say what the music does.
- **Audio (4): the music, beds and recordings.** Why: Fire and Frost (the core lands) had 8 shared CC0 tracks, one
  of them a synth chiptune (Aaron: real instruments only), and every other new land borrowed another's music; the ten
  Fire / Frost sub-zone beds and sixteen hazard sounds were pitched stand-ins (LATER-COOKS).
  - 54 Kevin MacLeod pieces (CC-BY 4.0), picked from incompetech's catalogue by tempo, instruments and feel with every
    piece listing synths, electric instruments, drum kit or guitar filtered out: the Volcanic set (explore A / B, V4's
    C, night A / B, combat, mini, Vulkarn P1-P3, the Kiln Roads, the Eruption layer, camp) and the Tundra set (the
    same, Skaldrith P1-P3, the Blue Below, the Whiteout layer), and each borrowed land's own explore / night / combat
    (Desert and Graveyard also a mini). Every pool row carries its `bpm`. The generic `combat` / `boss` pools and the
    Vorhollow / Aeolith P3 rows no longer play the synth tracks (the last two stay marked stand-ins for their cooks' cues).
  - Real recordings (Freesound, 66 CC0 + 6 CC-BY 4.0): the ten sub-zone beds (a desert plain's wind, slowed mud
    volcanoes, wind in an antenna, a Yellowstone fumarole over mud pots, Yasur from the crater floor, blowing winter
    snow, a creaking forest, a lake freezing, a glacier melting, a howling wind), the sixteen ff.* hazards, nine spot
    sounds (the crater's chuff from the crater itself, scree, crust ticks, mud pots, ravens, singing lake ice, frost-
    cracking pines, glacier groans, a far howl), sleep breaths per size, the six families' alarm and bolt calls, the
    taiko / frame drum / timpani entry stingers and the boss-fall chord.
  - `Tools/audio/sources_cookpass.py` + `build_cookpass_audio.py` (music -18 LUFS, calm -21, boss -16, layers -24;
    beds -23; effects -16), credits in Docs/CREDITS.md. New files: 157 OGG, ~98 MB (LFS).

## 0.8.0: the creature cook pass (look, animation, voice, behaviour of every built creature and boss)

Aaron (lane cookpass-creatures: requirement ledger, research, grades and plan in showcase-notes
cooks/cookpass-creatures.md). Compiled (editor target); not played here (Aaron and the testers test, F8).

- **Creatures (1): body language.** Why: no creature or boss ever turned its head to anything, most blows landed on a
  statue (the hit clip plays only on a poise break; 22 bodies have none), a creature at 5% after a long chase looked as
  it did at 100%, and the stance-break slump was an empty function (grades G1, G5, G6 in the doc; LATER-COOKS 120, 140).
  - Head aim on every skinned creature and boss (`WRCreatureBody.cpp` `BodyLookAt`): its target; the one it's wary of;
    a ridden mount where its rider looks; a tame's glance at its owner; a wild one's curious glance at a survivor close
    by. Spread 60 / 40 over neck and head, clamped (70 yaw, +35 / -40 pitch), let go behind it, eased; an attack clip
    keeps 35% of it, bosses 60%.
  - A flinch on every landed blow (`KickFlinch`): the spine jerks away from the side struck, up from the front, down
    from behind, settling on an underdamped spring; scaled by the blow's share of its health, bosses x0.35.
  - Panting after running or fighting (faster in small bodies), a wounded head below 35% health, the stance-break
    slump (neck down, back sagging, head tilted), a dozing head, a hungry tame's low head.
  - `FWRAnimProxy::ApplyCreatureBody` / `ApplyCreatureShape` (WRAnimInstance.cpp); tuning `anim.look`, `flinch`,
    `pant`, `wounded`, `slump`, `hungry`, `beat`, `sleepDip`.
- **Creatures (2): moods.** Why: a doe ran only while you were touching it, a herd never fled together, nothing grazed
  or sniffed, and a predator went from calm to charging with no read (grades G2-G4; RDR2's deer and wolves, Horizon's
  grazers, Monster Hunter's first-sight roar).
  - `AWRCreature::MoodRep` / `WatchRep` (replicated): calm, graze, sniff, scan, preen, wary, threat, flee, eat; set by
    the wild brain (`AWRCreatureAI::TickBeat`, `TickWary`, the threat display in `TickWild`), drawn on every machine.
  - Calm beats at the wander spot by diet (grazers graze with head-up checks, scan less in a big herd; hunters sniff;
    flyers preen), tames standing by too (a hungry tame grazes and sniffs more).
  - The wary stare: passive and neutral wild ones stop and watch the nearest survivor inside 28 m (sneaking shortens
    it), turning the body when needed; they get used to someone who keeps their distance (12 s, then calm for 25 s).
    A passive one bolts when the watcher comes straight at it faster than a slow walk inside 9 m (18 m sprinting); its
    packmates within 25 m follow 0.15-0.6 s later. Walking slowly up to offer food still works.
  - The threat display: an aggressive creature turning on a survivor or tame from its calm holds 0.4-1.2 s by
    archetype (head low, shoulders down, a sway, its growl), cut short if you close to its reach or strike it.
  - Tuning `creatureAI.mood / beat / wary / threat`.
- **Creatures (3): attack gestures.** Why: each creature has one attack clip, so its bite, sweep, kick and howl all
  looked the same (grade G7; LATER-COOKS build-combat-full "distinct attack clips per row").
  - `StartRow` sends `MulticastRowGesture(motion, wind-up, side)`; every machine coils the body for that motion over
    the wind-up and releases it at the strike, over the clip (`WRCreatureBody.cpp`). 28 motions in tuning
    `anim.gesture` (bite draws back and snaps, sweep coils away from its target and swings across, slam rears and comes
    down, howl lifts the head, spit throws, charge drops the horns...). Real per-row clips are still an art job.
- **Creatures (4): voices.** Why: every member of a pack had the identical voice, nothing raised an alarm or cried as
  it bolted, packs never called to each other, and the whistle's answer was the idle call (grade G9; LATER-COOKS
  build-finish / cookpass-taming "each species' own answer call").
  - Each animal's voice pitched a little off its kind's (seeded 1 +- tuning `audio.voice.spread` 0.06, the same animal
    stays itself): `AWRCreature::GetVoicePitch`, applied in `WRSound::Voice` to every creature call.
  - New call kinds `alert` (as it turns wary), `flee` (as it bolts), `answer` (a packmate answering a contact call: 45%,
    0.5-1.4 s later, `UWRAudioDirector::QueueAnswer`; the whistle and Call your mount): each plays the species' own row
    when the voice pass adds one, else its stand-in from `sounds.json voiceFallback` (alert = a sharper, quieter idle
    call; flee = a quieter hurt; answer = idle). Numbers in sounds.json `ambient` (alertEvery, answer*).
  - No sleep breathing: there's no recording for it, so nothing plays rather than a stand-in.
- **Creatures (5): their own proportions.** Why: ~130 species share 15 meshes and were told apart only by colour and
  size: the Duskjackal, Hollowfang and Gravehound were the same dog, the Bramblewasp and Cryptstalker the same mite
  (grade G8; Monster Hunter's subspecies and Elden Ring's reused skeletons change proportion first).
  - creatures.json `shape` (`head` scale, `neck` and `tail` length, `wings` scale) on 73 shared-mesh species, each
    from its own description (the `_why` beside it: the shoebill's bill on a heron's neck, the fossa's body-length tail,
    the hippo's box head, the elk's head carrying its antlers...). Applied over every clip in
    `FWRAnimProxy::ApplyCreatureShape`; legs never change (the feet stay planted).
  - A ridden mount's head follows its rider's view whichever pawn the controller drives.
- **Creatures (6): looks that stay.** Why (found in the read-through): the wind-up glow cleared the mesh's overlay when
  it ended, so the 13 creatures coloured by an overlay (portal bosses and minis on shared rigs) and every mutated tame
  lost that look after their first attack; and a raised minion of a kind with no palette row (LATER-COOKS
  build-biome-graveyard) kept its living hide.
  - `StartTelegraph` keeps the overlay it covers (`TelegraphCovered`) and `EndTelegraph` puts it back.
  - A raised body with no palette of its own gets a bone-grey wash over its hide (`UWRGraveBody::BuildLook`, tuning
    `necromancy.raisedLook`), so every raised minion reads as dead; its threads and eyes still glow over it.

## 0.8.0: the Fire and Frost world cook pass (places, sub-zones, hazards, lava, scrub, sky)

Aaron (lane cookpass-world: requirement ledger, research, grades and plan in showcase-notes cooks/cookpass-world.md; the
world parts of cooks/fire-frost.md 3.1-3.6). Compiled (editor target); not played here (Aaron and the testers test, F8).

- **World (1): the places.** Why: the Old Island had 20 POIs on its two sides (one every ~300 m against the bar's
  150-250 m), no named sub-zones and no environmental story (grades B3-B5 in the doc).
  - `Data/island_places.json` from `Tools/terrain/island_places.mjs`: 10 sub-zones, 15 landmarks, 26 story sites, the
    Slag-Cairn and Inuksuk roads (24 waymarks), 16 sastrugi fields, 168 kit POIs (13 kinds, 150 m apart, every walkable spot within 125 m
    of a place) and the hazard spots. Positions are settled on dry, gentle ground off the heightmap, clear of arenas,
    shrines, villages, camps and caves.
  - Built at runtime on every machine (`UWRIslandPlaces`, the dressing's pattern; `L_Island` untouched), each place
    once the ground under it has streamed in, a few a frame. Composed from the look kit and the packs' rocks and trees at
    full scale, with collision where you walk or are stopped.
  - Volcanic landmarks: the crater's permanent plume and night glow; the Bellows Stacks (three hornito chimneys that
    breathe fire in turn on the server clock, smith vent arches at their feet); the Fallen Smith (a 50 m forge giant
    split by frost, Rime spearheads in his skull, his hammer's haft the walkable bridge over the lava river); Glasswall
    (an obsidian cliff with the Mirror Room ledge a geyser lifts you to); the Blue Fire (sulfur vents burning blue at
    night, the miners' condensing pipe); the Slag Light (a beacon tower with an outside stair that burns once the Kipuka
    shrine is kindled); the Ash Pine Kipuka (living pines, green scrub and glowmoths); the Wisp Spire.
  - Tundra landmarks: the Tusk Gate on Rimehold's road; the Great Inuksuk pointing at the glacier; the Frozen Whaler
    (a clinker longboat locked in a serac, lantern in the crow's nest); the Weeping Seracs; the Fox Circle Pingo; the Pale
    Pines (no light at all); the Ice Arch over Grimjaw's den (walkable).
  - Story sites tell the old war without words: the Plough Trench on Cinderhorn's loop, the Miners' Grave and Camp, the
    Charred Caravan (blades pointing at the pass), the Tree-Mold Field, the Crater Stair, the Warden's Quarry, the Shard
    Field, the Ridge Watch, the Kilnmite Hill, the Acid Pool, the Steam Ground on both sides of the south pass, Old
    Tusker's Wallow on his loop, the Tusk Midden, the Sledge Wreck Line, the Ice-Fishing Camp, the Drowned Sledge, the
    Pale Hunter's Camp (boots facing out, prints turning to claws), the Hunter's Blind, the Fallen Giant Pine, the
    Glacimaw Boneyard, the Wyrm Claw Scars, the Watch Cairn, the Moulin of Voices, the Crevasse Maze.
  - Waymark roads: slag cairns and inuksuit whose ember cups / lamp bowls light for you as you pass at night (10 min).
  - Sastrugi: fields of wind-carved snow ridges on the Snow Flats and lakes, every ridge lying along the wind off the
    glacier, so the ground itself points at the bowl (WRIslandPlacesLook2.cpp `Sastrugi`, `ground` in the places file).
  - Night: every place has a lamp, a fire or a skyline shape; lamps ease up after dusk on the clock.
  - Sub-zones: `WRIsle::ZoneAt`; entering one shows its name (`FWRFlow::CheckZones`, not again within 2 min); each has
    its own bed (`ambient.beds` layer `ffzone.<id>`, made from the existing recordings and marked `_standin`).
  - Landmarks join the fill-in map and get a discovery banner with their line (`FWRPoi` kind `landmark`).
- **World (2): micro-hazards** (`WRIslandHazards.cpp`, tuning `hazards.ff`). Why: each side had one hazard (B8).
  Every one has at least 0.9 s of sound and a visual tell, deals its blow through `ApplyHit` on the server, and runs on
  the server's clock (nothing replicated) except the two that react to people.
  - Fumaroles (V4 fields, the Bellows' arches, the Steam Ground, every other sulfur vent): 1 s hiss and huff, then a 4 m
    column, 35 and a knock-up. Geysers (the Solfatara, and Glasswall's, which leans you onto its ledge): 1 s gurgle,
    then 16 m/s up. The acid pool: 6 a second and armour wear while you wade. Serac falls at the Weeping Seracs: 1.2 s
    crack and snow dust, then 60 in 4 m. Katabatic gusts round the glacier bowl: 1 s howl and snow streaming downhill,
    then a downhill shove (crouch or ice resistance halves it; `WRSkyAir::Push`).
  - Thin ice (8 dark patches on the lakes, ringed by pressure ridges): three cracks when 300+ weight stands on it, it
    breaks at 1.2 s (or at once under a heavy landing); inside, icy water builds frost 25 a second and you climb its
    rim; it refreezes 90 s after it empties. Snow bridges in the Crevasse Maze drop 0.9 s after the creak and drift
    shut after 30 s; the Rime-folk's pole line has ice bridges that hold. Both replicate through `AWRIsleState`.
- **World (3): lava and the volcanic scrub.** Lava `hazards.lavaDps` 8 -> 20 and burn 12 -> 20 a second (an unprotected
  survivor dies in about 4 s). The volcanic `ember_shrub` draws the charred-tree meshes at shrub size (a dead, ash-grey
  scrub) instead of the green GV shrub; the old ash coat hung the GPU, and this needs no new material.
- **World (4): unity-build safety.** The places' look files keep their helpers and their `Lin` inside their own
  namespaces and dispatch from there (a file-scope `using WRIsleLook::Lin` clashed with WRLandSites' in one unity blob;
  checked by compiling the committed tree, which puts every new file in a unity blob). The Slag Light's brazier starts
  dark until its first look at the Kipuka shrine.
- **Not done in this pass** (cooks/cookpass-world.md section 7): rivers, the steaming ford and the lava-fall need a
  terrain rebuild; the crevasses are serac lanes on the heightfield (no landscape holes); thin ice opens onto drawn icy
  water (no water body under the lakes); every new sound row and bed is a stand-in from existing recordings.

## 0.8.0: the UI cook pass (settings, HUD, menus, controls)

Aaron (lane cookpass-ui: research, grades, requirement ledger and plan in showcase-notes cooks/cookpass-ui.md; a cook
pass on the built screens and the ui-controls cook's open rounds). Compiled (editor target); not played here (Aaron
and the testers test, F8).

- **UI (1): Camera, Interface and the rest of Look and controller.** Why: the field of view, shake and blur were fixed
  (motion sickness: TLOU2 / XAG), every hold was a hold (XAG 107), the pad's dead zone and curve were tuning-only, and
  crosshair / damage numbers / hints were filed under Controls and Video.
  - Player prefs are one table in `FWRKeyBindings` (`Pref(id)` / `SetPref` / `ResetPage`, saved as `Pref.<id>` in
    `[Wildreach.Keys]`, only when not the default).
  - **Look and controller**: aiming sensitivity (mouse x0.70, pad x0.60, applied while a ranged weapon is aimed),
    invert left / right, stick dead zone 0.05-0.35, response Linear / Standard / Precise (exponents tuning
    `look.padCurveLinear / padCurve / padCurvePrecise`), vibration Off / 25 / 50 / 75 / 100 %, and **Hold or toggle**
    for Sprint, Guard and Aim. A toggled sprint ends on the next press, when you stop (0.25 s under 50 cm/s, tuning
    `ui.toggle`), on a menu or when stamina drops it; a toggled guard / aim: the first press is a real press (the parry
    window opens), the next lets go, as do a menu, death, a mount or swapping weapon set.
  - **Camera** (new page): field of view third person 70-100 and first person 75-110 (default 90 both, the combat
    camera's; a bow's aim zoom keeps its 60 / 90 share of whatever you pick), camera shake 0-100 % (scales the trauma
    and the FOV punch), motion blur Off / Low / High (`r.MotionBlur.Amount` 0 / 0.25 / 0.5), shoulder Right / Left /
    Centre (eased across).
  - **Interface** (new page): Setup Desk / Couch (Couch = text and HUD at 115 %, tuning `ui.couchScale`), Text and
    menus 85-130 % (the engine's application scale: every screen), HUD 75-130 % (a scaler over the HUD only), HUD mode
    Full / Fade / Minimal and Compass (the HUD reads them from UI (2)), Crosshair and Damage numbers (moved from
    Controls), Names over players Always / Near / Off, **Show my helmet** (the server changes your look now and the
    next join carries it in `?Look=`), Show hints (moved from Video).
  - Each page's Reset puts only that page back.
- **UI (2): the HUD's modes, the compass switch, nameplates.** Why: the HUD was always fully up (Horizon's Dynamic
  HUD / Ghost of Tsushima's "light HUD": let the world breathe, come back the instant it matters); names over heads
  started at the bar's left edge and the knocked-out line said "E" on a pad.
  - **Fade** (the default): the level and clock plates, compass, vitals, hotbar, ability keys and tame card fade over
    0.8 s once all has been calm for 6 s and come back in 0.1 s on any change: hurt or tired, a path resource moving,
    a status building or on you, hungry or thirsty under 25, locked on, aiming, a boss, a raid, a screen or wheel,
    build mode, riding, the bag or hotbar changing (tuning `ui.hud`). Prompts, notices, pickups, chat, the crosshair,
    boss bars and hazard lines never fade. **Minimal**: no plates or compass; the vitals only while something is
    happening to them; the hotbar for 4 s after it changes. **Full**: as before. (`SWRHud::TickHudMode`.)
  - **Compass** off hides the strip; the boss bar keeps its place.
  - **Nameplates** (`AWRHUD::DrawWorldBars`, `DrawCentred`): every line centred over the head; other players' names
    follow Names over players (Always out to 80 m, the name alone past the 25 m bar range; Near 40 m; Off), tuning
    `ui.names`; the knocked-out line shows the device's own button for Interact.
- **UI (3): leaving asks once, the Disconnected card with Rejoin, the crash card, quick notes on F8.** Why: Main menu
  and Quit left at once (a slip of the pad lost a fight outside a safe zone); a dropped join showed the engine's raw
  text ("Disconnected: ConnectionLost") with no way back in; a crash was never reported unless the tester remembered;
  a pad player had to type every report.
  - **Leave / Quit** (the settings window in game): a strip over the footer asks "Leave this world?" / "Quit
    Wildreach?" and says whether you're in a safe zone (and, for a host with others in, that everyone goes back to
    their menu). Stay / Leave; Esc or B is Stay.
  - **Disconnected card** on the main menu (`SWRMainMenu::MakeCard`, `NoteFailure`): a plain line for each failure
    (the connection lost, the host stopped answering, the host didn't let us in and its reason, another version,
    files that don't match, the network couldn't start, the address unreachable), and **Rejoin** when this game was
    joined to the host: it travels to the same address with your name, path and look; a try that doesn't get in
    counts down 10 s to the next ("Try 2 of 6 didn't get in. Trying again in 7 s.") up to 6 tries in 60 s, then says
    the host isn't answering (tuning `ui.rejoin`). Stop trying / Close; Esc or B closes; while it shows the pad's
    D-pad stays inside it.
  - **Crash card** (`WRReport::PendingCrash / SendCrash / DismissCrash`): each run stamps `Saved/Wildreach/session`
    and a normal quit stamps `clean_exit`; a run that didn't quit cleanly and left a folder in `Saved/Crashes` makes
    the menu ask once: Send the crash report (its error message and call stack from `CrashContext.runtime-xml`, the
    last 40 log lines (tuning `report.crashLogLines`), version, GPU, OS; saved in `Saved/Reports` and sent through
    the outbox like any report) or Not now. Never in the editor.
  - **Quick notes** under the F8 note (tuning `report.chips`): "Just happened", "Happens every time", "Hit didn't
    land", "Got hit by nothing", "Can't move", "Fell through", "Too hard", "Too easy", "Looks wrong", "Sounds wrong",
    "Music stopped", "Love this"; one press adds the line, again takes it out.
- **UI (4): the pad keyboard, chat on a pad.** Why: no text box could be typed on a controller (the chat, the report
  note, the menu's name and address, world and tame names), and the chat had no pad button at all.
  - **`SWRPadKeyboard`** (new `WRUIPadKeyboard.cpp`): a stone panel with a preview line (blinking caret) over a QWERTY
    grid: digits, letters, ' - . ? (Shift: ! @ # $ % & * ( ) = and " _ , :), then Shift / Space / Delete / Done. Pad:
    the D-pad (repeating) or the cursor picks a key, A types, X deletes, Y spaces, LT shifts (twice within 0.4 s locks,
    tuning `ui.padKeyboard.lockSeconds`), RT or Menu is Done, B cancels; the mouse clicks keys; touching the real
    keyboard steps it aside. It docks at the bottom, or at the top for a box low on the screen.
  - **Every text box, no screen code:** A over any editable text on a pad opens it on that box (`WRPadInput`); Done
    writes the text back and presses Enter on a one-line box (so a name is taken, a chat line sends); Cancel leaves it.
  - **Chat on a pad:** Settings (in game) has **Chat** (a speech-bubble icon): it opens the chat line with the
    keyboard up on it; Done sends to everyone, B closes the line. The F1 page says where.
  - `Data/gamepad.json` **reserves** D-pad up hold (the ping / quick-chat wheel) and View hold (the player list) for the
    multiplayer cook, so nothing else claims them.
- **UI (5): pick your face, build and helmet on the main menu, seen on your survivor.** Why: the hero look's runtime
  (12 faces, 3 builds, `?Look=`) had no screen, so everyone played face 1, athletic (LATER-COOKS, build-hero-look-2).
  - The character panel has a **Look** row ("Wren · Athletic", Change). Change opens **Your look** beside the panel:
    the faces by name for the body picked (`player_art.json hero.<m|f>.faces[].name`), the build (Lean / Athletic /
    Strong; Slim / Athletic / Curvy), the helmet (Shown / Hidden), Done.
  - While it's open the menu's camera glides to a portrait of your survivor (300 cm, chest height, 20° off the face,
    FOV 40; other angles tried when rock is in the way) with a warm key light beside the camera, and every pick shows
    on the body at once (`AWRCharacter::PreviewLook`: the menu's own standalone world only, never a shared one; the
    body too). Done (or Change again) goes back to the island view. Tuning `flow.lookCamera`.
  - Picks are saved to `[Wildreach.Menu] Look` and travel with Host and Join (`?Look=<face>.<build>[.h]`); switching
    the body keeps the face inside its list. The settings' Show my helmet and this panel are the same value.
- **UI (6): map pins.** Why: the map held one waypoint; players mark ore, dens, loot and camps (Valheim's pins).
  - Right-click on the journal map (X on a pad) opens a small card beside the spot: a name (24 letters, optional; the
    pad keyboard on a pad), the six marks (Camp, Ore, Danger, Creature, Loot, Flag, drawn in code), Waypoint here,
    Cancel. Picking a mark pins the spot. On a pin the card renames it, changes its mark (Save), removes it, or sets
    the waypoint there. Right-click on your waypoint still clears it. B or Esc closes the card.
  - Pins draw as brass-rimmed badges with their mark, the name under them once zoomed in (or hovered); the compass
    shows pins within 400 m as small badges, with the name and distance when you face one.
  - Up to 30 a world (tuning `ui.pins`), this PC's own, saved in `Saved/Wildreach/Pins/<world>.json` (the host's world
    id, or the address a client joined), so each world keeps its own.
- **UI (7): the pad's item wheel.** Why: on a controller the only way to the hotbar's tools, weapons and torch was
  stepping the belt (ui-controls 2.13; Enshrouded / BotW hold a D-pad direction for a radial).
  - **Hold D-pad right** (0.4 s, tuning `ui.itemWheel.holdSeconds`): the wheel opens with your eight hotbar items, each
    wedge its icon and name; the centre shows the one under the stick (its icon, durability or how many, "In hand" or
    its hotbar slot). Release on one takes it in hand (`UseHotbar`), in the middle cancels. The world keeps running;
    held inputs drop on open and close like every wheel.
  - A **tap** stays the next ability (the next ammo while aiming), now on the release (`FWRPlayerUI::ItemWheelKey`).
  - The F1 page says so.
- **UI (8): track a recipe.** Why: gathering for a recipe meant reopening the crafting tab to see what was still
  missing (Grounded / Subnautica pin one recipe's list to the HUD).
  - A **Track** button beside Craft on a recipe's details (again: untrack); one recipe at a time.
  - The HUD shows a **Tracking** card under the clock: the output's icon and name, then each ingredient with its icon,
    "have / need" from your bag, green once there's enough. It clears itself (with a line) once the item lands in
    your bag, and goes with a recipe that leaves the data. Never fades (you asked for it); not in build mode or under
    a screen. This PC's own (`[Wildreach.UI] Tracked`).
- **UI (9): the fill-in map.** Why: RAVEN-PLANNED ("a map you complete by exploring", DD World; ui-controls 2.12), and
  the world-map lane asked for the reveal grid at 8 m cells over the whole map (LATER-COOKS).
  - New `UWRMapRevealComponent` (`WRMapReveal.cpp`) on every PlayerState: a grid of 8 m cells over the map picture
    (`ui.mapMin / mapSize`, so it grows with the continent; 1,466 x 1,466 on today's map), kept by the server. Every
    second the cells within 150 m of your body are seen (walking, riding, swimming, gliding); a shrine you find inks
    600 m around it (the map-fragment idea, tied to the built shrines). Changed 64 x 64 tiles (512 bytes) go to your
    client 4 a frame; a client asks for all of its tiles once when it joins. Saved with the player (`mapReveal`: the
    seen tiles zlib-packed, base64); a grid saved for another map size starts fresh.
  - The journal map draws unseen land under a parchment fog (`#2A241C` at 86%: the coast and mountains show faintly
    through), feathered at the edge (two cells a texel, bilinear), redrawn at most once a second while it changes.
    Camps, caves, passes, mini-bosses and villages show once you've seen their spot; major bosses always (their
    volcano, glacier or spire is seen from afar). Your Hearths, claims, beds, tames and pins show as before.
  - Numbers in tuning `ui.reveal`. **Players who already played start with a blank map** around where they stand
    (nothing was recorded before this).
- **UI (10): the set-complete moment.** Why: putting on the last piece of a biome set did nothing you could see or hear
  (LATER-COOKS, build-crafting).
  - The frame a worn set reaches its last bonus (gear.json sets: the 4-piece), a chime (new sounds.json row
    `gear.setComplete`: the unlock and discovery chimes pitched down to a fuller ring), the centre line "<Set>
    complete: <its bonus>", and that set's pieces on the inventory doll flash brass for 1.6 s (tuning
    `ui.setComplete`). Client-side from the replicated equipment (`FWRPlayerUI::TickSetComplete`); joining in full
    armour is no moment. The tracked recipe's check moved to the same per-frame tick.
- **UI (11): the Necromancy path's node glyphs.** Why: the Paths screen showed the Necromancy tree's 22 nodes without
  icons (LATER-COOKS, build-biome-graveyard).
  - 22 duo glyphs drawn in `Tools/ui_glyphs.mjs` like every path's (`node Tools/ui_glyphs.mjs path_<id> ...` renders
    only the ones named): a skull is the path's mark with its eyes the accent, souls are wisps (a drop with two eyes),
    the Reaper branch draws the scythe, the Lich the crown; capacity / chance / ability shapes follow the other
    paths' (the flask, the four-point star, the sword, the burst). 44 PNGs, 45 KB (Git LFS).
- **UI (12): read-through fixes.** The map's fog texture is rooted for the run instead of held by a function-static
  strong pointer (that one would have been released after the garbage collector at quit: a crash on exit). The crash
  check runs on whichever asks first, the log's install or the main menu's card, so the card can't miss a crash when
  the menu opens before the player's UI.

## 0.8.0: the Desert / Sun & sand

Aaron (lane build-biome-desert: requirement ledger R1-R52, build research and plan in showcase-notes
cooks/build-biome-desert.md, building cooks/biome-desert.md). Landing in pieces; compiled (editor target) after each; not
played here (Aaron and the testers test, F8). Not live until `desert` joins `world.liveBiomes` (Desert (3), with its
creatures).

- **Desert (6) the sound**: the beds (`land.desert` with its day and night, `zone.D1`..`D5`: the strand's surf, the Erg's streaming crests, the Pan's ringing quiet, the slots' whistle, the Wall's roar), the storm belt and sandstorms low-pass every tune under the wind (`ambient.beltLowPass`, never muted), the music pools (explore by sub-zone, night, combat, mini, camp, the Hourhold, the Haboob Wall, Saltgate's west mouth, the Long Noon's layer, the three minis and Ahrumet's three phases). All stand-ins from the repo's recordings until the audio cook's score. Portal slots stay dark (`portals.json` desert land false) until the Sunwatch tombs fold kit exists.
- **Desert (5) the bosses** (`WRDesertBosses`, hooks beside the Ocean's in `WRBoss` / `WRBossCombat`; placed by `UWRDesertArenas` once someone is in the Desert): **Ssarrok** (a 22 m Dunejaw on its Erg route, down to the strand's wet sand at dusk, at its lair in a heat wave; fin wake, breach, the swallow (4 s inside, 400 from allies frees you, else spat out: 40 and blind 80), tail slam, geyser roar; a burst that ends off soft dry sand, on rock, hardpan or wet sand from an Oasis water jar, beaches it 6 s). **The Mirage Matriarch** in the Sevenfold Wells (asleep at night, no fight): three shadowless mirages at half damage that pop on a hit and re-form in 12 s; blind on the real one breaks them all for 15 s; the crossfire charge sends all four. **The Glass Empress** in the Glass Canyon: six glass plates (300 each, x0.3 through them, strike blows x2, frost then fire within 4 s shatters one; shards hit everyone near, her too); the bulb gone ends the Prism beam (daylight only, a sweeping 20 m beam that rock blocks) and the sting's blind. **Ahrumet** on his throne at the Sundial Plaza: a code-built 16 m colossus that wakes when you step on the meridian strip; the eye beam sweep (the gnomon and the twelve hour-stelae block it; three beams break a stela), stomps, palm sweep, the grab (300 to the held wrist frees you), sand wave, the Gaze on tames; sun-hot stone after each beam and pulse that cracks under a water hit (an Oasis jar, Tide; frost at half): +60 stance and x1.5 on that part for the fight. At half health he tears the gnomon out of the dial (60 within 14 m, the centre becomes a quicksand funnel) and fights with it as a club: the club combo, the Noon Pulse (80 and blind 100 unless a stela, the planted gnomon or he shades you), the held beam, Glassfall. The hidden Noon Lock with artifacts (a beam turning round the plaza, a pulse every 20 s, shade only under him). Drops: Ahrumet's core, radiant essence, sunstone, the Sun court furnishings blueprint, the Colossus eye (crit blind), trophies (Leviathan tooth, Mirage antler, Empress stinger, Ahrumet's head). Built to compile; not played.
- **Desert (4) the world**: the hazards (`WRDesertHazards`): the belt and Sandstorm weather (run x0.7, eased to x0.85 by a sand veil, Dune oil or Dunewrap 4; sprint stamina x1.3; a 25 m ochre sand fog in the sky, 60 m in a veil; the compass ribbon hides unless you carry a Sunwatch lens or your tame Scarab digger is near), soft sand (x0.85; Sandwalker and the Dromad / Shimmerbuck pass it), quicksand (a wet suck 0.9 s, then you sink over 4 s and the body lowers into the sand on every machine; each dodge lifts 25%, Dune oil frees you on the first; at full you're held and drown 5 s later; an ally pulls you out with E), brine crust (creaks 1 s, breaks: 1.5 m into brine, x0.4, no roll, 4 a second until you wade out and climb), booming slipfaces (1.2 s hum, a 12 m avalanche, 2 s buried, pops any Dunejaw near), dust devils on the Pan 11:00-16:00 (paths from the server clock), flash floods down the two wadis after rain in the Storm peaks (roar, trickle, a 2 m brown wall at 6 m/s; ledges stay dry). The Long Noon (world.json events.long_noon): the sign, the sun held at noon in the Desert's sky with a 2-minute dusk after, sunstone x3 and 20 bloom nodes on the Pan, the tilted stelae's caches, the Seventh Vault's door (the sun-disc key opens the last king's chest), the Fata Morgana over the Erg, Gildbacks tame x2, Glasstails and Dunejaws dug in, kites x2. Weather row to the cook (Heat wave 30 thirst x2, Sandstorm 15, Overcast 5). Six shrines, Amastan and his six quests (Sevenfold Wells water jars, the belt walk with the lens, the blue hands, the shadow's road, the Empress stinger, Ssarrok), the Desert -> Ocean invasion through Saltgate. Items and recipes: Sunwatch lens, water jar, Oasis water jar (thrown: wet sand, a water hit), Dune oil, Clear-eye drops, flash pot (thrown: blind 80), sunglass arrows, red ochre beer, sand veil, Tooth of Ssarrok, Mirage charm, Empress's lens. Fixed the Sun-Vault door (it jumped to the room's middle and its server collision never opened). Built to compile; not played.
- **Desert (3) the creatures**: the Desert goes live (`world.liveBiomes`). Ten creatures with their own brains (`WRDesertCreatures`, hooks beside the Ocean's in `WRCreature` / `WRCreatureCombat`): the Duskjackal (Barghest rig, black and gilt, packs of 2-3 at night, the dusk chorus, a hamstring from your flank), the Glasstail (a 2.2 m scorpion that glares the sun off its sunglass bulb by day, waits under the sand on the paths by night, and grips you 1.5 s before its sting unless an ally frees you), the Carrion kite (Griffon rig, rust and black; circles anything under half health and screams the predators in, drops bones whose shadow grows on the ground), the Dunejaw (a 6 m sand-swimming skink drawn by a sprint on soft sand; its fin and hiss give it away; beached on firm ground), the Gildback (a thorny devil that basks on the Pan at noon, a false head that takes half, tamed with sunstone, its spines light a base and fill a Sun walker's Radiance), the Dromad and Shimmerbuck mounts (the Shimmerbuck leaves a mirage of itself when it bolts), the Scarab digger (tamed by stealing a brood-ball egg; rolls its ball at the thief), the Sandhen (eggs) and the Wellfrog (squeeze a wild one for a drink; a tame one fills a waterskin). The bodies are built in code (`WRDesertBeast.cpp`, posed like the Ocean's) except the jackal and kite. Spawns by sub-zone, day and night (tuning `desertLife.tables`). Attack rows in `attacks.json`, voices (stand-ins) and effects as table rows, 13 drop items. Built to compile; not played.
- **Desert (2): the Sun & sand path** (cooks/biome-desert.md 2.17-2.18; plan build-biome-desert.md 2.16).
  `Data/paths/sun.json` (trunk Sunbeam, Radiance capacity, Blind chance, Sun strike; Radiant, Dune and Solar blade, 100
  points). **Radiance** (`WRAttributeSet` Radiance / MaxRadiance, `WRSunPath`): 100 + 10 a capacity rank; by day +2.5 a
  second exposed to the sky (a 30 m trace straight up: roofs and overhangs are shade), half in shade, +3 a landed melee
  hit, +5 a kill; overcast x0.6, heat wave x1.2, a sandstorm or the belt 0, the Long Noon x1.5 with no drain; at night no
  sky fill and a 1.5 a second drain (Dawn x0.3), refilled 0.5 a second within 6 m of a sunstone lamp, your Beacon or your
  tamed Gildback, half the day rate in Dunewrap's four pieces; underground counts as night. The HUD's Sun-gold bar
  (#E8B230) flashes on a refused press and brightens while it fills. **Sandwalker** (root, main path) is the tag
  `Passive.Sandwalker` the movement and hazards read. **Eleven abilities** (`WRAbilitiesSun`, ClassForNode "sun"):
  Sunbeam (a light bolt, blind 30, homes on creatures only), Solar flare (6 m flash, blind 80), Beacon (a 5 m pool of light
  10 s that burns undead and void creatures and is a lamp for your Radiance), Sunburst (a gold column the party sees 1 s
  before it lands, 70 and blind 100), Sandstorm (7 m on you for 8 s: blind 10 a second, slow, Scour's damage, Solar
  storm's strikes), Desert's wrath (a 10 m vortex pulling at 2 m/s, bosses never), Quicksand (a 3 m pool that roots the
  lowland and midland 2 s, slows everything; Frozen sand's frost), Burrow (8 m under any land's sand, untouchable and
  unseen, a fin of sand over you, a burst where you come up; "needs sand" elsewhere), Sun strike, Blazing arc (220
  degrees, 3.8 m, charged 5 m) and Noon strike (its column falls on the struck point 0.9 s later) as Wildbrands. Fields
  are `AWRSunField`, columns `AWRSunColumn` (replicated; every hit through ApplyHit). **Passives**: Blind chance, Brilliance,
  Searing light (and its gold sparks), Sun-forged, Zenith (+15% at 90% Radiance), Gleam (a parry blinds 100, bosses 60:
  the white starburst), Heat shimmer (the roll's distance and i-frames), Scour, Shifting sands, Dawn. **Combos**
  (combos.json): Desert heat, Supernova (both bars full: a blinding fireball, 90 s), Thunderflash, Solar storm, Sun garden
  (Sanctuary blinds enemies), Frozen sand, Sun and snow (a shatter on a blinded enemy flashes), Dry blood, Scarab swarm
  (Corpse explosion lets out biting scarabs); Desert bloom, Desert graves and Sacrifice to the sun are listed but not built
  (the raise-from-sand and the quick-slot action need their own work). **The body**: the skin's Sun stage (the hero
  lane's pattern) plus the flecks' stored glow at night by Radiance and the full-Radiance warm glow. Proc fx and sounds
  as rows (`sun.*`, stand-in sounds).
- **Desert (1): the land and its places** (cooks/biome-desert.md 2.1-2.7; plan build-biome-desert.md 2.1-2.7).
  `node Tools/terrain/desert.mjs` writes `Data/lands/desert.json` + `desert_ground.bin` (a 4 m heightfield land, 711
  samples, priority 2) and `Data/desert.json` (read by `FWRDesertData`, `WRDesertTypes.cpp`). Where it sits: belt B2 west
  of the Spine, between the Fungal plateau (this land cuts its south strip's beach and sea below y -7,800; the seam row is
  the Fungal's own heights), the Storm land's north coast (hidden south of y -5,652, its row the Storm's heights) and the
  Ocean land's Spine (this land cuts the Ocean's west sea west of x -280; the Spine face and Saltgate's floor are its
  seam); the cook's coordinates go through the Ocean's own `Y()` and an `X()` that puts the cook's Spine foot on this
  world's. **The ground is the language** (cook 1.3): every rule reads a surface class written per sample (soft sand
  rippled gold, slipfaces on the west lee of every crescent dune, hardpan white with polygon cracks, wet sand on the shore,
  sabkha salt with 30 brine patches, 16 quicksand pockets at the Mother Dune's foot, the wadi bed and the oases, oasis
  clay, wadi gravel, red rock mesas with slot canyons, the Glass Canyon's glass, the Wall's scoured pavement and drifts).
  **Five sub-zones**: D1 the Wreck Strand (beach, sea-grass dunes, sabkha), D2 the Erg (barchans 15-30 m: 11-degree east
  backs, 32-degree west slipfaces, horns downwind; the 140 m star Mother Dune with three razor arms), D3 Oasis Reach and
  the White Pan (the dry river's wadi falling from the Pan to the sea; the Pan a flat basin at 26 m, the dry lake the
  river died in), D4 the Red Canyons (two mesa levels 60-95 m, slot canyons, the two flood wadis from the Storm rib's river
  gaps: the west one to the sea, the east one into the main wadi, ledges and rope points every 40 m), D5 the Haboob Wall
  (scoured pavement rising to the Fungal dunes). **Eleven landmarks + the Leviathan Ribs**, code-built at real scale on the
  forest's FBuild with the Desert's kit (`WRDesertLook.h`, `Ds*`): the Haboob Wall (300 m of billowing dust along the D5
  line with lightning inside, `desert.haboob*` fx), Ahrumet's Gnomon and the Sundial Plaza (the kerb half drowned in drift,
  radial joints, the hour ring, the bronze meridian strip to the throne, a 30 m basalt obelisk with its bronze-lined
  sighting hole and gold pyramidion), the Broken Sun Gate (two 22 m battered pylons with torus and cavetto and winged sun
  discs, the fallen lintel, the court and colonnade stumps, the Great Shrine's dais), the Mother Dune's ventifacts, the
  Whale Road (nine whales of 20-40 m), the Keelyard (twelve sun-barques stood on end), the Tall Wreck (a 32 m
  three-master heeled 30 degrees on a crest), the Fallen Hour (a 12 m head on its side, ropes and tow-sledges), the
  Needles (34 hoodoos to 80 m, kite nests, two rope bridges), the Glass Canyon, the Sevenfold Wells (a qanat tower whose
  bucket wheel turns, channels to seven pools, a garden wall with four gates, 40 palms) and the Saltkin serpent's 90 m
  skeleton at Saltgate's mouth. **35 hand sites** S1-S35 each built as the cook's table says (no actors, the story by
  placement). **Kit POIs** (wrecks, caravans, gnomon stelae on the old roads, ruins, outcrops, creature set-pieces, seeps,
  slot overhangs, bones): the cook's counts per sub-zone, the 125 m route rule along the wadi road, the Avenue, the caravan
  routes and the stelae road, and a fill so no ground is over 176 m from a place. **Decoration** in 250 m cells:
  sea-grass, driftwood, shells, saltbush, date palms along the wadi, reeds, umbrella thorns, prickly pear, red rocks,
  pavement pebbles, hoodoo stubs. **Four caves** (the Nitre Caves, the Qanat's shaft and half-flooded tunnel, Ssarrok's
  Hollow, the Sieve Throats down 40 m) and **the Hourhold**: 20 rooms 14-60 m under the Erg joined by dressed galleries
  (the Hall of Hours' 24 pillars and its light shafts that follow the real sun, the Cistern Below, the Barque Dock's 30 m
  sun-barque, the Ushabti Hall's 200 figures, the Weighing Room's balance, the Mirror Gallery's four mirrors on pivots and
  the Sun-Vault's sliding door, the Drowned Stair, the Seventh Vault, the Collapse, the Workshop of Faces, the Lens Forge,
  the Spring) and its three ways in: the Lee Door (its sand slumps away for 3 game hours after every Sandstorm block),
  the Jaw under the Fallen Hour, the Dig (hold E 4 s with a pick or shovel; once for the server). **What you take**: 384
  nodes (60 sunstone on sun-facing rock and the Pan's cracks, glowing at night with the day's stored sun; sunglass, rock
  salt, nitre, copper, tin and iron in the caves and the Hourhold, clay, red ochre, gold flakes, acacias, date palms that
  give palm fibre, prickly pear; the wild crops give their seeds), 25 spots and 13 caches from the sites (lore, the lens
  recipe's two holders, the blue hands' rubbing, the Gallery's mirrors), the kit's chests, the seven tilted stelae's
  caches (hidden until the Long Noon), 43 Scarab digger mounds (hidden until a tamed Scarab finds them), run-back stones
  at the plaza and the Spring. Server state replicated on `AWRDesertState`; everything that moves is a function of it and
  the clock. New items: sunglass, nitre, acacia log, palm fibre, red ochre, gold flakes, bat guano, radiant essence, the
  rubbing, the sun-disc key, 12 lore pieces. Tuning `desertWorld`; world.json `biomes.desert`.
## 0.8.0: the taming cook pass (taming, mounts, breeding)

Aaron (lane cookpass-taming: research, grades, requirement ledger and plan in showcase-notes cooks/cookpass-taming.md;
a cook pass on build-taming's work). Compiled (editor target); not played here (Aaron and the testers test, F8).

- **Taming (3): the Tusker talisman, tames in the rifts.** The Tusker ivory talisman's +15% carry is live on your
  haulers (its recipe no longer waits). Tames from other lands lose max health in a Wasteland rift zone as their riders
  do (the Wasteland's own don't; Hollowplate halves it) and mend 5% of it a minute once 30 s clear of the rifts (tuning
  `tame.riftMend`); a tame the rift empties is Unmade (its collar falls).
- **Taming (2): every land's barding works; the seat's ease holds on a client.** The land barding sets that came live
  with their lands promised passes nothing gave: now Stormweave grounds storm strikes, Heartguard walks thornbrake,
  Skysilk ignores gusts, Wardcloth crosses ward fields, Mirehide wades bleedwater, Reefmail takes its mount to 40 m,
  Gravecloth halves corruption and Hollowplate halves rift drain, for the mount and the rider on it (one hook: a mount's
  barding answers the hazards' own gear checks, tuning `tame.bardingPass`). A fallen tame's collar goes to its owner's
  bag when they're on (else an owner-only bag that lasts the 72 h, and a Souls death no longer takes it). The ease onto
  and off the saddle now catches the move whichever arrives first on a client (the attachment or the jump), and a
  gallop isn't mistaken for a jump.
- **Taming (1): riding, names, the stable, the way back.** **The rider sits**: a seated pose over the idle (hips flexed
  72 degrees, the thighs opened round the mount's back by its width, the shins hanging under the knees, feet level, the
  torso upright at a walk and leaning 22 degrees at a gallop, the hands together over the pommel on the reins, let go
  while a swing or a cast plays) and the body rides the saddle bone's rise and fall, where before the rider stood
  upright on the saddle (tuning `tame.seat`). **Getting on and off** eases the body up onto the seat from where you
  stood and down beside it over an arc (0.45 / 0.35 s, a leather creak each way) instead of snapping, and you get off
  onto clear ground: the near side, the far side, behind or in front, never into a wall, off a ledge, into lava or deep
  water (off a swimming mount at sea you swim on). **Ride keys follow your bindings** (they were fixed to WASD, Space and
  E). **Call your mount**: the whistle wheel's new wedge; the mount you rode last (else your nearest saddled one)
  answers with its call and runs to your side from up to 300 m (+5 m a bond level), slowing as it comes and stopping
  alongside facing your way; a flyer lands first; not from a stall, not through rock. **Names**: Rename on the card
  (type one, or Suggest from `Data/tame_names.json` by its role: the pad's way, no typing); the name shows over it
  ("Ember · Cinderfang · Lv 24"), on the card, while riding and in every line about it. **Release asks twice** (a
  second Release within 5 s) so a wheel flick never loses a tame. **Every land's element**: a tame's plain bites carry
  its own element and build-up in every land now (shock, soak, decay, mark, bleed, curse, rot, poison; a wind tame hits
  stamina), not only fire and frost (tuning `tame.element`). **Courting**: a pair filling their mating bar dip their
  heads to each other in turn, and a cuddled baby nuzzles. **The tame card has tabs** (Overview, Skills, Gear, Family,
  Packs; click them or LB / RB): its stats as real numbers (health, stamina, a bite's damage, kg carried, m/s, torpor)
  beside the points and multiplier, and its parents by name and level. **The stable** (farm, Hearth 3: wood 40, stone 30,
  hide 6, iron 4): three stalls on a stone sill under a shingle roof with a ridge vent, half doors on strap hinges, hay
  racks and troughs, a hitching rail clear of the gate. Put a tame of yours within 20 m in a stall (it walks in through
  the middle door) and call it out (5 s, it comes out of the gate); 10 of yours a stable, 3 stables a claim; stabled
  tames don't eat, age or count on your tame limit; torn down, it lets every tame out. **The bond token**: a tame that
  dies drops its collar (a braided band with its name plate); a **Dadeni draught** (alchemy table 5: asphodel 2,
  soulstone 1, healing potion 2) and the collar at your Hearth within 72 h bring it back whole (bond, skills, genes,
  name; once). **Soulbond** (Taming 100) is live: Soulbind one tame on its card and at the end it falls for 60 s and
  gets up at a quarter health instead of dying. New icons (collar, draught: 9 KB each, PIL). Not built: the bone altar's
  undead tames, species' own answer calls, riding clips (the seat is a procedural pose).

## 0.8.0: the Ocean & reefs (the Tide land)

Aaron (lane build-biome-ocean: requirement ledger R1-R54, build research and plan in showcase-notes
cooks/build-biome-ocean.md, building cooks/biome-ocean.md). Landing in pieces; compiled (editor target) after each; not
played here (Aaron and the testers test, F8). Live from Ocean (4) (`ocean` in `world.liveBiomes`); underwater play is live everywhere water is.

- **Ocean (6): the sea's sound** (cooks/biome-ocean.md 2.15-2.16; plan build-biome-ocean.md 2.15). **Under the water**
  every bed, every tune and every 3D sound goes thick and low through a low-pass (700 Hz, eased in 0.4 s as your head goes
  under; sounds.json `ambient.underwaterLowPass` / `underwaterFade`), while your own breath, heart and the ear pop stay
  clear, and the underwater bed (the sea's hum under the surface) comes up. **Beds** (`land.ocean` by day and night,
  `zone.O1`..`O5`: the strand's long breakers, the shelf's wind and distant booms, the terraces' dry wind, the kelp's
  lapping, the reef's heavy surf). **Music** pools: explore A (the strand and the shelf), B (the terraces), C (the kelp
  and the reef), night, combat, mini, camp, the Saltgate pass, the Drowned Hall's own cue, Thalassor's three phases and
  each mini's, and **the King Tide's layer** over whatever plays on the coast while the sea is out. All stand-ins from
  the repo's recordings (`_standin`; the cook's Eb major 76 BPM cue sheet is for the audio cook). Thalassor drops the
  Coral keep furnishings blueprint through the set rule (its own duplicate row and the Tidebreaker blueprint, which has
  no weapon behind it yet, are gone).
- **Ocean (5): the bosses** (cooks/biome-ocean.md 2.13-2.14; plan build-biome-ocean.md 2.13-2.14). `WROceanBosses.*`:
  `FWROceanBoss` hooks beside the other lands' in the boss machine, `UWROceanArenas` placing them, their rows in
  attacks.json (`bosses.<id>`) and numbers in tuning `bosses.<id>`; all four built in code (`WROceanBeast`). **Old
  Barnacle** in Barnacle Cove: the crab at x2.5 under an upturned newcomer longboat (keel up, planked, barnacle-crusted,
  a mast stub, a dangling anchor), red-and-cream striped legs. Crusher pinch (parryable; 40% into the pinch and hold:
  18 a second for 2 s in the claw, then thrown 8 m), hull slam (a 5 m low ring), debris toss (at anyone past 6 m, the
  landing ring shown the whole flight), shell charge (15 m sideways, a rock stuns him 2.5 s), hull fortress (6 s
  withdrawn: slash and pierce x0.2; below 60% or flanked by two). The hull has its own 1,200 (blunt x2; a plank torn off
  with splinters each 300; he takes a fifth through it); fire on the tarred hull 3 s and he bolts out naked; naked 12 s
  he takes x2 and uses only the pinch and the charge, then runs for a spare shell on the beach: the bronze bell (800, he's
  slower in it) or the Driftback carapace (400, faster): break them first (they take blows) or stand on one and he won't
  take it; with none left he stays naked. **The Siren Eel** in Siren's Hollow: the eel at x5 as a silver oarfish (flat as
  a blade, dark bars) with a crest of scarlet-orange rays that blazes when she sings. Her song only from by a rock island
  (a 1.2 s windup, 8 s): every tame within 30 m (furthest first) leaves the fight and swims to her unless its owner wears
  the Siren scale; every player within 20 m without beeswax plugs is drawn toward her at 250 cm/s; 150 to her crest in the
  windup breaks it and staggers her 3 s. Coil whip (low then high), the second jaw at the water's edge (15 a second for
  2 s, dragged 4 m under, breath held), crest lash, shatter shriek (5 stalactites with their falling shadows). **The Reef
  Tyrant**: the shark at x2.3, bars faded to ghost lines, a white-scarred snout, a Saltkin harpoon still in its jaw hinge
  trailing bronze chain, a saw-notched dorsal; it swims its 3.2 km loop (lighthouse, the Blue Wall, the Whale Fall, the
  drop, the reef, out along the dyke) and rests at the Mooring Stones 13:00-15:00. Slingshot bite (bleed 40), ram,
  thrash-drag (18 a second for 3 s, 15 m down), breach (from below at the surface: the bubble column and thrum first;
  landing in under 2 m beaches it), tail scythe. Harpoon it and tie the line off on a mooring stone: it can't get 10 m
  from the stone (it strains the line); two tethers in under 2 m of water beach it 8 s (x1.3, stance open). Beaten after
  being tied off counts for Hae-won's sixth for everyone in the fight. **Thalassor, the Tide Leviathan** in the Pound: a
  new code-built body, 52 m (a sperm whale's squared ram of a head with white sucker scars and an underslung jaw of 40
  ivory cones, the blowhole off to the left, snapped bronze collar chains, then 38 m of serpent bristling with broken
  Saltkin harpoons, a 9 m fluke, 14 blue-green photophores a side), the trunk waving like an eel's, the jaw dropping. It
  clicks the whole fight; the clicks speed into a creak before every move, and stop dead before a grab. Phase 1 in the
  pool (it lunges out onto the flat and swims back): head ram, jaw snap x3 (the slam's low splash), swallow lunge (inside
  it 3 s at 20 a second, spat 10 m; 150 to its head frees you), fluke slam (the low ring), spout volley (5 lobbed water
  bombs with rings), wave wash, and from 75% the bubble net round the furthest tame (inside it swimmers sink, waders slow;
  then it lunges up through it). A lunge that ends 10 m out from the pool or into a tower beaches it 5 s (x1.3, stance
  open, beam counts double). **The Sluice Breaks** at 50% (it rears 16 m, every photophore flares; the transition move,
  half damage taken): it rams the east sluices, a surge crosses the flat (60 and a knockdown unless you're up high or in
  the air), and the Pound floods 4 m over 10 s (a water volume and a surface on every machine from the replicated burst
  time). Phase 2: breach (a tower in its line is broken: the eight stumps on the flat are breakable props now), undertow
  (swimmers within 15 m pulled in 3 s, swim sideways), coil-snap-lash, and every 30 s it surfaces 4 s to breathe (a 12 m
  plume; the blowhole takes x1.5 and breaks at 1,000: no more spout volleys this phase). The hidden **Maelstrom** (25%,
  with artifacts): the Pound spins, swimmers are drawn to the eye (20 a second there), it rides the vortex wall and rams
  out at a perch every 6 s. **The Sun**: three Sunwatch mirrors stand on the wall's plinths: E takes one and it follows
  your aim; in daylight (06:00-20:00; Overcast half; Sea fog, Rain, Squall none) or with a sunstone loaded (E again, 30 s
  each, day or night) it throws a gold beam drawn on every machine; 2 s of beam on a part (head, blowhole, flank, fluke)
  dries it 20 s (x1.5 damage, cracks and dust), once a part a phase; 3 s of beam breaks the Maelstrom 8 s. A sunstone
  flare's burst is a second of beam; Sun path hits count a second each and take x1.5. The Tide altar and the run-back
  stone 50 m out from the north stair. **Drops**: Thalassor's core, tide essence x5, ambergris, the Coral keep
  furnishings blueprint (the set rule), its head (first kill), the Leviathan pearl (part: a dodge in the water gives back 10 stamina, once
  a second); the minis their trophies, shards and essence. Stand-in voices and every boss sound and effect as rows.
  Not yet: the Tidebreaker (Thalassor's weapon) waits for the boss-weapons cook.
- **Ocean (4): the coast's world, and the Ocean goes live** (cooks/biome-ocean.md 2.8-2.11, 2.19-2.21; plan
  build-biome-ocean.md 2.8-2.11, 2.17-2.19). `ocean` joins `world.liveBiomes`: the coast, its creatures, hazards, shrines
  and Hae-won are in the game (the three minis and Thalassor come with Ocean (5)). **Hazards** (`WROceanHazards.*`): five
  **rips** at the White Strand's bar gaps, an 8 x 120 m lane pulling 250 cm/s out to sea on the falling tide (170
  rising), a pure function of the tide and where you swim so it never corrects; swimming straight against one costs the
  fast stroke double, and out by its side is the way (a line on screen the first time; Hae-won's second quest checks the
  side). Foam and kelp drift out along each lane. The shelf's **blowholes** and the **Spouting Horn** breathe from
  mid-rising to high water, each on its own 9-16 s beat: a 1 s tell (boom, hiss, spray, the rock shaking), then the
  column: 40 and thrown 6 m up (the Horn 18 m); jump just before and you ride it unhurt, and the Horn's ride lands you on
  secret O-S3's ledge. The six **surge channels** send a wave up every ~14 s (a 1 s heave of white at the mouth): 30, a
  knockdown and dragged 6 m out. Two **man o' war fleets** drift a slow loop with the wind on the reef's sea (code-built
  blue-violet floats with their crest and 8 m tentacles, every machine drawing the same); a touch stings 25 + poison 50
  (half on a swim mount or in Reefmail 2), a glassy tick within 6 m; a Squall blows one sail of each fleet onto the
  strand, still stinging. The **air pockets** (the Pearl Cave, the Drowned Hall's dome, bell chamber, King's tower and
  archive) are air over the water: your breath comes back there. **The King Tide** (world.json `events.king_tide`, every
  ~3 real days for a game day): the warning (the sea draws back, every chime beacon rings with no wind, the drowned bell
  under the reef, the flocks lift inland); the Low (-6 m; 3-5 Kelpgrazers and Driftbacks stranded on the flats, tamed by
  offering food three times as fast; 4-6 Reefjaws bound in the deep pools, x1.3 damage taken; Spinecrabs out on the
  flats; nodes x3, pearls x2); a spawning night if the Low falls 20:00-06:00 (glowing clouds off the coral, every
  tidecoral regrows, Glowrays tame twice as fast); the Return (a white line and a roar out past the reef at T-10 min;
  the 3 m bore at T-3 min running in at 6 m/s: below the Tsunami Line 80, carried 20 m, soaked; build pieces below the
  line 200 once; standing above the stones counts for Hae-won's fifth). **Weather** (weather.json ocean): Squall 15
  (rain and gale, surface swimming x1.5 stamina, man o' war inshore, Reefjaws x2 at sea; no lightning on land: the
  open-sea mast strike waits for boats), Sea fog 15 (70 m, most things notice you later), Rain 15, Overcast 15, Clear
  the rest. **Shrines** (world.json): the Great Shrine of the Mirror Pool, the Driftwood Shrine, the Gate Shrine at
  Saltgate's mouth, the Kelp Stack Shrine on its sea stack's top, the Lighthouse Shrine in the broken lamp room (their
  guards per the cook). **Hae-won**, the Harpooner (the Tide path's master, on the porch of her stilt house over the
  Mirror Pool) and her six quests: First breath (the Kelp Cathedral's anchor stone: the Diver's draught), Sideways (out
  of a rip by its side: swim fins), A line on the reef (5 harpoon or thrown-spear hits under the water: the Whaler's
  harpoon), Coral for the helm (show her a diving helm: shark-tooth arrows and the helm's recipe), The stones say (all
  nine tsunami stones read, or above their line when a King Tide comes back: the sun mirror), Tie the Tyrant (the Reef
  Tyrant beaten after tying it off: Hae-won's knife; it completes once the Tyrant lands in Ocean (5)). Event quests sent
  as "event" + the deed now count everywhere (the Fungal caverns' two were silently not counting). **Secrets** O-S1..S6
  as spots, each open only in its window or with what it needs, and saying so plainly: the bell window (midnight at the
  top of the flood), the dyke vault (the sluice key), the Horn ledge, the mirror line (noon under a clear sky), the
  Lazarus ledge (your Pearldiver finds the way), the Low Gate (the King Tide's Low). **Tie-off**: E by a mooring stone
  with a harpoon line in hand ties it off (the struck body is tethered). **Gear** (items, recipes): the Diver's draught
  (breath x3 for 10 min), swim fins (swim +25%, land -10%), the Whaler's harpoon (a thrown spear on an 18 m line: small
  things are hauled in, anything can be tied off), beeswax plugs (no Siren lure, no Gullraider mob call), the sunstone
  flare (a 2 m burst of daylight: blind 25), shark-tooth arrows (bleed 20, x1.1 on swimmers), the eel-skin waterskin (60),
  the pearl ring (+3% Flow, +5 s breath), the pearl circlet, the diving helm (breath x2, no crush to 40 m), Hae-won's knife
  (soak 20 a hit in anyone's hand), the harpoon head, gold coin, sun disc, ambergris. **Life skills**: Diver (breath
  x1.5), Pressure (15 m more before the crush), Current rider (a rip carries you x1.5, against it x0.5), Salvager (sunken
  caches within 40 m show you a thread of bubbles) and Abyss diver (no crush) are live. **The Lazarus Fish** bites only
  in the Lazarus Deep's black water (fish.json water `lazarus`). **No building in the Drowned Hall.** **Invasions**: the
  Ocean's side through Saltgate (Old Barnacle leading Spinecrab ranks and Gullraider flocks), dormant until the Desert
  is live. Effect and sound rows for all of it (stand-in sounds `_standin`).
  Not yet: the minis and Thalassor, the Pound's mirrors and sluices (Ocean (5)); fire popping a man o' war's sail (no hook
  for fire on a non-character yet: LATER-COOKS); the Ocean's portal slots stay hidden (no Ocean fold kit).
- **Ocean (3): the sea's creatures** (cooks/biome-ocean.md 2.12; plan build-biome-ocean.md 2.12). No sea pack exists in
  `Content/`, so all eleven are built in code the Sky's way (`UWROceanBeast`, `WROceanBeast.cpp`): every vertex keeps its
  part and its place along the body and is re-placed each frame from how the real animal moves. The **Reefjaw** (a 6 m
  tiger shark: bronze-grey back with faded bars, bone belly, tall dorsal and scythe tail beating side to side, the wave
  growing toward the tail; its goblin-shark jaw a part of its own that shoots 120 cm forward on the bite), the
  **Tidecoil** (a 3.5 m honeycomb moray ribbon undulating its whole length, a pale inner jaw in the throat, a row of
  organs down each flank that light blue-white on the shock pulse), the **Spinecrab** (a spined rust-red dome on eight
  stilt legs stepping in alternating fours with planted feet, a crusher and a blue-green club that cocks back; buried,
  only its blue eyestalks show; it turns over on its back when its guard breaks), the **Gullraider** (a dark skua body,
  white wing flashes, hooked bill, a scarlet-orange throat pouch that swells), the **Wavecharger** (an upright seahorse
  head on ring plates, olive-gold fronds streaming, a dolphin's tail stock that drives and curls), the **Driftback** (a 5 m
  leatherback dome with seven keels, a barnacle-and-weed garden, long rowing flippers), the **Glowray** (a 4 m midnight
  manta whose wings ripple root to tip, curled horns, a barb that arches; blue-green spots brighter at night and pulsing
  in sync in a ring), the **Pearldiver** (a sea otter on its back, silver head, its stone on its chest, cracking shells),
  the **Kelpgrazer** (a 7 m bark-hide sea cow, whiskers, a forked fluke stroking up and down), the **Tidefowl** (a
  puffin-billed eider) and the **Ripplefin** school (thirty silver-and-green mackerel darting, balling into a spinning
  sphere when a Reefjaw is near). All die belly up. **Their state** rides a replicated `UWROceanBody`; **their brains**
  are `FWROceanAI` hooks beside the other lands' (wild, tame, row allowed / started / strike, resolved, incoming,
  damaged, died, mash): swimmers hang at neutral buoyancy (`bHoldDepth` on the movement) and steer up and down inside
  their depth band, never into the shallows on their own, and circle at the edge facing someone on the land. The
  Reefjaw's slingshot bite; its thrash-drag (caught, you're dragged 6 m down at 15 a second for 2 s with no breath back;
  100 damage from allies or mashing frees you); the breach strike (only at someone at the surface: a bubble column and
  thrum 1 s ahead, then up through it); the surf lunge (at someone on the wet sand: out of the surf and stranded belly
  up 1.5 s taking x1.3). The Tidecoil waits in its hole and strikes what comes within 4 m; its second jaw drags you to
  its hole (any ally's blow, fire or a shock frees you); the shock pulse hits everything in the same water, its own kind
  too (2 m on land; grounded immune); at low tide it slithers to another pool. The Spinecrab buries and bursts out at 5
  m; its shell guard (when you swing at its face) takes x0.3 from the front and 60 stance flips it 2 s (x1.3); the club
  snap's cavitation pop is a second hit 0.06 s behind (a block takes both; under water it hits all within 1.5 m). The
  Gullraider's snatch takes one food or fish stack (5 at most, never gear) and flies it to the Gullery: kill it within a
  minute and it drops where it falls, or it's left in a bag at the colony; its mob call brings every Gullraider within 50
  m, once a fight. Wavechargers, Driftbacks and Glowrays defend each other (the herd's click chorus); Glowrays flare
  (blind) and glide off. **Taming**: the Reefjaw's path magic (10+ Tide points, in the water with it, knocked out or
  soaked under 30%: hold E 4 s, 30 Flow, then feed it; the prompt, the hold and the release work like the Prismback's);
  a Wavecharger egg eased out of a sleeping male's pouch at the Kelp Cathedral (hold E 3 s; not sneaking or swimming, or
  one time in four anyway, the herd wakes and comes for you). The Wavecharger is a swim mount that dives (hold Dodge to
  go under to 40 m on your own breath, Jump to rise, nothing held keeps its depth; `diveDepth` / `depthRange` are new
  creature fields). A tame Glowray shows hostile swimmers' bubble lines within 30 m; a tame Pearldiver brings you pearls
  from clams within 20 m and marks sunken caches within 40 m with bubbles. **Populations** (`UWROceanLife`, tuning
  `oceanLife.tables`): each sub-zone's day and night weights from the cook (2.12.3), about 12 kept round each survivor,
  filled 60-110 m away out of sight (swimmers in water deep enough for them, crabs and Tidefowl on the sand and shelf,
  Gullraiders over the cliffs, Tidecoils in holes on the floor; at night the herd at the Kelp Cathedral, Driftbacks
  hauled out on the Turtle Beach, Glowrays in rings over the reef), taken in when nobody is within 220 m. Beats: hunting
  Reefjaws go for Kelpgrazers and schools; a kill in the water leaves a blood cloud and the Gullraiders come circling it.
  **Rows**: 11 creature rows, 10 attack sets (2.12.2), 14 items (raw fish, sharkskin, shark tooth, eel skin, shock
  gland, crab meat, frond, turtle hide, ray wing, photophore gland, otter pelt, fat, Wavecharger egg, tide essence).
  **Effects and sounds**: 48 effect rows and 54 sound rows for the whole Ocean so far (the water's bubbles, kick,
  splash and shock; the Beacon Stack's fire, surf crests and wash, spray over the Pound, god-rays, drips, gulls wheeling;
  every Tide spell's look and sound; the creatures' moments) and 11 voice families: pieces 1 and 2 named them in code
  without table rows, so they were silent and invisible until now. Sounds are stand-ins (`_standin`).
  Not yet: the minis and Thalassor (piece 5); the hazards, King Tide, shrines, Hae-won, gear (piece 4); nothing here
  shows until the Ocean goes live.
- **Ocean (2): the Tide path** (cooks/biome-ocean.md 2.17-2.18; plan build-biome-ocean.md 2.16). `Data/paths/tide.json`
  (22 nodes: trunk Water bolt / Flow capacity / Soak chance / Wave cut; Undertow, Harpooner and Tidecaller branches; root
  passive Gills), numbers in tuning `tide.flow`, `tide.path`, `tide.combos`, `spells.<key>`, `wildbrands.wave_cut` /
  `harpoon_throw`, `nodeEffects tide.*`, `passives.anchor` / `tow` / `leviathansHook`. **Flow** is a new owner-replicated
  attribute (`Flow` / `MaxFlow`): 100 + 15 a capacity rank; +5 a second moving over 300 cm/s on the ground, +8 sprinting,
  swimming or on a swim mount (Gills x1.5 in water), +10 a dodge or kick-dodge, +15 a perfect dodge (the water ribbon),
  +4 a weapon hit while moving; after 1.5 s under 150 cm/s it drains 8 a second (a rooted cast holds it). A sea-green bar
  under your health that ripples while it fills and flashes when a press is refused (and the `-oldui` bar; Mana's was
  missing there too and is added). **Gills** (main path): no breath limit, crush only past 80 m, x1.25 under water, every
  weapon at full speed and charged heavies under water, Flow x1.5 in water. **Abilities** (`WRAbilitiesTide.*`, under
  `tide` in `ClassForNode`): Water bolt (full speed under water, homes on creatures), Riptide pull (a 30 degree cone pulls
  5 m, +1 m a Drag rank, the highland half way at Drag 3, never bosses, lowland stagger as they arrive), Whirlpool (holds
  lowland / midland, slows the highland, soaks), Maelstrom (a 10 m vortex dragging everything to the eye at 3 m/s, x2 at
  the centre, bosses only soaked), Harpoon throw (a spear on a line, `AWRHarpoonLine`: press again within 1.5 s to reel
  small bodies in; held: Anchor pins the highland 3 s / slows a mini; Tow pulls you to a big body or to any wall, rock or
  hull the harpoon struck within 18 m, i-frames on the last 0.2 s; Leviathan's hook makes it a chain that drags a boss 3
  m with 60 stance and a 1.2 s stagger, once each 30 s), Healing wave (a 6 m wave rolling 12 m that heals every ally it
  passes and passes enemies harmlessly), High tide (a 10 m wave: heals 60, knocks lowland / midland 6 m, staggers the
  highland, 40 stance on bosses), Cleanse (every status and buildup off the ally under your crosshair), Tidal shield (35
  HP on the shared shield layer; it bursts when broken, soaking attackers within 2 m), Wave cut (the Wildbrand). The line
  is a sagging cable drawn on every machine that pulls straight when reeled, glows sea-green when anchored or tied, and
  is a chain with the hook; it breaks past 27 m or at 600 pull. Passives: Soak chance (+10% soak, +6 soak on weapon hits a
  rank), Drowning (soaked survivors lose 6 stamina a second; soaked creatures regain no stance and take +15% stance),
  Heavy water (a deeper soak slow and +1 s a rank, on creatures), Barbed tip, Quick reel (`<node>_cooldown` node effects
  now shorten any ability's cooldown), Mending tide, Current (+6/12/18% speed tags, so the owner predicts them). **Combos**
  (combos.json): Hot spring, Boiling sea, Live water, Thunder tide, Rain, Swamp guardian, Flash freeze, Frozen maelstrom,
  Life tide, Shark harpoon, Tidal dead, Depths. **The body**: Flow brightens the sheen; at full strength it glows faintly
  under water and the gills flutter (`WRTidePath::ApplyLook`; the skin's own Underwater switch opens them). Paths screen
  colours for Tide (and Arcane's, which fell back to Fire's), deeds count water hits as Tide's (and arcane as Arcane's).
  Node glyphs for all 22 nodes and the path's wave mark (`Tools/ui_glyphs.mjs`, 45 PNGs). The harpoon is modelled in code
  (`code:harpoon` / `code:harpoon_chain`); a modelled shot striking the world now calls its `OnLanded`.

- **Ocean (1): diving, breath and depth (every water), the tide, the coast's land and its places.**
  **Underwater play** (`WRUnderwater.*`, numbers in tuning `underwater`): a new rebindable **Dive** (Left Ctrl; on a pad,
  hold Dodge) sinks you, Jump rises (hold: surface fast), neither holds your depth; under the surface you swim where you
  look. Dive / Rise ride the saved move's two spare engine bits, so they are predicted and the server agrees
  (`UWRCharacterMovementComponent::PhysSwimming`: neutral buoyancy wholly under). 300 cm/s, fast stroke 450; Gills x1.25;
  worn `swimSpeed` gear. The Dodge in the water is a 400 cm 3D **kick-dodge** (i-frames 0.2 s, 14 stamina) under the
  surface, a 250 cm surface roll on it; a tap kicks, a hold dives. **Wading** 60-140 cm: run x0.85, no sprint over 110 cm.
  **Breath and depth** (`UWRDiveComponent` on every survivor; server-run, owner-replicated): 30 s + 0.6 s a Swimming level,
  Diver x1.5, helm / Reefmail's four / Deepbreath x2, the Diver's draught's 90 s floor, the pearl ring's +5 s; refills in
  3 s at the surface or in an air pocket (any non-water volume over the water); out of breath 10 a second through
  `ApplyHit`, no floor; below 25 m (40 helm / Pressure, 80 Gills, none Abyss diver) 5 a second. The HUD draws a thin
  sea-green arc round the crosshair under water (pulsing below a quarter, with a heartbeat), the depth beside it past 10 m
  (coral orange past your limit), the screen's edges darken with each tick; a pressure hum past 20 m, an ear-pop at 25 m,
  a gasp coming up. **Under-water rules**: thrust weapons full speed, others x0.8 (Gills none), no charged heavies for
  greatswords / hammers / axes, guard stamina x1.2, bows won't draw, crossbows half range, bolts x0.6 (Tide's 1), fire x0.3
  and no burn, lightning spreads 4 m through the same water (`WRUnderwater::SpreadLightning`), only `underwater`
  Wildbrands (Flurry, Skaldrith's soul art, Static strike flagged); the camera comes in to 2.5 m; the sky's fog becomes
  the water's murk round your head (40 / 25 / 12 m by band; halved in Sea fog) with a blue grade. F1 page: "In the water".
  **The tide** (`WRTide.*`, tuning `tide`): highs 00:00 / 12:00, lows 06:00 / 18:00, +-1.2 m, plus the King Tide's -6 m
  (`AWROceanState`, replicated); local to the B2 coast's box with a 300 m ramp; every machine works it out from the clock.
  The swimmable tide water is a set of water + air volumes over the box (`AWRTideWater`, priority over the still sea)
  that follow the level; the drawn sea's tiles there are re-placed (`AWRSea::SetRegionOffset`; its squares 32 m over the
  box). `UWRWaterSubsystem`'s depth, drinking and the creatures' wading read the tide (`WRTide::SurfaceAt`).
  **The land** (`node Tools/terrain/ocean.mjs` -> `Data/lands/ocean.json` + `ocean_ground.bin`, a 5 m heightfield): the
  strait between the Sky's Chain Cliffs and the Storm crown / Swamp estuary: the Spine's east face and Saltgate's 60 m
  saddle, the Salt Terraces' six benches, the Pound's basin and the Sluiceway, the Blowhole Shelf with its raised beach,
  the White Strand's beach, dunes and bars with rip gaps, the Gate Inlet's salt marsh, the kelp shelf to 25 m, the reef
  crest, the slope, the Blue Wall to 70 m and the open floor; the sea floor is drawn and coloured by depth, so the water
  reads its depth; three camps above the Tsunami Line. The cook's y is squeezed into this world (`Y()` in the script).
  **The places** (`Data/ocean.json`, `FWROceanData` in `WROceanTypes.cpp`; built in code on every machine by
  `UWROceanWorld` / `AWROceanScenery`: `WROceanScenery.cpp`, `WROceanSites.cpp`, kit `WROceanLook.h`): the eight
  landmarks (the Pound's ring wall with its gates, stairs, towers and mirror plinths; the Drowned Colossus; the Beacon
  Stack with its stair, causeway and clan-lit fire; the Spouting Horn and its ledge stack; the Dyke Head with the empty
  key-hook and the vault door; the Long Dyke's eleven stumps and wall top at -1 m; the leaning Reef Lighthouse; the Bell
  Tower), 27 hand sites, 146 kit POIs (a POI within 241 m of anywhere), five caves (the Saltkin Mine's adit, the Blowhole
  Grotto, the Pearl Cave's outcrop, Siren's Hollow's headland, Lazarus Deep in the Blue Wall), the Drowned Hall's eight
  rooms (the bell that swings, the sand that slumps at the Low Gate), the nine tsunami stones on the 6 m contour, and the
  decoration rule in 250 m cells (sea-grass, driftwood, tamarisk, terrace walls, barnacle bands, kelp to the surface,
  coral, clams, urchins, mangroves). Moving parts glide on every machine from the clock and `AWROceanState` (the Tide
  Clock's float, the drowned bell, the Low Gate's sand, the Pound's sluice leaves, the beacon's fire).
  **What you take** (server): 495 nodes from `ocean.json resources` (tuning `oceanWorld.nodes`): tidecoral breaks off
  only under the water and whitens 10 s after the tide leaves it in air (`UWROceanCoralLife`), the wild sea kelp and sea
  grapes give their seeds, x3 in the King Tide; 224 giant clams opened by hand (clam meat, a pearl 2%, x5 with your
  Pearldiver near); keepsakes, the Sluice key, the drowned bell's rope, the nine stones to read, the Beacon Stack's fire
  (4 wood, for your clan), the Tidefowl burrows; caches at the larder, the fallen span, the market, the Impaled Ship, the
  barque, the Whale Fall and in every castaway hull, drowned house and sunk barrel (`AWROceanSpot`, `world ocean spot`).
  New items: pearl, sea-glass, driftwood, oyster, urchin, clam meat, Tidefowl egg, kelp ash, bronze scrap and sheet, iron
  nails, gold leaf, glass, the worn harpoon, the Sluice key, eight lore keepsakes, four recipe scraps; recipes glass
  (kelp glass), bronze from scrap, iron from nails. The `ocean` row in `world.json biomes`.
## 0.8.0: the Fungal caverns (the Spore land)

Aaron (lane build-biome-fungal: requirement ledger R1-R60, build research and plan in showcase-notes
cooks/build-biome-fungal.md, building cooks/biome-fungal.md). Landing in pieces; compiled (editor target) after each;
not played here (Aaron tests). Live from Fungal (1): `fungal` is in `world.liveBiomes`.

- **Fungal (7): the caverns' sound** (fungal 2.15-2.16; plan 2.15-2.16). `Data/Audio/sounds.json`: 73 events (the
  hazards' tells and flashes, lines, springcaps, cap-falls and the knockers, the mole's knocks, the vents, the webs, the
  creatures' and bosses' signature moments, the Spore path's proc feedback: the plant's wet tick, the popping chain),
  16 creature voices (the nearest family, pitched), 8 beds and 19 music pools, all stand-ins from the recordings we have
  (`_standin`: the fused calls and the 70 BPM Bb Locrian cues of the cook are a later audio job). `UWRAudioDirector`:
  the caverns' beds by zone (`fungal.F1.day` / `.night`, `fungal.F2`-`F5`, `fungal.HG`), the Flue's roar on the Fall
  Field, and its one **planned silence** (stepping onto the Fall Field the music fades over 4 s, 20 s of only the roar,
  then `sub.fall_field`); the cues by zone (`explore.fungal.surface` / `.a` Gardens / `.b` Halls / `.c` Webs / `.d`
  Grottos, `night.fungal`, `combat.fungal`, `mini.fungal` and each mini's, `boss.mycelorn.p1`-`p3`,
  `sub.heart_grotto`, `camp.fungal`) and `layer.sporefall` (the Heart pulse over whatever plays). Compiled; not played.
- **Fungal (6): the Spore path** (fungal 2.17-2.18; plan 2.17). `Data/paths/spore.json` (trunk, Rot, Colony,
  Symbiote; gates 0/5/10/14/17/20), tuning `spores`, `sporePath`, `spells.*` (sporeCloud, detonate, blight, sporeling,
  fungalBehemoth, sporeArmor, livingColony, infectStrike), `wildbrands.infect_strike`, `nodeEffects spore.*`. **Spores**
  (`UWRAttributeSet::Spores/MaxSpores`, cyan #39E6C2 bar in both HUDs, a refused press flashes it): 100 +20 a capacity
  rank, 5 a second, x2 in any spore cloud, +3 a detonated Spore. **Planted Spores** (`UWRSporeHost`: replicated counts by
  planter, cyan nodules on the body every machine sees; 20 s, 10 a target +1 a capacity rank, 5 on players).
  `WRAbilitiesSpore.*` (registered under `spore`): Spore cloud (a real `AWRSporeCloud` that plants 1 a second),
  **Detonate** (free with Spore cloud: its own quick slot; the chain of bursts 0.05 s apart, 8 + rot 10 each, x0.6 on
  players), Infect strike (Wildbrand, plants 3), Blight (a rot cloud spreading 4 to 7 m), Sporeling (60 HP, bite plants
  1), the Fungal behemoth (a new `fungal_behemoth` row on Grimjaw's heavy biped rig with a cap for a back: slams plant 2),
  Spore armor (-15%), Living colony (a walking spore cloud: plants, poison, heals 1.5% an enemy). `WRSporePath.*`:
  Immune system (main path: no poison or rot, so clouds are harmless; `Passive.ImmuneSystem`), Rot chance, Decay (rot's
  damage), Corrode (x1.15 on the rotting, bosses 1.10), Lingering (rot's seconds), Burst, Pandemic (rot jumps every 2 s,
  threads shown), Swarm (cap 1 + a rank, 6), Host (a free sporeling out of a Spore-carrying kill), Hive mind, Thick
  spores, Regrowth, Toxic blood, Adrenal, Bloom body; summons are never tames (not counted, not saved, no body, not
  counted for boss HP). Combos (`Data/combos.json`): Spore drift / Plague wind, Combustion / Ash colony, Static cloud /
  Neural spores, Mycorrhiza / Forest floor, Hardy colony / Ice bloom, Infected wounds / Blood colony, Bog / Swamp colony,
  Fungal puppets (the Necromancer's raise) / Endless colony; Arcane and Void pairs shown only. The Sporestalker's
  **path magic** (hold E 4 s with 10+ points and 10 Spores on one knocked out or under 30% and rotting: your Spores
  burst softly in its stalks, a full narcotic dose). The body (`WRSporePath::ApplyLook` over the existing freckle
  pattern): the freckles glow only in the dark, the slow 0.3 Hz wave at full strength, blazing in Living colony; the
  path's colours in the paths screen; 47 glyphs (`Tools/ui_glyphs.mjs`, rendered for the new ids only). Compiled; not
  played.
- **Fungal (5): the bosses** (fungal 2.13-2.14; plan 2.13-2.14). Rows in `creatures.json` and `attacks.json` (39
  moves from the cook's tables), numbers in tuning `bosses.<id>`. `WRFungalBosses.*` (`FWRFungalBoss`, hooked beside
  the Crystal caves' in `WRBoss.cpp` / `WRBossCombat.cpp`; `UWRFungalArenas` places them when a survivor is within 300 m)
  and `WRFungalBossLook.cpp` (the arena things and the bodies, built in code). **The Sporemother** (Kilnmite rig x5.2:
  the translucent abdomen with its glowing eggs, the cap crown, the spear hypostome) in the Brood Doline: six wall sacs
  (`AWRFungalBossProp` sac, 150 HP, any fire kills one) hatch 3 Mycomites every 25 s, each burnt sac staggers her; the
  Egg toss lobs two sacs that hatch 1.5 s after landing (duds once every sac has burnt); the Brood press pins you 2.5 s
  with four mites latched (150 on her abdomen frees you); her Spore vent is a real cloud: light it with her in it for 200
  and a 3 s stagger. **The Rot King** (Rimeshell rig x5.6: the 3 m crown of black caps dripping slurry, the bronze hooks)
  in the Steeping Vats: the full vats and the pools he spills (crown slam 6 m, Rot spread 8 m, the Shell spin spreads
  them) heal him 1.5% a second and rot you; frost freezes a pool 15 s, frostbite stops his healing 12 s, a wind hit dries
  his crown 10 s (no new pools); the Rot belch's five ticks; the Engulf (150 on his head frees you). **The Weaver**
  (Kilnmite rig x2.6, eight 4.5 m banded legs, mirror eyes, the constellation abdomen) walks her 1.8 km loop of the Webs
  at night, rests 4 min at the False Sky and sleeps hanging there by day; she webs where she settles (a sheet every 10 s,
  up to six): x1.6 on web, x0.6 off it and no Starfall drop; fire burns web (a flashed cloud all inside it), wind tears 8
  m (`WRFungal::Wind`, the Gale flask); the Web volley's three nets, the Starfall drop out of the dark with its thread
  tell, the Cocoon (fire frees you; else hauled up and dropped 6 m); she eats Glowgrubs and Caplings and kills
  Sporestalkers she meets. **Mycelorn** (all code: the 24 m amber stipe round a titan's ribs, the summited host, the torn
  veil, the 36 m cap, its gills lit or dark, a hundred swaying tendrils and twelve bone-clubbed ones, the Heart-seed beating
  35 a minute): rooted in phase 1 (Club slam, Lash x3, Gill spores that leave clouds, the Spore mortar's pods, the
  Sporeling wave, the Engulf with its five bursting Spores, the Summit call on the furthest tame from 80%); the **choke**
  (its own cloud pushed onto it by wind in the last 2 s: 4 s stagger, stance open, the cloud spent); four **Draught gates**
  (plugs of 600 HP, fire x2: broken, a 12 m lane pushes every cloud in it 15 m for 10 s; they regrow in 45 s); its gills
  (1,500: torn, no breath 30 s); weak to Wind x1.5. The Sinking Root at 50%; phase 2 it travels the veins (the shortest
  path lit, `FWRFungalData::VeinNodes/Edges`) to a fairy ring and erupts (into its own cloud: a 5 s choke), Root lash
  line, Erupt-spin-slam, twelve mound pods exhaling its clouds every 20 s (burnable); hidden phase 3 the Whole Cavern
  every 8 s (lines web a third of the floor, the walls exhale, cap-falls over three of you, the elders puff), the
  Heart-seed shown (x1.25), Lash x4. Run-back stones, summoning stones on the caverns' floors, the Spore path altar on
  the south terrace, the Hive spore part (a kill bursts in a 4 m cloud your party breathes unharmed). 14 new `fx.json`
  rows. Compiled; not played.
- **Fungal (4): the ten creatures and the Sporelings** (fungal 2.12; plan 2.12). Rows in `creatures.json` (biome
  `fungal`, element spore, resists spore_cloud / foul_air; rigs borrowed and recoloured through `M_CreatureTint`):
  **Sporestalker** (Rimeclaw rig), **Rotmaw** (Rimeshell x2.6), **Mycomite** (Kilnmite x0.5, 25 HP swarm),
  **Webspinner** (Kilnmite x1.9), **Tunnel toad** (Magmaw rig, mount), **Shroomback** (Basaltback rig, hauler 220),
  **Truffle mole** (Pumicehog rig), **Glowgrub** (Rimeshell x0.45, light), **Capling** (Snowpuff rig), **Puffball** (its
  whole body in code) and the bosses' **Sporeling**; 30 attack rows in `attacks.json` from the cook's table (2.12.2).
  `WRFungalCreatures.*`: `UWRFungalBody` (replicated flags + the look built in code in `M_FungalGlow`: the stalk crest
  with cyan tips that swells for the volley, the gill ruff that flares for the bite, the Rotmaw's cap mound and its
  glowing deepcap lure, the mite caps, the Webspinner's eight 4 m banded legs stepping with its speed, eyes and dotted
  abdomen, the toad's throat sac, the oyster garden and club tail, the star nose, the grub's lantern and light, the
  Capling's spotted cap, the floating Puffball sac and tendrils) and `FWRFungalAI` (hooked beside the other biomes' in
  `WRCreature.cpp`, `WRCreatureCombat.cpp`, `WRStormCreatures.cpp`, `WRCharacterCombat.cpp`): ceiling hunters (they
  climb a cave hall's roof, drop on what walks under with grit or a bright thread as the tell, climb back after a fight);
  the Rotmaw's **mound** (reach for the lone cap: the lure snap's 1.5 s hold; near the mound: the burst; strike the lure
  from range and it comes out stunned 2 s, credit for Ilmari's "The lone cap"; its belly x1.3 while it rears); the
  **latch** (one per limb, four at most, x0.9 speed each through `WRFungal::MoveScale`, drain and poison a second, off
  by a roll half the time, fire, a hit or its death); the **stalk volley** (five lobbed pellets, each a 2 m cloud), the
  **web net** (webbed 2 s, mash frees sooner), the **croak blast** (lines within 8 m snap, the colony rallies), the
  **leap slam** (12 m, a low ring: jump it), the **rot belch** cone (four ticks); reactions (the spore shake, the
  garden puff and the Shroomback's tuck, the Glowgrub's flash, the Capling's puff, the Puffball's 6 m burst, at once in
  fire); warm light draws Mycomites from twice as far (twice again in the bloom); a Webspinner answers a twanged line;
  the Shroomback's garden halves spore buildup within 3 m; the tamed mole senses ore, deepcap and the hidden doors within
  15 m, knocks toward them and marks cap-falls 10 s early; the toad's held Jump charges its leap (0.6 s), a ridden
  landing slams 3 m. Living beats: Rotmaws eat Caplings at their lures, Webspinners reel Glowgrubs up into the False
  Sky, Sporestalkers stalk the Toad Leaps and the croak scatters them, Caplings ride Shroombacks. **Dens**
  (`UWRFungalWorld::StepDens`): the generator's 70 dens fill from their own or their sub-zone's day / night table
  (underground night 22-04) when a survivor is near. 16 new `fx.json` rows, tuning `fungalLife`, the Shroomback's oyster
  cap every 10 min (`farming.json`). Compiled; not played.
- **Fungal (3): the hazards and the Sporefall** (fungal 2.8-2.10, 2.21; plan 2.8-2.10). `WRFungalHazards.*`:
  **spore clouds** (`AWRSporeCloud`, replicated pockets 6-20 m: 12 poison a second after a 0.9 s grace, rot too after 10 s
  without a 3 s break, through the status component; the Immune system, a filter mask or Sporeweave 4 pass, the spore wad
  takes x0.3, the caverns' own creatures ignore them; **wind** moves them 6 m (a wind spell or the Gale flask 15 m) eased
  over 0.8 s, **fire** (a fire blow, a fire bolt's impact, a burning body, a torch or a flame lantern carried in) flashes
  them after a 0.9 s whoomp for 40 + burn 40 to all inside, gone 2 game hours, **frost** settles them as spore snow;
  the Spore bloom swells the caverns' own half again; rain lays the surface's down). **Lure lines** (`AWRLureLines`:
  the Lure Gallery's, the False Sky's low lines over its routes, the web pockets'; beaded glowing threads; a brush twangs
  0.9 s, then grips 2 s, then reels you 3 m up; a light swing cuts 1.5 m, fire burns 3 m, wind tears 8 m; crouch passes
  under; cut lines regrow in a game hour). **Springcaps** (`AWRSpringcap`: creak 0.6 s, jump for 9 m with 20 degrees of
  aim, a 6 m drop fires it, a blow throws its rider sideways, 20 s to recharge, its cap squashing and springing back).
  **Cap-falls** (`AWRCapFall`: loud work within 15 m sets a Webs ceiling knocking, the dust shaft its last second, 70 and
  a knockdown in 3 m, a Knocker idol nearby gives a second more). **Foul air** (no sprint, stamina regen x0.5, 3 a second
  after 20 s, fire spells gutter out). **The Breath vents** on the Fall Field (`AWRBreathVent`: the bronze flap on its pin
  lifts on each exhale; the plume is a cloud column up the shaft; the Sky lane's Aeolith ring now reads the same clock,
  30 s in the Sporefall). **Doors and secrets** (`AWRFungalSpot`, E: the Sealed Gate's web burns 3 s or tears in wind,
  the mole wall a tame Truffle mole digs, the fifth tunnel a mole knocks and a pick breaks, the Ring of Caps' altar
  slides at midnight for a toad tame, the Heart Gate opens from inside, the Seed Vault in the Sporefall). The glow paste's
  cold light, the gold Breath, the **Sporefall** (`WRFungalEvents.cpp`: the 35-a-minute beat, flush patches with their
  clouds over the cape, the Desert strip and the three seeded sky islands, deepcaps on the dead in them, bloomed beasts
  with a cap on the back whose bites carry poison 20 and who burst on death), Spore drift on the surface, the
  invasions' marks, Ilmari's day and night, the Lure Gallery walk for his quest, the Gale flask (thrown) and the spore
  pot's real cloud. 34 fx rows. Numbers: tuning `hazards.fungal`, `fungalEvents`. Compiled; not played.

- **Fungal (2): the caverns' things, the master and his road** (fungal 2.4, 2.7, 2.9, 2.11, 2.19-2.21). Items (47:
  glow-moss, amadou, spore sac, capling cap, the creatures' parts, spore essence, the queen's jelly / king's slurry /
  star-thread extras, Mycelorn's core, the Hive spore part, the Heart-seed husk trophy, the filter mask (head:
  `passSpores`), the spore wad, the poison- and rot-resist draughts (`poison_ward` / `rot_ward`: half buildup, in
  `UWRStatusComponent`), the glow-cap lantern (a cold hip light, tuning `lights`), glow paste, the Gale flask, amadou
  tinder (two torches from one, no flint), chitin arrows, the knocker idol, the Farmer's and Deepfarmer rings, three
  effigies, ten lore keepsakes) and 16 recipes. The server's nodes (`WRFungalThings.cpp`, tuning `fungalWorld.nodes`):
  deepcap only on the dead (a blade doubles it, 3 game days to regrow, the Sporefall x3), glow-moss, amadou, rhizomorph
  (an axe's), silk, saltpetre, the four galleries' ores, wild oyster caps and lion's mane with their spawn, clay, each
  modelled in code (`WRFungal::NodeLook`: a deepcap on the bones it grew from, a hoof fungus on its stump...). Caches
  where the hand sites say (the terraces' tool chest, the caravan's pots, the diving bell...), the summited's leavings,
  the four secrets' pay, and the lore keepsakes (they refill, so everyone finds one). World rows: the fungal biome, five
  shrines (the Great Shrine of the Garden Doline on its floor, the Ring, Starfall, Cable and Flue Floor shrines with their
  guards), **Ilmari Kask** at the Great Shrine with his six quests (First flush fires from any harvest:
  `harvest_<crop>`; the Lure Gallery walk and the lone cap are the hazards' and creatures' events), three effigies,
  the Sporefall event row, the Spore invasion of the Sky islands through the Flue (led by the Weaver). Weather: the
  surface's Overcast / Rain / Spore drift (Clear the rest); the Spore bloom is the caverns' own clock, not a weather.
  The Stipe Maul blueprint waits for its weapon (the boss-weapons cook): not dropped. Compiled; not played.

- **Fungal (1): the land, the caverns and their places** (fungal 2.1-2.6, 2.20; plan 2.0-2.6). `node
  Tools/terrain/fungal.mjs` writes `Data/lands/fungal.json` + `fungal_ground.bin` (0.97 MB: the Sinkhole Rim, a karst
  plateau of limestone pavement cut by grykes on the Hollow Cape's west half, sea cliffs west and north, the Desert's
  north strip of dunes, the Spine's foot rising to meet the Sky land's ground) and `Data/fungal.json` (the caverns, every
  place, kit POI, resource node, cloud, lure-line hall, springcap, cap-fall, foul-air volume, Breath vent, den, arena and
  secret: read by `FWRFungalData`, `WRFungalTypes.*`). The land is priority 1 over the Sky land's west downs and the
  Flue's outer crown (`cuts`: the boxes' edges lie on both grids and the samples there are the Sky's own heights, so the
  grounds meet edge to edge; the Sky keeps a stepped ring about 300 m round the Flue's shaft, which buries its wall).
  The caverns (57 halls on three levels, 70 tubes, 7 shafts: the Spore Gardens' daylit dolines, the Glow-moss Halls with
  the 400 m Starfall Hall, the Mycelium Webs' chasms, the Flooded Grottos, the Heart Grotto's ten rooms round the Heart
  chamber, and the river passage into the Flue) are one signed-distance union meshed by surface nets
  (`AWRFungalCaves`), drawn in the new `M_FungalGlow` (`Tools/terrain/build_fungal_materials.py`, with `M_FungalVeil`;
  two small uassets): the rock's colour by sub-zone in its vertex colours and its glow (moss carpets, starthread
  ceilings, amber fissures, the teal waterline, the city's membrane) in their alpha. The glow follows the surface clock
  (0.35 at noon, 1.0 at midnight) through shared material instances (`UWRFungalWorld`). The Sky lane's Flue wall leaves
  out the one panel the river's mouth chamber covers (`WRFungal::FlueMouth`); the mesher treats the shaft as air and
  drops the skin that would double its wall. 120 POIs (35 surface, 85 under), every tube within 125 m of a place
  (alcoves). Scenery in code on the forest's FBuild with the kit `WRFungalLook.h` (lathed caps of every species with
  glowing gills, rhizomorph cables with their twist, bracket shelves you climb, the summited Deepfarmers in their four
  poses with the stalk from the skull, knocker idols, glow-cap rings, cap-houses, log beds, granaries, drying racks, jars,
  kites): the three camps on their sinkhole rims with wrecks in the coves and a gully up from each, the Ancestor Cap
  (90 m, its gills lit, the Breath rising from fissures round its foot), the Kneeling Titan, the Ring of Caps, the Fall
  Field and the Kitewright champion, the descents (the Garden Doline's spiral path with cap-terraces, the Brood
  Doline's rope stair on bronze pins, the Springcap Shaft's shelves, the Long Stair's worn treads and knocker idols, the
  Sea Cave, the Great Doline's ledge spiral), S1-S8, C1-C17, the False Sky (about 6,000 beaded starthreads and its milky
  way, the dark star's shelf stair), the Shoestring Bridge (a walkable 3 m cable), the Drowned Granary's nine silos and
  rope bridges, the Sand Falls with the caravan and the ledge behind the middle fall, the Heart Grotto's city (the
  Lantern Street's roofs of the summited, the Market of Hands, the Feeding Hall, the Elders' Tower, the Last House),
  the Heart chamber's terraces, pool and gate frames, and the plateau's juniper, boulders and foxfire deadwood. The
  caverns' lakes, river and flooded crawls are swimmable water volumes. `WRBiome::IsUnderground` is true in the caverns
  (no building, no rescue, dark), the sky light fades under rock (not on a doline's open floor), and the Sky islands'
  air over the cape stays the Sky's biome. The Spore Crossing (a longboat) rows from the island's north shore to North
  Tip's cove. Numbers: tuning `fungalWorld`. No diving exists yet, so the moat and the two sumps are flooded crawls you
  wade (LATER-COOKS). Compiled; not played.

## 0.8.0: the Crystal caves (the Arcane land)

Aaron (lane build-biome-crystal: requirement ledger R1-R50, build research and plan in showcase-notes
cooks/build-biome-crystal.md, building cooks/biome-crystal.md). Landing in pieces; compiled (editor target) after each;
not played here (Aaron tests). Live from Crystal (4): `crystal` is in `world.liveBiomes`; the Arcane path from Crystal
(5); the four bosses from Crystal (6). Not built yet: the composed music (stand-ins play), the two crystal shields (no
shield items exist in the game yet), the Prismglass spear's Soul art.

- **Crystal (6b): the three trophy talismans do what the cook says** (crystal 2.13): the Twin shard (`dodgeEcho` 0.4:
  the first blow you land within 1.5 s of a dodge lands again at 40%, `WRArcane::AfterHit`), the Warden's tuning fork
  (`quietSteps` 0.5: your steps, rolls and landings make half the noise, `WRCrystal::Emit`), the Tyrant plate
  (`shieldBonus` 0.2 on Barrier and Aegis; `blockStaminaNonArcane` -0.1 on your guard's stamina if you don't walk the
  Arcane path). They carried older stand-in stats. Compiled; not played.

- **Crystal (6): the four bosses and their arenas' machines** (cooks/biome-crystal.md 2.13-2.14; plan
  build-biome-crystal.md Part 2 P2.3-P2.7). `WRCrystalBosses.*` (`FWRCrystalBoss`, a friend of `AWRBoss` called beside
  the Graveyard's hooks; `UWRCrystalArenas` places them once the caves are built near a survivor), `WRCrystalBossLook.cpp`
  (the machines and bodies), `WRCrystalLyrathis.cpp` (her hall and fight), `WRCrystalBossState.h`; rows in
  `creatures.json` / `attacks.json` / tuning `bosses.<id>`. **The Mirrored Twins** (the Archive of Wards): one real
  knight (the Obsidian Warden rig in crystal plate: hexafoil helm, crystal longsword, kite shield) and the Spar Lens's
  double (a second actor that takes nothing, that you walk through, whose blows can't be parried); only the real one has
  a reflection in the water (its pose copied under the floor, drawn by the new `M_MirrorWater` only where you look at the
  floor; its steps ring the water, the double's don't). The lens hangs in a bronze gimbal under the light vent and turns
  a quarter every 12 s (the chain over its sprocket, the ring swinging and settling): the two trade places along its light
  over 1 s, the real one taking nothing. Three shots on the flaring lens shatter it: one knight while the magazine on
  the north wall lowers a spare down its chain, over the ceiling pulley and along the track (20 s, its counterweight
  rising in the wall slot); after three spares, one knight for good. The double makes every move at the same instant from
  its own side of you (its Mirror lunge converges from the other side); Ward guard throws shots back 3 s. **The Echo
  Warden** (the Hall of the Door): a bronze construct on the Frostantler rig with a tuning-fork head, two ear-horns that
  swivel to every sound and humming back plates; blind, it wakes to a noise and goes to the loudest one within 30 m
  (crouching is silent; a thrown stone pulls it); its Fork slam lands on the noise, not on you; a struck chime stone (the
  four are machines now: they swing, crack and break) sends it to hammer the chime 4 s with its back to you (stance open);
  three hammerings break a chime; Listening holds it still 2 s and a noise then brings the Snap lunge; every blow that
  lands brings the Resonance blast (a low ring you jump). **The Geode Tyrant** (roaming): a Prismback 12 m long with six
  rows of split geodes (basalt rind, violet druse) and a clouded eye, walking a real round along the tubes' floors (the
  Wallow, the Hall of Beams, the Chandelier Gallery, the Guano Mines, the Organ's east end, the Agate Rinds), feeding at
  its stops and resting 2 game hours in the Wallow's hot pool; a row's plates throw shots back from its side until
  strikes break it (a broken row falls away); Mana burn cracks rows instead; the Void passes; a Plate charge into a
  selenite beam shatters the beam and stuns it 3 s (chandeliers already drop on it); Glare (needs a light within 15 m),
  Shard shrug (eight lobbed shards, each landing spot glinting the whole flight). **Lyrathis, the Prism Sovereign**:
  the Ignessa rig at 9 m in violet glass over basalt with a brow gem, a crown of eight spires, ~40 chiming selenite
  needles for hair, a turning heart crystal, wrist blades (parts: a broken one is gone) and a selenite mantle. Her hall's
  eight prisms (calcite rhombs with a phantom inside) stand on bronze turntables 22 m round the dais: a disc on sixteen
  rollers in a carved race, a 48-tooth ring gear meshing a 12-tooth pinion on a vertical shaft up to a lever with a
  hexafoil hand-plate and a counterweight, a ratchet and pawl; strike the hand-plate (blade, arrow or spell) and the disc
  comes round exactly 45 degrees clockwise over 0.8 s, the pinion half a turn, the lever out and back, the pawl home.
  Prism beam: a pale guide thread from her brow gem to the prism nearest her, then three rays fanned 30 degrees out of its
  far face sweeping 40 (`AWRPrismBeam`, traced the same on every machine, stopped by walls, pillars, prisms, the dais; the
  centre ray bends toward the furthest tame); a prism left facing its own shaft throws the light up it and its spire on
  the surface beams. Shard rain (real shadows 1 s), Sovereign's grasp (2 s crush, then thrown; 150 from the others frees
  you), the Prism ward at 85% and 65% (her dome: shots and spells stop on it, blades reach through at a quarter; her own
  split beam turned onto it eats 400 a second; Mana burn x2, the Void x3, a void rift at once; broken: 3 s stagger;
  unbroken it fades at 25 s), the Sundering Flare at 50% (line of sight to her heart: prisms, pillars and the dais are
  cover), phase 2 copies standing on the prisms' lines 15 m out (they repeat her blows 0.5 s later and take nothing; turn
  the prism so the line meets a wall or a prism and the copy goes out for 20 s), Held facet, Glint lance (it stands in the
  floor 20 s as a prism; three hits break it), Prism waltz, Late Shardblade, Double prism beam; hidden phase 3 (artifacts):
  on the dais, a beam turning 30 degrees a second through every prism, all eight spires blazing, a permanent dome that
  breaks only when three prisms are turned to face her within 10 s (8 s stagger). Two run-back stones (the West Door and
  the Severance Door), the Arcane altar on the dais, her summoning stone (effigy: resonant crystal x20 + prism plate x4,
  learned on her first kill), drops (core, arcane essence x5, the Prismglass spear blueprint, the Geode sanctum decor
  blueprint, her crowned head; the Prism heart as her first-kill part and her boss-part chance). Voices, the machines'
  sounds and the bosses' music are stand-ins from the nearest existing recordings and composed tracks, marked
  (`_standin`, `_waitsFor`). **Saga Venn's fifth quest** ("Two of one") is back; a boss kill now counts for everyone who
  dealt their share. **Invasions through the Severance** (`world.json invasions.pairs`): the Crystal caves west led by the
  Geode Tyrant, the Void east led by the Echo, paying arcane and void essence (a pair may now name its own pay). **The
  Lumenhorn's bellow on order**: the whistle wheel's new Call wedge (or its rider): a 40 m noise that calls Echobats and
  holds the crystals in reach lit 20 s. New material `M_MirrorWater` (26 KB). Compiled (editor target); not played.

- **Crystal (5): the Arcane path** (cooks/biome-crystal.md 2.17-2.18; plan build-biome-crystal.md Part 2 P2.9).
  `Data/paths/arcane.json` (22 nodes: trunk Arcane missile / Mana capacity / Mark chance / Runic strike; Ward, Sorcery and
  Rune branches; root passive Deep well), numbers in tuning `arcane.*`, `spells.<key>`, `wildbrands.runic_strike`.
  **Mana** is a new attribute (owner-replicated): 100 + 15 a Mana capacity rank, refilling 6 a second in and out of a
  fight (Deep well x1.5 on the main path; Venn's ring's `manaRegen`; nothing in the Silent Vault); a violet bar under
  your health that flashes and shakes when a press is refused. **Shields** are a new shared layer (`Shield` /
  `MaxShield` attributes, `WRArcane::Incoming` after guard in `ApplyHit`): the bigger shield wins, never stacked; while
  one holds no status builds (`UWRStatusComponent::AddStatusBuildup`); Absorb gives the caster Mana back; Mana burn eats
  shields twice as fast; a faceted violet film is drawn round anyone shielded on every machine (`UWRArcaneWorld`, from a
  replicated tag) and a thin violet film runs along the top of your health bar. **Reflect** throws a reflectable shot
  back along its line at x0.8 as a real bolt that never homes (`WRArcane::Reflect`, shared with the bosses); hits now
  carry `bReflectable` (spell bolts, spits, bows and wind arrows; never lobs, beams or siege). Abilities
  (`WRAbilitiesArcane.*`, registered under `arcane` in `ClassForNode`): Arcane missile, Runic strike (Wildbrand), Barrier
  (yourself, or with Ward allies the ally or tame nearest your crosshair within 15 m in sight), Arcane blast (chargeable
  to x1.5), Rune trap (a visible hexafoil on the ground, at most three, never inside someone else's claim; Rune link
  joins your runes within 8 m with violet threads that bite whatever crosses them), Inscribe (+8 arcane a weapon blow
  for 30 s), Aegis (a faceted dome with the eight-armed stave that stops every shot crossing it from outside, bounces
  them back with Reflect, and is broken by a catapult stone), Starfall (12 stars, each landing point glinting 1.2 s
  first), Rune circle (allies inside +15% damage, enemies inside mark 10 a second). Passives: Mark chance, Focus, Echo
  (20%: the spell again 0.6 s later, free, at the same aim), Quick cast, Hardened ward, Glyph power, Lasting runes.
  **Combos** (combos.json): Mana flame, Meteor storm, Quick mind, Mana wings, Frost missile, Frozen rune, Blood magic,
  Blood star, Mana sap, Faerie ring, Bound dead (raised minions last twice as long); Ball lightning, Rune volley and
  Phylactery are shown only (not built yet). **The body** (2.18): the `player_art.json paths.arcane` row (rosettes, the
  2 s cast pulse) plus, at full strength, a soft crystal chime and a fingertip trace on every cast; a shield lifts the
  rune lines to their resting glow. The hard light of shields, runes and Aegis is a new material `M_ArcaneWard`
  (additive, a fresnel rim; `Tools/terrain/build_crystal_materials.py`, 24 KB). Node glyphs for all 22 nodes and the
  path's hexafoil mark (`Tools/ui_glyphs.mjs`, 45 PNGs, about 40 KB). **The Prismglass spear**: a charged heavy throws
  two more thrust-lines of light 15 degrees either side as the point goes home (40% of the blow, Mark 25 each).
  **The Prismback's path magic**: an Arcane walker with 10+ points holds E 4 s with 30 Mana on a Prismback knocked out
  or under 30%: a Barrier wraps it (a full narcotic dose; taming goes on as knockout and feed); arcane hits no longer
  calm it the generic way. **Quest pay**: a master's quest XP goes to their path if you walk it, else half of it to each
  path you do walk (`world.json questOtherPathShare`), so Saga Venn's XP is never silently lost. **Fixed**: the caves'
  passages with no middle points (the Prism Hall's West Door, the Lens Grinder's door, the Silent Vault's rooms) were
  generated with no air (a NaN point in `crystal.mjs tube()`); regenerated. Compiled (editor target); not played.

- **Crystal (4): the nine creatures, and the Crystal caves go live** (`crystal` joins `world.liveBiomes`). Rows in
  `creatures.json` / `attacks.json` (24 attack rows from biome-crystal 2.12.2, mark on bites and claws) on borrowed rigs
  with the cook's palette (`M_CreatureTint`): Prismback (Magmaw), Spindleglass (Kilnmite core), Echobat (Mountain
  Dragon), Geodemite (Kilnmite), Lumenhorn (Frostantler, a mount), Druseback (Rimeshell, widened), Gemsniffer
  (Pumicehog), Alicanto (Ashstrider), Chimecrab (Kilnmite). `WRCrystalCreatures.*`: `UWRCrystalBody` (replicated flags,
  broken legs, the latched victim) builds every silhouette part point by point in `M_CrystalGlow` (so they light by
  sound): the Prismback's four rows of mirror-plates, the Spindleglass's body hung 3 m up on eight selenite-banded legs
  whose feet stay planted and step on an arc when the body has moved 1.6 m past them (neighbours never lift together),
  the Echobat's ears and leaf-nose, the Geodemite's honeypot, the Lumenhorn's palmate spread and 15 m rider light, the
  Druseback's split-geode segments, the Gemsniffer's brow gem, the Alicanto's glowing wing fans and light, the
  Chimecrab's geode shell. `FWRCrystalAI` (friend of the creature AI, called beside the Graveyard's hooks): Echobats
  hunt only what they hear (`OnNoise`; x0.7 in the upper halls in rain) and go deaf 30 s as a Resonance peal passes;
  a Spindleglass feels only steps, rolls and landings within 8 m (its body clouds pink-grey), spears only what is
  under its span, and its legs break (120 each, strike x1.3): a broken leg falls ringing (a 12 m noise), 3 broken it
  collapses, 5 it crawls; a Prismback turns its plated flank to a shot or a cast for 3 s and throws projectiles back
  (x0.8 through `ApplyHit`), its Glare needs a light within 15 m and whites out your view and drops your lock 1 s
  (`Status.Crystal.Glare`, not Blind); Geodemites latch (mark 10 a second, at most four, a hit shakes one off) and
  burst in shards when they die; a Druseback struck at impact 4+ curls 4 s (damage x0.3); the Lumenhorn herd bellows
  when hit (a 40 m noise); a Chimecrab's shell rings; the Alicanto dims and runs for the nearest drop edge when it sees
  you following; tamed, a Gemsniffer points and scratches toward gems, crystal and caches within 20 m and an Alicanto
  leads to the richest ore within 40 m while you stand still. **Dens** (`UWRCrystalWorld::StepDens`, tables in tuning
  `crystalLife.dens`, biome-crystal 2.12.3): every hall a den of its sub-zone, the dome rims and sites the plateau's,
  day and night tables (underground nights 22-04), filled near survivors and emptied when none is near. Saga's "quiet
  road" is tracked across the Organ. The Void's creature rows that were in `creatures.json` three times are now once.
  Saga's fifth quest (the Mirrored Twins) waits in `_saga_venn_later` until the Twins are built.

- **Crystal (3): the hazards, the Silent Vault, the Resonance** (`WRCrystalHazards.*`, numbers in tuning
  `hazards.crystal` and `crystalEvents.resonance`). **Ward fields** (34, `AWRWardField`): a sheet across each doorway,
  only its edges shimmering; an unattuned character within 3 m brings up the tell on every machine over 0.9 s (the
  floor's crystal dust lights into Chladni lines along the sheet, the hexafoil over the door glows, a hum rises two
  octaves); crossing it unattuned is 25 arcane through `ApplyHit` (unblockable, no stance) and a throw 6 m back (a void
  creature 12 m), then 1.5 s before it can throw you again (the Wardcarver compass adds 1.5 s). Attuned (the Arcane path,
  the ward charm, Wardcloth's four, Venn's ring, crystal-born creatures) pass with a soft chime; attuning chalk (now
  drawn on from the bag: `Status.Crystal.Attuned`, 5 min) halves it and stops the throw. Each field's **lead keystone
  plate** (`AWRWardKeystone`, a real blocking box) drops it 90 s when an arrow, bolt, spell bolt or thrown stone strikes
  it (Saga's "Drop the door" counts it); a **ward fork** from the bag quiets the nearest within 10 m for 60 s. Pattern
  A normally, B in the Resonance. **Shard chandeliers** (`AWRChandelier`): a 15 m noise reaching the floor under one
  makes it shiver 1 s, then fall on a gravity curve on the server's clock (every machine draws the same fall): 70
  damage, impact 5 in 3 m (the Geode Tyrant takes 400 and a 6 s stagger); its shards lie 2 game days, then the chain
  draws it up over 20 s. **Thin geode floors** (`AWRThinFloor`): a crust disc with violet-lit cracks over each cup's
  drop; your steps boom hollow within 6 m; a roll, a landing, a heavy blow or a heavy creature's tread breaks a 4 m hole
  (collision off on every machine); it reforms after 2 game days when no one is in it. **Scalding pools**: wading is 4
  fire a second and 15 burn buildup, immersed 12 a second; Burning blood passes, fire resistance halves. **The Silent
  Vault's door** (`AWRSilentDoor`): stand on the hexafoil before it and let nothing within 20 m make a sound for 10 s,
  and its six petals go dark one each 1.7 s (any sound relights all six); at the sixth the lead-plated round door rolls
  3 s along its rail into the wall, stays 60 s and rolls back once the doorway is clear; it won't open in the
  Resonance. Inside, every spell fizzles in a violet puff and the audio director holds the planned silence. V3's rack
  gives three ward forks, V6's Last Carver the Carver's Chisel and the Rune of Silence (once each). **The Resonance**
  (`world.json events.resonance`, about every 3 real days for a game day): the warning's 40 Hz swell and self-ringing
  chime stones, then a peal every 4 minutes rolling out of the Prism Hall at 300 m/s (every crystal flares as it passes
  you, a shake, chandeliers fall as it reaches them, `OnPeal` for the creatures), the first peal regrows every resonant
  node (`AWRResourceNode::RegrowNow`) and splits the six singing geodes (a split basalt geode with its violet druse: 12
  resonant crystal, an amethyst, 10% each of a found rune, first to it), resonant crystal x3. The **Lumen lantern**
  flares 20 m for 5 s when lit (`lights.<id>.flare`, a 10 m noise). New tags `Element.Arcane`, `Status.Crystal.Attuned`.

- **Crystal (2): the gathering, sound makes light, the keystone chimes, the rows.** The noise model
  (`WRCrystalThings.cpp`, radii in tuning `crystalWorld.noise`): every blow that lands (12 m), path ability (10 m), roll
  (8 m), landing from a jump (6 m), strike on crystal (20 m), keystone chime (25 m), arrow or thrown stone landing (6 / 15
  m; a Glassleg bow's arrows half) is heard by the server (`UWRCrystalWorld::OnNoise`, for the listeners to come) and sent
  to every machine as one unreliable message (`AWRCrystalState::MulticastNoise`); footsteps (walk 4 / run 8 / sprint 15
  m, crouched silent; a big creature louder) are sampled on the server for the listeners and worked out on each machine
  for the light. Each hall's lining carries four rings of noise (`M_CrystalGlow` RingA..D / RingS, fading over 6 s) and
  up to three point lights at its densest clusters that follow them; the drip song lifts the upper Geode Halls' resting
  glow in rain. **Keystone chimes** in every hall that has one: E (or an arrow landing on the bar) strikes it, the hall
  holds lit 20 game minutes (`HallLitUntil`, replicated). **The gathering**: 50 resonant crystal nodes plus dust,
  selenite, doubling spar, amethyst, saltpetre, ochre, wax, copper, tin, iron, coal seams (charcoal), silver, star iron,
  gem clusters, wild candle rhubarb and glowmelon (their seeds come with them), from `Data/crystal.json resources`;
  resonant crystal is **picked on the ring** (a strike while the last one still rings, 1.2 s, gives one more, a brighter
  shimmer and note), +50% for 20 min after rain; every crystal is modelled point by point in `M_CrystalGlow`
  (`WRCrystal::NodeLook`) so it lights with its hall. The seven lore keepsakes at their sites, the Wardcarver compass at
  the Dropped Hammer, the Runes of the Prism, Warding and Doubling in the Ward Chambers' sealed rooms (once each per
  survivor), the three chime caches. **Rows**: 37 items (materials, creature parts, amethyst, the four found runes,
  attuning chalk, ward fork, silver bait, the Lumen lantern (no fuel: `lights.<id>.noFuel`), the Glassleg bow, the
  Prismglass Spear and its blueprint, the compass, the Carver's Chisel (runes in the sockets at 125%: `GemStat`), Venn's
  ring, the seven lore items); 7 recipes (the ward charm, attuning chalk, silver bait and wax earplugs from wax are Saga's
  to teach); the biome row, five shrines (two on cave floors: shrine and master rows take a `floor` height now), **Saga
  Venn** at the Great Hexafoil (by day carving, at night at the hexafoil's edge with her fork) and her six quests; the
  sea fog (10%) in the weather; fx and sound rows (stand-ins pitched from the wisp's chimes and the swamp's bells).

- **Crystal (1): the land, the caves' rock and what stands on it.** `node Tools/terrain/crystal.mjs` writes the
  plateau (`Data/lands/crystal.json` + `crystal_ground.bin`, 4 m samples: columnar basalt tilting from the Spine's foot
  to 80-100 m black sea cliffs, the three geo coves, four descents, ten collapsed domes, the Organ's eleven vents, the
  Severance's east mouth meeting the Wasteland's gorge floor exactly) and the places contract `Data/crystal.json`
  (27 halls, the lava tubes and hewn passages between them, shafts, the Silent Vault's rooms, sites, kit POIs, chime
  stones, chandeliers, pools, selenite beams, thin floors, ward fields, resource nodes). `FWRCrystalData::Air` is the
  caves' air as one signed distance; `AWRCrystalCaves` meshes its boundary with collision in 31 m cubes on every
  machine (agate bands, quartz, amethyst, lava glaze, guano and hewn courses in the vertex colours) and grows each
  hall's crystal lining as one mesh with its own `M_CrystalGlow` instance (built by
  `Tools/terrain/build_crystal_materials.py`: vertex colour, fresnel rim, rest / lit glow and four rings of noise).
  `WRCrystal::InCave` makes the caves underground (`WRBiome::IsUnderground`) and the sky light fades out under their
  rock (`WRSky`, tuning `crystalWorld.sky`). The scenery (`WRCrystalScenery*.cpp`, kit `WRCrystalLook.h`): the camps'
  geos and wrecks, the Prism Crown, the Hollowed Giantess, the Split Geode, the descents' stairs, vents, domes, chime
  stones, the surface sites, the halls' and tubes' furniture, the plateau's columns and grass by cell. `FWRToolMesh`'s
  `Tri` / `Pack` are public (the crystal kit builds facets with them). `dressing.mjs` keeps the crystal and graveyard
  POIs when the island is regenerated. `WRSealBody.cpp`'s `Rings` constant is `SealRings` (it clashed with a local in
  `WRSkyAir.cpp` once the unity build regrouped).
## 0.8.0: the Sky islands (the Wind land)

Aaron (lane build-biome-sky: requirement ledger R1-R62, build research and plan in showcase-notes
cooks/build-biome-sky.md, building cooks/biome-sky.md). Landing in pieces; compiled (editor target) after each; not
played here (Aaron and the testers test, F8). This first piece is the land, the air and everything standing in it.

- **Where it is** (`Data/lands/sky.json` + `sky_ground.bin`, `Data/sky.json`, both from `node Tools/terrain/sky.mjs`,
  parsed by `FWRSkyIsleData` in `WRSkyIsleTypes.cpp`): the Hollow Cape north of the Storm peaks. The Windward Cliffs on
  the east coast (turf to the lip, a 75-85 degree granite face, a shingle-and-shard apron at the sea; tops 150-320 m),
  the downs west to the Flue's crown (a volcanic dome to its rim at 700 m; the throat is a hole in the ground and a
  48-sided shaft down to the cavern floor at -40 m, fungus shelves low, bird ledges high, a cyan spore glow; the shaft
  flares under the rim's turf so there is no slit beside it), the Chain Cliffs to the south and three camps on the cliff
  tops with PlayerStarts (Wind), safe zones and stations. `WRBiome::At` answers `sky_islands` over the cape and the air
  over the north-east sea at any altitude (`WRSkyIsles::Contains`, asked before the Storm peaks' catch-all);
  `world.liveBiomes` gains `sky_islands`; windmills there turn on the Sky's own wind.
- **The 44 islands** (SKY 2.2: the Lift Steps, the Cloud Gardens, the Ruined Sky-bridges, the Floating Shrines, the
  Undercloud's six) built in code on every machine (`WRSkyIsland.cpp`): a domed turf top (the Kitewrights' terraces with
  walkable 35-degree risers, the rain lagoon's 12 m basin, still pools, the Kitefield's hill, the Drowned Garden's
  30-degree tilt), a sheer rim of strata 8-25 m, a rock root tapering 1.5-3x the radius (never reaching the ground under
  it), the levistone keel's crystal beards (pale glass by day, cyan cores at night, a dim keel light under the big ones),
  spore crust and its glow under the islands nearest the Flue; collision everywhere (walking off the lip is a real
  fall); the Weeping Isle's three caves (a chain-railed stair cut down the rim to two of them, the third behind the
  middle fall on a 2 m ledge; tunnels and chambers with their levistone cores). Lagoon and pools are swimmable.
  Islands decorated by rule: wind-sculpted cloud cedars and junipers (new tree-kit species, leaning downwind),
  wind-combed grass and flax, boulders at the rim, levistone glints in it, lung ta wind-poles every 150 m round each lip
  whose streamers turn downwind and flap (three times as fast in a gust's tell).
- **The places** (`WRSkyScenery*.cpp`, `WRSkySites.cpp`, kit `WRSkyLook.h`): the Paper Titan kneeling on Titan's Crown
  with Kitewright spears through it; the Great Kite (60 m) on its 300 m line with 12 lanterns, always streaming downwind
  (the world's weathervane, turning with the wind); the Ring's lenticular cap and spore column; the Chain Cliffs' anchor
  stones and snapped chains; bridges: stone decks on chains between toll towers, plank spans, broken stubs with chains
  hanging into the drop, the Fallen Span's half hanging 120 m straight down from Span North and swinging on a 22 s
  pendulum (lanterns on it once the Toll Shrine is lit), the Sentinel's deck slab by slab (its five weak sections
  cracked), chain walks (the Wheel's chain, the Lid Gate's walk to the Ring); waterfalls thrown off the lips that break
  into strands and mist all the way down; the Undercloud's cloud bank with the Mistlarks' gap. Hand sites H1-H16 and
  U1-U8 each built round their idea (the Shard Fall's upside-down house, the Lift Wreck's two skeletons, the Larder Tree,
  the Feather Rookery, the Lift Station, the Cloud Garden, the Silk-House and its loom, the Kite Field's death-kites and
  the newcomer's shirt-kite still flying, Gulper's Bight's bone ring and skiff, the Toll House's bowls, the Harrier's
  Eyrie, the Glider Graves, the Wind Wheel's hub turning on its tower and its fallen vanes, the Spore Scar's masked
  gardeners, the Serpent Door's temple, the Kite Graveyard, the Bone Tubes, the Bonebell, the Hushwing Roost, the
  Gardener's Grave, the First Kite, the Newcomer's Kite, the Keel Vault), the shrine settings (Yara's open workshop and
  the Wind Rose at the Great Shrine), the camps, and the 48 kit places.
- **What you use there** (`UWRSkyWorld`, server-authoritative, replicated): three Kitewright lifts (headframe on the
  island's lip, 3.2 m sheave, cage on twin chains, a counterweight on the far fall, winches at both stages; E cranks the
  whole rise in 40 s eased at each end while you stay at the winch or in the cage, the pawl holds it if you leave, E
  mid-way reverses; the cage's floor and rails carry riders; positions from the server time, nothing snaps); levistone
  that floats up 1 m when struck and hangs 3 s for you to grab (walk into it or E) before it drifts off on the wind;
  the Last Kite's line, the Winch Isle chain ladder and the Keel Vault's chain (E to take hold, climb 3 m/s, Jump to let
  go); the sinking stones (W2: land on one and its keel flickers, dust and a groan for 1 s, then it dips, sinks 4 m/s for
  6 s, holds and rises back over 20 s, carrying whoever's on it); gossamer drifts (E 4 s for 2-4 Skysilk, x2 in Rain,
  back a game day each); nodes for levistone shards and keels, the caves' cores, iron and tin, the cliff-top copper,
  cloudpine, wild Windflax and Cloudberry (seeds), Puffwing feathers; caches (the round houses, the Lift Wreck, the
  newcomer's pack, the loom, the eyrie, the Wheelwright's chest, the Spore Scar's satchel, the bone tubes, the sixth
  frame, the Newcomer's Kite, the Keel Vault, the pearl lagoon's sunken skiff); vistas (the Kite Field, the anchor drum,
  the First Kite, the lung ta stones) that pay XP and name what you can see; the Bonebell (struck in the Turning Wind:
  the Kitewright's last kite, once each); the Wind Rose (at noon, on the wind the Great Kite points away from); the
  Toll House's copper (wakes the Sentinel); the Lift Station's blueprint; keepsakes; the Glider Graves' message stone.
- **The air, game-wide** (`WRSkyAir`): **fall damage** for every survivor everywhere (combat SPEC: none under 6 m, max
  health x (h - 6) / 12 to 18 m, lethal beyond; x the gear stat fallDamage, x0.5 under the Featherdown draught; none with
  Featherfall; the Kite String artifact keeps its own rule), through `ApplyHit`; creatures that fall 18 m die, credited
  to whoever hit or pushed them in the last 6 s (`NoteHit` from `ApplyHit`); bosses and the Sky-born (resist "fall")
  don't. **Gliding**: a predicted movement mode (`CMOVE_Glide`): Jump while falling with 2 m of air under you opens the
  best glider in the bag (or the Wind path's Path Glide, or Skysilk's four pieces for 6 s); steer with move input, the
  glider's forward / sink / stamina (none in an updraft) / drift on the wind; Jump, landing, a hit, a stagger, or running
  out of stamina or durability closes it; a glider wears a second a second. The glider shows on every survivor's back
  (`UWRGliderLook`: a crude wing of spars and stitched hide, a levistone wing of cloudpine, skysilk panels and floating
  stones; folded as a strapped roll, eased open over 0.25 s, banking into turns; its cloth's flap by speed). **Updrafts**
  (`WRSkyIsles::LiftAt`): the Flue (+12 m/s to 1,300 m), ridge lift over the Windward Cliffs only while the wind blows
  onto them, island columns, the Undercloud's gap and columns. **Gusts** as pure functions of the server time (no
  corrections): 43 gust lanes on bridges, lips and the cliff ridge on their own steady 8-15 s beats, a Gale's gusts
  every 4-8 s above 300 m by 40 m cell, lee rotors' down-gusts at W1 lips; 1,200 cm/s for 0.8 s; brace (crouch or guard)
  x0.5, anchor boots / Skysilk 4 / a roll / riding none; gliders shoved by rotors and sunk by downbursts. Every other push
  goes through `WRSkyAir::Push`. Anchor boots and any armour piece's own `worn` stat now count (`GearStat`).
- **The Turning Wind's machinery** (the event's rows come with the world piece): the wind swings 180 degrees over two
  minutes on every machine; the two free small islands drift 40-120 m at 1 m/s and hold, carrying what stands on them;
  six cloud bridges form from their ends in, fray grey 1 s before each section fades at the end; 20 shard falls.
- New hooks: `AWRResourceNode::Divert` (a land's own yield in place of the bag), `WRSkyAir::NoteHit` in `ApplyHit`, the
  glide drain in `UWRStatusComponent`, `AWRCharacter::GliderKind` (replicated), the Toll Shrine's kindle, the Sky's
  E prompts and `world sky ...`.
- **The Wind path** (piece 2; `Data/paths/wind.json`, `WRWindPath.*`, `WRAbilitiesWind.*`; cooks/biome-sky.md 2.18): the
  Featherfall root (a tag on the main path, like Grounded: no fall damage from any height, gliders at half the stamina,
  a glider closing low never hurts) and 22 nodes. **Momentum** (attribute pair, the HUD's pale-teal ring and the -oldui
  bar): +14 a second airborne, +8 at a sprint, +4 a blow struck from the air, draining 10 a second after 2.5 s without a
  gain; at 60 and over knockback x1.25, stamina regen +15% and streaks of air run round the ring. A Wind ability short
  of its Momentum still goes off at half strength for its stamina (no dead button). Abilities (all `UWRGameplayAbility`,
  in `ClassForNode`): Gust, Wind cut, Air dash, Plunge, Sky lord (hover: light and heavy become air strikes, dodge a free
  air dash, hold Jump to climb), Whirlwind, Vortex, Tornado (steered by holding its slot), Wind arrow (a ranged
  Wildbrand through the bow), Storm volley; the wave, tornado and ground-patch actors; every passive live (Off balance,
  Eye of the storm, Lingering gale, Piercing gale, Crosswind, Swift draw, Tailwind shot, Aerial mastery, Lift's air hop,
  Wind debris, Path Glide through `WRSkyAir`); knockback and wall-slams through `WRSkyAir::Push`; the 8 combos in
  `combos.json` (the Necromancy pair data-ready); the body change (spirals drifting on the skin, hair stirring, racing at
  high Momentum in a fight). Projectiles gain `PierceLeft` / `OnStruck` / `ContinuePast` (the ammo `pierce` field now
  works), modelled shots keep their trail (the fire pot's fuse sparks show now). Tuning `resources.momentum`, `spells.*`,
  `wildbrands.*`, `nodeEffects`, `passives.wind`, `knockback`; 19 fx and 23 sound rows (existing audio files).
- **What the Sky gives and asks** (piece 3; `Data/items.json`, `recipes.json`, `world.json`, `weather.json`, `gear.json`;
  cooks/biome-sky.md 2.6, 2.13-2.17): 50 items (cloudpine, Skysilk, levistone cores, every creature's and boss's drops,
  the boss core and Gale plume, crude and levistone gliders, the glider mending kit, anchor boots, the Featherdown
  draught, Gale and Hush arrows, the Kitewright glaive, the Sailbell lantern, the spore pot, Galespine, the Wind Mask of
  Aeolith and its talisman, the Kitewright's last kite, eggs, seven lore pieces) and 16 recipes; the Skysilk set to the
  cook's totals (steel 6, levistone 8, feathers 12, linen 8) with Skysilk woven in. **Gale arrows** fly 10% faster and
  throw what they hit back 4 m (Galespine 2.5 m) through the Wind path's knock (brace, anchor boots, the edge credit);
  **Hush arrows** are silent (an unaware mark doesn't learn who shot it) and hit an unaware one x1.15; the **glider
  mending kit** mends the most worn glider in the bag; the **Kitewright glaive** is 10% lighter a swing and reaches 2 m
  further from the air. The trophy talismans do what the cook says: the Harrier plume +15% on flying and airborne
  targets, the Sentinel eye +15 poise standing still or braced, Gulper's pearl -20% glide stamina; the Wind Mask
  +20% Momentum and no glide stamina in a wind over 10 m/s. A Gale's gust blows a torch out in the Sky (the Sailbell
  lantern, violet 12 m on sting oil, never goes out). A piece can need a found blueprint (`gear.json` kind "piece" /
  "found", with "from"): the Updraft lift needs the Lift Station's plan; the Wind Rose's Gale arrow plan teaches the
  same recipe Yara's fifth does.
- **The Sky's world rows**: the biome (`world.json biomes.sky_islands`: path Wind, levistone, gale essence), five shrines
  on their islands (the Great Shrine of the Still Pool with no guard; Gardens: a Gallowshrike pack and a Sailbell bloom;
  Toll: two Galeharriers and a Windmane herd gone aggressive while it's dark (`aggressive` guards); Rose: a Skyray and a
  Gallowshrike pair; Barrow: two Hushwings), placed on the island's top (`WSkyIslandSpot`). **Yara Kesh** at her open
  workshop and her seven quests: Feathers and stone (bring several things at once: quests' `need`), First flight (glide
  First Isle -> Terrace Isle without touching ground or riding), Read the wind (three columns ridden to their tops),
  Silk, The bridges (Toll Shrine lit, then Tollgate -> Brink without a lift or mount), The first kite (she marks the Lid
  Gate on your map: quests' `mark`), Grounded (show the three mini trophies, or their talismans). The deeds are counted
  in `WRSkyAir` (`StepDeeds`). The Turning Wind's event row (every 72 h, one game day, levistone x3); the Wind -> Spore
  invasion through the Flue (dormant until the Fungal caverns are live; Kyrra leads). Weather to the cook's table: Clear
  45, Overcast 10, Rain 10, Cloud fog 15 (40 m), Gale 20.
- **The nine creatures** (piece 4; `WRSkyCreatures.*`, `WRSkyCreatureAI.cpp`, `WRSkyBeast.*`; rows in `creatures.json`,
  `attacks.json`, tuning `skyLife`; cooks/biome-sky.md 2.9): the **Galeharrier** (the Griffon rig at 2.8 m: double crest
  tipped teal that flares before the stoop, black hood with a white face-ring, yellow feet with black talons), the
  **Skyray** (a 9 m manta built in code: charcoal flecked back, a belly blotched black in its own pattern, mouth slot and
  gill slits, horn-lobes rolled into spirals that unroll for the Undertow, a barbed whip tail, a violet rim that glows
  at night; its wings move in a travelling wave root to tip, it banks and pitches, dies belly-up), the **Windmane** (now
  its own: the Frostantler rig with four feathered wings, fore and hind beating out of phase in flight and folded on
  the ground, a streaming silver mane, dark antler tips; 200/32/55, flies 1,600), the **Cloudback** (a 7 m whale in code
  floating 2 m up on its glowing barnacle hump, throat grooves, a fluke beating up and down, a jaw that drops), the
  **Mistlark** (flocks circling the updraft columns, roosting at night), the **Puffwing** (soft wings, red shield, blue
  breast; it parachutes off edges and walks home later), the **Gallowshrike** (bandit mask, hooked beak, short black
  wings, dagger claws), the **Hushwing** (frogmouth gape that splits, a pale facial disc, amber eyes; sleeps in the
  Undercloud roost and the third cave by day, hunts above 700 m at night and by day in Cloud fog) and the **Sailbell**
  (a code-built gas float, violet crest-sail and a 12 m curtain of fourteen beaded strands hanging like chains, swaying
  down their length, sweeping out in the Lash). Every attack row from the cook (34) with its tells; the stoop climbs to
  its fold point and comes down a locked line at 36 m/s (grounded after, or hanging on its wings over open air); the
  Undertow pulls 500 cm/s in its 15 m cone through `WRSkyAir::Push` (a 30-stance blow to the mouth breaks it); the
  belly-flop rises 15 m, its shadow grows, an impact ring; the impale pins you to the nearest thorn or kite stake (bleed
  60, mash) or throws you 4 m; the smother wraps you 3 s (allies' 60 stance frees you); the takeoff gust rings out and
  it comes back down with a charge; the spout throws whoever's on the Cloudback 6 m up; the Hushwing's swoop starts only
  on your screen or within 8 m; the Galeharrier picks a gliding survivor first and steals raw meat; the meat theft, the
  rattle (once a fight, 50 m), the hop-glide across gaps (Gallowshrikes never walk off an island; other ground creatures
  watch from the lip). The curtain stings anything passing under it; a Sailbell killed by fire pops, any other death
  leaves its curtain stinging 60 s. Creature knockback in the Sky goes through `WRSkyAir::Push` (brace, anchor boots,
  the edge credit). **Populations** on the islands (`UWRSkyLife`, tuning `skyLife.populations`: soaring pairs over the
  Lift Steps and the bridges, rays off the lips, the Mane Ledges' herd, pods over the lagoon, flocks per column, roosts,
  blooms across the gaps) kept while someone's near and refilled out of sight; the beats: Mistlarks scatter on a gust's
  tell, Skyrays breach at dusk in a Gale, the Windmanes fly to graze Flax Isle at dawn and back. Windmane nests on the
  two ledges with their clutch (E 2 s takes an egg; the herd within 60 m comes for you). Shrine guards now spawn. 11 fx
  rows, 38 sound rows and 8 creature voices (stand-ins from the nearest families: the Sky's own recordings are the audio
  cook's), covering every sound the Sky's earlier pieces call too.
- **The bosses** (piece 5; `WRSkyBosses.*`, Aeolith's body in `WRSkyBeast`; rows in `creatures.json`, `attacks.json`,
  tuning `bosses.kyrra / bridge_sentinel / old_gulper / aeolith`; cooks/biome-sky.md 2.10-2.11). **Kyrra, the Tempest
  Harrier** (the Galeharrier grown to 9 m: white with age, a chain bound round her talon stump) flies her loop over the
  bridges at 16 m/s and lands every 6 min on the widest island on her way for 60 s; the Tempest stoop (the built dive:
  down on where you stood, a 4 m dust ring, grounded 1.6 s), the snatch (20 m up in 3 s and dropped: 120 stance on her
  frees you), the three-talon combo, the gale wing (12 m, the edge kills), the screech (two Galeharriers, once); arrows
  to her wings count twice: a broken wing grounds her 10 s (x1.25), both and she fights on foot. **The Bridge Sentinel**
  (6 m of white granite, its halo of eight stone vanes turning as it walks, stopping before the slam, whining up for the
  spin) kneels on the standing bridge till the Toll House's copper is taken or it's struck; its Vane slam on one of the
  five weak sections breaks the deck under it (every machine: the slabs are their own parts now, the open ones hidden and
  without collision, `AWRSkyState::DeckOpen`) and it falls 35 m to Winch Isle (a quarter of its health, kneeling 10 s);
  the deck throw leaves a hole for 2 game hours; the grab hurls you 12 m sideways; the vane spin rings out every 0.25 s.
  **Old Gulper** (the Cloudback x3.14, scarred, a reef of glowing barnacles) floats 4 m over the Bight; the Inhale pulls
  500 cm/s in its 20 m cone and swallows whoever reaches the mouth (4 s inside, then spat 15 m any way); fire in its
  mouth while it inhales chokes it onto the lagoon 10 s with its mouth open (x1.5), twice in a minute cracks the hump (no
  barnacle levistone); the barnacle shed's five shadows, the belch only after a swallow. **Aeolith, the Sky Serpent**: a
  60 m serpent built in code whose body lies along the path its head has flown (its coils are real), one pair of 34 m
  feathered wings that beat and spread like a hood on the tells, the bone wind-mask with its vents, a jaw that drops,
  the red throat sac that swells before every breath (glowing at night), quetzal plumes down its back and a 6 m tail fan;
  spore-sick grey spreads over it when weighted. **The Serpent's Ring** (`AWRSkyRing`): eight white platforms with jade
  inlay, their wind-stones (they stop the breath and the quills) and braziers lit at night, chains between them; the
  Flue's three vents breathe a cyan plume every 40 s (a 1 s tell). Phase 1: tail sweep, the gale breath (25 m cone, push
  15 m/s through `WRSkyAir::Push`, blocked behind a wind-stone; the empty sac after opens the chest x1.3), the coil
  combo, the Crosswind dive through the centre (through a live plume it takes +150 spore), the feather volley (12 quills
  at 14 m/s, never homing), the tame-punishing snatch. The Gale Crown throws shots aside until a stance break, a broken
  wing or spore-weighting knocks it off 20 s. 400 spore (plumes, spore pots, the Spore path) weighs it down onto the
  nearest platform 8 s (x1.25). The Unbinding at 50% snaps the chains: the platforms drift (gaps 4-14 m on a 20 s cycle,
  the ring turning, every position a pure function of the server time) and updraft columns stand in the gaps (anyone
  stepping in is thrown up and across). Phase 2 adds the Updraft Inhale (lifted 8 m and held, then the tail lash), the
  Downburst, the spiral combo and the held gale (it swings to where most of you are). The hidden Last Circle (25%, with
  artifacts): it never lands, makes a low pass every 20 s (a wing-roar 1.2 s before; E within 4 m grabs its back, E
  again runs to the next crest vent, Jump lets go), three crest vents of 900 each are its only body damage (8% and a
  stagger each), a barrel roll every 12 s (Guard at 30 stamina a second holds you on, else you're thrown), all three
  broken it crashes 10 s onto the largest platform, the vents regrow at half once. The Wind altar in the Lid Gate's
  temple, run-back stones by the arenas (Kyrra roams: none), the spore pot (thrown: a cyan cloud, +150 on Aeolith), boss
  knockback in the Sky through `WRSkyAir::Push`; a boss over an edge flies back onto the nearest island in 3 s. Drops:
  Aeolith's core, gale essence, plumes, the Gale plume part, the Wind Mask (first kill), Galespine and the Cloud spire
  furnishings as its blueprints; the minis' trophies. 5 fx, 14 sound rows and 4 voices (stand-ins).
- **The Sky's sound** (piece 6): the ambient director treats the islands as the Sky's land (beds by sub-zone: the
  cliffs' surf far below, the gardens' falls, the bridges' chains, the shrines' hollow air over the Flue's roar, the
  Undercloud's close fog and kite cloth, the Flue's breath; day and night layers); music pools for the Sky (explore,
  night, combat, mini, camps, Aeolith's three phases), the Undercloud's own piece inside the bank, and the Turning
  Wind's layer over whatever plays while its sign and the event run. All stand-ins from the built library (no Sky
  recordings or F-Lydian score exist yet: that's the audio cook's).
- **Not finished yet (later cooks):** the Sky's own recordings and its F-Lydian score (every Sky sound and pool is a
  marked stand-in); the Sky's portal fold kit (portals.json `sky` stays `land: false`, so no Sky portals open); the
  Spore -> Wind invasion's Sky side waits for the Fungal caverns (Wind -> Spore is in, dormant till Fungal is live);
  tame uses beyond the shared systems (the Skyray carries one rider, not two; the Hushwing's night guard and the
  Gallowshrike's thorn guard use the shared guard behaviour; the Sailbell fence works through its curtain);
  a Hushwing taking a Windmane foal (no wild foals yet); the Last Circle's riders move vent to vent with E rather than
  running free along the spine; boss soul forging (Aeolith's soul) is the souls cook's.

## 0.8.0: the Graveyard (the Necromancy land)

Aaron (lane build-biome-graveyard: requirement ledger R1-R61, build research and plan in showcase-notes
cooks/build-biome-graveyard.md, building cooks/biome-graveyard.md). Landing in pieces; compiled (editor target) after
each; not played here (Aaron and the testers test, F8). This first piece is the land and everything standing on it.

- **The land** (`Data/lands/graveyard.json` + `graveyard_ground.bin`, from `node Tools/terrain/graveyard.mjs`, which also
  writes `Data/graveyard.json`, the places contract read by `FWRGraveData` in `WRGraveTypes.cpp`): a heightfield land
  at its real map metres west of the Spine (B5 Rootlands), on the forest's 4 m grid. Rolling chalk downs from the
  Spine's foot (Chapel Heights, 150-215 m) down to white chalk sea cliffs (35-60 m) on the west coast; three coombes
  (dry valleys) run down to shingle coves, each with a camp and its castaway wreck; the Great Yew's hill; a chalk
  stream through the ford vale to the sea; the Lantern Pond; the Bone Pits; lime pits; 44 subsidence pits in the grave
  fields (lids come with the hazards piece). The south-west neck runs north to the island's own shore (the island's
  ground wins there). Sub-zones G1-G4 by a domain-warped grid, the Volcanic border's ash and the Void border's grey as
  bands, chalk paths worn white. `world.liveBiomes` gains `graveyard`.
- **Rootgrave opens**: the forest's rockfall plug stays in the forest's file but a land's new `cuts` row drops the
  forest's triangles in the pass's box while the Graveyard is live (`WRLand` chunk build), and the Graveyard's samples
  make the pass floor, meeting the forest's on the box's edge ring exactly. Lands may now overlap: `WRLand::At` picks the
  land whose ground is there (a new `priority` breaks ties), and `WRForest::Contains` / the forest's ground trace
  answer the land that's actually under a point.
- **What stands on it** (`WRGraveWorld.*`, `WRGraveScenery*.cpp`, kit `WRGraveLook.h` on the forest's FBuild): the five
  landmarks (the roofless Chapel of Nhal with its 12 bays, transept, apse lantern rack, altar, broken leaning tower and
  rib arches; the Great Yew with its walk-in hollow and the ring of lifted headstones; the 35 m Belfry in its walled
  yard; the 40 m Bone Giant slumped against the Spine with roots through its ribs and lantern-poles through its bones;
  the Lantern Stair climbing the Spine to its break), the 13 hand sites (the Lychgate Chapel with its lychgate and
  lantern rack, the Row of the Named, the Dog Graves, the Ford of Washing, Smith's Row, the Seven Names, the Broken
  Procession, the Watch House and its tally, the Lime Kilns, Where the Rows End, the Lantern Pond, the Root-Split Tombs,
  the Foot of the Stair), 57 kit POIs by the 150 m / 125 m rule, 16 grave fields of ~7,000 headstones in four styles
  (8% leaning, 5% fallen, kerbs, a tōrō every 6th, slag stones on the smiths', heartwood-staked graves on the chapel
  road), dry-stone walls, 300 tōrō along every road whose grave-light reads as dotted green lines at night (the nearest
  28 cast real light), hawthorns and dead elms (new tree-kit species with the yew and the Great Yew), the chalk stream.
- **The catacombs**: 96 rooms and 98 galleries on three levels (L1 the Crypt Gates, L2 the Ossuary at 46 m, L3 the Old
  Quarry at 12 m), every floor above the sea and every ceiling under chalk (the generator checks); six crypt mouths
  with stairs down, two subsidence holes with ropes, the Draught Stair and the Quarry Stair (spirals), the chapel crypt
  house (opens after Nhal's first kill). The twelve hand rooms each built round their idea (the lit Niches of the
  Unnamed, the Watchers' Vault, the Skull Wall of the Wheel, the Chandelier Hall, the Bone River, the Sorting Room, the
  Starfall Pit, the Brood Gallery, the Three Cisterns with the drowned bell, the Quarry Face, the Chapel Crypt) and
  kit rooms off the galleries. `WRBiome::IsUnderground` knows them (dark, no building); the land's `underground.ways`
  keep the game mode's rescue off them.
- **Gathering and finds** (server): soulstone outcrops and grave seams, bone piles, limestone, mortsafes (grave iron),
  wild black rye and asphodel, silver veins, wax nests, star iron in the Starfall Pit, young yews (yew logs);
  caches (the smith's anvil, the lime barrows, the family vaults, the niches, the Watchers' crate); spots you use with E
  (`AWRGraveSpot`): keepsakes, digs (S1 under the Yew, S2 the one full grave, three cenotaphs), the Stair's last lantern
  (S3: the Stair burns gold for a game day), the seventh name (S4), the drowned bell's chamber (S5), the Row's five dark
  tōrō. Survival gains `SnuffTorch` / `HoldsLantern` and the light registry `BrightestNear` (for the draughts and the
  Wraithmoth).
- **Items, recipes, the world's rows** (piece 2): 46 Graveyard items (soulstone and its dust, yew logs, limestone,
  quicklime, grave iron, silver, wax, the creatures' parts, grave essence, Nhal's core, trophy head and part, the
  heartwood stake, lime pot, grave lantern, Mourning ring, Yew longbow and its blueprint, palp-spine arrows, the Sexton's
  pick, moth-dust tonic, Asphodel draught, Cleansing draught (items can now take corruption away: `use.corruption`),
  the Mourner's Scythe and its blueprint (Nhal's boss weapon in gear.json), the chisel, seven lore items) and their
  recipes; quicklime burns in the charcoal kiln (a lime kiln and a charcoal kiln are the same draw kiln); the tōrō
  lantern building piece (a light that needs no fuel, modelled in `WRBuildLook`). Node looks for soulstone on its bone
  bed, bone heaps, limestone, mortsafe cages, black rye, asphodel, wax nests, silver ore, young yews. world.json: the
  Graveyard biome row, its five shrines (the Great Shrine of the Lantern at the Lychgate Chapel; the Seven Names, the
  Lime Kilns, the Foot of the Stair; the Watchers' Vault on its catacomb room's floor, guards kept in the room: a shrine
  row's new `room`), Morwen the Lantern-keeper and her six quests (light the Row's tōrō, the first raise, break six
  mortsafes, the grave under the yew, the Ossuary ledger, the Gravedigger). Morwen keeps hours: the lantern rack by
  day, the Row of the Named at dusk, her chapel at night, the lychgate step at dawn (moves when nobody's watching).
- **The creatures** (piece 3; `WRGraveCreatures.*`, rows in creatures / attacks / spawn_regions, tuning
  `graveyardLife`): the nine on stand-in rigs from our packs with the cook's palette over their textures and their
  silhouettes modelled on their bones: the Gravehound (Barghest: bone-pale skull face, knuckled spine ridge, ribs,
  soul-green eyes; it sleeps buried in grave soil by day under a mound with two eyes in the dirt, wakes when you come
  near at night, comes up with the Rising, its Grim howl raises every buried hound within 40 m, and in Corpse fog packs
  rise out of the mist round you in the fields and the Bone Pits), the Cryptstalker (the six-legged Kilnmite rig made
  flat and wide, 5 m whips that sway and fan out on the whip sweep, spined palps; in the dark it goes only for what its
  whips touched; in the catacombs it hangs from the ceiling and drops; the palp snatch pins you 2 s, an ally's 150
  damage or mashing frees you), the Wraithmoth (death's-head mark, violet underwing, proboscis; it flies at the
  brightest light within 30 m, its dive puts out a held torch and leaves it grounded 1.4 s, an arrow brings it down, its
  dust chills your stamina regen, on a downed survivor it lands and drinks with your view darkened), the Palestrider
  (the slender Ashstrider rig: bone face, torn black mane; it screams and the herd turns; ridden it never tires), the
  Tombback (grave slab on its back: frontal blows on the stone x0.3, its belly x1.3 while it rears; it goes to fresh
  kills and sits on them), the Gloamcrow (grey hood, silver eyes; crows gather silent over a death, then mob the
  killer), the Mournhare, the Wickbeetle (wax dome, a real candle-yellow light), the Marrowgoat (horns, a bone in its
  mouth, a long white coat). The Risen (mourner, hound, bearer) are real animated skeletons: the Mixamo / Barghest rigs'
  own clips drive modelled bones, grave wrappings, iron bands, a lit lantern-pole or a coffin; they fall to bones (no
  corpse; their bone and a chance of soulstone dust go to the killer). Spawn regions G1-G4 day and night
  (`graveyard_g1..g4`); the walk map grows over the Graveyard (`Tools/terrain/graveyard_walk.mjs`); a den in most
  catacomb rooms by level. New hooks: `OnDamageTaken`, the mash press, stamina regen (the dust, the moth-dust tonic's
  brew), decay buildup (the Asphodel draught).
- **Hazards, weather, the air** (piece 4; `WRGraveHazards.*`, tuning `hazards.graveyard`, `graveyardWorld.sky`,
  `graveyardWorld.corruption`, `graveyardLife.riftborn`): each with a tell of at least 0.9 s. Grave subsidence: a turf
  lid over each of the 44 pits; stand on one and the turf cracks for 1 s (dust, a crunch from below), then it drops you
  3 m; half the pits wake 2-3 Gravehounds in the dark under you; the turf grows back once the pit is empty; dark
  fresh-turned soil marks the risky ground and a tamed Gloamcrow screams as its owner nears one. Lime pits: 0.9 s of
  hiss and steam, then 8 a second (twice in Drizzle) and armour wear (the Graveyard's creatures stay out). Crypt
  draughts: every 8-15 s in a draught room a 1.2 s rising whistle, then the gust puts held torches out (lanterns burn
  on). weather.json: Ground mist (by day, knee-deep), Drizzle (new: lime boils, torches burn faster, crops watered),
  Overcast, Corpse fog (night, chest-high, lights 0.7 as far). The sky (`WRSky`): a bruise-violet haze, a yellow-green
  dusk rim, a cool washed grade, the mist as a second fog layer at your feet, and no moon over the Graveyard (the
  Blood Moon brings it back red: `WRGraveSky::BloodMoon`). Corruption reads on the land: from 50 the colour drains and the
  edges close, from 75 whispers behind you, at 100 the tōrō gutter. Graveyard Riftborn: 15% of Gravehounds,
  Wraithmoths and Tombbacks south of the neck's line come back changed (voidglass on the spine, black-violet eyes,
  +25% health, curse on every blow). (`WRVoidUnmade.cpp`: a local renamed for a unity-build name clash.)
- **The bosses** (piece 5; `WRGraveBosses.*` the fights, `WRGraveBossLook.cpp` the arena pieces and code-built bodies,
  `WRGraveArenas.cpp` placement and held actions; rows in creatures / attacks, tuning `bosses.<id>` and
  `bosses.graveyard`): the four minis and the major, each placed with its pieces once a survivor comes within 300 m.
  **The Bell-Ringer** (Grimjaw, 4.2 m, half a cracked bell for a helm) in the Belfry yard: every 20 s (15 on a Blood
  Moon) he goes back to the rope and the Toll comes: the great bell turns a full revolution on its headstock with its
  wheel, the rope's sally rising and falling with it, a ring of force round the tower's foot and three Risen mourners
  climbing out of the yard's mounds (9 at most); the rope's frayed section 4 m up takes 400 (blades and fire x2) and
  cut, the bell falls silent, he takes the hand-bell from his belt and his stance drops to 60; thrown headstones stay
  standing where they land as cover. **The Crypt Mother** (9 m span, about twenty young riding her back) in the Brood
  Gallery: eight egg sacs moored on the pillars and end walls (150, fire x3, a torch held to one 2 s burns it) hatch two
  young every 30 s; fire on her back burns the riders off (the Brood shed throws what's left at the furthest survivor);
  she climbs into the dark and drops on the dust; the whip sweep's touch takes the delay out of her next move. **The
  Ossuary Lord** (a 6 m bone giant: bound femurs, stacked ribcages, a crown of skulls, three soulstone keystone skulls)
  in the Chandelier Hall: at 0 it falls into its pile and re-forms in 8 s at half health unless roots bind the pile
  (any Nature snare or vines over it), two lime pots land on it, or its three keystones are smashed (120 each, strikes
  x1.5); the bone chandelier's chain (300) lets it fall once on gravity onto whatever is under it (400 and a 4 s stance
  break on the Lord); the ribcage holds a survivor (allies break it open; from inside you hit its chest keystone x2).
  **The Gravedigger** (Obsidian warden rig, horse skull under a sheet, a mortsafe cage on his back, a lantern over his
  shoulder): asleep at the Watch House by day; from 19:00 he walks his round with three Gravehounds 30 m behind,
  stopping at six graves to dig (the spade carries 40 m; the graves stay open till morning; two more on a Blood Moon);
  Bury heaps earth over a 3 m circle (mash, or a friend holds E 1 s), the Mortsafe shuts you in the cage (break the
  door, or hit his back), smash the lantern (150) and he's blind 10 s and lights a spare once. **Nhal, the Last
  Mourner** (Ignessa rig at 9 m, wings hidden under a veil of moth cards that flutter, a crown of tōrō lantern-horns, an
  8 m yew-and-bronze scythe) in the roofless chapel: twelve chest tombs in the aisles; at half health The Opening
  (forced: every lantern in the chapel gutters out and stays out, a 14 m ring, every tomb cracks open, the veil lifts
  into a wheeling cloud on the roof ribs); in phase 2 each open tomb raises a Risen every 25 s (one in four a bearer, 8
  at most) until it is sealed by a Nature blow or roots within 2 m or a heartwood stake (hold E 1.5 s); Grave hands
  crack the floor green under everyone for 0.9 s, the Keen is a cone that pillars and tombs block, Lay to rest drags the
  furthest tame half into the floor (hold E 2 s on it to pull it up); hidden phase 3 (artifacts): she kneels and forty
  shades pour out and walk a breathing ring down the nave, turned back by the tower's bell every 10 s. Her first fall
  opens the chapel crypt's stair; the Necromancy altar stands in the apse. Run-back stones by the Belfry's gate and the
  chapel; the catacomb halls' stones by their doors. Every blow is `ApplyHit`; lobs fly real arcs and never home.
- **Lime pots** now work as thrown weapons (`code:limepot` modelled in `WRGraveHazards`): a 4 m splash, 20 and then 8
  a second for 3 s (tuning `hazards.graveyard.limePot*`); the Graveyard's own don't burn.
- **Graveyard sounds and effects**: 43 effect rows (`fx.json grave.*`, every tell, crack, toll, burst and cloud the
  pieces above and pieces 1-4 call) and 50 sound rows (`sounds.json grave.*` and the creature moments), plus voice
  families for all eighteen Graveyard creatures and bosses. The sounds are stand-ins: each row plays the nearest
  existing recording pitched (`_standin`, its `_comment` names it); Graveyard recordings are a later cook.
- **The Necromancy path** (piece 6; `Data/paths/necromancy.json`, `WRNecroPath.*` the rules, `WRAbilitiesNecro.*` the
  abilities, tuning `necromancy`, `spells.<key>`, `wildbrands.grave_strike / scythe_sweep`, combos.json): the 22 nodes
  (trunk, Horde, Reaper, Lich) as the cook lists them. **Souls** (new attributes `Souls` / `MaxSouls`): a death within
  30 m that you or your minions hit in its last 10 s gives lowland 1, midland 2, highland 3, a Risen 1, a mini 10, a
  major 25, a player 3 (x Harvest, + Death mark), each a pale-green wisp to your chest; 20 to hold, +5 a Soul capacity
  rank; all lost when you die; the HUD shows a row of bone-green flames under the stamina bar (flashing when a press is
  refused). **Deathless** (main path): once per Rest a killing blow leaves you at exactly 1 HP (ash flash, one toll); the
  HUD says ready or spent; a Rest re-arms it. **Raising**: a creature's body under 3 minutes old and not yet butchered
  stands up for you at 60% for 30 s with its own attacks, following you and fighting your lock, your fight or the
  nearest foe; at most 3 (5 with Second wave), the oldest crumbling first; never a tame (no limit, never saved, no body
  or loot when it falls); it crumbles to bones. Raised bodies of any creature get the raised look (grave-light threads,
  pale eyes; ember threads on an ash wraith, rime on an ice minion). Abilities: Raise dead, Grave strike (any melee,
  decay 40), Corpse explosion (40 in 4 m, decay 50), Army of the dead (every body in 12 m for 20 s), Scythe sweep (a 300
  degree sweep 3.2 m round you with a scythe, greatsword or spear, hyperarmor), Shadow bolt (30, decay 40), Curse of
  weakness (curse 80), Life drain (a 2 s beam, 12 a second, heals half), Lich form (15 s of free spells, the full ash
  look and a crown of grave-light). Passives in the one damage pipeline: Wither chance, Restless dead, Dead march,
  Shared pain, Harvest, Soul siphon, Death mark, Reaping stride, Final harvest (a weapon hit on a non-boss creature under
  20% reaps it; bosses and players take +30% instead), Necrotic power, Soul shield; the Graveyard's corruption buff (+3 to
  +15% path damage at 25-100). Combos with Fire (Ash wraith, Funeral pyre), Frost (Preserved, Frozen legion), Lightning
  (Storm lich), Blood (Death curse), Nature (Cycle of life); Jolt of life, Blood bond and Rot and bloom are listed but not
  built (their text says so). Raising through walls (raiding.paths.necromancy): a body you can't see within 12 m rises at
  3x the Souls. The body change is the hero's player_art row (paths.necromancy); Lich form shows the full ash look at any
  point count and each raise flares the pupil ring.
- **The Blood Moon, the invasion, the Graveyard's sound** (piece 7; `WRGraveEvents.*`, world.json `events.bloodmoon` and
  `invasions`, tuning `graveyardEvents.bloodMoon`, sounds.json beds and music pools): the Blood Moon comes about every
  3 real days for one game day (the Biome events setting). Its sign: the red moon rises over the chapel and the
  rust-red sky with it (`WRGraveSky::BloodMoon`, eased on every machine), the Belfry and the chapel tower toll once. The
  Rising (20:00-05:00): corpse fog forced, corruption x2 on the land, processions of 4-8 Risen behind a lantern-bearer
  form on the procession roads (one every 150 m where a survivor is within 400 m) and walk the road, or toward the
  brightest light within 600 m, standing vigil at a camp's safe-zone edge; one destroyed forms again 6 minutes later;
  the Bell-Ringer tolls every 15 s and the Gravedigger digs two more graves (piece 5); Necromancers' Souls x2 and raises
  two at a time. Dawn: every procession Risen falls into a bone pile (bone, and half the time soulstone). The Graveyard
  -> Forest invasion is filled (the Gravedigger leads 6 Gravehounds, Wraithmoths, a Cryptstalker and 4 Risen mourners
  through Rootgrave; his night round waits while he raids). Ambient beds for the land (wind, night) and G1-G4 and the
  neck; music pools explore / night / combat / mini .graveyard and boss.nhal. Beds and pools play existing recordings as
  stand-ins (`_standin`); the Graveyard's composed score (54 BPM, F minor, organ and choir, the bell on F) is a later
  cook. Not built: the processions' claim raids, the Mourning's x3 seams, the invasion signs (the Lantern Line lighting
  itself, moss along the forest's road), the forest invasion's sealed band.

## 0.8.0: the Ancient forest (the Nature land)

Aaron (lane build-biome-forest: requirement ledger R1-R56, research, plan and per-track build notes in showcase-notes
cooks/build-biome-forest.md, building cooks/biome-forest.md). Compiled (editor target, and the game target in full
unity); not played here (Aaron and the testers test, F8). `Wildreach.Build.cs` gains MeshDescription +
StaticMeshDescription (the tree kit builds static meshes at runtime). Not finished: the heartwood shield (no shield items
yet), the forest's portal fold kit (forest portals stay off), sculpted bodies (creatures are retinted rigs with code-built
parts), lock-on to Sylvaroth's Root Knots.

- **The land** (`Data/lands/forest.json` + `forest_ground.bin`, generated by `Tools/terrain/forest.mjs`): a runtime
  `WRLand` like the wasteland, now able to take a **heightfield** (4 m samples + a surface byte: river bed, gravel,
  sand, dune, marsh, road, trail, Hollow floor) with zone colours from the forest's zone grid (F1 meadows, F2 streams
  and falls, F3 Grovekin villages, F4 old growth, F5 elder canopy; noise-warped borders), basalt cliffs with moss on
  the Spine, a wet look in rain (`M_LandGround` gains `Wet`). South of the Old Island (map x -1,450..+2,582,
  y +2,016..+5,936 m), joined by the south-east neck; game cm = map m x 100. `WRForestTypes.cpp` answers zone, band,
  canopy and no-felling; wildlife, sky (forest air, canopy fog and dim), resource looks, portals, meteors, walk grid
  (`forest_walk.mjs`), sea mask and the map picture know the land. Three camps with forest PlayerStarts, safe zones and
  starter stations spawned by the server; Nature players start there.
- **Trees** (`WRTreeKit.cpp`, materials `M_TreeKit*` from `Tools/art/make_tree_kit_material.py`): every species
  modelled in code at real scale; 45k `forest_*` instances in `Data/island_dressing.json` by the decoration rule
  (`Tools/terrain/forest_dressing.mjs`: canopy gradient, giants only in F4/F5 with thornbrake rings, light gaps round
  every place, hedgerows, bank alders); harvestable except giants ("The roots hold it.", no felling within 60 m).
- **The world** (`WRForestWorld.*`, `WRForestScenery*.cpp`): 12 landmarks, the hand sites and kit places, the canopy
  walkways and the Canopy Lift (counterweight, smooth from a replicated start), the Root Bridge, the Mill Race, the
  newcomers' village; caches, 5 caves, resource nodes (heartwood, resin, honey, truffles, rhizomorph, foxfire,
  thorns, antler, ores, wild oats and Iðunn apples); 5 shrines, Rowan Ashby and his 6 quests; 43 items, recipes, gear.
- **Hazards** (`WRForestHazards.*`): thornbrakes (bleed, slow, passes, burning), widowmakers, leaf pits, wasp nests and
  the scout mark, rivers with spate, smoke; weather effects; **the Bloom** with Elder Falls, wasp raids and the Wild
  Hunt; secrets F-S1..F-S5 and the eel trap; Nature<->Necromancy invasions (dormant until the Graveyard).
- **The Hollow Root** (`WRForestHollow.*`): 14 rooms under the forest, roofed with root mats, foxfire and glowworms,
  four ways in (the Eldest's Door, the Sinkroot squeeze, a tamed Truffler's dig, the one-way Heart Root).
- **11 creatures** (`WRForestCreatures.*`, rows in creatures/attacks/spawn_regions): Mossmaul, Thornlynx, Rootcoil,
  Bramblewasp, Elderelk, Burlbeast, Truffler, Hiveback, Fernsheep, Dappledoe, Glimmerfinch on recoloured rigs with
  code-built parts; canopy drops, log rest, grabs, scout marks, heat balls, bugles, the Mossmaul path-magic tame,
  mount/hauler/forager utilities and the living-world beats (`UWRForestLife`).
- **Bosses** (`WRForestBosses.*`, `WRForestBossLook.cpp`, `WRForestArenas.cpp`): Old Gnarl (Clear-cut), the
  Bramblequeen (Paper Hollow), the Grey Matron (the Bower's walkways), the roaming Hornwarden and the Wild Hunt, and
  Sylvaroth at the Clearing of Four Hearts (healing lines, Root Knots, Uprooting, P2, hidden P3), run-back stones, altar.
- **The Nature path** (`Data/paths/nature.json`, `WRNaturePath.*`, `WRAbilitiesNature.*`, `WRPlantSummon.*`): 22
  nodes, Growth by the ground, Rooted, Entangled, 10 abilities, plant summons, 4 combos, the Growth gauge, the body
  change with temple buds.
- **Sound** (`Tools/audio/build_forest_audio.py`, `sources_forest.py`): real beds per sub-zone, creature and boss
  voices, music pools (explore/night/combat/mini/boss P1-P3/Hollow Root/Bloom/Wild Hunt/camp/village), credited in
  `Docs/CREDITS.md`.
- Fixes found on the way: `WRStormWorld`'s file-scope `Char` renamed `CharBlack` (it hid UE's `Char` in full unity).

## 0.8.0: the Corrupted wasteland (the Void land)

Aaron (lane build-biome-void: requirement ledger, research and plan in showcase-notes cooks/build-biome-void.md, building
cooks/biome-void.md). Built to compile (editor); not played here (Aaron and the testers test, F8).

- **A runtime land** (`WRLand.*`, `Data/lands/wasteland.json`): the Wasteland's ground is a pure function of the
  world-map's metres (base from the Spine crest, coast falloff, noise, then data features: the Great Rift's hole, the
  viaduct ravine, the Glass Sea flat, the Severance gorge, cave hollows), built as 200 m procedural-mesh chunks with
  collision on every machine (time-sliced, nothing in the map, no LFS). It sits 9 km south of the island until the
  12-wedge map exists (`origin` / `mapCentre` move it whole). `WRBiome::At` answers `wasteland` inside it; the
  biome is in `world.liveBiomes`, so its crops, fish, pieces, sets and recipes are live. Five sub-zones V1-V5 with
  their own ground colours, decoration and beds. Materials `M_LandGround`, `M_VoidTear`, `M_VoidLight`
  (`Tools/terrain/build_void_materials.py`, commandlet).
- **Its places** (`WRLandSites.cpp`): the 10 landmarks (the Great Rift column, the Throat, the Hanging Wood, the Hollow
  Colossus, the Hollow Fort, the Unravelling Viaduct, the Ash-cast cage, the Broken Knee, the Glass Sea, the Black
  Beacon), 3 camps, 4 caves, the story sites, the four Gauntlet stations' yards, the Descent, kit POIs by a seeded
  150 m / 125 m pass and decoration between them; every place with its night light. Floating things move on the
  server clock (`FWRLandMover`), never snapping.
- **The Grey Crossing** (`WRLandThings.*`): a longboat at the island's south shore and one at Lantern Cove; hold E to
  row across (`land cross`).
- **The Void's cost** (`WRVoid.*`): `MaxHealthLost` (health can't rise past MaxHealth - MaxHealthLost: the grey hatched
  band at the right of the health bar; Rest gives it back), `Void` / `MaxVoid` for the path. **Rifts** (`AWRRift`):
  a tear with a drain zone (nullward / Hollowplate / anchor salt cut it), a pull computed the same on server and
  owner (no correction), a touch that burns through `ApplyHit`, a pulse (1 s silence, then the floating stones drop),
  a voidglass ring. Timed brews (`items.json use.brew`). Numbers: tuning `void`.
- **Dead calm** (weather `deadcalm`, 30%): no wind and no beds, your footsteps doubled, the music fades out over 8 s
  (half in a fight). Grey wind is now 10%.
- **Its gathering and things** (`WRVoidWorld.*`, wasteland.json `resources`): greywood from the Withered Forest's
  standing dead (hatchet), grey salt pans on the Grey Strand, wild ashen grain in V1's clearings, the Quire's six
  mandrakes (a 0.9 s shiver, then a 12 m scream that staggers you without wax ear plugs), star iron in the Hollow
  Ground's meteor bowl, twenty voidglass nodes on the Glass Sea; node looks for voidglass (a fused black sheet with
  standing shards), greywood, salt pans, grain and mandrake. Keepsakes at nine story sites (the lore items, E to take).
  Thrown things: a throwing stone floats in a rift zone (Maren's first quest counts three different rifts), an anchor
  salt bag bursts in a 3 m cloud the bosses will listen for. Items: greywood, grey salt, anchor salt (eat: rift drain
  x0.5, 5 min), curse-resist draught, void essence, the creatures' parts, the Gnashblade, Hushfinger spear, Nullwing
  bow, voidglass dagger, Beacon lantern, Gnawer arrows, milk, ten lore items; their recipes.
- **Shrines and Maren Vey**: five shrines on the land (the Shrine of the Edge at the Quiet Rift, Greywood, the Strand,
  Severance West, the East Gate) with their guards and a Wasteland dais (ash, thrown stones, voidglass splinters);
  rows on a runtime land carry `"land"` and stand on its height function. Maren Vey at the Great Shrine and her six
  quests (event / bring / kill kinds).
- **The nine creatures** (`WRVoidCreatures.*`, creatures.json / attacks.json): the Hollowfang (Barghest rig: eye pits,
  black glass teeth, the blink with its shudder, reversed breath and the ripple where it lands), the Riftmaw (lies in a
  large rift, bursts out of the rift nearest you, goes back after three attacks or at a quarter health, stranded and
  slowed 30 m from any rift, the four-jaw catch), the Nullwing (torn membranes showing the void, the laid void trail
  `AWRVoidTrail`, dive and grounding, void spit that never homes), the Gnawer (latches and eats 3 max health a second;
  a roll or a swing shakes every one off), the Hush (blind: hunts by noise, rises to listen, the scream that breaks a
  drink or cast, the lift), the Voidstrider (drifting filament mane, blink kick; ridden, Dodge blinks 5 m every 8 s),
  the Riftback, the Driftmote (hovers, pulses faster near rifts when tame), the Withergoat. Riftborn variants (15% in
  V4-V5, 5% elsewhere: desaturated, black-violet eyes, shards on the spine, +25% health, curse 15 on every blow, a blink
  every 10 s, void essence). Dens on the land by zone with day and night tables (wasteland.json `spawns`), a Riftmaw
  in every large rift, the Hush on the Gauntlet Road at night. Voices are the nearest existing families pitched (the
  fused recordings are a later sound pass); beds for the land and each zone.
- **The Void path** (`Data/paths/void.json`, `WRVoidPath.*`, `WRAbilitiesVoid.*`; biome-void 2.17): the Void bar (HUD ring,
  never called Corruption) filled by every void ability and draining 5/s after a quiet 4 s; under your tolerance (20,
  +10 a Void tolerance rank) abilities are free, past it they cost their max HP into the grey band; the self-cost
  limit (75% of max HP) refuses with a dry crack; +0.3% void damage a point. Empty vessel (root: Void x0.7, costs
  x0.75, rifts pass you). Twelve abilities: Void bolt, Null strike (ignores 30% armour), Void rift (`AWRVoidField`),
  Collapse (pull and crush), Black hole (pull 600 cm/s for 4 s, bosses slowed, then 80), Blink (i-frames the whole
  travel), Phase (blows and grabs pass through), Shadow step (behind the lock target), Nowhere (untargetable 3 s, the
  next hit crits), Consume (the finisher under 25%, Void -20, 10% of the band back; bosses only stance-broken),
  Sacrifice (10 max HP for +30% damage), Maw of the void (`AWRVoidMaw`: four black-glass petals rise and close; foes
  under 30% are eaten). Passives: Unravel chance (Unravelled: armour -20%, stance +15%), Abyssal power, Dark matter,
  Event horizon (your rifts swallow enemy projectiles), Fade (dodges and blinks), Unseen, Gluttony, Feed, Insatiable.
  Combos with the paths that exist: Black flame, Void furnace, Dark lightning, Singularity spark, Frozen blink, Ice
  maw, Void leech, Abyssal hunger (`Data/combos.json`). Body change: the bar and the band move the greying within its
  stage. Node glyphs drawn by `Tools/ui_glyphs.mjs`.
- **The bosses** (`WRVoidBosses.*`, creatures.json / attacks.json / tuning `bosses.<id>`, wasteland.json `bosses`):
  the four Gauntlet stations and the Echo (3,000 HP minis, 4 h respawn) and Vorhollow (12,000). The Unravelled (body
  hits x0.3; past 300 damage or a heavy blow it unravels into a whirling column, travels 8-15 m, its core hangs alone
  0.6 s at x3 / stance x4, then the Reform slam). The Mother of Rifts (opens brood rifts in her six pens: Gnawer swarms
  or a Hollowfang every 15 s, up to 4; a brood rift is a 400 HP body or closes to thrown anchor salt; all closed: 4 s
  stun, stance x2). The Starving One (each blow that lands eats a buff and it grows: +10% size and damage, +5% speed,
  5 stacks; food on the ground within 15 m draws it to eat 2.5 s, stance x2, a stack off). The Null Warden (his 12 m
  null field fizzles spells and drops projectiles; the bell's toll strips a buff and stamina; his death drops his key
  into the Null Gate's lock: `AWRNullGate`, a portcullis on two chains over pulleys to counterweights in stone shafts,
  rising over 6 s; a crank winch on the bridge side, hold E 8 s). The Echo (walks a 2.4 km loop by night, rests on the
  Glass Sea by day; its Mimic casts back the last path ability that hit it, never homing; three different ones in a
  row and it fails: stunned 2 s). Vorhollow on the Choir's last stage (`AWRVorhollowStage`: a 72 m island of seven
  pieces with collision on its keels over the Great Rift, four chains to anchor stones, the 124 m chain bridge, six
  voice pillars): Hook rake into the slam, the Lamprey lunge (swallowed: 15% of max HP into the band, dropped out
  behind it), Inhale (a pull that pillars block), the Rift beam (a sweeping beam pillars shade), Tail flail,
  Nullstones, the Hollow (a shell at 80/60/40%: x0.2, ringing pillars wear it 150/s, void heals it, 20 s then a beam);
  the Gnashing transition snaps the chains one by one and splits the island, whose pieces then orbit on the server
  clock (easing apart, gaps breathing, the two smallest falling away and rising again; anchor salt wards a piece);
  Rift dive, the twin beam with its pause, the P2 combo; hidden phase 3 with artifacts: the Gullet (a pull into its
  chest, a chamber with the Void heart sharing its health x1.5, crushing ribs every 20 s with safe alcoves, a cough
  every 30 s). Falling into the black past the void floor is Unmade. Looks drawn over stand-in rigs (the core, the
  bell helm and bell, the unhinged jaw, the plume tail, the chest hole and its starfield, the hooks and spines).
- **Litter fire, hollow crust and the Rift Storm** (`WRVoidHazards.*`, tuning `voidHazards`, wasteland.json `crust` /
  `riftStorm`, world.json `events.riftstorm`): fire on the Withered Forest's litter (a fire blow, a fire bolt's
  landing, a burning pool) smoulders 0.9 s then walks downwind at 1.5 m/s (0.5 upwind) over 6 m cells, each burning
  60 s (3/s, burn 8/s) and black for 2 game days. Eight hollow-crust patches over pockets cut into the ground (a
  `pit` land feature) drum underfoot within 6 m and break under a roll, a heavy landing, a heavy blow, a heavy creature
  or a thrown stone (one pocket holds a small rift). The Rift Storm (one game day about every 3 real days): every
  inrush howls through the warning; 6 of 10 seeds open as storm rifts with a floating rift heart (1,500; void x0.5;
  anchor salt -300); three waves 4 min apart walk to the nearest claim within 1.5 km as raiders (else the nearest
  shrine); a broken heart closes its rift and leaves voidglass at x3, 1,500 path XP split by heart damage.
- **The Unmade Place** (`WRVoidUnmade.*`, tuning `voidUnmade`, wasteland.json `unmade`): the Choir's Descent (343 cut
  steps spiralling 120 m down the Great Rift's north wall, solid), floating stones on voidglass keels between the eight
  places (gaps about 1.5-2.5 m, never more than a step's rise), U1 the Descent's foot (ledge, cage rest, rope anchor,
  brazier), U2 the Seated Choir (200 dead on four floating terraces facing one point of black), U3 the black pool and
  its false stars, U4 the Inverted Tower, U5 the rubble garden (ten voidglass nodes at x2, 12 game h), U6 the Riftmaw
  drift (three), U7 the Cantor's reliquary (a sealed chapel; void essence 6), U8 the last note (her figure at the
  farthest edge; reaching her is Maren's fifth quest). Drain x1.5 inside. The Descent lift (`AWRDescentLift`): a
  timber drum on an iron axle in two bearing blocks, a ratchet wheel and pawl, two cranks, a jib with its sheave, the
  rope to a basket cage of iron straps; mended with rope 10 and iron 4 (5 s); E on the crank (or in the cage) moves
  the cage 1.2 m/s, the drum winding the rope, the pawl clicking every 20 cm and holding wherever you let go.
- Music: the land's own pools (`explore.wasteland`, `night.wasteland`, `combat.wasteland`, `mini.wasteland`,
  `camp.wasteland`, `boss.vorhollow`) point at the nearest existing drones and the stock boss track until the
  Wasteland's composed cues exist; Dead calm's planned silence works over them. Riftborn now roll after their den has
  set itself on them (so V4-V5's 15% applies), and a storm wave's Riftborn take the same numbers.
- Not in this build (later cooks): the Riftback's pocket into the Rift chest network (needs a remote container
  screen), the Riftback shield (shields aren't items yet), the fused creature calls and composed cues, Graveyard
  Riftborn and the Arcane <-> Void invasions (their lands don't exist), the null field's half refund, floating keels to
  mine, the Sea Throat seam, the Driftmote sensing caches / crust / seeds (it senses rifts), creatures fleeing litter
  fire.
- Unity-build hygiene: every new file's file-scope helpers carry a prefix (Vc / Vb / Vh / Vp / Vw / Va / Um), so no
  unity grouping can make them collide or hide another file's names.
- Build fix: `WRSwampVharra.cpp` turns off C4459 for itself (a unity build can put `WRSwampScenery.cpp`'s file-scope
  palette ahead of it).

## 0.8.0: the Swamp (the Mire), the Blood land, and the Blood & curse path

Aaron (lanes build-biome-swamp + build-biome-swamp-finish: requirement ledger, research and plan in showcase-notes
cooks/build-biome-swamp.md, building cooks/biome-swamp.md). Built to compile (editor, adaptive and full unity); not
played here (Aaron and the testers test, F8).

- **The land.** A third landscape (`Landscape_Swamp`, 3,780 m square at 2 m) east of the Crown under its east face,
  joined to Storm peaks at the cliff foot and Stormgut's east mouth, to the island's tundra by the Rime Sound frozen-bog
  neck, and to the sea by the mangrove estuary in the north. `Tools/terrain/swamp.mjs` (keeps every cook distance from
  the cliff foot read off the storm heightmap), material `M_SwampAuto`, imported by `Tools/terrain/build_swamp.ps1`
  (3 camps with PlayerStarts tagged `swamp`, safe zones, starter stations). Five sub-zones (Reed Flats, Mangrove
  Thickets, Rotting Boardwalks, Murk Pools, Bone Mounds); the swamp's hollows are the sea's own water; four water looks
  (murk, duckweed, bleedwater, quag) drawn over a water-kind grid that the server reads too.
- **What stands on it** (`WRSwampWorld.cpp`, `WRSwampScenery.cpp`, all from `Data/swamp.json`): 7 landmarks (the Weeping
  Wall's five rust-red falls, Mother's Throat, the Bled Roc, the Walking House on its bird legs, the Hanging Cypress
  with its cages and the Coven key, the Mangrove Cathedral, the Corpse-Candle Mere), 24 hand sites, 76 kit POIs + 42
  fetish-post waymarks, 4 karst caves (the Eel Hole floods on the tide, the Peat Cellar digs through), boardwalks on
  posts sunk in the mud with rotten planks that creak 0.9 s and break, mendable with 2 wood (hold 4 game days), night
  lights, bald cypress / mangrove / reeds / pitcher plants / knees / bone piles you can harvest; bloodmoss, bog iron (3:1
  at the new bloomery), peat, salt, clay.
- **Hazards and events** (`WRSwampSystems.cpp`): bleedwater (bleed buildup while wading, edge tell, passes: sealed
  waders, swamp mounts, Mirehide 4, leech tar), quag (half speed, sink after 3 s still: no roll), marsh gas that any
  fire lights vent to vent, leech boils, the swamp's five weathers incl. Miasma, the Red Tide (5 min warning, M3-M5 turn
  to bleedwater, leech packs, the Bloat on the causeway, the Hex-Warden's night walk, the Reliquary opens), the Sunken
  Coven under the Deep Pool (ten rooms, four ways in, the Old Gar, chimes, the bell), secrets M-S1..M-S5, five shrines,
  Ruslana the Mire-witch with six quests, Blood <-> Lightning invasions through Stormgut, the stilt foundation piece.
- **Creatures** (`WRSwampCreatures.cpp`, now hooked into the creature code like Storm's): Murkjaw (death roll, blood
  rite taming), Gorgeleech and latch leeches, Hexcrow, Bogstalker (tongue + gulp), Mirestrider (mount, passes quag and
  bleedwater), Mudhulk (hauler), Bogsnout (finds, bloodmoss x2), Lanterntoad (light, shoulder pouch), Reedfowl,
  Slimeshell; day/night tables per sub-zone; living-world beats; voices from real recordings.
- **Bosses**: Mother Maw (`WRSwampBosses.cpp`: nest, boardwalk counter, nest fire, young), the Hex-Warden (four totems,
  mask break), the Bloat (roaming 3.5 km route, gorge meter, salt/fire/frost counters, veins), and Vharra
  (`WRSwampVharra.cpp`: the Throat, six lightning rods, the flood, three phases incl. the hidden third, the Blood altar).
- **The Blood & curse path** (`Data/paths/blood.json`, `WRBloodPath.*`, `WRAbilitiesBlood.*`): 22 nodes, the Spilled bar
  (HP costs, rally, no floor), Bloodthirst, passives, combos with Fire/Frost/Lightning, the body change (veins, lips,
  canines, iris, pulse, lifesteal flush, Sanguine lord glow).
- **Audio**: 18 Kevin MacLeod pieces (explore A/B/C, night, combat, mini, bosses with Vharra's three phases, Sunken
  Coven, Red Tide layer, camp), 14 beds, 14 creature voice sets, hazard and Blood sounds (`Docs/CREDITS.md`).
- Not finished: creature bodies are retinted rigs with code-built parts (no sculpts); bald cypress uses the island's
  pine meshes and mangrove/reeds/knees are drawn shapes until swamp art exists; the Three-Jaw Glaive blueprint waits for
  the boss-weapon cook; swamp portal folds stay off (`portals.json land: false`); the Coven pillar red in the tide warning
  waits for the Ring pillars; vein reach by stage needs a new hero mask channel.

## 0.8.0: Storm peaks, the Lightning land (the first land off the Old Island) and the Lightning path

Aaron (lane build-biome-lightning: requirement ledger, research and plan in showcase-notes cooks/build-biome-lightning.md,
building cooks/biome-lightning.md). Built to compile (editor, adaptive build); not played here (Aaron and the testers
test, F8).

- **The land.** A second landscape north of the island (`Landscape_StormPeaks`, 4 km square at 2 m) across the Ash
  Sound, joined by the north-west neck: the Wind Passes' grass coast and three valleys, the slate benches of the Cliff
  Paths, three slot gorges with the Bridge of Nine Spans over the Thundergorge, Galvara's needle, the Struck Crags and
  the Rodfield, the Hanging Monastery's ledges, the Ring terrace at 900 m and the Spire at 1,630 m with the Last Stair
  spiralling to Kharvox's nest; Stormgut's west mouth. Made by `Tools/terrain/storm_peaks.mjs` (landmark heights from the
  cook, the Rodwardens' graded roads and stairs carved last so every route walks), material `M_StormAuto` (grass, slate
  scree, granite with ochre lichen, snow in high hollows, sand by the Desert rib, slate/granite cliffs projected
  sideways), imported by `Tools/terrain/build_storm.ps1`. The sea, the swimming water, the wildlife walk map and the
  journal map now cover both lands.
- **What stands on it** (`WRStormWorld.cpp`, all from `Data/storm_peaks.json`): the ten landmarks (the Bell Rod with its
  guy chains and bell-cages, Strikerock's glass-faced split and Vesna's camp, the Thunderstone Arch with its hanging
  axe-head on copper chains, Galvara's Eyrie and its banner cloud, the Copperfall's green fall and pools, the Glass Scar,
  the Hanging Monastery's whitewashed cells and chain walks, the Storm Mill, the Summit Nest of pine trunks and stolen
  rods, the Lightning pillar on the Ring), 30 hand sites (camps with their wrecks, the Feeding Stones, the Melted Cell,
  the kitchens' winch, the Stormgut fort with Coven hooks, the Burnt Drake, the Rust Pools, the Struck Climbers, the
  Rams' Ring, the Bellwether's fold, the Warden Door...), 99 kit POIs (bidental rings, fulgurite fields, copper and tin
  outcrops, basking rocks, folds, tarns, waystations, kite roosts, mound fields, kill scenes, struck pines) and 228
  Rodwarden rods (waymarks every 150 m, the Rodfield's 176). Six rope bridges with real planks: rotten ones creak and
  go, anyone can lay a new plank (2 wood), gaps mend in 2 game days. Caves (the Copper Adit, the Halite Cave's pink rock
  salt, Thundergorge Grotto), site caches, 12,000 pines, boulders, scree and shrubs. Night lights, storm glow.
- **Lightning** (`WRStorm::CallStrike`): above 600 m in a Thunderstorm the storm picks the highest body in each 60 m cell
  (heavy armour x1.25, Stormweave x0.85; Grounded, a grounding charm or the Grounding salve only if nobody else is
  there, a Rodcrest within 30 m draws it): 3 s of body tell (your hair lifts, St Elmo's fire on your hands and head, a
  rising buzz), 1 s of violet ground glow with the stepped leader crawling down, then the stroke on the spot (never
  following you): 60 damage and a stun, a ground current on wet ground (jump it), thunder after the distance, rods
  within 3 m taking it, fulgurite left on granite and sand. The compass shows your height and turns violet where
  strikes can find you. Gusts on the marked cliff paths and the Last Stair (brace with Block, crouch), rockfall under
  overhangs, ball lightning on the Crags in storms, stormglass after every storm (fields refill, the Rodfield's rod
  feet, the Glass Scar glows 2 game hours).
- **Creatures** (9: Voltfang, Thunderhorn, Stormkite, Raiju, Cragstrider, Galeback, Coilburrow, Rodcrest, Puffram) with
  every attack row of the cook, their storm behaviour, living-world beats, drops and tame uses; **minis** the
  Bellwether (roaming with his herd, the bell part, charge into rock), Galvara (three shootable cloud cores, the drop,
  retaking the sky), Coilback (rings along the copper veins, metal-seeking, frost slows it); **Kharvox, the Storm Roc**
  (Charge on its feathers, bleed and curse counters, wing parts, bone drop, rod chain, eye bolts with stepped leaders,
  the Thunderclap, called strikes with rod shadow, the hidden eye of the storm) at the Summit Nest with its altar.
  Bodies are the nearest existing rigs retinted with code-built parts (sculpts need the art PC).
- **Shrines, Vesna Groza and her quests.** The Great Shrine of Strikerock and four lesser shrines (copper rod-tip
  braziers; the Glass Scar's gains a Raiju in storms); Vesna at her climbers' camp with seven summit quests (Glass, the
  rod-road, Hair on end, Nine spans with the winch-hut lanterns, Banner, the bell, the Crown) and her Unlearning line.
- **The Great Storm** (world event): warning, the Front, forty minutes of strikes everywhere in the peaks (faster above
  600 m, never in claims or camps), ball lightning, war drums over the music, fulgurite x3 after.
- **The Lightning path** (all 22 nodes, Charge, Grounded, procs, Fire+Lightning and Frost+Lightning combos; path files
  drive the main menu's path picker and the UI's path colours).
- **Sound and music**: real compositions and recordings (CC0 / CC-BY, `Docs/CREDITS.md`): Storm pools for explore, night,
  combat, the minis, Kharvox, the monastery, the camps, Stormgut and the Great Storm; ten creature voice families; 23
  storm events; eleven ambient beds by sub-zone (the Rodfield's aeolian harp).
- **Items and recipes**: storm essence, thunderstone, every creature material, trophies and the Crown Plume talisman,
  the Stormheart (every fifth hit chains), Grounding salve (a timed buff), stormglass arrows, the Rodwarden spear, rock
  salt, lore items. Deeds, artifacts and the portal row now use the land's real id (`storm_peaks`).
- Fixes found on the way: `rescueTraceTop` raised to 2,000 m (the Spire is taller than 1,500 m); world settling traces
  from 2,000 m; a unity-build name clash in `WRGameMode.cpp`.

## 0.8.0: the endgame (prestige, the Heron's draught, soul forging, mythic rules, boards, deeds, titles, cosmetics, monuments, the Thaw Hall raid)

Aaron (lane build-endgame: research, requirement ledger and plan in showcase-notes cooks/build-endgame.md, following
cooks/endgame.md 2.7-2.12 and biome-void.md 2.23.2-2.23.9, Raven's DD Endgame, DR #9 and DR #22). Built to compile
(editor, adaptive build); not played here (Aaron and the testers test, F8).

- **Prestige** (`WRDeeds`): a path at 100 earned points, at its boss altar, held Return (1.5 s): XP and ranks go back to
  the starter, the layout is saved, and you carry one mark of it for good (3 at most): Keener (+5% that path's damage),
  Deeper (+10% its resource capacity and gain) or Rooted (its root passive at half on the subclass, once a path). Marks
  work only while the path is main or subclass. Gold threads in the path's skin marks (0.12 a mark), "Ember-sworn" /
  "Rime-sworn" at three. **Restore layout** (Paths tab, altar, Deeds > Marks) buys the old layout back as points come;
  its nodes carry a gold dot until then.
- **The Heron's draught** (respec, DD / DR #9): a rare drop (great bosses' repeat kills 3% + 0.5% a party AL, portal
  guardians rank 3/4/5 2/4/6%, war-hall champions 3%) and the last step of each path master's new four-step line, *The
  Unlearning* (title Unlearned). Drink it from the bag: pick your main path or subclass, hold Forget; its ranks go, XP
  stays, every point back. Paths set aside at an altar can't be picked (they keep their ranks).
- **Boss soul forging**: a great boss's soul to every looter (first kill always, then 10% + 1% a party AL, x2 in its
  hidden phase 3, always on a first kill at AL 10+). At its altar (Forge soul page): A awakens its blueprint weapon
  (Cinderbrand / Rimefang: starsteel's metal factor, element fixed, its **Soul art** in a quick slot while held:
  Vulkarn's Flood, Pillar-breaker), B makes its talisman (Forge-heart, Rime-scale); a second soul buys the other, spares
  give core shards. `Data/souls.json` has all 12 majors; only built bosses show.
- **Mythic gear, data-ready**: `Data/mythic.json` (the Ring rule: 10 of each of the 12 signature resources, 3 Champion's
  marks, a +10 masterwork starsteel piece; x1.15, 3 sockets, two elements). Items now carry `mark` (awakened / mythic)
  and `element2` (blows alternate the two), saved, shown on the item card; `live: false` until the Ring exists.
- **Kill-time boards** (`WRRecords`): every great boss, lesser boss, portal guardian and war-hall timed from the first
  survivor blow; bands by group size (tames count), artifact runs in their own column with AL; world document
  `records`, never reset; server setting **Records season** starts fresh boards and keeps old ones readable. Granite
  tablets by each boss's shrine-stone / summoning stone and the war-hall gate show the top three (letters regrind when
  a record falls); E opens the full board.
- **Deeds** (journal tab, key `.`): 150 achievements in 10 categories (`Data/achievements.json`, 20 hidden; only rows
  whose content is in this build are live), progress shown, a brass toast for 3 s when one lands. **Titles** (from
  deeds, prestige, raids, the Banes, the masters' last tasks) under your name and before it in chat. **Cosmetics**
  (`Data/cosmetics.json`, only from hard content): weapon glows (deathless great-boss kills), armour dyes and raid
  marks (war-hall champions, 3%), banner sigils of any boss you've beaten (woven on your banners and drawn on your
  claim's map mark). **Marks** page for prestige.
- **Monuments**: a great boss's trophy head (first kill always, 25% after) + stone + bronze builds its monument: a
  granite plinth with a carved niche, the boss's own head on a bronze collar, a bronze plaque with its owners' best kill
  time, names and highest AL (knot border at 15). Comfort 3. A claim with one shows that boss's sigil on the map.
- **Raids for 6 to 10: the Thaw Hall** (`WRWarHall`, `Data/raids.json`): its gate cut into the ridge by the North pass
  road (stair, oak doors, braziers, the two sigils on the lintel; run-back stone 40 m back, record tablet by the stair).
  The hall (built at runtime in hall space): 112 x 72 m of 4 m basalt flags over a lava sump, basalt ashlar west, glacier
  ice east. The Fallen Smith's slams turn flags to lava, the Burnt Wyrm's sweeps and breath to ice, and a flag flipped
  from one to the other within 3 s bursts in steam (150, champions too). Rivals: their blows hit each other at half; one
  driven under 30% while the other is above gives the other Triumph. The door seals when the first raider crosses the
  bronze line; opens on the win (2 min loot) or when no raider is inside for 8 s (reset; bags go to the gate). Loot per
  champion by the 10% rule (path materials, Champion's mark, 3 upgrade shards, 3% raid cosmetic, 3% Heron's draught).
  Server settings: raid group cap / tuned for (now shown), **Raid respawn** 1-168 h (24). The other five halls are data
  rows, hidden until their lands exist.
- Server: `deeds ...` and `warhall ...` commands (everything checked on the server); the deeds save in each character
  (`deeds`). Hall space counts as its two lands (west / east), sheltered, and its ice flags are slick for movement.

## 0.8.0: the world store (SQLite), identity, player raiding, raid group settings

Aaron (lane build-server-raids: research, requirement ledger and plan in showcase-notes cooks/build-server-raids.md,
following Raven's M7 1, server-settings.md and cooks/multiplayer.md, survival-crafting.md 2.16 / 2.18 and
biome-crystal.md 2.21.4-2.21.6). Built to compile (editor, adaptive and full unity); not played here (Aaron and the
testers test, F8).

- **The world store is SQLite** (M7 1): each world keeps everything in `Saved/Worlds/<id>/world.db` (the engine's
  SQLiteCore plugin, now enabled; WAL, exclusive: one server per world folder). Tables from versioned migrations in
  `Data/db/migrations/*.sql` (applied past `PRAGMA user_version` at start): `accounts`, `characters` (one row per
  character, its JSON as the "inventory blob"), `world_docs` (world, clans, wildlife, portals, world_systems, raid),
  `backups`, `meta`. The game thread hands rows to a writer thread that commits everything pending in one transaction
  every `store.flushSeconds` (10) and at once on logout and shutdown; reads see pending writes. `WRStore.h/.cpp`.
- **No wipe**: a 0.7 world's JSON saves (world, clans, wildlife, portals, world systems, players/) are brought in on its
  first start in one transaction, after a pre-import snapshot; the files move to `json-before-sqlite/` (never deleted).
  `info.json` and `settings.json` stay files (the menu reads them).
- **Hourly backups**: `VACUUM INTO` snapshots in the world's `backups/` folder every hour while it runs (keep 24), the
  first of each UTC day kept as a daily (keep 7), one on every clean shutdown (keep 5), and the import one (kept). A
  damaged `world.db` (`quick_check` fails) is set aside and the newest backup that passes comes back, with an Error in the
  log. `-wrstore=json` keeps the old JSON files (Raven's headless test tools read and delete them).
- **Identity** (M7 1: "name + generated token in the client's Saved dir; Steam/EOS later"): every PC makes a 32-byte key
  (`Saved/Identity/key.bin`, OS crypto random) and joins with `?WRKey=<SHA-256 token>`; the world's `accounts` table keeps
  a hash per name. The first join claims a name; another PC's join with it is refused at `PreLogin` with "The name X
  belongs to someone else on this world". Names from before claim on their next join. A Steam or EOS account id, once
  an online subsystem gives one, is bound to the name too and lets that account in from any PC. Steam needs a paid app
  id (not now); EOS is free but needs Aaron's product registration (HANDOFF has the steps). `WRIdentity.h/.cpp`.
- **Player raiding** (`WRRaiding.h/.cpp`, numbers in `tuning.json raiding`): one rule for every player-side source that
  hurts a building (weapons, charges, fire pots, path spells, burning ground, tames): a share per source x material, x
  the path's multiplier (fire x2 on wood: Raven's "fire burns wooden walls"; lightning x1.5 metal, spore x1.5 wood, void
  x1.25, arcane x1.25 stone as data for when they ship), then offline protection as before. Only on PvP worlds and never
  your own or your clan's.
  - **Black powder** is the real 75/15/10: saltpetre 2 + charcoal 1 + sulfur 1 at the alchemy table (L3). **Saltpetre**
    (white nitre crust on a dry cave rock, pick) and **clay** (a wet clay bank, any tool) are new nodes in every cave.
  - **Fire pot** (alchemy L2: clay, sulfur, fat): thrown from the ranged slot; aiming shows its arc (glowing dots and a
    ring where it lands; it never homes); a modelled clay jar in the hand and in flight; it breaks into shards and fire,
    hurts and burns anyone in 2 m (not your clan), hits wood pieces for 150 and leaves 10 s of burning ground that burns
    wood (and hurts) as it goes.
  - **Powder charge, the petard** (workbench L3: powder 4, bronze 2, wood 2, fiber 2): use it facing a wall, door, floor
    or Hearth: a bronze petard on an oak plank sticks to that face, its slow match burns down to the touch hole over 5 s
    (sparks, glow, hiss), then a 4 m blast: wood 800, stone 600, metal 300, biome 250, Hearth 300 to the piece it's on,
    half to the others in reach; 120 to people in 4 m falling to half at the edge, unblockable, behind cover safe, the
    placer not spared, clanmates spared. Raid costs hold: wood wall 1, stone 2, metal 9, biome 12. A charge on a piece
    that breaks first drops and still goes off.
  - **Mining charge** (powder 2, clay, hide): tamped into an ore, sulfur, nitre or rock node: it bursts the lot, x3, into
    a heap on the ground.
  - **Siege ladder** (workbench L3: wood 20, rope 6, iron 1): leaned on a wall, palisade or gate up to 6 m (its foot
    1.6 m out, its iron hooks over the top). Walk into it to climb (a new predicted movement mode on the survivor's
    movement component: up and down the rails, jump to drop, a hop over the top, knocked off by a stagger). 300 HP,
    weapons chop it down; it lasts 10 minutes and falls with its wall.
  - **Code breaker** (workbench L4, needs resonant crystal: hidden until the Crystal caves ship): 60 s held still at a
    code-locked door, ringing 40 m; the owners' bell rings at the start; the lock opens for you at the end.
  - **The raid bell**: every claim totem now carries a modelled bronze bell (a real bell's profile with its sound bow,
    yoke, pin and clapper) on an iron bracket strapped round the post. A player-side hit on the claim (or a creature
    raid's warning and arrival) strikes it: it swings as a damped pendulum with the clapper lagging, the same on every
    machine, and rings (synthesised from bell partials) out to 300 m. Owners who are on get a "Claim attacked" card with
    who and how far; the map shows the claim UNDER ATTACK for a minute; owners who were away get a "While you were away"
    card (who, when, what broke) at their next login. The record (last 10 raids per claim) is in the world store.
  - **Tames in raids**: "Break that" on the whistle wheel (and a tame's own wheel): biting tames in earshot go for the
    building under your crosshair at their bite x0.5 (a fire tame's bite burns wood x2), then the next piece of the same
    owner beside it, until called off.
  - **Perks**: Siege-proof (walls you build take a quarter less from charges, saved per piece) and Silent charges (your
    charges heard at a third of the distance) are live.
- **Full-release server settings** (Raven's server-settings.md): portal break timers, artifact limits and invasion
  frequency were built by the portals and world-systems lanes; **raid group sizes** are new: `raidGroupMax` (0 = no cap,
  DR #22 "tuned for, not capped") and `raidGroupTuned` (8) in every preset, read by `FWRRaiding::RaidGroupMax/Tuned` for
  the endgame war-halls; their settings rows show once those raids exist (`raiding.warHallsLive`).
- New binaries: 8 synthesised OGGs (`Data/Audio/raid`, 235 KB; `Tools/audio/synth_raid.py`) and 8 item icons
  (`Data/UI/Icons`, 60 KB; `Tools/art/make_raid_icons.py`).

## 0.8.0: dungeon portals and artifacts

Aaron (lane build-portals-artifacts: research, requirement ledger and plan in showcase-notes cooks/build-portals-artifacts.md,
following cooks/endgame.md 2.5 / 2.6 and biome-desert 2.22). Built to compile (editor, adaptive and full unity); not
played here (Aaron and the testers test, F8). Data: `Data/portals.json`, `Data/portal_rooms/volcanic.json` and
`tundra.json`, `Data/artifacts.json`; a new land adds its kit file and flips `land` on.

- **Portals** open at random in each land (Volcanic and Frozen tundra: four slots each, Common / Uncommon / Rare / a high
  slot that's Epic, Legendary 5%), deeper ranks in deeper bands, ≥150 m from claims, shrines, villages, camps, boss
  arenas and other portals, never on the ridge's passes, on flat ground. The look: 14 obsidian shards (or 12 glacier-ice
  blades) round a turning tear in the rank's colour (bone white, green, blue, violet, flame orange) on a cracked plinth
  set into the ground, a light pillar over it (60 m; a Legendary's 300 m, seen across the land), embers or snow drawn into
  it, a hum by rank. A new Legendary is told to everyone.
- **Breaking** on real days (1 / 3 / 6 / 10 / 18, times the new **Portal break timers** setting: half / normal / double /
  never): cracking at half (the pillar flickers, cracks glow, a pack of its creatures steps out every 30 game min),
  spilling at four fifths (every 15 min, and a 3,000 HP Warden of the Fold at the mouth), then the boss **walks out**, the
  portal closes, and the boss roams 400 m round the spot, holding that rank of that land shut until it's killed (its roll
  and shard to everyone who did 10%). A run inside holds the clock; winning it ends the break.
- **The card** (E at a portal): rank, land, state and time left, the modifiers before you go in, the owner of a key
  portal, who'll come; Enter / Back. Everyone within 10 m gets a 5 s Come / Stay card; others can follow until the boss
  door seals. Up to 8 runs at once (the new **Portal runs** setting).
- **The fold**: one of the land's handmade graphs (4 a rank) filled with its handmade rooms (33 Volcanic: the Smiths'
  forge halls; 32 Tundra: the Rime-folk's Blue Below) in a closed bay high over the sea east of the island (Valheim's
  way): coursed basalt ashlar or glacier-ice walls with door sockets and frames, flagstone floors, beamed ceilings,
  corridors, and each room's pillars, ledges with steps, lava runnels (they burn), hanging crucibles, anvils, kilns, racks,
  statues of smiths or inuksuit, bones, icicles, black-water pits with thick and thin ice, and lamps (iron cages of coals;
  seal-oil lamps in ice niches). The entry stone is the run-back and the way out. A fight's or a trial's door stays shut
  until the room is won and then slides up into its lintel; the boss door drops behind the first one through. Inside
  it's the land's music, the cave's quiet, no weather; the map draws only the rooms you've walked into.
- **Modifiers** (0 / 1 / 1-2 / 2 / 3 by rank, +25% loot each): No healing, Double damage, Darkness, Iron hide, Frenzy,
  Venomous, Brittle gear, No tames, Bloodied, Swarming.
- **Traps** (each tells ≥0.9 s ahead, can kill, hurts creatures too, has an answer): pulse grates over lava channels
  (1.2 s red glow and hiss; plug one with a loose anvil block), slag chutes (a bell 1 s before; cut the rope to pour it
  early), icicles (a crack and a growing shadow; any blow or flame drops them early), thin ice over black water (a creak
  and white cracks; walk the dark blue).
- **Trials**: quench the blade (the lintel's temper colour picks the trough: straw oil, purple water, blue brine), the
  bellows rhythm (pump in the order the hammer automaton strikes), the sun's braziers (light dawn to dusk, east to west;
  fire from a torch, the fire path or the seal-oil lamp), the aurora lock (turn three ice prisms to the bands overhead).
- **Bosses** (one a rank a land, attack rows in attacks.json, numbers in tuning): Cinderfang Alpha (its mane relit at the
  runnels; frost puts it out), the Kilnmite Broodqueen (her clutches lay mites until broken), the Mould-Born (frost
  hardens it, fire feeds it; tip the hanging crucibles on it), Brannoch the Bellows-Keeper (break both chest vents: no
  breath, staggered), Böðvildr the Smith's Daughter (bait her slam onto a quench tank's rim), the Rimeclaw Alpha (ice
  plates until fire melts them), the Glacimaw Elder (erupting under the thick ice stuns it), the Frostbound Thurs (its
  ice shell until it burns or bleeds), the Rime-Witch (her freeze fails in a lit brazier's light; she snuffs them),
  Hrímgerðr (break the frost bolts on the dawn window: in the light she slows and turns toward stone).
- **Rewards**: personal chests (a vault at Legendary), the boss roll and rank shard to everyone who did 10%, upgrade
  shards, blueprints, fine or masterwork gear, artifacts at Rare 3% / Epic 8% / Legendary 15%, each boss's trophy.
- **Keys**: ten (a land's five ranks) at the alchemy table from rank shards and its signature (sulfur crystal, lichen);
  use one in its land and a portal of that rank tears open in front of you, sealed to you, your clan and your band; it
  never breaks.
- **Artifacts** (journal tab, N): three belt hooks, Weight I-V (bone, bronze, silver, blackened iron, starsteel),
  **Artifact Level** = their sum (the new **Artifact level cap** and **Artifact hooks** settings). Per AL: +7% damage
  taken from creatures, bosses and fold traps, +5% loot, +4% path XP, boss parts +1 point, dropped gear a step better
  2%, drops +1 point; Scarred boss parts from AL 5 (their effect ×1.5), Weights III-V from AL 10. The party's highest
  AL counts (clan or **band**: ask anyone in from the same tab); weird rules bind only the wearer; player blows pause it all
  30 s and safe zones pause it. Hidden third phases open when the party with most of the ledger wears AL 1+. Tying a
  charm on takes 2 s, out of a fight, never in a fold. Thirty artifacts, each one geis (no roll, half potions, light
  halved, lightning finds you, no enemy bars, rooted drinking, double knockback, block costs double, regen only moving,
  slow regen, freeze when winded, short parry, healing capped, the Feather, no block, brittle falls, loud spells, tames
  that won't fight, no run-back, no HUD, the hollow coin, never turn back, blood-price, never sunwise, the challenge, the
  Hag's cup, Hive Seed, Forge-brand, Omen of the End). Geis records pay XP once per new highest AL on a great boss, a
  Scarred part at 5, a title at 15. Fuse two of a kind (+1 Weight) or salvage for essence at the alchemy table.
- Code: `WRPortals.*`, `WRPortalFold.cpp`, `WRPortalThings.cpp`, `WRPortalBosses.cpp`, `WRArtifacts.*`, `WRUIPortals.cpp`;
  hooks in ApplyHit, the roll / guard / parry, potions, regen, light, HUD, boss move choice and loot, path XP, the map.
  Dev: `WRCmd portal dev open <land> <rank> | crack | spill | break | clear`, `WRCmd art dev give <id> <weight>`.
- Not finished: portals open only in the two lands that exist (the other ten lands' kits and 50 bosses wait); rank 3-5
  bosses borrow built rigs with their colours (their own sculpts, the Slag thrall and Rimecrawler aren't made); the new
  creatures' voices are pitched shared calls; the Rime-Witch's mirror clones, the Crown flicker and the music's "through
  stone" reverb aren't built; Connla's challenge doesn't double boss chase yet and Connla's third geis isn't wired (raid
  artifacts, no raids yet); only four artifacts can drop on a two-boss island.

## 0.8.0: world systems (shrines and fast travel, path masters and quests, villages, factions and merchants, message stones, Starfall, the Eruption and the Whiteout, invasions, day and night tables, the hidden tubes, summoning stones)

Aaron (lane build-world-systems: research, requirement ledger and plan in showcase-notes cooks/build-world-systems.md,
following cooks/fire-frost.md 3.1 / 3.3.x / 3.4.x / 3.8, world-map.md 2.7-2.9, endgame.md 2.8). Built to compile
(editor, adaptive and full unity); not played here (Aaron and the testers test, F8). Everything is `Data/world.json`
rows: a new biome adds shrines, a master and quests, a village, a caravan, events, an invasion pair and its tubes.

- **Shrines** (10: a Great Shrine in each village, four lesser per land): a hexagonal three-tier dais with steps, a
  hexagonal pillar and a riveted iron fire-bowl on three straps, 7 (9) standing stones of the land's rock with a pale
  rune line, slag cairns and sulfur crust (volcanic) or inuksuit and red / blue / yellow prayer strips (tundra). Dark:
  the runes glow (a cold silhouette at night); lit: a fire and a warm light seen across the land. A dark lesser shrine
  is guarded (its sub-zone's packs, in a ring) when you come near; clear them, then Interact to kindle (3 s, standing
  still; a blow or a step off puts it out). Kindling lights it for the world, makes it found for you, your clan and
  everyone standing with you, and pays 1,000 XP to the land's path if it's yours (else 500 to each of yours); a Great
  Shrine pays 2,000 on your first visit; a re-kindle 20%. Four game days later a lesser shrine goes dark and its guards
  come back. Saved in the world (`world_systems.json`).
- **Fast travel**: Interact at a lit shrine (the Shrine screen) or pick a found shrine on the map: travel from a lit
  shrine to any found one, not in a fight, not mounted, not to one invaders hold; a fade, then you arrive on its steps
  with your following tames within 30 m.
- **Path masters**: Sigrun Ashhand (Fire, Emberwick, at her anvil and quench trough) and Áilu the Tracker (Frost,
  Rimehold, at his hide frame), on the MetaHuman hero rig with their path marks, working on a loop (the anvil ring and
  sparks), turning to you when you come near and saying a short line (no camera grab). Talk: their task, progress,
  what it pays, Take it / Hand it in. Six quests each (bring, quench a fire weapon in water, kill while burning /
  slowed, kindle shrines, show a trophy, sneak past sleeping Gloomhowls, tame a Woolly drudge, kill the roaming mini)
  paying path XP, recipes (Cinder salve, Obsidian arrow, Spiked boots: new items) and shards. Journal **Quests** tab
  (U): each master's task and progress, standing, every shrine's state, events and invasions on.
- **Villages and factions**: Emberwick (basalt round houses, turf-and-ash roofs with glowing smoke holes) and Rimehold
  (hide lavvu, drying racks with fish) round their Great Shrines, 250 m inland of each middle camp, each a safe zone
  with door lanterns, a flagstone path and the merchant's stall. The Forgebound and the Rime-kin: standing from
  quests, kindling, trade and defence, tiers Stranger / Known / Trusted / Kin (10% / 20% off).
- **Traveling merchants**: Brannoc (volcanic) and Ivalo (tundra) with an outrider, walking their side's loop (village,
  camps, both pass mouths) at 3 m/s, an hour at each stop, placed by the world clock (there when you arrive), out only
  near players. Trade screen: barter rows by standing tier. Creatures can kill them (players can't): a tenth of the
  stock falls on the road and the caravan's back from home the next game day.
- **Message stones**: craft a Scratch-stone (by hand), use it: pick a template, a word (five lists), optionally a
  conjunction and a second part (all buttons: pad and mouse), and the words are cut into a leaning stone with a cloth
  tied round it. Read: Good heals the author 20% if they're on (told later if not), Poor; net -3 hides it; 10 each,
  the oldest crumbles.
- **Starfall** (world events setting): from dusk every ~2 real days, meteors streak across the whole sky for 5 min,
  then 3-5 fall (a fire-trailing rock, a glow where it lands, the roar) on midland / highland ground away from claims,
  camps, shrines, villages and arenas, each a 20 m crater with thrown rock and scorch round a star holding star iron
  6-10 (a gem 25%); its glow draws a midland pack after 2 game hours; it weathers away after a game day.
- **The Eruption** (biome events setting, volcanic): 5 min of tremors and a warning, then the plume over the crater,
  the `eruption` weather (80 m sight, ash), and from minute 10 to 50 lava bombs at everyone outdoors within 1.2 km: the
  launch boom, a glowing rock on a ballistic arc (never homes), an orange glow where it lands for the last 0.9 s, 70 +
  burn 50 unblockable through ApplyHit; a roof takes it (60 to the piece); never near camps or villages. Bomb cores to
  take (sulfur, iron ore, obsidian 20%); sulfur gathers x3; the Kiln Roads' Sealed Vault opens for the day.
- **The Whiteout** (tundra): the `whiteout` weather (25 m sight, glacier gusts, drifts), the night table runs by day
  (Gloomhowls out), then an aurora night with lichen x3.
- **Invasions** (invasions setting: off / rare / normal / frequent per pair per week): a 5 min warning card to the
  defending land, then 8-14 of the other land (by day or night table) and its roaming mini (Old Tusker / Cinderhorn
  leaves its loop) come out at the far mouth of a pass, march through it and on to the nearest claim (they break it as
  raiders do) or lesser shrine (they hold it: dark, travel shut) for 30 min. The tracker shows how many are left.
  Beaten: everyone who did 10% of their health gets 2,000 path XP, ember and frost essence and standing.
- **Day and night tables**: `spawn_regions.json night` per region (fire-frost 3.3.7 / 3.4.7): a night-only kind lies
  up by day, a day-only kind at night (diurnal herds still sleep in the open), new packs roll from the hour's table.
- **Hidden sub-biomes**: the Kiln Roads (volcanic) and the Blue Below (tundra), built as rock-roofed tubes along their
  route (walls of boulders sunk 3 m, roof slabs, skylights with an ash / snow heap under them, glowing crust seams or
  meltwater ice, icicles, lights every 25 m) with the sculpted cave shells as rooms opening off them: Kilnmites,
  Scorchwings, Rimeshells, iron nodes, stone coffers with lore and loot (refill every 4 game days) and the Sealed Vault
  behind a banded basalt slab that sinks when an eruption shakes it loose.
- **Summoning stones**: an altar stone with the boss's sigil glowing in its element, ringed by slag cairns or inuksuit,
  beside each major's shrine-stone and at each mini's lair. Effigies (8, alchemy table) are learned on your first loot
  from that boss; offering one raises a dead boss now (the stone flares, the call heard far off), and only the
  summoner's party (clan and whoever stood with them) can hurt it.
- Settings: World events / Biome events / Invasions (off / rare / normal / frequent) on the world settings screen and in
  every preset. Dev: `WRCmd world dev event eruption|whiteout|starfall | invasion 0|1 | meteor | found | shrine <id>
  lit|dark | quest <master> <n> | caravan`.
- Data: `Data/world.json` (new), weather.json (`eruption`, `whiteout`, chance 0: events only), spawn_regions.json
  (`night`), items.json (12), recipes.json (12, `blueprint`-gated), server_presets.json, fx.json (12 rows),
  Audio/sounds.json (18 rows, reused CC0 recordings). Icons: 12 PNGs in Data/UI/Icons (82 KB,
  `Tools/art/make_world_icons.py`). New code: `WRWorldSystems.*`, `WRWorldSites.cpp`, `WRWorldNpc.cpp`, `WRUIWorld.cpp`.
- Not finished: masters speak in text (no voice recordings) and Sigrun swings the chop clip with empty hands; merchants
  have no pack beasts; the tubes are boulder corridors on the island's ground (the routes cross terrain nobody has
  looked at yet), without the Flooded Tube's sinking crust, Hekla's Mouth, the moulin drop or the frozen waterfall; the
  eruption's river rise and spill channels, Magmaw / Scorchwing boosts and the event music layer aren't built; invaders
  leave no slick ice or melted snow; the Dimming and the Migration aren't built.

## 0.8.0: taming (levels, bond and role trees, saddles and barding, ground / pack / swimming / flying mounts, the Floeback, breeding, eggs and the incubator, babies and imprinting, mutations)

Aaron (lane build-taming: FULL-GAME 6.5; research, requirement ledger and plan in showcase-notes cooks/build-taming.md,
numbers from cooks/survival-crafting.md 2.19-2.21). Built to compile (editor); not played here (Aaron and the testers
test, F8).

- **Creature levels**: every wild creature has a level by its band (lowland 1-10, midland 11-20, highland 21-30), each a
  point in one of six stats (health, stamina, damage, carry, speed, torpor); a stat's multiplier is held to +-10% for
  wild ones so combat tuning holds. Labels show it ("Cinderfang · Lv 14"). 1% of wild spawns are mutants (2% near
  Rare finder).
- **Bond levels 1-20** from the tame's own work: 1 XP per 10 damage it deals (half from the saddle), kill XP for kills
  it helped with (20 / 40 / 80 / 300 by tier), 1 per 50 m ridden, 1 per 100 m hauled loaded, 3 per ore dug or place
  sensed, 1 per 5 min lighting your dark, 2 per pen product; level n costs 100 + 40n, each +2% every stat and a skill
  point; your Taming skill gets 20 a level. A gold ring and its call when it levels.
- **Role trees** (`Data/tame_trees.json`): Fighter, Mount, Hauler, Utility, Farm, four skills in a line then one of two
  capstones, 20 points; every node works: Hardened, Bite force, Pack tactics, Guardian (takes 30% of blows on you
  through ApplyHit), Berserk, Stalwart; Sure-footed, Stride, Charge (sprint into an enemy: a 0.4 s lowered head, then 40
  and a knock), Steady seat, Warhorse, Courser; Broad back, Packing, Steady, Forager (what your bag can't take goes in
  its packs), Caravan, Bulwark; Keen sense, Tireless, Bright, Lucky find (gems), Seeker (calls finds to your clan),
  Lodestar (+15% gathering near it); Content, Bountiful, Fertile, Calm herd, Prize stock, Prolific (twins).
- **The Aurora fox senses** for you now: every minute it names the nearest cave or egg nest within 80 m and where.
- **Saddles and barding**: hide, bronze-fitted, iron and steel saddles (10-40% less damage to the mount; bareback you
  can't fight from its back and it takes 25% more), the pack saddle (+10 packs), iron and steel barding (20 / 30%,
  5% slower), Forgeplate barding (carries it across lava) and Rimeguard barding (full grip on ice); the other ten lands'
  barding is in data, hidden with its land. Quality rolls like armour; Saddle master and Creature armorer perks live.
  All modelled in code from their real parts on each creature's back: blanket, seat between pommel and cantle, skirts,
  girth round the belly, stirrups, breast collar, the tier's metal and rivets; the pack saddle's sawbuck, panniers,
  bedroll, lash ropes and breeching; barding's chest plate, flank plates, neck lames and face plate.
- **Mounts**: ground mounts gallop on their own stamina (Sprint, 200 stamina, shown on the HUD); haulers are pack
  mounts with packs by weight (Basaltback 300 kg, Woolly drudge 280 kg; slow past three quarters loaded), moved in the
  tame card; swimming mounts carry you over water; flying mounts take off (Jump), climb (hold Jump), dive (Dodge),
  glide down when out of wing stamina, 400 m ceiling, won't fly near a boss arena.
- **The Floeback** (tundra shore, offer it tundra fish, easy): a 3.2 m harp-seal build with a crust of sea ice on its
  back where you sit, silver-grey dappled coat, dark harp and muzzle, big dark eyes, whiskers, clawed fore flippers and
  fanned hind flippers, built and moved in code (a side-to-side stroke in water, a gallumph on land, breathing and
  looking about when still, a jerk when hit, rolling onto its side in death). It spawns only on the tundra's shore
  ground and slips into the sea when threatened. Rides through the water at 900, 250 on land.
- **Breeding**: tames have a sex; two of a kind (yours or your clan's), mating on, fed and within 10 m fill a mating
  bar over 2 min (they walk together, hearts and calls); she rests 4 h. Egg layers lay a fertilised egg in a straw
  scrape at her feet (E takes it); the rest carry young (30 min / 2 h / 6 h by difficulty, x the server's maturation:
  playtest 10x) and give birth beside her. Each stat comes from one parent (55% the higher); 3 mutation rolls at 2.5%
  (Breeder x1.5) add 2 points and a visible morph (pale, dark, bands, a glow line along the back), 20 per line at most.
- **The incubator** (Hearth 3: stone, iron, linen): a clay firebox with a stone-arched mouth, an iron grate, a straw
  tray and a brass-banded wicker hood; the egg sits in the straw and the firebox glows while it burns the egg's fuel
  (charcoal or sulfur for fire eggs, ice blocks for frost, wood for the rest). Out of fuel the egg waits. Stolen eggs
  go in too. Its screen shows the egg, the fire and your bag.
- **Babies** grow from 10% to full over 2 / 8 / 24 h (x maturation), weaker while small; every eighth of the way they
  ask for care (a bubble over them, the HUD card, a notice): feed a named food, walk 50 m beside you, or a cuddle.
  Each answered +12.5% imprint; the imprinter riding or fighting beside it gets up to +20% to its damage, toughness,
  speed and carry. Babies can't be ridden, mate or wear tack.
- **Hunger**: tames eat their food from their packs or a pen's trough within 20 m (or by hand from the card); starving
  for 30 min they waste away. Nothing ticks with no player near.
- **Element**: tames keep their own: their bites carry their element's build-up, barding passes stack with their own.
- **The tame card** (the tame wheel's new Tend wedge, mouse and pad): level, bond, the six stats with mutations and
  morphs, hunger and feeding, the role tree with Learn, saddle and barding (click to fit from your bag or take off),
  mating, pregnancy, growth, imprint and the care button, a hauler's packs beside your bag.
- Everything saves: genes, bond, tree, tack, packs, growth, care, pregnancy (and her young's genes), laid eggs, eggs in
  incubators. Dev: `WRTameDev now | bond N | grow X | care | mate | hatch`.
- Data: `Data/tame_trees.json` (new), creatures.json (Floeback, Windmane, birth / seat / back / carry / mountKind /
  habitat / procBody), items.json (5 saddles, 14 barding, 9 fertilised eggs, rope), recipes.json, pieces.json
  (incubator), spawn_regions.json, server_presets.json (maturationMultiplier), lifeskills.json (4 perks live),
  tuning.json `tame`, fx.json and Audio/sounds.json rows (reused CC0 recordings). Assets: `Content/Creatures/
  M_TameMorph.uasset` (31 KB), 29 icons in Data/UI/Icons (284 KB). New code: `WRTaming.*`, `WRTameLook.cpp`,
  `WRSealBody.*`, `WRUITameCard.cpp`, `WRUIIncubator.cpp`.
- Not finished: the Windmane never spawns (Sky islands not on the map) and has only a stand-in body for testing; ten
  lands' barding passes wait for their hazards; the Floeback is code-modelled, not sculpted; no courtship or cuddle
  clips (they walk to each other and face, the hero plays its pick-up); saddle fits per species are first estimates;
  stable, necro raising, revive, Soulbond and tame names aren't built.

## 0.8.0: building (metal, the 12 biome sets, beams and posts, structural integrity, comfort decor, powered turrets)

Aaron (lane build-building: FULL-GAME 6.4; research, requirement ledger and plan in showcase-notes
cooks/build-building.md, following cooks/survival-crafting.md 2.2 / 2.17 / 2.18). Built to compile (editor and full
unity); not played here (Aaron and the testers test, F8).

- **Metal tier** (Hearth 4, span 8): the 12 shapes (foundation, wall, half wall, upper wall, doorway, door with a code
  lock, window, floor, stairs, roof, gable, pillar) at wall 2,500 / foundation 3,500 / door 2,800 HP, a wall costs 8
  steel plate + 10 stone, upkeep 0.1 steel plate a piece an hour. Riveted brushed-steel panels on a dark core over a
  45 cm stone footing, H-section corner posts, a steel mid-rail and top channel, riveted deck plates, standing-seam
  roofs, steel stairs with grip ribs, a strapped steel door.
- **The 12 biome building sets** (Hearth 5, span 8, wall 3,000 / foundation 4,200 / door 3,200, 20 biome blocks a
  wall, upkeep 0.1 block): Basalt hall (hexagonal basalt columns under an obsidian lintel, ember-glass windows, causeway
  hex pavers), Crag hold (granite with slate bands, verdigris copper flashing, storm shutters), Sun court (sandstone
  ashlar, round arches of voussoirs, a sunstone inlay band, barrel tiles), Heartwood lodge (a braced heartwood frame
  with amber in its notches, boards infill, moss on the shingles), Cloud spire (white ashlar, blue tile bands, arches
  with a levistone keystone hovering over them), Geode sanctum (dark stone with violet crystal druses, faceted crystal
  windows, pillars with a glowing core), Rime lodge (pine logs crossing at saddle-notched corners on a stone sill,
  carved prows on the gables, packed snow on the roof), Stilt house (mangrove stilts, woven reed walls, lacquered bands
  and bone pegs, thick thatch), Coral keep (coral-rag with coral sprigs, porthole windows of sea-glass, shell scallop
  roofs), Mourning chapel (grey ashlar with buttresses, pointed arches, stained glass in bruise colours, iron cresting),
  Mycelium den (quilted mycelium felt between root stems, shelf-fungus floors, a fungal cap roof with glowing gills),
  Hollow bastion (grey stone with voidglass slabs rimmed in violet). **Biome blocks**: workbench L5, 4 stone + the
  land's signature resource + a steel plate -> 4. One material, `M_BuildTinted`, draws all of them.
- **Each set's 6 furnishings and its rug** (72 + 12, modelled at furniture sizes in the set's colours: thrones,
  benches, tables, lamps, baths, beds, hammocks, racks, chimes, bells, drums, harps, a fountain, an aquarium, a star
  globe...), comfort group "biome set" 2 (the rug floor 2). A blueprint per set (`bp_<set>_decor`) teaches all seven and
  drops from the land's major boss (Vulkarn, Skaldrith on the island); the card says who drops it until you know it.
- **Freeform beams, posts and braces** in every tier (wood, stone, metal, each set): a 2 m and 4 m beam, a 3 m post, a
  45-degree brace, a new "Beams & posts" tab. The start goes where you aim (on a wall a beam runs out toward you, on a
  floor along your look; a post aimed under a floor props it), with snap on it takes another beam's end, a beam slopes
  with your look in 15-degree steps (5 on the fine grid). **Integrity**: Raven's span rule kept; a beam or post costs 1
  span step per 2 m it reaches out (a post standing up bears like a pillar), passes support to what rests on it, and a
  brace from a wall to a pillar or post lets that wall reach one more. **Stability colours** while the build bar is open
  (blue on the ground, green, yellow, orange, red at the last step) on every structure piece within 25 m, and on the
  ghost. **Collapse**: what loses its support falls as 4 to 8 rubble chunks of its own material with dust and a crack,
  a falling chunk deals 50 to whoever it lands on (ApplyHit), then they sink away (`AWRRubble`).
- **Comfort**: every decor piece of the comfort table now exists (bench, carved throne, long table, fur bed, tapestry,
  fireplace, candelabrum, standing lantern, crystal lamp, sunstone lamp, potted plant, flowering pot, wooden tub, hot
  spring bath on a vent, hand drum, lyre, mirror), their lamps light their rooms (`lights.decor_lamp`); the **Hearth
  offering** (a cooked meal left on a new Hearth in its first day: +2 at every bed in its claim, saved); the
  **Decorator** perk (+3, cap 23).
- **Powered turrets**: the **bolt turret** (Hearth 4, 6 P) is a springald on a slewing ring: the drive shaft joins at
  the back, a worm turns the ring, a spindle and cross shaft run a chain to the windlass that spans the steel bow; it
  finds hostile wild creatures within 30 m (on PvP servers, players not of your clan inside your claim), turns onto
  them, shows a red aim line for 0.9 s (following slowly, still for the last 0.3) and looses a crossbow bolt straight
  at 4,000 cm/s, 45 damage, every 1.5 s at full power (slower short of power). The **element turret** (Hearth 5, 8 P):
  ember essence throws a 6 m cone of fire (30 + burn 20), frost essence a slowing frost bolt, 50 shots an essence; the
  other paths' essences are rows waiting for their items. Machine screen: their state and shots left; Turret tech
  (+20%) live. They never move, chase or hurt what only stands near them.
- **Rules**: no base piece in a cave (lights, drills, dark crops and greenhouse lights still go underground); weapons
  and tools barely mark walls (wood a tenth, stone a fiftieth, metal and biome nothing: `materialDamage`). Metal and
  biome pieces give 12 Building XP; Master builder (a quarter off metal and biome pieces) and Ancient wood (a felled tree
  now and then gives its land's block) are live. The claim screen and totem take every upkeep material.
- Data: `Data/building_sets.json` (new), pieces.json, items.json (12 blocks, 12 blueprints), recipes.json, gear.json,
  machines.json (turret rows and ammo), lifeskills.json, tuning.json, fx.json, sounds.json (reused CC0 recordings).
  Assets: `Content/Building/M_BuildTinted.uasset`, `M_BuildOverlay.uasset` (47 KB). New code: `WRBuildSets.*`,
  `WRBuildIntegrity.*`, `WRBuildLookKit.h`, `WRBuildLookSets.cpp`, `WRBuildLookDecor.cpp`, `WRTurret.*`.
- Not finished: tundra hot springs aren't on the map (the bath goes by lava); ten sets and their decor wait for their
  lands; ten element-turret essences wait for their paths' items; turrets reuse the crossbow and spell sounds.

## 0.8.0: machinery and power (water wheels, windmills, turbines, shafts, conveyors, sorting, drills, the 12 biome machines)

Aaron (lane build-machinery: FULL-GAME 6.3 machinery; research, requirement ledger and plan in showcase-notes
cooks/build-machinery.md, following cooks/survival-crafting.md 2.15 / 2.17 / 2.23 / 2.25). Built to compile (editor);
not played here (Aaron and the testers test, F8).

- **Power is rotation you can see** (`WRMachine.h/.cpp`, `Data/machines.json`). Sources end in a turning output stub,
  machines take one; pieces whose stubs meet (50 cm) share a **network**. A network runs at supply / load: short of
  power, every machine on it slows by that share and its shafts, gears and belts visibly turn slower (Factorio's rule,
  the spec's). Load counts machines switched on with work (an idle smelter draws nothing). Networks run only while a
  player is within 250 m; asleep, they hold where they were. Placing a **drive shaft**, **gearbox** or **conveyor**
  snaps its end onto the nearest stub in line, and its trestle legs reach the ground. A shaft whose end runs into a
  **station** (forge, armorer, alchemy table, workbench, oven, smokehouse...) powers it: a bronze pulley and a leather
  belt drive it, it draws 5 P while it has an order and runs x1.5 (its order under way is retimed as the power changes:
  `AWRStation::AppliedBoost`).
- **Sources**: the **water wheel** (Hearth 2: an undershot wheel 4 m across set 3 m out from a bank into the surf line,
  axle into a stone-pier headstock, outer bearing post in the water; 10 P x the water's run, pulsing with the swell),
  the **windmill** (Hearth 3: an octagonal smock mill whose boat cap turns into the wind on its curb while the fantail
  spins, four common sails of cloth on lattices; 6 P x a gusting wind, x2 in a storm, x1.5 on the storm peaks and sky
  islands; blocked by anything as tall within 10 m), the **geothermal turbine** (Hearth 4: a steam bore within 6 m of
  lava into a riveted drum, flywheel and stack; 25 P), and the soul engine, storm coil (60 P in a thunderstorm, a
  stormglass battery 2 h at 20 P), sun mirror array (six mirrors that follow the sun onto a boiler, 20 P by day, a
  sunstone battery 4 h at 10 P) and tide mill (20 P to 30 at high tide) for their lands.
- **Machines** (Hearth 3-4): **sawmill** (a sash saw on a crank and pitman rod: 10 wood -> 15 **planks**, and planks
  pay for wood in every build cost, one for one, planks first), **grinder** (millstones in a hurst frame driven through
  a crown wheel and stone nut at 4x: grain -> **flour**, **bone** -> 2 **bone meal**, 2 stone -> **stone dust**), **loom**
  (heddles and batten on a cam shaft: 8 fiber -> 3 linen, half again the bench's), **smelter** (a shaft furnace blown
  by cam-pressed bellows: every ingot recipe by itself, 6 s each), **irrigation pump** (a crank rocks a beam that works a
  piston in a barrel: within 40 m of water its trough is a channel source), **conveyor** (2 m: a stack every 2 s, items
  ride on the leather belt and cleats run round the drums; jams stop it), **sorting chest** (20 slots: sends each stack
  to a chest within 20 m that already holds that item, its bronze chute turning to it), **coil lamp** (light without
  fuel at night), **drill** (a cam-lifted stamp over an ore vein: 1 ore a minute into its 40-slot hopper; the vein never
  runs out while drilled; emptying it gives Mining XP), **greenhouse lights** (a walled room lit by them is a greenhouse
  with no glass, at night or underground).
- **Production chains**: machines joined by belts, 4 machines long (Chief engineer 6); a belt won't feed a 5th and says
  so. Reference chain: drill -> belt -> smelter -> belt -> sorting chest.
- **The 12 biome machines** (Hearth 5): **lava forge** (volcanic, over lava: every forge recipe x2 and steel from 2 iron
  with no charcoal), **cold store** (any land: every chest under the same roof within 8 m keeps food x0.05; free in the
  tundra, 6 P elsewhere), storm coil, sun mirror array, grove press (compost and now and then a rare seed), updraft lift
  (two linked lifts within 120 m; one levistone platform rides the guide cable between them in 10 s, eased, with riders
  standing on it on every machine), resonance pylon (joins every line within 40 m), blood still (bloodmoss -> slime in
  bog water), tide mill, soul engine, mycelium vat (mushrooms in the dark, fed compost) and rift chest (60 slots shared
  by every rift chest of your clan). The lava forge and cold store are live on the island; the other ten are built and
  stay hidden with their land (`biome` / new `liveWith` in pieces.json).
- **Wear and repair**: a running machine loses 2% of its health an hour (never all of it); at a quarter it runs at half
  speed ("Worn"). Repair on its screen costs half its build cost scaled by what's missing.
- **The machine screen** (`WRUIMachine.cpp`, E on any machine; mouse and pad): its state in a word and why, the power
  line (made, drawn, a % bar, sources and machines on it, this one's share and the factor behind it), what it's making
  and how far, a battery's charge or the soulstone burning, its switches (on / off, overclock, repair, link / send for
  lifts), its slots (click to take) and your bag (click to put in what it takes). The HUD prompt names its state too.
  `-oldui` gets a text panel with the same commands.
- **Engineering**: XP for placing a machine (30), every 5 min each of yours runs (1, up to 10 machines at once),
  repairing one (10) and casting **gears** (forge 2: 2 bronze + 1 wood, 15); every level +0.3% machine speed (was 0.5%
  on stations only: the spec's number, survival-crafting 2.23). Perks now live: Efficient power (-20% draw), Long lines
  (the 6 m shaft and 6 m belt), Overclock (also: set a machine to x1.5 at x2 power), Self-repair (also: your machines
  don't wear), Chief engineer (also: chains 6 long), Tinkerer (machines too). Turret tech and Siege engineer stay hidden.
- **Sound** (`Data/Audio/machine/`, `Tools/audio/build_machine_audio.py`, CC0 recordings in Docs/CREDITS.md): a loop
  per machine that follows its speed (fades in on spin-up, out on run-down) over 30 m, the stamp's knock on each blow,
  the sorting chute's ratchet, a line starting and stopping. Beasts now drop **bone**; flour cooks as grain; stone dust
  fertilises a plot like compost. Icons: `Tools/art/make_machine_icons.py`.
- Commands: `mon`, `moverclock`, `mput`, `mtake`, `mtakeall`, `mrepair`, `mlink`, `msend` (each with the machine's
  x y z). New files: `WRMachine.*`, `WRMachineTypes.h`, `WRMachineLook.*`, `WRUIMachine.cpp`, `Data/machines.json`.
- Not finished: the island has no rivers or steam vents, so water wheels run in the surf line and turbines by lava only
  (rivers and vents join `FWRMachines::FlowAt` / `LavaNear` when the map has them); turrets and siege weapons (the
  other two engineering perks) aren't built; ten biome machines wait for their lands.

## 0.8.0: crafting (steel and starsteel, the four armour slots and 12 biome sets, rings, talismans, runes, salvage, blueprints)

Aaron (lane build-crafting: FULL-GAME 6.3; research, requirement ledger and plan in showcase-notes
cooks/build-crafting.md, following cooks/survival-crafting.md 2.13 / 2.14 and hero.md 2.5). Built to compile (editor);
not played here (Aaron and the testers test, F8).

- **Steel (Hearth 4) and starsteel (Hearth 5)**: a **charcoal kiln** (Hearth 2 station: a domed stone kiln with an
  arched fire mouth, vent holes round the crown, a chimney stub, split logs stacked to feed it and a heap of lump
  charcoal; 10 wood -> 4 charcoal, 2 min), **steel ingot** (2 iron + 2 charcoal) and **steel plate** at a tier 4 forge,
  **star iron** (a black-blue, silver-flecked meteoric vein in the deepest chamber of the two highland caves, above
  `caves.starIronMinZ`; smelted 2 ore -> 1), **core shards** (a spare major boss core broken at a tier 5 forge -> 10; a
  core fed to a Hearth is never touched) and **starsteel ingot** (2 steel + star iron + a core shard). Steel and
  starsteel in every weapon class (sword, dagger, spear, greatsword, great hammer, scythe: x2.2 / x2.8, `weapon.metal`);
  starsteel blades are modelled blue-black. Upgrades go to +8 / +10 at those tiers (Hearth x 2, as before).
- **Four armour slots**: Head, Chest, Hands, Legs, plus one **Talisman** and two **Rings**. Hide, copper, bronze and
  iron are now four pieces each (15 / 40 / 15 / 30 of the old armour, poise and weight; each piece keeps the old
  durability). Every worn piece wears on each blow (Valheim). Armour, poise, resists, equip load and carry weight sum the
  pieces; a broken piece gives nothing. **Old saves migrate**: the old armour is the chest piece and the matching hood,
  bracers and leggings are made at its quality, roll and infusion and put on. The hero shows **each slot's own piece**
  (mixed sets look mixed; hair hides by the head piece; the Ascendant crest needs an Ascendant helm). The inventory's
  doll: weapon, ranged and talisman by the figure, the four armour pieces in a row under it with the sets' lines, then
  the two rings and the light (it scrolls on short screens).
- **The 12 biome sets** (steel, armorer 4) and their **Ascendant** versions (starsteel, armorer 5, the starsteel inlay):
  bonuses at 2 and 4 worn pieces (`Data/gear.json sets`; Set crafter counts one more piece, now live). Live on the
  island: **Forgeplate** (steel plate, sulfur, obsidian, Magmaw hide): burn builds up half as fast; four pieces walk
  lava unhurt and Heat fills 15% faster. **Rimeguard** (steel plate, lichen, Rimeclaw spines, wool): frostbite half and
  blizzards don't wear you down; four pieces grip slick ice and Chill fills 15% faster. New drops: Magmaw hide, Rimeclaw
  spines, obsidian (Basaltback, the Obsidian Warden). Weather counters now name sets and pieces (`weather.json
  counters.sets`), and a hazard item counts worn as well as carried. The other 10 sets, their materials and bonuses are
  in data and hidden until their land is live.
- **Rings** (forge, at the metal's tier): a band of copper to starsteel set with a ruby, topaz or onyx: 60% of the
  gem's socket value, +10% a metal tier above copper; two ring slots, two of the same ring count once.
- **Talismans** (armorer 2): a mini-boss trophy + 2 of its land's signature resource. On the island: Obsidian heart (+10
  poise while you guard), Wisp crown (your spells build 5% more burn), Cinder horn (attacks out of a sprint +15%
  stance), Troll marrow (8 s unhurt: heal 0.5 HP a second), Stalker fang (a blizzard doesn't close in on your sight).
  Cinderhorn and Old Tusker now drop their trophies every kill like the other minis. All 40 talismans and the three
  hazard charms are in data; gear stats named like a life-skill stat (woodYield, swimSpeed, blockStamina, hungerDrain...)
  add to it through `UWRLifeSkillsComponent::StatFor`; corruption rate reads gear too.
- **Runes** (alchemy 3: resonant crystal + a land's material; hidden until the Crystal caves): sit in a weapon socket,
  one of each to a weapon. Thirst (lifesteal 3%), Haste (buildup +15%), the Anvil (stance +10%), the Tide (+3 stamina a
  hit), Thorns (melee attackers take 10% back), the Grave (kills +5 path resource), Clear Sight (crits +10%), Hollowing
  (ignore 10% armour): all wired in `ApplyHit`.
- **Salvage** (Crafting tab -> Salvage): any piece of gear in the bag at its station (weapons and rings at a forge,
  armour and talismans at an armorer, tools and bows where they're made): 40% of its metal and main material (+10% a
  quality step above crude), a quarter of the upgrade shards spent; its infusion and every socketed extra are listed in
  crimson before you confirm and destroyed. What the bag can't hold waits in the station's tray. +5 XP.
- **Removing extras** (Repair -> "Remove: Ruby" at a forge): frees the socket and destroys the extra; **Careful hands**
  (smithing perk, now live) saves it half the time.
- **Blueprints**: an item; right-click to read it and its recipe is yours for good (saved with you; the Crafting tab's
  **Blueprints** category is your known list). Already known: keep it for a clan mate. A major boss's first kill per
  survivor always drops one of its blueprints, later kills 20% (`gear.json blueprints`); no room in the bag, it waits in
  a bag only you can open. Vulkarn's **Cinderbrand** (great hammer, always fire, a stagger sends out the lava ring) and
  Skaldrith's **Rimefang** (spear, always frost, a blocked blow can freeze its maker): steel, forge 4. Portal odds by
  rank are in data (`FWRBlueprints::PortalDrop`) for the portals.
- New: `WRGear.h/.cpp` (`FWRGear`, `FWRBlueprints`, `AWRStation::Salvage / RemoveExtra`), `Data/gear.json`,
  `Tools/art/make_gear_icons.py` (260 icons). Commands: `salvage <bag slot>`, `unsocket <socket>`, `equipto <bag slot>
  <slot>`; testing: `WRHearthLevel <1-5>` sets the nearest Hearth's tech level.
- Not finished: steel and starsteel need 4 and 6 different major bosses' cores, and the island has 2 (testers use
  `WRHearthLevel`); boss weapons have the class's moveset, not their own (combat lane); each boss's set-decor blueprint
  waits for the biome building sets; the Old Tusker talisman waits for hauler tames that carry loads (its recipe is
  hidden); portals don't exist yet, so nothing calls `PortalDrop`; the other lands' set bonuses and talismans whose
  systems don't exist yet (glide, fall damage, rifts, ward fields...) are hidden with their land and read by nothing yet.

## 0.8.0: farming and food (biome crops, water, greenhouses, pens, hives, fishing in every land, the kitchen, spoilage)

Aaron (lane build-farming: FULL-GAME 6.2; research, requirement ledger and plan in showcase-notes cooks/build-farming.md,
following cooks/survival-crafting.md 2.7-2.11 and 2.23). Built to compile (editor); not played here (Aaron and the
testers test, F8).

- **Biome crops** (`Data/farming.json`): 24 crops, a common (20 min) and a rare (2 h) for each of the 12 lands, plus the
  old berry plot. A crop grows in its own land only (the plot says "wrong ground: grows in the frozen tundra"), in the
  plot types it takes, and by its needs: daylight (open sky or a glass roof), dark (a cave, or a roofed room with no
  windows: Yorkshire's forcing sheds), wind (300 m up or the storm peaks), withered ground. On the island today: **Fire
  pepper** and **Ember grape** (volcanic), **Snow turnip** and **Roseroot** (tundra); the rest come alive with their
  land (`tuning world.liveBiomes`). A plot takes **9 seeds** and grows **9 plants**, modelled in code per crop form
  (chilli bush, vine on a chestnut stake, root rosette, grain tufts, flowering herb, cactus pads, young palm, orchard
  sapling, low berry, melon runner, forced stalks, mushrooms, kelp ribbons) through **four stages**: seed leaves, leaf,
  flower, fruit colouring in from green and glossy when ripe. E harvests all nine: yield and seeds back from the data,
  +50 XP the first time you harvest each crop. Seeds come from the land's shrubs (fire pepper 30% / ember grape 6% a
  blow on volcanic shrubs; snow turnip / roseroot on tundra ones).
- **Ash pit** (volcanic slopes only; stone 20): La Geria's vine pit: a round bed of black ash ringed in basalt behind a
  crescent of stacked stone. Ember grapes grow only here. Paddies, kelp lines and log beds are built for the swamp, the
  reefs and the fungal caverns and stay hidden until those lands exist.
- **Water** (no watering can): a plot within 8 m of the sea, a **well** (Hearth 2: a round stone curb, windlass, rope and
  bucket, water in the shaft) or a running **irrigation channel** (Hearth 3: 4 m stone troughs laid end to end from the
  sea's edge or a well; water shows in them when fed and never runs uphill) grows in x0.67 the time; rain on an open plot
  counts while it falls (`weather.json watersCrops`). Wet soil darkens. Ashfall still stops outdoor plots (moved here).
- **Greenhouses** (Hearth 4: glass walls on a stone knee wall with timber mullions, glass roofs on rafters): a plot under
  a glass roof walled in on 80% of its sides grows any land's crop at full speed. Shown with "Needs a Hearth of level 4"
  until steel lands.
- **Fertiliser**: E on a growing plot with compost uses one (+25% at harvest, +3 XP); a mulch ring shows.
- **Farming perks all live**: Green fingers +25%, Seed keeper +50%, Grafting (other lands' crops at half yield), Rare
  seeds 3%, Water wise x0.5 time, Companion planting x0.9 near a different crop, Golden crop 2% (a dish with it fills
  half as much again), Endless field.
- **Animal pens** (`farming.json animals`, 17 farm animals in data, Pumicehog and Snowpuff on the island): up to 4
  animals (Large pens +2), a **feed trough** (a hollowed log on trestles) filled with E from what they eat (pigs: any crop,
  berries, spoiled food; Snowpuffs: snow turnips, lichen, seeds, berries), each product on its own clock eating one feed
  (Pumicehog: animal fat 10 min; Snowpuff: eggs 10 min, feathers 20 min), nothing when the trough is empty ("hungry").
  Products wait on the **shelf by the gate**: eggs in a straw nest box, bundles of feathers, a crock of fat. Two of a kind
  with feed to spare raise a **young** every hour (half size, grown in 30 min, +10 XP). Husbandry perks live: Gentle hand,
  Large pens, Shearer, Selective breeding, Content herd, Prize stock (an ember truffle from a pig, eiderdown from a
  Snowpuff). Animal fat makes tallow.
- **Beehive** (straw skep on a stand under a shingled hood; honey 15 min, wax 30 min, crops within 20 m x0.85 time, no
  feed while crops are near): built and waiting for the Hiveback (Ancient forest); hidden until then, with Bee whisperer
  and Royal jelly.
- **Fishing in every land** (`fish.json`): 30 more fish, a common, a rare and a **legend** for each of the 10 new lands,
  with their bait (a lure per land, Bait maker). Fishing XP by rarity: common 20, rare 60, a legend 500 the first time and
  100 after. A legend bites only with Legend catch **and** its land's lure on, **once a real day** each; the first catch
  gives its **trophy**, mounted at home on an oak board (12 trophy pieces, comfort trophy group). **Fish trap** (Hearth 2:
  a willow funnel basket on a stake, set in 50 cm of water): a common fish of those waters every 20 min, up to 6, +2 XP.
- **The kitchen** (Farm & kitchen tab): **campfire** (roasts meat, fish and vegetables; 10 m of light; meals moved off the
  workbench), **cooking pot** (an iron tripod over its own fire, a copper pot), **oven** (Hearth 2: stone dome, arched
  mouth, chimney, wood store), **smokehouse** (Hearth 2: plank shed, fire pit; 10 at a time, 48 h fresh), **salting
  barrel** (Hearth 2: salt + meat or fish, 24 h), **drying rack** (open air only: jerky, dried fish, dried fruit, raisins,
  72 h), **compost bin** (spoiled food or fish scraps into compost; worms for bait), **ice box** (Hearth 3; food keeps 5x as
  long while an ice block burns, one every 4 h; free in the tundra), **salt pan** (on the upper beach: 1 salt every 10 min
  of daylight). Ice blocks come from ice rocks.
- **Discovery cooking**: E at the pot or oven opens the **Cook screen** (mouse and pad): four places in the pot, the food
  in your bag by group (Meat, Fish, Grain, Veg, Fruit, Herb, Dairy, Sweet, Mushroom, Water, Fat), Cook. A pattern you've
  never made is a **discovery**: a parchment card slides in with its chime, +100 Cooking XP, and it joins your list for
  one-click cooking. No match: Grey mush. 22 dishes (`Data/cooking.json`: porridge, stew, fish soup, broth, omelette,
  skewer, hunter's feast, bread, pie, honey cake, and one per land: fire pepper stew, snow turnip chowder...).
  **Recipe scraps** (from the Treasure hook) hint at one you haven't found. **Sated**: a good meal holds hunger still
  for its minutes (HUD line under Rested; +1% a Cooking level); never a stat buff (Raven's rule). Cooking perks live:
  Recipe sense, Preserver, Camp chef, Banquet (a feast of 12 portions, 45 min sated).
- **Spoilage**: food has freshness on its stack (a thin bar on the icon: green, amber, red; the item card says how
  fresh and when it spoils). Timestamps, no ticking: a 10 s sweep re-stamps food whose container changed pace (bag,
  chest, tundra chest x0.5, ice box x0.2) and turns spoiled food into Spoiled food. Stale (25% and under) gives half.
  Stacks join with averaged freshness; the oldest is eaten first. Raw meat 40 min, fish 30 min, crops 4 h, dishes
  1.5-8 h; grain, honey, dates and raisins never spoil. Saves keep freshness (a logged-out bag doesn't spoil).
- New: `WRFarm.h/.cpp` (`FWRFarmDefs`, `FWRFarm`, `UWRFoodComponent` on the PlayerState, `UWRFarmSubsystem`),
  `WRFarmLook.cpp` (plants, products, water, glass, trophies), `WRUICook.cpp`, `FWRSpoil` in `WRInventory`, kitchen
  and farm pieces in `WRBuildLook` (FarmBlocks), `Tools/art/make_farm_icons.py` (148 icons) and the Sated glyph.
- Not finished: a hungry animal shows it only on its prompt (no thin body or head-down clip); smoke from the smokehouse
  and oven chimneys (their fires burn inside); bone meal waits for the grinder (machinery); young farm animals are full
  grown after a server restart; the 10 new lands' crops, fish, animals, paddies, kelp lines, log beds and the hive wait
  for their land (in data and code, hidden); POI dressing (old kitchens with recipe scraps, ash-pit vineyards) waits for
  the map cooks.

## 0.8.0: survival (sleep and Rested, comfort, weather, darkness and light, corruption)

Aaron (lane build-survival: FULL-GAME 6.1; research, requirement ledger and plan in showcase-notes
cooks/build-survival.md, following cooks/survival-crafting.md 2.2-2.6 and world-map 2.6 for the lesser weathers). Built
to compile (editor); not played here (Aaron and the testers test, F8).

- **Sleep and Rest**: E on your bed or bedroll still sets where you wake, and now **lies you down** for a 10 s sleep
  (`rest.sleepSeconds`): you're placed on the mattress along the bed, the view dims, a bar fills. Moving, jumping, a
  blow, hunger or thirst running out, or the bed going away gets you up with nothing. Refused (with the reason) in
  combat, with a creature after you within 15 m (Valheim's rule), when starving or parched, swimming or mounted. Time
  never skips (multiplayer). A finished sleep is a **Rest**: Decay's lost max health comes back, corruption halves, and
  `UWRSurvivalComponent::OnRest` fires (Deathless and Void hang off it when those paths land).
- **Rested**: stamina regen +20%, hunger and thirst drain x0.8, life-skill XP +10% (`rested`); 10 min from a bedroll,
  20 from a bed, **+1 min per comfort** point. Death ends it; it saves across log-outs. HUD: a Rested line under the
  Food / Water gauges with the minutes left (it pulses in the last minute); near your bed it shows the room's comfort
  and how long a sleep there would give.
- **Comfort** (`comfort`, `pieces.json comfort`): decor within 12 m of the bed **under a built roof**, best piece per
  group (seat, table, bed, floor, wall, fire, light; up to 3 trophies; a Hearth close by counts as a fireplace), cap 20.
  Build cards say what each piece adds.
- **Darkness and light**: in a cave (the chamber and the deeper tunnel), or a dark biome's night, with no light
  reaching you, you're **Unlit** (HUD line, one-time hint) and **dark-hunters** (`creatures.json darkHunter`: the
  Gloomhowl today) notice you from twice as far. Lights: placed torches (6 m) and braziers (10 m), the Hearth (10 m),
  glowing creatures like the Glowmoth (12 m), and the new **Light slot**: a **Torch** (by hand: 1 wood, 2 fibre) held
  in the off hand, the shield off that arm while it burns, 20 min, faster in rain, out in water; a **Horn lantern**
  (workbench L2: 2 bronze, 1 hide, 1 tallow) hung at the left hip, both hands free, 9 m, burns **Tallow** (workbench: 2
  raw meat) 90 min each and takes the next from the bag. Both are modelled (`FWRToolMesh::Torch / Lantern`: ash haft and
  pitch-rag head bound with cord; bronze cap, posts and plinth, amber horn panes, a tallow candle), carry their own
  warm light at their play radius, and flame and sparks from `fx.json held.torch / held.lantern`. L lights or puts out
  (on a pad: its belt slot); the bag has a Light cell with the burn time left.
- **Weather** (`Data/weather.json`, all 12 biomes): each biome rolls every 30 min; one weather at a time; a toast and
  the HUD line 60 s ahead ("A blizzard is coming"), the haze closing in from the horizon and its wind bed rising; in
  over 20 s, out over 30. **No temperature meter** (Raven's rule): every effect is a gear check or what you can see,
  each with its counter in the data. On the island now: **Ashfall** (volcanic: ~60 m sight, heavy ash, thirst x1.25 in
  the open, outdoor crop plots stop growing; a roof or Forgeplate) and **Blizzard** (tundra: ~40 m whiteout, sideways
  snow, run x0.85 in deep snow, stamina regen x0.8, Gloomhowls from further; a roof within 6 m or frost-infused armour
  / Rimeguard), plus Snowfall, Freezing fog, Rain and Overcast. Rows for the other ten biomes (Thunderstorm with
  lightning strikes and gusts, Heat wave in direct sun only, Gale, Fog, Squall, Corpse fog, Spore bloom, Grey wind)
  run the same code and come alive when their land does. Strikes: a 1 s ground glow under the highest exposed player
  in a 60 m cell above 600 m, then 60 lightning damage and a stagger **through ApplyHit** (it can kill). Gusts: a
  whistle, then a shove along the storm's wind. Look: `snow.blizzard` / `ash.fall` emitters, thicker base fall, fog
  density and colour, a dimmer sun (`look` in each row); sound: `weather.<kind>` beds; music is never touched.
- **Corruption** (Graveyard and Corrupted wasteland rows): a 0-100 meter, built faster at night, underground or in a
  rift, stopped by a brazier / torch / Hearth, halved by a lit lantern or a glowing creature, halved by Rest, draining
  outside. 25: healing -10%; 50: stamina regen -15% and dark-hunters treat you as unlit; 75: max stamina -20; 100:
  **Marked** (the biome's creatures from twice as far, path resources fill 25% slower). The biome's own path (Necromancy
  / Void) takes none of it and gains path damage +3 / 6 / 10 / 15%. HUD: "Corruption NN" with its bar, only above 0.
  **Not on the island yet**: neither biome exists, so it never builds today.
- Saves: `survival` in the player JSON (Rested left, corruption and where it came from, whether the light was lit);
  the inventory saves the Light slot.
- New: `WRSurvival.h/.cpp` (`WRBiome`, `FWRWeatherDefs`, `UWRWeatherSubsystem`, `UWRLightSubsystem`, `FWRComfort`,
  `UWRSurvivalComponent` on the PlayerState), `WRHeldLight.cpp`; glyphs (rested, dark, corruption, 11 weathers) and the
  torch / lantern / tallow icons drawn by `Tools/ui_glyphs.mjs` (which now takes ids to write only those).
- Not finished: the hero has **no sleep clip** yet: the end of the death clip is held on the mattress (`rest.pose*`
  fit it; a `player_art anims.sleep` key replaces it with no code). Rain's Wet status in ApplyHit (world-map W1), the
  Cleansing draught, grounding charm, sand veil, anchor boots and filter mask items, the Rodcrest's grounding, gale
  stamina for flyers and spore-cloud spread wait for the systems and biomes they belong to.

## 0.8.0: the full combat (every weapon class, every status, Wildbrands and spells, creature rows, bosses, camera, flasks, the saddle, PvP)

Aaron (lane build-combat-full: COMBAT-AND-LESSONS C6-C12 and the full-game combat rows; research, requirement ledger and
plan in showcase-notes cooks/build-combat-full.md, following cooks/combat.md). Built to compile (editor and a full unity
build); not played here (Aaron and the testers test, F8).

- **Nine weapon classes** (`Data/weapons.json`): fists, dagger, sword, axe (the hatchets), pick-hammer (the picks),
  spear, greatsword, great hammer, scythe, each with its whole row set from combat.md 2.4: the light chain (dagger 5,
  fists 4, great hammer 2), heavy, **chain heavy** (Heavy from a light's combo window), **charged heavy** (hold Heavy:
  from 0.35 s, full at 0.8 s, lets go at 1.0 s; hyperarmored; a white glint on the weapon at full charge), **running**
  light / heavy, **rolling** and **backstep** lights (0.3 s after a roll / backstep), **jump** light / heavy (the blade is
  live until you land, the recovery on the ground), the guard counter, and the spear's **guard poke** (Light behind a
  raised shield keeps the guard up). Per class: base damage, reach, sweep, stamina, stance, poise, guard cost, slash /
  strike / pierce, crit multipliers, its own guard when there's no shield, a later cancel window for great weapons
  (75%), hyperarmor x2.5 and -17.5% damage taken on great weapons, innate bleed on daggers and scythes, a PvP multiplier.
  Empty hands fight with fists. 15 new weapons (copper / bronze / iron daggers, spears, greatswords, great hammers,
  scythes) at the forge; they're modelled in code like the tools (`FWRToolMesh::Weapon`: a seax, a boar spear with lugs,
  a longsword, a war maul, a war scythe), drawn in the hand's metal.
- **Two-handing** (hold Y, or hold D-pad down; a tap of D-pad down is still the belt): +15% damage, +30% / +10% stance on
  lights / heavies, the weapon's own guard, the shield off the arm. Great weapons are always two-handed.
- **Counter-hits** (+15% damage, +30% stance; thrusts +30%) on a body winding up, **physical types** against
  `creatures.json physResist` (shells take blunt blows, fur turns them), a blunt blow to the **head lock point** x1.5
  stance, **stealth** (+20% stance and buildup on a target that hasn't noticed you).
- **Every status** (`UWRStatusComponent`, `status.defs` in tuning): burn, frost, **bleed** (12% + 15 burst, bosses
  x0.7), **poison**, **rot** (heals halved), **shock** (a short stagger, a chain to two others; a boss mid-swing takes
  stance instead), **soak** (slow; fire builds half, frost and shock half again; a fire dries it), **blind** (creatures
  lose you; players' view closes in and the lock-on drops), **decay** (max health -10% until the fight's over / you
  rest, heals halved), **mark** (+15% taken), **curse** (path resource -25%, damage dealt -15%). Thresholds by tier
  (creatures 100-150, minis 250, majors 400; players 100 + worn resist), x1.3 after each proc until the fight's been over
  30 s, bosses x1.25 per extra fighter. **Frostbite** to the new numbers (a burst of 8% + 20, +20% taken, slowed, players'
  stamina regen x0.6, 12 s; the next fill freezes); **frozen players break free sooner** by pressing buttons; minis and
  majors are **Rimed** (stance x1.5) instead of frozen; **fire ends frostbite**; a proc stops a creature's attack. The
  meters show on every machine: under the bars over creatures and above your stamina bar, in each status's colour.
- **Element reactions**: the last element on a body clings 4 s; **fire then frost = a steam burst** (a scalding cloud:
  damage, soak and blind to everyone close; the burn goes out); Thaw also works for a second player's fire on someone
  else's freeze (at half); lightning on the soaked does more and may shock. Two players' elements meeting react in full.
- **Cures and the drink**: drinking is committed (0.9 s, the heal lands at 0.5 s, a slow walk; a stagger loses it), one
  shared 1.5 s cooldown; creatures and bosses that read actions punish it. New: **Ember salve** (ends a burn),
  **Warming draught** (ends frostbite), **Greater healing potion**; the antidote also ends poison and rot. The belt now
  drinks the exact item you pick (a cure was being swapped for the first potion in the bag).
- **Wildbrands** (`wildbrands` in tuning): each Fire and Frost weapon art has its own frames, hyperarmor, buildup,
  stamina and **fits** (a slot that doesn't fit the weapon in hand greys out with "needs a ..."), **Molten cleave charges**
  (hold the slot: x1.3, D-pad up held on a pad), **Molten edge and Flurry have follow-ups** (press again from the combo
  window: no cooldown). **Spells by shape** (`spells.shapes`): bolts, lances and pools cast walking at half speed; walls,
  novas, Meteor and Blizzard root you; **Ice lance, Frost nova and Meteor charge** to x1.5. Casting and charging are read
  by the creatures that answer them. **Enemy projectiles never home** (a code rule now).
- **Every creature fights by its attack rows** (new `Data/attacks.json`, `AWRCreatureAI::TickRowFight`): for all 17
  fighting creatures, every move of combat.md 2.18.2 with its wind-up, tracking that commits, a **held delay with a final
  glint and sting 0.2 s before contact**, the active window (damage only while the jaw / claw / horn / body travels), a
  **punish window**, **combos** by chance (at most 4), cooldowns and range-band weights. Tells: a small **glint on the
  attacking part** (white blockable, crimson unblockable) and its voice; the ground heaves before a **burst** from below;
  stomps send a **ground wave** at 12 m/s that you can jump. **Off-screen rule**: a wind-up starts only where its target
  can see it (or hear it within 8 m). **readsAction** (Magmaw's lunge, Rimeclaw's saber bite): a drink, cast or charge in
  reach is answered. **Packs** flank and surround with no attack token (the biggest presses, the others take 90 / 150
  degree angles, one keeps the far side), **breathe** (back off and circle 1-2.5 s after a string), retreat when hurt
  (kept). **Pulling**: a hit from range brings the one hit and the packmates close to it that saw it. Basaltback and
  Rimeshell **shell up** after a beating. Spit flies at 10 m/s at where you stood.
- **Bosses** (`WRBossCombat.cpp`): every boss reads its moves from `attacks.json` (Vulkarn and Skaldrith to combat.md
  2.17.2-3, the four minis with their flags and punish). No more full-area floor paint: a **glint on the attacking part**
  and a voice; damage only while the part travels (**arcs sweep** side to side, the **breath sweeps** its cone, **charges
  run** their line on their legs, **slams roll out as waves**, thrown slag, boulders, snow and fire bolts **fly as real
  lobs** with a falling shadow and burst where they land). **Transition attacks** at 50% (Vulkarn's Forge roar floods the
  forge, Skaldrith's Take-off gust): unblockable, half damage taken, then phase 2 with its **delayed variants** (late
  hammer, quench feint, late tail) and **new combos** (bellows into slam, claw-claw-lunge) and shorter gaps. Choice by
  range band, never three in a row, one (phase 2: two) thrown thing at a time; the **tame-punish** moves go for the
  furthest tame; bosses **read actions**. **Breakable parts**: Vulkarn's hammer arm (he fights with the tongs a while),
  Skaldrith's wings (grounded), the Warden's shell; each drops its material once to everyone in the fight.
  **Lock points** on bosses and big creatures (head, chest, wings, horn, tusks).
- **Two new roaming minis** (spawned from data on their loops, no map change): **Cinderhorn**, the Emberhorn herd's old
  bull on the ash plains (25 m charges with a burning trail, horn hook, buck, ash stomp; **eight basalt columns** along
  his loop stop a charge dead and stun him with the weak point open, two charges break one; frost puts the trail out;
  the horn breaks), and **Old Tusker**, the drudge herd's bull on the snow flats (tusk sweep, trample, rear-and-crash,
  snow fling, a herd bellow at 60% that brings two drudges; set burning he **rolls the fire out in the snow**, back open;
  both tusks broken: no sweep). Their trophies: Cinderhorn's horn, Old Tusker's tusk.
- **First kill**: a named boss's first fall for you sends a **gold light** that rises from the body and flies to you
  (6 s, or when you're within 4 m) with its name card: the majors' parts and the minis' trophies (remembered in your
  save). **Shrine-stones** stand 50 m out from each fixed arena toward the way in, facing it: rest at one and you wake
  there (on the death screen's list too).
- **Camera** (CAL 1.15): trees, shrubs and small rocks no longer push the camera in (walls, cliffs and big rocks do); a
  pull-in **holds 0.15 s then eases out over 0.4 s**; the hero hides when the camera is pressed against it; **giant
  framing** (a lock target over 3x your height: the arm pulls back 1.5 m, the view tips up 10 degrees); the lock aims at
  the **lock point** (flick to the next point of the same body first); **mouse flick** switches targets.
- **The saddle** (combat.md 2.19): Light swings to the side the camera faces, Heavy rears and strikes ahead (running-attack
  rows); a **couched spear** at a gallop (hold Heavy above 9 m/s: x2, impact 5); the mount bites your lock target; a
  blow of impact 4+ (or one that staggers the mount) **throws you off**; mounted you can't guard, drink, or use more
  than the mounted Wildbrands and bolt / lance spells.
- **PvP** (`pvp` in tuning): player against player x0.6, then the class's multiplier, Wildbrands / spells x0.85, a tame's
  bite x0.5, status buildup x0.7; the **combat tag** (15 s after hitting or being hit by a player: no shared chests, no
  setting a bed or shrine-stone); the **defender's lag** is judged too (a guard or roll pressed on its screen counts).

Not finished (in LATER-COOKS): per-class hero clips (every class plays the sword's clips warped to its own frames; two
hands aren't on a two-handed haft), a crouch stance (its crouch-light rows are written), a drink clip (the cast clip's
hand-raise stands in), distinct attack clips per creature row (the AI-pipeline creatures have one attack clip each),
Magmaw's lava-burst ambush, the logout body (a tagged player's body staying 30 s), bleed / shock / blind / curse cures
(their ingredients come with their biomes), the other ten paths' Wildbrands and spells (their trees aren't in the data
yet), Cinderhorn and Old Tusker share their herd's textures (bigger, no new hide), the parts break without a visible
piece coming off, mark's "seen through walls".

## 0.8.0: the combat core (feel, stamina and roll, guard / parry / crits with server rewind, stance and poise)

Aaron (lane build-combat-core: COMBAT-AND-LESSONS C0 and C2-C5; research, requirement ledger and plan in showcase-notes
cooks/build-combat-core.md, following cooks/combat.md). Built to compile (editor and a full unity build); not played here
(Aaron and the testers test, F8).

- **Read and check (C0)**: what was built, what differed and what was missing is in the cook doc section 1. The big
  gaps it closes: no swing commitment (a roll cut any swing), no input buffer, the swing clip stretched so its strike
  landed anywhere, a flat block cost with no chip, any blow in the first 0.2 s of a block was a parry, any blow on a
  staggered target was a x3 riposte, one poise for everyone, and no lag compensation at all.
- **Swings are move rows** (new `Data/weapons.json`, `FWRWeapons`): the sword's **light chain 1-2-3** (0.25/0.18/0.30,
  0.22/0.16/0.30, 0.30/0.20/0.42; x1.0, 1.0, 1.15; the three slashes in order on every machine), the **heavy** (hyperarmor
  from the press to the end of its strike) and the **guard counter**. Stance, poise, guard cost, impact and how it lands
  are per move. Items pick a class with `items.json` `class` (swords now; axes, picks and the rest come with C6).
- **Commitment and windows** (`WRCombatRules`): nothing starts mid-swing until its window: the next chain attack from
  the **combo window** (last 40% of the recovery), a roll or the guard from the **cancel window** (50% of a light's
  recovery, 65% of a heavy's). The same numbers time the swing on the server, on the predicting owner and in the clip
  everyone sees; window tags (`State.ComboWindow / CancelWindow / Windup / Hyperarmor`) replicate. The server allows a
  remote player's press its lag early (`UWRLagSubsystem::WindowTolerance`).
- **Input buffer** (0.33 s, the last press wins): a press that can't start yet fires the moment it can; a roll pressed
  mid-swing waits up to 0.6 s for the cancel window; a guard held through a swing goes up when it may; menus, build mode
  and death empty it.
- **Swing weight**: the swing clip is warped to the move (its measured contact frames, `anim_windows.json`, land on the
  active window): the coil plays at most 2.2x (a longer lead-in starts later), the strike fits the active time, the
  follow-through runs at full speed. **Step-in**: a swing steps 45-130 cm toward the lock target (else the nearest enemy
  in a 60 degree cone within 3 m) over its wind-up, predicted. **Waist split**: lights keep the legs walking at 0.35x,
  heavies root you (new CMC flag).
- **The hit stack** on every connected blow, by tier (light / heavy / counter / crit / boss kill): **hit-stop** 0.06 /
  0.10 / 0.14 / 0.20 / 0.30 s (parry 0.09) on both bodies, starting at the blade's deepest point, creeping at 2% (no dead
  freeze) and **catching up over 0.1 s**, the struck body **shaking 3-6 cm at 30 Hz** (not the camera); a **white flash**
  on the struck body 70-260 ms (a parried attacker flashes **gold**); camera trauma 0.04 + 0.22 w², an **FOV punch**
  0.2 + 1.3 w degrees, **rumble** 35 + 85 w ms (lights only the small motors); **four sound layers**: the edge's
  transient and the weight's thud by what was hit (new `hit.transient.*`, `hit.body.*`, `hit.counter`, `crit.stab`,
  `boss.kill`), the material, and the creature's hurt call; heavy blows duck the music 2 dB, counters and breaks 3,
  crits and boss kills 4. Bodies only play their **reaction clip when poise breaks** (flinch / stagger / heavy stagger by
  the blow's impact); otherwise it's a shudder and the action goes on.
- **Stamina** (C3): regen **45/s after 0.5 s**, paused while guarding, sprinting and from a swing's press until its cancel
  window; costs from the move rows, roll 12, backstep 8, **jump 8**; the **last-swing grace** (an action starts with any
  stamina and may take it to -20; nothing starts below zero); a refused press **flashes the stamina bar white and shakes
  it**.
- **Equip load and the roll**: worn + held kg (armour, weapon, ranged, the carried shield; not the bag) over 60 kg + the
  `equipLoad` stat: **light** < 30% (500 cm, i-frames 0.03-0.46, recovery 0.27), **medium** < 70% (420 cm), **heavy**
  < 100% (330 cm, 0.03-0.43, recovery 0.53), **overloaded** (a slow step, no i-frames). Shown in the inventory (Equip load
  bar and the roll it gives). **Backstep** with the stick at rest (250 cm, 0.10 s i-frames). **Jump**: blows flagged
  `low` (stomps, tail sweeps, ground pounds, anvil slams) pass under for 0.8 s. **Perfect dodge** (a blow taken by the
  i-frames in the roll's first 0.2 s) fires `Event.PerfectDodge`; Frozen moment now needs one. A roll **stops at a drop
  over 2 m** unless the stick still holds toward it.
- **Guard** (C4): up from the press; a blocked blow costs its stamina damage x (1 - Guard Boost / 100), only when it lands
  (the hero's carried shield: boost 45, 85% physical / 40% element stopped; a weapon alone 25 / 60% / 30%); **chip
  damage** gets through; **block stun** 0.20 / 0.35 s, then a 0.6 s **guard counter** window (Heavy: x1.3, stance 30,
  hit-stop 0.14); out of stamina the **guard breaks** (1.2 s stagger; a guard-broken player is open to a riposte for 1 s).
  The guarding shield wears a **faint gold edge** on every machine.
- **Parry**: a guard tap; the shield's window opens after 0.13 s for 0.17 s (a sword alone 0.10 s); let go within 0.3 s
  and the parry's recovery holds you (spam punished), a press within 0.5 s of the last shrinks the window 30%. Only blows
  flagged **parryable** can be parried (bites and lunges; boss melee as marked, the Vulkarn tongs included; never
  projectiles). Parries to break: creature 1, mini-boss 2, major boss 3 (a parry that doesn't break interrupts and takes
  25% stance); a parried creature takes **x1.5 from everyone for 2 s**.
- **Criticals** (new `UWRGA_Critical`, from Light): a **riposte** on a parried, guard-broken or stance-broken target from
  its front (x3.45), a **backstab** from behind on a body no bigger than a person that isn't winding up (x2.3; PvP arc
  75 degrees, x0.7). The attacker warps to the sync point over 0.12 s, is untouchable until the damage frame (0.9 s /
  0.75 s), the target is held through it; the stab is the heavy thrust warped to the damage frame. The crit prompt shows
  **once per species**, then never (saved).
- **Server rewind** (new `UWRLagSubsystem`, server only): every body sampled at 30 Hz for 1 s. A player's swing and crit
  are judged against bodies **where that player saw them** (ping / 2 + interpolation, at most 250 ms). A creature's or
  boss's blow on a remote player that isn't defended right now **waits for the defence that player pressed on its
  screen** (its guard, parry, i-frames and jump history, back-dated by its ping), then resolves at the moment it saw the
  blow; boss tongs, Skaldrith's freezing breath and knockbacks act on the real result.
- **Stance and poise** (C5): creatures and bosses have a hidden **stance** by tier (lowland 20, midland 35, highland 55,
  mini 90, major 140; Vulkarn 180, Skaldrith 160), refilling after stance / 13 s at 13/s (half as fast below half health);
  bosses take less with more fighters (x0.6 / 0.45 / 0.35, tames count). **A break** stuns 2.5-5 s: the creature's recoil
  is held, it slumps, a **gold weak-point mark** burns on its head and **STANCE BROKEN** shows for who broke it; the crit
  opens. **Phases never turn during a break or a crit**. Players have **poise** from armour (hide 8, copper 18, bronze 24,
  iron 32) + Tempered + Reinforced + gems; it resets 30 s after the last poise hit and at once after a reaction.
  **Hyperarmor**: the heavy's window x1.5 poise and 7.5% less damage; Basaltback, the Woolly drudge and bosses swing
  through blows on their own attacks (and a flinch now cuts a creature's special short). Nothing holds health at 1.
- **Prompt diet**: no hit words (Parried / Blocked / Dodged / riposte / critical / weak are gone); state words only
  (GUARD BROKEN, STANCE BROKEN); **damage numbers** are off by default (Settings > Controls), and sit beside the body,
  never over its head.
- Data: `Data/weapons.json` (new), `tuning.json` (`combat`, `crit`, `stance`, `poise`, `net` blocks; `player`,
  `stamina`, `defense`, `fx` reworked; creature and boss move flags), `creatures.json` (stance, hyperarmor),
  `items.json` (armour poise), `fx.json` (`crit.mark`, `stance.break`, `guard.break`), `sounds.json` (+10 events);
  21 new sounds (172 KB, `Tools/audio/make_combat_layers.py` from the CC0 Kenney impacts; CREDITS row updated). Tests
  updated to the new block cost and parry rules.

Not finished (hidden or noted): **knockdown / launch** reactions (impact 4-5) play as a heavy stagger until there are
get-up clips; the **backstep** plays the roll clip; creatures' **stance break** holds their hit clip with a slump (no
dedicated kneel clips yet) and the crit victims play their hit clip (no paired victim clips); **shields as items** and the
other off-hands are data only (the hero's carried shield is the guard) until the crafting cook; weapon classes beyond the
sword, charged / running / rolling / jump / crouch attacks and counter-hits are C6; breakable parts and head daze are C10;
PvP blows are judged at the attacker's view only (the defender's lag isn't waited for).

## 0.8.0: the hero's look (12 faces, 3 builds, armour tiers and the 12 biome sets, path marks on skin, eyes and hair)

Aaron (lane build-hero-look-2; research and plan in showcase-notes cooks/hero-look-2.md, following cooks/hero.md 2.2-2.6).
Built to compile; not played here (Aaron and the testers test, F8).

- **Twelve faces** (hero.md 2.2): M1 Ash, M2 Kade, M3 Ren, M4 Kofi, M5 Varro, M6 Obi; F1 Wren, F2 Nima, F3 Sora, F4 Amara,
  F5 Mila, F6 Kesi, all on their sex's athletic body, 2K. `player_art.json` `hero.<sex>.faces` (face 1 stays the
  default). **Lean and strong builds** go in as body meshes only (`hero.<sex>.builds`); every build wears the picked
  face's skin. The face and build come from `?Look=<face>.<build>[.h]` (`[Wildreach.Menu] Look`, for the creator
  screen); the server clamps them and every machine draws the same.
- **Hair is the engine's**: grooms point at the MetaHumanCharacter plugin's own groom assets with a small binding per
  face (`Hero/Grooms/<face>/`), and every hair, brow, beard and lash option of that sex is bound to every face
  (`faces[].options`, for the creator). Each face's hair colour is data (`hairColor`). The two big groom copies
  (F1's 63 MB hair, M1's 19 MB) are gone from the tree.
- **Armour shows**: the worn armour picks its look (`armorLooks`): hide → **Hidewear** (fire **Cinderhide**, frost
  **Snowhide** by the item's element), copper → **Copperscale**, bronze → **Bronze Lamellar**, iron → **Ironmail**, and
  the steel biome sets are mapped by id for when the crafting cook adds them: **Forgeplate, Stormweave, Dunewrap,
  Heartguard, Skysilk, Wardcloth, Rimeguard, Mirehide, Reefmail, Gravecloth, Sporeweave, Hollowplate**, plus their
  **Ascendant** (starsteel) versions with the halo-crest. Four slots (Head, Chest, Hands, Legs) on all six bodies.
  Plates are solid with rolled rims and move rigid on their bone; pauldrons are articulated lames; helms fit every face
  of the sex. The element sets the trim colour; the seams carry the main path's colour; helms and raised hoods hide
  the hair. Replicated (`AWRCharacter::HeroLook`).
- **Skin never shows through cloth**: each look has body-hide masks (512 px, skin under a piece clipped 1.2 cm inside its
  edge), set on the body skin when it's worn (`looks.<id>.hide`; `M_WR_Skin` is masked).
- **Path marks on every machine** (hero.md 2.6, `WRHeroLook.cpp`, `player_art.json paths`): the server sends each
  player's main/sub path and strength; skin, eyes and hair follow. Fire's veins are darker ember and **exposure-
  relative** (they read by day and don't blow out at night) with **soot-dark nails**; eyes per path (ember pupil ring,
  violet spark ring, gold iris, black Void eyes, Blood's red sclera...); hair per path (sun-bleached, rime-white or
  mossy tips, Necromancy greying, Tide wet, Wind stirring, Lightning lifting). Using a path ability flares the marks
  (Lightning: scar flicker, hair lift and a static crackle, `path.lightning.crackle`). **Blood** grows sharper canines
  from strength 0.6.

Not finished (hidden or noted): no creator screen picks a face, build, hair or the hide-helmet option yet (everyone is
face 1, athletic); capes, veils and strips are skinned, not cloth-simulated; Void follows path strength until
corruption is a stat; the steel set items come with the crafting cook; path Niagara extras (heat haze, frost breath,
spore motes) aren't built.

## 0.8.0: finishing what was half-built (skill nodes, perks, fishing, swimming, engineering, the whistle, tools, build pieces)

Aaron (lane build-finish; research and plan in showcase-notes cooks/build-finish.md): finish every built-but-unfinished
feature. Built to compile; not played here (Aaron and the testers test, F8).

- **Fire and Frost nodes**: every ability and passive node already worked; three stat nodes did nothing and now do
  (tuning `nodeEffects`): **Shockwave** (fire area spells, Explosive bolt and Overheat reach 10% further a rank),
  **Biting cold** (your frost slows go 8% deeper a rank; replicated so a slowed player's movement agrees), **Wide
  storm** (Frost nova, Ice wall and Blizzard 8% larger a rank).
- **Life-skill perks**: 41 more perks work (66 of 120); the 54 whose system isn't in the game (diving, breeding, bees,
  machines' power, turrets, explosives, timed brews, spoilage...) are marked `waitsFor` in `Data/lifeskills.json` and
  are **not shown**: a tier with none in the game is skipped, a tier with one offers just it ("Take"), the server
  refuses them. The "takes effect once its system is in" line is gone. New working perks: Prospector (ore marks
  through rock, 35 m), Strong back / Light load / Light weave (lighter ore, wood, armor), Deep delver (half hazard
  damage), Vein breaker / Clean cut (the last third of a vein or tree at once), Rich veins, Unbreaking / Endless edge,
  Predator sense ("Hunted" + a pip toward each predator after you), Beast lore (your lock-on target's weakness,
  what it shrugs off, how it's tamed), Efficient smith / armorer, Quick hands / fit, Reinforced, Bastion, Bulk cook,
  Shared meal (clan mates within 10 m), Hearty, Quick repair (gear and the Hearth), Fortifier, Tinkerer, Overclock,
  Self repair, Chief engineer, Pack leader, Strong stroke, Water fighter, Seaborn, Shadow, Backstab, Vanish, Ghost,
  Assassin, and the fishing perks. Every-level bonuses that did nothing now do: fishing (bites sooner), tracking
  (more meat and hide), building (sturdier pieces, saved), engineering (stations run your orders faster), swimming
  (faster). Beast lord's text no longer promises mini-boss taming.
- **Fishing** (new `WRFishing.cpp`, `Data/fish.json`): craft a **fishing rod** by hand (3 wood, 6 fibre, 1 stone),
  hold it, **hold the attack to wind up a cast and let go**; the float lands on water (sea, river, lake), nibbles one
  to three times, then plunges: **strike** within 0.9 s; then **hold to reel** (stamina) and **ease off when it
  surges** or the line snaps; land it close in. 16 fish by biome, water depth and time, two legendaries (Legend
  catch) and two deep-sea fish (Deep line). Cut bait (meat) brings bites sooner; Ember / Rime lures (Bait maker)
  draw rare fish. Fish are food (raw or grilled at the workbench). Everyone sees the float, its line, dips, plunges
  and splashes; the angler gets a charge ring, a tension arc and prompts (mouse and pad). Fishing XP per catch.
- **Swimming**: XP per metre swum; **Sprint in the water is a fast stroke** (1.6x, 8 stamina a second).
- **Engineering**: XP for every item a station finishes for you, placing a station or code-lock door, and fitting a
  lock; stations are its machines.
- **The tame whistle**: **H** (rebindable) taps to call every tame of yours within 30 m, held opens the order wheel
  in whistle mode (Come / Stay / Passive / Aggressive, the names of who hears it); on a pad, hold X with nothing in
  front. You whistle for everyone near to hear; each tame answers with its call.
- **Held tools are modelled** (new `WRToolMesh.cpp`, material `M_HeldTool` from `Tools/art/make_held_tool_material.py`):
  a turned, oval haft with a knob, a knapped flint (crude) or ground stone head, criss-cross lashing; the pick's
  curved double point; the rod's wand, grip, spool and rings; the float. No engine shapes.
- **Build pieces collide as they look**: the bed (frame + headboard), table (top + legs), chair (seat, legs, back),
  brazier (bowl on legs), torch, pen (along its rails), trophy mount and banner; the **banner and rug get detail**
  (pole, crossbar, panels, emblem, tassels; border, bands, fringe); the **Hearth, stations and claim totem collide
  as their models** (a box fitted to the prop, on every machine).
- **Bounties** stay hidden (nothing reads the setting; the settings screen leaves it out) until the PvP pass.
- New sounds (synthesized, `Data/Audio/item`): whistle, reel ratchet, line snap, nibble (12 files, 112 KB); new icons
  for the 21 new items (`Tools/art/make_fish_icons.py`).

## 0.8.0: the MetaHuman hero moves (motion matching, retargeted actions, first person on the head)

Aaron (cooks/hero.md, build lane build-hero-anim; research and plan in showcase-notes cooks/build-hero-anim.md): the
Mixamo survivor is replaced by the MetaHuman hero from the hero lab, and the hero gets GASP motion-matched locomotion,
its action clips, sockets and full-body first person. Built to compile and the assets built headless; not played here
(Aaron and the testers test, F8).

- **The hero** (`Data/player_art.json` schema 2, `AWRCharacter::LoadBodyArt`): the main menu's Male / Female pick is
  now **M1 Ash** or **F1 Wren** (athletic build, Survivor Wraps), each the MetaHuman body, its face with the MetaHuman
  face rig (`ABP_Face`, follows the body), hair / brows / lashes (and stubble on M1) as cards, the wraps' Chest, Hands
  and Legs pieces following the body, and one LOD for all of it (LODSync led by the face). In first person the head,
  hair and head-slot outfit are hidden from you (their shadow stays) and the rest of the body is yours to see.
- **Locomotion is motion matching** (new `UWRHeroAnimInstance`, built on `UWRAnimInstance` so the block / aim loops,
  swings, casts, rolls, hits, deaths, gathering, turn in place and slope feet all work as before). It searches 12
  databases rebuilt from the Game Animation Sample's own (idle, walk / run / sprint starts, loops, stops, turns,
  jumps, lands) on 58 GASP clips retargeted onto the hero, picked by a chooser in `player_art.json` (state x gait x
  stance). The trajectory is the body's last 0.4 s plus the next 1.0 s simulated with the movement's own acceleration,
  braking and turn rate; new matches blend over 0.2 s, clips play at the real ground speed within 0.8-1.25x (stride
  matching), the pose turns up to 45 degrees onto the real travel with the spine turning back (orientation warping),
  and footsteps come from the feet touching down. Your hero searches every frame, other players every 0.1 s, and at
  LOD 3+ they drop to cheap loops (tuning `anim.mm`). No animation blueprint (Raven's rule; anim graphs can't be
  authored headless either), so it runs the same in packaged builds.
- **One clip set for both bodies**: the clips are retargeted once onto the male body; the female plays them with her
  own bone lengths and her hips at her height (what the engine's Skeleton / AnimationScaled translation modes do), so
  no second copy is in the repo. The female idle stance (hero.md 2.3: hips tipped 3 degrees and dropped 2 toward the
  standing leg, shoulders back 2) is procedural.
- **Movement** (FULL-GAME 9): 5000 cm/s/s acceleration (0.15 s to 750), 4000 braking, separate braking friction 6,
  ground friction 8 (tuning `player`).
- **Other players' acceleration replicates** (Lyra's pattern, 3 bytes + gait / stance / lock-on bits, simulated
  proxies only), so their starts and stops show the moment the stick moves.
- **Action clips**: 30 Mixamo clips (block, 3 slashes, 3 attacks, 2 casts, 3 hits, 2 deaths, roll, chop, gather, pick
  up, swim, tread, kick, bow idle / equip / aim / recoil / draw, rifle aim / fire / reload, throw) retargeted through
  an IK Retargeter onto the hero. The Mixamo walk / run / strafe / turn clips are gone (motion matching does those).
- **Combat windows on the clips** (new `UWRANS_Window`, tags `State.ComboWindow`, `State.CancelWindow`,
  `State.IFrames`, `State.TraceActive`): placed on every swing, cast, kick, chop and the roll from
  `Data/anim_windows.json`, measured from each clip (hit frames where the striking hand moves at 55%+ of its top speed;
  combo the last 40% of recovery; cancel from 50% of recovery on lights, 65% on heavies, chops and kicks, 60% on
  casts; the roll's i-frames from tuning). One-shots forward them, so they fire on every machine that draws the body;
  a dedicated server reads the same numbers through `FWRAnimWindows::Find` (for the combat lanes' timers).
- **Sockets**: the sword, shield, held tools and ranged gear sit in the hero's sockets (`weapon_r`, `shield_l`,
  `bow_l`: the palm's frame), not on Mixamo bones; the old palm-down maths is gone. `items.json`'s ranged `socket`s
  are `weapon_r` / `bow_l`; along / face gain `grip`, `palm`, `backhand` and `arm`, so the bow and bola keep their
  old hold on the new rest pose.
- **First person on the head** (hero.md 2.7, tuning `fp`): the eye is the head bone after animation plus 9 cm forward
  and 6 up, 1:1 across the ground, a critically damped spring (half-life 0.05 s, within 2.5 cm) up and down, the
  view's turn always the controller's; a roll only drops the view 30 cm and back with a 0.1 s vignette; near clip
  5 cm. The spine takes the aim pitch (first person and aiming).
- **Removed**: `Content/Characters/Survivor` and `SurvivorF` (92 MB). Plugins enabled: PoseSearch, HairStrands,
  RigLogic, MetaHumanCharacter (all ship with UE 5.8).
- Assets: `Content/Wildreach/Characters/Hero` (372 MB in Git LFS: the two heroes 259 MB, clips and databases 90 MB,
  wraps 17 MB, skin materials 7.5 MB), rebuilt with `Tools/anim/build_hero_anim.py`.

## 0.8.0: F8 bug reports, the controller, the F1 controls page, look settings

Aaron: build the in-game bug report first so testers can report (COMBAT-AND-LESSONS L10, C1), with the controls page,
full controller support (L4 one verb per button, L8 held-input isolation) and mouse sensitivity / invert (quality
plan row 9). Built to compile; not played here (Aaron and the testers test, and report with F8).

- **Report a problem: F8, or View on a pad** (new `WRReport.cpp`, panel `WRUIReport.cpp`). The frame on screen is
  frozen with the interface (the engine's screenshot with UI, JPEG at most 1280 wide), and the report gathers version
  (and the package's `build.json` if one sits beside the game), map, net mode, world, preset, players, position and
  facing, health, stamina, hunger, thirst, path and level, the open menu or screen, placing, lock-on, device and pad,
  sensitivity, frame rate, viewport, quality, OS, CPU, GPU, RAM, time played and the **last 60 s**: the game's log lines
  (notices, screens, locks, deaths...), any warnings and errors, and events (screen opened / closed, mode changes,
  device changes). The panel: the frozen picture, the **8 kinds** (Bug, Stuck, Controls, Camera, Music-Audio, Visual,
  Balance, Idea, as Waveraider's), a note, Send / Cancel (Ctrl+Enter / Esc; on a pad LB / RB the kind, Y send, B
  cancel). Alone, the world pauses while you write.
  - **Send** posts to `https://freedom35studios.pages.dev/api/feedback` with `game: "wildreach"`, the body, category,
    label and context exactly as Waveraider's `report.ts` (context trimmed to the inbox's 4000 characters for a player
    who isn't signed in, oldest log lines first). Offline or refused, it waits in `Saved/Reports/Outbox` and is sent
    again every 30 s and at the next start; a picture too big goes again without it.
  - It's also saved in full to `Saved/Reports/<time>_<player>_<kind>.json` + `.jpg`.
  - **A client's report goes to the host too** (`ServerReportPart`, 8 KB a frame), which saves it as
    `<time>_<player>_from-client.json` + `.jpg` and tells the host's player. A player can send one every 10 s, each
    under 2 MB.
  - Numbers in tuning `report`.
- **The controller** (new `WRPadInput.cpp`, layout in new `Data/gamepad.json`). In play, one verb per button (L4): RB
  light, RT heavy, LB block, LT sprint, A jump, B roll, X use (hold: tame orders, a door's keypad), Y use the chosen
  belt item, D-pad up the chosen ability, D-pad left / right the previous / next ability (ammo while aiming), D-pad down
  the next belt item, RS lock on (a flick of the right stick moves the lock to the next target that way), LS first /
  third person, Menu the menus, View the report. Placing a piece: RB place, RT turn, B put it away, Y demolish, D-pad
  down the snap. Riding: left stick, right stick, A jump, X get off.
  - **Every screen works on a pad without each knowing it**: one Slate input processor, while the cursor is up, moves
    it with the left stick (slower over anything clickable), jumps it with the D-pad to the nearest button that way on
    the top screen (with none, the list scrolls), clicks with A (hold and move to drag), second-clicks with X (use,
    unequip, split), scrolls with the right stick, goes back with B (whatever Esc does there), Y opens the controls
    page, LB / RB walk Inventory, Crafting, Build, Paths, Skills, Map, Clan, Settings; wheels point with the stick. The
    main menu, the settings window and the death screen work the same way.
  - **Prompts follow the device last used** (`WRInput::ActionKey`): every key cap in the HUD, journal, build bar,
    hints, taming, storage, paths and wheels shows the pad's button on a pad, and nothing where the pad has none (an
    empty key cap now hides itself). The hotbar shows Y on the chosen belt slot.
  - **Held-input isolation** (L8): opening a menu, page or wheel, starting or stopping placing, mounting and dying let
    go of held block, charge, sprint and jump; screens also flush held keys and sticks; leaving any of them, gameplay
    presses wait 0.14 s, so the press that closed a menu never also swings.
  - Vibration on blows landed and taken (tuning `pad.rumble`).
- **The controls page: F1** anywhere (and Y in any menu on a pad; it replaces the old H overlay, and Help now
  defaults to F1): every action with its key or button, opening on the device in use and switching with it;
  Keyboard and mouse / Controller tabs (LB / RB).
- **Settings > Look and controller**: mouse sensitivity and invert, controller look speed and invert, button names
  (Xbox or PlayStation), vibration, and a button for the controls page. Look speeds and curves are tuning `look`;
  neither device is inverted by default.
- Rebindable: Report (F8) joins the keys; the settings window's key listening takes F1 / F8 when you bind them.

## 0.8.0: set up for a second developer

Raven: "make a handoff and a readme making sure his Claude knows it needs the art packs and Visual Studio and the other
things" (Raven's brother, on his own PC with his own Claude account, pulling this repo). Docs and a check script only;
the game is unchanged.

- **`Tools/check_setup.ps1`**: PASS / FAIL for what a PC needs, each FAIL saying how to fix it: Unreal 5.8 in the
  launcher's default folder, Visual Studio with "Game development with C++", a Windows SDK, Git LFS with the art
  downloaded, the six Fab packs the game uses (of the 13 pack folders on Raven's PC, only GV_FreeShrubsPack, LavaMat,
  QuadrapedCreatures, SimpleRocks, WaterMaterials and MWLandscapeAutoMaterial are referenced), the four Barghest files
  that crash packaging, and a pack overwriting `Config\`. Passes on Raven's PC; in a fresh clone without art or packs
  it fails the seven things missing.
- **README "Working on the game on a new PC"**: what to install, the packs with their Fab listings and folders, the
  steps from clone to a passing test.
- **`Docs/HANDOFF.md`**: who decides what, where the game stands, two people on one repo, testing, releasing step by
  step, the known traps, art.
- **`Docs/design/`**: the build plan and every design doc tab exported from Raven's Claude docs (2026-11-08), since
  another Claude account can't open them.
- **CLAUDE.md**: check the setup first and stop if a pack is missing, pull first, design docs from `Docs/design/`,
  status brought to 0.7.1, two garbled lines fixed. README: the full suite takes about 90 minutes, not 40.

## 0.7.1: door keypads, the Clan tab

**Released 2026-11-08** as [v0.7.1](https://github.com/RavenArcher17/Survival-Game/releases/tag/v0.7.1) (Latest; commit
a1a542a, `C:\Dev\WildreachBuild8`, the Setup's SHA-256 on GitHub the same as the local file's; notes
`Docs/release-notes/v0.7.1.md`). Raven: "finish what you were doing, push and publish". Checked before release: alltests 38 of 39 at once, the 39th (updater's dropped-connection step, timing under load) passing
alone, 44 of 44; packaged into `C:\Dev\WildreachBuild8` (Setup 1,682 MB); from the Setup a clean install matches all 667
files; through the local stand-in for GitHub, 0.7.0 and 0.6.2 each update with their own updater over four connections,
231 MB and 236 MB of 1,682 MB, every file matching and the save kept; in the updated copy, crafttimetest's steps by
clicks (10 of 10) and a copy of Raven's playtest world from the main menu with its Claim tab and the new Clan tab on O
(Raven's own worlds untouched, 0 of 11 files changed).

- **The Clan tab** (journal, **O**; new `WRUIClan.cpp`, `EWRMenu::Clan`). Raven: "how do clans work and are they in yet?",
  then "yes please, is there any other feature that's console only that needs a screen?". Clans worked but only by
  `WRClan` in the console, and an invite even told the other player to type a command.
  - With no clan: **Found a clan** (a name box that takes the keyboard, as the chest's Rename: 1-24 characters, spaces
    allowed) and the invites you've had, each "from <leader>" with **Accept** / **Turn down**.
  - In one: its name, "You lead it" or "Leader: X", "N members" (or "N of L" with the world's size limit), the members
    (on or away, Leader, You) with **Remove** for the leader, the invites it has out with **Take back**, and **Leave
    clan**, which asks first ("Leave X? Y leads it after you." / "It ends with you.").
  - Right side: the players in this game with their clan and, for a leader, **Invite** on each; **Invite by name** for
    someone who isn't on; and what clanmates share (bases, beds, no fighting, raids).
  - Server: new `clan decline <clan>` and `clan uninvite <player>`; clan names may have spaces; the player invited or
    removed, and the clan someone joins or leaves, are told ("Mason invited you to clan Ash: accept it in the Clan tab
    (O)"). Each player's state carries their own clan's leader, members, invites out and invites to them
    (`AWRPlayerState::ClanLeader` etc., owner only), refreshed with every clan change and on joining.
  - New `Tools/clantest.ps1` (alltests `clan`, 14 checks, all pass): a host with no window and a friend at 1440x900
    by real keys and clicks through all of the above, and clans.json saved.
- **What else was console-only** (every player command checked against the screens that send it): only the tame
  "whistle" (`WRTameAll <order>`: every tame of yours within 30 m takes the order); the tame wheel orders one tame.
  The main path is picked on the main menu and the subclass at a boss altar; the rest all have screens or keys.
- Fixed on the way: a new file moved WRRaids.cpp into another unity file, where its `using namespace` put its state
  `G` beside other files' locals named `G` (C4459): it's `RaidState` now.

From checking the build plan's first playable against the game (Raven: "is the first playable done ... with building?"):
everything in its Building row was in but "doors and code locks", whose codes only the console set or entered
(`WRSetCode` / `WRCode`), so a player couldn't lock a door at all. The dedicated server, the other gap, is on hold
(Raven).

- **A keypad on code-lock doors** (the reinforced door; new screen `WRUIDoor.cpp`, `EWRMenu::Door`). E on a locked door
  that isn't yours brings it up: the prompt says "Enter code". Four digits by click or by the number keys (number row or
  pad), Back / Backspace, Clear / Delete, **Unlock** or Enter. A wrong code shakes the digits ("Wrong code"); the right one
  opens the door and closes the keypad, and the door is yours to open (and shut) from then on, until its code changes.
- **Your own door: hold E** (0.35 s, `ui.doorHoldSeconds`) for its keypad; a tap still opens or shuts it. The prompt
  says "Open · Hold: code lock". Type four digits and **Set code and lock**; **Remove lock** takes it off ("anyone can
  open it"). The same for your clan's doors. Owner and clan are known from the replicated player states, so the hold
  and the prompt work on a friend's machine too; the server decides as before.
- Server: `setcode` / `code` / new `clearcode` take the door's spot (`code 4821 X Y Z`: the keypad's own door, not just
  the nearest piece), the right code opens the door, and `AWRBuildPiece::UnlockedFor` (who has entered it) replicates
  so the prompt and E know who may open it. Every attempt is logged (`DOOR <who> <cmd> at <spot>: <result>`).
- Testing: `WRKey <key> hold <seconds>` holds a key down. New `Tools/doortest.ps1` (alltests `door`, 14 checks, all
  pass): a host with no window and a friend at 1440x900 by real keys and clicks: the host's door, a wrong code by keys
  and the right one by clicks; the friend's own door locked by a held E and keys, the host kept out (his E brings up its
  keypad), a tap still opening it for its owner, the lock removed. buildtest's raider now sends `WRCmd interact` for
  the server's door rules (its E brings up the keypad now). unit, build, survival, house, menus, base and flicker pass.

## 0.7.0: creature raids, crafting time, far views

**Released 2026-11-08** as [v0.7.0](https://github.com/RavenArcher17/Survival-Game/releases/tag/v0.7.0) (Latest; commit
6ac25f3, `C:\Dev\WildreachBuild7`, the Setup's SHA-256 on GitHub the same as the local file's; notes
`Docs/release-notes/v0.7.0.md`). It carries 0.6.3's base fixes too, which never went out on their own. The plan Raven approved after 0.6.3: creature raids, crafting time with station queues, far views, ash-grey
volcanic shrubs, ice rebuilt like the lava. All done but the shrubs, which still hang the GPU and stay green (Raven:
"leave the shrubs green if it's a problem"). Then a polish pass, and boss fights from Raven's play.

- **Bosses chase you, and walk home instead of jumping there** (`AWRBoss::ChaseRadius`, tuning.json `bosses`). Raven:
  "the radius is too small and it's very hard to fight a boss because it can't walk far and it glitches back or doesn't
  pursue". A boss only fought within its arena's floor (`arenaRadius`, 30 m for a major boss, 22 m for a mini one):
  past it, it stopped coming after you, and 8 s with nobody inside it teleported home at full health. Now it chases and
  counts fighters within `chaseRadiusMajor` 90 m / `chaseRadiusMini` 65 m of home (flat distance; the floor stays for
  floods and props). With nobody there for `resetSeconds` it still resets, but walks (or flies) home; only one that
  isn't home after `returnStuckSeconds` (25) is put back. On its way home it only wakes for someone it may fight.
  New `Tools/bosschasetest.ps1` (alltests `bosschase`, 5 checks): Grimjaw follows the player 35 m from home and keeps
  fighting, then resets with them 200 m off and walks home, full health, no teleport. Dev command `bossinfo`.
- **The raid tracker** (`AWRPlayerController::ClientRaidTrack`, `WRUIHud` under the level plate): while a raid is on
  your claim, "Raid on your base" with a clock: "5 coming from the east" until they come, then "4 of 5 raiders left"
  with a bar, until it's over. Sent each raid step to everyone of the claim; it goes when the updates stop.
- **The raid card no longer has a notice showing through it.** The warning came as a notice and a card in the same
  place; the card carries it alone now. And any notice that comes while a card or banner is up (a boss's, a level-up)
  steps down under it instead of sitting behind it ("Your 8 Copper ingot are done" did, in the friend's test).
  The flow screen's toasts move down under the raid tracker while it's up.
- **Shared stations: whose order is whose.** In the forge's strip someone else's order says "Mason's order", and its
  **Cancel** shows only when you may cancel it (yours, or any at your own or your clan's station: the server's rule).
- **The Crafting tab at 4:3 and 5:4:** cards go two a row when three would be too narrow for their names ("Bronze ingot"
  ran under its lock).
- **Two-player testing**: bots keep in step by chat (`waitchat <text>` waits for a chat line). New
  `Tools/cooptest.ps1` (alltests `coop`, 12 checks, all pass): Mason hosts (no window) and builds a base, Bravo joins in
  a 1024x768 window and plays by clicks: Bravo's 8 ingots and Mason's 2 swords on one forge (Bravo sees Mason's order
  without Cancel, then with it once in Mason's clan; each one's things to their own bag or the tray), then a raid with
  Bravo getting the card, the tracker coming and counting, and "Raid over" when Mason kills them.

Checked before release, on commit e6c4fe2:
- the full suite: 36 of 37 passed; `menus`' host hit the known GPU hang (`DXGI_ERROR_DEVICE_HUNG`, VSM Nanite
  `NodeAndClusterCull`, two game windows on the GPU) and passed run alone, so all 37 pass;
- the packaged build (`C:\Dev\WildreachBuild7`, Setup 1,682 MB, 667 files, 16 changed from 0.6.2): a clean install
  from it matches the build in every file; **0.6.2 with its updater** (four connections) and **0.6.1 with its updater**
  each fetched only what changed, 236 MB, all 667 files right, the save kept, nothing left over, the new updater in
  place (a local stand-in for GitHub serving the Setup);
- the packaged game, updated from 0.6.2: crafttimetest's steps by clicks (10 of 10 on its own log) and raidtest's (14
  of 14); a copy of Raven's "playtest 0.6.0" world loads from the main menu (14 pieces, 368 animals, raids "rare", all
  257 landscape pieces, the Claim tab showing the totem and the Hearth), no errors. Raven's real worlds untouched.

- **Ash-grey volcanic shrubs: retried, still off.** The plan was to try `world.ashCoatMin` 0.85 again, since the hang
  it gave in 0.4 (4 of 4 benchmark runs) looked like the Nanite tessellation one fixed in 0.5.0. It isn't: with it, 2 of
  3 Epic runs hung (`DXGI_ERROR_DEVICE_HUNG` in the virtual shadow maps' Nanite `NodeAndClusterCull`), and the 5 runs
  without it the same day were clean (Docs/PERFORMANCE.md). It stays at 0; greying them needs another way than the
  pack's snow coat (the note in `WRWorldDressing.cpp`).

- **The ice, rebuilt like the lava.** It was flat 6 m squares (the hazard cells, 13,576 of them) floating 20 cm over the
  ground. Now it's a sheet on its own 2 m grid (`hazards.iceGrid` in `Data/island_dressing.json`, made by
  `Tools/terrain/dressing.mjs` from the same cells: a distance pass gives how far inside the edge each point is, with a
  ragged, noisy rim; 134,424 points), a thin skin over the ground that sinks under it at the rim, drawn in 454 chunks
  that each cull alone (`AWRDressing::BuildIceSheet`, sharing the lava's `BuildGridSheet`). `M_Ice` (rebuilt by
  `build_terrain_materials.py`, `WR_MATERIALS=ice`) is glassier: deep teal-blue and clear where it's thick, frosted at the
  rim, a mirror-smooth top (roughness 0.03, specular 0.8) with faint frozen ripples, a cool sheen at grazing angles, and
  the lava's far lift. What's slippery is still the 6 m cells, so play is as before. Checked in pictures from above, the
  side and low, by day, dusk and night, on a river and the glacier ring. Everything else in the dressing file is
  byte-for-byte what it was.

- **Far views: a friend who joins sees the whole island, as the host does.** A server loads every cell of the map
  (server streaming is off), so the host always had the whole island; a player who joined loaded the ground within
  `world.streamingRangeScale` x 256 m, 1 km at x4. Standing 1.3 km west of the middle, a friend had 59 of the 257
  landscape pieces and the far peaks were missing from their view (the host, at the same spot, had them all). x24 (6 km,
  the whole island from anywhere: 5.7 km corner to corner) is the default now. Benchmarked on Epic, a joined client:
  8.33 ms / p99 10.7 / 4,361 MB at x4, 8.38 ms / p99 10.7 / 4,654 MB at x24, and nothing left to stream in after the
  2.5 km move (Docs/PERFORMANCE.md). HLODs aren't needed for it. New `WRStreaming` logs what this machine has loaded;
  worldstest checks the friend has all 257 pieces.
- **A crash when the host changes the world's settings, fixed.** The animation workers read two tuning numbers
  (`anim.footMaxDrop` / `footMaxRaise`, not in tuning.json, so the fallbacks) through `FWRTuning::Num`, which adds a
  missing key to its warn-once set: two threads adding at once, or the host's settings change reloading the tuning at
  that moment, corrupted it (`Assertion failed: Index>=0 && Index<NumBits` in a TSet, the worlds test's host, a friend
  in the game). They're read on the game thread now (`FWRAnimFrame::FootMaxDrop / FootMaxRaise`), and `Num` only keeps
  that set on the game thread. An old race, not new in 0.7.

- **Crafting time with a queue at each station** (`AWRStation::Queue` / `Output`, tuning.json `craft`). A station's
  recipe now takes its time (recipes.json `seconds`, 2-7 s, there since the first drafts but read by nothing) over the
  world's crafting speed (`server.craftMultiplier`, also read by nothing until now: 2x in Casual co-op and Playtest, so
  1-3.5 s). Craft with a quantity is one order: its inputs are taken when it's ordered, and the station makes them one
  after another. It keeps going with nobody at it; each one goes into its maker's bag while they're within 20 m, else
  into the station's tray (8 slots). With no room for it, it waits. Up to 6 orders a station, 50 of one recipe an
  order; a broken Hearth stops them where they are. Hand recipes stay instant.
  - The Crafting tab: the details say how long ("Takes 1 s each: 5 s for 5. It keeps going if you walk off."); under the
    cards, a strip with the station's orders (the first with its bar, "4 of 5"), each with **Cancel**, and what's
    **Ready** in the tray with **Take all**. A notice when an order you walked off from is done.
  - Cancel gives back what wasn't made (the one under way too), to its maker or the base's owner and clan; what doesn't
    fit lands in a bag at the station. A station smashed or demolished leaves its tray and its orders' materials in a bag.
  - The quality roll, perks and double brews use the maker's skill when they ordered it, so a queue finishes the same
    after they've walked off or logged out (skill XP comes as each one is made, while they're on). Saved with the
    station (`queue`, `tray` in its piece in world.json); the one under way keeps the time it had left.
  - `FWRCrafting::Make` is split into `Shortfall` / `TakeInputs` / `HandOf` / `MakeOne`, shared by the queue and the
    instant path (`craft.timeScale` 0: crafttest and survivaltest run that way, as they test what's made). New
    commands `craft <id> <element> <times>`, `craftcancel <n>`, `crafttake`, and `saveworld` (tests).
  - `Tools/crafttimetest.ps1` (alltests `crafttime`, 10 checks, all pass): by clicks at a forge, five ingots one at a
    time about a second apart into the bag, ten more walked off from going into the tray with the notice, Take all,
    two swords cancelled with their materials back, and an order under way saved with its forge.

- **Creature raids** (new `WRRaids.cpp/.h`, numbers in tuning.json `raid`). The world setting "Creature raids" (Off /
  Rare / Normal / Frequent; `server.raids`, already in every preset but read by nothing until now) is on the world
  settings screens (new world and Esc > World): a claim's raid comes every 72 / 24 / 12 game hours or so (give or take
  a quarter), counted per claim from when it's first seen (`AWRClaimTotem::NextRaidHours`, saved with the totem as
  `nextRaid`; claims from older saves get their first one interval after this update loads them).
  - Only while someone of the claim (its owner or their clan) is home: a due raid waits until one of them is within
    250 m of the totem (`raid.homeRange`), since creatures only exist near players. Nobody's base is raided while
    they're away, and a raid ends (the rest leave) if everyone of the claim goes offline.
  - A minute's warning (`raid.warnSeconds`) to everyone of the claim who's on, wherever they are: a card like a boss's
    with the raiders' portrait ("RAID / CINDERFANGS / 5 Cinderfangs are coming for your base from the east, in 60 s")
    and a notice. Then they come from 30 m outside the claim's edge, on dry ground.
  - Who: the claim's region's hunters (`Data/spawn_regions.json` new `raiders`: Cinderfangs in the volcanic lowland,
    Cinderfangs and Scorchwings in the midland, Magmaws and Cinderfangs in the highland; Gloomhowls, Glacimaws, Rimeclaws
    on the tundra side), rolled by weight. How many: 3 points plus 2 per Hearth level (no Hearth: 3; a new Hearth at
    level 1: 5; level 3: 9), a lowland hunter costing 1, midland 2, highland 3 (`WRRaids::Plan`).
  - What they do (`AWRCreatureAI::TickRaid`): each goes for the nearest piece of the claim (foundations and the totem
    count as further off, so walls, doors, chests and stations go first; a broken Hearth is left alone) and bites it:
    its bite x 1.5 every 1.6 s (a Cinderfang: 18), with the bite's wind-up and its dust or splinters. Anyone who comes
    near is attacked as any hunter would. They never sleep or go after prey, and their leash runs from the base.
  - The end: all killed ("Raid over: you held them off, 2 pieces lost"), or after 6 minutes the rest walk off and are
    taken away out of sight. The claim's next raid is then one interval away. A raid in progress isn't saved.
  - Testing: `WRCmd raid now [warn s] [from bearing] | due | status | plan | end`.
- **A broken chest leaves what it held in a bag** (`AWRLootBag::Spill`, `building.spillMinutes` 30, anyone's to take).
  A chest smashed, demolished or decayed used to take everything in it with it.
- Tests: `Tools/raidtest.ps1` (alltests `raid`, 14 checks, all pass): the setting read, the first raid an interval
  away, the plan by Hearth level, a raid from the east (the card and notice, 5 Cinderfangs for the level 1 Hearth, 24
  bites, the chest broken first and its things in a bag, the player bitten on walking in, killed: held, next scheduled),
  a due raid waiting while the player is 400 m off and coming when they're back, timing out and the rest taken away, and
  the next raid saved with the claim. Automation `Wildreach.Raids.Plan` / `.Regions`. worldstest clicks "Frequent" on
  a new world's form and finds `"raids": "frequent"` in its settings.json.

## 0.6.3: your base (the Hearth found, repaired; chest names, waypoints)

**Not released on its own: it goes out in 0.7.0** (its notes, `Docs/release-notes/v0.6.3.md`, are folded into 0.7.0's).
From Raven's play of 0.6.2: "there was nowhere I saw to
build the Hearth or upgrade it". The build bar's card row was a horizontal scroll box exactly three cards wide with a
4 px scroll bar; the Stations tab had eight cards and the Hearth was the eighth (the claim totem the seventh), so neither
was ever on screen. Most tabs overflowed the same way (stone walls, floors, roofs). No test caught it: every test placed
the Hearth by command (`WRGhost hearth`), never through the bar.

- **Build bar** (`WRUIBuild.cpp`): a **Claim** tab holds the claim totem and the Hearth. The cards go a page of three at
  a time (`PerPage`): round ‹ › arrows on the row's ends, level with the pictures (shown only when there's a page that
  way), the mouse wheel over the cards (`SWheelArea`), and a "4–6 of 6" tag on the row's top edge. Placing a piece turns
  the row to its page. The tab strip shrinks to fit on narrow screens (`SFitWidth`; at 16:10 the eleven tabs ran into the
  Demolish button, and SScaleBox's ScaleToFitX only clipped them: it sizes from the last frame's paint geometry and
  never scaled down here). The Hearth's card says "E on it: feed it major bosses' cores".
- **First-claim hint** (`FWRFlow::CheckHints`, id `hearth`): standing in your own claim with no Hearth covering it, "Your
  claim is up. Build a Hearth in it (build menu, Claim tab), then E on it: boss cores raise every station's tier."
- **A broken Hearth stays and can be repaired.** The Hearth's build piece took the damage and was destroyed the moment
  it reached 0, cores and all; the Hearth actor's own "broken" state was never seen, and `AWRHearth::Repair` was never
  called (the map even said "repair it to craft"). Now the piece stops at 0 and the Hearth's health follows the piece's
  (`SetHealthFraction`; loaded from the saved `hp` too), so a broken Hearth stands, stops its stations and keeps its
  cores. The Hearth screen has **Repair** under its health while it's damaged: `hearthrepair` → `AWRHearth::RepairFor`,
  half the piece's build cost scaled by the damage (`hearth.repairShare` 0.5; 15 stone + 3 copper ingots when broken),
  owner and clan only.
- **Chest names**: `AWRBuildPiece::CustomName` (replicated, saved as `"name"`), `chestname <words>` (24 characters,
  owner and clan), the chest screen's **Rename** opens a name box over the screen that takes the keyboard (UI only, as
  chat does; focus a frame after it opens, or the Rename button takes it back), Enter / Save / Esc / Cancel.
- **Map waypoints**: right-click the journal map (`WRUIMap::SetWaypoint`; right-click it again clears it); a brass pin
  with its distance on the map and on the HUD compass, waiting at the compass's end with an arrow when it's behind you.
  This client's own, for the world it was set in (not saved). The map's controls row lists it.
- **Your base on the map from anywhere**: claim totems and Hearths (and their build pieces) are `bAlwaysRelevant`, so a
  friend's own Hearth and claim reach them across the island (they replicated only within 150 m and dropped off the
  map). The map shows someone else's claim only within 150 m, as before.
- Testing: `WRMouseClick ... once` (no take-back click first: a second click would undo a toggle like the waypoint).
  New `Tools/basetest.ps1` (alltests `base`, 12 checks) does all of the above by real keys and clicks as the host at
  1440x900, 16:10: 12 of 12 pass.

Checked on the packaged build (`C:\Dev\WildreachBuild6`, Setup 1,681 MB, 667 files, 9 changed from 0.6.2) against a local
stand-in for GitHub serving its Setup:
- a clean install from it matches the build in all 667 files;
- **0.6.2 with its updater** (four connections): 9 of 667 files changed, **231 MB**, all 667 files right, the save kept,
  no working files left, the new updater in place; **0.6.1 with its updater**: 12 files changed, the same 231 MB, all right;
- the packaged game, updated from 0.6.1, passes basetest's 12 checks on its own client log (the same steps by keys and
  clicks), and loads a copy of Raven's "playtest 0.6.0" world from the main menu (14 pieces, 154 packs, the Claim tab
  showing the totem and the Hearth). The only error is the engine's known PSO-precache ensure on the frame Play is
  clicked. Raven's real worlds untouched;
- the full suite on this code: 30 of 33 passed; the three that failed in the loaded run all passed run alone (`menus` 12
  checks, `flow` 22, `roam` 25), so every test passes. The `menus` host's GPU hung (`DXGI_ERROR_DEVICE_HUNG`) 5 s after
  the friend joined, with two game windows on the GPU: not the 0.5.0 hang (Nanite tessellation's `PatchSplit`) but the
  virtual shadow maps' Nanite `NodeAndClusterCull`, the same place as all 7 earlier hangs since 0.5.0 (`menus` on 11-04,
  the creature-video, size-check and portrait tools), every time with the GPU heavily loaded. Not new in 0.6.3; not
  looked into yet.

## 0.6.2: updates download over four connections

**Released 2026-11-07** as [v0.6.2](https://github.com/RavenArcher17/Survival-Game/releases/tag/v0.6.2) (Latest; commit
16984a9, `C:\Dev\WildreachBuild5`). A copy of 0.6.1 updated itself from the real release in 32 s (235 MB, 12 of 667
files, all 667 right, the save kept, nothing left over). The first release players on 0.6.1 get as a small update.
Before release, checked on the real build against a local stand-in for GitHub serving its Setup (1,681 MB, 667 files;
the new one is `Data/spawn_regions.json`):
- a clean install from it matches the build in all 667 files;
- **0.6.1 with its own updater** (what players have): **230 MB** (12 of 667 files changed), 13 s here, all 667 files right,
  the save kept, no working files left, and the new updater in place;
- **0.6.0 with its updater** (Raven's install): the whole Setup, as that updater always does, all 667 files right;
- the packaged game on a copy of Raven's "playtest 0.6.0" world (saved by 0.6.0: 154 packs, 467 animals, packs up to 11)
  loaded as 368 animals, every pack in a region; over a couple of minutes a periodic check added a Magmaw to the volcanic
  highland (6 of 7) and the regions over target thinned; saved as 149 packs, 363 animals, none over 4. Island (never
  played with wildlife) and a new world each filled every region (348 and 351 animals). The only error in the logs is the
  engine's known PSO-precache ensure on the frame Play is clicked. Raven's real worlds untouched.
- the full suite (`Tools/alltests.ps1`) on this build: 30 of 32 passed; the two that failed in the loaded run both passed
  run alone (`worlds` 31 checks, `updater` 44 checks), so every test passes.

GitHub gave this machine about 140 KB/s a connection when 0.6.1 came down this morning (22 minutes for 234 MB), and four
connections at once each got the same.

- **The updater now downloads over 4 connections at once** (`Tools/installer/WildreachUpdater.cs`, `Connections`). The
  changed blocks go in runs of no more than 8 MB, so one big changed file (the game's exe) is shared out too, and four
  threads take the next run as they finish. A dropped connection still picks up at the block it was on.
- **The whole Setup comes down in parts as well** (8 MB each, written into place) whenever the small way only wasn't worth
  it (no index, or over 80% changed). If parts of the Setup came down wrong or the server won't do partial downloads, it
  still asks for the whole file in one go. The Setup checks itself when it runs, as before.
- .NET's default of two connections to a server is raised to eight.
- **Measured:** GitHub at 1, 4 and 8 connections this afternoon: 5.5, 16.9 and 11.6 MB/s in all, so four, not eight. The
  real update off GitHub (a copy of 0.6.0 to v0.6.1, 35 parts) came out matching the 0.6.1 build in all 666 files. This
  afternoon GitHub was quick enough that the line was the limit: the old updater and the new one both took 27 s. With
  every connection held back, as GitHub does at a busy time (the offline test, each about 1.4 MB/s), the four together
  went 3.3 times as fast as one: 4,789 KB/s.
- `Tools/updatertest.ps1` (44 checks, all pass): the small update stays at 4 connections or fewer, the whole Setup in parts
  (with a dropped connection in the middle), and every connection held back.

## 0.6.2: wildlife spawns by region

Raven asked for spawning that works like ARK's ("define regions, give each a weighted creature list plus a population
target, and run a periodic check that refills missing slots away from players and structures"), and small packs: "small
packs like 3-4 feel normal for pack animals".

- **Regions** (`Data/spawn_regions.json`, new): the island's two sides, each in its three bands (lowland, midland, highland),
  so six. Each has a population target and its creatures, each with a weight (the chance a new pack is of that kind). The
  weights are the old site counts, so the mix is as before; the targets are those sites times the new pack sizes: volcanic
  133 / 57 / 7 and tundra 74 / 66 / 7 (low / mid / high), 344 animals in about the same 156 packs. A region can also be cut
  down to a box (`area`), for a valley of its own later. `server.creatureNumbers` still scales every target.
- **A new world fills every region** to its target, each pack's kind rolled by weight, somewhere that kind can live (its
  ground on the walk map, clear of the camps).
- **The periodic check** replaces breeding and wandering in: every `wildlife.spawnCheckSeconds` (60) a region short of its
  target gets up to `wildlife.spawnPacksPerCheck` (2) new packs, never within `wildlife.spawnAwayFromPlayers` (300 m) of a
  player, `wildlife.spawnAwayFromBuildings` (100 m) of anything built, or in a land claim. Each one is logged
  (`WILDLIFE spawned ashstrider x3 in volcanic_lowland at ...; 412 m from a player, nothing built`), and the step log has
  each region's count against its target. A region over target (creature numbers turned down) still thins out of sight.
- **A pack belongs to its region** wherever it roams (saved as `region` in `wildlife.json`), so a herd that's wiped out is
  made up for by a new pack somewhere else in that region, not by the survivors breeding back. A pack that's down to none
  is gone, burrowers too.
- **Small packs** (`creatures.json` `pack`): Cinderfang, Gloomhowl, Ashstrider, Emberhorn and Frostantler 3-4 (they were up
  to 6, 7, 12, 8 and 8); Basaltback, Woolly Drudge, Glowmoth, Pumicehog and Snowpuff 1-3; Kilnmite and Rimeshell 2-3;
  Magmaw, Rimeclaw, Scorchwing and Aurora Fox 1-2; Glacimaw alone. Nothing wild comes in more than 4.
- **Old worlds:** a pack saved bigger than its kind allows now is cut down to the most it can be, and a pack with no region
  joins the one for its kind where it stands. The regions then make up any shortfall with new small packs.
- `wildlife.refillPerHour` and `wildlife.arriveDistance` are gone. `Data/island_spawns.json` stays as reference ground (the
  walk map and the tests stand on its sites).
- **Tests:** `Wildreach.World.SpawnRegions` (every region on its side and band, every wild kind in one, targets);
  `Wildreach.World.WalkMap` now wants packs of 4 or fewer. `Tools/roamtest.ps1` checks a new world against each region's
  target, pack sizes, kinds by region, an emptied region refilling (a player and a building in it), at most 2 packs a
  check, and the distances. `Tools/wildlifetest.ps1` seeds its two herds in a saved world; `Tools/rulestest.ps1` compares the
  share and the animals (the pack count is now only about in proportion).
- **Results:** unit 28/28, roam 25/25, wildlife 11/11, rules 8/8, water 13/13, gather 19/19, survival 25/25, ai 11/11,
  tame 10/10. A new world: 148 to 157 packs, 347 to 353 animals for a target of 344; packs x1 42-52, x2 35-41, x3 49-51,
  x4 16-21. Volcanic lowland emptied with a player in it refilled 0 to 133 in 33 checks, at most 2 packs a check, the
  nearest new pack 309 m from the player and 605 m from a building (600 m asked for the test). A copy of Raven's 0.6.0
  world (154 packs, 467 animals, 31 packs over 4) loaded as 368 animals, every pack in a region, no errors.

## 0.6.1: much smaller updates

Raven asked why an update is another 1.7 GB when the game updates itself. It was downloading the whole Setup every time.
**Released 2026-11-07 as [v0.6.1](https://github.com/RavenArcher17/Survival-Game/releases/tag/v0.6.1)** (Latest, the
same 1.7 GB `Wildreach-Setup.exe` for everyone this once, notes `Docs/release-notes/v0.6.1.md`; GitHub's digest matches the
build). Then the real thing, off GitHub: a copy of 0.6.0 with the new updater fetched **234 MB** (11 of 666 files changed)
and came out matching a clean 0.6.1 install file for file. It took 22 minutes: GitHub served this machine about 140 KB/s a
connection (another site, 2.2 MB/s), and four connections at once each got the same, so fetching in parallel would be about
four times quicker.

- **What actually changes between builds** (0.6.0 against 0.6.1, compared block by block): the content file, 1,383 MB, came
  out byte for byte the same. Nearly all of a code update is `Wildreach.exe` and `Wildreach.pdb`: one change shifts addresses
  all through them, so they're effectively new each time (120 MB and 112 MB compressed). Everything else is small.
- **The Setup is now its own patch source** (`Tools/installer/WildreachPack.cs`). Its game is no longer a zip: every file is
  cut into blocks of about 256 KB at places chosen by the bytes (content-defined chunking, so a change only disturbs the
  blocks around it, even when everything after it moves), each compressed and stored once, with an index and a footer on
  the end of the program. A release is still one file, with nothing else to upload, and a new player's install is the same
  as before. `Tools/installer/WildreachPackTool.cs` makes it, in under a minute.
- **The updater fetches only what's missing**, with exact-range requests to that same file. (GitHub's store serves those,
  through the redirect, but not "the last N bytes", so it asks the length first.) It cuts its own files the same way,
  downloads the blocks it hasn't got, builds each new file beside the old one and checks its hash, then swaps them in with
  `version.txt` last, so a copy that stops part way still says it's the old version and the next start finishes the job.
  Fetched blocks survive an interruption. Files a player made are never touched: only what's on the last version's
  `installed-files.txt` can be removed, and an index that names anything under a `Saved` folder is refused outright.
- **If the small way can't be done** (no partial downloads, a damaged block, an old-style Setup, or over 80% changed) it logs
  why and downloads the whole Setup as before. A file in use puts everything back and says so, without that download.
- **Measured on the real builds, each ending with all 666 files matching a clean install:** a code update (0.6.0 to 0.6.1)
  **235 MB** of 1,681 MB, 13 s here; a settings-only patch (one number in `tuning.json`) **295 KB**, of which 28 KB is the
  change and the rest the index. The real jump from 0.5.0 to 0.6.0, every creature rebuilt, would have been about 316 MB.
- **0.6.1 itself is still the full download,** because the updater every player has is the old one. That old updater was
  tested taking the new Setup, on the real build. Small updates start with the next release.
- **Old Setups no longer pile up.** Every full update left its 1.7 GB Setup in `%TEMP%\Wildreach-Update`: deleting it straight
  after it ran failed silently, most likely because a virus scanner was still reading it. The updater now clears that folder
  when it starts, so leftovers from 0.6.0 and earlier go too.
- `Tools/updatertest.ps1` now covers all of it: the small update, each fallback, a dropped connection, the updater killed part
  way, half swapped, a file in use, the updater and Setup from 0.6.0.

## 0.6.1: aiming and building feel

From Raven's first feedback after 0.6.0.

- **A crosshair**, always up: a dot and four short ticks at the middle of the screen, red over something hostile. Settings >
  Controls can turn it off (it still shows while aiming, placing or in first person). `ui.crosshairFoeRange`.
- **Spells go where it points.** Bolts flew parallel to the camera from the chest, so with the camera behind the shoulder
  they passed beside what you aimed at. They now leave the chest through the point under the crosshair
  (`AWRCharacter::CrosshairPoint`, which works on the server); Lava pool and Meteor land on it. 6 hits from 6 at 15 m.
- **Locked on, spells hit what's moving.** The lock lived only on the client, so the server just fired along a lagging
  camera. Now it knows (`ServerSetLock`): bolts aim ahead of where the target's going (`UWRCombatLibrary::LeadPoint`) and
  curve toward it (`AWRProjectile::HomeOn`; `spells.lockHoming`, less for other players so they can dodge). Lava pool lands
  under the target, Meteor where it'll be when it lands. At a player always running across at 15 m, turning back at each end
  of a 24 m lane: 7 to 10 bolts from 10 and 3 to 4 Meteors from 4; with the lead and the curve turned off
  (`aimtest.ps1 -NoAssist`) 1 bolt from 10 and 1 Meteor from 4.
- **Lock-on took things you couldn't see.** It never checked for buried burrowers, nor for anything in the way. Every
  volcanic cave has a buried Kilnmite colony (2 right in front of the camera in the cave tested), so it could turn the view
  to a bare patch of cave or the lava beside it. Only a host had this: a buried creature is hidden with no collision, so it's
  never sent to a client who joins. It now
  takes what's visible with a clear line (`CanSeeTarget`), nearest the crosshair rather than nearest you, and lets go if the
  target goes underground or stays out of sight (`camera.lockOn*`). What's locked gets four gold corners on screen: the new
  UI had no marker at all.
- **Pieces follow you.** The angle was set once, when you picked the piece. It now faces the way you look, plus however
  far you've turned it. Free (no grid under it), any angle: the rotate key turns it 15 degrees, held it spins, the wheel
  turns it 5 (`building.turnStep`, `spinSpeed`, `wheelStep`).
- **Snap has three settings.** F goes Grid, Fine, Off. Furniture on a foundation or floor now snaps to that piece's marks
  and sits square to it: 100 cm and quarter turns on the grid, 50 cm and eighths on the fine grid. The fine grid also takes
  walls on inner lines 100 cm apart and pillars on their crossings. Marks show on the piece you're aiming at.
- **A foundation placed at an angle has its own grid** (`FWRBuildRules::SnapInFrame`): walls, floors, furniture and
  neighbouring foundations line up with it, and the server accepts them (`IsSnappedIn`) with the same corner rules.
- **Ghosts have real shapes.** Stations, the Hearth, the totem and the chest show their real models and structure pieces
  their real planks, in the tint. Demolish's red copy of a station is its real shape too, not a box.
- **Reach counts from you, not the camera.** Looking past it, or up, a piece that goes where you aim comes down on the
  ground at the end of your reach and keeps following your look. With no ground under it (out over a drop) it's refused:
  a chest could be placed hanging in the air.
- **Tests:** `Tools/aimtest.ps1`, `Tools/buildaimtest.ps1` (in `alltests`), `Wildreach.Combat.LeadPoint`, more in
  `Wildreach.Building.Rules`. New commands: `WRLockOn`, `WRSnap`, `WRGhostInfo`, `WRGhostTurn`.

## 2026-11-06: version 0.6.0, a living island

Everything from Raven's Oct 31 review ships together: the creature pass, beds and waking on the map, worlds, world
settings and roaming wildlife (their sections follow). **Released 2026-11-06 as
[v0.6.0](https://github.com/RavenArcher17/Survival-Game/releases/tag/v0.6.0)** (Latest, `Wildreach-Setup.exe` 1.7 GB, notes
`Docs/release-notes/v0.6.0.md`): installed copies update themselves on their next start. These are the release checks and
what they turned up.

- **Death on the real island offered nowhere to wake, and Wake did nothing.** Found by playing the packaged game on a copy
  of Raven's save: the bot stayed dead for over 80 s. `WRBeds::CampsFor` misread `TSet::Add`'s second argument (it says
  whether the name was already there), so it dropped every camp on the island. Fixed, and Wake now brings you back at
  your start when there are no places at all, so nobody can be stuck dead. Every test had passed because the arena's
  starts share one name and the island preview used made-up places; `Tools/worldstest.ps1` now dies on the real island.
- **The menu's island has no roaming packs.** It's no world and saves nothing, so `WRWildlife::Start` leaves it alone. The
  map's own always-out pack still falls behind the menu until a game starts (`RESCUE` lines in the log, none in play).
  Older than 0.6 and nobody can see it, so it stays for now.
- **An old engine warning, not new.** One `Ensure condition failed ... bPSOPrecacheCalled` from `ULandscapeComponent` in
  the log on the frame you click Play, in the menu's world, which is thrown away the next frame. It costs about 0.25 s
  there and shows nothing. 0.5.0 does the same after the same wait at the menu.
- **The old save carries over** (run on a copy, the real one untouched): the first Host copied it into Island, listed as
  Played 28 Oct, with Raven's level 12 character on the Fire path and all 9 pieces. Their real bed could be set, was
  offered on the death map with three camps, and woke them 13 s after dying. Back at the list it read "Played today, 1
  min played". A new world from the same list started a fresh character.
- **Full suite on the final code:** 28 of 30, and the other two passed when run again alone. `mp` counted 98 movement
  corrections where it allows 90, as the first test while other work was running on the machine, and 69 alone (about
  what it has always been). `walk` now has no roaming packs: it checks the ground, and a Magmaw had caught the unarmed
  walker 1 km out and sent it back to a camp. That's the game working, but it failed the test by chance.
- **Real Windows mouse and keyboard** on the packaged build with no test flags, on a copy of the save. All of these worked,
  with nothing wrong in the log: hover and clicks on the menus and world list; the New world form (typing, preset tiles, a
  toggle, `+`, a dragged slider); walking, the camera, an attack, the ability wheel and the hotbar keys; items dragged in
  the bag and onto the hotbar; the journal's tabs; Esc > World with a dragged slider and Back to the preset; the build bar;
  the console; setting a bed with E; waking at a camp clicked on the map and at the bed clicked on the list; Main menu; a
  new world; Quit. Block on the right button was pressed but not confirmed, as no picture or log line shows it.
- **Installer:** `make_installer.ps1` now refuses a build that has been run, since it zips the whole folder and saves and
  logs would ship. Run tests from a copy. `package.ps1 -SkipEditorBuild` cooks with the editor as built, because
  UnrealBuildTool won't build the editor while another project's editor or `-game` run holds a Live Coding session.
- **Benchmark, quiet machine:** Epic 8.38 / 8.35 ms (119-120 fps; 0.5.0 was 8.34), Medium 5.44 / 5.56 ms, one 141 ms hitch
  in one Medium run. Server 2.37 ms as usual (29 animals in 8 packs; was 2.16), 8.35 ms with every pack out (432 in 156;
  was 6.46 with 328). With packs brought out at 600 m as a stress test: 10.9 ms (92 fps), 188 animals, the worst hitch
  1,073 ms at the start while they all load. No tuning changes.

## 0.6.0: wildlife that roams

From Raven's Oct 31 review: always a small pack standing still.

- **Packs live on when nobody is near** (`WRWildlife`). Each is a record that keeps its place, what it's doing, how many
  are left and how hurt they are. The server moves them every 20 s over a coarse map of where animals can walk
  (`Data/island_walk.json`, from `Tools/terrain/walkmap.mjs`: 32 m cells, the sea, steep ground, lava, arenas and caves).
- **You meet them where they've got to.** A player within 250 m brings a pack out at its record's position, doing what it
  was doing; when everyone has gone it's a record again. A pack in view keeps walking at its own pace with its creatures
  following it, and waits for any caught up in a fight, a hunt, a meal or running away.
- **By kind:** grazers drift between feeding grounds and rest when they sleep; predators keep a territory and go after the
  nearest prey they can reach when hungry, faster, by night unless they sleep through it; a few packs travel far
  (`wanderChance` in `creatures.json`: Basaltbacks, Woolly drudges, Aurora foxes, Scorchwings, some Emberhorns and
  Frostantlers); burrowers and colonies stay home. Everyone keeps to their side of the island and their elevation band,
  and clear of the camps, as the sites always did, so the strong ones don't walk into the starting areas.
- **Hunts nobody sees are settled by odds** (`huntChance`, on the size rule the creatures already hunt by): caught or
  missed, the prey runs. Tames are never touched.
- **Pack sizes vary**, from a lone animal or a pair to herds of 12 (`pack` in `creatures.json`), mostly small. About 470
  animals on the island, up from 328.
- **A death is a death:** a pack no longer replaces its dead a couple of minutes later. Numbers and wounds stay with the
  pack, wounds mend slowly, and numbers come back slowly (10% of a kind's share an hour) by breeding and by new packs
  wandering in out of sight, towards its share: its sites x its usual pack x the world's creature numbers.
- **Creature numbers** now means how many packs: more or fewer at the start of a new world, and a change later comes on
  slowly.
- **Saved with the world** (`wildlife.json`, each minute with the buildings). Without a `world.json` a world starts over,
  and so does its wildlife. A world from before this starts new packs at the sites.
- **A pack never comes out inside a land claim:** it comes out at the edge of it, and doesn't pick a goal inside one.
- **Map-placed packs and bosses** hold their place and replace their dead as before.
- **Tests:** `Tools/roamtest.ps1` (in `alltests`): a player stands still through two fast island days while packs travel,
  rest, hunt and breed around them, then a herd is watched walking at normal speed, a pack is thinned and hurt and stays
  so through a server restart, and one inside a claim comes out at its edge. `Wildreach.World.WalkMap`. Moving them all
  costs about 2 ms each step. New commands: `WRPacks`, `WRHurtPack`, `WRFaceHerd`.

## 0.6.0: world settings

From Raven's Oct 31 review: four presets existed, but only a command-line switch could pick one.

- **The New world form has the rules:** pick a preset on the left and tweak it on the right. Players (PvP, PvP in boss
  arenas, what happens to what you carry when you die, offline raid protection, clan size), Speeds (XP, gathering, taming,
  crops) and The world (day length, hunger and thirst, creature numbers, creature difficulty, building upkeep, boss
  respawn). Sliders with - and + for one step. Picking a preset sets them all to its values.
- **The host can change them while playing:** Esc > World (`SWRWorldPage`, only on the host's menu): the preset, the same
  rows, and Back to the preset. Changes are saved and in force a moment after the last one, go to everyone in the game, and
  other players get a notice when the host is done.
- **Saved with the world:** `settings.json` holds just the preset, or `"custom"` with the base and only what differs from
  it. A changed world shows **Custom** on the list. `FWRWorldSettings`, `WRWorlds::PresetSettings / ReadSettings /
  WriteSettings`; `AWRGameMode::ChangeWorldSettings`.
- **Four new settings reach the game:** `server.dayMinutes` (the clock keeps its time when it changes),
  `server.hungerMultiplier`, `server.creatureNumbers` (under 1x, that share of the wildlife sites; over 1x, bigger packs;
  from the next start of the world, until roaming wildlife replaces sites) and `server.creatureDifficulty` (health and
  damage of wild creatures and bosses as they appear; tames keep their own numbers).
- **Boss respawn** is read when a boss dies, so changing it in game counts from its next defeat.
- **Not on the screen, because nothing is behind them:** crafting speed (crafting is instant), bounties and raids (no such
  systems yet). Their preset values are still in `Data/server_presets.json`. The preset descriptions on the form no longer
  promise them.
- **A client now takes the host's settings whole** (`ImportServerSettings` clears its `server.*` first), so a setting put
  back to its default doesn't linger.
- **Tests:** `Tools/rulestest.ps1` (in `alltests`) plays the island three times with different `settings.json` and compares
  the clock, hunger and thirst, sites and creatures, creature and boss numbers. `worldstest` now also clicks the form's and
  Esc > World's steps, with a friend in the game who gets the new rules and a notice, and whose Esc menu has no World
  page (28 checks). New commands: `WRWheel` (the mouse wheel over a piece of text), `WRVitals`; `WRSpawn` logs what it made.

## 0.6.0: worlds

From Raven's Oct 31 review: only one world save, and characters, clans and settings shared by everything.

- **Each world is a folder**, `Saved/Worlds/<world>/` (`WRWorlds`): `info.json` (name, created, last played, play time,
  version), `settings.json` (what `ServerDB/server.json` was), `world.json` (buildings, tames, clock), `clans.json` and
  `players/`. Characters are per world: everyone starts fresh in a new one.
- **Host a game opens Choose a world** (`WRUIWorlds`): the worlds on this PC, last played first, each with its preset and
  when and how long it was played. **Play** (or a double click), **Rename**, **Delete** (asks first: Keep it / Yes, delete
  it) and **New world**: a name and a preset (PvE first, PvP, Casual co-op, Playtest), then **Create and play**. The last
  world played is picked next time. Joining is unchanged. The full settings screen comes next.
- **The old save moves over by itself:** the first time the list opens, `Saved/ServerDB` (`world_L_Island.json`, every
  character, clans, `server.json`) is copied into a world called **Island**, with its preset kept, and left in place as
  the backup (`Saved/Worlds/moved_from_ServerDB.txt` records it). Hosting without a world named does the same for L_Island.
- **The game picks its world at the start of each game** (`AWRGameMode::InitGame`): `?World=<id>` from the menu,
  `-wrworld=<id>` for tests and dedicated servers, else the map's name without `L_`. It reloads the settings and clans
  then, so a second world hosted in the same run gets its own.
- **The menu's island is no world any more:** it used to load and save `world_L_Island.json` behind the menu, and left a
  character file for every machine-named player. Now it loads and saves nothing (unless a test gives it `-wrworld`).
- **Worlds a server was only pointed at stay off the list** (no `info.json`): a dedicated server's, and all the tests'.
- **Tests:** `Tools/worldstest.ps1` (in `alltests`): one game window, by real clicks, through two worlds and back:
  separate buildings, characters and presets, rename, delete, play time, and the old save copied into Island. Every test
  script now keeps its own world folder; `survivaltest`, `housetest` and `skytest` get their own instead of sharing
  L_Island's. Bot commands take `@2:` (only in the second world this run enters), for runs that pass through the menu.
- **`uiflickertest` no longer sees flashes that aren't there:** it split its frames by the log's own frame counter, which
  can change part-way through a burst of lines, so one look at the Skills tab (136 lines) came out as two jumbled ones and
  failed. `WRUIText` now starts each look with a `UIFRAME` line.

## 0.6.0: beds and respawn

From Raven's Oct 31 review: a bed should be where you wake, and still be there after a restart.

- **Beds are saved** with the world (`sleepers` on each bed in `world_<name>.json`), and your chosen bed with you
  (`bed` in your player save), so a restart keeps both.
- **Placing a bed or bedroll sets it** ("Built bed. You'll wake here"); using one sets it again.
- **Choose where to wake on the map** (Raven: "you die and then you're looking at the map"): the death screen is the
  island map with every place you can wake on it (your beds, your clan's beds, your path's camps) and a red pin where
  you fell, framed around them; click one to pick it (a brass halo), or pick from the list beside it, which gives each
  one's distance and direction. Then press **Wake** ("Wake at your bed"): it works once the 10 s wait is over and you
  wake there, standing on top of the bed. No timer wakes you any more (`player.autoWakeSeconds` > 0 brings that back).
  The default pick is the bed you last set (or another of yours that's ready, else your camp). Names on the map step
  aside for each other; the map zooms up to 12x for beds close together. `WRFlow preview death` shows it with made-up
  beds and that side's camps.
- **Beds rest, bedrolls wear out**: a bed can't be woken at again for 60 s after you use it ("resting, N s" in the list);
  a bedroll is used up when you wake on it ("Your bedroll is worn out"). Both are in `Data/tuning.json` (`beds`).
- **Beds on the map**: a new legend row, "Beds · where you can wake", with your beds in brass and your clan's in frost.
- New `WRBeds.h/.cpp` holds it all; a bed that's destroyed drops out of everyone's list.
- `Tools/flowtest.ps1` has a second phase: restart the server, check the bed was saved, place a bedroll, die, click
  "Your bed" on the death screen's map, check nobody wakes until Wake is clicked, wake on the bed, then die again: the
  bed is resting, so you wake on the bedroll, which wears out (22 checks).
  Test bots can act while dead with a `dead:` prefix (`dead:WRClickMap Your bed`, `dead:WRClick Wake at`); otherwise a
  dead bot presses Wake as soon as it can. New `WRClickMap <name>` clicks a named place on whichever map is up.
- The server gives Wake a second's grace: its world clock runs a little behind the death screen's countdown.

## 0.6.0: better-looking creatures

Raven asked for better, more realistic creature movement and looks, keeping the design doc's fantasy, and reviewed
every creature from front and side pictures; this is the work so far (round 2 of their notes).

- **New creature animation** (`Tools/art/anim_creature.py`): feet planted while they bear weight (two-bone IK), the body
  rising, rolling and swaying with its legs, a steady head, a tail on springs, attacks that wind up and strike in a tenth
  of a second; gaits picked by size and speed (walk, trot or amble, gallop). On Cinderfang, Woolly drudge, Ashstrider,
  Frostantler, Aurora fox, Emberhorn, Basaltback and Rimeclaw. Front legs stand as straight columns under the shoulders
  and fold at the wrist (Raven: "an extra joint" on Cinderfang's and Ashstrider's front legs, Frostantler's "bend towards
  the back feet"); the back stays near level.
- **Four legs** unless the real animal has more: Woolly drudge and Cinderfang lost their middle pair (the Kilnmite keeps
  six). Cinderfang's front right leg, what was left of the sixth, is now a mirror of the front left.
- **Shapes** (`rig_quadruped.py`: `--mirror-leg`, `--straighten-front`, `--legs-longer/--legs-thicker`,
  `--head-forward`, `--widen`): Woolly drudge on longer, thicker legs (its chest no longer meets them); Basaltback's head
  out from under its shell; Glacimaw 40% longer (`rig_special.py --stretch`) and far bigger (`halfHeight` 95, reach 380);
  Rimeshell wider (`meshWiden` 1.3, new in `creatures.json`).
- **Surface detail** (`Tools/art/bake_detail.py`, a normal map and shaded colour baked on each model's UVs): scales all
  over Magmaw, feathers on Snowpuff, fur on the Aurora fox, whose hard green patches are now pale fur under a soft
  teal-to-violet aurora. `M_CreatureGlow` takes a normal map (`MI_<Name>Skin` for creatures with no glow).
- **Ember glow** that really glows (`M_CreatureGlow`) on Magmaw, Cinderfang, Basaltback and Emberhorn; the red attack
  wind-up glow is off (`telegraph.glow` 0: the pose and growl warn).
- **Gloomhowl looks ahead** instead of at the ground: `poseLift` in `creatures.json` turns named bones nose-up over every
  clip (its pack clips hang the head low).
- **Gloomhowl's eyes glow at night** (Raven's pick): its red irises (the Barghest's own glow map) light up as the
  daylight goes, out again at dawn and when it dies. New `nightGlow` in `creatures.json`: the creature's materials'
  `GlowStrength` rises to it with the dark (`1 - daylight`); `MI_Gloomhowl` keeps the iris's own colour.
- **Woolly drudge walks on pillars**: its front shoulders sat 15 cm behind its feet, so each step reached far ahead on a
  slant and the hoof curled under in the swing. Re-rigged with the shoulder over the foot and the front joint up inside
  the body (`rig_quadruped --front-elbow 0.42 --front-hip-x 0.12`, clips `--swing-foot level`); the narrow neck every
  leg had above its hoof (a wine-glass stem once the leg stood upright) filled out to the hoof's width.
- **Woolly drudge is a giant** (Raven: 3x): 5.2 m to the hump (`halfHeight` 258, `radius` 270), reach 420 (its face is
  ~2.6 m ahead of its middle); its stomp ring grows with it (9.6 m). The pale and grey fur tips round its ankles and the
  tip of its beard now take the brown of the fur around them (tusks and horns stay ivory).
- `creatureportraits.ps1 -Frame <sizes>`: a wider camera for giants (the frame's fixed margin shrinks beside them).
- **Frostantler's antlers end in tines** (Raven): each main beam ended in a fat club with a holed knob (a melted blob,
  an S-shaped lump from the side); both are now tall pointed tines, and the dark flecks in the antlers are ice. It is
  **twice the size** too: 3 m to the antler tips (`halfHeight` 150, `radius` 110), reach 300. The pale cyan stripe down
  each flank fades into its body, and the nubs hanging under its belly (a stray piece in the game) are gone.
- **Rimeshell loses its side fin**: the image model gave it a broad flat fin sticking out of its left side under the
  shell (not in its concept), which also put its body ~13 cm off-centre in the game. The fin now folds into a lip under
  the rim (mirrored from the clean side), the body sits in the middle, and the front shoulders sit over the feet
  (`rig_quadruped --front-hip-x 0.34`: its steps reached ahead on a slant).
- **Snowpuff's toes are bird-sized**: the image model gave its feet toes about twice as long as its legs are tall, which
  scissored along the ground like dark planks as it walked. They are now about as long as its shins, so it steps like a
  fowl.
- **Aurora fox stands and trots, with a real fox's brush**: its tail was a ball as wide as its hips resting on the
  ground, so the old rig took it for a foot and mixed up its legs: it crouched with its rump down and crawled. The tail
  is remade as a long brush that leaves the rump nearly level and droops in an arc, bushiest past the middle and closing
  to a point (its old surface and colours swept onto the new shape; where it had grown into the backs of the thighs
  it is cut free), and covered in 3200 fur locks combed toward the tip. Re-rigged on its four real legs with the
  shoulders over the paws, on the new animation (`anim_creature --build light --attack bite`).
- **`hair_locks.py --along`**: locks lie along a line in the side view instead of one way (a tail's fur combed toward
  its tip round the curve).
- **Creature films save a tenth of the frames** (Raven: "do you need to take hundreds of screenshots of the same
  frame?"): `WRRecord` takes windows of frames to keep (`first-last/step,...`; every frame's time is still logged), and
  `creaturevideo.ps1` keeps 88 of the 756 by default (`-Keep all` for every frame): the idle once a second, the walk
  and run every half second with a steady stretch of each at every 2nd frame (f126-161, f234-257), the bites every 4th,
  the ramp, flinches and death every 20th. A film is ~90 MB instead of ~1 GB and records in 30 s instead of ~170 s.
- **Vulkarn's right side is whole again**: the boss build cut out the faces where its right arm had been fused to its
  body, which left a hole down its flank under the armpit (the floor showed through it in every swing), and the skin
  round it, partly weighted to the arm, tore into strips that hung off its back. The hole is closed on the shape of its
  left flank (mirrored), in its skin colour, and the skin round it takes the left side's weights, mirrored
  (`WildreachArt/mixamo/bosses_r2/vulkarn/vk_fix.py` on the game model; rig and clips unchanged). And he's bigger
  (Raven): 6.5 m instead of 5.2 (halfHeight 325, radius 188; his attacks reach from his body's edge, so they grow too).
  His two small holes (a hand, a thigh) are really closed now: `bmesh.ops.holes_fill` had made nothing on them, so a
  face is built from each hole's corners in order. The hand's patch faced inward (the sky still showed through it from
  outside), so both small patches have a back side too.
- **The Obsidian Warden's holes closed, and it's 20% bigger** (Raven): the same boss build left holes under its left
  armpit and on the front of its left shoulder (where the image model's left arm met its body), and a few round its
  neck; the sky showed through its shoulder in some swings. Each is filled with one patch in the skin's colour, with a
  back side (`WildreachArt/mixamo/bosses_r2/obsidian_warden/ow_fix.py` on the game model; rig and clips unchanged).
  Nothing round them tears in any clip, and its walk, run, swings and death play clean. A check that looks through the
  model from 26 directions in four clips (`WildreachArt/mixamo/bosses_r2/seethru.py`) finds nothing see-through on
  Vulkarn and only two pinhead specks on the Warden in one idle; the light patch in its shadow is the sun through the
  gap between its bent arm and its body. halfHeight 204, radius 132 (was 170, 110).
- **Ignessa: a face, real hair, wings on her back, arms and legs that move** (Raven: hair "like actual hair", wings
  joined "by her shoulder blades", "her face looks messed up"). Her face was a blur of the concept's (dark rings for
  eyes, the mouth a round open O): the concept's face is now laid onto it from the front, lined up on the eyes and mouth
  and blended into her own skin. Her hair is 4500 thin locks over the old lump (`Tools/art/hair_locks.py`, which can
  now keep to one material: the built wings share its UV space). Her wings hung off the back of her hair at neck
  height; they now grow out of her back opposite her breasts (Raven: at the shoulders they still looked joined at her
  head), where her chest stands farthest forward (`--wing-z` to set it). She was one rigid piece (a body bone, a head, wings):
  `rig_special.py --body fae --wing` now gives her thighs, shins, feet, upper arms, forearms and hands: legs hang soft
  with pointed toes and trail behind her in flight, both hands draw back and thrust at the target in her attack, arms
  fling out as she falls. Her upright body bone had no roll, so every lean (the lunge, the flight, the fall) tipped her
  sideways: it leans forward and back now. Her flame trousers were flat boards (16 x 11 cm, hip to ankle): deepened to
  round legs, and the concept's white background flecks on her legs and hands painted out
  (`WildreachArt/out/ignessa_v3/ig_fix.py`). Then her head "looked like a mess" (Raven): locks grew out of her crown
  and hung over her forehead, and the crown (a fan standing up from her hairline) was painted with hair streaks and
  white blobs. The crown is one fiery piece now, ember red to flame-yellow tips, and hair grows only behind it, at her
  temples and down her back. Then the crown was "just a flat piece on her head" (Raven): the image model stood it up as
  a flat fan in front of her head (2 cm thick). It is bent round her head into a circlet now, from her brow back to her
  temples, its outer spikes at her sides; the hair on top grows from just behind its ring. And its colours match her
  wings so it stands out of her red hair (Raven): the wing picture's orange at its foot through gold to pale cream at
  the tips, with dark vein lines up its lower half. Size unchanged (halfHeight 110: 2.2 m to the crown).
- **Grimjaw's holes closed**: the same boss build left seven holes (both shoulders, under the left arm, one at his
  hip strap); the floor showed through his shoulder in every step of his walk, and the see-through check found 110 to
  160 spots per clip. Each is filled with a patch and a back side (`ow_fix.py --around 3`: his holes' edges are darker
  than his skin, so the patch takes the skin a few edges out from the hole; with the edge's own colour they came out
  as dark blue blotches). The check finds nothing see-through on him now. The dark shape that crosses his back in his
  swipe is his own raised arm's shadow. Walk, run, swipes, jump attack and death play clean.
- **Grimjaw 30% bigger, and his back cleaned up** (Raven: "his rags/back area is weird"): halfHeight 208, radius 130
  (was 160, 100). The image model made his seat and the back of his fur loincloth one boxy block, its top edge a ledge
  jutting 25 cm past his lower back: it is drawn in to a rounded rump that tapers to his thighs, and its lower half
  partly follows his thighs so it swings with his legs. What looked like dark metal plates on his flanks and shoulder
  were faces left by the boss build's cut with their UVs stretched across a strip of the texture; every face stretched
  like that (245) takes its neighbour's colour. The pale, whitish tatters at the loincloth's hem take the fur's brown
  (the concept's fur is dark to its tips). `WildreachArt/mixamo/bosses_r2/grimjaw/gj_fix.py` on the hole-filled
  model; rig and clips unchanged, nothing see-through.
- **Grimjaw's fur is real fur, his skin one blue, the dark patch on his back mostly gone** (Raven: "the dark patch on
  his back looks off and his rags still don't look right"). His fur pieces (loincloth, forearm cuffs, shin wraps)
  were faceted brown lumps with fur painted on: 6000 brown locks grow on them now (`hair_locks.py --mixamo`, which
  exports the way the Mixamo bosses are built). His skin came in two blues, pale over his shoulders and upper back and
  dark below with a torn edge between (a ragged vest): both are moved to their middle, each keeping its own detail.
  The dark oval on his back while he punched or swiped was a shadow (it goes with shadows off) from a ridge his
  shoulder skin bunched into. The cause: the rig gave his HEAD bone the skin of his trapezius and upper back (up to 94%,
  64 cm out from his head), so every move of his head dragged his back and shoulders into creases and puckers. Outside
  his head's own outline that hold now goes to his shoulders, neck and upper spine, the shoulder weights are smoothed,
  and his upper back and shoulders are smoothed in shape and paint (Raven circled them: "can we smooth this section
  out"). The oval is gone and his back reads as smooth muscle. His hole patches are now domed on the skin round them
  (`ow_fix.py --dome`) instead of one flat face each, and the shadow painted in his armpits is gone.
- **Vulkarn and the Obsidian Warden checked for Grimjaw's faults** (Raven): neither rig ties back or shoulder skin to
  the head (Vulkarn's head bone holds no skin; the Warden's only its head). Both had faces with their UVs stretched
  across a strip of the texture: 127 on Vulkarn, 509 on the Warden (on its shoulder plates, chest and back), which
  showed as faint smears and amber flecks on its dark armour. Each takes its neighbour's texel
  (`WildreachArt/mixamo/bosses_r2/stretch_fix.py`); rig, shape and clips unchanged, both re-filmed clean.
- **The Pale Hunter: whiskers off, re-rigged, a real bite**: its whiskers were a spray of thin wire loops off its
  muzzle (grey plates either side of its mouth in the game): cut out and the roots closed
  (`WildreachArt/out/pale_hunter_v2/ph_fix.py`; small flat stubs are left at the mouth corners). It ran on its October
  rig, whose bite was a slight dip of the head and whose new walk folded the front paws up: re-rigged with the front
  joint high inside the body and the shoulders over the paws (`rig_quadruped.py --head +x --front-elbow 0.4
  --front-hip-x 0.32`), clips from `anim_creature.py --build light --attack bite` (a trot, a gallop, a head strike).
  `anim_creature.py` could not find a boss (the `_bosses` divider in creatures.json has no id): fixed. What looked like a
  see-through sheet under its belly is the pale blue paint of a fold of its skin, so the shape is kept. Size unchanged
  (halfHeight 90).
- **Leftovers tidied** (Raven): the Pale Hunter's flat whisker stubs at the mouth corners and the tufts over its eyes
  are smoothed back into its face (`pale_hunter_v2/ph_smooth.py`; cutting them harder opened dark holes); the notch at
  the back of Grimjaw's neck is smoothed with his back (his nape is in the smoothing, his beard and throat kept); the
  Obsidian Warden's orange cracks glow at night (`MI_Obsidian_wardenGlow`, fire glow 7: they were only painted); the
  stray lock that stood out at each of Ignessa's temples is gone. The Aurora fox's tail was already remade as a brush
  on Nov 3 and is left as it is.
- **The food chain at the new sizes** (Raven: keep the size rule; a hand-drawn web of who-eats-whom was too
  confusing): checked once every creature's size was set. Nothing hunts the two herd giants (Basaltback, Woolly
  drudge), every hunter has prey on its own side, and packs still take an Emberhorn. One pairing was wrong: the small
  Scorchwing could take a 2 m Ashstrider (exactly at its limit). A lone hunter's prey limit is now 1.25 times its own
  width (was 1.3; `creatureAI.preySizeRatio`), which removes that pairing and changes nothing else; packs keep 2.
- **Skaldrith, twice the size, on its feet on slopes, in frost colours** (Raven): halfHeight 360, radius 340 (its back
  about twice the survivor's height). Its body stayed level on a slope with its feet in the air or in the ground (the
  pack dragon's skeleton wasn't one the feet system knew): `creatures.json` can now name a pack skeleton's legs
  (`"legs"`), and Skaldrith's body tilts to the ground with each foot planted on it. Its faint blue tint showed as plain
  grey in the game sun: now ice blue with frost white on its lighter parts (`M_CreatureTint` takes a second, lighter
  tint). Scorchwing, the same pack dragon, names the same legs (Raven): its body tilts on slopes too.
- **Bosses can be filmed**: a boss's brain is a plain AI controller, so the film commands never reached it (Vulkarn stood
  still and "couldn't bite"). Bosses now run the test controls themselves (walk, turn, stand; no fighting meanwhile),
  and `WRCreatureAttack` swings a boss's next attack clip where it stands (no telegraph, no hit).
- **Glowmoth's wings beat up and down together** (they beat in opposition: a mirrored-bone sign).
- **Four rebuilt from new concepts** (Raven's picks): **Rimeclaw** (concept 3 with concept 0's curled tail; the face
  clear of the mane, on the new animation); **Ignessa** with her arms and legs apart (her body cut out of concept 3)
  and wings built as separate pieces from one wing picture (`rig_special.py --wing`), hinged behind the shoulders and
  moving only with the wing bones; **Vulkarn** (concepts 1 and 3: lava cracks, beard, hood) and **Grimjaw** (concept
  1, no horns, hands clear of the legs), both re-rigged on Mixamo with fresh Creature Pack clips.
- **Boss rigs at the right height**: the Mixamo copy was always packed as a 1.8 m figure while the bosses' full models
  are 2 m, so every joint sat 10% low (shoulders sunk into the chest, Raven's "mixed up near the shoulders").
  `pack_for_page.py` takes the model's height now.
- **Cinderfang rebuilt from concept 1** (Raven's pick: flame-lit face and horns, mane, raised tail). The old model came
  from a six-legged concept and had five paws, front legs patched from a leftover leg. Five shapes from different
  generator seeds, paws counted on each (all four clean); seed 42 kept for its horns and straight front legs. Torso
  stretched 1.2 (three-quarter concept), `meshScale` 1.08 so the raised tail doesn't shrink it (the game fits the whole
  height to the capsule). Then, on Raven's notes ("tail not attached to its rear correctly", "front legs still messed
  up", "his leg is disconnected"), `cf_fix.py` (in WildreachArt) on the rigged mesh: the tail had come out as a flat
  sheet down the outside of the left thigh, so it is cut off and a new one grown from the top of the rump (a tapering
  core under 130 flat locks like the mane's, arcing up and back to a curled tip); the right front leg reached forward
  and zig-zagged when stood up, so the body is made symmetric from its left side (upright leg, one connected surface;
  a mirrored copy had shown its seam at the shoulder) and both front legs lean in under the chest. Then ("its front
  legs have an extra joint"): the rig had folded them at 0.16, partway up the forearm above the real wrist, so it is
  re-rigged with `--front-wrist 0.11` (the top of the paw), and a knob halfway down the back of each leg is smoothed
  away; they stand and trot as straight columns, folding only at the paw. Then (Raven circled the paw hooking back
  in the swing: "have it be straight with the lower leg"): a long forearm on a short pastern can only shorten by
  folding the paw right back, so the front joint is now the elbow under the chest (`rig_quadruped.py --front-elbow`,
  apex back) and the forearm and paw swing forward as one straight piece, flat again to touch down.
- **Magmaw walks on two legs** (Raven's pick). Its model is built like a two-legged dinosaur (six new generator seeds
  from concept 2 came out the same): hind legs under the middle of the body, arms hanging just above the ground right in
  front of them, so four-legged walking crouched it (the old picture) and stretched-arm walking crowded the legs.
  `mg_fix.py --fold 55` (in WildreachArt) swings the arms up in front of the chest; rigged with `--legs 2 --hip-z 0.52`
  (its sail had read as the back), new planted-feet clips (it still had the first rig's), same texture and baked scales.
- **Scorchwing kept as it is** (Raven: small, and the pack's Mountain Dragon model, the Skaldrith boss's, tinted).
- **Basaltback cleaned up** (`bb_fix.py` in WildreachArt\out\basaltback_v2): its face (trunk, tusks) had come out turned
  0.1 to one side and is slid back onto the centre line; the side the concept doesn't show (a flat sheet for an ear, a
  loose flap on a front leg) is replaced by making the body symmetric from the good side; the head, painted pale
  blue-grey at 2.5x the legs' brightness, is recoloured to the legs' dark tone (the tusks warmed to ivory, the concept's
  glowing marks on the forehead kept, the shell untouched). Re-rigged with the front elbow, new heavy clips with a ram.
  Then **a giant walking tortoise** (Raven): 2x (halfHeight 70 -> 140, radius 140, reach 400: 280 cm to the shell top),
  legs 1.45x longer (`--legs-longer`), the head and ears moved forward as one piece on a longer neck (`bb_fix.py
  --neck 0.10`; the rig's `--head-forward` had dragged the shell's front along), the flaps hanging off the front legs'
  tops and the tusk that curved back toward the legs cut off. `rig_quadruped.py --belly-z` (that tusk had read as the
  belly). A 2x2 foundation platform on its back is parked: the 4 m grid needs an 8 x 8 m flat back.
  **Then rebuilt from a new concept** (Raven: "its ears now stretch back to its shell", "still looks like the ears are
  messed up": stretching that model into a neck came out boxy, its head was tucked under the shell). New concepts
  (`batch_r2_basalt.json`: an elephant-head set and a tortoise-head set); Raven picked elephant-head 1: an elephant on
  tall legs under a broad tortoise shell with three lava patches a side. Five generator seeds, seed 7 kept (four clean
  feet, roundest shell), the shell's top flattened a little (`flatten_top.py 0.4`), rigged with the front elbow, heavy
  clips with a ram; halfHeight 150, radius 150, reach 430 (300 cm tall). Sources in WildreachArt\out\basaltback_v3.
  **Building on its back** is to be its own feature later (Raven). Then ("make its tusks longer", "the front legs move
  weird just like Cinderfang's"): tusks 3x as long with the tips curving forward (`tusks.py`: the ivory texels, each tusk
  stretched along its own axis from the face), and the front joint moved up inside the body (`rig_quadruped.py
  --front-elbow 0.42`; at the belly it had bent the elephant legs backwards mid-leg): each front leg swings as one pillar.
- **Emberhorn cleaned up** (`eh_fix.py` in WildreachArt\out\emberhorn_v2): its left front leg had come out mid-step
  (lifted, bent back), so the body is made symmetric from the right side; the hide, painted mid-grey and rendering pale
  blue-grey, darkened to the concept's charcoal (orange markings and glowing horns kept); the front legs, slanting back
  from the shoulder to the hooves, sheared upright. Rigged with the front joint inside the chest (`--front-elbow 0.43`)
  and the shoulder set by hand (`rig_quadruped.py --front-hip-x 0.20`: fur hanging off the legs stopped the trace low and
  put the shoulders behind the hooves), so each front leg swings as one straight piece; `anim_creature.py
  --swing-foot level` keeps hooves hanging through the swing (following the leg they pointed straight ahead). It was
  still on its first rig's clips; new heavy clips with a charge.
- **Kilnmite repainted to its concept** (`km_fix.py` in WildreachArt\out\kilnmite_v2): the image model's paint had
  navy-purple legs and belly and a gold shell with baked highlights (it rendered as polished gold), and none of the
  concept's kiln cracks. Legs and belly are now a warm dark brown, the shell dark copper, and a crack network glows
  orange across the shell plates (the edges of 3D Voronoi cells at each texel's position, warped jagged and faded out in
  places, so cracks run on across texture seams and break into separate fissures); `MI_KilnmiteGlow` lights the cracks
  alone. Re-rigged on six legs with the current `rig_quadruped.py` (the old rig's weights were poor). `anim_creature.py`:
  six legs never gallop (they scurry in tripods at every speed; Kilnmite bounded like a dog) and step at most 1.2 leg
  lengths (long strides reached the front legs out like arms).
- **Ashstrider fixed to its concept** (`as_fix.py` in WildreachArt\out\ashstrider_v2): the image model had turned its
  head 28 degrees to its right (every walk carried it crooked), painted the face white with big black goggles round the
  eyes and a black ball of a nose (it read as a skull), and the body near-black between bright white lines. The head
  turns back straight about the top of the neck, the face is mid-grey with dark almond eyes and a dark grey nose, and the
  body's cells are mid-grey between pale lines like the concept's. Re-rigged with the current `rig_quadruped.py`
  (`--belly-z 0.44`: its legs stand mid-stride, so one crossed the centre line and read as the belly at 5% height;
  `--front-elbow 0.5`); new light clips (a trot, a gallop, a horn ram) with hooves hanging in the swing. Raven: "slightly
  bigger than Cinderfang", so 1.15x (halfHeight 85 -> 98, radius 45 -> 52): 196 cm to the horns, back at 145 cm against
  Cinderfang's 130, as long as Cinderfang with its tail.
- **Glowmoth fixed to its concept, and it glows** (`gm_fix.py` in WildreachArt\out\glowmoth_v2): the image model's
  antennae lay flat, straight out in front at mid-body height and as thick as fingers (from the side, two long sticks);
  they're thinner now and rise 35 degrees from the head. Its abdomen was striped black and yellow like a wasp's (the
  concept's is bronze plates over dark slate) and is now bronze and slate. The design's wings "glow soft blue": the
  dull blue eyespots are a clear cyan now and `MI_GlowmothGlow` lights them (a new MOTH glow in `creature_glow.py`,
  bluer and brighter than FROST asks so the pale blue fur stays dark), which shows best at night. The raised antennae
  are now its tallest point, so `meshScale` 0.35 -> 0.54 and `rig_special.py --hover` 2.5 -> 1.6 keep its 1.6 m
  wingspan and flying height. `creatureportraits.ps1` parks the hidden survivor past the 25 m nameplate range (a small
  creature's nameplate sat across it in the picture).
- **Pumicehog fixed to its concept** (`ph_fix.py` in WildreachArt\out\pumicehog_v2; the grey pumice rodent of
  `pumicehop_0.png`): the image model's head was turned 27 degrees to its right (from the three-quarter concept) and
  turns back straight, through a temporary armature heat-weighted to the mesh so the cheeks blend into the shoulders.
  Its front paws' claws touched in the middle (the rigger read them as one foot) and now stand a little apart, and a
  thin white spike above its right eye is gone. Its grey read white and its back yellow in the game's sun: the grey is
  darker and cooler with pumice pores, the back a deeper orange, and the design's "warm orange glow in the cracks" is
  cracks through the orange that `MI_PumicehogGlow` lights (FIRE 4). Re-rigged (`--front-elbow 0.3`: folding at a low
  wrist hooked the paws back) with new light clips; `anim_creature.py --gait hop` (new) makes it hop at a walk and bound
  at a run, as the design's hopping critter (its old clips hopped too).
- **Rimeclaw fixed to its concept** (`rc_fix.py` in WildreachArt\out\rimeclaw_v3; concept 3, the white ice lion): its
  whiskers were thin wire loops standing off the muzzle, which the game drew as flat grey plates either side of the mouth;
  they are cut out (thin both ways, at mouth height, so the mane's flakes stay) and their roots closed. The whole mane
  had come out blue: its front half is the concept's white ruff round the face now, with the blue kept along the crest,
  the back of the mane and the chest. Its dark slit eyes are the concept's glowing ice blue, the same size and set
  evenly (one had come out bigger and lower), with round pupils like a big cat's, lit by `MI_RimeclawGlow` through a
  new `EYES` glow kind in `creature_glow.py` (bluer than any fur, so the blue mane stays dark). Its dark navy lower legs
  (baked shading) are lifted toward the body's white. Re-rigged with an elbow under the chest (`--belly-z 0.40
  --front-elbow 0.36`: the rigger read the belly at 0.20) and new light clips. `rig_quadruped.py` now gives both hips of
  a pair the same place along the body (a leg modelled mid-stride put Rimeclaw's hind hips 14 cm apart), and
  `anim_creature.py --lift` (new) scales paw clearance in the swing: Rimeclaw walks at 0.6, since at the light build's
  full lift its forearms swung up level like a show horse's.
- **Rimeclaw's mane is hair now, and Rimeclaw is Emberhorn-sized** (Raven: the mane looked like part of the body, not
  hair; about as big as Emberhorn, a tad smaller). New `Tools/art/hair_locks.py` grows 2200 locks over the rigged mane
  (`rc_fix.py` now also saves the mane as a mask): tapered, flattened, combed out from the face and back, the crest
  back over the neck and the chest hair down, each drooping at the tip, each taking the colour (white ruff, blue crest,
  back and chest) and skin weights under its root, like the concept's. Locks rooted in the texture's dark creases are
  skipped. Rig and clips from WildreachArt\out\rimeclaw_v4. Size: halfHeight 60 -> 95 (190 cm to the top of the mane,
  about 2.5 m long; Emberhorn stands 210 cm and 2.7 m), radius 88, lunge reach 300; at that size its walk is a trot.
- **Glacimaw rebuilt behind the head** (Raven: the body should be longer, the spikes should look like spikes, the tail
  end looked like a blob). The old `--stretch 1.4` had stretched the whole model along its length, smearing the spikes
  into low fins, and the image model's tail curled under into a lump. `gl_build.py` (WildreachArt\out\glacimaw_v2)
  keeps the image model's head (jaws, teeth, horns; the yellow-brown teeth now ice white, rusty spots in the mouth
  gone) and grows a new body out of the neck's edge, after concept a: about 5.6 m of overlapping pale ice-blue plates
  (was 3.9 m), arching up behind the head, then lying along the ground and tapering to a point; a crystal spike on every
  plate down the back, raked back and tallest mid-body, and a fringe of smaller crystals along the lower flanks, all
  pale to white at the tips. The body is painted into the right half of a texture twice as wide. Glossy skin
  (`MI_GlacimawSkin`: `creature_glow.py` entries take a third, optional set of material scalars now).
  `rig_special.py` gives loose pieces automatic weights skip their nearest skin's weights. Then Raven doubled it:
  halfHeight 95 -> 198 (the crest stands about 4 m, its jaws about the survivor's height), about 11 m long, radius
  90 -> 180, spit range 380 -> 940 (its head sits about 5.6 m in front of its middle). A cave Glacimaw still fits the
  tunnels (5 m wide, 4.5 m high), but its tail reaches into the cave walls.
- **Glacimaw lies flat and moves like a snake** (Raven: no hunch at rest, slither like a snake, and bite by picking up
  its front half and chomping). `gl_build.py --flat` (output in WildreachArt\out\glacimaw_v3) lays the body straight
  along the ground from the neck, which eases down from the head's height; no arch. It also finds the lower jaw (the
  mouth is modelled a little open, the upper teeth hanging past the lower lip, so by distance over the surface from the
  chin versus the upper gums) and saves it for the rig. `rig_special.py --body worm --head-info` gives it a rigid head
  bone and a jaw bone hinged at the corner of the mouth, and new clips: it slithers in waves that run back down the body
  (the neck sways a third as much, the head keeps looking ahead), lies still at rest with a slow sway, a flicking tail
  tip and the jaw breathing, and bites by lifting its front half about 4 m up, jaw gaping, coiling back, then striking
  forward and down as the jaw snaps shut, with a shake, before lowering flat again; its spit uses the same strike.
  About 11 m long still (halfHeight 198 -> 120: lying flat it stands 2.4 m to its horns and spikes), bite range
  940 -> 640 (where its jaws land at the strike), walk and run paced to the waves (`pace` 315 / 480 cm/s), `strikeAt`
  0.53. New creatures.json `ownWindup`: an attack clip that rears on its own skips the telegraph's rear-back (tipping
  the whole worm back sank its tail into the ground).
- **Glacimaw lies along slopes** (Raven: tilt to follow slopes; on the ramp its 11 m body had stayed level, the tail
  floating and the head in the slope). Legless creatures with a spine chain (`rig_special.py` worms) now trace the ground
  under every joint, like the creature feet (same range, smoothing and fade), and each spine bone turns (up to
  `anim.creatureSpine.maxBend`, 35 degrees) so the body lies along the ground: up a slope, over a crest or bent at a
  slope's foot, whatever it is doing (a rearing bite rises from the ground under it). `creaturevideo.ps1 -RampCam 90`
  films the ramp climb side-on (default 110, from behind its right).
- **Glacimaw's body takes its head's colours** (Raven: the new body and the head didn't match or mix). The body had been a pale
  ice blue a quarter brighter than the head's steel blue, and smooth beside the head's mottling; in the game its gloss took
  the sky and it read nearly white. `gl_build.py` now paints the body from the head's own skin (its mean colour, with more
  colour: the head's grey horns and bare patches pull the mean grey), lighter on the back and darker underneath, with
  darker blotches across the plates like the head's, softer plate-edge highlights, and crystals that go from the body's
  blue at the root to a bluer pale ice at the tips (were near white). A softer sheen too (`MI_GlacimawSkin` roughness
  0.45 -> 0.6, specular 0.45 -> 0.35). The head piece's neck takes the same colours, so the join blends.
- **Big creatures' bites reach.** A creature's bite swept only the weapon reach (220 cm) from its middle, whatever its
  size, while the AI stops to bite at its `attackRange`: anything over about 2.6 m (Glacimaw, Basaltback, Emberhorn,
  Magmaw, Cinderfang, Rimeclaw) bit at the air. The sweep now reaches the creature's `attackRange` when that's longer.
  A spit leaves from the creature's jaw (or head) bone when its art has one, not the front of its capsule (a long
  Glacimaw spat from the middle of its body).
- **Sizes against the survivor (180 cm)**, Raven's picks from side-by-side shots: **Magmaw doubled** (halfHeight 55 ->
  110, radius 90, bite reach 340: 220 cm to the sail tip, head level with the survivor's) and **Cinderfang 1.75x**,
  horse-sized (halfHeight 45 -> 79, radius 66, reach 320: head at the survivor's shoulder, about 1.9 m long), and
  **Emberhorn 1.75x**, a mount bigger than its rider (halfHeight and radius 60 -> 105, charge reach 240 -> 360: 210 cm to
  the hump), all re-animated at the new size (slower, longer strides; at the same 480 cm/s an Emberhorn's run is now
  a heavy amble, not a gallop). `anim_creature.py` now counts `meshScale` in a creature's size
  (Cinderfang's strides had been planned 8% short). Between those and the giant Basaltback, Cinderfang packs and Magmaw
  counted as big enough to hunt a Basaltback (prey up to 2x / 1.3x the hunter's radius) and `Wildreach.Creatures.Behaviour`
  "nothing hunts a Basaltback" failed; at radius 150 it is out of reach of both again. Raven will settle the food chain
  once every creature's size is set.
- **A stomp's ring grows with the body** (`creatureAI.stomp.bodyRadius` 90: the 320 ring is a Woolly drudge's, a bigger
  body stomps one as much wider; the giant Basaltback's is 5.3 m). At 3.2 m the Basaltback bit from further out than
  its stomp reached and never stomped (`Tools\aitest.ps1` "a Basaltback stomps" failed).
- **Rig fixes** (`rig_quadruped.py`): a hip traced across the middle takes its partner's, mirrored (Cinderfang's left
  front shoulder had landed on the right of its chest); the belly is measured on the centre line (front legs standing
  close together had read as belly and dropped the hips); automatic weights go on the biggest piece alone and loose
  pieces (fur strands, a separate tail) take their two nearest bones (130 strands had made the weights fail outright,
  leaving the whole body on rough envelopes); a shoulder or hip carries on along the slant of the leg's middle, not
  its top few points (they swing toward the chest the leg merges into: Cinderfang's shoulders had landed in front of
  its legs, tilting them forward when standing); `--front-wrist` sets the front fold's height; `--front-elbow` makes
  it an elbow; `--hip-z` sets the hip height (a sail or crest reads as the back). `anim_creature.py`: a front joint
  above half the shoulder's height is an elbow (bends back, no paw flick, the paw keeps its angle to the forearm through
  the swing); two-legged creatures work (body measured to the chest, legs step in turn at every speed, the body comes
  down level where a foot can't reach and the bite lunges half as far: Magmaw's first bite reared it upright). The
  front-leg middle-slant hip rule applies to front legs only (Magmaw's zig-zag hind legs put their hips in front).
- **Art camera** frames the creature's own model where its animation has it (it had been framing the empty character
  mesh, so a hovering moth sat off the top of the picture); `WRTuneSet <path> <value>` sets a tuning number locally.
  `Tools\creatureportraits.ps1 [ids]`: one picture per creature, front over side, on the 1 m checker stage. Bosses get
  a wider frame and the hidden survivor parks outside their aggro radius (they had been fighting it mid-shot).

## 0.6.0: creature feet on uneven ground, frame-exact creature videos

- **Feet on slopes and bumps** for the generated creatures (`Tools/art/rig_quadruped.py` skeletons: `<leg>_upper /
  _lower / _foot`, 4 or 6 legs; pack creatures and the Mixamo bosses are left alone). Near a local view the game thread
  traces the ground under every foot each frame (`AWRCreature::TickCreatureFeet`, eased); the animation proxy
  (`FWRAnimProxy::PlaceCreatureFeet`) tilts the body to the plane through those points (pitch front to back, roll side to
  side, clamped 30 / 15 degrees) about a point over the feet at hip height, sits it at the ground's height and sinks it
  so the lowest foot reaches, then two-bone IK puts each foot at the clip's own position plus its ground height (a
  stepping foot keeps its lift; the knee bends as the clip bends it; the foot lies to its ground). Off in the air, in the
  water and out of range (fades); once dead the legs let go and the body stays lying to the slope. The survivor's
  standing foot plant now shares the leg solver (`WRAnimDetail::SolveLeg`), unchanged. Numbers: tuning
  `anim.creatureFeet`; `wr.CreatureFeetLog 1` logs each ankle's height over its ground.
- **Packs out of step**: every creature starts its idle and stride at its own point (seeded by its spawn spot, so the
  same spawn replays the same; `anim.creatureRandomPhase`). Before this they all started at 0.
- **Creature videos** (`Tools\creaturevideo.ps1 -Creature <id>`): a standalone game on the new `L_CreatureStage`
  (`Tools\make_map.ps1 stage`: a 1 m checker floor beside a 20 degree ramp) with a fixed time step
  (`-UseFixedTimeStep -FPS=30 -FixedSeed`) records a scripted performance frame by frame: idle, walk, run, two bites,
  a turn, a walk up the ramp, two flinches, death (25.2 s, 756 frames), identical for every creature and run, plus a
  contact sheet and the world time of every frame. New dev commands: `WRRecord <prefix> <frames> [w h]` (a screenshot of
  every frame), `WRCreatureDrive / Face / Attack / Flinch / Free <id>` (a creature does as it's told, its brain off),
  `WRCreatureHP <id> 0` kills, `WRHideMe 1`; the art camera keeps out of the ground.

## 2026-10-28: version 0.5.0, the feedback pass

Raven played 0.4.1 and sent a list. Five agents took it in their own worktrees (world, water, gather, combat, ui) and
the lead merged them; Raven approved the defaults below.

- **Lava** (world). The "lava squares" were scattered 6 m cells drawn as flat quads (edges floating on slopes) in a
  glossy emissive the day exposure washed to pale pink. `Tools/terrain/dressing.mjs` now traces the river's real channel
  into a 2 m grid (`hazards.lavaGrid`: ground height and depth inside the edge), and `AWRDressing::BuildLavaFlow` lays a
  sheet on the landscape's own vertices whose rim sinks under the ground (38 chunks). `M_Lava` is rebuilt: dark crust,
  glowing cracks, a molten middle drifting downstream (`lava.*`, live with `wr.LavaParam`). A spot burns only where the
  drawn surface stands over the ground (`FWRBiomeHazards::FLavaGrid::SurfaceAt`); trees and rocks stay out of it.
- **The green and yellow cones** (world) were the 188 placeholder resource nodes. `WRResourceLook.cpp` gives each item a
  look from packs already in use: charred trees and pines for wood, boulders, ore boulders with coloured lumps, a sulfur
  crystal cluster, lichen pads, berry bushes, fibre plants; the node's own mesh is a hidden collider (`world.nodeLooks 0`
  shows the cones).
- **Caves you can walk into** (world). The landscape filled the tunnels (each cave sat at the lowest ground under it, so
  the floor rose 2-3 m up the tunnel). The meshes were measured in Blender (`Tools/art/cave_measure.py` ->
  `Tools/terrain/cave_hollows.json`) and `dressing.mjs` fits each cave's height, variant, turn and size for at least
  3.6 m of headroom from outside to the back of the chamber; chambers are lit brighter and their ore can be swung at on
  uneven floors. `Tools/terrain/cavetest.ps1`: a bot walks into all six and mines.
- **Denser island** (world): shrubs 8,383 -> 24,435 (clumped, 1.7x bigger; the fibre and berry shrubs with them);
  wildlife 81 sites / 169 creatures -> 156 / 328 (a minute's walk now passes a pack 67-81% of the time).
- **Water** (water). There was no water at all: players walked on the sea floor, and the old MI_Sea plane's collision
  (a 1.2 km square under the island, where fallers landed) is now off. `UWRWaterSubsystem` (`WRWater.cpp`) builds a water
  volume from `Data/sea_mask.json` on the server and every client, at the drawn waterline (80 cm over the mesh,
  `water.surfaceOffset`): swim at 300, tread water with your head out, walk back up the beach. E drinks in the water or
  at its edge (20 Water a gulp; sea water counts, `water.seaDrinkable`). Creatures wade to belly depth and turn back;
  the fall-through rescue now catches swimmers under the island and holds deep fallers until the ground loads.
  Footsteps and the surf start at the drawn waterline (`audio.seaLevel` 60). `Tools/watertest.ps1`.
- **Tools are held** (gather). The hatchet or pick on the hotbar goes in the weapon hand (a model built from engine
  shapes, `WRHeldTool.cpp`) and decides the yield: hatchet on trees, pick on stone and ore, anything else the base rate.
  Every gathering hit costs the held item 1 durability (crude tools 80, stone 160; shown like the sword's); at 0 a tool
  gives no bonus and hits for half until repaired at a workbench (30% of its recipe). As a weapon: 7 / 9 light damage.
- **Bodies to harvest** (gather). A wild creature's kill stays down 180 s (`WRCarcass.cpp`) and nothing goes straight
  into the bag: each hit cuts a share of its loot (a blade keeps all of it, hands or a pick half); the killer and their
  clan have it alone for 30 s. Bosses, tames and wisps die as before. `Tools/gathertest.ps1`.
- **Attack out of a held block** (combat): light or heavy swings at once from the guard, which comes back when the
  swing ends if block is still held (parry still needs a fresh press). Casting while blocking now drops the guard too.
- **Creature wind-ups** (combat): every attack plants, rears back (bite up, stomp on hind legs, charge head down, spit
  head back, lunge crouched), glows red-orange (`/Game/FX/M_WindupGlow`) and makes a deep whoomph (`creature.windup`)
  before it lands; lengths and looks in `telegraph` (bite 0.5 s up to stomp 1.0 s). `Tools/combattest.ps1`.
- **Starter spells** (combat): each path names one (`"starter"`: Fire bolt, Frost shard), granted free at level 1 (and
  when a subclass is taken up), put on wheel 1 so Q casts it; saves without it get it on login, and characters who had
  bought it get the 3 points back.
- **The panel flashing over the map** (ui) was the marker details rebuilding every 0.5 s inside Tick, so new widgets
  drew one frame unmeasured; `WRUI::MeasureNow` / `SetContentMeasured` fix it there and in the other screens that
  rebuild (journal tabs, inventory, paths, skills, storage, crafting, build bar). `Tools/uiflickertest.ps1`. Clicking
  the journal tab that's open no longer closes it.
- **Demolish mode** (ui): a Demolish button in the build bar and a rebindable key (X); the piece under the crosshair
  glows red with its refund ("Demolish Wood wall · 6 wood back"), grey and "Not yours" when it isn't; X, Esc or right
  mouse leave it. `Tools/demolishtest.ps1`.
- **Console** (ui): README.txt now explains the ` key and a few commands (playtest builds: anyone in the game can use
  them).
- **GPU hangs fixed.** The agents' runs hit `DXGI_ERROR_DEVICE_HUNG` now and then, and the merged build hung in 2 of 3
  Epic benchmark runs on a quiet machine, always in the virtual shadow maps' Nanite `PatchSplit` pass: Nanite's runtime
  tessellation, on by default in 5.8. `r.Nanite.Tessellation=0` (DefaultEngine.ini `[SystemSettings]`): 4 of 4 runs
  clean, 8.34 ms (120 fps) on Epic. 0.4.x most likely carried the same risk.
- **A server crash in melee fixed.** The suite's mp run crashed the server in `UWRGameplayAbility::After` called from a
  swing's wind-up step, just after a parry: the step set its re-sweep timers (and the hit could start more), a new timer
  grew the timer manager's storage, and the running closure, `this` included, moved under it. Latent since the combat
  core (2026-10-22); more creatures made it likelier. `After` now keeps each step on the heap and runs it from a local
  reference.
- Tests: the suite gains `combat`, `water`, `gather`, `demolish`, `flicker` and `cave`; several bot tests take `-Port`.
  On the merged build 26 of 27 passed (25 automation tests, 335 checks over 26 bot tests); `mp` was the server crash above, and on the
  fix it passed 3 runs of 9/9, with the ten combat-related suites rerun and passing.
- `ProjectVersion=0.5.0`; packaged and smoke-tested by real input (the starter spell on wheel 1, crafting by click,
  demolish mode on B then X). **Released 2026-10-28 as
  [v0.5.0](https://github.com/RavenArcher17/Survival-Game/releases/tag/v0.5.0)** (Latest, `Wildreach-Setup.exe` 1.7 GB,
  notes `Docs/release-notes/v0.5.0.md`): installed copies update themselves on their next start.
- Known: the volcanic shrubs are still yellow-green (their leaves only recolour through a coat; worth retrying now the
  hangs are understood); ice still uses the old 6 m sheet.

## 2026-10-27: version 0.4.1, menus take clicks again, cave burrowers stay put

Raven's friend reported they couldn't move around the menus, change settings or craft, though they could gather. A new
test plays the menus with a mouse and keyboard the way players do, and it found that in 0.4.0 no menu took a single
click, for the host or anyone who joined.

- **Menus take clicks again.** The polish pass's loading and death cover (`SWRFlowCover`, drawn over the menus) and the
  banner and hint layer (`SWRFlowMoments`) were full-screen widgets left at the default visibility, so even when empty
  they caught every click meant for a menu: tabs, recipes, the Craft button, every setting. Keys still worked (I, J, Esc,
  B open and close them), which is why gathering and opening menus looked fine. Both now let clicks through
  (`SelfHitTestInvisible`); their parts already did.
- **A menu left open under the chat box or the main menu keeps its cursor.** Closing either set game-only input, so a
  menu still open had no cursor and the camera swung with the mouse until it was closed and opened again
  (`FWRPlayerUI::ReapplyInputMode`).
- **Cave burrowers stay put.** A Glacimaw or Kilnmite waiting underground has no collision, so it fell out of the world
  (cave colonies have been empty since they were added); since 0.4.0 the fall-through rescue caught it every second and
  logged it, about 280 times a session. A buried burrower now holds still (`DisableMovement`) and comes out walking, and
  the rescue leaves characters without collision alone.
- `Tools\menutest.ps1` (in `alltests.ps1` as `menus`): a host and a friend who joins from the main menu each open the
  journal with I, click through its tabs, craft a crude hatchet by clicking the recipe and its button, open Settings with
  Esc, flip Vertical sync off and back, click Resume, and open and close the build bar (12 checks). The clicks go through
  Slate as real ones do (`WRClick`, `WRKey`, `WRType`, `WRUIText`, `WRUIState` in `WRUIDrive.cpp`), unlike `WRMenu` and
  `WRSettings`, which call the menus' code directly: that is how a layer eating every click went unnoticed. Bot command
  lists can mark steps `solo:` (on your own, before joining) or `net:` (once in a game), since the list starts over in
  each world.
- Not reproduced: what blocked the friend before 0.4.0, which had neither layer (closing chat over an open menu, fixed
  above, is the one way found). If it happens again, it helps to know whether they host or join, whether a cursor shows
  in the menu, and whether they play with a controller.
- The full suite passes: 21 of 21, 22 automation tests and 246 checks over 20 bot tests. `ProjectVersion=0.4.1`;
  packaged (`C:\Dev\WildreachBuild2`) and smoke-tested by clicking (the packaged game opens Crafting, crafts a crude
  hatchet, opens Settings > Video and resumes). **Released 2026-10-27 as
  [v0.4.1](https://github.com/RavenArcher17/Survival-Game/releases/tag/v0.4.1)** (Latest, `Wildreach-Setup.exe` 1.7 GB,
  notes `Docs/release-notes/v0.4.1.md`): installed 0.4.0 and 0.3.0 copies update themselves on their next start.

## 2026-10-27: version 0.4.0, the polish pass

Raven asked for the playtest to feel and look like a real game by polishing what's there, with no new content (plan:
https://claude.ai/artifact/LuauEtwseW8GwRVXie1iM4). Six agents worked side by side in their own git worktrees (animation,
flow and UI, sound, effects and combat feel, world look, performance), on two shared event interfaces that landed
first: `WRSound` and `WRFx` name the moment ("hit.flesh", "gather.wood", "levelup") and data decides what plays.

- **Animation** (`UWRAnimInstance`, C++, no animation blueprint). The player and every creature played one clip at a
  time, so blocking, attacking or casting while moving slid. Now the legs run locomotion (idle / walk / run blended by
  speed and by direction: forward, back, strafes, diagonals) while an upper-body layer from the spine carries block,
  attacks, casts, aiming, reloads and hit reactions; dodge, death, falls, swimming and gathering stay full body. Every
  change crossfades (about 0.2 s), standing turns step the feet round past 70 degrees, feet plant on slopes (two-bone
  IK). Clip paces are measured from the clips' own feet, so steps match the ground speed. Blocking now turns off
  orient-to-movement, as aiming does (the facing used to wobble). 22 new clips (3.7 MB): ranged strafes and back-walks
  built from packs already in the project; the sword-and-shield strafes were already imported.
  - Creatures crossfade, play their loops at their real ground speed, turn at 160 / 260 degrees a second (was 400)
    and arc instead of spinning, bite from the neck up while running, and time each attack's strike to the damage;
    lunge, charge, stomp and spit each move at their own pace. Every creature from `rig_quadruped.py` had its walk and
    run playing backward (moonwalking); the game now plays those loops reversed (the rig script is the real fix).
  - Footsteps fire at each foot plant.
- **Sound** (`WRSound`, `Data/Audio/sounds.json`, `UWRAudioDirector`). The game had none. 118 events from 352 OGG
  files (18 MB, loaded at runtime from `Data/Audio` and decoded with the engine's Vorbis decoder): footsteps by surface,
  swings, hits, blocks, parries, voices for both bodies, creature calls by species and family, gathering, building,
  doors, crafting, spells, ranged weapons, UI, and the moments. Ambient beds crossfade by side of the ridge, time of day,
  coast, caves, lava and altitude; music plays the menu theme, exploring and night tunes now and then, combat while
  something hunts you and the boss track in a boss fight, ducking under big moments. Settings has an Audio page
  (master, music, effects, ambience, interface). All sources are CC0 except two CC-BY 3.0 ones, credited in
  `Docs/CREDITS.md` and the game folder's `CREDITS.md`: "Lava loop" (Blender Foundation) and "Crossbow sounds"
  (HolgiB).
- **Effects and combat feel** (`WRFx`, `Data/fx.json`, a small C++ sprite particle system: Niagara can't be authored
  headless here). Fire and frost bolts with cores, trails and light; Fire wall, Lava pool, Frost nova, Ice lance and the
  rest of the spells; impacts (blood, dust, ice or magic by creature, sparks on blocks); hit-stop (60 ms, 90 on
  parries, animation only), camera shake, a parry flare and screen-edge flash, a crosshair hit marker; damage numbers
  moved to the Slate HUD (gold Cinzel crits, "weak" on boss weaknesses, red for damage you take); wood chips, stone
  dust and plant bits when gathering; dust when building, debris when pieces break; flames on Hearths, torches and
  braziers; embers over lava; snow on the tundra and ash on the volcanic side. Server-only moments reach clients through
  a reliable relay (`AWRFxRelay`).
- **World**: the flat sea is moving water (waves, turquoise shallows, deep water, shore foam; dark at night), meshed
  over the open sea only (`Data/sea_mask.json`). The volcanic side gets a warm ash haze and the tundra a cold blue,
  blended by where the camera is; light shafts at dawn and dusk; mist in 45 valleys; a lifted grade so nights read.
  Build pieces get real shape from code (`WRBuildLook`): plank walls with posts, coursed stone, floorboards and flags,
  shingles and slates on rafters, cut gables, framed doors and windows, palisade points; collision and placement are
  unchanged. The workbench, forge, armorer, alchemy table, Hearth, claim totem and storage chest are modelled props from
  the local AI pipeline (Hunyuan3D 2.0: not licensed in the EU, UK or South Korea). The camera eases back out after a
  wall, widens slightly when sprinting and eases into lock-on.
- **Flow and UI**: dying fades to a carved "You died" card naming what killed you, where your belongings wait and for
  how long, and where you'll wake, then holds "Loading the island…" until the ground around you has streamed in; a
  compass marker leads back to your bag. A loading screen with tips shows when you host, join or travel. Screens fade
  and rise in, buttons and slots warm and dip, pickups stack ("+40 Wood"), notices queue. Banners for level-ups, new
  recipes, first visits to camps, caves, passes and boss lairs, boss title cards and tames. Six one-time hints with the
  real keys ("Show hints" on the Video page). A fixed scenic view behind the main menu.
- **Performance** (`Tools/benchmark.ps1`, results in `Docs/PERFORMANCE.md`): creatures more than 200 m from every
  player think in quarter-second slices (`UWRSignificanceSubsystem`): with all 169 out, server work per frame went from
  14.6 to 6.8 ms. The creature, body and item art preloads in the background at start (`UWRPreloadSubsystem`), which
  removed the two hitches on the walk route (frames over 50 ms: 2-6 per run before, none after). The whole merged pass
  on this PC (RTX 4070 Ti, 1080p): Epic 8.25 ms a frame (121 fps), Medium 5.66 ms (177 fps), p99 9.9 / 7.0 ms, no frame
  over 50 ms; the server 2.0 ms a frame with the usual wildlife and 4.2 ms with all 169 creatures out.
- Fixes found on the way:
  - **Beds never set where you respawn**: the engine reused the controller's first start spot. They work now (and you
    wake standing on the bed, not inside the floor).
  - `M_Rock` lacked the Nanite usage flag, so cooked builds drew the cave boulders in the default material.
  - The sound table had no `hit.dust` or `stomp`, which the effects call.
  - Boss telegraphs and hazard markers were the engine's lit shape material tinted orange, which strong sun blew out
    to flat white or yellow patches; they're now a glowing, see-through, pulsing material (`M_Telegraph`,
    `Tools/fx/make_telegraph_material.py`).
  - New players spawn at 08:00, the peak of the dawn valley mist, so their first look at the island was washed out;
    the dawn mist is about half as strong and clears sooner.
- The full suite passes on the merged build: 22 automation tests and 234 checks over 19 bot tests (`flow` is new);
  `uishots.ps1` captures all 39 screens with no client errors.
- The open items from the first 0.4.0 build, fixed before release:
  - **Falling through the island.** A character that arrived before the ground's collision was there (after a
    teleport, a respawn far away, or a pack spawning) dropped through the terrain onto the map's sea plane 140 m below,
    where the island can't be seen from underneath: the "flat blue ground" in screenshots since 0.3.0. The server now
    checks once a second and puts anyone under the ground back on top (`AWRGameMode::RescueUnderground`; a probe,
    `WRProbe`, logs what's under you). In one test run it caught the player and two creatures.
  - **Distant terrain is drawn.** The ground streamed in only 256 m around you, so from any hill the distance was a
    flat pale void with scalloped edges. Each player now streams four times as far (`world.streamingRangeScale`), and
    trees, rocks and cliffs draw 2.5 times further (`world.decorationDistanceScale`). The benchmark barely moved (Epic
    8.21 ms, Medium 5.74 ms; about 150 MB more memory; streaming after a long jump done in 0.6 s instead of 0.2 s).
  - **Your first spawn follows your path.** The engine chose the start spot before your path was set, so a frost
    player could start (and keep respawning) at a volcanic camp; it's chosen again once your path and save are loaded.
  - **No more washed-out boss arena.** The daytime exposure floor was written in the wrong units (an "EV" of -10 in a
    setting this project reads as luminance), so by day the camera had no floor and brightened dark ground until
    everything on it blew out. It's converted properly now: by day the camera brightens only to an ordinary scene's
    level, under cover (caves, roofs, canopy) it may go further, and nights are unchanged. Daytime valley mist is
    lighter too, so it doesn't read as white blobs from high ground.
- Still known: the volcanic shrubs are bright green; creature feet still slide about half their speed (the procedural
  rigs never fully plant a foot); running strafes show only while aiming or in first person, because third person faces
  where you run.
- `ProjectVersion=0.4.0`. Packaged (`C:\Dev\WildreachBuild2`) and smoke-tested (118 sound events loaded, exposure floor
  -2.0 by day). **Released 2026-10-27 as
  [v0.4.0](https://github.com/RavenArcher17/Survival-Game/releases/tag/v0.4.0)** (Latest, `Wildreach-Setup.exe` 1.7 GB):
  installed 0.3.0 copies update themselves on their next start.

## 2026-10-26: version 0.3.0, the stone-and-leather UI

The whole UI is rebuilt from the mockups Raven approved (dark stone and leather, Cinzel and Alegreya Sans), in Slate
C++ owned per local player by `FWRPlayerUI`. Screens register themselves by name and follow the controller's menu
state, so gameplay still goes through the same server commands (and the bots still drive every menu). Fonts, textures,
item icons, creature portraits and line glyphs load at runtime from `Data/UI` (no editor import). `-oldui` keeps
the old text HUD.

- **Every key is rebindable** (Esc → Controls; saved in `GameUserSettings.ini` `[Wildreach.Keys]`, only what differs
  from the defaults). Click a key and press the new one (keyboard, mouse buttons, wheel); a key already in use asks
  "Replace it?" and the action that loses it shows "Not set". Right-click clears, Reset to defaults. Defaults no longer
  clash: dodge C, crafting J. H shows the current keys in game.
- **Item hotbar (1–8)**: each key holds an item from your bag (drag items onto it in the inventory, right-click or drag
  off to clear; new tools, weapons, food and potions take a free key unless you took them off). Pressing a key equips or
  uses it; the mouse wheel steps along it (it still cycles ammo while aiming). Q/Z/X no longer take a potion, eat or
  drink: the hotbar does that.
- **Ability wheels**: hold Q (or Z for the second wheel) to open a wheel of 8 abilities, pick with the mouse, release to
  keep it; a tap casts the picked one. Or give each ability its own key (cast mode Wheel / Own keys / Both, and
  cast-on-release, in Controls). Fill the wheels from the Paths tab (drag a learned ability onto a slot).
- **Tame orders**: hold E on your tame for an order wheel (follow, stay, ride, release, passive, aggressive); a tap
  opens it to click an order.
- **HUD**: level and path XP, compass with points of interest and the nearest camp or boss, boss bar, clock, vitals with
  food/water/Heat rings, hotbar, ability plate with cooldowns, tame card, taming card, pickups, chat, interaction prompt.
- **The journal** (I / J / P / K / M):
  - Inventory: equipment with a body figure, the 8×5 bag with drag and drop (move, equip, unequip, swap), filters, sort,
    item details (stats, durability, sockets, where it's repaired/made/used), split and drop with a "how many?" picker,
    carry weight, the hotbar strip.
  - Crafting: the station you're at (or by hand) and the others' distance, categories, search, "ready to craft",
    ingredients have/need, quality odds, infusion (melee gear and armor), quantity, repair and upgrade.
  - Paths: the fire/frost tree with learned / available / locked states, node details with real numbers, Learn, and the
    two-wheel loadout.
  - Skills: life-skill cards with level and XP, perk tiers and choices.
  - Map: the island with camps, caves, bosses, passes, your Hearth, claims and tames; zoom, pan, legend toggles, marker
    details (boss loot).
- **Build bar** (B): categories and piece cards with costs, a placing chip with the reason a piece won't go, keys, claim
  status, demolish. **Snap (F) now works**: with it off, pieces go at the aim point (45° turns), checked box against box
  so they can't overlap; client and server check the same spot.
- **Storage** (a chest beside your bag: drag, shift-click a stack, ctrl-click one, "how many?", Store all resources,
  Take all), **Hearth** (tech levels, boss cores, what each level unlocks, stations in the claim, feed a core),
  **Claim** (top-down map of the claim, upkeep per material with time left, stock, radius upgrade), **Taming** (a side
  panel: torpor, taming, effectiveness, foods from your bag to click).
- **Game menu** (Esc): Resume, Controls, Video (window mode, resolution, 3D resolution, frame cap, vsync, quality
  levels, auto-detect), main menu, quit. **Main menu** restyled, with a Settings button and tips that use your keys.
- Gameplay that came with it: the bag has 40 slots; carrying over 80 kg slows you to 70% (`inventory` in
  `tuning.json`); new server commands `move`, `split`, `drop` (a loot bag anyone can open, 10 min), `store`/`take` with
  counts, `storeall`, `takeall`, `hearthfeed`; store/take use the nearest chest (inside a house they found the floor).
- Fixes found on the way:
  - **Claim upkeep cost ten times its rate**: the totem paid each hourly rate rounded up *every minute* (6 wood/h burned
    60). It now pays as it falls due (`FWRBuildRules::PayUpkeepMinute`, tested in `Wildreach.Building.Rules`).
  - **A client crash coming back to a base**: the build pieces' cube mesh and wood/stone materials were held in static
    raw pointers, so after every piece left your client's range they were garbage-collected and the next piece crashed.
  - With Crafting open, Enter also crafted the station's first recipe (the hidden text menu); infusing a bow used up the
    essence for nothing (ranged hits are physical), so the server refuses it.
- Tools: `Tools\uishots.ps1` shoots every new screen (`-MainMenu`: the front end); it and `alltests.ps1` set
  `UE_SKIP_UBT_SDK_SETUP=1`, because every Unreal start otherwise waits on UnrealBuildTool's platform check while any
  build runs. `node Tools/ui_glyphs.mjs` redraws the line glyphs. `menushots.ps1` keeps the old menus (`-oldui`).
- What the mockups showed that the game can't do yet (built the game's way instead): Hearth repair, taking stock back
  from a claim, named chests, map waypoints, audio and mouse settings, the taming stash's contents. Your Hearth and
  claims show on the map only once seen (their locations don't replicate from further than ~150 m).
- Built by five agents in parallel git worktrees (one per screen group) on the shared foundation, then merged. The
  full suite passes on the merged build: 15 automation tests and 222 checks over 18 bot tests; `uishots.ps1` captures
  all 25 in-game screens and the front end with no client errors.
- `ProjectVersion=0.3.0`. Packaged (`C:\Dev\WildreachBuild2`) and smoke-tested: the packaged game loads the UI from its
  `Data/UI` folder (fonts, icons, glyphs) and the menu shows 0.3.0. **Released 2026-10-26 as
  [v0.3.0](https://github.com/RavenArcher17/Survival-Game/releases/tag/v0.3.0)** (Latest, `Wildreach-Setup.exe` 1.6 GB):
  installed 0.2.0 copies update themselves on their next start.

## 2026-10-25: version 0.2.0, the game updates itself

- **Auto-update.** The Wildreach shortcuts now start `WildreachUpdater.exe` (beside `Wildreach.exe`): it asks GitHub
  for the latest release (github.com/.../releases/latest redirects to the tag, so no API limit), and when that's newer
  than `version.txt` it shows a progress window, downloads the release's `Wildreach-Setup.exe`, installs it over the
  folder (saves kept; the running updater renames itself aside to be replaced) and starts the game. Up to date, or no
  network within 5 seconds: it starts the game straight away. "Play without updating" skips it once.
- **The game has a version** (`ProjectVersion=0.2.0` in `Config/DefaultGame.ini`). The main menu shows it, checks
  GitHub too, and offers **Update now** (closes the game, updates, starts it again) when a newer one is out. It's part
  of the network version, so a client only joins a host on the same build; joining a host on a different one says so
  in the menu ("everyone needs the same one") instead of failing mysteriously. Other lost connections are explained
  there too.
- **To release:** bump `ProjectVersion`, `Tools\package.ps1`, `Tools\make_installer.ps1` (writes `version.txt`, builds
  the updater into the game folder), then publish a GitHub release tagged `v<version>` with `Wildreach-Setup.exe`
  attached. Every installed copy picks it up on its next start. Copies installed from the first playtest build
  (before the updater) need this one installed by hand once.
- `Tools\updatertest.ps1`: the update path end to end, offline (two small fake releases built with the real
  installer script, a local stand-in for GitHub): finds and installs the newer one, replaces itself while running,
  starts the game with the shortcut's arguments, then up to date / a non-version tag / no network all start the game.
- `Tools\versiontest.ps1`: a 0.1.9 server turns a 0.2.0 client away, the client's menu says why and (pointed at a
  local feed) offers the newer release; a client on the server's version joins. Automation test `World.Version`
  (which tags count as newer). Both scripts are in `Tools\alltests.ps1`.
- The full suite passes with the wildlife and the updater in: 15 automation tests and 222 checks over 18 bot tests
  (`Tools\alltests.ps1`, about 45 minutes).

## 2026-10-25: the island is full of wildlife

- **Every wild species lives on the island now**, 81 packs and 169 creatures (up from 6 packs plus the cave colonies):
  critters and herds in the lowlands around the camps and along the coasts, predators further out toward the ridge,
  Scorchwings and Magmaws by the volcanic ridge, Rimeclaws and Glacimaws in the tundra highlands, Kilnmite and
  Rimeshell colonies with their egg nests out in the open. Nothing aggressive within 280 m of a player camp, nothing
  in a boss arena, by a mini-boss or at a cave mouth.
- The sites come from **`Data/island_spawns.json`**, generated by `node Tools/terrain/spawns.mjs` from the heightmap
  and the layout (biome by side of the ridge, elevation band by distance from it, flat ground, clear of lava, ice and
  the packs already in the map). The server reads it at start, so the numbers can be changed without rebuilding the
  map.
- **Packs come out near players**: a site spawns its pack when someone comes within 250 m and fades it out 90 s after
  everyone has gone (300 m), so 169 creatures cost only what's around the players. Tamed and knocked-out creatures
  stay; a pack you thinned stays thinned until its respawn time. Tuning: `wildlife` in `tuning.json`
  (`activationRadius`, `leaveRadiusMult`, `despawnSeconds`, `enabled`). Creatures and nests are set on the ground.
- `WRWildlife` (console): sites, how many are out, what lives within 300 m, the nearest quiet site.
- Tests: `World.Wildlife` (every wild species has sites, each in its own biome, on the island, clear of the camps'
  safe zones) and `Tools\wildlifetest.ps1` (a herd comes out on arrival on each side of the island, goes quiet when
  the player leaves, comes back on return; `-Shots` for pictures). Both are in `Tools\alltests.ps1`.

## 2026-10-25: one command runs every test

- **`Tools\alltests.ps1`** builds, then runs the automation tests and every bot test in turn and prints a PASS / FAIL
  table (`-SkipBuild`, `-Only ranged,tame`; each test's full output is kept in the run folder). Every bot test now ends
  with its checks (`PASS` / `FAIL` lines, "N checks, M failed") and exits 1 on a failure.
- New automation tests: `Ranged.Items` (ammo kinds, picking ammo and the wheel, stacking gear, quality, recipes),
  `Taming.Food` (food values, kibble, tame times, every tameable creature eats something), `Creatures.Behaviour`
  (diets, who hunts whom, every hunter has prey, attacks and activity are known), `World.Clock` (night and daylight by
  hour). The rules they check were pulled out into plain functions (`FWRInventoryRules::FindAmmo/NextAmmo`,
  `FWRCreatureDef::FoodValue/CanHunt`, `AWRGameState::IsNightAt/DaylightAt`).
- **`-wrworld=<name>`** gives a server its own world save (`Saved/ServerDB/world_<name>.json`); the arena tests use it,
  so tests running side by side no longer load each other's tames and pieces.
- Fixed: E next to a wild creature and a station opened the station's menu instead of feeding the creature; the nearer
  one wins now.
- Fixed: a creature's lunge, charge or stomp hit any hostile it touched, so a tame's lunge could hit a creature you'd
  knocked out (costing effectiveness); special attacks pass over knocked-out creatures unless that was the target.
- `WRTameAll <order>`: every tame of yours within 30 m takes the order (a whistle: all stay, all follow...).
- The full suite passes: 13 automation tests and 197 checks over 15 bot tests (`Tools\alltests.ps1`, about 40
  minutes). The taming test ran three times in a row clean after its scenario was made deterministic (tames parked,
  the Rimeclaw rooted before it wakes).

## 2026-10-25: test pass

- The older bot tests now check what they test and end like the rest (a PASS/FAIL line per check, "N checks, M
  failed", exit 1 on a failure, no errors in the logs): `bosstest` (16 checks), `buildtest` (16), `mptest` (9),
  `persisttest` (7), `socialtest` (14), `spelltest` (19), `terrain/walktest` (5) and `terrain/hazardtest` (6). Each has
  its own fresh world save (`-wrworld=<test>`) and stops once its bots are done. On the way: buildtest's crop plot was
  placed out of reach and never built, and spelltest learned a branch node before its trunk.

## 2026-10-25: creatures that hunt, flee, sleep and fight differently

- **Attack variety** (`attacks` in `creatures.json`, numbers in `tuning.json` `creatureAI`), each telegraphed: a
  **lunge** that leaps where its target will be (Cinderfang, Gloomhowl, Rimeclaw, Magmaw), a **charge** down a marked
  strip that knocks you back (Emberhorn, Frostantler), a **stomp** that hits everything in a marked ring (Basaltback,
  Woolly drudge), and **spit**, a glob of fire or frost from range (Magmaw spits first then leaps, Scorchwing,
  Glacimaw). Bites are unchanged; tames use their specials too. A rooted or frozen creature can't leap or charge.
- **Food chain**: carnivores get hungry every few minutes and hunt the nearest wild non-carnivore they can take (up
  to 1.3x their size, pack hunters 2x), run it down (pursuit speed, no flanking on running prey, a longer leash on a
  hunt), and the pack shares the kill and eats. Prey that's hunted bolts in bursts (fast ones like the Ashstrider can
  get away); neutral prey fights back. Basaltbacks and Woolly drudges are too big to hunt. Wild creatures otherwise
  still never fight each other.
- **Morale**: a creature below 25% health runs from what's hurting it, or below 50% when a packmate just died;
  passive animals bolt when hit. Bosses and their minions never run.
- **Day and night** (`activity`): day animals sleep at night and night hunters (Gloomhowl, Glowmoth, Aurora fox) by
  day. Asleep, a creature lies still and notices you at a third of the distance ("(asleep)" on its label), and a hit
  wakes it; night hunters notice you from 40% further at night.
- Dev and test commands: `WRSpawnAt <creature> X Y`, `WRCreatureHP <creature> <fraction>`; `Tools/aitest.ps1
  [-Shots]` stages a Cinderfang pack hunt (Pumicehog killed and shared, Ashstrider ignored once they're fed), the
  Gloomhowls asleep by day and hunting at night, a hurt Rimeclaw running, and a charge, stomp, spit and lunges. The
  ranged test now roots its target as it spawns (fresh Cinderfangs lunge at you).

## 2026-10-25: day and night

The world clock (`AWRGameState`, `clock` in tuning.json) now shows on every client, on the island and the arena.

- **Sun and moon**: `AWRSky` (spawned on every machine that renders) turns the map's sun with the hour: it rises in the
  east at dawn (6:00), crosses the south at 65 degrees and sets in the west at dusk (20:00), and the atmosphere reddens
  it on the way down. A moon rides opposite it as a second atmosphere light: a disc in the sky, moonlit clouds and fog.
- **Darker but playable nights**: the sky light is lifted at night so shapes still read, the fog goes deep blue, and
  auto-exposure may only brighten so far (otherwise moonlight looks like day). Numbers in tuning.json `sky`.
- **Lights at night**: the Hearth and the forge have a fire's warm glow (torches and braziers already had theirs).
- **HUD clock**: "Day 3   21:40" top right, pale blue at night.
- **The time carries over a restart**: the world save keeps the clock (`clockHours`); a new world starts at
  `clock.startHour`.
- Building: an **upper wall** (2 m, wood or stone) closes the gap a one-cell sloped roof leaves above its high side.
- `Tools\skytest.ps1` (10 checks): a bot builds a hut with a torch, a brazier, a claim and a Hearth, jumps the clock to
  noon, sunset and midnight and reads the client's sky (`WRSky`) at each, checks the clock runs at clock.dayMinutes and
  that a restart keeps the time. `-Shots` takes the hut and the moon at each time of day; `-Arena` runs it on the arena.

## 2026-10-25: ARK-style taming

- **Knock it out, then feed it.** E on a knocked-out creature opens the **Taming menu**: give it all of a food at once
  (kibble or what it eats) and it eats from that stash on its own, one item every 30 s; taming moves while a meal is
  digesting and stalls when the stash runs dry. The taming times (60 / 300 / 900 s by difficulty) are seconds of eating
  plain food. A creature that **wakes up loses its progress** (the food it hasn't eaten stays in its stash).
- **Kibble** (workbench: cooked meat, 3 berries, an egg, makes 2): every tameable creature eats it, it counts double and
  costs no effectiveness. Eggs come from tamed Snowpuffs, so kibble is a second-tame thing, like ARK.
- **Narcotics keep it under**: each one adds 30% torpor, without the hit that a dart or arrow is. Knocked-out creatures
  drain torpor slower now (250 s from full), so a medium tame fits in one knockout on kibble and a hard one needs
  narcotics.
- **Taming effectiveness** starts at 100%, drops 6% per hit while it's out (tranq ammo too: give narcotics instead) and
  1% per plain-food meal. The tame gets **+health and +bite of up to 50%** from it (`taming.bonusAtFull`); eggs and
  hand-fed calm creatures come out at the full bonus. The bonus is saved with the tame.
- A **taming panel** on the HUD for the nearest knocked-out creature: torpor and when it wakes (from the server's own
  drain, red under 30 s), progress, effectiveness, stash, and "tamed in ~N s", "needs N more raw meat", "it wakes first:
  give it narcotics" or "hungry". `WRTameStat` shows effectiveness, stash, bonus and max health.
- Fixed: your own tames attacked a creature you'd knocked out (they took it as your combat target) and could kill it; tames
  leave knocked-out creatures alone now, and a tame told to stay only fights within 15 m of its post (it crossed the map).
- Fixed: a quick shot could fly the wrong way: the server checked the aim point against its copy of your view, which can
  be a frame behind a flick. The shot now carries the view direction, and the crosshair trace sees creatures (low ones
  sent the shot at the ground behind them).
- Every taming number is in `tuning.json` (`taming`), and the Taming menu / HUD lines are `WRTameGive <food>` and
  `WRNarcotic` for bots. `Tools/tametest.ps1` knocks a Cinderfang out with two tranq arrows, costs it effectiveness with
  a stone arrow, keeps it under with a narcotic and tames it on kibble (+47%), lets a part-tamed Rimeclaw wake up (back to
  0%), and checks the tames and their bonus survive a restart; `-Shots` takes the panel and menu screenshots.

## 2026-10-25: building a house

A two-room, two-storey house with stairs and a gable roof now goes up the way a player expects, and
`Tools\housetest.ps1` builds one. Before, only a one-room box worked: pieces could be stacked into the same spot, the
ghost showed green for things the server then refused, outer corners had holes, the "roof" was a second flat floor,
the stairs a single plank, a wooden building past two storeys collapsed, and nothing could be removed in game.

- **Ceilings sit on walls, a second floor you walk on**: the build ghost picks the storey you're looking into (a floor's
  surface counts as its storey, so aiming at the upper part of a wall no longer jumps to the next one); floors / ceilings,
  roofs and gables go on top of it. Walls stacked straight on walls, pillars or foundations cost no span (they carry
  the weight down), so a wooden building can go up storey after storey; reaching sideways still uses wood's 4 / stone's 6.
- **One piece per spot**: a door, doorway, window, wall or gable can't go on an edge that already has one, a floor or
  roof not into a cell that has one, and stairs keep the opening above them clear. The ghost turns red with the reason
  (no support, something is already there, the stairs need this opening) before you click: support values replicate,
  so the client checks the same rules as the server.
- **New pieces**: a **doorway** without a door (between rooms), a **sloped roof** (rises 2 m across a cell, with eaves;
  R turns which way, two facing ones meet at a ridge) and a **gable** (the triangle that closes a roof's side; R flips
  it). **Stairs** are eight treads between stringers with a hidden ramp you walk up, ending level with the floor above.
  Walls, windows and doorways run 10 cm past each end so corners close.
- **Planks and stone blocks**: built pieces wear world-aligned materials (`Tools/make_build_materials.py`,
  `/Game/Building`): 20 cm boards with staggered joints and grain for wood, 45 x 90 cm blocks in running bond for stone.
  The ghost keeps its green / red tint.
- **Demolish mode**: the top of the build menu; aim at a piece of yours (it turns red), LMB removes it for half its
  cost. `WRDemolish x y z` does the same from the console.
- **Build menu** in groups with headings (wood building, stone building, crafting/storage/beds, land claim, defense,
  decor); names say what pieces are for ("Wood floor / ceiling", "Wood stairs (one storey)").
- `Tools\housetest.ps1` (25 checks): foundations, a wall, a ceiling and an upstairs wall go through the ghost exactly as a
  player aims them (and land where expected); the expected refusals happen; the bot demolishes a pillar, climbs the
  stairs to the first floor, and walks in through the front door and the inner doorway; a server restart loads all 34
  pieces back. `-Shots` adds screenshots. The survival test's hut now gets a sloped roof and two gables.
  Bots: `WRGhost <piece>` + `WRLook` + `WRGhostPlace` place through the ghost. `Wildreach.Building.Rules` covers the
  snapping, slots, support and storey rules.

## 2026-10-25: ranged weapons are crafted

- **By hand** (B menu): throwing spear (4 wood, 2 stone, 2 fiber), bola (6 fiber, 3 stone), 3 stone arrows
  (wood, stone, fiber), tranq arrow (stone arrow + narcotic), tranq bolt (crossbow bolt + narcotic).
- **Workbench**: hunting bow (10 wood, 12 fiber, 2 hide), blowgun (6 wood, 4 fiber, 1 hide).
  **Forge**: 6 crossbow bolts (copper ingot, 2 wood); the crossbow at Hearth tier 2 (3 bronze ingots, 8 wood, 6 fiber).
  **Alchemy table**: the new **narcotic** (3 berries steeped with a raw meat, makes 2), and torpor darts now take
  narcotic + fiber (was 2 berries, 2 fiber), so every knockout goes through it.
- Bows, crossbows and blowguns roll **quality** like swords: quality x roll scales the weapon's own damage and torpor
  (the ammo's share is fixed), each shot wears it by 1 (`ranged.wearPerShot`), and worn out it hits at half.
  It's repaired where it's made: the station menu shows "Repair Hunting bow (x/250)" at the workbench, and the forge
  says where to go. Spears and bolas stack, so they're crafted in stacks like ammo, not one rolled item each.
- `tuning.json` has a `ranged` section with every ranged number the code was defaulting (aiming camera, spread, throw
  release, projectile size and lifetime, bola limits, wear).
- The rules test still checks the crude tools need only wood and stone; every other hand recipe now has to take
  things gathered bare-handed (wood, stone, fiber, berries) or made by another recipe, and every ranged weapon and
  ammo has to have a recipe. `Tools/crafttest.ps1` crafts all of them at the arena's stations, then wears a bow by
  shooting and repairs it at the workbench (the forge refuses).

## 2026-10-25: ranged weapons

- **A ranged slot** next to the sword and shield: a hunting bow (stone and tranq arrows), a crossbow (bolts and tranq
  bolts), a blowgun (torpor darts), throwing spears (stack of 5) and bolas (stack of 10). **G** swaps between the
  sword and shield and the ranged weapon, **right mouse** aims (the camera pulls in over the shoulder, the view
  narrows, you walk at half speed and face where you look), **left mouse** fires or throws at the crosshair, and the
  **mouse wheel** picks the ammo. The HUD shows the weapon and what it's loaded with; firing from the hip spreads 4°.
  A bite that staggers you also stops you shooting.
- Shots are real projectiles with drop. Arrows, bolts, darts and spears **stick** where they land, tip first (and ride
  along on a creature they hit); a thrown spear is left on the ground to pick up again. A **bola** roots small
  creatures (new `Rooted` status, no movement) and slows big ones. Tranq ammo adds **torpor** on the hit, the start of
  taming: two tranq arrows or two torpor darts knock a Cinderfang out.
- Art: AI-made bow, crossbow, blowgun, spear, bola and arrow (`batch_ranged.json`; `normalize_gear.py` bow / pole /
  ball modes). Pole mode now turns an item onto its principal axes first: image-to-3D left the blowgun, spear and
  arrow lying on a slant, so they were held and flew crooked. 13 new Mixamo clips on both bodies: bow idle / walk /
  run / draw / aim / aim-walk / release / equip / put away, rifle aim / fire / reload (crossbow and blowgun), and a
  throw. Each shot plays its fire clip and then its reload.
- Holding them: `ranged.socket / along / face` in `items.json`, worked out from the skeleton. `"pose"` measures those
  directions in a body clip instead of the reference pose (arms hanging), and `"along": "hands"` runs the weapon level
  from the trigger hand toward the other hand: the crossbow and blowgun sit at the cheek in the rifle-aim pose, and the
  spear is carried level, blade forward. Mixamo's rifle aim holds the gun ~25° left of where the body faces, so the
  body turns that much while aiming one.
- Adding clips to a survivor without touching its mesh: `Tools/import_anims.py` imports animations only onto the
  existing skeleton (Interchange, through a pipeline stack override: a bare pipeline in the import task is ignored
  and the default one imports a new mesh and skeleton). `survivor_build.py --rest-from` builds the clip FBX on the
  survivor's own rest pose and strips tracks for bones the survivor lacks (the FBX exporter drops any clip that has one).
- The crosshair and `WRAimAt` use the survivor's own camera, so the art camera can watch a bot shoot.
- Bot and test commands: `WRRanged 0|1`, `WRAim 0|1`, `WRFire`, `WRAmmo 1|-1`, `WRAimAt <creature>` (holds over for
  drop), `WRHold <seconds>` (roots the wild creatures within 30 m), `WRClearCreatures` (removes them and the training
  dummies). `Tools/rangedtest.ps1 [-Body f]` fires every weapon at a fresh, rooted Cinderfang on the arena with
  screenshots: 9/10 hits on the male body (the spear fell short), 10/10 on the female, no errors.

## 2026-10-25: the survival loop works from a fresh spawn

A playthrough as a fresh bot on `L_Island` showed the basic loop didn't hold together: the island's trees, rocks and
shrubs were decoration (swinging at them gave nothing; the only gatherables were ~190 placeholder cones over 16 km²),
there were no tools, nothing could be made without a station, and the workbench only cooked meat and made waterskins.
Now a fresh survivor can do it all, and `Tools\survivaltest.ps1` plays it end to end.

- **Gather from the island itself**: a melee swing chops the tree, breaks the rock or picks the shrub in front of you
  (trees -> wood, rocks -> stone, shrubs -> fiber and sometimes berries). Each takes a number of hits, then vanishes
  for everyone and grows back later (`gathering` in `tuning.json`: per hit, hits, minutes). The used-up ones replicate
  through a small `AWRHarvestLedger`; the decoration itself stays local. Every gather shows a notice ("+12 Wood
  (Crude hatchet)").
- **Tools**: a crude hatchet and a crude pick, made **by hand** from wood and stone (they're at the top of the build
  menu, B), and a stone hatchet and stone pickaxe at the **workbench** (wood, stone, fiber). Tools work from your bag:
  the best hatchet you carry chops, the best pick breaks stone, ore and sulfur. Bare hands 1x, crude 1.5x, stone 2x
  (`"tool": {"kind", "yield"}` in `items.json`). Recipes with station `hand` are made anywhere.
- **Foundations sit into the ground** (`building.foundationSink`, 60 cm) so the floor is a walkable step instead of a
  waist-high ledge, and the slab runs deep, so slopes don't show a gap under it. A new foundation next to one you built
  levels with it; otherwise it sits on the ground at its cell's centre, wherever you aim.
- **Placing a workbench, forge, Hearth or totem shows a preview**: the ghost was invisible (those are child actors only
  the server spawns).
- **Doors swing on their hinge** instead of turning in the middle of the doorway.
- Sulfur now counts as mining (pick, mining XP), as the chop clip already assumed.
- **E uses the nearer** of a door / chest / bed / crop / claim and a station, which is what the prompt already showed:
  a workbench inside a small hut no longer opens its menu when you go to close the door, and the server's interact
  picks the door rather than the wall beside it. The build menu is titled "Build & craft".
- The **chop clip** plays at island trees and rocks too, and the gather crouch at shrubs.
- `WRGather tree|rock|shrub|node|any|off`: the test bot walks to the nearest one and gathers with light attacks.
- `Tools\survivaltest.ps1` (23 checks): a fresh fire survivor on the island gathers bare-handed, crafts the crude
  tools, gathers more with them, builds a hut (foundation, three walls, a door, a roof) and a workbench out of what it
  gathered, opens the door and walks in, crafts the stone tools at the bench, closes the door from inside and gathers
  more again. `-Shots` adds screenshots (a tree before and after felling, the hut from three sides and through the
  door, a chop). It backs up the island's world save and puts it back.
- Known: tools don't wear out yet (durability is only saved for equipment).

## 2026-10-25: the humanoid bosses have bodies

- **Vulkarn, Grimjaw and the Obsidian Warden** are AI-made, rigged on Mixamo and animated with its Creature Pack
  (breathing idle, walking, run, swipe / punch / jump-attack attacks, roaring, dying). Creatures with several attack
  clips (`attack`, `attack2`, `attack3` in `creatures.json`) take them in turn, and every creature attack clip is now
  fitted to the swing's length, so the hit lands with the telegraph. Bosses **roar** when they enter a new phase
  (`roar` clip; `Phase` replicates with a notify).
- **Ignessa** is a winged fire fae: `rig_special.py --body fae` gives her a body, a head and two hinged wings that fan
  while she floats; her fly / hover clips map to Run / Idle.
- Every creature now has art except the training dummy. The **wisp** (Ignessa's summons) is a glowing orb: creatures with a `glow` value and no mesh get an emissive sphere in their colour (`/Game/Creatures/M_Glow`, made by `Tools/make_glow_material.py`) and a point light that bright.
- Image-to-3D brutes often fuse a hand to a thigh: `survivor_build.py --cut-stretch 4` drops faces that stretch past
  4x their length during any clip (only the clips count; the T-pose bind itself is ignored) and the scraps left over,
  then closes each hole it leaves with a patch textured from the faces around it.
- Fixed: the shield could lie flat like a tray. The skeleton's reference pose in Unreal isn't always the T-pose (it
  can be a clip's first frame, arms hanging), so the shield's face now comes from the arm itself: away from it,
  between up and out from the body.
- Mixamo without Raven at the keyboard: the decimated copy goes into the page as text; wide bodies get a tiny
  framing triangle so the marker view shows them whole (`Tools/art/README.md`).
- Fixed: packaging crashed cooking the Barghest pack's mane and tail clips (`Assertion failed: !Hash.IsZero()`: they
  have no skeleton in the pack). The game never used them; they and their meshes moved out of `Content` (kept in
  `C:\Dev\WildreachArt\replaced\barghest_parts`). The pack is git-ignored, so re-adding it from Fab brings them back.

## 2026-10-24: a second body, a real sword and shield

- **Female survivor**: the second AI survivor is rigged on Mixamo with the same 55 animations
  (`/Game/Characters/SurvivorF`). The main menu has a **Male / Female** choice, sent as `?Body=f` on the join URL,
  kept on the PlayerState and replicated with each pawn, so everyone sees the body you picked. Bodies are variants
  under `"bodies"` in `Data/player_art.json`; each overrides any top-level field.
- **Real sword and shield**: an AI-made one-handed sword in the right hand and a round iron-rimmed shield strapped to
  the left forearm, replacing the cube blade. `Tools/art/normalize_gear.py` puts the grip at the origin and trims
  stray struts off the shield's back. The game works out the blade and shield-face directions from the mesh bounds and
  the T-pose skeleton (`weaponMesh`, `shieldMesh`, `shieldSocket`). First person hides the shield; the sword stays.
- **Gathering clips play**: swinging at a resource node right in front does an overhead chop for wood, stone and ore,
  or a crouching gather for plants; looting a bag, taking an egg or feeding a wild creature plays a pick-up for
  everyone.
- **Jump fixed**: the jump clip no longer adds its own hop on top of the real jump, and the fall starts airborne.
- `Tools/art/survivor_build.py --cut-stretch 2.5` removes faces that tear when animated (image-to-3D bodies sometimes
  fuse a hand to a thigh), measured against the model's own pose, plus the scraps it leaves.
- Fixed: `Tools/import_prop.py` re-parented every prop material under `/Game/Props` (the caves' tinted rock
  included) to the plain prop material. It now fixes only what it imports.
- `Tools/playershots.ps1 -Body f` frames the female body.

## 2026-10-24: the player has a body

- **Custom survivor** (Raven's pick over the UE mannequin): an AI-made male survivor (T-pose concept, so Mixamo can rig
  it), rigged on Mixamo and animated with the Sword And Shield pack (49 moves) plus a dodge roll, an overhead chop,
  gathering, picking up, swimming and treading water. 55 clips in `/Game/Characters/Survivor`.
- `Data/player_art.json` drives it: mesh, facing, and which clips play for idle / walk / run (play rate matched to the
  real speed), falling, blocking, dodging, swimming, light and heavy swings (fitted to the swing's length), spell casts,
  hit flinches and death. The placeholder blade is now a sword held in the right hand, its grip worked out from the
  skeleton. First person hides the body.
- `Tools/art/survivor_build.py` copies Mixamo's rig from the decimated copy it was made on onto the full textured mesh,
  moves the rest pose to the animations' T-pose and makes the clips play in place; see `Tools/art/README.md` for the
  Mixamo steps (and the page's quirks). `Tools/playershots.ps1` frames the player with `WRArtCam me`.
- Known: the female survivor and the four humanoid bosses are built and Mixamo-ready but not rigged yet (the bosses'
  arms-down poses will need T-pose versions); gathering, chopping and pick-up clips are loaded but not yet triggered by
  the game; the jump clip's own hop adds to the real jump; the sword is still the placeholder cube.

## 2026-10-24: real art, part 2 (every wild creature, terrain polish)

- **Every wild creature now has art** (19 of 25 creatures; the four humanoid bosses and the wisp remain):
  Glowmoth (flat moth that hovers and flaps), Glacimaw (ice worm that slithers and rears to strike) and Snowpuff
  (fluffy flightless bird) from the AI pipeline, with new rigs (`rig_special.py --body moth|worm`, `--legs 2`);
  Gloomhowl (pale Barghest), Scorchwing (ember Mountain Dragon) and Skaldrith (ice Mountain Dragon, the boss) from the
  QuadrapedCreatures pack with tinted materials (`Tools/art/creature_tints.py`, `wire_pack_creatures.mjs`).
- Creatures can override materials per slot (`materials` in `creatures.json`), and flyers play `fly` / `hover`
  animations while airborne.
- **Lava and ice are one continuous surface** each (procedural mesh with shared corners), so slopes are smooth
  instead of stepped tiles.
- **Caves are sculpted in Blender** (`Tools/art/cave_gen.py`, Raven asked for this over the blocky look): a rough rock
  mound with a domed chamber (~24 m across, ~10 m high) and a ragged, recessed entrance tunnel carved out, three
  variants picked by position, tinted rock per biome. Collision is the mesh itself (`Tools/import_cave.py`) and the
  landscape stays the floor. The old block shell (now boulder-covered) is only a fallback.
- **Ridge cliffs**: 4.7k large boulders on the ridge's steep faces (`basalt_cliff` / `ice_cliff`), hiding the
  stretched landscape triangles there. Decoration only, so the ridge is still a wall. Existing placements unchanged.
- **More trees**: charred trees come in four models (two new: a split snag and an ember-lit dead tree) and the
  tundra mixes five (spruce, wind-bent mountain pine, snow-laden fir and a frosted birch are new).
- **Fixed: trees floated on slopes** (Raven spotted it): every tree, rock and shrub now stands on the lowest ground
  under its footprint (`dressing.mjs`), so the uphill side buries instead of the downhill roots hanging in the air.
  Positions are unchanged; trees dropped 0.9 m on average.
- **Fixed: ice sheets stretched into the sky** at the glacier plateau's edge; surface corners now only join cells
  within 7 m of each other (steep river beds stay joined, plateau edges split).
- Packaging: the pack creatures' meshes and animations are in `DirectoriesToAlwaysCook`.
- Checks: `Tools/terrain/tree_shots.ps1` takes eye-level shots among the trees in both biomes.

## 2026-10-24: real art, part 1 (creatures and terrain)

- **13 creatures made with the local AI pipeline** (`Tools/art/README.md`): Pumicehog, the nine four-legged ones
  (Magmaw, Basaltback, Emberhorn, Ashstrider, Rimeclaw, Frostantler, Rimeshell, Aurora fox, Pale Hunter) and the three
  six-legged ones (Cinderfang, Woolly drudge, Kilnmite). Each has Idle/Walk/Run/Attack/Hit/Death.
  The rigger does six legs (tripod gait), adds a middle leg pair to four-legged models (`--add-mid-legs`), and
  lengthens foreshortened torsos (`--stretch`). `Tools/creatureshots.ps1` + `WRArtCam` screenshot a batch in game.
- **Terrain textures** (`Tools/terrain/build_terrain_materials.py`): the landscape material uses the MW Landscape
  Auto Material pack: dark ash with stony patches and black sand in the west, snow and pale sand in the east, basalt /
  frost rock on steep slopes. New `M_Rock` (boulders, cave walls), `M_Lava` (glowing, flowing) and `M_Ice` (glossy).
- **Dressing uses real meshes**: AI-made charred trees (two kinds) and snowy pines (`Tools/import_prop.py` ->
  `/Game/Props`, Nanite, invisible trunk collision as before), SimpleRocks boulders (same footprint and collision as
  before), GV shrubs, and rock-textured cave walls; falls back to the engine shapes when a pack or prop is missing.
- **Packaging**: creature art and dressing meshes are loaded by path, so they're now listed in
  `DirectoriesToAlwaysCook` (a packaged build would otherwise have shipped placeholder shapes).
- **Fixed**: art creatures whose radius exceeds their half-height floated (the capsule grows to the radius); the
  rigger ignored `--head`; re-importing a creature kept the old texture and animations (the importer now refuses).
- Known: lava tiles step visibly on slopes (needs one continuous surface); shrubs stay green in the volcanic west (the
  pack's leaf colour ignores tints); one pine model for the whole tundra; cave shells are still boxes (now rock-textured);
  the sawtooth shadow on the steep ridge face remains.

## 2026-10-24: playable with friends

- **Main menu** (shown when the game runs on its own): name, Fire or Frost, **Host** (your game becomes a listen
  server on UDP 7777) or **Join** by IP; remembered between runs. F10 returns to it. `Tools/package.ps1` makes a
  shareable Windows build with a players' README.
- **Paths menu (P)**: both trees with ranks, costs, branch gates and points to spend; Enter learns.
- **Every tree node works**: spells Fire wall, Lava pool, Meteor (fire) and Frost nova, Ice lance, Ice wall,
  Blizzard (frost); weapon arts Molten edge, Molten cleave (leaves lava), Flurry; passives spreading flames, fuel the
  fire, wildfire, explosive bolt, overheat, searing parry, brittle, cold return, chain shatter, cold riposte, frozen
  moment, whiteout. Numbers in `tuning.json` `spells.*` / `passives.*`.
- **Map list (M)**: bosses, mini-bosses, passes, camps and caves by distance with a compass direction.
  **Chat (T)**: everyone on the server sees it.
- **Island dressing**: 26k placeholder trees, rocks and shrubs and six midland caves (rock tunnel + dark chamber
  with rich ore at 12% gem odds, sulfur gas or slick ice, a Kilnmite or Glacimaw colony), all generated from the
  heightmap into `Data/island_dressing.json` and built on every machine at runtime.
- **Biome gear checks**: the lava river burns without lava resistance (fire main path, fire-infused armor, or a
  mount); slick ice on the tundra rivers and glacier plateau without ice resistance (frost main path, frost-infused
  armor). HUD warning when you're standing in one.
- **Fixed**: clients used their own default server preset, so lock-on and PvP disagreed with the host; the host's
  settings and everyone's clan now replicate. The tame test no longer races a wandering herd animal.
- Tests: `spelltest.ps1`, `terrain/hazardtest.ps1`; `island_shots.ps1` also covers caves, lava and ice.
- Known: hazard tiles are flat placeholder slabs; decorations and caves stop drawing at ~250 m (the World
  Partition loading range; HLODs would fix distant views); a dedicated-server package waits on the source engine build.

## 2026-10-23/24: the rest of the first playable (batches 1–5)

Everything below is placeholder art (engine shapes, tinted) with numbers in `Data/*.json`, all first drafts to tune in playtests. Each batch has a bot test script in `Tools/`.

- **Crafting & equipment** (`crafttest.ps1`): recipes by station (forge, armorer, alchemy table, workbench) from `Data/recipes.json`; quality tiers Crude→Masterwork with stat rolls; gem sockets; fire/frost infusion with path essences; repair and +1..+10 upgrades with shards; the Hearth's boss cores raise station tier. Weapon/armor durability, armor damage reduction.
- **Building** (`buildtest.ps1`): snap grid, foundations/walls/floors/doors/gates/chests/beds/crops/pens/stations from `Data/pieces.json`; support (wood spans 4, stone 6) with cascade collapse; code locks; land claim totems with upkeep and decay; raids damage pieces; the world saves to `Saved/ServerDB/world_<map>.json`.
- **Creatures & taming** (`tametest.ps1`): the 17-creature roster (pack hunters, flyers, burrowers, herds, critters); knockout + feed, offer food, steal an egg (nests with angry guardians) and path magic; torpor darts; tame orders (follow, stay, aggressive, passive, release); rideable mounts; Glowmoth light, ore-mining tames, pen produce; 2-tame limit; tames saved with the world.
- **Bosses** (`bosstest.ps1`): Vulkarn (anvils vs lava floods, a tongs grab you can parry, white-hot phase 2, hidden phase 3), Skaldrith (ice pillars block breath and shatter, flight and dives, hit his wings to ground him, whiteout phase 3), Obsidian Warden (shell; chill cracks it faster), Ignessa (airborne, exploding wisps, lands when they're gone), Grimjaw (regenerates unless burning), the Pale Hunter (invisible in blizzards, footprints, fire reveals). Telegraphed attacks, HP +80% per extra player or tame, ≥10% of the damage earns your own loot (cores, essences, parts, shards, trophies), boss HUD bar, respawn time from the server preset.
- **Life skills, server settings, clans** (`socialtest.ps1`): 15 life skills (levels 1–100, perks at 25/50/75/100; K opens the menu) wired into gathering, crafting, potions, food, crops, pens, building, taming and loot. Server presets `pvp_standard`, `pve`, `casual_coop`, `playtest` (default: 10× XP) and `custom` (`Saved/ServerDB/server.json`), picked with `-wrpreset=`. Clans (`WRClan create/invite/join/leave/kick/info`) share claims, doors, chests and tames, and can't hurt each other. Safe zones at the spawns. PvP and PvP-in-boss-arenas switches, offline base protection, death penalty gentle / Souls-like / drop / full loot with loot bags.
- **Island rebuilt** with the six boss spawners, spawn safe zones and starter camps; walk test still passes.
- Tuning overrides for tests: `-wrtune=key:value,key:value`.
- Known gaps (caves and foliage arrived 2026-10-24): fishing, engineering and swimming have no XP source; perks marked "not active yet" wait for their systems; the bounty and creature-raid settings exist but nothing uses them; boss loot goes straight to inventory (no loot bags).

## 2026-10-23: the island (M3 step 2)

- **Layout approved** (`Docs/terrain/LAYOUT_PROPOSAL.md`): island, hard-wall ridge, two passes, Vulkarn in the crater, Skaldrith on the glacier bowl, one water + one lava river on the volcanic side, middle spawns moved toward the passes, ~10 km² for the first playtest.
- **`L_Island`**: the full 4 × 4 km landscape (4033 × 4033 samples at 1 m, Z range ±1 km) as a World Partition landscape in 256 streaming pieces. It's now the default map for `play.ps1`, the server and the editor.
  - Built by `Tools/terrain/build_island.ps1`: Node exports the heightmap, then the editor (a window opens and closes by itself) imports it through `UWREditorTerrainLibrary`, waits for the landscape's GPU layer update, and saves.
  - Placeholder auto-material: dark ash west, snow east, rock on steep slopes. Sea plane, sky and lighting.
  - From the layout data: 6 spawns (biome-tagged), fire/frost altars at the two boss sites, 6 creature packs by zone, 124 resource nodes (wood/stone/copper everywhere, sulfur west, lichen east).
- **Walk test** (`Tools/terrain/walktest.ps1`), with real character movement: north-west spawn → north pass in 3.6 min, then onward to the tundra (5.9 min total). Middle spawn → north pass in 5.6 min, fording the river. Walking at the ridge mid-island gets stuck, so the wall holds.
- Fixed: rivers were 22 m deep trenches that trapped players; now 6 m deep, fordable, with gentle banks.
- Dev commands: `WRTeleport x y`, `WRLook yaw pitch`, `WRWalkTo x y`. `play.ps1` takes `-Map island|arena|grid -Path fire|frost -Name You`.
- Known: placeholder material only (no textures); rock barely shows on the ridge; a sawtooth shadow artifact on the steep ridge face at distance; no PCG foliage yet.

## 2026-10-22: M1 combat core + M2 paths (autonomous build session)

### Combat (M1)
- **GAS** set up: ability system on the PlayerState for survivors (survives death), on the pawn for creatures. One replicated attribute set: health, stamina, poise, hunger, thirst, Heat, Chill, burn/frost buildup.
- **One damage pipeline** (`UWRCombatLibrary::ApplyHit`, server only) used by every source: block (front 70°, stamina cost 10–25 by hit size, guard break at 0 stamina), parry (first 0.2 s of a block, staggers the attacker), dodge i-frames, poise → stagger → riposte (×3), Heat damage bonus (up to +30%), frostbite (+15% damage taken), Permafrost (+15% vs slowed).
- **Statuses:** Burn (DOT), Frostbite + Slowed, Frozen (frostbite on an already slowed target), Shatter (heavy hit on frozen; spends all your Chill for up to double the burst), Stagger. Replicated as gameplay tags; bodies tint by status.
- **Abilities:** light attack, heavy attack, dodge roll (root motion), block/parry (hold), Fire bolt, Frost shard, Flame slash, Ice slash, creature bite. Stamina costs and timings from the Starting numbers tab.
- **Combos:** Thaw (25/25: fire on a frozen target bursts and thaws it) and Balance (50/50: Heat and Chill feed each other).
- **Netcode:** attack/block slowdowns and sprint are predicted movement flags (no rubber-banding); hits are confirmed by the server.

### Paths (M2)
- Fire and Frost trees generated from the design doc (`Tools/data/extract_trees.mjs` → `Data/paths/*.json`).
- XP curve (point n costs 100 + 10n), 150 total / 100 per path, trunk-first, branch gates by points spent, root passive on the main path only, quick slots (8, auto-filled), character level = points ÷ 3 driving health/stamina (exactly 250/150 at 50).
- Main path from the join URL until there's a creation screen; spawn in its biome. **Boss altars** (E to interact) take/swap the subclass; progress is kept per path.
- **Persistence v1:** JSON per player in `Saved/ServerDB/players/`, autosave every 10 s, on logout and shutdown.

### Creatures & world
- `Data/creatures.json` (dummy, Cinderfang, Gloomhowl, Rimeclaw, Magmaw); stats from the zone tier's starting numbers.
- Training dummy (never dies, resets), pack-hunter AI (flanking, leash, give-up), creature spawner.
- `L_CombatArena` test map (dummies, both packs, both altars, biome-tagged spawns).

### Tools & tests
- `Tools/test.ps1`: 6 automation suites: XP curve, character level, tree shape, buy rules/caps, damage math, and a 12-step deterministic combat scenario in a real world. All pass.
- `Tools/mptest.ps1`: dedicated server + scripted bot clients (PvE/PvP), summarises hits/statuses/abilities/corrections from the logs.
- `Tools/persisttest.ps1`: build a character, restart the server, rejoin, check it's intact.
- `Tools/shots.ps1`: rendered client takes screenshots from both camera views.
- Dev commands (console / `-wrbotcmds`): `WRGivePoints`, `WRAutoSpend`, `WRBuy`, `WRSetMain`, `WRSetSub`, `WRWeapon`, `WRSpawn`, `WRStatus`, `WRHeal`, `WRKillMe`, `WRStarve`, `WRGoToAltar`, `WRInteract`, `WRView`, `WRBotPause`, `WR.ReloadTuning`.

### Stat nodes
- 13 stat nodes now do something (data-driven via `nodeEffects` in tuning): ignite chance, searing heat, long burn, crushing blast, heated blade, bellows, tempered, frostbite, deep freeze, hard break, keen edge (crits), light step, chilling touch. Ability nodes past the trunk (Fire wall, Meteor, Ice lance...) are still to build.

### Inventory (M5 start)
- 30-slot inventory on the PlayerState (server-authoritative, owner-replicated), items from `Data/items.json`, stacking + weight, starting kit (3 minor healing potions, 2 cooked meat, 2 waterskins).
- **Q** drinks a potion (healing only from potions, 6 s belt cooldown), **Z** eats, **X** drinks. HUD belt line shows counts, cooldown and carry weight. Inventory saves with the player.
- Dev command `WRGive <item> <count>`.
- **Gathering:** resource nodes (`AWRResourceNode`: wood, stone, copper ore, sulfur crystal, lichen). Melee swings harvest them (heavy = double), nodes deplete and respawn. Arena has 8 nodes. Test bot mode `-wrbotgather`.

### Terrain (M3 step 1)
- Landmass proposal for sign-off: `Docs/terrain/LAYOUT_PROPOSAL.md` (island, meandering ridge, two verified passes, volcano + glacier boss sites, rivers, spawns, walk times). Nothing imported yet.

### Known gaps
- Placeholder art only (no downloads this session): greybox bodies, no animations.
- Stat/ability nodes beyond the four trunk abilities and the capacity nodes are tracked and buyable but have no gameplay effect yet.
- No lag compensation for melee yet; ~0.3 small movement corrections/s per client in bot tests, likely pawn-on-pawn collisions.
- Save key is the player name (`?WRName=`); real account ids come with EOS/Steam (M7).
