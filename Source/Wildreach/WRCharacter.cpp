#include "WRCharacter.h"
#include "WRLand.h"
#include "WROutfitMesh.h"
#include "WRSiege.h"
#include "WRGod.h"
#include "WROceanCreatures.h"
#include "WRDesertCreatures.h"
#include "WRDesertHazards.h"
#include "WRUnderwater.h"
#include "WRGraveBosses.h"
#include "WRSkyBosses.h"
#include "WRWarHall.h"
#include "WRRaiding.h"
#include "WRLifeSkills.h"
#include "WRFishing.h"
#include "WRAnimInstance.h"
#include "WRHeroAnimInstance.h"
#include "WRWeapons.h"
#include "WRRangedMesh.h"
#include "WRWeaponMesh.h"
#include "WRCameraBoom.h"
#include "WRSocial.h"
#include "WRWorldDressing.h"
#include "WRSwampCreatures.h"
#include "WRForestCreatures.h"
#include "WRForestHazards.h"
#include "Wildreach.h"
#include "WRAbilities.h"
#include "WRAttributeSet.h"
#include "WRCharacterMovementComponent.h"
#include "WRCreature.h"
#include "WRSound.h"
#include "WRGameMode.h"
#include "WRGameplayTags.h"
#include "WRInventory.h"
#include "WRPathComponent.h"
#include "WRPlayerController.h"
#include "WRPlayerState.h"
#include "WRResourceNode.h"
#include "WRStatusComponent.h"
#include "WRTuning.h"
#include "AbilitySystemComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "AnimationRuntime.h"
#include "EngineUtils.h"
#include "Dom/JsonObject.h"
#include "EnhancedInputComponent.h"
#include "WRPadInput.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "WRKeyBindings.h"
#include "WRAnimNotifies.h"
#include "WRFx.h"
#include "WRCombatRules.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/ConfigCacheIni.h"
#include "WRPlayerUI.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Net/UnrealNetwork.h"
#include "Components/LODSyncComponent.h"
#include "Engine/SkeletalMeshSocket.h"
#include "WRBladePath.h"
#include "GroomComponent.h"
#include "GroomAsset.h"
#include "GroomBindingAsset.h"
#include "PoseSearch/PoseSearchDatabase.h"
#include "Animation/AnimInstance.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/GameStateBase.h"

AWRCharacter::AWRCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 540.f, 0.f);
	Move->MaxWalkSpeed = 450.f;
	Move->JumpZVelocity = 500.f;
	Move->AirControl = 0.35f;

	ThirdPersonBoom = CreateDefaultSubobject<UWRCameraBoom>(TEXT("ThirdPersonBoom"));  // eases back out after a wall or trunk
	ThirdPersonBoom->SetupAttachment(RootComponent);
	// Over-the-shoulder so your own body doesn't hide what you're aiming at.
	ThirdPersonBoom->TargetArmLength = 420.f;
	ThirdPersonBoom->SocketOffset = FVector(0.f, 75.f, 85.f);
	ThirdPersonBoom->bUsePawnControlRotation = true;

	ThirdPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ThirdPersonCamera"));
	ThirdPersonCamera->SetupAttachment(ThirdPersonBoom, USpringArmComponent::SocketName);
	ThirdPersonCamera->bUsePawnControlRotation = false;

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(RootComponent);
	FirstPersonCamera->SetRelativeLocation(FVector(10.f, 0.f, 64.f));
	FirstPersonCamera->bUsePawnControlRotation = true;
	FirstPersonCamera->bAutoActivate = false;

	BaseBodyColor = FLinearColor(0.55f, 0.6f, 0.7f);
	Status->bSurvivalNeeds = true;

	Body = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetVisibility(false);
	// The pose always updates (bones only refresh when seen): footsteps of a survivor behind you, or your own in first
	// person (where your body is hidden from you), come from the animation's foot phase.
	Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;

	// The MetaHuman's head and the rest of the hero (filled from player_art.json by LoadBodyArt).
	Face = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Face"));
	Face->SetupAttachment(Body);
	Face->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Face->SetVisibility(false);
	Face->bCastHiddenShadow = true;  // first person hides the head from you; your shadow keeps it
	static const TCHAR* GroomSlots[] = { TEXT("Hair"), TEXT("Eyebrows"), TEXT("Eyelashes"), TEXT("Beard"), TEXT("Mustache") };
	for (const TCHAR* Slot : GroomSlots)
	{
		UGroomComponent* Groom = CreateDefaultSubobject<UGroomComponent>(Slot);
		Groom->SetupAttachment(Face);
		Groom->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Groom->SetVisibility(false);
		Groom->bCastHiddenShadow = true;
		Grooms.Add(Groom);
	}
	static const TCHAR* OutfitSlots[] = { TEXT("OutfitHead"), TEXT("OutfitChest"), TEXT("OutfitHands"), TEXT("OutfitLegs") };
	for (const TCHAR* Slot : OutfitSlots)
	{
		USkeletalMeshComponent* Piece = CreateDefaultSubobject<UWROutfitMesh>(Slot);
		Piece->SetupAttachment(Body);
		Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Piece->SetVisibility(false);
		Piece->bCastHiddenShadow = true;
		Outfit.Add(Piece);
	}
	// Ascendant halo-crest (tier 6) and the Blood path's canine caps (WRHeroLook.cpp).
	HaloCrest = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("HaloCrest"));
	HaloCrest->SetupAttachment(Body);
	HaloCrest->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HaloCrest->SetVisibility(false);
	HaloCrest->bCastHiddenShadow = true;
	Canines = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Canines"));
	// On the teeth socket only while worn (WRHeroLook): attached there always, every body without a mesh loaded (the
	// townsfolk far off) logged a missing-socket warning each frame.
	Canines->SetupAttachment(Body);
	Canines->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Canines->SetVisibility(false);
	Canines->SetCastShadow(false);
	LODSync = CreateDefaultSubobject<ULODSyncComponent>(TEXT("LODSync"));
	Dive = CreateDefaultSubobject<UWRDiveComponent>(TEXT("Dive"));

	ShieldMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShieldMesh"));
	ShieldMesh->SetupAttachment(Body);
	ShieldMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ShieldMesh->SetVisibility(false);

	RangedMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RangedMesh"));
	RangedMesh->SetupAttachment(Body);
	RangedMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RangedMesh->SetVisibility(false);
}

void AWRCharacter::BeginPlay()
{
	Super::BeginPlay();
	Body->PrimaryComponentTick.AddPrerequisite(this, PrimaryActorTick);  // animate from this frame's movement
	if (GetNetMode() != NM_DedicatedServer) Body->RegisterOnBoneTransformsFinalizedDelegate(FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateUObject(this, &AWRCharacter::EyeAfterPose));
	LoadBodyArt();
	// (12-28) A host's own survivor is possessed, dressed and all, before play begins in the world it opens: the body was
	// built then in the wraps, what its saved armour asked for after that waited for this moment and nobody asked again (a
	// host came back to their world drawn in the starting wraps until they changed a piece).
	if (bBodyLoaded && !(LoadedLook == HeroLook)) OnRep_HeroLook();
	ApplyViewMode();
	Cast<UWRCharacterMovementComponent>(GetCharacterMovement())->SprintSpeed = WRTune(TEXT("player.sprintSpeed"), 750.f);
	GetCharacterMovement()->MaxWalkSpeed = WRTune(TEXT("player.walkSpeed"), 450.f);
	// Movement (FULL-GAME 9): 0.15 s to full speed and a quick stop, so starts and stops read; motion matching's
	// warping keeps the feet planted on the snappier capsule.
	{
		UCharacterMovementComponent* Move = GetCharacterMovement();
		Move->MaxAcceleration = WRTune(TEXT("player.maxAcceleration"), 5000.f);
		Move->BrakingDecelerationWalking = WRTune(TEXT("player.brakingDeceleration"), 4000.f);
		Move->bUseSeparateBrakingFriction = true;
		Move->BrakingFriction = WRTune(TEXT("player.brakingFriction"), 6.f);
		Move->GroundFriction = WRTune(TEXT("player.groundFriction"), 8.f);
	}
	DefaultFriction = GetCharacterMovement()->GroundFriction;
	DefaultBraking = GetCharacterMovement()->BrakingDecelerationWalking;
	DefaultAcceleration = GetCharacterMovement()->MaxAcceleration;
}

void AWRCharacter::Tick(float DeltaSeconds)
{
	{ QUICK_SCOPE_CYCLE_COUNTER(STAT_WRHero_Base); Super::Tick(DeltaSeconds); }
	if (IsPlainFolk())
	{
		if (GetNetMode() == NM_DedicatedServer) return;
		TickBodyAnim();
		if ((FolkClock -= DeltaSeconds) <= 0.f) { FolkClock = 1.f; TickPathMarks(1.f); }
		return;
	}
	// Blocking keeps you facing where you aim (WRCharacterBase): the movement mustn't also turn the body toward a
	// strafe or a step back, or the two fight every frame and the body wobbles (worse on a long frame). Same rule as
	// aiming and first person; set on every machine so prediction agrees.
	GetCharacterMovement()->bOrientRotationToMovement = !(bFirstPerson || bAiming || DrawFor > 0.f || HasTag(WRTags::State_Blocking));
	{ QUICK_SCOPE_CYCLE_COUNTER(STAT_WRHero_Bow); TickBow(DeltaSeconds); }
	QUICK_SCOPE_CYCLE_COUNTER(STAT_WRHero_Rest);
	{ QUICK_SCOPE_CYCLE_COUNTER(STAT_WRHero_Marks); TickPathMarks(DeltaSeconds); }  // the path marks (server picks the strengths, every drawing machine applies them)
	if (GetNetMode() != NM_DedicatedServer)
	{
		if (IsLocallyControlled())
		{
			QUICK_SCOPE_CYCLE_COUNTER(STAT_WRHero_Local);
			TickAimCamera(DeltaSeconds);
			TickDiveInput();
			FWRRaiding::TickThrowArc(this, DeltaSeconds);   // a fire pot's arc while you aim it
			FWRSiege::TickLocalCrew(this, DeltaSeconds);    // a siege post's stick and aim to the engine
			TickCombatCamera(DeltaSeconds);
			// (12-28: the eye was put on the last frame's head: a step or a blow moved the hands against the view by however
			// far the head had gone since, a jitter at speed and an arm across the screen on a slow frame. The pose places it
			// now; this is for a body with no pose this frame.)
			if (GFrameCounter > EyeFrame + 2) TickFirstPersonCamera(DeltaSeconds);
		}
		BodyAimTurn = FMath::FInterpTo(BodyAimTurn, IsAimingRanged() ? RangedAimYaw : 0.f, DeltaSeconds, 10.f);
		{ QUICK_SCOPE_CYCLE_COUNTER(STAT_WRHero_Anim); TickBodyAnim(); }
		TickGuardEdge();
	}
	{ QUICK_SCOPE_CYCLE_COUNTER(STAT_WRHero_Survival); TickSurvivalLook(DeltaSeconds); }
	{ QUICK_SCOPE_CYCLE_COUNTER(STAT_WRHero_Consume); TickConsumeLook(DeltaSeconds); }
	{ QUICK_SCOPE_CYCLE_COUNTER(STAT_WRHero_Work); TickWorkLook(DeltaSeconds); }
	RefreshStow();
	if (HasAuthority()) TickHeldUse();
	if (IsLocallyControlled())
	{
		TickInputBuffer();
	}
	if (HasAuthority())
	{
		UpdateReplicatedAccel();
		// Swimming XP (life skill): metres swum across the water, checked twice a second (a jump in distance, a
		// teleport or a respawn, doesn't count).
		SwimCheck += DeltaSeconds;
		if (SwimCheck >= 0.5f)
		{
			SwimCheck = 0.f;
			const FVector Here = GetActorLocation();
			if (GetCharacterMovement()->IsSwimming() && IsAlive() && !LastSwimAt.IsZero())
			{
				const float Step = FVector::Dist2D(Here, LastSwimAt);
				if (Step < GetCharacterMovement()->GetMaxSpeed() * 0.5f * 1.5f + 50.f) SwumCm += Step;
				if (SwumCm >= 1000.f)
				{
					UWRLifeSkillsComponent::Award(this, TEXT("swimming"), TEXT("swim"), 0.5f, SwumCm / 100.f);
					SwumCm = 0.f;
				}
			}
			LastSwimAt = GetCharacterMovement()->IsSwimming() ? Here : FVector::ZeroVector;
		}
	}
	// Slick ice: the same check runs on the server and the owning client, so movement prediction agrees.
	if (HasAuthority() || IsLocallyControlled())
	{
		const FVector Feet = GetActorLocation() - FVector(0.f, 0.f, GetSimpleCollisionHalfHeight());
		// (A war-hall's ice flags are slick the same way: WRWarHall.)
		QUICK_SCOPE_CYCLE_COUNTER(STAT_WRHero_Ice);
		const bool bIce = (FWRBiomeHazards::KindAt(Feet) == TEXT("ice") || WRWarHall::IceAt(this, Feet)) && !FWRBiomeHazards::Resists(this, TEXT("ice"));
		if (bIce != bOnIce)
		{
			bOnIce = bIce;
			UCharacterMovementComponent* Move = GetCharacterMovement();
			Move->GroundFriction = bIce ? WRTune(TEXT("hazards.iceFriction"), 0.3f) : DefaultFriction;
			Move->BrakingDecelerationWalking = bIce ? WRTune(TEXT("hazards.iceBraking"), 100.f) : DefaultBraking;
			Move->MaxAcceleration = bIce ? WRTune(TEXT("hazards.iceAcceleration"), 600.f) : DefaultAcceleration;
		}
	}
}

void AWRCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWRCharacter, bFirstPerson);
	DOREPLIFETIME(AWRCharacter, BodyStyle);
	DOREPLIFETIME(AWRCharacter, HeroLook);
	DOREPLIFETIME(AWRCharacter, PathMarks);
	DOREPLIFETIME(AWRCharacter, RangedItem);
	DOREPLIFETIME(AWRCharacter, bRangedMode);
	DOREPLIFETIME(AWRCharacter, bAiming);
	DOREPLIFETIME_CONDITION(AWRCharacter, DrawFor, COND_SkipOwner);
	DOREPLIFETIME(AWRCharacter, SelectedAmmo);
	DOREPLIFETIME(AWRCharacter, GliderKind);
	DOREPLIFETIME(AWRCharacter, ChannelEndsAt);
	DOREPLIFETIME(AWRCharacter, ChannelSeconds);
	DOREPLIFETIME(AWRCharacter, MeleeItem);
	DOREPLIFETIME_CONDITION(AWRCharacter, HeldItem, COND_SkipOwner);
	DOREPLIFETIME(AWRCharacter, Work);
	DOREPLIFETIME_CONDITION(AWRCharacter, ReplicatedAccel, COND_SimulatedOnly);
}

float AWRCharacter::ChannelFraction() const
{
	const UWorld* World = GetWorld();
	if (!World || ChannelSeconds <= 0.f || ChannelEndsAt <= 0.f) return -1.f;
	const AGameStateBase* GS = World->GetGameState();
	const float Now = GS ? float(GS->GetServerWorldTimeSeconds()) : float(World->GetTimeSeconds());
	return FMath::Clamp(1.f - (ChannelEndsAt - Now) / ChannelSeconds, 0.f, 1.f);
}

void AWRCharacter::InitAbilityActorInfo()
{
	AWRPlayerState* PS = GetPlayerState<AWRPlayerState>();
	if (!PS)
	{
		return;
	}
	AbilitySystem = PS->GetAbilitySystemComponent();
	Attributes = PS->GetAttributes();
	AbilitySystem->InitAbilityActorInfo(PS, this);
}

void AWRCharacter::ClearStaleTags()
{
	// The ASC lives on the PlayerState, so tags from the previous body would otherwise survive death.
	static const FGameplayTag Stale[] = {
		WRTags::State_Dead, WRTags::State_Invulnerable, WRTags::State_Parrying,
		WRTags::Status_Burn, WRTags::Status_Frostbite, WRTags::Status_Slowed, WRTags::Status_Frozen, WRTags::Status_Staggered };
	for (const FGameplayTag& Tag : Stale)
	{
		AbilitySystem->SetLooseGameplayTagCount(Tag, 0, EGameplayTagReplicationState::TagOnly);
	}
}

void AWRCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	InitAbilityActorInfo();

	AWRPlayerState* PS = GetPlayerState<AWRPlayerState>();
	if (!PS || !AbilitySystem)
	{
		return;
	}
	BodyStyle = PS->BodyStyle;  // replicates; a listen server or standalone game swaps its own copy now
	HeroLook.bHideHelmet = PS->bHideHelmet;
	SetHeroAppearance(PS->HeroFace, PS->HeroBuild);  // the face and build from the menu (?Look=), clamped
	LoadBodyArt();

	ClearStaleTags();
	if (!PS->bDefaultAbilitiesGranted)
	{
		PS->bDefaultAbilitiesGranted = true;
		GrantAbility(UWRGA_LightAttack::StaticClass(), EWRAbilityInput::Light);
		GrantAbility(UWRGA_HeavyAttack::StaticClass(), EWRAbilityInput::Heavy);
		GrantAbility(UWRGA_Dodge::StaticClass(), EWRAbilityInput::Dodge);
		GrantAbility(UWRGA_Block::StaticClass(), EWRAbilityInput::Block);
	}
	// The critical (riposte, backstab) comes from Light when there's a target for it (TryCritical).
	if (!AbilitySystem->FindAbilitySpecFromClass(UWRGA_Critical::StaticClass()))
	{
		GrantAbility(UWRGA_Critical::StaticClass(), EWRAbilityInput::None);
	}

	InitVitals(WRTune(TEXT("player.health"), 100.f), WRTune(TEXT("player.stamina"), 100.f), WRTune(TEXT("player.poise"), 40.f));
	AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetHungerAttribute(), 100.f);
	AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetThirstAttribute(), 100.f);
	PS->GetPaths()->ApplyToCharacter(this);
	PS->GetInventory()->GiveStartingKit();
	PS->GetInventory()->ApplyEquipment();
	// Path level can raise max health; respawn at full.
	AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetHealthAttribute(), Attributes->GetMaxHealth());
	AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetStaminaAttribute(), Attributes->GetMaxStamina());
}

