// The catacombs under the grave fields (cooks/biome-graveyard.md 2.5; build-biome-graveyard.md 2.7): the Mourners' old
// limestone quarry, its worked-out galleries stacked with the bones carried down when the surface graves filled. Three
// levels: L1 the Crypt Gates (family vaults, niche walls, the Watchers' Vault), L2 the Ossuary (galleries walled with
// skulls, bone chapels, a sunken river), L3 the Old Quarry and Cisterns (pick-marked halls, the Brood Gallery, the
// Starfall Pit, the three flooded cisterns). Every room has one idea. Built from one stone kit on every machine:
// flagstone floors, coursed limestone walls with door gaps where the galleries come in, barrel vaults ribbed every 2 m,
// candles in wall niches (the only light the Mourners left; the world lights them always: it's always night below).
// Data/graveyard.json "catacombs" (rooms and links) is the layout; the generator kept every ceiling under chalk.

#include "WRGraveWorld.h"
#include "WRGraveLook.h"
#include "WRGraveTypes.h"
#include "Components/BoxComponent.h"

using namespace WRGraveLook;

namespace WRGraveCatacombsImpl
{
	const float WallT = 60.f;

	/** The door gaps in a room's walls: where each link that ends in it leaves its box. Local to the room (+X along W).
	 *  Wall 0 +X, 1 -X, 2 +Y, 3 -Y; for a round room, Pos is the angle (degrees). */
	struct FGap { int32 Wall = 0; float Pos = 0.f, Half = 160.f; float Floor = 0.f; float BandLo = 0.f, BandHi = 0.f; };

	TArray<FGap> Gaps(const FWRGraveData::FRoom& R)
	{
		TArray<FGap> Out;
		const FWRGraveData& D = FWRGraveData::Get();
		const FTransform T(FRotator(0.f, R.Yaw, 0.f), R.At);
		const float HX = R.W * 0.5f, HY = R.bRound ? R.W * 0.5f : R.L * 0.5f;
		for (const FWRGraveData::FLink& L : D.Links)
		{
			if (L.Points.Num() < 2) continue;
			// Which end is in this room (kit stubs end at the room's middle; corridors at both rooms' middles).
			for (int32 End = 0; End < 2; ++End)
			{
				const FVector In = End == 0 ? L.Points[0] : L.Points.Last();
				const FVector LocIn = T.InverseTransformPosition(In);
				const bool bInside = R.bRound ? FVector2D(LocIn.X, LocIn.Y).Size() < HX + 10.f : FMath::Abs(LocIn.X) < HX + 10.f && FMath::Abs(LocIn.Y) < HY + 10.f;
				if (!bInside || FMath::Abs(LocIn.Z) > 600.f) continue;
				// Walk outward to the first point outside, then the crossing.
				for (int32 k = 1; k < L.Points.Num(); ++k)
				{
					const FVector P = T.InverseTransformPosition(End == 0 ? L.Points[k] : L.Points[L.Points.Num() - 1 - k]);
					const bool bOut = R.bRound ? FVector2D(P.X, P.Y).Size() > HX : FMath::Abs(P.X) > HX || FMath::Abs(P.Y) > HY;
					if (!bOut) continue;
					FGap G;
					G.Half = L.Width * 0.5f + 30.f;
					G.Floor = P.Z;
					if (R.bRound) { G.Wall = 0; G.Pos = FMath::RadiansToDegrees(FMath::Atan2(P.Y, P.X)); }
					else if (D.bMapFile)
					{
						// (slice 8, the round island: the map turned rooms against their galleries, which leave at a slant,
						// often near a corner. The door is where the gallery's floor really crosses the wall, no wider than
						// the gallery there (its walls overlap the jambs), so no slit opens beside it onto the dark behind
						// the wall; the gallery itself is cut at the same wall, Link.)
						const FVector Q = T.InverseTransformPosition(End == 0 ? L.Points[k - 1] : L.Points[L.Points.Num() - k]);
						FVector2D Inside(Q.X, Q.Y), Cross(P.X, P.Y);
						for (int32 s = 0; s < 14; ++s)
						{
							const FVector2D Mid = (Inside + Cross) * 0.5f;
							if (FMath::Abs(Mid.X) <= HX && FMath::Abs(Mid.Y) <= HY) Inside = Mid; else Cross = Mid;
						}
						const FVector2D Dv = FVector2D(P.X - Q.X, P.Y - Q.Y).GetSafeNormal();
						const bool bXWall = FMath::Abs(Cross.X) - HX > FMath::Abs(Cross.Y) - HY;
						G.Wall = bXWall ? (Cross.X > 0.f ? 0 : 1) : (Cross.Y > 0.f ? 2 : 3);
						const float Along = bXWall ? HY : HX, C = float(bXWall ? Cross.Y : Cross.X);
						const float Foot = (L.Width * 0.5f + 25.f) / FMath::Max(0.3f, float(FMath::Abs(bXWall ? Dv.X : Dv.Y)));
						const float Lo = FMath::Max(-Along + 40.f, C - Foot), Hi = FMath::Min(Along - 40.f, C + Foot);
						// (a wall narrower than the door, a corridor room's end: the clamp's bounds crossed and the door stood
						// off its gallery, the gallery's far side open onto the dark past the room's corner. Its door is then
						// the gallery's band within the wall, and the wall runs on past the corner to close the band's rest:
						// BandLo / BandHi, Room.)
						const float Lim = FMath::Max(0.f, Along - G.Half);
						G.Pos = FMath::Clamp(C, -Lim, Lim);
						G.BandLo = C - Foot;
						G.BandHi = C + Foot;
						if (Along - 40.f < G.Half && Hi - Lo > 40.f) { G.Pos = (Lo + Hi) * 0.5f; G.Half = (Hi - Lo) * 0.5f; }
						else if (Hi - Lo > 120.f)
						{
							const float Lo2 = FMath::Max(Lo, G.Pos - G.Half), Hi2 = FMath::Min(Hi, G.Pos + G.Half);
							if (Hi2 - Lo2 > 120.f) { G.Pos = (Lo2 + Hi2) * 0.5f; G.Half = (Hi2 - Lo2) * 0.5f; }
						}
					}
					else
					{
						const float Tx = FMath::Abs(P.X) - HX, Ty = FMath::Abs(P.Y) - HY;
						if (Tx > Ty) { G.Wall = P.X > 0.f ? 0 : 1; G.Pos = FMath::Clamp(P.Y, -HY + G.Half, HY - G.Half); }
						else { G.Wall = P.Y > 0.f ? 2 : 3; G.Pos = FMath::Clamp(P.X, -HX + G.Half, HX - G.Half); }
					}
					Out.Add(G);
					break;
				}
			}
		}
		// (slice 8, the round island: a crypt's level passage comes in at its door, FWRGraveData::FCrypt::Door, the map
		// having moved the room off its stair's line. On the Old Island the door is unset: as before.)
		for (const FWRGraveData::FCrypt& C : D.Crypts)
		{
			if (C.Room != R.Id || C.Door.IsZero()) continue;
			const FVector P = T.InverseTransformPosition(C.Door);
			FGap G;
			G.Half = 160.f;
			G.Floor = 0.f;
			if (R.bRound) { G.Wall = 0; G.Pos = FMath::RadiansToDegrees(FMath::Atan2(P.Y, P.X)); }
			else
			{
				const float Tx = FMath::Abs(P.X) - HX, Ty = FMath::Abs(P.Y) - HY;
				if (Tx > Ty) { G.Wall = P.X > 0.f ? 0 : 1; G.Pos = FMath::Clamp(float(P.Y), -HY + G.Half, HY - G.Half); }
				else { G.Wall = P.Y > 0.f ? 2 : 3; G.Pos = FMath::Clamp(float(P.X), -HX + G.Half, HX - G.Half); }
			}
			Out.Add(G);
		}
		return Out;
	}

	/** Coursed limestone wall from A to B (local floor points), H tall, its gaps (positions along it from A, half widths)
	 *  left open with a lintel over each; collision on the solid parts. Faces Inward (+1: the room's inside on the left). */
	void WallRun(FBuild& B, const FVector& A, const FVector& E, float H, TArray<TPair<float, float>> GapsAlong, int32 Salt, bool bQuarry = false)
	{
		const FVector D = E - A;
		const float Len = D.Size2D();
		if (Len < 10.f) return;
		const FVector U = FVector(D.X, D.Y, 0.f) / Len;
		const FRotator R(0.f, FMath::RadiansToDegrees(FMath::Atan2(U.Y, U.X)), 0.f);
		GapsAlong.Sort([](const TPair<float, float>& X, const TPair<float, float>& Y) { return X.Key < Y.Key; });
		float From = 0.f;
		const auto Solid = [&](float S0, float S1)
		{
			if (S1 - S0 < 5.f) return;
			const FVector Mid = A + U * ((S0 + S1) * 0.5f);
			// Courses of 60 cm with staggered joints (blocks 80-140 cm long); quarry walls are one face with pick marks.
			if (bQuarry)
			{
				B.K.Add(Limestone(0.8f + 0.1f * B.Rand(Salt)), FVector(S1 - S0, WallT, H), Mid + FVector(0, 0, H * 0.5f), R);
				for (float S = S0 + 40.f; S < S1; S += 70.f) B.K.Add(Limestone(0.65f), FVector(3.f, 2.f, 40.f + 30.f * B.Rand(Salt + int32(S))), A + U * S + FVector(0, 0, 60.f + (H - 120.f) * B.Rand(Salt + int32(S) + 3)) - R.RotateVector(FVector(0.f, WallT * 0.5f + 1.f, 0.f)), R + FRotator(0.f, 0.f, 20.f));
			}
			else
			{
				// (look round 4: the joints went through the wall, and seen along one, edge on at eye height, a bright line
				// crossed every coursed wall: the dark behind it is the ground's culled underside, the sky. A slab inside the
				// wall, 8 cm back from either face, closes them: a joint is a shadowed groove.)
				B.K.Add(Limestone(0.5f), FVector(S1 - S0, WallT - 16.f, H), Mid + FVector(0, 0, H * 0.5f), R);
				int32 Course = 0;
				for (float Z = 0.f; Z < H - 1.f; Z += 60.f, ++Course)
				{
					const float Ch = FMath::Min(60.f, H - Z);
					// (the first course stands 2 cm into the floor: its 1 cm joint over the flags drew a lit line along the foot of
					// every wall, the light on the backing behind it)
					const float Zb = Course == 0 ? -2.f : Z + 1.f, Hc = Z + Ch - 1.f - Zb;
					float S = S0 + (Course % 2) * 40.f;
					if (Course % 2) B.K.Add(Limestone(0.75f + 0.15f * B.Rand(Salt + Course)), FVector(40.f, WallT, Hc), A + U * (S0 + 20.f) + FVector(0, 0, Zb + Hc * 0.5f), R);
					while (S < S1 - 1.f)
					{
						const float L = FMath::Min(S1 - S, 80.f + 60.f * B.Rand(Salt + int32(S) + Course * 97));
						B.K.Add(Limestone(0.72f + 0.2f * B.Rand(Salt + int32(S * 3) + Course)), FVector(L - 2.f, WallT, Hc), A + U * (S + L * 0.5f) + FVector(0, 0, Zb + Hc * 0.5f), R);
						S += L;
					}
				}
			}
			B.Box(Mid + FVector(0, 0, H * 0.5f), FVector((S1 - S0) * 0.5f, WallT * 0.5f, H * 0.5f), R);
		};
		for (const TPair<float, float>& G : GapsAlong)
		{
			Solid(From, G.Key - G.Value);
			// The lintel over the doorway (doors are 2.6 m high), the wall above it.
			const FVector Mid = A + U * G.Key;
			if (H > 280.f)
			{
				B.K.Add(Limestone(0.9f), FVector(G.Value * 2.f + 40.f, WallT + 10.f, 30.f), Mid + FVector(0, 0, 275.f), R);
				B.K.Add(Limestone(0.75f), FVector(G.Value * 2.f, WallT, H - 290.f), Mid + FVector(0, 0, 290.f + (H - 290.f) * 0.5f), R);
				B.Box(Mid + FVector(0, 0, 290.f + (H - 290.f) * 0.5f), FVector(G.Value, WallT * 0.5f, (H - 290.f) * 0.5f), R);
			}
			From = G.Key + G.Value;
		}
		Solid(From, Len);
	}

