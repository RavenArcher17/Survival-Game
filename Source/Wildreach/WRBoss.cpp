#include "WRBoss.h"
#include "WRGod.h"
#include "WRSporePath.h"
#include "WRCrystalBosses.h"
#include "WRFungalBosses.h"
#include "WROceanBosses.h"
#include "WRDesertBosses.h"
#include "WRVoidHazards.h"
#include "WRVoidBosses.h"
#include "WRStormBosses.h"
#include "WRSwampBosses.h"
#include "WRForestBosses.h"   // the Ancient forest's five (FWRForestBoss)
#include "WRGraveBosses.h"    // the Graveyard's five (FWRGraveBoss)
#include "WRSkyBosses.h"
#include "WRRaiding.h"
#include "WRPortals.h"
#include "WRArtifacts.h"
#include "WRWorldSystems.h"
#include "WRDeeds.h"
#include "WRWarHall.h"
#include "Wildreach.h"
#include "WRAttributeSet.h"
#include "WRCharacter.h"
#include "WRCombatLibrary.h"
#include "WRGameplayTags.h"
#include "WRInventory.h"
#include "WRGear.h"
#include "WRSocial.h"
#include "WRPlayerController.h"
#include "WRPlayerState.h"
#include "WRStatusComponent.h"
#include "WRTuning.h"
#include "WRFx.h"
#include "AIController.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "WRNecroPath.h"

/** Boss damage: the file's scale times the world's creature difficulty. */
static float BossDamageScale()
{
	return WRTune(TEXT("bosses.damageScale"), 1.f) * FMath::Max(0.1f, WRTune(TEXT("server.creatureDifficulty"), 1.f));
}

static UStaticMeshComponent* MakeShapeMesh(AActor* Owner, const TCHAR* Name, const TCHAR* MeshPath)
{
	UStaticMeshComponent* Mesh = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
	UStaticMesh* Asset = LoadObject<UStaticMesh>(nullptr, MeshPath);
	if (Asset) Mesh->SetStaticMesh(Asset);
	if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
	{
		Mesh->SetMaterial(0, Mat);
	}
	return Mesh;
}

static void TintMesh(UStaticMeshComponent* Mesh, const FLinearColor& Color)
{
	if (UMaterialInstanceDynamic* MID = Mesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color);
	}
}

// ---------------------------------------------------------------- ground marker

AWRGroundMarker::AWRGroundMarker()
{
	bReplicates = true;
	SetReplicatingMovement(true);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Disc = MakeShapeMesh(this, TEXT("Disc"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Box = MakeShapeMesh(this, TEXT("Box"), TEXT("/Engine/BasicShapes/Cube.Cube"));
	// A glowing, pulsing, see-through telegraph (Tools/fx/make_telegraph_material.py): the lit shape material tinted
	// orange blew out to a flat white or yellow patch in strong sun.
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Telegraph(TEXT("/Game/FX/M_Telegraph.M_Telegraph"));
	for (UStaticMeshComponent* M : { Disc.Get(), Box.Get() })
	{
		M->SetupAttachment(RootComponent);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCastShadow(false);
		if (Telegraph.Succeeded()) M->SetMaterial(0, Telegraph.Object);
	}
}

void AWRGroundMarker::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWRGroundMarker, Size);
	DOREPLIFETIME(AWRGroundMarker, bBox);
	DOREPLIFETIME(AWRGroundMarker, Color);
}

AWRGroundMarker* AWRGroundMarker::Spawn(UWorld* World, const FVector& Location, const FRotator& Rotation, const FVector2D& InSize, bool bInBox, const FLinearColor& InColor, float Seconds)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWRGroundMarker* M = World->SpawnActor<AWRGroundMarker>(AWRGroundMarker::StaticClass(), Location, FRotator(0.f, Rotation.Yaw, 0.f), Params);
	if (M)
	{
		M->Size = InSize;
		M->bBox = bInBox;
		M->Color = InColor;
		M->OnRep_Shape();
		if (Seconds > 0.f) M->SetLifeSpan(FMath::Max(0.1f, Seconds));  // 0 = permanent
	}
	return M;
}

void AWRGroundMarker::OnRep_Shape()
{
	Disc->SetVisibility(!bBox);
	Box->SetVisibility(bBox);
	// Engine shapes are 100 units across; markers are 4 cm tall and sit just above the ground.
	Disc->SetRelativeScale3D(FVector(Size.X / 50.f, Size.X / 50.f, 0.04f));
	Box->SetRelativeScale3D(FVector(Size.X / 100.f, Size.Y / 50.f, 0.04f));
	Box->SetRelativeLocation(FVector(Size.X * 0.5f, 0.f, 0.f));
	TintMesh(bBox ? Box : Disc, Color);
}

// ---------------------------------------------------------------- hazard

AWRHazard::AWRHazard()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.25f;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

AWRHazard* AWRHazard::Spawn(UWorld* World, AActor* InSource, const FVector& Location, float InRadius, float Seconds, float Dps, FName InKind, bool bMarker)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWRHazard* H = World->SpawnActor<AWRHazard>(AWRHazard::StaticClass(), Location, FRotator::ZeroRotator, Params);
	// A burning pool or wall on the Withered Forest's litter sets it alight (WRVoidHazards).
	if (H && InKind != TEXT("frost") && InKind != TEXT("ice") && InKind != TEXT("flood")) AWRVoidState::FireAt(World, Location);
	if (!H)
	{
		return nullptr;
	}
	H->Source = InSource;
	H->Radius = InRadius;
	H->DamagePerSecond = Dps;
	H->Kind = InKind;
	if (Seconds > 0.f) H->SetLifeSpan(Seconds);  // 0 = permanent (cave hazards)
	if (bMarker)
	{
		const FLinearColor Color = InKind == TEXT("ice") || InKind == TEXT("frost") ? FLinearColor(0.7f, 0.9f, 1.f) : InKind == TEXT("gas") ? FLinearColor(0.7f, 0.75f, 0.1f) : FLinearColor(1.f, 0.3f, 0.02f);
		H->Marker = AWRGroundMarker::Spawn(World, Location + FVector(0.f, 0.f, 3.f), FRotator::ZeroRotator, FVector2D(InRadius, InRadius), false, Color, Seconds);
	}
	return H;
}

void AWRHazard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority())
	{
		return;
	}
	const AWRCharacterBase* SourceChar = Cast<AWRCharacterBase>(Source.Get());
	// Burning the wood it touches (path raiding: "fire burns wooden walls"), once a second at its damage per second.
	if (bBurnsPieces && !Raider.IsEmpty())
	{
		PieceClock += DeltaSeconds;
		if (PieceClock >= 1.f)
		{
			FWRRaiding::SplashPieces(GetWorld(), GetActorLocation(), Radius, DamagePerSecond * PieceClock, EWRRaidSource::Fire, this, Raider, PathId);
			PieceClock = 0.f;
		}
	}
	for (TActorIterator<AWRCharacterBase> It(GetWorld()); It; ++It)
	{
		AWRCharacterBase* Who = *It;
		if (!Who->IsAlive() || Who == SourceChar || (SourceChar && !SourceChar->IsHostileTo(Who)) || Who->GetAttachParentActor())
		{
			continue;
		}
		const FVector Feet = Who->GetActorLocation() - FVector(0.f, 0.f, Who->GetSimpleCollisionHalfHeight());
		if (FVector::Dist2D(Feet, GetActorLocation()) > Radius || Feet.Z - GetActorLocation().Z > UpReach || GetActorLocation().Z - Feet.Z > 600.f)
		{
			continue;
		}
		if (Across < 0.99f && FMath::Abs(GetActorTransform().InverseTransformPositionNoScale(Feet).Y) > Radius * Across * FMath::Sqrt(FMath::Max(0.0, 1.0 - FMath::Square(GetActorTransform().InverseTransformPositionNoScale(Feet).X / Radius))))
		{
			continue;
		}
		// Standing on something? Anvils keep you out of the flood; any jump clears a crack for a moment.
		FHitResult Ground;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(WRHazard), false, Who);
		const bool bGrounded = GetWorld()->LineTraceSingleByChannel(Ground, Feet + FVector(0, 0, 20), Feet - FVector(0, 0, 80), ECC_WorldStatic, Query);
		if (!bGrounded || Ground.GetActor()->IsA<AWRBossProp>())
		{
			continue;
		}
		if (Kind == TEXT("ice"))
		{
			Who->Status->ApplyStatus(WRTags::Status_Slowed, 0.6f);
			continue;
		}
		const bool bFrost = Kind == TEXT("frost");
		if (bFrost)
		{
			Who->Status->ApplyStatus(WRTags::Status_Slowed, 0.6f);
		}
		FWRHit Hit;
		Hit.Instigator = Source.Get();
		Hit.Damage = DamagePerSecond * DeltaSeconds * BossDamageScale();
		Hit.Element = bFrost ? WRTags::Element_Frost : WRTags::Element_Fire;
		(bFrost ? Hit.FrostBuildup : Hit.BurnBuildup) = (bFrost ? 30.f : 20.f) * DeltaSeconds;
		Hit.bDamageOverTime = true;
		Hit.Origin = GetActorLocation();
		UWRCombatLibrary::ApplyHit(Who, Hit);
	}
}

// ---------------------------------------------------------------- props

AWRBossProp::AWRBossProp()
{
	bReplicates = true;
	Mesh = MakeShapeMesh(this, TEXT("Mesh"), TEXT("/Engine/BasicShapes/Cube.Cube"));
	RootComponent = Mesh;
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
	// (Its look is set in BeginPlay / OnRep_Kind, not here: loaded in a constructor at startup, M_BuildStone was held for
	// the editor's whole run and the material scripts could no longer rebuild it.)
}

