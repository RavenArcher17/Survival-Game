// The Fungal caverns' surface scenery (cooks/biome-fungal.md 2.1-2.4, 2.20; cooks/build-biome-fungal.md 2.5): the camps on
// their sinkhole rims with the newcomers' wrecks in the coves below, the surface landmarks (the Ancestor Cap over the
// Great Doline and the Breath, the Kneeling Titan, the Ring of Caps), the six descents and their ways down, the hand
// sites S1-S8, the surface kit and the plateau's juniper, boulders and tufts. Every piece answers why it's here, what it
// connects to and how it meets what it touches (build cook 2.5). The caverns' furniture is in WRFungalSceneryCaves.cpp;
// the dispatch is at the end of this file.

#include "WRFungalWorld.h"
#include "WRFungalLook.h"
#include "WRFungalTypes.h"
#include "Wildreach.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "EngineUtils.h"
#include "WRCaveBuild.h"
#include "WRCaveSkin.h"

namespace WRFungalSurf
{
	using namespace WRFungalLook;
	using FData = FWRFungalData;

	const FData::FSite* SiteOf(const AWRFungalScenery* A) { return FData::Get().FindSite(A->SiteId); }

	/** A helical way down a round shaft's wall (D1's path cut in the doline, D3's rope-and-plank stair hung on bronze pins,
	 *  D6's ledge, D4's shelves): from local height Z1 at angle A0 down to Z0, R from the axis, Width wide, Slope (rise
	 *  over run). Every segment is walkable collision; the look by Style (0 carved ledge, 1 planks on pins, 2 shelf fungus
	 *  steps). Returns the angle it ends at.
	 *  Embed >= 0: R is only where to look; each point's distance from the axis is the rock's own wall there (where the
	 *  caverns' Air crosses 0, out along that angle at that height) plus Embed (how far its outer edge goes into the rock).
	 *  On a circle of the nominal radius, the doline's wall (its 5% bulges and 35 cm knobbling) swallowed the Garden
	 *  Doline's treads in some places and left them hanging 2 m off it in others: white slabs dotted over the wall, the
	 *  path's top a slab sticking out over the drop. */
	float Helix(FFg& F, const FVector& Axis, float R, float Z0, float Z1, float A0, float Width, float Slope, int32 Style, int32 Seed, TArray<FVector>* OutTurns = nullptr, float Embed = -1.f)
	{
		const float Seg = Style == 2 ? 360.f : 300.f;
		const float Drop = Style == 2 ? 140.f : Seg * Slope;
		const FData& D = FData::Get();
		const auto RAt = [&](float Ang, float Zl) -> float
		{
			if (Embed < 0.f) return R;
			const FVector Dir(FMath::Cos(Ang), FMath::Sin(Ang), 0.f);
			const auto AirAt = [&](float r) { return D.Air(F.B.T.TransformPosition(Axis + Dir * r + FVector(0.f, 0.f, Zl))); };
			float Lo = FMath::Max(50.f, R - 800.f), Hi = R + 800.f;
			if (AirAt(Lo) >= 0.f || AirAt(Hi) <= 0.f) return R;
			for (int32 k = 0; k < 14; ++k) { const float M = 0.5f * (Lo + Hi); (AirAt(M) < 0.f ? Lo : Hi) = M; }
			return 0.5f * (Lo + Hi) + Embed;
		};
		float A = A0, Z = Z1;
		int32 i = 0;
		float Turned = 0.f;
		float Ra = RAt(A, Z);
		while (Z > Z0 + 1.f && i < 2000)
		{
			const float DA = Seg / Ra;
			const float Zn = FMath::Max(Z0, Z - Drop);
			const float Rb = RAt(A + DA, Zn);
			const FVector P0 = Axis + FVector(FMath::Cos(A) * Ra, FMath::Sin(A) * Ra, Z);
			const FVector P1 = Axis + FVector(FMath::Cos(A + DA) * Rb, FMath::Sin(A + DA) * Rb, Zn);
			const FVector In0 = FVector(-FMath::Cos(A), -FMath::Sin(A), 0.f);
			if (Style == 2)
			{
				// A bracket fungus every step: you drop (or jump) shelf to shelf.
				Shelf(F, P1 + In0 * -0.f, In0, Width, true, (i % 3) == 0, Seed + i);
			}
			else
			{
				const FVector Mid = (P0 + P1) * 0.5f;
				const FVector Out = -FVector(FMath::Cos(A + DA * 0.5f), FMath::Sin(A + DA * 0.5f), 0.f);
				F.B.SegBox(P0 + Out * (Width * 0.5f) - FVector(0, 0, 18.f), P1 + Out * (Width * 0.5f) - FVector(0, 0, 18.f), Width * 0.5f, 18.f);
				if (Style == 0)
				{
					// A ledge cut into the rock: a rough stone tread, its lip worn, a knee-high parapet on the drop side that holds
					// you (12-05: a kerb every other step, drawn only, and a walker stepped over the edge of the Garden Doline).
					F.B.K.Add(Limestone(0.95f + 0.1f * FgH(Seed, i)), FVector((P1 - P0).Size2D() + 20.f, Width, 36.f), Mid + Out * (Width * 0.5f) - FVector(0, 0, 18.f), FRotator(FMath::RadiansToDegrees(FMath::Atan2(Zn - Z, Seg)), FMath::RadiansToDegrees(A + DA * 0.5f) + 90.f, 0.f));
					F.B.K.Add(Carved(0.8f + 0.1f * FgH(Seed, i + 300)), FVector((P1 - P0).Size2D() + 12.f, 26.f, 64.f), Mid + Out * (Width - 10.f) + FVector(0, 0, 20.f), FRotator(FMath::RadiansToDegrees(FMath::Atan2(Zn - Z, Seg)), FMath::RadiansToDegrees(A + DA * 0.5f) + 90.f, 0.f));
					F.B.SegBox(P0 + Out * (Width - 10.f) + FVector(0, 0, 45.f), P1 + Out * (Width - 10.f) + FVector(0, 0, 45.f), 13.f, 55.f);
				}
				else
				{
					// Planks across two rope stringers, hung on bronze pins driven into the wall every segment.
					for (int32 p = 0; p < 6; ++p)
					{
						const FVector Q = FMath::Lerp(P0, P1, (p + 0.5f) / 6.f) + Out * (Width * 0.5f);
						F.B.K.Add(OldWood(0.9f + 0.2f * FgH(Seed, i * 6 + p)), FVector(36.f, Width, 6.f), Q - FVector(0, 0, 4.f), FRotator(0.f, FMath::RadiansToDegrees(A + DA * (p + 0.5f) / 6.f) + 90.f, 0.f));
					}
					F.B.K.Rod(Bronze(), P0 + FVector(0, 0, -10.f), P0 - In0 * 0.f + Out * 10.f + FVector(0, 0, -10.f), 6.f);
					F.B.Line(P0 + Out * Width + FVector(0, 0, 90.f), P1 + Out * Width + FVector(0, 0, 90.f), 2.2f, 20.f, RopeC());
					// (the rope holds: a rail under it, 12-05)
					F.B.SegBox(P0 + Out * (Width - 4.f) + FVector(0, 0, 50.f), P1 + Out * (Width - 4.f) + FVector(0, 0, 50.f), 5.f, 50.f);
					F.B.K.Rod(Timber(), P0 + Out * Width - FVector(0, 0, 4.f), P0 + Out * Width + FVector(0, 0, 92.f), 6.f);
				}
			}
			Turned += DA;
			if (OutTurns && Turned > 2.f * PI) { OutTurns->Add(P1); Turned = 0.f; }
			A += DA;
			Z = Zn;
			Ra = Rb;
			++i;
		}
		return A;
	}

	/** A castaway's boat on its side in a cove (world-map newcomer rule: newer rope and canvas than any ruin). */
	void Wreck(FFg& F, const FVector& At, float Yaw, int32 Seed)
	{
		const FRotator R(0.f, Yaw, 16.f);
		const auto P = [&](float X, float Y, float Z) { return At + R.RotateVector(FVector(X, Y, Z)); };
		const float Len = 860.f, Beam = 250.f;
		F.B.K.Rod(Tarred(), P(-Len * 0.5f, 0.f, 20.f), P(Len * 0.5f, 0.f, 20.f), 22.f, true);
		F.B.K.Rod(Tarred(), P(Len * 0.5f, 0.f, 20.f), P(Len * 0.5f + 60.f, 0.f, 200.f), 18.f, true);
		F.B.K.Rod(Tarred(), P(-Len * 0.5f, 0.f, 20.f), P(-Len * 0.5f - 30.f, 0.f, 180.f), 18.f, true);
		for (int32 i = 0; i < 9; ++i)
		{
			const float X = -Len * 0.42f + i * (Len * 0.84f / 8.f);
			const float W = Beam * 0.5f * FMath::Sin(PI * (0.15f + 0.7f * i / 8.f));
			for (const float S : { -1.f, 1.f })
			{
				if (FgH(Seed, i) > 0.65f && S > 0.f) continue;
				F.B.K.Rod(Timber(0.8f), P(X, 0.f, 25.f), P(X, S * W * 0.85f, 70.f), 12.f, true);
				F.B.K.Rod(Timber(0.8f), P(X, S * W * 0.85f, 70.f), P(X, S * W, 170.f), 12.f, true);
			}
		}
		for (int32 s = 0; s < 4; ++s) F.B.K.Add(Timber(0.95f + 0.1f * FgH(Seed, s + 20)), FVector(Len * (0.8f - 0.08f * s), 4.f, 32.f), P(0.f, -Beam * 0.5f * (0.6f + 0.1f * s), 45.f + s * 34.f), R + FRotator(0.f, 0.f, -20.f + s * 8.f));
		F.B.K.Rod(Timber(1.1f), P(80.f, 0.f, 20.f), P(80.f, -30.f, 250.f), 14.f);
		F.B.K.Rod(FSurf::Cloth(Rgb(156, 132, 96) * 0.5f), P(80.f, -30.f, 240.f), P(Len * 0.5f + 40.f, 0.f, 190.f), 1.5f);
		const FVector Oa = At + FRotator(0.f, Yaw, 0.f).RotateVector(FVector(-100.f, 330.f, 0.f));
		F.B.K.Rod(OldWood(), Oa, Oa + FVector(0, 0, 160.f), 6.f);
		F.B.K.Add(Sailcloth(), FVector(300.f, 4.f, 220.f), Oa + FRotator(0.f, Yaw, 0.f).RotateVector(FVector(0.f, -90.f, 70.f)), FRotator(0.f, Yaw, -52.f));
		F.B.SegBox(P(-Len * 0.5f, 0.f, 60.f), P(Len * 0.5f, 0.f, 60.f), Beam * 0.4f, 60.f);
	}

