// The testers' god mode: state, gates, the proof at login, the commands, the world's marks (WRGod.h;
// cooks/build-godmode.md). The panel and the badge are WRUIGod.cpp.
#include "WRGod.h"
#include "WRRoundIsland.h"
#include "Wildreach.h"
#include "WRGodAuth.h"
#include "WRMainMenu.h"
#include "WRIdentity.h"
#include "WRPlayerController.h"
#include "WRPlayerState.h"
#include "WRCharacter.h"
#include "WRCharacterBase.h"
#include "WRAttributeSet.h"
#include "WRStatusComponent.h"
#include "WRSurvival.h"
#include "WRCreature.h"
#include "WRBoss.h"
#include "WRCombatLibrary.h"
#include "WRCombatTypes.h"
#include "WRGameMode.h"
#include "WRGameState.h"
#include "WRWorldSystems.h"
#include "WRWorldDressing.h"
#include "WRPortals.h"
#include "WRFarm.h"
#include "WRBeds.h"
#include "WRLand.h"
#include "WRInventory.h"
#include "WRCrafting.h"
#include "WRBuilding.h"
#include "WRPathComponent.h"
#include "WRPathTypes.h"
#include "WRLifeSkills.h"
#include "WRTuning.h"
#include "WRWorlds.h"
#include "WRAccess.h"
#include "WRGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Components/CapsuleComponent.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Net/UnrealNetwork.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace WRGodImpl
{
	float Tune(const TCHAR* Key, float Fallback) { return WRTune(*(FString(TEXT("god.")) + Key), Fallback); }

	AWRPlayerState* StateOf(const AActor* Any)
	{
		if (!Any) return nullptr;
		if (const AWRPlayerState* PS = Cast<AWRPlayerState>(Any)) return const_cast<AWRPlayerState*>(PS);
		if (const APawn* P = Cast<APawn>(Any)) return P->GetPlayerState<AWRPlayerState>();
		if (const AController* C = Cast<AController>(Any)) return C->GetPlayerState<AWRPlayerState>();
		return nullptr;
	}

	/** Teleport onto the ground at a place (a place with its own height: from just above it, so a cave stays a cave). */
	FVector Land(UWorld* World, const AActor* Ignore, const FVector& Where)
	{
		FCollisionQueryParams Q(SCENE_QUERY_STAT(WRGodLand), false, Ignore);
		FHitResult Hit;
		if (!FMath::IsNearlyZero(Where.Z) && World->LineTraceSingleByChannel(Hit, Where + FVector(0.f, 0.f, 400.f), Where - FVector(0.f, 0.f, 3000.f), ECC_WorldStatic, Q))
		{
			return Hit.ImpactPoint + FVector(0.f, 0.f, 120.f);
		}
		const FVector Top(Where.X, Where.Y, 200000.f);
		bool bHit = World->LineTraceSingleByChannel(Hit, Top, Top - FVector(0.f, 0.f, 400000.f), ECC_WorldStatic, Q);
		// (On a map with lands of its own, far from players the land has no collision yet: its height, then.)
		if (WRLand::OwnLandMap() && FMath::IsNearlyZero(Where.Z))
		{
			const float Z = WRLand::GroundZAt(Top, -1.0e9f);
			if (Z > -1.0e8f && (!bHit || Hit.ImpactPoint.Z < Z - 50.f)) return FVector(Where.X, Where.Y, Z + 120.f);
		}
		if (bHit)
		{
			return Hit.ImpactPoint + FVector(0.f, 0.f, 120.f);
		}
		return FVector(Where.X, Where.Y, FMath::IsNearlyZero(Where.Z) ? 1000.f : Where.Z + 120.f);
	}

	/** A shrine's middle is its fire bowl: on its steps instead, where shrine travel sets you down (12-29: /tp crystal
	 *  stood you in the flames). A village's middle is often its Great Shrine, so by where, not by the place's kind. */
	FVector LandAt(UWorld* World, const AActor* Ignore, const FVector& Where)
	{
		for (TActorIterator<AWRShrine> It(World); It; ++It)
		{
			// (its own floor: looked for from above, a roof or a hanging bell over the steps was found first)
			if (FVector::Dist2D(It->GetActorLocation(), Where) < 300.f) return It->StandSpot() + FVector(0.f, 0.f, 105.f);
		}
		return Land(World, Ignore, Where);
	}

	/** On a shrine's steps: look at its fire (with your back to it the camera has the pillar behind it, and squeezes in). */
	void FaceShrine(AWRPlayerController* PC, const AActor* Body)
	{
		for (TActorIterator<AWRShrine> It(PC->GetWorld()); It; ++It)
		{
			const FVector To = It->GetActorLocation() - Body->GetActorLocation();
			if (To.SizeSquared2D() < FMath::Square(320.f)) { PC->ClientSetRotation(FRotator(0.f, To.Rotation().Yaw, 0.f), true); return; }
		}
	}

	FVector2D Metres(const TSharedPtr<FJsonObject>& O, const TCHAR* Field, bool& bOk)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		bOk = O.IsValid() && O->TryGetArrayField(Field, A) && A->Num() >= 2;
		return bOk ? FVector2D((*A)[0]->AsNumber() * 100.0, (*A)[1]->AsNumber() * 100.0) : FVector2D::ZeroVector;
	}

	FString Str(const TSharedPtr<FJsonObject>& O, const TCHAR* Field)
	{
		FString S;
		if (O.IsValid()) O->TryGetStringField(Field, S);
		return S;
	}

	/** The Travel list, from what the world is made of (FWRPoi, world.json, the actors that exist). */
	TArray<FWRGodPlace> BuildPlaces(AWRPlayerController* PC)
	{
		TArray<FWRGodPlace> Out;
		UWorld* World = PC->GetWorld();
		TSet<FString> Seen;
		const auto Add = [&](const FString& Name, FName Kind, const FVector& Where, FName Land = NAME_None)
		{
			const FString Key = Kind.ToString() + TEXT("|") + Name;
			if (Name.IsEmpty() || Seen.Contains(Key)) return;
			Seen.Add(Key);
			FWRGodPlace& P = Out.AddDefaulted_GetRef();
			P.Name = Name;
			P.Kind = Kind;
			P.Where = Where;
			P.Land = Land.IsNone() ? WRBiome::At(World, Where) : Land;
		};
		// Every land in the game (world.json biomes, the live ones): its middle. (Those middles are the Old Island's: none on
		// a map with a land of its own, the lands its map files bring included.)
		if (const TSharedPtr<FJsonObject> Biomes = WRLand::OwnLandMap() ? nullptr : WRWorld::Obj(TEXT("biomes")))
		{
			for (const TPair<FString, TSharedPtr<FJsonValue>>& KV : Biomes->Values)
			{
				const TSharedPtr<FJsonObject> B = KV.Value.IsValid() ? KV.Value->AsObject() : nullptr;
				bool bOk = false;
				const FVector2D C = Metres(B, TEXT("centre"), bOk);
				if (KV.Key.StartsWith(TEXT("_")) || !bOk || !WRBiome::IsLive(FName(*KV.Key))) continue;
				Add(Str(B, TEXT("name")), TEXT("land"), FVector(C, 0.f), FName(*KV.Key));
			}
		}
		// The city in the middle (12-27: "/tp hearthmoot" found nothing): the plaza, clear of its fire.
		for (TActorIterator<AWRRoundIsland> It(World); It; ++It) Add(TEXT("Hearthmoot"), TEXT("village"), It->GetActorLocation() + FVector(600.0, -2600.0, 0.0));
		// Actors first (they carry their real spot): villages, shrines (found or not), portals, the other players.
		for (TActorIterator<AWRVillage> It(World); It; ++It) Add(It->DisplayName, TEXT("village"), It->GetActorLocation(), It->Biome);
		for (TActorIterator<AWRShrine> It(World); It; ++It) Add(It->DisplayName, TEXT("shrine"), It->GetActorLocation(), It->Biome);
		// Shrines whose ground hasn't streamed in yet on this server: from world.json.
		if (const TSharedPtr<FJsonObject> Shrines = WRWorld::Obj(TEXT("shrines")))
		{
			const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
			if (Shrines->TryGetArrayField(TEXT("list"), List))
			{
				for (const TSharedPtr<FJsonValue>& V : *List)
				{
					const TSharedPtr<FJsonObject> S = V->AsObject();
					bool bOk = false;
					const FVector2D At = Metres(S, TEXT("at"), bOk);
					if (bOk) Add(Str(S, TEXT("name")), TEXT("shrine"), FVector(At, 0.f), FName(*Str(S, TEXT("biome"))));
				}
			}
		}
		// The boss arenas, camps, caves, passes, landmarks and the rest of the map's places.
		for (const FWRPoi& P : FWRPoi::All)
		{
			const FName Kind = P.Kind.Contains(TEXT("boss")) ? FName(TEXT("boss")) : P.Kind == TEXT("camp") || P.Kind == TEXT("cave") || P.Kind == TEXT("pass") || P.Kind == TEXT("landmark")
				? FName(*P.Kind) : FName(TEXT("place"));
			Add(P.Name, Kind, P.Location);
		}
		// The Old Island's named places that aren't landmarks (island_places.json; the landmarks came in through FWRPoi).
		if (const TSharedPtr<FJsonObject> Isle = FWRTuning::LoadDataFile(TEXT("island_places.json")))
		{
			const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
			if (Isle->TryGetArrayField(TEXT("places"), Rows))
			{
				for (const TSharedPtr<FJsonValue>& V : *Rows)
				{
					const TSharedPtr<FJsonObject> R = V->AsObject();
					bool bOk = false;
					const FVector2D At = Metres(R, TEXT("at"), bOk);
					bool bLandmark = false;
					if (R.IsValid()) R->TryGetBoolField(TEXT("landmark"), bLandmark);
					if (bOk) Add(Str(R, TEXT("name")), bLandmark ? FName(TEXT("landmark")) : FName(TEXT("place")), FVector(At, 0.f));
				}
			}
		}
		// Every boss standing in the world: its home (an arena the map's data didn't name is still on the list).
		for (TActorIterator<AWRBoss> It(World); It; ++It)
		{
			const FVector Home = It->GetHome();
			const bool bListed = Out.ContainsByPredicate([&Home](const FWRGodPlace& P) { return P.Kind == TEXT("boss") && FVector::Dist2D(P.Where, Home) < 5000.f; });
			if (!bListed) Add(It->GetDisplayLabel(), TEXT("boss"), Home);
		}
		// The hidden tubes (world.json hidden): their first room's end.
		const TArray<TSharedPtr<FJsonValue>>* Hidden = nullptr;
		if (const TSharedPtr<FJsonObject> Root = WRWorld::Obj(TEXT("")); Root.IsValid() && Root->TryGetArrayField(TEXT("hidden"), Hidden))
		{
			for (const TSharedPtr<FJsonValue>& V : *Hidden)
			{
				const TSharedPtr<FJsonObject> H = V->AsObject();
				const TArray<TSharedPtr<FJsonValue>>* Route = nullptr;
				if (H.IsValid() && H->TryGetArrayField(TEXT("route"), Route) && Route->Num() > 0)
				{
					const TArray<TSharedPtr<FJsonValue>>& First = (*Route)[0]->AsArray();
					if (First.Num() >= 2) Add(Str(H, TEXT("name")), TEXT("place"), FVector(First[0]->AsNumber() * 100.0, First[1]->AsNumber() * 100.0, 0.f), FName(*Str(H, TEXT("biome"))));
				}
			}
		}
		for (TActorIterator<AWRPortal> It(World); It; ++It)
		{
			Add(FString::Printf(TEXT("Portal: %s, rank %d"), *WRBiome::Name(It->Biome), int32(It->Rank)), TEXT("portal"), It->GetActorLocation(), It->Biome);
		}
		for (TActorIterator<AWRCharacter> It(World); It; ++It)
		{
			if (*It != PC->GetPawn() && It->GetPlayerState()) Add(It->GetPlayerState()->GetPlayerName(), TEXT("player"), It->GetActorLocation());
		}
		static const TCHAR* Order[] = { TEXT("land"), TEXT("boss"), TEXT("shrine"), TEXT("village"), TEXT("camp"), TEXT("portal"), TEXT("cave"), TEXT("pass"), TEXT("landmark"), TEXT("place"), TEXT("player") };
		const auto Rank = [](FName K) { for (int32 i = 0; i < UE_ARRAY_COUNT(Order); ++i) if (K == Order[i]) return i; return 99; };
		Out.Sort([&Rank](const FWRGodPlace& A, const FWRGodPlace& B)
		{
			const int32 RA = Rank(A.Kind), RB = Rank(B.Kind);
			if (RA != RB) return RA < RB;
			if (A.Land != B.Land) return A.Land.LexicalLess(B.Land);
			return A.Name < B.Name;
		});
		return Out;
	}

	/** Stamina and the path bars abilities spend (Mana, Growth, Momentum, Souls, Flow, Radiance, Spores, Void): full under
	 *  Endless vitals. Heat, Chill and Charge are builders (they fill as you fight and nothing waits on them); pinned at
	 *  full they'd fire their full-bar effects (Overheat's blast) on every gain, so they're left to the game. */
	struct FBar { FGameplayAttribute (*Attr)(); float (UWRAttributeSet::*Max)() const; };
	const FBar Bars[] = {
		{ &UWRAttributeSet::GetStaminaAttribute, &UWRAttributeSet::GetMaxStamina },
		{ &UWRAttributeSet::GetGrowthAttribute, &UWRAttributeSet::GetMaxGrowth },
		{ &UWRAttributeSet::GetMomentumAttribute, &UWRAttributeSet::GetMaxMomentum },
		{ &UWRAttributeSet::GetSoulsAttribute, &UWRAttributeSet::GetMaxSouls },
		{ &UWRAttributeSet::GetManaAttribute, &UWRAttributeSet::GetMaxMana },
		{ &UWRAttributeSet::GetFlowAttribute, &UWRAttributeSet::GetMaxFlow },
		{ &UWRAttributeSet::GetRadianceAttribute, &UWRAttributeSet::GetMaxRadiance },
		{ &UWRAttributeSet::GetSporesAttribute, &UWRAttributeSet::GetMaxSpores },
		{ &UWRAttributeSet::GetVoidAttribute, &UWRAttributeSet::GetMaxVoid },
	};

	void FullHealth(AWRCharacterBase* Body)
	{
		UAbilitySystemComponent* ASC = Body ? Body->GetAbilitySystemComponent() : nullptr;
		const UWRAttributeSet* A = Body ? Body->GetAttributes() : nullptr;
		if (ASC && A && A->GetHealth() < A->GetEffectiveMaxHealth()) ASC->SetNumericAttributeBase(UWRAttributeSet::GetHealthAttribute(), A->GetEffectiveMaxHealth());
	}

	void ClearStatuses(AWRCharacterBase* Body)
	{
		if (!Body || !Body->Status) return;
		for (int32 Id = 0; Id < WRStatus::Count; ++Id) Body->Status->CureStatus(Id);
		const FGameplayTag Tags[] = { WRTags::Status_Burn, WRTags::Status_Frostbite, WRTags::Status_Frozen, WRTags::Status_Slowed, WRTags::Status_Rooted };
		for (const FGameplayTag& T : Tags)
		{
			Body->Status->ClearStatus(T);
		}
	}

	FString FlagName(uint16 F)
	{
		switch (F)
		{
		case EWRGodFlag::Invulnerable: return TEXT("Invulnerable");
		case EWRGodFlag::Vitals: return TEXT("Endless vitals");
		case EWRGodFlag::OneHit: return TEXT("One-hit kill");
		case EWRGodFlag::Fly: return TEXT("Fly");
		case EWRGodFlag::Noclip: return TEXT("Pass through walls");
		case EWRGodFlag::Unseen: return TEXT("Unseen");
		default: return TEXT("?");
		}
	}

	uint16 FlagFromWord(const FString& W)
	{
		if (W == TEXT("invuln")) return EWRGodFlag::Invulnerable;
		if (W == TEXT("vitals")) return EWRGodFlag::Vitals;
		if (W == TEXT("onehit")) return EWRGodFlag::OneHit;
		if (W == TEXT("fly")) return EWRGodFlag::Fly;
		if (W == TEXT("noclip")) return EWRGodFlag::Noclip;
		if (W == TEXT("unseen")) return EWRGodFlag::Unseen;
		return 0;
	}

	/** Items of an armour set: <set>_head / _armor / _hands / _legs (the Ascendant: <set>_ascendant_...). */
	TArray<FName> SetPieces(const FString& Set, bool bAscendant)
	{
		TArray<FName> Out;
		for (const TCHAR* Slot : { TEXT("head"), TEXT("armor"), TEXT("hands"), TEXT("legs") })
		{
			const FName Id(*FString::Printf(TEXT("%s_%s%s"), *Set, bAscendant ? TEXT("ascendant_") : TEXT(""), Slot));
			if (FWRItemRegistry::Get().Find(Id)) Out.Add(Id);
		}
		return Out;
	}
}

