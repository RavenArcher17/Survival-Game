#pragma once

#include "CoreMinimal.h"

class AActor;
class UProceduralMeshComponent;

/**
 * Falling water: sheets of points laid by whoever knows the rock (a row down the fall, a column across it), drawn in
 * /Game/Terrain/M_SkyFall (white water in streaks streaming down V, thin at its sides, two-sided; vertex alpha thins it).
 * The Forest's falls, the Otter Steps and the Copperfall (12-28: the water pack's waterfall read as a white board, its foam
 * as a disc of plastic, and the Copperfall had no water at all).
 */
struct FWRFallSheet
{
	TArray<FVector> V, N;
	TArray<int32> T;
	TArray<FVector2D> UV;
	TArray<FColor> C;

	/** A sheet of Points (the owner's space), Cols to a row, from the lip down. Out: the way it faces. RowAlpha: how thick
	 *  each row's water is (0..1; short: full). UvLen: cm of fall to one length of streaks (they run down one in ~3 s).
	 *  Lift: stood off its points along its own face. ColFrom..ColTo: only this part of its width (a thinner sheet in front). */
	void Add(const TArray<FVector>& Points, int32 Cols, const FVector& Out, const TArray<float>& RowAlpha, float UvLen, float Seed, float Lift = 0.f, float ColFrom = 0.f, float ColTo = 1.f);
	/** One component of all that was added, on Owner's root (null on a dedicated server, or with nothing added). */
	UProceduralMeshComponent* Finish(AActor* Owner, float Opacity = 0.9f, float Glow = 0.1f);
};