	/** A floor of flags over a rectangle (or a disc), and its collision; a ceiling slab (collision) and the vault's ribs. */
	void FloorAndRoof(FBuild& B, float HX, float HY, float H, bool bRound, bool bVault, int32 Salt, bool bQuarry = false, bool bRoof = true)
	{
		// (round 2: the flags were 2 m squares from the room's edge, so a room 3 m across had a metre strip with no floor
		// along one wall, and the joints between them showed the sky through the ground's hole: a white strip and white
		// lines under D2's gallery. Now as many flags each way as fit, each sized to fill, on a dark bedding.)
		const int32 Nx = FMath::Max(1, FMath::RoundToInt(2.f * HX / 200.f)), Ny = FMath::Max(1, FMath::RoundToInt(2.f * HY / 200.f));
		const float Sx = 2.f * HX / Nx, Sy = 2.f * HY / Ny;
		for (int32 ix = 0; ix < Nx; ++ix)
		{
			for (int32 iy = 0; iy < Ny; ++iy)
			{
				const float X = -HX + Sx * (ix + 0.5f), Y = -HY + Sy * (iy + 0.5f);
				if (bRound && FVector2D(X, Y).Size() > HX - 40.f) continue;
				B.K.Add(bQuarry ? Limestone(0.6f + 0.15f * B.Rand(Salt + int32(X + Y * 3))) : Limestone(0.7f + 0.18f * B.Rand(Salt + int32(X * 3 + Y))), FVector(Sx - 6.f, Sy - 6.f, 10.f), FVector(X, Y, -5.f), FRotator(0.f, bQuarry ? 0.f : 2.f * (B.Rand(Salt + int32(X - Y)) - 0.5f), 0.f));
			}
		}
		B.K.Add(Limestone(0.3f), FVector(HX * 2.f + WallT, bRound ? HX * 2.f + WallT : HY * 2.f + WallT, 12.f), FVector(0.f, 0.f, -14.f), FRotator::ZeroRotator, bRound ? EWRLookMesh::Cylinder : EWRLookMesh::Cube);
		B.Box(FVector(0, 0, -30.f), FVector(HX + WallT, HY + WallT, 25.f));
		// The ceiling: a slab of chalk (dark, unlit side) and, under it, the vault. (Not over a shaft that goes on up, the
		// Starfall Pit's: its own walls and plug close it.)
		if (bRoof)
		{
			B.K.Add(Limestone(0.45f), FVector(HX * 2.f + WallT * 2.f, HY * 2.f + WallT * 2.f, 40.f), FVector(0, 0, H + 20.f));
			B.Box(FVector(0, 0, H + 30.f), FVector(HX + WallT, HY + WallT, 30.f));
		}
		if (bVault)
		{
			// Transverse ribs every 2 m across the short span.
			const bool bAlongX = HX >= HY;
			const float Span = bAlongX ? HY : HX, Long = bAlongX ? HX : HY;
			for (float S = -Long + 100.f; S < Long; S += 200.f)
			{
				for (int32 v = 0; v < 7; ++v)
				{
					const float A0 = PI * v / 7.f, A1 = PI * (v + 1) / 7.f, Am = (A0 + A1) * 0.5f;
					const float Rise = FMath::Min(Span * 0.5f, 120.f);
					const FVector Pt = bAlongX ? FVector(S, -FMath::Cos(Am) * Span, H - Rise + FMath::Sin(Am) * Rise) : FVector(-FMath::Cos(Am) * Span, S, H - Rise + FMath::Sin(Am) * Rise);
					const float Chord = 2.f * Span * FMath::Sin((A1 - A0) * 0.5f);
					B.K.Add(Limestone(0.8f), FVector(Chord, 26.f, 22.f), Pt, (FRotationMatrix::MakeFromXZ(bAlongX ? FVector(0.f, FMath::Sin(Am), FMath::Cos(Am) * Rise / Span) : FVector(FMath::Sin(Am), 0.f, FMath::Cos(Am) * Rise / Span), FVector::UpVector).Rotator()));
				}
			}
		}
	}

	/** A light under the ground (look round 4): the build's lamp, drawn only within 50 m (a hundred and more candles burn
	 *  under the downs, all day; none is seen from further through the rock). */
	void UnderLamp(FBuild& B, const FVector& At, const FLinearColor& Colour, float Power, float Radius)
	{
		B.Lamp(At, Colour, Power, Radius);
		if (B.bServer || B.Act->NightLights.Num() == 0) return;
		if (UPointLightComponent* L = B.Act->NightLights.Last())
		{
			L->MaxDrawDistance = 5000.f;
			L->MaxDistanceFadeRange = 1500.f;
			L->MarkRenderStateDirty();
		}
	}

	/** A candle in a wall niche (the Mourners lit the way): a small recess and a lit stub; a lamp now and then. */
	void NicheCandle(FBuild& B, const FVector& At, const FRotator& Facing, bool bLamp, float Power = 700.f, float Radius = 900.f)
	{
		B.K.Add(Black(0.4f), FVector(18.f, 26.f, 30.f), At, Facing);
		B.K.Add(Wax(1.f), FVector(5.f, 5.f, 12.f), At + FVector(0, 0, -6.f), Facing, EWRLookMesh::Cylinder);
		B.K.Add(WRGraveLook::Candle(6.f), FVector(2.5f, 2.5f, 5.f), At + FVector(0, 0, 3.f), Facing, EWRLookMesh::Cone);
		// Wax run down the niche's sill.
		B.K.Add(Wax(0.9f), FVector(14.f, 10.f, 3.f), At + FVector(0, 0, -14.f), Facing);
		if (bLamp) UnderLamp(B, At + Facing.Vector() * 30.f, CandleC(), Power, Radius);
	}

	/** An iron candle stand (look round 4: the deep rooms' ideas stood in the dark, one corner candle each): a foot, a stem
	 *  H tall, a bar with three candles guttered down to stubs, wax heaped at the foot; its light. */
	void CandleStand(FBuild& B, const FVector& Base, float Yaw, float H, int32 Salt, float Power = 1200.f, float Radius = 900.f)
	{
		const FRotator R(0.f, Yaw, 0.f);
		B.K.Add(Iron(), FVector(34.f, 34.f, 5.f), Base + FVector(0, 0, 2.5f), R, EWRLookMesh::Cylinder);
		B.K.Add(Iron(), FVector(5.f, 5.f, H), Base + FVector(0, 0, H * 0.5f), R, EWRLookMesh::Cylinder);
		B.K.Add(Iron(), FVector(5.f, 56.f, 4.f), Base + FVector(0, 0, H), R);
		for (int32 c = -1; c <= 1; ++c)
		{
			const FVector Cup = Base + R.RotateVector(FVector(0.f, c * 26.f, H + 4.f));
			const float Stub = 6.f + 10.f * B.Rand(Salt + c * 7);
			B.K.Add(Iron(), FVector(10.f, 10.f, 3.f), Cup, R, EWRLookMesh::Cylinder);
			B.K.Add(Wax(1.f), FVector(5.f, 5.f, Stub), Cup + FVector(0, 0, 1.5f + Stub * 0.5f), R, EWRLookMesh::Cylinder);
			B.K.Add(WRGraveLook::Candle(6.f), FVector(2.5f, 2.5f, 5.f), Cup + FVector(0, 0, 4.f + Stub), R, EWRLookMesh::Cone);
			B.K.Add(Wax(0.9f), FVector(3.f, 3.f, 8.f + 6.f * B.Rand(Salt + c)), Cup + FVector(4.f, 0.f, -3.f), R, EWRLookMesh::Cylinder);
		}
		B.K.Add(Wax(0.85f), FVector(26.f, 22.f, 4.f), Base + FVector(8.f, 4.f, 2.f), R + FRotator(0.f, 30.f, 0.f), EWRLookMesh::Cylinder);
		B.Box(Base + FVector(0, 0, H * 0.5f), FVector(8.f, 8.f, H * 0.5f), R);
		UnderLamp(B, Base + FVector(0, 0, H + 30.f), CandleC(), Power, Radius);
	}

