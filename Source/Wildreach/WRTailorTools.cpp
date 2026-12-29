#include "WRTailorTools.h"
#include "Wildreach.h"
#include "Engine/SkeletalMesh.h"
#if WITH_EDITOR
#include "BoneWeights.h"
#include "LODUtilities.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "Misc/FileHelper.h"
#include "Rendering/SkeletalMeshModel.h"
#include "Serialization/MemoryReader.h"
#include "SkeletalMeshAttributes.h"

namespace WRTailorImpl
{
	constexpr int32 PieceMagic = 0x31545257;   // "WRT1"
	constexpr int32 ShapeMagic = 0x31425257;   // "WRB1"
	constexpr int32 Influences = 8;

	FString Text(FMemoryReader& R)
	{
		int32 Len = 0;
		R << Len;
		TArray<UTF8CHAR> Buf;
		Buf.SetNumZeroed(FMath::Clamp(Len, 0, 4096) + 1);
		if (Len > 0) R.Serialize(Buf.GetData(), FMath::Min(Len, 4096));
		return FString(Buf.GetData());
	}

	template <typename T>
	void Block(FMemoryReader& R, TArray<T>& Out, int64 Num)
	{
		Out.SetNumUninitialized(int32(Num));
		R.Serialize(Out.GetData(), Num * sizeof(T));
	}
}
#endif

