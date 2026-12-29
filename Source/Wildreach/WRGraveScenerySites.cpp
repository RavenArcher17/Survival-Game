// The Graveyard's hand sites (GY 2.4 H1-H13) and kit POIs (GY 2.4 kit table; the crypt mouths and holes that are the
// catacombs' doors): each tells its part of the story with no words (GY 2.20). Built on the forest's FBuild with the
// Graveyard kit (WRGraveLook.h). Local space: the site's ground point, +X its facing.

#include "WRGraveWorld.h"
#include "WRGraveLook.h"
#include "WRGraveTypes.h"
#include "WRLand.h"
#include "Components/BoxComponent.h"

using namespace WRGraveLook;

namespace WRGraveSitesImpl
{
	/** A small stone chapel with a pitched slate roof (H1, intact; the shrine dais stands in its yard): walls of dressed
	 *  stone on their footings (its floor at the highest ground under it, a step or two down from its door), buttresses
	 *  between its bays and diagonal ones at its corners, a lancet with leaded glass in each bay (candlelight in them at
	 *  night), its door under a pointed arch and a hood in the east gable, stone gables carrying a slate roof, a bellcote
	 *  on the west gable, a cross on the east. Front (door) at +X. (Slice 8: it was a dark box with lit slots for windows,
	 *  the gables stepped, standing on the ground's line at its middle.) */
	void SmallChapel(FBuild& B, const FVector& Base, float Yaw, float Len, float Wd, float H, bool bRoof)
	{
		const FRotator R(0.f, Yaw, 0.f);
		const auto P = [&](float X, float Y, float Z) { return Base + R.RotateVector(FVector(X, Y, Z)); };
		const auto P2 = [&](float X, float Y) { const FVector V = P(X, Y, 0.f); return FVector2D(V.X, V.Y); };
		const float T = 70.f, Z0 = Base.Z;
		const FSurf S = Limestone(0.98f);
		const FSurf Glow = Candle(2.2f);
		const float Sill = 150.f, Spring = 330.f, Win = 90.f;
		for (const float Sg : { -1.f, 1.f })
		{
			for (int32 b = 0; b < 3; ++b)
			{
				const float X0 = -Len * 0.5f + b * Len / 3.f, X1 = X0 + Len / 3.f, Xm = (X0 + X1) * 0.5f;
				StoneWall(B, P2(X0, Sg * Wd * 0.5f), P2(X1, Sg * Wd * 0.5f), Z0, H, T, S, 40 + b * 7 + int32(Sg), Sill - 7.f, true, 0.f, false, true, Win, Sill, Spring + Win * 0.87f + 10.f);
				Lancet(B, P(Xm, Sg * Wd * 0.5f, 0.f), Yaw + Sg * 90.f, Win, Sill, Spring, T, S, true, &Glow);
				if (b > 0) Buttress(B, P(X0, Sg * (Wd * 0.5f + T * 0.5f), 0.f), Yaw + Sg * 90.f, 64.f, 110.f, H * 0.86f, S);
			}
		}
		for (const float Ex : { -1.f, 1.f }) for (const float Sg : { -1.f, 1.f })
		{
			Buttress(B, P(Ex * (Len * 0.5f + T * 0.3f), Sg * (Wd * 0.5f + T * 0.3f), 0.f), Yaw + FMath::RadiansToDegrees(FMath::Atan2(Sg, Ex)), 64.f, 100.f, H * 0.8f, S);
		}
		// The gable walls: the west solid, the east with its door.
		StoneWall(B, P2(-Len * 0.5f, -Wd * 0.5f - T * 0.5f), P2(-Len * 0.5f, Wd * 0.5f + T * 0.5f), Z0, H, T, S, 60, Sill - 7.f, false, 0.f, true, true);
		StoneWall(B, P2(Len * 0.5f, -Wd * 0.5f - T * 0.5f), P2(Len * 0.5f, Wd * 0.5f + T * 0.5f), Z0, H, T, S, 61, 0.f, false, 0.f, true, true, 160.f, 0.f, 170.f + 139.f + 14.f);
		Lancet(B, P(Len * 0.5f, 0.f, 0.f), Yaw, 160.f, 0.f, 170.f, T, S, false, nullptr);
		// The door, open a hand's width: candlelight on the floor inside. Steps down to the ground outside it.
		B.K.Add(Timber(0.7f), FVector(8.f, 150.f, 270.f), P(Len * 0.5f - 30.f, 30.f, 135.f), FRotator(0.f, Yaw + 25.f, 0.f));
		for (int32 k = 0; k < 2; ++k) B.K.Add(Iron(), FVector(9.f, 9.f, 2.f), P(Len * 0.5f - 25.f + 30.f * k, 40.f + 10.f * k, 120.f), FRotator(0.f, Yaw + 25.f, 0.f));
		{
			const FVector Out = P(Len * 0.5f + T * 0.5f + 40.f, 0.f, 0.f);
			const float Drop = Z0 - GZ(B, float(Out.X), float(Out.Y));
			const int32 Steps = FMath::Clamp(FMath::CeilToInt(Drop / 22.f), 1, 12);
			for (int32 k = 0; Drop > 8.f && k < Steps; ++k)
			{
				const float Zt = -Drop * (k + 1) / (Steps + 1), Zb = -Drop - 30.f;
				const FVector C = P(Len * 0.5f + T * 0.5f + 30.f + 50.f * k, 0.f, (Zt + Zb) * 0.5f);
				B.K.Add(GreyStone(0.95f - 0.04f * (k % 2)), FVector(60.f, 220.f - 4.f * k, Zt - Zb), C, R);
				B.Box(C, FVector(30.f, 110.f, (Zt - Zb) * 0.5f), R);
			}
		}
		if (bRoof)
		{
			const float Rise = PitchRoof(B, FVector(Base.X, Base.Y, 0.f), Yaw, Len, Wd, T, Z0 + H, 45.f, S, 70, 45.f);
			// The bellcote on the west gable's apex: a pier with an arched opening, a little bell, its own gabled cap.
			B.K.Add(S, FVector(T, 130.f, 240.f), P(-Len * 0.5f, 0.f, H + Rise + 90.f), R);
			B.K.Add(Black(0.5f), FVector(T + 4.f, 64.f, 100.f), P(-Len * 0.5f, 0.f, H + Rise + 120.f), R);
			PointedArch(B, P(-Len * 0.5f, 0.f, H + Rise + 70.f), Yaw, 64.f, 100.f, 10.f, T + 8.f, S.Dim(1.1f), 3);
			B.K.Add(Bronze(1.f), FVector(40.f, 40.f, 44.f), P(-Len * 0.5f, 0.f, H + Rise + 112.f), R, EWRLookMesh::Cone);
			Gen(B, TEXT("SM_GraveGable_A"), S.Dim(1.06f), P(-Len * 0.5f, 0.f, H + Rise + 210.f + 30.f), R, FVector((T + 24.f) / 100.f, 1.56f, 0.6f));
			// A stone cross on the east gable's apex.
			B.K.Add(S.Dim(1.1f), FVector(16.f, 16.f, 100.f), P(Len * 0.5f, 0.f, H + Rise + 60.f + 50.f), R);
			B.K.Add(S.Dim(1.1f), FVector(16.f, 56.f, 16.f), P(Len * 0.5f, 0.f, H + Rise + 60.f + 72.f), R);
		}
		// Inside: swept flags, a candle stand by the altar, the altar cloth (someone keeps it).
		B.K.Add(Limestone(0.8f), FVector(Len - T, Wd - T, 6.f), P(0.f, 0.f, 3.f), R);
		B.K.Add(GreyStone(0.9f), FVector(80.f, 180.f, 100.f), P(-Len * 0.5f + 140.f, 0.f, 50.f), R);
		B.K.Add(Linen(1.f), FVector(84.f, 190.f, 4.f), P(-Len * 0.5f + 140.f, 0.f, 102.f), R);
		for (int32 c = 0; c < 7; ++c)
		{
			const FVector Cp = P(-Len * 0.5f + 230.f, -150.f + c * 50.f, 120.f + 15.f * (c % 2));
			B.K.Add(Wax(1.f), FVector(6.f, 6.f, 22.f), Cp, R, EWRLookMesh::Cylinder);
			B.K.Add(Candle(6.f), FVector(3.f, 3.f, 6.f), Cp + FVector(0, 0, 14.f), R, EWRLookMesh::Cone);
		}
		B.Lamp(P(-Len * 0.5f + 250.f, 0.f, 200.f), CandleC(), 1400.f, 1100.f);
		B.Lamp(P(0.f, 0.f, 250.f), CandleC(), 900.f, 900.f);
	}

	/** A roofed timber lychgate where the coffin rested (H1): two pairs of oak posts on stone pads, tie beams, a braced
	 *  frame, a stone-slate roof with bargeboards at its gables, the coffin stone (a low slab) under it. The path runs
	 *  through along +X. */
	void Lychgate(FBuild& B, const FVector& Base, float Yaw)
	{
		const FRotator R(0.f, Yaw, 0.f);
		const auto P = [&](float X, float Y, float Z) { return Base + R.RotateVector(FVector(X, Y, Z)); };
		for (const float X : { -140.f, 140.f }) for (const float Y : { -150.f, 150.f })
		{
			const FVector Pad = P(X, Y, 0.f);
			const float Foot = Base.Z - GZ(B, float(Pad.X), float(Pad.Y)) + 30.f;
			B.K.Add(GreyStone(0.9f), FVector(56.f, 56.f, 34.f + Foot), P(X, Y, (34.f - Foot) * 0.5f), R);
			B.K.Add(Timber(0.7f), FVector(24.f, 24.f, 270.f), P(X, Y, 165.f), R);
			B.Box(P(X, Y, 160.f), FVector(14.f, 14.f, 145.f), R);
		}
		for (const float Y : { -150.f, 150.f }) B.K.Add(Timber(0.7f), FVector(360.f, 26.f, 26.f), P(0.f, Y, 300.f), R);
		for (const float X : { -140.f, 140.f })
		{
			B.K.Add(Timber(0.7f), FVector(26.f, 380.f, 24.f), P(X, 0.f, 312.f), R);
			for (const float Y : { -1.f, 1.f }) B.K.Rod(Timber(0.65f), P(X, Y * 150.f, 250.f), P(X, Y * 90.f, 300.f), 10.f, true);
			// The king post and the collar under the ridge.
			B.K.Add(Timber(0.7f), FVector(18.f, 18.f, 120.f), P(X, 0.f, 380.f), R);
		}
		// (each pitch rolled +S: a roll lowers +Y; rolled -S the slates stood up from the eaves in a V)
		for (const float S : { -1.f, 1.f })
		{
			for (int32 c = 0; c < 6; ++c)
			{
				const float D = (c + 0.5f) * 250.f / 6.f;
				B.K.Add(Slates(0.8f + 0.1f * (c % 2)), FVector(440.f, 48.f, 5.f), P(0.f, S * (206.f - D * 0.71f), 306.f + D * 0.71f + 0.8f * (c % 2)), R + FRotator(0.f, 0.f, S * 45.f));
			}
			B.K.Add(Black(0.6f), FVector(430.f, 240.f, 8.f), P(0.f, S * 118.f, 384.f) , R + FRotator(0.f, 0.f, S * 45.f));
			// The bargeboards at each gable along the rake.
			for (const float E : { -1.f, 1.f }) B.K.Add(OldWood(0.8f), FVector(5.f, 270.f, 26.f), P(E * 222.f, S * 104.f, 392.f), R + FRotator(0.f, 0.f, S * 45.f));
		}
		B.K.Add(GreyStone(0.9f), FVector(450.f, 26.f, 26.f), P(0.f, 0.f, 458.f), R + FRotator(0.f, 0.f, 45.f));
		B.K.Add(GreyStone(0.8f), FVector(200.f, 70.f, 50.f), P(0.f, 70.f, 25.f), R);
		B.K.Add(Lichen(0.85f), FVector(120.f, 60.f, 2.f), P(-20.f, 70.f, 51.f), R);
		B.Box(P(0.f, 70.f, 25.f), FVector(100.f, 35.f, 25.f), R);
	}

	/** A dug-out grave: the soil heaved up and out from below, the stone pushed over, a hole going down (H3, the Rising). */
	void DugFromBelow(FBuild& B, const FVector& Base, float Yaw, int32 Salt)
	{
		const FRotator R(0.f, Yaw, 0.f);
		B.K.Add(Black(0.35f), FVector(120.f, 70.f, 4.f), Base + R.RotateVector(FVector(80.f, 0.f, 1.f)), R);
		for (int32 k = 0; k < 7; ++k)
		{
			const float A = k * 2.f * PI / 7.f;
			B.K.Add(Soil(0.8f + 0.2f * B.Rand(Salt + k)), FVector(70.f, 50.f, 26.f), Base + R.RotateVector(FVector(80.f + FMath::Cos(A) * 90.f, FMath::Sin(A) * 60.f, 12.f)), R + FRotator(-20.f * FMath::Cos(A), FMath::RadiansToDegrees(A), 20.f * FMath::Sin(A)));
		}
		Headstone(B, Base + R.RotateVector(FVector(-30.f, 30.f, 0.f)), Yaw + 20.f, 0, 60.f, 0.f, true, false, false, Salt);
	}
}

namespace WRGraveSites
{
	using namespace WRGraveSitesImpl;

