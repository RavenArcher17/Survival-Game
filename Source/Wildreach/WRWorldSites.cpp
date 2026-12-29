// The world systems' places (cooks/build-world-systems.md 2.1, 2.3, 2.5, 2.6, 2.7, 2.10, 2.12): shrines, summoning
// stones, message stones, lava bombs and falling stars, cores / craters / caches, villages, the hidden tubes and the
// Sealed Vault's door. Each is modelled in code from the build kit (WRBuildLookKit.h) and the rock set the dressing
// uses, in its biome's stone: nothing is an engine shape left bare. Collision is fitted to what's drawn (dais tiers,
// steps, walls), and everything that glows reads at night.

#include "WRGraveTypes.h"
#include "WRCrystalTypes.h"
#include "WRFungalTypes.h"
#include "WRSkyWorld.h"
#include "WRWorldSystems.h"
#include "WRGroundTrail.h"
#include "WRLand.h"
#include "WRStormTypes.h"
#include "WRSwampTypes.h"
#include "WRFarm.h"
#include "WRPathComponent.h"
#include "Wildreach.h"
#include "WRBuilding.h"
#include "WRBuildLook.h"
#include "WRBuildLookKit.h"
#include "WRCombatLibrary.h"
#include "WRCombatTypes.h"
#include "WRCreature.h"
#include "WRBoss.h"
#include "WRFx.h"
#include "WRGameState.h"
#include "WRGameplayTags.h"
#include "WRInventory.h"
#include "WRPlayerController.h"
#include "WRPlayerState.h"
#include "WRSocial.h"
#include "WRSound.h"
#include "WRSurvival.h"
#include "WRTuning.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "EngineUtils.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

namespace WRSiteLook
{
	using WRLookKit::FSurf;
	using WRLookKit::FKit;

	FLinearColor SiteLin(const FColor& C) { return FLinearColor(C); }

	FColor SiteColour(FName Biome, const TCHAR* Field, FColor Fallback) { return WRWorld::Rgb(WRWorld::Biome(Biome), Field, Fallback); }

	UStaticMesh* SiteRockMesh(int32 i)
	{
		static const TCHAR* Names[] = { TEXT("01A"), TEXT("02A"), TEXT("05A"), TEXT("08A"), TEXT("09A"), TEXT("12A") };
		const TCHAR* N = Names[((i % 6) + 6) % 6];
		return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/SimpleRocks/3D_Assets/Meshes/Rocks/SM_SimpleRock_%s.SM_SimpleRock_%s"), N, N));
	}

	UMaterialInstanceDynamic* SiteRockMat(UObject* Outer, const FLinearColor& Tint)
	{
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Rock.M_Rock"));
		if (!Base) return nullptr;
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, Outer);
		M->SetVectorParameterValue(TEXT("Tint"), Tint);
		return M;
	}

	/** A rock of the set fitted to Size (cm) with its bottom at the given point, sunk Sink cm. */
	UStaticMeshComponent* SiteRock(AActor* Owner, USceneComponent* Parent, int32 Which, const FVector& Size, const FVector& Base, const FRotator& Rot, UMaterialInterface* Mat, bool bCollide, float Sink = 10.f)
	{
		UStaticMesh* Mesh = SiteRockMesh(Which);
		if (!Mesh) return nullptr;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
		C->SetStaticMesh(Mesh);
		C->SetupAttachment(Parent);
		const FBox B = Mesh->GetBoundingBox();
		const FVector S = B.GetSize();
		const FVector Scale(Size.X / FMath::Max(1.f, S.X), Size.Y / FMath::Max(1.f, S.Y), Size.Z / FMath::Max(1.f, S.Z));
		C->SetRelativeScale3D(Scale);
		C->SetRelativeRotation(Rot);
		C->SetRelativeLocation(Base + Rot.RotateVector(FVector(-B.GetCenter().X * Scale.X, -B.GetCenter().Y * Scale.Y, -B.Min.Z * Scale.Z - Sink)));
		if (Mat) C->SetMaterial(0, Mat);
		C->SetCollisionProfileName(bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
		C->SetCanEverAffectNavigation(false);
		C->RegisterComponent();
		return C;
	}

	UBoxComponent* SiteBlock(AActor* Owner, USceneComponent* Parent, const FVector& Centre, const FVector& Half, const FRotator& Rot = FRotator::ZeroRotator)
	{
		UBoxComponent* B = NewObject<UBoxComponent>(Owner);
		B->SetupAttachment(Parent);
		B->SetBoxExtent(Half);
		B->SetRelativeLocation(Centre);
		B->SetRelativeRotation(Rot);
		B->SetCollisionProfileName(TEXT("BlockAll"));
		B->SetCanEverAffectNavigation(false);
		B->RegisterComponent();
		return B;
	}

	UPointLightComponent* SiteLight(AActor* Owner, USceneComponent* Parent, const FVector& At, const FLinearColor& Colour, float Intensity, float Radius)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(Owner);
		L->SetupAttachment(Parent);
		L->SetRelativeLocation(At);
		L->SetLightColor(Colour);
		L->SetIntensity(Intensity);
		L->SetAttenuationRadius(Radius);
		L->SetCastShadows(false);
		L->RegisterComponent();
		return L;
	}

	/** The ground under a point of an actor's (local XY), as a local Z: rocks and posts sit on uneven ground. */
	float SiteGroundZ(const AActor* Owner, const FVector2D& Local, float Fallback = 0.f)
	{
		const FTransform T = Owner->GetActorTransform();
		const FVector W = T.TransformPosition(FVector(Local, 0.f));
		// On a runtime land (the Wasteland) the ground is its height function: its chunks may not have collision yet.
		const float LandZ = WRLand::GroundZAt(W, TNumericLimits<float>::Lowest());
		// (an actor deep under the land's ground, the Watchers' Vault's shrine in the catacombs, stands on its room's floor:
		// its standing stones and cairns stood on the downs' grass 40 m over it, a ring of stones in the open with no shrine)
		// (nor one on a sky island: its stones' runes and cairns stood on the land half a kilometre under it, 12-28)
		const bool bUnder = LandZ > TNumericLimits<float>::Lowest() && FMath::Abs(LandZ - W.Z) > 900.f;
		if (LandZ > TNumericLimits<float>::Lowest() && !bUnder) return T.InverseTransformPosition(FVector(W.X, W.Y, LandZ)).Z;
		FHitResult Hit;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(WRSiteGround), false, Owner);
		if (Owner->GetWorld()->LineTraceSingleByChannel(Hit, W + FVector(0, 0, bUnder ? 150.f : 1500.f), W - FVector(0, 0, bUnder ? 600.f : 3000.f), ECC_WorldStatic, Q) && Cast<APawn>(Hit.GetActor()) == nullptr)
		{
			return T.InverseTransformPosition(Hit.ImpactPoint).Z;
		}
		return Fallback;
	}

	/** An inuksuk (two legs, a lintel, a body, arms, a head) in stone, ~1.5 m. */
	void SiteInuksuk(FKit& K, const FSurf& S, const FVector& At, float Yaw)
	{
		const FRotator R(0.f, Yaw, 0.f);
		const auto P = [&](const FVector& L) { return At + R.RotateVector(L); };
		K.Add(S, FVector(28, 30, 55), P(FVector(0, -22, 27)), R);
		K.Add(S, FVector(26, 28, 52), P(FVector(0, 22, 26)), R);
		K.Add(S, FVector(36, 82, 20), P(FVector(0, 0, 64)), R);
		K.Add(S, FVector(34, 46, 40), P(FVector(0, 0, 94)), R);
		K.Add(S, FVector(22, 120, 14), P(FVector(0, 0, 120)), R);
		K.Add(S.Dim(0.92f), FVector(26, 26, 26), P(FVector(0, 0, 140)), R);
	}

	/** A slag cairn: three rough stones stacked, the top one glassy. */
	void SiteCairn(AActor* Owner, USceneComponent* Parent, const FVector& At, int32 Seed, UMaterialInterface* Mat, UMaterialInterface* Glass)
	{
		SiteRock(Owner, Parent, Seed, FVector(70, 60, 45), At, FRotator(0.f, Seed * 37.f, 0.f), Mat, true, 8.f);
		SiteRock(Owner, Parent, Seed + 1, FVector(52, 48, 36), At + FVector(0, 0, 36), FRotator(0.f, Seed * 71.f, 4.f), Mat, false, 0.f);
		SiteRock(Owner, Parent, Seed + 2, FVector(34, 30, 26), At + FVector(0, 0, 64), FRotator(0.f, Seed * 13.f, -5.f), Glass ? Glass : Mat, false, 0.f);
	}
}

using namespace WRSiteLook;

// The Swamp's five shrines (cooks/biome-swamp.md 2.11): the Coven's own fire-places, each its own thing on the common
// dais. Palette: bone, bronze gone brown, cypress black, garnet bloodmoss; the fire burns low and dark red.
namespace WRSwampShrine
{
	/** 0 Tithe Mound (bronze bowl), 1 Salt Cross, 2 Root altar, 3 Cage brazier, 4 Falls (bone brazier). */
	int32 Variant(FName Id)
	{
		const FString S = Id.ToString();
		return S.Contains(TEXT("tithe")) ? 0 : S.Contains(TEXT("salt")) ? 1 : S.Contains(TEXT("root")) ? 2 : S.Contains(TEXT("cage")) ? 3 : 4;
	}

