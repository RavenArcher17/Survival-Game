#pragma once

#include "CoreMinimal.h"

struct FWRPieceDef;
class AActor;
class USceneComponent;
class UStaticMeshComponent;

/** What a detail block is made of: the building materials' planks or stone, or a flat cloth / soil colour. */
enum class EWRLookMat : uint8 { Wood, Stone, Cloth, Trim, Tinted };
/** A tinted block's surface (M_BuildTinted custom data 9): mottled stone, wood grain, brushed metal, smooth (glass, glaze). */
namespace WRLookPattern { constexpr float Mottle = 0.f, Grain = 1.f, Brushed = 2.f, Smooth = 3.f, Plaster = 4.f, Tile = 5.f, Thatch = 6.f, Shingle = 7.f, Slate = 8.f, Cloth = 9.f, Ice = 10.f, Rock = 11.f, Moss = 12.f, Bark = 13.f; }
/** Shapes the blocks use (one instanced component per shape and material): engine shapes, and a ridge tent's canvas
 *  (/Game/Art/Gen/SM_TentRidge_A, Tools/art/make_meshes.py: 280 x 290 x 150 cm at size 100, X along the ridge, the door
 *  at -X; a cube where the mesh is missing), the engine sphere (loaves, fruit). */
enum class EWRLookMesh : uint8 { Cube, Cylinder, Cone, Tent, Sphere, Awning, Haystack, Rowboat,
	Barrel, Hoops, Crate, Wheel, Sack, Basket, Jar, MossPad,
	ShrineDais, ShrinePillar, ShrineBowl, ShrineStep, ShrineStoneA, ShrineRunesA, ShrineStoneB, ShrineRunesB, Stump, StumpIn, LogEnd, LogHeart,
	OreRockA, OreVeinA, OreRockB, OreVeinB, Leaf, WallStoneA, WallStoneB };   // (from Awning on: Tools/art/make_meshes.py, each fitting a 100 cm box centred like the engine cube; round 8)

/** One visible block of a built piece: an engine shape, scaled, placed in the piece's (or the door leaf's) space. */
struct FWRLookBlock
{
	FVector Size = FVector(100.f);  // cm
	FVector Centre = FVector::ZeroVector;  // cm
	FRotator Rot = FRotator::ZeroRotator;
	EWRLookMat Mat = EWRLookMat::Wood;
	EWRLookMesh Mesh = EWRLookMesh::Cube;
	/** Which shade of its material (0..1), the world axis its grain runs along (0 X, 1 Y, 2 Z), a brightness factor. */
	float Tone = 0.5f;
	float Axis = 0.f;
	float Dim = 1.f;
	/** Tinted blocks (metal, the biome sets, their furniture): colour (linear), metalness, roughness, glow and pattern. */
	FLinearColor Color = FLinearColor::White;
	float Metal = 0.f;
	float Rough = 0.85f;
	float Glow = 0.f;
	float Pattern = 0.f;
	/** A stone block tinted by Color (M_BuildStone custom data 3-5: the round island's forts in their own stone, round 9);
	 *  every other stone block keeps the stone's own colour. */
	bool bStoneTint = false;
};

/**
 * The shapes a built piece shows, made from instanced engine shapes: plank walls with gaps and corner posts, coursed
 * stone, floorboards, flagstones, lapped shingles and slates, door and window frames, braced door leaves, palisade
 * logs, furniture. Pure (the blocks only), so tests can check them and the piece's own (unchanged) collision boxes
 * stay what the game plays with. Each block's shade comes from where it stands in the world, so the corner post two
 * walls share is the same post on both.
 */
