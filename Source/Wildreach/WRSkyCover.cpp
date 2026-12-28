// The Sky islands' grass near the view (look round 12-03): the tops' turf, their wildflowers, the beds' flax and cloudberry
// and the grass in a temple's joints, grown in cells round the camera on the islands within reach and dropped as it goes
// (the round island grows its meadow the same way, AWRRoundIsland::StepCover: built at load for every top it would be a
// million clumps). What grows where is the top's own model (WRSkyTop), so the grass keeps off the paths the ground shows.

#include "WRSkyWorld.h"
#include "WRGroundCover.h"
#include "WRSkyTop.h"
#include "WRSkyIsleTypes.h"
#include "WRTuning.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace WRSkyCoverImpl
{
	float Tc(const TCHAR* Key, float Def) { return FWRTuning::Get().Num(Key, Def); }

	/** A zone's grass (the MW pack's colour correction multiplies its own blades): the Lift Steps' wind-combed silver-green,
	 *  the gardens' lusher green, the bridges' thin dry grass, the shrines' cold pale green, the Undercloud's wet dark. */
	FLinearColor GrassTint(TCHAR Zone)
	{
		switch (Zone)
		{
		case '2': return FLinearColor(0.095f, 0.16f, 0.05f);
		case '3': return FLinearColor(0.15f, 0.15f, 0.08f);
		case '4': return FLinearColor(0.15f, 0.17f, 0.11f);
		case '5': return FLinearColor(0.06f, 0.09f, 0.05f);
		default: return FLinearColor(0.11f, 0.155f, 0.075f);
		}
	}

	/** One instanced part of a cell, on the island's actor (so it rides its drift). Tinted: M_BuildTinted's ten custom floats. */
	UInstancedStaticMeshComponent* Part(AActor* A, UStaticMesh* Mesh, UMaterialInterface* Mat, float Cull, bool bShadow, bool bTinted)
	{
		UInstancedStaticMeshComponent* P = NewObject<UInstancedStaticMeshComponent>(A);
		P->SetStaticMesh(Mesh);
		if (Mat) P->SetMaterial(0, Mat);
		P->SetupAttachment(A->GetRootComponent());
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->SetCanEverAffectNavigation(false);
		P->SetCastShadow(bShadow);
		P->SetCullDistances(0, int32(Cull));
		if (bTinted) P->SetNumCustomDataFloats(10);
		P->RegisterComponent();
		return P;
	}
	void Tinted(UInstancedStaticMeshComponent* P, const TArray<FTransform>& Xf, const TArray<FLinearColor>& Col, float Rough)
	{
		P->AddInstances(Xf, false, false, false);
		for (int32 i = 0; i < Xf.Num(); ++i)
		{
			// M_BuildTinted: shade, grain axis (up), brightness, colour, metallic, roughness, glow, pattern (smooth).
			const float Data[10] = { 0.5f, 2.f, 1.f, Col[i].R, Col[i].G, Col[i].B, 0.f, Rough, 0.f, 3.f };
			P->SetCustomData(i, Data, i == Xf.Num() - 1);
		}
	}
}

TArray<UStaticMesh*> UWRSkyWorld::SkyGrass()
{
	if (!bGrassLoaded)
	{
		bGrassLoaded = true;
		for (const TCHAR* C : { TEXT("A"), TEXT("B"), TEXT("C"), TEXT("D") })
		{
			if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/MWLandscapeAutoMaterial/Meshes/Plants/SM_MWAM_Grass%s.SM_MWAM_Grass%s"), C, C))) GrassMeshes.Add(M);
		}
		if (GrassMeshes.Num() != 4) GrassMeshes.Reset();
	}
	TArray<UStaticMesh*> Out;
	for (const TObjectPtr<UStaticMesh>& M : GrassMeshes) Out.Add(M.Get());
	return Out;
}

