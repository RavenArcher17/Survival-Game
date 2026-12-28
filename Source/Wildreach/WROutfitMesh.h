#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "WROutfitMesh.generated.h"

/**
 * A worn piece (a coat, hose, gloves, a helm) that borrows the body's pose, and tells the body which bones it needs for it.
 *
 * The body poses only the bones its own mesh is skinned to at the level of detail it's drawn at. A piece hung on more than
 * those (the thighs' and shins' twist bones, gone from the body a few metres off) read bones nobody was posing, and that
 * part of it froze where it last was: a townsman's hose slid along the street stiff while his shoes walked and his shirt
 * swung (Raven 12-27); a sleeve or a knee of armour creased wrong the same way. The engine asks each follower for what it
 * needs (GetAdditionalRequiredBonesForLeader) but answers nothing by itself.
 */
UCLASS()
class WILDREACH_API UWROutfitMesh : public USkeletalMeshComponent
{
	GENERATED_BODY()

public:
	virtual void GetAdditionalRequiredBonesForLeader(int32 LODIndex, TArray<FBoneIndexType>& InOutRequiredBones) const override;
	/** After a body's pieces change: it works out its bones again (it only does by itself when its own mesh or level changes). */
	static void Refresh(USkeletalMeshComponent* Body);
};
