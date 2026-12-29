#pragma once

// The Ancient forest's scenery kit (shared by WRForestScenery*.cpp): the forest palette and FBuild, one site's build in
// the actor's local space (day and night blocks, one code mesh, collision boxes, tree kit meshes, night lights) with the
// shared pieces (tōrō, antler, hulder post, cottage, Grovekin round house, canopy deck, walkway). Private to the
// scenery files; every free function is inline (unity builds join the files).

#include "CoreMinimal.h"
#include "WRForestWorld.h"
#include "Wildreach.h"
#include "WRBuildLook.h"
#include "WRBuildLookKit.h"
#include "WRFx.h"
#include "WRToolMesh.h"
#include "WRTreeKit.h"
#include "WRForestArt.h"
#include "WRLand.h"
#include "WRRoundIsland.h"
#include "WRTuning.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UObject/Package.h"

namespace WRForestLook
{
	using FSurf = WRLookKit::FSurf;
	using FKit = WRLookKit::FKit;

	inline FLinearColor Rgb(uint8 R, uint8 G, uint8 B) { return FLinearColor(FColor(R, G, B)); }

	// Surfaces (linear colour, dimmed as the build kit's tinted blocks want it).
	inline FSurf Bark(float K = 1.f) { return FSurf::Bark(Rgb(74, 58, 42) * 0.55f * K); }
	inline FSurf BeechBark(float K = 1.f) { return FSurf::Bark(Rgb(168, 164, 154) * 0.5f * K); }
	inline FSurf Timber(float K = 1.f) { return FSurf::Wood(Rgb(90, 70, 54) * 0.45f * K); }
	inline FSurf Plank(float K = 1.f) { return FSurf::Wood(Rgb(140, 112, 80) * 0.42f * K); }
	inline FSurf Carved(float K = 1.f) { return FSurf::Wood(Rgb(176, 140, 96) * 0.5f * K); }
	inline FSurf Rope() { return FSurf::Cloth(Rgb(156, 132, 96) * 0.5f); }
	inline FSurf Straw() { return FSurf::Cloth(Rgb(201, 168, 90) * 0.5f); }
	inline FSurf Iron() { return FSurf::Steel(FLinearColor(0.035f, 0.033f, 0.032f), 0.65f); }
	inline FSurf Bronze() { return FSurf::Steel(Rgb(140, 106, 58) * 0.6f, 0.5f); }
	inline FSurf OldStone(float K = 1.f) { return FSurf::Stone(Rgb(138, 132, 120) * 0.55f * K, 0.92f); }
	inline FSurf Basalt(float K = 1.f) { return FSurf::Stone(Rgb(52, 54, 58) * 0.7f * K, 0.88f); }
	// (11-25: muted toward the scanned forest's mosses; as they were, a slab of moss in the sun read as a lime board)
	inline FSurf Moss(float K = 1.f) { return FSurf::Moss(Rgb(80, 102, 52) * 0.4f * K); }
	inline FSurf DeepMoss(float K = 1.f) { return FSurf::Moss(Rgb(48, 58, 34) * 0.46f * K); }
	inline FSurf Turf() { return FSurf::Moss(Rgb(74, 90, 48) * 0.42f); }
	inline FSurf Earth(float K = 1.f) { return FSurf::Cloth(Rgb(74, 56, 40) * 0.42f * K); }
	inline FSurf Sand() { return FSurf::Stone(Rgb(196, 178, 140) * 0.6f, 0.95f); }
	// (12-28: real layered straw and limewashed daub; they were flat mustard cloth and, on a wall's size, white masonry)
	inline FSurf Thatch() { return FSurf::Cloth(Rgb(128, 110, 80) * 0.62f).WithPattern(WRLookPattern::Thatch); }
	inline FSurf Daub() { return FSurf::Stone(Rgb(206, 194, 170) * 0.6f, 0.95f).WithPattern(WRLookPattern::Plaster); }
	inline FSurf Clay() { return FSurf::Stone(Rgb(150, 96, 62) * 0.5f, 0.9f); }
	inline FSurf BoneS() { return FSurf::Stone(Rgb(216, 210, 196) * 0.7f, 0.8f); }
	inline FSurf Black(float K = 1.f) { return FSurf::Wood(Rgb(30, 26, 22) * 0.6f * K); }
	inline FSurf Canvas(float K = 1.f) { return FSurf::Cloth(Rgb(190, 178, 150) * 0.45f * K); }
	inline FSurf Hide(float K = 1.f) { return FSurf::Cloth(Rgb(120, 86, 56) * 0.45f * K); }
	inline FSurf Blood() { return FSurf::Glaze(Rgb(70, 10, 8) * 0.5f, 0.4f); }
	inline FSurf Water() { return FSurf::Glaze(Rgb(60, 92, 104) * 0.45f, 0.05f); }
	inline FSurf Salt() { return FSurf::Stone(Rgb(232, 228, 220) * 0.8f, 0.7f); }
	inline FSurf Leaf(float K = 1.f) { return FSurf::Cloth(Rgb(78, 122, 58) * 0.45f * K); }
	inline FSurf Amber(float Glow) { return FSurf::Lit(Rgb(208, 138, 30) * 0.6f, Glow); }
	inline FSurf Foxfire(float Glow) { return FSurf::Lit(Rgb(127, 224, 122) * 0.55f, Glow); }
	inline FSurf Window(float Glow) { return FSurf::Lit(FLinearColor(1.f, 0.62f, 0.28f), Glow); }
	inline FSurf Violet(float Glow) { return FSurf::Lit(Rgb(138, 107, 176) * 0.7f, Glow); }
	inline FSurf Crystal() { FSurf S = FSurf::Glass(Rgb(150, 120, 200) * 0.5f, 0.15f); return S; }

	// Code-mesh colours (vertex colour on M_HeldTool).
	inline FLinearColor BarkC() { return Rgb(74, 58, 42) * 0.55f; }
	inline FLinearColor RootC() { return Rgb(90, 74, 58) * 0.5f; }
	inline FLinearColor BlackC() { return Rgb(30, 26, 22) * 0.6f; }
	inline FLinearColor MossC() { return Rgb(94, 140, 49) * 0.42f; }
	inline FLinearColor BoneC() { return Rgb(216, 210, 196) * 0.7f; }
	inline FLinearColor RopeC() { return Rgb(156, 132, 96) * 0.5f; }
	inline FLinearColor PaleWoodC() { return Rgb(176, 140, 96) * 0.5f; }
	inline FLinearColor BeechC() { return Rgb(168, 164, 154) * 0.5f; }

	inline UStaticMesh* RockMesh(int32 i)
	{
		static const TCHAR* Names[] = { TEXT("01A"), TEXT("02A"), TEXT("05A"), TEXT("08A"), TEXT("09A"), TEXT("12A") };
		const TCHAR* Nm = Names[((i % 6) + 6) % 6];
		return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/SimpleRocks/3D_Assets/Meshes/Rocks/SM_SimpleRock_%s.SM_SimpleRock_%s"), Nm, Nm));
	}

	/** A catenary-ish sag between two points (cosh is close enough to a parabola at a rope's sag). */
	inline FVector Sag(const FVector& A, const FVector& B, float T, float Depth)
	{
		return FMath::Lerp(A, B, T) - FVector(0, 0, 4.f * Depth * T * (1.f - T));
	}

	/** A parabolic arch from A to B rising Height over the chord. */
	inline FVector Arch(const FVector& A, const FVector& B, float T, float Height)
	{
		return FMath::Lerp(A, B, T) + FVector(0, 0, 4.f * Height * T * (1.f - T));
	}

	/**
	 * One site's build: day blocks (K), night-only blocks (N: they show at night only), one code mesh (M) for the
	 * organic parts, collision boxes, tree kit meshes, night lights. Everything in the actor's local space.
	 */
	struct FBuild
	{
		AWRForestScenery* Act;
		const FTransform T;
		TArray<FWRLookBlock> Day;
		TArray<FWRLookBlock> Night;
		FKit K;
		FKit N;
		FWRToolMesh M;
		/** Living wood grown by hand (the house-trees' fused trunks): drawn in the kit's scanned bark on the round island
		 *  (WRTreeKit::ScanBarkMaterial; as M elsewhere). Build into it by swapping it with M round the parts. */
		FWRToolMesh MB;
		/** Thin cloth the light shines through (kites, banners against the sky): both its sides written, M_LitCloth. */
		FWRToolMesh MC;
		bool bServer;
		int32 Seed;
		float Cull;
		/** The forest's scanned moss clumps laid over moss roofs and slabs (MossOver), one instanced part a clump. */
		TMap<UStaticMesh*, UInstancedStaticMeshComponent*> MossParts;
		/** Generated shapes (/Game/Art/Gen/<name>, make_meshes.py) in the look kit's own material, drawn in Finish: one
		 *  instanced part a shape. */
		struct FShape { FTransform T; FSurf S; float Grain; };
		TMap<FName, TArray<FShape>> Shapes;
		/** A shape at At (local), turned Rot, its own size times Scale. Grain: the shape's axis its pattern runs along (0 X,
		 *  1 Y, 2 Z). Collision is the caller's boxes. */
		void Shape(const TCHAR* Name, const FSurf& S, const FVector& At, const FRotator& Rot, const FVector& Scale = FVector(1.f), float Grain = 0.f)
		{
			if (!bServer) Shapes.FindOrAdd(FName(Name)).Add({ FTransform(Rot, At, Scale), S, Grain });
		}
		/** Instances of a shape at Ts (local to InAct), Where[i] the part and index Ts[i] went to. The mirrored ones (a left
		 *  rib from the right one's mesh) are a part of their own, turned over itself: an instance mirrored in an unmirrored
		 *  part draws inside out, its lit side black (12-28: half of every giant's rib cage). */
		static void ShapeParts(AActor* InAct, UStaticMesh* Mesh, UMaterialInterface* Mat, const TArray<FTransform>& Ts, float InCull,
			TArray<TPair<UInstancedStaticMeshComponent*, int32>>& Where)
		{
			Where.SetNum(Ts.Num());
			for (const bool bMirror : { false, true })
			{
				TArray<FTransform> In;
				TArray<int32> From;
				for (int32 i = 0; i < Ts.Num(); ++i)
				{
					const FVector S = Ts[i].GetScale3D();
					if ((S.X * S.Y * S.Z < 0.) != bMirror) continue;
					In.Add(bMirror ? FTransform(Ts[i].ToMatrixWithScale() * FScaleMatrix(FVector(1., -1., 1.))) : Ts[i]);
					From.Add(i);
				}
				if (In.Num() == 0) continue;
				UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(InAct);
				C->SetStaticMesh(Mesh);
				C->SetMaterial(0, Mat);
				C->SetupAttachment(InAct->GetRootComponent());
				if (bMirror) C->SetRelativeScale3D(FVector(1., -1., 1.));
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				C->SetGenerateOverlapEvents(false);
				C->SetCanEverAffectNavigation(false);
				C->SetNumCustomDataFloats(10);
				if (InCull > 0.f) C->SetCullDistances(0, int32(InCull));
				C->RegisterComponent();
				C->AddInstances(In, false, false, false);
				for (int32 k = 0; k < From.Num(); ++k) Where[From[k]] = TPair<UInstancedStaticMeshComponent*, int32>(C, k);
			}
		}
		void DrawShapes()
		{
			UMaterialInterface* Tinted = FWRBuildLook::Material(EWRLookMat::Tinted);
			for (const TPair<FName, TArray<FShape>>& G : Shapes)
			{
				const FString Nm = G.Key.ToString();
				UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Art/Gen/%s.%s"), *Nm, *Nm));
				if (!Mesh || !Tinted) continue;
				TArray<FTransform> Ts;
				for (const FShape& P : G.Value) Ts.Add(P.T);
				TArray<TPair<UInstancedStaticMeshComponent*, int32>> Where;
				ShapeParts(Act, Mesh, Tinted, Ts, Cull, Where);
				for (int32 k = 0; k < G.Value.Num(); ++k)
				{
					const FShape& P = G.Value[k];
					const FVector L = P.Grain < 0.5f ? FVector::XAxisVector : P.Grain < 1.5f ? FVector::YAxisVector : FVector::ZAxisVector;
					const FVector D = T.TransformVectorNoScale(P.T.GetRotation().RotateVector(L)).GetAbs();
					const float Axis = D.Z > 0.7f ? 2.f : D.X >= D.Y ? 0.f : 1.f;
					const float Data[10] = { FWRBuildLook::Hash01(T.TransformPosition(P.T.GetLocation()), 17), Axis, 1.f, P.S.Color.R, P.S.Color.G, P.S.Color.B, P.S.Metal, P.S.Rough, P.S.Glow, P.S.Pattern };
					Where[k].Key->SetCustomData(Where[k].Value, Data, k == G.Value.Num() - 1);
				}
			}
			Shapes.Reset();
		}

