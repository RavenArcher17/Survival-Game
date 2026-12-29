#include "WRGroundCover.h"
#include "Wildreach.h"
#include "WRBuilding.h"
#include "WRLand.h"
#include "WRSurvival.h"
#include "WRTuning.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshResources.h"

namespace WRGroundCoverImpl
{
	constexpr int32 Variants = 3, Lods = 3;

	static FAutoConsoleCommandWithWorld GReload(TEXT("WR.CoverReload"), TEXT("Re-read Data/ground_cover.json and grow the ground cover again"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W) { for (TActorIterator<AWRGroundCover> It(W); It; ++It) It->Regrow(); }));

	/** Corners and triangles, one material. Colour: R up the blade, G its own number, B the wind's bend, A petal. */
	struct FGeo
	{
		TArray<FVector3f> P, N;
		TArray<FVector4f> C;
		TArray<int32> I;
		int32 V(const FVector& Pos, const FVector& Nrm, float Up, float Rnd, float Bend, float Petal = 0.f)
		{
			P.Add(FVector3f(Pos));
			N.Add(FVector3f(Nrm.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector)));
			C.Add(FVector4f(Up, Rnd, Bend, Petal));
			return P.Num() - 1;
		}
		void Tri(int32 A, int32 B, int32 D) { I.Add(A); I.Add(B); I.Add(D); }
	};

	void ToDescription(const FGeo& G, FMeshDescription& MD)
	{
		FStaticMeshAttributes Attr(MD);
		Attr.Register();
		TVertexAttributesRef<FVector3f> Pos = Attr.GetVertexPositions();
		TVertexInstanceAttributesRef<FVector3f> Nrm = Attr.GetVertexInstanceNormals(), Tan = Attr.GetVertexInstanceTangents();
		TVertexInstanceAttributesRef<float> Sgn = Attr.GetVertexInstanceBinormalSigns();
		TVertexInstanceAttributesRef<FVector4f> Col = Attr.GetVertexInstanceColors();
		TVertexInstanceAttributesRef<FVector2f> UVs = Attr.GetVertexInstanceUVs();
		UVs.SetNumChannels(1);
		const FPolygonGroupID Grp = MD.CreatePolygonGroup();
		Attr.GetPolygonGroupMaterialSlotNames()[Grp] = TEXT("Cover");
		TArray<FVertexInstanceID> Ids;
		Ids.Reserve(G.P.Num());
		for (int32 i = 0; i < G.P.Num(); ++i)
		{
			const FVertexID V = MD.CreateVertex();
			Pos[V] = G.P[i];
			const FVertexInstanceID K = MD.CreateVertexInstance(V);
			Nrm[K] = G.N[i];
			Tan[K] = FVector3f::CrossProduct(G.N[i], FVector3f(0.f, 1.f, 0.02f)).GetSafeNormal();
			Sgn[K] = 1.f;
			Col[K] = G.C[i];
			UVs.Set(K, 0, FVector2f(G.C[i].Y, G.C[i].X));
			Ids.Add(K);
		}
		for (int32 t = 0; t + 2 < G.I.Num(); t += 3)
		{
			const FVertexInstanceID Tri[3] = { Ids[G.I[t]], Ids[G.I[t + 1]], Ids[G.I[t + 2]] };
			MD.CreateTriangle(Grp, Tri);
		}
	}

	/** One blade: a strip bending over its own way, its root a little under the ground, a point at the tip. */
	void Blade(FGeo& G, FRandomStream& R, const FVector& Root, float H, float W, float Lean, float Curl, float Yaw, int32 Segs, float Bend, float Rnd)
	{
		const FVector Out(FMath::Cos(Yaw), FMath::Sin(Yaw), 0.f), Side(-Out.Y, Out.X, 0.f);
		// (mostly up, a little of its own way: a lawn lit as one, with some life in it)
		const FVector Nrm = FVector::UpVector + Out * 0.25f;
		int32 A = 0, B = 0;
		for (int32 s = 0; s <= Segs; ++s)
		{
			const float T = float(s) / Segs;
			const FVector C = Root + Out * H * (Lean * T + Curl * T * T) + FVector(0.f, 0.f, (H + 5.f) * T * (1.f - 0.28f * (Lean + Curl) * T) - 5.f);
			if (s == Segs) { const int32 E = G.V(C, Nrm, 1.f, Rnd, Bend); G.Tri(A, B, E); break; }
			const float Hw = 0.5f * W * (T < 0.01f ? 0.8f : 1.f - 0.55f * T * T);
			const int32 A2 = G.V(C - Side * Hw, Nrm - Side * 0.35f, T, Rnd, Bend), B2 = G.V(C + Side * Hw, Nrm + Side * 0.35f, T, Rnd, Bend);
			if (s > 0) { G.Tri(A, B, B2); G.Tri(A, B2, A2); }
			A = A2; B = B2;
		}
	}

	/** A leaf lying near the ground (a mat's, a fallen one): four corners and its middle raised or cupped. */
	void Leaf(FGeo& G, const FVector& At, float L, float W, float Yaw, float Tilt, float Roll, float Cup, float Up, float Bend, float Rnd, float Petal = 0.f)
	{
		const FQuat Q = FRotator(Tilt, FMath::RadiansToDegrees(Yaw), Roll).Quaternion();
		const FVector X = Q.GetForwardVector(), Y = Q.GetRightVector(), Z = Q.GetUpVector();
		const FVector N = (Z + FVector::UpVector * 1.2f).GetSafeNormal();
		const int32 M = G.V(At + X * L * 0.5f + Z * Cup, N, Up, Rnd, Bend, Petal);
		const int32 A = G.V(At, N, Up * 0.7f, Rnd, Bend, Petal), B = G.V(At + X * L * 0.45f + Y * W * 0.5f, N, Up, Rnd, Bend, Petal);
		const int32 C = G.V(At + X * L, N, Up, Rnd, Bend, Petal), D = G.V(At + X * L * 0.45f - Y * W * 0.5f, N, Up, Rnd, Bend, Petal);
		G.Tri(M, A, B); G.Tri(M, B, C); G.Tri(M, C, D); G.Tri(M, D, A);
	}

	/** One pebble: a squashed, knocked-about octahedron split once. */
	void Pebble(FGeo& G, FRandomStream& R, const FVector& At, float S, int32 Lod)
	{
		const float Rnd = R.FRand();
		const FVector Sc(S * R.FRandRange(0.8f, 1.3f), S * R.FRandRange(0.6f, 1.f), S * R.FRandRange(0.4f, 0.7f));
		const FQuat Q = FRotator(R.FRandRange(-14.f, 14.f), R.FRand() * 360.f, R.FRandRange(-14.f, 14.f)).Quaternion();
		TArray<FVector> Dirs = { { 1, 0, 0 }, { 0, 1, 0 }, { -1, 0, 0 }, { 0, -1, 0 }, { 0, 0, 1 } };
		TArray<int32> F = { 0, 1, 4, 1, 2, 4, 2, 3, 4, 3, 0, 4 };
		if (Lod == 0)
		{
			TArray<int32> F2;
			for (int32 t = 0; t < 12; t += 3)
			{
				int32 E[3];
				for (int32 k = 0; k < 3; ++k) E[k] = Dirs.Add((Dirs[F[t + k]] + Dirs[F[t + (k + 1) % 3]]).GetSafeNormal());
				F2.Append({ F[t], E[0], E[2], E[0], F[t + 1], E[1], E[2], E[1], F[t + 2], E[0], E[1], E[2] });
			}
			F = F2;
		}
		TMap<int64, float> Knock;   // (corners in the same place keep together)
		const auto Place = [&](const FVector& D)
		{
			const int64 Key = int64(FMath::RoundToInt(D.X * 50)) * 1000003 + int64(FMath::RoundToInt(D.Y * 50)) * 1009 + FMath::RoundToInt(D.Z * 50);
			float* K = Knock.Find(Key);
			if (!K) K = &Knock.Add(Key, R.FRandRange(0.82f, 1.1f));
			return At + Q.RotateVector(D * *K * Sc);
		};
		for (int32 t = 0; t < F.Num(); t += 3)
		{
			const FVector A = Place(Dirs[F[t]]), B = Place(Dirs[F[t + 1]]), C = Place(Dirs[F[t + 2]]);
			FVector N = FVector::CrossProduct(B - A, C - A).GetSafeNormal();
			if (FVector::DotProduct(N, (A + B + C) / 3.0 - At) < 0.0) N = -N;
			// (half smooth: a worn stone, its faces still there)
			const auto Nv = [&](const FVector& P) { return (N + (P - At).GetSafeNormal() * 0.9f).GetSafeNormal(); };
			const int32 Ia = G.V(A, Nv(A), 0.65f, Rnd, 0.f), Ib = G.V(B, Nv(B), 0.65f, Rnd, 0.f), Ic = G.V(C, Nv(C), 0.65f, Rnd, 0.f);
			G.Tri(Ia, Ib, Ic);
		}
	}

	/** A patch's geometry: about a metre across, centred on 0, 0. */
	FGeo Patch(AWRGroundCover::EKind Kind, int32 Variant, int32 Lod)
	{
		FGeo G;
		FRandomStream R(7919 * (int32(Kind) + 1) + 131 * Variant);
		const float Wide[3] = { 1.f, 1.9f, 3.4f };
		switch (Kind)
		{
		case AWRGroundCover::Lawn:
		{
			// Blades in loose bunches over the whole patch, some tall, most short.
			const int32 N[3] = { 150, 60, 22 };
			for (int32 b = 0; b < N[Lod]; ++b)
			{
				const float A = R.FRand() * 2.f * PI, D = FMath::Sqrt(R.FRand()) * 66.f;
				const float H = R.FRandRange(9.f, 21.f) * (R.FRand() < 0.22f ? 1.65f : 1.f);
				Blade(G, R, FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 0.f), H, R.FRandRange(0.75f, 1.35f) * Wide[Lod], R.FRandRange(0.05f, 0.35f), R.FRandRange(0.05f, 0.4f),
					R.FRand() * 2.f * PI, Lod == 0 ? 3 : Lod == 1 ? 2 : 1, H / 22.f, R.FRand());
			}
			break;
		}
		case AWRGroundCover::Tussock:
		{
			// One clump: long blades arching out of a tight root, a few stiff seed stalks.
			const int32 N[3] = { 80, 34, 13 };
			for (int32 b = 0; b < N[Lod]; ++b)
			{
				const float A = R.FRand() * 2.f * PI, D = R.FRand() * 9.f, Outer = R.FRand();
				const float H = FMath::Lerp(46.f, 26.f, Outer) * R.FRandRange(0.8f, 1.2f);
				Blade(G, R, FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 0.f), H, R.FRandRange(0.7f, 1.25f) * Wide[Lod], 0.12f + 0.45f * Outer, 0.15f + 0.6f * Outer, A + R.FRandRange(-0.5f, 0.5f),
					Lod == 0 ? 4 : Lod == 1 ? 2 : 1, H / 40.f, R.FRand());
			}
			if (Lod < 2) for (int32 b = 0; b < 7; ++b)
			{
				const float A = R.FRand() * 2.f * PI, H = R.FRandRange(48.f, 68.f), Ln = R.FRandRange(0.06f, 0.24f), Rnd = 0.75f + 0.25f * R.FRand();
				const FVector Root(FMath::Cos(A) * 4.f, FMath::Sin(A) * 4.f, 0.f), Out(FMath::Cos(A), FMath::Sin(A), 0.f);
				Blade(G, R, Root, H, 0.5f * Wide[Lod], Ln, 0.05f, A, 2, 1.1f, Rnd);
				for (int32 e = 0; e < 5; ++e) Leaf(G, Root + Out * H * (Ln + 0.04f) * (0.78f + 0.045f * e) + FVector(0.f, 0.f, H * (0.76f + 0.045f * e)), 4.2f, 1.3f * Wide[Lod], A + e * 2.4f, 58.f, 0.f, 0.f, 1.f, 1.1f, Rnd);
			}
			break;
		}
		case AWRGroundCover::Mat:
		{
			// Small round leaves close over the ground (clover, moss, creeping things).
			const int32 N[3] = { 130, 55, 20 };
			for (int32 b = 0; b < N[Lod]; ++b)
			{
				const float A = R.FRand() * 2.f * PI, D = FMath::Sqrt(R.FRand()) * 52.f, Z = R.FRandRange(0.8f, 5.5f) * (1.f - 0.5f * D / 52.f), S = R.FRandRange(2.2f, 4.6f) * Wide[Lod];
				Leaf(G, FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, Z), S, S * 0.8f, R.FRand() * 2.f * PI, R.FRandRange(-6.f, 34.f), R.FRandRange(-22.f, 22.f), -0.25f * S * 0.4f, 0.35f + 0.1f * Z, 0.12f, R.FRand());
			}
			break;
		}
		case AWRGroundCover::Flower:
		{
			// A loose group of one flower: leaves at the foot, thin stems, five or six petals round a middle.
			const int32 N = Lod == 0 ? 13 : Lod == 1 ? 11 : 8;
			for (int32 b = 0; b < N; ++b)
			{
				const float A = R.FRand() * 2.f * PI, D = FMath::Sqrt(R.FRand()) * 42.f, H = R.FRandRange(17.f, 40.f), Ln = R.FRandRange(0.f, 0.22f), Yaw = R.FRand() * 2.f * PI, Rnd = R.FRand();
				const FVector Root(FMath::Cos(A) * D, FMath::Sin(A) * D, 0.f), Out(FMath::Cos(Yaw), FMath::Sin(Yaw), 0.f);
				Blade(G, R, Root, H, 0.55f * Wide[Lod], Ln, 0.04f, Yaw, Lod == 0 ? 3 : 1, H / 30.f, Rnd);
				const FVector Head = Root + Out * H * (Ln + 0.04f) + FVector(0.f, 0.f, H * (1.f - 0.28f * (Ln + 0.04f)));
				const int32 Petals = Lod == 0 ? 6 : Lod == 1 ? 4 : 2;
				const float PL = R.FRandRange(1.9f, 3.2f) * (Lod == 2 ? 1.5f : 1.f);
				for (int32 p = 0; p < Petals; ++p) Leaf(G, Head, PL, PL * (Lod == 0 ? 0.72f : 1.1f), Yaw + p * 2.f * PI / Petals, 16.f, 0.f, 0.2f, 1.f, H / 30.f, Rnd, 1.f);
				if (Lod < 2) for (int32 l = 0; l < 4; ++l) Blade(G, R, Root + FVector(R.FRandRange(-2.f, 2.f), R.FRandRange(-2.f, 2.f), 0.f), R.FRandRange(7.f, 15.f), 1.5f * Wide[Lod], 0.4f, 0.5f, R.FRand() * 2.f * PI, 2, 0.4f, R.FRand());
			}
			break;
		}
		case AWRGroundCover::Pebbles:
		{
			const int32 N[3] = { 15, 11, 6 };
			for (int32 b = 0; b < N[Lod]; ++b)
			{
				const float A = R.FRand() * 2.f * PI, D = FMath::Sqrt(R.FRand()) * 58.f, S = b == 0 ? R.FRandRange(6.f, 9.f) : R.FRandRange(1.4f, 4.4f);
				Pebble(G, R, FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, -S * 0.12f), S, Lod);
			}
			break;
		}
		default:
		{
			// Fallen leaves, curled, and a twig or two.
			const int32 N[3] = { 34, 20, 9 };
			for (int32 b = 0; b < N[Lod]; ++b)
			{
				const float A = R.FRand() * 2.f * PI, D = FMath::Sqrt(R.FRand()) * 60.f, S = R.FRandRange(3.6f, 7.5f) * (1.f + 0.4f * Lod);
				Leaf(G, FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, R.FRandRange(0.4f, 1.8f)), S, S * R.FRandRange(0.45f, 0.7f), R.FRand() * 2.f * PI, R.FRandRange(-9.f, 16.f), R.FRandRange(-20.f, 20.f), R.FRandRange(-0.9f, 1.3f), 0.55f, 0.03f, R.FRand());
			}
			break;
		}
		}
		return G;
	}

	FLinearColor Rgb(const TSharedPtr<FJsonObject>& J, const TCHAR* Field, const FLinearColor& Fallback)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!J->TryGetArrayField(Field, A) || A->Num() < 3) return Fallback;
		return FLinearColor(float((*A)[0]->AsNumber()), float((*A)[1]->AsNumber()), float((*A)[2]->AsNumber()));
	}
}

