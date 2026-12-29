#include "WRCreature.h"
#include "WRToolMesh.h"
#include "ProceduralMeshComponent.h"
#include "WRLand.h"
#include "WRStronghold.h"
#include "WRSiege.h"
#include "WRGod.h"
#include "WRSporePath.h"
#include "WRNecroPath.h"
#include "WRVoidCreatures.h"
#include "WRGraveCreatures.h"
#include "WRCrystalCreatures.h"
#include "WRFungalCreatures.h"
#include "WRFungalHazards.h"
#include "WRSkyCreatures.h"
#include "WROceanCreatures.h"
#include "WRDesertCreatures.h"
#include "WRDesertHazards.h"
#include "WROceanHazards.h"
#include "WRStormCreatures.h"
#include "WRSwampCreatures.h"
#include "WRForestCreatures.h"
#include "WRSwampBosses.h"
#include "WRRaiding.h"
#include "WRDeeds.h"
#include "WRArtifacts.h"
#include "WRWorldSystems.h"
#include "WRSurvival.h"
#include "WRAnimInstance.h"
#include "WRBoss.h"
#include "Camera/PlayerCameraManager.h"
#include "WRLifeSkills.h"
#include "WRSocial.h"
#include "WRCharacterMovementComponent.h"
#include "WRSealBody.h"
#include "GameFramework/GameStateBase.h"
#include "Wildreach.h"
#include "WRAbilities.h"
#include "WRAttributeSet.h"
#include "WRBuilding.h"
#include "WRCombatLibrary.h"
#include "WRCrafting.h"
#include "WRGameState.h"
#include "WRProjectile.h"
#include "WRCharacter.h"
#include "WRGameplayTags.h"
#include "WRInventory.h"
#include "WRPlayerController.h"
#include "WRPlayerState.h"
#include "WRStatusComponent.h"
#include "WRTuning.h"
#include "WRFx.h"
#include "WRSound.h"
#include "WRWater.h"
#include "WRMachine.h"
#include "WRWildlife.h"
#include "WRTameWay.h"
#include "WRAttackRows.h"
#include "AbilitySystemComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Engine/SkeletalMesh.h"
#include "Dom/JsonObject.h"
#include "EnhancedInputComponent.h"
#include "WRPadInput.h"
#include "WRKeyBindings.h"
#include "EnhancedInputSubsystems.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "LandscapeProxy.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "WRLandCaves.h"

// ---------------------------------------------------------------- registry

float FWRCreatureDef::FoodValue(FName Item) const
{
	if (Item.IsNone())
	{
		return 0.f;
	}
	if (Item == TEXT("kibble"))
	{
		return WRTune(TEXT("taming.kibbleValue"), 2.f);
	}
	if (!Food.Contains(Item)) return 0.f;
	const float* V = FoodValues.Find(Item);
	return V ? FMath::Max(0.f, *V) : 1.f;
}

bool FWRCreatureDef::CanHunt(const FWRCreatureDef& Hunter, const FWRCreatureDef& Prey)
{
	if (Hunter.Diet != TEXT("carnivore") || Prey.Diet == TEXT("carnivore") || Prey.Archetype == TEXT("boss") || Prey.Archetype == TEXT("dummy")
		|| Prey.Role == TEXT("minion") || &Hunter == &Prey)
	{
		return false;
	}
	const float Ratio = Hunter.Archetype == TEXT("pack_hunter") ? WRTune(TEXT("creatureAI.packPreySizeRatio"), 2.f) : WRTune(TEXT("creatureAI.preySizeRatio"), 1.3f);
	return Prey.Radius <= Hunter.Radius * Ratio;
}

float FWRCreatureDef::TameSeconds() const
{
	const FString Key = FString::Printf(TEXT("taming.%sSeconds"), *Difficulty.ToString());
	return FWRTuning::Get().Num(Key, 300.f) / FMath::Max(0.1f, WRTune(TEXT("server.tamingMultiplier"), 1.f));
}

FWRCreatureRegistry& FWRCreatureRegistry::Get()
{
	static FWRCreatureRegistry Instance;
	return Instance;
}

FWRCreatureRegistry::FWRCreatureRegistry()
{
	Reload();
}

const FWRCreatureDef* FWRCreatureRegistry::Find(FName Id) const
{
	return Defs.FindByPredicate([Id](const FWRCreatureDef& D) { return D.Id == Id; });
}

static TArray<TPair<FName, int32>> ParseCounts(const TSharedPtr<FJsonObject>& O, const TCHAR* Field)
{
	TArray<TPair<FName, int32>> Out;
	const TSharedPtr<FJsonObject>* Obj = nullptr;
	if (O->TryGetObjectField(Field, Obj))
	{
		for (const TPair<FString, TSharedPtr<FJsonValue>>& L : (*Obj)->Values) Out.Add({ FName(*L.Key), static_cast<int32>(L.Value->AsNumber()) });
	}
	return Out;
}

static TArray<FName> ParseNames(const TSharedPtr<FJsonObject>& O, const TCHAR* Field)
{
	TArray<FName> Out;
	const TArray<TSharedPtr<FJsonValue>>* Arr = nullptr;
	if (O->TryGetArrayField(Field, Arr))
	{
		for (const TSharedPtr<FJsonValue>& V : *Arr) Out.Add(FName(*V->AsString()));
	}
	return Out;
}

void FWRCreatureRegistry::SetMapRoam(FName Id, const TArray<FVector>& Roam)
{
	for (FWRCreatureDef& D : Defs)
	{
		if (D.Id != Id) continue;
		if (!OwnRoam.Contains(Id)) OwnRoam.Add(Id, D.Roam);
		D.Roam = Roam;
		MapRoamed.Add(Id);
		return;
	}
}

void FWRCreatureRegistry::ClearMapRoam()
{
	for (FWRCreatureDef& D : Defs) if (const TArray<FVector>* Own = OwnRoam.Find(D.Id)) D.Roam = *Own;
	OwnRoam.Reset();
	MapRoamed.Reset();
}

void FWRCreatureRegistry::Reload()
{
	Defs.Reset();
	const TSharedPtr<FJsonObject> Root = FWRTuning::LoadDataFile(TEXT("creatures.json"));
	const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
	if (!Root.IsValid() || !Root->TryGetArrayField(TEXT("creatures"), List))
	{
		return;
	}
	for (const TSharedPtr<FJsonValue>& Value : *List)
	{
		const TSharedPtr<FJsonObject> O = Value->AsObject();
		if (!O.IsValid() || !O->HasField(TEXT("id")))
		{
			continue;
		}
		FWRCreatureDef D;
		D.Id = FName(*O->GetStringField(TEXT("id")));
		D.Name = O->GetStringField(TEXT("name"));
		FString Str;
		if (O->TryGetStringField(TEXT("tier"), Str)) D.Tier = FName(*Str);
		if (O->TryGetStringField(TEXT("behavior"), Str)) D.Behavior = FName(*Str);
		if (O->TryGetStringField(TEXT("archetype"), Str)) D.Archetype = FName(*Str);
		if (O->TryGetStringField(TEXT("element"), Str)) D.Element = FName(*Str);
		if (O->TryGetStringField(TEXT("difficulty"), Str)) D.Difficulty = FName(*Str);
		if (O->TryGetStringField(TEXT("utility"), Str)) D.Utility = FName(*Str);
		O->TryGetStringField(TEXT("role"), D.Role);

		// Health and damage default to the zone tier's starting numbers.
		const FString TierKey = FString::Printf(TEXT("enemies.%s"), *D.Tier.ToString());
		D.Health = FWRTuning::Get().Num(TierKey + TEXT(".health"), 70.f);
		D.Damage = FWRTuning::Get().Num(TierKey + TEXT(".damage"), 12.f);
		double Num = 0.0;
		if (O->TryGetNumberField(TEXT("health"), Num)) D.Health = Num;
		if (O->TryGetNumberField(TEXT("damage"), Num)) D.Damage = Num;
		if (O->TryGetNumberField(TEXT("speed"), Num)) D.Speed = Num;
		if (O->TryGetNumberField(TEXT("poise"), Num)) D.Poise = Num;
		if (O->TryGetNumberField(TEXT("stance"), Num)) D.Stance = Num;
		O->TryGetBoolField(TEXT("hyperarmor"), D.bHyperarmor);
		if (O->TryGetNumberField(TEXT("radius"), Num)) D.Radius = Num;
		if (O->TryGetNumberField(TEXT("halfHeight"), Num)) D.HalfHeight = Num;
		if (O->TryGetNumberField(TEXT("aggroRadius"), Num)) D.AggroRadius = Num;
		if (O->TryGetNumberField(TEXT("attackRange"), Num)) D.AttackRange = Num;
		if (O->TryGetNumberField(TEXT("rideSpeed"), Num)) D.RideSpeed = Num;
		O->TryGetBoolField(TEXT("mount"), D.bMount);
		// Mounts, breeding and bodies (cooks/build-taming.md).
		if (O->TryGetStringField(TEXT("mountKind"), Str)) D.MountKind = FName(*Str);
		if (O->TryGetStringField(TEXT("birth"), Str)) D.Birth = FName(*Str);
		if (O->TryGetStringField(TEXT("habitat"), Str)) D.Habitat = FName(*Str);
		if (O->TryGetStringField(TEXT("procBody"), Str)) D.ProcBody = FName(*Str);
		const TArray<TSharedPtr<FJsonValue>>* SeatArr = nullptr;
		if (O->TryGetArrayField(TEXT("seat"), SeatArr) && SeatArr->Num() == 2)
		{
			D.SeatFwd = (*SeatArr)[0]->AsNumber();
			D.SeatUp = (*SeatArr)[1]->AsNumber();
		}
		if (O->TryGetNumberField(TEXT("back"), Num)) D.Back = Num;
		if (O->TryGetNumberField(TEXT("carry"), Num)) D.Carry = Num;
		if (O->TryGetNumberField(TEXT("swimSpeed"), Num)) D.SwimSpeed = Num;
		if (O->TryGetNumberField(TEXT("landSpeed"), Num)) D.LandSpeed = Num;
		if (O->TryGetNumberField(TEXT("flySpeed"), Num)) D.FlySpeed = Num;
		if (O->TryGetNumberField(TEXT("diveDepth"), Num)) D.DiveDepth = Num;
		if (const TArray<TSharedPtr<FJsonValue>>* Band = nullptr; O->TryGetArrayField(TEXT("depthRange"), Band) && Band->Num() == 2)
		{
			D.DepthMin = (*Band)[0]->AsNumber();
			D.DepthMax = (*Band)[1]->AsNumber();
		}
		O->TryGetBoolField(TEXT("nest"), D.bNest);
		O->TryGetBoolField(TEXT("hearing"), D.bHearing);
		O->TryGetBoolField(TEXT("darkHunter"), D.bDarkHunter);

		const TArray<TSharedPtr<FJsonValue>>* Color = nullptr;
		if (O->TryGetArrayField(TEXT("color"), Color) && Color->Num() >= 3)
		{
			D.Color = FLinearColor((*Color)[0]->AsNumber(), (*Color)[1]->AsNumber(), (*Color)[2]->AsNumber());
		}
		D.Resists = ParseNames(O, TEXT("resists"));
		O->TryGetStringField(TEXT("mesh"), D.Mesh);
		if (O->TryGetNumberField(TEXT("meshYaw"), Num)) D.MeshYaw = Num;
		O->TryGetBoolField(TEXT("ownBody"), D.bOwnBody);
		if (O->TryGetNumberField(TEXT("meshScale"), Num)) D.MeshScale = Num;
		if (O->TryGetNumberField(TEXT("meshWiden"), Num)) D.MeshWiden = Num;
		if (O->TryGetNumberField(TEXT("glow"), Num)) D.Glow = Num;
		if (O->TryGetNumberField(TEXT("nightGlow"), Num)) D.NightGlow = Num;
		const TSharedPtr<FJsonObject>* Overlay = nullptr;
		if (O->TryGetObjectField(TEXT("overlay"), Overlay))
		{
			D.bOverlay = true;
			const TArray<TSharedPtr<FJsonValue>>* T = nullptr;
			if ((*Overlay)->TryGetArrayField(TEXT("tint"), T) && T->Num() >= 3) D.OverlayTint = FLinearColor(FColor(uint8((*T)[0]->AsNumber()), uint8((*T)[1]->AsNumber()), uint8((*T)[2]->AsNumber())));
			(*Overlay)->TryGetNumberField(TEXT("pale"), Num); D.OverlayPale = (*Overlay)->HasField(TEXT("pale")) ? Num : 0.f;
			D.OverlayDark = (*Overlay)->HasField(TEXT("dark")) ? (*Overlay)->GetNumberField(TEXT("dark")) : 0.f;
			D.OverlayBands = (*Overlay)->HasField(TEXT("bands")) ? (*Overlay)->GetNumberField(TEXT("bands")) : 0.f;
			D.OverlayGlowLine = (*Overlay)->HasField(TEXT("glowLine")) ? (*Overlay)->GetNumberField(TEXT("glowLine")) : 0.f;
		}
		O->TryGetBoolField(TEXT("portalOnly"), D.bPortalOnly);
		if (O->TryGetNumberField(TEXT("portalRank"), Num)) D.PortalRank = int32(Num);
		const TArray<TSharedPtr<FJsonValue>>* LegList = nullptr;
		if (O->TryGetArrayField(TEXT("legs"), LegList))
		{
			for (const TSharedPtr<FJsonValue>& Leg : *LegList)
			{
				for (const TSharedPtr<FJsonValue>& Bone : Leg->AsArray())
				{
					D.LegBones.Add(FName(*Bone->AsString()));
				}
			}
		}
		// Optional animation overrides (normally measured from the clips): paces in cm/s at play rate 1, where the
		// attack clip's strike lands (0..1), the bone the attack layer starts from.
		const TSharedPtr<FJsonObject>* PaceObj = nullptr;
		if (O->TryGetObjectField(TEXT("pace"), PaceObj))
		{
			if ((*PaceObj)->TryGetNumberField(TEXT("walk"), Num)) D.WalkPace = Num;
			if ((*PaceObj)->TryGetNumberField(TEXT("run"), Num)) D.RunPace = Num;
		}
		// Which way the walk and run clips go, where their feet mislead the measure: "filed" plays them as made, "backward"
		// reversed (Tools/footslide.ps1 tells: the wrong way slides the feet at about twice the body's speed).
		FString Way;
		if (O->TryGetStringField(TEXT("gaitWay"), Way)) D.GaitWay = Way == TEXT("filed") ? 1 : Way == TEXT("backward") ? -1 : 0;
		if (O->TryGetNumberField(TEXT("strikeAt"), Num)) D.StrikeAt = Num;
		O->TryGetBoolField(TEXT("ownWindup"), D.bOwnWindup);
		if (O->TryGetStringField(TEXT("animUpper"), Str)) D.AnimUpper = FName(*Str);
		const TSharedPtr<FJsonObject>* ShapeObj = nullptr;
		if (O->TryGetObjectField(TEXT("shape"), ShapeObj))
		{
			double V = 1.0;
			if ((*ShapeObj)->TryGetNumberField(TEXT("head"), V)) D.ShapeHead = FMath::Clamp(float(V), 0.4f, 2.f);
			if ((*ShapeObj)->TryGetNumberField(TEXT("neck"), V)) D.ShapeNeck = FMath::Clamp(float(V), 0.4f, 2.f);
			if ((*ShapeObj)->TryGetNumberField(TEXT("tail"), V)) D.ShapeTail = FMath::Clamp(float(V), 0.2f, 2.f);
			if ((*ShapeObj)->TryGetNumberField(TEXT("wings"), V)) D.ShapeWings = FMath::Clamp(float(V), 0.4f, 2.f);
		}
		const TSharedPtr<FJsonObject>* LiftObj = nullptr;
		if (O->TryGetObjectField(TEXT("poseLift"), LiftObj))
		{
			for (const TPair<FString, TSharedPtr<FJsonValue>>& L : (*LiftObj)->Values) D.PoseLift.Add({ FName(*L.Key), float(L.Value->AsNumber()) });
		}
		const TSharedPtr<FJsonObject>* AnimObj = nullptr;
		if (O->TryGetObjectField(TEXT("anims"), AnimObj))
		{
			for (const TPair<FString, TSharedPtr<FJsonValue>>& A : (*AnimObj)->Values) D.Anims.Add(FName(*A.Key), A.Value->AsString());
		}
		const TArray<TSharedPtr<FJsonValue>>* MatArr = nullptr;
		if (O->TryGetArrayField(TEXT("materials"), MatArr))
		{
			for (const TSharedPtr<FJsonValue>& M : *MatArr) D.Materials.Add(M->AsString());
		}
		D.TamingMethods = ParseNames(O, TEXT("taming"));
		D.Food = ParseNames(O, TEXT("food"));
		if (const TSharedPtr<FJsonObject>* FV = nullptr; O->TryGetObjectField(TEXT("foodValue"), FV))
		{
			for (const TPair<FString, TSharedPtr<FJsonValue>>& E : (*FV)->Values) D.FoodValues.Add(FName(*E.Key), float(E.Value->AsNumber()));
		}
		D.Products = ParseCounts(O, TEXT("products"));
		D.Attacks = ParseNames(O, TEXT("attacks"));
		D.Diet = O->TryGetStringField(TEXT("diet"), Str) ? FName(*Str)
			: D.Food.Contains(TEXT("raw_meat")) ? FName(TEXT("carnivore"))
			: D.Food.ContainsByPredicate([](const FName& F) { return F.ToString().EndsWith(TEXT("_ore")); }) ? FName(TEXT("lithovore"))
			: D.Food.Num() > 0 ? FName(TEXT("herbivore")) : NAME_None;
		D.Activity = O->TryGetStringField(TEXT("activity"), Str) ? FName(*Str) : FName(TEXT("any"));
		if (O->TryGetStringField(TEXT("biome"), Str)) D.Biome = FName(*Str);
		const TArray<TSharedPtr<FJsonValue>>* PackSizes = nullptr;
		if (O->TryGetArrayField(TEXT("pack"), PackSizes) && PackSizes->Num() == 2)
		{
			D.PackMin = FMath::Max(1, static_cast<int32>((*PackSizes)[0]->AsNumber()));
			D.PackMax = FMath::Max(D.PackMin, static_cast<int32>((*PackSizes)[1]->AsNumber()));
		}
		if (O->TryGetNumberField(TEXT("wanderChance"), Num)) D.WanderChance = Num;
		if (O->HasField(TEXT("loot")))
		{
			D.Loot = ParseCounts(O, TEXT("loot"));
		}
		else if (D.Archetype != TEXT("dummy"))
		{
			D.Loot = { { TEXT("raw_meat"), 2 }, { TEXT("hide"), 1 } };
		}
		D.ReadCombat(O);
		Defs.Add(D);
	}
	UE_LOG(LogWildreach, Log, TEXT("Loaded %d creature definitions"), Defs.Num());
}

// ---------------------------------------------------------------- creature

static APlayerState* FindPlayerByName(const UWorld* World, const FString& Name)
{
	const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
	if (GS)
	{
		for (APlayerState* P : GS->PlayerArray)
		{
			if (P && P->GetPlayerName() == Name) return P;
		}
	}
	return nullptr;
}

int32 AWRCreature::TameLimitFor(const APlayerState* PS)
{
	return FMath::RoundToInt(WRTune(TEXT("taming.tameLimit"), 2.f) + UWRLifeSkillsComponent::StatFor(PS, TEXT("extraTames")));
}

AWRCreature::AWRCreature(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	AbilitySystem = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystem"));
	AbilitySystem->SetIsReplicated(true);
	AbilitySystem->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);
	Attributes = CreateDefaultSubobject<UWRAttributeSet>(TEXT("Attributes"));

	AIControllerClass = AWRCreatureAI::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 400.f, 0.f);
	WeaponMesh->SetVisibility(false);

	// Used only while a player rides this creature.
	RideBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("RideBoom"));
	RideBoom->SetupAttachment(RootComponent);
	RideBoom->TargetArmLength = 600.f;
	RideBoom->SocketOffset = FVector(0.f, 0.f, 150.f);
	RideBoom->bUsePawnControlRotation = true;
	RideCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("RideCamera"));
	RideCamera->SetupAttachment(RideBoom, USpringArmComponent::SocketName);

	Skel = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Skel"));
	Skel->SetupAttachment(RootComponent);
	Skel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Skel->SetVisibility(false);
	Skel->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;

	GlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("GlowLight"));
	GlowLight->SetupAttachment(RootComponent);
	GlowLight->SetVisibility(false);
	GlowLight->SetIntensity(8000.f);
	GlowLight->SetAttenuationRadius(1500.f);
	GlowLight->SetLightColor(FLinearColor(1.f, 0.85f, 0.5f));
}

void AWRCreature::OnRep_PortalMark()
{
	// A fold's boss or warden glows in its rank's colour; the alpha is how bright (a doused mane goes dim).
	if (!GlowLight || GetNetMode() == NM_DedicatedServer) return;
	GlowLight->SetVisibility(PortalMark.A > 0);
	GlowLight->SetLightColor(FLinearColor(FColor(PortalMark.R, PortalMark.G, PortalMark.B)));
	GlowLight->SetIntensity(3000.f * PortalMark.A / 255.f);
	GlowLight->SetAttenuationRadius(FMath::Max(600.f, GetSimpleCollisionRadius() * 6.f));
}

void AWRCreature::OnRep_Great()
{
	if (!IsTamed()) SetActorScale3D(FVector(FMath::Clamp(Great, 0.5f, 3.f)));
}

void AWRCreature::MakeGuardian(float Health)
{
	if (!HasAuthority() || IsTamed()) return;
	PortalHealth = FMath::Max(1.f, Health);
	PortalDamage = 1.5f;
	Great = WRTune(TEXT("caves.guardianSize"), 1.35f);
	// (bigger about its middle: up by what it grew, or it stands in the floor)
	const float Up = GetSimpleCollisionHalfHeight() * (Great - 1.f);
	SetActorLocation(GetActorLocation() + FVector(0.f, 0.f, Up + 2.f), false, nullptr, ETeleportType::TeleportPhysics);
	OnRep_Great();
	RecomputeStats();
	SetHealthFraction(1.f);
}

AWRCreature* AWRCreature::SpawnCreature(UWorld* World, FName CreatureId, const FVector& Location, const FRotator& Rotation)
{
	const FWRCreatureDef* Def = FWRCreatureRegistry::Get().Find(CreatureId);
	if (!World || !Def)
	{
		UE_LOG(LogWildreach, Warning, TEXT("Unknown creature %s"), *CreatureId.ToString());
		return nullptr;
	}
	UClass* Class = Def->Archetype == TEXT("dummy") ? AWRTrainingDummy::StaticClass()
		: Def->Archetype == TEXT("boss") ? AWRBoss::StaticClass() : AWRCreature::StaticClass();
	const FTransform Transform(Rotation, Location + FVector(0.f, 0.f, FMath::Max(Def->HalfHeight, Def->Radius) + 5.f));
	AWRCreature* Creature = World->SpawnActorDeferred<AWRCreature>(Class, Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (Creature)
	{
		Creature->CreatureId = CreatureId;
		Creature->FinishSpawning(Transform);
	}
	return Creature;
}

void AWRCreature::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWRCreature, PartsBroken);
	DOREPLIFETIME(AWRCreature, CreatureId);
	DOREPLIFETIME(AWRCreature, PortalMark);
	DOREPLIFETIME(AWRCreature, Great);
	DOREPLIFETIME(AWRCreature, TamedBy);
	DOREPLIFETIME(AWRCreature, TameOrder);
	DOREPLIFETIME(AWRCreature, bTameAggressive);
	DOREPLIFETIME(AWRCreature, Torpor);
	DOREPLIFETIME(AWRCreature, MaxTorpor);
	DOREPLIFETIME(AWRCreature, TameProgress);
	DOREPLIFETIME(AWRCreature, TameEffectiveness);
	DOREPLIFETIME(AWRCreature, TameBonus);
	DOREPLIFETIME(AWRCreature, TameFoodCount);
	DOREPLIFETIME(AWRCreature, TameFoodItem);
	DOREPLIFETIME(AWRCreature, TameEta);
	DOREPLIFETIME(AWRCreature, TameFoodNeeded);
	DOREPLIFETIME(AWRCreature, MealLeft);
	DOREPLIFETIME(AWRCreature, WakeIn);
	DOREPLIFETIME(AWRCreature, bAsleep);
	DOREPLIFETIME(AWRCreature, AggroRep);
	DOREPLIFETIME(AWRCreature, MoodRep);
	DOREPLIFETIME(AWRCreature, WatchRep);
	DOREPLIFETIME(AWRCreature, Rider);
	DOREPLIFETIME(AWRCreature, BodyHitsLeft);
	DOREPLIFETIME(AWRCreature, TameRep);
	DOREPLIFETIME(AWRCreature, Cargo);
}

void AWRCreature::ApplyDef()
{
	const FWRCreatureDef* Def = GetDef();
	if (!Def)
	{
		return;
	}
	GetCapsuleComponent()->SetCapsuleSize(Def->Radius, Def->HalfHeight);
	GetCharacterMovement()->MaxWalkSpeed = Def->SwimSpeed > 0.f && Def->LandSpeed > 0.f ? Def->LandSpeed : Def->Speed;
	GetCharacterMovement()->MaxFlySpeed = Def->Speed;
	if (Def->SwimSpeed > 0.f)
	{
		// A swimmer (the Floeback): at home in the sea, floating with its back out of the water.
		GetCharacterMovement()->MaxSwimSpeed = Def->SwimSpeed * 0.5f;
		GetCharacterMovement()->Buoyancy = WRTune(TEXT("tame.swim.buoyancy"), 1.25f);
	}
	BaseBodyColor = Def->Color;
	SetBodyColor(Def->Color);

	// Glowing creatures without art (the wisp): an emissive sphere in their colour that lights its surroundings.
	if (Def->Glow > 0.f && Def->Mesh.IsEmpty() && GetNetMode() != NM_DedicatedServer)
	{
		UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		UMaterialInterface* GlowMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Creatures/M_Glow.M_Glow"));
		if (Sphere && GlowMat)
		{
			BodyMesh->SetStaticMesh(Sphere);
			BodyMaterial = BodyMesh->CreateDynamicMaterialInstance(0, GlowMat);
			BodyMaterial->SetScalarParameterValue(TEXT("Glow"), WRTune(TEXT("creatures.glowEmissive"), 2.f));  // brighter washes out to white
			SetBodyColor(Def->Color);
			FaceMarker->SetVisibility(false);
		}
		GlowLight->SetLightColor(Def->Color);
		GlowLight->SetIntensity(Def->Glow);
		GlowLight->SetAttenuationRadius(WRTune(TEXT("creatures.glowRadius"), 700.f));
		GlowLight->SetVisibility(true);
	}

	// A body built in code (the Floeback's seal body, WRSealBody): it draws and moves itself from the creature's state.
	if (!Def->ProcBody.IsNone() && GetNetMode() != NM_DedicatedServer)
	{
		RefreshTameLook();
	}
	// Real art: swap the placeholder shape for the skeletal mesh, fitted to the capsule with its feet on the ground.
	USkeletalMesh* ArtMesh = Def->Mesh.IsEmpty() ? nullptr : LoadObject<USkeletalMesh>(nullptr, *Def->Mesh);
	if (ArtMesh && GetNetMode() != NM_DedicatedServer)
	{
		Skel->SetSkeletalMesh(ArtMesh);
		for (int32 Slot = 0; Slot < Def->Materials.Num(); ++Slot)
		{
			if (UMaterialInterface* Mat = Def->Materials[Slot].IsEmpty() ? nullptr : LoadObject<UMaterialInterface>(nullptr, *Def->Materials[Slot]))
			{
				Skel->SetMaterial(Slot, Mat);
			}
		}
		// A portal boss on a shared rig: its own colouring laid over the texture.
		if (Def->bOverlay)
		{
			if (UMaterialInterface* Morph = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Creatures/M_TameMorph.M_TameMorph")))
			{
				UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Morph, this);
				M->SetVectorParameterValue(TEXT("Tint"), Def->OverlayTint);
				M->SetScalarParameterValue(TEXT("Pale"), Def->OverlayPale);
				M->SetScalarParameterValue(TEXT("Dark"), Def->OverlayDark);
				M->SetScalarParameterValue(TEXT("Bands"), Def->OverlayBands);
				M->SetScalarParameterValue(TEXT("GlowLine"), Def->OverlayGlowLine);
				Skel->SetOverlayMaterial(M);
			}
		}
		NightGlowMats.Reset();
		NightGlowNow = -1.f;
		for (int32 Slot = 0; Def->NightGlow > 0.f && Slot < Def->Materials.Num(); ++Slot)
		{
			if (UMaterialInstanceDynamic* M = Def->Materials[Slot].IsEmpty() ? nullptr : Skel->CreateDynamicMaterialInstance(Slot))
			{
				NightGlowMats.Add(M);
			}
		}
		const FBox Box = ArtMesh->GetBounds().GetBox();
		const float Height = FMath::Max(1.f, Box.Max.Z - Box.Min.Z);
		const float Scale = Def->HalfHeight * 2.f / Height * Def->MeshScale;
		// meshWiden stretches it side to side (a body the image model made too narrow), along the mesh's own side axis.
		const FVector MeshFwd = FRotator(0.f, -Def->MeshYaw, 0.f).RotateVector(FVector::ForwardVector);
		FVector Scale3D(Scale);
		(FMath::Abs(MeshFwd.X) >= FMath::Abs(MeshFwd.Y) ? Scale3D.Y : Scale3D.X) *= Def->MeshWiden;
		Skel->SetRelativeScale3D(Scale3D);
		// The engine grows a capsule whose half-height is under its radius, so stand on its real bottom.
		Skel->SetRelativeLocation(FVector(0.f, 0.f, -GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - Box.Min.Z * Scale));
		Skel->SetRelativeRotation(FRotator(0.f, Def->MeshYaw, 0.f));
		Skel->SetVisibility(true);
		BodyMesh->SetVisibility(false);
		FaceMarker->SetVisibility(false);
		AnimAssets.Reset();
		for (const TPair<FName, FString>& A : Def->Anims)
		{
			if (UAnimSequenceBase* Anim = LoadObject<UAnimSequenceBase>(nullptr, *A.Value)) AnimAssets.Add(A.Key, Anim);
		}
		// The layered animation instance (no animation blueprint), set up after the scale so it paces in cm.
		Skel->SetAnimInstanceClass(UWRAnimInstance::StaticClass());
		SetupCreatureAnim(*Def);
	}
}

