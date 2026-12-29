// One floating island of the Sky (cooks/biome-sky.md 2.2, cooks/build-biome-sky.md 2.2): built in code from its row in
// Data/sky.json, on every machine, the same collision everywhere.
//
// Shape (real reference: the Hallelujah / Zhangjiajie pillars, the Faroe sea cliffs): a domed turf top (terraced on the
// Kitewrights' farm islands, a basin on the rain lagoon, a still pool, the Kitefield's hill, the Drowned Garden's 30-degree
// tilt), the turf rolling over the lip with grass hanging over it and roots and vines down the rim; a sheer rim 8-25 m of
// bare rock in strata ledges; then the rock root 1.5-3x the radius down to the levistone keel, each its own shape (a
// knuckled taper, lobed, stepped in overhanging ledges, broken off short; a third with a second keel), in bands of pale
// granite, grey and sandstone darkening toward the keel, its lower third bearded with pale crystal and a crown of big ones
// at the keel's tip that glow cyan at night (the islands read as floating shapes in the dark). Islands nearest the Flue
// have their undersides crusted with the Deepfarmers' mycelium and a cyan spore glow. The top, the rim and the root are
// ground meshes with collision (walking off the lip is a real fall); the top's ground (its paths, beds, patches and
// flowers) is WRSkyTop's, drawn in the map land's own textured ground where it has one; the grass over the lip is the MW
// pack's clumps; the roots, vines and crystals are look blocks (day: pale glass; night: lit cores).

#include "WRSkyWorld.h"
#include "WRGroundCover.h"
#include "WRSkyIsleTypes.h"
#include "WRSkyLook.h"
#include "WRSkyTop.h"
#include "WRForestHazards.h"
#include "WRLand.h"
#include "WRTuning.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace WRSkyIslandImpl
{
	using namespace WRSkyLook;

	float N2(float X, float Y, int32 Seed)
	{
		// Smooth value noise (-1..1), seeded.
		const int32 X0 = FMath::FloorToInt(X), Y0 = FMath::FloorToInt(Y);
		const float FX = X - X0, FY = Y - Y0;
		auto H = [Seed](int32 A, int32 B) { return FMath::Frac(FMath::Sin(float(A) * 127.1f + float(B) * 311.7f + float(Seed) * 74.7f) * 43758.5453f); };
		const float SX = FX * FX * (3.f - 2.f * FX), SY = FY * FY * (3.f - 2.f * FY);
		const float A = FMath::Lerp(H(X0, Y0), H(X0 + 1, Y0), SX), B = FMath::Lerp(H(X0, Y0 + 1), H(X0 + 1, Y0 + 1), SX);
		return FMath::Lerp(A, B, SY) * 2.f - 1.f;
	}

	struct FMeshOut
	{
		TArray<FVector> V;
		TArray<int32> T;
		TArray<FVector> N;
		TArray<FVector2D> UV;
		/** The top on the island ground: its six layers (WRSkyTop::FSample::Layers) in pairs. */
		TArray<FVector2D> UV1, UV2, UV3;
		TArray<FLinearColor> C;
		TArray<FProcMeshTangent> Tan;
		int32 Add(const FVector& P, const FVector& Nrm, const FLinearColor& Col, const FVector& World)
		{
			V.Add(P);
			N.Add(Nrm);
			C.Add(Col);
			UV.Add(FVector2D(World.X, World.Y) / 400.f + FVector2D(0.f, World.Z / 400.f));
			Tan.Add(FProcMeshTangent(FVector(1.f, 0.f, 0.f), false));
			return V.Num() - 1;
		}
		/** A vertex of the top: its ground from the top's model; on the island ground the first UV is its wetness (the
		 *  material reads it so: world/400 there read as soaked wherever x > 0). */
		int32 AddTop(const FVector& P, const FVector& Nrm, const WRSkyTop::FSample& S, const FVector& World, bool bLayered)
		{
			const int32 Ix = Add(P, Nrm, S.Col, World);
			if (bLayered) UV[Ix] = FVector2D(S.Wet, 0.f);
			UV1.Add(FVector2D(S.Layers[0], S.Layers[1]));
			UV2.Add(FVector2D(S.Layers[2], S.Layers[3]));
			UV3.Add(FVector2D(S.Layers[4], S.Layers[5]));
			return Ix;
		}
		void Quad(int32 A, int32 B, int32 C2, int32 D) { T.Append({ A, B, C2, A, C2, D }); }
	};

	/** The rim's face radius toward A at local height Z (BuildIsland's rows: each course juts or steps back a little):
	 *  what the lip's roots and vines hang against. */
	float RimOut(const FWRSkyIsleData::FIsland& I, float A, float Z, float RimH, int32 RimRows)
	{
		const float Row = FMath::Clamp(-Z / FMath::Max(1.f, RimH), 0.f, 1.f) * RimRows;
		return I.EdgeRadius(A) * (0.995f + 0.012f * N2(A * 6.f, Row * 0.9f, I.Seed + 11));
	}
}

float AWRSkyScenery::RockReach(float LocalAngle, float Depth0, float Depth1) const
{
	if (RockOut.Num() != 72 * 40) return 0.f;
	// (the bearing's bin and its two neighbours: a fall's sheet is a few degrees wide on a small island)
	const int32 Ab = FMath::Clamp(int32((FMath::UnwindRadians(LocalAngle) + PI) / (2.f * PI) * 72.f), 0, 71);
	const int32 D0 = FMath::Clamp(int32(FMath::Min(Depth0, Depth1) / 400.f), 0, 39), D1 = FMath::Clamp(int32(FMath::Max(Depth0, Depth1) / 400.f), 0, 39);
	float M = 0.f;
	for (int32 a = Ab - 1; a <= Ab + 1; ++a) for (int32 d = D0; d <= D1; ++d) M = FMath::Max(M, RockOut[((a + 72) % 72) * 40 + d]);
	return M;
}

