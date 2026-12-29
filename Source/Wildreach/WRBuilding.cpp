#include "WRBuilding.h"
#include "WRStronghold.h"
#include "WROceanTypes.h"
#include "WRSwampSystems.h"
#include "WRCreature.h"
#include "WRRaiding.h"
#include "WRTaming.h"
#include "WRFarm.h"
#include "WRFarmLook.h"
#include "WRBeds.h"
#include "WRSurvival.h"
#include "WRSound.h"
#include "WRBuildLook.h"
#include "WRLifeSkills.h"
#include "WRSocial.h"
#include "Wildreach.h"
#include "WRCharacterBase.h"
#include "WRGameplayTags.h"
#include "WRCrafting.h"
#include "WRPlayerController.h"
#include "WRPlayerState.h"
#include "WRTuning.h"
#include "WRFx.h"
#include "WRMachine.h"
#include "WRMachineLook.h"
#include "WRBuildIntegrity.h"
#include "WRBuildSets.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "WREndgameLook.h"
#include "WRNet.h"
#include "WROceanBosses.h"
#include "WRNecroPath.h"
#include "WRGameMode.h"

// ---------------------------------------------------------------- registry

static TArray<TPair<FName, int32>> ParseCost(const TSharedPtr<FJsonObject>& O, const TCHAR* Field)
{
	TArray<TPair<FName, int32>> Out;
	const TSharedPtr<FJsonObject>* Cost = nullptr;
	if (O.IsValid() && O->TryGetObjectField(Field, Cost))
	{
		for (const TPair<FString, TSharedPtr<FJsonValue>>& C : (*Cost)->Values)
		{
			Out.Add({ FName(*C.Key), static_cast<int32>(C.Value->AsNumber()) });
		}
	}
	return Out;
}

FWRBuildRegistry& FWRBuildRegistry::Get()
{
	static FWRBuildRegistry Instance;
	return Instance;
}

FWRBuildRegistry::FWRBuildRegistry()
{
	Span.Add(TEXT("wood"), 4);
	Span.Add(TEXT("stone"), 6);
	const TSharedPtr<FJsonObject> Root = FWRTuning::LoadDataFile(TEXT("pieces.json"));
	if (!Root.IsValid())
	{
		return;
	}
	Root->TryGetNumberField(TEXT("gridSize"), GridSize);
	Root->TryGetNumberField(TEXT("decayPerHourWhenUnpaid"), DecayPerHourWhenUnpaid);
	const TSharedPtr<FJsonObject>* SpanObj = nullptr;
	if (Root->TryGetObjectField(TEXT("span"), SpanObj))
	{
		for (const TPair<FString, TSharedPtr<FJsonValue>>& S : (*SpanObj)->Values) Span.Add(FName(*S.Key), static_cast<int32>(S.Value->AsNumber()));
	}
	const TSharedPtr<FJsonObject>* Upkeep = nullptr;
	if (Root->TryGetObjectField(TEXT("upkeepPerPiecePerHour"), Upkeep))
	{
		for (const TPair<FString, TSharedPtr<FJsonValue>>& S : (*Upkeep)->Values) UpkeepPerPiecePerHour.Add(FName(*S.Key), S.Value->AsNumber());
	}
	const TSharedPtr<FJsonObject>* Claim = nullptr;
	if (Root->TryGetObjectField(TEXT("claim"), Claim))
	{
		(*Claim)->TryGetNumberField(TEXT("radius"), ClaimRadius);
		(*Claim)->TryGetNumberField(TEXT("radiusPerUpgrade"), ClaimRadiusPerUpgrade);
		(*Claim)->TryGetNumberField(TEXT("maxRadius"), ClaimMaxRadius);
		ClaimUpgradeCost = ParseCost(*Claim, TEXT("upgradeCost"));
	}
	const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
	if (Root->TryGetArrayField(TEXT("pieces"), List))
	{
		for (const TSharedPtr<FJsonValue>& V : *List)
		{
			const TSharedPtr<FJsonObject> O = V->AsObject();
			FWRPieceDef D;
			D.Id = FName(*O->GetStringField(TEXT("id")));
			D.Name = O->GetStringField(TEXT("name"));
			D.Category = FName(*O->GetStringField(TEXT("category")));
			D.Kind = FName(*O->GetStringField(TEXT("kind")));
			FString S;
			if (O->TryGetStringField(TEXT("shape"), S)) D.Shape = FName(*S);
			if (O->TryGetStringField(TEXT("material"), S)) D.Material = FName(*S);
			if (O->TryGetStringField(TEXT("station"), S)) D.Station = FName(*S);
			O->TryGetNumberField(TEXT("hp"), D.HP);
			O->TryGetBoolField(TEXT("lockable"), D.bLockable);
			D.Cost = ParseCost(O, TEXT("cost"));
			O->TryGetStringField(TEXT("mesh"), D.Mesh);
			O->TryGetNumberField(TEXT("meshYaw"), D.MeshYaw);
			const TArray<TSharedPtr<FJsonValue>>* Fit = nullptr;
			if (O->TryGetArrayField(TEXT("meshFit"), Fit) && Fit->Num() == 3)
			{
				D.MeshFit = FVector((*Fit)[0]->AsNumber(), (*Fit)[1]->AsNumber(), (*Fit)[2]->AsNumber());
			}
			const TSharedPtr<FJsonObject>* Comfort = nullptr;
			if (O->TryGetObjectField(TEXT("comfort"), Comfort))
			{
				FString Group;
				if ((*Comfort)->TryGetStringField(TEXT("group"), Group)) D.ComfortGroup = FName(*Group);
				double Value = 0.0;
				(*Comfort)->TryGetNumberField(TEXT("value"), Value);
				D.Comfort = FMath::RoundToInt(Value);
			}
			double Num = 0.0;
			if (O->TryGetNumberField(TEXT("hearth"), Num)) D.HearthLevel = static_cast<int32>(Num);
			if (O->TryGetStringField(TEXT("biome"), S)) D.Biome = FName(*S);
			if (O->TryGetStringField(TEXT("plot"), S)) D.Plot = FName(*S);
			O->TryGetBoolField(TEXT("glass"), D.bGlass);
			O->TryGetNumberField(TEXT("cold"), D.Cold);
			if (O->TryGetStringField(TEXT("fuel"), S)) D.Fuel = FName(*S);
			O->TryGetNumberField(TEXT("fuelMinutes"), D.FuelMinutes);
			if (O->TryGetStringField(TEXT("needs"), S)) D.NeedsCreature = FName(*S);
			if (O->TryGetStringField(TEXT("trophy"), S)) D.Trophy = FName(*S);
			if (O->TryGetStringField(TEXT("monument"), S)) D.Monument = FName(*S);
			O->TryGetStringField(TEXT("note"), D.Note);
			if (O->TryGetStringField(TEXT("liveWith"), S)) D.LiveWith = FName(*S);
			// Modelled furniture (WRBuildLookDecor) and its rules (build-building).
			if (O->TryGetStringField(TEXT("arch"), S)) D.Arch = FName(*S);
			if (O->TryGetStringField(TEXT("variant"), S)) D.Variant = FName(*S);
			if (O->TryGetStringField(TEXT("needsPlace"), S)) D.Needs = FName(*S);
			if (O->TryGetStringField(TEXT("blueprint"), S)) D.Blueprint = FName(*S);
			if (O->TryGetStringField(TEXT("tier"), S)) D.Tier = FName(*S);
			O->TryGetBoolField(TEXT("starter"), D.bStarter);
			// A monument to a great boss not in this build (its row waits in the data): left out until the boss ships.
			if (!D.Monument.IsNone() && !FWRCreatureRegistry::Get().Find(D.Monument)) continue;
			Pieces.Add(D);
		}
	}
	for (const TPair<FName, float>& U : UpkeepPerPiecePerHour) UpkeepItem.Add(U.Key, U.Key);   // wood and stone pay in themselves
	// Metal, the 12 biome sets, every tier's beams and posts, the sets' decor (Data/building_sets.json).
	FWRBuildSets::Expand(Pieces, Span, UpkeepPerPiecePerHour, UpkeepItem);
	UE_LOG(LogWildreach, Log, TEXT("Loaded %d buildable pieces"), Pieces.Num());
}

const FWRPieceDef* FWRBuildRegistry::Find(FName Id) const
{
	return Pieces.FindByPredicate([Id](const FWRPieceDef& D) { return D.Id == Id; });
}

// ---------------------------------------------------------------- rules

int32 FWRBuildRules::SpanFor(FName Material)
{
	return FWRBuildRegistry::Get().Span.FindRef(Material) > 0 ? FWRBuildRegistry::Get().Span.FindRef(Material) : 4;
}

FVector FWRBuildRules::SnapToGrid(FName Shape, const FVector& Hit, float BaseZ, float Grid, float& InOutYaw)
{
	const float Cx = FMath::RoundToFloat(Hit.X / Grid) * Grid;
	const float Cy = FMath::RoundToFloat(Hit.Y / Grid) * Grid;
	const int32 Quarter = ((FMath::RoundToInt(InOutYaw / 90.f) % 4) + 4) % 4;
	if (SlotOf(Shape) == TEXT("edge"))
	{
		// Nearest cell edge: walls run along it. A gable also keeps which end is high (R turns it round).
		const float Flip = Shape == TEXT("gable") && Quarter >= 2 ? 180.f : 0.f;
		const float Dx = Hit.X - Cx, Dy = Hit.Y - Cy;
		if (FMath::Abs(Dx) > FMath::Abs(Dy))
		{
			InOutYaw = 90.f + Flip;
			return FVector(Cx + FMath::Sign(Dx) * Grid * 0.5f, Cy, BaseZ);
		}
		InOutYaw = Flip;
		return FVector(Cx, Cy + FMath::Sign(Dy == 0.f ? 1.f : Dy) * Grid * 0.5f, BaseZ);
	}
	if (Shape == TEXT("pillar"))
	{
		InOutYaw = 0.f;
		return FVector(FMath::RoundToFloat((Hit.X - Grid * 0.5f) / Grid) * Grid + Grid * 0.5f,
			FMath::RoundToFloat((Hit.Y - Grid * 0.5f) / Grid) * Grid + Grid * 0.5f, BaseZ);
	}
	// Stairs and roofs keep which way they rise; everything else in a cell sits square.
	InOutYaw = Shape == TEXT("stairs") || Shape == TEXT("roof") ? Quarter * 90.f : 0.f;
	return FVector(Cx, Cy, BaseZ);
}

FVector FWRBuildRules::SnapInFrame(FName Shape, const FVector& Hit, float BaseZ, float Grid, float LineStep, const FVector& Origin, float FrameYaw, float& InOutYaw)
{
	const FRotator Frame(0.f, FrameYaw, 0.f);
	const FVector Local = Frame.UnrotateVector(FVector(Hit.X - Origin.X, Hit.Y - Origin.Y, 0.f));
	float Yaw = InOutYaw - FrameYaw;
	FVector Snapped;
	const FName Slot = SlotOf(Shape);
	if (LineStep > 1.f && LineStep < Grid && (Slot == TEXT("edge") || Slot == TEXT("corner")))
	{
		// The lines run through the cell edges, LineStep apart.
		const float Edge = Grid * 0.5f;
		const auto Line = [Edge, LineStep](float V) { return FMath::RoundToFloat((V - Edge) / LineStep) * LineStep + Edge; };
		const float LX = Line(Local.X), LY = Line(Local.Y);
		if (Slot == TEXT("corner"))
		{
			Yaw = 0.f;
			Snapped = FVector(LX, LY, 0.f);
		}
		else
		{
			// Along the nearest line, in the cell it's aimed at. A gable keeps which end is high.
			const int32 Quarter = ((FMath::RoundToInt(Yaw / 90.f) % 4) + 4) % 4;
			const float Flip = Shape == TEXT("gable") && Quarter >= 2 ? 180.f : 0.f;
			if (FMath::Abs(Local.X - LX) < FMath::Abs(Local.Y - LY))
			{
				Yaw = 90.f + Flip;
				Snapped = FVector(LX, FMath::RoundToFloat(Local.Y / Grid) * Grid, 0.f);
			}
			else
			{
				Yaw = Flip;
				Snapped = FVector(FMath::RoundToFloat(Local.X / Grid) * Grid, LY, 0.f);
			}
		}
	}
	else
	{
		Snapped = SnapToGrid(Shape, Local, 0.f, Grid, Yaw);
	}
	const FVector World = Origin + Frame.RotateVector(FVector(Snapped.X, Snapped.Y, 0.f));
	InOutYaw = Yaw + FrameYaw;
	return FVector(World.X, World.Y, BaseZ);
}

bool FWRBuildRules::IsSnappedIn(FName Shape, const FVector& Location, float Yaw, float Grid, float LineStep, const FVector& Origin, float FrameYaw)
{
	const float Turn = FMath::Abs(FRotator::NormalizeAxis(Yaw - FrameYaw));
	const int32 Quarters = FMath::RoundToInt(Turn / 90.f);
	if (FMath::Abs(Turn - Quarters * 90.f) > 1.f)
	{
		return false;
	}
	const FVector Local = FRotator(0.f, FrameYaw, 0.f).UnrotateVector(FVector(Location.X - Origin.X, Location.Y - Origin.Y, 0.f));
	const auto On = [](float V, float Step, float Start)
	{
		const float K = (V - Start) / Step;
		return FMath::Abs(K - FMath::RoundToFloat(K)) * Step < 2.f;
	};
	const float Edge = Grid * 0.5f;
	const FName Slot = SlotOf(Shape);
	if (Slot == TEXT("edge"))
	{
		return Quarters % 2 == 1 ? On(Local.X, LineStep, Edge) && On(Local.Y, Grid, 0.f) : On(Local.Y, LineStep, Edge) && On(Local.X, Grid, 0.f);
	}
	if (Slot == TEXT("corner"))
	{
		return On(Local.X, LineStep, Edge) && On(Local.Y, LineStep, Edge);
	}
	return On(Local.X, Grid, 0.f) && On(Local.Y, Grid, 0.f);
}

