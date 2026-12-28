#include "WRResourceNode.h"
#include "WRVoidWorld.h"
#include "WRWorldSystems.h"
#include "WRTaming.h"
#include "WRSwampCreatures.h"
#include "WRForestHazards.h"
#include "WRResourceLook.h"
#include "WRLifeSkills.h"
#include "WRTuning.h"
#include "WRFx.h"
#include "WRSound.h"
#include "Wildreach.h"
#include "WRCharacterBase.h"
#include "WRInventory.h"
#include "WRPlayerController.h"
#include "WRSocial.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "EngineUtils.h"

// ---------------------------------------------------------------- gathering

const TArray<FWRToolDef>& FWRGathering::Tools()
{
	static TArray<FWRToolDef> List = []()
	{
		TArray<FWRToolDef> Out;
		const TSharedPtr<FJsonObject> Root = FWRTuning::LoadDataFile(TEXT("items.json"));
		const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
		if (Root.IsValid() && Root->TryGetArrayField(TEXT("items"), Items))
		{
			for (const TSharedPtr<FJsonValue>& V : *Items)
			{
				const TSharedPtr<FJsonObject> O = V->AsObject();
				const TSharedPtr<FJsonObject>* Tool = nullptr;
				if (O.IsValid() && O->TryGetObjectField(TEXT("tool"), Tool))
				{
					FWRToolDef& T = Out.AddDefaulted_GetRef();
					T.ItemId = FName(*O->GetStringField(TEXT("id")));
					T.Kind = FName(*(*Tool)->GetStringField(TEXT("kind")));
					double Num = 1.0;
					if ((*Tool)->TryGetNumberField(TEXT("yield"), Num)) T.Yield = Num;
					if ((*Tool)->TryGetNumberField(TEXT("damage"), Num)) T.Damage = Num;
					const TArray<TSharedPtr<FJsonValue>>* Head = nullptr;
					if ((*Tool)->TryGetArrayField(TEXT("head"), Head) && Head->Num() == 3)
					{
						T.Head = FLinearColor((*Head)[0]->AsNumber(), (*Head)[1]->AsNumber(), (*Head)[2]->AsNumber());
					}
				}
			}
		}
		return Out;
	}();
	return List;
}

const FWRToolDef* FWRGathering::FindTool(FName ItemId)
{
	return ItemId.IsNone() ? nullptr : Tools().FindByPredicate([ItemId](const FWRToolDef& T) { return T.ItemId == ItemId; });
}

FName FWRGathering::ToolKindFor(FName ItemId)
{
	const FString Id = ItemId.ToString();
	if (ItemId == TEXT("wood") || ItemId == TEXT("greywood") || ItemId == TEXT("yew_log") || ItemId == TEXT("cloudpine")) return TEXT("hatchet");
	// The Fungal caverns' rhizomorph cables are cut with an axe (cooks/biome-fungal.md 2.7: axe, 4 hits).
	if (ItemId == TEXT("bootlace_rhizomorph")) return TEXT("hatchet");
	// The Sky's levistone (shards, keels, cores: cooks/biome-sky.md 2.6) is mined.
	if (ItemId == TEXT("levistone") || ItemId == TEXT("levistone_core")) return TEXT("pick");
	if (ItemId == TEXT("stone") || Id.EndsWith(TEXT("_ore")) || Id.StartsWith(TEXT("sulfur")) || ItemId == TEXT("saltpetre") || ItemId == TEXT("voidglass")) return TEXT("pick");
	// The Graveyard's (cooks/biome-graveyard.md 2.7): soulstone off its bone beds, limestone, mortsafes broken for grave iron.
	if (ItemId == TEXT("soulstone") || ItemId == TEXT("limestone") || ItemId == TEXT("grave_iron")) return TEXT("pick");
	return NAME_None;
}

