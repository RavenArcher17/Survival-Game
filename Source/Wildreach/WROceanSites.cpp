// The Ocean's hand-made sites and kit POIs (cooks/biome-ocean.md 2.4 tables; cooks/build-biome-ocean.md 2.2), each built
// to tell its part of the coast's story with no words (cook 2.20), on the forest's FBuild.
#include "WROceanSceneryParts.h"
#include "WROceanLandParts.h"
#include "Wildreach.h"
#include "WRTide.h"
#include "WRTuning.h"

namespace WROceanParts
{
	namespace
	{
		float Gz(FBuild& B, float X, float Y) { return B.G(X, Y, 0.f); }
		/** A row of rakes leaning on a frame (the salt pans, the kelp pits). */
		void Rakes(FBuild& B, const FVector& At, float Yaw, int32 N)
		{
			const FRotator R(0.f, Yaw, 0.f);
			B.K.Rod(OcDrift(0.8f), At + R.RotateVector(FVector(0, -N * 25.f, 110.f)), At + R.RotateVector(FVector(0, N * 25.f, 110.f)), 6.f);
			for (int32 k = 0; k < N; ++k)
			{
				const FVector Foot = At + R.RotateVector(FVector(70.f, -N * 25.f + 25.f + k * 50.f, 0.f));
				const FVector Top = At + R.RotateVector(FVector(0.f, -N * 25.f + 25.f + k * 50.f, 120.f));
				B.K.Rod(OcDrift(0.9f), Foot, Top, 4.f);
				B.K.Add(OcTimber(0.6f), FVector(10.f, 50.f, 12.f), Foot + FVector(0, 0, 6.f), R + FRotator(0.f, 90.f, 0.f));
			}
		}
		/** A harpoon rack (a frame of two posts and two rails, harpoons standing in it, points one way). */
		void HarpoonRack(FBuild& B, const FVector& At, float Yaw, float PointYaw, int32 N, bool bRust)
		{
			const FRotator R(0.f, Yaw, 0.f);
			for (int32 s = -1; s <= 1; s += 2) B.K.Rod(OcTimber(0.6f), At + R.RotateVector(FVector(0, s * N * 20.f, 0)), At + R.RotateVector(FVector(0, s * N * 20.f, 200.f)), 9.f);
			B.K.Rod(OcTimber(0.6f), At + R.RotateVector(FVector(0, -N * 20.f, 60.f)), At + R.RotateVector(FVector(0, N * 20.f, 60.f)), 6.f);
			B.K.Rod(OcTimber(0.6f), At + R.RotateVector(FVector(0, -N * 20.f, 170.f)), At + R.RotateVector(FVector(0, N * 20.f, 170.f)), 6.f);
			const FVector Lean = FRotator(-70.f, PointYaw, 0.f).Vector();
			for (int32 k = 0; k < N; ++k) OcHarpoon(B, At + R.RotateVector(FVector(-30.f, -N * 20.f + 20.f + k * 40.f, 0.f)), Lean, 240.f, bRust);
		}
	}

	// ------------------------------------------------------------------------------------------------ the land places
	// (slice 10 look pass: the Old Island's box kit gave way to made shapes, WROceanLandParts.h / ocean_land_meshes.py)
	namespace
	{
		FVector OlAt(FBuild& B, float X, float Y, float Lift = 0.f) { return FVector(X, Y, B.G(X, Y, 0.f) + Lift); }
		/** A flat made piece HalfLen either side of Centre along Yaw: its plane fitted through nine samples of the ground
		 *  along it and lifted till no sample stands over it (fitted to its two ends, a long flat piece over a bump in the
		 *  ground was buried in its middle); its Z at Centre. */
		FRotator OlSlopeFit(FBuild& B, const FVector& Centre, float Yaw, float HalfLen, float& OutZ, float MaxPitch = 12.f)
		{
			const FVector D = FRotator(0.f, Yaw, 0.f).Vector();
			float Su = 0.f, Sz = 0.f, Suu = 0.f, Suz = 0.f;
			float Us[9], Zs[9];
			for (int32 i = 0; i < 9; ++i)
			{
				Us[i] = HalfLen * (i / 4.f - 1.f);
				Zs[i] = B.G(Centre.X + D.X * Us[i], Centre.Y + D.Y * Us[i], Centre.Z);
				Su += Us[i]; Sz += Zs[i]; Suu += Us[i] * Us[i]; Suz += Us[i] * Zs[i];
			}
			float Slope = (9.f * Suz - Su * Sz) / FMath::Max(1.f, 9.f * Suu - Su * Su);
			Slope = FMath::Clamp(Slope, -FMath::Tan(FMath::DegreesToRadians(MaxPitch)), FMath::Tan(FMath::DegreesToRadians(MaxPitch)));
			float Z0 = Sz / 9.f, Lift = -1.0e9f;
			for (int32 i = 0; i < 9; ++i) Lift = FMath::Max(Lift, Zs[i] - (Z0 + Slope * Us[i]));
			OutZ = Z0 + Lift;
			return FRotator(FMath::RadiansToDegrees(FMath::Atan(Slope)), Yaw, 0.f);
		}
		/** The bearing (local yaw) of the lowest ground near a point: of 16 bearings, the one whose ground at Reach / 2 and
		 *  Reach is lowest (the near water, not the deep sea along an inlet). */
		float OlLowYaw(FBuild& B, const FVector& At, float Reach)
		{
			float Best = 0.f, BestG = 1.0e9f;
			for (int32 k = 0; k < 16; ++k)
			{
				const FVector Dir = FRotator(0.f, k * 22.5f, 0.f).Vector();
				const float Gs = B.G(At.X + Dir.X * Reach * 0.5f, At.Y + Dir.Y * Reach * 0.5f, -1.0e5f) + B.G(At.X + Dir.X * Reach, At.Y + Dir.Y * Reach, -1.0e5f);
				if (Gs < BestG) { BestG = Gs; Best = k * 22.5f; }
			}
			return Best;
		}
		/** A spot of the file by id, local (false if it isn't there). */
		bool OlSpot(FOcCtx& C, FName Id, FVector& Out)
		{
			for (const FWROceanData::FSpot& S : C.D.Spots) if (S.Id == Id) { Out = C.L(S.At); return true; }
			return false;
		}
		/** A driftwood post (a bent, tapering limb) from Foot up H, leaning toward Lean. */
		void OlPost(FBuild& B, const FVector& Foot, float H, const FVector& Lean, float R, int32 Seed)
		{
			const FLinearColor Dw = FMath::Lerp(OcSRGB(0xA8, 0xA3, 0x9A), OcSRGB(0x8A, 0x7E, 0x6C), FMath::Frac(Seed * 0.37f)) * 0.78f;
			const FVector Mid = Foot + FVector(0, 0, H * 0.5f) + Lean * (H * 0.04f) + FVector(FMath::Sin(Seed * 1.7f), FMath::Cos(Seed * 2.3f), 0.f) * (R * 0.6f);
			B.Root({ Foot - FVector(0, 0, 30.f), Mid, Foot + FVector(0, 0, H) + Lean * (H * 0.1f) }, R, R * 0.7f, Dw, 7);
		}
		/** A whale's jawbone arch: two jaws on cairns, Half apart either side of At across Yaw (the way through), scaled. */
		void OlJawArch(FOcCtx& C, const FVector& At, float Yaw, float Scale, bool bCairns)
		{
			const FRotator R(0.f, Yaw, 0.f);
			const float Half = 262.f * Scale;
			for (int32 s = -1; s <= 1; s += 2)
			{
				const FVector F = At + R.RotateVector(FVector(0.f, s * Half, 0.f));
				const FVector Foot(F.X, F.Y, C.B.G(F.X, F.Y, At.Z));
				OlGen(C, TEXT("SM_OceanLandJaw_A"), Foot - FVector(0, 0, 20.f * Scale), FRotator(0.f, Yaw - s * 90.f, 0.f), FVector(Scale), true);
				if (bCairns) OlGen(C, TEXT("SM_OceanLandCairn_A"), Foot, FRotator(0.f, Yaw + s * 40.f, 0.f), FVector(Scale * 1.05f, Scale * 1.05f, Scale), true);
			}
			// the tips lashed where they meet, a shell chime hung under them
			const FVector Tip = At + FVector(0, 0, 880.f * Scale + C.B.G(At.X, At.Y, At.Z) - At.Z - 20.f * Scale);
			C.B.K.Add(OcNet(), FVector(26.f, 26.f, 30.f) * Scale, Tip, R, EWRLookMesh::Cylinder);
			for (int32 k = 0; k < 7; ++k)
			{
				const FVector H = Tip + R.RotateVector(FVector((k % 2) * 12.f - 6.f, (k - 3) * 9.f, -12.f)) * Scale;
				const float Len = (50.f + 35.f * FMath::Frac(k * 0.618f)) * Scale;
				C.B.K.Rod(OcNet(), H, H - FVector(0, 0, Len), 1.2f);
				C.B.K.Add(k % 3 ? OcShell() : OcShellPink(), FVector(14.f, 11.f, 4.f) * Scale, H - FVector(0, 0, Len + 4.f), FRotator(70.f, k * 50.f, 0.f), EWRLookMesh::Cone);
			}
		}
		/** A sailcloth stall: four posts, a draped awning, a counter of planks and its wares. */
		void OlStall(FBuild& B, const FVector& At, float Yaw, int32 Seed, const FSurf& Cloth)
		{
			const FRotator R(0.f, Yaw, 0.f);
			const FLinearColor Post = OcSRGB(0xA8, 0xA3, 0x9A) * 0.78f;
			for (int32 p = 0; p < 4; ++p)
			{
				const FVector F = At + R.RotateVector(FVector((p % 2) * 170.f - 85.f, (p / 2) * 220.f - 110.f, 0.f));
				B.Limb(F - FVector(0, 0, 20.f), F + FVector(0, 0, p % 2 ? 215.f : 240.f), 5.f, 4.f, Post, 6);
			}
			B.K.Add(Cloth, FVector(220.f, 270.f, 60.f), At + FVector(0, 0, 232.f), R + FRotator(-6.f, 0.f, 0.f), EWRLookMesh::Awning);
			B.K.Add(OcTimber(0.75f), FVector(70.f, 230.f, 6.f), At + R.RotateVector(FVector(60.f, 0.f, 92.f)), R);
			B.K.Add(OcTimber(0.55f), FVector(60.f, 220.f, 86.f), At + R.RotateVector(FVector(60.f, 0.f, 46.f)), R);
			const int32 Ware = Seed % 4;
			for (int32 w = 0; w < 4; ++w)
			{
				const FVector Wp = At + R.RotateVector(FVector(60.f, -80.f + w * 53.f, 95.f));
				if (Ware == 0) OlJar(B, Wp, 30.f + 8.f * (w % 2), w % 3, OcSRGB(0xA8, 0x6A, 0x46) * 0.5f);
				else if (Ware == 1) { for (int32 f = 0; f < 3; ++f) B.K.Add(FSurf::Steel(OcSRGB(0x9A, 0x96, 0x88) * 0.5f, 0.5f), FVector(36.f, 10.f, 6.f), Wp + FVector(0, f * 8.f - 8.f, 3.f + f * 2.f), R + FRotator(0.f, 10.f * f, 0.f), EWRLookMesh::Sphere); }
				else if (Ware == 2) B.M.Lathe(Wp, FVector::UpVector, 18.f, { FVector(0.f, 18.f, 18.f), FVector(0.7f, 20.f, 20.f), FVector(1.f, 21.f, 21.f) }, 10, OcSRGB(0x8A, 0x6E, 0x48) * 0.45f, 0.95f);
				else B.K.Add(FSurf::Cloth(FMath::Lerp(OcSRGB(0x3E, 0x7C, 0x78), OcSRGB(0xB8, 0x70, 0x40), w / 3.f) * 0.5f), FVector(40.f, 34.f, 14.f), Wp + FVector(0, 0, 7.f), R);
			}
		}
	}

