#include "WRRiver.h"
#include "Wildreach.h"
#include "WRLand.h"
#include "WRTuning.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace WRRiverImpl
{
	FLinearColor Col(const FString& Path, const FLinearColor& Fallback)
	{
		TArray<FString> P;
		FWRTuning::Get().Str(*Path, TEXT("")).ParseIntoArray(P, TEXT(","));
		return P.Num() >= 3 ? FLinearColor(FCString::Atof(*P[0]), FCString::Atof(*P[1]), FCString::Atof(*P[2])) : Fallback;
	}

	float GroundZ(const FVector& P, float Fallback)
	{
		float Z = 0.f;
		return WRLand::GroundUnder(P, Z) ? Z : Fallback;
	}

	float Smooth(float A, float B, float X) { const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return T * T * (3.f - 2.f * T); }

	/** One point of the line, every StepCm. */
	struct FRow
	{
		FVector P = FVector::ZeroVector;     // the middle, at the water's level
		FVector Dir = FVector::ForwardVector; // the way the line runs (level)
		float Width = 0.f, Along = 0.f, Slope = 0.f, L = 0.f, R = 0.f, Flow = 1.f;
	};

	constexpr float StepCm = 200.f;
	constexpr float SeaZ = 0.f;

	void Lay(const TArray<FVector>& In, const TArray<float>& Widths, TArray<FRow>& Rows, const TArray<FVector>& Sills)
	{
		// The line rounded (Catmull-Rom through its points) and set every two metres.
		TArray<FVector> Fine; TArray<float> FineW;
		const auto W = [&Widths](int32 i) { return Widths.Num() ? Widths[FMath::Clamp(i, 0, Widths.Num() - 1)] : 600.f; };
		for (int32 i = 0; i + 1 < In.Num(); ++i)
		{
			const FVector A = In[FMath::Max(0, i - 1)], B = In[i], C = In[i + 1], D = In[FMath::Min(In.Num() - 1, i + 2)];
			const int32 N = FMath::Max(1, FMath::CeilToInt(float(FVector::Dist2D(B, C)) / 50.f));
			for (int32 k = 0; k < N; ++k)
			{
				const float T = float(k) / N, T2 = T * T, T3 = T2 * T;
				FVector P = 0.5f * ((2.f * B) + (C - A) * T + (2.f * A - 5.f * B + 4.f * C - D) * T2 + (3.f * B - A - 3.f * C + D) * T3);
				P.Z = FMath::Lerp(B.Z, C.Z, T);
				Fine.Add(P); FineW.Add(FMath::Lerp(W(i), W(i + 1), T));
			}
		}
		Fine.Add(In.Last()); FineW.Add(W(In.Num() - 1));
		float Sum = 0.f, Next = 0.f;
		for (int32 i = 0; i < Fine.Num(); ++i)
		{
			if (i) Sum += FVector::Dist2D(Fine[i], Fine[i - 1]);
			if (Sum < Next && i + 1 < Fine.Num()) continue;
			FRow R; R.P = Fine[i]; R.Width = FineW[i]; R.Along = Sum;
			Rows.Add(R);
			Next = Sum + StepCm;
		}
		const auto Face = [&Rows]() { for (int32 i = 0; i < Rows.Num(); ++i) Rows[i].Dir = (Rows[FMath::Min(i + 1, Rows.Num() - 1)].P - Rows[FMath::Max(i - 1, 0)].P).GetSafeNormal2D(); };
		Face();
		// By the coast, where the ground was laid again since the line was: the water no more than its depth over the bed,
		// and never under the sea.
		for (FRow& R : Rows)
		{
			const FVector Side(-R.Dir.Y, R.Dir.X, 0.f);
			float Lo = GroundZ(R.P, R.P.Z - 60.f);
			for (const float F : { -0.3f, 0.3f }) Lo = FMath::Min(Lo, GroundZ(R.P + Side * R.Width * F, Lo));
			if (Lo < SeaZ + 30.f) R.P.Z = FMath::Min(R.P.Z, FMath::Max(SeaZ, Lo + 160.f));
		}
		// Its level eased over 10 m, so a step in the file is a race of water, not an edge.
		// (12-28: but over a sill it does drop: Pool counts the sills above each row, and only rows of one pool are eased together)
		TArray<int32> Pool; Pool.Init(0, Rows.Num());
		for (const FVector& Sill : Sills)
		{
			int32 Best = -1;
			float BestD = 300.f;
			for (int32 i = 0; i + 1 < Rows.Num(); ++i)
			{
				const FVector2D C = FMath::ClosestPointOnSegment2D(FVector2D(Sill), FVector2D(Rows[i].P), FVector2D(Rows[i + 1].P));
				const float D = FVector2D::Distance(C, FVector2D(Sill));
				if (D < BestD) { BestD = D; Best = i; }
			}
			if (Best >= 0) for (int32 i = Best + 1; i < Rows.Num(); ++i) ++Pool[i];
		}
		TArray<float> Z; for (const FRow& R : Rows) Z.Add(R.P.Z);
		for (int32 i = 0; i < Rows.Num(); ++i)
		{
			float S = 0.f, Wt = 0.f;
			for (int32 k = -2; k <= 2; ++k) if (Rows.IsValidIndex(i + k) && Pool[i + k] == Pool[i]) { const float Q = 3.f - FMath::Abs(k); S += Z[i + k] * Q; Wt += Q; }
			Rows[i].P.Z = S / Wt;
		}
		// Which way it runs: down to its lowest point from both its ends (some lines are laid from the mouth up).
		int32 Sink = 0;
		for (int32 i = 1; i < Rows.Num(); ++i) if (Rows[i].P.Z < Rows[Sink].P.Z - 0.5f) Sink = i;
		if (Rows.Last().P.Z <= Rows[Sink].P.Z + 5.f) Sink = Rows.Num() - 1;
		// Into the sea: the first row (going down) with the water at the sea's level and the sea over its bed is the last
		// but five; those dip under the sea.
		const auto AtSea = [](const FRow& R) { return R.P.Z < SeaZ + 6.f && GroundZ(R.P, 0.f) < SeaZ - 40.f; };
		if (Sink == Rows.Num() - 1)
		{
			for (int32 i = 1; i < Rows.Num(); ++i) if (AtSea(Rows[i])) { Rows.SetNum(FMath::Min(Rows.Num(), i + 6)); for (int32 k = i; k < Rows.Num(); ++k) Rows[k].P.Z = SeaZ - 14.f * (k - i + 1); break; }
		}
		else if (Sink == 0)
		{
			for (int32 i = Rows.Num() - 2; i >= 0; --i) if (AtSea(Rows[i])) { const int32 Cut = FMath::Max(0, i - 5); for (int32 k = i; k >= Cut; --k) Rows[k].P.Z = SeaZ - 14.f * (i - k + 1); if (Cut) Rows.RemoveAt(0, Cut); break; }
		}
		Sink = Sink == 0 ? 0 : FMath::Min(Sink, Rows.Num() - 1);
		// The ground it lies in: over a hump in its bed the water stands higher and pools behind it (it ran under the ground
		// and came out again), and where a bank is low it lies lower than the bank (it stood over it, a cut edge in the air).
		for (FRow& R : Rows)
		{
			if (R.P.Z < SeaZ + 60.f) continue;
			const FVector Side(-R.Dir.Y, R.Dir.X, 0.f);
			float Bed = GroundZ(R.P, R.P.Z - 60.f), Crest[2] = { -1.e9f, -1.e9f };
			for (const float F : { -0.35f, -0.18f, 0.18f, 0.35f }) Bed = FMath::Min(Bed, GroundZ(R.P + Side * R.Width * F, Bed));
			for (float X = R.Width * 0.3f; X <= R.Width * 0.5f + 350.f; X += 60.f) for (int32 s = 0; s < 2; ++s) Crest[s] = FMath::Max(Crest[s], GroundZ(R.P + Side * (s ? X : -X), R.P.Z));
			const float Least = FMath::Min(R.P.Z + 180.f, FMath::Max(Bed + 30.f, GroundZ(R.P, Bed) + 22.f));
			R.P.Z = FMath::Max(Least, FMath::Clamp(FMath::Min(Crest[0], Crest[1]) - 8.f, R.P.Z - 10.f, R.P.Z));
		}
		for (int32 i = Sink - 1; i >= 0; --i) Rows[i].P.Z = FMath::Max(Rows[i].P.Z, Rows[i + 1].P.Z);
		for (int32 i = Sink + 1; i < Rows.Num(); ++i) Rows[i].P.Z = FMath::Max(Rows[i].P.Z, Rows[i - 1].P.Z);
		{
			TArray<float> Z2; for (const FRow& R : Rows) Z2.Add(R.P.Z);
			for (int32 i = 1; i + 1 < Rows.Num(); ++i) if (Sills.Num() == 0 || Rows.Num() != Pool.Num() || Pool[i - 1] == Pool[i + 1]) Rows[i].P.Z = Z2[i - 1] * 0.25f + Z2[i] * 0.5f + Z2[i + 1] * 0.25f;
		}
		for (int32 i = 0; i < Rows.Num(); ++i)
		{
			FRow& R = Rows[i];
			R.Flow = i <= Sink ? 1.f : -1.f;
			const FRow& A = Rows[FMath::Max(0, i - 3)], & B = Rows[FMath::Min(Rows.Num() - 1, i + 3)];
			R.Slope = FMath::Abs(B.P.Z - A.P.Z) / FMath::Max(100.f, B.Along - A.Along);
		}
	}

	/** How far the sheet goes to one side of a row: past where the ground first stands a hand over the water. */
	float Reach(const FRow& R, float S)
	{
		const FVector Side(-R.Dir.Y * S, R.Dir.X * S, 0.f);
		const float Most = R.Width * 0.5f + 350.f;
		for (float X = 60.f; X < Most; X += 40.f) if (GroundZ(R.P + Side * X, R.P.Z - 100.f) > R.P.Z + 25.f) return X + 60.f;
		return Most;
	}

	/** A road, a trail or a square within 4 m (round_ground.mjs SURF: road, main_road, plaza, cobble, snow_road, verge and the
	 *  forest's trail). */
	bool OnRoad(const FVector& P)
	{
		const FWRLandDef* D = WRLand::MapLand();
		if (!D) return false;
		const FVector2D M = D->ToMap(P);
		const int32 I = FMath::RoundToInt((M.X - D->HfOrigin.X) / D->HfStep), J = FMath::RoundToInt((M.Y - D->HfOrigin.Y) / D->HfStep);
		for (int32 b = -1; b <= 1; ++b) for (int32 a = -1; a <= 1; ++a)
		{
			const uint8 C = D->HfSurfaceAt(I + a, J + b);
			if (C == 7 || C == 10 || C == 11 || C == 13 || C == 57 || C == 58 || C == 62) return true;
		}
		return false;
	}

	/** Boulders on the banks and in the fast water, in little families, a big one with its small ones downstream of it. */
	void Rocks(AActor* Owner, const TArray<FRow>& Rows, const TCHAR* Look, int32 Seed)
	{
		const float Amount = WRTune(*FString::Printf(TEXT("rivers.%s.rocks"), Look), 1.f);
		if (Amount <= 0.f) return;
		static const TCHAR* Names[4] = { TEXT("05A"), TEXT("07A"), TEXT("09A"), TEXT("03A") };
		UMaterialInterface* RockMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Rock.M_Rock"));
		UMaterialInstanceDynamic* Mat = RockMat ? UMaterialInstanceDynamic::Create(RockMat, Owner) : nullptr;
		if (Mat) Mat->SetVectorParameterValue(TEXT("Tint"), Col(FString::Printf(TEXT("rivers.%s.rockTint"), Look), FLinearColor(1.1f, 1.08f, 1.f)));
		UHierarchicalInstancedStaticMeshComponent* H[8] = {};
		FBoxSphereBounds Bd[4];
		for (int32 v = 0; v < 8; ++v)
		{
			UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/SimpleRocks/3D_Assets/Meshes/Rocks/SM_SimpleRock_%s.SM_SimpleRock_%s"), Names[v % 4], Names[v % 4]));
			if (!M) continue;
			Bd[v % 4] = M->GetBounds();
			H[v] = NewObject<UHierarchicalInstancedStaticMeshComponent>(Owner);
			H[v]->SetupAttachment(Owner->GetRootComponent());
			H[v]->SetStaticMesh(M);
			if (Mat) H[v]->SetMaterial(0, Mat);
			H[v]->SetCullDistances(v < 4 ? 26000 : 9000, v < 4 ? 32000 : 12000);
			H[v]->SetCanEverAffectNavigation(false);
			if (v < 4) { H[v]->SetCollisionProfileName(TEXT("BlockAll")); }                          // (from knee height up they stop you)
			else { H[v]->SetCollisionEnabled(ECollisionEnabled::NoCollision); H[v]->SetCastShadow(false); }
			H[v]->RegisterComponent();
		}
		FRandomStream R(Seed);
		TArray<FTransform> X[8];
		const auto Put = [&](const FVector& At, float Size, float Sunk)
		{
			const int32 V = R.RandHelper(4), Slot = V + (Size >= 55.f ? 0 : 4);
			const FVector E = Bd[V].BoxExtent;
			if (!H[Slot] || E.IsNearlyZero()) return;
			const float S = Size / FMath::Max(1.f, float(FMath::Max(E.X, E.Y)) * 2.f);
			const FVector Sc(S * R.FRandRange(0.85f, 1.2f), S * R.FRandRange(0.85f, 1.2f), S * R.FRandRange(0.7f, 1.f));
			const float High = float(E.Z) * 2.f * Sc.Z;
			const FRotator Rot(R.FRandRange(-12.f, 12.f), R.FRandRange(0.f, 360.f), R.FRandRange(-12.f, 12.f));
			X[Slot].Add(FTransform(Rot, FVector(At.X, At.Y, At.Z - High * Sunk - (Bd[V].Origin.Z - E.Z) * Sc.Z), Sc));
		};
		for (int32 i = 4; i + 4 < Rows.Num(); ++i)
		{
			const FRow& W = Rows[i];
			const FVector Side(-W.Dir.Y, W.Dir.X, 0.f), Down = W.Dir * W.Flow;
			const float Fast = Smooth(0.015f, 0.07f, W.Slope), Small = FMath::Clamp(W.Width / 900.f, 0.45f, 1.f);
			const bool bBank = R.FRand() < (0.10f + 0.16f * Fast) * Amount, bMid = R.FRand() < (0.015f + 0.22f * Fast) * Amount;
			for (int32 Go = 0; Go < 2; ++Go)
			{
				if (!(Go ? bMid : bBank)) continue;
				const float S = R.FRand() < 0.5f ? -1.f : 1.f, Edge = S > 0.f ? W.R : W.L;
				const float Off = Go ? R.FRandRange(-0.6f, 0.6f) * W.Width * 0.5f : S * (Edge - 60.f + R.FRandRange(-90.f, 70.f));
				const FVector At = W.P + Side * Off;
				if (OnRoad(At)) continue;
				const float Big = Small * FMath::Lerp(60.f, 210.f, FMath::Square(R.FRand())) * (Go ? 0.8f : 1.f);
				Put(FVector(At.X, At.Y, GroundZ(At, At.Z - 40.f)), Big, 0.22f);
				for (int32 k = 2 + R.RandHelper(4); k > 0; --k)
				{
					const FVector Q = At + Down * R.FRandRange(-0.6f, 1.6f) * Big + Side * R.FRandRange(-1.f, 1.f) * Big;
					Put(FVector(Q.X, Q.Y, GroundZ(Q, Q.Z - 40.f)), Big * R.FRandRange(0.16f, 0.42f), 0.3f);
				}
			}
			// Cobbles at the water's edge, a few to every row.
			for (int32 k = FMath::RoundToInt((1.2f + 2.f * Fast) * Amount * R.FRandRange(0.4f, 1.6f)); k > 0; --k)
			{
				const float S = R.FRand() < 0.5f ? -1.f : 1.f, Edge = S > 0.f ? W.R : W.L;
				const FVector Q = W.P + Side * S * (Edge - 60.f + R.FRandRange(-150.f, 60.f)) + W.Dir * R.FRandRange(-100.f, 100.f);
				if (!OnRoad(Q)) Put(FVector(Q.X, Q.Y, GroundZ(Q, Q.Z - 40.f)), R.FRandRange(14.f, 42.f), 0.35f);
			}
		}
		const FTransform Root = Owner->GetActorTransform();
		for (int32 v = 0; v < 8; ++v)
		{
			if (!H[v]) continue;
			for (FTransform& T : X[v]) T = T.GetRelativeTransform(Root);
			H[v]->AddInstances(X[v], false);
		}
	}
}