void AWRBossProp::BeginPlay()
{
	Super::BeginPlay();
	OnRep_Kind();   // every machine: the default anvil's look too (its Kind never replicates a change)
}

void AWRBossProp::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWRBossProp, Kind);
}

void AWRBossProp::Setup(FName InKind)
{
	Kind = InKind;
	OnRep_Kind();
}

void AWRBossProp::OnRep_Kind()
{
	if (Kind == TEXT("basalt"))
	{
		// A basalt column of the ash plains (Cinderhorn's loop): one of the rock set stood upright 1.2 m across and
		// 3 m tall, rooted 60 cm into the ash, in the island's rock; it blocks a charge (and breaks after two).
		if (UStaticMesh* Rock = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/SimpleRocks/3D_Assets/Meshes/Rocks/SM_SimpleRock_07A.SM_SimpleRock_07A")))
		{
			Mesh->SetStaticMesh(Rock);
			const FBox B = Rock->GetBoundingBox();
			const FVector Size = B.GetSize();
			const float Wide = WRTune(TEXT("bosses.basaltWidth"), 120.f), Tall = WRTune(TEXT("bosses.basaltHeight"), 320.f);
			const FVector Scale(Wide / FMath::Max(1.f, Size.X), Wide / FMath::Max(1.f, Size.Y), Tall / FMath::Max(1.f, Size.Z));
			Mesh->SetRelativeScale3D(Scale);
			if (UMaterialInterface* RockMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Rock.M_Rock"))) Mesh->SetMaterial(0, RockMat);
		}
		Radius = WRTune(TEXT("bosses.basaltWidth"), 120.f) * 0.5f;
		return;
	}
	if (Kind == TEXT("pillar"))
	{
		if (UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")))
		{
			Mesh->SetStaticMesh(Cyl);
		}
		Radius = WRTune(TEXT("bosses.pillarRadius"), 120.f);
		Mesh->SetRelativeScale3D(FVector(Radius / 50.f, Radius / 50.f, 8.f));
		// The island's ice (the frozen-ground material); the old pale tint on the shape material read as plain white.
		if (UMaterialInterface* Ice = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Ice.M_Ice"))) Mesh->SetMaterial(0, Ice);
		else TintMesh(Mesh, FLinearColor(0.65f, 0.85f, 1.f));
		// Drawn as a serac (11-22: the cylinder alone read as a blue tube): a generated ice tower (/Game/Art/Gen) about
		// the pillar's width and 8.6 m tall, each turned its own way; the cylinder stays, hidden, as what blocks.
		static const FName LookName(TEXT("SeracLook"));
		const uint32 Seed = GetTypeHash(FIntVector(GetActorLocation() / 50.f));
		UStaticMesh* Serac = LoadObject<UStaticMesh>(nullptr, (Seed & 1) ? TEXT("/Game/Art/Gen/SM_Serac_B.SM_Serac_B") : TEXT("/Game/Art/Gen/SM_Serac_A.SM_Serac_A"));
		if (Serac && !FindObjectFast<UStaticMeshComponent>(this, LookName))
		{
			UStaticMeshComponent* Look = NewObject<UStaticMeshComponent>(this, LookName);
			Look->SetupAttachment(Mesh);
			Look->SetUsingAbsoluteScale(true);
			Look->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Look->SetStaticMesh(Serac);
			const float W = Radius * 2.3f / 260.f;
			Look->SetRelativeLocation(FVector(0.f, 0.f, -50.f));   // the cylinder's foot (its scale is the parent's)
			Look->SetRelativeRotation(FRotator(0.f, float(Seed % 360u), 0.f));
			Look->SetWorldScale3D(FVector(W, W, 860.f / FMath::Max(1.f, Serac->GetBoundingBox().GetSize().Z)));
			if (UMaterialInterface* IceBlock = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_IceBlock.M_IceBlock"))) Look->SetMaterial(0, IceBlock);
			Look->RegisterComponent();
			Mesh->SetVisibility(false);
		}
	}
	else
	{
		// Anvil: a raised stone block to stand on when the floor floods (coursed building stone).
		Radius = WRTune(TEXT("bosses.anvilHalfSize"), 160.f);
		Mesh->SetRelativeScale3D(FVector(Radius / 50.f, Radius / 50.f, 1.5f));
		if (UMaterialInterface* Stone = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Building/M_BuildStone.M_BuildStone"))) Mesh->SetMaterial(0, Stone);
		else TintMesh(Mesh, FLinearColor(0.18f, 0.16f, 0.15f));
	}
}

void AWRBossProp::Shatter()
{
	UE_LOG(LogWildreach, Log, TEXT("BOSS prop %s (%s) shattered"), *GetName(), *Kind.ToString());
	Destroy();
}

// ---------------------------------------------------------------- boss

AWRBoss::AWRBoss(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	AIControllerClass = AAIController::StaticClass();
	GetCharacterMovement()->RotationRate = FRotator(0.f, 180.f, 0.f);
}

void AWRBoss::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWRBoss, Phase);
	DOREPLIFETIME(AWRBoss, bEngaged);
	DOREPLIFETIME(AWRBoss, bAirborne);
	DOREPLIFETIME(AWRBoss, Participants);
	DOREPLIFETIME(AWRBoss, ShellFraction);
}

float AWRBoss::Tune(const TCHAR* Key, float Fallback) const
{
	return FWRTuning::Get().Num(FString::Printf(TEXT("bosses.%s.%s"), *CreatureId.ToString(), Key), Fallback);
}

FGameplayTag AWRBoss::BossElement() const
{
	const FWRCreatureDef* Def = GetDef();
	return Def && Def->Element == TEXT("frost") ? WRTags::Element_Frost : WRTags::Element_Fire;
}

FWRBossAttack AWRBoss::MakeAttack(FName AttackId, EWRBossShape Shape, float Range, float Size, float Windup, float Damage, float Cooldown) const
{
	const FString P = FString::Printf(TEXT("bosses.%s.%s."), *CreatureId.ToString(), *AttackId.ToString());
	const FWRTuning& T = FWRTuning::Get();
	FWRBossAttack A;
	A.Id = AttackId;
	A.Shape = Shape;
	A.Range = T.Num(P + TEXT("range"), Range);
	A.Size = T.Num(P + TEXT("size"), Size);
	A.Windup = T.Num(P + TEXT("windup"), Windup);
	A.Damage = T.Num(P + TEXT("damage"), Damage);
	A.Cooldown = T.Num(P + TEXT("cooldown"), Cooldown);
	A.Poise = T.Num(P + TEXT("poise"), Damage * 0.8f);
	A.bMelee = Shape == EWRBossShape::Cone || Shape == EWRBossShape::Line || Shape == EWRBossShape::SelfCircle;
	A.bParryable = T.Num(P + TEXT("parryable"), 0.f) > 0.f;
	A.bLow = T.Num(P + TEXT("low"), 0.f) > 0.f;
	A.bGrab = T.Num(P + TEXT("grab"), 0.f) > 0.f;
	A.bUnblockable = T.Num(P + TEXT("unblockable"), 0.f) > 0.f;
	A.Impact = uint8(FMath::Clamp(FMath::RoundToInt(T.Num(P + TEXT("impact"), 3.f)), 1, 5));
	return A;
}

void AWRBoss::BuildAttacks()
{
	using S = EWRBossShape;
	Attacks.Reset();
	const auto Add = [this](FWRBossAttack A) -> FWRBossAttack& { return Attacks.Add_GetRef(A); };
	const FName Id = CreatureId;
	// The rows in Data/attacks.json (windup, hold, active, punish, combos, bands, tells: cooks/build-combat-full.md
	// 2.16); the built-in moves below are what a boss without rows still has.
	if (const TArray<FWRAttackRow>* Rows = FWRAttackRows::Get().Boss(Id))
	{
		for (const FWRAttackRow& Row : *Rows)
		{
			Add(MakeFromRow(Row));
		}
		return;
	}
	if (Id == TEXT("vulkarn"))
	{
		Add(MakeAttack(TEXT("hammer_combo"), S::Cone, 480.f, 55.f, 0.6f, 40.f, 5.f)).Repeats = 3;
		Add(MakeAttack(TEXT("overhead_slam"), S::TargetCircle, 900.f, 280.f, 1.2f, 70.f, 8.f));
		Add(MakeAttack(TEXT("tongs_grab"), S::Line, 750.f, 120.f, 0.9f, 45.f, 10.f));
		Add(MakeAttack(TEXT("anvil_slam"), S::SelfCircle, 2500.f, 450.f, 1.6f, 50.f, 20.f));
		FWRBossAttack& Breath = Add(MakeAttack(TEXT("bellows_breath"), S::Cone, 1000.f, 35.f, 1.0f, 35.f, 9.f));
		Breath.MinPhase = 2; Breath.Buildup = 50.f; Breath.bMelee = false;
		Add(MakeAttack(TEXT("slag_throw"), S::TargetCircle, 1800.f, 220.f, 1.1f, 45.f, 6.f)).MinPhase = 2;
	}
	else if (Id == TEXT("skaldrith"))
	{
		FWRBossAttack& Breath = Add(MakeAttack(TEXT("frost_breath"), S::Cone, 1200.f, 28.f, 1.0f, 40.f, 8.f));
		Breath.Buildup = 45.f; Breath.bMelee = false;
		Add(MakeAttack(TEXT("claw"), S::Cone, 420.f, 60.f, 0.55f, 38.f, 4.f)).Repeats = 2;
		Add(MakeAttack(TEXT("tail_sweep"), S::SelfCircle, 650.f, 650.f, 0.9f, 45.f, 9.f));
		Add(MakeAttack(TEXT("lunge_bite"), S::Line, 900.f, 160.f, 0.8f, 60.f, 8.f));
		FWRBossAttack& Dive = Add(MakeAttack(TEXT("dive"), S::TargetCircle, 3000.f, 350.f, 1.2f, 70.f, 6.f));
		Dive.MinPhase = 2; Dive.Height = 1;
		FWRBossAttack& AirBreath = Add(MakeAttack(TEXT("air_breath"), S::TargetCircle, 3000.f, 450.f, 1.0f, 30.f, 7.f));
		AirBreath.MinPhase = 2; AirBreath.Height = 1; AirBreath.Buildup = 40.f;
		FWRBossAttack& Spikes = Add(MakeAttack(TEXT("ice_spikes"), S::TargetCircle, 3000.f, 200.f, 1.0f, 50.f, 5.f));
		Spikes.MinPhase = 2; Spikes.Height = 2; Spikes.Repeats = 3; Spikes.RepeatGap = 0.4f;
	}
	else if (Id == TEXT("obsidian_warden"))
	{
		Add(MakeAttack(TEXT("ground_pound"), S::SelfCircle, 450.f, 450.f, 1.0f, 45.f, 6.f));
		Add(MakeAttack(TEXT("charge"), S::Line, 1000.f, 150.f, 1.0f, 50.f, 9.f));
		Add(MakeAttack(TEXT("fist"), S::Cone, 380.f, 50.f, 0.7f, 35.f, 3.f));
	}
	else if (Id == TEXT("ignessa"))
	{
		FWRBossAttack& Bolt = Add(MakeAttack(TEXT("fire_bolt"), S::TargetCircle, 2200.f, 180.f, 0.9f, 25.f, 2.5f));
		Bolt.Height = 1; Bolt.Buildup = 30.f;
		Add(MakeAttack(TEXT("swipe"), S::Cone, 400.f, 60.f, 0.6f, 30.f, 3.f));
	}
	else if (Id == TEXT("grimjaw"))
	{
		Add(MakeAttack(TEXT("club"), S::Cone, 450.f, 55.f, 0.8f, 50.f, 5.f)).Repeats = 2;
		Add(MakeAttack(TEXT("boulder"), S::TargetCircle, 1600.f, 260.f, 1.3f, 55.f, 7.f));
		Add(MakeAttack(TEXT("stomp"), S::SelfCircle, 400.f, 400.f, 0.9f, 35.f, 8.f));
	}
	else if (Id == TEXT("pale_hunter"))
	{
		Add(MakeAttack(TEXT("pounce"), S::Line, 800.f, 140.f, 0.7f, 45.f, 6.f));
		Add(MakeAttack(TEXT("claw"), S::Cone, 380.f, 55.f, 0.5f, 32.f, 3.f));
	}
	else
	{
		Add(MakeAttack(TEXT("smash"), S::Cone, 400.f, 50.f, 0.8f, 40.f, 4.f));
	}
}

void AWRBoss::BeginPlay()
{
	Super::BeginPlay();
	const FWRCreatureDef* Def = GetDef();
	bMajor = Def && Def->Role.Contains(TEXT("major"));
	bChampion = Def && Def->Role.Contains(TEXT("champion"));
	if (!HasAuthority())
	{
		return;
	}
	SoloHealth = Tune(TEXT("health"), WRTune(bMajor ? TEXT("enemies.majorBossSolo.health") : TEXT("enemies.miniBossSolo.health"), bMajor ? 12000.f : 3000.f))
		* FMath::Max(0.1f, WRTune(TEXT("server.creatureDifficulty"), 1.f));
	ArenaRadius = Tune(TEXT("arenaRadius"), bMajor ? 3000.f : 2200.f);
	// It chases and counts fighters well past its floor: 22-30 m held it on a leash it kept snapping back from.
	ChaseRadius = FMath::Max(ArenaRadius, Tune(TEXT("chaseRadius"), WRTune(bMajor ? TEXT("bosses.chaseRadiusMajor") : TEXT("bosses.chaseRadiusMini"), bMajor ? 9000.f : 6500.f)));
	InitVitals(SoloHealth, 100.f, Tune(TEXT("poise"), bMajor ? 400.f : 200.f));
	BuildAttacks();
	if (CreatureId == TEXT("obsidian_warden"))
	{
		MaxShell = ShellHealth = SoloHealth * Tune(TEXT("shellFraction"), 0.4f);
		ShellFraction = 1.f;
	}
	SpawnArena();
	if (CreatureId == TEXT("ignessa"))
	{
		SetAirborne(true);
	}
	FWRStormBoss::Begin(this);
	FWRSwampBoss::Begin(this);   // the Swamp: Mother Maw, the Hex-Warden, the Bloat, Vharra
	FWRVoidBoss::Begin(this);    // the Wasteland: the four stations, the Echo, Vorhollow
	FWRGraveBoss::Begin(this);
	FWRSkyBoss::Begin(this);     // the Sky: Kyrra's loop, the Sentinel kneeling, Gulper afloat, Aeolith round the Flue   // the Graveyard: the Bell-Ringer, the Crypt Mother, the Ossuary Lord, the Gravedigger, Nhal
	FWRCrystalBoss::Begin(this);
	FWROceanBoss::Begin(this);    // the Ocean: Old Barnacle, the Siren Eel, the Reef Tyrant, Thalassor
	FWRDesertBoss::Begin(this);   // the Desert: Ssarrok, the Mirage Matriarch, the Glass Empress, Ahrumet
	FWRFungalBoss::Begin(this);    // the Fungal caverns: the Sporemother, the Rot King, the Weaver, Mycelorn   // the Crystal caves: the Twins, the Echo Warden, the Geode Tyrant, Lyrathis   // the Graveyard: the Bell-Ringer, the Crypt Mother, the Ossuary Lord, the Gravedigger, Nhal
	FWRForestBoss::Begin(this);  // the Ancient forest: Old Gnarl, the Bramblequeen, the Grey Matron, the Hornwarden, Sylvaroth
	UE_LOG(LogWildreach, Log, TEXT("BOSS %s ready (%s, %.0f hp solo)"), *GetDisplayLabel(), bMajor ? TEXT("major") : TEXT("mini"), SoloHealth);
}

void AWRBoss::EndPlay(const EEndPlayReason::Type Reason)
{
	for (const TWeakObjectPtr<AWRBossProp>& P : Props) if (P.IsValid()) P->Destroy();
	for (const TWeakObjectPtr<AWRCreature>& W : Wisps) if (W.IsValid()) W->Destroy();
	FWRStormBoss::EndPlay(this);
	FWRSwampBoss::EndPlay(this);
	FWRVoidBoss::EndPlay(this);
	FWRForestBoss::EndPlay(this);
	FWRGraveBoss::EndPlay(this);
	FWRSkyBoss::EndPlay(this);
	FWRCrystalBoss::EndPlay(this);
	FWROceanBoss::EndPlay(this);
	FWRDesertBoss::EndPlay(this);   // the Desert: Ssarrok, the Mirage Matriarch, the Glass Empress, Ahrumet
	FWRFungalBoss::EndPlay(this);
	Super::EndPlay(Reason);
}

void AWRBoss::SpawnArena()
{
	for (const TWeakObjectPtr<AWRBossProp>& P : Props) if (P.IsValid()) P->Destroy();
	Props.Reset();
	const bool bAnvils = CreatureId == TEXT("vulkarn");
	if (!bAnvils && CreatureId != TEXT("skaldrith"))
	{
		return;
	}
	const int32 Count = FMath::RoundToInt(Tune(bAnvils ? TEXT("anvils") : TEXT("pillars"), bAnvils ? 6.f : 8.f));
	const float Ring = Tune(TEXT("propRing"), bAnvils ? 1000.f : 1200.f);
	const FVector Floor = GetHome() - FVector(0.f, 0.f, GetSimpleCollisionHalfHeight());
	for (int32 i = 0; i < Count; ++i)
	{
		const float Angle = 2.f * PI * (i + 0.5f) / Count;
		FVector At = Floor + FVector(FMath::Cos(Angle) * Ring, FMath::Sin(Angle) * Ring, 0.f);
		// Sit on the ground (the arena may not be flat).
		FHitResult Ground;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(WRBossProp), false, this);
		if (GetWorld()->LineTraceSingleByChannel(Ground, At + FVector(0, 0, 1500), At - FVector(0, 0, 3000), ECC_WorldStatic, Query))
		{
			At = Ground.ImpactPoint;
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const float HalfHeight = bAnvils ? 75.f : 400.f;
		if (AWRBossProp* Prop = GetWorld()->SpawnActor<AWRBossProp>(AWRBossProp::StaticClass(), At + FVector(0.f, 0.f, HalfHeight), FRotator::ZeroRotator, Params))
		{
			Prop->Setup(bAnvils ? FName(TEXT("anvil")) : FName(TEXT("pillar")));
			Props.Add(Prop);
		}
	}
}

bool AWRBoss::IsHostileTo(const AWRCharacterBase* Other) const
{
	// Raid champions are each other's enemies as well as yours (WRWarHall).
	if (WRWarHall::IsRival(this, Other)) return true;
	return Super::IsHostileTo(Other);
}

FString AWRBoss::GetDisplayLabel() const
{
	const FWRCreatureDef* Def = GetDef();
	return Def ? Def->Name : GetName();
}

bool AWRBoss::AnyArtifactModifiers() const
{
	if (WRTune(TEXT("bosses.forcePhase3"), 0.f) > 0.f)
	{
		return true;
	}
	// The hidden phase opens for the party with the most of the ledger wearing AL 1+ (cooks/endgame.md 2.6.4).
	if (WRArtifacts::PhaseThreeOpen(this))
	{
		return true;
	}
	for (TActorIterator<AWRCharacter> It(GetWorld()); It; ++It)
	{
		const AWRPlayerState* PS = It->GetPlayerState<AWRPlayerState>();
		if (PS && PS->bArtifactModifiers && FVector::Dist2D(It->GetActorLocation(), GetHome()) < ChaseRadius)
		{
			return true;
		}
	}
	return false;
}

void AWRBoss::NotifyAttackedBy(AActor* Attacker)
{
	if (!bEngaged)
	{
		Engage();
	}
}

void AWRBoss::Engage()
{
	bEngaged = true;
	bReturning = false;
	EmptySince = -1.0;
	UpdateParticipants();
	NextFloodAt = GetWorld()->GetTimeSeconds() + Tune(TEXT("firstFloodSeconds"), 15.f);
	if (CreatureId == TEXT("ignessa"))
	{
		SpawnWisps();
	}
	UE_LOG(LogWildreach, Log, TEXT("BOSS %s engaged by %d participant(s), %.0f hp"), *GetDisplayLabel(), Participants, GetAttributes()->GetMaxHealth());
}

void AWRBoss::UpdateParticipants()
{
	TSet<FString> Players;
	int32 Count = 0;
	for (TActorIterator<AWRCharacter> It(GetWorld()); It; ++It)
	{
		const APlayerState* PS = It->GetPlayerState();
		const bool bRiding = It->GetAttachParentActor() != nullptr;
		if (PS && (It->IsAlive() || bRiding) && FVector::Dist2D(It->GetActorLocation(), GetHome()) < ChaseRadius)
		{
			Players.Add(PS->GetPlayerName());
			++Count;
		}
	}
	// Each tame counts as an extra player. Summons never do (one rule for all, cookpass-combat 3.14): the Spore path's
	// sporelings and behemoth, the Necromancy path's raised dead (the Nature path's plants aren't creatures at all).
	for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
	{
		if (It->IsTamed() && It->IsAlive() && !WRSporePath::IsSummon(*It) && !WRNecro::IsRaised(*It) && Players.Contains(It->TamedBy) && FVector::Dist2D(It->GetActorLocation(), GetHome()) < ChaseRadius)
		{
			++Count;
		}
	}
	if (Count == 0)
	{
		const double Now = GetWorld()->GetTimeSeconds();
		if (EmptySince < 0.0) EmptySince = Now;
		if (Now - EmptySince > Tune(TEXT("resetSeconds"), 8.f)) ResetFight();
		return;
	}
	EmptySince = -1.0;
	// Health scales up when more join (never down mid-fight); the fraction already dealt is kept.
	const float Scaled = SoloHealth * (1.f + WRTune(TEXT("enemies.bossHealthPerExtraParticipant"), 0.8f) * (Count - 1));
	UWRAttributeSet* A = GetAttributes();
	if (Scaled > A->GetMaxHealth() + 1.f)
	{
		const float Fraction = A->GetHealth() / FMath::Max(1.f, A->GetMaxHealth());
		AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetMaxHealthAttribute(), Scaled);
		AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetHealthAttribute(), Scaled * Fraction);
		if (MaxShell > 0.f)
		{
			const float ShellScale = Scaled / FMath::Max(1.f, MaxShell / Tune(TEXT("shellFraction"), 0.4f));
			MaxShell *= ShellScale;
			ShellHealth *= ShellScale;
		}
		UE_LOG(LogWildreach, Log, TEXT("BOSS %s scaled to %d participants: %.0f hp"), *GetDisplayLabel(), Count, Scaled);
	}
	Participants = FMath::Max(Participants, Count);
}

void AWRBoss::ResetFight()
{
	bEngaged = false;
	// It walks back (TickCombat) instead of jumping there; one that can't get home is put back after a while.
	bReturning = FVector::Dist2D(GetActorLocation(), GetHome()) > 300.f;
	ReturnStarted = GetWorld()->GetTimeSeconds();
	UE_LOG(LogWildreach, Log, TEXT("BOSS %s reset (nobody within %.0f m)%s"), *GetDisplayLabel(), ChaseRadius / 100.f, bReturning ? TEXT(": walks home") : TEXT(""));
	Participants = 1;
	Ledger.Reset();
	FirstHitAt = 0.0;
	bSomeoneDied = false;
	Current = INDEX_NONE;
	StrikeState = EStrike::None;
	PendingPhase = 0;
	TransitionsDone.Reset();
	bBellowed = false;
	InFlight = 0;
	NoHammerUntil = TrailOffUntil = CoolUntil = StanceOpenUntil = 0.0;
	ResetParts();
	SetPhase(1);
	AbilitySystem->RemoveLooseGameplayTag(WRTags::State_Invulnerable, 100);
	AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetMaxHealthAttribute(), SoloHealth);
	AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetHealthAttribute(), SoloHealth);
	if (MaxShell > 0.f)
	{
		MaxShell = ShellHealth = SoloHealth * Tune(TEXT("shellFraction"), 0.4f);
		ShellFraction = 1.f;
	}
	for (const TWeakObjectPtr<AWRCreature>& W : Wisps) if (W.IsValid()) W->Destroy();
	Wisps.Reset();
	bWispsOut = false;
	SetActorHiddenInGame(false);
	SetAirborne(CreatureId == TEXT("ignessa"));
	SpawnArena();
	FWRStormBoss::Reset(this);
	FWRSwampBoss::Reset(this);
	FWRForestBoss::Reset(this);
	FWRGraveBoss::Reset(this);
	FWRSkyBoss::Reset(this);
	FWRCrystalBoss::Reset(this);
	FWROceanBoss::Reset(this);
	FWRDesertBoss::Reset(this);   // the Desert: Ssarrok, the Mirage Matriarch, the Glass Empress, Ahrumet
	FWRFungalBoss::Reset(this);
}