const FWRToolDef* FWRGathering::HeldTool(FName Kind, FName HeldItem, float Durability)
{
	// A broken tool stops giving its bonus until it's repaired (it isn't lost), as broken weapons and armor do.
	const FWRToolDef* Tool = FindTool(HeldItem);
	return Tool && !Kind.IsNone() && Tool->Kind == Kind && Durability > 0.f ? Tool : nullptr;
}

bool FWRGathering::IsSharp(const FWRItemStack& Held)
{
	if (Held.IsEmpty() || Held.Durability <= 0.f)
	{
		return false;
	}
	if (const FWRToolDef* Tool = FindTool(Held.ItemId))
	{
		return Tool->Kind == TEXT("hatchet");
	}
	const FWRItemDef* Def = FWRItemRegistry::Get().Find(Held.ItemId);
	return Def && Def->Slot == EWREquipSlot::Weapon;  // a sword
}

bool FWRGathering::WearHeld(AWRCharacterBase* Gatherer, bool bRightTool)
{
	UWRInventoryComponent* Inventory = Gatherer && Gatherer->HasAuthority() ? UWRInventoryComponent::FindFor(Gatherer) : nullptr;
	FWRItemStack* Held = Inventory ? Inventory->GetEquippedMutable(EWREquipSlot::Weapon) : nullptr;
	if (!Held || Held->IsEmpty() || Held->Durability <= 0.f)
	{
		return false;
	}
	// Unbreaking / Endless edge (life-skill perks): your picks / hatchets don't wear from gathering.
	if (const FWRToolDef* HeldTool = bRightTool ? FindTool(Held->ItemId) : nullptr)
	{
		const FName WearStat = HeldTool->Kind == TEXT("pick") ? FName(TEXT("pickWear")) : HeldTool->Kind == TEXT("hatchet") ? FName(TEXT("axeWear")) : FName();
		const float Keep = WearStat.IsNone() ? 0.f : UWRLifeSkillsComponent::StatFor(Gatherer, WearStat);
		if (Keep <= -1.f)
		{
			return false;
		}
	}
	Inventory->WearEquipped(EWREquipSlot::Weapon, bRightTool ? WRTune(TEXT("gather.tools.wearPerHit"), 1.f) : WRTune(TEXT("gather.tools.wearOther"), 1.f));
	if (Held->Durability > 0.f)
	{
		return false;
	}
	if (AWRPlayerController* PC = Cast<AWRPlayerController>(Gatherer->GetController()))
	{
		const FWRItemDef* Def = FWRItemRegistry::Get().Find(Held->ItemId);
		const FString Name = Def ? Def->Name : Held->ItemId.ToString();
		PC->ClientNotify(FindTool(Held->ItemId) ? FString::Printf(TEXT("Your %s broke: repair it at a workbench"), *Name.ToLower())
			: FString::Printf(TEXT("Your %s broke: repair it at a forge"), *Name.ToLower()));
	}
	WRSound::Broadcast(Gatherer, TEXT("hit.block"));
	return true;
}

bool FWRGathering::bByHand = false;

bool AWRResourceNode::IsPlant() const
{
	return FWRGathering::ToolKindFor(ItemId).IsNone() && !ItemId.ToString().StartsWith(TEXT("sulfur"));
}

bool AWRResourceNode::AheadToPick(const APawn* Who, const FVector& To, float MinDot)
{
	// In third person the body stands any way it likes while you look at the bush: where you look counts too.
	const FVector Dir = To.GetSafeNormal2D();
	if (FVector::DotProduct(Dir, Who->GetActorForwardVector().GetSafeNormal2D()) > MinDot) return true;
	return Who->IsPlayerControlled() && FVector::DotProduct(Dir, FRotator(0.f, Who->GetControlRotation().Yaw, 0.f).Vector()) > MinDot;
}

