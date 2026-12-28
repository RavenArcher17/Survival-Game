// Lands built at runtime (cooks/build-biome-void.md 2.1-2.3): a land the island's map doesn't hold (the Corrupted
// wasteland first) is a data file in Data/lands/, its ground a pure function of the world-map's metres, built as
// chunks of procedural mesh on every machine (no replication, no map rebuild). Its POIs, rifts and hazards come from
// the same file (WRLandSites.cpp, WRRift.cpp).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "WRLand.generated.h"

class FJsonObject;
class UProceduralMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

/** A sub-zone (V1..V5): polygons or a road corridor, its ground colours and what lives and sounds there. */
struct WILDREACH_API FWRLandZone
{
	FName Id;
	FString Name;
	TArray<TArray<FVector2D>> Polys;
	TArray<FVector2D> Road;
	float RoadWidth = 0.f;
	FLinearColor Ground = FLinearColor::Gray;
	FLinearColor GroundAlt = FLinearColor::Gray;
	/** Its own colour for steep ground ("slopeRock": the Volcanic's basalt cliffs, the glacier's blue ice faces), or the
	 *  land's slopeRock when it has none. */
	FLinearColor SlopeRock = FLinearColor::Gray;
	bool bOwnSlope = false;
	float Rough = 0.9f;
	FName Region;
	FName Bed;
	TSharedPtr<FJsonObject> Decor;
	/** A heightfield land's zone (the Ancient forest): its letter in the land's zone grid, and specks of other colours
	 *  scattered through it (wildflowers in the meadow, moss in the leaf litter) by SpeckAmount at SpeckScale m. */
	TCHAR Letter = 0;
	TArray<FLinearColor> Speck;
	float SpeckAmount = 0.f, SpeckScale = 5.f;
	/** A layered ground's mix here ("layers": litter, moss, soil, grass, stones, sand; WRLand::LayerCount), or all 0. */
	float Layers[6] = { 0.f, 0.f, 0.f, 0.f, 0.f, 0.f };
	bool bLayers = false;
	bool Contains(const FVector2D& M) const;
};

/** A heightfield land's surface class (written per sample beside its heights): river bed, gravel bank, sand, a road... */
struct WILDREACH_API FWRLandSurface
{
	uint8 Class = 0;
	FLinearColor Color = FLinearColor::Gray;
	float Rough = 0.9f;
	TArray<FLinearColor> Speck;
	float SpeckAmount = 0.f, SpeckScale = 4.f;
	float Layers[6] = { 0.f, 0.f, 0.f, 0.f, 0.f, 0.f };
	bool bLayers = false;
	/** "soft": an area (snow, moss, cinder), not a line (a road, a bed): blended over the land's surfaceBlend m round each
	 *  sample, so its edge doesn't step along the 4 m grid (round 10: the snow's edge was a staircase). */
	bool bSoft = false;
	/** A soft surface's share of the land's surfaceBlend (land file "soft": 1 the whole ring; a trail's 0.35, so a road
	 *  isn't a band three times its width). */
	float SoftScale = 1.f;
};

/** A wash of colour over a band of the map (the frost on the tundra neck's ferns): y from Y0 to Y1 m, patchy by noise. */
struct WILDREACH_API FWRLandBand
{
	float Y0 = 0.f, Y1 = 0.f, Amount = 0.f, NoiseM = 30.f;
	FLinearColor Color = FLinearColor::White;
};

/** One shaping term of the ground (map metres): hole, gorge, ravine, flatten, road. */
struct WILDREACH_API FWRLandFeature
{
	FName Kind;
	FName Id;
	FVector2D A = FVector2D::ZeroVector;
	FVector2D B = FVector2D::ZeroVector;
	TArray<FVector2D> Points;
	TArray<float> Levels;      // road: the grade at each point; gorge: floor at A and B; flatten: [level]
	float R = 0.f, Width = 0.f, Depth = 0.f, Walls = 0.f, Blend = 0.f, LipDrop = 0.f;
};

/** The underground caves' shape (Tools/terrain/cave_shape.mjs CAVE: m). */
namespace WRCaveShape { inline constexpr float Join = 1.5f; }