// ---------------------------------------------------------------- the component

UWRGodComponent::UWRGodComponent()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.25f;
}

void UWRGodComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UWRGodComponent, bTester);
	DOREPLIFETIME(UWRGodComponent, Label);
	DOREPLIFETIME(UWRGodComponent, bArmed);
	DOREPLIFETIME(UWRGodComponent, bHost);
	DOREPLIFETIME(UWRGodComponent, Flags);
	DOREPLIFETIME(UWRGodComponent, FlySpeed);
	DOREPLIFETIME(UWRGodComponent, MoveMult);
	DOREPLIFETIME(UWRGodComponent, bCharacterTested);
	DOREPLIFETIME_CONDITION(UWRGodComponent, bWorldTested, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UWRGodComponent, bAIFrozen, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UWRGodComponent, bPublicWorld, COND_OwnerOnly);
}

UWRGodComponent* UWRGodComponent::For(const AActor* Any)
{
	const AWRPlayerState* PS = WRGodImpl::StateOf(Any);
	return PS ? PS->GetGod() : nullptr;
}

void UWRGodComponent::OnRep_Flags()
{
	ApplyMovement();
}

void UWRGodComponent::ApplyMovement()
{
	const AWRPlayerState* PS = Cast<AWRPlayerState>(GetOwner());
	ACharacter* Body = PS ? PS->GetPawn<ACharacter>() : nullptr;
	const AWRCharacterBase* WRBody = Cast<AWRCharacterBase>(Body);
	if (!Body || !Body->GetCharacterMovement())
	{
		AppliedTo = nullptr;
		return;
	}
	if (WRBody && !WRBody->IsAlive())
	{
		return;   // a body on the ground is the death flow's: nothing is changed on it (the next one is set up fresh)
	}
	const uint16 Want = MayUse() ? uint16(Flags & (EWRGodFlag::Fly | EWRGodFlag::Noclip)) : uint16(0);
	UCharacterMovementComponent* Move = Body->GetCharacterMovement();
	const bool bNew = AppliedTo.Get() != Body;
	// Only this machine's own movement is set: the server's and the owner's (a simulated copy follows the server).
	const bool bDrives = Body->HasAuthority() || Body->IsLocallyControlled();
	if (Want != 0)
	{
		if (bDrives && Move->MovementMode != MOVE_Flying) Move->SetMovementMode(MOVE_Flying);
		Move->BrakingDecelerationFlying = WRGodImpl::Tune(TEXT("flyBrake"), 4000.f) * FMath::Max(1.f, FlySpeed);
	}
	else if (!bNew && (AppliedFlags & (EWRGodFlag::Fly | EWRGodFlag::Noclip)) && bDrives && Move->MovementMode == MOVE_Flying)
	{
		Move->SetMovementMode(MOVE_Falling);   // let go: they drop from where they were
	}
	if (bNew || ((Want ^ AppliedFlags) & EWRGodFlag::Noclip))
	{
		Body->SetActorEnableCollision((Want & EWRGodFlag::Noclip) == 0);
	}
	AppliedTo = Body;
	AppliedFlags = Want;
}

void UWRGodComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!bTester && !bHost)
	{
		return;
	}
	ApplyMovement();
	if (GetOwner()->HasAuthority())
	{
		ServerClock += DeltaTime;
		if (ServerClock >= WRGodImpl::Tune(TEXT("tickSeconds"), 0.25f))
		{
			ServerClock = 0.f;
			ServerTick();
		}
	}
	const AWRPlayerState* PS = Cast<AWRPlayerState>(GetOwner());
	const APlayerController* PC = PS ? Cast<APlayerController>(PS->GetOwner()) : nullptr;
	if (PC && PC->IsLocalController())
	{
		// The hitboxes draw every frame while they're on (and the tick goes back to 4 a second when they're off).
		SetComponentTickInterval(bShowHitboxes ? 0.f : 0.25f);
		if (bShowHitboxes) DrawHitboxes();
	}
}

