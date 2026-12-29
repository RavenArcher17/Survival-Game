// The underground caves' rock (see WRLandCaves.h).

#include "WRLandCaves.h"
#include "Wildreach.h"
#include "WRLand.h"
#include "WRGameState.h"
#include "WRToolMesh.h"
#include "WRBuildLookKit.h"
#include "Components/CapsuleComponent.h"
#include "PhysicsEngine/BodySetup.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "WRTuning.h"
#include "WRTide.h"
#include "Async/ParallelFor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "WRGraveLook.h"
#include "WRBoss.h"
#include "WRForestHazards.h"

namespace WRLandCavesImpl
{
	/** (look round 2) The sea's water in the Ocean's caves, by land-caves actor: each surface and the world point its tide
	 *  is read at (the sea's own surface stops at the coast, so a flooded cave showed none). */
	struct FLcSeaWater { TWeakObjectPtr<UProceduralMeshComponent> Mesh; FVector At; };
	TMap<TWeakObjectPtr<const AActor>, TArray<FLcSeaWater>>& LcSeaWaters() { static TMap<TWeakObjectPtr<const AActor>, TArray<FLcSeaWater>> M; return M; }
	FLinearColor LcLin(uint8 R, uint8 G, uint8 B) { return FLinearColor(FColor(R, G, B)); }
	float LcSm(float E0, float E1, float X) { const float T = FMath::Clamp((X - E0) / (E1 - E0), 0.f, 1.f); return T * T * (3.f - 2.f * T); }
	float LcN2(float X, float Y)
	{
		const int32 X0 = FMath::FloorToInt(X), Y0 = FMath::FloorToInt(Y);
		const float FX = X - X0, FY = Y - Y0;
		const auto H = [](int32 A, int32 B) { uint32 V = uint32(A) * 0x8da6b343u ^ uint32(B) * 0xd8163841u ^ 0x2c1b3u; V ^= V >> 13; V *= 0x5bd1e995u; V ^= V >> 15; return float(V & 0xffff) / 32767.5f - 1.f; };
		const float SX = FX * FX * (3.f - 2.f * FX), SY = FY * FY * (3.f - 2.f * FY);
		return FMath::Lerp(FMath::Lerp(H(X0, Y0), H(X0 + 1, Y0), SX), FMath::Lerp(H(X0, Y0 + 1), H(X0 + 1, Y0 + 1), SX), SY);
	}
	float LcN3(const FVector& P) { return LcN2(P.X + P.Z * 0.37f, P.Y - P.Z * 0.61f) * 0.6f + LcN2(P.Y * 0.73f + 11.f, P.Z + P.X * 0.29f) * 0.4f; }

	/** Formation meshes (stalactites, stalagmites, columns, frozen falls), grown rather than placed: a lathe along an
	 *  axis whose radius follows a profile, its section never round (two slow waves round it, phased per ring), bent a
	 *  little, in the cave's own material (M_CaveRock / M_CaveIce: colour and roughness in the vertex colour, UV1-2 as
	 *  the walls'). */
	struct FLcGrown
	{
		TArray<FVector> V, N;
		TArray<int32> T;
		TArray<FVector2D> UV0, UV1, UV2;
		TArray<FColor> C;
	};
	float LcHash(uint32 Seed, int32 A, int32 B)
	{
		uint32 X = Seed * 0x9e3779b9u ^ uint32(A) * 0x85ebca6bu ^ uint32(B) * 0xc2b2ae35u;
		X ^= X >> 15; X *= 0x2c1b3c6du; X ^= X >> 12; X *= 0x297a2d39u; X ^= X >> 15;
		return float(X & 0xffffff) / float(0xffffff);
	}
	/** Radius(t) along Length from Base toward Dir (t 0..1); Lump = how far from round (0.1 smooth .. 0.3 knobbly). */
	void LcLathe(FLcGrown& M, const FVector& Base, const FVector& Dir, float Length, TFunctionRef<float(float)> Radius, int32 Rings, int32 Sides,
		uint32 Seed, float Bend, float Lump, const FColor& Col, const FVector2D& U1, const FVector2D& U2, float TipDense = 1.f)
	{
		// (TipDense over 1: the rings closer together toward its end, where a round top needs them)
		const FVector Ax = Dir.GetSafeNormal();
		const FVector Ref = FMath::Abs(Ax.Z) > 0.9f ? FVector::ForwardVector : FVector::UpVector;
		const FVector AY = FVector::CrossProduct(Ax, Ref).GetSafeNormal(), AZ = FVector::CrossProduct(Ax, AY);
		const float BendA = LcHash(Seed, 7, 7) * 2.f * PI;
		const FVector BendDir = AY * FMath::Cos(BendA) + AZ * FMath::Sin(BendA);
		const int32 First = M.V.Num();
		for (int32 r = 0; r <= Rings; ++r)
		{
			const float T = TipDense > 1.f ? 1.f - FMath::Pow(1.f - float(r) / Rings, TipDense) : float(r) / Rings;
			const float Rad = FMath::Max(0.f, Radius(T));
			const float dT = TipDense > 1.f ? FMath::Max(0.004f, 0.5f / Rings * FMath::Pow(1.f - float(r) / Rings, TipDense - 1.f)) : 0.5f / Rings;
			const float Slope = (Radius(FMath::Min(1.f, T + dT)) - Radius(FMath::Max(0.f, T - dT))) / (2.f * dT * Length);
			const FVector Centre = Base + Ax * (T * Length) + BendDir * (Bend * T * T);
			const float P1 = LcHash(Seed, r, 1) * 6.28f, P2 = LcHash(Seed, r / 2, 2) * 6.28f;
			for (int32 k = 0; k < Sides; ++k)
			{
				const float A = 2.f * PI * k / Sides;
				const float Wob = 1.f + Lump * (0.6f * FMath::Sin(2.f * A + P1) + 0.4f * FMath::Sin(3.f * A + P2));
				const FVector Out = AY * FMath::Cos(A) + AZ * FMath::Sin(A);
				M.V.Add(Centre + Out * (Rad * Wob));
				M.N.Add((Out - Ax * Slope).GetSafeNormal());
				M.UV0.Add(FVector2D(float(k) / Sides, T * Length / 100.f));
				M.UV1.Add(U1);
				M.UV2.Add(U2);
				M.C.Add(Col);
			}
		}
		for (int32 r = 0; r < Rings; ++r) for (int32 k = 0; k < Sides; ++k)
		{
			const int32 A = First + r * Sides + k, B = First + r * Sides + (k + 1) % Sides, C = A + Sides, D = B + Sides;
			// Facing out (Unreal's winding: clockwise seen from the front).
			M.T.Append({ A, B, C, B, D, C });
		}
	}

	/** The ground (world cm) at a world point's column: on the land's own triangles (each grid square split on its
	 *  flatter diagonal, as WRLand builds its chunks), so the skin's ground lies exactly on the land's. */
	float LcGroundZ(const FWRLandDef* L, float X, float Y)
	{
		const FVector2D M = L->ToMap(FVector(X, Y, 0.f));
		const float FX = (M.X - L->HfOrigin.X) / L->HfStep, FY = (M.Y - L->HfOrigin.Y) / L->HfStep;
		const int32 I = FMath::FloorToInt(FX), J = FMath::FloorToInt(FY);
		const float TX = FX - I, TY = FY - J;
		const float A = L->HfSample(I, J), B = L->HfSample(I + 1, J), C = L->HfSample(I, J + 1), E = L->HfSample(I + 1, J + 1);
		float H;
		if (FMath::Abs(A - E) <= FMath::Abs(B - C)) H = TX >= TY ? A + (B - A) * TX + (E - B) * TY : A + (C - A) * TY + (E - C) * TX;
		else H = TX + TY <= 1.f ? A + (B - A) * TX + (C - A) * TY : E + (C - E) * (1.f - TX) + (B - E) * (1.f - TY);
		return L->ToWorld(M, H).Z;
	}
	/** The sample whose ground a lip shows at sample (I, J): itself, or, where it is cut (a mouth's sample has no surface
	 *  of its own), the nearest drawn one. (The cut samples fell back to the zone's bare ground: in the Blue Below's
	 *  corridor a room's doorway showed squares of it in the corridor's ice floor.) */
	FIntPoint LcGroundSample(const FWRLandDef* L, int32 I, int32 J)
	{
		if (L->HfSurfaceAt(I, J) != FWRLandDef::HfHidden) return FIntPoint(I, J);
		for (int32 R = 1; R <= 4; ++R)
		{
			int32 BestD = MAX_int32;
			FIntPoint Best(I, J);
			for (int32 dj = -R; dj <= R; ++dj) for (int32 di = -R; di <= R; ++di)
			{
				if (FMath::Max(FMath::Abs(di), FMath::Abs(dj)) != R || L->HfSurfaceAt(I + di, J + dj) == FWRLandDef::HfHidden) continue;
				if (di * di + dj * dj < BestD) { BestD = di * di + dj * dj; Best = FIntPoint(I + di, J + dj); }
			}
			if (BestD < MAX_int32) return Best;
		}
		return FIntPoint(I, J);
	}
	/** The caves near a cube and, of a cavern's many shapes, those near it (empty: all of them). */
	struct FLcNear : TArray<int32>
	{
		FLcNear() {}
		FLcNear(std::initializer_list<int32> In) : TArray<int32>(In) {}
		TMap<int32, TArray<int32>> Shapes;
	};
	/** The brows' rock at a world point (cm, negative inside; huge where there's none): a rough ellipsoid each, the rock
	 *  noise on it. */
	float LcBrow(const FWRLandDef* L, const FLcNear& Caves, const FVector& P)
	{
		float Best = 1.0e6f;
		const FVector2D M = L->ToMap(P);
		const FVector Pm(M.X, M.Y, (P.Z - L->Origin.Z) / 100.f);
		for (int32 c : Caves)
		{
			const FWRLandCave& Cv = L->Caves[c];
			if (!Cv.bHasBrow) continue;
			const float A = FMath::DegreesToRadians(Cv.BrowYaw), Ca = FMath::Cos(A), Sa = FMath::Sin(A);
			// The crag and a smaller lump beside it, up its back, joined (never one smooth egg).
			const auto Egg = [&](const FVector& C, const FVector& R)
			{
				const FVector D = Pm - C;
				const FVector Q(float(D.X * Ca + D.Y * Sa) / R.X, float(-D.X * Sa + D.Y * Ca) / R.Y, float(D.Z) / R.Z);
				return (float(Q.Size()) - 1.f) * FMath::Min3(R.X, R.Y, R.Z);
			};
			const float Side = FMath::Frac(Cv.BrowYaw * 0.1f) < 0.5f ? 1.f : -1.f;
			const FVector Lump = Cv.BrowC + FVector(Ca, Sa, 0.f) * (Cv.BrowR.X * 0.45f) + FVector(-Sa, Ca, 0.f) * (Cv.BrowR.Y * 0.55f * Side) + FVector(0.f, 0.f, Cv.BrowR.Z * 0.35f);
			const float E1 = Egg(Cv.BrowC, Cv.BrowR), E2 = Egg(Lump, Cv.BrowR * 0.62f);
			const float Hj = FMath::Max(1.f - FMath::Abs(E1 - E2), 0.f);
			// Broken, not smooth: the rock noise, and creases where a ridged noise folds (the faces of a crag, its joints).
			const float Sd = FMath::Min(E1, E2) - Hj * Hj * 0.25f + 0.5f * LcN3(P / 200.f) + 0.25f * LcN3(P / 60.f + FVector(3.f, 9.f, 2.f))
				- 0.4f * FMath::Abs(LcN3(P / 120.f + FVector(11.f, 4.f, 7.f)));
			Best = FMath::Min(Best, Sd * 100.f);
		}
		return Best;
	}
	/** The Tundra's ice walls round a cube (round 14 of the look pass: the ice shelves', the glacier's and the cirque's
	 *  faces were panels of fluted ice, SM_IceFace, stood along them: rows of striped slabs from the air, a lone one like a
	 *  door on a wall). Now the steep ice itself grows out of the land, as the caves' mouths do: per heightfield sample
	 *  round the cube, how much of a wall it is (steep glacier, ice or lake ice in the Tundra, spread a sample so its top
	 *  and foot are pushed too) and the way out of it (down its slope). The rock's field takes the ground pushed out that
	 *  way (LcWallPush): the face stands proud of the land in fluted ice and its top and foot roll back into the ground. */
	struct FLcWalls
	{
		int32 I0 = 0, J0 = 0, W = 0, H = 0;
		TArray<float> Wt;
		TArray<FVector2f> Out;
		float MinZ = 0.f, MaxZ = 0.f;   // the ground's lowest and highest sample over the footprint (m)
		bool bAny = false;
		/** A wall over the footprint is basalt (FWRLandDef::RockWallBasalt): the cube takes the Volcanic's rock. */
		bool bBasalt = false;
		/** A wall over the footprint grows anywhere (FWRLandDef::RockWallAnywhere): the cube takes its own biome's rock. */
		bool bAnywhere = false;
		bool Valid(int32 I, int32 J) const { return I >= 0 && J >= 0 && I < W && J < H; }
	};
	// (set on the game thread before any cube is queued; the workers only read them)
	float GWallFrom = 44.f, GWallTo = 56.f;
	bool GWalls = true;
	float LcWallFrom() { return GWallFrom; }
	float LcWallTo() { return GWallTo; }
	/** A sample's own wall weight (before the spread): steep ice of the Tundra. (Round 14 grew the Volcanic's steep ground
	 *  as rock walls the same way: 10,000 more cubes, +12 GB on a client, and little to see on its dark ridges. Its
	 *  cliffs are carved gullies in the land and layered rock in the ground's material instead.) */
	float LcWallWeight0(const FWRLandDef* L, int32 I, int32 J, float From, float To)
	{
		const uint8 Cls = L->HfSurfaceAt(I, J);
		const bool bIce = L->SlopeIceClasses.Contains(Cls), bRock = !bIce && (L->RockWallClasses.Contains(Cls) || L->RockWallClasses.Contains(uint8(255)));
		if (Cls == FWRLandDef::HfHidden || (!bIce && !bRock) || L->NoWallClasses.Contains(Cls)) return 0.f;
		const float Gx = (L->HfSample(I + 1, J) - L->HfSample(I - 1, J)) / (2.f * L->HfStep);
		const float Gy = (L->HfSample(I, J + 1) - L->HfSample(I, J - 1)) / (2.f * L->HfStep);
		const float Slope = FMath::RadiansToDegrees(FMath::Atan(FMath::Sqrt(Gx * Gx + Gy * Gy)));
		if (Slope < From) return 0.f;
		// (a land's rock walls may start steeper than the ice's, its basalt excepted: the forest's, only on its cliffs)
		float F0 = From, T0 = To;
		const bool bAnywhere = L->RockWallAnywhere.Contains(Cls);
		if (bRock && L->RockWallFrom > 0.f && !L->RockWallBasalt.Contains(Cls) && !bAnywhere) { F0 = FMath::Max(From, L->RockWallFrom - 2.f); T0 = FMath::Max(To, F0 + 8.f); }
		if (Slope < F0) return 0.f;
		const FName B = L->BiomeAtMap(L->HfOrigin + FVector2D(float(I), float(J)) * L->HfStep);
		return (bIce ? B == TEXT("tundra") : B == L->RockWallBiome || bAnywhere) ? LcSm(F0, T0, Slope) : 0.f;
	}
	/** The walls over a map box (metres). */
	void LcBuildWalls(const FWRLandDef* L, const FVector2D& Lo, const FVector2D& Hi, FLcWalls& Out)
	{
		const float From = LcWallFrom(), To = LcWallTo();
		Out.I0 = FMath::FloorToInt((Lo.X - L->HfOrigin.X) / L->HfStep) - 1;
		Out.J0 = FMath::FloorToInt((Lo.Y - L->HfOrigin.Y) / L->HfStep) - 1;
		Out.W = FMath::CeilToInt((Hi.X - L->HfOrigin.X) / L->HfStep) + 2 - Out.I0;
		Out.H = FMath::CeilToInt((Hi.Y - L->HfOrigin.Y) / L->HfStep) + 2 - Out.J0;
		// Own weights one sample wider all round (the spread reads its neighbours).
		const int32 W2 = Out.W + 2, H2 = Out.H + 2;
		TArray<float> W0;
		W0.SetNumZeroed(W2 * H2);
		Out.MinZ = 1.0e9f; Out.MaxZ = -1.0e9f;
		for (int32 j = 0; j < H2; ++j) for (int32 i = 0; i < W2; ++i)
		{
			const int32 I = Out.I0 - 1 + i, J = Out.J0 - 1 + j;
			W0[j * W2 + i] = LcWallWeight0(L, I, J, From, To);
			if (W0[j * W2 + i] > 0.f && L->RockWallBasalt.Contains(L->HfSurfaceAt(I, J))) Out.bBasalt = true;
			if (W0[j * W2 + i] > 0.f && L->RockWallAnywhere.Contains(L->HfSurfaceAt(I, J))) Out.bAnywhere = true;
			const float Z = L->HfSample(I, J);
			Out.MinZ = FMath::Min(Out.MinZ, Z);
			Out.MaxZ = FMath::Max(Out.MaxZ, Z);
		}
		Out.Wt.SetNumZeroed(Out.W * Out.H);
		Out.Out.SetNumZeroed(Out.W * Out.H);
		for (int32 j = 0; j < Out.H; ++j) for (int32 i = 0; i < Out.W; ++i)
		{
			const auto At = [&](int32 di, int32 dj) { return W0[(j + 1 + dj) * W2 + (i + 1 + di)]; };
			const float Wt = FMath::Max(At(0, 0), 0.75f * FMath::Max(FMath::Max(At(1, 0), At(-1, 0)), FMath::Max(At(0, 1), At(0, -1))));
			if (Wt <= 0.f) continue;
			// Down the slope, from the gradient over the samples round it (smoother than one difference).
			const int32 I = Out.I0 + i, J = Out.J0 + j;
			float Gx = 0.f, Gy = 0.f;
			for (int32 d = -1; d <= 1; ++d)
			{
				const float K = d == 0 ? 2.f : 1.f;
				Gx += K * (L->HfSample(I + 1, J + d) - L->HfSample(I - 1, J + d));
				Gy += K * (L->HfSample(I + d, J + 1) - L->HfSample(I + d, J - 1));
			}
			const FVector2f D(-Gx, -Gy);
			if (D.SizeSquared() < 1.0e-4f) continue;
			Out.Wt[j * Out.W + i] = Wt;
			Out.Out[j * Out.W + i] = D.GetSafeNormal();
			Out.bAny = true;
		}
	}
	/** The walls' weight at a world point and the way out of the wall there (unit, world XY). */
	float LcWallAt(const FWRLandDef* L, const FLcWalls& Wl, float X, float Y, FVector2f& OutDir)
	{
		OutDir = FVector2f::ZeroVector;
		if (!Wl.bAny) return 0.f;
		const FVector2D M = L->ToMap(FVector(X, Y, 0.f));
		const float FX = (M.X - L->HfOrigin.X) / L->HfStep - Wl.I0, FY = (M.Y - L->HfOrigin.Y) / L->HfStep - Wl.J0;
		const int32 I = FMath::FloorToInt(FX), J = FMath::FloorToInt(FY);
		const float TX = FX - I, TY = FY - J;
		float Wt = 0.f;
		FVector2f D = FVector2f::ZeroVector;
		for (int32 c = 0; c < 4; ++c)
		{
			const int32 ci = I + (c & 1), cj = J + (c >> 1);
			if (!Wl.Valid(ci, cj)) continue;
			const float K = ((c & 1) ? TX : 1.f - TX) * ((c >> 1) ? TY : 1.f - TY);
			const float V = Wl.Wt[cj * Wl.W + ci];
			Wt += V * K;
			D += Wl.Out[cj * Wl.W + ci] * (V * K);
		}
		if (Wt <= 0.f) return 0.f;
		OutDir = D.GetSafeNormal();
		return Wt;
	}
	/** The ribs down a wall (0 in a runnel .. 1 on a rib): noise stretched up the face, so its ridges run top to bottom. */
	float LcWallRib(const FVector& P)
	{
		const float R1 = 1.f - FMath::Abs(LcN3(FVector(P.X / 360.f, P.Y / 360.f, P.Z / 2600.f)));
		const float R2 = 1.f - FMath::Abs(LcN3(FVector(P.X / 130.f + 5.f, P.Y / 130.f + 2.f, P.Z / 1100.f)));
		return FMath::Clamp(0.7f * R1 * R1 + 0.3f * R2 * R2, 0.f, 1.f);
	}
	/** How far the ice stands out of the land at a point of a wall of weight Wt (cm): over half a metre everywhere (the
	 *  land's far detail never shows through), the ribs up to a metre and a half more, set back in steps where its layers
	 *  end, lumpy. */
	float LcWallPush(const FVector& P, float Wt)
	{
		const float Step = LcSm(-0.2f, 0.2f, LcN2(P.Z / 460.f, (P.X + P.Y) / 3400.f));
		return Wt * (70.f + 120.f * LcWallRib(P) - 30.f * Step + 16.f * LcN3(P / 85.f + FVector(2.f, 9.f, 4.f)));
	}
	/** Every rock cube (S cm) the Tundra's walls reach: steep ice samples, a cube's height either side of each. */
	void LcWallCubes(const FWRLandDef* L, float S, TSet<FIntVector>& Keys)
	{
		const float From = LcWallFrom() - 2.f, To = LcWallTo();
		for (int32 J = 1; J < L->HfN - 1; ++J) for (int32 I = 1; I < L->HfN - 1; ++I)
		{
			if (LcWallWeight0(L, I, J, From, To) <= 0.f) continue;
			// (a sample's face reaches 2 m either side of it and its bulge 2 m out: 3 m and 4 m round it take in the cubes it
			// touches; at 5 m and 7 m the walls queued half again as many cubes, empty)
			const FVector W = L->ToWorld(L->HfOrigin + FVector2D(float(I), float(J)) * L->HfStep, L->HfSample(I, J));
			for (int32 dy = -1; dy <= 1; ++dy) for (int32 dx = -1; dx <= 1; ++dx) for (const float dz : { -400.f, 0.f, 400.f })
			{
				Keys.Add(FIntVector(FMath::FloorToInt((W.X + dx * 300.f) / S), FMath::FloorToInt((W.Y + dy * 300.f) / S), FMath::FloorToInt((W.Z + dz) / S)));
			}
		}
	}
	/** The open crevasses' air at a world point (cm, negative inside; huge where there's none; round 14: the Crevasse
	 *  Maze cut into the glacier). Each slot a trench down its field's slope: its walls lean in a little with depth and are
	 *  fluted, its floor Depth under the ground's surface, climbing to it over Ramp at each end. GroundZ: the ground's
	 *  height there (world cm). */
	float LcSlotAir(const FWRLandDef* L, const FVector& P, float GroundZ)
	{
		float Best = 1.0e4f;
		if (L->Crevasses.Num() == 0) return 1.0e6f;
		const FVector2D M = L->ToMap(P);
		const float Below = (GroundZ - float(P.Z)) / 100.f;
		for (const FWRLandCrevasses& F : L->Crevasses)
		{
			if (FVector2D::DistSquared(M, F.At) > 70.f * 70.f) continue;
			for (const FWRLandCrevasses::FSlot& S : F.Slots)
			{
				const FVector2D D = M - S.C;
				const float A = float(FVector2D::DotProduct(D, F.V)), Lat = float(FVector2D::DotProduct(D, F.U));
				const float Out = LcSm(S.HalfLen, S.HalfLen + S.Ramp, FMath::Abs(A));
				const float Floor = S.Depth * (1.f - Out);
				const float W = S.HalfW * (1.f - 0.2f * FMath::Clamp(Below / FMath::Max(0.1f, S.Depth), 0.f, 1.f)) * (1.f - 0.3f * Out);
				const float Wn = 0.2f * LcN3(P / 150.f) + 0.07f * LcN3(P / 45.f + FVector(5.f, 2.f, 9.f));
				Best = FMath::Min(Best, FMath::Max(FMath::Abs(Lat) - W + Wn, Below - Floor));
			}
		}
		return Best * 100.f;
	}
	/** A crevasse field reaches this cube (world cm box). */
	bool LcSlotsNear(const FWRLandDef* L, const FBox& B)
	{
		for (const FWRLandCrevasses& F : L->Crevasses)
		{
			const FVector W = L->ToWorld(F.At, 0.f);
			if (FMath::Abs(W.X - B.GetCenter().X) < B.GetExtent().X + 6000.f && FMath::Abs(W.Y - B.GetCenter().Y) < B.GetExtent().Y + 6000.f) return true;
		}
		return false;
	}
	/** The land draws its own ground over this point (no corner of its grid square is cut). */
	bool LcLandDraws(const FWRLandDef* L, float X, float Y)
	{
		const FVector2D M = L->ToMap(FVector(X, Y, 0.f));
		const FVector2D G = (M - L->HfOrigin) / L->HfStep;
		const int32 I = FMath::FloorToInt(G.X), J = FMath::FloorToInt(G.Y);
		for (int32 dj = 0; dj <= 1; ++dj) for (int32 di = 0; di <= 1; ++di)
		{
			if (L->HfSurfaceAt(I + di, J + dj) == FWRLandDef::HfHidden) return false;
		}
		return true;
	}
	/** The caves' air at a world point (cm, negative inside), the rock's noise on the walls (less on the floor). */
	float LcAir(const FWRLandDef* L, const FLcNear& Caves, const FVector& P, int32* OutCave = nullptr, float* OutFloorCm = nullptr)
	{
		const FVector2D M = L->ToMap(P);
		const FVector Pm(M.X, M.Y, (P.Z - L->Origin.Z) / 100.f);
		float Best = TNumericLimits<float>::Max(), Floor = 0.f, Width = 1.f, Calm = 0.f;
		int32 Which = INDEX_NONE;
		for (int32 c : Caves)
		{
			float F = 0.f, W = 1.f, Cm = 0.f;
			const TArray<int32>* Only = Caves.Shapes.Num() ? Caves.Shapes.Find(c) : nullptr;
			const float A = L->Caves[c].Air(Pm, &F, &W, &Cm, Only);
			if (A < Best) { Best = A; Floor = F; Width = W; Calm = Cm; Which = c; }
		}
		if (Which == INDEX_NONE) return 1.0e6f;
		// The rock's noise: up to 0.7 m on a big chamber's walls, less in a narrow passage (a squeeze stays passable), a
		// little on the floors.
		const float Wall = FMath::Clamp(0.22f * Width, 0.18f, 0.7f);
		const float Up = float(Pm.Z) - Floor;
		const float Amp = FMath::Lerp(0.12f, Wall, LcSm(0.4f, 1.6f, Up) * (1.f - Calm));
		if (L->Caves[Which].bCavern && Width > 3.f)
		{
			// A cavern's own (cave_check.mjs gameAir: change one, change the other): its floor swells and dips, its walls and
			// roof stand in great lumps and bays.
			const float K = LcSm(3.f, 9.f, Width) * (1.f - Calm);
			Best += K * (0.42f * (1.f - LcSm(1.5f, 3.f, Up)) * LcN3(FVector(P.X / 700.f, P.Y / 700.f, 0.5f)) + 1.7f * LcSm(1.5f, 5.f, Up) * LcN3(FVector(P.X / 800.f + 3.f, P.Y / 800.f + 7.f, P.Z / 600.f + 1.f)));
		}
		Best += Amp * (LcN3(P / 220.f) + 0.35f * LcN3(P / 70.f + FVector(5.f, 1.f, 3.f)));
		if (OutCave) *OutCave = Which;
		if (OutFloorCm) *OutFloorCm = L->Origin.Z + Floor * 100.f;
		return Best * 100.f;
	}
}