AWRResourceNode* AWRResourceNode::FindPlant(const APawn* Who, float Reach)
{
	AWRResourceNode* Best = nullptr;
	if (!Who) return Best;
	const FVector Here = Who->GetActorLocation();
	float BestD = Reach;
	for (TActorIterator<AWRResourceNode> It(Who->GetWorld()); It; ++It)
	{
		const FVector To = It->GetActorLocation() - Here;
		if (It->IsDepleted() || !It->IsPlant() || FMath::Abs(To.Z) > 250.f) continue;
		// A big bush is reached at its leaves, not at its middle.
		const FVector Size = It->Mesh ? It->Mesh->Bounds.BoxExtent : FVector::ZeroVector;
		const float D = To.Size2D() - FMath::Clamp(0.75f * FMath::Min(Size.X, Size.Y) - 40.f, 0.f, 110.f);
		if (D < BestD && (D < 60.f || AheadToPick(Who, To, 0.35f)))
		{
			BestD = D;
			Best = *It;
		}
	}
	return Best;
}

int32 FWRGathering::Gather(AWRCharacterBase* Gatherer, FName ItemId, float PerHit, bool bHeavy, const FString& Source)
{
	UWRInventoryComponent* Inventory = Gatherer && Gatherer->HasAuthority() ? UWRInventoryComponent::FindFor(Gatherer) : nullptr;
	if (!Inventory)
	{
		return 0;
	}
	// What's in the weapon hand decides: the right tool gives its yield, anything else the base rate.
	const FWRItemStack& Held = Inventory->GetEquipped(EWREquipSlot::Weapon);
	const FWRToolDef* Tool = bByHand ? nullptr : HeldTool(ToolKindFor(ItemId), Held.ItemId, Held.Durability);
	const FWRToolDef* HeldDef = bByHand ? nullptr : FindTool(Held.ItemId);
	const bool bBrokenTool = HeldDef && !ToolKindFor(ItemId).IsNone() && HeldDef->Kind == ToolKindFor(ItemId) && Held.Durability <= 0.f;

	// Tool, gathering multiplier (server) and the gathering life skills.
	const bool bOre = ToolKindFor(ItemId) == TEXT("pick");
	const bool bWood = ItemId == TEXT("wood");
	const FName Skill = bOre ? FName(TEXT("mining")) : bWood ? FName(TEXT("woodcutting")) : NAME_None;
	float Raw = PerHit * (bHeavy ? 2 : 1) * WRTune(TEXT("server.gatherMultiplier"), 1.f) * (Tool ? Tool->Yield : 1.f);
	Raw *= FWRTaming::GatherScale(Gatherer);   // Lodestar: a utility tame beside you (cooks/build-taming.md 2.2)
	Raw *= WRWorld::GatherScale(Gatherer, ItemId, Gatherer->GetActorLocation());   // a biome event's plenty (world.json events)
	Raw *= WRForestHazards::GatherScale(Gatherer, ItemId, Gatherer->GetActorLocation());   // the forest's morning-mist resin (+50%)
	Raw *= UWRSwampBody::GatherMult(Gatherer, ItemId);   // a tame Bogsnout within 15 m: bloodmoss x2 (creatures.json gatherBoost)
	if (bOre) Raw *= 1.f + UWRLifeSkillsComponent::StatFor(Gatherer, TEXT("miningYield"));
	if (bWood) Raw *= 1.f + UWRLifeSkillsComponent::StatFor(Gatherer, TEXT("woodYield")) + UWRLifeSkillsComponent::StatFor(Gatherer, TEXT("woodExtra"));
	if (!bOre && !bWood) Raw *= 1.f + UWRLifeSkillsComponent::StatFor(Gatherer, TEXT("herbExtra"));
	int32 Amount = FMath::FloorToInt(Raw) + (FMath::FRand() < FMath::Frac(Raw) ? 1 : 0);
	if (bOre && ItemId != TEXT("stone") && FMath::FRand() < UWRLifeSkillsComponent::StatFor(Gatherer, TEXT("doubleOre")))
	{
		Amount *= 2;
	}
	if (!Skill.IsNone())
	{
		UWRLifeSkillsComponent::Award(Gatherer, Skill, bOre ? TEXT("mine") : TEXT("chop"), 4.f);
	}
	const int32 Left = Inventory->AddItem(ItemId, Amount);
	if (ItemId == TEXT("berries") && FMath::FRand() < 0.35f)
	{
		Inventory->AddItem(TEXT("seeds"), 1);
	}
	const int32 Got = Amount - Left;
	// Flint in the stone (Aaron 11-16, r-flint: "occasionally getting a stack along with the stone you mine"): now and
	// then a nodule of flint comes away with the stone, its own stack (gather.flint: chance a hit, more with a pick in
	// hand, a heavy blow's x heavyMult; never from rock that is all ice). Its own line and a sharper click.
	int32 Flint = 0;
	if (ItemId == TEXT("stone") && Got > 0)
	{
		const FWRTuning& T = FWRTuning::Get();
		bool bExcluded = false;
		TArray<FString> Never;
		T.Str(TEXT("gather.flint.never"), TEXT("ice_rock")).ParseIntoArrayWS(Never);
		for (const FString& N : Never) bExcluded |= !N.IsEmpty() && Source.StartsWith(N);
		float Chance = T.Num(TEXT("gather.flint.chance"), 0.15f) * (bHeavy ? T.Num(TEXT("gather.flint.heavyMult"), 1.5f) : 1.f);
		if (Tool && Tool->Kind == TEXT("pick")) Chance *= T.Num(TEXT("gather.flint.pickMult"), 1.4f);
		if (!bExcluded && FMath::FRand() < Chance)
		{
			const int32 Lo = FMath::Max(1, FMath::RoundToInt(T.Num(TEXT("gather.flint.min"), 1.f)));
			const int32 Hi = FMath::Max(Lo, FMath::RoundToInt(T.Num(TEXT("gather.flint.max"), 3.f)));
			const int32 Want = FMath::RandRange(Lo, Hi);
			Flint = Want - Inventory->AddItem(TEXT("flint"), Want);
			if (Flint > 0) WRSound::PlayAt(Gatherer, TEXT("gather.flint"), Gatherer->GetActorLocation() + Gatherer->GetActorForwardVector() * 80.f);
		}
	}
	const FName HeldId = Held.ItemId;
	const float HeldBefore = Held.Durability;
	if (AWRPlayerController* PC = Cast<AWRPlayerController>(Gatherer->GetController()))
	{
		const FWRItemDef* Def = FWRItemRegistry::Get().Find(ItemId);
		const FWRItemDef* ToolDef = Tool ? FWRItemRegistry::Get().Find(Tool->ItemId) : nullptr;
		const FWRItemDef* BrokenDef = bBrokenTool ? FWRItemRegistry::Get().Find(HeldId) : nullptr;
		const FString Why = ToolDef ? FString::Printf(TEXT("  (%s)"), *ToolDef->Name)
			: BrokenDef ? FString::Printf(TEXT("  (%s broken: repair it)"), *BrokenDef->Name) : FString();
		PC->ClientNotify(Got <= 0 ? FString(TEXT("Your bag is full")) : FString::Printf(TEXT("+%d %s%s"), Got, Def ? *Def->Name : *ItemId.ToString(), *Why));
		if (Flint > 0)
		{
			const FWRItemDef* FlintDef = FWRItemRegistry::Get().Find(TEXT("flint"));
			PC->ClientNotify(FString::Printf(TEXT("+%d %s"), Flint, FlintDef ? *FlintDef->Name : TEXT("Flint")));
		}
	}
	// The swing wears what's in hand (after the notice, so "it broke" comes second).
	if (Got > 0 && !bByHand)
	{
		WearHeld(Gatherer, Tool != nullptr);
	}
	UE_LOG(LogWildreach, Log, TEXT("GATHER %s got %d %s from %s, tool %s, held %s %.0f%s"), *Gatherer->GetName(), Got, *ItemId.ToString(), *Source,
		Tool ? *Tool->ItemId.ToString() : TEXT("none"), HeldId.IsNone() ? TEXT("nothing") : *HeldId.ToString(), HeldBefore, Flint > 0 ? *FString::Printf(TEXT(", +%d flint"), Flint) : TEXT(""));
	return Got;
}