namespace WRCreatureAnimDetail
{
	static TAutoConsoleVariable<int32> CVarFeetLog(TEXT("wr.CreatureFeetLog"), 0,
		TEXT("Testing: every half second, log how high each creature foot (ankle) stands over the ground traced under it (cm)"));

	UAnimSequenceBase* Clip(const TMap<FName, TObjectPtr<UAnimSequenceBase>>& Assets, FName Key)
	{
		const TObjectPtr<UAnimSequenceBase>* Found = Assets.Find(Key);
		return Found ? Found->Get() : nullptr;
	}

	/** Within this many cm of a local player's view (its footsteps are worth hearing). */
	bool NearLocalView(const AActor* Actor, float Range)
	{
		for (FConstPlayerControllerIterator It = Actor->GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			const APlayerController* PC = It->Get();
			if (PC && PC->IsLocalController() && PC->PlayerCameraManager
				&& FVector::DistSquared(PC->PlayerCameraManager->GetCameraLocation(), Actor->GetActorLocation()) < FMath::Square(Range))
			{
				return true;
			}
		}
		return false;
	}
}

UWRAnimInstance* AWRCreature::CreatureAnim() const
{
	return Cast<UWRAnimInstance>(Skel->GetAnimInstance());
}

void AWRCreature::SetupCreatureAnim(const FWRCreatureDef& Def)
{
	UWRAnimInstance* Anim = CreatureAnim();
	if (!Anim)
	{
		return;
	}
	using WRCreatureAnimDetail::Clip;
	Anim->ResetSetup();
	// Walk and run paced to the ground (measured from their feet unless creatures.json gives a pace), over the idle.
	TArray<FWRLocoClipDesc> Ground;
	UAnimSequenceBase* Walk = Clip(AnimAssets, TEXT("walk"));
	UAnimSequenceBase* Run = Clip(AnimAssets, TEXT("run"));
	if (Walk) Ground.Add({ Walk, 0.f, 0, Def.WalkPace, Def.GaitWay });
	if (Run && Run != Walk) Ground.Add({ Run, 0.f, 1, Def.RunPace, Def.GaitWay });
	Anim->AddLocoSet(TEXT("ground"), Clip(AnimAssets, TEXT("idle")), Ground);
	// Flyers in the air: a wing beat at its own rate (no feet to pace it by), hovering when slow.
	if (UAnimSequenceBase* Fly = Clip(AnimAssets, TEXT("fly")))
	{
		UAnimSequenceBase* Hover = Clip(AnimAssets, TEXT("hover"));
		Anim->AddLocoSet(TEXT("fly"), Hover ? Hover : Clip(AnimAssets, TEXT("idle")), { { Fly, 0.f, 0, -1.f } });
	}
	Anim->SetMeshForward(FRotator(0.f, -Def.MeshYaw, 0.f).RotateVector(FVector::ForwardVector));
	Anim->SetPoseLift(Def.PoseLift);
	// Attacks and flinches play from the neck up (a humanoid's spine), so one biting on the run keeps running.
	FName Upper = Def.AnimUpper;
	if (Upper.IsNone() && Skel->GetSkeletalMeshAsset())
	{
		const FReferenceSkeleton& Ref = Skel->GetSkeletalMeshAsset()->GetRefSkeleton();
		if (Ref.FindBoneIndex(TEXT("Spine")) != INDEX_NONE && Ref.FindBoneIndex(TEXT("LeftUpLeg")) != INDEX_NONE)
		{
			Upper = TEXT("Spine");  // a Mixamo humanoid
		}
		for (int32 Bone = 0; Bone < Ref.GetNum() && Upper.IsNone(); ++Bone)
		{
			if (Ref.GetBoneName(Bone).ToString().ToLower().Contains(TEXT("neck")))
			{
				Upper = Ref.GetBoneName(Bone);
			}
		}
	}
	Anim->SetUpperBody(Upper, {});
	// Generated skeletons (Tools/art/rig_quadruped.py, 4 or 6 legs), or a pack skeleton whose legs creatures.json names:
	// feet on uneven ground (TickCreatureFeet).
	FeetLegCm = 0.f;
	const USkeletalMesh* MeshAsset = Skel->GetSkeletalMeshAsset();
	if (MeshAsset && WRTune(TEXT("anim.creatureFeet.enabled"), 1.f) > 0.f)
	{
		const FReferenceSkeleton& Ref = MeshAsset->GetRefSkeleton();
		TArray<FWRCreatureLeg> Legs = UWRAnimInstance::FindCreatureLegs(Ref);
		if (Legs.Num() == 0 && Def.LegBones.Num() >= 12 && Def.LegBones.Num() % 3 == 0)
		{
			for (int32 i = 0; i + 2 < Def.LegBones.Num(); i += 3)
			{
				const FWRCreatureLeg L{ Def.LegBones[i], Def.LegBones[i + 1], Def.LegBones[i + 2] };
				const int32 U = Ref.FindBoneIndex(L.Upper), K = Ref.FindBoneIndex(L.Lower), F = Ref.FindBoneIndex(L.Foot);
				if (U == INDEX_NONE || K == INDEX_NONE || F == INDEX_NONE || Ref.GetParentIndex(K) != U || Ref.GetParentIndex(F) != K)
				{
					UE_LOG(LogWildreach, Warning, TEXT("Creature %s: legs %s / %s / %s aren't a chain on its skeleton: no feet on slopes"), *Def.Id.ToString(),
						*L.Upper.ToString(), *L.Lower.ToString(), *L.Foot.ToString());
					Legs.Reset();
					break;
				}
				Legs.Add(L);
			}
		}
		Anim->SetCreatureLegs(Legs);
		Anim->SetCreatureSpine(UWRAnimInstance::FindCreatureSpine(Ref));  // legless (a worm): its body lies on the ground
		const auto RefCS = [&Ref](int32 Bone)
		{
			FTransform Out = FTransform::Identity;
			for (int32 B = Bone; B != INDEX_NONE; B = Ref.GetParentIndex(B)) Out = Out * Ref.GetRefBonePose()[B];
			return Out.GetLocation();
		};
		for (const FWRCreatureLeg& Leg : Legs)
		{
			const FVector Hip = RefCS(Ref.FindBoneIndex(Leg.Upper)), Knee = RefCS(Ref.FindBoneIndex(Leg.Lower)), Ankle = RefCS(Ref.FindBoneIndex(Leg.Foot));
			FeetLegCm += float(FVector::Dist(Hip, Knee) + FVector::Dist(Knee, Ankle)) * float(Skel->GetRelativeScale3D().Z) / Legs.Num();
		}
	}
	// Each one starts its idle and its stride somewhere else, so a pack doesn't breathe and step in unison. Seeded by
	// where it came into the world: the same spawn gives the same start (side-by-side captures), packmates differ.
	if (WRTune(TEXT("anim.creatureRandomPhase"), 1.f) > 0.f)
	{
		// (The id by its text: an FName's own hash changes from run to run.)
		const FVector At = GetActorLocation();
		const FIntVector Spot(FMath::RoundToInt(At.X / 10.f), FMath::RoundToInt(At.Y / 10.f), FMath::RoundToInt(At.Z / 10.f));
		FRandomStream Random(int32(HashCombine(GetTypeHash(Spot), FCrc::StrCrc32(*Def.Id.ToString()))));
		const UAnimSequenceBase* Idle = Clip(AnimAssets, TEXT("idle"));
		const float LocoPhase = Random.FRand();
		Anim->SetStartPhase(LocoPhase, Random.FRand() * (Idle ? Idle->GetPlayLength() : 1.f));
	}
	OneShotUntil = 0.0;
	LastYaw = GetActorRotation().Yaw;
	SetupCreatureBody(Def);   // its body language (WRCreatureBody.cpp)
	UE_LOG(LogWildreach, Verbose, TEXT("Creature anim %s: walk %.0f run %.0f cm/s (moves at %.0f), attacks from %s"), *Def.Id.ToString(),
		Anim->LocoSpeed(TEXT("ground"), 0, 0.f), Anim->LocoSpeed(TEXT("ground"), 1, 0.f), Def.Speed, *Upper.ToString());
}

void AWRCreature::PlayCreatureOneShot(FName Key)
{
	UWRAnimInstance* Anim = CreatureAnim();
	UAnimSequenceBase* Clip = WRCreatureAnimDetail::Clip(AnimAssets, Key);
	if (Anim && Clip && ArtOn() && IsAlive())
	{
		OneShotUntil = GetWorld()->GetTimeSeconds() + Anim->PlayOneShot(Clip, EWRAnimLayer::Upper, 1.f);
	}
}

bool AWRCreature::ArtOn() const
{
	return Skel && (Skel->IsVisible() || (bRigUnseen && Skel->GetSkeletalMeshAsset()));
}

void AWRCreature::SetRigUnseen(bool bUnseen)
{
	if (!Skel || GetNetMode() == NM_DedicatedServer) return;
	bRigUnseen = bUnseen;
	Skel->SetVisibility(!bUnseen, false);
	// Never rendered, so its pose would never refresh: the parts on its bones would lie where the bones stood at spawn.
	// Every frame instead (only the Graveyard's few Risen hide their rig); the tick keeps it so.
	if (bUnseen) Skel->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	EarshotClock = 0.f;
}

void AWRCreature::TickCreatureAnim(float DeltaSeconds)
{
	UWRAnimInstance* Anim = CreatureAnim();
	if (!Anim || !ArtOn())
	{
		return;
	}
	const UCharacterMovementComponent* Move = GetCharacterMovement();
	const float Yaw = GetActorRotation().Yaw;
	const float YawRate = DeltaSeconds > 0.f ? FMath::Abs(FMath::FindDeltaAngleDegrees(LastYaw, Yaw)) / DeltaSeconds : 0.f;
	LastYaw = Yaw;
	const bool bAlive = IsAlive();
	FWRAnimInput& In = Anim->Input;
	In.Speed = bAlive ? GetVelocity().Size2D() : 0.f;
	In.Angle = 0.f;  // forward clips only: it faces where it goes
	In.ActorYaw = Yaw;
	In.bTurnInPlace = false;
	In.bGrounded = Move->IsMovingOnGround();
	In.Set = Move->IsFlying() && AnimAssets.Contains(TEXT("fly")) ? FName(TEXT("fly")) : FName(TEXT("ground"));
	// Turning on the spot, the feet step round (its turn rate x its radius) instead of spinning on still feet.
	const float Step = bAlive && In.Speed < 60.f ? FMath::DegreesToRadians(FMath::Min(YawRate, 360.f)) * GetSimpleCollisionRadius() * WRTune(TEXT("anim.creatureTurnStep"), 1.f) : 0.f;
	In.TurnStepSpeed = FMath::FInterpTo(In.TurnStepSpeed, Step, DeltaSeconds, 8.f);  // replicated turns arrive in steps
	In.IdleRate = bAsleep ? WRTune(TEXT("anim.sleepIdleRate"), 0.45f) : 1.f;  // slow breathing asleep
	// Within earshot the pose updates even unseen (its footsteps come from the foot phase); further off only when seen.
	EarshotClock -= DeltaSeconds;
	if (EarshotClock <= 0.f)
	{
		EarshotClock = 0.5f;
		Skel->VisibilityBasedAnimTickOption = bRigUnseen ? EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones
			: WRCreatureAnimDetail::NearLocalView(this, WRTune(TEXT("anim.footstepRange"), 3000.f))
			? EVisibilityBasedAnimTickOption::AlwaysTickPose : EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
		bFeetInRange = (Anim->GetCreatureLegs().Num() > 0 || Anim->GetCreatureSpine().Num() > 0) && WRCreatureAnimDetail::NearLocalView(this, WRTune(TEXT("anim.creatureFeet.range"), 6000.f));
	}
	// Courting and cuddling (cooks/cookpass-taming.md 3.11): while a pair's mating bar fills they stand face to face and
	// dip their heads to each other in turn (his on the beat, hers on the off-beat); a baby being cuddled nuzzles into
	// its tamer. Drawn on every machine from the replicated state as a head dip over its own clips (the pose lift).
	const bool bNuzzle = bAlive && IsTamed() && (TameRep.MateBar > 0.f || TameRep.bCuddled) && In.Speed < 40.f;
	NuzzleWeight = FMath::FInterpTo(NuzzleWeight, bNuzzle ? 1.f : 0.f, DeltaSeconds, 3.f);
	if (NuzzleWeight > 0.01f || bNuzzleLifted)
	{
		const FWRCreatureDef* Def = GetDef();
		TArray<TPair<FName, float>> Lift = Def ? Def->PoseLift : TArray<TPair<FName, float>>();
		const FName Head = HeadBone();
		if (NuzzleWeight > 0.01f && !Head.IsNone())
		{
			const float Beat = WRTune(TEXT("tame.breed.nuzzleBeat"), 2.f);
			const float Phase = float(GetWorld()->GetTimeSeconds()) * PI / FMath::Max(0.2f, Beat) + (TameRep.Sex == 2 ? PI : 0.f);
			const float Dip = WRTune(TEXT("tame.breed.nuzzleDip"), 22.f) * FMath::Max(0.f, FMath::Sin(Phase)) * NuzzleWeight;
			Lift.Add({ Head, -Dip });
		}
		Anim->SetPoseLift(Lift);
		bNuzzleLifted = NuzzleWeight > 0.01f;
	}
	// Its body language (head aim, flinch, pant, slump, moods, row gestures) while its pose updates.
	if (Skel->WasRecentlyRendered(0.5f) || Skel->VisibilityBasedAnimTickOption == EVisibilityBasedAnimTickOption::AlwaysTickPose || bRigUnseen)
	{
		TickCreatureBody(DeltaSeconds);
	}
	TickCreatureFeet(DeltaSeconds);
}

void AWRCreature::TickCreatureFeet(float DeltaSeconds)
{
	UWRAnimInstance* Anim = CreatureAnim();
	if (!Anim || (Anim->GetCreatureLegs().Num() == 0 && Anim->GetCreatureSpine().Num() == 0))
	{
		return;
	}
	const TArray<FWRCreatureLeg>& Legs = Anim->GetCreatureLegs();
	const TArray<FName>& Joints = Anim->GetCreatureSpine();  // a legless body: the ground under each joint
	const FWRTuning& T = FWRTuning::Get();
	FWRCreatureFeet& Feet = Anim->Input.Feet;
	FWRCreatureSpine& Spine = Anim->Input.Spine;
	const UCharacterMovementComponent* Move = GetCharacterMovement();
	const bool bAlive = IsAlive();
	// On: standing or walking on the ground near a local view. Dead: the body stays lying to the ground it fell on (the
	// samples stop), the legs let go of it so the death pose plays as made.
	const float BodyWas = Legs.Num() > 0 ? Feet.BodyAlpha : Spine.Alpha;
	const bool bOn = bAlive && bFeetInRange && Move->IsMovingOnGround();
	const float Rate = 1.f / FMath::Max(0.02f, T.Num(TEXT("anim.creatureFeet.fadeSeconds"), 0.25f));
	const auto Toward = [DeltaSeconds, Rate](float Value, float Goal)
	{
		return Value < Goal ? FMath::Min(Goal, Value + Rate * DeltaSeconds) : FMath::Max(Goal, Value - Rate * DeltaSeconds);
	};
	Feet.BodyAlpha = bAlive ? Toward(Feet.BodyAlpha, bOn ? 1.f : 0.f) : Feet.BodyAlpha;
	Feet.LegAlpha = Toward(Feet.LegAlpha, bOn ? 1.f : 0.f);
	Spine.Alpha = bAlive ? Toward(Spine.Alpha, bOn ? 1.f : 0.f) : Spine.Alpha;
	// Sampled only while its pose updates (seen, or within earshot), in range, alive.
	if (!bOn || (!Skel->WasRecentlyRendered(0.2f) && Skel->VisibilityBasedAnimTickOption != EVisibilityBasedAnimTickOption::AlwaysTickPose && !bRigUnseen))
	{
		return;
	}
	// Mesh space as fitted (a wind-up's rear-back moves the mesh: the ground stays where it is).
	const FTransform Fitted = bTelegraphPosed ? FTransform(SkelBaseRotation, SkelBaseLocation, Skel->GetRelativeScale3D()) : Skel->GetRelativeTransform();
	const FTransform Base = Fitted * GetActorTransform();
	const FVector Bottom = GetActorLocation() - FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	const float Steep = FMath::Tan(FMath::DegreesToRadians(T.Num(TEXT("anim.creatureFeet.maxPitch"), 30.f) + 10.f));
	const float Leg = FMath::Max(FeetLegCm, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	// Eased toward each new sample (a step onto a ledge doesn't snap), at once when it was off before.
	const float Ease = BodyWas <= 0.f ? 1.f : 1.f - FMath::Exp(-T.Num(TEXT("anim.creatureFeet.smoothing"), 18.f) * DeltaSeconds);
	FCollisionQueryParams Query(SCENE_QUERY_STAT(WRCreatureFeet), false, this);
	FCollisionObjectQueryParams Floors(ECC_WorldStatic);
	Floors.AddObjectTypesToQuery(ECC_WorldDynamic);
	// wr.CreatureFeetLog 1 (testing): each ankle's height over its ground / that ground against the capsule's bottom.
	FeetLogClock -= DeltaSeconds;
	const bool bLog = WRCreatureAnimDetail::CVarFeetLog.GetValueOnGameThread() > 0 && FeetLogClock <= 0.f;
	FString Over;
	for (int32 i = 0; i < Legs.Num() && i < FWRCreatureFeet::MaxLegs; ++i)
	{
		const FVector At = Skel->GetSocketLocation(Legs[i].Foot);
		// Deep enough for the steepest slope it tilts to, out as far as this foot is from its middle.
		const float Span = Leg + float(FVector::Dist2D(At, GetActorLocation())) * Steep;
		FVector Ground(At.X, At.Y, Bottom.Z), Normal = FVector::UpVector;
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByObjectType(Hit, FVector(At.X, At.Y, Bottom.Z + Span), FVector(At.X, At.Y, Bottom.Z - Span), Floors, Query))
		{
			Ground = Hit.ImpactPoint;
			Normal = Hit.ImpactNormal;
		}
		const FVector LocalGround = Base.InverseTransformPosition(Ground);
		const FVector LocalNormal = Base.InverseTransformVectorNoScale(Normal).GetSafeNormal();
		Feet.Ground[i] = FMath::Lerp(Feet.Ground[i], float(LocalGround.Z), Ease);
		Feet.Normal[i] = FMath::Lerp(Feet.Normal[i], LocalNormal, Ease).GetSafeNormal();
		Feet.At[i] = FVector2D(Base.InverseTransformPosition(At));
		if (bLog)
		{
			Over += FString::Printf(TEXT(" %s %+.1f/%+.0f"), *Legs[i].Foot.ToString().Left(2), At.Z - Ground.Z, Ground.Z - Bottom.Z);
				// What a foot found well off the capsule's floor (12-08: the Glass Empress's middle feet stood on something
				// 75-120 cm up that went along with her on the flat stage).
				if (FMath::Abs(Ground.Z - Bottom.Z) > 20.f && Hit.GetComponent())
				{
					Over += FString::Printf(TEXT(" [%s.%s]"), *GetNameSafe(Hit.GetActor()), *Hit.GetComponent()->GetName());
				}
		}
	}
	for (int32 i = 0; i < Joints.Num() && i < FWRCreatureSpine::MaxJoints; ++i)
	{
		const FVector At = Skel->GetSocketLocation(Joints[i]);
		const float Span = Leg + float(FVector::Dist2D(At, GetActorLocation())) * Steep;
		FVector Ground(At.X, At.Y, Bottom.Z);
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByObjectType(Hit, FVector(At.X, At.Y, Bottom.Z + Span), FVector(At.X, At.Y, Bottom.Z - Span), Floors, Query))
		{
			Ground = Hit.ImpactPoint;
		}
		Spine.Ground[i] = FMath::Lerp(Spine.Ground[i], float(Base.InverseTransformPosition(Ground).Z), Ease);
		if (bLog)
		{
			Over += FString::Printf(TEXT(" %s %+.0f"), *Joints[i].ToString(), Ground.Z - Bottom.Z);
		}
	}
	if (bLog)
	{
		FeetLogClock = 0.5f;
		UE_LOG(LogWildreach, Log, TEXT("FEET %s speed %.0f body %.2f legs %.2f, ankle over ground / ground cm:%s"), *GetName(), GetVelocity().Size2D(),
			Legs.Num() > 0 ? Feet.BodyAlpha : Spine.Alpha, Feet.LegAlpha, *Over);
	}
}

FVector AWRCreature::MouthLocation() const
{
	// The jaw's hinge is the back of the mouth; without a jaw, the head's joint.
	if (ArtOn() && Skel->GetSkeletalMeshAsset())
	{
		for (const TCHAR* Bone : { TEXT("jaw"), TEXT("head") })
		{
			if (Skel->GetBoneIndex(Bone) != INDEX_NONE)
			{
				return Skel->GetBoneLocation(Bone);
			}
		}
	}
	return GetActorLocation() + FVector(0.f, 0.f, GetSimpleCollisionHalfHeight() * 0.5f) + GetActorForwardVector() * GetSimpleCollisionRadius();
}

void AWRCreature::OnSwingVisual(EWRSwingKind Kind, float Duration)
{
	StartTelegraph(Kind, Duration);  // art or placeholder body alike
	UWRAnimInstance* Anim = CreatureAnim();
	if (!ArtOn() || !Anim)
	{
		return;
	}
	// Creatures with several attack clips (attack, attack2, attack3) take them in turn.
	static const FName Keys[] = { TEXT("attack"), TEXT("attack2"), TEXT("attack3") };
	int32 Count = 0;
	while (Count < 3 && AnimAssets.Contains(Keys[Count])) ++Count;
	UAnimSequenceBase* Clip = WRCreatureAnimDetail::Clip(AnimAssets, Keys[Count > 0 ? AttackVariant++ % Count : 0]);
	if (!Clip)
	{
		return;
	}
	// When the damage lands, in seconds from the swing's start (the server's timing for each move).
	const TCHAR* Move = TEXT("heavy");
	float Hit = Duration - 0.2f;  // a boss's attack resolves 0.2 s before its swing ends
	switch (Kind)
	{
	case EWRSwingKind::Bite:   Move = TEXT("bite");   Hit = Duration - WRTune(TEXT("creature.biteTiming.active"), 0.15f); break;  // sweeps after its windup
	case EWRSwingKind::Snap:   Move = TEXT("snap");   Hit = WRTune(TEXT("anim.creatureAttack.snap.hit"), 0.12f); break;     // at running prey: at once
	case EWRSwingKind::Lunge:  Move = TEXT("lunge");  Hit = Duration + WRTune(TEXT("anim.creatureAttack.lunge.hit"), 0.25f); break;   // mid-leap
	case EWRSwingKind::Charge: Move = TEXT("charge"); Hit = Duration + WRTune(TEXT("anim.creatureAttack.charge.hit"), 0.5f); break;  // into the run
	case EWRSwingKind::Stomp:  Move = TEXT("stomp");  Hit = Duration; break;
	case EWRSwingKind::Spit:   Move = TEXT("spit");   Hit = Duration; break;
	case EWRSwingKind::Strike: Move = TEXT("strike"); Hit = Duration; break;  // an attack row: wind-up + hold, then the strike
	default: break;
	}
	Hit = FMath::Max(Hit, 0.05f);
	const FWRCreatureDef* Def = GetDef();
	const float Strike = Clip->GetPlayLength() * (Def && Def->StrikeAt > 0.f ? Def->StrikeAt : Anim->StrikeFraction(Clip));
	// Each move can have its own pace (a slow heavy stomp, a quick spit); otherwise the clip is fitted so its strike
	// lands with the damage. Too slow to get there in time, it starts partway in; too quick, it holds its first frame.
	float Rate = FWRTuning::Get().Num(FString::Printf(TEXT("anim.creatureAttack.%s.rate"), Move), 0.f);
	Rate = FMath::Clamp(Rate > 0.f ? Rate : Strike / Hit, WRTune(TEXT("anim.creatureAttackMinRate"), 0.4f), WRTune(TEXT("anim.creatureAttackMaxRate"), 2.5f));
	const float Start = FMath::Max(0.f, Strike - Rate * Hit);
	const float Delay = FMath::Max(0.f, Hit - (Strike - Start) / Rate);
	OneShotUntil = GetWorld()->GetTimeSeconds() + Anim->PlayOneShot(Clip, EWRAnimLayer::Upper, Rate, Start, Delay);
}

namespace WRTelegraphDetail
{
	/** Seconds from a swing's start to the moment its move lands (its wind-up), by kind; 0 = nothing to telegraph. */
	float WindupOf(EWRSwingKind Kind, float Duration)
	{
		switch (Kind)
		{
		case EWRSwingKind::Bite: return Duration - WRTune(TEXT("creature.biteTiming.active"), 0.15f);  // it sweeps after its wind-up
		case EWRSwingKind::Lunge:
		case EWRSwingKind::Charge:
		case EWRSwingKind::Stomp:
		case EWRSwingKind::Spit:
		case EWRSwingKind::Strike: return Duration;  // the move starts as its wind-up ends
		case EWRSwingKind::Heavy:
		case EWRSwingKind::WeaponArt: return Duration - 0.2f;  // a boss's attack resolves 0.2 s before its swing ends
		default: return 0.f;  // a snap at running prey lands at once (prey can't block or dodge)
		}
	}

	const TCHAR* MoveOf(EWRSwingKind Kind)
	{
		switch (Kind)
		{
		case EWRSwingKind::Bite: return TEXT("bite");
		case EWRSwingKind::Lunge: return TEXT("lunge");
		case EWRSwingKind::Charge: return TEXT("charge");
		case EWRSwingKind::Stomp: return TEXT("stomp");
		case EWRSwingKind::Spit: return TEXT("spit");
		case EWRSwingKind::Strike: return TEXT("strike");
		default: return TEXT("heavy");
		}
	}
}

void AWRCreature::StartTelegraph(EWRSwingKind Kind, float Duration)
{
	const float Windup = WRTelegraphDetail::WindupOf(Kind, Duration);
	// A creature just arriving on this machine replays its last swing: that's not a new attack.
	if (GetNetMode() == NM_DedicatedServer || Windup < 0.05f || !IsAlive() || GetGameTimeSinceCreation() < 0.5f
		|| WRTune(TEXT("telegraph.enabled"), 1.f) <= 0.f)
	{
		return;
	}
	EndTelegraph();  // a new swing takes over from one still fading
	const double Now = GetWorld()->GetTimeSeconds();
	TelegraphStart = Now;
	TelegraphStrike = Now + Windup;
	TelegraphMove = FName(WRTelegraphDetail::MoveOf(Kind));

	// The glow: an overlay drawn over its own materials (the art, or the placeholder shape).
	UMeshComponent* GlowOn = Skel->IsVisible() ? static_cast<UMeshComponent*>(Skel.Get()) : static_cast<UMeshComponent*>(BodyMesh.Get());
	if (!TelegraphGlow)
	{
		if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FX/M_WindupGlow.M_WindupGlow")))
		{
			TelegraphGlow = UMaterialInstanceDynamic::Create(Base, this);
		}
	}
	if (TelegraphGlow && GlowOn && GlowOn->IsVisible() && WRTune(TEXT("telegraph.glow"), 5.f) > 0.f)  // glow 0: the pose and growl warn alone
	{
		// One warning colour for every creature (sRGB in tuning), so the cue is learned once.
		const FColor C(uint8(WRTune(TEXT("telegraph.color.r"), 255.f)), uint8(WRTune(TEXT("telegraph.color.g"), 60.f)), uint8(WRTune(TEXT("telegraph.color.b"), 20.f)));
		TelegraphGlow->SetVectorParameterValue(TEXT("Color"), FLinearColor(C));
		TelegraphGlow->SetScalarParameterValue(TEXT("Wash"), WRTune(TEXT("telegraph.wash"), 0.35f));
		UMaterialInterface* Covered = GlowOn->GetOverlayMaterial();
		TelegraphCovered = Covered != TelegraphGlow ? Covered : nullptr;
		GlowOn->SetOverlayMaterial(TelegraphGlow);
		TelegraphMesh = GlowOn;
	}
	// The rear-back moves the fitted art (bosses keep to their own big clips, and so does a creature whose clip rears
	// on its own: tipping a long worm back would sink its tail into the ground).
	const FWRCreatureDef* Def = GetDef();
	if (ArtOn() && Def && Def->Archetype != TEXT("boss") && !Def->bOwnWindup)
	{
		SkelBaseLocation = Skel->GetRelativeLocation();
		SkelBaseRotation = Skel->GetRelativeRotation();
		bTelegraphPosed = true;
	}
	WRSound::PlayOn(this, TEXT("creature.windup"));
	TickTelegraph();
	UE_LOG(LogWildreach, Verbose, TEXT("TELEGRAPH %s %s wind-up %.2f s"), *GetName(), *TelegraphMove.ToString(), Windup);
}