AWRGroundCover::AWRGroundCover()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void AWRGroundCover::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer || !FApp::CanEverRender()) { SetActorTickEnabled(false); return; }
	LoadTable();
	BuildMeshes();
	if (!bReady) { SetActorTickEnabled(false); UE_LOG(LogWildreach, Warning, TEXT("COVER no ground cover: /Game/Terrain/M_GroundGrass is missing")); }
}

void AWRGroundCover::LoadTable()
{
	using namespace WRGroundCoverImpl;
	Rows.Reset();
	Default = FRow();
	const TSharedPtr<FJsonObject> J = FWRTuning::LoadDataFile(TEXT("ground_cover.json"));
	if (!J.IsValid()) return;
	const auto Read = [&](const TSharedPtr<FJsonObject>& R, FRow Row)
	{
		const auto Num = [&](const TCHAR* F, float& V) { double D = 0.0; if (R->TryGetNumberField(F, D)) V = float(D); };
		Num(TEXT("lawn"), Row.Lawn); Num(TEXT("tussock"), Row.Tussock); Num(TEXT("mat"), Row.Mat); Num(TEXT("flower"), Row.Flower);
		Num(TEXT("pebbles"), Row.Pebbles); Num(TEXT("leaves"), Row.Leaves); Num(TEXT("bare"), Row.Bare); Num(TEXT("shade"), Row.Shade); Num(TEXT("tipAmount"), Row.TipAmount);
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (R->TryGetArrayField(TEXT("height"), A) && A->Num() == 2) Row.Height = FVector2D((*A)[0]->AsNumber(), (*A)[1]->AsNumber());
		Row.Tip = Rgb(R, TEXT("tip"), Row.Tip);
		if (R->TryGetArrayField(TEXT("lawnOn"), A)) for (int32 i = 0; i < 6 && i < A->Num(); ++i) Row.LawnOn[i] = float((*A)[i]->AsNumber());
		if (R->TryGetArrayField(TEXT("matOn"), A)) for (int32 i = 0; i < 6 && i < A->Num(); ++i) Row.MatOn[i] = float((*A)[i]->AsNumber());
		if (R->TryGetArrayField(TEXT("petals"), A))
		{
			Row.Petals.Reset();
			for (const TSharedPtr<FJsonValue>& V : *A)
			{
				const TArray<TSharedPtr<FJsonValue>>& P = V->AsArray();
				if (P.Num() == 3) Row.Petals.Add(FLinearColor(float(P[0]->AsNumber()), float(P[1]->AsNumber()), float(P[2]->AsNumber())));
			}
		}
		return Row;
	};
	const TSharedPtr<FJsonObject>* D = nullptr;
	if (J->TryGetObjectField(TEXT("default"), D)) Default = Read(*D, FRow());
	if (J->TryGetObjectField(TEXT("lands"), D))
	{
		for (const TPair<FString, TSharedPtr<FJsonValue>>& KV : (*D)->Values) if (KV.Value->Type == EJson::Object) Rows.Add(FName(*KV.Key), Read(KV.Value->AsObject(), Default));
	}
}