struct AWRLandCaves::FInsideWork
{
	TArray<FVector> At;
	WRLandCavesImpl::FLcGrown Rock, Glow, Soft;
};

AWRLandCaves::AWRLandCaves()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AWRLandCaves::BeginPlay()
{
	Super::BeginPlay();
	// 0.6 m cells (24 m cubes): at 1 m the walls showed their facets.
	Cell = FMath::Max(40.f, WRTune(TEXT("landCaves.cell"), 60.f));
	Cells = FMath::Max(8, int32(WRTune(TEXT("landCaves.cells"), 40.f)));
	for (const FWRLandDef& D : WRLand::All())
	{
		if (D.bHeightfield && D.Caves.Num() > 0 && WRLand::IsLive(D)) { Land = &D; break; }
	}
	if (!Land) { SetActorTickEnabled(false); return; }
	const float S = Cell * Cells;
	TSet<FIntVector> Keys;
	// The caves' air and the ground round their mouths (the lips' skin), in game cm: each shape's own box (a passage's
	// each stretch), not the cave's whole: the Hollow Root's box ran half a kilometre across and queued thousands of cubes
	// with no air in them.
	const auto AddBox = [&](const FBox& Bm)
	{
		const FVector A = Land->ToWorld(FVector2D(Bm.Min), Bm.Min.Z), B = Land->ToWorld(FVector2D(Bm.Max), Bm.Max.Z + 3.f);
		const FBox Bw(A.ComponentMin(B) - FVector(Cell * 2.f), A.ComponentMax(B) + FVector(Cell * 2.f));
		const FIntVector Lo(FMath::FloorToInt(Bw.Min.X / S), FMath::FloorToInt(Bw.Min.Y / S), FMath::FloorToInt(Bw.Min.Z / S));
		const FIntVector Hi(FMath::FloorToInt(Bw.Max.X / S), FMath::FloorToInt(Bw.Max.Y / S), FMath::FloorToInt(Bw.Max.Z / S));
		for (int32 z = Lo.Z; z <= Hi.Z; ++z) for (int32 y = Lo.Y; y <= Hi.Y; ++y) for (int32 x = Lo.X; x <= Hi.X; ++x) Keys.Add(FIntVector(x, y, z));
	};
	for (const FWRLandCave& C : Land->Caves)
	{
		for (const FWRLandCaveShape& Sh : C.Shapes)
		{
			if (Sh.Kind != 0 || Sh.P.Num() < 2) { AddBox(Sh.Box.ExpandBy(9.f)); continue; }
			for (int32 i = 1; i < Sh.P.Num(); ++i)
			{
				const FVector4f& P0 = Sh.P[i - 1];
				const FVector4f& P1 = Sh.P[i];
				const float Up = FMath::Max(Sh.PH.IsValidIndex(i - 1) ? Sh.PH[i - 1] : 4.f, Sh.PH.IsValidIndex(i) ? Sh.PH[i] : 4.f) + 0.5f;
				FBox Seg(ForceInit);
				Seg += FVector(P0.X - P0.W, P0.Y - P0.W, P0.Z - 0.5f);
				Seg += FVector(P0.X + P0.W, P0.Y + P0.W, P0.Z + Up);
				Seg += FVector(P1.X - P1.W, P1.Y - P1.W, P1.Z - 0.5f);
				Seg += FVector(P1.X + P1.W, P1.Y + P1.W, P1.Z + Up);
				AddBox(Seg.ExpandBy(9.f));
			}
		}
		// (the crag over a mouth, as Bounds takes it in)
		if (C.bHasBrow) { const float Rm = FMath::Max3(C.BrowR.X, C.BrowR.Y, C.BrowR.Z) + 9.6f; AddBox(FBox(C.BrowC - FVector(Rm), C.BrowC + FVector(Rm))); }
	}
	// The Tundra's ice walls (round 14): the cubes round its steep ice; built after every cube that stands in for ground
	// the land doesn't draw (the caves' mouths, the crevasses: until theirs is built there is nothing to stand on there;
	// queued in no order behind two thousand walls, a bot crossing the maze fell through the world).
	TSet<FIntVector> WallKeys;
	{
		using namespace WRLandCavesImpl;
		GWalls = WRTune(TEXT("landCaves.walls"), 1.f) > 0.f;
		// (from 44 degrees: at 40 the walls took 2,400 cubes, 2.7 GB on a client; the faces worth growing are steeper)
		GWallFrom = WRTune(TEXT("landCaves.wallFrom"), 44.f);
		GWallTo = FMath::Max(GWallFrom + 1.f, WRTune(TEXT("landCaves.wallTo"), 56.f));
		if (GWalls) LcWallCubes(Land, S, WallKeys);
		// and round each open crevasse field: its ground from 9 m under to 5 m over
		for (const FWRLandCrevasses& F : Land->Crevasses)
		{
			float Lo = 1.0e9f, Hi = -1.0e9f;
			for (int32 dy = -4; dy <= 4; ++dy) for (int32 dx = -4; dx <= 4; ++dx)
			{
				const float H = Land->Height(F.At + FVector2D(dx * 10.f, dy * 10.f));
				Lo = FMath::Min(Lo, H); Hi = FMath::Max(Hi, H);
			}
			const FVector A = Land->ToWorld(F.At - FVector2D(48.f, 48.f), Lo - 9.f), B = Land->ToWorld(F.At + FVector2D(48.f, 48.f), Hi + 5.f);
			for (int32 z = FMath::FloorToInt(A.Z / S); z <= FMath::FloorToInt(B.Z / S); ++z)
				for (int32 y = FMath::FloorToInt(A.Y / S); y <= FMath::FloorToInt(B.Y / S); ++y)
					for (int32 x = FMath::FloorToInt(A.X / S); x <= FMath::FloorToInt(B.X / S); ++x) Keys.Add(FIntVector(x, y, z));
		}
	}
	// (12-27) A cube wholly under the ground's surface (no mouth, no skylight, nothing the land doesn't draw) waits until
	// someone is near it, and goes again when they leave (Refresh): the caverns are too big to stand everywhere at once.
	if (WRTune(TEXT("landCaves.stream"), 1.f) > 0.f)
	{
		const float Q = Land->HfStep * 100.f;
		for (auto It = Keys.CreateIterator(); It; ++It)
		{
			const FVector O(It->X * S, It->Y * S, It->Z * S);
			float Low = TNumericLimits<float>::Max();
			for (float Y = -Q; Y <= S + Q; Y += Q) for (float X = -Q; X <= S + Q; X += Q) Low = FMath::Min(Low, WRLandCavesImpl::LcGroundZ(Land, O.X + X, O.Y + Y));
			if (O.Z + S > Low - 300.f || WallKeys.Contains(*It)) continue;
			Deep.Add(*It);
			It.RemoveCurrent();
		}
	}
	Queue = Keys.Array();
	int32 WallCubes = 0;
	for (const FIntVector& K : WallKeys) if (!Keys.Contains(K)) { Queue.Add(K); ++WallCubes; }
	UE_LOG(LogWildreach, Log, TEXT("LAND CAVES walls: %d more rock cubes round the Tundra's steep ice, after the %d the caves and crevasses need"), WallCubes, Keys.Num());
	ShallowKeys.Append(Queue);
	bQueued = true;
	Insides.SetNum(Land->Caves.Num());
	UE_LOG(LogWildreach, Log, TEXT("LAND CAVES %s: %d caves, %d rock cubes of %.0f m to build, %d deeper ones as players come near"), *Land->Id.ToString(), Land->Caves.Num(), Queue.Num(), S / 100.f, Deep.Num());
}

void AWRLandCaves::EndPlay(const EEndPlayReason::Type Reason)
{
	WRLandCavesImpl::LcSeaWaters().Remove(this);
	// The workers touch only their own result and the land's static data: wait for them so none outlives the world.
	for (FJob& J : InFlight) J.Task.Wait();
	InFlight.Reset();
	for (FInside& I : Insides) if (I.Work.IsValid()) I.Task.Wait();
	Insides.Reset();
	Super::EndPlay(Reason);
}

void AWRLandCaves::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// The Ocean's caves' water rides the tide (built at the mean sea: lifted by the tide's level at its cave).
	if (TArray<WRLandCavesImpl::FLcSeaWater>* Sw = WRLandCavesImpl::LcSeaWaters().Find(this))
	{
		for (const WRLandCavesImpl::FLcSeaWater& W : *Sw)
		{
			if (UProceduralMeshComponent* M = W.Mesh.Get()) M->SetRelativeLocation(FVector(0.f, 0.f, WRTide::SurfaceAt(this, W.At) - WRTide::MeanZ()));
		}
	}
	if (!bQueued) return;
	// The ice's thin places glow with the day (light through the glacier); the skylights throw the day's light about.
	{
		const AWRGameState* GS = GetWorld()->GetGameState<AWRGameState>();
		const float Day = GS ? GS->GetDaylight() : 1.f;
		if (IceLook) IceLook->SetScalarParameterValue(TEXT("Glow"), Day * WRTune(TEXT("landCaves.iceGlow"), 0.35f));
		for (int32 i = DayLights.Num() - 1; i >= 0; --i)
		{
			if (IsValid(DayLights[i])) { DayLights[i]->SetIntensity(DayLightFull[i] * Day * WRTune(TEXT("landCaves.skyBounce"), 1.f)); continue; }
			DayLights.RemoveAtSwap(i);
			DayLightFull.RemoveAtSwap(i);
		}
	}
	HoldPlayers();
	StreamClock -= DeltaSeconds;
	if (StreamClock <= 0.f)
	{
		StreamClock = FMath::Max(0.05f, WRTune(TEXT("landCaves.streamEvery"), 0.25f));
		Refresh();
	}
	const bool bDeepWork = WantDeep.Num() > 0 || InFlight.Num() > 0 || bInsideWork;
	if (bBuiltLogged)
	{
		SetActorTickInterval(bDeepWork ? 0.f : 0.05f);
		if (!bDeepWork) return;
	}
	// (12-27) 4 ms of every frame only while there's rock missing near you; the rest of the island's (minutes of it after
	// every start) a millisecond at a time.
	bNextNear |= WantDeep.Num() > 0 || bInsideWork;
	const double Budget = WRTune(bNextNear ? TEXT("landCaves.msPerFrame") : TEXT("landCaves.msPerFrameFar"), bNextNear ? 4.f : 1.f) / 1000.0;
	const double Start = FPlatformTime::Seconds();
	for (int32 i = 0; i < InFlight.Num() && FPlatformTime::Seconds() - Start < Budget;)
	{
		if (!InFlight[i].Task.IsCompleted()) { ++i; continue; }
		const FCubePtr C = InFlight[i].Cube;
		InFlight.RemoveAtSwap(i);
		if (!C.IsValid()) continue;
		if (FDeep* Dp = Deep.Find(C->Mesh.Key)) StandDeep(*Dp, FinishCube(*C, false));
		else Shallow.Add(C->Mesh.Key, FinishCube(*C, false));
	}
	if (bInsideWork) StepInsides(Start, Budget);
	const int32 MaxInFlight = FMath::Max(1, int32(WRTune(TEXT("landCaves.inFlight"), 4.f)));
	const float GroundSkin = WRTune(TEXT("landCaves.groundSkin"), 120.f);
	// (the deep rock round a player first: they may be standing in it)
	const auto Launch = [this, GroundSkin](const FIntVector& Key)
	{
		FCubePtr C = MakeShared<FCube, ESPMode::ThreadSafe>();
		C->Mesh.Key = Key;
		const float Ce = Cell;
		const int32 N = Cells;
		const FVector Loc = GetActorLocation();
		const FWRLandDef* L = Land;
		FJob& J = InFlight.AddDefaulted_GetRef();
		J.Cube = C;
		J.Task = UE::Tasks::Launch(UE_SOURCE_LOCATION, [C, L, Ce, N, Loc, GroundSkin]() { ComputeCube(L, C->Mesh.Key, Ce, N, Loc, GroundSkin, *C); });
	};
	while (WantDeep.Num() > 0 && InFlight.Num() < MaxInFlight + 2)
	{
		const FIntVector K = WantDeep.Pop(EAllowShrinking::No);
		FDeep* Dp = Deep.Find(K);
		if (!Dp || Dp->State != 0) continue;
		Dp->State = 1;
		Launch(K);
	}
	if (bBuiltLogged) return;
	// (nearest the view first: the queue was in no order, and a player who came straight to a cave far from the start
	// saw the ground cut round its mouth with no rock under it, white, for the best part of a minute)
	FVector ViewAt = FVector::ZeroVector;
	const APlayerController* ViewPC = GetWorld()->GetFirstPlayerController();
	const bool bView = ViewPC && ViewPC->PlayerCameraManager;
	if (bView) ViewAt = ViewPC->PlayerCameraManager->GetCameraLocation();
	const float CubeSize = Cell * Cells;
	while (Next < Queue.Num() && InFlight.Num() < MaxInFlight)
	{
		if (bView)
		{
			int32 Best = Next;
			double BestD = TNumericLimits<double>::Max();
			for (int32 q = Next; q < Queue.Num(); ++q)
			{
				const double D = FVector::DistSquared((FVector(Queue[q]) + FVector(0.5f)) * CubeSize, ViewAt);
				if (D < BestD) { BestD = D; Best = q; }
			}
			Queue.Swap(Next, Best);
			bNextNear = BestD < FMath::Square(double(WRTune(TEXT("landCaves.nearRange"), 30000.f)));
		}
		const FIntVector K = Queue[Next++];
		if (!Shallow.Contains(K)) Launch(K);   // (HoldPlayers may have had it built already)
	}
	if (IsBuilt())
	{
		bBuiltLogged = true;
		UE_LOG(LogWildreach, Log, TEXT("LAND CAVES built: %d rock meshes (%lld vertices not doubled across their two sections)"), Meshes, SplitSaved);
	}
}