void AWRCreature::TickTelegraph()
{
	if (TelegraphStart < 0.0)
	{
		return;
	}
	const FWRTuning& T = FWRTuning::Get();
	const double Now = GetWorld()->GetTimeSeconds();
	const float Windup = FMath::Max(0.05f, float(TelegraphStrike - TelegraphStart));
	const float Release = FMath::Max(0.05f, T.Num(TEXT("telegraph.releaseSeconds"), 0.2f));
	// Over once the move has landed, or if it's cut short (staggered by a parry, frozen, knocked out, dead).
	if (Now > TelegraphStrike + Release || !IsAlive() || HasTag(WRTags::Status_Staggered) || HasTag(WRTags::Status_Frozen) || HasTag(WRTags::Status_Unconscious))
	{
		EndTelegraph();
		return;
	}
	float Glow = 0.f, Pose = 0.f;
	if (Now <= TelegraphStrike)
	{
		const float A = float(Now - TelegraphStart) / Windup;
		// A flash as it starts (catches the eye), then building to its brightest just before the move.
		const float Flash = FMath::Max(0.f, 1.f - float(Now - TelegraphStart) / T.Num(TEXT("telegraph.flashSeconds"), 0.12f));
		Glow = FMath::Max(FMath::Lerp(T.Num(TEXT("telegraph.startGlow"), 0.7f), 1.f, A * A), Flash);
		// Reared back by telegraph.poseBy of the wind-up (eased), then held, coiled, until the move.
		Pose = 1.f - FMath::Square(1.f - FMath::Min(1.f, A / FMath::Max(0.1f, T.Num(TEXT("telegraph.poseBy"), 0.6f))));
	}
	else
	{
		// The move: the glow goes out and the body springs forward past rest, then settles.
		const float U = float(Now - TelegraphStrike) / Release;
		Glow = FMath::Square(1.f - U);
		Pose = (1.f - U) * (1.f - 2.2f * U);
	}
	if (TelegraphGlow)
	{
		TelegraphGlow->SetScalarParameterValue(TEXT("Glow"), Glow * T.Num(TEXT("telegraph.glow"), 5.f));
		TelegraphGlow->SetScalarParameterValue(TEXT("Opacity"), Glow * T.Num(TEXT("telegraph.opacity"), 0.75f));
	}
	if (bTelegraphPosed)
	{
		// Nose up pivots on the hind feet (rearing), head down on the front ones (a charge lowering its horns); back and
		// sink shift the weight (fractions of its radius / half height).
		const FString Key = FString::Printf(TEXT("telegraph.%s."), *TelegraphMove.ToString());
		const float R = GetCapsuleComponent()->GetScaledCapsuleRadius();
		const float HH = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		const float Pitch = T.Num(Key + TEXT("pitch"), 0.f) * Pose;
		const FVector Pivot(Pitch >= 0.f ? -R : R, 0.f, -HH);
		const FQuat Q(FRotator(Pitch, 0.f, 0.f));
		const FVector Shift(-T.Num(Key + TEXT("back"), 0.f) * R, 0.f, -T.Num(Key + TEXT("sink"), 0.f) * HH);
		Skel->SetRelativeLocationAndRotation(Pivot + Q.RotateVector(SkelBaseLocation - Pivot) + Shift * Pose, Q * FQuat(SkelBaseRotation));
	}
}

void AWRCreature::EndTelegraph()
{
	if (TelegraphMesh)
	{
		// Back to what the glow covered (its own colouring, a tame's mutations), not to nothing: clearing it wiped those
		// looks after a creature's first attack.
		TelegraphMesh->SetOverlayMaterial(TelegraphCovered);
		TelegraphMesh = nullptr;
		TelegraphCovered = nullptr;
	}
	if (bTelegraphPosed)
	{
		Skel->SetRelativeLocationAndRotation(SkelBaseLocation, SkelBaseRotation);
		bTelegraphPosed = false;
	}
	TelegraphStart = TelegraphStrike = -1.0;
}

void AWRCreature::TickNightGlow()
{
	const FWRCreatureDef* Def = GetDef();
	if (NightGlowMats.Num() == 0 || !Def)
	{
		return;
	}
	// Lit as the daylight goes and out again at dawn; the eyes go dark when it dies.
	const AWRGameState* State = AWRGameState::Get(this);
	const float Target = IsAlive() ? Def->NightGlow * (1.f - (State ? State->GetDaylight() : 1.f)) : 0.f;
	if (FMath::Abs(Target - NightGlowNow) < 0.02f)
	{
		return;
	}
	NightGlowNow = Target;
	for (UMaterialInstanceDynamic* M : NightGlowMats)
	{
		M->SetScalarParameterValue(TEXT("GlowStrength"), Target);
	}
}

void AWRCreature::OnHitVisual(EWRHitResult Result)
{
	if (SealBody) SealBody->Flinch();   // the Floeback's body built in code jerks from the blow
	if (Result == EWRHitResult::Hit) KickFlinch();   // every landed blow moves the body away from it (WRCreatureBody.cpp)
	// A flinch when the blow broke its poise (it shudders otherwise), unless it's mid-attack or broken (or dying: the
	// death takes over).
	UWRAnimInstance* Anim = CreatureAnim();
	UAnimSequenceBase* Clip = WRCreatureAnimDetail::Clip(AnimAssets, TEXT("hit"));
	if (Anim && Clip && ArtOn() && Result == EWRHitResult::Hit && WRFx::ReactionOf(HitFlagsShown) > 0 && IsAlive()
		&& GetWorld()->GetTimeSeconds() >= OneShotUntil && !bStanceBrokenShown)
	{
		OneShotUntil = GetWorld()->GetTimeSeconds() + Anim->PlayOneShot(Clip, EWRAnimLayer::Upper, 1.f);
	}
}

FName AWRCreature::HeadBone() const
{
	const USkinnedAsset* Asset = Skel ? Skel->GetSkinnedAsset() : nullptr;
	if (!Asset)
	{
		return NAME_None;
	}
	// The head (whatever the rig calls it: Head, head, BARGHEST_-Head, MOUNTAIN_DRAGON_-Head...), not its end bone.
	const FReferenceSkeleton& Ref = Asset->GetRefSkeleton();
	for (int32 i = 0; i < Ref.GetNum(); ++i)
	{
		const FString Name = Ref.GetBoneName(i).ToString();
		if (Name.Contains(TEXT("head")) && !Name.Contains(TEXT("end")) && !Name.Contains(TEXT("nub")) && !Name.Contains(TEXT("top")))
		{
			return Ref.GetBoneName(i);
		}
	}
	return NAME_None;
}

void AWRCreature::OnStanceBreakVisual(bool bBroken)
{
	if (GetNetMode() == NM_DedicatedServer || bStanceBrokenShown == bBroken)
	{
		return;
	}
	bStanceBrokenShown = bBroken;
	UWRAnimInstance* Anim = CreatureAnim();
	if (bBroken && IsAlive())
	{
		// Its recoil, slowed and held at the end for the whole break; the slump settles over it (TickStanceSlump).
		if (UAnimSequenceBase* Clip = WRCreatureAnimDetail::Clip(AnimAssets, TEXT("hit")); Anim && Clip && ArtOn())
		{
			Anim->PlayOneShot(Clip, EWRAnimLayer::Upper, WRTune(TEXT("stance.recoilRate"), 0.6f), 0.f, 0.f, true);
			OneShotUntil = GetWorld()->GetTimeSeconds() + 60.0;
		}
		const FName Head = HeadBone();
		const FVector At = Head.IsNone() || !ArtOn() ? GetActorLocation() + FVector(0.f, 0.f, GetSimpleCollisionHalfHeight() * 0.6f) + GetActorForwardVector() * GetSimpleCollisionRadius() * 0.8f
			: Skel->GetSocketLocation(Head);
		WRFx::SpawnAt(this, TEXT("stance.break"), At, GetActorForwardVector().Rotation(), FMath::Clamp(GetSimpleCollisionRadius() / 80.f, 0.7f, 2.5f));
		WRSound::PlayAt(this, TEXT("stance.break"), At);
		WRSound::Voice(this, TEXT("hurt"));
		// The gold weak-point mark (colour law: gold is yours to strike) on the head, where the crit lands.
		if (!CritMark)
		{
			CritMark = ArtOn() && !Head.IsNone() ? WRFx::Attach(Skel, TEXT("crit.mark"), Head, FMath::Clamp(GetSimpleCollisionRadius() / 70.f, 0.8f, 2.4f))
				: WRFx::Attach(GetRootComponent(), TEXT("crit.mark"), NAME_None, 1.f);
			if (CritMark && (Head.IsNone() || !ArtOn()))
			{
				CritMark->SetRelativeLocation(FVector(GetSimpleCollisionRadius() * 0.8f, 0.f, GetSimpleCollisionHalfHeight() * 0.6f));
			}
		}
	}
	else
	{
		if (CritMark)
		{
			WRFx::Stop(CritMark);
			CritMark = nullptr;
		}
		if (Anim && IsAlive())
		{
			Anim->StopOneShot(EWRAnimLayer::Upper);
			OneShotUntil = 0.0;
		}
	}
}

void AWRCreature::TickStanceSlump(float DeltaSeconds)
{
	const FWRTuning& T = FWRTuning::Get();
	const float Target = bStanceBrokenShown && IsAlive() ? 1.f : 0.f;
	if (SlumpAlpha <= 0.f && Target <= 0.f)
	{
		return;
	}
	if (!bSlumpBase)
	{
		SlumpBaseLocation = Skel->GetRelativeLocation();
		SlumpBaseRotation = Skel->GetRelativeRotation();
		bSlumpBase = true;
	}
	SlumpAlpha = FMath::FInterpConstantTo(SlumpAlpha, Target, DeltaSeconds, 1.f / FMath::Max(0.05f, T.Num(TEXT("stance.slump.seconds"), 0.3f)));
	// Head down on the front feet and a little lower (the weight gone out of it); eased so it settles, not snaps.
	const float A = FMath::InterpEaseInOut(0.f, 1.f, SlumpAlpha, 2.f);
	const float R = GetCapsuleComponent()->GetScaledCapsuleRadius();
	const float HH = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const float Pitch = T.Num(TEXT("stance.slump.pitch"), -8.f) * A;
	const FVector Pivot(R, 0.f, -HH);
	const FQuat Q(FRotator(Pitch, 0.f, 0.f));
	const FVector Sink(0.f, 0.f, -T.Num(TEXT("stance.slump.sink"), 0.06f) * HH * A);
	Skel->SetRelativeLocationAndRotation(Pivot + Q.RotateVector(SlumpBaseLocation - Pivot) + Sink, Q * FQuat(SlumpBaseRotation));
	if (SlumpAlpha <= 0.f)
	{
		Skel->SetRelativeLocationAndRotation(SlumpBaseLocation, SlumpBaseRotation);
		bSlumpBase = false;
	}
}

void AWRCreature::OnDeathVisual()
{
	if (SealBody) SealBody->Die();   // rolls onto its side
	if (CritMark)
	{
		WRFx::Stop(CritMark);
		CritMark = nullptr;
	}
	UWRAnimInstance* Anim = CreatureAnim();
	if (ArtOn() && Anim)
	{
		bDeathShown = true;  // a body that comes into view later shows it from OnRep_Body (WRCarcass.cpp)
		Anim->PlayOneShot(WRCreatureAnimDetail::Clip(AnimAssets, TEXT("death")), EWRAnimLayer::Full, 1.f, 0.f, 0.f, true);
		OneShotUntil = 1.0e12;  // stay down
	}
}

// ---------------------------------------------------------------- test control (dev commands, Tools\creaturevideo.ps1)

void AWRCreature::TestDrive(float Yaw, float Seconds, float SpeedScale)
{
	TestFace(Yaw);
	TestMode = 2;
	TestScale = FMath::Clamp(SpeedScale, 0.f, 1.f);
	TestDriveUntil = GetWorld()->GetTimeSeconds() + FMath::Max(0.f, Seconds);
}

void AWRCreature::TestFace(float Yaw)
{
	TestMode = 1;
	TestYaw = FRotator::NormalizeAxis(Yaw);
	SetAsleep(false);
	SetAggroTarget(nullptr);
	HuntTarget = nullptr;
	SpeedBoost = 1.f;
}

bool AWRCreature::TestAttack()
{
	if (!IsAlive() || !AbilitySystem)
	{
		return false;
	}
	// Standing where it is, facing the way it faces (the bite commits to its controller's aim as it starts).
	TestFace(GetActorRotation().Yaw);
	if (AController* Brain = GetController())
	{
		Brain->SetControlRotation(FRotator(0.f, TestYaw, 0.f));
	}
	return AbilitySystem->TryActivateAbilityByClass(UWRGA_Bite::StaticClass());
}

void AWRCreature::TestFlinch()
{
	if (IsAlive())
	{
		MulticastTestFlinch();
	}
}

void AWRCreature::MulticastTestFlinch_Implementation()
{
	HitFlagsShown = WRFx::WithReaction(0, 2);
	OnHitVisual(EWRHitResult::Hit);
	WRSound::Voice(this, TEXT("hurt"));
}

void AWRCreature::TickTestControl(float DeltaSeconds)
{
	SpeedBoost = 1.f;
	if (TestMode == 2 && GetWorld()->GetTimeSeconds() < TestDriveUntil)
	{
		AddMovementInput(FRotator(0.f, TestYaw, 0.f).Vector(), TestScale);
		return;
	}
	// Driven far enough, or told to stand: it stops and turns on the spot (its legs step round) to face TestYaw. Mid-bite
	// the ability holds its facing.
	TestMode = 1;
	if (!HasTag(WRTags::State_Attacking) && FMath::Abs(FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, TestYaw)) > 0.05f)
	{
		SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), FRotator(0.f, TestYaw, 0.f), DeltaSeconds, GetCharacterMovement()->RotationRate.Yaw));
	}
}

void AWRCreature::AddMovementInput(FVector WorldDirection, float ScaleValue, bool bForce)
{
	const FWRCreatureDef* Def = GetDef();
	if (HasAuthority() && !Rider.IsValid() && Def && Def->Archetype != TEXT("boss") && !GetCharacterMovement()->IsFlying()
		&& WRTune(TEXT("anim.creatureArcTurns"), 1.f) > 0.f && !WorldDirection.IsNearlyZero())
	{
		// The way it walks may lead its facing by only so much, so a change of direction becomes a curve (its facing
		// turns at RotationRate) rather than a slide sideways while the body spins.
		const FVector Facing = GetActorForwardVector().GetSafeNormal2D();
		const FVector Want = WorldDirection.GetSafeNormal2D();
		const float Turn = FMath::RadiansToDegrees(FMath::Atan2(FVector::CrossProduct(Facing, Want).Z, FVector::DotProduct(Facing, Want)));
		const float Lead = WRTune(TEXT("anim.creatureLeadDegrees"), 60.f);
		if (!Facing.IsNearlyZero() && FMath::Abs(Turn) > Lead)
		{
			WorldDirection = Facing.RotateAngleAxis(FMath::Sign(Turn) * Lead, FVector::UpVector) * WorldDirection.Size();
			if (FMath::Abs(Turn) > WRTune(TEXT("anim.creatureSpinAngle"), 110.f) && GetVelocity().Size2D() < Def->Speed * 0.3f)
			{
				ScaleValue *= WRTune(TEXT("anim.creatureSpinCreep"), 0.15f);  // nearly stopped, facing well away: turn on the spot first
			}
		}
	}
	// Wades in the shallows but never walks off into the sea (on the server, and a rider's client so it predicts the same).
	// (A swimmer, the Floeback, is at home in it.)
	const FWRCreatureDef* MoveDef = GetDef();
	// A swamp wader (Mudhulk 2.5 m, Mirestrider 1.4 m) walks the bottom up to its own depth instead (WRSwampCreatures).
	FVector Waded;
	if ((HasAuthority() || IsLocallyControlled()) && !GetCharacterMovement()->IsFlying() && FWRSwampAI::Wade(this, WorldDirection, Waded))
	{
		WorldDirection = Waded;
	}
	else if ((HasAuthority() || IsLocallyControlled()) && !GetCharacterMovement()->IsFlying() && !(MoveDef && MoveDef->SwimSpeed > 0.f))
	{
		if (const UWRWaterSubsystem* Water = UWRWaterSubsystem::Get(this))
		{
			WorldDirection = Water->KeepOutOfDeepWater(this, WorldDirection);
		}
	}
	Super::AddMovementInput(WorldDirection, ScaleValue, bForce);
}

void AWRCreature::OnRep_CreatureId()
{
	ApplyDef();
}

void AWRCreature::OnRep_Tamed()
{
	const FWRCreatureDef* Def = GetDef();
	GlowLight->SetVisibility(Def && ((IsTamed() && Def->Utility == TEXT("light")) || (Def->Glow > 0.f && Def->Mesh.IsEmpty())));
}

void AWRCreature::BeginPlay()
{
	Skel->PrimaryComponentTick.AddPrerequisite(this, PrimaryActorTick);  // animate from this frame's movement
	ApplyDef();
	Super::BeginPlay();
	Home = GetActorLocation();
	AbilitySystem->InitAbilityActorInfo(this, this);
	OnRep_Tamed();

	const FWRCreatureDef* Def = GetDef();
	if (!HasAuthority() || !Def)
	{
		return;
	}
	// The world's creature difficulty: wild ones (a tame goes back to its own numbers, ApplyTameBonus). Bosses: AWRBoss.
	const float Difficulty = FMath::Max(0.1f, WRTune(TEXT("server.creatureDifficulty"), 1.f));
	InitVitals(Def->Health * Difficulty, 100.f, Def->Poise);
	MaxTorpor = Def->Health * WRTune(TEXT("taming.torporPerHealth"), 1.f);
	HungryAt = GetWorld()->GetTimeSeconds() + FMath::FRand() * WRTune(TEXT("creatureAI.huntIntervalMinutes"), 5.f) * 60.f;
	// Its level and stats (cooks/build-taming.md 2.1): a hatchling or a loaded tame gets its own genes right after.
	if (!Genes.bValid && !IsTamed())
	{
		RollWildGenes();
	}
	Weapon.FlatDamage = Def->Damage * Difficulty * PortalDamage;
	if (PortalMark.A > 0) OnRep_PortalMark();
	if (Def->Damage > 0.f)
	{
		GrantAbility(UWRGA_Bite::StaticClass());
	}
	for (const FName& Resist : Def->Resists)
	{
		const FGameplayTag Tag = Resist == TEXT("lava") ? WRTags::Resist_Lava : Resist == TEXT("ice") ? WRTags::Resist_Ice : FGameplayTag();
		if (Tag.IsValid())
		{
			AbilitySystem->AddLooseGameplayTag(Tag, 1, EGameplayTagReplicationState::TagOnly);
		}
	}
	// A Storm peaks creature's body state and look (WRStormCreatures).
	UWRStormBody::Attach(this);
	// A Swamp creature's body state and look (WRSwampCreatures).
	UWRSwampBody::Attach(this);
	// A Corrupted wasteland creature's body state and look (WRVoidCreatures).
	UWRVoidBody::Attach(this);
	// An Ancient forest creature's body state and look (WRForestCreatures).
	UWRForestBody::Attach(this);
	// A Graveyard creature's body state and look (WRGraveCreatures).
	UWRGraveBody::Attach(this);
	// A Crystal caves creature's body state and look (WRCrystalCreatures).
	UWRCrystalBody::Attach(this);
	// A Fungal caverns creature's body state and look (WRFungalCreatures).
	UWRFungalBody::Attach(this);
	// A Sky islands creature's body state and look (WRSkyCreatures).
	UWRSkyBody::Attach(this);
	// An Ocean creature's body state and code-built look (WROceanCreatures).
	UWROceanBody::Attach(this);
	// A desert creature's body state and look (WRDesertCreatures): the Dunejaw's dive, the grip, the false head...
	UWRDesertBody::Attach(this);
}

void AWRCreature::FollowPack(const FVector2D& PackAt, const FVector2D& Heading)
{
	Home = FVector(PackAt.X, PackAt.Y, GetActorLocation().Z);
	PackHeading = Heading;
}

float AWRCreature::GetHealthFraction() const
{
	const UWRAttributeSet* A = GetAttributes();
	return A ? A->GetHealth() / FMath::Max(1.f, A->GetMaxHealth()) : 1.f;
}

void AWRCreature::SetHealthFraction(float Fraction)
{
	if (const UWRAttributeSet* A = GetAttributes())
	{
		AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetHealthAttribute(), A->GetMaxHealth() * FMath::Clamp(Fraction, 0.01f, 1.f));
	}
}

bool AWRCreature::IsUnconscious() const
{
	return HasTag(WRTags::Status_Unconscious);
}

bool AWRCreature::IsHostileTo(const AWRCharacterBase* Other) const
{
	if (!Other || Other == this)
	{
		return false;
	}
	const FString OtherOwner = Other->GetTameOwner();
	const APlayerState* OtherPS = Other->GetPlayerState();
	// A stronghold's hounds (WRStronghold): its garrison and its other hounds are their pack.
	if (const FName Hold = FWRStrongholds::HoldOf(this); !Hold.IsNone() && FWRStrongholds::HoldOf(Other) == Hold)
	{
		return false;
	}
	if (!IsTamed())
	{
		// Wild: hostile to survivors and tames; other wild creatures only in a hunt (predator and prey fight each other).
		if (Other->IsCreature() && OtherOwner.IsEmpty())
		{
			const AWRCreature* OtherCreature = Cast<AWRCreature>(Other);
			return OtherCreature && (HuntTarget.Get() == OtherCreature || OtherCreature->HuntTarget.Get() == this);
		}
		return true;
	}
	// Tamed: fights for its owner (and never against the owner's clan or their tames).
	if (OtherPS && FWRSocialRules::CanShare(TamedBy, OtherPS->GetPlayerName())) return false;
	if (!OtherOwner.IsEmpty() && FWRSocialRules::CanShare(TamedBy, OtherOwner)) return false;
	return true;
}

FString AWRCreature::GetDisplayLabel() const
{
	const FWRCreatureDef* Def = GetDef();
	// Its level (cooks/build-taming.md 2.1): wild level, plus its bond once tamed; a baby says so.
	const int32 Level = TameRep.WildLevel + (IsTamed() ? TameRep.Bond : 0);
	// A named tame: "Ember · Cinderfang · Lv 24" (its owner's name in front for everyone else's eyes; cooks/cookpass-taming.md 3.4).
	FString Species = Def ? Def->Name : GetName();
	// A lair's guardian: "Great Rimeclaw" ("The Great Hush", not "Great The Hush").
	if (Great > 1.f && !IsTamed()) Species = Species.StartsWith(TEXT("The ")) ? TEXT("The Great ") + Species.Mid(4) : TEXT("Great ") + Species;
	const FString Called = IsTamed() && !TameRep.Name.IsEmpty() ? TameRep.Name + TEXT(" · ") + Species : Species;
	const FString Name = Called + (IsTamed() && IsBaby() ? TEXT(" (baby)") : TEXT("")) + (Level > 0 ? FString::Printf(TEXT(" · Lv %d"), Level) : FString())
		+ (IsTamed() && TameRep.bSoulDown ? TEXT(" (down)") : TEXT(""));
	return IsTamed() ? FString::Printf(TEXT("%s's %s"), *TamedBy, *Name) : bAsleep ? Name + TEXT(" (asleep)") : Name;
}

void AWRCreature::NotifyAttackedBy(AActor* Attacker)
{
	LastHitAt = GetWorld()->GetTimeSeconds();
	if (bAsleep || !IsTamed())
	{
		WokenUntil = LastHitAt + WRTune(TEXT("creatureAI.wokenSeconds"), 30.f);
		SetAsleep(false);
	}
	// Anything you hit fights back, unless it's a passive grazer (they run).
	const FWRCreatureDef* Def = GetDef();
	if (!IsTamed() && Def && Def->Behavior != TEXT("passive") && !AggroTarget.IsValid())
	{
		AggroTarget = Attacker;
	}
	if (!IsTamed() && Def && Def->Behavior == TEXT("neutral") && Spawner.IsValid())
	{
		// Neutral herds defend each other.
		Spawner->AlertPack(Attacker);
	}
	// Pulling (combat.md 2.18.4): a thrown stone or an arrow from range brings the one it hit, and the packmates close
	// to it that can see it happen; the rest of the pack stays put. The player's tool for taking a pack apart.
	if (!IsTamed() && Def && Def->Behavior == TEXT("aggressive") && Attacker
		&& FVector::Dist(Attacker->GetActorLocation(), GetActorLocation()) > WRTune(TEXT("creatureAI.pullRange"), 600.f))
	{
		const float Alert = WRTune(TEXT("creatureAI.pullAlertRadius"), 600.f);
		for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
		{
			if (*It == this || It->IsTamed() || !It->IsAlive() || It->GetAggroTarget() || It->Spawner != Spawner
				|| FVector::Dist(It->GetActorLocation(), GetActorLocation()) > Alert)
			{
				continue;
			}
			FHitResult Block;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(WRPullSight), false, *It);
			Q.AddIgnoredActor(this);
			if (!GetWorld()->LineTraceSingleByChannel(Block, It->GetActorLocation(), GetActorLocation(), ECC_Visibility, Q))
			{
				It->SetAggroTarget(Attacker);
			}
		}
	}
	// Grazers bolt from whatever hurt them (wild ones; the hunt they were part of is over).
	if (!IsTamed() && Def && Def->Behavior == TEXT("passive") && !IsUnconscious())
	{
		StartFleeing(Attacker, TEXT("attacked"));
	}
	// Hitting a knocked-out creature (even with tranq ammo) costs taming effectiveness: feed it narcotics instead.
	if (IsUnconscious() && !IsTamed())
	{
		TameEffectiveness = FMath::Max(0.f, TameEffectiveness - WRTune(TEXT("taming.effectivenessPerHit"), 0.06f));
	}
	bCalm = false;
}

bool AWRCreature::IsHungry() const
{
	return GetWorld()->GetTimeSeconds() >= HungryAt && GetWorld()->GetTimeSeconds() >= EatingUntil;
}

bool AWRCreature::IsEating() const
{
	return GetWorld()->GetTimeSeconds() < EatingUntil;
}

bool AWRCreature::IsFleeing() const
{
	return GetWorld()->GetTimeSeconds() < FleeUntil;
}

bool AWRCreature::CanBoltAgain() const
{
	return GetWorld()->GetTimeSeconds() > FleeUntil + WRTune(TEXT("creatureAI.preyRestSeconds"), 4.f);
}

bool AWRCreature::RecentPackLoss() const
{
	return GetWorld()->GetTimeSeconds() - PackLossAt < WRTune(TEXT("creatureAI.packLossSeconds"), 15.f);
}

float AWRCreature::SinceHit() const
{
	return static_cast<float>(GetWorld()->GetTimeSeconds() - LastHitAt);
}

bool AWRCreature::WasWokenRecently() const
{
	return GetWorld()->GetTimeSeconds() < WokenUntil;
}

void AWRCreature::StartFleeing(AActor* From, const TCHAR* Why)
{
	const FWRCreatureDef* Def = GetDef();
	if (!HasAuthority() || !Def || IsTamed() || Def->Archetype == TEXT("boss") || Def->Archetype == TEXT("dummy") || Def->Role == TEXT("minion"))
	{
		return;
	}
	const bool bWas = IsFleeing();
	FleeUntil = GetWorld()->GetTimeSeconds() + WRTune(TEXT("creatureAI.fleeSeconds"), 8.f);
	FleeFrom = From;
	AggroTarget = nullptr;
	HuntTarget = nullptr;
	SetAsleep(false);
	if (!bWas)
	{
		const UWRAttributeSet* A = GetAttributes();
		UE_LOG(LogWildreach, Log, TEXT("AI %s flees from %s (%s, %.0f%% health)"), *GetName(), *GetNameSafe(From), Why,
			A ? 100.f * A->GetHealth() / FMath::Max(1.f, A->GetMaxHealth()) : 0.f);
		// A grazer's flight is the herd's (cookpass-creatures 3.2): its packmates close by bolt a beat after it, each a
		// little apart, from the same threat.
		HerdFleeAt = -1.0;
		if (Def->Behavior == TEXT("passive") && Spawner.IsValid())
		{
			const float Radius = WRTune(TEXT("creatureAI.wary.herdRadius"), 2500.f);
			const double Now = GetWorld()->GetTimeSeconds();
			for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
			{
				AWRCreature* Mate = *It;
				if (Mate != this && Mate->Spawner == Spawner && Mate->IsAlive() && !Mate->IsTamed() && !Mate->IsFleeing() && Mate->HerdFleeAt < 0.0
					&& FVector::Dist(Mate->GetActorLocation(), GetActorLocation()) < Radius)
				{
					Mate->HerdFleeAt = Now + FMath::FRandRange(WRTune(TEXT("creatureAI.wary.herdDelayMin"), 0.15f), WRTune(TEXT("creatureAI.wary.herdDelayMax"), 0.6f));
					Mate->HerdFleeFrom = From;
				}
			}
		}
	}
	SetMood(EWRCreatureMood::Flee, From);
}

