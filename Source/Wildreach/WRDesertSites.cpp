// The Desert's 35 hand-made story sites and its kit POIs (cooks/biome-desert.md 2.4, cooks/build-biome-desert.md 2.2):
// every site tells its story by placement only (DD SPEC: no actors, no staged scenes), built exactly as the cook's table
// says; what you take from them is a server spot or cache (desert.json). The kit's nine kinds stand where desert.mjs put
// them (Poisson 150 m, the route rule, the density fill), each fitted to the ground it stands on.
#include "WRDesertSceneryParts.h"
#include "Wildreach.h"
#include "WRFx.h"
#include "WRTuning.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "WRGroundTrail.h"

namespace WRDesertParts
{
	namespace
	{
		/** A natural rock (the SimpleRocks set, as the Storm peaks' boulders) fitted to Size (cm), its bottom at Base (the
		 *  actor's space), in the rock material tinted; collides. Null where the set is missing. */
		UStaticMeshComponent* DsRockMesh(AActor* A, int32 Which, const FVector& Size, const FVector& Base, const FRotator& Rot, const FLinearColor& Tint)
		{
			static const TCHAR* Names[] = { TEXT("01A"), TEXT("02A"), TEXT("05A"), TEXT("08A"), TEXT("09A"), TEXT("12A") };
			const TCHAR* N = Names[((Which % 6) + 6) % 6];
			UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/SimpleRocks/3D_Assets/Meshes/Rocks/SM_SimpleRock_%s.SM_SimpleRock_%s"), N, N));
			if (!Mesh) return nullptr;
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(A);
			C->SetStaticMesh(Mesh);
			C->SetupAttachment(A->GetRootComponent());
			const FBox Bx = Mesh->GetBoundingBox();
			const FVector S = Bx.GetSize(), Scale(Size.X / FMath::Max(1.f, S.X), Size.Y / FMath::Max(1.f, S.Y), Size.Z / FMath::Max(1.f, S.Z));
			C->SetRelativeScale3D(Scale);
			C->SetRelativeRotation(Rot);
			C->SetRelativeLocation(Base + Rot.RotateVector(FVector(-Bx.GetCenter().X * Scale.X, -Bx.GetCenter().Y * Scale.Y, -Bx.Min.Z * Scale.Z)));
			if (A->GetNetMode() != NM_DedicatedServer)
			{
				if (UMaterialInterface* Rk = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Rock.M_Rock")))
				{
					UMaterialInstanceDynamic* Mi = UMaterialInstanceDynamic::Create(Rk, A);
					Mi->SetVectorParameterValue(TEXT("Tint"), Tint);
					C->SetMaterial(0, Mi);
				}
			}
			C->SetCollisionProfileName(TEXT("BlockAll"));
			C->SetCanEverAffectNavigation(false);
			C->RegisterComponent();
			return C;
		}
		/** The sandstone cliff face (Tools/art/make_meshes.py cliff_face, SM_CliffFace_A: 30 m across, 20 m high, its
		 *  front +X, a flat-ish panel) fitted to Size (across, deep, high: cm), the middle of its front foot at Foot (the
		 *  actor's space), its front facing Yaw; in the rock material tinted, colliding. False where the mesh is missing.
		 *  (look round 7: the Hands Wall and the Kite Cliffs were plain red boxes) */
		bool DsCliffFace(AActor* A, const FVector& Size, const FVector& Foot, float Yaw, const FLinearColor& Tint)
		{
			UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/Gen/SM_CliffFace_A.SM_CliffFace_A"));
			if (!Mesh) return false;
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(A);
			C->SetStaticMesh(Mesh);
			C->SetupAttachment(A->GetRootComponent());
			C->SetRelativeScale3D(FVector(Size.Y / 600.f, Size.X / 3000.f, Size.Z / 2000.f));
			C->SetRelativeRotation(FRotator(0.f, Yaw, 0.f));
			C->SetRelativeLocation(Foot);
			if (A->GetNetMode() != NM_DedicatedServer)
			{
				if (UMaterialInterface* Rk = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Rock.M_Rock")))
				{
					UMaterialInstanceDynamic* Mi = UMaterialInstanceDynamic::Create(Rk, A);
					Mi->SetVectorParameterValue(TEXT("Tint"), Tint);
					for (int32 m = 0; m < FMath::Max(1, C->GetNumMaterials()); ++m) C->SetMaterial(m, Mi);
				}
			}
			C->SetCollisionProfileName(TEXT("BlockAll"));
			C->SetCanEverAffectNavigation(false);
			C->RegisterComponent();
			return true;
		}
		/** A newcomer's tent half under sand: ridge pole, canvas sides, guy lines to pegs, sand drifted over one side. */
		void DsTent(FBuild& B, const FVector& Base, float Yaw, float Bury, int32 Seed)
		{
			const FRotator R(0.f, Yaw, 0.f);
			const FVector O = Base - FVector(0, 0, Bury);
			for (int32 e = -1; e <= 1; e += 2) B.K.Rod(DsSunBleach(0.7f), O + R.RotateVector(FVector(e * 160.f, 0, 0)), O + R.RotateVector(FVector(e * 160.f, 0, 190.f)), 5.f);
			B.K.Rod(DsSunBleach(0.7f), O + R.RotateVector(FVector(-170.f, 0, 190.f)), O + R.RotateVector(FVector(170.f, 0, 190.f)), 5.f);
			for (int32 sd = -1; sd <= 1; sd += 2) B.K.Hang(DsLinen(0.75f + 0.1f * B.Rand(Seed + sd)), FVector(330.f, 230.f, 5.f), O + R.RotateVector(FVector(0, sd * 80.f, 95.f)), R + FRotator(0.f, 0.f, sd * 34.f + 90.f), 11.f, true);
			for (int32 g = 0; g < 4; ++g) B.Line(O + R.RotateVector(FVector(g < 2 ? -170.f : 170.f, 0, 190.f)), Base + R.RotateVector(FVector(g < 2 ? -320.f : 320.f, g % 2 ? 160.f : -160.f, 0.f)), 1.f, 6.f, DsRGB(0x9C, 0x84, 0x60) * 0.45f, 4);
			DsDrift(B.K, DsSandFill(0.95f), FVector(360.f, 200.f, 120.f), Base + R.RotateVector(FVector(0, 140.f, -20.f)), R);
		}
		/** A Dromad (or a horse) sunk to the neck in a dune: the head and the top of the pack showing, the sand drifted round. */
		void DsSunkDromad(FBuild& B, const FVector& Base, float Yaw, int32 Seed)
		{
			const FRotator R(0.f, Yaw, 0.f);
			B.K.Add(DsHide(0.9f), FVector(140.f, 110.f, 60.f), Base + FVector(0, 0, 10.f), R);                               // the pack's top
			B.Limb(Base + R.RotateVector(FVector(80.f, 0, 0.f)), Base + R.RotateVector(FVector(140.f, 0, 90.f)), 20.f, 14.f, DsRGB(0xB8, 0x98, 0x70) * 0.5f, 7);
			B.M.Lathe(Base + R.RotateVector(FVector(140.f, 0, 90.f)), R.RotateVector(FVector(1, 0, -0.4f)).GetSafeNormal(), 60.f, { FVector(0.f, 16.f, 18.f), FVector(0.7f, 12.f, 14.f), FVector(1.f, 8.f, 9.f) }, 8, DsRGB(0xB8, 0x98, 0x70) * 0.48f, 0.8f);
			DsDrift(B.K, DsSandFill(0.95f), FVector(320.f, 260.f, 70.f), Base + FVector(0, 0, -10.f), R);
		}
	}

	void DsGroundPatch(FDsCtx& C, const FVector& Local, float Inner, float Outer, const FColor& Col, float Rough, std::initializer_list<float> Layers, int32 Seed)
	{
		if (C.B.bServer) return;
		FWRTrailLook L;
		L.Colour = FLinearColor(Col);
		int32 k = 0;
		for (const float W : Layers) if (k < 6) L.Layers[k++] = W;
		L.Rough = Rough;
		const FVector W3 = C.A->GetActorTransform().TransformPosition(Local);
		WRGroundTrail::Patch(C.A, C.A->GetRootComponent(), FVector2D(W3.X, W3.Y), Inner, Outer, L, Seed);
	}

	bool Site(FDsCtx& C)
	{
		FBuild& B = C.B;
		const FName K = C.A->Kind;
		const float G = B.G(0, 0, 0.f);
		// ---------------------------------------------------------------- D1 the Wreck Strand
		if (K == TEXT("tall_wreck_site"))
		{
			// S1: the castaways' ship (the landmark builds the hull). The hold's empty casks spilled on the sand, every bung
			// out; a grave line of six driftwood crosses facing the sea; the cask labels match the camps'.
			for (int32 c = 0; c < 9; ++c) DsCask(B, FVector(400.f + (c % 3) * 110.f, -600.f + (c / 3) * 90.f, B.G(400.f + (c % 3) * 110.f, -600.f + (c / 3) * 90.f, G)), c * 40.f, c % 4 == 0);
			for (int32 g = 0; g < 6; ++g) { const FVector P(-900.f, -500.f + g * 200.f, 0.f); DsCross(B, FVector(P.X, P.Y, B.G(P.X, P.Y, G)), 180.f, g); }
			return true;
		}
		if (K == TEXT("salt_cutters"))
		{
			// S2: salt cakes stacked to dry; one stack dragged in a line toward a Dunejaw trough, ending in a snapped harness.
			for (int32 s = 0; s < 4; ++s) for (int32 h = 0; h < 4; ++h) B.K.Add(DsSalt(), FVector(60.f, 40.f, 30.f), FVector(-200.f + s * 120.f, -100.f, B.G(-200.f + s * 120.f, -100.f, G) + 15.f + h * 31.f), FRotator(0.f, s * 7.f + h * 13.f, 0.f));
			for (int32 d = 0; d < 9; ++d) B.K.Add(DsSalt(), FVector(60.f, 40.f, 30.f), FVector(300.f + d * 140.f, 200.f + d * 40.f, B.G(300.f + d * 140.f, 200.f + d * 40.f, G) + 12.f), FRotator(10.f * d, d * 23.f, 6.f));
			B.K.Add(DsSunBleach(0.6f), FVector(240.f, 80.f, 14.f), FVector(1600.f, 560.f, B.G(1600.f, 560.f, G) + 8.f), FRotator(0.f, 16.f, 0.f));       // the sledge
			B.Line(FVector(1700.f, 560.f, B.G(1700.f, 560.f, G) + 20.f), FVector(1900.f, 640.f, B.G(1900.f, 640.f, G) + 4.f), 2.5f, 0.f, DsRGB(0x7A, 0x5E, 0x40) * 0.5f, 4);    // the snapped harness
			for (int32 t = 0; t < 5; ++t) DsDrift(B.K, DsSandFill(0.85f), FVector(500.f, 160.f, 40.f), FVector(2200.f + t * 200.f, 700.f + t * 50.f, B.G(2200.f + t * 200.f, 700.f + t * 50.f, G) - 25.f), FRotator(0.f, 16.f, 0.f));
			B.K.Rod(DsTimber(0.8f), FVector(-300.f, 100.f, G), FVector(-260.f, 110.f, G + 110.f), 4.f);
			B.K.Add(DsBronzeDull(), FVector(30.f, 4.f, 40.f), FVector(-302.f, 98.f, G + 4.f));                            // a salt saw
			return true;
		}
		if (K == TEXT("signal_fire"))
		{
			// S3: a driftwood beacon pyre, never lit, a Saltkin shell-chime tied on top (contact with the other side long ago).
			for (int32 l = 0; l < 16; ++l) { const float A = l * 22.5f * PI / 180.f; B.Limb(FVector(FMath::Cos(A) * 220.f, FMath::Sin(A) * 220.f, G - 10.f), FVector(FMath::Cos(A) * 30.f, FMath::Sin(A) * 30.f, G + 420.f), 12.f, 8.f, DsDriftC() * (0.9f + 0.2f * B.Rand(l)), 6); }
			for (int32 s = 0; s < 8; ++s) { B.K.Rod(DsRope(), FVector(0, 0, G + 440.f), FVector(FMath::Cos(s * 0.8f) * 30.f, FMath::Sin(s * 0.8f) * 30.f, G + 380.f), 1.f); B.K.Add(DsBone(1.05f), FVector(10.f, 8.f, 4.f), FVector(FMath::Cos(s * 0.8f) * 30.f, FMath::Sin(s * 0.8f) * 30.f, G + 375.f), FRotator(70.f, s * 45.f, 0.f), EWRLookMesh::Cone); }
			B.Box(FVector(0, 0, G + 200.f), FVector(150.f, 150.f, 200.f));
			return true;
		}
		if (K == TEXT("brine_pit"))
		{
			// S4: a Dromad skeleton half out of a brine crust, its pack still on, salt crystals grown over the copper cargo.
			DsDromadBones(B, FVector(0, 0, G), C.A->GetActorRotation().Yaw * 0.f, true, 9, 70.f);
			// (look round 7: the crust a white disc on the slope) the brine's crust the ground's own, grey-white and a little
			// wet, ragged at its edge
			DsGroundPatch(C, FVector::ZeroVector, 260.f, 400.f, FColor(208, 204, 194), 0.4f, { 0.f, 0.f, 0.f, 0.f, 0.1f, 0.9f }, 41);
			for (int32 x = 0; x < 12; ++x) B.K.Add(DsSalt(), FVector(14.f, 14.f, 20.f), FVector((B.Rand(x) - 0.5f) * 140.f, (B.Rand(x + 5) - 0.5f) * 120.f, G + 90.f), FRotator(30.f * x, 20.f * x, 0.f));
			return true;
		}
		if (K == TEXT("caravan_oasis"))
		{
			// S5 (KEPT farm set-piece): date palms round a stone well; a broken salt caravan beside it, its guards' spears
			// still stuck in the sand pointing outward.
			for (int32 s = 0; s < 14; ++s) { const FRotator R(0.f, s * 360.f / 14.f, 0.f); B.K.Add(DsSandstone(0.9f), FVector(60.f, 70.f, 70.f), R.RotateVector(FVector(130.f, 0, G + 30.f)), R); B.Box(R.RotateVector(FVector(130.f, 0, G + 30.f)), FVector(30.f, 35.f, 35.f), R); }
			B.K.Add(FSurf::Glaze(DsRGB(0x10, 0x20, 0x22) * 0.5f, 0.02f), FVector(220.f, 220.f, 4.f), FVector(0, 0, G - 120.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			for (int32 sd = -1; sd <= 1; sd += 2) B.K.Rod(DsTimber(0.75f), FVector(0, sd * 140.f, G), FVector(0, sd * 140.f, G + 260.f), 8.f);
			B.K.Rod(DsTimber(0.75f), FVector(0, -150.f, G + 250.f), FVector(0, 150.f, G + 250.f), 8.f);
			B.Line(FVector(0, 0, G + 250.f), FVector(0, 0, G + 60.f), 2.f, 0.f, DsRGB(0x9C, 0x84, 0x60) * 0.45f, 3);
			for (int32 p = 0; p < 7; ++p) { const FVector P = FRotator(0.f, p * 51.f + 20.f, 0.f).RotateVector(FVector(700.f + 300.f * B.Rand(p), 0, 0)); DsPalm(B, FVector(P.X, P.Y, B.G(P.X, P.Y, G)), p * 40.f, 0.8f + 0.3f * B.Rand(p + 3), p + 61, p % 2 == 0); }
			DsCaravan(B, FVector(1000.f, -400.f, B.G(1000.f, -400.f, G)), 30.f, 0, 21);
			for (int32 sp = 0; sp < 5; ++sp) { const FVector P = FVector(1000.f, -400.f, 0.f) + FRotator(0.f, sp * 72.f, 0.f).RotateVector(FVector(420.f, 0, 0)); const float Gz = B.G(P.X, P.Y, G); B.K.Rod(DsTimber(0.7f), FVector(P.X, P.Y, Gz - 30.f), FVector(P.X, P.Y, Gz) + FRotator(-50.f, sp * 72.f, 0.f).Vector() * 220.f, 4.f); B.K.Spike(DsBronzeDull(), FVector(P.X, P.Y, Gz) + FRotator(-50.f, sp * 72.f, 0.f).Vector() * 220.f, FRotator(-50.f, sp * 72.f, 0.f).Vector(), 6.f, 30.f); }
			return true;
		}
		if (K == TEXT("shell_shrine"))
		{
			// S6: a ring of shells and a carved driftwood sun round a cold fire: someone tried to pray to what they found here.
			for (int32 s = 0; s < 30; ++s) { const FRotator R(0.f, s * 12.f, 0.f); B.K.Add(DsBone(1.05f), FVector(14.f, 10.f, 6.f), R.RotateVector(FVector(260.f, 0, G + 3.f)), R + FRotator(70.f, 0.f, 0.f), EWRLookMesh::Cone); }
			for (int32 s = 0; s < 8; ++s) B.K.Add(DsSandstone(0.5f), FVector(30.f, 24.f, 16.f), FRotator(0.f, s * 45.f, 0.f).RotateVector(FVector(70.f, 0, G + 6.f)));
			B.K.Add(FSurf::Stone(DsRGB(0x2A, 0x24, 0x20) * 0.6f, 0.95f), FVector(110.f, 110.f, 4.f), FVector(0, 0, G + 2.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			B.K.Rod(DsSunBleach(0.8f), FVector(-300.f, 0, G - 20.f), FVector(-300.f, 0, G + 200.f), 8.f);
			B.K.Disc(DsSunBleach(0.95f), FVector(-300.f, 0, G + 210.f), FVector(1, 0, 0), 90.f, 8.f);
			for (int32 r = 0; r < 10; ++r) B.K.Add(DsSunBleach(0.9f), FVector(6.f, 10.f, 40.f), FVector(-300.f, 0, G + 210.f) + FRotator(0.f, 0.f, r * 36.f).RotateVector(FVector(0, 0, 66.f)), FRotator(0.f, 0.f, r * 36.f));
			return true;
		}
		// ---------------------------------------------------------------- D2 the Erg
		if (K == TEXT("ship_in_dune"))
		{
			// S7: an ancient sea-going hull with oar ports, a Sunwatch sun disc nailed over its sea-god figurehead (the sea
			// people's ship, taken by the sun people).
			DsHull(B, FVector(0, 0, G), FRotator(-6.f, 0.f, 12.f), 2600.f, 520.f, 300.f, 2, 220.f, 0.2f, 117);
			B.K.Disc(DsBronze(), FVector(1340.f, 0, G + 130.f), FVector(1, 0, 0.2f).GetSafeNormal(), 110.f, 8.f);
			DsDrift(B.K, DsSandFill(0.95f), FVector(2000.f, 900.f, 260.f), FVector(-400.f, 500.f, G - 60.f), FRotator(0.f, 10.f, 0.f));
			return true;
		}
		if (K == TEXT("jackal_tomb"))
		{
			// S8: a tiny rock-cut tomb whose door has been dug out from inside the dune (the spoil fans outward); Duskjackal
			// pups' prints and gilt dust on the floor of the burial niche.
			B.Rock(4, FVector(700.f, 600.f, 400.f), FVector(-200.f, 0, G - 60.f), FRotator(0.f, 0.f, 0.f), DsRockTint() * 0.85f, true, 80.f);
			B.K.Add(DsSandstone(1.f), FVector(80.f, 200.f, 40.f), FVector(180.f, 0, G + 230.f));
			for (int32 sd = -1; sd <= 1; sd += 2) B.K.Add(DsSandstone(0.95f), FVector(70.f, 50.f, 220.f), FVector(180.f, sd * 80.f, G + 110.f));
			B.K.Add(FSurf::Stone(DsRGB(0x10, 0x0C, 0x0A), 0.95f), FVector(10.f, 110.f, 200.f), FVector(170.f, 0, G + 100.f));
			DsDrift(B.K, DsSandFill(1.f), FVector(500.f, 300.f, 50.f), FVector(500.f, 0, G - 10.f), FRotator::ZeroRotator);
			B.K.Add(DsGold(), FVector(120.f, 80.f, 2.f), FVector(100.f, 0, G + 2.f));
			return true;
		}
		if (K == TEXT("swallowed_caravan"))
		{
			// S9: eight Dromads and their loads in a perfect line, each sunk to the neck; the last one gone, a 6 m trough where
			// Ssarrok pulled it under.
			for (int32 d = 0; d < 8; ++d) { const FVector P(d * 380.f, 0, 0); DsSunkDromad(B, FVector(P.X, P.Y, B.G(P.X, P.Y, G) - 60.f), 0.f, d); }
			for (int32 t = 0; t < 6; ++t) DsDrift(B.K, DsSandFill(0.75f), FVector(140.f, 600.f, 30.f), FVector(8.f * 380.f + 200.f, -200.f + t * 80.f, B.G(8.f * 380.f + 200.f, 0.f, G) - 60.f), FRotator(0.f, 5.f, 0.f));
			B.Line(FVector(7.f * 380.f, 0, G + 40.f), FVector(8.f * 380.f + 150.f, 0, B.G(8.f * 380.f + 150.f, 0.f, G) - 30.f), 2.f, 20.f, DsRGB(0x7A, 0x5E, 0x40) * 0.5f, 6);    // its lead rope, into the sand
			return true;
		}
		if (K == TEXT("navigators_stones"))
		{
			// S10: three ventifacts with sun lines cut into them; a Sunwatch lens holder on top, empty (the lens recipe).
			for (int32 s = 0; s < 3; ++s)
			{
				const FVector P = FRotator(0.f, s * 120.f, 0.f).RotateVector(FVector(260.f, 0, 0));
				B.Rock(s + 1, FVector(240.f, 160.f, 260.f), FVector(P.X, P.Y, B.G(P.X, P.Y, G)), FRotator(0.f, s * 120.f + 90.f, 0.f), DsRockTint() * 0.85f, true, 30.f);
				for (int32 l = 0; l < 3; ++l) B.K.Add(DsVarnish(), FVector(4.f, 120.f, 4.f), FVector(P.X, P.Y, B.G(P.X, P.Y, G) + 120.f + l * 30.f) + FRotator(0.f, s * 120.f, 0.f).Vector() * 70.f, FRotator(0.f, s * 120.f + 90.f, l * 12.f - 12.f));
			}
			B.K.Add(DsSandstone(0.95f), FVector(80.f, 80.f, 260.f), FVector(0, 0, G + 130.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			B.K.Ring(DsBronze(), FVector(0, 0, G + 280.f), 34.f, 8.f, 10.f, 14);
			B.Box(FVector(0, 0, G + 130.f), FVector(40.f, 40.f, 130.f));
			return true;
		}
		if (K == TEXT("stelae_avenue"))
		{
			// S11: gnomon stelae marching into a dune and out the other side 200 m later (the dune walked over the road).
			for (int32 s = 0; s < 6; ++s) { const FVector P(-2600.f + s * 300.f, 0, 0); DsStela(B, FVector(P.X, P.Y, B.G(P.X, P.Y, G) - s * 40.f), 90.f, 2.f * s, s % 2); }
			for (int32 s = 0; s < 5; ++s) { const FVector P(2000.f + s * 300.f, 0, 0); DsStela(B, FVector(P.X, P.Y, B.G(P.X, P.Y, G) - (4 - s) * 40.f), 90.f, 2.f * (4 - s), s % 2); }
			return true;
		}
		if (K == TEXT("kite_feast"))
		{
			// S12: a fresh Dunejaw carcass on a dune crest (a living set-piece: the kites are the creatures' own, and the
			// carcass a different one each time it respawns: WRDesertLife).
			B.K.Add(DsHide(0.75f), FVector(500.f, 140.f, 90.f), FVector(0, 0, G + 40.f), FRotator(0.f, 30.f, 8.f));
			B.Limb(FVector(250.f, 120.f, G + 50.f), FVector(500.f, 200.f, G + 20.f), 30.f, 8.f, DsRGB(0x8A, 0x6A, 0x48) * 0.5f, 7);
			for (int32 r = 0; r < 8; ++r) { TArray<FVector> Arc; for (int32 k = 0; k <= 4; ++k) { const float A = k / 4.f * 1.6f; Arc.Add(FVector(-150.f + r * 40.f, FMath::Sin(A) * 70.f, G + 40.f + FMath::Cos(A) * 60.f)); } B.M.Tube(Arc, 3.f, 4, DsRGB(0xC8, 0x40, 0x30) * 0.5f, 0.5f); }
			B.K.Add(FSurf::Glaze(DsRGB(0x5A, 0x10, 0x0C) * 0.5f, 0.4f), FVector(400.f, 300.f, 2.f), FVector(0, 0, G + 1.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			return true;
		}
		if (K == TEXT("lost_expedition"))
		{
			// S13: newcomer tents half under sand, a shovel stuck in a dug pit that exposed a carved lintel (the Hourhold's
			// Dig, H-E3: its own way), notes in a lore item (the spot).
			for (int32 t = 0; t < 3; ++t) DsTent(B, FVector(-800.f + t * 500.f, 600.f + t * 120.f, B.G(-800.f + t * 500.f, 600.f + t * 120.f, G)), t * 30.f, 90.f + 40.f * t, t);
			for (int32 c = 0; c < 3; ++c) DsCask(B, FVector(500.f + c * 80.f, 700.f, B.G(500.f + c * 80.f, 700.f, G)), c * 50.f, c == 0);
			B.K.Add(DsSunBleach(0.75f), FVector(160.f, 100.f, 80.f), FVector(600.f, 400.f, B.G(600.f, 400.f, G) + 30.f));     // a field desk
			return true;
		}
		if (K == TEXT("booming_slope"))
		{
			// S14: handprints in the crest's crust, and a slide track down the slipface: someone slid and kept sliding. The
			// boom is loudest here (the hazard's).
			for (int32 h = 0; h < 6; ++h) B.K.Add(FSurf::Stone(DsRGB(0xB0, 0x80, 0x48) * 0.5f, 0.95f), FVector(20.f, 14.f, 2.f), FVector(h * 30.f, (h % 2) * 20.f, B.G(h * 30.f, (h % 2) * 20.f, G) + 1.f), FRotator(0.f, h * 10.f, 0.f));
			for (int32 s = 0; s < 14; ++s) B.K.Add(DsSandFill(0.8f), FVector(160.f, 60.f, 6.f), FVector(-200.f - s * 150.f, 40.f, B.G(-200.f - s * 150.f, 40.f, G) + 1.f), FRotator(0.f, 180.f, 0.f));
			B.Loop(TEXT("desert.crest_stream"), FVector(0, 0, G + 50.f));
			return true;
		}
		// ---------------------------------------------------------------- D3 Oasis Reach and the White Pan
		if (K == TEXT("waystation"))
		{
			// S15: a roofed Sunwatch rest house with stone benches facing east, a water channel still trickling through it.
			const FVector C0(-400.f, -300.f, G - 20.f), C1(400.f, -300.f, G - 20.f), C2(400.f, 300.f, G - 20.f), C3(-400.f, 300.f, G - 20.f);
			DsCoursedWall(B, C0, C1, 300.f, 60.f, DsSandstone(0.9f));
			DsCoursedWall(B, C3, C2, 300.f, 60.f, DsSandstone(0.9f));
			DsCoursedWall(B, C0, C3, 300.f, 60.f, DsSandstone(0.9f));
			for (int32 c = 0; c < 3; ++c) B.K.Add(DsSandstone(1.f), FVector(60.f, 60.f, 300.f), FVector(400.f, -300.f + c * 300.f, G + 130.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			B.K.Add(DsSandstone(0.85f), FVector(900.f, 700.f, 40.f), FVector(0, 0, G + 300.f));
			B.Box(FVector(0, 0, G + 300.f), FVector(450.f, 350.f, 20.f));
			for (int32 b = 0; b < 3; ++b) { B.K.Add(DsSandstone(0.95f), FVector(60.f, 300.f, 50.f), FVector(-200.f + b * 150.f, 0, G + 25.f)); B.Box(FVector(-200.f + b * 150.f, 0, G + 25.f), FVector(30.f, 150.f, 25.f)); }
			B.K.Add(DsSandstone(0.7f), FVector(1600.f, 40.f, 20.f), FVector(0, 250.f, G + 4.f));
			B.K.Add(DsWater(), FVector(1600.f, 24.f, 4.f), FVector(0, 250.f, G + 14.f));
			B.K.Add(DsBronze(), FVector(20.f, 20.f, 30.f), FVector(-360.f, 0, G + 200.f));
			B.N.Add(DsSunstone(3.f), FVector(12.f, 12.f, 16.f), FVector(-360.f, 0, G + 222.f));
			B.Lamp(FVector(-330.f, 0, G + 220.f), DsRGB(0xF2, 0xA2, 0x3A), 900.f, 900.f);
			return true;
		}
		if (K == TEXT("qanat_line"))
		{
			// S16: nine shaft mouths every 30 m along the hidden water's line, each in its ring of spoil with a stone lip;
			// shaft 6 open into the flooded tunnel (C2: the cave's own mouth).
			for (int32 s = 0; s < 9; ++s)
			{
				if (s == 0) continue;                                           // the first is the cave's (C2) at the site's origin
				const FVector P(s * 3000.f, 0, 0);
				const float Gz = B.G(P.X, P.Y, G);
				B.K.Ring(DsPaleSand(0.85f), FVector(P.X, P.Y, Gz - 30.f), 300.f, 160.f, 100.f, 14);
				for (int32 l = 0; l < 10; ++l) { const FRotator R(0.f, l * 36.f, 0.f); B.K.Add(DsSandstone(0.85f), FVector(50.f, 60.f, 30.f), FVector(P.X, P.Y, Gz + 30.f) + R.RotateVector(FVector(110.f, 0, 0)), R); }
				B.K.Add(FSurf::Stone(DsRGB(0x08, 0x06, 0x05), 0.95f), FVector(180.f, 180.f, 4.f), FVector(P.X, P.Y, Gz + 20.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
				B.Box(FVector(P.X, P.Y, Gz + 30.f), FVector(110.f, 110.f, 15.f));
			}
			return true;
		}
		if (K == TEXT("gardeners_row"))
		{
			// S17: a walled water garden whose channel is blocked by one fallen stone: everything below it dead (brown
			// stalks), everything above it green (the take: heave the stone).
			DsCoursedWall(B, FVector(-1200.f, -500.f, G - 20.f), FVector(1200.f, -500.f, G - 20.f), 120.f, 50.f, DsMudbrick(), 0.2f, 60.f, 22.f);
			DsCoursedWall(B, FVector(-1200.f, 500.f, G - 20.f), FVector(1200.f, 500.f, G - 20.f), 120.f, 50.f, DsMudbrick(), 0.3f, 60.f, 22.f);
			B.K.Add(DsSandstone(0.8f), FVector(2400.f, 40.f, 20.f), FVector(0, 0, G + 4.f));
			B.K.Add(DsWater(), FVector(1200.f, 24.f, 4.f), FVector(-600.f, 0, G + 14.f));
			B.K.Add(DsSandstone(0.95f), FVector(120.f, 100.f, 90.f), FVector(0, 20.f, G + 45.f), FRotator(8.f, 30.f, 12.f));
			B.Box(FVector(0, 20.f, G + 45.f), FVector(60.f, 50.f, 45.f));
			for (int32 p = 0; p < 16; ++p)
			{
				const bool bAlive = p < 8;
				const FVector P(-1100.f + p * 140.f, (p % 2 ? 1.f : -1.f) * 200.f, G);
				if (bAlive) DsPear(B, P, p * 30.f, 0.7f, p);
				else for (int32 s = 0; s < 5; ++s) B.Limb(P, P + FRotator(70.f + 10.f * s, s * 72.f, 0.f).Vector() * 70.f, 3.f, 1.f, DsRGB(0x7A, 0x5E, 0x3A) * 0.5f, 4);
			}
			return true;
		}
		if (K == TEXT("measuring_wall"))
		{
			// S18: a 40 m wall of carved marks (sun angles over years); its last third blank, the chisel still in the groove.
			DsCoursedWall(B, FVector(-2000.f, 0, G - 20.f), FVector(2000.f, 0, G - 20.f), 320.f, 80.f, DsSandstone(1.f));
			for (int32 m = 0; m < 160; ++m)
			{
				const float X = -1950.f + m * 16.f;
				if (X > 650.f) break;
				const float Hm = 60.f + 180.f * (0.5f + 0.5f * FMath::Sin(m * 0.24f));
				B.K.Add(DsSandstone(0.55f), FVector(4.f, 4.f, Hm), FVector(X, -42.f, G + 40.f + Hm * 0.5f));
			}
			B.K.Rod(DsBronzeDull(), FVector(670.f, -44.f, G + 160.f), FVector(690.f, -70.f, G + 170.f), 3.f);
			return true;
		}
		if (K == TEXT("pilgrims_ring"))
		{
			// S19: a circle of 30 kneeling stone figures facing Ahrumet; every head broken off and laid facing away.
			const FWRDesertData::FPlace* Gn = C.D.FindLandmark(TEXT("gnomon"));
			const FVector To = Gn ? C.L(Gn->At) : FVector(10000.f, 0, 0);
			const float Face = FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X));
			for (int32 p = 0; p < 30; ++p) { const FVector P = FRotator(0.f, p * 12.f, 0.f).RotateVector(FVector(900.f, 0, 0)); DsPilgrim(B, FVector(P.X, P.Y, B.G(P.X, P.Y, G)), Face, true, p); }
			return true;
		}
		if (K == TEXT("salt_cathedral"))
		{
			// S20: a salt dome eroded into arches on the Pan, cut with tool marks; a lens of salt crystal in its roof throws a
			// moving spot of sun.
			// (look round 6: six smooth tubes read as a grey inflatable) One hollow dome of rock salt worn open in six
			// arches (Tools/art/make_meshes.py salt_dome, SM_SaltDome_A), lumpy and pitted, in the rock material salt-white.
			UStaticMesh* Dome = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/Gen/SM_SaltDome_A.SM_SaltDome_A"));
			if (Dome)
			{
				UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(C.A);
				M->SetStaticMesh(Dome);
				M->SetupAttachment(C.A->GetRootComponent());
				M->SetRelativeLocation(FVector(0, 0, G));
				if (C.A->GetNetMode() != NM_DedicatedServer)
				{
					if (UMaterialInterface* Rk = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Rock.M_Rock")))
					{
						UMaterialInstanceDynamic* Mi = UMaterialInstanceDynamic::Create(Rk, C.A);
						// (look round 7: at 0.95, and 3.4, the rock texture under it drew the dome near black: M_Rock's texture
						// is ~0.03 of its tint; 20 sits it a little paler than the Pan; every slot of the mesh)
						Mi->SetVectorParameterValue(TEXT("Tint"), FLinearColor(0.95f, 0.92f, 0.86f) * 20.f);
						for (int32 m = 0; m < FMath::Max(1, M->GetNumMaterials()); ++m) M->SetMaterial(m, Mi);
					}
				}
				M->SetCollisionProfileName(TEXT("BlockAll"));
				M->SetCanEverAffectNavigation(false);
				M->RegisterComponent();
			}
			for (int32 a = 0; a < (Dome ? 0 : 6); ++a)
			{
				const FRotator R(0.f, a * 60.f, 0.f);
				TArray<FVector> Arch;
				for (int32 k = 0; k <= 8; ++k) { const float T = k / 8.f * PI; Arch.Add(R.RotateVector(FVector(FMath::Cos(T) * 700.f, 300.f, G + FMath::Sin(T) * 900.f))); }
				B.M.Tube(Arch, 120.f, 8, DsRGB(0xF2, 0xEF, 0xE6) * 0.72f, 0.55f);
				B.Box(R.RotateVector(FVector(700.f, 300.f, G + 300.f)), FVector(120.f, 120.f, 300.f), R);
				B.Box(R.RotateVector(FVector(-700.f, 300.f, G + 300.f)), FVector(120.f, 120.f, 300.f), R);
			}
			B.K.Add(FSurf::Glass(DsRGB(0xF4, 0xF0, 0xE8) * 0.7f, 0.4f), FVector(160.f, 160.f, 40.f), FVector(0, 0, G + 900.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			for (int32 t = 0; t < 20; ++t) B.K.Add(DsSalt(), FVector(4.f, 40.f, 4.f), FVector(600.f, (t - 10) * 30.f, G + 100.f + t * 15.f), FRotator(0.f, 60.f, 20.f));
			return true;
		}
		if (K == TEXT("avenue_of_hours"))
		{
			// S21: a 300 m processional road of 24 stelae to Ahrumet's plaza (12 a side), the run-back stone at its foot (a
			// spot of the server's).
			const FWRDesertData::FPlace* Gn = C.D.FindLandmark(TEXT("gnomon"));
			const FVector To = Gn ? C.L(Gn->At) : FVector(0, -30000.f, 0);
			const FVector Dir = To.GetSafeNormal2D(), Side(-Dir.Y, Dir.X, 0.f);
			const float L = FMath::Min(To.Size2D() - 7500.f, 30000.f);
			for (int32 s = 0; s < 12; ++s) for (int32 sd = -1; sd <= 1; sd += 2)
			{
				const FVector P = Dir * (s * L / 11.f) + Side * sd * 600.f;
				DsStela(B, FVector(P.X, P.Y, B.G(P.X, P.Y, G)), FMath::RadiansToDegrees(FMath::Atan2(Side.Y, Side.X)) + (sd > 0 ? 180.f : 0.f), 0.f, (s + (sd > 0)) % 4 == 3 ? 1 : 0, 420.f);
			}
			return true;
		}
		if (K == TEXT("sunken_greenhouse"))
		{
			// S22 (KEPT farm set-piece): a glass dome buried to its shoulders, dead off-biome plants inside, one living.
			for (int32 r = 0; r < 10; ++r)
			{
				const FRotator R(0.f, r * 18.f, 0.f);
				TArray<FVector> Rib;
				for (int32 k = 0; k <= 8; ++k) { const float T = k / 8.f * PI; Rib.Add(R.RotateVector(FVector(FMath::Cos(T) * 600.f, 0.f, G - 300.f + FMath::Sin(T) * 650.f))); }
				B.M.Tube(Rib, 5.f, 4, DsRGB(0x4A, 0x46, 0x40) * 0.55f, 0.5f);
			}
			// (look round 7: a pale drum, a white tub from any way) the dome's glass on its ribs, sand-scoured and dark
			B.K.Add(FSurf::Glass(DsRGB(0x58, 0x66, 0x60) * 0.3f, 0.f), FVector(1190.f, 1190.f, 1290.f), FVector(0, 0, G - 300.f), FRotator::ZeroRotator, EWRLookMesh::Sphere);
			for (int32 p = 0; p < 6; ++p) B.Limb(FVector(-300.f + p * 120.f, 0, G), FVector(-300.f + p * 120.f, 30.f, G + 120.f), 3.f, 1.f, DsRGB(0x6A, 0x50, 0x38) * 0.5f, 4);
			DsPear(B, FVector(300.f, 120.f, G), 0.f, 0.6f, 5);
			return true;
		}
		if (K == TEXT("cartographers_table"))
		{
			// S23: a stone table with the old coastline carved into it: the sea where the Pan is.
			B.K.Add(DsSandstone(1.f), FVector(400.f, 260.f, 30.f), FVector(0, 0, G + 100.f));
			for (int32 l = 0; l < 4; ++l) B.K.Add(DsSandstone(0.85f), FVector(40.f, 40.f, 100.f), FVector(l < 2 ? -170.f : 170.f, l % 2 ? 100.f : -100.f, G + 50.f));
			for (int32 c = 0; c < 12; ++c) B.K.Add(DsSandstone(0.55f), FVector(30.f, 4.f, 3.f), FVector(-160.f + c * 28.f, -20.f + 40.f * FMath::Sin(c * 0.7f), G + 116.f), FRotator(0.f, 40.f * FMath::Cos(c * 0.7f), 0.f));
			for (int32 w = 0; w < 4; ++w) B.K.Add(DsSandstone(0.65f), FVector(24.f, 3.f, 2.f), FVector(-120.f + w * 70.f, 60.f, G + 116.f), FRotator(0.f, 20.f, 0.f));
			B.Box(FVector(0, 0, G + 60.f), FVector(200.f, 130.f, 60.f));
			return true;
		}
		// ---------------------------------------------------------------- D4 the Red Canyons
		if (K == TEXT("nitre_canyon"))
		{
			// S24 (KEPT farm set-piece): white nitre crusts on the red walls, a scraper left in a crust, a bat roost above.
			// (look round 5: on a map file the walls aren't 5 m out where the Old Island's stood: the crusts hung in the air as
			// white slabs) Each crust on its wall where one rises within 12 m (where the ground first stands 1.5 m over the
			// floor, laid along the face's lean), else a crust lying on the ground.
			for (int32 n = 0; n < 14; ++n)
			{
				const float X = -700.f + n * 100.f, Sd = n % 2 ? 1.f : -1.f, Floor = B.G(X, 0.f, G);
				float A = -1.f;
				for (float D = 150.f; D <= 1200.f && A < 0.f; D += 50.f) if (B.G(X, Sd * D, G) > Floor + 150.f) A = D - 50.f;
				const FVector Size(200.f + 200.f * B.Rand(n), 10.f, 100.f + 120.f * B.Rand(n + 3));
				if (A < 0.f)
				{
					// (laid flat as single white sheets they read as paper on the ground: a scatter of small crusts, dull
					// and half sunk, where the nitre wept out of the ground)
					for (int32 c = 0; c < 5; ++c)
					{
						const float Y = Sd * (250.f + 350.f * B.Rand(n * 5 + c)), Xc = X + 160.f * (B.Rand(n * 7 + c) - 0.5f);
						B.K.Add(FSurf::Rock(DsRGB(0xD8, 0xD2, 0xC2) * 0.55f), FVector(40.f + 70.f * B.Rand(n + c * 3), 30.f + 50.f * B.Rand(n * 3 + c), 5.f), FVector(Xc, Y, B.G(Xc, Y, G) + 0.5f), FRotator(2.f * c, 360.f * B.Rand(n * 11 + c), 3.f));
					}
					continue;
				}
				const float Za = B.G(X, Sd * A, G), Zb = B.G(X, Sd * (A + 300.f), G), Lean = FMath::RadiansToDegrees(FMath::Atan2(300.f, FMath::Max(50.f, Zb - Za)));
				const float Up = 60.f + 200.f * B.Rand(n + 5);
				B.K.Add(DsSalt(), Size, FVector(X, Sd * (A + FMath::Min(300.f, 300.f * Up / FMath::Max(50.f, Zb - Za)) - 15.f), Za + Up), FRotator(0.f, 0.f, Sd * Lean));
			}
			B.K.Rod(DsTimber(0.75f), FVector(100.f, -480.f, G + 260.f), FVector(160.f, -440.f, G + 200.f), 4.f);
			B.K.Add(DsBronzeDull(), FVector(4.f, 30.f, 20.f), FVector(98.f, -486.f, G + 266.f));
			B.Loop(TEXT("desert.bats"), FVector(0, 0, G + 900.f));
			return true;
		}
		if (K == TEXT("hands_wall"))
		{
			// S25: hundreds of ochre hand stencils on the cliff; one newer set of small hands in blue (indigo), at child height
			// (Amastan's people's mark: quest 3's rubbing). (The rock behind the face is the ground's (round_ground.mjs
			// cliffBacks on a map file): its foot from the ground in front of it, 6 m out.)
			const float Gf = B.G(0.f, -600.f, 0.f);
			for (int32 h = 0; h < 120; ++h)
			{
				const FVector P(-900.f + (h % 30) * 62.f + 20.f * B.Rand(h), -60.f, Gf + 120.f + (h / 30) * 70.f + 30.f * B.Rand(h + 9));
				B.K.Disc(FSurf::Stone(DsRGB(0xB8, 0x5A, 0x2E) * 0.5f, 0.95f), P, FVector(0, -1, 0), 22.f, 1.f);
				for (int32 f = 0; f < 4; ++f) B.K.Add(FSurf::Stone(DsRGB(0xB8, 0x5A, 0x2E) * 0.5f, 0.95f), FVector(4.f, 1.f, 14.f), P + FVector(-9.f + f * 6.f, 0, 18.f), FRotator(0.f, 0.f, (f - 1.5f) * 8.f));
			}
			for (int32 h = 0; h < 2; ++h) { const FVector P(300.f + h * 40.f, -62.f, Gf + 90.f); B.K.Disc(FSurf::Stone(DsRGB(0x2A, 0x34, 0x6E) * 0.6f, 0.9f), P, FVector(0, -1, 0), 14.f, 1.f); for (int32 f = 0; f < 4; ++f) B.K.Add(FSurf::Stone(DsRGB(0x2A, 0x34, 0x6E) * 0.6f, 0.9f), FVector(3.f, 1.f, 9.f), P + FVector(-6.f + f * 4.f, 0, 12.f), FRotator(0.f, 0.f, (f - 1.5f) * 8.f)); }
			// (look round 5: 1 m thick and standing on the ground it read as a lone brick wall, the rock behind it apart; 3 m
			// thick, back into the rock, and 10 m into the ground, its top where it was)
			// (look round 7: a plain red box) the sandstone face (its front at the hands, 4-10 cm behind them, facing -Y)
			if (!DsCliffFace(C.A, FVector(3600.f, 360.f, 900.f), FVector(0.f, -52.f, Gf - 110.f), -90.f, DsRockTint() * 0.9f))
			{
				B.K.Add(DsRedRock(0.95f), FVector(2800.f, 300.f, 1800.f), FVector(-100.f, 100.f, Gf - 120.f));
				B.Box(FVector(-100.f, 100.f, Gf - 120.f), FVector(1400.f, 150.f, 900.f));
			}
			return true;
		}
		if (K == TEXT("copper_drift"))
		{
			// S26: a Sunwatch copper mine: green malachite banded walls, wooden ladders down a shaft, a cage of bones where a
			// Glasstail nest took the miners.
			// (look round 7: with no wall on the map the bands stood in the open as a green fence) the drift's face, a
			// sandstone outcrop, the malachite bands in it
			const float Gw = FMath::Min(B.G(-300.f, -300.f, G), B.G(-300.f, -150.f, G));
			const bool bFace = DsCliffFace(C.A, FVector(1100.f, 400.f, 800.f), FVector(-300.f, -330.f, Gw - 120.f), 90.f, DsRockTint() * 0.8f);
			for (int32 b = 0; b < 9; ++b) B.K.Add(FSurf::Rock(DsRGB(0x3A, 0x8A, 0x5A) * 0.45f, 0.7f), FVector(560.f + 120.f * B.Rand(b), bFace ? 6.f : 20.f, 14.f + 18.f * B.Rand(b + 9)), FVector(-300.f + 60.f * (B.Rand(b + 3) - 0.5f), bFace ? -327.f : -400.f, Gw + 60.f + b * 55.f), FRotator(0.f, 0.f, 2.f * (B.Rand(b + 5) - 0.5f)));
			for (int32 sd = -1; sd <= 1; sd += 2) B.K.Rod(DsTimber(0.7f), FVector(200.f, sd * 30.f, G - 200.f), FVector(200.f, sd * 30.f, G + 300.f), 6.f);
			for (int32 r = 0; r < 14; ++r) B.K.Rod(DsTimber(0.65f), FVector(200.f, -30.f, G - 180.f + r * 35.f), FVector(200.f, 30.f, G - 180.f + r * 35.f), 4.f);
			for (int32 c = 0; c < 8; ++c) B.K.Rod(DsBronzeDull(), FVector(-100.f + FMath::Cos(c * 0.785f) * 80.f, 300.f + FMath::Sin(c * 0.785f) * 80.f, G), FVector(-100.f + FMath::Cos(c * 0.785f) * 80.f, 300.f + FMath::Sin(c * 0.785f) * 80.f, G + 200.f), 3.f);
			for (int32 b = 0; b < 3; ++b) DsDromadBones(B, FVector(-100.f, 300.f, G), b * 120.f, false, b, 80.f);
			return true;
		}
		if (K == TEXT("flood_line"))
		{
			// S27: a slot canyon with a dead tree jammed 6 m up its walls and debris lodged at the same height: this shows how
			// high the flood comes.
			B.Limb(FVector(-400.f, -400.f, G + 600.f), FVector(400.f, 380.f, G + 620.f), 20.f, 10.f, DsDriftC(), 7);
			for (int32 r = 0; r < 5; ++r) B.Limb(FVector(-400.f, -400.f, G + 600.f), FVector(-400.f, -400.f, G + 600.f) + FRotator(r * 50.f - 100.f, -130.f + r * 20.f, 0.f).Vector() * 150.f, 8.f, 2.f, DsDriftC() * 0.9f, 5);
			for (int32 d = 0; d < 20; ++d) B.Limb(FVector(-600.f + d * 60.f, (d % 2 ? 1.f : -1.f) * 420.f, G + 600.f), FVector(-560.f + d * 60.f, (d % 2 ? 1.f : -1.f) * 400.f, G + 610.f + 20.f * B.Rand(d)), 4.f, 2.f, DsDriftC() * 0.85f, 4);
			B.SegBox(FVector(-400.f, -400.f, G + 600.f), FVector(400.f, 380.f, G + 620.f), 20.f, 20.f);
			return true;
		}
		if (K == TEXT("kite_cliffs"))
		{
			// S28: a cliff face of Carrion kite nests, bones dropped below in a fan (lammergeiers drop bones to break them).
			// (Its foot from the ground in front of it, 6 m out (its face, the nests', looks +Y): the rock behind is the
			// ground's on a map file.)
			const float Gf = B.G(0.f, 600.f, 0.f);
			// (look round 5: it hung over a hollow where the map's ground fell away under it; 15 m into the ground and 4 m
			// thick back into the rock behind, its face and top where they were)
			// (look round 7: a plain red box; then, its foot at the ground 6 m out, it stood over the slope falling away along
			// it as a block on a plinth) the sandstone face, its front where the box's was (facing +Y), its foot at the lowest
			// ground along its front, its top 6 m over the highest ground behind it (at least 14 m up)
			float Gmin = Gf, Gback = Gf;
			for (float X = -1600.f; X <= 1600.f; X += 400.f)
			{
				Gmin = FMath::Min(Gmin, FMath::Min(B.G(X, 0.f, Gf), B.G(X, 500.f, Gf)));
				Gback = FMath::Max(Gback, B.G(X, -900.f, Gf));
			}
			const float FaceH = FMath::Clamp(Gback + 600.f - Gmin, 1400.f, 3200.f);
			if (!DsCliffFace(C.A, FVector(3600.f, 480.f, FaceH + 150.f), FVector(0, -305.f, Gmin - 150.f), 90.f, DsRockTint() * 0.85f))
			{
				B.K.Add(DsRedRock(0.9f), FVector(2000.f, 400.f, 3900.f), FVector(0, -500.f, Gf + 350.f));
				B.Box(FVector(0, -500.f, Gf + 350.f), FVector(1000.f, 200.f, 1950.f));
			}
			// (look round 7: each nest's red stain under it, a 3 x 5 m panel, read as posters on a tower; pale streaks in
			// their place as windows) the nests on the face, the bones below say the rest
			for (int32 n = 0; n < 6; ++n)
			{
				const FVector P(-1000.f + n * 400.f + 120.f * B.Rand(n + 40), -300.f, Gmin + FaceH * (0.4f + 0.35f * B.Rand(n)));
				for (int32 s = 0; s < 8; ++s) B.Limb(P + FRotator(0.f, s * 45.f, 0.f).RotateVector(FVector(120.f, 0, 0)), P + FRotator(0.f, s * 45.f + 100.f, 0.f).RotateVector(FVector(130.f, 0, 10.f)), 5.f, 3.f, DsRGB(0x6A, 0x58, 0x44) * 0.5f, 4);
			}
			for (int32 b = 0; b < 40; ++b) { const float A = (-60.f + 120.f * B.Rand(b)) * PI / 180.f, D = 200.f + 800.f * B.Rand(b + 7); B.K.Add(DsBone(0.95f), FVector(60.f, 10.f, 8.f), FVector(FMath::Sin(A) * D, FMath::Cos(A) * D * 0.6f, B.G(FMath::Sin(A) * D, FMath::Cos(A) * D * 0.6f, Gf) + 4.f), FRotator(0.f, b * 37.f, 0.f)); }
			return true;
		}
		if (K == TEXT("lookout"))
		{
			// S29: a spire-top Sunwatch watchpost: a hoodoo with a stair, a small stone hut, and a bronze signal mirror on a
			// pivot pointing at Saltgate (it turns with the sun: the moving part).
			const float H = 1600.f;
			DsHoodoo(B, FVector(0, 0, G), H, 600.f, 12, false, false);   // (true round: its stair winds round it)
			B.Box(FVector(0, 0, G + H * 0.5f), FVector(450.f, 450.f, H * 0.5f));
			for (int32 s = 0; s < 50; ++s) { const float A = s * 14.f * PI / 180.f, Z = G + 40.f + s * (H - 80.f) / 50.f; const float R = 620.f - 180.f * (Z - G) / H + 40.f; const FVector P(FMath::Cos(A) * R, FMath::Sin(A) * R, Z); B.K.Add(DsRedRock(0.8f), FVector(100.f, 70.f, 24.f), P, FRotator(0.f, s * 14.f + 90.f, 0.f)); B.Box(P, FVector(50.f, 35.f, 12.f), FRotator(0.f, s * 14.f + 90.f, 0.f)); }
			B.K.Add(DsCaprock(), FVector(800.f, 800.f, 50.f), FVector(0, 0, G + H), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			B.Box(FVector(0, 0, G + H), FVector(400.f, 400.f, 25.f));
			DsCoursedWall(B, FVector(-250.f, -200.f, G + H + 20.f), FVector(-250.f, 200.f, G + H + 20.f), 180.f, 40.f, DsSandstone(0.9f), 0.2f, 60.f, 30.f);
			C.A->Signal = DsMirrorPart(B, FVector(150.f, 0, G + H + 20.f), 90.f, 70.f);
			return true;
		}
		// ---------------------------------------------------------------- D5 the Haboob Wall
		if (K == TEXT("last_caravan"))
		{
			// S30: a full caravan in the storm, sand-blasted to bare wood and metal, its beasts' bones roped in a ring round it.
			DsCaravan(B, FVector(0, 0, G), 0.f, 0, 3);
			DsCaravan(B, FVector(500.f, 400.f, B.G(500.f, 400.f, G)), 40.f, 0, 4);
			for (int32 d = 0; d < 7; ++d) { const FVector P = FRotator(0.f, d * 51.f, 0.f).RotateVector(FVector(900.f, 0, 0)); DsDromadBones(B, FVector(P.X, P.Y, B.G(P.X, P.Y, G)), d * 51.f + 90.f, d % 3 == 0, d, 40.f); }
			TArray<FVector> Ring;
			for (int32 d = 0; d <= 14; ++d) { const FVector P = FRotator(0.f, d * 25.7f, 0.f).RotateVector(FVector(820.f, 0, 0)); Ring.Add(FVector(P.X, P.Y, B.G(P.X, P.Y, G) + 60.f)); }
			for (int32 d = 0; d < 14; ++d) B.Line(Ring[d], Ring[d + 1], 2.f, 20.f, DsRGB(0x9C, 0x84, 0x60) * 0.4f, 4);
			return true;
		}
		if (K == TEXT("sieves"))
		{
			// S31: sinkholes with dunes pouring into the Fungal caverns' skylights (the KEPT border; the holes are the Fungal
			// land's): the sand's fall and the glow from below at night.
			for (int32 s = 0; s < 3; ++s) { const FVector P(-350.f + s * 380.f, 200.f * (s % 2), G - 400.f); B.Loop(TEXT("fungal.sandFall"), P, FRotator::ZeroRotator, 0.25f); }
			B.N.Add(FSurf::Lit(DsRGB(0x39, 0xE6, 0xC2) * 0.6f, 2.f), FVector(400.f, 400.f, 4.f), FVector(0, 100.f, G - 1200.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			return true;
		}
		if (K == TEXT("storm_tower"))
		{
			// S32: a Sunwatch tower whose top 8 m stick out of the sand; its windward windows packed solid with sand, the lee
			// ones open (the lens recipe lies inside on the lee side: the spot).
			for (int32 c = 0; c < 18; ++c) B.K.Add(DsSandstone(0.8f + 0.1f * B.Rand(c)), FVector(600.f, 600.f, 46.f), FVector(0, 0, G - 40.f + c * 48.f));
			for (int32 w = 0; w < 4; ++w)
			{
				const FRotator R(0.f, w * 90.f, 0.f);
				const bool bWindward = w == 0;                                  // east
				B.K.Add(bWindward ? DsSandFill(0.95f) : FSurf::Stone(DsRGB(0x10, 0x0C, 0x0A), 0.95f), FVector(10.f, 120.f, 180.f), R.RotateVector(FVector(302.f, 0, 0)) + FVector(0, 0, G + 500.f), R);
			}
			B.K.Add(DsSandstone(0.9f), FVector(680.f, 680.f, 40.f), FVector(0, 0, G + 840.f));
			DsDrift(B.K, DsSandFill(1.f), FVector(1600.f, 1200.f, 260.f), FVector(500.f, 0, G - 60.f), FRotator::ZeroRotator);
			B.Box(FVector(0, 0, G + 400.f), FVector(300.f, 300.f, 440.f));
			return true;
		}
		if (K == TEXT("glass_field"))
		{
			// S33: fulgurite tubes where the Wall's lightning hits the sand: branching glass roots sticking up (the sunglass
			// nodes stand among them).
			for (int32 f = 0; f < 40; ++f)
			{
				const float A = B.Rand(f) * 2.f * PI, D = 3400.f * FMath::Sqrt(B.Rand(f + 11));
				const FVector P(FMath::Cos(A) * D, FMath::Sin(A) * D, 0.f);
				const float Gz = B.G(P.X, P.Y, G);
				for (int32 b = 0; b < 3; ++b) B.K.Spike(b == 0 ? DsSunglass() : DsGlassBlack(), FVector(P.X, P.Y, Gz - 10.f), FVector(0.3f * (b - 1), 0.2f * (b % 2), 1.f).GetSafeNormal(), 10.f + 6.f * B.Rand(f + b), 60.f + 80.f * B.Rand(f * 3 + b));
			}
			return true;
		}
		if (K == TEXT("faceless_sentinels"))
		{
			// S34: two 8 m guardian statues sand-blasted smooth, no faces left.
			for (int32 s = -1; s <= 1; s += 2)
			{
				const FVector P(0, s * 600.f, 0.f);
				const float Gz = B.G(P.X, P.Y, G);
				B.K.Add(DsSandstone(0.8f), FVector(220.f, 220.f, 120.f), FVector(P.X, P.Y, Gz + 60.f));
				B.M.Lathe(FVector(P.X, P.Y, Gz + 120.f), FVector::UpVector, 680.f, { FVector(0.f, 90.f, 70.f), FVector(0.4f, 100.f, 70.f), FVector(0.75f, 110.f, 80.f), FVector(0.85f, 50.f, 50.f), FVector(1.f, 60.f, 60.f) }, 10, DsRGB(0xC8, 0xA0, 0x70) * 0.52f, 0.95f);
				B.Ball(FVector(P.X, P.Y, Gz + 830.f), 70.f, DsRGB(0xC8, 0xA0, 0x70) * 0.5f, 0.95f, 1.2f);
				B.Box(FVector(P.X, P.Y, Gz + 450.f), FVector(110.f, 90.f, 450.f));
			}
			return true;
		}
		if (K == TEXT("storm_wreck"))
		{
			// S35: a newcomer skiff dragged 1 km inland by storms, its sail wrapped round a stela.
			DsHull(B, FVector(0, 0, G), FRotator(0.f, 20.f, 40.f), 900.f, 260.f, 140.f, 0, 40.f, 0.3f, 35);
			DsStela(B, FVector(500.f, 300.f, B.G(500.f, 300.f, G)), 90.f, 6.f, 1, 380.f);
			for (int32 w = 0; w < 4; ++w) B.K.Add(DsLinen(0.6f + 0.1f * w), FVector(140.f, 60.f, 70.f), FVector(500.f, 300.f, B.G(500.f, 300.f, G) + 120.f + w * 60.f), FRotator(0.f, w * 70.f, 10.f), EWRLookMesh::Cylinder);
			return true;
		}
		return false;
	}

	bool Kit(FDsCtx& C)
	{
		FBuild& B = C.B;
		const FName K = C.A->Kind;
		const float G = B.G(0, 0, 0.f);
		const int32 V = C.A->Variant;
		const int32 Seed = C.A->Index * 7 + 3;
		const FWRDesertData::FPlace* P = C.D.Kit.IsValidIndex(C.A->Index) ? &C.D.Kit[C.A->Index] : nullptr;
		if (K == TEXT("wreck_fragment"))
		{
			// A wreck fragment: a newcomer's broken bow on the strand (0), an ancient hull's ribs in the Erg (1), a keel and a
			// few strakes in the storm (2).
			const bool bStrand = C.A->Zone == TEXT("D1");
			if (bStrand || V == 0) DsHull(B, FVector(0, 0, G), FRotator(-8.f, 0.f, 25.f), 1100.f + 300.f * B.Rand(Seed), 380.f, 200.f, 0, 120.f, 0.6f, Seed);
			else DsHull(B, FVector(0, 0, G), FRotator(-4.f, 0.f, 10.f), 1600.f, 420.f, 240.f, V == 1 ? 2 : 1, 220.f, 0.9f, Seed);
			return true;
		}
		if (K == TEXT("caravan")) { DsCaravan(B, FVector(0, 0, G), C.A->GetActorRotation().Yaw * 0.f, V, Seed); return true; }
		if (K == TEXT("stela"))
		{
			// A gnomon stela on an old road (world-map's Sunwatch waymark), facing along the road; the seven tilted ones lean
			// 4 degrees (the Long Noon's shadows).
			DsStela(B, FVector(0, 0, G), 90.f, P && P->bTilted ? 4.f : 0.f, V);
			return true;
		}
		if (K == TEXT("ruin")) { DsRuin(B, FVector(0, 0, G), 0.f, V % 3, Seed); return true; }
		if (K == TEXT("outcrop")) { DsOutcrop(B, FVector(0, 0, G), 0.f, P && !P->Ore.IsNone() ? P->Ore : FName(TEXT("sunstone")), Seed); return true; }
		if (K == TEXT("creature_set"))
		{
			// A creature set-piece: a kill (0), a burrow mound with a Scarab's sand ball (1), a nest of sticks (2), a herd's
			// water trough at a seep (3). The living creatures are the populations'.
			if (V == 0) { DsDromadBones(B, FVector(0, 0, G), 0.f, false, Seed, 20.f); B.K.Add(FSurf::Glaze(DsRGB(0x5A, 0x10, 0x0C) * 0.5f, 0.4f), FVector(300.f, 220.f, 2.f), FVector(0, 0, G + 1.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder); }
			else if (V == 1) { DsDrift(B.K, DsSandFill(0.9f), FVector(400.f, 400.f, 120.f), FVector(0, 0, G), FRotator::ZeroRotator); B.Ball(FVector(200.f, 0, G + 50.f), 50.f, DsRGB(0xB8, 0x8A, 0x50) * 0.5f, 0.95f); B.K.Add(FSurf::Stone(DsRGB(0x10, 0x0C, 0x0A), 0.95f), FVector(70.f, 70.f, 4.f), FVector(0, 0, G + 62.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder); }
			else if (V == 2) { for (int32 s = 0; s < 12; ++s) B.Limb(FRotator(0.f, s * 30.f, 0.f).RotateVector(FVector(120.f, 0, G + 10.f)), FRotator(0.f, s * 30.f + 110.f, 0.f).RotateVector(FVector(140.f, 0, G + 20.f)), 5.f, 3.f, DsRGB(0x6A, 0x58, 0x44) * 0.5f, 4); for (int32 e = 0; e < 3; ++e) B.Ball(FVector(e * 20.f - 20.f, 10.f, G + 20.f), 10.f, DsRGB(0xE8, 0xD8, 0xB0) * 0.6f, 0.5f, 1.2f); }
			else { DsSeep(B, FVector(0, 0, G), 0.f, 0, Seed); B.K.Add(DsSandstone(0.8f), FVector(400.f, 80.f, 60.f), FVector(400.f, 200.f, G + 30.f)); }
			return true;
		}
		if (K == TEXT("seep")) { DsSeep(B, FVector(0, 0, G), 0.f, V, Seed); return true; }
		if (K == TEXT("cave_mouth"))
		{
			// A slot's entrance in a red wall (no way through: a shallow overhang the wind cut, shade at noon, a cache of
			// someone's sheltering). (look round 6: on a map file its wall stands in the open, and as three boxes it read as
			// a brick kiosk) Two red boulders 8-9 m tall with an overhanging slab across their tops, the shade under it.
			const FLinearColor Red(0.62f, 0.3f, 0.2f);
			const bool bRock = DsRockMesh(C.A, Seed, FVector(470.f, 430.f, 900.f), FVector(-280.f, -300.f, G - 40.f), FRotator(0.f, 12.f, 2.f), Red) != nullptr;
			if (bRock)
			{
				DsRockMesh(C.A, Seed + 1, FVector(440.f, 420.f, 820.f), FVector(300.f, -320.f, G - 40.f), FRotator(0.f, -9.f, -2.f), Red);
				DsRockMesh(C.A, Seed + 2, FVector(980.f, 520.f, 230.f), FVector(0, -170.f, G + 640.f), FRotator(3.f, 4.f, 0.f), Red * 0.92f);
			}
			else
			{
				B.K.Add(DsRedRock(0.9f), FVector(800.f, 300.f, 900.f), FVector(0, -300.f, G + 400.f));
				B.K.Add(DsRedRock(0.7f), FVector(800.f, 500.f, 120.f), FVector(0, -100.f, G + 500.f));
				B.K.Add(DsVarnish(), FVector(600.f, 10.f, 500.f), FVector(0, -148.f, G + 600.f));
				B.Box(FVector(0, -300.f, G + 400.f), FVector(400.f, 150.f, 450.f));
				B.Box(FVector(0, -100.f, G + 500.f), FVector(400.f, 250.f, 60.f));
			}
			B.K.Add(FSurf::Stone(DsRGB(0x2A, 0x24, 0x20) * 0.6f, 0.95f), FVector(90.f, 90.f, 4.f), FVector(100.f, 0, G + 2.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			return true;
		}
		if (K == TEXT("bones"))
		{
			// Bones: a whale (0), a Dromad (1), a giant's (2: a ribcage 6 m tall).
			if (V == 0) DsWhale(B, FVector(0, 0, G), 200.f, 1800.f + 600.f * B.Rand(Seed), Seed, 0.6f);
			else if (V == 1) DsDromadBones(B, FVector(0, 0, G), 0.f, false, Seed, 30.f);
			else
			{
				// (the giant on its back, as the Volcanic's fallen smith: six ribs a side over a line of vertebrae)
				for (int32 r = 0; r < 8; ++r)
				{
					const FVector Vp(-490.f + r * 140.f, 14.f * FMath::Sin(r * 1.3f), 0.f);
					const float Gr = B.G(Vp.X, Vp.Y, G);
					B.Shape(TEXT("SM_GiantVertebra_A"), DsBone(0.95f), FVector(Vp.X, Vp.Y, Gr - 12.f), FRotator(0.f, 6.f * (B.Rand(Seed + r) - 0.5f), 7.f * (B.Rand(Seed + r + 9) - 0.5f)), FVector(0.72f, 0.6f, 0.6f));
					if (r > 5) continue;
					for (const float Sd : { -1.f, 1.f })
					{
						const bool bBroken = B.Rand(Seed * 3 + r * 2 + int32(Sd)) < 0.25f;
						const float Sr = 0.5f + 0.14f * FMath::Sin(PI * (r + 0.5f) / 6.f);
						B.Shape(bBroken ? TEXT("SM_GiantRib_B") : TEXT("SM_GiantRib_A"), DsBone(0.98f), FVector(Vp.X + 60.f, Vp.Y, Gr - 60.f), FRotator(0.f, 5.f * (B.Rand(Seed + r * 5) - 0.5f), 0.f), FVector(Sr, Sd * Sr, Sr));
						B.Box(FVector(Vp.X + 40.f, Vp.Y + Sd * 370.f * Sr / 0.6f, Gr + 150.f), FVector(26.f, 40.f, 170.f));
					}
				}
			}
			return true;
		}
		return false;
	}
}