void AWRCharacter::OnRep_BodyStyle()
{
	if (HasActorBegunPlay())
	{
		LoadBodyArt();  // otherwise BeginPlay loads it
	}
}

void AWRCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	InitAbilityActorInfo();
}

void AWRCharacter::OnDeath(AActor* Killer)
{
	AWRLootBag::ApplyDeathPenalty(this, GetPlayerState<AWRPlayerState>());
	WRFlow::SendDeathNote(this, Killer);  // the death screen: killer, bag, where you'll respawn
	if (AWRGameMode* GameMode = GetWorld()->GetAuthGameMode<AWRGameMode>())
	{
		GameMode->RequestRespawn(Controller);
	}
	DetachFromControllerPendingDestroy();
	SetLifeSpan(5.f);
}

// ---------------------------------------------------------------- view

void AWRCharacter::SetFirstPerson(bool bNewFirstPerson)
{
	bFirstPerson = bNewFirstPerson;
	ApplyViewMode();
	if (!HasAuthority())
	{
		ServerSetFirstPerson(bNewFirstPerson);
	}
}

void AWRCharacter::ServerSetFirstPerson_Implementation(bool bNewFirstPerson)
{
	bFirstPerson = bNewFirstPerson;
	ApplyViewMode();
}

void AWRCharacter::OnRep_FirstPerson()
{
	ApplyViewMode();
}

void AWRCharacter::ApplyViewMode()
{
	FirstPersonCamera->SetActive(bFirstPerson);
	ThirdPersonCamera->SetActive(!bFirstPerson);
	BodyMesh->SetOwnerNoSee(bFirstPerson);
	FaceMarker->SetOwnerNoSee(bFirstPerson);
	// Full-body first person (hero.md 2.7): you see your own arms, body and legs; the head and everything on it is
	// hidden from you (its shadow stays), so the eye sits inside nothing.
	Body->SetOwnerNoSee(false);
	Face->SetOwnerNoSee(bFirstPerson);
	for (UGroomComponent* Groom : Grooms)
	{
		Groom->SetOwnerNoSee(bFirstPerson);
	}
	if (Outfit.Num() > 0)
	{
		Outfit[0]->SetOwnerNoSee(bFirstPerson);  // the Head slot (hood, helm)
	}
	ShieldMesh->SetOwnerNoSee(bFirstPerson);  // it would fill the first-person view; the sword stays
	HaloCrest->SetOwnerNoSee(bFirstPerson);
	Canines->SetOwnerNoSee(bFirstPerson);
	if (HeadPiece)
	{
		HeadPiece->SetOwnerNoSee(bFirstPerson);  // a crown or circlet (WRHeroLook.cpp), like the Head slot
	}
	bEyeInit = false;
	// (12-27) A switch to first person while the camera had the hero hidden (a wall behind you) kept the sword, the outfit
	// and everything else on the body out of your sight until you switched back.
	if (bHiddenByCamera)
	{
		bHiddenByCamera = false;
		for (USceneComponent* Child : Body->GetAttachChildren())
		{
			UPrimitiveComponent* P = Cast<UPrimitiveComponent>(Child);
			const bool bHeadsOwn = P && (P == Face || P == ShieldMesh || P == HaloCrest || P == Canines || P == HeadPiece || (Outfit.Num() > 0 && P == Outfit[0]) || Cast<UGroomComponent>(Child));
			if (P && !bHeadsOwn) P->SetOwnerNoSee(false);
		}
	}

	// First person: body yaw follows the camera. Third person: body turns toward movement.
	bUseControllerRotationYaw = bFirstPerson;
	GetCharacterMovement()->bOrientRotationToMovement = !bFirstPerson;
}

void AWRCharacter::StartViewSwing(FName Kind, float Duration)
{
	if (!bFirstPerson || !IsLocallyControlled()) return;
	const bool bRow = SwingWindupShown > 0.f && (Kind == TEXT("light") || Kind == TEXT("heavy"));
	ViewSwing = Kind;
	ViewSwingAt = GetWorld()->GetTimeSeconds();
	ViewSwingVariant = bRow ? SwingVariantShown : ViewSwingVariant + 1;
	ViewSwingTimes[0] = bRow ? SwingWindupShown : Duration * 0.42f;
	ViewSwingTimes[1] = FMath::Max(0.07f, bRow ? SwingActiveShown : Duration * 0.16f);
	ViewSwingTimes[2] = FMath::Clamp(bRow ? SwingRecoveryShown : Duration * 0.42f, 0.18f, 0.55f);
}

void AWRCharacter::FillViewHands(FWRHeroAnimInput& H)
{
	const double Now = GetWorld()->GetTimeSeconds();
	const float Dt = GetWorld()->GetDeltaSeconds();
	const bool bView = bFirstPerson && IsLocallyControlled() && IsAlive() && !bSleepPose && H.Seat < 0.01f && H.Climb < 0.01f && H.Crew < 0.01f && H.Work < 0.01f && H.Reach < 0.01f
		&& H.Consume < 0.01f && H.BowHold < 0.01f && (!IsRangedOut() || RangedAnimGroup() == TEXT("throw")) && !GetCharacterMovement()->IsSwimming() && !HasTag(WRTags::State_Dodging);
	const bool bWeapon = (WeaponMesh && WeaponMesh->IsVisible() && !WeaponMesh->bHiddenInGame && WeaponMesh->GetStaticMesh()) || (ToolMesh && ToolMesh->IsVisible() && !ToolMesh->bHiddenInGame);
	const bool bThrown = IsRangedOut() && RangedAnimGroup() == TEXT("throw"), bThrownSpear = bThrown && RangedMesh->IsVisible() && FWRItemRegistry::Get().Find(RangedItem) && WRRangedMesh::Find(FWRItemRegistry::Get().Find(RangedItem)->HeldMesh);
	const bool bItem = H.Carry > 0.01f || (bThrown && !bThrownSpear);
	// A thrown spear is gone from the hand until the next one is up.
	const float Thrown = float(Now - GunShotAt) - WRTune(TEXT("ranged.throwDelay"), 0.45f);
	const bool bGone = bThrown && Thrown > 0.f && Thrown < 0.55f;
	if (RangedMesh->bHiddenInGame != bGone) RangedMesh->SetHiddenInGame(bGone);
	// The fingers close round what the hand holds, on everyone's screen (the clips' own hands are open).
	GripRightBlend = FMath::FInterpConstantTo(GripRightBlend, ((bWeapon && !IsRangedOut()) || bThrownSpear) && H.Consume < 0.01f && IsAlive() ? 1.f : 0.f, Dt, 1.f / 0.15f);
	GripLeftBlend = FMath::FInterpConstantTo(GripLeftBlend, H.TorchCarry > 0.01f ? 1.f : 0.f, Dt, 1.f / 0.15f);
	H.GripRight = GripRightBlend;
	H.GripLeft = GripLeftBlend;
	const auto Smooth = [](float A) { return A * A * (3.f - 2.f * A); };
	const auto V = [](const TCHAR* Key, const FVector& Def)
	{
		TArray<FString> P;
		FWRTuning::Get().Str(*FString::Printf(TEXT("fp.hold.%s"), Key), TEXT("")).ParseIntoArray(P, TEXT(","));
		return P.Num() == 3 ? FVector(FCString::Atod(*P[0]), FCString::Atod(*P[1]), FCString::Atod(*P[2])) : Def;
	};

	// Where the weapon rests: low on the right, standing up out of the fist; a spear lies forward; across you in a guard;
	// laid over at a sprint.
	const FName HeldClass = bWeapon ? FWRWeapons::Get().ClassFor(this).Id : NAME_None;
	const bool bLong = HeldClass == TEXT("spear");
	// (a head on a haft leans out before you, where you can see it; a scythe's further still)
	const bool bHafted = bWeapon && !bLong && ((ToolMesh && ToolMesh->IsVisible()) || HeldClass == TEXT("axe") || HeldClass == TEXT("pick_hammer") || HeldClass == TEXT("great_hammer")), bScythe = HeldClass == TEXT("scythe");
	ViewGuardBlend = FMath::FInterpConstantTo(ViewGuardBlend, bView && H.Stance == EWRHeroStance::Block ? 1.f : 0.f, Dt, 1.f / 0.12f);
	ViewSprintBlend = FMath::FInterpTo(ViewSprintBlend, H.Gait == EWRHeroGait::Sprint && H.Velocity.Size2D() > 400.f ? 1.f : 0.f, Dt, 8.f);
	const float Guard = Smooth(ViewGuardBlend);
	const bool bShield = ShieldMesh && ShieldMesh->IsVisible() && !ShieldMesh->bHiddenInGame && ShieldMesh->GetStaticMesh();
	const float G = bShield ? 0.f : Guard;   // (behind a shield the weapon stays ready at its side)
	const FVector RestAt = bThrownSpear ? V(TEXT("throwAt"), FVector(30., 22., -13.)) : bItem ? V(TEXT("item"), FVector(38., 17., -19.)) : V(TEXT("at"), FVector(37., 19., -20.));
	const FVector RestBlade = bThrownSpear ? V(TEXT("throwBlade"), FVector(0.97, -0.14, 0.12)) : bLong ? V(TEXT("spear"), FVector(0.9, -0.16, 0.34)) : FMath::Lerp(bScythe ? V(TEXT("scythe"), FVector(0.74, -0.16, 0.65)) : bHafted ? V(TEXT("haft"), FVector(0.6, -0.14, 0.79)) : V(TEXT("blade"), FVector(0.3, -0.22, 0.92)), V(TEXT("sprintBlade"), FVector(0.25, -0.75, 0.6)), double(ViewSprintBlend));
	FVector At = FMath::Lerp(RestAt, V(TEXT("guardAt"), FVector(36., 15., -15.)), double(G));
	FVector Blade = FMath::Lerp(RestBlade, V(TEXT("guardBlade"), FVector(0.2, -0.85, 0.45)), double(G)).GetSafeNormal();
	FVector Left = V(TEXT("torchAt"), FVector(36., -20., -18.));

	// A swing: from there to the wind-up, through the strike, and back.
	const float Since = float(Now - ViewSwingAt), Wind = ViewSwingTimes[0], Hit = ViewSwingTimes[1], Back = ViewSwingTimes[2];
	const bool bSwing = bView && !ViewSwing.IsNone() && Since < Wind + Hit + Back;
	if (bSwing && ViewSwing == TEXT("cast"))
	{
		// The free hand goes out toward what it is cast at.
		const float Up = FMath::Clamp(Since / FMath::Max(Wind, 0.05f), 0.f, 1.f), Out = FMath::Clamp((Since - Wind) / 0.1f, 0.f, 1.f), Down = FMath::Clamp((Since - Wind - Hit) / Back, 0.f, 1.f);
		Left = FMath::Lerp(FMath::Lerp(FMath::Lerp(FVector(20., -24., -44.), FVector(27., -13., -16.), double(Smooth(Up))), FVector(48., -7., -10.), double(Smooth(Out))), FVector(20., -24., -44.), double(Smooth(Down)));
	}
	else if (bSwing)
	{
		struct FKey { FVector At, Blade; };
		FKey Coil, Mid, End;
		const bool bOver = ViewSwing == TEXT("heavy") || ViewSwing == TEXT("chop") || (ViewSwing == TEXT("light") && ViewSwingVariant % 3 == 2);
		if (ViewSwing == TEXT("throw")) { Coil = { FVector(12., 25., -4.), FVector(0.96, -0.1, 0.24) }; Mid = { FVector(46., 14., -5.), FVector(0.98, -0.12, 0.05) }; End = { FVector(46., 4., -26.), FVector(0.75, -0.35, -0.5) }; }
		else if (!bWeapon) { Coil = { FVector(18., 17., -20.), FVector(0., -1., 0.2) }; Mid = { FVector(44., 7., -11.), FVector(0., -1., 0.1) }; End = { FVector(54., 2., -9.), FVector(0., -1., 0.) }; }
		else if (bLong) { Coil = { FVector(17., 20., -15.), FVector(0.97, -0.16, 0.12) }; Mid = { FVector(42., 13., -14.), FVector(0.98, -0.14, 0.06) }; End = { FVector(56., 8., -13.), FVector(0.98, -0.1, 0.02) }; }
		else if (bOver) { Coil = { FVector(24., 17., 9.), FVector(-0.45, 0.1, 0.9) }; Mid = { FVector(46., 9., 0.), FVector(0.62, -0.05, 0.78) }; End = { FVector(43., 1., -27.), FVector(0.86, -0.2, -0.45) }; }
		else if (ViewSwingVariant % 3 == 1) { Coil = { FVector(30., -13., -9.), FVector(0.1, -0.9, 0.42) }; Mid = { FVector(48., 5., -12.), FVector(0.97, -0.05, 0.22) }; End = { FVector(33., 29., -21.), FVector(0.3, 0.93, -0.1) }; }
		else { Coil = { FVector(27., 27., -6.), FVector(0.05, 0.75, 0.66) }; Mid = { FVector(48., 7., -11.), FVector(0.97, 0.05, 0.24) }; End = { FVector(35., -16., -23.), FVector(0.35, -0.92, -0.14) }; }
		const auto Between = [&](const FKey& A, const FKey& B, float K) { At = FMath::Lerp(A.At, B.At, double(K)); Blade = FMath::Lerp(A.Blade, B.Blade, double(K)).GetSafeNormal(); };
		const FKey Rest = { At, Blade };
		const float Half = Hit * 0.5f;
		if (Since < Wind) Between(Rest, Coil, Smooth(FMath::Clamp(Since / FMath::Max(Wind * 0.8f, 0.03f), 0.f, 1.f)));
		else if (Since < Wind + Half) Between(Coil, Mid, FMath::Square((Since - Wind) / Half));
		else if (Since < Wind + Hit) Between(Mid, End, 1.f - FMath::Square(1.f - (Since - Wind - Half) / Half));
		else Between(End, Rest, Smooth((Since - Wind - Hit) / Back));
	}

	const float Ease = 1.f / FMath::Max(0.02f, WRTune(TEXT("fp.hold.easeSeconds"), 0.18f));
	const bool bPunch = bSwing && !bWeapon && ViewSwing != TEXT("cast") && !bThrownSpear;
	ViewRightBlend = bView ? FMath::FInterpConstantTo(ViewRightBlend, bWeapon || bItem || bPunch || bThrownSpear ? 1.f : 0.f, Dt, bPunch ? 1.f / 0.08f : Ease) : 0.f;
	// (the left arm is kept down out of the way while a swing's clip would carry it across the eye)
	const bool bTorch = H.TorchCarry > 0.01f, bCast = bSwing && ViewSwing == TEXT("cast");
	const bool bShot = bView && Now < BodyOneShotUntil + 0.2;
	H.ViewShield = FVector::ZeroVector;
	if (bShield && !bTorch)
	{
		// The shield low at your left, its rim in sight; up in front of you in a guard, low enough to see over.
		if (!bCast) Left = FMath::Lerp(V(TEXT("shieldAt"), FVector(25., -34., -46.)), V(TEXT("shieldUpAt"), FVector(36., 2., -40.)), double(Guard));
		H.ViewShield = FMath::Lerp(V(TEXT("shieldFace"), FVector(0.55, -0.8, 0.1)), V(TEXT("shieldUpFace"), FVector(1., -0.1, 0.1)), double(Guard));
		const USkeletalMeshSocket* On = Body->GetSkeletalMeshAsset() ? Body->GetSkeletalMeshAsset()->FindSocket(ShieldSocket) : nullptr;
		H.ShieldFace = On ? On->GetSocketLocalTransform().GetUnitAxis(EAxis::Z) : FVector::ZeroVector;
		if (H.ShieldFace.IsNearlyZero()) H.ViewShield = FVector::ZeroVector;
	}
	else if (!bTorch && !bCast) Left = FVector(20., -24., -44.);
	bool bShieldAside = false;
	if (bShield && !bTorch && bSwing && !bCast)
	{
		// (a swing carries the weapon across where the shield is: it drops back at your side and comes up again after)
		const float Out = Smooth(FMath::Clamp(Since / FMath::Max(0.05f, Wind * 0.7f), 0.f, 1.f)) * (1.f - Smooth(FMath::Clamp((Since - Wind - Hit) / Back, 0.f, 1.f)));
		Left = FMath::Lerp(Left, V(TEXT("shieldAsideAt"), FVector(20., -30., -62.)), double(Out));
		bShieldAside = true;
		ShieldBackAt = Now + 0.25;
	}
	// (and stays out of sight a moment more: the arm comes round from the swing's end with it right across the eye)
	else if (bShield && Guard < 0.6f && Now < ShieldBackAt + 1.5)
	{
		// (until it is back at your left: the body is still turned from the blow a while after the hands are done with it)
		const APlayerController* Eye = Cast<APlayerController>(GetController());
		const FVector Off = Eye && Eye->PlayerCameraManager ? Eye->PlayerCameraManager->GetCameraRotation().UnrotateVector(ShieldMesh->Bounds.Origin - Eye->PlayerCameraManager->GetCameraLocation()) : FVector(0., -100., 0.);
		if (Now < ShieldBackAt || Off.Y > -0.5 * ShieldMesh->Bounds.SphereRadius) { bShieldAside = true; }
		else ShieldBackAt = 0.;
	}
	ViewLeftBlend = bView ? FMath::FInterpConstantTo(ViewLeftBlend, bTorch || bCast || bShot || bShield ? 1.f : 0.f, Dt, bShot ? 1.f / 0.06f : Ease) : 0.f;
	if (bShield) ShieldMesh->SetOwnerNoSee(bFirstPerson && (ViewLeftBlend < 0.5f || bShieldAside));   // (lying across the eye otherwise)
	H.ViewRight = Smooth(ViewRightBlend);
	H.ViewLeft = Smooth(ViewLeftBlend);
	H.ViewAtRight = At;
	H.ViewAtLeft = Left;
	H.ViewBlade = Blade;
	H.bViewGrip = (bWeapon && !bItem) || bPunch || bThrownSpear;
	H.ViewAlongRight = H.ViewAlongLeft = H.ViewBladeLeft = FVector::ZeroVector;
	FillGunHands(H);
	// To your own eye the weapon lies turned in the fist, so you see the flat of the blade or the side of the head, not its
	// edge; it turns true as it cuts.
	{
		const bool bCut = bSwing && ViewSwing != TEXT("cast") && Since < Wind + Hit;
		ViewRoll = FMath::FInterpTo(ViewRoll, bView && bWeapon && !bItem && !bLong ? (bCut ? WRTune(TEXT("fp.hold.rollCut"), 14.f) : WRTune(TEXT("fp.hold.roll"), 48.f)) : 0.f, Dt, bCut ? 16.f : 8.f);
		if (!FMath::IsNearlyEqual(ViewRoll, ViewRollShown, 0.05f))
		{
			ViewRollShown = ViewRoll;
			const FTransform Turned = FTransform(FQuat(FVector::XAxisVector, FMath::DegreesToRadians(ViewRoll))) * FistFrame();
			if (WeaponMesh && bArtWeapon) WeaponMesh->SetRelativeTransform(Turned);
			if (ToolMesh) ToolMesh->SetRelativeTransform(Turned);
		}
	}
	if (H.bViewGrip && Body->GetSkeletalMeshAsset())
	{
		const USkeletalMeshSocket* Socket = Body->GetSkeletalMeshAsset()->FindSocket(WeaponSocket);
		H.ViewGrip = (FistFrame() * (Socket ? Socket->GetSocketLocalTransform() : FTransform::Identity)).GetRotation();
	}
}