const AWRGroundCover::FRow& AWRGroundCover::RowFor(FName Biome) const
{
	const FRow* R = Rows.Find(Biome);
	return R ? *R : Default;
}

void AWRGroundCover::BuildMeshes()
{
	using namespace WRGroundCoverImpl;
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_GroundGrass.M_GroundGrass"));
	if (!Base) return;
	const FWRTuning& T = FWRTuning::Get();
	const float Range = T.Num(TEXT("groundCover.range"), 68.f) * 100.f;
	FarMat = UMaterialInstanceDynamic::Create(Base, this);
	FarMat->SetScalarParameterValue(TEXT("FadeFrom"), 1.0e6f);
	FarMat->SetScalarParameterValue(TEXT("FadeTo"), 1.1e6f);
	FarMat->SetScalarParameterValue(TEXT("Wind"), T.Num(TEXT("groundCover.wind"), 11.f));
	SoftMat = UMaterialInstanceDynamic::Create(Base, this);
	HardMat = UMaterialInstanceDynamic::Create(Base, this);
	for (UMaterialInstanceDynamic* M : { SoftMat.Get(), HardMat.Get() })
	{
		M->SetScalarParameterValue(TEXT("FadeFrom"), Range * 0.76f);
		M->SetScalarParameterValue(TEXT("FadeTo"), Range);
	}
	SoftMat->SetScalarParameterValue(TEXT("Wind"), T.Num(TEXT("groundCover.wind"), 11.f));
	HardMat->SetScalarParameterValue(TEXT("Wind"), 0.f);
	HardMat->SetScalarParameterValue(TEXT("Trans"), 0.f);
	// (the light through the blades: at the material's own 0.55 the sunlit grass was a neon green beside the ground it grows on)
	for (UMaterialInstanceDynamic* M : { SoftMat.Get(), FarMat.Get() }) M->SetScalarParameterValue(TEXT("Trans"), T.Num(TEXT("groundCover.light"), 0.3f));
	// The same for every world this session.
	static TArray<TWeakObjectPtr<UStaticMesh>> Made;
	if (Made.Num() == Kinds * Variants && !Made.ContainsByPredicate([](const TWeakObjectPtr<UStaticMesh>& M) { return !M.IsValid(); }))
	{
		for (const TWeakObjectPtr<UStaticMesh>& M : Made) Meshes.Add(M.Get());
		bReady = true;
		return;
	}
	Made.Reset();
	int32 Tris[Lods] = { 0, 0, 0 };
	for (int32 K = 0; K < Kinds; ++K) for (int32 Va = 0; Va < Variants; ++Va)
	{
		TArray<FMeshDescription> Descs;
		Descs.SetNum(Lods);
		TArray<const FMeshDescription*> Ptrs;
		for (int32 L = 0; L < Lods; ++L)
		{
			const FGeo G = Patch(EKind(K), Va, L);
			if (K == Lawn && Va == 0) Tris[L] = G.I.Num() / 3;
			ToDescription(G, Descs[L]);
			Ptrs.Add(&Descs[L]);
		}
		UStaticMesh* M = NewObject<UStaticMesh>(GetTransientPackage(), MakeUniqueObjectName(GetTransientPackage(), UStaticMesh::StaticClass(), FName(*FString::Printf(TEXT("SM_Cover_%d_%d"), K, Va))), RF_Public);
		M->AddToRoot();
		TArray<FStaticMaterial> Mats;
		Mats.Add(FStaticMaterial(Base, TEXT("Cover")));
		Mats.Last().UVChannelData = FMeshUVChannelInfo(0.f);   // (answers the texture streamer: density not known)
		M->SetStaticMaterials(Mats);
		UStaticMesh::FBuildMeshDescriptionsParams P;
		P.bFastBuild = true;
		P.bCommitMeshDescription = false;
		P.bMarkPackageDirty = false;
		P.bBuildSimpleCollision = false;
		M->BuildFromMeshDescriptions(Ptrs, P);
		Meshes.Add(M);
		Made.Add(M);
	}
	bReady = true;
	UE_LOG(LogWildreach, Log, TEXT("COVER ground cover ready: %d patches; a lawn patch is %d / %d / %d triangles"), Meshes.Num(), Tris[0], Tris[1], Tris[2]);
}

