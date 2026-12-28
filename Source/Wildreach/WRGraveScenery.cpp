// The Graveyard's scenery (cooks/biome-graveyard.md 2.1-2.5, 2.14, 2.20; cooks/build-biome-graveyard.md 2.3-2.6): the
// dispatch from a place's kind to its builder, and the builders of the landmarks (L1 the Chapel of Nhal, L2 the Great
// Yew, L3 the Belfry, L4 the Bone Giant of Rootgrave, L5 the Lantern Stair), the camps, the lantern roads, the grave
// fields, the trees, the chalk stream and the pits. The hand sites and the kit are in WRGraveScenerySites.cpp, the
// catacombs in WRGraveCatacombs.cpp. Every place says why it stands where it does and how it meets the ground, the
// water and the player; built on every machine (no network cost), a dedicated server keeps the collision.

#include "WRGraveWorld.h"
#include "WRRiver.h"
#include "Misc/CommandLine.h"
#include "WRGraveLook.h"
#include "WRGraveTypes.h"
#include "WRGameState.h"
#include "WRLand.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace WRGraveLook;

namespace WRGraveSceneryImpl
{
	/** The places drawn at any range (the skyline, GY 2.3: read from 1 km). */
	bool IsLandmark(FName K)
	{
		return K == TEXT("chapel") || K == TEXT("great_yew") || K == TEXT("belfry") || K == TEXT("bone_giant") || K == TEXT("lantern_stair") || K == TEXT("stair") || K == TEXT("road");
	}
	bool IsKit(FName K)
	{
		return K == TEXT("mausoleum") || K == TEXT("mortsafe_cluster") || K == TEXT("soulstone_outcrop") || K == TEXT("kill_scene") || K == TEXT("wayside_toro")
			|| K == TEXT("bone_cairn") || K == TEXT("field") || K == TEXT("trees") || K == TEXT("bone_pit") || K == TEXT("lime_pit");
	}
}

// Builders in the other files.
namespace WRGraveSites
{
	bool Build(FBuild& B, AWRGraveScenery* A);
}
namespace WRGraveCatacombs
{
	bool Build(FBuild& B, AWRGraveScenery* A);
}

namespace WRGraveLandmarks
{
	using namespace WRGraveSceneryImpl;