/** One shape of an underground cave's air (Tools/terrain/cave_shape.mjs; map metres, z absolute). */
struct WILDREACH_API FWRLandCaveShape
{
	/** 0 a tube (a passage along P: x, y, floor, half-width; PH its height at each point), 1 a hall (an ellipsoid cut
	 *  flat by its floor: C its floor centre, R its half-axes along and across Yaw, H its height), 2 a shaft (a vertical
	 *  cylinder at C, radius R.X, from Z0 up to Z1). The caverns' own (cave_shape.mjs, 12-27): 3 a dish (a hollow in a
	 *  hall's floor at C, R its half-axes, H deep), 4 a fill (rock put back along P: x, y, its flat top, half-width; PH how
	 *  thick, 0 down to the floor: a ramp, a ledge, a bridge), 5 a pillar (at C, radius R.X, Z0 to Z1). */
	uint8 Kind = 0;
	FName Role;
	TArray<FVector4f> P;
	TArray<float> PH;
	FVector C = FVector::ZeroVector;
	FVector2D R = FVector2D::ZeroVector;
	float Yaw = 0.f, H = 0.f, Z0 = 0.f, Z1 = 0.f;
	/** A skylight's debris cone (land file "talus": floor, height, radius m; 0 height for none). */
	FVector Talus = FVector::ZeroVector;
	FBox Box = FBox(ForceInit);
	/** Signed distance (m, approximate: negative inside), the floor under the point and the shape's size there. Bench:
	 *  the cave's lava bench (height above the floor, depth; 0 depth for none). */
	float Air(const FVector& Pm, float& OutFloor, float& OutWidth, const FVector2f& Bench = FVector2f::ZeroVector) const;
	/** A dish's air under its hall's floor (negative inside). */
	float Dish(const FVector& Pm) const;
	/** A fill's or a pillar's rock (negative inside it); Calm: raised to how much the point lies on its walked top. */
	float Solid(const FVector& Pm, float& Calm) const;
};

/** A formation of a cave (drip, icicle, mite, icemite, column, icecolumn, rock, rimrock, bench, crack, sulfur, icefall,
 *  pool, trapped): at At (map metres), its sizes A and B (m), turned Yaw (deg). */
struct WILDREACH_API FWRLandCaveFeat
{
	FName Kind;
	FVector At = FVector::ZeroVector;
	float A = 0.f, B = 0.f, Yaw = 0.f;
};

struct WILDREACH_API FWRLandCaveLight
{
	FVector At = FVector::ZeroVector;
	FLinearColor Color = FLinearColor::White;
	float Intensity = 0.f, Radius = 0.f;   // radius in m
	/** Daylight thrown in by a skylight: its intensity follows the day. */
	bool bDay = false;
};

/** A field of open crevasses cut into a heightfield land's glacier (land file "crevasses", round 14: the Crevasse Maze):
 *  its frame (U across, V down the slope, map units) and its slots, each a trench down V: its middle (map m), half length,
 *  half width and depth (m) and the ramp its floor climbs to the surface at each end (m). WRLandCaves draws them as the
 *  caves' rock (their ice walls, the ground's lip over them); the maze's builder lays its bridges across them. */
struct WILDREACH_API FWRLandCrevasses
{
	FName Id;
	FVector2D At = FVector2D::ZeroVector, U = FVector2D(1.f, 0.f), V = FVector2D(0.f, 1.f);
	struct FSlot { FVector2D C = FVector2D::ZeroVector; float HalfLen = 0.f, HalfW = 0.f, Depth = 0.f, Ramp = 0.f; };
	TArray<FSlot> Slots;
};

/** An underground cave of a heightfield land (land file "caves"; Tools/terrain/cave_layout.mjs lays it, round_ground.mjs
 *  sites it and cuts the ground at its mouth and skylights): a small network of shapes joined smoothly (an entrance,
 *  chambers, passages, a crawl to a pocket, a squeeze, a ledge and its ramp, a skylight), its formations and lights,
 *  and the spots its contents stand on. WRLandCaves builds its rock and formations, AWRCave (or a hidden tube) and the
 *  world systems its contents. */
struct WILDREACH_API FWRLandCave
{
	FName Id;
	FName Biome;
	FString Name;
	/** The land's own cave this one is (land file "site", "theme": the forest's and the swamp's, e.g. the Badger Sett):
	 *  its site in that land's data file, and its AWRCave theme. */
	FName Site;
	/** A hidden tube's room (<tube>_r<room>): its contents are the tube's. */
	bool bRoom = false;
	/** A cavern (land file "cavern"; Tools/terrain/cave_cavern.mjs): great chambers, ramps, a bridge, a lake, a lair. Its rock
	 *  has the bigger noise (WRLandCaves LcAir) and is built only near someone. */
	bool bCavern = false;
	FVector2D Dir = FVector2D(1.f, 0.f);
	FVector Mouth = FVector::ZeroVector;
	/** A lava tube's bench (height above the floor, depth, m; land file "bench"): below it the way is narrower. */
	FVector2f Bench = FVector2f::ZeroVector;
	/** The main chamber's floor centre (a cave's big hall; a room's room). */
	FVector Hall = FVector::ZeroVector;
	TArray<FWRLandCaveShape> Shapes;
	TArray<FWRLandCaveFeat> Feats;
	/** The rock lip over the mouth (land file "brow": [x, y, z, along, across, up, yaw], map m): a solid ellipsoid the
	 *  cave's rock is drawn round (WRLandCaves), half in the hillside, overhanging the way in. */
	bool bHasBrow = false;
	FVector BrowC = FVector::ZeroVector, BrowR = FVector::OneVector;
	float BrowYaw = 0.f;
	TArray<FWRLandCaveLight> Lights;
	/** Where the contents stand (map metres): the ores in AWRCave's order, star iron, the hazard, the den, the cache. */
	TArray<FVector> OreSpots;
	FVector StarSpot = FVector::ZeroVector, HazardSpot = FVector::ZeroVector, DenSpot = FVector::ZeroVector, CacheSpot = FVector::ZeroVector;
	float CacheYaw = 0.f;
	bool bHasCache = false, bHasSpots = false;
	/** A cavern's more: ore over the seven, where packs live (W: 0 a small pack, 1 the lair's guardian), its chests (W of
	 *  At: the way it faces; Tier 1 a chest, 2 the great chest). */
	TArray<FVector> Veins;
	TArray<FVector4> Packs;
	struct FChest { FVector At = FVector::ZeroVector; float Yaw = 0.f; int32 Tier = 1; };
	TArray<FChest> Chests;
	/** The air's box (Bounds(0), kept). */
	FBox AirBox = FBox(ForceInit);
	/** Signed distance (m) to the cave's air at a map point with an absolute height (m): negative inside. OutFloor: the
	 *  floor of the shape nearest it, OutWidth that shape's size there (m).
	 *  OutCalm: how much the point lies on a ramp's or a bridge's walked top (0..1: the rock's noise is held down there).
	 *  Only: just these of its shapes (a cube's, WRLandCaves). */
	float Air(const FVector& P, float* OutFloor = nullptr, float* OutWidth = nullptr, float* OutCalm = nullptr, const TArray<int32>* Only = nullptr) const;
	/** The cave's air's box (map metres, z absolute), grown by Grow. */
	FBox Bounds(float Grow) const;
};

