#include "WRFallSheet.h"
#include "WRTuning.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

void FWRFallSheet::Add(const TArray<FVector>& Points, int32 Cols, const FVector& Out, const TArray<float>& RowAlpha, float UvLen, float Seed, float Lift, float ColFrom, float ColTo)
{
	const int32 Rows = Cols > 1 ? Points.Num() / Cols : 0;
	if (Rows < 2) return;
	const int32 Start = V.Num();
	// A point of the sheet anywhere across a row (a front sheet takes only the middle of its width).
	const auto At = [&](int32 r, float U)
	{
		const float X = FMath::Clamp(FMath::Lerp(ColFrom, ColTo, U), 0.f, 1.f) * (Cols - 1);
		const int32 c = FMath::Min(FMath::FloorToInt(X), Cols - 2);
		return FMath::Lerp(Points[r * Cols + c], Points[r * Cols + c + 1], X - c);
	};
	float Along = 0.f;
	for (int32 r = 0; r < Rows; ++r)
	{
		if (r > 0) Along += FVector::Dist(At(r, 0.5f), At(r - 1, 0.5f));
		const float A = RowAlpha.IsValidIndex(r) ? FMath::Clamp(RowAlpha[r], 0.f, 1.f) : 1.f;
		for (int32 c = 0; c < Cols; ++c)
		{
			const float U = float(c) / (Cols - 1), E = 0.5f / (Cols - 1);
			const FVector Down = At(FMath::Min(r + 1, Rows - 1), U) - At(FMath::Max(r - 1, 0), U);
			const FVector Across = At(r, FMath::Min(1.f, U + E)) - At(r, FMath::Max(0.f, U - E));
			FVector Nm = FVector::CrossProduct(Across, Down).GetSafeNormal();
			if (Nm.IsNearlyZero()) Nm = Out;
			if (FVector::DotProduct(Nm, Out) < 0.f) Nm = -Nm;
			// (it swells a little in the middle and wavers, so no two sheets lie flat on each other)
			const float Swell = Lift * (1.f + 0.25f * FMath::Sin(r * 0.9f + c * 1.3f + Seed * 5.f));
			V.Add(At(r, U) + Nm * Swell);
			N.Add(Nm);
			UV.Add(FVector2D(U, Along / FMath::Max(50.f, UvLen) + Seed * 0.37f));
			C.Add(FColor(255, 255, 255, uint8(A * 255.f)));
		}
	}
	for (int32 r = 0; r + 1 < Rows; ++r)
	{
		for (int32 c = 0; c + 1 < Cols; ++c)
		{
			const int32 V0 = Start + r * Cols + c;
			T.Append({ V0, V0 + Cols, V0 + 1, V0 + 1, V0 + Cols, V0 + Cols + 1 });
		}
	}
}

UProceduralMeshComponent* FWRFallSheet::Finish(AActor* Owner, float Opacity, float Glow)
{
	if (!Owner || T.Num() == 0 || Owner->GetNetMode() == NM_DedicatedServer) return nullptr;
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, *FWRTuning::Get().Str(TEXT("rivers.fallMaterial"), TEXT("/Game/Terrain/M_SkyFall.M_SkyFall")));
	if (!Base) return nullptr;
	UProceduralMeshComponent* Water = NewObject<UProceduralMeshComponent>(Owner);
	Water->SetupAttachment(Owner->GetRootComponent());
	Water->RegisterComponent();
	Water->CreateMeshSection(0, V, T, N, UV, C, TArray<FProcMeshTangent>(), false);
	UMaterialInstanceDynamic* Mi = UMaterialInstanceDynamic::Create(Base, Owner);
	Mi->SetScalarParameterValue(TEXT("Opacity"), Opacity);
	Mi->SetScalarParameterValue(TEXT("Glow"), Glow);
	Water->SetMaterial(0, Mi);
	Water->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Water->SetCanEverAffectNavigation(false);
	Water->SetCastShadow(false);
	return Water;
}
