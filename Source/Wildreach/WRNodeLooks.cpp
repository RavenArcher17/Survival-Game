// What the gathering nodes look like that no land models itself: WRNodeLooks.h. Kit blocks (WRBuildLookKit) and our own plants.
#include "WRNodeLooks.h"
#include "WRBuildLook.h"
#include "WRBuildLookKit.h"
#include "WRForestArt.h"
#include "WRLand.h"
#include "WRResourceNode.h"
#include "WRTreeKit.h"
#include "WRTuning.h"
#include "WRWorldSystems.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RandomStream.h"

namespace WRNodeLooksImpl
{
	using namespace WRLookKit;

	FLinearColor Rgb(uint8 R, uint8 G, uint8 B) { return FLinearColor(FColor(R, G, B)); }

	struct FCtx
	{
		AActor* Node;
		USceneComponent* Root;
		FKit& K;
		FRandomStream R;
		uint32 Seed;

		/** One of our own meshes (/Game/Art/Gen/SM_<Name>), Size cm tall (its own size at 0). */
		UStaticMeshComponent* Own(const FString& Name, const FVector& At, float High, float Yaw, const FVector& Stretch = FVector(1.f), float Tilt = 0.f)
		{
			UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Art/Gen/SM_%s.SM_%s"), *Name, *Name));
			return M ? Put(M, At, High, Yaw, Stretch, Tilt) : nullptr;
		}
		UStaticMeshComponent* Put(UStaticMesh* M, const FVector& At, float High, float Yaw, const FVector& Stretch = FVector(1.f), float Tilt = 0.f)
		{
			const FBox Bx = M->GetBoundingBox();
			const float S = High > 0.f ? High / FMath::Max(1.f, float(Bx.GetSize().Z)) : 1.f;
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Node);
			C->SetupAttachment(Root);
			C->SetStaticMesh(M);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCanEverAffectNavigation(false);
			C->SetRelativeLocation(At);
			C->SetRelativeRotation(FRotator(Tilt, Yaw, 0.f));
			C->SetRelativeScale3D(Stretch * S);
			C->SetCullDistance(WRTune(TEXT("world.nodeCullDistance"), 30000.f));
			C->RegisterComponent();
			return C;
		}
		/** One of our own meshes in a kit surface (M_BuildTinted): its longest side Long cm, its middle at At. */
		void Gen(const TCHAR* Name, const FSurf& S, const FVector& At, float Long, const FRotator& Rot, const FVector& Stretch = FVector(1.f), bool bFoot = false)
		{
			UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Art/Gen/%s.%s"), Name, Name));
			UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Building/M_BuildTinted.M_BuildTinted"));
			if (!M || !Mat) return;
			const FBox Bx = M->GetBoundingBox();
			const FVector Sc = Stretch * (Long / FMath::Max(1.f, float(Bx.GetSize().GetMax())));
			UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(Node);
			C->SetupAttachment(Root);
			C->SetStaticMesh(M);
			for (int32 i = 0; i < M->GetStaticMaterials().Num(); ++i) C->SetMaterial(i, Mat);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCanEverAffectNavigation(false);
			C->SetNumCustomDataFloats(10);
			C->RegisterComponent();
			const FVector Mid = bFoot ? FVector(Bx.GetCenter().X, Bx.GetCenter().Y, Bx.Min.Z) : Bx.GetCenter();
			C->AddInstance(FTransform(Rot, At - Rot.RotateVector(Mid * Sc), Sc));
			const float Data[10] = { R.FRand(), 2.f, 1.f, S.Color.R, S.Color.G, S.Color.B, S.Metal, S.Rough, S.Glow, S.Pattern };
			C->SetCustomData(0, Data, true);
		}
		/** A scanned plant of the forest's art (Data/forest_art.json), High cm tall; the tree kit's where it isn't installed. */
		void Scan(const TCHAR* Kind, int32 Which, FName Species, const FVector& At, float High, float Yaw)
		{
			if (const WRForestArt::FKind* F = WRForestArt::Find(Kind); F && F->Meshes.Num() > 0)
			{
				const WRForestArt::FMesh& Me = F->Meshes[Which % F->Meshes.Num()];
				if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *Me.Path))
				{
					if (UStaticMeshComponent* C = Put(M, At, High, Yaw)) WRForestArt::ApplyMaterials(C, Me);
					return;
				}
			}
			if (UStaticMesh* M = WRTreeKit::Mesh(GetTransientPackage(), Species, int32(Seed % 4))) Put(M, At, High, Yaw);
		}
		/** A leaf from its foot: L long, W wide, arching H up; pitched and turned. */
		void Leaf(const FSurf& S, const FVector& Foot, float Yaw, float L, float W, float H, float Pitch = 0.f, float Roll = 0.f)
		{
			const FRotator Rt(Pitch, Yaw, Roll);
			K.Add(S, FVector(L, W, H), Foot + Rt.RotateVector(FVector(L * 0.5f, 0.f, H * 0.5f)), Rt, EWRLookMesh::Leaf);
		}
		/** A broken rock, its seams filled with Vein (or empty): Size cm, standing on At. */
		void Rock(const FSurf& S, const FSurf* Vein, const FVector& At, const FVector& Size, const FRotator& Rot)
		{
			const bool bB = U(0.f, 1.f) < 0.5f;
			K.Add(S, Size, At + FVector(0, 0, Size.Z * 0.5f), Rot, bB ? EWRLookMesh::OreRockB : EWRLookMesh::OreRockA);
			if (Vein) K.Add(*Vein, Size, At + FVector(0, 0, Size.Z * 0.5f), Rot, bB ? EWRLookMesh::OreVeinB : EWRLookMesh::OreVeinA);
		}
		/** The land's own stone here, never so dark that the rock reads as a hole. */
		FSurf LandStone(float Dim = 1.f) const
		{
			const FName Land = WRLand::BiomeAt(Node->GetActorLocation());
			const FLinearColor A(WRWorld::Rgb(WRWorld::Biome(Land), TEXT("rock"), FColor(112, 108, 100))), B(WRWorld::Rgb(WRWorld::Biome(Land), TEXT("rockAlt"), FColor(126, 120, 108)));
			FLinearColor C = FMath::Lerp(A, B, 0.35f);
			const float L = FMath::Max(0.004f, C.GetLuminance());
			C = FMath::Lerp(C, FLinearColor(L, L, L), 0.25f) * (FMath::Clamp(L, 0.10f, 0.34f) / L) * Dim;
			C.A = 1.f;
			return FSurf::Rock(C, 0.9f);
		}
		float U(float A, float B) { return R.FRandRange(A, B); }
		TCHAR Abc() const { return TEXT("ABC")[Seed % 3]; }
	};

	/** Resin, honey, amber: thick and glossy. */
	FSurf Amber(float Dim = 1.f) { FSurf S = FSurf::Glaze(Rgb(196, 116, 24) * 0.55f * Dim, 0.16f); S.Glow = 0.03f; return S; }
	FSurf Comb(float Dim = 1.f) { return FSurf::Stone(Rgb(206, 158, 72) * 0.5f * Dim, 0.6f); }
	FSurf Bark(float Dim = 1.f) { return FSurf::Bark(Rgb(78, 62, 46) * 0.55f * Dim); }
	FSurf Split(float Dim = 1.f) { return FSurf::Wood(Rgb(186, 146, 98) * 0.42f * Dim); }

	void Heartwood(FCtx& C)
	{
		// A round of a fallen giant, split off its broken end: bark, torn wood, the amber heart, and billets round it.
		const FRotator Lie(0.f, 0.f, 0.f);
		const FVector Mid(0.f, 0.f, 52.f);
		C.K.Rod(Bark(0.95f), Mid - FVector(62.f, 0, 0), Mid + FVector(48.f, 0, 0), 124.f);
		for (const bool bBack : { false, true })
		{
			const FRotator Rot(0.f, bBack ? 180.f : 0.f, 0.f);
			const FVector At = Mid + (bBack ? FVector(-76.f, 0, 0) : FVector(62.f, 0, 0));
			C.K.Add(Split(), FVector(56.f, 129.f, 129.f), At, Rot, EWRLookMesh::LogEnd);
			FSurf Heart = FSurf::Wood(Rgb(196, 106, 26) * 0.55f);
			Heart.Rough = 0.3f;
			Heart.Glow = 0.03f;
			C.K.Add(Heart, FVector(56.f, 129.f, 129.f), At, Rot, EWRLookMesh::LogHeart);
		}
		for (int32 i = 0; i < 5; ++i)
		{
			const float A = C.U(0.f, 360.f), L = C.U(45.f, 80.f);
			const FVector P = FRotator(0.f, 60.f + 60.f * i + C.U(-15.f, 15.f), 0.f).Vector() * C.U(92.f, 125.f) + FVector(0, 0, 7.f), D = FRotator(C.U(-4.f, 4.f), A, 0.f).Vector() * L * 0.5f;
			C.K.Rod(i % 2 ? Split(0.95f) : FSurf::Wood(Rgb(190, 110, 36) * 0.45f), P - D, P + D, C.U(11.f, 18.f), true);
		}
	}

	void Resin(FCtx& C)
	{
		// Resin run off the log and set in a heap: big slow beads over a skirt, bark crumbs stuck in it.
		C.K.Add(Amber(0.7f), FVector(96.f, 78.f, 16.f), FVector(0, 0, 5.f), FRotator(0.f, C.U(0.f, 360.f), 0.f), EWRLookMesh::MossPad);
		for (int32 i = 0; i < 11; ++i)
		{
			const float A = i * 2.4f, D = 9.f * FMath::Sqrt(float(i)), S = 40.f - 2.2f * i + C.U(0.f, 6.f);
			C.K.Add(Amber(0.85f + 0.3f * C.R.FRand()), FVector(S, S * 0.92f, S * C.U(0.8f, 1.2f)), FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, FMath::Max(8.f, 40.f - 1.15f * D)), FRotator(C.U(-15.f, 15.f), A * 57.f, 0.f), EWRLookMesh::Sphere);
		}
		for (int32 i = 0; i < 6; ++i) C.K.Add(Bark(0.7f), FVector(C.U(8.f, 16.f), C.U(5.f, 9.f), 3.f), FVector(C.U(-34.f, 34.f), C.U(-28.f, 28.f), C.U(12.f, 26.f)), FRotator(C.U(-40.f, 40.f), C.U(0.f, 360.f), 0.f));
	}

	void Honey(FCtx& C)
	{
		// Wild comb fallen from the hive: broken plates leaning on each other, cells open, honey run out under them.
		C.K.Add(Amber(0.8f), FVector(118.f, 92.f, 7.f), FVector(4.f, 0, 1.5f), FRotator(0.f, C.U(0.f, 360.f), 0.f), EWRLookMesh::MossPad);
		for (int32 p = 0; p < 6; ++p)
		{
			const float Yaw = 58.f * p + C.U(-10.f, 10.f), Wd = C.U(46.f, 66.f), Hg = C.U(40.f, 62.f), Lean = C.U(12.f, 34.f) * (p % 2 ? 1.f : -1.f);
			const FQuat Q = FRotator(0.f, Yaw, 0.f).Quaternion() * FRotator(0.f, 0.f, Lean).Quaternion();
			const FVector At = FRotator(0.f, Yaw + 90.f, 0.f).Vector() * C.U(6.f, 26.f) + FVector(0, 0, Hg * 0.42f);
			C.K.Add(Comb(0.8f + 0.07f * p), FVector(Wd, 7.f, Hg), At, Q.Rotator(), EWRLookMesh::Sphere);
			// (rows of cells down both faces, some still full)
			for (int32 r = 0; r < 5; ++r) for (int32 c = 0; c < 6; ++c)
			{
				const float X = (c - 2.5f + 0.5f * (r % 2)) * 8.4f, Z = (r - 2.f) * 7.6f;
				if (FMath::Square(X / (Wd * 0.46f)) + FMath::Square(Z / (Hg * 0.46f)) > 1.f) continue;
				for (const float S : { -1.f, 1.f })
				{
					const bool bFull = C.R.FRand() < 0.45f;
					C.K.Add(bFull ? Amber(1.1f) : Comb(0.42f), FVector(6.6f, 6.6f, 2.4f), At + Q.RotateVector(FVector(X, S * 3.1f, Z)), (Q * FRotator(0.f, 0.f, 90.f).Quaternion()).Rotator(), EWRLookMesh::Cylinder);
				}
			}
		}
	}

	void Antler(FCtx& C, const FVector& At, float Yaw, float Side)
	{
		// One shed antler: a beam that sweeps back and up, five tines off its front.
		const FSurf Bone = FSurf::Stone(Rgb(150, 122, 92) * 0.55f, 0.7f), Tip = FSurf::Stone(Rgb(222, 208, 182) * 0.65f, 0.55f);
		const FQuat Q = FRotator(0.f, Yaw, 0.f).Quaternion() * FRotator(8.f, 0.f, 62.f * Side).Quaternion();
		const auto P = [&](float T) { return At + Q.RotateVector(FVector(112.f * T - 46.f, 0.f, 58.f * FMath::Sin(T * 2.3f) - 6.f)); };
		C.K.Add(Bone.Dim(0.8f), FVector(13.f, 13.f, 7.f), P(0.f), Q.Rotator(), EWRLookMesh::Sphere);
		for (int32 i = 0; i < 9; ++i) C.K.Rod(Bone.Dim(0.9f + 0.03f * i), P(i / 9.f), P((i + 1.25f) / 9.f), 6.6f - 0.42f * i);
		for (int32 t = 0; t < 5; ++t)
		{
			const float T = 0.06f + 0.2f * t;
			const FVector B = P(T), D = Q.RotateVector(FVector(0.75f - 0.1f * t, 0.32f, 0.8f + 0.1f * t)).GetSafeNormal(), E = Q.RotateVector(FVector(0.2f, 0.1f, 1.f)).GetSafeNormal();
			const float L = (t == 1 ? 17.f : 25.f - 2.f * t);
			C.K.Rod(Bone, B, B + D * L * 0.6f, 4.4f - 0.3f * t);
			C.K.Spike(Tip, B + D * L * 0.55f, D * 0.6f + E * 0.5f, 4.2f - 0.3f * t, L * 0.75f);
		}
		C.K.Spike(Tip, P(1.05f), P(1.1f) - P(0.95f), 3.4f, 17.f);
	}

	void Foxfire(FCtx& C)
	{
		// A rotten log shot through with foxfire: the wood gone soft and pale, the glow in its cracks and its little caps.
		const float Yaw = C.U(-20.f, 20.f);
		const FVector D = FRotator(3.f, Yaw, 0.f).Vector(), At(0, 0, 20.f);
		C.K.Rod(Bark(0.7f), At - D * 74.f, At + D * 60.f, 46.f);
		for (const float E : { -1.f, 1.f })
		{
			C.K.Add(FSurf::Wood(Rgb(150, 134, 104) * 0.4f), FVector(24.f, 48.f, 48.f), At + D * (E > 0.f ? 63.f : -77.f), FRotator(E > 0.f ? 3.f : -3.f, Yaw + (E > 0.f ? 0.f : 180.f), 0.f), EWRLookMesh::LogEnd);
		}
		const FSurf Glow = FSurf::Lit(Rgb(110, 226, 128) * 0.5f, 0.9f), Cap = FSurf::Lit(Rgb(150, 232, 150) * 0.5f, 0.55f);
		const FVector Side = FVector::CrossProduct(FVector::UpVector, D).GetSafeNormal();
		for (int32 i = 0; i < 9; ++i)
		{
			const float A = C.U(-70.f, 80.f), L = C.U(-60.f, 48.f);
			const FVector Out = Side * FMath::Sin(FMath::DegreesToRadians(A)) + FVector::UpVector * FMath::Cos(FMath::DegreesToRadians(A));
			C.K.Rod(Glow, At + D * L + Out * 22.6f, At + D * (L + C.U(10.f, 26.f)) + Out * 22.6f, C.U(1.6f, 3.f));
		}
		for (int32 i = 0; i < 12; ++i)
		{
			const float A = C.U(-85.f, 85.f), L = -58.f + 10.f * i + C.U(-4.f, 4.f), S = C.U(6.f, 13.f);
			const FVector Out = Side * FMath::Sin(FMath::DegreesToRadians(A)) + FVector::UpVector * FMath::Cos(FMath::DegreesToRadians(A));
			const FVector F = At + D * L + Out * 22.f, T = F + (Out + FVector::UpVector * 0.8f).GetSafeNormal() * (S * 0.7f + 3.f);
			C.K.Rod(Cap.Dim(0.8f), F, T, S * 0.22f);
			C.K.Add(Cap, FVector(S, S, S * 0.45f), T, FRotator(C.U(-12.f, 12.f), 0.f, C.U(-12.f, 12.f)), EWRLookMesh::Sphere);
		}
	}

	void Levistone(FCtx& C, bool bCore)
	{
		// Stone with too little weight in it: a pale split boulder, and its broken pieces hanging over it, turning nowhere.
		const FLinearColor Pale = Rgb(168, 178, 192) * 0.62f;
		const FSurf Lit = FSurf::Lit(Rgb(150, 206, 240) * 0.55f, bCore ? 0.9f : 0.4f);
		const auto Lump = [&](const FVector& At, float S)
		{
			C.Rock(FSurf::Rock(Pale * C.U(0.85f, 1.15f), 0.85f), nullptr, At - FVector(0, 0, S * 0.3f), FVector(S, S * C.U(0.7f, 0.9f), S * C.U(0.6f, 0.8f)), FRotator(C.U(-25.f, 25.f), C.U(0.f, 360.f), C.U(-25.f, 25.f)));
		};
		Lump(FVector(-24.f, 6.f, 16.f), 112.f);
		Lump(FVector(38.f, -16.f, 10.f), 74.f);
		for (int32 i = 0; i < 7; ++i)
		{
			const float A = i * 2.4f + C.U(-0.3f, 0.3f), D = C.U(16.f, 52.f);
			Lump(FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 84.f + 13.f * i), C.U(20.f, 38.f) * (1.f - 0.06f * i));
		}
		if (bCore) C.K.Add(Lit, FVector(38.f, 34.f, 36.f), FVector(0, 0, 66.f), FRotator(20.f, 30.f, 10.f), EWRLookMesh::MossPad);
		for (int32 i = 0; i < 5; ++i)
		{
			const FVector P(C.U(-40.f, 40.f), C.U(-30.f, 30.f), C.U(22.f, 44.f));
			C.K.Crystal(Lit, P, FVector(P.X * 0.012f, P.Y * 0.012f, 1.f), C.U(4.f, 7.f), C.U(16.f, 30.f), 20.f * i);
		}
	}

	void Gem(FCtx& C, const FLinearColor& Tone)
	{
		// The mother rock broken open, the stones standing out of the break.
		FSurf S = FSurf::Glaze(Tone, 0.08f);
		S.Glow = 0.06f;
		C.Rock(C.LandStone(0.8f), &S, FVector(0, 0, -14.f), FVector(128.f, 110.f, 74.f), FRotator(C.U(-6.f, 6.f), C.U(0.f, 360.f), C.U(-6.f, 6.f)));
		for (int32 k = 0; k < 3; ++k) C.Rock(C.LandStone(0.85f), &S, FRotator(0.f, 120.f * k + C.U(-30.f, 30.f), 0.f).Vector() * C.U(66.f, 92.f) - FVector(0, 0, 6.f), FVector(C.U(24.f, 42.f), C.U(22.f, 34.f), C.U(18.f, 28.f)), FRotator(C.U(-20.f, 20.f), C.U(0.f, 360.f), 0.f));
		for (int32 i = 0; i < 13; ++i)
		{
			const float A = i * 2.4f, D = 7.f * FMath::Sqrt(float(i));
			const FVector P(FMath::Cos(A) * D, FMath::Sin(A) * D, 53.f - 0.5f * D);
			C.K.Crystal(S, P, FVector(P.X * 0.03f, P.Y * 0.03f, 1.f), C.U(7.f, 13.f), C.U(20.f, 40.f), C.U(0.f, 60.f));
		}
	}

	/** Stone, and every ore: the land's rock, broken; the metal in its seams, more of it in the chunks round its foot. */
	void Stone(FCtx& C, const FSurf& Rock, const FSurf* Vein, float Size = 1.f)
	{
		C.Rock(Rock, Vein, FVector(0, 0, -26.f) * Size, FVector(C.U(205.f, 235.f), C.U(180.f, 205.f), C.U(150.f, 178.f)) * Size, FRotator(C.U(-5.f, 5.f), C.U(0.f, 360.f), C.U(-5.f, 5.f)));
		const int32 N = 4 + int32(C.Seed % 3);
		for (int32 i = 0; i < N; ++i)
		{
			const float A = 360.f * i / N + C.U(-24.f, 24.f), S = (i == 0 ? C.U(74.f, 96.f) : C.U(22.f, 52.f)) * Size;
			C.Rock(Rock.Dim(C.U(0.88f, 1.1f)), Vein, FRotator(0.f, A, 0.f).Vector() * (C.U(100.f, 132.f) * Size + (i == 0 ? 8.f : 0.f)) - FVector(0, 0, S * 0.22f), FVector(S, S * C.U(0.7f, 0.95f), S * C.U(0.6f, 0.85f)), FRotator(C.U(-22.f, 22.f), C.U(0.f, 360.f), C.U(-22.f, 22.f)));
		}
	}

	bool Ore(FCtx& C, FName Item)
	{
		const auto Metal = [](const FLinearColor& Tone, float Rough, float M) { FSurf S = FSurf::Steel(Tone, Rough); S.Metal = M; S.Pattern = WRLookPattern::Mottle; return S; };
		FSurf Rock = C.LandStone(), V;
		if (Item == TEXT("copper_ore")) V = Metal(FLinearColor(0.80f, 0.33f, 0.13f), 0.34f, 0.85f);
		else if (Item == TEXT("tin_ore")) V = Metal(FLinearColor(0.60f, 0.61f, 0.62f), 0.42f, 0.7f);
		else if (Item == TEXT("iron_ore")) V = Metal(FLinearColor(0.15f, 0.048f, 0.03f), 0.55f, 0.45f);
		else if (Item == TEXT("silver_ore")) V = Metal(FLinearColor(0.90f, 0.89f, 0.86f), 0.24f, 0.9f);
		else if (Item == TEXT("star_iron_ore")) { Rock.Color = FLinearColor(0.055f, 0.06f, 0.075f); V = Metal(FLinearColor(0.42f, 0.54f, 0.82f), 0.2f, 0.9f); V.Glow = 0.06f; }
		else if (Item == TEXT("rock_salt")) { V = FSurf::Glaze(Rgb(236, 178, 170) * 0.75f, 0.2f); V.Glow = 0.02f; }
		else if (Item.ToString().EndsWith(TEXT("_ore"))) V = Metal(FLinearColor(0.7f, 0.62f, 0.4f), 0.35f, 0.8f);
		else return false;
		Stone(C, Rock, &V);
		if (Item == TEXT("copper_ore"))
		{
			// Where the weather got at it: green malachite run down from the seams.
			for (int32 i = 0; i < 7; ++i)
			{
				const float A = C.U(0.f, 2.f * PI), Z = C.U(18.f, 92.f), D = FMath::Lerp(98.f, 60.f, Z / 110.f);
				C.K.Add(FSurf::Stone(Rgb(74, 150, 118) * C.U(0.5f, 0.75f), 0.7f), FVector(C.U(12.f, 24.f), C.U(12.f, 22.f), C.U(12.f, 26.f)), FVector(FMath::Cos(A) * D, FMath::Sin(A) * D * 0.88f, Z), FRotator(C.U(-30.f, 30.f), A * 57.f, 0.f), EWRLookMesh::OreRockB);
			}
		}
		return true;
	}

	void Limestone(FCtx& C)
	{
		// Pale quarry stone: a broken block, squared pieces already split off it.
		const FSurf Pale = FSurf::Rock(Rgb(204, 192, 166) * 0.52f, 0.92f);
		Stone(C, Pale, nullptr);
		for (int32 i = 0; i < 3; ++i) C.Gen(i % 2 ? TEXT("SM_CutBlock_A") : TEXT("SM_CutBlock_B"), Pale.Dim(C.U(0.9f, 1.05f)), FRotator(0.f, 70.f + 115.f * i, 0.f).Vector() * C.U(122.f, 150.f) - FVector(0, 0, 5.f), C.U(48.f, 68.f), FRotator(C.U(-4.f, 4.f), C.U(0.f, 360.f), 0.f), FVector(1.f), true);
	}

	void Nitre(FCtx& C)
	{
		// Saltpetre: a dry cave rock with white fur grown out of its seams and lying in drifts under them.
		const FSurf Fur = FSurf::Cloth(FLinearColor(0.78f, 0.77f, 0.73f));
		Stone(C, C.LandStone(0.7f), &Fur, 0.62f);
		for (int32 i = 0; i < 5; ++i) C.K.Add(Fur.Dim(C.U(0.8f, 1.f)), FVector(C.U(30.f, 58.f), C.U(24.f, 40.f), C.U(4.f, 8.f)), FRotator(0.f, 72.f * i + C.U(-20.f, 20.f), 0.f).Vector() * C.U(58.f, 84.f) + FVector(0, 0, 1.f), FRotator(0.f, C.U(0.f, 360.f), 0.f), EWRLookMesh::MossPad);
	}

	void Clay(FCtx& C)
	{
		// A wet clay bank, dug into: a smooth hump with the spade's cuts in it and the spoil below.
		FSurf Wet = FSurf::Stone(Rgb(150, 110, 82) * 0.52f, 0.42f);
		Wet.Pattern = WRLookPattern::Smooth;
		C.K.Add(Wet, FVector(236.f, 200.f, 58.f), FVector(0, 0, 14.f), FRotator(0.f, C.U(-20.f, 20.f), 0.f), EWRLookMesh::MossPad);
		C.K.Add(Wet.Dim(0.9f), FVector(150.f, 130.f, 50.f), FVector(-28.f, 14.f, 34.f), FRotator(0.f, C.U(0.f, 360.f), 0.f), EWRLookMesh::MossPad);
		for (int32 i = 0; i < 9; ++i)
		{
			const float S = C.U(15.f, 32.f), A = C.U(-60.f, 60.f);
			C.K.Add(Wet.Dim(C.U(0.8f, 1.12f)), FVector(S, S * 0.8f, S * 0.6f), FRotator(0.f, A, 0.f).Vector() * C.U(78.f, 132.f) + FVector(0, 0, C.U(2.f, 7.f)), FRotator(C.U(-20.f, 20.f), C.U(0.f, 360.f), C.U(-20.f, 20.f)), i % 3 ? EWRLookMesh::OreRockA : EWRLookMesh::MossPad);
		}
	}

	void Bones(FCtx& C, int32 Long, bool bSkull, float Wide)
	{
		for (int32 i = 0; i < Long; ++i)
		{
			const FSurf Bone = FSurf::Stone(Rgb(216, 204, 176) * C.U(0.42f, 0.66f), 0.72f);
			const float A = i * 2.4f, D = Wide * FMath::Sqrt((i + 0.4f) / Long);
			const FVector P(FMath::Cos(A) * D, FMath::Sin(A) * D, FMath::Lerp(24.f, 4.f, D / Wide) + C.U(-3.f, 5.f));
			const bool bRib = i % 3 == 2;
			C.Gen(bRib ? TEXT("SM_GiantRib_A") : TEXT("SM_GiantLongBone_A"), Bone, P, bRib ? C.U(38.f, 54.f) : C.U(38.f, 58.f), FRotator(C.U(-16.f, 16.f), C.U(0.f, 360.f), bRib ? C.U(60.f, 110.f) : C.U(-30.f, 30.f)), bRib ? FVector(1.f, 1.f, 1.f) : FVector(1.f, 1.15f, 1.15f));
		}
		if (bSkull) C.Gen(TEXT("SM_GiantSkull_A"), FSurf::Stone(Rgb(222, 212, 186) * 0.62f, 0.66f), FVector(C.U(8.f, 24.f), C.U(-22.f, 22.f), 30.f), 31.f, FRotator(C.U(-14.f, 6.f), C.U(-50.f, 50.f), C.U(-16.f, 16.f)));
	}

	void BoneHeap(FCtx& C)
	{
		C.K.Add(FSurf::Stone(Rgb(206, 194, 166) * 0.34f, 0.95f), FVector(176.f, 150.f, 34.f), FVector(0, 0, 6.f), FRotator(0.f, C.U(0.f, 360.f), 0.f), EWRLookMesh::MossPad);
		Bones(C, 17, true, 78.f);
	}

	void Soulstone(FCtx& C)
	{
		// A slumped grave: black earth, what lay in it, and clear green crystals grown out of the bones.
		C.K.Add(FSurf::Stone(Rgb(70, 60, 50) * 0.35f, 0.98f), FVector(190.f, 158.f, 30.f), FVector(0, 0, 4.f), FRotator(0.f, C.U(0.f, 360.f), 0.f), EWRLookMesh::MossPad);
		Bones(C, 7, true, 64.f);
		const FSurf Green = FSurf::Lit(Rgb(120, 226, 178) * 0.42f, 0.42f);
		for (int32 k = 0; k < 15; ++k)
		{
			const float A = k * 2.4f, D = 15.f * FMath::Sqrt(float(k));
			const FVector P(FMath::Cos(A) * D, FMath::Sin(A) * D, 12.f);
			C.K.Crystal(Green, P, FVector(P.X * 0.012f, P.Y * 0.012f, 1.f) + FVector(C.U(-0.2f, 0.2f), C.U(-0.2f, 0.2f), 0.f), C.U(5.f, 10.f), C.U(20.f, 54.f) * (1.f - 0.006f * D), C.U(0.f, 60.f));
		}
	}

	void Fulgurite(FCtx& C)
	{
		// Stormglass: sand and rock run to glass where the bolt went in, its hollow branches standing out of the crust.
		C.Rock(C.LandStone(0.9f), nullptr, FVector(0, 0, -22.f), FVector(146.f, 126.f, 52.f), FRotator(0.f, C.U(0.f, 360.f), 0.f));
		FSurf Gl = FSurf::Glass(Rgb(196, 188, 226) * 0.62f, 0.05f);
		Gl.Rough = 0.14f;
		C.K.Add(Gl.Dim(0.5f), FVector(104.f, 88.f, 10.f), FVector(0, 0, 27.f), FRotator(0.f, C.U(0.f, 360.f), 0.f), EWRLookMesh::MossPad);
		for (int32 k = 0; k < 7; ++k)
		{
			const float A = k * 2.4f, D = 12.f * FMath::Sqrt(float(k));
			FVector P(FMath::Cos(A) * D, FMath::Sin(A) * D, 20.f), Dir = FVector(P.X * 0.016f, P.Y * 0.016f, 1.f).GetSafeNormal();
			float W = C.U(6.5f, 10.f);
			const int32 Segs = 4 + C.R.RandHelper(3);
			for (int32 s = 0; s < Segs; ++s)
			{
				const FVector Q = P + Dir * C.U(15.f, 25.f);
				C.K.Rod(Gl.Dim(C.U(0.85f, 1.1f)), P - Dir * W * 0.25f, Q, W);
				if (s > 0 && C.R.FRand() < 0.6f)
				{
					const FVector Side = (Dir + FVector(C.U(-1.f, 1.f), C.U(-1.f, 1.f), C.U(-0.1f, 0.5f)) * 0.9f).GetSafeNormal();
					C.K.Rod(Gl, Q, Q + Side * C.U(12.f, 24.f), W * 0.5f);
				}
				P = Q;
				Dir = (Dir + FVector(C.U(-0.4f, 0.4f), C.U(-0.4f, 0.4f), C.U(-0.05f, 0.2f))).GetSafeNormal();
				W *= 0.82f;
			}
		}
	}

	void Voidglass(FCtx& C)
	{
		// A black sheet poured where the tear touched the ground, splashes of it frozen as they rose.
		FSurf Gl = FSurf::Glass(FLinearColor(0.018f, 0.014f, 0.032f)), Edge = FSurf::Lit(FLinearColor(0.30f, 0.10f, 0.62f), 0.35f);
		C.K.Add(Gl, FVector(206.f, 178.f, 16.f), FVector(0, 0, 2.f), FRotator(0.f, C.U(0.f, 360.f), 0.f), EWRLookMesh::MossPad);
		const int32 N = 6 + int32(C.Seed % 4);
		for (int32 k = 0; k < N; ++k)
		{
			const float A = 360.f * k / N + C.U(-16.f, 16.f), L = C.U(62.f, 142.f);
			const FRotator Rt(C.U(-34.f, -10.f), A, C.U(-8.f, 8.f));
			C.Gen(k % 3 == 0 ? TEXT("SM_ObsidianBlade_A") : k % 3 == 1 ? TEXT("SM_ObsidianBlade_B") : TEXT("SM_ObsidianBlade_C"), Gl, FRotator(0.f, A, 0.f).Vector() * C.U(10.f, 58.f) + FVector(0, 0, L * 0.4f), L, Rt);
			C.K.Rod(Edge, FRotator(0.f, A, 0.f).Vector() * 70.f + FVector(0, 0, 7.f), FRotator(0.f, A + C.U(14.f, 26.f), 0.f).Vector() * C.U(62.f, 80.f) + FVector(0, 0, 7.f), 1.6f);
		}
	}

	void Wax(FCtx& C)
	{
		// A Wickbeetle nest: domes of pale wax grown into each other, cells open in their sides, drips at their feet.
		const FSurf Pale = FSurf::Glaze(Rgb(234, 220, 176) * 0.66f, 0.42f), Hole = FSurf::Stone(Rgb(120, 88, 44) * 0.3f, 0.8f);
		for (int32 i = 0; i < 9; ++i)
		{
			const float A = i * 2.4f, D = 21.f * FMath::Sqrt(float(i)), S = 62.f - 4.2f * i + C.U(-4.f, 4.f), H = S * C.U(0.95f, 1.25f);
			const FVector P(FMath::Cos(A) * D, FMath::Sin(A) * D, H * 0.22f);
			C.K.Add(Pale.Dim(C.U(0.88f, 1.05f)), FVector(S, S, H), P, FRotator::ZeroRotator, EWRLookMesh::Sphere);
			for (int32 c = 0; c < 7; ++c)
			{
				const FVector N = FRotator(C.U(4.f, 50.f), 51.f * c + C.U(-12.f, 12.f), 0.f).Vector();
				C.K.Disc(Hole, P + N * FVector(S, S, H) * 0.495f, N, C.U(4.5f, 7.f), 1.6f);
			}
		}
		C.K.Add(Pale.Dim(0.9f), FVector(150.f, 128.f, 10.f), FVector(0, 0, 2.f), FRotator(0.f, C.U(0.f, 360.f), 0.f), EWRLookMesh::MossPad);
	}

	/** A stand of the fields' grain in another colour. */
	void Grain(FCtx& C, const FLinearColor& Tone, float High)
	{
		for (int32 i = 0; i < 6; ++i)
		{
			const FSurf S = FSurf::Cloth(Tone * C.U(0.85f, 1.1f));
			C.Gen(i % 2 ? TEXT("SM_BarleyClump_A") : TEXT("SM_BarleyClump_B"), S, FRotator(0.f, 60.f * i + C.U(-20.f, 20.f), 0.f).Vector() * (i ? C.U(35.f, 72.f) : 0.f) - FVector(0, 0, 3.f), High * C.U(0.9f, 1.1f), FRotator(0.f, C.U(0.f, 360.f), 0.f), FVector(1.f), true);
		}
	}

	void Asphodel(FCtx& C)
	{
		// The pale lily of the dead: grey-green blades from the root, tall stems set with white stars.
		const FSurf Blade = FSurf::Cloth(Rgb(116, 142, 104) * 0.52f), Petal = FSurf::Cloth(Rgb(240, 236, 226) * 0.82f);
		for (int32 p = 0; p < 4; ++p)
		{
			const FVector Foot = p ? FRotator(0.f, 120.f * p + C.U(-20.f, 20.f), 0.f).Vector() * C.U(26.f, 44.f) : FVector::ZeroVector;
			for (int32 l = 0; l < 9; ++l) C.Leaf(Blade.Dim(C.U(0.8f, 1.15f)), Foot, 40.f * l + C.U(-12.f, 12.f), C.U(30.f, 46.f), C.U(3.f, 4.6f), C.U(16.f, 26.f), C.U(10.f, 38.f));
			const FVector Lean(C.U(-0.08f, 0.08f), C.U(-0.08f, 0.08f), 1.f);
			const float H = C.U(78.f, 106.f);
			C.K.Rod(Blade.Dim(1.1f), Foot, Foot + Lean * H, 1.5f);
			for (int32 f = 0; f < 11; ++f)
			{
				const float A = f * 137.5f, Z = FMath::Lerp(0.55f, 1.f, f / 10.f), S = FMath::Lerp(6.4f, 3.f, f / 10.f);
				const FVector Q = Foot + Lean * H * Z + FRotator(0.f, A, 0.f).Vector() * (1.f + S * 0.5f);
				for (int32 k = 0; k < 5; ++k) C.Leaf(Petal, Q, A + 72.f * k, S, S * 0.42f, S * 0.3f, 24.f);
				C.K.Add(FSurf::Cloth(Rgb(208, 150, 84) * 0.5f), FVector(1.3f), Q + FVector(0, 0, 0.8f), FRotator::ZeroRotator, EWRLookMesh::Sphere);
			}
		}
	}

	void Mandrake(FCtx& C)
	{
		// A rosette flat on the soil, violet bells in its heart, and the root's shoulders heaved out of the ground.
		C.K.Add(FSurf::Stone(Rgb(76, 62, 48) * 0.4f, 0.98f), FVector(76.f, 66.f, 9.f), FVector(0, 0, 1.5f), FRotator(0.f, C.U(0.f, 360.f), 0.f), EWRLookMesh::MossPad);
		for (int32 r = 0; r < 3; ++r) for (int32 l = 0; l < 7; ++l)
		{
			const float L = 50.f - 11.f * r;
			C.Leaf(FSurf::Cloth(Rgb(82, 116, 58) * (0.5f + 0.1f * r) * C.U(0.85f, 1.15f)), FVector(0, 0, 5.f + 2.f * r), 51.4f * l + 24.f * r + C.U(-8.f, 8.f), L * C.U(0.85f, 1.1f), L * 0.36f, L * (0.16f + 0.1f * r), 6.f + 15.f * r, C.U(-10.f, 10.f));
		}
		const FSurf Root = FSurf::Stone(Rgb(178, 142, 104) * 0.5f, 0.85f), Bell = FSurf::Cloth(Rgb(126, 88, 176) * 0.62f);
		C.K.Add(Root, FVector(17.f, 14.f, 20.f), FVector(-9.f, 3.f, 6.f), FRotator(18.f, 0.f, 12.f), EWRLookMesh::Sphere);
		C.K.Add(Root.Dim(0.92f), FVector(14.f, 13.f, 17.f), FVector(8.f, -4.f, 5.f), FRotator(-16.f, 0.f, -10.f), EWRLookMesh::Sphere);
		for (int32 b = 0; b < 5; ++b)
		{
			const FVector F = FRotator(0.f, 72.f * b + C.U(-14.f, 14.f), 0.f).Vector() * C.U(4.f, 9.f) + FVector(0, 0, C.U(17.f, 23.f));
			C.K.Rod(FSurf::Cloth(Rgb(80, 104, 60) * 0.4f), FVector(F.X * 0.3f, F.Y * 0.3f, 8.f), F, 1.f);
			for (int32 k = 0; k < 5; ++k) C.Leaf(Bell.Dim(C.U(0.85f, 1.1f)), F, 72.f * k, 7.f, 4.4f, 3.4f, 42.f);
		}
	}

	void Peat(FCtx& C)
	{
		// A cut face in the bog: turves stacked as they were lifted, a rag of moss left over them, more drying in front.
		const auto Turf = [&](float Dim) { return FSurf::Stone(Rgb(74, 52, 38) * 0.34f * Dim, 0.96f); };
		for (int32 c = 0; c < 4; ++c) for (int32 b = 0; b < 4; ++b)
		{
			if (c == 3 && (b == 0 || C.R.FRand() < 0.3f)) continue;
			C.K.Add(Turf(C.U(0.75f, 1.25f)), FVector(52.f + C.U(-5.f, 5.f), 37.f, 19.f), FVector(-26.f - 5.f * c + C.U(-4.f, 4.f), -57.f + 38.f * b + (c % 2 ? 9.f : -9.f), 6.f + 18.f * c), FRotator(C.U(-4.f, 4.f), C.U(-7.f, 7.f), C.U(-3.f, 3.f)), EWRLookMesh::ShrineStep);
		}
		C.K.Add(FSurf::Moss(Rgb(98, 104, 52) * 0.3f), FVector(80.f, 160.f, 18.f), FVector(-48.f, 4.f, 66.f), FRotator(C.U(-4.f, 4.f), 0.f, 0.f), EWRLookMesh::MossPad);
		C.K.Add(Turf(0.8f), FVector(170.f, 184.f, 74.f), FVector(-88.f, 0.f, 24.f), FRotator(0.f, C.U(-10.f, 10.f), 0.f), EWRLookMesh::MossPad);
		for (int32 t = 0; t < 5; ++t) C.K.Add(Turf(C.U(1.f, 1.35f)), FVector(38.f, 15.f, 11.f), FVector(34.f + 17.f * (t % 3), -40.f + 26.f * t, 7.f + 5.f * (t % 2)), FRotator(t % 2 ? 24.f : 3.f, C.U(-50.f, 50.f), 0.f), EWRLookMesh::ShrineStep);
	}

	void Bloodmoss(FCtx& C)
	{
		// A hummock of bog moss gone garnet red, green at its skirt, fruiting threads over it.
		C.K.Add(FSurf::Moss(Rgb(104, 112, 58) * 0.32f), FVector(176.f, 154.f, 30.f), FVector(0, 0, 6.f), FRotator(0.f, C.U(0.f, 360.f), 0.f), EWRLookMesh::MossPad);
		for (int32 i = 0; i < 10; ++i)
		{
			const float A = i * 2.4f, D = 19.f * FMath::Sqrt(float(i)), S = C.U(44.f, 66.f);
			C.K.Add(FSurf::Moss(Rgb(176, 30, 38) * C.U(0.32f, 0.6f)), FVector(S, S * 0.88f, C.U(18.f, 30.f)), FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 26.f - 0.18f * D), FRotator(C.U(-8.f, 8.f), C.U(0.f, 360.f), C.U(-8.f, 8.f)), EWRLookMesh::MossPad);
		}
		for (int32 t = 0; t < 26; ++t)
		{
			const FVector P(C.U(-56.f, 56.f), C.U(-50.f, 50.f), 26.f), Q = P + FVector(C.U(-3.f, 3.f), C.U(-3.f, 3.f), C.U(13.f, 24.f));
			C.K.Rod(FSurf::Cloth(Rgb(168, 60, 44) * 0.4f), P, Q, 0.7f);
			C.K.Add(FSurf::Cloth(Rgb(214, 96, 50) * 0.5f), FVector(2.2f, 2.2f, 4.2f), Q, FRotator::ZeroRotator, EWRLookMesh::Sphere);
		}
	}

	void BogIron(FCtx& C)
	{
		// Rust-red stones in the seep that made them, an oil-bright film on its water.
		FSurf Water = FSurf::Glass(Rgb(120, 58, 26) * 0.16f);
		C.K.Add(Water, FVector(196.f, 168.f, 5.f), FVector(0, 0, 1.f), FRotator(0.f, C.U(0.f, 360.f), 0.f), EWRLookMesh::MossPad);
		const FSurf Red = FSurf::Stone(Rgb(196, 84, 34) * 0.55f, 0.75f);
		for (int32 i = 0; i < 9; ++i)
		{
			const float A = i * 2.4f, D = 24.f * FMath::Sqrt(float(i)), S = C.U(34.f, 66.f) * (i ? 1.f : 1.4f);
			C.Rock(FSurf::Rock(Rgb(116, 62, 38) * C.U(0.32f, 0.5f), 0.85f), &Red, FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, -S * 0.18f), FVector(S, S * C.U(0.75f, 0.95f), S * C.U(0.6f, 0.85f)), FRotator(C.U(-16.f, 16.f), C.U(0.f, 360.f), C.U(-16.f, 16.f)));
		}
	}

	void Salt(FCtx& C)
	{
		// Raked salt: white cones on a crust that has dried into plates, the odd clear cube in it.
		const FSurf White = FSurf::Stone(FLinearColor(0.80f, 0.79f, 0.76f), 0.9f), Clear = FSurf::Glass(FLinearColor(0.72f, 0.74f, 0.76f), 0.02f);
		C.K.Add(White.Dim(0.78f), FVector(216.f, 186.f, 10.f), FVector(0, 0, 1.f), FRotator(0.f, C.U(0.f, 360.f), 0.f), EWRLookMesh::MossPad);
		for (int32 i = 0; i < 4; ++i)
		{
			const float S = i ? C.U(48.f, 74.f) : 104.f;
			C.K.Add(White.Dim(C.U(0.9f, 1.02f)), FVector(S, S * 0.94f, S * 0.62f), (i ? FRotator(0.f, 118.f * i, 0.f).Vector() * C.U(56.f, 74.f) : FVector(-6.f, 4.f, 0.f)) + FVector(0, 0, S * 0.24f), FRotator(0.f, C.U(0.f, 360.f), 0.f), EWRLookMesh::MossPad);
		}
		for (int32 i = 0; i < 12; ++i)
		{
			const float S = C.U(6.f, 13.f);
			C.K.Add(Clear, FVector(S), FRotator(0.f, C.U(0.f, 360.f), 0.f).Vector() * C.U(30.f, 86.f) + FVector(0, 0, C.U(5.f, 11.f)), FRotator(C.U(-30.f, 30.f), C.U(0.f, 360.f), C.U(-30.f, 30.f)));
		}
	}

	void Charcoal(FCtx& C)
	{
		// What a struck or burned tree left: charred lengths checked into squares, on their ash.
		C.K.Add(FSurf::Stone(FLinearColor(0.16f, 0.155f, 0.15f), 0.98f), FVector(170.f, 140.f, 8.f), FVector(0, 0, 1.f), FRotator(0.f, C.U(0.f, 360.f), 0.f), EWRLookMesh::MossPad);
		for (int32 i = 0; i < 9; ++i)
		{
			const float Yaw = 41.f * i + C.U(-12.f, 12.f), L = C.U(56.f, 112.f), Dm = C.U(12.f, 24.f);
			const FVector D = FRotator(C.U(-9.f, 9.f), Yaw, 0.f).Vector() * L * 0.5f, P(C.U(-26.f, 26.f), C.U(-24.f, 24.f), 9.f + 6.5f * (i % 5));
			C.K.Rod(FSurf::Bark(FLinearColor(0.020f, 0.019f, 0.018f)), P - D, P + D, Dm);
			C.K.Spike(FSurf::Bark(FLinearColor(0.026f, 0.024f, 0.022f)), P + D * 0.97f, D, Dm * 0.92f, Dm * 1.3f);
		}
	}

	void Feathers(FCtx& C)
	{
		// A Puffwing's old nest in the lee: a bowl of twigs, down and long white feathers caught in it.
		for (int32 i = 0; i < 44; ++i)
		{
			const float A = i * 0.7f + C.U(-0.2f, 0.2f), Rr = C.U(40.f, 56.f), Z = C.U(3.f, 24.f), L = C.U(18.f, 34.f);
			const FVector P(FMath::Cos(A) * Rr, FMath::Sin(A) * Rr, Z), T(-FMath::Sin(A), FMath::Cos(A), C.U(-0.25f, 0.25f));
			C.K.Rod(FSurf::Wood(Rgb(120, 98, 72) * C.U(0.28f, 0.5f)), P - T * L, P + T * L, C.U(1.6f, 3.f));
		}
		const FSurf Down = FSurf::Cloth(Rgb(236, 234, 228) * 0.75f);
		for (int32 i = 0; i < 7; ++i) C.K.Add(Down.Dim(C.U(0.85f, 1.f)), FVector(C.U(24.f, 38.f), C.U(20.f, 30.f), C.U(9.f, 15.f)), FVector(C.U(-24.f, 24.f), C.U(-24.f, 24.f), C.U(8.f, 14.f)), FRotator(0.f, 50.f * i, 0.f), EWRLookMesh::MossPad);
		for (int32 i = 0; i < 12; ++i)
		{
			const FRotator Rt(C.U(8.f, 62.f), 30.f * i + C.U(-10.f, 10.f), 0.f);
			const FVector D = Rt.Vector(), P = D.GetSafeNormal2D() * C.U(14.f, 44.f) + FVector(0, 0, C.U(12.f, 22.f));
			const float L = C.U(24.f, 42.f);
			C.Leaf(Down, P, Rt.Yaw, L, L * 0.24f, L * 0.16f, Rt.Pitch, C.U(-40.f, 40.f));
			C.K.Rod(FSurf::Stone(Rgb(200, 192, 176) * 0.6f, 0.6f), P - D * 6.f, P + D * L * 0.9f, 0.9f);
		}
	}
}

