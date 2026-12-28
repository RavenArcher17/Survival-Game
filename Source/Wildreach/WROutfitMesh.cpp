#include "WROutfitMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkeletalMeshLODRenderData.h"

void UWROutfitMesh::GetAdditionalRequiredBonesForLeader(int32 LODIndex, TArray<FBoneIndexType>& InOutRequiredBones) const
{
	const FSkeletalMeshRenderData* Data = GetSkeletalMeshAsset() ? GetSkeletalMeshRenderData() : nullptr;
	const TArray<int32>& ToLeader = GetLeaderBoneMap();
	if (!Data || Data->LODRenderData.Num() == 0 || !IsVisible()) return;
	// The level it will be drawn at with the body at LODIndex, and the one it's drawn at now (they change a frame apart).
	const int32 Last = Data->LODRenderData.Num() - 1;
	const int32 Levels[2] = { FMath::Clamp(LODIndex, 0, Last), FMath::Clamp(GetPredictedLODLevel(), 0, Last) };
	const int32 Before = InOutRequiredBones.Num();
	TBitArray<> Have(false, 0);
	for (const FBoneIndexType B : InOutRequiredBones) Have.PadToNum(B + 1, false), Have[B] = true;
	for (int32 l = 0; l < (Levels[0] == Levels[1] ? 1 : 2); ++l)
	{
		for (const FBoneIndexType Mine : Data->LODRenderData[Levels[l]].RequiredBones)
		{
			const int32 Theirs = ToLeader.IsValidIndex(Mine) ? ToLeader[Mine] : INDEX_NONE;
			if (Theirs == INDEX_NONE) continue;
			Have.PadToNum(Theirs + 1, false);
			if (Have[Theirs]) continue;
			Have[Theirs] = true;
			InOutRequiredBones.Add(FBoneIndexType(Theirs));
		}
	}
	// (the engine wants them in order, parents first; it adds missing parents and sorts again itself)
	if (InOutRequiredBones.Num() != Before) InOutRequiredBones.Sort();
}

void UWROutfitMesh::Refresh(USkeletalMeshComponent* Body)
{
	if (Body && Body->GetSkeletalMeshAsset() && Body->IsRegistered()) Body->RecalcRequiredBones(Body->GetPredictedLODLevel());
}