	// ---------------------------------------------------------------- L1 the Chapel of Nhal
	/** A clustered pier: a core column ringed by four shafts (the Gothic pier), base and capital, rising H. */
	void Pier(FBuild& B, const FVector& Base, float H, float R)
	{
		const FSurf S = Limestone(0.9f);
		B.K.Add(S, FVector(R * 2.6f, R * 2.6f, 50.f), Base + FVector(0, 0, 25.f));
		B.K.Add(S, FVector(R * 2.f, R * 2.f, H), Base + FVector(0, 0, H * 0.5f + 50.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		for (int32 k = 0; k < 4; ++k)
		{
			const FVector O = FRotator(0.f, 45.f + 90.f * k, 0.f).Vector() * R * 0.95f;
			B.K.Add(Limestone(0.95f), FVector(R * 0.7f, R * 0.7f, H), Base + O + FVector(0, 0, H * 0.5f + 50.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		}
		B.K.Add(S, FVector(R * 2.8f, R * 2.8f, 40.f), Base + FVector(0, 0, H + 70.f));
		B.Box(Base + FVector(0, 0, (H + 90.f) * 0.5f), FVector(R * 1.2f, R * 1.2f, (H + 90.f) * 0.5f));
	}

	/** One bay of a wall along X (from X0 to X1 at Y, outward sign Out): a lancet window (Gothic, 1.2 x 5 m) dressed in
	 *  paler stone under a hood mould (its glass long gone: the lanterns inside show green through it at night), the wall
	 *  round it on its footing and plinth with a string course at the sill and a corbel table under its cornice, and the
	 *  buttress outside at X1, stepped, a pinnacle on it where the wall stands whole. Fall > 0: the wall's top broken down
	 *  to Fall, unevenly (slice 8: the walls were one block a bay on the ground's line, their tops ruled flat). */
	void WallBay(FBuild& B, float X0, float X1, float Y, float Out, float H, float Fall, int32 Salt, float WinW = 120.f)
	{
		using namespace WRGraveChapel;
		const float Xm = (X0 + X1) * 0.5f;
		const float Top = Fall > 0.f ? Fall : H;
		const FSurf S = Limestone(0.8f + 0.12f * B.Rand(Salt));
		// (a great window, WinW over 2 m, the transepts' ends: three lights under one arch, an oculus in its head)
		const bool bGreat = WinW > 200.f;
		const float Win = WinW, Sill = bGreat ? 320.f : 260.f, Spring = bGreat ? 700.f : 650.f, Apex = Spring + Win * 0.87f;
		const bool bHead = Top > Apex + 60.f;
		StoneWall(B, FVector2D(X0, Y), FVector2D(X1, Y), 0.f, H, Wall, S, Salt * 13 + 7, Sill - 7.f, true, Fall > 0.f ? H - Top : 0.f, false, true,
			Win, Sill, bHead ? Apex + 10.f : H + 200.f);
		const FSurf Glow = GraveLight(1.6f);
		if (bHead)
		{
			Lancet(B, FVector(Xm, Y, 0.f), Out * 90.f, Win, Sill, Spring, Wall, S, false, &Glow);
			// Tracery: the mullion and a quatrefoil at the head (a great window's two mullions and its oculus).
			if (bGreat)
			{
				for (const float Sd : { -1.f, 1.f }) B.K.Add(Limestone(1.f), FVector(18.f, 14.f, Spring - Sill + Win * 0.2f), FVector(Xm + Sd * Win / 6.f, Y, (Spring + Win * 0.2f + Sill) * 0.5f));
				B.K.Disc(Limestone(1.f), FVector(Xm, Y, Spring + Win * 0.48f), FVector(0.f, 1.f, 0.f), Win * 0.42f, 16.f);
				B.K.Disc(Black(0.35f), FVector(Xm, Y, Spring + Win * 0.48f), FVector(0.f, 1.f, 0.f), Win * 0.3f, 18.f);
				B.K.Add(Limestone(1.f), FVector(Win * 0.62f, 14.f, 14.f), FVector(Xm, Y, Spring + Win * 0.2f));
			}
			else
			{
				B.K.Add(Limestone(1.f), FVector(16.f, 10.f, Spring - Sill), FVector(Xm, Y, (Spring + Sill) * 0.5f));
				B.K.Disc(Limestone(1.f), FVector(Xm, Y, Spring + 50.f), FVector(0.f, 1.f, 0.f), 34.f, 14.f);
			}
		}
		else
		{
			// The head fell with the wall's top: its jambs stand to the break.
			for (const float Sd : { -1.f, 1.f }) B.K.Add(S.Dim(1.1f), FVector(16.f, Wall + 8.f, Top - Sill - 30.f * B.Rand(Salt + int32(Sd))), FVector(Xm + Sd * (Win * 0.5f + 8.f), Y, Sill + (Top - Sill) * 0.5f));
			B.K.Add(S.Dim(1.1f), FVector(Win + 36.f, Wall + 22.f, 12.f), FVector(Xm, Y, Sill - 6.f));
			B.N.Add(Glow, FVector(Win - 14.f, 4.f, Top - Sill - 40.f), FVector(Xm, Y - Out * 30.f, (Top + Sill) * 0.5f - 20.f));
		}
		// The corbel table under the cornice (outside) where the wall stands whole.
		if (Fall <= 0.f) for (float X = X0 + 34.f; X < X1 - 20.f; X += 58.f) B.K.Add(S.Dim(1.06f), FVector(18.f, 24.f, 26.f), FVector(X, Y + Out * (Wall * 0.5f + 12.f), H - 36.f));
		Buttress(B, FVector(X1, Y + Out * Wall * 0.5f, 0.f), Out > 0.f ? 90.f : -90.f, 76.f, 150.f, Top * 0.92f, S, Fall <= 0.f);
	}

	/** The vault's ribs (slice 8: the transverse ribs were rows of thin boxes rising 22 m over the walls, white wire
	 *  against the sky): the generated ribs (moulded, in voussoirs), each springing from a vaulting shaft on the wall's
	 *  inner face; three fallen to their stubs, their stones on the floor; the web's last pieces on the ribs' backs by
	 *  the walls (the vault fell from its crown); diagonal ribs over the crossing. */
	void Vault(FBuild& B, float H)
	{
		using namespace WRGraveChapel;
		const float Zs = H - 420.f;           // the springing
		const float Squash = 0.8f;            // the arch's rise: 12 m over the springing
		const FSurf Rs = Limestone(0.74f).WithPattern(WRLookPattern::Plaster);
		TArray<bool> Whole;
		for (int32 k = 0; k <= 12; ++k) Whole.Add(k >= 1 && k <= 11 && k != 9 && k != 2 && k != 5 && k != 10);
		for (int32 k = 1; k < 12; ++k)
		{
			if (k == 9) continue;   // (the crossing: its diagonal ribs)
			const float X = -NaveHalfX + k * Bay;
			// The vaulting shafts the rib springs from: a half-round shaft up the wall's inner face from a base on the floor
			// to a capital at the springing.
			for (const float Sd : { -1.f, 1.f })
			{
				const float Y = Sd * (NaveHalfY - 16.f);
				B.K.Add(Limestone(0.92f), FVector(44.f, 44.f, Zs - 70.f), FVector(X, Y, (Zs - 70.f) * 0.5f + 40.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
				B.K.Add(Limestone(0.85f), FVector(70.f, 50.f, 50.f), FVector(X, Sd * (NaveHalfY - 22.f), 25.f));
				B.K.Add(Limestone(1.02f), FVector(96.f, 64.f, 40.f), FVector(X, Sd * (NaveHalfY - 28.f), Zs - 40.f));
				B.K.Add(Limestone(1.06f), FVector(110.f, 74.f, 12.f), FVector(X, Sd * (NaveHalfY - 32.f), Zs - 14.f));
			}
			if (Whole[k])
			{
				Gen(B, TEXT("SM_GraveRib_A"), Rs, FVector(X, 0.f, Zs), FRotator::ZeroRotator, FVector(1.f, 1.f, Squash));
				// The carved boss at its apex (round 2: the ribs read plain): a round boss with a ring of leaves.
				const float Za = Zs + 1494.f * Squash - 70.f;
				B.K.Add(Rs.Dim(1.05f), FVector(110.f, 110.f, 70.f), FVector(X, 0.f, Za), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
				for (int32 l = 0; l < 8; ++l) B.K.Add(Rs.Dim(0.95f), FVector(34.f, 18.f, 26.f), FVector(X, 0.f, Za - 30.f) + FRotator(0.f, 45.f * l, 0.f).Vector() * 48.f, FRotator(-30.f, 45.f * l, 0.f), EWRLookMesh::Sphere);
				B.K.Add(Rs.Dim(0.9f), FVector(46.f, 46.f, 30.f), FVector(X, 0.f, Za - 44.f), FRotator::ZeroRotator, EWRLookMesh::Sphere);
			}
			else
			{
				// Its stubs either side, and its fallen stones on the floor below.
				Gen(B, TEXT("SM_GraveRib_B"), Rs, FVector(X, 0.f, Zs), FRotator::ZeroRotator, FVector(1.f, 1.f, Squash));
				Gen(B, TEXT("SM_GraveRib_C"), Rs, FVector(X, 0.f, Zs), FRotator::ZeroRotator, FVector(1.f, -1.f, Squash));
				for (int32 s = 0; s < 9; ++s)
				{
					const float Y = (s - 4.f) * 190.f + 80.f * (B.Rand(k * 11 + s) - 0.5f);
					const float Xs = X + 160.f * (B.Rand(k * 13 + s) - 0.5f);
					B.K.Add(Limestone(0.78f + 0.12f * B.Rand(s)).WithPattern(WRLookPattern::Plaster), FVector(70.f + 50.f * B.Rand(k + s), 84.f, 110.f), FVector(Xs, Y, GZ(B, Xs, Y) + 30.f), FRotator(70.f + 30.f * B.Rand(s + 3), 360.f * B.Rand(k * 7 + s), 20.f * B.Rand(s + 5)));
				}
			}
		}
		// The web by the walls in each bay whose two ribs spring there (both stand, or one stands and the other's stub).
		for (int32 k = 1; k < 11; ++k)
		{
			if (k == 8 || k == 9) continue;   // (the crossing's bays: the transept's open sides)
			const float Xm = -NaveHalfX + (k + 0.5f) * Bay;
			for (const float Sd : { -1.f, 1.f })
			{
				if (!Whole[k] && !Whole[k + 1] && B.Rand(k * 3 + int32(Sd)) < 0.7f) continue;
				if (B.Rand(k * 5 + int32(Sd) + 40) < 0.18f) continue;
				Gen(B, TEXT("SM_GraveVault_A"), Rs.Dim(0.97f), FVector(Xm, 0.f, Zs), FRotator::ZeroRotator, FVector(1.f, Sd < 0.f ? 1.f : -1.f, Squash));
			}
		}
		// The crossing: two diagonal ribs corner to corner (the transept walls' ends), a little lower.
		for (const float S2 : { -1.f, 1.f })
		{
			const FVector2D A0(TransX0, -S2 * TransHalfY * 0.6f), A1(TransX1, S2 * TransHalfY * 0.6f);
			const FVector2D Dd = A1 - A0;
			const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Dd.Y, Dd.X)) - 90.f;
			const float Span = float(Dd.Size()) / 2600.f;
			Gen(B, TEXT("SM_GraveRib_A"), Rs, FVector((A0 + A1) * 0.5f, Zs), FRotator(0.f, Yaw, 0.f), FVector(0.9f, Span, Squash * 0.82f));
		}
		// A boss at the crossing where they met, fallen: lying on the floor below.
		B.K.Add(Rs.Dim(1.05f), FVector(150.f, 150.f, 90.f), FVector((TransX0 + TransX1) * 0.5f + 120.f, 160.f, GZ(B, (TransX0 + TransX1) * 0.5f + 120.f, 160.f) + 30.f), FRotator(12.f, 30.f, 8.f), EWRLookMesh::Cylinder);
	}

	/** The churchyard round the chapel (slice 8: it stood alone in an empty field): a coped stone wall round it with gaps
	 *  and gate piers where the roads come through; graves in loose north-south rows facing east, thickest on the
	 *  chapel's sides and thinning toward the wall; chest tombs among them, a railed family plot, two small mausoleums,
	 *  hollies; a flagged path from the west gate to the tower door with two lit tōrō at the gate. Clear of the chapel, its
	 *  crypt house, the roads, the pond and the places near it, and of ground too steep for a grave. */
	void Churchyard(FBuild& B)
	{
		using namespace WRGraveChapel;
		const FWRGraveData& D = FWRGraveData::Get();
		const FVector Cs = B.Local(D.ChapelStair);
		const FVector Pond = B.Local(D.PondAt);
		const float PondR = FMath::Max(D.PondRadii.X, D.PondRadii.Y);
		const FVector Me = B.T.GetLocation();
		TArray<FVector> Others;
		for (const FWRGraveData::FSite& S : D.Sites) if (FVector::Dist2D(S.At, Me) > 100.f && FVector::Dist2D(S.At, Me) < 20000.f) Others.Add(B.Local(S.At));
		for (const FWRGraveData::FSite& S : D.Kit) if (FVector::Dist2D(S.At, Me) < 20000.f) Others.Add(B.Local(S.At));
		// (round 2: the south wall ran along the island road and past the Lantern Pond's edge, a long straight wall between
		// them; it now stands north of the road, the road and the pond outside the yard)
		const float X0 = -6600.f, X1 = 6400.f, Y0 = -2950.f, Y1 = 4600.f;
		const FVector2D Gate(X0, -350.f), Door(TowerX - TowerHalf - 60.f, 0.f);
		const auto Clear = [&](const FVector2D& P, float M) -> bool
		{
			if (FMath::PointDistToSegment(FVector(P, 0.f), FVector(Gate, 0.f), FVector(Door, 0.f)) < 280.f + M) return false;
			if (P.X < X0 + 250.f || P.X > X1 - 250.f || P.Y < Y0 + 250.f || P.Y > Y1 - 250.f) return false;
			if (P.X > -NaveHalfX - 450.f - M && P.X < NaveHalfX + 200.f && FMath::Abs(P.Y) < NaveHalfY + 450.f + M) return false;
			if (P.X > TransX0 - 450.f - M && P.X < TransX1 + 450.f + M && FMath::Abs(P.Y) < TransHalfY + 450.f + M) return false;
			if (FVector2D(P.X - NaveHalfX, P.Y).Size() < ApseR + 600.f + M) return false;
			if (P.X > TowerX - TowerHalf - 900.f - M && P.X < -NaveHalfX && FMath::Abs(P.Y) < TowerHalf + 600.f + M) return false;
			if (FMath::Abs(P.X - Cs.X) < 460.f + 350.f + M && FMath::Abs(P.Y - Cs.Y) < 460.f + 350.f + M) return false;
			if (FVector2D(P.X - Pond.X, P.Y - Pond.Y).Size() < PondR + 800.f + M) return false;
			for (const FVector& O : Others) if (FVector2D(P.X - O.X, P.Y - O.Y).Size() < 1400.f + M) return false;
			if (!OffRoads(B, FVector(P, 0.f), 320.f + M)) return false;
			// (not on a bank too steep for a grave)
			const float Gx = GZ(B, P.X + 150.f, P.Y) - GZ(B, P.X - 150.f, P.Y), Gy = GZ(B, P.X, P.Y + 150.f) - GZ(B, P.X, P.Y - 150.f);
			return FMath::Sqrt(Gx * Gx + Gy * Gy) < 160.f;
		};
		YardWall(B, { FVector2D(X0, Y0), FVector2D(X0, Y1), FVector2D(X1, Y1), FVector2D(X1, Y0), FVector2D(X0, Y0) }, 120.f, 60.f, GreyStone(0.88f), 707);
		// The graves: rows north to south every 4.2 m, a grave every 2.6 m along them, each a little off its line.
		int32 Salt = 5000, Made = 0;
		for (float X = X0 + 500.f; X < X1 - 300.f; X += 420.f)
		{
			for (float Y = Y0 + 400.f; Y < Y1 - 300.f; Y += 260.f)
			{
				++Salt;
				const FVector2D P(X + 60.f * (B.Rand(Salt) - 0.5f) + 25.f * FMath::Sin(Y * 0.0011f), Y + 50.f * (B.Rand(Salt + 1) - 0.5f));
				// thickest by the chapel's walls, thinning outward
				const float Off = FMath::Max(0.f, FMath::Abs(P.Y) - NaveHalfY - 400.f) + FMath::Max(0.f, FMath::Abs(P.X) - NaveHalfX - 600.f);
				if (B.Rand(Salt + 2) < 0.22f + 0.45f * FMath::Clamp(Off / 3200.f, 0.f, 1.f)) continue;
				if (!Clear(P, 0.f) || !Clear(P + FVector2D(220.f, 0.f), 0.f)) continue;
				Grave(B, GAt(B, P.X, P.Y), 0.f, Salt * 7);
				++Made;
			}
		}
		// A railed family plot: four of a family inside iron railings on a kerb.
		const FVector2D Plot(-2400.f, Y1 - 1300.f);
		if (Clear(Plot, 300.f))
		{
			const float Hx = 330.f, Hy = 420.f;
			Railing(B, Plot + FVector2D(-Hx, -Hy), Plot + FVector2D(Hx, -Hy));
			Railing(B, Plot + FVector2D(-Hx, Hy), Plot + FVector2D(Hx, Hy));
			Railing(B, Plot + FVector2D(-Hx, -Hy), Plot + FVector2D(-Hx, Hy));
			Railing(B, Plot + FVector2D(Hx, -Hy), Plot + FVector2D(Hx, -110.f));
			Railing(B, Plot + FVector2D(Hx, 110.f), Plot + FVector2D(Hx, Hy));
			for (int32 i = 0; i < 4; ++i) Grave(B, GAt(B, Plot.X - 200.f, Plot.Y - 300.f + i * 200.f), 0.f, 9100 + i * 13, i == 1 ? 1 : 0);
		}
		// Two small mausoleums on the north side, their doors to the chapel.
		const FVector2D Maus[2] = { FVector2D(-4800.f, Y1 - 900.f), FVector2D(4300.f, Y1 - 950.f) };
		for (int32 m = 0; m < 2; ++m)
		{
			if (!Clear(Maus[m], 350.f)) continue;
			const FVector Base = GAt(B, Maus[m].X, Maus[m].Y);
			const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(-Maus[m].Y, -Maus[m].X * 0.3f));
			WRGraveLook::Mausoleum(B, Base, Yaw, 380.f, 480.f, 360.f, m == 0 ? 0 : 1, 9201 + m * 7);
		}
		// Churchyard yews (round 2: hollies) about the yard, their dark domes against the chalk: two by the west gate, the
		// rest along the walls.
		const FVector2D YewAt[9] = { FVector2D(X0 + 700.f, -1300.f), FVector2D(X0 + 700.f, 900.f), FVector2D(X0 + 700.f, Y1 - 700.f), FVector2D(X1 - 750.f, Y1 - 800.f),
			FVector2D(-1200.f, Y1 - 600.f), FVector2D(1800.f, Y1 - 700.f), FVector2D(X1 - 800.f, 1400.f), FVector2D(4500.f, Y0 + 700.f), FVector2D(X1 - 900.f, -1800.f) };
		for (int32 i = 0; i < 9; ++i)
		{
			if (!Clear(YewAt[i], 150.f)) continue;
			const float H = 900.f + 450.f * B.Rand(i + 300);
			Yew(B, GAt(B, YewAt[i].X, YewAt[i].Y), H, H * (0.75f + 0.2f * B.Rand(i + 320)), 4100 + i * 17);
		}
		// The west gate's path: worn flags from the gap in the wall to the tower door, a lit tōrō either side at the gate.
		const float PLen = float((Door - Gate).Size());
		const FVector2D PU = (Door - Gate) / FMath::Max(1.f, PLen);
		const float PYaw = FMath::RadiansToDegrees(FMath::Atan2(PU.Y, PU.X));
		for (float d = 60.f; d < PLen; d += 115.f)
		{
			const FVector2D P = Gate + PU * d;
			for (const float Sd : { -1.f, 1.f })
			{
				const FVector2D Q = P + FVector2D(-PU.Y, PU.X) * Sd * (55.f + 10.f * B.Rand(int32(d) + int32(Sd)));
				B.K.Add(GreyStone(0.72f + 0.2f * B.Rand(int32(d) * 3 + int32(Sd))), FVector(100.f, 96.f, 14.f), GAt(B, Q.X, Q.Y, 3.f), FRotator(0.f, PYaw + 6.f * (B.Rand(int32(d) + 9) - 0.5f), 0.f));
			}
		}
		for (const float Sd : { -1.f, 1.f })
		{
			const FVector2D T = Gate + FVector2D(350.f, Sd * 420.f);
			Toro(B, GAt(B, T.X, T.Y, -6.f), 0.f, 0.9f, true);
			B.Box(GAt(B, T.X, T.Y, 85.f), FVector(28.f, 28.f, 85.f));
		}
		UE_LOG(LogWildreach, Verbose, TEXT("GRAVEYARD the chapel's churchyard: %d graves"), Made);
	}

	void Chapel(FBuild& B, AWRGraveScenery* A)
	{
		using namespace WRGraveChapel;
		// The roofless Gothic chapel on the heights (GY 2.14 arena; L1): the Mourners' greatest building and where Nhal
		// still mourns. 12 bays of nave with lancets, a transept, an apse to the east holding the lantern rack and the
		// subclass altar, the broken bell tower at the west end where you come in from the Funeral Road. Only the rib
		// arches of the vault survive, so the bruise sky shows through and the Keen carries. The terrace it stands on
		// was flattened by the generator; the floor's flags sit 3 cm proud of it. Round it, its churchyard.
		const float H = WallH;
		// Floor: flagstones 1.4 x 1 m in running bond over the nave, the transept and the apse.
		for (float X = -NaveHalfX + 70.f; X < NaveHalfX + ApseR; X += 140.f)
		{
			for (float Y = -TransHalfY + 50.f; Y < TransHalfY; Y += 100.f)
			{
				const bool bNave = FMath::Abs(Y) < NaveHalfY && X < NaveHalfX;
				const bool bTrans = X > TransX0 && X < TransX1;
				const bool bApse = X >= NaveHalfX && FVector2D(X - NaveHalfX, Y).Size() < ApseR;
				if (!bNave && !bTrans && !bApse) continue;
				const float Off = (int32((Y + 3000.f) / 100.f) % 2) * 70.f;
				B.K.Add(Limestone(0.72f + 0.2f * B.Rand(int32(X * 3 + Y))), FVector(136.f, 96.f, 8.f), FVector(X + Off - 35.f, Y, GZ(B, X, Y) + 1.f));
			}
		}
		// The nave's long walls, bay by bay (the transept's bays open), their tops broken lower toward the west.
		for (int32 k = 0; k < 12; ++k)
		{
			const float X0 = -NaveHalfX + k * Bay, X1 = X0 + Bay;
			const bool bTrans = X0 >= TransX0 - 10.f && X1 <= TransX1 + 10.f;
			for (const float Side : { -1.f, 1.f })
			{
				if (bTrans) continue;
				const float Fall = (k < 3 && B.Rand(k * 7 + int32(Side)) < 0.6f) ? H * (0.45f + 0.3f * B.Rand(k + 40)) : 0.f;
				WallBay(B, X0, X1, Side * (NaveHalfY + Wall * 0.5f), Side, H, Fall, k * 3 + int32(Side));
			}
		}
		// The transept: its end walls with a great window, its side walls.
		for (const float Side : { -1.f, 1.f })
		{
			const float Y = Side * (TransHalfY + Wall * 0.5f);
			WallBay(B, TransX0, TransX1, Y, Side, H, 0.f, 90 + int32(Side), 380.f);
			for (const float X : { TransX0, TransX1 })
			{
				const float Xw = X + (X == TransX0 ? -Wall * 0.5f : Wall * 0.5f);
				StoneWall(B, FVector2D(Xw, Side * (NaveHalfY + Wall)), FVector2D(Xw, Side * (TransHalfY + Wall)), 0.f, H, Wall, Limestone(0.86f), 120 + int32(X) + int32(Side), 253.f, true, 0.f, true, true);
			}
		}
		// The apse: a half ring of wall in nine faces round the east end, lancets in every other.
		for (int32 s = 0; s < 9; ++s)
		{
			const float A0 = FMath::DegreesToRadians(-90.f + 20.f * s - 0.6f), A1 = FMath::DegreesToRadians(-90.f + 20.f * (s + 1) + 0.6f), Am = (A0 + A1) * 0.5f;
			const float Rw = ApseR + Wall * 0.5f;
			const FVector2D P0(NaveHalfX + FMath::Cos(A0) * Rw, FMath::Sin(A0) * Rw), P1(NaveHalfX + FMath::Cos(A1) * Rw, FMath::Sin(A1) * Rw);
			const bool bWin = s % 2 == 1;
			const FSurf S = Limestone(0.84f + 0.1f * B.Rand(s + 60));
			StoneWall(B, P0, P1, 0.f, H, Wall, S, 600 + s * 17, 253.f, true, 0.f, false, true, bWin ? 120.f : 0.f, 260.f, 650.f + 104.f + 10.f);
			if (bWin)
			{
				const FSurf Glow = GraveLight(1.8f);
				const FVector2D Pm = (P0 + P1) * 0.5f;
				Lancet(B, FVector(Pm, 0.f), FMath::RadiansToDegrees(Am), 120.f, 260.f, 650.f, Wall, S, false, &Glow);
			}
			if (s > 0) Buttress(B, FVector(P0 + FVector2D(FMath::Cos(A0), FMath::Sin(A0)) * Wall * 0.5f, 0.f), FMath::RadiansToDegrees(A0), 70.f, 140.f, H * 0.88f, S, true);
		}
		// Where the nave meets the narrower apse: a short wall each side closing the step.
		for (const float Side : { -1.f, 1.f }) StoneWall(B, FVector2D(NaveHalfX - 10.f, Side * (NaveHalfY + Wall)), FVector2D(NaveHalfX - 10.f, Side * (ApseR - 10.f)), 0.f, H, Wall, Limestone(0.86f), 660 + int32(Side), 253.f, true, 0.f, true, true);
		// The west wall either side of the tower: broken lower.
		for (const float Side : { -1.f, 1.f })
		{
			StoneWall(B, FVector2D(-NaveHalfX - Wall * 0.5f, Side * TowerHalf), FVector2D(-NaveHalfX - Wall * 0.5f, Side * (NaveHalfY + Wall)), 0.f, H * 0.8f, Wall, Limestone(0.84f), 700 + int32(Side), 253.f, true, H * 0.22f, true, true);
		}
		{
			// The tower: 7 m square, its walls hollow round the stair; it leans 8 degrees to the south-west and its top
			// is broken off at 30 m. The door arch (3 m by 6 m) through both its east and west faces.
			const FRotator Lean(0.f, 0.f, -TowerLean * 0.6f);
			const FVector Foot(TowerX, 0.f, 0.f);
			const auto P = [&](float X, float Y, float Z) { return Foot + FRotator(TowerLean * 0.8f, 0.f, -TowerLean * 0.6f).RotateVector(FVector(X, Y, Z)); };
			const FRotator R(TowerLean * 0.8f, 0.f, -TowerLean * 0.6f);
			const float T = 110.f;
			for (int32 Face = 0; Face < 4; ++Face)
			{
				const float Ang = 90.f * Face;
				const FVector N = FRotator(0.f, Ang, 0.f).Vector();
				const FVector Sd = FRotator(0.f, Ang + 90.f, 0.f).Vector();
				const bool bDoor = Face == 0 || Face == 2;
				const float Top = TowerH - (Face == 1 ? 420.f : Face == 3 ? 900.f : 200.f);
				if (bDoor)
				{
					for (const float S2 : { -1.f, 1.f }) B.K.Add(Limestone(0.85f), FVector(T, (TowerHalf * 2.f - 300.f) * 0.5f, Top), P(N.X * (TowerHalf - T * 0.5f) + Sd.X * S2 * (150.f + (TowerHalf * 2.f - 300.f) * 0.25f), N.Y * (TowerHalf - T * 0.5f) + Sd.Y * S2 * (150.f + (TowerHalf * 2.f - 300.f) * 0.25f), Top * 0.5f), R + FRotator(0.f, Ang, 0.f));
					B.K.Add(Limestone(0.85f), FVector(T, 300.f, Top - 760.f), P(N.X * (TowerHalf - T * 0.5f), N.Y * (TowerHalf - T * 0.5f), 760.f + (Top - 760.f) * 0.5f), R + FRotator(0.f, Ang, 0.f));
					PointedArch(B, P(N.X * (TowerHalf - T * 0.5f), N.Y * (TowerHalf - T * 0.5f), 0.f), Ang, 300.f, 480.f, 28.f, T + 8.f, Limestone(1.f), 5);
					PointedArch(B, P(N.X * (TowerHalf - T * 0.5f), N.Y * (TowerHalf - T * 0.5f), 0.f), Ang, 360.f, 470.f, 16.f, T + 26.f, Limestone(1.08f), 6);
				}
				else
				{
					B.K.Add(Limestone(0.85f), FVector(T, TowerHalf * 2.f, Top), P(N.X * (TowerHalf - T * 0.5f), N.Y * (TowerHalf - T * 0.5f), Top * 0.5f), R + FRotator(0.f, Ang, 0.f));
					// Belfry openings near the top on the solid faces, louvres long gone; slit windows lighting the stair.
					B.K.Add(Black(0.6f), FVector(T + 4.f, 120.f, 300.f), P(N.X * (TowerHalf - T * 0.5f), N.Y * (TowerHalf - T * 0.5f), Top - 500.f), R + FRotator(0.f, Ang, 0.f));
					for (const float Zw : { 900.f, 1700.f }) B.K.Add(Black(0.55f), FVector(T + 4.f, 30.f, 150.f), P(N.X * (TowerHalf - T * 0.5f), N.Y * (TowerHalf - T * 0.5f), Zw), R + FRotator(0.f, Ang, 0.f));
				}
				// String courses at each stage, angle buttresses at the corners; lichen on the faces.
				for (const float Zs : { 800.f, 1600.f, 2400.f }) if (Zs < Top) B.K.Add(Limestone(1.05f), FVector(T + 20.f, TowerHalf * 2.f + 20.f, 18.f), P(N.X * (TowerHalf - T * 0.5f), N.Y * (TowerHalf - T * 0.5f), Zs), R + FRotator(0.f, Ang, 0.f));
				const FVector Corner = N * TowerHalf + Sd * TowerHalf;
				B.K.Add(Limestone(0.9f), FVector(90.f, 90.f, Top * 0.7f), P(Corner.X, Corner.Y, Top * 0.35f), R + FRotator(0.f, Ang + 45.f, 0.f));
				Weather(B, P(N.X * (TowerHalf - T * 0.5f), N.Y * (TowerHalf - T * 0.5f), Top * 0.4f), R + FRotator(0.f, Ang + 90.f, 0.f), TowerHalf * 1.6f, Top * 0.7f, T * 0.5f, 820 + Face * 9, 4);
				// Its footing: a plinth stepping out round its foot down into the ground (not leaning: it settled on it).
				const FVector2D Fm(TowerX + N.X * (TowerHalf + 10.f), N.Y * (TowerHalf + 10.f));
				const float Lo = FMath::Min(GZ(B, Fm.X + N.X * 60.f, Fm.Y + N.Y * 60.f), 0.f);
				const FRotator Rf(0.f, Ang + 90.f, 0.f);
				if (bDoor) for (const float S2 : { -1.f, 1.f }) B.K.Add(Limestone(0.78f), FVector(TowerHalf - 150.f + 40.f, T + 50.f, 90.f - Lo + 40.f), FVector(Fm.X + Sd.X * S2 * (150.f + (TowerHalf - 150.f) * 0.5f + 20.f), Fm.Y + Sd.Y * S2 * (150.f + (TowerHalf - 150.f) * 0.5f + 20.f), (90.f + Lo - 40.f) * 0.5f), Rf);
				else B.K.Add(Limestone(0.78f), FVector(TowerHalf * 2.f + 140.f, T + 50.f, 90.f - Lo + 40.f), FVector(Fm.X, Fm.Y, (90.f + Lo - 40.f) * 0.5f), Rf);
			}
			// The broken top: jagged stones round the ruined belfry stage, one fallen on the ground at its foot.
			for (int32 k = 0; k < 7; ++k) B.K.Add(Limestone(0.8f), FVector(70.f + 40.f * B.Rand(k), 50.f, 60.f + 90.f * B.Rand(k + 9)), P((k % 3 - 1) * 200.f, (k / 3 - 1) * 200.f, TowerH - 180.f + 60.f * B.Rand(k + 2)), R + FRotator(10.f * B.Rand(k + 5), 30.f * k, 0.f));
			B.K.Add(Limestone(0.8f), FVector(160.f, 110.f, 90.f), Foot + FVector(-700.f, 400.f, GZ(B, TowerX - 700.f, 400.f) + 40.f), FRotator(12.f, 34.f, 8.f));
			B.Box(Foot + FVector(-700.f, 400.f, GZ(B, TowerX - 700.f, 400.f) + 45.f), FVector(80.f, 55.f, 45.f), FRotator(0.f, 34.f, 0.f));
			// Collision: the four walls (a box each, the doors' gaps between the jambs).
			for (int32 Face = 0; Face < 4; ++Face)
			{
				const float Ang = 90.f * Face;
				const FVector N = FRotator(0.f, Ang, 0.f).Vector(), Sd = FRotator(0.f, Ang + 90.f, 0.f).Vector();
				if (Face == 0 || Face == 2) for (const float S2 : { -1.f, 1.f }) B.Box(P(N.X * (TowerHalf - T * 0.5f) + Sd.X * S2 * 250.f, N.Y * (TowerHalf - T * 0.5f) + Sd.Y * S2 * 250.f, TowerH * 0.45f), FVector(T * 0.5f, 100.f, TowerH * 0.45f), R + FRotator(0.f, Ang, 0.f));
				else B.Box(P(N.X * (TowerHalf - T * 0.5f), N.Y * (TowerHalf - T * 0.5f), TowerH * 0.45f), FVector(T * 0.5f, TowerHalf, TowerH * 0.45f), R + FRotator(0.f, Ang, 0.f));
			}
		}
		Vault(B, H);
		// The 8 piers (cover from the Keen) and the broken pews (low: they block nothing).
		for (int32 i = 0; i < 8; ++i) { const FVector2D P = Pillar(i); Pier(B, FVector(P.X, P.Y, GZ(B, P.X, P.Y)), H - 400.f, 55.f); }
		// A lantern hung on each pier toward the nave's middle (slice 8: by night the nave was black but for the apse; the
		// lanterns are part of Nhal's dark, the chapel's lamps going out with them).
		for (int32 i = 0; i < 8; ++i)
		{
			const FVector2D P = Pillar(i);
			const float Sd = P.Y > 0.f ? -1.f : 1.f;
			const FVector L(P.X, P.Y + Sd * 110.f, GZ(B, P.X, P.Y) + 330.f);
			B.K.Rod(Iron(), FVector(P.X, P.Y + Sd * 60.f, L.Z + 60.f), FVector(P.X, P.Y + Sd * 110.f, L.Z + 60.f), 3.f);
			B.Line(FVector(P.X, P.Y + Sd * 110.f, L.Z + 60.f), L + FVector(0, 0, 18.f), 0.6f, 0.f, RopeC(), 2);
			B.K.Add(Paper(0.8f), FVector(26.f, 26.f, 34.f), L, FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			B.K.Add(Black(), FVector(28.f, 28.f, 4.f), L + FVector(0, 0, 18.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			B.N.Add(GraveLight(4.f), FVector(27.f, 27.f, 34.f), L, FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			B.Lamp(L, GraveLightC(), 14000.f, 2000.f);
		}
		// (round 2: by night only the windows read) The grave-light spilling out of the lancets onto the walls' faces and
		// the graves outside: a lamp outside every other bay each side, a few metres out, low.
		for (int32 k = 0; k < 12; k += 3)
		{
			const float X = -NaveHalfX + (k + 0.5f) * Bay;
			if (X > TransX0 - 200.f && X < TransX1 + 200.f) continue;
			for (const float Sd : { -1.f, 1.f }) B.Lamp(FVector(X, Sd * (NaveHalfY + Wall + 450.f), GZ(B, X, Sd * (NaveHalfY + 600.f)) + 450.f), GraveLightC(), 16000.f, 2400.f);
		}
		for (int32 r = 0; r < 9; ++r)
		{
			for (const float S2 : { -1.f, 1.f })
			{
				if (B.Rand(r * 5 + int32(S2) + 77) < 0.3f) continue;
				const float X = -NaveHalfX + 300.f + r * 260.f, Y = S2 * 330.f;
				const float Z = GZ(B, X, Y);
				const float Broke = B.Rand(r * 13 + int32(S2)) < 0.4f ? 25.f : 0.f;
				B.K.Add(Timber(0.7f), FVector(40.f, 420.f, 6.f), FVector(X, Y, Z + 44.f), FRotator(0.f, 0.f, Broke));
				B.K.Add(Timber(0.65f), FVector(6.f, 420.f, 60.f), FVector(X - 22.f, Y, Z + 70.f), FRotator(0.f, 0.f, Broke * 0.5f));
				for (const float E : { -190.f, 190.f }) B.K.Add(Timber(0.6f), FVector(44.f, 6.f, 90.f), FVector(X, Y + E, Z + 45.f));
			}
		}
		// The road's staked graves come up to the door; the run-back stone stands by the pond (the boss track).
		// The apse's lantern rack: five tiers of shelves on a timber frame, hundreds of lanterns (lit, and their light).
		{
			const FVector2D Rk = Rack();
			const float Z = GZ(B, Rk.X, Rk.Y);
			for (int32 t = 0; t < 5; ++t)
			{
				for (int32 s = -6; s <= 6; ++s)
				{
					const float Ang = FMath::DegreesToRadians(180.f + s * 12.f);
					const float Rr = 500.f + t * 60.f;
					const FVector C(Rk.X - 400.f + FMath::Cos(Ang) * -Rr * 0.3f + 200.f, FMath::Sin(Ang) * Rr * 1.1f, Z + 80.f + t * 90.f);
					B.K.Add(Timber(0.6f), FVector(30.f, 120.f, 5.f), C, FRotator(0.f, FMath::RadiansToDegrees(Ang), 0.f));
					for (int32 l = -1; l <= 1; ++l)
					{
						const FVector L = C + FRotator(0.f, FMath::RadiansToDegrees(Ang) + 90.f, 0.f).Vector() * (l * 36.f) + FVector(0, 0, 16.f);
						B.K.Add(Paper(0.8f), FVector(16.f, 16.f, 22.f), L, FRotator::ZeroRotator, EWRLookMesh::Cylinder);
						B.N.Add(GraveLight(3.f), FVector(17.f, 17.f, 22.f), L, FRotator::ZeroRotator, EWRLookMesh::Cylinder);
					}
				}
			}
			B.Lamp(FVector(Rk.X - 300.f, 0.f, Z + 300.f), GraveLightC(), 9000.f, 3200.f);
			B.Lamp(FVector(0.f, 0.f, Z + 600.f), GraveLightC(), 5000.f, 4200.f);
			B.Lamp(FVector(-2200.f, 0.f, Z + 500.f), GraveLightC(), 4000.f, 3000.f);
		}
		// The altar (the Necromancy subclass altar, BO): a bone-faced stone table on three steps.
		{
			const FVector2D Al = Altar();
			const float Z = GZ(B, Al.X, Al.Y);
			for (int32 s = 0; s < 3; ++s) B.K.Add(Limestone(0.85f), FVector(380.f - s * 60.f, 520.f - s * 60.f, 18.f), FVector(Al.X, Al.Y, Z + 9.f + s * 18.f));
			B.K.Add(DarkStone(0.9f), FVector(120.f, 260.f, 100.f), FVector(Al.X, Al.Y, Z + 104.f));
			B.K.Add(Limestone(1.f), FVector(140.f, 280.f, 14.f), FVector(Al.X, Al.Y, Z + 160.f));
			for (int32 k = 0; k < 7; ++k) Skull(B, FVector(Al.X - 62.f, Al.Y - 105.f + k * 35.f, Z + 120.f), 0.9f, 180.f, BoneC());
			B.Box(FVector(Al.X, Al.Y, Z + 85.f), FVector(70.f, 140.f, 85.f));
		}
		// The crypt house on the chapel's north side (C12's stair, GY 2.5): a gabled stone house 9 m square over the
		// spiral down to the Chapel Crypt; its iron door stays shut until Nhal's first kill on this server, then stands
		// open (the state's flag "crypt"). Its walls cover the 8 m hole in the ground the spiral comes up through.
		{
			const FWRGraveData& D = FWRGraveData::Get();
			const FVector Cs = B.Local(D.ChapelStair);
			const float Z = GZ(B, Cs.X, Cs.Y), Hw = 460.f, Hh = 380.f, T = 60.f;
			// (slice 8: its walls were four blocks and its roof two rows of slates with open ends) Walls of dressed stone on
			// their footings, the door's pointed arch in the west gable, a slate roof between stone gables.
			const FSurf Sh = Limestone(0.86f);
			for (int32 Face = 0; Face < 4; ++Face)
			{
				const float Ang = 90.f * Face;
				const FVector2D N(FMath::Cos(FMath::DegreesToRadians(Ang)), FMath::Sin(FMath::DegreesToRadians(Ang))), Sd(-N.Y, N.X);
				const FVector2D C2(Cs.X, Cs.Y), M = C2 + N * (Hw - T * 0.5f);
				const bool bDoor = Face == 2;   // west, toward the tower and the way in
				const bool bGable = Face == 0 || Face == 2;
				StoneWall(B, M - Sd * Hw, M + Sd * Hw, Z, Hh, T, Sh, 900 + Face * 11, 0.f, !bGable, 0.f, true, true, bDoor ? 220.f : 0.f, 0.f, Hh + 20.f);
				if (bDoor) Lancet(B, FVector(M, Z), Ang, 220.f, 0.f, 180.f, T, Sh, false, nullptr);
			}
			PitchRoof(B, FVector(Cs.X, Cs.Y, 0.f), 0.f, Hw * 2.f - T, Hw * 2.f - T, T, Z + Hh, 45.f, Sh, 930);
			// Inside: a floor apron round the stairwell's round mouth (it covers the hole's edge), a lantern on a hook.
			for (float X = -Hw + 50.f; X < Hw; X += 100.f) for (float Y = -Hw + 50.f; Y < Hw; Y += 100.f)
			{
				if (FVector2D(X, Y).Size() < 230.f) continue;
				// (101 cm on a metre: the joints closed, the sky showed through them from the spiral below; each a few mm
				// higher or lower than the next, so the tops don't fight)
				B.K.Add(Limestone(0.72f + 0.15f * B.Rand(int32(X + Y * 7))), FVector(101.f, 101.f, 12.f), FVector(Cs.X + X, Cs.Y + Y, Z + 2.f + 0.4f * ((int32((X + Hw) / 100.f) + int32((Y + Hw) / 100.f)) % 2)));
			}
			B.K.Add(Iron(), FVector(10.f, 10.f, 40.f), FVector(Cs.X + Hw - 80.f, Cs.Y, Z + 280.f));
			A->StateFlag = TEXT("crypt");
			A->StateOff = NewObject<USceneComponent>(A);
			A->StateOff->SetupAttachment(A->GetRootComponent());
			A->StateOff->RegisterComponent();
			A->StateOn = NewObject<USceneComponent>(A);
			A->StateOn->SetupAttachment(A->GetRootComponent());
			A->StateOn->RegisterComponent();
			const FVector Door(Cs.X - Hw + T * 0.5f, Cs.Y, Z);
			if (!B.bServer)
			{
				TArray<FWRLookBlock> Off, On;
				WRLookKit::FKit KOff(B.T, Off), KOn(B.T, On);
				KOff.Add(Iron(), FVector(10.f, 210.f, 250.f), Door + FVector(0, 0, 125.f));
				for (int32 r = 0; r < 4; ++r) KOff.Add(Rust(), FVector(12.f, 212.f, 10.f), Door + FVector(0, 0, 30.f + r * 60.f));
				KOn.Add(Iron(), FVector(10.f, 105.f, 250.f), Door + FVector(-60.f, -150.f, 125.f), FRotator(0.f, 75.f, 0.f));
				KOn.Add(Iron(), FVector(10.f, 105.f, 250.f), Door + FVector(-60.f, 150.f, 125.f), FRotator(0.f, -75.f, 0.f));
				FWRBuildLook::Spawn(A, A->StateOff, Off, FLinearColor(0.25f, 0.2f, 0.15f), false);
				FWRBuildLook::Spawn(A, A->StateOn, On, FLinearColor(0.25f, 0.2f, 0.15f), false);
			}
			A->StateBox = B.Box(Door + FVector(0, 0, 125.f), FVector(10.f, 110.f, 125.f));
		}
		Churchyard(B);
	}

	// ---------------------------------------------------------------- L2 the Great Yew
	void GreatYew(FBuild& B, AWRGraveScenery* A)
	{
		// The oldest tree in the Graveyard on the only hill in the grave fields (GY L2): a hollow yew 9 m across with a
		// walk-in room split open on its east side (the tree kit's crack at +X, turned to face east whatever the site's
		// yaw), roots gripping a ring of headstones and lifting them off the ground, bones in the root crotches. Inside, in
		// the dark: a grave-slab in the floor among the roots (S1: dig it). Gloamcrows roost here at dusk.
		// (The crack faces world east; slice 8, the round island: the east the map turned there, where its S1 lies.)
		const float Yaw = FWRGraveData::Get().TurnAt(A->GetActorLocation()) - A->GetActorRotation().Yaw;
		const float Z0 = GZ(B, 0.f, 0.f);
		// (Round 2: the tree kit's great yew at 26 m read as a modest single tree on a bare hill. Now the generated bole,
		// Tools/art/grave_meshes.py SM_YewBole_A: six stems fused into one fluted bole 9.5 m across, hollow, split open
		// at +X, its limbs reaching into a crown of the yew's dense near-black clumps 34 m across and 24 m high whose
		// skirts nearly reach the ground; a great limb fallen out to the north and propped on timber crutches; the
		// roots heaving the hill; a low ring wall round it all with its gap to the east.)
		B.K.Add(Soil(0.7f), FVector(1100.f, 1100.f, 30.f), FVector(0.f, 0.f, Z0 - 12.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		Gen(B, TEXT("SM_YewBole_A"), YewBark(1.f), FVector(0.f, 0.f, Z0 - 30.f), FRotator(0.f, Yaw, 0.f), FVector(1.f), 2.f);
		YewCrownGen(B, FVector(0.f, 0.f, Z0), 2400.f, 3400.f, 380.f, 77, 1.55f);
		{
			// The fallen limb: out from the bole's north side, propped on three crutches (forked oak posts) where it sags.
			const FRotator Rl(0.f, Yaw + 95.f, 0.f);
			const FVector Butt = FVector(0.f, 0.f, Z0) + Rl.RotateVector(FVector(520.f, 0.f, 0.f));
			const FVector Bg(Butt.X, Butt.Y, GZ(B, Butt.X, Butt.Y) + 40.f);
			Gen(B, TEXT("SM_YewLimb_A"), YewBark(0.95f), Bg, Rl, FVector(1.f), 0.f);
			for (const float X : { 380.f, 760.f, 1150.f })
			{
				const FVector Under = Bg + Rl.RotateVector(FVector(X, 0.f, 0.f));
				const FVector Foot(Under.X, Under.Y, GZ(B, Under.X, Under.Y));
				const float Top = Bg.Z + 70.f + (X > 800.f ? (X - 800.f) * 0.25f : 0.f) - 60.f;
				for (const float S : { -1.f, 1.f }) B.K.Rod(OldWood(0.62f), Foot + Rl.RotateVector(FVector(0.f, S * 70.f, -20.f)), FVector(Under.X, Under.Y, Top) + Rl.RotateVector(FVector(0.f, S * 22.f, 0.f)), 16.f);
				B.K.Add(OldWood(0.6f), FVector(18.f, 60.f, 14.f), FVector(Under.X, Under.Y, Top + 4.f), Rl);
				B.Box(FVector(Under.X, Under.Y, (Foot.Z + Top) * 0.5f), FVector(20.f, 70.f, (Top - Foot.Z) * 0.5f), Rl);
			}
			B.SegBox(Bg, Bg + Rl.RotateVector(FVector(1400.f, 0.f, 200.f)), 50.f, 50.f);
			YewCrownGen(B, Bg + Rl.RotateVector(FVector(1100.f, 0.f, 0.f)), 700.f, 900.f, 150.f, 79, 0.7f);
		}
		{
			// The ring wall round the tree, its gap to the east (where the split faces) and a stile on the west.
			const float Rw = 2100.f;
			for (int32 k = 0; k < 24; ++k)
			{
				const float A0 = 360.f * k / 24.f, A1 = 360.f * (k + 1) / 24.f;
				const float Mid = FMath::UnwindDegrees((A0 + A1) * 0.5f - Yaw);
				if (FMath::Abs(Mid) < 16.f) continue;
				const FVector2D P0 = FVector2D(FMath::Cos(FMath::DegreesToRadians(A0)), FMath::Sin(FMath::DegreesToRadians(A0))) * Rw;
				const FVector2D P1 = FVector2D(FMath::Cos(FMath::DegreesToRadians(A1)), FMath::Sin(FMath::DegreesToRadians(A1))) * Rw;
				DryWall(B, P0, P1, 80.f, 1700 + k * 13);
			}
		}
		// The trunk's collision: a ring of boxes round the bole, open where the crack is (east, 34 degrees).
		const float R = 450.f;
		for (int32 k = 0; k < 16; ++k)
		{
			const float Ang = 360.f * (k + 0.5f) / 16.f;
			const float World = FMath::UnwindDegrees(Ang);
			if (FMath::Abs(World) < 22.f) continue;
			const FRotator Rk(0.f, Ang + Yaw, 0.f);
			B.Box(FVector(0.f, 0.f, Z0) + Rk.Vector() * (R - 40.f) + FVector(0, 0, 450.f), FVector(70.f, R * 0.22f, 450.f), Rk);
		}
		B.Box(FVector(0.f, 0.f, Z0 + 1400.f), FVector(R * 0.8f, R * 0.8f, 500.f));
		// The hollow's floor: litter, the grave-slab, roots across it.
		const FVector In = FRotator(0.f, Yaw, 0.f).RotateVector(FVector(-30.f, 0.f, 0.f)) + FVector(0, 0, Z0);
		B.K.Add(Soil(0.6f), FVector(520.f, 520.f, 6.f), In);
		B.K.Add(GreyStone(0.7f), FVector(190.f, 90.f, 10.f), In + FRotator(0.f, Yaw, 0.f).RotateVector(FVector(350.f, 150.f, 5.f)), FRotator(2.f, Yaw + 8.f, 0.f));
		B.K.Add(Lichen(0.6f), FVector(150.f, 60.f, 2.f), In + FRotator(0.f, Yaw, 0.f).RotateVector(FVector(350.f, 150.f, 11.f)), FRotator(2.f, Yaw + 8.f, 0.f));
		// The ring of nine headstones the roots took, each lifted and tilted on a root that runs out from the bole under it.
		// (Slice 8: the roots were smooth tapering tubes, spikes round the bole. Now the generated roots, knotted and
		// furrowed, flattened where they're thick, creeping out over the ground's own fall and down into it.)
		const auto RootOut = [&](const FVector& Dir, float R1, float Thick, float Rise, int32 Salt)
		{
			const float R0 = 180.f;
			const FVector P0 = Dir * R0, P1 = Dir * R1;
			const float Z0r = GZ(B, P0.X, P0.Y), Z1r = GZ(B, P1.X, P1.Y);
			const float Pitch = FMath::RadiansToDegrees(FMath::Atan2(Z1r - Z0r, R1 - R0));
			Gen(B, TEXT("SM_GraveRoot_B"), FSurf::Wood(YewC() * (0.85f + 0.2f * B.Rand(Salt))), FVector(P0.X, P0.Y, Z0r + 8.f), FRotator(Pitch, FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X)), 0.f), FVector((R1 - R0) / 700.f, Thick, Rise));
		};
		for (int32 i = 0; i < 9; ++i)
		{
			const float Ang = 360.f * i / 9.f + 15.f;
			const FVector Dir = FRotator(0.f, Ang, 0.f).Vector();
			const float Rr = 820.f + 90.f * B.Rand(i);
			const FVector Stone = Dir * Rr + FVector(0, 0, GZ(B, Dir.X * Rr, Dir.Y * Rr));
			const float Lift = 34.f + 30.f * B.Rand(i + 9);
			RootOut(Dir, Rr + 380.f, 2.6f, 2.2f, i);
			Mound(B, Dir * (Rr - 150.f) + FVector(0, 0, GZ(B, Dir.X * (Rr - 150.f), Dir.Y * (Rr - 150.f))), Ang, 420.f, 260.f, 38.f, Earth(0.9f));
			Headstone(B, Stone + FVector(0, 0, Lift), Ang + 180.f, i % 3 == 1 ? 1 : 0, 95.f, 18.f + 14.f * B.Rand(i + 3), false, false, false, i * 11 + 3);
			B.SegBox(Dir * 420.f + FVector(0, 0, Z0 + 20.f), Stone + FVector(0, 0, 10.f), 50.f, 40.f);
			// Bones caught in the root's crotch.
			const FVector Crotch = Dir * 560.f + FVector(0, 0, GZ(B, Dir.X * 560.f, Dir.Y * 560.f) + 40.f);
			if (i % 3 == 0) LongBone(B, Crotch + FVector(0, 30.f, 20.f), Crotch + FVector(30.f, -20.f, 30.f), 2.4f, BoneC());
			if (i % 4 == 1) Skull(B, Crotch + FVector(10.f, 0, 32.f), 1.f, Ang + 180.f, BoneC());
		}
		// More roots running down the hill without stones.
		for (int32 i = 0; i < 6; ++i)
		{
			const FVector Dir = FRotator(0.f, 30.f + 60.f * i + 10.f * (B.Rand(i + 40) - 0.5f), 0.f).Vector();
			const float L = 1500.f + 300.f * B.Rand(i + 50);
			RootOut(Dir, L, 3.f, 2.f, 20 + i);
			// (the root heaving the hill's turf: earth broken along it)
			for (int32 m = 0; m < 3; ++m) { const float D = 500.f + m * (L - 600.f) / 3.f; Mound(B, Dir * D + FVector(0, 0, GZ(B, Dir.X * D, Dir.Y * D)), FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X)), 380.f, 220.f, 30.f, Earth(0.85f + 0.1f * m)); }
		}
	}

	// ---------------------------------------------------------------- L3 the Belfry
	void Belfry(FBuild& B, AWRGraveScenery* A)
	{
		using namespace WRGraveBelfry;
		// The Bell-Ringer's yard (GY 2.13.1; L3): a free-standing square tower 35 m high in a walled churchyard 50 m
		// across, the great bronze bell visible in its open top against the sky. The bell, its headstock and wheel and the
		// rope are the boss's machine (it swings on a server clock: WRGraveBosses); this is the stone. The rope comes
		// down the tower's hollow shaft to the pointed arch in its east face, into the yard. The yard's gate is on the west
		// side toward the Smiths' Road and the run-back stone. (Slice 8: each stage of each face was one block on the
		// ground's line; now on a footing and plinth into the ground, slit lancets lighting its stages, a corbel table
		// under its parapet, gargoyles and pinnacles at its corners, lichen, the stages a shade apart.)
		const float Z0 = GZ(B, 0.f, 0.f);
		const float T = 90.f;
		const float Lo = GroundRange(B, FVector2D::ZeroVector, TowerHalf + 160.f, TowerHalf + 160.f).X;
		const float Foot = Z0 - Lo + 40.f;
		for (int32 Face = 0; Face < 4; ++Face)
		{
			const float Ang = 90.f * Face;
			const FRotator R(0.f, Ang, 0.f);
			const FVector N = R.Vector(), Sd = FRotator(0.f, Ang + 90.f, 0.f).Vector();
			const FVector Mid = N * (TowerHalf - T * 0.5f) + FVector(0, 0, Z0);
			const bool bArch = Face == 0;  // east: the rope's arch
			const FSurf S0 = GreyStone(0.86f + 0.05f * B.Rand(Face));
			// Four stages: 0-1000, 1000-2000, 2000-2800 (string courses between), the belfry 2800-3500 with an opening.
			for (int32 St = 0; St < 4; ++St)
			{
				const float Za = St == 0 ? -Foot : St == 1 ? 1000.f : St == 2 ? 2000.f : 2800.f;
				const float Zb = St == 0 ? 1000.f : St == 1 ? 2000.f : St == 2 ? 2800.f : TowerH;
				const FSurf S = S0.Dim(0.95f + 0.04f * St);
				if (St == 0 && bArch)
				{
					for (const float S2 : { -1.f, 1.f }) B.K.Add(S, FVector(T, (TowerHalf * 2.f - 240.f) * 0.5f, Zb - Za), Mid + Sd * S2 * (120.f + (TowerHalf * 2.f - 240.f) * 0.25f) + FVector(0, 0, (Za + Zb) * 0.5f), R);
					B.K.Add(S, FVector(T, 240.f, Zb - 520.f), Mid + FVector(0, 0, 520.f + (Zb - 520.f) * 0.5f), R);
					PointedArch(B, Mid, Ang, 240.f, 300.f, 24.f, T + 6.f, GreyStone(1.f), 5);
					PointedArch(B, Mid, Ang, 300.f, 290.f, 14.f, T + 24.f, GreyStone(1.08f), 6);
				}
				else if (St == 3)
				{
					// The belfry stage: a pointed opening 2.4 x 4 m in each face; the corners as piers.
					for (const float S2 : { -1.f, 1.f }) B.K.Add(S, FVector(T, 220.f, Zb - Za), Mid + Sd * S2 * (TowerHalf - 110.f) + FVector(0, 0, (Za + Zb) * 0.5f), R);
					B.K.Add(S, FVector(T, 300.f, 140.f), Mid + FVector(0, 0, Za + 70.f), R);
					PointedArch(B, Mid, Ang, 260.f, Za + 260.f, 26.f, T + 6.f, GreyStone(1.f), 5);
					PointedArch(B, Mid, Ang, 320.f, Za + 250.f, 14.f, T + 24.f, GreyStone(1.08f), 6);
					B.K.Add(S, FVector(T, 300.f, Zb - (Za + 260.f + 230.f)), Mid + FVector(0, 0, (Zb + Za + 490.f) * 0.5f), R);
					B.K.Add(GreyStone(1.06f), FVector(T + 26.f, 300.f, 14.f), Mid + FVector(0, 0, Za + 146.f), R);
				}
				else B.K.Add(S, FVector(T, TowerHalf * 2.f, Zb - Za), Mid + FVector(0, 0, (Za + Zb) * 0.5f), R);
				if (St > 0) B.K.Add(GreyStone(1.05f), FVector(T + 24.f, TowerHalf * 2.f + 24.f, 20.f), Mid + FVector(0, 0, Za), R);
				// Slit lancets lighting the stages inside (two up the face, the stair's).
				if (St == 1 || St == 2)
				{
					const float Sill = Za + 380.f, Spring = Sill + 230.f;
					Lancet(B, Mid, Ang, 54.f, Sill, Spring, T, S, false, nullptr, false);
					B.K.Add(Black(0.42f), FVector(T + 2.f, 54.f, Spring - Sill + 40.f), Mid + FVector(0, 0, (Sill + Spring + 40.f) * 0.5f), R);
				}
				if (St < 3) Weather(B, Mid + FVector(0, 0, (FMath::Max(Za, 0.f) + Zb) * 0.5f), R + FRotator(0.f, 90.f, 0.f), TowerHalf * 1.7f, Zb - FMath::Max(Za, 0.f), T * 0.5f, 40 + Face * 7 + St, 2);
			}
			// The plinth round its foot, into the ground (split by the east arch).
			if (bArch) for (const float S2 : { -1.f, 1.f }) B.K.Add(GreyStone(0.8f), FVector(T + 34.f, TowerHalf - 120.f + 30.f, 90.f + Foot), Mid + Sd * S2 * (120.f + (TowerHalf - 120.f + 30.f) * 0.5f) + FVector(0, 0, (90.f - Foot) * 0.5f), R);
			else B.K.Add(GreyStone(0.8f), FVector(T + 34.f, TowerHalf * 2.f + 60.f, 90.f + Foot), Mid + FVector(0, 0, (90.f - Foot) * 0.5f), R);
			if (!bArch) B.K.Add(GreyStone(0.95f), FVector(T + 22.f, TowerHalf * 2.f + 40.f, 12.f), Mid + FVector(0, 0, 96.f), R);
			// The corbel table under the parapet, the parapet's base and its merlons, coped.
			for (float Y = -TowerHalf + 40.f; Y < TowerHalf - 20.f; Y += 62.f) B.K.Add(GreyStone(1.02f), FVector(26.f, 20.f, 30.f), Mid + N * (T * 0.5f + 13.f) + Sd * Y + FVector(0, 0, TowerH - 26.f), R);
			B.K.Add(GreyStone(1.04f), FVector(T + 30.f, TowerHalf * 2.f + 30.f, 22.f), Mid + N * 12.f + FVector(0, 0, TowerH + 4.f), R);
			for (int32 m = -2; m <= 2; ++m)
			{
				B.K.Add(GreyStone(0.9f), FVector(T, 80.f, 100.f), Mid + Sd * m * 150.f + FVector(0, 0, TowerH + 65.f), R);
				B.K.Add(GreyStone(1.08f), FVector(T + 10.f, 90.f, 12.f), Mid + Sd * m * 150.f + FVector(0, 0, TowerH + 121.f), R);
			}
			// Clasping buttresses at the corners, stepped, from the footing; a pinnacle on each; a gargoyle under it.
			const FVector Corner = N * TowerHalf + Sd * TowerHalf + FVector(0, 0, Z0);
			B.K.Add(GreyStone(0.85f), FVector(110.f, 110.f, 1900.f + Foot), Corner + FVector(0, 0, (1900.f - Foot) * 0.5f), FRotator(0.f, Ang + 45.f, 0.f));
			B.K.Add(GreyStone(0.95f), FVector(124.f, 124.f, 16.f), Corner + FVector(0, 0, 1904.f), FRotator(0.f, Ang + 45.f, 0.f));
			B.K.Add(GreyStone(0.85f), FVector(80.f, 80.f, 1600.f), Corner + FVector(0, 0, 2700.f), FRotator(0.f, Ang + 45.f, 0.f));
			B.K.Add(GreyStone(0.9f), FVector(70.f, 70.f, 190.f), Corner + FVector(0, 0, TowerH + 95.f), FRotator(0.f, Ang + 45.f, 0.f));
			Gen(B, TEXT("SM_GravePyramid_A"), GreyStone(1.f), Corner + FVector(0, 0, TowerH + 190.f + 110.f), FRotator(0.f, Ang + 45.f, 0.f), FVector(0.84f, 0.84f, 2.2f));
			B.K.Add(GreyStone(0.82f), FVector(110.f, 26.f, 28.f), Corner + (N + Sd).GetSafeNormal() * 70.f + FVector(0, 0, TowerH - 90.f), FRotator(-8.f, Ang + 45.f, 0.f));
			B.K.Add(Moss(0.7f), FVector(130.f, 130.f, 4.f), Corner + FVector(0, 0, 1912.f), FRotator(0.f, Ang + 45.f, 0.f));
			if (bArch) for (const float S2 : { -1.f, 1.f }) B.Box(Mid + Sd * S2 * (TowerHalf * 0.5f + 60.f) + FVector(0, 0, TowerH * 0.5f), FVector(T * 0.5f, TowerHalf * 0.5f - 60.f, TowerH * 0.5f), R);
			else B.Box(Mid + FVector(0, 0, TowerH * 0.5f), FVector(T * 0.5f, TowerHalf, TowerH * 0.5f), R);
		}
		// The bell frame's beams across the belfry (the bell hangs on them: the boss track's machine sits here).
		for (const float S2 : { -1.f, 1.f }) B.K.Add(Timber(0.7f), FVector(TowerHalf * 2.f - 2.f * T, 34.f, 40.f), FVector(0.f, S2 * 120.f, Z0 + Wheel().Z + 60.f));
		for (const float S2 : { -1.f, 1.f }) B.K.Add(Timber(0.65f), FVector(30.f, 30.f, 420.f), FVector(S2 * 200.f, 0.f, Z0 + Wheel().Z - 150.f));
		// The yard: a low churchyard wall (1.2 m, coursed, coped) round 50 m with the gate gap west; inside 16 grave mounds
		// (where the Toll's Risen climb out) and 6 tall headstones (cover from the thrown stones).
		const float Yh = YardHalf;
		const TArray<FVector2D> Corners = { FVector2D(Yh, -Yh), FVector2D(Yh, Yh), FVector2D(-Yh, Yh), FVector2D(-Yh, 250.f), FVector2D(-Yh, -250.f), FVector2D(-Yh, -Yh), FVector2D(Yh, -Yh) };
		for (int32 i = 0; i + 1 < Corners.Num(); ++i)
		{
			if (i == 3) continue;  // the gate
			DryWall(B, Corners[i], Corners[i + 1], 120.f, 300 + i * 37);
		}
		for (const float S2 : { -1.f, 1.f })
		{
			const FVector Gp = GAt(B, -Yh, S2 * 290.f);
			B.K.Add(GreyStone(0.9f), FVector(70.f, 70.f, 260.f), Gp + FVector(0, 0, 90.f));
			B.K.Add(GreyStone(1.05f), FVector(86.f, 86.f, 14.f), Gp + FVector(0, 0, 222.f));
			Gen(B, TEXT("SM_GravePyramid_A"), GreyStone(1.f), Gp + FVector(0, 0, 229.f + 30.f), FRotator::ZeroRotator, FVector(0.7f, 0.7f, 0.6f));
			B.Box(Gp + FVector(0, 0, 110.f), FVector(35.f, 35.f, 110.f));
		}
		for (int32 i = 0; i < 16; ++i)
		{
			const FVector2D M = Mound(i);
			const FVector P = GAt(B, M.X, M.Y);
			const float Yw = FMath::RadiansToDegrees(FMath::Atan2(M.Y, M.X));
			WRGraveLook::Mound(B, P, Yw + 90.f, 210.f, 95.f, 22.f + 10.f * B.Rand(i), B.Rand(i + 50) < 0.3f ? Soil(0.85f) : Turf(0.85f + 0.2f * B.Rand(i)));
			Headstone(B, P + FRotator(0.f, Yw + 90.f, 0.f).RotateVector(FVector(-110.f, 0.f, 0.f)), Yw + 90.f, i % 4 == 2 ? 3 : i % 5 == 1 ? 1 : 0, 60.f + 25.f * B.Rand(i + 30), 4.f + 10.f * B.Rand(i + 31), false, false, true, i * 5 + 1);
		}
		for (int32 i = 0; i < 6; ++i)
		{
			const float Ang = FMath::DegreesToRadians(30.f + 60.f * i);
			const FVector P = GAt(B, FMath::Cos(Ang) * 1100.f, FMath::Sin(Ang) * 1100.f);
			Headstone(B, P, FMath::RadiansToDegrees(Ang) + 180.f, i % 2 ? 1 : 0, 230.f, 3.f, false, false, true, 900 + i);
			B.Box(P + FVector(0, 0, 110.f), FVector(12.f, 60.f, 110.f), FRotator(0.f, FMath::RadiansToDegrees(Ang) + 180.f, 0.f));
		}
		// Two chest tombs by the tower's foot and a yew-dark holly in the yard's corner.
		ChestTomb(B, GAt(B, -900.f, 700.f), 10.f, 77, true);
		ChestTomb(B, GAt(B, 800.f, -900.f), -5.f, 78, true);
		Yew(B, GAt(B, -Yh + 500.f, Yh - 500.f), 1150.f, 900.f, 2203);
		Yew(B, GAt(B, Yh - 520.f, -Yh + 560.f), 950.f, 760.f, 2207);
		B.Lamp(FVector(0.f, 0.f, Z0 + 3000.f), GraveLightC(), 1500.f, 1800.f);
		Surrounds(B, YardHalf + 400.f, YardHalf + 2200.f, 6, 203);
		(void)A;
	}

	// ---------------------------------------------------------------- L4 the Bone Giant of Rootgrave
	void BoneGiant(FBuild& B, AWRGraveScenery* A)
	{
		// The Grovekin's champion (world-map: a bone giant on the Graveyard side of Rootgrave, grown through by roots): 40 m
		// of human-like skeleton lying where the Mourners killed it, slumped down the slope on its back, its skull up the
		// hill, ribs the height of houses, the forest's roots grown up through its chest and over its hips, Mourner
		// lantern-poles driven through its bones like spears. (Slice 8: it was balls and rods hanging off Rootgrave's lip;
		// now the Fallen Smith's generated bones (make_meshes.py) at six tenths his size, laid along the ground's own fall
		// here and sunk into it, so it lies on whatever slope the land gives it. Turf heaped along its bones read as green
		// beads strung on them: none. Round 2: it read as a normal skeleton on a bare slope; now at 1.15 the Smith's size
		// (90 m from its feet to its crown), half sunk into the hillside, its ribs arching out of the turf, the ground broken
		// and heaved round its bones, and the Mourners' offerings before its face.)
		const float Sc = 1.15f;
		const FSurf Bs = BoneSurf(0.9f);
		// Which way is up the slope here (the ground's fall over 20 m either way); the body lies along it.
		const FVector2D Grad(GZ(B, 1000.f, 0.f) - GZ(B, -1000.f, 0.f), GZ(B, 0.f, 1000.f) - GZ(B, 0.f, -1000.f));
		const FVector2D Up = Grad.Size() > 40.f ? Grad.GetSafeNormal() : FVector2D(1.f, 0.f);
		const FVector2D Ac(-Up.Y, Up.X);
		// (a along the body, up the slope; s across it)
		const auto At2 = [&](float a, float s) { return Up * a + Ac * s; };
		const auto G = [&](float a, float s, float Lift) { const FVector2D P = At2(a, s); return FVector(P.X, P.Y, GZ(B, P.X, P.Y) + Lift); };
		// The ground's frame under (a, s): X up the body's line (pitched as the ground is), Z the ground's normal.
		const auto Frame = [&](float a, float s) -> FQuat
		{
			const FVector X = (G(a + 250.f, s, 0.f) - G(a - 250.f, s, 0.f)).GetSafeNormal();
			const FVector Y = (G(a, s + 250.f, 0.f) - G(a, s - 250.f, 0.f)).GetSafeNormal();
			return FRotationMatrix::MakeFromXZ(X, FVector::CrossProduct(X, Y).GetSafeNormal()).ToQuat();
		};
		const auto Bone = [&](const TCHAR* Name, const FVector& Pos, const FQuat& Q, const FVector& Scale)
		{
			Gen(B, Name, Bs.Dim(0.9f + 0.15f * B.Rand(int32(Pos.X * 0.37f + Pos.Y * 0.11f))), Pos, Q.Rotator(), Scale);
		};
		// The pelvis at the slope's foot of the body, its blades up, sunk to its sockets.
		const float aPv = 0.f;
		const FQuat Qp = Frame(aPv, 0.f);
		const FVector Pv = G(aPv, 0.f, -70.f * Sc);
		Bone(TEXT("SM_GiantPelvis_A"), Pv, Qp * FQuat(FRotator(0.f, 0.f, 6.f)), FVector(Sc));
		B.Box(Pv + FVector(0, 0, 40.f), FVector(260.f, 380.f, 110.f) * Sc, Qp.Rotator());
		// The spine: eighteen vertebrae from the small of the back up the slope to the neck, each lying as it fell.
		TArray<FVector> Spine;
		for (int32 v = 0; v < 18; ++v)
		{
			const float a = (250.f + 250.f * v) * Sc;
			const float Sv = (1.08f - 0.3f * FMath::Min(1.f, v / 12.f)) * Sc;   // (largest at the hips)
			const float s = 40.f * Sc * FMath::Sin(v * 0.45f);
			const FVector P = G(a, s, -28.f * Sv);
			Spine.Add(P);
			Bone(TEXT("SM_GiantVertebra_A"), P, Frame(a, s) * FQuat(FRotator(4.f * (B.Rand(v) - 0.5f), 8.f * (B.Rand(v + 20) - 0.5f), 7.f * (B.Rand(v + 40) - 0.5f))), FVector(Sv * 1.25f, Sv, Sv));
		}
		for (int32 v = 0; v + 1 < Spine.Num(); v += 3) B.SegBox(Spine[v], Spine[FMath::Min(v + 3, Spine.Num() - 1)], 90.f * Sc, 70.f * Sc);
		// The ribs: nine pairs rising off the spine round its chest, a cage 6 m tall; three on the downhill side and one on
		// the other snapped by the fall, their upper halves lying in the turf beside the stubs.
		for (int32 r = 0; r < 9; ++r)
		{
			const int32 v = 8 + r;
			const float a = (250.f + 250.f * v) * Sc;
			const float Sr = (0.72f + 0.3f * FMath::Sin(PI * (r + 0.5f) / 9.f)) * Sc;
			for (const float Sd : { -1.f, 1.f })
			{
				const bool bBroken = (r >= 2 && r <= 4 && Sd > 0.f) || r == 6;
				const FVector P = G(a, Sd * 40.f * Sc, -130.f * Sc);
				const FQuat Q = Frame(a, 0.f) * FQuat(FRotator(0.f, 5.f * (B.Rand(r * 3 + int32(Sd)) - 0.5f), Sd * 4.f * (B.Rand(r * 5 + int32(Sd)) - 0.5f)));
				Bone(bBroken ? TEXT("SM_GiantRib_B") : TEXT("SM_GiantRib_A"), P, Q, FVector(Sr, Sd * Sr, Sr));
				B.Box(P + Q.RotateVector(FVector(0.f, Sd * 520.f * Sr, 300.f * Sr)), FVector(40.f, 60.f, 300.f * Sr), Q.Rotator());
				if (bBroken)
				{
					const float aL = a - 140.f * Sc + 120.f * Sc * (B.Rand(r + 70) - 0.5f), sL = Sd * (760.f * Sr + 120.f);
					Bone(TEXT("SM_GiantRib_C"), G(aL, sL, -12.f), Frame(aL, sL) * FQuat(FRotator(0.f, 25.f * (B.Rand(r + 80) - 0.5f) + (Sd > 0.f ? 0.f : 180.f), 0.f)), FVector(Sr));
				}
			}
		}
		// The skull up the slope past the neck, rolled onto its side, the face turned to the sky and off down the hill; the
		// jaw fallen open off its hinges.
		const float aSk = (250.f + 250.f * 18.f + 330.f) * Sc;
		const FQuat Qs = Frame(aSk, 0.f) * FQuat(FRotator(58.f, 168.f, 24.f));   // (face to the sky and down its body, crown up the hill, rolled)
		const FVector Sk = G(aSk, 0.f, 15.f * Sc);
		Bone(TEXT("SM_GiantSkull_A"), Sk, Qs, FVector(Sc));
		{
			const FVector HingeSkull(-14.f, 0.f, -84.f), HingeJaw(-14.f, 0.f, 116.f);
			const FQuat Drop(FRotator(-36.f, 0.f, 0.f));
			const FVector JawOrigin = HingeSkull + Drop.RotateVector(-HingeJaw);
			Bone(TEXT("SM_GiantJaw_A"), Sk + Qs.RotateVector(JawOrigin * Sc), Qs * Drop, FVector(Sc));
		}
		B.Box(Sk + FVector(0, 0, 30.f), FVector(280.f, 220.f, 190.f) * Sc, Qs.Rotator());
		// A long bone (its upper end at its origin, 15 m along X at scale 1) from one joint to the next.
		const auto Long = [&](const FVector& P0, const FVector& P1, float Thick, float Roll)
		{
			const FVector D = P1 - P0;
			Bone(TEXT("SM_GiantLongBone_A"), P0, D.Rotation().Quaternion() * FQuat(FRotator(0.f, 0.f, Roll)), FVector(float(D.Size()) / 1500.f, Thick * Sc, Thick * Sc));
			B.SegBox(P0, P1, 60.f * Thick * Sc, 55.f * Thick * Sc);
		};
		// The legs run down the slope from the hips, one knee fallen out.
		for (const float Sd : { -1.f, 1.f })
		{
			const FVector Hip = G(aPv - 110.f * Sc, Sd * 235.f * Sc, -25.f * Sc);
			const float aK = aPv - 1600.f * Sc, sK = Sd * (300.f + (Sd > 0.f ? 260.f : 60.f)) * Sc;
			const FVector Knee = G(aK, sK, -20.f * Sc);
			const float aA = aK - 1350.f * Sc, sA = sK + Sd * (Sd > 0.f ? 260.f : -40.f) * Sc;
			const FVector Ankle = G(aA, sA, -25.f * Sc);
			Long(Hip, Knee, 1.f, Sd * -90.f);
			Long(Knee + (Ankle - Knee).GetSafeNormal() * 60.f * Sc, Ankle, 0.82f, Sd * 90.f);
			// The foot's bones splayed on the turf.
			for (int32 t = 0; t < 5; ++t)
			{
				const FVector Toe = G(aA - 260.f * Sc, sA + (t - 2) * 70.f * Sc, 8.f);
				B.K.Rod(Bs.Dim(0.9f), Ankle + FVector(0, 0, -10.f), Toe, 38.f * Sc);
				B.K.Add(Bs.Dim(0.95f), FVector(60.f, 60.f, 50.f) * Sc, Toe, FRotator::ZeroRotator, EWRLookMesh::Sphere);
			}
		}
		// The arms: the left flung out across the slope, the right draped back over its ribs.
		for (const float Sd : { -1.f, 1.f })
		{
			const float aSh = (250.f + 250.f * 16.f) * Sc;
			const FVector Shoulder = G(aSh, Sd * 520.f * Sc, 20.f * Sc);
			const FVector Elbow = Sd < 0.f ? G(aSh - 700.f * Sc, -2100.f * Sc, -15.f * Sc) : G(aSh - 900.f * Sc, 700.f * Sc, 520.f * Sc);
			const FVector Hand = Sd < 0.f ? G(aSh - 1900.f * Sc, -2900.f * Sc, -10.f * Sc) : G(aSh - 1900.f * Sc, 1400.f * Sc, -10.f * Sc);
			Long(Shoulder, Elbow, 0.72f, 90.f);
			Long(Elbow, Hand, 0.6f, 0.f);
			const FVector Out = (Hand - Elbow).GetSafeNormal();
			for (int32 f = 0; f < 4; ++f)
			{
				const FVector Side = FVector::CrossProduct(Out, FVector::UpVector).GetSafeNormal();
				const FVector Kn = Hand + Out * 160.f * Sc + Side * (-110.f + 70.f * f) * Sc + FVector(0, 0, 70.f * Sc);
				const FVector Tip = Hand + Out * 330.f * Sc + Side * (-130.f + 85.f * f) * Sc;
				B.K.Rod(Bs.Dim(0.9f), Hand + Side * (-60.f + 40.f * f) * Sc, Kn, 36.f * Sc);
				B.K.Rod(Bs.Dim(0.85f), Kn, FVector(Tip.X, Tip.Y, GZ(B, Tip.X, Tip.Y) + 5.f), 30.f * Sc);
				B.K.Add(Bs.Dim(0.92f), FVector(64.f, 64.f, 56.f) * Sc, Kn, FRotator::ZeroRotator, EWRLookMesh::Sphere);
			}
		}
		// The forest's roots: up out of the ground through the ribcage and down again, and creeping over the hips and legs.
		for (int32 i = 0; i < 6; ++i)
		{
			const float a = (250.f + 250.f * (9.f + 1.6f * i)) * Sc;
			const float s = (i % 2 ? 1.f : -1.f) * (500.f + 300.f * B.Rand(i + 90)) * Sc;
			const FVector P = G(a, s, -20.f);
			// (across the cage, from one side's ground to the other's: the root's 6 m run along it)
			const FVector2D Dir = (At2(a + 200.f * (B.Rand(i + 95) - 0.5f), -s) - At2(a, s)).GetSafeNormal();
			const float Sz = 0.95f + 0.35f * B.Rand(i + 97);
			Gen(B, TEXT("SM_GraveRoot_A"), RootWood(0.95f), P, FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X)), 0.f), FVector(Sz * float((2.f * FMath::Abs(s)) / 600.f), Sz, Sz * 1.6f), 0.f);
		}
		for (int32 i = 0; i < 5; ++i)
		{
			const float a = (-600.f - 500.f * i) * Sc, s = (i % 2 ? 1.f : -1.f) * (200.f + 150.f * i) * Sc;
			Gen(B, TEXT("SM_GraveRoot_B"), RootWood(0.9f), G(a, s, -10.f), FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(Ac.Y, Ac.X)) + 40.f * (B.Rand(i + 120) - 0.5f) + (i % 2 ? 180.f : 0.f), 0.f), FVector(1.f + 0.4f * B.Rand(i + 121)), 0.f);
		}
		// Lantern-poles driven through its bones (the Mourners killed it here): long poles at spear angles, the frames of
		// paper lanterns still on two of them.
		const FVector Poles[5][2] = { { G(-500.f * Sc, -900.f * Sc, 0.f), Spine[3] + FVector(0, 0, 60.f) }, { G(3400.f * Sc, 1500.f * Sc, 0.f), Spine[12] + FVector(0, 0, 120.f) },
			{ G(-1300.f * Sc, 400.f * Sc, 0.f), Pv + FVector(0, 0, 150.f * Sc) }, { G(4300.f * Sc, -1300.f * Sc, 0.f), Spine[15] + FVector(0, 0, 100.f) }, { G(5700.f * Sc, 900.f * Sc, 0.f), Sk + FVector(0, 0, 60.f) } };
		for (int32 i = 0; i < 5; ++i)
		{
			const FVector P0 = Poles[i][0] - FVector(0, 0, 40.f);
			const FVector Dir = (Poles[i][1] - P0).GetSafeNormal();
			const FVector End = Poles[i][1] + Dir * 300.f;
			B.K.Rod(OldWood(0.62f), P0, End, 16.f);
			B.K.Rod(OldWood(0.6f), End, End + FVector(Dir.X, Dir.Y, 0.f).GetSafeNormal() * 40.f + FVector(0, 0, -10.f), 8.f);
			if (i % 2 == 0)
			{
				const FVector L = End + FVector(Dir.X, Dir.Y, 0.f).GetSafeNormal() * 40.f - FVector(0, 0, 50.f);
				B.Line(End + FVector(Dir.X, Dir.Y, 0.f).GetSafeNormal() * 40.f, L + FVector(0, 0, 18.f), 0.8f, 0.f, RopeC(), 2);
				for (int32 r = 0; r < 4; ++r) B.K.Rod(Black(0.8f), L + FVector(FMath::Cos(r * PI * 0.5f) * 14.f, FMath::Sin(r * PI * 0.5f) * 14.f, -18.f), L + FVector(FMath::Cos(r * PI * 0.5f) * 14.f, FMath::Sin(r * PI * 0.5f) * 14.f, 18.f), 2.f);
				B.K.Add(Paper(0.55f), FVector(24.f, 14.f, 22.f), L + FVector(6.f, 4.f, -4.f), FRotator(12.f, 30.f, 8.f));
				B.K.Add(Black(), FVector(32.f, 32.f, 4.f), L + FVector(0, 0, 20.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			}
		}
		// The ground broken where it went down: broken earth and chalk heaved along both its sides and round its skull and
		// hips (the generated rubble in the chalk's colours), clods of turf turned over, a few old headstones it fell across.
		for (int32 k = 0; k < 16; ++k)
		{
			const float a = (-2600.f + 8000.f * k / 15.f) * Sc + 150.f * (B.Rand(k + 700) - 0.5f);
			const float s = (k % 2 ? 1.f : -1.f) * (420.f + 260.f * B.Rand(k + 710)) * Sc;
			static const TCHAR* Rub[3] = { TEXT("SM_Rubble_A"), TEXT("SM_Rubble_B"), TEXT("SM_Rubble_C") };
			Gen(B, Rub[k % 3], k % 3 ? Earth(0.9f + 0.2f * B.Rand(k + 720)) : ChalkSpoil(1.f), G(a, s, -18.f), FRotator(0.f, 360.f * B.Rand(k + 730), 0.f), FVector(0.9f + 0.5f * B.Rand(k + 740), 0.8f + 0.4f * B.Rand(k + 750), 1.f));
			Mound(B, G(a, s * 0.8f, 0.f), FMath::RadiansToDegrees(FMath::Atan2(Up.Y, Up.X)) + 30.f * (B.Rand(k + 760) - 0.5f), 520.f + 300.f * B.Rand(k + 770), 280.f + 120.f * B.Rand(k + 780), 26.f + 14.f * B.Rand(k + 790), Earth(0.8f + 0.25f * B.Rand(k + 800)));
			for (int32 t = 0; t < 3; ++t) B.K.Add(GraveTurf(0.8f + 0.2f * B.Rand(k * 3 + t)), FVector(60.f + 30.f * B.Rand(k + t + 810), 45.f, 16.f), G(a + 120.f * (t - 1), s * 1.15f + 60.f * t, 6.f), FRotator(25.f * (B.Rand(k + t + 820) - 0.5f) + 20.f, 360.f * B.Rand(k + t + 830), 30.f * (B.Rand(k + t + 840) - 0.5f)));
		}
		for (int32 k = 0; k < 6; ++k)
		{
			const float a = (500.f + 700.f * k) * Sc, s = (k % 2 ? 1.f : -1.f) * (900.f + 200.f * B.Rand(k + 860)) * Sc;
			Headstone(B, G(a, s, 0.f), 360.f * B.Rand(k + 870), k % 3 == 0 ? 1 : 0, 80.f + 30.f * B.Rand(k + 880), 25.f + 20.f * B.Rand(k + 890), k % 2 == 0, false, false, 950 + k);
		}
		// The Mourners' offerings before its face: a flat stone laid as a table, candles on it and wax run down its sides,
		// lanterns set out in a crescent (some lit), coins and white blossom garlands, a little stack of stones on each
		// side, and a row of small tōrō climbing the slope beside its spine (the way they come).
		{
			const float aO = aSk - 120.f * Sc, sO = -700.f * Sc;
			const FVector T0 = G(aO, sO, 0.f);
			const FQuat Qo = Frame(aO, sO);
			B.K.Add(GreyStone(0.95f), FVector(220.f, 140.f, 28.f), T0 + Qo.RotateVector(FVector(0, 0, 40.f)), Qo.Rotator());
			for (const float Y : { -50.f, 50.f }) B.K.Add(GreyStone(0.85f), FVector(160.f, 30.f, 40.f), T0 + Qo.RotateVector(FVector(0, Y, 14.f)), Qo.Rotator());
			for (int32 k = 0; k < 9; ++k)
			{
				const FVector Cp = T0 + Qo.RotateVector(FVector(-90.f + 22.f * k, 50.f * (B.Rand(k + 900) - 0.5f), 54.f));
				B.K.Add(Wax(1.f), FVector(7.f, 7.f, 10.f + 16.f * B.Rand(k + 910)), Cp + FVector(0, 0, 5.f), Qo.Rotator(), EWRLookMesh::Cylinder);
				B.N.Add(Candle(6.f), FVector(3.f, 3.f, 6.f), Cp + FVector(0, 0, 18.f + 16.f * B.Rand(k + 910) * 0.5f), Qo.Rotator(), EWRLookMesh::Cone);
			}
			for (int32 k = 0; k < 5; ++k) B.K.Add(Wax(0.95f), FVector(14.f, 6.f, 22.f), T0 + Qo.RotateVector(FVector(-100.f + 50.f * k, 72.f, 34.f)), Qo.Rotator());
			for (int32 k = 0; k < 14; ++k)
			{
				const float Ang = FMath::DegreesToRadians(-70.f + 140.f * k / 13.f);
				const FVector L = G(aO + FMath::Cos(Ang) * 380.f, sO + FMath::Sin(Ang) * 420.f, 12.f);
				B.K.Add(Paper(0.75f + 0.25f * B.Rand(k + 920)), FVector(20.f, 20.f, 26.f), L, FRotator::ZeroRotator, EWRLookMesh::Cylinder);
				B.K.Add(Black(), FVector(22.f, 22.f, 3.f), L + FVector(0, 0, 14.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
				if (k % 3 != 1) B.N.Add(GraveLight(3.5f), FVector(21.f, 21.f, 26.f), L, FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			}
			for (int32 k = 0; k < 12; ++k) B.K.Disc(Verdigris(1.1f), T0 + Qo.RotateVector(FVector(-60.f + 11.f * k, -40.f + 6.f * (k % 3), 55.f)), Qo.RotateVector(FVector::UpVector), 7.f, 1.f);
			for (int32 k = 0; k < 18; ++k) B.Ball(Sk + FVector(FMath::Cos(k * 0.35f) * 260.f * Sc, FMath::Sin(k * 0.35f) * 120.f * Sc - 300.f * Sc, 120.f * Sc + 30.f * FMath::Sin(k * 0.7f)), 9.f, FLinearColor(0.86f, 0.85f, 0.8f), 0.6f);
			for (const float S2 : { -1.f, 1.f }) for (int32 c = 0; c < 4; ++c) B.K.Add(GreyStone(0.8f + 0.1f * c), FVector(34.f - 6.f * c, 30.f - 5.f * c, 16.f), T0 + Qo.RotateVector(FVector(S2 * 170.f, 0.f, 8.f + 15.f * c)), Qo.Rotator() + FRotator(0.f, 30.f * c, 0.f));
			B.Lamp(T0 + FVector(0, 0, 160.f), CandleC(), 12000.f, 1800.f);
			for (int32 k = 0; k < 6; ++k)
			{
				const FVector Tp = G((300.f + 750.f * k) * Sc, -520.f * Sc, -6.f);
				Toro(B, Tp, FMath::RadiansToDegrees(FMath::Atan2(Up.Y, Up.X)), 0.7f, k % 2 == 0, 2.f * (B.Rand(k + 940) - 0.5f), k == 5);
				B.Box(Tp + FVector(0, 0, 70.f), FVector(24.f, 24.f, 70.f));
			}
		}
		(void)A;
	}

	// ---------------------------------------------------------------- L5 the Lantern Stair
	void LanternStair(FBuild& B, AWRGraveScenery* A)
	{
		// The Mourners' stair toward the Crown (world-map: every stair breaks off): a stair cut into the Spine's face,
		// flight after flight (Data/graveyard.json "stair", the generator kept every tread a metre into the rock), tōrō
		// both sides every 12 m. The last 50 m of lanterns are unlit; at the break, where the last flight stops in the
		// air, one lantern stands on the edge facing up (S3: light it and every lantern on the Stair burns gold).
		// (Slice 8: it read as a thin line up the slope, 1.6 m treads with a broken kerb. Now 2.4 m treads with worn
		// nosings between side walls stepped with them and coped, each tread's masonry carried down to the ground where
		// the slope falls away under it (at most 14 m: past that it's the break), flagged landings on their own masonry,
		// the tōrō on the walls' copings.)
		const FWRGraveData& D = FWRGraveData::Get();
		if (D.Stair.Num() < 2) return;
		// The flights' corners (local). (Round 2, the round island: the map's ground was made again under the file's
		// stair and its corners stood up to 170 m over it, the flights huge walls in the air. On a map file the stair now
		// lies on the ground: each corner on the ground under it, each flight cut in pieces of at most 8 m whose ends sit on
		// the ground, never going down (a hollow is crossed level, a landing); the turns' landings stay level.)
		TArray<FVector> Cn;
		for (const FVector& P : D.Stair) Cn.Add(B.Local(P));
		if (D.bMapFile)
		{
			TArray<FVector> Out;
			for (int32 i = 0; i < Cn.Num(); ++i)
			{
				FVector P = Cn[i];
				P.Z = GZ(B, P.X, P.Y);
				if (i == 0) { Out.Add(P); continue; }
				if (FMath::Abs(D.Stair[i].Z - D.Stair[i - 1].Z) < 5.f) { P.Z = Out.Last().Z; Out.Add(P); continue; }
				const FVector A0 = Out.Last();
				const int32 K = FMath::Max(1, FMath::CeilToInt(float(FVector::Dist2D(A0, P)) / 800.f));
				for (int32 k = 1; k <= K; ++k)
				{
					FVector Q = FMath::Lerp(A0, P, float(k) / K);
					Q.Z = FMath::Max(GZ(B, Q.X, Q.Y), Out.Last().Z);
					Out.Add(Q);
				}
			}
			Cn = Out;
		}
		const float BreakZ = Cn.Last().Z;
		TArray<FWRLookBlock> Gold;
		WRLookKit::FKit KG(B.T, Gold);
		const float Wd = 240.f, Wt = 46.f, Wh = 100.f;   // the treads' width; the side walls' thickness and height over them
		const FSurf S = Limestone(0.84f), Sw = Limestone(0.76f);
		const auto Under = [&](const FVector& P) { return FMath::Clamp(float(P.Z) - GZ(B, float(P.X), float(P.Y)), 0.f, 1400.f); };
		float SinceToro = 0.f;
		for (int32 i = 0; i + 1 < Cn.Num(); ++i)
		{
			const FVector P0 = Cn[i], P1 = Cn[i + 1];
			const FVector Run = P1 - P0;
			const float Rise = Run.Z;
			const FVector2D Flat(Run.X, Run.Y);
			const float Len = float(Flat.Size());
			if (Len < 10.f) continue;
			const FVector Dir = FVector(Flat.X, Flat.Y, 0.f) / Len;
			const FVector Side(-Dir.Y, Dir.X, 0.f);
			const FRotator R(0.f, FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X)), 0.f);
			if (FMath::Abs(Rise) < 5.f)
			{
				// A landing at the turn: a flagged platform on its masonry, as wide as both flights it joins.
				const FVector C = (P0 + P1) * 0.5f;
				const float Lx = Len + Wd + 2.f * Wt, Ly = Wd + 2.f * Wt + 120.f;
				const float Dn = FMath::Min(250.f, FMath::Max3(Under(C + Side * Ly * 0.5f), Under(C - Side * Ly * 0.5f), Under(C)) + 80.f);
				B.K.Add(Sw, FVector(Lx, Ly, Dn), C + FVector(0, 0, -Dn * 0.5f), R);
				for (int32 f = 0; f < 4; ++f) B.K.Add(S.Dim(0.95f + 0.12f * B.Rand(i * 7 + f)), FVector(Lx * 0.5f - 6.f, Ly * 0.5f - 6.f, 6.f), C + R.RotateVector(FVector((f % 2 ? 0.25f : -0.25f) * Lx, (f < 2 ? -0.25f : 0.25f) * Ly, 2.f)), R);
				B.K.Add(Moss(0.75f), FVector(Lx * 0.4f, 30.f, 3.f), C + R.RotateVector(FVector(0.f, Ly * 0.5f - 18.f, 6.f)), R);
				B.Box(C + FVector(0, 0, -30.f), FVector(Lx * 0.5f, Ly * 0.5f, 30.f), R);
				continue;
			}
			const int32 N = FMath::Max(1, FMath::CeilToInt(Rise / 30.f));
			const bool bLast = i + 2 == Cn.Num();
			const float Pitch = FMath::RadiansToDegrees(FMath::Atan2(Rise, Len));
			for (int32 s = 0; s < N; ++s)
			{
				const float T0 = float(s) / N, T1 = float(s + 1) / N;
				const FVector Tread = FMath::Lerp(P0, P1, (T0 + T1) * 0.5f);
				const float Top = FMath::Lerp(P0.Z, P1.Z, T1);
				const FVector Tp(Tread.X, Tread.Y, Top);
				// The broken end: the last flight's last treads crumble off.
				if (bLast && s > N - 3) { B.K.Add(Limestone(0.75f), FVector(Len / N * 0.7f, 120.f, 26.f), FVector(Tread.X, Tread.Y, Top - 20.f) + Side * 30.f, R + FRotator(6.f, 0.f, 8.f)); continue; }
				// (round 2: each tread's masonry ran down to the ground, up to 14 m, and with the side walls stepped on it
				// the flights read as huge flat slabs. Now each tread is two or three stones across with a worn nosing, its
				// bedding at most 2.2 m deep, and where the slope falls further away the bare rock it was cut from shows
				// under it: rough blocks heaped down to the ground.)
				const float Dn = FMath::Max3(Under(Tp + Side * (Wd * 0.5f + Wt)), Under(Tp - Side * (Wd * 0.5f + Wt)), Under(Tp));
				const float Hb = FMath::Clamp(Dn + 40.f, 50.f, 220.f);
				const int32 Ns = 2 + int32(B.Rand(i * 43 + s) * 1.99f);
				float Yc = -Wd * 0.5f;
				for (int32 k = 0; k < Ns; ++k)
				{
					const float Wk = k + 1 == Ns ? Wd * 0.5f - Yc : Wd / Ns * (0.8f + 0.4f * B.Rand(i * 47 + s * 3 + k));
					const float Sink = B.Rand(i * 53 + s * 5 + k) < 0.12f ? 3.f + 4.f * B.Rand(i + s + k) : 0.f;
					const FRotator Rk = R + FRotator(Sink > 0.f ? 2.f * (B.Rand(i * 59 + s + k) - 0.5f) : 0.f, 0.f, Sink > 0.f ? 2.f : 0.f);
					B.K.Add(S.Dim(0.88f + 0.2f * B.Rand(i * 31 + s * 7 + k)), FVector(Len / N + 3.f, Wk - 1.f, 30.f), Tp + Side * (Yc + Wk * 0.5f) + FVector(0, 0, -15.f - Sink), Rk);
					B.K.Add(S.Dim(1.08f + 0.06f * B.Rand(i + s * 3 + k)), FVector(10.f, Wk - 1.f, 4.f), Tp + Side * (Yc + Wk * 0.5f) + Dir * (Len / N * 0.5f - 5.f) + FVector(0, 0, 0.5f - Sink), Rk);
					Yc += Wk;
				}
				if (B.Rand(i * 61 + s) < 0.1f) B.K.Add(Moss(0.75f), FVector(Len / N * 0.6f, 20.f, 2.f), Tp + Side * (Wd * 0.5f - 12.f) + FVector(0, 0, 1.f), R);
				B.K.Add(Sw.Dim(0.9f), FVector(Len / N + 4.f, Wd, Hb - 30.f), Tp + FVector(0, 0, -30.f - (Hb - 30.f) * 0.5f), R);
				if (Dn > Hb)
				{
					const FSurf Rk = FSurf::Rock(Rgb(170, 164, 150) * 0.5f, 0.9f);
					const float Lo = Tp.Z - Dn - 40.f, Hi = Tp.Z - Hb + 10.f;
					const int32 Nr = FMath::Clamp(int32((Hi - Lo) / 160.f) + 1, 1, 8);
					for (int32 r = 0; r < Nr; ++r)
					{
						const float Z = FMath::Lerp(Hi, Lo, (r + 0.5f) / Nr);
						const float Wr = Wd + 2.f * Wt + 40.f + 60.f * float(r) / Nr + 40.f * B.Rand(i * 67 + s * 3 + r);
						B.K.Add(Rk.Dim(0.85f + 0.25f * B.Rand(i * 71 + s + r)), FVector(Len / N * (1.4f + 0.6f * B.Rand(i * 73 + s + r)), Wr, (Hi - Lo) / Nr + 40.f), FVector(Tp.X, Tp.Y, Z) + Side * 40.f * (B.Rand(i * 79 + s + r) - 0.5f), R + FRotator(6.f * (B.Rand(i * 83 + s + r) - 0.5f), 10.f * (B.Rand(i * 89 + s + r) - 0.5f), 8.f * (B.Rand(i * 97 + s + r) - 0.5f)));
					}
				}
			}
			// The side walls (round 2: they were stepped boxes, one a tread): coursed stone laid along the flight's pitch,
			// two courses of long and short stones under a sloped coping, in runs of 2-4 m; a run in seven fallen, broken
			// down to its lowest course, its stones lying on the treads or tumbled down the slope beside.
			const float Climb = FMath::Sqrt(Len * Len + Rise * Rise);
			const FRotator Rp = R + FRotator(Pitch, 0.f, 0.f);
			for (const float S2 : { -1.f, 1.f })
			{
				float d = 0.f;
				int32 k = 0;
				while (d < Climb - 5.f)
				{
					const float L = FMath::Min(Climb - d, 200.f + 200.f * B.Rand(i * 101 + k * 7 + int32(S2)));
					const float Tm = (d + L * 0.5f) / Climb;
					const FVector Mid = FMath::Lerp(P0, P1, Tm) + Side * S2 * (Wd * 0.5f + Wt * 0.5f);
					const bool bBroken = B.Rand(i * 103 + k * 11 + int32(S2) * 3) < 0.14f && !(bLast && Tm > 0.8f);
					// (the wall's foot is the treads' line less a tread's rise, so it meets them on every step)
					const float Foot = -18.f;
					// Two courses: each of stones 50-110 cm long, their joints staggered.
					for (int32 cr = 0; cr < (bBroken ? 1 : 2); ++cr)
					{
						const float Zc = Foot + (cr + 0.5f) * (Wh - Foot) / 2.f;
						float x = -L * 0.5f + (cr % 2) * 30.f;
						if (cr % 2) B.K.Add(Sw.Dim(0.92f + 0.14f * B.Rand(i * 107 + k + cr)), FVector(30.f, Wt, (Wh - Foot) / 2.f - 2.f), Mid + Rp.RotateVector(FVector(-L * 0.5f + 15.f, 0.f, Zc)), Rp);
						int32 j = 0;
						while (x < L * 0.5f - 2.f)
						{
							const float Ls = FMath::Min(L * 0.5f - x, 50.f + 60.f * B.Rand(i * 109 + k * 13 + cr * 5 + j));
							B.K.Add(Sw.Dim(0.86f + 0.24f * B.Rand(i * 113 + k * 17 + cr * 7 + j)), FVector(Ls - 2.f, Wt - 2.f * (j % 2), (Wh - Foot) / 2.f - 2.f), Mid + Rp.RotateVector(FVector(x + Ls * 0.5f, 0.f, Zc)), Rp);
							x += Ls;
							++j;
						}
					}
					if (!bBroken)
					{
						B.K.Add(S.Dim(1.08f), FVector(L + 2.f, Wt + 10.f, 9.f), Mid + Rp.RotateVector(FVector(0.f, 0.f, Wh + 4.f)), Rp);
						B.K.Add(S.Dim(1.12f), FVector(L + 2.f, Wt * 0.5f, 7.f), Mid + Rp.RotateVector(FVector(0.f, 0.f, Wh + 11.f)), Rp + FRotator(0.f, 0.f, 0.f));
						if (B.Rand(i * 127 + k + int32(S2)) < 0.2f) B.K.Add(Moss(0.75f), FVector(L * 0.4f, Wt + 11.f, 3.f), Mid + Rp.RotateVector(FVector(L * (B.Rand(i + k) - 0.5f) * 0.4f, 0.f, Wh + 9.f)), Rp);
					}
					else
					{
						// Its fallen stones: two on the treads beside it, the rest down the slope outside.
						for (int32 f = 0; f < 4; ++f)
						{
							const FVector Fp = Mid + Rp.RotateVector(FVector(L * (B.Rand(i * 131 + k + f) - 0.5f), 0.f, 0.f)) + Side * S2 * (f < 2 ? -60.f - 40.f * f : 80.f + 90.f * f);
							B.K.Add(Sw.Dim(0.9f + 0.15f * B.Rand(f + k)), FVector(60.f + 30.f * B.Rand(i + f), 40.f, 30.f), FVector(Fp.X, Fp.Y, f < 2 ? Fp.Z + 14.f : GZ(B, Fp.X, Fp.Y) + 10.f), FRotator(20.f * (B.Rand(i * 137 + f) - 0.5f), 360.f * B.Rand(i * 139 + f), 25.f * (B.Rand(i * 149 + f) - 0.5f)));
						}
					}
					// The wall's own footing down to the ground, the rock under it where the slope falls away.
					const float Dw = Under(Mid);
					if (Dw > 30.f)
					{
						const float Fd = FMath::Min(Dw + 30.f, 200.f);
						B.K.Add(Sw.Dim(0.8f), FVector(L + 2.f, Wt + 8.f, Fd), FVector(Mid.X, Mid.Y, Mid.Z + Foot - Fd * 0.5f), R);
					}
					d += L;
					++k;
				}
			}
			// One sloped collision box per flight under the treads (walk it like a ramp), and the walls either side.
			B.Box((P0 + P1) * 0.5f + FVector(0, 0, -30.f), FVector(Climb * 0.5f, Wd * 0.5f, 30.f), R + FRotator(Pitch, 0.f, 0.f));
			for (const float S2 : { -1.f, 1.f }) B.Box((P0 + P1) * 0.5f + Side * S2 * (Wd * 0.5f + Wt * 0.5f) + FVector(0, 0, Wh * 0.5f), FVector(Climb * 0.5f, Wt * 0.5f, Wh * 0.5f), R + FRotator(Pitch, 0.f, 0.f));
			// Tōrō on the walls' copings either side every 9 m along the climb: unlit in the last 50 m; the gold copies for S3.
			for (float d = 450.f - SinceToro; d < Climb; d += 900.f)
			{
				const float T = d / Climb;
				// (on the coping there: the walls follow the flight's pitch)
				const float Zc = FMath::Lerp(P0.Z, P1.Z, T);
				const FVector P = FVector(FMath::Lerp(P0.X, P1.X, T), FMath::Lerp(P0.Y, P1.Y, T), Zc);
				const bool bUnlit = P.Z > BreakZ - 5000.f;
				for (const float S2 : { -1.f, 1.f })
				{
					const FVector Base = P + Side * S2 * (Wd * 0.5f + Wt * 0.5f) + FVector(0, 0, Wh + 10.f);
					Toro(B, Base, R.Yaw + 90.f * S2, 0.62f, !bUnlit && S2 > 0.f, 0.f, bUnlit);
					if (!bUnlit) KG.Add(FSurf::Lit(Rgb(255, 196, 96) * 0.6f, 6.f), FVector(20.f, 20.f, 20.f), Base + FVector(0, 0, 128.f * 0.62f), FRotator(0.f, R.Yaw, 0.f));
				}
			}
			SinceToro = FMath::Fmod(SinceToro + Climb, 900.f);
		}
		// The last lantern on the edge at the break, facing up (S3's spot is here; its own light when lit).
		const FVector Brk = Cn.Last();
		Toro(B, Brk + FVector(0, 0, -4.f), 0.f, 0.75f, false, -18.f, true);
		// The gold night look and the stair's lamps (near lamps: the world's light budget).
		A->NearLamps = A->NightLights;
		A->NearPower = A->NightPower;
		A->NightLights.Reset();
		A->NightPower.Reset();
		if (!B.bServer && Gold.Num())
		{
			A->AltNightRoot = NewObject<USceneComponent>(A);
			A->AltNightRoot->SetupAttachment(A->GetRootComponent());
			A->AltNightRoot->RegisterComponent();
			FWRBuildLook::Spawn(A, A->AltNightRoot, Gold, FLinearColor(0.25f, 0.2f, 0.15f), false);
			A->AltNightRoot->SetVisibility(false, true);
		}
	}

	// ---------------------------------------------------------------- the camps
	void Camp(FBuild& B, AWRGraveScenery* A)
	{
		// A castaway camp in a coombe's mouth over its shingle cove (world-map: three on the outer coast): the newcomers'
		// fire and lean-to (the forest camp's own build), and below on the shingle the wreck of the ship that brought
		// them, broken-backed, ribs showing, a snapped mast. A tōrō someone carried down from the fields stands at the
		// camp's edge, unlit: they don't know the Mourners' ways yet.
		B.Camp();
		const float Yaw = 180.f;   // the camp faces west, to the sea
		const FVector Wp = FRotator(0.f, 0.f, 0.f).RotateVector(FVector(3800.f + 400.f * B.Rand(4), 900.f * (B.Rand(5) - 0.5f), 0.f));
		Wreck(B, FVector(-Wp.X * 0.f - 0.f, 0.f, 0.f) + FVector(Wp.X, Wp.Y, GZ(B, Wp.X, Wp.Y) - 40.f), Yaw + 70.f + 30.f * B.Rand(6), 1800.f, A->Variant * 13 + 5);
		Toro(B, GAt(B, -600.f, 900.f), 0.f, 0.8f, false, 3.f, true);
	}

	// ---------------------------------------------------------------- the lantern roads
	void Road(FBuild& B, AWRGraveScenery* A)
	{
		// A tōrō every 30 m along every old road, alternating sides (world-map's readable night: from 1 km the roads read
		// as dotted green lines). Their light boxes glow by night; the nearest few also cast light (the world's budget).
		const FWRGraveData& D = FWRGraveData::Get();
		if (!D.Roads.IsValidIndex(A->Index)) return;
		const FName RoadId = D.Roads[A->Index].Id;
		for (const FWRGraveData::FToro& T : D.Toro)
		{
			// Each tōrō belongs to the road whose line passes nearest it.
			float Best = TNumericLimits<float>::Max();
			int32 BestRoad = INDEX_NONE;
			for (int32 r = 0; r < D.Roads.Num(); ++r)
			{
				const TArray<FVector>& P = D.Roads[r].Points;
				for (int32 i = 0; i + 1 < P.Num(); ++i)
				{
					const float Dd = FMath::PointDistToSegment(FVector(T.At.X, T.At.Y, 0.f), FVector(P[i].X, P[i].Y, 0.f), FVector(P[i + 1].X, P[i + 1].Y, 0.f));
					if (Dd < Best) { Best = Dd; BestRoad = r; }
				}
			}
			if (BestRoad != A->Index || T.bStair) continue;
			Toro(B, B.Local(T.At) + FVector(0, 0, -8.f), T.Yaw, 1.f, true, 2.f * (B.Rand(int32(T.At.X)) - 0.5f));
			B.Box(B.Local(T.At) + FVector(0, 0, 90.f), FVector(30.f, 30.f, 90.f));
		}
		A->NearLamps = A->NightLights;
		A->NearPower = A->NightPower;
		A->NightLights.Reset();
		A->NightPower.Reset();
		(void)RoadId;
	}

	// ---------------------------------------------------------------- the grave fields
	void Field(FBuild& B, AWRGraveScenery* A)
	{
		// Rows north to south, a stone at each grave's head (west end) facing east to the sunrise (GY 2.2 G1: four
		// styles; build-biome-graveyard 1: 8% leaning back, 5% fallen, kerbs on 30%), a small tōrō every 6th stone.
		// Smith's fields carry slag stones; the chapel road's are sealed with heartwood stakes, roots and white blossom
		// (the counter shown before it is needed, GY 2.14); the Rows End stop part-way and the rest are dug and empty.
		const FWRGraveData& D = FWRGraveData::Get();
		if (!D.Fields.IsValidIndex(A->Index)) return;
		const FWRGraveData::FField& F = D.Fields[A->Index];
		int32 Salt = A->Index * 1009;
		for (const FWRGraveData::FRow& Row : F.Rows)
		{
			const FVector2D Step = Row.N > 1 ? (Row.B - Row.A) / float(Row.N - 1) : FVector2D::ZeroVector;
			for (int32 i = 0; i < Row.N; ++i)
			{
				++Salt;
				const FVector2D Wp = Row.A + Step * float(i);
				const FVector L = B.Local(FVector(Wp, 0.f));
				// (slice 8: every stone on its row's line at its row's yaw read as a grid of the same stone; each now a little off
				// its line, turned a degree or two, on its own mound, a few gone to only the mound)
				const FVector Base = GAt(B, L.X + 34.f * (B.Rand(Salt + 31) - 0.5f), L.Y + 24.f * (B.Rand(Salt + 33) - 0.5f));
				const float Yw = 4.f * (B.Rand(Salt + 35) - 0.5f);
				if (B.Rand(Salt + 37) < 0.05f && !F.bStaked) { Mound(B, Base + FVector(100.f, 0.f, 0.f), Yw, 180.f, 80.f, 8.f, Turf(0.8f)); continue; }
				if (F.bSmiths)
				{
					Headstone(B, Base, Yw, 0, 60.f + 60.f * B.Rand(Salt + 19), B.Rand(Salt + 9) < 0.1f ? 8.f : 2.f * B.Rand(Salt + 13), B.Rand(Salt + 7) < 0.04f, false, true, Salt, true);
					Mound(B, Base + FVector(105.f, 0.f, 0.f), Yw, 185.f, 80.f, 12.f, FSurf::Cloth(Rgb(84, 80, 76) * 0.45f));
				}
				else Grave(B, Base, Yw, Salt * 5 + 1);
				if (i % 6 == 5 && !F.bSmiths) Toro(B, Base + FVector(-60.f, 110.f, 0.f), 0.f, 0.55f, false);
				if (F.bSmiths && B.Rand(Salt + 25) < 0.7f)
				{
					// The smith's hammer laid on the grave.
					B.K.Rod(OldWood(0.8f), Base + FVector(80.f, -10.f, 14.f), Base + FVector(140.f, 18.f, 14.f), 4.f);
					B.K.Add(Iron(), FVector(10.f, 22.f, 9.f), Base + FVector(144.f, 20.f, 16.f), FRotator(0.f, 25.f, 0.f));
				}
				if (F.bStaked)
				{
					// A heartwood stake driven in at the grave's heart; roots bind the slab and white blossom over it.
					B.K.Rod(FSurf::Wood(Rgb(196, 150, 96) * 0.5f), Base + FVector(100.f, 0.f, -20.f), Base + FVector(104.f, 4.f, 70.f), 9.f);
					for (int32 r = 0; r < 4; ++r) B.Root({ Base + FVector(40.f + r * 40.f, -50.f, 2.f), Base + FVector(60.f + r * 40.f, 0.f, 16.f), Base + FVector(80.f + r * 40.f, 50.f, 2.f) }, 4.f, 2.f, RootC(), 5);
					for (int32 f = 0; f < 6; ++f) B.Ball(Base + FVector(70.f + 20.f * f, (B.Rand(Salt + f) - 0.5f) * 60.f, 18.f), 5.f, FLinearColor(0.85f, 0.84f, 0.8f), 0.6f, 1.f, 6, 3);
				}
			}
			if (F.bEnds)
			{
				// Past the last stone: the graves they dug for the dead who never came: open holes with spoil heaps.
				const FVector2D Dir = Row.N > 1 ? (Row.B - Row.A).GetSafeNormal() : FVector2D(0.f, 1.f);
				for (int32 k = 1; k <= 3; ++k)
				{
					const FVector2D Wp = Row.B + Dir * (200.f * k);
					const FVector L = B.Local(FVector(Wp, 0.f));
					const FVector Base = GAt(B, L.X, L.Y);
					B.K.Add(Black(0.4f), FVector(190.f, 80.f, 4.f), Base + FVector(100.f, 0.f, 1.f));
					B.K.Add(Soil(0.9f), FVector(160.f, 50.f, 40.f), Base + FVector(100.f, 70.f, 12.f), FRotator(0.f, 0.f, 10.f));
				}
			}
		}
		// The field's walls (a gate gap east).
		for (const FWRGraveData::FWall& W : D.Walls)
		{
			if (W.Field != F.Id) continue;
			for (int32 i = 0; i + 1 < W.Points.Num(); ++i)
			{
				const FVector L0 = B.Local(FVector(W.Points[i], 0.f)), L1 = B.Local(FVector(W.Points[i + 1], 0.f));
				DryWall(B, FVector2D(L0.X, L0.Y), FVector2D(L1.X, L1.Y), 90.f, A->Index * 71 + i);
			}
		}
	}

	// ---------------------------------------------------------------- trees (one 200 m cell)
	void Trees(FBuild& B, AWRGraveScenery* A)
	{
		// Leaning grey hawthorns (G1, G3; pushed east by the sea wind) and dead elms (G3). The yews are the server's
		// nodes (they can be cut for yew logs and grow back).
		const FWRGraveData& D = FWRGraveData::Get();
		for (const FWRGraveData::FTree& T : D.Trees)
		{
			if (T.Kind == TEXT("yew")) continue;
			if (FMath::FloorToInt(T.Base.X / 20000.f) * 1000 + FMath::FloorToInt(T.Base.Y / 20000.f) != A->Index) continue;
			const FVector L = B.Local(T.Base);
			const FVector Base = GAt(B, L.X, L.Y, -8.f);
			// (Its own old yaw picks its variant and its turn of the lean: a map file's yaws are turned, and negative.)
			const int32 Own = FWRGraveData::Get().bMapFile ? (FMath::RoundToInt(T.Yaw - T.Turn) % 360 + 360) % 360 : int32(T.Yaw);
			if (T.Kind == TEXT("hawthorn"))
			{
				// Lean along +X (the kit's lean axis) = east (a map file's: the east the map turned there), turned a
				// little either way.
				B.Tree(TEXT("hawthorn"), Own % 4, Base, T.Height, FRotator(0.f, T.Turn - A->GetActorRotation().Yaw + 20.f * (B.Rand(Own) - 0.5f), 0.f), 180.f, 14.f);
			}
			else B.Tree(TEXT("dead_elm"), Own % 4, Base, T.Height, FRotator(0.f, T.Yaw, 0.f), 600.f);
		}
	}

	// ---------------------------------------------------------------- the chalk stream
	void Stream(FBuild& B, AWRGraveScenery* A)
	{
		// The winterbourne in the ford vale (GY H4): a clear chalk stream 2-5 m wide over pale flint gravel from a spring at
		// the Chapel Heights' foot to the sea. A plank footbridge where the Coast Road crosses it; the Ford of Washing's
		// stepping stones are the hand site's own.
		const FWRGraveData& D = FWRGraveData::Get();
		TArray<FVector> Pts;
		TArray<float> W;
		// (12-27, Raven: a puddle floating on a hill by Washing Cove. The round island's stream has a bed of its own now,
		// Tools/terrain/grave_dales.mjs: a point every 6 m down the dale's floor with its water's level, which never climbs,
		// so the water lies where the file says, run 1.8 m into each bank to hide its edge under the ground.)
		const bool bOwnBed = D.bMapFile && D.Stream.Num() > 30;
		for (int32 i = 0; i < D.Stream.Num(); ++i)
		{
			const FVector4f& P = D.Stream[i];
			const FVector L = B.Local(FVector(P.X, P.Y, P.Z));
			if (bOwnBed) { Pts.Add(L); W.Add(P.W + 360.f); continue; }
			// Densify between points so the ribbon follows the carved bed.
			if (i > 0)
			{
				const FVector Prev = Pts.Last();
				const int32 N = FMath::Max(1, FMath::CeilToInt(float(FVector::Dist2D(Prev, L)) / 200.f));
				for (int32 k = 1; k < N; ++k) { Pts.Add(FMath::Lerp(Prev, L, float(k) / N)); W.Add(FMath::Lerp(W.Last(), P.W + 60.f, float(k) / N)); }
			}
			Pts.Add(L);
			W.Add(P.W + 60.f);
		}
		// (round 2: the file's nine points run straight over the land between them, so the ribbon lay under the ground or
		// over it by metres and no water showed, at the Ford of Washing either. Each point now sits on the ground under
		// it, its lowest across the bed, a hand over it, never climbing as it runs to the sea.)
		for (int32 i = 0; i < Pts.Num() && !bOwnBed; ++i)
		{
			const FVector Dn = (Pts[FMath::Min(i + 1, Pts.Num() - 1)] - Pts[FMath::Max(i - 1, 0)]).GetSafeNormal2D();
			const FVector Sd(-Dn.Y, Dn.X, 0.f);
			float Lo = GZ(B, Pts[i].X, Pts[i].Y);
			for (const float f : { -0.3f, 0.3f }) Lo = FMath::Min(Lo, GZ(B, Pts[i].X + Sd.X * W[i] * f, Pts[i].Y + Sd.Y * W[i] * f));
			Pts[i].Z = Lo + 14.f;
			if (i > 0) Pts[i].Z = FMath::Min(Pts[i].Z, Pts[i - 1].Z + 2.f);
		}
		bool bRun = false;
		if (bOwnBed)
		{
			// (12-28) the island's running water, WRRiver's, from its own points and widths.
			TArray<FVector> Wp; TArray<float> Ww;
			for (int32 i = 0; i < Pts.Num(); ++i) { Wp.Add(A->GetActorTransform().TransformPosition(Pts[i])); Ww.Add(W[i] - 360.f); }
			bRun = WRRiver::Build(A, Wp, Ww, TEXT("graveyard")) != nullptr;
		}
		if (!bRun) WaterRibbon(A, Pts, W);
		// The bed: pale flint gravel along both banks (the generated pebbles in the chalk's white), flints in the shallows,
		// cress in the water's edge here and there.
		static const TCHAR* Peb[3] = { TEXT("SM_Pebbles_A"), TEXT("SM_Pebbles_B"), TEXT("SM_Pebbles_C") };
		for (int32 i = 0; i < Pts.Num(); i += bOwnBed ? 1 : 2)
		{
			if (bOwnBed) W[i] -= 120.f;   // (the gravel at the water's edge, not under the turf)
			const FVector Dn = (Pts[FMath::Min(i + 1, Pts.Num() - 1)] - Pts[FMath::Max(i - 1, 0)]).GetSafeNormal2D();
			const FVector Sd(-Dn.Y, Dn.X, 0.f);
			const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Dn.Y, Dn.X));
			for (const float S : { -1.f, 1.f })
			{
				const FVector Q = Pts[i] + Sd * S * (W[i] * 0.5f + 20.f * B.Rand(i * 5 + int32(S)));
				Gen(B, Peb[(i / 2 + int32(S > 0.f)) % 3], Chalk(0.82f + 0.2f * B.Rand(i * 11 + int32(S))), FVector(Q.X, Q.Y, GZ(B, Q.X, Q.Y) - 4.f), FRotator(0.f, Yaw + 8.f * (B.Rand(i) - 0.5f), 0.f), FVector(0.5f, 0.45f, 0.8f));
				if (B.Rand(i * 13 + int32(S)) < 0.25f) Mound(B, FVector(Q.X, Q.Y, Pts[i].Z - 4.f), Yaw, 120.f, 50.f, 6.f, FSurf::Cloth(Rgb(70, 104, 52) * 0.45f));
			}
			for (int32 k = 0; k < 3; ++k) B.K.Add(Chalk(0.8f + 0.2f * B.Rand(i * 3 + k)), FVector(20.f, 15.f, 9.f), Pts[i] + Dn * (B.Rand(i * 7 + k) - 0.5f) * 200.f + Sd * (B.Rand(i * 9 + k) - 0.5f) * W[i] * 0.7f + FVector(0, 0, -12.f), FRotator(0.f, 60.f * k, 0.f));
		}
		// The Coast Road's footbridge: where the road's line crosses the stream.
		if (const FWRGraveData::FPath* Road = D.FindRoad(TEXT("coast_road")))
		{
			for (int32 i = 0; i + 1 < Road->Points.Num(); ++i)
			{
				const FVector A0 = B.Local(Road->Points[i]), A1 = B.Local(Road->Points[i + 1]);
				for (int32 s = 0; s + 1 < Pts.Num(); ++s)
				{
					FVector Hit, Hit2;
					FMath::SegmentDistToSegment(FVector(A0.X, A0.Y, 0.f), FVector(A1.X, A1.Y, 0.f), FVector(Pts[s].X, Pts[s].Y, 0.f), FVector(Pts[s + 1].X, Pts[s + 1].Y, 0.f), Hit, Hit2);
					if (FVector::Dist2D(Hit, Hit2) > 50.f) continue;
					const FVector Dir = (A1 - A0).GetSafeNormal2D();
					const FRotator R(0.f, FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X)), 0.f);
					const FVector C(Hit.X, Hit.Y, Pts[s].Z + 70.f);
					const float Span = W[s] + 300.f;
					for (int32 p = -4; p <= 4; ++p) B.K.Add(OldWood(0.8f + 0.1f * (p % 2)), FVector(26.f, 200.f, 7.f), C + R.RotateVector(FVector(p * 30.f * Span / 270.f, 0.f, 0.f)), R);
					for (const float S2 : { -1.f, 1.f }) B.K.Add(Timber(0.7f), FVector(Span, 16.f, 22.f), C + R.RotateVector(FVector(0.f, S2 * 80.f, -14.f)), R);
					B.Box(C, FVector(Span * 0.5f, 100.f, 8.f), R);
					s = Pts.Num();
				}
			}
		}
	}