void AWRLandCaves::ComputeCube(const FWRLandDef* L, const FIntVector& Key, float Cell, int32 Cells, const FVector& ActorLoc, float GroundSkin, FCube& Out)
{
	using namespace WRLandCavesImpl;
	const float S = Cell * Cells;
	const FVector O(Key.X * S, Key.Y * S, Key.Z * S);
	// The caves whose air comes near this cube, and of a cavern's forty shapes the ones near it (12 m: past the joins, the
	// noise and a long chamber's stretched distance, so the next cube's rock meets this one's).
	FLcNear Caves;
	const FBox CubeW(O - FVector(Cell * 2.f), O + FVector(S + Cell * 2.f));
	const auto NearCube = [L, &CubeW](const FBox& Bm)
	{
		const FVector A = L->ToWorld(FVector2D(Bm.Min), Bm.Min.Z), B = L->ToWorld(FVector2D(Bm.Max), Bm.Max.Z + 3.f);
		return FBox(A.ComponentMin(B), A.ComponentMax(B)).Intersect(CubeW);
	};
	for (int32 c = 0; c < L->Caves.Num(); ++c)
	{
		const FWRLandCave& Cv = L->Caves[c];
		if (!NearCube(Cv.Bounds(9.f))) continue;
		Caves.Add(c);
		if (!Cv.bCavern) continue;
		TArray<int32>& Of = Caves.Shapes.Add(c);
		for (int32 q = 0; q < Cv.Shapes.Num(); ++q) if (NearCube(Cv.Shapes[q].Box.ExpandBy(12.f))) Of.Add(q);
	}
	// The Tundra's ice walls round it (round 14), when the cube reaches the ground there.
	FLcWalls Wl;
	if (GWalls)
	{
		const float M = 450.f + Cell * 2.f;
		LcBuildWalls(L, L->ToMap(O - FVector(M, M, 0.f)), L->ToMap(O + FVector(S + M, S + M, 0.f)), Wl);
		if (Wl.bAny && (O.Z > L->ToWorld(FVector2D::ZeroVector, Wl.MaxZ).Z + 500.f || O.Z + S < L->ToWorld(FVector2D::ZeroVector, Wl.MinZ).Z - 500.f)) Wl.bAny = false;
	}
	// The open crevasses (round 14).
	const bool bSlots = LcSlotsNear(L, FBox(O - FVector(Cell * 2.f), O + FVector(S + Cell * 2.f)));
	if (Caves.Num() == 0 && !Wl.bAny && !bSlots) { Out.Mesh.bSkipped = true; return; }
	Out.Biome = Caves.Num() > 0 ? L->Caves[Caves[0]].Biome : L->BiomeAtMap(L->ToMap(O + FVector(S * 0.5f)));
	// (rock looks: the Volcanic's basalt, the forest's earth and root, the swamp's karst limestone, the Storm peaks' granite,
	// the Desert's red sandstone; else the ice)
	// (the forest's steep ground grown as walls: its earth and sandstone, or where it is basalt, the Great Falls' bowl,
	// the Volcanic's dark basalt)
	const bool bOwnRock = (Caves.Num() > 0 || (Wl.bAny && (L->RockWallBiome == Out.Biome || Wl.bAnywhere)))
		&& (Out.Biome == TEXT("forest") || Out.Biome == TEXT("swamp") || Out.Biome == TEXT("storm_peaks") || Out.Biome == TEXT("desert") || Out.Biome == TEXT("wasteland") || Out.Biome == TEXT("ocean"));
	if (Wl.bAny && Wl.bBasalt && L->RockWallBiome == Out.Biome) Out.Biome = TEXT("volcanic");
	else if (Out.Biome != TEXT("volcanic") && !bOwnRock) Out.Biome = TEXT("tundra");
	const bool bIce = Out.Biome == TEXT("tundra");
	const float SeaLine = WRTide::MeanZ();
	const int32 NS = Cells + 3, NC = Cells + 2;
	TArray<float> Ground;
	Ground.SetNumUninitialized(NS * NS);
	for (int32 j = 0; j < NS; ++j) for (int32 i = 0; i < NS; ++i) Ground[j * NS + i] = LcGroundZ(L, O.X + (i - 1) * Cell, O.Y + (j - 1) * Cell);
	// Each column's wall weight and way out (they don't change with height; the push does).
	TArray<float> WallW;
	TArray<FVector2f> WallD;
	if (Wl.bAny)
	{
		WallW.SetNumZeroed(NS * NS);
		WallD.SetNumZeroed(NS * NS);
		for (int32 j = 0; j < NS; ++j) for (int32 i = 0; i < NS; ++i) WallW[j * NS + i] = LcWallAt(L, Wl, O.X + (i - 1) * Cell, O.Y + (j - 1) * Cell, WallD[j * NS + i]);
	}
	// The field: the caves' air unioned with the air over the ground (negative in either).
	TArray<float> F;
	F.SetNumUninitialized(NS * NS * NS);
	ParallelFor(NS, [&](int32 k)
	{
		for (int32 j = 0; j < NS; ++j) for (int32 i = 0; i < NS; ++i)
		{
			const FVector P = O + FVector((i - 1) * Cell, (j - 1) * Cell, (k - 1) * Cell);
			// The crags at the mouths are rock added to the ground (joined to the hillside smoothly), and the cave's air is
			// carved through both: the way in is an arch through the crag, rock down to the ground either side. (Laid
			// over the air instead, a crag sat on the hillside like a balanced boulder over a hole.)
			// (an ice wall: the ground pushed out of the face, LcWallGroundZ)
			float Gz = Ground[j * NS + i];
			if (Wl.bAny && WallW[j * NS + i] > 0.f)
			{
				const FVector2f D = WallD[j * NS + i];
				const float Push = LcWallPush(P, WallW[j * NS + i]);
				Gz = FMath::Max(Gz, LcGroundZ(L, P.X - D.X * Push, P.Y - D.Y * Push));
			}
			const float G = Gz - float(P.Z), Bw = -LcBrow(L, Caves, P);
			const float Hk = FMath::Max(50.f - FMath::Abs(G - Bw), 0.f) / 50.f;
			const float Air = bSlots ? FMath::Min(LcAir(L, Caves, P), LcSlotAir(L, P, Ground[j * NS + i])) : LcAir(L, Caves, P);
			F[(k * NS + j) * NS + i] = FMath::Min(Air, FMath::Max(G, Bw) + Hk * Hk * 50.f * 0.25f);
		}
	});
	const auto Fv = [&](int32 i, int32 j, int32 k) { return F[((k + 1) * NS + (j + 1)) * NS + (i + 1)]; };
	// Nothing crosses zero in this cube (all rock or all air): no skin.
	{
		bool bNeg = false, bPos = false;
		for (const float V : F) { bNeg |= V < 0.f; bPos |= V >= 0.f; if (bNeg && bPos) break; }
		if (!bNeg || !bPos) { Out.Mesh.bSkipped = true; return; }
	}
	TArray<int32> CellVert;
	CellVert.Init(INDEX_NONE, NC * NC * NC);
	TArray<FVector> Verts, Normals;
	TArray<FColor> Colours;
	TArray<FVector2D> UVs;
	// The puddles, seams and sulfur near this cube, by cave (every vertex asks them).
	TMap<int32, TArray<const FWRLandCaveFeat*>> WetFeats;
	for (const int32 c : Caves)
	{
		TArray<const FWRLandCaveFeat*>& Of = WetFeats.Add(c);
		for (const FWRLandCaveFeat& Q : L->Caves[c].Feats)
		{
			if (Q.Kind != TEXT("puddle") && Q.Kind != TEXT("crack") && Q.Kind != TEXT("sulfur")) continue;
			const float Rq = 2.f + 2.f * FMath::Max(Q.A, Q.B);
			if (NearCube(FBox(Q.At - FVector(Rq), Q.At + FVector(Rq)))) Of.Add(&Q);
		}
	}
	TArray<bool> UnderLand;   // the land draws all round this vertex: a quad with all four such is dropped
	TArray<float> Depth;   // each vertex's depth under the ground's surface (cm)
	static const int32 Corner[8][3] = { {0,0,0},{1,0,0},{0,1,0},{1,1,0},{0,0,1},{1,0,1},{0,1,1},{1,1,1} };
	static const int32 Edge[12][2] = { {0,1},{2,3},{4,5},{6,7},{0,2},{1,3},{4,6},{5,7},{0,4},{1,5},{2,6},{3,7} };
	for (int32 k = -1; k <= Cells; ++k) for (int32 j = -1; j <= Cells; ++j) for (int32 i = -1; i <= Cells; ++i)
	{
		float Cv[8];
		int32 Neg = 0;
		for (int32 c = 0; c < 8; ++c) { Cv[c] = Fv(i + Corner[c][0], j + Corner[c][1], k + Corner[c][2]); Neg += Cv[c] < 0.f; }
		if (Neg == 0 || Neg == 8) continue;
		FVector Sum = FVector::ZeroVector;
		int32 Cnt = 0;
		for (int32 e = 0; e < 12; ++e)
		{
			const float A = Cv[Edge[e][0]], B = Cv[Edge[e][1]];
			if ((A < 0.f) == (B < 0.f)) continue;
			const float T = A / (A - B);
			Sum += FMath::Lerp(FVector(Corner[Edge[e][0]][0], Corner[Edge[e][0]][1], Corner[Edge[e][0]][2]), FVector(Corner[Edge[e][1]][0], Corner[Edge[e][1]][1], Corner[Edge[e][1]][2]), T);
			++Cnt;
		}
		FVector P = O + (FVector(i, j, k) + Sum / FMath::Max(1, Cnt)) * Cell;
		const FVector G((Cv[1] - Cv[0]) + (Cv[3] - Cv[2]) + (Cv[5] - Cv[4]) + (Cv[7] - Cv[6]), (Cv[2] - Cv[0]) + (Cv[3] - Cv[1]) + (Cv[6] - Cv[4]) + (Cv[7] - Cv[5]),
			(Cv[4] - Cv[0]) + (Cv[5] - Cv[1]) + (Cv[6] - Cv[2]) + (Cv[7] - Cv[3]));
		const FVector Nrm = (-G).GetSafeNormal();
		// The ground's skin (its term the nearer to zero: not the cave's wall or thin roof), and of that, the part on ground
		// the land draws itself (sunk 4 cm under the land's, which wins where both are). A floor lying at the ground's own
		// level is the ground's too: a passage's first metres run in at the ground's height, and drawn as the cave's rock
		// they showed as squares of ice in a tube corridor's floor at each room's doorway.
		const float GroundTerm = LcGroundZ(L, P.X, P.Y) - float(P.Z);
		const float AirHere = bSlots ? FMath::Min(LcAir(L, Caves, P), LcSlotAir(L, P, GroundTerm + float(P.Z))) : LcAir(L, Caves, P);
		const float BrowHere = -LcBrow(L, Caves, P);
		// An ice wall's face (the pushed ground well over the land's own here) is the wall's, never the ground's skin.
		float WallHere = 0.f, WallLift = 0.f;
		if (Wl.bAny)
		{
			FVector2f D;
			WallHere = LcWallAt(L, Wl, P.X, P.Y, D);
			if (WallHere > 0.f)
			{
				const float Push = LcWallPush(P, WallHere);
				WallLift = LcGroundZ(L, P.X - D.X * Push, P.Y - D.Y * Push) - (GroundTerm + float(P.Z));
			}
		}
		// (at 15 cm the bulge's thin edge along a wall's foot counted as ground and was dropped in a ragged line: a sheet
		// lying a few cm over the snow with a cracked edge)
		const bool bWall = WallLift > 2.f;
		const bool bBrowSkin = BrowHere >= GroundTerm - 5.f && BrowHere <= AirHere + 5.f;
		const bool bGroundSkin = !bBrowSkin && !bWall && (AirHere > GroundTerm + 5.f || (Nrm.Z > 0.7f && FMath::Abs(GroundTerm) < 30.f));
		// (round 13: a brow's skin lying on the ground, away from the cave's air, is the ground's too: drawn as the lip over
		// ground the land draws as well, the two fought, a patchy grey square on the snow in front of each Tundra mouth)
		const bool bOnGround = !bWall && FMath::Abs(GroundTerm) < 20.f && Nrm.Z > 0.5f && AirHere > 60.f;
		const bool bUnderLand = (bGroundSkin || bOnGround) && FMath::Abs(GroundTerm) < GroundSkin && LcLandDraws(L, P.X, P.Y);
		// Dropped only where the land draws all round it, as far as a quad of the skin reaches (two cells): a quad whose
		// corners all lay on drawn ground could still reach over the corner of a cut square between them, and was dropped
		// with it, leaving a sliver of nothing along the cut's edge (round 14: hairlines across the snow in front of the
		// Hollow Ice's mouth).
		bool bLandAround = bUnderLand;
		for (int32 d = 0; d < 8 && bLandAround; ++d)
		{
			static const int32 Off[8][2] = { {1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1} };
			bLandAround = LcLandDraws(L, P.X + Off[d][0] * 2.f * Cell, P.Y + Off[d][1] * 2.f * Cell);
		}
		if (bUnderLand) P.Z -= 4.f;
		CellVert[((k + 1) * NC + (j + 1)) * NC + (i + 1)] = Verts.Num();
		Verts.Add(P - ActorLoc);
		UnderLand.Add(bLandAround);
		Depth.Add(GroundTerm);
		Normals.Add(Nrm);
		// The rock's UV: slowly along the ground, height up the wall (M_HeldTool's grain runs along U, so the ice's grain
		// lies in level strata; projected from above it ran down every wall in streaks). The lip's are made again triangle by
		// triangle below, as the land's.
		const FVector2D M = L->ToMap(P);
		UVs.Add(FVector2D((M.X + M.Y) / 40.f, float(P.Z) / 400.f));
		// The land's own vertex data here, bilinear from its four samples.
		const float GX = (M.X - L->HfOrigin.X) / L->HfStep, GY = (M.Y - L->HfOrigin.Y) / L->HfStep;
		const int32 I0 = FMath::FloorToInt(GX), J0 = FMath::FloorToInt(GY);
		const float TX = GX - I0, TY = GY - J0;
		FLinearColor C(0.f, 0.f, 0.f, 0.f);
		float Mix[6] = { 0.f, 0.f, 0.f, 0.f, 0.f, 0.f };
		for (int32 c = 0; c < 4; ++c)
		{
			const FIntPoint GS = LcGroundSample(L, I0 + (c & 1), J0 + (c >> 1));
			const int32 SI = GS.X, SJ = GS.Y;
			const float Wt = ((c & 1) ? TX : 1.f - TX) * ((c >> 1) ? TY : 1.f - TY);
			float Rough = 0.9f;
			FLinearColor Gc = L->HfGround(SI, SJ, Nrm, Rough);
			Gc.A = 1.f - Rough;
			C += Gc * Wt;
			if (L->bLayered) { float Lm[6]; L->HfLayers(SI, SJ, Lm); for (int32 m = 0; m < 6; ++m) Mix[m] += Lm[m] * Wt; }
		}
		Out.Colours.Add(C);
		{
			// The cave's own rock. Only smooth values per vertex (the ice's strata and the basalt's grain are drawn per pixel:
			// a pattern that wraps, worked out per vertex, broke into sharp triangles).
			float FloorCm = 0.f;
			int32 InCave = INDEX_NONE;
			LcAir(L, Caves, P, &InCave, &FloorCm);
			// Moss where a skylight's light falls on the floor and its debris cone (the floor round the hole, facing up).
			float Moss = 0.f;
			if (InCave != INDEX_NONE)
			{
				const FVector2D Mv = L->ToMap(P);
				for (const FWRLandCaveShape& Sh : L->Caves[InCave].Shapes)
				{
					if (Sh.Kind != 2 || Sh.Talus.Y <= 0.f) continue;
					const float Dm = float(FVector2D::Distance(Mv, FVector2D(Sh.C)));
					Moss = FMath::Max(Moss, (1.f - LcSm(float(Sh.R.X) + 0.3f, float(Sh.Talus.Z) + 0.8f, Dm)) * LcSm(0.35f, 0.75f, Nrm.Z) * (0.6f + 0.4f * LcSm(-0.4f, 0.4f, LcN3(P / 90.f))));
				}
			}
			const float Above = (float(P.Z) - FloorCm) / 100.f;
			// 1 at the ground's surface, 0 by 2.5 m under it, and 0 again by 1.5 m over it (a crag's face is rock, not ground).
			const float Lip = GroundTerm >= 0.f ? LcSm(-250.f, -60.f, -GroundTerm) : 1.f - LcSm(40.f, 150.f, -GroundTerm);
			FLinearColor Rc;
			float RRough;
			FVector2D U1(0.f, 0.f), U2(0.f, 0.f);
			if (bIce)
			{
				// Snow drifted on the floors; ice elsewhere. Thin cover (under 2.5-6.5 m) lets the day through; the
				// deeper the darker.
				// A crag's outside, out in the weather away from the cave's air, is old ice plastered with snow and rime,
				// the blue showing through in places; the clean blue is the arch's inside and the cave's (round 13: the
				// mouths were blue jelly on the snow).
				const float Weather = LcSm(60.f, 220.f, AirHere) * LcSm(20.f, 120.f, -GroundTerm) * (0.6f + 0.35f * LcSm(-0.5f, 0.5f, LcN3(P / 160.f + FVector(3.f, 1.f, 5.f))));
				const float Snow = FMath::Max(LcSm(0.45f, 0.75f, Nrm.Z), Weather);
				const FLinearColor SnowC = FMath::Lerp(LcLin(214, 226, 238), LcLin(190, 206, 224), LcSm(-0.3f, 0.5f, LcN3(P / 120.f)));
				Rc = FMath::Lerp(SnowC, C, Lip);
				RRough = FMath::Lerp(0.8f, 1.f - C.A, Lip);
				U1 = FVector2D((1.f - Snow) * (1.f - Lip), GroundTerm > 0.f ? LcSm(450.f, 150.f, GroundTerm) : 0.f);
				U2 = FVector2D(LcSm(500.f, 1500.f, GroundTerm), 0.f);
				// An ice wall out in the open (round 14): weathered white-blue ice, the glacier's strata faint over it and
				// bluer down the runnels between its ribs; snow on its ledges and top, rime plastered on in patches.
				const float K = LcSm(0.f, 0.3f, WallHere) * LcSm(150.f, 400.f, AirHere);
				if (K > 0.f)
				{
					const float Rib = LcWallRib(P);
					const float Up = LcSm(0.5f, 0.8f, Nrm.Z);
					const float Rime = 0.45f * LcSm(0.05f, 0.6f, LcN3(P / 320.f + FVector(4.f, 7.f, 1.f)));
					const float WSnow = FMath::Max(Up, Rime);
					const FLinearColor Weathered = FMath::Lerp(LcLin(214, 226, 236), LcLin(178, 200, 222), LcSm(-0.4f, 0.4f, LcN3(P / 170.f)));
					const FLinearColor WRc = FMath::Lerp(FMath::Lerp(Weathered, SnowC, WSnow), C, Lip);
					const float WRough = FMath::Lerp(FMath::Lerp(0.5f, 0.8f, WSnow), 1.f - C.A, Lip);
					// (at 0.3-0.85 the strata ran across every face in bold blue and white stripes a metre apart)
					const float WIce = (0.08f + 0.4f * FMath::Square(1.f - Rib)) * (1.f - WSnow) * (1.f - Lip);
					Rc = FMath::Lerp(Rc, WRc, K);
					RRough = FMath::Lerp(RRough, WRough, K);
					U1 = FVector2D(FMath::Lerp(float(U1.X), WIce, K), U1.Y * (1.f - K));
					U2 *= 1.f - K;
				}
			}
			else
			{
				// Basalt: dark, rusty where the iron weathered, glazed (darker, glossy) up the walls and over the roof where
				// the flow ran, dustier and rougher on the floor.
				const float N1 = LcN3(P / 520.f), N2 = LcN3(P / 170.f + FVector(7.f, 3.f, 1.f));
				const bool bEarth = Out.Biome == TEXT("forest"), bKarst = Out.Biome == TEXT("swamp");
				const bool bGranite = Out.Biome == TEXT("storm_peaks"), bSand = Out.Biome == TEXT("desert"), bVoid = Out.Biome == TEXT("wasteland"), bSea = Out.Biome == TEXT("ocean"), bNoLava = bEarth || bKarst || bGranite || bSand || bVoid || bSea;
				FLinearColor B = FMath::Lerp(LcLin(46, 43, 41), LcLin(64, 60, 56), LcSm(-0.4f, 0.6f, N2));
				B = FMath::Lerp(B, LcLin(86, 54, 36), 0.7f * LcSm(0.35f, 0.75f, N1));
				const float OnFloor = LcSm(0.55f, 0.85f, Nrm.Z), Glaze = bNoLava ? 0.f : LcSm(0.9f, 2.2f, Above) * (1.f - OnFloor);
				B = FMath::Lerp(B, LcLin(34, 34, 38), 0.7f * Glaze);
				B = FMath::Lerp(B, LcLin(72, 66, 60), 0.6f * OnFloor);
				if (bEarth)
				{
					// The forest's: brown sandstone and packed earth under the trees, darker where the roots' water stains it,
					// the floor loose soil and leaf-mould blown in.
					B = FMath::Lerp(LcLin(84, 68, 50), LcLin(108, 90, 66), LcSm(-0.4f, 0.6f, N2));
					B = FMath::Lerp(B, LcLin(54, 42, 30), 0.6f * LcSm(0.2f, 0.7f, N1));
					B = FMath::Lerp(B, LcLin(66, 52, 38), 0.7f * OnFloor);
				}
				else if (bKarst)
				{
					// The swamp's: pale grey limestone, wet, the flowstone over it streaked green-grey and darker down the
					// walls where the water runs; mud on the floor.
					B = FMath::Lerp(LcLin(118, 116, 104), LcLin(148, 144, 130), LcSm(-0.4f, 0.6f, N2));
					B = FMath::Lerp(B, LcLin(74, 80, 68), 0.55f * LcSm(0.15f, 0.7f, N1 + 0.4f * LcN3(P / 60.f + FVector(2.f, 9.f, 4.f))));
					B = FMath::Lerp(B, LcLin(70, 64, 52), 0.75f * OnFloor);
				}
				else if (bGranite)
				{
					// The Storm peaks': grey granite, darker slate in bands, a green-blue copper stain where water seeps down the
					// walls, the floor grit and spall.
					B = FMath::Lerp(LcLin(88, 90, 94), LcLin(116, 118, 122), LcSm(-0.4f, 0.6f, N2));
					B = FMath::Lerp(B, LcLin(56, 60, 68), 0.55f * LcSm(0.25f, 0.7f, N1));
					B = FMath::Lerp(B, LcLin(66, 104, 92), 0.35f * LcSm(0.55f, 0.85f, LcN3(P / 90.f + FVector(5.f, 2.f, 7.f))) * (1.f - OnFloor));
					B = FMath::Lerp(B, LcLin(82, 82, 84), 0.7f * OnFloor);
				}
				else if (bVoid)
				{
					// (slice 9) The Wasteland's: grey dolomite, the colour drawn out of it, darker in its joints, a black glass
					// glaze where a rift once opened in the rock; the floor grey dust.
					B = FMath::Lerp(LcLin(104, 100, 96), LcLin(136, 132, 126), LcSm(-0.4f, 0.6f, N2));
					B = FMath::Lerp(B, LcLin(70, 66, 64), 0.5f * LcSm(0.25f, 0.7f, N1));
					B = FMath::Lerp(B, LcLin(16, 14, 22), 0.4f * LcSm(0.62f, 0.86f, LcN3(P / 80.f + FVector(3.f, 6.f, 2.f))) * (1.f - OnFloor));
					B = FMath::Lerp(B, LcLin(120, 116, 110), 0.7f * OnFloor);
				}
				else if (bSand)
				{
					// The Desert's: red sandstone laid down in bands (the old dunes turned to rock), paler where it's worn, the
					// floor drifted sand blown in, a white crust of nitre in places.
					const float Band = 0.5f + 0.5f * FMath::Sin(float(P.Z) / 45.f + 1.7f * LcN3(P / 300.f));
					B = FMath::Lerp(LcLin(142, 84, 56), LcLin(184, 122, 80), Band);
					B = FMath::Lerp(B, LcLin(110, 62, 44), 0.45f * LcSm(0.3f, 0.75f, N1));
					B = FMath::Lerp(B, LcLin(212, 206, 194), 0.6f * LcSm(0.62f, 0.85f, LcN3(P / 70.f + FVector(1.f, 8.f, 3.f))) * (1.f - OnFloor));
					B = FMath::Lerp(B, LcLin(196, 160, 112), 0.8f * OnFloor);
				}
				if (bSea)
				{
					// (slice 10) The Ocean's: pale cream-grey limestone laid in beds, wet and darker under the sea line, a dark
					// band of weed and barnacles where the tide works (-1 .. +1.5 m about it), the floors sand. The Saltkin Mine
					// (dry, high in the Spine) crusted white with salt; Lazarus Deep (60 m down in the Blue Wall) dark and cold.
					const FName Theme = InCave != INDEX_NONE ? L->Caves[InCave].Site : NAME_None;
					const float Bed = 0.5f + 0.5f * FMath::Sin(float(P.Z) / 38.f + 1.4f * LcN3(P / 260.f));
					B = FMath::Lerp(LcLin(150, 144, 128), LcLin(186, 180, 162), Bed * (0.6f + 0.4f * LcSm(-0.4f, 0.6f, N2)));
					B = FMath::Lerp(B, LcLin(112, 106, 92), 0.45f * LcSm(0.3f, 0.75f, N1));
					const float SeaZ = SeaLine, Wet = LcSm(SeaZ + 40.f, SeaZ - 60.f, float(P.Z));
					B = FMath::Lerp(B, B * 0.62f, Wet);
					const float Tide = (1.f - LcSm(150.f, 220.f, float(P.Z) - SeaZ)) * LcSm(-140.f, -90.f, float(P.Z) - SeaZ) * (1.f - OnFloor * 0.5f);
					B = FMath::Lerp(B, FMath::Lerp(LcLin(34, 40, 24), LcLin(70, 68, 58), LcSm(0.2f, 0.7f, LcN3(P / 35.f + FVector(4.f, 2.f, 9.f)))), 0.85f * Tide);
					B = FMath::Lerp(B, Wet > 0.5f ? LcLin(150, 140, 112) : LcLin(176, 164, 132), 0.8f * OnFloor);
					if (Theme == TEXT("saltkin_mine"))
					{
						B = FMath::Lerp(LcLin(120, 112, 100), LcLin(146, 138, 124), LcSm(-0.4f, 0.6f, N2));
						// (look round 3: the crusts in drifts and runs, half the walls white, finer patches between)
						const float Crust = FMath::Max(LcSm(-0.15f, 0.3f, LcN3(P / 90.f + FVector(1.f, 8.f, 3.f))), 0.7f * LcSm(0.2f, 0.5f, LcN3(P / 28.f + FVector(5.f, 2.f, 7.f))));
						B = FMath::Lerp(B, LcLin(238, 234, 226), 0.92f * Crust * (1.f - OnFloor * 0.5f));
						B = FMath::Lerp(B, LcLin(132, 120, 104), 0.7f * OnFloor);
					}
					else if (Theme == TEXT("lazarus_deep"))
					{
						B = FMath::Lerp(LcLin(40, 48, 60), LcLin(62, 72, 86), LcSm(-0.4f, 0.6f, N2));
						B = FMath::Lerp(B, LcLin(26, 30, 40), 0.5f * LcSm(0.3f, 0.75f, N1));
					}
				}
				B = FMath::Lerp(B, FMath::Lerp(LcLin(38, 52, 22), LcLin(58, 66, 30), LcSm(-0.3f, 0.5f, LcN3(P / 45.f))), 0.85f * Moss * (bSand || bVoid || bSea ? 0.f : 1.f));
				// Seep water: a puddle stands level in the floor's hollows (its waterline from cave_layout: the floor's lowest
				// 40% under its footprint), the rock round it damp and darker. UV1.y = how far under the waterline, +0.3 (m,
				// 0..0.6: 0 dry, over 0.3 under water). It changes linearly across each triangle, so the material finds the
				// exact line where the level water meets the rock, as ragged as the floor. Past the footprint the waterline
				// falls away.
				// A seam still glowing (crack): the floor round its zig-zag hot (UV2.x = heat: M_CaveRock draws the lava's crack
				// pattern glowing in it), the crust there black and glassy. Sulfur round a gas vent: a yellow and white crust.
				float Water = 0.f, Damp = 0.f, Heat = 0.f, Sulf = 0.f, SeamD = 1.f, Seam = 1.f;
				if (InCave != INDEX_NONE)
				{
					const FVector2D Mv = L->ToMap(P);
					const float Vz = (float(P.Z) - L->Origin.Z) / 100.f;
					for (const FWRLandCaveFeat* PfP : WetFeats.FindChecked(InCave))
					{
						const FWRLandCaveFeat& Pf = *PfP;
						const float Dx = float(Mv.X - Pf.At.X), Dy = float(Mv.Y - Pf.At.Y);
						if (Pf.Kind == TEXT("puddle"))
						{
							// (look round 3: an Ocean cave's puddle under the sea drew a mirror on the flooded floor)
							if (bSea && L->Origin.Z + Pf.At.Z * 100.f < SeaLine) continue;
							// (12-28: a puddle by a terrace's lip took the whole floor of the hall under it for its bed, a mirror 20 m across)
							if (Vz < float(Pf.At.Z) - 0.75f) continue;
							const float Ya = FMath::DegreesToRadians(Pf.Yaw);
							const float E = FMath::Sqrt(FMath::Square((Dx * FMath::Cos(Ya) + Dy * FMath::Sin(Ya)) / FMath::Max(0.2f, Pf.A))
								+ FMath::Square((-Dx * FMath::Sin(Ya) + Dy * FMath::Cos(Ya)) / FMath::Max(0.2f, Pf.B))) + 0.25f * LcN3(P / 70.f);
							const float Under = float(Pf.At.Z) - Vz - 0.5f * FMath::Max(0.f, E - 0.8f);
							Water = FMath::Max(Water, FMath::Clamp(Under + 0.3f, 0.f, 0.6f));
							Damp = FMath::Max(Damp, (1.f - LcSm(0.9f, 1.7f, E)) * OnFloor);
						}
						else if (Pf.Kind == TEXT("crack"))
						{
							const FVector2f Dir(FMath::Cos(FMath::DegreesToRadians(Pf.Yaw)), FMath::Sin(FMath::DegreesToRadians(Pf.Yaw)));
							const float Along = FMath::Clamp(Dx * Dir.X + Dy * Dir.Y, 0.f, Pf.A);
							const float D = FMath::Sqrt(FMath::Square(Dx - Dir.X * Along) + FMath::Square(Dy - Dir.Y * Along));
							if (!bSea) Heat = FMath::Max(Heat, (1.f - LcSm(0.1f, 0.8f, D)) * OnFloor * (1.f - LcSm(0.6f, 1.2f, FMath::Abs(Vz - float(Pf.At.Z)))));   // (no lava under the Ocean: its cracks are fissures)
							// The fissure itself: the signed distance across the nearest leg of the zig-zag (UV2.y; linear across
							// each triangle, so the material finds its line exactly).
							if (D < SeamD) { SeamD = D; Seam = Dx * Dir.Y - Dy * Dir.X >= 0.f ? D : -D; }
						}
						else if (Pf.Kind == TEXT("sulfur"))
						{
							const float D = FMath::Sqrt(Dx * Dx + Dy * Dy) + 0.2f * LcN3(P / 40.f);
							Sulf = FMath::Max(Sulf, (1.f - LcSm(Pf.A * 0.5f, Pf.A * 1.6f + 0.4f, D)) * OnFloor);
						}
					}
				}
				B = FMath::Lerp(B, LcLin(20, 19, 19), 0.75f * Heat);
				B = FMath::Lerp(B, FMath::Lerp(LcLin(170, 146, 52), LcLin(178, 172, 150), LcSm(-0.2f, 0.5f, LcN3(P / 25.f + FVector(3.f, 1.f, 0.f)))), 0.8f * Sulf);
				B *= 1.f - 0.45f * Damp;
				Rc = FMath::Lerp(B, C, Lip);
				RRough = FMath::Lerp(FMath::Lerp(FMath::Lerp(FMath::Lerp(FMath::Lerp(bKarst || (bSea && float(P.Z) < SeaLine) ? 0.5f : bEarth || bSand ? 0.9f : bGranite ? 0.82f : 0.78f, 0.36f, Glaze), 0.92f, OnFloor), 0.97f, Moss), 0.5f, Heat), 1.f - C.A, Lip);
				// (UV1.x: the lava's flow lines along a tube's walls, only in the Volcanic's)
				U1 = FVector2D(bNoLava ? 0.f : Above, Water * (1.f - Lip));
				U2 = FVector2D(Heat * (1.f - Lip), FMath::Clamp(Seam, -1.f, 1.f));
			}
			Out.RockColours.Add(FWRToolMesh::Pack(Rc, RRough));
			Out.RockUV1.Add(U1);
			Out.RockUV2.Add(U2);
			Out.LipTangentX.Add(FVector(1.f, 0.f, 0.f));
		}
		Out.UV1.Add(FVector2D(Mix[0], Mix[1]));
		Out.UV2.Add(FVector2D(Mix[2], Mix[3]));
		Out.UV3.Add(FVector2D(Mix[4], Mix[5]));
		Colours.Add(FWRToolMesh::Pack(C, 1.f - C.A));
	}
	const auto CV = [&](int32 i, int32 j, int32 k) { return CellVert[((k + 1) * NC + (j + 1)) * NC + (i + 1)]; };
	TArray<int32> Tris, Lip;
	// The lip (drawn as the land) is the skin less than LipDepth under the ground's surface: the ground round a mouth or a
	// doorway and the first of its rim; deeper is the cave's rock. A triangle across that depth is cut where it crosses
	// it, so the land's look gives way to the rock's along a smooth line (taken quad by quad, it changed in 1 m steps, and
	// the Tundra's mouths showed a stair of snow against the ice). The ice's colours fade to the ground's by then.
	constexpr float LipDepth = 90.f, LipAbove = 50.f;
	// > 0 inside the lip's band (from LipAbove over the ground's surface to LipDepth under it).
	const auto LipS = [&](float D) { return FMath::Min(LipDepth - D, D + LipAbove); };
	TMap<uint64, int32> Mids;
	const auto LerpPacked = [](const FColor& A, const FColor& B, float T)
	{
		return FColor(uint8(FMath::RoundToInt(FMath::Lerp(float(A.R), float(B.R), T))), uint8(FMath::RoundToInt(FMath::Lerp(float(A.G), float(B.G), T))),
			uint8(FMath::RoundToInt(FMath::Lerp(float(A.B), float(B.B), T))), uint8(FMath::RoundToInt(FMath::Lerp(float(A.A), float(B.A), T))));
	};
	// The vertex where an edge crosses LipDepth (made once per edge, so the triangles either side share it: no crack).
	const auto Mid = [&](int32 X, int32 Y)
	{
		const uint64 Key = (uint64(FMath::Min(X, Y)) << 32) | uint64(FMath::Max(X, Y));
		if (const int32* Found = Mids.Find(Key)) return *Found;
		const int32 Lo = FMath::Min(X, Y), Hi = FMath::Max(X, Y);
		const float SL = LipS(Depth[Lo]), SH = LipS(Depth[Hi]);
		const float T = FMath::Clamp(SL / (SL - SH), 0.f, 1.f);
		const int32 N = Verts.Num();
		const FVector V = FMath::Lerp(Verts[Lo], Verts[Hi], T), Nm = FMath::Lerp(Normals[Lo], Normals[Hi], T).GetSafeNormal();
		const FVector2D U = FMath::Lerp(UVs[Lo], UVs[Hi], T);
		const FColor Cp = LerpPacked(Colours[Lo], Colours[Hi], T);
		const FLinearColor Cl = FMath::Lerp(Out.Colours[Lo], Out.Colours[Hi], T);
		const FVector2D U1 = FMath::Lerp(Out.UV1[Lo], Out.UV1[Hi], T), U2 = FMath::Lerp(Out.UV2[Lo], Out.UV2[Hi], T), U3 = FMath::Lerp(Out.UV3[Lo], Out.UV3[Hi], T);
		Verts.Add(V);
		Normals.Add(Nm);
		UVs.Add(U);
		Colours.Add(Cp);
		Out.Colours.Add(Cl);
		Out.UV1.Add(U1);
		Out.UV2.Add(U2);
		Out.UV3.Add(U3);
		{
			const FColor Rc = LerpPacked(Out.RockColours[Lo], Out.RockColours[Hi], T);
			const FVector2D R1 = FMath::Lerp(Out.RockUV1[Lo], Out.RockUV1[Hi], T), R2 = FMath::Lerp(Out.RockUV2[Lo], Out.RockUV2[Hi], T);
			Out.RockColours.Add(Rc);
			Out.RockUV1.Add(R1);
			Out.RockUV2.Add(R2);
			Out.LipTangentX.Add(FVector(1.f, 0.f, 0.f));
		}
		UnderLand.Add(false);
		Depth.Add(FMath::Lerp(Depth[Lo], Depth[Hi], T));
		Mids.Add(Key, N);
		return N;
	};
	// A triangle (in its facing order) into the lip, the rock, or cut between them.
	const auto Emit = [&](int32 X, int32 Y, int32 Z)
	{
		const int32 V[3] = { X, Y, Z };
		bool bLip[3];
		for (int32 n = 0; n < 3; ++n) bLip[n] = LipS(Depth[V[n]]) >= 0.f;
		if (bLip[0] && bLip[1] && bLip[2]) { Lip.Append({ X, Y, Z }); return; }
		if (!bLip[0] && !bLip[1] && !bLip[2]) { Tris.Append({ X, Y, Z }); return; }
		int32 Lone = 0;
		for (int32 n = 0; n < 3; ++n) if (bLip[n] != bLip[(n + 1) % 3] && bLip[n] != bLip[(n + 2) % 3]) Lone = n;
		const int32 A = V[Lone], B = V[(Lone + 1) % 3], C = V[(Lone + 2) % 3];
		const int32 AB = Mid(A, B), AC = Mid(A, C);
		TArray<int32>& Own = bLip[Lone] ? Lip : Tris;
		TArray<int32>& Rest = bLip[Lone] ? Tris : Lip;
		Own.Append({ A, AB, AC });
		Rest.Append({ AB, B, C });
		Rest.Append({ AB, C, AC });
	};
	const auto Quad = [&](int32 A, int32 B, int32 C, int32 E, const FVector& RockDir)
	{
		if (A < 0 || B < 0 || C < 0 || E < 0) return;
		// The skin lying on ground the land draws itself: the land's.
		if (UnderLand[A] && UnderLand[B] && UnderLand[C] && UnderLand[E]) return;
		// Each triangle faces the air on its own, judged by the surface's own normal at its corners (toward the air): the
		// grid axis of its edge misjudged triangles lying edge-on to it, and those showed as holes you saw the sky through.
		const auto Tri = [&](int32 X, int32 Y, int32 Z)
		{
			const FVector Air = Normals[X] + Normals[Y] + Normals[Z];
			const FVector Toward = Air.IsNearlyZero() ? -RockDir : Air;
			if (FVector::DotProduct(FVector::CrossProduct(Verts[Y] - Verts[X], Verts[Z] - Verts[X]), -Toward) >= 0.f) Emit(X, Y, Z);
			else Emit(X, Z, Y);
		};
		Tri(A, B, C);
		Tri(A, C, E);
	};
	for (int32 k = 0; k < Cells; ++k) for (int32 j = 0; j < Cells; ++j) for (int32 i = 0; i < Cells; ++i)
	{
		const float V0 = Fv(i, j, k);
		const float Sign = V0 < 0.f ? 1.f : -1.f;
		if ((V0 < 0.f) != (Fv(i + 1, j, k) < 0.f)) Quad(CV(i, j - 1, k - 1), CV(i, j, k - 1), CV(i, j, k), CV(i, j - 1, k), FVector(Sign, 0.f, 0.f));
		if ((V0 < 0.f) != (Fv(i, j + 1, k) < 0.f)) Quad(CV(i - 1, j, k - 1), CV(i - 1, j, k), CV(i, j, k), CV(i, j, k - 1), FVector(0.f, Sign, 0.f));
		if ((V0 < 0.f) != (Fv(i, j, k + 1) < 0.f)) Quad(CV(i - 1, j - 1, k), CV(i, j - 1, k), CV(i, j, k), CV(i - 1, j, k), FVector(0.f, 0.f, Sign));
	}
	// The lip's UVs, triangle by triangle: from above on ground, from the side on a steep face (map metres / 4, as the
	// land's), each triangle with corners of its own. (With the projection chosen per corner, a triangle whose corners
	// were projected two ways smeared the ground's texture across it in streaks; down a steep face projected from above
	// it ran in streaks too.)
	if (Lip.Num() > 0)
	{
		const auto Copy = [&](int32 V, const FVector2D& U, const FVector& TanX)
		{
			const FVector Vp = Verts[V], Nm = Normals[V];
			const FColor Cp = Colours[V];
			const FLinearColor Cl = Out.Colours[V];
			const FVector2D U1 = Out.UV1[V], U2 = Out.UV2[V], U3 = Out.UV3[V];
			const FColor Rc = Out.RockColours[V];
			const FVector2D R1 = Out.RockUV1[V], R2 = Out.RockUV2[V];
			const float Dp = Depth[V];
			const int32 N = Verts.Num();
			Verts.Add(Vp);
			Normals.Add(Nm);
			UVs.Add(U);
			Colours.Add(Cp);
			Out.Colours.Add(Cl);
			Out.UV1.Add(U1);
			Out.UV2.Add(U2);
			Out.UV3.Add(U3);
			Out.RockColours.Add(Rc);
			Out.RockUV1.Add(R1);
			Out.RockUV2.Add(R2);
			Out.LipTangentX.Add(TanX);
			UnderLand.Add(false);
			Depth.Add(Dp);
			return N;
		};
		TArray<int32> Own;
		Own.Reserve(Lip.Num());
		for (int32 t = 0; t + 2 < Lip.Num(); t += 3)
		{
			const int32 Tri[3] = { Lip[t], Lip[t + 1], Lip[t + 2] };
			const FVector Fn = FVector::CrossProduct(Verts[Tri[1]] - Verts[Tri[0]], Verts[Tri[2]] - Verts[Tri[0]]).GetSafeNormal();
			const int32 Proj = FMath::Abs(Fn.Z) >= 0.6f ? 0 : FMath::Abs(Fn.X) > FMath::Abs(Fn.Y) ? 1 : 2;
			for (const int32 V : Tri)
			{
				const FVector P = Verts[V] + ActorLoc;
				const FVector2D M = L->ToMap(P);
				const float Zm = float(P.Z) / 100.f;
				// (The tangent runs along U as projected: the ground's normal map lit the right way round.) Where the land
				// keeps its shore's wetness in the first UV's X (WRLand HfWet, M_IslandGround: the round island), the lip
				// keeps it there too: given map metres, every lip east of the island's middle drew as wet ground (dark and
				// glossy), a grey square on the snow in front of each Tundra mouth (round 13).
				const float Wet = L->HfWet(FMath::RoundToInt((M.X - L->HfOrigin.X) / L->HfStep), FMath::RoundToInt((M.Y - L->HfOrigin.Y) / L->HfStep));
				const FVector2D U = Wet >= 0.f ? FVector2D(Wet, 0.f) : Proj == 0 ? M / 4.f : Proj == 1 ? FVector2D(M.Y, Zm) / 4.f : FVector2D(M.X, Zm) / 4.f;
				Own.Add(Copy(V, U, Proj == 1 ? FVector(0.f, 1.f, 0.f) : FVector(1.f, 0.f, 0.f)));
			}
		}
		Lip = MoveTemp(Own);
	}
	if (Tris.Num() == 0 && Lip.Num() == 0) return;
	// Only the vertices a triangle uses, renumbered (round 14: a cube kept every vertex of the ground's skin it dropped,
	// with the walls most of its memory).
	{
		TArray<int32> Map;
		Map.Init(INDEX_NONE, Verts.Num());
		int32 Used = 0;
		for (const int32 I : Tris) if (Map[I] == INDEX_NONE) Map[I] = Used++;
		for (const int32 I : Lip) if (Map[I] == INDEX_NONE) Map[I] = Used++;
		if (Used < Verts.Num())
		{
			const auto Pack = [&Map, Used](auto& Arr)
			{
				using FElem = typename std::remove_reference_t<decltype(Arr)>::ElementType;
				TArray<FElem> Kept;
				Kept.SetNum(Used);
				for (int32 i = 0; i < Map.Num() && i < Arr.Num(); ++i) if (Map[i] != INDEX_NONE) Kept[Map[i]] = Arr[i];
				Arr = MoveTemp(Kept);
			};
			Pack(Verts); Pack(Normals); Pack(UVs); Pack(Colours);
			Pack(Out.Colours); Pack(Out.UV1); Pack(Out.UV2); Pack(Out.UV3);
			Pack(Out.RockColours); Pack(Out.RockUV1); Pack(Out.RockUV2); Pack(Out.LipTangentX);
			for (int32& I : Tris) I = Map[I];
			for (int32& I : Lip) I = Map[I];
		}
	}
	Out.Mesh.Verts = MoveTemp(Verts);
	Out.Mesh.Tris = MoveTemp(Tris);
	Out.Lip = MoveTemp(Lip);
	Out.Mesh.Normals = MoveTemp(Normals);
	Out.Mesh.UVs = MoveTemp(UVs);
	Out.Mesh.Colours = MoveTemp(Colours);
}

