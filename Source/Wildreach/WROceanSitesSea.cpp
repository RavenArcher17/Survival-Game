// The Ocean's sea sites (cooks/biome-ocean.md 2.4 tables; cooks/build-biome-ocean.md 2.2): the Sunken Market, the Kelp
// Cathedral, the Otter Barren, the Mooring Stones, the wrecks, the Clam Garden, the Whale Fall and the Colossus's Hand,
// on the forest's FBuild (WROceanSites.cpp keeps the land's sites and the kit).
#include "WROceanSceneryParts.h"
#include "Wildreach.h"

namespace WROceanParts
{
	namespace { float SeaGz(FBuild& B, float X, float Y) { return B.G(X, Y, 0.f); } }

	bool SeaSite(FOcCtx& C)
	{
		FBuild& B = C.B;
		const FName K = C.A->Kind;
		const float G = SeaGz(B, 0, 0);
		const float Sea = C.SeaZ();
		if (K == TEXT("sunken_market"))
		{
			// The city's market on the reef flat (dry only in the King Tide): stone stall frames round a paved square,
			// amphorae in rows, a fountain with a carved fish; the Low Gate at its east edge, sealed by sand.
			// (look round 5: a checkerboard of separate pale squares. The made square: flags laid in rows, lifted, broken,
			// silted over in drifts; the stalls worn stone, two of them down; the fountain's carved fish.)
			OcGenPaint(C, TEXT("SM_OceanMarketFloor_A"), FVector(0, 0, G), FRotator::ZeroRotator, FVector(1.f), true, true, true, 0.f);
			for (int32 s = 0; s < 10; ++s)
			{
				// (the stalls stand on the made square's level)
				const FVector St = FRotator(0.f, s * 36.f, 0.f).RotateVector(FVector(1100.f, 0, 0));
				const bool bDown = s == 3 || s == 7;
				OcGenPaint(C, bDown ? TEXT("SM_OceanStall_B") : TEXT("SM_OceanStall_A"), FVector(St.X, St.Y, G - 4.f), FRotator(0.f, s * 36.f, 0.f), FVector(1.f), true, true, true, 0.f);
				// the amphorae, silted, one or two fallen and broken
				for (int32 a = 0; a < 4; ++a)
				{
					const bool bFall = B.Rand(s * 7 + a) < 0.3f;
					B.K.Add(FSurf::Rock(OcSRGB(0x8A, 0x5A, 0x40) * 0.42f, 0.9f), FVector(34.f, 34.f, bFall ? 50.f : 66.f), FVector(St.X, St.Y, G + (bFall ? 14.f : 30.f)) + FRotator(0.f, s * 36.f, 0.f).RotateVector(FVector(-70.f, -90.f + a * 60.f, 0.f)), FRotator(bFall ? 80.f : 0.f, 30.f * a, 0.f), EWRLookMesh::Sphere);
				}
			}
			OcGenPaint(C, TEXT("SM_OceanFountain_A"), FVector(0, 0, G - 2.f), FRotator(0.f, 20.f, 0.f), FVector(1.f), true, true, true, 0.f);
			for (int32 c = 0; c < 8; ++c) OcCoral(C, FVector(-900.f + c * 260.f, 900.f - (c % 3) * 400.f, G), 0.6f + 0.3f * B.Rand(c), c % 6, c);
			return true;
		}
		if (K == TEXT("kelp_cathedral"))
		{
			// The tallest grove (30 m), its sunbeams in columns; the anchor stone Hae-won sends you to touch (a Saltkin
			// mooring block with a rotted iron ring) at its heart; the Wavecharger herd anchors here at night.
			// (look round 5: bare poles with flat flags; the made giant kelp, a forest of columns, the anchor stone's clearing)
			for (int32 k = 0; k < 90; ++k)
			{
				const float A = B.Rand(k * 3) * 2.f * PI, D = 350.f + 2400.f * FMath::Sqrt(B.Rand(k * 7));
				const FVector F(FMath::Cos(A) * D, FMath::Sin(A) * D, 0.f);
				const float Gf = SeaGz(B, F.X, F.Y);
				OcKelpPlant(C, FVector(F.X, F.Y, Gf), Sea - Gf, 30.f + 25.f * (B.Rand(k) - 0.5f), k, Sea - Gf > 1500.f);
			}
			B.K.Add(OcLime(0.8f), FVector(200.f, 160.f, 120.f), FVector(0, 0, G + 50.f));
			B.K.Ring(OcRust(), FVector(102.f, 0, G + 80.f), 26.f, 6.f, 8.f, 8);
			B.Box(FVector(0, 0, G + 50.f), FVector(100.f, 80.f, 60.f));
			for (int32 sb = 0; sb < 6; ++sb) B.Loop(TEXT("ocean.sunbeam"), FVector(-1200.f + sb * 480.f, (sb % 2) * 600.f - 300.f, Sea - 200.f), FRotator(-80.f, 0.f, 0.f), 3.f);
			return true;
		}
		if (K == TEXT("otter_barren"))
		{
			// A purple urchin barren in a kelp gap (the otters keep the urchins down: where they don't, the kelp goes).
			for (int32 u = 0; u < 30; ++u)
			{
				const FVector P((B.Rand(u) - 0.5f) * 2400.f, (B.Rand(u + 50) - 0.5f) * 2400.f, 0.f);
				B.Ball(FVector(P.X, P.Y, SeaGz(B, P.X, P.Y) + 8.f), 9.f, OcUrchin(), 0.6f);
				for (int32 s = 0; s < 6; ++s) B.K.Spike(FSurf::Stone(OcUrchin() * 1.2f, 0.5f), FVector(P.X, P.Y, SeaGz(B, P.X, P.Y) + 8.f), FRotator(25.f + s * 10.f, s * 60.f, 0.f).Vector(), 2.f, 14.f);
			}
			for (int32 k = 0; k < 14; ++k)
			{
				const float A = k / 14.f * 2.f * PI;
				const FVector F(FMath::Cos(A) * 1600.f, FMath::Sin(A) * 1600.f, 0.f);
				OcKelpPlant(C, FVector(F.X, F.Y, SeaGz(B, F.X, F.Y)), Sea - SeaGz(B, F.X, F.Y), A * 57.3f + 90.f, k + 7, false);
				OcKelpPlant(C, FVector(F.X, F.Y, 0.f) * 1.12f + FVector(0, 0, SeaGz(B, F.X * 1.12f, F.Y * 1.12f)), Sea - SeaGz(B, F.X * 1.12f, F.Y * 1.12f), A * 57.3f + 70.f, k + 31, false);
			}
			return true;
		}
		if (K == TEXT("mooring_stones"))
		{
			// A ring of eight Saltkin bollard stones in the shallows (1-2 m deep), iron rings set in each, old rope rotted
			// in the rings: where the Saltkin tied off their catch (and where the Reef Tyrant rests: tie it off here).
			for (int32 m = 0; m < 8; ++m)
			{
				const FRotator R(0.f, m * 45.f, 0.f);
				const FVector P = R.RotateVector(FVector(1800.f, 0, 0));
				const float Gm = SeaGz(B, P.X, P.Y);
				// (look round 5: smooth cylinders; the made stones, tapered, worn, cracked, their rope groove and wave band, the
				// tide's weed and barnacles; a rusted ring on a staple, the rotted rope)
				const FRotator Rm(2.f * (B.Rand(m) - 0.5f), m * 45.f + 30.f * B.Rand(m + 9), 2.f * (B.Rand(m + 3) - 0.5f));
				OcGenPaint(C, m % 2 ? TEXT("SM_OceanMooringStone_B") : TEXT("SM_OceanMooringStone_A"), FVector(P.X, P.Y, Sea), Rm, FVector(1.f), false, true, true, 0.f);
				const FSurf Rusty = FSurf::Steel(OcSRGB(0x5A, 0x34, 0x22) * 0.45f, 0.9f);
				B.K.Add(Rusty, FVector(16.f, 30.f, 14.f), FVector(P.X, P.Y, Sea + 70.f) - R.Vector() * 58.f, R);
				B.K.Ring(Rusty, FVector(P.X, P.Y, Sea + 48.f) - R.Vector() * 66.f, 20.f, 5.f, 5.f, 10);
				B.K.Rod(FSurf::Cloth(OcSRGB(0x4A, 0x40, 0x2A) * 0.4f), FVector(P.X, P.Y, Sea + 30.f) - R.Vector() * 68.f, FVector(P.X, P.Y, Sea - 60.f) - R.Vector() * 120.f, 3.f);
				B.Box(FVector(P.X, P.Y, (Sea + Gm + 120.f) * 0.5f), FVector(55.f, 55.f, (Sea - Gm + 120.f) * 0.5f));
			}
			return true;
		}
		if (K == TEXT("impaled_ship"))
		{
			// A newcomer ship run up onto the reef crest: its bow 4 m out of the surf, its stern hanging over the slope; a
			// broken mast; the captain's chest in the forecastle. Tidecoils in the hull.
			// (look round 5: a box hull with a flat square sail; the made hull, clinker planked, stove in to starboard with its
			// frames showing, run up the crest bow-high; the mast broken, a spar hanging, the sail in rags)
			const FRotator Rh(9.f, 0.f, -7.f);
			// (round 6: the made wreck carries its own mast, split where it broke, the yard hanging into the sea, the slack
			// rigging trailing in the water and the sail's rags, its deck and hatch)
			OcGenPaint(C, TEXT("SM_OceanHull_A"), FVector(0, 0, Sea - 170.f), Rh, FVector(1.f), true, true, false, 0.f);
			B.Box(FVector(900.f, 0, Sea + 250.f), FVector(400.f, 220.f, 30.f), FRotator(8.f, 0.f, 0.f));
			// (round 5 second pass: nothing showed what she's impaled on) The reef crest's rocks under her bow, one through her
			// stove-in side, the surf working round them.
			static const FVector4 Crest[5] = { FVector4(950.f, 20.f, -230.f, 2.3f), FVector4(1150.f, 200.f, -170.f, 1.6f), FVector4(620.f, -260.f, -190.f, 1.7f),
				FVector4(1300.f, -90.f, -150.f, 1.3f), FVector4(300.f, -330.f, -210.f, 1.2f) };
			static const TCHAR* CrestMesh[3] = { TEXT("SM_OceanBoulder_A"), TEXT("SM_OceanBoulder_B"), TEXT("SM_OceanBoulder_C") };
			for (int32 r = 0; r < 5; ++r)
				// (12-07: in their own pale coral-stone colours, wet tops in the sun, they read from the shore as three ice floes
				// under her; the reef's rock dark and weed-stained where the surf works it)
				OcGen(C, CrestMesh[r % 3], FVector(Crest[r].X, Crest[r].Y, Sea + Crest[r].Z), FRotator(0.f, 70.f * r + 15.f, 4.f * (r - 2)), FVector(Crest[r].W, Crest[r].W * 0.85f, Crest[r].W), OcReefRock() * (0.85f + 0.15f * (r % 3)), r == 0);
			B.Loop(TEXT("ocean.surf_crest"), FVector(-300.f, 0, Sea), FRotator::ZeroRotator, 2.f);
			return true;
		}
		if (K == TEXT("sunwatch_barque"))
		{
			// A Sunwatch sun-barque (cedar, the high curved prow) sunk on the reef slope at 18 m, its sun-disc prow coral-
			// crusted: the war came by sea too.
			// (look round 5: plank boxes; the made wreck: its keel, its frames standing broken at their own heights, the lower
			// strakes, the high curved prow, silted on its side)
			// (round 6: on the reef slope the bow's frames went under the rising sand and the prow stood alone 8 m off: she
			// lies along the slope now, pitched to the ground under her bow and stern)
			const float Gst = SeaGz(B, -900.f, 0.f), Gbw = SeaGz(B, 900.f, 0.f);
			const float Bz = 0.5f * (Gst + Gbw) - 25.f;
			const FRotator Rw(FMath::RadiansToDegrees(FMath::Atan2(Gbw - Gst, 1800.f)), 0.f, 14.f);
			OcGenPaint(C, TEXT("SM_OceanBarqueWreck_A"), FVector(0, 0, Bz), Rw, FVector(1.f), true, true, false, 0.f);
			// the sun-disc on her prow's tip, coral grown on it
			const FVector Tip = FVector(0, 0, Bz) + Rw.RotateVector(FVector(886.f, 0, 552.f));
			B.K.Disc(OcGold(), Tip + Rw.RotateVector(FVector(14.f, 0, 22.f)), Rw.RotateVector(FVector(1, 0, 0.5f).GetSafeNormal()), 110.f, 8.f);
			for (int32 c = 0; c < 6; ++c) OcCoral(C, Tip + FVector(-20.f, (c - 2.5f) * 24.f, -40.f - c * 30.f), 0.35f, c % 6, c);
			return true;
		}
		if (K == TEXT("clam_garden"))
		{
			// Forty giant clams (1-2 m, mantles glowing blue and green): the clams themselves are the Ocean's nodes; here
			// the garden's bed of sand and broken shell.
			// (look round 5: cream discs; the made clams in clusters of two to five, half in the sand, coral rubble and broken
			// shell round them, the sand heaped against them)
			// (round 6: tighter clusters, five to twelve clams within about 6 m, seven clusters round the garden)
			int32 Cl = 0;
			for (int32 g = 0; g < 7; ++g)
			{
				const float A = (g + 0.4f * B.Rand(g * 3 + 2)) / 7.f * 2.f * PI, R = 500.f + 1300.f * B.Rand(g * 5 + 1);
				const FVector Gc(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.f);
				const int32 N = 5 + int32(B.Rand(g * 7) * 7.99f);
				for (int32 c = 0; c < N; ++c)
				{
					const FVector Pc = Gc + FRotator(0.f, 137.5f * c + 360.f * B.Rand(g * 11), 0.f).Vector() * (40.f + 260.f * FMath::Sqrt((c + 0.5f) / N) * (0.8f + 0.4f * B.Rand(g * 13 + c)));
					OcClamMade(C, FVector(Pc.X, Pc.Y, SeaGz(B, Pc.X, Pc.Y)), 360.f * B.Rand(g * 17 + c), 0.9f + 0.9f * B.Rand(g * 19 + c), Cl++);
				}
				// (round 5 second pass: the rubble the boulders' own shapes, small, half in the sand; no sand-heap discs)
				static const TCHAR* Rb[3] = { TEXT("SM_OceanBoulder_A"), TEXT("SM_OceanBoulder_B"), TEXT("SM_OceanBoulder_C") };
				for (int32 r = 0; r < 6; ++r)
				{
					const FVector Pr = Gc + FRotator(0.f, 360.f * B.Rand(g * 23 + r), 0.f).Vector() * (80.f + 260.f * B.Rand(g * 29 + r));
					const float Rs = 0.1f + 0.14f * B.Rand(g * 31 + r);
					OcGenPaint(C, Rb[(g + r) % 3], FVector(Pr.X, Pr.Y, SeaGz(B, Pr.X, Pr.Y) - 6.f), FRotator(0.f, 60.f * r + 17.f * g, 0.f), FVector(Rs, Rs, Rs * 0.7f), false, false, 1, 0.f);
				}
			}
			for (int32 s = 0; s < 60; ++s)
			{
				const float Sx = (B.Rand(s) - 0.5f) * 3000.f, Sy = (B.Rand(s + 40) - 0.5f) * 3000.f;
				B.K.Add(OcShell(), FVector(18.f, 12.f, 4.f), FVector(Sx, Sy, SeaGz(B, Sx, Sy) + 1.f), FRotator(0.f, s * 23.f, 10.f), EWRLookMesh::Cone);
			}
			return true;
		}
		if (K == TEXT("whale_fall"))
		{
			// A whale skeleton on a ledge of the Blue Wall at 45 m: skull, jaw, the spine's vertebrae laid out, ribs
			// arching, furred with bone-worms (a rust-red fuzz); hagfish drift through the ribs; a newcomer diver's helmet.
			// (look round 5: a small white stick figure; the made skeleton, 18 m, mats and worms on its bones, silted)
			OcGenPaint(C, TEXT("SM_OceanWhaleFall_A"), FVector(0, 0, G - 6.f), FRotator::ZeroRotator, FVector(1.f), true, true, false, 0.f);
			B.Ball(FVector(-300.f, 380.f, G + 26.f), 30.f, OcSRGB(0x8C, 0x6A, 0x3A) * 0.5f, 0.3f);      // the helmet
			B.K.Disc(OcSeaGlass(), FVector(-270.f, 380.f, G + 30.f), FVector(1, 0, 0), 30.f, 3.f);
			return true;
		}
		if (K == TEXT("colossus_hand"))
		{
			// A Sunwatch colossus's severed stone hand, 8 m long, on the reef, fingers half-curled; tidecoral grows thickest
			// on it (its nodes are the richest field). It belongs to a second statue that fell into the sea.
			// (look round 5: a tan cylinder; the made hand, fingers half closed, the wrist broken, coral and weed on it, its
			// lower third in the sand)
			OcGenPaint(C, TEXT("SM_OceanColossusHand_A"), FVector(0, 0, G), FRotator(0.f, 0.f, 4.f), FVector(1.f), true, true, true, 0.f);
			// (coral heads grown on its upper faces: the forearm's top, the heel of the palm, the little finger's edge)
			static const FVector Heads[6] = { FVector(-260.f, 10.f, 122.f), FVector(-150.f, -50.f, 118.f), FVector(-30.f, 140.f, 104.f), FVector(40.f, -160.f, 96.f), FVector(160.f, -168.f, 86.f), FVector(-90.f, 115.f, 112.f) };
			for (int32 c = 0; c < 6; ++c) OcCoral(C, Heads[c] + FVector(0, 0, G), 0.35f + 0.25f * B.Rand(c), c % 6, c + 3);
			return true;
		}
		return false;
	}
}