void AWRBoss::OnRep_Phase()
{
	if (Phase > 1)
	{
		PlayCreatureOneShot(TEXT("roar"));
	}
}

void AWRBoss::SetPhase(int32 NewPhase)
{
	if (NewPhase == Phase)
	{
		return;
	}
	Phase = NewPhase;
	UE_LOG(LogWildreach, Log, TEXT("BOSS %s enters phase %d"), *GetDisplayLabel(), Phase);
	if (GetNetMode() != NM_DedicatedServer)
	{
		OnRep_Phase();  // a listen server or standalone game sees its own boss roar
	}
	if (Phase == 2 && CreatureId == TEXT("vulkarn"))
	{
		SetBodyColor(FLinearColor(1.f, 0.95f, 0.8f));  // white-hot armor
	}
	if (Phase == 2 && IsWyrm())
	{
		// Few pillars remain (Skaldrith's arena; the Burnt Wyrm's hall has none).
		for (int32 i = 0; i < Props.Num(); i += 2) if (Props[i].IsValid()) Props[i]->Shatter();
		SpecialClock = GetWorld()->GetTimeSeconds();
		SetAirborne(true);
	}
	if (Phase == 3 && CreatureId == TEXT("vulkarn"))
	{
		// Quenched rage: plunges into the lava, comes back with a second hammer.
		PlungeUntil = GetWorld()->GetTimeSeconds() + Tune(TEXT("plungeSeconds"), 3.f);
		AbilitySystem->AddLooseGameplayTag(WRTags::State_Invulnerable, 1, EGameplayTagReplicationState::TagOnly);
		SetActorHiddenInGame(true);
		Flood();
	}
	if (Phase == 1)
	{
		SetBodyColor(BaseBodyColor);
	}
	FWRStormBoss::PhaseChanged(this, Phase);
	FWRSwampBoss::PhaseChanged(this, Phase);
	FWRVoidBoss::PhaseChanged(this, Phase);
	FWRForestBoss::PhaseChanged(this, Phase);
	FWRGraveBoss::PhaseChanged(this, Phase);
	FWRSkyBoss::PhaseChanged(this, Phase);
	FWRCrystalBoss::PhaseChanged(this, Phase);
	FWROceanBoss::PhaseChanged(this, Phase);
	FWRDesertBoss::PhaseChanged(this, Phase);   // the Desert: Ssarrok, the Mirage Matriarch, the Glass Empress, Ahrumet
	FWRFungalBoss::PhaseChanged(this, Phase);
}