namespace WRLandCavesImpl
{
	/** A land's cavern: the light its crystals or caps give, which of the two, and what fills its sunken lake (as
	 *  cave_cavern.mjs LOOK: change one, change the other). */
	struct FLcTheme { FLinearColor Glow; FName Lake; };
	FLcTheme LcTheme(FName Biome)
	{
		if (Biome == TEXT("volcanic")) return { FLinearColor(1.f, 0.45f, 0.14f), TEXT("lava") };
		if (Biome == TEXT("tundra")) return { FLinearColor(0.45f, 0.72f, 1.f), TEXT("ice") };
		if (Biome == TEXT("forest")) return { FLinearColor(0.36f, 1.f, 0.62f), TEXT("water") };
		if (Biome == TEXT("swamp")) return { FLinearColor(0.3f, 0.86f, 0.78f), TEXT("water") };
		if (Biome == TEXT("storm_peaks")) return { FLinearColor(0.66f, 0.6f, 1.f), TEXT("water") };
		if (Biome == TEXT("desert")) return { FLinearColor(1.f, 0.7f, 0.34f), TEXT("water") };
		return { FLinearColor(0.68f, 0.34f, 1.f), TEXT("dark") };
	}
	/** In the Ocean's caves and the Saltkin Mine crusts stand for the drips, the stalagmites and the columns (PlaceInside);
	 *  over the water a sea cave has no drips at all. 0: a drip as anywhere, 1: a crust, 2: nothing. */
	int32 LcCrust(const FWRLandCave& Cave, FName Kd, float WorldZ)
	{
		if (Cave.Biome != TEXT("ocean") || (Kd != TEXT("drip") && Kd != TEXT("mite") && Kd != TEXT("column"))) return 0;
		const bool bUnder = WorldZ < WRTide::MeanZ() - 50.f;
		// (look round 3: a sea cave's roof over the water hung with 121 stalactites, seen from under as dark
		// blotches: a wave-cut sea cave has none; its stalagmites and columns kept, as rock)
		if (!bUnder && Cave.Site != TEXT("saltkin_mine") && Kd == TEXT("drip")) return 2;
		return bUnder || Cave.Site == TEXT("saltkin_mine") ? 1 : 0;
	}
	/** A flat face of a crystal, drawn from its outer side (Out), its three corners' colours (alpha: how much of it glows). */
	void LcFace(FLcGrown& M, const FVector& A, const FVector& B, const FVector& C, const FColor& Ca, const FColor& Cb, const FColor& Cc, const FVector& Out)
	{
		FVector N = FVector::CrossProduct(B - A, C - A).GetSafeNormal();
		const int32 F = M.V.Num();
		// Unreal draws the side where the stored order's cross points away from the viewer: store it pointing in.
		const bool bTurn = FVector::DotProduct(N, Out) > 0.f;
		if (bTurn) { M.V.Append({ A, C, B }); M.C.Append({ Ca, Cc, Cb }); }
		else { M.V.Append({ A, B, C }); M.C.Append({ Ca, Cb, Cc }); N = -N; }
		for (int32 k = 0; k < 3; ++k) { M.N.Add(N); M.UV0.Add(FVector2D::ZeroVector); M.UV1.Add(FVector2D::ZeroVector); M.UV2.Add(FVector2D::ZeroVector); }
		M.T.Append({ F, F + 1, F + 2 });
	}
	/** One crystal: a six-sided prism from Root along Dir (its sides uneven, as they grow), its slanted six-faced point. */
	void LcCrystal(FLcGrown& M, const FVector& Root, const FVector& Dir, float Len, float Rad, const FColor& C0, const FColor& C1, const FColor& C2, uint32 Seed)
	{
		FVector AY, AZ;
		Dir.FindBestAxisVectors(AY, AZ);
		const float Turn = LcHash(Seed, 1, 70) * 6.28f, Neck = 0.68f + 0.16f * LcHash(Seed, 2, 70);
		const FVector Tp = Root + Dir * Len + (AY * (LcHash(Seed, 3, 70) - 0.5f) + AZ * (LcHash(Seed, 4, 70) - 0.5f)) * Rad * 0.8f, Mid = Root + Dir * (Len * Neck);
		FVector R0[6], R1[6];
		for (int32 k = 0; k < 6; ++k)
		{
			const float A = Turn + 1.0472f * k + 0.25f * (LcHash(Seed, k, 71) - 0.5f), Rk = Rad * (0.82f + 0.36f * LcHash(Seed, k, 72));
			const FVector O = AY * FMath::Cos(A) + AZ * FMath::Sin(A);
			R0[k] = Root + O * Rk * 0.86f;
			R1[k] = Mid + O * Rk + Dir * (Len * 0.07f * (LcHash(Seed, k, 73) - 0.5f));
		}
		for (int32 k = 0; k < 6; ++k)
		{
			const int32 q = (k + 1) % 6;
			const FVector Out = ((R1[k] + R1[q]) * 0.5f - Mid).GetSafeNormal();
			LcFace(M, R0[k], R0[q], R1[q], C0, C0, C1, Out);
			LcFace(M, R0[k], R1[q], R1[k], C0, C1, C1, Out);
			LcFace(M, R1[k], R1[q], Tp, C1, C1, C2, (Out + Dir * 0.6f).GetSafeNormal());
		}
	}
	/** A lathe's rings coloured by how far along it they are. */
	void LcTint(FLcGrown& M, int32 First, int32 Rings, int32 Sides, TFunctionRef<FColor(float)> Of)
	{
		for (int32 r = 0; r <= Rings; ++r) { const FColor C = Of(float(r) / Rings); for (int32 k = 0; k < Sides; ++k) M.C[First + r * Sides + k] = C; }
	}
}

