#pragma once

// The Fungal caverns' rock (cooks/build-biome-fungal.md 2.0.6, 2.2-2.4): the boundary of the caverns' air
// (FWRFungalData::Air: every hall, doline, chasm, grotto, tube, crawl and shaft, unioned) meshed by surface nets in 30 m
// cubes, built on every machine with no network cost (the server needs the collision, clients the look), a few cubes a
// frame, nearest the descents first. Where a cavern opens to the sky (a doline, a descent, the Sieves, the Sea Cave) the
// open air above the ground is part of the union, so the rock rolls over the lip into the ground with no crack; the part
// of that skin that lies on ground the land already draws is dropped, and round the hole it is drawn as the land's own
// ground (the lip, WRCaveSkin.h: no slivers along the land's stepped edge). A cube whose centre is further from the boundary
// than its half-diagonal holds no surface and is skipped without sampling it.
//
// The caverns light themselves (fungal 2.1 read rules): the rock is drawn in M_FungalRock, its colour in the vertex rgb
// (limestone, flowstone, rimstone, rhizomorph black, mycelium white), its roughness in the alpha, and in UV1-3 what
// glows and how, drawn per pixel (the glow-moss in clumps, cyan; the ceilings' starthread in white specks; the Webs'
// amber fissures; the Grottos' teal waterline; the Heart Grotto's warm membrane). Its one material instance is driven
// by UWRFungalWorld (the circadian curve, the beat). Its normals are the field's own, smooth across the cubes.
//
// Where a map brings the caverns by its own file (the round island) the rock streams instead of being built whole (its
// memory: that map holds every land's at once): a cube is built while a player is within fungalCaves.streamIn of its box
// (the server: every player's pawn, and the cube under every creature so nothing it holds up falls; a client: its own
// view and pawn), nearest first, and let go (its component destroyed) once it has been beyond fungalCaves.streamOut of
// every player for fungalCaves.streamLinger seconds. The Old Island's is built whole, as before.

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WRCaveBuild.h"
#include "WRFungalCaves.generated.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
struct FWRFungalData;
struct FWRLandDef;

UCLASS(NotPlaceable)
class WILDREACH_API AWRFungalCaves : public AActor
{
	GENERATED_BODY()

public:
	AWRFungalCaves();
	virtual void Tick(float DeltaSeconds) override;

	/** Every rock cube is built (collision may still be cooking for a frame or two). Never while the rock streams. */
	bool IsBuilt() const { return bQueued && !bStream && Next >= Queue.Num() && InFlight.Num() == 0; }
	/** The rock of the cube at this point is up to date (built, or nothing there to build). */
	bool IsBuiltAt(const FVector& World) const;
	/** The rock's material instance (null on a dedicated server). */
	UMaterialInstanceDynamic* RockGlow() const { return RockMID; }
	static float CubeSize();

protected:
	virtual void BeginPlay() override;

private:
	void QueueCubes();
	/** A cube's rock, worked out on a worker thread from the fungal data (handed in: the map's, never looked up there) and
	 *  the ground land over it (WRCaveBuild.h). */
	static void ComputeCube(const FWRFungalData* D, const FWRLandDef* L, const FIntVector& Key, float Cell, int32 Cells, const FVector& ActorLoc, float GroundSkin, FWRCaveMesh& Out);
	/** Starts a cube's work on a worker. */
	void Launch(const FIntVector& Key);
	/** On the game thread: a computed cube becomes a mesh component (null: nothing to draw). */
	UProceduralMeshComponent* FinishCube(const FWRCaveMesh& M);
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	TArray<FWRCaveJob> InFlight;
	TArray<FIntVector> Queue;   // every cube with rock near it (streaming: the ones to choose from)
	TSet<FIntVector> Done;      // worked out and up to date (built or empty)
	int32 Next = 0;
	bool bQueued = false;
	float Cell = 150.f;
	int32 Cells = 20;
	int32 Skipped = 0;
	UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Rock;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> RockMID;
	/** The lip's material (the ground land's own look, found when the first lip is built; WRCaveSkin.h). */
	UPROPERTY() TObjectPtr<UMaterialInterface> LipMat;

	// ---- streaming (a map file's rock)
	bool bStream = false;
	/** Every so often: the cubes the players want (nearest first, into Pending) and the built ones every player has left. */
	void StepStream(float Dt);
	/** Lets a built cube go: its component destroyed, nothing keeps it (Rock, CubeMesh), its key forgotten (rebuilt when wanted). */
	void Release(const FIntVector& Key);
	/** Every frame: a player standing in (or just over) a cube not built yet (a teleport, a respawn at a bed below) has it
	 *  built at once, on this frame, so the rock is there before they fall through (a short hitch, rare). */
	void StepUnderPlayers();
	void BuildNow(const FIntVector& Key);
	/** A worked-out cube taken in on the game thread (its mesh made, its key done). */
	void TakeCube(const FWRCaveMesh& M);
	TSet<FIntVector> AllKeys;
	TSet<FIntVector> Flying;    // being worked out
	TSet<FIntVector> Urgent;    // wanted under a body standing there now: its collision cooked at once
	TArray<FIntVector> Pending; // wanted, nearest first
	int32 PendingNext = 0;
	TMap<FIntVector, TWeakObjectPtr<UProceduralMeshComponent>> CubeMesh;
	TMap<FIntVector, double> FarSince;
	float StreamClock = 0.f, StreamLogClock = 0.f;
	int32 LetGo = 0, LastLogged = -1;
};