	void Build(FKit& K, int32 V, float R, float BowlZ, const TFunctionRef<float(const FVector2D&)>& Ground)
	{
		const FSurf Bone = FSurf::Stone(FLinearColor(FColor(214, 205, 184)) * 0.62f, 0.8f);
		const FSurf BoneOld = FSurf::Stone(FLinearColor(FColor(180, 168, 140)) * 0.5f, 0.85f);
		const FSurf Bronze = FSurf::Steel(FLinearColor(FColor(110, 78, 40)) * 0.55f, 0.55f);
		const FSurf Iron = FSurf::Steel(FLinearColor(FColor(138, 59, 30)) * 0.18f, 0.75f);   // rust #8A3B1E gone dark
		const FSurf Cypress = FSurf::Wood(FLinearColor(0.03f, 0.026f, 0.022f));
		const FSurf Drift = FSurf::Wood(FLinearColor(FColor(170, 160, 140)) * 0.45f);
		const FSurf Salt = FSurf::Glaze(FLinearColor(FColor(230, 225, 211)) * 0.8f, 0.6f);
		const FSurf RootS = FSurf::Wood(FLinearColor(FColor(92, 58, 42)) * 0.45f);
		const FSurf Moss = FSurf::Moss(FLinearColor(FColor(150, 24, 32)) * 0.5f);            // bloodmoss garnet
		const FSurf Cord = FSurf::Cloth(FLinearColor(0.12f, 0.1f, 0.07f));
		const auto At = [&](float X, float Y, float Lift = 0.f) { return FVector(X, Y, Ground(FVector2D(X, Y)) + Lift); };
		// Every swamp shrine: bone slabs laid round the dais foot and garnet bloodmoss creeping up its lowest tier.
		for (int32 i = 0; i < 14; ++i)
		{
			const float A = 25.7f * i + 8.f;
			const float Ca = FMath::Cos(FMath::DegreesToRadians(A)), Sa = FMath::Sin(FMath::DegreesToRadians(A));
			if (FMath::Abs(Sa) < 0.35f && Ca > 0.f) continue;   // the steps
			const FVector P = At(Ca * (R + 70.f), Sa * (R + 70.f), 3.f);
			// (12-28: clean white boards and red discs, set out like tiles: old worn slabs sunk in the mud, moss heaped on them)
			K.Add(FSurf::Stone(BoneOld.Color * (0.55f + 0.2f * K.Rand(P, 2)), 0.9f), FVector(56.f + 14.f * K.Rand(P, 5), 36.f, 12.f), P - FVector(0, 0, 4.f), FRotator(5.f * K.Jit(P, 6), A + 90.f + 16.f * K.Jit(P, 7), 5.f * K.Jit(P, 3)), EWRLookMesh::ShrineStep);
			for (int32 m = 0; m < 2; ++m) K.Add(Moss.Dim(0.8f + 0.4f * K.Rand(P, 8 + m)), FVector(38.f + 34.f * K.Rand(P, 4 + m), 28.f + 14.f * K.Rand(P, 12 + m), 11.f), P + FVector(0, 0, 3.f) - FVector(Ca, Sa, 0.f) * (30.f + 26.f * m) + FVector(-Sa, Ca, 0.f) * 22.f * K.Jit(P, 14 + m), FRotator(0.f, 360.f * K.Rand(P, 16 + m), 0.f), EWRLookMesh::MossPad);
		}
		// Two bone lanterns flank the steps (lit with the shrine).
		for (const float Sd : { -1.f, 1.f })
		{
			const FVector B = At(R + 150.f, Sd * 170.f);
			K.Rod(Bone, B - FVector(0, 0, 30.f), B + FVector(0, 0, 190.f), 9.f);
			K.Rod(Bone, B + FVector(0, 0, 180.f), B + FVector(28.f, 0, 196.f), 5.f);
			for (int32 r = 0; r < 6; ++r) K.Rod(Bone, B + FVector(28.f, 0, 150.f) + FRotator(0.f, 60.f * r, 0.f).Vector() * 11.f, B + FVector(28.f, 0, 186.f) + FRotator(0.f, 60.f * r, 0.f).Vector() * 6.f, 2.f);
			K.Add(FSurf::Lit(FLinearColor(0.9f, 0.32f, 0.12f), 0.5f), FVector(10.f, 10.f, 18.f), B + FVector(28.f, 0, 164.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		}
		if (V == 0)
		{
			// The Tithe Mound's Great Shrine: the iron bowl lined with a broad bronze tithe bowl, worn green-brown, its
			// rim notched where the Coven's cups rested; a stone channel runs from it off the back of the dais and down
			// the mound toward the Throat (2.20: every basin drains toward her). A ring of fetish posts round the mound.
			K.Disc(Bronze, FVector(0, 0, BowlZ + 2.f), FVector::UpVector, 150.f, 10.f);
			for (int32 i = 0; i < 12; ++i) K.Add(Bronze.Dim(0.8f), FVector(10.f, 8.f, 6.f), FVector(0, 0, BowlZ + 9.f) + FRotator(0.f, 30.f * i, 0.f).Vector() * 72.f, FRotator(0.f, 30.f * i, 0.f));
			for (int32 c = 0; c < 8; ++c)
			{
				const FVector P0 = At(-R * 0.5f - c * 110.f, 0.f, 6.f);
				K.Add(FSurf::Stone(FLinearColor(0.08f, 0.075f, 0.07f), 0.9f), FVector(112.f, 40.f, 14.f), P0, FRotator(-3.f, 0.f, 0.f));
				K.Add(FSurf::Glaze(FLinearColor(FColor(74, 10, 15)) * 0.4f, 0.3f), FVector(108.f, 14.f, 2.f), P0 + FVector(0, 0, 7.f), FRotator(-3.f, 0.f, 0.f));
			}
			for (int32 i = 0; i < 8; ++i)
			{
				const float A = 45.f * i + 22.5f;
				const FVector P = At(FMath::Cos(FMath::DegreesToRadians(A)) * (R + 520.f), FMath::Sin(FMath::DegreesToRadians(A)) * (R + 520.f));
				K.Rod(Bone, P - FVector(0, 0, 40.f), P + FVector(0, 0, 230.f), 8.f);
				K.Add(Bone, FVector(22.f, 14.f, 16.f), P + FVector(0, 0, 240.f), FRotator(0.f, A + 180.f, 0.f));   // the crow skull
				K.Spike(BoneOld, P + FVector(0, 0, 240.f) + FRotator(0.f, A + 180.f, 0.f).Vector() * 10.f, FRotator(-10.f, A + 180.f, 0.f).Vector(), 7.f, 22.f);
			}
		}
		else if (V == 1)
		{
			// The Salt Cross: a driftwood cross behind the bowl, bleached and furred with salt where the spray dried on
			// it, lashed at the crossing; salt cakes heaped on the dais foot (the Bloat's counter, offered here).
			const FVector B(-R * 0.62f, 0.f, 70.f);
			K.Rod(Drift, B - FVector(0, 0, 40.f), B + FVector(0, 0, 420.f), 26.f);
			K.Rod(Drift, B + FVector(0, -150.f, 300.f), B + FVector(4.f, 150.f, 312.f), 20.f);
			for (int32 w = 0; w < 5; ++w) K.Rod(Cord, B + FVector(14.f, -20.f, 296.f + w * 5.f), B + FVector(14.f, 20.f, 310.f - w * 5.f), 2.f);
			for (int32 i = 0; i < 16; ++i)
			{
				const float T = K.Rand(FVector(i, 0, 0), 5);
				const bool bArm = i % 3 == 0;
				const FVector P = bArm ? B + FVector(14.f, FMath::Lerp(-140.f, 140.f, T), 306.f) : B + FVector(14.f, 0.f, FMath::Lerp(20.f, 400.f, T));
				K.Add(Salt, FVector(8.f, 22.f + 14.f * T, 14.f + 10.f * T), P, FRotator(0.f, 0.f, 30.f * K.Jit(P, 6)), EWRLookMesh::Cylinder);
			}
			for (int32 i = 0; i < 7; ++i) K.Add(Salt.Dim(0.95f), FVector(34.f, 26.f, 14.f), At(R + 40.f, -R * 0.6f + 28.f * i, 7.f + 14.f * (i % 2)), FRotator(0.f, 20.f * i, 0.f));
		}
		else if (V == 2)
		{
			// The Root altar: prop roots of the Cathedral's mangrove spring from the mud round the dais and arch over the
			// bowl, meeting in a knot 6 m up; the front stays open for the steps.
			const FVector Knot(0.f, 0.f, 620.f);
			for (int32 r = 0; r < 6; ++r)
			{
				const float A = 60.f * r + 30.f;
				if (FMath::Abs(FMath::FindDeltaAngleDegrees(A, 0.f)) < 25.f) continue;
				const FVector Foot = At(FMath::Cos(FMath::DegreesToRadians(A)) * (R + 260.f), FMath::Sin(FMath::DegreesToRadians(A)) * (R + 260.f), -30.f);
				FVector Prev = Foot;
				for (int32 s = 1; s <= 8; ++s)
				{
					const float T = s / 8.f;
					const FVector P = FMath::Lerp(Foot, Knot, T) + FVector(0, 0, FMath::Sin(T * PI) * 260.f);
					K.Rod(RootS.Dim(0.9f + 0.15f * K.Rand(P, r)), Prev, P, FMath::Lerp(46.f, 26.f, T));
					Prev = P;
				}
			}
			K.Add(RootS, FVector(110.f, 110.f, 90.f), Knot, FRotator(0.f, 20.f, 0.f), EWRLookMesh::Cylinder);
			for (int32 i = 0; i < 9; ++i) K.Spike(RootS.Dim(0.8f), At(FMath::Cos(i * 0.7f) * (R + 120.f + 40.f * (i % 3)), FMath::Sin(i * 0.7f) * (R + 120.f + 40.f * (i % 3))), FVector::UpVector, 8.f, 30.f + 12.f * (i % 4));
		}
		else if (V == 3)
		{
			// The Cage brazier: the fire burns inside an iron gibbet cage hung from a gallows of two cypress posts and a
			// beam, its chain wound round the beam; the cage's foot rests in the bowl.
			const float CZ0 = BowlZ - 10.f, CZ1 = BowlZ + 210.f;
			for (int32 b = 0; b < 10; ++b)
			{
				const FVector O = FRotator(0.f, 36.f * b, 0.f).Vector() * 74.f;
				K.Rod(Iron, FVector(O.X, O.Y, CZ0), FVector(O.X * 0.9f, O.Y * 0.9f, CZ1), 4.f);
			}
			for (const float Z : { CZ0, CZ0 + 110.f, CZ1 }) K.Disc(Iron, FVector(0, 0, Z), FVector::UpVector, Z == CZ1 ? 136.f : 150.f, 4.f);
			K.Add(Iron, FVector(130.f, 130.f, 40.f), FVector(0, 0, CZ1 + 18.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			const float BeamZ = CZ1 + 260.f;
			for (const float Y : { -260.f, 260.f }) K.Rod(Cypress, At(0.f, Y, -60.f), FVector(0.f, Y, BeamZ + 20.f), 24.f);
			K.Rod(Cypress, FVector(0.f, -300.f, BeamZ), FVector(0.f, 300.f, BeamZ), 22.f);
			for (int32 l = 0; l < 8; ++l) K.Rod(Iron, FVector(0, 0, CZ1 + 40.f + l * 26.f), FVector(0, 0, CZ1 + 62.f + l * 26.f), 3.f);
			for (int32 w = 0; w < 4; ++w) K.Disc(Iron, FVector(0.f, -12.f + 8.f * w, BeamZ), FVector::RightVector, 30.f, 3.f);
		}
		else
		{
			// The Falls shrine: the bowl ringed by a ribcage of bones arching over it (a Mudhulk's, by the size), its skull
			// at the front looking out at the falls; the bones sweat in the mist.
			for (int32 r = 0; r < 7; ++r)
			{
				const float Y = -150.f + r * 50.f;
				for (const float Sd : { -1.f, 1.f })
				{
					FVector Prev(Sd * 120.f, Y, 80.f);
					for (int32 s = 1; s <= 5; ++s)
					{
						const float A = s / 5.f * 150.f;
						const FVector P(Sd * (120.f * FMath::Cos(FMath::DegreesToRadians(A * 0.5f))), Y, 80.f + 260.f * FMath::Sin(FMath::DegreesToRadians(A * 0.6f)));
						K.Rod(Bone, Prev, P, 11.f);
						Prev = P;
					}
				}
			}
			K.Rod(Bone, FVector(0.f, -200.f, 330.f), FVector(0.f, 200.f, 330.f), 18.f);   // the spine over the ribs
			const FVector Skull(R * 0.55f, 0.f, 110.f);
			K.Add(Bone, FVector(110.f, 80.f, 70.f), Skull, FRotator(-8.f, 0.f, 0.f), EWRLookMesh::Cylinder);
			K.Add(Bone, FVector(90.f, 60.f, 22.f), Skull + FVector(60.f, 0.f, -26.f), FRotator(-8.f, 0.f, 0.f));
			for (const float Sd : { -1.f, 1.f }) K.Disc(FSurf::Stone(FLinearColor(0.01f, 0.01f, 0.01f)), Skull + FVector(44.f, Sd * 22.f, 12.f), FVector::ForwardVector, 20.f, 4.f);
			for (const float Sd : { -1.f, 1.f }) K.Spike(BoneOld, Skull + FVector(-20.f, Sd * 40.f, 30.f), FVector(-0.6f, Sd * 0.5f, 0.6f), 16.f, 70.f);
		}
	}
}

// ================================================================================================ AWRShrine

AWRShrine::AWRShrine()
{
	bReplicates = true;
	bAlwaysRelevant = true;   // the map lists every one, and its fire is a landmark from across the land
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AWRShrine::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWRShrine, ShrineId);
	DOREPLIFETIME(AWRShrine, Biome);
	DOREPLIFETIME(AWRShrine, DisplayName);
	DOREPLIFETIME(AWRShrine, bGreat);
	DOREPLIFETIME(AWRShrine, bLit);
	DOREPLIFETIME(AWRShrine, bHeld);
	DOREPLIFETIME(AWRShrine, bGuarded);
	DOREPLIFETIME(AWRShrine, KindleDoneAt);
	DOREPLIFETIME(AWRShrine, Kindler);
}

FVector AWRShrine::BowlLocation() const
{
	return GetActorLocation() + FVector(0.f, 0.f, bGreat ? 235.f : 215.f);
}

FVector AWRShrine::StandSpot() const
{
	return GetActorTransform().TransformPosition(FVector(205.f * (bGreat ? 1.3f : 1.f), 0.f, 45.f));
}

void AWRShrine::BeginPlay()
{
	Super::BeginPlay();
	BuildLook();
	OnRep_Fire();
}

void AWRShrine::BuildLook()
{
	if (bLookBuilt) return;
	bLookBuilt = true;
	const float Sc = bGreat ? 1.3f : 1.f;
	const float R = 300.f * Sc;
	const FColor RockC = SiteColour(Biome, TEXT("rock"), FColor(30, 27, 25));
	const FColor AltC = SiteColour(Biome, TEXT("rockAlt"), FColor(52, 44, 38));
	const bool bFrost = Biome == TEXT("tundra");
	// Collision, every machine: the three dais tiers (an octagon of two crossed boxes each), the steps, the pillar.
	const float Tiers[3][3] = { { R, -60.f, 20.f }, { R * 0.78f, 20.f, 45.f }, { R * 0.56f, 45.f, 70.f } };
	for (const auto& T : Tiers)
	{
		const float Half = T[0] * 0.92f;
		for (const float Yaw : { 0.f, 45.f }) SiteBlock(this, RootComponent, FVector(0, 0, (T[1] + T[2]) * 0.5f), FVector(Half * 0.92f, Half * 0.92f, (T[2] - T[1]) * 0.5f), FRotator(0.f, Yaw, 0.f));
	}
	// Down from the lowest tier's front (+X) where the ground falls away there: worn doorsteps, each 22 cm lower. (12-28: a
	// block of three stairs stood here, up to the top tier's height and down again to the lowest behind it: the tiers are
	// the stairs.)
	TArray<FVector2D> Steps;   // (x, top)
	TArray<float> StepDeep;    // how far each goes down: to the ground under its lowest corner
	for (int32 s = 0; s < 7; ++s)
	{
		const FVector2D Step(R + 26.f + 52.f * s, s == 0 ? FMath::Max(-2.f, SiteGroundZ(this, FVector2D(R + 26.f, 0.f)) + 7.f) : Steps.Last().Y - 22.f);
		if (s > 0 && SiteGroundZ(this, FVector2D(Step.X, 0.f)) > Step.Y - 5.f) break;
		if (Step.Y > 19.f) break;   // (the ground stands as high as the tier: walk on)
		Steps.Add(Step);
		float Under = Step.Y - 40.f;
		for (const float Ex : { -28.f, 28.f }) for (const float Ey : { -90.f, 90.f }) Under = FMath::Min(Under, SiteGroundZ(this, FVector2D(Step.X + Ex, Ey * Sc)));
		const float Deep = StepDeep.Add_GetRef(FMath::Clamp(Step.Y - Under + 15.f, 70.f, 420.f));
		SiteBlock(this, RootComponent, FVector(Step.X, 0.f, Step.Y - Deep * 0.5f), FVector(30.f, 95.f * Sc, Deep * 0.5f));
	}
	// Where the ground falls away under the lowest tier (it goes 60 cm down), a footing of masonry down to it.
	float Low = 0.f;
	for (int32 i = 0; i < 12; ++i) Low = FMath::Min(Low, SiteGroundZ(this, FVector2D(FRotator(0.f, 30.f * i, 0.f).Vector() * R)));
	const float Footing = Low < -45.f ? FMath::Min(-Low + 40.f, 700.f) : 0.f;
	if (Footing > 0.f)
	{
		for (const float Yaw : { 0.f, 45.f }) SiteBlock(this, RootComponent, FVector(0, 0, -Footing * 0.5f), FVector(R * 0.84f, R * 0.84f, Footing * 0.5f), FRotator(0.f, Yaw, 0.f));
	}
	SiteBlock(this, RootComponent, FVector(0, 0, 130.f), FVector(32.f, 32.f, 62.f));

	if (GetNetMode() == NM_DedicatedServer) return;

	TArray<FWRLookBlock> Blocks;
	FKit K(GetActorTransform(), Blocks);
	// (12-28: in the land's rock with a little of its second colour, not in that colour outright: the desert's was brick red,
	// the forest's lime)
	FLinearColor RockL = FMath::Lerp(SiteLin(RockC), SiteLin(AltC), 0.2f);
	RockL = FMath::Lerp(RockL, FLinearColor(RockL.GetLuminance(), RockL.GetLuminance(), RockL.GetLuminance()), 0.35f) * WRTune(TEXT("shrine.stoneTone"), 0.62f);
	const FSurf Stone = FSurf::Rock(FLinearColor(RockL.R, RockL.G, RockL.B), 0.9f);
	const FSurf Dark = Stone.Dim(0.8f);
	const FSurf Iron = FSurf::Steel(FLinearColor(0.035f, 0.032f, 0.03f), 0.62f);
	const FSurf Rust = FSurf::Steel(FLinearColor(0.09f, 0.045f, 0.025f), 0.7f);
	// (12-28: carved pieces, make_meshes.py's shrine set. They were blocks: gear-toothed flags, a stair to nowhere, tubes of
	// light standing beside the stones.) The dais: three round tiers of dressed stones, each a step up of 25 cm.
	K.Add(Stone, FVector(2.f * R, 2.f * R, 132.f), FVector(0, 0, 6.f), FRotator(0.f, 360.f * K.Rand(FVector::ZeroVector, 5), 0.f), EWRLookMesh::ShrineDais);
	if (Footing > 0.f) K.Add(FSurf::Stone(FLinearColor(RockL.R, RockL.G, RockL.B) * 0.8f, 0.92f), FVector(2.f * R - 14.f, 2.f * R - 14.f, Footing - 20.f), FVector(0, 0, -20.f - (Footing - 20.f) * 0.5f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
	for (int32 s = 0; s < Steps.Num(); ++s) K.Add(Stone.Dim(0.94f + 0.08f * K.Rand(FVector(s, 0, 0), 6)), FVector(60.f, 190.f * Sc, StepDeep[s]), FVector(Steps[s].X, 0.f, Steps[s].Y - StepDeep[s] * 0.5f), FRotator(0.f, s % 2 ? 0.8f : -0.6f, 0.f), EWRLookMesh::ShrineStep);
	// The pillar, and the fire-bowl on it.
	const float BowlZ = (bGreat ? 235.f : 215.f) - 20.f;
	K.Add(Stone.Dim(1.05f), FVector(88.f, 88.f, BowlZ - 7.f - 69.f), FVector(0, 0, (BowlZ - 7.f + 69.f) * 0.5f), FRotator(0.f, 22.5f, 0.f), EWRLookMesh::ShrinePillar);
	K.Add(Iron, FVector(132.f, 132.f, 40.f), FVector(0, 0, BowlZ + 10.f), FRotator(0.f, 30.f, 0.f), EWRLookMesh::ShrineBowl);
	// Coals and ash in the bowl (they glow under the flames once it's lit), burned ends of logs lying in them.
	K.Add(FSurf::Lit(FLinearColor(0.35f, 0.08f, 0.02f), 0.6f), FVector(100.f, 100.f, 15.f), FVector(0, 0, BowlZ + 9.f), FRotator::ZeroRotator, EWRLookMesh::MossPad);
	for (int32 i = 0; i < 5; ++i)
	{
		const FVector Dir = FRotator(0.f, 74.f * i + 20.f, 0.f).Vector(), Side(-Dir.Y, Dir.X, 0.f);
		K.Rod(FSurf::Rock(FLinearColor(0.012f, 0.010f, 0.009f), 0.95f), FVector(0, 0, BowlZ + 14.f) - Dir * 12.f + Side * 6.f, FVector(0, 0, BowlZ + 24.f) + Dir * (30.f + 6.f * (i % 3)) + Side * 4.f, 9.f + 2.f * (i % 2));
	}
	// The standing stones: dressed flat toward the fire, runes cut down them (the shrine's people), kept faint: they read at
	// night. The front arc stays open for the way up.
	const int32 Stones = bGreat ? 9 : 7;
	const auto StoneAt = [&](int32 i, float& A, float& H)
	{
		A = 40.f + (280.f / (Stones - 1)) * i;
		const FVector Out = FRotator(0.f, A, 0.f).Vector();
		H = (150.f + 95.f * FWRBuildLook::Hash01(GetActorTransform().TransformPosition(Out * 100.f), 9)) * Sc;
		const FVector At = Out * (R + 110.f * Sc);
		return At + FVector(0, 0, SiteGroundZ(this, FVector2D(At)) + H * 0.5f - 14.f);
	};
	for (int32 i = 0; i < Stones; ++i)
	{
		float A = 0.f, H = 0.f;
		const FVector At = StoneAt(i, A, H);
		const FRotator Lean(4.f * FMath::Sin(i * 1.7f), A, 3.f * FMath::Cos(i * 2.3f));
		const FVector Size(44.f * Sc, 78.f * Sc, H);
		const bool bB = i % 2 == 1;
		K.Add(Stone.Dim(0.85f + 0.2f * K.Rand(At, 11)), Size, At, Lean, bB ? EWRLookMesh::ShrineStoneB : EWRLookMesh::ShrineStoneA);
		K.Add(FSurf::Lit(bFrost ? FLinearColor(0.45f, 0.65f, 1.f) : FLinearColor(0.55f, 0.75f, 1.f), 0.35f), Size, At, Lean, bB ? EWRLookMesh::ShrineRunesB : EWRLookMesh::ShrineRunesA);
	}
	// Storm peaks: a copper rod rises out of the bowl, guyed to the pillar; its tip is the brazier (the spark runs up
	// it when the shrine is kindled: shrine.storm), and the standing stones carry thunder marks.
	if (Biome == TEXT("storm_peaks"))
	{
		const FSurf Verd = FSurf::Steel(FLinearColor(FColor(78, 154, 132)) * 0.55f, 0.62f);
		const FSurf Cop = FSurf::Steel(FLinearColor(FColor(184, 115, 51)) * 0.75f, 0.38f);
		K.Rod(Verd, FVector(0, 0, BowlZ - 10.f), FVector(0, 0, BowlZ + 420.f), 14.f);
		K.Rod(Verd, FVector(0, 0, BowlZ + 420.f), FVector(0, 0, BowlZ + 620.f), 9.f);
		K.Spike(Cop, FVector(0, 0, BowlZ + 620.f), FVector::UpVector, 10.f, 60.f);
		for (int32 i = 0; i < 3; ++i)
		{
			const FRotator Rot(0.f, 120.f * i, 0.f);
			K.Rod(Verd, FVector(0, 0, BowlZ + 300.f), FVector(0, 0, BowlZ) + Rot.Vector() * 58.f, 2.5f);
		}
	}
	// The Swamp's five: each its own brazier and dressing (cook 2.11).
	if (Biome == TEXT("swamp"))
	{
		WRSwampShrine::Build(K, WRSwampShrine::Variant(ShrineId), R, BowlZ, [this](const FVector2D& L) { return SiteGroundZ(this, L); });
	}
	// Biome dressing at the dais foot.
	if (Biome == TEXT("swamp"))
	{
		// Cypress knees standing out of the mud round the dais (the swamp's own cairns).
		for (int32 i = 0; i < 7; ++i)
		{
			const float A = 51.f * i + 70.f;
			const FVector At = FRotator(0.f, A, 0.f).Vector() * (R + 260.f + 60.f * K.Rand(FVector(A, 0, 0), 7));
			K.Spike(FSurf::Wood(FLinearColor(0.07f, 0.06f, 0.05f)), At + FVector(0, 0, SiteGroundZ(this, FVector2D(At)) - 10.f), FVector::UpVector, 22.f + 10.f * (i % 3), 50.f + 20.f * (i % 4));
		}
	}
	else if (Biome == TEXT("wasteland"))
	{
		// The Wasteland's dais foot (biome-void 2.11): grey ash drifted against it, a ring of thrown stones left by the
		// newcomers who came to count rifts, and black voidglass splinters fused where an old tear once touched.
		const FSurf Glass = FSurf::Glaze(FLinearColor(0.004f, 0.0035f, 0.006f), 0.12f);
		const FSurf Ash = FSurf::Stone(FLinearColor(FColor(154, 149, 140)), 0.97f);
		for (int32 i = 0; i < 14; ++i)
		{
			const float A = 360.f / 14.f * i + 9.f * K.Jit(FVector(i, 3, 0), 1);
			const FVector At = FRotator(0.f, A, 0.f).Vector() * (R + 70.f + 40.f * K.Rand(FVector(A, 1, 0), 2));
			K.Add(Ash, FVector(16.f, 13.f, 10.f), At + FVector(0, 0, SiteGroundZ(this, FVector2D(At)) + 4.f), FRotator(0.f, A * 3.f, 0.f));
		}
		for (int32 i = 0; i < 7; ++i)
		{
			const float A = 51.f * i + 20.f;
			const FVector At = FRotator(0.f, A, 0.f).Vector() * (R + 30.f + 50.f * K.Rand(FVector(A, 0, 0), 4));
			K.Spike(Glass, At + FVector(0, 0, SiteGroundZ(this, FVector2D(At)) - 4.f), FVector(0.25f * FMath::Cos(A), 0.25f * FMath::Sin(A), 1.f).GetSafeNormal(), 6.f + 3.f * (i % 3), 26.f + 14.f * (i % 4));
			K.Add(Ash, FVector(90.f, 46.f, 5.f), At + FVector(0, 0, SiteGroundZ(this, FVector2D(At)) + 1.f), FRotator(0.f, A, 0.f));
		}
	}
	else if (Biome == TEXT("graveyard"))
	{
		// (look round 4: the Graveyard's shrines took the sulfur crust below, its pale green scabs read as tiles dropped on
		// the turf, and on the Watchers' Vault's flags) The mourners' candles guttered out at the dais foot: pools of old wax,
		// stubs burned down to them, a few still standing near full height.
		const FSurf Wax = FSurf::Glaze(FLinearColor(FColor(214, 200, 168)) * 0.5f, 0.5f);
		for (int32 i = 0; i < 11; ++i)
		{
			const float A = 33.f * i + 14.f + 8.f * K.Jit(FVector(i, 5, 0), 1);
			const FVector At = FRotator(0.f, A, 0.f).Vector() * (R + 30.f + 40.f * K.Rand(FVector(A, 2, 0), 3));
			const float Gz = SiteGroundZ(this, FVector2D(At));
			const float Stub = 3.f + 20.f * K.Rand(FVector(A, 4, 0), 5);
			K.Add(Wax, FVector(20.f + 16.f * K.Rand(At, 6), 16.f + 10.f * K.Rand(At, 7), 2.f), At + FVector(0, 0, Gz + 0.5f), FRotator(0.f, A * 2.f, 0.f), EWRLookMesh::Cylinder);
			K.Add(Wax, FVector(5.f, 5.f, Stub), At + FVector(0, 0, Gz + 1.f + Stub * 0.5f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		}
	}
	else if (Biome == TEXT("storm_peaks"))
	{
		// Thunder marks (six-petal rosettes) cut into flat stones laid at the dais foot.
		for (int32 i = 0; i < 6; ++i)
		{
			const float A = 60.f * i + 30.f;
			const FVector At = FRotator(0.f, A, 0.f).Vector() * (R + 40.f);
			const FVector Base = At + FVector(0, 0, SiteGroundZ(this, FVector2D(At)) + 6.f);
			K.Add(Stone.Dim(1.1f), FVector(70.f, 70.f, 10.f), Base, FRotator(0.f, A, 0.f));
			for (int32 p = 0; p < 6; ++p) K.Add(Dark, FVector(26.f, 8.f, 1.5f), Base + FVector(0, 0, 6.f) + FRotator(0.f, A + 60.f * p, 0.f).Vector() * 13.f, FRotator(0.f, A + 60.f * p, 0.f));
		}
	}
	else if (bFrost)
	{
		const FSurf Granite = FSurf::Stone(SiteLin(RockC), 0.85f);
		for (const float Side : { -1.f, 1.f })
		{
			const FVector At(R + 160.f, Side * 190.f * Sc, 0.f);
			SiteInuksuk(K, Granite, At + FVector(0, 0, SiteGroundZ(this, FVector2D(At))), 0.f);
		}
		// Prayer strips on a cord between the two stones beside the steps: red, blue, yellow, the band's colours.
		const FVector A0 = FRotator(0.f, 40.f, 0.f).Vector() * (R + 110.f) + FVector(0, 0, 150.f + SiteGroundZ(this, FVector2D(FRotator(0.f, 40.f, 0.f).Vector() * (R + 110.f))));
		const FVector A1 = FRotator(0.f, 320.f, 0.f).Vector() * (R + 110.f) + FVector(0, 0, 150.f + SiteGroundZ(this, FVector2D(FRotator(0.f, 320.f, 0.f).Vector() * (R + 110.f))));
		K.Rod(FSurf::Cloth(FLinearColor(0.25f, 0.2f, 0.14f)), A0, A1, 1.6f);
		static const FLinearColor Band[3] = { FLinearColor(0.6f, 0.04f, 0.03f), FLinearColor(0.03f, 0.1f, 0.45f), FLinearColor(0.75f, 0.55f, 0.04f) };
		for (int32 i = 1; i < 10; ++i)
		{
			const FVector P = FMath::Lerp(A0, A1, i / 10.f) - FVector(0, 0, 8.f * FMath::Sin(PI * i / 10.f));
			K.Add(FSurf::Cloth(Band[i % 3]), FVector(1.f, 10.f, 34.f), P - FVector(0, 0, 18.f), FRotator(0.f, (A1 - A0).Rotation().Yaw, 4.f * K.Jit(P, 2)));
		}
	}
	else if (Biome == TEXT("ocean"))
	{
		// (Ocean look round 5: the sulfur crust below took the Ocean's sea-green accent, and its glazed scabs drew as cyan
		// tiles round the Reef Lighthouse's dais) The tide's leavings at the dais foot: dark wrack in tangles, a few shells
		// and a bleached stick of driftwood.
		const FSurf Wrack = FSurf::Stone(FLinearColor(FColor(58, 54, 30)) * 0.4f, 0.45f);
		const FSurf Shell = FSurf::Stone(FLinearColor(FColor(214, 206, 188)) * 0.55f, 0.6f);
		const FSurf Drift = FSurf::Stone(FLinearColor(FColor(168, 160, 146)) * 0.5f, 0.85f);
		for (int32 i = 0; i < 10; ++i)
		{
			const float A = 36.f * i + 9.f + 10.f * K.Jit(FVector(i, 7, 0), 1);
			const FVector At = FRotator(0.f, A, 0.f).Vector() * (R + 25.f + 55.f * K.Rand(FVector(A, 3, 0), 2));
			const float Gz = SiteGroundZ(this, FVector2D(At));
			for (int32 s = 0; s < 3; ++s)
			{
				const FVector Off = FRotator(0.f, A + 50.f * s, 0.f).Vector() * (12.f * s);
				K.Add(Wrack, FVector(46.f + 30.f * K.Rand(At, s + 4), 7.f + 4.f * K.Rand(At, s + 7), 3.f), At + Off + FVector(0, 0, Gz + 1.5f), FRotator(0.f, A * 1.7f + 61.f * s, 0.f));
			}
			if (i % 2 == 0) K.Add(Shell, FVector(9.f, 7.f, 4.f), At + FRotator(0.f, A + 90.f, 0.f).Vector() * 22.f + FVector(0, 0, Gz + 2.f), FRotator(0.f, A * 3.f, 0.f), EWRLookMesh::Sphere);
		}
		const FVector D0 = FRotator(0.f, 200.f, 0.f).Vector() * (R + 90.f);
		K.Rod(Drift, D0 + FVector(-70.f, 10.f, SiteGroundZ(this, FVector2D(D0)) + 5.f), D0 + FVector(80.f, -25.f, SiteGroundZ(this, FVector2D(D0)) + 4.f), 5.f);
	}
	else if (Biome == TEXT("forest") || Biome == TEXT("fungal"))
	{
		// (12-28: these and the lands below took the volcano's sulfur crust, in their own accent: the forest's was a ring of
		// glazed lime tiles) Moss creeping up the shaded side of the dais, over its lowest tier and between its flags.
		const FSurf Moss = FSurf::Moss(FLinearColor(FColor(80, 102, 52)) * (Biome == TEXT("forest") ? 0.4f : 0.3f));
		for (int32 i = 0; i < 16; ++i)
		{
			const float A = 95.f + 11.5f * i + 7.f * K.Jit(FVector(i, 2, 0), 1), Rr = K.Rand(FVector(i, 6, 0), 2);
			const FVector Dir = FRotator(0.f, A, 0.f).Vector();
			const int32 On = i % 4;   // on the ground, on the ground, on the lowest tier, on the next
			const FVector At = Dir * (On < 2 ? R + 6.f + 50.f * Rr : On == 2 ? R * 0.84f : R * 0.62f);
			K.Add(Moss.Dim(0.75f + 0.5f * K.Rand(At, 3)), FVector(70.f + 60.f * Rr, 44.f + 30.f * K.Rand(At, 4), 4.f + 3.f * Rr), At + FVector(0, 0, On < 2 ? SiteGroundZ(this, FVector2D(At)) + 1.f : On == 2 ? 20.f : 45.f), FRotator(0.f, A + 90.f + 30.f * K.Jit(At, 5), 0.f));
		}
	}
	else if (Biome == TEXT("desert"))
	{
		// Sand blown up against the windward side of the dais, over its lowest tier.
		const FSurf Sand = FSurf::Stone(FLinearColor(FColor(205, 172, 122)) * 0.62f, 0.98f);
		for (int32 i = 0; i < 9; ++i)
		{
			const float A = 120.f + 17.f * i;
			const FVector At = FRotator(0.f, A, 0.f).Vector() * (R + 8.f);
			const float Big = 1.f - FMath::Abs(i - 4) * 0.15f;
			K.Add(Sand, FVector(150.f * Big, 210.f, 46.f * Big), At + FVector(0, 0, SiteGroundZ(this, FVector2D(At)) - 4.f), FRotator(0.f, A, 0.f), EWRLookMesh::Sphere);
		}
	}
	else if (Biome == TEXT("volcanic"))
	{
		// Sulfur crusted on the ground round the dais foot, where the vents' breath settled: a pale rind in lumps, bright only at
		// its heart. (12-28: it was nine flat glazed tiles of yellow)
		const FLinearColor Yellow = SiteLin(SiteColour(Biome, TEXT("accent"), FColor(217, 194, 74)));
		for (int32 i = 0; i < 9; ++i)
		{
			const float A = 47.f * i + 11.f;
			const FVector At = FRotator(0.f, A, 0.f).Vector() * (R + 20.f + 60.f * K.Rand(FVector(A, 0, 0), 4));
			for (int32 s = 0; s < 4; ++s)
			{
				const FVector P = At + FRotator(0.f, 100.f * s + A, 0.f).Vector() * (s ? 26.f + 20.f * K.Rand(At, s) : 0.f);
				const float Gz = SiteGroundZ(this, FVector2D(P)), Big = s ? 26.f + 22.f * K.Rand(P, 5) : 62.f;
				const FRotator Lie(FMath::RadiansToDegrees(FMath::Atan2(SiteGroundZ(this, FVector2D(P) + FVector2D(30, 0)) - Gz, 30.f)), 0.f, -FMath::RadiansToDegrees(FMath::Atan2(SiteGroundZ(this, FVector2D(P) + FVector2D(0, 30)) - Gz, 30.f)));
				K.Add(FSurf::Rock(FMath::Lerp(FLinearColor(0.23f, 0.20f, 0.13f), Yellow * 0.6f, s ? 0.35f : 0.75f), 0.95f), FVector(Big, Big * 0.7f, 5.f), P + FVector(0, 0, Gz + 0.5f), Lie, EWRLookMesh::MossPad);
			}
		}
	}
	FWRBuildLook::Spawn(this, RootComponent, Blocks, FLinearColor(0.3f, 0.25f, 0.2f), false);

	// What the standing stones block, and their light; the cairns' rock.
	UMaterialInstanceDynamic* RockMat = SiteRockMat(this, SiteLin(RockC) * 4.f);
	UMaterialInstanceDynamic* GlassMat = SiteRockMat(this, FLinearColor(0.02f, 0.02f, 0.025f));
	for (int32 i = 0; i < Stones; ++i)
	{
		float A = 0.f, H = 0.f;
		const FVector At = StoneAt(i, A, H), Out = FRotator(0.f, A, 0.f).Vector();
		SiteBlock(this, RootComponent, At, FVector(20.f * Sc, 35.f * Sc, H * 0.5f - 4.f), FRotator(0.f, A, 0.f));
		Runes.Add(SiteLight(this, RootComponent, At - Out * 60.f + FVector(0, 0, H * 0.05f), FLinearColor(0.6f, 0.75f, 1.f), 450.f * RuneScale(), 260.f));
	}
	if (Biome == TEXT("swamp"))
	{
		// Bone lanterns by the steps: dark until the shrine is lit (cook 2.1 night lights).
		for (const float Sd : { -1.f, 1.f })
		{
			UPointLightComponent* L = SiteLight(this, RootComponent, FVector(R + 178.f, Sd * 170.f, SiteGroundZ(this, FVector2D(R + 178.f, Sd * 170.f)) + 164.f), FLinearColor(1.f, 0.42f, 0.16f), 0.f, 900.f);
			if (L) L->ComponentTags.Add(TEXT("swamp_lantern"));
		}
	}
	else if (!bFrost)
	{
		for (int32 i = 0; i < 4; ++i)
		{
			const float A = 40.f + 70.f * i + 35.f;
			const FVector At = FRotator(0.f, A, 0.f).Vector() * (R + 220.f * Sc);
			SiteCairn(this, RootComponent, At + FVector(0, 0, SiteGroundZ(this, FVector2D(At))), i * 3, RockMat, GlassMat);
		}
	}
}

float AWRShrine::RuneScale() const
{
	// (look round 4: the Watchers' Vault's runes lit its floor a hard blue-white, seven lights set for the night outdoors
	// in a room the eye had opened up to candlelight)
	const FVector At = GetActorLocation() + FVector(0, 0, 100.f);
	const float LandZ = WRLand::GroundZAt(At, TNumericLimits<float>::Lowest());
	const bool bUnder = WRGrave::InCatacombs(At) || (LandZ > TNumericLimits<float>::Lowest() && LandZ - At.Z > 1500.f);
	return bUnder ? WRTune(TEXT("world.shrineUnderLight"), 0.25f) : 1.f;
}

void AWRShrine::OnRep_Fire()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	const bool bBurning = bLit && !bHeld;
	if (bBurning && !Fire)
	{
		const bool bStorm = Biome == TEXT("storm_peaks");
		// The Swamp's fires burn low and dark red (the Coven's braziers: cook 2.11).
		const bool bSwamp = Biome == TEXT("swamp");
		// The Wasteland's braziers burn small and pale under the rifts' glow (biome-void 2.11: a black iron bowl).
		const bool bVoid = Biome == TEXT("wasteland");
		Fire = WRFx::Attach(RootComponent, bStorm ? FName(TEXT("shrine.storm")) : FName(TEXT("shrine.fire")), NAME_None, (bGreat ? 2.4f : 1.9f) * (bSwamp ? WRTune(TEXT("swampWorld.shrineFireScale"), 0.65f) : 1.f));
		if (Fire) Fire->SetRelativeLocation(BowlLocation() - GetActorLocation() + (bStorm ? FVector(0, 0, 680.f) : FVector::ZeroVector));
		FireLight = SiteLight(this, RootComponent, BowlLocation() - GetActorLocation() + FVector(0, 0, 80.f), bSwamp ? FLinearColor(0.85f, 0.16f, 0.07f) : bVoid ? FLinearColor(1.f, 0.72f, 0.5f) : FLinearColor(1.f, 0.55f, 0.2f),
			WRTune(TEXT("world.shrineLight"), 9000.f) * (bSwamp ? 0.6f : bVoid ? 0.75f : 1.f) * (RuneScale() < 1.f ? 0.4f : 1.f), bGreat ? 2600.f : 2000.f);
	}
	else if (!bBurning && Fire)
	{
		WRFx::Stop(Fire);
		Fire = nullptr;
		if (FireLight) { FireLight->DestroyComponent(); FireLight = nullptr; }
	}
	// The runes glow brighter on a dark shrine: the cold silhouette you find at night.
	for (UPointLightComponent* L : Runes) if (L) L->SetIntensity((bBurning ? 220.f : 650.f) * RuneScale());
	for (UActorComponent* C : GetComponents())
	{
		UPointLightComponent* L = Cast<UPointLightComponent>(C);
		if (L && L->ComponentHasTag(TEXT("swamp_lantern"))) L->SetIntensity(bBurning ? WRTune(TEXT("swampWorld.boneLantern"), 1800.f) : 0.f);
	}
}

FString AWRShrine::StartKindle(AWRPlayerController* PC)
{
	AWRCharacter* Me = PC ? Cast<AWRCharacter>(PC->GetPawn()) : nullptr;
	if (!Me || !Me->IsAlive()) return FString();
	if (bHeld) return TEXT("Invaders hold this shrine: drive them off");
	if (bLit) return FString();
	if (bGuarded) return TEXT("Its guards are still here");
	const float Now = UWRWeatherSubsystem::Now(this);
	if (KindleDoneAt > Now) return KindlerPawn.Get() == Me ? FString() : TEXT("Someone is kindling it");
	if (Me->HasTag(WRTags::State_CombatTagged)) return TEXT("In combat: not now");
	KindleDoneAt = Now + WRWorld::Num(TEXT("shrines.kindleSeconds"), 3.f);
	Kindler = PC->PlayerState->GetPlayerName();
	KindlerPawn = Me;
	KindleFrom = Me->GetActorLocation();
	Me->SetActorRotation(FRotator(0.f, (GetActorLocation() - Me->GetActorLocation()).Rotation().Yaw, 0.f));
	Me->MulticastBodyOneShot(TEXT("pickup"));
	WRFx::Broadcast(this, TEXT("shrine.kindle"), BowlLocation(), FRotator::ZeroRotator, bGreat ? 1.6f : 1.3f, TEXT("world.kindle"), WRWorld::Num(TEXT("shrines.kindleSeconds"), 3.f));
	ForceNetUpdate();
	return TEXT("Kindling: hold still");
}

void AWRShrine::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority()) return;
	// A kindle under way: it fails if you step off, fall, or take a blow.
	if (KindleDoneAt > 0.f)
	{
		AWRCharacter* K = KindlerPawn.Get();
		const float Now = UWRWeatherSubsystem::Now(this);
		const bool bBroken = !K || !K->IsAlive() || FVector::Dist(K->GetActorLocation(), KindleFrom) > WRWorld::Num(TEXT("shrines.kindleMove"), 150.f) || K->HasTag(WRTags::Status_Flinch) || K->HasTag(WRTags::Status_Staggered) || bGuarded || bHeld;
		if (bBroken)
		{
			if (AWRPlayerController* PC = K ? Cast<AWRPlayerController>(K->GetController()) : nullptr) PC->ClientNotify(TEXT("The kindling went out"));
			KindleDoneAt = 0.f;
			Kindler.Empty();
			KindlerPawn = nullptr;
		}
		else if (Now >= KindleDoneAt)
		{
			FinishKindle();
		}
	}
	GuardClock -= DeltaSeconds;
	if (GuardClock <= 0.f)
	{
		GuardClock = 1.f;
		StepGuards();
	}
}

void AWRShrine::StepGuards()
{
	// (No guards for a land whose creatures are held off: the forest and the Swamp brought by a map's own file.)
	if (bGreat || WRBiome::CreaturesHeld(Biome)) return;
	const double Hours = AWRGameState::Get(this) ? AWRGameState::Get(this)->GetTotalHours() : 0.0;
	// Re-guarding: four game days after it was lit, the fire's gone and the land's hunters take the place back.
	if (bLit && ReguardAtHours >= 0.0 && Hours >= ReguardAtHours)
	{
		bLit = false;
		OnRep_Fire();
		ForceNetUpdate();
	}
	Guards.RemoveAll([](const TWeakObjectPtr<AWRCreature>& G) { return !G.IsValid() || !G->IsAlive() || G->IsTamed(); });
	const bool bWasGuarded = bGuarded;
	if (!bLit && Guards.Num() == 0 && bGuarded)
	{
		bGuarded = false;
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			AWRPlayerController* PC = Cast<AWRPlayerController>(It->Get());
			if (PC && PC->GetPawn() && FVector::Dist(PC->GetPawn()->GetActorLocation(), GetActorLocation()) < 6000.f) PC->ClientNotify(FString::Printf(TEXT("The %s is clear: kindle it"), *DisplayName));
		}
	}
	if (!bLit && !bGuarded && Guards.Num() == 0 && !bWasGuarded)
	{
		// Guards come back the next time someone comes near a dark shrine that isn't freshly cleared.
		static TMap<TWeakObjectPtr<AWRShrine>, double> ClearedAt;
		const double Now = GetWorld()->GetTimeSeconds();
		bool bNear = false;
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It && !bNear; ++It)
		{
			const APawn* P = It->Get() ? It->Get()->GetPawn() : nullptr;
			bNear = P && FVector::Dist2D(P->GetActorLocation(), GetActorLocation()) < WRWorld::Num(TEXT("shrines.guardRange"), 12000.f);
		}
		double& Since = ClearedAt.FindOrAdd(this, -1.0);
		// (shrines.guards 0, tests: none come. The walk test's walker went by the Bluefire shrine and its three guards
		// stood in the way, 12-08.)
		if (bNear && Since < 0.0 && WRTune(TEXT("shrines.guards"), 1.f) > 0.f)
		{
			Since = Now;
			const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
			const TSharedPtr<FJsonObject> Root = WRWorld::Obj(TEXT("shrines"));
			if (Root.IsValid() && Root->TryGetArrayField(TEXT("list"), List))
			{
				for (const TSharedPtr<FJsonValue>& V : *List)
				{
					const TSharedPtr<FJsonObject> Row = V->AsObject();
					FString Id;
					Row->TryGetStringField(TEXT("id"), Id);
					const TSharedPtr<FJsonObject>* GuardsObj = nullptr;
					if (FName(*Id) != ShrineId || !Row->TryGetObjectField(TEXT("guards"), GuardsObj)) continue;
					int32 n = 0;
					// stormGuards: more that only hold it while a storm is on (the Glass Scar's Raiju, DC 2.13).
					TArray<TPair<FString, TSharedPtr<FJsonValue>>> All;
					for (const auto& KV : (*GuardsObj)->Values) All.Add(KV);
					const TSharedPtr<FJsonObject>* StormObj = nullptr;
					if (Row->TryGetObjectField(TEXT("stormGuards"), StormObj) && WRStorm::InStorm(this, GetActorLocation()))
					{
						for (const auto& KV : (*StormObj)->Values) All.Add(KV);
					}
					for (const auto& KV : All)
					{
						const FWRCreatureDef* Def = FWRCreatureRegistry::Get().Find(FName(*KV.Key));
						for (int32 i = 0; Def && i < int32(KV.Value->AsNumber()); ++i, ++n)
						{
							// In a loose ring round the dais, facing out: the place they hold.
							const float A = 360.f * n / 7.f + FMath::FRandRange(-15.f, 15.f);
							// A shrine under the ground (the Graveyard's Watchers' Vault) keeps its guards in its room.
							const bool bUnder = WRGrave::InCatacombs(GetActorLocation() + FVector(0, 0, 100.f)) || WRCrystal::InCave(GetActorLocation() + FVector(0, 0, 100.f)) || WRFungal::InCave(GetActorLocation() + FVector(0, 0, 100.f));
							const float Dist = bUnder ? FMath::FRandRange(250.f, 480.f) : FMath::FRandRange(WRWorld::Num(TEXT("shrines.guardRingMin"), 1500.f), WRWorld::Num(TEXT("shrines.guardRingMax"), 2500.f));
							const FVector P = GetActorLocation() + FRotator(0.f, A, 0.f).Vector() * Dist;
							FHitResult G;
							FCollisionQueryParams Q(SCENE_QUERY_STAT(WRGuard), false, this);
							if (!GetWorld()->LineTraceSingleByChannel(G, P + FVector(0, 0, bUnder ? 200.f : 5000.f), P - FVector(0, 0, bUnder ? 600.f : 8000.f), ECC_WorldStatic, Q)) continue;
							if (AWRCreature* C = AWRCreature::SpawnCreature(GetWorld(), Def->Id, G.ImpactPoint + FVector(0.f, 0.f, Def->HalfHeight + 30.f), FRotator(0.f, A, 0.f)))
							{
								C->SetHome(GetActorLocation());
								// Gone aggressive while the shrine is dark (the Toll Shrine's Windmane herd).
								const TArray<TSharedPtr<FJsonValue>>* Angry = nullptr;
								if (Row->TryGetArrayField(TEXT("aggressive"), Angry)) for (const auto& Aid : *Angry) if (FName(*Aid->AsString()) == Def->Id) C->bGuardAggressive = true;
								Guards.Add(C);
							}
						}
					}
				}
			}
			// The Swamp's shrines: their guards are named in Data/swamp.json (shrines[].guard) when world.json has none.
			if (Guards.Num() == 0 && Biome == TEXT("swamp"))
			{
				const FWRSwampData& SD = FWRSwampData::Get();
				const FWRSwampData::FShrine* Mine = nullptr;
				for (const FWRSwampData::FShrine& Sh : SD.Shrines)
				{
					if (Sh.Id == ShrineId || (!Mine && FVector::Dist2D(Sh.At, GetActorLocation()) < WRTune(TEXT("swampWorld.shrineMatch"), 6000.f))) Mine = &Sh;
				}
				for (int32 n = 0; Mine && n < Mine->Guard.Num(); ++n)
				{
					const FWRCreatureDef* Def = FWRCreatureRegistry::Get().Find(Mine->Guard[n]);
					if (!Def) continue;
					const float A = 360.f * n / FMath::Max(1, Mine->Guard.Num()) + FMath::FRandRange(-15.f, 15.f);
					const float Dist = FMath::FRandRange(WRWorld::Num(TEXT("shrines.guardRingMin"), 1500.f), WRWorld::Num(TEXT("shrines.guardRingMax"), 2500.f));
					const FVector P = GetActorLocation() + FRotator(0.f, A, 0.f).Vector() * Dist;
					FHitResult G;
					FCollisionQueryParams Q(SCENE_QUERY_STAT(WRSwampGuard), false, this);
					if (!GetWorld()->LineTraceSingleByChannel(G, P + FVector(0, 0, 5000), P - FVector(0, 0, 8000), ECC_WorldStatic, Q)) continue;
					if (AWRCreature* C = AWRCreature::SpawnCreature(GetWorld(), Def->Id, G.ImpactPoint + FVector(0.f, 0.f, Def->HalfHeight + 30.f), FRotator(0.f, A, 0.f)))
					{
						C->SetHome(GetActorLocation());
						Guards.Add(C);
					}
				}
			}
			bGuarded = Guards.Num() > 0;
			if (bGuarded) UE_LOG(LogWildreach, Log, TEXT("SHRINE %s guarded by %d"), *ShrineId.ToString(), Guards.Num());
		}
		else if (!bNear && Since >= 0.0 && Now - Since > 120.0)
		{
			Since = -1.0;   // nobody stayed: they come again for the next visitor
		}
	}
}

void AWRShrine::FinishKindle()
{
	AWRCharacter* K = KindlerPawn.Get();
	AWRPlayerState* PS = K ? K->GetPlayerState<AWRPlayerState>() : nullptr;
	AWRPlayerController* PC = K ? Cast<AWRPlayerController>(K->GetController()) : nullptr;
	KindleDoneAt = 0.f;
	KindlerPawn = nullptr;
	if (!PS) return;
	const bool bFirst = !bEverLit;
	bLit = true;
	bEverLit = true;
	ReguardAtHours = AWRGameState::Get(this) ? AWRGameState::Get(this)->GetTotalHours() + WRWorld::Num(TEXT("shrines.reguardDays"), 4.f) * 24.0 : -1.0;
	OnRep_Fire();
	ForceNetUpdate();
	WRFx::Broadcast(this, TEXT("discover"), BowlLocation(), FRotator::ZeroRotator, 3.f, TEXT("world.shrine_lit"));
	UWRWorldSystems* Sys = UWRWorldSystems::Get(this);
	const TSharedPtr<FJsonObject> Row = WRWorld::Biome(Biome);
	FString PathStr, FactionStr;
	if (Row.IsValid()) { Row->TryGetStringField(TEXT("path"), PathStr); Row->TryGetStringField(TEXT("faction"), FactionStr); }
	// Found for the kindler, their clan and everyone standing with them.
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AWRPlayerController* Each = Cast<AWRPlayerController>(It->Get());
		AWRPlayerState* EPS = Each ? Each->GetPlayerState<AWRPlayerState>() : nullptr;
		if (!EPS || !Each->GetPawn()) continue;
		const bool bHere = FVector::Dist(Each->GetPawn()->GetActorLocation(), GetActorLocation()) < WRWorld::Num(TEXT("shrines.shareRadius"), 3000.f);
		if (EPS != PS && !bHere) continue;
		if (Sys) Sys->NoteFound(ShrineId, EPS->GetPlayerName());
		// Path XP: the full sum the first time, a fifth for lighting it again after it was retaken.
		const float Scale = bFirst ? 1.f : WRWorld::Num(TEXT("shrines.rekindleFraction"), 0.2f);
		const int32 Own = FMath::RoundToInt(WRWorld::Num(bGreat ? TEXT("shrines.xpGreatOwn") : TEXT("shrines.xpLesserOwn"), 1000.f) * Scale);
		const int32 EachXP = FMath::RoundToInt(WRWorld::Num(bGreat ? TEXT("shrines.xpGreatEach") : TEXT("shrines.xpLesserEach"), 500.f) * Scale);
		UWRPathComponent* Paths = EPS->GetPaths();
		FString Got;
		const FName Path(*PathStr);
		if (Paths && (Paths->IsActivePath(Path) || (Paths->GetMainPath().IsNone() && Paths->GetSubPath().IsNone()))) { Paths->AwardXP(Path, Own); Got = FString::Printf(TEXT("+%d %s XP"), Own, *PathStr); }
		else if (Paths)
		{
			for (const FName P : { Paths->GetMainPath(), Paths->GetSubPath() }) if (!P.IsNone()) { Paths->AwardXP(P, EachXP); Got += FString::Printf(TEXT("%s+%d %s XP"), Got.IsEmpty() ? TEXT("") : TEXT(", "), EachXP, *P.ToString()); }
		}
		if (UWRQuestLog* Log = UWRQuestLog::For(EPS))
		{
			if (EPS == PS) Log->LitByMe.AddUnique(ShrineId);
			Log->AddStanding(FName(*FactionStr), int32(WRWorld::Num(TEXT("shrines.standing"), 60.f)));
		}
		if (Sys && EPS == PS) Sys->QuestEvent(EPS, TEXT("shrine"), ShrineId);
		Each->ClientNotify(FString::Printf(TEXT("%s %s: %s"), *DisplayName, bFirst ? TEXT("kindled") : TEXT("rekindled"), *Got));
	}
	UE_LOG(LogWildreach, Log, TEXT("SHRINE %s kindled by %s (%s)"), *ShrineId.ToString(), *PS->GetPlayerName(), bFirst ? TEXT("first") : TEXT("again"));
	// The Toll Shrine lit: lanterns on the Fallen Span's hanging deck for good (cooks/biome-sky.md L3).
	if (ShrineId == TEXT("sky_toll")) if (UWRSkyWorld* SW = UWRSkyWorld::Get(this)) SW->SetTollLit();
	if (PC) WRSound::PlayUI(PC, TEXT("discover"));
}

// ================================================================================================ AWRSummoningStone

AWRSummoningStone::AWRSummoningStone()
{
	bReplicates = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AWRSummoningStone::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWRSummoningStone, BossId);
	DOREPLIFETIME(AWRSummoningStone, Biome);
	DOREPLIFETIME(AWRSummoningStone, FlareAt);
}