	/** A lantern hung on a chain from the vault at Top (look round 4: over the sorting tables, by the quarry's face). */
	void HangingLantern(FBuild& B, const FVector& At, float Top, float Power = 1000.f, float Radius = 750.f)
	{
		B.K.Rod(Iron(), At + FVector(0, 0, 22.f), FVector(At.X, At.Y, Top), 1.2f);
		B.K.Add(Iron(), FVector(22.f, 22.f, 3.f), At + FVector(0, 0, 20.f));
		B.K.Add(Iron(), FVector(22.f, 22.f, 3.f), At + FVector(0, 0, -16.f));
		for (int32 p = 0; p < 4; ++p) B.K.Add(Iron(), FVector(2.f, 2.f, 36.f), At + FRotator(0.f, 45.f + 90.f * p, 0.f).Vector() * 14.f);
		B.K.Add(Wax(1.f), FVector(6.f, 6.f, 14.f), At + FVector(0, 0, -7.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		B.K.Add(WRGraveLook::Candle(7.f), FVector(3.f, 3.f, 6.f), At + FVector(0, 0, 3.f), FRotator::ZeroRotator, EWRLookMesh::Cone);
		UnderLamp(B, At + FVector(0, 0, -10.f), CandleC(), Power, Radius);
	}

	/** A loculus niche wall: rows of 0.5 m niches along a wall run (A to B, inside face toward Inside), Rows high,
	 *  each with Fill: 0 empty, 1 bones, 2 a lantern lit, 3 a coffin end. None across a door in the run: Doors, the room's
	 *  gaps, those on wall Wall (a wall along X: a gap's Pos is its X). */
	void Niches(FBuild& B, const FVector& A, const FVector& E, const FVector& Inside, int32 Rows, int32 Fill, int32 Salt, float Every = 120.f, const TArray<FGap>* Doors = nullptr, int32 Wall = -1)
	{
		const float Len = float(FVector::Dist2D(A, E));
		const FVector U = (E - A).GetSafeNormal2D();
		const FRotator Face = Inside.Rotation();
		for (float S = 60.f; S < Len - 40.f; S += Every)
		{
			// (look round 4: the rows ran on across the doors, C2's niches stood in the doorway to K104, free-standing in the
			// gap with the stub behind them)
			bool bDoor = false;
			if (Doors) for (const FGap& Gp : *Doors) bDoor |= Gp.Wall == Wall && FMath::Abs(float((A + U * S).X) - Gp.Pos) < Gp.Half + 55.f;
			if (bDoor) continue;
			for (int32 r = 0; r < Rows; ++r)
			{
				const FVector C = A + U * S + Inside * 2.f + FVector(0, 0, 50.f + r * 62.f);
				// (look round 4: the dark of the niche was turned a quarter round, 90 cm out into the room and 10 along the wall:
				// the niche walls were rows of black blocks jutting into the gallery. Now its dark lies in the wall's face, a
				// shelf under it (the bones lie on it), a hood stone over the top row's.)
				B.K.Add(Black(0.35f), FVector(10.f, 90.f, 46.f), C, Face);
				B.K.Add(Limestone(0.7f + 0.12f * B.Rand(Salt + int32(S) + r * 13)), FVector(30.f, 102.f, 6.f), C + Inside * 13.f + FVector(0, 0, -26.f), Face);
				if (r == Rows - 1) B.K.Add(Limestone(0.62f + 0.1f * B.Rand(Salt + int32(S) * 7 + r)), FVector(14.f, 102.f, 5.f), C + Inside * 6.f + FVector(0, 0, 25.5f), Face);
				const int32 What = Fill == 1 ? (B.Rand(Salt + int32(S) + r) < 0.7f ? 1 : 0) : Fill;
				if (What == 1)
				{
					if (B.Rand(Salt + int32(S) * 3 + r) < 0.5f) Skull(B, C + Inside * 12.f + FVector(0, 0, -12.f), 0.8f, Face.Yaw, BoneC());
					else LongBone(B, C + Inside * 10.f + U * -30.f + FVector(0, 0, -16.f), C + Inside * 10.f + U * 30.f + FVector(0, 0, -16.f), 1.8f, BoneC());
				}
				else if (What == 2)
				{
					B.K.Add(Paper(0.9f), FVector(14.f, 14.f, 18.f), C + Inside * 12.f + FVector(0, 0, -12.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
					// (a soft glow: at 3 every lantern down C2 burned a blown white can in the dark)
					B.K.Add(GraveLight(1.4f), FVector(15.f, 15.f, 18.f), C + Inside * 12.f + FVector(0, 0, -12.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
				}
				else if (What == 3) B.K.Add(OldWood(0.6f), FVector(6.f, 50.f, 38.f), C + Inside * 10.f, Face);
			}
		}
	}

	/** A skull band (the ossuary's hagues): a course of skulls between two courses of long-bone ends, along a wall run. */
	void SkullBand(FBuild& B, const FVector& A, const FVector& E, const FVector& Inside, float Z, int32 Salt)
	{
		const float Len = float(FVector::Dist2D(A, E));
		const FVector U = (E - A).GetSafeNormal2D();
		const float Yaw = Inside.Rotation().Yaw;
		for (float S = 20.f; S < Len - 10.f; S += 22.f)
		{
			const FVector P = A + U * S + Inside * 6.f + FVector(0, 0, Z);
			Skull(B, P, 1.05f, Yaw, BoneC() * (0.85f + 0.2f * B.Rand(Salt + int32(S))));
			B.K.Disc(Bone(0.9f), P + FVector(0, 0, -22.f), Inside, 8.f, 6.f);
			B.K.Disc(Bone(0.9f), P + FVector(0, 0, 22.f), Inside, 8.f, 6.f);
		}
	}

	/** A spiral stair in a round shaft from Top down to Bottom (local Z): the Draught Stair, the Quarry Stair, the
	 *  chapel crypt's. Steps wind round a newel, 20 degrees and 30 cm a step, the shaft's wall with door gaps. */
	void Spiral(FBuild& B, float Top, float Bottom, float R, const TArray<FGap>& TopGaps, const TArray<FGap>& BottomGaps, int32 Salt, bool bHoused = false)
	{
		// bHoused: its head comes up through the ground into a house (the chapel crypt's): the shaft's wall stops at the
		// ground and nothing roofs it (the house's walls and roof stand round and over it; carried 3 m on up, the ring
		// came out through the house's roof).
		const float WallTop = bHoused ? Top : Top + 300.f;
		const float Newel = 45.f;
		const int32 Steps = FMath::Max(4, FMath::CeilToInt((Top - Bottom) / 30.f));
		for (int32 s = 0; s < Steps; ++s)
		{
			const float Ang = 20.f * s;
			const float Z = Top - 30.f * (s + 1);
			const FVector Mid = FRotator(0.f, Ang, 0.f).Vector() * ((Newel + R) * 0.5f);
			B.K.Add(Limestone(0.75f + 0.15f * B.Rand(Salt + s)), FVector(R - Newel, 70.f + R * 0.18f, 30.f), Mid + FVector(0, 0, Z - 15.f), FRotator(0.f, Ang + 0.f, 0.f) + FRotator(0.f, 0.f, 0.f));
			B.Box(Mid + FVector(0, 0, Z - 15.f), FVector((R - Newel) * 0.5f, 35.f + R * 0.09f, 15.f), FRotator(0.f, Ang, 0.f));
		}
		const float NewelTop = bHoused ? Top + 100.f : Top + 300.f;
		B.K.Add(Limestone(0.85f), FVector(Newel * 2.f, Newel * 2.f, NewelTop - Bottom), FVector(0, 0, (NewelTop + Bottom) * 0.5f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		B.Box(FVector(0, 0, (NewelTop + Bottom) * 0.5f), FVector(Newel, Newel, (NewelTop - Bottom) * 0.5f));
		// The shaft's wall: a ring of blocks in bands, open where the galleries come in at the top and the bottom.
		const int32 Ring = 18;
		for (float Z = Bottom; Z < WallTop - (bHoused ? 1.f : 0.f); Z += 300.f)
		{
			// (a housed shaft's last band no higher than the ground)
			const float Hb = bHoused ? FMath::Min(300.f, WallTop - Z) : 300.f;
			for (int32 k = 0; k < Ring; ++k)
			{
				const float Ang = 360.f * (k + 0.5f) / Ring;
				bool bOpen = false;
				for (const FGap& G : (Z < Bottom + 290.f ? BottomGaps : Z > Top - 10.f ? TopGaps : TArray<FGap>())) bOpen |= FMath::Abs(FMath::FindDeltaAngleDegrees(Ang, G.Pos)) < 18.f;
				if (bOpen) continue;
				const FVector Dir = FRotator(0.f, Ang, 0.f).Vector();
				const float Chord = 2.f * (R + WallT * 0.5f) * FMath::Sin(PI / Ring) + 4.f;
				// (look round 4: a band 2 cm short of the next left a slit round the shaft every 3 m, a bright ring onto the
				// sky through the ground's culled underside; the bands now overlap)
				B.K.Add(Limestone(0.7f + 0.15f * B.Rand(Salt + k + int32(Z))), FVector(WallT, Chord, Hb + 2.f), Dir * (R + WallT * 0.5f) + FVector(0, 0, Z + Hb * 0.5f), FRotator(0.f, Ang, 0.f));
				B.Box(Dir * (R + WallT * 0.5f) + FVector(0, 0, Z + Hb * 0.5f), FVector(WallT * 0.5f, Chord * 0.5f, Hb * 0.5f), FRotator(0.f, Ang, 0.f));
				if (k % 6 == 0 && FMath::Fmod(Z - Bottom, 900.f) < 1.f && (!bHoused || Z + 160.f < WallTop)) NicheCandle(B, Dir * (R - 4.f) + FVector(0, 0, Z + 160.f), FRotator(0.f, Ang + 180.f, 0.f), k == 0);
			}
		}
		if (!bHoused)
		{
			B.K.Add(Limestone(0.45f), FVector(R * 2.f + 120.f, R * 2.f + 120.f, 40.f), FVector(0, 0, Top + 320.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			B.Box(FVector(0, 0, Top + 330.f), FVector(R + 60.f, R + 60.f, 30.f));
		}
		B.Box(FVector(0, 0, Bottom - 30.f), FVector(R + 60.f, R + 60.f, 25.f));
	}

	/** Where a kit stub leaves its gallery (look round 4): the nearest point on a main gallery's line to the stub's first
	 *  point (within 3 m across and 2 m of its floor), and the way out to that gallery's wall from there (its half width;
	 *  a corridor room's, where the stub leaves one: the galleries' stretch inside it is the room's). The gallery, or none. */
	const FWRGraveData::FLink* StubFoot(const FWRGraveData& D, const FWRGraveData::FLink& S, FVector& Foot, float& Half, const FWRGraveData::FRoom** InRoom = nullptr)
	{
		if (S.Points.Num() < 2) return nullptr;
		const FVector St = S.Points[0], Dir = (S.Points.Last() - St).GetSafeNormal2D();
		const FWRGraveData::FLink* Main = nullptr;
		float Best = 300.f;
		for (const FWRGraveData::FLink& L : D.Links)
		{
			if (L.bStub) continue;
			for (int32 i = 0; i + 1 < L.Points.Num(); ++i)
			{
				const FVector& A = L.Points[i];
				const FVector& E = L.Points[i + 1];
				if (FMath::Abs(A.X - St.X) > 1500.f || FMath::Abs(A.Y - St.Y) > 1500.f) continue;
				const FVector2D Ab(E.X - A.X, E.Y - A.Y);
				const float L2 = float(Ab.SizeSquared());
				const float T = L2 > 1.f ? FMath::Clamp(float(FVector2D::DotProduct(FVector2D(St.X - A.X, St.Y - A.Y), Ab)) / L2, 0.f, 1.f) : 0.f;
				const FVector P = FMath::Lerp(A, E, T);
				const float Dd = float(FVector::Dist2D(P, St));
				if (Dd < Best && FMath::Abs(P.Z - St.Z) < 200.f) { Best = Dd; Main = &L; Foot = P; }
			}
		}
		if (!Main) return nullptr;
		Half = Main->Width * 0.5f;
		for (const FWRGraveData::FRoom& R : D.Rooms)
		{
			const FVector Up(0.f, 0.f, 50.f);
			if (R.bSpiral || R.bRamp || R.Id == S.A || !R.Contains(Foot + Up)) continue;
			float In = 0.f, Out = 2000.f;
			for (int32 s = 0; s < 14; ++s) { const float Mid = (In + Out) * 0.5f; (R.Contains(Foot + Dir * Mid + Up) ? In : Out) = Mid; }
			Half = Out;
			if (InRoom) *InRoom = &R;
			break;
		}
		return Main;
	}
}

namespace WRGraveCatacombs
{
	using namespace WRGraveCatacombsImpl;

	void Room(FBuild& B, AWRGraveScenery* A)
	{
		const FWRGraveData& D = FWRGraveData::Get();
		if (!D.Rooms.IsValidIndex(A->Index)) return;
		const FWRGraveData::FRoom& R = D.Rooms[A->Index];
		const FName K = R.Kind;
		const int32 Salt = A->Index * 131;
		const TArray<FGap> G = Gaps(R);
		const bool bQuarry = R.Level == 3;
		if (R.bSpiral)
		{
			// The Draught Stair (C3, L1 to L2) and the Quarry Stair (Q1, L2 to L3): the gaps at the top and the bottom.
			TArray<FGap> Top, Bot;
			for (const FGap& Gp : G) (FMath::Abs(Gp.Floor) < 300.f ? Top : Bot).Add(Gp);
			// Links to the bottom level attach at the bottom point: find them by their floor height.
			Top.Reset(); Bot.Reset();
			for (const FWRGraveData::FLink& L : D.Links)
			{
				if (L.Points.Num() < 2) continue;
				const bool bA = L.A == R.Id, bB = L.B == R.Id;
				if (!bA && !bB) continue;
				const FVector In = bA ? L.Points[0] : L.Points.Last();
				const FVector Out = bA ? L.Points[FMath::Min(3, L.Points.Num() - 1)] : L.Points[FMath::Max(0, L.Points.Num() - 4)];
				FGap Gp;
				const FVector Lo = B.Local(Out);
				Gp.Pos = FMath::RadiansToDegrees(FMath::Atan2(Lo.Y, Lo.X));
				(FMath::Abs(B.Local(In).Z) < 200.f ? Top : Bot).Add(Gp);
			}
			Spiral(B, 0.f, R.Bottom - R.At.Z, FMath::Max(200.f, R.W * 0.5f - 40.f), Top, Bot, Salt, K == TEXT("crypt_stair"));
			return;
		}
		const float HX = R.W * 0.5f, HY = R.bRound ? R.W * 0.5f : R.L * 0.5f, H = R.H;
		FloorAndRoof(B, HX, HY, H, R.bRound, !R.bRound && FMath::Min(HX, HY) < 700.f, Salt, bQuarry, K != TEXT("starfall_pit"));
		// Walls with their door gaps.
		if (R.bRound)
		{
			// (look round 3: a door's whole segment was left open to the vault, a slot 5 m wide and 14 m high in the
			// Chandelier Hall onto the dark round it, the sky through the ground's underside showing in it. Now as the
			// straight walls' doors: the gallery's width, jambs to the segment's ends, a lintel, the wall above.)
			const int32 N = FMath::Clamp(int32(R.W / 160.f), 16, 48);
			const float Rm = HX + WallT * 0.5f, Seg = 360.f / N;
			const auto Piece = [&](float A0, float A1, float Z0, float Z1, float Tone)
			{
				if (A1 - A0 < 0.2f || Z1 - Z0 < 5.f) return;
				const float Am = (A0 + A1) * 0.5f;
				const float Chord = 2.f * Rm * FMath::Sin(FMath::DegreesToRadians(A1 - A0) * 0.5f) + 4.f;
				const FVector C = FRotator(0.f, Am, 0.f).Vector() * Rm + FVector(0, 0, (Z0 + Z1) * 0.5f);
				B.K.Add(Limestone(Tone), FVector(WallT, Chord, Z1 - Z0), C, FRotator(0.f, Am, 0.f));
				B.Box(C, FVector(WallT * 0.5f, Chord * 0.5f, (Z1 - Z0) * 0.5f), FRotator(0.f, Am, 0.f));
			};
			for (int32 k = 0; k < N; ++k)
			{
				const float A0 = Seg * k, A1 = A0 + Seg, Tone = 0.72f + 0.15f * B.Rand(Salt + k);
				const FGap* Door = nullptr;
				float D0 = 0.f, D1 = 0.f;
				for (const FGap& Gp : G)
				{
					const float Half = FMath::RadiansToDegrees(Gp.Half / HX), C = A0 + Seg * 0.5f + FMath::FindDeltaAngleDegrees(A0 + Seg * 0.5f, Gp.Pos);
					if (C + Half > A0 && C - Half < A1) { Door = &Gp; D0 = FMath::Max(A0, C - Half); D1 = FMath::Min(A1, C + Half); break; }
				}
				// (the walls stand from 20 cm under the floor: the flags stop short of a round wall over a bedding 8 cm down,
				// and the slit under the wall's foot drew a line of daylight round the hall)
				if (!Door) { Piece(A0, A1, -20.f, H, Tone); continue; }
				const float Top = FMath::Min(H, FMath::Max(0.f, Door->Floor) + 290.f);
				Piece(A0, D0, -20.f, H, Tone);
				Piece(D1, A1, -20.f, H, Tone);
				Piece(D0, D1, Top, H, Tone);
				if (Top < H - 30.f)
				{
					const float Am = (D0 + D1) * 0.5f, Chord = 2.f * Rm * FMath::Sin(FMath::DegreesToRadians(D1 - D0) * 0.5f);
					B.K.Add(Limestone(0.9f), FVector(WallT + 10.f, Chord + 40.f, 30.f), FRotator(0.f, Am, 0.f).Vector() * Rm + FVector(0, 0, Top - 15.f), FRotator(0.f, Am, 0.f));
				}
			}
		}
		else
		{
			TArray<TPair<float, float>> W[4];
			// (Each run starts WallT before the room's edge, -HY - WallT or -HX - WallT, so a door's place along it is its
			// Pos + H + WallT. Slice 8: counted from the edge, every door stood 60 cm off its gallery, a slit onto the dark
			// beside it and a jamb in its way, on both islands. A run reaches on past the room's corner, up to 3 m, where a
			// gallery's band does at a narrow end: Gaps.)
			float Ext0[4] = { 0.f, 0.f, 0.f, 0.f }, Ext1[4] = { 0.f, 0.f, 0.f, 0.f };
			for (const FGap& Gp : G)
			{
				const float Along = Gp.Wall < 2 ? HY : HX;
				if (Gp.BandHi > Gp.BandLo && Along < 400.f)
				{
					Ext0[Gp.Wall] = FMath::Max(Ext0[Gp.Wall], FMath::Min(300.f, -Along - Gp.BandLo));
					Ext1[Gp.Wall] = FMath::Max(Ext1[Gp.Wall], FMath::Min(300.f, Gp.BandHi - Along));
				}
			}
			for (const FGap& Gp : G)
			{
				// Wall runs go +Y for walls 0/1 (from -HY), +X for walls 2/3 (from -HX).
				W[Gp.Wall].Add({ (Gp.Wall < 2 ? Gp.Pos + HY : Gp.Pos + HX) + WallT + Ext0[Gp.Wall], Gp.Half });
			}
			const float O = WallT * 0.5f;
			WallRun(B, FVector(HX + O, -HY - WallT - Ext0[0], 0.f), FVector(HX + O, HY + WallT + Ext1[0], 0.f), H, W[0], Salt + 1, bQuarry);
			WallRun(B, FVector(-HX - O, -HY - WallT - Ext0[1], 0.f), FVector(-HX - O, HY + WallT + Ext1[1], 0.f), H, W[1], Salt + 2, bQuarry);
			WallRun(B, FVector(-HX - WallT - Ext0[2], HY + O, 0.f), FVector(HX + WallT + Ext1[2], HY + O, 0.f), H, W[2], Salt + 3, bQuarry);
			WallRun(B, FVector(-HX - WallT - Ext0[3], -HY - O, 0.f), FVector(HX + WallT + Ext1[3], -HY - O, 0.f), H, W[3], Salt + 4, bQuarry);
		}
		// Every room: candles in the corners (the dark beyond them is the hazard; a lantern is the key).
		// (look round 4: two of the four lit, across the room from each other: one left the room's far half dark)
		if (!R.bRound) for (int32 c = 0; c < 4; ++c) NicheCandle(B, FVector((c % 2 ? 1.f : -1.f) * (HX - 30.f), (c < 2 ? -1.f : 1.f) * (HY - 30.f), 170.f), FRotator(0.f, 45.f + 90.f * c + 180.f, 0.f), (c == 0 || c == 3) && K != TEXT("brood_gallery"));

		// ---- the room's one idea ----
		if (K == TEXT("watchers_vault"))
		{
			// C1, the G5 lesser shrine: a great iron door (standing open on the north wall's gallery), chairs set facing
			// it where the watchers sat, lanterns on a table, the spent ration crate (the cache). The shrine stands at the
			// room's middle (the shrine rows place it).
			for (int32 c = 0; c < 6; ++c)
			{
				const FVector Ch(-HX + 300.f + c * 160.f, -HY + 260.f, 0.f);
				B.K.Add(OldWood(0.7f), FVector(46.f, 46.f, 6.f), Ch + FVector(0, 0, 46.f));
				for (int32 l = 0; l < 4; ++l) B.K.Add(OldWood(0.65f), FVector(5.f, 5.f, 46.f), Ch + FVector(l % 2 ? 18.f : -18.f, l < 2 ? -18.f : 18.f, 23.f));
				B.K.Add(OldWood(0.7f), FVector(46.f, 5.f, 50.f), Ch + FVector(0.f, -20.f, 74.f));
			}
			B.K.Add(OldWood(0.65f), FVector(200.f, 90.f, 6.f), FVector(HX - 300.f, HY - 200.f, 80.f));
			for (int32 l = 0; l < 3; ++l) { const FVector Lp(HX - 360.f + l * 60.f, HY - 200.f, 98.f); B.K.Add(Black(0.6f), FVector(18.f, 18.f, 30.f), Lp); B.K.Add(WRGraveLook::Candle(3.f), FVector(12.f, 12.f, 18.f), Lp); }
			UnderLamp(B, FVector(HX - 300.f, HY - 200.f, 160.f), CandleC(), 1200.f, 1200.f);
			for (const float S : { -1.f, 1.f })
			{
				B.K.Add(Iron(), FVector(12.f, 160.f, 300.f), FVector(-HX + 60.f + S * 0.f, S * 220.f, 150.f), FRotator(0.f, S * 60.f, 0.f));
				for (int32 r = 0; r < 4; ++r) B.K.Add(Rust(), FVector(14.f, 162.f, 10.f), FVector(-HX + 60.f, S * 220.f, 40.f + r * 75.f), FRotator(0.f, S * 60.f, 0.f));
			}
		}
		else if (K == TEXT("niches_unnamed"))
		{
			// C2: a 200 m gallery of empty niches, each with a lantern and no name: the only lit corridor of L1.
			Niches(B, FVector(-HX, -HY + 2.f, 0.f), FVector(HX, -HY + 2.f, 0.f), FVector(0, 1, 0), 3, 2, Salt, 130.f, &G, 3);
			Niches(B, FVector(-HX, HY - 2.f, 0.f), FVector(HX, HY - 2.f, 0.f), FVector(0, -1, 0), 3, 2, Salt + 7, 130.f, &G, 2);
			for (float X = -HX + 1000.f; X < HX; X += 2500.f) UnderLamp(B, FVector(X, 0.f, 200.f), GraveLightC(), 900.f, 1600.f);
		}
		else if (K == TEXT("chapel_crypt"))
		{
			// C12: twelve coffins, open, each holding only a lantern (the cenotaphs again, under Nhal's floor).
			for (int32 c = 0; c < 12; ++c)
			{
				const FVector P(-HX + 250.f + (c % 6) * 330.f, (c < 6 ? -1.f : 1.f) * 300.f, 30.f);
				B.K.Add(Limestone(0.8f), FVector(220.f, 80.f, 30.f), P + FVector(0, 0, -15.f));
				Coffin(B, P + FVector(0, 0, 22.f), FRotator(0.f, 0.f, 0.f), true, true, OldWood(0.55f));
			}
			UnderLamp(B, FVector(0.f, 0.f, 300.f), GraveLightC(), 900.f, 1600.f);
		}
		else if (K == TEXT("family_vault"))
		{
			// A family's vault: coffin shelves (three high) on the long walls, a stone sarcophagus in the middle, the
			// family's grave goods (the cache by the end wall).
			Niches(B, FVector(-HX + 40.f, -HY + 2.f, 0.f), FVector(HX - 40.f, -HY + 2.f, 0.f), FVector(0, 1, 0), 3, 3, Salt, 160.f, &G, 3);
			Niches(B, FVector(-HX + 40.f, HY - 2.f, 0.f), FVector(HX - 40.f, HY - 2.f, 0.f), FVector(0, -1, 0), 3, 3, Salt + 5, 160.f, &G, 2);
			B.K.Add(GreyStone(0.85f), FVector(240.f, 100.f, 90.f), FVector(0, 0, 45.f));
			B.K.Add(GreyStone(0.95f), FVector(260.f, 116.f, 16.f), FVector(0, 0, 98.f));
			B.K.Add(Bone(0.9f), FVector(150.f, 50.f, 8.f), FVector(0, 0, 108.f));
			B.Box(FVector(0, 0, 50.f), FVector(130.f, 58.f, 50.f));
		}
		else if (K == TEXT("niche_corridor"))
		{
			Niches(B, FVector(-HX, -HY + 2.f, 0.f), FVector(HX, -HY + 2.f, 0.f), FVector(0, 1, 0), 4, 1, Salt, 120.f, &G, 3);
			Niches(B, FVector(-HX, HY - 2.f, 0.f), FVector(HX, HY - 2.f, 0.f), FVector(0, -1, 0), 4, 1, Salt + 3, 120.f, &G, 2);
		}
		else if (K == TEXT("wickbeetle_nest"))
		{
			// Wax crusting the walls and floor in drips and domes, the wax cells (the eggs you steal to tame one) in
			// hexagonal combs by the back wall, a soft yellow glow from the beetles' own lights.
			for (int32 k = 0; k < 40; ++k) B.Ball(FVector((B.Rand(Salt + k) - 0.5f) * R.W * 0.9f, (B.Rand(Salt + k + 50) - 0.5f) * HY * 1.8f, B.Rand(Salt + k + 90) < 0.5f ? 4.f : 40.f + 200.f * B.Rand(Salt + k + 7)), 10.f + 22.f * B.Rand(Salt + k + 3), Rgb(232, 221, 176) * 0.62f, 0.5f, 0.7f);
			for (int32 c = 0; c < 14; ++c) B.K.Hex(Wax(1.05f), -HX + 60.f, -HY + 100.f + c * 34.f, 20.f + (c % 3) * 34.f, 50.f + (c % 3) * 34.f, 16.f, 0.f);
			UnderLamp(B, FVector(0, 0, 80.f), FLinearColor(FColor(255, 200, 112)), 500.f, 700.f);
		}
		else if (K == TEXT("cryptstalker_lair"))
		{
			// A lair with no web: husks strewn (moulted shells), bones picked clean, long scratches in the chalk up the
			// walls and across the ceiling where it climbs.
			for (int32 k = 0; k < 6; ++k)
			{
				const FVector P((B.Rand(Salt + k) - 0.5f) * R.W * 0.8f, (B.Rand(Salt + k + 9) - 0.5f) * HY * 1.6f, 8.f);
				B.K.Add(FSurf::Glaze(Rgb(180, 175, 164) * 0.45f, 0.5f), FVector(140.f, 110.f, 30.f), P, FRotator(10.f, 60.f * k, 15.f), EWRLookMesh::Cylinder);
				for (int32 l = 0; l < 4; ++l) B.Limb(P + FVector(0, 0, 10.f), P + FRotator(0.f, 45.f + 90.f * l + 60.f * k, 0.f).Vector() * 160.f, 3.f, 1.5f, Rgb(90, 82, 72) * 0.5f, 5);
			}
			BonePile(B, FVector(HX * 0.4f, 0.f, 0.f), 80.f, Salt, 1);
			for (int32 s = 0; s < 12; ++s) B.K.Add(Black(0.5f), FVector(3.f, 260.f, 2.f), FVector((B.Rand(Salt + s) - 0.5f) * R.W, (B.Rand(Salt + s + 3) - 0.5f) * HY * 1.5f, H - 4.f), FRotator(0.f, 30.f * s, 0.f));
		}
		else if (K == TEXT("flooded_stair"))
		{
			// A stair going down into black water: the lower half of the room is flooded 80 cm deep.
			for (int32 s = 0; s < 5; ++s) B.K.Add(Limestone(0.75f), FVector(80.f, HY * 2.f - 40.f, 26.f), FVector(-HX + 80.f + s * 80.f, 0.f, 13.f - s * 0.f + (4 - s) * 0.f));
			WaterPond(A, FVector(HX * 0.25f, 0.f, 60.f), HX * 0.7f, HY - 20.f, 0.f, true);
		}
		else if (K == TEXT("collapsed_squeeze"))
		{
			// The gallery's roof came down: rubble fills it, a 1 m squeeze left along one wall.
			for (int32 k = 0; k < 18; ++k)
			{
				const FVector P((B.Rand(Salt + k) - 0.5f) * R.W * 0.8f, -HY + 160.f + B.Rand(Salt + k + 5) * (HY * 2.f - 260.f), 40.f + 100.f * B.Rand(Salt + k + 9));
				B.K.Add(Limestone(0.65f), FVector(90.f + 60.f * B.Rand(k), 80.f, 70.f + 50.f * B.Rand(k + 2)), P, FRotator(20.f * B.Rand(k + 3), 50.f * k, 15.f));
			}
			B.Box(FVector(0.f, 60.f, H * 0.4f), FVector(HX - 20.f, HY - 160.f, H * 0.4f));
		}
		else if (K == TEXT("grave_seam") || K == TEXT("silver_vein"))
		{
			// A seam: bones packed in the chalk of the far wall, crusted with soulstone (it grows on old bones in wet grave
			// soil), or a silver vein through the quarry's stone. The nodes are the server's.
			const bool bSilver = K == TEXT("silver_vein");
			for (int32 k = 0; k < 24; ++k)
			{
				const FVector P(HX - 10.f, (B.Rand(Salt + k) - 0.5f) * HY * 1.8f, 30.f + (H - 60.f) * B.Rand(Salt + k + 3));
				if (bSilver) B.K.Add(FSurf::Steel(FLinearColor(0.75f, 0.76f, 0.78f), 0.3f), FVector(6.f, 60.f + 80.f * B.Rand(k), 6.f), P, FRotator(0.f, 90.f, 50.f * (B.Rand(k + 5) - 0.5f)));
				else
				{
					LongBone(B, P + FVector(0, -20.f, 0), P + FVector(-6.f, 20.f, 4.f), 2.f, BoneC());
					B.K.Add(Soulstone(1.4f), FVector(7.f, 7.f, 16.f), P + FVector(-10.f, 0, 10.f), FRotator(-60.f, 0.f, 20.f * (B.Rand(k + 7) - 0.5f)), EWRLookMesh::Cone);
				}
			}
			if (!bSilver) UnderLamp(B, FVector(HX - 120.f, 0.f, 150.f), FLinearColor(FColor(159, 227, 192)), 400.f, 600.f);
		}
		else if (K == TEXT("skull_wall_puzzle") || K == TEXT("skull_wheel"))
		{
			// Skull walls: the back wall's face laid in skulls. The puzzle rooms show three patterns; C4 a twelve-spoked
			// wheel with one spoke missing (the twelve peoples: GY C4).
			for (float Y = -HY + 40.f; Y < HY - 30.f; Y += 26.f) for (float Z = 30.f; Z < H - 30.f; Z += 30.f)
			{
				bool bSkull = true;
				const FVector2D Q(Y, Z - H * 0.5f);
				if (K == TEXT("skull_wheel"))
				{
					const float Rr = Q.Size(), Ang = FMath::RadiansToDegrees(FMath::Atan2(Q.Y, Q.X));
					const int32 Spoke = FMath::RoundToInt(FMath::Fmod(Ang + 360.f, 360.f) / 30.f) % 12;
					const bool bOnSpoke = FMath::Abs(FMath::FindDeltaAngleDegrees(Ang, Spoke * 30.f)) < 7.f;
					bSkull = (Rr < 40.f) || (Rr > 180.f && Rr < 215.f) || (bOnSpoke && Rr < 200.f && Spoke != 7);
				}
				else bSkull = (int32(FMath::Abs(Y) / 26.f + Z / 30.f) % 3) != 0;
				if (bSkull) Skull(B, FVector(HX - 12.f, Y, Z), 1.f, 180.f, BoneC() * (0.85f + 0.15f * B.Rand(int32(Y * 3 + Z))));
				else B.K.Disc(Bone(0.85f), FVector(HX - 10.f, Y, Z), FVector(-1.f, 0.f, 0.f), 8.f, 8.f);
			}
			// (look round 4: with the haze gone the skull wall stood in the dark, one corner candle at the room's far end:
			// a candle stand either side of it, its light grazing the skulls; the puzzle rooms' walls the same)
			for (const float S : { -1.f, 1.f }) CandleStand(B, FVector(HX - 110.f, S * (HY - 70.f), 0.f), 0.f, 150.f, Salt + int32(S) * 5, K == TEXT("skull_wheel") ? 1300.f : 1000.f, 1000.f);
		}
		else if (K == TEXT("chandelier_hall"))
		{
			// C5, the Ossuary Lord's hall (Sedlec): a round bone chapel 40 m across, its wall garlanded with bands of
			// skulls, festoons of bones from the vault, four bone pyramids at the edge (cover). The chandelier hangs on its
			// chain from the vault's crown: the boss's machine (WRGraveBosses), the pulley here.
			for (int32 Band = 0; Band < 3; ++Band)
			{
				const int32 N = 72;
				for (int32 k = 0; k < N; ++k)
				{
					const float A0 = 360.f * k / N, A1 = 360.f * (k + 1) / N;
					// (the lowest band stops at the doors: it ran across them at head height)
					bool bDoor = false;
					for (const FGap& Gp : G) bDoor |= 250.f + Band * 380.f < FMath::Max(0.f, Gp.Floor) + 290.f && FMath::Abs(FMath::FindDeltaAngleDegrees((A0 + A1) * 0.5f, Gp.Pos)) < FMath::RadiansToDegrees(Gp.Half / HX) + 2.5f;
					if (bDoor) continue;
					const FVector P0 = FRotator(0.f, A0, 0.f).Vector() * (HX - 20.f), P1 = FRotator(0.f, A1, 0.f).Vector() * (HX - 20.f);
					SkullBand(B, P0, P1, -FRotator(0.f, (A0 + A1) * 0.5f, 0.f).Vector(), 250.f + Band * 380.f, Salt + k + Band * 100);
				}
			}
			for (int32 f = 0; f < 16; ++f)
			{
				const float Ang = 22.5f * f;
				const FVector Wall = FRotator(0.f, Ang, 0.f).Vector() * (HX - 40.f) + FVector(0, 0, H - 200.f);
				const FVector Mid = FRotator(0.f, Ang, 0.f).Vector() * (HX * 0.55f) + FVector(0, 0, H - 400.f);
				for (int32 b = 0; b < 10; ++b) LongBone(B, FMath::Lerp(Wall, Mid, b / 10.f) - FVector(0, 0, 60.f * FMath::Sin(PI * b / 10.f)), FMath::Lerp(Wall, Mid, (b + 1) / 10.f) - FVector(0, 0, 60.f * FMath::Sin(PI * (b + 1) / 10.f)), 2.4f, BoneC());
			}
			for (int32 p = 0; p < 4; ++p)
			{
				const FVector C = FRotator(0.f, 45.f + 90.f * p, 0.f).Vector() * (HX - 500.f);
				for (int32 t = 0; t < 5; ++t)
				{
					const float S = 300.f - t * 55.f;
					for (int32 e = 0; e < 4; ++e) for (float u = -S * 0.5f; u <= S * 0.5f; u += 24.f)
					{
						const FVector Dir = FRotator(0.f, 90.f * e, 0.f).Vector(), Sd = FRotator(0.f, 90.f * e + 90.f, 0.f).Vector();
						Skull(B, C + Dir * S * 0.5f + Sd * u + FVector(0, 0, 14.f + t * 30.f), 1.f, 90.f * e, BoneC());
					}
				}
				B.Box(C + FVector(0, 0, 80.f), FVector(150.f, 150.f, 80.f));
			}
			// The vault: ribs from the wall to a crown boss, the pulley the chandelier's chain runs over.
			for (int32 r = 0; r < 12; ++r)
			{
				const FVector Wall = FRotator(0.f, 30.f * r, 0.f).Vector() * HX + FVector(0, 0, H - 300.f);
				for (int32 s = 0; s < 8; ++s)
				{
					const FVector P0 = FMath::Lerp(Wall, FVector(0, 0, H), s / 8.f) + FVector(0, 0, 200.f * FMath::Sin(PI * 0.5f * s / 8.f));
					const FVector P1 = FMath::Lerp(Wall, FVector(0, 0, H), (s + 1) / 8.f) + FVector(0, 0, 200.f * FMath::Sin(PI * 0.5f * (s + 1) / 8.f));
					B.K.Rod(Limestone(0.8f), P0, P1, 40.f, true);
				}
			}
			B.K.Disc(Iron(), FVector(0, 0, H + 120.f), FVector(1, 0, 0), 120.f, 20.f);
			for (int32 l = 0; l < 6; ++l) UnderLamp(B, FRotator(0.f, 60.f * l, 0.f).Vector() * (HX - 300.f) + FVector(0, 0, 400.f), CandleC(), 1500.f, 1800.f);
		}
		else if (K == TEXT("bone_river"))
		{
			// C6: an underground stream whose bed is all small bones washed white, soulstone glowing on the bottom. Wading is
			// safe; a Cryptstalker hunts the far bank.
			for (int32 k = 0; k < 160; ++k)
			{
				const FVector P((B.Rand(Salt + k) - 0.5f) * R.W * 0.95f, (B.Rand(Salt + k + 3) - 0.5f) * 360.f, 6.f);
				B.K.Add(Bone(0.95f + 0.15f * B.Rand(k)), FVector(14.f, 4.f, 3.f), P, FRotator(0.f, 360.f * B.Rand(Salt + k + 7), 0.f));
				if (k % 9 == 0) B.K.Add(Soulstone(2.f), FVector(6.f, 6.f, 10.f), P + FVector(0, 0, 4.f), FRotator::ZeroRotator, EWRLookMesh::Cone);
			}
			WaterPond(A, FVector(0, 0, 45.f), HX - 20.f, 200.f, 0.f, true);
			// (look round 4: the soulstone's glow up through the water a little stronger, and candles in niches down both
			// banks, so the stream reads its length without the haze that lit it)
			for (int32 l = 0; l < 3; ++l) UnderLamp(B, FVector(-HX + 1000.f + l * 2500.f, 0.f, 40.f), FLinearColor(FColor(159, 227, 192)), 900.f, 1300.f);
			float Bank = 1.f;
			for (float X = -HX + 600.f; X < HX - 300.f; X += 1100.f, Bank = -Bank) NicheCandle(B, FVector(X, Bank * (HY - 10.f), 170.f), FRotator(0.f, Bank > 0.f ? -90.f : 90.f, 0.f), true, 900.f);
		}
		else if (K == TEXT("sorting_room"))
		{
			// C7: stone tables with bones sorted by kind (skulls here, femurs there), a tally board, creature bones too,
			// shelved with the same care. The Ossuary ledger lies on the end table (its keepsake).
			for (int32 t = 0; t < 4; ++t)
			{
				const FVector C(-HX + 300.f + t * 380.f, 0.f, 0.f);
				B.K.Add(GreyStone(0.85f), FVector(260.f, 120.f, 12.f), C + FVector(0, 0, 90.f));
				for (const float S : { -1.f, 1.f }) B.K.Add(GreyStone(0.8f), FVector(30.f, 100.f, 84.f), C + FVector(S * 100.f, 0.f, 42.f));
				B.Box(C + FVector(0, 0, 50.f), FVector(130.f, 60.f, 50.f));
				// (look round 4: a lantern over each table: the sorted bones were shapes in the dark)
				HangingLantern(B, C + FVector(0, 0, 235.f), H, 900.f, 700.f);
				for (int32 k = 0; k < 8; ++k)
				{
					const FVector P = C + FVector(-100.f + (k % 4) * 66.f, -30.f + (k / 4) * 60.f, 100.f);
					if (t == 0) Skull(B, P + FVector(0, 0, 8.f), 1.f, 0.f, BoneC());
					else if (t == 1) LongBone(B, P + FVector(-25.f, 0, 3.f), P + FVector(25.f, 0, 3.f), 2.2f, BoneC());
					else if (t == 2) Skull(B, P + FVector(0, 0, 6.f), 0.8f, 90.f, BoneC() * 0.9f);   // hounds' skulls
					else LongBone(B, P + FVector(-18.f, 0, 3.f), P + FVector(18.f, 0, 3.f), 1.4f, BoneC() * 0.9f);
				}
			}
			B.K.Add(OldWood(0.7f), FVector(6.f, 300.f, 180.f), FVector(-HX + 8.f, 0.f, 160.f));
			for (int32 m = 0; m < 30; ++m) B.K.Add(Black(0.6f), FVector(2.f, 1.f, 12.f), FVector(-HX + 12.f, -120.f + m * 8.f, 200.f + (m / 10) * 30.f));
			B.K.Add(FSurf::Cloth(Rgb(110, 70, 40) * 0.45f), FVector(30.f, 22.f, 6.f), FVector(-HX + 300.f + 3 * 380.f, 0.f, 99.f));
		}
		else if (K == TEXT("starfall_pit"))
		{
			// C8: the shaft from the surface sealed long ago (its mound above), at the bottom a black meteorite fused into
			// the quarry floor; star iron (the nodes) round it. The deepest point in the biome.
			for (float Z = H; Z < H + 1500.f; Z += 300.f)
			{
				for (int32 k = 0; k < 24; ++k)
				{
					const float Ang = 15.f * k;
					// (look round 4: 302 cm bands, overlapping: at 298 a slit ringed the shaft every 3 m, as the spirals')
					B.K.Add(Limestone(0.6f), FVector(WallT, 2.f * PI * HX / 24.f + 6.f, 302.f), FRotator(0.f, Ang, 0.f).Vector() * (HX + WallT * 0.5f) + FVector(0, 0, Z + 150.f), FRotator(0.f, Ang, 0.f));
				}
			}
			// (the plug as wide as the shaft's walls are out: at the shaft's own width the walls' corners stood clear of its
			// rim and a ring of sky showed round it from below)
			B.K.Add(Limestone(0.4f), FVector(HX * 2.f + WallT * 2.f, HX * 2.f + WallT * 2.f, 200.f), FVector(0, 0, H + 1600.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			// (the plug within the eye's reach overhead, a roof: with the room's own roof gone the shaft read as open sky to the
			// exposure (AWRSky's shelter trace), which held the room dark as a day outdoors; 15 m of shaft, not 24)
			B.Box(FVector(0, 0, H + 1600.f), FVector(HX + WallT, HX + WallT, 100.f));
			UnderLamp(B, FVector(0, 0, H + 700.f), FLinearColor(0.55f, 0.6f, 0.85f), 900.f, 2000.f);
			// (look round 4: the room's roof is gone (FloorAndRoof) so the shaft is seen going up into the dark to its plug,
			// boulders jammed under the plug; the meteorite a heaved black mass with the floor broken up round it, star iron
			// glinting cold in it, its glow washing up the shaft; three candle stands round it where the Mourners kept watch.
			// It was a flat black stone in a dark round room.)
			for (int32 k = 0; k < 3; ++k) B.Rock(k, FVector(380.f + 120.f * B.Rand(Salt + k), 340.f, 300.f), FRotator(0.f, 120.f * k + 20.f, 0.f).Vector() * (HX * 0.45f) + FVector(0, 0, H + 1380.f), FRotator(20.f * B.Rand(k), 70.f * k, 15.f), FLinearColor(0.09f, 0.085f, 0.08f), false, 0.f);
			B.Rock(3, FVector(520.f, 440.f, 330.f), FVector(0, 0, -60.f), FRotator(8.f, 30.f, 5.f), FLinearColor(0.02f, 0.02f, 0.025f), true, 40.f);
			for (int32 k = 0; k < 14; ++k)
			{
				const float Ang = 360.f * k / 14.f + 9.f * B.Rand(Salt + k);
				const FVector Dir = FRotator(0.f, Ang, 0.f).Vector();
				B.K.Add(Limestone(0.62f + 0.12f * B.Rand(Salt + k * 3)), FVector(110.f, 80.f + 30.f * B.Rand(k + 2), 14.f), Dir * (310.f + 30.f * B.Rand(k + 5)) + FVector(0, 0, 10.f), FRotator(-12.f - 10.f * B.Rand(k + 7), Ang, 6.f * (B.Rand(k + 9) - 0.5f)));
				B.K.Add(Black(0.5f), FVector(160.f + 120.f * B.Rand(k + 11), 3.f, 1.f), Dir * (460.f + 80.f * B.Rand(k + 13)) + FVector(0, 0, 0.6f), FRotator(0.f, Ang + 10.f * (B.Rand(k + 15) - 0.5f), 0.f));
			}
			for (int32 k = 0; k < 10; ++k) B.K.Add(FSurf::Steel(Rgb(150, 160, 190) * 0.6f, 0.2f), FVector(10.f, 10.f, 4.f), FVector((B.Rand(k) - 0.5f) * 300.f, (B.Rand(k + 4) - 0.5f) * 260.f, 120.f + 60.f * B.Rand(k + 8)));
			for (int32 k = 0; k < 9; ++k)
			{
				const FVector Dir = FRotator(0.f, 40.f * k + 15.f * B.Rand(Salt + k * 7), 0.f).Vector();
				B.K.Add(FSurf::Lit(Rgb(170, 190, 255) * 0.6f, 4.f), FVector(4.f, 4.f, 14.f + 12.f * B.Rand(k + 3)), Dir * (200.f + 40.f * B.Rand(k + 1)) + FVector(0, 0, 30.f + 90.f * B.Rand(k + 2)), FRotator(-50.f, 40.f * k, 0.f), EWRLookMesh::Cone);
			}
			UnderLamp(B, FVector(0, 0, 420.f), FLinearColor(0.6f, 0.65f, 0.9f), 1100.f, 2600.f);
			for (int32 k = 0; k < 3; ++k) CandleStand(B, FRotator(0.f, 120.f * k + 60.f, 0.f).Vector() * (HX - 220.f), 120.f * k + 150.f, 140.f, Salt + k * 11, 1000.f, 900.f);
		}
		else if (K == TEXT("brood_gallery"))
		{
			// C9, the Crypt Mother's gallery: a quarry hall 60 x 30 m, 8 m to the roof, six square pillars left standing, full
			// dark but for soulstone glowing in the floor's cracks (you bring the light). The egg sacs are the boss's.
			for (int32 p = 0; p < 6; ++p)
			{
				const FVector C(-HX + 1000.f + (p % 3) * 2000.f, (p < 3 ? -1.f : 1.f) * 750.f, 0.f);
				B.K.Add(Limestone(0.65f), FVector(300.f, 300.f, H), C + FVector(0, 0, H * 0.5f));
				for (float Z = 60.f; Z < H; Z += 90.f) B.K.Add(Limestone(0.55f), FVector(302.f, 3.f, 40.f), C + FVector(0.f, 151.f, Z), FRotator(0.f, 0.f, 20.f));
				B.Box(C + FVector(0, 0, H * 0.5f), FVector(150.f, 150.f, H * 0.5f));
			}
			for (int32 c = 0; c < 30; ++c)
			{
				const FVector P((B.Rand(Salt + c) - 0.5f) * R.W * 0.9f, (B.Rand(Salt + c + 3) - 0.5f) * HY * 1.8f, 1.f);
				B.K.Add(Soulstone(1.6f), FVector(200.f + 200.f * B.Rand(c), 4.f, 2.f), P, FRotator(0.f, 360.f * B.Rand(Salt + c + 5), 0.f));
			}
		}
		else if (K == TEXT("three_cisterns") || K == TEXT("cistern_bank"))
		{
			// C10: three flooded quarry halls joined by a sunken passage (swim 25 m), a real bronze bell on the bottom of the
			// third (S5: its mouth holds a dry air pocket). Ghost carp, lamprey and the Drowned Bell are fished here.
			const bool bThree = K == TEXT("three_cisterns");
			WaterPond(A, FVector(0, 0, 120.f), HX - 40.f, HY - (bThree ? 160.f : HY * 0.5f), 0.f, true);
			if (bThree)
			{
				for (const float X : { -HX / 3.f, HX / 3.f }) for (const float S : { -1.f, 1.f })
				{
					B.K.Add(Limestone(0.6f), FVector(120.f, HY - 220.f, H), FVector(X, S * (HY - (HY - 220.f) * 0.5f), H * 0.5f));
					B.Box(FVector(X, S * (HY - (HY - 220.f) * 0.5f), H * 0.5f), FVector(60.f, (HY - 220.f) * 0.5f, H * 0.5f));
				}
				// The bell, tilted on the bottom of the third at the east end, its mouth toward the room.
				const FVector Bell(HX - 600.f, 0.f, 60.f);
				B.K.Add(Bronze(0.9f), FVector(160.f, 160.f, 150.f), Bell, FRotator(-40.f, 0.f, 0.f), EWRLookMesh::Cone);
				B.K.Add(Verdigris(1.f), FVector(166.f, 166.f, 16.f), Bell + FRotator(-40.f, 0.f, 0.f).RotateVector(FVector(0, 0, -70.f)), FRotator(-40.f, 0.f, 0.f), EWRLookMesh::Cylinder);
			}
			// The banks: a walkway of flags along one side above the water.
			B.K.Add(Limestone(0.7f), FVector(R.W - 100.f, 140.f, 160.f), FVector(0.f, -HY + 70.f, 80.f));
			B.Box(FVector(0.f, -HY + 70.f, 80.f), FVector(R.W * 0.5f - 50.f, 70.f, 80.f));
			// (look round 4: candles in niches over the walkway, their light on the black water and the halls' walls, and the
			// bell's bronze a dull glint on the bottom: with the haze gone the cisterns were black)
			// (C10: two in each hall over the walkway, one on its far wall over the water, each hall lit from both sides; a little
			// stronger than a gallery's, the halls still read as black past the water)
			if (bThree) for (const float Xc : { -HX * 2.f / 3.f, 0.f, HX * 2.f / 3.f })
			{
				for (const float Dx : { -280.f, 280.f }) NicheCandle(B, FVector(Xc + Dx, -HY + 10.f, 330.f), FRotator(0.f, 90.f, 0.f), true, 1600.f, 1700.f);
				NicheCandle(B, FVector(Xc, HY - 10.f, 260.f), FRotator(0.f, -90.f, 0.f), true, 1500.f, 1700.f);
			}
			else for (float X = -HX + 300.f; X < HX - 200.f; X += 900.f) NicheCandle(B, FVector(X, -HY + 10.f, 330.f), FRotator(0.f, 90.f, 0.f), true, 1100.f, 1300.f);
			if (bThree) UnderLamp(B, FVector(HX - 600.f, 0.f, 150.f), FLinearColor(FColor(150, 190, 160)), 450.f, 700.f);
		}
		else if (K == TEXT("quarry_face"))
		{
			// C11: half-cut limestone blocks still in the wall, tools dropped mid-swing, a lunch bundle turned to dust: work
			// stopped all at once.
			for (int32 b = 0; b < 6; ++b)
			{
				const FVector P(HX - 60.f, -HY + 200.f + b * ((HY * 2.f - 400.f) / 5.f), 60.f + (b % 2) * 120.f);
				B.K.Add(Limestone(0.85f), FVector(90.f + 40.f * (b % 3), 110.f, 110.f), P - FVector(30.f * (b % 3), 0.f, 0.f));
				B.K.Add(Black(0.4f), FVector(4.f, 112.f, 112.f), P - FVector(30.f * (b % 3) + 50.f, 0.f, 0.f));
			}
			B.K.Rod(OldWood(0.8f), FVector(HX - 260.f, 100.f, 4.f), FVector(HX - 330.f, 160.f, 4.f), 4.f);
			B.K.Add(Iron(), FVector(30.f, 8.f, 8.f), FVector(HX - 330.f, 160.f, 6.f), FRotator(0.f, 45.f, 0.f));
			for (int32 w = 0; w < 3; ++w) B.K.Spike(Iron(), FVector(HX - 300.f + w * 20.f, -100.f, 6.f), FVector(1.f, 0.f, 0.2f), 5.f, 18.f);
			B.K.Add(Sackcloth(0.7f), FVector(36.f, 30.f, 16.f), FVector(HX - 420.f, -260.f, 8.f));
			B.K.Add(FSurf::Cloth(Rgb(150, 140, 120) * 0.4f), FVector(60.f, 50.f, 2.f), FVector(HX - 420.f, -260.f, 1.f));
			// (look round 4: the quarrymen's lanterns still hang on their chains by the face, the work lit as they left it)
			for (const float S : { -1.f, 1.f }) HangingLantern(B, FVector(HX - 280.f, S * (HY - 320.f), 230.f), H, 1200.f, 900.f);
		}
		else if (K == TEXT("draught_corridor"))
		{
			// A draught corridor (GY 2.8): the candles here have all gone out, their wax blown into long drips one way.
			for (float X = -HX + 200.f; X < HX; X += 500.f) for (const float S : { -1.f, 1.f })
			{
				const FVector P(X, S * (HY - 12.f), 170.f);
				B.K.Add(Black(0.4f), FVector(18.f, 26.f, 30.f), P, FRotator(0.f, S > 0 ? -90.f : 90.f, 0.f));
				B.K.Add(Wax(0.9f), FVector(30.f, 5.f, 4.f), P + FVector(12.f, 0.f, -10.f), FRotator(0.f, 0.f, 0.f));
			}
		}
	}

	void Link(FBuild& B, AWRGraveScenery* A)
	{
		// A gallery between rooms (or a stub to a kit room): flags, coursed walls, a ribbed barrel vault, 2.8 m wide and
		// 3 m high; candles in niches every 16 m; the segments inside a room are the room's own. Slopes ramp; steeper
		// than 1 in 5 steps.
		const FWRGraveData& D = FWRGraveData::Get();
		if (!D.Links.IsValidIndex(A->Index)) return;
		const FWRGraveData::FLink& L = D.Links[A->Index];
		const FWRGraveData::FRoom* RA = D.FindRoom(L.A);
		const FWRGraveData::FRoom* RB = L.B.IsNone() ? nullptr : D.FindRoom(L.B);
		const float W = L.Width, H = L.Height;
		const int32 Salt = A->Index * 71;
		float Since = 0.f;
		// A stub runs from the main gallery's wall to its kit room's wall (the room is along the stub's line).
		TArray<FVector> Pts = L.Points;
		// The rooms a stub's two ends meet: the corridor room it leaves, if it leaves one (not a gallery), and its kit room.
		const FWRGraveData::FRoom* StubRoom[2] = { nullptr, nullptr };
		if (L.bStub && Pts.Num() >= 2 && RA)
		{
			// (look round 4: the stub began 2 m on from its first point, which lies up to 3 m to the side of its gallery's
			// line, and ended a half width short of its room's middle whichever way it came in: it stood off the gallery's
			// wall or into it, and short of the room's door or through it. Now from its gallery's inner face where its line
			// leaves the gallery (StubFoot) to the room's wall along it, a threshold stone across the gallery's wall.)
			const FVector Dir = (Pts.Last() - Pts[0]).GetSafeNormal2D();
			FVector Foot = Pts[0];
			float MainHalf = 200.f;
			StubFoot(D, L, Foot, MainHalf, &StubRoom[0]);
			StubRoom[1] = RA;
			const FVector Lr = FRotator(0.f, -RA->Yaw, 0.f).RotateVector(Dir);
			const float RoomHalf = RA->bRound ? RA->W * 0.5f : FMath::Min(FMath::Abs(Lr.X) > 1e-3f ? RA->W * 0.5f / FMath::Abs(float(Lr.X)) : 1e9f, FMath::Abs(Lr.Y) > 1e-3f ? RA->L * 0.5f / FMath::Abs(float(Lr.Y)) : 1e9f);
			const FVector P0 = Foot + Dir * (MainHalf + 4.f), P1 = Pts.Last() - Dir * RoomHalf;
			const float Z = Pts[0].Z;
			Pts = { FVector(P0.X, P0.Y, Z), FVector(P1.X, P1.Y, Z) };
			if (FVector::Dist2D(P0, P1) < 30.f || FVector::DotProduct(P1 - P0, Dir) <= 0.f) return;
			// (the threshold stones: across the gallery's wall at its foot and the room's at its door, 1.5 cm proud of both
			// floors, where they meet)
			const FRotator Rs(0.f, FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X)), 0.f);
			B.K.Add(Limestone(0.82f), FVector(80.f, W + 40.f, 12.f), B.Local(FVector(Foot.X, Foot.Y, Z) + Dir * (MainHalf + 30.f)) + FVector(0, 0, -4.5f), Rs);
			B.K.Add(Limestone(0.82f), FVector(80.f, W + 40.f, 12.f), B.Local(FVector(P1.X, P1.Y, Z) - Dir * 25.f) + FVector(0, 0, -4.5f), Rs);
			RA = nullptr;
		}
		// (look round 4: at a sharp turn, over 15 degrees each way, where the gallery goes on up or down a stair, the turn's
		// round of floor stood out over the next steps as a landing with a curved edge (C5 to C6, eight turns in all). The
		// stair now starts a landing on from the turn, the turn itself on the level; not where the stair left would grow
		// steeper than 3 in 4.)
		if (!L.bStub)
		{
			for (int32 i = 1; i + 1 < Pts.Num(); ++i)
			{
				const FVector Da = (Pts[i] - Pts[i - 1]).GetSafeNormal2D(), Db = (Pts[i + 1] - Pts[i]).GetSafeNormal2D();
				const float HalfTurn = FMath::Acos(FMath::Clamp(float(FVector::DotProduct(Da, Db)), -1.f, 1.f)) * 0.5f;
				if (HalfTurn < FMath::DegreesToRadians(15.f)) continue;
				const float Land = W * 0.5f / FMath::Max(0.35f, FMath::Cos(HalfTurn)) + 40.f;
				const auto Landing = [&](int32 Far, int32 At)
				{
					const float Run = float(FVector::Dist2D(Pts[i], Pts[Far])), Rise = FMath::Abs(float(Pts[Far].Z - Pts[i].Z));
					if (Run < Land * 3.f || Rise / Run < 0.2f || Rise / (Run - Land) > 0.75f) return false;
					const FVector P = Pts[i] + (Pts[Far] - Pts[i]).GetSafeNormal2D() * Land;
					Pts.Insert(FVector(P.X, P.Y, Pts[i].Z), At);
					return true;
				};
				Landing(i + 1, i + 1);
				if (Landing(i - 1, i)) ++i;
			}
		}
		// Where a stub leaves this gallery: its door in the wall on that side (look round 4: from StubFoot, the stub's own
		// line, as wide as the stub between its walls; it was the whole segment's wall left out where the stub's first point
		// lay within 2.2 m of the segment's middle, else none: 33 of the 72 kit rooms were walled off).
		const FWRGraveData::FRoom* EndRooms[2] = { L.bStub ? StubRoom[0] : RA, L.bStub ? StubRoom[1] : RB };
		// How far a point lies out from a room's inner wall face (inside: below 0), and that wall's outward normal.
		const auto OutOf = [](const FWRGraveData::FRoom& Rm, const FVector& P, FVector* Normal = nullptr)
		{
			const FVector Lc = FRotator(0.f, -Rm.Yaw, 0.f).RotateVector(P - Rm.At);
			const float Ox = FMath::Abs(float(Lc.X)) - Rm.W * 0.5f, Oy = FMath::Abs(float(Lc.Y)) - Rm.L * 0.5f;
			if (Normal) *Normal = FRotator(0.f, Rm.Yaw, 0.f).RotateVector(Rm.bRound ? FVector(Lc.X, Lc.Y, 0.f).GetSafeNormal() : Ox > Oy ? FVector(FMath::Sign(Lc.X), 0.f, 0.f) : FVector(0.f, FMath::Sign(Lc.Y), 0.f));
			return Rm.bRound ? float(FVector2D(Lc.X, Lc.Y).Size()) - Rm.W * 0.5f : FMath::Max(Ox, Oy);
		};
		struct FDoor { FVector At, Out; float Half = 145.f; };
		TArray<FDoor> Doors;
		if (!L.bStub)
		{
			for (const FWRGraveData::FLink& S2 : D.Links)
			{
				if (!S2.bStub || S2.Points.Num() < 2) continue;
				FVector Foot;
				float Half = 0.f;
				if (StubFoot(D, S2, Foot, Half) == &L) Doors.Add({ Foot, (S2.Points.Last() - S2.Points[0]).GetSafeNormal2D(), S2.Width * 0.5f + 25.f });
			}
		}
		for (int32 i = 0; i + 1 < Pts.Num(); ++i)
		{
			FVector Wa = Pts[i], Wb = Pts[i + 1];
			if (D.bMapFile)
			{
				// (slice 8, the round island: a segment that crosses a room's wall is cut there, so the gallery starts at
				// the room's door (Gaps) instead of a stretch short of it, or running on inside the room.)
				for (const FWRGraveData::FRoom* Rm : { RA, RB })
				{
					if (!Rm || Rm->bSpiral || Rm->bRamp) continue;
					const FVector Up(0.f, 0.f, 50.f);
					const bool bIa = Rm->Contains(Wa + Up), bIb = Rm->Contains(Wb + Up);
					if (bIa == bIb) continue;
					FVector In = bIa ? Wa : Wb, Outside = bIa ? Wb : Wa;
					for (int32 s = 0; s < 14; ++s)
					{
						const FVector Mid = (In + Outside) * 0.5f;
						if (Rm->Contains(Mid + Up)) In = Mid; else Outside = Mid;
					}
					(bIa ? Wa : Wb) = Outside;
				}
			}
			const FVector Mw = (Wa + Wb) * 0.5f;
			// Skip what lies inside either room (its walls have the door).
			if ((RA && RA->Contains(Mw + FVector(0, 0, 50.f), -40.f)) || (RB && RB->Contains(Mw + FVector(0, 0, 50.f), -40.f))) continue;
			bool bInOther = false;
			// Stubs end in their kit room: the stub's far end lies in the room named by A.
			if (L.bStub && RA && RA->Contains(Mw + FVector(0, 0, 50.f), -40.f)) bInOther = true;
			if (bInOther) continue;
			const FVector Pa = B.Local(Wa), Pb = B.Local(Wb);
			const FVector Dl = Pb - Pa;
			const float Len = Dl.Size2D();
			if (Len < 1.f) continue;
			const float Rise = Dl.Z;
			const FRotator R(0.f, FMath::RadiansToDegrees(FMath::Atan2(Dl.Y, Dl.X)), 0.f);
			const float Pitch = FMath::RadiansToDegrees(FMath::Atan2(Rise, Len));
			const FVector M = (Pa + Pb) * 0.5f;
			const FRotator Rp = R + FRotator(Pitch, 0.f, 0.f);
			const float SegL = FMath::Sqrt(Len * Len + Rise * Rise) + 8.f;
			if (FMath::Abs(Rise) / Len > 0.2f)
			{
				// Steps: 30 cm risers.
				const int32 N = FMath::CeilToInt(FMath::Abs(Rise) / 30.f);
				for (int32 s = 0; s < N; ++s)
				{
					const FVector P = FMath::Lerp(Pa, Pb, (s + 0.5f) / N);
					B.K.Add(Limestone(0.7f + 0.15f * B.Rand(Salt + i * 7 + s)), FVector(Len / N + 2.f, W, 30.f), FVector(P.X, P.Y, FMath::Lerp(Pa.Z, Pb.Z, (s + (Rise > 0 ? 1.f : 0.f)) / N) - 15.f), R);
				}
			}
			else B.K.Add(Limestone(0.68f + 0.18f * B.Rand(Salt + i)), FVector(SegL, W, 10.f), M + FVector(0, 0, -5.f), Rp);
			B.Box(M + FVector(0, 0, -25.f), FVector(SegL * 0.5f, W * 0.5f + 40.f, 22.f), Rp);
			// The side walls, open where a kit room's stub leaves (Doors): the stretch along this segment its door takes (its
			// line's crossing of the wall, as wide as the stub's walls are apart over the slant), a lintel over it at the stub's
			// springing; the wall's runs either side.
			const FVector Ul = Dl / Len;
			TArray<FVector2D> Cuts[2];
			for (const FDoor& Dr : Doors)
			{
				const FVector Fl = B.Local(Dr.At) - Pa, Ol = B.T.InverseTransformVectorNoScale(Dr.Out);
				const float Along = float(Fl.X * Ul.X + Fl.Y * Ul.Y), Across = float(Fl.X * -Ul.Y + Fl.Y * Ul.X);
				const float Side = float(Ol.X * -Ul.Y + Ol.Y * Ul.X);
				if (FMath::Abs(Across) > 150.f || FMath::Abs(Side) < 0.3f) continue;
				const float Half = Dr.Half / FMath::Max(0.5f, FMath::Abs(Side));
				// (the door's middle where the stub's line meets this wall, W/2 + 25 out from where it left the line)
				const float Mid = Along + float(Ol.X * Ul.X + Ol.Y * Ul.Y) / FMath::Abs(Side) * (W * 0.5f + 25.f - Across * FMath::Sign(Side));
				const float C0 = FMath::Max(0.f, Mid - Half), C1 = FMath::Min(Len, Mid + Half);
				if (C1 - C0 > 5.f) Cuts[Side > 0.f ? 1 : 0].Add(FVector2D(C0, C1));
			}
			const float Slope = (SegL - 8.f) / Len;
			for (int32 Sd = 0; Sd < 2; ++Sd)
			{
				const float S = Sd ? 1.f : -1.f;
				const FVector Side = R.RotateVector(FVector(0.f, S * (W * 0.5f + 25.f), 0.f));
				Cuts[Sd].Sort([](const FVector2D& X, const FVector2D& Y) { return X.X < Y.X; });
				const auto Run = [&](float U0, float U1, int32 k)
				{
					if (U1 - U0 < 5.f) return;
					const FVector Wc = FMath::Lerp(Pa, Pb, (U0 + U1) * 0.5f / Len) + Side;
					const float Rl = (U1 - U0) * Slope + 8.f;
					// (its foot 15 cm under the floor: where the floor turns or breaks to a slope a sliver of the dark showed under it)
					B.K.Add(Limestone(0.66f + 0.14f * B.Rand(Salt + i * 3 + int32(S) + k * 31)), FVector(Rl, 50.f, H * 0.62f + 15.f), Wc + FVector(0, 0, H * 0.31f - 7.5f), Rp);
					B.K.Add(Limestone(0.6f + 0.14f * B.Rand(Salt + i * 5 + int32(S) + k * 37)), FVector(Rl, 50.f, H * 0.4f), Wc + FVector(0, 0, H * 0.62f + H * 0.2f), Rp);
					B.Box(Wc + FVector(0, 0, H * 0.5f), FVector(Rl * 0.5f, 25.f, H * 0.5f + 20.f), Rp);
				};
				float From = 0.f;
				int32 k = 0;
				for (const FVector2D& Cut : Cuts[Sd])
				{
					Run(From, Cut.X, k++);
					const FVector Lc = FMath::Lerp(Pa, Pb, (Cut.X + Cut.Y) * 0.5f / Len) + Side;
					B.K.Add(Limestone(0.85f), FVector((Cut.Y - Cut.X) * Slope + 24.f, 54.f, H * 1.02f - 215.f), Lc + FVector(0, 0, (H * 1.02f + 215.f) * 0.5f), Rp);
					From = FMath::Max(From, Cut.Y);
				}
				Run(From, Len, k);
			}
			// (look round 4: where a gallery meets a room the vault ran to the room's wall face, and its lowest stones hung
			// below the door's lintel (2.6 m): their cut ends showed in the door's top corners, ragged, off C2 most of all.
			// Where it meets the wall square (within 12 degrees) the vault now starts 15 cm past the wall, and a door head
			// over the lintel's height closes the stretch between; a slanting end is left as it was, its head would stand out
			// of the room's wall.)
			// (A segment may end a few cm past the wall, where the gallery bends at its door: the trim runs on into the next.)
			float Trim[2] = { 0.f, 0.f };
			for (const FWRGraveData::FRoom* Rm : EndRooms)
			{
				if (!Rm || Rm->bSpiral || Rm->bRamp || H < 290.f) continue;
				FVector N;
				const float Oa = OutOf(*Rm, Wa), Ob = OutOf(*Rm, Wb);
				const int32 e = Oa <= Ob ? 0 : 1;
				const float On = OutOf(*Rm, e ? Wb : Wa, &N);
				if (On > WallT + 15.f || On < -10.f || FVector::DotProduct((e ? Wa - Wb : Wb - Wa).GetSafeNormal2D(), N) < 0.978f) continue;
				Trim[e] = FMath::Max(Trim[e], FMath::Min(SegL, WallT + 15.f - On));
				const FVector End = e ? Pb : Pa, In = FVector(Dl.X, Dl.Y, 0.f).GetSafeNormal() * (e ? -1.f : 1.f);
				const float From = FMath::Max(0.f, WallT * 0.5f - On), To = Trim[e] + 12.f;
				if (To - From > 5.f) B.K.Add(Limestone(0.55f + 0.1f * B.Rand(Salt + i * 29 + e)), FVector(To - From, W + 90.f, H + 20.f - 258.f), End + In * ((From + To) * 0.5f) + FVector(0, 0, (H + 20.f + 258.f) * 0.5f), R);
			}
			// The vault: five voussoirs in a half-round over the gallery, every segment (a rib each 2 m).
			const float VaultL = SegL - Trim[0] - Trim[1];
			const FVector VaultM = M + Rp.RotateVector(FVector((Trim[0] - Trim[1]) * 0.5f, 0.f, 0.f));
			for (int32 v = 0; v < (VaultL > 10.f ? 5 : 0); ++v)
			{
				const float Av = PI * (v + 0.5f) / 5.f;
				const FVector Off(0.f, -FMath::Cos(Av) * W * 0.5f, H * 0.78f + FMath::Sin(Av) * W * 0.22f);
				B.K.Add(Limestone(0.58f + 0.1f * (v % 2)), FVector(VaultL, W * 0.34f, 30.f), VaultM + R.RotateVector(Off), Rp + FRotator(0.f, 0.f, FMath::RadiansToDegrees(Av) - 90.f));
			}
			B.Box(M + FVector(0, 0, H + 30.f), FVector(SegL * 0.5f, W * 0.5f + 40.f, 25.f), Rp);
			// A candle niche every 16 m, alternating walls; every other one casts light.
			Since += Len;
			if (Since > 1600.f)
			{
				Since = 0.f;
				const float S = (i % 2) ? 1.f : -1.f;
				// (not in a door's way: on the other wall then)
				bool bInDoor = false;
				for (const FVector2D& Cut : Cuts[S > 0.f ? 1 : 0]) bInDoor |= Len * 0.5f > Cut.X - 30.f && Len * 0.5f < Cut.Y + 30.f;
				const float Sn = bInDoor ? -S : S;
				NicheCandle(B, M + R.RotateVector(FVector(0.f, Sn * (W * 0.5f - 4.f), 160.f)), R + FRotator(0.f, Sn > 0 ? -90.f : 90.f, 0.f), (i / 4) % 2 == 0);
			}
			// Bones stacked along the walls in places (hagues): the Ossuary's galleries are walled with them.
			if (L.Level == 2 && B.Rand(Salt + i * 11) < 0.6f)
			{
				const float S = B.Rand(Salt + i * 13) < 0.5f ? 1.f : -1.f;
				const FVector Wc = M + R.RotateVector(FVector(0.f, S * (W * 0.5f - 18.f), 0.f));
				for (int32 c = 0; c < 4; ++c)
				{
					for (float u = -Len * 0.5f + 12.f; u < Len * 0.5f; u += 24.f)
					{
						// (none across a kit room's door)
						bool bInDoor = false;
						for (const FVector2D& Cut : Cuts[S > 0.f ? 1 : 0]) bInDoor |= u + Len * 0.5f > Cut.X - 10.f && u + Len * 0.5f < Cut.Y + 10.f;
						if (bInDoor) continue;
						const FVector P = Wc + R.RotateVector(FVector(u, 0.f, 20.f + c * 26.f));
						if (c == 2) Skull(B, P, 0.95f, R.Yaw + (S > 0 ? -90.f : 90.f), BoneC());
						else B.K.Disc(Bone(0.85f + 0.1f * (c % 2)), P, R.RotateVector(FVector(0.f, -S, 0.f)), 9.f, 8.f);
					}
				}
			}
		}
		// (slice 8) The bends: each segment runs straight, so where the gallery turns the outer wall's two runs, the floor
		// and the vault part in a wedge onto the dark behind them (K6 to K5 bends all the way). A pier on each wall at every
		// bend (left out where a kit room's door opens there), a round of floor and a cap over the vault close it.
		for (int32 i = 1; i + 1 < Pts.Num(); ++i)
		{
			const FVector J = Pts[i];
			if ((RA && RA->Contains(J + FVector(0, 0, 50.f), 40.f)) || (RB && RB->Contains(J + FVector(0, 0, 50.f), 40.f))) continue;
			const FVector Da = (Pts[i] - Pts[i - 1]).GetSafeNormal2D(), Db = (Pts[i + 1] - Pts[i]).GetSafeNormal2D();
			if (FVector::DotProduct(Da, Db) > 0.9995f) continue;
			const FVector Avg = (Da + Db).GetSafeNormal2D();
			const FVector SideW(-Avg.Y, Avg.X, 0.f);
			const FVector Jl = B.Local(J);
			const FVector Sl = B.T.InverseTransformVectorNoScale(SideW);
			// (look round 4: its top 5 mm under the flags', which it met in the same plane and flickered with; and as wide as
			// a sharp turn's outer corner reaches, as the cap: the galleries now turn square out of their rooms, up to 60 degrees)
			const float HalfTurn = FMath::Acos(FMath::Clamp(float(FVector::DotProduct(Da, Db)), -1.f, 1.f)) * 0.5f;
			const float Reach = 1.f / FMath::Max(0.35f, FMath::Cos(HalfTurn));
			// (tilted to the two runs' mean slope: flat on a ramp, its downhill rim stood out of the floor as a step)
			const float SlopeA = FMath::Atan2(float(Pts[i].Z - Pts[i - 1].Z), float(FVector::Dist2D(Pts[i], Pts[i - 1]))), SlopeB = FMath::Atan2(float(Pts[i + 1].Z - Pts[i].Z), float(FVector::Dist2D(Pts[i + 1], Pts[i])));
			const FVector Al = B.T.InverseTransformVectorNoScale(Avg);
			// (a stair's treads are level: a run of steps counts as flat, the slab tilted toward it stood out of the flat side)
			const float Ramp = (FMath::Abs(SlopeA) < 0.2f ? SlopeA : 0.f) + (FMath::Abs(SlopeB) < 0.2f ? SlopeB : 0.f);
			const FRotator Rf(FMath::RadiansToDegrees(FMath::Clamp(Ramp * 0.5f, -0.2f, 0.2f)), FMath::RadiansToDegrees(FMath::Atan2(Al.Y, Al.X)), 0.f);
			// (A slab across the joint only as long as the wedge it closes: the round one reached 1.5 m along each run, out
			// through a room's door as a curved lip on its floor, and over the next steps as a landing.)
			const bool bMild = HalfTurn < FMath::DegreesToRadians(15.f);
			const float Lj = 2.f * (W * 0.5f + 20.f) * FMath::Tan(HalfTurn) + 40.f;
			B.K.Add(Limestone(0.66f + 0.1f * B.Rand(Salt + i * 17)), FVector(Lj, W * Reach + 30.f, 10.f), Jl + FVector(0, 0, -6.5f), Rf);
			const float Outer = FVector::DotProduct(Db - Da, SideW) > 0.f ? -1.f : 1.f;
			for (const float S : { -1.f, 1.f })
			{
				bool bDoor = false;
				for (const FDoor& Dr : Doors) bDoor |= FVector::Dist2D(Dr.At, J) < 320.f && FVector::DotProduct(Dr.Out, SideW * S) > 0.3f;
				if (bDoor) continue;
				const FVector Pc = Jl + Sl * S * (W * 0.5f + 25.f);
				B.K.Add(Limestone(0.62f + 0.1f * B.Rand(Salt + i * 19 + int32(S))), FVector(76.f, 76.f, H + 50.f), Pc + FVector(0, 0, (H + 50.f) * 0.5f - 30.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
				B.Box(Pc + FVector(0, 0, H * 0.5f), FVector(30.f, 30.f, H * 0.5f));
				// (look round 4: on a sharp turn's outer side the two runs part wider than the pier: the dark, the sky through
				// the ground's culled underside, showed in the slit. A wall piece along the turn's middle closes it.)
				if (S == Outer && HalfTurn > FMath::DegreesToRadians(10.f))
				{
					const float Span = 2.f * (W * 0.5f + 50.f) * FMath::Tan(HalfTurn) + 40.f;
					const FRotator Ra(0.f, FMath::RadiansToDegrees(FMath::Atan2(Sl.X, -Sl.Y)), 0.f);
					B.K.Add(Limestone(0.64f + 0.1f * B.Rand(Salt + i * 23)), FVector(Span, 50.f, H + 50.f), Jl + Sl * S * (W * 0.5f * Reach + 25.f) + FVector(0, 0, (H + 50.f) * 0.5f - 30.f), Ra);
					B.Box(Jl + Sl * S * (W * 0.5f * Reach + 25.f) + FVector(0, 0, H * 0.5f), FVector(Span * 0.5f, 25.f, H * 0.5f), Ra);
				}
			}
			// (the cap the same: the round one stood out of the Chandelier Hall's wall over a door, a stone shelf)
			if (bMild) B.K.Add(Limestone(0.56f), FVector(Lj + 40.f, W * Reach + 110.f, 46.f), Jl + FVector(0, 0, H + 8.f), FRotator(0.f, Rf.Yaw, 0.f));
			else B.K.Add(Limestone(0.56f), FVector(W * Reach + 110.f, W * Reach + 110.f, 46.f), Jl + FVector(0, 0, H + 8.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		}
	}

	bool Build(FBuild& B, AWRGraveScenery* A)
	{
		if (A->Kind == TEXT("room")) Room(B, A);
		else if (A->Kind == TEXT("link")) Link(B, A);
		else return false;
		return true;
	}
}