void AWRCreature::NotePackLoss()
{
	PackLossAt = GetWorld()->GetTimeSeconds();
}

void AWRCreature::Ate(AWRCreature* Prey)
{
	const float Now = GetWorld()->GetTimeSeconds();
	EatingUntil = Now + WRTune(TEXT("creatureAI.eatSeconds"), 8.f);
	HungryAt = EatingUntil + WRTune(TEXT("creatureAI.huntIntervalMinutes"), 5.f) * 60.f * FMath::FRandRange(0.75f, 1.25f);
	HuntTarget = nullptr;
	AggroTarget = nullptr;
	UE_LOG(LogWildreach, Log, TEXT("AI %s eats the %s it killed"), *GetName(), *GetNameSafe(Prey));
}

void AWRCreature::HuntFailed()
{
	if (HuntTarget.IsValid())
	{
		UE_LOG(LogWildreach, Log, TEXT("AI %s (%s) gives up on %s, %.0f m from its pack or home, %.0f m from the prey"), *GetName(), *CreatureId.ToString(), *GetNameSafe(HuntTarget.Get()),
			FVector::Dist(GetActorLocation(), Home) / 100.f, FVector::Dist(GetActorLocation(), HuntTarget->GetActorLocation()) / 100.f);
	}
	HuntTarget = nullptr;
	HungryAt = GetWorld()->GetTimeSeconds() + WRTune(TEXT("creatureAI.huntRetrySeconds"), 45.f);
}

void AWRCreature::SetAsleep(bool bSleep)
{
	if (bAsleep != bSleep && HasAuthority())
	{
		bAsleep = bSleep;
		UE_LOG(LogWildreach, Log, TEXT("AI %s %s"), *GetName(), bSleep ? TEXT("falls asleep") : TEXT("wakes up"));
	}
}

void AWRCreature::AddTorpor(float Amount)
{
	const FWRCreatureDef* Def = GetDef();
	if (!HasAuthority() || IsTamed() || !Def || Great > 1.f || !Def->CanTameBy(TEXT("knockout_feed")) || Amount <= 0.f)
	{
		return;
	}
	Torpor = FMath::Min(MaxTorpor, Torpor + Amount);
	if (Torpor >= MaxTorpor && !IsUnconscious())
	{
		if (TameProgress <= 0.f)
		{
			TameEffectiveness = 1.f;  // a fresh knockout starts a fresh tame
		}
		Status->ApplyStatus(WRTags::Status_Unconscious, 100000.f);
		AbilitySystem->CancelAllAbilities();
		AggroTarget = nullptr;
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		UE_LOG(LogWildreach, Log, TEXT("TAME %s knocked out"), *GetName());
	}
}

bool AWRCreature::TryPathMagic(const FWRHit& Hit)
{
	const FWRCreatureDef* Def = GetDef();
	const AWRCharacterBase* Attacker = Cast<AWRCharacterBase>(Hit.Instigator);
	const APlayerState* PS = Attacker ? Attacker->GetPlayerState() : nullptr;
	// (The Mossmaul's path magic is the Nature path's hold-Interact calm, not an element hit: WRForestCreatures; the
	// Prismback's the Arcane path's held ward, WRCrystalCreatures.)
	if (!HasAuthority() || IsTamed() || !Def || !PS || Great > 1.f || !Def->CanTameBy(TEXT("path_magic")) || Hit.PathId.IsNone() || Hit.PathId != Def->Element || FWRForestAI::OwnsPathMagic(this) || CreatureId == TEXT("prismback"))
	{
		return false;
	}
	// Your path's element calms a creature of the same element.
	TamerName = PS->GetPlayerName();
	bCalm = true;
	AggroTarget = nullptr;
	FedUntil = GetWorld()->GetTimeSeconds() + 15.f;
	TameProgress = FMath::Min(1.f, TameProgress + WRTune(TEXT("taming.pathMagicPerHit"), 0.08f));
	UE_LOG(LogWildreach, Log, TEXT("TAME %s calmed by %s's path magic (%.0f%%)"), *GetName(), *TamerName, TameProgress * 100.f);
	if (TameProgress >= 1.f)
	{
		CompleteTame(TamerName);
	}
	return true;
}

FString AWRCreature::Feed(AWRPlayerController* Player)
{
	AWRPlayerState* PS = Player ? Player->GetPlayerState<AWRPlayerState>() : nullptr;
	const FWRCreatureDef* Def = GetDef();
	if (!PS || !Def || !HasAuthority() || IsTamed())
	{
		return TEXT("can't feed that");
	}
	// The Murkjaw blood rite (WRSwampCreatures): a Blood walker bleeds into its jaws first; after it, it's fed as usual.
	if (FString Rite; FWRSwampAI::Feed(this, Player, Rite))
	{
		return Rite;
	}
	// The Mossmaul's path-magic calm (WRForestCreatures): a Nature walker's hand on its moss, held 4 s.
	if (FString Calm; FWRForestAI::TryPathTame(this, Player, Calm))
	{
		return Calm;
	}
	// The Prismback's path-magic ward (WRCrystalCreatures): an Arcane walker's hand on its plates, held 4 s.
	if (FString Ward; FWRCrystalAI::TryPathTame(this, Player, Ward))
	{
		return Ward;
	}
	// The Sporestalker's calm (the Spore path, WRSporePath): a Spore walker's hand on its crest, held 4 s.
	if (FString Calm; WRSporePath::TryPathTame(this, Player, Calm))
	{
		return Calm;
	}
	// The Reefjaw's path-magic calm (the Tide path, WROceanCreatures), the Wavecharger's egg out of a sleeping male's pouch.
	if (FString Calm; FWROceanAI::TryPathTame(this, Player, Calm) || FWROceanAI::TryStealEgg(this, Player, Calm))
	{
		return Calm;
	}
	// A wild Wellfrog in its clay: squeezed for a drink, and it lives (WRDesertCreatures).
	if (FString Drink; FWRDesertAI::TrySqueeze(this, Player, Drink))
	{
		return Drink;
	}
	const bool bKnockout = Def->CanTameBy(TEXT("knockout_feed")) && IsUnconscious();
	const bool bOffer = Def->CanTameBy(TEXT("offer_food")) && !AggroTarget.IsValid();
	if (!bKnockout && !bOffer)
	{
		if (Def->CanTameBy(TEXT("knockout_feed"))) return FString::Printf(TEXT("Knock the %s out first (heavy hits, frost, torpor darts)"), *Def->Name);
		if (Def->CanTameBy(TEXT("steal_egg"))) return FString::Printf(TEXT("%s are tamed from eggs: steal one from a nest"), *Def->Name);
		if (Def->CanTameBy(TEXT("path_magic"))) return TEXT("Calm it with your path's element");
		return TEXT("It won't take food from you right now");
	}
	if (CountTames(GetWorld(), PS->GetPlayerName()) >= TameLimitFor(PS))
	{
		return TEXT("You can't keep any more tames");
	}
	// The best food you carry: kibble, then what it eats.
	TArray<FName> Foods = { FName(TEXT("kibble")) };
	Foods.Append(Def->Food);
	FName FoodUsed;
	for (const FName& Food : Foods)
	{
		if (FoodValue(Food) > 0.f && PS->GetInventory()->CountOf(Food) > 0) { FoodUsed = Food; break; }
	}
	if (FoodUsed.IsNone())
	{
		return FString::Printf(TEXT("%s eats %s (or kibble)"), *Def->Name, Def->Food.Num() > 0 ? *Def->Food[0].ToString() : TEXT("nothing you have"));
	}
	if (bKnockout)
	{
		return GiveTameFood(Player, FoodUsed);
	}
	// A calm creature takes it from your hand and keeps taming while it eats; kibble lasts twice as long.
	PS->GetInventory()->RemoveItem(FoodUsed, 1);
	TamerName = PS->GetPlayerName();
	TamerSpeed = 1.f + UWRLifeSkillsComponent::StatFor(PS, TEXT("tamingSpeed"));
	UWRLifeSkillsComponent::Award(PS, TEXT("taming"), TEXT("feed"), 5.f);
	bCalm = true;
	MealValue = 1.f;
	FedUntil = GetWorld()->GetTimeSeconds() + WRTune(TEXT("taming.secondsPerFood"), 30.f) * FoodValue(FoodUsed);
	const FWRItemDef* UsedDef = FWRItemRegistry::Get().Find(FoodUsed);
	return FString::Printf(TEXT("Fed %s: taming %.0f%% (needs %.0f s fed)"), UsedDef ? *UsedDef->Name : *FoodUsed.ToString(), TameProgress * 100.f, Def->TameSeconds());
}

float AWRCreature::FoodValue(FName Item) const
{
	const FWRCreatureDef* Def = GetDef();
	return Def ? Def->FoodValue(Item) : 0.f;
}

FString AWRCreature::GiveTameFood(AWRPlayerController* Player, FName Item)
{
	AWRPlayerState* PS = Player ? Player->GetPlayerState<AWRPlayerState>() : nullptr;
	const FWRCreatureDef* Def = GetDef();
	if (!PS || !Def || !HasAuthority() || IsTamed() || !Def->CanTameBy(TEXT("knockout_feed")) || !IsUnconscious())
	{
		return TEXT("Knock it out first");
	}
	if (CountTames(GetWorld(), PS->GetPlayerName()) >= TameLimitFor(PS))
	{
		return TEXT("You can't keep any more tames");
	}
	const FWRItemDef* Food = FWRItemRegistry::Get().Find(Item);
	const FString FoodName = Food ? Food->Name : Item.ToString();
	if (FoodValue(Item) <= 0.f)
	{
		return FString::Printf(TEXT("%s won't eat %s"), *Def->Name, *FoodName);
	}
	int32 Stashed = 0;
	for (const TPair<FName, int32>& Kept : TameStash)
	{
		Stashed += Kept.Value;
	}
	const int32 Room = FMath::RoundToInt(WRTune(TEXT("taming.stashMax"), 50.f)) - Stashed;
	const int32 Count = FMath::Min(PS->GetInventory()->CountOf(Item), Room);
	if (Count <= 0)
	{
		return Room <= 0 ? TEXT("Its food stash is full") : FString::Printf(TEXT("You have no %s"), *FoodName);
	}
	PS->GetInventory()->RemoveItem(Item, Count);
	TameStash.FindOrAdd(Item) += Count;
	TamerName = PS->GetPlayerName();
	TamerSpeed = 1.f + UWRLifeSkillsComponent::StatFor(PS, TEXT("tamingSpeed"));
	UWRLifeSkillsComponent::Award(PS, TEXT("taming"), TEXT("feed"), 5.f);
	UpdateTameForecast();
	UE_LOG(LogWildreach, Log, TEXT("TAME %s given %d %s by %s (%d in its stash)"), *GetName(), Count, *Item.ToString(), *TamerName, TameFoodCount);
	return FString::Printf(TEXT("Gave %d %s: %d food in its stash, taming %.0f%%, %s"), Count, *FoodName, TameFoodCount, TameProgress * 100.f,
		TameEta >= 0.f ? *FString::Printf(TEXT("tamed in ~%.0f s if it stays under"), TameEta) : *FString::Printf(TEXT("needs %d more"), TameFoodNeeded));
}

FString AWRCreature::GiveNarcotic(AWRPlayerController* Player)
{
	AWRPlayerState* PS = Player ? Player->GetPlayerState<AWRPlayerState>() : nullptr;
	if (!PS || !HasAuthority() || IsTamed() || !IsUnconscious())
	{
		return TEXT("Only a knocked-out creature takes narcotics");
	}
	if (PS->GetInventory()->CountOf(TEXT("narcotic")) < 1)
	{
		return TEXT("You have no narcotic (alchemy table: berries + raw meat)");
	}
	PS->GetInventory()->RemoveItem(TEXT("narcotic"), 1);
	Torpor = FMath::Min(MaxTorpor, Torpor + MaxTorpor * WRTune(TEXT("taming.narcoticTorpor"), 0.3f));
	UE_LOG(LogWildreach, Log, TEXT("TAME %s given a narcotic: torpor %.0f/%.0f"), *GetName(), Torpor, MaxTorpor);
	return FString::Printf(TEXT("Narcotic: torpor %.0f/%.0f"), Torpor, MaxTorpor);
}

void AWRCreature::UpdateTameForecast()
{
	const FWRCreatureDef* Def = GetDef();
	const float Seconds = Def ? FMath::Max(1.f, Def->TameSeconds()) : 1.f;
	const float PerFood = WRTune(TEXT("taming.secondsPerFood"), 30.f);
	const float Now = GetWorld()->GetTimeSeconds();
	MealLeft = FMath::Max(0.f, FedUntil - Now);
	const float Drain = MaxTorpor * WRTune(TEXT("taming.unconsciousTorporDecay"), 0.004f);
	WakeIn = Drain > 0.f ? Torpor / Drain : 0.f;
	// Meals still to come, best first (that's the order it eats them).
	TArray<TPair<float, int32>> Meals;
	TameFoodCount = 0;
	TameFoodItem = NAME_None;
	float BestValue = 0.f;
	for (const TPair<FName, int32>& Kept : TameStash)
	{
		const float Value = FoodValue(Kept.Key);
		Meals.Add({ Value, Kept.Value });
		TameFoodCount += Kept.Value;
		if (Value > BestValue)
		{
			BestValue = Value;
			TameFoodItem = Kept.Key;
		}
	}
	Meals.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key > B.Key; });
	const float Rate = TamerSpeed / Seconds;  // progress per second per unit of food value
	float Left = 1.f - TameProgress - MealLeft * MealValue * Rate;
	float Eta = Left <= 0.f ? (1.f - TameProgress) / FMath::Max(KINDA_SMALL_NUMBER, MealValue * Rate) : MealLeft;
	for (const TPair<float, int32>& Meal : Meals)
	{
		for (int32 i = 0; i < Meal.Value && Left > 0.f; ++i)
		{
			const float Gain = Meal.Key * PerFood * Rate;
			Eta += Left >= Gain ? PerFood : PerFood * Left / Gain;
			Left -= Gain;
		}
	}
	TameEta = Left <= 0.f ? Eta : -1.f;
	const FName Next = !TameFoodItem.IsNone() ? TameFoodItem : (Def && Def->Food.Num() > 0 ? Def->Food[0] : NAME_None);
	const float NextGain = FoodValue(Next) * PerFood * Rate;
	TameFoodNeeded = Left > 0.f && NextGain > 0.f ? FMath::CeilToInt(Left / NextGain) : 0;
	if (TameFoodItem.IsNone())
	{
		TameFoodItem = Next;  // what to bring
	}
}

int32 AWRCreature::CountTames(const UWorld* World, const FString& PlayerName)
{
	int32 N = 0;
	for (TActorIterator<AWRCreature> It(World); It; ++It)
	{
		N += It->TamedBy == PlayerName && It->IsAlive() && !WRNecro::IsRaised(*It) && !WRSporePath::IsSummon(*It) ? 1 : 0;   // a raised minion is never a tame
	}
	return N;
}

void AWRCreature::CompleteTame(const FString& PlayerName, bool bTamed)
{
	if (bTamed && TamedBy.IsEmpty() && !PlayerName.IsEmpty()) { WRWorld::OnTamed(this, PlayerName); WRDeeds::OnTamed(this, PlayerName); }   // quests (Áilu's patient hand); achievements
	TamedBy = PlayerName;
	TameOrder = EWRTameOrder::Follow;
	TameProgress = 1.f;
	Torpor = 0.f;
	AggroTarget = nullptr;
	Status->ClearStatus(WRTags::Status_Unconscious);
	ApplyTameBonus(TameEffectiveness * WRTune(TEXT("taming.bonusAtFull"), 0.5f));
	TameStash.Reset();
	TameFoodCount = 0;
	TameEta = -1.f;
	OnRep_Tamed();
	if (!Genes.bValid) RollWildGenes();
	TameRep.Hunger = 100.f;
	TameRep.FlyStamina = WRTune(TEXT("tame.fly.stamina"), 300.f);
	CareSlice = -1;
	RecomputeStats();
	OnRep_TameRep();
	if (bTamed)
	{
		UWRLifeSkillsComponent::Award(FindPlayerByName(GetWorld(), PlayerName), TEXT("taming"), TEXT("tame"), 100.f);
	}
	if (Spawner.IsValid())
	{
		// No longer part of the wild pack; the spawner will replace it.
		OnCreatureDied.Broadcast(this);
		Spawner = nullptr;
	}
	UE_LOG(LogWildreach, Log, TEXT("TAME %s tamed by %s (effectiveness %.0f%%: +%.0f%% health and bite)"), *GetName(), *PlayerName, TameEffectiveness * 100.f, TameBonus * 100.f);
}

void AWRCreature::ApplyTameBonus(float Bonus)
{
	const FWRCreatureDef* Def = GetDef();
	if (!HasAuthority() || !Def)
	{
		return;
	}
	TameBonus = FMath::Max(0.f, Bonus);
	// Health, bite, stamina and the rest from its genes, bond, tree and growth too (WRTaming).
	RecomputeStats();
}

FString AWRCreature::Order(AWRPlayerController* Player, const FString& Command)
{
	const AWRPlayerState* PS = Player ? Player->GetPlayerState<AWRPlayerState>() : nullptr;
	if (!PS || TamedBy != PS->GetPlayerName())
	{
		return TEXT("not your tame");
	}
	if (Command == TEXT("siege"))
	{
		// Break that (the tame wheel's own order): the building under its owner's crosshair (cooks/build-server-raids.md 2.7).
		const AWRCharacterBase* OwnerBody = Cast<AWRCharacterBase>(Player->GetPawn());
		AWRBuildPiece* Piece = OwnerBody ? FWRRaiding::PieceInSights(OwnerBody, WRTune(TEXT("raiding.tames.sightCm"), 6000.f)) : nullptr;
		FString Why;
		if (!Piece) return TEXT("Look at a building to send it at");
		if (!FWRRaiding::MayRaid(Piece, TamedBy, &Why)) return Why;
		if (!GetDef() || GetDef()->Damage <= 0.f) return TEXT("It doesn't bite walls");
		SiegePiece = Piece;
		return TEXT("Going for it");
	}
	SiegePiece = nullptr;   // any other order calls it off
	CallTo = nullptr;       // and a call
	if (Command != TEXT("release")) ReleaseArmedBy.Reset();
	if (Command == TEXT("follow")) { TameOrder = EWRTameOrder::Follow; return TEXT("Following"); }
	if (Command == TEXT("stay")) { TameOrder = EWRTameOrder::Stay; Home = GetActorLocation(); return TEXT("Staying"); }
	if (Command == TEXT("aggressive")) { bTameAggressive = true; return TEXT("Will fight your enemies"); }
	if (Command == TEXT("passive")) { bTameAggressive = false; AggroTarget = nullptr; return TEXT("Won't fight"); }
	if (Command == TEXT("release"))
	{
		// A second Release within tame.releaseConfirmSeconds does it (cooks/cookpass-taming.md 3.3): one mis-flick of the
		// wheel never loses a tame.
		const double Now = GetWorld()->GetTimeSeconds();
		if (ReleaseArmedBy != PS->GetPlayerName() || Now > ReleaseArmedUntil)
		{
			ReleaseArmedBy = PS->GetPlayerName();
			ReleaseArmedUntil = Now + WRTune(TEXT("tame.releaseConfirmSeconds"), 5.f);
			return FString::Printf(TEXT("Release %s for good? Pick Release again within %.0f s (its saddle, barding and packs drop)"), *TameName(), WRTune(TEXT("tame.releaseConfirmSeconds"), 5.f));
		}
		ReleaseArmedBy.Reset();
		// The bone altar's dead let go go back to bones (kept undead, the next to tame it had one without the rite).
		if (TameRep.bUndead)
		{
			if (Rider.IsValid()) Dismount();
			DropTack();
			WRNecro::Crumble(this, false);
			return TEXT("Let go, it falls back to bones");
		}
		TameRep.bSoulbound = false;
		TameRep.Name.Reset();
		if (Rider.IsValid()) Dismount();
		DropTack();
		TameRep.Bond = 0;
		TameRep.BondXP = 0.f;
		TameRep.Nodes = 0;
		TameRep.bMating = false;
		TameRep.Imprint = 0.f;
		TameRep.Imprinter.Reset();
		TamedBy.Reset();
		RecomputeStats();
		OnRep_Tamed();
		Home = GetActorLocation();
		return TEXT("Released into the wild");
	}
	if (Command == TEXT("ride"))
	{
		return Ride(Cast<AWRCharacter>(Player->GetPawn()));
	}
	return TEXT("unknown order");
}

FString AWRCreature::Ride(AWRCharacter* NewRider)
{
	const FWRCreatureDef* Def = GetDef();
	AController* PC = NewRider ? NewRider->GetController() : nullptr;
	if (!Def || !Def->bMount || !NewRider || !PC || Rider.IsValid())
	{
		return Def && !Def->bMount ? TEXT("can't ride that") : TEXT("can't ride now");
	}
	if (IsBaby())
	{
		return TEXT("Too young to ride: let it grow up");
	}
	Rider = NewRider;
	CallTo = nullptr;
	if (const APlayerState* RiderPS = NewRider->GetPlayerState()) LastRider = RiderPS->GetPlayerName();
	// Mounted (combat.md 2.19): no guard, parry or drink in the saddle; only mounted Wildbrands and bolt / lance spells.
	NewRider->Status->ApplyStatus(WRTags::State_Mounted, 1.0e7f);
	NewRider->GetAbilitySystemComponent()->CancelAllAbilities();
	NewRider->SetActorEnableCollision(false);
	NewRider->GetCharacterMovement()->DisableMovement();
	NewRider->AttachToActor(this, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	// On its saddle's seat (creatures.json seat: forward x radius, up x half height), the rider's hips just above it.
	// The rider sits (WRHeroAnimInstance's seat, cooks/cookpass-taming.md 3.6): the hips a hand above the seat; every
	// machine eases the body up onto it from where it stood (AWRCharacter's seat ease), so this snap is never seen.
	NewRider->SetActorRelativeLocation(FVector(Def->SeatFwd * Def->Radius, 0.f, Def->SeatUp * Def->HalfHeight + WRTune(TEXT("tame.seat.riderLift"), 14.f)));
	if (AController* AI = GetController())
	{
		AI->UnPossess();
		AI->Destroy();
	}
	PC->UnPossess();
	PC->Possess(this);
	ApplyRideSpeeds();
	UE_LOG(LogWildreach, Log, TEXT("TAME %s ridden by %s"), *GetName(), *NewRider->GetName());
	const FName Kind = GetMountKind();
	FString Help = Kind == TEXT("fly") ? TEXT("Riding: Jump takes off, hold Jump to climb, Dodge to dive") : Kind == TEXT("swim") ? (GetDef() && GetDef()->DiveDepth > 0.f ? TEXT("Riding: it swims for you; hold Dodge to dive (your own breath), hold Jump to rise") : TEXT("Riding: it swims the cold water for you"))
		: Kind == TEXT("pack") ? TEXT("Riding: a hauler walks, it doesn't sprint") : TEXT("Riding: Sprint gallops on its stamina");
	if (TameRep.Saddle.IsEmpty() && Kind != TEXT("pack")) Help += TEXT(" - bareback: no attacks, it takes more damage (fit a saddle: Tend)");
	return Help;
}

void AWRCreature::ServerDismount_Implementation()
{
	Dismount();
}

FVector AWRCreature::DismountSpot(const AWRCharacter* Who) const
{
	UWorld* World = GetWorld();
	// (Its capsule's own size: a rider's collision is off in the seat, and GetSimpleCollision* read 0 then: a body set
	// down with its middle 5 cm over the ground, its legs in it.)
	const float RiderRadius = Who ? Who->BodyRadius() : 34.f;
	const float RiderHalf = Who ? Who->BodyHalfHeight() : 90.f;
	const float Clear = WRTune(TEXT("tame.mountEase.clear"), 60.f);
	const float Reach = GetSimpleCollisionRadius() + RiderRadius + Clear;
	const FVector Feet = GetActorLocation() - FVector(0.f, 0.f, GetSimpleCollisionHalfHeight());
	FCollisionQueryParams Params(SCENE_QUERY_STAT(WRDismount), false, this);
	Params.AddIgnoredActor(Who);
	for (const FVector& Dir : { -GetActorRightVector(), GetActorRightVector(), -GetActorForwardVector(), GetActorForwardVector() })
	{
		const FVector Probe = Feet + Dir * Reach;
		// Ground within 150 cm under the spot (a step down is fine; a cliff edge isn't).
		FHitResult Ground;
		if (!World->LineTraceSingleByChannel(Ground, Probe + FVector(0.f, 0.f, 120.f), Probe - FVector(0.f, 0.f, 150.f), ECC_Visibility, Params)) continue;
		const FVector Stand = Ground.ImpactPoint + FVector(0.f, 0.f, RiderHalf + 5.f);
		// Room for a standing body there, and a clear line to it from its back (not through a wall).
		if (!AWRCharacterBase::BodyFitsAt(World, Stand, RiderRadius, RiderHalf, Params)) continue;
		FHitResult Wall;
		if (World->LineTraceSingleByChannel(Wall, GetActorLocation(), Stand, ECC_Visibility, Params)) continue;
		if (FWRMachines::LavaNear(Stand, 150.f)) continue;
		// (Off a swimming mount at sea the water is where you get off: you swim on.)
		if (const UWRWaterSubsystem* Water = UWRWaterSubsystem::Get(this); Water && GetMountKind() != TEXT("swim") && Water->DepthAt(Stand - FVector(0.f, 0.f, RiderHalf)) > WRTune(TEXT("tame.mountEase.maxWading"), 60.f)) continue;
		return Stand;
	}
	// Nowhere beside it: straight up off its back (the rider drops back down on its far side or onto it).
	return GetActorLocation() + FVector(0.f, 0.f, GetSimpleCollisionHalfHeight() + RiderHalf + 20.f);
}

void AWRCreature::Dismount()
{
	AWRCharacter* Character = Rider.Get();
	AController* PC = GetController();
	if (!HasAuthority() || !Character)
	{
		return;
	}
	Rider = nullptr;
	CouchUntil = 0.0;
	Character->Status->ClearStatus(WRTags::State_Mounted);
	Character->SetCombatTag(WRTags::State_Attacking, false);
	Character->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	// Down onto clear ground beside it (cooks/cookpass-taming.md 3.7): the near side, the far side, behind, in front, the
	// first spot a standing body fits with ground under it that isn't lava or deep water; none (a ledge, a corridor):
	// straight up off its back. Every machine eases the body down from the seat, so the move reads as getting off.
	Character->SetActorLocation(DismountSpot(Character));
	Character->SetActorEnableCollision(true);
	Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	if (PC)
	{
		PC->UnPossess();
		PC->Possess(Character);
	}
	bClimbHeld = bDiveHeld = false;
	GetCharacterMovement()->GravityScale = 1.f;
	SetActorEnableCollision(true);   // (/ghost on its back turned it off)
	if (GetCharacterMovement()->MovementMode == MOVE_Flying) GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	if (UWRCharacterMovementComponent* WRMove = Cast<UWRCharacterMovementComponent>(GetCharacterMovement())) WRMove->bWantsToSprint = false;
	RecomputeStats();   // its own walking speeds again
	SpawnDefaultController();
}

void AWRCreature::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (!RideMapping)
	{
		RideMapping = NewObject<UInputMappingContext>(this);
		RideMoveAction = NewObject<UInputAction>(this);
		RideMoveAction->ValueType = EInputActionValueType::Axis2D;
		RideLookAction = NewObject<UInputAction>(this);
		RideLookAction->ValueType = EInputActionValueType::Axis2D;
		RideJumpAction = NewObject<UInputAction>(this);
		RideDismountAction = NewObject<UInputAction>(this);
		// The keyboard as the player bound it (Controls page, FWRKeyBindings), the defaults if a binding is missing
		// (cooks/cookpass-taming.md 3.2): a rebound player rides with their own keys.
		const FWRKeyBindings& Bound = FWRKeyBindings::Get();
		const auto BoundKey = [&Bound](const TCHAR* Action, const FKey& Default) { const FKey K = Bound.Key(Action); return K.IsValid() ? K : Default; };
		RideMapping->MapKey(RideMoveAction, BoundKey(TEXT("Forward"), EKeys::W)).Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(this));
		FEnhancedActionKeyMapping& Back = RideMapping->MapKey(RideMoveAction, BoundKey(TEXT("Back"), EKeys::S));
		Back.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(this));
		Back.Modifiers.Add(NewObject<UInputModifierNegate>(this));
		RideMapping->MapKey(RideMoveAction, BoundKey(TEXT("Left"), EKeys::A)).Modifiers.Add(NewObject<UInputModifierNegate>(this));
		RideMapping->MapKey(RideMoveAction, BoundKey(TEXT("Right"), EKeys::D));
		RideMapping->MapKey(RideLookAction, EKeys::Mouse2D);
		RideMapping->MapKey(RideJumpAction, BoundKey(TEXT("Jump"), EKeys::SpaceBar));
		RideMapping->MapKey(RideDismountAction, BoundKey(TEXT("Interact"), EKeys::E));
		// The pad: left stick rides, right stick looks, A jumps, X (use) gets off, as on foot.
		RidePadLookAction = NewObject<UInputAction>(this);
		RidePadLookAction->ValueType = EInputActionValueType::Axis2D;
		const FWRPadLayout& Pad = FWRPadLayout::Get();
		if (Pad.Key(TEXT("Move")).IsValid())
		{
			UInputModifierDeadZone* Dead = NewObject<UInputModifierDeadZone>(this);
			Dead->Type = EDeadZoneType::Radial;
			Dead->LowerThreshold = WRTune(TEXT("look.moveDeadZone"), 0.2f);
			RideMapping->MapKey(RideMoveAction, Pad.Key(TEXT("Move"))).Modifiers.Add(Dead);
		}
		if (Pad.Key(TEXT("Look")).IsValid()) RideMapping->MapKey(RidePadLookAction, Pad.Key(TEXT("Look")));
		if (Pad.Key(TEXT("Jump")).IsValid()) RideMapping->MapKey(RideJumpAction, Pad.Key(TEXT("Jump")));
		if (Pad.Key(TEXT("Interact")).IsValid()) RideMapping->MapKey(RideDismountAction, Pad.Key(TEXT("Interact")));
		// Sprint gallops on the mount's stamina; Dodge dives a flyer (cooks/build-taming.md 2.4). Same keys as on foot.
		RideSprintAction = NewObject<UInputAction>(this);
		RideDiveAction = NewObject<UInputAction>(this);
		const FKey SprintKey = FWRKeyBindings::Get().Key(TEXT("Sprint")), DodgeKey = FWRKeyBindings::Get().Key(TEXT("Dodge"));
		if (SprintKey.IsValid()) RideMapping->MapKey(RideSprintAction, SprintKey);
		if (DodgeKey.IsValid()) RideMapping->MapKey(RideDiveAction, DodgeKey);
		if (Pad.Key(TEXT("Sprint")).IsValid()) RideMapping->MapKey(RideSprintAction, Pad.Key(TEXT("Sprint")));
		if (Pad.Key(TEXT("Dodge")).IsValid()) RideMapping->MapKey(RideDiveAction, Pad.Key(TEXT("Dodge")));
		// Fighting from the saddle (combat.md 2.19): Light and Heavy on the same keys and buttons as on foot.
		RideLightAction = NewObject<UInputAction>(this);
		RideHeavyAction = NewObject<UInputAction>(this);
		const FKey LightKey = FWRKeyBindings::Get().Key(TEXT("Light")), HeavyKey = FWRKeyBindings::Get().Key(TEXT("Heavy"));
		if (LightKey.IsValid()) RideMapping->MapKey(RideLightAction, LightKey);
		if (HeavyKey.IsValid()) RideMapping->MapKey(RideHeavyAction, HeavyKey);
		if (Pad.Key(TEXT("Light")).IsValid()) RideMapping->MapKey(RideLightAction, Pad.Key(TEXT("Light")));
		if (Pad.Key(TEXT("Heavy")).IsValid()) RideMapping->MapKey(RideHeavyAction, Pad.Key(TEXT("Heavy")));
	}
	if (const APlayerController* PC = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Sub->ClearAllMappings();
			Sub->AddMappingContext(RideMapping, 0);
		}
	}
	if (UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		Input->BindAction(RideMoveAction, ETriggerEvent::Triggered, this, &AWRCreature::RideMove);
		Input->BindAction(RideLookAction, ETriggerEvent::Triggered, this, &AWRCreature::RideLook);
		Input->BindAction(RidePadLookAction, ETriggerEvent::Triggered, this, &AWRCreature::RidePadLook);
		Input->BindAction(RideJumpAction, ETriggerEvent::Started, this, &AWRCreature::RideJumpPressed);
		Input->BindAction(RideJumpAction, ETriggerEvent::Completed, this, &AWRCreature::RideJumpReleased);
		if (RideSprintAction)
		{
			Input->BindAction(RideSprintAction, ETriggerEvent::Started, this, &AWRCreature::RideSprintPressed);
			Input->BindAction(RideSprintAction, ETriggerEvent::Completed, this, &AWRCreature::RideSprintReleased);
		}
		if (RideDiveAction)
		{
			Input->BindAction(RideDiveAction, ETriggerEvent::Started, this, &AWRCreature::RideDivePressed);
			Input->BindAction(RideDiveAction, ETriggerEvent::Completed, this, &AWRCreature::RideDiveReleased);
		}
		Input->BindAction(RideDismountAction, ETriggerEvent::Started, this, &AWRCreature::ServerDismount);
		if (RideLightAction) Input->BindAction(RideLightAction, ETriggerEvent::Started, this, &AWRCreature::RideLightPressed);
		if (RideHeavyAction)
		{
			Input->BindAction(RideHeavyAction, ETriggerEvent::Started, this, &AWRCreature::RideHeavyPressed);
			Input->BindAction(RideHeavyAction, ETriggerEvent::Completed, this, &AWRCreature::RideHeavyReleased);
		}
	}
}