struct WILDREACH_API FWRLandDef
{
	FName Id;
	FName Biome;
	FString Name;
	/** The map it stands on (the round island's lands: "L_Wildreach"). Empty: the Old Island's map, as before. */
	FString Map;
	/** Its heightfield waits to be read until its map begins (a land of another map costs the one playing nothing). */
	bool bHeightfieldPending = false;
	/** A zone letter's own biome (the round island holds every land in one ground: "zoneBiomes"); empty: Biome. */
	TMap<TCHAR, FName> ZoneBiomes;
	/** Far detail levels (the round island, "lod"): a chunk at least LodRanges[k] m from the view uses every 2^(k+1)th
	 *  sample; ground you can stand on (collision) only within CollisionRange m of a player, a chunk round anyone else. */
	bool bLod = false;
	TArray<float> LodRanges;
	float CollisionRange = 600.f;
	/** The biome at a map point: its zone letter's (ZoneBiomes), else the land's. */
	FName BiomeAtMap(const FVector2D& M) const;
	FVector Origin = FVector::ZeroVector;      // game cm the map centre sits on
	FVector2D MapCentre = FVector2D::ZeroVector;
	int32 Seed = 1;
	float Grid = 5.f, Chunk = 200.f, DrawDistance = 900000.f;
	int32 ChunksPerFrame = 3;
	TArray<FVector2D> Crest;
	TArray<FVector2D> HeightCurve;
	float NoiseScale = 180.f, NoiseAmp = 4.f, FineScale = 55.f, FineAmp = 1.f;
	TArray<FVector2D> Coast;
	float CoastBeach = 90.f, CoastSea = 140.f, SeaFloor = -12.f;
	TArray<FWRLandFeature> Features;
	TArray<FWRLandZone> Zones;
	FLinearColor SlopeRock = FLinearColor::Gray;
	float SlopeFrom = 30.f, SlopeTo = 44.f;
	/** slopeRock.ice / iceClasses: steep ground of these surfaces (glacier, ice) shows this ice instead of the zone's rock
	 *  (round 7: a glacier's knob in the Snow Flats read as grey rock with ice stuck on it). */
	FLinearColor SlopeIce = FLinearColor::Transparent;
	TArray<uint8> SlopeIceClasses;
	/** Steep rock grown as walls like the ice (WRLandCaves): these surface classes, in RockWallBiome only (the forest's
	 *  basalt, the Great Falls' bowl; land file slopeRock "rockWallClasses", "rockWallBiome"). */
	TArray<uint8> RockWallClasses;
	FName RockWallBiome;
	/** Of those, the classes drawn as dark basalt (the Volcanic's look); the rest in the biome's own rock (slopeRock
	 *  "rockWallBasalt"). A RockWallClasses of 255 takes every class. */
	TArray<uint8> RockWallBasalt;
	/** Classes that grow rock walls in any biome, from the land caves' own steepness, in that biome's rock (slopeRock
	 *  "rockWallAnywhere": the Weeping Wall's scoured cliff round its falls, in the swamp). */
	TArray<uint8> RockWallAnywhere;
	/** The steepest-but-one a rock wall grows from (degrees; 0: the land caves' own, landCaves.wallFrom): the forest's
	 *  steep banks and slopes wanted no walls, only its cliffs (slopeRock "rockWallFrom"); its basalt keeps the default. */
	float RockWallFrom = 0.f;
	/** Classes that never grow a wall, however steep (slopeRock "noWallClasses": the Severance's cut walls and the layers'
	 *  trenches, where a wall pushed out of the face closed the gate's passage and the tunnels' mouths). */
	TArray<uint8> NoWallClasses;
	FBox2D MapBox = FBox2D(ForceInit);
	TSharedPtr<FJsonObject> Json;

