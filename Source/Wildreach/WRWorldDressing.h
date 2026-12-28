#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "WRWorldDressing.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;

/**
 * Biome gear-check hazards (M3 plan, no temperature meter): lava burns unless you resist lava (fire
 * main path, fire-infused armor, or riding a mount); slick ice drops your grip unless you resist ice
 * (frost main path or frost-infused armor). Cells come from the dressing file and are known to every
 * machine, so the ice friction is identical on the server and the owning client (no corrections).
 */
struct WILDREACH_API FWRBiomeHazards
{
	static void Load(const TSharedPtr<class FJsonObject>& Hazards);
	/** "lava", "ice" or none, for feet at this location. */
	static FName KindAt(const FVector& Feet);
	static bool Resists(const class AWRCharacterBase* Who, FName Kind);
	/** Coarse cells (CellSize apart) with lava / ice in them, at the surface height: where the hazard roughly is. */
	static const TMap<FIntPoint, float>& Cells(FName Kind);
	static float CellSize() { return Cell; }
	/** Whether the coarse cells are drawn as sheets where no fine grid is given (the Old Island's file: yes; the round
	 *  island's, whose lava WRRoundIsland draws and whose ice is the ground's own: hazards "drawCells": false). */
	static bool DrawCells() { return bDrawCells; }

	/**
	 * The lava flow as drawn (hazards.lavaGrid in the dressing file, from Tools/terrain/dressing.mjs): grid points every
	 * Spacing cm with the ground height and how far inside the flow's edge each is. The lava's surface is the ground
	 * plus Lift(cover): under the ground outside the edge, a thin skin over the middle. Where Lift > 0 is lava, on every
	 * machine, so the burning matches the picture.
	 */
	struct FLavaGrid
	{
		float Spacing = 200.f;
		float Half = 0.f;
		float CoverLow = -1.2f, Sink = -45.f, CoverHigh = 2.6f, Top = 22.f;
		/** Grid point (i, j) -> (ground cm, cover m). World = i * Spacing - Half. */
		TMap<FIntPoint, FVector2f> Points;
		float Lift(float Cover) const;
		/** Ground and lava lift (cm) at a world spot, between the grid points around it; false where there's no flow. */
		bool SurfaceAt(const FVector2D& At, float& OutGround, float& OutLift) const;
	};
	static const FLavaGrid& Flow() { return LavaFlow; }
	/** The ice sheet as drawn (hazards.iceGrid, 0.7), on the same kind of grid. Drawn only: slippery is the ice cells. */
	static const FLavaGrid& IceSheet() { return IceGrid; }

private:
	static void ReadGrid(const TSharedPtr<class FJsonObject>& Hazards, const TCHAR* Field, FLavaGrid& Out);
	static TMap<FIntPoint, float> Lava;
	static TMap<FIntPoint, float> Ice;
	static FLavaGrid LavaFlow;
	static FLavaGrid IceGrid;
	static float Cell;
	static bool bDrawCells;
};

/** Places of interest for the map list (bosses, mini-bosses, passes, camps, caves). */
struct WILDREACH_API FWRPoi
{
	FString Name;
	FString Kind;
	FVector Location = FVector::ZeroVector;
	static TArray<FWRPoi> All;
};

/**
 * Loads Data/<map>_dressing.json (made by Tools/terrain/dressing.mjs) when a game world starts:
 * every machine builds the decoration locally (no replication, no map rebuild to change it);
 * the server also spawns the caves, which replicate.
 */
UCLASS()
class WILDREACH_API UWRDressingSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	class AWRDressing* GetDressing() const { return Dressing.Get(); }
	class AWRHarvestLedger* GetLedger() const { return Ledger.Get(); }
	void SetLedger(class AWRHarvestLedger* InLedger) { Ledger = InLedger; }
	static class AWRDressing* FindDressing(const UWorld* World);

private:
	TWeakObjectPtr<class AWRDressing> Dressing;
	TWeakObjectPtr<class AWRHarvestLedger> Ledger;
};

/**
 * Decorative trees, rocks and shrubs as instanced meshes. Trunks and rocks block; foliage doesn't.
 * They are also the island's main gathering: a melee swing chops the tree, breaks the rock or picks the shrub in
 * front of you (wood / stone / fiber, numbers in tuning.json "gathering"). Used-up ones vanish on every machine
 * through the replicated AWRHarvestLedger and grow back later.
 */