void AWRCharacter::FillGunHands(FWRHeroAnimInput& H)
{
	// (12-28) A crossbow or a blowgun, both hands on it where they belong, on everyone's screen: carried low across the
	// body, raised to the eye to aim, a kick when it goes; then the crossbow is dipped, the left hand draws the string back
	// to the nut, lays a bolt in the groove and takes the stock again. (The clips were made round other weapons: they left
	// it floating between open hands, or a palm over the eye.)
	const double Now = GetWorld()->GetTimeSeconds();
	const float Dt = GetWorld()->GetDeltaSeconds();
	const FWRItemDef* Gun = IsRangedOut() ? FWRItemRegistry::Get().Find(RangedItem) : nullptr;
	const bool bCrossbow = Gun && Gun->RangedKind == TEXT("crossbow");
	const bool bOut = Gun && (bCrossbow || Gun->RangedKind == TEXT("blowgun")) && RangedMesh->IsVisible() && IsAlive() && !bSleepPose && H.Seat < 0.01f && H.Climb < 0.01f && H.Crew < 0.01f && H.Work < 0.01f
		&& H.Reach < 0.01f && H.Consume < 0.01f && !GetCharacterMovement()->IsSwimming() && !HasTag(WRTags::State_Dodging);
	GunBlend = FMath::FInterpConstantTo(GunBlend, bOut ? 1.f : 0.f, Dt, 1.f / 0.2f);
	if (!bOut)
	{
		GunAimBlend = 0.f;
		return;
	}
	const auto Smooth = [](float A) { A = FMath::Clamp(A, 0.f, 1.f); return A * A * (3.f - 2.f * A); };
	const float Since = float(Now - GunShotAt), S = Since / FMath::Max(0.3f, GunReload);   // 0..1 through the reload
	const auto Part = [&](float A, float B) { return Smooth((S - A) / FMath::Max(0.001f, B - A)); };
	GunAimBlend = FMath::FInterpTo(GunAimBlend, bAiming || Since < 0.3f ? 1.f : 0.f, Dt, 11.f);
	const float Aim = GunAimBlend;
	const bool bEye = bFirstPerson && IsLocallyControlled();
	struct FHold { FVector At, Dir; };
	const auto Mix = [](const FHold& A, const FHold& B, float K) { return FHold{ FMath::Lerp(A.At, B.At, double(K)), FMath::Lerp(A.Dir, B.Dir, double(K)).GetSafeNormal() }; };
	FHold Carry, Up, Load;
	if (bCrossbow)
	{
		Carry = bEye ? FHold{ FVector(31., 15., -25.), FVector(0.97, -0.2, 0.1) } : FHold{ FVector(14., 15., -46.), FVector(0.72, -0.56, -0.28) };
		Up = bEye ? FHold{ FVector(28., -0.8, -15.2), FVector(1., 0., 0.) } : FHold{ FVector(20., 10., -25.), FVector(1., -0.03, 0.02) };
		Load = bEye ? FHold{ FVector(33., 11., -25.), FVector(0.86, -0.46, 0.12) } : FHold{ FVector(17., 10., -40.), FVector(0.8, -0.42, -0.4) };
	}
	else
	{
		Carry = bEye ? FHold{ FVector(32., 14., -23.), FVector(0.94, -0.28, 0.16) } : FHold{ FVector(14., 14., -44.), FVector(0.74, -0.52, 0.32) };
		Up = bEye ? FHold{ FVector(19., 1., -10.), FVector(1., 0., 0.) } : FHold{ FVector(20., 0., -10.), FVector(1., 0., 0.) };
		Load = Carry;
	}
	FHold Now_ = Mix(Carry, Up, Smooth(Aim));
	const float Dip = Part(0.1f, 0.26f) * (1.f - Part(0.84f, 1.f));
	if (S < 1.f) Now_ = Mix(Now_, Load, Dip);
	const float Kick = FMath::Exp(-Since * 13.f) * (bCrossbow ? 1.f : 0.3f);
	Now_.At.X -= 4.f * Kick;
	Now_.Dir = (Now_.Dir + FVector(0., 0., 0.07 * Kick)).GetSafeNormal();
	const FVector Dir = Now_.Dir, UpDir = FVector::VectorPlaneProject(FVector(0., -0.35 * Dip * (bCrossbow ? 1. : 0.), 1.), Dir).GetSafeNormal(), Right = (UpDir ^ Dir).GetSafeNormal();

	const float K = Smooth(GunBlend);
	H.bViewGrip = true;
	H.ViewRight = K;
	H.ViewAtRight = Now_.At;
	H.ViewBlade = bCrossbow ? UpDir : Dir;
	H.ViewAlongRight = bCrossbow ? Dir : -Right * 0.72 + UpDir * 0.7;
	H.GripRight = K;
	// The left hand: under the stock out in front; through a crossbow's reload up to the string, back with it to the nut,
	// down to the belt and up with a bolt.
	FVector At = bCrossbow ? Dir * 27. + UpDir * 7.6 : Dir * 29. - UpDir * 0.2;
	FVector Haft = Dir, Along = Right * 0.74 + UpDir * 0.68;
	float Grip = bCrossbow ? 0.62f : 1.f;
	if (bCrossbow && S < 1.f)
	{
		const FVector StringAt = Dir * FMath::Lerp(33.f, 7.f, Part(0.42f, 0.64f)) + UpDir * 13.4 - Right * 1.;
		const float ToString = Part(0.28f, 0.4f) * (1.f - Part(0.66f, 0.74f)), ToBelt = Part(0.64f, 0.73f) * (1.f - Part(0.74f, 0.84f)), ToGroove = Part(0.75f, 0.83f) * (1.f - Part(0.88f, 0.98f));
		At = FMath::Lerp(At, StringAt, double(ToString));
		At = FMath::Lerp(At, Dir * 2. - UpDir * 26. - Right * 14., double(ToBelt));
		At = FMath::Lerp(At, Dir * 20. + UpDir * 14.2 - Right * 1.5, double(ToGroove));
		const float Over = FMath::Max(ToString, ToGroove);
		Haft = FMath::Lerp(Haft, Right, double(Over)).GetSafeNormal();
		Along = FMath::Lerp(Along, Dir * 0.75 - UpDir * 0.66, double(Over)).GetSafeNormal();
		Grip = FMath::Lerp(Grip, 0.9f, Over);
	}
	H.ViewLeft = K;
	H.ViewAtLeft = Now_.At + At;
	H.ViewBladeLeft = Haft;
	H.ViewAlongLeft = Along;
	H.GripLeft = FMath::Max(0.51f, Grip) * K;
	H.GripInRight = FWRBladePaths::GripIn(Body->GetSkeletalMeshAsset(), TEXT("hand_r"));
	H.GripInLeft = FWRBladePaths::GripIn(Body->GetSkeletalMeshAsset(), TEXT("hand_l"));
	// The string is forward from the shot until the hand has it back on the nut.
	if (bCrossbow && WRRangedMesh::IsMade(Gun->HeldMesh))
	{
		UStaticMesh* Want = WRRangedMesh::Find(S < 0.65f ? Gun->HeldMesh + TEXT("_loosed") : Gun->HeldMesh);
		if (Want && RangedMesh->GetStaticMesh() != Want) RangedMesh->SetStaticMesh(Want);
	}
}

void AWRCharacter::EyeAfterPose()
{
	if (!bFirstPerson || EyeFrame == GFrameCounter || !IsLocallyControlled() || !GetWorld()) return;
	EyeFrame = GFrameCounter;
	TickFirstPersonCamera(GetWorld()->GetDeltaSeconds());
}

void AWRCharacter::TickFirstPersonCamera(float DeltaSeconds)
{
	if (!bFirstPerson || !Body->IsVisible() || DeltaSeconds <= 0.f)
	{
		return;
	}
	// The eye: the head bone after animation, a little forward and up (hero.md 2.7). Across the ground it follows the head
	// one to one; up and down it rides a critically damped spring with a short half-life and a small bob limit, so a
	// stride's bounce doesn't shake the view. The view's turn is always the controller's, never the head's (no roll).
	const FVector Forward = GetActorForwardVector();
	const float EyeForward = WRTune(TEXT("fp.eyeForward"), 9.f), EyeUp = WRTune(TEXT("fp.eyeUp"), 6.f);
	const FName HeadBone(TEXT("head"));
	FVector Eye = Body->DoesSocketExist(HeadBone) ? Body->GetSocketLocation(HeadBone) + Forward * EyeForward + FVector(0.f, 0.f, EyeUp)
	                                              : GetActorLocation() + FVector(0.f, 0.f, 64.f);
	// A roll in first person: the view only drops (30 cm and back over the roll), it never tumbles with the head.
	const double Now = GetWorld()->GetTimeSeconds();
	if (HasTag(WRTags::State_Dodging))
	{
		if (DodgeStartedAt < 0.0)
		{
			DodgeStartedAt = Now;
			DodgeEye = FirstPersonCamera->GetComponentLocation() - GetActorLocation();
		}
		const float Length = FMath::Max(WRTune(TEXT("player.dodgeDuration"), 0.45f), 0.1f);
		const float T = FMath::Clamp(float(Now - DodgeStartedAt) / Length, 0.f, 1.f);
		Eye = GetActorLocation() + DodgeEye - FVector(0.f, 0.f, WRTune(TEXT("fp.rollDrop"), 30.f) * FMath::Sin(T * PI));
		const float Vignette = WRTune(TEXT("fp.rollVignette"), 0.15f) * FMath::Clamp(1.f - float(Now - DodgeStartedAt) / 0.1f, 0.f, 1.f);
		FirstPersonCamera->PostProcessSettings.bOverride_VignetteIntensity = Vignette > 0.f;
		FirstPersonCamera->PostProcessSettings.VignetteIntensity = Vignette;
	}
	else if (DodgeStartedAt >= 0.0)
	{
		DodgeStartedAt = -1.0;
		FirstPersonCamera->PostProcessSettings.bOverride_VignetteIntensity = false;
	}
	if (!bEyeInit)
	{
		bEyeInit = true;
		EyeZ = float(Eye.Z);
		EyeZSpeed = 0.f;
	}
	// Critically damped spring (half-life), clamped to the bob limit around the head.
	const float HalfLife = FMath::Max(WRTune(TEXT("fp.halfLife"), 0.05f), 0.001f);
	const float Y = (4.f * 0.69314718f) / HalfLife / 2.f;
	const float J0 = EyeZ - float(Eye.Z);
	const float J1 = EyeZSpeed + J0 * Y;
	const float E = FMath::Exp(-Y * DeltaSeconds);
	EyeZ = E * (J0 + J1 * DeltaSeconds) + float(Eye.Z);
	EyeZSpeed = E * (EyeZSpeed - J1 * Y * DeltaSeconds);
	const float Bob = WRTune(TEXT("fp.bob"), 2.5f);
	EyeZ = FMath::Clamp(EyeZ, float(Eye.Z) - Bob, float(Eye.Z) + Bob);
	FirstPersonCamera->SetWorldLocation(FVector(Eye.X, Eye.Y, EyeZ));
}

void AWRCharacter::UpdateReplicatedAccel()
{
	// Server: what other machines' copies need for motion matching (the owner and the server have the real thing).
	const UCharacterMovementComponent* Move = GetCharacterMovement();
	const FVector Accel = Move->GetCurrentAcceleration();
	const float Max = FMath::Max(Move->GetMaxAcceleration(), 1.f);
	FWRReplicatedAccel Next;
	const float Angle = FMath::Atan2(float(Accel.Y), float(Accel.X));
	Next.Angle = uint8(FMath::RoundToInt(FMath::Fmod(Angle + 2.f * PI, 2.f * PI) / (2.f * PI) * 255.f));
	Next.Magnitude = uint8(FMath::Clamp(FMath::RoundToInt(float(Accel.Size2D()) / Max * 255.f), 0, 255));
	Next.Z = int8(FMath::Clamp(FMath::RoundToInt(float(Accel.Z) / Max * 127.f), -127, 127));
	if (const UWRHeroAnimInstance* Anim = BodyAnimInstance())
	{
		Next.Bits = uint8(Anim->HeroInput.Gait) | (uint8(Anim->HeroInput.Stance) << 2) | (Anim->HeroInput.bLockedOn ? 0x20 : 0);
	}
	else
	{
		// A dedicated server has no body: the same rules from the movement itself.
		const float Speed = Move->GetMaxSpeed();
		const uint8 Gait = Speed >= WRTune(TEXT("player.sprintSpeed"), 750.f) - 1.f ? 2 : Speed <= WRTune(TEXT("anim.mm.walkBelow"), 320.f) ? 0 : 1;
		const uint8 Stance = IsRangedOut() ? (bAiming || IsBowRaised() ? 2 : 1) : HasTag(WRTags::State_Blocking) ? 4 : 0;
		Next.Bits = Gait | (Stance << 2);
	}
	if (FMemory::Memcmp(&Next, &ReplicatedAccel, sizeof(FWRReplicatedAccel)) != 0)
	{
		ReplicatedAccel = Next;
	}
}

// ---------------------------------------------------------------- body art