	// ---------------------------------------------------------------- the Bone Pits and the lime pits
	void BonePit(FBuild& B, AWRGraveScenery* A)
	{
		// An open burial pit of the Bone Pits (G3): bones heaped on its floor where the overflow was laid, lime-white at
		// the edges. The first pit has the timber jib crane that lowered them, its rope and bone cradle swaying; the third
		// a cart tipped at the lip.
		const FWRGraveData& D = FWRGraveData::Get();
		if (!D.BonePits.IsValidIndex(A->Index)) return;
		const float R = D.BonePits[A->Index].W, Dep = D.BonePitDepth[A->Index];
		BonePile(B, GAt(B, 0.f, 0.f), R * 0.55f, A->Index * 97, 6);
		for (int32 k = 0; k < 4; ++k) BonePile(B, GAt(B, FMath::Cos(k * 1.7f) * R * 0.5f, FMath::Sin(k * 1.7f) * R * 0.5f), R * 0.25f, A->Index * 97 + k * 13, 2);
		if (A->Index == 0)
		{
			const FVector Foot = GAt(B, R + 300.f, 0.f);
			B.K.Add(Timber(0.7f), FVector(60.f, 60.f, 700.f), Foot + FVector(0, 0, 350.f));
			for (int32 l = 0; l < 3; ++l) B.K.Rod(Timber(0.65f), Foot + FRotator(0.f, 120.f * l + 30.f, 0.f).Vector() * 220.f, Foot + FVector(0, 0, 300.f), 18.f);
			const FVector Tip = Foot + FVector(-R - 200.f, 0.f, 650.f);
			B.K.Rod(Timber(0.7f), Foot + FVector(0, 0, 600.f), Tip, 20.f);
			B.K.Rod(Timber(0.65f), Foot + FVector(0, 0, 200.f), Foot + FVector(-260.f, 0.f, 600.f), 14.f);
			B.Line(Tip, Tip - FVector(0, 0, 500.f + Dep), 2.f, 0.f, RopeC(), 2);
			BonePile(B, Tip - FVector(0, 0, 520.f + Dep * 0.5f), 70.f, 333, 1);
			B.Box(Foot + FVector(0, 0, 350.f), FVector(40.f, 40.f, 350.f));
		}
		if (A->Index == 2)
		{
			const FVector C = GAt(B, R + 150.f, 200.f, 50.f);
			B.K.Add(OldWood(0.7f), FVector(240.f, 130.f, 70.f), C, FRotator(-25.f, 200.f, 0.f));
			for (const float S2 : { -1.f, 1.f }) B.K.Disc(OldWood(0.6f), C + FRotator(0.f, 200.f, 0.f).RotateVector(FVector(40.f, S2 * 80.f, -30.f)), FRotator(0.f, 290.f, 0.f).Vector(), 120.f, 10.f);
			B.Box(C, FVector(120.f, 70.f, 50.f), FRotator(-25.f, 200.f, 0.f));
		}
	}