void AWRGroundCover::AddClear(const FVector2D& Centre, const FVector2D& Half, float Yaw, float Soft)
{
	const float Cell = FWRTuning::Get().Num(TEXT("groundCover.cell"), 12.f), R = float(Half.Size()) + 1.f + Soft;
	for (int32 y = FMath::FloorToInt((Centre.Y - R) / Cell); y <= FMath::FloorToInt((Centre.Y + R) / Cell); ++y)
		for (int32 x = FMath::FloorToInt((Centre.X - R) / Cell); x <= FMath::FloorToInt((Centre.X + R) / Cell); ++x) 
		{
			Clears.FindOrAdd(FIntPoint(x, y)).Add({ Centre, Half, Yaw, Soft });
			// (grown already: it grows again without)
			if (FCell* Have = Cells.Find(FIntPoint(x, y))) { Drop(*Have); Cells.Remove(FIntPoint(x, y)); }
		}
}

void AWRGroundCover::Drop(FCell& Cell)
{
	for (UInstancedStaticMeshComponent* P : Cell.Parts) if (P) P->DestroyComponent();
	Cell.Parts.Reset();
}

AWRGroundCover* AWRGroundCover::Find(const UWorld* World)
{
	if (World) for (TActorIterator<AWRGroundCover> It(World); It; ++It) return It->bReady ? *It : nullptr;
	return nullptr;
}