FString UWRTailorTools::BuildPiece(USkeletalMesh* Mesh, const FString& File, USkeletalMesh* Bones)
{
#if WITH_EDITOR
	using namespace WRTailorImpl;
	if (!Mesh) return TEXT("no mesh");
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *File)) return TEXT("can't read ") + File;
	FMemoryReader R(Bytes);
	int32 Magic = 0, NumBones = 0, NumMats = 0, NumPoints = 0, NumTris = 0;
	R << Magic;
	if (Magic != PieceMagic) return TEXT("not a tailored piece: ") + File;
	Mesh->PreEditChange(nullptr);
	if (Bones && Bones != Mesh)
	{
		Mesh->SetSkeleton(Bones->GetSkeleton());
		Mesh->SetRefSkeleton(Bones->GetRefSkeleton());
		Mesh->GetRefBasesInvMatrix().Reset();
		Mesh->CalculateInvRefMatrices();
	}
	const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
	R << NumBones;
	TArray<int32> BoneIndex;
	for (int32 i = 0; i < NumBones; ++i)
	{
		const FString Name = Text(R);
		const int32 Index = Ref.FindRawBoneIndex(FName(*Name));
		if (Index == INDEX_NONE) return FString::Printf(TEXT("%s has no bone %s"), *Mesh->GetName(), *Name);
		BoneIndex.Add(Index);
	}
	R << NumMats;
	TArray<FSkeletalMaterial> Materials;
	for (int32 i = 0; i < NumMats; ++i)
	{
		const FName Slot(*Text(R));
		const FString Path = Text(R);
		UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, *Path);
		if (!Mat) return TEXT("no material ") + Path;
		Materials.Add(FSkeletalMaterial(Mat, Slot, Slot));
	}
	TArray<FVector3f> Points, Normals;
	TArray<uint16> WeightBone;
	TArray<float> Weight;
	TArray<int32> Tris, TriMat;
	TArray<FVector2f> UVs, Shade;
	TArray<FColor> Colors;
	R << NumPoints;
	Block(R, Points, NumPoints);
	Block(R, WeightBone, int64(NumPoints) * Influences);
	Block(R, Weight, int64(NumPoints) * Influences);
	R << NumTris;
	Block(R, Tris, int64(NumTris) * 3);
	Block(R, TriMat, NumTris);
	Block(R, Normals, int64(NumTris) * 3);
	Block(R, UVs, int64(NumTris) * 3);
	Block(R, Shade, int64(NumTris) * 3);    // (how open to the light, how worn)
	Block(R, Colors, int64(NumTris) * 3);   // (B, G, R, A)
	if (R.IsError() || NumTris <= 0) return TEXT("cut short: ") + File;

	FMeshDescription MD;
	FSkeletalMeshAttributes Attr(MD);
	Attr.Register();
	Attr.ReserveNewBones(Ref.GetRawBoneNum());
	for (int32 b = 0; b < Ref.GetRawBoneNum(); ++b)
	{
		const FBoneID Id = Attr.CreateBone();
		Attr.GetBoneNames().Set(Id, Ref.GetRawRefBoneInfo()[b].Name);
		Attr.GetBoneParentIndices().Set(Id, Ref.GetRawRefBoneInfo()[b].ParentIndex);
		Attr.GetBonePoses().Set(Id, Ref.GetRawRefBonePose()[b]);
	}
	TVertexAttributesRef<FVector3f> Pos = Attr.GetVertexPositions();
	TVertexInstanceAttributesRef<FVector3f> Nrm = Attr.GetVertexInstanceNormals();
	TVertexInstanceAttributesRef<FVector2f> Uv = Attr.GetVertexInstanceUVs();
	Uv.SetNumChannels(4);
	FSkinWeightsVertexAttributesRef Skin = Attr.GetVertexSkinWeights();
	MD.ReserveNewVertices(NumPoints);
	MD.ReserveNewVertexInstances(NumTris * 3);
	MD.ReserveNewTriangles(NumTris);
	FBox Box(ForceInit);
	UE::AnimationCore::FBoneWeightsSettings Settings;
	Settings.SetMaxWeightCount(Influences);
	for (int32 v = 0; v < NumPoints; ++v)
	{
		const FVertexID Id = MD.CreateVertex();
		Pos.Set(Id, Points[v]);
		Box += FVector(Points[v]);
		TArray<UE::AnimationCore::FBoneWeight, TInlineAllocator<Influences>> W;
		for (int32 k = 0; k < Influences; ++k)
		{
			const int32 At = v * Influences + k;
			if (Weight[At] > 0.f && BoneIndex.IsValidIndex(WeightBone[At])) W.Add(UE::AnimationCore::FBoneWeight(FBoneIndexType(BoneIndex[WeightBone[At]]), Weight[At]));
		}
		Skin.Set(Id, UE::AnimationCore::FBoneWeights::Create(W, Settings));
	}
	TArray<FPolygonGroupID> Groups;
	for (const FSkeletalMaterial& M : Materials)
	{
		const FPolygonGroupID G = MD.CreatePolygonGroup();
		Attr.GetPolygonGroupMaterialSlotNames().Set(G, M.ImportedMaterialSlotName);
		Groups.Add(G);
	}
	for (int32 t = 0; t < NumTris; ++t)
	{
		FVertexInstanceID Corner[3];
		for (int32 c = 0; c < 3; ++c)
		{
			const int32 At = t * 3 + c;
			Corner[c] = MD.CreateVertexInstance(FVertexID(Tris[At]));
			Nrm.Set(Corner[c], Normals[At]);
			Uv.Set(Corner[c], 0, UVs[At]);
			Uv.Set(Corner[c], 1, Shade[At]);
			// Trim, seam glow, inlay and bob ride in two more UV sets: mesh reduction keeps those and drops vertex colours
			// (the lighter levels came out all white: every metal plate a pink cloth, every seam lit).
			const FColor& C = Colors[At];
			Uv.Set(Corner[c], 2, FVector2f(C.R, C.G) / 255.f);
			Uv.Set(Corner[c], 3, FVector2f(C.B, C.A) / 255.f);
		}
		MD.CreateTriangle(Groups[FMath::Clamp(TriMat[t], 0, Groups.Num() - 1)], Corner);
	}

	// The lower levels go (they were the old shape's).
	if (Mesh->GetLODNum() > 1)
	{
		FSkeletalMeshUpdateContext Context;
		Context.SkeletalMesh = Mesh;
		TArray<int32> Lower;
		for (int32 L = Mesh->GetLODNum() - 1; L > 0; --L) Lower.Add(L);
		FLODUtilities::RemoveLODs(Context, Lower);
	}
	Mesh->SetMaterials(Materials);
	if (FSkeletalMeshLODInfo* Info = Mesh->GetLODInfo(0))
	{
		Info->LODMaterialMap.Reset();
		Info->BuildSettings.bRecomputeNormals = false;
		Info->BuildSettings.bRecomputeTangents = true;
		Info->BuildSettings.bUseMikkTSpace = true;
		Info->BuildSettings.bRemoveDegenerates = true;
		Info->BuildSettings.BoneInfluenceLimit = Influences;
	}
	if (Mesh->GetImportedModel()->LODModels.IsValidIndex(0))
	{
		Mesh->GetImportedModel()->LODModels[0].UserSectionsData.Reset();
	}
	Mesh->SetHasVertexColors(false);
	Mesh->SetImportedBounds(FBoxSphereBounds(Box.ExpandBy(4.0)));
	Mesh->CreateMeshDescription(0, MoveTemp(MD));
	USkeletalMesh::FCommitMeshDescriptionParams Params;
	Params.bForceUpdate = true;
	if (!Mesh->CommitMeshDescription(0, Params)) return TEXT("the mesh wouldn't take the shape");
	Mesh->PostEditChange();
	Mesh->MarkPackageDirty();
	return FString();