struct WILDREACH_API FWRBuildLook
{
	/** The detail blocks of a built piece (empty: the piece keeps its plain blocks). */
	static TArray<FWRLookBlock> Blocks(const FWRPieceDef& Def, const FTransform& PieceToWorld);
	/** A door or gate leaf, in the leaf's own space (centred on it), LeafSize as AWRBuildPiece::ApplyLook makes it. */
	static TArray<FWRLookBlock> LeafBlocks(const FWRPieceDef& Def, const FVector& LeafSize, const FTransform& PieceToWorld);
	/** The flat colour of a piece's cloth / soil blocks (bed covers, the torch's wrapping, crop rows). */
	static FLinearColor ClothColor(const FWRPieceDef& Def);
	/** Woven trim on cloth (a rug's border and fringe, a banner's emblem and tassels): undyed wool. */
	static FLinearColor TrimColor() { return FLinearColor(0.56f, 0.45f, 0.27f); }
	/** 0..1, the same for the same world point (to 5 cm) on every machine. */
	static float Hash01(const FVector& WorldPoint, int32 Salt);
	/** The building materials as every piece and place should wear them: M_BuildWood / M_BuildTinted with our
	 *  own painted oak boards (Tools/art/paint_boards.py), M_BuildStone, the flat shape material. */
	static class UMaterialInterface* Material(EWRLookMat Mat);
	/** The same by the asset's path (/Game/Building/M_BuildWood...); any other path loads as it is. */
	static class UMaterialInterface* MaterialAt(const TCHAR* Path);

	/**
	 * Builds the blocks as instanced static meshes under Parent (one per material and shape, no collision): planks
	 * and stone wear M_BuildWood / M_BuildStone in their per-block mode (shade, grain axis, brightness from custom
	 * data). bAbsoluteScale for a scaled parent (the door leaf). Returns how many components it made.
	 */
	static int32 Spawn(AActor* Owner, USceneComponent* Parent, const TArray<FWRLookBlock>& Blocks, const FLinearColor& Cloth, bool bAbsoluteScale);

	/**
	 * A prop mesh for a station / the Hearth / the totem / the chest (pieces.json "mesh"), fitted inside the piece's
	 * "meshFit" box (cm) with its bottom at BottomZ (in Parent's unscaled space, Parent centred), turned "meshYaw".
	 * No collision: the gameplay box stays. Null (keep the plain shape) if the def has none or the mesh is missing.
	 */
	static UStaticMeshComponent* AttachProp(AActor* Owner, USceneComponent* Parent, const FWRPieceDef& Def, float BottomZ);
	/**
	 * Every machine (the server too, so movement agrees): the piece's collision becomes a box the size and place of the
	 * prop AttachProp draws (its fitted bounds), and Plain (the engine shape it stood in for) stops colliding. Null if
	 * the def has no prop or its mesh is missing (the plain shape keeps colliding).
	 */
	static class UBoxComponent* FitCollision(AActor* Owner, UPrimitiveComponent* Plain, const FWRPieceDef& Def, float BottomZ);
	/** How far above its piece (the ground) a station, Hearth or totem actor stands (AWRBuildPiece::SpawnChild). */
	static constexpr float ChildLift = 50.f;
	/** The Sun mirror piece's stone drum: its AWRSunMirror (the dish on its yoke) stands on top, as the Pound's do on theirs. */
	static constexpr float MirrorDrum = 90.f;
	/** Metal and the 12 biome sets' structure shapes, every tier's beams and posts (WRBuildLookSets.cpp); empty: not one. */
	static TArray<FWRLookBlock> TierBlocks(const FWRPieceDef& Def, const FTransform& PieceToWorld);
	/** A tier's door leaf (WRBuildLookSets.cpp), in the leaf's space as LeafBlocks. */
	static TArray<FWRLookBlock> TierLeafBlocks(const FWRPieceDef& Def, const FVector& LeafSize, const FTransform& PieceToWorld);
	/** Furniture with a model (pieces with "arch": the comfort decor and the 12 sets', WRBuildLookDecor.cpp). */
	static TArray<FWRLookBlock> DecorBlocks(const FWRPieceDef& Def, const FTransform& PieceToWorld);
	/** What a modelled piece of furniture collides as: boxes (size, centre) in its own space. */
	static TArray<TPair<FVector, FVector>> DecorCollision(const FWRPieceDef& Def);
	/** Where a modelled lamp's light sits (its flame, crystal or glow), in its own space. */
	static FVector DecorLightAt(const FWRPieceDef& Def);
	/** A freeform beam / post / brace's solid box in its own space (it runs along +X from its start). */
	static FBox BeamBox(const FWRPieceDef& Def);
	/** The card picture's colour of a tier (its main surface, sRGB-ish for Slate). */
	static FLinearColor TierCardColor(FName Tier);
	/** The def that carries a station type's look (pieces.json entries with "station"). */
	static const FWRPieceDef* StationDef(FName StationType);
	/** The first def of a kind ("hearth", "totem"). */
	static const FWRPieceDef* KindDef(FName Kind);
};