void AWRCharacter::LoadBodyArt()
{
	if (GetNetMode() == NM_DedicatedServer || (bBodyLoaded && LoadedBodyStyle == BodyStyle && LoadedLook.SameBody(HeroLook)))
	{
		return;  // the server never draws bodies
	}
	const TSharedPtr<FJsonObject> Art = FWRTuning::LoadDataFile(TEXT("player_art.json"));
	const TSharedPtr<FJsonObject>* Heroes = nullptr;
	if (!Art.IsValid() || !Art->TryGetObjectField(TEXT("hero"), Heroes))
	{
		return;
	}
	// The body picked in the menu: "f" the female hero, anything else the male.
	const FString Sex = BodyStyle == TEXT("f") ? TEXT("f") : TEXT("m");
	const TSharedPtr<FJsonObject>* HeroPtr = nullptr;
	if (!(*Heroes)->TryGetObjectField(Sex, HeroPtr))
	{
		return;
	}
	const TSharedPtr<FJsonObject> Hero = *HeroPtr;
	// The face picked in the menu (hero.<sex>.faces, cook hero-look-2): its head, grooms and skin. Older art without
	// "faces" keeps its single face on the hero entry itself.
	TSharedPtr<FJsonObject> FaceRow = Hero;
	const TArray<TSharedPtr<FJsonValue>>* FaceRows = nullptr;
	if (Hero->TryGetArrayField(TEXT("faces"), FaceRows) && FaceRows->Num() > 0 && (*FaceRows)[HeroLook.Face % FaceRows->Num()]->AsObject().IsValid())
	{
		FaceRow = (*FaceRows)[HeroLook.Face % FaceRows->Num()]->AsObject();
	}
	// The build's body (lean / athletic / strong: one mesh per sex each, the face's own skin on it).
	FString BodyPath;
	const TArray<TSharedPtr<FJsonValue>>* BuildRows = nullptr;
	if (Hero->TryGetArrayField(TEXT("builds"), BuildRows) && BuildRows->Num() > 0)
	{
		BodyPath = (*BuildRows)[FMath::Min<int32>(HeroLook.Build, BuildRows->Num() - 1)]->AsString();
	}
	if (BodyPath.IsEmpty())
	{
		FaceRow->TryGetStringField(TEXT("body"), BodyPath);
	}
	if (BodyPath.IsEmpty())
	{
		Hero->TryGetStringField(TEXT("body"), BodyPath);
	}
	USkeletalMesh* BodyAsset = BodyPath.IsEmpty() ? nullptr : LoadObject<USkeletalMesh>(nullptr, *BodyPath);
	if (!BodyAsset)
	{
		UE_LOG(LogWildreach, Warning, TEXT("Player art: hero body %s not found, keeping the placeholder"), *BodyPath);
		return;
	}
	LoadedBodyStyle = BodyStyle;
	LoadedLook = HeroLook;
	bBodyLoaded = true;
	BodyAnims.Reset();
	BodyAnimRefs.Reset();
	BodyAnim = NAME_None;
	BodyOneShotUntil = 0.0;
	const double Yaw = Art->HasField(TEXT("meshYaw")) ? Art->GetNumberField(TEXT("meshYaw")) : -90.0;
	const TSharedPtr<FJsonObject>* Sockets = nullptr;
	Art->TryGetObjectField(TEXT("sockets"), Sockets);
	const auto SocketName = [Sockets](const TCHAR* Key, const TCHAR* Fallback)
	{
		FString Name;
		return FName(Sockets && (*Sockets)->TryGetStringField(Key, Name) ? *Name : Fallback);
	};
	WeaponSocket = SocketName(TEXT("weapon"), TEXT("weapon_r"));
	ShieldSocket = SocketName(TEXT("shield"), TEXT("shield_l"));
	TorchSocket = SocketName(TEXT("torch"), TEXT("torch_l"));
	HipSocket = SocketName(TEXT("hipLeft"), TEXT("hip_l"));

	// Feet on the capsule's bottom, facing the actor's forward (the MetaHuman faces +Y).
	Body->SetSkeletalMesh(BodyAsset);
	// The face's skin on whichever build is worn (all builds share one UV layout, so the neck seam matches).
	Body->EmptyOverrideMaterials();
	FString BodyMaterialPath;
	if (FaceRow->TryGetStringField(TEXT("bodyMaterial"), BodyMaterialPath))
	{
		if (UMaterialInterface* FaceSkin = LoadObject<UMaterialInterface>(nullptr, *BodyMaterialPath))
		{
			Body->SetMaterial(0, FaceSkin);
		}
	}
	const FBox Box = BodyAsset->GetBounds().GetBox();
	Body->SetRelativeScale3D(FVector::OneVector);
	BodyBaseZ = -GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - float(FMath::Min(Box.Min.Z, 0.0));
	SwimLift = 0.f;
	Body->SetRelativeLocation(FVector(0.f, 0.f, BodyBaseZ));
	BodyYaw = float(Yaw);
	BodyAimTurn = 0.f;
	Body->SetRelativeRotation(FRotator(0.f, Yaw, 0.f));
	Body->SetVisibility(true);
	BodyMesh->SetVisibility(false);
	FaceMarker->SetVisibility(false);

	// The head: the MetaHuman face mesh with its own animation blueprint (it copies the body's pose and runs the face
	// rig: blinks, the jaw), the grooms bound to it, rendered as cards in the game.
	FString FacePath, FaceAnimPath;
	FaceRow->TryGetStringField(TEXT("face"), FacePath);
	Art->TryGetStringField(TEXT("faceAnim"), FaceAnimPath);
	USkeletalMesh* FaceAsset = FacePath.IsEmpty() ? nullptr : LoadObject<USkeletalMesh>(nullptr, *FacePath);
	Face->SetSkeletalMesh(FaceAsset);
	Face->SetVisibility(FaceAsset != nullptr);
	if (FaceAsset)
	{
		if (UClass* FaceAnim = FaceAnimPath.IsEmpty() || bPlainFace ? nullptr : LoadClass<UAnimInstance>(nullptr, *FaceAnimPath))
		{
			Face->SetAnimInstanceClass(FaceAnim);
		}
		else
		{
			Face->SetLeaderPoseComponent(Body);  // no face rig: the head still follows the body
		}
	}
	const TSharedPtr<FJsonObject>* GroomSet = nullptr;
	FaceRow->TryGetObjectField(TEXT("grooms"), GroomSet);
	FaceHairParams.Reset();
	if (const TSharedPtr<FJsonObject>* HairColor = nullptr; FaceRow->TryGetObjectField(TEXT("hairColor"), HairColor))
	{
		for (const auto& P : (*HairColor)->Values)
		{
			FaceHairParams.Add(FName(*P.Key), float(P.Value->AsNumber()));
		}
	}
	// (round 11) The grooms ride the body's head bone, fitted from the head they were made on to this face. Bound to the
	// face (their binding has no source head, and our faces aren't the template's mesh) each hair root was projected
	// onto the nearest point of the face, and our heroes' heads stand ~11 cm higher and ~10% wider than the template's:
	// the beard landed on the throat and the hair on the nape. So, rigid (a plain face's jaw doesn't move anyway): from
	// the template's crown (hero.groomTemplate: SKM_Face's bounds "x,y,z,ex,ey,ez", cm) to this face's crown, widened to
	// its width, carried by the head; the eyelashes by the eyes instead (hero.lashTemplate: SKM_Face's eyes "x,y,z,spacing"
	// to this face's, scaled by their spacing). The grooms come made round two heads: SKM_Face, and MH_Groom_Head, the
	// same head 11 cm lower (every woman's hairstyle, some brows and lashes): those are raised by hero.groomLowShift
	// ("y,z" cm) first, a groom being the lower head's when its top is under its slot's split (it sat 11 cm low: bald
	// on top, the hair at the nape). hero.groomFit 0: bound as before.
	// (12-28) They come made round four heads, not two, and a crown and a width don't carry one head's shape to another's:
	// braids and slicked hair lay under the scalp (bald on top still, for a third of the styles). Data/groom_fit.json has each
	// groom's own fit on each face, measured skin to skin (Tools/art/groom_fit.py); the crown fit is for those without one.
	const TSharedPtr<FJsonObject> FitFile = FWRTuning::LoadDataFile(TEXT("groom_fit.json"));
	const TSharedPtr<FJsonObject>* FitRow = nullptr;
	FString FaceId;
	if (FitFile && FaceRow->TryGetStringField(TEXT("id"), FaceId)) FitFile->TryGetObjectField(FaceId, FitRow);
	const bool bFit = FaceAsset && WRTune(TEXT("hero.groomFit"), 1.f) > 0.f;
	FTransform GroomFit = FTransform::Identity, LashFit = FTransform::Identity, HeadInv = FTransform::Identity, LowShift = FTransform::Identity;
	bool bLashFit = false;
	if (bFit)
	{
		const auto Floats = [](const TCHAR* Key, const TCHAR* Fallback)
		{
			TArray<FString> P;
			FWRTuning::Get().Str(Key, Fallback).ParseIntoArray(P, TEXT(","));
			TArray<float> F;
			for (const FString& S : P) F.Add(FCString::Atof(*S));
			return F;
		};
		const TArray<float> TP = Floats(TEXT("hero.groomTemplate"), TEXT("0,2.0,153.1,17.4,12.2,18.6"));
		const FVector TC = TP.Num() >= 6 ? FVector(TP[0], TP[1], TP[2]) : FVector(0, 2.0, 153.1);
		const FVector TE = TP.Num() >= 6 ? FVector(TP[3], TP[4], TP[5]) : FVector(17.4, 12.2, 18.6);
		const FBoxSphereBounds FB = FaceAsset->GetImportedBounds();
		const float Wide = 0.5f * (FB.BoxExtent.X / FMath::Max(TE.X, 1.f) + FB.BoxExtent.Y / FMath::Max(TE.Y, 1.f));
		const FVector From(TC.X, TC.Y, TC.Z + TE.Z), To(FB.Origin.X, FB.Origin.Y, FB.Origin.Z + FB.BoxExtent.Z);
		GroomFit = FTransform(-From) * FTransform(FQuat::Identity, FVector::ZeroVector, FVector(Wide, Wide, 1.f)) * FTransform(To);
		const FReferenceSkeleton& Ref = FaceAsset->GetRefSkeleton();
		const auto RefCS = [&Ref](const TCHAR* Bone, FTransform& Out)
		{
			int32 I = Ref.FindBoneIndex(FName(Bone));
			if (I == INDEX_NONE) return false;
			Out = FTransform::Identity;
			for (; I != INDEX_NONE; I = Ref.GetParentIndex(I)) Out = Out * Ref.GetRefBonePose()[I];
			return true;
		};
		FTransform HeadRest = FTransform::Identity, EyeL, EyeR;
		RefCS(TEXT("head"), HeadRest);
		HeadInv = HeadRest.Inverse();
		const TArray<float> LP = Floats(TEXT("hero.lashTemplate"), TEXT("0,9.05,160.42,6.03"));
		if (LP.Num() >= 4 && RefCS(TEXT("FACIAL_L_Eye"), EyeL) && RefCS(TEXT("FACIAL_R_Eye"), EyeR))
		{
			const float Spread = FVector::Dist(EyeL.GetLocation(), EyeR.GetLocation()) / FMath::Max(LP[3], 1.f);
			LashFit = FTransform(-FVector(LP[0], LP[1], LP[2])) * FTransform(FQuat::Identity, FVector::ZeroVector, FVector(Spread)) * FTransform((EyeL.GetLocation() + EyeR.GetLocation()) * 0.5f);
			bLashFit = true;
		}
		const TArray<float> LS = Floats(TEXT("hero.groomLowShift"), TEXT("0.79,11.13"));
		LowShift = FTransform(FVector(0.f, LS.Num() >= 2 ? LS[0] : 0.79f, LS.Num() >= 2 ? LS[1] : 11.13f));
	}
	for (UGroomComponent* Groom : Grooms)
	{
		const TSharedPtr<FJsonObject>* Slot = nullptr;
		FString GroomPath, BindingPath;
		if (FaceAsset && GroomSet && (*GroomSet)->TryGetObjectField(Groom->GetName(), Slot))
		{
			(*Slot)->TryGetStringField(TEXT("groom"), GroomPath);
			(*Slot)->TryGetStringField(TEXT("binding"), BindingPath);
		}
		UGroomAsset* GroomAsset = GroomPath.IsEmpty() ? nullptr : LoadObject<UGroomAsset>(nullptr, *GroomPath);
		UGroomBindingAsset* Binding = BindingPath.IsEmpty() ? nullptr : LoadObject<UGroomBindingAsset>(nullptr, *BindingPath);
		Groom->SetUseCards(true);
		Groom->SetGroomAsset(GroomAsset, bFit ? nullptr : Binding, false);
		const bool bLashes = Groom->GetFName() == TEXT("Eyelashes");
		if (bFit)
		{
			// Which head it was made round: its own top against its slot's split (measured round 11: hair tops 173-178 cm
			// on SKM_Face, 160-163 on the lower head; brows 165 / 152; lashes 163 / 150; beards 162; moustaches 157).
			const FName SlotName = Groom->GetFName();
			const float Split = SlotName == TEXT("Hair") ? 167.f : SlotName == TEXT("Mustache") ? 151.f : 156.5f;
			const bool bLow = GroomAsset && Groom->CalcBounds(FTransform::Identity).GetBox().Max.Z < Split;
			Groom->AttachToComponent(Body, FAttachmentTransformRules::KeepRelativeTransform, TEXT("head"));
			FTransform Fit = (bLow ? LowShift : FTransform::Identity) * (bLashes && bLashFit ? LashFit : GroomFit);
			const TArray<TSharedPtr<FJsonValue>>* F = nullptr;
			if (FitRow && GroomAsset && (*FitRow)->TryGetArrayField(GroomAsset->GetName(), F) && F->Num() == 6)
			{
				const auto N = [F](int32 i) { return (*F)[i]->AsNumber(); };
				Fit = FTransform(FQuat(FVector::XAxisVector, FMath::DegreesToRadians(N(3))), FVector(0., N(4), N(5)), FVector(N(0), N(1), N(2)));
			}
			Groom->SetRelativeTransform(Fit * HeadInv);
		}
		else if (Groom->GetAttachParent() != Face)
		{
			Groom->AttachToComponent(Face, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		}
		Groom->SetEnableSimulation(false);
		Groom->SetVisibility(GroomAsset != nullptr && !(bFit && !bLashFit && bLashes));   // (no eyes to fit lashes to: none)
		// The hair cards in the Wildreach hair material (path motion: Lightning's lift, Wind's stir; hero.md 2.6).
		Groom->EmptyOverrideMaterials();
		FString CardsPath, CardsSlot = TEXT("MI_Hair_Cards");
		Art->TryGetStringField(TEXT("hairCardsMaterial"), CardsPath);
		Art->TryGetStringField(TEXT("hairCardsSlot"), CardsSlot);
		const int32 CardsIndex = GroomAsset ? Groom->GetMaterialIndex(FName(*CardsSlot)) : INDEX_NONE;
		UMaterialInterface* Cards = CardsPath.IsEmpty() || CardsIndex == INDEX_NONE ? nullptr : LoadObject<UMaterialInterface>(nullptr, *CardsPath);
		if (Cards)
		{
			Groom->SetMaterial(CardsIndex, Cards);
		}
	}
	// The worn armour's look (or the Survivor Wraps), its trims and the skin hidden under it; then the skin, eye and
	// hair materials for the path marks (WRHeroLook.cpp). ApplyOutfit also rebuilds the LOD sync.
	BuildLookMaterials();
	ApplyOutfit(Art);
	ApplyPathMarks(true);

	// The weapon in the right hand's socket (the palm's frame: X out of the fist past the index finger, Z out of the
	// palm), its blade out of the fist: the model for what is held (WRWeaponMesh; UpdateWeaponLook picks it) has the fist at
	// its origin.
	WeaponMesh->AttachToComponent(Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale, WeaponSocket);
	WeaponMesh->SetRelativeTransform(FTransform(FQuat(FVector::XAxisVector, FMath::DegreesToRadians(ViewRollShown))) * FistFrame());
	if (UStaticMesh* Held = WRWeaponMesh::Find(MeleeItem.IsNone() ? FName(TEXT("iron_sword")) : MeleeItem)) WeaponMesh->SetStaticMesh(Held);
	WeaponMesh->EmptyOverrideMaterials();
	bArtWeapon = true;

	// The shield on the left forearm's socket (X along the forearm toward the wrist, Z out of the back of the arm, its
	// origin already off the arm): its face out, its top toward the hand, its back resting on the socket.
	UStaticMesh* Shield = WRWeaponMesh::Shield();
	bShieldShown = Shield && BodyAsset->FindSocket(ShieldSocket);
	ShieldMesh->SetVisibility(bShieldShown);
	if (bShieldShown)
	{
		const FQuat Rot = FQuat(FRotationMatrix::MakeFromXY(FVector::ZAxisVector, FVector::XAxisVector)) * FQuat(FRotationMatrix::MakeFromXY(FVector::ZAxisVector, FVector::YAxisVector)).Inverse();
		ShieldMesh->SetStaticMesh(Shield);
		ShieldMesh->AttachToComponent(Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale, ShieldSocket);
		ShieldMesh->SetRelativeRotation(Rot.Rotator());
		ShieldMesh->SetRelativeLocation(FVector(0.f, 0.f, WRTune(TEXT("player.shieldOffArm"), 0.f) + 2.f));   // (its wood clear of the arm, the strap round it)
	}

	// The clips (retargeted onto the hero once, Content/Wildreach/Characters/Hero/Anims).
	FString AnimDir;
	Art->TryGetStringField(TEXT("animDir"), AnimDir);
	const TSharedPtr<FJsonObject>* Anims = nullptr;
	if (Art->TryGetObjectField(TEXT("anims"), Anims))
	{
		for (const TPair<FString, TSharedPtr<FJsonValue>>& Set : (*Anims)->Values)
		{
			FBodyAnimSet& Out = BodyAnims.Add(FName(*Set.Key));
			for (const TSharedPtr<FJsonValue>& Name : Set.Value->AsArray())
			{
				const FString Clip = Name->AsString().StartsWith(TEXT("/")) ? Name->AsString() : AnimDir + Name->AsString();
				if (UAnimSequenceBase* Anim = LoadObject<UAnimSequenceBase>(nullptr, *FString::Printf(TEXT("%s.%s"), *Clip, *FPaths::GetBaseFilename(Clip))))
				{
					Out.Clips.Add(Anim);
					BodyAnimRefs.Add(Anim);
				}
				else
				{
					UE_LOG(LogWildreach, Warning, TEXT("Player art: clip %s not found"), *Clip);
				}
			}
		}
	}
	UE_LOG(LogWildreach, Log, TEXT("Player art: hero %s (%s) with %d clips"), *BodyAsset->GetName(), *Sex, BodyAnimRefs.Num());
	// The hero's animation instance (motion-matched locomotion under the layered one-shots), set up after the mesh.
	Body->SetAnimInstanceClass(UWRHeroAnimInstance::StaticClass());
	SetupBodyAnim(Art, Hero);
	ApplyViewMode();
	UpdateWeaponLook();  // a ranged weapon may already be out
}

bool AWRCharacter::TeleportTo(const FVector& Dest, const FRotator& Rot, bool bIsATest, bool bNoCheck)
{
	// The round island's ground is solid only near bodies, made a few times a second: someone put down where nobody was
	// had half a second to fall through it (12-28: on to the Copperfall's slope, and under it for good). The next pieces
	// over too, near an edge.
	if (!bIsATest)
	{
		for (const FVector& O : { FVector::ZeroVector, FVector(400.f, 0.f, 0.f), FVector(-400.f, 0.f, 0.f), FVector(0.f, 400.f, 0.f), FVector(0.f, -400.f, 0.f) }) WRLand::SolidAt(GetWorld(), Dest + O);
	}
	return Super::TeleportTo(Dest, Rot, bIsATest, bNoCheck);
}

FTransform AWRCharacter::FistFrame() const
{
	// In the weapon socket's own space: X out of the fist (index side), Y toward the fingers (the knuckles' way). Shared
	// with the blade path the server judges swings with (WRBladePath).
	return FWRBladePaths::FistFrameOf(Body->GetSkeletalMeshAsset(), WeaponSocket);
}

UWRHeroAnimInstance* AWRCharacter::BodyAnimInstance() const
{
	return Cast<UWRHeroAnimInstance>(Body->GetAnimInstance());
}

UAnimSequenceBase* AWRCharacter::BodyClip(FName Key) const
{
	const FBodyAnimSet* Set = BodyAnims.Find(Key);
	return Set && Set->Clips.Num() > 0 ? Set->Clips[0].Get() : nullptr;
}

void AWRCharacter::SetupBodyAnim(const TSharedPtr<FJsonObject>& Art, const TSharedPtr<FJsonObject>& Hero)
{
	UWRHeroAnimInstance* Anim = BodyAnimInstance();
	if (!Anim)
	{
		UE_LOG(LogWildreach, Warning, TEXT("Player art: no animation instance on the body"));
		return;
	}
	Anim->ResetSetup();
	const auto LoadClipAt = [](const FString& Path) -> UAnimSequenceBase*
	{
		return Path.IsEmpty() ? nullptr : LoadObject<UAnimSequenceBase>(nullptr, *FString::Printf(TEXT("%s.%s"), *Path, *FPaths::GetBaseFilename(Path)));
	};
	FString IdlePath, TurnLeft, TurnRight;
	Art->TryGetStringField(TEXT("locoIdle"), IdlePath);
	Art->TryGetStringField(TEXT("turnLeft"), TurnLeft);
	Art->TryGetStringField(TEXT("turnRight"), TurnRight);
	UAnimSequenceBase* Idle = LoadClipAt(IdlePath);
	if (Idle)
	{
		BodyAnimRefs.Add(Idle);
	}
	// The base layer's own set holds the idle (until the first match) and the turn-in-place steps; motion matching does
	// the rest of the locomotion.
	Anim->AddLocoSet(TEXT("hero"), Idle, {});
	Anim->SetTurnClips(TEXT("hero"), LoadClipAt(TurnLeft), LoadClipAt(TurnRight));
	Anim->SetMeshForward(FRotator(0.f, BodyYaw, 0.f).UnrotateVector(FVector::ForwardVector));

	const auto Names = [&Art](const TCHAR* Field, TArray<FName> Fallback)
	{
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (Art->TryGetArrayField(Field, List))
		{
			Fallback.Reset();
			for (const TSharedPtr<FJsonValue>& V : *List) Fallback.Add(FName(*V->AsString()));
		}
		return Fallback;
	};
	FString Upper = TEXT("spine_01");
	Art->TryGetStringField(TEXT("upperBody"), Upper);
	Anim->SetUpperBody(FName(*Upper), Names(TEXT("spineBones"), { TEXT("spine_02"), TEXT("spine_03"), TEXT("spine_04"), TEXT("spine_05") }));
	Anim->SetLegs(Names(TEXT("legBones"), { TEXT("thigh_l"), TEXT("calf_l"), TEXT("foot_l"), TEXT("thigh_r"), TEXT("calf_r"), TEXT("foot_r") }));
	FullBodyKeys.Reset();
	for (const FName& Key : Names(TEXT("fullBody"), { TEXT("dodge"), TEXT("death"), TEXT("swim"), TEXT("tread"), TEXT("gather"), TEXT("chop"), TEXT("pickup") }))
	{
		FullBodyKeys.Add(Key);
	}

	// The chooser: state x gait x stance -> the databases to search (player_art.json "locomotion"; "fallback" for far
	// copies of other players).
	FString MMDir;
	Art->TryGetStringField(TEXT("mmDir"), MMDir);
	const auto Rows = [&](const TCHAR* Field)
	{
		TArray<FWRHeroLocoRow> Out;
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (!Art->TryGetArrayField(Field, List))
		{
			return Out;
		}
		static const TMap<FString, EWRHeroMove> States = { { TEXT("idle"), EWRHeroMove::Idle }, { TEXT("moving"), EWRHeroMove::Moving },
			{ TEXT("air"), EWRHeroMove::Air }, { TEXT("land"), EWRHeroMove::Land }, { TEXT("swim"), EWRHeroMove::Swim } };
		static const TMap<FString, int32> Gaits = { { TEXT("walk"), 0 }, { TEXT("run"), 1 }, { TEXT("sprint"), 2 } };
		static const TMap<FString, int32> Stances = { { TEXT("melee"), 0 }, { TEXT("ranged"), 1 }, { TEXT("bow_aim"), 2 }, { TEXT("rifle_aim"), 3 }, { TEXT("block"), 4 } };
		for (const TSharedPtr<FJsonValue>& Value : *List)
		{
			const TSharedPtr<FJsonObject> Obj = Value->AsObject();
			FString State, Gait, Stance;
			if (!Obj.IsValid() || !Obj->TryGetStringField(TEXT("state"), State) || !States.Contains(State))
			{
				continue;
			}
			FWRHeroLocoRow& Row = Out.AddDefaulted_GetRef();
			Row.State = States[State];
			Row.Gait = Obj->TryGetStringField(TEXT("gait"), Gait) && Gaits.Contains(Gait) ? Gaits[Gait] : -1;
			Row.Stance = Obj->TryGetStringField(TEXT("stance"), Stance) && Stances.Contains(Stance) ? Stances[Stance] : -1;
			const TArray<TSharedPtr<FJsonValue>>* Dbs = nullptr;
			if (Obj->TryGetArrayField(TEXT("dbs"), Dbs))
			{
				for (const TSharedPtr<FJsonValue>& Db : *Dbs)
				{
					const FString Path = MMDir + Db->AsString();
					if (const UPoseSearchDatabase* Database = LoadObject<UPoseSearchDatabase>(nullptr, *FString::Printf(TEXT("%s.%s"), *Path, *FPaths::GetBaseFilename(Path))))
					{
						Row.Databases.Add(Database);
					}
					else
					{
						UE_LOG(LogWildreach, Warning, TEXT("Player art: motion matching database %s not found"), *Path);
					}
				}
			}
		}
		return Out;
	};
	Anim->SetLocomotion(Rows(TEXT("locomotion")), Rows(TEXT("fallback")));
	Anim->SetFemale(BodyStyle == TEXT("f"));
	Anim->SetBuild(HeroLook.Build);
	Anim->SetupProportions(Idle);
}

float AWRCharacter::PlayBodyAnim(FName Key, bool bLoop, float PlayRate, float Duration)
{
	FBodyAnimSet* Set = BodyAnims.Find(Key);
	UWRHeroAnimInstance* Anim = BodyAnimInstance();
	if (!Set || Set->Clips.Num() == 0 || !Anim)
	{
		return 0.f;
	}
	UAnimSequenceBase* Clip = Set->Clips[Set->Next % Set->Clips.Num()];
	Set->Next++;
	const float Length = Clip->GetPlayLength();
	if (Duration > 0.f)
	{
		PlayRate = FMath::Clamp(Length / Duration, 0.5f, 3.f);
	}
	PlayRate = PlayRate > KINDA_SMALL_NUMBER ? PlayRate : 1.f;
	const bool bHold = Key == TEXT("death");  // stay down
	Anim->PlayOneShot(Clip, FullBodyKeys.Contains(Key) ? EWRAnimLayer::Full : EWRAnimLayer::Upper, PlayRate, 0.f, 0.f, bHold);
	BodyAnim = Key;
	return Length / PlayRate;
}

void AWRCharacter::TickBodyAnim()
{
	UWRHeroAnimInstance* Anim = BodyAnimInstance();
	if (!Body->IsVisible() || BodyAnims.Num() == 0 || !Anim)
	{
		return;
	}
	const UCharacterMovementComponent* Move = GetCharacterMovement();
	const double Now = GetWorld()->GetTimeSeconds();
	const float Dt = GetWorld()->GetDeltaSeconds();
	const FVector Velocity = GetVelocity();
	const float Speed = Velocity.Size2D();
	const bool bDead = HasTag(WRTags::State_Dead);
	const bool bBusy = Now < BodyOneShotUntil;
	const FName Group = IsRangedOut() ? RangedAnimGroup() : NAME_None;
	const bool bBlocking = !IsRangedOut() && HasTag(WRTags::State_Blocking);

	// The layers (UWRAnimInstance): loops over the upper body, swimming over all of it, turn in place, slopes.
	FWRAnimInput& In = Anim->Input;
	In.Speed = bDead ? 0.f : Speed;
	In.ActorYaw = GetActorRotation().Yaw;
	In.Angle = Speed > 1.f ? FRotator::NormalizeAxis(Velocity.Rotation().Yaw - In.ActorYaw) : 0.f;
	In.bGrounded = Move->IsMovingOnGround();
	In.Set = TEXT("hero");
	In.UpperLoop = nullptr;
	In.FullLoop = nullptr;
	In.bFullLoopHold = false;
	In.FullLoopStart = 0.f;
	In.ExtraTwist = BodyAimTurn;
	if (!bDead)
	{
		if (Move->IsSwimming())
		{
			In.FullLoop = BodyClip(Speed > 40.f ? FName(TEXT("swim")) : FName(TEXT("tread")));
		}
		if (bAiming && Group == TEXT("rifle"))
		{
			In.UpperLoop = BodyClip(TEXT("rifle_aim"));  // shouldered crossbow / blowgun over the walking legs
		}
		else if (Group == TEXT("bow") && IsBowRaised())
		{
			In.UpperLoop = BodyClip(TEXT("bow_aim"));
		}
		else if (IsRangedOut() && Group == TEXT("bow"))
		{
			In.UpperLoop = BodyClip(TEXT("ranged_idle"));  // the bow held ready at the side
		}
		else if (bBlocking)
		{
			In.UpperLoop = BodyClip(TEXT("block"));  // shield up, legs walking, strafing or backing off
		}
		else if (WRForestHazards::Shielding(this))
		{
			// Pushing through thornbrake: forearms up in front of the face, legs still wading on (cooks/biome-forest.md 2.8).
			In.UpperLoop = BodyClip(TEXT("block"));
		}
	}
	In.bTurnInPlace = !bDead && !bBusy && In.bGrounded && !In.FullLoop;

	// Motion matching's input: where the body goes and where the stick says it's about to.
	FWRHeroAnimInput& H = Anim->HeroInput;
	const bool bOwnMove = IsLocallyControlled() || HasAuthority();
	H.Velocity = bDead ? FVector::ZeroVector : Velocity;
	if (bOwnMove)
	{
		H.Acceleration = Move->GetCurrentAcceleration();
	}
	else
	{
		const float Max = Move->GetMaxAcceleration();
		const float Angle = ReplicatedAccel.Angle / 255.f * 2.f * PI;
		const float Size = ReplicatedAccel.Magnitude / 255.f * Max;
		H.Acceleration = FVector(FMath::Cos(Angle) * Size, FMath::Sin(Angle) * Size, ReplicatedAccel.Z / 127.f * Max);
	}
	if (bDead)
	{
		H.Acceleration = FVector::ZeroVector;
	}
	H.MaxSpeed = Move->GetMaxSpeed();
	H.MaxAcceleration = Move->GetMaxAcceleration();
	H.BrakingDeceleration = Move->GetMaxBrakingDeceleration();
	H.TurnRate = Move->RotationRate.Yaw;
	H.bOrientToMovement = Move->bOrientRotationToMovement && !bUseControllerRotationYaw;
	H.DesiredYaw = IsLocallyControlled() && Controller ? float(Controller->GetControlRotation().Yaw) : float(GetActorRotation().Yaw);
	H.bLocal = IsLocallyControlled();
	if (bOwnMove)
	{
		const float Sprint = WRTune(TEXT("player.sprintSpeed"), 750.f);
		H.Gait = H.MaxSpeed >= Sprint - 1.f ? EWRHeroGait::Sprint : H.MaxSpeed <= WRTune(TEXT("anim.mm.walkBelow"), 320.f) ? EWRHeroGait::Walk : EWRHeroGait::Run;
		H.Stance = IsRangedOut() ? (bAiming || IsBowRaised() ? (Group == TEXT("rifle") ? EWRHeroStance::RifleAim : EWRHeroStance::BowAim) : EWRHeroStance::Ranged)
			: bBlocking ? EWRHeroStance::Block : EWRHeroStance::Melee;
		const AWRPlayerController* PC = Cast<AWRPlayerController>(Controller);
		H.bLockedOn = PC && PC->GetLockTarget() != nullptr;
	}
	else
	{
		H.Gait = EWRHeroGait(FMath::Min(ReplicatedAccel.Bits & 0x3, 2));
		H.Stance = EWRHeroStance(FMath::Min((ReplicatedAccel.Bits >> 2) & 0x7, 4));
		H.bLockedOn = (ReplicatedAccel.Bits & 0x20) != 0;
		// Another machine's copy doesn't run the owner's sprint or aim speed: its top speed comes from the gait.
		H.MaxSpeed = H.Gait == EWRHeroGait::Sprint ? WRTune(TEXT("player.sprintSpeed"), 750.f) : FMath::Max(H.MaxSpeed, Speed);
	}
	H.Move = Move->IsSwimming() ? EWRHeroMove::Swim : Move->IsFalling() ? EWRHeroMove::Air
		: (Speed < 10.f && H.Acceleration.SizeSquared2D() < 1.f) ? EWRHeroMove::Idle : EWRHeroMove::Moving;
	if (bDead)
	{
		H.Move = EWRHeroMove::Idle;
	}
	// The spine takes the aim's pitch in first person and while aiming (the arms and the weapon point where you look).
	AimPitchBlend = FMath::FInterpTo(AimPitchBlend, !bDead && (bFirstPerson || IsAimingRanged()) ? 1.f : 0.f, Dt, 8.f);
	H.AimPitch = FRotator::NormalizeAxis(GetBaseAimRotation().Pitch);
	H.AimPitchAlpha = AimPitchBlend;

	// Swimming (WRWater): one float height for the capsule, but the stroke lies along the surface (the body rides higher
	// on the capsule) while treading water stands in it (head and shoulders out: a little lower).
	const float LiftGoal = !bDead && Move->IsSwimming() ? WRTune(Speed > 40.f ? TEXT("water.swimLift") : TEXT("water.treadLift"), Speed > 40.f ? 60.f : -5.f) : 0.f;
	if (!FMath::IsNearlyEqual(SwimLift, LiftGoal, 0.05f))
	{
		SwimLift = FMath::FInterpTo(SwimLift, LiftGoal, Dt, 4.f);
	}
	// Riding (cooks/cookpass-taming.md 3.6, 3.7). Seated: the seat pose's weight, the thighs opened round this mount's
	// back, the lean from its pace, and the body following the saddle bone's rise and fall (its gait's bob: the bone's
	// height less its slow average). Getting on or off: the body starts where it stood (or sat) and is eased over an arc
	// onto the seat (or down beside it), never snapped; the attachment itself is the server's, already done.
	AWRCreature* SeatMount = Cast<AWRCreature>(GetAttachParentActor());
	const bool bSeated = !bDead && SeatMount && SeatMount->GetRider() == this;
	SeatBlend = FMath::FInterpConstantTo(SeatBlend, bSeated ? 1.f : 0.f, Dt, 1.f / FMath::Max(0.05f, WRTune(TEXT("tame.mountEase.onSeconds"), 0.45f)));
	H.Seat = SeatBlend;
	// On a siege ladder (cookpass-building 3.5): the climbing pose eases in, its hands keeping time with the rungs (one
	// cycle per two rungs of height climbed); every machine sees it from the replicated movement mode.
	{
		const UWRCharacterMovementComponent* WRMove = Cast<UWRCharacterMovementComponent>(GetCharacterMovement());
		const bool bClimbing = !bDead && WRMove && WRMove->IsOnLadder();
		ClimbBlend = FMath::FInterpConstantTo(ClimbBlend, bClimbing ? 1.f : 0.f, Dt, 1.f / FMath::Max(0.05f, WRTune(TEXT("anim.climb.easeSeconds"), 0.25f)));
		H.Climb = ClimbBlend;
		H.ClimbPhase = float(GetActorLocation().Z) / FMath::Max(1.f, 2.f * WRTune(TEXT("anim.climb.rungCm"), 30.f)) * 2.f * PI;
	}
	// On a siege engine's post (cookpass-building 3.5): leaning on the ram's handle, turning the winch or windlass with
	// the crank's real angle, or on the ballista's grips.
	{
		const AWRSiegeEngine* Engine = bDead ? nullptr : FWRSiege::CrewingOf(this);
		CrewBlend = FMath::FInterpConstantTo(CrewBlend, Engine ? 1.f : 0.f, Dt, 1.f / FMath::Max(0.05f, WRTune(TEXT("anim.crew.easeSeconds"), 0.35f)));
		H.Crew = CrewBlend;
		if (Engine)
		{
			const int32 Post = Engine->PostOf(this);
			H.CrewKind = Engine->PostPose(Post);
			H.CrewPhase = H.CrewKind == 1 ? Engine->CrankAngle() : 0.f;
			LastCrewKind = H.CrewKind;
		}
		else
		{
			H.CrewKind = LastCrewKind;
		}
	}
	FillConsumeInput(H);
	FillViewHands(H);
	FillWorkInput(H);
	if (bSeated)
	{
		const FWRCreatureDef* MountDef = SeatMount->GetDef();
		const float BackCm = MountDef ? MountDef->Back * MountDef->Radius : 40.f;
		H.SeatSpread = FMath::Clamp(WRTune(TEXT("tame.seat.spreadMin"), 16.f) + WRTune(TEXT("tame.seat.spreadPerCm"), 0.22f) * BackCm, WRTune(TEXT("tame.seat.spreadMin"), 16.f), WRTune(TEXT("tame.seat.spreadMax"), 34.f));
		H.SeatLean = FMath::Clamp(float(SeatMount->GetVelocity().Size2D()) / FMath::Max(1.f, WRTune(TEXT("tame.seat.gallopSpeed"), 1100.f)), 0.f, 1.f);
		FVector Bone;
		if (SeatMount->SaddleBoneLocation(Bone))
		{
			const float Z = float(Bone.Z - SeatMount->GetActorLocation().Z);
			if (!bSeatBoneInit) { SeatBoneAvg = Z; bSeatBoneInit = true; }
			SeatBoneAvg = FMath::FInterpTo(SeatBoneAvg, Z, Dt, WRTune(TEXT("tame.seat.bobFollow"), 2.f));
			const float Max = WRTune(TEXT("tame.seat.bobMax"), 25.f);
			SeatBob = FMath::FInterpTo(SeatBob, FMath::Clamp(Z - SeatBoneAvg, -Max, Max), Dt, 20.f);
		}
	}
	else
	{
		bSeatBoneInit = false;
		SeatBob = FMath::FInterpTo(SeatBob, 0.f, Dt, 8.f);
	}
	// Getting on or off: the attachment and the move to the seat (or to the ground) can reach this machine a frame apart,
	// so any jump of the body within half a second of it attaching to or leaving a creature is eased out from where it was
	// (a jump across the world is a teleport, not a mount).
	const double SeatNow = GetWorld()->GetTimeSeconds();
	// (Taking or leaving a siege engine's post eases the same way: WRSiege attaches the body to the engine.)
	AActor* EaseMount = SeatMount ? static_cast<AActor*>(SeatMount) : static_cast<AActor*>(FWRSiege::CrewingOf(this));
	AActor* NowParent = EaseMount;
	if (NowParent != SeatParent.Get())
	{
		SeatChangedAt = SeatNow;
		SeatEaseSeconds = FMath::Max(0.05f, WRTune(NowParent ? TEXT("tame.mountEase.onSeconds") : TEXT("tame.mountEase.offSeconds"), NowParent ? 0.45f : 0.35f));
		SeatParent = NowParent;
	}
	// The jump: on the same mount both frames, how far it moved on its back (its gallop isn't a jump); otherwise in the world.
	FVector Jump = bSeatHasLast ? SeatLastAt - GetActorLocation() : FVector::ZeroVector;
	if (EaseMount && SeatLastParent.Get() == EaseMount)
	{
		const FTransform Mt = EaseMount->GetActorTransform();
		Jump = Mt.TransformVectorNoScale(SeatLastRel - Mt.InverseTransformPositionNoScale(GetActorLocation()));
	}
	if (SeatNow - SeatChangedAt < 0.5 && Jump.Size() > 30.f && Jump.Size() < 1500.f)
	{
		SeatEaseFrom = SeatEaseWorld + Jump;
		SeatEaseT = 0.f;
	}
	if (bSeated != bWasSeated)
	{
		WRSound::PlayAt(this, bSeated ? TEXT("mount.on") : TEXT("mount.off"), GetActorLocation());
		bWasSeated = bSeated;
	}
	FVector EaseWorld = FVector::ZeroVector;
	if (SeatEaseT < 1.f)
	{
		SeatEaseT = FMath::Min(1.f, SeatEaseT + Dt / SeatEaseSeconds);
		const float Smooth = SeatEaseT * SeatEaseT * (3.f - 2.f * SeatEaseT);
		EaseWorld = SeatEaseFrom * (1.f - Smooth) + FVector(0.f, 0.f, WRTune(TEXT("tame.mountEase.arc"), 30.f) * FMath::Sin(SeatEaseT * PI));
	}
	SeatEaseWorld = EaseWorld;
	SeatLastAt = GetActorLocation();
	SeatLastParent = EaseMount;
	SeatLastRel = EaseMount ? EaseMount->GetActorTransform().InverseTransformPositionNoScale(GetActorLocation()) : FVector::ZeroVector;
	bSeatHasLast = true;
	const FVector EaseLocal = GetActorTransform().InverseTransformVectorNoScale(EaseWorld);
	// Sunk into quicksand, dropped into a brine pit, buried by a slide (WRDesertHazards: eased on every machine).
	const float DesertSink = WRDesertHz::SinkDepth(this);
	const bool bOffset = !FMath::IsNearlyZero(SwimLift, 0.05f) || !EaseLocal.IsNearlyZero(0.05f) || !FMath::IsNearlyZero(SeatBob, 0.05f) || DesertSink > 0.05f;
	if (bOffset || bBodyOffset)
	{
		Body->SetRelativeLocation(FVector(EaseLocal.X, EaseLocal.Y, BodyBaseZ + SwimLift + EaseLocal.Z + SeatBob - DesertSink));
		bBodyOffset = bOffset;
	}
	// Standing on a slope: where the ground is under each foot, against the capsule's bottom (the instance sinks the
	// hips to the lower one and bends the other leg up to its own).
	const FVector Bottom = GetActorLocation() - FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	for (int32 Side = 0; Side < 2; ++Side)
	{
		float Want = 0.f;
		const FName Foot = Anim->FootBone(Side);
		if (!Foot.IsNone() && !bDead && In.bGrounded && !In.FullLoop && Speed < 30.f && Body->WasRecentlyRendered(0.2f))
		{
			const FVector At = Body->GetSocketLocation(Foot);
			const float Reach = WRTune(TEXT("anim.footMaxRaise"), 45.f);
			FHitResult Ground;
			FCollisionQueryParams Query(SCENE_QUERY_STAT(WRFootPlant), false, this);
			FCollisionObjectQueryParams Floors(ECC_WorldStatic);
			Floors.AddObjectTypesToQuery(ECC_WorldDynamic);
			if (GetWorld()->LineTraceSingleByObjectType(Ground, FVector(At.X, At.Y, Bottom.Z + Reach), FVector(At.X, At.Y, Bottom.Z - Reach), Floors, Query))
			{
				Want = FMath::Clamp(float(Ground.ImpactPoint.Z - Bottom.Z), -Reach, Reach);
			}
		}
		In.FootLift[Side] = FMath::FInterpTo(In.FootLift[Side], Want, Dt, 12.f);
	}
	if (bDead || bBusy)
	{
		return;  // a one-shot is on: nothing new starts until it's done (the gameplay's timing)
	}
	BodyAnim = NAME_None;
	if (HasTag(WRTags::State_Dodging))
	{
		BodyOneShotUntil = Now + PlayBodyAnim(TEXT("dodge"), false, 1.f, WRTune(TEXT("player.dodgeVisualSeconds"), 0.7f));
		return;
	}
	if (!QueuedOneShot.IsNone())
	{
		// The second half of a shot: nock the next arrow / reload the crossbow.
		const FName Key = QueuedOneShot;
		QueuedOneShot = NAME_None;
		if (BodyAnims.Contains(Key) && !Move->IsFalling() && !Move->IsSwimming())
		{
			BodyOneShotUntil = Now + PlayBodyAnim(Key, false, 1.f, QueuedOneShotSeconds);
		}
	}
}

void AWRCharacter::OnSwingVisual(EWRSwingKind Kind, float Duration)
{
	if (!Body->IsVisible())
	{
		return;
	}
	FName Key = Kind == EWRSwingKind::Cast ? FName(TEXT("cast"))
		: (Kind == EWRSwingKind::Heavy || Kind == EWRSwingKind::WeaponArt) ? FName(TEXT("heavy")) : FName(TEXT("light"));
	// A plain swing at a resource node right in front gathers instead: an overhead chop for wood, stone and ore, a crouch
	// for plants. Purely visual (the swing's own hit does the harvesting), so every machine decides from what it sees.
	// With an enemy in front the swing is a fight swing, never a chop: the blow is judged on the clip you see
	// (cookpass-combat 3.5: the server cuts with the light / heavy clip's blade path).
	bool bFoeAhead = false;
	for (TActorIterator<AWRCharacterBase> It(GetWorld()); It && (Kind == EWRSwingKind::Light || Kind == EWRSwingKind::Heavy); ++It)
	{
		const FVector To = It->GetActorLocation() - GetActorLocation();
		if (*It != this && It->IsAlive() && IsHostileTo(*It) && To.Size2D() < 400.f && FVector::DotProduct(To.GetSafeNormal2D(), GetActorForwardVector()) > 0.5f)
		{
			bFoeAhead = true;
			break;
		}
	}
	if ((Kind == EWRSwingKind::Light || Kind == EWRSwingKind::Heavy) && !bFoeAhead)
	{
		const FVector Here = GetActorLocation(), Forward = GetActorForwardVector();
		bool bGathering = false;
		for (TActorIterator<AWRResourceNode> It(GetWorld()); It; ++It)
		{
			const FVector To = It->GetActorLocation() - Here;
			if (!It->IsDepleted() && To.Size2D() < 280.f && FVector::DotProduct(To.GetSafeNormal2D(), Forward) > 0.5f)
			{
				const FString Item = It->ItemId.ToString();
				const bool bHard = Item == TEXT("wood") || Item == TEXT("stone") || Item.EndsWith(TEXT("_ore")) || Item.StartsWith(TEXT("sulfur"));
				Key = bHard ? FName(TEXT("chop")) : FName(TEXT("gather"));
				bGathering = true;
				break;
			}
		}
		// A kill's body on the ground (WRCarcass.cpp): an overhead chop butchers it.
		for (TActorIterator<AWRCreature> It(GetWorld()); It && !bGathering; ++It)
		{
			const FVector To = It->GetActorLocation() - Here;
			if (It->IsHarvestableBody() && To.Size2D() < 200.f + It->GetSimpleCollisionRadius() && FVector::DotProduct(To.GetSafeNormal2D(), Forward) > 0.5f)
			{
				Key = TEXT("chop");
				bGathering = true;
			}
		}
		// The island's trees and rocks (chop) and shrubs (gather) are instanced decoration, not actors.
		const AWRDressing* Dressing = bGathering ? nullptr : UWRDressingSubsystem::FindDressing(GetWorld());
		FVector Ground;
		if (Dressing && Dressing->FindNearest(Here + Forward * 150.f, TEXT("shrub"), 150.f, Ground))
		{
			Key = TEXT("gather");
		}
		else if (Dressing && Dressing->FindNearest(Here + Forward * 150.f, FString(), 200.f, Ground))
		{
			Key = TEXT("chop");
		}
	}
	if (Key == TEXT("gather"))
	{
		// Bare hands at a bush: the hand goes to it and plucks. With a blade or a tool in hand it's cut: the swing itself.
		if (MeleeItem.IsNone())
		{
			StartReach(false);
			BodyOneShotUntil = GetWorld()->GetTimeSeconds() + ReachSeconds * 0.8f;
			return;
		}
		Key = Kind == EWRSwingKind::Heavy ? FName(TEXT("heavy")) : FName(TEXT("light"));
	}
	StartViewSwing(Key, Duration);
	BodyAnim = NAME_None;  // restart even if the same set just played
	// A swing with a move row is warped to it (COMBAT-AND-LESSONS L2, cooks/build-combat-core.md 3.2): the chain's clip
	// (variant), its coil fitted to the wind-up (never faster than clipWarp.maxCoilRate: a longer lead-in starts later),
	// its strike (the clip's measured trace frames, Data/anim_windows.json) on the active window, the follow-through at
	// full speed. So what you see hit is when it hits, on every machine.
	UWRHeroAnimInstance* Anim = BodyAnimInstance();
	FBodyAnimSet* Set = BodyAnims.Find(Key);
	if ((Key == TEXT("light") || Key == TEXT("heavy")) && SwingWindupShown > 0.f && Anim && Set && Set->Clips.Num() > 0)
	{
		UAnimSequenceBase* Clip = Set->Clips[SwingVariantShown % Set->Clips.Num()];
		const float Length = Clip->GetPlayLength();
		float S = 0.4f, E = 0.55f;
		FWRAnimWindows::Find(Clip->GetFName(), TEXT("trace"), S, E);
		const float T0 = S * Length, T1 = FMath::Max(E * Length, T0 + 0.02f);
		const FWRTuning& T = FWRTuning::Get();
		const float Windup = SwingWindupShown, Active = FMath::Max(0.05f, SwingActiveShown);
		float RateA = T0 / Windup, Start = 0.f, Delay = 0.f;
		const float MaxCoil = T.Num(TEXT("combat.clipWarp.maxCoilRate"), 2.2f), MinRate = T.Num(TEXT("combat.clipWarp.minRate"), 0.6f);
		if (RateA > MaxCoil)
		{
			Start = T0 - Windup * MaxCoil;
			RateA = MaxCoil;
		}
		else if (RateA < MinRate)
		{
			RateA = MinRate;
			Delay = FMath::Max(0.f, Windup - T0 / RateA);
		}
		const float RateB = FMath::Clamp((T1 - T0) / Active, T.Num(TEXT("combat.clipWarp.activeMin"), 0.8f), T.Num(TEXT("combat.clipWarp.activeMax"), 2.f));
		Anim->PlayOneShotWarped(Clip, FullBodyKeys.Contains(Key) ? EWRAnimLayer::Full : EWRAnimLayer::Upper, Start, RateA, T0, RateB, T1, 1.f, Delay);
		BodyAnim = Key;
		BodyOneShotUntil = GetWorld()->GetTimeSeconds() + Windup + Active + FMath::Max(0.f, SwingRecoveryShown);
		return;
	}
	PlayBodyAnim(Key, false, 1.f, Duration);
	BodyOneShotUntil = GetWorld()->GetTimeSeconds() + Duration;
}

void AWRCharacter::MulticastBodyOneShot_Implementation(FName Key)
{
	// A light clanking off a wall (cookpass-combat 3.2) cuts the swing still playing: the hit clip, the hand jarred back,
	// and the owner's pad knocks.
	if (Key == TEXT("recoil"))
	{
		const float Seconds = WRTune(TEXT("combat.recoil.seconds"), 0.35f);
		if (IsLocallyControlled())
		{
			WRInput::RumbleLight(GetWorld(), WRTune(TEXT("combat.recoil.rumble"), 0.5f), 0.12f);
		}
		if (GetNetMode() != NM_DedicatedServer && Body->IsVisible())
		{
			BodyAnim = NAME_None;
			PlayBodyAnim(TEXT("hit"), false, 1.f, Seconds);
			BodyOneShotUntil = GetWorld()->GetTimeSeconds() + Seconds;
		}
		return;
	}
	if (GetNetMode() == NM_DedicatedServer || !Body->IsVisible() || GetWorld()->GetTimeSeconds() < BodyOneShotUntil)
	{
		return;
	}
	if (Key == TEXT("gather") || Key == TEXT("pickup"))
	{
		StartReach(Key == TEXT("pickup"));
		BodyOneShotUntil = GetWorld()->GetTimeSeconds() + ReachSeconds * 0.8f;
		return;
	}
	BodyAnim = NAME_None;
	// A drink plays its own clip when the hero has one (player_art drink); until then the hand-to-mouth of the cast clip,
	// held for the drink's committed time (potions.drinkSeconds).
	const bool bDrink = Key == TEXT("drink");
	const FName Use = bDrink && !BodyAnims.Contains(Key) ? FName(TEXT("cast")) : Key;
	BodyOneShotUntil = GetWorld()->GetTimeSeconds() + PlayBodyAnim(Use, false, 1.f, bDrink ? WRTune(TEXT("potions.drinkSeconds"), 0.9f) : WRTune(TEXT("player.pickupVisualSeconds"), 1.2f));
}

void AWRCharacter::OnHitVisual(EWRHitResult Result)
{
	// A blow that broke your poise plays the reaction for its impact (flinch, stagger, heavy stagger: the lock the server
	// set); one that didn't is a shudder (the hit-stop's shake) and the swing goes on (COMBAT-AND-LESSONS 1.5, combat.md 2.5).
	const int32 Reaction = WRFx::ReactionOf(HitFlagsShown);
	if (!Body->IsVisible() || (Result != EWRHitResult::Hit && Result != EWRHitResult::GuardBroken) || (Reaction == 0 && Result != EWRHitResult::GuardBroken))
	{
		return;
	}
	const float Lock = Result == EWRHitResult::GuardBroken ? WRTune(TEXT("defense.guardBreakStaggerSeconds"), 1.2f)
		: FWRTuning::Get().Num(FString::Printf(TEXT("poise.reactions.%d"), Reaction), 0.55f);
	BodyAnim = NAME_None;
	// The three impact clips by weight: a flinch, a stagger, a heavy stagger.
	if (FBodyAnimSet* Set = BodyAnims.Find(TEXT("hit")); Set && Set->Clips.Num() > 0)
	{
		Set->Next = FMath::Clamp(Reaction - 1, 0, Set->Clips.Num() - 1);
	}
	BodyOneShotUntil = GetWorld()->GetTimeSeconds() + PlayBodyAnim(TEXT("hit"), false, 1.f, Lock);
}

void AWRCharacter::OnDeathVisual()
{
	if (Body->IsVisible())
	{
		BodyAnim = NAME_None;
		PlayBodyAnim(TEXT("death"), false);
		BodyOneShotUntil = 1.0e12;  // stay down
	}
}

void AWRCharacter::ToggleView()
{
	SetFirstPerson(!bFirstPerson);
}

// ---------------------------------------------------------------- input

void AWRCharacter::PressAbilityInput(EWRAbilityInput Input)
{
	// On a siege engine's post the attack works the engine; no swings or casts from there (WRSiege).
	if (FWRSiege::CrewInput(this, int32(Input), true))
	{
		return;
	}
	// In a swamp creature's jaws or mouth (the Murkjaw's death roll, the Bogstalker's gulp): every press fights the hold
	// (-0.15 s each, WRSwampCreatures); nothing else can start in there.
	if (WRSwampGrip::IsHeld(this) || WRForestGrip::IsHeld(this) || FWRGraveBoss::IsHeld(this) || FWRSkyBoss::IsHeld(this) || FWROceanAI::HolderOf(this) || FWRDesertAI::HolderOf(this) || WRDesertHz::IsHeld(this))
	{
		ServerMashFrozen();
		return;
	}
	// In build mode the attack buttons place / rotate / cancel instead.
	if (AWRPlayerController* PC = Cast<AWRPlayerController>(Controller); PC && PC->IsPlacing())
	{
		// On a pad (ui-controls 2.1): RT places, LB / RB turn the piece (held: they keep turning); B puts it away.
		if (WRInput::UsingPad() && !PC->IsDemolishing())
		{
			if (Input == EWRAbilityInput::Heavy) PC->ConfirmPlacement();
			else if (Input == EWRAbilityInput::Light) PC->PadTurn(1);
			else if (Input == EWRAbilityInput::Block) PC->PadTurn(-1);
			return;
		}
		if (WRInput::UsingPad() && Input == EWRAbilityInput::Heavy) { PC->ConfirmPlacement(); return; }   // demolish: RT takes it down
		if (Input == EWRAbilityInput::Light) PC->ConfirmPlacement();
		else if (Input == EWRAbilityInput::Heavy) PC->RotatePlacement();
		else if (Input == EWRAbilityInput::Block) PC->CancelPlacement();
		return;
	}
	// The hotbar's food, drink or potion in the hand: the attack held down has it (UseHeld); no swings with it. The guard
	// and the abilities still work, with the weapon back for as long as they last.
	if (!HeldItem.IsNone() && !IsRangedOut() && (Input == EWRAbilityInput::Light || Input == EWRAbilityInput::Heavy))
	{
		if (Input == EWRAbilityInput::Light) UseHeld(true);
		return;
	}
	// A fishing rod in hand: the attack casts, strikes and reels (WRFishing), Block lets the line go; no swings.
	if (IsHoldingRod() && !IsRangedOut() && (Input == EWRAbilityInput::Light || Input == EWRAbilityInput::Heavy || Input == EWRAbilityInput::Block))
	{
		if (Input == EWRAbilityInput::Light)
		{
			FishChargeLocal = AWRBobber::FindFor(this) ? -1.0 : GetWorld()->GetTimeSeconds();
			ServerFishInput(true);
		}
		else if (Input == EWRAbilityInput::Block)
		{
			ServerFishCancel();
		}
		return;
	}
	// Ranged weapon out: right mouse aims, left mouse fires (heavy has nothing to do).
	if (IsRangedOut() && (Input == EWRAbilityInput::Block || Input == EWRAbilityInput::Light || Input == EWRAbilityInput::Heavy))
	{
		if (Input == EWRAbilityInput::Block) SetAiming(true);
		else if (Input == EWRAbilityInput::Light && IsBowOut()) StartDraw();   // (let go: LooseDraw)
		else if (Input == EWRAbilityInput::Light) FireRanged();
		else if (IsDrawing()) CancelDraw();   // the heavy attack lets a drawn bow down
		return;
	}
	if (!AbilitySystem)
	{
		return;
	}
	if (HasTag(WRTags::Status_Frozen))
	{
		ServerMashFrozen();
		return;
	}
	// Light on an opening is the critical (riposte / backstab).
	if (Input == EWRAbilityInput::Light && TryCritical())
	{
		BufferedInput = EWRAbilityInput::None;
		return;
	}
	// Committed to a swing, a roll, a block stun or a parry's recovery: the press waits in the buffer.
	if (!CanStartNow(Input))
	{
		BufferedInput = Input;
		BufferedAt = GetWorld()->GetTimeSeconds();
		return;
	}
	BufferedInput = EWRAbilityInput::None;
	FireAbilityInput(Input);
}

bool AWRCharacter::CanStartNow(EWRAbilityInput Input) const
{
	using namespace WRCombatRules;
	switch (Input)
	{
	case EWRAbilityInput::Light:
	case EWRAbilityInput::Heavy:
		return Allows(this, EAct::Attack) && !(HasTag(WRTags::State_Attacking) && !IsSwinging());
	case EWRAbilityInput::Dodge:
		return Allows(this, EAct::Dodge);
	case EWRAbilityInput::Block:
		return Allows(this, EAct::Guard);
	default:
		// Quick slots (weapon arts, spells): once the swing or cast in progress is over.
		return Allows(this, EAct::Attack) && !HasTag(WRTags::State_Attacking);
	}
}

void AWRCharacter::FireAbilityInput(EWRAbilityInput Input)
{
	if (!AbilitySystem)
	{
		return;
	}
	// A light or heavy into the swing in progress: the same ability starts again (its retrigger ends the swing it's in),
	// which an input press on an active ability wouldn't do.
	if (Input == EWRAbilityInput::Light || Input == EWRAbilityInput::Heavy)
	{
		for (FGameplayAbilitySpec& Spec : AbilitySystem->GetActivatableAbilities())
		{
			if (Spec.InputID == static_cast<int32>(Input) && Spec.IsActive())
			{
				AbilitySystem->TryActivateAbility(Spec.Handle);
				return;
			}
		}
	}
	AbilitySystem->AbilityLocalInputPressed(static_cast<int32>(Input));
}

void AWRCharacter::TickInputBuffer()
{
	if (BufferedInput == EWRAbilityInput::None)
	{
		// A guard still held after something cut it (a stagger cancels every ability; a roll drops the guard) goes back
		// up as soon as it can, as a guard held through a swing does. It used to stay down until the button was pressed
		// again, so a survivor holding block through a flinch took the next bite in full.
		const double Now = GetWorld()->GetTimeSeconds();
		if (!AbilitySystem || !HeldInputs.Contains(EWRAbilityInput::Block) || Now < GuardRetryAt || !IsAlive() || IsRangedOut() || IsHoldingRod()
			|| HasTag(WRTags::State_Blocking) || HasTag(WRTags::State_Mounted) || HasTag(WRTags::Status_Frozen))
		{
			return;
		}
		const AWRPlayerController* PC = Cast<AWRPlayerController>(Controller);
		if (PC && PC->IsPlacing())
		{
			return;
		}
		for (const FGameplayAbilitySpec& Spec : AbilitySystem->GetActivatableAbilities())
		{
			if (Spec.InputID == static_cast<int32>(EWRAbilityInput::Block) && Spec.IsActive())
			{
				return;  // up already, or between a swing's strike and its end (it comes back by itself)
			}
		}
		GuardRetryAt = Now + 0.25;
		BufferedInput = EWRAbilityInput::Block;
		BufferedAt = Now;
	}
	const FWRTuning& T = FWRTuning::Get();
	const double Age = GetWorld()->GetTimeSeconds() - BufferedAt;
	// A roll pressed mid-swing waits for the swing's cancel window (up to dodgeBufferMax: DS3's rule); the rest bufferSeconds.
	const float Life = BufferedInput == EWRAbilityInput::Dodge && IsSwinging() ? T.Num(TEXT("combat.dodgeBufferMax"), 0.6f) : T.Num(TEXT("combat.bufferSeconds"), 0.33f);
	// A guard held through a swing waits for as long as it's held: it goes up the moment the swing allows (a guard
	// pressed early still blocks, COMBAT-AND-LESSONS L4); let go first, it's forgotten.
	const bool bHeldGuard = BufferedInput == EWRAbilityInput::Block && HeldInputs.Contains(EWRAbilityInput::Block);
	if ((Age > Life && !bHeldGuard) || !IsAlive())
	{
		BufferedInput = EWRAbilityInput::None;
		return;
	}
	if (BufferedInput == EWRAbilityInput::Block && !bHeldGuard)
	{
		BufferedInput = EWRAbilityInput::None;
		return;
	}
	if (BufferedInput == EWRAbilityInput::Light && TryCritical())
	{
		BufferedInput = EWRAbilityInput::None;
		return;
	}
	if (CanStartNow(BufferedInput))
	{
		const EWRAbilityInput Input = BufferedInput;
		BufferedInput = EWRAbilityInput::None;
		FireAbilityInput(Input);
	}
}

bool AWRCharacter::TryCritical()
{
	UWRGA_Critical::EKind Kind = UWRGA_Critical::EKind::None;
	if (!AbilitySystem || IsRangedOut() || !WRCombatRules::Allows(this, WRCombatRules::EAct::Critical)
		|| !UWRGA_Critical::FindTarget(this, Kind, false))
	{
		return false;
	}
	return AbilitySystem->TryActivateAbilityByClass(UWRGA_Critical::StaticClass());
}

namespace WRCritPromptDetail
{
	const TCHAR* Section = TEXT("Wildreach.Prompts");

	TSet<FString>& Seen()
	{
		static TSet<FString> Kinds;
		static bool bLoaded = false;
		if (!bLoaded)
		{
			bLoaded = true;
			FString Saved;
			if (GConfig && GConfig->GetString(Section, TEXT("CritSeen"), Saved, GGameUserSettingsIni))
			{
				TArray<FString> Parts;
				Saved.ParseIntoArray(Parts, TEXT(","));
				Kinds.Append(Parts);
			}
		}
		return Kinds;
	}

	FString KindOf(const AWRCharacterBase* Who)
	{
		const AWRCreature* Creature = Cast<AWRCreature>(Who);
		return Creature && Creature->GetDef() ? Creature->GetDef()->Id.ToString() : FString(TEXT("survivor"));
	}
}

const AWRCharacterBase* AWRCharacter::CritPromptTarget() const
{
	UWRGA_Critical::EKind Kind = UWRGA_Critical::EKind::None;
	const AWRCharacterBase* Target = IsLocallyControlled() && !IsRangedOut() ? UWRGA_Critical::FindTarget(this, Kind, false) : nullptr;
	return Target && !WRCritPromptDetail::Seen().Contains(WRCritPromptDetail::KindOf(Target)) ? Target : nullptr;
}

void AWRCharacter::NoteCritPromptSeen(const AWRCharacterBase* Target)
{
	TSet<FString>& Seen = WRCritPromptDetail::Seen();
	const FString Kind = WRCritPromptDetail::KindOf(Target);
	if (Target && !Seen.Contains(Kind) && GConfig)
	{
		Seen.Add(Kind);
		GConfig->SetString(WRCritPromptDetail::Section, TEXT("CritSeen"), *FString::Join(Seen.Array(), TEXT(",")), GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

bool AWRCharacter::CanJumpInternal_Implementation() const
{
	if (!Super::CanJumpInternal_Implementation())
	{
		return false;
	}
	// Held by roots (Status.Rooted: Entangled, a bola): no jump.
	if (HasTag(WRTags::Status_Rooted))
	{
		return false;
	}
	// Committed to a roll or a swing's strike: no jump (the swing's cancel window frees it, as for a roll).
	if (HasTag(WRTags::State_Dodging) || HasTag(WRTags::State_BlockStun) || HasTag(WRTags::State_ParryRecovery) || HasTag(WRTags::State_BeingCrit)
		|| (IsSwinging() && GetWorld()->GetTimeSeconds() < Swing.CancelAt))
	{
		return false;
	}
	// A jump costs stamina (COMBAT-AND-LESSONS 1.6); with none left it doesn't happen, and the bar says why.
	const UWRAttributeSet* A = GetAttributes();
	if (A && A->GetStamina() <= 0.f)
	{
		if (IsLocallyControlled())
		{
			const_cast<AWRCharacter*>(this)->StaminaRefusedAt = GetWorld()->GetTimeSeconds();
		}
		return false;
	}
	return true;
}

void AWRCharacter::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();
	if (HasAuthority() && AbilitySystem && GetAttributes())
	{
		AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetStaminaAttribute(), GetAttributes()->GetStamina() - WRTune(TEXT("stamina.jump"), 8.f));
		Status->NotifyStaminaUsed();
		// Legs and lower body clear of the ground: blows flagged low (ground waves, tail sweeps, stomps) pass under.
		// The Coil heart talisman: the legs stay safe a little longer (jumpIframes s).
		Status->ApplyStatus(WRTags::State_JumpLegsInvuln, WRTune(TEXT("defense.jumpLegInvuln"), 0.8f) + FMath::Max(0.f, UWRInventoryComponent::GearStatFor(this, TEXT("jumpIframes"))));
	}
}

void AWRCharacter::TickGuardEdge()
{
	const bool bOn = bShieldShown && ShieldMesh->IsVisible() && HasTag(WRTags::State_Blocking) && IsAlive();
	if (bOn == bGuardEdgeOn)
	{
		return;
	}
	bGuardEdgeOn = bOn;
	if (!bOn)
	{
		ShieldMesh->SetOverlayMaterial(nullptr);
		return;
	}
	if (!GuardEdgeMaterial)
	{
		if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FX/M_WindupGlow.M_WindupGlow")))
		{
			GuardEdgeMaterial = UMaterialInstanceDynamic::Create(Base, this);
		}
	}
	if (GuardEdgeMaterial)
	{
		// The faint gold rim (sRGB in tuning fx.guardEdge): gold means block and parry, nothing else wears it.
		const FWRTuning& T = FWRTuning::Get();
		const FColor Gold(uint8(T.Num(TEXT("fx.guardEdge.r"), 214.f)), uint8(T.Num(TEXT("fx.guardEdge.g"), 170.f)), uint8(T.Num(TEXT("fx.guardEdge.b"), 70.f)));
		GuardEdgeMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(Gold));
		GuardEdgeMaterial->SetScalarParameterValue(TEXT("Glow"), T.Num(TEXT("fx.guardEdge.glow"), 1.2f));
		GuardEdgeMaterial->SetScalarParameterValue(TEXT("Opacity"), T.Num(TEXT("fx.guardEdge.opacity"), 0.22f));
		GuardEdgeMaterial->SetScalarParameterValue(TEXT("Wash"), T.Num(TEXT("fx.guardEdge.wash"), 0.f));
		ShieldMesh->SetOverlayMaterial(GuardEdgeMaterial);
	}
}

void AWRCharacter::BotInput(EWRAbilityInput Input, bool bDown)
{
	if (bDown)
	{
		HeldInputs.Add(Input);
		PressAbilityInput(Input);
		return;
	}
	HeldInputs.Remove(Input);
	ReleaseAbilityInput(Input);
}

void AWRCharacter::ReleaseAbilityInput(EWRAbilityInput Input)
{
	// (first: let go of at a siege post, the bread would go on being eaten)
	if (Input == EWRAbilityInput::Light && bHeldLocal)
	{
		UseHeld(false);
		return;
	}
	if (FWRSiege::CrewInput(this, int32(Input), false))
	{
		return;
	}
	if (Input == EWRAbilityInput::Light && (bDrawWanted || IsDrawing()) && IsLocallyControlled())
	{
		LooseDraw();
		return;
	}
	if (Input == EWRAbilityInput::Light && (IsHoldingRod() || FishChargeLocal >= 0.0))
	{
		FishChargeLocal = -1.0;
		ServerFishInput(false);
		return;
	}
	if (AWRPlayerController* PC = Cast<AWRPlayerController>(Controller); PC && PC->IsPlacing())
	{
		if (Input == EWRAbilityInput::Heavy) PC->RotatePlacementEnd();
		if (Input == EWRAbilityInput::Light) PC->PadTurnEnd(1);
		if (Input == EWRAbilityInput::Block) PC->PadTurnEnd(-1);
	}
	if (Input == EWRAbilityInput::Block && bAiming)
	{
		SetAiming(false);
		return;
	}
	if (AbilitySystem)
	{
		AbilitySystem->AbilityLocalInputReleased(static_cast<int32>(Input));
	}
}

void AWRCharacter::BuildInput()
{
	if (MappingContext)
	{
		return;
	}

	auto MakeAction = [this](EInputActionValueType ValueType)
	{
		UInputAction* Action = NewObject<UInputAction>(this);
		Action->ValueType = ValueType;
		return Action;
	};

	MoveAction = MakeAction(EInputActionValueType::Axis2D);
	LookAction = MakeAction(EInputActionValueType::Axis2D);
	PadLookAction = MakeAction(EInputActionValueType::Axis2D);
	JumpAction = MakeAction(EInputActionValueType::Boolean);
	DiveAction = MakeAction(EInputActionValueType::Boolean);
	SprintAction = MakeAction(EInputActionValueType::Boolean);
	ToggleViewAction = MakeAction(EInputActionValueType::Boolean);

	SwapWeaponAction = NewObject<UInputAction>(this);
	AmmoNextAction = NewObject<UInputAction>(this);
	AmmoPrevAction = NewObject<UInputAction>(this);
	// The path abilities (quick slots 1-8) are cast through the ability wheels or their own keys (FWRPlayerUI);
	// the number keys belong to the item hotbar.
	for (const EWRAbilityInput Input : { EWRAbilityInput::Light, EWRAbilityInput::Heavy, EWRAbilityInput::Block, EWRAbilityInput::Dodge })
	{
		AbilityActions.Add(Input, MakeAction(EInputActionValueType::Boolean));
	}
	MapKeys();
}

void AWRCharacter::MapKeys()
{
	// Keys from FWRKeyBindings (rebindable in Settings); rebuilt when they change.
	if (!MappingContext)
	{
		MappingContext = NewObject<UInputMappingContext>(this);
	}
	MappingContext->UnmapAll();
	const auto Map = [this](UInputAction* Action, FName Id) -> FEnhancedActionKeyMapping*
	{
		const FKey Key = FWRKeyBindings::Get().Key(Id);
		return Key.IsValid() ? &MappingContext->MapKey(Action, Key) : nullptr;
	};
	// Forward/back/left/right -> Axis2D (X = right, Y = forward).
	if (FEnhancedActionKeyMapping* M = Map(MoveAction, TEXT("Forward"))) M->Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(this));
	if (FEnhancedActionKeyMapping* M = Map(MoveAction, TEXT("Back"))) { M->Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(this)); M->Modifiers.Add(NewObject<UInputModifierNegate>(this)); }
	if (FEnhancedActionKeyMapping* M = Map(MoveAction, TEXT("Left"))) M->Modifiers.Add(NewObject<UInputModifierNegate>(this));
	Map(MoveAction, TEXT("Right"));
	MappingContext->MapKey(LookAction, EKeys::Mouse2D);
	Map(JumpAction, TEXT("Jump"));
	Map(DiveAction, TEXT("Dive"));
	Map(SprintAction, TEXT("Sprint"));
	Map(ToggleViewAction, TEXT("View"));
	Map(SwapWeaponAction, TEXT("SwapRanged"));
	Map(AmmoNextAction, TEXT("HotbarNext"));
	Map(AmmoPrevAction, TEXT("HotbarPrev"));
	const TPair<EWRAbilityInput, const TCHAR*> AbilityKeys[] = {
		{ EWRAbilityInput::Light, TEXT("Light") }, { EWRAbilityInput::Heavy, TEXT("Heavy") },
		{ EWRAbilityInput::Block, TEXT("Block") }, { EWRAbilityInput::Dodge, TEXT("Dodge") },
	};
	for (const TPair<EWRAbilityInput, const TCHAR*>& Pair : AbilityKeys)
	{
		if (const TObjectPtr<UInputAction>* Action = AbilityActions.Find(Pair.Key)) Map(*Action, Pair.Value);
	}
	// The pad (Data/gamepad.json): the same actions, one verb per button. The move stick gets a radial dead zone.
	const FWRPadLayout& Pad = FWRPadLayout::Get();
	const auto MapPad = [this, &Pad](UInputAction* Action, const TCHAR* Verb) -> FEnhancedActionKeyMapping*
	{
		const FKey Key = Pad.Key(FName(Verb));
		return Action && Key.IsValid() ? &MappingContext->MapKey(Action, Key) : nullptr;
	};
	if (FEnhancedActionKeyMapping* M = MapPad(MoveAction, TEXT("Move")))
	{
		UInputModifierDeadZone* Dead = NewObject<UInputModifierDeadZone>(this);
		Dead->Type = EDeadZoneType::Radial;
		Dead->LowerThreshold = WRTune(TEXT("look.moveDeadZone"), 0.2f);
		M->Modifiers.Add(Dead);
	}
	MapPad(PadLookAction, TEXT("Look"));
	MapPad(JumpAction, TEXT("Jump"));
	MapPad(SprintAction, TEXT("Sprint"));
	MapPad(ToggleViewAction, TEXT("View"));
	const TPair<EWRAbilityInput, const TCHAR*> PadAbilityKeys[] = {
		{ EWRAbilityInput::Light, TEXT("Light") }, { EWRAbilityInput::Heavy, TEXT("Heavy") },
		{ EWRAbilityInput::Block, TEXT("Block") }, { EWRAbilityInput::Dodge, TEXT("Dodge") },
	};
	for (const TPair<EWRAbilityInput, const TCHAR*>& Pair : PadAbilityKeys)
	{
		if (const TObjectPtr<UInputAction>* Action = AbilityActions.Find(Pair.Key)) MapPad(*Action, Pair.Value);
	}
	if (const APlayerController* PC = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = PC->GetLocalPlayer() ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()) : nullptr)
		{
			Subsystem->RequestRebuildControlMappings();
		}
	}
}