void AWRCreature::RideMove(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (Controller)
	{
		const FRotationMatrix Yaw(FRotator(0.f, Controller->GetControlRotation().Yaw, 0.f));
		AddMovementInput(Yaw.GetUnitAxis(EAxis::X), Axis.Y);
		AddMovementInput(Yaw.GetUnitAxis(EAxis::Y), Axis.X);
	}
}

void AWRCreature::RideSprintPressed()
{
	// A hauler walks; every other mount gallops (swimmers: a burst through the water) on its own stamina.
	if (UWRCharacterMovementComponent* Move = Cast<UWRCharacterMovementComponent>(GetCharacterMovement()); Move && GetMountKind() != TEXT("pack"))
	{
		Move->bWantsToSprint = true;
	}
}

void AWRCreature::RideSprintReleased()
{
	if (UWRCharacterMovementComponent* Move = Cast<UWRCharacterMovementComponent>(GetCharacterMovement())) Move->bWantsToSprint = false;
}

void AWRCreature::RideJumpPressed()
{
	bClimbHeld = true;
	if (GetMountKind() == TEXT("fly") && GetCharacterMovement()->MovementMode != MOVE_Flying)
	{
		// Take off: from the ground or out of a glide, with stamina and away from a boss's ground.
		if (TameRep.FlyStamina > 0.f && !TameRep.bNoFly)
		{
			GetCharacterMovement()->SetMovementMode(MOVE_Flying);
			ServerFly(true);
		}
		return;
	}
	if (GetMountKind() != TEXT("fly")) Jump();
}

void AWRCreature::RideJumpReleased()
{
	bClimbHeld = false;
	StopJumping();
}

void AWRCreature::RideDivePressed()
{
	// A Voidstrider blinks 5 m ahead instead (biome-void 2.12.1: Dodge while mounted).
	if (FWRVoidAI::WantsRideBlink(this))
	{
		ServerRideBlink();
		return;
	}
	bDiveHeld = true;
}

void AWRCreature::ServerRideBlink_Implementation()
{
	FWRVoidAI::RideBlink(this);
}

void AWRCreature::RideDiveReleased()
{
	bDiveHeld = false;
}

void AWRCreature::RideLook(const FInputActionValue& Value)
{
	WRInput::MouseLook(this, Value.Get<FVector2D>());
}

void AWRCreature::RidePadLook(const FInputActionValue& Value)
{
	WRInput::PadLook(this, Value.Get<FVector2D>(), GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f);
}

void AWRCreature::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (GetNetMode() != NM_DedicatedServer)
	{
		TickCreatureAnim(DeltaSeconds);
		TickTelegraph();
		TickStanceSlump(DeltaSeconds);
		TickNightGlow();
	}
	if (HasAuthority()) TickMoodStale();
	if (HasAuthority() && AggroRep != AggroTarget.Get())
	{
		AggroRep = AggroTarget.Get();   // sound only (WRAudioDirector): the AI keeps using AggroTarget
	}
	// Mounts (both machines that move it) and the tame's life (server): WRTaming.cpp.
	if (Rider.IsValid() && (HasAuthority() || IsLocallyControlled()))
	{
		TickMount(DeltaSeconds);
	}
	if (HasAuthority() && IsTamed() && IsAlive())
	{
		TickTameLife(DeltaSeconds);
	}
	if (!HasAuthority() || !IsAlive())
	{
		return;
	}
	const FWRCreatureDef* Def = GetDef();
	const float Now = GetWorld()->GetTimeSeconds();
	// Turning: slower on the spot (no whipping round), quicker on the move so its facing keeps up with its curve.
	// Ridden creatures keep the rider's quick turns; bosses keep their own rate.
	if (Def && !Rider.IsValid() && Def->Archetype != TEXT("boss"))
	{
		const float Moving = FMath::Clamp(GetVelocity().Size2D() / FMath::Max(1.f, Def->Speed * 0.5f), 0.f, 1.f);
		GetCharacterMovement()->RotationRate.Yaw = FMath::Lerp(WRTune(TEXT("anim.creatureSpinRate"), 160.f), WRTune(TEXT("anim.creatureTurnRate"), 260.f), Moving);
	}
	else if (Def && Rider.IsValid())
	{
		GetCharacterMovement()->RotationRate.Yaw = 400.f;
		TickRider(DeltaSeconds);
	}
	// Out of its depth in the sea (WRWater): it swims for the shallows, whatever its brain wants.
	if (!Rider.IsValid() && !IsUnconscious() && GetCharacterMovement()->IsSwimming() && !(Def && Def->SwimSpeed > 0.f) && !FWRSwampAI::WithinWade(this))
	{
		if (const UWRWaterSubsystem* Water = UWRWaterSubsystem::Get(this))
		{
			AddMovementInput(Water->ShoreDirection(this), 1.f);
		}
	}

	// Torpor wears off; an unconscious creature wakes when it reaches zero.
	if (Torpor > 0.f)
	{
		const float Rate = IsUnconscious() ? WRTune(TEXT("taming.unconsciousTorporDecay"), 0.004f) : WRTune(TEXT("taming.torporDecay"), 0.05f);
		Torpor = FMath::Max(0.f, Torpor - MaxTorpor * Rate * DeltaSeconds);
		if (Torpor <= 0.f && IsUnconscious())
		{
			// Awake before it was tamed: the tame starts over (the food it hasn't eaten stays in its stash).
			Status->ClearStatus(WRTags::Status_Unconscious);
			bCalm = false;
			FedUntil = 0.f;
			const float Was = TameProgress;
			TameProgress *= WRTune(TEXT("taming.wakeKeepsProgress"), 0.f);
			UE_LOG(LogWildreach, Log, TEXT("TAME %s woke up (%.0f%% tamed, %.0f%% kept)"), *GetName(), Was * 100.f, TameProgress * 100.f);
		}
	}

	// Knockout taming: it eats from its stash a meal at a time, best food first; plain food costs a little effectiveness.
	if (!IsTamed() && Def && IsUnconscious() && Now >= FedUntil && TameStash.Num() > 0)
	{
		FName Meal;
		for (const TPair<FName, int32>& Kept : TameStash)
		{
			if (Meal.IsNone() || FoodValue(Kept.Key) > FoodValue(Meal))
			{
				Meal = Kept.Key;
			}
		}
		if (--TameStash[Meal] <= 0)
		{
			TameStash.Remove(Meal);
		}
		MealValue = FoodValue(Meal);
		FedUntil = Now + WRTune(TEXT("taming.secondsPerFood"), 30.f);
		if (Meal != TEXT("kibble"))
		{
			TameEffectiveness = FMath::Max(0.f, TameEffectiveness - WRTune(TEXT("taming.effectivenessPerPlainMeal"), 0.01f));
		}
		UE_LOG(LogWildreach, Log, TEXT("TAME %s eats %s (effectiveness %.0f%%)"), *GetName(), *Meal.ToString(), TameEffectiveness * 100.f);
	}

	// Taming progresses while the creature is fed and either knocked out or calm.
	if (!IsTamed() && Def && !TamerName.IsEmpty() && Now < FedUntil && (IsUnconscious() || bCalm))
	{
		TameProgress = FMath::Min(1.f, TameProgress + DeltaSeconds * TamerSpeed * UWROceanHazards::TameSpeedMult(this) * WRDesertHz::TameSpeedMult(this) * MealValue / FMath::Max(1.f, Def->TameSeconds()));
		if (TameProgress >= 1.f)
		{
			CompleteTame(TamerName);
		}
	}
	if (!IsTamed() && IsUnconscious())
	{
		UpdateTameForecast();
	}

	// Tame utilities and farm produce, once a minute.
	UtilityClock += DeltaSeconds;
	// Tireless (utility tree): it works a quarter faster.
	if (IsTamed() && Def && !IsBaby() && UtilityClock >= 60.f * (TameHasNode(TEXT("tireless")) ? 0.75f : 1.f))
	{
		UtilityClock = 0.f;
		if (Def->Utility == TEXT("sense_secrets") && TameOrder == EWRTameOrder::Follow)
		{
			FWRTaming::Sense(this);   // the Aurora fox: caves and egg nests near you (cooks/build-taming.md 2.2)
		}
		if (Def->Utility == TEXT("mine_ore") && TameOrder == EWRTameOrder::Follow)
		{
			for (TActorIterator<AWRCharacter> It(GetWorld()); It; ++It)
			{
				const APlayerState* PS = It->GetPlayerState();
				if (PS && PS->GetPlayerName() == TamedBy && FVector::Dist(It->GetActorLocation(), GetActorLocation()) < 2000.f)
				{
					if (UWRInventoryComponent* Inv = UWRInventoryComponent::FindFor(*It))
					{
						const FName Ore = Def->Id == TEXT("rimeshell") ? FName(TEXT("iron_ore")) : FName(TEXT("copper_ore"));
						// Bright: a quarter more ore; Lucky find: now and then a gem in the spoil.
						const int32 N = 1 + (TameHasNode(TEXT("bright")) && FMath::FRand() < 0.25f ? 1 : 0);
						FWRTaming::Forage(PS, Ore, Inv->AddItem(Ore, N));
						static const FName Gems[] = { TEXT("gem_ruby"), TEXT("gem_topaz"), TEXT("gem_onyx") };
						if (TameHasNode(TEXT("lucky_find")) && FMath::FRand() < WRTune(TEXT("tame.tree.luckyGem"), 0.15f))
						{
							const FName Gem = Gems[FMath::RandHelper(3)];
							Inv->AddItem(Gem, 1);
							if (AWRPlayerController* PC = Cast<AWRPlayerController>(PS->GetOwner())) PC->ClientNotify(FString::Printf(TEXT("Your %s dug up a gem"), *Def->Name));
						}
						GainBondXP(WRTune(TEXT("tame.xp.dig"), 3.f), TEXT("dig"));
						// Seeker: what it finds is called out to your clan.
						if (TameHasNode(TEXT("seeker")))
						{
							const FString Clan = FWRClans::Get().ClanOf(TamedBy);
							const FVector At = GetActorLocation();
							for (FConstPlayerControllerIterator P = GetWorld()->GetPlayerControllerIterator(); P; ++P)
							{
								AWRPlayerController* Other = Cast<AWRPlayerController>(P->Get());
								const APlayerState* OPS = Other ? Other->GetPlayerState<APlayerState>() : nullptr;
								if (OPS && OPS->GetPlayerName() != TamedBy && !Clan.IsEmpty() && FWRClans::Get().ClanOf(OPS->GetPlayerName()) == Clan)
								{
									Other->ClientNotify(FString::Printf(TEXT("%s's %s found %s at %.0f, %.0f"), *TamedBy, *Def->Name, *Ore.ToString().Replace(TEXT("_"), TEXT(" ")), At.X / 100.f, At.Y / 100.f));
								}
							}
						}
					}
				}
			}
		}
	}
	// Farm animals produce in pens on the farm's clock (UWRFarmSubsystem::TickPen: per product, fed from the trough).
}

void AWRCreature::OnDeath(AActor* Killer)
{
	// A kill feeds every hunter that was on it (the pack shares).
	for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
	{
		if (It->HuntTarget.Get() == this && It->IsAlive() && (*It == Killer || FVector::Dist(It->GetActorLocation(), GetActorLocation()) < WRTune(TEXT("creatureAI.shareKillRadius"), 1200.f)))
		{
			It->Ate(this);
		}
		else if (It->HuntTarget.Get() == this)
		{
			It->HuntTarget = nullptr;
			It->SetAggroTarget(nullptr);
		}
	}
	if (Spawner.IsValid() && !IsTamed())
	{
		Spawner->NotifyPackLoss(this);
	}
	OnCreatureDied.Broadcast(this);
	if (Rider.IsValid())
	{
		Dismount();
	}
	// A tame's saddle, barding and packs fall where it died (cooks/build-taming.md 2.9).
	if (IsTamed())
	{
		DropTack();
		FWRTaming::TameDied(this);   // its bond token falls (cooks/cookpass-taming.md 3.10)
	}
	// A wild kill stays down to be butchered (its loot comes off the body, hit by hit); tames still go the old way.
	FWRStormAI::Died(this, Killer);   // a Storm peaks creature's chance drops (storm essence)
	FWRSwampAI::Died(this, Killer);   // a Swamp creature lets go of what it held; the Red Tide's extra sacs
	FWRVoidAI::Died(this, Killer);    // a void creature lets go; a Riftborn's void essence
	FWRForestAI::Died(this, Killer);   // a forest creature lets go; chance drops; a Mossmaul's larder; a sign for the finches
	FWRCrystalAI::Died(this, Killer);
	FWRFungalAI::Died(this, Killer);    // a Mycomite's, a Sporeling's or a Puffball's burst; the lone cap's credit
	WRFungal::CreatureDied(this, Killer);  // a bloomed beast bursts in a cloud (the Sporefall)  // a Geodemite bursts; a hearing hunter stops listening
	FWRGraveAI::Died(this, Killer);    // a Graveyard creature lets go; the Risen fall to bone; the crows come
	FWRSkyAI::Died(this, Killer);      // a Sky creature lets go; a Sailbell pops in fire or deflates and stings 60 s
	FWROceanAI::Died(this, Killer);    // a sea creature lets go; a Gullraider drops what it stole; the blood cloud
	FWRDesertAI::Died(this, Killer);   // a Glasstail lets go; the kites come to circle the kill
	// The Risen leave no body (GY 2.12.4): their bones go straight to the killer.
	const bool bRaisedMinion = WRNecro::IsRaised(this) || WRSporePath::IsSummon(this) || CreatureId == TEXT("sporeling");   // a Spore summon, a boss's sporeling: no body
	WRSporePath::CreatureDied(this, Killer);   // Host's sporeling, Endless colony, Fungal puppets
	const bool bBody = !FWRGraveAI::NoBody(this) && !bRaisedMinion && BecomeBody(Killer);
	// Necromancy: the body's clock for raising starts; a raised minion goes to bones (no loot, no body).
	WRNecro::CreatureDied(this, Killer);
	if (UWRInventoryComponent* Inv = UWRInventoryComponent::FindFor(Killer))
	{
		if (const FWRCreatureDef* Def = GetDef())
		{
			// Gathering multiplier and Field dressing (more meat and hide).
			const float Mult = WRTune(TEXT("server.gatherMultiplier"), 1.f);
			const float Dressing = 1.f + UWRLifeSkillsComponent::StatFor(Killer, TEXT("creatureLoot"));
			for (const TPair<FName, int32>& L : Def->Loot)
			{
				const bool bCarcass = L.Key == TEXT("raw_meat") || L.Key == TEXT("hide");
				if (!bBody && !bRaisedMinion) Inv->AddItem(L.Key, FMath::Max(1, FMath::RoundToInt(L.Value * Mult * (bCarcass ? Dressing : 1.f))));
			}
			const float TierXP = Def->Tier == TEXT("highland") ? 3.f : Def->Tier == TEXT("midland") ? 2.f : 1.f;
			UWRLifeSkillsComponent::Award(Killer, TEXT("tracking"), TEXT("kill"), 10.f, TierXP);
		}
	}
	if (IsTamed())
	{
		UE_LOG(LogWildreach, Log, TEXT("TAME %s (owned by %s) died for good, killed by %s"), *GetName(), *TamedBy, *GetNameSafe(Killer));
	}
	SetLifeSpan(bBody ? WRTune(TEXT("gather.body.lifetimeSeconds"), 180.f) : 4.f);
	if (AController* AI = GetController())
	{
		AI->UnPossess();
	}
}

// ---------------------------------------------------------------- dummy

AWRTrainingDummy::AWRTrainingDummy(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	CreatureId = TEXT("training_dummy");
	AIControllerClass = nullptr;
	AutoPossessAI = EAutoPossessAI::Disabled;
}

void AWRTrainingDummy::NotifyAttackedBy(AActor* Attacker)
{
	LastHitTime = GetWorld()->GetTimeSeconds();
}

void AWRTrainingDummy::Die(AActor* Killer)
{
	// Dummies never die: they top themselves back up.
	if (AbilitySystem && Attributes)
	{
		UE_LOG(LogWildreach, Log, TEXT("DUMMY %s would have died (killed by %s)"), *GetName(), *GetNameSafe(Killer));
		AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetHealthAttribute(), Attributes->GetMaxHealth());
	}
}

void AWRTrainingDummy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority() && Attributes && Attributes->GetHealth() < Attributes->GetMaxHealth()
		&& GetWorld()->GetTimeSeconds() - LastHitTime > WRTune(TEXT("creature.dummyResetSeconds"), 3.f))
	{
		AbilitySystem->SetNumericAttributeBase(UWRAttributeSet::GetHealthAttribute(), Attributes->GetMaxHealth());
	}
}

// ---------------------------------------------------------------- AI

AWRCreatureAI::AWRCreatureAI()
{
	PrimaryActorTick.bCanEverTick = true;
	FlankAngle = FMath::FRandRange(-60.f, 60.f);
}

void AWRCreature::LoseSightOf(AActor* Who, float Seconds)
{
	if (!HasAuthority() || !Who)
	{
		return;
	}
	if (AggroTarget.Get() == Who) AggroTarget = nullptr;
	if (CombatTarget.Get() == Who) CombatTarget = nullptr;
	LostSight.Add(Who, GetWorld()->GetTimeSeconds() + Seconds);
	UE_LOG(LogWildreach, Log, TEXT("AI %s lost sight of %s for %.1f s (vanish)"), *GetName(), *Who->GetName(), Seconds);
}

bool AWRCreature::HasLostSightOf(const AActor* Who) const
{
	const double* Until = LostSight.Find(Who);
	return Until && GetWorld()->GetTimeSeconds() < *Until;
}

AActor* AWRCreatureAI::PickTarget(AWRCreature* Self) const
{
	const FWRCreatureDef* Def = Self->GetDef();
	if (!Def || (Def->Behavior != TEXT("aggressive") && !Self->bGuardAggressive))
	{
		return nullptr;
	}
	AActor* Best = nullptr;
	float BestDist = TNumericLimits<float>::Max();
	for (TActorIterator<AWRCharacterBase> It(GetWorld()); It; ++It)
	{
		// Survivors and tames (wild creatures are prey, picked separately).
		if (!It->IsAlive() || (It->IsCreature() && It->GetTameOwner().IsEmpty()) || !Self->IsHostileTo(*It) || !It->IsHostileTo(Self))
		{
			continue;
		}
		if (WRGod::IsUnseen(*It))
		{
			continue;   // a tester's Unseen (WRGod)
		}
		if (FWRSocialRules::IsInSafeZone(GetWorld(), It->GetActorLocation()) || Self->HasLostSightOf(*It))
		{
			continue;   // (Vanish: a dodge broke its sight of you for a moment)
		}
		float Aggro = Def->AggroRadius;
		// A hexed beast (the Hex-Warden's Red Tide walk) notices you from further (x1.3).
		Aggro *= FWRSwampBoss::HexAggroScale(Self);
		// Shadow / Ghost (sneaking perks): in the dark you're noticed later, and standing still not at all.
		if (It->GetPlayerState() && AWRGameState::IsNightIn(Self))
		{
			if (It->GetVelocity().Size2D() < 10.f && UWRLifeSkillsComponent::StatFor(*It, TEXT("ghost")) > 0.f)
			{
				continue;
			}
			Aggro *= FMath::Max(0.3f, 1.f + UWRLifeSkillsComponent::StatFor(*It, TEXT("darkAggro")));
		}
		// Asleep it notices you late; a night hunter at night notices you early.
		if (Self->IsAsleep()) Aggro *= WRTune(TEXT("creatureAI.sleepAggroMult"), 0.35f);
		else if (Def->Activity == TEXT("nocturnal") && AWRGameState::IsNightIn(Self)) Aggro *= WRTune(TEXT("creatureAI.nightAggroMult"), 1.4f);
		// Gloomhowls hunt by sound: sprinting survivors are heard from much further.
		if (Def->bHearing && It->GetVelocity().Size2D() > 600.f) Aggro *= 1.6f;
		// Darkness, corruption and fog (WRSurvival): dark-hunters smell the unlit, the Marked are seen by the whole
		// biome, fog ambushers strike from further.
		if (It->GetPlayerState()) Aggro *= UWRSurvivalComponent::AggroMultFor(*It, *Def, Def->Biome) * WRArtifacts::AggroScale(*It);   // Connla's challenge
		// Sneaking / Calm presence: you're noticed later.
		Aggro *= FMath::Max(0.3f, 1.f + UWRLifeSkillsComponent::StatFor(*It, TEXT("aggroRadius")));
		const float Dist = FVector::Dist(It->GetActorLocation(), Self->GetActorLocation());
		if (Dist >= Aggro && Dist < Aggro * 1.5f && It->GetPlayerState() && It->GetVelocity().Size2D() > 50.f && It->GetVelocity().Size2D() < 600.f)
		{
			// Sneaking XP: moving close to a predator that hasn't noticed you (checked 4x a second).
			UWRLifeSkillsComponent::Award(*It, TEXT("sneaking"), TEXT("sneak"), 0.25f);
		}
		if (Dist < Aggro && Dist < BestDist)
		{
			BestDist = Dist;
			Best = *It;
		}
	}
	return Best;
}

void AWRCreatureAI::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AWRCreature* Self = Cast<AWRCreature>(GetPawn());
	if (!Self || !Self->IsAlive() || !Self->GetDef() || Self->IsUnconscious())
	{
		if (Self && SpecialPhase != 0)
		{
			EndSpecial(Self);
		}
		if (Self && RowPhase != 0)
		{
			EndRow(Self, true);
		}
		return;
	}
	// The testers' god mode froze every mind (WRGod): it stands where it is, mid-step, until it's let go.
	if (WRGod::IsAIFrozen(GetWorld()))
	{
		if (SpecialPhase != 0) EndSpecial(Self);
		if (RowPhase != 0) EndRow(Self, true);
		StopMovement();
		Self->GetCharacterMovement()->StopMovementImmediately();
		return;
	}
	if (Self->IsTestControlled())
	{
		// A dev command has it (WRCreatureDrive and the rest): no thinking of its own until it's let go.
		if (SpecialPhase != 0)
		{
			EndSpecial(Self);
		}
		Self->TickTestControl(DeltaSeconds);
		return;
	}
	if (Self->IsTamed())
	{
		TickTame(Self, DeltaSeconds);
	}
	else
	{
		TickWild(Self, DeltaSeconds);
	}
}

namespace
{
	void CreatureHit(AWRCreature* Self, AWRCharacterBase* Victim, FName Kind);
}