FName FWRBuildRules::SlotOf(FName Shape)
{
	static const FName Edges[] = { TEXT("wall"), TEXT("halfwall"), TEXT("door"), TEXT("doorway"), TEXT("window"), TEXT("palisade"), TEXT("gate"), TEXT("gable"), TEXT("upperwall") };
	for (const FName& E : Edges)
	{
		if (Shape == E) return TEXT("edge");
	}
	if (Shape == TEXT("pillar")) return TEXT("corner");
	if (Shape == TEXT("stairs")) return TEXT("stairs");
	return Shape.IsNone() ? NAME_None : FName(TEXT("cell"));
}

bool FWRBuildRules::IsBearing(FName Shape)
{
	return SlotOf(Shape) == TEXT("edge") || SlotOf(Shape) == TEXT("corner") || Shape == TEXT("foundation") || Shape == TEXT("tower");
}

int32 FWRBuildRules::SupportCost(const FVector& From, FName FromShape, const FVector& To, float Grid)
{
	const FVector D = To - From;
	if (D.Size2D() > Grid * 1.05f || FMath::Abs(D.Z) > Storey + 20.f)
	{
		return INDEX_NONE;
	}
	// Stacked straight on a wall / pillar (a storey up) costs nothing; beside something, one step of the material's span.
	return IsBearing(FromShape) && D.Size2D() < 30.f && D.Z > 0.f ? 0 : 1;
}

int32 FWRBuildRules::LevelFor(FName Shape, float PointZ, float Top)
{
	// A floor's surface is 20 above its storey's base, so aiming at it (or anywhere up a wall) picks that storey.
	const int32 Into = FMath::Max(0, FMath::FloorToInt((PointZ - Top + 5.f) / Storey));
	return Shape == TEXT("floor") || Shape == TEXT("roof") || Shape == TEXT("gable") || Shape == TEXT("upperwall") ? Into + 1 : Into;
}

TMap<FName, float> FWRBuildRules::UpkeepPerHour(const TMap<FName, int32>& PiecesByMaterial)
{
	TMap<FName, float> Out;
	for (const TPair<FName, int32>& P : PiecesByMaterial)
	{
		const FWRBuildRegistry& Reg = FWRBuildRegistry::Get();
		const float Rate = Reg.UpkeepPerPiecePerHour.FindRef(P.Key);
		if (Rate > 0.f) Out.FindOrAdd(Reg.UpkeepItemFor(P.Key)) += P.Value * Rate;
	}
	return Out;
}

bool FWRBuildRules::PayUpkeepMinute(TArray<FWRItemStack>& Storage, TMap<FName, float>& Owed, const TMap<FName, float>& PerHour)
{
	bool bPaid = true;
	for (const TPair<FName, float>& Cost : PerHour)
	{
		if (Cost.Value <= 0.f) continue;
		float& Due = Owed.FindOrAdd(Cost.Key);
		Due += Cost.Value / 60.f;
		const int32 Need = FMath::FloorToInt(Due + KINDA_SMALL_NUMBER);
		if (Need > 0)
		{
			if (FWRInventoryRules::CountOf(Storage, Cost.Key) >= Need) FWRInventoryRules::Remove(Storage, Cost.Key, Need);
			else bPaid = false;
			Due -= Need;
		}
		// Nothing left of a material the claim needs: unpaid from now, not only on the minutes a whole item falls due.
		if (FWRInventoryRules::CountOf(Storage, Cost.Key) <= 0) bPaid = false;
	}
	return bPaid;
}

static bool CanPlayersShare(const FString& Owner, const FString& Player)
{
	return FWRSocialRules::CanShare(Owner, Player);
}

// ---------------------------------------------------------------- piece

AWRBuildPiece::AWRBuildPiece()
{
	bReplicates = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Main = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Main"));
	Main->SetupAttachment(RootComponent);
	Leaf = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Leaf"));
	Leaf->SetupAttachment(RootComponent);
	// Doors tick only while their leaf swings (OnRep_Door turns it on, the swing's end off).
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetVisibility(false);
	Light->SetIntensity(6000.f);
	Light->SetAttenuationRadius(1200.f);
	Light->SetLightColor(FLinearColor(1.f, 0.6f, 0.3f));
}

void AWRBuildPiece::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWRBuildPiece, PieceId);
	DOREPLIFETIME(AWRBuildPiece, OwnerName);
	DOREPLIFETIME(AWRBuildPiece, Health);
	DOREPLIFETIME(AWRBuildPiece, MaxHealth);
	DOREPLIFETIME(AWRBuildPiece, bOpen);
	DOREPLIFETIME(AWRBuildPiece, DoorSide);
	DOREPLIFETIME(AWRBuildPiece, bLocked);
	DOREPLIFETIME(AWRBuildPiece, CropReadyAt);
	DOREPLIFETIME(AWRBuildPiece, bPlanted);
	DOREPLIFETIME(AWRBuildPiece, Storage);
	DOREPLIFETIME(AWRBuildPiece, CropId);
	DOREPLIFETIME(AWRBuildPiece, Growth8);
	DOREPLIFETIME(AWRBuildPiece, FarmFlags);
	DOREPLIFETIME(AWRBuildPiece, FarmStop);
	DOREPLIFETIME(AWRBuildPiece, Feed);
	DOREPLIFETIME(AWRBuildPiece, Support);
	DOREPLIFETIME(AWRBuildPiece, CustomName);
	DOREPLIFETIME(AWRBuildPiece, Emblem);
	DOREPLIFETIME(AWRBuildPiece, UnlockedFor);
	DOREPLIFETIME(AWRBuildPiece, Roster);
	DOREPLIFETIME(AWRBuildPiece, CallingOut);
	DOREPLIFETIME(AWRBuildPiece, CallingOutAt);
	DOREPLIFETIME(AWRBuildPiece, Machine);
	DOREPLIFETIME(AWRBuildPiece, Turret);
	DOREPLIFETIME(AWRBuildPiece, Belt);
}

void AWRBuildPiece::InitPiece(FName InPieceId, const FString& InOwner)
{
	PieceId = InPieceId;
	OwnerName = InOwner;
	if (const FWRPieceDef* Def = GetDef())
	{
		MaxHealth = Health = Def->HP;
		if (Def->Kind == TEXT("chest"))
		{
			Storage.SetNum(20);
		}
		// Farm producers keep what they make on them until it's collected (a pen's shelf, a hive's combs, a trap's catch).
		if (Def->Kind == TEXT("pen") || Def->Kind == TEXT("hive") || Def->Kind == TEXT("trap") || Def->Kind == TEXT("saltpan"))
		{
			Storage.SetNum(FMath::RoundToInt(WRTune(*FString::Printf(TEXT("farm.%s.slots"), *Def->Kind.ToString()), 10.f)));
		}
		// Claim totems and Hearths reach every player wherever they are (a few actors a base), so your base stays on
		// your map from across the island; the map shows other people's claims only near them, as before.
		if (Def->Kind == TEXT("totem") || Def->Kind == TEXT("hearth"))
		{
			bAlwaysRelevant = true;
		}
		// Machines: their hoppers and trays (input slots, then output slots), switched on.
		if (const FWRMachineDef* M = FWRMachineDefs::Get().Find(Def->Id); M && Def->Kind == TEXT("machine"))
		{
			const int32 Slots = M->Role == TEXT("riftchest") ? FMath::RoundToInt(FWRMachineDefs::Get().Rule(TEXT("rift.slots"), 60.f)) : M->In + M->Out;
			Storage.SetNum(Slots);
			Mach.bOn = true;
			Machine.Flags = WRMachineFlag::On;
		}
	}
}

void AWRBuildPiece::BeginPlay()
{
	Super::BeginPlay();
	// A banner wears its owner's chosen boss sigil from the day it's raised (cooks/build-endgame.md 2.8).
	if (HasAuthority() && !bGhost && Emblem.IsNone() && PieceId == TEXT("banner")) Emblem = WREndgameLook::SigilOf(GetWorld(), OwnerName);
	// A monument's plaque line (its owners' best kill from the boards) is the server's, dedicated or not: set it here,
	// not only in the look the server's own screen draws.
	if (HasAuthority() && !bGhost && GetDef() && !GetDef()->Monument.IsNone()) WREndgameLook::SetPlaqueLine(this);
	ApplyLook();
	if (HasAuthority() && !bGhost)
	{
		SpawnChild();
		AWRGameMode::WorldChanged(GetWorld());
	}
	// Farm pieces and chests (food keeps at their pace) run on the farm's clock.
	const FWRPieceDef* FarmDef = GetDef();
	if (!bGhost && HasAuthority() && FarmDef && (FarmDef->IsFarm() || FarmDef->Kind == TEXT("chest")))
	{
		if (UWRFarmSubsystem* Farm = UWRFarmSubsystem::Get(this)) Farm->Register(this);
	}
	// Machines, and the stations and chests they feed (WRMachine runs them).
	if (!bGhost && HasAuthority() && FarmDef && (FarmDef->Kind == TEXT("machine") || FarmDef->Kind == TEXT("station") || FarmDef->Kind == TEXT("chest")))
	{
		if (UWRMachineSubsystem* Machines = UWRMachineSubsystem::Get(this)) Machines->Register(this);
	}
	OnRep_Farm();
}

void AWRBuildPiece::OnRep_Farm()
{
	if (!bGhost && GetNetMode() != NM_DedicatedServer && HasActorBegunPlay())
	{
		FWRFarmLook::Refresh(this);
		FWRTameLook::RefreshPiece(this);   // an incubator's egg and warmth (WRTameLook.cpp)
	}
}

void AWRBuildPiece::EndPlay(const EEndPlayReason::Type Reason)
{
	// Demolished, smashed or collapsed: debris of its material and dust for everyone (not when the world closes).
	const UWorld* World = GetWorld();
	const FWRPieceDef* Def = GetDef();
	if (Reason == EEndPlayReason::Destroyed && HasAuthority() && !bGhost && Def && World && !World->bIsTearingDown)
	{
		AWRGameMode::WorldChanged(World);
		FVector Origin, Extent;
		GetActorBounds(false, Origin, Extent);
		if (Extent.IsNearlyZero()) { Origin = GetActorLocation(); Extent = FVector(60.f); }
		const FName Effect = Def->Material == TEXT("wood") ? TEXT("build.break.wood") : Def->Material == TEXT("stone") ? TEXT("build.break.stone") : TEXT("build.break");
		WRFx::Broadcast(this, Effect, Origin, GetActorRotation(), FMath::Clamp(Extent.Size() / 150.f, 0.4f, 3.f), TEXT("build.demolish"));
		// A rift chest's slots are shared with its clan's other rift chests: they stay there, nothing spills.
		if (Def->Id == TEXT("rift_chest"))
		{
			if (const UWRMachineSubsystem* Machines = UWRMachineSubsystem::Get(this); Machines && Machines->HasOtherRift(this)) Storage.Reset();
		}
		// A chest broken open (by raiders, or upkeep running out) leaves what it held in a bag where it stood.
		if (const AWRLootBag* Bag = AWRLootBag::Spill(GetWorld(), GetActorLocation() + FVector(0.f, 0.f, 25.f), OwnerName, Storage, AWRLootBag::KindSpill))
		{
			UE_LOG(LogWildreach, Log, TEXT("BUILD %s (%s) spilled %d stacks"), *GetName(), *PieceId.ToString(), Bag->Items.Num());
		}
		if (WRBeds::IsBed(this))
		{
			WRBeds::OnGone(this);
		}
		// A stable torn down lets its tames out at its gate: nobody loses tames to a raid (cooks/cookpass-taming.md 3.9).
		FWRTaming::StableDestroyed(this);
	}
	if (UWRFarmSubsystem* Farm = HasAuthority() ? UWRFarmSubsystem::Get(this) : nullptr)
	{
		Farm->Unregister(this);
	}
	if (UWRMachineSubsystem* Machines = HasAuthority() ? UWRMachineSubsystem::Get(this) : nullptr)
	{
		Machines->Unregister(this);
	}
	if (AActor* Child = ChildActor.Get())
	{
		Child->Destroy();
	}
	Super::EndPlay(Reason);
}

void AWRBuildPiece::OnRep_Piece()
{
	ApplyLook();
	OnRep_Farm();
}