// ---------------------------------------------------------------- resource node

AWRResourceNode::AWRResourceNode()
{
	bReplicates = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (Cone.Succeeded()) Mesh->SetStaticMesh(Cone.Object);
	if (ShapeMaterial.Succeeded()) Mesh->SetMaterial(0, ShapeMaterial.Object);
}

void AWRResourceNode::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWRResourceNode, ItemId);
	DOREPLIFETIME(AWRResourceNode, bDepleted);
}

void AWRResourceNode::BeginPlay()
{
	Super::BeginPlay();
	HitsLeft = Hits;
	OnRep_Look();
}

void AWRResourceNode::OnRep_Look()
{
	// Each item's look (a tree, a boulder, an ore boulder, sulfur crystals, a lichen rock, a berry bush, a fibre plant)
	// over the node's mesh, which becomes its hidden collider (WRResourceLook.cpp).
	// (once per item: on a client the first ItemId's OnRep and then BeginPlay both built it, the second under the first's
	// component names, and the engine waited on the render thread to replace each: "Gamethread hitch waiting for resource
	// cleanup", up to 10 ms a node, 120 a run, 12-07)
	if (!ItemId.IsNone() && ItemId == LookBuiltFor) return;
	LookBuiltFor = ItemId;
	WRResourceLook::Apply(this, Mesh);
}

