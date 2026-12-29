#pragma once

// The Graveyard's scenery kit (shared by WRGraveScenery*.cpp and WRGraveCatacombs.cpp): the Graveyard palette (GY 2.1:
// bruise violet, ash, chalk, bone, yew black-green, soul-green grave-light, soulstone blue-green) and the pieces every
// place is built from, on the forest's FBuild (WRForestSceneryKit.h: one site's day / night blocks, code mesh, collision
// boxes, tree kit, night lamps). Real measures (build-biome-graveyard.md 1): headstones 0.6-1.2 m tall and 8-15 cm thick
// at the head (west) end of a 2 m grave, facing east; old ones lean back as the grave sinks; tōrō are six parts (hōju,
// kasa, hibukuro, chūdai, sao, kiso); a mortsafe is an iron cage 1.9 x 0.8 x 1.1 m, bars 2.5 cm at 10 cm centres.
// Every free function is inline and lives in WRGraveLook (unity builds join the files).

#include "WRForestSceneryKit.h"
#include "WRGraveTypes.h"
#include "WRLand.h"
#include "WRTuning.h"
#include "Dom/JsonObject.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Dom/JsonValue.h"

namespace WRGraveLook
{
	using WRForestLook::FBuild;
	using FSurf = WRLookKit::FSurf;
	using WRForestLook::Rgb;

	// ---- the palette (linear, dimmed as the look kit's tinted blocks want it) ----
	inline FSurf Chalk(float K = 1.f) { return FSurf::Stone(Rgb(230, 225, 211) * 0.62f * K, 0.94f); }
	inline FSurf Limestone(float K = 1.f) { return FSurf::Stone(Rgb(180, 175, 164) * 0.58f * K, 0.9f); }
	inline FSurf GreyStone(float K = 1.f) { return FSurf::Stone(Rgb(138, 133, 128) * 0.55f * K, 0.9f); }
	inline FSurf DarkStone(float K = 1.f) { return FSurf::Stone(Rgb(90, 86, 82) * 0.55f * K, 0.9f); }
	inline FSurf Slate(float K = 1.f) { return FSurf::Stone(Rgb(72, 76, 82) * 0.6f * K, 0.7f); }
	inline FSurf Bone(float K = 1.f) { return FSurf::Stone(Rgb(217, 207, 184) * 0.66f * K, 0.78f); }
	inline FSurf Moss(float K = 1.f) { return FSurf::Moss(Rgb(79, 91, 58) * 0.48f * K); }
	inline FSurf Lichen(float K = 1.f) { return FSurf::Cloth(Rgb(150, 156, 120) * 0.5f * K); }
	inline FSurf Verdigris(float K = 1.f) { return FSurf::Steel(Rgb(78, 140, 122) * 0.5f * K, 0.62f); }
	inline FSurf Bronze(float K = 1.f) { return FSurf::Steel(Rgb(122, 90, 52) * 0.55f * K, 0.45f); }
	inline FSurf Iron(float K = 1.f) { return FSurf::Steel(FLinearColor(0.03f, 0.028f, 0.027f) * K, 0.7f); }
	inline FSurf Rust(float K = 1.f) { return FSurf::Steel(Rgb(98, 52, 30) * 0.45f * K, 0.85f); }
	inline FSurf Timber(float K = 1.f) { return FSurf::Wood(Rgb(84, 68, 54) * 0.45f * K); }
	inline FSurf OldWood(float K = 1.f) { return FSurf::Wood(Rgb(110, 102, 92) * 0.45f * K); }
	inline FSurf Black(float K = 1.f) { return FSurf::Wood(Rgb(26, 24, 24) * 0.6f * K); }
	inline FSurf Soil(float K = 1.f) { return FSurf::Cloth(Rgb(59, 53, 48) * 0.5f * K); }
	inline FSurf Turf(float K = 1.f) { return FSurf::Cloth(Rgb(110, 122, 94) * 0.45f * K); }
	inline FSurf Linen(float K = 1.f) { return FSurf::Cloth(Rgb(214, 208, 192) * 0.5f * K); }
	inline FSurf Sackcloth(float K = 1.f) { return FSurf::Cloth(Rgb(150, 132, 104) * 0.45f * K); }
	inline FSurf Wax(float K = 1.f) { return FSurf::Glaze(Rgb(232, 221, 176) * 0.62f * K, 0.55f); }
	inline FSurf Lime(float K = 1.f) { return FSurf::Stone(Rgb(237, 235, 224) * 0.72f * K, 0.96f); }
	inline FSurf Slag(float K = 1.f) { return FSurf::Glaze(Rgb(40, 38, 40) * 0.6f * K, 0.35f); }
	inline FSurf Paper(float K = 1.f) { return FSurf::Cloth(Rgb(232, 222, 190) * 0.55f * K); }
	/** Grave-light: the pale soul-green that never goes out (#9FE3C0). */
	inline FSurf GraveLight(float Glow) { return FSurf::Lit(Rgb(159, 227, 192) * 0.6f, Glow); }
	/** Candle flame / a lantern's warm light (#FFC870). */
	inline FSurf Candle(float Glow) { return FSurf::Lit(Rgb(255, 200, 112) * 0.6f, Glow); }
	/** Soulstone: clear with a pale-green inner glow fresh on bone (#2F7F86 once in air). */
	inline FSurf Soulstone(float Glow) { FSurf S = FSurf::Glass(Rgb(120, 200, 170) * 0.45f, Glow); return S; }
	inline FSurf Water() { return FSurf::Glaze(Rgb(46, 60, 64) * 0.45f, 0.04f); }
	inline FLinearColor GraveLightC() { return FLinearColor(FColor(159, 227, 192)); }
	inline FLinearColor CandleC() { return FLinearColor(FColor(255, 200, 112)); }
	inline FLinearColor BoneC() { return Rgb(217, 207, 184) * 0.66f; }
	inline FLinearColor RootC() { return Rgb(92, 76, 58) * 0.5f; }
	inline FLinearColor YewC() { return Rgb(122, 74, 52) * 0.45f; }
	inline FLinearColor RopeC() { return Rgb(156, 132, 96) * 0.5f; }
	inline FLinearColor BlackC() { return WRForestLook::BlackC(); }

	/** The ground (local Z) under a local XY from the land's own samples (no trace: thousands of stones). */
	inline float GZ(const FBuild& B, float X, float Y)
	{
		const FVector W = B.T.TransformPosition(FVector(X, Y, 0.f));
		float Z = 0.f;
		if (!WRLand::GroundUnder(W, Z)) return B.G(X, Y);
		return float(B.T.InverseTransformPosition(FVector(W.X, W.Y, Z)).Z);
	}
	inline FVector GAt(const FBuild& B, float X, float Y, float Lift = 0.f) { return FVector(X, Y, GZ(B, X, Y) + Lift); }
	/** Fourteen halvings between In, inside (a room, say), and Out, outside, IsIn(the middle) telling which: In and Out
	 *  close on the wall between them (points, or distances along a line). */
	template <typename TPoint, typename FIsIn>
	inline void BisectWall(TPoint& In, TPoint& Out, const FIsIn& IsIn)
	{
		for (int32 s = 0; s < 14; ++s)
		{
			const TPoint Mid = (In + Out) * 0.5f;
			if (IsIn(Mid)) In = Mid; else Out = Mid;
		}
	}