void AWRBuildPiece::OnRep_Door()
{
	// The leaf turns about its hinge (the opening's -X jamb) to door.openDeg on its DoorSide, over door.swingSeconds:
	// pushed open it slows into its stop and settles back off it; pushed shut it speeds into the frame and the latch
	// drops (cooks/cookpass-multiplayer.md 3.1). Every machine turns it (the server too: the leaf collides at rest).
	const float Target = bOpen ? float(DoorSide >= 0 ? 1 : -1) * WRTune(TEXT("door.openDeg"), 90.f) : 0.f;
	const bool bFirstSight = !bDoorPosed || bGhost || !HasActorBegunPlay() || !GetWorld() || GetWorld()->GetTimeSeconds() - CreationTime < 1.0;
	if (bFirstSight)
	{
		// Drawn where it is: a door that comes into view already open doesn't swing for a newcomer.
		DoorFrom = DoorTo = Target;
		DoorT = 1.f;
		bDoorShutting = false;
		bDoorLatched = true;
		PoseLeaf(Target);
		bDoorPosed = true;
		Leaf->SetCollisionEnabled(bGhost ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
		SetActorTickEnabled(false);
		return;
	}
	if (FMath::IsNearlyEqual(Target, DoorTo) && (DoorT < 1.f || FMath::IsNearlyEqual(DoorAngle, Target)))
	{
		return;   // (bOpen and DoorSide arrive together: one swing)
	}
	const FWRPieceDef* Def = GetDef();
	const float Full = Def && Def->Shape == TEXT("gate") ? WRTune(TEXT("door.gateSwingSeconds"), 1.6f) : WRTune(TEXT("door.swingSeconds"), 0.9f);
	// Turned back mid-swing: from where it is, in the share of the time the way back takes.
	DoorFrom = DoorAngle;
	DoorTo = Target;
	DoorT = 0.f;
	DoorDur = FMath::Max(0.05f, Full * FMath::Clamp(FMath::Abs(DoorTo - DoorFrom) / FMath::Max(1.f, WRTune(TEXT("door.openDeg"), 90.f)), 0.25f, 1.f));
	bDoorShutting = !bOpen;
	bDoorLatched = false;
	// It never shoves a body: no collision while it moves.
	Leaf->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (bOpen)
	{
		WRSound::PlayAt(this, TEXT("door.open"), Leaf->GetComponentLocation());
	}
	SetActorTickEnabled(true);
}

void AWRBuildPiece::PoseLeaf(float Degrees)
{
	DoorAngle = Degrees;
	const FVector Size = Leaf->GetRelativeScale3D() * 100.f;
	const float Half = Size.X * 0.5f;
	const float Rad = FMath::DegreesToRadians(Degrees);
	// The leaf's centre swings round the hinge line at -Half on X.
	Leaf->SetRelativeLocationAndRotation(FVector(-Half + FMath::Cos(Rad) * Half, FMath::Sin(Rad) * Half, Size.Z * 0.5f), FRotator(0.f, Degrees, 0.f));
}

void AWRBuildPiece::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Leaf || Leaf->GetRelativeScale3D().X <= 0.f)
	{
		SetActorTickEnabled(false);
		return;
	}
	const float OpenDeg = WRTune(TEXT("door.openDeg"), 90.f);
	if (!bDoorShutting)
	{
		// Open: a push that slows (ease-out) a little past the stop, then settles back onto it over the last quarter.
		DoorT = FMath::Min(1.f, DoorT + DeltaSeconds / DoorDur);
		const float Sign = DoorTo >= DoorFrom ? 1.f : -1.f;
		const float Over = FMath::IsNearlyZero(DoorTo) ? 0.f : WRTune(TEXT("door.openBounceDeg"), 3.f) * Sign;
		const float Peak = DoorTo + Over;
		const float Split = 0.75f;
		float A;
		if (DoorT < Split)
		{
			const float U = DoorT / Split;
			A = FMath::Lerp(DoorFrom, Peak, 1.f - FMath::Pow(1.f - U, 3.f));
		}
		else
		{
			const float U = (DoorT - Split) / (1.f - Split);
			A = FMath::Lerp(Peak, DoorTo, FMath::SmoothStep(0.f, 1.f, U));
		}
		PoseLeaf(A);
		if (DoorT >= 1.f)
		{
			PoseLeaf(DoorTo);
			Leaf->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			SetActorTickEnabled(false);
		}
		return;
	}
	if (!bDoorLatched)
	{
		// Shut: it speeds into the frame (ease-in); the latch drops as it meets it.
		DoorT = FMath::Min(1.f, DoorT + DeltaSeconds / DoorDur);
		PoseLeaf(FMath::Lerp(DoorFrom, 0.f, DoorT * DoorT));
		if (DoorT >= 1.f)
		{
			bDoorLatched = true;
			DoorT = 0.f;
			Leaf->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			WRSound::PlayAt(this, TEXT("door.close"), Leaf->GetComponentLocation());
		}
		return;
	}
	// The rebound off the frame, dying away (back the way it came, never through the frame).
	const float Len = FMath::Max(0.01f, WRTune(TEXT("door.latchBounceSeconds"), 0.12f));
	DoorT = FMath::Min(1.f, DoorT + DeltaSeconds / Len);
	const float Sign = DoorFrom >= 0.f ? 1.f : -1.f;
	PoseLeaf(Sign * WRTune(TEXT("door.latchBounceDeg"), 1.5f) * FMath::Sin(PI * DoorT) * (1.f - DoorT) * FMath::Min(1.f, FMath::Abs(DoorFrom) / FMath::Max(1.f, OpenDeg)));
	if (DoorT >= 1.f)
	{
		PoseLeaf(0.f);
		SetActorTickEnabled(false);
	}
}

const APawn* AWRBuildPiece::DoorSweepBlocker(int32 Side, const AActor* Ignore) const
{
	UWorld* World = GetWorld();
	if (!World || !Leaf)
	{
		return nullptr;
	}
	const FVector Size = Leaf->GetRelativeScale3D() * 100.f;
	const float W = Size.X;
	const FTransform Frame = GetActorTransform();
	for (TActorIterator<APawn> It(World); It; ++It)
	{
		const APawn* P = *It;
		if (!P || P == Ignore || P->IsActorBeingDestroyed() || FVector::DistSquared(P->GetActorLocation(), GetActorLocation()) > FMath::Square(W + 400.f))
		{
			continue;
		}
		float R = 0.f, HalfH = 0.f;
		P->GetSimpleCollisionCylinder(R, HalfH);
		const FVector L = Frame.InverseTransformPosition(P->GetActorLocation());
		if (L.Z + HalfH < -20.f || L.Z - HalfH > Size.Z + 20.f)
		{
			continue;   // above or below the leaf
		}
		// In the hinge's own space: X along the shut leaf from the hinge, Y out to a side.
		const FVector2D Q(L.X + W * 0.5f, L.Y);
		const float Slack = R * 0.8f;
		if (Side == 0)
		{
			if (FMath::Abs(Q.Y) < R + Size.Y && Q.X > -Slack && Q.X < W + Slack) return P;
			continue;
		}
		if (Q.Y * float(Side) > -Slack && Q.X > -Slack && Q.Size() < W + Slack)
		{
			return P;
		}
	}
	return nullptr;
}

bool AWRBuildPiece::SwingFor(const APawn* By, bool bNewOpen, FString& OutWhy)
{
	if (bNewOpen == bOpen)
	{
		return true;
	}
	if (bNewOpen)
	{
		// Away from whoever opens it; the other way if a body stands there; not at all if both are taken.
		int8 Side = 1;
		if (By)
		{
			Side = GetActorTransform().InverseTransformPosition(By->GetActorLocation()).Y >= 0.f ? -1 : 1;
		}
		if (DoorSweepBlocker(Side, By))
		{
			if (DoorSweepBlocker(-Side, By))
			{
				OutWhy = TEXT("Someone's in the way");
				return false;
			}
			Side = int8(-Side);
		}
		DoorSide = Side;
	}
	else
	{
		const APawn* In = DoorSweepBlocker(DoorSide, nullptr);
		if (!In) In = DoorSweepBlocker(0, nullptr);
		if (In)
		{
			OutWhy = In == By ? TEXT("Step back: you're in the door's way") : TEXT("Someone's in the doorway");
			return false;
		}
	}
	bOpen = bNewOpen;
	OnRep_Door();
	WRNet::Wake(this);   // a dozing door swings for everyone now, not at the watcher's next look (cooks/build-wild-100players.md 3.3)
	return true;
}

void AWRBuildPiece::SetOpen(bool bNewOpen)
{
	if (bNewOpen == bOpen)
	{
		return;
	}
	if (bNewOpen)
	{
		DoorSide = DoorSweepBlocker(1, nullptr) && !DoorSweepBlocker(-1, nullptr) ? -1 : 1;
	}
	bOpen = bNewOpen;
	OnRep_Door();
	WRNet::Wake(this);   // a dozing door swings for everyone now, not at the watcher's next look (cooks/build-wild-100players.md 3.3)
}

void AWRBuildPiece::SpawnChild()
{
	const FWRPieceDef* Def = GetDef();
	if (!Def || ChildActor.IsValid())
	{
		return;
	}
	UClass* Class = Def->Kind == TEXT("station") ? AWRStation::StaticClass()
		: Def->Kind == TEXT("hearth") ? AWRHearth::StaticClass()
		: Def->Kind == TEXT("totem") ? AWRClaimTotem::StaticClass()
		: Def->Kind == TEXT("mirror") ? AWRSunMirror::StaticClass() : nullptr;
	if (!Class)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	// (a Sun mirror stands its dish's yoke on the piece's drum, 90 cm: the Pound's mirrors stand on theirs)
	const float Lift = Def->Kind == TEXT("mirror") ? FWRBuildLook::MirrorDrum : FWRBuildLook::ChildLift;
	AActor* Child = GetWorld()->SpawnActor<AActor>(Class, GetActorLocation() + FVector(0.f, 0.f, Lift), GetActorRotation(), Params);
	if (AWRSunMirror* Mirror = Cast<AWRSunMirror>(Child))
	{
		Mirror->Aim = GetActorRotation();   // its dish faces the way the piece was set, till someone takes it
	}
	if (AWRStation* Station = Cast<AWRStation>(Child))
	{
		Station->StationType = Def->Station;
	}
	if (AWRClaimTotem* Totem = Cast<AWRClaimTotem>(Child))
	{
		Totem->OwnerName = OwnerName;
		Totem->Radius = FWRBuildRegistry::Get().ClaimRadius;
	}
	ChildActor = Child;
}

/**
 * Loaded once and rooted. A static raw pointer isn't a GC reference: once no piece is near (they leave a client's
 * relevancy as you walk away from your base) the asset was collected, and the next piece to arrive read freed memory.
 */
template <typename T>
static T* LoadRooted(const TCHAR* Path)
{
	T* Obj = LoadObject<T>(nullptr, Path);
	if (Obj) Obj->AddToRoot();
	return Obj;
}

static UStaticMesh* CubeMesh()
{
	static UStaticMesh* Mesh = LoadRooted<UStaticMesh>(TEXT("/Engine/BasicShapes/Cube.Cube"));
	return Mesh;
}