void AWRLandCaves::GrowInside(const FWRLandDef* L, int32 CaveIndex, const FVector& Here, bool bDraw, FInsideWork& Out)
{
	using namespace WRLandCavesImpl;
	const FWRLandCave& Cave = L->Caves[CaveIndex];
	// The cave's floor under a point (actor-local cm): from a little over it down to the rock, the walls' noise and
	// all (set on the bare number, pebbles hung over the hollows). Points not in the cave's air (on the ground over it)
	// stay where they are.
	const FLcNear ThisCave = { CaveIndex };
	const auto FloorAt = [&](const FVector& Local)
	{
		const FVector Wp = Local + Here;
		if (LcAir(L, ThisCave, Wp + FVector(0.f, 0.f, 30.f)) >= 0.f) return Local;
		for (float Z = Wp.Z + 30.f; Z > Wp.Z - 120.f; Z -= 6.f)
		{
			if (LcAir(L, ThisCave, FVector(Wp.X, Wp.Y, Z)) < 0.f) continue;
			return FVector(Local.X, Local.Y, (LcAir(L, ThisCave, FVector(Wp.X, Wp.Y, Z + 3.f)) >= 0.f ? Z + 3.f : Z) - Here.Z + 2.f);
		}
		return Local;
	};
	const bool bIce = Cave.Biome == TEXT("tundra");
	// Their surface: the basalt's glazed dark (no flow lines: UV1.x 0); the ice clear (UV1.x 1, not thin, not dark).
	const bool bEarth = Cave.Biome == TEXT("forest"), bKarst = Cave.Biome == TEXT("swamp");
	const FColor Col = bIce ? FWRToolMesh::Pack(FLinearColor(0.75f, 0.82f, 0.9f), 0.2f) : bEarth ? FWRToolMesh::Pack(LcLin(78, 64, 48), 0.85f)
		: bKarst ? FWRToolMesh::Pack(LcLin(132, 128, 114), 0.4f) : Cave.Biome == TEXT("storm_peaks") ? FWRToolMesh::Pack(LcLin(96, 98, 102), 0.8f)
		: Cave.Biome == TEXT("desert") ? FWRToolMesh::Pack(LcLin(160, 102, 68), 0.9f) : Cave.Biome == TEXT("wasteland") ? FWRToolMesh::Pack(LcLin(118, 114, 108), 0.85f)
		: Cave.Biome == TEXT("ocean") ? FWRToolMesh::Pack(Cave.Site == TEXT("lazarus_deep") ? LcLin(52, 60, 72) : LcLin(168, 160, 142), 0.7f)
		: FWRToolMesh::Pack(Cave.bCavern ? LcLin(62, 54, 50) : LcLin(38, 36, 38), 0.45f);
	const FColor RootCol = FWRToolMesh::Pack(LcLin(56, 40, 27), 0.9f);
	const FVector2D U1 = bIce ? FVector2D(1.f, 0.f) : FVector2D(0.f, 0.f), U2 = bIce ? FVector2D(0.f, 1.f) : FVector2D(0.f, 0.f);
	FLcGrown& G = Out.Rock;
	const FLcTheme Theme = LcTheme(Cave.Biome);
	Out.At.SetNumUninitialized(Cave.Feats.Num());
	// (a long search each: many at once)
	ParallelFor(Cave.Feats.Num(), [&](int32 i)
	{
		const FWRLandCaveFeat& F = Cave.Feats[i];
		const FName Kd = F.Kind;
		const bool bOnFloor = Kd == TEXT("rock") || Kd == TEXT("pebble") || Kd == TEXT("puddle") || Kd == TEXT("mite") || Kd == TEXT("icemite") || Kd == TEXT("crystal") || Kd == TEXT("cap") || Kd == TEXT("bones")
			|| Kd == TEXT("column") || Kd == TEXT("icecolumn") || Kd == TEXT("crack") || Kd == TEXT("sulfur") || Kd == TEXT("bench") || Kd == TEXT("fern") || Kd == TEXT("foxfire");
		const FVector At0 = L->ToWorld(FVector2D(F.At), F.At.Z) - Here;
		Out.At[i] = bOnFloor ? FloorAt(At0) : At0;
	});
	if (!bDraw) return;
	// (a great one's rings and sides by its size: at seven sides a spire a metre and a half thick showed its flats)
	const auto Sides = [](float Rad, int32 Least) { return FMath::Clamp(Least + int32((Rad - 25.f) / 7.f), Least, 22); };
	const auto Rings = [](float Len, int32 Least) { return FMath::Clamp(Least + int32((Len - 250.f) / 45.f), Least, 30); };
	const auto Glowing = [&Theme](float Bright, float White, float Glow) { return FWRToolMesh::Pack(FMath::Lerp(Theme.Glow, FLinearColor::White, White) * Bright, Glow); };
	int32 Seed = 0;
	const uint32 CaveSeed = GetTypeHash(Cave.Id.ToString());   // (the text's: the same on every machine)
	for (int32 i = 0; i < Cave.Feats.Num(); ++i)
	{
		const FWRLandCaveFeat& F = Cave.Feats[i];
		++Seed;
		const FName Kd = F.Kind;
		const FVector At = Out.At[i];
		const float A = F.A * 100.f, B = F.B * 100.f;
		const uint32 S0 = uint32(Seed * 7919) + CaveSeed;
		if (LcCrust(Cave, Kd, float((At + Here).Z))) continue;
			if (Kd == TEXT("drip") || Kd == TEXT("icicle"))
			{
				// A cluster hanging from the ceiling (roots sunk into the rock): one long, a few shorter round it. The lava
				// tubes' are lavacicles: short, knobbly, dark and glazed; the ice's long, smooth, ringed where they dripped.
				{
					const int32 Many = 2 + int32(LcHash(S0, 1, 1) * 4.f);
					for (int32 n = 0; n < Many; ++n)
					{
						const float Sc = n == 0 ? 1.f : 0.3f + 0.5f * LcHash(S0, n, 2);
						const float Off = n == 0 ? 0.f : B * (1.5f + 2.5f * LcHash(S0, n, 3));
						const FVector P = At + FRotator(0.f, 360.f * LcHash(S0, n, 4), 0.f).Vector() * Off;
						const float Root = 90.f, Len = bIce ? Root + (A - Root) * Sc : Root + (A - Root) * Sc * 0.55f;
						const float R0 = (bIce ? B * 1.3f : B * 1.5f) * (0.6f + 0.4f * Sc);
						LcLathe(G, P, -FVector::UpVector, Len, [R0, Root, Len, bIce](float T)
						{
							const float D = T * Len;
							if (D < Root) return R0 * 1.1f;                                 // in the rock
							const float U = (D - Root) / FMath::Max(1.f, Len - Root);      // 0 at the ceiling .. 1 the tip
							const float Taper = FMath::Pow(FMath::Max(0.f, 1.f - U), bIce ? 0.8f : 0.65f);
							const float Rings2 = 1.f + (bIce ? 0.06f : 0.14f) * FMath::Sin(U * (bIce ? 22.f : 13.f));
							return FMath::Max(U > 0.97f ? 0.f : 1.5f, R0 * (0.12f + 0.88f * Taper) * Rings2);
						}, 10, bIce ? 9 : 7, S0 + n * 31, Len * 0.06f, bIce ? 0.06f : 0.2f, Col, U1, U2);
					}
				}
			}
			else if (Kd == TEXT("root"))
			{
				// The forest's: roots down through the roof from the trees over it, a few strands from one place, thin,
				// wandering as they hang (the lathe's sway), their ends frayed fine.
				{
					const int32 Many = 2 + int32(LcHash(S0, 1, 5) * 3.f);
					for (int32 n = 0; n < Many; ++n)
					{
						const float Sc = n == 0 ? 1.f : 0.45f + 0.45f * LcHash(S0, n, 6);
						const FVector P = At + FRotator(0.f, 360.f * LcHash(S0, n, 7), 0.f).Vector() * (n == 0 ? 0.f : 12.f + 30.f * LcHash(S0, n, 8));
						const float Len = 60.f + (A - 60.f) * Sc, R0 = B * (0.7f + 0.5f * Sc);
						LcLathe(G, P, -FVector::UpVector, Len, [R0, Len](float T)
						{
							const float D = T * Len;
							if (D < 60.f) return R0 * 1.2f;                                  // in the rock
							const float U = (D - 60.f) / FMath::Max(1.f, Len - 60.f);
							return FMath::Max(U > 0.96f ? 0.f : 0.6f, R0 * (1.f - 0.85f * U));
						}, 12, 6, S0 + n * 37, Len * 0.12f, 0.25f, RootCol, U1, U2);
					}
				}
			}
			else if (Kd == TEXT("mite") || Kd == TEXT("icemite"))
			{
				// A stalagmite (in the lava tubes a dribble spire): a broad foot, terraces where the drip stood longest, a round
				// top the drops wear, one in four squat and domed, one in six leaning; younger ones about its foot. (12-28: at
				// twelve even rings the tops came to a point, a row of chessmen across a big chamber.)
				const auto One = [&](const FVector& Foot0, float H, float R0, uint32 Sd, int32 NR, int32 NS)
				{
					const bool bSquat = LcHash(Sd, 1, 21) < 0.25f;
					const float Taper = bSquat ? 0.34f : 0.62f + 0.16f * LcHash(Sd, 2, 21), Pw = bSquat ? 1.8f : 0.8f, Dome = bSquat ? 0.3f : FMath::Clamp(R0 * (1.f - Taper) * 1.1f / FMath::Max(1.f, H), 0.05f, 0.3f);
					const float Ph = 6.28f * LcHash(Sd, 3, 21), Fr = 9.f + 9.f * LcHash(Sd, 4, 21), Rr = R0 * (bSquat ? 1.3f : 1.f);
					LcLathe(G, Foot0 - FVector(0.f, 0.f, 25.f), FVector::UpVector, H + 25.f, [=](float T)
					{
						const float Foot = 1.f + 1.15f * FMath::Pow(1.f - FMath::Min(T * 2.6f, 1.f), 2.4f);
						const float D = (T - (1.f - Dome)) / Dome, Top = D > 0.f ? FMath::Sqrt(FMath::Max(0.f, 1.f - D * D)) : 1.f;
						// (terraces: each swells out and is cut back under, not a sine's beads)
						const float Saw = FMath::Frac(T * Fr / 6.28f + Ph), Step = Saw < 0.75f ? Saw / 0.75f : (1.f - Saw) / 0.25f;
						return Rr * (1.f - Taper * FMath::Pow(T, Pw)) * Foot * Top * (0.94f + (bIce ? 0.07f : 0.12f) * Step);
					}, NR, NS, Sd, H * (LcHash(Sd, 5, 21) < 0.17f ? 0.14f : 0.04f), bIce ? 0.07f : 0.17f, Col, U1, U2, 1.7f);
				};
				One(At, A, B * 1.15f, S0, Rings(A, 18), Sides(B * 1.15f, 11));
				const int32 Young = int32(LcHash(S0, 9, 21) * 3.4f);
				for (int32 n = 0; n < Young; ++n)
				{
					const float Sc = 0.16f + 0.3f * LcHash(S0, n, 22);
					const FVector P = At + FRotator(0.f, 360.f * LcHash(S0, n, 23), 0.f).Vector() * (B * (1.9f + 1.5f * LcHash(S0, n, 24)));
					One(P - FVector(0.f, 0.f, 8.f), A * Sc, B * (0.35f + 0.6f * Sc), S0 + 977u * uint32(n + 1), 10, 8);
				}
			}
			else if (Kd == TEXT("column") || Kd == TEXT("icecolumn"))
			{
				// A column: a stalagmite and a stalactite grown together, flared at both ends, waisted where they met.
				{
					const float H = A, R0 = B;
					LcLathe(G, At - FVector(0.f, 0.f, 30.f), FVector::UpVector, H + 60.f, [R0](float T)
					{
						const float Flare = 1.f + 1.3f * FMath::Pow(1.f - T, 5.f) + 0.9f * FMath::Pow(T, 4.f);
						const float Waist = 1.f - 0.3f * FMath::Exp(-FMath::Square((T - 0.55f) / 0.12f));
						return R0 * Flare * Waist * (1.f + 0.08f * FMath::Sin(T * 23.f));
					}, 16, 12, S0, 0.f, bIce ? 0.07f : 0.16f, Col, U1, U2);
				}
			}
			else if (Kd == TEXT("icefall"))
			{
				// A frozen fall: ice poured down the wall and set, a few fused ropes of it, swelling where it pooled at the
				// foot and in bulges on the way down, the ropes' ends hanging free.
				{
					const float H = A;
					for (int32 n = 0; n < 3; ++n)
					{
						const FVector P = At + FRotator(0.f, 360.f * LcHash(S0, n, 9), 0.f).Vector() * (B * 0.6f * n);
						const float R0 = B * (0.55f + 0.35f * LcHash(S0, n, 10)), Ph = LcHash(S0, n, 11) * 6.28f;
						LcLathe(G, P - FVector(0.f, 0.f, 20.f), FVector::UpVector, H + 20.f, [R0, Ph](float T)
						{
							const float Foot = 1.f + 0.9f * FMath::Pow(1.f - FMath::Min(T * 4.f, 1.f), 2.f);
							return R0 * Foot * (0.75f + 0.25f * FMath::Sin(T * 9.f + Ph)) * (1.f + 0.12f * FMath::Sin(T * 31.f + Ph));
						}, 18, 10, S0 + n * 13, H * 0.04f, 0.1f, Col, U1, U2);
					}
				}
			}
			else if (Kd == TEXT("trapped") && Cave.bCavern)
			{
				// Old ice with something in it (PlaceInside: its bones): a slumped mass against the wall, two shoulders to it.
				const FVector F0 = FloorAt(At), Fw = FRotator(0.f, F.Yaw, 0.f).Vector(), Sd = FRotator(0.f, F.Yaw + 90.f, 0.f).Vector();
				const auto Mass = [&](const FVector& P, float H, float R0, uint32 Sn) { LcLathe(G, P - FVector(0.f, 0.f, 40.f), FVector::UpVector, H + 40.f, [R0](float T) { return R0 * (1.18f - 0.3f * T) * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Pow(T, 5.f))) * (1.f + 0.05f * FMath::Sin(T * 19.f)); }, 18, 20, Sn, 30.f, 0.16f, Col, U1, U2, 1.6f); };
				Mass(F0 - Fw * 60.f, 330.f, 170.f, S0);
				Mass(F0 - Fw * 40.f + Sd * 165.f, 235.f, 130.f, S0 + 11u);
				Mass(F0 - Fw * 70.f - Sd * 175.f, 190.f, 120.f, S0 + 23u);
			}
			else if (Kd == TEXT("crystal"))
			{
				// A cluster of crystal: one great point leaning out of the rock (B: 0 up .. 1 level, toward Yaw), smaller ones
				// crowding round its foot, leaning away from it; dark at the root, brighter toward the tips, lit from inside.
				const FVector Lean = FRotator(0.f, F.Yaw, 0.f).Vector();
				const FVector Dir = (FVector::UpVector * (1.f - F.B) + Lean * F.B).GetSafeNormal();
				const float Rad = A * (0.11f + 0.05f * LcHash(S0, 1, 60));
				const FColor C0 = Glowing(0.10f, 0.1f, 0.06f), C1 = Glowing(0.42f, 0.15f, 0.3f), C2 = Glowing(0.8f, 0.45f, 0.8f);
				LcCrystal(Out.Glow, At - Dir * (A * 0.12f), Dir, A * 1.12f, Rad, C0, C1, C2, S0);
				const int32 Many = A > 60.f ? 4 + int32(LcHash(S0, 2, 60) * 4.f) : 2;
				for (int32 n = 0; n < Many; ++n)
				{
					const FVector Side = FRotator(0.f, 360.f * (n + LcHash(S0, n, 61)) / Many, 0.f).Vector();
					const float Ln = A * (0.22f + 0.4f * FMath::Square(LcHash(S0, n, 62)));
					const FVector Dn = (Dir * 0.75f + Side * (0.35f + 0.5f * LcHash(S0, n, 63))).GetSafeNormal();
					LcCrystal(Out.Glow, At + Side * Rad * (0.7f + 0.7f * LcHash(S0, n, 64)) - Dn * (Ln * 0.2f + Rad * 0.4f), Dn, Ln * 1.2f + Rad * 0.4f, Ln * (0.12f + 0.06f * LcHash(S0, n, 65)), C0, C1, C2, S0 + 97u * uint32(n + 1));
				}
			}
			else if (Kd == TEXT("cap"))
			{
				// A glowing mushroom: a pale stem, its cap's skin dark and veined with the light, its gills burning under it.
				const float StemR = B * (0.13f + 0.05f * LcHash(S0, 1, 66));
				const float Tilt = 0.10f * (LcHash(S0, 2, 66) - 0.5f), Tilt2 = 0.10f * (LcHash(S0, 3, 66) - 0.5f);
				const FVector Up = FVector(Tilt, Tilt2, 1.f).GetSafeNormal();
				const int32 Sc = FMath::Clamp(8 + int32(B / 7.f), 9, 24), Ss = FMath::Clamp(6 + int32(StemR / 2.f), 6, 14);
				int32 First = Out.Soft.V.Num();
				LcLathe(Out.Soft, At - Up * 12.f, Up, A * 0.94f + 12.f, [StemR](float T) { return StemR * (T < 0.16f ? 1.75f - 4.f * T : T > 0.85f ? 1.f + (T - 0.85f) * 2.2f : 1.11f - 0.13f * T); }, 9, Ss, S0, A * 0.03f, 0.05f, FColor::White, FVector2D::ZeroVector, FVector2D::ZeroVector);
				LcTint(Out.Soft, First, 9, Ss, [&](float T) { return FWRToolMesh::Pack(FMath::Lerp(LcLin(92, 84, 70), LcLin(158, 166, 150), T), 0.02f + 0.16f * T * T); });
				const FVector Cap = At + Up * (A * 0.86f);
				const float CapH = B * (0.62f + 0.35f * LcHash(S0, 4, 66));
				First = Out.Soft.V.Num();
				LcLathe(Out.Soft, Cap, Up, CapH, [B](float T) { return T > 0.995f ? 0.f : B * FMath::Pow(1.f - T * T, 0.62f) * (T < 0.08f ? 0.96f + 0.5f * T : 1.f); }, 10, Sc, S0 + 5u, 0.f, 0.045f, FColor::White, FVector2D::ZeroVector, FVector2D::ZeroVector);
				LcTint(Out.Soft, First, 10, Sc, [&](float T) { return FWRToolMesh::Pack(FMath::Lerp(Theme.Glow * 0.5f, FMath::Lerp(LcLin(96, 60, 52), Theme.Glow * 0.4f, 0.45f), LcSm(0.f, 0.35f, T)), FMath::Lerp(0.6f, 0.1f, LcSm(0.f, 0.3f, T))); });
				First = Out.Soft.V.Num();
				LcLathe(Out.Soft, Cap + Up * (CapH * 0.02f), -Up, FMath::Max(3.f, B * 0.2f), [B, StemR](float T) { return FMath::Lerp(B * 0.955f, StemR * 1.02f, FMath::Pow(T, 0.8f)); }, 3, Sc, S0 + 6u, 0.f, 0.04f, FColor::White, FVector2D::ZeroVector, FVector2D::ZeroVector);
				LcTint(Out.Soft, First, 3, Sc, [&](float T) { return FWRToolMesh::Pack(FMath::Lerp(Theme.Glow, FLinearColor::White, 0.2f) * 0.8f, FMath::Lerp(0.95f, 0.55f, T)); });
			}
			else if (Kd == TEXT("worms"))
			{
				// Glow-worms: hundreds of silk threads hung from the roof, a bead of light at each one's end and along it.
				const int32 Many = FMath::Clamp(int32(A * A / 2600.f), 14, 70);
				for (int32 n = 0; n < Many; ++n)
				{
					const float Ang = 360.f * LcHash(S0, n, 67), Off = A * FMath::Sqrt(LcHash(S0, n, 68)), Ln = B * (0.35f + 0.65f * LcHash(S0, n, 69));
					FVector Top = At + FRotator(0.f, Ang, 0.f).Vector() * Off;
					// (up to the roof there)
					for (float Up = 0.f; Up < 260.f; Up += 20.f) if (LcAir(L, ThisCave, Top + Here + FVector(0.f, 0.f, Up)) >= 0.f) { Top.Z += Up; break; }
					if (LcAir(L, ThisCave, Top + Here - FVector(0.f, 0.f, 40.f)) >= 0.f) continue;
					LcLathe(Out.Soft, Top, -FVector::UpVector, Ln, [](float T) { return 0.55f - 0.25f * T; }, 2, 3, S0 + n, 3.f, 0.f, Glowing(0.5f, 0.3f, 0.35f), FVector2D::ZeroVector, FVector2D::ZeroVector);
					for (int32 b = 0; b < 3; ++b)
					{
						const FVector Bead = Top - FVector(0.f, 0.f, Ln * (b == 0 ? 1.f : LcHash(S0 + n, b, 74)));
						LcLathe(Out.Soft, Bead - FVector(0.f, 0.f, b == 0 ? 2.6f : 1.6f), FVector::UpVector, b == 0 ? 5.2f : 3.2f, [b](float T) { return (b == 0 ? 2.f : 1.2f) * FMath::Sin(PI * FMath::Clamp(T, 0.02f, 0.98f)); }, 3, 5, S0 + n, 0.f, 0.f, Glowing(0.9f, 0.35f, 1.f), FVector2D::ZeroVector, FVector2D::ZeroVector);
					}
				}
			}
	}
}