void AWRResourceNode::OnRep_Depleted()
{
	SetActorHiddenInGame(bDepleted);
	SetActorEnableCollision(!bDepleted);
}

void AWRResourceNode::Blast(AWRCharacterBase* By, const FString& Placer, float YieldMult)
{
	if (!HasAuthority() || bDepleted)
	{
		return;
	}
	const int32 Count = FMath::Max(1, FMath::RoundToInt(FMath::Max(1, HitsLeft) * PerHit * FMath::Max(1.f, YieldMult) * WRTune(TEXT("server.gatherMultiplier"), 1.f)));
	TArray<FWRItemStack> Heap;
	FWRItemStack Ore = FWRInventoryRules::MakeInstance(ItemId);
	Ore.Count = Count;
	Heap.Add(Ore);
	if (ItemId.ToString().EndsWith(TEXT("_ore")) && FMath::FRand() < GemChance * 3.f)
	{
		static const FName Gems[] = { TEXT("gem_ruby"), TEXT("gem_topaz"), TEXT("gem_onyx") };
		Heap.Add(FWRInventoryRules::MakeInstance(Gems[FMath::RandRange(0, 2)]));
	}
	FVector Origin, Extent;
	GetActorBounds(false, Origin, Extent);
	if (AWRLootBag* Bag = AWRLootBag::Spill(GetWorld(), FVector(Origin.X, Origin.Y, GetActorLocation().Z + 20.f), Placer, Heap))
	{
		Bag->bOwnerOnly = false;   // loose ore on the ground: whoever picks it up
	}
	WRFx::Broadcast(this, TEXT("gather.stone"), Origin, FRotator::ZeroRotator, 2.5f, NAME_None);
	UE_LOG(LogWildreach, Log, TEXT("GATHER %s blasted by %s: %d %s"), *GetName(), *Placer, Count, *ItemId.ToString());
	HitsLeft = 0;
	bDepleted = true;
	OnRep_Depleted();
	GetWorldTimerManager().SetTimer(RespawnTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		bDepleted = false;
		HitsLeft = Hits;
		OnRep_Depleted();
	}), RespawnSeconds, false);
}

void AWRResourceNode::RegrowNow()
{
	if (!HasAuthority()) return;
	GetWorldTimerManager().ClearTimer(RespawnTimer);
	bDepleted = false;
	HitsLeft = Hits;
	OnRep_Depleted();
	ForceNetUpdate();
}