static UMaterialInterface* ShapeMat()
{
	static UMaterialInterface* Mat = LoadRooted<UMaterialInterface>(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	return Mat;
}

/** Planks for wood (and most furniture), blocks for stone and the brazier; null = keep the flat tint (crops, cloth). */
static UMaterialInterface* SurfaceFor(const FWRPieceDef& Def)
{
	if (Def.Kind == TEXT("crop") || Def.Id == TEXT("rug") || Def.Id == TEXT("banner"))
	{
		return nullptr;
	}
	static UMaterialInterface* Wood = FWRBuildLook::Material(EWRLookMat::Wood);
	static UMaterialInterface* Stone = FWRBuildLook::Material(EWRLookMat::Stone);
	return Def.Material == TEXT("stone") || Def.Id == TEXT("brazier") ? Stone : Wood;
}

void AWRBuildPiece::ApplyLook()
{
	const FWRPieceDef* Def = GetDef();
	if (!Def || bLookApplied)
	{
		return;
	}
	bLookApplied = true;

	// Parts: (size cm, centre offset cm) of cube blocks; a door/gate also gets a hinged leaf. Edge pieces run on past the
	// cell edge by half their thickness at each end, so two walls meeting at a corner close it.
	struct FPart { FVector Size; FVector Offset; FRotator Rot = FRotator::ZeroRotator; bool bCollide = true; bool bVisible = true; };
	TArray<FPart> Parts;
	FVector LeafSize = FVector::ZeroVector;
	const FName S = Def->Shape;
	const FName K = Def->Kind;
	const float Len = S == TEXT("palisade") || S == TEXT("gate") ? 440.f : 420.f;
	// Machines collide as they're modelled (WRMachineLook's boxes): what you bump into is what you see.
	if (FWRMachineLook::Handles(*Def))
	{
		const float Hub = (Def->Id == TEXT("water_wheel") || Def->Id == TEXT("tide_mill")) && !bGhost ? FWRMachines::HubZ(this, *Def, GetActorTransform()) : 150.f;
		for (const TPair<FVector, FVector>& B : FWRMachineLook::CollisionBoxes(*Def, Hub)) Parts.Add({ B.Key, B.Value });
	}
	// Freeform beams, posts and braces: one timber / steel / stone member along +X from where it was placed.
	else if (Def->IsBeam())
	{
		const FBox Box = FWRBuildLook::BeamBox(*Def);
		Parts.Add({ Box.GetSize(), Box.GetCenter() });
	}
	// The lean-to (cookpass-building 3.3): its sloped bough roof and two uprights, so you crawl in under it.
	else if (Def->Arch == TEXT("lean_to"))
	{
		const float Slope = FMath::RadiansToDegrees(FMath::Atan2(165.f, 200.f));
		const float SlabLen = FMath::Sqrt(165.f * 165.f + 200.f * 200.f);
		const FVector N(-FMath::Sin(FMath::DegreesToRadians(Slope)), 0.f, FMath::Cos(FMath::DegreesToRadians(Slope)));
		Parts.Add({ FVector(SlabLen, 270.f, 12.f), FVector(-40.f, 0.f, 82.5f) + N * 10.f, FRotator(Slope, 0.f, 0.f) });
		for (const float Y : { -120.f, 120.f }) Parts.Add({ FVector(12.f, 12.f, 165.f), FVector(60.f, Y, 82.5f) });
	}
	// Modelled furniture (the comfort decor, the biome sets'): it collides as its model's boxes.
	else if (!Def->Arch.IsNone())
	{
		for (const TPair<FVector, FVector>& B : FWRBuildLook::DecorCollision(*Def)) Parts.Add({ B.Key, B.Value });
	}
	// A deep slab: the top is the floor (100 above the piece), the rest sinks into the ground so slopes don't show a gap.
	else if (S == TEXT("foundation")) Parts.Add({ FVector(400, 400, 250), FVector(0, 0, -25) });
	else if (S == TEXT("wall")) Parts.Add({ FVector(Len, 20, 300), FVector(0, 0, 150) });
	else if (S == TEXT("halfwall")) Parts.Add({ FVector(Len, 20, 150), FVector(0, 0, 75) });
	else if (S == TEXT("upperwall")) Parts.Add({ FVector(Len, 20, 210), FVector(0, 0, 105) });  // up into the roof slab, no gap
	else if (S == TEXT("floor")) Parts.Add({ FVector(400, 400, 20), FVector(0, 0, 10) });
	else if (S == TEXT("roof"))
	{
		// Rises 200 across the cell toward +X (yaw turns it), resting on the walls at the low edge with 40 of eaves past
		// it, and runs a little past the high edge so two roofs meeting at a ridge close it. Gables close the open sides.
		const float Slope = FMath::Atan2(200.f, 400.f);
		const float MidX = -15.f;  // the slab runs -240 .. 210 along X
		const float UnderZ = 0.5f * (MidX + 200.f);
		Parts.Add({ FVector(450.f / FMath::Cos(Slope), Len, 15), FVector(MidX - 7.5f * FMath::Sin(Slope), 0, UnderZ + 7.5f * FMath::Cos(Slope)),
			FRotator(FMath::RadiansToDegrees(Slope), 0, 0) });
	}
	else if (S == TEXT("pillar")) Parts.Add({ FVector(40, 40, 300), FVector(0, 0, 150) });
	else if (S == TEXT("stairs"))
	{
		// Eight treads rising a storey across the cell toward +X (yaw turns it) between two stringers. You walk on a
		// hidden ramp through the treads' middles that ends level with the floor above.
		const float Pitch = FMath::RadiansToDegrees(FMath::Atan2(300.f, 400.f));
		Parts.Add({ FVector(500, 200, 10), FVector(3, 0, 164.75f), FRotator(Pitch, 0, 0), true, false });
		for (int32 k = 1; k <= 8; ++k)
		{
			Parts.Add({ FVector(52, 200, 10), FVector(-225 + 50 * k, 0, 37.5f * k - 5), FRotator::ZeroRotator, false });
		}
		Parts.Add({ FVector(500, 8, 30), FVector(0, -104, 135), FRotator(Pitch, 0, 0), false });
		Parts.Add({ FVector(500, 8, 30), FVector(0, 104, 135), FRotator(Pitch, 0, 0), false });
	}
	else if (S == TEXT("window"))
	{
		Parts.Add({ FVector(Len, 20, 100), FVector(0, 0, 50) });
		Parts.Add({ FVector(Len, 20, 80), FVector(0, 0, 260) });
		Parts.Add({ FVector(130, 20, 120), FVector(-145, 0, 160) });
		Parts.Add({ FVector(130, 20, 120), FVector(145, 0, 160) });
	}
	else if (S == TEXT("door") || S == TEXT("gate") || S == TEXT("doorway"))
	{
		// A doorway is the frame without the leaf (between rooms).
		const float Opening = S == TEXT("gate") ? 300.f : 140.f;
		const float Side = (Len - Opening) * 0.5f;
		const float Height = S == TEXT("gate") ? 400.f : 300.f;
		Parts.Add({ FVector(Side, 20, Height), FVector(-Len * 0.5f + Side * 0.5f, 0, Height * 0.5f) });
		Parts.Add({ FVector(Side, 20, Height), FVector(Len * 0.5f - Side * 0.5f, 0, Height * 0.5f) });
		Parts.Add({ FVector(Opening, 20, Height - 240), FVector(0, 0, 240 + (Height - 240) * 0.5f) });
		if (S != TEXT("doorway"))
		{
			LeafSize = FVector(Opening, 10, 240);
		}
	}
	else if (S == TEXT("palisade")) Parts.Add({ FVector(Len, 40, 400), FVector(0, 0, 200) });
	else if (S == TEXT("tower"))
	{
		Parts.Add({ FVector(200, 200, 500), FVector(0, 0, 250) });
		Parts.Add({ FVector(400, 400, 20), FVector(0, 0, 510) });
	}
	// Farm and kitchen pieces collide as they're drawn (WRBuildLook FarmBlocks' measurements).
	else if (Def->Id == TEXT("campfire")) Parts.Add({ FVector(110, 110, 18), FVector(0, 0, 9) });
	else if (Def->Id == TEXT("cooking_pot")) { Parts.Add({ FVector(100, 100, 18), FVector(0, 0, 9) }); Parts.Add({ FVector(50, 50, 30), FVector(0, 0, 72) }); }
	else if (Def->Id == TEXT("oven")) { Parts.Add({ FVector(140, 124, 64), FVector(0, 0, 32) }); Parts.Add({ FVector(116, 116, 66), FVector(-5, 0, 97) }); Parts.Add({ FVector(30, 34, 90), FVector(-36, 0, 145) }); }
	else if (Def->Id == TEXT("smokehouse")) Parts.Add({ FVector(204, 204, 210), FVector(0, 0, 105) });
	else if (Def->Id == TEXT("salting_barrel")) Parts.Add({ FVector(72, 72, 100), FVector(0, 0, 50) });
	else if (Def->Id == TEXT("charcoal_kiln")) { Parts.Add({ FVector(232, 232, 30), FVector(0, 0, 15) }); Parts.Add({ FVector(200, 200, 120), FVector(0, 0, 90) }); Parts.Add({ FVector(60, 80, 56), FVector(-20, 172, 28) }); }
	else if (Def->Id == TEXT("drying_rack")) { Parts.Add({ FVector(14, 60, 170), FVector(-90, 0, 85) }); Parts.Add({ FVector(14, 60, 170), FVector(90, 0, 85) }); }
	else if (Def->Id == TEXT("compost_bin")) Parts.Add({ FVector(124, 104, 88), FVector(0, 0, 44) });
	else if (Def->Id == TEXT("ice_box")) Parts.Add({ FVector(124, 78, 73), FVector(0, 0, 36) });
	else if (Def->Id == TEXT("salt_pan")) Parts.Add({ FVector(300, 200, 10), FVector(0, 0, 5) });
	else if (Def->Id == TEXT("well")) { Parts.Add({ FVector(136, 136, 70), FVector(0, 0, 35) }); Parts.Add({ FVector(11, 11, 190), FVector(0, -72, 95) }); Parts.Add({ FVector(11, 11, 190), FVector(0, 72, 95) }); }
	else if (Def->Id == TEXT("irrigation_channel")) Parts.Add({ FVector(400, 74, 12), FVector(0, 0, 6) });
	else if (K == TEXT("crop") && Def->Plot == TEXT("ashpit")) { Parts.Add({ FVector(340, 340, 4), FVector(0, 0, 2) }); Parts.Add({ FVector(60, 300, 100), FVector(-180, 0, 50) }); }
	else if (K == TEXT("crop") && Def->Plot == TEXT("kelp")) Parts.Add({ FVector(440, 40, 30), FVector(0, 0, 15), FRotator::ZeroRotator, false });
	else if (K == TEXT("crop") && Def->Plot == TEXT("log")) Parts.Add({ FVector(380, 360, 36), FVector(0, 0, 18) });
	else if (K == TEXT("hive")) Parts.Add({ FVector(96, 90, 150), FVector(0, 0, 75) });
	else if (K == TEXT("trap")) Parts.Add({ FVector(90, 50, 55), FVector(-5, 0, 27) });
	else if (!Def->Trophy.IsNone()) Parts.Add({ FVector(146, 8, 64), FVector(0, -7, 150) });
	// A boss monument: its stepped plinth (the head on top is a look, WREndgameLook).
	else if (!Def->Monument.IsNone()) { Parts.Add({ FVector(150, 150, 30), FVector(0, 0, 15) }); Parts.Add({ FVector(110, 110, 110), FVector(0, 0, 85) }); Parts.Add({ FVector(80, 80, 80), FVector(0, 0, 180) }); }   // plinth, then the head on its collar
	else if (K == TEXT("chest")) Parts.Add({ FVector(100, 60, 60), FVector(0, 0, 30) });
	// Furniture and lights collide as what you see (WRBuildLook's measurements): a bed's frame and headboard, a
	// brazier's bowl on its legs, a table's top on four legs, a chair's seat, legs and back.
	else if (K == TEXT("bed") && Def->Id == TEXT("bedroll")) Parts.Add({ FVector(200, 80, 15), FVector(0, 0, 8) });
	else if (K == TEXT("bed"))
	{
		Parts.Add({ FVector(216, 96, 40), FVector(0, 0, 20) });
		Parts.Add({ FVector(6, 96, 78), FVector(-107, 0, 39) });
	}
	// The bone altar: its two stones and its slab (the bones and the soulstone on top are its look).
	else if (Def->Id == TEXT("bone_altar"))
	{
		for (const float LegX : { -70.f, 70.f }) Parts.Add({ FVector(60, 100, 70), FVector(LegX, 0, 35) });
		Parts.Add({ FVector(210, 124, 20), FVector(0, 0, 80) });
	}
	// The Sun mirror's drum collides; its dish (the child AWRSunMirror) turns freely overhead, so only the ghost shows
	// the room it swings through (3 m across, its middle 2.6 m over the drum).
	else if (Def->Id == TEXT("sun_mirror"))
	{
		Parts.Add({ FVector(122, 122, FWRBuildLook::MirrorDrum), FVector(0, 0, FWRBuildLook::MirrorDrum * 0.5f) });
		if (bGhost) Parts.Add({ FVector(60, 340, 320), FVector(0, 0, FWRBuildLook::MirrorDrum + 260.f) });
	}
	else if (Def->Id == TEXT("brazier"))
	{
		Parts.Add({ FVector(62, 62, 22), FVector(0, 0, 61) });
		for (const float X : { -20.f, 20.f }) for (const float Y : { -20.f, 20.f }) Parts.Add({ FVector(6, 6, 52), FVector(X, Y, 26) });
	}
	else if (K == TEXT("light")) Parts.Add({ FVector(12, 12, 152), FVector(0, 0, 76) });
	else if (K == TEXT("crop")) Parts.Add({ FVector(400, 400, 30), FVector(0, 0, 15) });
	else if (K == TEXT("pen"))
	{
		// The fence's line: posts 14 thick to 130, the rails on them (it stays a wall to animals between the rails).
		Parts.Add({ FVector(814, 14, 130), FVector(0, -400, 65) });
		Parts.Add({ FVector(814, 14, 130), FVector(0, 400, 65) });
		Parts.Add({ FVector(14, 786, 130), FVector(-400, 0, 65) });
		Parts.Add({ FVector(14, 786, 130), FVector(400, 0, 65) });
		Parts.Add({ FVector(170, 44, 72), FVector(-260, -150, 36) });   // the trough
		Parts.Add({ FVector(120, 76, 80), FVector(330, 260, 40) });     // the shelf
	}
	// Stations, the Hearth and the totem are child actors only the server spawns: the build-mode ghost previews their size.
	// The forge's anvil on its stump and the alchemy table's trestle stand with them (cooks/cookpass-crafting.md 3.2).
	else if (bGhost && Def->Id == TEXT("forge")) { Parts.Add({ FVector(116, 96, 126), FVector(0, 0, 63) }); Parts.Add({ FVector(64, 44, 76), FVector(0, 118, 38) }); }
	else if (bGhost && Def->Id == TEXT("alchemy_table")) Parts.Add({ FVector(108, 98, 120), FVector(0, 0, 60) });
	else if (bGhost && K == TEXT("station")) Parts.Add({ FVector(120, 80, 90), FVector(0, 0, 50) });
	else if (bGhost && K == TEXT("hearth")) Parts.Add({ FVector(150, 150, 120), FVector(0, 0, 50) });
	else if (bGhost && K == TEXT("totem")) Parts.Add({ FVector(40, 40, 250), FVector(0, 0, 50) });
	else if (Def->Id == TEXT("table"))
	{
		Parts.Add({ FVector(150, 90, 6), FVector(0, 0, 77) });
		for (const float X : { -66.f, 66.f }) for (const float Y : { -36.f, 36.f }) Parts.Add({ FVector(8, 8, 74), FVector(X, Y, 37) });
	}
	else if (Def->Id == TEXT("chair"))
	{
		Parts.Add({ FVector(46, 46, 4), FVector(0, 0, 46) });
		for (const float X : { -20.f, 20.f }) for (const float Y : { -20.f, 20.f }) Parts.Add({ FVector(5, 5, 44), FVector(X, Y, 22) });
		Parts.Add({ FVector(5, 45, 44), FVector(-20, 0, 70) });
	}
	else if (Def->Id == TEXT("rug")) Parts.Add({ FVector(212, 150, 2), FVector(0, 0, 1) });
	else if (Def->Id == TEXT("banner"))
	{
		// The pole, and the hanging cloth (it doesn't let you walk through it).
		Parts.Add({ FVector(9, 9, 262), FVector(0, 0, 131) });
		Parts.Add({ FVector(4, 76, 150), FVector(6, 0, 157) });
	}
	else if (Def->Id == TEXT("trophy_mount")) Parts.Add({ FVector(74, 8, 74), FVector(0, -7, 150) });

	FLinearColor Color = Def->Material == TEXT("stone") ? FLinearColor(0.45f, 0.45f, 0.47f) : FLinearColor(0.42f, 0.27f, 0.13f);
	if (const FWRTierDef* Tier = FWRBuildSets::Get().Tier(Def->Tier); Tier && Tier->Look.Style != TEXT("wood") && Tier->Look.Style != TEXT("stone"))
	{
		Color = Tier->Look.A;   // the ghost of a metal or biome piece in its own colour
	}
	if (K == TEXT("crop")) Color = FLinearColor(0.25f, 0.16f, 0.08f);
	if (Def->Id == TEXT("rug") || Def->Id == TEXT("banner")) Color = FLinearColor(0.5f, 0.1f, 0.1f);
	// Built pieces wear world-aligned planks or stone blocks (Tools/make_build_materials.py); ghosts stay a flat tint.
	UMaterialInterface* Surface = bGhost ? nullptr : SurfaceFor(*Def);
	const auto Paint = [this, Color, Surface](UMeshComponent* C)
	{
		if (Surface)
		{
			C->SetMaterial(0, Surface);
			return;
		}
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(ShapeMat(), this);
		M->SetVectorParameterValue(TEXT("Color"), Color);
		C->SetMaterial(0, M);
	};
	const auto Configure = [this, &Paint](UStaticMeshComponent* C, const FPart& P)
	{
		C->SetStaticMesh(CubeMesh());
		C->SetRelativeLocation(P.Offset);
		C->SetRelativeRotation(P.Rot);
		C->SetRelativeScale3D(P.Size / 100.f);
		C->SetCollisionProfileName(bGhost || !P.bCollide ? TEXT("NoCollision") : TEXT("BlockAll"));
		C->SetVisibility(P.bVisible);  // the stairs' walking ramp is collision only
		Paint(C);
	};

	if (Parts.Num() > 0)
	{
		Configure(Main, Parts[0]);
		for (int32 i = 1; i < Parts.Num(); ++i)
		{
			UStaticMeshComponent* Extra = NewObject<UStaticMeshComponent>(this);
			Extra->SetupAttachment(RootComponent);
			Extra->RegisterComponent();
			Configure(Extra, Parts[i]);
		}
	}
	else
	{
		Main->SetVisibility(false);
		Main->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (S == TEXT("gable"))
	{
		// A right-angled triangle on top of a wall, low at -X and 210 up at +X (yaw 180 flips it): under a roof that rises
		// the same way it closes the open side, poking a little into the roof slab so no light shows through.
		UProceduralMeshComponent* Tri = NewObject<UProceduralMeshComponent>(this);
		Tri->SetupAttachment(RootComponent);
		Tri->RegisterComponent();
		const float H = Len * 0.5f;
		const FVector A(-H, 0, 0), B(H, 0, 0), C(H, 0, H), T(0, 10, 0);
		TArray<FVector> Verts, Normals;
		TArray<int32> Tris;
		const auto Face = [&Verts, &Normals, &Tris](const TArray<FVector>& Pts, const FVector& Normal)
		{
			// Unreal draws a triangle's front where its (P1 - P0) x (P2 - P0) points away from the viewer.
			const int32 First = Verts.Num();
			for (const FVector& P : Pts) { Verts.Add(P); Normals.Add(Normal); }
			for (int32 i = 1; i + 1 < Pts.Num(); ++i)
			{
				const bool bFlip = FVector::DotProduct(FVector::CrossProduct(Pts[i] - Pts[0], Pts[i + 1] - Pts[0]), Normal) > 0.f;
				Tris.Append({ First, First + (bFlip ? i + 1 : i), First + (bFlip ? i : i + 1) });
			}
		};
		Face({ A + T, B + T, C + T }, FVector(0, 1, 0));
		Face({ A - T, B - T, C - T }, FVector(0, -1, 0));
		Face({ A - T, B - T, B + T, A + T }, FVector(0, 0, -1));
		Face({ B - T, C - T, C + T, B + T }, FVector(1, 0, 0));
		Face({ A - T, C - T, C + T, A + T }, FVector(-0.5f, 0, 1).GetSafeNormal());
		Tri->CreateMeshSection(0, Verts, Tris, Normals, TArray<FVector2D>(), TArray<FColor>(), TArray<FProcMeshTangent>(), !bGhost);
		Tri->SetCollisionProfileName(bGhost ? TEXT("NoCollision") : TEXT("BlockAll"));
		Paint(Tri);
	}

	if (!LeafSize.IsZero())
	{
		// The door leaf (swings open on its hinge, see OnRep_Door).
		Configure(Leaf, { LeafSize, FVector(0.f, 0.f, LeafSize.Z * 0.5f) });
		bDoorPosed = false;   // a new leaf (or the look applied again): drawn where it is, not swung
		OnRep_Door();
	}
	else
	{
		Leaf->SetVisibility(false);
		Leaf->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (K == TEXT("light"))
	{
		Light->SetVisibility(!bGhost);
		Light->SetRelativeLocation(!Def->Arch.IsNone() ? FWRBuildLook::DecorLightAt(*Def) : FVector(0.f, 0.f, Def->Id == TEXT("brazier") ? 100.f : 160.f));
		// A set's lamp shines in its land's colour (crystal violet, rift purple, gill green); fire stays firelight.
		const FWRTierDef* Tier = FWRBuildSets::Get().Tier(Def->Tier);
		const bool bFire = Def->Arch == TEXT("fireplace") || Def->Arch == TEXT("candle_rack") || Def->Arch == TEXT("cauldron") || Def->Arch == TEXT("chandelier")
			|| Def->Arch == TEXT("lantern_hang") || Def->Arch == TEXT("candles") || Def->Arch == TEXT("lantern");
		if (Tier && !bFire && Tier->Look.Glow.GetLuminance() > 0.01f) Light->SetLightColor(Tier->Look.Glow);
	}

	// Built pieces, where they're drawn, get their real shape. So does a ghost, all in its tint: you see what you're placing.
	if (GetNetMode() != NM_DedicatedServer)
	{
		ApplyDetail(*Def, LeafSize);
		if (bGhost)
		{
			UMaterialInstanceDynamic* Tint = UMaterialInstanceDynamic::Create(ShapeMat(), this);
			Tint->SetVectorParameterValue(TEXT("Color"), Color);
			TArray<UMeshComponent*> All;
			GetComponents(All);
			for (UMeshComponent* C : All)
			{
				for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot)
				{
					C->SetMaterial(Slot, Tint);
				}
			}
		}
	}
	else if (!bGhost && Def->Id == TEXT("updraft_lift"))
	{
		// A dedicated server draws nothing, but an updraft lift's platform collides wherever it rides (WRMachineLook).
		FWRMachineLook::Build(this, *Def);
	}
}

FString AWRBuildPiece::GhostLook() const
{
	int32 Blocks = 0;
	FString Prop;
	TArray<UStaticMeshComponent*> All;
	GetComponents(All);
	for (const UStaticMeshComponent* C : All)
	{
		if (!C->IsVisible() || !C->GetStaticMesh())
		{
			continue;
		}
		if (const UInstancedStaticMeshComponent* Many = Cast<UInstancedStaticMeshComponent>(C))
		{
			Blocks += Many->GetInstanceCount();
		}
		else if (C != Main.Get() && C != Leaf.Get())
		{
			Prop = C->GetStaticMesh()->GetName();
		}
		else
		{
			++Blocks;
		}
	}
	return Prop.IsEmpty() ? FString::Printf(TEXT("%d blocks"), Blocks) : Prop;
}

void AWRBuildPiece::ApplyDetail(const FWRPieceDef& Def, const FVector& LeafSize)
{
	// A boss monument is the endgame's own look: its granite plinth, the boss's head, the bronze plaque (WREndgameLook).
	if (!Def.Monument.IsNone())
	{
		TArray<UMeshComponent*> Plain;
		GetComponents(Plain);
		for (UMeshComponent* C : Plain) C->SetVisibility(false);
		WREndgameLook::BuildMonument(this, Def, bGhost);
		return;
	}
	// Machines are modelled with their moving parts (WRMachineLook); the plain blocks stay as their collision, hidden.
	if (FWRMachineLook::Handles(Def))
	{
		TArray<UMeshComponent*> Plain;
		GetComponents(Plain);
		for (UMeshComponent* C : Plain) C->SetVisibility(false);
		FWRMachineLook::Build(this, Def);
		return;
	}
	// A prop mesh (the chest) or detail blocks (WRBuildLook: planks, coursed stone, shingles, frames). Either way the
	// plain blocks made above stay as the piece's collision, hidden, so placing, snapping and support don't change.
	UStaticMeshComponent* Prop = FWRBuildLook::AttachProp(this, RootComponent, Def, 0.f);
	const TArray<FWRLookBlock> Blocks = Prop || bPlainGhost ? TArray<FWRLookBlock>() : FWRBuildLook::Blocks(Def, GetActorTransform());
	if (!Prop && Blocks.Num() == 0)
	{
		return;  // nothing modelled for it: its plain blocks are the look
	}
	if (Prop && bGhost)
	{
		// Scales with the ghost, so demolish's copy (a hair bigger) sits over the real thing instead of flickering through it.
		Prop->SetUsingAbsoluteScale(false);
	}
	TArray<UMeshComponent*> Plain;
	GetComponents(Plain);
	for (UMeshComponent* C : Plain)
	{
		if (C != Prop)
		{
			C->SetVisibility(false);  // not propagated: the door leaf's own detail stays visible
		}
	}
	FWRBuildLook::Spawn(this, RootComponent, Blocks, FWRBuildLook::ClothColor(Def), false);
	if (!LeafSize.IsZero())
	{
		FWRBuildLook::Spawn(this, Leaf, FWRBuildLook::LeafBlocks(Def, LeafSize, GetActorTransform()), FWRBuildLook::ClothColor(Def), true);
	}
	if (Def.Id == TEXT("banner") && !bGhost) WREndgameLook::DressBanner(this);
}

void AWRBuildPiece::OnRep_CustomName()
{
	if (HasActorBegunPlay() && GetDef() && !GetDef()->Monument.IsNone()) WREndgameLook::RefreshPlaque(this);
}

void AWRBuildPiece::OnRep_Emblem()
{
	if (HasActorBegunPlay()) WREndgameLook::DressBanner(this);
}

void AWRBuildPiece::SetGhostValid(bool bValid)
{
	SetGhostColor(bValid ? FLinearColor(0.2f, 0.9f, 0.3f) : FLinearColor(0.9f, 0.2f, 0.2f));
}

void AWRBuildPiece::SetGhostColor(const FLinearColor& Color)
{
	TArray<UMeshComponent*> Comps;
	GetComponents(Comps);
	for (UMeshComponent* C : Comps)
	{
		if (UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))
		{
			M->SetVectorParameterValue(TEXT("Color"), Color);
		}
	}
}

void AWRBuildPiece::SetGhostGlow(const FLinearColor& Color, float Glow)
{
	// The creatures' unlit glow material (same "Color" parameter as the ghost's flat tint).
	static UMaterialInterface* GlowMat = LoadRooted<UMaterialInterface>(TEXT("/Game/Creatures/M_Glow.M_Glow"));
	if (!GlowMat)
	{
		SetGhostColor(Color);
		return;
	}
	TArray<UMeshComponent*> Comps;
	GetComponents(Comps);
	for (UMeshComponent* C : Comps)
	{
		for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot)
		{
			UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(C->GetMaterial(Slot));
			if (!M) continue;
			if (M->Parent != GlowMat)
			{
				M = UMaterialInstanceDynamic::Create(GlowMat, this);
				C->SetMaterial(Slot, M);
			}
			M->SetVectorParameterValue(TEXT("Color"), Color);
			M->SetScalarParameterValue(TEXT("Glow"), Glow);
		}
	}
}