void UWRGodComponent::ServerTick()
{
	AWRPlayerState* PS = Cast<AWRPlayerState>(GetOwner());
	AWRCharacterBase* Body = PS ? PS->GetPawn<AWRCharacterBase>() : nullptr;
	if (!Body || !Body->IsAlive()) return;
	LastAlive = Body->GetActorLocation();
	bHasLastAlive = true;
	UAbilitySystemComponent* ASC = Body->GetAbilitySystemComponent();
	const UWRAttributeSet* A = Body->GetAttributes();
	if (!ASC || !A) return;
	if (Flags & EWRGodFlag::Invulnerable)
	{
		WRGodImpl::FullHealth(Body);   // also what reached health some other way than a blow
	}
	if (Flags & EWRGodFlag::Vitals)
	{
		for (const WRGodImpl::FBar& Bar : WRGodImpl::Bars)
		{
			const float Max = (A->*Bar.Max)();
			if (Max > 0.f && ASC->GetNumericAttributeBase(Bar.Attr()) < Max) ASC->SetNumericAttributeBase(Bar.Attr(), Max);
		}
		if (A->GetHunger() < 100.f) ASC->SetNumericAttributeBase(UWRAttributeSet::GetHungerAttribute(), 100.f);
		if (A->GetThirst() < 100.f) ASC->SetNumericAttributeBase(UWRAttributeSet::GetThirstAttribute(), 100.f);
		if (A->GetMaxHealthLost() > 0.f) ASC->SetNumericAttributeBase(UWRAttributeSet::GetMaxHealthLostAttribute(), 0.f);
		if (A->GetBurnBuildup() > 0.f) ASC->SetNumericAttributeBase(UWRAttributeSet::GetBurnBuildupAttribute(), 0.f);
		if (A->GetFrostBuildup() > 0.f) ASC->SetNumericAttributeBase(UWRAttributeSet::GetFrostBuildupAttribute(), 0.f);
		if (Body->Status) for (int32 Id = 0; Id < WRStatus::Count; ++Id) Body->Status->ReduceBuildup(Id, 100000.f);
		if (UWRSurvivalComponent* Survival = PS->GetSurvival(); Survival && Survival->GetCorruption() > 0.f) Survival->AddCorruption(-Survival->GetCorruption());
	}
	if (Flags & EWRGodFlag::Unseen)
	{
		// Anything that had you lets you go (PickTarget and the bosses' pick skip you from now on).
		for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
		{
			if (It->GetAggroTarget() == Body) It->SetAggroTarget(nullptr);
			if (It->CombatTarget.Get() == Body) It->CombatTarget = nullptr;
		}
	}
}

void UWRGodComponent::DrawHitboxes() const
{
	const AWRPlayerState* PS = Cast<AWRPlayerState>(GetOwner());
	const APawn* Me = PS ? PS->GetPawn() : nullptr;
	UWorld* World = GetWorld();
	if (!Me || !World) return;
	const float Range = WRGodImpl::Tune(TEXT("hitboxRange"), 3000.f);
	for (TActorIterator<AWRCharacterBase> It(World); It; ++It)
	{
		const AWRCharacterBase* C = *It;
		if (!C->IsAlive() || FVector::Dist(C->GetActorLocation(), Me->GetActorLocation()) > Range) continue;
		const UCapsuleComponent* Cap = C->GetCapsuleComponent();
		if (!Cap) continue;
		const AWRCreature* Creature = Cast<AWRCreature>(C);
		const AActor* After = Creature ? Creature->GetAggroRep() : nullptr;
		// Players green, tames blue, wild amber, anything after you red.
		const FColor Col = C->GetPlayerState() ? FColor(80, 220, 120) : Creature && Creature->IsTamed() ? FColor(90, 160, 255) : After == Me ? FColor(255, 60, 50) : FColor(255, 176, 60);
		DrawDebugCapsule(World, Cap->GetComponentLocation(), Cap->GetScaledCapsuleHalfHeight(), Cap->GetScaledCapsuleRadius(), Cap->GetComponentQuat(), Col, false, -1.f, 0, 1.5f);
		if (After)
		{
			DrawDebugLine(World, C->GetActorLocation() + FVector(0.f, 0.f, 40.f), After->GetActorLocation() + FVector(0.f, 0.f, 40.f), Col, false, -1.f, 0, 1.f);
		}
	}
}

// ---------------------------------------------------------------- the world's marks

bool UWRGodWorld::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld();
}

void UWRGodWorld::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (InWorld.GetNetMode() != NM_Client) Load();
}

UWRGodWorld* UWRGodWorld::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UWRGodWorld>() : nullptr;
}