bool AWRLandCaves::PlaceInside(int32 CaveIndex, FInside& In)
{
	using namespace WRLookKit;
	using namespace WRLandCavesImpl;
	const FWRLandCave& Cave = Land->Caves[CaveIndex];
	FInsideWork& Work = *In.Work;
	const bool bDraw = GetNetMode() != NM_DedicatedServer;
	const FVector Here = GetActorLocation();
	USceneComponent* Holder = In.Holder.Get();
	if (!Holder)
	{
		Holder = NewObject<USceneComponent>(this);
		Holder->SetupAttachment(RootComponent);
		Holder->RegisterComponent();
		In.Holder = Holder;
	}
	const FLcTheme Theme = LcTheme(Cave.Biome);
	// (a cave a frame: its rocks; what it's built of; the grown rock; what glows; its lights and its water)
	const int32 Step = In.Step++;
	if (Step == 0 || Step == 1)
	{
		// The rocks (their collision on every machine) and the gravel (none: small enough to walk over): an instanced mesh a
		// rock of the set. A rock's bottom at its place, sunk a fifth, sized along its own axes.
		static const TCHAR* RockNames[] = { TEXT("01A"), TEXT("02A"), TEXT("05A"), TEXT("08A"), TEXT("09A"), TEXT("12A") };
		if (Step == 1 && !bDraw) return false;
		UMaterialInterface* Mat = FormationMaterial(Cave.Biome);
		TArray<FTransform> Sets[6];
		UStaticMesh* Mesh[6];
		for (int32 v = 0; v < 6; ++v) Mesh[v] = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/SimpleRocks/3D_Assets/Meshes/Rocks/SM_SimpleRock_%s.SM_SimpleRock_%s"), RockNames[v], RockNames[v]));
		for (int32 i = 0; i < Cave.Feats.Num(); ++i)
		{
			const FWRLandCaveFeat& F = Cave.Feats[i];
			const bool bBench = F.Kind == TEXT("bench"), bRock = bBench || F.Kind == TEXT("rock") || F.Kind == TEXT("rimrock");
			if (Step == 0 ? !bRock : F.Kind != TEXT("pebble")) continue;
			const int32 v = (i + 1 + (bBench ? 3 : 0)) % 6;
			if (!Mesh[v]) continue;
			// (a lava bench: the old flow's shelf along the wall, long and flat-topped)
			const FVector Size(F.A * 100.f, bBench ? 130.f : F.A * 85.f, F.B * 100.f);
			const FBox Bm = Mesh[v]->GetBoundingBox();
			const FVector S = Bm.GetSize(), Scale(Size.X / FMath::Max(1.f, float(S.X)), Size.Y / FMath::Max(1.f, float(S.Y)), Size.Z / FMath::Max(1.f, float(S.Z)));
			const FRotator Rot(0.f, F.Yaw, 0.f);
			Sets[v].Add(FTransform(Rot, Work.At[i] + Rot.RotateVector(FVector(-Bm.GetCenter().X * Scale.X, -Bm.GetCenter().Y * Scale.Y, -Bm.Min.Z * Scale.Z - Size.Z * (bRock ? 0.2f : 0.3f))), Scale));
		}
		for (int32 v = 0; v < 6; ++v)
		{
			if (Sets[v].Num() == 0) continue;
			UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(this);
			I->SetStaticMesh(Mesh[v]);
			I->SetupAttachment(Holder);
			if (Step == 0) { I->SetCollisionProfileName(TEXT("BlockAll")); I->SetCullDistances(0, 24000); }
			else { I->SetCollisionEnabled(ECollisionEnabled::NoCollision); I->SetCullDistances(0, 6000); }
			I->SetCanEverAffectNavigation(false);
			if (Mat) I->SetMaterial(0, Mat);
			I->RegisterComponent();
			I->AddInstances(Sets[v], false);
		}
		return false;
	}
	if (Step == 2)
	{
		TArray<FWRLookBlock> Blocks;
		FKit K(GetActorTransform(), Blocks);
		// A pillar you can't walk through (stalagmites, columns, frozen falls): a capsule, every machine.
		const auto Block = [this, Holder](const FVector& Base, float RadiusCm, float HeightCm)
		{
			if (RadiusCm < 20.f || HeightCm < 60.f) return;
			UCapsuleComponent* Cap = NewObject<UCapsuleComponent>(this);
			Cap->SetupAttachment(Holder);
			Cap->InitCapsuleSize(RadiusCm, FMath::Max(RadiusCm, HeightCm * 0.5f));
			Cap->SetRelativeLocation(Base + FVector(0.f, 0.f, HeightCm * 0.5f));
			Cap->SetCollisionProfileName(TEXT("BlockAll"));
			Cap->SetCanEverAffectNavigation(false);
			Cap->RegisterComponent();
		};
		const FLcNear ThisCave = { CaveIndex };
		const auto FloorAt = [&](const FVector& Local)
		{
			const FVector Wp = Local + Here;
			if (LcAir(Land, ThisCave, Wp + FVector(0.f, 0.f, 30.f)) >= 0.f) return Local;
			for (float Z = Wp.Z + 30.f; Z > Wp.Z - 120.f; Z -= 3.f) if (LcAir(Land, ThisCave, FVector(Wp.X, Wp.Y, Z)) >= 0.f) return FVector(Local.X, Local.Y, Z - Here.Z + 2.f);
			return Local;
		};
		const bool bIce = Cave.Biome == TEXT("tundra");
		const FSurf Foxfire = FSurf::Lit(FLinearColor(0.32f, 0.95f, 0.42f) * 0.35f, 1.4f), Cap = FSurf::Stone(FLinearColor(0.42f, 0.36f, 0.26f), 0.8f);
		const FSurf DeepIce = FSurf::Glass(FLinearColor(0.42f, 0.65f, 0.9f), 0.1f);
		const FSurf Sulfur = FSurf::Stone(FLinearColor(0.5f, 0.44f, 0.16f), 0.6f);
		const FSurf Bone = FSurf::Stone(FLinearColor(0.72f, 0.66f, 0.55f), 0.6f), Pool = FSurf::Glass(FLinearColor(0.5f, 0.72f, 0.88f), 0.04f);
		if (bDraw && Cave.Biome == TEXT("ocean") && Cave.Site == TEXT("saltkin_mine"))
		{
			// (slice 10) The Saltkin Mine's drift: timber sets (two posts and a cap) every 2.2 m in from its mouth, the cart
			// rails on their sleepers down the middle of the floor.
			const FVector M0 = Land->ToWorld(FVector2D(Cave.Mouth), Cave.Mouth.Z) - GetActorLocation();
			const FVector Dir(Cave.Dir.X, Cave.Dir.Y, 0.f), Side(-Cave.Dir.Y, Cave.Dir.X, 0.f);
			const FRotator Rd = Dir.Rotation();
			const FSurf Timber = FSurf::Wood(LcLin(92, 70, 48) * 0.55f), Rail = FSurf::Steel(LcLin(92, 54, 34) * 0.5f, 0.85f);
			FVector Prev = FloorAt(M0 + Dir * 150.f);
			for (int32 k = 0; k < 14; ++k)
			{
				const FVector F0 = FloorAt(M0 + Dir * (150.f + k * 220.f));
				if (LcAir(Land, ThisCave, F0 + GetActorLocation() + FVector(0.f, 0.f, 150.f)) >= 0.f) break;   // (out of the drift)
				for (int32 sd = -1; sd <= 1; sd += 2) K.Add(Timber, FVector(22.f, 22.f, 290.f), F0 + Side * (sd * 190.f) + FVector(0.f, 0.f, 140.f), Rd + FRotator(0.f, 0.f, sd * 4.f));
				K.Add(Timber, FVector(28.f, 430.f, 28.f), F0 + FVector(0.f, 0.f, 290.f), Rd);
				K.Add(Timber, FVector(26.f, 150.f, 12.f), F0 + FVector(0.f, 0.f, 5.f), Rd);
				if (k > 0) for (int32 sd = -1; sd <= 1; sd += 2) K.Rod(Rail, Prev + Side * (sd * 48.f) + FVector(0.f, 0.f, 14.f), F0 + Side * (sd * 48.f) + FVector(0.f, 0.f, 14.f), 5.f, true);
				Prev = F0;
			}
		}
		// A bone of the giants' (the Graveyard's and the Wasteland's: grey-white, no collision but the capsules).
		const auto GiantBone = [this, Holder](const TCHAR* Name, const FVector& P, const FQuat& Q, const FVector& Scale)
		{
			UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Art/Gen/%s.%s"), Name, Name));
			if (!Mesh) return;
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
			C->SetStaticMesh(Mesh);
			C->SetupAttachment(Holder);
			C->SetRelativeTransform(FTransform(Q, P, Scale));
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCanEverAffectNavigation(false);
			C->SetCullDistance(16000.f);
			C->RegisterComponent();
		};
		int32 Seed = 0;
		const uint32 CaveSeed = GetTypeHash(Cave.Id.ToString());
		for (int32 i = 0; i < Cave.Feats.Num(); ++i)
		{
			const FWRLandCaveFeat& F = Cave.Feats[i];
			++Seed;
			const FName Kd = F.Kind;
			const FVector At = Work.At[i];
			const float A = F.A * 100.f, B = F.B * 100.f;
			const uint32 S0 = uint32(Seed * 7919) + CaveSeed;
			if (const int32 Crusted = LcCrust(Cave, Kd, float((At + Here).Z)))   // (a dedicated server too: no pillar there that nobody sees)
			{
				if (Crusted == 1 && bDraw)
				{
					const bool bUnder = float((At + Here).Z) < WRTide::MeanZ() - 50.f;
					// (slice 10) Under the sea the reef's crusts grow where the dry caves hang their drips: encrusting coral and
					// sponge in lumps, orange, rose and ochre; in the Saltkin Mine (dry) halite, white cubes grown in clusters.
					const bool bSalt = !bUnder;
					// (look round 4: white glazed boxes, brighter than the lamplit rock even in shadow, read as sugar cubes: the
					// halite pale grey with a hint of pink, its albedo under the rock's lit value, rough, sunk half into the rock;
					// on the floor a low rubble of grey salt)
					if (bSalt && LcHash(S0, 1, 39) > 0.45f) continue;   // (fewer)
					const bool bRoof = Kd == TEXT("drip");
					const int32 Many = bSalt ? 2 + int32(LcHash(S0, 2, 40) * 3.f) : 3 + int32(LcHash(S0, 2, 40) * 5.f);
					const float Dn = bRoof ? -1.f : 1.f;
					for (int32 n = 0; n < Many; ++n)
					{
						const float Sz = bSalt ? (bRoof ? 8.f + 12.f * LcHash(S0, n, 41) : 14.f + 16.f * LcHash(S0, n, 41)) : 30.f + 60.f * LcHash(S0, n, 41);
						const FVector Pn = At + FRotator(0.f, 360.f * LcHash(S0, n, 42), 0.f).Vector() * (n == 0 ? 0.f : (bSalt ? 15.f + 40.f : 30.f + 90.f) * LcHash(S0, n, 43))
							+ FVector(0.f, 0.f, bSalt ? -Dn * Sz * 0.25f : Dn * Sz * 0.15f);
						const FLinearColor Hal = LcLin(122, 116, 116) * (0.85f + 0.3f * LcHash(S0, n, 47)) + LcLin(10, 2, 2);
						if (bSalt && bRoof) K.Add(FSurf::Stone(Hal, 0.88f), FVector(Sz), Pn, FRotator(30.f * LcHash(S0, n, 44), 90.f * LcHash(S0, n, 45), 20.f * LcHash(S0, n, 46)));
						else if (bSalt) K.Add(FSurf::Rock(LcLin(104, 100, 96) * (0.85f + 0.3f * LcHash(S0, n, 48)), 0.92f), FVector(Sz * 1.4f, Sz * 1.1f, Sz * 0.45f), Pn - FVector(0.f, 0.f, Sz * 0.12f), FRotator(0.f, 360.f * LcHash(S0, n, 45), 6.f * LcHash(S0, n, 46)), EWRLookMesh::Sphere);
						else
						{
							static const FLinearColor Crust[4] = { FLinearColor(0.42f, 0.16f, 0.07f), FLinearColor(0.5f, 0.28f, 0.3f), FLinearColor(0.42f, 0.34f, 0.14f), FLinearColor(0.2f, 0.26f, 0.2f) };
							K.Add(FSurf::Rock(Crust[(S0 + n) % 4], 0.85f), FVector(Sz, Sz * (0.7f + 0.3f * LcHash(S0, n, 47)), Sz * 0.32f), Pn, FRotator(0.f, 360.f * LcHash(S0, n, 48), 0.f), EWRLookMesh::Sphere);
						}
					}
				}
				continue;
			}
			if (Kd == TEXT("foxfire") && bDraw)
			{
				// Foxfire: honey fungus glowing on a rotten root lying on the floor: the log, and a scatter of small caps
				// along it lit their faint green.
				const FRotator R(0.f, F.Yaw, 0.f);
				K.Rod(Cap, At + R.Vector() * -A * 0.6f + FVector(0.f, 0.f, 8.f), At + R.Vector() * A * 0.6f + FVector(0.f, 0.f, 12.f), 9.f);
				for (int32 k = 0; k < 14; ++k)
				{
					const float Al = (LcHash(S0, k, 30) - 0.5f) * A * 1.2f, Ac = (LcHash(S0, k, 31) - 0.5f) * 50.f, Sz = 3.f + 4.f * LcHash(S0, k, 32);
					K.Add(Foxfire, FVector(Sz, Sz, Sz * 0.45f), At + R.RotateVector(FVector(Al, Ac, 14.f + 6.f * LcHash(S0, k, 33))), R, EWRLookMesh::Cylinder);
				}
			}
			else if (Kd == TEXT("mite") || Kd == TEXT("icemite")) Block(At, B * 0.8f, A);
			else if (Kd == TEXT("column") || Kd == TEXT("icecolumn")) Block(At, B, A);
			else if (Kd == TEXT("icefall")) Block(At, B * 0.9f, A);
			else if (Kd == TEXT("crystal") && A > 120.f)
			{
				const FVector Lean = FRotator(0.f, F.Yaw, 0.f).Vector();
				Block(At + Lean * (A * F.B * 0.25f), A * 0.16f, A * (1.f - F.B) * 0.8f);
			}
			else if (Kd == TEXT("cap") && A > 130.f) Block(At, FMath::Max(20.f, B * 0.17f), A);
			else if (Kd == TEXT("sulfur") && bDraw)
			{
				// A sulfur crust (the floor's, ComputeCube) and on it a scatter of small pale-yellow needles round the vent.
				// (Four fat cones of it read as candy corn.)
				for (int32 k = 0; k < 9; ++k)
				{
					const float Ang = 360.f * LcHash(S0, k, 20), Off = A * 0.5f * FMath::Sqrt(LcHash(S0, k, 21));
					const FVector O = FRotator(0.f, Ang, 0.f).Vector() * Off;
					const float Len = A * (0.1f + 0.15f * LcHash(S0, k, 22));
					K.Spike(Sulfur, At + O - FVector(0.f, 0.f, 2.f), FRotator(55.f + 30.f * LcHash(S0, k, 23), 360.f * LcHash(S0, k, 24), 0.f).Vector(), Len * 0.22f, Len);
				}
			}
			else if (Kd == TEXT("fern") && bDraw)
			{
				// Ferns where a skylight's light falls on its debris cone (the forest's, Megascans: none if the pack isn't in).
				static const TCHAR* Ferns[] = { TEXT("/Game/Megascans/3D_Plants/Fern/SM_Fern_01.SM_Fern_01"), TEXT("/Game/Megascans/3D_Plants/Fern/SM_Fern_03.SM_Fern_03"),
					TEXT("/Game/Megascans/3D_Plants/Fern/SM_Fern_05.SM_Fern_05") };
				if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, Ferns[Seed % 3]))
				{
					UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
					C->SetStaticMesh(Mesh);
					C->SetupAttachment(Holder);   // (taken down with the rest when you leave)
					C->SetRelativeLocation(At - FVector(0.f, 0.f, 4.f));
					C->SetRelativeRotation(FRotator(0.f, F.Yaw, 0.f));
					C->SetRelativeScale3D(FVector(F.A));
					C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					C->SetCanEverAffectNavigation(false);
					C->RegisterComponent();
				}
			}
			else if (Kd == TEXT("pool") && bDraw)
			{
				K.Add(Pool, FVector(A * 2.f, A * 1.7f, 5.f), At, FRotator(0.f, float(Seed * 29 % 360), 0.f), EWRLookMesh::Cylinder);
			}
			else if (Kd == TEXT("bones") && bDraw)
			{
				// A great beast's bones where it lay down (A its length): the skull, the ribs still standing in two rows along the
				// spine, a few long bones pulled about.
				const FRotator R(0.f, F.Yaw, 0.f);
				const FVector Fwd = R.Vector(), Side = FRotator(0.f, F.Yaw + 90.f, 0.f).Vector();
				const float Sk = A / 600.f;
				const auto On = [&](float X, float Y) { return FloorAt(At + Fwd * (X * A) + Side * (Y * A)); };
				GiantBone(TEXT("SM_GiantSkull_A"), On(0.5f, 0.05f) + FVector(0.f, 0.f, 6.f), FRotator(0.f, F.Yaw + 14.f, 9.f).Quaternion(), FVector(0.5f * Sk));
				static const TCHAR* RibName[3] = { TEXT("SM_GiantRib_A"), TEXT("SM_GiantRib_B"), TEXT("SM_GiantRib_C") };
				for (int32 k = 0; k < 6; ++k) for (int32 sd = -1; sd <= 1; sd += 2)
				{
					if (LcHash(S0, k * 2 + (sd > 0), 80) < 0.18f) continue;   // (some fallen and gone)
					const float X = 0.24f - 0.12f * k, Big = (1.f - 0.09f * FMath::Abs(k - 2)) * Sk;
					GiantBone(RibName[(k + (sd > 0)) % 3], On(X, 0.13f * sd) - FVector(0.f, 0.f, 18.f * Sk), (FRotator(0.f, F.Yaw + (sd > 0 ? 180.f : 0.f), 0.f).Quaternion() * FRotator(8.f * (LcHash(S0, k, 81) - 0.5f), 10.f * (LcHash(S0, k, 82) - 0.5f), 10.f * (LcHash(S0, k, 83) - 0.5f)).Quaternion()), FVector(0.24f * Big));
				}
				for (int32 k = 0; k < 4; ++k)
				{
					const FVector P0 = On(-0.45f + 0.28f * k + 0.1f * LcHash(S0, k, 84), (k & 1 ? 0.3f : -0.28f) + 0.1f * LcHash(S0, k, 85));
					GiantBone(TEXT("SM_GiantLongBone_A"), P0 + FVector(0.f, 0.f, 9.f), FRotator(3.f, 360.f * LcHash(S0, k, 86), 360.f * LcHash(S0, k, 87)).Quaternion(), FVector(A * (0.2f + 0.12f * LcHash(S0, k, 88)) / 1500.f, 0.22f * Sk, 0.22f * Sk));
				}
			}
			else if (Kd == TEXT("trapped") && Cave.bCavern && !bDraw) Block(FloorAt(At) - FRotator(0.f, F.Yaw, 0.f).Vector() * 60.f, 160.f, 330.f);
			else if (Kd == TEXT("trapped") && bDraw)
			{
				// A wall of clear ice with something old in it: a great tusk and ribs half out of the ice.
				const FRotator R(0.f, F.Yaw, 0.f);
				const FVector Fwd = R.Vector(), Side = FVector::CrossProduct(FVector::UpVector, Fwd);
				if (Cave.bCavern)
				{
					// (a cavern's: its ice a grown mass, GrowInside; a real beast's ribs and tusks breaking out of its face)
					const FVector F0 = FloorAt(At);
					Block(F0 - Fwd * 60.f, 160.f, 330.f);
					GiantBone(TEXT("SM_GiantSkull_A"), F0 + Fwd * 118.f + Side * -46.f + FVector(0.f, 0.f, 96.f), FRotator(-14.f, F.Yaw - 18.f, 24.f).Quaternion(), FVector(0.42f));
					static const TCHAR* Ribs[3] = { TEXT("SM_GiantRib_A"), TEXT("SM_GiantRib_B"), TEXT("SM_GiantRib_C") };
					for (int32 r = 0; r < 4; ++r) GiantBone(Ribs[r % 3], F0 + Fwd * (96.f - 8.f * r) + Side * (42.f + 34.f * r) + FVector(0.f, 0.f, 6.f), FRotator(0.f, F.Yaw + 78.f + 9.f * r, 7.f * (r - 1.5f)).Quaternion(), FVector(0.5f - 0.04f * r));
					continue;
				}
				K.Add(DeepIce, FVector(90.f, 420.f, 300.f), At + FVector(0.f, 0.f, 150.f), R);
				K.Rod(Bone, At + Fwd * 20.f + Side * -120.f + FVector(0.f, 0.f, 60.f), At + Fwd * 110.f + Side * 40.f + FVector(0.f, 0.f, 150.f), 22.f);
				K.Rod(Bone, At + Fwd * 110.f + Side * 40.f + FVector(0.f, 0.f, 150.f), At + Fwd * 150.f + Side * 120.f + FVector(0.f, 0.f, 120.f), 16.f);
				for (int32 r = 0; r < 4; ++r) K.Rod(Bone, At + Fwd * 10.f + Side * (60.f + 30.f * r) + FVector(0.f, 0.f, 40.f), At + Fwd * 70.f + Side * (60.f + 30.f * r) + FVector(0.f, 0.f, 120.f + 15.f * r), 8.f);
			}
		}
		if (bDraw)
		{
			for (const FWRLandCaveLight& Lt : Cave.Lights)
			{
				if (Cave.Biome != TEXT("ocean") || Cave.Site != TEXT("saltkin_mine") || Lt.bDay) continue;
				// (look round 3) The Saltkin Mine's lights are its miners' lamps: a whale-oil lantern for each, hung on a short
				// chain from the roof where the roof is near, else from an arm on a post stood on the floor; a warm glow in
				// its horn panes.
				{
					const FVector Lw = Land->ToWorld(FVector2D(Lt.At), Lt.At.Z), L0 = Lw - GetActorLocation() - FVector(0.f, 0.f, 25.f);
					const FSurf Iron = FSurf::Steel(LcLin(46, 42, 38) * 0.55f, 0.7f), Pane = FSurf::Lit(LcLin(255, 196, 120), 3.f), Wood = FSurf::Wood(LcLin(92, 70, 48) * 0.55f);
					K.Add(Iron, FVector(26.f, 26.f, 4.f), L0 + FVector(0.f, 0.f, 22.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
					K.Add(Iron, FVector(26.f, 26.f, 4.f), L0 - FVector(0.f, 0.f, 18.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
					K.Add(Iron, FVector(14.f, 14.f, 10.f), L0 + FVector(0.f, 0.f, 29.f), FRotator::ZeroRotator, EWRLookMesh::Cone);
					for (int32 b = 0; b < 4; ++b) K.Add(Iron, FVector(2.5f, 2.5f, 40.f), L0 + FRotator(0.f, 45.f + 90.f * b, 0.f).Vector() * 11.f + FVector(0.f, 0.f, 2.f));
					K.Add(Pane, FVector(18.f, 18.f, 34.f), L0 + FVector(0.f, 0.f, 2.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
					// The salt crusting the walls round it (white, in drifts and runs, read in its light), halite grown in clusters.
					const uint32 Ls = uint32(int32(Lt.At.X * 13.f) * 131 + int32(Lt.At.Y * 7.f));
					for (int32 Dw = 0; Dw < 5; ++Dw)
					{
						const float Ang = 36.f * Dw + 20.f * LcHash(Ls + uint32(Dw), 3, 91), Zo = -180.f + 300.f * LcHash(Ls + uint32(Dw), 5, 92);
						const FVector SDir = FRotator(0.f, Ang, 0.f).Vector();
						FVector SWall = FVector::ZeroVector;
						for (float SOut = 60.f; SOut <= 700.f; SOut += 30.f) if (LcAir(Land, ThisCave, Lw + SDir * SOut + FVector(0.f, 0.f, Zo)) >= 0.f)
						{
							// (the rock's face between the last step in the air and this one, found closer: the crusts on it, not standing off)
							float InR = SOut - 30.f, Rk = SOut;
							for (int32 It = 0; It < 4; ++It) { const float Mid = (InR + Rk) * 0.5f; if (LcAir(Land, ThisCave, Lw + SDir * Mid + FVector(0.f, 0.f, Zo)) >= 0.f) Rk = Mid; else InR = Mid; }
							SWall = Lw + SDir * (Rk + 4.f) + FVector(0.f, 0.f, Zo);
							break;
						}
						if (SWall.IsZero()) continue;
						const FVector SaltAt = SWall - GetActorLocation();
						const FVector SSide(-SDir.Y, SDir.X, 0.f);
						const int32 Nb = 5 + int32(5.f * LcHash(Ls + uint32(Dw), 7, 93));
						for (int32 b = 0; b < Nb; ++b)
						{
							// (halite: small cubes crowded in a crust, a few bigger crystals among them)
							const float Sz = (b % 5 == 0 ? 9.f : 3.5f) + (b % 5 == 0 ? 6.f : 4.f) * LcHash(Ls + uint32(Dw), b, 94);
							const FVector Bp = SaltAt + SSide * (60.f * (LcHash(Ls + uint32(Dw), b, 95) - 0.5f)) + FVector(0.f, 0.f, 50.f * (LcHash(Ls + uint32(Dw), b, 96) - 0.5f));
							K.Add(FSurf::Stone(LcLin(118, 112, 112) * (0.85f + 0.3f * LcHash(Ls + uint32(Dw), b, 90)) + LcLin(10, 2, 2), 0.88f), FVector(Sz), Bp + SDir * (Sz * 0.1f), FRotator(40.f * LcHash(Ls + uint32(Dw), b, 97), 360.f * LcHash(Ls + uint32(Dw), b, 98), 30.f * LcHash(Ls + uint32(Dw), b, 99)));
						}
					}
					float Roof = -1.f;
					for (float Up = 40.f; Up <= 360.f; Up += 20.f) if (LcAir(Land, ThisCave, Lw + FVector(0.f, 0.f, Up - 25.f)) >= 0.f) { Roof = Up - 25.f; break; }
					if (Roof > 0.f)
					{
						K.Rod(Iron, L0 + FVector(0.f, 0.f, 34.f), L0 + FVector(0.f, 0.f, Roof + 10.f), 2.f);
						K.Add(Iron, FVector(16.f, 16.f, 3.f), L0 + FVector(0.f, 0.f, Roof - 2.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
					}
					else
					{
						const FVector Fp = FloorAt(L0 + FVector(70.f, 0.f, 0.f));
						K.Add(Wood, FVector(16.f, 16.f, L0.Z + 60.f - Fp.Z), FVector(Fp.X, Fp.Y, (Fp.Z + L0.Z + 60.f) * 0.5f));
						K.Add(Wood, FVector(84.f, 10.f, 10.f), FVector((Fp.X + L0.X) * 0.5f, L0.Y, L0.Z + 55.f));
						K.Rod(Iron, L0 + FVector(0.f, 0.f, 34.f), L0 + FVector(0.f, 0.f, 50.f), 2.f);
					}
				}
			}

			FWRBuildLook::Spawn(this, Holder, Blocks, FLinearColor(0.3f, 0.25f, 0.2f), false);
		}
		return false;
	}
	if (Step == 3 || Step == 4)
	{
		if (!bDraw) return false;
		const auto Make = [this, Holder](const FLcGrown& M, UMaterialInterface* Mat, bool bRock, float Cull)
		{
			const bool bShadow = bRock;
			if (M.T.Num() == 0) return;
			UProceduralMeshComponent* P = NewObject<UProceduralMeshComponent>(this);
			P->SetupAttachment(Holder);
			P->SetCollisionEnabled(ECollisionEnabled::NoCollision);   // (the pillars' capsules stop you)
			P->SetCanEverAffectNavigation(false);
			P->SetCastShadow(bShadow);
			P->SetCullDistance(Cull);
			// (what glows is lit by itself alone, M_CaveGlow: a lamp stands in every cluster and burnt it white)
			if (!bRock) P->SetLightingChannels(false, false, true);
			P->CreateMeshSection(0, M.V, M.T, M.N, M.UV0, M.UV1, M.UV2, M.UV0, M.C, TArray<FProcMeshTangent>(), false);
			if (Mat) P->SetMaterial(0, Mat);
			P->RegisterComponent();
		};
		if (Step == 3) { Make(Work.Rock, WallMaterial(Cave.Biome), true, WRTune(TEXT("landCaves.cullDistance"), 60000.f)); return false; }
		Make(Work.Glow, GlowMaterial(Cave.Biome, true), false, 30000.f);
		Make(Work.Soft, GlowMaterial(Cave.Biome, false), false, 30000.f);
		return false;
	}
	// ---- the lights and the water
	if (bDraw)
	{
		const float Far = WRTune(TEXT("landCaves.lightReach"), 14000.f);
		for (const FWRLandCaveLight& Lt : Cave.Lights)
		{
			UPointLightComponent* P = NewObject<UPointLightComponent>(this);
			P->SetupAttachment(Holder);
			P->SetRelativeLocation(Land->ToWorld(FVector2D(Lt.At), Lt.At.Z) - Here);
			P->SetLightColor(Lt.Color);
			P->SetIntensity(Lt.Intensity);
			P->SetAttenuationRadius(Lt.Radius * 100.f);
			P->SetCastShadows(false);
			if (!Lt.bDay) { P->MaxDrawDistance = Far; P->MaxDistanceFadeRange = Far * 0.2f; }
			// (No glow in a skylit chamber's dust: lit by these, the dust stood round each as a bright ball of fog. The
			// embers' a faint haze.)
			if (Cave.bCavern && !Lt.bDay)
			{
				// (a cavern's lamps fall off evenly over their reach, as bright at a fifth of it as an inverse-square one and
				// no brighter nearer: that burnt the rock beside each to white and left the hall between them black)
				const float R0 = FMath::Max(100.f, Lt.Radius * 100.f);
				P->SetUseInverseSquaredFalloff(false);
				P->SetLightFalloffExponent(3.f);
				P->SetIntensity(Lt.Intensity * 16.f / FMath::Square(R0 * 0.2f) / 0.885f * WRTune(TEXT("landCaves.cavernLight"), 0.8f) * (Lt.Radius > 24.f ? WRTune(TEXT("landCaves.fillLight"), 2.2f) : 1.f));
				P->SetSpecularScale(0.35f);
			}
			P->SetVolumetricScatteringIntensity(Lt.bDay ? 0.f : WRTune(TEXT("landCaves.lightHaze"), 0.12f));
			P->RegisterComponent();
			if (Lt.bDay) { DayLights.Add(P); DayLightFull.Add(Lt.Intensity); }
		}
		// Round each of a cavern's halls four soft lamps with no source to be seen: the light its rock throws back, which
		// nothing here works out (a runtime mesh is no part of Lumen's scene). Without them every spire and boulder was
		// black on the side away from the crystals, a cut-out against the lit floor.
		if (Cave.bCavern) for (const FWRLandCaveShape& S : Cave.Shapes)
		{
			if (S.Kind != 1) continue;
			const float Ya = FMath::DegreesToRadians(S.Yaw), Reach = float(FMath::Max(S.R.X, S.R.Y));
			for (int32 k = 0; k < 4; ++k)
			{
				const float T = PI * (0.25f + 0.5f * k), U = FMath::Cos(T) * S.R.X * 0.7f, V = FMath::Sin(T) * S.R.Y * 0.7f;
				const FVector M(S.C.X + U * FMath::Cos(Ya) - V * FMath::Sin(Ya), S.C.Y + U * FMath::Sin(Ya) + V * FMath::Cos(Ya), S.C.Z + S.H * 0.58f);
				UPointLightComponent* P = NewObject<UPointLightComponent>(this);
				P->SetupAttachment(Holder);
				P->SetRelativeLocation(Land->ToWorld(FVector2D(M), M.Z) - Here);
				P->SetLightColor(FMath::Lerp(Theme.Glow, FLinearColor::White, 0.45f));
				P->SetUseInverseSquaredFalloff(false);
				P->SetLightFalloffExponent(2.f);
				P->SetIntensity(WRTune(TEXT("landCaves.bounceLight"), 0.14f));
				P->SetAttenuationRadius(Reach * 135.f);
				P->SetCastShadows(false);
				P->SetSpecularScale(0.f);
				P->SetVolumetricScatteringIntensity(0.f);
				P->MaxDrawDistance = Far;
				P->MaxDistanceFadeRange = Far * 0.2f;
				P->RegisterComponent();
			}
		}
		// (look round 2) The sea standing in an Ocean cave: still water at the sea's line over every hall, passage and
		// shaft whose floor lies under it and whose roof over it, the round island's calm lake water (the Graveyard's
		// ponds' look); it rides the tide (Tick).
		UMaterialInterface* Still = Cave.Biome == TEXT("ocean") ? WRGraveLook::MapStillWater(this) : nullptr;
		if (UMaterialInstanceDynamic* Calm = Cast<UMaterialInstanceDynamic>(Still))
			{
				// (look round 3: the lake's ripples drew chrome waves in a still pool: the ripples and their normals down)
				static const TPair<const TCHAR*, float> Still3[] = { { TEXT("Wave Speed"), 0.05f }, { TEXT("Wave Height"), 0.f }, { TEXT("Wave Normal Speed"), 0.3f }, { TEXT("Roughness"), 0.5f }, { TEXT("Specular"), 0.03f }, { TEXT("Emissive"), 0.f }, { TEXT("FakeSpec_Intensity"), 0.f }, { TEXT("CubeMap_Intensity"), 0.f } };   // (its own glow and painted highlights shone white round the walls in the dark)
				// (its shallows' light colour glowed white where the water met the walls: the deep colour throughout)
				Calm->SetVectorParameterValue(TEXT("Water_Colour_Light"), FLinearColor(0.02f, 0.09f, 0.1f, 1.f));
				Calm->SetVectorParameterValue(TEXT("Water_Colour_Dark"), FLinearColor(0.0f, 0.06f, 0.07f, 1.f));
				for (const TPair<const TCHAR*, float>& Sp : Still3) Calm->SetScalarParameterValue(Sp.Key, Sp.Value);
				Calm->SetVectorParameterValue(TEXT("Normal_Intensity"), FLinearColor(0.f, 0.f, 1.f, 1.f));   // (its "Ripples" are their tiling: turned down they made the waves longer, the chrome worse; the normals flat)
			}
		if (Still)
		{
			const float SeaM = (WRTide::MeanZ() - float(Land->Origin.Z)) / 100.f;
			const FVector Base = GetActorLocation();
			TArray<FVector> V;
			TArray<int32> Tr;
			TArray<FVector> Nm;
			TArray<FVector2D> Uv;
			const auto Pt = [&](const FVector2D& Map) { const FVector W = Land->ToWorld(Map, SeaM) - Base; V.Add(W); Nm.Add(FVector::UpVector); Uv.Add(FVector2D(W.X, W.Y) / 400.f); return V.Num() - 1; };
			// (a triangle drawn from above whatever way the land's turn and mirror leave it: Unreal draws the side its
			// (B - A) x (C - A) points away from)
			const auto Tri = [&](int32 A, int32 Bi, int32 Ci) { if (FVector::CrossProduct(V[Bi] - V[A], V[Ci] - V[A]).Z > 0.f) Swap(Bi, Ci); Tr.Append({ A, Bi, Ci }); };
			const auto Ellipse = [&](const FVector& Cm, float Ra, float Rb, float YawDeg)
			{
				const int32 Mid = Pt(FVector2D(Cm));
				const int32 N = 40, First = V.Num();
				const float Ya = FMath::DegreesToRadians(YawDeg);
				for (int32 s = 0; s < N; ++s)
				{
					const float A = 2.f * PI * s / N, X = FMath::Cos(A) * Ra, Y = FMath::Sin(A) * Rb;
					Pt(FVector2D(Cm.X + X * FMath::Cos(Ya) - Y * FMath::Sin(Ya), Cm.Y + X * FMath::Sin(Ya) + Y * FMath::Cos(Ya)));
				}
				for (int32 s = 0; s < N; ++s) Tri(Mid, First + s, First + (s + 1) % N);
			};
			FVector At = FVector::ZeroVector;
			for (const FWRLandCaveShape& Sh : Cave.Shapes)
			{
				if (Sh.Kind == 1 && Sh.C.Z < SeaM - 0.2f && Sh.C.Z + Sh.H > SeaM + 0.1f)
				{
					// (the hall an ellipsoid from its floor: its round at the sea's height, a little into the walls)
					const float T = (SeaM - float(Sh.C.Z)) / FMath::Max(0.1f, Sh.H), Sc = FMath::Sqrt(FMath::Max(0.05f, 1.f - T * T)) * 1.04f;
					Ellipse(Sh.C, Sh.R.X * Sc, Sh.R.Y * Sc, Sh.Yaw);
					At = Land->ToWorld(FVector2D(Sh.C), SeaM);
				}
				else if (Sh.Kind == 2 && Sh.Z0 < SeaM - 0.2f && Sh.Z1 > SeaM + 0.1f) Ellipse(Sh.C, Sh.R.X * 1.03f, Sh.R.X * 1.03f, 0.f);
				else if (Sh.Kind == 0)
				{
					for (int32 i = 1; i < Sh.P.Num(); ++i)
					{
						const FVector4f& P0 = Sh.P[i - 1];
						const FVector4f& P1 = Sh.P[i];
						const float H0 = Sh.PH.IsValidIndex(i - 1) ? Sh.PH[i - 1] : 4.f, H1 = Sh.PH.IsValidIndex(i) ? Sh.PH[i] : 4.f;
						if (!(P0.Z < SeaM - 0.2f && P1.Z < SeaM - 0.2f && P0.Z + H0 > SeaM + 0.1f && P1.Z + H1 > SeaM + 0.1f)) continue;
						// (look round 4: the way in's first leg runs out past the mouth, and its still water lay out over the
						// open sea as a dark flat plate: only under the land's cover, a metre over the sea's line)
						const auto Covered = [&](const FVector4f& Q) { const FVector Wq = Land->ToWorld(FVector2D(Q.X, Q.Y), Q.Z); return LcGroundZ(Land, Wq.X, Wq.Y) > WRTide::MeanZ() + 100.f; };
						if (!Covered(P0) || !Covered(P1)) continue;
						const FVector2D D = FVector2D(P1.X - P0.X, P1.Y - P0.Y).GetSafeNormal(), S(-D.Y, D.X);
						const FVector2D A0(P0.X, P0.Y), A1(P1.X, P1.Y);
						const int32 Q0 = Pt(A0 - S * P0.W * 1.05f - D * P0.W), Q1 = Pt(A0 + S * P0.W * 1.05f - D * P0.W), Q2 = Pt(A1 + S * P1.W * 1.05f + D * P1.W), Q3 = Pt(A1 - S * P1.W * 1.05f + D * P1.W);
						Tri(Q0, Q1, Q2);
						Tri(Q0, Q2, Q3);
					}
				}
			}
			if (Tr.Num())
			{
				UProceduralMeshComponent* Wm = NewObject<UProceduralMeshComponent>(this);
				Wm->SetupAttachment(Holder);
				Wm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Wm->SetCanEverAffectNavigation(false);
				Wm->SetCastShadow(false);
				Wm->RegisterComponent();
				Wm->CreateMeshSection(0, V, Tr, Nm, Uv, TArray<FColor>(), TArray<FProcMeshTangent>(), false);
				Wm->SetMaterial(0, Still);
				WRLandCavesImpl::LcSeaWaters().FindOrAdd(this).Add({ Wm, At.IsZero() ? Land->ToWorld(FVector2D(Cave.Mouth), SeaM) : At });
			}
		}
	}
	for (const FWRLandCaveFeat& F : Cave.Feats) if (F.Kind == TEXT("lake")) PlaceLake(Cave, F, Holder, In);
	return true;
}

void AWRLandCaves::PlaceLake(const FWRLandCave& Cave, const FWRLandCaveFeat& F, USceneComponent* Holder, FInside& In)
{
	using namespace WRLandCavesImpl;
	const FName What = LcTheme(Cave.Biome).Lake;
	const FVector Here = GetActorLocation(), Mid = Land->ToWorld(FVector2D(F.At), F.At.Z);
	const float Ra = F.A * 100.f, Rb = F.B * 100.f;
	const FVector AX = (Land->ToWorld(FVector2D(F.At) + FVector2D(FMath::Cos(FMath::DegreesToRadians(F.Yaw)), FMath::Sin(FMath::DegreesToRadians(F.Yaw))), F.At.Z) - Mid).GetSafeNormal();
	const FVector AY = FVector::CrossProduct(FVector::UpVector, AX);
	const float YawW = float(AX.Rotation().Yaw);
	const bool bLava = What == TEXT("lava"), bIce = What == TEXT("ice");
	if (GetNetMode() != NM_DedicatedServer || bIce)
	{
		// Its surface: rings out to a hand past its shore (the rock comes up through it there, as ragged as the floor).
		TArray<FVector> V, N;
		TArray<int32> T;
		TArray<FVector2D> UV, U1, U2;
		TArray<FLinearColor> C;
		TArray<FProcMeshTangent> Tan;
		const int32 Rings = 14, Sides = 56;
		for (int32 r = 0; r <= Rings; ++r) for (int32 k = 0; k < Sides; ++k)
		{
			const float Q = float(r) / Rings, An = 2.f * PI * k / Sides, Rr = Q * 1.1f;
			const FVector P = Mid - Here + AX * (FMath::Cos(An) * Ra * Rr) + AY * (FMath::Sin(An) * Rb * Rr);
			V.Add(P);
			N.Add(FVector::UpVector);
			UV.Add(bLava ? FVector2D(P.X / 600.f, P.Y / 600.f) : FVector2D(P.X, P.Y) / 400.f);
			U1.Add(bIce ? FVector2D(1.f, 0.f) : FVector2D::ZeroVector);
			U2.Add(bIce ? FVector2D(0.55f, 1.f) : FVector2D::ZeroVector);
			// (lava: molten in the middle and in wandering leads, a crust thickening to its shore)
			const float Raft = LcSm(-0.2f, 0.35f, LcN3(FVector(P.X / 260.f, P.Y / 260.f, 3.f)));
			C.Add(bLava ? FLinearColor((1.f - 0.55f * LcSm(0.45f, 1.f, Q)) * FMath::Lerp(0.5f, 1.f, Raft), r == Rings ? 0.4f : 1.f, 0.f, 1.f) : FLinearColor(FWRToolMesh::Pack(FLinearColor(0.42f, 0.56f, 0.68f), 0.08f)));
			Tan.Add(FProcMeshTangent(FVector::ForwardVector, false));
		}
		const auto Tri = [&](int32 A, int32 B, int32 D) { const double Z = FVector::CrossProduct(V[B] - V[A], V[D] - V[A]).Z; if (FMath::Abs(Z) < 0.01) return; if (Z > 0.0) Swap(B, D); T.Append({ A, B, D }); };
		for (int32 r = 0; r < Rings; ++r) for (int32 k = 0; k < Sides; ++k)
		{
			const int32 A = r * Sides + k, B = r * Sides + (k + 1) % Sides;
			Tri(A, A + Sides, B + Sides);
			Tri(A, B + Sides, B);
		}
		UProceduralMeshComponent* P = NewObject<UProceduralMeshComponent>(this);
		P->SetupAttachment(Holder);
		P->SetCanEverAffectNavigation(false);
		P->SetCastShadow(false);
		P->SetCullDistance(30000.f);
		if (bIce) { P->SetCollisionProfileName(TEXT("BlockAll")); P->SetCollisionObjectType(ECC_WorldStatic); }
		else P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->RegisterComponent();
		if (bIce)
		{
			TArray<FColor> Cc;
			for (int32 i = 0; i < V.Num(); ++i) Cc.Add(FWRToolMesh::Pack(FLinearColor(0.42f, 0.56f, 0.68f), 0.08f));
			P->CreateMeshSection(0, V, T, N, UV, U1, U2, UV, Cc, Tan, true);
			P->SetMaterial(0, WallMaterial(TEXT("tundra")));
		}
		else
		{
			P->CreateMeshSection_LinearColor(0, V, T, N, UV, C, Tan, false);
			UMaterialInterface* Mat = nullptr;
			if (bLava)
			{
				if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Lava.M_Lava")))
				{
					UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, this);
					M->SetScalarParameterValue(TEXT("Glow"), WRTune(TEXT("landCaves.lakeLavaGlow"), 3.f));
					Mat = M;
				}
			}
			else
			{
				Mat = WRGraveLook::MapStillWater(this);
				if (UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(Mat))
				{
					// (still and deep, as the Ocean's caves': no glow of its own, no painted highlights, its ripples flat)
					static const TPair<const TCHAR*, float> Still[] = { { TEXT("Wave Speed"), 0.05f }, { TEXT("Wave Height"), 0.f }, { TEXT("Wave Normal Speed"), 0.3f }, { TEXT("Roughness"), 0.12f }, { TEXT("Specular"), 0.3f }, { TEXT("Emissive"), 0.f }, { TEXT("FakeSpec_Intensity"), 0.f }, { TEXT("CubeMap_Intensity"), 0.f } };
					for (const TPair<const TCHAR*, float>& Sp : Still) M->SetScalarParameterValue(Sp.Key, Sp.Value);
					const bool bDark = What == TEXT("dark");
					M->SetVectorParameterValue(TEXT("Water_Colour_Light"), bDark ? FLinearColor(0.03f, 0.015f, 0.05f, 1.f) : FLinearColor(0.02f, 0.10f, 0.10f, 1.f));
					M->SetVectorParameterValue(TEXT("Water_Colour_Dark"), bDark ? FLinearColor(0.008f, 0.004f, 0.016f, 1.f) : FLinearColor(0.f, 0.045f, 0.05f, 1.f));
					M->SetVectorParameterValue(TEXT("Normal_Intensity"), FLinearColor(0.f, 0.f, 1.f, 1.f));
				}
			}
			P->SetMaterial(0, Mat ? Mat : FWRToolMesh::Material());
		}
	}
	FActorSpawnParameters Sp;
	Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (bLava)
	{
		// It burns whoever stands in it (server). Its bed is sunk well under its surface: only feet near it, not the bridge's.
		if (!HasAuthority()) return;
		if (AWRHazard* H = AWRHazard::Spawn(GetWorld(), nullptr, Mid, Ra, 0.f, WRTune(TEXT("landCaves.lakeLavaDps"), 30.f), TEXT("lava"), false))
		{
			H->Across = FMath::Clamp(Rb / FMath::Max(1.f, Ra), 0.05f, 1.f);
			H->SetActorRotation(FRotator(0.f, YawW, 0.f));
			H->UpReach = 40.f;
			In.Actors.Add(H);
		}
	}
	else if (!bIce)
	{
		// Water to swim in: seven strips across its length (every machine: each moves its own swimmer).
		AWRForestWaterVolume* Vol = GetWorld()->SpawnActor<AWRForestWaterVolume>(AWRForestWaterVolume::StaticClass(), FTransform(Mid), Sp);
		if (!Vol) return;
		TArray<AWRForestWaterVolume::FBox2> Boxes;
		const float Down = 420.f;
		for (int32 k = 0; k < 7; ++k)
		{
			const float U = (k + 0.5f) / 3.5f - 1.f;
			AWRForestWaterVolume::FBox2 Bx;
			Bx.Centre = AX * (U * Ra) - FVector(0.f, 0.f, Down * 0.5f);
			Bx.Half = FVector(Ra / 7.f + 1.f, Rb * FMath::Sqrt(FMath::Max(0.f, 1.f - U * U)), Down * 0.5f);
			Bx.Yaw = YawW;
			Boxes.Add(Bx);
		}
		Vol->Build(Boxes);
		In.Actors.Add(Vol);
	}
}

UMaterialInterface* AWRLandCaves::GlowMaterial(FName Biome, bool bCrystal)
{
	const FName Key(*FString::Printf(TEXT("%s_%s"), bCrystal ? TEXT("crystal") : TEXT("cap"), *Biome.ToString()));
	if (const TObjectPtr<UMaterialInterface>* Found = FormationMats.Find(Key)) return *Found;
	UMaterialInterface* Out = FWRToolMesh::Material();
	if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_CaveGlow.M_CaveGlow")))
	{
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, this);
		// (deeper than the light it throws: a glow bright enough to see by goes to white, so its colour starts out strong)
		const FLinearColor Gc = WRLandCavesImpl::LcTheme(Biome).Glow;
		M->SetVectorParameterValue(TEXT("GlowColor"), FLinearColor(FMath::Pow(Gc.R, 2.f), FMath::Pow(Gc.G, 2.f), FMath::Pow(Gc.B, 2.f)));
		M->SetScalarParameterValue(TEXT("GlowScale"), bCrystal ? WRTune(TEXT("landCaves.crystalGlow"), 1.f) : WRTune(TEXT("landCaves.capGlow"), 1.f));
		M->SetScalarParameterValue(TEXT("Self"), WRTune(TEXT("landCaves.capSelf"), 0.5f));
		M->SetScalarParameterValue(TEXT("Veil"), bCrystal ? 1.f : 0.f);
		Out = M;
	}
	FormationMats.Add(Key, Out);
	return Out;
}

// ---------------------------------------------------------------- near players only: the deep rock and the caves' insides

TArray<FString> AWRLandCaves::RayLines(const FVector& From, const FVector& Dir) const
{
	using namespace WRLandCavesImpl;
	TArray<FString> Out;
	if (!Land) return Out;
	const float S = Cell * Cells;
	FIntVector Last(MAX_int32, 0, 0);
	bool bWasAir = true;
	for (float D = 0.f; D < 12000.f && Out.Num() < 12; D += 50.f)
	{
		const FVector P = From + Dir * D;
		const FIntVector K(FMath::FloorToInt(P.X / S), FMath::FloorToInt(P.Y / S), FMath::FloorToInt(P.Z / S));
		if (K != Last)
		{
			Last = K;
			const FDeep* Dp = Deep.Find(K);
			const int32 Q = Dp ? INDEX_NONE : Queue.Find(K);
			FBox Bk(FVector(K) * S, FVector(K + FIntVector(1, 1, 1)) * S);
			int32 Meshes2 = 0;
			for (const UProceduralMeshComponent* M : Rock) if (M && M->Bounds.GetBox().Intersect(Bk) && Bk.ExpandBy(Cell * 2.f).IsInside(M->Bounds.GetBox())) ++Meshes2;
			Out.Add(FString::Printf(TEXT("%.0f cm cave cube %d %d %d: %s, %d meshes"), D, K.X, K.Y, K.Z, Dp ? *FString::Printf(TEXT("deep, state %d%s"), Dp->State, Dp->Mesh.IsValid() ? TEXT(" with rock") : TEXT("")) : Q == INDEX_NONE ? TEXT("NOT LISTED") : Q < Next ? TEXT("near the surface, built") : TEXT("near the surface, waiting"), Meshes2));
		}
		FLcNear Cs;
		for (int32 c = 0; c < Land->Caves.Num(); ++c) if (Land->Caves[c].AirBox.ExpandBy(9.f).IsInside(FVector(Land->ToMap(P), (P.Z - Land->Origin.Z) / 100.f))) Cs.Add(c);
		const bool bAir = Cs.Num() > 0 && LcAir(Land, Cs, P) < 0.f;
		if (bWasAir && !bAir) { Out.Add(FString::Printf(TEXT("%.0f cm the cave's air ends"), D)); if (D > 100.f) break; }
		bWasAir = bAir;
	}
	return Out;
}

void AWRLandCaves::StandDeep(FDeep& D, UProceduralMeshComponent* Mesh)
{
	D.State = Mesh ? 2 : 3;
	D.Mesh = Mesh;
	D.FarSince = -1.0;
}

void AWRLandCaves::KeysUnder(const FVector& P, float Down, FKeys& Out) const
{
	// The cubes a body at P is in and may touch: round its feet, and as far under them as it falls before the next look.
	const float S = Cell * Cells;
	for (const float Dz : { 60.f, -Down * 0.5f, -Down }) for (const float Dx : { -50.f, 50.f }) for (const float Dy : { -50.f, 50.f })
		Out.AddUnique(FIntVector(FMath::FloorToInt((P.X + Dx) / S), FMath::FloorToInt((P.Y + Dy) / S), FMath::FloorToInt((P.Z + Dz) / S)));
}

namespace WRLandCavesImpl
{
	/** A cube's mesh can be stood on: its triangles cooked, not only there to see (they cook on a worker). */
	bool LcSolid(const UProceduralMeshComponent* M)
	{
		const UBodySetup* B = M ? M->ProcMeshBodySetup.Get() : nullptr;
		return B && B->TriMeshGeometries.Num() > 0 && M->IsPhysicsStateCreated();
	}
}

bool AWRLandCaves::CubeReady(const FIntVector& K) const
{
	if (const FDeep* D = Deep.Find(K)) return D->State == 3 || (D->State == 2 && WRLandCavesImpl::LcSolid(D->Mesh.Get()));
	if (!ShallowKeys.Contains(K)) return true;
	const TWeakObjectPtr<UProceduralMeshComponent>* M = Shallow.Find(K);
	return M && (!M->IsValid() || WRLandCavesImpl::LcSolid(M->Get()));
}

void AWRLandCaves::CubeNow(const FIntVector& K)
{
	if (CubeReady(K)) return;
	FDeep* D = Deep.Find(K);
	UProceduralMeshComponent* Seen = D ? (D->State == 2 ? D->Mesh.Get() : nullptr) : Shallow.FindRef(K).Get();
	if (Seen)
	{
		// It stands, its collision still at a worker: cooked here instead (what the worker brings later is dropped).
		Seen->bUseAsyncCooking = false;
		Seen->ClearCollisionConvexMeshes();
		return;
	}
	FCubePtr C;
	for (int32 j = 0; j < InFlight.Num(); ++j)
	{
		if (!InFlight[j].Cube.IsValid() || InFlight[j].Cube->Mesh.Key != K) continue;
		InFlight[j].Task.Wait();
		C = InFlight[j].Cube;
		InFlight.RemoveAtSwap(j);
		break;
	}
	if (!C.IsValid())
	{
		C = MakeShared<FCube, ESPMode::ThreadSafe>();
		C->Mesh.Key = K;
		ComputeCube(Land, K, Cell, Cells, GetActorLocation(), WRTune(TEXT("landCaves.groundSkin"), 120.f), *C);
	}
	UProceduralMeshComponent* M = FinishCube(*C, true);
	if (D) StandDeep(*D, M);
	else Shallow.Add(K, M);
}

void AWRLandCaves::HoldPlayers()
{
	const UWorld* World = GetWorld();
	if (!Land || !World) return;
	const bool bServer = GetNetMode() != NM_Client;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		const APawn* P = PC && (bServer || PC->IsLocalController()) ? PC->GetPawn() : nullptr;
		if (!P) continue;
		FKeys Ks;
		KeysUnder(P->GetActorLocation(), 300.f + FMath::Max(0.f, float(-P->GetVelocity().Z)) * 0.2f, Ks);
		for (const FIntVector& K : Ks) CubeNow(K);
	}
}

bool AWRLandCaves::RockReady(const UWorld* World, const FVector& P)
{
	for (TActorIterator<AWRLandCaves> It(World); It; ++It)
	{
		if (!It->bQueued) return !It->Land || !WRLand::InLandCave(P);
		FKeys Ks;
		It->KeysUnder(P, 300.f, Ks);
		for (const FIntVector& K : Ks) if (!It->CubeReady(K)) return false;
	}
	return true;
}

void AWRLandCaves::StandUnder(UWorld* World, const FVector& P)
{
	for (TActorIterator<AWRLandCaves> It(World); It; ++It)
	{
		if (!It->bQueued) continue;
		FKeys Ks;
		It->KeysUnder(P, 300.f, Ks);
		for (const FIntVector& K : Ks) It->CubeNow(K);
	}
}

void AWRLandCaves::Refresh()
{
	UWorld* World = GetWorld();
	if (!Land || !World) return;
	const double Now = World->GetTimeSeconds();
	const bool bServer = GetNetMode() != NM_Client;
	// Where anyone is or looks from (a free camera, a spectator).
	TArray<FVector> Eyes;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		if (!PC) continue;
		const APawn* P = PC->GetPawn();
		if (PC->IsLocalController()) { FVector V; FRotator R; PC->GetPlayerViewPoint(V, R); Eyes.Add(V); }
		if (P && (bServer || PC->IsLocalController())) Eyes.Add(P->GetActorLocation());
	}
	const float S = Cell * Cells;
	const auto KeyOf = [S](const FVector& P) { return FIntVector(FMath::FloorToInt(P.X / S), FMath::FloorToInt(P.Y / S), FMath::FloorToInt(P.Z / S)); };
	// The server's other bodies in the caves (a tamed beast left in one, a boss): the rock round each is kept, so nothing
	// nobody watches falls through a floor that was let go.
	if (bServer && Now >= BodiesAt)
	{
		BodiesAt = Now + 1.0;
		Bodies.Reset();
		for (TActorIterator<APawn> It(World); It; ++It)
		{
			if (It->IsPlayerControlled()) continue;
			const FVector P = It->GetActorLocation();
			const FIntVector K = KeyOf(P);
			if (Deep.Contains(K) || Deep.Contains(K - FIntVector(0, 0, 1))) Bodies.Add(P);
		}
	}
	if (Deep.Num() > 0)
	{
		// Nobody may stand on nothing: the cube a body is in and the one under its feet now, if they aren't there yet (a
		// respawn at a bed in a cave, a teleport), a few at a time.
		// (the players' own every tick: HoldPlayers)
		int32 NowLeft = FMath::Max(0, int32(WRTune(TEXT("landCaves.standNow"), 3.f)));
		for (const FVector& P : Bodies)
		{
			FKeys Ks;
			KeysUnder(P, 300.f, Ks);
			for (const FIntVector& K : Ks) if (NowLeft > 0 && !CubeReady(K)) { --NowLeft; CubeNow(K); }
		}
		const double In2 = FMath::Square(double(WRTune(TEXT("landCaves.streamIn"), 20000.f))), Out2 = FMath::Square(double(WRTune(TEXT("landCaves.streamOut"), 29000.f)));
		const double Linger = WRTune(TEXT("landCaves.streamLinger"), 20.f), Hold2 = FMath::Square(double(Cell) * 4.0);
		TArray<TPair<double, FIntVector>> Near;
		int32 Standing = 0;
		for (TPair<FIntVector, FDeep>& Q : Deep)
		{
			const FVector Lo(Q.Key.X * S, Q.Key.Y * S, Q.Key.Z * S);
			const FBox B(Lo, Lo + FVector(S));
			double Best = TNumericLimits<double>::Max();
			for (const FVector& P : Eyes) Best = FMath::Min(Best, double(B.ComputeSquaredDistanceToPoint(P)));
			if (Best > In2) for (const FVector& P : Bodies) if (B.ComputeSquaredDistanceToPoint(P) <= Hold2) { Best = 0.0; break; }
			FDeep& D = Q.Value;
			if (D.State == 0 && Best <= In2) Near.Add({ Best, Q.Key });
			if (D.State != 2) continue;
			if (Best <= Out2) D.FarSince = -1.0;
			else if (D.FarSince < 0.0) D.FarSince = Now;
			else if (Now - D.FarSince >= Linger)
			{
				if (UProceduralMeshComponent* M = D.Mesh.Get()) { Rock.RemoveSingleSwap(M); M->DestroyComponent(); }
				D = FDeep();
				continue;
			}
			++Standing;
		}
		// (the nearest last: taken from the end)
		Near.Sort([](const TPair<double, FIntVector>& A, const TPair<double, FIntVector>& B) { return A.Key > B.Key; });
		WantDeep.Reset(Near.Num());
		for (const TPair<double, FIntVector>& N : Near) WantDeep.Add(N.Value);
		if (Now >= StreamLogAt && Standing != StreamLogged)
		{
			StreamLogAt = Now + 20.0;
			StreamLogged = Standing;
			int32 Dressed = 0;
			for (const FInside& I : Insides) Dressed += I.State == 2;
			UE_LOG(LogWildreach, Log, TEXT("LAND CAVES near players: %d of %d deep cubes standing, %d to build; %d caves dressed; %d other bodies"), Standing, Deep.Num(), WantDeep.Num(), Dressed, Bodies.Num());
		}
	}
	// The caves' insides, by the cave's own box.
	bInsideWork = false;
	const double DressIn2 = FMath::Square(double(WRTune(TEXT("landCaves.dressIn"), 22000.f))), DressOut2 = FMath::Square(double(WRTune(TEXT("landCaves.dressOut"), 32000.f)));
	for (int32 c = 0; c < Insides.Num(); ++c)
	{
		FInside& I = Insides[c];
		const FBox& Bm = Land->Caves[c].AirBox;
		const FVector A = Land->ToWorld(FVector2D(Bm.Min), Bm.Min.Z), B = Land->ToWorld(FVector2D(Bm.Max), Bm.Max.Z);
		const FBox Bw(A.ComponentMin(B), A.ComponentMax(B));
		double Best = TNumericLimits<double>::Max();
		for (const FVector& P : Eyes) Best = FMath::Min(Best, double(Bw.ComputeSquaredDistanceToPoint(P)));
		if (I.State == 0 && Best <= DressIn2)
		{
			I.State = 1;
			I.Step = 0;
			I.Work = MakeShared<FInsideWork, ESPMode::ThreadSafe>();
			const FWRLandDef* L = Land;
			const FVector Loc = GetActorLocation();
			const bool bDraw = GetNetMode() != NM_DedicatedServer;
			I.Task = UE::Tasks::Launch(UE_SOURCE_LOCATION, [L, c, Loc, bDraw, W = I.Work]() { GrowInside(L, c, Loc, bDraw, *W); });
		}
		if (I.State == 1) { bInsideWork = true; continue; }
		if (I.State != 2) continue;
		if (Best <= DressOut2) I.FarSince = -1.0;
		else if (I.FarSince < 0.0) I.FarSince = Now;
		else if (Now - I.FarSince >= 20.0) DropInside(I);
	}
}

void AWRLandCaves::StepInsides(double Start, double Budget)
{
	for (int32 c = 0; c < Insides.Num(); ++c)
	{
		FInside& I = Insides[c];
		if (I.State != 1 || !I.Work.IsValid() || !I.Task.IsCompleted()) continue;
		if (FPlatformTime::Seconds() - Start >= Budget) return;
		const double T0 = FPlatformTime::Seconds();
		const int32 Step = I.Step;
		const bool bDone = PlaceInside(c, I);
		const double Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
		if (Ms > 8.0) UE_LOG(LogWildreach, Verbose, TEXT("LAND CAVES %s: step %d took %.1f ms"), *Land->Caves[c].Id.ToString(), Step, Ms);
		if (bDone)
		{
			UE_LOG(LogWildreach, Log, TEXT("LAND CAVES %s dressed: %d things, %d lights, %d + %d + %d triangles"), *Land->Caves[c].Id.ToString(), Land->Caves[c].Feats.Num(), Land->Caves[c].Lights.Num(), I.Work->Rock.T.Num() / 3, I.Work->Glow.T.Num() / 3, I.Work->Soft.T.Num() / 3);
			I.State = 2;
			I.FarSince = -1.0;
			I.Work.Reset();
		}
	}
}

void AWRLandCaves::DropInside(FInside& I)
{
	if (USceneComponent* H = I.Holder.Get())
	{
		TArray<USceneComponent*> Kids;
		H->GetChildrenComponents(true, Kids);
		for (USceneComponent* K : Kids) if (IsValid(K)) K->DestroyComponent();
		H->DestroyComponent();
	}
	for (const TWeakObjectPtr<AActor>& A : I.Actors) if (AActor* Act = A.Get()) Act->Destroy();
	if (TArray<WRLandCavesImpl::FLcSeaWater>* Sw = WRLandCavesImpl::LcSeaWaters().Find(this)) Sw->RemoveAll([](const WRLandCavesImpl::FLcSeaWater& W) { return !W.Mesh.IsValid(); });
	I = FInside();
}

UMaterialInterface* AWRLandCaves::WallMaterial(FName Biome)
{
	if (const TObjectPtr<UMaterialInterface>* Found = Walls.Find(Biome)) return *Found;
	const bool bIce = Biome == TEXT("tundra");
	UMaterialInterface* Out = nullptr;
	if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, bIce ? TEXT("/Game/Terrain/M_CaveIce.M_CaveIce") : TEXT("/Game/Terrain/M_CaveRock.M_CaveRock")))
	{
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, this);
		if (bIce) IceLook = M;
		else M->SetVectorParameterValue(TEXT("Ambient"), FMath::Lerp(FLinearColor::White, WRLandCavesImpl::LcTheme(Biome).Glow, 0.6f) * WRTune(TEXT("landCaves.wallAmbient"), 0.05f));
		Out = M;
	}
	else
	{
		UE_LOG(LogWildreach, Error, TEXT("LAND CAVES: /Game/Terrain/M_CaveRock or M_CaveIce is missing (Tools/terrain/build_terrain_materials.py, WR_MATERIALS=caverock,caveice)"));
		Out = FormationMaterial(Biome);
	}
	Walls.Add(Biome, Out);
	return Out;
}