void WRRiver::LookColours(const TCHAR* Look, FLinearColor& Absorb, FLinearColor& Scatter)
{
	using namespace WRRiverImpl;
	Absorb = Col(FString::Printf(TEXT("rivers.%s.absorb"), Look), FLinearColor(1.1f, 0.42f, 0.55f));
	Scatter = Col(FString::Printf(TEXT("rivers.%s.scatter"), Look), FLinearColor(0.05f, 0.1f, 0.075f));
}

void WRRiver::SetWater(UMaterialInstanceDynamic* Mat, const FLinearColor& Absorb, const FLinearColor& Scatter, float Speed)
{
	if (!Mat) return;
	Mat->SetVectorParameterValue(TEXT("Absorb"), Absorb * 0.01f);    // (the shader's are per cm)
	Mat->SetVectorParameterValue(TEXT("Scatter"), Scatter * 0.01f);
	Mat->SetScalarParameterValue(TEXT("Speed"), Speed);
}

void WRRiver::Settle(TArray<FVector>& Pts, const TArray<float>& Widths, const TArray<FVector>& Sills)
{
	using namespace WRRiverImpl;
	if (Pts.Num() < 2) return;
	TArray<FRow> Rows;
	Lay(Pts, Widths, Rows, Sills);
	int32 From = 0, Moved = 0;
	float Most = 0.f;
	for (FVector& P : Pts)
	{
		int32 Best = -1;
		float BestSq = 1.e12f;
		for (int32 i = From; i < Rows.Num(); ++i)
		{
			const float Sq = FVector::DistSquared2D(Rows[i].P, P);
			if (Sq < BestSq) { BestSq = Sq; Best = i; }
			else if (Sq > BestSq + 4.e6f) break;
		}
		if (Best < 0 || BestSq > 1.e6f) continue;      // (past where the sheet ends, in the sea)
		From = Best;
		const float D = Rows[Best].P.Z - P.Z;
		if (FMath::Abs(D) > 30.f) ++Moved;
		if (FMath::Abs(D) > FMath::Abs(Most)) Most = D;
		P.Z = Rows[Best].P.Z;
	}
	UE_LOG(LogWildreach, Log, TEXT("RIVER settled: %d of %d points moved over 30 cm, the most %.0f cm"), Moved, Pts.Num(), Most);
}