void AWRBoss::SetAirborne(bool bAir)
{
	bAirborne = bAir;
	GetCharacterMovement()->SetMovementMode(bAir ? MOVE_Flying : MOVE_Walking);
	if (!bAir)
	{
		GetCharacterMovement()->Velocity = FVector::ZeroVector;
	}
}

void AWRBoss::SpawnWisps()
{
	const int32 Count = FMath::RoundToInt(Tune(TEXT("wisps"), 4.f));
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector At = GetActorLocation() + FVector(FMath::RandPointInCircle(400.f), -200.f);
		if (AWRCreature* Wisp = AWRCreature::SpawnCreature(GetWorld(), TEXT("wisp"), At, FRotator::ZeroRotator))
		{
			Wisps.Add(Wisp);
		}
	}
	bWispsOut = true;
	UE_LOG(LogWildreach, Log, TEXT("BOSS %s sends %d wisps"), *GetDisplayLabel(), Count);
}

void AWRBoss::Flood()
{
	// The floor floods with lava; anvils are safe. Phase 2+ melts one anvil per flood.
	const FVector Floor = GetHome() - FVector(0.f, 0.f, GetSimpleCollisionHalfHeight());
	AWRHazard::Spawn(GetWorld(), this, Floor, ArenaRadius, Tune(TEXT("floodSeconds"), 4.f), Tune(TEXT("floodDps"), 30.f), TEXT("flood"));
	UE_LOG(LogWildreach, Log, TEXT("BOSS %s floods the floor"), *GetDisplayLabel());
	if (Phase >= 2)
	{
		for (const TWeakObjectPtr<AWRBossProp>& P : Props)
		{
			if (P.IsValid()) { P->Shatter(); break; }
		}
	}
}