	// ---------------------------------------------------------------- H1 The Lychgate Chapel
	void LychgateChapel(FBuild& B)
	{
		// A small intact chapel beside camp 2, its roof sound, candles burning, the floor swept (GY H1): someone still keeps
		// it. The Great Shrine of the Lantern (its dais placed by the shrine rows) stands in its yard; Morwen keeps the
		// lantern rack along its south wall. The yard wall has the lychgate on the road side (west, toward the Coast Road).
		// (its floor at the highest ground under it: on the slope it stands on a footing, steps down from its door)
		const float Z = GroundRange(B, FVector2D::ZeroVector, 680.f, 420.f).Y + 4.f;
		SmallChapel(B, FVector(0.f, 0.f, Z), 0.f, 1200.f, 700.f, 520.f, true);
		Lychgate(B, GAt(B, -1700.f, 0.f), 0.f);
		const TArray<FVector2D> Yard = { FVector2D(-1700.f, 250.f), FVector2D(-1700.f, 1250.f), FVector2D(1300.f, 1250.f), FVector2D(1300.f, -1250.f), FVector2D(-1700.f, -1250.f), FVector2D(-1700.f, -250.f) };
		for (int32 i = 0; i + 1 < Yard.Num(); ++i) DryWall(B, Yard[i], Yard[i + 1], 110.f, 11 + i);
		// The lantern rack: a timber frame along the chapel's south wall, three shelves of lanterns, a trimming bench.
		for (int32 p = 0; p < 4; ++p) B.K.Add(Timber(0.7f), FVector(14.f, 14.f, 220.f), GAt(B, -500.f + p * 330.f, 620.f, 110.f));
		for (int32 s = 0; s < 3; ++s)
		{
			B.K.Add(Timber(0.65f), FVector(1000.f, 40.f, 5.f), GAt(B, 0.f, 620.f, 60.f + s * 60.f));
			for (int32 l = 0; l < 18; ++l)
			{
				const FVector L = GAt(B, -470.f + l * 55.f, 620.f, 78.f + s * 60.f);
				B.K.Add(Paper(0.9f), FVector(18.f, 18.f, 24.f), L, FRotator::ZeroRotator, EWRLookMesh::Cylinder);
				if ((l + s) % 3 != 0) B.N.Add(GraveLight(3.f), FVector(19.f, 19.f, 24.f), L, FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			}
		}
		B.K.Add(Timber(0.7f), FVector(200.f, 50.f, 60.f), GAt(B, 700.f, 760.f, 30.f));
		B.K.Add(Wax(1.f), FVector(30.f, 20.f, 8.f), GAt(B, 690.f, 760.f, 64.f));
		B.Lamp(GAt(B, 0.f, 700.f, 180.f), GraveLightC(), 900.f, 900.f);
		B.Box(GAt(B, 0.f, 620.f, 110.f), FVector(500.f, 25.f, 110.f));
		// (round 2) Its lights by night outside: a lantern on a bracket by the door, one hung under the lychgate's ridge.
		B.K.Rod(Iron(), GAt(B, 700.f, 160.f, 300.f), GAt(B, 740.f, 160.f, 300.f), 3.f);
		B.K.Add(Black(), FVector(22.f, 22.f, 30.f), GAt(B, 740.f, 160.f, 270.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		B.N.Add(Candle(5.f), FVector(16.f, 16.f, 22.f), GAt(B, 740.f, 160.f, 270.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		B.Lamp(GAt(B, 760.f, 160.f, 260.f), CandleC(), 9000.f, 1500.f);
		{
			const FVector L = GAt(B, -1700.f, 0.f) + FVector(0, 0, 300.f);
			B.Line(L + FVector(0, 0, 70.f), L + FVector(0, 0, 18.f), 0.6f, 0.f, RopeC(), 2);
			B.K.Add(Paper(0.85f), FVector(24.f, 24.f, 32.f), L, FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			B.N.Add(GraveLight(4.f), FVector(25.f, 25.f, 32.f), L, FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			B.Lamp(L, GraveLightC(), 8000.f, 1300.f);
		}
		Surrounds(B, 1900.f, 3800.f, 6, 101);
	}

	// ---------------------------------------------------------------- H2 Row of the Named
	void RowOfNamed(FBuild& B)
	{
		// 120 headstones in perfect rows, each with a lantern on top and a name (GY H2): the Mourners' own, kept upright and
		// level. Dig any: no body, a lantern with a paper name tag inside (the cenotaph reveal). One is full (S2). Five dark
		// tōrō stand along the north side (Morwen's first quest lights them at night: the spots carry the flame). (Slice 8:
		// every plot was kerbed and filled with white chalk, a white waffle from the road. Now trim turf mounds, a low kerb
		// on every third row, the stones in two greys, a lantern lit at the foot of a few; hollies at the field's corners.)
		for (int32 r = 0; r < 10; ++r)
		{
			for (int32 c = 0; c < 12; ++c)
			{
				const int32 Salt = r * 37 + c;
				// (the rows bow a little with the ground, and each stone stands a hand off its neighbours' line)
				const float X0r = -1350.f + r * 300.f, Y0r = -1000.f + c * 180.f;
				const float X = X0r + 26.f * FMath::Sin(Y0r * 0.0016f + r * 0.4f) + 12.f * (B.Rand(Salt + 500) - 0.5f), Y = Y0r + 30.f * FMath::Sin(X0r * 0.0011f) + 10.f * (B.Rand(Salt + 510) - 0.5f);
				const FVector Base = GAt(B, X, Y);
				const float Hs = 94.f + 22.f * B.Rand(Salt + 530);
				Headstone(B, Base, 2.f * (B.Rand(Salt + 520) - 0.5f), 2, Hs, 1.5f * B.Rand(Salt + 525), false, false, true, Salt);
				// The name: a paper tag on the pillar's face, yellowed.
				B.K.Add(Paper(0.75f), FVector(2.f, 22.f, 8.f), Base + FVector(14.f, 0.f, Hs * 0.38f));
				Mound(B, Base + FVector(105.f, 0.f, 0.f), 0.f, 185.f, 78.f, 16.f, Turf(0.92f + 0.12f * B.Rand(Salt + 540)));
				if (r % 3 == 1)
				{
					for (const float Sg : { -1.f, 1.f }) B.K.Add(GreyStone(0.85f), FVector(196.f, 10.f, 14.f), Base + FVector(105.f, Sg * 46.f, 3.f));
					B.K.Add(GreyStone(0.85f), FVector(10.f, 100.f, 14.f), Base + FVector(204.f, 0.f, 3.f));
				}
				if (B.Rand(Salt + 550) < 0.1f)
				{
					B.K.Add(Paper(0.85f), FVector(16.f, 16.f, 22.f), Base + FVector(195.f, 30.f, 12.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
					B.N.Add(GraveLight(3.f), FVector(17.f, 17.f, 22.f), Base + FVector(195.f, 30.f, 12.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
				}
			}
		}
		for (int32 i = 0; i < 5; ++i) Toro(B, GAt(B, -2400.f + 1200.f * i, -1150.f), 90.f, 1.f, false, 0.f, true);
		for (const FVector2D& H : { FVector2D(-1750.f, -1350.f), FVector2D(1750.f, -1350.f), FVector2D(-1750.f, 1350.f), FVector2D(1750.f, 1350.f) })
		{
			const float Hy = 850.f + 300.f * B.Rand(int32(H.X + 7.f * H.Y));
			Yew(B, GAt(B, H.X, H.Y), Hy, Hy * 0.8f, 2300 + int32(H.X * 0.01f + H.Y * 0.03f));
		}
		Surrounds(B, 2200.f, 4000.f, 5, 102);
	}

	// ---------------------------------------------------------------- H3 The Dog Graves
	void DogGraves(FBuild& B)
	{
		// Small graves beside human ones, a collar hung on each stone (GY H3; church grim, Xolotl): the dogs were buried
		// with their people. Two are dug out from below, the soil pushed up, not down: the Gravehounds rise from the
		// ground (a den lies here: the creature track's). (Slice 8: a grid of the same stone; now each its own, on mounds.)
		for (int32 r = 0; r < 4; ++r)
		{
			for (int32 c = 0; c < 6; ++c)
			{
				const int32 Salt = r * 19 + c;
				const float X = -500.f + r * 300.f + 30.f * (B.Rand(Salt + 300) - 0.5f), Y = -550.f + c * 220.f + 24.f * (B.Rand(Salt + 310) - 0.5f);
				const FVector Base = GAt(B, X, Y);
				Grave(B, Base, 4.f * (B.Rand(Salt + 320) - 0.5f), Salt * 11 + 3, c % 3 == 0 ? 1 : B.Rand(Salt + 330) < 0.3f ? 3 : 0);
				// The dog's grave beside, small, with its own little stone and a collar on it.
				const FVector Dog = GAt(B, X + 20.f, Y + 100.f);
				if ((r * 6 + c) == 7 || (r * 6 + c) == 16) { DugFromBelow(B, Dog, 0.f, r * 31 + c); continue; }
				Headstone(B, Dog, 6.f * (B.Rand(Salt + 340) - 0.5f), B.Rand(Salt + 350) < 0.3f ? 3 : 0, 38.f + 10.f * B.Rand(Salt + 360), 3.f * B.Rand(Salt + 370), false, false, false, r * 23 + c + 400);
				Mound(B, Dog + FVector(50.f, 0.f, 0.f), 0.f, 95.f, 46.f, 10.f, Turf(0.85f + 0.15f * B.Rand(Salt)));
				B.Limb(Dog + FVector(6.f, -14.f, 30.f), Dog + FVector(6.f, 14.f, 30.f), 1.4f, 1.4f, Rgb(80, 50, 30) * 0.5f, 5);
				B.Limb(Dog + FVector(6.f, -14.f, 30.f), Dog + FVector(8.f, 0.f, 12.f), 1.4f, 1.4f, Rgb(80, 50, 30) * 0.5f, 5);
				B.Limb(Dog + FVector(6.f, 14.f, 30.f), Dog + FVector(8.f, 0.f, 12.f), 1.4f, 1.4f, Rgb(80, 50, 30) * 0.5f, 5);
				B.Ball(Dog + FVector(9.f, 0.f, 11.f), 2.f, Rgb(160, 120, 50) * 0.6f, 0.4f);
			}
		}
		Surrounds(B, 1300.f, 3200.f, 6, 103);
	}

	// ---------------------------------------------------------------- H4 The Ford of Washing
	void FordOfWashing(FBuild& B, AWRGraveScenery* A)
	{
		// A chalk-stream ford where grave-clothes lie on the stones, half washed, a wooden washing bat left beside them (GY
		// H4; the washer at the ford): she was washing the clothes of the next to die, and stopped. Stepping stones cross.
		// (Round 2: no water showed, and the stones lay along the site's facing, wherever the stream ran. Now laid on the
		// stream itself: its line here from the file's stream, the water widened into a still shallow at the ford over a
		// bed of pale flint gravel, the stepping stones across it, the washing stones on its near bank.)
		const FWRGraveData& D = FWRGraveData::Get();
		FVector2D Along(1.f, 0.f), At(0.f, 0.f);
		float Best = 1.0e9f, Wd = 400.f, Level = 0.f;
		const bool bOwnBed = D.bMapFile && D.Stream.Num() > 30;   // (the stream's own water is wide and level here: WRGraveScenery Stream)
		for (int32 i = 0; i + 1 < D.Stream.Num(); ++i)
		{
			const FVector P0 = B.Local(FVector(D.Stream[i].X, D.Stream[i].Y, D.Stream[i].Z)), P1 = B.Local(FVector(D.Stream[i + 1].X, D.Stream[i + 1].Y, D.Stream[i + 1].Z));
			const FVector Q = FMath::ClosestPointOnSegment(FVector::ZeroVector, FVector(P0.X, P0.Y, 0.f), FVector(P1.X, P1.Y, 0.f));
			if (Q.Size2D() < Best) { Best = float(Q.Size2D()); At = FVector2D(Q.X, Q.Y); Along = FVector2D(P1.X - P0.X, P1.Y - P0.Y).GetSafeNormal(); Wd = FMath::Lerp(D.Stream[i].W, D.Stream[i + 1].W, 0.5f) + 60.f; Level = float(FMath::Min(P0.Z, P1.Z)); }
		}
		if (Best > 3000.f) { At = FVector2D::ZeroVector; Along = FVector2D(1.f, 0.f); }
		const FVector2D Across(-Along.Y, Along.X);
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Along.Y, Along.X));
		const auto Pt = [&](float u, float v) { return At + Along * u + Across * v; };
		float Zw = 1.0e9f;
		for (int32 k = -2; k <= 2; ++k) { const FVector2D P = Pt(k * 150.f, 0.f); Zw = FMath::Min(Zw, GZ(B, P.X, P.Y)); }
		Zw += 16.f;
		// The shallow: still water 9 m along the stream and 6 m across, its edge gravel.
		if (bOwnBed) { Zw = Level; Wd = 300.f; }
		else WaterPond(A, FVector(At, Zw), 480.f, 300.f + Wd * 0.2f, Yaw);
		static const TCHAR* Peb[3] = { TEXT("SM_Pebbles_A"), TEXT("SM_Pebbles_B"), TEXT("SM_Pebbles_C") };
		for (int32 k = 0; k < 10; ++k)
		{
			const float Ang = 2.f * PI * k / 10.f;
			const FVector2D P = Pt(FMath::Cos(Ang) * 520.f, FMath::Sin(Ang) * (340.f + Wd * 0.2f));
			Gen(B, Peb[k % 3], Chalk(0.85f + 0.15f * B.Rand(k)), FVector(P, GZ(B, P.X, P.Y) - 3.f), FRotator(0.f, FMath::RadiansToDegrees(Ang) + Yaw + 90.f, 0.f), FVector(0.55f, 0.5f, 0.8f));
		}
		for (int32 k = 0; k < 40; ++k)
		{
			const FVector2D P = Pt((B.Rand(k * 3) - 0.5f) * 800.f, (B.Rand(k * 3 + 1) - 0.5f) * 500.f);
			B.K.Add(Chalk(0.85f + 0.2f * B.Rand(k)), FVector(16.f + 10.f * B.Rand(k + 9), 12.f + 8.f * B.Rand(k + 11), 7.f), FVector(P, Zw - 10.f), FRotator(0.f, 360.f * B.Rand(k + 13), 0.f));
		}
		// The stepping stones across it, flat-topped, standing a hand out of the water.
		for (int32 s = -3; s <= 3; ++s)
		{
			const FVector2D P = Pt(30.f * FMath::Sin(s * 1.3f), s * 95.f);
			const FVector C(P, Zw + 8.f);
			const FRotator R(0.f, Yaw + 20.f * s, 0.f);
			B.K.Add(GreyStone(0.8f + 0.1f * (s % 2)), FVector(80.f, 70.f, 60.f), C + FVector(0, 0, -22.f), R, EWRLookMesh::Cylinder);
			B.K.Add(Moss(0.7f), FVector(60.f, 50.f, 2.f), C + FVector(-10.f, 6.f, 8.f), R, EWRLookMesh::Cylinder);
			B.Box(C + FVector(0, 0, -20.f), FVector(38.f, 34.f, 28.f), R);
		}
		// The washing stones on the near bank, the cloth draped over them, folds trailing into the water.
		const FVector2D Bank = Pt(-150.f, -(340.f + Wd * 0.2f) - 60.f);
		for (int32 k = 0; k < 3; ++k)
		{
			const FVector2D P = Bank + Along * (k * 110.f);
			const FVector G(P, GZ(B, P.X, P.Y));
			const FRotator R(0.f, Yaw + 15.f * k, 0.f);
			B.K.Add(Limestone(0.85f), FVector(120.f, 80.f, 34.f), G + FVector(0, 0, 10.f), R);
			B.K.Add(Linen(1.f), FVector(110.f, 90.f, 3.f), G + FVector(0, 0, 29.f), R + FRotator(4.f, 5.f, 6.f));
			B.K.Add(Linen(0.95f), FVector(60.f, 80.f, 3.f), FVector(G.X, G.Y, G.Z) + FVector(Across.X, Across.Y, 0.f) * 50.f + FVector(0, 0, 10.f), R + FRotator(0.f, 0.f, -40.f));
		}
		// The bat (the keepsake spot sits on it), a basket of clothes.
		const FVector2D Bt = Bank + Along * 300.f;
		B.K.Add(OldWood(0.9f), FVector(46.f, 12.f, 3.f), GAt(B, Bt.X, Bt.Y, 30.f), FRotator(0.f, Yaw + 30.f, 0.f));
		B.K.Add(Sackcloth(0.9f), FVector(70.f, 50.f, 30.f), GAt(B, Bt.X - Across.X * 120.f, Bt.Y - Across.Y * 120.f, 15.f), FRotator(0.f, Yaw, 0.f), EWRLookMesh::Cylinder);
		Surrounds(B, 1400.f, 3200.f, 4, 404);
	}

	// ---------------------------------------------------------------- H5 Smith's Row
	void SmithsRow(FBuild& B)
	{
		// Ash-graves on the Volcanic border (GY H5): slag headstones in three rows, a smith's hammer laid on each grave, an
		// anvil set up as a marker on the last (the iron in it still good: the cache). The Mourners buried other peoples'
		// dead too. Ash lies in drifts against the stones' north faces.
		for (int32 r = 0; r < 3; ++r)
		{
			for (int32 c = 0; c < 6; ++c)
			{
				const FVector Base = GAt(B, -600.f + r * 300.f + 70.f * (B.Rand(r * 7 + c + 60) - 0.5f), -700.f + c * 260.f + 60.f * (B.Rand(r * 7 + c + 70) - 0.5f));
				const int32 Q = r * 6 + c;
				Headstone(B, Base, 9.f * (B.Rand(r * 7 + c + 80) - 0.5f), Q % 5 == 3 ? 1 : 0, 55.f + 80.f * B.Rand(r * 11 + c), Q % 4 == 1 ? 9.f + 6.f * B.Rand(Q) : 2.f * B.Rand(c + r * 3), Q == 4 || Q == 13, false, true, r * 13 + c, B.Rand(Q + 90) < 0.7f);
				Mound(B, Base + FVector(105.f, 0.f, 0.f), 0.f, 185.f, 80.f, 12.f + 6.f * B.Rand(r + c * 5), FSurf::Cloth(Rgb(84, 80, 76) * 0.45f));
				B.K.Rod(OldWood(0.75f), Base + FVector(80.f, -12.f, 12.f), Base + FVector(140.f, 16.f, 12.f), 4.f);
				B.K.Add(Iron(), FVector(10.f, 22.f, 9.f), Base + FVector(144.f, 18.f, 14.f), FRotator(0.f, 25.f, 0.f));
				Mound(B, Base + FVector(0.f, -55.f, 0.f), 0.f, 60.f, 110.f, 16.f, FSurf::Cloth(Rgb(96, 92, 88) * 0.45f));   // (the ash drifted against its north face)
			}
		}
		// The anvil on its oak block.
		const FVector Av = GAt(B, 260.f, -340.f);
		B.K.Add(Timber(0.7f), FVector(70.f, 70.f, 60.f), Av + FVector(0, 0, 30.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		B.K.Add(Iron(), FVector(70.f, 28.f, 22.f), Av + FVector(0, 0, 72.f));
		B.K.Add(Iron(), FVector(40.f, 22.f, 18.f), Av + FVector(0, 0, 90.f));
		B.K.Spike(Iron(), Av + FVector(20.f, 0, 92.f), FVector::ForwardVector, 18.f, 44.f);
		B.Box(Av + FVector(0, 0, 50.f), FVector(38.f, 38.f, 50.f));
		Surrounds(B, 1300.f, 3000.f, 5, 105, true);
	}

	// ---------------------------------------------------------------- H6 The Seven Names
	void SevenNames(FBuild& B, AWRGraveScenery* A)
	{
		// A great mausoleum with seven name plates on its bronze door, six filled in, one blank, the chisel left on the step
		// beside it (GY H6; S4: bring the chisel to the plate and carve, and the door opens on the seventh crypt). The
		// G2 lesser shrine stands before it.
		const FVector Base = GAt(B, 0.f, 0.f);
		Mausoleum(B, Base, 0.f, 900.f, 1200.f, 700.f, 4, 61);
		// The plates: seven bronze plates in a column beside the door; six with names, the last blank.
		for (int32 p = 0; p < 7; ++p)
		{
			const FVector Pl = Base + FVector(604.f, 230.f, 150.f + p * 56.f);
			B.K.Add(Bronze(1.f), FVector(4.f, 110.f, 40.f), Pl);
			if (p < 6) for (int32 l = 0; l < 3; ++l) B.K.Add(Verdigris(0.8f), FVector(5.f, 70.f - l * 12.f, 4.f), Pl + FVector(1.f, 0.f, -10.f + l * 10.f));
		}
		// The chisel on the step (its keepsake spot).
		B.K.Rod(Iron(), Base + FVector(662.f, 180.f, 51.f), Base + FVector(678.f, 205.f, 51.f), 2.f);
		// The seventh crypt: the bronze leaves shut, or swung open on a dark stair down (S4, the state's flag).
		A->StateFlag = TEXT("seventh");
		A->StateOff = NewObject<USceneComponent>(A);
		A->StateOff->SetupAttachment(A->GetRootComponent());
		A->StateOff->RegisterComponent();
		A->StateOn = NewObject<USceneComponent>(A);
		A->StateOn->SetupAttachment(A->GetRootComponent());
		A->StateOn->RegisterComponent();
		if (!B.bServer)
		{
			TArray<FWRLookBlock> Off, On;
			WRLookKit::FKit KOff(B.T, Off), KOn(B.T, On);
			// (the door 210 wide and 3 m tall from the floor 48 cm up the steps: WRGraveLook::Mausoleum)
			KOff.Add(Verdigris(1.f), FVector(10.f, 208.f, 300.f), Base + FVector(596.f, 0.f, 198.f));
			for (const float Y : { -52.f, 52.f }) KOff.Add(Bronze(0.9f), FVector(11.f, 70.f, 90.f), Base + FVector(596.f, Y, 250.f));
			KOff.Disc(Bronze(1.1f), Base + FVector(603.f, 0.f, 190.f), FVector::ForwardVector, 16.f, 3.f);
			for (const float S : { -1.f, 1.f })
			{
				KOn.Add(Verdigris(1.f), FVector(10.f, 104.f, 300.f), Base + FVector(626.f, S * 140.f, 198.f), FRotator(0.f, S * 70.f, 0.f));
			}
			FWRBuildLook::Spawn(A, A->StateOff, Off, FLinearColor(0.25f, 0.2f, 0.15f), false);
			FWRBuildLook::Spawn(A, A->StateOn, On, FLinearColor(0.25f, 0.2f, 0.15f), false);
		}
		A->StateBox = B.Box(Base + FVector(596.f, 0.f, 198.f), FVector(10.f, 105.f, 150.f));
		Surrounds(B, 1400.f, 3200.f, 6, 106);
	}

	// ---------------------------------------------------------------- H7 The Broken Procession
	void BrokenProcession(FBuild& B)
	{
		// A funeral cart on the road with its coffin open and empty, the pall-bearers' lantern-poles dropped in a line
		// pointing east toward the Lantern Stair (GY H7): they set the dead down and walked to the Stair.
		const FVector C = GAt(B, 0.f, 0.f, 70.f);
		B.K.Add(OldWood(0.75f), FVector(260.f, 110.f, 10.f), C);
		for (const float S : { -1.f, 1.f })
		{
			B.K.Add(OldWood(0.7f), FVector(260.f, 6.f, 30.f), C + FVector(0.f, S * 55.f, 15.f));
			B.K.Disc(OldWood(0.65f), C + FVector(-30.f, S * 70.f, -30.f), FVector(0.f, 1.f, 0.f), 120.f, 10.f);
			for (int32 sp = 0; sp < 6; ++sp) B.K.Rod(OldWood(0.6f), C + FVector(-30.f, S * 70.f, -30.f), C + FVector(-30.f + FMath::Cos(sp * PI / 3.f) * 55.f, S * 70.f, -30.f + FMath::Sin(sp * PI / 3.f) * 55.f), 4.f);
			B.K.Rod(OldWood(0.7f), C + FVector(130.f, S * 40.f, 0.f), C + FVector(290.f, S * 30.f, -60.f), 6.f);
		}
		Coffin(B, C + FVector(0.f, 0.f, 30.f), FRotator(0.f, 0.f, 0.f), true, false, OldWood(0.8f));
		B.K.Add(Linen(0.9f), FVector(120.f, 70.f, 3.f), C + FVector(-60.f, 60.f, 12.f), FRotator(-30.f, 10.f, 20.f));
		B.Box(C, FVector(150.f, 70.f, 60.f));
		// Eight poles, each dropped where its bearer let go, all pointing east.
		for (int32 i = 0; i < 8; ++i)
		{
			const float X = 300.f + i * 160.f, Y = (i % 2 ? -1.f : 1.f) * (120.f + 30.f * B.Rand(i));
			const FVector F0 = GAt(B, X, Y, 4.f), F1 = GAt(B, X + 260.f, Y + 20.f * (B.Rand(i + 9) - 0.5f), 6.f);
			B.K.Rod(OldWood(0.75f), F0, F1, 5.f);
			B.K.Add(Paper(0.6f), FVector(24.f, 24.f, 26.f), F1 + FVector(20.f, 0.f, 6.f), FRotator(90.f, 0.f, 10.f * i), EWRLookMesh::Cylinder);
		}
		Surrounds(B, 1500.f, 3500.f, 4, 107, false, false);
	}

	// ---------------------------------------------------------------- H8 The Watch House
	void WatchHouse(FBuild& B)
	{
		// A three-storey stone watch tower over the bone pits (GY H8; the mortsafes and watch-houses of the resurrection men),
		// its door barred from inside, the watchers' bones at the windows, a tally of nights scratched by the door that
		// stops at 412. Iron mortsafes stacked in the yard. By day the Gravedigger sleeps against the door. (Slice 8: its
		// faces were one block a storey, flat; now its walls dressed on a footing into the ground, quoined, string courses
		// at its floors, small windows in dressed surrounds with shutters hanging, a corbelled parapet round a slate roof,
		// a chimney.)
		const float Z = GZ(B, 0.f, 0.f);
		const float Half = 320.f, H = 1100.f, T = 70.f;
		const FSurf S = GreyStone(0.98f);
		for (int32 Face = 0; Face < 4; ++Face)
		{
			const float Ang = 90.f * Face;
			const FRotator R(0.f, Ang, 0.f);
			const FVector N = R.Vector(), Sd = FRotator(0.f, Ang + 90.f, 0.f).Vector();
			const FVector2D N2(N.X, N.Y), S2(Sd.X, Sd.Y);
			const FVector2D M2 = N2 * (Half - T * 0.5f);
			StoneWall(B, M2 - S2 * Half, M2 + S2 * Half, Z, H, T, S, 300 + Face * 13, 0.f, false, 0.f, true, true);
			const FVector Mid = FVector(M2, Z);
			for (int32 St = 0; St < 3; ++St)
			{
				const float Za = St * 360.f;
				if (St > 0) B.K.Add(S.Dim(1.06f), FVector(T + 18.f, Half * 2.f + 18.f, 16.f), Mid + FVector(0, 0, Za), R);
				const bool bDoor = Face == 0 && St == 0;
				if (bDoor) continue;
				// A small window in a dressed surround (sill, jambs, lintel), its dark opening, a shutter hanging off one hinge.
				const float Wz = Za + 150.f, Ww = 76.f, Wh = 96.f;
				B.K.Add(Black(0.45f), FVector(T + 2.f, Ww, Wh), Mid + FVector(0, 0, Wz + Wh * 0.5f), R);
				B.K.Add(S.Dim(1.12f), FVector(T + 14.f, Ww + 34.f, 14.f), Mid + FVector(0, 0, Wz - 7.f), R);
				B.K.Add(S.Dim(1.12f), FVector(T + 10.f, Ww + 40.f, 22.f), Mid + FVector(0, 0, Wz + Wh + 11.f), R);
				for (const float Y : { -1.f, 1.f }) B.K.Add(S.Dim(1.08f), FVector(T + 6.f, 14.f, Wh), Mid + Sd * Y * (Ww * 0.5f + 7.f) + FVector(0, 0, Wz + Wh * 0.5f), R);
				if ((Face + St) % 3 != 1) B.K.Add(OldWood(0.7f), FVector(5.f, Ww * 0.5f, Wh - 6.f), Mid + N * (T * 0.5f + 14.f) + Sd * (Ww * 0.5f + 20.f) + FVector(0, 0, Wz + Wh * 0.5f - 8.f), FRotator(0.f, Ang + 62.f, 8.f));
				// The watchers at the windows: a skull on the sill looking out, a hand's bones on the ledge.
				if ((Face + St) % 2 == 0) { Skull(B, Mid + N * 10.f + FVector(0, 0, Wz + 16.f), 1.f, Ang, BoneC()); LongBone(B, Mid + N * 20.f + Sd * 20.f + FVector(0, 0, Wz + 4.f), Mid + N * 20.f + Sd * 40.f + FVector(0, 0, Wz + 4.f), 1.4f, BoneC()); }
			}
			// The parapet on corbels: a row of corbels, the parapet's wall proud of the face, its merlons coped.
			for (float Y = -Half + 30.f; Y < Half; Y += 64.f) B.K.Add(S.Dim(1.04f), FVector(30.f, 22.f, 36.f), Mid + N * (T * 0.5f + 15.f) + Sd * Y + FVector(0, 0, H - 22.f), R);
			B.K.Add(S, FVector(T * 0.6f, Half * 2.f + 60.f, 60.f), Mid + N * 24.f + FVector(0, 0, H + 30.f), R);
			B.K.Add(S.Dim(1.08f), FVector(T * 0.6f + 12.f, Half * 2.f + 72.f, 10.f), Mid + N * 24.f + FVector(0, 0, H + 65.f), R);
			for (int32 m = -2; m <= 2; ++m)
			{
				B.K.Add(S.Dim(0.94f), FVector(T * 0.6f, 70.f, 70.f), Mid + N * 24.f + Sd * m * 130.f + FVector(0, 0, H + 105.f), R);
				B.K.Add(S.Dim(1.1f), FVector(T * 0.6f + 10.f, 80.f, 10.f), Mid + N * 24.f + Sd * m * 130.f + FVector(0, 0, H + 145.f), R);
			}
		}
		// The roof: a low slate pyramid inside the parapet, a chimney stack at its corner.
		Gen(B, TEXT("SM_GravePyramid_A"), Slates(0.85f), FVector(0.f, 0.f, Z + H + 120.f), FRotator::ZeroRotator, FVector((Half * 2.f - 60.f) / 100.f, (Half * 2.f - 60.f) / 100.f, 2.4f));
		B.K.Add(Black(0.6f), FVector(Half * 2.f - 70.f, Half * 2.f - 70.f, 10.f), FVector(0.f, 0.f, Z + H + 4.f));
		B.K.Add(S.Dim(0.92f), FVector(70.f, 90.f, 260.f), FVector(-Half + 110.f, Half - 120.f, Z + H + 130.f));
		B.K.Add(S.Dim(1.08f), FVector(84.f, 104.f, 14.f), FVector(-Half + 110.f, Half - 120.f, Z + H + 262.f));
		B.K.Add(Black(0.4f), FVector(40.f, 56.f, 6.f), FVector(-Half + 110.f, Half - 120.f, Z + H + 270.f));
		// The door, barred from inside: a heavy oak door shut in a dressed surround; the bar's ends show through the frame.
		B.K.Add(Black(0.45f), FVector(T + 2.f, 220.f, 240.f), FVector(Half - T * 0.5f, 0.f, Z + 120.f));
		B.K.Add(Timber(0.6f), FVector(14.f, 220.f, 236.f), FVector(Half - 6.f, 0.f, Z + 118.f));
		for (int32 b = 0; b < 8; ++b) B.K.Add(Timber(0.55f + 0.06f * (b % 2)), FVector(3.f, 26.f, 232.f), FVector(Half + 2.f, -96.f + b * 27.5f, Z + 118.f));
		for (const float Zb : { 60.f, 170.f }) B.K.Add(Iron(), FVector(16.f, 230.f, 8.f), FVector(Half + 2.f, 0.f, Z + Zb));
		for (const float Y : { -1.f, 1.f }) B.K.Add(S.Dim(1.12f), FVector(T + 16.f, 24.f, 250.f), FVector(Half - T * 0.5f, Y * 122.f, Z + 125.f));
		B.K.Add(S.Dim(1.14f), FVector(T + 20.f, 290.f, 36.f), FVector(Half - T * 0.5f, 0.f, Z + 262.f));
		B.K.Add(GreyStone(0.9f), FVector(90.f, 300.f, 24.f), FVector(Half + 40.f, 0.f, GZ(B, Half + 40.f, 0.f) + 8.f));
		// The tally: 412 marks scratched in rows on the stone by the door, the last only half a line.
		for (int32 row = 0; row < 8; ++row)
		{
			for (int32 m = 0; m < (row < 7 ? 52 : 48); ++m)
			{
				const float Hh = (row == 7 && m == 47) ? 4.f : 9.f;
				B.K.Add(Black(0.6f), FVector(1.f, 0.8f, Hh), FVector(Half + 1.f, 150.f + m * 3.2f, Z + 130.f + row * 13.f + (9.f - Hh) * 0.5f), FRotator(0.f, 0.f, (m % 5 == 4) ? 60.f : 0.f));
			}
		}
		// The yard: a wall round it, the mortsafes stacked against it.
		const TArray<FVector2D> Yard = { FVector2D(1400.f, 300.f), FVector2D(1400.f, 1300.f), FVector2D(-1100.f, 1300.f), FVector2D(-1100.f, -1300.f), FVector2D(1400.f, -1300.f), FVector2D(1400.f, -300.f) };
		for (int32 i = 0; i + 1 < Yard.Num(); ++i) DryWall(B, Yard[i], Yard[i + 1], 100.f, 70 + i);
		for (int32 m = 0; m < 6; ++m)
		{
			const FVector P = GAt(B, -700.f + (m % 3) * 230.f, 900.f, (m / 3) * 115.f);
			Mortsafe(B, P, 90.f, m == 4, 200 + m);
		}
		// A watchman's bench and a brazier gone cold by the door.
		B.K.Add(OldWood(0.75f), FVector(50.f, 180.f, 8.f), GAt(B, Half + 120.f, -250.f, 45.f));
		for (const float Y : { -70.f, 70.f }) B.K.Add(GreyStone(0.85f), FVector(40.f, 20.f, 45.f), GAt(B, Half + 120.f, -250.f + Y, 22.f));
		B.K.Add(Iron(), FVector(50.f, 50.f, 30.f), GAt(B, Half + 180.f, 260.f, 70.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		for (int32 l = 0; l < 3; ++l) B.K.Rod(Iron(), GAt(B, Half + 180.f, 260.f) + FRotator(0.f, 120.f * l, 0.f).Vector() * 30.f, GAt(B, Half + 180.f, 260.f, 60.f), 3.f);
		Surrounds(B, 1900.f, 3800.f, 5, 108);
	}

	// ---------------------------------------------------------------- H9 The Lime Kilns
	void LimeKilns(FBuild& B)
	{
		// Three draw kilns (GY H9; lime from the chalk itself): square stone towers 6 m tall, a pointed draw arch at each
		// front where the burnt lime was raked out, a ramp up the back to charge them; one still warm (a dull glow in its
		// arch, smoke). Barrows of quicklime raked out and never carted (the cache); the pit beside white with lime and
		// full of animal bones. The G3 lesser shrine stands before them. (Slice 8: six shrinking boxes each and a square
		// beam for a ramp; now battered masonry in courses with quoins, each on its footing, the draw arch deep under a
		// dressed arch, the pot's rim on top, an earth bank to its top walled with stone, a plank gangway, white lime spilt
		// at the arches.)
		for (int32 k = 0; k < 3; ++k)
		{
			const FVector Base = GAt(B, -100.f, -900.f + k * 900.f);
			const float S = 250.f, H = 600.f, Top = 195.f;
			const FVector2D Gr = GroundRange(B, FVector2D(Base.X, Base.Y), S + 40.f, S + 40.f);
			const float Foot = Base.Z - Gr.X + 40.f;
			// The masonry in twelve courses, battered from 5 m square to 3.9 m, every other course's corners quoined.
			const int32 Nc = 12;
			for (int32 c = 0; c < Nc; ++c)
			{
				const float Hs = H / Nc, Wc = 2.f * FMath::Lerp(S, Top, (c + 0.5f) / Nc);
				const float Za = c == 0 ? -Foot : c * Hs;
				const FSurf Cs = GreyStone(0.8f + 0.1f * B.Rand(k * 31 + c));
				B.K.Add(Cs, FVector(Wc, Wc, (c + 1) * Hs - Za - 1.5f), Base + FVector(0, 0, (Za + (c + 1) * Hs) * 0.5f));
				for (int32 q = 0; q < 4; ++q)
				{
					const FVector Cn = FRotator(0.f, 45.f + 90.f * q, 0.f).Vector() * (Wc * 0.5f * 1.4142f - 14.f);
					B.K.Add(GreyStone(1.05f), FVector(c % 2 ? 60.f : 34.f, c % 2 ? 34.f : 60.f, Hs - 4.f), Base + FVector(Cn.X, Cn.Y, c * Hs + Hs * 0.5f), FRotator(0.f, 90.f * (q / 2), 0.f));
				}
			}
			// The plinth into the ground, the coping round the top.
			B.K.Add(GreyStone(0.78f), FVector(2.f * S + 40.f, 2.f * S + 40.f, 50.f + Foot), Base + FVector(0, 0, (50.f - Foot) * 0.5f));
			B.K.Add(GreyStone(1.05f), FVector(2.f * Top + 30.f, 2.f * Top + 30.f, 18.f), Base + FVector(0, 0, H + 9.f));
			// The pot: its rim, the dark burnt charge in it.
			B.K.Add(Lime(0.85f), FVector(Top * 1.3f, Top * 1.3f, 14.f), Base + FVector(0, 0, H + 20.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			B.K.Add(FSurf::Stone(Rgb(70, 66, 60) * 0.5f, 0.95f), FVector(Top * 1.05f, Top * 1.05f, 16.f), Base + FVector(0, 0, H + 22.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			// The draw arch: a deep recess in the front (+X) under a dressed pointed arch, the eye at its back.
			const float Xf = S - 8.f;
			B.K.Add(Black(0.45f), FVector(40.f, 160.f, 200.f), Base + FVector(Xf - 30.f, 0.f, 100.f));
			for (const float Y : { -1.f, 1.f }) B.K.Add(GreyStone(0.7f), FVector(90.f, 14.f, 200.f), Base + FVector(Xf + 6.f, Y * 87.f, 100.f));
			PointedArch(B, Base + FVector(Xf + 14.f, 0.f, 0.f), 0.f, 170.f, 130.f, 26.f, 34.f, GreyStone(1.08f), 5);
			PointedArch(B, Base + FVector(Xf + 18.f, 0.f, 0.f), 0.f, 230.f, 122.f, 16.f, 30.f, GreyStone(1.12f), 6);
			Mound(B, Base + FVector(S + 120.f, 20.f * (k - 1), 0.f), 0.f, 220.f, 180.f, 26.f, Lime(0.95f));
			// The charging bank up the back (-X): an earth ramp from the ground to the top, walled with stone each side, a
			// plank gangway on it and across to the pot.
			{
				const float Lr = 620.f, Zt = H - 20.f;
				const FVector Foot0 = GAt(B, Base.X - S - Lr, Base.Y);
				const FVector Top0(Base.X - S + 10.f, Base.Y, Base.Z + Zt);
				const FVector Dm = Top0 - Foot0;
				const float Lm = float(Dm.Size());
				const float Pitch = FMath::RadiansToDegrees(FMath::Atan2(Dm.Z, FVector2D(Dm.X, Dm.Y).Size()));
				const FRotator Rr(Pitch, FMath::RadiansToDegrees(FMath::Atan2(Dm.Y, Dm.X)), 0.f);
				// (the bank: a thick wedge of earth, its top face the ramp, its body sunk into the ground)
				const float Deep = Zt + 120.f;
				B.K.Add(Earth(1.05f), FVector(Lm + 60.f, 300.f, Deep), (Foot0 + Top0) * 0.5f + Rr.RotateVector(FVector(0.f, 0.f, -Deep * 0.5f)), Rr);
				// (its edges kerbed with stones along the top: walled to the ground each side, it read as a masonry wedge)
				for (const float Y : { -1.f, 1.f }) B.K.Add(GreyStone(0.9f), FVector(Lm + 30.f, 40.f, 34.f), (Foot0 + Top0) * 0.5f + Rr.RotateVector(FVector(0.f, Y * 150.f, 8.f)), Rr);
				for (int32 p = 0; p < 4; ++p) B.K.Add(OldWood(0.7f + 0.07f * (p % 2)), FVector(Lm - 40.f, 34.f, 6.f), (Foot0 + Top0) * 0.5f + Rr.RotateVector(FVector(-20.f, -54.f + 36.f * p, 4.f)), Rr);
				for (int32 p = 0; p < 4; ++p) B.K.Add(OldWood(0.72f), FVector(S + 40.f, 34.f, 6.f), Base + FVector(-S * 0.5f, -54.f + 36.f * p, H + 30.f));
				B.Box((Foot0 + Top0) * 0.5f + Rr.RotateVector(FVector(0.f, 0.f, -20.f)), FVector(Lm * 0.5f, 150.f, 20.f), Rr);
			}
			if (k == 1)
			{
				B.K.Add(FSurf::Lit(Rgb(200, 90, 30) * 0.6f, 2.5f), FVector(8.f, 120.f, 120.f), Base + FVector(Xf - 12.f, 0.f, 70.f));
				B.Loop(TEXT("forest.chimney"), Base + FVector(0, 0, H + 30.f));
				B.Lamp(Base + FVector(S + 80.f, 0.f, 100.f), FLinearColor(1.f, 0.55f, 0.25f), 1600.f, 700.f);
			}
			Weather(B, Base + FVector(S - 20.f, 0.f, H * 0.5f), FRotator(0.f, 90.f, 0.f), S * 1.2f, H * 0.7f, 20.f, k * 17, 2);
			B.Box(Base + FVector(0, 0, H * 0.5f), FVector(S, S, H * 0.5f));
		}
		// Barrows (two wheels, two handles, a tray heaped white).
		for (int32 b = 0; b < 3; ++b)
		{
			const FVector P = GAt(B, 600.f, 400.f + b * 140.f, 40.f);
			const FRotator R(0.f, -20.f + 15.f * b, 0.f);
			B.K.Add(OldWood(0.75f), FVector(120.f, 70.f, 30.f), P, R);
			B.K.Add(Lime(1.f), FVector(100.f, 60.f, 22.f), P + FVector(0, 0, 20.f), R, EWRLookMesh::Sphere);
			B.K.Disc(Iron(), P + R.RotateVector(FVector(70.f, 0.f, -20.f)), R.RotateVector(FVector::RightVector), 44.f, 8.f);
			for (const float S : { -1.f, 1.f }) B.K.Rod(OldWood(0.7f), P + R.RotateVector(FVector(-40.f, S * 30.f, 0.f)), P + R.RotateVector(FVector(-140.f, S * 34.f, -20.f)), 4.f);
		}
		// Stacked chalk waiting to be burnt, and a heap of wood.
		for (int32 c = 0; c < 9; ++c) B.K.Add(Chalk(0.85f + 0.1f * B.Rand(c)), FVector(50.f + 20.f * B.Rand(c + 3), 40.f, 36.f), GAt(B, -500.f + (c % 3) * 55.f, 1500.f + (c / 3) * 10.f, 18.f + (c / 3) * 36.f), FRotator(0.f, 20.f * B.Rand(c + 6), 0.f));
		for (int32 l = 0; l < 8; ++l) B.K.Rod(OldWood(0.6f + 0.1f * (l % 3)), GAt(B, -520.f, -1500.f + l * 22.f, 14.f + (l / 4) * 24.f), GAt(B, -280.f, -1500.f + l * 22.f, 14.f + (l / 4) * 24.f), 20.f);
		Surrounds(B, 1700.f, 3500.f, 2, 109);
	}

	// ---------------------------------------------------------------- H10 Where the Rows End
	void RowsEnd(FBuild& B)
	{
		// The southern rows run into grey dead ground and stop mid-row (GY H10; the Void border): dug graves waiting, no
		// stones, no lanterns. The rows were planned for more dead than came. The field "f_rows_end" lays the rows and the
		// dug graves past their last stones; here the surveyors' line: stakes and a cord running on past the last grave,
		// and the sexton's things where he left them (slice 8): open graves with their spoil, a ladder down one, a stack of
		// blank stones never cut, his barrow, his hut of stone with a slate roof.
		for (int32 s = 0; s < 14; ++s)
		{
			const FVector P = GAt(B, -1400.f + s * 200.f, 1500.f);
			B.K.Add(OldWood(0.7f), FVector(6.f, 6.f, 80.f), P + FVector(0, 0, 25.f), FRotator(3.f * (B.Rand(s) - 0.5f), 0.f, 4.f * (B.Rand(s + 1) - 0.5f)));
			B.K.Add(FSurf::Cloth(Rgb(150, 40, 30) * 0.5f), FVector(7.f, 7.f, 6.f), P + FVector(0, 0, 60.f));
			if (s > 0) B.Line(GAt(B, -1600.f + s * 200.f, 1500.f, 55.f), P + FVector(0, 0, 55.f), 0.5f, 6.f, RopeC(), 4);
		}
		// Open graves, dug and waiting: the dark of the hole, its spoil heaped beside, planks across two.
		for (int32 g = 0; g < 5; ++g)
		{
			const FVector P = GAt(B, -900.f + g * 330.f, 900.f + 60.f * FMath::Sin(g * 1.7f));
			B.K.Add(Black(0.35f), FVector(196.f, 86.f, 4.f), P + FVector(0, 0, 1.f));
			for (const float Y : { -1.f, 1.f }) B.K.Add(ChalkSpoil(0.8f), FVector(196.f, 8.f, 30.f), P + FVector(0, Y * 46.f, -10.f));
			Mound(B, P + FVector(0.f, 115.f, 0.f), 0.f, 220.f, 110.f, 40.f + 14.f * B.Rand(g), ChalkSpoil(0.95f + 0.1f * B.Rand(g + 9)));
			if (g % 2 == 0) for (int32 p = 0; p < 3; ++p) B.K.Add(OldWood(0.7f + 0.05f * p), FVector(26.f, 150.f, 5.f), P + FVector(-60.f + p * 60.f, 0.f, 4.f), FRotator(0.f, 4.f * p, 0.f));
			if (g == 3) for (const float Y : { -14.f, 14.f }) B.K.Rod(OldWood(0.75f), P + FVector(-40.f, Y, -120.f), P + FVector(-90.f, Y, 140.f), 5.f);
			B.Box(P + FVector(0.f, 115.f, 20.f), FVector(100.f, 50.f, 20.f));
		}
		// The blank stones, stacked and leaning, never cut.
		for (int32 b = 0; b < 6; ++b) B.K.Add(GreyStone(0.95f + 0.1f * B.Rand(b)), FVector(14.f, 70.f, 100.f), GAt(B, 700.f + b * 18.f, -400.f, 48.f), FRotator(-14.f - 2.f * b, 0.f, 0.f));
		for (int32 b = 0; b < 4; ++b) B.K.Add(GreyStone(0.9f + 0.1f * B.Rand(b + 9)), FVector(100.f, 70.f, 13.f), GAt(B, 620.f, -560.f, 7.f + b * 14.f), FRotator(0.f, 6.f * (B.Rand(b + 4) - 0.5f), 0.f));
		B.Box(GAt(B, 700.f, -470.f, 50.f), FVector(80.f, 120.f, 50.f));
		// A spade left in the last spoil heap, a barrow.
		const FVector Sp = GAt(B, 1200.f, 900.f, 30.f);
		B.K.Rod(OldWood(0.8f), Sp, Sp + FVector(10.f, 0.f, 100.f), 3.f);
		B.K.Add(Iron(), FVector(4.f, 22.f, 30.f), Sp + FVector(0, 0, -10.f));
		{
			const FVector P = GAt(B, 1050.f, 1150.f, 40.f);
			const FRotator R(0.f, 140.f, 0.f);
			B.K.Add(OldWood(0.75f), FVector(120.f, 70.f, 30.f), P, R);
			B.K.Add(ChalkSpoil(1.f), FVector(100.f, 60.f, 22.f), P + FVector(0, 0, 20.f), R, EWRLookMesh::Sphere);
			B.K.Disc(Iron(), P + R.RotateVector(FVector(70.f, 0.f, -20.f)), R.RotateVector(FVector::RightVector), 44.f, 8.f);
			for (const float S : { -1.f, 1.f }) B.K.Rod(OldWood(0.7f), P + R.RotateVector(FVector(-40.f, S * 30.f, 0.f)), P + R.RotateVector(FVector(-140.f, S * 34.f, -20.f)), 4.f);
		}
		// The sexton's hut: a small stone house, its door open on his tools.
		{
			const FVector Hc(-1300.f, -700.f, 0.f);
			const float Hz = GroundRange(B, FVector2D(Hc.X, Hc.Y), 260.f, 220.f).Y + 3.f;
			const float L = 440.f, W = 340.f, Hh = 250.f, T = 50.f;
			const FSurf S = GreyStone(0.95f);
			const auto Q = [&](float X, float Y) { return FVector2D(Hc.X + X, Hc.Y + Y); };
			StoneWall(B, Q(-L * 0.5f, -W * 0.5f - T * 0.5f), Q(-L * 0.5f, W * 0.5f + T * 0.5f), Hz, Hh, T, S, 401, 0.f, false, 0.f, true, true);
			StoneWall(B, Q(L * 0.5f, -W * 0.5f - T * 0.5f), Q(L * 0.5f, W * 0.5f + T * 0.5f), Hz, Hh, T, S, 402, 0.f, false, 0.f, true, true, 100.f, 0.f, 190.f);
			for (const float Sg : { -1.f, 1.f }) StoneWall(B, Q(-L * 0.5f, Sg * W * 0.5f), Q(L * 0.5f, Sg * W * 0.5f), Hz, Hh, T, S, 403 + int32(Sg), 0.f, true, 0.f, false, true);
			B.K.Add(S.Dim(1.12f), FVector(T + 14.f, 130.f, 20.f), FVector(Hc.X + L * 0.5f, Hc.Y, Hz + 200.f));
			B.K.Add(Black(0.4f), FVector(8.f, 100.f, 190.f), FVector(Hc.X + L * 0.5f - 20.f, Hc.Y, Hz + 95.f));
			B.K.Add(OldWood(0.7f), FVector(6.f, 96.f, 186.f), FVector(Hc.X + L * 0.5f + 30.f, Hc.Y + 70.f, Hz + 94.f), FRotator(0.f, 70.f, 0.f));
			PitchRoof(B, FVector(Hc.X, Hc.Y, 0.f), 0.f, L, W, T, Hz + Hh, 40.f, S, 410, 35.f);
			for (int32 t = 0; t < 3; ++t) B.K.Rod(OldWood(0.75f), FVector(Hc.X + L * 0.5f + 40.f + 20.f * t, Hc.Y - 130.f, GZ(B, Hc.X + L * 0.5f + 40.f, Hc.Y - 130.f)), FVector(Hc.X + L * 0.5f + 34.f + 18.f * t, Hc.Y - 150.f, Hz + 150.f), 4.f);
		}
		Surrounds(B, 1900.f, 3200.f, 3, 110, false, false);
	}

	// ---------------------------------------------------------------- H11 The Lantern Pond
	void LanternPond(FBuild& B, AWRGraveScenery* A)
	{
		// A still pond before the chapel, its surface covered edge to edge in drifted paper lanterns, some still lit (GY H11;
		// tōrō nagashi). Ghost carp are fished here. A kerb of old stone along the chapel side.
		const FWRGraveData& D = FWRGraveData::Get();
		FVector C = B.Local(D.PondAt);
		// (round 2: it read as a dry grey disc. The water now the round island's lake water (WaterMesh), its level a hand
		// under the lowest of its rim, so it fills the bowl the ground has and never floats over the rim.)
		{
			float Rim = 1.0e9f;
			for (int32 k = 0; k < 24; ++k)
			{
				const float Ang = 2.f * PI * k / 24.f;
				Rim = FMath::Min(Rim, GZ(B, C.X + FMath::Cos(Ang) * D.PondRadii.X * 1.04f, C.Y + FMath::Sin(Ang) * D.PondRadii.Y * 1.04f));
			}
			C.Z = FMath::Min(float(C.Z), Rim - 12.f);
			// (and where the ground there is flat, no bowl, the water a hand over it: under the rim it didn't show at all)
			float Bed = GZ(B, C.X, C.Y);
			for (int32 k = 0; k < 12; ++k) { const float Ang = 2.f * PI * k / 12.f; Bed = FMath::Max(Bed, GZ(B, C.X + FMath::Cos(Ang) * D.PondRadii.X * 0.7f, C.Y + FMath::Sin(Ang) * D.PondRadii.Y * 0.7f)); }
			C.Z = FMath::Max(float(C.Z), Bed + 6.f);
		}
		WaterPond(A, C + FVector(0, 0, 2.f), D.PondRadii.X * 1.03f, D.PondRadii.Y * 1.03f);
		for (int32 i = 0; i < 180; ++i)
		{
			const float Ang = B.Rand(i * 3) * 2.f * PI, R = FMath::Sqrt(B.Rand(i * 3 + 1)) * 0.94f;
			const FVector P = C + FVector(FMath::Cos(Ang) * D.PondRadii.X * R, FMath::Sin(Ang) * D.PondRadii.Y * R, 6.f);
			const bool bBox = i % 3 == 0;
			B.K.Add(Paper(0.75f + 0.25f * B.Rand(i)), bBox ? FVector(20.f, 20.f, 18.f) : FVector(18.f, 18.f, 18.f), P, FRotator(4.f * B.Rand(i + 5), 90.f * B.Rand(i + 7), 0.f), bBox ? EWRLookMesh::Cube : EWRLookMesh::Cylinder);
			B.K.Add(OldWood(0.7f), FVector(24.f, 24.f, 3.f), P - FVector(0, 0, 9.f));
			if (B.Rand(i + 11) < 0.4f) B.N.Add(B.Rand(i + 13) < 0.7f ? GraveLight(3.f) : Candle(3.f), FVector(19.f, 19.f, 18.f), P, FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		}
		// The kerb all round (round 2: on the chapel side only, the water's edge stood over the ground on the low side):
		// dressed stones end to end, each from under the ground to a hand over the water, coped, a step down to the water on
		// the chapel side, moss in its joints.
		const int32 Nk = 64;
		const float Zw = float(C.Z) + 2.f;
		for (int32 k = 0; k < Nk; ++k)
		{
			const float A0 = 2.f * PI * k / Nk, A1 = 2.f * PI * (k + 1) / Nk;
			const FVector P0(C.X + FMath::Cos(A0) * (D.PondRadii.X * 1.03f + 25.f), C.Y + FMath::Sin(A0) * (D.PondRadii.Y * 1.03f + 25.f), 0.f);
			const FVector P1(C.X + FMath::Cos(A1) * (D.PondRadii.X * 1.03f + 25.f), C.Y + FMath::Sin(A1) * (D.PondRadii.Y * 1.03f + 25.f), 0.f);
			const FVector Pm = (P0 + P1) * 0.5f;
			const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(P1.Y - P0.Y, P1.X - P0.X));
			const float G = GZ(B, Pm.X, Pm.Y);
			const float Top = FMath::Max(G + 22.f, Zw + 16.f), Bot = FMath::Min(G, Zw) - 40.f;
			const float L = float(FVector::Dist2D(P0, P1)) + 3.f;
			B.K.Add(GreyStone(0.82f + 0.14f * B.Rand(k + 300)), FVector(L, 50.f, Top - Bot), FVector(Pm.X, Pm.Y, (Top + Bot) * 0.5f), FRotator(0.f, Yaw, 0.f));
			B.K.Add(GreyStone(1.02f), FVector(L + 1.f, 58.f, 10.f), FVector(Pm.X, Pm.Y, Top + 3.f), FRotator(0.f, Yaw, 0.f));
			if (B.Rand(k + 320) < 0.3f) B.K.Add(Moss(0.75f), FVector(40.f, 59.f, 3.f), FVector(Pm.X, Pm.Y, Top + 8.f), FRotator(0.f, Yaw, 0.f));
			if (Top - G > 70.f) B.Box(FVector(Pm.X, Pm.Y, (Top + G) * 0.5f), FVector(L * 0.5f, 25.f, (Top - G) * 0.5f), FRotator(0.f, Yaw, 0.f));
			if (k == Nk / 4) for (int32 st = 0; st < 3; ++st) B.K.Add(GreyStone(0.9f - 0.05f * st), FVector(140.f, 60.f, 20.f), FVector(Pm.X, Pm.Y, Top - 10.f - 16.f * (st + 1)) - FVector(FMath::Cos((A0 + A1) * 0.5f), FMath::Sin((A0 + A1) * 0.5f), 0.f) * (60.f + 55.f * st), FRotator(0.f, Yaw, 0.f));
		}
		B.Lamp(C + FVector(0, 0, 150.f), GraveLightC(), 1600.f, 3000.f);
	}

	// ---------------------------------------------------------------- H12 The Root-Split Tombs
	void RootSplitTombs(FBuild& B)
	{
		// At Rootgrave's mouth the forest's roots have burst tombs open from below and lifted the coffins into the air (GY
		// H12; world-map: giant roots grip an old cemetery): the opposite biome pushing in. Five stone tomb-chests, split;
		// roots as thick as a body heaving out of them, two coffins held up in the roots at 2-4 m. (Slice 8: the roots were
		// strings of thin tubes on a bare slope, spider's legs. Now the old oak they come from stands up the slope; its
		// roots (Tools/art/grave_meshes.py: knotted, furrowed, flattened where they're thick) run down from it and heave up
		// through each tomb and back into the ground, the earth broken up in mounds where they go in and out; moss, ferns.)
		const FVector2D Grad(GZ(B, 800.f, 0.f) - GZ(B, -800.f, 0.f), GZ(B, 0.f, 800.f) - GZ(B, 0.f, -800.f));
		const FVector2D Up = Grad.Size() > 30.f ? Grad.GetSafeNormal() : FVector2D(1.f, 0.f);
		// A root from P (local ground point, its origin under the ground) along Yaw, Len cm on the ground's own fall, rising
		// Rise times the mesh's arch; the earth heaved where it goes in and comes out.
		const auto RootArch = [&](const FVector2D& P, float Yaw, float Len, float Rise, float Thick, int32 Salt, bool bCreep)
		{
			const FVector2D D(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw)));
			const FVector2D E = P + D * Len;
			const float Z0 = GZ(B, P.X, P.Y), Z1 = GZ(B, E.X, E.Y);
			const float Pitch = FMath::RadiansToDegrees(FMath::Atan2(Z1 - Z0, Len));
			const float Run = bCreep ? 700.f : 640.f;
			Gen(B, bCreep ? TEXT("SM_GraveRoot_B") : TEXT("SM_GraveRoot_A"), RootWood(0.85f + 0.2f * B.Rand(Salt)), FVector(P, Z0 + 10.f), FRotator(Pitch, Yaw, 0.f), FVector(Len / Run, Thick, Rise));
			for (const FVector2D& Q : { P + D * Len * 0.06f, P + D * Len * 0.94f }) Mound(B, FVector(Q, GZ(B, Q.X, Q.Y)), Yaw, 160.f * Thick + 80.f, 150.f * Thick + 60.f, 20.f * Thick + 8.f, Earth(0.9f + 0.2f * B.Rand(Salt + 3)));
			if (!bCreep) B.SegBox(FVector(P + D * Len * 0.3f, Z0 + 150.f * Rise), FVector(P + D * Len * 0.7f, (Z0 + Z1) * 0.5f + 140.f * Rise), 40.f * Thick, 40.f * Thick);
		};
		// The old oak up the slope the roots come from.
		const FVector2D Oak = Up * 1700.f;
		B.Tree(TEXT("oak"), 3, FVector(Oak, GZ(B, Oak.X, Oak.Y) - 30.f), 2300.f, FRotator(0.f, 70.f, 0.f), 900.f);
		for (int32 r = 0; r < 7; ++r)
		{
			const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(-Up.Y, -Up.X)) + (r - 3) * 24.f + 8.f * (B.Rand(r + 600) - 0.5f);
			RootArch(Oak + FVector2D(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw))) * 120.f, Yaw, 900.f + 500.f * B.Rand(r + 610), 0.55f, 1.25f, 620 + r, true);
		}
		for (int32 t = 0; t < 5; ++t)
		{
			const float X = -700.f + t * 360.f, Y = (t % 2 ? 1.f : -1.f) * 350.f;
			const FVector2D Gr = GroundRange(B, FVector2D(X, Y), 130.f, 90.f);
			const FVector Base(X, Y, (Gr.X + Gr.Y) * 0.5f);
			const float Yw = 20.f * (B.Rand(t) - 0.5f);
			const FRotator R(0.f, Yw, 0.f);
			const float Foot = Base.Z - Gr.X + 30.f;
			const FSurf S = GreyStone(0.9f + 0.1f * B.Rand(t + 5));
			// The tomb chest's plinth on the slope, its two halves pushed apart, the lid tipped off, panels on its sides.
			B.K.Add(S.Dim(0.85f), FVector(250.f, 140.f, 30.f + Foot), Base + FVector(0, 0, (30.f - Foot) * 0.5f), R);
			for (const float Sg : { -1.f, 1.f })
			{
				const FRotator Rh = R + FRotator(0.f, 0.f, Sg * 14.f);
				const FVector Hc = Base + R.RotateVector(FVector(0.f, Sg * (45.f + 25.f * B.Rand(t + 3)), 72.f));
				B.K.Add(S, FVector(220.f, 50.f, 90.f), Hc, Rh);
				for (int32 k = -1; k <= 1; ++k) B.K.Add(S.Dim(0.8f), FVector(52.f, 2.f, 52.f), Hc + Rh.RotateVector(FVector(k * 64.f, Sg * 26.f, 0.f)), Rh);
			}
			B.K.Add(S.Dim(1.05f), FVector(240.f, 110.f, 18.f), Base + R.RotateVector(FVector(40.f, 150.f, 50.f)), R + FRotator(-10.f, 15.f, 35.f));
			B.K.Add(Lichen(0.85f), FVector(120.f, 60.f, 2.f), Base + R.RotateVector(FVector(40.f, 150.f, 50.f)) + FVector(0, 0, 12.f), R + FRotator(-10.f, 15.f, 35.f));
			B.Box(Base + FVector(0, 0, 60.f), FVector(115.f, 75.f, 60.f), R);
			// The roots: two or three heaving up out of the split, arching over and back into the ground.
			const int32 Nr = 2 + (t % 2);
			for (int32 r = 0; r < Nr; ++r)
			{
				const float Yaw = Yw + 120.f * r + 30.f + 25.f * (B.Rand(t * 7 + r) - 0.5f);
				const float Rise = 0.62f + 0.4f * B.Rand(t * 7 + r + 40);
				RootArch(FVector2D(Base.X, Base.Y), Yaw, 520.f + 220.f * B.Rand(t * 7 + r + 20), Rise, 1.15f + 0.35f * B.Rand(t * 7 + r + 30), t * 50 + r, r == 2);
				if (r == 0 && t % 2 == 0)
				{
					// A coffin held in the root's arch: tilted, its foot hanging out.
					const FVector2D D(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw)));
					const FVector2D Cp = FVector2D(Base.X, Base.Y) + D * 230.f;
					Coffin(B, FVector(Cp, GZ(B, Cp.X, Cp.Y) + 190.f * Rise + 80.f), FRotator(-22.f, Yaw, 12.f), t == 2, false, OldWood(0.75f));
				}
			}
			// White blossom on the roots (the forest's side), in clusters.
			for (int32 f = 0; f < 3; ++f)
			{
				const FVector C = Base + FVector((B.Rand(t * 13 + f) - 0.5f) * 300.f, (B.Rand(t * 17 + f) - 0.5f) * 300.f, 90.f + 160.f * B.Rand(t * 19 + f));
				for (int32 b = 0; b < 5; ++b) B.Ball(C + FVector(14.f * FMath::Cos(b * 1.3f), 14.f * FMath::Sin(b * 1.3f), 6.f * (b % 2)), 6.f, FLinearColor(0.85f, 0.84f, 0.8f), 0.6f);
			}
		}
		// The ground: moss and leaf litter heaped about, ferns in the roots' shade.
		for (int32 k = 0; k < 14; ++k)
		{
			const FVector2D P((B.Rand(k + 700) - 0.5f) * 2600.f, (B.Rand(k + 720) - 0.5f) * 1600.f);
			Mound(B, FVector(P, GZ(B, P.X, P.Y)), 360.f * B.Rand(k + 740), 220.f + 260.f * B.Rand(k + 760), 160.f + 160.f * B.Rand(k + 780), 6.f + 6.f * B.Rand(k + 790), k % 3 ? Earth(0.75f + 0.2f * B.Rand(k)) : Moss(0.6f));
			if (k % 2 == 0) B.Tree(TEXT("fern"), k, FVector(P + FVector2D(60.f, 40.f), GZ(B, P.X + 60.f, P.Y + 40.f) - 5.f), 90.f + 50.f * B.Rand(k + 800), FRotator(0.f, 360.f * B.Rand(k + 810), 0.f), 0.f);
		}
	}

	// ---------------------------------------------------------------- H13 Foot of the Stair
	void StairFoot(FBuild& B)
	{
		// The bottom of the Lantern Stair: a stone gate and a pile of travellers' sandals left at its foot, all one style
		// (GY H13): everyone climbed, and nobody came down. The G4 lesser shrine stands beside it. (Slice 8: two plain
		// posts under a slab; now a Mourners' gate: chamfered pillars on plinths from their own ground, capitals, a tie beam
		// through them, the great lintel with its ends turned up under a slate cap, a tablet between, a lit tōrō either side.)
		const float Zl = GZ(B, 0.f, 0.f) + 400.f;
		const FSurf S = Limestone(0.92f);
		for (const float Sg : { -1.f, 1.f })
		{
			const FVector P = GAt(B, 0.f, Sg * 230.f);
			const float Hp = Zl - P.Z;
			B.K.Add(S.Dim(0.85f), FVector(110.f, 110.f, 60.f), P + FVector(0, 0, 10.f));
			B.K.Add(S.Dim(0.95f), FVector(96.f, 96.f, 16.f), P + FVector(0, 0, 48.f));
			B.K.Add(S, FVector(70.f, 70.f, Hp - 80.f), P + FVector(0, 0, 56.f + (Hp - 80.f) * 0.5f));
			B.K.Add(S.Dim(0.98f), FVector(76.f, 76.f, Hp - 140.f), P + FVector(0, 0, 80.f + (Hp - 140.f) * 0.5f), FRotator(0.f, 45.f, 0.f));   // (the chamfers)
			B.K.Add(S.Dim(1.08f), FVector(92.f, 92.f, 30.f), P + FVector(0, 0, Hp - 30.f));
			B.K.Add(Lichen(0.85f), FVector(72.f, 2.f, 90.f), P + FVector(0.f, -Sg * 36.f, 60.f + Hp * 0.3f));
			B.Box(P + FVector(0, 0, Hp * 0.5f), FVector(40.f, 40.f, Hp * 0.5f));
			// A tōrō either side outside the pillars, lit.
			const FVector T = GAt(B, 120.f, Sg * 420.f, -6.f);
			Toro(B, T, 0.f, 0.85f, true);
			B.Box(T + FVector(0, 0, 80.f), FVector(28.f, 28.f, 80.f));
		}
		// The tie beam through the pillars, the tablet over it, the lintel's ends turned up, its slate cap.
		B.K.Add(S.Dim(1.02f), FVector(50.f, 620.f, 36.f), FVector(0.f, 0.f, Zl - 110.f));
		B.K.Add(DarkStone(0.85f), FVector(30.f, 120.f, 70.f), FVector(0.f, 0.f, Zl - 50.f));
		B.K.Add(S.Dim(1.1f), FVector(34.f, 104.f, 54.f), FVector(4.f, 0.f, Zl - 50.f));
		B.K.Add(S, FVector(80.f, 600.f, 44.f), FVector(0.f, 0.f, Zl + 22.f));
		for (const float Sg : { -1.f, 1.f }) B.K.Add(S, FVector(80.f, 120.f, 44.f), FVector(0.f, Sg * 340.f, Zl + 34.f), FRotator(0.f, 0.f, Sg * -12.f));
		for (const float Sg : { -1.f, 1.f }) B.K.Add(Slates(0.85f), FVector(70.f, 820.f, 8.f), FVector(Sg * 26.f, 0.f, Zl + 56.f), FRotator(Sg * -22.f, 0.f, 0.f));
		B.K.Add(S.Dim(1.05f), FVector(26.f, 830.f, 20.f), FVector(0.f, 0.f, Zl + 70.f), FRotator(0.f, 0.f, 0.f));
		// The sandals: woven soles with straw ties, heaped against the left pillar and spilling out.
		for (int32 i = 0; i < 70; ++i)
		{
			const float Ang = B.Rand(i * 5) * 2.f * PI, R = FMath::Sqrt(B.Rand(i * 5 + 1)) * 130.f;
			const FVector P = GAt(B, -90.f + FMath::Cos(Ang) * R, -320.f + FMath::Sin(Ang) * R, 4.f + (130.f - R) * 0.18f);
			B.K.Add(Sackcloth(0.8f + 0.2f * B.Rand(i)), FVector(26.f, 10.f, 2.f), P, FRotator(30.f * (B.Rand(i + 7) - 0.5f), B.Rand(i + 9) * 360.f, 30.f * (B.Rand(i + 11) - 0.5f)));
			B.K.Add(FSurf::Cloth(Rgb(201, 168, 90) * 0.5f), FVector(2.f, 10.f, 2.f), P + FVector(0, 0, 2.f), FRotator(0.f, B.Rand(i + 9) * 360.f + 90.f, 0.f));
		}
		// Flags through the gate.
		for (int32 f = 0; f < 6; ++f) B.K.Add(GreyStone(0.78f + 0.12f * B.Rand(f + 30)), FVector(110.f, 150.f, 12.f), GAt(B, -330.f + f * 130.f, 15.f * (B.Rand(f + 40) - 0.5f), 3.f), FRotator(0.f, 6.f * (B.Rand(f + 50) - 0.5f), 0.f));
		Surrounds(B, 900.f, 2600.f, 4, 113);
	}

	// ================================================================ the kit
	/** A crypt mouth (GY 2.4 kit; 6 of them, the catacombs' doors): a stone hood over a stair cut down into the chalk, its
	 *  porch's apron covering the hole's edge, the flight running down Drop over Run along the mouth's facing (+X) to a
	 *  short level passage into its room. Iron grille gate standing open. */
	void CryptMouth(FBuild& B, AWRGraveScenery* A)
	{
		const FWRGraveData& D = FWRGraveData::Get();
		const FWRGraveData::FCrypt* C = D.Crypts.FindByPredicate([A](const FWRGraveData::FCrypt& Q) { return Q.Id == A->SiteId; });
		if (!C) return;
		const float W = 260.f, Hh = 300.f;
		const int32 N = FMath::Max(4, FMath::CeilToInt(C->Drop / 30.f));
		// The apron: a paved court round the hole, outward to cover the dropped triangles (hole + 1 m), a low coped kerb
		// round it open to the approach (-X), a lit tōrō either side of the way in.
		// (Slice 8: a grid of one-metre flags each on the ground under it, so at the pad's edge they stepped down the slope,
		// their 4 cm joints let the sky through into the stair below, and it read as a car park. Now flags in running bond
		// at the porch's level (on a footing where the ground falls away; where the bank rises over the hole a block fills
		// up to it, and past the hole the bank is left be), joints closed (each a few mm off the next), moss in some;
		// the open stairwell measured from the stair itself, not the hole's middle: it stands open until its side walls
		// have gone under the ground.)
		const FVector2D Half = C->HoleHalf;
		const FVector Hc = B.Local(C->HoleCentre);
		const float Zp = GZ(B, 0.f, 0.f);
		const float X0a = Hc.X - Half.X - 100.f, X1a = Hc.X + Half.X + 100.f, Y0a = Hc.Y - Half.Y - 100.f, Y1a = Hc.Y + Half.Y + 100.f;
		const float Ex0 = -5.f, Ex1 = FMath::Clamp((Hh + 20.f) * C->Run / FMath::Max(1.f, C->Drop) + 20.f, 330.f, C->Run), Ey = W * 0.5f + 40.f;
		const auto InHole = [&](float X, float Y) { return FMath::Abs(X - Hc.X) < Half.X + 40.f && FMath::Abs(Y - Hc.Y) < Half.Y + 40.f; };
		int32 Fk = 0;
		const auto Flag = [&](float Xa, float Xb, float Ya, float Yb)
		{
			if (Xb - Xa < 4.f || Yb - Ya < 4.f) return;
			const float Xc = (Xa + Xb) * 0.5f, Yc = (Ya + Yb) * 0.5f;
			const float Gz = GZ(B, Xc, Yc);
			const bool bHole = InHole(Xc, Yc);
			if (Gz > Zp + 30.f && !bHole) return;
			++Fk;
			const float Top = Zp + 4.f + 0.4f * (Fk % 3);
			const FSurf Fs = GreyStone(0.66f + 0.3f * B.Rand(Fk * 7 + int32(Xc)));
			B.K.Add(Fs, FVector(Xb - Xa + 1.f, Yb - Ya + 1.f, 14.f), FVector(Xc, Yc, Top));
			if (B.Rand(Fk * 13) < 0.13f) B.K.Disc(GraveTurf(0.75f + 0.2f * B.Rand(Fk)), FVector(Xc + 20.f * (B.Rand(Fk + 3) - 0.5f), Yc + 12.f * (B.Rand(Fk + 4) - 0.5f), Top + 7.5f), FVector::UpVector, 30.f + 40.f * B.Rand(Fk + 5), 1.5f);   // (moss in the flag's hollow)
			if (Gz < Zp - 30.f) B.K.Add(GreyStone(0.64f + 0.1f * B.Rand(Fk * 3)), FVector(Xb - Xa + 1.f, Yb - Ya + 1.f, Top - 7.f - (Gz - 40.f)), FVector(Xc, Yc, (Top - 7.f + Gz - 40.f) * 0.5f));
			else if (Gz > Zp + 30.f) B.K.Add(GreyStone(0.7f + 0.1f * B.Rand(Fk * 5)), FVector(Xb - Xa + 1.f, Yb - Ya + 1.f, Gz + 8.f - (Top - 7.f)), FVector(Xc, Yc, (Gz + 8.f + Top - 7.f) * 0.5f));
		};
		// Rows across the court: four of 85 cm through the stairwell's width (their edges on its walls), metre rows outward.
		TArray<FVector2D> Rows;
		for (int32 k = 0; k < 4; ++k) Rows.Add(FVector2D(-Ey + k * Ey * 0.5f, -Ey + (k + 1) * Ey * 0.5f));
		for (float Y = Ey; Y < Y1a; Y += 100.f) Rows.Add(FVector2D(Y, FMath::Min(Y + 100.f, Y1a)));
		for (float Y = -Ey; Y > Y0a; Y -= 100.f) Rows.Add(FVector2D(FMath::Max(Y - 100.f, Y0a), Y));
		int32 Ri = 0;
		for (const FVector2D& Rw : Rows)
		{
			const bool bWell = Rw.Y <= Ey + 1.f && Rw.X >= -Ey - 1.f;
			const float Off = (Ri++ % 2) * 75.f;
			for (float X = X0a - Off; X < X1a; X += 150.f)
			{
				const float Xa = FMath::Max(X, X0a), Xb = FMath::Min(X + 150.f, X1a);
				if (bWell && Xb > Ex0 && Xa < Ex1) { Flag(Xa, Ex0, Rw.X, Rw.Y); Flag(Ex1, Xb, Rw.X, Rw.Y); }
				else Flag(Xa, Xb, Rw.X, Rw.Y);
			}
		}
		// The kerb round the court, its footing to the ground; open at the approach.
		{
			const FVector2D Cn[5] = { FVector2D(X0a, -200.f), FVector2D(X0a, Y0a), FVector2D(X1a, Y0a), FVector2D(X1a, Y1a), FVector2D(X0a, Y1a) };
			const FVector2D Cn2[2] = { FVector2D(X0a, Y1a), FVector2D(X0a, 200.f) };
			const auto Kerb = [&](const FVector2D& Pa, const FVector2D& Pb)
			{
				const FVector2D D = Pb - Pa;
				const float L = float(D.Size());
				const int32 N = FMath::Max(1, FMath::CeilToInt(L / 300.f));
				const FRotator R(0.f, FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)), 0.f);
				for (int32 k = 0; k < N; ++k)
				{
					const FVector2D Pm = Pa + D * ((k + 0.5f) / N);
					const float Gz = GZ(B, Pm.X, Pm.Y);
					if (Gz > Zp + 50.f && !InHole(Pm.X, Pm.Y)) continue;
					const float Lo = FMath::Min(Gz, Zp) - 40.f;
					B.K.Add(GreyStone(0.8f + 0.1f * B.Rand(k + int32(Pa.X))), FVector(L / N + 2.f, 40.f, Zp + 60.f - Lo), FVector(Pm.X, Pm.Y, (Zp + 60.f + Lo) * 0.5f), R);
					B.K.Add(GreyStone(1.04f), FVector(L / N + 4.f, 52.f, 12.f), FVector(Pm.X, Pm.Y, Zp + 64.f), R);
					B.Box(FVector(Pm.X, Pm.Y, Zp + 20.f), FVector(L / N * 0.5f, 20.f, 20.f), R);   // (a step's height: walked over)
				}
			};
			for (int32 i = 0; i + 1 < 5; ++i) Kerb(Cn[i], Cn[i + 1]);
			Kerb(Cn2[0], Cn2[1]);
			for (const float Sd : { -1.f, 1.f })
			{
				const FVector Pier(X0a, Sd * 200.f, Zp);
				B.K.Add(GreyStone(0.95f), FVector(60.f, 60.f, 110.f + 40.f), Pier + FVector(0, 0, 35.f));
				B.K.Add(GreyStone(1.08f), FVector(72.f, 72.f, 12.f), Pier + FVector(0, 0, 116.f));
				Toro(B, GAt(B, X0a - 100.f, Sd * 270.f, -6.f), 0.f, 0.7f, Sd > 0.f);
			}
		}
		// A floor under the apron round the stairwell (slice 8): the ground's hole is cut in 4 m cells and drops every
		// triangle touching it, so it opens metres round the well, behind the mouth too, where the walk test's walker
		// stepped back off the porch and fell through. Behind the stair's top, both sides of it, and over it once it's
		// deep enough to walk under.
		{
			const float Z0 = GZ(B, 0.f, 0.f), Xa = Hc.X - Half.X - 400.f, Xb = Hc.X + Half.X + 400.f, Yb = FMath::Abs(Hc.Y) + Half.Y + 400.f, Wy = W * 0.5f + 40.f;
			const float Xo = FMath::Max(600.f, (Hh + 60.f) * C->Run / FMath::Max(1.f, C->Drop));
			auto Slab = [&](float X0, float X1, float Y0, float Y1) { if (X1 > X0 && Y1 > Y0) B.Box(FVector((X0 + X1) * 0.5f, (Y0 + Y1) * 0.5f, Z0 - 15.f), FVector((X1 - X0) * 0.5f, (Y1 - Y0) * 0.5f, 15.f)); };
			Slab(Xa, 0.f, -Yb, Yb);
			Slab(0.f, Xb, Wy, Yb);
			Slab(0.f, Xb, -Yb, -Wy);
			Slab(Xo, Xb, -Wy, Wy);
		}
		// The stair: treads from the top (local 0) down along +X; side walls and a barrel vault once it's underground.
		for (int32 s = 0; s < N; ++s)
		{
			const float X0 = C->Run * s / N, X1 = C->Run * (s + 1) / N;
			const float Z = -C->Drop * (s + 1) / N;
			B.K.Add(Limestone(0.8f), FVector(X1 - X0 + 2.f, W, 40.f), FVector((X0 + X1) * 0.5f, 0.f, Z - 20.f));
			for (const float S : { -1.f, 1.f }) B.K.Add(Limestone(0.75f), FVector(X1 - X0 + 2.f, 40.f, Hh + 40.f), FVector((X0 + X1) * 0.5f, S * (W * 0.5f + 20.f), Z + Hh * 0.5f));
			// (Each stone lies along the arch, from one fifth of it to the next, as thick as a step and a half so the rings, a step
			// lower each, close on one another. They stood on edge across it, and the sky showed between them.)
			if (Z < -280.f) for (int32 v = 0; v < 5; ++v)
			{
				const float A0 = PI * v / 5.f, A1 = PI * (v + 1) / 5.f, R = W * 0.5f + 6.f;
				const FVector2D Pa(-FMath::Cos(A0) * R, FMath::Sin(A0) * 60.f), Pb(-FMath::Cos(A1) * R, FMath::Sin(A1) * 60.f), Pd = Pb - Pa;
				B.K.Add(Limestone(0.7f - 0.02f * (v % 2)), FVector(X1 - X0 + 2.f, float(Pd.Size()) + 16.f, 46.f), FVector((X0 + X1) * 0.5f, (Pa.X + Pb.X) * 0.5f, Z + Hh - 8.f + (Pa.Y + Pb.Y) * 0.5f), FRotator(0.f, 0.f, -FMath::RadiansToDegrees(FMath::Atan2(Pd.Y, Pd.X))));
			}
		}
		// Candles in wall niches down the flight (the Mourners lit the way), 7 m apart, by turns on either wall, burning all day:
		// it's dark from the hood to the room.
		const auto StairCandle = [&B](const FVector& Where, float Yaw)
		{
			const FRotator Fc(0.f, Yaw, 0.f);
			B.K.Add(Black(0.4f), FVector(18.f, 26.f, 30.f), Where, Fc);
			B.K.Add(Wax(1.f), FVector(5.f, 5.f, 12.f), Where + FVector(0, 0, -6.f), Fc, EWRLookMesh::Cylinder);
			B.K.Add(Candle(6.f), FVector(2.5f, 2.5f, 5.f), Where + FVector(0, 0, 3.f), Fc, EWRLookMesh::Cone);
			B.K.Add(Wax(0.9f), FVector(14.f, 10.f, 3.f), Where + FVector(0, 0, -14.f), Fc);
			B.FireLight(Where + Fc.Vector() * 30.f, CandleC(), 900.f, 950.f);
		};
		{
			int32 Cn = 0;
			for (float X = 500.f; X < C->Run - 150.f; X += 700.f, ++Cn)
			{
				const float Sd = Cn % 2 ? 1.f : -1.f;
				StairCandle(FVector(X, Sd * (W * 0.5f - 4.f), -C->Drop * X / C->Run + 165.f), -90.f * Sd);
			}
		}
		const float Pitch = FMath::RadiansToDegrees(FMath::Atan2(C->Drop, C->Run));
		B.Box(FVector(C->Run * 0.5f, 0.f, -C->Drop * 0.5f - 30.f), FVector(FMath::Sqrt(C->Run * C->Run + C->Drop * C->Drop) * 0.5f, W * 0.5f, 25.f), FRotator(-Pitch, 0.f, 0.f));
		for (const float S : { -1.f, 1.f }) B.Box(FVector(C->Run * 0.5f, S * (W * 0.5f + 20.f), -C->Drop * 0.5f + Hh * 0.5f), FVector(FMath::Sqrt(C->Run * C->Run + C->Drop * C->Drop) * 0.5f, 20.f, Hh * 0.5f + 60.f), FRotator(-Pitch, 0.f, 0.f));
		B.Box(FVector(C->Run * 0.5f + 150.f, 0.f, -C->Drop * 0.5f + Hh + 40.f), FVector(FMath::Sqrt(C->Run * C->Run + C->Drop * C->Drop) * 0.5f, W * 0.5f + 40.f, 30.f), FRotator(-Pitch, 0.f, 0.f));
		// The level passage on from the stair's foot to the room's door.
		if (D.FindRoom(C->Room) && !C->Door.IsZero())
		{
			// (slice 8, the round island: the map moved the room off the stair's line, so the passage turns from the foot
			// to the door it opens in the room's wall: FWRGraveData::FCrypt::Door, the room's gap WRGraveCatacombs.)
			const float Z = -C->Drop;
			const FVector P0(C->Run, 0.f, Z);
			const FVector Dl = B.Local(C->Door);
			const FVector P1(Dl.X, Dl.Y, Z);
			const float Len = FMath::Max(50.f, float(FVector::Dist2D(P0, P1)));
			const FVector U = (P1 - P0).GetSafeNormal2D().IsNearlyZero() ? FVector::ForwardVector : (P1 - P0).GetSafeNormal2D();
			const FVector Sv(-U.Y, U.X, 0.f);
			const FRotator R(0.f, U.Rotation().Yaw, 0.f);
			// Each side wall runs on to where it meets the room's wall: the passage comes in at a slant, so one side reaches
			// it short of the door's middle and the other past it (stopped at the door's middle, the short side left a slit
			// beside the door onto the dark behind the room's wall).
			const FWRGraveData::FRoom* Rm = D.FindRoom(C->Room);
			float SideLen[2] = { Len, Len };
			for (int32 s = 0; s < 2; ++s)
			{
				const FVector Off = Sv * (s ? 1.f : -1.f) * (W * 0.5f + 20.f) + FVector(0, 0, 50.f);
				const auto InRoom = [&](float T) { return Rm->Contains(B.T.TransformPosition(P0 + U * T + Off)); };
				float Lo = FMath::Max(0.f, Len - 400.f), Hi = Len + 400.f;
				if (InRoom(Lo) || !InRoom(Hi)) continue;
				BisectWall(Hi, Lo, InRoom);
				SideLen[s] = Hi;
			}
			// Its floor and roof start a metre back along it, under and over the stair's foot (they meet at an angle), and
			// run as far as its longer side (the floor's top a centimetre under the room's flags where it reaches them).
			const float Far = FMath::Max(SideLen[0], SideLen[1]);
			const float L = Far + 100.f;
			const FVector M = P0 + U * (Far - 100.f) * 0.5f;
			B.K.Add(Limestone(0.75f), FVector(L, W, 30.f), M + FVector(0, 0, -16.f), R);
			B.Box(M + FVector(0, 0, -15.f), FVector(L * 0.5f, W * 0.5f, 15.f), R);
			// The roof begins 60 cm past the foot; a level piece square to the stair closes the wedge between it and the stair's
			// vault. (It began a metre back over the stair, its corner further where the passage turns: on a 41 degree flight,
			// M4's, a survivor's head met it 1.5 m short of the foot and the crypt was shut.)
			const float Lr = FMath::Max(50.f, Far - 60.f);
			const FVector Mr = P0 + U * (60.f + Lr * 0.5f) + FVector(0, 0, Hh + 20.f), Mf(C->Run + 55.f, 0.f, Z + Hh + 20.5f);
			B.K.Add(Limestone(0.7f), FVector(Lr, W + 80.f, 40.f), Mr, R);
			B.Box(Mr, FVector(Lr * 0.5f, W * 0.5f + 40.f, 20.f), R);
			B.K.Add(Limestone(0.69f), FVector(190.f, W + 80.f, 40.f), Mf);
			B.Box(Mf, FVector(95.f, W * 0.5f + 40.f, 20.f));
			for (const float S : { -1.f, 1.f })
			{
				const float Ls = SideLen[S > 0.f ? 1 : 0];
				const FVector Wm = P0 + U * Ls * 0.5f + Sv * S * (W * 0.5f + 20.f) + FVector(0, 0, Hh * 0.5f);
				B.K.Add(Limestone(0.72f), FVector(Ls, 40.f, Hh), Wm, R);
				B.Box(Wm, FVector(Ls * 0.5f, 20.f, Hh * 0.5f), R);
				// On the turn's outer side the stair's wall ends short of the passage's: a block closes the corner.
				const FVector E(C->Run, S * (W * 0.5f + 20.f), Z), Ps = P0 + Sv * S * (W * 0.5f + 20.f);
				if (Ps.X > E.X + 5.f)
				{
					const FVector Mid = (E + Ps) * 0.5f + FVector(0, 0, Hh * 0.5f);
					const FRotator Rc(0.f, (Ps - E).Rotation().Yaw, 0.f);
					B.K.Add(Limestone(0.72f), FVector(float(FVector::Dist2D(E, Ps)) + 40.f, 40.f, Hh), Mid, Rc);
					B.Box(Mid, FVector(float(FVector::Dist2D(E, Ps)) * 0.5f + 20.f, 20.f, Hh * 0.5f), Rc);
				}
			}
			StairCandle(P0 + U * 70.f + Sv * (W * 0.5f - 4.f) + FVector(0, 0, 165.f), R.Yaw - 90.f);
		}
		else if (const FWRGraveData::FRoom* Room = D.FindRoom(C->Room))
		{
			const FVector Rm = B.Local(Room->At);
			const float X0 = C->Run, X1 = FMath::Max(X0 + 100.f, Rm.X - Room->W * 0.5f + 20.f);
			const float Z = -C->Drop;
			B.K.Add(Limestone(0.75f), FVector(X1 - X0, W, 30.f), FVector((X0 + X1) * 0.5f, 0.f, Z - 15.f));
			for (const float S : { -1.f, 1.f }) B.K.Add(Limestone(0.72f), FVector(X1 - X0, 40.f, Hh), FVector((X0 + X1) * 0.5f, S * (W * 0.5f + 20.f), Z + Hh * 0.5f));
			B.K.Add(Limestone(0.7f), FVector(X1 - X0, W + 80.f, 40.f), FVector((X0 + X1) * 0.5f, 0.f, Z + Hh + 20.f));
			B.Box(FVector((X0 + X1) * 0.5f, 0.f, Z - 15.f), FVector((X1 - X0) * 0.5f, W * 0.5f, 15.f));
			for (const float S : { -1.f, 1.f }) B.Box(FVector((X0 + X1) * 0.5f, S * (W * 0.5f + 20.f), Z + Hh * 0.5f), FVector((X1 - X0) * 0.5f, 20.f, Hh * 0.5f));
			B.Box(FVector((X0 + X1) * 0.5f, 0.f, Z + Hh + 20.f), FVector((X1 - X0) * 0.5f, W * 0.5f + 40.f, 20.f));
			// A candle in a wall niche at the stair's foot (the Mourners lit the way down).
			B.N.Add(Candle(4.f), FVector(4.f, 4.f, 8.f), FVector(X0 + 40.f, W * 0.5f - 10.f, Z + 150.f));
		}
		// The hood: a gabled stone porch over the stair's head (walls of dressed stone on their footings, a slate roof
		// between stone gables, open at its back where you come in), the open iron grille gate swung back.
		const FSurf S = GreyStone(0.95f);
		const float Zh = GZ(B, 0.f, 0.f);
		for (const float Sd : { -1.f, 1.f }) StoneWall(B, FVector2D(-80.f, Sd * (W * 0.5f + 45.f)), FVector2D(240.f, Sd * (W * 0.5f + 45.f)), Zh, 260.f, 50.f, S, 830 + int32(Sd), 0.f, true, 0.f, true, true);
		const float Zt = Zh + 260.f;
		PitchRoof(B, FVector(80.f, 0.f, 0.f), 0.f, 320.f, W + 90.f, 50.f, Zt, 38.f, S, 840, 30.f);
		// A pointed arch over the way in at its back, a lantern hook.
		PointedArch(B, FVector(-80.f, 0.f, Zh), 0.f, 300.f, 0.f, 22.f, 56.f, S.Dim(1.08f), 6);
		for (float Y = -100.f; Y <= 100.f; Y += 14.f) B.K.Rod(Iron(), FVector(-80.f + 60.f, -W * 0.5f - 40.f + (Y + 100.f) * 0.15f, GZ(B, -20.f, -170.f)), FVector(-80.f + 60.f, -W * 0.5f - 40.f + (Y + 100.f) * 0.15f, GZ(B, -20.f, -170.f) + 220.f), 2.f);
		B.Lamp(FVector(200.f, 0.f, GZ(B, 0.f, 0.f) - 200.f), CandleC(), 300.f, 600.f);
		(void)A;
	}

	/** A collapsed subsidence pit with a rope down (GY 2.4 kit; a back door into the catacombs): the grave field fallen
	 *  into the quarry below, broken coffin boards in the slumped soil, a rope tied to a stake hanging to the room floor. */
	void SubsidenceHole(FBuild& B, AWRGraveScenery* A)
	{
		const FWRGraveData& D = FWRGraveData::Get();
		const FWRGraveData::FHole* H = D.Holes.FindByPredicate([A](const FWRGraveData::FHole& Q) { return Q.Id == A->SiteId; });
		if (!H) return;
		const float R = 240.f;
		// The shaft's chalk walls down to the room's ceiling (a ring of stones, rough).
		for (int32 k = 0; k < 10; ++k)
		{
			const float Ang = k * 2.f * PI / 10.f;
			const FVector Dir(FMath::Cos(Ang), FMath::Sin(Ang), 0.f);
			B.K.Add(Chalk(0.75f), FVector(170.f, 60.f, H->Drop), Dir * (R + 30.f) + FVector(0, 0, -H->Drop * 0.5f), FRotator(0.f, FMath::RadiansToDegrees(Ang) + 90.f, 0.f));
			B.Box(Dir * (R + 30.f) + FVector(0, 0, -H->Drop * 0.5f), FVector(85.f, 30.f, H->Drop * 0.5f), FRotator(0.f, FMath::RadiansToDegrees(Ang) + 90.f, 0.f));
		}
		// The slumped rim: soil, broken coffin boards, a stone gone in.
		for (int32 k = 0; k < 8; ++k) B.K.Add(OldWood(0.7f), FVector(150.f, 20.f, 4.f), GAt(B, FMath::Cos(k * 0.9f) * (R + 120.f), FMath::Sin(k * 0.9f) * (R + 120.f), 4.f), FRotator(15.f * (k % 3 - 1), 40.f * k, 10.f));
		Headstone(B, GAt(B, R + 60.f, 80.f), 160.f, 0, 80.f, 40.f, false, false, false, 77);
		// The rope: tied to a stake at the rim, down the shaft.
		const FVector Stake = GAt(B, -R - 160.f, 0.f);
		B.K.Add(OldWood(0.7f), FVector(14.f, 14.f, 90.f), Stake + FVector(0, 0, 20.f), FRotator(-15.f, 0.f, 0.f));
		B.Line(Stake + FVector(10.f, 0.f, 50.f), FVector(-R + 30.f, 0.f, -10.f), 2.f, 30.f, RopeC(), 6);
		B.Line(FVector(-R + 30.f, 0.f, -10.f), FVector(-R + 40.f, 0.f, -H->Drop + 50.f), 2.f, 0.f, RopeC(), 2);
	}

	void Mausoleum(FBuild& B, AWRGraveScenery* A)
	{
		// A family mausoleum (GY 2.4 kit: small, bronze-door, collapsed with a den, wax-crusted with a Wickbeetle nest),
		// in its railed plot with the family's own stones round it.
		const int32 V = A->Variant % 4;
		const FVector Base = GAt(B, 0.f, 0.f);
		WRGraveLook::Mausoleum(B, Base, 0.f, 400.f + 120.f * (V == 1), 500.f + 100.f * (V == 1), 380.f + 80.f * (V == 1), V, A->Variant * 7 + 3);
		const float Hx = 600.f, Hy = 500.f;
		Railing(B, FVector2D(-Hx, -Hy), FVector2D(Hx, -Hy));
		Railing(B, FVector2D(-Hx, Hy), FVector2D(Hx, Hy));
		Railing(B, FVector2D(-Hx, -Hy), FVector2D(-Hx, Hy));
		Railing(B, FVector2D(Hx, -Hy), FVector2D(Hx, -150.f));
		Railing(B, FVector2D(Hx, 150.f), FVector2D(Hx, Hy));
		for (int32 i = 0; i < 4; ++i) Headstone(B, GAt(B, 420.f, -350.f + i * 230.f), 0.f, i % 2, 80.f + 20.f * B.Rand(i), 4.f * B.Rand(i + 3), false, i == 2, true, A->Variant * 13 + i);
	}

	void MortsafeCluster(FBuild& B, AWRGraveScenery* A)
	{
		// Graves under iron cages (GY 2.4 kit: 3, 5 or 9 cages; one prised open): someone robbed these graves and someone
		// tried to stop it. The cages you can break for grave iron are the server's nodes (they stand on these graves);
		// the prised one is here, bent and broken.
		const int32 N = A->Variant % 5 == 2 ? 9 : A->Variant % 2 ? 5 : 3;
		for (int32 i = 0; i < N; ++i)
		{
			const float X = (i % 3 - 1) * 240.f, Y = (i / 3 - 1) * 320.f;
			const FVector Base = GAt(B, X - 120.f, Y);
			Headstone(B, Base, 0.f, 0, 85.f, 2.f * B.Rand(i), false, false, true, A->Variant * 17 + i);
			B.K.Add(Soil(0.85f), FVector(180.f, 80.f, 10.f), Base + FVector(100.f, 0.f, 2.f));
		}
		Mortsafe(B, GAt(B, 380.f, 0.f), 0.f, true, A->Variant * 3);
		B.K.Add(Black(0.35f), FVector(150.f, 60.f, 4.f), GAt(B, 380.f, 0.f, 1.f));
	}

	void SoulstoneOutcrop(FBuild& B, AWRGraveScenery* A)
	{
		// A grave slumped open on a slope, its bones crusted in soulstone (GY 2.4 kit; vivianite on bone): clear crystal
		// with a pale-green glow on the bone bed. The nodes are the server's; this is the slumped grave and the bed.
		const FVector Base = GAt(B, 0.f, 0.f);
		B.K.Add(Soil(0.8f), FVector(400.f, 260.f, 40.f), Base + FVector(0, 0, -10.f), FRotator(-12.f, 0.f, 4.f));
		Coffin(B, Base + FVector(-60.f, 40.f, 10.f), FRotator(-14.f, 20.f, 12.f), true, false, OldWood(0.6f));
		Headstone(B, Base + FVector(-260.f, 0.f, 0.f), 0.f, 0, 90.f, 0.f, true, false, false, A->Variant * 5);
		BonePile(B, Base + FVector(120.f, -60.f, 0.f), 70.f, A->Variant * 23, 1);
		for (int32 k = 0; k < 12; ++k)
		{
			const FVector P = Base + FVector(40.f + 160.f * B.Rand(k), -120.f + 240.f * B.Rand(k + 9), 10.f + 20.f * B.Rand(k + 3));
			B.K.Add(Soulstone(1.2f), FVector(8.f, 8.f, 16.f + 18.f * B.Rand(k + 5)), P, FRotator(30.f * (B.Rand(k + 7) - 0.5f), 0.f, 30.f * (B.Rand(k + 8) - 0.5f)), EWRLookMesh::Cone);
		}
		B.Lamp(Base + FVector(100.f, 0.f, 60.f), FLinearColor(FColor(159, 227, 192)), 500.f, 500.f);
	}

	void KillScene(FBuild& B, AWRGraveScenery* A)
	{
		// A predator's kill (GY 2.4 kit: Gravehounds on a Marrowgoat, Gloamcrows on a Palestrider, a Tombback burying a
		// Mournhare): the carcass left, the ground scored; the living part (the creatures) is the creature track's.
		const int32 V = A->Variant % 3;
		const FVector Base = GAt(B, 0.f, 0.f);
		const float Len = V == 1 ? 220.f : V == 0 ? 120.f : 50.f;
		// The ribcage, a long bone or two, a hide gone ragged.
		for (int32 r = 0; r < 7; ++r)
		{
			const float X = -Len * 0.4f + r * Len * 0.12f;
			for (const float S : { -1.f, 1.f }) B.Root({ Base + FVector(X, 0.f, Len * 0.18f), Base + FVector(X, S * Len * 0.22f, Len * 0.15f), Base + FVector(X + 6.f, S * Len * 0.25f, 4.f) }, 2.2f * Len / 120.f, 1.6f * Len / 120.f, BoneC(), 5);
		}
		LongBone(B, Base + FVector(Len * 0.5f, -30.f, 6.f), Base + FVector(Len * 0.9f, -20.f, 6.f), 2.5f * Len / 120.f, BoneC());
		B.K.Add(FSurf::Cloth(V == 1 ? Rgb(216, 212, 204) * 0.5f : Rgb(230, 225, 211) * 0.5f), FVector(Len * 0.7f, Len * 0.4f, 4.f), Base + FVector(-Len * 0.3f, Len * 0.3f, 3.f), FRotator(0.f, 30.f, 0.f));
		if (V == 1) Skull(B, Base + FVector(-Len * 0.7f, 0.f, 20.f), 2.4f, 190.f, BoneC());
		if (V == 2)
		{
			// The Tombback's mound: a grave slab lying over fresh soil where it buried its kill.
			B.K.Add(Soil(0.9f), FVector(160.f, 120.f, 40.f), Base + FVector(140.f, 0.f, 8.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			B.K.Add(GreyStone(0.8f), FVector(120.f, 70.f, 14.f), Base + FVector(140.f, 0.f, 30.f), FRotator(4.f, 10.f, 0.f));
		}
	}

	void WaysideToro(FBuild& B, AWRGraveScenery* A)
	{
		// A wayside tōrō shrine by the road (GY 2.4 kit: offerings of coins, a doll, a bowl, a lock of hair): a lantern in a
		// small stone niche, the offering on its sill. Faces the road (+X).
		const FVector Base = GAt(B, 0.f, 0.f);
		B.K.Add(GreyStone(0.85f), FVector(70.f, 180.f, 180.f), Base + FVector(-40.f, 0.f, 90.f));
		B.K.Add(GreyStone(0.85f), FVector(140.f, 40.f, 200.f), Base + FVector(0.f, -110.f, 100.f));
		B.K.Add(GreyStone(0.85f), FVector(140.f, 40.f, 200.f), Base + FVector(0.f, 110.f, 100.f));
		B.K.Add(Slate(0.8f), FVector(180.f, 270.f, 16.f), Base + FVector(0.f, 0.f, 208.f), FRotator(-6.f, 0.f, 0.f));
		Toro(B, Base + FVector(10.f, 0.f, 0.f), 0.f, 0.7f, true);
		const int32 V = A->Variant % 4;
		const FVector Sill = Base + FVector(40.f, 40.f, 22.f);
		if (V == 0) for (int32 c = 0; c < 6; ++c) B.K.Disc(Verdigris(1.1f), Sill + FVector(4.f * c, -6.f * c, c * 0.6f), FVector::UpVector, 7.f, 1.f);
		else if (V == 1) { B.Ball(Sill + FVector(0, 0, 16.f), 5.f, Rgb(220, 200, 180) * 0.5f, 0.8f); B.K.Add(Linen(0.8f), FVector(10.f, 8.f, 18.f), Sill + FVector(0, 0, 6.f)); }
		else if (V == 2) B.K.Add(FSurf::Glaze(Rgb(140, 120, 100) * 0.5f, 0.4f), FVector(22.f, 22.f, 8.f), Sill + FVector(0, 0, 4.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		else B.Root({ Sill, Sill + FVector(10.f, 4.f, 0.f), Sill + FVector(18.f, 10.f, 1.f) }, 1.4f, 0.6f, Rgb(40, 30, 24) * 0.6f, 4);
		B.Box(Base + FVector(-20.f, 0.f, 100.f), FVector(80.f, 130.f, 100.f));
		A->NearLamps = A->NightLights;
		A->NearPower = A->NightPower;
		A->NightLights.Reset();
		A->NightPower.Reset();
	}

	void BurnedCottage(FBuild& B, AWRGraveScenery* A)
	{
		// A burned cottage and its ergot field (survival-crafting KEPT): black rye gone to ergot in a fenced field (the wild
		// rye nodes are the server's), a crooked scarecrow, the cottage a blackened shell.
		B.Cottage(GAt(B, 0.f, 0.f), 0.f, 1, true);
		for (int32 k = 0; k < 12; ++k) B.K.Add(Black(0.5f), FVector(80.f, 60.f, 20.f), GAt(B, -200.f + 400.f * B.Rand(k), -200.f + 400.f * B.Rand(k + 5), 6.f), FRotator(0.f, 60.f * k, 10.f));
		const FVector Sc = GAt(B, 1700.f, 300.f);
		B.K.Rod(OldWood(0.7f), Sc, Sc + FVector(10.f, 0.f, 220.f), 6.f);
		B.K.Rod(OldWood(0.7f), Sc + FVector(0, -90.f, 160.f), Sc + FVector(10.f, 90.f, 175.f), 5.f);
		B.K.Add(Sackcloth(0.8f), FVector(30.f, 60.f, 80.f), Sc + FVector(5.f, 0.f, 150.f), FRotator(0.f, 0.f, 8.f));
		B.Ball(Sc + FVector(8.f, 0.f, 215.f), 16.f, Rgb(150, 132, 104) * 0.45f, 0.95f);
		for (int32 p = 0; p < 9; ++p) B.K.Add(OldWood(0.7f), FVector(8.f, 8.f, 110.f), GAt(B, 1300.f + p * 120.f, -500.f, 50.f), FRotator(4.f * (p % 3 - 1), 0.f, 0.f));
		B.Line(GAt(B, 1300.f, -500.f, 90.f), GAt(B, 2260.f, -500.f, 90.f), 1.f, 20.f, RopeC(), 8);
	}

	void AsphodelMeadow(FBuild& B, AWRGraveScenery* A)
	{
		// Pale lilies across a hollow and a half-built bone altar in the middle (survival-crafting KEPT; the bone altar
		// ritual's place): a stone slab on two stones, bones stacked on it in courses, the work stopped.
		const FVector Base = GAt(B, 0.f, 0.f);
		B.K.Add(GreyStone(0.85f), FVector(200.f, 120.f, 20.f), Base + FVector(0, 0, 70.f));
		for (const float S : { -1.f, 1.f }) B.K.Add(GreyStone(0.8f), FVector(60.f, 100.f, 70.f), Base + FVector(S * 70.f, 0.f, 35.f));
		for (int32 c = 0; c < 3; ++c) for (int32 k = 0; k < 6 - c; ++k) LongBone(B, Base + FVector(-80.f + k * 30.f + c * 15.f, -40.f, 86.f + c * 9.f), Base + FVector(-80.f + k * 30.f + c * 15.f, 40.f, 86.f + c * 9.f), 2.2f, BoneC());
		Skull(B, Base + FVector(60.f, 0.f, 120.f), 1.f, 0.f, BoneC());
		B.Box(Base + FVector(0, 0, 50.f), FVector(100.f, 60.f, 50.f));
		for (int32 f = 0; f < 60; ++f)
		{
			const float Ang = B.Rand(f * 3) * 2.f * PI, R = 200.f + 900.f * B.Rand(f * 3 + 1);
			const FVector P = GAt(B, FMath::Cos(Ang) * R, FMath::Sin(Ang) * R);
			B.Limb(P, P + FVector(0, 0, 70.f + 30.f * B.Rand(f)), 1.2f, 0.8f, Rgb(110, 122, 94) * 0.45f, 4);
			for (int32 b = 0; b < 5; ++b) B.Ball(P + FVector(0, 0, 55.f + b * 8.f), 3.5f, FLinearColor(0.82f, 0.8f, 0.76f), 0.6f);
		}
	}

	void OssuaryKitchen(FBuild& B, AWRGraveScenery* A)
	{
		// A crypt-keeper's hearth (survival-crafting KEPT): a half-sunk stone room open on one side, a hearth with a pot,
		// shelves of mourner's bread gone to stone, bones shelved by kind (the keepers sorted everything).
		const FVector Base = GAt(B, 0.f, 0.f);
		for (const float S : { -1.f, 1.f }) { B.K.Add(GreyStone(0.85f), FVector(500.f, 50.f, 260.f), Base + FVector(0.f, S * 250.f, 130.f)); B.Box(Base + FVector(0.f, S * 250.f, 130.f), FVector(250.f, 25.f, 130.f)); }
		B.K.Add(GreyStone(0.85f), FVector(50.f, 550.f, 260.f), Base + FVector(-250.f, 0.f, 130.f));
		B.Box(Base + FVector(-250.f, 0.f, 130.f), FVector(25.f, 275.f, 130.f));
		B.K.Add(Slate(0.75f), FVector(560.f, 580.f, 18.f), Base + FVector(0.f, 0.f, 268.f), FRotator(-5.f, 0.f, 0.f));
		// The hearth against the back wall, its chimney, a pot on a crane.
		B.K.Add(GreyStone(0.7f), FVector(80.f, 200.f, 160.f), Base + FVector(-200.f, 0.f, 80.f));
		B.K.Add(Black(0.5f), FVector(10.f, 130.f, 90.f), Base + FVector(-158.f, 0.f, 50.f));
		B.Ball(Base + FVector(-140.f, 0.f, 50.f), 26.f, Rgb(40, 38, 36) * 0.5f, 0.5f, 0.8f);
		for (int32 s = 0; s < 3; ++s)
		{
			B.K.Add(OldWood(0.7f), FVector(40.f, 300.f, 5.f), Base + FVector(-60.f + s * 0.f, 220.f, 60.f + s * 60.f));
			for (int32 k = 0; k < 6; ++k)
			{
				if (s == 1) B.Ball(Base + FVector(-60.f, 100.f + k * 45.f, 75.f + s * 60.f), 12.f, Rgb(120, 110, 96) * 0.5f, 0.95f, 0.6f);
				else LongBone(B, Base + FVector(-75.f, 90.f + k * 45.f, 66.f + s * 60.f), Base + FVector(-45.f, 90.f + k * 45.f, 66.f + s * 60.f), 2.f, BoneC());
			}
		}
	}

	void BoneCairn(FBuild& B, AWRGraveScenery* A)
	{
		// Skulls stacked as a waymark on a rise (GY 2.4 kit): a cone of stones capped with a ring of skulls facing out.
		const FVector Base = GAt(B, 0.f, 0.f);
		for (int32 c = 0; c < 4; ++c) for (int32 k = 0; k < 8 - c * 2; ++k)
		{
			const float Ang = (k + 0.5f * c) * 2.f * PI / (8 - c * 2);
			B.K.Add(GreyStone(0.75f + 0.1f * (k % 3)), FVector(40.f, 34.f, 26.f), Base + FVector(FMath::Cos(Ang) * (70.f - c * 16.f), FMath::Sin(Ang) * (70.f - c * 16.f), 12.f + c * 24.f), FRotator(0.f, FMath::RadiansToDegrees(Ang), 0.f));
		}
		for (int32 k = 0; k < 5; ++k) Skull(B, Base + FVector(FMath::Cos(k * 1.256f) * 18.f, FMath::Sin(k * 1.256f) * 18.f, 112.f + (k % 2) * 16.f), 1.f, FMath::RadiansToDegrees(k * 1.256f), BoneC());
		B.Box(Base + FVector(0, 0, 60.f), FVector(70.f, 70.f, 60.f));
		(void)A;
	}

	void StarfallMound(FBuild& B, AWRGraveScenery* A)
	{
		// The Starfall shaft, sealed long ago (GY C8): a low turf mound with a ring of kerb stones and a great capstone, a
		// soulstone-crusted iron band round it, under which the shaft drops to the meteorite in the quarry floor.
		const FVector Base = GAt(B, 0.f, 0.f);
		B.K.Add(Turf(0.9f), FVector(1600.f, 1600.f, 160.f), Base + FVector(0, 0, 10.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		for (int32 k = 0; k < 18; ++k) B.K.Add(GreyStone(0.8f), FVector(100.f, 60.f, 70.f), Base + FRotator(0.f, k * 20.f, 0.f).Vector() * 820.f + FVector(0, 0, 20.f), FRotator(0.f, k * 20.f + 90.f, 0.f));
		B.K.Add(DarkStone(0.9f), FVector(420.f, 360.f, 60.f), Base + FVector(0, 0, 120.f), FRotator(2.f, 18.f, 0.f));
		B.K.Add(Iron(), FVector(440.f, 380.f, 10.f), Base + FVector(0, 0, 112.f), FRotator(2.f, 18.f, 0.f));
		B.Box(Base + FVector(0, 0, 60.f), FVector(800.f, 800.f, 70.f));
		(void)A;
	}

	bool Build(FBuild& B, AWRGraveScenery* A)
	{
		const FName K = A->Kind;
		if (K == TEXT("lychgate_chapel")) LychgateChapel(B);
		else if (K == TEXT("row_of_named")) RowOfNamed(B);
		else if (K == TEXT("dog_graves")) DogGraves(B);
		else if (K == TEXT("ford_of_washing")) FordOfWashing(B, A);
		else if (K == TEXT("smiths_row")) SmithsRow(B);
		else if (K == TEXT("seven_names")) SevenNames(B, A);
		else if (K == TEXT("broken_procession")) BrokenProcession(B);
		else if (K == TEXT("watch_house")) WatchHouse(B);
		else if (K == TEXT("lime_kilns")) LimeKilns(B);
		else if (K == TEXT("rows_end")) RowsEnd(B);
		else if (K == TEXT("lantern_pond")) LanternPond(B, A);
		else if (K == TEXT("root_split_tombs")) RootSplitTombs(B);
		else if (K == TEXT("stair_foot")) StairFoot(B);
		else if (K == TEXT("crypt_mouth")) CryptMouth(B, A);
		else if (K == TEXT("subsidence_hole")) SubsidenceHole(B, A);
		else if (K == TEXT("starfall_mound")) StarfallMound(B, A);
		else if (K == TEXT("mausoleum")) Mausoleum(B, A);
		else if (K == TEXT("mortsafe_cluster")) MortsafeCluster(B, A);
		else if (K == TEXT("soulstone_outcrop")) SoulstoneOutcrop(B, A);
		else if (K == TEXT("kill_scene")) KillScene(B, A);
		else if (K == TEXT("wayside_toro")) WaysideToro(B, A);
		else if (K == TEXT("burned_cottage")) BurnedCottage(B, A);
		else if (K == TEXT("asphodel_meadow")) AsphodelMeadow(B, A);
		else if (K == TEXT("ossuary_kitchen")) OssuaryKitchen(B, A);
		else if (K == TEXT("bone_cairn")) BoneCairn(B, A);
		else return false;
		return true;
	}
}