void AWRCharacter::WheelStep(int32 Dir)
{
	// The mouse wheel: turns what you're placing; ammo while aiming a ranged weapon; otherwise the hotbar.
	if (AWRPlayerController* Placing = Cast<AWRPlayerController>(Controller); Placing && Placing->IsPlacing() && !Placing->IsDemolishing())
	{
		Placing->WheelPlacement(Dir);
		return;
	}
	if (IsAimingRanged())
	{
		CycleAmmo(Dir);
		return;
	}
	if (AWRPlayerController* PC = Cast<AWRPlayerController>(Controller))
	{
		if (FWRPlayerUI* UI = PC->GetUI())
		{
			UI->CycleHotbar(Dir);
			return;
		}
	}
	CycleAmmo(Dir);
}

void AWRCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	BuildInput();
	if (!KeysChangedHandle.IsValid())
	{
		KeysChangedHandle = FWRKeyBindings::Get().OnChanged.AddWeakLambda(this, [this]() { MapKeys(); });
	}

	if (const APlayerController* PC = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->ClearAllMappings();
			Subsystem->AddMappingContext(MappingContext, 0);
		}
	}

	if (UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AWRCharacter::Move);
		Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &AWRCharacter::Look);
		Input->BindAction(PadLookAction, ETriggerEvent::Triggered, this, &AWRCharacter::PadLook);
		Input->BindAction(PadLookAction, ETriggerEvent::Completed, this, &AWRCharacter::PadLook);
		Input->BindAction(JumpAction, ETriggerEvent::Started, this, &AWRCharacter::InputJump);
		Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &AWRCharacter::InputJumpReleased);
		Input->BindAction(DiveAction, ETriggerEvent::Started, this, &AWRCharacter::InputDive);
		Input->BindAction(DiveAction, ETriggerEvent::Completed, this, &AWRCharacter::InputDiveReleased);
		Input->BindAction(SprintAction, ETriggerEvent::Started, this, &AWRCharacter::InputSprint);
		Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &AWRCharacter::InputSprintReleased);
		Input->BindAction(ToggleViewAction, ETriggerEvent::Started, this, &AWRCharacter::InputView);
		Input->BindAction(SwapWeaponAction, ETriggerEvent::Started, this, &AWRCharacter::ToggleWeaponSet);
		Input->BindAction(AmmoNextAction, ETriggerEvent::Started, this, &AWRCharacter::AmmoNext);
		Input->BindAction(AmmoPrevAction, ETriggerEvent::Started, this, &AWRCharacter::AmmoPrev);
		for (const TPair<EWRAbilityInput, TObjectPtr<UInputAction>>& Pair : AbilityActions)
		{
			Input->BindAction(Pair.Value, ETriggerEvent::Started, this, &AWRCharacter::InputPressed, Pair.Key);
			Input->BindAction(Pair.Value, ETriggerEvent::Completed, this, &AWRCharacter::InputReleased, Pair.Key);
		}
	}
}

void AWRCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (!Controller)
	{
		return;
	}
	// On a siege engine's post the stick works the engine (pushes the ram, turns the trebuchet), not the legs (WRSiege).
	if (FWRSiege::CrewingOf(this))
	{
		CrewMove = Axis;
		return;
	}
	const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FRotationMatrix YawMatrix(YawRotation);
	// Under the surface you swim where you look (cooks/biome-ocean.md 2.6): forward carries the camera's pitch (eased off
	// near straight up or down, so the body never flips); strafing stays level.
	const UWRCharacterMovementComponent* Move = Cast<UWRCharacterMovementComponent>(GetCharacterMovement());
	// A tester flying (WRGod): forward goes where the camera looks, up or down; strafing stays level; Jump / Dive rise
	// and sink (TickGodFlight).
	if (WRGod::IsFlying(this) && GetCharacterMovement()->IsFlying())
	{
		AddMovementInput(Controller->GetControlRotation().Vector(), Axis.Y);
		AddMovementInput(YawMatrix.GetUnitAxis(EAxis::Y), Axis.X);
		return;
	}
	if (Move && Move->IsUnderwater())
	{
		const float MaxPitch = WRTune(TEXT("underwater.maxSwimPitch"), 70.f);
		const FRotator Look(FMath::Clamp(FRotator::NormalizeAxis(Controller->GetControlRotation().Pitch), -MaxPitch, MaxPitch), YawRotation.Yaw, 0.f);
		AddMovementInput(Look.Vector(), Axis.Y);
		AddMovementInput(YawMatrix.GetUnitAxis(EAxis::Y), Axis.X);
		return;
	}
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::X), Axis.Y);
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::Y), Axis.X);
}