	// ---- A content land (slice 9, the round island: the Corrupted wasteland's Data/wildreach_wasteland.json). A map whose
	// own heightfield land holds a function land's ground brings that land's content by a file of its own, the same
	// schema as its land file with every position in the map's metres: its places, rifts, features, zones, dens, bosses,
	// gathering. It builds no ground of its own ("groundFrom": the map's land whose ground it stands on): its heights are
	// that land's samples, its coast that land's shore, its zones the cells its file carries. Its actor waits for that
	// land's ground, then builds its hole walls and its places like the Old Island's land (WRLandSites, WRVoidWorld).
	/** The land whose ground this one stands on ("groundFrom": the round island's "island"); None for every other land. */
	FName GroundFrom;
	bool IsContentOnly() const { return !GroundFrom.IsNone(); }
	/** The Old Island's land this content was moved from (the file's own "id": "wasteland"); this land's Id is that and the
	 *  map's short name ("wasteland_wildreach"), so the Old Island's land keeps its id on every map. */
	FName MovedFrom;
	/** The ground land (GroundFrom), once both are read (Registry, SetCurrentMap); null before or on another map. */
	const FWRLandDef* GroundDef = nullptr;
	/** Its features and coast wait for the ground land's samples (read when its map begins: SetCurrentMap). */
	bool bContentPending = false;
	/** How the map moved its content whole about its middle (the Great Rift and the Unmade Place in it, "riftCentre"): an old
	 *  offset's angle a (degrees, about the old middle) lies at WholeTurn + WholeSense * a here (WholeSense -1: the map
	 *  mirrors the land, "mirrored"). 0 and +1 on the Old Island. Found from the moved places' angles (FinishContent). */
	float WholeTurn = 0.f;
	float WholeSense = 1.f;
	/** Its zone per cell (the file's "zoneGrid": the old zone ids over the map's wedge, "~" none), an index into Zones or -1. */
	FVector2D ZoneCellOrigin = FVector2D::ZeroVector;
	float ZoneCellSize = 16.f;
	int32 ZoneCellW = 0, ZoneCellH = 0;
	TArray<int8> ZoneCells;
	/** Signed distance (m) to the ground land's shore (its samples' sea level) over MapBox grown by CoastMargin, every
	 *  CoastCell m: positive on land. The Grey Strand's edge, the kit and the dens keep off the sea by it. */
	FVector2D CoastOrigin = FVector2D::ZeroVector;
	float CoastCell = 8.f;
	int32 CoastW = 0, CoastH = 0;
	TArray<float> CoastField;
	/** A content land's ground is read (its features' levels, its coast, its whole turn): after its ground land's samples. */
	void FinishContent(const FWRLandDef& GroundLand);
	/** Its features from the land file (their levels from the base ground at their own points; a content land's "hole"
	 *  carries its lip ring's level, "level"). */
	void ParseFeatures(const TSharedPtr<FJsonObject>& J);
	/** A content land's moved-whole frame for an old offset (map metres, about the old middle) and an old yaw (degrees). */
	FVector2D WholeOffset(const FVector2D& Old) const;
	float WholeYaw(float OldYaw) const { return WholeTurn + WholeSense * OldYaw; }