int32 AWRGroundCover::LodFor(float Away, int32 Have)
{
	const float Lod1 = WRTune(TEXT("groundCover.lod1"), 15.f), Lod2 = WRTune(TEXT("groundCover.lod2"), 34.f);
	const auto LodAt = [&](float A) { return A < Lod1 ? 0 : A < Lod2 ? 1 : 2; };
	const int32 Lod = LodAt(Away);
	return Have < 0 || Lod == Have || LodAt(Away + (Lod > Have ? -1.5f : 1.5f)) == Lod ? Lod : Have;
}

void AWRGroundCover::FPatchSet::Add(EKind Kind, int32 Variant, const FTransform& At, const FLinearColor& Col, const FLinearColor& Second, float Amount)
{
	const int32 k = Kind * WRGroundCoverImpl::Variants + Variant;
	Xf[k].Add(At);
	Data[k].Append({ Col.R, Col.G, Col.B, Second.R, Second.G, Second.B, Amount });
}

void AWRGroundCover::GrowOn(FPatchSet& Set, FName RowName, const FVector2D& Origin, float Size, int32 Seed, TFunctionRef<FSpot(const FVector2D&)> SpotAt, TFunctionRef<float(const FVector2D&)> ZAt) const
{
	using namespace WRGroundCoverImpl;
	const FRow& Row = RowFor(RowName);
	// The ground every metre, blended between.
	const int32 Nq = FMath::Max(2, FMath::CeilToInt(Size / 100.f) + 1);
	const float St = Size / (Nq - 1);
	TArray<FSpot> S;
	TArray<float> H;
	S.SetNum(Nq * Nq);
	H.SetNum(Nq * Nq);
	bool bAny = false;
	for (int32 j = 0; j < Nq; ++j) for (int32 i = 0; i < Nq; ++i)
	{
		const FVector2D P = Origin + FVector2D(i, j) * St;
		FSpot& Q = S[j * Nq + i];
		Q = SpotAt(P);
		H[j * Nq + i] = ZAt(P);
		bAny |= !Q.bNo;
	}
	if (!bAny) return;
	const FWRTuning& T = FWRTuning::Get();
	FRandomStream R(Seed);
	const float Thick = T.Num(TEXT("groundCover.density"), 1.f), Area = Size * Size / 10000.f, Dim = T.Num(TEXT("groundCover.tone"), 0.62f);
	const auto Try = [&](EKind Kind, float PerM2, const TFunctionRef<float(const FSpot&)>& Weight, const FVector2D& Scale, const FLinearColor* Second, float Amount)
	{
		const int32 N = FMath::RoundToInt(PerM2 * Thick * Area + R.FRandRange(-0.5f, 0.5f));
		for (int32 n = 0; n < N; ++n)
		{
			const FVector2D U(R.FRand(), R.FRand());
			const float Dice = R.FRand(), Big = R.FRand(), Yaw = R.FRand() * 2.f * PI, Tone = Dim * Row.Shade * R.FRandRange(0.88f, 1.12f);
			const int32 Va = R.RandHelper(Variants);
			const float Fx = float(U.X) * (Nq - 1), Fy = float(U.Y) * (Nq - 1);
			const int32 i = FMath::Clamp(int32(Fx), 0, Nq - 2), j = FMath::Clamp(int32(Fy), 0, Nq - 2);
			const float A = Fx - i, B = Fy - j;
			const int32 Q[4] = { j * Nq + i, j * Nq + i + 1, (j + 1) * Nq + i, (j + 1) * Nq + i + 1 };
			const float W[4] = { (1 - A) * (1 - B), A * (1 - B), (1 - A) * B, A * B };
			FSpot G;
			G.Col = FLinearColor(0, 0, 0, 0);
			G.Grass = 0.f;
			G.Layers[3] = 0.f;
			float Ok = 0.f, Best = 0.f;
			for (int32 q = 0; q < 4; ++q)
			{
				const FSpot& O = S[Q[q]];
				if (O.bNo) continue;
				Ok += W[q];
				G.Col += O.Col * W[q];
				G.Grass += O.Grass * W[q];
				G.Flowers += O.Flowers * W[q];
				for (int32 k = 0; k < 6; ++k) G.Layers[k] += O.Layers[k] * W[q];
				if (W[q] > Best) { Best = W[q]; G.Petal = O.Petal; }
			}
			if (Ok < 0.6f || Dice > Weight(G)) continue;
			G.Col /= Ok;
			const FVector2D P = Origin + U * Size;
			const FVector Nrm = FVector(-((H[Q[1]] - H[Q[0]]) * (1 - B) + (H[Q[3]] - H[Q[2]]) * B) / St, -((H[Q[2]] - H[Q[0]]) * (1 - A) + (H[Q[3]] - H[Q[1]]) * A) / St, 1.f).GetSafeNormal();
			if (Nrm.Z < 0.6f) continue;
			const float Sz = FMath::Lerp(float(Scale.X), float(Scale.Y), Big);
			const FLinearColor Two = (Second ? *Second : G.Petal) * (Kind == Flower ? 1.f : Dim * 1.15f);
			const float K = Tone * FMath::Lerp(1.f, 0.5f, FMath::Clamp(G.Layers[4] / Ok, 0.f, 1.f));
			Set.Add(Kind, Va, FTransform(FQuat::FindBetweenNormals(FVector::UpVector, Nrm) * FQuat(FVector::UpVector, Yaw), FVector(P, ZAt(P) - 1.f), FVector(FMath::Lerp(1.f, Sz, 0.4f), FMath::Lerp(1.f, Sz, 0.4f), Sz)),
				FLinearColor(G.Col.R * K, G.Col.G * K, G.Col.B * K), Two, Amount);
		}
	};
	const auto Step = [](float A, float B, float X) { return FMath::SmoothStep(A, B, X); };
	const auto On = [](const FSpot& G, const float* W) { float Sum = 0.f; for (int32 k = 0; k < 6; ++k) Sum += G.Layers[k] * W[k]; return Sum; };
	const float Tuft = FMath::Min(1.f, Row.TipAmount * 1.7f);
	const FLinearColor Stone(0.32f, 0.31f, 0.29f), Dead(0.26f, 0.13f, 0.05f);
	Try(Lawn, Row.Lawn, [&](const FSpot& G) { return G.Grass * Step(0.08f, 0.5f, On(G, Row.LawnOn)); }, Row.Height, &Row.Tip, Row.TipAmount);
	Try(Tussock, Row.Tussock, [&](const FSpot& G) { return G.Grass * Step(0.1f, 0.5f, G.Layers[3]); }, FVector2D(0.7, 1.2) * Row.Height.Y, &Row.Tip, Tuft);
	Try(Mat, Row.Mat, [&](const FSpot& G) { return FMath::Max(0.35f, G.Grass) * Step(0.1f, 0.6f, On(G, Row.MatOn)); }, FVector2D(0.7, 1.4), &Row.Tip, 0.15f);
	Try(Pebbles, Row.Pebbles, [&](const FSpot& G) { return 0.12f + 0.88f * Step(0.15f, 0.8f, G.Layers[4] + 0.2f * G.Layers[2]); }, FVector2D(0.6, 1.5), &Stone, 0.25f);
	Try(Leaves, Row.Leaves, [&](const FSpot& G) { return Step(0.1f, 0.6f, G.Layers[0]); }, FVector2D(0.8, 1.2), &Dead, 0.8f);
	Try(Flower, Row.Flower, [&](const FSpot& G) { return G.Flowers; }, FVector2D(0.7, 1.2), nullptr, 0.f);
}