		explicit FBuild(AWRForestScenery* InA, float InCull)
			: Act(InA), T(InA->GetActorTransform()), K(T, Day), N(T, Night), bServer(InA->GetNetMode() == NM_DedicatedServer),
			  Seed(int32(GetTypeHash(InA->GetActorLocation().GridSnap(10.f).ToString()) % 997u)), Cull(InCull) {}

		/** The ground under a local XY, as a local Z (pieces sit on uneven ground, or on a platform or log the forest built
		 *  before them). Only the land and the forest's own scenery count (WRForestShape::GroundZ), so a server that already
		 *  has a shrine or a cave there builds the same collision as a client that hasn't. */
		float G(float X, float Y, float Fallback = 0.f) const
		{
			const FVector W = T.TransformPosition(FVector(X, Y, 0.f));
			constexpr float NoGround = -1.0e9f;
			const float Zw = WRForestShape::GroundZ(Act->GetWorld(), W, 4000.f, 8000.f, NoGround, true, Act);
			if (Zw <= NoGround * 0.5f) return Fallback;
			return float(T.InverseTransformPosition(FVector(W.X, W.Y, Zw)).Z);
		}
		FVector At(float X, float Y, float Lift = 0.f) const { return FVector(X, Y, G(X, Y) + Lift); }
		/** A world point in local space. */
		FVector Local(const FVector& World) const { return T.InverseTransformPosition(World); }
		float Rand(int32 Salt) const { return FMath::Frac(FMath::Sin(float(Seed * 131 + Salt * 977)) * 43758.5453f); }

		UBoxComponent* Box(const FVector& Centre, const FVector& Half, const FRotator& Rot = FRotator::ZeroRotator)
		{
			UBoxComponent* B = NewObject<UBoxComponent>(Act);
			B->SetupAttachment(Act->GetRootComponent());
			B->SetBoxExtent(Half.ComponentMax(FVector(2.f)));
			B->SetRelativeLocation(Centre);
			B->SetRelativeRotation(Rot);
			B->SetCollisionProfileName(TEXT("BlockAll"));
			B->SetCanEverAffectNavigation(false);
			B->RegisterComponent();
			return B;
		}
		/** A box along a segment (a beam, a deck span, a root you can walk on): Half = (half width, half height). */
		UBoxComponent* SegBox(const FVector& P0, const FVector& P1, float HalfW, float HalfH)
		{
			const FVector D = P1 - P0;
			const float L = D.Size();
			if (L < 1.f) return nullptr;
			return Box((P0 + P1) * 0.5f, FVector(L * 0.5f, HalfW, HalfH), D.Rotation());
		}

