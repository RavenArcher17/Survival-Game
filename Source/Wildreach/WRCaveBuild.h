#pragma once

// Cave rock built off the game thread (the Crystal caves, the Fungal caverns). A cube's field and surface net are
// computed on a worker (FWRCaveMesh, from static land data only), and the game thread just turns finished ones into
// mesh components. Built in place, on the game thread, each cube's field blocked the frame: 11 cubes a frame came to
// about 61 ms on the server for its first ten minutes (11-18 trace).

#include "CoreMinimal.h"
#include "Tasks/Task.h"
#include <atomic>

/** Cave vertices that had no normal (both of the field's differences flat) and were given up: counted across workers. */
inline std::atomic<int32> GWRCaveZeroNormals{ 0 };
struct FWRCaveMesh
{
	FIntVector Key = FIntVector::ZeroValue;
	TArray<FVector> Verts;
	TArray<int32> Tris;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FColor> Colours;
	/** The rock's look data per vertex for its material (M_CrystalRock, M_FungalRock: what each channel holds is
	 *  theirs); empty where a mesh has none. */
	TArray<FVector2D> UV1, UV2, UV3;
	/** The lip (WRCaveSkin.h): the skin round a hole in the ground drawn as the land draws its ground, on vertices of its
	 *  own (its UV0 and colours the land's, its layers in UV1-3, tangents along U). */
	TArray<FVector> LipVerts, LipNormals, LipTangentX;
	TArray<int32> LipTris;
	TArray<FVector2D> LipUV0, LipUV1, LipUV2, LipUV3;
	TArray<FLinearColor> LipColours;
	/** Skipped without building (a cube far from every surface): counted, nothing to draw. */
	bool bSkipped = false;
};

using FWRCaveMeshPtr = TSharedPtr<FWRCaveMesh, ESPMode::ThreadSafe>;

struct FWRCaveJob
{
	UE::Tasks::FTask Task;
	FWRCaveMeshPtr Mesh;
};
