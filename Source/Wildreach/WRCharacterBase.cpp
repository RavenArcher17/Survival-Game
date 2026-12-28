#include "WRCharacterBase.h"
#include "WRGod.h"
#include "WRDesertHazards.h"
#include "WRTidePath.h"
#include "WRFungalHazards.h"
#include "WRWindPath.h"
#include "WRArtifacts.h"
#include "WRDeeds.h"
#include "WRPortals.h"
#include "WRWorldSystems.h"
#include "WRSocial.h"
#include "Wildreach.h"
#include "WRAttributeSet.h"
#include "WRCharacterMovementComponent.h"
#include "WRGameplayTags.h"
#include "WRStatusComponent.h"
#include "WRTuning.h"
#include "WRInventory.h"
#include "WRSound.h"
#include "WRFx.h"
#include "WRCombatLibrary.h"
#include "WRLightningPath.h"
#include "WRSwampSystems.h"
#include "WRSwampCreatures.h"
#include "WRForestCreatures.h"
#include "WRSwampBosses.h"
#include "WRNaturePath.h"
#include "WRForestHazards.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerState.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

FWROnHitShown AWRCharacterBase::OnHitShown;

AWRCharacterBase::AWRCharacterBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UWRCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	// The shapes default to a grid material with no colour input; this one has a "Color" parameter.
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(RootComponent);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylinderMesh.Succeeded()) BodyMesh->SetStaticMesh(CylinderMesh.Object);

	FaceMarker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FaceMarker"));
	FaceMarker->SetupAttachment(RootComponent);
	FaceMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeMesh.Succeeded()) FaceMarker->SetStaticMesh(CubeMesh.Object);

	// Placeholder blade on the right side; its pivot swings for attacks.
	WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
	WeaponMesh->SetupAttachment(RootComponent);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeMesh.Succeeded()) WeaponMesh->SetStaticMesh(CubeMesh.Object);

	if (ShapeMaterial.Succeeded())
	{
		BodyMesh->SetMaterial(0, ShapeMaterial.Object);
		FaceMarker->SetMaterial(0, ShapeMaterial.Object);
		WeaponMesh->SetMaterial(0, ShapeMaterial.Object);
	}

	Status = CreateDefaultSubobject<UWRStatusComponent>(TEXT("Status"));
}

void AWRCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	// Fit the placeholder body to whatever capsule the subclass chose.
	const float Radius = GetCapsuleComponent()->GetUnscaledCapsuleRadius();
	const float HalfHeight = GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
	BodyMesh->SetRelativeScale3D(FVector(Radius / 50.f, Radius / 50.f, HalfHeight / 50.f));
	FaceMarker->SetRelativeLocation(FVector(Radius, 0.f, HalfHeight * 0.6f));
	FaceMarker->SetRelativeScale3D(FVector(0.2f, 0.4f, 0.2f));
	// (12-27) Not once the hero's own body is on: it can be built before play begins (a saved character's look), and the
	// placeholder's size squashed the real sword to a sliver beside the hip: "I can't see my sword".
	if (!bArtWeapon)
	{
		WeaponMesh->SetRelativeLocation(FVector(30.f, Radius + 15.f, 10.f));
		WeaponMesh->SetRelativeScale3D(FVector(1.1f, 0.06f, 0.12f));
	}

	BodyMaterial = BodyMesh->CreateAndSetMaterialInstanceDynamic(0);
	SetBodyColor(BaseBodyColor);
}

void AWRCharacterBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWRCharacterBase, Weapon);
	DOREPLIFETIME(AWRCharacterBase, SlowExtraPct);
	DOREPLIFETIME_CONDITION(AWRCharacterBase, SwingSeq, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(AWRCharacterBase, SwingKindRep, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(AWRCharacterBase, SwingDurationRep, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(AWRCharacterBase, SwingVariantRep, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(AWRCharacterBase, SwingWindupRep, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(AWRCharacterBase, SwingActiveRep, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(AWRCharacterBase, SwingRecoveryRep, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(AWRCharacterBase, EquipLoadPct, COND_OwnerOnly);
	DOREPLIFETIME(AWRCharacterBase, bTwoHanded);
	DOREPLIFETIME(AWRCharacterBase, BuildupPct);
}

UAbilitySystemComponent* AWRCharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystem;
}

UWRAttributeSet* AWRCharacterBase::GetAttributes() const
{
	return Attributes;
}

bool AWRCharacterBase::IsAlive() const
{
	return Attributes && Attributes->GetHealth() > 0.f && !HasTag(WRTags::State_Dead);
}

bool AWRCharacterBase::HasTag(const FGameplayTag& Tag) const
{
	return AbilitySystem && AbilitySystem->HasMatchingGameplayTag(Tag);
}

float AWRCharacterBase::GetSpeedMultiplier() const
{
	if (!AbilitySystem || HasTag(WRTags::State_Dead) || HasTag(WRTags::Status_Frozen) || HasTag(WRTags::Status_Staggered) || HasTag(WRTags::Status_Unconscious)
		|| HasTag(WRTags::Status_Rooted))  // bola: can't move, can still bite
	{
		return 0.f;
	}
	// Attack/block slowdowns are predicted flags on the movement component, not tags.
	// Carrying more than inventory.carryKg slows you (the bag replicates to the owner, so both sides agree).
	float Load = 1.f;
	if (const UWRInventoryComponent* Inv = UWRInventoryComponent::FindFor(this))
	{
		if (Inv->GetCarryWeight() > WRTune(TEXT("inventory.carryKg"), 80.f)) Load = WRTune(TEXT("inventory.overweightSpeed"), 0.7f);
	}
	// Soaked: a lighter slow (status.defs.soak.slow) that doesn't stack with frost's. Drinking: a slow walk (potions).
	float Slow = HasTag(WRTags::Status_Slowed) ? WRTune(TEXT("status.slowMultiplier"), 0.6f) * FMath::Max(0.2f, 1.f - SlowExtraPct * 0.01f) : 1.f;
	if (HasTag(WRTags::Status_Soak)) Slow = FMath::Min(Slow, WRTune(TEXT("status.defs.soak.slow"), 0.8f));
	if (HasTag(WRTags::State_Drinking)) Slow *= WRArtifacts::Has(this, TEXT("rooted_potions")) ? 0.f : WRTune(TEXT("potions.walkMultiplier"), 0.4f);
	// A fold's Frenzy: its creatures move faster.
	if (IsCreature()) Slow *= WRPortals::CreaturePace(this);
	// A blizzard's deep snow in the open (WRSurvival sets the tag; both machines read it).
	if (HasTag(WRTags::Weather_DeepSnow)) Slow *= WRTune(TEXT("weather.deepSnowRun"), 0.85f);
	// The Swamp's quag (WRSwampSystems sets the tag on the server; both machines read it): run x0.5, sunk or not.
	if (HasTag(WRSwampTags::Quag)) Slow *= WRTune(TEXT("swampHazards.quag.runMultiplier"), 0.5f);
	// Swamp leeches on you: you still act, at x0.85 (both machines read the replicated latch; WRSwampCreatures).
	Slow *= WRSwampGrip::MoveScale(this);
	// Held in a forest creature's hug or coils (no moving), Hivebacks clinging in a heat ball (-10% each): WRForestCreatures.
	Slow *= WRForestGrip::MoveScale(this);
	// Foul air in the Fungal caverns: just under full pace, so no sprint (WRFungalHazards).
	Slow *= WRFungal::MoveScale(this);
	// Wading the Mother's Throat's risen flood (Vharra's Sinking): x0.75 (both machines read the replicated flood).
	Slow *= FWRSwampBoss::WadeScale(this);
	// Pushing through the Ancient forest's thornbrake without a pass: run x0.5 (the server sets the tag 0.6 s after
	// contact; both machines read the replicated tag, cooks/biome-forest.md 2.8).
	Slow *= WRForestHazards::MoveScale(this);
	// The Desert: soft sand, the belt, quicksand, a broken brine crust, a slide's burial (replicated tags: WRDesertHazards).
	Slow *= WRDesertHz::MoveScale(this);
	// The Lightning path: Swift and high Charge (both machines read them: the owner predicts with the same numbers).
	// The Nature path: an enemy's Pollen haze (both machines see the plants), an Entangle's boss slow (server bodies).
	// The Tide path: an ally's Current (+6/12/18%), Heavy water's deeper soak on creatures (WRTidePath.cpp).
	return Slow * SpeedBoost * Load * WRLightning::MoveSpeedScale(this) * WRNature::MoveSpeedScale(this) * WRTidePath::MoveSpeedScale(this);
}

void AWRCharacterBase::InitVitals(float MaxHealth, float MaxStamina, float MaxPoise)
{
	if (!HasAuthority() || !AbilitySystem)
	{
		return;
	}
	AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetMaxHealthAttribute(), MaxHealth);
	AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetHealthAttribute(), MaxHealth);
	AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetMaxStaminaAttribute(), MaxStamina);
	AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetStaminaAttribute(), MaxStamina);
	AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetMaxPoiseAttribute(), MaxPoise);
	AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetPoiseAttribute(), MaxPoise);
	AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetBurnBuildupAttribute(), 0.f);
	AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetFrostBuildupAttribute(), 0.f);
	AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetHeatAttribute(), 0.f);
	AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetChillAttribute(), 0.f);
	AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetChargeAttribute(), 0.f);
	// Growth (the Nature path) is a spender: you wake with a full bar (resources.growth.startFull).
	AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetGrowthAttribute(), WRTune(TEXT("resources.growth.startFull"), 1.f) > 0.f && GetAttributes() ? GetAttributes()->GetMaxGrowth() : 0.f);
	// Stance (creatures and bosses: COMBAT-AND-LESSONS 1.4), by its tier or its own number.
	const float Stance = UWRCombatLibrary::MaxStanceFor(this);
	AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetMaxStanceAttribute(), Stance);
	AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetStanceAttribute(), Stance);
	ParriesTaken = 0;
}