UMaterialInterface* UWRSkyWorld::SkyGrassLook(TCHAR Zone, bool bNear)
{
	using namespace WRSkyCoverImpl;
	const int32 Key = int32(Zone) * 2 + (bNear ? 1 : 0);
	if (const TObjectPtr<UMaterialInstanceDynamic>* Have = GrassLooks.Find(Key)) return Have->Get();
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/MWLandscapeAutoMaterial/Materials/Plants/MTL_MWAM_PlantsGrass.MTL_MWAM_PlantsGrass"));
	if (!Base) return nullptr;
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, this);
	M->SetVectorParameterValue(TEXT("MW_BaseColorCorrection"), GrassTint(Zone));
	// (the pack fades its grass out near the camera's reach: the view's cells fade before their edge, a lip's fringe not
	// until its part is culled)
	const float Range = Tc(TEXT("skyWorld.cover.range"), 5500.f);
	M->SetScalarParameterValue(TEXT("MW_CameraFadeOffset"), bNear ? Range - 1700.f : 1.0e6f);
	M->SetScalarParameterValue(TEXT("MW_CameraFadeRange"), 1500.f);
	GrassLooks.Add(Key, M);
	return M;
}

UMaterialInstanceDynamic* UWRSkyWorld::SkyDecorLook(FName Key, UMaterialInterface* Base, bool& bOutNew)
{
	bOutNew = false;
	if (const TObjectPtr<UMaterialInstanceDynamic>* Have = DecorLooks.Find(Key)) return Have->Get();
	if (!Base) return nullptr;
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, this);
	DecorLooks.Add(Key, M);
	bOutNew = true;
	return M;
}

