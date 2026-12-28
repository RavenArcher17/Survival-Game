#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WRGroundCover.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMesh;

/**
 * The ground cover of the round island (12-27, Raven: "the grass detail looks better when you're further away from it"; most
 * lands' starts stood on a bare texture): grass blade by blade, tussocks, leaf mats, flowers, pebbles and fallen leaves, grown
 * in cells round the view on every land, made as you come and dropped as you go. What grows is what the ground is made of
 * there (FWRLandDef::HfLayers: its grass, moss, litter, soil, stones, sand) and each patch takes the ground's own colour
 * (HfGround), so a lawn reads the same near and far; a land's row in Data/ground_cover.json says how thick, how tall and
 * which flowers. Machines that draw only; nothing here is solid. Console: WR.CoverReload.
 */
UCLASS(NotBlueprintable)
class WILDREACH_API AWRGroundCover : public AActor
{
	GENERATED_BODY()

public:
	AWRGroundCover();
	virtual void Tick(float DeltaSeconds) override;
	/** Where nothing grows whatever the ground says: rooms' floors, a camp's fire (map metres, half sizes, yaw); within Soft
	 *  metres of its edge less than usual does (trodden). */
	void AddClear(const FVector2D& Centre, const FVector2D& Half, float Yaw, float Soft = 0.f);
	/** Every cell is grown again (the table reloaded, a base built or pulled down in it). */
	void Regrow() { bAgain = true; }
	bool IsReady() const { return bReady; }
	/** This world's cover, ready to grow; null where there is none (the old map, a machine that doesn't draw). */
	static AWRGroundCover* Find(const UWorld* World);

	/** What a patch is. */
	enum EKind : uint8 { Lawn, Tussock, Mat, Flower, Pebbles, Leaves, Kinds };

	// ---- the same patches on ground that isn't the island's own (the sky islands' tops, WRSkyCover) ----

	/** Patches put together before they're drawn: each one's place and its seven numbers (M_GroundGrass). */
	struct FPatchSet
	{
		TArray<FTransform> Xf[Kinds * 3];
		TArray<float> Data[Kinds * 3];
		void Add(EKind Kind, int32 Variant, const FTransform& At, const FLinearColor& Col, const FLinearColor& Second, float Amount);
	};
	/** The ground at a spot (cm in its actor's frame): its colour, its layers (HfLayers' six), how thick grass grows (0..1),
	 *  its wildflowers (0..1) and their colour. */
	struct FSpot
	{
		FLinearColor Col = FLinearColor::White;
		float Layers[6] = { 0.f, 0.f, 0.f, 1.f, 0.f, 0.f };
		float Grass = 1.f, Flowers = 0.f;
		FLinearColor Petal = FLinearColor::White;
		bool bNo = false;
	};
	/** Grow a square of it by a row of Data/ground_cover.json. */
	void GrowOn(FPatchSet& Set, FName Row, const FVector2D& Origin, float Size, int32 Seed, TFunctionRef<FSpot(const FVector2D&)> At, TFunctionRef<float(const FVector2D&)> ZAt) const;
	/** Draw them on an actor (in its frame). Lod -1: each by its size on screen, seen as far as Cull (a lip's fringe). */
	void Put(const FPatchSet& Set, AActor* On, int32 Lod, float Cull, TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>>& Out);
	/** Which detail a patch this far off (m) is drawn in, given what it has now. */
	static int32 LodFor(float Away, int32 Have);

protected:
	virtual void BeginPlay() override;

private:
	struct FCell
	{
		TArray<TObjectPtr<UInstancedStaticMeshComponent>> Parts;
		int32 Lod = -1;
		int32 Pieces = 0;     // building pieces standing in it when it was grown
	};
	struct FClear { FVector2D C, Half; float Yaw, Soft; };
	/** A land's row (Data/ground_cover.json). */
	struct FRow
	{
		float Lawn = 1.5f, Tussock = 0.15f, Mat = 0.6f, Flower = 0.05f, Pebbles = 0.3f, Leaves = 0.6f;   // patches a square metre where the ground is all that
		float LawnOn[6] = { 0.f, 0.25f, 0.f, 1.f, 0.f, 0.f }, MatOn[6] = { 0.f, 1.f, 0.f, 0.2f, 0.f, 0.f };   // how much each ground layer (litter, moss, soil, grass, stones, sand) counts for a lawn / a mat
		float Shade = 1.f;            // the whole land's cover, darker (< 1) or lighter
		float Bare = 0.f;             // tussocks a square metre wherever it isn't rock, snow or road
		FVector2D Height = FVector2D(0.7, 1.15);
		FLinearColor Tip = FLinearColor(0.30f, 0.26f, 0.10f);
		float TipAmount = 0.3f;
		TArray<FLinearColor> Petals;
	};
	void LoadTable();
	const FRow& RowFor(FName Biome) const;
	void BuildMeshes();
	void Grow(const FIntPoint& C, FCell& Cell, int32 Lod);
	void Drop(FCell& Cell);

	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Meshes;                 // Kinds x Variants
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SoftMat;              // grass, leaves, flowers: swayed
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> HardMat;              // pebbles: still, no light through
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> FarMat;               // the soft one, not faded with distance (a lip's fringe)
	TMap<FIntPoint, FCell> Cells;
	TMap<FIntPoint, TArray<FClear>> Clears;
	TMap<FIntPoint, int32> PieceCount;
	TMap<FName, FRow> Rows;
	FRow Default;
	float Clock = 0.f, PieceClock = 0.f;
	bool bReady = false;
	bool bAgain = false;
};