void AWRGroundCover::Put(const FPatchSet& Set, AActor* On, int32 Lod, float Cull, TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>>& Out)
{
	using namespace WRGroundCoverImpl;
	if (!bReady || !On) return;
	for (int32 k = 0; k < Kinds * Variants; ++k)
	{
		if (Set.Xf[k].Num() == 0) continue;
		UInstancedStaticMeshComponent* P = Lod < 0 ? NewObject<UHierarchicalInstancedStaticMeshComponent>(On) : NewObject<UInstancedStaticMeshComponent>(On);
		P->SetStaticMesh(Meshes[k]);
		P->SetMaterial(0, k / Variants == Pebbles ? HardMat : Lod < 0 ? FarMat : SoftMat);
		P->SetupAttachment(On->GetRootComponent());
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->SetCanEverAffectNavigation(false);
		P->SetGenerateOverlapEvents(false);
		P->SetCastShadow(false);
		P->SetAffectDynamicIndirectLighting(false);
		P->SetAffectDistanceFieldLighting(false);
		P->bReceivesDecals = false;
		if (Lod >= 0) P->SetForcedLodModel(Lod + 1);
		P->SetCullDistances(0, int32(Cull));
		P->SetNumCustomDataFloats(7);
		P->RegisterComponent();
		P->AddInstances(Set.Xf[k], false, false, false);
		for (int32 i = 0; i < Set.Xf[k].Num(); ++i) P->SetCustomData(i, MakeArrayView(&Set.Data[k][i * 7], 7), i == Set.Xf[k].Num() - 1);
		Out.Add(P);
	}
}

void AWRGroundCover::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bReady || (Clock -= DeltaSeconds) > 0.f) return;
	const FWRLandDef* D = WRLand::MapLand();
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!D || !PC || !PC->PlayerCameraManager) return;
	const FWRTuning& T = FWRTuning::Get();
	Clock = 0.05f;
	if (bAgain)
	{
		bAgain = false;
		LoadTable();
		for (TPair<FIntPoint, FCell>& C : Cells) Drop(C.Value);
		Cells.Reset();
	}
	const float Size = T.Num(TEXT("groundCover.cell"), 12.f), Range = T.Num(TEXT("groundCover.range"), 68.f);
	const FVector Cam = PC->PlayerCameraManager->GetCameraLocation();
	const FVector2D View = D->ToMap(Cam);
	const float Over = float(Cam.Z) / 100.f - D->Height(View);
	// High over the land or down in the rock under it, none of it shows.
	const bool bShow = Over < T.Num(TEXT("groundCover.maxHeight"), 60.f) && Over > -6.f;
	const auto Away = [&](const FIntPoint& C) { return float(FVector2D::Distance(View, (FVector2D(C) + FVector2D(0.5, 0.5)) * Size)); };
	for (auto It = Cells.CreateIterator(); It; ++It)
	{
		if (bShow && Away(It.Key()) < Range + Size * 1.4f) continue;
		Drop(It.Value());
		It.RemoveCurrent();
	}
	if (!bShow) return;
	// Bases: what stands in each cell, looked at now and then (a floor laid on the grass flattens it).
	if ((PieceClock -= 0.05f) <= 0.f)
	{
		PieceClock = 1.5f;
		PieceCount.Reset();
		for (TActorIterator<AWRBuildPiece> It(GetWorld()); It; ++It)
		{
			const FVector2D M = D->ToMap(It->GetActorLocation());
			if (FVector2D::Distance(M, View) < Range + Size) PieceCount.FindOrAdd(FIntPoint(FMath::FloorToInt(M.X / Size), FMath::FloorToInt(M.Y / Size)))++;
		}
	}
	const float Lod1 = T.Num(TEXT("groundCover.lod1"), 15.f), Lod2 = T.Num(TEXT("groundCover.lod2"), 34.f);
	const auto LodAt = [&](float A) { return A < Lod1 ? 0 : A < Lod2 ? 1 : 2; };
	// The nearest cells first, a few a step (all of them within a second or two of arriving).
	TArray<TPair<float, FIntPoint>> Want;
	const int32 X0 = FMath::FloorToInt((View.X - Range) / Size), X1 = FMath::FloorToInt((View.X + Range) / Size), Y0 = FMath::FloorToInt((View.Y - Range) / Size), Y1 = FMath::FloorToInt((View.Y + Range) / Size);
	int32 Swaps = 0;
	for (int32 y = Y0; y <= Y1; ++y) for (int32 x = X0; x <= X1; ++x)
	{
		const FIntPoint C(x, y);
		const float A = Away(C);
		if (A > Range + Size * 0.71f) continue;
		FCell* Have = Cells.Find(C);
		const int32* N = PieceCount.Find(C);
		if (!Have || Have->Pieces != (N ? *N : 0)) { Want.Emplace(A, C); continue; }
		const int32 Lod = LodAt(A);
		// (a little way past the line before it goes back, so standing on it doesn't flicker)
		if (Lod != Have->Lod && Swaps < 6 && LodAt(A + (Lod > Have->Lod ? -1.5f : 1.5f)) == Lod)
		{
			++Swaps;
			Have->Lod = Lod;
			for (UInstancedStaticMeshComponent* P : Have->Parts) if (P) P->SetForcedLodModel(Lod + 1);
		}
	}
	Want.Sort([](const TPair<float, FIntPoint>& A, const TPair<float, FIntPoint>& B) { return A.Key < B.Key; });
	const double Until = FPlatformTime::Seconds() + T.Num(TEXT("groundCover.msPerStep"), 1.2f) / 1000.0;
	for (const TPair<float, FIntPoint>& W : Want)
	{
		FCell& Cell = Cells.FindOrAdd(W.Value);
		Drop(Cell);
		const int32* N = PieceCount.Find(W.Value);
		Cell.Pieces = N ? *N : 0;
		Grow(W.Value, Cell, LodAt(W.Key));
		if (FPlatformTime::Seconds() > Until) break;
	}
}