bool AWRBuildPiece::CanAccess(const FString& PlayerName) const
{
	// A stronghold's pieces are nobody's; its war chest is everyone's once the keep is breached (WRStronghold).
	if (FWRStrongholds::IsHoldOwner(OwnerName))
	{
		const FWRPieceDef* Def = GetDef();
		return Def && Def->Kind == TEXT("chest") && !bLocked;
	}
	return CanPlayersShare(OwnerName, PlayerName);
}

bool AWRBuildPiece::SeemsShared(const AController* Player) const
{
	const AWRPlayerState* Me = Player ? Player->GetPlayerState<AWRPlayerState>() : nullptr;
	if (!Me) return false;
	if (HasAuthority()) return CanAccess(Me->GetPlayerName());
	if (OwnerName.IsEmpty() || OwnerName == Me->GetPlayerName()) return true;
	const AGameStateBase* GS = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	for (const APlayerState* P : GS && !Me->ClanName.IsEmpty() ? GS->PlayerArray : TArray<TObjectPtr<APlayerState>>())
	{
		const AWRPlayerState* W = Cast<AWRPlayerState>(P);
		if (W && W->GetPlayerName() == OwnerName) return W->ClanName == Me->ClanName;
	}
	return false;
}

bool AWRBuildPiece::SeemsOpenable(const AController* Player) const
{
	const APlayerState* Me = Player ? Player->PlayerState : nullptr;
	return !bLocked || SeemsShared(Player) || (Me && UnlockedFor.Contains(Me->GetPlayerName()));
}

