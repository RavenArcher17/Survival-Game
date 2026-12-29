#pragma once

#include "CoreMinimal.h"

class UMaterialInstanceDynamic;

/**
 * The running water of the round island: the Forest's river and brooks, the Meadow's stream, the Graveyard's winterbourne
 * (12-28, Raven: "rivers look horrible"; each was one flat ribbon three vertices wide under the water pack's river, a teal
 * sheet with a tile of scales on it, its edges ruled across the banks and its end lying over the sea).
 *
 * The line is rounded and set every two metres, the sheet a metre or so to a column, reaching into each bank until the
 * ground stands over the water, so its shore is where the ground says. Each vertex carries what the material
 * (/Game/Terrain/M_RiverWater, Tools/terrain/build_river_material.py) needs: how steep the water runs there (white water),
 * how fast (midstream over the banks), how deep. Where it meets the sea it dips under it and ends. Boulders lie along the
 * banks and in the fast water, solid from knee height up, the same on every machine.
 */
namespace WRRiver
{
	/** Builds the river on Owner (its sheet as components of 100 m or so, its boulders). Pts: the line, world cm, its
	 *  water's level in Z; Widths, cm, a point each (or fewer: the last goes on). Look: its row in tuning "rivers". Returns
	 *  the water's material (null on a dedicated server or without it). Sills (world cm): where the line steps down over a
	 *  sill of rock (the Otter Steps): its level isn't eased across them. */
	WILDREACH_API UMaterialInstanceDynamic* Build(AActor* Owner, const TArray<FVector>& Pts, const TArray<float>& Widths, const TCHAR* Look, const TArray<FVector>& Sills = TArray<FVector>());
	/** Each point's level where the water Build draws lies (over a hump in its bed, under a low bank): for who swims in it. */
	WILDREACH_API void Settle(TArray<FVector>& Pts, const TArray<float>& Widths, const TArray<FVector>& Sills = TArray<FVector>());
	/** Its colour: what the water soaks up and what it throws back, per metre of it. */
	WILDREACH_API void SetWater(UMaterialInstanceDynamic* Mat, const FLinearColor& Absorb, const FLinearColor& Scatter, float Speed = 1.f);
	/** A look's colours from tuning "rivers.<Look>". */
	WILDREACH_API void LookColours(const TCHAR* Look, FLinearColor& Absorb, FLinearColor& Scatter);
}