FGameplayAbilitySpecHandle AWRCharacterBase::GrantAbility(TSubclassOf<UGameplayAbility> AbilityClass, EWRAbilityInput Input, int32 Level)
{
	if (!HasAuthority() || !AbilitySystem || !AbilityClass)
	{
		return FGameplayAbilitySpecHandle();
	}
	FGameplayAbilitySpec Spec(AbilityClass, Level, static_cast<int32>(Input), this);
	return AbilitySystem->GiveAbility(Spec);
}

void AWRCharacterBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateVisuals(DeltaSeconds);
	// Where it last stood free, for a grab's release to sweep out from (SetDownClear).
	if (HasAuthority() && GetActorEnableCollision() && !GetAttachParentActor() && GetCharacterMovement() && GetCharacterMovement()->MovementMode != MOVE_None)
	{
		LastFreeAt = GetActorLocation();
		bHasFreeAt = true;
	}
	// The Wind path's movement (every machine the same: Lift's jump, the air hop, the air dash's airtime).
	WRWind::TickMovement(this, DeltaSeconds);

	// Blocking keeps you facing where you aim, so the guard covers what you're looking at.
	if (Controller && HasTag(WRTags::State_Blocking))
	{
		SetActorRotation(FRotator(0.f, GetControlRotation().Yaw, 0.f));
	}

	if (HasAuthority() && Status)
	{
		const UWRCharacterMovementComponent* Move = Cast<UWRCharacterMovementComponent>(GetCharacterMovement());
		Status->SetSprintDraining(Move && Move->IsSprinting() && GetVelocity().SizeSquared2D() > FMath::Square(10.f));
	}
}