	// ---- A heightfield land (cooks/build-biome-forest.md 2.1-2.3: the Ancient forest). Its ground is a grid of samples
	// read from a file beside the land's json ("heightfield": file, x0, y0, step, samples, unitsPerMetre, offset,
	// surface), bilinear between them, instead of the crest-and-coast function; its colour comes from a zone-letter grid
	// ("zoneGrid") and the per-sample surface classes. The wasteland's function path is untouched.
	bool bHeightfield = false;
	FVector2D HfOrigin = FVector2D::ZeroVector;   // map metres of sample (0, 0)
	float HfStep = 4.f;
	int32 HfN = 0;
	float HfUnits = 16.f, HfOffset = 32768.f;
	TArray<uint16> HfHeights;
	TArray<uint8> HfSurface;                       // per sample: 0 the zone's ground, HfHidden no ground at all
	static constexpr uint8 HfHidden = 255;
	/** "edgeFall": the sea floor eased down over the grid's last EdgeBand m to EdgeDeep m (its chunks always built), and
	 *  a floor past the grid from there on down (AWRLand::BuildFarFloor). 0: none. */
	float EdgeBand = 0.f, EdgeDeep = 0.f;
	/** Map metres: north of this the ground is another land's (the island's landscape ends at y +2,016). */
	float OwnFromY = -1.0e9f;
	FVector2D GridOrigin = FVector2D::ZeroVector;
	float GridCell = 16.f;
	int32 GridW = 0, GridH = 0;
	TArray<FString> GridRows;
	float ZoneBlend = 45.f;
	// The zone's second colour in patches (HfGround): PatchSoft 0 = the old sharp 34 m patches; over 0, soft patches of
	// three sizes (PatchScale m and smaller) blended over +-PatchSoft (the round island: hard camouflage blotches from the air).
	float PatchScale = 34.f;
	float PatchSoft = 0.f;
	/** groundPatch.farBlend: a far chunk's vertex takes its ground averaged over the squares round it (one 4 m sample
	 *  every 16-32 m aliased the ground's specks and patches into camouflage blotches seen from the air). */
	bool bFarBlend = false;
	/** wetShore: the ground darkens within Sea m over the sea and Lake m over the lake's level (near its outline), by
	 *  Dark at the water's edge: the wet band a shore shows (11-22: grass and sand ran dry into the water). */
	float WetSea = 0.f, WetLake = 0.f, WetDark = 1.f, LakeLevel = 0.f;
	/** wetShore.shown: where the sea's edge is drawn (m: its material lifts and waves its surface over its level), the wet
	 *  band measured up from there (it was from 0, under the drawn water: no band showed). */
	float WetShown = 0.f;
	/** dampMoss [reach, most]: the moss on dry ground beside a bed, bank or marsh: within reach samples, at most this much
	 *  (2 and 0.7 unless a land says: the round island's 1 and 0.25, round 9: its moss drew a pale lime band stepped along
	 *  the 4 m samples either side of the stream). */
	int32 DampReach = 2;
	float DampMost = 0.7f;
	FBox2D LakeBox = FBox2D(ForceInit);
	TArray<FWRLandSurface> Surfaces;
	/** surfaceBlend: the soft surfaces' blend, m (0: none, every surface sharp to its sample as before). */
	float SurfaceBlend = 0.f;
	/** Each surface class's entry in Surfaces (256 of them, -1 none), filled as they're read. */
	TArray<int16> SurfaceIndex;
	const FWRLandSurface* SurfaceOf(uint8 Cls) const { return SurfaceIndex.Num() == 256 && SurfaceIndex[Cls] >= 0 ? &Surfaces[SurfaceIndex[Cls]] : nullptr; }
	bool IsSoftSurface(uint8 Cls) const { const FWRLandSurface* S = SurfaceBlend > 0.f ? SurfaceOf(Cls) : nullptr; return S && S->bSoft; }
	/** The soft blend's ragged ring round sample (I, J): nine samples' classes and weights (the sample itself 2, its ring 1
	 *  each, 0.5-1 x SurfaceBlend out as the noise turns). False when none of them is a soft surface. */
	bool HfSoftRing(int32 I, int32 J, uint8 OutCls[9], float OutW[9]) const;
	TArray<FWRLandBand> Bands;
	FLinearColor LedgeColor = FLinearColor::Transparent;
	/** Where bodies are rightly under the ground (no rescue): zone-grid letters, and ways [x1, y1, x2, y2, r] (m). */
	FString UndergroundLetters;
	TArray<FVector4f> UndergroundWays;
	TArray<float> UndergroundRadii;
	TArray<FVector2D> BuildFirst;
	/** Its underground caves (heightfield lands: the round island's). */
	TArray<FWRLandCave> Caves;
	/** Its open crevasse fields (the round island's Crevasse Maze). */
	TArray<FWRLandCrevasses> Crevasses;
	/** Where two lands both have ground at a point, the higher priority's is the ground there (the Graveyard's 1 over the
	 *  forest's west face of the Spine). */
	int32 Priority = 0;
	/** Boxes (map metres) of another land's ground this land replaces while it is live (the Graveyard cuts the forest's
	 *  Rootgrave plug): that land drops its triangles inside, and its lookups answer this land there. */
	struct FCut { FName Land; FBox2D Box = FBox2D(ForceInit); };
	TArray<FCut> Cuts;
	/** A live land cuts this land's ground here (WRLand "cuts"). */
	bool CutAt(const FVector2D& M) const;