bool WRNodeLooks::Build(AActor* Node, FName Item, uint32 Seed)
{
	using namespace WRNodeLooksImpl;
	if (!Node || Node->GetNetMode() == NM_DedicatedServer) return false;
	static const TSet<FName> Mine = { TEXT("heartwood"), TEXT("resin"), TEXT("honey"), TEXT("thorns"), TEXT("idunn_apple"), TEXT("elk_antler"), TEXT("foxfire_wood"), TEXT("meadow_oats"),
		TEXT("charcoal"), TEXT("driftwood"), TEXT("cloudberry"), TEXT("cloudpine"), TEXT("windflax"), TEXT("levistone"), TEXT("levistone_core"), TEXT("puffwing_feathers"), TEXT("gem_ruby"), TEXT("gem_topaz"),
		TEXT("stone"), TEXT("rock_salt"), TEXT("limestone"), TEXT("saltpetre"), TEXT("clay"), TEXT("bone"), TEXT("soulstone"), TEXT("stormglass"), TEXT("voidglass"), TEXT("wax"), TEXT("ashen_grain"), TEXT("black_rye"),
		TEXT("asphodel"), TEXT("mandrake"), TEXT("peat"), TEXT("bloodmoss"), TEXT("bog_iron"), TEXT("salt") };
	if (!Mine.Contains(Item) && !Item.ToString().EndsWith(TEXT("_ore"))) return false;
	for (UActorComponent* Old : Node->GetComponents()) if (Old && Old->ComponentHasTag(TEXT("WRNodeLook"))) return true;   // (applied again after a respawn)
	USceneComponent* Root = NewObject<USceneComponent>(Node);
	Root->ComponentTags.Add(TEXT("WRNodeLook"));
	Root->SetupAttachment(Node->GetRootComponent());
	Root->SetUsingAbsoluteScale(true);
	Root->RegisterComponent();
	Root->SetWorldScale3D(FVector::OneVector);
	TArray<FWRLookBlock> Blocks;
	FKit K(FTransform(Node->GetActorRotation(), Node->GetActorLocation()), Blocks);
	FCtx C{ Node, Root, K, FRandomStream(int32(Seed & 0x7fffffff)), Seed };
	const auto Berries = [&](const FLinearColor& Tone, int32 N, float Wide, float Low, float High, float Size)
	{
		for (int32 i = 0; i < N; ++i)
		{
			const float A = C.U(0.f, 2.f * PI), D = Wide * FMath::Sqrt(C.R.FRand());
			C.K.Add(FSurf::Glaze(Tone * C.U(0.8f, 1.1f), 0.3f), FVector(Size * C.U(0.85f, 1.1f)), FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, C.U(Low, High)), FRotator::ZeroRotator, EWRLookMesh::Sphere);
		}
	};
	if (Item == TEXT("heartwood")) Heartwood(C);
	else if (Item == TEXT("resin")) Resin(C);
	else if (Item == TEXT("honey")) Honey(C);
	else if (Item == TEXT("foxfire_wood")) Foxfire(C);
	else if (Item == TEXT("charcoal")) Charcoal(C);
	else if (Item == TEXT("puffwing_feathers")) Feathers(C);
	else if (Item == TEXT("levistone") || Item == TEXT("levistone_core")) Levistone(C, Item == TEXT("levistone_core"));
	else if (Item == TEXT("gem_ruby")) Gem(C, FLinearColor(0.42f, 0.012f, 0.03f));
	else if (Item == TEXT("gem_topaz")) Gem(C, FLinearColor(0.72f, 0.36f, 0.05f));
	else if (Item == TEXT("stone"))
	{
		// The land's own: moss on the forest's and the swamp's, snow on the Tundra's.
		Stone(C, C.LandStone(), nullptr);
		const FName Land = WRLand::BiomeAt(Node->GetActorLocation());
		const bool bMoss = Land == TEXT("forest") || Land == TEXT("swamp"), bSnow = Land == TEXT("tundra");
		if (bMoss || bSnow) for (int32 i = 0; i < 4; ++i)
		{
			const float S = i ? C.U(40.f, 66.f) : 112.f;
			C.K.Add(bMoss ? FSurf::Moss(Rgb(92, 112, 50) * 0.32f) : FSurf::Stone(FLinearColor(0.80f, 0.83f, 0.88f), 0.9f), FVector(S, S * 0.84f, bMoss ? 9.f : 15.f), (i ? FRotator(0.f, 120.f * i + C.U(-20.f, 20.f), 0.f).Vector() * C.U(38.f, 58.f) : FVector::ZeroVector) + FVector(0, 0, i ? 96.f : 116.f), FRotator(C.U(-12.f, 12.f), C.U(0.f, 360.f), C.U(-12.f, 12.f)), EWRLookMesh::MossPad);
		}
	}
	else if (Item == TEXT("limestone")) Limestone(C);
	else if (Item == TEXT("saltpetre")) Nitre(C);
	else if (Item == TEXT("clay")) Clay(C);
	else if (Item == TEXT("bone")) BoneHeap(C);
	else if (Item == TEXT("soulstone")) Soulstone(C);
	else if (Item == TEXT("stormglass")) Fulgurite(C);
	else if (Item == TEXT("voidglass")) Voidglass(C);
	else if (Item == TEXT("wax")) Wax(C);
	else if (Item == TEXT("ashen_grain")) Grain(C, Rgb(186, 182, 172) * 0.5f, 104.f);
	else if (Item == TEXT("black_rye")) Grain(C, Rgb(74, 58, 62) * 0.45f, 112.f);
	else if (Item == TEXT("meadow_oats")) Grain(C, Rgb(206, 172, 98) * 0.55f, 100.f);
	else if (Item == TEXT("asphodel")) Asphodel(C);
	else if (Item == TEXT("mandrake")) Mandrake(C);
	else if (Item == TEXT("peat")) Peat(C);
	else if (Item == TEXT("bloodmoss")) Bloodmoss(C);
	else if (Item == TEXT("bog_iron")) BogIron(C);
	else if (Item == TEXT("salt")) Salt(C);
	else if (Ore(C, Item)) {}
	else if (Item == TEXT("elk_antler"))
	{
		Antler(C, FVector(0.f, 0.f, 12.f), C.U(0.f, 360.f), 1.f);
	}
	else if (Item == TEXT("thorns"))
	{
		// A bramble: leaves low down, long canes arched out of them, hooked all along.
		for (int32 i = 0; i < 3; ++i) C.Scan(TEXT("forest_hazel"), int32(C.Seed % 5) + i, TEXT("bramble"), FRotator(0.f, 120.f * i, 0.f).Vector() * 34.f, C.U(60.f, 84.f), C.U(0.f, 360.f));
		for (int32 i = 0; i < 13; ++i)
		{
			const FVector Out = FRotator(0.f, 27.7f * i + C.U(-12.f, 12.f), 0.f).Vector(), Foot = Out * C.U(4.f, 26.f), Side(-Out.Y, Out.X, 0.f);
			const float L = C.U(92.f, 150.f), H = C.U(70.f, 128.f), Bend = C.U(-24.f, 24.f), W = C.U(1.9f, 3.1f);
			const auto At = [&](float T) { return Foot + Out * L * T + Side * Bend * T * T + FVector(0, 0, H * FMath::Sin(PI * FMath::Min(1.f, T * 0.88f))); };
			const FSurf Cane = FSurf::Cloth((i % 3 ? Rgb(112, 52, 46) : Rgb(104, 104, 58)) * C.U(0.34f, 0.5f)), Hook = FSurf::Glaze(Rgb(176, 122, 92) * 0.5f, 0.4f);
			for (int32 s = 0; s < 9; ++s)
			{
				const FVector P = At(s / 9.f), Q = At((s + 1.12f) / 9.f), D = (Q - P).GetSafeNormal();
				C.K.Rod(Cane, P, Q, W * (1.f - 0.07f * s));
				for (int32 h = 0; h < 2; ++h)
				{
					const FVector N = FQuat(D, C.U(0.f, 2.f * PI)).RotateVector(FVector::CrossProduct(D, Side).GetSafeNormal());
					C.K.Spike(Hook, FMath::Lerp(P, Q, 0.25f + 0.5f * h) + N * W * 0.35f, N - D * 0.55f, 1.7f, C.U(3.6f, 6.f));
				}
				if (s > 2 && s % 2) for (int32 l = -1; l <= 1; ++l) C.Leaf(FSurf::Cloth(Rgb(82, 116, 54) * C.U(0.34f, 0.5f)), P, FMath::RadiansToDegrees(FMath::Atan2(float(Out.Y), float(Out.X))) + 90.f * (s % 4 == 1 ? 1.f : -1.f) + 48.f * l, l ? 9.f : 12.f, l ? 5.4f : 7.4f, 3.f, 12.f);
			}
		}
	}
	else if (Item == TEXT("idunn_apple"))
	{
		// A small old apple tree, its golden apples hanging, a few in the grass.
		C.Scan(TEXT("forest_oak"), 1, TEXT("hawthorn"), FVector(0, 0, -12.f), 470.f, C.U(0.f, 360.f));
		const FLinearColor Gold = Rgb(236, 170, 40) * 0.8f;
		for (int32 i = 0; i < 26; ++i)
		{
			const float A = C.U(0.f, 2.f * PI), Z = C.U(180.f, 360.f), D = C.U(0.55f, 0.9f) * 150.f * FMath::Sqrt(FMath::Max(0.05f, 1.f - FMath::Square((Z - 270.f) / 140.f)));
			FSurf Ap = FSurf::Glaze(Gold * C.U(0.8f, 1.1f), 0.28f);
			Ap.Glow = 0.05f;
			C.K.Add(Ap, FVector(9.5f, 9.5f, 8.8f), FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, Z), FRotator(C.U(-20.f, 20.f), 0.f, C.U(-20.f, 20.f)), EWRLookMesh::Sphere);
		}
		Berries(Gold, 7, 150.f, 3.f, 5.f, 9.f);
	}
	else if (Item == TEXT("windflax"))
	{
		// Flax in flower: thin stems all blown one way, sky-blue flowers over them.
		for (int32 i = 0; i < 5; ++i) C.Own(FString::Printf(TEXT("Marram_%c"), TEXT("ABC")[(Seed + i) % 3]), FRotator(0.f, 72.f * i, 0.f).Vector() * (i ? C.U(20.f, 55.f) : 0.f), C.U(80.f, 105.f), C.U(-25.f, 25.f));
		for (int32 i = 0; i < 34; ++i)
		{
			const FVector P(C.U(-70.f, 70.f), C.U(-70.f, 70.f), C.U(62.f, 98.f));
			const float S = C.U(4.5f, 6.5f);
			C.K.Rod(FSurf::Cloth(Rgb(112, 132, 84) * 0.4f), FVector(P.X * 0.7f, P.Y * 0.7f, 0.f), P, 0.7f);
			for (int32 p = 0; p < 5; ++p) C.Leaf(FSurf::Cloth(Rgb(116, 158, 226) * 0.75f), P, 72.f * p, S * 0.95f, S * 0.8f, S * 0.3f, 14.f);
			C.K.Add(FSurf::Cloth(Rgb(236, 214, 120) * 0.7f), FVector(1.8f), P + FVector(0, 0, 0.8f), FRotator::ZeroRotator, EWRLookMesh::Sphere);
		}
	}
	else if (Item == TEXT("cloudberry"))
	{
		// Low leaves in the moss, a berry like a small orange cloud on each stem.
		C.K.Add(FSurf::Moss(Rgb(96, 108, 58) * 0.35f), FVector(130.f, 110.f, 14.f), FVector(0, 0, 3.f), FRotator(0.f, C.U(0.f, 360.f), 0.f), EWRLookMesh::MossPad);
		for (int32 i = 0; i < 26; ++i)
		{
			const float A = C.U(0.f, 2.f * PI), D = 58.f * FMath::Sqrt(C.R.FRand()), Z = C.U(13.f, 22.f), S = C.U(11.f, 17.f);
			const FVector P(FMath::Cos(A) * D, FMath::Sin(A) * D, Z);
			C.K.Rod(FSurf::Cloth(Rgb(92, 112, 58) * 0.35f), FVector(P.X * 0.92f, P.Y * 0.92f, 4.f), P, 0.8f);
			for (int32 l = 0; l < 5; ++l) C.Leaf(FSurf::Cloth(Rgb(94, 124, 62) * C.U(0.35f, 0.55f)), P, 72.f * l + A * 57.f, S * 0.8f, S * 0.62f, S * 0.2f, C.U(2.f, 18.f));
			if (i % 2) continue;
			const FVector B = P + FVector(C.U(-2.f, 2.f), C.U(-2.f, 2.f), C.U(6.f, 10.f));
			C.K.Rod(FSurf::Cloth(Rgb(120, 70, 50) * 0.4f), P, B, 0.6f);
			for (int32 d = 0; d < 7; ++d) C.K.Add(FSurf::Glaze(Rgb(244, 150, 52) * C.U(0.7f, 0.9f), 0.3f), FVector(3.3f), B + (d ? FRotator(-18.f + 40.f * (d % 2), 60.f * d, 0.f).Vector() * 2.1f : FVector(0, 0, 1.9f)), FRotator::ZeroRotator, EWRLookMesh::Sphere);
		}
	}
	else if (Item == TEXT("cloudpine"))
	{
		C.Own(FString::Printf(TEXT("WindPine_%c"), C.Abc()), FVector(0, 0, -20.f), C.U(480.f, 640.f), C.U(-20.f, 20.f));
	}
	else if (Item == TEXT("driftwood"))
	{
		C.Gen(*FString::Printf(TEXT("SM_Driftwood_%c"), C.Abc()), FSurf::Wood(FLinearColor(0.34f, 0.31f, 0.27f)), FVector(0, 0, -4.f), 220.f, FRotator(0.f, C.U(0.f, 360.f), 0.f), FVector(1.f), true);
		for (int32 i = 0; i < 6; ++i)
		{
			const FVector D = FRotator(C.U(-6.f, 10.f), 57.f * i, 0.f).Vector() * C.U(26.f, 60.f), P(C.U(-40.f, 40.f), C.U(-40.f, 40.f), C.U(4.f, 12.f));
			C.K.Rod(FSurf::Wood(Rgb(176, 164, 146) * C.U(0.38f, 0.5f)), P - D, P + D, C.U(4.f, 9.f));
		}
	}
	if (Blocks.Num() > 0) FWRBuildLook::Spawn(Node, Root, Blocks, FLinearColor(0.2f, 0.18f, 0.15f), false);
	return true;
}