void AWRCharacterBase::Die(AActor* Killer)
{
	if (!HasAuthority() || HasTag(WRTags::State_Dead) || !AbilitySystem)
	{
		return;
	}
	// An invulnerable tester (WRGod) doesn't die of anything: whatever took the health is given back.
	if (WRGod::IsInvulnerable(this))
	{
		if (const UWRAttributeSet* A = GetAttributes()) AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetHealthAttribute(), A->GetEffectiveMaxHealth());
		return;
	}
	WRWorld::OnKilled(this, Killer);   // quests (a kill with its status still on), before anything clears
	WRPortals::OnKilled(this, Killer);   // a fold's boss (its clear) or an escaped one
	WRArtifacts::OnKilled(this, Killer); // The Feather's window, the Hive Seed, Grave Count
	WRDeeds::OnKilled(this, Killer);     // species and belts for the achievements; a survivor's days alive and deathless runs
	AbilitySystem->CancelAllAbilities();
	AbilitySystem->AddLooseGameplayTag(WRTags::State_Dead, 1, EGameplayTagReplicationState::TagOnly);
	GetCharacterMovement()->DisableMovement();
	UE_LOG(LogWildreach, Log, TEXT("DEATH %s killed by %s"), *GetName(), *GetNameSafe(Killer));
	MulticastDied();
	OnDeath(Killer);
}

bool AWRCharacterBase::IsHostileTo(const AWRCharacterBase* Other) const
{
	if (!Other || Other == this)
	{
		return false;
	}
	// A survivor never fights their own (or a clanmate's) tames; survivors fight each other only where PvP allows.
	const APlayerState* PS = GetPlayerState();
	const FString OtherOwner = Other->GetTameOwner();
	if (PS && !OtherOwner.IsEmpty() && FWRSocialRules::CanShare(OtherOwner, PS->GetPlayerName()))
	{
		return false;
	}
	if (PS && Other->GetPlayerState())
	{
		return FWRSocialRules::PlayersCanFight(this, Other);
	}
	return true;
}

FString AWRCharacterBase::GetDisplayLabel() const
{
	const APlayerState* PS = GetPlayerState();
	return PS ? PS->GetPlayerName() : GetName();
}

void AWRCharacterBase::ReportHit(float Damage, EWRHitResult Result, uint16 FxFlags, AActor* Source, const FVector& Origin)
{
	if (HasAuthority())
	{
		MulticastHit(Damage, Result, FxFlags, Source, Origin);
	}
}

void AWRCharacterBase::MulticastHit_Implementation(float Damage, EWRHitResult Result, uint16 FxFlags, AActor* Source, FVector_NetQuantize Origin)
{
	HitFlash = Result == EWRHitResult::Hit ? 0.15f : 0.f;
	HitFlagsShown = FxFlags;
	HitOriginShown = !FVector(Origin).IsNearlyZero() ? FVector(Origin) : Source ? Source->GetActorLocation() : GetActorLocation();
	HitDamageShown = Damage;
	HitSourceShown = Source;
	OnHitVisual(Result);
	OnHitShown.Broadcast(this, Damage, Result);
	// Impact, hit sound, hit-stop, shake, hit marker and damage number (nothing on a dedicated server).
	WRFx::ShowHit(this, Source, Damage, Result, FxFlags, Origin);
}

void AWRCharacterBase::MulticastDied_Implementation()
{
	// Placeholder death: tip the body over and grey it out.
	BodyMesh->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
	SetBodyColor(FLinearColor(0.15f, 0.15f, 0.15f));
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	OnDeathVisual();
	WRSound::Voice(this, TEXT("death"));   // here, not by watching health: a boss is gone soon after
}

void AWRCharacterBase::PlaySwing(EWRSwingKind Kind, float Duration, uint8 Variant, float Windup, float Active, float Recovery)
{
	if (IsLocallyControlled() || GetNetMode() != NM_DedicatedServer)
	{
		SwingVariantShown = Variant;
		SwingWindupShown = Windup;
		SwingActiveShown = Active;
		SwingRecoveryShown = Recovery;
		StartSwingVisual(Kind, Duration);
	}
	if (HasAuthority())
	{
		SwingKindRep = Kind;
		SwingDurationRep = Duration;
		SwingVariantRep = Variant;
		SwingWindupRep = Windup;
		SwingActiveRep = Active;
		SwingRecoveryRep = Recovery;
		++SwingSeq;
	}
}

