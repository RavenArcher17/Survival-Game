#pragma once

// The Unmade Place (cooks/biome-void.md 2.5): the pocket inside the Great Rift, 60-160 m below the lip. Floating Choir
// ruins in starless black reached by the Choir's Descent (a spiral stair cut 120 m down the rift's north wall, then
// floating stones, gaps 1.5-2.5 m, each on its voidglass keel) or the Descent lift (a Choir winch on the lip: a timber
// drum on an iron axle in two bearing blocks, a ratchet and pawl, two cranks, a rope over a timber jib to a basket
// cage; repaired with rope 10 and iron 4). Its eight places (U1-U8), the drain x1.5, the last note. Geometry is built on
// every machine from Data/lands/wasteland.json "unmade"; the lift's state replicates and the cage eases to it.

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WRVoidUnmade.generated.h"

class AWRLand;
class AWRPlayerController;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class ULightComponent;
class UStaticMesh;
class UStaticMeshComponent;
struct FWRLandDef;
struct FWRLandFeature;

/** Looks that come with the dark (the Great Rift's shaft and haze, the Black Beacon's cone): each one's material
 *  parameter (or a light's intensity) eased from its day value to its night value by the daylight. The Unmade Place
 *  steps them on every machine that draws (its tick). */
namespace WRVoidNight
{
	WILDREACH_API void Material(UMaterialInstanceDynamic* M, FName Param, float Day, float Night);
	WILDREACH_API void Light(ULightComponent* L, float Day, float Night);
	/** 0 by day, 1 at night (the clock's daylight). */
	WILDREACH_API float Amount(const UObject* WorldContext);
	WILDREACH_API void Step(const UObject* WorldContext);
}

/** The Wasteland's made shapes (Tools/art/void_meshes.py, /Game/Art/Gen/SM_Void*) and its stone: M_Rock's "Tint"
 *  (its texture is about 0.03 of the tint, so a pale stone wants 5-7). Shared by the places (WRLandSites), the Unmade
 *  Place, the bosses' arenas (WRVoidBosses) and the rifts. */
namespace WRVoidLook
{
	inline const FLinearColor Dolo(5.6f, 5.4f, 5.0f);       // the Choir's bone-grey dolomite
	inline const FLinearColor DoloDark(3.6f, 3.5f, 3.3f);
	inline const FLinearColor Bone(6.4f, 6.0f, 5.0f);
	inline const FLinearColor Ash(3.4f, 3.3f, 3.2f);        // ash casts, ash-grey shrouds
	inline const FLinearColor Rock(3.9f, 3.8f, 3.6f);       // the land's grey rock
	inline const FLinearColor Char(0.7f, 0.66f, 0.62f);
	inline const FLinearColor Iron(1.3f, 1.25f, 1.25f);
	WILDREACH_API UStaticMesh* Mesh(const TCHAR* Name);
	/** M_Rock tinted (one instance per outer and tint). */
	WILDREACH_API UMaterialInterface* Stone(UObject* Outer, const FLinearColor& Tint);
	WILDREACH_API UMaterialInterface* Obsidian();
	/** A made shape as its own component on Parent (Local is in Parent's space), in Mat; collides as its own shape. */
	WILDREACH_API UStaticMeshComponent* Place(AActor* Owner, USceneComponent* Parent, const TCHAR* Name, const FTransform& Local, UMaterialInterface* Mat, bool bCollide, float Cull = 60000.f);
	/** A Choir wall (SM_VoidWall_A/B/C, 4 m lengths end to end, its 3 m courses stacked) from A to B (Parent's space, at
	 *  their feet, Z the lower of them), H high, Thick deep; Ruin 0..1 how broken its top is. Seed varies the lengths. */
	WILDREACH_API void Wall(AActor* Owner, USceneComponent* Parent, const FVector& A, const FVector& B, float H, float Thick, float Ruin, UMaterialInterface* Mat, bool bCollide, int32 Seed = 0);
	/** Which wall length to lay (A whole, B broken, C a ruin) for a wall this ruined, k-th length. */
	WILDREACH_API const TCHAR* WallKind(float Ruin, int32 K, int32 Seed);
	/** The Great Rift's walls as AWRLand::BuildHoles laid them (the same circle, the same noise, its 8 m rows and 160
	 *  columns, linear between): their distance from the rift's middle (m) at an angle (radians) and a depth (m). */
	WILDREACH_API float HoleWallR(const FWRLandDef& D, const FWRLandFeature& F, float Ang, float Down);
}

UCLASS(NotPlaceable)
class WILDREACH_API AWRUnmadePlace : public AActor
{
	GENERATED_BODY()

public:
	AWRUnmadePlace();
	virtual void Tick(float DeltaSeconds) override;
	/** Server: the place and its lift (WRVoidWorld::LandReady). */
	static void Spawn(AWRLand* Land);
	FName LandId;

protected:
	virtual void BeginPlay() override;

private:
	void Build();
	/** Every machine that draws: the rift's walls dressed as rock in strata (round the walls BuildHoles laid), and the
	 *  Choir's Descent's treads (Treads: each step's solid box, world space, one every Rise m down) cut in the same beds. */
	void BuildLining(const FWRLandDef& D, const FWRLandFeature& F, const TArray<FTransform>& Treads, float Rise);
	float LipZ = 0.f;
	FVector Centre = FVector::ZeroVector;
	/** The Great Rift's radius (cm): the drain reaches only who is inside it, not every land's caves. */
	float RadiusCm = 0.f;
	FVector U8 = FVector::ZeroVector;
	TSet<FString> ReachedLastNote;
	float DrainClock = 0.f;
};

UCLASS(NotPlaceable)
class WILDREACH_API AWRDescentLift : public AActor
{
	GENERATED_BODY()

public:
	AWRDescentLift();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;
	static AWRDescentLift* Find(const UWorld* World);

	/** The prompts (WRLandThings): what E does here now, and doing it (server). */
	bool PromptFor(const FVector& At, FString& OutVerb) const;
	FString Use(AWRPlayerController* By);

	UPROPERTY(Replicated) bool bRepaired = false;
	/** Metres the cage is below the lip (0 at the top, Drop at the U1 ledge). */
	UPROPERTY(Replicated) float CageDepth = 0.f;
	/** +1 lowering, -1 raising, 0 held by the pawl. */
	UPROPERTY(Replicated) int8 Moving = 0;
	float Drop = 100.f;

protected:
	virtual void BeginPlay() override;

private:
	void Build();
	bool NearCrank(const FVector& At) const;
	bool InCage(const FVector& At) const;
	FVector CageTop() const;
	UPROPERTY() TObjectPtr<USceneComponent> Drum;
	UPROPERTY() TObjectPtr<USceneComponent> Cage;
	UPROPERTY() TObjectPtr<USceneComponent> Rope;
	UPROPERTY() TObjectPtr<USceneComponent> Pawl;
	UPROPERTY() TObjectPtr<USceneComponent> SnappedRope;
	/** How far out over the rift the jib carries the cage (cm, local X): clear of the walls all the way down. */
	float JibX = 340.f;
	float ShownDepth = 0.f;
	float LastClick = 0.f;
	TWeakObjectPtr<APawn> Cranker;
	TWeakObjectPtr<APawn> Repairer;
	double RepairStarted = 0.0;
};