void AWRSummoningStone::BeginPlay()
{
	Super::BeginPlay();
	SiteBlock(this, RootComponent, FVector(0, 0, 40.f), FVector(80.f, 55.f, 50.f));
	if (GetNetMode() == NM_DedicatedServer) return;
	const bool bFrost = Biome == TEXT("tundra");
	const FColor RockC = SiteColour(Biome, TEXT("rock"), FColor(30, 27, 25));
	const FColor AltC = SiteColour(Biome, TEXT("rockAlt"), FColor(52, 44, 38));
	const FLinearColor Elem = bFrost ? FLinearColor(0.35f, 0.7f, 1.f) : FLinearColor(1.f, 0.38f, 0.08f);
	TArray<FWRLookBlock> Blocks;
	FKit K(GetActorTransform(), Blocks);
	const FSurf Stone = FSurf::Stone(SiteLin(AltC), 0.9f);
	// The altar stone: a squat block on a wider footing, its top dished into a bowl, a lip round it.
	K.Add(FSurf::Stone(SiteLin(RockC), 0.94f), FVector(190.f, 140.f, 30.f), FVector(0, 0, -5.f));
	K.Add(Stone, FVector(160.f, 110.f, 70.f), FVector(0, 0, 45.f));
	K.Disc(Stone.Dim(0.7f), FVector(0, 0, 80.f), FVector::UpVector, 70.f, 6.f);
	K.Disc(FSurf::Stone(SiteLin(RockC) * 0.6f, 0.97f), FVector(0, 0, 79.f), FVector::UpVector, 56.f, 6.f);
	// The boss's sigil cut in the front face: a mark of five strokes, laid out from the boss's own name, glowing in its element.
	const uint32 Seed = GetTypeHash(BossId);
	for (int32 i = 0; i < 5; ++i)
	{
		const float A = float((Seed >> (i * 5)) % 180);
		const float L = 22.f + float((Seed >> (i * 3)) % 26);
		const FVector C(81.f, -30.f + 15.f * i, 30.f + float((Seed >> (i * 4)) % 30));
		K.Add(FSurf::Lit(Elem, 0.9f), FVector(2.f, 4.f, L), C, FRotator(0.f, 0.f, A - 90.f));
	}
	K.Add(FSurf::Lit(Elem, 0.9f), FVector(2.f, 60.f, 3.f), FVector(81.f, 0.f, 18.f));
	// The ring of the land's waymarks round it.
	if (bFrost)
	{
		for (int32 i = 0; i < 4; ++i)
		{
			const float A = 45.f + 90.f * i;
			const FVector At = FRotator(0.f, A, 0.f).Vector() * 320.f;
			SiteInuksuk(K, FSurf::Stone(SiteLin(RockC), 0.85f), At + FVector(0, 0, SiteGroundZ(this, FVector2D(At))), A + 180.f);
		}
	}
	FWRBuildLook::Spawn(this, RootComponent, Blocks, FLinearColor(0.3f, 0.25f, 0.2f), false);
	if (!bFrost)
	{
		UMaterialInstanceDynamic* RockMat = SiteRockMat(this, SiteLin(RockC) * 4.f);
		UMaterialInstanceDynamic* GlassMat = SiteRockMat(this, FLinearColor(0.02f, 0.02f, 0.025f));
		for (int32 i = 0; i < 6; ++i)
		{
			const FVector At = FRotator(0.f, 30.f + 60.f * i, 0.f).Vector() * 300.f;
			SiteCairn(this, RootComponent, At + FVector(0, 0, SiteGroundZ(this, FVector2D(At))), i * 2 + 1, RockMat, GlassMat);
		}
	}
	Glyph = SiteLight(this, RootComponent, FVector(130.f, 0.f, 50.f), Elem, 500.f, 300.f);
}