void AWRCreatureAI::ChaseAndBite(AWRCreature* Self, AWRCharacterBase* Target)
{
	// A creature with attack rows (Data/attacks.json) fights by them; prey on the run still gets the quick snap.
	if (FWRAttackRows::Get().Creature(Self->CreatureId) && Self->HuntTarget.Get() != Target)
	{
		TickRowFight(Self, Target, GetWorld()->GetDeltaSeconds());
		return;
	}
	const FWRCreatureDef* Def = Self->GetDef();
	const FVector To = Target->GetActorLocation() - Self->GetActorLocation();
	const float Dist = To.Size2D();
	const float Range = Def->AttackRange + Target->GetSimpleCollisionRadius();
	if (Self->HasTag(WRTags::State_Attacking))
	{
		// Mid-bite: feet planted for the wind-up (its telegraph), turning toward the target only through the first part
		// of it, so a late step aside or back still makes it miss. Nothing else starts until the bite is done.
		if (GetWorld()->GetTimeSeconds() < BiteTrackUntil && !To.IsNearlyZero())
		{
			Self->SetActorRotation(FMath::RInterpConstantTo(Self->GetActorRotation(), FRotator(0.f, To.Rotation().Yaw, 0.f),
				GetWorld()->GetDeltaSeconds(), WRTune(TEXT("creature.biteTrackRate"), 180.f)));
		}
		return;
	}
	if (SpecialPhase != 0 || TryStartSpecial(Self, Target, Dist))
	{
		return;  // TickSpecial runs it
	}
	if (Dist > Range)
	{
		FVector Dir = To.GetSafeNormal2D();
		if (Def->Archetype == TEXT("pack_hunter") && Dist > 500.f && Self->HuntTarget.Get() != Target)
		{
			// Pack members swing wide to come at the target from different angles (not at running prey: they'd never catch it).
			Dir = Dir.RotateAngleAxis(FlankAngle * FMath::Clamp((Dist - 500.f) / 800.f, 0.f, 1.f), FVector::UpVector);
		}
		if (Def->Archetype == TEXT("flyer") && !Self->HasTag(WRTags::Status_Staggered))
		{
			// Flyers circle high, then dive when close.
			const float WantZ = Target->GetActorLocation().Z + (Dist > 700.f ? 450.f : 0.f);
			Self->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
			Dir.Z = FMath::Clamp((WantZ - Self->GetActorLocation().Z) / 300.f, -1.f, 1.f);
		}
		Self->AddMovementInput(Dir, 1.f);
		return;
	}
	SetControlRotation(To.Rotation());
	if (Self->HuntTarget.Get() == Target)
	{
		// Prey can't block or dodge: a quick snap in reach (a swept bite would miss something running), keeping pace.
		const double Now = GetWorld()->GetTimeSeconds();
		if (Now >= NextSnapAt)
		{
			NextSnapAt = Now + FWRTuning::Get().Num(TEXT("creatureAI.bite.cooldown"), 1.2f);
			Self->SetActorRotation(To.GetSafeNormal2D().Rotation());
			Self->PlaySwing(EWRSwingKind::Snap, 0.4f);
			CreatureHit(Self, Target, TEXT("bite"));
		}
		Self->AddMovementInput(To.GetSafeNormal2D(), 1.f);
		return;
	}
	if (UAbilitySystemComponent* ASC = Self->GetAbilitySystemComponent(); ASC && ASC->TryActivateAbilityByClass(UWRGA_Bite::StaticClass()))
	{
		const float Windup = WRTune(TEXT("creature.biteTiming.windup"), 0.5f);
		BiteTrackUntil = GetWorld()->GetTimeSeconds() + Windup * WRTune(TEXT("creature.biteTrackFraction"), 0.5f);
		UE_LOG(LogWildreach, Verbose, TEXT("AI %s winds up bite at %s (%.2f s)"), *Self->GetName(), *Target->GetName(), Windup);
	}
}

AWRCreature* AWRCreatureAI::PickPrey(AWRCreature* Self) const
{
	const FWRCreatureDef* Def = Self->GetDef();
	if (!Def || Def->Diet != TEXT("carnivore"))
	{
		return nullptr;
	}
	AWRCreature* Best = nullptr;
	float BestDist = Def->AggroRadius;
	for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
	{
		const FWRCreatureDef* PreyDef = It->GetDef();
		if (*It == Self || !PreyDef || !It->IsAlive() || It->IsTamed() || It->IsUnconscious() || It->IsHidden() || !FWRCreatureDef::CanHunt(*Def, *PreyDef))
		{
			continue;
		}
		const float Dist = FVector::Dist(It->GetActorLocation(), Self->GetActorLocation());
		if (Dist < BestDist)
		{
			BestDist = Dist;
			Best = *It;
		}
	}
	return Best;
}

void AWRCreatureAI::UpdateSleep(AWRCreature* Self)
{
	const FWRCreatureDef* Def = Self->GetDef();
	if (Self->bRaider)
	{
		Self->SetAsleep(false);   // it came for a base: no rest until it leaves
		return;
	}
	const bool bNight = AWRGameState::IsNightIn(Self);
	// A hibernating den-sleeper (WRForestHollow) is always at its bedtime; a hit or a target still wakes it (bBusy).
	const bool bBedtime = Self->bHibernating || (Def->Activity == TEXT("diurnal") && bNight) || (Def->Activity == TEXT("nocturnal") && !bNight);
	const bool bBusy = Self->GetAggroTarget() || Self->IsFleeing() || Self->IsEating() || Self->HuntTarget.IsValid() || Self->WasWokenRecently();
	Self->SetAsleep(bBedtime && !bBusy);
}

namespace
{
	FString AttackKey(FName Kind, const TCHAR* Field) { return FString::Printf(TEXT("creatureAI.%s.%s"), *Kind.ToString(), Field); }
	float AttackNum(FName Kind, const TCHAR* Field, float Fallback) { return FWRTuning::Get().Num(AttackKey(Kind, Field), Fallback); }

	// A stomp's ring is set for a body of bodyRadius (a Woolly drudge's); a bigger body stomps a ring as much wider (a
	// Basaltback bites from further out than the drudge's ring would reach).
	float StompRadius(const AWRCreature* Self)
	{
		return AttackNum(TEXT("stomp"), TEXT("radius"), 320.f) * FMath::Max(1.f, Self->GetSimpleCollisionRadius() / AttackNum(TEXT("stomp"), TEXT("bodyRadius"), 90.f));
	}

	void CreatureHit(AWRCreature* Self, AWRCharacterBase* Victim, FName Kind)
	{
		FWRHit Hit;
		Hit.Instigator = Self;
		Hit.Damage = Self->Weapon.FlatDamage * AttackNum(Kind, TEXT("damageMult"), 1.3f);
		Hit.PoiseDamage = AttackNum(Kind, TEXT("poise"), 25.f);
		Hit.Element = WRTags::Element_Physical;
		Hit.Origin = Self->GetActorLocation();
		Hit.bMelee = true;
		Hit.bHeavy = true;
		// Its move's row (tuning creatureAI.<kind>): how hard it lands, whether a parry takes it, whether it passes under
		// a jump (a stomp's ring rolls along the ground).
		Hit.Impact = uint8(FMath::Clamp(FMath::RoundToInt(AttackNum(Kind, TEXT("impact"), 3.f)), 1, 5));
		Hit.bParryable = AttackNum(Kind, TEXT("parryable"), 0.f) > 0.f;
		Hit.bLow = AttackNum(Kind, TEXT("low"), 0.f) > 0.f;
		Hit.Tier = EWRHitTier::Heavy;
		UE_LOG(LogWildreach, Log, TEXT("AI %s %s hits %s"), *Self->GetName(), *Kind.ToString(), *Victim->GetName());
		// The knockback follows the real result (a blow on a remote player resolves when its defence has been judged).
		const float Knockback = AttackNum(Kind, TEXT("knockback"), 0.f);
		TWeakObjectPtr<AWRCreature> WeakSelf(Self);
		TWeakObjectPtr<AWRCharacterBase> WeakVictim(Victim);
		UWRCombatLibrary::ApplyHit(Victim, Hit, [WeakSelf, WeakVictim, Knockback](EWRHitResult Result)
		{
			AWRCreature* S = WeakSelf.Get();
			AWRCharacterBase* V = WeakVictim.Get();
			if (S && V && V->IsAlive() && Knockback > 0.f && (Result == EWRHitResult::Hit || Result == EWRHitResult::GuardBroken))
			{
				// A player's own push scale (the Gale Feather, the Bellwether talisman's knockbackTaken).
				const float K = Knockback * WRArtifacts::KnockScale(V);
				const FVector Push = (V->GetActorLocation() - S->GetActorLocation()).GetSafeNormal2D() * K + FVector(0.f, 0.f, K * 0.35f);
				V->LaunchCharacter(Push, true, true);
			}
		});
	}
}

bool AWRCreatureAI::TryStartSpecial(AWRCreature* Self, AWRCharacterBase* Target, float Dist)
{
	const FWRCreatureDef* Def = Self->GetDef();
	const double Now = GetWorld()->GetTimeSeconds();
	if (!Def || Def->Attacks.Num() == 0 || Self->HasTag(WRTags::Status_Staggered) || Self->GetCharacterMovement()->IsFalling())
	{
		return false;
	}
	for (const FName& Kind : Def->Attacks)
	{
		if (Now < SpecialReadyAt.FindRef(Kind) || ((Kind == TEXT("lunge") || Kind == TEXT("charge")) && Self->GetSpeedMultiplier() <= 0.f))
		{
			continue;  // cooling down, or rooted / frozen: no leaping or charging (it can still spit or stomp)
		}
		const float Min = Kind == TEXT("stomp") ? 0.f : AttackNum(Kind, TEXT("min"), 300.f);
		const float Max = Kind == TEXT("stomp") ? StompRadius(Self) + Target->GetSimpleCollisionRadius() - 20.f : AttackNum(Kind, TEXT("max"), 800.f);
		if (Dist < Min || Dist > Max)
		{
			continue;
		}
		const float Windup = AttackNum(Kind, TEXT("windup"), 0.5f);
		Special = Kind;
		SpecialPhase = 1;
		SpecialClock = Windup;
		SpecialTarget = Target;
		bSpecialHit = false;
		// Winding up (no backstab then: COMBAT-AND-LESSONS 1.3) and, on a big body, hyperarmor from the first tell to the
		// end of the move (1.5): the punish window after it is real.
		Self->SetCombatTag(WRTags::State_Windup, true);
		if (const FWRCreatureDef* D = Self->GetDef(); D && (D->bHyperarmor || D->Archetype == TEXT("boss")))
		{
			Self->SetCombatTag(WRTags::State_Hyperarmor, true);
		}
		SpecialDir = (Target->GetActorLocation() - Self->GetActorLocation()).GetSafeNormal2D();
		SpecialReadyAt.Add(Kind, Now + Windup + AttackNum(Kind, TEXT("cooldown"), 6.f));
		// Its attack clip, timed so the strike lands with the move (and paced to read differently for each).
		const EWRSwingKind Swing = Kind == TEXT("lunge") ? EWRSwingKind::Lunge : Kind == TEXT("charge") ? EWRSwingKind::Charge
			: Kind == TEXT("stomp") ? EWRSwingKind::Stomp : Kind == TEXT("spit") ? EWRSwingKind::Spit : EWRSwingKind::Bite;
		Self->PlaySwing(Swing, Windup);
		// Telegraphs: where the charge will run, the ring a stomp hits.
		const FVector Floor = Self->GetActorLocation() - FVector(0.f, 0.f, Self->GetSimpleCollisionHalfHeight() - 3.f);
		if (Kind == TEXT("charge"))
		{
			const float Length = Self->GetCharacterMovement()->GetMaxSpeed() * AttackNum(Kind, TEXT("speedMult"), 2.f) * AttackNum(Kind, TEXT("seconds"), 1.2f);
			AWRGroundMarker::Spawn(GetWorld(), Floor, SpecialDir.Rotation(), FVector2D(Length, Self->GetSimpleCollisionRadius()), true, FLinearColor(1.f, 0.35f, 0.1f), Windup);
		}
		else if (Kind == TEXT("stomp"))
		{
			const float Radius = StompRadius(Self);
			AWRGroundMarker::Spawn(GetWorld(), Floor, FRotator::ZeroRotator, FVector2D(Radius, Radius), false, FLinearColor(1.f, 0.2f, 0.05f), Windup);
		}
		UE_LOG(LogWildreach, Log, TEXT("AI %s winds up %s at %s"), *Self->GetName(), *Kind.ToString(), *Target->GetName());
		return true;
	}
	return false;
}

void AWRCreatureAI::TickSpecial(AWRCreature* Self, float DeltaSeconds)
{
	AWRCharacterBase* Target = SpecialTarget.Get();
	SpecialClock -= DeltaSeconds;
	// A blow that broke its poise (it had no hyperarmor), a freeze, a stance break or a crit cuts the move short.
	if (Self->HasTag(WRTags::Status_Staggered) || Self->HasTag(WRTags::Status_Frozen) || Self->HasTag(WRTags::State_BeingCrit))
	{
		UE_LOG(LogWildreach, Log, TEXT("AI %s's %s interrupted"), *Self->GetName(), *Special.ToString());
		EndSpecial(Self);
		return;
	}
	if (SpecialPhase == 1)
	{
		// Windup: it keeps facing the target (a charge commits to its line when it starts).
		if (Target && Special != TEXT("charge"))
		{
			SpecialDir = (Target->GetActorLocation() - Self->GetActorLocation()).GetSafeNormal2D();
		}
		if (!SpecialDir.IsNearlyZero())
		{
			Self->SetActorRotation(SpecialDir.Rotation());
		}
		if (SpecialClock > 0.f)
		{
			return;
		}
		SpecialPhase = 2;
		Self->SetCombatTag(WRTags::State_Windup, false);
		UE_LOG(LogWildreach, Log, TEXT("AI %s uses %s"), *Self->GetName(), *Special.ToString());
		if (Special == TEXT("lunge"))
		{
			// A leap at where the target will be when it lands (running prey included).
			const float Flight = 0.45f;
			const FVector Aim = Target ? Target->GetActorLocation() + Target->GetVelocity() * FVector(1.f, 1.f, 0.f) * Flight : Self->GetActorLocation() + SpecialDir * 400.f;
			const FVector Leap = (Aim - Self->GetActorLocation()) * FVector(1.f, 1.f, 0.f);
			const float Speed = AttackNum(Special, TEXT("speed"), 1100.f);
			SpecialDir = Leap.GetSafeNormal();
			Self->SetActorRotation(SpecialDir.Rotation());
			Self->LaunchCharacter(SpecialDir * FMath::Min(Speed, Leap.Size() / Flight) + FVector(0.f, 0.f, AttackNum(Special, TEXT("lift"), 380.f)), true, true);
			SpecialClock = 0.9f;
		}
		else if (Special == TEXT("charge"))
		{
			Self->SpeedBoost = AttackNum(Special, TEXT("speedMult"), 2.f);
			SpecialClock = AttackNum(Special, TEXT("seconds"), 1.2f);
		}
		else if (Special == TEXT("spit"))
		{
			// A glob of its element (fire / frost) at the target.
			const FWRCreatureDef* Def = Self->GetDef();
			const bool bFrost = Def && Def->Element == TEXT("frost");
			const FVector From = Self->MouthLocation();
			const FVector Aim = Target ? (Target->GetActorLocation() - From).GetSafeNormal() : SpecialDir;
			FActorSpawnParameters Params;
			Params.Owner = Self;
			Params.Instigator = Self;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (AWRProjectile* Glob = GetWorld()->SpawnActor<AWRProjectile>(AWRProjectile::StaticClass(), From, Aim.Rotation(), Params))
			{
				FWRHit Hit;
				Hit.Instigator = Self;
				Hit.Damage = Self->Weapon.FlatDamage * AttackNum(Special, TEXT("damageMult"), 0.8f);
				Hit.PoiseDamage = AttackNum(Special, TEXT("poise"), 10.f);
				Hit.Impact = uint8(FMath::Clamp(FMath::RoundToInt(AttackNum(Special, TEXT("impact"), 1.f)), 1, 5));
				Hit.bProjectile = true;
				Hit.Element = bFrost ? WRTags::Element_Frost : WRTags::Element_Fire;
				(bFrost ? Hit.FrostBuildup : Hit.BurnBuildup) = AttackNum(Special, TEXT("buildup"), 25.f);
				Glob->Init(Hit, AttackNum(Special, TEXT("speed"), 1800.f), bFrost ? FLinearColor(0.5f, 0.85f, 1.f) : FLinearColor(1.f, 0.45f, 0.05f));
			}
			EndSpecial(Self);
		}
		else if (Special == TEXT("stomp"))
		{
			// Everything hostile in the ring takes it (not a knocked-out creature: someone may be taming it).
			const float Radius = StompRadius(Self);
			WRFx::Broadcast(Self, TEXT("stomp"), Self->GetActorLocation() - FVector(0.f, 0.f, Self->GetSimpleCollisionHalfHeight()), FRotator::ZeroRotator, Radius / 100.f, TEXT("stomp"));
			for (TActorIterator<AWRCharacterBase> It(GetWorld()); It; ++It)
			{
				if (*It != Self && It->IsAlive() && Self->IsHostileTo(*It) && (!It->HasTag(WRTags::Status_Unconscious) || *It == SpecialTarget.Get()) && FVector::Dist2D(It->GetActorLocation(), Self->GetActorLocation()) < Radius + It->GetSimpleCollisionRadius())
				{
					CreatureHit(Self, *It, Special);
				}
			}
			EndSpecial(Self);
		}
		else
		{
			EndSpecial(Self);
		}
		return;
	}
	// Under way: a charge runs its line; both it and a lunge hit the first hostile they reach (passing over knocked-out ones).
	if (Special == TEXT("charge"))
	{
		Self->AddMovementInput(SpecialDir, 1.f);
	}
	if (!bSpecialHit)
	{
		for (TActorIterator<AWRCharacterBase> It(GetWorld()); It; ++It)
		{
			const float Reach = Self->GetSimpleCollisionRadius() + It->GetSimpleCollisionRadius() + AttackNum(Special, TEXT("reach"), 60.f);
			if (*It != Self && It->IsAlive() && Self->IsHostileTo(*It) && (!It->HasTag(WRTags::Status_Unconscious) || *It == SpecialTarget.Get()) && FVector::Dist(It->GetActorLocation(), Self->GetActorLocation()) < Reach)
			{
				bSpecialHit = true;
				CreatureHit(Self, *It, Special);
				break;
			}
		}
	}
	const bool bLanded = Special == TEXT("lunge") && SpecialClock < 0.6f && !Self->GetCharacterMovement()->IsFalling();
	if (SpecialClock <= 0.f || bLanded || (Special == TEXT("charge") && bSpecialHit))
	{
		EndSpecial(Self);
	}
}

void AWRCreatureAI::EndSpecial(AWRCreature* Self)
{
	Self->SpeedBoost = 1.f;
	SpecialPhase = 0;
	Special = NAME_None;
	SpecialTarget = nullptr;
	Self->SetCombatTag(WRTags::State_Windup, false);
	Self->SetCombatTag(WRTags::State_Hyperarmor, false);
}