UCLASS(NotPlaceable)
class WILDREACH_API AWRDressing : public AActor
{
	GENERATED_BODY()

public:
	AWRDressing();
	virtual void Tick(float DeltaSeconds) override;
	/** Build from the "instances" object of a dressing file. */
	void Build(const TSharedPtr<class FJsonObject>& Instances);
	/** The Ancient forest's ground layer (Data/forest_ground.json, forest_dressing.mjs; cooks/wild-answers-1116.md 4.1):
	 *  leaf litter in the hollows, moss at every rock, stump, giant and log, wood anemone and young elder in the light,
	 *  drawn with the Electric Dreams scans (WRForestArt) and laid on the ground's slope. Looks only: clients, not the
	 *  server; nothing without the kit. */
	void BuildForestGround();
	/** Lava and ice surfaces (clients only: the server just needs the cells). */
	/** The forest giants' crowns near you on the round island: scanned hornbeam crowns over the kit crown, whose leaves fade in only from far off. */
	void GiantCrowns(UHierarchicalInstancedStaticMeshComponent* Part, const TArray<FTransform>& Giants, float KitH, int32 Variant);
	void BuildHazardVisuals();
	/** The lava flow's surface: a sheet over the landscape from FWRBiomeHazards::Flow(), in chunks (each culls alone). */
	void BuildLavaFlow();
	/** The ice's: the same over FWRBiomeHazards::IceSheet(), glassy (M_Ice), thicker-looking toward the middle. */
	void BuildIceSheet();
	/** A sheet of chunks over a grid: Colour gives each point's vertex colour from its cover (m). */
	int32 BuildGridSheet(const FWRBiomeHazards::FLavaGrid& Grid, class UMaterialInterface* Material, float CullDistance, TFunctionRef<FLinearColor(float)> Colour, int32& OutChunks);
	int32 GetInstanceCount() const { return Total; }
	/** Dev look tuning (wr.DressParam / wr.LavaParam): a material parameter on every decoration of a kind ("lava": the flow). */
	int32 SetLookParam(const FString& Kind, FName Param, const TArray<float>& Values);

	/** Server: a swing from Who reached this far (cm from its centre). Gathers from the nearest harvestable decoration in front. */
	bool HarvestInFront(class AWRCharacterBase* Who, float Reach, bool bHeavy, const TCHAR* OnlyGroup = nullptr);
	/** Every machine: is there a bush in front of Who that a hand could pick from (the same test the picking makes)? */
	/** The ground under the shrub a hand would go to; false if none is in reach. */
	bool PickSpot(const class APawn* Who, float Reach, FVector& Out) const
	{
		int32 Kind, Index;
		if (!Who || !FindInFront(Who, Reach, TEXT("shrub"), Kind, Index)) return false;
		Out = Harvestables[Kind].Ground[Index];
		return true;
	}
	bool CanPick(const class APawn* Who, float Reach) const { int32 Kind, Index; return Who && FindInFront(Who, Reach, TEXT("shrub"), Kind, Index); }
	/** Nearest standing harvestable of a group ("tree", "rock", "shrub"; empty = any) within Range: its ground point, or false. */
	bool FindNearest(const FVector& From, const FString& Group, float Range, FVector& OutGround) const;
	/** Every machine: hide or bring back the decorations whose keys are (or no longer are) in the ledger. */
	void SyncGone(const TArray<int32>& Gone);
	/** Server: one grew back (forget its hits). */
	void GrewBack(int32 Key) { HitsTaken.Remove(Key); }
	/** Every machine, once: take away every decoration standing within Radius of Centre (a stronghold's ground,
	 *  WRStronghold): moved out of sight and out of the way, and its harvestables never come back or gather there. */
	void ClearCircle(const FVector2D& Centre, float Radius);

private:
	/** The nearest harvestable in front of Who (a group's, or any), as a swing or a hand would take it. */
	bool FindInFront(const class APawn* Who, float Reach, const TCHAR* OnlyGroup, int32& OutKind, int32& OutIndex) const;
	UHierarchicalInstancedStaticMeshComponent* MakePart(const TCHAR* Mesh, const FLinearColor& Color, bool bCollision, float CullDistance);
	/** An instanced part with the mesh's own materials. */
	UHierarchicalInstancedStaticMeshComponent* MakeMeshPart(class UStaticMesh* Mesh, bool bCollision, float CullDistance);
	void SetGone(int32 Key, bool bGone);
	int32 Total = 0;
	TMap<FString, TArray<TWeakObjectPtr<class UMaterialInstanceDynamic>>> KindMaterials;