	inline UMaterialInterface* MapStillWater(AActor* Act);
	/** A water surface (a procedural mesh with the pack's river or lake material). */
	inline UProceduralMeshComponent* WaterMesh(AActor* Act, bool bRiver)
	{
		if (Act->GetNetMode() == NM_DedicatedServer) return nullptr;
		UProceduralMeshComponent* P = NewObject<UProceduralMeshComponent>(Act);
		P->SetupAttachment(Act->GetRootComponent());
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->SetCanEverAffectNavigation(false);
		P->RegisterComponent();
		UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, *FWRTuning::Get().Str(bRiver ? TEXT("hazards.water.material") : TEXT("graveyardWorld.pondMaterial"), bRiver ? TEXT("/Game/WaterMaterials/Materials/M_River.M_River") : TEXT("/Game/WaterMaterials/Materials/M_Lake.M_Lake")));
		if (!M) M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/WaterMaterials/Materials/M_Lake.M_Lake"));
		// (round 2, the round island: the pack's translucent lake and river read as a dry grey disc there; the round
		// island's lake water instead, MapStillWater, defined below the kit)
		if (UMaterialInterface* Still = MapStillWater(Act)) M = Still;
		if (M) P->SetMaterial(0, M);
		return P;
	}
	/** A ribbon of water through local points (per-point widths), U along the flow. */
	inline void WaterRibbon(AActor* Act, const TArray<FVector>& Pts, const TArray<float>& Widths)
	{
		UProceduralMeshComponent* P = WaterMesh(Act, true);
		if (!P || Pts.Num() < 2) return;
		TArray<FVector> V; TArray<int32> Tr; TArray<FVector> N; TArray<FVector2D> UV;
		float Along = 0.f;
		for (int32 i = 0; i < Pts.Num(); ++i)
		{
			const FVector D = (Pts[FMath::Min(i + 1, Pts.Num() - 1)] - Pts[FMath::Max(i - 1, 0)]).GetSafeNormal2D();
			const FVector Side(-D.Y, D.X, 0.f);
			if (i > 0) Along += float(FVector::Dist(Pts[i], Pts[i - 1]));
			V.Add(Pts[i] - Side * Widths[i] * 0.5f);
			V.Add(Pts[i] + Side * Widths[i] * 0.5f);
			N.Add(FVector::UpVector); N.Add(FVector::UpVector);
			UV.Add(FVector2D(Along / 400.f, 0.f)); UV.Add(FVector2D(Along / 400.f, 1.f));
			// (round 2: wound the other way it faced down, and from above the stream wasn't there)
			if (i > 0) { const int32 b = (i - 1) * 2; Tr.Append({ b, b + 1, b + 2, b + 1, b + 3, b + 2 }); }
		}
		P->CreateMeshSection(0, V, Tr, N, UV, {}, {}, false);
	}
	/** An elliptical water surface (the Lantern Pond, the cisterns, a flooded stair) at Centre's height. */
	inline void WaterPond(AActor* Act, const FVector& Centre, float Rx, float Ry, float Yaw = 0.f, bool bRect = false)
	{
		UProceduralMeshComponent* P = WaterMesh(Act, false);
		if (!P) return;
		TArray<FVector> V; TArray<int32> Tr; TArray<FVector> N; TArray<FVector2D> UV;
		const FRotator R(0.f, Yaw, 0.f);
		if (bRect)
		{
			for (int32 c = 0; c < 4; ++c) { V.Add(Centre + R.RotateVector(FVector(c % 2 ? Rx : -Rx, c < 2 ? -Ry : Ry, 0.f))); N.Add(FVector::UpVector); UV.Add(FVector2D(c % 2, c < 2 ? 0 : 1) * (Rx / 200.f)); }
			Tr.Append({ 0, 2, 1, 1, 2, 3 });
		}
		else
		{
			V.Add(Centre); N.Add(FVector::UpVector); UV.Add(FVector2D(0.5f, 0.5f));
			const int32 S = 40;
			for (int32 i = 0; i <= S; ++i)
			{
				const float A = 2.f * PI * i / S;
				V.Add(Centre + R.RotateVector(FVector(FMath::Cos(A) * Rx, FMath::Sin(A) * Ry, 0.f)));
				N.Add(FVector::UpVector);
				UV.Add(FVector2D(0.5f + 0.5f * FMath::Cos(A), 0.5f + 0.5f * FMath::Sin(A)) * (Rx / 400.f));
				if (i > 0) Tr.Append({ 0, i + 1, i });
			}
		}
		P->CreateMeshSection(0, V, Tr, N, UV, {}, {}, false);
	}


	/** A tōrō (kasuga-dōrō) of the Lantern Mourners: kiso (hex base), sao (pillar), chūdai (platform), hibukuro (the
	 *  fire box with a window each side), kasa (the roof with its four corners turned up), hōju (the jewel finial). Its
	 *  grave-light burns pale green at night (a night block in the fire box) and, with bLamp, a real light (lit by the
	 *  world's light step near the viewer). Scale 1 = 1.9 m. Tilt / Split for the old and the broken ones. */
	inline void Toro(FBuild& B, const FVector& Base, float Yaw, float Scale = 1.f, bool bLamp = false, float Tilt = 0.f, bool bUnlit = false, bool bGold = false)
	{
		const FRotator R(Tilt, Yaw, Tilt * 0.5f);
		const auto P = [&](float X, float Y, float Z) { return Base + R.RotateVector(FVector(X, Y, Z) * Scale); };
		const FSurf S = GreyStone(0.95f);
		const FSurf L = Lichen(0.9f);
		const float Sc = Scale;
		B.K.Hex(S, Base.X, Base.Y, Base.Z - 12.f * Sc, Base.Z + 16.f * Sc, 40.f * Sc, Yaw);                 // kiso
		B.K.Add(L, FVector(64.f, 64.f, 4.f) * Sc, P(0, 0, 17.f), R);
		B.K.Add(S, FVector(24.f, 24.f, 74.f) * Sc, P(0, 0, 54.f), R, EWRLookMesh::Cylinder);               // sao
		B.K.Add(S, FVector(30.f, 30.f, 6.f) * Sc, P(0, 0, 90.f), R, EWRLookMesh::Cylinder);
		B.K.Hex(S, P(0, 0, 0).X, P(0, 0, 0).Y, P(0, 0, 94.f).Z, P(0, 0, 108.f).Z, 30.f * Sc, Yaw + 30.f);    // chūdai
		// The hibukuro: four corner posts, a solid back and front frame, the window openings showing the light.
		for (int32 c = 0; c < 4; ++c) B.K.Add(S, FVector(9.f, 9.f, 40.f) * Sc, P(c % 2 ? 19.f : -19.f, c < 2 ? -19.f : 19.f, 128.f), R);
		B.K.Add(S, FVector(46.f, 46.f, 5.f) * Sc, P(0, 0, 110.f), R);
		B.K.Add(S, FVector(46.f, 46.f, 5.f) * Sc, P(0, 0, 146.f), R);
		const FSurf Box = bUnlit ? DarkStone(0.4f) : bGold ? FSurf::Lit(Rgb(255, 196, 96) * 0.6f, 6.f) : GraveLight(5.f);
		if (bUnlit) B.K.Add(Box, FVector(28.f, 28.f, 30.f) * Sc, P(0, 0, 128.f), R);
		else
		{
			// Day: a dim paper screen in the window; night: the light itself (the readable night: dotted green roads).
			B.K.Add(Paper(0.8f), FVector(30.f, 30.f, 30.f) * Sc, P(0, 0, 128.f), R);
			B.N.Add(Box, FVector(31.f, 31.f, 31.f) * Sc, P(0, 0, 128.f), R);
		}
		// The kasa: a broad slab, a second step, the four corners turned up (warabite).
		B.K.Add(S, FVector(92.f, 92.f, 12.f) * Sc, P(0, 0, 155.f), R);
		B.K.Add(S, FVector(66.f, 66.f, 14.f) * Sc, P(0, 0, 166.f), R);
		B.K.Add(L, FVector(70.f, 70.f, 3.f) * Sc, P(0, 0, 174.f), R);
		for (int32 c = 0; c < 4; ++c) B.K.Add(S, FVector(16.f, 16.f, 10.f) * Sc, P(c % 2 ? 44.f : -44.f, c < 2 ? -44.f : 44.f, 163.f), FRotator(R.Pitch + 10.f, R.Yaw + 45.f + 90.f * c, R.Roll));
		// The hōju: a jewel on a lotus collar.
		B.K.Add(S, FVector(20.f, 20.f, 6.f) * Sc, P(0, 0, 177.f), R, EWRLookMesh::Cylinder);
		B.K.Spike(S, P(0, 0, 179.f), R.RotateVector(FVector::UpVector), 16.f * Sc, 18.f * Sc);
		if (bLamp && !bUnlit) B.Lamp(P(0, 0, 128.f), bGold ? CandleC() : GraveLightC(), bGold ? 1600.f : 1100.f, 900.f * Sc);
	}

	/** A headstone at the head (west) end of a grave, facing east (+X of Yaw): Style 0 slab (round-shouldered), 1 cross in
	 *  a ring (a wheel-head), 2 a tōrō-topped stone (the Mourners' own), 3 a wooden marker gone grey. H the stone's
	 *  height (cm). Lean: degrees back (west) as the grave sinks; bFallen: lying face up on its grave. bKerb: the plot's
	 *  low stone kerb. bCollide: a box the size of the stone. Salt varies the details. */
	inline void Headstone(FBuild& B, const FVector& Base, float Yaw, int32 Style, float H, float Lean, bool bFallen, bool bKerb, bool bCollide, int32 Salt, bool bSmith = false)
	{
		const float W = Style == 3 ? 0.3f * H : FMath::Clamp(0.62f * H, 40.f, 76.f);
		const float T = Style == 3 ? 7.f : 9.f + 4.f * B.Rand(Salt);
		const FSurf S = bSmith ? Slag(0.9f + 0.2f * B.Rand(Salt + 4)) : B.Rand(Salt + 1) < 0.55f ? GreyStone(0.85f + 0.3f * B.Rand(Salt + 2)) : Limestone(0.85f + 0.25f * B.Rand(Salt + 3));
		// Lean back (toward -X: the head end sinks), or fallen face up across the grave's head.
		const FRotator R = bFallen ? FRotator(-88.f, Yaw, 4.f * (B.Rand(Salt + 5) - 0.5f)) : FRotator(-Lean, Yaw, 3.f * (B.Rand(Salt + 6) - 0.5f));
		const FVector Pivot = bFallen ? Base + FRotator(0.f, Yaw, 0.f).RotateVector(FVector(T * 0.5f, 0.f, 4.f)) : Base;
		const auto P = [&](float X, float Y, float Z) { return Pivot + R.RotateVector(FVector(X, Y, Z)); };
		if (bKerb)
		{
			// The kerbed plot: a 2.0 x 0.9 m stone frame east of the stone, gravel inside.
			const FRotator Rk(0.f, Yaw, 0.f);
			const auto Q = [&](float X, float Y, float Z) { return Base + Rk.RotateVector(FVector(X, Y, Z)); };
			B.K.Add(GreyStone(0.9f), FVector(200.f, 12.f, 14.f), Q(105.f, -44.f, 3.f), Rk);
			B.K.Add(GreyStone(0.9f), FVector(200.f, 12.f, 14.f), Q(105.f, 44.f, 3.f), Rk);
			B.K.Add(GreyStone(0.9f), FVector(12.f, 100.f, 14.f), Q(204.f, 0.f, 3.f), Rk);
			B.K.Add(Chalk(0.8f), FVector(188.f, 76.f, 6.f), Q(105.f, 0.f, 1.f), Rk);
		}
		switch (Style)
		{
		case 0:
		{
			// A slab sunk 20 cm, its shoulders rounded (a half-cylinder cap), lichen on its north edge.
			B.K.Add(S, FVector(T, W, H * 0.82f), P(0.f, 0.f, H * 0.41f - 20.f), R);
			// The rounded head: a disc through the stone's thickness (its axis along the stone's facing).
			B.K.Add(S, FVector(W, W, T), P(0.f, 0.f, H * 0.82f - 20.f), (R.Quaternion() * FRotator(90.f, 0.f, 0.f).Quaternion()).Rotator(), EWRLookMesh::Cylinder);
			B.K.Add(Lichen(0.9f), FVector(T + 1.f, W * 0.3f, H * 0.3f), P(0.f, -W * 0.36f, H * 0.62f - 20.f), R);
			// The carved panel: a darker inset where a name was.
			B.K.Add(DarkStone(0.7f), FVector(2.f, W * 0.62f, H * 0.3f), P(T * 0.5f, 0.f, H * 0.5f - 20.f), R);
			break;
		}
		case 1:
		{
			// A wheel-head cross: shaft, arms, the ring joining them, a stepped base.
			B.K.Add(S, FVector(T + 14.f, W + 14.f, 24.f), P(0.f, 0.f, -8.f), R);
			B.K.Add(S, FVector(T, W * 0.32f, H), P(0.f, 0.f, H * 0.5f), R);
			B.K.Add(S, FVector(T, W * 1.05f, W * 0.3f), P(0.f, 0.f, H * 0.72f), R);
			// The ring: eight stones round the crossing in the stone's face plane, each laid along the ring's tangent.
			const FVector Fw = R.RotateVector(FVector::ForwardVector), Rt = R.RotateVector(FVector::RightVector), Up = R.RotateVector(FVector::UpVector);
			for (int32 k = 0; k < 8; ++k)
			{
				const float A = FMath::DegreesToRadians(22.5f + 45.f * k);
				const float Rad = W * 0.36f;
				const FVector Tan = -FMath::Sin(A) * Rt + FMath::Cos(A) * Up;
				B.K.Add(S, FVector(Rad * 0.82f, 7.f, T * 0.9f), P(0.f, FMath::Cos(A) * Rad, H * 0.72f + FMath::Sin(A) * Rad), FRotationMatrix::MakeFromXZ(Tan, Fw).Rotator());
			}
			B.K.Add(Lichen(0.85f), FVector(T + 1.f, W * 0.2f, H * 0.4f), P(0.f, -W * 0.1f, H * 0.3f), R);
			break;
		}
		case 2:
		{
			// The Mourners' own: a short square pillar carrying a small lantern house and a roof cap.
			B.K.Add(S, FVector(T + 18.f, W * 0.7f, H * 0.6f), P(0.f, 0.f, H * 0.3f - 15.f), R);
			B.K.Add(S, FVector(T + 26.f, W * 0.8f, 8.f), P(0.f, 0.f, H * 0.6f - 11.f), R);
			B.K.Add(Paper(0.48f), FVector(T + 6.f, W * 0.45f, H * 0.22f), P(0.f, 0.f, H * 0.6f + H * 0.11f - 7.f), R);   // (the paper weathered)
			B.N.Add(GraveLight(3.5f), FVector(T + 8.f, W * 0.47f, H * 0.23f), P(0.f, 0.f, H * 0.6f + H * 0.11f - 7.f), R);
			for (int32 c = 0; c < 4; ++c) B.K.Add(S, FVector(5.f, 5.f, H * 0.22f), P((c % 2 ? 0.5f : -0.5f) * (T + 4.f), (c < 2 ? -0.5f : 0.5f) * W * 0.45f, H * 0.6f + H * 0.11f - 7.f), R);
			B.K.Add(S, FVector(T + 34.f, W * 0.95f, 9.f), P(0.f, 0.f, H * 0.83f - 5.f), R);
			B.K.Spike(S, P(0.f, 0.f, H * 0.83f), R.RotateVector(FVector::UpVector), 14.f, 14.f);
			break;
		}
		default:
		{
			// A wooden marker: a weathered grey post with a cross-board, split along its grain.
			B.K.Add(OldWood(0.9f), FVector(8.f, 10.f, H), P(0.f, 0.f, H * 0.5f - 15.f), R);
			B.K.Add(OldWood(0.85f), FVector(6.f, W * 1.6f, 9.f), P(1.f, 0.f, H * 0.7f), R);
			break;
		}
		}
		if (bCollide && !bFallen)
		{
			const FRotator Rb(0.f, Yaw, 0.f);
			B.Box(Base + Rb.RotateVector(FVector(0.f, 0.f, H * 0.4f)), FVector(T * 0.5f + 4.f, W * 0.5f, H * 0.42f), Rb);
		}
	}

	/** An iron mortsafe over a grave: a cage 1.9 x 0.8 x 1.1 m of bars at 10 cm on a frame, crossed straps over its lid,
	 *  rusted at the feet. bPrised: one bar bent out and the lid strap broken (someone got in anyway). Decoration only
	 *  (the mortsafes you can break for grave iron are resource nodes: WRResourceLook draws theirs the same way). */
	inline void Mortsafe(FBuild& B, const FVector& Base, float Yaw, bool bPrised, int32 Salt)
	{
		const FRotator R(0.f, Yaw, 0.f);
		const auto P = [&](float X, float Y, float Z) { return Base + R.RotateVector(FVector(X, Y, Z)); };
		const FSurf I = B.Rand(Salt) < 0.5f ? Iron() : Rust(1.1f);
		const float Lx = 190.f, Ly = 80.f, Hz = 110.f;
		for (const float Z : { 4.f, Hz })
		{
			B.K.Add(I, FVector(Lx, 5.f, 5.f), P(0.f, -Ly * 0.5f, Z), R);
			B.K.Add(I, FVector(Lx, 5.f, 5.f), P(0.f, Ly * 0.5f, Z), R);
			B.K.Add(I, FVector(5.f, Ly, 5.f), P(-Lx * 0.5f, 0.f, Z), R);
			B.K.Add(I, FVector(5.f, Ly, 5.f), P(Lx * 0.5f, 0.f, Z), R);
		}
		for (float X = -Lx * 0.5f; X <= Lx * 0.5f + 1.f; X += 10.f)
		{
			for (const float Y : { -Ly * 0.5f, Ly * 0.5f })
			{
				const bool bBent = bPrised && Y > 0.f && FMath::Abs(X - 20.f) < 6.f;
				B.K.Rod(I, P(X, Y, 4.f), P(X, Y + (bBent ? 26.f : 0.f), bBent ? Hz * 0.6f : Hz), 2.5f);
			}
		}
		for (float Y = -Ly * 0.5f + 10.f; Y < Ly * 0.5f; Y += 10.f) for (const float X : { -Lx * 0.5f, Lx * 0.5f }) B.K.Rod(I, P(X, Y, 4.f), P(X, Y, Hz), 2.5f);
		// The lid: two straps crossed and a padlock hasp; broken on a prised one.
		B.K.Add(I, FVector(Lx * 1.02f, 7.f, 3.f), P(0.f, 0.f, Hz + 3.f), FRotator(0.f, Yaw + 23.f, 0.f));
		if (!bPrised) B.K.Add(I, FVector(Lx * 1.02f, 7.f, 3.f), P(0.f, 0.f, Hz + 3.f), FRotator(0.f, Yaw - 23.f, 0.f));
		B.K.Add(Rust(), FVector(8.f, 6.f, 10.f), P(Lx * 0.5f + 4.f, 0.f, Hz - 6.f), R);
		B.K.Add(Soil(0.9f), FVector(Lx - 10.f, Ly - 10.f, 8.f), P(0.f, 0.f, 0.f), R);
		B.Box(P(0.f, 0.f, Hz * 0.5f), FVector(Lx * 0.5f, Ly * 0.5f, Hz * 0.5f + 4.f), R);
	}

	/** A coffin (a tapered six-sided box, the old shape): lid on or off, a lantern lying in it (the cenotaphs). */
	inline void Coffin(FBuild& B, const FVector& Centre, const FRotator& Rot, bool bOpen, bool bLantern, const FSurf& Wood)
	{
		const auto P = [&](float X, float Y, float Z) { return Centre + Rot.RotateVector(FVector(X, Y, Z)); };
		// Sides: the shoulders widest at 30% from the head.
		B.K.Add(Wood, FVector(140.f, 4.f, 42.f), P(-20.f, -27.f, 0.f), Rot + FRotator(0.f, -3.f, 0.f));
		B.K.Add(Wood, FVector(140.f, 4.f, 42.f), P(-20.f, 27.f, 0.f), Rot + FRotator(0.f, 3.f, 0.f));
		B.K.Add(Wood, FVector(62.f, 4.f, 42.f), P(78.f, -21.f, 0.f), Rot + FRotator(0.f, 20.f, 0.f));
		B.K.Add(Wood, FVector(62.f, 4.f, 42.f), P(78.f, 21.f, 0.f), Rot + FRotator(0.f, -20.f, 0.f));
		B.K.Add(Wood, FVector(4.f, 40.f, 42.f), P(-90.f, 0.f, 0.f), Rot);
		B.K.Add(Wood, FVector(4.f, 30.f, 42.f), P(108.f, 0.f, 0.f), Rot);
		B.K.Add(Wood, FVector(196.f, 50.f, 3.f), P(8.f, 0.f, -20.f), Rot);
		if (!bOpen) B.K.Add(Wood, FVector(200.f, 56.f, 4.f), P(8.f, 0.f, 23.f), Rot);
		else B.K.Add(Wood, FVector(200.f, 56.f, 4.f), P(8.f, 52.f, -14.f), Rot + FRotator(0.f, 6.f, 70.f));
		if (bLantern)
		{
			// The Mourners' answer to every grave: a paper lantern with a name tag tied to its handle.
			B.K.Add(Paper(0.9f), FVector(22.f, 22.f, 26.f), P(20.f, 0.f, -4.f), Rot, EWRLookMesh::Cylinder);
			B.K.Add(Black(), FVector(24.f, 24.f, 3.f), P(20.f, 0.f, 10.f), Rot, EWRLookMesh::Cylinder);
			B.K.Add(Paper(1.1f), FVector(7.f, 1.f, 4.f), P(32.f, 4.f, 6.f), Rot);
		}
	}

	/** A human skull (code mesh): the cranium, the cheekbones, the dark sockets, the jaw. Faces +X of Yaw. (Look round 3,
	 *  memory: ~200 vertices, 870 before; the ossuary's walls hold some 4,000 of them: the catacombs were 5.8M vertices.) */
	inline void Skull(FBuild& B, const FVector& C, float S, float Yaw, const FLinearColor& Col)
	{
		const FRotator R(0.f, Yaw, 0.f);
		B.Ball(C, 8.f * S, Col, 0.75f, 0.92f, 8, 5);
		B.Ball(C + R.RotateVector(FVector(6.f, 0.f, -5.f) * S), 5.2f * S, Col, 0.75f, 0.8f, 7, 4);
		for (const float Y : { -2.6f, 2.6f }) B.Ball(C + R.RotateVector(FVector(9.6f, Y, -2.f) * S), 1.9f * S, BlackC(), 0.95f, 1.f, 5, 3);
		B.Ball(C + R.RotateVector(FVector(10.f, 0.f, -5.5f) * S), 1.1f * S, BlackC(), 0.95f, 1.f, 4, 2);
		B.Limb(C + R.RotateVector(FVector(3.f, -4.f, -9.f) * S), C + R.RotateVector(FVector(9.f, 0.f, -11.f) * S), 1.3f * S, 1.1f * S, Col, 4);
		B.Limb(C + R.RotateVector(FVector(3.f, 4.f, -9.f) * S), C + R.RotateVector(FVector(9.f, 0.f, -11.f) * S), 1.3f * S, 1.1f * S, Col, 4);
	}
	/** A long bone (femur-like): a shaft with knobbed ends. */
	inline void LongBone(FBuild& B, const FVector& A, const FVector& E, float R, const FLinearColor& Col)
	{
		B.Limb(A, E, R, R * 0.85f, Col, 5);
		B.Ball(A, R * 1.7f, Col, 0.75f, 0.8f, 6, 3);
		B.Ball(E, R * 1.5f, Col, 0.75f, 0.8f, 6, 3);
	}

	/** A heap of bones (long bones and skulls) in a rough cone of radius Rad: what the pits hold, what the Risen fall to. */
	inline void BonePile(FBuild& B, const FVector& Centre, float Rad, int32 Salt, int32 Skulls = 3)
	{
		const FLinearColor Col = BoneC();
		const int32 N = FMath::Clamp(int32(Rad / 6.f), 6, 40);
		for (int32 i = 0; i < N; ++i)
		{
			const float A = B.Rand(Salt + i * 3) * 2.f * PI, D = FMath::Sqrt(B.Rand(Salt + i * 3 + 1)) * Rad;
			const float Hh = (1.f - D / Rad) * Rad * 0.45f;
			const FVector Mid = Centre + FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, Hh);
			const FVector Dir = FRotator(B.Rand(Salt + i * 7) * 50.f - 25.f, B.Rand(Salt + i * 5) * 360.f, 0.f).Vector();
			LongBone(B, Mid - Dir * 22.f, Mid + Dir * 22.f, 2.2f, Col);
		}
		for (int32 s = 0; s < Skulls; ++s)
		{
			const float A = B.Rand(Salt + 90 + s) * 2.f * PI, D = B.Rand(Salt + 95 + s) * Rad * 0.6f;
			Skull(B, Centre + FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, (1.f - D / Rad) * Rad * 0.45f + 8.f), 1.f, B.Rand(Salt + 99 + s) * 360.f, Col);
		}
	}

	/** A dry-stone field wall from A to B (local ground points): two faces of coursed rubble on the ground, through-stones,
	 *  a cope of upright stones on top; 0.9 m tall, 0.6 m wide at the foot. Collision along it. */
	inline void DryWall(FBuild& B, const FVector2D& A, const FVector2D& E, float Height = 90.f, int32 Salt = 0)
	{
		const FVector2D D = E - A;
		const float Len = D.Size();
		if (Len < 50.f) return;
		const FVector2D U = D / Len;
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(U.Y, U.X));
		const FRotator R(0.f, Yaw, 0.f);
		const int32 N = FMath::Max(1, FMath::CeilToInt(Len / 110.f));
		for (int32 i = 0; i < N; ++i)
		{
			const float T0 = float(i) / N, T1 = float(i + 1) / N;
			const FVector2D Pa = A + D * T0, Pb = A + D * T1, Pm = (Pa + Pb) * 0.5f;
			const float Z = B.G(Pm.X, Pm.Y);
			const float Seg = Len / N;
			// Courses: three rows of stones of varied length, each a shade apart.
			for (int32 c = 0; c < 3; ++c)
			{
				float X = -Seg * 0.5f;
				int32 k = 0;
				while (X < Seg * 0.5f - 5.f)
				{
					const float L = FMath::Min(Seg * 0.5f - X, 26.f + 30.f * B.Rand(Salt + i * 31 + c * 7 + k));
					const float Wd = 58.f - 10.f * c;
					const FVector Cn = FVector(Pm.X, Pm.Y, Z) + R.RotateVector(FVector(X + L * 0.5f, 0.f, 12.f + 24.f * c));
					B.K.Rubble(GreyStone(0.75f + 0.35f * B.Rand(Salt + i * 13 + c * 5 + k)), FVector(L + 1.f, Wd, 24.f), Cn, R);
					X += L;
					++k;
				}
			}
			// The cope: upright stones edge-on along the top.
			for (float X = -Seg * 0.5f + 6.f; X < Seg * 0.5f; X += 13.f)
			{
				const FVector Cn = FVector(Pm.X, Pm.Y, Z) + R.RotateVector(FVector(X, 0.f, Height - 8.f));
				B.K.Rubble(GreyStone(0.7f + 0.3f * B.Rand(Salt + int32(X) + i)), FVector(12.f, 34.f, 24.f), Cn, R + FRotator(0.f, 0.f, 6.f * (B.Rand(Salt + int32(X)) - 0.5f)));
			}
			if (B.Rand(Salt + i) < 0.35f) B.K.Add(Lichen(0.9f), FVector(Seg * 0.6f, 60.f, 3.f), FVector(Pm.X, Pm.Y, Z + Height - 22.f), R);
			B.Box(FVector(Pm.X, Pm.Y, Z + Height * 0.5f), FVector(Seg * 0.5f, 30.f, Height * 0.5f), R);
		}
	}

	/** Iron railings round a family plot: spear-headed bars at 12 cm on two rails, on a stone kerb. */
	inline void Railing(FBuild& B, const FVector2D& A, const FVector2D& E)
	{
		const FVector2D D = E - A;
		const float Len = D.Size();
		if (Len < 20.f) return;
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
		const FRotator R(0.f, Yaw, 0.f);
		const FVector2D Mid = (A + E) * 0.5f;
		const float Z = B.G(Mid.X, Mid.Y);
		B.K.Add(GreyStone(0.9f), FVector(Len, 24.f, 20.f), FVector(Mid.X, Mid.Y, Z + 4.f), R);
		B.K.Add(Iron(), FVector(Len, 3.f, 3.f), FVector(Mid.X, Mid.Y, Z + 30.f), R);
		B.K.Add(Iron(), FVector(Len, 3.f, 3.f), FVector(Mid.X, Mid.Y, Z + 96.f), R);
		for (float X = -Len * 0.5f + 6.f; X < Len * 0.5f; X += 12.f)
		{
			const FVector P = FVector(Mid.X, Mid.Y, Z) + R.RotateVector(FVector(X, 0.f, 0.f));
			B.K.Rod(Iron(), P + FVector(0, 0, 14.f), P + FVector(0, 0, 108.f), 2.f);
			B.K.Spike(Iron(), P + FVector(0, 0, 108.f), FVector::UpVector, 4.f, 9.f);
		}
		B.Box(FVector(Mid.X, Mid.Y, Z + 60.f), FVector(Len * 0.5f, 8.f, 60.f), R);
	}

	/** A pointed (Gothic) arch in the plane at X: two arcs meeting at the apex, voussoirs of Depth, the opening Span wide
	 *  and springing at Spring; the arch face across Y. */
	inline void PointedArch(FBuild& B, const FVector& Centre, float Yaw, float Span, float Spring, float Depth, float Thick, const FSurf& S, int32 Stones = 7)
	{
		// An equilateral pointed arch: each side an arc of radius Span centred on the far springing point, 60 degrees
		// from its springing to the apex. Voussoirs laid along the arc's tangent, their faces in the wall's plane.
		const FRotator R(0.f, Yaw, 0.f);
		const FVector Fw = R.RotateVector(FVector::ForwardVector), Rt = R.RotateVector(FVector::RightVector), Up = R.RotateVector(FVector::UpVector);
		const float Rad = Span;
		for (const float Side : { -1.f, 1.f })
		{
			const float CtrY = -Side * Span * 0.5f;
			for (int32 i = 0; i < Stones; ++i)
			{
				const float A0 = FMath::DegreesToRadians(60.f * i / Stones), A1 = FMath::DegreesToRadians(60.f * (i + 1) / Stones);
				const float Am = (A0 + A1) * 0.5f;
				const float Rm = Rad + Depth * 0.5f;
				const float Y = CtrY + Side * FMath::Cos(Am) * Rm, Z = Spring + FMath::Sin(Am) * Rm;
				const FVector Tan = (-Side * FMath::Sin(Am)) * Rt + FMath::Cos(Am) * Up;
				const float Chord = 2.f * Rm * FMath::Sin((A1 - A0) * 0.5f) - 1.5f;
				B.K.Add(S, FVector(Chord, Depth, Thick), Centre + Rt * Y + Up * Z, FRotationMatrix::MakeFromXZ(Tan, Fw).Rotator());
			}
		}
	}

	/** A castaway wreck on a shingle beach: the broken-backed hull of a newcomers' ship lying on its side, ribs showing
	 *  through planking torn away, a snapped mast, rope. Along +X (bow), Len cm. */
	inline void Wreck(FBuild& B, const FVector& Base, float Yaw, float Len, int32 Salt)
	{
		const FRotator R(0.f, Yaw, 18.f);
		const auto P = [&](float X, float Y, float Z) { return Base + R.RotateVector(FVector(X, Y, Z)); };
		const FSurf W = OldWood(0.75f);
		// The keel and stem, then ribs (frames) in pairs, planking on one side, torn on the other.
		B.K.Add(Timber(0.8f), FVector(Len, 26.f, 30.f), P(0.f, 0.f, 15.f), R);
		B.K.Rod(Timber(0.8f), P(Len * 0.5f, 0.f, 15.f), P(Len * 0.5f + 120.f, 0.f, 330.f), 24.f, true);
		const int32 N = FMath::Max(6, int32(Len / 70.f));
		for (int32 i = 0; i < N; ++i)
		{
			const float X = -Len * 0.5f + (i + 0.5f) * Len / N;
			const float Beam = 260.f * FMath::Sin(PI * (i + 0.5f) / N) + 60.f;
			for (const float S : { -1.f, 1.f })
			{
				TArray<FVector> Rib;
				for (int32 k = 0; k <= 4; ++k) { const float A = k / 4.f; Rib.Add(P(X, S * Beam * FMath::Sin(A * PI * 0.5f), 30.f + 240.f * A - 40.f * A * A)); }
				B.Root(Rib, 9.f, 7.f, Rgb(110, 102, 92) * 0.45f, 6);
			}
			if (B.Rand(Salt + i) < 0.75f)
			{
				for (int32 s = 0; s < 4; ++s) B.K.Add(W, FVector(Len / N + 6.f, 4.f, 34.f), P(X, -Beam * FMath::Sin((s + 0.5f) / 4.f * PI * 0.5f) - 8.f, 50.f + s * 58.f), R + FRotator(0.f, 0.f, -15.f * s));
			}
		}
		B.K.Rod(Timber(0.7f), P(-Len * 0.1f, 0.f, 40.f), P(-Len * 0.1f, 140.f, 520.f), 22.f);
		B.Line(P(-Len * 0.1f, 140.f, 500.f), P(Len * 0.4f, -60.f, 20.f), 2.f, 60.f, RopeC(), 8);
		B.Box(P(0.f, 0.f, 120.f), FVector(Len * 0.5f, 170.f, 120.f), R);
	}

	// ================================================================ slice 8's look pass (the round island)
	// The places were boxes and sticks beside the finished lands: walls one block each, flat colours, grave fields in
	// grids of white blocks, a giant of balls and rods hanging off a lip. The pieces below give them courses, footings,
	// roofs, trims and weathering, and the generated shapes (Tools/art/grave_meshes.py: the vault's ribs and web, the
	// gable, the pyramid, the roots; make_meshes.py's giant bones) where blocks can't make the shape.

	/** Bone as a surface (no ashlar courses on a bone: plaster's mottle). */
	inline FSurf BoneSurf(float K = 1.f) { return Bone(K).WithPattern(WRLookPattern::Plaster); }
	/** Roof slates (the kit's slate pattern: courses of lapped slates). */
	inline FSurf Slates(float K = 1.f) { return Slate(K).WithPattern(WRLookPattern::Slate); }
	/** Bare earth (a root's heave, a kiln's bank) and the pale chalky spoil dug out of a grave here. */
	inline FSurf Earth(float K = 1.f) { return FSurf::Cloth(Rgb(104, 90, 74) * 0.5f * K); }
	inline FSurf ChalkSpoil(float K = 1.f) { return FSurf::Cloth(Rgb(150, 138, 118) * 0.52f * K); }
	/** The turf of a grave's mound: the grass's own light olive (the palette's darker turf read as holes in it). */
	inline FSurf GraveTurf(float K = 1.f) { return FSurf::Cloth(Rgb(132, 138, 100) * 0.5f * K); }
	/** Root wood: the forest's roots pushing in (grain along the root). */
	inline FSurf RootWood(float K = 1.f) { return FSurf::Bark(Rgb(92, 76, 58) * 0.5f * K); }

	/** A generated shape asked for by a build: drawn after the kit's blocks (GenFlush, from BuildGrave). */
	struct FGenPiece { FString Path; FTransform T; FSurf S; float Grain = 0.f; };
	inline TArray<FGenPiece>& GenQueue() { static TArray<FGenPiece> Q; return Q; }
	/** A generated shape (/Game/Art/Gen/<Name>) in the look kit's own material (M_BuildTinted, as a kit block: its tone and
	 *  pattern from S), at its own size times Scale, its origin at At (local), turned Rot. Grain: the shape's axis its
	 *  pattern runs along (0 X, 1 Y, 2 Z). Nothing on a dedicated server (collision is the caller's boxes). */
	inline void Gen(const FBuild& B, const TCHAR* Name, const FSurf& S, const FVector& At, const FRotator& Rot, const FVector& Scale = FVector(1.f), float Grain = 0.f)
	{
		if (B.bServer) return;
		FGenPiece& P = GenQueue().AddDefaulted_GetRef();
		P.Path = FString::Printf(TEXT("/Game/Art/Gen/%s.%s"), Name, Name);
		P.T = FTransform(Rot, At, Scale);
		P.S = S;
		P.Grain = Grain;
	}
	/** Draws the queued shapes on Act (one instanced part per shape) and empties the queue. A shape that isn't there is
	 *  left out (the place keeps its blocks). */
	inline void GenFlush(AActor* Act)
	{
		TArray<FGenPiece>& Q = GenQueue();
		UMaterialInterface* Tinted = FWRBuildLook::Material(EWRLookMat::Tinted);
		if (Q.Num() == 0 || !Act || !Tinted) { Q.Reset(); return; }
		TMap<FString, TArray<int32>> By;
		for (int32 i = 0; i < Q.Num(); ++i) By.FindOrAdd(Q[i].Path).Add(i);
		const FTransform AW = Act->GetActorTransform();
		for (const TPair<FString, TArray<int32>>& G : By)
		{
			UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *G.Key);
			if (!Mesh) continue;
			TArray<FTransform> Ts;
			for (const int32 i : G.Value) Ts.Add(Q[i].T);
			TArray<TPair<UInstancedStaticMeshComponent*, int32>> Where;
			FBuild::ShapeParts(Act, Mesh, Tinted, Ts, 0.f, Where);
			for (int32 k = 0; k < G.Value.Num(); ++k)
			{
				const FGenPiece& P = Q[G.Value[k]];
				// (the grain's world axis, as a kit block's: 0 X, 1 Y, 2 Z)
				const FVector L = P.Grain < 0.5f ? FVector::XAxisVector : P.Grain < 1.5f ? FVector::YAxisVector : FVector::ZAxisVector;
				const FVector D = AW.TransformVectorNoScale(P.T.GetRotation().RotateVector(L)).GetAbs();
				const float Axis = D.Z > 0.7f ? 2.f : D.X >= D.Y ? 0.f : 1.f;
				const float Data[10] = { FWRBuildLook::Hash01(AW.TransformPosition(P.T.GetLocation()), 17), Axis, 1.f, P.S.Color.R, P.S.Color.G, P.S.Color.B, P.S.Metal, P.S.Rough, P.S.Glow, P.S.Pattern };
				Where[k].Key->SetCustomData(Where[k].Value, Data, k == G.Value.Num() - 1);
			}
		}
		Q.Reset();
	}

	/** The lowest (X) and highest (Y) ground (local Z) under a footprint: centre C, half sizes Hx, Hy, turned Yaw. */
	inline FVector2D GroundRange(const FBuild& B, const FVector2D& C, float Hx, float Hy, float Yaw = 0.f)
	{
		const int32 N = 4;
		float Lo = 1.0e9f, Hi = -1.0e9f;
		const FRotator R(0.f, Yaw, 0.f);
		for (int32 i = 0; i <= N; ++i) for (int32 j = 0; j <= N; ++j)
		{
			const FVector P = FVector(C, 0.f) + R.RotateVector(FVector(-Hx + 2.f * Hx * i / N, -Hy + 2.f * Hy * j / N, 0.f));
			const float Z = GZ(B, float(P.X), float(P.Y));
			Lo = FMath::Min(Lo, Z);
			Hi = FMath::Max(Hi, Z);
		}
		return FVector2D(Lo, Hi);
	}

	/** Lichen on a wall's face: N clusters of pale crusts over a face Len x H (centre Mid, R's Y its normal), each a few
	 *  round crusts flat on the stone (slice 8: square patches read as posters, the dark ones as windows). */
	inline void Weather(FBuild& B, const FVector& Mid, const FRotator& R, float Len, float H, float HalfT, int32 Salt, int32 N = 3)
	{
		const FVector Nrm = R.RotateVector(FVector::RightVector);
		for (int32 k = 0; k < N; ++k)
		{
			const float Sd = B.Rand(Salt + k * 7) < 0.5f ? -1.f : 1.f;
			const float X = (B.Rand(Salt + k * 7 + 3) - 0.5f) * FMath::Max(0.f, Len - 80.f);
			const float Z = (B.Rand(Salt + k * 7 + 4) - 0.5f) * FMath::Max(0.f, H - 80.f) * 0.8f;
			for (int32 c = 0; c < 4; ++c)
			{
				const float D = 18.f + 34.f * B.Rand(Salt + k * 7 + c * 3 + 1);
				const FVector Off(X + (B.Rand(Salt + k * 11 + c) - 0.5f) * 60.f, 0.f, Z + (B.Rand(Salt + k * 13 + c) - 0.5f) * 50.f);
				B.K.Disc(FSurf::Cloth(Rgb(156, 158, 128) * (0.5f + 0.1f * B.Rand(Salt + c))), Mid + R.RotateVector(FVector(Off.X, Sd * (HalfT + 0.5f), Off.Z)), Nrm * Sd, D, 1.f);
			}
		}
	}

	/** A wall of dressed stone along A -> E (local, its middle line) on a floor at Z0, H over it, T thick: its footing down
	 *  into the ground (the lowest ground along both its faces, less 40 cm) under a plinth course 10 cm proud of each face
	 *  and a set-off over it; a string course at Band (0: none); a cornice and a coping (bCope), or a broken top (Broken > 0:
	 *  the wall stands H - Broken and its stones rise from there unevenly, a stone or two lying loose); quoins up its ends
	 *  (bQuoins); lichen, moss on the set-off. An opening OpenW wide in its middle from OpenZ0 to OpenZ1 over the floor (a
	 *  window or a door: the wall's pieces go round it; its dressing is the caller's). Collision (bCollide). Returns the
	 *  lowest ground found. */
	inline float StoneWall(FBuild& B, const FVector2D& A, const FVector2D& E, float Z0, float H, float T, const FSurf& S, int32 Salt, float Band = 0.f, bool bCope = true, float Broken = 0.f, bool bQuoins = true, bool bCollide = true, float OpenW = 0.f, float OpenZ0 = 0.f, float OpenZ1 = 0.f)
	{
		const FVector2D D = E - A;
		const float Len = float(D.Size());
		if (Len < 10.f) return Z0;
		const FVector2D U = D / Len, Nn(-U.Y, U.X);
		const FRotator R(0.f, FMath::RadiansToDegrees(FMath::Atan2(U.Y, U.X)), 0.f);
		const FVector Mid(FVector2D((A + E) * 0.5f), Z0);
		const auto At = [&](float X, float Z) { return Mid + R.RotateVector(FVector(X, 0.f, Z)); };
		float Lo = Z0;
		for (int32 k = 0; k <= 6; ++k) for (const float Sd : { -1.f, 1.f })
		{
			const FVector2D P = A + D * (k / 6.f) + Nn * Sd * (T * 0.5f + 25.f);
			Lo = FMath::Min(Lo, GZ(B, float(P.X), float(P.Y)));
		}
		const float Foot = Z0 - Lo + 40.f;
		const float Body = Broken > 0.f ? H - Broken : H;
		const bool bOpen = OpenW > 1.f && OpenW < Len - 20.f;
		const float Ow = bOpen ? OpenW : 0.f;
		// (a run of the wall from X0 to X1, Za to Zb over the floor: a block and its box)
		const auto Run = [&](float X0, float X1, float Za, float Zb, const FSurf& Su)
		{
			if (X1 - X0 < 1.f || Zb - Za < 1.f) return;
			B.K.Add(Su, FVector(X1 - X0, T, Zb - Za), At((X0 + X1) * 0.5f, (Za + Zb) * 0.5f), R);
			if (bCollide && Zb > 0.f) B.Box(At((X0 + X1) * 0.5f, (FMath::Max(Za, 0.f) + Zb) * 0.5f), FVector((X1 - X0) * 0.5f, T * 0.5f, (Zb - FMath::Max(Za, 0.f)) * 0.5f), R);
		};
		const float Hl = -Len * 0.5f, Hr = Len * 0.5f;
		if (!bOpen) Run(Hl, Hr, -Foot, Body, S);
		else
		{
			Run(Hl, -Ow * 0.5f, -Foot, Body, S);
			Run(Ow * 0.5f, Hr, -Foot, Body, S);
			Run(-Ow * 0.5f, Ow * 0.5f, -Foot, FMath::Min(OpenZ0, Body), S.Dim(0.97f));
			if (OpenZ1 < Body - 5.f) Run(-Ow * 0.5f, Ow * 0.5f, OpenZ1, Body, S.Dim(1.02f));
		}
		const bool bDoor = bOpen && OpenZ0 < 40.f;
		const float Pq = bQuoins ? 10.f : 0.f;
		const TArray<FVector2D> Plinths = bDoor ? TArray<FVector2D>{ FVector2D(Hl, -Ow * 0.5f), FVector2D(Ow * 0.5f, Hr) } : TArray<FVector2D>{ FVector2D(Hl, Hr) };
		for (const FVector2D& Seg : Plinths)
		{
			const float L = float(Seg.Y - Seg.X), Xc = float(Seg.X + Seg.Y) * 0.5f;
			if (L < 2.f) continue;
			B.K.Add(S.Dim(0.88f), FVector(L + Pq * 2.f, T + 20.f, 55.f + Foot), At(Xc, (55.f - Foot) * 0.5f), R);
			B.K.Add(S.Dim(0.97f), FVector(L + Pq * 1.2f, T + 12.f, 10.f), At(Xc, 60.f), R);
			B.K.Add(Moss(0.75f), FVector(L * (0.5f + 0.4f * B.Rand(Salt + 1)), T + 21.f, 3.f), At(Xc + (B.Rand(Salt + 2) - 0.5f) * L * 0.3f, 55.f), R);
		}
		if (Band > 0.f && Band < Body - 20.f)
		{
			if (bOpen && Band > OpenZ0 && Band < OpenZ1)
			{
				B.K.Add(S.Dim(1.05f), FVector((Len - Ow) * 0.5f + 3.f, T + 16.f, 14.f), At((Hl - Ow * 0.5f) * 0.5f, Band), R);
				B.K.Add(S.Dim(1.05f), FVector((Len - Ow) * 0.5f + 3.f, T + 16.f, 14.f), At((Hr + Ow * 0.5f) * 0.5f, Band), R);
			}
			else B.K.Add(S.Dim(1.05f), FVector(Len + 6.f, T + 16.f, 14.f), At(0.f, Band), R);
		}
		if (Broken > 0.f)
		{
			// The stones rise from the broken top unevenly, course on course, in runs of 50-150 cm.
			float X = Hl;
			int32 k = 0;
			while (X < Hr - 10.f)
			{
				const float L = FMath::Min(Hr - X, 50.f + 100.f * B.Rand(Salt + 11 + k));
				const float Up = Broken * FMath::Pow(B.Rand(Salt + 31 + k), 1.4f);
				const int32 Courses = FMath::Max(1, FMath::RoundToInt(Up / 45.f));
				for (int32 c = 0; c < Courses; ++c)
				{
					const float Ls = L * (1.f - 0.18f * c * B.Rand(Salt + 51 + k + c));
					B.K.Add(S.Dim(0.92f + 0.12f * B.Rand(Salt + 71 + k * 3 + c)), FVector(Ls, T - 4.f * c, Up / Courses), At(X + L * 0.5f + (L - Ls) * 0.5f * (k % 2 ? 1.f : -1.f), Body + Up * (c + 0.5f) / Courses), R);
				}
				if (B.Rand(Salt + 91 + k) < 0.12f) B.K.Add(S.Dim(0.9f), FVector(60.f, T * 0.6f, 30.f), At(X + L * 0.5f, Body + Up + 15.f), R + FRotator(8.f, 25.f * (B.Rand(Salt + k) - 0.5f), 6.f));
				X += L;
				++k;
			}
		}
		else if (bCope)
		{
			B.K.Add(S.Dim(1.04f), FVector(Len + (bQuoins ? 24.f : 4.f), T + 24.f, 20.f), At(0.f, H - 10.f), R);
			B.K.Add(S.Dim(1.1f), FVector(Len + (bQuoins ? 14.f : 2.f), T + 10.f, 16.f), At(0.f, H + 8.f), R);
		}
		if (bQuoins)
		{
			// Dressed corner stones, long and short in turn, a shade paler than the wall.
			const float Top = Broken > 0.f ? Body : H - 20.f;
			int32 q = 0;
			for (float Z = 65.f; Z + 40.f < Top; Z += 46.f, ++q)
			{
				const float Lq = q % 2 ? 42.f : 72.f;
				for (const float End : { -1.f, 1.f }) B.K.Add(S.Dim(1.1f + 0.05f * B.Rand(Salt + q)), FVector(Lq, T + 6.f, 42.f), At(End * (Len * 0.5f - Lq * 0.5f + 3.f), Z + 21.f), R);
			}
		}
		Weather(B, At(0.f, Body * 0.5f), R, Len, Body, T * 0.5f, Salt, FMath::Clamp(int32(Len / 300.f), 1, 5));
		return Lo;
	}

	/** A Gothic lancet in a wall (the opening's foot on the wall's middle plane at Foot; Yaw the wall's facing, T its
	 *  thickness): W wide from Sill to the apex of a pointed head springing at Spring; its jambs, sill and arch dressed in
	 *  paler stone proud of both faces, a hood mould over it with label stops, dark leaded glass (bGlass) and a glow at
	 *  night (Night, null: none). The wall round the opening is the caller's (bFill: it left a square hole to the apex,
	 *  filled over the arch's shoulders here). */
	inline void Lancet(FBuild& B, const FVector& Foot, float Yaw, float W, float Sill, float Spring, float T, const FSurf& S, bool bGlass, const FSurf* Night, bool bFill = true)
	{
		const FRotator R(0.f, Yaw, 0.f);
		const auto P = [&](float X, float Y, float Z) { return Foot + R.RotateVector(FVector(X, Y, Z)); };
		const FSurf Dr = S.Dim(1.1f);
		for (const float Sd : { -1.f, 1.f }) B.K.Add(Dr, FVector(T + 8.f, 16.f, Spring - Sill), P(0.f, Sd * (W * 0.5f + 8.f), (Sill + Spring) * 0.5f), R);
		B.K.Add(Dr, FVector(T + 22.f, W + 36.f, 12.f), P(0.f, 0.f, Sill - 6.f), R);
		PointedArch(B, Foot, Yaw, W, Spring, 18.f, T + 8.f, Dr, 5);
		PointedArch(B, Foot, Yaw, W + 46.f, Spring - 2.f, 12.f, T + 26.f, S.Dim(1.14f), 6);
		// The spandrels: the wall filled in over the arch's shoulders (the opening the wall left is square to its apex; not
		// where the caller's wall is solid behind a slit: bFill false).
		for (int32 k = 0; k < (bFill ? 4 : 0); ++k)
		{
			const float Hh = 0.866f * W, Z = (k + 0.5f) / 4.f * Hh;
			const float Fill = W * 0.5f - (FMath::Sqrt(FMath::Max(0.f, W * W - Z * Z)) - W * 0.5f) + 4.f;
			if (Fill > 6.f) for (const float Sd : { -1.f, 1.f }) B.K.Add(S, FVector(T, Fill, Hh / 4.f + 2.f), P(0.f, Sd * (W * 0.5f + 4.f - Fill * 0.5f), Spring + Z), R);
		}
		if (bFill) B.K.Add(S, FVector(T, W + 8.f, 16.f), P(0.f, 0.f, Spring + 0.866f * W + 6.f), R);
		for (const float Sd : { -1.f, 1.f }) B.K.Add(S.Dim(1.14f), FVector(T + 26.f, 22.f, 16.f), P(0.f, Sd * (W * 0.5f + 34.f), Spring - 6.f), R);
		const float Head = W * 0.8f;
		if (bGlass)
		{
			const FSurf G = FSurf::Glass(Rgb(40, 52, 58) * 0.35f);
			B.K.Add(G, FVector(3.f, W, Spring - Sill), P(0.f, 0.f, (Sill + Spring) * 0.5f), R);
			B.K.Add(G, FVector(3.f, W * 0.62f, Head * 0.7f), P(0.f, 0.f, Spring + Head * 0.3f), R);
			B.K.Add(G, FVector(3.f, W * 0.3f, Head * 0.35f), P(0.f, 0.f, Spring + Head * 0.7f), R);
			for (float Z = Sill + 40.f; Z < Spring; Z += 40.f) B.K.Add(Iron(), FVector(5.f, W, 2.f), P(0.f, 0.f, Z), R);
			B.K.Add(Iron(), FVector(5.f, 2.f, Spring - Sill), P(0.f, 0.f, (Sill + Spring) * 0.5f), R);
		}
		if (Night)
		{
			B.N.Add(*Night, FVector(5.f, W - 2.f, Spring - Sill), P(0.f, 0.f, (Sill + Spring) * 0.5f), R);
			B.N.Add(*Night, FVector(5.f, W * 0.6f, Head * 0.7f), P(0.f, 0.f, Spring + Head * 0.3f), R);
		}
	}

	/** A stepped buttress against a wall: its foot at Face (on the wall's outer face, the floor's level, local), standing
	 *  out along OutYaw, W wide and D deep at its foot, three set-offs with sloped caps up to H, its footing down to the
	 *  ground, a pinnacle on top (bPinnacle). Collision. */
	inline void Buttress(FBuild& B, const FVector& Face, float OutYaw, float W, float D, float H, const FSurf& S, bool bPinnacle = false)
	{
		const FRotator R(0.f, OutYaw, 0.f);
		const auto P = [&](float X, float Y, float Z) { return Face + R.RotateVector(FVector(X, Y, Z)); };
		const FVector Out = P(D, 0.f, 0.f);
		const float Foot = Face.Z - FMath::Min(GZ(B, float(Out.X), float(Out.Y)), GZ(B, float(Face.X), float(Face.Y))) + 40.f;
		for (int32 s = 0; s < 3; ++s)
		{
			const float Hs = H * (0.36f + 0.27f * s), Ds = D * (1.f - 0.26f * s), Ws = W - 8.f * s;
			B.K.Add(S, FVector(Ds, Ws, Hs + Foot), P(Ds * 0.5f, 0.f, (Hs - Foot) * 0.5f), R);
			B.K.Add(S.Dim(1.08f), FVector(Ds + 10.f, Ws + 6.f, 16.f), P(Ds * 0.5f + 2.f, 0.f, Hs + 2.f), R + FRotator(-24.f, 0.f, 0.f));
		}
		B.K.Add(S.Dim(0.88f), FVector(D + 20.f, W + 20.f, 55.f + Foot), P(D * 0.5f, 0.f, (55.f - Foot) * 0.5f), R);
		if (bPinnacle)
		{
			const float Ds = D * 0.48f;
			B.K.Add(S, FVector(Ds * 0.8f, W * 0.6f, 120.f), P(Ds * 0.5f, 0.f, H * 0.9f + 60.f), R);
			Gen(B, TEXT("SM_GravePyramid_A"), S.Dim(1.06f), P(Ds * 0.5f, 0.f, H * 0.9f + 120.f + 70.f), R, FVector(Ds * 0.9f / 100.f, W * 0.7f / 100.f, 1.4f));
		}
		B.Box(P(D * 0.5f, 0.f, H * 0.5f), FVector(D * 0.5f, W * 0.5f, H * 0.5f), R);
	}

	/** A pitched roof of stone slates on walls Len long (X) and W apart (their middles; T thick), eaves at Ze over Base
	 *  (local, turned Yaw): Pitch degrees; slates in lapped courses down each slope over a dark underlay, the eaves and
	 *  verges overhanging Over, a ridge of capping stones; the gable ends' triangles in the walls' stone (the
	 *  generated gable) with a coping along each rake. Collision under it. Returns the rise to the ridge. */
	inline float PitchRoof(FBuild& B, const FVector& Base, float Yaw, float Len, float W, float T, float Ze, float Pitch, const FSurf& Wall, int32 Salt, float Over = 40.f)
	{
		const FRotator R(0.f, Yaw, 0.f);
		const auto P = [&](float X, float Y, float Z) { return Base + R.RotateVector(FVector(X, Y, Z)); };
		const float Half = W * 0.5f + T * 0.5f, Rad = FMath::DegreesToRadians(Pitch);
		const float Rise = Half * FMath::Tan(Rad);
		const float Slope = (Half + Over) / FMath::Cos(Rad);
		const int32 N = FMath::Max(4, FMath::RoundToInt(Slope / 42.f));
		for (const float S : { -1.f, 1.f })
		{
			// s: down the slope from the ridge; each course lapping the one below it.
			const FRotator Rs = R + FRotator(0.f, 0.f, S * Pitch);
			const FVector Nrm = Rs.RotateVector(FVector::UpVector);
			for (int32 c = 0; c < N; ++c)
			{
				const float s = (c + 0.5f) * Slope / N;
				const FVector At = P(0.f, S * s * FMath::Cos(Rad), Ze + 14.f + Rise - s * FMath::Sin(Rad)) + Nrm * (1.2f * (c % 2));
				B.K.Add(Slates(0.82f + 0.12f * B.Rand(Salt + c * 3 + int32(S))), FVector(Len + 2.f * Over, Slope / N + 9.f, 5.f), At, Rs);
			}
			B.K.Add(Black(0.6f), FVector(Len + 2.f * Over - 6.f, Slope - 6.f, 10.f), P(0.f, S * Slope * 0.5f * FMath::Cos(Rad), Ze + 14.f + Rise - Slope * 0.5f * FMath::Sin(Rad)) - Nrm * 8.f, Rs);
			B.Box(P(0.f, S * Half * 0.5f, Ze + Rise * 0.5f + 10.f), FVector(Len * 0.5f + Over, Half * 0.5f, 12.f), Rs);
		}
		// The ridge: capping stones turned edge-up along it.
		B.K.Add(Wall.Dim(1.02f), FVector(Len + 2.f * Over + 8.f, 26.f, 26.f), P(0.f, 0.f, Ze + 14.f + Rise + 4.f), R + FRotator(0.f, 0.f, 45.f));
		for (const float E : { -1.f, 1.f })
		{
			const float X = E * Len * 0.5f;
			Gen(B, TEXT("SM_GraveGable_A"), Wall, P(X, 0.f, Ze + Rise * 0.5f), R, FVector(T / 100.f, 2.f * Half / 100.f, Rise / 100.f));
			// the coping along each rake, over the slates' verge
			for (const float S : { -1.f, 1.f })
			{
				const float Rake = Half / FMath::Cos(Rad);
				B.K.Add(Wall.Dim(1.1f), FVector(T + 18.f, Rake + 12.f, 16.f), P(X, S * Half * 0.5f, Ze + Rise * 0.5f + 20.f), R + FRotator(0.f, 0.f, S * Pitch));
			}
			B.K.Add(Wall.Dim(1.1f), FVector(T + 24.f, 34.f, 40.f), P(X, 0.f, Ze + Rise + 26.f), R);
		}
		return Rise;
	}

	/** A mound over a grave (a squashed sphere half in the ground): L along X of Yaw, W across, H high. */
	inline void Mound(FBuild& B, const FVector& Centre, float Yaw, float L, float W, float H, const FSurf& S)
	{
		// (laid over the ground as it lies: level on a hillside, a mound was a saucer standing out of the slope, 12-28. One
		// that isn't on the ground, on a floor under it, stays level.)
		FRotator Rot(0.f, Yaw, 0.f);
		if (FMath::Abs(Centre.Z - GZ(B, Centre.X, Centre.Y)) < 120.f)
		{
			const FVector Along = Rot.RotateVector(FVector::ForwardVector), Over = Rot.RotateVector(FVector::RightVector);
			const auto Rise = [&](const FVector& D, float Half) { return (GZ(B, Centre.X + D.X * Half, Centre.Y + D.Y * Half) - GZ(B, Centre.X - D.X * Half, Centre.Y - D.Y * Half)) / (2.f * Half); };
			const FVector X = Along + FVector(0.f, 0.f, Rise(Along, FMath::Max(L * 0.4f, 60.f))), Y = Over + FVector(0.f, 0.f, Rise(Over, FMath::Max(W * 0.4f, 60.f)));
			Rot = FRotationMatrix::MakeFromXZ(X, FVector::CrossProduct(X, Y)).Rotator();
		}
		B.K.Add(S, FVector(L, W, H * 2.6f), Centre - FVector(0, 0, H * 0.3f), Rot, EWRLookMesh::Sphere);
	}

	/** A chest tomb (the box tombs of old churchyards): a plinth, the chest with sunk panels, a moulded lid overhanging
	 *  it, cracked or slid on some; along +X of Yaw, its foot at Base (local ground). */
	inline void ChestTomb(FBuild& B, const FVector& Base, float Yaw, int32 Salt, bool bCollide, float Sink = 0.f)
	{
		const FRotator R(0.f, Yaw, 0.f);
		const auto P = [&](float X, float Y, float Z) { return Base + R.RotateVector(FVector(X, Y, Z - Sink)); };
		const FSurf S = B.Rand(Salt) < 0.5f ? Limestone(0.9f + 0.15f * B.Rand(Salt + 1)) : GreyStone(0.95f + 0.15f * B.Rand(Salt + 1));
		B.K.Add(S.Dim(0.9f), FVector(222.f, 108.f, 40.f), P(0.f, 0.f, 0.f), R);
		B.K.Add(S, FVector(196.f, 82.f, 66.f), P(0.f, 0.f, 52.f), R);
		for (const float Sd : { -1.f, 1.f })
		{
			for (int32 k = -1; k <= 1; ++k) B.K.Add(S.Dim(0.78f), FVector(48.f, 2.f, 40.f), P(k * 60.f, Sd * 41.5f, 52.f), R);
			B.K.Add(S.Dim(0.78f), FVector(2.f, 54.f, 40.f), P(Sd * 98.5f, 0.f, 52.f), R);
		}
		const bool bSlid = B.Rand(Salt + 2) < 0.2f;
		const FVector Lid = bSlid ? P(18.f, 14.f, 92.f) : P(0.f, 0.f, 92.f);
		const FRotator Rl = R + FRotator(bSlid ? 4.f : 0.f, bSlid ? 7.f : 0.f, 0.f);
		B.K.Add(S.Dim(1.05f), FVector(224.f, 110.f, 12.f), Lid, Rl);
		B.K.Add(S.Dim(1.08f), FVector(206.f, 92.f, 8.f), Lid + Rl.RotateVector(FVector(0.f, 0.f, 9.f)), Rl);
		B.K.Add(Lichen(0.85f), FVector(90.f + 60.f * B.Rand(Salt + 3), 50.f, 2.f), Lid + Rl.RotateVector(FVector(-40.f * B.Rand(Salt + 4), 10.f, 14.f)), Rl);
		if (bCollide) B.Box(P(0.f, 0.f, 50.f), FVector(110.f, 54.f, 50.f), R);
	}

	/** One grave of a churchyard or an old field: a turf mound (sunk on old ones), its stone at the head (west: -X of the
	 *  grave, the stone facing +X) in one of the styles, sometimes a kerbed plot (gravel, not chalk-white), a chest tomb,
	 *  a fallen stone, or only the mound; small offsets so no two stand alike. Style: -1 any, else the headstone style. */
	inline void Grave(FBuild& B, const FVector& Base, float Yaw, int32 Salt, int32 Style = -1)
	{
		const FRotator R(0.f, Yaw, 0.f);
		const float Pick = B.Rand(Salt + 101);
		if (Style < 0 && Pick < 0.07f) { ChestTomb(B, Base + R.RotateVector(FVector(100.f, 0.f, 0.f)), Yaw, Salt, true, 6.f); return; }
		const int32 St = Style >= 0 ? Style : Pick < 0.5f ? 0 : Pick < 0.68f ? 1 : Pick < 0.8f ? 2 : 3;
		const bool bOld = B.Rand(Salt + 103) < 0.45f;
		const bool bKerb = !bOld && B.Rand(Salt + 105) < 0.22f;
		const float H = St == 3 ? 70.f + 30.f * B.Rand(Salt + 107) : 62.f + 58.f * B.Rand(Salt + 109);
		const float Lean = B.Rand(Salt + 111) < 0.14f ? 5.f + 10.f * B.Rand(Salt + 113) : 2.f * B.Rand(Salt + 115);
		const bool bFallen = B.Rand(Salt + 117) < 0.05f;
		const float Yw = Yaw + 5.f * (B.Rand(Salt + 119) - 0.5f);
		Headstone(B, Base + FVector(0, 0, -4.f), Yw, St, H, Lean, bFallen, false, true, Salt);
		const FVector Mid = Base + R.RotateVector(FVector(105.f, 0.f, 0.f));
		if (bKerb)
		{
			const auto Q = [&](float X, float Y) { return Base + R.RotateVector(FVector(X, Y, 3.f)); };
			B.K.Add(GreyStone(0.9f), FVector(200.f, 12.f, 16.f), Q(105.f, -44.f), R);
			B.K.Add(GreyStone(0.9f), FVector(200.f, 12.f, 16.f), Q(105.f, 44.f), R);
			B.K.Add(GreyStone(0.9f), FVector(12.f, 100.f, 16.f), Q(204.f, 0.f), R);
			B.K.Add(FSurf::Stone(Rgb(120, 116, 108) * 0.5f, 0.95f), FVector(188.f, 76.f, 6.f), Q(105.f, 0.f), R);
		}
		else
		{
			const float Mh = bOld ? 8.f + 6.f * B.Rand(Salt + 121) : 18.f + 10.f * B.Rand(Salt + 123);
			Mound(B, Mid, Yw, 190.f, 85.f, Mh, B.Rand(Salt + 125) < 0.2f ? Soil(1.1f) : GraveTurf(0.9f + 0.2f * B.Rand(Salt + 127)));
		}
		// A few have their keeping: a jar of flowers, a lantern at the foot, a pebble or two on the stone.
		const float K = B.Rand(Salt + 129);
		if (K < 0.08f)
		{
			B.K.Add(FSurf::Glaze(Rgb(120, 100, 84) * 0.5f, 0.4f), FVector(12.f, 12.f, 18.f), Mid + R.RotateVector(FVector(-60.f, 20.f, 8.f)), R, EWRLookMesh::Cylinder);
			for (int32 f = 0; f < 4; ++f) B.Ball(Mid + R.RotateVector(FVector(-60.f + 4.f * f, 20.f + 3.f * (f % 2), 24.f + 3.f * f)), 3.5f, FLinearColor(0.86f, 0.85f, 0.8f), 0.6f, 1.f, 6, 3);
		}
		else if (K < 0.13f)
		{
			B.K.Add(Paper(0.85f), FVector(16.f, 16.f, 22.f), Mid + R.RotateVector(FVector(95.f, 0.f, 12.f)), R, EWRLookMesh::Cylinder);
			B.N.Add(GraveLight(3.f), FVector(17.f, 17.f, 22.f), Mid + R.RotateVector(FVector(95.f, 0.f, 12.f)), R, EWRLookMesh::Cylinder);
		}
	}

	/** True when a local point is clear of the Graveyard's roads (half their width plus Margin cm). */
	inline bool OffRoads(const FBuild& B, const FVector& Local, float Margin)
	{
		const FVector W = B.T.TransformPosition(Local);
		for (const FWRGraveData::FPath& Rd : FWRGraveData::Get().Roads)
		{
			for (int32 i = 0; i + 1 < Rd.Points.Num(); ++i)
			{
				if (FMath::PointDistToSegment(FVector(W.X, W.Y, 0.f), FVector(Rd.Points[i].X, Rd.Points[i].Y, 0.f), FVector(Rd.Points[i + 1].X, Rd.Points[i + 1].Y, 0.f)) < Rd.Width * 0.5f + Margin) return false;
			}
		}
		return true;
	}

	/** A wall round a yard along a closed or open line of local points: coursed stone H tall and T thick, coped, laid in
	 *  pieces of up to 4 m that follow the ground (each pitched from its one end's ground to the other's: level pieces
	 *  stepped like a saw down a slope), its footing into the ground; gaps with gate piers where a road crosses it. */
	inline void YardWall(FBuild& B, const TArray<FVector2D>& Pts, float H, float T, const FSurf& S, int32 Salt)
	{
		for (int32 i = 0; i + 1 < Pts.Num(); ++i)
		{
			const FVector2D A = Pts[i], E = Pts[i + 1];
			const float Len = float((E - A).Size());
			const int32 N = FMath::Max(1, FMath::CeilToInt(Len / 400.f));
			const FVector2D U = (E - A) / FMath::Max(1.f, Len);
			const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(U.Y, U.X));
			bool bPrevOpen = true;
			for (int32 k = 0; k < N; ++k)
			{
				const FVector2D Pa = A + (E - A) * (float(k) / N), Pb = A + (E - A) * (float(k + 1) / N), Pm = (Pa + Pb) * 0.5f;
				const bool bOpen = !OffRoads(B, FVector(Pm, 0.f), 150.f);
				if (!bOpen)
				{
					const float Za = GZ(B, float(Pa.X), float(Pa.Y)), Zb = GZ(B, float(Pb.X), float(Pb.Y)), L = float((Pb - Pa).Size());
					const FRotator R(FMath::RadiansToDegrees(FMath::Atan2(Zb - Za, L)), Yaw, 0.f);
					const FVector M(Pm, (Za + Zb) * 0.5f);
					const float Sag = FMath::Min(0.f, GZ(B, float(Pm.X), float(Pm.Y)) - (Za + Zb) * 0.5f);   // (a hollow under its middle)
					const float Foot = 50.f - Sag;
					const FSurf Sk = S.Dim(0.92f + 0.12f * B.Rand(Salt + i * 31 + k));
					B.K.Add(Sk, FVector(L + 2.f, T, H + Foot), M + R.RotateVector(FVector(0.f, 0.f, (H - Foot) * 0.5f)), R);
					B.K.Add(S.Dim(0.86f), FVector(L + 2.f, T + 16.f, 30.f + Foot), M + R.RotateVector(FVector(0.f, 0.f, (30.f - Foot) * 0.5f)), R);
					B.K.Add(S.Dim(1.08f), FVector(L + 4.f, T + 14.f, 14.f), M + R.RotateVector(FVector(0.f, 0.f, H + 7.f)), R);
					B.K.Add(S.Dim(1.12f), FVector(L + 4.f, T * 0.5f, 12.f), M + R.RotateVector(FVector(0.f, 0.f, H + 18.f)), R + FRotator(0.f, 0.f, 45.f));
					if (B.Rand(Salt + i * 7 + k) < 0.3f) B.K.Add(Moss(0.75f), FVector(L * 0.6f, T + 15.f, 3.f), M + R.RotateVector(FVector(0.f, 0.f, H + 15.f)), R);
					if (B.Rand(Salt + i * 9 + k) < 0.35f) B.K.Add(Lichen(0.85f), FVector(60.f + 80.f * B.Rand(Salt + k), 2.f, 30.f + 40.f * B.Rand(Salt + k + 1)), M + R.RotateVector(FVector(0.f, (B.Rand(Salt + k + 2) < 0.5f ? -1.f : 1.f) * (T * 0.5f + 0.6f), H * 0.5f)), R);
					B.Box(M + R.RotateVector(FVector(0.f, 0.f, H * 0.5f)), FVector(L * 0.5f, T * 0.5f, H * 0.5f), R);
				}
				if (bOpen != bPrevOpen && k > 0)
				{
					// a gate pier at the change
					const FVector Pier = GAt(B, float(Pa.X), float(Pa.Y));
					B.K.Add(S.Dim(1.05f), FVector(T + 30.f, T + 30.f, H + 80.f), Pier + FVector(0, 0, (H + 80.f) * 0.5f - 20.f));
					B.K.Add(S.Dim(1.12f), FVector(T + 44.f, T + 44.f, 16.f), Pier + FVector(0, 0, H + 68.f));
					Gen(B, TEXT("SM_GravePyramid_A"), S.Dim(1.1f), Pier + FVector(0, 0, H + 96.f), FRotator::ZeroRotator, FVector((T + 30.f) / 100.f, (T + 30.f) / 100.f, 0.4f));
					B.Box(Pier + FVector(0, 0, H * 0.5f), FVector(T * 0.5f + 15.f, T * 0.5f + 15.f, H * 0.5f + 30.f));
				}
				bPrevOpen = bOpen;
			}
		}
	}

	/** A family mausoleum: a stone cell on a stepped base (the lowest step down into the ground), its walls dressed and
	 *  quoined, a front of engaged columns either side of a door (bronze gone green, or iron grille, or broken in) under
	 *  an entablature and a pediment, a pitched stone roof with an urn on its apex; Var 0 small, 1 bronze-door, 2 collapsed
	 *  (roof down, a Gravehound den), 3 with a Wickbeetle nest (wax crusting the door), 4 its door the caller's (only the
	 *  dark behind it). Front faces +X. W x D x H cm; the floor 48 cm up its steps.
	 *  (Slice 8: it was a box with a box for a pediment.) */
	inline void Mausoleum(FBuild& B, const FVector& Base, float Yaw, float W, float D, float H, int32 Var, int32 Salt)
	{
		const FRotator R(0.f, Yaw, 0.f);
		const auto P = [&](float X, float Y, float Z) { return Base + R.RotateVector(FVector(X, Y, Z)); };
		const auto P2 = [&](float X, float Y) { const FVector V = P(X, Y, 0.f); return FVector2D(V.X, V.Y); };
		const FSurf S = B.Rand(Salt) < 0.5f ? GreyStone(1.02f) : Limestone(0.95f);
		const FSurf Sd = DarkStone(0.8f);
		const bool bCollapsed = Var == 2;
		// The stepped base: three steps, the lowest carried down to the ground.
		const FVector2D Gr = GroundRange(B, FVector2D(Base.X, Base.Y), D * 0.5f + 70.f, W * 0.5f + 70.f, Yaw);
		const float Foot = Base.Z - Gr.X + 30.f;
		for (int32 s = 0; s < 3; ++s)
		{
			const float G = 100.f - 34.f * s, Hs = s == 0 ? 16.f + Foot : 16.f;
			B.K.Add(S.Dim(0.88f + 0.05f * s), FVector(D + G, W + G, Hs), P(0.f, 0.f, 16.f * (s + 1) - Hs * 0.5f), R);
		}
		B.K.Add(S.Dim(0.9f), FVector(40.f, W * 0.55f, 16.f), P(D * 0.5f + 64.f, 0.f, 8.f), R);   // the step to the door
		const float Z0 = 48.f, T = 40.f;
		const float Hw = bCollapsed ? H * 0.6f : H;
		// The back and the sides, quoined, a band at the door's head.
		StoneWall(B, P2(-D * 0.5f + T * 0.5f, -W * 0.5f), P2(-D * 0.5f + T * 0.5f, W * 0.5f), Base.Z + Z0, Hw, T, S, Salt + 3, 0.f, false, bCollapsed ? 70.f : 0.f, true, false);
		for (const float Sg : { -1.f, 1.f }) StoneWall(B, P2(-D * 0.5f, Sg * (W * 0.5f - T * 0.5f)), P2(D * 0.5f - 10.f, Sg * (W * 0.5f - T * 0.5f)), Base.Z + Z0, Hw, T, S, Salt + 5 + int32(Sg), 0.f, false, bCollapsed ? 90.f : 0.f, true, false);
		// The front: the wall either side of the door, an engaged column at each corner and each side of the door.
		const float DoorW = FMath::Min(210.f, W * 0.36f), DoorH = FMath::Min(H * 0.7f, 300.f);
		for (const float Sg : { -1.f, 1.f })
		{
			B.K.Add(S, FVector(T, (W - DoorW) * 0.5f - 6.f, Hw), P(D * 0.5f - T * 0.5f, Sg * (DoorW * 0.5f + ((W - DoorW) * 0.5f - 6.f) * 0.5f + 3.f), Z0 + Hw * 0.5f), R);
			for (const float Yc : { W * 0.5f - 22.f, DoorW * 0.5f + 34.f })
			{
				B.K.Add(S.Dim(1.06f), FVector(40.f, 40.f, Hw - 50.f), P(D * 0.5f + 12.f, Sg * Yc, Z0 + 25.f + (Hw - 50.f) * 0.5f), R, EWRLookMesh::Cylinder);
				B.K.Add(S.Dim(1.0f), FVector(52.f, 52.f, 25.f), P(D * 0.5f + 12.f, Sg * Yc, Z0 + 12.f), R);
				if (!bCollapsed || Yc < W * 0.4f) B.K.Add(S.Dim(1.1f), FVector(56.f, 56.f, 26.f), P(D * 0.5f + 12.f, Sg * Yc, Z0 + Hw - 13.f), R);
			}
		}
		B.K.Add(S.Dim(1.04f), FVector(T + 10.f, DoorW + 40.f, FMath::Max(10.f, Hw - DoorH)), P(D * 0.5f - T * 0.5f, 0.f, Z0 + DoorH + (Hw - DoorH) * 0.5f), R);
		B.K.Add(S.Dim(1.1f), FVector(T + 18.f, DoorW + 60.f, 22.f), P(D * 0.5f - T * 0.5f + 4.f, 0.f, Z0 + DoorH + 11.f), R);
		if (Var == 1)
		{
			// Bronze doors gone verdigris, two leaves with panels and ring handles.
			for (const float Y : { -DoorW * 0.25f, DoorW * 0.25f })
			{
				B.K.Add(Verdigris(), FVector(8.f, DoorW * 0.5f - 2.f, DoorH), P(D * 0.5f - 6.f, Y, Z0 + DoorH * 0.5f), R);
				B.K.Add(Bronze(0.9f), FVector(9.f, DoorW * 0.36f, DoorH * 0.3f), P(D * 0.5f - 5.f, Y, Z0 + DoorH * 0.7f), R);
				B.K.Disc(Bronze(1.1f), P(D * 0.5f, Y * 0.3f, Z0 + DoorH * 0.48f), R.Vector(), 12.f, 2.f);
			}
		}
		else if (Var == 0 || Var == 3)
		{
			// An iron grille door: the dark tomb behind it.
			B.K.Add(Sd.Dim(0.5f), FVector(6.f, DoorW, DoorH), P(D * 0.5f - 24.f, 0.f, Z0 + DoorH * 0.5f), R);
			for (float Y = -DoorW * 0.5f + 8.f; Y < DoorW * 0.5f; Y += 12.f) B.K.Rod(Iron(), P(D * 0.5f - 6.f, Y, Z0), P(D * 0.5f - 6.f, Y, Z0 + DoorH), 2.5f);
			for (const float Z : { 0.3f, 0.7f }) B.K.Add(Iron(), FVector(3.f, DoorW, 4.f), P(D * 0.5f - 6.f, 0.f, Z0 + DoorH * Z), R);
			if (Var == 3)
			{
				// Wax: a Wickbeetle nest crusting the grille and spilling down the step in drips.
				for (int32 k = 0; k < 9; ++k) B.Ball(P(D * 0.5f, (B.Rand(Salt + k) - 0.5f) * DoorW, Z0 + B.Rand(Salt + k + 20) * DoorH), 9.f + 7.f * B.Rand(Salt + k + 40), Rgb(232, 221, 176) * 0.62f, 0.5f);
				B.N.Add(Candle(2.f), FVector(10.f, DoorW * 0.5f, 20.f), P(D * 0.5f - 30.f, 0.f, Z0 + 15.f), R);
			}
		}
		else if (Var == 4)
		{
			// The caller's door (the Seven Names' bronze leaves, shut or open with the Graveyard's state): the dark behind it.
			B.K.Add(Black(0.45f), FVector(6.f, DoorW, DoorH), P(D * 0.5f - 30.f, 0.f, Z0 + DoorH * 0.5f), R);
		}
		else
		{
			// Collapsed: the door gone, a dark hole, the roof slabs fallen in, soil pushed out of the doorway.
			B.K.Add(Black(0.5f), FVector(6.f, DoorW, DoorH * 0.8f), P(D * 0.5f - 24.f, 0.f, Z0 + DoorH * 0.4f), R);
			Mound(B, P(D * 0.5f + 90.f, 0.f, 0.f), Yaw, 180.f, DoorW + 60.f, 34.f, Soil());
			for (int32 k = 0; k < 3; ++k) B.K.Add(S, FVector(D * 0.5f, W * 0.45f, 18.f), P(-D * 0.2f + k * 40.f, (k - 1) * W * 0.25f, Z0 + 30.f + k * 20.f), R + FRotator(25.f - k * 15.f, 10.f * k, 15.f));
			for (int32 k = 0; k < 4; ++k) B.K.Add(S.Dim(0.9f), FVector(60.f + 30.f * B.Rand(Salt + k), 40.f, 30.f), P(D * 0.5f + 40.f + 60.f * B.Rand(Salt + k + 4), (B.Rand(Salt + k + 8) - 0.5f) * W, 20.f), R + FRotator(10.f, 40.f * k, 8.f));
		}
		if (!bCollapsed)
		{
			// The entablature: architrave, a darker frieze, the cornice overhanging.
			const float Ze = Z0 + H;
			B.K.Add(S.Dim(1.06f), FVector(D + 30.f, W + 30.f, 26.f), P(6.f, 0.f, Ze + 13.f), R);
			B.K.Add(S.Dim(0.9f), FVector(D + 22.f, W + 22.f, 34.f), P(6.f, 0.f, Ze + 43.f), R);
			B.K.Add(S.Dim(1.1f), FVector(D + 56.f, W + 56.f, 18.f), P(8.f, 0.f, Ze + 69.f), R);
			// The pediments front and back, a raking cornice along the front's, the roof's two stone pitches between.
			const float Zp = Ze + 78.f, Half = W * 0.5f + 28.f, Rise = 0.28f * W;
			const float Pitch = FMath::RadiansToDegrees(FMath::Atan2(Rise, Half));
			for (const float E : { -1.f, 1.f }) Gen(B, TEXT("SM_GraveGable_A"), S.Dim(1.02f), P(E * (D * 0.5f + 14.f) + 8.f, 0.f, Zp + Rise * 0.5f), R, FVector(0.3f, 2.f * Half / 100.f, Rise / 100.f));
			for (const float Sg : { -1.f, 1.f })
			{
				const float Rake = Half / FMath::Cos(FMath::DegreesToRadians(Pitch));
				B.K.Add(S.Dim(1.12f), FVector(30.f, Rake + 20.f, 16.f), P(D * 0.5f + 30.f, Sg * Half * 0.5f, Zp + Rise * 0.5f + 12.f), R + FRotator(0.f, 0.f, Sg * Pitch));
				B.K.Add(S.Dim(0.95f), FVector(D + 70.f, Rake + 10.f, 14.f), P(8.f, Sg * Half * 0.5f, Zp + Rise * 0.5f + 8.f), R + FRotator(0.f, 0.f, Sg * Pitch));
				B.K.Add(Lichen(0.95f), FVector(D * 0.3f, Rake * 0.3f, 3.f), P(-D * 0.2f, Sg * Half * 0.55f, Zp + Rise * 0.45f + 15.f), R + FRotator(0.f, 0.f, Sg * Pitch));
			}
			// The urn on the apex, blocks on the pediment's corners.
			if (Var == 1) B.K.Add(Bronze(0.9f), FVector(26.f, 26.f, 50.f), P(D * 0.5f + 20.f, 0.f, Zp + Rise + 40.f), R, EWRLookMesh::Cylinder);
			else
			{
				B.K.Add(S.Dim(1.1f), FVector(30.f, 30.f, 22.f), P(D * 0.5f + 20.f, 0.f, Zp + Rise + 20.f), R);
				B.K.Add(S.Dim(1.08f), FVector(36.f, 36.f, 40.f), P(D * 0.5f + 20.f, 0.f, Zp + Rise + 50.f), R, EWRLookMesh::Sphere);
				B.K.Add(S.Dim(1.1f), FVector(14.f, 14.f, 20.f), P(D * 0.5f + 20.f, 0.f, Zp + Rise + 76.f), R, EWRLookMesh::Cone);
			}
			for (const float Sg : { -1.f, 1.f }) B.K.Add(S.Dim(1.1f), FVector(34.f, 34.f, 30.f), P(D * 0.5f + 20.f, Sg * (Half - 10.f), Zp + 15.f), R);
		}
		B.K.Add(Lichen(0.9f), FVector(4.f, W * 0.3f, H * 0.25f), P(D * 0.5f + 2.f, W * 0.28f, Z0 + H * 0.35f), R);
		B.Box(P(0.f, 0.f, (H + 120.f) * 0.5f), FVector(D * 0.5f + 20.f, W * 0.5f + 10.f, (H + 120.f) * 0.5f), R);
	}

	// ================================================================ round 2
	/** A churchyard yew's needles: the dense near-black green of the old yews. */
	inline FSurf YewGreen(float K = 1.f) { return FSurf::Cloth(Rgb(26, 46, 24) * 0.5f * K); }
	/** Yew bark: flaking red-brown. */
	inline FSurf YewBark(float K = 1.f) { return FSurf::Bark(Rgb(118, 66, 44) * 0.42f * K); }
	/** The clumps under a yew's scanned leaves (YewLeaves): the shade inside the crown, this much smaller than bare and
	 *  near-black, plain (look round 3: at 0.72 in the cloth's weave they showed between the leaves as pale pillows). */
	constexpr float YewShadeScale = 0.58f;
	inline FSurf YewShade(float K = 1.f) { return YewGreen(0.2f * K).WithPattern(WRLookPattern::Smooth); }

	/** The scanned leaves a yew's crown wears (round 3: the generated clumps alone read as smooth green pillows, cartoon
	 *  cloud trees): the European hornbeam saplings of the forest's scans (their twigs hidden, their two-sided leaves in
	 *  one material tinted the yew's near-black green, still, little subsurface), one to three over each clump of the
	 *  dome's shell (Which < 3), sized to it, so the dome's silhouette breaks into leaves and its inside stays dark.
	 *  Instanced on Owner under Parent (transforms in Parent's space), no collision, no shadow of their own (the clumps
	 *  cast the crown's). False without the Megascans pack (git-ignored: the clumps stay as they were). */
	inline bool YewLeaves(AActor* Owner, USceneComponent* Parent, const TArray<FTransform>& Clumps, const TArray<int32>& Which, int32 Seed, float Cull)
	{
		if (!Owner || !Parent || Owner->GetNetMode() == NM_DedicatedServer) return false;
		struct FLeafMesh { UStaticMesh* Mesh = nullptr; float H = 1.f, W = 1.f; };
		static TArray<FLeafMesh> Meshes;
		static bool bLoaded = false;
		if (!bLoaded)
		{
			bLoaded = true;
			for (const TCHAR* Name : { TEXT("Sapling_01"), TEXT("Sapling_02"), TEXT("Sapling_04") })
			{
				if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Megascans/3D_Plants/EuropeanHornbeam/Geometry/SimpleWind/SM_EuropeanHornbeam_%s.SM_EuropeanHornbeam_%s"), Name, Name)))
				{
					M->AddToRoot();
					const FBox Bx = M->GetBoundingBox();
					Meshes.Add({ M, float(FMath::Max(1.0, Bx.Max.Z - Bx.Min.Z)), float(FMath::Max(1.0, FMath::Max(Bx.Max.X - Bx.Min.X, Bx.Max.Y - Bx.Min.Y))) });
				}
			}
		}
		UMaterialInterface* HiddenM = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Hidden.M_Hidden"));
		UMaterialInterface* LeafBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Megascans/3D_Plants/EuropeanHornbeam/Materials/SimpleWind/MI_EuropeanHornbeam_TwoSided_ColorVar_05.MI_EuropeanHornbeam_TwoSided_ColorVar_05"));
		if (Meshes.Num() == 0 || !HiddenM || !LeafBase) return false;
		static TWeakObjectPtr<UMaterialInstanceDynamic> Dark;
		UMaterialInstanceDynamic* L = Dark.Get();
		if (!L)
		{
			L = UMaterialInstanceDynamic::Create(LeafBase, GetTransientPackage());
			L->AddToRoot();
			// (the hornbeam's mid green multiplied down to the yew's near-black green; the sun let through less than the
			// forest's leaves, no sheen, still)
			L->SetVectorParameterValue(TEXT("Albedo Tint Leaves"), FLinearColor(0.18f, 0.27f, 0.16f));
			L->SetScalarParameterValue(TEXT("LightInfluence Subsurface Strength"), 0.08f);
			L->SetScalarParameterValue(TEXT("Specular Leaves"), 0.1f);
			for (const TCHAR* Wn : { TEXT("Wind Noise Strength"), TEXT("Wind Gust Strength"), TEXT("Wind Gust Noise Strength"), TEXT("Animation Gradient") }) L->SetScalarParameterValue(Wn, 0.f);
			Dark = L;
		}
		TArray<TArray<FTransform>> Per;
		Per.SetNum(Meshes.Num());
		const auto R01 = [Seed](int32 k) { return FMath::Frac(FMath::Sin(float(Seed * 197 + k * 911)) * 43758.5453f); };
		for (int32 i = 0; i < Clumps.Num(); ++i)
		{
			if (Which.IsValidIndex(i) && Which[i] >= 3) continue;
			const FVector C = Clumps[i].GetLocation();
			// (round 3b: at 1.15 the clumps showed between the leaves up close, pillows with leaves stuck on; the leaves
			// now overlap past them, two to four over each)
			const float Size = 340.f * float(Clumps[i].GetScale3D().X) * 1.4f;
			const int32 N = FMath::Clamp(FMath::CeilToInt(Size / 320.f), 2, 4);
			const float Wt = Size / FMath::Sqrt(float(N)) * 1.25f;
			for (int32 n = 0; n < N; ++n)
			{
				const int32 m = int32(R01(i * 5 + n) * Meshes.Num() * 0.999f);
				const FLeafMesh& Lm = Meshes[m];
				const float S = Wt / Lm.W;
				const float A = 2.f * PI * (n + R01(i * 7 + n)) / N;
				const FVector Off = FVector(FMath::Cos(A), FMath::Sin(A), 0.4f * (R01(i * 19 + n) - 0.5f)) * Size * 0.24f;
				Per[m].Add(FTransform(FRotator(10.f * (R01(i * 11 + n) - 0.5f), 360.f * R01(i * 13 + n), 10.f * (R01(i * 17 + n) - 0.5f)), C + Off - FVector(0, 0, 0.58f * Lm.H * S), FVector(S)));
			}
		}
		for (int32 m = 0; m < Meshes.Num(); ++m)
		{
			if (Per[m].Num() == 0) continue;
			UHierarchicalInstancedStaticMeshComponent* H = NewObject<UHierarchicalInstancedStaticMeshComponent>(Owner);
			H->SetStaticMesh(Meshes[m].Mesh);
			H->SetupAttachment(Parent);
			for (int32 Slot = 0; Slot < H->GetNumMaterials(); ++Slot)
			{
				UMaterialInterface* Mi = Meshes[m].Mesh->GetMaterial(Slot);
				// (slot 0 is the leaves: the forest's art sets the two-sided leaf there, forest_art.json)
				H->SetMaterial(Slot, Slot == 0 || (Mi && Mi->GetPathName().Contains(TEXT("TwoSided"))) ? static_cast<UMaterialInterface*>(L) : HiddenM);
			}
			H->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			H->SetCanEverAffectNavigation(false);
			H->SetCastShadow(false);
			H->SetCullDistances(0, int32(Cull));
			H->SetCachedMaxDrawDistance(Cull);
			H->ComponentTags.Add(TEXT("GraveYew"));
			H->RegisterComponent();
			H->AddInstances(Per[m], false, false, false);
		}
		return true;
	}

	/** The yews' hash, 0..1 from a seed and an index (YewCrown's and the yew nodes' in UWRGraveWorld::StepYews). */
	inline float YewR01(int32 Seed, int32 k) { return FMath::Frac(FMath::Sin(float(Seed * 131 + k * 977)) * 43758.5453f); }

	/** Where the clumps of a yew's crown go (local to Base, the trunk's foot): a dome Width across from CrownBase up to
	 *  Height, the clumps (Tools/art/grave_meshes.py SM_YewClump_*, 3.4 m across at scale 1) laid over its shell, a few
	 *  inside to fill it, each turned its own way, the lowest sagging out (an old yew's skirts nearly reach the ground).
	 *  Out gets one transform a clump; Which its variant (0..2; 3..5 for one inside the dome: Which % 3 the mesh). */
	inline void YewCrown(TArray<FTransform>& Out, TArray<int32>& Which, const FVector& Base, float Height, float Width, float CrownBase, int32 Seed, float ClumpScale)
	{
		const FVector C = Base + FVector(0.f, 0.f, (Height + CrownBase) * 0.5f);
		const FVector Rad(Width * 0.5f, Width * 0.5f, (Height - CrownBase) * 0.5f);
		const float Clump = 340.f * ClumpScale;
		const float Area = 4.f * PI * FMath::Pow((Rad.X * Rad.Y + Rad.X * Rad.Z + Rad.Y * Rad.Z) / 3.f, 1.f);
		const int32 N = FMath::Clamp(int32(Area / (Clump * Clump * 0.55f)), 10, 260);
		const float Golden = PI * (3.f - FMath::Sqrt(5.f));
		const auto R01 = [Seed](int32 k) { return YewR01(Seed, k); };
		for (int32 i = 0; i < N; ++i)
		{
			const float Zn = 1.f - 2.f * (i + 0.5f) / N;
			if (Zn < -0.8f) continue;                                     // (the underside is open: the trunk shows under the skirts)
			const float Rr = FMath::Sqrt(1.f - Zn * Zn), A = Golden * i;
			FVector D(FMath::Cos(A) * Rr, FMath::Sin(A) * Rr, Zn);
			const float Sag = Zn < 0.f ? 1.f + 0.25f * -Zn : 1.f;         // (the skirts sag out)
			const float J = 0.86f + 0.2f * R01(i);
			const FVector P = C + FVector(D.X * Rad.X * Sag, D.Y * Rad.Y * Sag, D.Z * Rad.Z) * J;
			const float S = ClumpScale * (0.8f + 0.45f * R01(i + 300)) * (Zn > 0.6f ? 0.85f : 1.f);
			Out.Add(FTransform(FRotator(25.f * (R01(i + 600) - 0.5f), 360.f * R01(i + 900), 25.f * (R01(i + 1200) - 0.5f)), P, FVector(S, S * (0.8f + 0.3f * R01(i + 1300)), S * (1.0f + 0.3f * R01(i + 1500)))));
			Which.Add(int32(R01(i + 1800) * 2.999f));
		}
		// A few inside the dome (seen through its gaps, the crown reads solid).
		for (int32 i = 0; i < N / 8; ++i)
		{
			const FVector P = C + FVector((R01(i + 2100) - 0.5f) * Rad.X, (R01(i + 2400) - 0.5f) * Rad.Y, (R01(i + 2700) - 0.2f) * Rad.Z);
			Out.Add(FTransform(FRotator(0.f, 360.f * R01(i + 3000), 0.f), P, FVector(ClumpScale * 1.1f)));
			Which.Add(3 + i % 3);   // (3..5: inside the dome, no leaves over them: YewLeaves)
		}
	}
	/** The same crown queued as generated shapes on a build (Gen). */
	inline void YewCrownGen(FBuild& B, const FVector& Base, float Height, float Width, float CrownBase, int32 Seed, float ClumpScale)
	{
		TArray<FTransform> T;
		TArray<int32> W;
		YewCrown(T, W, Base, Height, Width, CrownBase, Seed, ClumpScale);
		static const TCHAR* Names[3] = { TEXT("SM_YewClump_A"), TEXT("SM_YewClump_B"), TEXT("SM_YewClump_C") };
		// (with the scanned leaves over them the clumps are the crown's shade: YewShade)
		const bool bLeaves = !B.bServer && YewLeaves(B.Act, B.Act->GetRootComponent(), T, W, Seed, B.Cull > 0.f ? B.Cull : 60000.f);
		for (int32 i = 0; i < T.Num(); ++i)
		{
			FTransform Ti = T[i];
			if (bLeaves) Ti.SetScale3D(Ti.GetScale3D() * YewShadeScale);
			const FSurf Sf = bLeaves ? YewShade(1.f + 0.4f * B.Rand(i * 7 + Seed)) : YewGreen(0.85f + 0.2f * B.Rand(i * 7 + Seed));
			Gen(B, Names[W[i] % 3], Sf, Ti.GetLocation(), Ti.Rotator(), Ti.GetScale3D());
		}
	}
	/** A yew (not a node: the churchyards' own, round 2): the generated trunk and its crown, H tall, W across. */
	inline void Yew(FBuild& B, const FVector& Base, float H, float W, int32 Seed)
	{
		const float S = H / 1000.f;
		Gen(B, TEXT("SM_YewTrunk_A"), YewBark(0.9f + 0.2f * B.Rand(Seed)), Base + FVector(0, 0, -15.f), FRotator(0.f, 360.f * B.Rand(Seed + 3), 0.f), FVector(S));
		YewCrownGen(B, Base, H, W, H * 0.06f, Seed, FMath::Max(0.55f, W / 900.f * 0.9f));
		B.Box(Base + FVector(0, 0, 150.f * S), FVector(50.f * S, 50.f * S, 150.f * S));
	}

	/** The still water of a pond on the round island: its lake's own (roundIsland.lakeMaterial, the pack's opaque water,
	 *  with the lake's colours and its calm), one instance an actor; null off the round island or without the pack. */
	inline UMaterialInterface* MapStillWater(AActor* Act)
	{
		if (!WRLand::OwnLandMap()) return nullptr;
		const FWRTuning& T = FWRTuning::Get();
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, *T.Str(TEXT("roundIsland.lakeMaterial"), TEXT("/Game/WaterMaterials/Materials/M_Water_Opaque.M_Water_Opaque")));
		if (!Base) return nullptr;
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, Act);
		static const TPair<const TCHAR*, float> Calm[] = { { TEXT("Wave1_Scale"), 0.f }, { TEXT("Wave2_Scale"), 0.f }, { TEXT("Wave3_Scale"), 0.f },
			{ TEXT("Foam1_Scale"), 0.f }, { TEXT("Foam2_Scale"), 0.f }, { TEXT("Foam3_Scale"), 0.f }, { TEXT("Master_Intensity"), 0.f }, { TEXT("Ocean_Offset"), 0.f },
			{ TEXT("Emissive"), 0.16f }, { TEXT("CubeMap_Intensity"), 0.f }, { TEXT("FakeSpec_Intensity"), 0.25f }, { TEXT("Refraction"), 0.01f } };
		for (const TPair<const TCHAR*, float>& P : Calm) M->SetScalarParameterValue(P.Key, P.Value);
		if (const TSharedPtr<FJsonObject> Lv = T.Object(TEXT("roundIsland.lakeVectors")))
		{
			for (const TPair<FString, TSharedPtr<FJsonValue>>& P : Lv->Values)
			{
				TArray<FString> C;
				P.Value->AsString().ParseIntoArray(C, TEXT(","));
				if (C.Num() >= 3) M->SetVectorParameterValue(FName(*P.Key), FLinearColor(FColor(uint8(FCString::Atoi(*C[0])), uint8(FCString::Atoi(*C[1])), uint8(FCString::Atoi(*C[2])))));
			}
		}
		return M;
	}

	/** A site's surroundings (round 2: the places stood alone on bare slopes): from MinR to MaxR round the site, Clusters
	 *  little groups of graves (two to six in a ragged row, each its own stone and mound), a few toppled and sunk stones
	 *  on their own, and a worn path of pale flags from the site toward the nearest road. Clear of the roads, of the other
	 *  places (Keep: 12 m round each), and of ground too steep for a grave; Smith: the slag stones. */
	inline void Surrounds(FBuild& B, float MinR, float MaxR, int32 Clusters, int32 Salt, bool bSmith = false, bool bPath = true)
	{
		const float Keep = 1200.f;
		const FWRGraveData& D = FWRGraveData::Get();
		const FVector Me = B.T.GetLocation();
		TArray<FVector> Others;
		for (const FWRGraveData::FSite& S : D.Sites) if (FVector::Dist2D(S.At, Me) > 200.f && FVector::Dist2D(S.At, Me) < MaxR + Keep) Others.Add(B.Local(S.At));
		for (const FWRGraveData::FSite& S : D.Kit) if (FVector::Dist2D(S.At, Me) > 200.f && FVector::Dist2D(S.At, Me) < MaxR + Keep) Others.Add(B.Local(S.At));
		const auto Clear = [&](float X, float Y) -> bool
		{
			for (const FVector& O : Others) if (FVector2D(X - O.X, Y - O.Y).Size() < Keep) return false;
			if (!OffRoads(B, FVector(X, Y, 0.f), 250.f)) return false;
			const float Gx = GZ(B, X + 150.f, Y) - GZ(B, X - 150.f, Y), Gy = GZ(B, X, Y + 150.f) - GZ(B, X, Y - 150.f);
			return FMath::Sqrt(Gx * Gx + Gy * Gy) < 140.f;
		};
		for (int32 c = 0; c < Clusters; ++c)
		{
			const float A = 2.f * PI * (c + 0.5f * B.Rand(Salt + c)) / Clusters, R = MinR + (MaxR - MinR) * B.Rand(Salt + c * 3 + 1);
			const FVector2D C(FMath::Cos(A) * R, FMath::Sin(A) * R);
			const int32 N = 2 + int32(B.Rand(Salt + c * 5 + 2) * 5.f);
			const float RowYaw = 90.f + 25.f * (B.Rand(Salt + c * 7 + 3) - 0.5f);   // (rows north-south, the stones facing east)
			const FVector2D Step = FVector2D(FMath::Cos(FMath::DegreesToRadians(RowYaw)), FMath::Sin(FMath::DegreesToRadians(RowYaw))) * 240.f;
			for (int32 g = 0; g < N; ++g)
			{
				const FVector2D P = C + Step * (g - N * 0.5f) + FVector2D(50.f * (B.Rand(Salt + c * 31 + g) - 0.5f), 40.f * (B.Rand(Salt + c * 37 + g) - 0.5f));
				if (!Clear(P.X, P.Y) || !Clear(P.X + 200.f, P.Y)) continue;
				const int32 Gs = Salt * 3 + c * 41 + g * 7;
				if (bSmith) { Headstone(B, GAt(B, P.X, P.Y), 6.f * (B.Rand(Gs) - 0.5f), 0, 55.f + 60.f * B.Rand(Gs + 1), 2.f + 10.f * B.Rand(Gs + 2), B.Rand(Gs + 3) < 0.1f, false, true, Gs, true); Mound(B, GAt(B, P.X + 105.f, P.Y), 0.f, 185.f, 80.f, 10.f, FSurf::Cloth(Rgb(84, 80, 76) * 0.45f)); }
				else Grave(B, GAt(B, P.X, P.Y), 8.f * (B.Rand(Gs) - 0.5f), Gs);
			}
		}
		// Toppled stones on their own, half sunk in the turf, lichened.
		for (int32 k = 0; k < Clusters; ++k)
		{
			const float A = 2.f * PI * B.Rand(Salt + 500 + k), R = MinR + (MaxR - MinR) * B.Rand(Salt + 520 + k);
			const float X = FMath::Cos(A) * R, Y = FMath::Sin(A) * R;
			if (!Clear(X, Y)) continue;
			const FRotator Rt(80.f + 10.f * B.Rand(Salt + 540 + k), 360.f * B.Rand(Salt + 560 + k), 8.f * (B.Rand(Salt + 580 + k) - 0.5f));
			const float H = 70.f + 50.f * B.Rand(Salt + 600 + k);
			B.K.Add(GreyStone(0.85f + 0.2f * B.Rand(Salt + 620 + k)), FVector(11.f, H * 0.6f, H), GAt(B, X, Y, 2.f), Rt);
			B.K.Add(Lichen(0.9f), FVector(12.f, H * 0.3f, H * 0.4f), GAt(B, X, Y, 3.f), Rt);
		}
		// The worn path to the nearest road: pale flags, some sunk, set a stride apart.
		if (!bPath) return;
		float Best = MaxR * 3.f;
		FVector2D To = FVector2D::ZeroVector;
		for (const FWRGraveData::FPath& Rd : D.Roads)
		{
			for (int32 i = 0; i + 1 < Rd.Points.Num(); ++i)
			{
				const FVector Pa = B.Local(Rd.Points[i]), Pb = B.Local(Rd.Points[i + 1]);
				const FVector Q = FMath::ClosestPointOnSegment(FVector::ZeroVector, FVector(Pa.X, Pa.Y, 0.f), FVector(Pb.X, Pb.Y, 0.f));
				if (Q.Size2D() < Best) { Best = float(Q.Size2D()); To = FVector2D(Q.X, Q.Y); }
			}
		}
		if (Best < MinR * 0.5f || Best > MaxR * 2.5f) return;
		const FVector2D U = To.GetSafeNormal();
		for (float d = MinR * 0.5f; d < Best - 200.f; d += 95.f)
		{
			const FVector2D P = U * d + FVector2D(-U.Y, U.X) * 30.f * FMath::Sin(d * 0.004f);
			if (!Clear(P.X, P.Y) && FVector2D(P).Size() > MinR) continue;
			B.K.Add(Chalk(0.62f + 0.14f * B.Rand(Salt + int32(d))), FVector(70.f + 20.f * B.Rand(Salt + int32(d) + 1), 60.f, 8.f), GAt(B, P.X, P.Y, 1.f), FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(U.Y, U.X)) + 20.f * (B.Rand(Salt + int32(d) + 2) - 0.5f), 0.f));
		}
	}
}