void AWRCharacterBase::OnRep_Swing()
{
	SwingVariantShown = SwingVariantRep;
	SwingWindupShown = SwingWindupRep;
	SwingActiveShown = SwingActiveRep;
	SwingRecoveryShown = SwingRecoveryRep;
	StartSwingVisual(SwingKindRep, SwingDurationRep);
}

bool AWRCharacterBase::IsSwinging() const
{
	const UWorld* World = GetWorld();
	return Swing.Start >= 0.0 && World && World->GetTimeSeconds() < Swing.End;
}

void AWRCharacterBase::SetCombatTag(const FGameplayTag& Tag, bool bOn)
{
	if (!AbilitySystem || !Tag.IsValid())
	{
		return;
	}
	if (HasAuthority())
	{
		// One count per tag from here (the ability that owns the window), replicated so others and the AI read it.
		AbilitySystem->SetLooseGameplayTagCount(Tag, bOn ? 1 : 0, EGameplayTagReplicationState::TagOnly);
	}
	else if (IsLocallyControlled())
	{
		// The owner's own copy, so a buffered press sees its window at once (the server's arrives a round trip later).
		if (bOn && !LocalCombatTags.Contains(Tag))
		{
			LocalCombatTags.Add(Tag);
			AbilitySystem->AddLooseGameplayTag(Tag);
		}
		else if (!bOn && LocalCombatTags.Remove(Tag) > 0)
		{
			AbilitySystem->RemoveLooseGameplayTag(Tag);
		}
	}
}

namespace WRSetDownImpl
{
	// A standing body's room, a touch smaller than its capsule so resting on the floor or brushing a wall still fits.
	static FCollisionShape Room(const AWRCharacterBase* C)
	{
		return FCollisionShape::MakeCapsule(FMath::Max(5.f, C->BodyRadius() - 3.f), FMath::Max(10.f, C->BodyHalfHeight() - 5.f));
	}
	static FCollisionQueryParams Query(const AWRCharacterBase* C, const AActor* Holder)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(WRSetDown), false, C);
		if (Holder) Params.AddIgnoredActor(Holder);
		return Params;
	}
	static bool Fits(const AWRCharacterBase* C, const AActor* Holder, const FVector& At)
	{
		return AWRCharacterBase::BodyFitsAt(C->GetWorld(), At, C->BodyRadius(), C->BodyHalfHeight(), Query(C, Holder));
	}
	// Where a body stood: the holder's own floor, with this body's feet on it (a holder shorter than it has its middle
	// lower than this body's).
	static FVector Stood(const AWRCharacterBase* C, const AActor* Holder)
	{
		return Holder->GetActorLocation() + FVector(0.f, 0.f, C->BodyHalfHeight() + 5.f - Holder->GetSimpleCollisionHalfHeight());
	}
	// A spot in the open from where the holder stood (not through a wall into the next passage or out of the cave).
	static bool InSight(const AWRCharacterBase* C, const AActor* Holder, const FVector& At)
	{
		FHitResult Hit;
		return !Holder || !C->GetWorld()->LineTraceSingleByChannel(Hit, Stood(C, Holder), At, ECC_Pawn, Query(C, Holder));
	}
	// Room there and in the open from the holder: a body wholly inside a thick wall touches none of the cave's one-sided
	// surfaces, and the room test alone passed it (12-08: let go 42 cm into the Sinkroot squeeze, it fell through the floor).
	static bool Clear(const AWRCharacterBase* C, const AActor* Holder, const FVector& At)
	{
		return Fits(C, Holder, At) && InSight(C, Holder, At);
	}
}

float AWRCharacterBase::BodyRadius() const
{
	return GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleRadius() : 34.f;
}

float AWRCharacterBase::BodyHalfHeight() const
{
	return GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 88.f;
}

