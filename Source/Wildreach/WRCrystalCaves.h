#pragma once

// The Crystal caves' rock (cooks/build-biome-crystal.md 2.0.5, 2.3, 2.6): the boundary of the caves' air
// (FWRCrystalData::Air: every hall, tube, passage and shaft, unioned) meshed by surface nets in 31 m cubes, built on
// every machine with no network cost (the server needs the collision, clients the look), a few cubes a frame. Where a
// cave opens to the sky (a descent, a vent, the Severance Gate, the Sinking Geode's ramp) the open air above the ground
// is part of the union, so the rock rolls over the lip into the ground with no crack; the part of that skin that lies on
// the ground the land already draws is dropped, and round the hole it is drawn as the land's own ground (the lip,
// WRCaveSkin.h: no slivers along the land's stepped edge). The rock is drawn in M_CrystalRock: its colour (quartz sand,
// agate, quartz, amethyst, lava glaze, guano, hewn basalt, crystal dust) in its vertex colours, its roughness in their
// alpha, and in UV1-3 what the material draws per pixel (a geode's crystal points, the agate's bands, the courses'
// joints, the gypsum's bands, glitter). Its normals are the field's own, smooth across the cubes.
//
// Each hall's crystal lining (amethyst points in clusters off the walls and ceiling, selenite in the Crystal Forests, the
// Prism Hall's violet) is one mesh in M_CrystalGlow with its own material instance: the hall's glow (rest, lit, the four
// rings of noise) is set on it by the crystal world (WRCrystalWorld).
//
// On the Old Island every cube and lining is built once and kept. Where a map brings the caves by its own file (the
// round island: FWRCrystalData::bMapFile) the caves share the map with every other land, so the rock streams: a cube is
// built only while a player is within tuning crystalCaves.streamIn of it (nearest first) and its mesh is let go once
// every player has been beyond streamOut for streamLinger seconds; the linings likewise round this machine's view. The
// server keeps the cube under any other body in the caves too (a boss, a tamed beast left there), so none falls through,
// and a body with no rock under it yet (a teleport, a respawn at a bed in a hall) has its cube built at once.

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WRCaveBuild.h"
#include "WRCrystalCaves.generated.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
struct FWRCrystalData;
struct FWRLandDef;

UCLASS(NotPlaceable)
class WILDREACH_API AWRCrystalCaves : public AActor
{
	GENERATED_BODY()

public:
	AWRCrystalCaves();
	virtual void Tick(float DeltaSeconds) override;

	/** Every rock cube is built (collision may still be cooking for a frame or two). Never where the rock streams. */
	bool IsBuilt() const { return !bStream && bQueued && Next >= Queue.Num() && InFlight.Num() == 0 && NextHall >= HallOrder.Num(); }
	/** The rock cube at this point exists (built, or worked out with nothing to draw). */
	bool IsBuiltAt(const FVector& World) const;
	/** A hall's crystal lining's material (its glow is driven through it), or null (not built, let go, or no lining). */
	UMaterialInstanceDynamic* HallGlow(int32 Hall) const;
	/** Where a hall's crystals are densest (its lights stand there): up to three points. */
	const TArray<FVector>* HallClusters(int32 Hall) const { return Clusters.Find(Hall); }
	/** The cube edge (cm). */
	static float CubeSize();

protected:
	virtual void BeginPlay() override;

private:
	void QueueCubes();
	/** A cube's rock, worked out on a worker thread from the crystal data alone (WRCaveBuild.h): the content, the land
	 *  over the caves and the Wasteland's (the Old Island's Spine tip; null on a map file), all read-only. */
	static void ComputeCube(const FWRCrystalData& D, const FWRLandDef* L, const FWRLandDef* W, const FIntVector& Key, float Cell, int32 Cells, const FVector& ActorLoc, float GroundSkin, FWRCaveMesh& Out);
	/** Hands a cube to a worker. */
	void Launch(const FIntVector& Key, float GroundSkin);
	/** On the game thread: a computed cube becomes a mesh component (null: nothing to draw). bNow: its collision cooked
	 *  at once (someone is standing on it), not over the next frames. */
	UProceduralMeshComponent* FinishCube(const FWRCaveMesh& M, bool bNow = false);
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	void BuildLining(int32 Hall);
	TArray<FWRCaveJob> InFlight;
	TArray<FIntVector> Queue;
	TSet<FIntVector> Done;
	int32 Next = 0;
	TArray<int32> HallOrder;
	int32 NextHall = 0;
	bool bQueued = false;
	float Cell = 125.f;
	int32 Cells = 25;
	/** What the workers read (set as the cubes are queued; the content and the lands are never freed). */
	const FWRCrystalData* Data = nullptr;
	const FWRLandDef* GroundL = nullptr;
	const FWRLandDef* WasteL = nullptr;
	UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Rock;
	/** The rock's material (M_CrystalRock) and the lip's (the ground land's own look, found when the first lip is built). */
	UPROPERTY() TObjectPtr<UMaterialInterface> RockMat;
	UPROPERTY() TObjectPtr<UMaterialInterface> LipMat;
	/** Each hall's lining, by hall index. */
	UPROPERTY() TMap<int32, TObjectPtr<UProceduralMeshComponent>> Linings;
	UPROPERTY() TMap<int32, TObjectPtr<UMaterialInstanceDynamic>> Glows;
	TMap<int32, TArray<FVector>> Clusters;

	// ---- the streamed rock (a map file) ----
	/** Who wants the rock now: Players (every player's body on the server, this machine's view and body on a client),
	 *  Bodies (the server's other bodies in the caves), Views (this machine's view and body: the linings), Stand (every
	 *  body this machine moves: the players' it knows of and the other bodies). */
	void Gather(TArray<FVector>& Players, TArray<FVector>& Bodies, TArray<FVector>& Views, TArray<FVector>& Stand) const;
	/** A few times a second: which cubes and linings are wanted (nearest first), which are let go. */
	void Refresh();
	void StepStream(float DeltaSeconds, double Start, double Budget);
	void DropCube(int32 Index);
	/** A worked-out cube into its place in the lists (its mesh, or nothing to draw). */
	void PlaceCube(int32 Index, const FWRCaveMesh& M, bool bNow);
	/** The cube built here and now, on the game thread (or its worker waited for). */
	void BuildNow(int32 Index);
	void DropLining(int32 Hall);
	bool bStream = false;
	/** Every cube the caves touch, and per cube: 0 not built, 1 at a worker, 2 built, 3 worked out with nothing to draw;
	 *  its mesh; since when it has been out of everyone's reach (-1: in reach). */
	TArray<FIntVector> Keys;
	TMap<FIntVector, int32> KeyIndex;
	TArray<uint8> KeyState;
	TArray<TWeakObjectPtr<UProceduralMeshComponent>> KeyMesh;
	TArray<double> KeyFarSince;
	/** The cubes wanted, nearest first (from the last Refresh), and how far down that list the workers have come. */
	TArray<int32> WantCubes;
	int32 NextWant = 0;
	TArray<int32> WantHalls;
	int32 NextWantHall = 0;
	TMap<int32, double> LiningFarSince;
	/** Halls whose lining came out empty (never tried again). */
	TSet<int32> NoLining;
	float StreamClock = 0.f;
	double StreamLogAt = 0.0;
	int32 StreamLogged = -1;
	int32 Built = 0, Dropped = 0;
};