		/** A tree kit mesh grown to Height, its base at Base, turned by Rot. CollideH > 0: a trunk box that tall. On the round
		 *  island a species the forest has scans of is drawn as one of them (the kit's low-poly leaves stood out bright lime
		 *  among the scans), unless something is fitted to the kit's own trunk (bKitShape, or a ForcedR: a house round it, a
		 *  hive in it, claw marks on it). */
		UStaticMeshComponent* Tree(FName Species, int32 Var, const FVector& Base, float Height, const FRotator& Rot = FRotator::ZeroRotator, float CollideH = -1.f, float ForcedR = 0.f, bool bKitShape = false)
		{
			const float Ref = FMath::Max(1.f, WRTreeKit::ReferenceHeight(Species));
			const float Sc = Height / Ref;
			const float R = ForcedR > 0.f ? ForcedR : WRTreeKit::ReferenceRadius(Species) * Sc;
			const float H = CollideH < 0.f ? FMath::Min(Height * 0.45f, 2500.f) : CollideH;
			if (H > 0.f && R > 4.f) Box(Base + Rot.RotateVector(FVector(0, 0, H * 0.5f)), FVector(R * 0.78f, R * 0.78f, H * 0.5f), Rot);
			if (bServer) return nullptr;
			static const FName Scanned[] = { TEXT("oak"), TEXT("beech"), TEXT("lime"), TEXT("ash"), TEXT("alder"), TEXT("holly"), TEXT("hazel"), TEXT("sapling"), TEXT("fern") };
			if (!bKitShape && ForcedR <= 0.f && WRLand::OwnLandMap() && MakeArrayView(Scanned).Contains(Species))
			{
				const WRForestArt::FKind* Art = WRForestArt::Find(TEXT("forest_") + Species.ToString());
				if (Art && Art->Meshes.Num() > 0)
				{
					const WRForestArt::FMesh& Fm = Art->Meshes[FMath::Abs(Var + int32(Base.X * 0.013f + Base.Y * 0.029f)) % Art->Meshes.Num()];
					if (UStaticMesh* Scan = LoadObject<UStaticMesh>(nullptr, *Fm.Path))
					{
						UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Act);
						C->SetStaticMesh(Scan);
						WRForestArt::ApplyMaterials(C, Fm);
						C->SetupAttachment(Act->GetRootComponent());
						C->SetRelativeTransform(WRForestArt::Place(*Art, Fm, Base, Rot.Yaw, Sc, Ref));
						C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
						C->SetCanEverAffectNavigation(false);
						C->SetCastShadow(Art->bShadow);
						C->SetCullDistance(Cull);
						C->RegisterComponent();
						return C;
					}
				}
			}
			UStaticMesh* Mesh = WRTreeKit::Mesh(GetTransientPackage(), Species, Var);
			if (!Mesh) return nullptr;
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Act);
			C->SetStaticMesh(Mesh);
			C->SetupAttachment(Act->GetRootComponent());
			C->SetRelativeLocation(Base);
			C->SetRelativeRotation(Rot);
			C->SetRelativeScale3D(FVector(Sc));
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCanEverAffectNavigation(false);
			C->SetCullDistance(Cull);
			C->RegisterComponent();
			if (WRLand::OwnLandMap() && Height <= 4500.f) ScanCrown(C, Species, Var, Base, Rot, Sc);
			else if (WRLand::OwnLandMap()) WRForestArt::GiantCrown(Act, Act->GetRootComponent(), C, Species, Var, C->GetComponentTransform());
			return C;
		}

		/** The round island: a kit tree kept for its trunk (bent, built round) wears scanned leaves: its own leaf cards
		 *  hidden (they read as low-poly paper among the scans, bright lime), the hornbeams' leaf masses (their trunks
		 *  hidden) heaped through the box its leaves filled, one to three along its longest side. Without the Electric
		 *  Dreams kit the kit's own leaves stay. */
		void ScanCrown(UStaticMeshComponent* Kit, FName Species, int32 Var, const FVector& Base, const FRotator& Rot, float Sc)
		{
			const FBox Box = WRTreeKit::CrownBox(Species, Var);
			UMaterialInterface* HiddenM = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Hidden.M_Hidden"));
			if (!Box.IsValid || !HiddenM || !LeafMassMesh(Var)) return;
			Kit->SetMaterial(1, HiddenM);   // the kit's leaf section (WRTreeKit SLeaf)
			const FVector E = Box.GetExtent() * Sc, Mid = Box.GetCenter() * Sc;
			const float Wd = 2.f * FMath::Max(80.f, float(FMath::Min(E.X, E.Y)));
			const FVector Axis = E.Z > FMath::Max(E.X, E.Y) ? FVector::UpVector : E.X >= E.Y ? FVector::ForwardVector : FVector::RightVector;
			const float Len = 2.f * float(FVector::DotProduct(E, Axis));
			const int32 Masses = FMath::Clamp(FMath::RoundToInt(Len / Wd), 1, 3);
			for (int32 i = 0; i < Masses; ++i)
			{
				LeafMass(Base + Rot.RotateVector(Mid + Axis * (Len * ((i + 0.5f) / Masses - 0.5f))), Wd * 1.15f, Rot.Yaw + 97.f * (i + Var), Var + i);
			}
		}

		/** The round island: the forest's scanned moss clumps (forest_moss) grown over the top face of a moss slab (Centre,
		 *  half sizes Half, turned Rot; all local), one every Spacing cm, tipped to its slope. A flat green slab read as a
		 *  painted board, a hut's roof as a green plastic cone. Without the kit, nothing. */
		void MossOver(const FVector& Centre, const FVector& Half, const FRotator& Rot, float Spacing, int32 Salt)
		{
			if (bServer || !WRLand::OwnLandMap()) return;
			const WRForestArt::FKind* Art = WRForestArt::Find(TEXT("forest_moss"));
			if (!Art || Art->Meshes.Num() == 0) return;
			const FQuat Q = Rot.Quaternion();
			const int32 NX = FMath::Max(1, FMath::RoundToInt(2.f * float(Half.X) / Spacing)), NY = FMath::Max(1, FMath::RoundToInt(2.f * float(Half.Y) / Spacing));
			for (int32 i = 0; i < NX; ++i) for (int32 j = 0; j < NY; ++j)
			{
				const int32 Sx = Salt * 131 + i * 17 + j * 7;
				const WRForestArt::FMesh& Fm = Art->Meshes[FMath::Abs(Sx) % Art->Meshes.Num()];
				UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Fm.Path);
				if (!Mesh) return;
				UInstancedStaticMeshComponent*& Part = MossParts.FindOrAdd(Mesh);
				if (!Part)
				{
					Part = NewObject<UInstancedStaticMeshComponent>(Act);
					Part->SetStaticMesh(Mesh);
					WRForestArt::ApplyMaterials(Part, Fm);
					Part->SetupAttachment(Act->GetRootComponent());
					Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					Part->SetCanEverAffectNavigation(false);
					Part->SetCastShadow(false);
					Part->SetCullDistances(0, int32(FMath::Max(Cull, 6000.f)));
					Part->RegisterComponent();
				}
				// (each in its own cell of the face, jittered)
				const FVector L(float(Half.X) * (-1.f + (2.f * i + 0.4f + 1.2f * Rand(Sx)) / NX), float(Half.Y) * (-1.f + (2.f * j + 0.4f + 1.2f * Rand(Sx + 3)) / NY), float(Half.Z) - 4.f);
				const FQuat Turn = Q * FQuat(FVector::UpVector, 2.f * PI * Rand(Sx + 5));
				Part->AddInstance(FTransform(Turn, Centre + Q.RotateVector(L), FVector(1.1f + 0.9f * Rand(Sx + 9))));
			}
		}

		/** One of the hornbeams' crowns, its trunk hidden (Electric Dreams kit; null without it). */
		UStaticMesh* LeafMassMesh(int32 Var) const
		{
			static const TCHAR* Names[] = { TEXT("Forest_02"), TEXT("Forest_08"), TEXT("Forest_01") };
			const TCHAR* Name = Names[FMath::Abs(Var) % UE_ARRAY_COUNT(Names)];
			return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Megascans/3D_Plants/EuropeanHornbeam/Geometry/SimpleWind/SM_EuropeanHornbeam_%s.SM_EuropeanHornbeam_%s"), Name, Name));
		}

		/** A scanned leaf mass (a hornbeam's crown, its trunk hidden) Width across, its leaves' middle at Mid (local),
		 *  turned Yaw. False without the kit (draw your own leaves then). */
		bool LeafMass(const FVector& Mid, float Width, float Yaw, int32 Var)
		{
			UStaticMesh* Mass = LeafMassMesh(Var);
			UMaterialInterface* HiddenM = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Hidden.M_Hidden"));
			if (bServer || !Mass || !HiddenM) return false;
			const FBox Mb = Mass->GetBoundingBox();
			const float MW = float(FMath::Max(Mb.Max.X - Mb.Min.X, Mb.Max.Y - Mb.Min.Y)), MH = float(Mb.Max.Z - Mb.Min.Z);
			if (MW < 1.f || MH < 1.f) return false;
			const float S = Width / MW;
			UStaticMeshComponent* Lm = NewObject<UStaticMeshComponent>(Act);
			Lm->SetStaticMesh(Mass);
			WRForestArt::ApplyMaterials(Lm, WRForestArt::FMesh());
			for (int32 Slot = 0; Slot < Lm->GetNumMaterials(); ++Slot)
			{
				if (UMaterialInterface* Mi = Lm->GetMaterial(Slot); !Mi || !Mi->GetPathName().Contains(TEXT("TwoSided"))) Lm->SetMaterial(Slot, HiddenM);
			}
			Lm->SetupAttachment(Act->GetRootComponent());
			// (the scan's leaves are its top two-thirds: their middle ~0.62 of its height over its foot)
			Lm->SetRelativeLocation(Mid - FVector(0, 0, 0.62f * MH * S));
			Lm->SetRelativeRotation(FRotator(0.f, Yaw, 0.f));
			Lm->SetRelativeScale3D(FVector(S));
			Lm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Lm->SetCanEverAffectNavigation(false);
			Lm->SetCullDistance(Cull);
			Lm->RegisterComponent();
			return true;
		}
		/** A rotten log shot through with foxfire, its axis P0..P1, R thick: torn ends, moss, glowing cracks and little caps (by night). */
		void RottenLog(const FVector& P0, const FVector& P1, float R, int32 Salt);
		/** A log of the kit lying from P0 (root plate) to P1 (broken end), girth Radius. */
		UStaticMeshComponent* Log(FName Species, int32 Var, const FVector& P0, const FVector& P1, float Radius, bool bCollide = true)
		{
			const FVector D = P1 - P0;
			const float L = D.Size();
			if (bCollide) SegBox(P0, P1, Radius * 0.85f, Radius * 0.85f);
			if (bServer || L < 10.f) return nullptr;
			UStaticMesh* Mesh = WRTreeKit::Mesh(GetTransientPackage(), Species, Var);
			if (!Mesh) return nullptr;
			const float Ref = FMath::Max(1.f, WRTreeKit::ReferenceHeight(Species));
			const float RefR = FMath::Max(1.f, WRTreeKit::ReferenceRadius(Species));
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Act);
			C->SetStaticMesh(Mesh);
			C->SetupAttachment(Act->GetRootComponent());
			C->SetRelativeLocation(P0);
			C->SetRelativeRotation(D.Rotation());
			C->SetRelativeScale3D(FVector(L / Ref, Radius / RefR, Radius / RefR));
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCanEverAffectNavigation(false);
			C->SetCullDistance(Cull);
			C->RegisterComponent();
			// (the round island: a nurse log's saplings wear scanned leaf masses along it, as ScanCrown; their kit leaves
			// read as lime paper)
			const FBox Box = WRTreeKit::CrownBox(Species, Var);
			UMaterialInterface* HiddenM = Box.IsValid && WRLand::OwnLandMap() ? LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Hidden.M_Hidden")) : nullptr;
			if (HiddenM && LeafMassMesh(Var))
			{
				const FTransform T0(D.Rotation(), P0, C->GetRelativeScale3D());
				const FVector E = Box.GetExtent() * C->GetRelativeScale3D();
				const float Wd = FMath::Max(150.f, 2.f * float(FMath::Min(E.Y, E.Z)));
				const int32 Masses = FMath::Clamp(FMath::RoundToInt(2.f * float(E.X) / Wd), 1, 4);
				C->SetMaterial(1, HiddenM);
				for (int32 i = 0; i < Masses; ++i)
				{
					const FVector Lc = Box.GetCenter() + FVector(Box.GetExtent().X * (2.f * (i + 0.5f) / Masses - 1.f), 0.f, 0.f);
					LeafMass(T0.TransformPosition(Lc), Wd * 1.1f, D.Rotation().Yaw + 61.f * i, Var + i);
				}
			}
			return C;
		}
		/** A boulder of the rock set fitted to Size (cm), its bottom at Base, sunk Sink cm, tinted. */
		UStaticMeshComponent* Rock(int32 Which, const FVector& Size, const FVector& Base, const FRotator& Rot, const FLinearColor& Tint, bool bCollide, float Sink = 15.f)
		{
			UStaticMesh* Mesh = RockMesh(Which + Seed);
			const FRotator R = Rot;
			if (!Mesh)
			{
				if (bCollide) Box(Base + FVector(0, 0, Size.Z * 0.5f - Sink), Size * 0.45f, R);
				return nullptr;
			}
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Act);
			C->SetStaticMesh(Mesh);
			C->SetupAttachment(Act->GetRootComponent());
			const FBox B = Mesh->GetBoundingBox();
			const FVector S = B.GetSize();
			const FVector Scale(Size.X / FMath::Max(1.f, S.X), Size.Y / FMath::Max(1.f, S.Y), Size.Z / FMath::Max(1.f, S.Z));
			C->SetRelativeScale3D(Scale);
			C->SetRelativeRotation(R);
			C->SetRelativeLocation(Base + R.RotateVector(FVector(-B.GetCenter().X * Scale.X, -B.GetCenter().Y * Scale.Y, -B.Min.Z * Scale.Z - Sink)));
			if (!bServer)
			{
				if (UMaterialInterface* Base0 = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Rock.M_Rock")))
				{
					UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base0, Act);
					MID->SetVectorParameterValue(TEXT("Tint"), Tint);
					C->SetMaterial(0, MID);
				}
			}
			C->SetCollisionProfileName(bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
			C->SetCanEverAffectNavigation(false);
			C->SetCullDistance(Cull);
			C->RegisterComponent();
			return C;
		}
		/** A light that burns at night only (StepLights sets it), Power when lit. */
		void Lamp(const FVector& At, const FLinearColor& Colour, float Power, float Radius)
		{
			if (bServer) return;
			UPointLightComponent* L = NewObject<UPointLightComponent>(Act);
			L->SetupAttachment(Act->GetRootComponent());
			L->SetRelativeLocation(At);
			L->SetLightColor(Colour);
			L->SetIntensity(0.f);
			L->SetAttenuationRadius(Radius);
			L->SetCastShadows(false);
			L->RegisterComponent();
			Act->NightLights.Add(L);
			Act->NightPower.Add(Power);
		}
		/** A light that never goes out (a fire in a room). */
		void FireLight(const FVector& Where, const FLinearColor& Colour, float Power, float Radius)
		{
			if (bServer) return;
			UPointLightComponent* L = NewObject<UPointLightComponent>(Act);
			L->SetupAttachment(Act->GetRootComponent());
			L->SetRelativeLocation(Where);
			L->SetLightColor(Colour);
			L->SetIntensity(Power);
			L->SetAttenuationRadius(Radius);
			L->SetCastShadows(false);
			L->MaxDrawDistance = 6000.f;
			L->MaxDistanceFadeRange = 1500.f;
			L->RegisterComponent();
		}
		/** No grass comes up through this floor (its middle, half sizes in cm, turn; local). */
		void Floored(const FVector& Mid, float HalfX, float HalfY, float Yaw)
		{
			if (!bServer) AWRRoundIsland::KeepGrassOff(Act->GetWorld(), FVector2D(T.TransformPosition(Mid)) / 100.f, FVector2D(HalfX, HalfY) / 100.f, float(T.Rotator().Yaw) + Yaw);
		}
		/** A looping effect that runs all the time here (spray, smoke, bees). */
		void Loop(FName Effect, const FVector& At, const FRotator& Rot = FRotator::ZeroRotator, float Scale = 1.f)
		{
			if (bServer) return;
			if (USceneComponent* Fx = WRFx::Attach(Act->GetRootComponent(), Effect, NAME_None, Scale))
			{
				Fx->SetRelativeLocation(At);
				Fx->SetRelativeRotation(Rot);
				Act->Loops.Add(Fx);
			}
		}

		// ---- code-mesh parts ----

		/** A tapered limb (a root, a branch, a rib) from P0 (radius R0) to P1 (R1). */
		void Limb(const FVector& P0, const FVector& P1, float R0, float R1, const FLinearColor& C, int32 Sides = 8, float Rough = 0.88f)
		{
			const FVector D = P1 - P0;
			const float L = D.Size();
			if (L < 1.f) return;
			const FVector Dir = D / L;
			// Each piece starts a little back inside the one before, so a bent root has no crack at its knee.
			const float Back = FMath::Min(R0 * 0.6f, L * 0.3f);
			M.Lathe(P0 - Dir * Back, Dir, L + Back, { FVector(0.f, R0, R0), FVector(0.55f, FMath::Lerp(R0, R1, 0.55f) * 1.04f, FMath::Lerp(R0, R1, 0.55f)), FVector(1.f, R1, R1) }, Sides, C, Rough, 0.f, float(Seed % 50 + 1));
		}
		/** A root along points, tapering R0 -> R1. */
		void Root(const TArray<FVector>& Pts, float R0, float R1, const FLinearColor& C, int32 Sides = 8)
		{
			for (int32 i = 0; i + 1 < Pts.Num(); ++i)
			{
				const float A0 = float(i) / (Pts.Num() - 1), A1 = float(i + 1) / (Pts.Num() - 1);
				Limb(Pts[i], Pts[i + 1], FMath::Lerp(R0, R1, A0), FMath::Lerp(R0, R1, A1), C, Sides);
			}
		}
		/** A rounded lump (an apple, a skull dome, a knot): a lathe sphere, Sides round and Rings from pole to pole (small
		 *  ones need fewer: the Graveyard's ossuary walls hold thousands of skulls). Its poles are left open (0.5 cm). */
		void Ball(const FVector& Centre, float R, const FLinearColor& C, float Rough = 0.8f, float Squash = 1.f, int32 Sides = 10, int32 Rings = 6)
		{
			TArray<FVector> P;
			for (int32 i = 0; i <= Rings; ++i)
			{
				const float A = PI * i / Rings;
				P.Add(FVector(float(i) / Rings, FMath::Max(0.5f, R * FMath::Sin(A)), FMath::Max(0.5f, R * FMath::Sin(A))));
			}
			M.Lathe(Centre - FVector(0, 0, R * Squash), FVector::UpVector, 2.f * R * Squash, P, Sides, C, Rough, 0.f, 0.f, false);
		}
		/** A rope or chain (as rope) between two points with a little sag. */
		void Line(const FVector& P0, const FVector& P1, float R, float SagCm, const FLinearColor& C, int32 Steps = 8)
		{
			TArray<FVector> Pts;
			for (int32 i = 0; i <= Steps; ++i) Pts.Add(Sag(P0, P1, float(i) / Steps, SagCm));
			M.Tube(Pts, R, 6, C, 0.95f);
		}

		/** A cloth tied at its four corners (A-B one edge, D-C the one across): it hangs in the middle, its edges drawn in
		 *  between the ties, a darker hem round it, the light through it (12-28; it was one flat board). */
		void TiedCloth(const FVector& A, const FVector& Bc, const FVector& C, const FVector& D, float SagCm, const FLinearColor& Col, int32 Salt = 0, const FVector& Belly = FVector::ZeroVector)
		{
			if (bServer) return;
			constexpr int32 Nn = 10;
			const FVector Mid = (A + Bc + C + D) * 0.25f;
			const auto At = [&](int32 u, int32 v)
			{
				const float U = float(u) / Nn, V = float(v) / Nn;
				FVector P = FMath::Lerp(FMath::Lerp(A, Bc, U), FMath::Lerp(D, C, U), V);
				const float Su = 4.f * U * (1.f - U), Sv = 4.f * V * (1.f - V);
				// (each edge pulled in toward the middle, the most halfway between its ties)
				P += (Mid - P) * 0.09f * (Su * FMath::Square(1.f - Sv) + Sv * FMath::Square(1.f - Su));
				P += Belly * (Su * Sv);   // (the wind in it)
				P.Z -= SagCm * (0.62f * Su * Sv + 0.2f * (Su + Sv)) + 2.5f * FMath::Sin(U * 17.f + Salt) * FMath::Sin(V * 13.f + Salt * 2.f);
				return P;
			};
			const FVector2D Uv(0.f, 0.f);
			for (int32 v = 0; v < Nn; ++v) for (int32 u = 0; u < Nn; ++u)
			{
				const bool bHem = u == 0 || v == 0 || u == Nn - 1 || v == Nn - 1;
				const FColor Dyed = FWRToolMesh::Pack(Col * ((bHem ? 0.8f : 1.f) * (0.93f + 0.12f * Rand(Salt * 37 + u * 11 + v * 23))), 0.9f);
				const FVector P00 = At(u, v), P10 = At(u + 1, v), P01 = At(u, v + 1), P11 = At(u + 1, v + 1);
				MC.Tri(P00, P11, P01, Dyed, Uv, Uv, Uv);
				MC.Tri(P00, P01, P11, Dyed, Uv, Uv, Uv);
				MC.Tri(P00, P10, P11, Dyed, Uv, Uv, Uv);
				MC.Tri(P00, P11, P10, Dyed, Uv, Uv, Uv);
			}
			for (const FVector& Tie : { A, Bc, C, D }) Ball(Tie, 5.f, RopeC(), 0.95f, 1.f, 6, 4);
		}

		/** A screen of dry fronds or reeds between two posts (feet at P0 and P1): two rails lashed to them, blades of every
		 *  height standing in two rows behind and before the rails, some leaning, some broken short. */
		void ReedScreen(const FVector& P0, const FVector& P1, float Height, const FLinearColor& Col, const FLinearColor& Wood, int32 Salt = 0)
		{
			if (bServer) return;
			const FVector Along = P1 - P0;
			const float Len = Along.Size2D();
			if (Len < 20.f) return;
			const FVector Out = FVector::CrossProduct(FVector::UpVector, Along.GetSafeNormal2D());
			for (int32 r = 0; r < 2; ++r)
			{
				const FVector Lift(0, 0, Height * (r ? 0.74f : 0.3f) + 6.f * (Rand(Salt + r) - 0.5f));
				Limb(P0 + Lift - Along * 0.04f, P1 + Lift + Along * 0.04f, 3.4f, 2.8f, Wood, 6);
				Ball(P0 + Lift, 7.f, RopeC(), 0.95f, 0.8f, 7, 4);
			}
			const FVector2D Uv(0.f, 0.f);
			const int32 Blades = FMath::CeilToInt(Len / 5.2f);
			for (int32 i = 0; i < Blades * 2; ++i)
			{
				const float H = [&](int32 k) { return Rand(Salt * 101 + i * 7 + k); }(0), H2 = Rand(Salt * 101 + i * 7 + 1), H3 = Rand(Salt * 101 + i * 7 + 2);
				const bool bFront = i % 2 == 0;
				const FVector Foot = FMath::Lerp(P0, P1, (i * 0.5f + 0.5f * H) / Blades) + Out * (bFront ? 5.f : -5.f) - FVector(0, 0, 8.f);
				const float Tall = Height * (H2 < 0.08f ? 0.55f : 0.86f + 0.3f * H2), Wide = 5.f + 4.f * H3;
				const FVector Lean = Along.GetSafeNormal2D() * (H3 - 0.5f) * 46.f + Out * (bFront ? 1.f : -1.f) * (4.f + 12.f * H);
				const FVector S = Along.GetSafeNormal2D() * Wide + Out * (H - 0.5f) * 5.f;
				const FVector A = Foot - S * 0.7f, Bb = Foot + S * 0.7f, Knee = Foot + FVector(0, 0, Tall * 0.62f) + Lean * 0.45f, Top = Foot + FVector(0, 0, Tall) + Lean;
				const FColor Dry = FWRToolMesh::Pack(Col * (0.62f + 0.62f * H3), 0.95f), Tip = FWRToolMesh::Pack(Col * (0.8f + 0.6f * H3), 0.95f);
				const auto Both = [&](const FVector& X, const FVector& Y, const FVector& Z, const FColor& Cc) { MC.Tri(X, Y, Z, Cc, Uv, Uv, Uv); MC.Tri(X, Z, Y, Cc, Uv, Uv, Uv); };
				Both(A, Bb, Knee + S, Dry);
				Both(A, Knee + S, Knee - S, Dry);
				Both(Knee - S, Knee + S, Top, Tip);
			}
		}

		void Finish(const FLinearColor& Cloth = FLinearColor(0.25f, 0.2f, 0.15f))
		{
			if (bServer) return;
			FWRBuildLook::Spawn(Act, Act->GetRootComponent(), Day, Cloth, false);
			DrawShapes();
			if (Night.Num() > 0)
			{
				Act->NightRoot = NewObject<USceneComponent>(Act);
				Act->NightRoot->SetupAttachment(Act->GetRootComponent());
				Act->NightRoot->RegisterComponent();
				FWRBuildLook::Spawn(Act, Act->NightRoot, Night, Cloth, false);
				Act->NightRoot->SetVisibility(false, true);
			}
			// The code meshes as static meshes built here (12-07, memory: the round island's procedural meshes held 2.6 GB of
			// vertices on the CPU, the scenery's 1.4 GB of it; a static mesh's copy is a fifth the size). perf.freezeLooks 0
			// builds the procedural meshes as before, to compare.
			const bool bFreeze = WRTune(TEXT("perf.freezeLooks"), 1.f) > 0.f;
			const auto Part = [this, bFreeze](const FWRToolMesh& Mesh, UMaterialInterface* Mat)
			{
				if (bFreeze)
				{
					if (UStaticMesh* SM = Mesh.ToStaticMesh(Act, Mat))
					{
						UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Act);
						C->SetMobility(EComponentMobility::Movable);
						C->SetupAttachment(Act->GetRootComponent());
						C->SetStaticMesh(SM);
						C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
						C->SetCanEverAffectNavigation(false);
						C->SetCastShadow(true);
						C->SetCullDistance(Cull);
						C->RegisterComponent();
						return;
					}
				}
				UProceduralMeshComponent* P = NewObject<UProceduralMeshComponent>(Act);
				P->SetupAttachment(Act->GetRootComponent());
				P->RegisterComponent();
				Mesh.ApplyTo(P);
				if (Mat) P->SetMaterial(0, Mat);
				P->SetCullDistance(Cull);
			};
			if (M.Verts.Num() > 0) Part(M, nullptr);
			if (MB.Verts.Num() > 0)
			{
				UMaterialInterface* Bark = WRTreeKit::ScanBarkMaterial();
				if (Bark)
				{
					// The kit's bark reads its vertex colour sRGB-encoded and lays UVs in 1.5 m repeats (U along the wood, V
					// round it): the tool mesh stores linear colour, U in 12 cm, V once round.
					for (FColor& C : MB.Colors)
					{
						C = FColor(uint8(FMath::RoundToInt(255.f * FMath::Pow(C.R / 255.f, 1.f / 2.2f))), uint8(FMath::RoundToInt(255.f * FMath::Pow(C.G / 255.f, 1.f / 2.2f))),
							uint8(FMath::RoundToInt(255.f * FMath::Pow(C.B / 255.f, 1.f / 2.2f))), C.A);
					}
					for (FVector2D& Uv : MB.UVs) Uv = FVector2D(Uv.X * 12.f / 150.f, Uv.Y * 2.f);
				}
				Part(MB, Bark);
			}
			if (MC.Verts.Num() > 0) Part(MC, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Gen/M_LitCloth.M_LitCloth")));
		}

		// ---- shared pieces ----

		/** A tōrō: a Japanese stone lantern (the Lantern Mourners' kind: world-map), base, stem, light box, roof with lifted
		 *  corners, finial. Tilt and Split for the ones the roots took. Unlit (they light only before an invasion). */
		void Toro(const FVector& Base, float Yaw, float Tilt, float Split)
		{
			const FRotator R(Tilt, Yaw, Tilt * 0.4f);
			const auto P = [&](float X, float Y, float Z) { return Base + R.RotateVector(FVector(X, Y, Z)); };
			const FSurf S = OldStone(0.85f);
			K.Hex(S, Base.X, Base.Y, Base.Z - 20.f, Base.Z + 25.f, 42.f, Yaw);
			K.Add(S, FVector(26.f, 26.f, 70.f), P(0, 0, 60.f), R, EWRLookMesh::Cylinder);
			K.Add(S, FVector(64.f, 64.f, 16.f), P(0, 0, 103.f), R);
			// The light box: four posts and a dark window each side; the halves stand apart where a root split it.
			for (int32 s = 0; s < 4; ++s)
			{
				const float Off = (s < 2 ? -1.f : 1.f) * Split * 0.5f;
				const FVector C0 = P((s % 2 ? 22.f : -22.f) + Off, s < 2 ? -22.f : 22.f, 140.f);
				K.Add(S, FVector(12.f, 12.f, 56.f), C0, R);
			}
			K.Add(OldStone(0.3f), FVector(30.f, 30.f, 40.f), P(0, 0, 140.f), R);
			// The kasa: a broad roof slab, its four corners turned up.
			K.Add(S, FVector(96.f, 96.f, 14.f), P(0, 0, 176.f), R);
			K.Add(S, FVector(70.f, 70.f, 16.f), P(0, 0, 190.f), R);
			for (int32 c = 0; c < 4; ++c) K.Add(S, FVector(18.f, 18.f, 12.f), P(c % 2 ? 46.f : -46.f, c < 2 ? -46.f : 46.f, 186.f), FRotator(R.Pitch, R.Yaw + 45.f, R.Roll));
			K.Spike(S, P(0, 0, 198.f), R.RotateVector(FVector::UpVector), 22.f, 30.f);
		}

		/** A palmate antler (elk / Elderelk): a beam from the pedicle out and up into a flat palm with tines along its rim. */
		void Antler(const FVector& Root, const FVector& Out, float Span, bool bMirror, const FLinearColor& C)
		{
			const FVector Up = FVector::UpVector;
			const FVector Side = Out.GetSafeNormal();
			const FVector Beam0 = Root, Beam1 = Root + Side * Span * 0.32f + Up * Span * 0.08f;
			Limb(Beam0, Beam1, Span * 0.035f, Span * 0.028f, C, 8);
			const FVector Brow = Root + Side * Span * 0.1f;
			Limb(Brow, Brow + (Side * 0.3f + FVector(bMirror ? -0.2f : 0.2f, 0, 0) + Up * 0.1f).GetSafeNormal() * Span * 0.14f + FVector(Span * 0.12f, 0, 0), Span * 0.018f, Span * 0.006f, C, 6);
			// The palm: a fan of overlapping flat blades.
			for (int32 i = 0; i < 5; ++i)
			{
				const float A = -30.f + 15.f * i;
				const FVector Dir = (Side * FMath::Cos(FMath::DegreesToRadians(A)) + Up * FMath::Sin(FMath::DegreesToRadians(A + 40.f))).GetSafeNormal();
				const FVector P0 = Beam1, P1 = Beam1 + Dir * Span * 0.2f;
				K.Add(FSurf::Stone(C, 0.75f), FVector((P1 - P0).Size(), Span * 0.07f, Span * 0.012f), (P0 + P1) * 0.5f, (P1 - P0).Rotation());
				Limb(P1, P1 + Dir * Span * 0.07f + Up * Span * 0.03f, Span * 0.012f, Span * 0.003f, C, 6);
			}
		}

		/** Appends a mesh built at the origin, moved by Xf (a lathe can't turn, so turned parts are built facing +X). */
		void Append(const FWRToolMesh& Src, const FTransform& Xf)
		{
			const int32 Base = M.Verts.Num();
			for (int32 i = 0; i < Src.Verts.Num(); ++i)
			{
				M.Verts.Add(Xf.TransformPosition(Src.Verts[i]));
				M.Normals.Add(Src.Normals.IsValidIndex(i) ? Xf.TransformVectorNoScale(Src.Normals[i]) : FVector::UpVector);
				M.UVs.Add(Src.UVs.IsValidIndex(i) ? Src.UVs[i] : FVector2D::ZeroVector);
				M.Colors.Add(Src.Colors.IsValidIndex(i) ? Src.Colors[i] : FColor::White);
			}
			for (const int32 Tri : Src.Tris) M.Tris.Add(Base + Tri);
		}

		/** A hulder post: a carved woman, life size and lovely, long hair down her back, a cow's tail under her hem, and
		 *  her back hollow bark: the Grovekin carved them at every gate (DC 2.20). Faces +X of Yaw. */
		void Hulder(const FVector& Base, float Yaw, float Scale = 1.f)
		{
			const FRotator R(0.f, Yaw, 0.f);
			// Built at the origin facing +X (an upright lathe's first radius runs across Y, its second along X), then moved.
			FWRToolMesh Saved = MoveTemp(M);
			M = FWRToolMesh();
			const FVector Fwd = FVector::ForwardVector, Up = FVector::UpVector, O = FVector::ZeroVector;
			const FLinearColor Wood = PaleWoodC();
			// The body turned up the post: plinth, the skirt's fall, hips, waist, bust, shoulders, neck, head. Y radius
			// across her, X radius front to back, so the figure has a woman's shape from the front and the side.
			const TArray<FVector> Body = {
				FVector(0.00f, 20.f, 18.f), FVector(0.03f, 22.f, 19.f), FVector(0.06f, 17.f, 14.f), FVector(0.30f, 15.f, 12.f),
				FVector(0.46f, 19.f, 13.f), FVector(0.52f, 20.f, 14.f), FVector(0.60f, 12.5f, 10.f), FVector(0.68f, 15.f, 14.5f),
				FVector(0.72f, 16.f, 15.f), FVector(0.77f, 19.f, 9.f), FVector(0.80f, 17.f, 8.f), FVector(0.83f, 5.f, 5.f),
				FVector(0.86f, 5.5f, 5.5f), FVector(0.91f, 8.5f, 9.f), FVector(0.96f, 8.f, 8.5f), FVector(1.00f, 2.f, 2.f) };
			M.Lathe(O, Up, 190.f, Body, 12, Wood, 0.7f, 0.f, 3.f);
			// The arms down her sides, hands resting at her hips.
			for (const float S : { -1.f, 1.f })
			{
				const FVector Side = FVector(0, S, 0);
				Limb(Up * 148.f + Side * 18.f, Up * 118.f + Side * 21.f + Fwd * 2.f, 4.5f, 3.8f, Wood, 6);
				Limb(Up * 118.f + Side * 21.f + Fwd * 2.f, Up * 96.f + Side * 17.f + Fwd * 6.f, 3.8f, 3.f, Wood, 6);
			}
			// Her hair: long locks from the crown over the shoulders and down her back to the waist.
			for (int32 i = 0; i < 7; ++i)
			{
				const FVector Dir = FRotator(0.f, 180.f - 60.f + 20.f * i, 0.f).Vector();
				Root({ Up * 182.f + Dir * 6.f, Up * 150.f + Dir * 12.f, Up * (108.f + 6.f * (i % 3)) + Dir * 11.f }, 3.2f, 1.6f, Rgb(150, 112, 70) * 0.45f, 6);
			}
			// The tail, peeping from under the hem: a cow's tail with its tuft.
			Root({ Up * 30.f - Fwd * 16.f, Up * 12.f - Fwd * 26.f, Up * 4.f - Fwd * 22.f }, 2.2f, 1.2f, Wood, 6);
			Ball(Up * 5.f - Fwd * 20.f, 4.f, Rgb(150, 112, 70) * 0.45f);
			FWRToolMesh Built = MoveTemp(M);
			M = MoveTemp(Saved);
			Append(Built, FTransform(R, Base, FVector(Scale)));
			// The back is bark, rough and hollow-looking: a shell of bark slabs over her back from shoulder to heel.
			for (int32 i = 0; i < 6; ++i)
			{
				K.Add(Bark(0.9f + 0.05f * i), FVector(6.f, 30.f * Scale, 26.f * Scale), Base + R.RotateVector(FVector(-14.f, 0, 16.f + 25.f * i) * Scale), R);
			}
			Box(Base + FVector(0, 0, 95.f * Scale), FVector(22.f, 22.f, 95.f) * Scale, R);
		}

		/** A chimney or forge stack of field stone from Foot up High cm, about X by Y across, turned Yaw: four stones to a
		 *  course, each course's joints covered by the next. */
		void Stack(const FVector& Foot, float High, float X, float Y, float Yaw, float Tone = 0.85f)
		{
			const FRotator R(0.f, Yaw, 0.f);
			K.Add(OldStone(0.35f), FVector(X * 0.8f, Y * 0.8f, High - 6.f), Foot + FVector(0, 0, High * 0.5f), R);
			for (int32 c = 0; c * 26.f < High - 8.f; ++c) for (int32 q = 0; q < 4; ++q)
			{
				const float Sx = q & 1 ? 1.f : -1.f, Sy = q & 2 ? 1.f : -1.f, Off = c % 2 ? 0.08f : -0.08f, W0 = 0.5f + Off * Sx * Sy;
				const FVector Is = Foot + R.RotateVector(FVector(Sx * X * (0.5f - W0 * 0.5f), Sy * Y * 0.25f, 13.f + 26.f * c));
				K.Rubble(OldStone(Tone * (0.8f + 0.4f * K.Rand(Is, 3))), FVector(X * W0, Y * 0.5f, 27.f), Is, R + FRotator(0.f, 5.f * K.Jit(Is, 5), 0.f));
			}
		}

		/** A newcomer cottage (the meadows' and the village's people): oak-framed, wattle-and-daub walls, a thatched roof, a
		 *  field-stone chimney, a door to +X, shuttered windows; lit at night. Ruined: roofless, a wall down, no light.
		 *  (12-28: it was one solid box with a door drawn on it. You can walk in: a boarded floor, a hearth at the back, a
		 *  table laid, a bed, the stores, the rafters overhead; every wall, the roof and the chimney are their own size.) */
		void Cottage(const FVector& Foot, float Yaw, int32 Var, bool bRuined)
		{
			const FRotator R(0.f, Yaw, 0.f);
			const float L = 700.f + 100.f * (Var % 3), W = 480.f, H = 260.f;
			// Its floor clears the highest ground under it, its footing reaches the lowest.
			float Lo = Foot.Z, Hi = Foot.Z;
			for (int32 i = 0; i < 9; ++i)
			{
				const FVector Q = Foot + R.RotateVector(FVector(L * 0.5f * (i % 3 - 1), W * 0.5f * (i / 3 - 1), 0.f));
				const float Gz = G(Q.X, Q.Y, Foot.Z);
				if (FMath::Abs(Gz - Foot.Z) < 150.f) { Lo = FMath::Min(Lo, Gz); Hi = FMath::Max(Hi, Gz); }
			}
			const FVector Base(Foot.X, Foot.Y, Hi - 10.f);
			const float Deep = 50.f + Hi - Lo, Up = 20.f + H;
			const auto P = [&](float X, float Y, float Z) { return Base + R.RotateVector(FVector(X, Y, Z)); };
			const float Side = Var % 2 ? -1.f : 1.f;   // (which side the bed is on)
			// Stone footing, then a box frame of oak: sill, posts, wall plate, braces; daub between.
			K.Add(OldStone(0.9f), FVector(L + 30.f, W + 30.f, Deep), P(0, 0, 20.f - Deep * 0.5f), R);
			Box(P(0, 0, 20.f - Deep * 0.5f), FVector(L * 0.5f + 15.f, W * 0.5f + 15.f, Deep * 0.5f), R);
			K.Rubble(OldStone(0.8f), FVector(74.f, 130.f, 26.f), P(L * 0.5f + 50.f, 0.f, -4.f), R);
			Floored(P(0, 0, 0), L * 0.5f + 20.f, W * 0.5f + 20.f, Yaw);
			const float Xs[4] = { -L * 0.5f, -L * 0.17f, L * 0.17f, L * 0.5f };
			const float WinX = -L * 0.33f, WinZ0 = 125.f, WinZ1 = 190.f;
			for (const float Y : { -W * 0.5f, W * 0.5f })
			{
				const float Out = Y > 0.f ? 1.f : -1.f;
				for (const float X : Xs) K.Add(Timber(), FVector(20.f, 20.f, H), P(X, Y, 20.f + H * 0.5f), R);
				K.Add(Timber(), FVector(L + 20.f, 22.f, 20.f), P(0, Y, Up), R);
				K.Add(Timber(0.9f), FVector(L + 10.f, 22.f, 16.f), P(0, Y, 28.f), R);
				for (int32 b = 0; b < 3; ++b)
				{
					if (bRuined && Y > 0.f && b == 1) continue;
					const float X0 = Xs[b] + 10.f, X1 = Xs[b + 1] - 10.f, Xm = (X0 + X1) * 0.5f;
					const auto Panel = [&](float A0, float A1, float Z0, float Z1) { K.Add(Daub(), FVector(A1 - A0, 12.f, Z1 - Z0), P((A0 + A1) * 0.5f, Y, (Z0 + Z1) * 0.5f), R); };
					Box(P(Xm, Y, 20.f + H * 0.5f), FVector((X1 - X0) * 0.5f + 10.f, 8.f, H * 0.5f), R);
					if (b > 0)
					{
						Panel(X0, X1, 30.f, Up);
						K.Add(Timber(0.9f), FVector(14.f, 14.f, (L / 3.f) * 1.1f), P(Xm, Y + Out * 2.f, 20.f + H * 0.5f), FRotator(b % 2 ? 50.f : -50.f, Yaw, 0.f), EWRLookMesh::Cube);   // the braces, in the wall's plane
						continue;
					}
					// The window's bay: an opening, its frame and bars, a shutter folded back either side; lit at night.
					Panel(X0, WinX - 42.f, 30.f, Up); Panel(WinX + 42.f, X1, 30.f, Up);
					Panel(WinX - 42.f, WinX + 42.f, 30.f, WinZ0); Panel(WinX - 42.f, WinX + 42.f, WinZ1, Up);
					for (const float Z : { WinZ0, WinZ1 }) K.Add(Timber(0.85f), FVector(100.f, 24.f, 9.f), P(WinX, Y, Z), R);
					for (const float X : { -42.f, 0.f, 42.f }) K.Add(Timber(0.85f), FVector(X == 0.f ? 5.f : 9.f, X == 0.f ? 6.f : 22.f, WinZ1 - WinZ0), P(WinX + X, Y, (WinZ0 + WinZ1) * 0.5f), R);
					K.Add(Timber(0.85f), FVector(80.f, 5.f, 4.f), P(WinX, Y, (WinZ0 + WinZ1) * 0.5f), R);
					for (const float S : { -1.f, 1.f }) if (!bRuined || S > 0.f) K.Add(Plank(0.7f), FVector(40.f, 4.f, WinZ1 - WinZ0 - 4.f), P(WinX + S * 67.f, Y + Out * 14.f, (WinZ0 + WinZ1) * 0.5f), FRotator(0.f, Yaw - Out * S * 9.f, bRuined ? 11.f : 0.f));
					if (!bRuined) N.Add(Window(0.1f), FVector(80.f, 1.5f, WinZ1 - WinZ0 - 6.f), P(WinX, Y, (WinZ0 + WinZ1) * 0.5f), R);
				}
			}
			// Gable ends: the front with the door (+X), the back with the chimney; a triangle of daub over each, under the rake.
			for (const float X : { -L * 0.5f, L * 0.5f })
			{
				K.Add(Timber(), FVector(20.f, W, 20.f), P(X, 0, Up), R);
				for (const float S : { -1.f, 1.f }) K.Rod(Timber(), P(X, S * (W * 0.5f - 3.f), Up + 16.f), P(X, S * 2.f, Up + 256.f), 21.f, true);   // the end pair of rafters, over the daub's edge
				if (X < 0.f) K.Add(Timber(0.9f), FVector(22.f, W, 16.f), P(X, 0, 28.f), R);
				if (X > 0.f)
				{
					for (const float S : { -1.f, 1.f })
					{
						K.Add(Timber(0.9f), FVector(22.f, W * 0.5f - 66.f, 16.f), P(X, S * (W * 0.25f + 33.f), 28.f), R);
						K.Add(Daub(), FVector(12.f, W * 0.5f - 70.f, H - 10.f), P(X, S * (W * 0.25f + 35.f), 25.f + H * 0.5f), R);
						K.Add(Timber(), FVector(20.f, 14.f, 205.f), P(X, S * 72.f, 122.f), R);
						Box(P(X, S * (W * 0.25f + 35.f), 20.f + H * 0.5f), FVector(8.f, W * 0.25f - 35.f, H * 0.5f), R);
					}
					K.Add(Timber(), FVector(22.f, 158.f, 18.f), P(X, 0, 233.f), R);
					K.Add(Daub(), FVector(12.f, 140.f, Up - 242.f), P(X, 0, (Up + 242.f) * 0.5f), R);
					Box(P(X, 0, (Up + 236.f) * 0.5f), FVector(8.f, 70.f, (Up - 224.f) * 0.5f), R);
					// The door, swung open outward on its two straps: boards on three ledges.
					const float Open = Yaw - (bRuined ? 72.f : 103.f);
					const FRotator Rd(bRuined ? 3.f : 0.f, Open, 0.f);
					const auto D = [&](float A, float Deepness, float Z) { return P(X + 9.f, -64.f, 22.f + Z) + Rd.RotateVector(FVector(Deepness, A, 0.f)); };
					for (int32 i = 0; i < 6; ++i) K.Add(Plank(0.55f + 0.12f * (i * 5 % 3)), FVector(4.f, 20.6f, 196.f - 2.f * (i % 3)), D(11.f + 21.f * i, 0.f, 99.f), Rd);
					for (const float Z : { 28.f, 100.f, 172.f }) K.Add(Plank(0.6f), FVector(4.f, 122.f, 14.f), D(64.f, -4.f, Z), Rd);
					for (const float Z : { 40.f, 160.f }) K.Add(Iron(), FVector(1.4f, 96.f, 5.f), D(48.f, 2.8f, Z), Rd);
					K.Add(Iron(), FVector(5.f, 3.f, 14.f), D(114.f, 4.f, 100.f), Rd);
					Box(D(64.f, 0.f, 99.f), FVector(4.f, 64.f, 98.f), Rd);
				}
				else
				{
					K.Add(Daub(), FVector(12.f, W - 20.f, H - 10.f), P(X, 0, 25.f + H * 0.5f), R);
					Box(P(X, 0, 20.f + H * 0.5f), FVector(8.f, W * 0.5f, H * 0.5f), R);
				}
				for (int32 s = 0; s < 11; ++s)
				{
					const float Zs = 10.f + 23.6f * s, Half = FMath::Min(W * 0.5f - 4.f, 268.f - Zs - 11.8f);
					if (Half > 5.f) K.Add(Daub(), FVector(12.f, Half * 2.f, 23.8f), P(X, 0, Up + Zs + 11.8f), R);
				}
				K.Add(Timber(), FVector(17.f, 15.f, 240.f), P(X, 0, Up + 128.f), R);
			}
			// The thatch: thick sloped slabs from the wall plates to the ridge, an overhang, the ridge rolled and pegged with
			// hazel; barge boards at its ends, rafters and tie beams under it.
			const float Slope = (W * 0.5f + 60.f) / FMath::Cos(FMath::DegreesToRadians(45.f)), Crown = Up + 292.f;
			if (!bRuined || Var % 2 == 0)
			{
				const float Len = bRuined ? L * 0.45f : L + 80.f, Cx = bRuined ? -L * 0.25f : 0.f;
				for (const float S : { -1.f, 1.f })
				{
					const FRotator Rs(0.f, Yaw, S * 45.f);   // (a roll lowers +Y: rolled -45 the thatch stood up from the eaves in a V)
					K.Add(Thatch(), FVector(Len, Slope, 30.f), P(Cx, S * 150.f, Crown - 150.f), Rs);
					Box(P(Cx, S * 150.f, Crown - 150.f), FVector(Len * 0.5f, Slope * 0.5f, 14.f), Rs);
					for (const float E : { -1.f, 1.f }) K.Add(Timber(0.8f), FVector(5.f, Slope - 6.f, 22.f), P(Cx + E * (Len * 0.5f + 1.f), S * 148.f, Crown - 162.f), Rs);
					for (const float Y : { 30.f, 74.f }) K.Rod(Carved(0.7f), P(Cx - Len * 0.5f, S * Y, Crown + 23.f - Y), P(Cx + Len * 0.5f, S * Y, Crown + 23.f - Y), 3.f);
					const int32 Spars = FMath::RoundToInt(Len / 70.f);
					for (int32 i = 0; i < Spars; ++i)
					{
						const float X0 = Cx - Len * 0.5f + Len * i / Spars, X1 = X0 + Len / Spars, Xm = (X0 + X1) * 0.5f;
						K.Rod(Carved(0.65f), P(X0, S * 30.f, Crown - 6.f), P(Xm, S * 74.f, Crown - 50.f), 2.4f);
						K.Rod(Carved(0.65f), P(Xm, S * 74.f, Crown - 50.f), P(X1, S * 30.f, Crown - 6.f), 2.4f);
					}
					const int32 Rafters = FMath::RoundToInt(Len / 110.f);
					for (int32 i = 0; i <= Rafters; ++i)
					{
						const float X = Cx - Len * 0.5f + 48.f + (Len - 96.f) * i / Rafters;
						K.Rod(Timber(0.85f), P(X, S * (W * 0.5f - 4.f), Up + 14.f), P(X, S * 2.f, Crown - 34.f), 10.f, true);
						if (S > 0.f && i % 2) K.Rod(Timber(0.8f), P(X, -110.f, Up + 142.f), P(X, 110.f, Up + 142.f), 8.f, true);
					}
				}
				K.Rod(Thatch(), P(Cx - Len * 0.5f, 0, Crown - 4.f), P(Cx + Len * 0.5f, 0, Crown - 4.f), 58.f);
			}
			else
			{
				// Fallen in: rafters sticking up, the thatch rotted to a heap inside.
				for (int32 i = 0; i < 4; ++i) K.Rod(Timber(0.8f), P(-L * 0.4f + i * L * 0.25f, -W * 0.5f, 20.f + H), P(-L * 0.35f + i * L * 0.25f, 40.f, 20.f + H + 140.f - 60.f * (i % 2)), 12.f);
				K.Add(Thatch(), FVector(L * 0.6f, W * 0.6f, 50.f), P(0, 0, 40.f), FRotator(0.f, Yaw, 4.f));
			}
			for (int32 i = 1; i < 3; ++i) K.Add(Timber(0.9f), FVector(18.f, W, 20.f), P(Xs[i], 0, Up), R);
			// The chimney up the back gable: field stone in courses, over the ridge, a little smoke if lived in.
			const float Top = bRuined ? 430.f : Crown + 75.f, Low = 210.f + Deep - 20.f;
			Stack(P(-L * 0.5f - 48.f, 0, 20.f - Deep), Low, 96.f, 150.f, Yaw);
			Stack(P(-L * 0.5f - 44.f, 0, 20.f - Deep + Low), Top - (20.f - Deep + Low), 84.f, 104.f, Yaw);
			Box(P(-L * 0.5f - 48.f, 0, (Top + 20.f - Deep) * 0.5f), FVector(46.f, 60.f, (Top - 20.f + Deep) * 0.5f), R);
			if (!bRuined) Loop(TEXT("forest.chimney"), P(-L * 0.5f - 44.f, 0, Top + 15.f));
			// The hearth under it: jambs, an oak beam, the breast going up into the roof, a stone to stand on.
			const float Bk = -L * 0.5f + 6.f;
			for (const float S : { -1.f, 1.f })
			{
				for (int32 c = 0; c < 4; ++c) K.Rubble(OldStone(0.72f + 0.1f * ((c + (S > 0.f ? 1 : 0)) % 3)), FVector(56.f, 36.f, 32.f), P(Bk + 26.f, S * 78.f, 35.f + 31.f * c), R);
				Box(P(Bk + 26.f, S * 78.f, 80.f), FVector(28.f, 18.f, 62.f), R);
			}
			K.Add(Black(0.35f), FVector(8.f, 124.f, 128.f), P(Bk + 5.f, 0, 82.f), R);
			K.Add(OldStone(0.6f), FVector(96.f, 200.f, 8.f), P(Bk + 48.f, 0, 23.f), R);
			K.Add(Timber(0.8f), FVector(34.f, 208.f, 24.f), P(Bk + 42.f, 0, 156.f), R);
			if (!bRuined)
			{
				K.Add(Daub().Dim(0.8f), FVector(44.f, 180.f, Up - 168.f), P(Bk + 22.f, 0, (Up + 168.f) * 0.5f), R);
				K.Add(Daub().Dim(0.8f), FVector(38.f, 120.f, 150.f), P(Bk + 19.f, 0, Up + 75.f), R);
				Box(P(Bk + 22.f, 0, (Up + 146.f) * 0.5f), FVector(22.f, 100.f, (Up - 146.f) * 0.5f), R);
				for (int32 i = 0; i < 3; ++i) Limb(P(Bk + 26.f + 6.f * i, -30.f, 34.f + 7.f * (i % 2)), P(Bk + 36.f - 7.f * i, 30.f, 34.f + 6.f * i), 6.5f, 5.5f, BarkC() * 0.5f, 7);
				Loop(TEXT("hearth.fire"), P(Bk + 30.f, 0, 76.f), FRotator::ZeroRotator, 0.55f);
				K.Rod(Iron(), P(Bk + 30.f, 0, 150.f), P(Bk + 30.f, 0, 112.f), 1.6f);
				M.Lathe(P(Bk + 30.f, 0, 88.f), FVector::UpVector, 24.f, { FVector(0.f, 9.f, 9.f), FVector(0.3f, 16.f, 16.f), FVector(0.75f, 16.f, 16.f), FVector(1.f, 13.f, 13.f) }, 12, FLinearColor(0.02f, 0.02f, 0.022f), 0.6f);
				for (int32 i = 0; i < 4; ++i) K.Add(i % 2 ? Clay() : Clay().Dim(0.7f), FVector(14.f, 14.f, 17.f + 3.f * (i % 3)), P(Bk + 42.f, -72.f + 46.f * i, 177.f), R + FRotator(0.f, 70.f * i, 0.f), EWRLookMesh::Jar);
				FireLight(P(Bk + 95.f, 0, 105.f), FLinearColor(1.f, 0.64f, 0.34f), WRTune(TEXT("forestWorld.cottageFire"), 3200.f), 900.f);
				CottageRoom(Base, R, L, W, Side);
			}
		}

		/** What a lived-in cottage has in it (Side: which wall the bed is along), on its floor 20 cm over Base. */
		void CottageRoom(const FVector& Base, const FRotator& R, float L, float W, float Side)
		{
			const auto P = [&](float X, float Y, float Z) { return Base + R.RotateVector(FVector(X, Y, 20.f + Z)); };
			const auto Turn = [&](float A) { return R + FRotator(0.f, A, 0.f); };
			const float In = W * 0.5f - 8.f;
			for (int32 i = 0; i < 16; ++i) K.Add(Plank(0.5f + 0.13f * K.Rand(P(0, i * 29.f, 0), 3)), FVector(L - 16.f, 28.6f, 5.f), P(0, -In + 14.5f + 29.f * i, 0.5f + 0.5f * (i % 2)), R);
			K.Add(FSurf::Cloth(Rgb(112, 52, 40) * 0.42f), FVector(190.f, 120.f, 1.4f), P(-L * 0.12f, 0, 4.4f), Turn(4.f));
			for (const float S : { -1.f, 1.f }) K.Add(FSurf::Cloth(Rgb(176, 156, 112) * 0.42f), FVector(12.f, 120.f, 1.7f), P(-L * 0.12f + S * 76.f, S * 5.f, 4.5f), Turn(4.f));
			// The table under the window's light, two benches, a meal laid.
			const float Tx = L * 0.06f, Ty = -Side * (In - 82.f);
			for (int32 i = 0; i < 3; ++i) K.Add(Plank(0.8f + 0.08f * (i % 2)), FVector(168.f, 25.f, 5.f), P(Tx, Ty + 25.6f * (i - 1), 74.f), R);
			for (const float X : { -62.f, 62.f })
			{
				for (const float Y : { -26.f, 26.f }) K.Add(Timber(0.9f), FVector(8.f, 8.f, 72.f), P(Tx + X, Ty + Y, 36.f), R);
				K.Add(Timber(0.9f), FVector(6.f, 60.f, 7.f), P(Tx + X, Ty, 18.f), R);
			}
			Box(P(Tx, Ty, 38.f), FVector(84.f, 38.f, 38.f), R);
			for (const float S : { -1.f, 1.f })
			{
				K.Add(Plank(0.7f), FVector(150.f, 26.f, 5.f), P(Tx, Ty + S * 62.f, 44.f), Turn(S * 2.f));
				for (const float X : { -58.f, 58.f }) K.Add(Timber(0.85f), FVector(6.f, 22.f, 42.f), P(Tx + X, Ty + S * 62.f, 21.f), Turn(S * 2.f));
			}
			for (int32 i = 0; i < 3; ++i) M.Lathe(P(Tx - 52.f + 50.f * i, Ty + (i % 2 ? 18.f : -18.f), 76.5f), FVector::UpVector, 7.f, { FVector(0.f, 5.f, 5.f), FVector(0.5f, 9.f, 9.f), FVector(1.f, 10.5f, 10.5f), FVector(0.85f, 9.f, 9.f), FVector(0.3f, 4.f, 4.f) }, 12, Rgb(150, 110, 70) * 0.4f, 0.75f);
			K.Add(FSurf::Stone(Rgb(178, 118, 58) * 0.5f, 0.85f), FVector(26.f, 17.f, 12.f), P(Tx + 8.f, Ty - 6.f, 81.f), Turn(35.f), EWRLookMesh::Sphere);
			K.Add(Clay(), FVector(17.f, 17.f, 26.f), P(Tx + 66.f, Ty + 8.f, 89.f), R, EWRLookMesh::Jar);
			// The bed: a boarded frame, a straw tick, a blanket turned back, a pillow.
			const float Bx = L * 0.02f, By = Side * (In - 54.f);
			for (const float X : { -104.f, 104.f }) K.Add(Timber(0.9f), FVector(6.f, 100.f, X < 0.f ? 92.f : 60.f), P(Bx + X, By, X < 0.f ? 46.f : 30.f), R);
			for (const float S : { -1.f, 1.f }) K.Add(Timber(0.85f), FVector(206.f, 5.f, 24.f), P(Bx, By + S * 48.f, 30.f), R);
			K.Add(Canvas(1.1f), FVector(200.f, 90.f, 18.f), P(Bx, By, 42.f), R);
			K.Add(FSurf::Cloth(Rgb(74, 92, 104) * 0.4f), FVector(136.f, 101.f, 9.f), P(Bx + 33.f, By, 50.f), R);
			K.Add(FSurf::Cloth(Rgb(196, 180, 146) * 0.42f), FVector(20.f, 100.f, 11.f), P(Bx - 42.f, By, 50.5f), R);
			K.Add(Canvas(1.4f), FVector(38.f, 66.f, 17.f), P(Bx - 78.f, By, 56.f), R, EWRLookMesh::Sphere);
			Box(P(Bx, By, 27.f), FVector(106.f, 50.f, 27.f), R);
			// The stores by the door, the broom, a chest at the bed's foot, herbs drying from the beam.
			K.Barrel(Plank(0.8f), Iron(), P(L * 0.5f - 52.f, Side * (In - 44.f), 2.f), 58.f, 82.f);
			Box(P(L * 0.5f - 52.f, Side * (In - 44.f), 42.f), FVector(27.f, 27.f, 42.f), R);
			K.Add(Canvas(0.9f), FVector(52.f, 46.f, 66.f), P(L * 0.5f - 118.f, Side * (In - 36.f), 34.f), Turn(30.f), EWRLookMesh::Sack);
			K.Add(Plank(0.75f), FVector(62.f, 52.f, 50.f), P(L * 0.5f - 52.f, -Side * (In - 40.f), 28.f), Turn(6.f), EWRLookMesh::Crate);
			K.Add(Straw().Dim(0.8f), FVector(46.f, 46.f, 30.f), P(L * 0.5f - 52.f, -Side * (In - 40.f), 69.f), R, EWRLookMesh::Basket);
			Box(P(L * 0.5f - 52.f, -Side * (In - 40.f), 27.f), FVector(32.f, 27.f, 27.f), Turn(6.f));
			K.Rod(Carved(0.7f), P(L * 0.5f - 14.f, -Side * 96.f, 4.f), P(L * 0.5f - 20.f, -Side * 104.f, 150.f), 3.f);
			K.Spike(Straw().Dim(0.7f), P(L * 0.5f - 13.f, -Side * 95.f, 2.f), R.RotateVector(FVector(-0.04f, -Side * 0.06f, 1.f)).GetSafeNormal(), 26.f, 42.f);
			for (int32 h = 0; h < 5; ++h)
			{
				// (tied at the stalks, hanging heads down, a little fanned)
				const FVector Tie = P(L * 0.17f, -124.f + 62.f * h, 222.f);
				K.Rod(Rope(), Tie + FVector(0, 0, 10.f), Tie - FVector(0, 0, 3.f), 1.4f);
				K.Rod(Rope(), Tie - FVector(0, 0, 2.f), Tie - FVector(0, 0, 6.f), 4.2f);
				for (int32 l = 0; l < 11; ++l)
				{
					const float A = 33.f * l + 23.f * h, Long = 30.f + 9.f * K.Rand(Tie, l);
					const FRotator Rl(-84.f + 13.f * K.Rand(Tie, l + 20), R.Yaw + A, 0.f);
					K.Add(FSurf::Cloth((h % 2 ? Rgb(112, 112, 70) : Rgb(136, 118, 78)) * (0.3f + 0.14f * K.Rand(Tie, l + 40))), FVector(Long, 6.5f, 7.f), Tie - FVector(0, 0, 3.f) + Rl.RotateVector(FVector(Long * 0.5f, 0, 0)), Rl, EWRLookMesh::Leaf);
				}
			}
			// A shelf on the wall by the table.
			K.Add(Plank(0.8f), FVector(130.f, 22.f, 4.f), P(L * 0.36f, -Side * (In - 12.f), 152.f), R);
			for (int32 i = 0; i < 4; ++i) K.Add(i % 3 ? Clay().Dim(0.8f + 0.2f * (i % 2)) : FSurf::Glaze(Rgb(72, 84, 62) * 0.4f), FVector(15.f, 15.f, 18.f + 4.f * (i % 2)), P(L * 0.36f - 48.f + 31.f * i, -Side * (In - 13.f), 164.f), Turn(50.f * i), EWRLookMesh::Jar);
		}

		/** A Grovekin round house round a living trunk (house-trees, the Hermit's Oak): a ring floor on joists socketed into
		 *  the trunk, a woven-branch wall, a moss roof sloping up to the trunk, a door to +X. FloorZ local. */
		void GroveHouse(const FVector& Trunk, float TrunkR, float FloorZ, float Yaw, float Out, bool bLit, bool bBroken, float NotchHalf = 0.f)
		{
			const float Ro = TrunkR + Out;
			const float WallH = 230.f;
			const float A0 = NotchHalf, A1 = 360.f - NotchHalf;
			// Floor: radial boards between the trunk and the wall (the gap at the stair notch).
			const int32 Boards = 36;
			for (int32 i = 0; i < Boards; ++i)
			{
				const float A = A0 + (A1 - A0) * (i + 0.5f) / Boards;
				const FVector Dir = FRotator(0.f, Yaw + A, 0.f).Vector();
				const float Chord = 2.f * Ro * FMath::Sin(FMath::DegreesToRadians((A1 - A0) / Boards * 0.5f));
				K.Add(Plank(0.9f + 0.15f * FMath::Frac(A * 0.37f)), FVector(Out, Chord * 0.95f, 6.f), Trunk + Dir * (TrunkR + Out * 0.5f) + FVector(0, 0, FloorZ - 3.f), FRotator(0.f, Yaw + A, 0.f));
				if (i % 4 == 0)
				{
					// A joist let into the trunk, a knee brace under it back to the bark.
					K.Add(Timber(), FVector(Out + 40.f, 18.f, 22.f), Trunk + Dir * (TrunkR + Out * 0.5f - 20.f) + FVector(0, 0, FloorZ - 17.f), FRotator(0.f, Yaw + A, 0.f));
					K.Rod(Timber(0.9f), Trunk + Dir * (TrunkR - 10.f) + FVector(0, 0, FloorZ - 220.f), Trunk + Dir * (TrunkR + Out * 0.7f) + FVector(0, 0, FloorZ - 26.f), 12.f);
				}
			}
			for (int32 i = 0; i < 8; ++i)
			{
				const float A = A0 + (A1 - A0) * (i + 0.5f) / 8.f;
				const FVector Dir = FRotator(0.f, Yaw + A, 0.f).Vector();
				const float Chord = 2.f * Ro * FMath::Sin(FMath::DegreesToRadians((A1 - A0) / 8.f * 0.5f));
				Box(Trunk + Dir * (TrunkR + Out * 0.5f) + FVector(0, 0, FloorZ - 6.f), FVector(Out * 0.5f, Chord * 0.5f, 6.f), FRotator(0.f, Yaw + A, 0.f));
			}
			// The wall: stakes and woven withies (living branches bent round), a door gap at +X (or at the notch's edge).
			const float DoorA = NotchHalf > 0.f ? NotchHalf + 12.f : 0.f;
			const int32 Stakes = 28;
			for (int32 i = 0; i < Stakes; ++i)
			{
				const float A = A0 + (A1 - A0) * i / (Stakes - 1);
				if (FMath::Abs(FRotator::NormalizeAxis(A - DoorA)) < 9.f) continue;
				const FVector P0 = Trunk + FRotator(0.f, Yaw + A, 0.f).Vector() * Ro + FVector(0, 0, FloorZ);
				M.Lathe(P0, FVector::UpVector, WallH + 10.f, { FVector(0, 5.f, 5.f), FVector(1, 3.5f, 3.5f) }, 6, BarkC(), 0.9f, 0.f, float(i + 1));
			}
			for (int32 c = 0; c < 9; ++c)
			{
				TArray<FVector> Ring;
				const float Z = FloorZ + 20.f + c * 24.f;
				for (int32 s = 0; s <= 40; ++s)
				{
					const float A = A0 + (A1 - A0) * s / 40.f;
					if (FMath::Abs(FRotator::NormalizeAxis(A - DoorA)) < 9.f && c < 8) { if (Ring.Num() > 1) M.Tube(Ring, 2.6f, 5, RootC(), 0.9f); Ring.Reset(); continue; }
					Ring.Add(Trunk + FRotator(0.f, Yaw + A, 0.f).Vector() * (Ro + ((s + c) % 2 ? 4.f : -4.f)) + FVector(0, 0, Z));
				}
				if (Ring.Num() > 1) M.Tube(Ring, 2.6f, 5, RootC(), 0.9f);
			}
			for (int32 i = 0; i < 16; ++i)
			{
				const float A = A0 + (A1 - A0) * (i + 0.5f) / 16.f;
				if (FMath::Abs(FRotator::NormalizeAxis(A - DoorA)) < 12.f) continue;
				const float Chord = 2.f * Ro * FMath::Sin(FMath::DegreesToRadians((A1 - A0) / 16.f * 0.5f));
				Box(Trunk + FRotator(0.f, Yaw + A, 0.f).Vector() * Ro + FVector(0, 0, FloorZ + WallH * 0.5f), FVector(8.f, Chord * 0.5f, WallH * 0.5f), FRotator(0.f, Yaw + A, 0.f));
			}
			// The door: a frame of two hulder-carved posts and a woven door leaf, open (or torn down).
			const FVector DoorDir = FRotator(0.f, Yaw + DoorA, 0.f).Vector();
			const FVector DoorSide = FRotator(0.f, Yaw + DoorA + 90.f, 0.f).Vector();
			const FVector DoorAt = Trunk + DoorDir * Ro + FVector(0, 0, FloorZ);
			for (const float S : { -1.f, 1.f }) K.Rod(Carved(), DoorAt + DoorSide * S * 62.f, DoorAt + DoorSide * S * 62.f + FVector(0, 0, 205.f), 14.f, true);
			K.Add(Carved(0.9f), FVector(16.f, 150.f, 18.f), DoorAt + FVector(0, 0, 210.f), FRotator(0.f, Yaw + DoorA + 90.f - 90.f, 0.f));
			if (!bBroken) K.Add(Bark(0.9f), FVector(6.f, 110.f, 190.f), DoorAt + DoorSide * 90.f + DoorDir * 40.f + FVector(0, 0, 95.f), FRotator(0.f, Yaw + DoorA + 60.f, 0.f));
			else K.Add(Bark(0.8f), FVector(110.f, 190.f, 6.f), DoorAt + DoorDir * 120.f + FVector(0, 0, 4.f), FRotator(0.f, Yaw + DoorA + 20.f, 3.f));
			// The moss roof: a cone of turf slabs from the wall top up to the trunk, eaves out past the wall.
			const int32 Seg = 24;
			const float RoofIn = TrunkR + 10.f, RoofOut = Ro + 70.f;
			const float ZIn = FloorZ + WallH + 170.f, ZOut = FloorZ + WallH - 20.f;
			const float SlopeLen = FVector2D(RoofOut - RoofIn, ZIn - ZOut).Size();
			const float RoofPitch = FMath::RadiansToDegrees(FMath::Atan2(ZIn - ZOut, RoofOut - RoofIn));
			for (int32 i = 0; i < Seg; ++i)
			{
				const float A = 360.f * (i + 0.5f) / Seg;
				const FRotator Face(0.f, Yaw + A, 0.f);
				const float Chord = 2.f * RoofOut * FMath::Sin(FMath::DegreesToRadians(180.f / Seg)) * 1.08f;
				const FVector Mid = Trunk + Face.Vector() * ((RoofIn + RoofOut) * 0.5f) + FVector(0, 0, (ZIn + ZOut) * 0.5f);
				K.Add(DeepMoss(1.f + 0.15f * FMath::Frac(A * 0.21f)), FVector(SlopeLen, Chord, 22.f), Mid, FRotator(RoofPitch, Yaw + A, 0.f));
				MossOver(Mid, FVector(SlopeLen * 0.5f, Chord * 0.5f, 11.f), FRotator(RoofPitch, Yaw + A, 0.f), 80.f, i);
				K.Add(Bark(0.8f), FVector(SlopeLen, 10.f, 10.f), Mid - FVector(0, 0, 18.f), FRotator(RoofPitch, Yaw + A, 0.f));   // the rafter under
			}
			if (bLit) Lamp(Trunk + DoorDir * (TrunkR + Out * 0.5f) + FVector(0, 0, FloorZ + 160.f), FLinearColor(1.f, 0.6f, 0.28f), 2000.f, 800.f);
		}

		/** A plank deck at DeckZ round (or beside) a trunk, carried on joists let into it, with rope rails and iron rings
		 *  for the walkways (the canopy layer's platforms: DC 2.4 kit F5, plan 2.5). Centre and HalfSize local. */
		void Deck(const FVector& Centre, const FVector2D& Half, float DeckZ, float Yaw, const TArray<FVector>& Trunks, const TArray<float>& Radii, bool bRails)
		{
			const FRotator R(0.f, Yaw, 0.f);
			const auto P = [&](float X, float Y, float Z) { return FVector(Centre.X, Centre.Y, DeckZ) + R.RotateVector(FVector(X, Y, Z)); };
			for (float X = float(-Half.X) + 15.f; X < float(Half.X); X += 30.f) K.Add(Plank(0.88f + 0.24f * FMath::Frac(X * 0.013f)), FVector(28.f, float(Half.Y) * 2.f, 6.f), P(X, 0, -3.f), R);
			for (const float Y : { float(-Half.Y) + 20.f, 0.f, float(Half.Y) - 20.f }) K.Add(Timber(), FVector(Half.X * 2.f, 20.f, 26.f), P(0, Y, -19.f), R);
			Box(P(0, 0, -6.f), FVector(Half.X, Half.Y, 6.f), R);
			// Beams from the deck to each trunk it hangs on, let in with iron bands; a knee brace below.
			for (int32 t = 0; t < Trunks.Num(); ++t)
			{
				const FVector Tk(Trunks[t].X, Trunks[t].Y, DeckZ - 20.f);
				const FVector From = FVector(Centre.X, Centre.Y, DeckZ - 20.f);
				const FVector Dir = (Tk - From).GetSafeNormal2D();
				const FVector Socket = Tk - Dir * Radii[t] * 0.85f;
				for (const float S : { -1.f, 1.f })
				{
					const FVector Off = FVector::CrossProduct(Dir, FVector::UpVector) * S * 70.f;
					K.Rod(Timber(), From + Off, Socket + Off, 24.f, true);
					K.Add(Iron(), FVector(10.f, 30.f, 30.f), Socket + Off - Dir * 25.f, Dir.Rotation());
				}
				K.Rod(Timber(0.9f), Socket - FVector(0, 0, 320.f), FMath::Lerp(From, Socket, 0.4f), 18.f);
			}
			if (!bRails) return;
			// Rails: posts at the corners and mid-sides, a rope at hand height; one iron ring per side for walkway ropes.
			const FVector2D Corners[4] = { FVector2D(-Half.X, -Half.Y), FVector2D(Half.X, -Half.Y), FVector2D(Half.X, Half.Y), FVector2D(-Half.X, Half.Y) };
			for (int32 c = 0; c < 4; ++c)
			{
				const FVector2D C0 = Corners[c], C1 = Corners[(c + 1) % 4];
				K.Rod(Timber(), P(float(C0.X), float(C0.Y), 0.f), P(float(C0.X), float(C0.Y), 115.f), 12.f);
				K.Disc(Iron(), P(float(C0.X + C1.X) * 0.5f, float(C0.Y + C1.Y) * 0.5f, 100.f), FVector::UpVector, 16.f, 3.f);
				Line(P(float(C0.X), float(C0.Y), 105.f), P(float(C1.X), float(C1.Y), 105.f), 2.5f, 8.f, RopeC());
			}
		}

		/** A walkway deck from A to B (local, deck heights): planks on two stringer ropes sagging in a catenary, rope hand
		 *  rails at 110 cm tied down to the deck edge every 1.5 m, each end tied to an iron ring. Collision follows the sag. */
		void Walkway(const FVector& P0, const FVector& P1)
		{
			const float Len = FVector::Dist(P0, P1);
			const float SagD = Len * WRTune(TEXT("forestWorld.walkwaySag"), 0.04f);
			const FVector Dir = (P1 - P0).GetSafeNormal();
			const FVector Side = FVector::CrossProduct(Dir, FVector::UpVector).GetSafeNormal();
			const int32 Planks = FMath::Max(4, FMath::RoundToInt(Len / 32.f));
			for (int32 i = 0; i < Planks; ++i)
			{
				const float Ti = (i + 0.5f) / Planks;
				const FVector C = Sag(P0, P1, Ti, SagD);
				const FVector Ahead = Sag(P0, P1, FMath::Min(1.f, Ti + 0.02f), SagD) - Sag(P0, P1, FMath::Max(0.f, Ti - 0.02f), SagD);
				K.Add(Plank(0.85f + 0.25f * FMath::Frac(i * 0.61f)), FVector(26.f, 120.f, 5.f), C - FVector(0, 0, 2.5f), FRotator(Ahead.Rotation().Pitch, Ahead.Rotation().Yaw, 0.f));
			}
			for (const float S : { -1.f, 1.f })
			{
				Line(P0 + Side * S * 58.f - FVector(0, 0, 6.f), P1 + Side * S * 58.f - FVector(0, 0, 6.f), 3.f, SagD, RopeC(), 16);
				Line(P0 + Side * S * 62.f + FVector(0, 0, 110.f), P1 + Side * S * 62.f + FVector(0, 0, 110.f), 2.5f, SagD * 0.8f, RopeC(), 16);
				const int32 Ties = FMath::Max(2, FMath::RoundToInt(Len / 150.f));
				for (int32 i = 1; i < Ties; ++i)
				{
					const float Ti = float(i) / Ties;
					const FVector Low = Sag(P0, P1, Ti, SagD) + Side * S * 58.f;
					const FVector High = Sag(P0 + FVector(0, 0, 110.f), P1 + FVector(0, 0, 110.f), Ti, SagD * 0.8f) + Side * S * 62.f;
					M.Tube({ Low, High }, 1.4f, 4, RopeC(), 0.95f);
				}
			}
			const int32 Segs = FMath::Max(2, FMath::RoundToInt(Len / 250.f));
			for (int32 i = 0; i < Segs; ++i)
			{
				const FVector A0 = Sag(P0, P1, float(i) / Segs, SagD), A1 = Sag(P0, P1, float(i + 1) / Segs, SagD);
				SegBox(A0 - FVector(0, 0, 6.f), A1 - FVector(0, 0, 6.f), 62.f, 6.f);
				for (const float S : { -1.f, 1.f }) SegBox(A0 + Side * S * 64.f + FVector(0, 0, 60.f), A1 + Side * S * 64.f + FVector(0, 0, 60.f), 3.f, 55.f);
			}
		}

		// ---- the kinds (WRForestScenery.cpp below) ----
		void Eldest(); void GreatFalls(); void Fall(); void RottedTreant(); void HermitsOak(); void StranglerArch(); void AntlerBarrow();
		void BellTree(); void Ringfort(); void WreckMeadow(); void Farmstead(); void MillRace(); void TruffleGlade(); void WoodcuttersCamp();
		void HangingOak(); void HernesFord(); void FallsPool(); void RootBridge(); void OtterSteps(); void FrostedFerns(); void NurseLog();
		void BearsLarder(); void WaspRavine(); void CoilHollow(); void OfferingStones(); void LongHall(); void CradleWood(); void HerbTerraces();
		void BreadStoneLane(); void RootMine(); void SunkenOrchard(); void CrystalRoots(); void RootgraveFort(); void LanternLine(); void FernStair();
		void CanopyLiftFoot(); void SkyLarder(); void Sinkroot(); void Camp(); void Village(); void CaveMouth(); void TrailTree(); void FallenGiant();
		void FallenLog(bool bNurse); void HedgerowGap(); void BeehiveTree(); void HouseTree(); void KillScene(); void Ford(); void FoxfireBank();
		void FieldRuin(); void CanopyPlatform(); void WalkwayKind(); void ShrineGroveCircle(); void ShrineHedge(); void ShrineFalls();
		void ShrineNurse(); void ShrineCanopy();
	};
}
