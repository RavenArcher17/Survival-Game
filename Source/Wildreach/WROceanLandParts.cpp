// The Ocean shore's land places' own pieces (WROceanLandParts.h). The made shapes are Tools/art/ocean_land_meshes.py's.
#include "WROceanLandParts.h"
#include "Wildreach.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace WROceanParts
{
	namespace
	{
		UStaticMesh* OlMesh(const TCHAR* Name)
		{
			static TMap<FString, TWeakObjectPtr<UStaticMesh>> Cache;
			static TSet<FString> Missing;
			if (const TWeakObjectPtr<UStaticMesh>* Found = Cache.Find(Name)) if (Found->IsValid()) return Found->Get();
			if (Missing.Contains(Name)) return nullptr;
			UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Art/Gen/%s.%s"), Name, Name));
			if (!M) { Missing.Add(Name); UE_LOG(LogWildreach, Warning, TEXT("OCEAN land: /Game/Art/Gen/%s is missing (Tools/art/ocean_land_meshes.py)"), Name); return nullptr; }
			Cache.Add(Name, M);
			return M;
		}
		float OlRand(int32 Seed, int32 Salt) { return FMath::Frac(FMath::Sin(float(Seed * 131 + Salt * 977) * 0.731f) * 43758.5453f); }

		/** The house meshes' openings (ocean_land_meshes.py HOUSES): which wall, its offset along it from its middle, width,
		 *  sill and head. Walls: 0 front (+X), 1 back (-X), 2 the -Y gable, 3 the +Y gable. */
		struct FOlOpening { int32 Wall; float Off, W, Z0, Z1; bool bDoor; };
		struct FOlHouseDef { const TCHAR* Mesh; float L, D, H, T, Pitch; TArray<FOlOpening> Open; bool bWhole; };
		const FOlHouseDef& HouseDef(EOlHouse K)
		{
			static TArray<FOlHouseDef> Defs;
			if (Defs.Num() == 0)
			{
				const auto Door = [](int32 W, float Off, float Wd, float H) { return FOlOpening{ W, Off, Wd, 0.f, H, true }; };
				const auto Win = [](int32 W, float Off) { return FOlOpening{ W, Off, 62.f, 88.f, 168.f, false }; };
				const auto Up = [](int32 W, float Off) { return FOlOpening{ W, Off, 58.f, 300.f, 380.f, false }; };
				Defs.Add({ TEXT("SM_OceanLandHouse_A"), 720.f, 520.f, 280.f, 55.f, 36.f, { Door(0, 0.f, 110.f, 210.f), Win(0, -200.f), Win(0, 200.f) }, true });
				Defs.Add({ TEXT("SM_OceanLandHouse_B"), 940.f, 560.f, 290.f, 55.f, 33.f, { Door(0, -150.f, 110.f, 210.f), Win(0, -380.f), Win(0, 90.f), Win(0, 300.f), Win(1, 150.f), FOlOpening{ 2, 0.f, 50.f, 320.f, 390.f, false } }, true });
				Defs.Add({ TEXT("SM_OceanLandHouse_C"), 520.f, 440.f, 250.f, 55.f, 38.f, { Door(0, 80.f, 100.f, 200.f), Win(0, -140.f), FOlOpening{ 3, 0.f, 50.f, 280.f, 350.f, false } }, true });
				Defs.Add({ TEXT("SM_OceanLandHouse_D"), 760.f, 580.f, 500.f, 55.f, 38.f, { Door(0, 0.f, 110.f, 210.f), Win(0, -230.f), Win(0, 230.f), Up(0, -230.f), Up(0, 0.f), Up(0, 230.f), FOlOpening{ 2, 0.f, 50.f, 530.f, 600.f, false } }, true });
				Defs.Add({ TEXT("SM_OceanLandRuin_A"), 720.f, 520.f, 280.f, 55.f, 36.f, { Door(0, 0.f, 110.f, 210.f) }, false });
				Defs.Add({ TEXT("SM_OceanLandRuin_B"), 600.f, 480.f, 260.f, 55.f, 36.f, { Door(0, 60.f, 100.f, 200.f) }, false });
				Defs.Add({ TEXT("SM_OceanLandFloor_A"), 720.f, 520.f, 90.f, 55.f, 36.f, {}, false });
				Defs.Add({ TEXT("SM_OceanLandFloor_B"), 600.f, 480.f, 90.f, 55.f, 36.f, {}, false });
				Defs.Add({ TEXT("SM_OceanLandFloor_C"), 880.f, 540.f, 90.f, 55.f, 36.f, {}, false });
				Defs.Add({ TEXT("SM_OceanLandHall_A"), 2400.f, 900.f, 330.f, 75.f, 42.f, { Door(3, 0.f, 200.f, 300.f) }, true });
			}
			return Defs[FMath::Clamp(int32(K), 0, Defs.Num() - 1)];
		}
		/** An opening's middle on its wall's outer face (house space), and the wall's outward normal and along-direction. */
		void OpeningFrame(const FOlHouseDef& D, const FOlOpening& O, FVector& Mid, FVector& Out, FVector& Along)
		{
			switch (O.Wall)
			{
			case 0: Mid = FVector(D.D * 0.5f, O.Off, 0.f); Out = FVector(1, 0, 0); Along = FVector(0, 1, 0); break;
			case 1: Mid = FVector(-D.D * 0.5f, -O.Off, 0.f); Out = FVector(-1, 0, 0); Along = FVector(0, -1, 0); break;
			case 2: Mid = FVector(O.Off, -D.L * 0.5f, 0.f); Out = FVector(0, -1, 0); Along = FVector(1, 0, 0); break;
			default: Mid = FVector(-O.Off, D.L * 0.5f, 0.f); Out = FVector(0, 1, 0); Along = FVector(-1, 0, 0); break;
			}
		}
	}

	bool OlGen(FOcCtx& C, const TCHAR* Name, const FVector& At, const FRotator& Rot, const FVector& Scale, bool bCollide, bool bShadow)
	{
		UStaticMesh* Mesh = OlMesh(Name);
		if (!Mesh) return false;
		if (C.B.bServer && !bCollide) return true;
		// (a static mesh part each, as OcGenRock: M_OceanRock drew the engine's grey on an instanced part, its colours lost)
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(C.A);
		Part->SetStaticMesh(Mesh);
		Part->SetupAttachment(C.A->GetRootComponent());
		Part->SetRelativeTransform(FTransform(Rot, At, Scale));
		static UMaterialInterface* Mat = [] { UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Gen/M_OceanRock.M_OceanRock")); return M ? M : LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_CaveRock.M_CaveRock")); }();
		if (!C.B.bServer && Mat) for (int32 m = 0; m < FMath::Max(1, Part->GetNumMaterials()); ++m) Part->SetMaterial(m, Mat);
		Part->SetCollisionProfileName(bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
		Part->SetCanEverAffectNavigation(false);
		Part->SetCastShadow(bShadow);
		Part->SetCullDistance(C.B.Cull);
		Part->SetCachedMaxDrawDistance(C.B.Cull);
		Part->RegisterComponent();
		return true;
	}

	bool OlGenKit(FOcCtx& C, const TCHAR* Name, const FVector& At, const FRotator& Rot, const FVector& Scale, const FSurf& S, bool bCollide)
	{
		return OcGen(C, Name, At, Rot, Scale, FLinearColor::White, bCollide, &S, true);
	}

	float OlFloor(FBuild& B, const FVector& Centre, float Yaw, float HalfX, float HalfY, float MaxDrop)
	{
		const FRotator R(0.f, Yaw, 0.f);
		float Hi = -1.0e9f, Lo = 1.0e9f;
		for (int32 i = 0; i < 9; ++i)
		{
			const FVector P = Centre + R.RotateVector(FVector(HalfX * ((i % 3) - 1), HalfY * ((i / 3) - 1), 0.f));
			const float G = B.G(P.X, P.Y, Centre.Z);
			Hi = FMath::Max(Hi, G);
			Lo = FMath::Min(Lo, G);
		}
		return FMath::Min(Hi, Lo + MaxDrop);
	}

	FVector OlHouseSize(EOlHouse Kind)
	{
		const FOlHouseDef& D = HouseDef(Kind);
		return FVector(D.D, D.L, D.H);
	}

	FSurf OlPaint(int32 Seed, float Fade)
	{
		// (the coast's door and shutter paints, sun-faded and salt-chalky: teal, ochre red, sea blue, sage, and bare wood)
		static const FLinearColor Pal[] = { OcSRGB(0x3E, 0x7C, 0x78), OcSRGB(0x9A, 0x4A, 0x32), OcSRGB(0x3C, 0x5C, 0x86), OcSRGB(0x7A, 0x8A, 0x62), OcSRGB(0x8A, 0x80, 0x70), OcSRGB(0x5A, 0x70, 0x84) };
		const FLinearColor Cc = Pal[FMath::Abs(Seed) % UE_ARRAY_COUNT(Pal)];
		const FLinearColor Chalk = OcSRGB(0xC8, 0xC2, 0xB4);
		return FSurf::Wood(FMath::Lerp(Cc, Chalk, 0.18f + 0.3f * Fade * OlRand(Seed, 3)) * 0.5f);
	}

	void OlJar(FBuild& B, const FVector& Base, float H, int32 Kind, const FLinearColor& Col, float Tilt, float Yaw)
	{
		const FVector Up = FRotator(-Tilt, Yaw, 0.f).RotateVector(FVector::UpVector);
		TArray<FVector> P;
		if (Kind == 0) P = { FVector(0.f, 0.06f, 0.06f), FVector(0.05f, 0.2f, 0.2f), FVector(0.35f, 0.3f, 0.3f), FVector(0.62f, 0.27f, 0.27f), FVector(0.8f, 0.12f, 0.12f), FVector(0.92f, 0.09f, 0.09f), FVector(0.96f, 0.13f, 0.13f), FVector(1.f, 0.1f, 0.1f) };
		else if (Kind == 1) P = { FVector(0.f, 0.22f, 0.22f), FVector(0.1f, 0.34f, 0.34f), FVector(0.55f, 0.4f, 0.4f), FVector(0.85f, 0.3f, 0.3f), FVector(0.92f, 0.24f, 0.24f), FVector(1.f, 0.27f, 0.27f) };
		else P = { FVector(0.f, 0.16f, 0.16f), FVector(0.35f, 0.3f, 0.3f), FVector(0.7f, 0.2f, 0.2f), FVector(0.85f, 0.14f, 0.14f), FVector(1.f, 0.18f, 0.18f) };
		for (FVector& V : P) { V.Y *= H; V.Z *= H; }
		B.M.Lathe(Base, Up, H, P, 12, Col, 0.85f);
	}

	void OlNetRack(FBuild& B, const FVector& Base, float Yaw, float Len, int32 Seed)
	{
		const FRotator R(0.f, Yaw, 0.f);
		const FLinearColor Post = OcSRGB(0xA8, 0xA3, 0x9A) * 0.78f, Net = OcSRGB(0x4A, 0x46, 0x36) * 0.6f, NetB = OcSRGB(0x6E, 0x5E, 0x3E) * 0.6f;
		const FVector P0 = Base + R.RotateVector(FVector(0, -Len * 0.5f, 0)), P1 = Base + R.RotateVector(FVector(0, Len * 0.5f, 0));
		B.Limb(P0 - FVector(0, 0, 30.f), P0 + FVector(0, 0, 205.f), 7.f, 5.f, Post, 6);
		B.Limb(P1 - FVector(0, 0, 30.f), P1 + FVector(0, 0, 200.f), 7.f, 5.f, Post, 6);
		B.Limb(P0 + FVector(0, 0, 195.f), P1 + FVector(0, 0, 192.f), 4.5f, 4.5f, Post, 6);
		// the nets hung over the rail in folds: each fold a slack bag of mesh hanging both sides, cork floats along its edge
		const int32 Folds = FMath::Max(2, int32(Len / 70.f));
		for (int32 f = 0; f < Folds; ++f)
		{
			const float T = (f + 0.5f) / Folds;
			const FVector Top = FMath::Lerp(P0, P1, T) + FVector(0, 0, 192.f);
			const float Drop = 110.f + 50.f * OlRand(Seed, f);
			for (int32 s = -1; s <= 1; s += 2)
			{
				const FVector Side = R.RotateVector(FVector(s * 10.f, 0, 0));
				B.Root({ Top + Side * 0.3f, Top + Side * 1.6f - FVector(0, 0, Drop * 0.4f), Top + Side * 1.2f + R.RotateVector(FVector(0, 8.f * s, 0)) - FVector(0, 0, Drop) }, 16.f, 9.f, (f + s) % 3 ? Net : NetB, 6);
				if (f % 2 == 0) for (int32 k = 0; k < 3; ++k) B.Ball(Top + Side * 1.3f - FVector(0, 0, Drop + 4.f) + R.RotateVector(FVector(0, (k - 1) * 14.f, 0)), 4.5f, OcSRGB(0xB8, 0x8A, 0x52) * 0.5f, 0.9f, 0.8f, 6, 4);
			}
		}
		// a heap of net on the ground at one end
		B.Ball(P1 + R.RotateVector(FVector(70.f, 40.f, 12.f)), 34.f, Net, 0.95f, 0.35f, 8, 5);
	}

	void OlDryRack(FBuild& B, const FVector& Base, float Yaw, float Len, int32 Kind, int32 Seed, float Tall)
	{
		const FRotator R(0.f, Yaw, 0.f);
		const FLinearColor Post = OcSRGB(0xA8, 0xA3, 0x9A) * 0.78f;
		const int32 Bays = FMath::Max(1, int32(Len / 220.f));
		for (int32 b = 0; b <= Bays; ++b)
		{
			const FVector P = Base + R.RotateVector(FVector(0, -Len * 0.5f + Len * b / Bays, 0));
			for (int32 s = -1; s <= 1; s += 2) B.Limb(P + R.RotateVector(FVector(s * 40.f * Tall, 0, -20.f)), P + R.RotateVector(FVector(s * 8.f, 0, 175.f * Tall)), 5.f * Tall, 4.f * Tall, Post, 6);
		}
		for (int32 rr = 0; rr < 2; ++rr)
		{
			const float Z = (170.f - rr * 45.f) * Tall, X = rr == 0 ? 0.f : 18.f * Tall;
			B.Limb(Base + R.RotateVector(FVector(X, -Len * 0.5f - 15.f, Z)), Base + R.RotateVector(FVector(X, Len * 0.5f + 15.f, Z)), 3.5f, 3.5f, Post, 6);
			const int32 N = int32(Len / (Kind == 0 ? 22.f : 30.f / FMath::Max(1.f, Tall)));
			for (int32 k = 0; k < N; ++k)
			{
				const FVector H = Base + R.RotateVector(FVector(X, -Len * 0.5f + (k + 0.5f) * Len / N, Z));
				if (Kind == 0)
				{
					// split fish hung by the tail: silver-grey, dried amber at the cut
					const float Fl = 34.f + 10.f * OlRand(Seed, k + rr * 50);
					B.K.Add(FSurf::Steel(OcSRGB(0x9A, 0x96, 0x88) * 0.5f, 0.6f), FVector(4.f, 12.f, Fl), H - FVector(0, 0, Fl * 0.5f + 4.f), R + FRotator(0.f, 0.f, 6.f * (OlRand(Seed, k) - 0.5f)), EWRLookMesh::Sphere);
					B.K.Add(FSurf::Cloth(OcSRGB(0xB0, 0x78, 0x40) * 0.5f), FVector(3.f, 8.f, Fl * 0.6f), H - FVector(0, 0, Fl * 0.5f + 4.f) + R.RotateVector(FVector(2.5f, 0, 0)), R, EWRLookMesh::Sphere);
				}
				else
				{
					// kelp blades draped over the bar, long and dark
					const FLinearColor Kc = FMath::Lerp(OcSRGB(0x4A, 0x3E, 0x18), OcSRGB(0x6E, 0x5C, 0x24), OlRand(Seed, k)) * 0.45f;
					for (int32 s = -1; s <= 1; s += 2)
					{
						const float Dr = (70.f + 70.f * OlRand(Seed, k * 3 + s + rr * 77)) * Tall;
						B.Root({ H, H + R.RotateVector(FVector(s * 9.f, 0, -Dr * 0.5f)), H + R.RotateVector(FVector(s * 6.f, 6.f * s, -Dr)) }, 5.f * FMath::Sqrt(Tall), 3.f, Kc, 4);
					}
				}
			}
		}
	}

	void OlChain(FOcCtx& C, const FVector& P0, const FVector& P1, float Link, float SagCm, const FSurf& S, bool bBrokenEnd, const FSurf* Break)
	{
		const float L = FVector::Dist(P0, P1);
		const float Pitch = Link * 0.72f;
		const int32 N = FMath::Max(2, FMath::RoundToInt(L / Pitch));
		for (int32 i = 0; i < N; ++i)
		{
			const float T0 = float(i) / N, T1 = float(i + 1) / N;
			const FVector A = Sag(P0, P1, T0, SagCm), Bp = Sag(P0, P1, T1, SagCm);
			const FVector D = (Bp - A).GetSafeNormal();
			const FVector Side = FVector::CrossProduct(D, FVector::UpVector).GetSafeNormal();
			const FVector Up = (i % 2) ? FVector::CrossProduct(Side, D) : Side;
			const FRotator R = FRotationMatrix::MakeFromXZ(D, Up).Rotator();
			const bool bLast = bBrokenEnd && i == N - 1;
			OlGenKit(C, bLast ? TEXT("SM_OceanLandLink_B") : TEXT("SM_OceanLandLink_A"), (A + Bp) * 0.5f, R, FVector(Link / 100.f), bLast && Break ? *Break : S, false);
		}
	}

	void OlCreel(FBuild& B, const FVector& Base, float Yaw)
	{
		const FLinearColor W = OcSRGB(0x8A, 0x6E, 0x48) * 0.45f;
		B.M.Lathe(Base, FVector::UpVector, 42.f, { FVector(0.f, 30.f, 24.f), FVector(0.5f, 31.f, 25.f), FVector(0.85f, 22.f, 18.f), FVector(1.f, 8.f, 7.f) }, 10, W, 0.95f);
		for (int32 h = 0; h < 3; ++h) B.K.Ring(FSurf::Wood(W * 0.8f), Base + FRotator(0.f, Yaw, 0.f).RotateVector(FVector(-14.f + h * 14.f, 0, 4.f)), 24.f, 3.f, 2.f, 6, 0.f, 180.f, 0.4f);
	}

	void OlCandle(FBuild& B, const FVector& Base, float H)
	{
		B.M.Lathe(Base, FVector::UpVector, H, { FVector(0.f, 3.4f, 3.4f), FVector(0.85f, 3.f, 3.f), FVector(1.f, 2.4f, 2.4f) }, 8, OcSRGB(0xE8, 0xDC, 0xB8) * 0.7f, 0.6f);
		B.N.Add(FSurf::Lit(OcSRGB(0xFF, 0xC0, 0x60), 8.f), FVector(1.6f, 1.6f, 4.f), Base + FVector(0, 0, H + 2.5f), FRotator::ZeroRotator, EWRLookMesh::Sphere);
	}

	void OlDryWall(FOcCtx& C, const FVector& A, const FVector& Bt, float Scale)
	{
		FBuild& B = C.B;
		const FVector D = Bt - A;
		const float L = D.Size2D();
		if (L < 50.f) return;
		const int32 N = FMath::Max(1, FMath::RoundToInt(L / 260.f));
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)) - 90.f;
		for (int32 i = 0; i < N; ++i)
		{
			const FVector P = A + D * ((i + 0.5f) / N);
			OlGen(C, TEXT("SM_OceanLandDryWall_A"), FVector(P.X, P.Y, B.G(P.X, P.Y, A.Z) - 6.f), FRotator(0.f, Yaw + (i % 2) * 180.f, 0.f), FVector(1.f, L / N / 500.f * 1.02f, Scale), true);
		}
	}

	void OlBoat(FBuild& B, const FVector& Base, const FRotator& Rot, float Length, float Planked, float Broken, int32 Seed, const FSurf& Plank, bool bCollide)
	{
		const float Beam = Length * 0.27f, Depth = Length * 0.11f;
		const FLinearColor Rib = OcSRGB(0x7E, 0x6A, 0x52) * 0.45f;
		const auto Half = [&](float S) { return Beam * 0.5f * FMath::Pow(FMath::Max(0.f, 1.f - S * S), 0.55f); };
		const auto Sheer = [&](float S) { return Depth * (1.f + 0.35f * S * S); };
		// a point on the hull: S along (-1 stern .. 1 bow), T round from the keel (0) to the gunwale (1), Side +-1
		const auto Hull = [&](float S, float T, float Sd)
		{
			const float Y = Half(S) * FMath::Pow(FMath::Sin(T * UE_HALF_PI), 0.75f);
			const float Z = Sheer(S) * (1.f - FMath::Cos(T * UE_HALF_PI)) * (0.7f + 0.3f * T);
			return Base + Rot.RotateVector(FVector(S * Length * 0.5f, Sd * Y, 10.f + Z));
		};
		// the keel, the stem and the sternpost rising in curves
		B.Limb(Hull(-1.f, 0.f, 1.f), Hull(1.f, 0.f, 1.f), 9.f, 9.f, Rib, 6);
		for (int32 e = -1; e <= 1; e += 2)
		{
			TArray<FVector> Post;
			for (int32 k = 0; k <= 4; ++k)
			{
				const float A = k / 4.f;
				Post.Add(Base + Rot.RotateVector(FVector(e * (Length * 0.5f + Length * 0.06f * FMath::Sin(A * UE_HALF_PI)), 0.f, 10.f + Sheer(1.f) * 1.12f * (1.f - FMath::Cos(A * UE_HALF_PI)) + 4.f * A)));
			}
			B.Root(Post, 9.f, 7.f, Rib, 6);
		}
		// the frames (ribs), each side a curve from the keel to the gunwale
		const int32 Frames = FMath::Max(6, int32(Length / 60.f));
		for (int32 f = 1; f < Frames; ++f)
		{
			const float S = -1.f + 2.f * f / Frames;
			for (int32 Sd = -1; Sd <= 1; Sd += 2)
			{
				if (Broken > 0.f && OlRand(Seed, f * 3 + Sd) < Broken * 0.35f) continue;
				TArray<FVector> Pts;
				const float Top = (Broken > 0.f && OlRand(Seed, f * 5 + Sd) < Broken * 0.4f) ? 0.55f + 0.3f * OlRand(Seed, f) : 1.05f;
				for (int32 k = 0; k <= 4; ++k) Pts.Add(Hull(S, Top * k / 4.f, float(Sd)));
				B.Root(Pts, 5.f, 4.f, Rib, 5);
			}
		}
		// the strakes: planks between frames, from the keel up as far as Planked
		const int32 Strakes = 6;
		for (int32 k = 0; k < Strakes; ++k)
		{
			const float T0 = (k + 0.1f) / Strakes, T1 = (k + 0.95f) / Strakes;
			if ((k + 0.5f) / Strakes > Planked) break;
			for (int32 Sd = -1; Sd <= 1; Sd += 2)
			{
				for (int32 f = 0; f < Frames; ++f)
				{
					if (OlRand(Seed, k * 97 + f * 7 + Sd) < Broken * (0.25f + 0.75f * float(f) / Frames)) continue;
					const float S0 = -0.98f + 1.96f * f / Frames, S1 = -0.98f + 1.96f * (f + 1) / Frames;
					const FVector A0 = Hull(S0, (T0 + T1) * 0.5f, Sd), A1 = Hull(S1, (T0 + T1) * 0.5f, Sd);
					const FVector Up0 = Hull((S0 + S1) * 0.5f, T1, Sd) - Hull((S0 + S1) * 0.5f, T0, Sd);
					const FVector Dir = (A1 - A0).GetSafeNormal();
					const FVector Nrm = FVector::CrossProduct(Dir, Up0.GetSafeNormal()).GetSafeNormal() * float(Sd);
					B.K.Add(Plank, FVector((A1 - A0).Size() + 4.f, 3.f, Up0.Size() + 1.f), (A0 + A1) * 0.5f + Nrm * 3.f, FRotationMatrix::MakeFromXY(Dir, Up0.GetSafeNormal()).Rotator());
				}
			}
		}
		if (Planked > 0.85f)
		{
			// the gunwales and thwarts of a finished boat
			for (int32 Sd = -1; Sd <= 1; Sd += 2) for (int32 f = 0; f < Frames; ++f)
			{
				if (OlRand(Seed, f * 13 + Sd) < Broken * 0.6f) continue;
				const float S0 = -0.98f + 1.96f * f / Frames, S1 = -0.98f + 1.96f * (f + 1) / Frames;
				B.K.Rod(OcTimber(0.6f), Hull(S0, 1.f, Sd) + FVector(0, 0, 3.f), Hull(S1, 1.f, Sd) + FVector(0, 0, 3.f), 7.f, true);
			}
			for (int32 t = 0; t < 3; ++t)
			{
				const float S = -0.4f + t * 0.4f;
				if (OlRand(Seed, 300 + t) < Broken * 0.5f) continue;
				B.K.Rod(OcTimber(0.65f), Hull(S, 0.85f, -1.f), Hull(S, 0.85f, 1.f), 6.f, true);
			}
		}
		if (bCollide) B.Box(Base + Rot.RotateVector(FVector(0, 0, Depth * 0.55f)), FVector(Length * 0.46f, Beam * 0.42f, Depth * 0.55f), Rot);
	}

	float OlHouse(FOcCtx& C, const FVector& At, float Yaw, EOlHouse Kind, int32 Seed, const FOlHouseOpts& O)
	{
		FBuild& B = C.B;
		const FOlHouseDef& D = HouseDef(Kind);
		const FRotator R(0.f, Yaw, 0.f);
		const bool bTerr = O.bTerrace && Kind != EOlHouse::Hall && D.bWhole;
		const float Floor = OlFloor(B, FVector(At.X, At.Y, 0.f) + R.RotateVector(FVector(bTerr ? 150.f : 0.f, 0, 0)), Yaw, D.D * 0.5f + (bTerr ? 150.f : 0.f), D.L * 0.5f, O.MaxDrop);
		const FVector Base(At.X, At.Y, Floor);
		const auto P = [&](const FVector& L) { return Base + R.RotateVector(L); };
		OlGen(C, D.Mesh, Base, R, FVector(1.f), true);
		const FSurf Paint = OlPaint(Seed, D.bWhole ? 1.f : 2.f), Paint2 = OlPaint(Seed + 3, 1.2f);
		const FSurf Wood = OcDrift(0.8f);
		// doors and shutters in the openings
		for (int32 i = 0; i < D.Open.Num() && D.bWhole; ++i)
		{
			const FOlOpening& Op = D.Open[i];
			FVector Mid, Out, Along;
			OpeningFrame(D, Op, Mid, Out, Along);
			if (Op.bDoor)
			{
				// the door: planks on two ledges, set back in its opening, now and then left ajar
				const float Ajar = O.bLived ? 0.f : (OlRand(Seed, i) < 0.45f ? 25.f + 50.f * OlRand(Seed, i + 7) : 0.f);
				const FVector Hinge = Mid - Out * (D.T - 14.f) - Along * (Op.W * 0.5f - 4.f);
				const FVector Leaf = FRotator(0.f, Ajar, 0.f).RotateVector(Along);   // (swung in)
				const FRotator Rl = R + FRotationMatrix::MakeFromXZ(Leaf, FVector::UpVector).Rotator();
				const int32 Planks = 4;
				for (int32 k = 0; k < Planks; ++k)
				{
					const float W = (Op.W - 8.f) / Planks;
					B.K.Add(Paint, FVector(W - 1.2f, 5.f, Op.Z1 - 6.f), P(Hinge + Leaf * (W * (k + 0.5f)) + FVector(0, 0, (Op.Z1 - 6.f) * 0.5f + 2.f)), Rl);
				}
				for (int32 l = 0; l < 2; ++l) B.K.Add(Wood, FVector(Op.W - 14.f, 4.f, 12.f), P(Hinge + Leaf * (Op.W * 0.5f - 4.f) - FRotator(0.f, Ajar, 0.f).RotateVector(Out) * 4.5f + FVector(0, 0, 45.f + l * 110.f)), Rl);
				continue;
			}
			// shutters: two leaves hinged at the window's sides, open back to the wall or closed; one gone now and then
			for (int32 s = -1; s <= 1; s += 2)
			{
				const float Rn = OlRand(Seed, i * 11 + s);
				if (!O.bLived && Rn < 0.2f) continue;
				const bool bShut = O.bLived ? Rn < 0.3f : Rn > 0.85f;
				const float Hw = Op.W * 0.5f;
				const FVector Hinge = Mid + Out * 3.f + Along * (s * (Hw + 2.f)) + FVector(0, 0, Op.Z0);
				const float Swing = bShut ? 0.f : (O.bLived ? 175.f : 120.f + 60.f * Rn);
				const FVector Leaf = FQuat(FVector::UpVector, FMath::DegreesToRadians(Swing * (s > 0 ? 1.f : -1.f))).RotateVector(-Along * float(s));
				const FRotator Rl = R + FRotationMatrix::MakeFromXZ(Leaf, FVector::UpVector).Rotator();
				const float Hh = Op.Z1 - Op.Z0 - 4.f;
				const FSurf Sh = (i + s) % 3 == 0 ? Paint2 : Paint;
				for (int32 k = 0; k < 2; ++k) B.K.Add(Sh, FVector(Hw * 0.5f - 1.f, 4.f, Hh), P(Hinge + Leaf * (Hw * (0.25f + 0.5f * k)) + FVector(0, 0, Hh * 0.5f + 2.f)), Rl);
				B.K.Add(Sh.Dim(0.8f), FVector(Hw - 4.f, 6.f, 8.f), P(Hinge + Leaf * (Hw * 0.5f) + FVector(0, 0, Hh * 0.62f)), Rl);
			}
		}
		if (D.bWhole && O.bSail)
		{
			// re-roofed with sailcloth: one pitch, or part of it, under a patched sail weighted with stones on ropes
			const float Tp = FMath::Tan(FMath::DegreesToRadians(D.Pitch));
			const int32 Sd = OlRand(Seed, 41) < 0.5f ? 1 : -1;
			const float Span = (D.D * 0.5f + 30.f) / FMath::Cos(FMath::DegreesToRadians(D.Pitch));
			const float Cover = 0.55f + 0.4f * OlRand(Seed, 43), Lc = D.L * (0.5f + 0.45f * OlRand(Seed, 44));
			const float Yc = (D.L - Lc) * 0.5f * (OlRand(Seed, 45) * 2.f - 1.f);
			const float Vc = Span * (1.f - Cover * 0.5f);
			const FVector Eave(Sd * (D.D * 0.5f + 30.f), 0.f, D.H + 8.f - 30.f * Tp);
			const FVector UpS(-Sd * FMath::Cos(FMath::DegreesToRadians(D.Pitch)), 0.f, FMath::Sin(FMath::DegreesToRadians(D.Pitch)));
			const FVector Nrm(Sd * FMath::Sin(FMath::DegreesToRadians(D.Pitch)), 0.f, FMath::Cos(FMath::DegreesToRadians(D.Pitch)));
			const FRotator Rs = (R.Quaternion() * FRotationMatrix::MakeFromXZ(UpS, Nrm).ToQuat()).Rotator();
			const FSurf Sail = FSurf::Cloth(FMath::Lerp(OcSRGB(0xD8, 0xCC, 0xAE), OcSRGB(0xB8, 0x9E, 0x78), OlRand(Seed, 46)) * 0.52f);
			B.K.Add(Sail, FVector(Span * Cover, Lc, 3.f), P(Eave + UpS * Vc + Nrm * 9.f + FVector(0, Yc, 0)), Rs);
			B.K.Add(FSurf::Cloth(OcSRGB(0x9A, 0x6A, 0x48) * 0.5f), FVector(Span * Cover * 0.35f, Lc * 0.3f, 3.f), P(Eave + UpS * (Vc + 30.f) + Nrm * 10.5f + FVector(0, Yc + Lc * 0.2f, 0)), Rs);   // a patch
			for (int32 r = 0; r < 3; ++r)
			{
				const float Y = Yc - Lc * 0.35f + r * Lc * 0.35f;
				const FVector Top = P(FVector(0, Y, D.H + 8.f + D.D * 0.5f * Tp + 14.f)), Low = P(Eave + Nrm * 9.f + FVector(0, Y, -10.f));
				B.Line(Top, Low, 1.2f, 4.f, OcSRGB(0x8C, 0x7A, 0x5A) * 0.45f, 6);
				B.Ball(Low - FVector(0, 0, 40.f), 12.f, OcSRGB(0x6A, 0x66, 0x5E) * 0.5f, 0.9f, 0.8f, 7, 4);
				B.Line(Low, Low - FVector(0, 0, 30.f), 1.f, 0.f, OcSRGB(0x8C, 0x7A, 0x5A) * 0.45f, 2);
			}
		}
		if (O.bLived && D.bWhole && Kind != EOlHouse::Hall && OlRand(Seed, 51) < 0.6f)
		{
			const float Ys = (Kind == EOlHouse::B || Kind == EOlHouse::D) ? 1.f : -1.f;
			B.Loop(TEXT("forest.chimney"), P(FVector(0, Ys * (D.L * 0.5f - 30.f), D.H + D.D * 0.5f * FMath::Tan(FMath::DegreesToRadians(D.Pitch)) + 130.f)), FRotator::ZeroRotator, 0.7f);
		}
		if (bTerr)
		{
			OlGen(C, TEXT("SM_OceanLandTerrace_A"), P(FVector(D.D * 0.5f + 150.f, 0, 0)), R, FVector(1.f, FMath::Min(1.f, (D.L + 40.f) / 600.f), 1.f), true);
		}
		if (O.bYard && Kind != EOlHouse::Hall)
		{
			// a yard behind: dry-stone walls from the back corners out and across
			const float Yd = 360.f + 160.f * OlRand(Seed, 61);
			const float Wy = D.L * 0.5f + 40.f * OlRand(Seed, 62);
			const FVector C0 = P(FVector(-D.D * 0.5f, -Wy, 0)), C1 = P(FVector(-D.D * 0.5f - Yd, -Wy, 0)), C2 = P(FVector(-D.D * 0.5f - Yd, Wy, 0)), C3 = P(FVector(-D.D * 0.5f, Wy, 0));
			OlDryWall(C, C0, C1);
			// (a gap in the back wall: the yard's gate)
			const FVector G0 = FMath::Lerp(C1, C2, 0.62f), G1 = FMath::Lerp(C1, C2, 0.78f);
			OlDryWall(C, C1, G0);
			OlDryWall(C, G1, C2);
			if (D.bWhole || OlRand(Seed, 63) < 0.5f) OlDryWall(C, C2, C3);
		}
		if (O.bDressing && D.bWhole && Kind != EOlHouse::Hall)
		{
			// by the door: jars (salt, oil, water) against the wall; in the yard: a net rack or a fish rack, creels
			const FLinearColor ClayC = FMath::Lerp(OcSRGB(0xA8, 0x6A, 0x46), OcSRGB(0xB8, 0x90, 0x6A), OlRand(Seed, 70)) * 0.5f;
			const float Ys = D.Open.Num() > 0 ? D.Open[0].Off : 0.f;
			const float Zt = Floor;
			for (int32 j = 0; j < 3; ++j)
			{
				const FVector Jp = P(FVector(D.D * 0.5f + 30.f, Ys + (Ys > 0.f ? -1.f : 1.f) * (100.f + j * 42.f), 0.f));
				OlJar(B, FVector(Jp.X, Jp.Y, Zt + 2.f), 55.f + 25.f * OlRand(Seed, 71 + j), (Seed + j) % 3, ClayC * (0.85f + 0.3f * OlRand(Seed, 74 + j)), j == 2 && !O.bLived ? 70.f : 0.f, 30.f * j);
			}
			const FVector Yard = P(FVector(-D.D * 0.5f - 260.f, -D.L * 0.2f, 0));
			const FVector Yg(Yard.X, Yard.Y, B.G(Yard.X, Yard.Y, Floor));
			const int32 Pick = Seed % 3;
			if (Pick == 0) OlNetRack(B, Yg, Yaw + 90.f, 300.f, Seed);
			else if (Pick == 1) OlDryRack(B, Yg, Yaw + 90.f, 330.f, 0, Seed);
			else for (int32 k = 0; k < 4; ++k) { const FVector Cp = Yg + R.RotateVector(FVector((k % 2) * 70.f, (k / 2) * 70.f, 0)); OlCreel(B, FVector(Cp.X, Cp.Y, B.G(Cp.X, Cp.Y, Yg.Z)), Yaw + k * 20.f); }
		}
		return Floor;
	}
	void OlColossus(FOcCtx& C, const FTransform& Frame)
	{
		// The Sunwatch's champion face-down in the Gate Inlet (biome-desert's fix): the made statue (ocean_land_meshes.py
		// colossus: 40 m of sandstone lying along X, its head toward the pass, the right cheek and the gold-leaf eye up
		// toward -Y, the right arm reaching on toward Saltgate, the back eaten into coral hollows); the Saltkin whaling chain
		// thrice round its neck and away to a bronze stake; harpoons still in its shoulders; the eye's glint at night.
		FBuild& B = C.B;
		const auto P = [&](const FVector& L) { return Frame.TransformPosition(L); };
		const auto R = [&](const FRotator& L) { return (Frame.GetRotation() * L.Quaternion()).Rotator(); };
		const auto Gl = [&](float X, float Y, float Fb) { const FVector W = P(FVector(X, Y, 0.f)); return B.G(W.X, W.Y, Fb) - float(Frame.GetLocation().Z); };
		const float Z0 = Gl(0.f, 0.f, 0.f) - 130.f;   // (round 2: sunk to its shoulders and hips: its back, the turned head and the broken arm out of the water)
		const FVector O(-1200.f, 0.f, Z0);
		if (!OlGen(C, TEXT("SM_OceanLandColossus_A"), P(O), R(FRotator::ZeroRotator), FVector(1.f), true)) return;
		const FVector Neck = O + FVector(1420.f, 0.f, 180.f);
		for (int32 w = 0; w < 3; ++w)
		{
			for (int32 s = 0; s < 14; ++s)
			{
				const float A0 = s / 14.f * 2.f * PI, A1 = (s + 1) / 14.f * 2.f * PI;
				OlChain(C, P(Neck + FVector(w * 80.f - 80.f, FMath::Cos(A0) * 285.f, FMath::Sin(A0) * 265.f)), P(Neck + FVector(w * 80.f - 75.f, FMath::Cos(A1) * 285.f, FMath::Sin(A1) * 265.f)), 80.f, 0.f, OcRust());
			}
		}
		const FVector Sg(2400.f, -1700.f, Gl(2400.f, -1700.f, Z0));
		B.K.Add(OcVerdigris(), FVector(90.f, 90.f, 400.f), P(Sg + FVector(0, 0, 100.f)), R(FRotator(12.f, 30.f, 0.f)), EWRLookMesh::Cylinder);
		B.K.Add(OcBronze(), FVector(120.f, 120.f, 30.f), P(Sg + FVector(0, 0, 290.f)), R(FRotator(12.f, 30.f, 0.f)), EWRLookMesh::Cylinder);
		OlChain(C, P(Neck + FVector(0, -250.f, 0.f)), P(Sg + FVector(0, 0, 260.f)), 70.f, 200.f, OcRust());
		for (int32 h = 0; h < 5; ++h) OcHarpoon(B, P(O + FVector(700.f + h * 160.f, (h % 2 ? 1.f : -1.f) * (180.f + 40.f * h), 330.f)), Frame.TransformVector(FVector(0.15f, (h % 2) ? 0.35f : -0.35f, 1.f)), 240.f, true);
		B.N.Add(FSurf::Lit(OcSRGB(0xFF, 0xD8, 0x80), 2.f), FVector(40.f, 16.f, 70.f), P(O + FVector(1832.f, -300.f, 373.f)), R(FRotator::ZeroRotator), EWRLookMesh::Sphere);
	}
}
