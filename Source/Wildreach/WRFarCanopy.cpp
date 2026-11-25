#include "WRFarCanopy.h"
#include "Wildreach.h"
#include "WRLand.h"
#include "WRTuning.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Engine/World.h"

AWRFarCanopy::AWRFarCanopy()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AWRFarCanopy::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer) return;
	const double T0 = FPlatformTime::Seconds();
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *FPaths::Combine(FWRTuning::DataDir(), TEXT("wildreach_canopy.json")))) return;
	TSharedPtr<FJsonObject> J;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid()) return;
	FString Map, File;
	J->TryGetStringField(TEXT("map"), Map);
	J->TryGetStringField(TEXT("file"), File);
	if (Map != WRLand::CurrentMap()) return;
	const FWRLandDef* Land = nullptr;
	for (const FWRLandDef& D : WRLand::All()) if (D.bHeightfield && D.Map == Map) Land = &D;
	if (!Land) return;
	const int32 W = J->GetIntegerField(TEXT("width")), H = J->GetIntegerField(TEXT("height"));
	const float Cell = J->GetNumberField(TEXT("cell")), X0 = J->GetNumberField(TEXT("x0")), Y0 = J->GetNumberField(TEXT("y0"));
	const float Units = J->GetNumberField(TEXT("unitsPerMetre")), Offset = J->GetNumberField(TEXT("offset"));
	TArray<uint8> Packed, Raw;
	if (W < 2 || H < 2 || !FFileHelper::LoadFileToArray(Packed, *FPaths::Combine(FWRTuning::DataDir(), TEXT("lands"), File))) return;
	Raw.SetNumUninitialized(W * H * 3);
	if (!FCompression::UncompressMemory(NAME_Zlib, Raw.GetData(), Raw.Num(), Packed.GetData(), Packed.Num()))
	{
		UE_LOG(LogWildreach, Error, TEXT("FAR CANOPY: %s would not unpack"), *File);
		return;
	}
	const uint16* Tops = reinterpret_cast<const uint16*>(Raw.GetData());
	const uint8* Kinds = Raw.GetData() + W * H * 2;
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_FarCanopy.M_FarCanopy"));
	if (!Base)
	{
		UE_LOG(LogWildreach, Warning, TEXT("FAR CANOPY: /Game/Terrain/M_FarCanopy is missing (Tools/terrain/build_terrain_materials.py, WR_MATERIALS=farcanopy)"));
		return;
	}
	UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Base, this);
	Mat->SetScalarParameterValue(TEXT("FadeStart"), WRTune(TEXT("canopy.fadeStart"), 500.f) * 100.f);
	Mat->SetScalarParameterValue(TEXT("FadeLength"), WRTune(TEXT("canopy.fadeLength"), 150.f) * 100.f);

	// Each kind's crowns as they read from far off (linear colour): broadleaf, alder (lighter), holly (dark), cypress
	// (grey-green, its moss), mangrove (deep).
	static const FLinearColor KindColour[] = { FLinearColor(0.03f, 0.045f, 0.022f), FLinearColor(0.034f, 0.052f, 0.022f), FLinearColor(0.04f, 0.06f, 0.026f),
		FLinearColor(0.022f, 0.036f, 0.018f), FLinearColor(0.04f, 0.048f, 0.03f), FLinearColor(0.024f, 0.04f, 0.02f) };
	const float SkirtDrop = WRTune(TEXT("canopy.skirtOverGround"), 1.5f), Under = WRTune(TEXT("canopy.under"), 1.2f);
	const auto Top = [&](int32 I, int32 Jc) -> float
	{
		if (I < 0 || Jc < 0 || I >= W || Jc >= H) return -1e9f;
		const uint16 V = Tops[Jc * W + I];
		return V == 0 ? -1e9f : float(V) / Units - Offset;
	};
	const auto Hash = [](int32 A, int32 B) { uint32 X = uint32(A) * 0x9e3779b9u ^ uint32(B) * 0x85ebca6bu; X ^= X >> 15; X *= 0x2c1b3c6du; X ^= X >> 13; return float(X & 0xffff) / 65535.f; };
	// A vertex at each cell's centre: a crowned cell's top (a little under it, inside the crowns), or a skirt vertex
	// down at the ground where an empty cell touches a crowned one; else none.
	const int32 TileN = 64;
	int32 Tris = 0;
	for (int32 Ty = 0; Ty * TileN < H - 1; ++Ty) for (int32 Tx = 0; Tx * TileN < W - 1; ++Tx)
	{
		const int32 I0 = Tx * TileN, J0 = Ty * TileN, NI = FMath::Min(TileN, W - 1 - I0) + 1, NJ = FMath::Min(TileN, H - 1 - J0) + 1;
		TArray<FVector> V;
		TArray<int32> Index, Tri;
		TArray<FVector> Nrm;
		TArray<FColor> Col;
		TArray<float> Hz;
		Index.Init(-1, NI * NJ);
		Hz.Init(0.f, NI * NJ);
		bool bAny = false;
		for (int32 b = 0; b < NJ; ++b) for (int32 a = 0; a < NI; ++a)
		{
			const int32 I = I0 + a, Jc = J0 + b;
			float Z = Top(I, Jc);
			uint8 K = 0;
			bool bSkirt = false;
			if (Z > -1e8f) { Z -= Under; K = Kinds[Jc * W + I]; bAny = true; }
			else
			{
				for (int32 dj = -1; dj <= 1 && !bSkirt; ++dj) for (int32 di = -1; di <= 1; ++di) if (Top(I + di, Jc + dj) > -1e8f) { bSkirt = true; K = Kinds[(Jc + dj) * W + I + di]; break; }
				if (!bSkirt) continue;
			}
			const FVector2D M(X0 + (I + 0.5f) * Cell, Y0 + (Jc + 0.5f) * Cell);
			if (bSkirt) Z = Land->Height(M) + SkirtDrop;
			Index[b * NI + a] = V.Num();
			Hz[b * NI + a] = Z;
			V.Add(Land->ToWorld(M, Z) - GetActorLocation());
			const float Shade = bSkirt ? 0.4f : 0.8f + 0.4f * Hash(I, Jc);
			Col.Add((KindColour[FMath::Min<int32>(K, 5)] * Shade).ToFColor(false));
		}
		if (!bAny) continue;
		for (int32 b = 0; b + 1 < NJ; ++b) for (int32 a = 0; a + 1 < NI; ++a)
		{
			const int32 A = Index[b * NI + a], B = Index[b * NI + a + 1], C = Index[(b + 1) * NI + a], D = Index[(b + 1) * NI + a + 1];
			if (A < 0 || B < 0 || C < 0 || D < 0) continue;
			// (a quad of four skirt vertices is the ground itself: none)
			if (Top(I0 + a, J0 + b) < -1e8f && Top(I0 + a + 1, J0 + b) < -1e8f && Top(I0 + a, J0 + b + 1) < -1e8f && Top(I0 + a + 1, J0 + b + 1) < -1e8f) continue;
			Tri.Append({ A, C, B, B, C, D });
		}
		if (Tri.Num() == 0) continue;
		// Normals from the neighbours' heights (up where there are none).
		Nrm.SetNum(V.Num());
		for (int32 b = 0; b < NJ; ++b) for (int32 a = 0; a < NI; ++a)
		{
			const int32 Vi = Index[b * NI + a];
			if (Vi < 0) continue;
			const auto Hat = [&](int32 aa, int32 bb) { aa = FMath::Clamp(aa, 0, NI - 1); bb = FMath::Clamp(bb, 0, NJ - 1); return Index[bb * NI + aa] >= 0 ? Hz[bb * NI + aa] : Hz[b * NI + a]; };
			const float Dx = (Hat(a + 1, b) - Hat(a - 1, b)) / (2.f * Cell), Dy = (Hat(a, b + 1) - Hat(a, b - 1)) / (2.f * Cell);
			Nrm[Vi] = FVector(-Dx, -Dy, 1.f).GetSafeNormal();
		}
		UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(this);
		Mesh->SetupAttachment(RootComponent);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCastShadow(false);
		Mesh->bAffectDistanceFieldLighting = false;
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->CreateMeshSection(0, V, Tri, Nrm, TArray<FVector2D>(), Col, TArray<FProcMeshTangent>(), false);
		Mesh->SetMaterial(0, Mat);
		Mesh->RegisterComponent();
		Tiles.Add(Mesh);
		Tris += Tri.Num() / 3;
	}
	UE_LOG(LogWildreach, Log, TEXT("FAR CANOPY: %d tiles, %d triangles over %d x %d cells of %.0f m (%.1f ms)"), Tiles.Num(), Tris, W, H, Cell, (FPlatformTime::Seconds() - T0) * 1000.0);
}
