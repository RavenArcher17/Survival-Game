#pragma once

// The far canopy (slices 4 and 5): the round island's woods as they read from far off. The forest's and the swamp's
// trees are drawn only so far (their kinds' cull); past that the Ancient forest was bare grass from the meadow, the sea
// and the peaks. Tools/terrain/far_canopy.mjs lays a blanket over the crowns of the very trees the dressing places (an
// 8 m grid of crown tops and their kinds, Data/wildreach_canopy.json + Data/lands/island_canopy.bin); this draws it on
// clients in 512 m tiles with a skirt down to the ground round its edges, M_FarCanopy fading it in past the trees'
// reach (canopy.fadeStart, canopy.fadeLength m). No collision, no shadow.

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WRFarCanopy.generated.h"

class UProceduralMeshComponent;

UCLASS(NotPlaceable)
class WILDREACH_API AWRFarCanopy : public AActor
{
	GENERATED_BODY()

public:
	AWRFarCanopy();

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UProceduralMeshComponent>> Tiles;
};