AWRCharacterBase* AWRBoss::PickBossTarget() const
{
	AWRCharacterBase* Best = nullptr;
	float BestDist = TNumericLimits<float>::Max();
	for (TActorIterator<AWRCharacterBase> It(GetWorld()); It; ++It)
	{
		if (*It == this || !It->IsAlive() || !IsHostileTo(*It) || It->GetAttachParentActor() || FVector::Dist2D(It->GetActorLocation(), GetHome()) > ChaseRadius
			|| WRGod::IsUnseen(*It))
		{
			continue;
		}
		const float D = FVector::Dist(It->GetActorLocation(), GetActorLocation());
		// A raid champion turns on its rival only when it's right there, and not again for a while (WRWarHall).
		if (WRWarHall::IsRival(this, *It) && !WRWarHall::MayTargetRival(this, D))
		{
			continue;
		}
		if (D < BestDist)
		{
			BestDist = D;
			Best = *It;
		}
	}
	return Best;
}

float AWRBoss::ModifyIncomingDamage(const FWRHit& Hit, float Damage)
{
	HealthBeforeHit = GetAttributes()->GetHealth();
	// A fold boss's arena (the Mould-Born cooling, Böðvildr quenched, the Thurs's shell, Hrímgerðr in the dawn).
	Damage = WRPortals::BossIncoming(this, Hit, Damage);
	// A war-hall champion: its rival's blows land at half (WRWarHall).
	Damage = WRWarHall::Incoming(this, Hit, Damage);
	// Mid-transition it takes less (combat.md 2.17.1: half): the change can't be skipped by burst.
	if (Attacks.IsValidIndex(Current) && Attacks[Current].bRow && Attacks[Current].Row.DamageTaken < 1.f)
	{
		Damage *= Attacks[Current].Row.DamageTaken;
	}
	const FWRCreatureDef* Def = GetDef();
	// Weak to the opposite element.
	const FGameplayTag Weak = BossElement() == WRTags::Element_Fire ? WRTags::Element_Frost : WRTags::Element_Fire;
	if (Hit.Element == Weak && !FWRStormBoss::OwnWeakness(this) && !FWRSwampBoss::OwnWeakness(this) && !FWRVoidBoss::OwnWeakness(this) && !FWRForestBoss::OwnWeakness(this) && !FWRGraveBoss::OwnWeakness(this) && !FWRSkyBoss::OwnWeakness(this) && !FWRCrystalBoss::OwnWeakness(this) && !FWRFungalBoss::OwnWeakness(this) && !FWROceanBoss::OwnWeakness(this) && !FWRDesertBoss::OwnWeakness(this))
	{
		Damage *= WRTune(TEXT("bosses.weaknessMultiplier"), 1.5f);
	}
	Damage = FWRStormBoss::Incoming(this, Hit, Damage);   // Storm peaks: weak to Blood and curse; stuck, dropped, cursed
	Damage = FWRSwampBoss::Incoming(this, Hit, Damage);   // the Swamp: weak to Lightning; Maw's open belly, the Warden's crows
	Damage = FWRVoidBoss::Incoming(this, Hit, Damage);    // the Wasteland: the Unravelled's pieces and core, Vorhollow's shell
	Damage = FWRGraveBoss::Incoming(this, Hit, Damage);
	Damage = FWRSkyBoss::Incoming(this, Hit, Damage);   // the Sky: the Crown, the choke, the vents, spore weakness   // the Graveyard: the pile's keystones, the lantern, the cage door, Nhal's Nature weakness
	Damage = FWRCrystalBoss::Incoming(this, Hit, Damage);
	Damage = FWROceanBoss::Incoming(this, Hit, Damage);   // the Ocean: the hull, the beached, the sun-dried, the blowhole
	Damage = FWRDesertBoss::Incoming(this, Hit, Damage);   // the Desert: the beached, the glass plates, the sun-hot cracks
	Damage = FWRFungalBoss::Incoming(this, Hit, Damage);   // the Fungal caverns: a hold freed, the Rot King dried, Mycelorn's wind weakness, gills, Heart-seed   // the Crystal caves: the flaring lens, plates, the dome   // the Graveyard: the pile's keystones, the lantern, the cage door, Nhal's Nature weakness
	Damage = FWRForestBoss::Incoming(this, Hit, Damage);  // the forest: Gnarl's bark plates, the queen's poison, the antlers, Sylvaroth's Necromancy
	if (CreatureId == TEXT("obsidian_warden") && ShellHealth > 0.f && !Hit.bDamageOverTime)
	{
		// The shell soaks most of it. Chilled shells crack faster.
		const bool bChilled = Hit.Element == WRTags::Element_Frost || HasTag(WRTags::Status_Frostbite) || HasTag(WRTags::Status_Frozen)
			|| (GetAttributes() && GetAttributes()->GetFrostBuildup() > 0.f);
		ShellHealth -= Damage * (bChilled ? Tune(TEXT("chilledShellMultiplier"), 2.5f) : 1.f);
		ShellFraction = FMath::Max(0.f, ShellHealth / FMath::Max(1.f, MaxShell));
		if (ShellHealth <= 0.f)
		{
			ShellHealth = 0.f;
			SetBodyColor(FLinearColor(1.f, 0.55f, 0.1f));  // glowing core exposed
			Status->Stagger(Tune(TEXT("shellBreakStagger"), 3.f));
			UE_LOG(LogWildreach, Log, TEXT("BOSS %s shell broken"), *GetDisplayLabel());
		}
		return Damage * Tune(TEXT("shellDamageTaken"), 0.15f);
	}
	if (CreatureId == TEXT("ignessa") && bAirborne)
	{
		return Damage * Tune(TEXT("airborneDamageTaken"), 0.25f);
	}
	return Damage;
}

void AWRBoss::OnDamageTaken(const FWRHit& Hit, float Damage)
{
	// Ledger: tames' damage counts for their owner.
	const AWRCharacterBase* By = Cast<AWRCharacterBase>(Hit.Instigator);
	FString Who = By ? By->GetTameOwner() : FString();
	if (Who.IsEmpty() && By && By->GetPlayerState())
	{
		Who = By->GetPlayerState()->GetPlayerName();
	}
	if (!Who.IsEmpty())
	{
		// Overkill doesn't count.
		Ledger.FindOrAdd(Who) += FMath::Min(Damage, HealthBeforeHit);
		// The kill-time boards run from the first survivor's blow (WRRecords).
		if (FirstHitAt <= 0.0) FirstHitAt = GetWorld()->GetTimeSeconds();
	}
	if (!bEngaged)
	{
		Engage();
	}
	const double Now = GetWorld()->GetTimeSeconds();
	// Skaldrith: hitting his wings in the air grounds him (fire counts double).
	if (IsWyrm() && bAirborne && !Hit.bDamageOverTime)
	{
		WingHits += Hit.Element == WRTags::Element_Fire ? 2.f : 1.f;
		if (WingHits >= Tune(TEXT("wingHitsToGround"), 6.f))
		{
			WingHits = 0.f;
			SetAirborne(false);
			GroundedUntil = Now + Tune(TEXT("groundedSeconds"), 8.f);
			Status->Stagger(Tune(TEXT("groundedStagger"), 3.f));
			Current = INDEX_NONE;
			UE_LOG(LogWildreach, Log, TEXT("BOSS %s grounded by wing hits"), *GetDisplayLabel());
		}
	}
	// Pale Hunter (and Skaldrith's whiteout): fire hits reveal.
	if (Hit.Element == WRTags::Element_Fire)
	{
		RevealedUntil = Now + Tune(TEXT("revealSeconds"), 6.f);
	}
	FWRStormBoss::Damaged(this, Hit, Damage);   // the bell's and the star nose's own health
	FWRSwampBoss::Damaged(this, Hit, Damage);   // the Bloat's veins, an ally freeing a grabbed friend, the Warden's fifth hit
	FWRVoidBoss::Damaged(this, Hit, Damage);   // the Unravelled unravels; the Echo hears your path
	FWRGraveBoss::Damaged(this, Hit, Damage);
	FWRSkyBoss::Damaged(this, Hit, Damage);
	FWRCrystalBoss::Damaged(this, Hit, Damage);
	FWROceanBoss::Damaged(this, Hit, Damage);
	FWRDesertBoss::Damaged(this, Hit, Damage);   // the Desert: Ssarrok, the Mirage Matriarch, the Glass Empress, Ahrumet
	FWRFungalBoss::Damaged(this, Hit, Damage);
	FWRForestBoss::Damaged(this, Hit, Damage);  // pale wood's double burn, an ally freeing a friend from Gnarl's grasp
	// Phases by health; never during a stance break or a crit (COMBAT-AND-LESSONS 1.4): the crit always finishes first
	// and the change plays after it (CheckPhase in Tick).
	CheckPhase();
}