UMaterialInterface* AWRLandCaves::FormationMaterial(FName Biome)
{
	if (const TObjectPtr<UMaterialInterface>* Found = FormationMats.Find(Biome)) return *Found;
	UMaterialInterface* Out = FWRToolMesh::Material();
	if (Biome == TEXT("tundra"))
	{
		// Frosted stone in the ice, blue-grey. (12-28: the engine's plain shape material isn't made for instances: its rocks
		// drew near black.)
		if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Rock.M_Rock")))
		{
			UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, this);
			M->SetVectorParameterValue(TEXT("Tint"), FLinearColor(1.5f, 1.8f, 2.2f));
			Out = M;
		}
	}
	else if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Rock.M_Rock")))
	{
		// The world-aligned rock, in the colour of the cave's own walls. (All of them were the Volcanic's basalt, 0.3: by a
		// cave's light the boulders of every land were black lumps.)
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, this);
		const FString Bi = Biome.ToString();
		const FLinearColor Tint = Bi.Contains(TEXT("desert")) ? FLinearColor(2.3f, 1.65f, 1.1f) : Bi.Contains(TEXT("storm")) ? FLinearColor(1.3f, 1.3f, 1.5f)
			: Bi.Contains(TEXT("waste")) ? FLinearColor(1.35f, 1.2f, 1.5f) : Bi.Contains(TEXT("volcanic")) ? FLinearColor(0.95f, 0.84f, 0.78f) : FLinearColor(1.25f, 1.35f, 1.2f);
		M->SetVectorParameterValue(TEXT("Tint"), Tint);
		Out = M;
	}
	FormationMats.Add(Biome, Out);
	return Out;
}