void UWRGodWorld::Load()
{
	Marks = MakeShared<FJsonObject>();
	const FString Dir = WRWorlds::CurrentDir();
	FString Text;
	TSharedPtr<FJsonObject> Json;
	if (!Dir.IsEmpty() && FFileHelper::LoadFileToString(Text, *FPaths::Combine(Dir, TEXT("tested.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Json) && Json.IsValid())
	{
		Marks = Json;
		UE_LOG(LogWildreach, Log, TEXT("GOD this world %s marked tested (tested.json)"), IsWorldTested() ? TEXT("is") : TEXT("isn't"));
	}
}

void UWRGodWorld::Save() const
{
	const FString Dir = WRWorlds::CurrentDir();
	if (Dir.IsEmpty() || !Marks.IsValid()) return;
	FString Text;
	FJsonSerializer::Serialize(Marks.ToSharedRef(), TJsonWriterFactory<>::Create(&Text));
	FFileHelper::SaveStringToFile(Text, *FPaths::Combine(Dir, TEXT("tested.json")));
}

bool UWRGodWorld::IsWorldTested() const
{
	return Marks.IsValid() && Marks->HasField(TEXT("world"));
}

bool UWRGodWorld::IsCharacterTested(const FString& Name) const
{
	const TSharedPtr<FJsonObject>* Chars = nullptr;
	return Marks.IsValid() && Marks->TryGetObjectField(TEXT("characters"), Chars) && (*Chars)->HasField(Name);
}

void UWRGodWorld::Mark(const FString& Character, const FString& By, bool bWorld)
{
	if (!Marks.IsValid()) Marks = MakeShared<FJsonObject>();
	const FString Now = FDateTime::UtcNow().ToIso8601();
	const auto Note = [&](const TSharedPtr<FJsonObject>& Row)
	{
		if (!Row->HasField(TEXT("first"))) { Row->SetStringField(TEXT("first"), Now); Row->SetStringField(TEXT("by"), By); }
		Row->SetStringField(TEXT("last"), Now);
		double Uses = 0.0;
		Row->TryGetNumberField(TEXT("uses"), Uses);
		Row->SetNumberField(TEXT("uses"), Uses + 1.0);
	};
	const bool bWasWorld = IsWorldTested();
	if (!Character.IsEmpty())
	{
		const TSharedPtr<FJsonObject>* Chars = nullptr;
		TSharedPtr<FJsonObject> C = Marks->TryGetObjectField(TEXT("characters"), Chars) ? *Chars : MakeShared<FJsonObject>();
		const TSharedPtr<FJsonObject>* Row = nullptr;
		TSharedPtr<FJsonObject> R = C->TryGetObjectField(Character, Row) ? *Row : MakeShared<FJsonObject>();
		if (!R->HasField(TEXT("first"))) UE_LOG(LogWildreach, Log, TEXT("GOD %s is a test character from now on (no achievements or kill-time records)"), *Character);
		Note(R);
		C->SetObjectField(Character, R);
		Marks->SetObjectField(TEXT("characters"), C);
	}
	if (bWorld)
	{
		const TSharedPtr<FJsonObject>* W = nullptr;
		TSharedPtr<FJsonObject> R = Marks->TryGetObjectField(TEXT("world"), W) ? *W : MakeShared<FJsonObject>();
		Note(R);
		Marks->SetObjectField(TEXT("world"), R);
		if (!bWasWorld) UE_LOG(LogWildreach, Log, TEXT("GOD this world is marked tested from now on (by %s)"), *By);
	}
	Save();
	SyncComponents();
}

void UWRGodWorld::SyncComponents()
{
	const bool bPublic = WRGod::IsPublicWorld(GetWorld());
	for (TActorIterator<AWRPlayerState> It(GetWorld()); It; ++It)
	{
		if (UWRGodComponent* G = It->GetGod())
		{
			G->bWorldTested = IsWorldTested();
			G->bAIFrozen = bAIFrozen;
			G->bPublicWorld = bPublic;
			G->bCharacterTested = IsCharacterTested(It->GetPlayerName());
		}
	}
}

// ---------------------------------------------------------------- gates and helpers

bool WRGod::IsInvulnerable(const AActor* Who) { const UWRGodComponent* G = UWRGodComponent::For(Who); return G && G->Has(EWRGodFlag::Invulnerable); }
bool WRGod::OneHitKill(const AActor* Who) { const UWRGodComponent* G = UWRGodComponent::For(Who); return G && G->Has(EWRGodFlag::OneHit); }
bool WRGod::IsUnseen(const AActor* Who) { const UWRGodComponent* G = UWRGodComponent::For(Who); return G && G->Has(EWRGodFlag::Unseen); }
bool WRGod::IsFlying(const AActor* Who) { const UWRGodComponent* G = UWRGodComponent::For(Who); return G && (G->Has(EWRGodFlag::Fly) || G->Has(EWRGodFlag::Noclip)); }

float WRGod::FlySpeed(const AActor* Who)
{
	const UWRGodComponent* G = UWRGodComponent::For(Who);
	if (!G || !(G->Has(EWRGodFlag::Fly) || G->Has(EWRGodFlag::Noclip))) return 0.f;
	return WRGodImpl::Tune(TEXT("flyBase"), 600.f) * FMath::Clamp(G->FlySpeed, WRGodImpl::Tune(TEXT("flySpeedMin"), 0.5f), WRGodImpl::Tune(TEXT("flySpeedMax"), 10.f));
}

float WRGod::MoveMult(const AActor* Who)
{
	const UWRGodComponent* G = UWRGodComponent::For(Who);
	return G && G->MayUse() && G->MoveMult > 0.f ? G->MoveMult : 1.f;
}

bool WRGod::IsAIFrozen(const UWorld* World)
{
	const UWRGodWorld* G = World ? World->GetSubsystem<UWRGodWorld>() : nullptr;
	return G && G->bAIFrozen;
}

bool WRGod::IsLocalTester(const APlayerController* PC)
{
	const UWRGodComponent* G = PC && PC->IsLocalController() ? UWRGodComponent::For(PC) : nullptr;
	return G && G->IsOn();
}

bool WRGod::IsThisMachineTester()
{
	UWorld* World = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	return IsLocalTester(World ? World->GetFirstPlayerController() : nullptr);
}

bool WRGod::IsTestedCharacter(const AActor* Any)
{
	const UWRGodComponent* G = UWRGodComponent::For(Any);
	if (G && G->bCharacterTested) return true;
	const AWRPlayerState* PS = WRGodImpl::StateOf(Any);
	return PS && IsTestedName(PS->GetWorld(), PS->GetPlayerName());
}

bool WRGod::IsTestedName(const UWorld* World, const FString& Name)
{
	const UWRGodWorld* G = World ? World->GetSubsystem<UWRGodWorld>() : nullptr;
	return G && G->IsCharacterTested(Name);
}

bool WRGod::IsPublicWorld(const UWorld* World)
{
	if (!World || World->GetNetMode() != NM_DedicatedServer || FParse::Param(FCommandLine::Get(), TEXT("wrtestworld")))
	{
		return false;
	}
	TArray<FString> Private;
	FWRTuning::Get().Str(TEXT("god.privatePresets"), TEXT("playtest")).ParseIntoArrayWS(Private);
	return !Private.Contains(FWRTuning::Get().GetPreset());
}

bool WRGod::TestRun()
{
#if WITH_EDITOR
	static const bool bTests = !IsRunningDedicatedServer() || FParse::Param(FCommandLine::Get(), TEXT("wrtests"));
	return bTests;
#else
	return false;
#endif
}

bool WRGod::IsDevCommand(const TArray<FString>& Args)
{
	if (Args.Num() == 0) return false;
	if (Args.Num() >= 2 && Args[1] == TEXT("dev")) return true;   // world dev, portal dev, deeds dev, artifacts dev, swamp dev...
	// The controller's own testing commands (RunServerCommand, before and after the gameplay ones).
	static const TSet<FString> Dev = {
		TEXT("setmain"), TEXT("setsub"), TEXT("givepoints"), TEXT("autospend"), TEXT("buy"), TEXT("weapon"), TEXT("spawn"), TEXT("bossinfo"),
		TEXT("vitals"), TEXT("status"), TEXT("heal"), TEXT("killme"), TEXT("goto"), TEXT("gotoaltar"), TEXT("artifacts"), TEXT("bossdmg"),
		TEXT("clearcreatures"), TEXT("corruption"), TEXT("creatureattack"), TEXT("creaturedrive"), TEXT("creatureface"), TEXT("creatureflinch"),
		TEXT("creaturefree"), TEXT("creaturehp"), TEXT("equip"), TEXT("give"), TEXT("hazard"), TEXT("hearthlevel"), TEXT("hitpiece"),
		TEXT("hitplayer"), TEXT("hold"), TEXT("hour"), TEXT("hurtpack"), TEXT("packs"), TEXT("raid"), TEXT("saveworld"), TEXT("skill"),
		TEXT("skillstat"), TEXT("skillxp"), TEXT("spawnat"), TEXT("starve"), TEXT("tamedev"), TEXT("tamestat"), TEXT("torpor"), TEXT("tp"),
		TEXT("water"), TEXT("wear"), TEXT("weather"), TEXT("wildlife"), TEXT("unhurt"), TEXT("learnbp"), TEXT("souls"), TEXT("floorscan"), TEXT("setdown") };
	return Dev.Contains(Args[0]);
}

FString WRGod::Block(const AWRPlayerController* PC)
{
	if (IsOwnWorld(PC)) return FString();   // your own world: yours to do anything in, no Freedom35 proof (Raven 12-27)
	const UWRGodComponent* G = UWRGodComponent::For(PC);
	if (!G || !G->bTester) return TEXT("not a tester");
	// Public servers too (Aaron 11-16, r-pubserver): only the gate word is needed, on every world.
	if (!G->bArmed) return TEXT("God mode is off: type god-mode in the chat line to turn it on.");
	return FString();
}

bool WRGod::ChatLine(AWRPlayerController* PC, const FString& Line)
{
	UWRGodComponent* G = PC ? UWRGodComponent::For(PC) : nullptr;
	FString Word = Line.TrimStartAndEnd().ToLower();
	Word.RemoveFromStart(TEXT("/"));
	const FString Gate = FWRTuning::Get().Str(TEXT("god.gateWord"), TEXT("god-mode")).ToLower();
	if (!G || !G->bTester || Word != Gate)
	{
		return false;   // anyone else: an ordinary chat line, so nothing tells a player there's anything behind the word
	}
	const FString Name = PC->PlayerState ? PC->PlayerState->GetPlayerName() : FString(TEXT("?"));
	G->bArmed = !G->bArmed;
	if (!G->bArmed)
	{
		// Off: every power with it, the flight let go where they are, and the world's creatures woken if no other tester
		// in god mode wants them frozen.
		G->Flags = 0;
		G->ApplyMovement();
		bool bOtherOn = false;
		for (TActorIterator<AWRPlayerState> It(PC->GetWorld()); It; ++It)
		{
			const UWRGodComponent* O = It->GetGod();
			bOtherOn |= O && O != G && O->IsOn();
		}
		UWRGodWorld* W = UWRGodWorld::Get(PC);
		if (W && W->bAIFrozen && !bOtherOn) W->bAIFrozen = false;
		if (W) W->SyncComponents();
		// (The panel closes itself on the owner once bArmed replicates: SGodPanel's tick.)
		PC->ClientNotify(TEXT("God mode off"));
	}
	else
	{
		if (UWRGodWorld* W = UWRGodWorld::Get(PC)) W->SyncComponents();
		PC->ClientNotify(IsPublicWorld(PC->GetWorld())
			? TEXT("God mode on (public server: what you change here marks this world tested). F9 opens the panel; type god-mode again to turn it off.")
			: TEXT("God mode on. F9 opens the panel (on a pad: the journal's last page); type god-mode again to turn it off."));
	}
	WRAccess::RefreshRoles(PC->GetWorld());   // moderation follows god mode
	G->GetOwner()->ForceNetUpdate();
	UE_LOG(LogWildreach, Log, TEXT("GOD %s (%s) %s god mode"), *G->Label, *Name, G->bArmed ? TEXT("entered") : TEXT("left"));
	return true;
}

namespace WRGodImpl
{
	/** A typed line's words, the first in lower case without its slash. */
	TArray<FString> QuickWords(const FString& Line)
	{
		TArray<FString> Words;
		Line.ParseIntoArrayWS(Words);
		if (Words.Num() > 0)
		{
			Words[0].RemoveFromStart(TEXT("."));   // ("./speed 4", as a shell has it)
			Words[0].RemoveFromStart(TEXT("/"));
			Words[0].ToLowerInline();
		}
		return Words;
	}
}

namespace WRGodImpl
{
	/** The plain commands and what /help says about each (aliases: the ones with no line of their own). */
	struct FQuick { const TCHAR* Word; const TCHAR* Help; };
	const FQuick Quicks[] = {
		{ TEXT("fly"), TEXT("/fly: fly (again: stop). /fly 8 sets the speed, 0.5 to 10") },
		{ TEXT("ghost"), TEXT("/ghost: fly through anything (again: stop)") },
		{ TEXT("speed"), TEXT("/speed 4: walk, run, swim, ride and fly 4 times as fast (/speed alone: back to normal)") },
		{ TEXT("tp"), TEXT("/tp <place, player or land>: go there. /tp 1200 -340 goes to a spot in metres") },
		{ TEXT("back"), TEXT("/back: where you were before the last /tp") },
		{ TEXT("places"), TEXT("/places <word>: the places /tp knows") },
		{ TEXT("god"), TEXT("/god: nothing hurts you, and hunger, thirst and stamina stay full (again: stop)") },
		{ TEXT("onehit"), TEXT("/onehit: everything dies in one hit (again: stop)") },
		{ TEXT("unseen"), TEXT("/unseen: creatures don't notice you (again: stop)") },
		{ TEXT("freeze"), TEXT("/freeze: every creature stands still (again: they move)") },
		{ TEXT("heal"), TEXT("/heal: health, food, water and stamina full") },
		{ TEXT("unstuck"), TEXT("/unstuck: step out to the nearest open ground") },
		{ TEXT("kill"), TEXT("/kill: die here and choose where to wake") },
		{ TEXT("give"), TEXT("/give <item> <how many>") },
		{ TEXT("spawn"), TEXT("/spawn <creature> <how many>, and 'tamed' at the end makes it yours") },
		{ TEXT("killall"), TEXT("/killall: every wild creature near you") },
		{ TEXT("time"), TEXT("/time <0 to 24, or dawn, day, dusk, night>") },
		{ TEXT("weather"), TEXT("/weather <kind, or clear>") },
		{ TEXT("help"), TEXT("/help: this list") },
		{ TEXT("commands"), nullptr }, { TEXT("stuck"), nullptr }, { TEXT("killme"), nullptr }, { TEXT("teleport"), nullptr }, { TEXT("invisible"), nullptr }, { TEXT("day"), nullptr }, { TEXT("night"), nullptr },
	};

	/** Letters and digits only, lower case: "The Bell-Ringer" -> "thebellringer". */
	FString Plain(const FString& S)
	{
		FString Out;
		for (const TCHAR C : S) if (FChar::IsAlnum(C)) Out.AppendChar(FChar::ToLower(C));
		return Out;
	}

	/** How well a typed name fits one: 5 the same, 4 its start, 3 the start of a word in it, 2 somewhere in it, 0 not. */
	int32 Fit(const FString& Typed, const FString& Name)
	{
		const FString T = Plain(Typed);
		FString N = Plain(Name);
		if (T.IsEmpty() || N.IsEmpty()) return 0;
		if (N == T || N == TEXT("the") + T) return 5;
		if (N.StartsWith(T) || N.StartsWith(TEXT("the") + T)) return 4;
		TArray<FString> Words;
		Name.Replace(TEXT("_"), TEXT(" ")).Replace(TEXT("-"), TEXT(" ")).ParseIntoArrayWS(Words);
		for (int32 i = 1; i < Words.Num(); ++i)
		{
			FString Rest;
			for (int32 k = i; k < Words.Num(); ++k) Rest += Plain(Words[k]);
			if (Rest.StartsWith(T)) return 3;
		}
		return N.Contains(T) ? 2 : 0;
	}

	/** The best fit of a typed name among N rows (names from NameOf, two each: its id and its name): the closest, then the
	 *  shortest name. INDEX_NONE: none. */
	template <typename FNames>
	int32 Best(const FString& Typed, int32 N, FNames&& NamesOf)
	{
		int32 At = INDEX_NONE, Score = 0, Len = 0;
		for (int32 i = 0; i < N; ++i)
		{
			const TPair<FString, FString> Names = NamesOf(i);
			const int32 S = FMath::Max(Fit(Typed, Names.Key), Fit(Typed, Names.Value));
			if (S > Score || (S == Score && S > 0 && Names.Value.Len() < Len)) { At = i; Score = S; Len = Names.Value.Len(); }
		}
		return At;
	}

	void Say(AWRPlayerController* PC, const FString& Text, bool bFromChat)
	{
		PC->ClientMessage(Text);   // the ~ console
		if (bFromChat) PC->ClientChat(FString(), Text, WRChat::System);
	}
}

bool WRGod::IsOwnWorld(const APlayerController* PC)
{
	return PC && PC->HasAuthority() && PC->IsLocalController();
}

bool WRGod::IsQuick(const FString& Line)
{
	const TArray<FString> Words = WRGodImpl::QuickWords(Line);
	if (Words.Num() == 0) return false;
	for (const WRGodImpl::FQuick& Q : WRGodImpl::Quicks) if (Words[0] == Q.Word) return true;
	return false;
}

/** Every plain command but /fly and /ghost (allowed already: WRGod::Quick checked whose world it is). */
static void QuickOther(AWRPlayerController* PC, UWRGodComponent* G, const TArray<FString>& Words, bool bFromChat)
{
	using namespace WRGodImpl;
	FString Word = Words[0];
	UWorld* World = PC->GetWorld();
	AWRCharacterBase* Body = Cast<AWRCharacterBase>(PC->GetPawn());
	const auto RunLine = [PC](const FString& L) { TArray<FString> A; (TEXT("god ") + L).ParseIntoArrayWS(A); WRGod::Run(PC, A); };
	TArray<FString> Rest(Words);
	Rest.RemoveAt(0);

	if (Word == TEXT("help") || Word == TEXT("commands"))
	{
		for (const FQuick& Q : Quicks) if (Q.Help) Say(PC, Q.Help, bFromChat);
		return;
	}
	if (Word == TEXT("god") || Word == TEXT("onehit") || Word == TEXT("unseen") || Word == TEXT("invisible"))
	{
		const uint16 F = Word == TEXT("god") ? uint16(EWRGodFlag::Invulnerable | EWRGodFlag::Vitals) : Word == TEXT("onehit") ? uint16(EWRGodFlag::OneHit) : uint16(EWRGodFlag::Unseen);
		const bool bOn = (G->Flags & F) != F;
		G->Flags = bOn ? uint16(G->Flags | F) : uint16(G->Flags & ~F);
		G->GetOwner()->ForceNetUpdate();
		if (bOn) if (UWRGodWorld* W = UWRGodWorld::Get(PC)) W->Mark(PC->PlayerState ? PC->PlayerState->GetPlayerName() : FString(), G->Label.IsEmpty() ? FString(TEXT("host")) : G->Label, false);
		const TCHAR* What = Word == TEXT("god") ? TEXT("God") : Word == TEXT("onehit") ? TEXT("One hit") : TEXT("Unseen");
		const FString Line = FString::Printf(TEXT("%s %s"), What, bOn ? TEXT("on") : TEXT("off"));
		PC->ClientNotify(Line);
		Say(PC, Line, bFromChat);
		UE_LOG(LogWildreach, Log, TEXT("GOD /%s %s"), *Word, bOn ? TEXT("on") : TEXT("off"));
		return;
	}
	if (Word == TEXT("speed"))
	{
		// (Raven 12-27: "/speed 4 moves 4x faster", on foot and in the air. On top of /fly's own speed and Sprint.)
		const float X = Rest.Num() > 0 ? FCString::Atof(*Rest[0]) : 0.f;
		if (Rest.Num() > 0 && X <= 0.f) { Say(PC, TEXT("/speed <how many times as fast, 0.1 to 30>"), bFromChat); return; }
		if (Rest.Num() == 0 && G->MoveMult == 1.f) { Say(PC, TEXT("/speed 4 moves you 4 times as fast. /speed alone puts it back"), bFromChat); return; }
		G->MoveMult = X > 0.f ? FMath::Clamp(X, Tune(TEXT("speedMin"), 0.1f), Tune(TEXT("speedMax"), 30.f)) : 1.f;
		G->GetOwner()->ForceNetUpdate();
		if (G->MoveMult != 1.f) if (UWRGodWorld* W = UWRGodWorld::Get(PC)) W->Mark(PC->PlayerState ? PC->PlayerState->GetPlayerName() : FString(), G->Label.IsEmpty() ? FString(TEXT("host")) : G->Label, false);
		const FString Line = G->MoveMult == 1.f ? FString(TEXT("Speed back to normal")) : FString::Printf(TEXT("Speed x%s. /speed alone puts it back"), *FString::SanitizeFloat(G->MoveMult, 0));
		PC->ClientNotify(Line);
		Say(PC, Line, bFromChat);
		UE_LOG(LogWildreach, Log, TEXT("GOD /speed x%.2f"), G->MoveMult);
		return;
	}
	if (Word == TEXT("freeze"))
	{
		const UWRGodWorld* W = UWRGodWorld::Get(PC);
		RunLine(W && W->bAIFrozen ? TEXT("freeze 0") : TEXT("freeze 1"));
		return;
	}
	if (Word == TEXT("heal") && (!Body || !Body->IsAlive())) { RunLine(TEXT("revive")); return; }
	if (Word == TEXT("heal") || Word == TEXT("killall")) { RunLine(Word); return; }
	if (Word == TEXT("day") || Word == TEXT("night")) { Rest = { Word }; Word = TEXT("time"); }
	if (Word == TEXT("time"))
	{
		const FString H = Rest.Num() > 0 ? Rest[0].ToLower() : FString();
		const float Hour = H == TEXT("dawn") || H == TEXT("morning") ? 6.5f : H == TEXT("day") || H == TEXT("noon") ? 12.f : H == TEXT("dusk") || H == TEXT("evening") ? 19.f
			: H == TEXT("night") || H == TEXT("midnight") ? 23.f : !H.IsEmpty() && FChar::IsDigit(H[0]) ? FCString::Atof(*H) : -1.f;
		if (Hour < 0.f) Say(PC, TEXT("/time <0 to 24, or dawn, day, dusk, night>"), bFromChat);
		else RunLine(FString::Printf(TEXT("hour %.2f"), Hour));
		return;
	}
	if (Word == TEXT("weather"))
	{
		const FName Land = Body ? WRBiome::At(World, Body->GetActorLocation()) : NAME_None;
		const FString Typed = FString::Join(Rest, TEXT(" "));
		TArray<TPair<FString, FString>> Kinds;
		if (const TSharedPtr<FJsonObject> J = FWRTuning::LoadDataFile(TEXT("weather.json")))
		{
			for (const TSharedPtr<FJsonValue>& B : J->GetArrayField(TEXT("biomes")))
			{
				if (FName(*Str(B->AsObject(), TEXT("biome"))) != Land) continue;
				const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
				if (B->AsObject()->TryGetArrayField(TEXT("kinds"), List)) for (const TSharedPtr<FJsonValue>& K : *List) Kinds.Emplace(Str(K->AsObject(), TEXT("id")), Str(K->AsObject(), TEXT("name")));
			}
		}
		if (Typed.Equals(TEXT("clear"), ESearchCase::IgnoreCase)) { RunLine(FString::Printf(TEXT("weather %s clear 1"), *Land.ToString())); return; }
		const int32 i = Best(Typed, Kinds.Num(), [&Kinds](int32 k) { return Kinds[k]; });
		if (Kinds.IsValidIndex(i)) { RunLine(FString::Printf(TEXT("weather %s %s 15"), *Land.ToString(), *Kinds[i].Key)); return; }
		FString Names;
		for (const TPair<FString, FString>& K : Kinds) Names += K.Value + TEXT(", ");
		Say(PC, FString::Printf(TEXT("Weather in %s: %sclear"), *WRBiome::Name(Land), *Names), bFromChat);
		return;
	}
	if (Word == TEXT("give") || Word == TEXT("spawn"))
	{
		const bool bGive = Word == TEXT("give");
		const bool bTamed = !bGive && Rest.Num() > 1 && Rest.Last().Equals(TEXT("tamed"), ESearchCase::IgnoreCase);
		if (bTamed) Rest.Pop();
		int32 Count = 1;
		if (Rest.Num() > 1 && Rest.Last().IsNumeric()) Count = FMath::Max(1, FCString::Atoi(*Rest.Pop()));
		const FString Typed = FString::Join(Rest, TEXT(" "));
		const TArray<FWRItemDef>& Items = FWRItemRegistry::Get().All();
		const TArray<FWRCreatureDef>& Creatures = FWRCreatureRegistry::Get().All();
		const int32 i = bGive ? Best(Typed, Items.Num(), [&Items](int32 k) { return TPair<FString, FString>(Items[k].Id.ToString(), Items[k].Name); })
			: Best(Typed, Creatures.Num(), [&Creatures](int32 k) { return TPair<FString, FString>(Creatures[k].Id.ToString(), Creatures[k].Name); });
		if (i == INDEX_NONE)
		{
			Say(PC, Typed.IsEmpty() ? FString(bGive ? TEXT("/give <item> <how many>") : TEXT("/spawn <creature> <how many>")) : FString::Printf(TEXT("Nothing is called \"%s\""), *Typed), bFromChat);
			return;
		}
		if (bGive) RunLine(FString::Printf(TEXT("give %s %d"), *Items[i].Id.ToString(), Count));
		else RunLine(FString::Printf(TEXT("spawn %s %d%s"), *Creatures[i].Id.ToString(), Count, bTamed ? TEXT(" tamed") : TEXT("")));
		return;
	}

	// The places: /places, /tp, /back.
	const TArray<FWRGodPlace> Places = BuildPlaces(PC);
	const FString Typed = FString::Join(Rest, TEXT(" "));
	if (Word == TEXT("places"))
	{
		TArray<FString> Lines;
		for (const FWRGodPlace& P : Places)
		{
			if (Typed.IsEmpty() ? (P.Kind == TEXT("village") || P.Kind == TEXT("camp")) : (Fit(Typed, P.Name) > 0 || Fit(Typed, P.Kind.ToString()) > 0 || Fit(Typed, WRBiome::Name(P.Land)) > 0))
			{
				Lines.Add(FString::Printf(TEXT("%s (%s, %s)"), *P.Name, *P.Kind.ToString(), *WRBiome::Name(P.Land)));
			}
		}
		const int32 Show = FMath::Min(Lines.Num(), bFromChat ? 6 : 40);
		for (int32 i = 0; i < Show; ++i) Say(PC, Lines[i], bFromChat);
		Say(PC, Lines.Num() == 0 ? FString(TEXT("No place fits that")) : Show < Lines.Num() ? FString::Printf(TEXT("...and %d more: /places <word> narrows it"), Lines.Num() - Show)
			: FString::Printf(TEXT("%d places. /tp <name> goes there"), Lines.Num()), bFromChat);
		return;
	}
	if (!Body || !Body->IsAlive()) { PC->ClientNotify(TEXT("Not while you're down")); return; }
	if (Word == TEXT("kill") || Word == TEXT("killme"))
	{
		UE_LOG(LogWildreach, Log, TEXT("GOD /kill"));
		Body->Die(nullptr);
		return;
	}
	if (Word == TEXT("unstuck") || Word == TEXT("stuck"))
	{
		const float Half = Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		FVector Feet = Body->GetActorLocation() - FVector(0.f, 0.f, Half), Stand;
		float LandZ = 0.f;
		// (under the ground and not in a cave: up to the top of it first)
		if (WRLand::GroundUnder(Feet, LandZ) && LandZ > Feet.Z + 200.f && !WRBiome::IsUnderground(World, Feet) && !WRLand::InLandCave(Feet)) Feet.Z = LandZ;
		const bool bFound = WRBeds::FindStand(World, Feet, Half, Body->GetActorRotation().Yaw, 180.f, { Body }, Stand);
		if (bFound)
		{
			Body->TeleportTo(Stand, Body->GetActorRotation(), false, true);
			Body->GetCharacterMovement()->Velocity = FVector::ZeroVector;
		}
		UE_LOG(LogWildreach, Log, TEXT("GOD /unstuck from %s: %s"), *Feet.ToCompactString(), bFound ? *Stand.ToCompactString() : TEXT("no open ground near"));
		Say(PC, bFound ? TEXT("Stepped out") : TEXT("No open ground near: /ghost walks through things"), bFromChat);
		return;
	}
	FVector To = FVector::ZeroVector;
	FString Name;
	if (Word == TEXT("back"))
	{
		if (!G->bHasQuickBack) { Say(PC, TEXT("You haven't gone anywhere with /tp yet"), bFromChat); return; }
		To = G->QuickBack;
		Name = TEXT("where you were");
	}
	else if (Rest.Num() == 2 && Rest[0].IsNumeric() && Rest[1].IsNumeric())
	{
		To = FVector(FCString::Atof(*Rest[0]) * 100.f, FCString::Atof(*Rest[1]) * 100.f, 0.f);
		if (FMath::Abs(To.X) > 3.0e6 || FMath::Abs(To.Y) > 3.0e6) { Say(PC, TEXT("That's off the map"), bFromChat); return; }
		Name = FString::Printf(TEXT("%s, %s"), *Rest[0], *Rest[1]);
	}
	else
	{
		if (Typed.IsEmpty()) { Say(PC, TEXT("/tp <place, player or land>. /places lists them"), bFromChat); return; }
		int32 i = Best(Typed, Places.Num(), [&Places](int32 k) { return TPair<FString, FString>(FString(), Places[k].Name); });
		const int32 Score = Places.IsValidIndex(i) ? Fit(Typed, Places[i].Name) : 0;
		if (Score < 4)
		{
			// A land's name ("/tp tundra"): its first camp, else its first village, else its first place of any kind.
			static const TCHAR* Kinds[] = { TEXT("camp"), TEXT("village"), nullptr };
			int32 Found = INDEX_NONE;
			for (const TCHAR* Kind : Kinds)
			{
				Found = Places.IndexOfByPredicate([&](const FWRGodPlace& P) { return !P.Land.IsNone() && P.Kind != TEXT("player") && (!Kind || P.Kind == Kind) && FMath::Max(Fit(Typed, P.Land.ToString()), Fit(Typed, WRBiome::Name(P.Land))) >= 3; });
				if (Found != INDEX_NONE) break;
			}
			if (Found != INDEX_NONE) i = Found;
		}
		if (!Places.IsValidIndex(i)) { Say(PC, FString::Printf(TEXT("No place is called \"%s\". /places <word> looks for one"), *Typed), bFromChat); return; }
		// (a camp's middle is its fire: beside it)
		To = Places[i].Where + (Places[i].Kind == TEXT("camp") ? FVector(0.f, -420.f, 0.f) : FVector::ZeroVector);
		Name = Places[i].Name;
	}
	const FVector From = Body->GetActorLocation();
	Body->TeleportTo(Word == TEXT("back") ? To : LandAt(World, Body, To), Body->GetActorRotation(), false, true);
	if (Word != TEXT("back")) FaceShrine(PC, Body);
	G->QuickBack = From;
	G->bHasQuickBack = true;
	if (UWRGodWorld* W = UWRGodWorld::Get(PC)) W->Mark(PC->PlayerState ? PC->PlayerState->GetPlayerName() : FString(), G->Label.IsEmpty() ? FString(TEXT("host")) : G->Label, false);
	PC->ClientNotify(TEXT("At ") + Name);
	Say(PC, FString::Printf(TEXT("At %s. /back returns"), *Name), bFromChat);
	UE_LOG(LogWildreach, Log, TEXT("GOD /%s '%s' -> %s, %s"), *Word, *Typed, *Name, *Body->GetActorLocation().ToCompactString());
}

bool WRGod::Quick(AWRPlayerController* PC, const FString& Line, bool bFromChat)
{
	using namespace WRGodImpl;
	if (!PC || !IsQuick(Line)) return false;
	const TArray<FString> Words = QuickWords(Line);
	const FString Name = PC->PlayerState ? PC->PlayerState->GetPlayerName() : FString(TEXT("?"));
	UWRGodComponent* G = UWRGodComponent::For(PC);
	// Your own world (single player, or the one you host): yours to fly round. On anyone else's, only a verified tester.
	const bool bOwnWorld = IsOwnWorld(PC);
	if (!G || (!bOwnWorld && !G->IsOn()))
	{
		UE_LOG(LogWildreach, Log, TEXT("GOD /%s refused for %s: not their world"), *Words[0], *Name);
		PC->ClientNotify(FString::Printf(TEXT("/%s only works in a world you host"), *Words[0]));
		return true;
	}
	G->bHost |= bOwnWorld;
	if (Words[0] != TEXT("fly") && Words[0] != TEXT("ghost"))
	{
		TArray<FString> Said(Words);
		if (Said[0] == TEXT("teleport")) Said[0] = TEXT("tp");
		QuickOther(PC, G, Said, bFromChat);
		return true;
	}
	AWRCharacterBase* Body = Cast<AWRCharacterBase>(PC->GetPawn());
	if (!Body || !Body->IsAlive())
	{
		PC->ClientNotify(FString::Printf(TEXT("/%s needs you up and about"), *Words[0]));
		return true;
	}
	const bool bGhost = Words[0] == TEXT("ghost");
	const uint16 Flag = bGhost ? uint16(EWRGodFlag::Noclip) : uint16(EWRGodFlag::Fly);
	// A number is the speed ("/fly 5", 0.5 to 10), and always turns it on.
	const bool bSpeed = Words.Num() > 1 && FCString::Atof(*Words[1]) > 0.f;
	const bool bOn = bSpeed || (G->Flags & Flag) == 0;
	if (!bOn && (G->Flags & EWRGodFlag::Noclip))
	{
		// Solid again inside a rock or a wall would stick you there: it stays on until you're in the open.
		UWorld* World = PC->GetWorld();
		Body->SetActorEnableCollision(true);
		const bool bInside = World->EncroachingBlockingGeometry(Body, Body->GetActorLocation(), Body->GetActorRotation());
		Body->SetActorEnableCollision(false);
		if (bInside)
		{
			PC->ClientNotify(TEXT("You're inside something solid: move into the open, then type it again"));
			return true;
		}
	}
	if (bSpeed) G->FlySpeed = FMath::Clamp(FCString::Atof(*Words[1]), Tune(TEXT("flySpeedMin"), 0.5f), Tune(TEXT("flySpeedMax"), 10.f));
	else if (bOn && (G->Flags & EWRGodFlag::Fly) == 0 && G->FlySpeed == 1.f) G->FlySpeed = Tune(TEXT("quickFlySpeed"), 3.f);   // (the island is 14 km across)
	uint16 Next = G->Flags;
	if (bGhost && bOn)
	{
		if ((Next & EWRGodFlag::Noclip) == 0) G->bFlewBeforeGhost = (Next & EWRGodFlag::Fly) != 0;
		Next |= EWRGodFlag::Noclip | EWRGodFlag::Fly;
	}
	else if (bGhost) Next &= ~(EWRGodFlag::Noclip | (G->bFlewBeforeGhost ? 0 : EWRGodFlag::Fly));
	else if (bOn) { Next |= EWRGodFlag::Fly; G->bFlewBeforeGhost = true; }
	else Next &= ~(EWRGodFlag::Fly | EWRGodFlag::Noclip);
	G->Flags = Next;
	G->ApplyMovement();
	G->GetOwner()->ForceNetUpdate();
	if (bOn)
	{
		if (UWRGodWorld* W = UWRGodWorld::Get(PC)) W->Mark(Name, G->Label.IsEmpty() ? FString(TEXT("host")) : G->Label, false);
	}
	const TCHAR* Word = bGhost ? TEXT("Ghost") : TEXT("Fly");
	Say(PC, FString::Printf(TEXT("%s %s"), Word, bOn ? TEXT("on") : TEXT("off")), bFromChat);
	PC->ClientNotify(bOn ? FString::Printf(TEXT("%s on: %sJump rises, Dive sinks, Sprint is faster. /%s again turns it off."), Word, bGhost ? TEXT("you pass through things. ") : TEXT(""), *Words[0])
		: FString::Printf(TEXT("%s off"), Word));
	UE_LOG(LogWildreach, Log, TEXT("GOD %s /%s %s (speed %.1f, %s)"), *Name, *Words[0], bOn ? TEXT("on") : TEXT("off"), G->FlySpeed, bOwnWorld ? TEXT("host") : TEXT("tester"));
	return true;
}

bool WRGod::IsModerator(const APlayerController* PC)
{
	const UWRGodComponent* G = PC ? UWRGodComponent::For(PC) : nullptr;
	return G && G->IsOn();
}

// ---------------------------------------------------------------- the proof at login

void WRGod::Challenge(AWRPlayerController* PC)
{
	UWRGodComponent* G = PC ? UWRGodComponent::For(PC) : nullptr;
	if (!G) return;
	if (G->JoinKey.IsEmpty() && PC->IsLocalController())
	{
		G->JoinKey = WRIdentity::Token();   // the host's own player (its travel URL may carry no ?WRKey)
	}
	G->Nonce = FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower();
	G->ProofTries = 0;
	if (UWRGodWorld* W = UWRGodWorld::Get(PC)) W->SyncComponents();
	PC->ClientGodChallenge(G->Nonce);
}

void WRGod::OnChallenge(AWRPlayerController* PC, const FString& Nonce)
{
	if (SWRMainMenu::IsOpen()) return;   // the menu's own backdrop world: no god mode there, so nothing is asked
	const TWeakObjectPtr<AWRPlayerController> Weak(PC);
	WRGodAuth::RequestProof(Nonce, [Weak](const FString& Proof, const FString& Label)
	{
		if (AWRPlayerController* P = Weak.Get(); P && !Proof.IsEmpty()) P->ServerGodProof(Proof);
	});
}

void WRGod::ReceiveProof(AWRPlayerController* PC, const FString& Proof)
{
	UWRGodComponent* G = PC ? UWRGodComponent::For(PC) : nullptr;
	const FString Name = PC && PC->PlayerState ? PC->PlayerState->GetPlayerName() : FString(TEXT("?"));
	if (!G) return;
	if (++G->ProofTries > int32(WRGodImpl::Tune(TEXT("proofsPerConnection"), 4.f)))
	{
		UE_LOG(LogWildreach, Warning, TEXT("GOD refused proof from %s: too many tries this connection"), *Name);
		return;
	}
	WRGodAuth::FClaims Claims;
	FString Why;
	if (!WRGodAuth::Verify(Proof, G->JoinKey, G->Nonce, Claims, Why))
	{
		UE_LOG(LogWildreach, Warning, TEXT("GOD refused proof from %s: %s"), *Name, *Why);
		return;
	}
	G->Nonce.Empty();   // once
	G->bTester = true;
	G->Label = Claims.Label;
	if (UWRGodWorld* W = UWRGodWorld::Get(PC)) W->SyncComponents();
	UE_LOG(LogWildreach, Log, TEXT("GOD %s is a verified tester (%s, Freedom35 account %s)"), *Name, *Claims.Label, *Claims.Sub);
	PC->ClientNotify(TEXT("Tester verified: type god-mode in the chat line for god mode."));
}

void WRGod::ReceivePlaces(AWRPlayerController* PC, const TArray<FWRGodPlace>& Places)
{
	if (UWRGodComponent* G = UWRGodComponent::For(PC))
	{
		G->Places = Places;
		++G->PlacesSerial;
	}
}

// ---------------------------------------------------------------- the commands

void WRGod::Run(AWRPlayerController* PC, const TArray<FString>& Args)
{
	using namespace WRGodImpl;
	if (!PC) return;
	AWRPlayerState* PS = PC->GetPlayerState<AWRPlayerState>();
	UWRGodComponent* G = UWRGodComponent::For(PC);
	const FString Name = PS ? PS->GetPlayerName() : FString(TEXT("?"));
	const FString Line = FString::Join(Args, TEXT(" "));
	const FString Why = Block(PC);
	if (!PS || !G || !Why.IsEmpty())
	{
		UE_LOG(LogWildreach, Warning, TEXT("GOD refused '%s' from %s: %s"), *Line, *Name, Why.IsEmpty() ? TEXT("no player") : *Why);
		if (G && G->bTester) PC->ClientNotify(Why);   // a non-tester hears nothing: there's no god mode for them
		return;
	}
	const auto Arg = [&Args](int32 i) { return Args.IsValidIndex(i) ? Args[i] : FString(); };
	const FString Verb = Arg(1);
	AWRCharacterBase* Body = Cast<AWRCharacterBase>(PC->GetPawn());
	UWorld* World = PC->GetWorld();
	FString Result;
	bool bWorld = false, bMark = true;

	if (Verb == TEXT("set"))
	{
		const uint16 F = FlagFromWord(Arg(2));
		const bool bOn = Arg(3) != TEXT("0");
		if (!F) Result = TEXT("unknown power");
		else
		{
			uint16 Next = bOn ? uint16(G->Flags | F) : uint16(G->Flags & ~F);
			if (F == EWRGodFlag::Noclip && bOn) Next |= EWRGodFlag::Fly;       // walls are passed in flight
			if (F == EWRGodFlag::Fly && !bOn) Next &= ~EWRGodFlag::Noclip;
			G->Flags = Next;
			G->ApplyMovement();
			Result = FString::Printf(TEXT("%s %s"), *FlagName(F), bOn ? TEXT("on") : TEXT("off"));
			bMark = bOn;
		}
	}
	else if (Verb == TEXT("flyspeed"))
	{
		G->FlySpeed = FMath::Clamp(WRNumber(Arg(2)), Tune(TEXT("flySpeedMin"), 0.5f), Tune(TEXT("flySpeedMax"), 10.f));
		G->ApplyMovement();
		bMark = false;
	}
	else if (Verb == TEXT("heal"))
	{
		FullHealth(Body);
		ClearStatuses(Body);
		if (UAbilitySystemComponent* ASC = Body ? Body->GetAbilitySystemComponent() : nullptr; ASC && Body->GetAttributes())
		{
			ASC->SetNumericAttributeBase(UWRAttributeSet::GetStaminaAttribute(), Body->GetAttributes()->GetMaxStamina());
			ASC->SetNumericAttributeBase(UWRAttributeSet::GetHungerAttribute(), 100.f);
			ASC->SetNumericAttributeBase(UWRAttributeSet::GetThirstAttribute(), 100.f);
		}
		Result = TEXT("Healed");
	}
	else if (Verb == TEXT("clearstatus"))
	{
		ClearStatuses(Body);
		Result = TEXT("Statuses cleared");
	}
	else if (Verb == TEXT("revive"))
	{
		AWRGameMode* GM = World->GetAuthGameMode<AWRGameMode>();
		if (Body && Body->IsAlive()) Result = TEXT("You're alive");
		else if (GM)
		{
			const FVector Fell = Body ? Body->GetActorLocation() : G->LastAlive;
			const bool bHere = Body != nullptr || G->bHasLastAlive;
			PS->WakeReadyAt = World->GetTimeSeconds();
			GM->Wake(PC);
			if (APawn* Fresh = PC->GetPawn(); Fresh && bHere) Fresh->TeleportTo(Land(World, Fresh, Fell), Fresh->GetActorRotation());
			Result = TEXT("Back on your feet where you fell");
		}
	}
	else if (Verb == TEXT("killall") && Body)
	{
		int32 Count = 0;
		const float Radius = Tune(TEXT("killRadius"), 4000.f);
		TArray<AWRCreature*> Doomed;
		for (TActorIterator<AWRCreature> It(World); It; ++It)
		{
			if (It->IsAlive() && !It->IsTamed() && !It->IsA<AWRTrainingDummy>() && FVector::Dist(It->GetActorLocation(), Body->GetActorLocation()) < Radius) Doomed.Add(*It);
		}
		for (AWRCreature* C : Doomed)
		{
			// Killed by you, so XP, loot, quests and souls flow as for any kill: a blow first, its death if it stood.
			const UWRAttributeSet* A = C->GetAttributes();
			FWRHit Hit;
			Hit.Instigator = Body;
			Hit.Damage = A ? A->GetHealth() + A->GetShield() + 1.f : 100000.f;
			Hit.bBurst = true;
			Hit.Origin = C->GetActorLocation();
			UWRCombatLibrary::ApplyHit(C, Hit);
			if (IsValid(C) && C->IsAlive()) C->Die(Body);
			++Count;
		}
		Result = FString::Printf(TEXT("%d killed within %.0f m"), Count, Radius / 100.f);
		bWorld = true;
	}
	else if (Verb == TEXT("places"))
	{
		G->Places = BuildPlaces(PC);
		PC->ClientGodPlaces(G->Places);
		bMark = false;
	}
	else if ((Verb == TEXT("go") || Verb == TEXT("goxy")) && Body)
	{
		FVector Where;
		bool bOk = false;
		if (Verb == TEXT("go"))
		{
			const int32 i = FCString::Atoi(*Arg(2));
			bOk = G->Places.IsValidIndex(i);
			if (bOk) { Where = G->Places[i].Where; Result = TEXT("At ") + G->Places[i].Name; }
		}
		else
		{
			Where = FVector(WRNumber(Arg(2)), WRNumber(Arg(3)), 0.f);
			bOk = FMath::Abs(Where.X) < 3.0e6 && FMath::Abs(Where.Y) < 3.0e6;
			Result = TEXT("At your waypoint");
		}
		if (bOk) { Body->TeleportTo(LandAt(World, Body, Where), Body->GetActorRotation()); FaceShrine(PC, Body); }
		else Result = TEXT("That place isn't on the list any more: refresh it");
	}
	else if (Verb == TEXT("spawn") && Body)
	{
		const FName Id(*Arg(2));
		const FWRCreatureDef* Def = FWRCreatureRegistry::Get().Find(Id);
		const int32 Count = FMath::Clamp(FCString::Atoi(*Arg(3)), 1, int32(Tune(TEXT("spawnMax"), 20.f)));
		const bool bTamed = Arg(4) == TEXT("tamed") && Def && Def->Archetype != TEXT("boss");
		int32 Made = 0;
		for (int32 i = 0; Def && i < Count; ++i)
		{
			const float Ahead = Tune(TEXT("spawnAhead"), 700.f) + Def->Radius * 2.f;
			const FVector Side = Body->GetActorRightVector() * ((i % 2 ? 1.f : -1.f) * (i + 1) / 2) * (Def->Radius * 2.5f + 80.f);
			const FVector At = Land(World, Body, Body->GetActorLocation() + Body->GetActorForwardVector() * Ahead + Side);
			if (AWRCreature* C = AWRCreature::SpawnCreature(World, Id, At, FRotator(0.f, Body->GetActorRotation().Yaw + 180.f, 0.f)))
			{
				if (bTamed) C->CompleteTame(Name);
				++Made;
			}
		}
		Result = Def ? FString::Printf(TEXT("%d %s%s"), Made, *Def->Name, bTamed ? TEXT(", tamed to you") : TEXT("")) : TEXT("unknown creature");
		bWorld = true;
	}
	else if (Verb == TEXT("give"))
	{
		const FWRItemDef* Def = FWRItemRegistry::Get().Find(FName(*Arg(2)));
		const int32 Count = FMath::Clamp(FCString::Atoi(*Arg(3)), 1, 9999);
		const int32 Left = Def ? PS->GetInventory()->AddItem(Def->Id, Count) : Count;
		Result = !Def ? TEXT("unknown item") : Left > 0 ? FString::Printf(TEXT("%d %s (%d didn't fit)"), Count - Left, *Def->Name, Left) : FString::Printf(TEXT("%d %s"), Count, *Def->Name);
	}
	else if (Verb == TEXT("giveset"))
	{
		const TArray<FName> Pieces = SetPieces(Arg(2), Arg(3) == TEXT("asc"));
		for (const FName& P : Pieces) PS->GetInventory()->AddItem(P, 1);
		Result = Pieces.Num() ? FString::Printf(TEXT("%d pieces of %s%s"), Pieces.Num(), *Arg(2), Arg(3) == TEXT("asc") ? TEXT(" (Ascendant)") : TEXT("")) : TEXT("no such set");
	}
	else if (Verb == TEXT("recipe"))
	{
		const FWRRecipe* R = FWRRecipeRegistry::Get().Find(FName(*Arg(2)));
		const int32 Times = FMath::Clamp(FCString::Atoi(*Arg(4)), 1, 50);
		if (!R) Result = TEXT("unknown recipe");
		else if (Arg(3) == TEXT("materials"))
		{
			for (const TPair<FName, int32>& In : R->Inputs) PS->GetInventory()->AddItem(In.Key, In.Value * Times);
			Result = FString::Printf(TEXT("Materials for %d x %s"), Times, *WRWorld::ItemName(R->Output));
		}
		else
		{
			PS->GetInventory()->AddItem(R->Output, R->Count * Times);
			Result = FString::Printf(TEXT("%d %s"), R->Count * Times, *WRWorld::ItemName(R->Output));
		}
	}
	else if (Verb == TEXT("blueprints"))
	{
		int32 Learned = 0;
		for (const FWRRecipe& R : FWRRecipeRegistry::Get().All())
		{
			if (!R.Blueprint.IsNone() && !PS->KnownBlueprints.Contains(R.Blueprint)) { PS->KnownBlueprints.Add(R.Blueprint); ++Learned; }
		}
		// (and the pieces a blueprint teaches: the Updraft lift, the Sun mirror, the Bone altar)
		for (const FWRPieceDef& P : FWRBuildRegistry::Get().All())
		{
			if (!P.Blueprint.IsNone() && !PS->KnownBlueprints.Contains(P.Blueprint)) { PS->KnownBlueprints.Add(P.Blueprint); ++Learned; }
		}
		Result = FString::Printf(TEXT("%d blueprints learned"), Learned);
	}
	else if (Verb == TEXT("buildkit"))
	{
		TSet<FName> Materials;
		for (const FWRPieceDef& P : FWRBuildRegistry::Get().All()) for (const TPair<FName, int32>& C : P.Cost) Materials.Add(C.Key);
		const int32 Each = int32(Tune(TEXT("buildKit"), 500.f));
		for (const FName& M : Materials) PS->GetInventory()->AddItem(M, Each);
		Result = FString::Printf(TEXT("%d of each of %d building materials"), Each, Materials.Num());
	}
	else if (Verb == TEXT("hearth"))
	{
		PC->RunDevCommand(FString::Printf(TEXT("hearthlevel %d"), FMath::Clamp(FCString::Atoi(*Arg(2)), 1, 5)));
		Result = TEXT("The nearest Hearth's tech level set (stand by one)");
		bWorld = true;
	}
	else if (Verb == TEXT("path"))
	{
		UWRPathComponent* Paths = PS->GetPaths();
		const FName Path(*Arg(3));
		const FString What = Arg(2);
		if (!FWRPathRegistry::Get().Find(Path)) Result = TEXT("unknown path");
		else if (What == TEXT("main")) { Paths->DevSetMainPath(Path); Result = TEXT("Main path set"); }
		else if (What == TEXT("sub")) { const FString R = Paths->SetSubPath(Path); Result = R.IsEmpty() ? TEXT("Subclass set") : R; }
		else if (!Paths->IsActivePath(Path)) Result = TEXT("Make it your main path or subclass first");
		else if (What == TEXT("points")) { Paths->GivePoints(Path, FMath::Clamp(FCString::Atoi(*Arg(4)), 1, 100)); Result = TEXT("Points given"); }
		else if (What == TEXT("max"))
		{
			Paths->GivePoints(Path, 100);
			const int32 Spent = Paths->AutoSpend(Path, 100);
			Result = FString::Printf(TEXT("Every ability it can learn: %d points spent"), Spent);
		}
		else if (What == TEXT("unlearn")) Result = Paths->UnlearnPath(Path) ? TEXT("Unlearned (its XP kept)") : TEXT("Nothing to unlearn");
	}
	else if (Verb == TEXT("skill"))
	{
		const FName Skill(*Arg(2));
		if (!FWRLifeSkillRegistry::Get().Find(Skill)) Result = TEXT("unknown skill");
		else { PS->GetLifeSkills()->DevSetLevel(Skill, FMath::Clamp(FCString::Atoi(*Arg(3)), 1, 100)); Result = FString::Printf(TEXT("%s level %d"), *Skill.ToString(), PS->GetLifeSkills()->GetLevel(Skill)); }
	}
	else if (Verb == TEXT("hour"))
	{
		if (AWRGameState* State = World->GetGameState<AWRGameState>())
		{
			State->SetHour(FMath::Fmod(FMath::Max(0.f, WRNumber(Arg(2))), 24.f));
			Result = FString::Printf(TEXT("Day %d, %05.2f"), State->GetDay(), State->GetHour());
		}
		bWorld = true;
	}
	else if (Verb == TEXT("weather"))
	{
		if (UWRWeatherSubsystem* Weather = World->GetSubsystem<UWRWeatherSubsystem>())
		{
			Weather->Force(FName(*Arg(2)), FName(*Arg(3)), FMath::Max(1.f, WRNumber(Arg(4))));
			Result = Arg(3) == TEXT("clear") ? TEXT("Weather cleared") : TEXT("Weather on");
		}
		bWorld = true;
	}
	else if (Verb == TEXT("event") || Verb == TEXT("invasion") || Verb == TEXT("quest") || Verb == TEXT("shrines"))
	{
		if (UWRWorldSystems* Sys = UWRWorldSystems::Get(PC))
		{
			TArray<FString> Dev = { TEXT("world"), TEXT("dev"), Verb == TEXT("shrines") ? TEXT("found") : Verb };
			for (int32 i = 2; i < Args.Num(); ++i) Dev.Add(Args[i]);
			Result = Sys->Dev(PC, Dev);
		}
		bWorld = Verb != TEXT("quest");
	}
	else if (Verb == TEXT("freeze"))
	{
		if (UWRGodWorld* W = UWRGodWorld::Get(PC))
		{
			W->bAIFrozen = Arg(2) != TEXT("0");
			W->SyncComponents();
			Result = W->bAIFrozen ? TEXT("Every creature's mind is still") : TEXT("The creatures think again");
			bWorld = W->bAIFrozen;
			bMark = W->bAIFrozen;
		}
	}
	else
	{
		Result = TEXT("unknown god command");
		bMark = false;
	}

	if (bMark)
	{
		if (UWRGodWorld* W = UWRGodWorld::Get(PC)) W->Mark(Name, G->Label, bWorld);
	}
	UE_LOG(LogWildreach, Log, TEXT("GOD %s (%s): %s -> %s"), *G->Label, *Name, *Line, Result.IsEmpty() ? TEXT("ok") : *Result);
	if (!Result.IsEmpty()) PC->ClientNotify(Result);
}

TArray<FString> WRGod::ActiveWords(const UWRGodComponent* G)
{
	TArray<FString> Out;
	if (!G || !G->IsOn()) return Out;
	if (G->Flags & EWRGodFlag::Invulnerable) Out.Add(TEXT("INVULNERABLE"));
	if (G->Flags & EWRGodFlag::Vitals) Out.Add(TEXT("ENDLESS"));
	if (G->Flags & EWRGodFlag::OneHit) Out.Add(TEXT("ONE-HIT"));
	if (G->Flags & EWRGodFlag::Noclip) Out.Add(TEXT("NOCLIP"));
	else if (G->Flags & EWRGodFlag::Fly) Out.Add(TEXT("FLY"));
	if (G->Flags & EWRGodFlag::Unseen) Out.Add(TEXT("UNSEEN"));
	if (G->bAIFrozen) Out.Add(TEXT("AI FROZEN"));
	return Out;
}

TSharedPtr<FJsonObject> WRGod::ReportContext(const APlayerController* PC)
{
	const UWRGodComponent* G = UWRGodComponent::For(PC);
	if (!G || (!G->bTester && !G->bCharacterTested && !G->bWorldTested)) return nullptr;
	const TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
	O->SetBoolField(TEXT("tester"), G->bTester);
	if (!G->Label.IsEmpty()) O->SetStringField(TEXT("label"), G->Label);
	O->SetStringField(TEXT("on"), FString::Join(ActiveWords(G), TEXT(", ")));
	O->SetBoolField(TEXT("characterTested"), G->bCharacterTested);
	O->SetBoolField(TEXT("worldTested"), G->bWorldTested);
	return O;
}
