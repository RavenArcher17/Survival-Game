// The Ancient forest drawn with Epic's Electric Dreams scans (cooks/wild-answers-1116.md 4.1). See WRForestArt.h.

#include "WRForestArt.h"
#include "WRTuning.h"
#include "WRLand.h"
#include "Components/MeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ObjectKey.h"
#include "Dom/JsonObject.h"

namespace WRForestArtImpl
{
	TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Leafy;

	void Tone(UMaterialInstanceDynamic* L)
	{
		// (from the scan's own values each time, so that wr.Leaves can set them again)
		UMaterialInterface* Own = L->Parent;
		if (!Own) return;
		const float B = WRTune(TEXT("roundIsland.leafBright"), 0.8f), Sat = WRTune(TEXT("roundIsland.leafSaturation"), 0.75f);
		const FLinearColor T(B * WRTune(TEXT("roundIsland.leafRed"), 0.95f), B, B * WRTune(TEXT("roundIsland.leafBlue"), 1.15f));
		const float Thru = WRTune(TEXT("roundIsland.leafThrough"), 0.75f);
		FLinearColor V;
		for (const TCHAR* Name : { TEXT("Albedo Tint"), TEXT("Albedo Tint Leaves") })
			if (Own->GetVectorParameterValue(FHashedMaterialParameterInfo(FName(Name)), V)) L->SetVectorParameterValue(FName(Name), FLinearColor(V.R * T.R, V.G * T.G, V.B * T.B, V.A));
		for (const TCHAR* Name : { TEXT("Albedo Controls"), TEXT("Albedo Controls Leaves") })
			if (Own->GetVectorParameterValue(FHashedMaterialParameterInfo(FName(Name)), V)) L->SetVectorParameterValue(FName(Name), FLinearColor(V.R, V.G * Sat, V.B, V.A));
		if (Own->GetVectorParameterValue(FHashedMaterialParameterInfo(FName(TEXT("Translucency Controls"))), V)) L->SetVectorParameterValue(TEXT("Translucency Controls"), FLinearColor(V.R * Thru, V.G * Sat, V.B, V.A));
		L->SetScalarParameterValue(TEXT("LightInfluence Subsurface Strength"), WRTune(TEXT("roundIsland.leafSubsurface"), 0.55f));
		// (the pack's leaf specular, 1.8, laid a sky-blue sheen over every crown seen from below)
		L->SetScalarParameterValue(TEXT("Specular Leaves"), WRTune(TEXT("roundIsland.leafSpecular"), 0.8f));
	}

#if !UE_BUILD_SHIPPING
	/** wr.Leaves: every scanned leaf toned again from the tuning (after WRTuneSet roundIsland.leaf... ), to compare looks. */
	FAutoConsoleCommand CmdLeaves(TEXT("wr.Leaves"), TEXT("Tone the scanned trees' leaves again from roundIsland.leaf* in the tuning."), FConsoleCommandDelegate::CreateLambda([]
	{
		int32 N = 0;
		for (const TWeakObjectPtr<UMaterialInstanceDynamic>& L : Leafy) if (L.IsValid()) { Tone(L.Get()); ++N; }
		UE_LOG(LogTemp, Log, TEXT("LEAVES toned %d materials"), N);
	}));
#endif

	struct FTable
	{
		bool bLoaded = false;
		TMap<FString, WRForestArt::FKind> Kinds;
	};