void AWRGroundCover::Grow(const FIntPoint& C, FCell& Cell, int32 Lod)
{
	using namespace WRGroundCoverImpl;
	QUICK_SCOPE_CYCLE_COUNTER(STAT_WRCover_Grow);
	Cell.Lod = Lod;
	const FWRLandDef* D = WRLand::MapLand();
	const FWRTuning& T = FWRTuning::Get();
	const float Size = T.Num(TEXT("groundCover.cell"), 12.f);
	const FVector2D O = FVector2D(C) * Size;
	const FRow& Row = RowFor(WRBiome::At(GetWorld(), D->ToWorld(O + FVector2D(Size, Size) * 0.5f, D->Height(O + FVector2D(Size, Size) * 0.5f) + 0.5f)));
	// The ground's mix and colour at its own samples over the cell (they cost a few noises each), blended between.
	const float St = D->HfStep;
	const int32 I0 = FMath::FloorToInt((O.X - D->HfOrigin.X) / St), J0 = FMath::FloorToInt((O.Y - D->HfOrigin.Y) / St), Nq = FMath::CeilToInt(Size / St) + 2;
	struct FSample { FLinearColor C; float L[6]; float H; FVector N; bool bNo; };
	TArray<FSample, TInlineAllocator<36>> S;
	S.SetNum(Nq * Nq);
	bool bAny = false;
	for (int32 j = 0; j < Nq; ++j) for (int32 i = 0; i < Nq; ++i)
	{
		FSample& Q = S[j * Nq + i];
		const int32 I = I0 + i, J = J0 + j;
		Q.H = D->HfSample(I, J);
		const float Dx = (D->HfSample(I + 1, J) - D->HfSample(I - 1, J)) / (2.f * St), Dy = (D->HfSample(I, J + 1) - D->HfSample(I, J - 1)) / (2.f * St);
		Q.N = FVector(-Dx, -Dy, 1.f).GetSafeNormal();
		const uint8 Cls = D->HfSurfaceAt(I, J);
		Q.bNo = Cls == FWRLandDef::HfHidden || Q.H < 0.15f || Q.N.Z < 0.72f || D->HfWet(I, J) > 0.6f;
		if (Q.bNo) { Q.C = FLinearColor::Black; for (float& L : Q.L) L = 0.f; continue; }
		float Rough = 0.9f;
		Q.C = D->HfGround(I, J, Q.N, Rough);
		D->HfLayers(I, J, Q.L);
		// Snow and ice, and glassy ground: nothing on them (they keep their own look).
		const float Lum = Q.C.GetLuminance();
		if (Rough < 0.3f || (Lum > 0.42f && Q.C.B > Q.C.R - 0.05f)) { Q.bNo = true; for (float& L : Q.L) L = 0.f; continue; }
		bAny = true;
	}
	if (!bAny) return;
	const TArray<FClear>* Clear = Clears.Find(C);
	// (what stands here: a floor's own square, its foundation's edge)
	TArray<FVector2D, TInlineAllocator<16>> Built;
	if (PieceCount.Num())
	{
		for (TActorIterator<AWRBuildPiece> It(GetWorld()); It; ++It)
		{
			const FVector2D M = D->ToMap(It->GetActorLocation());
			if (M.X > O.X - 2.5f && M.X < O.X + Size + 2.5f && M.Y > O.Y - 2.5f && M.Y < O.Y + Size + 2.5f) Built.Add(M);
		}
	}
	FRandomStream R(int32(HashCombine(GetTypeHash(C.X * 92821 + 17), GetTypeHash(C.Y * 68917 + 5))));
	TArray<FTransform> Xf[Kinds * Variants];
	TArray<float> Data[Kinds * Variants];
	const float Thick = T.Num(TEXT("groundCover.density"), 1.f), Area = Size * Size;
	// (the ground's own texture darkens its colour: the blades are held to what it comes to)
	const float Dim = T.Num(TEXT("groundCover.tone"), 0.62f);
	const auto Try = [&](EKind Kind, float PerM2, const TFunctionRef<float(const float*)>& Weight, const FVector2D& Scale, const FLinearColor& Second, float Amount)
	{
		const int32 N = FMath::RoundToInt(PerM2 * Thick * Area + R.FRandRange(-0.5f, 0.5f));
		for (int32 n = 0; n < N; ++n)
		{
			const FVector2D M = O + FVector2D(R.FRand(), R.FRand()) * Size;
			const float Dice = R.FRand(), Big = R.FRand(), Yaw = R.FRand() * 360.f, Tone = Dim * R.FRandRange(0.88f, 1.12f);
			const int32 Va = R.RandHelper(Variants);
			const float Fx = float((M.X - D->HfOrigin.X) / St) - I0, Fy = float((M.Y - D->HfOrigin.Y) / St) - J0;
			const int32 i = FMath::Clamp(int32(Fx), 0, Nq - 2), j = FMath::Clamp(int32(Fy), 0, Nq - 2);
			const FSample* Q[4] = { &S[j * Nq + i], &S[j * Nq + i + 1], &S[(j + 1) * Nq + i], &S[(j + 1) * Nq + i + 1] };
			const float U = Fx - i, V = Fy - j, W[4] = { (1 - U) * (1 - V), U * (1 - V), (1 - U) * V, U * V };
			float L[6] = { 0, 0, 0, 0, 0, 0 };
			FLinearColor Col(0, 0, 0, 0);
			FVector Nrm = FVector::ZeroVector;
			float Ok = 0.f;
			for (int32 q = 0; q < 4; ++q)
			{
				if (Q[q]->bNo) continue;
				Ok += W[q];
				Col += Q[q]->C * W[q];
				Nrm += Q[q]->N * W[q];
				for (int32 k = 0; k < 6; ++k) L[k] += Q[q]->L[k] * W[q];
			}
			if (Ok < 0.45f || Dice > Weight(L)) continue;
			Col /= Ok;
			bool bIn = false;
			if (Clear) for (const FClear& Z : *Clear)
			{
				const FVector2D Rel = (M - Z.C).GetRotated(-Z.Yaw);
				const float Out = float(FVector2D(FMath::Max(0.0, FMath::Abs(Rel.X) - Z.Half.X), FMath::Max(0.0, FMath::Abs(Rel.Y) - Z.Half.Y)).Size());
				if (Out < 0.5f || (Out < Z.Soft && Big * Z.Soft > Out)) { bIn = true; break; }
			}
			for (const FVector2D& B : Built) if (FMath::Abs(M.X - B.X) < 2.0f && FMath::Abs(M.Y - B.Y) < 2.0f) { bIn = true; break; }
			if (bIn) continue;
			const float Sz = FMath::Lerp(float(Scale.X), float(Scale.Y), Big);
			const FQuat Rot = FQuat::FindBetweenNormals(FVector::UpVector, Nrm.GetSafeNormal()) * FQuat(FVector::UpVector, FMath::DegreesToRadians(Yaw));
			const int32 At = Kind * Variants + Va;
			Xf[At].Emplace(Rot, D->ToWorld(M, D->Height(M) - 0.01f), FVector(FMath::Lerp(1.f, Sz, 0.4f), FMath::Lerp(1.f, Sz, 0.4f), Sz));
			const float Second2 = Kind == Flower ? 1.f : Dim * 1.15f;
			// (the stones texture is darker than the ground's own colour: what lies on it is as dark, or it reads as white chips)
			const float T = Tone * Row.Shade * FMath::Lerp(1.f, 0.5f, FMath::Clamp(L[4] / Ok, 0.f, 1.f));
			Data[At].Append({ Col.R * T, Col.G * T, Col.B * T, Second.R * Second2, Second.G * Second2, Second.B * Second2, Amount });
		}
	};
	const auto Step = [](float A, float B, float X) { return FMath::SmoothStep(A, B, X); };
	const auto On = [](const float* L, const float* W) { float S = 0.f; for (int32 k = 0; k < 6; ++k) S += L[k] * W[k]; return S; };
	// HfLayers: 0 litter, 1 moss, 2 soil, 3 grass, 4 stones, 5 sand.
	Try(Lawn, Row.Lawn, [&](const float* L) { return Step(0.08f, 0.5f, On(L, Row.LawnOn)); }, Row.Height, Row.Tip, Row.TipAmount);
	Try(Tussock, Row.Tussock, [&](const float* L) { return Step(0.1f, 0.5f, L[3]); }, FVector2D(0.7, 1.2) * Row.Height.Y, Row.Tip, FMath::Min(1.f, Row.TipAmount * 1.7f));
	if (Row.Bare > 0.f) Try(Tussock, Row.Bare, [&](const float* L) { return 1.f - Step(0.3f, 0.8f, L[4]); }, FVector2D(0.45, 1.0) * Row.Height.Y, Row.Tip, FMath::Min(1.f, Row.TipAmount * 1.7f));
	Try(Mat, Row.Mat, [&](const float* L) { return Step(0.1f, 0.6f, On(L, Row.MatOn)); }, FVector2D(0.7, 1.4), Row.Tip, 0.15f);
	Try(Pebbles, Row.Pebbles, [&](const float* L) { return 0.12f + 0.88f * Step(0.15f, 0.8f, L[4] + 0.2f * L[2]); }, FVector2D(0.6, 1.5), FLinearColor(0.32f, 0.31f, 0.29f), 0.25f);
	Try(Leaves, Row.Leaves, [&](const float* L) { return Step(0.1f, 0.6f, L[0]); }, FVector2D(0.8, 1.2), FLinearColor(0.26f, 0.13f, 0.05f), 0.8f);
	if (Row.Petals.Num() && Row.Flower > 0.f)
	{
		// (a stretch of one flower, a few of the next: drifts, not confetti)
		const int32 Kinds2 = 1 + R.RandHelper(2);
		for (int32 k = 0; k < Kinds2; ++k) Try(Flower, Row.Flower / Kinds2, [&](const float* L) { return Step(0.25f, 0.6f, L[3] + 0.3f * L[1]); }, FVector2D(0.7, 1.2), Row.Petals[R.RandHelper(Row.Petals.Num())], 0.f);
	}
	const float Cull = (T.Num(TEXT("groundCover.range"), 68.f) + Size) * 100.f;
	for (int32 k = 0; k < Kinds * Variants; ++k)
	{
		if (Xf[k].Num() == 0) continue;
		UInstancedStaticMeshComponent* P = NewObject<UInstancedStaticMeshComponent>(this);
		P->SetStaticMesh(Meshes[k]);
		P->SetMaterial(0, k / Variants == Pebbles ? HardMat : SoftMat);
		P->SetupAttachment(RootComponent);
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->SetCanEverAffectNavigation(false);
		P->SetGenerateOverlapEvents(false);
		// (its shade is in its colour: thousands of blades in the shadow maps cost more than they showed)
		P->SetCastShadow(false);
		P->SetAffectDynamicIndirectLighting(false);
		P->SetAffectDistanceFieldLighting(false);
		P->bReceivesDecals = false;
		P->SetForcedLodModel(Lod + 1);
		P->SetCullDistances(0, int32(Cull));
		P->SetNumCustomDataFloats(7);
		P->RegisterComponent();
		P->AddInstances(Xf[k], false, true, false);
		for (int32 i = 0; i < Xf[k].Num(); ++i) P->SetCustomData(i, MakeArrayView(&Data[k][i * 7], 7), i == Xf[k].Num() - 1);
		Cell.Parts.Add(P);
	}
}