bool AWRCharacterBase::BodyFitsAt(const UWorld* World, const FVector& At, float Radius, float HalfHeight, const FCollisionQueryParams& Params)
{
	if (!World) return true;
	const FCollisionShape FitShape = FCollisionShape::MakeCapsule(FMath::Max(5.f, Radius - 3.f), FMath::Max(10.f, HalfHeight - 5.f));
	if (World->OverlapBlockingTestByChannel(At, FQuat::Identity, ECC_Pawn, FitShape, Params)) return false;
	// Every way out: a one-sided surface only answers a sweep that starts in it and moves into it (sunk 60 cm into a floor,
	// a sweep up out of it reports nothing).
	for (const FVector& Dir : { FVector(0.f, 0.f, -1.f), FVector(1.f, 0.f, 0.f), FVector(-1.f, 0.f, 0.f), FVector(0.f, 1.f, 0.f), FVector(0.f, -1.f, 0.f), FVector(0.f, 0.f, 1.f) })
	{
		FHitResult Hit;
		if (World->SweepSingleByChannel(Hit, At, At + Dir * 2.f, FQuat::Identity, ECC_Pawn, FitShape, Params) && Hit.bStartPenetrating) return false;
	}
	return true;
}

FVector AWRCharacterBase::StandOnFloor(const AActor* Holder, const FVector& At) const
{
	// The first surface under its middle, if it's above its feet: its feet are in the floor (a hold puts a body by the
	// holder's own feet, and a holder standing lower sinks it: 12-08, a Rootcoil held the walker 65 cm into the Sinkroot's
	// floor, which holds from above only, and let go it fell through). A ray, as a sweep that starts in a surface passes it.
	const UWorld* World = GetWorld();
	const float HH = BodyHalfHeight();
	FHitResult Floor;
	if (World && World->LineTraceSingleByChannel(Floor, At, At - FVector(0.f, 0.f, HH + 20.f), ECC_Pawn, WRSetDownImpl::Query(this, Holder)) && Floor.ImpactPoint.Z > At.Z - HH + 2.f)
	{
		return FVector(At.X, At.Y, Floor.ImpactPoint.Z + HH + 5.f);
	}
	return At;
}

FVector AWRCharacterBase::FreeWayTo(const AActor* Holder, const FVector& Want) const
{
	const UWorld* World = GetWorld();
	if (!World || !bHasFreeAt) return Want;
	const FCollisionQueryParams Params = WRSetDownImpl::Query(this, Holder);
	FVector Spot = Want;
	FHitResult Hit;
	if (World->SweepSingleByChannel(Hit, LastFreeAt, Want, FQuat::Identity, ECC_Pawn, WRSetDownImpl::Room(this), Params))
	{
		Spot = Hit.bStartPenetrating ? LastFreeAt : Hit.Location;
	}
	// A ray down the middle of the way as well: it meets a surface whichever way it faces, where a sweep passes one seen
	// from behind (12-08: the Sinkroot squeeze's side let a sweep from the chamber through into the rock beyond, where
	// there's no floor that faces up, and a body let go there fell 25 m).
	FHitResult Ray;
	if (World->LineTraceSingleByChannel(Ray, LastFreeAt, Want, ECC_Pawn, Params))
	{
		const FVector Dir = (Want - LastFreeAt).GetSafeNormal();
		const float Short = FMath::Max(0.f, Ray.Distance - BodyRadius() - 10.f);
		if (Short < FVector::Dist(LastFreeAt, Spot)) Spot = LastFreeAt + Dir * Short;
	}
	return Spot;
}

FVector AWRCharacterBase::ClearSpotFrom(const AActor* Holder, const FVector& Want) const
{
	const UWorld* World = GetWorld();
	if (!World || !Holder || WRSetDownImpl::Clear(this, Holder, Want))
	{
		return Want;
	}
	// Out from where the holder stands toward the spot, stopping short of whatever is in the way.
	const FVector From = WRSetDownImpl::Stood(this, Holder);
	FHitResult Hit;
	if (!World->SweepSingleByChannel(Hit, From, Want, FQuat::Identity, ECC_Pawn, WRSetDownImpl::Room(this), WRSetDownImpl::Query(this, Holder)))
	{
		return Want;
	}
	return Hit.bStartPenetrating ? From : Hit.Location;
}