void AWRCharacter::Look(const FInputActionValue& Value)
{
	WRInput::MouseLook(this, Value.Get<FVector2D>());
}

void AWRCharacter::PadLook(const FInputActionValue& Value)
{
	const FVector2D Stick = Value.Get<FVector2D>();
	AWRPlayerController* PC = Cast<AWRPlayerController>(Controller);
	if (PC && PC->GetLockTarget())
	{
		// Locked on, the camera follows the target: a flick of the right stick moves the lock to the next one that way.
		const float Mag = Stick.Size();
		if (Mag < WRTune(TEXT("look.flickRearm"), 0.3f)) bPadFlickReady = true;
		else if (bPadFlickReady && Mag > WRTune(TEXT("look.flickThreshold"), 0.6f))
		{
			bPadFlickReady = false;
			PC->FlickLock(Stick);
		}
		return;
	}
	bPadFlickReady = true;
	WRInput::PadLook(this, Stick, GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f);
}

void AWRCharacter::InputPressed(EWRAbilityInput Input)
{
	if (!WRInput::AllowPress(Cast<APlayerController>(Controller))) return;
	// God flight (WRGod): the Dodge button (the pad's B) held sinks instead of rolling in the air.
	if (Input == EWRAbilityInput::Dodge && WRGod::IsFlying(this))
	{
		bGodSink = true;
		return;
	}
	// Swimming, the Dodge button waits to see if it's a tap (the kick-dodge) or a hold (dive).
	if (Input == EWRAbilityInput::Dodge && GetCharacterMovement()->IsSwimming())
	{
		DodgeHeldSince = GetWorld()->GetTimeSeconds();
		return;
	}
	// Guard / aim as a toggle (Settings > Look and controller): the press that finds it up lets it go; the verb is
	// decided at the press (a ranged weapon out = aim). The first press is a real press: the parry window opens.
	if (Input == EWRAbilityInput::Block)
	{
		const bool bToggle = FWRKeyBindings::Get().PrefOn(IsRangedOut() ? TEXT("AimToggle") : TEXT("GuardToggle"));
		if (bBlockToggled && HeldInputs.Contains(Input))
		{
			bBlockToggled = false;
			HeldInputs.Remove(Input);
			ReleaseAbilityInput(Input);
			return;
		}
		bBlockToggled = bToggle;
	}
	HeldInputs.Add(Input);
	PressAbilityInput(Input);
}