	void LimePit(FBuild& B, AWRGraveScenery* A)
	{
		// A quicklime slurry basin (G3; the hazard is WRGraveHazards'): a milky white surface sitting a hand below the rim,
		// a cracked white crust round it, a few animal bones gone chalky at its edge. Two have plank bridges across.
		const FWRGraveData& D = FWRGraveData::Get();
		if (!D.Lime.IsValidIndex(A->Index)) return;
		const float R = D.Lime[A->Index].Radius;
		B.K.Disc(Lime(0.95f), FVector(0, 0, 0.f), FVector::UpVector, R * 2.f - 40.f, 6.f);
		B.K.Disc(FSurf::Glaze(Rgb(236, 234, 226) * 0.66f, 0.3f), FVector(0, 0, 3.f), FVector::UpVector, R * 1.6f, 2.f);
		for (int32 k = 0; k < 14; ++k)
		{
			const float Ang = k * 2.f * PI / 14.f;
			B.K.Add(Lime(1.f), FVector(90.f + 40.f * B.Rand(k), 50.f, 8.f), GAt(B, FMath::Cos(Ang) * (R + 30.f), FMath::Sin(Ang) * (R + 30.f), 2.f), FRotator(0.f, FMath::RadiansToDegrees(Ang) + 90.f, 0.f));
		}
		if (A->Index % 3 == 0) LongBone(B, FVector(R * 0.6f, -40.f, 4.f), FVector(R * 0.6f + 40.f, 10.f, 6.f), 2.2f, Rgb(237, 235, 224) * 0.7f);
		if (A->Index == 0 || A->Index == 3)
		{
			const float Span = R * 2.f + 200.f;
			for (int32 p = 0; p < 3; ++p) B.K.Add(OldWood(0.75f + 0.1f * p), FVector(Span, 34.f, 8.f), FVector(0.f, -36.f + p * 36.f, GZ(B, -R - 100.f, 0.f) + 12.f), FRotator(0.f, 0.f, 0.f));
			B.Box(FVector(0.f, 0.f, GZ(B, -R - 100.f, 0.f) + 12.f), FVector(Span * 0.5f, 55.f, 6.f));
		}
	}
}