void AWRCreatureAI::TickWild(AWRCreature* Self, float DeltaSeconds)
{
	const FWRCreatureDef* Def = Self->GetDef();
	if (SpecialPhase != 0)
	{
		TickSpecial(Self, DeltaSeconds);
		return;
	}
	if (RowPhase != 0)
	{
		TickRow(Self, DeltaSeconds);  // an attack row plays out (its punish included) before anything else
		return;
	}
	// The Storm peaks creatures' own moments (a Raiju in its strike, a Voltfang's grit roll, the Galeback ring, cornered
	// prey, the living world's beats): WRStormCreatures.
	if (FWRStormAI::TickWild(this, Self, DeltaSeconds))
	{
		return;
	}
	// The Swamp creatures' own moments (an ambush under the duckweed, a hold, a latch, a forced next row, the murder over
	// the dying, the yawn, the flash, a cornered peck, the shallows' stab): WRSwampCreatures.
	if (FWRSwampAI::TickWild(this, Self, DeltaSeconds))
	{
		return;
	}
	// The Wasteland's (a Riftmaw in its tear, a blink on its way, a latch, a catch, the Hush listening): WRVoidCreatures.
	if (FWRVoidAI::TickWild(this, Self, DeltaSeconds))
	{
		return;
	}
	// The Graveyard's (a buried hound, a stalker on its ceiling, a held grab, a moth down, a crow at a funeral).
	if (FWRGraveAI::TickWild(this, Self, DeltaSeconds))
	{
		return;
	}
	if (FWRCrystalAI::TickWild(this, Self, DeltaSeconds))
	{
		return;
	}
	// The Fungal caverns' (a hunter on its ceiling, a Rotmaw in its mound, a latch, a hold, the warm light, the beats).
	if (FWRFungalAI::TickWild(this, Self, DeltaSeconds))
	{
		return;
	}
	// The Sky's (a ring over its home node, a stoop on its line, grounded after, a hold, a parachute, a bloom's drift).
	if (FWRSkyAI::TickWild(this, Self, DeltaSeconds))
	{
		return;
	}
	// The Ocean's (a hole, buried in the sand, the shallows' edge, a herd asleep, a ring, a bait ball, a hold).
	if (FWROceanAI::TickWild(this, Self, DeltaSeconds))
	{
		return;
	}
	// The Desert's (the fin under the soft sand, the night ambush, the kite's circle, the bask, the herds' night).
	if (FWRDesertAI::TickWild(this, Self, DeltaSeconds))
	{
		return;
	}
	// The Ancient forest creatures' own moments (a perch over a trail, a log at rest, a hold, a heat ball, a raid, a
	// larder, the roar and the bugle, hovering, a cornered butt): WRForestCreatures.
	if (FWRForestAI::TickWild(this, Self, DeltaSeconds))
	{
		return;
	}
	if (Self->bRaidLeaving)
	{
		// The raid is over: away from the base at a trot, fighting no one (WRRaids takes it away out of sight).
		Self->SetAggroTarget(nullptr);
		Self->SpeedBoost = 1.f;
		if (Def->Archetype == TEXT("burrower") && Self->IsHidden())
		{
			Self->SetActorHiddenInGame(false);
			Self->SetActorEnableCollision(true);
			Self->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}
		const FVector Away = Self->GetActorLocation() - Self->RaidBase;
		Self->AddMovementInput(Away.IsNearlyZero() ? Self->GetActorForwardVector() : Away.GetSafeNormal2D(), 0.8f);
		return;
	}

	// The herd bolts after the first one (StartFleeing set the beat).
	if (Self->HerdFleeAt >= 0.0 && GetWorld()->GetTimeSeconds() >= Self->HerdFleeAt)
	{
		Self->HerdFleeAt = -1.0;
		if (!Self->IsFleeing() && !Self->IsUnconscious()) Self->StartFleeing(Self->HerdFleeFrom.Get(), TEXT("the herd bolts"));
	}

	ThinkTimer -= DeltaSeconds;
	if (ThinkTimer <= 0.f)
	{
		ThinkTimer = 0.25f;
		UpdateSleep(Self);
		// Morale: badly hurt, or hurt with the pack falling around it, it runs (bosses and minions never do).
		const UWRAttributeSet* A = Self->GetAttributes();
		const float Health = A ? A->GetHealth() / FMath::Max(1.f, A->GetMaxHealth()) : 1.f;
		if (!Self->IsFleeing() && Self->SinceHit() < 10.f && Def->Behavior != TEXT("passive"))
		{
			AActor* Threat = Self->GetAggroTarget() ? Self->GetAggroTarget() : Self->GetFleeFrom();
			if (Health < WRTune(TEXT("creatureAI.fleeHealth"), 0.25f))
			{
				Self->StartFleeing(Threat, TEXT("badly hurt"));
			}
			else if (Self->RecentPackLoss() && Health < WRTune(TEXT("creatureAI.packFleeHealth"), 0.5f))
			{
				Self->StartFleeing(Threat, TEXT("the pack is breaking"));
			}
		}
		const AWRCharacterBase* Current = Cast<AWRCharacterBase>(Self->GetAggroTarget());
		if (Self->IsFleeing() || Self->IsEating())
		{
			// Running or feeding: no new fights.
		}
		else if (!Current || !Current->IsAlive() || (Current->IsCreature() && Current->GetTameOwner().IsEmpty()))
		{
			// A survivor or a tame in range comes first (a hunter drops its prey for one); then, if hungry, prey.
			AActor* Picked = PickTarget(Self);
			if (Picked)
			{
				// Turning on someone from its calm (not stung into it): the threat display first, head low and eyes on
				// them, its growl (the aggro call) giving the read before the first charge (cookpass-creatures 3.2).
				const bool bFresh = !Current && Def->Behavior == TEXT("aggressive") && Def->Archetype != TEXT("boss") && Def->Role != TEXT("minion")
					&& !Self->bRaider && !Def->bPortalOnly && Self->SinceHit() > WRTune(TEXT("creatureAI.threat.notAfterHit"), 5.f);
				if (bFresh)
				{
					float Hold = WRTune(*FString::Printf(TEXT("creatureAI.threat.%s"), *Def->Archetype.ToString()), WRTune(TEXT("creatureAI.threat.default"), 0.7f));
					if (Def->Tier == TEXT("highland")) Hold *= WRTune(TEXT("creatureAI.threat.highlandMult"), 1.3f);
					ThreatUntil = GetWorld()->GetTimeSeconds() + Hold;
					ThreatOf = Picked;
				}
				Self->HuntTarget = nullptr;
				Self->SetAggroTarget(Picked);
			}
			else if (!Current || !Current->IsAlive())
			{
				AWRCreature* Prey = Self->IsHungry() && !Self->IsAsleep() && !Self->bRaider ? PickPrey(Self) : nullptr;
				if (Prey)
				{
					UE_LOG(LogWildreach, Log, TEXT("AI %s hunts %s"), *Self->GetName(), *Prey->GetName());
				}
				Self->HuntTarget = Prey;
				Self->SetAggroTarget(Prey);
			}
		}
	}

	AWRCharacterBase* Target = Cast<AWRCharacterBase>(Self->GetAggroTarget());
	if (Target && !Target->IsAlive())
	{
		Self->SetAggroTarget(nullptr);
		Target = nullptr;
	}
	const bool bOnHunt = Target && Self->HuntTarget.Get() == Target;
	// (A raider's home is the base it came for, and it chases further from it.)
	const float Leash = bOnHunt ? WRTune(TEXT("creatureAI.huntLeash"), 8000.f) : Self->bRaider ? WRTune(TEXT("raid.leash"), 9000.f) : WRTune(TEXT("creature.leashDistance"), 4000.f);
	if (Target && FVector::Dist(Self->GetActorLocation(), Self->GetHome()) > Leash)
	{
		// Gave up the chase (a hunt runs further): head home.
		if (Self->HuntTarget.IsValid())
		{
			Self->HuntFailed();
		}
		Self->SetAggroTarget(nullptr);
		Target = nullptr;
	}

	if (Self->HuntTarget.IsValid() && GetWorld()->GetTimeSeconds() >= NextChaseLogAt)
	{
		NextChaseLogAt = GetWorld()->GetTimeSeconds() + 3.0;
		UE_LOG(LogWildreach, Verbose, TEXT("AI %s chasing %s at %.0f cm (%.0f from home)"), *Self->GetName(), *GetNameSafe(Self->HuntTarget.Get()),
			FVector::Dist2D(Self->HuntTarget->GetActorLocation(), Self->GetActorLocation()), FVector::Dist2D(Self->GetActorLocation(), Self->GetHome()));
	}
	// Running for its life: away from the threat, a little faster than usual.
	if (Self->IsFleeing())
	{
		Self->SetMood(EWRCreatureMood::Flee, Self->GetFleeFrom());
		Self->SpeedBoost = WRTune(TEXT("creatureAI.fleeSpeedMult"), 1.2f);
		const AActor* From = Self->GetFleeFrom();
		FVector Away = From ? Self->GetActorLocation() - From->GetActorLocation() : Self->GetActorLocation() - Self->GetHome();
		// A swimmer slips into the sea: away from the threat, bent seaward (cooks/build-taming.md 2.5).
		if (Def->SwimSpeed > 0.f)
		{
			if (const UWRWaterSubsystem* Water = UWRWaterSubsystem::Get(Self))
			{
				const FVector Sea = -Water->ShoreDirection(Self);
				if (!Sea.IsNearlyZero()) Away = Away.GetSafeNormal2D() + Sea.GetSafeNormal2D() * 1.5f;
			}
		}
		Self->AddMovementInput(Away.IsNearlyZero() ? Self->GetActorForwardVector() : Away.GetSafeNormal2D(), 1.f);
		return;
	}
	// In pursuit of prey it runs flat out (slow prey gets caught, fast prey can still get away).
	Self->SpeedBoost = Self->HuntTarget.IsValid() && Target == Self->HuntTarget.Get() ? WRTune(TEXT("creatureAI.huntSpeedMult"), 1.3f) : 1.f;
	if (Self->IsEating())
	{
		Self->SetMood(EWRCreatureMood::Eat);
		return;  // over its kill
	}

	// Burrowers stay underground until they have a target.
	if (Def->Archetype == TEXT("burrower"))
	{
		// (A raider stays up: it's at the base's walls.)
		const bool bWantHidden = Target == nullptr && !Self->bRaider && WRTune(TEXT("creature.burrowHide"), 1.f) > 0.f;  // 0 = always visible (art checks)
		if (Self->IsHidden() != bWantHidden)
		{
			Self->SetActorHiddenInGame(bWantHidden);
			Self->SetActorEnableCollision(!bWantHidden);
			// Without collision nothing holds it up: buried, it waits where it is instead of falling out of the world.
			if (bWantHidden) Self->GetCharacterMovement()->DisableMovement();
			else Self->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}
	}

	// Passive creatures flee from a predator hunting them. Survivors: passive and neutral ones stare at one who comes
	// near and a passive one bolts when flushed (TickWary below; anyone who hurt them already sent them running).
	if (Def->Behavior == TEXT("passive"))
	{
		for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
		{
			// It bolts in bursts: after a run it needs creatureAI.preyRestSeconds before it can bolt again (a bite still sends it).
			if (It->HuntTarget.Get() == Self && It->IsAlive() && Self->CanBoltAgain()
				&& FVector::Dist(It->GetActorLocation(), Self->GetActorLocation()) < WRTune(TEXT("creatureAI.preyNoticeRadius"), 1500.f))
			{
				Self->StartFleeing(*It, TEXT("hunted"));
				return;
			}
		}
	}

	if (!Target && !Self->bRaider && TickWary(Self))
	{
		return;
	}

	if (Target)
	{
		// The threat display: it stands, faces them and holds, unless they close to its reach or strike it first.
		if (GetWorld()->GetTimeSeconds() < ThreatUntil && ThreatOf.Get() == Target)
		{
			const FVector To = Target->GetActorLocation() - Self->GetActorLocation();
			const float Reach = Def->AttackRange + Target->GetSimpleCollisionRadius() + Self->GetSimpleCollisionRadius() + WRTune(TEXT("creatureAI.threat.breakMargin"), 100.f);
			if (To.Size2D() > Reach && Self->SinceHit() > 0.3f)
			{
				Self->SetActorRotation(FMath::RInterpConstantTo(Self->GetActorRotation(), FRotator(0.f, To.Rotation().Yaw, 0.f), DeltaSeconds,
					WRTune(TEXT("creatureAI.threat.turnRate"), 240.f)));
				Self->SetMood(EWRCreatureMood::Threat, Target);
				return;
			}
			ThreatUntil = 0.0;
		}
		Self->SetMood(EWRCreatureMood::Calm);
		ChaseAndBite(Self, Target);
		return;
	}
	if (Self->bRaider)
	{
		TickRaid(Self, DeltaSeconds);
		return;
	}

	// Idle: drift around home (or lie still, asleep).
	if (Def->Archetype == TEXT("flyer"))
	{
		Self->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
	if (Self->IsAsleep())
	{
		Self->SetMood(EWRCreatureMood::Calm);
		return;
	}
	// A beat under way (grazing, sniffing, scanning, preening): it stands for it (a travelling pack doesn't stop).
	if (Self->GetPackHeading().IsNearlyZero() && GetWorld()->GetTimeSeconds() < BeatUntil)
	{
		TickBeat(Self, true);
		return;
	}
	WanderClock -= DeltaSeconds;
	if (WanderClock <= 0.f)
	{
		WanderClock = FMath::FRandRange(4.f, 9.f);
		WanderGoal = FVector(FMath::RandPointInCircle(Def->Archetype == TEXT("herd") ? 900.f : 400.f), 0.f);
	}
	// A spot near home, and home may be on the move (a pack travelling): then a little ahead of it, at a walk, and one
	// that has fallen behind hurries to catch up.
	const FVector2D Heading = Self->GetPackHeading();
	const bool bTravelling = !Heading.IsNearlyZero();
	const FVector ToGoal = Self->GetHome() + WanderGoal + FVector(Heading * WRTune(TEXT("wildlife.leadDistance"), 400.f), 0.f) - Self->GetActorLocation();
	if (ToGoal.Size2D() > 150.f)
	{
		TickBeat(Self, false);
		Self->AddMovementInput(ToGoal.GetSafeNormal2D(), !bTravelling ? 0.4f : ToGoal.Size2D() > WRTune(TEXT("wildlife.catchUpDistance"), 2500.f) ? 0.95f : WRTune(TEXT("wildlife.travelInput"), 0.55f));
	}
	else
	{
		TickBeat(Self, !bTravelling);   // at its spot: a beat now and then
	}
}

bool AWRCreatureAI::TickBeat(AWRCreature* Self, bool bStill)
{
	// Calm beats (cookpass-creatures 3.2): what it does when it has stopped, by what it eats. Grazers graze and look
	// round (less in a big herd: the group-size effect), hunters work a scent, birds preen; then it moves on.
	const double Now = GetWorld()->GetTimeSeconds();
	if (!bStill)
	{
		BeatUntil = 0.0;
		Self->SetMood(EWRCreatureMood::Calm);
		return false;
	}
	if (Now < BeatUntil)
	{
		Self->SetMood(BeatMood);
		return true;
	}
	if (Now < NextBeatAt || WRTune(TEXT("creatureAI.beat.enabled"), 1.f) <= 0.f)
	{
		Self->SetMood(EWRCreatureMood::Calm);
		return false;
	}
	const FWRCreatureDef* Def = Self->GetDef();
	const bool bFlyer = Def && Def->Archetype == TEXT("flyer");
	const bool bHunter = Def && (Def->Diet == TEXT("carnivore") || Def->Behavior == TEXT("aggressive"));
	const int32 Pack = Self->Spawner.IsValid() ? FMath::Max(1, Self->Spawner->Count) : 1;
	const float ScanShare = FMath::Clamp(3.f / Pack, WRTune(TEXT("creatureAI.beat.minScanShare"), 0.3f), 1.f);
	float Graze = 0.f, Sniff = 0.f, Scan = 0.f, Preen = 0.f;
	if (bFlyer)
	{
		Preen = WRTune(TEXT("creatureAI.beat.flyer.preen"), 0.5f);
		Scan = WRTune(TEXT("creatureAI.beat.flyer.scan"), 0.5f);
	}
	else if (bHunter)
	{
		Sniff = WRTune(TEXT("creatureAI.beat.hunter.sniff"), 0.45f);
		Scan = WRTune(TEXT("creatureAI.beat.hunter.scan"), 0.4f);
		Preen = WRTune(TEXT("creatureAI.beat.hunter.preen"), 0.15f);
	}
	else
	{
		Graze = WRTune(TEXT("creatureAI.beat.grazer.graze"), 0.55f);
		Scan = WRTune(TEXT("creatureAI.beat.grazer.scan"), 0.3f) * ScanShare;
		Preen = WRTune(TEXT("creatureAI.beat.grazer.preen"), 0.15f);
	}
	// A hungry tame grazes / sniffs more (it's looking for food).
	if (Self->IsTamed() && Self->TameRep.Hunger < WRTune(TEXT("anim.hungry.below"), 25.f))
	{
		Graze *= 2.f;
		Sniff *= 2.f;
	}
	const float Roll = FMath::FRand() * FMath::Max(0.01f, Graze + Sniff + Scan + Preen);
	BeatMood = Roll < Graze ? EWRCreatureMood::Graze : Roll < Graze + Sniff ? EWRCreatureMood::Sniff : Roll < Graze + Sniff + Scan ? EWRCreatureMood::Scan : EWRCreatureMood::Preen;
	BeatUntil = Now + FMath::FRandRange(WRTune(TEXT("creatureAI.beat.secondsMin"), 3.f), WRTune(TEXT("creatureAI.beat.secondsMax"), 8.f));
	NextBeatAt = BeatUntil + FMath::FRandRange(WRTune(TEXT("creatureAI.beat.gapMin"), 2.f), WRTune(TEXT("creatureAI.beat.gapMax"), 6.f));
	WanderClock = FMath::Max(WanderClock, float(BeatUntil - Now) + 0.5f);   // the wander waits for it
	Self->SetMood(BeatMood);
	return true;
}

bool AWRCreatureAI::TickWary(AWRCreature* Self)
{
	// The wary stare (cookpass-creatures 3.2; RDR2's deer, real flight-initiation distances): a grazer or a neutral herd
	// stops and stares, head up, at the nearest survivor inside its notice range (sneaking shortens it); a passive one
	// bolts when that survivor comes on at more than a walk inside its flush range (a sprint flushes it from further), the
	// herd behind it. Walking slowly up to it (to offer food) never flushes it.
	const FWRCreatureDef* Def = Self->GetDef();
	if (!Def || Self->IsAsleep() || Self->IsUnconscious() || Self->bRaider || Self->GetRider() || WRTune(TEXT("creatureAI.wary.enabled"), 1.f) <= 0.f
		|| (Def->Behavior != TEXT("passive") && Def->Behavior != TEXT("neutral")))
	{
		return false;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const float Notice = WRTune(TEXT("creatureAI.wary.notice"), 2800.f);
	AWRCharacter* Watcher = nullptr;
	float Best = TNumericLimits<float>::Max();
	for (TActorIterator<AWRCharacter> It(GetWorld()); It; ++It)
	{
		if (!It->IsAlive())
		{
			continue;
		}
		const float Range = Notice * FMath::Max(0.3f, 1.f + UWRLifeSkillsComponent::StatFor(*It, TEXT("aggroRadius")));
		const float D = float(FVector::Dist(It->GetActorLocation(), Self->GetActorLocation()));
		if (D < Range && D < Best)
		{
			Best = D;
			Watcher = *It;
		}
	}
	// Used to them: someone who has kept their distance for a while is let be (it goes back to its day) until they come
	// a good deal closer or the calm runs out.
	if (Watcher && Now < Self->WaryCalmUntil && Best > WRTune(TEXT("creatureAI.wary.flush"), 900.f) * WRTune(TEXT("creatureAI.wary.calmBreakMult"), 1.5f))
	{
		Watcher = nullptr;
	}
	if (Watcher)
	{
		if (Self->WaryOf.Get() != Watcher || Now >= Self->WaryUntil) Self->WaryStartAt = Now;
		if (Now - Self->WaryStartAt > WRTune(TEXT("creatureAI.wary.maxStare"), 12.f))
		{
			Self->WaryCalmUntil = Now + WRTune(TEXT("creatureAI.wary.calmSeconds"), 25.f);
			Self->WaryOf = nullptr;
			return false;
		}
		Self->WaryOf = Watcher;
		Self->WaryUntil = Now + WRTune(TEXT("creatureAI.wary.holdSeconds"), 2.f);
		if (Def->Behavior == TEXT("passive") && Self->CanBoltAgain())
		{
			const FVector Vel = Watcher->GetVelocity();
			const FVector Toward = (Self->GetActorLocation() - Watcher->GetActorLocation()).GetSafeNormal2D();
			const float Speed = float(Vel.Size2D());
			const bool bComing = Speed > 1.f && FVector::DotProduct(Vel.GetSafeNormal2D(), Toward) > WRTune(TEXT("creatureAI.wary.approachDot"), 0.4f);
			const float Flush = WRTune(TEXT("creatureAI.wary.flush"), 900.f) * (Speed > WRTune(TEXT("creatureAI.wary.sprintSpeed"), 600.f) ? WRTune(TEXT("creatureAI.wary.sprintMult"), 2.f) : 1.f);
			if (bComing && Speed > WRTune(TEXT("creatureAI.wary.flushSpeed"), 250.f) && Best < Flush)
			{
				Self->StartFleeing(Watcher, TEXT("flushed"));
				return true;
			}
		}
	}
	AActor* Of = Self->WaryOf.Get();
	if (!Of || Now >= Self->WaryUntil)
	{
		Self->WaryOf = nullptr;
		return false;
	}
	// Standing still, it turns its body to them once they're well off to one side (its head covers the rest).
	const FVector To = Of->GetActorLocation() - Self->GetActorLocation();
	if (FMath::Abs(FMath::FindDeltaAngleDegrees(Self->GetActorRotation().Yaw, To.Rotation().Yaw)) > WRTune(TEXT("creatureAI.wary.turnBeyond"), 70.f))
	{
		Self->SetActorRotation(FMath::RInterpConstantTo(Self->GetActorRotation(), FRotator(0.f, To.Rotation().Yaw, 0.f), GetWorld()->GetDeltaSeconds(),
			WRTune(TEXT("creatureAI.wary.turnRate"), 120.f)));
	}
	BeatUntil = 0.0;
	Self->SetMood(EWRCreatureMood::Wary, Of);
	return true;
}

namespace
{
	/** A piece's extent to bite at: its own colliding parts and its prop (a Hearth, a station), or a metre round it. */
	FBox RaidPieceBox(const AWRBuildPiece* Piece)
	{
		FBox Box = Piece->GetComponentsBoundingBox(false);
		if (const AActor* Child = Piece->GetChild())
		{
			const FBox ChildBox = Child->GetComponentsBoundingBox(false);
			if (ChildBox.IsValid) Box += ChildBox;
		}
		return Box.IsValid ? Box : FBox::BuildAABB(Piece->GetActorLocation(), FVector(100.f));
	}

	/** How far a raider's mouth is from a piece across the ground (0: standing over or against it). */
	float RaidGap(const AWRCreature* Self, const AWRBuildPiece* Piece)
	{
		const FVector At = Self->GetActorLocation();
		return FMath::Max(0.f, static_cast<float>(FVector::Dist2D(RaidPieceBox(Piece).GetClosestPointTo(At), At)) - Self->GetSimpleCollisionRadius());
	}
}

AWRBuildPiece* AWRCreatureAI::PickRaidPiece(AWRCreature* Self) const
{
	// The nearest piece of the claim, so the wall in its way is the one it breaks; foundations (they carry the rest) and
	// the claim totem count as further off, so walls, doors and what's inside go first.
	AWRBuildPiece* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	const float Reach = Self->RaidRadius + 1500.f;
	const float FoundationPenalty = WRTune(TEXT("raid.foundationPenalty"), 400.f);
	const float TotemPenalty = WRTune(TEXT("raid.totemPenalty"), 900.f);
	for (TActorIterator<AWRBuildPiece> It(GetWorld()); It; ++It)
	{
		AWRBuildPiece* Piece = *It;
		if (Piece->bGhost || Piece->IsActorBeingDestroyed() || !FWRSocialRules::CanShare(Piece->OwnerName, Self->RaidOwner)
			|| FVector::Dist2D(Piece->GetActorLocation(), Self->RaidBase) > Reach)
		{
			continue;
		}
		const FWRPieceDef* PieceDef = Piece->GetDef();
		// (A broken Hearth is done with: it stays, broken, until it's repaired.)
		if (const AWRHearth* Hearth = Cast<AWRHearth>(Piece->GetChild()); Hearth && Hearth->IsBroken())
		{
			continue;
		}
		float Score = RaidGap(Self, Piece);
		if (Piece->PieceId.ToString().Contains(TEXT("foundation"))) Score += FoundationPenalty;
		if (PieceDef && PieceDef->Kind == TEXT("totem")) Score += TotemPenalty;
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Piece;
		}
	}
	return Best;
}

void AWRCreatureAI::TickRaid(AWRCreature* Self, float DeltaSeconds)
{
	const FWRCreatureDef* Def = Self->GetDef();
	const double Now = GetWorld()->GetTimeSeconds();
	Self->SpeedBoost = 1.f;
	if (Def->Archetype == TEXT("flyer"))
	{
		Self->GetCharacterMovement()->SetMovementMode(MOVE_Walking);   // down on the ground to bite at walls
	}
	// A bite under way lands when its wind-up is over (as a bite at a survivor would).
	if (RaidBiteLandsAt >= 0.0 && Now >= RaidBiteLandsAt)
	{
		RaidBiteLandsAt = -1.0;
		AWRBuildPiece* Bitten = RaidBitePiece.Get();
		if (Bitten && !Bitten->IsActorBeingDestroyed() && RaidGap(Self, Bitten) <= Def->AttackRange)
		{
			const FWRPieceDef* PieceDef = Bitten->GetDef();
			const bool bWood = PieceDef && PieceDef->Material == TEXT("wood");
			const FVector At = RaidPieceBox(Bitten).GetClosestPointTo(Self->MouthLocation());
			WRFx::Broadcast(Self, bWood ? TEXT("gather.wood") : TEXT("hit.dust"), At, (Self->GetActorLocation() - At).GetSafeNormal().Rotation(), 1.f, bWood ? TEXT("gather.wood") : TEXT("hit.block"));
			const float Difficulty = FMath::Max(0.1f, WRTune(TEXT("server.creatureDifficulty"), 1.f));
			const float Damage = Def->Damage * Difficulty * WRTune(TEXT("raid.pieceDamageMult"), 1.5f);
			const FString Name = Bitten->GetName(), Kind = Bitten->PieceId.ToString();
			Bitten->TakeBuildDamage(Damage, Self);
			UE_LOG(LogWildreach, Log, TEXT("RAID %s bit %s (%s) for %.0f: %s"), *Self->GetName(), *Name, *Kind, Damage,
				IsValid(Bitten) && !Bitten->IsActorBeingDestroyed() ? *FString::Printf(TEXT("%.0f left"), Bitten->Health) : TEXT("broken"));
		}
		RaidBitePiece = nullptr;
	}
	if (Self->HasTag(WRTags::State_Attacking) || RaidBiteLandsAt >= 0.0)
	{
		return;   // mid-bite
	}
	RaidPickClock -= DeltaSeconds;
	if (RaidPickClock <= 0.f || !RaidPiece.IsValid() || RaidPiece->IsActorBeingDestroyed())
	{
		RaidPickClock = 1.f;
		RaidPiece = PickRaidPiece(Self);
	}
	AWRBuildPiece* Piece = RaidPiece.Get();
	if (!Piece)
	{
		// Nothing of the claim's left to break: it prowls the middle of it for anyone who comes back.
		const FVector ToBase = Self->RaidBase - Self->GetActorLocation();
		if (ToBase.Size2D() > 400.f) Self->AddMovementInput(ToBase.GetSafeNormal2D(), 0.5f);
		return;
	}
	const FVector At = RaidPieceBox(Piece).GetClosestPointTo(Self->GetActorLocation());
	const FVector To = At - Self->GetActorLocation();
	if (RaidGap(Self, Piece) > Def->AttackRange * 0.6f)
	{
		Self->AddMovementInput(To.GetSafeNormal2D(), 1.f);
		return;
	}
	if (!To.IsNearlyZero()) Self->SetActorRotation(FRotator(0.f, To.Rotation().Yaw, 0.f));
	if (Now >= NextRaidBiteAt)
	{
		const float Windup = WRTune(TEXT("creature.biteTiming.windup"), 0.5f);
		NextRaidBiteAt = Now + WRTune(TEXT("raid.biteSeconds"), 1.6f);
		RaidBiteLandsAt = Now + Windup;
		RaidBitePiece = Piece;
		Self->PlaySwing(EWRSwingKind::Bite, Windup + WRTune(TEXT("creature.biteTiming.active"), 0.15f));
	}
}

void AWRCreatureAI::TickSiege(AWRCreature* Self, float DeltaSeconds)
{
	const FWRCreatureDef* Def = Self->GetDef();
	const double Now = GetWorld()->GetTimeSeconds();
	// A bite under way lands when its wind-up is over, through the raid rule (a tame bites a piece at raiding.tameBite
	// of its bite; its element is its path there: a fire tame burns wood x2).
	if (RaidBiteLandsAt >= 0.0 && Now >= RaidBiteLandsAt)
	{
		RaidBiteLandsAt = -1.0;
		AWRBuildPiece* Bitten = RaidBitePiece.Get();
		if (Def && Bitten && !Bitten->IsActorBeingDestroyed() && RaidGap(Self, Bitten) <= Def->AttackRange)
		{
			const FWRPieceDef* PieceDef = Bitten->GetDef();
			const bool bWood = PieceDef && PieceDef->Material == TEXT("wood");
			const FVector At = RaidPieceBox(Bitten).GetClosestPointTo(Self->MouthLocation());
			WRFx::Broadcast(Self, bWood ? TEXT("gather.wood") : TEXT("hit.dust"), At, (Self->GetActorLocation() - At).GetSafeNormal().Rotation(), 1.f, bWood ? TEXT("gather.wood") : TEXT("hit.block"));
			FWRRaiding::DamagePiece(Bitten, Self->Weapon.FlatDamage * WRTune(TEXT("raiding.tameBite"), 0.5f), EWRRaidSource::Tame, Self, Self->TamedBy, Self->Weapon.Element);
		}
		RaidBitePiece = nullptr;
	}
	if (!Def || Self->HasTag(WRTags::State_Attacking) || RaidBiteLandsAt >= 0.0) return;
	AWRBuildPiece* Piece = Self->SiegePiece.Get();
	if (!Piece || Piece->IsActorBeingDestroyed() || !FWRRaiding::MayRaid(Piece, Self->TamedBy))
	{
		// That one's down: the next piece of the same owner within reach, so a pack works along a wall line.
		const FString PieceOwner = Piece ? Piece->OwnerName : FString();
		const FVector From = Piece ? Piece->GetActorLocation() : Self->GetActorLocation();
		AWRBuildPiece* Next = nullptr;
		float Best = FMath::Square(WRTune(TEXT("raiding.tames.nextCm"), 800.f));
		if (!PieceOwner.IsEmpty())
		{
			for (TActorIterator<AWRBuildPiece> It(GetWorld()); It; ++It)
			{
				if (*It == Piece || It->bGhost || It->IsActorBeingDestroyed() || !FWRSocialRules::CanShare(PieceOwner, It->OwnerName) || !FWRRaiding::MayRaid(*It, Self->TamedBy)) continue;
				const float D = FVector::DistSquared(It->GetActorLocation(), From);
				if (D < Best) { Best = D; Next = *It; }
			}
		}
		Self->SiegePiece = Next;
		Piece = Next;
		if (!Piece) return;
	}
	const FVector At = RaidPieceBox(Piece).GetClosestPointTo(Self->GetActorLocation());
	const FVector To = At - Self->GetActorLocation();
	if (RaidGap(Self, Piece) > Def->AttackRange * 0.6f)
	{
		Self->AddMovementInput(To.GetSafeNormal2D(), 1.f);
		return;
	}
	if (!To.IsNearlyZero()) Self->SetActorRotation(FRotator(0.f, To.Rotation().Yaw, 0.f));
	if (Now >= NextRaidBiteAt)
	{
		const float Windup = WRTune(TEXT("creature.biteTiming.windup"), 0.5f);
		NextRaidBiteAt = Now + WRTune(TEXT("raid.biteSeconds"), 1.6f);
		RaidBiteLandsAt = Now + Windup;
		RaidBitePiece = Piece;
		Self->PlaySwing(EWRSwingKind::Bite, Windup + WRTune(TEXT("creature.biteTiming.active"), 0.15f));
	}
}

FWRTameWay& AWRCreatureAI::Way()
{
	if (!TameWay.IsValid()) TameWay = MakeShared<FWRTameWay>();
	return *TameWay;
}

void AWRCreatureAI::TickTame(AWRCreature* Self, float DeltaSeconds)
{
	Self->SpeedBoost = 1.f;
	Self->SetAsleep(false);
	// A soulbound tame down from a fall lies still till it wakes (cooks/cookpass-taming.md 3.10).
	if (Self->TameRep.bSoulDown)
	{
		Self->SetAggroTarget(nullptr);
		return;
	}
	// Called (cooks/cookpass-taming.md 3.8, 3.9): to its rider's side at a run, or into a stable's gate.
	if (AActor* CallTo = Self->CallTo.Get(); CallTo && GetWorld()->GetTimeSeconds() < Self->CallUntil && !Self->GetRider())
	{
		const AWRBuildPiece* Stable = Cast<AWRBuildPiece>(CallTo);
		const FVector Goal = Stable ? FWRTaming::StableGate(Stable) : CallTo->GetActorLocation() + CallTo->GetActorRightVector() * WRTune(TEXT("tame.call.side"), 300.f);
		const FVector To = Goal - Self->GetActorLocation();
		UWRCharacterMovementComponent* Move = Cast<UWRCharacterMovementComponent>(Self->GetCharacterMovement());
		if (To.Size2D() > (Stable ? 60.f : WRTune(TEXT("tame.call.stop"), 120.f)))
		{
			const bool bRun = To.Size2D() > WRTune(TEXT("tame.call.runFrom"), 2000.f);
			if (Move) Move->bWantsToSprint = bRun;
			// Easing in over the last few metres (it brakes, not stops dead), round any wall between (WRTameWay).
			const FVector Dir = Way().Toward(Self, Goal, Stable ? 60.f : WRTune(TEXT("tame.call.stop"), 120.f), Stable ? nullptr : CallTo);
			if (!Dir.IsNearlyZero()) Self->AddMovementInput(Dir, FMath::Clamp(To.Size2D() / 600.f, 0.35f, 1.f));
			return;
		}
		if (Move) Move->bWantsToSprint = false;
		Way().Settle();
		if (!Stable)
		{
			// Arrived: stand alongside, facing the way its rider faces.
			Self->SetActorRotation(FRotator(0.f, CallTo->GetActorRotation().Yaw, 0.f));
			Self->CallTo = nullptr;
		}
		return;
	}
	if (SpecialPhase != 0)
	{
		TickSpecial(Self, DeltaSeconds);
		return;
	}
	if (RowPhase != 0)
	{
		TickRow(Self, DeltaSeconds);
		return;
	}
	// Find the owner's body.
	AWRCharacter* OwnerBody = nullptr;
	for (TActorIterator<AWRCharacter> It(GetWorld()); It; ++It)
	{
		const APlayerState* PS = It->GetPlayerState();
		if (PS && PS->GetPlayerName() == Self->TamedBy) { OwnerBody = *It; break; }
	}
	if (Self->IsHidden())
	{
		Self->SetActorHiddenInGame(false);
		Self->SetActorEnableCollision(true);
	}

	// Fight the owner's target (or whatever attacks us) when aggressive.
	AWRCharacterBase* Target = Cast<AWRCharacterBase>(Self->GetAggroTarget());
	// Lonely Tide (its owner's artifact): it won't fight.
	if (Self->bTameAggressive && OwnerBody && OwnerBody->CombatTarget.IsValid() && OwnerBody->CombatTarget->IsAlive() && Self->IsHostileTo(OwnerBody->CombatTarget.Get()) && !WRArtifacts::Has(OwnerBody, TEXT("tames_wait")))
	{
		Target = OwnerBody->CombatTarget.Get();
	}
	// Not a knocked-out creature (no threat, and likely the owner's next tame), and a tame told to stay guards its post.
	if (Target && (!Target->IsAlive() || !Self->bTameAggressive || Target->HasTag(WRTags::Status_Unconscious) || (OwnerBody && WRArtifacts::Has(OwnerBody, TEXT("tames_wait")))
		|| (OwnerBody && FVector::Dist(Target->GetActorLocation(), OwnerBody->GetActorLocation()) > 2500.f)
		|| (Self->TameOrder == EWRTameOrder::Stay && FVector::Dist(Target->GetActorLocation(), Self->GetHome()) > WRTune(TEXT("taming.stayGuardRadius"), 1500.f))))
	{
		Target = nullptr;
	}
	Self->SetAggroTarget(Target);
	if (Target)
	{
		ChaseAndBite(Self, Target);
		return;
	}
	// A Stormkite out scouting for its owner (WRStormCreatures).
	if (FWRStormAI::TickTame(this, Self, DeltaSeconds))
	{
		return;
	}
	// A Lanterntoad riding its owner's shoulder pouch while they swim (WRSwampCreatures).
	if (FWRSwampAI::TickTame(this, Self, DeltaSeconds))
	{
		return;
	}
	// A forest tame's own work: a Glimmerfinch flock's sweep, a Hiveback at its hive, a Truffler digging (WRForestCreatures).
	if (FWRGraveAI::TickTame(this, Self, DeltaSeconds))
	{
		return;
	}
	if (FWRCrystalAI::TickTame(this, Self, DeltaSeconds))
	{
		return;
	}
	// A tame Truffle mole's sense and knocks (WRFungalCreatures).
	if (FWRFungalAI::TickTame(this, Self, DeltaSeconds))
	{
		return;
	}
	// A tame Mistlark circling the nearest column (WRSkyCreatures).
	if (FWRSkyAI::TickTame(this, Self, DeltaSeconds))
	{
		return;
	}
	if (FWROceanAI::TickTame(this, Self, DeltaSeconds))
	{
		return;
	}
	if (FWRDesertAI::TickTame(this, Self, DeltaSeconds))
	{
		return;
	}
	if (FWRForestAI::TickTame(this, Self, DeltaSeconds))
	{
		return;
	}
	// In a battering ram's harness (WRSiege): it walks at the harness behind the ram.
	if (AWRSiegeEngine* Ram = Cast<AWRSiegeEngine>(Self->HarnessedTo.Get()))
	{
		FWRSiege::TickHauler(Self, Ram, DeltaSeconds);
		return;
	}
	// Sent at a building ("Break that"): bite it down, then the next piece of the same owner beside it.
	if (Self->SiegePiece.IsValid() || RaidBiteLandsAt >= 0.0)
	{
		TickSiege(Self, DeltaSeconds);
		return;
	}

	// A mating pair walk to each other and stand nuzzling while the bar fills (cooks/build-taming.md 2.6).
	if (const AWRCreature* Mate = Self->MatePartner.Get(); Mate && Self->TameRep.MateBar > 0.f && !Self->GetRider())
	{
		const FVector ToMate = Mate->GetActorLocation() - Self->GetActorLocation();
		const float Close = Self->GetSimpleCollisionRadius() + Mate->GetSimpleCollisionRadius() + 60.f;
		if (ToMate.Size2D() > Close) Self->AddMovementInput(ToMate.GetSafeNormal2D(), 0.45f);
		else Self->SetActorRotation(FMath::RInterpTo(Self->GetActorRotation(), FRotator(0.f, ToMate.Rotation().Yaw, 0.f), DeltaSeconds, 3.f));
		// (Face to face, heads dipping to each other in turn: the nuzzle every machine draws from TameRep.MateBar.)
		return;
	}
	const FVector Goal = Self->TameOrder == EWRTameOrder::Follow && OwnerBody ? OwnerBody->GetActorLocation() : Self->GetHome();
	const FVector To = Goal - Self->GetActorLocation();
	const float Stop = Self->TameOrder == EWRTameOrder::Follow ? 350.f : 100.f;
	if (To.Size2D() > Stop)
	{
		TickBeat(Self, false);
		// Round any wall, fence or rock between (WRTameWay): it used to stand pushing into the first one.
		const FVector Dir = Way().Toward(Self, Goal, Stop, Self->TameOrder == EWRTameOrder::Follow ? OwnerBody : nullptr);
		if (!Dir.IsNearlyZero()) Self->AddMovementInput(Dir, To.Size2D() > 1200.f ? 1.f : 0.7f);
	}
	else
	{
		Way().Settle();
		// Standing by its owner or on Stay: its calm beats (a hungry one grazes and sniffs more).
		TickBeat(Self, !Self->GetRider() && !Self->IsBaby() && Self->GetVelocity().Size2D() < 30.f);
	}
}

// ---------------------------------------------------------------- spawner & nests

AWRCreatureSpawner::AWRCreatureSpawner()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 1.f;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AWRCreatureSpawner::BeginPlay()
{
	Super::BeginPlay();
	if (!HasAuthority())
	{
		return;
	}
	const FWRCreatureDef* Def = FWRCreatureRegistry::Get().Find(CreatureId);
	// Tests of the ground alone (walktest: -wrtune=creature.mapSpawners:0) keep the map's packs in, as wildlife.enabled 0
	// keeps the roaming ones: a grazer that wandered onto a walker's line stopped it on a slope. Bosses still come.
	if (WRTune(TEXT("creature.mapSpawners"), 1.f) <= 0.f && !(Def && Def->Archetype == TEXT("boss")))
	{
		return;
	}
	// On a map with lands of its own (the round island) a cave's floor and the underground ways are solid only near a
	// player: a spawner that put its creatures out at once (a cave's pack) far from everyone dropped them through, and they
	// fell for kilometres between rescues (12-01, the creatures pass). There they come out when a player comes near, as
	// the dens do, and go quiet when nobody is. (Not a boss: one isn't put away when its fight walks off.)
	if (ActivationRadius <= 0.f && WRLand::OwnLandMap() && !(Def && Def->Archetype == TEXT("boss")))
	{
		ActivationRadius = WRTune(TEXT("roundIsland.packActivation"), 12000.f);
	}
	if (ActivationRadius <= 0.f)
	{
		Activate();
	}
	if (Def && Def->bNest)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		bool bGround = false;
		if (AWRNest* Nest = GetWorld()->SpawnActor<AWRNest>(AWRNest::StaticClass(), GroundAt(GetActorLocation() + FVector(150.f, 0.f, 0.f), bGround), FRotator::ZeroRotator, Params))
		{
			Nest->CreatureId = CreatureId;
			Nest->Spawner = this;
		}
	}
}