bool AWRBoss::BreathBlocked(const FVector& Point) const
{
	// Ice pillars block line of sight for Skaldrith's breath.
	const FVector2D From(GetActorLocation()), To(Point);
	for (const TWeakObjectPtr<AWRBossProp>& P : Props)
	{
		if (!P.IsValid() || P->Kind != TEXT("pillar")) continue;
		const FVector2D C(P->GetActorLocation());
		const FVector2D Seg = To - From;
		const float T = FMath::Clamp(FVector2D::DotProduct(C - From, Seg) / FMath::Max(1.f, Seg.SizeSquared()), 0.f, 1.f);
		if (FVector2D::Distance(From + Seg * T, C) < P->Radius && T < 0.98f)
		{
			return true;
		}
	}
	return false;
}

bool AWRBoss::InShape(const FWRBossAttack& Attack, const FVector& Point) const
{
	const FVector Here = GetActorLocation();
	const FVector To = Point - Here;
	const FVector Fwd = AttackFacing.Vector().GetSafeNormal2D();
	switch (Attack.Shape)
	{
	case EWRBossShape::SelfCircle:
		return To.Size2D() <= Attack.Size + 40.f;
	case EWRBossShape::TargetCircle:
		return FVector::Dist2D(Point, AttackPoint) <= Attack.Size + 40.f;
	case EWRBossShape::Cone:
	{
		const float Dist = To.Size2D();
		if (Dist > Attack.Range + GetSimpleCollisionRadius()) return false;
		if (Dist < GetSimpleCollisionRadius() + 60.f) return true;
		const float Cos = FVector::DotProduct(Fwd, To.GetSafeNormal2D());
		return Cos >= FMath::Cos(FMath::DegreesToRadians(Attack.Size));
	}
	case EWRBossShape::Line:
	{
		const float Along = FVector::DotProduct(FVector(To.X, To.Y, 0.f), Fwd);
		const float Side = FMath::Abs(FVector::CrossProduct(Fwd, FVector(To.X, To.Y, 0.f)).Z);
		return Along >= -50.f && Along <= Attack.Range + GetSimpleCollisionRadius() && Side <= Attack.Size + 40.f;
	}
	}
	return false;
}

void AWRBoss::CheckPhase()
{
	if (!(bMajor || bChampion) || !GetAttributes() || HasTag(WRTags::Status_StanceBroken) || HasTag(WRTags::State_BeingCrit) || !IsAlive())
	{
		return;
	}
	const float Fraction = GetAttributes()->GetHealth() / FMath::Max(1.f, GetAttributes()->GetMaxHealth());
	if (Phase == 1 && Fraction < Tune(TEXT("phase2At"), 0.5f) && PendingPhase == 0)
	{
		// The change is an attack (combat.md 2.17.1): the transition move plays at the next moment it's free (never in a
		// stance break or a crit), and phase 2 starts as it lands. A boss without one turns at once.
		const bool bHasTransition = Attacks.ContainsByPredicate([](const FWRBossAttack& A) { return A.bRow && A.Row.bTransition; });
		if (bHasTransition)
		{
			PendingPhase = 2;
			UE_LOG(LogWildreach, Log, TEXT("BOSS %s readies its transition"), *GetDisplayLabel());
		}
		else
		{
			SetPhase(2);
		}
	}
	if (Phase == 2 && Fraction < Tune(TEXT("phase3At"), 0.25f) && AnyArtifactModifiers())
	{
		SetPhase(3);
	}
}

void AWRBoss::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority() && IsAlive())
	{
		// A boss's brain is a plain AI controller (not AWRCreatureAI, which runs test control for creatures): the dev
		// commands (WRCreatureDrive and the rest, creature films) are run here, and it doesn't fight meanwhile.
		if (IsTestControlled())
		{
			TickTestControl(DeltaSeconds);
			return;
		}
		// The testers' god mode froze every mind (WRGod): it holds where it stands.
		if (WRGod::IsAIFrozen(GetWorld()))
		{
			GetCharacterMovement()->StopMovementImmediately();
			return;
		}
		CheckPhase();
		// The arena's furniture once the ground under it has streamed in (Trails T9: nothing spawns over no ground).
		if (!bFurnished && GetWorld()->GetTimeSeconds() >= NextFurnishTry)
		{
			NextFurnishTry = GetWorld()->GetTimeSeconds() + 2.0;
			FHitResult Ground;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(WRBossGround), false, this);
			if (GetWorld()->LineTraceSingleByChannel(Ground, GetActorLocation(), GetActorLocation() - FVector(0.f, 0.f, 5000.f), ECC_WorldStatic, Q))
			{
				bFurnished = true;
				SpawnRoamProps();
				SpawnRunbackStone();
			}
		}
		TickCombat(DeltaSeconds);
	}
}

bool AWRBoss::TestAttack()
{
	if (!IsAlive())
	{
		return false;
	}
	TestFace(GetActorRotation().Yaw);
	PlaySwing(EWRSwingKind::Heavy, 1.2f);  // its attack clips in turn (attack, attack2, attack3)
	return true;
}