void AWRCharacterBase::SetDownClear(const AActor* Holder)
{
	UWorld* World = GetWorld();
	const FVector At = GetActorLocation();
	if (!World) return;
	// Out from where it last stood free toward where it was let go: a sweep that starts in the open stops at the first rock
	// face it meets, as the movement's own do. (A body wholly inside the rock sees every surface from behind, and no test
	// of the spot itself finds the rock: 12-08, let go in the Sinkroot squeeze's rock, every overlap and sweep there
	// said it fitted, and it fell through into the Iron Seam.)
	if (bHasFreeAt && FVector::Dist(LastFreeAt, At) < WRTune(TEXT("grab.setDownReach"), 6000.f))
	{
		const FVector Spot = StandOnFloor(Holder, FreeWayTo(Holder, At));
		if (Spot.Equals(At, 1.f))
		{
			// A clear way there from the open, and its feet over the floor: it's in the open too.
			UE_LOG(LogWildreach, Verbose, TEXT("SETDOWN %s let go at %s by %s: a clear way from where it stood free (%s)"), *GetName(), *At.ToCompactString(), Holder ? *Holder->GetName() : TEXT("nothing"), *LastFreeAt.ToCompactString());
			return;
		}
		SetActorLocation(Spot, false, nullptr, ETeleportType::TeleportPhysics);
		UE_LOG(LogWildreach, Log, TEXT("SETDOWN %s let go at %s by %s (it stood free at %s): set down %.0f cm off at %s"), *GetName(), *At.ToCompactString(),
			Holder ? *Holder->GetName() : TEXT("nothing"), *LastFreeAt.ToCompactString(), FVector::Dist(At, Spot), *Spot.ToCompactString());
		return;
	}
	UE_LOG(LogWildreach, Log, TEXT("SETDOWN %s let go at %s: no free place on record (%s, %.0f m off)"), *GetName(), *At.ToCompactString(), bHasFreeAt ? TEXT("too far") : TEXT("none"), bHasFreeAt ? FVector::Dist(LastFreeAt, At) / 100.f : 0.f);
	if (WRSetDownImpl::Clear(this, Holder, At))
	{
		return;
	}
	FVector Spot = ClearSpotFrom(Holder, At);
	if (!WRSetDownImpl::Clear(this, Holder, Spot))
	{
		// Back toward the holder is blocked too (a smaller holder in a squeeze): the nearest room round where it was let
		// go, up a little first, then out in rings; and last of all, on top of the holder.
		bool bFound = false;
		const float R = BodyRadius();
		for (int32 Ring = 0; Ring <= 3 && !bFound; ++Ring)
		{
			const float Out = Ring * (R + 40.f);
			const int32 Ways = Ring == 0 ? 1 : 8;
			for (int32 W = 0; W < Ways && !bFound; ++W)
			{
				const float A = W * UE_TWO_PI / Ways;
				for (const float Up : { 0.f, 60.f, 140.f })
				{
					const FVector Try = At + FVector(FMath::Cos(A) * Out, FMath::Sin(A) * Out, Up);
					if (WRSetDownImpl::Fits(this, Holder, Try) && WRSetDownImpl::InSight(this, Holder, Try)) { Spot = Try; bFound = true; break; }
				}
			}
		}
		if (!bFound && Holder)
		{
			Spot = Holder->GetActorLocation() + FVector(0.f, 0.f, Holder->GetSimpleCollisionHalfHeight() + BodyHalfHeight() + 20.f);
		}
	}
	SetActorLocation(Spot, false, nullptr, ETeleportType::TeleportPhysics);
	UE_LOG(LogWildreach, Log, TEXT("SETDOWN %s let go in rock at %s by %s: set down %.0f cm away at %s"), *GetName(), *At.ToCompactString(),
		Holder ? *Holder->GetName() : TEXT("nothing"), FVector::Dist(At, Spot), *Spot.ToCompactString());
}