	/** Heightfield: the sample at (I, J) clamped to the grid, metres. */
	float HfSample(int32 I, int32 J) const
	{
		I = FMath::Clamp(I, 0, HfN - 1);
		J = FMath::Clamp(J, 0, HfN - 1);
		return (float(HfHeights[J * HfN + I]) - HfOffset) / HfUnits;
	}
	uint8 HfSurfaceAt(int32 I, int32 J) const
	{
		return HfSurface.Num() == HfHeights.Num() ? HfSurface[FMath::Clamp(J, 0, HfN - 1) * HfN + FMath::Clamp(I, 0, HfN - 1)] : 0;
	}
	/** Heightfield: bilinear height (m) at a map point (clamped to the grid's edge). */
	float HfHeight(const FVector2D& M) const;
	/** Heightfield: no ground of this land here (another land's own ground covers it). */
	bool HfHiddenAt(const FVector2D& M) const;
	/** The zone-grid letter at a map point (0 outside the grid). */
	TCHAR GridLetter(const FVector2D& M) const;
	/** Heightfield: the colour (linear) and roughness of sample (I, J), its normal N. */
	FLinearColor HfGround(int32 I, int32 J, const FVector& N, float& OutRough) const;
	/** How wet the shore is at a sample (0..1, eased: wetShore), or -1 where the land has no wet band. The island's ground
	 *  takes it as its first UV's X (M_IslandGround: darker and glossier, as in rain; the vertex colour alone barely
	 *  darkened the sand there). */
	float HfWet(int32 I, int32 J) const;
	/** A layered ground (Aaron 11-16, r-forest-ground; cooks/wild-answers-1115.md 2.5): its own material ("groundMaterial",
	 *  /Game/Terrain/M_ForestGround) reads each sample's mix of six textured layers from UV1-UV3; the vertex colour stays
	 *  the sub-zone's tint. Empty: the plain vertex-colour ground. */
	FString GroundMaterial;
	bool bLayered = false;
	/** Heightfield: the layer mix (litter, moss, soil, grass, stones, sand; sums to 1) of sample (I, J): its sub-zone's,
	 *  blended across zone edges as the colour is, its surface's over it, damp moss by the water and in the hollows. */
	void HfLayers(int32 I, int32 J, float Out[6]) const;
	/** A body here is rightly under the ground (a heightfield land's underground letters and ways). */
	bool IsUnderground(const FVector2D& M) const;

	FVector ToWorld(const FVector2D& M, float Zm) const
	{
		return Origin + FVector((M.X - MapCentre.X) * 100.f, (M.Y - MapCentre.Y) * 100.f, Zm * 100.f);
	}
	FVector2D ToMap(const FVector& W) const
	{
		return FVector2D((W.X - Origin.X) / 100.f + MapCentre.X, (W.Y - Origin.Y) / 100.f + MapCentre.Y);
	}
	/** Within the land's coast box grown by MarginM. */
	bool Contains(const FVector& W, float MarginM = 300.f) const;
	/** The ground's height (m) at a map point, holes ignored. (A content land: its ground land's, its features already cut
	 *  into those samples.) */
	float Height(const FVector2D& M) const;
	/** Before the features: crest base + noise + coast (the features read their levels from it). */
	float BaseHeight(const FVector2D& M) const;
	/** Signed distance (m) to the coast: positive inside the land. (A content land: to its ground land's shore, a big
	 *  number well inland.) */
	float CoastDistance(const FVector2D& M) const;
	/** Inside a hole feature (grown by Grow m). */
	const FWRLandFeature* HoleAt(const FVector2D& M, float Grow = 0.f) const;
	const FWRLandFeature* Feature(FName Id) const;
	/** The zone at a map point (a content land: its road's corridor, else its zone cells, else its polygons; null outside
	 *  them all, where the Old Island's land answers its last zone). */
	const FWRLandZone* ZoneAt(const FVector2D& M) const;
	/** The ground's colour (linear) and roughness at a point whose surface normal is N. */
	FLinearColor Ground(const FVector2D& M, const FVector& N, float& OutRough) const;
	/** The ground point in game cm. */
	FVector GroundPoint(const FVector2D& M) const { return ToWorld(M, Height(M)); }
	/** A child object of the land file ("rifts", "crossing"...). */
	TSharedPtr<FJsonObject> Section(const TCHAR* Key) const;
	/** Value noise in [-1, 1] (seeded by the land). */
	float Noise(const FVector2D& P) const;
	bool Parse(const TSharedPtr<FJsonObject>& J);
};

/** How far (m) inside a content land's hole its ground land's cut starts (round_ground.mjs hides the round island's
 *  samples within the Great Rift's radius less 2 m; the walls stand on that circle: AWRLand::BuildHoles, and the
 *  Unmade Place's walls round them: WRVoidUnmade). */
inline constexpr float WRLandContentCutIn = 2.f;