void AWRSkyScenery::BuildIsland()
{
	using namespace WRSkyIslandImpl;
	const FWRSkyIsleData& D = FWRSkyIsleData::Get();
	if (!D.Islands.IsValidIndex(Index)) return;
	const FWRSkyIsleData::FIsland& I = D.Islands[Index];
	const bool bServer = GetNetMode() == NM_DedicatedServer;
	const FTransform Xf = GetActorTransform();
	const FVector C0 = I.Centre;
	const bool bNearFlue = FVector2D::Distance(FVector2D(C0), D.FlueAt) < 60000.f;
	const float R = I.R();

	FMeshOut Top, TopSolid, Rim;
	// The ground the top is drawn in: on a map with its own layered land (the round island) that land's own look, so the
	// turf is textured grass, moss, earth and stone as the ground under it is (look round 12-03: on M_LandGround the tops
	// read as flat green discs); elsewhere M_LandGround on the top's colours.
	const FWRLandDef* MapLand = D.bMapFile ? D.GroundLand() : nullptr;
	const AWRLand* LandActor = !bServer && MapLand && MapLand->bLayered ? UWRLandSubsystem::FindLand(GetWorld(), MapLand->Id) : nullptr;
	UMaterialInterface* TopLook = LandActor ? LandActor->GroundLook() : nullptr;
	const bool bLayered = TopLook != nullptr;
	// ---- the top: a polar grid out to the outline (rings close in at the lip, where the roll-over is). Drawn about 3 m
	// apart (skyWorld.topStep) so its paths, beds and patches (WRSkyTop) have the vertices to show on; it collides on the
	// old 5 m grid, every machine alike (cooked at 3 m its collision cost about 0.7 KB a vertex, 300 MB over the 124
	// islands; the two lie within a centimetre or two of each other but on a terrace's banks) ----
	const float TopStep = FMath::Max(200.f, WRTune(TEXT("skyWorld.topStep"), 300.f));
	const int32 NS = FMath::Clamp(int32(2.f * PI * R / 450.f), 40, 180);
	auto LocalAt = [&](float A, float Rho) { return FVector2D(FMath::Cos(A), FMath::Sin(A)) * I.EdgeRadius(A) * Rho; };
	auto WorldOf = [&](const FVector2D& L) { const FVector2D W = I.World2D(L) - FVector2D(WRSkyIsles::DriftOf(I.Index)); return FVector(W.X, W.Y, 0.f); };
	auto TopAt = [&](const FVector2D& L) { const FVector W = WorldOf(L); return I.TopZ(W + WRSkyIsles::DriftOf(I.Index)) - WRSkyIsles::DriftOf(I.Index).Z - C0.Z; };
	const auto Grid = [&](FMeshOut& Out, int32 NRg, int32 NSg, bool bLook)
	{
		const auto RhoAt = [NRg](int32 k) { const float t = float(k) / NRg; return 1.f - FMath::Square(1.f - t) * 0.6f - (1.f - t) * 0.4f; };
		{
			const FVector2D L0(0, 0);
			const FVector W = WorldOf(L0);
			Out.AddTop(FVector(0, 0, TopAt(L0)), FVector::UpVector, bLook ? WRSkyTop::At(I, L0, 0.f, bNearFlue) : WRSkyTop::FSample(), W + FVector(0, 0, C0.Z), bLayered);
		}
		TArray<TArray<int32>> TopRings;
		for (int32 k = 1; k <= NRg; ++k)
		{
			TArray<int32>& Row = TopRings.AddDefaulted_GetRef();
			const float Rho = RhoAt(k);
			// (the drawn grid: each ring as many vertices as its length wants, not the outline's count all the way in, where
			// they were centimetres apart: four in ten fewer vertices for the same look)
			const int32 NSk = bLook ? FMath::Clamp(FMath::RoundToInt(NSg * Rho), 12, NSg) : NSg;
			for (int32 s = 0; s < NSk; ++s)
			{
				const float A = 2.f * PI * s / NSk;
				const FVector2D L = LocalAt(A, Rho);
				const float Z = TopAt(L);
				const FVector W = WorldOf(L);
				if (!bLook)
				{
					Row.Add(Out.AddTop(FVector(L.X, L.Y, Z), FVector::UpVector, WRSkyTop::FSample(), W + FVector(0, 0, C0.Z + Z), false));
					continue;
				}
				// Normal from the surface's slope (a cross of two small steps).
				const FVector2D Dx(60.f, 0.f), Dy(0.f, 60.f);
				const FVector Tx(120.f, 0.f, TopAt(L + Dx) - TopAt(L - Dx)), Ty(0.f, 120.f, TopAt(L + Dy) - TopAt(L - Dy));
				const FVector Nrm = FVector::CrossProduct(Tx, Ty).GetSafeNormal();
				Row.Add(Out.AddTop(FVector(L.X, L.Y, Z), Nrm, WRSkyTop::At(I, L, 1.f - Nrm.Z, bNearFlue), W + FVector(0, 0, C0.Z + Z), bLayered));
			}
		}
		const int32 N0 = TopRings[0].Num();
		for (int32 s = 0; s < N0; ++s) Out.T.Append({ 0, TopRings[0][(s + 1) % N0], TopRings[0][s] });
		for (int32 k = 0; k + 1 < TopRings.Num(); ++k)
		{
			// Ring to ring, zipped: whichever ring's next vertex comes first round the outline steps on (both start at angle
			// 0), wound as the quads were.
			const TArray<int32>& RA = TopRings[k];
			const TArray<int32>& RB = TopRings[k + 1];
			const int32 NA = RA.Num(), NB = RB.Num();
			int32 i = 0, j = 0;
			while (i < NA || j < NB)
			{
				if (j >= NB || (i < NA && float(i + 1) / NA <= float(j + 1) / NB)) { Out.T.Append({ RA[i], RA[(i + 1) % NA], RB[j % NB] }); ++i; }
				else { Out.T.Append({ RA[i % NA], RB[(j + 1) % NB], RB[j] }); ++j; }
			}
		}
	};
	// (up to 120 rings and 560 round: the Drift's landmasses, 450-830 m since 12-03, kept their paths and beds at 3-5 m; at 76
	// x 340 an 800 m top was 6-8 m a step)
	if (!bServer) Grid(Top, FMath::Clamp(int32(R / TopStep), 12, 120), FMath::Clamp(int32(2.f * PI * R / (TopStep * 1.07f)), 48, 560), true);
	Grid(TopSolid, FMath::Clamp(int32(R / 500.f), 10, 44), NS, false);

	// ---- the rim and the root: rings of the outline going down, sheer then tapering ----
	const float RimH = FMath::Clamp(R * 0.12f, 800.f, 2500.f);
	float Depth = I.RootDepth();
	{
		// The root never reaches the ground under it (the cape's cliffs under the Lift Steps): its tip stays 40 m clear.
		float GroundZ = 0.f;
		if (WRLand::GroundUnder(FVector(C0.X, C0.Y, C0.Z - 100.f), GroundZ)) Depth = FMath::Min(Depth, C0.Z - RimH - GroundZ - 4000.f);
		Depth = FMath::Max(Depth, 1500.f);
	}
	// Caves in the rim (the Weeping Isle's three): a mouth's angle (local) and its floor (local z) to leave open.
	struct FMouth { float A = 0.f; float Z = 0.f; };
	TArray<FMouth> Mouths;
	for (const FWRSkyIsleData::FSite& S : D.Sites)
	{
		if (S.Island != I.Id || S.Kind != TEXT("weeping_cave")) continue;
		const FVector2D L = I.Local(S.At);
		Mouths.Add({ float(FMath::Atan2(L.Y, L.X)), -1300.f });
	}
	const int32 RimRows = FMath::Max(3, int32(RimH / 260.f));
	// The root has its own rings: on the bigger islands half the top's sides and twice the rows (the same vertices), so
	// its strata and ledges have rows to show on (look pass 12-02: every root read as one smooth dark cone from the ground).
	const bool bHalf = NS >= 48;
	const int32 NSR = bHalf ? NS / 2 : NS;
	const int32 RootRows = bHalf ? 44 : 22;
	const FVector2D TipOff = FVector2D(N2(float(I.Seed), 1.3f, 3), N2(2.1f, float(I.Seed), 5)) * R * 0.18f;
	// Its shape, seeded (real floating rock is never one cone): 0 a knuckled taper, 1 lobed (two or three roots grown into
	// one), 2 stepped (strata outcropping as ledges, each an overhang), 3 broken off short (a rough flat underside, the
	// beard crowded onto it), 4 lobed and stepped. A third of them hang a second keel beside the first.
	const uint32 Hs = uint32(I.Seed) * 2654435761u;
	const auto HF = [Hs](int32 Salt) { return float((Hs >> (Salt % 24)) & 1023u) / 1023.f; };
	const float StyleRoll = HF(7);
	const int32 Style = StyleRoll < 0.32f ? 0 : StyleRoll < 0.6f ? 1 : StyleRoll < 0.72f ? 2 : StyleRoll < 0.86f ? 3 : 4;
	const bool bLobed = Style == 1 || Style == 4, bStepped = Style == 2 || Style == 4, bBroken = Style == 3;
	const int32 Lobes = 2 + int32((Hs >> 11) & 1u);
	const float LobeA = 2.f * PI * HF(3);
	const int32 Ledges = 3 + int32((Hs >> 13) % 3u);
	const float BreakAt = 0.55f + 0.2f * HF(5);
	// How far out the root is (a fraction of the outline toward A) and how far down (local z), at a depth fraction Tr.
	const auto RootMul = [&](float A, float Tr)
	{
		float T = Tr;
		if (bStepped)
		{
			// Each step a steeper band, then a pull-in under it: the band's underside a ledge. Half the taper's own slope kept
			// and the steps' heights uneven (stacked even discs read as a pagoda, 12-02).
			const float U = (Tr + 0.06f * N2(Tr * 7.f, 0.5f, I.Seed + 61)) * Ledges, Fl = FMath::FloorToFloat(U);
			T = FMath::Lerp(Tr, (Fl + FMath::SmoothStep(0.6f, 1.f, U - Fl)) / Ledges, 0.55f);
		}
		if (bBroken) T = FMath::Min(T, BreakAt);
		float M = FMath::Pow(FMath::Max(0.f, 1.f - T), 0.8f) * (1.f + 0.16f * N2(A * 3.f, Tr * 4.f, I.Seed + 23) + 0.07f * N2(A * 7.f, Tr * 9.f, I.Seed + 29));
		if (bLobed) M *= 1.f - 0.55f * FMath::Pow(0.5f - 0.5f * FMath::Cos(Lobes * (A - LobeA)), 1.5f) * FMath::SmoothStep(0.1f, 0.6f, Tr);
		// The broken face: past the break the root closes over a few metres, ragged.
		if (bBroken && Tr > BreakAt) M *= FMath::Sqrt(FMath::Max(0.f, 1.f - (Tr - BreakAt) / (1.f - BreakAt)));
		// (never out past 1.15 x the outline: a lift's shaft stands 1.2 x out, clear of it)
		return FMath::Min(M, 1.15f);
	};
	// A tilted island's top leans along its long axis (WRSkyIsleTypes TopZ: x tan(tilt), the Drowned Garden's 30 degrees,
	// 58 m up or down at its ends): the rim and the root's top lean with it, the lean fading out down to the keel. (The rim's
	// first row followed the top and the rest stayed level: on the low side the wall stood 55 m up out of the slope, its
	// inside black, an open black cup seen from the Undercloud's barrows, 12-07.)
	const float TiltTan = FMath::Abs(I.Tilt) > 0.1f ? FMath::Tan(FMath::DegreesToRadians(I.Tilt)) : 0.f;
	const auto Lean = [&](float A) { return TiltTan != 0.f ? FMath::Cos(A) * I.EdgeRadius(A) * TiltTan : 0.f; };
	const auto RootZ = [&](float A, float Tr)
	{
		const float Ln = Lean(A) * FMath::Pow(FMath::Max(0.f, 1.f - Tr), 1.5f);
		if (bBroken && Tr > BreakAt) return Ln - RimH - Depth * (BreakAt + (Tr - BreakAt) * 0.1f) - Depth * 0.035f * (0.5f + 0.5f * N2(A * 5.f, Tr * 3.f, I.Seed + 31));
		return Ln - RimH - Depth * Tr;
	};
	const auto RootAt = [&](float A, float Tr)
	{
		const FVector2D Dir(FMath::Cos(A), FMath::Sin(A));
		const float Out = FMath::Max(I.EdgeRadius(A) * RootMul(A, Tr), 30.f * (1.f - Tr) + 4.f);
		return FVector(Dir * Out + TipOff * FMath::Pow(Tr, 1.5f), RootZ(A, Tr));
	};
	// The rock in strata (the biome's white granite #C9C4BA and its grey, sandstone, limestone; wet grey in the Undercloud),
	// bands 3.5-8 m thick that wave a little, a dark seam under each, darker toward the keel.
	const float BandH = 350.f + 450.f * HF(9);
	const auto Strata = [&](float A, float Zl, float Fine)
	{
		const float Zw = Zl + 260.f * N2(A * 2.3f, Zl / 2000.f, I.Seed + 41);
		const float U = Zw / BandH;
		const int32 Band = FMath::FloorToInt(U);
		const float Fr = U - Band;
		const float Pick = FMath::Frac(FMath::Sin(float(Band) * 12.9898f + float(I.Seed) * 0.731f) * 43758.5453f);
		static const FColor White(0xC9, 0xC4, 0xBA), Grey(0xA2, 0x9E, 0x96), Sand(0xC8, 0xB2, 0x8E), Dark(0x85, 0x81, 0x7A), Lime(0xE3, 0xDD, 0xCF), Wet(0x6E, 0x73, 0x78);
		FColor C;
		switch (I.Zone)
		{
		case '2': C = Pick < 0.3f ? Lime : Pick < 0.65f ? Sand : Pick < 0.9f ? White : Grey; break;
		case '3': C = Pick < 0.45f ? White : Pick < 0.85f ? Grey : Dark; break;
		case '4': C = Pick < 0.45f ? Lime : Pick < 0.9f ? White : Grey; break;
		case '5': C = Pick < 0.5f ? Wet : Pick < 0.8f ? Dark : Grey; break;
		default: C = Pick < 0.4f ? White : Pick < 0.7f ? Grey : Pick < 0.9f ? Sand : Dark; break;
		}
		// (brighter than the palette: the ground material darkens by its detail and these faces look down, away from the sun)
		FLinearColor Col = FLinearColor(C) * (1.15f + 0.2f * Fine);
		if (Fr < 0.06f) Col *= 0.78f;
		return Col;
	};
	TArray<TArray<int32>> Wall;
	for (int32 r = 0; r <= RimRows; ++r)
	{
		TArray<int32>& Row = Wall.AddDefaulted_GetRef();
		const float Z = -RimH * float(r) / RimRows;
		for (int32 s = 0; s < NS; ++s)
		{
			const float A = 2.f * PI * s / NS;
			const FVector2D Dir(FMath::Cos(A), FMath::Sin(A));
			// Strata: each 2.6 m course juts or steps back a little; the very top sits under the lip's roll.
			const float Out = I.EdgeRadius(A) * (0.995f + 0.012f * N2(A * 6.f, float(r) * 0.9f, I.Seed + 11));
			const FVector2D L = Dir * Out;
			const float Zr = r == 0 ? TopAt(Dir * I.EdgeRadius(A)) : Z + Lean(A);
			const FVector W = WorldOf(L) + FVector(0, 0, C0.Z + Zr);
			const float Fine = N2(W.X / 120.f, W.Z / 120.f, I.Seed + 3) * 0.5f + 0.5f;
			FLinearColor Col = Strata(A, Zr, Fine);
			if (bNearFlue || I.bSpore) Col = FMath::Lerp(Col, SkSRGB(0x8A, 0x8A, 0x80), I.bSpore ? 0.4f : 0.2f);
			Col.A = FMath::Lerp(1.f, 0.4f, float(r) / RimRows);   // (moss: M_SkyRoot)
			Row.Add(Rim.Add(FVector(L.X, L.Y, Zr), FVector(Dir.X, Dir.Y, 0.f), Col, W));
		}
	}
	TArray<TArray<int32>> Root;
	for (int32 k = 1; k <= RootRows; ++k)
	{
		TArray<int32>& Row = Root.AddDefaulted_GetRef();
		const float Tr = float(k) / RootRows;
		for (int32 s = 0; s < NSR; ++s)
		{
			const float A = 2.f * PI * s / NSR;
			const FVector P = RootAt(A, Tr);
			const FVector W = WorldOf(FVector2D(P)) + FVector(0, 0, C0.Z + P.Z);
			// Colour: the strata, darker and bluer with depth (the keel shows through), spore-grey near the Flue.
			const float Fine = N2(W.X / 120.f, W.Z / 120.f, I.Seed + 3) * 0.5f + 0.5f;
			FLinearColor Col = Strata(A, P.Z, Fine) * FMath::Lerp(1.f, 0.72f, FMath::Pow(Tr, 1.3f));
			if (Tr > 0.55f) Col = FMath::Lerp(Col, SkSRGB(0xA9, 0xC4, 0xD9) * 0.75f, FMath::Clamp((Tr - 0.55f) * 2.f, 0.f, 0.6f) * (0.5f + 0.5f * Fine));
			if (bNearFlue || I.bSpore) Col = FMath::Lerp(Col, SkSRGB(0x8A, 0x8A, 0x80), (I.bSpore ? 0.75f : 0.45f) * (1.f - Tr * 0.4f));
			Col.A = 0.4f * FMath::Clamp(1.f - Tr * 4.f, 0.f, 1.f);
			Row.Add(Rim.Add(P, FVector(FMath::Cos(A), FMath::Sin(A), -0.45f).GetSafeNormal(), Col, W));
		}
	}
	for (int32 r = 0; r + 1 < Wall.Num(); ++r)
	{
		for (int32 s = 0; s < NS; ++s)
		{
			const int32 S1 = (s + 1) % NS;
			// Leave a cave's mouth open (5 m wide, 4.5 m tall, floor 13 m under the rim).
			bool bHole = false;
			const float A = 2.f * PI * (s + 0.5f) / NS;
			const float Zm = -RimH * (float(r) + 0.5f) / RimRows;
			for (const FMouth& M : Mouths)
			{
				const float Da = FMath::Abs(FMath::FindDeltaAngleRadians(A, M.A)) * I.EdgeRadius(M.A);
				if (Da < 260.f && Zm < M.Z + 470.f && Zm > M.Z - 30.f) bHole = true;
			}
			// Wound to face outward, the same way round as the top's rings (it was the other way: every island's sides
			// and root were inside out and read as black cones, hollow from below; landmarks audit 11-18).
			if (!bHole) Rim.Quad(Wall[r][s], Wall[r][S1], Wall[r + 1][S1], Wall[r + 1][s]);
		}
	}
	// The rim's foot zipped to the root's first ring (their sides differ on the bigger islands), then the root.
	{
		const TArray<int32>& Rr = Wall.Last();
		const TArray<int32>& R0 = Root[0];
		int32 i = 0, j = 0;
		while (i < NS || j < NSR)
		{
			// (whichever ring's next vertex comes first round the outline steps on; both start at angle 0)
			if (j >= NSR || (i < NS && float(i + 1) / NS <= float(j + 1) / NSR)) { Rim.T.Append({ Rr[i], Rr[(i + 1) % NS], R0[j % NSR] }); ++i; }
			else { Rim.T.Append({ Rr[i % NS], R0[(j + 1) % NSR], R0[j] }); ++j; }
		}
	}
	for (int32 k = 0; k + 1 < Root.Num(); ++k)
	{
		for (int32 s = 0; s < NSR; ++s) Rim.Quad(Root[k][s], Root[k][(s + 1) % NSR], Root[k + 1][(s + 1) % NSR], Root[k + 1][s]);
	}
	// The root's tip: a fan to the last ring's centre (on a broken one, the rough face's middle).
	FVector KeelTip;
	{
		const TArray<int32>& Last = Root.Last();
		FVector Mid = FVector::ZeroVector;
		for (int32 Ix : Last) Mid += Rim.V[Ix];
		Mid /= Last.Num();
		KeelTip = Mid - FVector(0, 0, bBroken ? 80.f : 300.f);
		const int32 Tip = Rim.Add(KeelTip, -FVector::UpVector, SkSRGB(0xA9, 0xC4, 0xD9) * 0.7f, Xf.TransformPosition(Mid));
		for (int32 s = 0; s < NSR; ++s) Rim.T.Append({ Last[s], Last[(s + 1) % NSR], Tip });
	}
	// A second keel beside the first on a third of them: a smaller root grown out of the main one's flank a quarter of the
	// way down, hanging to half or more of its depth (its top ring inside the main root).
	const bool bSecondKeel = !bBroken && HF(15) < 0.34f;
	FVector SecondTip = FVector::ZeroVector;
	if (bSecondKeel)
	{
		const float A2 = LobeA + PI * (0.6f + 0.8f * HF(17));
		const FVector Top2 = RootAt(A2, 0.25f) * FVector(0.55f, 0.55f, 1.f);
		const float R2 = FMath::Max(400.f, I.EdgeRadius(A2) * 0.24f), Len2 = Depth * (0.45f + 0.25f * HF(19));
		const int32 S2 = FMath::Clamp(int32(2.f * PI * R2 / 300.f), 12, 24), Rows2 = 10;
		TArray<TArray<int32>> Keel2;
		for (int32 k = 0; k <= Rows2; ++k)
		{
			TArray<int32>& Row = Keel2.AddDefaulted_GetRef();
			const float T = float(k) / Rows2;
			for (int32 s = 0; s < S2; ++s)
			{
				const float A = 2.f * PI * s / S2;
				const float Rad = FMath::Max(R2 * FMath::Pow(1.f - T, 0.9f) * (1.f + 0.18f * N2(A * 3.f, T * 4.f, I.Seed + 51)), 25.f);
				const FVector P = Top2 + FVector(FMath::Cos(A) * Rad, FMath::Sin(A) * Rad, -Len2 * T);
				const FVector W = WorldOf(FVector2D(P)) + FVector(0, 0, C0.Z + P.Z);
				const float Fine = N2(W.X / 120.f, W.Z / 120.f, I.Seed + 3) * 0.5f + 0.5f;
				const float Tr = FMath::Clamp(0.25f + 0.75f * T * Len2 / Depth, 0.f, 1.f);
				FLinearColor Col = Strata(A, P.Z, Fine) * FMath::Lerp(1.f, 0.72f, FMath::Pow(Tr, 1.3f));
				if (bNearFlue || I.bSpore) Col = FMath::Lerp(Col, SkSRGB(0x8A, 0x8A, 0x80), I.bSpore ? 0.75f : 0.45f);
				Col.A = 0.f;
				Row.Add(Rim.Add(P, FVector(FMath::Cos(A), FMath::Sin(A), -0.45f).GetSafeNormal(), Col, W));
			}
		}
		for (int32 k = 0; k < Rows2; ++k) for (int32 s = 0; s < S2; ++s) Rim.Quad(Keel2[k][s], Keel2[k][(s + 1) % S2], Keel2[k + 1][(s + 1) % S2], Keel2[k + 1][s]);
		SecondTip = Top2 - FVector(0, 0, Len2 + 150.f);
		const int32 Tip = Rim.Add(SecondTip, -FVector::UpVector, SkSRGB(0xA9, 0xC4, 0xD9) * 0.7f, Xf.TransformPosition(SecondTip));
		for (int32 s = 0; s < S2; ++s) Rim.T.Append({ Keel2.Last()[s], Keel2.Last()[(s + 1) % S2], Tip });
	}
	// Smooth normals from the faces round each vertex of the rim and the root (the ledges and lobes then shade as rock).
	{
		TArray<FVector> Acc;
		Acc.SetNumZeroed(Rim.V.Num());
		for (int32 t = 0; t + 2 < Rim.T.Num(); t += 3)
		{
			const int32 A = Rim.T[t], B2 = Rim.T[t + 1], Cc = Rim.T[t + 2];
			// (wound outward: the cross of the first two edges points in)
			const FVector Fn = -FVector::CrossProduct(Rim.V[B2] - Rim.V[A], Rim.V[Cc] - Rim.V[A]);
			Acc[A] += Fn; Acc[B2] += Fn; Acc[Cc] += Fn;
		}
		for (int32 v = 0; v < Rim.V.Num(); ++v) if (!Acc[v].IsNearlyZero()) Rim.N[v] = Acc[v].GetSafeNormal();
	}
	// How far out the rim and root reach by bearing and depth (a fall hangs clear of it: WRSkyParts::Falls). (12-06: the
	// islands grew when the sky's landmasses were made larger, and the falls' lips, where the data put them, were left
	// inside the rock: no water showed off any island.)
	RockOut.Init(0.f, 72 * 40);
	for (const FVector& V : Rim.V)
	{
		const float Dep = -V.Z;
		if (Dep < 0.f || Dep >= 40.f * 400.f) continue;
		const int32 Ab = FMath::Clamp(int32((FMath::Atan2(V.Y, V.X) + PI) / (2.f * PI) * 72.f), 0, 71);
		float& Cell = RockOut[Ab * 40 + int32(Dep / 400.f)];
		Cell = FMath::Max(Cell, float(FVector2D(V.X, V.Y).Size()));
	}

	UMaterialInterface* Ground = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_LandGround.M_LandGround"));
	const float Cull = WRTune(TEXT("skyWorld.islandCull"), 0.f);
	for (FMeshOut* Out : { &Top, &TopSolid, &Rim })
	{
		if (Out->V.Num() == 0) continue;
		const bool bSolid = Out != &Top, bDrawn = Out != &TopSolid;
		UProceduralMeshComponent* P = NewObject<UProceduralMeshComponent>(this);
		P->SetupAttachment(GetRootComponent());
		// (an island someone wakes on is cooked at once: its collision is there before their pawn is)
		P->bUseAsyncCooking = !bCookNow;
		if (bSolid)
		{
			P->SetCollisionProfileName(TEXT("BlockAll"));
			P->SetCollisionObjectType(ECC_WorldStatic);
		}
		else
		{
			P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		P->SetCanEverAffectNavigation(false);
		if (!bDrawn)
		{
			P->SetVisibility(false);
			P->SetCastShadow(false);
		}
		if (Out == &Top && bLayered)
		{
			P->CreateMeshSection_LinearColor(0, Out->V, Out->T, Out->N, Out->UV, Out->UV1, Out->UV2, Out->UV3, Out->C, Out->Tan, false);
			P->SetMaterial(0, TopLook);
		}
		else
		{
			P->CreateMeshSection_LinearColor(0, Out->V, Out->T, Out->N, Out->UV, Out->C, Out->Tan, bSolid);
			// The rim and the root in their own rock (M_SkyRoot, the light from below set by UWRSkyWorld): in the ground's
			// material their texture smeared down every face in tan and white blotches (12-06).
			UMaterialInterface* Look = Ground;
			if (Out == &Rim && !bServer)
			{
				bool bNew = false;
				if (UWRSkyWorld* SW = UWRSkyWorld::Get(this))
				{
					if (UMaterialInstanceDynamic* RootLook = SW->SkyDecorLook(TEXT("root"), LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_SkyRoot.M_SkyRoot")), bNew)) Look = RootLook;
				}
			}
			if (Look && bDrawn && !bServer) P->SetMaterial(0, Look);
		}
		if (Cull > 0.f) P->SetCullDistance(Cull);
		P->RegisterComponent();
	}

	// ---- the lip: the turf's grass rolling over the edge, roots and vines down the rim (looks, no collision) ----
	WRForestLook::FBuild B(this, 0.f);
	// (its own build, so its parts can be culled near: they're a few centimetres across)
	WRForestLook::FBuild LipB(this, 0.f);
	const float LipCull = WRTune(TEXT("skyWorld.decor.lipCull"), 20000.f);
	if (!bServer)
	{
		const bool bBare = I.Kind == TEXT("rock") || I.Kind == TEXT("temple");
		const float Perim = 2.f * PI * R;
		// The turf's own grass over the edge: real clumps (the MW pack's, in the zone's tint), leaning out over the drop and
		// hanging down the face's first metre, in runs with bare gaps. (Look round 12-03: three green spikes a tuft read as
		// claw marks, and their shadows as scratches down the face; these cast none.)
		UWRSkyWorld* SkyW = UWRSkyWorld::Get(this);
		AWRGroundCover* Cover = AWRGroundCover::Find(GetWorld());
		AWRGroundCover::FPatchSet Lip;
		const TArray<UStaticMesh*> GrassM = SkyW ? SkyW->SkyGrass() : TArray<UStaticMesh*>();
		UMaterialInterface* GrassLook = SkyW ? SkyW->SkyGrassLook(I.Zone, false) : nullptr;
		if (GrassM.Num() == 4 && GrassLook)
		{
			TArray<FTransform> Fringe[4];
			const int32 N = FMath::Clamp(int32(Perim / (bBare ? 200.f : 75.f)), 24, 2200);
			for (int32 t = 0; t < N; ++t)
			{
				const float A = 2.f * PI * (t + 0.8f * B.Rand(t * 5 + 700)) / N;
				const FVector2D Dir(FMath::Cos(A), FMath::Sin(A)), Side(-Dir.Y, Dir.X);
				const float E = I.EdgeRadius(A);
				if (N2(A * E / 900.f, 3.1f, I.Seed + 71) < (bBare ? 0.2f : -0.5f)) continue;
				// (not where a temple's paving or a worn path comes out to the lip)
				const WRSkyTop::FSample S = WRSkyTop::At(I, Dir * E * 0.95f);
				if (S.Paved > 0.5f || S.Path > 0.5f) continue;
				const int32 Mi = int32(B.Rand(t * 5 + 701) * 4.f) % 4;
				const FBox Mb = GrassM[Mi]->GetBoundingBox();
				const float MeshH = FMath::Max(10.f, float(Mb.Max.Z - Mb.Min.Z));
				const int32 Row = t % 3;
				const bool bHang = Row == 1, bInner = Row == 2 && ((t / 3) & 1);
				// Over the edge: rooted on the roll-over, tipped 50-100 degrees out; hanging: rooted at the edge, pointing down
				// the face and a little out; an inner row on the roll-over, leaning out (the turf thickens to the edge).
				const float Tilt = FMath::DegreesToRadians(bHang ? 125.f + 40.f * B.Rand(t * 5 + 702) : bInner ? 15.f + 30.f * B.Rand(t * 5 + 702) : 50.f + 50.f * B.Rand(t * 5 + 702));
				const float Rho = bHang ? 1.f : bInner ? 0.95f + 0.02f * B.Rand(t * 5 + 703) : 0.975f + 0.02f * B.Rand(t * 5 + 703);
				const FVector2D L = Dir * E * Rho;
				const float H = (bHang ? 70.f + 70.f * B.Rand(t * 5 + 704) : 70.f + 60.f * B.Rand(t * 5 + 704)) * (I.Zone == '5' ? 1.3f : 1.f);
				const FQuat Q = FQuat(FVector(Side, 0.f), Tilt) * FQuat(FVector::UpVector, 2.f * PI * B.Rand(t * 5 + 705));
				if (Cover)
				{
					// (the round island's own tussocks, in the turf's colour at the edge)
					const float Sz = H / 52.f, Tone = 0.55f + 0.2f * B.Rand(t * 5 + 706);
					Lip.Add(AWRGroundCover::Tussock, Mi % 3, FTransform(Q, FVector(L, TopAt(L) - (bHang ? 12.f : 4.f)), FVector(Sz * 1.15f, Sz * 1.15f, Sz)), FLinearColor(S.Col.R * Tone, S.Col.G * Tone, S.Col.B * Tone), FLinearColor(0.26f, 0.24f, 0.12f), 0.4f);
					continue;
				}
				Fringe[Mi].Emplace(Q, FVector(L, TopAt(L) - (bHang ? 12.f : 4.f)), FVector(H / MeshH));
			}
			TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> LipParts;
			if (Cover) Cover->Put(Lip, this, -1, LipCull, LipParts);
			for (int32 m = 0; m < 4; ++m)
			{
				if (Fringe[m].Num() == 0) continue;
				UHierarchicalInstancedStaticMeshComponent* Hm = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
				Hm->SetStaticMesh(GrassM[m]);
				Hm->SetMaterial(0, GrassLook);
				Hm->SetupAttachment(GetRootComponent());
				Hm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Hm->SetCanEverAffectNavigation(false);
				Hm->SetCastShadow(false);
				Hm->SetCullDistances(0, int32(LipCull));
				Hm->RegisterComponent();
				Hm->AddInstances(Fringe[m], false, false, false);
			}
		}
		// Roots of the turf over the lip and down the face, and vines hanging in curtains, both against the rock (they
		// stood a metre and more off the face, straight rods that read as wires, 12-03).
		const FLinearColor Turf = WRSkyTop::At(I, FVector2D(0.f, 0.f)).Col;
		const FSurf VineS = FSurf::Wood(FMath::Lerp(Turf, SkSRGB(0x4A, 0x52, 0x3A), 0.6f) * 0.4f);
		const int32 Curtains = FMath::Clamp(int32(Perim / (bBare ? 8000.f : 4000.f)), 2, 36);
		TArray<FTransform> VineLeaves[4];
		for (int32 c = 0; c < Curtains; ++c)
		{
			const float A0 = 2.f * PI * (c + B.Rand(c * 7 + 800)) / Curtains;
			const float E0 = I.EdgeRadius(A0);
			const int32 NV = 4 + int32(B.Rand(c * 7 + 801) * 5.f);
			const bool bLeafy = B.Rand(c * 7 + 802) < 0.85f;
			for (int32 v = 0; v < NV; ++v)
			{
				const float A = A0 + (v - NV * 0.5f) * (55.f + 45.f * B.Rand(c * 31 + v)) / E0;
				const float Thick = 4.f + 3.f * B.Rand(c * 31 + v + 5);
				const float Len = FMath::Min(RimH * 0.9f, 200.f + 450.f * B.Rand(c * 31 + v + 9));
				const float Phase = 6.f * B.Rand(c * 31 + v + 13);
				const float Z0 = TopAt(FVector2D(FMath::Cos(A), FMath::Sin(A)) * I.EdgeRadius(A)) - 6.f;
				FVector Prev = FVector::ZeroVector;
				const int32 Segs = FMath::Max(2, int32(Len / 80.f));
				for (int32 k = 0; k <= Segs; ++k)
				{
					const float Z = Z0 - Len * k / Segs;
					const float Ak = A + 12.f * FMath::Sin(k * 0.9f + Phase) / I.EdgeRadius(A);
					const FVector2D Dk(FMath::Cos(Ak), FMath::Sin(Ak));
					const FVector P(Dk * (RimOut(I, Ak, Z, RimH, RimRows) + Thick * 0.5f + 4.f), Z);
					if (k > 0) LipB.K.Rod(VineS, Prev, P, Thick);
					if (k > 0 && bLeafy && GrassM.Num() == 4)
					{
						// Its leaves: a small clump of the turf's own grass trailing down it (cube leaves read as beads).
						const int32 Mi = (c + v + k) % 4;
						const FBox Mb = GrassM[Mi]->GetBoundingBox();
						const float Sc = (40.f + 30.f * B.Rand(c * 31 + v * 7 + k)) / FMath::Max(10.f, float(Mb.Max.Z - Mb.Min.Z));
						const FQuat Q = FQuat(FVector(-Dk.Y, Dk.X, 0.f), FMath::DegreesToRadians(150.f + 25.f * B.Rand(c * 31 + v * 7 + k + 1))) * FQuat(FVector::UpVector, 6.f * B.Rand(c * 31 + v * 7 + k + 2));
						VineLeaves[Mi].Emplace(Q, P + FVector(Dk * 4.f, 6.f), FVector(Sc));
					}
					Prev = P;
				}
			}
		}
		const int32 Roots = FMath::Clamp(int32(Perim / (bBare ? 6000.f : 3200.f)), 2, 40);
		for (int32 r = 0; r < Roots; ++r)
		{
			const float A = 2.f * PI * (r + B.Rand(r * 7 + 900)) / Roots;
			const FVector2D Dir(FMath::Cos(A), FMath::Sin(A));
			const float E = I.EdgeRadius(A);
			const float Thick = 7.f + 7.f * B.Rand(r * 7 + 901);
			const FSurf S = SkCedar(0.5f + 0.25f * B.Rand(r * 7 + 902));
			// From under the turf 60 cm in, over the lip, then down the face 1-3.5 m, thinning, one side root.
			const float Ze = TopAt(Dir * E);
			TArray<FVector> Pts;
			Pts.Add(FVector(Dir * (E - 60.f), TopAt(Dir * (E - 60.f)) - 6.f));
			Pts.Add(FVector(Dir * (E + 2.f), Ze - 4.f));
			const float Down = 100.f + 250.f * B.Rand(r * 7 + 903);
			for (int32 k = 1; k <= 3; ++k)
			{
				const float Z = Ze - Down * k / 3.f;
				const float Ak = A + 20.f * (B.Rand(r * 7 + 903 + k) - 0.5f) / E;
				Pts.Add(FVector(FVector2D(FMath::Cos(Ak), FMath::Sin(Ak)) * (RimOut(I, Ak, Z, RimH, RimRows) + Thick * 0.4f + 2.f), Z));
			}
			for (int32 k = 0; k + 1 < Pts.Num(); ++k) LipB.K.Rod(S, Pts[k], Pts[k + 1], Thick * (1.f - 0.18f * k));
			const FVector Fork = Pts[2];
			const float Af = A + 35.f / E * (B.Rand(r * 7 + 908) < 0.5f ? -1.f : 1.f);
			const FVector ForkEnd(FVector2D(FMath::Cos(Af), FMath::Sin(Af)) * (RimOut(I, Af, Fork.Z - 90.f, RimH, RimRows) + 3.f), Fork.Z - 90.f);
			LipB.K.Rod(S, Fork, ForkEnd, Thick * 0.45f);
		}
		for (int32 m = 0; m < 4 && GrassLook; ++m)
		{
			if (VineLeaves[m].Num() == 0) continue;
			UHierarchicalInstancedStaticMeshComponent* Hm = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
			Hm->SetStaticMesh(GrassM[m]);
			Hm->SetMaterial(0, GrassLook);
			Hm->SetupAttachment(GetRootComponent());
			Hm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Hm->SetCanEverAffectNavigation(false);
			Hm->SetCastShadow(false);
			Hm->SetCullDistances(0, int32(LipCull));
			Hm->RegisterComponent();
			Hm->AddInstances(VineLeaves[m], false, false, false);
		}
	}
	{
		// (the lip's blocks, culled near)
		TSet<UActorComponent*> Before(GetComponents());
		LipB.Finish();
		for (UActorComponent* Cmp : GetComponents())
		{
			if (Before.Contains(Cmp)) continue;
			if (UInstancedStaticMeshComponent* Ism = Cast<UInstancedStaticMeshComponent>(Cmp))
			{
				Ism->SetCullDistances(0, int32(LipCull));
				Ism->SetCastShadow(false);
			}
		}
	}

	// ---- the levistone keel: a beard of pale crystal on the root's lower third (the Weeping Isle's 60 m one), a crown of
	// big ones at the keel's tip (or crowded onto a broken face) that reads from the ground, cyan at night ----
	// (by day pale glass, barely lit: six-sided crystals with points; glowing 0.35 as cones, every island hung white paper
	// teeth over the land)
	const FSurf Levi = FSurf::Glass(SkSRGB(0xB4, 0xD6, 0xE8) * 0.62f, 0.05f), LeviSmall = FSurf::Glass(SkSRGB(0xA8, 0xCC, 0xE0) * 0.58f, 0.04f);
	const FSurf LeviNight = FSurf::Lit(SkSRGB(0x4F, 0xD4, 0xF0) * 0.6f, 4.f);
	const int32 Crystals = FMath::Clamp(int32(R / 260.f) + int32(I.Beard / 300.f), 6, 70);
	for (int32 k = 0; k < Crystals; ++k)
	{
		const float A = 2.f * PI * B.Rand(k * 3 + 1);
		const float Tr = (bBroken ? 0.35f : 0.55f) + (bBroken ? BreakAt - 0.35f : 0.42f) * B.Rand(k * 3 + 2);
		const FVector Base = RootAt(A, Tr) * FVector(0.92f, 0.92f, 1.f);
		const float Len = (I.Beard > 0.f ? 900.f + I.Beard * 0.45f * B.Rand(k * 5 + 4) : 450.f + 1150.f * B.Rand(k * 5 + 4)) * (0.6f + 0.4f * (1.f - Tr));
		const FVector Dir = FVector(FMath::Cos(A) * 0.35f, FMath::Sin(A) * 0.35f, -1.f).GetSafeNormal();
		const float Diam = Len * (0.16f + 0.08f * B.Rand(k * 7 + 5));
		B.K.Crystal(Levi, Base - Dir * Diam * 0.4f, Dir, Diam, Len, 360.f * B.Rand(k * 7 + 6));
		B.N.Spike(LeviNight, Base - Dir * Diam * 0.2f, Dir, Diam * 0.55f, Len * 1.03f);
		// Little ones round the big ones (a beard, not a spike).
		for (int32 j = 0; j < 2; ++j)
		{
			const FVector Side = FVector(FMath::Cos(A + 1.7f * (j ? 1 : -1)), FMath::Sin(A + 1.7f * (j ? 1 : -1)), 0.f) * Diam * 0.6f;
			B.K.Crystal(LeviSmall, Base + Side, (Dir + Side.GetSafeNormal() * 0.3f).GetSafeNormal(), Diam * 0.45f, Len * 0.45f, 360.f * B.Rand(k * 7 + j + 8));
		}
	}
	{
		// The crown at the tip: five to nine long ones, splayed; on a broken face spread over it.
		const int32 Crown = 5 + int32(B.Rand(901) * 5.f);
		const float Big = FMath::Clamp(R * 0.13f, 500.f, 2400.f);
		for (int32 c = 0; c < Crown; ++c)
		{
			const float A = 2.f * PI * (c + 0.5f * B.Rand(c + 910)) / Crown;
			const float Spread = bBroken ? I.EdgeRadius(A) * RootMul(A, BreakAt) * 0.6f * B.Rand(c + 920) : 120.f;
			const FVector Base = KeelTip + FVector(FMath::Cos(A) * Spread, FMath::Sin(A) * Spread, 150.f);
			const FVector Dir = FVector(FMath::Cos(A) * (0.25f + 0.35f * B.Rand(c + 930)), FMath::Sin(A) * (0.25f + 0.35f * B.Rand(c + 930)), -1.f).GetSafeNormal();
			const float Len = Big * (0.55f + 0.45f * B.Rand(c + 940));
			B.K.Crystal(Levi, Base, Dir, Len * 0.24f, Len, 360.f * B.Rand(c + 945));
			B.N.Spike(LeviNight, Base + Dir * 20.f, Dir, Len * 0.13f, Len * 1.02f);
		}
		if (bSecondKeel)
		{
			for (int32 c = 0; c < 3; ++c)
			{
				const float A = 2.f * PI * c / 3.f + B.Rand(c + 950);
				const FVector Dir = FVector(FMath::Cos(A) * 0.3f, FMath::Sin(A) * 0.3f, -1.f).GetSafeNormal();
				const float Len = Big * 0.6f * (0.6f + 0.4f * B.Rand(c + 960));
				B.K.Crystal(Levi, SecondTip + FVector(0, 0, 160.f), Dir, Len * 0.24f, Len, 360.f * B.Rand(c + 965));
				B.N.Spike(LeviNight, SecondTip + FVector(0, 0, 160.f) + Dir * 20.f, Dir, Len * 0.13f, Len * 1.02f);
			}
		}
	}
	// A dim cyan light under the bigger islands at night, so the keels throw a glow on their own undersides.
	if (R > 7000.f) B.Lamp(FVector(TipOff, -RimH - Depth * 0.7f), SkSRGB(0xCF, 0xE9, 0xFF), 3500.f + R * 0.15f, R * 1.4f);
	// Spore crust's cyan glow under the islands nearest the Flue (the Deepfarmers' mycelium).
	if (bNearFlue || I.bSpore)
	{
		for (int32 k = 0; k < 10; ++k)
		{
			const float A = 2.f * PI * B.Rand(k * 11 + 3);
			const float Tr = 0.1f + 0.4f * B.Rand(k * 11 + 4);
			const FVector P = RootAt(A, Tr) * FVector(0.98f, 0.98f, 1.f);
			B.Ball(P, 90.f + 110.f * B.Rand(k), SkSRGB(0x8A, 0x8A, 0x80) * 0.55f, 0.95f, 0.4f);
			B.N.Add(WRSkyLook::SkSporeGlow(4.f), FVector(90.f, 70.f, 24.f), P + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * 40.f, FRotator(0.f, FMath::RadiansToDegrees(A), 0.f), EWRLookMesh::Cylinder);
		}
	}

	// ---- water: the lagoon's basin and the still pools (swimmable; the pearl lagoon is 12 m deep) ----
	if (I.bLagoon || I.bPool)
	{
		const float WZ = I.WaterZ() - WRSkyIsles::DriftOf(I.Index).Z - C0.Z;
		const float WR = I.bLagoon ? I.RMin() * 0.74f : I.RMin() * 0.26f;
		// The water fills its basin to the shore: a fan out along the island's own outline to where the ground has risen
		// over it (0.82 of the way out for a lagoon, 0.27 for a pool), seen from above and from under it. (A disc of 0.74 the
		// short radius stood over the basin's floor where the outline runs long, a raised turquoise plate with a dark rim
		// round it, 12-06.)
		{
			FWRToolMesh& M = B.M;
			const int32 N = 96, C0i = M.Verts.Num();
			const float K = I.bLagoon ? 0.82f : 0.27f;
			const FColor Wc = FWRToolMesh::Pack(SkSRGB(0x4E, 0x7A, 0x8A) * 0.45f, 0.04f);
			M.Verts.Add(FVector(0.f, 0.f, WZ - 3.f));
			M.Normals.Add(FVector::UpVector);
			M.UVs.Add(FVector2D::ZeroVector);
			M.Colors.Add(Wc);
			for (int32 k = 0; k < N; ++k)
			{
				const float A = 2.f * PI * k / N, Rr = I.EdgeRadius(A) * K;
				M.Verts.Add(FVector(FMath::Cos(A) * Rr, FMath::Sin(A) * Rr, WZ - 3.f));
				M.Normals.Add(FVector::UpVector);
				M.UVs.Add(FVector2D(FMath::Cos(A), FMath::Sin(A)) * (Rr / 400.f));
				M.Colors.Add(Wc);
			}
			for (int32 k = 0; k < N; ++k)
			{
				const int32 P0 = C0i + 1 + k, P1 = C0i + 1 + (k + 1) % N;
				M.Tris.Append({ C0i, P1, P0, C0i, P0, P1 });
			}
		}
		{
			// The swimmable water is every machine's (the movement it gives is predicted).
			FActorSpawnParameters SP;
			SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (AWRForestWaterVolume* V = GetWorld()->SpawnActor<AWRForestWaterVolume>(AWRForestWaterVolume::StaticClass(), FTransform(Xf.GetRotation(), Xf.GetLocation()), SP))
			{
				const float Deep = I.bLagoon ? 1300.f : 300.f;
				TArray<AWRForestWaterVolume::FBox2> Boxes;
				Boxes.Add({ FVector(0, 0, WZ - Deep * 0.5f), FVector(WR * 0.72f, WR * 0.72f, Deep * 0.5f), 0.f });
				Boxes.Add({ FVector(0, 0, WZ - Deep * 0.3f), FVector(WR * 0.92f, WR * 0.5f, Deep * 0.3f), 0.f });
				Boxes.Add({ FVector(0, 0, WZ - Deep * 0.3f), FVector(WR * 0.5f, WR * 0.92f, Deep * 0.3f), 0.f });
				V->Build(Boxes);
				// The island drifts: its water rides with it, so the volume must be movable (a static one won't attach to
				// the island's moving root, and the lagoon's water stayed behind in the air).
				V->GetRootComponent()->SetMobility(EComponentMobility::Movable);
				V->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
			}
		}
	}

	// ---- the Weeping Isle's caves: a stair cut down the rim to each mouth (the third behind the middle fall, a 2 m
	// ledge), a tunnel 25 m in and a chamber 18 m across, inside the rock (dark, dripping, the ore and the cores) ----
	for (const FWRSkyIsleData::FSite& S : D.Sites)
	{
		if (S.Island != I.Id || S.Kind != TEXT("weeping_cave")) continue;
		const FVector2D L = I.Local(S.At);
		const float A = FMath::Atan2(L.Y, L.X);
		const FVector2D Out(FMath::Cos(A), FMath::Sin(A));
		const FVector2D Side(-Out.Y, Out.X);
		const float Edge = I.EdgeRadius(A);
		const float FloorZ = -1300.f;
		const FVector Mouth(Out * Edge, FloorZ);
		// The way down: the third cave's ledge runs along the face behind the fall; the others a cut stair.
		const bool bSecret = S.bSecret;
		const int32 Steps = 26;
		// (its head round the rim from the mouth, inside the island's own outline there: straight out sideways it was past the
		// edge of a round island, the top looked up there was the land's 900 m down, and the stair hung from the lip to the
		// ground, a grey line down the sky. Raven, 12-27: "strings coming down from the floating islands")
		const float Ah = A + (bSecret ? 900.f : 700.f) / FMath::Max(1000.f, Edge);
		const FVector2D Head = FVector2D(FMath::Cos(Ah), FMath::Sin(Ah)) * (I.EdgeRadius(Ah) - 160.f);
		const FVector TopLip(Head, FMath::Max(TopAt(Head), FloorZ));
		for (int32 st = 0; st < Steps; ++st)
		{
			const float T0 = float(st) / Steps, T1 = float(st + 1) / Steps;
			const FVector P0 = FMath::Lerp(TopLip, Mouth + FVector(Side * 160.f, 0.f), T0) + FVector(Out * 90.f, 0.f);
			const FVector P1 = FMath::Lerp(TopLip, Mouth + FVector(Side * 160.f, 0.f), T1) + FVector(Out * 90.f, 0.f);
			const FVector Mid = (P0 + P1) * 0.5f;
			const float W = bSecret ? 200.f : 160.f;
			B.K.Add(SkRimStone(I.Zone, 0.9f), FVector(FVector::Dist2D(P0, P1) + 20.f, W, 40.f), Mid - FVector(0, 0, 20.f), FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(P1.Y - P0.Y, P1.X - P0.X)), 0.f));
			B.Box(Mid - FVector(0, 0, 20.f), FVector(FVector::Dist2D(P0, P1) * 0.5f + 10.f, W * 0.5f, 20.f), FRotator(FMath::RadiansToDegrees(FMath::Atan2(P1.Z - P0.Z, FVector::Dist2D(P0, P1))) * -1.f, FMath::RadiansToDegrees(FMath::Atan2(P1.Y - P0.Y, P1.X - P0.X)), 0.f));
			// A chain handrail on iron pins on the drop side (Kitewright work; the secret ledge has none).
			if (!bSecret && st % 4 == 0)
			{
				const FVector Pin = Mid + FVector(Out * (W * 0.5f - 10.f), 0.f);
				B.K.Rod(WRSkyLook::SkChainIron(), Pin, Pin + FVector(0, 0, 100.f), 5.f);
				const float T2 = FMath::Min(1.f, float(st + 4) / Steps);
				const FVector Pin2 = FMath::Lerp(TopLip, Mouth + FVector(Side * 160.f, 0.f), T2) + FVector(Out * (90.f + W * 0.5f - 10.f), 0.f);
				B.Line(Pin + FVector(0, 0, 95.f), Pin2 + FVector(0, 0, 95.f), 2.2f, 18.f, WRSkyLook::SkChainC());
			}
		}
		// The tunnel and the chamber: floor, walls, ceiling (rock blocks with collision), dripping, dark.
		const float TunnelLen = 2500.f;
		for (int32 t = 0; t < 10; ++t)
		{
			const float D0 = Edge - TunnelLen * float(t) / 10.f - 60.f;
			const FVector P(Out * D0, FloorZ);
			const FRotator Rot(0.f, FMath::RadiansToDegrees(A), 0.f);
			const float Wob = 40.f * N2(float(t), float(S.Cave), I.Seed);
			B.K.Add(SkRimStone(I.Zone, 0.65f), FVector(270.f, 560.f, 60.f), P - FVector(0, 0, 30.f), Rot);
			B.Box(P - FVector(0, 0, 30.f), FVector(140.f, 280.f, 30.f), Rot);
			for (int32 sd = -1; sd <= 1; sd += 2)
			{
				B.K.Add(SkRimStone(I.Zone, 0.55f), FVector(270.f, 80.f, 520.f), P + FVector(Side * (300.f + Wob) * sd, 250.f), Rot);
				B.Box(P + FVector(Side * (300.f + Wob) * sd, 250.f), FVector(140.f, 40.f, 260.f), Rot);
			}
			B.K.Add(SkRimStone(I.Zone, 0.5f), FVector(270.f, 640.f, 80.f), P + FVector(0, 0, 500.f + Wob), Rot);
			B.Box(P + FVector(0, 0, 500.f + Wob), FVector(140.f, 320.f, 40.f), Rot);
		}
		const FVector Ch(Out * (Edge - TunnelLen - 900.f), FloorZ);
		for (int32 w = 0; w < 14; ++w)
		{
			const float Wa = 2.f * PI * w / 14.f;
			const FVector2D Wd(FMath::Cos(Wa), FMath::Sin(Wa));
			// Leave the side the tunnel comes in by open.
			if (FVector2D::DotProduct(Wd, Out) > 0.93f) continue;
			const FVector P = Ch + FVector(Wd * 950.f, 300.f);
			B.K.Add(SkRimStone(I.Zone, 0.5f), FVector(80.f, 460.f, 700.f), P, FRotator(0.f, FMath::RadiansToDegrees(Wa), 0.f));
			B.Box(P, FVector(40.f, 230.f, 350.f), FRotator(0.f, FMath::RadiansToDegrees(Wa), 0.f));
		}
		B.K.Disc(SkRimStone(I.Zone, 0.6f), Ch - FVector(0, 0, 30.f), FVector::UpVector, 2000.f, 60.f);
		B.Box(Ch - FVector(0, 0, 30.f), FVector(980.f, 980.f, 30.f));
		B.K.Disc(SkRimStone(I.Zone, 0.45f), Ch + FVector(0, 0, 680.f), FVector::UpVector, 2000.f, 80.f);
		B.Box(Ch + FVector(0, 0, 680.f), FVector(980.f, 980.f, 40.f));
		// Its levistone cores glow from the walls; a drip loop; the third cave's Hushwing nest (SKY 2.8).
		for (int32 c = 0; c < 6; ++c)
		{
			const float Wa = A + PI + (c - 2.5f) * 0.55f;
			const FVector P = Ch + FVector(FVector2D(FMath::Cos(Wa), FMath::Sin(Wa)) * 900.f, 120.f + 260.f * B.Rand(c + 40));
			B.K.Spike(SkLevistone(0.8f), P, FVector(-FMath::Cos(Wa), -FMath::Sin(Wa), 0.3f).GetSafeNormal(), 60.f, 160.f);
			B.N.Spike(SkLiftGlow(5.f), P, FVector(-FMath::Cos(Wa), -FMath::Sin(Wa), 0.3f).GetSafeNormal(), 34.f, 168.f);
		}
		B.Lamp(Ch + FVector(0, 0, 250.f), SkSRGB(0xCF, 0xE9, 0xFF), 900.f, 1600.f);
		B.Loop(TEXT("sky.caveDrip"), Ch + FVector(0, 0, 600.f));
		if (bSecret)
		{
			const FVector Nest = Ch + FVector(-Out * 700.f, 0.f);
			for (int32 n = 0; n < 9; ++n) B.Limb(Nest + FVector(FMath::Cos(n * 0.7f) * 120.f, FMath::Sin(n * 0.7f) * 120.f, 10.f), Nest + FVector(FMath::Cos(n * 0.7f + 2.4f) * 120.f, FMath::Sin(n * 0.7f + 2.4f) * 120.f, 30.f), 6.f, 5.f, WRForestLook::BarkC(), 5);
		}
	}
	B.Finish();
}