void AWRBuildPiece::TakeBuildDamage(float Amount, AActor* DamageSource)
{
	if (!HasAuthority() || Amount <= 0.f || IsActorBeingDestroyed())
	{
		return;
	}
	// Offline raid protection (cooks/cookpass-multiplayer.md 3.2): less damage only once it has armed, 15 min after the
	// last of the owners left and 10 quiet minutes after the last attack, so logging off mid-raid shields nothing. A
	// claim's upkeep decay (the totem's own damage) is never protected.
	if (!Cast<AWRClaimTotem>(DamageSource))
	{
		const float Protection = FMath::Clamp(WRTune(TEXT("server.offlineProtection"), 0.f), 0.f, 1.f);
		AWRClaimTotem* Claim = AWRClaimTotem::FindAt(GetWorld(), GetActorLocation());
		if (Claim && !FWRSocialRules::CanShare(Claim->OwnerName, OwnerName)) Claim = nullptr;
		bool bProtected = false;
		if (Claim)
		{
			Claim->UpdateProtection();
			bProtected = Claim->IsProtectedNow();
		}
		else
		{
			int64 ArmsAt = 0;
			bProtected = FWRSocialRules::ProtectionFor(GetWorld(), OwnerName, 0, ArmsAt) == FWRSocialRules::ProtectOn;
		}
		if (bProtected) Amount *= 1.f - Protection;
		if (Claim) Claim->NoteHit(DamageSource, bProtected ? Protection : 0.f);
	}
	Health -= Amount;
	LastDamagedAt = GetWorld()->GetTimeSeconds();
	WRNet::Wake(this);   // the blow's health goes out this frame (pieces doze between changes)
	if (AWRHearth* Hearth = Cast<AWRHearth>(ChildActor.Get()))
	{
		// A Hearth breaks and stays: its stations stop until it's repaired (E on it, Repair), and its cores are never
		// lost. Until 0.6.3 the piece was destroyed the moment the Hearth broke, cores and all.
		const bool bWasBroken = Hearth->IsBroken();
		Health = FMath::Max(0.f, Health);
		Hearth->SetHealthFraction(MaxHealth > 0.f ? Health / MaxHealth : 0.f);
		if (Hearth->IsBroken() && !bWasBroken)
		{
			UE_LOG(LogWildreach, Log, TEXT("BUILD %s (hearth) broken by %s"), *GetName(), *GetNameSafe(DamageSource));
		}
		return;
	}
	if (Health <= 0.f)
	{
		UE_LOG(LogWildreach, Log, TEXT("BUILD %s (%s) destroyed by %s"), *GetName(), *PieceId.ToString(), *GetNameSafe(DamageSource));
		const FVector Where = GetActorLocation();
		UWorld* World = GetWorld();
		Destroy();
		RecomputeSupport(World, Where, 3000.f);
	}
}

FString AWRBuildPiece::Interact(AWRPlayerController* Player)
{
	const FWRPieceDef* Def = GetDef();
	AWRPlayerState* PS = Player ? Player->GetPlayerState<AWRPlayerState>() : nullptr;
	if (!Def || !PS || !HasAuthority())
	{
		return FString();
	}
	const FString Who = PS->GetPlayerName();
	const FName K = Def->Kind;

	// A stronghold (WRStronghold): the keep's door is barred from inside and comes down, it doesn't open; the gate and the
	// ward's postern can be unbarred from their inside (E lifts the bar), then they open and shut for anyone.
	if (FWRStrongholds::IsHoldPiece(this))
	{
		if (K == TEXT("door"))
		{
			UWRStrongholdSubsystem* Holds = UWRStrongholdSubsystem::Get(this);
			return Holds ? Holds->UseDoor(this, Player->GetPawn()) : FString(TEXT("Barred from the inside: break it down (a ram, a charge, a trebuchet stone)"));
		}
		if (bLocked) return FString::Printf(TEXT("Barred: %s's war chest opens once its keep is breached or its warlord falls"), *FWRStrongholds::DisplayName(OwnerName));
	}
	if (K == TEXT("door"))
	{
		if (bLocked && !CanAccess(Who) && !UnlockedFor.Contains(Who))
		{
			return TEXT("Locked. Enter its code on the keypad (E)");
		}
		FString Why;
		if (!SwingFor(Player->GetPawn(), !bOpen, Why))
		{
			return Why;
		}
		return bOpen ? TEXT("Opened") : TEXT("Closed");
	}
	// A bone altar: a Necromancer's rite that binds their raised dead for good (WRNecro, survival-crafting 2.22).
	if (K == TEXT("bone_altar"))
	{
		return WRNecro::AltarUse(Cast<AWRCharacterBase>(Player->GetPawn()), this);
	}
	// A Sun mirror is taken at its dish (WROceanArenas, within 3 m of the drum): this is E from a little further off.
	if (K == TEXT("mirror"))
	{
		return TEXT("Come up to the drum to take the mirror");
	}
	if (K == TEXT("bed"))
	{
		if (!CanAccess(Who))
		{
			return TEXT("Not your bed");
		}
		// The combat tag (combat.md 2.20): no moving where you wake mid-fight with a player.
		if (const AWRCharacterBase* Sleeper = PS ? Cast<AWRCharacterBase>(PS->GetPawn()) : nullptr; Sleeper && Sleeper->HasTag(WRTags::State_CombatTagged))
		{
			return TEXT("In combat: not now");
		}
		WRBeds::Set(PS, this);
		// And lie down: a finished sleep is a Rest and starts Rested (WRSurvival). Why not, when you can't.
		UWRSurvivalComponent* Survival = PS->GetSurvival();
		const FString Refused = Survival ? Survival->TryStartSleep(this) : FString(TEXT("Respawn point set"));
		return Refused.IsEmpty() ? FString(TEXT("Respawn point set. Sleeping...")) : FString::Printf(TEXT("Respawn point set. %s"), *Refused);
	}
	if (Def->IsFarm())
	{
		return FWRFarm::Interact(this, Player);
	}
	if (FWRMachines::IsMachine(*Def))
	{
		return FWRMachines::Interact(this, Player);
	}
	if (AWRHearth* Hearth = Cast<AWRHearth>(ChildActor.Get()))
	{
		// A new Hearth's first meal (survival-crafting 2.2): a cooked dish left on it in its first day.
		if (const FString Offered = FWRBuildSets::TryOffer(this, Player); !Offered.IsEmpty()) return Offered;
		return Hearth->DepositCores(Player);
	}
	if (AWRClaimTotem* Totem = Cast<AWRClaimTotem>(ChildActor.Get()))
	{
		return CanAccess(Who) ? Totem->Deposit(Player) : Totem->Describe();
	}
	return Def->Name;
}

int32 AWRBuildPiece::SupportAt(UWorld* World, FName PieceId, const FTransform& At, const AWRBuildPiece* Ignore)
{
	const FWRPieceDef* Def = FWRBuildRegistry::Get().Find(PieceId);
	if (!Def || !Def->IsStructural())
	{
		return 0;
	}
	const FVector Location = At.GetLocation();
	static const FName GroundShapes[] = { TEXT("foundation"), TEXT("pillar"), TEXT("palisade"), TEXT("tower"), TEXT("gate") };
	bool bGroundShape = false;
	for (const FName& G : GroundShapes) bGroundShape |= Def->Shape == G;
	if (bGroundShape)
	{
		// Grounded if the terrain (not another piece) is right below. Foundations sit sunk into the ground
		// (building.foundationSink), so look from above that, past any pieces in the way (this one's own slab too).
		FCollisionQueryParams Query(SCENE_QUERY_STAT(WRSupport), false, Ignore);
		const FVector Top = Location + FVector(0, 0, 60 + WRTune(TEXT("building.foundationSink"), 60.f));
		FHitResult H;
		// (A stilt foundation's footing is its posts, down to the bottom under the water: WRSwampSystems.)
		const float Below = WRSwamp::GroundReach(Def->Id, 160.f);
		for (int32 Try = 0; Try < 4 && World->LineTraceSingleByChannel(H, Top, Location - FVector(0, 0, Below), ECC_WorldStatic, Query); ++Try)
		{
			if (H.GetActor() && !H.GetActor()->IsA<AWRBuildPiece>())
			{
				return 0;
			}
			Query.AddIgnoredActor(H.GetActor());
		}
	}
	int32 Best = TNumericLimits<int32>::Max();
	// A beam or post with an end on the ground: its own reach from there (a post standing up: 0, like a pillar).
	if (Def->IsBeam() && FWRIntegrity::BeamGrounded(World, *Def, At, Ignore))
	{
		Best = FWRIntegrity::LengthSteps(*Def, At);
	}
	for (TActorIterator<AWRBuildPiece> It(World); It; ++It)
	{
		const FWRPieceDef* Other = It->GetDef();
		if (*It == Ignore || It->bGhost || !Other || !Other->IsStructural() || It->IsActorBeingDestroyed())
		{
			continue;
		}
		if (FVector::DistSquared(It->GetActorLocation(), Location) > 1200.f * 1200.f) continue;
		const int32 Cost = FWRIntegrity::LinkCost(*Other, It->GetActorTransform(), *Def, At);
		if (Cost != INDEX_NONE && It->Support < TNumericLimits<int32>::Max())
		{
			Best = FMath::Min(Best, It->Support + Cost);
		}
	}
	return Best <= FWRIntegrity::Allowed(World, *Def, At, Ignore) ? Best : INDEX_NONE;
}

FString AWRBuildPiece::Blocked(UWorld* World, FName PieceId, const FVector& Location, const AWRBuildPiece* Ignore)
{
	const FWRPieceDef* Def = FWRBuildRegistry::Get().Find(PieceId);
	if (!Def || !Def->Snaps())
	{
		return FString();
	}
	const FName Slot = FWRBuildRules::SlotOf(Def->Shape);
	const bool bFlat = Def->Shape == TEXT("floor") || Def->Shape == TEXT("roof");
	for (TActorIterator<AWRBuildPiece> It(World); It; ++It)
	{
		const FWRPieceDef* Other = It->GetDef();
		if (*It == Ignore || It->bGhost || !Other || !Other->Snaps() || It->IsActorBeingDestroyed())
		{
			continue;
		}
		// One piece per slot: a door doesn't go on top of a wall (demolish the wall first), a floor not into a floor.
		const FVector D = It->GetActorLocation() - Location;
		if (FWRBuildRules::SlotOf(Other->Shape) == Slot && D.Size() < 30.f)
		{
			return FString::Printf(TEXT("something is already there (%s)"), *Other->Name);
		}
		// Stairs need the opening above them.
		const bool bOtherFlat = Other->Shape == TEXT("floor") || Other->Shape == TEXT("roof");
		if (D.Size2D() < 30.f && ((bFlat && Other->Shape == TEXT("stairs") && FMath::IsNearlyEqual(-D.Z, FWRBuildRules::Storey, 40.f))
			|| (Def->Shape == TEXT("stairs") && bOtherFlat && FMath::IsNearlyEqual(D.Z, FWRBuildRules::Storey, 40.f))))
		{
			return TEXT("the stairs need this opening");
		}
	}
	return FString();
}

void AWRBuildPiece::RecomputeSupport(UWorld* World, const FVector& Around, float Radius)
{
	TArray<AWRBuildPiece*> Pieces;
	for (TActorIterator<AWRBuildPiece> It(World); It; ++It)
	{
		const FWRPieceDef* Def = It->GetDef();
		if (Def && Def->IsStructural() && !It->bGhost && !It->IsActorBeingDestroyed() && FVector::Dist(It->GetActorLocation(), Around) <= Radius)
		{
			It->Support = TNumericLimits<int32>::Max();
			Pieces.Add(*It);
		}
	}
	// Seed what stands on the ground (a beam on the ground starts at its own reach), then relax until nothing changes.
	for (AWRBuildPiece* P : Pieces)
	{
		const FWRPieceDef* Def = P->GetDef();
		if (Def->IsBeam())
		{
			if (FWRIntegrity::BeamGrounded(World, *Def, P->GetActorTransform(), P)) P->Support = FWRIntegrity::LengthSteps(*Def, P->GetActorTransform());
		}
		// (A stronghold stands as it was laid out: what rests on what is its own rule, WRStronghold.)
		else if (FWRStrongholds::IsHoldPiece(P) || SupportAt(World, P->PieceId, P->GetActorTransform(), P) == 0) P->Support = 0;
	}
	// What each piece may bear on (pairs that touch), found once.
	TArray<TArray<TPair<int32, int32>>> Links;
	Links.SetNum(Pieces.Num());
	for (int32 i = 0; i < Pieces.Num(); ++i)
	{
		const FWRPieceDef* PD = Pieces[i]->GetDef();
		const FTransform PT = Pieces[i]->GetActorTransform();
		for (int32 j = 0; j < Pieces.Num(); ++j)
		{
			if (i == j || FVector::DistSquared(Pieces[i]->GetActorLocation(), Pieces[j]->GetActorLocation()) > 1200.f * 1200.f) continue;
			const int32 Cost = FWRIntegrity::LinkCost(*Pieces[j]->GetDef(), Pieces[j]->GetActorTransform(), *PD, PT);
			if (Cost != INDEX_NONE) Links[i].Add({ j, Cost });
		}
	}
	bool bChanged = true;
	for (int32 Iter = 0; bChanged && Iter < 48; ++Iter)
	{
		bChanged = false;
		for (int32 i = 0; i < Pieces.Num(); ++i)
		{
			AWRBuildPiece* P = Pieces[i];
			if (P->Support == 0) continue;
			for (const TPair<int32, int32>& L : Links[i])
			{
				const AWRBuildPiece* N = Pieces[L.Key];
				if (N->Support < TNumericLimits<int32>::Max() && N->Support + L.Value < P->Support)
				{
					P->Support = N->Support + L.Value;
					bChanged = true;
				}
			}
		}
	}
	// What's out past its span falls (rubble, dust and a crack: FWRIntegrity::Collapse).
	for (AWRBuildPiece* P : Pieces)
	{
		if (P->Support > FWRIntegrity::Allowed(World, *P->GetDef(), P->GetActorTransform(), P))
		{
			FWRIntegrity::Collapse(P);
		}
	}
}