void AWRResourceNode::Harvest(AWRCharacterBase* Gatherer, bool bHeavy)
{
	if (!HasAuthority() || bDepleted || !Gatherer)
	{
		return;
	}
	UWRInventoryComponent* Inventory = UWRInventoryComponent::FindFor(Gatherer);
	if (!Inventory)
	{
		return;
	}
	// A land's own rule for its node (the forest's heartwood wants an axe, its thorns a blade: WRForestWorld).
	if (CanHarvest && !CanHarvest(Gatherer))
	{
		return;
	}
	// Vein breaker / Clean cut (life-skill perks): a vein or tree down to its last third gives the rest in this blow.
	const bool bWoodNode = ItemId == TEXT("wood");
	const float Break = UWRLifeSkillsComponent::StatFor(Gatherer, bWoodNode ? TEXT("treeBreak") : TEXT("veinBreak"));
	int32 Blows = 1;
	if (Break > 0.f && HitsLeft > 1 && HitsLeft <= FMath::Max(1, FMath::RoundToInt(Hits * Break)))
	{
		Blows = HitsLeft;
		HitsLeft = 1;
	}
	if (Divert) Divert(Gatherer, bHeavy);
	else FWRGathering::Gather(Gatherer, ItemId, PerHit * Blows * (YieldScale ? FMath::Max(0.f, YieldScale(Gatherer)) : 1.f), bHeavy, FString::Printf(TEXT("%s (%d hits left%s)"), *GetName(), HitsLeft - 1, Blows > 1 ? TEXT(", broke all at once") : TEXT("")));
	if (OnHarvested)
	{
		OnHarvested(Gatherer);
	}
	{
		// Wood chips, stone (and ore) chips with dust, or plant bits, toward the gatherer.
		const FName Kind = FWRGathering::ToolKindFor(ItemId);
		const FName Effect = Kind == TEXT("hatchet") ? TEXT("gather.wood") : Kind == TEXT("pick") ? TEXT("gather.stone") : TEXT("gather.fiber");
		const FVector Toward = (Gatherer->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		FVector Origin, Extent;
		GetActorBounds(false, Origin, Extent);
		const FVector At = Origin + Toward * FMath::Min(Extent.X, Extent.Y) * 0.8f;
		WRFx::Broadcast(this, Effect, At, Toward.Rotation(), HitsLeft <= 1 ? 1.8f : (bHeavy ? 1.3f : 1.f), Effect);
	}
	// Ore veins sometimes give up a gem (Crafting tab: gems come from mines and caves).
	if (ItemId.ToString().EndsWith(TEXT("_ore")) && FMath::FRand() < GemChance + UWRLifeSkillsComponent::StatFor(Gatherer, TEXT("gemChance")))
	{
		static const FName Gems[] = { TEXT("gem_ruby"), TEXT("gem_topaz"), TEXT("gem_onyx") };
		Inventory->AddItem(Gems[FMath::RandRange(0, 2)], 1);
	}

	// A drilled vein never runs out (cooks/build-machinery.md 2.3): hand mining it takes its share and it stays.
	if (bDrilled && HitsLeft <= 1)
	{
		HitsLeft = Hits + 1;
	}
	// The Wasteland's own (WRVoidWorld): ring voidglass counts for Maren's quest; a pulled mandrake screams.
	WRVoidWorld::Harvested(this, Gatherer, HitsLeft <= 1);
	if (--HitsLeft <= 0)
	{
		bDepleted = true;
		OnRep_Depleted();
		GetWorldTimerManager().SetTimer(RespawnTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			bDepleted = false;
			HitsLeft = Hits;
			OnRep_Depleted();
		}), RespawnSeconds * FMath::Max(0.1f, 1.f + (bWoodNode ? 0.f : UWRLifeSkillsComponent::StatFor(Gatherer, TEXT("veinRespawn")))), false);  // Rich veins
	}
}