void AWRSummoningStone::OnRep_Flare()
{
	if (Glyph) Glyph->SetIntensity(6000.f);
	FTimerHandle T;
	const TWeakObjectPtr<UPointLightComponent> L = Glyph;
	GetWorldTimerManager().SetTimer(T, FTimerDelegate::CreateLambda([L]() { if (L.IsValid()) L->SetIntensity(500.f); }), 4.f, false);
}

FString AWRSummoningStone::Offer(AWRPlayerController* PC)
{
	AWRCharacter* Me = PC ? Cast<AWRCharacter>(PC->GetPawn()) : nullptr;
	AWRPlayerState* PS = PC ? PC->GetPlayerState<AWRPlayerState>() : nullptr;
	const FWRCreatureDef* Def = FWRCreatureRegistry::Get().Find(BossId);
	if (!Me || !PS || !Def) return FString();
	FString EffigyStr;
	const TSharedPtr<FJsonObject> Eff = WRWorld::Obj(TEXT("summoning.effigies"));
	if (Eff.IsValid()) Eff->TryGetStringField(BossId.ToString(), EffigyStr);
	const FName Effigy(*EffigyStr);
	for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
	{
		if (It->CreatureId == BossId && It->IsAlive()) return FString::Printf(TEXT("%s is already awake"), *Def->Name);
	}
	if (PS->GetInventory()->CountOf(Effigy) <= 0) return FString::Printf(TEXT("Needs the %s (alchemy table)"), *WRWorld::ItemName(Effigy));
	if (Me->HasTag(WRTags::State_CombatTagged)) return TEXT("In combat: not now");
	// Bring it back now: its spawner's wait ends (a placed boss), or its loop's (a roaming one).
	bool bDone = false;
	for (TActorIterator<AWRCreatureSpawner> It(GetWorld()); It && !bDone; ++It) if (It->CreatureId == BossId) bDone = It->SummonNow();
	if (!bDone && Def->Roam.Num() > 0)
	{
		if (AWRCreature* C = AWRCreature::SpawnCreature(GetWorld(), BossId, Def->Roam[0] + FVector(0.f, 0.f, Def->HalfHeight + 200.f), FRotator::ZeroRotator)) bDone = C != nullptr;
	}
	if (!bDone) return FString::Printf(TEXT("%s can't be raised here"), *Def->Name);
	PS->GetInventory()->RemoveItem(Effigy, 1);
	// Whose fight: the summoner's clan and whoever stands with them at the stone.
	UWRWorldSystems::FSummon S;
	S.Boss = BossId;
	S.At = GetWorld()->GetTimeSeconds();
	S.Stone = GetActorLocation();
	S.Party.Add(PS->GetPlayerName());
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APawn* P = It->Get() ? It->Get()->GetPawn() : nullptr;
		if (P && P != Me && P->GetPlayerState() && FVector::Dist(P->GetActorLocation(), GetActorLocation()) < WRWorld::Num(TEXT("summoning.partyRadius"), 3000.f)) S.Party.Add(P->GetPlayerState()->GetPlayerName());
	}
	if (UWRWorldSystems* Sys = UWRWorldSystems::Get(this)) Sys->PendingSummons.Add(S);
	Me->MulticastBodyOneShot(TEXT("pickup"));
	FlareAt = UWRWeatherSubsystem::Now(this);
	OnRep_Flare();
	WRFx::Broadcast(this, TEXT("summon.flare"), GetActorLocation() + FVector(0, 0, 90.f), FRotator::ZeroRotator, 2.f, TEXT("world.summon"));
	UE_LOG(LogWildreach, Log, TEXT("SUMMON %s offered %s"), *PS->GetPlayerName(), *Effigy.ToString());
	return FString::Printf(TEXT("%s rises. The fight is your party's"), *Def->Name);
}