#else
	return TEXT("editor only");
#endif
}

FString UWRTailorTools::ShapeBody(USkeletalMesh* Mesh, const FString& File)
{
#if WITH_EDITOR
	using namespace WRTailorImpl;
	if (!Mesh) return TEXT("no mesh");
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *File)) return TEXT("can't read ") + File;
	FMemoryReader R(Bytes);
	int32 Magic = 0, Num = 0;
	R << Magic;
	if (Magic != ShapeMagic) return TEXT("not a body shape: ") + File;
	R << Num;
	TArray<FVector3f> From, Move;
	Block(R, From, Num);
	Block(R, Move, Num);
	if (R.IsError() || Num <= 0) return TEXT("cut short: ") + File;
	// The given points by 2 cm cell.
	const auto Cell = [](const FVector3f& P) { return FIntVector(FMath::FloorToInt32(P.X / 2.f), FMath::FloorToInt32(P.Y / 2.f), FMath::FloorToInt32(P.Z / 2.f)); };
	TMap<FIntVector, TArray<int32>> Cells;
	for (int32 i = 0; i < Num; ++i) Cells.FindOrAdd(Cell(From[i])).Add(i);
	const auto MoveOf = [&](const FVector3f& P)
	{
		FVector3f Sum = FVector3f::ZeroVector;
		float Total = 0.f;
		const FIntVector C = Cell(P);
		for (int32 Reach = 1; Reach <= 6 && Total <= 0.f; ++Reach)
		{
			for (int32 X = -Reach; X <= Reach; ++X) for (int32 Y = -Reach; Y <= Reach; ++Y) for (int32 Z = -Reach; Z <= Reach; ++Z)
			{
				const TArray<int32>* In = Cells.Find(C + FIntVector(X, Y, Z));
				if (!In) continue;
				for (const int32 i : *In)
				{
					const float D2 = FVector3f::DistSquared(P, From[i]);
					if (D2 > FMath::Square(2.f * Reach)) continue;
					const float W = 1.f / FMath::Square(D2 + 0.0004f);
					Sum += Move[i] * W;
					Total += W;
				}
			}
		}
		return Total > 0.f ? Sum / Total : FVector3f::ZeroVector;
	};
	Mesh->PreEditChange(nullptr);
	for (int32 L = 0; L < Mesh->GetLODNum(); ++L)
	{
		if (!Mesh->HasMeshDescription(L)) continue;
		FMeshDescription* MD = Mesh->GetMeshDescription(L);
		if (!MD) continue;
		Mesh->ModifyMeshDescription(L);
		FSkeletalMeshAttributes Attr(*MD);
		TVertexAttributesRef<FVector3f> Pos = Attr.GetVertexPositions();
		for (const FVertexID V : MD->Vertices().GetElementIDs()) Pos.Set(V, Pos.Get(V) + MoveOf(Pos.Get(V)));
		if (FSkeletalMeshLODInfo* Info = Mesh->GetLODInfo(L))
		{
			Info->BuildSettings.bRecomputeNormals = true;
			Info->BuildSettings.bRecomputeTangents = true;
		}
		USkeletalMesh::FCommitMeshDescriptionParams Params;
		Params.bForceUpdate = true;
		if (!Mesh->CommitMeshDescription(L, Params)) return FString::Printf(TEXT("level %d wouldn't take the shape"), L);
	}
	Mesh->PostEditChange();
	Mesh->MarkPackageDirty();
	return FString();
#else
	return TEXT("editor only");
#endif
}