void UWRSkyWorld::StepCover()
{
	using namespace WRSkyCoverImpl;
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer) return;
	const APlayerController* PC = World->GetFirstPlayerController();
	if (!PC || !PC->PlayerCameraManager) return;
	// The round island's own ground cover grows here too, blade by blade in the top's own colours (12-28: the old pack's dark
	// clumps stood on a flat green). Without it (the old map) the clumps are still what grows.
	AWRGroundCover* Cover = AWRGroundCover::Find(World);
	const TArray<UStaticMesh*> Grass = Cover ? TArray<UStaticMesh*>() : SkyGrass();
	if (!Cover && Grass.Num() != 4) return;
	const FVector View = PC->PlayerCameraManager->GetCameraLocation();
	const float Cell = Tc(TEXT("skyWorld.cover.cell"), 1400.f), Range = Cover ? Tc(TEXT("groundCover.range"), 68.f) * 100.f : Tc(TEXT("skyWorld.cover.range"), 5500.f);
	const FWRSkyIsleData& D = FWRSkyIsleData::Get();

	// The cells wanted: on every built island within reach of the view (its top within Range), their middles within reach.
	TSet<FIntVector> Want;
	TArray<TPair<float, FIntVector>> Todo;
	for (const FWRSkyIsleData::FIsland& I : D.Islands)
	{
		const FVector C = I.Now();
		const float Dz = View.Z - (C.Z + I.Dome() * 0.5f);
		if (FMath::Abs(Dz) > Range) continue;
		if (FVector2D::Distance(FVector2D(View), FVector2D(C)) > I.R() * 1.05f + Range) continue;
		const TWeakObjectPtr<AWRSkyScenery>* Act = IslandActors.Find(I.Id);
		if (!Act || !Act->IsValid()) continue;
		const FVector2D Lv = WRSkyTop::HomeLocal(I, View - WRSkyIsles::DriftOf(I.Index));
		const float Reach = FMath::Sqrt(FMath::Max(0.f, Range * Range - Dz * Dz));
		const int32 X0 = FMath::FloorToInt((Lv.X - Reach) / Cell), X1 = FMath::FloorToInt((Lv.X + Reach) / Cell);
		const int32 Y0 = FMath::FloorToInt((Lv.Y - Reach) / Cell), Y1 = FMath::FloorToInt((Lv.Y + Reach) / Cell);
		for (int32 y = Y0; y <= Y1; ++y) for (int32 x = X0; x <= X1; ++x)
		{
			const FVector2D Mid = (FVector2D(x, y) + FVector2D(0.5f, 0.5f)) * Cell;
			const float Dd = FVector2D::Distance(Mid, Lv);
			if (Dd > Reach + Cell * 0.71f) continue;
			if (WRSkyTop::RhoOf(I, Mid) > 1.f + Cell * 0.75f / FMath::Max(1.f, I.RMin())) continue;
			const FIntVector K(I.Index, x, y);
			Want.Add(K);
			FCoverCell* Have = CoverCells.Find(K);
			if (!Have) Todo.Emplace(Dd, K);
			else if (Have->Patches.Num())
			{
				const int32 Lod = AWRGroundCover::LodFor(FMath::Sqrt(Dd * Dd + Dz * Dz) / 100.f, Have->Lod);
				if (Lod != Have->Lod)
				{
					Have->Lod = Lod;
					for (TWeakObjectPtr<UInstancedStaticMeshComponent>& P : Have->Patches) if (P.IsValid()) P->SetForcedLodModel(Lod + 1);
				}
			}
		}
	}
	for (auto It = CoverCells.CreateIterator(); It; ++It)
	{
		if (Want.Contains(It.Key())) continue;
		for (TWeakObjectPtr<UInstancedStaticMeshComponent>& P : It.Value().Parts) if (P.IsValid()) P->DestroyComponent();
		for (TWeakObjectPtr<UInstancedStaticMeshComponent>& P : It.Value().Patches) if (P.IsValid()) P->DestroyComponent();
		It.RemoveCurrent();
	}
	if (Todo.Num() == 0) return;
	// Nearest first, a few a frame.
	Todo.Sort([](const TPair<float, FIntVector>& A, const TPair<float, FIntVector>& B) { return A.Key < B.Key; });
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Disc = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* Tint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Building/M_BuildTinted.M_BuildTinted"));
	const int32 Budget = FMath::Max(1, int32(Tc(TEXT("skyWorld.cover.perFrame"), 3.f)));
	const float Density = Tc(TEXT("skyWorld.cover.density"), 0.9f);
	for (int32 t = 0; t < Todo.Num() && t < Budget; ++t)
	{
		const FIntVector K = Todo[t].Value;
		const FWRSkyIsleData::FIsland& I = D.Islands[K.X];
		AWRSkyScenery* A = IslandActors.FindRef(I.Id).Get();
		FCoverCell& Out = CoverCells.Add(K);
		if (!A) continue;
		const FTransform Xf = A->GetActorTransform();
		const float BaseZ = float(A->GetActorLocation().Z);
		const auto ZAt = [&](const FVector2D& L) { return I.TopZ(Xf.TransformPosition(FVector(L, 0.f))) - BaseZ; };
		FRandomStream Rs(int32(HashCombine(GetTypeHash(I.Seed * 131 + K.Y * 92821), GetTypeHash(K.Z * 68917))));
		const FVector2D Origin = FVector2D(K.Y, K.Z) * Cell;
		// The wind combs the grass west (its yaw in the island's frame).
		const float Down = 180.f - I.Yaw;
		TArray<FTransform> Clump[4], Stems, Heads;
		TArray<FLinearColor> StemC, HeadC;
		float MeshH[4];
		for (int32 m = 0; m < Grass.Num(); ++m) { const FBox B = Grass[m]->GetBoundingBox(); MeshH[m] = FMath::Max(10.f, float(B.Max.Z - B.Min.Z)); }
		const float GrassH0 = I.Zone == '4' ? 28.f : I.Zone == '3' ? 30.f : I.Zone == '5' ? 45.f : 38.f;
		const int32 Tries = int32(Cell * Cell / 10000.f * Density * 1.4f);
		AWRGroundCover::FPatchSet Set;
		const FName Row(*FString::Printf(TEXT("sky_%c"), I.Zone));
		if (Cover)
		{
			Cover->GrowOn(Set, Row, Origin, Cell, int32(HashCombine(GetTypeHash(I.Seed * 131 + K.Y * 92821), GetTypeHash(K.Z * 68917 + 7))), [&](const FVector2D& L)
			{
				AWRGroundCover::FSpot P;
				const WRSkyTop::FSample S = WRSkyTop::RhoOf(I, L) > 0.985f ? WRSkyTop::FSample() : WRSkyTop::At(I, L);
				P.bNo = S.bWater || S.Paved > 0.5f || S.Bed == 0 || WRSkyTop::RhoOf(I, L) > 0.985f;
				P.Col = S.Col;
				for (int32 k = 0; k < 6; ++k) P.Layers[k] = S.Layers[k];
				P.Grass = S.Bed == 1 ? 0.f : FMath::Clamp(S.Grass * (1.f - S.Path) * (S.bBank || S.Bed == 2 ? 1.4f : 1.15f), 0.f, 1.f);
				P.Flowers = S.Flowers * (1.f - S.Path);
				P.Petal = S.Petal * 0.8f;
				return P;
			}, ZAt);
		}
		for (int32 n = 0; n < Tries; ++n)
		{
			const FVector2D L = Origin + FVector2D(Rs.FRand(), Rs.FRand()) * Cell;
			if (WRSkyTop::RhoOf(I, L) > 0.985f) continue;
			const WRSkyTop::FSample S = WRSkyTop::At(I, L);
			if (S.bWater) continue;
			const FVector Root(L, ZAt(L) - 2.f);
			const float Roll = Rs.FRand();
			const auto AddClump = [&](float H, float Lean)
			{
				if (Cover)
				{
					// (in a temple's joints, a cloudberry bed's leaves: a small tuft, a low mat)
					const bool bMat = S.Bed == 1;
					const float Sz = bMat ? Rs.FRandRange(0.7f, 1.2f) : H / 60.f;
					const FLinearColor C = S.Col * 0.5f;
					Set.Add(bMat ? AWRGroundCover::Mat : AWRGroundCover::Tussock, Rs.RandHelper(3), FTransform(FQuat(FVector::UpVector, Rs.FRand() * 2.f * PI), Root + FVector(0.f, 0.f, 1.f), FVector(bMat ? Sz : Sz * 0.7f, bMat ? Sz : Sz * 0.7f, Sz)),
						bMat ? FLinearColor(0.05f, 0.10f, 0.03f) : FLinearColor(C.R * 0.6f, C.G * 0.8f, C.B * 0.5f), FLinearColor(0.20f, 0.20f, 0.09f), 0.3f);
					return;
				}
				const int32 Mi = Rs.RandHelper(4);
				const FQuat Q = FRotator(-Lean, Down + Rs.FRandRange(-30.f, 30.f), 0.f).Quaternion() * FQuat(FVector::UpVector, Rs.FRand() * 2.f * PI);
				Clump[Mi].Emplace(Q, Root, FVector(H / MeshH[Mi]) * FVector(1.f, 1.f, Rs.FRandRange(0.85f, 1.2f)));
			};
			// A temple's court: tufts in its joints only.
			if (S.Paved > 0.5f)
			{
				float Joint = 0.f;
				WRSkyTop::SlabAt(L, &Joint);
				if (Joint < 9.f && Roll < 0.85f) AddClump(GrassH0 * Rs.FRandRange(0.5f, 0.9f), 6.f);
				continue;
			}
			// The beds: flax (thin stems, small sky-blue flowers), cloudberry (low round leaves, amber berries).
			if (S.Bed == 0 && Roll < 0.6f)
			{
				const int32 Ns = 4 + Rs.RandHelper(4);
				for (int32 b = 0; b < Ns; ++b)
				{
					const float H = Rs.FRandRange(50.f, 85.f);
					const FRotator R(Rs.FRandRange(-10.f, 4.f), Down + Rs.FRandRange(-40.f, 40.f), 0.f);
					const FVector Off(Rs.FRandRange(-12.f, 12.f), Rs.FRandRange(-12.f, 12.f), 0.f);
					Stems.Emplace(R, Root + Off + R.RotateVector(FVector(0.f, 0.f, H * 0.5f)), FVector(0.8f, 0.8f, H) / 100.f);
					StemC.Add(FLinearColor(0.07f, 0.11f, 0.06f) * Rs.FRandRange(0.85f, 1.15f));
					const float Hd = Rs.FRandRange(2.8f, 4.2f);
					Heads.Emplace(FRotator(Rs.FRandRange(-30.f, 30.f), Rs.FRand() * 360.f, 0.f), Root + Off + R.RotateVector(FVector(0.f, 0.f, H)), FVector(Hd, Hd, 0.8f) / 100.f);
					HeadC.Add(FLinearColor(0.16f, 0.28f, 0.78f) * Rs.FRandRange(0.85f, 1.1f));
				}
				continue;
			}
			if (S.Bed == 1 && Roll < 0.6f)
			{
				// A low leafy mat (the grass, short and spread) with amber berries standing out of it (round leaf discs read
				// as coins from above).
				AddClump(GrassH0 * Rs.FRandRange(0.45f, 0.7f), Rs.FRandRange(2.f, 8.f));
				const int32 Nb = 2 + Rs.RandHelper(4);
				for (int32 b = 0; b < Nb; ++b)
				{
					const FVector Off(Rs.FRandRange(-18.f, 18.f), Rs.FRandRange(-18.f, 18.f), Rs.FRandRange(12.f, 20.f));
					Stems.Emplace(FRotator::ZeroRotator, Root + Off * FVector(1.f, 1.f, 0.5f), FVector(0.7f, 0.7f, Off.Z) / 100.f);
					StemC.Add(FLinearColor(0.06f, 0.09f, 0.04f));
					const float Br = Rs.FRandRange(2.6f, 3.6f);
					Heads.Emplace(FRotator::ZeroRotator, Root + Off, FVector(Br, Br, Br) / 100.f);
					HeadC.Add(FLinearColor(0.78f, 0.36f, 0.05f) * Rs.FRandRange(0.85f, 1.1f));
				}
				continue;
			}
			if (Cover) continue;   // (its grass and flowers are the cover's, above)
			// Wildflowers: a few thin stems, each with its head, one colour to the clump.
			if (S.Flowers > 0.05f && Roll < S.Flowers * 0.4f)
			{
				const int32 Ns = 3 + Rs.RandHelper(5);
				for (int32 b = 0; b < Ns; ++b)
				{
					const float H = Rs.FRandRange(12.f, I.Zone == '4' ? 20.f : 34.f);
					const FRotator R(Rs.FRandRange(0.f, 18.f), Rs.FRand() * 360.f, 0.f);
					const FVector Off(Rs.FRandRange(-14.f, 14.f), Rs.FRandRange(-14.f, 14.f), 0.f);
					Stems.Emplace(R, Root + Off + R.RotateVector(FVector(0.f, 0.f, H * 0.5f)), FVector(1.2f, 0.8f, H) / 100.f);
					StemC.Add(FLinearColor(0.05f, 0.12f, 0.03f));
					const float Hd = Rs.FRandRange(3.5f, 6.5f);
					Heads.Emplace(FRotator(Rs.FRandRange(-25.f, 25.f), Rs.FRand() * 360.f, 0.f), Root + Off + R.RotateVector(FVector(0.f, 0.f, H)), FVector(Hd, Hd, 1.2f) / 100.f);
					HeadC.Add(S.Petal * Rs.FRandRange(0.8f, 1.0f) * 0.8f);
				}
				continue;
			}
			// The turf's grass, combed downwind; ranker on a terrace's banks and in the dug beds gone to weeds.
			if (Roll < S.Grass)
			{
				const float H = GrassH0 * (S.bBank || S.Bed == 2 ? 1.6f : 1.f) * Rs.FRandRange(0.7f, 1.35f);
				AddClump(H, Rs.FRandRange(4.f, 18.f));
			}
		}
		const float Cull = Range + Cell;
		if (Cover)
		{
			Out.Lod = AWRGroundCover::LodFor(Todo[t].Key / 100.f, -1);
			Cover->Put(Set, A, Out.Lod, Cull, Out.Patches);
		}
		UMaterialInterface* GrassLook = Cover ? nullptr : SkyGrassLook(I.Zone, true);
		for (int32 m = 0; m < 4; ++m)
		{
			if (Clump[m].Num() == 0) continue;
			UInstancedStaticMeshComponent* P = Part(A, Grass[m], GrassLook, Cull, true, false);
			P->AddInstances(Clump[m], false, false, false);
			Out.Parts.Add(P);
		}
		if (Tint && Cube && Stems.Num())
		{
			UInstancedStaticMeshComponent* P = Part(A, Cube, Tint, Cull, false, true);
			Tinted(P, Stems, StemC, 0.9f);
			Out.Parts.Add(P);
		}
		if (Tint && Disc && Heads.Num())
		{
			UInstancedStaticMeshComponent* P = Part(A, Disc, Tint, Cull, false, true);
			Tinted(P, Heads, HeadC, 0.75f);
			Out.Parts.Add(P);
		}
	}
}