// ================================================================================================ AWRMessageStone

AWRMessageStone::AWRMessageStone()
{
	bReplicates = true;
	SetNetCullDistanceSquared(FMath::Square(9000.f));
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AWRMessageStone::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWRMessageStone, Text);
	DOREPLIFETIME(AWRMessageStone, Author);
	DOREPLIFETIME(AWRMessageStone, Good);
	DOREPLIFETIME(AWRMessageStone, Poor);
	DOREPLIFETIME(AWRMessageStone, Biome);
}

void AWRMessageStone::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer) return;
	// A flat stone stood leaning on a footing stone, its face toward whoever comes, the words cut in, a strip of cloth
	// tied round its neck so it reads as placed, not fallen.
	const FColor RockC = SiteColour(Biome, TEXT("rockAlt"), FColor(52, 44, 38));
	UMaterialInstanceDynamic* Mat = SiteRockMat(this, SiteLin(RockC) * 3.f);
	SiteRock(this, RootComponent, 4, FVector(46.f, 40.f, 22.f), FVector(-12.f, 0.f, 0.f), FRotator::ZeroRotator, Mat, false, 6.f);
	SiteRock(this, RootComponent, 1, FVector(18.f, 62.f, 78.f), FVector(-6.f, 0.f, 4.f), FRotator(-14.f, 0.f, 0.f), Mat, false, 4.f);
	TArray<FWRLookBlock> Blocks;
	FKit K(GetActorTransform(), Blocks);
	const FRotator Lean(-14.f, 0.f, 0.f);
	const FSurf Cut = FSurf::Stone(FLinearColor(0.01f, 0.01f, 0.01f), 0.98f);
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector At = Lean.RotateVector(FVector(4.f, 0.f, 50.f - 9.f * i));
		K.Add(Cut, FVector(1.5f, 34.f - 6.f * (i % 3), 2.2f), At, Lean);
	}
	const FSurf Rag = FSurf::Cloth(Biome == TEXT("tundra") ? FLinearColor(0.45f, 0.04f, 0.03f) : FLinearColor(0.32f, 0.22f, 0.08f));
	K.Add(Rag, FVector(22.f, 66.f, 7.f), Lean.RotateVector(FVector(-6.f, 0.f, 70.f)), Lean);
	K.Add(Rag, FVector(2.f, 7.f, 30.f), Lean.RotateVector(FVector(6.f, 22.f, 54.f)), FRotator(-6.f, 0.f, 8.f));
	FWRBuildLook::Spawn(this, RootComponent, Blocks, FLinearColor(0.3f, 0.25f, 0.2f), false);
	SiteLight(this, RootComponent, FVector(50.f, 0.f, 60.f), FLinearColor(1.f, 0.85f, 0.6f), 120.f, 200.f);
}

/** The crater list lives on the subsystem (private): the bomb hands its crater over through here. */
struct FWRWorldSystemsAccess
{
	static void AddCrater(UWRWorldSystems* Sys, AWRWorldCache* C)
	{
		UWRWorldSystems::FCrater Cr;
		Cr.Cache = C;
		Cr.LandedHours = AWRGameState::Get(C) ? AWRGameState::Get(C)->GetTotalHours() : 0.0;
		Cr.Biome = C->Biome;
		Sys->Craters.Add(Cr);
	}
};

// ================================================================================================ AWRLavaBomb

AWRLavaBomb::AWRLavaBomb()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AWRLavaBomb::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWRLavaBomb, From);
	DOREPLIFETIME(AWRLavaBomb, To);
	DOREPLIFETIME(AWRLavaBomb, LaunchAt);
	DOREPLIFETIME(AWRLavaBomb, Travel);
	DOREPLIFETIME(AWRLavaBomb, bMeteor);
}

void AWRLavaBomb::BeginPlay()
{
	Super::BeginPlay();
	SetLifeSpan(Travel + 3.f);
	if (HasAuthority())
	{
		// The boom at the vent's side, heard far off: 1.2 s before it lands.
		WRSound::PlayAt(this, bMeteor ? TEXT("world.meteor") : TEXT("world.bomb_launch"), bMeteor ? To : From);
	}
	if (GetNetMode() == NM_DedicatedServer) return;
	// A glowing rock (the lava's own material on a rock of the set), its trail of fire and smoke.
	UMaterialInterface* Lava = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Lava.M_Lava"));
	const float Size = bMeteor ? 180.f : 80.f;
	SiteRock(this, RootComponent, bMeteor ? 2 : 5, FVector(Size, Size * 0.85f, Size * 0.8f), FVector(0, 0, -Size * 0.4f), FRotator(FMath::FRandRange(0.f, 360.f), FMath::FRandRange(0.f, 360.f), 0.f), Lava, false, 0.f);
	Trail = WRFx::Attach(RootComponent, bMeteor ? TEXT("meteor.trail") : TEXT("bomb.trail"), NAME_None, bMeteor ? 2.5f : 1.2f);
}

void AWRLavaBomb::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Now = UWRWeatherSubsystem::Now(this);
	const float A = FMath::Clamp((Now - LaunchAt) / FMath::Max(0.05f, Travel), 0.f, 1.f);
	// A ballistic arc: straight in plan, a parabola in height (it never steers: nothing a creature or the world throws
	// homes, COMBAT-AND-LESSONS).
	const float Peak = bMeteor ? 0.f : 1800.f;
	const FVector P = FMath::Lerp(From, To, A) + FVector(0.f, 0.f, 4.f * Peak * A * (1.f - A));
	SetActorLocation(P);
	if (!bGlowShown && GetNetMode() != NM_DedicatedServer && Now >= LaunchAt + Travel - WRWorld::Num(TEXT("events.eruption.bombGlow"), 0.9f))
	{
		bGlowShown = true;
		WRFx::SpawnAt(this, TEXT("bomb.glow"), To + FVector(0, 0, 5.f), FRotator::ZeroRotator, bMeteor ? 3.f : 1.f);
	}
	if (A >= 1.f && !bLanded)
	{
		bLanded = true;
		if (Trail) { WRFx::Stop(Trail); Trail = nullptr; }
		if (HasAuthority()) Land();
		SetActorHiddenInGame(true);
	}
}

void AWRLavaBomb::Land()
{
	const TSharedPtr<FJsonObject> Row = WRWorld::Obj(bMeteor ? TEXT("events.starfall") : TEXT("events.eruption"));
	UWorld* World = GetWorld();
	WRFx::Broadcast(this, TEXT("bomb.blast"), To, FRotator::ZeroRotator, bMeteor ? 4.f : 2.f, bMeteor ? TEXT("world.meteor") : TEXT("world.bomb_land"));
	if (bMeteor)
	{
		AWRWorldCache* C = World->SpawnActorDeferred<AWRWorldCache>(AWRWorldCache::StaticClass(), FTransform(FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), To), nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!C) return;
		C->Kind = TEXT("crater");
		C->Biome = WRBiome::At(World, To);
		C->Title = TEXT("Fallen star");
		const TSharedPtr<FJsonObject>* Ore = nullptr;
		if (Row.IsValid() && Row->TryGetObjectField(TEXT("ore"), Ore))
		{
			for (const auto& KV : (*Ore)->Values)
			{
				const TArray<TSharedPtr<FJsonValue>>* R = nullptr;
				C->Items.Add(FName(*KV.Key), KV.Value->TryGetArray(R) && R->Num() >= 2 ? FMath::RandRange(int32((*R)[0]->AsNumber()), int32((*R)[1]->AsNumber())) : int32(KV.Value->AsNumber()));
			}
		}
		const TSharedPtr<FJsonObject>* Bonus = nullptr;
		if (Row.IsValid() && Row->TryGetObjectField(TEXT("oreBonus"), Bonus)) for (const auto& KV : (*Bonus)->Values) if (FMath::FRand() < KV.Value->AsNumber()) C->Items.FindOrAdd(FName(*KV.Key)) += 1;
		C->FinishSpawning(FTransform(C->GetActorRotation(), To));
		WRFx::Shake(this, 0.6f, To, 15000.f);
		if (UWRWorldSystems* Sys = UWRWorldSystems::Get(this))
		{
			FWRWorldSystemsAccess::AddCrater(Sys, C);
		}
		return;
	}
	// A roof takes it: the first thing over the landing point is a built piece.
	FHitResult Over;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(WRBombRoof), false, this);
	if (World->LineTraceSingleByChannel(Over, To + FVector(0, 0, 3000), To + FVector(0, 0, 50), ECC_WorldStatic, Q))
	{
		if (AWRBuildPiece* Piece = Cast<AWRBuildPiece>(Over.GetActor()))
		{
			Piece->TakeBuildDamage(WRWorld::Num(TEXT("events.eruption.roofDamage"), 60.f), this);
			return;
		}
	}
	// The blast: unblockable fire on everyone in it, through ApplyHit like every blow.
	const float Radius = WRWorld::Num(TEXT("events.eruption.bombRadius"), 350.f);
	for (TActorIterator<AWRCharacterBase> It(World); It; ++It)
	{
		AWRCharacterBase* C = *It;
		if (!C->IsAlive() || FVector::Dist(C->GetActorLocation(), To) > Radius + C->GetSimpleCollisionRadius()) continue;
		FWRHit Hit;
		Hit.Instigator = nullptr;
		Hit.Damage = WRWorld::Num(TEXT("events.eruption.bombDamage"), 70.f);
		Hit.Element = WRTags::Element_Fire;
		Hit.BurnBuildup = WRWorld::Num(TEXT("events.eruption.bombBurn"), 50.f);
		Hit.bUnblockable = true;
		Hit.Impact = 3;
		Hit.Tier = EWRHitTier::Heavy;
		Hit.Origin = To;
		UWRCombatLibrary::ApplyHit(C, Hit);
	}
	// What it leaves: a core cooling on the ground.
	AWRWorldCache* Core = World->SpawnActorDeferred<AWRWorldCache>(AWRWorldCache::StaticClass(), FTransform(FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), To), nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Core) return;
	Core->Kind = TEXT("core");
	Core->Biome = WRBiome::At(World, To);
	Core->Title = TEXT("Bomb core");
	const TSharedPtr<FJsonObject>* Yield = nullptr;
	if (Row.IsValid() && Row->TryGetObjectField(TEXT("core"), Yield))
	{
		for (const auto& KV : (*Yield)->Values)
		{
			const TArray<TSharedPtr<FJsonValue>>* R = nullptr;
			Core->Items.Add(FName(*KV.Key), KV.Value->TryGetArray(R) && R->Num() >= 2 ? FMath::RandRange(int32((*R)[0]->AsNumber()), int32((*R)[1]->AsNumber())) : int32(KV.Value->AsNumber()));
		}
	}
	const TSharedPtr<FJsonObject>* Bonus = nullptr;
	if (Row.IsValid() && Row->TryGetObjectField(TEXT("coreBonus"), Bonus)) for (const auto& KV : (*Bonus)->Values) if (FMath::FRand() < KV.Value->AsNumber()) Core->Items.FindOrAdd(FName(*KV.Key)) += 1;
	Core->FinishSpawning(FTransform(Core->GetActorRotation(), To));
	Core->SetLifeSpan(WRWorld::Num(TEXT("events.eruption.coreSeconds"), 600.f));
}



// ================================================================================================ AWRWorldCache

AWRWorldCache::AWRWorldCache()
{
	bReplicates = true;
	SetNetCullDistanceSquared(FMath::Square(60000.f));
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AWRWorldCache::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWRWorldCache, Kind);
	DOREPLIFETIME(AWRWorldCache, Biome);
	DOREPLIFETIME(AWRWorldCache, Title);
	DOREPLIFETIME(AWRWorldCache, bTaken);
	DOREPLIFETIME(AWRWorldCache, Grade);
}

void AWRWorldCache::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority() && Kind != TEXT("core") && Kind != TEXT("crater")) Settle();
	BuildLook();
	OnRep_Taken();
}

void AWRWorldCache::Settle()
{
	// (12-28: every land sets its caches 30-50 cm over the ground, a slope's more: chests hung in the air at every site.)
	// Down onto the first thing under it, or the land itself where no collision is up yet.
	const FVector At = GetActorLocation();
	FCollisionQueryParams Q(SCENE_QUERY_STAT(WRCacheSettle), false, this);
	FHitResult Hit;
	float Rest = -1e9f;
	for (const float Up : { 12.f, 130.f })
	{
		if (!GetWorld()->LineTraceSingleByChannel(Hit, At + FVector(0, 0, Up), At - FVector(0, 0, SettleWithin), ECC_WorldStatic, Q) || Hit.bStartPenetrating || Hit.ImpactNormal.Z < 0.4f || Cast<APawn>(Hit.GetActor())) continue;
		Rest = float(Hit.ImpactPoint.Z);
		break;
	}
	const float Land = WRLand::GroundZAt(At, -1e9f);
	if (Land > At.Z - SettleWithin && Land < At.Z + 130.f && Land > Rest) Rest = Land;
	if (Rest > -1e8f) SetActorLocation(FVector(At.X, At.Y, Rest - 2.f));
}