void AWRCharacter::InputReleased(EWRAbilityInput Input)
{
	if (Input == EWRAbilityInput::Dodge && bGodSink)
	{
		bGodSink = false;
		return;
	}
	if (Input == EWRAbilityInput::Dodge && DodgeHeldSince >= 0.0)
	{
		const bool bTap = GetWorld()->GetTimeSeconds() - DodgeHeldSince < WRTune(TEXT("underwater.dodgeHoldSeconds"), 0.25f);
		DodgeHeldSince = -1.0;
		if (bTap)
		{
			PressAbilityInput(EWRAbilityInput::Dodge);
			ReleaseAbilityInput(EWRAbilityInput::Dodge);
		}
		return;
	}
	// A toggled guard / aim stays up when the button comes back (the next press lets it go).
	if (Input == EWRAbilityInput::Block && bBlockToggled && HeldInputs.Contains(Input)) return;
	// Only a press this body took is let go (one dropped by a menu already was; one the gate stopped never began).
	if (HeldInputs.Remove(Input) == 0) return;
	ReleaseAbilityInput(Input);
}

void AWRCharacter::InputJump()
{
	if (!WRInput::AllowPress(Cast<APlayerController>(Controller))) return;
	// Held in a swamp creature's jaws or mouth: the jump button mashes too.
	// Riding Aeolith's back (the Last Circle): Jump lets go.
	if (WRSwampGrip::IsHeld(this) || WRForestGrip::IsHeld(this) || FWRGraveBoss::IsHeld(this) || FWRSkyBoss::IsHeld(this) || FWRSkyBoss::IsRiding(this) || FWROceanAI::HolderOf(this) || FWRDesertAI::HolderOf(this) || WRDesertHz::IsHeld(this))
	{
		ServerMashFrozen();
		return;
	}
	// God flight (WRGod): Jump held rises.
	if (WRGod::IsFlying(this))
	{
		bGodRise = true;
		return;
	}
	// In the water Jump is Rise (held: surface fast); at the surface it still climbs out where the engine allows.
	if (UWRCharacterMovementComponent* Move = Cast<UWRCharacterMovementComponent>(GetCharacterMovement()); Move && Move->IsSwimming())
	{
		Move->bWantsToRise = true;
	}
	Jump();
}

void AWRCharacter::InputJumpReleased()
{
	bGodRise = false;
	if (UWRCharacterMovementComponent* Move = Cast<UWRCharacterMovementComponent>(GetCharacterMovement())) Move->bWantsToRise = false;
	StopJumping();
}

void AWRCharacter::InputDive()
{
	if (!WRInput::AllowPress(Cast<APlayerController>(Controller))) return;
	bDiveKey = true;
}

void AWRCharacter::InputDiveReleased()
{
	bDiveKey = false;
}

void AWRCharacter::TickDiveInput()
{
	UWRCharacterMovementComponent* Move = Cast<UWRCharacterMovementComponent>(GetCharacterMovement());
	if (!Move) return;
	// God flight (WRGod): Jump held rises, Dive (Ctrl) or the Dodge button held (the pad's B) sinks.
	if (WRGod::IsFlying(this) && Move->IsFlying())
	{
		const float Up = (bGodRise ? 1.f : 0.f) - (bGodSink || bDiveKey ? 1.f : 0.f);
		if (Up != 0.f) AddMovementInput(FVector::UpVector, Up);
		return;
	}
	bGodRise = bGodSink = false;
	const bool bSwimming = Move->IsSwimming();
	// The Dodge button held past dodgeHoldSeconds in the water dives too (the pad's B); a quick tap is the kick-dodge.
	const bool bHeldDodge = DodgeHeldSince >= 0.0 && GetWorld()->GetTimeSeconds() - DodgeHeldSince >= WRTune(TEXT("underwater.dodgeHoldSeconds"), 0.25f);
	Move->bWantsToDive = bSwimming && (bDiveKey || bHeldDodge) && !Move->bWantsToRise;
	if (!bSwimming)
	{
		Move->bWantsToRise = false;
		if (DodgeHeldSince >= 0.0)
		{
			// Climbed out mid-hold: the press was never a dive, so it's the dodge it would have been.
			DodgeHeldSince = -1.0;
			PressAbilityInput(EWRAbilityInput::Dodge);
			ReleaseAbilityInput(EWRAbilityInput::Dodge);
		}
	}
}

void AWRCharacter::InputSprint()
{
	if (!WRInput::AllowPress(Cast<APlayerController>(Controller))) return;
	// Toggle (XAG 107 / cookpass-ui 3.1): a press starts the sprint, the next press (or stopping) ends it.
	if (FWRKeyBindings::Get().PrefOn(TEXT("SprintToggle")))
	{
		if (bSprintToggled)
		{
			StopSprint();
			return;
		}
		StartSprint();
		bSprintToggled = true;
		SprintStillSeconds = 0.f;
		return;
	}
	StartSprint();
}

void AWRCharacter::InputSprintReleased()
{
	if (bSprintToggled) return;   // a toggled sprint ignores the key coming up
	StopSprint();
}

void AWRCharacter::TickSprintToggle(float DeltaSeconds)
{
	if (!bSprintToggled || !IsLocallyControlled()) return;
	const UWRCharacterMovementComponent* Move = Cast<UWRCharacterMovementComponent>(GetCharacterMovement());
	if (!Move || !Move->bWantsToSprint)
	{
		bSprintToggled = false;
		return;
	}
	// Standing still for a moment ends it, as the toggles in other games do: you don't set off sprinting next time.
	SprintStillSeconds = GetVelocity().Size2D() < WRTune(TEXT("ui.toggle.sprintStopSpeed"), 50.f) ? SprintStillSeconds + DeltaSeconds : 0.f;
	if (SprintStillSeconds >= WRTune(TEXT("ui.toggle.sprintStopSeconds"), 0.25f)) StopSprint();
}

void AWRCharacter::InputView()
{
	if (WRInput::AllowPress(Cast<APlayerController>(Controller))) ToggleView();
}

void AWRCharacter::DropHeldInputs()
{
	const TArray<EWRAbilityInput> Held = HeldInputs.Array();
	HeldInputs.Reset();
	bBlockToggled = false;
	BufferedInput = EWRAbilityInput::None;  // a press waiting in the buffer goes with them (COMBAT-AND-LESSONS 1.16)
	DodgeHeldSince = -1.0;
	bDiveKey = false;
	if (UWRCharacterMovementComponent* Move = Cast<UWRCharacterMovementComponent>(GetCharacterMovement())) { Move->bWantsToDive = false; Move->bWantsToRise = false; }
	if (bDrawWanted || IsDrawing()) CancelDraw();   // (a menu opening isn't the finger letting go: no arrow flies)
	for (const EWRAbilityInput Input : Held) ReleaseAbilityInput(Input);
	StopSprint();
	StopJumping();
}

void AWRCharacter::StartSprint()
{
	CastChecked<UWRCharacterMovementComponent>(GetCharacterMovement())->bWantsToSprint = true;
}

void AWRCharacter::StopSprint()
{
	bSprintToggled = false;
	CastChecked<UWRCharacterMovementComponent>(GetCharacterMovement())->bWantsToSprint = false;
}
