// The Ocean & reefs' places contract (Data/ocean.json, written by Tools/terrain/ocean.mjs; cooks/build-biome-ocean.md
// 2.1-2.20): every landmark, site, kit POI, decoration instance, cave, the Drowned Hall, resource node, hazard, arena,
// route, secret and portal slot over the coast's ground (Data/lands/ocean.json). Parsed once per file; positions in game
// cm. A map that brings the Ocean by its own file (slice 10, the round island: Data/wildreach_ocean.json, written by
// Tools/terrain/ocean_content.mjs) has the same schema on its own ground, plus its zone grid, the map's turns where
// things are laid out in world axes (the caves, the Hall, the Pound), the rips' seaward ways and the King Tide's bore.
#pragma once

#include "CoreMinimal.h"

class FJsonObject;
class AActor;
class UProceduralMeshComponent;

struct WILDREACH_API FWROceanData
{
	struct FPlace
	{
		FName Id;
		FName Kind;
		FString Name;
		FName Zone;
		FVector At = FVector::ZeroVector;
		float Yaw = 0.f;
		int32 Variant = 0;
		float Size = 0.f;
		float Lean = 0.f;
		bool bSea = false;
		bool bCamp = false;
		float Stack = 0.f;          // the Kelp Stack shrine: the sea stack's height (m)
	};
	/** A decoration instance: where, yaw, scale and (coral) its variant. */
	struct FDecor { FVector At = FVector::ZeroVector; float Yaw = 0.f; float Scale = 1.f; int32 Variant = 0; };
	struct FWall { FVector A = FVector::ZeroVector, B = FVector::ZeroVector; };
	struct FCave
	{
		FName Id;
		FString Name;
		FName Zone;
		FVector At = FVector::ZeroVector;   // the first room's floor centre
		float Roof = 6.f;                   // m from floor to ceiling
		bool bDry = false;
		TArray<FVector> Rooms;              // (dx, dy, radius) m from At
		FVector MouthOffset = FVector::ZeroVector;
		float MouthYaw = 0.f, MouthW = 6.f, MouthH = 5.f;
		FName Arena;
		FName Legendary;
		FVector Side = FVector::ZeroVector;
		TArray<FVector> Islands;            // Siren's Hollow: (dx, dy, radius) cm
		TMap<FName, int32> Creatures;
		/** The map's turn here (degrees; a map file's "turn", 0 on the Old Island): the rooms', mouth's and islands'
		 *  offsets are already in world axes, the builder's own straight lines (the mine's adit) turn by it. */
		float Turn = 0.f;
		/** The land's underground cave this one is (a map file's "landCave": WRLandCaves builds its rock, halls and tubes;
		 *  the scenery only dresses it), and its mouth's floor height (cm, "mouth.z"; bMouthZ if given). */
		FName LandCave;
		float MouthZ = 0.f;
		bool bMouthZ = false;
	};
	struct FHallRoom { FName Id; FString Name; FVector At = FVector::ZeroVector; float R = 8.f; bool bAir = false; bool bDome = false; float AirTop = 0.f, WaterTop = 0.f; };
	struct FNode { FName Item; FVector At = FVector::ZeroVector; bool bUnder = false; bool bWild = false; FName Cave; float Size = 1.f; };
	/** A rip: its lane runs Length out to sea along Dir (unit, z 0; +X on the Old Island) from its bar gap At. */
	struct FRip { FVector At = FVector::ZeroVector; float Length = 120.f, Width = 8.f; FVector Dir = FVector(1.f, 0.f, 0.f); float DirYaw = 0.f; };
	struct FBlowhole { FVector At = FVector::ZeroVector; bool bHorn = false; FVector Ledge = FVector::ZeroVector; };
	struct FSurge { FVector At = FVector::ZeroVector; float Length = 60.f, Yaw = 180.f; };
	struct FFleet { FVector At = FVector::ZeroVector; int32 Count = 10; };
	struct FPocket { FName Cave, Hall; FVector At = FVector::ZeroVector; float R = 10.f; float Top = 0.f; };
	struct FSecret { FName Id; FName Kind; FVector At = FVector::ZeroVector; FName When; FName Needs; TMap<FName, int32> Pays; };
	struct FSlot { FName Rank; FVector At = FVector::ZeroVector; };
	/** A hand spot (a take, a tsunami stone, a mirror, the bell, the key, the beacon ...) and a cache, as the file has them. */
	struct FSpot { FName Kind, Id; FVector At = FVector::ZeroVector; FString Title, Verb, Lore; float Seconds = 0.f, RespawnHours = 0.f; TMap<FName, int32> Gives; };
	struct FCache { FVector At = FVector::ZeroVector; float Yaw = 0.f; FString Title, Lore; TMap<FName, int32> Items; float RefillHours = 0.f; };