UProceduralMeshComponent* AWRLandCaves::FinishCube(const FCube& C, bool bNow)
{
	if (C.Mesh.bSkipped || (C.Mesh.Tris.Num() == 0 && C.Lip.Num() == 0)) return nullptr;
	UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(this);
	Mesh->SetupAttachment(RootComponent);
	Mesh->bUseAsyncCooking = !bNow;
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
	Mesh->SetCollisionObjectType(ECC_WorldStatic);
	Mesh->SetCanEverAffectNavigation(false);
	// Into the world first, then its rock: the other way round its collision was cooked twice, once here on the game
	// thread (3-4 ms each) and once in the background.
	Mesh->SetCullDistance(WRTune(TEXT("landCaves.cullDistance"), 60000.f));
	Mesh->RegisterComponent();
	// Each section gets only its own vertices. The rock's come first, the lip's after them (ComputeCube copies every lip
	// vertex and numbers the rock's first): handed every vertex, each section kept the other's too, twice over in memory
	// and in the collision.
	int32 RockN = 0;
	for (const int32 I : C.Mesh.Tris) RockN = FMath::Max(RockN, I + 1);
	bool bSplit = true;
	for (const int32 I : C.Lip) if (I < RockN) { bSplit = false; break; }
	const int32 N = C.Mesh.Verts.Num();
	const int32 RockEnd = bSplit ? RockN : N, LipFrom = bSplit ? RockN : 0;
	const auto Part = [](const auto& Arr, int32 From, int32 To)
	{
		using FElem = typename std::remove_reference_t<decltype(Arr)>::ElementType;
		To = FMath::Min(To, Arr.Num());
		return From == 0 && To == Arr.Num() ? Arr : TArray<FElem>(Arr.GetData() + From, FMath::Max(0, To - From));
	};
	int32 Section = 0;
	if (C.Mesh.Tris.Num() > 0)
	{
		// The cave's own rock: the Volcanic's basalt, the Tundra's ice (their surface in the vertex colour and UV1-2).
		const TArray<FVector2D> UV0 = Part(C.Mesh.UVs, 0, RockEnd);
		Mesh->CreateMeshSection(Section, Part(C.Mesh.Verts, 0, RockEnd), C.Mesh.Tris, Part(C.Mesh.Normals, 0, RockEnd), UV0, Part(C.RockUV1, 0, RockEnd), Part(C.RockUV2, 0, RockEnd), UV0, Part(C.RockColours, 0, RockEnd), TArray<FProcMeshTangent>(), true);
		Mesh->SetMaterial(Section++, WallMaterial(C.Biome));
	}
	if (C.Lip.Num() > 0)
	{
		// The lip as the land draws its ground: its material and vertex data (WRLand BuildChunk).
		if (!GroundLook)
		{
			for (TActorIterator<AWRLand> It(GetWorld()); It; ++It) if (It->LandId == Land->Id) { GroundLook = It->GroundLook(); break; }
		}
		TArray<int32> Lip = C.Lip;
		if (LipFrom > 0) for (int32& I : Lip) I -= LipFrom;
		TArray<FProcMeshTangent> Tangents;
		Tangents.Reserve(N - LipFrom);
		for (int32 i = LipFrom; i < C.LipTangentX.Num(); ++i) Tangents.Add(FProcMeshTangent(C.LipTangentX[i], false));
		const TArray<FVector> V = Part(C.Mesh.Verts, LipFrom, N), Nm = Part(C.Mesh.Normals, LipFrom, N);
		const TArray<FVector2D> UV0 = Part(C.Mesh.UVs, LipFrom, N);
		const TArray<FLinearColor> Col = Part(C.Colours, LipFrom, N);
		if (Land->bLayered) Mesh->CreateMeshSection_LinearColor(Section, V, Lip, Nm, UV0, Part(C.UV1, LipFrom, N), Part(C.UV2, LipFrom, N), Part(C.UV3, LipFrom, N), Col, Tangents, true);
		else Mesh->CreateMeshSection_LinearColor(Section, V, Lip, Nm, UV0, Col, Tangents, true);
		Mesh->SetMaterial(Section, GroundLook ? GroundLook.Get() : FWRToolMesh::Material());
	}
	SplitSaved += bSplit && C.Mesh.Tris.Num() > 0 && C.Lip.Num() > 0 ? N : 0;
	Rock.Add(Mesh);
	++Meshes;
	return Mesh;
}