void AWRCharacterBase::MulticastStanceBreak_Implementation(bool bBroken)
{
	OnStanceBreakVisual(bBroken);
}

void AWRCharacterBase::StartSwingVisual(EWRSwingKind Kind, float Duration)
{
	VisualSwing = Kind;
	VisualSwingTime = 0.f;
	VisualSwingDuration = FMath::Max(Duration, 0.05f);
	OnSwingVisual(Kind, Duration);
	// The swing's whoosh (survivors) or the attack call (creatures); casts sound at the spell itself.
	if (IsCreature() && Kind != EWRSwingKind::Cast) WRSound::Voice(this, TEXT("attack"));
	else if (Kind == EWRSwingKind::Light) WRSound::PlayOn(this, TEXT("swing.light"));
	else if (Kind == EWRSwingKind::Heavy || Kind == EWRSwingKind::WeaponArt) WRSound::PlayOn(this, TEXT("swing.heavy"));
}

void AWRCharacterBase::MulticastSound_Implementation(FName Event)
{
	// "voice.<kind>": the character's own voice (a creature's call by its species, WRSound::Voice).
	const FString E = Event.ToString();
	if (E.StartsWith(TEXT("voice.")))
	{
		WRSound::Voice(this, FName(*E.RightChop(6)));
		return;
	}
	WRSound::PlayOn(this, Event);
}

void AWRCharacterBase::SetBodyColor(const FLinearColor& Color)
{
	if (BodyMaterial && Color != ShownBodyColor)
	{
		ShownBodyColor = Color;
		BodyMaterial->SetVectorParameterValue(TEXT("Color"), Color);
	}
}

void AWRCharacterBase::UpdateVisuals(float DeltaSeconds)
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	// Blade swing: sweep from right-back to left-front over the swing's duration.
	float Yaw = 60.f;
	float Pitch = 0.f;
	if (VisualSwing != EWRSwingKind::None)
	{
		VisualSwingTime += DeltaSeconds;
		const float T = FMath::Clamp(VisualSwingTime / VisualSwingDuration, 0.f, 1.f);
		const float Ease = FMath::InterpEaseInOut(0.f, 1.f, T, 2.f);
		if (VisualSwing == EWRSwingKind::Heavy || VisualSwing == EWRSwingKind::WeaponArt)
		{
			Pitch = FMath::Lerp(70.f, -20.f, Ease);
			Yaw = 0.f;
		}
		else if (VisualSwing == EWRSwingKind::Cast)
		{
			Yaw = 0.f;
			Pitch = 20.f;
		}
		else
		{
			Yaw = FMath::Lerp(80.f, -70.f, Ease);
		}
		if (T >= 1.f)
		{
			VisualSwing = EWRSwingKind::None;
		}
	}
	if (!bArtWeapon)
	{
		WeaponMesh->SetRelativeRotation(FRotator(Pitch, Yaw, 0.f));
	}

	// Status tint so placeholder bodies read at a glance.
	FLinearColor Color = BaseBodyColor;
	if (HasTag(WRTags::State_Dead)) Color = FLinearColor(0.15f, 0.15f, 0.15f);
	else if (HasTag(WRTags::Status_Frozen)) Color = FLinearColor(0.6f, 0.9f, 1.f);
	else if (HasTag(WRTags::Status_Staggered)) Color = FLinearColor(1.f, 1.f, 0.3f);
	else if (HasTag(WRTags::Status_Burn)) Color = FLinearColor::LerpUsingHSV(BaseBodyColor, FLinearColor(1.f, 0.35f, 0.f), 0.6f);
	else if (HasTag(WRTags::Status_Slowed)) Color = FLinearColor::LerpUsingHSV(BaseBodyColor, FLinearColor(0.4f, 0.6f, 1.f), 0.5f);
	if (HitFlash > 0.f)
	{
		HitFlash -= DeltaSeconds;
		Color = FLinearColor::White;
	}
	SetBodyColor(Color);
}