	bool bLoaded = false;
	/** The file read (Data/<File>): ocean.json, or a map's own (WRBiome::DataFile: the round island's wildreach_ocean.json). */
	FString File;
	/** A map's own file: its zone grid says where the Ocean is, its frame is the grid's box, no Old Island x numbers. */
	bool bMapFile = false;
	/** The map mirrored the old land (the round island's does: ocean_map.mjs MIRROR; a map file's "mirrored", true when
	 *  it doesn't say): an old world-axis offset the file didn't turn itself (Lazarus Deep's side pocket) mirrors, then turns. */
	bool bMirrored = false;
	float SeaM = 0.6f;
	FBox2D Frame = FBox2D(ForceInit);   // cm
	TMap<FName, FString> ZoneNames;
	/** A map file's zone grid: the old land's letters over the wedge and its sea (s the White Strand, h the Blowhole Shelf,
	 *  t the Salt Terraces, k the Kelp Forest, r the Reef and the Drop, p the Spine, v the Saltgate Vale; '~' not the Ocean). */
	float ZoneCell = 2000.f;
	FVector2D ZoneOrigin = FVector2D::ZeroVector;
	int32 ZoneW = 0, ZoneH = 0;
	TArray<FString> ZoneRows;
	/** The King Tide's bore on a map file ("bore"): its white line (cm, z 0) and the way it runs in to the shore (unit,
	 *  z 0, and its yaw). Empty on the Old Island (its line is tuning's oceanHazards.kingTide.lineX, running -X). */
	TArray<FVector> BoreLine;
	TArray<float> BoreLength;           // cumulative along BoreLine (cm)
	FVector BoreInland = FVector(-1.f, 0.f, 0.f);
	float BoreInlandYaw = 180.f;
	/** The Drowned Hall's turn (degrees; a map file's hall.turn, 0 on the Old Island): its rooms are already in world axes,
	 *  the furniture in them turns with it. */
	float HallTurn = 0.f;
	/** The Pound's yaw (degrees; a map file's arenas.thalassor.yaw, 0 on the Old Island). */
	float PoundYaw = 0.f;
	TArray<FVector> Coast;              // cm, z 0
	/** A map file's tide region (slice 10, the round island): its outline (cm, z 0), the old tide box as the map moved it
	 *  round the land and out over its sea; empty on the Old Island (its region is tuning's tide.box). */
	TArray<FVector> TideOutline;
	TArray<FPlace> Landmarks, Sites, Kit;
	TArray<FDecor> Grass, Driftwood, Tamarisk, Kelp, Coral, Clams, Rocks, Barnacles, Urchins, Mangroves;
	TArray<FWall> Walls;
	TArray<FCave> Caves;
	FVector HallAt = FVector::ZeroVector;
	TArray<FHallRoom> HallRooms;
	FVector LowGateAt = FVector::ZeroVector, SluiceDoorTo = FVector::ZeroVector, BellDiveFrom = FVector::ZeroVector;
	TArray<FNode> Nodes;
	float TsunamiContour = 600.f;       // cm
	TArray<FVector> TsunamiStones;      // cm; W = yaw (in a parallel array)
	TArray<float> TsunamiYaw;
	TArray<FVector> DykeTowers;
	float DykeWallTop = -100.f;         // cm
	TArray<FVector> Sluiceway, Inlet, Road, Saltgate;
	TArray<FRip> Rips;
	TArray<FBlowhole> Blowholes;
	TArray<FSurge> Surges;
	TArray<FFleet> Fleets;
	TArray<FPocket> Pockets;
	TArray<FVector> MooringStones;
	TMap<FName, TArray<FVector>> Routes;
	TArray<FSecret> Secrets;
	TArray<FSlot> PortalSlots;
	TArray<FSpot> Spots;
	TArray<FCache> Caches;
	TSharedPtr<FJsonObject> Arenas;