TSharedRef<FJsonObject> AWRBuildPiece::ToJson() const
{
	TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
	O->SetStringField(TEXT("piece"), PieceId.ToString());
	O->SetStringField(TEXT("owner"), OwnerName);
	if (!Emblem.IsNone()) O->SetStringField(TEXT("emblem"), Emblem.ToString());
	const FVector L = GetActorLocation();
	O->SetNumberField(TEXT("x"), L.X);
	O->SetNumberField(TEXT("y"), L.Y);
	O->SetNumberField(TEXT("z"), L.Z);
	O->SetNumberField(TEXT("yaw"), GetActorRotation().Yaw);
	if (!FMath::IsNearlyZero(GetActorRotation().Pitch)) O->SetNumberField(TEXT("pitch"), GetActorRotation().Pitch);   // beams, braces
	if (PlacedHours >= 0.0) O->SetNumberField(TEXT("placedHours"), PlacedHours);
	if (!Offering.IsNone()) O->SetStringField(TEXT("offering"), Offering.ToString());
	O->SetNumberField(TEXT("hp"), Health);
	O->SetNumberField(TEXT("maxHp"), MaxHealth);   // a builder's perks can raise it over the piece's own
	if (BlastResist > 0.f) O->SetNumberField(TEXT("blastResist"), BlastResist);
	O->SetStringField(TEXT("code"), LockCode);
	if (!CustomName.IsEmpty()) O->SetStringField(TEXT("name"), CustomName);
	O->SetBoolField(TEXT("locked"), bLocked);
	// Farming (WRFarm): the crop and how far it's grown, who planted it, the trough / hive feed, the last crop.
	if (!CropId.IsNone())
	{
		O->SetStringField(TEXT("crop"), CropId.ToString());
		O->SetNumberField(TEXT("growth"), Growth);
		O->SetStringField(TEXT("planter"), Planter);
		O->SetNumberField(TEXT("planterSpeed"), PlanterSpeed);
		O->SetBoolField(TEXT("fertilised"), (FarmFlags & WRFarmFlag::Fertilised) != 0);
		O->SetBoolField(TEXT("grafted"), bPlanterGraft);
		O->SetBoolField(TEXT("companion"), bPlanterCompanion);
		O->SetBoolField(TEXT("waterWise"), bPlanterWaterWise);
	}
	if (!LastCrop.IsNone()) O->SetStringField(TEXT("lastCrop"), LastCrop.ToString());
	if (Feed > 0) O->SetNumberField(TEXT("feed"), Feed);
	// Stacks keep their freshness and worth (food) and their instance (gear) in storage too.
	TArray<TSharedPtr<FJsonValue>> Items;
	for (const FWRItemStack& S : Storage)
	{
		Items.Add(MakeShared<FJsonValueObject>(FWRInventoryRules::StackToJson(S)));
	}
	O->SetArrayField(TEXT("storage"), Items);
	FWRTaming::PieceToJson(this, O);
	if (const AWRHearth* Hearth = Cast<AWRHearth>(ChildActor.Get()))
	{
		TArray<TSharedPtr<FJsonValue>> Cores;
		for (const FName& C : Hearth->GetCores()) Cores.Add(MakeShared<FJsonValueString>(C.ToString()));
		O->SetArrayField(TEXT("cores"), Cores);
	}
	if (const AWRStation* Station = Cast<AWRStation>(ChildActor.Get()))
	{
		Station->QueueToJson(O);   // its orders and its tray
	}
	if (const FWRPieceDef* Def = GetDef(); Def && FWRMachines::IsMachine(*Def))
	{
		FWRMachines::ToJson(this, O);   // on / overclock, progress, batteries, fuel, links (its slots are "storage")
	}
	if (const AWRClaimTotem* Totem = Cast<AWRClaimTotem>(ChildActor.Get()))
	{
		O->SetNumberField(TEXT("claimUpgrade"), Totem->UpgradeLevel);
		if (Totem->NextRaidHours >= 0.0) O->SetNumberField(TEXT("nextRaid"), Totem->NextRaidHours);
		if (Totem->LastAttackedUtc > 0) O->SetNumberField(TEXT("attackedAt"), double(Totem->LastAttackedUtc));
		TArray<TSharedPtr<FJsonValue>> Upkeep;
		for (const FWRItemStack& S : Totem->UpkeepStorage)
		{
			TSharedRef<FJsonObject> I = MakeShared<FJsonObject>();
			I->SetStringField(TEXT("id"), S.IsEmpty() ? FString() : S.ItemId.ToString());
			I->SetNumberField(TEXT("count"), S.IsEmpty() ? 0 : S.Count);
			Upkeep.Add(MakeShared<FJsonValueObject>(I));
		}
		O->SetArrayField(TEXT("upkeep"), Upkeep);
	}
	if (Sleepers.Num() > 0)
	{
		TArray<TSharedPtr<FJsonValue>> Names;
		for (const FString& S : Sleepers) Names.Add(MakeShared<FJsonValueString>(S));
		O->SetArrayField(TEXT("sleepers"), Names);
	}
	return O;
}

static void ReadStacks(const TSharedPtr<FJsonObject>& O, const TCHAR* Field, TArray<FWRItemStack>& Out)
{
	const TArray<TSharedPtr<FJsonValue>>* Arr = nullptr;
	if (!O->TryGetArrayField(Field, Arr))
	{
		return;
	}
	for (int32 i = 0; i < Arr->Num(); ++i)
	{
		const TSharedPtr<FJsonObject> I = (*Arr)[i]->AsObject();
		if (!Out.IsValidIndex(i)) Out.AddDefaulted();
		const FString Id = I->GetStringField(TEXT("id"));
		if (!Id.IsEmpty())
		{
			Out[i].ItemId = FName(*Id);
			Out[i].Count = static_cast<int32>(I->GetNumberField(TEXT("count")));
		}
	}
}

void AWRBuildPiece::FromJson(const TSharedPtr<FJsonObject>& O)
{
	Health = O->GetNumberField(TEXT("hp"));
	double SavedMax = 0.0;
	if (O->TryGetNumberField(TEXT("maxHp"), SavedMax) && SavedMax > 0.0)
	{
		MaxHealth = SavedMax;
	}
	LockCode = O->GetStringField(TEXT("code"));
	O->TryGetNumberField(TEXT("blastResist"), BlastResist);
	O->TryGetNumberField(TEXT("placedHours"), PlacedHours);
	FString OfferingStr;
	if (O->TryGetStringField(TEXT("offering"), OfferingStr)) Offering = FName(*OfferingStr);
	FWRMachines::FromJson(this, O);
	FWRTaming::PieceFromJson(this, O);
	O->TryGetStringField(TEXT("name"), CustomName);
	FString EmblemStr;
	if (O->TryGetStringField(TEXT("emblem"), EmblemStr)) { Emblem = FName(*EmblemStr); if (GetNetMode() != NM_DedicatedServer) OnRep_Emblem(); }
	O->TryGetBoolField(TEXT("locked"), bLocked);
	O->TryGetBoolField(TEXT("planted"), bPlanted);
	FString Str;
	if (O->TryGetStringField(TEXT("crop"), Str) && FWRFarmDefs::Get().Crop(FName(*Str)))
	{
		CropId = FName(*Str);
		double G = 0.0;
		O->TryGetNumberField(TEXT("growth"), G);
		Growth = FMath::Clamp(float(G), 0.f, 1.f);
		O->TryGetStringField(TEXT("planter"), Planter);
		double Speed = 1.0;
		if (O->TryGetNumberField(TEXT("planterSpeed"), Speed)) PlanterSpeed = float(Speed);
		bool bFert = false;
		if (O->TryGetBoolField(TEXT("fertilised"), bFert) && bFert) FarmFlags |= WRFarmFlag::Fertilised;
		O->TryGetBoolField(TEXT("grafted"), bPlanterGraft);
		O->TryGetBoolField(TEXT("companion"), bPlanterCompanion);
		O->TryGetBoolField(TEXT("waterWise"), bPlanterWaterWise);
	}
	else if (bPlanted)
	{
		// Saved before biome crops (0.7): the old plot grew berries in commonMinutes.
		CropId = TEXT("berry");
		double Left = 0.0;
		O->TryGetNumberField(TEXT("cropSecondsLeft"), Left);
		Growth = FMath::Clamp(1.f - float(Left) / (WRTune(TEXT("crops.commonMinutes"), 20.f) * 60.f), 0.f, 1.f);
	}
	bPlanted = !CropId.IsNone();
	Growth8 = static_cast<uint8>(FMath::RoundToInt(Growth * 255.f));
	if (O->TryGetStringField(TEXT("lastCrop"), Str)) LastCrop = FName(*Str);
	double FeedNum = 0.0;
	if (O->TryGetNumberField(TEXT("feed"), FeedNum)) Feed = static_cast<int32>(FeedNum);
	{
		const TArray<TSharedPtr<FJsonValue>>* Arr = nullptr;
		if (O->TryGetArrayField(TEXT("storage"), Arr))
		{
			for (int32 i = 0; i < Arr->Num(); ++i)
			{
				if (!Storage.IsValidIndex(i)) Storage.AddDefaulted();
				Storage[i] = FWRInventoryRules::StackFromJson((*Arr)[i]->AsObject());
			}
		}
	}
	const TArray<TSharedPtr<FJsonValue>>* SleeperNames = nullptr;
	if (O->TryGetArrayField(TEXT("sleepers"), SleeperNames))
	{
		for (const TSharedPtr<FJsonValue>& N : *SleeperNames) Sleepers.AddUnique(N->AsString());
	}
	if (AWRHearth* Hearth = Cast<AWRHearth>(ChildActor.Get()))
	{
		const TArray<TSharedPtr<FJsonValue>>* Cores = nullptr;
		if (O->TryGetArrayField(TEXT("cores"), Cores))
		{
			TArray<FName> Names;
			for (const TSharedPtr<FJsonValue>& C : *Cores) Names.Add(FName(*C->AsString()));
			Hearth->SetCores(Names);
		}
		// Its health is the piece's (a broken one is saved broken).
		Hearth->SetHealthFraction(MaxHealth > 0.f ? FMath::Max(0.f, Health) / MaxHealth : 1.f);
	}
	if (AWRStation* Station = Cast<AWRStation>(ChildActor.Get()))
	{
		Station->QueueFromJson(O);
	}
	if (AWRClaimTotem* Totem = Cast<AWRClaimTotem>(ChildActor.Get()))
	{
		double Up = 0.0;
		if (O->TryGetNumberField(TEXT("claimUpgrade"), Up))
		{
			Totem->UpgradeLevel = static_cast<int32>(Up);
			Totem->Radius = FMath::Min(FWRBuildRegistry::Get().ClaimMaxRadius, FWRBuildRegistry::Get().ClaimRadius + Totem->UpgradeLevel * FWRBuildRegistry::Get().ClaimRadiusPerUpgrade);
		}
		ReadStacks(O, TEXT("upkeep"), Totem->UpkeepStorage);
		O->TryGetNumberField(TEXT("nextRaid"), Totem->NextRaidHours);
		double AttackedAt = 0.0;
		if (O->TryGetNumberField(TEXT("attackedAt"), AttackedAt)) Totem->LastAttackedUtc = int64(AttackedAt);
	}
}

// ---------------------------------------------------------------- claim totem