	FVector Vec(const TSharedPtr<FJsonObject>& O, const TCHAR* Field)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!O->TryGetArrayField(Field, A) || A->Num() < 3) return FVector::ZeroVector;
		return FVector((*A)[0]->AsNumber(), (*A)[1]->AsNumber(), (*A)[2]->AsNumber());
	}

	const FTable& Table()
	{
		static FTable T;
		if (T.bLoaded) return T;
		T.bLoaded = true;
		const TSharedPtr<FJsonObject> Root = FWRTuning::LoadDataFile(TEXT("forest_art.json"));
		const TSharedPtr<FJsonObject>* Kinds = nullptr;
		if (!Root.IsValid() || !Root->TryGetObjectField(TEXT("kinds"), Kinds)) return T;
		for (const TPair<FString, TSharedPtr<FJsonValue>>& KV : (*Kinds)->Values)
		{
			const TSharedPtr<FJsonObject> O = KV.Value.IsValid() ? KV.Value->AsObject() : nullptr;
			const TArray<TSharedPtr<FJsonValue>>* Meshes = nullptr;
			if (!O.IsValid() || !O->TryGetArrayField(TEXT("meshes"), Meshes) || Meshes->Num() == 0) continue;
			WRForestArt::FKind& K = T.Kinds.Add(KV.Key);
			K.Cull = float(O->GetNumberField(TEXT("cull")));
			O->TryGetBoolField(TEXT("shadow"), K.bShadow);
			double D = 0.0;
			if (O->TryGetNumberField(TEXT("sink"), D)) K.Sink = float(D);
			if (O->TryGetNumberField(TEXT("maxFit"), D)) K.MaxFit = float(D);
			FString Fit;
			K.bFitToKit = !O->TryGetStringField(TEXT("fit"), Fit) || Fit != TEXT("native");
			for (const TSharedPtr<FJsonValue>& V : *Meshes)
			{
				const TSharedPtr<FJsonObject> MO = V.IsValid() ? V->AsObject() : nullptr;
				if (!MO.IsValid()) continue;
				WRForestArt::FMesh& M = K.Meshes.AddDefaulted_GetRef();
				M.Path = MO->GetStringField(TEXT("path"));
				M.Height = FMath::Max(1.f, float(MO->GetNumberField(TEXT("height"))));
				M.MinZ = float(MO->GetNumberField(TEXT("minZ")));
				const TArray<TSharedPtr<FJsonValue>>* Cols = nullptr;
				if (MO->TryGetArrayField(TEXT("colliders"), Cols))
				{
					for (const TSharedPtr<FJsonValue>& CV : *Cols)
					{
						const TSharedPtr<FJsonObject> CO = CV.IsValid() ? CV->AsObject() : nullptr;
						if (!CO.IsValid()) continue;
						FWRTreeCollider& C = M.Colliders.AddDefaulted_GetRef();
						C.A = Vec(CO, TEXT("a"));
						C.B = Vec(CO, TEXT("b"));
						C.Radius = float(CO->GetNumberField(TEXT("r")));
					}
				}
				const TSharedPtr<FJsonObject>* Mats = nullptr;
				if (MO->TryGetObjectField(TEXT("materials"), Mats))
				{
					for (const TPair<FString, TSharedPtr<FJsonValue>>& MV : (*Mats)->Values)
					{
						M.Materials.Add(FCString::Atoi(*MV.Key), MV.Value->AsString());
					}
				}
			}
			if (K.Meshes.Num() == 0) T.Kinds.Remove(KV.Key);
		}
		return T;
	}
}

const WRForestArt::FKind* WRForestArt::Find(const FString& Kind)
{
	return WRForestArtImpl::Table().Kinds.Find(Kind);
}

void WRForestArt::ApplyMaterials(UMeshComponent* C, const FMesh& M)
{
	if (!C) return;
	for (const TPair<int32, FString>& Mat : M.Materials)
	{
		if (UMaterialInterface* Mi = LoadObject<UMaterialInterface>(nullptr, *Mat.Value)) C->SetMaterial(Mat.Key, Mi);
	}
	if (!WRLand::OwnLandMap()) return;
	// (one leaf look per leaf material, shared by every component that draws it)
	static TMap<TObjectKey<UMaterialInterface>, TWeakObjectPtr<UMaterialInstanceDynamic>> Leaves;
	for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot)
	{
		UMaterialInterface* Mi = C->GetMaterial(Slot);
		if (!Mi || Mi->IsA<UMaterialInstanceDynamic>() || !Mi->GetPathName().Contains(TEXT("TwoSided"))) continue;
		UMaterialInstanceDynamic* Lm = Leaves.FindRef(Mi).Get();
		if (!Lm)
		{
			Lm = UMaterialInstanceDynamic::Create(Mi, GetTransientPackage());
			LeafLook(Lm);
			Leaves.Add(Mi, Lm);
		}
		C->SetMaterial(Slot, Lm);
	}
}