void AWRBoss::TickCombat(float DeltaSeconds)
{
	const double Now = GetWorld()->GetTimeSeconds();
	const FWRCreatureDef* Def = GetDef();
	if (!Def)
	{
		return;
	}

	if (!bEngaged)
	{
		bool bSkipWake = false;
		if (!FWRStormBoss::TickIdle(this, DeltaSeconds, bSkipWake) && !FWRSwampBoss::TickIdle(this, DeltaSeconds, bSkipWake) && !FWRVoidBoss::TickIdle(this, DeltaSeconds)
			&& !FWRForestBoss::TickIdle(this, DeltaSeconds, bSkipWake)
			&& !FWRGraveBoss::TickIdle(this, DeltaSeconds, bSkipWake)
			&& !FWRSkyBoss::TickIdle(this, DeltaSeconds, bSkipWake)
			&& !FWRCrystalBoss::TickIdle(this, DeltaSeconds, bSkipWake)
			&& !FWRFungalBoss::TickIdle(this, DeltaSeconds, bSkipWake) && !FWROceanBoss::TickIdle(this, DeltaSeconds, bSkipWake) && !FWRDesertBoss::TickIdle(this, DeltaSeconds, bSkipWake))   // the Graveyard: the Gravedigger's sleep and night round   // the forest: the Hornwarden's loop, the Matron's canopy, Sylvaroth rooted
		{
			TickRoam(DeltaSeconds);
		}
		if (bReturning)
		{
			// Back home after a reset, on foot (or on the wing).
			const FVector ToHome = GetHome() - GetActorLocation();
			if (ToHome.Size2D() < 300.f)
			{
				bReturning = false;
				UE_LOG(LogWildreach, Log, TEXT("BOSS %s is home"), *GetDisplayLabel());
			}
			else if (Now - ReturnStarted > Tune(TEXT("returnStuckSeconds"), WRTune(TEXT("bosses.returnStuckSeconds"), 25.f)))
			{
				bReturning = false;
				TeleportTo(GetHome(), GetActorRotation());
				UE_LOG(LogWildreach, Log, TEXT("BOSS %s couldn't walk home (%.0f m off): put back"), *GetDisplayLabel(), ToHome.Size2D() / 100.f);
			}
			else if (bAirborne)
			{
				SetActorLocation(FMath::VInterpConstantTo(GetActorLocation(), GetHome(), DeltaSeconds, Def->Speed));
				SetActorRotation(FRotator(0.f, ToHome.Rotation().Yaw, 0.f));
			}
			else
			{
				AddMovementInput(ToHome.GetSafeNormal2D(), 1.f);
			}
		}
		// Wake when someone walks into the arena (or comes at it on its way home).
		for (TActorIterator<AWRCharacter> It(GetWorld()); It && !bSkipWake; ++It)
		{
			// (Only someone it may fight: past its chase range they'd just stand it there until it reset again.)
			if (It->IsAlive() && FVector::Dist(It->GetActorLocation(), GetActorLocation()) < Def->AggroRadius
				&& FVector::Dist2D(It->GetActorLocation(), GetHome()) < ChaseRadius && !WRGod::IsUnseen(*It))
			{
				Engage();
				break;
			}
		}
		return;
	}
	if (Now >= NextParticipantCheck)
	{
		NextParticipantCheck = Now + 1.0;
		UpdateParticipants();
		if (!bEngaged)
		{
			return;
		}
	}

	// --- Boss-specific counterplay ---
	const FName Id = CreatureId;
	if (Id == TEXT("cinderhorn") && HasTag(WRTags::Status_Frostbite))
	{
		// Frost on him puts his trail out a while (combat.md 2.17.4).
		TrailOffUntil = Now + Tune(TEXT("frostTrailOffSeconds"), 20.f);
	}
	if (Id == TEXT("old_tusker"))
	{
		// Hurt to 60%: he bellows and two of the herd answer (once).
		if (!bBellowed && Current == INDEX_NONE && GetAttributes()->GetHealth() < GetAttributes()->GetMaxHealth() * Tune(TEXT("bellowAt"), 0.6f))
		{
			const int32 Bellow = Attacks.IndexOfByPredicate([](const FWRBossAttack& A) { return A.Id == TEXT("herd_bellow"); });
			if (Attacks.IsValidIndex(Bellow) && PickBossTarget())
			{
				bBellowed = true;
				StartAttack(Attacks[Bellow], PickBossTarget());
				return;
			}
		}
		// Set burning, he throws himself down and rolls the fire out in the snow: his back's open meanwhile.
		if (HasTag(WRTags::Status_Burn) && Now >= CoolUntil + Tune(TEXT("wallowCooldown"), 12.f) && Current == INDEX_NONE)
		{
			CoolUntil = Now + Tune(TEXT("wallowSeconds"), 6.f);
			StanceOpenUntil = CoolUntil;
			Status->ClearStatus(WRTags::Status_Burn);
			PlayCreatureOneShot(TEXT("hit"));
			WRFx::Broadcast(this, TEXT("snow.wallow"), GetActorLocation() - FVector(0.f, 0.f, GetSimpleCollisionHalfHeight()), FRotator::ZeroRotator, GetSimpleCollisionRadius() / 100.f, TEXT("water.splash"), Tune(TEXT("wallowSeconds"), 6.f));
			UE_LOG(LogWildreach, Log, TEXT("BOSS Old Tusker wallows in the snow to put the fire out"));
		}
	}
	if (Id == TEXT("vulkarn"))
	{
		if (PlungeUntil > 0.0 && Now >= PlungeUntil)
		{
			PlungeUntil = 0.0;
			AbilitySystem->RemoveLooseGameplayTag(WRTags::State_Invulnerable, 100);
			SetActorHiddenInGame(false);
			SetBodyColor(FLinearColor(1.f, 0.4f, 0.1f));
			UE_LOG(LogWildreach, Log, TEXT("BOSS Vulkarn returns from the lava with a second hammer"));
		}
		if (PlungeUntil > 0.0)
		{
			return;
		}
		if (Phase >= 2)
		{
			// White-hot armor burns anyone close.
			for (TActorIterator<AWRCharacterBase> It(GetWorld()); It; ++It)
			{
				if (*It != this && It->IsAlive() && IsHostileTo(*It) && FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < Tune(TEXT("auraRadius"), 420.f))
				{
					FWRHit Aura;
					Aura.Instigator = this;
					Aura.Damage = Tune(TEXT("auraDps"), 6.f) * DeltaSeconds * BossDamageScale();
					Aura.Element = WRTags::Element_Fire;
					Aura.bDamageOverTime = true;
					UWRCombatLibrary::ApplyHit(*It, Aura);
				}
			}
		}
	}
	else if (IsWyrm() && Phase >= 2)
	{
		// Flight cycle: air for a while, then lands (or is grounded early by wing hits).
		if (bAirborne && Now - SpecialClock > Tune(TEXT("airSeconds"), 14.f) && Current == INDEX_NONE)
		{
			SetAirborne(false);
			SpecialClock = Now;
			GroundedUntil = Now + Tune(TEXT("landedSeconds"), 10.f);
		}
		else if (!bAirborne && Now >= GroundedUntil && Current == INDEX_NONE && !HasTag(WRTags::Status_Staggered))
		{
			SetAirborne(true);
			SpecialClock = Now;
		}
		if (Phase >= 3)
		{
			// Whiteout: he vanishes into the blizzard for most of every cycle.
			const bool bWhiteout = FMath::Fmod(Now, 10.0) < 6.0 && Now > RevealedUntil;
			if (IsHidden() != bWhiteout) SetActorHiddenInGame(bWhiteout);
		}
	}
	else if (Id == TEXT("ignessa"))
	{
		// Wisps explode on contact; when she runs out she lands to make more (the opening).
		for (const TWeakObjectPtr<AWRCreature>& W : Wisps)
		{
			if (!W.IsValid() || !W->IsAlive()) continue;
			for (TActorIterator<AWRCharacterBase> It(GetWorld()); It; ++It)
			{
				if (*It != W.Get() && It->IsAlive() && W->IsHostileTo(*It) && *It != this && !It->IsA<AWRBoss>()
					&& FVector::Dist(It->GetActorLocation(), W->GetActorLocation()) < Tune(TEXT("wispBlastRadius"), 200.f))
				{
					FWRHit Blast;
					Blast.Instigator = this;
					Blast.Damage = Tune(TEXT("wispDamage"), 25.f) * BossDamageScale();
					Blast.Element = WRTags::Element_Fire;
					Blast.BurnBuildup = 35.f;
					Blast.Origin = W->GetActorLocation();
					UWRCombatLibrary::ApplyHit(*It, Blast);
					W->Die(nullptr);
					break;
				}
			}
		}
		Wisps.RemoveAll([](const TWeakObjectPtr<AWRCreature>& W) { return !W.IsValid() || !W->IsAlive(); });
		if (bWispsOut && Wisps.Num() == 0 && bAirborne)
		{
			bWispsOut = false;
			SetAirborne(false);
			SpecialClock = Now;
			UE_LOG(LogWildreach, Log, TEXT("BOSS Ignessa is out of wisps and lands"));
		}
		if (!bAirborne && !bWispsOut && Now - SpecialClock > Tune(TEXT("landedSeconds"), 8.f) && Current == INDEX_NONE)
		{
			SetAirborne(true);
			SpawnWisps();
		}
	}
	else if (Id == TEXT("grimjaw"))
	{
		// Regenerates unless burning (bleeding joins this in a later tier).
		if (!HasTag(WRTags::Status_Burn))
		{
			UWRAttributeSet* A = GetAttributes();
			const float Regen = A->GetMaxHealth() * Tune(TEXT("regenPerSecond"), 0.015f) * DeltaSeconds;
			AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetHealthAttribute(), FMath::Min(A->GetMaxHealth(), A->GetHealth() + Regen));
		}
	}
	else if (Id == TEXT("pale_hunter"))
	{
		// Blizzard cycle: invisible during the storm unless a fire hit revealed it; footprints give it away.
		const float Storm = Tune(TEXT("blizzardSeconds"), 14.f), Clear = Tune(TEXT("clearSeconds"), 10.f);
		const bool bBlizzard = FMath::Fmod(Now, Storm + Clear) < Storm;
		const bool bHide = bBlizzard && Now > RevealedUntil;
		if (IsHidden() != bHide)
		{
			SetActorHiddenInGame(bHide);
			UE_LOG(LogWildreach, Log, TEXT("BOSS Pale Hunter %s"), bHide ? TEXT("vanishes into the blizzard") : TEXT("is visible"));
		}
		if (bHide && Now >= NextFootprint && GetVelocity().Size2D() > 50.f)
		{
			NextFootprint = Now + 0.35;
			const FVector Feet = GetActorLocation() - FVector(0.f, 0.f, GetSimpleCollisionHalfHeight() - 2.f);
			AWRGroundMarker::Spawn(GetWorld(), Feet, GetActorRotation(), FVector2D(18.f, 18.f), false, FLinearColor(0.35f, 0.4f, 0.5f), 4.f);
		}
	}

	// The Storm peaks bosses' own counterplay (WRStormBosses): Galvara's cores and drop, Coilback underground, Kharvox's
	// Charge, flight, called strikes, the eye and the bone drop's climb.
	if (FWRStormBoss::Tick(this, DeltaSeconds) || FWRSwampBoss::Tick(this, DeltaSeconds) || FWRVoidBoss::Tick(this, DeltaSeconds)   // (the Swamp's: grabs, the nest, the crows, the burst)
		|| FWRForestBoss::Tick(this, DeltaSeconds)
		|| FWRGraveBoss::Tick(this, DeltaSeconds)
		|| FWRSkyBoss::Tick(this, DeltaSeconds)
		|| FWRCrystalBoss::Tick(this, DeltaSeconds)
		|| FWRFungalBoss::Tick(this, DeltaSeconds) || FWROceanBoss::Tick(this, DeltaSeconds) || FWRDesertBoss::Tick(this, DeltaSeconds))   // (the forest's: plates, combs, walkways, the herd and the roots, the lines)
	{
		return;
	}

	// Periodic flood (Vulkarn): in addition to the anvil slam, phase 2 floods more often.
	// Its warning first (cookpass-combat 3.10): floodWarn s before, the forge rumbles and lava wells up round the rim.
	if (Id == TEXT("vulkarn") && Phase >= 2 && NextFloodAt > 0.0 && FloodWarnedFor != NextFloodAt && Now >= NextFloodAt - Tune(TEXT("floodWarn"), 2.f))
	{
		FloodWarnedFor = NextFloodAt;
		const FVector Rim = GetHome() - FVector(0.f, 0.f, GetSimpleCollisionHalfHeight());
		for (int32 k = 0; k < 10; ++k)
		{
			WRFx::Broadcast(this, TEXT("firewall"), Rim + FRotator(0.f, k * 36.f, 0.f).Vector() * ArenaRadius * 0.9f, FRotator::ZeroRotator, 1.2f, k == 0 ? FName(TEXT("stomp")) : NAME_None, Tune(TEXT("floodWarn"), 2.f));
		}
		MulticastTell(2, TEXT("hand"), TEXT("tell.final"));
	}
	if (Id == TEXT("vulkarn") && Phase >= 2 && Now >= NextFloodAt && Current == INDEX_NONE)
	{
		NextFloodAt = Now + Tune(TEXT("phase2FloodSeconds"), 22.f);
		Flood();
	}

	// --- Attack state machine (WRBossCombat.cpp) ---
	// A boss's own attacks carry hyperarmor from the first tell to the blow (COMBAT-AND-LESSONS 1.5): poise damage
	// doesn't stop them; the recovery after is the punish window. The wind-up also rules out a backstab.
	const bool bInAttack = Current != INDEX_NONE && !HasTag(WRTags::Status_Staggered);
	SetCombatTag(WRTags::State_Hyperarmor, bInAttack);
	SetCombatTag(WRTags::State_Windup, bInAttack && StrikeState == EStrike::Windup);
	if (HasTag(WRTags::Status_Staggered) || HasTag(WRTags::Status_Frozen))
	{
		Current = INDEX_NONE;
		StrikeState = EStrike::None;
		if (bAirborne && IsWyrm())
		{
			SetAirborne(false);
		}
		return;
	}
	if (Current != INDEX_NONE)
	{
		TickAttack(DeltaSeconds);
		return;
	}
	if (Now < CoolUntil)
	{
		return;  // Old Tusker rolling the fire out in the snow
	}
	AWRCharacterBase* Target = FWRCrystalBoss::PickTarget(this, FWRForestBoss::PickTarget(this, FWRSwampBoss::PickTarget(this, FWRStormBoss::PickTarget(this, PickBossTarget()))));   // the Warden: nearest the noise   // Coilback: the most metal
	if (!Target)
	{
		return;
	}
	const float Dist = FVector::Dist2D(Target->GetActorLocation(), GetActorLocation());

	// Bosses read actions (CAL 1.13): a drink, a cast or a charge started in reach is answered without the usual pause.
	const bool bReadable = (Target->HasTag(WRTags::State_Drinking) || Target->HasTag(WRTags::State_Casting) || Target->HasTag(WRTags::State_Charging))
		&& Now - BossReadAt > Tune(TEXT("readsActionCooldown"), WRTune(TEXT("creatureAI.readsActionCooldown"), 6.f));
	if (bReadable && Now < BusyUntil)
	{
		BossReadAt = Now;
		BusyUntil = Now;
		UE_LOG(LogWildreach, Log, TEXT("BOSS %s reads %s's action"), *GetDisplayLabel(), *Target->GetName());
	}
	if (Now >= BusyUntil)
	{
		AWRCharacterBase* Aim = Target;
		const int32 Pick = ChooseAttack(Target, Dist, Aim);
		if (Pick != INDEX_NONE && Aim)
		{
			StartAttack(Attacks[Pick], Aim);
			return;
		}
	}

	// Close in (on foot) or hover over the fight (airborne).
	if (bAirborne)
	{
		FVector Hover = Target->GetActorLocation() + (GetActorLocation() - Target->GetActorLocation()).GetSafeNormal2D() * 500.f
			+ FVector(0.f, 0.f, Tune(TEXT("hoverHeight"), 650.f));
		// Under a war-hall's vault the hover stays inside its walls, and Triumph speeds the wings too (WRWarHall).
		Hover = WRWarHall::ClampInside(this, Hover);
		SetActorLocation(FMath::VInterpConstantTo(GetActorLocation(), Hover, DeltaSeconds, Def->Speed * WRWarHall::SpeedScale(this)));
		SetActorRotation(FRotator(0.f, (Target->GetActorLocation() - GetActorLocation()).Rotation().Yaw, 0.f));
	}
	else if (Dist > GetSimpleCollisionRadius() + Target->GetSimpleCollisionRadius() + 150.f)
	{
		AddMovementInput((Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D(), 1.f);
	}
}