UMaterialInstanceDynamic* WRRiver::Build(AActor* Owner, const TArray<FVector>& Pts, const TArray<float>& Widths, const TCHAR* Look, const TArray<FVector>& Sills)
{
	using namespace WRRiverImpl;
	if (!Owner || Pts.Num() < 2) return nullptr;
	const double T0 = FPlatformTime::Seconds();
	TArray<FRow> Rows;
	Lay(Pts, Widths, Rows, Sills);
	if (Rows.Num() < 3) return nullptr;
	for (FRow& R : Rows) { R.L = Reach(R, -1.f); R.R = Reach(R, 1.f); }
	// (each side's reach the widest of its neighbours', eased: a shore that steps in and out by the 4 m ground doesn't
	// pull the columns about)
	for (const bool bLeft : { true, false })
	{
		TArray<float> E; for (const FRow& R : Rows) E.Add(bLeft ? R.L : R.R);
		for (int32 i = 0; i < Rows.Num(); ++i)
		{
			float M = 0.f;
			for (int32 k = -2; k <= 2; ++k) if (E.IsValidIndex(i + k)) M = FMath::Max(M, E[i + k]);
			(bLeft ? Rows[i].L : Rows[i].R) = M;
		}
	}
	Rocks(Owner, Rows, Look, int32(FMath::Abs(Pts[0].X * 0.13 + Pts[0].Y * 0.07)) + 11);
	if (Owner->GetNetMode() == NM_DedicatedServer) return nullptr;
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, *FWRTuning::Get().Str(TEXT("rivers.material"), TEXT("/Game/Terrain/M_RiverWater.M_RiverWater")));
	if (!Base) return nullptr;
	UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Base, Owner);
	FLinearColor Ab, Sc;
	LookColours(Look, Ab, Sc);
	SetWater(Mat, Ab, Sc);

	const FVector At = Owner->GetActorLocation();
	const float Cull = WRTune(TEXT("hazards.water.cull"), 60000.f);
	int32 Verts = 0, Parts = 0;
	constexpr int32 PerPart = 50;
	for (int32 First = 0; First + 1 < Rows.Num(); First += PerPart)
	{
		const int32 Last = FMath::Min(First + PerPart, Rows.Num() - 1);
		float Wide = 0.f;
		for (int32 i = First; i <= Last; ++i) Wide = FMath::Max(Wide, Rows[i].L + Rows[i].R);
		const int32 Cols = FMath::Clamp(FMath::CeilToInt(Wide / 130.f), 8, 26);
		TArray<FVector> V, N; TArray<int32> T; TArray<FVector2D> UV; TArray<FColor> C; TArray<FProcMeshTangent> Tg;
		for (int32 i = First; i <= Last; ++i)
		{
			const FRow& R = Rows[i];
			const FVector Side(-R.Dir.Y, R.Dir.X, 0.f);
			const FRow& A = Rows[FMath::Max(0, i - 1)], & B = Rows[FMath::Min(Rows.Num() - 1, i + 1)];
			const FVector Run = (B.P - A.P).GetSafeNormal();
			FVector Nm = FVector::CrossProduct(Run, Side).GetSafeNormal();
			if (Nm.Z < 0.f) Nm = -Nm;
			const float Rapid = Smooth(0.016f, 0.085f, R.Slope), Quick = FMath::Clamp(0.45f + 6.5f * FMath::Sqrt(R.Slope), 0.f, 3.4f);
			for (int32 k = 0; k <= Cols; ++k)
			{
				const float X = FMath::Lerp(-R.L, R.R, float(k) / Cols);
				FVector P = R.P + Side * X;
				const float G = GroundZ(P, P.Z - 60.f), Deep = P.Z - G;
				// (standing waves over the steep stretches, none at the shore)
				const float U = R.Along * 0.01f, Xm = X * 0.01f;
				P.Z += Rapid * 7.f * Smooth(8.f, 45.f, Deep) * (FMath::Sin(U * 1.9f + 1.3f * FMath::Sin(Xm * 0.9f)) + 0.6f * FMath::Sin(U * 3.3f + Xm * 1.7f));
				if ((k == 0 || k == Cols) && Deep > 0.f) P.Z = G - 8.f;      // (the bank falls away here: its edge goes into the ground)
				const float Mid = 1.f - 0.7f * FMath::Square(FMath::Clamp(X / FMath::Max(50.f, X < 0.f ? R.L : R.R), -1.f, 1.f));
				V.Add(P - At);
				N.Add(Nm);
				UV.Add(FVector2D(U * R.Flow, Xm * R.Flow));
				C.Add(FColor(uint8(255.f * Rapid), uint8(255.f * FMath::Clamp(Quick * Mid * 0.25f, 0.f, 1.f)), uint8(255.f * FMath::Clamp(Deep / 250.f, 0.f, 1.f)), 255));
				Tg.Add(FProcMeshTangent(Run * R.Flow, false));
			}
		}
		const int32 Wd = Cols + 1;
		for (int32 i = 0; i < Last - First; ++i) for (int32 k = 0; k < Cols; ++k)
		{
			const int32 A = i * Wd + k, B = A + 1, D = A + Wd, E = D + 1;
			T.Append({ A, B, D, B, E, D });      // (facing up: Unreal draws the side the corners run clockwise on)
		}
		UProceduralMeshComponent* M = NewObject<UProceduralMeshComponent>(Owner);
		M->SetupAttachment(Owner->GetRootComponent());
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCanEverAffectNavigation(false);
		M->SetCastShadow(false);
		M->RegisterComponent();
		M->CreateMeshSection(0, V, T, N, UV, C, Tg, false);
		M->SetMaterial(0, Mat);
		M->SetCullDistance(Cull);
		Verts += V.Num(); ++Parts;
	}
	UE_LOG(LogWildreach, Log, TEXT("RIVER %s: %.0f m, %d parts, %d vertices, level %.1f to %.1f m, %.0f ms"), Look, Rows.Last().Along * 0.01f, Parts, Verts, Rows[0].P.Z * 0.01f, Rows.Last().P.Z * 0.01f, (FPlatformTime::Seconds() - T0) * 1000.0);
	return Mat;
}