void AWRWorldCache::BuildLook()
{
	const bool bDraw = GetNetMode() != NM_DedicatedServer;
	if (Kind == TEXT("core"))
	{
		SiteBlock(this, RootComponent, FVector(0, 0, 20.f), FVector(35.f, 35.f, 25.f));
		if (!bDraw) return;
		UMaterialInterface* Lava = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Lava.M_Lava"));
		UMaterialInstanceDynamic* Crust = SiteRockMat(this, FLinearColor(0.08f, 0.07f, 0.065f));
		// A cracked crust over a glowing heart, half sunk in the scorched hole it made.
		Glowing.Add(SiteRock(this, RootComponent, 5, FVector(70.f, 60.f, 50.f), FVector(0, 0, 0), FRotator(0.f, 0.f, 12.f), Lava, false, 22.f));
		SiteRock(this, RootComponent, 2, FVector(78.f, 64.f, 30.f), FVector(6.f, 0, 8.f), FRotator(0.f, 40.f, -8.f), Crust, false, 0.f);
		Smoke = WRFx::Attach(RootComponent, TEXT("core.smoke"), NAME_None, 1.f);
		return;
	}
	if (Kind == TEXT("crater"))
	{
		SiteBlock(this, RootComponent, FVector(0, 0, 30.f), FVector(70.f, 70.f, 40.f));
		if (!bDraw) return;
		// A 20 m crater: the scorched ground in a ring of thrown rock, the star half buried at its heart.
		UMaterialInstanceDynamic* Scorch = SiteRockMat(this, FLinearColor(0.035f, 0.032f, 0.03f));
		for (int32 i = 0; i < 16; ++i)
		{
			const float A = 22.5f * i + FMath::FRandRange(-8.f, 8.f);
			const float D = FMath::FRandRange(800.f, 1100.f);
			const FVector2D At = FVector2D(FRotator(0.f, A, 0.f).Vector()) * D;
			const float S = FMath::FRandRange(90.f, 190.f);
			SiteRock(this, RootComponent, i, FVector(S, S * 0.8f, S * 0.6f), FVector(At, SiteGroundZ(this, At)), FRotator(FMath::FRandRange(-20.f, 20.f), A, 0.f), Scorch, true, S * 0.2f);
		}
		TArray<FWRLookBlock> Blocks;
		FKit K(GetActorTransform(), Blocks);
		for (int32 i = 0; i < 24; ++i)
		{
			// Scorch on the ground: dark plates following it, thicker toward the middle.
			const float A = 15.f * i;
			for (const float D : { 250.f, 520.f })
			{
				const FVector2D At = FVector2D(FRotator(0.f, A + D * 0.05f, 0.f).Vector()) * D;
				K.Add(FSurf::Stone(FLinearColor(0.012f, 0.011f, 0.01f), 0.99f), FVector(260.f, 200.f, 4.f), FVector(At, SiteGroundZ(this, At) + 1.f), FRotator(0.f, A, 0.f));
			}
		}
		FWRBuildLook::Spawn(this, RootComponent, Blocks, FLinearColor(0.3f, 0.25f, 0.2f), false);
		// The star: a dark iron-grey body with a cold blue light in its cracks.
		UMaterialInstanceDynamic* Star = SiteRockMat(this, FLinearColor(0.05f, 0.06f, 0.08f));
		Glowing.Add(SiteRock(this, RootComponent, 2, FVector(170.f, 150.f, 120.f), FVector(0, 0, 0), FRotator(18.f, 0.f, 8.f), Star, false, 50.f));
		Smoke = WRFx::Attach(RootComponent, TEXT("crater.smoke"), NAME_None, 1.5f);
		Light = WRSiteLook::SiteLight(this, RootComponent, FVector(0, 0, 180.f), FLinearColor(0.6f, 0.75f, 1.f), 7000.f, 4000.f);
		return;
	}
	if (Grade > 0 || Kind == TEXT("chest"))
	{
		// (12-28: the lands' caches too, which were a stone box in iron bands)
		// A cavern's chest: an old timber one, a lantern's worth of light on it. The great one (the
		// actor's own scale makes it bigger) has what others left behind spilled round it: coin, a few bones.
		SiteBlock(this, RootComponent, FVector(0, 0, 38.f), FVector(56.f, 38.f, 38.f));
		if (!bDraw) return;
		if (UStaticMesh* Chest = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Props/StorageChest/chest_game/StaticMeshes/chest_game.chest_game")))
		{
			const FBox Bm = Chest->GetBoundingBox();
			const float S = 108.f / FMath::Max(1.f, float(FMath::Max(Bm.GetSize().X, Bm.GetSize().Y)));
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
			C->SetStaticMesh(Chest);
			C->SetupAttachment(RootComponent);
			C->SetRelativeScale3D(FVector(S));
			C->SetRelativeLocation(FVector(-Bm.GetCenter().X * S, -Bm.GetCenter().Y * S, -Bm.Min.Z * S - 1.f));
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCanEverAffectNavigation(false);
			C->RegisterComponent();
		}
		TArray<FWRLookBlock> Spill;
		FKit Ks(GetActorTransform(), Spill);
		FRandomStream Rs(GetTypeHash(Title));
		const FSurf Coin = FSurf::Steel(FLinearColor(0.72f, 0.46f, 0.12f), 0.34f), Pale = FSurf::Stone(FLinearColor(0.6f, 0.54f, 0.44f), 0.7f);
		if (Grade > 1)
		{
			for (int32 i = 0; i < 70; ++i)
			{
				const float A = Rs.FRandRange(-75.f, 75.f), D = 44.f + 62.f * FMath::Square(Rs.FRand());
				const FVector2D Lt = FVector2D(FMath::Sin(FMath::DegreesToRadians(A)) * D * 1.25f, D) * (i % 3 ? 1.f : -1.f);
				Ks.Add(Coin.Dim(Rs.FRandRange(0.7f, 1.1f)), FVector(4.6f, 4.6f, 0.9f), FVector(Lt, 1.2f + (D < 58.f ? Rs.FRandRange(0.f, 4.f) : 0.f)), FRotator(Rs.FRandRange(-24.f, 24.f), Rs.FRandRange(0.f, 360.f), Rs.FRandRange(-24.f, 24.f)), EWRLookMesh::Cylinder);
			}
			for (int32 i = 0; i < 3; ++i)
			{
				const FVector2D Lb(Rs.FRandRange(-110.f, 110.f), Rs.FRandRange(75.f, 120.f));
				const FVector P0(Lb, 3.f);
				Ks.Rod(Pale, P0, P0 + FRotator(0.f, Rs.FRandRange(0.f, 360.f), 0.f).Vector() * Rs.FRandRange(24.f, 40.f), 4.f);
			}
		}
		FWRBuildLook::Spawn(this, RootComponent, Spill, FLinearColor(0.3f, 0.25f, 0.2f), false);
		Light = WRSiteLook::SiteLight(this, RootComponent, FVector(0, 60.f, 120.f), FLinearColor(1.f, 0.72f, 0.4f), 900.f, 600.f);
		return;
	}
	// A cache in a hidden room: a stone coffer with iron bands and a carved lid, a lore tablet leaning on it.
	SiteBlock(this, RootComponent, FVector(0, 0, 35.f), FVector(55.f, 35.f, 35.f));
	if (!bDraw) return;
	const bool bFrost = Biome == TEXT("tundra");
	TArray<FWRLookBlock> Blocks;
	FKit K(GetActorTransform(), Blocks);
	const FSurf Stone = FSurf::Stone(bFrost ? FLinearColor(0.42f, 0.47f, 0.52f) : FLinearColor(0.07f, 0.065f, 0.06f), 0.88f);
	const FSurf Iron = FSurf::Steel(FLinearColor(0.04f, 0.035f, 0.03f), 0.6f);
	K.Add(Stone, FVector(110.f, 70.f, 56.f), FVector(0, 0, 28.f));
	K.Add(Stone.Dim(1.1f), FVector(116.f, 76.f, 14.f), FVector(0, 0, 63.f));
	for (const float X : { -38.f, 0.f, 38.f }) K.Add(Iron, FVector(8.f, 78.f, 72.f), FVector(X, 0, 36.f));
	K.Add(FSurf::Stone(Stone.Color * 1.2f, 0.9f), FVector(6.f, 46.f, 60.f), FVector(-62.f, 0.f, 28.f), FRotator(-12.f, 0.f, 0.f));
	for (int32 i = 0; i < 4; ++i) K.Add(FSurf::Stone(FLinearColor(0.01f, 0.01f, 0.01f), 0.98f), FVector(1.f, 30.f - 4.f * i, 2.f), FVector(-65.f, 0.f, 46.f - 8.f * i), FRotator(-12.f, 0.f, 0.f));
	FWRBuildLook::Spawn(this, RootComponent, Blocks, FLinearColor(0.3f, 0.25f, 0.2f), false);
	Light = WRSiteLook::SiteLight(this, RootComponent, FVector(0, 0, 110.f), bFrost ? FLinearColor(0.55f, 0.75f, 1.f) : FLinearColor(1.f, 0.55f, 0.25f), 900.f, 500.f);
}

void AWRWorldCache::OnRep_Taken()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	if (Kind == TEXT("crater"))
	{
		// Taken: the star's gone from the hole; the crater stays until it weathers.
		for (USceneComponent* G : Glowing) if (G) G->SetVisibility(!bTaken);
		if (Smoke && bTaken) { WRFx::Stop(Smoke); Smoke = nullptr; }
		if (Light) Light->SetIntensity(bTaken ? 0.f : 7000.f);
	}
	else if (Kind == TEXT("core"))
	{
		for (USceneComponent* G : Glowing) if (G) G->SetVisibility(!bTaken);
	}
	else if (Light)
	{
		Light->SetIntensity(bTaken ? 0.f : 900.f);
	}
}

FString AWRWorldCache::Take(AWRPlayerController* PC)
{
	AWRPlayerState* PS = PC ? PC->GetPlayerState<AWRPlayerState>() : nullptr;
	if (!PS || bTaken) return TEXT("Nothing left");
	if (Kind == TEXT("vault"))
	{
		bool bOpen = false;
		for (TActorIterator<AWRVaultDoor> It(GetWorld()); It; ++It) bOpen |= It->bOpen && FVector::Dist(It->GetActorLocation(), GetActorLocation()) < 1500.f;
		if (!bOpen) return TEXT("The vault is sealed. Something would have to shake it open");
	}
	TArray<FString> Got;
	for (const auto& KV : Items)
	{
		const int32 Left = PS->GetInventory()->AddItem(KV.Key, KV.Value);
		if (Left > 0)
		{
			TArray<FWRItemStack> Spill;
			Spill.Add(FWRInventoryRules::MakeInstance(KV.Key));
			Spill.Last().Count = Left;
			AWRLootBag::Spill(GetWorld(), GetActorLocation() + FVector(0, 0, 50.f), PS->GetPlayerName(), Spill);
		}
		Got.Add(FString::Printf(TEXT("%s x%d"), *WRWorld::ItemName(KV.Key), KV.Value));
	}
	bTaken = true;
	OnRep_Taken();
	if (PC->GetPawn()) Cast<AWRCharacter>(PC->GetPawn())->MulticastBodyOneShot(TEXT("pickup"));
	WRSound::Broadcast(this, TEXT("pickup"));
	if (RefillHours > 0.f)
	{
		RefillAtHours = (AWRGameState::Get(this) ? AWRGameState::Get(this)->GetTotalHours() : 0.0) + RefillHours;
	}
	else if (Kind == TEXT("core"))
	{
		SetLifeSpan(2.f);
	}
	if (!Lore.IsEmpty()) PC->ClientNotify(Lore);
	return Got.Num() ? FString::Printf(TEXT("%s: %s"), *Title, *FString::Join(Got, TEXT(", "))) : Title;
}

void AWRWorldCache::Refill()
{
	bTaken = false;
	RefillAtHours = -1.0;
	OnRep_Taken();
}

// ================================================================================================ AWRVillage

AWRVillage::AWRVillage()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AWRVillage::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWRVillage, VillageId);
	DOREPLIFETIME(AWRVillage, Biome);
	DOREPLIFETIME(AWRVillage, Style);
	DOREPLIFETIME(AWRVillage, Huts);
	DOREPLIFETIME(AWRVillage, Ring);
	DOREPLIFETIME(AWRVillage, DisplayName);
}

FVector AWRVillage::StallAt() const
{
	// Beside the path in from the steps, to the left as you walk up: the merchant faces the path.
	return GetActorTransform().TransformPosition(FVector(Ring * 0.55f, -Ring * 0.45f, 0.f));
}

void AWRVillage::BeginPlay()
{
	Super::BeginPlay();
	BuildLook();
}