#if !UE_BUILD_SHIPPING
/** wr.NodeRack <metres off> <metres apart> <item ...>: gathering nodes of these items stood in a row on the ground before the
 *  camera, to see their looks. No items: clears it. */
static FAutoConsoleCommandWithWorldAndArgs GWRNodeRack(TEXT("wr.NodeRack"), TEXT("Stand gathering nodes in a row before the camera"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic([](const TArray<FString>& Args, UWorld* World)
{
	static TArray<TWeakObjectPtr<AActor>> Stood;
	for (const TWeakObjectPtr<AActor>& A : Stood) if (A.IsValid()) A->Destroy();
	Stood.Reset();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC || Args.Num() < 3) return;
	FVector Eye; FRotator Look;
	PC->GetPlayerViewPoint(Eye, Look);
	const FVector Ahead = FRotator(0.f, Look.Yaw, 0.f).Vector(), Right(-Ahead.Y, Ahead.X, 0.f);
	const float Off = FCString::Atof(*Args[0]) * 100.f, Apart = FCString::Atof(*Args[1]) * 100.f;
	const int32 N = Args.Num() - 2;
	for (int32 i = 0; i < N; ++i)
	{
		FVector At = Eye + Ahead * Off + Right * ((i - (N - 1) * 0.5f) * Apart);
		At.Z = WRLand::GroundZAt(At, float(Eye.Z) - 160.f);
		const FTransform Tr(FRotator(0.f, 40.f * i, 0.f), At);
		AWRResourceNode* Node = World->SpawnActorDeferred<AWRResourceNode>(AWRResourceNode::StaticClass(), Tr, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Node) continue;
		Node->ItemId = FName(*Args[i + 2]);
		Node->FinishSpawning(Tr);
		Stood.Add(Node);
	}
}));
#endif