namespace WRLand
{
	/** Every land file in Data/lands. */
	WILDREACH_API const TArray<FWRLandDef>& All();
	/** The map the lands are being built for (set as a game world begins): a land with a "map" is live only there, the
	 *  Old Island's lands (no "map") only on a map named like the island. */
	WILDREACH_API void SetCurrentMap(const FString& Map);
	WILDREACH_API const FString& CurrentMap();
	/** A land whose biome is live (tuning world.liveBiomes). */
	WILDREACH_API bool IsLive(const FWRLandDef& Def);
	/** The map being played has a land of its own (the round island, L_Wildreach): the Old Island's lands and everything
	 *  placed on them (their tides, hazards, bosses, shrines, scenery, creatures) stay off it. */
	WILDREACH_API bool OwnLandMap();
	/** That map's own heightfield land (the round island's "island"), or null on every other map. The lands it brings from
	 *  their map files (WRBiome::FromMapFile: the forest, the Swamp) stand on its ground and are its zones' biomes. */
	WILDREACH_API const FWRLandDef* MapLand();
	WILDREACH_API const FWRLandDef* Find(FName Id);
	/** The live content land of a biome (FWRLandDef::IsContentOnly: the round island's Wasteland), or null. */
	WILDREACH_API const FWRLandDef* ContentLand(FName Biome);
	/** The live land of a biome that holds its content: the content land where a map brings one, else the Old Island's
	 *  land of that biome while it is live (its places, rifts, bosses and hazards read it), or null. */
	WILDREACH_API const FWRLandDef* LiveOf(FName Biome);
	/** The live land containing a game point (its coast box + 300 m), or null. Content lands are never the answer (their
	 *  ground is their ground land's: that land is). */
	WILDREACH_API const FWRLandDef* At(const FVector& World);
	/** That land's biome, or None. */
	WILDREACH_API FName BiomeAt(const FVector& World);
	/** Inside one of a live land's holes (the Great Rift) and below its lip: no ground-rescue there, the black is the floor.
	 *  Also true where a heightfield land says a body is rightly under its ground (the forest's Hollow Root, its squeezes). */
	WILDREACH_API bool InHole(const FVector& World);
	/** A live land's ground under one of its map points (metres), in game cm: rows placed on a land ("land" + "at" in
	 *  its map metres: shrines, masters, dens) stand on the height function, never a trace (chunks may still be building). */
	WILDREACH_API bool PlaceOn(FName LandId, const FVector2D& MapM, FVector& OutWorld);
	/** A ray (game cm) against the live lands' ground heights instead of their collision (built only near players on the
	 *  round island): where it first passes from the air into the ground, sampled every StepCm and refined. A ray that
	 *  starts under the ground counts from where it first comes out. False: it never enters the ground. */
	WILDREACH_API bool RayToGround(const FVector& From, const FVector& To, FVector& OutHit, float StepCm = 100.f);
	/** The ground height (game cm) under a game point inside a live land (outside every land, or over a hole: Fallback). */
	WILDREACH_API float GroundZAt(const FVector& World, float Fallback);
	/** A live heightfield land's own ground height (game cm) under a point (built or not: the samples); false outside
	 *  every such land or where it builds none (the island's strip). */
	WILDREACH_API bool GroundUnder(const FVector& World, float& OutZ);
	/** Server: the ground under a game point solid now (a far-detail land builds collision only under bodies, a few times
	 *  a second): a creature put out where nobody stands (a boss at its arena at world start) fell through before. */
	WILDREACH_API void SolidAt(UWorld* World, const FVector& At);
	/** A live land's underground cave by id (a hidden tube's room: <tube>_r<room>), or null. */
	WILDREACH_API const FWRLandCave* FindCave(FName Id, const FWRLandDef** OutLand = nullptr);
	/** The live land cave made for a land's own cave site (FWRLandCave::Site), or null. */
	WILDREACH_API const FWRLandCave* FindCaveBySite(FName Site, const FWRLandDef** OutLand = nullptr);
	/** In one of a live land's underground caves, more than Depth cm under its ground (the sky's light fades there). */
	WILDREACH_API bool InLandCave(const FVector& World, float Depth = 150.f, const FWRLandCave** Which = nullptr);
	/** How far (m) a game point stands from the air of a live land's underground caves: negative inside one, a big number
	 *  away from them all (scenery keeps out of a cave's way with it). */
	WILDREACH_API float CaveAir(const FVector& World);
	/** In a land cave near one of its skylights: 1 within 6 m of the hole's edge, easing to 0 by 20 m (0 outside caves). */
	WILDREACH_API float SkylightNear(const FVector& World);
	/** How far (m) under the land's ground a point stands inside a big open hole (a shaft open to the sky at least 6 m
	 *  across its radius, the Sinkroot's); 0 anywhere else. The sky's exposure opens up down it as under a roof. */
	WILDREACH_API float OpenHoleDepth(const FVector& World);
	/** The sub-zone at a game point (None outside every land). */
	WILDREACH_API FName ZoneAt(const FVector& World);
	/** sRGB array [r,g,b] -> linear. */
	WILDREACH_API FLinearColor Colour(const TSharedPtr<FJsonObject>& O, const TCHAR* Key, const FColor& Fallback);
	WILDREACH_API FVector2D Vec2(const TSharedPtr<class FJsonValue>& V);
	WILDREACH_API float DistToSegment(const FVector2D& P, const FVector2D& A, const FVector2D& B, float* OutT = nullptr);
	/** Distance to a polyline and the point's place along it (segment index + t). */
	WILDREACH_API float DistToPolyline(const FVector2D& P, const TArray<FVector2D>& Line, int32* OutSeg = nullptr, float* OutT = nullptr);
}

/** Builds and keeps the live lands of this world (every machine builds its own copy, like the island's dressing). */
UCLASS()
class WILDREACH_API UWRLandSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	static class AWRLand* FindLand(const UWorld* World, FName Id);
	/** The map name without its PIE or streaming prefix. */
	static FString MapOf(const UWorld& World);