void WRForestArt::LeafLook(UMaterialInstanceDynamic* L)
{
	if (!L) return;
	WRForestArtImpl::Tone(L);
#if !UE_BUILD_SHIPPING
	WRForestArtImpl::Leafy.RemoveAll([](const TWeakObjectPtr<UMaterialInstanceDynamic>& P) { return !P.IsValid(); });
	WRForestArtImpl::Leafy.Add(L);
#endif
}

void WRForestArt::GiantCrown(AActor* Owner, USceneComponent* Attach, UStaticMeshComponent* Kit, FName Species, int32 Variant, const FTransform& Where)
{
	if (!Owner || !Attach || !Kit || !WRLand::OwnLandMap()) return;
	const FBox Box = WRTreeKit::CrownBox(Species, Variant);
	UMaterialInterface* Far = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Wildreach/Materials/M_TreeKitLeafFar.M_TreeKitLeafFar"));
	UMaterialInterface* HiddenM = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Hidden.M_Hidden"));
	if (!Box.IsValid || !Far || !HiddenM) return;
	struct FChunk { UStaticMesh* Mesh; float H, W; };
	TArray<FChunk> Chunks;
	for (const TCHAR* Name : { TEXT("Forest_02"), TEXT("Forest_08"), TEXT("Forest_01") })
	{
		if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Megascans/3D_Plants/EuropeanHornbeam/Geometry/SimpleWind/SM_EuropeanHornbeam_%s.SM_EuropeanHornbeam_%s"), Name, Name)))
		{
			const FBox B = M->GetBoundingBox();
			Chunks.Add({ M, float(B.Max.Z - B.Min.Z), float(FMath::Max(B.Max.X - B.Min.X, B.Max.Y - B.Min.Y)) });
		}
	}
	if (Chunks.Num() == 0) return;
	// The kit's leaves from far off only (as the dressing's giants: AWRDressing::GiantCrowns).
	const float FadeStart = WRTune(TEXT("forestWorld.giantCrownNear"), 160.f) * 100.f, FadeLen = WRTune(TEXT("forestWorld.giantCrownFade"), 50.f) * 100.f;
	UMaterialInstanceDynamic* FarMi = UMaterialInstanceDynamic::Create(Far, Owner);
	FarMi->SetScalarParameterValue(TEXT("FadeStart"), FadeStart);
	FarMi->SetScalarParameterValue(TEXT("FadeLength"), FadeLen);
	const float FarTint = WRTune(TEXT("forestWorld.giantFarTint"), 0.72f);
	FarMi->SetVectorParameterValue(TEXT("Tint"), FLinearColor(FarTint, FarTint * 0.84f, FarTint * 0.86f));
	Kit->SetMaterial(1, FarMi);
	Kit->bAffectDistanceFieldLighting = false;
	Kit->MarkRenderStateDirty();
	// The leaves: the hornbeams' beech colour, brightened, the sun let through, still (the scans' wind on a crown blown up
	// several times threw its leaves about edge-on).
	UMaterialInterface* Deep = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Megascans/3D_Plants/EuropeanHornbeam/Materials/SimpleWind/MI_EuropeanHornbeam_TwoSided_ColorVar_04.MI_EuropeanHornbeam_TwoSided_ColorVar_04"));
	static TWeakObjectPtr<UMaterialInstanceDynamic> Leaves;
	// The dome through the kit crown's box: one mass over the middle, a ring of five round it, four wider and lower.
	const FVector Sc = Where.GetScale3D();
	const FVector C = Where.TransformPosition(Box.GetCenter());
	const float R = float(FMath::Min(Box.GetExtent().X * Sc.X, Box.GetExtent().Y * Sc.Y)), Hz = float(Box.GetExtent().Z * Sc.Z);
	struct FSlot { float Out, Up, Wide; };
	static const FSlot Dome[] = { { 0.f, 0.45f, 0.95f }, { 0.5f, 0.2f, 0.85f }, { 0.5f, 0.2f, 0.85f }, { 0.5f, 0.2f, 0.85f }, { 0.5f, 0.2f, 0.85f }, { 0.5f, 0.2f, 0.85f },
		{ 0.8f, -0.2f, 0.75f }, { 0.8f, -0.2f, 0.75f }, { 0.8f, -0.2f, 0.75f }, { 0.8f, -0.2f, 0.75f } };
	const float Cull = (FadeStart + FadeLen) / WRTune(TEXT("world.decorationDistanceScale"), 2.5f) + 2000.f;
	const float A0 = float(GetTypeHash(C.GridSnap(100.f)) % 360u);
	for (int32 k = 0; k < UE_ARRAY_COUNT(Dome); ++k)
	{
		const FSlot& S = Dome[k];
		const int32 Ring = k == 0 ? 0 : k < 6 ? 1 : 2, InRing = k == 0 ? 0 : k < 6 ? k - 1 : k - 6, OfRing = Ring == 1 ? 5 : 4;
		const float A = FMath::DegreesToRadians(A0 + 360.f * InRing / OfRing + (Ring == 2 ? 45.f : 0.f));
		const FChunk& Ch = Chunks[(k + Variant) % Chunks.Num()];
		const float Scale = S.Wide * R * 2.f / FMath::Max(1.f, Ch.W);
		// (the scan's leaves are its top two-thirds: their middle ~0.62 of its height over its foot)
		const FVector Mid = C + FVector(FMath::Cos(A) * S.Out * R, FMath::Sin(A) * S.Out * R, S.Up * Hz);
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(Owner);
		M->SetStaticMesh(Ch.Mesh);
		M->SetupAttachment(Attach);
		M->SetUsingAbsoluteLocation(true);
		M->SetUsingAbsoluteRotation(true);
		M->SetUsingAbsoluteScale(true);
		M->SetWorldTransform(FTransform(FRotator(0.f, FMath::RadiansToDegrees(A) + 137.f * k, 0.f), Mid - FVector(0, 0, 0.62f * Ch.H * Scale), FVector(Scale)));
		for (int32 Slot = 0; Slot < M->GetNumMaterials(); ++Slot)
		{
			UMaterialInterface* Mi = M->GetMaterial(Slot);
			if (!Mi || !Mi->GetPathName().Contains(TEXT("TwoSided"))) { M->SetMaterial(Slot, HiddenM); continue; }
			UMaterialInstanceDynamic* L = Leaves.Get();
			if (!L)
			{
				L = UMaterialInstanceDynamic::Create(Deep ? Deep : Mi, GetTransientPackage());
				LeafLook(L);
				for (const TCHAR* Wn : { TEXT("Wind Noise Strength"), TEXT("Wind Gust Strength"), TEXT("Wind Gust Noise Strength"), TEXT("Animation Gradient") }) L->SetScalarParameterValue(Wn, 0.f);
				Leaves = L;
			}
			M->SetMaterial(Slot, L);
		}
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCanEverAffectNavigation(false);
		M->SetCastShadow(k == 0);
		M->SetCullDistance(Cull);
		M->RegisterComponent();
	}
}

FTransform WRForestArt::Place(const FKind& K, const FMesh& M, const FVector& Ground, float Yaw, float Scale, float KitHeight, const FVector& Normal)
{
	float S = Scale;
	if (K.bFitToKit)
	{
		// The height the generator wanted (its scale x the kit species' reference height), from this scan's own height,
		// no more than MaxFit x the scan (a scan blown far past its size shows: leaves the size of plates).
		S = Scale * KitHeight / M.Height;
		if (K.MaxFit > 0.f) S = FMath::Min(S, K.MaxFit);
	}
	S = FMath::Max(S, 0.05f);
	// Stood on its base (the scan's lowest point at the ground), pressed in by Sink of its drawn height.
	const FQuat Q = Normal.Equals(FVector::UpVector, 1e-3)
		? FRotator(0.f, Yaw, 0.f).Quaternion()
		: FRotationMatrix::MakeFromZX(Normal.GetSafeNormal(), FRotator(0.f, Yaw, 0.f).Vector()).ToQuat();
	const FVector Up = Q.GetUpVector();
	return FTransform(Q, Ground + Up * ((-M.MinZ - K.Sink * M.Height) * S), FVector(S));
}