	/** Instanced parts that draw / collide one kind: decoration i is instance (i - Phase) / Stride of a part when i % Stride == Phase. */
	struct FPartRef { TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> Part; int32 Stride = 1; int32 Phase = 0; };
	struct FHarvestKind
	{
		FString Kind;
		FString Group;
		FName Item;
		float Radius = 50.f;
		TArray<FVector> Ground;
		TArray<float> Scale;
		TMap<FIntPoint, TArray<int32>> Cells;
		TArray<FPartRef> Parts;
	};
	TArray<FHarvestKind> Harvestables;
	/** Gone decorations: original transforms of their instances (to put back when they grow back). */
	TMap<int32, TArray<FTransform>> Hidden;
	/** Server: hits taken by standing decorations. */
	TMap<int32, int32> HitsTaken;
	/** Harvestables taken away for good by ClearCircle (never restored by the ledger, never gathered). */
	TSet<int32> Cleared;
	static constexpr float HarvestCell = 1000.f;
	static constexpr int32 KeyShift = 20;
};

/**
 * Server-owned list of the decorations that were gathered away (felled trees, broken rocks, picked shrubs),
 * replicated so every machine hides them. Each grows back after its group's respawn time.
 */
UCLASS(NotPlaceable)
class WILDREACH_API AWRHarvestLedger : public AActor
{
	GENERATED_BODY()

public:
	AWRHarvestLedger();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

	/** Server: this decoration is used up; it grows back in Seconds. */
	void Fell(int32 Key, float Seconds);
	const TArray<int32>& GetGone() const { return Gone; }

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION() void OnRep_Gone();
	UPROPERTY(ReplicatedUsing=OnRep_Gone) TArray<int32> Gone;
	TMap<int32, double> GrowBackAt;
};

/**
 * A rock cave built from blocks on the surface: entrance tunnel and a dark chamber with rich ore
 * (better gem odds), a hazard (sulfur gas in the volcanic biome, ice underfoot in the tundra) and a
 * burrower colony. Geometry builds on every machine from the replicated biome; contents are server-spawned.
 */
UCLASS()
class WILDREACH_API AWRCave : public AActor
{
	GENERATED_BODY()

public:
	AWRCave();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(Replicated) FName Biome = TEXT("volcanic");
	/** Which sculpted cave (CaveA..C); the dressing file picks the one that fits the ground (-1: by position). */
	UPROPERTY(Replicated) int32 Variant = -1;
	/** A named cave's character (Storm peaks: halite = the Halite Cave's pink salt and rock salt, adit = the Copper
	 *  Adit's copper and iron, grotto = Thundergorge's wet tin and copper). None: the biome's usual cave. */
	UPROPERTY(Replicated) FName Theme;
	/** A land's underground cave (the round island's: WRLandCaves builds its rock): no sculpted shell, the actor stands on
	 *  the hall's flat floor with its +X toward the passage and the mouth. */
	UPROPERTY(Replicated) bool bUnderground = false;
	/** That land cave's id (WRLand::FindCave): its ores, hazard and den stand at its layout's spots. */
	UPROPERTY(Replicated) FName CaveId;

protected:
	virtual void BeginPlay() override;

private:
	void BuildShell();
	void SpawnContents();
	/** A cavern's more (FWRLandCave::bCavern): ore over the seven, packs along its ways and the guardian of its lair. */
	void SpawnCavern(const struct FWRLandDef& Land, const struct FWRLandCave& C);
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Rock;
	UPROPERTY() TObjectPtr<UPointLightComponent> Glow;
	/** Server: waits for the landscape under the cave before placing the ore on it. */
	int32 ContentTries = 0;
	FTimerHandle ContentTimer;
};
