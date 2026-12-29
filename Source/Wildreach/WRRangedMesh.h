#pragma once

#include "CoreMinimal.h"

class UStaticMesh;

/**
 * The arrows, bolts and darts, the crossbow, the blowgun and the thrown spears, modelled in code (12-28; FWRToolMesh). The
 * generated props they replace read as toys up close: a shaft as thick as a thumb with paddles for feathers, a crossbow
 * melted at every edge.
 *
 * A model's name in the data is "made:<what>" (items.json "mesh", strongholds.json): made:arrow:<item id>,
 * made:crossbow, made:crossbow_loosed (its string forward, no bolt), made:blowgun, made:throwing_spear, made:harpoon.
 * Space: X the way it flies or points, Z up; the held ones have the fist at the origin (the crossbow's grip runs up Z).
 */
namespace WRRangedMesh
{
	/** The mesh for a path in the data: one of ours (built once, kept), or the asset it names. Null when there's none. */
	WILDREACH_API UStaticMesh* Find(const FString& Path);
	inline bool IsMade(const FString& Path) { return Path.StartsWith(TEXT("made:")); }
}