// ================================================================================================ the dispatch

void AWRGraveScenery::ApplyState(bool bOn)
{
	bStateShown = bOn;
	if (StateOn) StateOn->SetVisibility(bOn, true);
	if (StateOff) StateOff->SetVisibility(!bOn, true);
	if (StateBox) StateBox->SetCollisionEnabled(bOn ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
}

void AWRGraveScenery::BuildGrave()
{
	using namespace WRGraveSceneryImpl;
	const FName K = Kind;
	const float Cull = IsLandmark(K) ? 0.f
		: K == TEXT("room") || K == TEXT("link") ? WRTune(TEXT("graveyardWorld.underCull"), 16000.f)
		: IsKit(K) ? WRTune(TEXT("graveyardWorld.kitCull"), 30000.f)
		: WRTune(TEXT("graveyardWorld.siteCull"), 60000.f);
	FBuild B(this, Cull);
	GenQueue().Reset();
	bool bBuilt = true;
	if (K == TEXT("chapel")) WRGraveLandmarks::Chapel(B, this);
	else if (K == TEXT("great_yew")) WRGraveLandmarks::GreatYew(B, this);
	else if (K == TEXT("belfry")) WRGraveLandmarks::Belfry(B, this);
	else if (K == TEXT("bone_giant")) WRGraveLandmarks::BoneGiant(B, this);
	else if (K == TEXT("stair")) WRGraveLandmarks::LanternStair(B, this);
	else if (K == TEXT("lantern_stair")) { /* the site row: the Stair itself is the "stair" piece */ }
	else if (K == TEXT("camp")) WRGraveLandmarks::Camp(B, this);
	else if (K == TEXT("road")) WRGraveLandmarks::Road(B, this);
	else if (K == TEXT("field")) WRGraveLandmarks::Field(B, this);
	else if (K == TEXT("trees")) WRGraveLandmarks::Trees(B, this);
	else if (K == TEXT("stream")) WRGraveLandmarks::Stream(B, this);
	else if (K == TEXT("bone_pit")) WRGraveLandmarks::BonePit(B, this);
	else if (K == TEXT("lime_pit")) WRGraveLandmarks::LimePit(B, this);
	else if (K == TEXT("room") || K == TEXT("link")) bBuilt = WRGraveCatacombs::Build(B, this);
	else bBuilt = WRGraveSites::Build(B, this);
	if (!bBuilt)
	{
		UE_LOG(LogWildreach, Warning, TEXT("GRAVEYARD scenery: no builder for kind %s (%s)"), *K.ToString(), *SiteId.ToString());
		GenQueue().Reset();
		return;
	}
	// (what each kind costs in drawn geometry and look blocks: -wrscenerycost logs it, for the memory budget)
	if (FParse::Param(FCommandLine::Get(), TEXT("wrscenerycost")))
	{
		UE_LOG(LogWildreach, Log, TEXT("SCENERY COST graveyard %s %s: %d mesh verts, %d blocks"), *K.ToString(), *SiteId.ToString(), B.M.Verts.Num() + B.MB.Verts.Num(), B.Day.Num() + B.Night.Num());
	}
	B.Finish(FLinearColor(0.32f, 0.3f, 0.27f));
	// The generated shapes the build asked for (the vault's ribs, the giant's bones, roots, gables): after the blocks.
	if (GetNetMode() != NM_DedicatedServer) GenFlush(this);
	else GenQueue().Reset();
	if (Cull > 0.f && GetNetMode() != NM_DedicatedServer)
	{
		for (UActorComponent* Cmp : GetComponents())
		{
			if (UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(Cmp)) I->SetCullDistances(0, int32(Cull));
		}
	}
	// A state part (the chapel crypt's slab, the seventh door) shows as the Graveyard's state is now.
	if (!StateFlag.IsNone()) ApplyState(false);
}