void AWRVillage::BuildLook()
{
	const bool bDraw = GetNetMode() != NM_DedicatedServer;
	const bool bLavvu = Style == TEXT("lavvu");
	TArray<FWRLookBlock> Blocks;
	FKit K(GetActorTransform(), Blocks);
	const FColor RockC = SiteColour(Biome, TEXT("rock"), FColor(30, 27, 25));
	const FColor AltC = SiteColour(Biome, TEXT("rockAlt"), FColor(52, 44, 38));
	const FSurf Wall = FSurf::Stone(SiteLin(RockC) * (bLavvu ? 1.f : 1.15f), 0.92f);
	const FSurf Hide = FSurf::Cloth(FLinearColor(0.36f, 0.27f, 0.18f));
	const FSurf Pole = FSurf::Wood(FLinearColor(0.16f, 0.11f, 0.07f));
	const FSurf Lamp = FSurf::Lit(FLinearColor(1.f, 0.6f, 0.25f), 0.95f);
	// A household's things by a door (round 12: the huts stood bare on the ash and the snow, a toy camp): a woodpile
	// against the wall, a chopping block with its axe, and (Emberwick) clay water jars or (Rimehold) a sled.
	const FSurf Log = FSurf::Wood(bLavvu ? FLinearColor(0.3f, 0.26f, 0.21f) : FLinearColor(0.17f, 0.12f, 0.075f));
	const FSurf Clay = FSurf::Stone(FLinearColor(0.34f, 0.17f, 0.09f), 0.85f);
	const FSurf IronDark = FSurf::Steel(FLinearColor(0.05f, 0.048f, 0.045f), 0.55f);
	const auto Ground = [this](const FVector& P) { return FVector(P.X, P.Y, SiteGroundZ(this, FVector2D(P))); };
	const auto Household = [&](const FVector& C, float R, float DoorYaw, int32 h)
	{
		// the woodpile: three courses of logs along the wall, left of the door
		const FVector Pile = Ground(C + FRotator(0.f, DoorYaw - 42.f, 0.f).Vector() * (R + 55.f));
		for (int32 c = 0; c < 3; ++c)
		{
			for (int32 i = 0; i < 4 - c; ++i)
			{
				const FVector P = Pile + FRotator(0.f, DoorYaw - 42.f, 0.f).Vector() * ((i - (3 - c) * 0.5f) * 24.f) + FVector(0, 0, 11.f + c * 20.f);
				K.Add(Log.Dim(0.85f + 0.3f * K.Rand(P, 41)), FVector(22.f, 22.f, 130.f + 20.f * K.Jit(P, 42)), P, FRotator(90.f, DoorYaw - 42.f + 90.f + 6.f * K.Jit(P, 43), 0.f), EWRLookMesh::Cylinder);
			}
		}
		// the chopping block, an axe in it
		const FVector Blk = Ground(C + FRotator(0.f, DoorYaw - 28.f, 0.f).Vector() * (R + 190.f));
		K.Add(Log.Dim(1.2f), FVector(48.f, 48.f, 46.f), Blk + FVector(0, 0, 23.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		K.Rod(Log.Dim(1.5f), Blk + FVector(6.f, 0.f, 52.f), Blk + FVector(-30.f, 10.f, 110.f), 5.f);
		K.Add(IronDark, FVector(16.f, 4.f, 11.f), Blk + FVector(8.f, -1.f, 50.f), FRotator(-30.f, 0.f, 0.f));
		if (!bLavvu)
		{
			// two or three clay water jars by the door
			const int32 Jars = 2 + (K.Rand(C, 44) > 0.5f ? 1 : 0);
			for (int32 j = 0; j < Jars; ++j)
			{
				const FVector P = Ground(C + FRotator(0.f, DoorYaw + 28.f + 7.f * j, 0.f).Vector() * (R + 70.f + 30.f * (j % 2)));
				K.Add(Clay.Dim(0.85f + 0.3f * K.Rand(P, 45)), FVector(46.f, 46.f, 58.f), P + FVector(0, 0, 26.f), FRotator::ZeroRotator, EWRLookMesh::Sphere);
				K.Add(Clay.Dim(0.75f), FVector(22.f, 22.f, 14.f), P + FVector(0, 0, 58.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			}
		}
		else if (h % 2 == 0)
		{
			// a sled drawn up beside the lavvu: two curved runners, slats across them
			const FRotator SR(0.f, DoorYaw + 95.f, 0.f);
			const FVector P = Ground(C + FRotator(0.f, DoorYaw - 110.f, 0.f).Vector() * (R + 150.f));
			for (const float S : { -1.f, 1.f })
			{
				K.Add(Log.Dim(0.8f), FVector(220.f, 7.f, 9.f), P + SR.RotateVector(FVector(0.f, S * 38.f, 14.f)), SR);
				K.Add(Log.Dim(0.8f), FVector(40.f, 7.f, 9.f), P + SR.RotateVector(FVector(122.f, S * 38.f, 30.f)), SR + FRotator(40.f, 0.f, 0.f));
			}
			for (int32 s = 0; s < 6; ++s) K.Add(Log, FVector(14.f, 90.f, 4.f), P + SR.RotateVector(FVector(-90.f + 34.f * s, 0.f, 22.f)), SR);
		}
	};
	// The huts round the shrine, doors toward it, the front (+X) kept open for the path and the stall. (Round 12: one
	// perfect ring of the same hut read as a toy camp: two loose rings now, every other hut further out, each its own
	// size and a little off its place.)
	TArray<FVector2D> Doors;
	for (int32 h = 0; h < Huts; ++h)
	{
		const FVector Key(float(h) * 97.f, 13.f, 7.f);
		const float A = 55.f + (250.f / FMath::Max(1, Huts - 1)) * h + 7.f * K.Jit(Key, 31);
		const float RingH = Ring * (h % 2 == 0 ? 1.f : 1.55f) * (1.f + 0.07f * K.Jit(Key, 32));
		const float Sc = 0.86f + 0.28f * K.Rand(Key, 33);
		const FVector2D C2 = FVector2D(FRotator(0.f, A, 0.f).Vector()) * RingH;
		const float GZ = SiteGroundZ(this, C2);
		const FVector C(C2, GZ);
		const float DoorYaw = A + 180.f + 10.f * K.Jit(Key, 34);   // facing the shrine, near enough
		const FRotator Face(0.f, DoorYaw, 0.f);
		Household(C, (bLavvu ? 220.f : 260.f) * Sc, DoorYaw, h);
		Doors.Add(C2 + FVector2D(Face.Vector()) * ((bLavvu ? 220.f : 260.f) * Sc + 40.f));
		if (!bLavvu)
		{
			// A round house of dry-laid basalt: twelve wall runs in three courses, the doorway gap toward the shrine,
			// a cone roof of heather thatch dusted with ash, smoke curling from the hole at its peak. (11-22: a flame and a
			// glowing disc sat on the peak, the roofs read as burning; the roof wore the cloth weave.)
			const float R = 260.f * Sc;
			for (int32 s = 0; s < 12; ++s)
			{
				const float SA = 30.f * s + 15.f;
				if (FMath::Abs(FRotator::NormalizeAxis(SA - 0.f)) < 20.f) continue;   // the doorway (local +X of the hut = toward the shrine)
				const FRotator SR(0.f, DoorYaw + SA, 0.f);
				const FVector P = C + SR.Vector() * R;
				for (int32 c = 0; c < 3; ++c)
				{
					K.Add(Wall.Dim(0.9f + 0.18f * K.Rand(P + FVector(0, 0, c), 4)), FVector(70.f, 2.f * R * FMath::Sin(PI / 12.f) - 4.f + 8.f * (c % 2), 62.f), P + FVector(0, 0, 31.f + 62.f * c - 10.f), FRotator(0.f, DoorYaw + SA, 0.f));
				}
				SiteBlock(this, RootComponent, P + FVector(0, 0, 90.f), FVector(35.f, R * FMath::Sin(PI / 12.f), 100.f), FRotator(0.f, DoorYaw + SA, 0.f));
			}
			// Door posts and lintel.
			const FVector Door = C + Face.Vector() * R;
			for (const float Side : { -1.f, 1.f }) K.Add(Pole, FVector(22.f, 22.f, 190.f), Door + Face.RotateVector(FVector(0, Side * 75.f, 95.f)), Face);
			K.Add(Pole, FVector(30.f, 190.f, 22.f), Door + FVector(0, 0, 196.f), Face);
			const FSurf Thatch = FSurf::Cloth(FLinearColor(0.13f, 0.105f, 0.07f)).WithPattern(WRLookPattern::Thatch);
			K.Add(Thatch, FVector(560.f * Sc, 560.f * Sc, 260.f * Sc), C + FVector(0, 0, 186.f + 130.f * Sc), FRotator::ZeroRotator, EWRLookMesh::Cone);
			K.Add(Thatch.Dim(0.8f), FVector(600.f * Sc, 600.f * Sc, 20.f), C + FVector(0, 0, 190.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			K.Disc(FSurf::Cloth(FLinearColor(0.02f, 0.018f, 0.016f)), C + FVector(0, 0, 186.f + 251.f * Sc), FVector::UpVector, 36.f, 6.f);   // the smoke hole
			// The lantern by the door.
			K.Add(Pole, FVector(10.f, 10.f, 170.f), Door + Face.RotateVector(FVector(60.f, 110.f, 85.f)), Face);
			K.Add(Lamp, FVector(18.f, 18.f, 24.f), Door + Face.RotateVector(FVector(60.f, 110.f, 160.f)), Face);
			if (bDraw)
			{
				SiteLight(this, RootComponent, Door + Face.RotateVector(FVector(70.f, 110.f, 160.f)), FLinearColor(1.f, 0.6f, 0.28f), 1600.f, 900.f);
				if (USceneComponent* Smoke = WRFx::Attach(RootComponent, TEXT("kitchen.smoke"), NAME_None, 0.8f)) Smoke->SetRelativeLocation(C + FVector(0, 0, 186.f + 259.f * Sc));
			}
		}
		else
		{
			// A lavvu: twelve poles from a 2.2 m ring crossing above a 4.5 m apex, hide wrapped round them, the door
			// flap toward the shrine, the smoke flap open at the top.
			const float R = 220.f * Sc;
			for (int32 p = 0; p < 12; ++p)
			{
				const FRotator PR(0.f, DoorYaw + 30.f * p + 15.f, 0.f);
				const FVector Foot = C + PR.Vector() * R;
				const FVector Top = C + PR.Vector() * -38.f + FVector(0, 0, 520.f * Sc);
				K.Rod(Pole, Foot, Top, 9.f);
			}
			K.Add(Hide, FVector(2.f * R + 10.f, 2.f * R + 10.f, 430.f * Sc), C + FVector(0, 0, 215.f * Sc), FRotator::ZeroRotator, EWRLookMesh::Cone);
			const FVector Door = C + Face.Vector() * (R - 40.f);
			K.Add(FSurf::Cloth(FLinearColor(0.05f, 0.04f, 0.03f)), FVector(6.f, 90.f, 150.f), Door + FVector(0, 0, 75.f), FRotator(-14.f, DoorYaw, 0.f));
			K.Add(FSurf::Cloth(FLinearColor(0.5f, 0.05f, 0.04f)), FVector(4.f, 92.f, 12.f), Door + FVector(6.f, 0, 152.f), FRotator(-14.f, DoorYaw, 0.f));
			SiteBlock(this, RootComponent, C + FVector(0, 0, 150.f), FVector(R * 0.7f, R * 0.7f, 150.f), FRotator(0.f, 45.f, 0.f));
			// A drying rack with fish beside it.
			const FVector Rack = C + FRotator(0.f, DoorYaw + 70.f, 0.f).Vector() * (R + 160.f);
			const FRotator RR(0.f, DoorYaw + 70.f, 0.f);
			for (const float S : { -1.f, 1.f })
			{
				K.Rod(Pole, Rack + RR.RotateVector(FVector(-30.f, S * 120.f, 0.f)), Rack + RR.RotateVector(FVector(0.f, S * 120.f, 190.f)), 8.f);
				K.Rod(Pole, Rack + RR.RotateVector(FVector(30.f, S * 120.f, 0.f)), Rack + RR.RotateVector(FVector(0.f, S * 120.f, 190.f)), 8.f);
			}
			K.Rod(Pole, Rack + RR.RotateVector(FVector(0.f, -130.f, 186.f)), Rack + RR.RotateVector(FVector(0.f, 130.f, 186.f)), 7.f);
			for (int32 f = 0; f < 6; ++f) K.Add(FSurf::Glaze(FLinearColor(0.4f, 0.42f, 0.45f), 0.4f), FVector(8.f, 14.f, 48.f), Rack + RR.RotateVector(FVector(0.f, -95.f + 38.f * f, 155.f)), RR);
			K.Add(Pole, FVector(10.f, 10.f, 170.f), Door + Face.RotateVector(FVector(80.f, 100.f, 85.f)), Face);
			K.Add(Lamp, FVector(18.f, 18.f, 24.f), Door + Face.RotateVector(FVector(80.f, 100.f, 160.f)), Face);
			if (bDraw)
			{
				SiteLight(this, RootComponent, Door + Face.RotateVector(FVector(90.f, 100.f, 160.f)), FLinearColor(1.f, 0.6f, 0.28f), 1600.f, 900.f);
				// (smoke from the flap: a flame at the poles' crossing read as the tent on fire, 11-22)
				if (USceneComponent* Smoke = WRFx::Attach(RootComponent, TEXT("kitchen.smoke"), NAME_None, 0.7f)) Smoke->SetRelativeLocation(C + FVector(0, 0, 520.f * Sc));
			}
		}
	}
	// The master's work place beside the shrine (world.json masters offset): a smith's anvil on its stump with a
	// quench trough (Emberwick), or a hide stretched on its frame (Rimehold). They work facing it.
	{
		FVector2D Spot(250.f, bLavvu ? 620.f : -620.f);
		const TSharedPtr<FJsonObject> Data = WRWorld::Data();
		const TArray<TSharedPtr<FJsonValue>>* MasterRows = nullptr;
		if (Data.IsValid() && Data->TryGetArrayField(TEXT("masters"), MasterRows))
		{
			for (const auto& MV : *MasterRows)
			{
				FString V;
				const TArray<TSharedPtr<FJsonValue>>* Off = nullptr;
				if (MV->AsObject()->TryGetStringField(TEXT("village"), V) && FName(*V) == VillageId && MV->AsObject()->TryGetArrayField(TEXT("offset"), Off) && Off->Num() >= 2) Spot = FVector2D((*Off)[0]->AsNumber(), (*Off)[1]->AsNumber());
			}
		}
		const FVector2D At = Spot + FVector2D(85.f, 0.f);
		const FVector W(At, SiteGroundZ(this, At));
		if (!bLavvu)
		{
			const FSurf Iron = FSurf::Steel(FLinearColor(0.045f, 0.042f, 0.04f), 0.5f);
			K.Add(Pole.Dim(0.8f), FVector(60.f, 60.f, 62.f), W + FVector(0, 0, 31.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			K.Add(Iron, FVector(30.f, 22.f, 18.f), W + FVector(0, 0, 71.f));
			K.Add(Iron, FVector(56.f, 26.f, 14.f), W + FVector(0, 0, 87.f));
			K.Spike(Iron, W + FVector(28.f, 0, 87.f), FVector::ForwardVector, 14.f, 30.f);
			K.Add(Iron.Dim(1.4f), FVector(10.f, 4.f, 16.f), W + FVector(-24.f, 15.f, 96.f));
			// The quench trough beside it, its water dark, steam-stained rim.
			const FVector T = W + FVector(0.f, 110.f, 0.f);
			K.Add(Wall, FVector(120.f, 50.f, 44.f), T + FVector(0, 0, 22.f));
			K.Add(FSurf::Glass(FLinearColor(0.02f, 0.03f, 0.035f)), FVector(108.f, 38.f, 2.f), T + FVector(0, 0, 41.f));
			SiteBlock(this, RootComponent, W + FVector(0, 0, 47.f), FVector(32.f, 32.f, 47.f));
			SiteBlock(this, RootComponent, T + FVector(0, 0, 22.f), FVector(60.f, 25.f, 22.f));
		}
		else
		{
			// A hide on a frame of two poles and two crossbars, lashed at the corners.
			for (const float Y : { -80.f, 80.f }) K.Rod(Pole, W + FVector(0.f, Y, 0.f), W + FVector(-20.f, Y, 190.f), 8.f);
			for (const float Z : { 40.f, 170.f }) K.Rod(Pole, W + FVector(-Z * 0.1f, -90.f, Z), W + FVector(-Z * 0.1f, 90.f, Z), 7.f);
			K.Add(Hide.Dim(1.15f), FVector(3.f, 150.f, 120.f), W + FVector(-10.f, 0.f, 105.f), FRotator(-6.f, 0.f, 0.f));
		}
	}
	// (Round 12) Round the back of the village, open to the path: a dry-stone wall of the basalt, knee to hip high, with
	// gaps (Emberwick), or windbreaks of cut snow blocks on the side the wind comes from (Rimehold).
	{
		const float WR = Ring * 2.15f;
		const FSurf SnowBlock = FSurf::Ice(FLinearColor(0.78f, 0.82f, 0.88f));
		for (float A = 95.f; A <= 265.f; A += 7.5f)
		{
			const FVector Key(A * 13.f, 5.f, 3.f);
			if (K.Rand(Key, 51) < (bLavvu ? 0.32f : 0.14f)) continue;   // gaps (the windbreaks in short runs)
			const FVector2D P2 = FVector2D(FRotator(0.f, A, 0.f).Vector()) * WR * (1.f + 0.025f * K.Jit(Key, 52));
			const FVector P(P2, SiteGroundZ(this, P2));
			const float Len = 2.f * PI * WR * 7.5f / 360.f + 10.f;
			const FRotator Rot(0.f, A + 90.f, 0.f);
			if (!bLavvu)
			{
				const float Ht = 70.f + 30.f * K.Rand(Key, 53);
				for (int32 c = 0; c < 3; ++c)
				{
					for (int32 st = 0; st < 3; ++st)
					{
						const FVector Sp = P + Rot.RotateVector(FVector((st - 1) * Len / 3.f + 10.f * (c % 2), 0.f, Ht / 3.f * (c + 0.5f) - 12.f));
						K.Add(Wall.Dim(0.8f + 0.3f * K.Rand(Sp, 54)), FVector(Len / 3.f + 8.f, 58.f - 10.f * c, Ht / 3.f + 6.f), Sp, Rot + FRotator(3.f * K.Jit(Sp, 55), 4.f * K.Jit(Sp, 56), 0.f));
					}
				}
				SiteBlock(this, RootComponent, P + FVector(0, 0, Ht * 0.5f - 10.f), FVector(Len * 0.5f, 30.f, Ht * 0.5f + 10.f), Rot);
			}
			else
			{
				const float Ht = 95.f + 25.f * K.Rand(Key, 57);
				for (int32 c = 0; c < 2; ++c) for (int32 st = 0; st < 2; ++st)
				{
					const FVector Sp = P + Rot.RotateVector(FVector((st - 0.5f) * Len / 2.f + 22.f * (c % 2), 0.f, Ht / 2.f * (c + 0.5f) - 8.f));
					K.Add(SnowBlock.Dim(0.92f + 0.1f * K.Rand(Sp, 58)), FVector(Len / 2.f - 4.f, 50.f, Ht / 2.f - 3.f), Sp, Rot + FRotator(0.f, 3.f * K.Jit(Sp, 59), 0.f));
				}
				SiteBlock(this, RootComponent, P + FVector(0, 0, Ht * 0.5f - 8.f), FVector(Len * 0.5f, 26.f, Ht * 0.5f + 8.f), Rot);
			}
		}
	}
	// (Round 13: the huts stood on bare ash and snow, nothing worn between them.) The ground the village walks on, worn
	// in the land's own ground (WRGroundTrail): the yard round the shrine trodden, a path from every door to it, the way
	// out past the stall along the flagstones; trodden ash and earth (Emberwick), packed and dirtied snow (Rimehold).
	if (bDraw)
	{
		const FTransform& Xf = GetActorTransform();
		const auto W2 = [&](const FVector2D& L) { return FVector2D(Xf.TransformPosition(FVector(L, 0.f))); };
		const FWRTrailLook Worn = bLavvu ? FWRTrailLook::Snow() : FWRTrailLook::Ash();
		WRGroundTrail::Patch(this, RootComponent, W2(FVector2D::ZeroVector), Ring * 0.42f, Ring * 0.7f, Worn, 11);
		// (each outer hut's path joins its inner neighbour's, a way worn between them: every door straight to the middle
		// read from the air as the spokes of a wheel)
		for (int32 d = 0; d < Doors.Num(); ++d)
		{
			const FVector2D Door = Doors[d];
			const bool bOuter = d % 2 == 1 && Doors.IsValidIndex(d - 1);
			const FVector2D To = bOuter ? FMath::Lerp(Doors[d - 1], Doors[d - 1].GetSafeNormal() * Ring * 0.45f, 0.45f) : Door.GetSafeNormal() * Ring * 0.45f;
			const FVector2D Bend = FVector2D(-(To - Door).Y, (To - Door).X).GetSafeNormal() * FVector2D::Distance(Door, To) * 0.14f * K.Jit(FVector(d * 97.f, 3.f, 1.f), 61);
			WRGroundTrail::Path(this, RootComponent, { W2(Door), W2((Door + To) * 0.5f + Bend), W2(To) }, (bLavvu ? 85.f : 75.f) * (bOuter ? 0.85f : 1.f), Worn, 100 + d);
		}
		const FVector Sl = GetActorTransform().InverseTransformPosition(StallAt());
		WRGroundTrail::Path(this, RootComponent, { W2(FVector2D(Ring * 0.45f, 0.f)), W2(FVector2D(520.f, 20.f)), W2(FVector2D(1100.f, -25.f)), W2(FVector2D(1750.f, 10.f)) }, 120.f, Worn, 90);
		WRGroundTrail::Path(this, RootComponent, { W2(FVector2D(Sl.X, 0.f)), W2(FVector2D(Sl) * FVector2D(1.f, 0.55f)), W2(FVector2D(Sl)) }, 90.f, Worn, 91);
	}
	// The path in from the steps: flagstones following the ground for 12 m.
	for (int32 i = 0; i < 14; ++i)
	{
		const FVector2D At(520.f + 90.f * i, 30.f * FMath::Sin(i * 0.9f));
		K.Add(FSurf::Stone(SiteLin(AltC) * 1.1f, 0.9f).Dim(0.9f + 0.2f * K.Rand(FVector(At, 0), 6)), FVector(80.f, 120.f + 30.f * K.Rand(FVector(At, 1), 7), 8.f), FVector(At, SiteGroundZ(this, At) + 2.f), FRotator(0.f, 8.f * K.Jit(FVector(At, 2), 8), 0.f));
	}
	// The merchant's stall: two posts, an awning, a counter of planks, crates and sacks of what they trade.
	const FVector S = GetActorTransform().InverseTransformPosition(StallAt());
	const float SZ = SiteGroundZ(this, FVector2D(S));
	const FRotator SF(0.f, 90.f, 0.f);   // facing the path
	const FVector SC(S.X, S.Y, SZ);
	for (const float Side : { -1.f, 1.f })
	{
		K.Add(Pole, FVector(14.f, 14.f, 260.f), SC + SF.RotateVector(FVector(-90.f, Side * 140.f, 130.f)), SF);
		K.Add(Pole, FVector(12.f, 12.f, 210.f), SC + SF.RotateVector(FVector(90.f, Side * 140.f, 105.f)), SF);
	}
	K.Hang(FSurf::Cloth(bLavvu ? FLinearColor(0.35f, 0.05f, 0.04f) : FLinearColor(0.32f, 0.18f, 0.06f)), FVector(230.f, 320.f, 5.f), SC + FVector(0, 0, 242.f), FRotator(-12.f, SF.Yaw, 0.f), 18.f, true);
	K.Add(FSurf::Wood(FLinearColor(0.2f, 0.13f, 0.08f)), FVector(70.f, 280.f, 90.f), SC + SF.RotateVector(FVector(70.f, 0.f, 45.f)), SF);
	// (12-28: its store was one box and a bare cylinder)
	K.Add(FSurf::Wood(FLinearColor(0.15f, 0.1f, 0.06f)), FVector(56.f, 56.f, 50.f), SC + SF.RotateVector(FVector(-60.f, -90.f, 25.f)), SF, EWRLookMesh::Crate);
	K.Add(FSurf::Wood(FLinearColor(0.17f, 0.12f, 0.07f)), FVector(44.f, 44.f, 40.f), SC + SF.RotateVector(FVector(-62.f, -86.f, 70.f)), FRotator(0.f, SF.Yaw + 17.f, 0.f), EWRLookMesh::Crate);
	K.Add(FSurf::Cloth(FLinearColor(0.42f, 0.36f, 0.24f)), FVector(50.f, 44.f, 62.f), SC + SF.RotateVector(FVector(-50.f, 80.f, 30.f)), SF, EWRLookMesh::Sack);
	K.Add(FSurf::Cloth(FLinearColor(0.36f, 0.3f, 0.2f)), FVector(46.f, 46.f, 54.f), SC + SF.RotateVector(FVector(-64.f, 34.f, 26.f)), FRotator(0.f, 70.f, 0.f), EWRLookMesh::Sack);
	for (int32 g = 0; g < 3; ++g)
	{
		const FLinearColor Ripe = g == 0 ? FLinearColor(0.3f, 0.05f, 0.03f) : g == 1 ? FLinearColor(0.12f, 0.2f, 0.05f) : FLinearColor(0.3f, 0.18f, 0.06f);
		K.Add(FSurf::Wood(FLinearColor(0.34f, 0.22f, 0.11f)), FVector(44.f, 44.f, 24.f), SC + SF.RotateVector(FVector(70.f, -95.f + 62.f * g, 101.f)), SF, EWRLookMesh::Basket);
		for (int32 f = 0; f < 7; ++f)
		{
			const FVector Off = f ? FVector(11.f * FMath::Cos(f * 1.05f), 11.f * FMath::Sin(f * 1.05f), 109.f) : FVector(0.f, 0.f, 113.f);
			K.Add(FSurf::Cloth(Ripe * (0.85f + 0.05f * f)), FVector(12.f), SC + SF.RotateVector(FVector(70.f, -95.f + 62.f * g, 0.f) + Off), SF, EWRLookMesh::Sphere);
		}
	}
	for (int32 j = 0; j < 2; ++j) K.Add(FSurf::Stone(FLinearColor(0.34f, 0.17f, 0.09f), 0.6f), FVector(24.f, 24.f, 32.f), SC + SF.RotateVector(FVector(72.f, 90.f + 28.f * j, 106.f)), FRotator(0.f, 40.f * j, 0.f), EWRLookMesh::Jar);
	SiteBlock(this, RootComponent, SC + SF.RotateVector(FVector(70.f, 0.f, 45.f)), FVector(35.f, 140.f, 45.f), SF);
	if (bDraw) FWRBuildLook::Spawn(this, RootComponent, Blocks, FLinearColor(0.3f, 0.25f, 0.2f), false);
}

// ================================================================================================ AWRHiddenTube

AWRHiddenTube::AWRHiddenTube()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AWRHiddenTube::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWRHiddenTube, TubeId);
	DOREPLIFETIME(AWRHiddenTube, Route);
}

void AWRHiddenTube::BeginPlay()
{
	Super::BeginPlay();
	BuildLook();
}

void AWRHiddenTube::OnRep_Route() { if (HasActorBegunPlay()) BuildLook(); }

void AWRHiddenTube::BuildLook()
{
	if (bBuilt || Route.Num() < 2) return;
	bBuilt = true;
	TSharedPtr<FJsonObject> Row;
	const TSharedPtr<FJsonObject> Root = WRWorld::Data();
	const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
	if (Root.IsValid() && Root->TryGetArrayField(TEXT("hidden"), List))
	{
		for (const TSharedPtr<FJsonValue>& V : *List) { FString Id; V->AsObject()->TryGetStringField(TEXT("id"), Id); if (FName(*Id) == TubeId) Row = V->AsObject(); }
	}
	if (!Row.IsValid()) return;
	FString BiomeStr, Look;
	Row->TryGetStringField(TEXT("biome"), BiomeStr);
	Row->TryGetStringField(TEXT("look"), Look);
	const bool bIce = Look == TEXT("ice");
	double W = 700.0, H = 550.0;
	Row->TryGetNumberField(TEXT("width"), W);
	Row->TryGetNumberField(TEXT("height"), H);
	TSet<int32> Skylights;
	const TArray<TSharedPtr<FJsonValue>>* Sky = nullptr;
	if (Row->TryGetArrayField(TEXT("skylights"), Sky)) for (const auto& V : *Sky) Skylights.Add(int32(V->AsNumber()));
	const FColor RockC = SiteColour(FName(*BiomeStr), TEXT("rock"), FColor(30, 27, 25));
	UMaterialInstanceDynamic* Mat = SiteRockMat(this, SiteLin(RockC) * 3.f);
	if (bIce)
	{
		// The Blue Below's walls are the ice itself (the rock texture tinted pale still read as dark stone on the snow):
		// glacier ice, as the seracs' (M_IceBlock; the engine shape material it had read as flat blue plastic).
		if (UMaterialInterface* IceBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_IceBlock.M_IceBlock")))
		{
			Mat = UMaterialInstanceDynamic::Create(IceBase, this);
		}
	}
	// On a map with lands of its own the tube runs under a ridge the ground generator raised over it (round_ground.mjs
	// tube ridges): its walls are deeper there, so the ridge buries their outsides and only the inside shows them.
	const bool bRidge = WRLand::OwnLandMap();
	const float WallDepth = bRidge ? 760.f : 420.f, WallOut = W * 0.5f + (bRidge ? 330.f : 160.f);
	const bool bDraw = GetNetMode() != NM_DedicatedServer;
	TArray<FWRLookBlock> Blocks;
	FKit K(GetActorTransform(), Blocks);
	int32 Seed = 0;
	float SinceLight = 0.f;
	UMaterialInstanceDynamic* HeapMat = nullptr;
	// Where the rooms open off the corridor: the wall on their side is left out there (the cave's mouth).
	TArray<FVector> Mouths;
	const TArray<TSharedPtr<FJsonValue>>* RoomList = nullptr;
	if (Row->TryGetArrayField(TEXT("rooms"), RoomList))
	{
		for (const auto& RV : *RoomList)
		{
			double RA = 0.0;
			RV->AsObject()->TryGetNumberField(TEXT("at"), RA);
			const int32 RI = FMath::Clamp(int32(RA), 0, Route.Num() - 1);
			const FVector RAlong = (Route[FMath::Min(RI + 1, Route.Num() - 1)] - Route[FMath::Max(RI - 1, 0)]).GetSafeNormal2D();
			Mouths.Add(Route[RI] - GetActorLocation() - FVector::CrossProduct(FVector::UpVector, RAlong) * WallOut);
		}
	}
	for (int32 s = 0; s + 1 < Route.Num(); ++s)
	{
		const FVector A = Route[s] - GetActorLocation(), B = Route[s + 1] - GetActorLocation();
		const FVector Along = (B - A).GetSafeNormal2D();
		const FVector Side = FVector::CrossProduct(FVector::UpVector, Along);
		const float Len = FVector::Dist2D(A, B);
		const int32 Steps = FMath::Max(1, FMath::RoundToInt(Len / 300.f));
		for (int32 i = 0; i <= Steps; ++i, ++Seed)
		{
			const float T = float(i) / Steps;
			const FVector2D Mid2 = FVector2D(FMath::Lerp(A, B, T));
			const float Floor = SiteGroundZ(this, Mid2, FMath::Lerp(A.Z, B.Z, T));
			const FVector Mid(Mid2, Floor);
			const FRotator Yaw(0.f, Along.Rotation().Yaw, 0.f);
			// The walls: boulders shoulder to shoulder each side, sunk 3 m so the ground never shows a gap.
			for (const float S : { -1.f, 1.f })
			{
				const FVector2D WP = FVector2D(Mid + Side * S * WallOut);
				if (S < 0.f && Mouths.ContainsByPredicate([&WP](const FVector& M) { return FVector2D::Distance(FVector2D(M), WP) < 450.f; })) continue;
				const float WZ = FMath::Min(SiteGroundZ(this, WP, Floor), Floor);
				SiteRock(this, RootComponent, Seed + (S > 0 ? 3 : 0), FVector(WallDepth, 360.f, H + 380.f), FVector(WP, WZ), FRotator(0.f, Yaw.Yaw + 90.f * S + 10.f * FMath::Sin(Seed * 1.3f), 0.f), Mat, true, 300.f);
			}
			// The roof: slabs resting across the walls; a skylight leaves the first 9 m of its run open.
			const bool bOpen = Skylights.Contains(s) && T * Len < 900.f;
			if (!bOpen)
			{
				SiteRock(this, RootComponent, Seed + 1, FVector(380.f, W + 520.f, 240.f), Mid + FVector(0, 0, H), FRotator(4.f * FMath::Sin(Seed * 0.7f), Yaw.Yaw, 0.f), Mat, true, 0.f);
				if (bIce && bDraw && Seed % 2 == 0)
				{
					// Icicles from the roof.
					for (int32 c = 0; c < 3; ++c) K.Spike(FSurf::Glass(FLinearColor(0.7f, 0.85f, 1.f), 0.15f), Mid + Side * (-200.f + 200.f * c) + FVector(0, 0, H - 10.f), -FVector::UpVector, 18.f, 60.f + 50.f * K.Rand(Mid + FVector(c, 0, 0), 3));
				}
			}
			else if (T * Len < 300.f)
			{
				// Under a skylight: the drift of ash or snow that blew in breaks the 7 m drop (a squashed rock of the walls'
				// set, so it lies as a lumpy drift rather than a drum).
				if (!HeapMat)
				{
					HeapMat = SiteRockMat(this, FLinearColor(0.05f, 0.048f, 0.046f));
					if (bIce) if (UMaterialInterface* SnowBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_IceBlock.M_IceBlock")))
					{
						HeapMat = UMaterialInstanceDynamic::Create(SnowBase, this);
						HeapMat->SetScalarParameterValue(TEXT("Snow"), 1.f);
					}
				}
				SiteRock(this, RootComponent, Seed + 11, FVector(560.f, W * 0.85f, 150.f), Mid, Yaw, HeapMat, false, 60.f);   // no collision: it fills the corridor (snow and ash to wade through)
			}
			// The floor: a seam of glowing crust (cooling lava under a black skin) or a sheet of meltwater ice.
			if (bDraw)
			{
				if (bIce) K.Add(FSurf::Glass(FLinearColor(0.55f, 0.75f, 0.9f), 0.05f), FVector(310.f, W * 0.55f, 3.f), Mid + FVector(0, 0, 2.f), Yaw);
				else
				{
					K.Add(FSurf::Stone(FLinearColor(0.012f, 0.011f, 0.01f), 0.97f), FVector(310.f, W * 0.45f, 4.f), Mid + FVector(0, 0, 2.f), Yaw);
					K.Add(FSurf::Lit(FLinearColor(1.f, 0.35f, 0.06f), 0.85f), FVector(300.f, 10.f, 5.f), Mid + Side * (40.f * FMath::Sin(Seed * 0.8f)) + FVector(0, 0, 3.f), FRotator(0.f, Yaw.Yaw + 14.f * FMath::Sin(Seed * 1.9f), 0.f));
				}
				SinceLight += 300.f;
				if (SinceLight >= 2500.f)
				{
					SinceLight = 0.f;
					SiteLight(this, RootComponent, Mid + FVector(0, 0, 80.f), bIce ? FLinearColor(0.4f, 0.65f, 1.f) : FLinearColor(1.f, 0.4f, 0.1f), 1800.f, 1400.f);
					if (!bIce) if (USceneComponent* E = WRFx::Attach(RootComponent, TEXT("lava.embers"), NAME_None, 1.f)) E->SetRelativeLocation(Mid);
				}
			}
		}
	}
	// The rooms: the sculpted cave shells at the route's corners (their mouths on the corridor). On a map with lands of
	// its own they are the land's underground halls (WRLandCaves builds their rock, formations and lights; <tube>_r<room>):
	// a lintel over each doorway in the left wall.
	const TArray<TSharedPtr<FJsonValue>>* Rooms = nullptr;
	if (bRidge && Row->TryGetArrayField(TEXT("rooms"), Rooms))
	{
		for (int32 r = 0; r < Rooms->Num(); ++r)
		{
			const FWRLandDef* LandDef = nullptr;
			const FWRLandCave* Hall = WRLand::FindCave(FName(*FString::Printf(TEXT("%s_r%d"), *TubeId.ToString(), r)), &LandDef);
			if (!Hall || !LandDef) continue;
			double At = 0.0;
			(*Rooms)[r]->AsObject()->TryGetNumberField(TEXT("at"), At);
			const int32 i = FMath::Clamp(int32(At), 0, Route.Num() - 1);
			const FVector C = Route[i] - GetActorLocation();
			const FVector Along = (Route[FMath::Min(i + 1, Route.Num() - 1)] - Route[FMath::Max(i - 1, 0)]).GetSafeNormal2D();
			const FVector Side = FVector::CrossProduct(FVector::UpVector, Along);
			const FVector2D Door = FVector2D(C - Side * WallOut);
			SiteRock(this, RootComponent, 77 + r, FVector(WallDepth, 560.f, 230.f), FVector(Door, SiteGroundZ(this, FVector2D(C), C.Z) + 460.f), FRotator(0.f, Along.Rotation().Yaw + 90.f, 0.f), Mat, true, 0.f);
			// (The room's light is its cave's: WRLandCaves.)
		}
		Rooms = nullptr;
	}
	if (!bRidge && Row->TryGetArrayField(TEXT("rooms"), Rooms))
	{
		static const TCHAR* Variants[] = { TEXT("/Game/Props/Caves/CaveA/cave_a.cave_a"), TEXT("/Game/Props/Caves/CaveB/cave_b.cave_b"), TEXT("/Game/Props/Caves/CaveC/cave_c.cave_c") };
		for (int32 r = 0; r < Rooms->Num(); ++r)
		{
			double At = 0.0;
			(*Rooms)[r]->AsObject()->TryGetNumberField(TEXT("at"), At);
			const int32 i = FMath::Clamp(int32(At), 0, Route.Num() - 1);
			const FVector C = Route[i] - GetActorLocation();
			const FVector Along = (Route[FMath::Min(i + 1, Route.Num() - 1)] - Route[FMath::Max(i - 1, 0)]).GetSafeNormal2D();
			const FVector Side = FVector::CrossProduct(FVector::UpVector, Along);
			UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, Variants[r % 3]);
			if (!Mesh) continue;
			// The cave's tunnel runs out along its +X: point it at the corridor from beside it.
			const FVector Room = C - Side * (W * 0.5f + 2200.f);
			UStaticMeshComponent* Shell = NewObject<UStaticMeshComponent>(this);
			Shell->SetStaticMesh(Mesh);
			Shell->SetupAttachment(RootComponent);
			Shell->SetRelativeLocation(FVector(FVector2D(Room), SiteGroundZ(this, FVector2D(Room), C.Z)));
			Shell->SetRelativeRotation(FRotator(0.f, Side.Rotation().Yaw, 0.f));
			Shell->SetCollisionProfileName(TEXT("BlockAll"));
			Shell->SetMaterial(0, Mat);
			Shell->RegisterComponent();
			if (bDraw) SiteLight(this, RootComponent, Room + FVector(0, 0, SiteGroundZ(this, FVector2D(Room), C.Z) + 300.f), bIce ? FLinearColor(0.4f, 0.65f, 1.f) : FLinearColor(1.f, 0.45f, 0.15f), 3500.f, 1800.f);
		}
	}
	if (bDraw) FWRBuildLook::Spawn(this, RootComponent, Blocks, FLinearColor(0.3f, 0.25f, 0.2f), false);
}

// ================================================================================================ AWRVaultDoor

AWRVaultDoor::AWRVaultDoor()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AWRVaultDoor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWRVaultDoor, bOpen);
	DOREPLIFETIME(AWRVaultDoor, Biome);
}

void AWRVaultDoor::BeginPlay()
{
	Super::BeginPlay();
	Leaf = NewObject<USceneComponent>(this, TEXT("Leaf"));
	Leaf->SetupAttachment(RootComponent);
	Leaf->RegisterComponent();
	Block = WRSiteLook::SiteBlock(this, Leaf, FVector(0, 0, 160.f), FVector(30.f, 160.f, 170.f));
	if (GetNetMode() == NM_DedicatedServer) return;
	// A basalt slab in a frame, three iron bands, a ring of runes that wake when the ground shakes it loose.
	TArray<FWRLookBlock> Blocks;
	FKit K(GetActorTransform(), Blocks);
	const FSurf Basalt = FSurf::Stone(FLinearColor(0.03f, 0.028f, 0.026f), 0.9f);
	K.Add(Basalt, FVector(60.f, 320.f, 340.f), FVector(0, 0, 160.f));
	for (const float Z : { 60.f, 160.f, 260.f }) K.Add(FSurf::Steel(FLinearColor(0.05f, 0.04f, 0.035f), 0.6f), FVector(64.f, 324.f, 14.f), FVector(0, 0, Z));
	for (int32 i = 0; i < 10; ++i)
	{
		const float A = 36.f * i;
		K.Add(FSurf::Lit(FLinearColor(1.f, 0.4f, 0.1f), 0.5f), FVector(4.f, 8.f, 22.f), FVector(32.f, 0, 160.f) + FVector(0.f, FMath::Cos(FMath::DegreesToRadians(A)) * 80.f, FMath::Sin(FMath::DegreesToRadians(A)) * 80.f), FRotator(0.f, 0.f, A));
	}
	FWRBuildLook::Spawn(this, Leaf, Blocks, FLinearColor(0.3f, 0.25f, 0.2f), false);
	// The frame stays (it doesn't sink with the slab).
	TArray<FWRLookBlock> Frame;
	FKit F(GetActorTransform(), Frame);
	for (const float S : { -1.f, 1.f }) F.Add(Basalt.Dim(1.3f), FVector(90.f, 50.f, 380.f), FVector(0, S * 185.f, 180.f));
	F.Add(Basalt.Dim(1.3f), FVector(90.f, 420.f, 60.f), FVector(0, 0, 370.f));
	FWRBuildLook::Spawn(this, RootComponent, Frame, FLinearColor(0.3f, 0.25f, 0.2f), false);
}

void AWRVaultDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// It sinks into its slot over 4 s (grinding stone), and rises the same way: never a snap.
	const float Want = bOpen ? 1.f : 0.f;
	if (FMath::IsNearlyEqual(Sink, Want)) return;
	Sink = FMath::FInterpConstantTo(Sink, Want, DeltaSeconds, 0.25f);
	if (Leaf) Leaf->SetRelativeLocation(FVector(0.f, 0.f, -335.f * FMath::SmoothStep(0.f, 1.f, Sink)));
}