	/** The data of the map being played: the Old Island's Data/ocean.json, or a map's own (WRBiome::DataFile), one parse
	 *  per file, kept for the process (callers keep pointers into it). */
	static const FWROceanData& Get();
	const FPlace* FindSite(FName Id) const;
	const FPlace* FindLandmark(FName Id) const;
	const FCave* FindCave(FName Id) const;
	const FHallRoom* FindHallRoom(FName Id) const;
	/** The Pound's centre (cm, the flat's level) and its wall radius (cm). */
	FVector PoundAt() const;
	float PoundRadius() const;
	/** A number from the arenas block: arenas.<Arena>.<Key>. */
	float ArenaNum(const TCHAR* Arena, const TCHAR* Key, float Fallback) const;
	/** A point from the arenas block (metres -> cm). */
	bool ArenaPoint(const TCHAR* Arena, const TCHAR* Key, FVector& Out) const;
	/** Points (metres -> cm) from the arenas block. */
	TArray<FVector> ArenaPoints(const TCHAR* Arena, const TCHAR* Key) const;
	/** The Pound's bearings (world yaws, degrees) of its "stairs", "mirrors" (they stand by the stairs) or "sluices": the
	 *  wall's builder and the boss's mirrors both ask here, so they stand together however the map turned the Pound. */
	TArray<float> PoundBearings(const TCHAR* Key) const;
	/** The way the Pound's sluices face (unit, z 0: +X on the Old Island), where Thalassor's ram bursts them. */
	FVector PoundSluiceDir() const;
	/** The coast's x (cm) at a y (cm): the east shore (the Old Island's: a map file's coast isn't a function of y). */
	float CoastX(float Y) const;
	/** A map file's zone letter at a point ('~' outside its grid or off the Ocean). */
	TCHAR GridLetter(const FVector& World) const;
	/** A map file's King Tide: how far inland of the bore's white line P is (cm, along BoreInland; negative seaward), or
	 *  false (no bore line here, or P isn't across from it). */
	bool BoreInlandOf(const FVector& P, float& OutInland) const;
	/** A point on the bore's white line, T 0..1 along it (cm, z 0). */
	FVector BorePoint(float T) const;
	bool Parse(const TSharedPtr<FJsonObject>& J);
};

namespace WROcean
{
	/** The Ocean is in the game (tuning world.liveBiomes has "ocean") and its data loaded. */
	WILDREACH_API bool Live();
	WILDREACH_API FName Biome();
	/** Inside the Ocean's frame (its ground box, the sea out to the reef's drop and beyond; on a map file its zone grid). */
	WILDREACH_API bool Contains(const FVector& World);
	/** The sub-zone (O1..O5; O6 the Saltgate Vale on a map file) at a point, or None outside. */
	WILDREACH_API FName ZoneAt(const FVector& World);
	/** In the sea (east of the coast, or under the sea's surface anywhere in the frame; on a map file the Kelp Forest and
	 *  the Reef, or under the surface). */
	WILDREACH_API bool InSea(const FVector& World);
	/** In one of the sea caves or the Drowned Hall (underground: the rescue leaves you alone, the sky light fades). */
	WILDREACH_API bool InCave(const FVector& World);
	/** In the Drowned Hall (its music, its rules: no claims). */
	WILDREACH_API bool InHall(const FVector& World);
	/** Below the Tsunami Line (the King Tide's bore reaches here). */
	WILDREACH_API bool BelowTsunamiLine(const UObject* WorldContext, const FVector& World);
	/** The Ocean's gathering nodes' looks (WROceanNodes.cpp; WRResourceLook asks): is it one, its collider (width,
	 *  height cm), and the look modelled on the node (every drawing machine). */
	WILDREACH_API bool IsNodeItem(FName Item);
	WILDREACH_API FVector2D NodeBody(FName Item);
	WILDREACH_API void NodeLook(AActor* Node, FName Item, uint32 Seed);
	/** A thrown thing of the coast modelled in code (WRProjectile's "code:" models): the harpoon (ash shaft, bronze toggle
	 *  head, a coil of line at the butt), the chain-hook harpoon (Leviathan's hook), Thalassor's spout bomb, Old Barnacle's
	 *  barrel and anchor, the Sunstone flare. Along +X. */
	WILDREACH_API bool BuildThrownModel(const FString& ModelPath, UProceduralMeshComponent* Comp);
}