AWRClaimTotem::AWRClaimTotem()
{
	bReplicates = true;
	bAlwaysRelevant = true;   // on every player's map (its build piece is too: AWRBuildPiece::InitPiece)
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 1.f;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cyl(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (Cyl.Succeeded()) Mesh->SetStaticMesh(Cyl.Object);
	if (Mat.Succeeded()) Mesh->SetMaterial(0, Mat.Object);
	Mesh->SetRelativeScale3D(FVector(0.4f, 0.4f, 2.5f));
	UpkeepStorage.SetNum(6);
}

void AWRClaimTotem::BeginPlay()
{
	Super::BeginPlay();
	// Its piece puts it 50 cm up (SpawnChild), half its cylinder in the ground: the post stands on the ground. It
	// collides as the carved totem (every machine).
	const FWRPieceDef* Def = FWRBuildLook::KindDef(TEXT("totem"));
	if (Def) FWRBuildLook::FitCollision(this, Mesh, *Def, -FWRBuildLook::ChildLift);
	if (Def && FWRBuildLook::AttachProp(this, Mesh, *Def, -FWRBuildLook::ChildLift))
	{
		Mesh->SetVisibility(false);
	}
	HangBell();
}

void AWRClaimTotem::HangBell()
{
	// The raid bell (cooks/build-server-raids.md 2.5): strapped round the post at raiding.bell.height of its height, its
	// arm out on the post's front. The strap's radius is the post's own there, found by tracing the post from four
	// sides, so it neither floats nor sinks in. Drawn only where something draws.
	if (Bell || GetNetMode() == NM_DedicatedServer) return;
	FBox Box(ForceInit);
	TArray<UPrimitiveComponent*> Parts;
	GetComponents(Parts);
	for (const UPrimitiveComponent* P : Parts) Box += P->Bounds.GetBox();
	if (!Box.IsValid) return;
	const FVector Base = GetActorLocation();
	const float Height = (Box.Max.Z - Base.Z) * WRTune(TEXT("raiding.bell.height"), 0.72f);
	const FVector At = Base + FVector(0.f, 0.f, Height);
	float PostRadius = 6.f;
	for (const FVector& Dir : { GetActorForwardVector(), -GetActorForwardVector(), GetActorRightVector(), -GetActorRightVector() })
	{
		for (UPrimitiveComponent* P : Parts)
		{
			FHitResult Hit;
			if (P->LineTraceComponent(Hit, At + Dir * 200.f, At, FCollisionQueryParams(SCENE_QUERY_STAT(WRBellPost), true)))
			{
				PostRadius = FMath::Max(PostRadius, float(FVector::Dist2D(Hit.ImpactPoint, At)));
			}
		}
	}
	Bell = NewObject<UWRRaidBellComponent>(this, TEXT("RaidBell"));
	Bell->SetupAttachment(GetRootComponent());
	Bell->RegisterComponent();
	Bell->Hang(Height, FMath::Min(PostRadius, 40.f));
}

void AWRClaimTotem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWRClaimTotem, OwnerName);
	DOREPLIFETIME(AWRClaimTotem, Radius);
	DOREPLIFETIME(AWRClaimTotem, UpgradeLevel);
	DOREPLIFETIME(AWRClaimTotem, bUnpaid);
	DOREPLIFETIME(AWRClaimTotem, UpkeepStorage);
	DOREPLIFETIME(AWRClaimTotem, BellRungAt);
	DOREPLIFETIME(AWRClaimTotem, ProtectState);
	DOREPLIFETIME(AWRClaimTotem, ProtectArmsAt);
}

AWRClaimTotem* AWRClaimTotem::FindAt(const UWorld* World, const FVector& Location)
{
	for (TActorIterator<AWRClaimTotem> It(World); It; ++It)
	{
		if (FVector::Dist2D(It->GetActorLocation(), Location) <= It->Radius)
		{
			return *It;
		}
	}
	return nullptr;
}

bool AWRClaimTotem::CanBuild(const UWorld* World, const FVector& Location, const FString& PlayerName, FString& OutWhy)
{
	if (FWRSocialRules::IsInSafeZone(World, Location))
	{
		OutWhy = TEXT("no building in the safe zone");
		return false;
	}
	// The NPC strongholds' ground (WRStronghold): nothing built in or against a fort.
	if (World && World->GetSubsystem<UWRStrongholdSubsystem>())
	{
		if (const FString Why = FWRStrongholds::BuildBlock(Location); !Why.IsEmpty())
		{
			OutWhy = Why;
			return false;
		}
	}
	// The Drowned Hall (cooks/biome-ocean.md 2.5): a drowned town's halls, never anyone's base (no claims, no pieces).
	if (WROcean::Live() && WROcean::InHall(Location))
	{
		OutWhy = TEXT("nothing can be built in the Drowned Hall");
		return false;
	}
	const AWRClaimTotem* Claim = FindAt(World, Location);
	if (Claim && !CanPlayersShare(Claim->OwnerName, PlayerName))
	{
		OutWhy = FString::Printf(TEXT("%s's land claim"), *Claim->OwnerName);
		return false;
	}
	return true;
}

FString AWRClaimTotem::SpacingWhy(const UWorld* World, const FVector& Location)
{
	const float Need = 2.f * FWRBuildRegistry::Get().ClaimMaxRadius + WRTune(TEXT("claims.gapCm"), 1000.f);
	for (TActorIterator<AWRClaimTotem> It(World); It; ++It)
	{
		if (!It->IsActorBeingDestroyed() && FVector::Dist2D(It->GetActorLocation(), Location) < Need)
		{
			return FString::Printf(TEXT("too close to another land claim (totems stand %.0f m apart)"), Need / 100.f);
		}
	}
	return FString();
}

FString AWRClaimTotem::ClaimName() const
{
	const AWRBuildPiece* Piece = Cast<AWRBuildPiece>(GetOwner());
	return Piece ? Piece->CustomName : FString();
}

TMap<FName, float> AWRClaimTotem::CurrentUpkeepPerHour() const
{
	TMap<FName, int32> ByMaterial;
	for (TActorIterator<AWRBuildPiece> It(GetWorld()); It; ++It)
	{
		const FWRPieceDef* Def = It->GetDef();
		if (Def && !It->bGhost && It->OwnerName == OwnerName && FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) <= Radius
			&& FWRBuildRegistry::Get().UpkeepPerPiecePerHour.Contains(Def->Material))
		{
			ByMaterial.FindOrAdd(Def->Material)++;
		}
	}
	TMap<FName, float> PerHour = FWRBuildRules::UpkeepPerHour(ByMaterial);
	float Mult = WRTune(TEXT("server.upkeepMultiplier"), 1.f);
	// Upkeep saver perk (read from the owner while they're on).
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		if (It->GetPlayerState() && It->GetPlayerState()->GetPlayerName() == OwnerName)
		{
			Mult *= FMath::Max(0.1f, 1.f + UWRLifeSkillsComponent::StatFor(*It, TEXT("upkeepCost")));
			break;
		}
	}
	for (TPair<FName, float>& P : PerHour) P.Value *= Mult;
	return PerHour;
}

namespace WRClaimProtect
{
	/** The player behind a hit (the pawn, or the pawn / controller that fired or placed it): their controller and name. */
	AWRPlayerController* Attacker(AActor* Source, FString& OutName)
	{
		OutName.Reset();
		for (int32 Hop = 0; Source && Hop < 4; ++Hop)
		{
			if (const APawn* P = Cast<APawn>(Source))
			{
				if (const APlayerState* PS = P->GetPlayerState()) { OutName = PS->GetPlayerName(); return Cast<AWRPlayerController>(P->GetController()); }
			}
			if (AWRPlayerController* PC = Cast<AWRPlayerController>(Source))
			{
				if (PC->PlayerState) OutName = PC->PlayerState->GetPlayerName();
				return PC;
			}
			AActor* Next = Source->GetInstigator() ? static_cast<AActor*>(Source->GetInstigator()) : Source->GetOwner();
			if (Next == Source) break;
			Source = Next;
		}
		return nullptr;
	}
}

void AWRClaimTotem::UpdateProtection()
{
	if (!HasAuthority())
	{
		return;
	}
	int64 ArmsAtUtc = 0;
	const uint8 State = FWRSocialRules::ProtectionFor(GetWorld(), OwnerName, LastAttackedUtc, ArmsAtUtc);
	float ArmsAt = 0.f;
	if (State == FWRSocialRules::ProtectArming)
	{
		ArmsAt = float(GetWorld()->GetTimeSeconds() + double(ArmsAtUtc - FDateTime::UtcNow().ToUnixTimestamp()));
	}
	// Sent when it changes (the time only when it moves by more than a couple of seconds: it counts down on the client).
	if (State != ProtectState) ProtectState = State;
	if (FMath::Abs(ArmsAt - ProtectArmsAt) > 2.f) ProtectArmsAt = ArmsAt;
}

void AWRClaimTotem::NoteHit(AActor* Source, float Share)
{
	FString Who;
	AWRPlayerController* PC = WRClaimProtect::Attacker(Source, Who);
	if (!Who.IsEmpty() && FWRSocialRules::CanShare(OwnerName, Who))
	{
		return;   // its own people (their own fire, a misplaced charge): no attack
	}
	LastAttackedUtc = FDateTime::UtcNow().ToUnixTimestamp();
	if (Share > 0.f && PC && !Who.IsEmpty())
	{
		// Raiders can always tell: once a minute each.
		const double Now = GetWorld()->GetTimeSeconds();
		double& Told = ToldProtected.FindOrAdd(Who, -1000.0);
		if (Now - Told >= WRTune(TEXT("raid.protectedNoticeSeconds"), 60.f))
		{
			Told = Now;
			PC->ClientNotify(FString::Printf(TEXT("Protected (%d%%): its owners are away"), FMath::RoundToInt(Share * 100.f)));
		}
	}
}

void AWRClaimTotem::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority())
	{
		return;
	}
	UpdateProtection();
	MinuteClock += DeltaSeconds;
	if (MinuteClock < 60.f)
	{
		return;
	}
	MinuteClock = 0.f;

	// Pay one minute of upkeep from storage, or mark the claim unpaid (its pieces decay).
	bUnpaid = !FWRBuildRules::PayUpkeepMinute(UpkeepStorage, UpkeepOwed, CurrentUpkeepPerHour());
	// Self repair (engineering perk, its owner on the server): the claim's stations and code-lock doors mend a share
	// of their health each minute once they've gone a while without damage.
	const APlayerState* OwnerPS = nullptr;
	if (const AGameStateBase* GS = GetWorld()->GetGameState())
	{
		for (const APlayerState* PS : GS->PlayerArray) if (PS && PS->GetPlayerName() == OwnerName) { OwnerPS = PS; break; }
	}
	const float Mend = !bUnpaid && OwnerPS ? UWRLifeSkillsComponent::StatFor(OwnerPS, TEXT("selfRepair")) : 0.f;
	if (Mend > 0.f)
	{
		const double Now = GetWorld()->GetTimeSeconds();
		for (TActorIterator<AWRBuildPiece> It(GetWorld()); It; ++It)
		{
			const FWRPieceDef* D = It->GetDef();
			if (!D || It->bGhost || It->OwnerName != OwnerName || (D->Kind != TEXT("station") && !D->bLockable) || It->Health >= It->MaxHealth
				|| Now - It->LastDamagedAt < WRTune(TEXT("lifeSkills.selfRepairQuietSeconds"), 60.f)
				|| FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) > Radius)
			{
				continue;
			}
			It->Health = FMath::Min(It->MaxHealth, It->Health + It->MaxHealth * Mend);
		}
	}
	if (bUnpaid)
	{
		for (TActorIterator<AWRBuildPiece> It(GetWorld()); It; ++It)
		{
			if (It->OwnerName == OwnerName && FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) <= Radius && It->GetChild() != this)
			{
				It->TakeBuildDamage(It->MaxHealth * FWRBuildRegistry::Get().DecayPerHourWhenUnpaid / 60.f, this);
			}
		}
	}
}

FString AWRClaimTotem::Deposit(AWRPlayerController* Player)
{
	AWRPlayerState* PS = Player ? Player->GetPlayerState<AWRPlayerState>() : nullptr;
	if (!PS)
	{
		return FString();
	}
	int32 Moved = 0;
	// Everything a claim pays upkeep in: wood, stone, steel plate, the biome blocks.
	TArray<FName> Items;
	for (const TPair<FName, FName>& U : FWRBuildRegistry::Get().UpkeepItem) Items.AddUnique(U.Value);
	for (const FName Mat : Items)
	{
		const int32 Have = PS->GetInventory()->CountOf(Mat);
		const int32 Left = FWRInventoryRules::Add(UpkeepStorage, Mat, Have);
		PS->GetInventory()->RemoveItem(Mat, Have - Left);
		Moved += Have - Left;
	}
	return FString::Printf(TEXT("Stocked %d materials. %s"), Moved, *Describe());
}

FString AWRClaimTotem::Upgrade(AWRPlayerController* Player)
{
	AWRPlayerState* PS = Player ? Player->GetPlayerState<AWRPlayerState>() : nullptr;
	if (!PS || !CanPlayersShare(OwnerName, PS->GetPlayerName()))
	{
		return TEXT("not your claim");
	}
	const FWRBuildRegistry& Reg = FWRBuildRegistry::Get();
	if (Radius >= Reg.ClaimMaxRadius)
	{
		return TEXT("claim already at its largest");
	}
	for (const TPair<FName, int32>& C : Reg.ClaimUpgradeCost)
	{
		if (PS->GetInventory()->CountOf(C.Key) < C.Value) return FString::Printf(TEXT("need %d %s"), C.Value, *C.Key.ToString());
	}
	for (const TPair<FName, int32>& C : Reg.ClaimUpgradeCost) PS->GetInventory()->RemoveItem(C.Key, C.Value);
	++UpgradeLevel;
	Radius = FMath::Min(Reg.ClaimMaxRadius, Reg.ClaimRadius + UpgradeLevel * Reg.ClaimRadiusPerUpgrade);
	return FString::Printf(TEXT("Claim radius now %.0f m"), Radius / 100.f);
}

FString AWRClaimTotem::Describe() const
{
	FString Upkeep;
	for (const TPair<FName, float>& C : CurrentUpkeepPerHour())
	{
		const int32 Stock = FWRInventoryRules::CountOf(UpkeepStorage, C.Key);
		Upkeep += FString::Printf(TEXT("%s %.0f/h (%d stocked, %.1f h)  "), *C.Key.ToString(), C.Value, Stock, C.Value > 0.f ? Stock / C.Value : 0.f);
	}
	return FString::Printf(TEXT("%s's claim, %.0f m%s. Upkeep: %s"), *OwnerName, Radius / 100.f, bUnpaid ? TEXT(" (UNPAID: decaying)") : TEXT(""),
		Upkeep.IsEmpty() ? TEXT("none") : *Upkeep);
}
