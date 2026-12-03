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
// one ground-material mesh with collision (walking off the lip is a real fall); the grass, roots, vines and crystals are
// look blocks (day: pale glass; night: lit cores).

#include "WRSkyWorld.h"
#include "WRSkyIsleTypes.h"
#include "WRSkyLook.h"
#include "WRForestHazards.h"
#include "WRLand.h"
#include "WRTuning.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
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
		void Quad(int32 A, int32 B, int32 C2, int32 D) { T.Append({ A, B, C2, A, C2, D }); }
	};

	/** The top's colour at a world point: the zone's turf, the kind's dressing (beds, paving, bone-white shore, wet grey),
	 *  rock showing at the lip, spore crust near the Flue. Alpha carries 1 - roughness for M_LandGround. */
	FLinearColor TopColour(const FWRSkyIsleData::FIsland& I, const FVector& W, float Rho, float Slope, bool bNearFlue)
	{
		const float Nz = N2(W.X / 900.f, W.Y / 900.f, I.Seed) * 0.5f + 0.5f;
		const float Fine = N2(W.X / 140.f, W.Y / 140.f, I.Seed + 7) * 0.5f + 0.5f;
		FLinearColor Turf = FMath::Lerp(SkSRGB(0x8F, 0xA7, 0x7A), SkSRGB(0x9D, 0xB5, 0x9A), Nz);     // wind-combed silver-green
		float Rough = 0.9f;
		switch (I.Zone)
		{
		case '2': Turf = FMath::Lerp(SkSRGB(0x86, 0xA8, 0x6A), SkSRGB(0xB9, 0xA5, 0x5A), Nz * 0.45f); break;   // moss gold
		case '3': Turf = FMath::Lerp(SkSRGB(0x8E, 0x9A, 0x78), SkSRGB(0xB7, 0xB3, 0xAA), 0.35f + 0.4f * Nz); break;  // thin grass on granite
		case '4': Turf = FMath::Lerp(SkSRGB(0x9A, 0xAE, 0x8A), SkSRGB(0xD8, 0xD6, 0xCC), 0.25f * Nz); break;   // cold, short
		case '5': Turf = FMath::Lerp(SkSRGB(0x6E, 0x7A, 0x66), SkSRGB(0x7E, 0x86, 0x7E), Nz); Rough = 0.6f; break; // wet grey
		default: break;
		}
		FLinearColor Col = Turf;
		if (I.Kind == TEXT("rock")) Col = FMath::Lerp(SkSRGB(0xB7, 0xB3, 0xAA), Turf, 0.35f * Fine);
		if (I.Kind == TEXT("temple"))
		{
			// White paving in 1.8 m slabs with dark joints, grass in the cracks toward the rim.
			const float Jx = FMath::Abs(FMath::Fmod(W.X + 100000.f, 180.f) - 90.f), Jy = FMath::Abs(FMath::Fmod(W.Y + 100000.f, 180.f) - 90.f);
			const bool bJoint = Jx > 85.f || Jy > 85.f;
			Col = Rho < 0.82f ? (bJoint ? SkSRGB(0x8E, 0x8A, 0x80) : FMath::Lerp(SkSRGB(0xF0, 0xED, 0xE6), SkSRGB(0xD8, 0xD3, 0xC8), Fine)) : FMath::Lerp(Turf, SkSRGB(0xE9, 0xE4, 0xD8), 0.4f * Fine);
			Rough = 0.75f;
		}
		if (I.Kind == TEXT("garden") || I.Terraces > 0)
		{
			// Old beds gone wild: flax-blue drifts and cloudberry amber in rows along the terraces.
			const float Row = FMath::Abs(FMath::Sin(Rho * 40.f));
			if (Row > 0.86f) Col = FMath::Lerp(Col, SkSRGB(0x6F, 0x8F, 0xC9), 0.55f * Nz);
			else if (Row < 0.12f && Fine > 0.6f) Col = FMath::Lerp(Col, SkSRGB(0xE0, 0xA0, 0x40), 0.45f);
		}
		if (I.bLagoon && Rho > 0.62f && Rho < 0.8f) Col = FMath::Lerp(Col, SkSRGB(0xE8, 0xE2, 0xD8), 0.75f);   // the bone-white ring
		// Bare granite through the turf where it's steep and at the lip (the turf overhangs it).
		const float Rock = FMath::Clamp((Slope - 0.45f) * 2.5f, 0.f, 1.f) + FMath::Clamp((Rho - 0.95f) * 12.f, 0.f, 0.6f);
		Col = FMath::Lerp(Col, SkRimColour(I.Zone, Fine), FMath::Clamp(Rock, 0.f, 1.f));
		if (bNearFlue || I.bSpore)
		{
			// The spore crust: grey over everything nearest the Flue, cyan specks.
			Col = FMath::Lerp(Col, SkSRGB(0x8A, 0x8A, 0x80), I.bSpore ? 0.7f : 0.3f);
			if (Fine > 0.93f) Col = SkSRGB(0x39, 0xE6, 0xC2) * 0.6f;
		}
		Col.A = 1.f - Rough;
		return Col;
	}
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

	FMeshOut Top, Rim;
	// ---- the top: a polar grid out to the outline (rings close in at the lip, where the roll-over is) ----
	const int32 NR = FMath::Clamp(int32(R / 500.f), 10, 44);
	const int32 NS = FMath::Clamp(int32(2.f * PI * R / 450.f), 40, 180);
	auto RhoAt = [NR](int32 k) { const float t = float(k) / NR; return 1.f - FMath::Square(1.f - t) * 0.6f - (1.f - t) * 0.4f; };
	auto LocalAt = [&](float A, float Rho) { return FVector2D(FMath::Cos(A), FMath::Sin(A)) * I.EdgeRadius(A) * Rho; };
	auto WorldOf = [&](const FVector2D& L) { const FVector2D W = I.World2D(L) - FVector2D(WRSkyIsles::DriftOf(I.Index)); return FVector(W.X, W.Y, 0.f); };
	auto TopAt = [&](const FVector2D& L) { const FVector W = WorldOf(L); return I.TopZ(W + WRSkyIsles::DriftOf(I.Index)) - WRSkyIsles::DriftOf(I.Index).Z - C0.Z; };
	{
		const FVector2D L0(0, 0);
		const FVector W = WorldOf(L0);
		Top.Add(FVector(0, 0, TopAt(L0)), FVector::UpVector, TopColour(I, W, 0.f, 0.f, bNearFlue), W + FVector(0, 0, C0.Z));
	}
	TArray<TArray<int32>> TopRings;
	for (int32 k = 1; k <= NR; ++k)
	{
		TArray<int32>& Row = TopRings.AddDefaulted_GetRef();
		const float Rho = RhoAt(k);
		for (int32 s = 0; s < NS; ++s)
		{
			const float A = 2.f * PI * s / NS;
			const FVector2D L = LocalAt(A, Rho);
			const float Z = TopAt(L);
			// Normal from the surface's slope (a cross of two small steps).
			const FVector2D Dx(60.f, 0.f), Dy(0.f, 60.f);
			const FVector Tx(120.f, 0.f, TopAt(L + Dx) - TopAt(L - Dx)), Ty(0.f, 120.f, TopAt(L + Dy) - TopAt(L - Dy));
			const FVector Nrm = FVector::CrossProduct(Tx, Ty).GetSafeNormal();
			const FVector W = WorldOf(L);
			Row.Add(Top.Add(FVector(L.X, L.Y, Z), Nrm, TopColour(I, W, Rho, 1.f - Nrm.Z, bNearFlue), W + FVector(0, 0, C0.Z + Z)));
		}
	}
	for (int32 s = 0; s < NS; ++s) Top.T.Append({ 0, TopRings[0][(s + 1) % NS], TopRings[0][s] });
	for (int32 k = 0; k + 1 < TopRings.Num(); ++k)
	{
		for (int32 s = 0; s < NS; ++s)
		{
			const int32 S1 = (s + 1) % NS;
			Top.Quad(TopRings[k][s], TopRings[k][S1], TopRings[k + 1][S1], TopRings[k + 1][s]);
		}
	}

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
	const auto RootZ = [&](float A, float Tr)
	{
		if (bBroken && Tr > BreakAt) return -RimH - Depth * (BreakAt + (Tr - BreakAt) * 0.1f) - Depth * 0.035f * (0.5f + 0.5f * N2(A * 5.f, Tr * 3.f, I.Seed + 31));
		return -RimH - Depth * Tr;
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
			const float Zr = r == 0 ? TopAt(Dir * I.EdgeRadius(A)) : Z;
			const FVector W = WorldOf(L) + FVector(0, 0, C0.Z + Zr);
			const float Fine = N2(W.X / 120.f, W.Z / 120.f, I.Seed + 3) * 0.5f + 0.5f;
			FLinearColor Col = Strata(A, Zr, Fine);
			if (bNearFlue || I.bSpore) Col = FMath::Lerp(Col, SkSRGB(0x8A, 0x8A, 0x80), I.bSpore ? 0.4f : 0.2f);
			Col.A = 0.12f;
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
			Col.A = 0.1f;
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
				Col.A = 0.1f;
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

	UMaterialInterface* Ground = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_LandGround.M_LandGround"));
	const float Cull = WRTune(TEXT("skyWorld.islandCull"), 0.f);
	for (FMeshOut* Out : { &Top, &Rim })
	{
		UProceduralMeshComponent* P = NewObject<UProceduralMeshComponent>(this);
		P->SetupAttachment(GetRootComponent());
		// (an island someone wakes on is cooked at once: its collision is there before their pawn is)
		P->bUseAsyncCooking = !bCookNow;
		P->SetCollisionProfileName(TEXT("BlockAll"));
		P->SetCollisionObjectType(ECC_WorldStatic);
		P->SetCanEverAffectNavigation(false);
		P->CreateMeshSection_LinearColor(0, Out->V, Out->T, Out->N, Out->UV, Out->C, Out->Tan, true);
		if (Ground && !bServer) P->SetMaterial(0, Ground);
		if (Cull > 0.f) P->SetCullDistance(Cull);
		P->RegisterComponent();
	}

	// ---- the lip: grass over the edge, roots and vines down the rim (looks, no collision) ----
	WRForestLook::FBuild B(this, 0.f);
	{
		FLinearColor Turf = SkSRGB(0x8F, 0xA7, 0x7A);
		switch (I.Zone)
		{
		case '2': Turf = SkSRGB(0x86, 0xA8, 0x6A); break;
		case '3': Turf = SkSRGB(0x8E, 0x9A, 0x78); break;
		case '4': Turf = SkSRGB(0x9A, 0xAE, 0x8A); break;
		case '5': Turf = SkSRGB(0x6E, 0x7A, 0x66); break;
		default: break;
		}
		const bool bBare = I.Kind == TEXT("rock") || I.Kind == TEXT("temple");
		const float Perim = 2.f * PI * R;
		const int32 Tufts = FMath::Clamp(int32(Perim / (bBare ? 700.f : 320.f)), 12, 130);
		for (int32 t = 0; t < Tufts; ++t)
		{
			const float A = 2.f * PI * (t + 0.6f * B.Rand(t * 5 + 700)) / Tufts;
			const FVector2D Dir(FMath::Cos(A), FMath::Sin(A));
			const float E = I.EdgeRadius(A);
			const FVector At(Dir * (E + 10.f), TopAt(Dir * E) - 25.f);
			for (int32 b = 0; b < 3; ++b)
			{
				// Blades over the lip, combed down by their own weight and outward.
				const FVector Hang = FVector(Dir * (0.5f + 0.3f * B.Rand(t * 7 + b)), -1.f).GetSafeNormal();
				const FVector Side(-Dir.Y * (b - 1) * 14.f, Dir.X * (b - 1) * 14.f, 0.f);
				B.K.Spike(FSurf::Cloth(Turf * (0.42f + 0.12f * B.Rand(t + b * 31))), At + Side, Hang, 10.f, 45.f + 75.f * B.Rand(t * 11 + b));
			}
		}
		const int32 Vines = FMath::Clamp(int32(Perim / (bBare ? 2400.f : 1100.f)), 4, 44);
		for (int32 v = 0; v < Vines; ++v)
		{
			const float A = 2.f * PI * (v + B.Rand(v * 3 + 800)) / Vines;
			const FVector2D Dir(FMath::Cos(A), FMath::Sin(A)), Sd(-Dir.Y, Dir.X);
			const float E = I.EdgeRadius(A) * 1.012f + 30.f;
			// Roots of the turf (brown, thicker) or vines (grey-green), down the rim face and some on into the air.
			const bool bRoot = B.Rand(v * 3 + 801) < 0.5f;
			const FSurf S = bRoot ? SkCedar(0.55f + 0.2f * B.Rand(v)) : FSurf::Cloth(FMath::Lerp(Turf, SkSRGB(0x6B, 0x6E, 0x5E), 0.5f) * 0.42f);
			const float Thick = bRoot ? 8.f + 8.f * B.Rand(v * 3 + 802) : 4.f + 3.f * B.Rand(v * 3 + 803);
			const float Len = RimH * (0.6f + 1.1f * B.Rand(v * 3 + 804));
			FVector P(Dir * E, TopAt(Dir * I.EdgeRadius(A)) - 40.f);
			for (int32 g = 0; g < 3; ++g)
			{
				const FVector Q = P + FVector(Dir * (g == 0 ? 25.f : 8.f) + Sd * 60.f * (B.Rand(v * 9 + g) - 0.5f), -Len / 3.f);
				B.K.Rod(S, P, Q, Thick * (1.f - 0.25f * g));
				P = Q;
			}
		}
	}

	// ---- the levistone keel: a beard of pale crystal on the root's lower third (the Weeping Isle's 60 m one), a crown of
	// big ones at the keel's tip (or crowded onto a broken face) that reads from the ground, cyan at night ----
	const FSurf Levi = FSurf::Glass(SkSRGB(0xC6, 0xE2, 0xF0) * 0.7f, 0.35f), LeviSmall = FSurf::Glass(SkSRGB(0xB8, 0xD8, 0xEA) * 0.64f, 0.3f);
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
		B.K.Spike(Levi, Base - Dir * Diam * 0.4f, Dir, Diam, Len);
		B.N.Spike(LeviNight, Base - Dir * Diam * 0.2f, Dir, Diam * 0.55f, Len * 1.03f);
		// Little ones round the big ones (a beard, not a spike).
		for (int32 j = 0; j < 2; ++j)
		{
			const FVector Side = FVector(FMath::Cos(A + 1.7f * (j ? 1 : -1)), FMath::Sin(A + 1.7f * (j ? 1 : -1)), 0.f) * Diam * 0.6f;
			B.K.Spike(LeviSmall, Base + Side, (Dir + Side.GetSafeNormal() * 0.3f).GetSafeNormal(), Diam * 0.45f, Len * 0.45f);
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
			B.K.Spike(Levi, Base, Dir, Len * 0.24f, Len);
			B.N.Spike(LeviNight, Base + Dir * 20.f, Dir, Len * 0.13f, Len * 1.02f);
		}
		if (bSecondKeel)
		{
			for (int32 c = 0; c < 3; ++c)
			{
				const float A = 2.f * PI * c / 3.f + B.Rand(c + 950);
				const FVector Dir = FVector(FMath::Cos(A) * 0.3f, FMath::Sin(A) * 0.3f, -1.f).GetSafeNormal();
				const float Len = Big * 0.6f * (0.6f + 0.4f * B.Rand(c + 960));
				B.K.Spike(Levi, SecondTip + FVector(0, 0, 160.f), Dir, Len * 0.24f, Len);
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
		B.K.Disc(WRSkyLook::SkLagoonWater(), FVector(0, 0, WZ - 3.f), FVector::UpVector, WR * 2.f, 6.f);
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
		const FVector TopLip(Out * (Edge - 120.f) + Side * (bSecret ? 900.f : 700.f), TopAt(Out * (Edge - 120.f) + Side * (bSecret ? 900.f : 700.f)));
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