private:
	TArray<TWeakObjectPtr<class AWRLand>> Lands;
};

/** Something of the land that floats or drifts (the floating rule): its place is a pure function of the server's clock,
 *  so every machine shows it in the same place and it never snaps. Base is relative to its parent. */
struct FWRLandMover
{
	TWeakObjectPtr<USceneComponent> Comp;
	FVector Base = FVector::ZeroVector;
	FRotator Rot = FRotator::ZeroRotator;
	float Bob = 0.f;            // cm up and down
	float BobPeriod = 10.f;     // s
	float Phase = 0.f;          // 0..1 of a period
	float Spin = 0.f;           // degrees a second about its own Z
	FVector Sway = FVector::ZeroVector;  // cm, drifting out and back
	float SwayPeriod = 120.f;
};

/** One land: its ground chunks (procedural mesh with collision), the hole walls and the black under them, then its sites. */
UCLASS(NotPlaceable)
class WILDREACH_API AWRLand : public AActor
{
	GENERATED_BODY()

public:
	AWRLand();
	virtual void Tick(float DeltaSeconds) override;

	FName LandId;
	const FWRLandDef* Def() const { return WRLand::Find(LandId); }
	/** True once every ground chunk exists (sites, rifts and spawns wait for it). */
	bool IsGroundReady() const { return bGroundDone; }
	/** A far-detail land (bLod): the chunk under a game point with collision now (WRLand::SolidAt). */
	void SolidAt(const FVector& At);
	/** Height of the ground (game cm) under a game point: the function, never a trace. */
	float GroundZ(const FVector& World) const;
	UMaterialInterface* GroundMaterial() const;
	/** What its ground chunks draw with (the land's instance, so rain wets anything else drawn with it too). */
	UMaterialInterface* GroundLook() const;
	UMaterialInterface* LightMaterial() const;
	void AddMover(const FWRLandMover& M) { Movers.Add(M); }
	/** The server's clock as every machine reads it (movers and pulses are on it). */
	double ServerTime() const;
	/** Server, at load: a land's "camps" (PlayerStarts tagged for its path's biome, a safe zone each, the starter
	 *  stations at one of them), only what the map doesn't already have. The ground is a function, so no wait. */
	static void SpawnCamps(UWorld* World, const FWRLandDef& Def);

protected:
	virtual void BeginPlay() override;

private:
	void QueueChunks();
	bool BuildChunk(const FIntPoint& Cell);
	bool BuildHeightfieldChunk(const FIntPoint& Cell, bool bAsync = true);
	/** Far detail levels (FWRLandDef::bLod): which chunks exist, at what level, with collision or not. */
	struct FLodChunk
	{
		TObjectPtr<UProceduralMeshComponent> Mesh = nullptr;
		int8 Level = -1;
		bool bCollision = false;
	};
	TMap<FIntPoint, FLodChunk> LodChunks;
	TSet<FIntPoint> LodCells;            // every chunk with ground above the sea floor
	struct FLodJob { FIntPoint Cell; int8 Level = -1; bool bCollision = false; float Priority = 0.f; };
	TArray<FLodJob> LodJobs;             // nearest last (popped first)
	float LodCheck = 0.f;
	int32 LodPasses = 0;
	bool bLodFirstPass = true;
	void LodStart();
	void LodTick(float DeltaSeconds);
	/** The sea floor past a heightfield's edge (edgeFall): a ring from the grid's edge out under the whole sea, falling
	 *  further, in the edge's own colours. Looks only (no collision, no shadow), on machines that draw. */
	void BuildFarFloor();
	/** One chunk of a far-detail land at Level (stride 2^Level samples), with or without collision. */
	bool BuildLodChunk(const FIntPoint& Cell, int32 Level, bool bCollision, bool bAsync);
	void BuildHoles();
	/** A content land's hole (slice 9, the round island): the ring of ground the hole walls hand over to its ground land's
	 *  cut (that land drops its squares round the hole whole, so its edge steps): a skirt just under that ground from the
	 *  walls' top ring (FromR, m) outward, sinking further out where the ground's far detail drops bigger squares. */
	void BuildHoleRim(const FWRLandFeature& F, float FromR);
	/** How long a content land has waited for its ground land (s), for the log. */
	float ContentWait = 0.f;
	/** Rain on a heightfield land: its ground's Wet look (M_LandGround's Wet scalar) eased in and out. */
	void StepWet(float DeltaSeconds);
	TArray<FIntPoint> Queue;
	TSet<FIntPoint> BuiltCells;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> GroundMID;
	float Wet = 0.f;
	float WetCheck = 0.f;
	int32 Built = 0;
	bool bGroundDone = false;
	bool bSitesDone = false;
	UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Chunks;
	UPROPERTY() TObjectPtr<UMaterialInterface> GroundMat;
	UPROPERTY() TObjectPtr<UMaterialInterface> TearMat;
	UPROPERTY() TObjectPtr<UMaterialInterface> LightMat;
	TArray<FWRLandMover> Movers;
};