void AWRBoss::OnDeath(AActor* Killer)
{
	OnCreatureDied.Broadcast(this);
	const FWRCreatureDef* Def = GetDef();
	const float MaxHealth = GetAttributes()->GetMaxHealth();
	const float Needed = MaxHealth * WRTune(TEXT("bosses.lootDamageFraction"), 0.1f);
	UE_LOG(LogWildreach, Log, TEXT("BOSS %s defeated (%d participants, %.0f hp)"), *GetDisplayLabel(), Participants, MaxHealth);

	// Everyone who dealt at least 10% gets their own loot.
	for (const TPair<FString, float>& Entry : Ledger)
	{
		AWRPlayerState* PS = nullptr;
		for (APlayerState* P : GetWorld()->GetGameState()->PlayerArray)
		{
			if (P && P->GetPlayerName() == Entry.Key) { PS = Cast<AWRPlayerState>(P); break; }
		}
		if (!PS || !Def)
		{
			continue;
		}
		AWRPlayerController* PC = Cast<AWRPlayerController>(PS->GetOwner());
		if (Entry.Value < Needed)
		{
			UE_LOG(LogWildreach, Log, TEXT("BOSS loot: %s dealt %.0f (%.1f%%) - not enough"), *Entry.Key, Entry.Value, 100.f * Entry.Value / MaxHealth);
			if (PC) PC->ClientNotify(FString::Printf(TEXT("%s defeated - you dealt %.0f%%, need %.0f%% for loot"), *Def->Name, 100.f * Entry.Value / MaxHealth, 100.f * Needed / MaxHealth));
			continue;
		}
		WRWorld::OnBossCredit(PS, CreatureId);   // its effigy's recipe (summoning stones)
		FString Got;
		for (const TPair<FName, int32>& L : Def->Loot)
		{
			// The party's artifacts add to every quantity (+5% an AL), never below one.
			const int32 Base = L.Key == TEXT("upgrade_shard") ? FMath::RandRange(FMath::Max(1, L.Value - 1), L.Value + 1) : L.Value;
			const int32 N = FMath::Max(1, FMath::RoundToInt(Base * WRArtifacts::LootScale(PS)));
			PS->GetInventory()->AddItem(L.Key, N);
			Got += FString::Printf(TEXT("%s x%d  "), *L.Key.ToString(), N);
		}
		// Blueprints (cooks/build-crafting.md 2.9): a major boss's first kill per survivor always teaches something new,
		// later kills now and then (gear.json blueprints.repeatChance). No room in the bag: it waits in a bag on the ground.
		if (bMajor)
		{
			const FName Bp = FWRBlueprints::BossDrop(PS, CreatureId, !PS->BossKills.Contains(CreatureId));
			if (!Bp.IsNone())
			{
				if (PS->GetInventory()->AddItem(Bp, 1) > 0)
				{
					FActorSpawnParameters BagParams;
					BagParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
					if (AWRLootBag* Bag = GetWorld()->SpawnActor<AWRLootBag>(AWRLootBag::StaticClass(), GetActorLocation(), FRotator::ZeroRotator, BagParams))
					{
						Bag->OwnerName = PS->GetPlayerName();
						Bag->bOwnerOnly = true;
						Bag->Items.Add(FWRInventoryRules::MakeInstance(Bp));
						Bag->SetLifeSpan(WRTune(TEXT("death.bagMinutes"), 30.f) * 60.f);
					}
				}
				const FWRItemDef* BpDef = FWRItemRegistry::Get().Find(Bp);
				Got += FString::Printf(TEXT("%s  "), BpDef ? *BpDef->Name : *Bp.ToString());
				UE_LOG(LogWildreach, Log, TEXT("BOSS %s blueprint for %s: %s"), *GetDisplayLabel(), *Entry.Key, *Bp.ToString());
			}
		}
		if (bMajor && FMath::FRand() < WRTune(TEXT("bosses.partChance"), 0.25f) + WRArtifacts::PartChanceBonus(PS))
		{
			// AL 5+: now and then it comes Scarred (its effect x1.5).
			const bool bScarred = WRArtifacts::RollScarred(PS);
			const FName Part = FWRDesertBoss::BossPart(this, bScarred, FWROceanBoss::BossPart(this, bScarred, FWRFungalBoss::BossPart(this, bScarred, FWRCrystalBoss::BossPart(this, bScarred, FWRSkyBoss::BossPart(this, bScarred, FWRGraveBoss::BossPart(this, bScarred, FWRForestBoss::BossPart(this, bScarred, FWRSwampBoss::BossPart(this, bScarred, FWRStormBoss::BossPart(this, bScarred, CreatureId == TEXT("vulkarn") ? FName(bScarred ? TEXT("part_giants_ember_scarred") : TEXT("part_giants_ember")) : FName(bScarred ? TEXT("part_wyrm_scale_scarred") : TEXT("part_wyrm_scale")))))))))));
			PS->GetInventory()->AddItem(Part, 1);
			Got += Part.ToString();
		}
		UE_LOG(LogWildreach, Log, TEXT("BOSS loot: %s dealt %.0f (%.1f%%) -> %s"), *Entry.Key, Entry.Value, 100.f * Entry.Value / MaxHealth, *Got);
		if (PC) PC->ClientNotify(FString::Printf(TEXT("%s defeated! Loot: %s"), *Def->Name, *Got));
	}
	// Deeds (WRDeeds): its soul, its head, the Heron's draught, the boards, the solo / deathless deeds. Before the
	// first-kill drops mark it killed, so a first kill reads as one.
	WRDeeds::OnBossKilled(this);
	// A war-hall champion: the raid's own loot, and the win when its rival is down too (WRWarHall).
	if (bChampion) WRWarHall::OnChampionDied(this);
	FirstKillDrops();
	FWRStormBoss::Died(this);
	FWRSwampBoss::Died(this);
	FWRVoidBoss::Died(this);
	FWRForestBoss::Died(this);
	FWRGraveBoss::Died(this);
	FWRSkyBoss::Died(this);
	FWRCrystalBoss::Died(this);
	FWROceanBoss::Died(this);
	FWRDesertBoss::Died(this);   // the Desert: Ssarrok, the Mirage Matriarch, the Glass Empress, Ahrumet
	FWRFungalBoss::Died(this);
	// Artifacts: a major's drop, the first one at your fourth great kill, geis records (WRArtifacts).
	WRArtifacts::OnBossKilled(this);
	for (const TWeakObjectPtr<AWRCreature>& W : Wisps) if (W.IsValid()) W->Destroy();
	SetLifeSpan(6.f);
	if (AController* AI = GetController())
	{
		AI->UnPossess();
	}
}