	/** A camp fire on its stone ring with the bedrolls round it (lit at night: the camp's light). */
	void Fire(FFg& F, const FVector& At, int32 Seed)
	{
		for (int32 s = 0; s < 9; ++s)
		{
			const float A = 2.f * PI * s / 9.f;
			F.B.Rock(s, FVector(32.f, 28.f, 20.f), At + FVector(FMath::Cos(A) * 62.f, FMath::Sin(A) * 62.f, 0.f), FRotator(0.f, FMath::RadiansToDegrees(A), 0.f), Rgb(150, 146, 134) * 0.6f, false, 6.f);
		}
		for (int32 l = 0; l < 4; ++l) F.B.K.Rod(Tarred(0.9f), At + FVector(FMath::Cos(l * 1.6f) * 40.f, FMath::Sin(l * 1.6f) * 40.f, 6.f), At + FVector(0, 0, 26.f), 9.f);
		F.B.N.Add(HearthGlow(1.2f), FVector(50.f, 50.f, 14.f), At + FVector(0, 0, 10.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		F.B.Lamp(At + FVector(0, 0, 80.f), FireLight(), 4200.f, 1500.f);
		F.B.Loop(TEXT("world.campfire_smoke"), At + FVector(0, 0, 60.f));
		for (int32 b = 0; b < 2; ++b)
		{
			const float A = 1.2f + b * 2.4f;
			F.B.K.Add(FSurf::Cloth(Rgb(120, 96, 70) * 0.45f), FVector(190.f, 80.f, 12.f), At + FVector(FMath::Cos(A) * 190.f, FMath::Sin(A) * 190.f, 6.f), FRotator(0.f, FMath::RadiansToDegrees(A) + 90.f, 0.f));
		}
	}

	void Camp(FFg& F, AWRFungalScenery* A)
	{
		const FData::FSite* S = SiteOf(A);
		if (!S) return;
		const int32 Sd = int32(GetTypeHash(A->SiteId) % 997u);
		// The camp on the rim of its sinkhole (the bowl glows at night: a cap meadow in its floor), facing the cove's gully.
		Fire(F, F.B.At(0.f, 0.f), Sd);
		// A driftwood lean-to with sailcloth over it, a sea chest, a water skin on a post.
		const FVector Le = F.B.At(-260.f, 180.f);
		F.B.K.Rod(Drift(), Le, Le + FVector(0, 0, 210.f), 9.f);
		F.B.K.Rod(Drift(), Le + FVector(0, 300.f, 0.f), Le + FVector(0, 300.f, 210.f), 9.f);
		F.B.K.Rod(Drift(), Le + FVector(0, 0, 210.f), Le + FVector(0, 300.f, 210.f), 8.f);
		F.B.K.Add(Sailcloth(), FVector(240.f, 330.f, 3.f), Le + FVector(-100.f, 150.f, 120.f), FRotator(-52.f, 0.f, 0.f));
		F.B.K.Add(Timber(0.9f), FVector(90.f, 54.f, 50.f), F.B.At(-160.f, -150.f, 25.f), FRotator(0.f, 20.f, 0.f));
		F.B.K.Add(Bronze(0.7f), FVector(92.f, 6.f, 6.f), F.B.At(-160.f, -150.f, 50.f), FRotator(0.f, 20.f, 0.f));
		F.B.Box(F.B.At(-160.f, -150.f, 25.f), FVector(45.f, 27.f, 25.f), FRotator(0.f, 20.f, 0.f));
		// The waymark at the bowl's lip: a glow-cap ring; the bowl's floor: a cap meadow (caps and ferns, glowing at night).
		if (S->Bowl.Z > 0.f)
		{
			const FVector Bowl = F.B.Local(FVector(S->Bowl.X, S->Bowl.Y, 0.f));
			const FVector Lip = Bowl + (FVector(0, 0, 0) - Bowl).GetSafeNormal2D() * (S->Bowl.Z * 0.95f);
			GlowRing(F, F.B.At(Lip.X, Lip.Y), Sd);
			for (int32 c = 0; c < 22; ++c)
			{
				const float Aa = 2.f * PI * FgH(Sd, c), Rr = S->Bowl.Z * 0.75f * FMath::Sqrt(FgH(Sd, c + 40));
				const FVector P = F.B.At(Bowl.X + FMath::Cos(Aa) * Rr, Bowl.Y + FMath::Sin(Aa) * Rr);
				if (c % 3 == 0) F.B.Tree(TEXT("fern"), c, P, 70.f + 40.f * FgH(Sd, c + 7), FRotator(0.f, FgH(Sd, c + 9) * 360.f, 0.f), 0.f);
				else Mushroom(F, P, FVector::UpVector, 18.f + 30.f * FgH(Sd, c + 11), 10.f + 14.f * FgH(Sd, c + 13), c % 3 == 1 ? ECap::Honey : ECap::Glowcap, 0.55f, Sd + c, false);
			}
			F.B.Lamp(F.B.At(Bowl.X, Bowl.Y, 120.f), CyanC(), 900.f, S->Bowl.Z * 2.4f);
		}
		// The cove below: the wreck on the shingle, its timbers and a chest washed up by it.
		if (!S->Cove.IsZero())
		{
			const FVector C = F.B.Local(S->Cove);
			const FVector Wr = C + FVector(0, 0, 40.f);
			Wreck(F, Wr, FMath::RadiansToDegrees(FMath::Atan2(-C.Y, -C.X)) + 70.f, Sd);
			for (int32 t = 0; t < 5; ++t) F.B.K.Add(Drift(0.9f), FVector(260.f + 120.f * FgH(Sd, t), 20.f, 14.f), C + FVector(FMath::Cos(t * 1.3f) * 700.f, FMath::Sin(t * 1.3f) * 500.f, 8.f), FRotator(0.f, FgH(Sd, t + 3) * 180.f, 0.f));
			// Cairns up the gully: a stone stacked every 40 m on the way up to the camp (the newcomers marked their way).
			const FVector Up = (FVector(0, 0, 0) - C).GetSafeNormal2D();
			const float Run = FMath::Min(22000.f, C.Size2D() - 2000.f);
			for (float T = 1500.f; T < Run; T += 4000.f)
			{
				const FVector Q = C + Up * T + FVector(-Up.Y, Up.X, 0.f) * 600.f;
				const FVector G = F.B.At(Q.X, Q.Y);
				for (int32 k = 0; k < 4; ++k) F.B.K.Add(Limestone(0.9f + 0.05f * k), FVector(46.f - k * 8.f, 40.f - k * 7.f, 20.f), G + FVector(0, 0, 10.f + k * 19.f), FRotator(0.f, k * 37.f, 0.f));
			}
		}
	}

	/** The Great Doline's wall (the round island): its sides are the island's ground eased up 80 m from the floor's edge
	 *  (round_ground.mjs), up to 280 m on the Spine's side at 70-80 degrees, and there the ground's own material drew its
	 *  rock in long vertical streaks. Where the ground is steep (from 40 degrees, whole by 50) it is lined with bedded
	 *  limestone (M_LayerWall): the ground's own triangles (its 4 m samples, each square split on the diagonal the land
	 *  splits it on) lifted 6 cm along their normals, its UVs round the doline and up it in metres (no stretch), no
	 *  collision (the ground collides). Its edges fade (dithered) and tuck under the ground where the slope eases. */
	void DolineWall(FFg& F, AWRFungalScenery* A)
	{
		const FData& D = FData::Get();
		const FWRLandDef* L = FData::Land();
		UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_LayerWall.M_LayerWall"));
		if (F.B.bServer || !D.bMapFile || !L || !L->bHeightfield || !Mat || D.GreatAt.IsZero()) return;
		const FVector2D Mc = L->ToMap(D.GreatAt);
		const float Rm = D.GreatR / 100.f, Reach = Rm + 100.f, Step = L->HfStep;
		const int32 I0 = FMath::FloorToInt((Mc.X - Reach - L->HfOrigin.X) / Step), J0 = FMath::FloorToInt((Mc.Y - Reach - L->HfOrigin.Y) / Step);
		const int32 N = FMath::CeilToInt(2.f * Reach / Step) + 1;
		const auto Hs = [&](int32 i, int32 j) { return L->HfSample(I0 + i, J0 + j); };
		const auto MapAt = [&](int32 i, int32 j) { return L->HfOrigin + FVector2D(float(I0 + i), float(J0 + j)) * Step; };
		// How steep at each sample (0 under 40 degrees, 1 over 50), on the ring round the floor only, softened twice so the
		// edge wanders over a few samples rather than following the grid.
		TArray<float> W, W2;
		TArray<FVector> Nrm;
		W.SetNumZeroed(N * N);
		Nrm.SetNum(N * N);
		for (int32 j = 0; j < N; ++j) for (int32 i = 0; i < N; ++i)
		{
			const FVector Nv = FVector(-(Hs(i + 1, j) - Hs(i - 1, j)), -(Hs(i, j + 1) - Hs(i, j - 1)), 2.f * Step).GetSafeNormal();
			Nrm[j * N + i] = Nv;
			const float Dm = float(FVector2D::Distance(MapAt(i, j), Mc));
			if (Dm < Rm - 4.f || Dm > Reach - 4.f) continue;
			W[j * N + i] = (1.f - FMath::SmoothStep(0.643f, 0.766f, float(Nv.Z))) * (1.f - FMath::SmoothStep(Reach - 24.f, Reach - 4.f, Dm));
		}
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			W2 = W;
			for (int32 j = 1; j + 1 < N; ++j) for (int32 i = 1; i + 1 < N; ++i)
			{
				float S = 0.f;
				for (int32 dj = -1; dj <= 1; ++dj) for (int32 di = -1; di <= 1; ++di) S += W[(j + dj) * N + i + di] * (di == 0 && dj == 0 ? 4.f : 1.f);
				W2[j * N + i] = S / 12.f;
			}
			W = W2;
		}
		const float Lift = 6.f, Tuck = 30.f;
		const float Ur = Rm + 40.f;   // (U round the wall: metres along a circle 40 m out from the floor's edge)
		const auto Lin = [](uint8 R, uint8 G, uint8 B) { return FLinearColor(FColor(R, G, B)); };
		const float Floor = D.GreatAt.Z / 100.f;
		TArray<FVector> V, Nm;
		TArray<int32> T;
		TArray<FVector2D> UV;
		TArray<FColor> Col;
		const auto Vert = [&](int32 i, int32 j, float URef)
		{
			const int32 k = j * N + i;
			const FVector2D M = MapAt(i, j);
			const float H = Hs(i, j);
			const float Wk = W[k];
			// Lifted where it shows, tucked under the ground where it has faded out.
			const float Off = FMath::Lerp(-Tuck, Lift, FMath::SmoothStep(0.f, 0.35f, Wk));
			const FVector P = L->ToWorld(M, H) + Nrm[k] * Off;
			V.Add(F.B.Local(P));
			Nm.Add(F.B.T.InverseTransformVectorNoScale(Nrm[k]));
			float Ang = FMath::Atan2(M.Y - Mc.Y, M.X - Mc.X);
			float U = Ang * Ur;
			// (one triangle's corners unwrapped together: no seam smeared across the beds)
			while (U - URef > PI * Ur) U -= 2.f * PI * Ur;
			while (U - URef < -PI * Ur) U += 2.f * PI * Ur;
			UV.Add(FVector2D(U, H));
			// Limestone, greyer and paler up the wall (weathered), a little green damp at its foot, in broad patches.
			const float Up = FMath::Clamp((H - Floor) / 200.f, 0.f, 1.f);
			const float Patch = 0.5f + 0.25f * FMath::Sin(Ang * 7.f + H * 0.05f) + 0.25f * FMath::Sin(Ang * 23.f - H * 0.11f + 1.7f);
			FLinearColor C = FMath::Lerp(Lin(150, 146, 134), Lin(176, 172, 160), Up * 0.7f + Patch * 0.3f) * 0.78f;
			C = FMath::Lerp(C, Lin(96, 108, 78) * 0.7f, (1.f - FMath::SmoothStep(2.f, 14.f, H - Floor)) * 0.6f);
			Col.Add(FColor(uint8(FMath::Clamp(C.R, 0.f, 1.f) * 255.f), uint8(FMath::Clamp(C.G, 0.f, 1.f) * 255.f), uint8(FMath::Clamp(C.B, 0.f, 1.f) * 255.f),
				uint8(FMath::Clamp(Wk * 1.6f, 0.f, 1.f) * 255.f)));
			return U;
		};
		const bool bFlat = L->bLod && WRTune(TEXT("land.flatDiagonal"), 1.f) > 0.f;
		for (int32 j = 1; j + 2 < N; ++j) for (int32 i = 1; i + 2 < N; ++i)
		{
			const int32 A0 = j * N + i, B0 = A0 + 1, C0 = A0 + N, E0 = C0 + 1;
			if (FMath::Max(FMath::Max(W[A0], W[B0]), FMath::Max(W[C0], W[E0])) < 0.02f) continue;
			// The square's two triangles in the land's own order and diagonal (WRLand BuildLodChunk), each with its own
			// corners. (A, B, C, E: (i, j), (i+1, j), (i, j+1), (i+1, j+1).)
			const int32 Ci[4][2] = { { i, j }, { i + 1, j }, { i, j + 1 }, { i + 1, j + 1 } };
			const bool bAE = !bFlat || FMath::Abs(Hs(i, j) - Hs(i + 1, j + 1)) <= FMath::Abs(Hs(i + 1, j) - Hs(i, j + 1));
			static const int32 OrderAE[6] = { 0, 2, 3, 0, 3, 1 }, OrderBC[6] = { 0, 2, 1, 2, 3, 1 };
			const int32* Order = bAE ? OrderAE : OrderBC;
			for (int32 t = 0; t < 2; ++t)
			{
				float URef = 0.f;
				for (int32 c = 0; c < 3; ++c)
				{
					const int32* Cc = Ci[Order[t * 3 + c]];
					T.Add(V.Num());
					const float U = Vert(Cc[0], Cc[1], c == 0 ? FMath::Atan2(MapAt(Cc[0], Cc[1]).Y - Mc.Y, MapAt(Cc[0], Cc[1]).X - Mc.X) * Ur : URef);
					if (c == 0) URef = U;
				}
			}
		}
		if (T.Num() == 0) return;
		UProceduralMeshComponent* P = NewObject<UProceduralMeshComponent>(A);
		P->SetupAttachment(A->GetRootComponent());
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->SetCanEverAffectNavigation(false);
		P->RegisterComponent();
		P->CreateMeshSection(0, V, T, Nm, UV, Col, TArray<FProcMeshTangent>(), false);
		P->SetMaterial(0, Mat);
		// (the ground under it casts the cliff's shadow)
		P->SetCastShadow(false);
		P->SetCullDistance(WRTune(TEXT("fungalWorld.dolineWallCull"), 65000.f));
		UE_LOG(LogWildreach, Log, TEXT("FUNGAL the Great Doline's wall: %d triangles over its steep ground"), T.Num() / 3);
	}

	void AncestorCap(FFg& F, AWRFungalScenery* A)
	{
		// L1 (fungal 2.3): a single honey-gold mushroom 90 m tall out of the Great Doline's floor, its 60 m cap glowing
		// from the gills; fissures round its foot breathe a column of glowing spores 400 m up (the Breath). Its stem's foot
		// is a buttress of root flanges spreading into the doline's floor so it stands, not sits.
		const FData& D = FData::Get();
		const float H = 9000.f, StemR = 450.f, CapR = 3000.f;
		const FVector Base(0.f, 0.f, -60.f);
		F.B.M.Lathe(Base, FVector::UpVector, H, { FVector(0.f, StemR * 2.1f, StemR * 2.1f), FVector(0.04f, StemR * 1.45f, StemR * 1.45f), FVector(0.12f, StemR * 1.1f, StemR * 1.1f), FVector(0.5f, StemR, StemR), FVector(0.86f, StemR * 0.92f, StemR * 0.92f), FVector(0.97f, StemR * 1.3f, StemR * 1.3f), FVector(1.f, StemR * 1.7f, StemR * 1.7f) }, 28, Rgb(226, 206, 160) * 0.6f, 0.75f, 0.04f, 7.f);
		for (int32 f = 0; f < 9; ++f)
		{
			const float Ang = 2.f * PI * (f + 0.3f * FgH(9, f)) / 9.f;
			const FVector Dir(FMath::Cos(Ang), FMath::Sin(Ang), 0.f);
			TArray<FVector> Root;
			for (int32 k = 0; k <= 6; ++k) { const float T = k / 6.f; Root.Add(Dir * (StemR * 0.8f + T * StemR * 3.2f) + FVector(0, 0, 900.f * FMath::Square(1.f - T) - 80.f)); }
			F.B.M.Tube(Root, StemR * 0.32f, 9, Rgb(200, 176, 128) * 0.55f, 0.8f);
		}
		// The cap: honey-gold above, a deep fan of cyan gills below; a torn ring under it.
		const FVector CapBase = Base + FVector(0, 0, H - 600.f);
		F.B.M.Lathe(CapBase, FVector::UpVector, 1700.f, { FVector(0.f, CapR, CapR), FVector(0.25f, CapR * 0.95f, CapR * 0.95f), FVector(0.6f, CapR * 0.66f, CapR * 0.66f), FVector(0.88f, CapR * 0.3f, CapR * 0.3f), FVector(1.f, 10.f, 10.f) }, 40, Rgb(214, 162, 72) * 0.6f, 0.7f);
		F.Glow.Lathe(CapBase - FVector(0, 0, 420.f), FVector::UpVector, 440.f, { FVector(0.f, StemR * 1.6f, StemR * 1.6f), FVector(0.55f, CapR * 0.62f, CapR * 0.62f), FVector(1.f, CapR * 0.97f, CapR * 0.97f) }, 40, CyanC(), 0.95f);
		for (int32 g = 0; g < 72; ++g)
		{
			const float Ang = 2.f * PI * g / 72.f;
			const FVector Dir(FMath::Cos(Ang), FMath::Sin(Ang), 0.f);
			F.Glow.Lathe(CapBase - FVector(0, 0, 300.f) + Dir * StemR * 1.7f, Dir, CapR * 0.9f, { FVector(0.f, 6.f, 160.f), FVector(1.f, 4.f, 30.f) }, 4, CyanC() * 0.9f, 1.f);
		}
		F.B.M.Lathe(Base + FVector(0, 0, H * 0.78f), FVector::UpVector, 500.f, { FVector(0.f, StemR * 1.02f, StemR * 1.02f), FVector(0.3f, StemR * 2.2f, StemR * 2.2f), FVector(1.f, StemR * 1.05f, StemR * 1.05f) }, 24, Rgb(236, 226, 206) * 0.6f, 0.9f);
		F.B.SegBox(Base, Base + FVector(0, 0, H), StemR * 0.9f, StemR * 0.9f);
		F.B.Lamp(CapBase - FVector(0, 0, 900.f), CyanC(), 60000.f, CapR * 2.6f);
		F.B.Lamp(CapBase + FVector(0, 0, 1600.f), GoldC(), 30000.f, CapR * 1.8f);
		// The Breath: fissures round the foot and the column of drifting light over the cap.
		for (int32 k = 0; k < 7; ++k)
		{
			const float Ang = 2.f * PI * (k + 0.5f) / 7.f;
			const FVector P = F.B.At(FMath::Cos(Ang) * StemR * 4.f, FMath::Sin(Ang) * StemR * 4.f, -6.f);
			F.B.K.Add(FSurf::Stone(Rgb(16, 16, 14) * 0.6f, 0.95f), FVector(320.f, 46.f, 30.f), P, FRotator(0.f, FMath::RadiansToDegrees(Ang) + 90.f + 20.f * FgH(5, k), 0.f));
			F.Glow.Lathe(P + FVector(0, 0, 4.f), FVector::UpVector, 4.f, { FVector(0.f, 30.f, 150.f), FVector(1.f, 20.f, 140.f) }, 6, CyanC(), 0.6f);
			F.B.Loop(TEXT("fungal.breathVent"), P + FVector(0, 0, 30.f));
		}
		for (int32 c = 0; c < 6; ++c) F.B.Loop(TEXT("fungal.breath"), FVector(0, 0, H + 600.f + c * 6000.f), FRotator::ZeroRotator, 3.f);
		// The doline's floor round it: moss, glowing caps, ferns; old Deepfarmer cap-terraces stepped into its west side.
		for (int32 c = 0; c < 40; ++c)
		{
			const float Ang = 2.f * PI * FgH(13, c), Rr = StemR * 5.f + (D.GreatR * 0.5f - StemR * 5.f) * FMath::Sqrt(FgH(13, c + 50));
			const FVector P = F.B.At(FMath::Cos(Ang) * Rr, FMath::Sin(Ang) * Rr);
			if (c % 4 == 0) F.B.Tree(TEXT("fern"), c, P, 90.f, FRotator(0.f, FgH(13, c) * 360.f, 0.f), 0.f);
			else Mushroom(F, P, FVector::UpVector, 60.f + 260.f * FgH(13, c + 3), 30.f + 120.f * FgH(13, c + 5), c % 3 ? ECap::Honey : ECap::Glowcap, 0.5f, c, true);
		}
		for (int32 t = 0; t < 4; ++t)
		{
			const float Ang = FMath::DegreesToRadians(160.f + t * 14.f);
			const FVector P = F.B.At(FMath::Cos(Ang) * D.GreatR * 0.72f, FMath::Sin(Ang) * D.GreatR * 0.72f);
			LogBed(F, P, FMath::RadiansToDegrees(Ang) + 90.f, t + 30);
		}
		DolineWall(F, A);
	}

	void KneelingTitan(FFg& F, AWRFungalScenery* A)
	{
		// L2 (fungal 2.3): a Deepfarmer titan 35 m tall, dead and stone-hard, kneeling with one arm sunk to the shoulder in
		// a doline (the actor faces it); gill-ribs open like a broken birdcage, its cap split by a 12 m Kitewright spear.
		// Foxfire glows along its cracks at night.
		// (12-05: a sculpted statue; built from limbs it read as a stick figure. A concept of a kneeling mushroom
		// giant, its head bowed under its cap and its hands reaching into the ground ahead, made 3D by the art pipeline
		// (Tools/art: concept_batch, build3d_batch) and finished in Blender (Tools/art/titan/titan_finish.py): grey-brown
		// stone, its cracks drawn into the texture. Polished the same day: its left arm swung forward and thrust straight
		// down into the ground ahead of its knee (titan_pose.py; the shoulder stands 21 m up, so the arm goes in at the
		// forearm, the hand and wrist under), gill plates along its flanks sprung open like a broken birdcage, its face
		// lifted out of the black the painter left under the cap, the cap's pale patches evened out, the stone darker to sit
		// with the scorched slope. Then (Raven's list): where the arm tore off the ribs and the knee, broken stone (rough
		// hollows of fractured facets, cracks running out of them) instead of flat patches; the plates rounded, shaded
		// smooth and solid (shelves you can stand on); the ground round the arm heaved up instead of a dark disc. Every
		// number below was measured off that mesh at 35 m in its own frame: +X the way it faces, its bottom at 0, the mesh's
		// own origin (no longer the middle of its bounds: the arm and the plates reach out to its left). The limb build
		// further down is the fallback when the mesh is missing.)
		if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Props/KneelingTitan/kneeling_titan/StaticMeshes/kneeling_titan.kneeling_titan")))
		{
			const FBox Mb = Mesh->GetBoundingBox();
			const float Sc = 3500.f / FMath::Max(1.f, float(Mb.Max.Z - Mb.Min.Z));
			// Where it rests on the ground: its shins, knees, seat, its right hand and the cut end of its left arm (x, y, and how
			// high that part of it is over its own bottom). It goes down until the lowest of them is a metre under the ground, so
			// it sits in the ground rather than on it: the right hand sinks past the wrist, the arm's end stays buried, and on a
			// slope the uphill side goes deeper.
			static const float Rest[][3] = {
				{ -1409.f, 23.f, 104.f }, { -1413.f, -351.f, 94.f }, { -1414.f, 382.f, 203.f }, { -1150.f, -462.f, 26.f }, { -1025.f, 348.f, 33.f },
				{ -700.f, -457.f, 0.f }, { -694.f, 392.f, 75.f }, { -334.f, -494.f, 47.f }, { 2.f, 658.f, 102.f }, { 360.f, -396.f, 67.f },
				{ 835.f, 381.f, 97.f }, { 1089.f, 687.f, 161.f }, { 698.f, -1127.f, 181.f }, { 929.f, -1049.f, 0.f }, { 1066.f, -1101.f, 0.f } };
			float Base = TNumericLimits<float>::Max();
			for (const auto& R : Rest) Base = FMath::Min(Base, F.B.G(R[0], R[1]) - R[2]);
			const FTransform Xf(FRotator::ZeroRotator, FVector(0.f, 0.f, Base - 100.f));
			const auto At = [&](float X, float Y, float Z) { return Xf.TransformPosition(FVector(X, Y, Z)); };
			if (!F.B.bServer)
			{
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(A);
				C->SetStaticMesh(Mesh);
				C->SetupAttachment(A->GetRootComponent());
				C->SetRelativeScale3D(FVector(Sc));
				C->SetRelativeLocation(Xf.GetLocation() - FVector(0.f, 0.f, float(Mb.Min.Z) * Sc));
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				C->SetCanEverAffectNavigation(false);
				C->RegisterComponent();
			}
			// Collision: a box round each part (legs, seat, belly, chest, neck, the cap in two, each arm in two, the right hand:
			// the lo..hi of the body's own points nearest that part, Tools/art/titan/titan_boxes.py), so you can climb its hand,
			// knees and back onto its shoulders, but not walk into it. The cap's boxes are drawn in from its rim and crown (square
			// round a dome, they stood out at the corners); the belly's and chest's drawn in 22 cm at the sides (they stood 20 cm
			// proud of the flank under the gill plates' roots, so you stood on them, not the plates, 12-06); the hollow under its
			// bowed head is left open. (centre, half size, pitch, yaw)
			static const float Parts[][8] = {
				{ -556.f, 587.f, 492.f, 927.f, 363.f, 400.f, -1.2f, 4.9f }, { -641.f, -587.f, 543.f, 1023.f, 389.f, 496.f, -1.2f, -4.9f },
				{ -1410.f, -21.f, 739.f, 648.f, 438.f, 296.f, 90.f, 0.f }, { -536.f, -188.f, 1356.f, 617.f, 636.f, 439.f, 36.3f, 0.f },
				{ -283.f, -165.f, 2191.f, 933.f, 684.f, 301.f, 43.3f, -1.3f }, { 899.f, -155.f, 1971.f, 487.f, 450.f, 392.f, -29.7f, -2.5f },
				{ 940.f, -161.f, 2626.f, 313.f, 625.f, 549.f, 55.9f, 0.f }, { 1298.f, -208.f, 3114.f, 208.f, 444.f, 409.f, 56.f, 0.f },
				{ 301.f, -748.f, 1840.f, 452.f, 202.f, 295.f, -72.5f, -32.3f }, { 788.f, -1107.f, 568.f, 570.f, 157.f, 184.f, -72.5f, -32.3f },
				{ 189.f, 500.f, 1865.f, 652.f, 228.f, 233.f, -71.2f, -161.f }, { 286.f, 530.f, 652.f, 485.f, 161.f, 242.f, -57.4f, -5.8f },
				{ 858.f, 537.f, 238.f, 294.f, 265.f, 134.f, -6.8f, 6.9f } };
			for (const auto& P : Parts)
			{
				F.B.Box(At(P[0], P[1], P[2]), FVector(P[3], P[4], P[5]), (Xf.GetRotation() * FRotator(P[6], P[7], 0.f).Quaternion()).Rotator());
			}
			// The gill plates: thin boxes flat in each plate's own plane, following it round its curve (each plate cut into the
			// longest boxes that stand no more than 10 cm off it anywhere, its root in at least three: titan_boxes.py --plates),
			// so a climber stands on a plate's root (its upper face lies at 32 degrees) where the plate is, and can't walk through
			// it. (centre, half size, the box's X and Y axes)
			static const float Plates[][12] = {
				{ -1143.f, -394.f, 1690.f, 15.f, 17.f, 26.f, -0.246f, -0.957f, 0.154f, 0.530f, 0.000f, 0.848f },
				{ -1146.f, -496.f, 1691.f, 90.f, 17.f, 41.f, 0.099f, -0.993f, -0.062f, 0.530f, 0.000f, 0.848f },
				{ -1075.f, -689.f, 1647.f, 124.f, 17.f, 53.f, 0.499f, -0.809f, -0.312f, 0.530f, 0.000f, 0.848f },
				{ -953.f, -835.f, 1571.f, 82.f, 17.f, 63.f, 0.720f, -0.529f, -0.450f, 0.530f, 0.000f, 0.848f },
				{ -812.f, -899.f, 1482.f, 99.f, 17.f, 73.f, 0.834f, -0.182f, -0.521f, 0.530f, 0.000f, 0.848f },
				{ -585.f, -861.f, 1340.f, 178.f, 17.f, 74.f, 0.802f, 0.324f, -0.501f, 0.530f, 0.000f, 0.848f },
				{ -312.f, -808.f, 1170.f, 151.f, 17.f, 67.f, 0.848f, 0.016f, -0.530f, 0.530f, 0.000f, 0.848f },
				{ -130.f, -790.f, 1056.f, 63.f, 17.f, 68.f, 0.824f, 0.235f, -0.515f, 0.530f, 0.000f, 0.848f },
				{ -44.f, -761.f, 1003.f, 41.f, 17.f, 80.f, 0.738f, 0.492f, -0.461f, 0.530f, 0.000f, 0.848f },
				{ 44.f, -707.f, 948.f, 76.f, 17.f, 89.f, 0.670f, 0.612f, -0.419f, 0.530f, 0.000f, 0.848f },
				{ 104.f, -651.f, 910.f, 14.f, 17.f, 94.f, 0.695f, 0.574f, -0.434f, 0.530f, 0.000f, 0.848f },
				{ -1090.f, -419.f, 1807.f, 15.f, 16.f, 29.f, -0.044f, -0.999f, 0.027f, 0.530f, 0.000f, 0.848f },
				{ -1080.f, -523.f, 1801.f, 92.f, 16.f, 44.f, 0.218f, -0.966f, -0.136f, 0.530f, 0.000f, 0.848f },
				{ -997.f, -693.f, 1749.f, 109.f, 16.f, 54.f, 0.597f, -0.710f, -0.373f, 0.530f, 0.000f, 0.848f },
				{ -850.f, -833.f, 1657.f, 115.f, 16.f, 65.f, 0.723f, -0.523f, -0.452f, 0.530f, 0.000f, 0.848f },
				{ -668.f, -917.f, 1543.f, 119.f, 16.f, 73.f, 0.840f, -0.137f, -0.525f, 0.530f, 0.000f, 0.848f },
				{ -527.f, -922.f, 1456.f, 52.f, 16.f, 74.f, 0.825f, 0.229f, -0.516f, 0.530f, 0.000f, 0.848f },
				{ -415.f, -850.f, 1385.f, 99.f, 16.f, 74.f, 0.722f, 0.525f, -0.451f, 0.530f, 0.000f, 0.848f },
				{ -271.f, -787.f, 1295.f, 83.f, 16.f, 71.f, 0.828f, 0.214f, -0.518f, 0.530f, 0.000f, 0.848f },
				{ -135.f, -771.f, 1210.f, 78.f, 16.f, 66.f, 0.846f, -0.069f, -0.529f, 0.530f, 0.000f, 0.848f },
				{ -34.f, -759.f, 1147.f, 41.f, 16.f, 62.f, 0.832f, 0.192f, -0.520f, 0.530f, 0.000f, 0.848f },
				{ 18.f, -748.f, 1115.f, 21.f, 16.f, 70.f, 0.792f, 0.359f, -0.495f, 0.530f, 0.000f, 0.848f },
				{ 53.f, -739.f, 1093.f, 20.f, 16.f, 74.f, 0.768f, 0.423f, -0.480f, 0.530f, 0.000f, 0.848f },
				{ 77.f, -721.f, 1078.f, 11.f, 16.f, 63.f, 0.846f, 0.074f, -0.528f, 0.530f, 0.000f, 0.848f },
				{ -996.f, -427.f, 1910.f, 15.f, 19.f, 30.f, -0.028f, -0.999f, 0.017f, 0.530f, 0.000f, 0.848f },
				{ -985.f, -535.f, 1904.f, 95.f, 19.f, 44.f, 0.203f, -0.971f, -0.127f, 0.530f, 0.000f, 0.848f },
				{ -879.f, -735.f, 1838.f, 146.f, 19.f, 54.f, 0.611f, -0.693f, -0.382f, 0.530f, 0.000f, 0.848f },
				{ -715.f, -889.f, 1735.f, 103.f, 19.f, 65.f, 0.762f, -0.439f, -0.476f, 0.530f, 0.000f, 0.848f },
				{ -563.f, -957.f, 1640.f, 89.f, 19.f, 74.f, 0.829f, -0.212f, -0.518f, 0.530f, 0.000f, 0.848f },
				{ -473.f, -972.f, 1584.f, 18.f, 19.f, 75.f, 0.845f, 0.091f, -0.528f, 0.530f, 0.000f, 0.848f },
				{ -420.f, -929.f, 1550.f, 61.f, 19.f, 66.f, 0.677f, 0.602f, -0.423f, 0.530f, 0.000f, 0.848f },
				{ -302.f, -862.f, 1477.f, 95.f, 19.f, 77.f, 0.816f, 0.273f, -0.510f, 0.530f, 0.000f, 0.848f },
				{ -141.f, -858.f, 1376.f, 96.f, 19.f, 68.f, 0.829f, -0.210f, -0.518f, 0.530f, 0.000f, 0.848f },
				{ -1.f, -873.f, 1289.f, 68.f, 19.f, 62.f, 0.828f, -0.216f, -0.517f, 0.530f, 0.000f, 0.848f },
				{ 165.f, -891.f, 1185.f, 127.f, 19.f, 58.f, 0.842f, -0.115f, -0.526f, 0.530f, 0.000f, 0.848f },
				{ 298.f, -906.f, 1102.f, 30.f, 19.f, 64.f, 0.837f, -0.161f, -0.523f, 0.530f, 0.000f, 0.848f },
				{ 330.f, -886.f, 1082.f, 17.f, 19.f, 112.f, 0.506f, 0.802f, -0.316f, 0.530f, 0.000f, 0.848f },
				{ 331.f, -862.f, 1081.f, 6.f, 19.f, 85.f, 0.186f, 0.976f, -0.116f, 0.530f, 0.000f, 0.848f },
				{ -874.f, -437.f, 2039.f, 16.f, 15.f, 30.f, -0.131f, -0.988f, 0.082f, 0.530f, 0.000f, 0.848f },
				{ -864.f, -528.f, 2032.f, 78.f, 15.f, 44.f, 0.283f, -0.943f, -0.177f, 0.530f, 0.000f, 0.848f },
				{ -742.f, -744.f, 1956.f, 185.f, 15.f, 59.f, 0.543f, -0.768f, -0.340f, 0.530f, 0.000f, 0.848f },
				{ -559.f, -940.f, 1842.f, 109.f, 15.f, 71.f, 0.755f, -0.456f, -0.472f, 0.530f, 0.000f, 0.848f },
				{ -413.f, -996.f, 1751.f, 73.f, 15.f, 76.f, 0.848f, 0.008f, -0.530f, 0.530f, 0.000f, 0.848f },
				{ -296.f, -935.f, 1677.f, 85.f, 15.f, 60.f, 0.623f, 0.679f, -0.389f, 0.530f, 0.000f, 0.848f },
				{ -179.f, -858.f, 1605.f, 79.f, 15.f, 75.f, 0.839f, 0.147f, -0.524f, 0.530f, 0.000f, 0.848f },
				{ -80.f, -869.f, 1543.f, 39.f, 15.f, 58.f, 0.815f, -0.277f, -0.509f, 0.530f, 0.000f, 0.848f },
				{ -9.f, -895.f, 1498.f, 49.f, 15.f, 54.f, 0.718f, -0.532f, -0.449f, 0.530f, 0.000f, 0.848f },
				{ 142.f, -949.f, 1404.f, 136.f, 15.f, 56.f, 0.809f, -0.298f, -0.506f, 0.530f, 0.000f, 0.848f },
				{ -799.f, -447.f, 2130.f, 16.f, 18.f, 31.f, -0.053f, -0.998f, 0.033f, 0.530f, 0.000f, 0.848f },
				{ -789.f, -522.f, 2124.f, 63.f, 18.f, 48.f, 0.304f, -0.934f, -0.190f, 0.530f, 0.000f, 0.848f },
				{ -717.f, -655.f, 2079.f, 97.f, 18.f, 61.f, 0.541f, -0.770f, -0.338f, 0.530f, 0.000f, 0.848f },
				{ -590.f, -846.f, 1999.f, 145.f, 18.f, 69.f, 0.582f, -0.728f, -0.363f, 0.530f, 0.000f, 0.848f },
				{ -430.f, -1021.f, 1900.f, 112.f, 18.f, 65.f, 0.618f, -0.685f, -0.386f, 0.530f, 0.000f, 0.848f },
				{ -303.f, -1197.f, 1820.f, 121.f, 18.f, 52.f, 0.462f, -0.839f, -0.288f, 0.530f, 0.000f, 0.848f },
				{ -671.f, -448.f, 2247.f, 15.f, 19.f, 32.f, 0.046f, -0.999f, -0.028f, 0.530f, 0.000f, 0.848f },
				{ -646.f, -532.f, 2232.f, 77.f, 19.f, 45.f, 0.444f, -0.852f, -0.278f, 0.530f, 0.000f, 0.848f },
				{ -501.f, -710.f, 2141.f, 173.f, 19.f, 55.f, 0.632f, -0.666f, -0.395f, 0.530f, 0.000f, 0.848f },
				{ -347.f, -871.f, 2045.f, 69.f, 19.f, 64.f, 0.718f, -0.531f, -0.449f, 0.530f, 0.000f, 0.848f },
				{ -226.f, -925.f, 1969.f, 86.f, 19.f, 73.f, 0.830f, -0.203f, -0.519f, 0.530f, 0.000f, 0.848f },
				{ -113.f, -927.f, 1899.f, 53.f, 19.f, 71.f, 0.826f, 0.227f, -0.516f, 0.530f, 0.000f, 0.848f },
				{ -35.f, -859.f, 1850.f, 62.f, 19.f, 59.f, 0.622f, 0.680f, -0.388f, 0.530f, 0.000f, 0.848f },
				{ 67.f, -782.f, 1786.f, 88.f, 19.f, 75.f, 0.829f, 0.209f, -0.518f, 0.530f, 0.000f, 0.848f },
				{ 155.f, -771.f, 1731.f, 19.f, 19.f, 56.f, 0.840f, -0.133f, -0.525f, 0.530f, 0.000f, 0.848f },
				{ -1135.f, 101.f, 1720.f, 13.f, 16.f, 30.f, -0.054f, 0.998f, 0.034f, 0.530f, 0.000f, 0.848f },
				{ -1120.f, 192.f, 1710.f, 82.f, 16.f, 44.f, 0.324f, 0.924f, -0.202f, 0.530f, 0.000f, 0.848f },
				{ -1040.f, 346.f, 1660.f, 100.f, 16.f, 56.f, 0.538f, 0.773f, -0.336f, 0.530f, 0.000f, 0.848f },
				{ -895.f, 470.f, 1570.f, 116.f, 16.f, 65.f, 0.802f, 0.324f, -0.501f, 0.530f, 0.000f, 0.848f },
				{ -716.f, 502.f, 1458.f, 100.f, 16.f, 74.f, 0.843f, -0.114f, -0.526f, 0.530f, 0.000f, 0.848f },
				{ -572.f, 441.f, 1368.f, 83.f, 16.f, 75.f, 0.750f, -0.466f, -0.469f, 0.530f, 0.000f, 0.848f },
				{ -472.f, 410.f, 1305.f, 42.f, 16.f, 69.f, 0.842f, -0.122f, -0.526f, 0.530f, 0.000f, 0.848f },
				{ -409.f, 415.f, 1266.f, 30.f, 16.f, 66.f, 0.840f, -0.140f, -0.525f, 0.530f, 0.000f, 0.848f },
				{ -352.f, 424.f, 1230.f, 38.f, 16.f, 49.f, 0.838f, 0.156f, -0.523f, 0.530f, 0.000f, 0.848f },
				{ -228.f, 438.f, 1153.f, 108.f, 16.f, 56.f, 0.839f, 0.145f, -0.524f, 0.530f, 0.000f, 0.848f },
				{ -117.f, 446.f, 1084.f, 22.f, 16.f, 64.f, 0.819f, -0.259f, -0.512f, 0.530f, 0.000f, 0.848f },
				{ -81.f, 441.f, 1061.f, 21.f, 16.f, 73.f, 0.775f, -0.405f, -0.484f, 0.530f, 0.000f, 0.848f },
				{ -45.f, 433.f, 1038.f, 21.f, 16.f, 74.f, 0.775f, -0.405f, -0.484f, 0.530f, 0.000f, 0.848f },
				{ -13.f, 419.f, 1018.f, 19.f, 16.f, 84.f, 0.710f, -0.548f, -0.443f, 0.530f, 0.000f, 0.848f },
				{ 24.f, 393.f, 995.f, 31.f, 16.f, 83.f, 0.772f, -0.415f, -0.482f, 0.530f, 0.000f, 0.848f },
				{ -1087.f, 114.f, 1798.f, 14.f, 19.f, 32.f, 0.052f, 0.998f, -0.032f, 0.530f, 0.000f, 0.848f },
				{ -1063.f, 204.f, 1783.f, 83.f, 19.f, 45.f, 0.400f, 0.881f, -0.250f, 0.530f, 0.000f, 0.848f },
				{ -962.f, 361.f, 1720.f, 116.f, 19.f, 56.f, 0.589f, 0.719f, -0.368f, 0.530f, 0.000f, 0.848f },
				{ -763.f, 501.f, 1596.f, 164.f, 19.f, 69.f, 0.810f, 0.295f, -0.506f, 0.530f, 0.000f, 0.848f },
				{ -580.f, 539.f, 1481.f, 61.f, 19.f, 74.f, 0.828f, -0.215f, -0.518f, 0.530f, 0.000f, 0.848f },
				{ -459.f, 460.f, 1406.f, 102.f, 19.f, 74.f, 0.724f, -0.520f, -0.453f, 0.530f, 0.000f, 0.848f },
				{ -347.f, 417.f, 1335.f, 44.f, 19.f, 63.f, 0.843f, 0.110f, -0.527f, 0.530f, 0.000f, 0.848f },
				{ -215.f, 448.f, 1253.f, 117.f, 19.f, 45.f, 0.800f, 0.331f, -0.500f, 0.530f, 0.000f, 0.848f },
				{ -23.f, 504.f, 1133.f, 116.f, 19.f, 50.f, 0.811f, 0.294f, -0.507f, 0.530f, 0.000f, 0.848f },
				{ -962.f, 127.f, 1938.f, 15.f, 19.f, 30.f, -0.017f, 1.000f, 0.011f, 0.530f, 0.000f, 0.848f },
				{ -946.f, 209.f, 1928.f, 72.f, 19.f, 47.f, 0.416f, 0.871f, -0.260f, 0.530f, 0.000f, 0.848f },
				{ -851.f, 368.f, 1869.f, 123.f, 19.f, 65.f, 0.549f, 0.762f, -0.343f, 0.530f, 0.000f, 0.848f },
				{ -667.f, 548.f, 1754.f, 163.f, 19.f, 75.f, 0.751f, 0.464f, -0.469f, 0.530f, 0.000f, 0.848f },
				{ -517.f, 653.f, 1660.f, 46.f, 19.f, 62.f, 0.594f, 0.714f, -0.371f, 0.530f, 0.000f, 0.848f },
				{ -435.f, 783.f, 1609.f, 118.f, 19.f, 45.f, 0.458f, 0.841f, -0.286f, 0.530f, 0.000f, 0.848f },
				{ -887.f, 128.f, 2009.f, 14.f, 16.f, 31.f, 0.106f, 0.992f, -0.066f, 0.530f, 0.000f, 0.848f },
				{ -838.f, 261.f, 1979.f, 134.f, 16.f, 45.f, 0.432f, 0.860f, -0.270f, 0.530f, 0.000f, 0.848f },
				{ -693.f, 480.f, 1888.f, 148.f, 16.f, 60.f, 0.616f, 0.687f, -0.385f, 0.530f, 0.000f, 0.848f },
				{ -518.f, 602.f, 1779.f, 100.f, 16.f, 72.f, 0.842f, 0.121f, -0.526f, 0.530f, 0.000f, 0.848f },
				{ -393.f, 587.f, 1700.f, 52.f, 16.f, 69.f, 0.781f, -0.388f, -0.488f, 0.530f, 0.000f, 0.848f },
				{ -305.f, 518.f, 1646.f, 74.f, 16.f, 60.f, 0.604f, -0.702f, -0.377f, 0.530f, 0.000f, 0.848f },
				{ -206.f, 450.f, 1584.f, 71.f, 16.f, 72.f, 0.838f, -0.151f, -0.524f, 0.530f, 0.000f, 0.848f },
				{ -142.f, 458.f, 1544.f, 10.f, 16.f, 37.f, 0.784f, 0.382f, -0.490f, 0.530f, 0.000f, 0.848f },
				{ -749.f, 135.f, 2149.f, 15.f, 15.f, 31.f, 0.145f, 0.985f, -0.090f, 0.530f, 0.000f, 0.848f },
				{ -721.f, 232.f, 2132.f, 90.f, 15.f, 46.f, 0.413f, 0.873f, -0.258f, 0.530f, 0.000f, 0.848f },
				{ -616.f, 382.f, 2066.f, 107.f, 15.f, 59.f, 0.626f, 0.675f, -0.391f, 0.530f, 0.000f, 0.848f },
				{ -478.f, 549.f, 1980.f, 125.f, 15.f, 64.f, 0.608f, 0.697f, -0.380f, 0.530f, 0.000f, 0.848f },
				{ -328.f, 653.f, 1886.f, 88.f, 15.f, 76.f, 0.844f, 0.094f, -0.528f, 0.530f, 0.000f, 0.848f },
				{ -218.f, 601.f, 1817.f, 76.f, 15.f, 53.f, 0.509f, -0.800f, -0.318f, 0.530f, 0.000f, 0.848f },
				{ -162.f, 526.f, 1782.f, 24.f, 15.f, 51.f, 0.589f, -0.719f, -0.368f, 0.530f, 0.000f, 0.848f },
				{ -143.f, 497.f, 1770.f, 14.f, 15.f, 75.f, 0.838f, -0.153f, -0.524f, 0.530f, 0.000f, 0.848f },
				{ -127.f, 472.f, 1760.f, 14.f, 15.f, 57.f, 0.757f, -0.451f, -0.473f, 0.530f, 0.000f, 0.848f },
				{ -639.f, 132.f, 2237.f, 14.f, 18.f, 33.f, 0.168f, 0.980f, -0.105f, 0.530f, 0.000f, 0.848f },
				{ -596.f, 234.f, 2211.f, 102.f, 18.f, 50.f, 0.453f, 0.845f, -0.283f, 0.530f, 0.000f, 0.848f },
				{ -507.f, 376.f, 2155.f, 76.f, 18.f, 66.f, 0.570f, 0.740f, -0.356f, 0.530f, 0.000f, 0.848f },
				{ -360.f, 516.f, 2063.f, 148.f, 18.f, 71.f, 0.680f, 0.598f, -0.425f, 0.530f, 0.000f, 0.848f },
				{ -177.f, 612.f, 1949.f, 100.f, 18.f, 77.f, 0.848f, -0.002f, -0.530f, 0.530f, 0.000f, 0.848f },
				{ -84.f, 588.f, 1891.f, 15.f, 18.f, 64.f, 0.782f, -0.387f, -0.489f, 0.530f, 0.000f, 0.848f },
				{ -60.f, 576.f, 1876.f, 14.f, 18.f, 40.f, 0.793f, -0.355f, -0.495f, 0.530f, 0.000f, 0.848f } };
			for (const auto& P : Plates)
			{
				const FRotator R = FRotationMatrix::MakeFromXY(FVector(P[6], P[7], P[8]), FVector(P[9], P[10], P[11])).Rotator();
				F.B.Box(At(P[0], P[1], P[2]), FVector(P[3], P[4], P[5]), (Xf.GetRotation() * R.Quaternion()).Rotator());
			}
			// The ground its left arm punched into, buckled up round it: a ring of heaved earth rising toward the arm (over
			// three metres at the arm, gone 14 m out), drawn as the land draws its ground (WRCaveSkin's lip: the land's own
			// material and layers on these triangles, so it is the ground there, risen). Its crest and the face under it are
			// fresh turned earth (darker and redder than the slope, ragged at its edge), the torn inner face shows pale clay
			// lower down, and it is dark only down in the gap round the arm. Cracks run out from the arm as troughs: dark in
			// the trough, their lips raised a hand's width, broken and pale with clay where the ground split, narrowing and
			// shallowing outward (so from a low angle they read as gaps in the ground, not painted lines). Slabs of it broken
			// off and tipped up against the arm; clods and stones thrown out past the ring. Laid to the slope: every point
			// stands on the land's own ground under it. Its triangles collide (you can walk up it), on the server too.
			{
				const FWRLandDef* Land = FData::Land();
				const FTransform& Tw = F.B.T;
				// The arm's line (mesh frame: from the shoulder down through the ground) and where it meets the ground.
				const FVector ArmDir = Tw.TransformVectorNoScale(FVector(0.2544f, -0.1611f, -0.9538f));
				const auto GroundW = [&](double X, double Y) { return Land && Land->bHeightfield ? double(WRCaveSkin::GroundZ(Land, float(X), float(Y))) : Tw.TransformPosition(FVector(0.f, 0.f, F.B.G(float(Tw.InverseTransformPosition(FVector(X, Y, 0.0)).X), float(Tw.InverseTransformPosition(FVector(X, Y, 0.0)).Y)))).Z; };
				FVector Cw = Tw.TransformPosition(At(847.f, -1116.f, 100.f));
				for (int32 k = 0; k < 3; ++k) Cw += ArmDir * ((Cw.Z - GroundW(Cw.X, Cw.Y)) / -ArmDir.Z);
				const float Rin = 245.f, Rout = 1400.f;
				// The arm's middle at a height over the ground there (it leans 17 degrees: the ring follows it up).
				const auto Mid = [&](float Hgt) { return Cw + ArmDir * (Hgt / ArmDir.Z); };
				// (3.2 m: at 1.85 m the slope's brow hid it from a walker 60-100 m off on the east approach and from uphill, where a
				// sightline clears the ground by 0-1.4 m, 12-06)
				const auto Crest = [](float Ang) { return 320.f + 70.f * FMath::Sin(3.f * Ang + 0.7f) * FMath::Cos(2.f * Ang) + 24.f * FMath::Sin(7.f * Ang + 2.f); };
				// Its height over the ground at a distance from the arm: a throat down past the arm, the crest at Rin (steep
				// inside, as a crater's rim), falling away to the ground (and a little under it) at Rout, with lumps.
				const auto Heave = [&](float R, float Ang)
				{
					const float Cr = Crest(Ang);
					if (R <= Rin - 40.f) return -70.f;
					if (R < Rin) return FMath::Lerp(-70.f, Cr, FMath::SmoothStep(Rin - 40.f, Rin, R));
					const float T = FMath::Clamp((R - Rin) / (Rout - Rin), 0.f, 1.f);
					return Cr * FMath::Square(1.f - T) - 8.f * T + 12.f * FMath::Sin(5.f * Ang + R * 0.013f) * (1.f - T);
				};
				// How much fresh turned earth shows: all of the crest and the face under it, out to a ragged edge 4-7 m out.
				const auto FreshW = [&](float R, float Ang)
				{
					const float Edge = Rin + 520.f + 150.f * FMath::Sin(4.f * Ang + 1.3f) + 90.f * FMath::Sin(9.f * Ang + 0.4f);
					return 1.f - FMath::SmoothStep(Edge - 70.f, Edge + 70.f, R);
				};
				// (darker and lighter in broad patches)
				const auto ShadeAt = [](float R, float Ang) { return 0.88f + 0.14f * FMath::Sin(11.f * Ang + R * 0.021f) * FMath::Sin(4.f * Ang - R * 0.009f + 1.f); };
				// Each vertex's look over the land's: fresh earth, pale clay, dark (0..1 each, in that order), and a shade
				// that varies the fresh earth.
				TArray<FVector4f> Wt;
				static const float Rings[] = { 200.f, 210.f, 220.f, 230.f, 238.f, 245.f, 268.f, 297.f, 333.f, 375.f, 425.f, 485.f, 555.f, 635.f, 725.f, 825.f, 935.f, 1055.f, 1185.f, 1300.f, 1400.f };
				const int32 NA = 96, NR = UE_ARRAY_COUNT(Rings);
				const FVector ActorLoc = A->GetActorLocation();
				FWRCaveMesh Hm;
				TArray<float> Depth;
				TArray<int32> Faced;
				const auto AddVert = [&](const FVector& Pw, const FVector4f& W)
				{
					Hm.Verts.Add(Pw - ActorLoc);
					Hm.UVs.Add(FVector2D::ZeroVector);
					const FLinearColor Plain = FMath::Lerp(FMath::Lerp(FMath::Lerp(FLinearColor(0.22f, 0.19f, 0.16f), FLinearColor(0.11f, 0.065f, 0.04f), W.X), FLinearColor(0.46f, 0.34f, 0.2f), W.Y), FLinearColor(0.01f, 0.008f, 0.006f), W.Z);
					Hm.Colours.Add(Plain.ToFColor(false));
					Depth.Add(0.f);
					Wt.Add(W);
				};
				for (int32 r = 0; r < NR; ++r) for (int32 a = 0; a < NA; ++a)
				{
					const float Ang = 2.f * PI * a / NA;
					const float R = Rings[r];
					const float H = Heave(R, Ang);
					const FVector C0 = Mid(FMath::Max(0.f, H));
					const double X = C0.X + FMath::Cos(Ang) * R, Y = C0.Y + FMath::Sin(Ang) * R;
					// down the torn inner face: the fresh earth's top, then pale clay, then dark in the gap
					const float Below = Crest(Ang) - H;
					const float Clay = R < Rin ? FMath::SmoothStep(70.f, 150.f, Below) : 0.f;
					const float Dark = R < Rin ? FMath::SmoothStep(300.f, 380.f, Below) : 0.f;
					const float Shade = ShadeAt(R, Ang) + 0.12f * (FgH(61, r * NA + a) - 0.5f);
					AddVert(FVector(X, Y, GroundW(X, Y) + H), FVector4f(FreshW(R, Ang), Clay, Dark, Shade));
				}
				// A point on the heaved ground as drawn (on its own triangles) at a distance and angle round the arm, or on
				// the land's ground past it; never under the land.
				const auto SurfAt = [&](float R, float Ang) -> FVector
				{
					const float A2 = FMath::Fmod(FMath::Fmod(Ang, 2.f * PI) + 2.f * PI, 2.f * PI);
					if (R < Rings[0] || R >= Rings[NR - 1])
					{
						const double X = Cw.X + FMath::Cos(A2) * R, Y = Cw.Y + FMath::Sin(A2) * R;
						return FVector(X, Y, GroundW(X, Y));
					}
					int32 r = 0;
					while (r + 2 < NR && Rings[r + 1] <= R) ++r;
					const float U = (R - Rings[r]) / (Rings[r + 1] - Rings[r]);
					const float Af = A2 / (2.f * PI) * NA;
					const int32 a = FMath::Clamp(FMath::FloorToInt(Af), 0, NA - 1);
					const float V = Af - a;
					const FVector& V00 = Hm.Verts[r * NA + a];
					const FVector& V01 = Hm.Verts[r * NA + (a + 1) % NA];
					const FVector& V10 = Hm.Verts[(r + 1) * NA + a];
					const FVector& V11 = Hm.Verts[(r + 1) * NA + (a + 1) % NA];
					FVector P = (U >= V ? V00 + (V10 - V00) * (U - V) + (V11 - V00) * V : V00 + (V11 - V00) * U + (V01 - V00) * (V - U)) + ActorLoc;
					P.Z = FMath::Max(P.Z, GroundW(P.X, P.Y));
					return P;
				};
				// Faced: each triangle wound to face up and out (front = (V2 - V0) x (V1 - V0), as the land's).
				const auto Face = [&](int32 I0, int32 I1, int32 I2)
				{
					const FVector& P0 = Hm.Verts[I0];
					if (FVector::CrossProduct(Hm.Verts[I2] - P0, Hm.Verts[I1] - P0).Z >= 0.f) Faced.Append({ I0, I1, I2 });
					else Faced.Append({ I0, I2, I1 });
				};
				for (int32 r = 0; r + 1 < NR; ++r) for (int32 a = 0; a < NA; ++a)
				{
					const int32 V00 = r * NA + a, V01 = r * NA + (a + 1) % NA, V10 = (r + 1) * NA + a, V11 = (r + 1) * NA + (a + 1) % NA;
					Face(V00, V10, V11);
					Face(V00, V11, V01);
				}
				const int32 CrackFirst = Faced.Num();
				// The cracks: each a trough laid along a wandering line out from the crest (a station every quarter metre),
				// across it: the ground, a raised lip, its torn inner edge, the trough's dark floor, and the same again on
				// the far side. Wide and deep by the arm (a 50 cm trough under lips up to 15 cm proud), closing to a few
				// centimetres at its end, and each lip broken: higher here, fallen away there.
				for (int32 c = 0; c < 11; ++c)
				{
					TArray<FVector> St;   // stations: R, angle, how far along (0..1)
					float Ang = 2.f * PI * (c + 0.5f * FgH(47, c)) / 11.f;
					float Rr = Rin + 4.f;
					const float Len = 380.f + 560.f * FgH(47, c + 20);
					for (int32 s = 0; s < 60; ++s)
					{
						const float T = FMath::Min(1.f, (Rr - Rin) / Len);
						St.Add(FVector(Rr, Ang, T));
						if (T >= 1.f) break;
						const float Step = 22.f + 10.f * FgH(47, c * 31 + s);
						Rr = FMath::Min(Rr + Step, Rin + Len);
						Ang += 0.035f * (FgH(47, c * 17 + s) - 0.5f) * 2.f * 300.f / Rr;
					}
					const int32 First = Hm.Verts.Num();
					for (int32 s = 0; s < St.Num(); ++s)
					{
						const FVector& P = St[s];
						const FVector& Pp = St[FMath::Max(0, s - 1)];
						const FVector& Pn = St[FMath::Min(St.Num() - 1, s + 1)];
						const FVector2D D = FVector2D(Pn.X - Pp.X, P.X * (Pn.Y - Pp.Y)).GetSafeNormal();
						const FVector2D Side(-D.Y, D.X);
						const float T = float(P.Z);
						// (its two ends close: no open cross-section to see under)
						const float Close = FMath::Min(FMath::Clamp(s / 1.5f, 0.f, 1.f), FMath::Clamp((1.f - T) * 8.f, 0.f, 1.f));
						const float W = FMath::Lerp(25.f, 3.f, FMath::Pow(T, 0.8f)) * FMath::Max(0.25f, Close);
						const float Lw = FMath::Lerp(20.f, 5.f, T);
						float Lip[2], Set[2];
						for (int32 k = 0; k < 2; ++k)
						{
							const float Brk = FgH(53, c * 197 + s * 2 + k);
							Lip[k] = FMath::Lerp(16.f, 2.f, T) * (Brk < 0.25f ? 0.12f : 0.55f + 0.9f * Brk) * Close;
							Set[k] = 0.25f + 0.5f * FgH(55, c * 197 + s * 2 + k);
						}
						for (int32 k = 0; k < 9; ++k)
						{
							const int32 Sd = k < 4 ? 0 : 1;
							const float Lp = Lip[Sd];
							const float Off = k == 0 || k == 8 ? W + Lw : k == 1 || k == 7 ? W + Set[Sd] * Lw : k == 2 || k == 6 ? W : k == 4 ? 0.f : 0.6f * W;
							const float Sg = k < 4 ? -1.f : 1.f;
							const float Up = k == 0 || k == 8 ? -2.f : k == 1 || k == 7 ? Lp + 1.f : k == 2 || k == 6 ? 0.8f * Lp + 1.5f : k == 4 ? 2.f : 2.5f;
							const float R = float(P.X + Side.X * Sg * Off), An = float(P.Y + Side.Y * Sg * Off / P.X);
							const float Fr = FreshW(R, An), Sh = ShadeAt(R, An);
							// (a lip that has fallen away shows no clay)
							const float Torn = FMath::Clamp(Lp / 6.f, 0.f, 1.f);
							const FVector4f Look = k == 0 || k == 8 ? FVector4f(Fr, 0.f, 0.f, Sh) : k == 1 || k == 7 ? FVector4f(Fr, 0.7f * Torn, 0.f, Sh) : k == 2 || k == 6 ? FVector4f(Fr, 0.55f * Torn, 0.6f, Sh) : FVector4f(Fr, 0.f, 1.f, Sh);
							AddVert(SurfAt(R, An) + FVector(0.f, 0.f, Up), Look);
						}
					}
					for (int32 s = 0; s + 1 < St.Num(); ++s) for (int32 k = 0; k < 8; ++k)
					{
						const int32 V00 = First + s * 9 + k, V01 = V00 + 1, V10 = V00 + 9, V11 = V10 + 1;
						Face(V00, V10, V11);
						Face(V00, V11, V01);
					}
				}
				Hm.Normals.SetNumZeroed(Hm.Verts.Num());
				for (int32 t = 0; t + 2 < Faced.Num(); t += 3)
				{
					const FVector N = FVector::CrossProduct(Hm.Verts[Faced[t + 2]] - Hm.Verts[Faced[t]], Hm.Verts[Faced[t + 1]] - Hm.Verts[Faced[t]]);
					for (int32 c = 0; c < 3; ++c) Hm.Normals[Faced[t + c]] += N;
				}
				for (FVector& N : Hm.Normals) N = N.GetSafeNormal();
				// Clods and stones thrown out of it: a few on the slope, most on the ground past the ring, thinning out to
				// about 21 m, smaller farther out; a third of them pale clay.
				struct FClod { FVector At; float Size; bool bClay; };
				TArray<FClod> Clods;
				for (int32 k = 0; k < 40; ++k)
				{
					const float Ang = 2.f * PI * FgH(59, k);
					const float Rr = 750.f + 1350.f * FMath::Pow(FgH(59, k + 50), 1.3f);
					const float Sz = FMath::Lerp(75.f, 22.f, (Rr - 750.f) / 1350.f) * (0.7f + 0.6f * FgH(59, k + 100));
					Clods.Add({ SurfAt(Rr, Ang), Sz, FgH(59, k + 150) < 0.33f });
				}
				FVector Slabs[10];
				for (int32 r = 0; r < 10; ++r) Slabs[r] = SurfAt(Rin + 70.f + 190.f * FgH(43, r + 10), 2.f * PI * (r + 0.4f * FgH(43, r)) / 10.f);
				WRCaveSkin::SplitLip(Land, Hm, Depth, Faced, ActorLoc);
				// The look over the land's: every lip triangle's corners are its own, in the order of Faced.
				if (Hm.LipVerts.Num() == Faced.Num())
				{
					const FLinearColor Clay(0.46f, 0.34f, 0.2f, 0.06f), Dark(0.01f, 0.008f, 0.006f, 0.04f);
					for (int32 i = 0; i < Faced.Num(); ++i)
					{
						const FVector4f& W = Wt[Faced[i]];
						FLinearColor& C = Hm.LipColours[i];
						const FLinearColor Fresh = FMath::Lerp(FLinearColor(C.R * 0.5f + 0.012f, C.G * 0.34f + 0.004f, C.B * 0.25f, 0.2f), FLinearColor(0.075f, 0.04f, 0.022f, 0.2f), 0.85f);
						C = FMath::Lerp(C, Fresh * W.W, W.X);
						C = FMath::Lerp(C, Clay, W.Y);
						C = FMath::Lerp(C, Dark, W.Z);
						C.A = FMath::Clamp(C.A, 0.f, 1.f);
						// the layers: soil for the earth (no grass, no moss on it), sand and stones in the clay
						float Mx[6] = { float(Hm.LipUV1[i].X), float(Hm.LipUV1[i].Y), float(Hm.LipUV2[i].X), float(Hm.LipUV2[i].Y), float(Hm.LipUV3[i].X), float(Hm.LipUV3[i].Y) };
						static const float Soil[6] = { 0.f, 0.f, 1.f, 0.f, 0.f, 0.f }, Sand[6] = { 0.f, 0.f, 0.3f, 0.f, 0.2f, 0.5f };
						for (int32 m = 0; m < 6; ++m) Mx[m] = FMath::Lerp(FMath::Lerp(FMath::Lerp(Mx[m], Soil[m], W.X), Sand[m], W.Y), Soil[m], W.Z);
						Hm.LipUV1[i] = FVector2D(Mx[0], Mx[1]);
						Hm.LipUV2[i] = FVector2D(Mx[2], Mx[3]);
						Hm.LipUV3[i] = FVector2D(Mx[4], Mx[5]);
					}
					// the cracks' faces flat (each its own facing): broken earth, not smooth rolls
					for (int32 i = CrackFirst; i + 2 < Faced.Num(); i += 3)
					{
						const FVector N = FVector::CrossProduct(Hm.LipVerts[i + 2] - Hm.LipVerts[i], Hm.LipVerts[i + 1] - Hm.LipVerts[i]).GetSafeNormal();
						if (N.Z > 0.05f) Hm.LipNormals[i] = Hm.LipNormals[i + 1] = Hm.LipNormals[i + 2] = N;
					}
				}
				UProceduralMeshComponent* Pm = NewObject<UProceduralMeshComponent>(A);
				Pm->SetupAttachment(A->GetRootComponent());
				Pm->SetUsingAbsoluteRotation(true);
				Pm->SetUsingAbsoluteScale(true);
				Pm->SetRelativeRotation(FRotator::ZeroRotator);
				Pm->SetCollisionProfileName(TEXT("BlockAll"));
				Pm->SetCanEverAffectNavigation(false);
				Pm->RegisterComponent();
				if (Hm.LipTris.Num() > 0)
				{
					TArray<FProcMeshTangent> Tangents;
					for (const FVector& Tx : Hm.LipTangentX) Tangents.Add(FProcMeshTangent(Tx, false));
					if (Land->bLayered) Pm->CreateMeshSection_LinearColor(0, Hm.LipVerts, Hm.LipTris, Hm.LipNormals, Hm.LipUV0, Hm.LipUV1, Hm.LipUV2, Hm.LipUV3, Hm.LipColours, Tangents, true);
					else Pm->CreateMeshSection_LinearColor(0, Hm.LipVerts, Hm.LipTris, Hm.LipNormals, Hm.LipUV0, Hm.LipColours, Tangents, true);
					UMaterialInterface* Look = nullptr;
					for (TActorIterator<AWRLand> It(A->GetWorld()); It; ++It) if (It->LandId == Land->Id) { Look = It->GroundLook(); break; }
					if (!F.B.bServer) Pm->SetMaterial(0, Look ? Look : FWRToolMesh::Material());
				}
				else
				{
					// (no land to take the look from: plain earth on the tool mesh's material)
					Pm->CreateMeshSection(0, Hm.Verts, Hm.Tris, Hm.Normals, Hm.UVs, Hm.Colours, TArray<FProcMeshTangent>(), true);
					if (!F.B.bServer) Pm->SetMaterial(0, FWRToolMesh::Material());
				}
				// Dark in the throat, seen only through the gap round the arm.
				const FVector Throat = F.B.Local(Mid(-35.f));
				F.B.K.Disc(FSurf::Stone(Rgb(10, 9, 8) * 0.6f, 0.98f), Throat, FVector::UpVector, 2.f * (Rin - 25.f), 6.f);
				// Slabs of the ground broken off and tipped up against the arm, inner edges raised: the clay under the soil
				// showing on them.
				for (int32 r = 0; r < 10; ++r)
				{
					const float Ang = 2.f * PI * (r + 0.4f * FgH(43, r)) / 10.f;
					const float Yaw = FMath::RadiansToDegrees(Ang) - A->GetActorRotation().Yaw;
					F.B.Rock(r, FVector(230.f + 140.f * FgH(43, r + 20), 150.f + 100.f * FgH(43, r + 30), 50.f + 40.f * FgH(43, r + 40)), F.B.Local(Slabs[r]),
						FRotator(-(22.f + 22.f * FgH(43, r + 50)), Yaw, 8.f * (FgH(43, r + 60) - 0.5f)), FLinearColor(1.75f, 1.35f, 0.9f) * (0.8f + 0.3f * FgH(43, r + 70)), true, 35.f);
				}
				for (int32 k = 0; k < Clods.Num(); ++k)
				{
					const FClod& Cl = Clods[k];
					F.B.Rock(k + 20, FVector(Cl.Size * 1.3f, Cl.Size, Cl.Size * 0.7f), F.B.Local(Cl.At), FRotator(30.f * (FgH(59, k + 200) - 0.5f), 360.f * FgH(59, k + 250), 30.f * (FgH(59, k + 300) - 0.5f)),
						Cl.bClay ? FLinearColor(1.6f, 1.25f, 0.85f) : FLinearColor(0.55f, 0.33f, 0.2f), false, Cl.Size * 0.22f);
				}
			}
			// The Kitewright spear: driven in from above its left brow, out through the right side of the cap, its bronze
			// head clear of it (the texture's split radiates from both holes).
			const FVector In = At(1083.f, -661.f, 3289.f), Out = At(1432.f, 409.f, 2998.f);
			const FVector Dir = (Out - In).GetSafeNormal();
			const FVector Butt = In - Dir * 600.f;
			F.B.K.Rod(Bamboo(0.6f), Butt, Out + Dir * 40.f, 58.f);
			F.B.K.Spike(Bronze(0.8f), Out + Dir * 20.f, Dir, 100.f, 290.f);
			// Its binding near the butt and the rags of two prayer cloths (a Kitewright's spear flew them).
			F.B.K.Rod(Rope(0.8f), Butt + Dir * 70.f, Butt + Dir * 170.f, 70.f);
			for (int32 p = 0; p < 2; ++p) F.B.K.Add(PrayerCloth(p + 1), FVector(4.f, 40.f, 150.f - 40.f * p), Butt + Dir * (110.f + 40.f * p) - FVector(0.f, 0.f, 90.f - 20.f * p), FRotator(0.f, Dir.Rotation().Yaw + 90.f, 8.f - 14.f * p));
			// Foxfire along its cracks at night: a thin glowing bar along each stretch of every crack drawn into the
			// texture, half sunk in the stone (the spear's split first, then the cracks out of the tears, then down its body).
			static const uint8 CrackLen[] = { 13, 9, 6, 5, 14, 5, 9, 6, 6, 6, 6, 7, 6, 7, 8, 6, 7, 8, 13, 12, 8, 12, 8, 10, 13, 10, 8, 8 };
			static const int16 Crack[][3] = {
				{ 1075, -675, 3277 }, { 1072, -723, 3232 }, { 1064, -769, 3186 }, { 1043, -809, 3139 }, { 1044, -847, 3086 }, { 1022, -881, 3034 }, { 994, -910, 2982 },
				{ 961, -935, 2931 }, { 942, -961, 2874 }, { 917, -977, 2816 }, { 885, -990, 2760 }, { 856, -997, 2702 }, { 845, -1001, 2637 },
				{ 1064, -664, 3285 }, { 1000, -673, 3275 }, { 945, -697, 3248 }, { 895, -726, 3217 }, { 876, -769, 3173 }, { 892, -811, 3126 }, { 920, -849, 3080 },
				{ 911, -883, 3027 }, { 900, -892, 3008 },
				{ 1095, -674, 3278 }, { 1121, -717, 3237 }, { 1158, -752, 3196 }, { 1200, -778, 3153 }, { 1246, -793, 3109 }, { 1287, -798, 3075 },
				{ 1089, -646, 3301 }, { 1107, -596, 3339 }, { 1124, -544, 3375 }, { 1147, -492, 3408 }, { 1157, -444, 3430 },
				{ 1431, 422, 2983 }, { 1423, 462, 2931 }, { 1417, 497, 2876 }, { 1391, 539, 2832 }, { 1370, 572, 2781 }, { 1366, 593, 2719 }, { 1361, 612, 2656 },
				{ 1362, 623, 2591 }, { 1375, 619, 2527 }, { 1387, 607, 2463 }, { 1401, 589, 2402 }, { 1411, 568, 2341 }, { 1431, 533, 2290 }, { 1448, 508, 2271 },
				{ 1444, 409, 2982 }, { 1467, 422, 2922 }, { 1497, 421, 2864 }, { 1528, 410, 2807 }, { 1554, 393, 2757 },
				{ 1418, 423, 3000 }, { 1385, 470, 2973 }, { 1373, 510, 2922 }, { 1362, 546, 2868 }, { 1355, 573, 2810 }, { 1381, 573, 2751 }, { 1414, 562, 2696 },
				{ 1427, 562, 2632 }, { 1435, 558, 2617 },
				{ 118, -369, 542 }, { 76, -412, 568 }, { 30, -452, 592 }, { -4, -502, 617 }, { -35, -556, 639 }, { -38, -560, 640 },
				{ 474, -443, 296 }, { 436, -468, 343 }, { 398, -487, 393 }, { 350, -492, 431 }, { 302, -526, 459 }, { 269, -545, 475 },
				{ -186, -960, 1822 }, { -245, -951, 1796 }, { -293, -929, 1768 }, { -335, -954, 1726 }, { -379, -961, 1681 }, { -401, -960, 1675 },
				{ 53, -827, 2128 }, { 33, -824, 2190 }, { 16, -812, 2252 }, { 23, -800, 2316 }, { 50, -784, 2373 }, { 54, -782, 2377 },
				{ 566, -686, 1250 }, { 632, -687, 1249 }, { 686, -715, 1244 }, { 684, -769, 1210 }, { 707, -826, 1193 }, { 735, -882, 1180 }, { 750, -918, 1165 },
				{ 345, -815, 1453 }, { 346, -879, 1437 }, { 363, -940, 1427 }, { 402, -990, 1408 }, { 438, -1044, 1414 }, { 454, -1061, 1420 },
				{ -50, -713, 1583 }, { -106, -742, 1600 }, { -162, -770, 1618 }, { -207, -806, 1648 }, { -240, -851, 1681 }, { -265, -899, 1717 }, { -289, -928, 1753 },
				{ 787, -1042, 1279 }, { 749, -1060, 1329 }, { 733, -1081, 1388 }, { 730, -1098, 1451 }, { 721, -1102, 1516 }, { 696, -1104, 1577 }, { 654, -1091, 1624 },
				{ 635, -1082, 1636 },
				{ 739, -814, 984 }, { 703, -832, 933 }, { 683, -863, 879 }, { 659, -873, 819 }, { 627, -892, 766 }, { 616, -901, 755 },
				{ 827, -979, 1283 }, { 790, -1011, 1326 }, { 755, -1046, 1369 }, { 735, -1087, 1416 }, { 720, -1109, 1476 }, { 690, -1123, 1531 }, { 660, -1123, 1574 },
				{ 912, -973, 2829 }, { 926, -991, 2768 }, { 974, -999, 2725 }, { 1021, -1006, 2678 }, { 1034, -1011, 2615 }, { 1034, -1012, 2549 }, { 1033, -1007, 2484 },
				{ 1028, -999, 2437 },
				{ 1076, -529, 3383 }, { 1070, -583, 3347 }, { 1033, -626, 3314 }, { 985, -658, 3283 }, { 933, -687, 3254 }, { 880, -714, 3226 }, { 819, -726, 3206 },
				{ 757, -727, 3187 }, { 703, -738, 3153 }, { 659, -760, 3109 }, { 611, -775, 3067 }, { 564, -791, 3024 }, { 534, -795, 3004 },
				{ -1708, -315, 789 }, { -1718, -317, 725 }, { -1723, -329, 661 }, { -1717, -321, 596 }, { -1701, -312, 534 }, { -1677, -278, 483 }, { -1659, -251, 426 },
				{ -1640, -220, 372 }, { -1619, -177, 327 }, { -1611, -115, 308 }, { -1610, -50, 299 }, { -1604, -10, 289 },
				{ -1368, 513, 1075 }, { -1411, 519, 1026 }, { -1465, 506, 991 }, { -1527, 488, 984 }, { -1571, 446, 1005 }, { -1590, 389, 1031 }, { -1599, 325, 1041 },
				{ -1618, 275, 1033 },
				{ 1118, 609, 2971 }, { 1156, 626, 2920 }, { 1186, 644, 2865 }, { 1208, 657, 2804 }, { 1234, 665, 2744 }, { 1275, 659, 2695 }, { 1327, 635, 2662 },
				{ 1374, 608, 2627 }, { 1418, 578, 2589 }, { 1437, 565, 2528 }, { 1461, 541, 2472 }, { 1472, 526, 2435 },
				{ -258, -866, 587 }, { -266, -893, 528 }, { -281, -906, 466 }, { -294, -891, 405 }, { -316, -866, 350 }, { -345, -844, 296 }, { -367, -809, 245 },
				{ -377, -787, 218 },
				{ -140, -842, 2145 }, { -138, -888, 2099 }, { -131, -926, 2046 }, { -122, -947, 1984 }, { -99, -950, 1923 }, { -63, -934, 1871 }, { -8, -949, 1898 },
				{ 2, -954, 1957 }, { 24, -927, 2013 }, { 25, -918, 2028 },
				{ 1146, 103, 3447 }, { 1192, 139, 3418 }, { 1232, 178, 3382 }, { 1275, 206, 3341 }, { 1317, 231, 3298 }, { 1369, 230, 3261 }, { 1416, 224, 3216 },
				{ 1457, 227, 3165 }, { 1493, 235, 3113 }, { 1506, 274, 3063 }, { 1514, 308, 3009 }, { 1530, 329, 2949 }, { 1533, 338, 2927 },
				{ -788, 15, 364 }, { -800, 9, 300 }, { -818, 14, 237 }, { -846, 27, 180 }, { -882, 51, 130 }, { -934, 70, 95 }, { -983, 107, 72 },
				{ -1019, 159, 59 }, { -1042, 220, 49 }, { -1050, 241, 42 },
				{ 871, -1001, 420 }, { 834, -985, 368 }, { 780, -981, 331 }, { 719, -998, 317 }, { 670, -1039, 323 }, { 638, -1093, 341 }, { 624, -1156, 348 },
				{ 624, -1167, 353 },
				{ -656, -483, 2261 }, { -703, -476, 2217 }, { -753, -452, 2182 }, { -802, -427, 2145 }, { -846, -410, 2100 }, { -881, -407, 2045 }, { -923, -431, 2001 },
				{ -934, -438, 1989 },
			};
			const auto Bar = [&](const FVector& P0, const FVector& P1, float Glow, float Thick)
			{
				const float L = float(FVector::Dist(P0, P1));
				if (L > 1.f) F.B.N.Add(FoxfireGlow(Glow), FVector(L + 8.f, Thick, Thick), (P0 + P1) * 0.5f, (P1 - P0).Rotation());
			};
			int32 First = 0;
			for (const uint8 Len : CrackLen)
			{
				for (int32 i = First; i + 1 < First + Len; ++i) Bar(At(Crack[i][0], Crack[i][1], Crack[i][2]), At(Crack[i + 1][0], Crack[i + 1][1], Crack[i + 1][2]), 1.6f, 14.f);
				First += Len;
			}
			// Foxfire under the cap's rim round its front (just inside the rim, over the gills), and a faint light on the face
			// beneath it: at night the face shows in the cap's shadow.
			static const int16 Rim[][3] = {
				{ 657, -937, 2575 }, { 832, -965, 2457 }, { 1013, -964, 2335 }, { 1200, -920, 2209 }, { 1344, -768, 2112 }, { 1445, -577, 2043 }, { 1503, -367, 2004 },
				{ 1515, -150, 1996 }, { 1500, 66, 2006 }, { 1455, 284, 2037 }, { 1340, 463, 2114 }, { 1183, 583, 2220 }, { 1007, 638, 2339 }, { 832, 581, 2457 },
			};
			for (int32 i = 0; i + 1 < int32(UE_ARRAY_COUNT(Rim)); ++i) Bar(At(Rim[i][0], Rim[i][1], Rim[i][2]), At(Rim[i + 1][0], Rim[i + 1][1], Rim[i + 1][2]), 1.2f, 18.f);
			F.B.Lamp(At(1700.f, -150.f, 1750.f), FoxC(), 900.f, 1700.f);
			// Its light at night: foxfire on its chest and back, and in the split cap.
			F.B.Lamp(At(-285.f, -138.f, 2610.f), FoxC(), 2400.f, 3600.f);
			F.B.Lamp(At(1250.f, -150.f, 3500.f), FoxC(), 1400.f, 2200.f);
			return;
		}
		const FLinearColor Stone = Rgb(120, 112, 100) * 0.55f, Dark = Rgb(80, 74, 66) * 0.55f;
		const float S = 100.f;
		// (12-05: its cap sat on its neck, not 3 m over it; its trunk and limbs a titan's girth, rounder, lit as their shapes)
		const FVector Hip(-6.f * S, 0.f, 9.f * S), Chest(-2.f * S, 0.f, 20.f * S), Neck(1.5f * S, 0.f, 28.5f * S), Head(3.f * S, 0.f, 31.f * S);
		const bool bWasPN = F.B.M.bProfileNormals;
		F.B.M.bProfileNormals = true;
		F.B.M.Lathe(Hip, (Chest - Hip).GetSafeNormal(), (Chest - Hip).Size() + 200.f, { FVector(0.f, 3.6f * S, 3.f * S), FVector(0.3f, 4.8f * S, 3.8f * S), FVector(0.6f, 5.2f * S, 4.1f * S), FVector(1.f, 4.f * S, 3.2f * S) }, 28, Stone, 0.92f, 0.f, 3.f);
		F.B.M.bProfileNormals = bWasPN;
		F.B.Limb(Chest, Neck, 2.8f * S, 2.f * S, Stone, 16);
		// The cap head, split by the spear.
		F.B.M.Lathe(Head - FVector(0, 0, 2.4f * S), FVector::UpVector, 4.4f * S, { FVector(0.f, 2.2f * S, 2.2f * S), FVector(0.25f, 4.8f * S, 4.8f * S), FVector(0.45f, 4.6f * S, 4.6f * S), FVector(0.8f, 2.6f * S, 2.6f * S), FVector(1.f, 20.f, 20.f) }, 28, Stone, 0.9f);
		F.B.K.Add(FSurf::Stone(Rgb(20, 18, 16) * 0.6f, 0.95f), FVector(9.5f * S, 40.f, 3.f * S), Head + FVector(0, 0, 1.f * S), FRotator(0.f, 25.f, 8.f));
		F.B.K.Rod(Bamboo(0.6f), Head + FVector(-2.f * S, -5.f * S, 6.f * S), Head + FVector(2.5f * S, 4.f * S, -1.f * S), 28.f);
		F.B.K.Spike(Bronze(0.8f), Head + FVector(2.5f * S, 4.f * S, -1.f * S), FVector(0.45f, 0.9f, -0.7f), 60.f, 180.f);
		// Gill-ribs open on its chest: curved plates standing out like a broken birdcage.
		for (int32 r = 0; r < 9; ++r)
		{
			const float Z = 13.f * S + r * 0.9f * S;
			for (const float Sd : { -1.f, 1.f })
			{
				if (FgH(4, r * 2 + int32(Sd > 0)) < 0.2f) continue;
				TArray<FVector> Rib;
				for (int32 k = 0; k <= 5; ++k) { const float T = k / 5.f; Rib.Add(FVector(-2.f * S + 4.f * S * FMath::Sin(T * 1.6f) + T * 2.f * S, Sd * (3.7f * S + 2.2f * S * FMath::Sin(T * PI)), Z + T * 0.4f * S)); }   // (out past the thicker trunk)
				F.B.M.Tube(Rib, 30.f, 8, Dark, 0.9f);
			}
		}
		// Legs folded under it (kneeling): thighs forward, shins back along the ground.
		for (const float Sd : { -1.f, 1.f })
		{
			const FVector Kn(2.f * S, Sd * 3.f * S, 1.2f * S), Ft(-7.f * S, Sd * 3.4f * S, 0.6f * S);
			F.B.Limb(Hip + FVector(0, Sd * 2.f * S, 0.f), Kn, 2.8f * S, 2.2f * S, Stone, 16);
			F.B.Limb(Kn, Ft, 2.2f * S, 1.5f * S, Stone, 16);
			F.B.SegBox(Kn, Ft, 1.2f * S, 1.2f * S);
		}
		// One arm resting on its knee, the other reaching forward into the doline to the shoulder.
		F.B.Limb(Chest + FVector(0, -3.8f * S, 2.f * S), FVector(1.f * S, -4.6f * S, 9.f * S), 2.f * S, 1.6f * S, Stone, 14);
		F.B.Limb(FVector(1.f * S, -4.6f * S, 9.f * S), FVector(3.f * S, -4.f * S, 2.f * S), 1.6f * S, 1.3f * S, Stone, 14);
		const FVector Sh = Chest + FVector(1.f * S, 3.8f * S, 2.f * S);
		F.B.Limb(Sh, FVector(14.f * S, 3.f * S, -10.f * S), 2.1f * S, 1.7f * S, Stone, 14);
		// (shoulders: the arms grow out of mass, not a pole)
		for (const float Sd : { -1.f, 1.f }) F.B.Ball(Chest + FVector(0.3f * S, Sd * 3.6f * S, 2.f * S), 2.4f * S, Stone, 0.92f);
		F.B.SegBox(Hip, Chest, 3.f * S, 2.4f * S);
		F.B.SegBox(Chest, Head, 2.f * S, 2.f * S);
		F.B.SegBox(Sh, FVector(14.f * S, 3.f * S, -10.f * S), 1.2f * S, 1.2f * S);
		// Foxfire in its cracks (night).
		for (int32 c = 0; c < 14; ++c)
		{
			const FVector P = FMath::Lerp(Hip, Head, FgH(8, c)) + FVector(FgH(8, c + 20) * 200.f - 100.f, (FgH(8, c + 40) > 0.5f ? 1.f : -1.f) * 2.6f * S, 0.f);
			F.B.N.Add(FoxfireGlow(1.6f), FVector(160.f + 200.f * FgH(8, c + 60), 10.f, 8.f), P, FRotator(FgH(8, c + 80) * 80.f - 40.f, 90.f, 0.f));
		}
		F.B.Lamp(Chest + FVector(0, 0, 400.f), FoxC(), 2400.f, 2600.f);
	}

	void RingOfCaps(FFg& F, AWRFungalScenery* A)
	{
		// L3 (fungal 2.3): a fairy ring 200 m across of 64 white caps 6-12 m tall in a perfect circle, gills glowing
		// cyan at night: a halo on the plateau. The ring grew outward from one mycelium (the inner turf is greener).
		const FData& D = FData::Get();
		const int32 N = 64;
		for (int32 c = 0; c < N; ++c)
		{
			const float Ang = 2.f * PI * c / N + 0.01f * FgH(21, c);
			const float R = D.RingR + 120.f * (FgH(21, c + 100) - 0.5f);
			const FVector P = F.B.At(FMath::Cos(Ang) * R, FMath::Sin(Ang) * R, -10.f);
			const float H = 600.f + 600.f * FgH(21, c + 200);
			Mushroom(F, P, FVector(FMath::Cos(Ang) * 0.06f, FMath::Sin(Ang) * 0.06f, 1.f), H, H * 0.32f, c % 5 == 0 ? ECap::Ink : ECap::Parasol, 0.55f, c, true, false, nullptr);
		}
		F.B.Lamp(F.B.At(0.f, 0.f, 1200.f), CyanC(), 6000.f, D.RingR * 1.6f);
	}

	void Ringstones(FFg& F, AWRFungalScenery* A)
	{
		// S7: seven standing stones carved with spiralling mycelium round a flat altar (the Ring Shrine's brazier stands on
		// the altar's east end: the shrine row). F-S1's altar slides on the ring's door (the secret's actor moves the slab).
		for (int32 s = 0; s < 7; ++s)
		{
			const float Ang = 2.f * PI * s / 7.f;
			Standing(F, F.B.At(FMath::Cos(Ang) * 1200.f, FMath::Sin(Ang) * 1200.f), 260.f + 80.f * FgH(31, s), FMath::RadiansToDegrees(Ang) + 90.f, s + 31);
		}
		F.B.K.Add(Carved(0.9f), FVector(320.f, 180.f, 60.f), F.B.At(-200.f, 0.f, 30.f));
		F.B.Box(F.B.At(-200.f, 0.f, 30.f), FVector(160.f, 90.f, 30.f));
		for (int32 g = 0; g < 5; ++g) F.B.K.Add(Carved(0.6f), FVector(280.f, 4.f, 3.f), F.B.At(-200.f, -60.f + g * 30.f, 61.f), FRotator(0.f, 0.f, 0.f));
	}

	void Descent(FFg& F, AWRFungalScenery* A)
	{
		const FData& D = FData::Get();
		const FData::FSite* S = SiteOf(A);
		if (!S) return;
		const FData::FHall* H = D.FindHall(S->Hall);
		const int32 Sd = int32(GetTypeHash(A->SiteId) % 997u);
		const FName How = S->How;
		// Every descent's waymark: a glow-cap ring at its lip (the Deepfarmer kind).
		const auto RingAt = [&](float R) { const FVector P = F.B.At(R, 0.f); GlowRing(F, P, Sd); };
		if (How == TEXT("spiral_path") && H)
		{
			// D1 the Garden Doline: a spiral path cut into the wall, cap-terraces on every turn (fungal 2.4).
			const float Top = F.B.G(H->Rx + 400.f, 0.f) - 60.f;
			TArray<FVector> Turns;
			Helix(F, FVector::ZeroVector, H->Rx - 30.f, H->At.Z - S->At.Z, Top, 0.f, 260.f, 0.42f, 0, Sd, &Turns, 30.f);
			for (int32 t = 0; t < Turns.Num(); ++t) LogBed(F, Turns[t] + (FVector(0, 0, 0) - Turns[t]).GetSafeNormal2D() * 130.f + FVector(0, 0, 4.f), FMath::RadiansToDegrees(FMath::Atan2(Turns[t].Y, Turns[t].X)) + 90.f, Sd + t);
			RingAt(H->Rx + 600.f);
			F.B.Lamp(FVector(0.f, 0.f, (H->At.Z - S->At.Z) + 900.f), CyanC(), 3000.f, H->Rx * 2.2f);
		}
		else if (How == TEXT("rope_stair") && H)
		{
			// D3 the Brood Doline: a rope-and-plank stair hung on bronze pins spiralling down its wall.
			const float Top = F.B.G(H->Rx + 400.f, 0.f) - 40.f;
			Helix(F, FVector::ZeroVector, H->Rx - 20.f, H->At.Z - S->At.Z, Top, PI * 0.5f, 160.f, 0.45f, 1, Sd, nullptr, 10.f);
			RingAt(H->Rx + 500.f);
		}
		else if (How == TEXT("shelf_shaft"))
		{
			// D4 the Springcap Shaft: shelf fungus down the shaft's wall, shelf to shelf; springcaps ride you up.
			const FData::FShaft* Sh = D.Shafts.FindByPredicate([](const FData::FShaft& Q) { return Q.Id == TEXT("D4"); });
			if (Sh) Helix(F, FVector::ZeroVector, Sh->R - 10.f, Sh->Z0 - S->At.Z + 60.f, -200.f, 0.f, 150.f, 0.f, 2, Sd, nullptr, 10.f);
			RingAt(1500.f);
		}
		else if (How == TEXT("great_spiral"))
		{
			// D6 the Great Doline's shaft: a carved ledge spiralling down to the Webs at -80 (a spore cloud every third ledge).
			const FData::FShaft* Sh = D.Shafts.FindByPredicate([](const FData::FShaft& Q) { return Q.Id == TEXT("D6"); });
			if (Sh) Helix(F, FVector::ZeroVector, Sh->R - 25.f, Sh->Z0 - S->At.Z + 40.f, -120.f, PI, 220.f, 0.4f, 0, Sd, nullptr, 30.f);
			RingAt(2200.f);
		}
		else if (How == TEXT("long_stair"))
		{
			// D2 the Long Stair's mouth: the fissure's lip, its first treads; the treads down are the tube's furniture. (On a
			// map file its mouth is a trench cut in the island's ground, round_ground.mjs: the old lip's slabs poked out of
			// its wall.)
			if (!D.bMapFile)
			{
				F.B.K.Add(Limestone(0.8f), FVector(140.f, 600.f, 80.f), F.B.At(-60.f, -420.f, -20.f), FRotator(0.f, 0.f, 0.f));
				F.B.K.Add(Limestone(0.8f), FVector(140.f, 600.f, 80.f), F.B.At(60.f, -420.f, -20.f), FRotator(0.f, 0.f, 0.f));
			}
			RingAt(700.f);
		}
		else if (How == TEXT("sea_cave"))
		{
			// D5 the Sea Cave: the river leaving the caverns across a shingle bar; drift logs jammed in the mouth.
			for (int32 t = 0; t < 6; ++t) F.B.K.Add(Drift(0.9f), FVector(380.f + 200.f * FgH(Sd, t), 26.f, 22.f), FVector(400.f + t * 140.f, (FgH(Sd, t + 3) - 0.5f) * 700.f, 40.f), FRotator(0.f, 60.f + FgH(Sd, t + 6) * 60.f, 8.f));
			for (int32 r = 0; r < 10; ++r) F.B.Rock(r, FVector(120.f, 100.f, 70.f) * (0.6f + FgH(Sd, r + 10)), FVector(-200.f + r * 120.f, (FgH(Sd, r + 20) - 0.5f) * 1200.f, 0.f), FRotator(0.f, FgH(Sd, r) * 360.f, 0.f), Rgb(150, 146, 134) * 0.55f, true, 20.f);
		}
	}

	// ---------------------------------------------------------------- the hand sites S1-S8

	void Terraces(FFg& F, AWRFungalScenery* A)
	{
		// S1 the Down-Stair Terraces: a farm left in perfect order: log beds in rows, tools hung neatly, doors propped open,
		// a meal laid and never eaten; in the path's flowstone a crowd of bare footprints set hard, every one pointing down.
		const int32 Sd = 41;
		for (int32 r = 0; r < 3; ++r) for (int32 b = 0; b < 2; ++b) LogBed(F, F.B.At(-400.f + r * 320.f, -300.f + b * 600.f), 0.f, Sd + r * 2 + b);
		// The tool rack: sickles, a hoe, baskets, each on its peg.
		const FVector Rk = F.B.At(500.f, -500.f);
		F.B.K.Rod(OldWood(), Rk, Rk + FVector(0, 0, 200.f), 10.f, true);
		F.B.K.Rod(OldWood(), Rk + FVector(0, 260.f, 0.f), Rk + FVector(0, 260.f, 200.f), 10.f, true);
		F.B.K.Rod(OldWood(), Rk + FVector(0, 0, 180.f), Rk + FVector(0, 260.f, 180.f), 8.f);
		for (int32 t = 0; t < 4; ++t) Sickle(F, Rk + FVector(8.f, 40.f + t * 60.f, 176.f), FVector(0, 0, -1), 0.9f);
		CapHouse(F, F.B.At(700.f, 300.f), 200.f, 300.f, 420.f, false, Sd);
		// The meal: a plank table, bowls, a loaf, cups (all whole, untouched, furred faintly).
		const FVector Tb = F.B.At(250.f, 450.f);
		F.B.K.Add(OldWood(), FVector(220.f, 90.f, 8.f), Tb + FVector(0, 0, 78.f));
		for (const float X : { -95.f, 95.f }) for (const float Y : { -35.f, 35.f }) F.B.K.Rod(OldWood(0.9f), Tb + FVector(X, Y, 0.f), Tb + FVector(X, Y, 74.f), 7.f, true);
		F.B.Box(Tb + FVector(0, 0, 40.f), FVector(110.f, 45.f, 40.f));
		for (int32 b = 0; b < 4; ++b)
		{
			F.B.M.Lathe(Tb + FVector(-75.f + b * 50.f, -15.f + (b % 2) * 30.f, 82.f), FVector::UpVector, 8.f, { FVector(0.f, 5.f, 5.f), FVector(1.f, 10.f, 10.f) }, 10, ClayC(), 0.9f);
			F.B.Ball(Tb + FVector(-75.f + b * 50.f, -15.f + (b % 2) * 30.f, 88.f), 5.f, Rgb(120, 96, 60) * 0.5f, 0.95f, 0.5f);
		}
		F.B.Ball(Tb + FVector(0.f, 0.f, 90.f), 12.f, Rgb(170, 130, 80) * 0.5f, 0.9f, 0.6f);
		// The footprints: a flowstone patch on the path down to the doline, every print pointing at it (local -X: the doline).
		for (int32 p = 0; p < 40; ++p)
		{
			const FVector P = F.B.At(-600.f - FgH(Sd, p) * 500.f, -200.f + FgH(Sd, p + 50) * 400.f, 1.f);
			F.B.K.Add(FSurf::Glaze(Rgb(216, 203, 176) * 0.5f, 0.4f), FVector(30.f, 12.f, 2.f), P, FRotator(0.f, 180.f + (FgH(Sd, p + 90) - 0.5f) * 14.f, 0.f));
			F.B.K.Add(FSurf::Stone(Rgb(120, 110, 96) * 0.5f, 0.9f), FVector(22.f, 8.f, 1.f), P + FVector(0, 0, 1.2f), FRotator(0.f, 180.f + (FgH(Sd, p + 90) - 0.5f) * 14.f, 0.f));
		}
	}

	void KnockerCairn(FFg& F, AWRFungalScenery* A)
	{
		// S2: a cairn of clay knocker figures with stick eyes at the head of the Long Stair, all facing down into it (local
		// +Y points down the stair), as if set there to keep something below.
		for (int32 k = 0; k < 24; ++k)
		{
			const int32 Row = k / 8, Col = k % 8;
			const FVector P = F.B.At(-280.f + Col * 80.f, 200.f - Row * 70.f, Row * 26.f);
			Knocker(F, P, FVector(0.f, -1.f, 0.f), 0.9f + 0.25f * FgH(57, k), 57 + k);
		}
		for (int32 s = 0; s < 3; ++s) F.B.K.Add(Limestone(0.9f), FVector(700.f - s * 60.f, 90.f, 26.f), F.B.At(0.f, 230.f - s * 70.f, s * 26.f + 13.f));
	}

	void DryingYard(FFg& F, AWRFungalScenery* A)
	{
		// S3: racks 5 m tall, caps dried to grey paper; at the top of the tallest the first of the summited, jaw locked on
		// the crossbar, a stalk out of the skull, face toward the Ancestor Cap (the actor's yaw faces it).
		for (int32 r = 0; r < 6; ++r)
		{
			const float H = r == 0 ? 560.f : 380.f + 100.f * FgH(61, r);
			const FVector Top = DryingRack(F, F.B.At(-300.f + (r % 3) * 340.f, -260.f + (r / 3) * 520.f), 0.f, H, 61 + r);
			if (r == 0) Body(F, Top + FVector(110.f, 0.f, -8.f), FVector(1.f, 0.f, 0.f), EPose::Rack, 61);
		}
	}

	void GrainTowers(FFg& F, AWRFungalScenery* A)
	{
		// S4: three round granaries on stone feet, empty, their ladders taken down and laid neatly beside them.
		for (int32 g = 0; g < 3; ++g) Granary(F, F.B.At(-500.f + g * 500.f, (g % 2) * 300.f), 220.f, 380.f, 90.f * g, true, 71 + g);
	}

	void PuffballCliffs(FFg& F, AWRFungalScenery* A)
	{
		// S5: the rookery's tethers: cords from the cliff-top fungus shelves out over the sea updraft (the Puffballs
		// themselves are creatures, tethered here: their den). Shelves on the cliff lip, stakes, the cords.
		for (int32 t = 0; t < 10; ++t)
		{
			const FVector P = F.B.At(-200.f + t * 90.f, 400.f * FgH(81, t) - 200.f);
			Shelf(F, P + FVector(0, 0, 20.f), FVector(-1.f, 0.f, 0.f), 60.f + 40.f * FgH(81, t + 10), false, false, 81 + t);
			F.B.K.Rod(OldWood(), P, P + FVector(0, 0, 90.f), 7.f);
			F.B.Line(P + FVector(0, 0, 80.f), P + FVector(-900.f - 500.f * FgH(81, t + 20), 100.f * FgH(81, t + 30), 1400.f), 1.f, 60.f, RopeC(), 12);
		}
	}

	void FallenKite(FFg& F, AWRFungalScenery* A)
	{
		// S6: a Kitewright war-kite crashed nose-first on the pavement, the flyer's bones still strapped in, a Deepfarmer
		// bronze sickle through the ribs: the war reached the surface too.
		Kite(F, F.B.At(0.f, 0.f, 180.f), 0.f, 900.f, true, 91);
		const FVector Ch = F.B.At(-120.f, 0.f, 120.f);
		Bones(F, Ch, 0.f, 0.55f, 91);
		Sickle(F, Ch + FVector(0, 0, 30.f), FVector(0.3f, 0.6f, 0.8f), 1.1f);
		F.B.Line(Ch + FVector(-30.f, -40.f, 20.f), Ch + FVector(60.f, 0.f, 80.f), 1.6f, 4.f, Rgb(120, 96, 70) * 0.5f);
		F.B.Box(F.B.At(0.f, 0.f, 120.f), FVector(300.f, 200.f, 120.f));
	}

	void BreathVents(FFg& F, AWRFungalScenery* A)
	{
		// S8: a field of fissures round the Great Doline breathing warm, spore-laden air out and in on a slow cycle (60 s
		// out, 60 s in: real cave breathing); bones in the fissures where deepcaps grow (the nodes). The crust is the land's.
		for (int32 k = 0; k < 30; ++k)
		{
			const float Ang = 2.f * PI * FgH(101, k), R = 5200.f * FMath::Sqrt(FgH(101, k + 40));
			const FVector P = F.B.At(FMath::Cos(Ang) * R, FMath::Sin(Ang) * R, -4.f);
			const float L = 120.f + 300.f * FgH(101, k + 80);
			F.B.K.Add(FSurf::Stone(Rgb(14, 14, 12) * 0.6f, 0.95f), FVector(L, 30.f + 60.f * FgH(101, k + 120), 26.f), P, FRotator(0.f, FgH(101, k + 160) * 180.f, 0.f));
			F.Glow.Lathe(P + FVector(0, 0, 3.f), FVector::UpVector, 3.f, { FVector(0.f, 18.f, L * 0.48f), FVector(1.f, 12.f, L * 0.44f) }, 6, CyanC(), 0.4f);
			if (k % 3 == 0) F.B.Loop(TEXT("fungal.breathVent"), P + FVector(0, 0, 20.f), FRotator::ZeroRotator, 0.7f);
		}
		for (int32 b = 0; b < 3; ++b) Bones(F, F.B.At(FMath::Cos(b * 2.3f) * 3000.f, FMath::Sin(b * 2.3f) * 3000.f, 2.f), b * 70.f, 0.8f + 0.3f * b, 103 + b);
	}

	// ---------------------------------------------------------------- the surface kit and the plateau's decoration

	void SurfaceKit(FFg& F, AWRFungalScenery* A)
	{
		const FData& D = FData::Get();
		if (!D.Kit.IsValidIndex(A->Index)) return;
		const FData::FKit& K = D.Kit[A->Index];
		const int32 Sd = A->Index * 13 + 5;
		if (K.Kind == TEXT("glowcap_ring")) GlowRing(F, F.B.At(0.f, 0.f), Sd);
		else if (K.Kind == TEXT("host_cluster")) Bones(F, F.B.At(0.f, 0.f, 2.f), FgH(Sd, 1) * 360.f, 0.9f + 0.4f * K.V, Sd);
		else if (K.Kind == TEXT("puffball_field"))
		{
			for (int32 t = 0; t < 8; ++t) { const FVector P = F.B.At((FgH(Sd, t) - 0.5f) * 1400.f, (FgH(Sd, t + 9) - 0.5f) * 1400.f); F.B.K.Rod(OldWood(), P, P + FVector(0, 0, 70.f), 6.f); Mushroom(F, P + FVector(40.f, 0.f, 0.f), FVector::UpVector, 30.f, 50.f, ECap::Puff, 0.f, Sd + t, false); }
		}
		else if (K.Kind == TEXT("summited_niche"))
		{
			// A Deepfarmer clamped on a root over a doline's lip, face toward the Heart; a cache below it (the world cache).
			const FVector Root = F.B.At(0.f, 0.f, 260.f);
			F.B.Root({ F.B.At(-300.f, 0.f, -20.f), F.B.At(-120.f, 0.f, 120.f), Root, Root + FVector(160.f, 0.f, -40.f) }, 26.f, 10.f, RhizoC());
			Body(F, Root + FVector(60.f, 0.f, -10.f), FVector(1.f, 0.f, 0.f), EPose::Beam, Sd);
		}
		else if (K.Kind == TEXT("mite_nest"))
		{
			// Egg balls on a boulder's shaded face: pale clusters of beads 20-40 cm, the Mycomites' (steal one to tame).
			F.B.Rock(Sd, FVector(380.f, 300.f, 220.f), F.B.At(0.f, 0.f), FRotator(0.f, FgH(Sd, 1) * 360.f, 0.f), Rgb(150, 146, 134) * 0.55f, true, 30.f);
			for (int32 e = 0; e < 9; ++e) F.B.Ball(F.B.At(-160.f + (e % 3) * 30.f, -60.f + (e / 3) * 50.f, 60.f + (e % 2) * 40.f), 14.f + 8.f * FgH(Sd, e), Rgb(220, 214, 196) * 0.6f, 0.6f, 0.9f);
		}
		else if (K.Kind == TEXT("capling_meadow"))
		{
			for (int32 c = 0; c < 26; ++c) { const FVector P = F.B.At((FgH(Sd, c) - 0.5f) * 1600.f, (FgH(Sd, c + 30) - 0.5f) * 1600.f); if (c % 4 == 0) F.B.Tree(TEXT("fern"), c, P, 60.f + 40.f * FgH(Sd, c), FRotator(0.f, FgH(Sd, c) * 360.f, 0.f), 0.f); else Mushroom(F, P, FVector::UpVector, 12.f + 20.f * FgH(Sd, c + 60), 8.f + 12.f * FgH(Sd, c + 90), ECap::Honey, 0.3f, Sd + c, false, false, nullptr); }
		}
		else if (K.Kind == TEXT("shelf_deadwood"))
		{
			// A fallen juniper furred with shelf fungus (amadou), foxfire glowing in its rotten heart at night (fungal 1.2).
			F.B.Tree(TEXT("foxfire_log"), Sd, F.B.At(0.f, 0.f), 600.f, FRotator(0.f, FgH(Sd, 1) * 360.f, 0.f), 0.f);
			for (int32 s = 0; s < 6; ++s) Shelf(F, F.B.At(-200.f + s * 80.f, 30.f, 40.f), FVector(0.f, 1.f, 0.f), 25.f + 15.f * FgH(Sd, s), false, false, Sd + s);
			for (int32 s = 0; s < 5; ++s) F.B.N.Add(FoxfireGlow(1.4f), FVector(120.f, 12.f, 8.f), F.B.At(-220.f + s * 100.f, -10.f, 30.f), FRotator(0.f, FgH(Sd, s + 20) * 30.f, 0.f));
			F.B.Lamp(F.B.At(0.f, 0.f, 80.f), FoxC(), 500.f, 800.f);
		}
		else if (K.Kind == TEXT("doline_lookout"))
		{
			// A rim ledge with a view straight down: a carved stone seat and a cairn at the very lip.
			F.B.K.Add(Carved(), FVector(180.f, 50.f, 45.f), F.B.At(0.f, 0.f, 22.f));
			F.B.Box(F.B.At(0.f, 0.f, 22.f), FVector(90.f, 25.f, 22.f));
			for (int32 k = 0; k < 5; ++k) F.B.K.Add(Limestone(0.9f), FVector(50.f - k * 8.f, 44.f - k * 7.f, 22.f), F.B.At(-150.f, 120.f, 11.f + k * 21.f), FRotator(0.f, k * 41.f, 0.f));
		}
	}

	void Cell(FFg& F, AWRFungalScenery* A)
	{
		// The plateau's decoration (build cook 2.1.7): wind-bent juniper leaning away from the west wind, mossy limestone
		// boulders, salt-grass tufts, shelf-fungus deadwood; none on the paths, the camps, the sites or a doline's throat.
		const FWRLandDef* L = FData::Land();
		const FData& D = FData::Get();
		// (The Fungal land's own heightfield and zone letters: never a map file's, whose ground is the map's land.)
		if (!L || D.bMapFile) return;
		const int32 Sd = A->Index * 7 + 3;
		const FVector C0 = A->GetActorLocation();
		int32 Made = 0;
		for (int32 q = 0; q < 70 && Made < 40; ++q)
		{
			const FVector W = C0 + FVector((FgH(Sd, q) - 0.5f) * 20000.f, (FgH(Sd, q + 300) - 0.5f) * 20000.f, 0.f);
			const FVector2D M = L->ToMap(W);
			if (L->HfHiddenAt(M) || L->CoastDistance(M) < 15.f) continue;
			const TCHAR Z = L->GridLetter(M);
			if (Z != TEXT('1') && Z != TEXT('d')) continue;
			bool bClear = true;
			for (const FData::FHall& H : D.Halls) if (H.IsDoline() && FVector2D::Distance(FVector2D(W), FVector2D(H.At)) < H.Rx + 900.f) { bClear = false; break; }
			for (const FData::FSite& S : D.Sites) if (!S.bCave && FVector2D::Distance(FVector2D(W), FVector2D(S.At)) < (S.bLandmark ? FMath::Max(S.R, 3000.f) : 2500.f)) { bClear = false; break; }
			for (const FData::FRoute& R : D.Routes) if (WRLand::DistToPolyline(FVector2D(W), R.Pts) < 400.f) { bClear = false; break; }
			if (!bClear) continue;
			if (FVector2D::Distance(FVector2D(W), FVector2D(D.GreatAt)) < D.GreatR + 1500.f) continue;
			const FVector G = F.B.At(F.B.Local(W).X, F.B.Local(W).Y);
			const float N = FgH(Sd, q + 600);
			if (Z == TEXT('d'))
			{
				if (N > 0.7f) F.B.Rock(q, FVector(160.f, 140.f, 80.f) * (0.6f + N), G, FRotator(0.f, N * 360.f, 0.f), Rgb(196, 170, 120) * 0.6f, true, 30.f);
				continue;
			}
			if (N < 0.22f)
			{
				// Juniper, bent from the west (the sea wind): lean 10-25 degrees toward +X.
				F.B.Tree(TEXT("juniper"), q, G, 280.f + 380.f * FgH(Sd, q + 900), FRotator(-(10.f + 15.f * FgH(Sd, q + 1200)), 0.f, 0.f), -1.f);
			}
			else if (N < 0.4f)
			{
				F.B.Tree(TEXT("mossy_boulder"), q, G, 120.f + 180.f * FgH(Sd, q + 900), FRotator(0.f, FgH(Sd, q + 1500) * 360.f, 0.f), 100.f);
			}
			else if (N < 0.5f)
			{
				F.B.Rock(q, FVector(200.f, 170.f, 110.f) * (0.6f + FgH(Sd, q + 700)), G, FRotator(0.f, FgH(Sd, q + 800) * 360.f, 0.f), Rgb(167, 164, 152) * 0.62f, true, 30.f);
			}
			else if (N < 0.56f)
			{
				F.B.Tree(TEXT("fallen"), q, G, 500.f, FRotator(0.f, FgH(Sd, q + 1100) * 360.f, 0.f), 0.f);
				for (int32 s = 0; s < 3; ++s) Shelf(F, G + FVector(-100.f + s * 90.f, 20.f, 30.f), FVector(0.f, 1.f, 0.f), 22.f, false, false, q + s);
				F.B.N.Add(FoxfireGlow(1.2f), FVector(140.f, 10.f, 8.f), G + FVector(0, 0, 24.f), FRotator(0.f, FgH(Sd, q) * 180.f, 0.f));
			}
			else
			{
				F.B.Tree(TEXT("fern"), q, G, 50.f + 40.f * FgH(Sd, q + 900), FRotator(0.f, FgH(Sd, q + 1500) * 360.f, 0.f), 0.f);
			}
			++Made;
		}
	}
}

namespace WRFungalUnder
{
	bool Build(WRFungalLook::FFg& F, AWRFungalScenery* A);
}

void AWRFungalScenery::BuildFungal()
{
	using namespace WRFungalSurf;
	const FName K = Kind;
	const bool bLandmark = K == TEXT("ancestor_cap") || K == TEXT("kneeling_titan") || K == TEXT("ring_of_caps");
	const float Cull = bLandmark ? 0.f
		: bUnder ? WRTune(TEXT("fungalWorld.underCull"), 24000.f)
		: K == TEXT("cell") || K == TEXT("glowcap_ring") ? WRTune(TEXT("fungalWorld.decorCull"), 26000.f)
		: WRTune(TEXT("fungalWorld.siteCull"), 60000.f);
	WRForestLook::FBuild B(this, Cull);
	WRFungalLook::FFg F(B);
	bool bBuilt = true;
	if (K == TEXT("camp")) Camp(F, this);
	else if (K == TEXT("ancestor_cap")) AncestorCap(F, this);
	else if (K == TEXT("kneeling_titan")) KneelingTitan(F, this);
	else if (K == TEXT("ring_of_caps")) RingOfCaps(F, this);
	else if (K == TEXT("ringstones")) Ringstones(F, this);
	else if (K == TEXT("descent")) Descent(F, this);
	else if (K == TEXT("down_stair_terraces")) Terraces(F, this);
	else if (K == TEXT("knocker_cairn")) KnockerCairn(F, this);
	else if (K == TEXT("drying_yard")) DryingYard(F, this);
	else if (K == TEXT("grain_towers")) GrainTowers(F, this);
	else if (K == TEXT("puffball_cliffs")) PuffballCliffs(F, this);
	else if (K == TEXT("fallen_kite")) FallenKite(F, this);
	else if (K == TEXT("breath_vents")) BreathVents(F, this);
	else if (K == TEXT("cell")) Cell(F, this);
	else if (!bUnder && FWRFungalData::Get().Kit.IsValidIndex(Index) && FWRFungalData::Get().Kit[Index].bSurface && FWRFungalData::Get().Kit[Index].Id == SiteId) SurfaceKit(F, this);
	else bBuilt = WRFungalUnder::Build(F, this);
	if (!bBuilt)
	{
		UE_LOG(LogWildreach, Warning, TEXT("FUNGAL scenery: no builder for kind %s (%s)"), *K.ToString(), *SiteId.ToString());
		return;
	}
	// Under the rock the kit gives the faint light of its own the caverns' rock does (M_FungalRock's CaveAmbient; a tinted
	// block's glow is x4), so a stall or a stair reads against a glowing wall instead of as a black cut-out (12-06).
	if (GetNetMode() != NM_DedicatedServer)
	{
		const float Amb = WRTune(TEXT("fungalWorld.kitCaveGlow"), 0.008f);
		const FTransform& Tr = GetActorTransform();
		for (FWRLookBlock& Bl : F.B.Day)
		{
			if (Bl.Glow < Amb && (bUnder || WRFungal::UnderRock(Tr.TransformPosition(Bl.Centre)))) Bl.Glow = Amb;
		}
	}
	F.Finish();
	if (Cull > 0.f && GetNetMode() != NM_DedicatedServer)
	{
		for (UActorComponent* Cmp : GetComponents())
		{
			if (UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(Cmp)) I->SetCullDistances(0, int32(Cull));
		}
	}
}
