#pragma once

#include "CoreMinimal.h"

class AActor;

/** The gathering nodes no land models itself (12-28): the heartwood, resin, honey, thorns, apples, oats, antlers and foxfire
 *  wood of the forest, the islands' cloudberries, cloudpine, windflax and levistone, driftwood, rubies and topaz. Every one of
 *  them was the same black boulder. */
namespace WRNodeLooks
{
	/** Builds the node's look on it; false when it has none here (the caller draws its own). */
	WILDREACH_API bool Build(AActor* Node, FName Item, uint32 Seed);
}