int32 AWRCreatureSpawner::NumAlive() const
{
	int32 N = 0;
	for (const TWeakObjectPtr<AWRCreature>& C : Alive)
	{
		N += C.IsValid() && C->IsAlive() && !C->IsTamed();
	}
	return N;
}

bool AWRCreatureSpawner::HasAnyoneToBring() const
{
	const double Now = GetWorld()->GetTimeSeconds();
	int32 Waiting = 0;
	for (double At : PendingRespawns) Waiting += At > Now;
	return Count - Waiting > 0;
}

void AWRCreatureSpawner::Activate()
{
	bActive = true;
	if (RoamReach > 0.f)
	{
		if (!bLivesSet) { LivesAt = FVector2D(GetActorLocation()); bLivesSet = true; }
		AmbleAt = GetWorld()->GetTimeSeconds() + FMath::FRandRange(5.f, 40.f);
	}
	AloneSince = -1.0;
	GroundWaits = 0;
	SpawnsWaiting = 0;
	// A pack doesn't come out inside someone's land claim: it has come to the edge of it.
	if (bRoams)
	{
		if (const AWRClaimTotem* Claim = AWRClaimTotem::FindAt(GetWorld(), GetActorLocation()))
		{
			const FVector2D Out = FVector2D(GetActorLocation() - Claim->GetActorLocation()).GetSafeNormal();
			const FVector2D Edge = FVector2D(Claim->GetActorLocation()) + (Out.IsNearlyZero() ? FVector2D(1.0, 0.0) : Out) * (Claim->Radius + Radius + 500.f);
			SetActorLocation(FVector(Edge.X, Edge.Y, GetActorLocation().Z));
			Path.Reset();
		}
	}
	// Top the pack up; a death still waiting out its respawn keeps its place.
	const double Now = GetWorld()->GetTimeSeconds();
	PendingRespawns.RemoveAll([Now](double At) { return At <= Now; });
	for (int32 i = NumAlive() + PendingRespawns.Num(); i < Count; ++i)
	{
		SpawnOne();
	}
	if (ActivationRadius > 0.f)
	{
		UE_LOG(LogWildreach, Log, TEXT("WILDLIFE %s out at %s (%d%s)"), *CreatureId.ToString(), *GetActorLocation().ToCompactString(), NumAlive(), bRoams ? *FString::Printf(TEXT(", %s"), WRWildlife::DoingName(Doing)) : TEXT(""));
	}
}

void AWRCreatureSpawner::Deactivate()
{
	bActive = false;
	AloneSince = -1.0;
	// It's a record again: where they got to, how many are left, how hurt they are.
	if (bRoams)
	{
		FVector2D Sum = FVector2D::ZeroVector;
		const int32 Left = NumAlive();
		for (const TWeakObjectPtr<AWRCreature>& C : Alive)
		{
			if (C.IsValid() && C->IsAlive() && !C->IsTamed()) Sum += FVector2D(C->GetActorLocation());
		}
		if (Left > 0)
		{
			PackHealth = AverageHealth();
			const FVector2D Middle = Sum / Left;
			// (A colony stays by its home, wherever a fight took its creatures.)
			const FWRCreatureDef* Def = FWRCreatureRegistry::Get().Find(CreatureId);
			if (Def && Def->Archetype != TEXT("burrower") && WRWildlife::CanStand(CreatureId, Middle))
			{
				SetActorLocation(FVector(Middle.X, Middle.Y, GetActorLocation().Z));
			}
		}
		Count = Left + SpawnsWaiting;
		SpawnsWaiting = 0;
	}
	int32 Gone = 0;
	for (const TWeakObjectPtr<AWRCreature>& C : Alive)
	{
		// One knocked out mid-tame stays where its tamer left it.
		if (C.IsValid() && C->IsAlive() && !C->IsTamed() && !C->IsUnconscious())
		{
			C->Destroy();
			++Gone;
		}
	}
	Alive.RemoveAll([](const TWeakObjectPtr<AWRCreature>& C) { return !C.IsValid(); });
	UE_LOG(LogWildreach, Log, TEXT("WILDLIFE %s at %s went quiet (%d gone)"), *CreatureId.ToString(), *GetActorLocation().ToCompactString(), Gone);
}

void AWRCreatureSpawner::Advance(float Seconds)
{
	const FWRCreatureDef* Def = FWRCreatureRegistry::Get().Find(CreatureId);
	FVector2D At(GetActorLocation());
	const FVector2D Was = At;
	if (Def && Path.Num() > 0)
	{
		float Walk = Def->Speed * WRTune(TEXT("wildlife.travelSpeed"), 0.3f) * (Doing == EWRPackDoing::Hunting ? WRTune(TEXT("wildlife.huntSpeed"), 1.5f) : 1.f) * Seconds;
		while (Walk > 0.f && Path.Num() > 0)
		{
			const float ToNext = FVector2D::Distance(At, Path[0]);
			if (ToNext <= Walk)
			{
				At = Path[0];
				Walk -= ToNext;
				Path.RemoveAt(0, EAllowShrinking::No);
			}
			else
			{
				At += (Path[0] - At) / ToNext * Walk;
				Walk = 0.f;
			}
		}
		SetActorLocation(FVector(At.X, At.Y, GetActorLocation().Z));
	}
	if (bActive)
	{
		const FVector2D Heading = Path.Num() > 0 ? (At - Was).GetSafeNormal() : FVector2D::ZeroVector;
		for (const TWeakObjectPtr<AWRCreature>& C : Alive)
		{
			if (C.IsValid() && !C->IsTamed()) C->FollowPack(At, Heading);
		}
	}
}

bool AWRCreatureSpawner::IsBusy() const
{
	for (const TWeakObjectPtr<AWRCreature>& C : Alive)
	{
		if (C.IsValid() && C->IsAlive() && !C->IsTamed() && (C->GetAggroTarget() || C->HuntTarget.IsValid() || C->IsFleeing() || C->IsEating()))
		{
			return true;
		}
	}
	return false;
}

float AWRCreatureSpawner::AverageHealth() const
{
	float Sum = 0.f;
	int32 N = 0;
	for (const TWeakObjectPtr<AWRCreature>& C : Alive)
	{
		if (C.IsValid() && C->IsAlive() && !C->IsTamed())
		{
			Sum += C->GetHealthFraction();
			++N;
		}
	}
	return N > 0 ? Sum / N : PackHealth;
}

bool AWRCreatureSpawner::PlayerNear(float Range) const
{
	// Near the site or near any of the pack (a hunt can carry it a long way from home).
	const float RangeSq = FMath::Square(Range);
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APawn* Pawn = It->Get() ? It->Get()->GetPawn() : nullptr;
		if (!Pawn)
		{
			continue;
		}
		const FVector At = Pawn->GetActorLocation();
		if (FVector::DistSquared2D(At, GetActorLocation()) < RangeSq)
		{
			return true;
		}
		for (const TWeakObjectPtr<AWRCreature>& C : Alive)
		{
			if (C.IsValid() && FVector::DistSquared2D(At, C->GetActorLocation()) < RangeSq)
			{
				return true;
			}
		}
	}
	return false;
}

FVector AWRCreatureSpawner::GroundAt(const FVector& Point, bool& bFound) const
{
	bFound = true;
	if (!bTraceGround)
	{
		return Point;
	}
	// On a map with lands of its own (the round island) the ground is the land's height there: its collision is built only
	// near players, and a trace would find a tree or nothing.
	if (WRLand::OwnLandMap())
	{
		if (const FWRLandDef* L = WRLand::At(Point); L && L->bHeightfield && !L->HoleAt(L->ToMap(Point)))
		{
			// (solid now: far from everyone it isn't yet, and the creature put out on it fell through first: 12-01)
			WRLand::SolidAt(GetWorld(), Point);
			return L->GroundPoint(L->ToMap(Point));
		}
	}
	// The terrain under the point, not a tree crown or a roof over it. (From over the island's highest ground: a roaming
	// pack's height isn't kept up to date as it walks.)
	TArray<FHitResult> Hits;
	const FVector Top(Point.X, Point.Y, WRTune(TEXT("water.rescueTraceTop"), 150000.f));
	const FVector Bottom(Point.X, Point.Y, WRTune(TEXT("water.voidZ"), -5000.f));
	GetWorld()->LineTraceMultiByObjectType(Hits, Top, Bottom, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(WRSpawnGround), false, this));
	for (const FHitResult& Hit : Hits)
	{
		if (Hit.GetActor() && Hit.GetActor()->IsA<ALandscapeProxy>())
		{
			return Hit.ImpactPoint;
		}
	}
	bFound = false;
	return Hits.Num() > 0 ? Hits.Last().ImpactPoint : Point;
}

void AWRCreatureSpawner::SpawnOne()
{
	// A big herd spreads wider.
	const float Spread = bRoams ? Radius * FMath::Sqrt(FMath::Max(Count, 3) / 3.f) : Radius;
	FVector2D Offset = FMath::RandPointInCircle(Spread);
	// The best of a few tries: the one farthest from the pack's others, enough when it clears their bodies (round 14:
	// five mammoths came out of a den inside each other).
	if (const FWRCreatureDef* Def = FWRCreatureRegistry::Get().Find(CreatureId))
	{
		const FVector2D Here(GetActorLocation());
		float BestGap = -1.f;
		for (int32 t = 0; t < 10; ++t)
		{
			const FVector2D Try = t == 0 ? Offset : FMath::RandPointInCircle(Spread);
			float Gap = TNumericLimits<float>::Max();
			for (const TWeakObjectPtr<AWRCreature>& A : Alive) if (A.IsValid()) Gap = FMath::Min(Gap, float(FVector2D::Distance(FVector2D(A->GetActorLocation()), Here + Try)));
			if (Gap > BestGap) { BestGap = Gap; Offset = Try; }
			if (Gap > Def->Radius * 2.8f) break;
		}
	}
	// In a cave whose rock isn't there yet (it comes as a player nears, and cooks on a worker): wait for it, or have it now.
	// (12-28: a den's beasts came out on nothing and fell through the world, "rescued" onto the hill over their cave)
	if (const FVector At0 = GetActorLocation() + FVector(Offset, 0.f); !AWRLandCaves::RockReady(GetWorld(), At0))
	{
		if (GroundWaits < 10) { ++SpawnsWaiting; return; }
		AWRLandCaves::StandUnder(GetWorld(), At0);
	}
	bool bGround = false;
	const FVector Ground = GroundAt(GetActorLocation() + FVector(Offset, 0.f), bGround);
	if (!bGround && bRoams && GroundWaits < 10)
	{
		++SpawnsWaiting;  // Tick tries again; after a few seconds it comes out regardless
		return;
	}
	if (AWRCreature* Creature = AWRCreature::SpawnCreature(GetWorld(), CreatureId, Ground, FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f)))
	{
		Creature->Spawner = this;
		Alive.Add(Creature);
		if (Guardian > 1.f) Creature->MakeGuardian(Guardian);
		if (bRoams)
		{
			Creature->FollowPack(FVector2D(GetActorLocation()), FVector2D::ZeroVector);
			if (PackHealth < 0.999f) Creature->SetHealthFraction(PackHealth);
			if (Doing == EWRPackDoing::Hunting) Creature->MakeHungry();
		}
		Creature->OnCreatureDied.AddWeakLambda(this, [this](AWRCreature*)
		{
			// A roaming pack is that much smaller from now on (it fills again slowly: WRWildlife).
			if (bRoams)
			{
				Count = FMath::Max(0, Count - 1);
				return;
			}
			// A boss: as the world says now (its settings can change while the game runs).
			const FWRCreatureDef* Def = FWRCreatureRegistry::Get().Find(CreatureId);
			const float Wait = Def && Def->Archetype == TEXT("boss") ? WRTune(TEXT("server.bossRespawnHours"), 4.f) * 3600.f : RespawnSeconds;
			PendingRespawns.Add(GetWorld()->GetTimeSeconds() + Wait);
		});
	}
}

bool AWRCreatureSpawner::IsLyingUp() const
{
	if (Shift == 0)
	{
		return false;
	}
	const FWRCreatureDef* Def = FWRCreatureRegistry::Get().Find(CreatureId);
	const bool bNightTable = WRWorld::IsNightTable(this, Def ? Def->Biome : NAME_None);
	// The Ancient forest's rain (cooks/biome-forest.md 2.9): its night hunters are out by day while it falls.
	if (Shift == 2 && !bNightTable && FWRForestAI::OutInRain(this, CreatureId, GetActorLocation()))
	{
		return false;
	}
	// A day kind that sleeps where it stands (diurnal herds: the sneak-tame window) stays in view asleep.
	return Shift == 2 ? !bNightTable : (bNightTable && !(Def && Def->Activity == TEXT("diurnal")));
}

bool AWRCreatureSpawner::SummonNow()
{
	if (PendingRespawns.Num() == 0)
	{
		return false;
	}
	PendingRespawns.Sort();
	PendingRespawns[0] = GetWorld()->GetTimeSeconds();
	return true;
}

void AWRCreatureSpawner::AlertPack(AActor* Attacker)
{
	for (const TWeakObjectPtr<AWRCreature>& C : Alive)
	{
		if (C.IsValid() && !C->IsTamed() && !C->GetAggroTarget())
		{
			C->SetAggroTarget(Attacker);
		}
	}
}

void AWRCreatureSpawner::NotifyPackLoss(const AWRCreature* Dead)
{
	for (const TWeakObjectPtr<AWRCreature>& C : Alive)
	{
		if (C.IsValid() && C.Get() != Dead && C->IsAlive() && !C->IsTamed())
		{
			C->NotePackLoss();
		}
	}
}

void AWRCreatureSpawner::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority())
	{
		return;
	}
	Alive.RemoveAll([](const TWeakObjectPtr<AWRCreature>& C) { return !C.IsValid() || C->IsTamed(); });
	const double Now = GetWorld()->GetTimeSeconds();
	if (ActivationRadius > 0.f)
	{
		// A little further to leave than to arrive, so a player on the edge doesn't flicker the pack in and out.
		const bool bNear = PlayerNear(bActive ? ActivationRadius * WRTune(TEXT("wildlife.leaveRadiusMult"), 1.2f) : ActivationRadius);
		if (!bActive)
		{
			if (bNear && !bHeldBack && (!bRoams || Count > 0) && !IsLyingUp())
			{
				Activate();
			}
			return;
		}
		if (bNear)
		{
			AloneSince = -1.0;
		}
		else if (AloneSince < 0.0)
		{
			AloneSince = Now;
		}
		else if (Now - AloneSince >= (QuietSeconds > 0.f ? QuietSeconds : WRTune(TEXT("wildlife.despawnSeconds"), 90.f)))
		{
			Deactivate();
			return;
		}
	}
	if (SpawnsWaiting > 0)
	{
		++GroundWaits;
		const int32 Waiting = SpawnsWaiting;
		SpawnsWaiting = 0;
		for (int32 i = 0; i < Waiting; ++i) SpawnOne();
	}
	if (bRoams)
	{
		// In view it walks at its own pace, and waits for any caught up in something.
		if (IsBusy())
		{
			for (const TWeakObjectPtr<AWRCreature>& C : Alive)
			{
				if (C.IsValid() && !C->IsTamed()) C->FollowPack(FVector2D(GetActorLocation()), FVector2D::ZeroVector);
			}
		}
		else
		{
			Advance(DeltaSeconds);
		}
	}
	if (RoamReach > 0.f && bActive && Alive.Num() > 0)
	{
		// Out and about: now and then the pack moves on to another spot of its own ground, at a walk (ARK's animals are always
		// going somewhere); one caught up in something is waited for.
		if (IsBusy())
		{
			Path.Reset();
			AmbleAt = Now + 15.0;
		}
		else if (Path.Num() > 0)
		{
			Advance(DeltaSeconds);
		}
		else if (Now >= AmbleAt)
		{
			AmbleAt = Now + FMath::FRandRange(WRTune(TEXT("roundIsland.life.ambleMin"), 18.f), WRTune(TEXT("roundIsland.life.ambleMax"), 60.f));
			const FVector2D Here(GetActorLocation());
			for (int32 t = 0; t < 6; ++t)
			{
				const FVector2D To = LivesAt + FMath::RandPointInCircle(RoamReach);
				if (FVector2D::Distance(To, Here) > 1000.0 && (!CanWalk || CanWalk(Here, To))) { Path = { To }; break; }
			}
			Advance(0.f);   // (nowhere to go: it stays, its heading cleared)
		}
	}
	const bool bCrowded = bHeldBack && PendingRespawns.Num() > 0 && PlayerNear(WRTune(TEXT("roundIsland.life.unseen"), 9000.f));
	for (int32 i = PendingRespawns.Num() - 1; i >= 0 && !bCrowded; --i)
	{
		if (PendingRespawns[i] <= Now)
		{
			PendingRespawns.RemoveAt(i);
			SpawnOne();
		}
	}
}

AWRNest::AWRNest()
{
	bReplicates = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AWRNest::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer) return;
	// A shallow bowl of sticks laid round the rim, crossing one another at all angles and heights (the material's grain
	// runs along each): a few thick, most thin, each bowed a little, some kinked, some forked, a few fallen out onto the
	// ground round it; the hollow lined with fine dry grass laid round in arcs. (Straight, even rods read as matchsticks,
	// a smooth disc of "grass" under them as a plate; three smooth rings before that as a ring of bread.)
	FWRToolMesh N;
	const uint32 Seed = GetTypeHash(GetActorLocation().GridSnap(10.f));
	const auto Rnd = [Seed](int32 A, int32 B) { uint32 X = Seed ^ uint32(A) * 0x9e3779b9u ^ uint32(B) * 0x85ebca6bu; X ^= X >> 15; X *= 0x2c1b3c6du; X ^= X >> 12; return float(X & 0xffff) / 65535.f; };
	const auto Stick = [&N](const FVector& From, const FVector& Dir, float Len, float Rad, float Bow, const FLinearColor& Col, float Grain)
	{
		// (five rings, so a bowed stick curves; with three it bent once in the middle and read as a straight dowel)
		N.Lathe(From, Dir, Len, { FVector(0.f, Rad, Rad), FVector(0.25f, Rad * 0.95f, Rad * 0.9f), FVector(0.5f, Rad * 0.82f, Rad * 0.86f), FVector(0.75f, Rad * 0.7f, Rad * 0.66f), FVector(1.f, Rad * 0.5f, Rad * 0.5f) }, 5, Col, 0.92f, Bow, Grain);
	};
	// Old wood: brown to weathered grey, some darker.
	const auto Wood = [&Rnd](int32 k) { return FMath::Lerp(FLinearColor(0.045f, 0.032f, 0.02f), FLinearColor(0.055f, 0.051f, 0.045f), Rnd(k, 9)) * (0.55f + 0.5f * Rnd(k, 8)); };
	const auto Across = [](const FVector& D, float Turn) { return FVector::CrossProduct(D, FVector::UpVector).GetSafeNormal().RotateAngleAxis(Turn, D); };
	for (int32 k = 0; k < 64; ++k)
	{
		const float A = 2.f * PI * (k + Rnd(k, 1)) / 64.f, R0 = 33.f + 17.f * Rnd(k, 2), Z0 = 2.f + 18.f * Rnd(k, 3) * (R0 > 44.f ? 0.6f : 1.f);
		const FVector Mid(FMath::Cos(A) * R0, FMath::Sin(A) * R0, Z0);
		// Mostly along the rim, tilted and swung off it.
		const float Swing = (Rnd(k, 4) - 0.5f) * 1.6f, Tilt = (Rnd(k, 5) - 0.5f) * 0.8f;
		const FVector Dir = (FVector(-FMath::Sin(A + Swing), FMath::Cos(A + Swing), 0.f) + FVector(0.f, 0.f, Tilt)).GetSafeNormal();
		const bool bThick = Rnd(k, 6) < 0.28f;
		const float Len = bThick ? 35.f + 30.f * Rnd(k, 7) : 22.f + 30.f * Rnd(k, 7), Rad = bThick ? 1.3f + 1.f * Rnd(k, 10) : 0.5f + 0.6f * Rnd(k, 10);
		const FLinearColor Col = Wood(k);
		const FVector Start = Mid - Dir * (Len * 0.5f);
		if (Rnd(k, 11) < 0.35f)
		{
			// Kinked where it grew a bud: two pieces at an angle.
			const float Cut = 0.35f + 0.3f * Rnd(k, 12);
			const FVector Knee = Start + Dir * (Len * Cut);
			const FVector Dir2 = (Dir + Across(Dir, 360.f * Rnd(k, 13)) * (0.3f + 0.35f * Rnd(k, 14))).GetSafeNormal();
			Stick(Start, Dir, Len * Cut + Rad, Rad, Len * Cut * 0.06f, Col, float(k + 1));
			Stick(Knee, Dir2, Len * (1.f - Cut), Rad * 0.85f, Len * (1.f - Cut) * 0.08f, Col, float(k + 101));
		}
		else
		{
			Stick(Start, Dir, Len, Rad, Len * (0.04f + 0.1f * Rnd(k, 15)), Col, float(k + 1));
		}
		if (Rnd(k, 16) < 0.3f)
		{
			// A fork: a short thin twig off it.
			const FVector At = Start + Dir * (Len * (0.3f + 0.4f * Rnd(k, 17)));
			Stick(At, (Dir + Across(Dir, 360.f * Rnd(k, 18)) * 0.9f).GetSafeNormal(), Len * (0.2f + 0.2f * Rnd(k, 19)), Rad * 0.45f, 0.f, Col, float(k + 201));
		}
	}
	for (int32 k = 0; k < 9; ++k)
	{
		// Fallen out onto the ground round it, pointing out more or less.
		const float A = 2.f * PI * (k + Rnd(k, 31)) / 9.f, R0 = 52.f + 24.f * Rnd(k, 32), Len = 18.f + 26.f * Rnd(k, 33), Rad = 0.5f + 0.7f * Rnd(k, 34);
		const FVector Dir = FVector(FMath::Cos(A + (Rnd(k, 35) - 0.5f) * 1.6f), FMath::Sin(A + (Rnd(k, 35) - 0.5f) * 1.6f), 0.f).GetSafeNormal();
		Stick(FVector(FMath::Cos(A) * R0, FMath::Sin(A) * R0, Rad) - Dir * (Len * 0.5f), Dir, Len, Rad, Len * 0.06f * Rnd(k, 36), Wood(k + 70), float(k + 301));
	}
	// Under the lining, the packed old stuff of the bowl: low and dark.
	N.Lathe(FVector(0.f, 0.f, -3.f), FVector::UpVector, 9.f, { FVector(0.f, 44.f, 44.f), FVector(0.5f, 40.f, 40.f), FVector(1.f, 30.f, 30.f) }, 14, FLinearColor(0.042f, 0.034f, 0.025f), 0.97f, 0.f, float(Seed % 97 + 1));
	// The lining: fine dry grass laid round the hollow in arcs (it rises toward the rim), pale straw to old hay.
	for (int32 k = 0; k < 110; ++k)
	{
		const float A0 = 2.f * PI * Rnd(k, 41), Rr = 6.f + 28.f * FMath::Pow(Rnd(k, 42), 0.7f), Span = 0.35f + 0.7f * Rnd(k, 43), Drift = (Rnd(k, 44) - 0.5f) * 6.f;
		TArray<FVector> Pts;
		for (int32 p = 0; p <= 4; ++p)
		{
			const float T = p / 4.f, Ap = A0 + Span * T, Rp = Rr + Drift * T;
			Pts.Add(FVector(FMath::Cos(Ap) * Rp, FMath::Sin(Ap) * Rp, 6.f + 8.f * FMath::Square(Rp / 34.f) + 1.2f * FMath::Sin(T * PI + k)));
		}
		N.Tube(Pts, 0.22f + 0.15f * Rnd(k, 45), 3, FMath::Lerp(FLinearColor(0.2f, 0.16f, 0.085f), FLinearColor(0.12f, 0.095f, 0.055f), Rnd(k, 46)), 0.95f);
	}
	Bed = NewObject<UProceduralMeshComponent>(this);
	Bed->SetupAttachment(RootComponent);
	Bed->RegisterComponent();
	N.ApplyTo(Bed);
	// The clutch: three speckled eggs lying in the hollow.
	FWRToolMesh E;
	for (int32 e = 0; e < 3; ++e)
	{
		const float A = 2.f * PI * e / 3.f + Rnd(9, e);
		const FVector At(FMath::Cos(A) * 11.f, FMath::Sin(A) * 11.f, 11.f);
		const FVector Ax = FVector(FMath::Cos(A + 1.2f), FMath::Sin(A + 1.2f), 0.25f).GetSafeNormal();
		TArray<FVector> Egg;
		for (int32 i = 0; i <= 8; ++i)
		{
			// (sin(PI) is a hair below 0 in floats, and a fractional power of it is NaN: a NaN vertex, NaN bounds)
			const float T = i / 8.f, Rr = 6.5f * FMath::Pow(FMath::Max(0.f, FMath::Sin(PI * T)), 0.75f) * (1.f + 0.18f * (T - 0.5f));
			Egg.Add(FVector(T, Rr, Rr));
		}
		E.Lathe(At - Ax * 8.f, Ax, 16.f, Egg, 10, FLinearColor(0.5f, 0.46f, 0.38f), 0.55f, 0.f, float(e + 3));
	}
	Eggs = NewObject<UProceduralMeshComponent>(this);
	Eggs->SetupAttachment(RootComponent);
	Eggs->RegisterComponent();
	E.ApplyTo(Eggs);
	ShowEggs();
}

void AWRNest::ShowEggs()
{
	if (Eggs) Eggs->SetVisibility(bHasEgg);
}

void AWRNest::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWRNest, CreatureId);
	DOREPLIFETIME(AWRNest, bHasEgg);
}

FString AWRNest::TakeEgg(AWRPlayerController* Player)
{
	AWRPlayerState* PS = Player ? Player->GetPlayerState<AWRPlayerState>() : nullptr;
	if (!PS || !HasAuthority())
	{
		return FString();
	}
	if (!bHasEgg)
	{
		return TEXT("The nest is empty (eggs come back in a few minutes)");
	}
	const FName Egg(*FString::Printf(TEXT("egg_%s"), *CreatureId.ToString()));
	if (PS->GetInventory()->AddItem(Egg, 1) > 0)
	{
		return TEXT("Inventory full");
	}
	bHasEgg = false;
	ShowEggs();
	GetWorldTimerManager().SetTimer(RegrowTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { bHasEgg = true; ShowEggs(); }), WRTune(TEXT("taming.eggRegrowSeconds"), 300.f), false);
	// The pack swarms whoever robbed the nest.
	if (AWRCreatureSpawner* S = Spawner.Get())
	{
		S->AlertPack(Player->GetPawn());
	}
	return TEXT("Took an egg! Use it to hatch a tame. The nest's guardians are angry...");
}