	bool LandSite(FOcCtx& C)
	{
		FBuild& B = C.B;
		const FName K = C.A->Kind;
		const float G = Gz(B, 0, 0);
		if (K == TEXT("tsunami_line"))
		{
			// Below the line (cook 2.20 #6): wave-scoured floors and wall stubs, their stones strewn inland, and a boat
			// dropped in a terrace by the sea; the whole houses stand above it (the Upper Town).
			const float Ys = OcSeaYaw(B, FVector::ZeroVector, 5000.f);
			const FRotator Rs(0.f, Ys, 0.f);
			static const EOlHouse Kinds[5] = { EOlHouse::FloorA, EOlHouse::FloorC, EOlHouse::FloorB, EOlHouse::FloorA, EOlHouse::RuinB };
			for (int32 h = 0; h < 5; ++h)
			{
				const FVector P = Rs.RotateVector(FVector((h % 2) * 700.f - 500.f - (h == 4 ? 900.f : 0.f), (h - 2) * 1000.f + 150.f * B.Rand(h), 0.f));
				FOlHouseOpts O; O.bTerrace = false; O.bYard = h % 2 == 0; O.bDressing = false; O.MaxDrop = 60.f;
				OlHouse(C, P, Ys + 12.f * (B.Rand(h + 5) - 0.5f), Kinds[h], 61 + h, O);
			}
			const FVector Bp = Rs.RotateVector(FVector(400.f, 1700.f, 0.f));
			OlBoat(B, FVector(Bp.X, Bp.Y, Gz(B, Bp.X, Bp.Y) - 35.f), FRotator(-4.f, Ys + 70.f, 28.f), 900.f, 1.f, 0.55f, 7, OcTimber(0.6f));
			return true;
		}
		if (K == TEXT("upper_town") || K == TEXT("village"))
		{
			const bool bVillage = K == TEXT("village");
			const float Ys = OcSeaYaw(B, FVector::ZeroVector, 6000.f);
			const FRotator Rs(0.f, Ys, 0.f);
			if (!bVillage)
			{
				// Terraced stone houses above the line in three rows along the slope, every door to the sea, each with its
				// lookout forecourt; a ruin among them; nets on racks, salt jars; a meal still set on a table outside one
				// door (the abandoned town).
				static const EOlHouse Kinds[9] = { EOlHouse::A, EOlHouse::D, EOlHouse::C, EOlHouse::B, EOlHouse::A, EOlHouse::RuinA, EOlHouse::C, EOlHouse::B, EOlHouse::A };
				for (int32 h = 0; h < 9; ++h)
				{
					const int32 Row = h / 3, Col = h % 3;
					const FVector P = Rs.RotateVector(FVector(-Row * 1450.f + 160.f * (B.Rand(h) - 0.5f) + (Col == 1 ? 180.f : 0.f), (Col - 1) * 1250.f + (Row % 2) * 300.f + 120.f * (B.Rand(h + 9) - 0.5f), 0.f));
					FOlHouseOpts O; O.bYard = Row > 0 || Col != 1;
					const float Fz = OlHouse(C, P, Ys + 14.f * (B.Rand(h + 3) - 0.5f), Kinds[h], 11 + h * 7, O);
					if (h == 4)
					{
						// the meal on a trestle table on the middle house's forecourt
						const FRotator Rh(0.f, Ys, 0.f);
						const FVector Tb = FVector(P.X, P.Y, Fz) + Rh.RotateVector(FVector(OlHouseSize(EOlHouse::A).X * 0.5f + 150.f, -170.f, 0.f));
						B.K.Add(OcTimber(0.7f), FVector(80.f, 180.f, 7.f), Tb + FVector(0, 0, 76.f), Rh);
						for (int32 s = -1; s <= 1; s += 2) { B.K.Rod(OcTimber(0.55f), Tb + Rh.RotateVector(FVector(-30.f, s * 70.f, 0.f)), Tb + Rh.RotateVector(FVector(30.f, s * 70.f, 74.f)), 6.f, true); B.K.Rod(OcTimber(0.55f), Tb + Rh.RotateVector(FVector(30.f, s * 70.f, 0.f)), Tb + Rh.RotateVector(FVector(-30.f, s * 70.f, 74.f)), 6.f, true); }
						for (int32 b = 0; b < 3; ++b)
						{
							const FVector Bw = Tb + Rh.RotateVector(FVector(-15.f + 15.f * (b % 2), -55.f + b * 55.f, 80.f));
							B.M.Lathe(Bw, FVector::UpVector, 7.f, { FVector(0.f, 6.f, 6.f), FVector(0.5f, 11.f, 11.f), FVector(1.f, 13.f, 13.f) }, 10, OcSRGB(0x9A, 0x60, 0x40) * 0.5f, 0.8f);
							B.K.Add(OcBone(), FVector(16.f, 3.f, 2.f), Bw + FVector(0, 0, 6.f), Rh + FRotator(0.f, 30.f * b, 0.f));
						}
						OlJar(B, Tb + Rh.RotateVector(FVector(15.f, 60.f, 80.f)), 30.f, 2, OcSRGB(0xA8, 0x6A, 0x46) * 0.5f);
						B.K.Add(OcTimber(0.6f), FVector(30.f, 120.f, 5.f), Tb + Rh.RotateVector(FVector(-70.f, 0.f, 44.f)), Rh);   // the bench
						B.Box(Tb + FVector(0, 0, 40.f), FVector(45.f, 92.f, 40.f), Rh);
					}
				}
				return true;
			}
			// Saltkin Steps: the newcomers' village above the line: the old houses lived in again and re-roofed with
			// sailcloth round a market square (stalls under awnings), a well head, a fish-drying rack.
			static const EOlHouse VKinds[7] = { EOlHouse::A, EOlHouse::C, EOlHouse::B, EOlHouse::RuinB, EOlHouse::A, EOlHouse::C, EOlHouse::D };
			for (int32 h = 0; h < 7; ++h)
			{
				const float A = -150.f + h * 50.f + 10.f * (B.Rand(h) - 0.5f);
				const FVector Dir = FRotator(0.f, Ys + A, 0.f).Vector();
				const FVector P = Dir * (1500.f + 250.f * B.Rand(h + 2));
				FOlHouseOpts O; O.bSail = h % 2 == 0 || h == 5; O.bLived = VKinds[h] != EOlHouse::RuinB; O.bTerrace = h % 3 != 1; O.bYard = true;
				// (their doors face the square's middle)
				OlHouse(C, P, Ys + A + 180.f, VKinds[h], 101 + h * 13, O);
			}
			OlGen(C, TEXT("SM_OceanLandWell_A"), OlAt(B, 0.f, 0.f, -4.f), FRotator(0.f, 20.f, 0.f), FVector(1.f), true);
			{
				// the well's windlass: two posts, the roller, a bucket on its rope
				const FRotator Rw(0.f, 20.f, 0.f);
				for (int32 s = -1; s <= 1; s += 2) B.K.Rod(OcTimber(0.6f), OlAt(B, 0.f, 0.f) + Rw.RotateVector(FVector(0, s * 85.f, 0.f)), OlAt(B, 0.f, 0.f) + Rw.RotateVector(FVector(0, s * 85.f, 200.f)), 10.f, true);
				B.K.Rod(OcTimber(0.75f), OlAt(B, 0.f, 0.f, 175.f) + Rw.RotateVector(FVector(0, -95.f, 0)), OlAt(B, 0.f, 0.f, 175.f) + Rw.RotateVector(FVector(0, 95.f, 0)), 14.f);
				B.K.Rod(OcNet(), OlAt(B, 0.f, 0.f, 170.f), OlAt(B, 0.f, 0.f, 100.f), 1.5f);
				B.M.Lathe(OlAt(B, 0.f, 0.f, 72.f), FVector::UpVector, 26.f, { FVector(0.f, 13.f, 13.f), FVector(1.f, 16.f, 16.f) }, 10, OcSRGB(0x6E, 0x54, 0x3A) * 0.45f, 0.8f);
			}
			// the market: stalls in a ring round the well, sailcloths and dyed awnings
			static const FLinearColor Awn[] = { OcSRGB(0xD8, 0xCC, 0xAE), OcSRGB(0x3E, 0x8C, 0x86), OcSRGB(0xB8, 0x60, 0x3A), OcSRGB(0xD8, 0xCC, 0xAE), OcSRGB(0x5A, 0x6A, 0x9A), OcSRGB(0xC8, 0xA0, 0x50) };
			for (int32 s = 0; s < 8; ++s)
			{
				const float A = Ys + 20.f + s * 45.f + 8.f * (B.Rand(s + 20) - 0.5f);
				const FVector P = FRotator(0.f, A, 0.f).Vector() * (620.f + 60.f * B.Rand(s + 21));
				OlStall(B, OlAt(B, P.X, P.Y), A + 180.f, s, FSurf::Cloth(Awn[s % UE_ARRAY_COUNT(Awn)] * 0.52f));
			}
			const FVector Rk = Rs.RotateVector(FVector(-400.f, 1150.f, 0.f));
			OlDryRack(B, OlAt(B, Rk.X, Rk.Y), Ys, 660.f, 0, 3);
			const FVector Nr = Rs.RotateVector(FVector(500.f, -1100.f, 0.f));
			OlNetRack(B, OlAt(B, Nr.X, Nr.Y), Ys + 90.f, 360.f, 5);
			B.Box(OlAt(B, 0.f, 0.f, 40.f), FVector(80.f, 80.f, 40.f));
			return true;
		}
		if (K == TEXT("salt_pans"))
		{
			// The terraced evaporation pans stepping down the lower benches (forty, in terraces of five), stone-kerbed,
			// white crust and brine, a sluice gap in each kerb; heaps of raked salt; the rakers' shed and its rakes.
			const float Ys = OcSeaYaw(B, FVector::ZeroVector, 6000.f);
			const FRotator Rs(0.f, Ys, 0.f);
			// (the terraces follow the slope's contour unevenly, in two blocks either side of the rakers' walk: each terrace its
			// own length, set along and turned a little, the lower ones stepping out to seaward of the upper)
			for (int32 Side = -1; Side <= 1; Side += 2)
			{
				float Back = 1500.f + 120.f * B.Rand(Side + 40);
				for (int32 t = 0; t < 8; ++t)
				{
					const int32 Sd = t * 2 + (Side > 0);
					if (Sd == 11) { Back -= 470.f; continue; }      // (a gap: the heaps stand there)
					const float Ly0 = 0.36f + 0.16f * B.Rand(Sd + 21);
					const float Ly = Ly0;
					const float Yo = Side * (230.f + 1000.f * Ly0 + 120.f * B.Rand(Sd + 22)) + 60.f * FMath::Sin(t * 0.9f + Side);
					const float Yaw = Ys + 12.f * (B.Rand(Sd + 23) - 0.5f);
					const FVector P = Rs.RotateVector(FVector(Back + 60.f * (B.Rand(Sd + 25) - 0.5f), Yo, 0.f));
					Back -= 430.f + 110.f * B.Rand(Sd + 24);
					const float Z = OlFloor(B, FVector(P.X, P.Y, 0.f), Yaw, 200.f, 1000.f * Ly, 120.f);
					OlGen(C, Sd % 3 ? TEXT("SM_OceanLandSaltPans_B") : TEXT("SM_OceanLandSaltPans_A"), FVector(P.X, P.Y, Z), FRotator(0.f, Yaw, 0.f), FVector(1.f, Ly, 1.f), true);
					if (Sd % 3 == 1)
					{
						const FVector Sb = FVector(P.X, P.Y, Z) + FRotator(0.f, Yaw, 0.f).RotateVector(FVector(130.f, 1000.f * Ly - 120.f, 14.f));
						B.K.Add(OcTimber(0.65f), FVector(6.f, 46.f, 26.f), Sb, FRotator(0.f, Yaw, 8.f));
					}
				}
			}
			// the rakers' walk between the blocks: a brine channel down its middle letting the brine down terrace to terrace,
			// a low wall of set stones along each block's edge
			for (int32 k = 0; k < 9; ++k)
			{
				const FVector Cp = Rs.RotateVector(FVector(1500.f - 200.f - k * 400.f, 0.f, 0.f));
				OlGen(C, TEXT("SM_OceanLandChannel_A"), OlAt(B, Cp.X, Cp.Y, -2.f), FRotator(0.f, Ys + 90.f + 3.f * (B.Rand(k + 70) - 0.5f), 0.f), FVector(1.f, 1.02f, 1.f), true);
			}
			for (int32 Side = -1; Side <= 1; Side += 2)
			{
				const FVector A0 = Rs.RotateVector(FVector(1650.f, Side * 150.f, 0.f)), A1 = Rs.RotateVector(FVector(-2000.f, Side * 150.f, 0.f));
				OlDryWall(C, A0, A1, 0.42f);
			}
			for (int32 h = 0; h < 4; ++h)
			{
				const FVector P = Rs.RotateVector(FVector(1500.f - (h == 3 ? 5 : h) * 480.f - 200.f, h == 3 ? 560.f : 110.f * (B.Rand(h + 11) - 0.5f), 0.f));
				OlGen(C, TEXT("SM_OceanLandSaltHeap_A"), OlAt(B, P.X, P.Y, -6.f), FRotator(0.f, h * 70.f, 0.f), FVector(0.8f + 0.5f * B.Rand(h + 12), 0.8f + 0.5f * B.Rand(h + 13), 0.7f + 0.5f * B.Rand(h + 14)), true);
			}
			const FVector Sh = Rs.RotateVector(FVector(-1700.f, 1500.f, 0.f));
			FOlHouseOpts O; O.bTerrace = false; O.bYard = false; O.bDressing = false;
			OlHouse(C, Sh, Ys - 90.f, EOlHouse::C, 151, O);
			const FVector Rk0 = Rs.RotateVector(FVector(-1700.f, 900.f, 0.f)), Rk1 = Rs.RotateVector(FVector(-1150.f, 1650.f, 0.f));
			Rakes(B, OlAt(B, Rk0.X, Rk0.Y), Ys, 8);
			Rakes(B, OlAt(B, Rk1.X, Rk1.Y), Ys + 90.f, 6);
			return true;
		}
		if (K == TEXT("harpooners_hall"))
		{
			// A Saltkin longhouse (24 x 9 m): buttressed walls, a great slab roof with a smoke louvre, its door in the east
			// gable under a whale's jaws, harpoon racks either side of it; inside, the wall of racks with every point turned
			// to the Pound, the beams carved with the whale-serpent frieze, the tally scratches by the door.
			const float L = 2400.f, W = 900.f, H = 330.f, T = 75.f;
			const float Fz = OlHouse(C, FVector::ZeroVector, -90.f, EOlHouse::Hall, 83, FOlHouseOpts());
			const FVector Pound = C.L(C.D.PoundAt());
			const float PointYaw = (Pound - FVector(0, 0, Fz)).Rotation().Yaw;
			for (int32 bm = 0; bm < 9; ++bm)
			{
				const float X = -L * 0.5f + 150.f + bm * 260.f;
				B.K.Add(OcTimber(0.5f), FVector(34.f, W - T * 2.f, 34.f), FVector(X, 0, Fz + H - 20.f));
				for (int32 c = 0; c < 4; ++c) B.K.Ring(OcTimber(0.35f), FVector(X + 18.f, -W * 0.33f + c * W * 0.22f, Fz + H - 30.f), 22.f, 6.f, 4.f, 5, 180.f, 360.f, 0.5f);
			}
			for (int32 r = 0; r < 4; ++r) HarpoonRack(B, FVector(-L * 0.5f + 330.f + r * 520.f, -W * 0.5f + T + 50.f, Fz), 0.f, PointYaw, 8, r % 2 == 1);
			// the door end: the jaws over it, racks either side, a trypot and whale vertebrae for seats
			OlJawArch(C, FVector(L * 0.5f + 160.f, 0.f, Fz), 0.f, 0.62f, false);
			for (int32 s = -1; s <= 1; s += 2)
			{
				HarpoonRack(B, FVector(L * 0.5f + 90.f, s * 300.f, Gz(B, L * 0.5f + 90.f, s * 300.f)), 0.f, 0.f, 5, s > 0);
				OlGen(C, TEXT("SM_OceanLandVertebra_A"), OlAt(B, L * 0.5f + 420.f, s * 380.f, -10.f), FRotator(0.f, 30.f * s, 0.f), FVector(0.7f), true);
			}
			B.M.Lathe(OlAt(B, L * 0.5f + 500.f, -150.f, -6.f), FVector::UpVector, 85.f, { FVector(0.f, 30.f, 30.f), FVector(0.4f, 62.f, 62.f), FVector(0.85f, 66.f, 66.f), FVector(1.f, 70.f, 70.f) }, 14, OcSRGB(0x2E, 0x2A, 0x26) * 0.55f, 0.7f);
			for (int32 t = 0; t < 30; ++t) B.K.Add(FSurf::Stone(OcSRGB(0x5A, 0x4A, 0x3A) * 0.5f, 0.9f), FVector(2.f, 3.f, 20.f), FVector(L * 0.5f - T - 4.f, W * 0.5f - T - 80.f - (t % 10) * 8.f, Fz + 120.f + (t / 10) * 26.f), FRotator(0.f, 0.f, (t % 5 == 4) ? 60.f : 0.f));
			return true;
		}
		if (K == TEXT("sunwatch_mirrors"))
		{
			// A Sunwatch war camp at Saltgate's east mouth: their paved way laid toward the Pound, three bronze signal mirrors
			// on carved stands along it all turned on the Pound and tipped to the sun (the clue: the sun people fought the
			// beast with sunlight), two more thrown down; sun-disc standards; a burnt tent.
			const FVector Pound = C.L(C.D.PoundAt());
			static const FName Ids[3] = { TEXT("mirror_tripod_a"), TEXT("mirror_tripod_b"), TEXT("mirror_tripod_c") };
			FVector Mid = FVector::ZeroVector;
			TArray<FVector> Stands;
			for (int32 m = 0; m < 3; ++m)
			{
				FVector P;
				if (!OlSpot(C, Ids[m], P)) P = FVector((m - 1) * 900.f, -600.f + (m % 2) * 400.f, 0.f);
				P.Z = Gz(B, P.X, P.Y);
				Stands.Add(P);
				Mid += P / 3.f;
			}
			const float WayYaw = (Pound - Mid).Rotation().Yaw;
			const FRotator Rw(0.f, WayYaw, 0.f);
			// the way: 4 m flags from behind the camp out toward the Pound, each length laid from joint to joint (each
			// joint at the highest ground across the way there) so they follow the ground with no steps between them
			float Jz[9];
			for (int32 j = 0; j < 9; ++j)
			{
				const float U = (j - 3.5f) * 400.f;
				float Hi = -1.0e9f;
				for (int32 a = -2; a <= 2; ++a) { const FVector Q = Mid + Rw.RotateVector(FVector(U, a * 80.f, 0.f)); Hi = FMath::Max(Hi, B.G(Q.X, Q.Y, Mid.Z)); }
				Jz[j] = Hi;
			}
			for (int32 j = 0; j < 8; ++j)
			{
				const FVector P = Mid + Rw.RotateVector(FVector((j - 3.f) * 400.f, 0.f, 0.f));
				const float Pitch = FMath::RadiansToDegrees(FMath::Atan2(Jz[j + 1] - Jz[j], 400.f));
				OlGen(C, TEXT("SM_OceanLandPath_A"), FVector(P.X, P.Y, (Jz[j] + Jz[j + 1]) * 0.5f - 3.f), FRotator(Pitch, WayYaw, 0.f), FVector(1.005f, 1.f, 1.f), true);
			}
			for (int32 m = 0; m < 3; ++m)
			{
				const FVector Base = Stands[m];
				const FVector Aim = (Pound - (Base + FVector(0, 0, 360.f)));
				const float Yaw = Aim.Rotation().Yaw;
				OlGen(C, TEXT("SM_OceanLandStand_A"), Base - FVector(0, 0, 8.f), FRotator(0.f, Yaw, 0.f), FVector(1.f), true);
				const FRotator Rm(22.f + 6.f * m, Yaw, 0.f);   // (tipped up to the sun)
				OlGenKit(C, TEXT("SM_OceanLandMirror_A"), Base + FVector(0, 0, 352.f), Rm, FVector(1.f), m == 1 ? OcVerdigris() : OcBronze(), true);
				OlGenKit(C, TEXT("SM_OceanLandMirrorFace_A"), Base + FVector(0, 0, 352.f), Rm, FVector(1.f), FSurf::Steel(OcSRGB(0xD8, 0xB0, 0x70) * 0.8f, 0.12f), false);
			}
			// the two thrown down, further along the way
			for (int32 f = 0; f < 2; ++f)
			{
				const FVector P = Mid + Rw.RotateVector(FVector(1050.f + f * 520.f, (f ? -1.f : 1.f) * 260.f, 0.f));
				const FVector Pg = OlAt(B, P.X, P.Y);
				OlGen(C, TEXT("SM_OceanLandStand_B"), Pg - FVector(0, 0, 6.f), FRotator(0.f, WayYaw + 40.f + f * 70.f, 0.f), FVector(1.f), true);
				const FVector Dp = Pg + Rw.RotateVector(FVector(160.f, (f ? 1.f : -1.f) * 180.f, 0.f));
				const FRotator Rd(-78.f + f * 10.f, WayYaw + 120.f * (f ? 1.f : -1.f), 8.f);
				OlGenKit(C, TEXT("SM_OceanLandMirror_A"), FVector(Dp.X, Dp.Y, Gz(B, Dp.X, Dp.Y) + 14.f), Rd, FVector(1.f), OcVerdigris(), true);
			}
			// sun-disc standards: one standing, its disc facing down the way; one thrown down, its pole across a rock and
			// its rayed disc lying tipped up to the sky
			for (int32 s = 0; s < 2; ++s)
			{
				const FVector Sp = Mid + Rw.RotateVector(FVector(-700.f + s * 300.f, (s ? 1.f : -1.f) * 520.f, 0.f));
				const FVector Foot = OlAt(B, Sp.X, Sp.Y);
				const FVector Fall = FRotator(0.f, WayYaw + 70.f, 0.f).Vector();
				const FVector Along = s ? (Fall * FMath::Cos(FMath::DegreesToRadians(14.f)) + FVector::UpVector * FMath::Sin(FMath::DegreesToRadians(14.f))) : FVector::UpVector;
				const FLinearColor Cedar = OcSRGB(0x9A, 0x58, 0x36) * 0.6f;
				B.Limb(Foot - Along * (s ? 0.f : 40.f) + FVector(0, 0, s ? 18.f : 0.f), Foot + Along * 440.f + FVector(0, 0, s ? 18.f : 0.f), 8.f, 6.f, Cedar, 7);
				const FVector Top = Foot + Along * 500.f + FVector(0, 0, s ? 18.f : 0.f);
				// (the disc's face is its mesh's +X: upright, down the way; fallen, mostly to the sky)
				const FVector Face = s ? (FVector::UpVector * 0.85f - FRotator(0.f, WayYaw + 160.f, 0.f).Vector() * 0.5f).GetSafeNormal() : FRotator(0.f, WayYaw, 0.f).Vector();
				OlGenKit(C, TEXT("SM_OceanLandSunDisc_A"), Top, FRotationMatrix::MakeFromXZ(Face, s ? Along : FVector::UpVector).Rotator(), FVector(1.1f), OcGold(), false);
				if (s) OcRockInst(C, 3, FVector(70.f, 60.f, 50.f), Foot + Fall * 180.f, FRotator(0.f, 30.f, 0.f), OcGranite() * 0.8f, false, 10.f);
				for (int32 r = 0; r < 3; ++r)
				{
					const FVector Rag = Foot + Along * (400.f - r * 25.f) + FRotator(0.f, WayYaw + r * 30.f, 0.f).Vector() * 10.f;
					B.K.Add(FSurf::Cloth((r % 2 ? OcSRGB(0xC8, 0x80, 0x30) : OcSRGB(0x8A, 0x2A, 0x1A)) * 0.5f), FVector(4.f, 18.f, s ? 20.f : 90.f), Rag - FVector(0, 0, s ? 0.f : 45.f), s ? FRotator(80.f, WayYaw + 70.f + r * 20.f, 0.f) : FRotator(0.f, WayYaw + r * 25.f, 8.f));
				}
			}
			// the burnt tent: its charred ridge frame, rags of canvas, a ring of stones round a cold fire
			const FVector Tn = Mid + Rw.RotateVector(FVector(-500.f, -900.f, 0.f));
			const FRotator Rt(0.f, WayYaw + 20.f, 0.f);
			const FLinearColor Char = OcSRGB(0x1A, 0x16, 0x12) * 0.6f;
			for (int32 e = -1; e <= 1; e += 2)
			{
				const FVector Ep = Tn + Rt.RotateVector(FVector(e * 220.f, 0, 0));
				const FVector Eg = OlAt(B, Ep.X, Ep.Y);
				for (int32 s = -1; s <= 1; s += 2) B.Limb(Eg + Rt.RotateVector(FVector(0, s * 160.f, -20.f)), Eg + FVector(0, 0, e > 0 ? 170.f : 210.f), 5.f, 4.f, Char, 6);
			}
			B.Limb(OlAt(B, Tn.X, Tn.Y, 210.f) + Rt.RotateVector(FVector(-220.f, 0, 0)), OlAt(B, Tn.X, Tn.Y, 150.f) + Rt.RotateVector(FVector(140.f, 0, 0)), 4.f, 3.f, Char, 6);
			for (int32 r = 0; r < 5; ++r)
			{
				const FVector Rg = Tn + Rt.RotateVector(FVector(-170.f + r * 75.f, (r % 2 ? 1.f : -1.f) * 70.f, 0.f));
				B.K.Add(FSurf::Cloth(FMath::Lerp(OcSRGB(0x2A, 0x24, 0x1E), OcSRGB(0xB8, 0xA8, 0x88), 0.25f * (r % 3)) * 0.5f), FVector(60.f, 3.f, 70.f + 30.f * B.Rand(r)), OlAt(B, Rg.X, Rg.Y, 130.f), Rt + FRotator(0.f, 0.f, (r % 2 ? 1.f : -1.f) * 48.f));
			}
			const FVector Fire = Tn + Rt.RotateVector(FVector(0, -340.f, 0));
			for (int32 s = 0; s < 9; ++s) OcRockInst(C, s, FVector(30.f, 26.f, 18.f), OlAt(B, Fire.X, Fire.Y) + FRotator(0.f, s * 40.f, 0.f).Vector() * 60.f, FRotator(0.f, s * 23.f, 0.f), OcGranite() * 0.7f, false, 6.f);
			B.K.Add(FSurf::Stone(OcSRGB(0x24, 0x22, 0x20) * 0.5f, 0.95f), FVector(100.f, 100.f, 4.f), OlAt(B, Fire.X, Fire.Y, 1.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			return true;
		}
		if (K == TEXT("tide_clock"))
		{
			// A Saltkin tide gauge: a 6 m limestone shaft in a stone basin the sea fills through a culvert, notched every
			// 10 cm (every 30 long) up its face, the King Tide's notch cut deep near its top with a wave over it, the
			// tide-hour dial under that; a cedar float in a slot down its face. The basin's water and the float ride the
			// real tide (Float), the basin brimming at high water and drained at low.
			const float Ys = OcSeaYaw(B, FVector::ZeroVector, 3000.f);
			const FRotator Rs(0.f, Ys, 0.f);
			const float Gb = OlFloor(B, FVector::ZeroVector, Ys, 430.f, 330.f, 80.f) - 20.f;
			OlGen(C, TEXT("SM_OceanLandBasin_A"), FVector(0, 0, Gb), Rs, FVector(1.f), true);
			OlGen(C, TEXT("SM_OceanLandGauge_A"), FVector(0, 0, Gb - 10.f), Rs, FVector(1.f), true);
			const float Datum = Gb + 5.f;   // (the water at mean tide: the gauge's mean mark, ocean_land_meshes.py GAUGE_MEAN)
			if (C.A->GetNetMode() != NM_DedicatedServer)
			{
				USceneComponent* F = NewObject<USceneComponent>(C.A);
				F->SetupAttachment(C.A->GetRootComponent());
				F->SetRelativeLocation(FVector(0, 0, Datum));
				F->RegisterComponent();
				TArray<FWRLookBlock> Fl;
				FKit FK(FTransform::Identity, Fl);
				FK.Add(FSurf::Glaze(OcSRGB(0x2E, 0x5A, 0x56) * 0.4f, 0.04f), FVector(780.f, 580.f, 3.f), FVector(0, 0, 0), Rs, EWRLookMesh::Cylinder);
				const FVector Slot = Rs.RotateVector(FVector(28.f, 0, 0));
				FK.Add(OcCedar(), FVector(14.f, 18.f, 30.f), Slot + FVector(0, 0, 6.f), Rs);
				FK.Add(OcCedar(), FVector(5.f, 5.f, 44.f), Slot + FVector(0, 0, 40.f), Rs);
				FK.Add(FSurf::Cloth(OcSRGB(0xD8, 0x50, 0x2A) * 0.6f), FVector(3.f, 14.f, 10.f), Slot + Rs.RotateVector(FVector(0, 8.f, 56.f)), Rs);
				FWRBuildLook::Spawn(C.A, F, Fl, FLinearColor::Black, false);
				C.A->Float = F;
				C.A->FloatBaseZ = Datum;
			}
			return true;
		}
		if (K == TEXT("turtle_beach"))
		{
			// A gentle beach scored with flipper tracks up from the sea; the Saltkin's egg pits each fenced with driftwood
			// posts on a rope, every third post carved with a turtle; Spinecrab burrows round the pits.
			const float Ys = OcSeaYaw(B, FVector::ZeroVector, 4000.f);
			const FRotator Rs(0.f, Ys, 0.f);
			for (int32 p = 0; p < 4; ++p)
			{
				const FVector Pc = Rs.RotateVector(FVector(-300.f - (p % 2) * 520.f, -1050.f + p * 700.f, 0.f));
				const FVector Pg = OlAt(B, Pc.X, Pc.Y);
				OlGen(C, TEXT("SM_OceanLandNest_A"), Pg - FVector(0, 0, 6.f), FRotator(0.f, p * 50.f, 0.f), FVector(1.f + 0.2f * B.Rand(p)), false);
				const int32 Np = 9;
				TArray<FVector> Tops;
				for (int32 f = 0; f < Np; ++f)
				{
					const float A = f * 360.f / Np + 10.f * B.Rand(f + p * 9);
					const FVector Fp = Pg + FRotator(0.f, A, 0.f).Vector() * (215.f + 20.f * B.Rand(f));
					const FVector Fg(Fp.X, Fp.Y, Gz(B, Fp.X, Fp.Y));
					const float H = 95.f + (f % 3 == 0 ? 35.f : 0.f) + 12.f * B.Rand(f + 30);
					OlPost(B, Fg, H, FRotator(0.f, A, 0.f).Vector() * 0.3f, 6.5f, p * 20 + f);
					Tops.Add(Fg + FVector(0, 0, H - 12.f));
					if (f % 3 == 0) OlGenKit(C, TEXT("SM_OceanLandTurtle_A"), Fg + FVector(0, 0, H + 4.f), FRotator(0.f, A + 180.f, 0.f), FVector(1.2f), FSurf::Wood(OcSRGB(0xB0, 0x8A, 0x5A) * 0.5f), false);
				}
				for (int32 f = 0; f < Np; ++f) B.Line(Tops[f], Tops[(f + 1) % Np], 1.3f, 14.f, OcSRGB(0x8C, 0x7A, 0x5A) * 0.45f, 5);
				// its track up from the sea, and a crab's burrow or two by it
				const FVector Tstart = Pg + Rs.RotateVector(FVector(1150.f + 300.f * B.Rand(p + 40), 120.f * (B.Rand(p + 41) - 0.5f), 0.f));
				float Z = 0.f;
				const float TrYaw = Ys + 180.f + 8.f * (B.Rand(p + 42) - 0.5f);
				const FVector Tc = Tstart + FRotator(0.f, TrYaw, 0.f).Vector() * 500.f;
				const FRotator Rt = OlSlopeFit(B, Tc, TrYaw, 500.f, Z);
				OlGen(C, TEXT("SM_OceanLandTrack_A"), FVector(Tc.X, Tc.Y, Z - 1.5f) - Rt.Vector() * 500.f, Rt, FVector(1.f), false);
				for (int32 h = 0; h < 2; ++h)
				{
					const FVector Hp = Pg + FRotator(0.f, p * 70.f + h * 150.f, 0.f).Vector() * 340.f;
					const FVector Hg = OlAt(B, Hp.X, Hp.Y);
					B.K.Add(FSurf::Stone(FLinearColor(0.02f, 0.02f, 0.018f), 0.9f), FVector(22.f, 22.f, 4.f), Hg + FVector(0, 0, 1.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
					B.Ball(Hg + FRotator(0.f, p * 70.f + h * 150.f, 0.f).Vector() * 26.f, 18.f, OcSRGB(0xC8, 0xB8, 0x94) * 0.5f, 0.95f, 0.35f, 8, 4);
				}
			}
			// (round 2: something that reads from 50 m) the Saltkin's turtle post where the beach is entered: a 5 m
			// driftwood trunk carved with three turtles climbing it, a great carved turtle on its top; and an old Driftback's
			// shell left on the sand between the pits, bleached, half sunk
			const FVector Mk = Rs.RotateVector(FVector(-1300.f, 0.f, 0.f));
			const FVector Mg = OlAt(B, Mk.X, Mk.Y);
			OlPost(B, Mg, 470.f, FVector::ZeroVector, 22.f, 77);
			const FSurf Carved = FSurf::Wood(OcSRGB(0xB8, 0x92, 0x60) * 0.55f);
			for (int32 t = 0; t < 3; ++t)
			{
				const float A = Ys + t * 120.f + 30.f;
				OlGenKit(C, TEXT("SM_OceanLandTurtle_A"), Mg + FVector(0, 0, 130.f + t * 105.f) + FRotator(0.f, A, 0.f).Vector() * 20.f, FRotator(-70.f, A, 0.f), FVector(1.8f), Carved, false);
			}
			OlGenKit(C, TEXT("SM_OceanLandTurtle_A"), Mg + FVector(0, 0, 476.f), FRotator(0.f, Ys, 0.f), FVector(4.2f), Carved, false);
			B.Box(Mg + FVector(0, 0, 235.f), FVector(22.f, 22.f, 235.f));
			const FVector Sh = Rs.RotateVector(FVector(250.f, 420.f, 0.f));
			OlGen(C, TEXT("SM_OceanLandCarapace_A"), OlAt(B, Sh.X, Sh.Y, -8.f), FRotator(4.f, Ys + 35.f, -6.f), FVector(1.25f), true);
			return true;
		}
		if (K == TEXT("rip_beach"))
		{
			// The hazard teacher (cook 2.8, beat 3): at the tide line a tall driftwood post and two side posts strung with
			// white shells in two lines running sideways, parallel to the shore (swim that way out of a rip); white shells
			// laid in an arrow on the sand the same way; a newcomer's shoe at the post's foot.
			const float Ys = OcSeaYaw(B, FVector::ZeroVector, 4000.f);
			const FRotator Rs(0.f, Ys, 0.f);
			const FVector Along = Rs.RotateVector(FVector(0, 1, 0));
			const FVector Post = OlAt(B, 0.f, 0.f);
			OlPost(B, Post, 330.f, FVector::ZeroVector, 13.f, 3);
			B.K.Rod(OcDrift(0.85f), Post + FVector(0, 0, 300.f) - Along * 120.f, Post + FVector(0, 0, 300.f) + Along * 120.f, 9.f);
			for (int32 s = -1; s <= 1; s += 2)
			{
				const FVector Sp = Post + Along * (s * 420.f);
				OlPost(B, FVector(Sp.X, Sp.Y, Gz(B, Sp.X, Sp.Y)), 250.f, FVector::ZeroVector, 9.f, 4 + s);
			}
			for (int32 Ln = 0; Ln < 2; ++Ln)
			{
				const float Z = Ln == 0 ? 235.f : 165.f;
				const FVector A0 = Post - Along * 420.f + FVector(0, 0, Z), A1 = Post + Along * 420.f + FVector(0, 0, Z);
				B.Line(FVector(A0.X, A0.Y, Gz(B, A0.X, A0.Y) + Z), Post + FVector(0, 0, Z + 5.f), 1.4f, 10.f, OcSRGB(0x8C, 0x7A, 0x5A) * 0.45f, 8);
				B.Line(Post + FVector(0, 0, Z + 5.f), FVector(A1.X, A1.Y, Gz(B, A1.X, A1.Y) + Z), 1.4f, 10.f, OcSRGB(0x8C, 0x7A, 0x5A) * 0.45f, 8);
				for (int32 k = 0; k < 44; ++k)
				{
					const float T = (k + 0.5f) / 44.f;
					const FVector Pa = FMath::Lerp(FVector(A0.X, A0.Y, Gz(B, A0.X, A0.Y) + Z), FVector(A1.X, A1.Y, Gz(B, A1.X, A1.Y) + Z), T) - FVector(0, 0, 4.f * 10.f * (1.f - FMath::Square(2.f * FMath::Frac(T * 2.f) - 1.f)));
					B.K.Rod(OcNet(), Pa, Pa - FVector(0, 0, 12.f), 0.8f);
					B.K.Add((k + Ln) % 5 == 2 ? OcShellPink() : OcShell(), FVector(24.f, 20.f, 7.f), Pa - FVector(0, 0, 22.f), FRotator(0.f, Ys + 15.f * (B.Rand(k + Ln * 40) - 0.5f), 90.f), EWRLookMesh::Cone);
				}
			}
			// the arrow of shells on the sand, pointing along the shore
			for (int32 k = 0; k < 22; ++k)
			{
				FVector Pa;
				if (k < 12) Pa = Post + Rs.RotateVector(FVector(-260.f, -300.f + k * 50.f, 0.f));
				else { const int32 j = k - 12; const float Sx = (j % 2 ? 1.f : -1.f) * (25.f + (j / 2) * 22.f); Pa = Post + Rs.RotateVector(FVector(-260.f + Sx, 250.f - FMath::Abs(Sx) * 0.9f, 0.f)); }
				B.K.Add(k % 4 == 1 ? OcShellPink() : OcShell(), FVector(26.f, 22.f, 6.f), FVector(Pa.X, Pa.Y, Gz(B, Pa.X, Pa.Y) + 1.f), FRotator(0.f, B.Rand(k) * 360.f, 0.f), EWRLookMesh::Cone);
			}
			const FSurf Leather = FSurf::Cloth(OcSRGB(0x6E, 0x4E, 0x34) * 0.5f);
			OcGen(C, TEXT("SM_Shoe_A"), Post + Rs.RotateVector(FVector(-45.f, 30.f, 2.f)), FRotator(0.f, Ys + 130.f, 84.f), FVector(1.1f), FLinearColor::White, false, &Leather, true);
			return true;
		}
		if (K == TEXT("driftwood_chapel"))
		{
			// A chapel of driftwood on a vault of whale ribs: seven pairs of ribs meet in points over the nave, a driftwood
			// ridge-pole lashed along their tips; silvered ship planks run between the ribs only partway up, many gone, so the
			// bone vault stands open over them. A great jawbone arch frames its open seaward end, a shell chime hangs from
			// the first ribs' point. Inside, votive model boats hang from the ridge, each with a tiny harpoon in its bow; the
			// altar a whale vertebra on stones, a tide-worn bronze bowl of sea-glass on it, candles and shells round it.
			const float Ys = OcSeaYaw(B, FVector::ZeroVector, 4000.f);
			const FRotator Rs(0.f, Ys, 0.f);
			const float Fz = OlFloor(B, FVector::ZeroVector, Ys, 650.f, 300.f, 60.f);
			const auto P = [&](float X, float Y, float Z) { return FVector(0, 0, Fz) + Rs.RotateVector(FVector(X, Y, Z)); };
			const float Half = 270.f, RibSx = Half / 255.f, RibSz = 1.f;
			const int32 Frames = 7;
			for (int32 f = 0; f < Frames; ++f)
			{
				const float X = -540.f + f * 180.f;
				for (int32 s = -1; s <= 1; s += 2)
				{
					// (each rib from its side, leaning in over the nave to meet its fellow: its mesh leans toward its own +X)
					OlGen(C, TEXT("SM_OceanLandRib_B"), P(X, s * Half, 0.f), FRotator(0.f, Ys - s * 90.f, 0.f), FVector(RibSx, 1.f, RibSz), false);
				}
			}
			const FLinearColor DwA = OcSRGB(0xB8, 0xB2, 0xA6), DwB = OcSRGB(0x8A, 0x80, 0x70);
			B.Limb(P(-600.f, 0.f, 622.f * RibSz), P(600.f, 0.f, 618.f * RibSz), 9.f, 8.f, DwB * 0.78f, 7);
			// (the rib's line as ocean_land_meshes.py rib_pointed() lays it, scaled as above: across from its foot, up)
			static const FVector2D RibLine[6] = { FVector2D(0.f, -30.f), FVector2D(10.f, 150.f), FVector2D(40.f, 300.f), FVector2D(95.f, 430.f), FVector2D(165.f, 540.f), FVector2D(255.f, 630.f) };
			const auto RibAt = [&](float T)
			{
				const float U = FMath::Clamp(T, 0.f, 0.999f) * 5.f;
				const int32 I = int32(U);
				const FVector2D Q = FMath::Lerp(RibLine[I], RibLine[I + 1], U - I);
				return FVector2D(Half - Q.X * RibSx, Q.Y * RibSz);
			};
			// the planking: courses along the length on the ribs' outer face, only the lower half of the vault, gaps
			for (int32 s = -1; s <= 1; s += 2)
			{
				for (int32 c = 0; c < 6; ++c)
				{
					const float T0 = 0.05f + c * 0.075f;
					const FVector2D Q0 = RibAt(T0), Q1 = RibAt(T0 + 0.07f);
					const FVector2D Mq = (Q0 + Q1) * 0.5f;
					const float Roll = FMath::RadiansToDegrees(FMath::Atan2(-s * (Q1.X - Q0.X), Q1.Y - Q0.Y));
					float X = -600.f + 90.f * B.Rand(c + s * 13);
					int32 k = 0;
					while (X < 580.f)
					{
						const float Ln = 150.f + 230.f * B.Rand(c * 31 + k * 7 + s);
						const float X1 = FMath::Min(590.f, X + Ln);
						// (fewer up the vault: the top courses mostly gone)
						if (B.Rand(c * 17 + k * 5 + s * 3) > 0.12f + 0.11f * c)
						{
							const FSurf Pl = FSurf::Wood(FMath::Lerp(DwA, DwB, B.Rand(c * 7 + k + s)) * 0.78f);
							B.K.Add(Pl, FVector(X1 - X - 3.f, 4.5f, FVector2D::Distance(Q0, Q1) * 0.9f), P((X + X1) * 0.5f, s * (Mq.X + 12.f), Mq.Y), FRotator(0.f, Ys, Roll) + FRotator(0.f, 0.f, 3.f * (B.Rand(k + c) - 0.5f)));
						}
						X = X1 + 4.f + 10.f * B.Rand(k + c * 3);
						++k;
					}
				}
			}
			// the landward gable: upright planks to half its height; the seaward end open under the jaws, a plank screen
			// either side of them
			for (int32 e = -1; e <= 1; e += 2)
			{
				const float Xe = e * 590.f;
				for (int32 k = 0; k < 12; ++k)
				{
					const float Y = -253.f + k * 46.f;
					if (e > 0 && FMath::Abs(Y) < 150.f) continue;
					float Top = 0.f;
					for (int32 q = 0; q <= 100; ++q) { const FVector2D Q = RibAt(q / 100.f); if (Q.X >= FMath::Abs(Y) - 20.f) Top = FMath::Max(Top, Q.Y - 12.f); }
					Top = FMath::Min(Top, (e > 0 ? 220.f : 330.f) + 60.f * B.Rand(k + e * 7));
					B.K.Add(FSurf::Wood(FMath::Lerp(DwA, DwB, B.Rand(k + e * 40)) * 0.78f), FVector(5.f, 42.f, Top + 10.f), P(Xe, Y, Top * 0.5f - 5.f), Rs + FRotator(0.f, 0.f, 1.5f * (B.Rand(k) - 0.5f)));
				}
			}
			OlJawArch(C, P(660.f, 0.f, 0.f), Ys, 0.72f, true);
			OcChimeBeacon(B, P(470.f, 0.f, 0.f) + FVector(0, 0, 0.f), Ys, 3.f, 2);
			// the altar at the landward end, raised on its stones
			const FVector Alt = P(-430.f, 0.f, 0.f);
			for (int32 s = 0; s < 6; ++s) OcRockInst(C, s, FVector(60.f, 48.f, 40.f), Alt + Rs.RotateVector(FVector((s % 2) * 46.f - 23.f, (s / 2) * 44.f - 44.f, (s % 3) * 6.f)), FRotator(0.f, s * 40.f, 0.f), OcLimeRock() * 0.8f, false, 4.f);
			OlGen(C, TEXT("SM_OceanLandVertebra_A"), Alt + FVector(0, 0, 32.f), Rs, FVector(1.f), true);
			B.M.Lathe(Alt + FVector(0, 0, 138.f), FVector::UpVector, 10.f, { FVector(0.f, 9.f, 9.f), FVector(0.6f, 23.f, 23.f), FVector(1.f, 26.f, 26.f) }, 14, OcSRGB(0x4E, 0x8A, 0x72) * 0.5f, 0.6f);
			for (int32 g = 0; g < 9; ++g) B.K.Add(OcSeaGlass(), FVector(7.f, 6.f, 5.f), Alt + FVector(0, 0, 147.f) + FRotator(0.f, g * 40.f, 0.f).Vector() * (4.f + 3.f * (g % 3)));
			for (int32 c = 0; c < 11; ++c)
			{
				const FVector Cp = Alt + Rs.RotateVector(FVector(60.f + 18.f * (c % 3), -90.f + c * 18.f, 0.f));
				OlCandle(B, FVector(Cp.X, Cp.Y, Fz + 1.f), 16.f + 14.f * B.Rand(c + 60));
				if (c % 2 == 0) B.K.Add(c % 4 ? OcShell() : OcShellPink(), FVector(16.f, 13.f, 5.f), FVector(Cp.X, Cp.Y, Fz + 2.f) + Rs.RotateVector(FVector(22.f, 6.f, 0.f)), FRotator(0.f, c * 47.f, 0.f), EWRLookMesh::Cone);
			}
			B.Lamp(Alt + FVector(0, 0, 80.f), OcSRGB(0xFF, 0xC8, 0x80), 1800.f, 900.f);
			// votive boats hanging from the ridge-pole, each with its tiny harpoon
			for (int32 v = 0; v < 9; ++v)
			{
				const float Zh = 470.f - 50.f * (v % 3);
				const FVector Hang = P(-400.f + v * 100.f, 0.f, Zh);
				B.K.Rod(OcNet(), Hang, P(-400.f + v * 100.f, 0.f, 618.f), 0.8f);
				B.K.Add(OcTimber(0.85f), FVector(60.f, 17.f, 13.f), Hang - FVector(0, 0, 4.f), Rs + FRotator(0.f, 10.f * v, 0.f), EWRLookMesh::Rowboat);
				B.K.Rod(OcBronze(), Hang + Rs.RotateVector(FVector(28.f, 0, 2.f)), Hang + Rs.RotateVector(FVector(46.f, 0, 8.f)), 1.2f);
			}
			for (int32 s = -1; s <= 1; s += 2) B.Box(P(0.f, s * 258.f, 140.f), FVector(590.f, 20.f, 140.f), Rs);
			B.Box(P(-590.f, 0.f, 160.f), FVector(15.f, 260.f, 160.f), Rs);
			return true;
		}
		if (K == TEXT("kelp_pits"))
		{
			// Stone-lined kelp-burning pits (the Orkney kelp-ash trade): black ash crust in each, white lumps of soda ash
			// heaped on a flat stone, kelp drying on racks and in heaps, the rakes leaning on their bar.
			for (int32 p = 0; p < 4; ++p)
			{
				const FVector Pc(-560.f + p * 380.f, (p % 2) * 340.f - 170.f, 0.f);
				OlGen(C, TEXT("SM_OceanLandKelpPit_A"), OlAt(B, Pc.X, Pc.Y, -4.f), FRotator(0.f, p * 37.f, 0.f), FVector(1.f), true);
			}
			OlGen(C, TEXT("SM_OceanLandKelpPit_B"), OlAt(B, 650.f, 520.f, -4.f), FRotator(0.f, 20.f, 0.f), FVector(1.f), true);
			OlGen(C, TEXT("SM_OceanLandKelpPit_B"), OlAt(B, 380.f, 820.f, -4.f), FRotator(0.f, 110.f, 0.f), FVector(0.7f, 0.8f, 0.6f), true);
			OlDryRack(B, OlAt(B, -300.f, 780.f), 0.f, 700.f, 1, 11, 1.5f);
			OlDryRack(B, OlAt(B, -760.f, -650.f), 90.f, 520.f, 1, 13, 1.45f);
			OlDryRack(B, OlAt(B, 820.f, -180.f), 75.f, 420.f, 1, 17, 1.35f);
			Rakes(B, OlAt(B, 300.f, -760.f), 0.f, 5);
			// (round 2: lost from 40 m) the ground round the pits black with ash and charcoal; one pit still burning, a
			// thin column of smoke off it and its embers glowing at night
			static const FVector Stains[5] = { FVector(-380.f, 0.f, 1.3f), FVector(380.f, 40.f, 1.1f), FVector(-60.f, -330.f, 0.8f), FVector(0.f, 320.f, 0.9f), FVector(560.f, 420.f, 0.7f) };
			for (int32 k = 0; k < 5; ++k) OlGen(C, TEXT("SM_OceanLandAshStain_A"), OlAt(B, Stains[k].X, Stains[k].Y, -1.5f), FRotator(0.f, k * 71.f, 0.f), FVector(Stains[k].Z * 1.1f, Stains[k].Z, 1.f), false, false);
			const FVector Burning = OlAt(B, -560.f + 380.f, 170.f);
			B.Loop(TEXT("forest.chimney"), Burning + FVector(0, 0, 30.f), FRotator::ZeroRotator, 1.4f);
			for (int32 e = 0; e < 7; ++e) B.N.Add(OcEmber(), FVector(18.f, 14.f, 6.f), Burning + FRotator(0.f, e * 51.f, 0.f).Vector() * (20.f + 9.f * e) + FVector(0, 0, 6.f), FRotator(0.f, e * 30.f, 0.f), EWRLookMesh::Sphere);
			B.Lamp(Burning + FVector(0, 0, 60.f), OcSRGB(0xFF, 0x8A, 0x40), 900.f, 700.f);
			// heaps of fresh kelp waiting to dry: low slumped dark masses
			for (int32 h = 0; h < 3; ++h)
			{
				const FVector Hp = OlAt(B, -900.f + h * 170.f, 280.f + h * 110.f);
				for (int32 k = 0; k < 8; ++k)
				{
					const FVector Lp = Hp + FRotator(0.f, k * 47.f + h * 30.f, 0.f).Vector() * (20.f + 55.f * B.Rand(k + h * 9)) + FVector(0, 0, 4.f + 5.f * (k % 3));
					B.Ball(Lp - FVector(0, 0, 6.f), 40.f + 28.f * B.Rand(k + h * 5), FMath::Lerp(OcSRGB(0x3A, 0x32, 0x14), OcSRGB(0x5A, 0x4C, 0x1E), B.Rand(k + h * 7)) * 0.6f, 0.6f, 0.17f, 9, 5);
				}
			}
			return true;
		}
		if (K == TEXT("shipwrights_slip"))
		{
			// A stone slip into the Gate Inlet, timber ways along it, a Saltkin hull half-built on the stocks (keel, stem
			// and post up, the frames standing, three strakes on), shored; shear legs over it, a sawpit and its log, stacks
			// of squared timber and planks; tidecoral fittings lying hardened white (the shipwright never finished).
			// (toward the Gate Inlet: its nearest point on the file's inlet line; the lowest ground near if there is none)
			float Ys = OlLowYaw(B, FVector::ZeroVector, 1600.f);
			{
				const FVector Me = C.A->GetActorLocation();
				float Best = 1.0e12f;
				for (int32 i = 0; i + 1 < C.D.Inlet.Num(); ++i)
				{
					const FVector Q = FMath::ClosestPointOnSegment(FVector(Me.X, Me.Y, 0.f), FVector(C.D.Inlet[i].X, C.D.Inlet[i].Y, 0.f), FVector(C.D.Inlet[i + 1].X, C.D.Inlet[i + 1].Y, 0.f));
					const float D2 = FVector::DistSquared2D(Q, Me);
					if (D2 < Best) { Best = D2; Ys = C.L(Q).Rotation().Yaw; }
				}
			}
			const FRotator Rs(0.f, Ys, 0.f);
			float Z = 0.f;
			const FVector Sc = Rs.RotateVector(FVector(300.f, 0.f, 0.f));
			const FRotator Rp = OlSlopeFit(B, Sc, Ys, 1100.f, Z, 9.f);
			OlGen(C, TEXT("SM_OceanLandSlip_A"), FVector(Sc.X, Sc.Y, Z - 4.f), Rp, FVector(1.f), true);
			const FVector Dn = Rp.Vector(), Ac = Rs.RotateVector(FVector(0, 1, 0));
			const FVector Top = FVector(Sc.X, Sc.Y, Z - 4.f) - Dn * 1100.f;
			const auto OnSlip = [&](float X, float Y, float Up) { return Top + Dn * X + Ac * Y + FVector(0, 0, Up); };
			for (int32 s = -1; s <= 1; s += 2) for (int32 k = 0; k < 7; ++k) B.K.Add(OcTimber(0.55f + 0.1f * B.Rand(k + s)), FVector(320.f, 22.f, 16.f), OnSlip(160.f + k * 300.f, s * 95.f, 12.f), Rp);
			// the hull on its stocks at the slip's head
			const FVector Keel = OnSlip(620.f, 0.f, 62.f);
			for (int32 b = 0; b < 5; ++b) B.K.Add(OcTimber(0.5f), FVector(40.f, 80.f, 50.f), OnSlip(260.f + b * 180.f, 0.f, 30.f), Rp + FRotator(0.f, 90.f, 0.f));
			OlBoat(B, Keel, Rp + FRotator(0.f, 180.f, 0.f), 1300.f, 0.38f, 0.f, 21, OcTimber(0.75f), true);
			for (int32 sh = 0; sh < 4; ++sh) for (int32 s = -1; s <= 1; s += 2)
			{
				const FVector Hull = Keel + Dn * (-380.f + sh * 260.f) + Ac * (s * 130.f) + FVector(0, 0, 80.f);
				const FVector Foot = Keel + Dn * (-380.f + sh * 260.f) + Ac * (s * 300.f);
				B.K.Rod(OcTimber(0.6f), FVector(Foot.X, Foot.Y, Gz(B, Foot.X, Foot.Y)), Hull, 9.f, true);
			}
			// shear legs over the hull, lashed at the top, a block and its fall hanging
			const FVector Apex = Keel + Dn * 120.f + FVector(0, 0, 720.f);
			for (int32 s = -1; s <= 1; s += 2)
			{
				const FVector F = Keel + Dn * 120.f + Ac * (s * 330.f);
				B.Limb(FVector(F.X, F.Y, Gz(B, F.X, F.Y) - 30.f), Apex + Ac * (s * 18.f), 11.f, 8.f, OcSRGB(0x8A, 0x7E, 0x6C) * 0.5f, 7);
			}
			B.K.Add(OcNet(), FVector(30.f, 30.f, 40.f), Apex - FVector(0, 0, 10.f), Rs, EWRLookMesh::Cylinder);
			B.Line(Apex - FVector(0, 0, 20.f), Apex - FVector(0, 0, 400.f), 1.6f, 0.f, OcSRGB(0x8C, 0x7A, 0x5A) * 0.45f, 3);
			B.K.Add(OcTimber(0.7f), FVector(24.f, 14.f, 34.f), Apex - FVector(0, 0, 410.f), Rs);
			// the sawpit, its log on trestles over it; the stacks of timber
			const FVector Pit = Rs.RotateVector(FVector(-300.f, 650.f, 0.f));
			const FVector Pg = OlAt(B, Pit.X, Pit.Y);
			B.K.Add(FSurf::Stone(OcSRGB(0x1E, 0x1A, 0x16) * 0.5f, 0.95f), FVector(420.f, 110.f, 4.f), Pg + FVector(0, 0, 1.f), Rs);
			for (int32 s = -1; s <= 1; s += 2) B.K.Add(OcTimber(0.5f), FVector(430.f, 18.f, 20.f), Pg + Rs.RotateVector(FVector(0, s * 64.f, 6.f)), Rs);
			B.Limb(Pg + Rs.RotateVector(FVector(-260.f, 0, 52.f)), Pg + Rs.RotateVector(FVector(260.f, 0, 48.f)), 26.f, 22.f, OcSRGB(0x6E, 0x54, 0x3A) * 0.5f, 10);
			B.K.Add(FSurf::Steel(OcSRGB(0x5A, 0x56, 0x50) * 0.5f, 0.5f), FVector(4.f, 170.f, 20.f), Pg + Rs.RotateVector(FVector(60.f, 0, 60.f)), Rs + FRotator(0.f, 90.f, 90.f));
			for (int32 st = 0; st < 2; ++st)
			{
				const FVector Sp = Rs.RotateVector(FVector(-700.f + st * 380.f, -620.f, 0.f));
				const FVector Sg = OlAt(B, Sp.X, Sp.Y);
				for (int32 l = 0; l < 4; ++l)
				{
					B.K.Add(OcTimber(0.4f), FVector(8.f, 160.f, 6.f), Sg + Rs.RotateVector(FVector(-150.f + (l % 2) * 300.f, 0, 6.f + l * 30.f)), Rs);
					for (int32 k = 0; k < 5 - l; ++k) B.K.Add(OcTimber(0.6f + 0.12f * B.Rand(k + l * 5 + st * 30)), FVector(400.f - 20.f * k, 26.f, 22.f), Sg + Rs.RotateVector(FVector(0, -60.f + k * 30.f + l * 14.f, 20.f + l * 30.f)), Rs + FRotator(0.f, 1.5f * (B.Rand(k + l) - 0.5f), 0.f));
				}
				B.Box(Sg + FVector(0, 0, 70.f), FVector(200.f, 90.f, 70.f), Rs);
			}
			// tidecoral fittings, hardened white, where they fell
			for (int32 f = 0; f < 9; ++f)
			{
				const FVector Fp = Keel + Dn * (-200.f + f * 55.f) + Ac * (180.f + 60.f * B.Rand(f));
				OcCoralHead(B, FVector(Fp.X, Fp.Y, Gz(B, Fp.X, Fp.Y)), 0.12f + 0.06f * B.Rand(f + 9), 2, f);
			}
			return true;
		}
		if (K == TEXT("whalebone_arch"))
		{
			// Two whale jawbones 9 m tall set as a gate over the coast road (the real Whitby arch), their feet in cairns of
			// beach boulders, their tips lashed together where they meet, a shell chime hung there.
			float Yaw = 0.f;
			float Best = 1.0e12f;
			const FVector Me = C.A->GetActorLocation();
			for (int32 i = 0; i + 1 < C.D.Road.Num(); ++i)
			{
				const FVector A = C.D.Road[i], Bp = C.D.Road[i + 1];
				const FVector Q = FMath::ClosestPointOnSegment(FVector(Me.X, Me.Y, 0.f), FVector(A.X, A.Y, 0.f), FVector(Bp.X, Bp.Y, 0.f));
				const float D2 = FVector::DistSquared2D(Q, Me);
				if (D2 < Best) { Best = D2; Yaw = (C.L(Bp) - C.L(A)).Rotation().Yaw; }
			}
			OlJawArch(C, FVector(0, 0, G), Yaw, 1.f, true);
			return true;
		}
		if (K == TEXT("mangrove_mouth"))
		{
			// The Swamp border on its tidal flat: oyster reefs on the mud, a Coven punt (flat-bottomed, square-ended, 7 m)
			// pulled up on the mud with its pole, a Coven eel-net hung to dry on a frame of poles beside it, eel creels, a
			// Saltkin shell chime hung on a leaning pole (neighbours touched).
			for (int32 o = 0; o < 14; ++o)
			{
				const FVector Op(-760.f + o * 115.f + 60.f * B.Rand(o), (B.Rand(o + 3) - 0.5f) * 760.f, 0.f);
				OlGen(C, TEXT("SM_OceanLandOysters_A"), OlAt(B, Op.X, Op.Y, -8.f), FRotator(0.f, o * 41.f, 0.f), FVector(0.9f + 1.0f * B.Rand(o + 6)), false);
			}
			const float Ys = OlLowYaw(B, FVector::ZeroVector, 2000.f);
			{
				// the punt, its bow up the mud, heeled a little
				const FVector Pu = FRotator(0.f, Ys, 0.f).RotateVector(FVector(-150.f, -360.f, 0.f));
				const FRotator Rp(-3.f, Ys + 180.f + 12.f, 6.f);
				const FVector Pb = OlAt(B, Pu.X, Pu.Y, 4.f);
				const FSurf Dark = FSurf::Wood(OcSRGB(0x4A, 0x3E, 0x2E) * 0.6f), Dark2 = FSurf::Wood(OcSRGB(0x5E, 0x50, 0x3A) * 0.6f), Tar = FSurf::Wood(OcSRGB(0x24, 0x1E, 0x18) * 0.6f);
				const float Lh = 350.f, Bh = 80.f;
				for (int32 k = 0; k < 8; ++k) B.K.Add(k % 2 ? Dark : Dark2, FVector(Lh * 2.f, 20.f, 5.f), Pb + Rp.RotateVector(FVector(0, -Bh + 10.f + k * 20.f, 0.f)), Rp);
				for (int32 sd = -1; sd <= 1; sd += 2) for (int32 k = 0; k < 2; ++k) B.K.Add(k ? Dark2 : Tar, FVector(Lh * 2.f, 5.f, 22.f), Pb + Rp.RotateVector(FVector(0, sd * (Bh + 4.f), 14.f + k * 21.f)), Rp + FRotator(0.f, 0.f, sd * 10.f));
				for (int32 e = -1; e <= 1; e += 2) B.K.Add(Dark, FVector(5.f, Bh * 2.f + 20.f, 44.f), Pb + Rp.RotateVector(FVector(e * (Lh + 22.f), 0, 26.f)), Rp + FRotator(e * 28.f, 0.f, 0.f));
				for (int32 t = 0; t < 3; ++t) B.K.Add(Dark2, FVector(24.f, Bh * 2.f + 4.f, 5.f), Pb + Rp.RotateVector(FVector(-200.f + t * 200.f, 0, 36.f)), Rp);
				B.Limb(Pb + Rp.RotateVector(FVector(-380.f, 40.f, 30.f)), Pb + Rp.RotateVector(FVector(280.f, 60.f, 40.f)), 4.f, 3.f, OcSRGB(0x8A, 0x76, 0x5A) * 0.7f, 6);
				OlCreel(B, Pb + Rp.RotateVector(FVector(-100.f, 20.f, 8.f)), Ys);
			}
			{
				// the net on its frame: two crossed pole pairs and a ridge pole, the net hung over it in folds, floats
				const FVector Nf = FRotator(0.f, Ys, 0.f).RotateVector(FVector(-250.f, 260.f, 0.f));
				OlNetRack(B, OlAt(B, Nf.X, Nf.Y), Ys + 90.f, 520.f, 9);
			}
			for (int32 c = 0; c < 4; ++c) OlCreel(B, OlAt(B, -380.f + c * 85.f, 520.f + (c % 2) * 50.f, -6.f), c * 50.f);
			OcChimeBeacon(B, OlAt(B, 300.f, 420.f), 90.f, 14.f, 1);
			return true;
		}
		if (K == TEXT("gate_of_shells"))
		{
			// The Saltkin pass fort at Saltgate's east mouth: a gatehouse of two towers, its lintel under a panel carved with
			// a great scallop, walls running out across the valley, their outer faces (west, down the pass: -X) set thick
			// with shells; slits facing west; the driftwood gates, one shut, one hanging; harpoon racks behind the walls.
			const float Gg = OlFloor(B, FVector::ZeroVector, 0.f, 230.f, 580.f, 160.f);
			OlGen(C, TEXT("SM_OceanLandGatehouse_A"), FVector(0, 0, Gg - 4.f), FRotator::ZeroRotator, FVector(1.f), true);
			for (int32 s = -1; s <= 1; s += 2)
			{
				for (int32 w = 0; w < 3; ++w)
				{
					const float Y = s * (580.f + 400.f + w * 790.f);
					const float Zw = OlFloor(B, FVector(0, Y, 0.f), 0.f, 110.f, 390.f, 200.f);
					OlGen(C, TEXT("SM_OceanLandShellWall_A"), FVector(-60.f, Y, Zw - 6.f), FRotator(0.f, 0.f, 0.f), FVector(1.f), true);
				}
				HarpoonRack(B, FVector(260.f, s * 1100.f, Gz(B, 260.f, s * 1100.f)), 0.f, 180.f, 6, false);
			}
			// the gates: driftwood boards on ledges, studded with shells; the south one shut, the north one hanging open
			for (int32 s = -1; s <= 1; s += 2)
			{
				const float Swing = s < 0 ? 0.f : 72.f;
				const FVector Hinge(-150.f, s * 178.f, Gg);
				const FVector Leaf = FRotator(0.f, s < 0 ? 0.f : -Swing, 0.f).RotateVector(FVector(0, -s, 0));
				const FRotator Rl = FRotationMatrix::MakeFromXZ(Leaf, FVector::UpVector).Rotator() + FRotator(0.f, 0.f, s > 0 ? 4.f : 0.f);
				for (int32 k = 0; k < 5; ++k) B.K.Add(OcDrift(0.75f + 0.12f * B.Rand(k + s * 7)), FVector(34.f, 8.f, 330.f - 14.f * (k % 2)), Hinge + Leaf * (18.f + k * 35.f) + FVector(0, 0, 168.f), Rl);
				for (int32 l = 0; l < 3; ++l) B.K.Add(OcTimber(0.5f), FVector(168.f, 6.f, 16.f), Hinge + Leaf * 88.f + Rl.RotateVector(FVector(0, 6.f, 0)) + FVector(0, 0, 50.f + l * 120.f), Rl);
				for (int32 k = 0; k < 14; ++k) B.K.Add(k % 3 ? OcShell() : OcShellPink(), FVector(11.f, 9.f, 3.f), Hinge + Leaf * (14.f + (k % 5) * 38.f) - Rl.RotateVector(FVector(0, 6.f, 0)) + FVector(0, 0, 40.f + (k / 5) * 110.f + 20.f * (k % 2)), Rl + FRotator(0.f, 0.f, 90.f), EWRLookMesh::Cone);
			}
			return true;
		}
		return false;
	}

	bool LandKit(FOcCtx& C)
	{
		FBuild& B = C.B;
		const FName K = C.A->Kind;
		const int32 V = C.A->Variant;
		const float G = Gz(B, 0, 0);
		if (K == TEXT("castaway_hull"))
		{
			// A newcomer skiff or boat broken on the sand (the castaways' way here), heeled over and half-buried, its mast
			// snapped, a sea chest by it.
			const float Len = 500.f + V * 250.f;
			OlBoat(B, FVector(0, 0, G + (V == 2 ? Len * 0.11f * 1.05f : -8.f)), FRotator(2.f, 0.f, V == 2 ? 165.f : 22.f + 10.f * V), Len, 1.f, 0.3f + 0.15f * V, 31 + V, FSurf::Wood(OcSRGB(0x8E, 0x80, 0x6C) * 0.5f));   // (variant 2 keel up, its gunwale in the sand)
			if (V != 2) B.Limb(FVector(40.f, 30.f, G + 20.f), FVector(110.f, 140.f, G + 300.f), 8.f, 6.f, OcSRGB(0x6E, 0x54, 0x3A) * 0.45f, 7);
			const FVector Ch(Len * 0.35f, 160.f, G);
			B.K.Add(OcTimber(0.6f), FVector(80.f, 50.f, 46.f), Ch + FVector(0, 0, 18.f), FRotator(0.f, 20.f, 6.f));
			B.K.Add(OcTimber(0.7f), FVector(84.f, 54.f, 10.f), Ch + FVector(0, 0, 44.f), FRotator(0.f, 20.f, 6.f));
			for (int32 b = -1; b <= 1; b += 2) B.K.Add(OcIron(), FVector(5.f, 56.f, 50.f), Ch + FRotator(0.f, 20.f, 0.f).RotateVector(FVector(b * 28.f, 0, 26.f)), FRotator(0.f, 20.f, 6.f));
			return true;
		}
		if (K == TEXT("tidepool_cluster"))
		{
			// Rock pools on the shelf: rims of weed-dark rock with barnacles on their crests and anemones in them, still
			// water, urchins.
			for (int32 p = 0; p < 6 + V * 2; ++p)
			{
				const float X = (B.Rand(p) - 0.5f) * 2400.f, Y = (B.Rand(p + 9) - 0.5f) * 2400.f;
				const float Sc = 0.7f + 0.7f * B.Rand(p + 3);
				const bool bBig = p % 3 != 2;
				const FVector At = OlAt(B, X, Y, -6.f);
				OlGen(C, bBig ? TEXT("SM_OceanLandRockPool_A") : TEXT("SM_OceanLandRockPool_B"), At, FRotator(0.f, p * 61.f, 0.f), FVector(Sc, Sc, 0.8f + 0.4f * B.Rand(p + 4)), false);
				const float R = (bBig ? 180.f : 120.f) * Sc;
				B.K.Add(FSurf::Glaze(OcSRGB(0x2E, 0x5A, 0x56) * 0.42f, 0.04f), FVector(R * 1.45f, R * 1.45f, 2.f), At + FVector(0, 0, -9.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
				for (int32 u = 0; u < 3; ++u) B.Ball(At + FRotator(0.f, u * 110.f + p * 30.f, 0.f).Vector() * (R * 0.4f) + FVector(0, 0, -24.f), 6.f, OcUrchin(), 0.7f, 0.7f, 8, 4);
			}
			return true;
		}
		if (K == TEXT("blowhole_field"))
		{
			// The field's vents where the hazard blows (AWRBlowhole at the file's blowholes): collars of wet black rock
			// round dark throats, salt crust round them; a few more dry ones.
			const FVector Me = C.A->GetActorLocation();
			int32 N = 0;
			for (const FWROceanData::FBlowhole& Bh : C.D.Blowholes)
			{
				if (FVector::Dist2D(Bh.At, Me) > 2800.f || Bh.bHorn) continue;
				const FVector L = C.L(Bh.At);
				OlGen(C, TEXT("SM_OceanLandBlowhole_A"), FVector(L.X, L.Y, Gz(B, L.X, L.Y) - 6.f), FRotator(0.f, N * 67.f, 0.f), FVector(0.9f + 0.3f * B.Rand(N)), false);
				++N;
			}
			for (int32 v = N; v < 3 + V * 2; ++v)
			{
				const FVector P((B.Rand(v) - 0.5f) * 3600.f, (B.Rand(v + 5) - 0.5f) * 3600.f, 0.f);
				OlGen(C, TEXT("SM_OceanLandBlowhole_A"), OlAt(B, P.X, P.Y, -8.f), FRotator(0.f, v * 67.f, 0.f), FVector(0.6f + 0.3f * B.Rand(v)), false);
			}
			return true;
		}
		if (K == TEXT("fish_weir"))
		{
			// A Saltkin stone tidal trap: a low curved dry-stone wall on the foreshore, open to the land, weed-dark and
			// barnacled, that the ebb strands fish in.
			const int32 N = 6;
			const float R = 1200.f;
			for (int32 s = 0; s < N; ++s)
			{
				const float A = -75.f + 150.f * (s + 0.5f) / N;
				const FVector P = FRotator(0.f, A, 0.f).Vector() * R;
				OlGen(C, TEXT("SM_OceanLandWeir_A"), OlAt(B, P.X, P.Y, -10.f), FRotator(0.f, A, 0.f), FVector(1.f, (2.f * PI * R * 150.f / 360.f) / N / 600.f * 1.04f, 1.f + 0.3f * V), true);
			}
			return true;
		}
		if (K == TEXT("saltpan_terrace"))
		{
			// A terrace of salt pans with its rakers' shed, a heap of raked salt, the rakes.
			const float Ys = OcSeaYaw(B, FVector::ZeroVector, 4000.f);
			const FRotator Rs(0.f, Ys, 0.f);
			for (int32 t = 0; t < 2; ++t)
			{
				const FVector P = Rs.RotateVector(FVector(400.f - t * 460.f, 0.f, 0.f));
				OlGen(C, t ? TEXT("SM_OceanLandSaltPans_B") : TEXT("SM_OceanLandSaltPans_A"), FVector(P.X, P.Y, OlFloor(B, P, Ys, 200.f, 1000.f, 120.f)), Rs, FVector(1.f, 0.6f, 1.f), true);
			}
			FOlHouseOpts O; O.bTerrace = false; O.bYard = V == 0; O.bDressing = false;
			const FVector Sh = Rs.RotateVector(FVector(-700.f, 300.f, 0.f));
			OlHouse(C, Sh, Ys - 90.f + 20.f * V, V == 0 ? EOlHouse::C : EOlHouse::RuinB, 171 + V, O);
			const FVector Hp = Rs.RotateVector(FVector(-450.f, -500.f, 0.f));
			OlGen(C, TEXT("SM_OceanLandSaltHeap_A"), OlAt(B, Hp.X, Hp.Y, -6.f), FRotator(0.f, 30.f * V, 0.f), FVector(0.8f), true);
			const FVector Rk = Rs.RotateVector(FVector(-450.f, 650.f, 0.f));
			Rakes(B, OlAt(B, Rk.X, Rk.Y), Ys, 4);
			return true;
		}
		if (K == TEXT("kill_scene") && V == 0)
		{
			// A Reefjaw stranded in a pool on a Kelpgrazer: the sea cow's ribs arching out of the pool, its spine, a
			// shark's jaw beside (the sea's food chain).
			OlGen(C, TEXT("SM_OceanLandRockPool_A"), OlAt(B, 0.f, 0.f, -6.f), FRotator(0.f, 20.f, 0.f), FVector(2.2f, 1.8f, 1.f), false);
			B.K.Add(FSurf::Glaze(OcSRGB(0x2E, 0x5A, 0x56) * 0.42f, 0.04f), FVector(560.f, 460.f, 2.f), OlAt(B, 0.f, 0.f, -15.f), FRotator(0.f, 20.f, 0.f), EWRLookMesh::Cylinder);
			for (int32 r = 0; r < 9; ++r) for (int32 s = -1; s <= 1; s += 2)
			{
				const FVector Rb(-280.f + r * 62.f, s * 18.f, 0.f);
				OlGen(C, TEXT("SM_OceanLandRib_A"), OlAt(B, Rb.X, Rb.Y, -20.f), FRotator(0.f, -s * 90.f + 6.f * s, s * 8.f), FVector(0.42f + 0.06f * FMath::Sin(r * 0.4f)), false);
			}
			for (int32 v = 0; v < 12; ++v) OlGen(C, TEXT("SM_OceanLandVertebra_A"), OlAt(B, -340.f + v * 62.f, 0.f, -36.f), FRotator(0.f, 90.f, 4.f * (v % 3)), FVector(0.36f - 0.01f * FMath::Abs(v - 5)), false);
			B.K.Ring(OcBone(), FVector(420.f, 40.f, G + 30.f), 36.f, 10.f, 12.f, 12);
			for (int32 t = 0; t < 16; ++t) B.K.Spike(OcBone(), FVector(420.f, 40.f, G + 30.f) + FVector(FMath::Cos(t * 0.39f) * 40.f, 0.f, FMath::Sin(t * 0.39f) * 40.f), -FVector(FMath::Cos(t * 0.39f), 0.f, FMath::Sin(t * 0.39f)), 4.f, 9.f);
			return true;
		}
		if (K == TEXT("drowned_house"))
		{
			// A Saltkin house drowned to its walls' tops in the kelp, the rest sanded over; its cache inside.
			OlHouse(C, FVector::ZeroVector, 30.f * V, V == 2 ? EOlHouse::FloorC : V == 1 ? EOlHouse::RuinB : EOlHouse::RuinA, 191 + V, [] { FOlHouseOpts O; O.bTerrace = false; O.bYard = false; O.bDressing = false; O.MaxDrop = 40.f; return O; }());
			const float Sea = C.SeaZ();
			for (int32 k = 0; k < 8; ++k) OcKelpStipe(B, FVector((B.Rand(k) - 0.5f) * 1400.f, (B.Rand(k + 9) - 0.5f) * 1400.f, Gz(B, (B.Rand(k) - 0.5f) * 1400.f, (B.Rand(k + 9) - 0.5f) * 1400.f)), FMath::Max(200.f, Sea - G), k * 40.f, k, Sea);
			return true;
		}
		return false;
	}

	bool Site(FOcCtx& C)
	{
		FBuild& B = C.B;
		const FName K = C.A->Kind;
		const float G = Gz(B, 0, 0);
		const float Sea = C.SeaZ();
		if (LandSite(C)) return true;
		if (K == TEXT("chain_anchors"))
		{
			// Four cast bronze bollards 4 m tall on the Pound's rim, green with age, on stepped stone plinths, each with a
			// great stud-link chain running from its eye over the wall's parapet (on a bronze saddle) into the lagoon, its
			// last link snapped, fresh-bright inside.
			const float R = C.D.PoundRadius() + 500.f + 230.f;
			const FSurf Fresh = OcBright();
			for (int32 b = 0; b < 4; ++b)
			{
				const float A = b / 4.f * 360.f + 23.f;
				const FRotator Ra(0.f, A, 0.f);
				const FVector Bp = Ra.RotateVector(FVector(R, 0, 0));
				const float Gb = Gz(B, Bp.X, Bp.Y);
				OlGen(C, TEXT("SM_OceanLandPlinth_A"), FVector(Bp.X, Bp.Y, Gb), FRotator(0.f, A, 0.f), FVector(1.f), true);
				OlGenKit(C, TEXT("SM_OceanLandBollard_A"), FVector(Bp.X, Bp.Y, Gb + 90.f), FRotator(0.f, A + 180.f, 0.f), FVector(1.05f), OcVerdigris(), false);
				const FVector Eye = Ra.RotateVector(FVector(R - 86.f, 0, 0)) + FVector(0, 0, Gb + 90.f + 315.f);
				const float WallTopZ = C.D.PoundAt().Z - float(C.A->GetActorLocation().Z) + C.D.ArenaNum(TEXT("thalassor"), TEXT("wallTop"), 30.f) * 100.f;
				const FVector Saddle = Ra.RotateVector(FVector(C.D.PoundRadius() + 470.f, 0, 0)) + FVector(0, 0, WallTopZ + 120.f);
				B.K.Add(OcVerdigris(), FVector(140.f, 160.f, 40.f), Saddle - FVector(0, 0, 30.f), Ra);
				OlChain(C, Eye, Saddle, 100.f, 40.f, OcVerdigris());
				const FVector Over = Ra.RotateVector(FVector(C.D.PoundRadius() - 150.f, 0, 0)) + FVector(0, 0, WallTopZ - 600.f);
				OlChain(C, Saddle, Over, 100.f, 0.f, OcVerdigris(), true, &Fresh);
				B.Box(FVector(Bp.X, Bp.Y, Gb + 230.f), FVector(80.f, 80.f, 230.f), Ra);
			}
			return true;
		}
		if (K == TEXT("sluiceway_bridge"))
		{
			// A Saltkin stone bridge over the Sluiceway: two abutments, two piers in the channel, three spans with the
			// middle one fallen into the water (its blocks in the channel bed). Tidecoils nest in the piers' gaps. (Its deck level
			// with its banks, the abutments' ground: at 4 m over the ground under its middle it stood in the air beside the
			// channel it was 30 m off; on the channel that middle is its bed.)
			const float Deck = FMath::Max(G, FMath::Max(Gz(B, 0.f, -1400.f), Gz(B, 0.f, 1400.f))) + 60.f;
			for (int32 p = -2; p <= 2; ++p)
			{
				const float Y = p * 700.f;
				const float Gp = Gz(B, 0.f, Y);
				const float Hh = Deck - Gp;
				B.K.Add(OcLime(0.9f), FVector(400.f, FMath::Abs(p) == 2 ? 300.f : 200.f, Hh), FVector(0, Y, Gp + Hh * 0.5f));
				B.Box(FVector(0, Y, Gp + Hh * 0.5f), FVector(200.f, FMath::Abs(p) == 2 ? 150.f : 100.f, Hh * 0.5f));
				if (p < 2 && p != -1 && p != 0)
				{
					B.K.Add(OcLime(1.0f), FVector(400.f, 700.f, 50.f), FVector(0, Y + 350.f, Deck));
					B.Box(FVector(0, Y + 350.f, Deck), FVector(200.f, 350.f, 25.f));
				}
				if (FMath::Abs(p) <= 1) for (int32 h = 0; h < 3; ++h) B.K.Disc(FSurf::Stone(FLinearColor(0.01f, 0.01f, 0.01f), 0.9f), FVector(205.f, Y + (h - 1) * 50.f, Sea - 120.f + h * 40.f), FVector(1, 0, 0), 40.f, 4.f);
			}
			B.K.Add(OcLime(1.0f), FVector(400.f, 700.f, 50.f), FVector(0, -350.f, Deck));
			B.Box(FVector(0, -350.f, Deck), FVector(200.f, 350.f, 25.f));
			// The fallen middle span's blocks in the channel, nails rusting in a split beam among them.
			for (int32 f = 0; f < 6; ++f) B.K.Add(OcLime(0.8f), FVector(160.f, 120.f, 90.f), FVector((f - 2.5f) * 60.f, 350.f + (f % 3) * 120.f, Gz(B, 0.f, 350.f) + 45.f), FRotator(0.f, f * 35.f, f * 9.f));
			B.K.Add(OcTimber(0.5f), FVector(500.f, 30.f, 30.f), FVector(80.f, 420.f, Gz(B, 0.f, 420.f) + 100.f), FRotator(12.f, 70.f, 0.f));
			return true;
		}
		if (K == TEXT("barnacle_cove"))
		{
			// A rocky cove 70 m wide where a newcomer longboat hull sits upright on the sand like a shell, barnacle-
			// crusted with claw gouges round it (Old Barnacle's lair; the hull he wears is his own). On the beach the two
			// spare "shells" lie in plain view from the cove's mouth: a Saltkin bronze bell on its side and a Driftback
			// carapace. The bell and carapace are the boss's own props in the fight (built here at rest).
			OcHull(B, FVector(0, 0, G), 30.f, 1100.f, 0.f, 0.15f, OcTimber(0.55f));
			for (int32 b = 0; b < 30; ++b) B.K.Add(OcBarnacle(), FVector(40.f, 30.f, 20.f), FVector(-500.f + b * 34.f, (b % 2 ? 1 : -1) * 130.f, G + 60.f + (b % 3) * 30.f), FRotator(0.f, b * 21.f, 0.f), EWRLookMesh::Cone);
			for (int32 g = 0; g < 8; ++g) B.K.Add(FSurf::Stone(OcSRGB(0x5A, 0x50, 0x40) * 0.5f, 0.8f), FVector(160.f, 12.f, 6.f), FRotator(0.f, g * 45.f, 0.f).RotateVector(FVector(800.f, 0, G + 2.f)), FRotator(0.f, g * 45.f + 20.f, 0.f));
			for (const auto& R : { FVector(-2600.f, -800.f, 0.f), FVector(2200.f, 1800.f, 0.f), FVector(-600.f, -2800.f, 0.f) }) B.Rock(int32(R.X) & 7, FVector(600.f, 500.f, 380.f), FVector(R.X, R.Y, Gz(B, R.X, R.Y)), FRotator(0.f, R.Y * 0.01f, 0.f), OcLimeRock() * 0.8f, true);
			return true;
		}
		if (K == TEXT("ladle_rack"))
		{
			// A fishermen's shore charm: a rope between two driftwood posts hung with thirty bronze ladles, each with its
			// bottom knocked out (the funayurei ask for a ladle to sink you: give them one that holds no water).
			const FVector P0(0, -600.f, Gz(B, 0, -600.f)), P1(0, 600.f, Gz(B, 0, 600.f));
			B.Limb(P0 - FVector(0, 0, 30.f), P0 + FVector(0, 0, 260.f), 12.f, 9.f, OcSRGB(0xA8, 0xA3, 0x9A) * 0.5f, 7);
			B.Limb(P1 - FVector(0, 0, 30.f), P1 + FVector(0, 0, 260.f), 12.f, 9.f, OcSRGB(0xA8, 0xA3, 0x9A) * 0.5f, 7);
			B.Line(P0 + FVector(0, 0, 250.f), P1 + FVector(0, 0, 250.f), 2.f, 50.f, OcSRGB(0x8C, 0x7A, 0x5A) * 0.45f, 16);
			for (int32 l = 0; l < 30; ++l)
			{
				const float T = (l + 0.5f) / 30.f;
				const FVector H = Sag(P0 + FVector(0, 0, 250.f), P1 + FVector(0, 0, 250.f), T, 50.f);
				B.K.Rod(OcNet(), H, H - FVector(0, 0, 30.f + 20.f * B.Rand(l)), 1.f);
				const FVector Bowl = H - FVector(0, 0, 45.f + 20.f * B.Rand(l));
				B.K.Ring(OcVerdigris(), Bowl, 9.f, 4.f, 8.f, 8);
				B.K.Rod(OcVerdigris(), Bowl + FVector(0, 0, 10.f), Bowl + FVector(0, 0, 40.f), 2.5f);
			}
			B.Loop(TEXT("ocean.ladles_clink"), FVector(0, 0, G + 200.f));
			return true;
		}
		if (K == TEXT("gullery"))
		{
			// A seabird crag, white with guano: its front stepped back bed by bed (the beds' tops the ledges), burrow mouths
			// in rows, Gullraider nests on the ledges lined with stolen things (rings, a compass, a child's carved boat). The
			// crag is the made one (SM_OceanGullCliff_A: ledges at 3, 7, 11, 15, 19 m, the faces under them at Faces[l]).
			static const float Faces[6] = { -80.f, -200.f, -320.f, -440.f, -560.f, -680.f };
			// (look round 2: the white boxes of guano read as lit windows. The crag in the kit's rock; its whitewash is a skin
			// over its ledges and run down the faces under them, its nests bowls on the ledges, both made with it.)
			const FSurf Straw = FSurf::Cloth(OcSRGB(0x6A, 0x5A, 0x3C) * 0.45f);
			// (look round 3: on its headland the crag is the headland's sea cliff: brought forward along its front (+X) until
			// its foot stands in the sea's edge, its back in the headland's turf)
			float Fw = 0.f;
			for (float X = 0.f; X <= 2500.f; X += 100.f) if (B.G(X, 0.f, Sea - 1000.f) < Sea + 40.f) { Fw = X; break; }
			const float Gc = Fw > 0.f ? FMath::Max(B.G(Fw + 100.f, 0.f, Sea), Sea - 150.f) : G;
			const FVector Crag(Fw > 0.f ? Fw + 120.f : 0.f, 0.f, Gc - 10.f);
			const bool bMade = OcGenRock(C, TEXT("SM_OceanGullCliff_A"), Crag, FRotator::ZeroRotator, FVector(1.f), true, true);
			if (bMade)
			{
				OcGen(C, TEXT("SM_OceanGullCliff_A_Nests"), Crag, FRotator::ZeroRotator, FVector(1.f), FLinearColor::White, false, &Straw, false);
			}
			const FSurf Guano = FSurf::Stone(OcSRGB(0xF2, 0xEF, 0xE6) * 0.8f, 0.9f), Burrow = FSurf::Stone(FLinearColor(0.012f, 0.01f, 0.01f), 0.9f);
			for (int32 l = 0; l < 5; ++l)
			{
				const float Z = G + 300.f + l * 400.f;
				if (!bMade)
				{
					B.K.Add(OcLime(0.8f), FVector(220.f, 2400.f, 40.f), FVector(-200.f + l * 30.f, 0, Z));
					B.K.Add(Guano, FVector(30.f, 2300.f, 260.f), FVector(-90.f + l * 30.f, 0, Z - 140.f));
					for (int32 b = 0; b < 10; ++b) B.K.Disc(Burrow, FVector(-75.f + l * 30.f, -1100.f + b * 240.f, Z + 60.f), FVector(1, 0, 0), 45.f, 4.f);
					continue;
				}
				// (the whitewash and the nests are the crag's own skins; the burrows' discs stood off its wandering faces)
			}
			const FVector Nest = bMade ? Crag + FVector((Faces[3] + Faces[4]) * 0.5f + 25.f, 300.f, 1545.f) : FVector(-140.f, 300.f, G + 1540.f);
			B.Ball(Nest, 60.f, OcSRGB(0x6E, 0x5E, 0x4A) * 0.5f, 0.95f, 0.35f);
			B.K.Disc(OcGold(), Nest + FVector(10.f, 0, 22.f), FVector::UpVector, 6.f, 1.5f);
			B.K.Disc(OcBronze(), Nest + FVector(-14.f, 12.f, 22.f), FVector::UpVector, 12.f, 3.f);
			B.K.Add(OcTimber(0.9f), FVector(26.f, 8.f, 6.f), Nest + FVector(0, -20.f, 24.f));
			B.Loop(TEXT("ocean.gull_colony"), Crag + FVector(0, 0, 1200.f), FRotator::ZeroRotator, 1.5f);
			return true;
		}
		// ---- the sea sites: WROceanSitesSea.cpp ----
		if (SeaSite(C)) return true;
		return false;
	}

	// ------------------------------------------------------------------------------------------------ the kit

	bool Kit(FOcCtx& C)
	{
		FBuild& B = C.B;
		const FName K = C.A->Kind;
		const int32 V = C.A->Variant;
		const float G = Gz(B, 0, 0);
		const float Sea = C.SeaZ();
		if (LandKit(C)) return true;
		if (K == TEXT("chime_beacon")) { OcChimeBeacon(B, FVector(0, 0, G), 0.f, C.A->Size > 0.f ? C.A->Size : 4.f, V); return true; }
		if (K == TEXT("tsunami_outlier")) { OcTsunamiStone(B, FVector(0, 0, G), C.A->GetActorRotation().Yaw, true); return true; }
		if (K == TEXT("kill_scene"))
		{
			// Variant 1: Gullraiders mobbing a Tidefowl colony (feathers, broken eggs); variant 0 is LandKit's.
			for (int32 f = 0; f < 30; ++f) B.K.Add(FSurf::Cloth(f % 3 ? OcSRGB(0xF0, 0xF0, 0xF0) * 0.7f : OcSRGB(0x20, 0x20, 0x20)), FVector(14.f, 4.f, 1.f), FVector((B.Rand(f) - 0.5f) * 600.f, (B.Rand(f + 30) - 0.5f) * 600.f, Gz(B, 0, 0) + 1.f), FRotator(0.f, f * 37.f, 0.f));
			for (int32 e = 0; e < 6; ++e) B.Ball(FVector((B.Rand(e + 60) - 0.5f) * 300.f, (B.Rand(e + 70) - 0.5f) * 300.f, G + 4.f), 5.f, OcSRGB(0xE8, 0xE0, 0xC8) * 0.7f, 0.5f, 0.6f);
			return true;
		}
		if (K == TEXT("driftwood_shelter"))
		{
			// A newcomer lean-to: silvered driftwood poles leaning on a stranded log, a torn sail lashed over them in folds,
			// a ring of beach stones round cold ash, a crate, a shirt on a line between two poles.
			const FLinearColor Dw = OcSRGB(0xA8, 0xA3, 0x9A) * 0.78f, Dw2 = OcSRGB(0x8E, 0x84, 0x74) * 0.78f;
			const FVector Log(0, 0, Gz(B, 0.f, 0.f) + 28.f);
			B.Root({ Log + FVector(-300.f, 10.f, -6.f), Log + FVector(-60.f, -8.f, 0.f), Log + FVector(260.f, 6.f, -4.f) }, 30.f, 21.f, Dw, 9);
			B.Limb(Log + FVector(-300.f, 10.f, -6.f), Log + FVector(-340.f, 60.f, -16.f), 22.f, 10.f, Dw2, 7);
			for (int32 p = 0; p < 7; ++p)
			{
				const float X = -250.f + p * 80.f + 14.f * (B.Rand(p) - 0.5f);
				const FVector Foot(X + 10.f * B.Rand(p + 3), 290.f + 30.f * B.Rand(p + 4), Gz(B, X, 300.f) - 10.f);
				B.Limb(Foot, FVector(X, -10.f, Log.Z + 200.f + 30.f * B.Rand(p + 5)), 6.f, 4.f, p % 2 ? Dw : Dw2, 6);
			}
			// the sail in three folds over the poles, a darker patch, its corner hanging
			const FSurf Sail = FSurf::Cloth(OcSRGB(0xD8, 0xCC, 0xAE) * 0.55f), Sail2 = FSurf::Cloth(OcSRGB(0xC0, 0xAE, 0x8A) * 0.5f);
			for (int32 f = 0; f < 3; ++f) B.K.Add(f == 1 ? Sail2 : Sail, FVector(190.f, 360.f, 3.f), FVector(-170.f + f * 175.f, 145.f, Log.Z + 95.f + 6.f * (f % 2)), FRotator(0.f, 3.f * (f - 1), -36.f + 4.f * (f - 1)));
			B.K.Add(FSurf::Cloth(OcSRGB(0x9A, 0x6A, 0x48) * 0.5f), FVector(70.f, 90.f, 3.f), FVector(60.f, 120.f, Log.Z + 112.f), FRotator(0.f, 8.f, -34.f));
			B.K.Add(Sail, FVector(80.f, 4.f, 120.f), FVector(290.f, 270.f, Gz(B, 290.f, 270.f) + 60.f), FRotator(0.f, 12.f, -8.f));
			// the fire ring, its ash and a half-burnt branch
			const FVector Fire(0.f, 520.f, Gz(B, 0.f, 520.f));
			for (int32 s = 0; s < 9; ++s) OcRockInst(C, s, FVector(32.f, 26.f, 20.f), Fire + FRotator(0.f, s * 40.f, 0.f).Vector() * 75.f, FRotator(0.f, s * 29.f, 0.f), OcGranite() * 0.75f, false, 6.f);
			B.K.Add(FSurf::Stone(OcSRGB(0x30, 0x2C, 0x28) * 0.5f, 0.95f), FVector(110.f, 110.f, 4.f), Fire + FVector(0, 0, 1.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			B.Limb(Fire + FVector(-40.f, -10.f, 6.f), Fire + FVector(50.f, 20.f, 10.f), 5.f, 3.f, OcSRGB(0x22, 0x1C, 0x16) * 0.6f, 5);
			// a crate from the wreck, the line with a shirt drying on it
			B.K.Add(OcTimber(0.7f), FVector(70.f, 50.f, 46.f), FVector(-260.f, 420.f, Gz(B, -260.f, 420.f) + 22.f), FRotator(0.f, 20.f, 0.f));
			for (int32 e = -1; e <= 1; e += 2) B.Limb(FVector(160.f, 420.f + e * 170.f, Gz(B, 160.f, 420.f + e * 170.f) - 20.f), FVector(160.f, 420.f + e * 170.f, Gz(B, 160.f, 420.f) + 170.f), 4.f, 3.f, Dw, 5);
			B.Line(FVector(160.f, 250.f, Gz(B, 160.f, 420.f) + 165.f), FVector(160.f, 590.f, Gz(B, 160.f, 420.f) + 165.f), 0.8f, 12.f, OcSRGB(0x8C, 0x7A, 0x5A) * 0.6f, 6);
			B.K.Add(FSurf::Cloth(OcSRGB(0x6E, 0x86, 0x9A) * 0.5f), FVector(4.f, 60.f, 70.f), FVector(160.f, 400.f, Gz(B, 160.f, 420.f) + 120.f), FRotator(0.f, 0.f, 4.f));
			B.SegBox(Log + FVector(-300.f, 0, 0), Log + FVector(260.f, 0, 0), 25.f, 25.f);
			return true;
		}
		if (K == TEXT("coral_head"))
		{
			// A coral bommie on the reef or the kelp shelf's deep edge (its tidecoral nodes are the Ocean's nodes).
			for (int32 c = 0; c < 6 + V * 2; ++c) OcCoralHead(B, FVector((B.Rand(c) - 0.5f) * 700.f, (B.Rand(c + 7) - 0.5f) * 700.f, Gz(B, (B.Rand(c) - 0.5f) * 700.f, (B.Rand(c + 7) - 0.5f) * 700.f)), 0.8f + 0.9f * B.Rand(c + 3), (c + V) % 6, c + V * 11);
			B.Rock(V, FVector(500.f, 420.f, 260.f), FVector(0, 0, G - 60.f), FRotator(0.f, V * 50.f, 0.f), OcLimeRock() * 0.75f, true);
			return true;
		}
		if (K == TEXT("manowar_fleet")) return true;   // drawn by the hazard (AWRManOWar), which drifts
		if (K == TEXT("anchor_chain"))
		{
			// A newcomer ship's anchor (an iron stock and flukes) dragged into the sand, its chain running off into the
			// blue, a sunk barrel tied to it (the barrel holds a cache).
			B.K.Rod(OcRust(), FVector(0, 0, G), FVector(0, 0, G + 260.f), 20.f);
			B.K.Rod(OcRust(), FVector(0, -140.f, G + 240.f), FVector(0, 140.f, G + 240.f), 14.f);
			for (int32 s = -1; s <= 1; s += 2) B.K.Rod(OcRust(), FVector(0, 0, G + 20.f), FVector(0, s * 120.f, G + 90.f), 14.f);
			OcChain(B, FVector(0, 0, G + 260.f), FVector(1800.f, 600.f, Gz(B, 1800.f, 600.f) + 10.f), 40.f, -60.f, OcRust());
			B.K.Add(OcTimber(0.5f), FVector(90.f, 90.f, 120.f), FVector(120.f, 0, G + 50.f), FRotator(0.f, 0.f, 80.f), EWRLookMesh::Cylinder);
			B.Box(FVector(0, 0, G + 130.f), FVector(20.f, 20.f, 130.f));
			return true;
		}
		if (K == TEXT("sea_stack"))
		{
			// A climbable stack offshore (8-22 m) with a Tidefowl colony on its top: ledges up its weather side.
			// The stack is the made one (SM_OceanStack_B: origin at the sea, its broken top 14 m over it, its skirt 30 m
			// under), scaled whole to stand H over the sea with its foot on the floor (ocean_meshes.py stack_b's radius).
			// (look round 2: heights told apart, 6 to 24 m; a squatter, broader one now and then; the kit's rock, its notch on
			// the seaward faces, its skins, fallen blocks round its foot)
			const float H0 = 600.f + 900.f * B.Rand(V * 7 + 1) + 900.f * FMath::Square(B.Rand(V * 13 + 2));
			const float S = FMath::Max(H0 / 1400.f, (Sea - G + 200.f) / 2800.f);
			const float Wide = 0.85f + 0.5f * B.Rand(V * 5 + 3);
			const float H = 1400.f * S;
			const float Top = Sea + H;
			const auto StackR = [S, Wide](float Z) { const float M = Z / S; return S * Wide * (M >= 0.f ? 520.f - 160.f * M / 1400.f : 520.f + 180.f * FMath::Min(1.f, -M / 1380.f)); };
			// (in its own colours: OcGenRock)
			const FRotator Rst(0.f, OcSeaYaw(B, FVector::ZeroVector, 3000.f), 0.f);
			const FVector Sc(S * Wide, S * Wide, S);
			const bool bMade = OcGenRock(C, TEXT("SM_OceanStack_B"), FVector(0, 0, Sea), Rst, Sc, true, true);
			if (bMade)
			{
				OcTurfTop(C, FVector(0, 0, Sea + 1275.f * S - 8.f), 190.f * S * Wide, 411 + V * 13);
				OcApron(C, FVector(0, 0, Sea), StackR(0.f), 8, 401 + V * 17, -50.f, 25.f, FMath::Clamp(S, 0.6f, 1.3f));
			}
			if (!bMade)
			{
				B.M.Lathe(FVector(0, 0, G - 100.f), FVector::UpVector, Top - G + 100.f, { FVector(0.f, 600.f, 540.f), FVector(0.5f, 460.f, 420.f), FVector(1.f, 330.f, 300.f) }, 14, OcSRGB(0xC9, 0xA4, 0x6A) * 0.48f, 0.9f, 0.f, float(V + 2));
				for (int32 b = 0; b < 4; ++b) B.Box(FVector(0, 0, (G + Top) * 0.5f), FVector(460.f, 220.f, (Top - G) * 0.5f), FRotator(0.f, b * 45.f, 0.f));
			}
			for (int32 k = 0; k < int32(H / 150.f) - 1; ++k)
			{
				const float Zk = Sea + 80.f + k * 150.f;
				const FVector Lp = FRotator(0.f, -50.f + k * 18.f, 0.f).RotateVector(FVector(bMade ? StackR(Zk - Sea) + 45.f : 560.f - k * 15.f, 0, Zk));
				B.K.Add(OcLime(0.9f), FVector(140.f, 120.f, 36.f), Lp, FRotator(0.f, -50.f + k * 18.f, 0.f));
				B.Box(Lp, FVector(70.f, 60.f, 18.f), FRotator(0.f, -50.f + k * 18.f, 0.f));
			}
			// (the made stack's top is broken: the sea-pinks' turf is tussocks on it, OcTurfTop)
			if (!bMade)
			{
				B.K.Add(FSurf::Cloth(OcSRGB(0x8F, 0xA6, 0x5A) * 0.45f), FVector(600.f, 600.f, 30.f), FVector(0, 0, Top), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
				B.Box(FVector(0, 0, Top), FVector(300.f, 300.f, 15.f));
			}
			B.Loop(TEXT("ocean.gull_colony"), FVector(0, 0, Top + 200.f));
			return true;
		}
		if (K == TEXT("cleaning_station"))
		{
			// A coral bommie where Reefjaws circle slowly to be cleaned (real cleaner-fish stations): a big brain coral
			// mound with small cleaner shrimp-red flecks.
			OcCoralHead(B, FVector(0, 0, G), 3.f + V, 1, 3);
			for (int32 c = 0; c < 10; ++c) OcCoralHead(B, FVector((B.Rand(c) - 0.5f) * 900.f, (B.Rand(c + 4) - 0.5f) * 900.f, G), 0.6f + 0.6f * B.Rand(c), c % 6, c + 21);
			for (int32 f = 0; f < 16; ++f) B.K.Add(FSurf::Lit(OcSRGB(0xE8, 0x50, 0x40), 0.3f), FVector(6.f, 3.f, 2.f), FVector((B.Rand(f) - 0.5f) * 300.f, (B.Rand(f + 3) - 0.5f) * 300.f, G + 160.f + 80.f * B.Rand(f + 8)));
			return true;
		}
		return false;
	}
}
