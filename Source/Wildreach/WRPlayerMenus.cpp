// AWRPlayerController: interaction, crafting and inventory menus, and the gameplay commands they send.
// Menus are client-side state drawn by AWRHUD; every action is a server command validated there.

#include "WRCraftWork.h"
#include "WRStronghold.h"
#include "WRDeeds.h"
#include "WRSiege.h"
#include "WRSporePath.h"
#include "WRWarHall.h"
#include "WRLandThings.h"
#include "WRPlayerController.h"
#include "WRAccess.h"
#include "WRCrystalCreatures.h"
#include "WROceanCreatures.h"
#include "WRDesertCreatures.h"
#include "WRRaiding.h"
#include "WRPortals.h"
#include "WRMachine.h"
#include "WRArtifacts.h"
#include "WRWorldSystems.h"
#include "WRTaming.h"
#include "WRSwampCreatures.h"
#include "WRForestCreatures.h"
#include "WRSurvival.h"
#include "WRFarm.h"
#include "WRSound.h"
#include "Wildreach.h"
#include "WRCharacterBase.h"
#include "WRGameplayTags.h"
#include "WRAltar.h"
#include "WRBoss.h"
#include "WRBuilding.h"
#include "WRCrafting.h"
#include "WRCreature.h"
#include "WRLifeSkills.h"
#include "WRAbilities.h"
#include "WRCharacter.h"
#include "WRPathComponent.h"
#include "WRPathTypes.h"
#include "WRSocial.h"
#include "WRInventory.h"
#include "WRPlayerState.h"
#include "WRTuning.h"
#include "WRPlayerUI.h"
#include "WRWater.h"
#include "EngineUtils.h"

template <typename T>
static T* FindNearby(const UWorld* World, const APawn* Pawn, float Range)
{
	if (!Pawn)
	{
		return nullptr;
	}
	T* Best = nullptr;
	float BestDist = Range;
	for (TActorIterator<T> It(World); It; ++It)
	{
		const float D = FVector::Dist2D(It->GetActorLocation(), Pawn->GetActorLocation());
		if (D < BestDist)
		{
			BestDist = D;
			Best = *It;
		}
	}
	return Best;
}

AWRStation* AWRPlayerController::FindNearbyStation() const { return FindNearby<AWRStation>(GetWorld(), GetPawn(), AWRStation::UseRange); }
AWRHearth* AWRPlayerController::FindNearbyHearth() const { return FindNearby<AWRHearth>(GetWorld(), GetPawn(), AWRStation::UseRange); }

AWRCreature* AWRPlayerController::FindNearbyCreature(bool bOwnTame, float Range) const
{
	const APawn* Me = GetPawn();
	const FString Who = PlayerState ? PlayerState->GetPlayerName() : FString();
	AWRCreature* Best = nullptr;
	float BestDist = Range;
	for (TActorIterator<AWRCreature> It(GetWorld()); Me && It; ++It)
	{
		if (*It == Me || !It->IsAlive() || It->IsA<AWRTrainingDummy>() || (It->TamedBy == Who) != bOwnTame || (!bOwnTame && It->IsTamed()))
		{
			continue;
		}
		const float D = FVector::Dist2D(It->GetActorLocation(), Me->GetActorLocation()) - It->GetSimpleCollisionRadius();
		if (D < BestDist)
		{
			BestDist = D;
			Best = *It;
		}
	}
	return Best;
}

void AWRPlayerController::WRCraft(FName Recipe, FName Element) { ServerCommand(FString::Printf(TEXT("craft %s %s"), *Recipe.ToString(), Element.IsNone() ? TEXT("none") : *Element.ToString())); }
void AWRPlayerController::WRUseSlot(int32 Slot) { ServerCommand(FString::Printf(TEXT("slot %d"), Slot)); }
void AWRPlayerController::WRRepair(FName Slot) { ServerCommand(FString::Printf(TEXT("repair %s"), *Slot.ToString())); }
void AWRPlayerController::WRUpgrade(FName Slot) { ServerCommand(FString::Printf(TEXT("upgrade %s"), *Slot.ToString())); }
void AWRPlayerController::WRUnequip(FName Slot) { ServerCommand(FString::Printf(TEXT("unequip %s"), *Slot.ToString())); }
void AWRPlayerController::WREquip(FName Item) { ServerCommand(FString::Printf(TEXT("equip %s"), *Item.ToString())); }
void AWRPlayerController::WRGoTo(FName What, FName Extra) { ServerCommand(FString::Printf(TEXT("goto %s %s"), *What.ToString(), Extra.IsNone() ? TEXT("") : *Extra.ToString())); }
void AWRPlayerController::WRTame(FName Order) { ServerCommand(FString::Printf(TEXT("tame %s"), *Order.ToString())); }
void AWRPlayerController::WRTameAll(FName Order) { ServerCommand(FString::Printf(TEXT("tameall %s"), *Order.ToString())); }
void AWRPlayerController::WRDismount() { ServerCommand(TEXT("dismount")); }
void AWRPlayerController::WRTorpor(float Amount) { ServerCommand(FString::Printf(TEXT("torpor %.0f"), Amount)); }
void AWRPlayerController::WRTameStat() { ServerCommand(TEXT("tamestat")); }
void AWRPlayerController::WRTameGive(FName Item) { ServerCommand(FString::Printf(TEXT("tamegive %s"), *Item.ToString())); }
void AWRPlayerController::WRNarcotic() { ServerCommand(TEXT("tamenarcotic")); }
void AWRPlayerController::WRCmd(const FString& Command) { ServerCommand(Command); }
void AWRPlayerController::WRBossDmg(float Amount, FName Element) { ServerCommand(FString::Printf(TEXT("bossdmg %.0f %s"), Amount, Element.IsNone() ? TEXT("none") : *Element.ToString())); }
void AWRPlayerController::WRBossDmgPct(float Percent, FName Element) { ServerCommand(FString::Printf(TEXT("bossdmg %.1f%% %s"), Percent, Element.IsNone() ? TEXT("none") : *Element.ToString())); }
void AWRPlayerController::WRClan(const FString& Action, const FString& Name) { ServerCommand(FString::Printf(TEXT("clan %s %s"), *Action, *Name)); }
void AWRPlayerController::WRPerk(FName Skill, int32 TierLevel, int32 Option) { ServerCommand(FString::Printf(TEXT("perk %s %d %d"), *Skill.ToString(), TierLevel, Option)); }
void AWRPlayerController::WRSkill(FName Skill, int32 Level) { ServerCommand(FString::Printf(TEXT("skill %s %d"), *Skill.ToString(), Level)); }
void AWRPlayerController::WRSkillXP(FName Skill, int32 XP) { ServerCommand(FString::Printf(TEXT("skillxp %s %d"), *Skill.ToString(), XP)); }
void AWRPlayerController::WRHitPlayer(const FString& Name, float Damage) { ServerCommand(FString::Printf(TEXT("hitplayer %s %.0f"), *Name, Damage)); }
void AWRPlayerController::WRHazard() { ServerCommand(TEXT("hazard")); }
void AWRPlayerController::WRSay(const FString& Message) { ServerChat(Message); }
void AWRPlayerController::WRMap() { ToggleMap(); }

void AWRPlayerController::ToggleMap()
{
	// The new UI's journal has a map tab; the old HUD draws a list of places.
	if (UI && FWRScreens::Find(TEXT("journal")))
	{
		OpenJournal(EWRMenu::Map);
		return;
	}
	bShowMap = !bShowMap;
}
void AWRPlayerController::WRLearn(FName Path, FName Node) { ServerCommand(FString::Printf(TEXT("learn %s %s"), *Path.ToString(), *Node.ToString())); }
void AWRPlayerController::WRCast(int32 Slot)
{
	if (AWRCharacter* Survivor = Cast<AWRCharacter>(GetPawn()))
	{
		const EWRAbilityInput Input = static_cast<EWRAbilityInput>(static_cast<int32>(EWRAbilityInput::Slot1) + FMath::Clamp(Slot, 1, 8) - 1);
		Survivor->PressAbilityInput(Input);
		Survivor->ReleaseAbilityInput(Input);
	}
}
void AWRPlayerController::WRSkillStat(FName Stat) { ServerCommand(FString::Printf(TEXT("skillstat %s"), *Stat.ToString())); }

void AWRPlayerController::TogglePaths()
{
	Menu = Menu == EWRMenu::Paths ? EWRMenu::None : EWRMenu::Paths;
	MenuIndex = 0;
}

void AWRPlayerController::ToggleSkills()
{
	Menu = Menu == EWRMenu::Skills ? EWRMenu::None : EWRMenu::Skills;
	MenuIndex = 0;
}

void AWRPlayerController::ToggleClan()
{
	if (!UI) { ServerCommand(TEXT("clan info")); return; }   // the old HUD: what your clan is, as a notice
	OpenJournal(EWRMenu::Clan);
}

void AWRPlayerController::ToggleQuests()
{
	if (!UI) return;
	OpenJournal(EWRMenu::Quests);
}

void AWRPlayerController::ToggleArtifacts()
{
	if (!UI) return;
	OpenJournal(EWRMenu::Artifacts);
}

void AWRPlayerController::ToggleDeeds()
{
	if (!UI) return;
	OpenJournal(EWRMenu::Deeds);
}

void AWRPlayerController::WRArtifacts(int32 bOn) { ServerCommand(FString::Printf(TEXT("artifacts %d"), bOn)); }

void AWRPlayerController::WRMenu(FName Which, int32 Select)
{
	if (Which == TEXT("confirm"))
	{
		MenuConfirm();
		return;
	}
	if (Which == TEXT("map"))
	{
		ToggleMap();
		return;
	}
	MenuClose();
	if (Which == TEXT("inventory")) ToggleInventory();
	else if (Which == TEXT("build")) ToggleBuildMenu();
	else if (Which == TEXT("skills")) ToggleSkills();
	else if (Which == TEXT("paths")) TogglePaths();
	else if (Which == TEXT("crafting")) OpenJournal(EWRMenu::Craft);
	else if (Which == TEXT("settings")) OpenJournal(EWRMenu::Settings);
	else if (Which == TEXT("hearth")) OpenJournal(EWRMenu::Hearth);
	else if (Which == TEXT("clan")) OpenJournal(EWRMenu::Clan);
	else if (Which == TEXT("quests")) OpenJournal(EWRMenu::Quests);
	else if (Which == TEXT("artifacts")) OpenJournal(EWRMenu::Artifacts);
	else if (Which == TEXT("deeds")) OpenJournal(EWRMenu::Deeds);
#if WITH_EDITOR
	else if (Which == TEXT("god")) OpenJournal(EWRMenu::God);   // the layout shots (editor runs only: testers open it with their key)
#endif
	MenuIndex = FMath::Clamp(Select, 0, FMath::Max(0, BuildMenuEntries().Num() - 1));
}

void AWRPlayerController::WRInteract()
{
	if (Menu != EWRMenu::None)
	{
		MenuClose();
		return;
	}
	// A laid egg at your feet comes first (its mother stands over it): E takes it (cooks/build-taming.md 2.6).
	if (FindNearby<AWRLaidEgg>(GetWorld(), GetPawn(), 300.f))
	{
		ServerCommand(TEXT("interact"));
		return;
	}
	// A shrine, a path master, a merchant, a summoning stone, a message, a cache (WRWorldSystems): its screen or its act.
	if (UI && WRWorld::ClientInteract(this))
	{
		return;
	}
	// A portal (its card), or a thing in a fold: a door's stone, a chest, a trap's block, a puzzle's part (WRPortals).
	if (UI && WRPortals::ClientInteract(this))
	{
		return;
	}
	// The endgame: a war-hall's gate (its card), a record tablet (its board), a boss altar (its pages: path, Return,
	// Forge soul), a monument's plaque (WRWarHall, WRDeeds).
	if (UI && (WRWarHall::ClientInteract(this) || WRDeeds::ClientInteract(this)))
	{
		return;
	}
	// A runtime land's things: the Grey Crossing's boats, the Descent lift, the Null Gate's winch (WRLandThings).
	if (WRLandThings::ClientInteract(this))
	{
		return;
	}
	// A siege engine's post: take it, or step off the one you're on (WRSiege).
	if (FWRSiege::ClientInteract(this))
	{
		return;
	}
	AWRCreature* Tame = FindNearbyCreature(true);
	AWRCreature* Wild = FindNearbyCreature(false, 400.f);
	const auto DistTo = [this](const AActor* A) { return FVector::Dist2D(A->GetActorLocation(), GetPawn()->GetActorLocation()); };
	if (Tame && (!Wild || DistTo(Tame) < DistTo(Wild)))
	{
		Menu = EWRMenu::Tame;
		MenuCreature = Tame;
		MenuIndex = 0;
		return;
	}
	const FWRCreatureDef* WildDef = Wild ? Wild->GetDef() : nullptr;
	// A knocked-out Murkjaw and a Blood walker: E is the blood rite first (the server runs it through Feed), then the
	// taming menu once it's done (WRSwampCreatures).
	if (FString RiteVerb; Wild && Wild->IsUnconscious() && FWRSwampAI::RitePrompt(Wild, GetPawn(), RiteVerb))
	{
		ServerCommand(TEXT("interact"));
		return;
	}
	// A Mossmaul open to the Nature path's calm (WRForestCreatures): E held is the hand on its moss (the server runs it
	// through Feed; letting go early sends "world fpathtame", a tap feeds it as usual).
	if (FString CalmVerb; Wild && FWRForestAI::PathTamePrompt(Wild, GetPawn(), CalmVerb))
	{
		ServerCommand(TEXT("interact"));
		return;
	}
	// A Sporestalker open to the Spore path's calm (WRSporePath): the same held E ("world spathtame" on release).
	if (FString CalmVerb; Wild && WRSporePath::PathTamePrompt(Wild, GetPawn(), CalmVerb))
	{
		ServerCommand(TEXT("interact"));
		return;
	}
	// A Prismback open to the Arcane path's ward (WRCrystalCreatures): the same held E ("world cpathtame" on release).
	if (FString WardVerb; Wild && FWRCrystalAI::PathTamePrompt(Wild, GetPawn(), WardVerb))
	{
		ServerCommand(TEXT("interact"));
		return;
	}
	// A Reefjaw open to the Tide path's calm, a sleeping Wavecharger's pouch (WROceanCreatures): held E too.
	if (FString OceanVerb; Wild && (FWROceanAI::PathTamePrompt(Wild, GetPawn(), OceanVerb) || FWROceanAI::EggPrompt(Wild, GetPawn(), OceanVerb) || FWRDesertAI::SqueezePrompt(Wild, GetPawn(), OceanVerb)))
	{
		ServerCommand(TEXT("interact"));
		return;
	}
	if (WildDef && Wild->IsUnconscious() && WildDef->CanTameBy(TEXT("knockout_feed")))
	{
		Menu = EWRMenu::Taming;
		MenuCreature = Wild;
		MenuIndex = 0;
		return;
	}
	// The nearer of a door / chest / bed / crop / claim and a station, like the prompt (a workbench in a small hut
	// mustn't steal the door).
	AActor* Use = FindUseTarget();
	if (Wild && Use && DistTo(Wild) < DistTo(Use))
	{
		Use = nullptr;  // the creature in front of you (feed it), not the bench behind it
	}
	if (AWRBuildPiece* Piece = Cast<AWRBuildPiece>(Use))
	{
		const FWRPieceDef* Def = Piece->GetDef();
		if (UI && Def && Def->bLockable && !Piece->SeemsOpenable(this))
		{
			// Locked, and not to you: its keypad, to enter the code (the right one opens it).
			OpenDoorKeypad(Piece);
			return;
		}
		if (UI && Def && Def->Kind == TEXT("stable") && Piece->SeemsShared(this))
		{
			// A stable: your tames in its stalls and near it (cooks/cookpass-taming.md 3.9).
			Menu = EWRMenu::Stable;
			MenuPiece = Piece;
			MenuIndex = 0;
			return;
		}
		if (UI && Def && Def->Kind == TEXT("incubator") && Piece->SeemsShared(this))
		{
			// An incubator: its egg and its fuel (cooks/build-taming.md 2.6).
			Menu = EWRMenu::Incubator;
			MenuPiece = Piece;
			MenuIndex = 0;
			return;
		}
		if (Def && FWRMachines::IsMachine(*Def))
		{
			// A machine: its screen (power, what's in it, its switches). Someone else's shows its state only.
			Menu = EWRMenu::Machine;
			MenuPiece = Piece;
			MenuIndex = 0;
			return;
		}
		if (Def && (Def->Kind == TEXT("chest") || Def->Kind == TEXT("totem")))
		{
			// In a fight with a player (the combat tag, combat.md 2.20): no reaching into shared storage.
			const AWRCharacterBase* Me = Cast<AWRCharacterBase>(GetPawn());
			const APlayerState* MyPS = GetPlayerState<APlayerState>();
			// A stronghold's war chest is barred until its keep is breached (WRStronghold).
			if (FWRStrongholds::IsBarredChest(Piece))
			{
				ShowLocalNotice(FString::Printf(TEXT("Barred: %s's war chest opens once its keep is breached or its warlord falls"), *FWRStrongholds::DisplayName(Piece->OwnerName)));
				return;
			}
			if (Me && Me->HasTag(WRTags::State_CombatTagged) && MyPS && Piece->OwnerName != MyPS->GetPlayerName())
			{
				ShowLocalNotice(TEXT("In combat: not now"));
				return;
			}
			Menu = Def->Kind == TEXT("chest") ? EWRMenu::Chest : EWRMenu::Claim;
			MenuPiece = Piece;
			MenuIndex = 0;
			return;
		}
	}
	else if (AWRStation* Station = Cast<AWRStation>(Use))
	{
		// A cooking pot or an oven (a campfire with Camp chef) opens the Cook screen: ingredients in, find dishes.
		Menu = UI && FWRScreens::Find(TEXT("cook")) && FWRFarm::IsCookStation(Station->StationType, GetPawn()) ? EWRMenu::Cook : EWRMenu::Craft;
		MenuStation = Station;
		MenuIndex = 0;
		// Your order first in its queue: the hero goes to work it (cooks/cookpass-crafting.md 3.3).
		const APlayerState* MinePS = GetPlayerState<APlayerState>();
		if (MinePS && Station->Queue.Num() > 0 && Station->Queue[0].Owner == MinePS->GetPlayerName() && FWRCraftWork::KindFor(Station->StationType) != EWRWork::None)
		{
			ServerCommand(TEXT("workat"));
		}
		return;
	}
	// The Hearth has its own screen in the new UI (feeding it cores is a button there). Its own piece is the usable
	// piece nearest to it, so only another one (a door, a chest) closer than that keeps E on that one.
	const AWRBuildPiece* NearPiece = FindNearbyPiece(350.f, true);
	const FWRPieceDef* NearDef = NearPiece ? NearPiece->GetDef() : nullptr;
	if (UI && FWRScreens::Find(TEXT("hearth")) && FindNearbyHearth() && (!NearPiece || (NearDef && NearDef->Kind == TEXT("hearth"))))
	{
		Menu = EWRMenu::Hearth;
		MenuIndex = 0;
		return;
	}
	ServerCommand(TEXT("interact"));
}

AActor* AWRPlayerController::FindUseTarget() const
{
	const APawn* Me = GetPawn();
	AWRBuildPiece* Piece = FindNearbyPiece(350.f, true);
	AWRStation* Station = FindNearbyStation();
	if (!Me || !Piece || !Station)
	{
		return Piece ? static_cast<AActor*>(Piece) : static_cast<AActor*>(Station);
	}
	const float ToPiece = FVector::Dist2D(Piece->GetActorLocation(), Me->GetActorLocation());
	return ToPiece <= FVector::Dist2D(Station->GetActorLocation(), Me->GetActorLocation()) ? static_cast<AActor*>(Piece) : static_cast<AActor*>(Station);
}

void AWRPlayerController::ToggleInventory()
{
	Menu = Menu == EWRMenu::Inventory ? EWRMenu::None : EWRMenu::Inventory;
	MenuIndex = 0;
}

void AWRPlayerController::MenuClose()
{
	Menu = EWRMenu::None;
	MenuStation = nullptr;
}

void AWRPlayerController::MenuUp()
{
	if (Menu != EWRMenu::None)
	{
		const int32 N = FMath::Max(1, BuildMenuEntries().Num());
		MenuIndex = (MenuIndex + N - 1) % N;
	}
}

void AWRPlayerController::MenuDown()
{
	if (Menu != EWRMenu::None)
	{
		MenuIndex = (MenuIndex + 1) % FMath::Max(1, BuildMenuEntries().Num());
	}
}

void AWRPlayerController::CycleInfuse()
{
	if (Menu == EWRMenu::Craft)
	{
		MenuElement = MenuElement.IsNone() ? FName(TEXT("fire")) : MenuElement == TEXT("fire") ? FName(TEXT("frost")) : NAME_None;
	}
}

void AWRPlayerController::MenuConfirmKey()
{
	// With Crafting open, Enter also ran the hidden text menu's line under it and crafted the station's first recipe.
	// Bots confirm through WRMenu confirm, which still goes straight to MenuConfirm.
	if (UI.IsValid() && UI->IsScreenOpen())
	{
		return;
	}
	MenuConfirm();
}

void AWRPlayerController::MenuConfirm()
{
	const TArray<FWRMenuEntry> Entries = BuildMenuEntries();
	if (Menu != EWRMenu::None && Entries.IsValidIndex(MenuIndex) && !Entries[MenuIndex].Command.IsEmpty())
	{
		const FString& Command = Entries[MenuIndex].Command;
		if (Command.StartsWith(TEXT("build ")))
		{
			StartPlacing(FName(*Command.RightChop(6)));
		}
		else
		{
			ServerCommand(Command);
			if (Menu == EWRMenu::Tame)
			{
				MenuClose();
			}
		}
	}
}

FString AWRPlayerController::GetMenuTitle() const
{
	if (Menu == EWRMenu::Inventory)
	{
		return TEXT("Inventory  (Up/Down, Enter = use / equip / socket, I = close)");
	}
	if (Menu == EWRMenu::Build)
	{
		return TEXT("Build & craft  (Enter = craft a tool / pick a piece, then LMB place, R rotate, RMB/B cancel)");
	}
	if (Menu == EWRMenu::Chest)
	{
		return TEXT("Chest  (Enter = take / store, E = close)");
	}
	if (Menu == EWRMenu::Claim)
	{
		return TEXT("Land claim  (E = close)");
	}
	if (Menu == EWRMenu::Machine)
	{
		const AWRBuildPiece* Piece = MenuPiece.Get();
		return FString::Printf(TEXT("%s  (Enter = do it, E = close)"), Piece && Piece->GetDef() ? *Piece->GetDef()->Name : TEXT("Machine"));
	}
	if (Menu == EWRMenu::Paths)
	{
		return TEXT("Paths  (Up/Down, Enter = learn a node, P = close; new abilities fill your 1-8 slots)");
	}
	if (Menu == EWRMenu::Skills)
	{
		return TEXT("Life skills  (Up/Down, Enter = choose a perk when one is waiting, K = close)");
	}
	if (Menu == EWRMenu::Tame)
	{
		const AWRCreature* Tame = MenuCreature.Get();
		return FString::Printf(TEXT("%s  (Enter = order, E = close)"), Tame ? *Tame->GetDisplayLabel() : TEXT("Tame"));
	}
	if (Menu == EWRMenu::Taming)
	{
		const AWRCreature* Wild = MenuCreature.Get();
		return FString::Printf(TEXT("Taming %s  (Enter = give, E = close)"), Wild ? *Wild->GetDisplayLabel() : TEXT(""));
	}
	if (const AWRStation* Station = MenuStation.Get())
	{
		return FString::Printf(TEXT("%s  (Up/Down, Enter = craft, F = infuse: %s, E = close)"), *Station->GetDisplayName(),
			MenuElement.IsNone() ? TEXT("none") : *MenuElement.ToString());
	}
	return FString();
}

TArray<FWRMenuEntry> AWRPlayerController::BuildMenuEntries() const
{
	TArray<FWRMenuEntry> Out;
	const AWRPlayerState* PS = GetPlayerState<AWRPlayerState>();
	const UWRInventoryComponent* Inv = PS ? PS->GetInventory() : nullptr;
	if (!Inv)
	{
		return Out;
	}

	const auto GearLabel = [](const FWRItemStack& S)
	{
		const FWRItemDef* Def = S.IsEmpty() ? nullptr : FWRItemRegistry::Get().Find(S.ItemId);
		if (!Def) return FString(TEXT("-"));
		return FString::Printf(TEXT("%s %s%s  dur %.0f/%.0f%s%s"), FWRItemStack::QualityName(S.Quality), *Def->Name,
			S.Upgrade > 0 ? *FString::Printf(TEXT(" +%d"), S.Upgrade) : TEXT(""), S.Durability, Def->MaxDurability,
			S.Element.IsNone() ? TEXT("") : *FString::Printf(TEXT("  [%s]"), *S.Element.ToString()),
			S.Sockets.Num() > 0 ? *FString::Printf(TEXT("  gems %d/%d"), S.Sockets.Num(), FWRItemStack::SocketCount(S.Quality)) : TEXT(""));
	};

	if (Menu == EWRMenu::Inventory)
	{
		Out.Add({ FString::Printf(TEXT("Weapon: %s"), *GearLabel(Inv->GetEquipped(EWREquipSlot::Weapon))), TEXT("unequip weapon") });
		for (const EWREquipSlot Slot : { EWREquipSlot::Head, EWREquipSlot::Armor, EWREquipSlot::Hands, EWREquipSlot::Legs, EWREquipSlot::Talisman, EWREquipSlot::Ring, EWREquipSlot::Ring2 })
		{
			Out.Add({ FString::Printf(TEXT("%s:  %s"), *WRGearSlots::Label(Slot).ToString(), *GearLabel(Inv->GetEquipped(Slot))), FString::Printf(TEXT("unequip %s"), WRGearSlots::Word(Slot)) });
		}
		Out.Add({ FString::Printf(TEXT("Ranged: %s"), *GearLabel(Inv->GetEquipped(EWREquipSlot::Ranged))), TEXT("unequip ranged") });
		const TArray<FWRItemStack>& Slots = Inv->GetSlots();
		for (int32 i = 0; i < Slots.Num(); ++i)
		{
			if (Slots[i].IsEmpty())
			{
				continue;
			}
			const FWRItemDef* Def = FWRItemRegistry::Get().Find(Slots[i].ItemId);
			const FString Label = Def && Def->IsEquipment() ? GearLabel(Slots[i])
				: FString::Printf(TEXT("%s x%d"), Def ? *Def->Name : *Slots[i].ItemId.ToString(), Slots[i].Count);
			Out.Add({ Label, FString::Printf(TEXT("slot %d"), i) });
		}
		return Out;
	}

	if (Menu == EWRMenu::Build)
	{
		return BuildPieceMenu();
	}
	if (Menu == EWRMenu::Paths)
	{
		const UWRPathComponent* Paths = PS ? PS->GetPaths() : nullptr;
		if (!Paths)
		{
			return Out;
		}
		Out.Add({ FString::Printf(TEXT("Character level %d"), Paths->GetCharacterLevel()), FString() });
		for (const FName PathId : { Paths->GetMainPath(), Paths->GetSubPath() })
		{
			const FWRPathDef* Def = PathId.IsNone() ? nullptr : FWRPathRegistry::Get().Find(PathId);
			if (!Def)
			{
				continue;
			}
			const FWRPathProgress* Progress = Paths->GetProgress(PathId);
			const int32 Earned = Paths->GetEarned(PathId), Spent = Paths->GetSpent(PathId);
			Out.Add({ FString::Printf(TEXT("-- %s (%s): %d points to spend (%d earned) --"), *Def->Name, PathId == Paths->GetMainPath() ? TEXT("main") : TEXT("subclass"),
				Earned - Spent, Earned), FString() });
			FName Branch = NAME_None;
			for (const FWRPathNodeDef& Node : Def->Nodes)
			{
				if (Node.Branch != Branch)
				{
					Branch = Node.Branch;
					Out.Add({ FString::Printf(TEXT("  %s branch"), *Branch.ToString().Replace(TEXT("_"), TEXT(" "))), FString() });
				}
				const int32 Rank = Progress ? Progress->GetRank(Node.Id) : 0;
				const bool bAbility = Node.Kind == EWRNodeKind::Ability;
				const bool bBuilt = !bAbility || UWRAbilityRegistry::IsBuilt(PathId, Node.Id);
				FWRMenuEntry E;
				E.Label = FString::Printf(TEXT("    [%d/%d] %s  (%d pt%s%s)  %s%s"), Rank, Node.MaxRank, *Node.Name, Node.Cost, Node.Cost == 1 ? TEXT("") : TEXT("s"),
					Node.Gate > 0 ? *FString::Printf(TEXT(", needs %d in branch"), Node.Gate) : TEXT(""), *Node.Text, bBuilt ? TEXT("") : TEXT("  [not built yet]"));
				E.Command = Rank < Node.MaxRank ? FString::Printf(TEXT("learn %s %s"), *PathId.ToString(), *Node.Id.ToString()) : FString();
				E.bAvailable = Rank < Node.MaxRank && Earned - Spent >= Node.Cost;
				Out.Add(E);
			}
		}
		return Out;
	}
	if (Menu == EWRMenu::Skills)
	{
		const UWRLifeSkillsComponent* Skills = PS ? PS->GetLifeSkills() : nullptr;
		FString Group;
		for (const FWRLifeSkillDef& Def : FWRLifeSkillRegistry::Get().All())
		{
			if (Def.Group != Group)
			{
				Group = Def.Group;
				Out.Add({ FString::Printf(TEXT("-- %s --"), *Group), FString() });
			}
			const FWRSkillProgress* P = Skills ? Skills->FindProgress(Def.Id) : nullptr;
			const int32 Level = P ? P->Level : 1;
			Out.Add({ FString::Printf(TEXT("%s  %d   (%d/%d xp)   %s%s"), *Def.Name, Level, P ? P->XP : 0, FWRLifeSkillRules::XPToNext(Level),
				*Def.EveryLevelText, TEXT("")), FString() });
			for (int32 T = 0; T < 4; ++T)
			{
				const int32 TierLevel = FWRLifeSkillRegistry::TierLevels[T];
				const int8 Chosen = P && P->Perks.IsValidIndex(T) ? P->Perks[T] : -1;
				if (Level < TierLevel || !Def.Tiers.IsValidIndex(T)) break;
				for (int32 O = 0; O < Def.Tiers[T].Num(); ++O)
				{
					const FWRPerkDef& Perk = Def.Tiers[T][O];
					if ((Chosen >= 0 && Chosen != O) || (Chosen != O && !Perk.IsLive())) continue;   // perks waiting for their system aren't offered
					FWRMenuEntry E;
					E.Label = FString::Printf(TEXT("    L%d %s %s: %s"), TierLevel, Chosen == O ? TEXT("[x]") : TEXT("choose"), *Perk.Name, *Perk.Text);
					E.Command = Chosen >= 0 ? FString() : FString::Printf(TEXT("perk %s %d %d"), *Def.Id.ToString(), TierLevel, O);
					Out.Add(E);
				}
			}
		}
		return Out;
	}
	if (Menu == EWRMenu::Tame)
	{
		const AWRCreature* Tame = MenuCreature.Get();
		const FWRCreatureDef* CDef = Tame ? Tame->GetDef() : nullptr;
		if (!CDef)
		{
			return Out;
		}
		Out.Add({ FString::Printf(TEXT("%s  -  %s%s"), *CDef->Role, Tame->TameOrder == EWRTameOrder::Follow ? TEXT("following") : TEXT("staying"),
			Tame->bTameAggressive ? TEXT(", aggressive") : TEXT(", passive")), FString() });
		Out.Add({ TEXT("Follow me"), TEXT("tame follow") });
		Out.Add({ TEXT("Stay here"), TEXT("tame stay") });
		Out.Add({ Tame->bTameAggressive ? TEXT("Set passive") : TEXT("Set aggressive"), Tame->bTameAggressive ? TEXT("tame passive") : TEXT("tame aggressive") });
		if (CDef->bMount)
		{
			Out.Add({ TEXT("Ride"), TEXT("tame ride") });
		}
		Out.Add({ TEXT("Release into the wild"), TEXT("tame release") });
		return Out;
	}
	if (Menu == EWRMenu::Taming)
	{
		const AWRCreature* Wild = MenuCreature.Get();
		const FWRCreatureDef* CDef = Wild ? Wild->GetDef() : nullptr;
		if (!CDef || Wild->IsTamed() || !Wild->IsUnconscious())
		{
			Out.Add({ Wild && Wild->IsTamed() ? TEXT("Tamed!") : TEXT("It's awake"), FString() });
			return Out;
		}
		const FWRItemDef* Next = FWRItemRegistry::Get().Find(Wild->TameFoodItem);
		Out.Add({ FString::Printf(TEXT("Torpor %.0f/%.0f   tamed %.0f%%   effectiveness %.0f%%   stash: %d food"), Wild->Torpor, Wild->MaxTorpor,
			Wild->TameProgress * 100.f, Wild->TameEffectiveness * 100.f, Wild->TameFoodCount), FString() });
		Out.Add({ Wild->TameEta >= 0.f ? FString::Printf(TEXT("Tamed in ~%.0f s if it stays under"), Wild->TameEta)
			: FString::Printf(TEXT("Needs %d more %s"), Wild->TameFoodNeeded, Next ? *Next->Name : TEXT("food")), FString() });
		// Kibble first (twice as fast, no effectiveness cost), then what it eats.
		TArray<FName> Foods = { FName(TEXT("kibble")) };
		Foods.Append(CDef->Food);
		for (const FName& Food : Foods)
		{
			const FWRItemDef* FDef = FWRItemRegistry::Get().Find(Food);
			const int32 Have = Inv->CountOf(Food);
			FWRMenuEntry E;
			E.Label = FString::Printf(TEXT("Give all %s (you have %d)%s"), FDef ? *FDef->Name : *Food.ToString(), Have,
				Food == TEXT("kibble") ? TEXT("  - tames x2, keeps effectiveness") : TEXT(""));
			E.Command = FString::Printf(TEXT("tamegive %s"), *Food.ToString());
			E.bAvailable = Have > 0;
			Out.Add(E);
		}
		FWRMenuEntry Narcotic;
		Narcotic.Label = FString::Printf(TEXT("Give a narcotic: +%.0f%% torpor (you have %d)"), WRTune(TEXT("taming.narcoticTorpor"), 0.3f) * 100.f, Inv->CountOf(TEXT("narcotic")));
		Narcotic.Command = TEXT("tamenarcotic");
		Narcotic.bAvailable = Inv->CountOf(TEXT("narcotic")) > 0;
		Out.Add(Narcotic);
		return Out;
	}
	if (Menu == EWRMenu::Machine)
	{
		// The old text panel (-oldui): the machine's state, its switches, what's in it.
		const AWRBuildPiece* Piece = MenuPiece.Get();
		if (!Piece) return Out;
		const FString At = FString::Printf(TEXT("%.0f %.0f %.0f"), Piece->GetActorLocation().X, Piece->GetActorLocation().Y, Piece->GetActorLocation().Z);
		Out.Add({ FWRMachines::StateText(Piece), FString() });
		Out.Add({ (Piece->Machine.Flags & WRMachineFlag::On) ? TEXT("Switch off") : TEXT("Switch on"), FString::Printf(TEXT("mon %s"), *At) });
		Out.Add({ TEXT("Take all"), FString::Printf(TEXT("mtakeall %s"), *At) });
		Out.Add({ TEXT("Repair"), FString::Printf(TEXT("mrepair %s"), *At) });
		if (Piece->PieceId == TEXT("updraft_lift"))
		{
			Out.Add({ TEXT("Link"), FString::Printf(TEXT("mlink %s"), *At) });
			Out.Add({ TEXT("Send the platform"), FString::Printf(TEXT("msend %s"), *At) });
		}
		for (int32 i = 0; i < Piece->Storage.Num(); ++i)
		{
			const FWRItemStack& S = Piece->Storage[i];
			if (S.IsEmpty()) continue;
			const FWRItemDef* Def = FWRItemRegistry::Get().Find(S.ItemId);
			Out.Add({ FString::Printf(TEXT("take  %s x%d"), Def ? *Def->Name : *S.ItemId.ToString(), S.Count), FString::Printf(TEXT("mtake %s %d"), *At, i) });
		}
		const TArray<FWRItemStack>& Slots = Inv->GetSlots();
		for (int32 i = 0; i < Slots.Num(); ++i)
		{
			if (Slots[i].IsEmpty()) continue;
			const FWRItemDef* Def = FWRItemRegistry::Get().Find(Slots[i].ItemId);
			Out.Add({ FString::Printf(TEXT("put in %s x%d"), Def ? *Def->Name : *Slots[i].ItemId.ToString(), Slots[i].Count), FString::Printf(TEXT("mput %s %d"), *At, i) });
		}
		return Out;
	}
	if (Menu == EWRMenu::Chest || Menu == EWRMenu::Claim)
	{
		const AWRBuildPiece* Piece = MenuPiece.Get();
		if (!Piece)
		{
			return Out;
		}
		if (Menu == EWRMenu::Claim)
		{
			const AWRClaimTotem* Totem = Cast<AWRClaimTotem>(Piece->GetChild());
			Out.Add({ Totem ? Totem->Describe() : FString(TEXT("Land claim")), FString() });
			Out.Add({ TEXT("Stock all your wood and stone for upkeep"), TEXT("claimdeposit") });
			Out.Add({ TEXT("Upgrade radius +10 m"), TEXT("claimupgrade") });
			return Out;
		}
		Out.Add({ TEXT("-- In the chest --"), FString() });
		for (int32 i = 0; i < Piece->Storage.Num(); ++i)
		{
			const FWRItemStack& S = Piece->Storage[i];
			if (S.IsEmpty()) continue;
			const FWRItemDef* Def = FWRItemRegistry::Get().Find(S.ItemId);
			Out.Add({ FString::Printf(TEXT("take  %s x%d"), Def ? *Def->Name : *S.ItemId.ToString(), S.Count), FString::Printf(TEXT("take %d"), i) });
		}
		Out.Add({ TEXT("-- Your items --"), FString() });
		const TArray<FWRItemStack>& Slots = Inv->GetSlots();
		for (int32 i = 0; i < Slots.Num(); ++i)
		{
			if (Slots[i].IsEmpty()) continue;
			const FWRItemDef* Def = FWRItemRegistry::Get().Find(Slots[i].ItemId);
			Out.Add({ FString::Printf(TEXT("store %s x%d"), Def ? *Def->Name : *Slots[i].ItemId.ToString(), Slots[i].Count), FString::Printf(TEXT("store %d"), i) });
		}
		return Out;
	}

	const AWRStation* Station = MenuStation.Get();
	if (!Station)
	{
		return Out;
	}
	for (const FWRRecipe* R : FWRRecipeRegistry::Get().ForStation(Station->StationType))
	{
		const FWRItemDef* OutDef = FWRItemRegistry::Get().Find(R->Output);
		FString Needs;
		bool bHave = R->Level <= Station->GetTier();
		for (const TPair<FName, int32>& In : R->Inputs)
		{
			const FWRItemDef* InDef = FWRItemRegistry::Get().Find(In.Key);
			const int32 Have = Inv->CountOf(In.Key);
			bHave &= Have >= In.Value;
			Needs += FString::Printf(TEXT("%s %d/%d  "), InDef ? *InDef->Name : *In.Key.ToString(), Have, In.Value);
		}
		FWRMenuEntry E;
		E.Label = FString::Printf(TEXT("%s%s  <-  %s%s"), OutDef ? *OutDef->Name : *R->Output.ToString(),
			R->Count > 1 ? *FString::Printf(TEXT(" x%d"), R->Count) : TEXT(""), *Needs,
			R->Level > Station->GetTier() ? *FString::Printf(TEXT("(tier %d)"), R->Level) : TEXT(""));
		E.Command = FString::Printf(TEXT("craft %s %s"), *R->Id.ToString(), MenuElement.IsNone() ? TEXT("none") : *MenuElement.ToString());
		E.bAvailable = bHave;
		Out.Add(E);
	}
	if (Station->StationType == TEXT("forge"))
	{
		Out.Add({ TEXT("Repair weapon"), TEXT("repair weapon") });
		Out.Add({ TEXT("Upgrade weapon (upgrade shards)"), TEXT("upgrade weapon") });
	}
	else if (Station->StationType == TEXT("armorer"))
	{
		Out.Add({ TEXT("Repair armor"), TEXT("repair armor") });
		Out.Add({ TEXT("Upgrade armor (upgrade shards)"), TEXT("upgrade armor") });
	}
	// The equipped bow / crossbow / blowgun is mended where it's made.
	const FWRItemStack& Ranged = Inv->GetEquipped(EWREquipSlot::Ranged);
	const FWRItemDef* RangedDef = Ranged.IsEmpty() ? nullptr : FWRItemRegistry::Get().Find(Ranged.ItemId);
	const FWRRecipe* RangedRecipe = RangedDef ? FWRRecipeRegistry::Get().ForOutput(RangedDef->Id) : nullptr;
	if (RangedRecipe && RangedDef->MaxDurability > 0.f && RangedRecipe->Station == Station->StationType)
	{
		Out.Add({ FString::Printf(TEXT("Repair %s (%.0f/%.0f)"), *RangedDef->Name, Ranged.Durability, RangedDef->MaxDurability), TEXT("repair ranged") });
	}
	// The tool in your hand is mended at a workbench.
	const FWRItemStack& Held = Inv->GetEquipped(EWREquipSlot::Weapon);
	const FWRItemDef* HeldDef = Held.IsEmpty() ? nullptr : FWRItemRegistry::Get().Find(Held.ItemId);
	if (HeldDef && HeldDef->Category == TEXT("tool") && HeldDef->MaxDurability > 0.f && Station->StationType == TEXT("workbench"))
	{
		Out.Add({ FString::Printf(TEXT("Repair %s (%.0f/%.0f)"), *HeldDef->Name, Held.Durability, HeldDef->MaxDurability), TEXT("repair weapon") });
	}
	return Out;
}

bool AWRPlayerController::RunGameplayCommand(const TArray<FString>& Args, FString& OutResult)
{
	AWRPlayerState* PS = GetPlayerState<AWRPlayerState>();
	if (!PS || Args.Num() == 0)
	{
		return false;
	}
	const FString& Cmd = Args[0];
	const auto Arg = [&Args](int32 i) { return Args.IsValidIndex(i) ? Args[i] : FString(); };
	const auto SlotOf = [](const FString& S) { return WRGearSlots::FromWord(S); };

	if (RunBuildCommand(Args, OutResult))
	{
		return true;
	}
	// The forest's path-magic calm let go (WRForestCreatures): "world fpathtame".
	if (Cmd == TEXT("world") && Arg(1) == TEXT("fpathtame"))
	{
		FWRForestAI::StopPathTame(this);
		return true;
	}
	// The Sporestalker's calm let go (WRSporePath): "world spathtame".
	if (Cmd == TEXT("world") && Arg(1) == TEXT("spathtame"))
	{
		WRSporePath::StopPathTame(this);
		return true;
	}
	// The Prismback's path-magic ward let go (WRCrystalCreatures): "world cpathtame".
	if (Cmd == TEXT("world") && Arg(1) == TEXT("cpathtame"))
	{
		FWRCrystalAI::StopPathTame(this);
		return true;
	}
	// The Reefjaw's calm or the Wavecharger's egg let go (WROceanCreatures): "world opathtame".
	if (Cmd == TEXT("world") && Arg(1) == TEXT("opathtame"))
	{
		FWROceanAI::StopPathTame(this);
		return true;
	}
	// World systems (WRWorldSystems): world kindle / travel / take / hand / trade / msg / rate / summon / open.
	if (Cmd == TEXT("world"))
	{
		OutResult = WRWorld::Command(this, Args);
		if (!OutResult.IsEmpty()) ClientNotify(OutResult);
		return true;
	}
	// Dungeon portals (WRPortals): portal enter / accept / leave / act / dev.
	if (Cmd == TEXT("portal"))
	{
		OutResult = WRPortals::Command(this, Args);
		if (!OutResult.IsEmpty()) ClientNotify(OutResult);
		return true;
	}
	// The endgame (WRDeeds): deeds return / restore / forget / forge / salvage / subclass / title / wear / records.
	if (Cmd == TEXT("deeds"))
	{
		OutResult = WRDeeds::Command(this, Args);
		if (!OutResult.IsEmpty()) ClientNotify(OutResult);
		return true;
	}
	// Siege engines (WRSiege): siege take / leave / move / act / aim / pack / harness.
	if (Cmd == TEXT("siege"))
	{
		OutResult = FWRSiege::Command(this, Args);
		if (!OutResult.IsEmpty()) ClientNotify(OutResult);
		return true;
	}
	// Runtime lands (WRLandThings): land cross / crank / repair / winch.
	if (Cmd == TEXT("land"))
	{
		OutResult = WRLandThings::Command(this, Args);
		if (!OutResult.IsEmpty()) ClientNotify(OutResult);
		return true;
	}
	// The war-halls (WRWarHall): warhall enter / leave.
	if (Cmd == TEXT("warhall"))
	{
		OutResult = WRWarHall::Command(this, Args);
		if (!OutResult.IsEmpty()) ClientNotify(OutResult);
		return true;
	}
	// Artifacts and the band (WRArtifacts): art hook / unhook / fuse / salvage; band invite / accept / decline / leave.
	if (Cmd == TEXT("art") || Cmd == TEXT("band"))
	{
		OutResult = WRArtifacts::Command(this, Args);
		if (!OutResult.IsEmpty()) ClientNotify(OutResult);
		return true;
	}
	// Machines' screens (mon, moverclock, mput, mtake, mtakeall, mrepair, mlink, msend: WRMachine).
	if (FWRMachines::RunCommand(this, Args, OutResult))
	{
		ClientNotify(OutResult);
		return true;
	}
	if (Cmd == TEXT("learn"))
	{
		const FString Why = PS->GetPaths()->BuyNode(FName(*Arg(1)), FName(*Arg(2)));
		const FWRPathDef* Def = FWRPathRegistry::Get().Find(FName(*Arg(1)));
		const FWRPathNodeDef* Node = Def ? Def->FindNode(FName(*Arg(2))) : nullptr;
		OutResult = !Why.IsEmpty() ? Why : FString::Printf(TEXT("Learned %s"), Node ? *Node->Name : *Arg(2));
		ClientNotify(OutResult);
		return true;
	}
	if (Cmd == TEXT("perk"))
	{
		OutResult = PS->GetLifeSkills()->ChoosePerk(FName(*Arg(1)), FCString::Atoi(*Arg(2)), FCString::Atoi(*Arg(3)));
		ClientNotify(OutResult);
		return true;
	}
	if (Cmd == TEXT("clan"))
	{
		const FString Who = PS->GetPlayerName();
		FWRClans& Clans = FWRClans::Get();
		const FString& A = Arg(1);
		// (A clan's name may have spaces: everything after the action. A player's name is one word.)
		TArray<FString> Rest;
		for (int32 i = 2; i < Args.Num(); ++i) Rest.Add(Args[i]);
		const FString Name = FString::Join(Rest, TEXT(" ")).TrimStartAndEnd();
		const FString Before = Clans.ClanOf(Who);
		// The clan's rift chests share one lot of slots: whoever goes leaves it with the clan (WRMachine).
		UWRMachineSubsystem* Machines = UWRMachineSubsystem::Get(this);
		const FString Going = A == TEXT("leave") ? Who : A == TEXT("kick") && Arg(2) != Who && !Before.IsEmpty() && Clans.LeaderOf(Before) == Who && Clans.ClanOf(Arg(2)) == Before ? Arg(2) : FString();
		const bool bLeft = Machines && !Going.IsEmpty() && Machines->LeaveRift(Going);
		OutResult = A == TEXT("create") ? Clans.Create(Who, Name) : A == TEXT("invite") ? Clans.Invite(Who, Arg(2)) : A == TEXT("join") ? Clans.Join(Who, Name)
			: A == TEXT("leave") ? Clans.Leave(Who) : A == TEXT("kick") ? Clans.Kick(Who, Arg(2)) : A == TEXT("decline") ? Clans.Decline(Who, Name)
			: A == TEXT("uninvite") ? Clans.Uninvite(Who, Arg(2)) : Clans.Describe(Who);
		if (Machines && A == TEXT("join") && OutResult.StartsWith(TEXT("Joined"))) Machines->JoinRift(Who);
		if (bLeft && Going == Who) OutResult += TEXT(". What was in your rift chest stays with the clan");
		if (A != TEXT("info")) Clans.RefreshPlayerStates(GetWorld());
		ClientNotify(OutResult);
		// Tell the others it touches who are on: the one invited or kicked, the clan someone joined or left.
		const auto Tell = [this](const FString& Target, const FString& Message)
		{
			for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
			{
				AWRPlayerController* Other = Cast<AWRPlayerController>(It->Get());
				if (Other && Other != this && Other->PlayerState && Other->PlayerState->GetPlayerName() == Target) Other->ClientNotify(Message);
			}
		};
		const auto TellClan = [&Clans, &Tell, &Who](const FString& Clan, const FString& Message) { for (const FString& M : Clans.Members(Clan)) if (M != Who) Tell(M, Message); };
		if (A == TEXT("invite") && OutResult.StartsWith(TEXT("Invited"))) Tell(Arg(2), FString::Printf(TEXT("%s invited you to clan %s: accept it in the Clan tab (O)"), *Who, *Clans.ClanOf(Who)));
		else if (A == TEXT("join") && OutResult.StartsWith(TEXT("Joined"))) TellClan(Name, FString::Printf(TEXT("%s joined the clan"), *Who));
		else if (A == TEXT("leave") && OutResult.StartsWith(TEXT("Left"))) TellClan(Before, FString::Printf(TEXT("%s left the clan"), *Who));
		else if (A == TEXT("kick") && OutResult.StartsWith(TEXT("Kicked"))) { Tell(Arg(2), FString::Printf(TEXT("%s removed you from clan %s"), *Who, *Before)); TellClan(Before, FString::Printf(TEXT("%s removed %s from the clan"), *Who, *Arg(2))); }
		UE_LOG(LogWildreach, Log, TEXT("CLAN %s: %s -> %s"), *Who, *FString::Join(Args, TEXT(" ")), *OutResult);
		return true;
	}
	if (Cmd == TEXT("admin"))
	{
		// The host's and admins' players list (cooks/cookpass-multiplayer.md 3.4): kick, ban, unban, op, deop.
		OutResult = WRAccess::Command(this, Args);
		ClientNotify(OutResult);
		return true;
	}
	if (Cmd == TEXT("dismount"))
	{
		if (AWRCreature* Mount = Cast<AWRCreature>(GetPawn()))
		{
			Mount->Dismount();
		}
		return true;
	}
	if (Cmd == TEXT("tamegive") || Cmd == TEXT("tamenarcotic"))
	{
		AWRCreature* Wild = FindNearbyCreature(false, 500.f);
		OutResult = !Wild ? FString(TEXT("no knocked-out creature nearby"))
			: Cmd == TEXT("tamenarcotic") ? Wild->GiveNarcotic(this) : Wild->GiveTameFood(this, FName(*Arg(1)));
		ClientNotify(OutResult);
		return true;
	}
	if (Cmd == TEXT("hearthfeed"))
	{
		// The Hearth screen's "Feed a core": E on the Hearth opens that screen instead of sending "interact".
		AWRHearth* Hearth = FindNearbyHearth();
		OutResult = Hearth ? Hearth->DepositCores(this) : TEXT("no Hearth nearby");
		ClientNotify(OutResult);
		return true;
	}
	if (Cmd == TEXT("hearthrepair"))
	{
		// The Hearth screen's Repair (a broken Hearth stops its claim's stations until then).
		AWRHearth* Hearth = FindNearbyHearth();
		OutResult = Hearth ? Hearth->RepairFor(this) : TEXT("no Hearth nearby");
		ClientNotify(OutResult);
		return true;
	}
	if (Cmd == TEXT("tame"))
	{
		AWRCreature* Tame = FindNearbyCreature(true, 800.f);
		OutResult = Tame ? Tame->Order(this, Arg(1)) : TEXT("no tame of yours nearby");
		ClientNotify(OutResult);
		return true;
	}
	if (Cmd == TEXT("tamecard"))
	{
		// The tame card (WRUITameCard): "tamecard <x> <y> <z> learn 2", "... saddle 5", "... care": the card's tame is the
		// one of yours (or your clan's) nearest where the card says it stands, within reach of you.
		const FVector At(WRNumber(Arg(1)), WRNumber(Arg(2)), WRNumber(Arg(3)));
		const FString Me = PS ? PS->GetPlayerName() : FString();
		AWRCreature* Tame = nullptr;
		float Best = 600.f;
		for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
		{
			const float D = FVector::Dist(It->GetActorLocation(), At);
			if (It->IsAlive() && It->IsTamed() && (It->TamedBy == Me || FWRClans::Get().SameClan(It->TamedBy, Me)) && D < Best) { Best = D; Tame = *It; }
		}
		if (Tame && GetPawn() && GetPawn() != Tame && FVector::Dist(Tame->GetActorLocation(), GetPawn()->GetActorLocation()) > 1500.f) Tame = nullptr;
		TArray<FString> Rest;
		for (int32 i = 4; i < Args.Num(); ++i) Rest.Add(Args[i]);
		OutResult = FWRTaming::CardCommand(this, Tame, Rest);
		ClientNotify(OutResult);
		return true;
	}
	if (Cmd == TEXT("stable"))
	{
		// "stable <x> <y> <z> store <tx> <ty> <tz>" / "... out <i>": the stable standing there, within reach of you.
		const FVector At(WRNumber(Arg(1)), WRNumber(Arg(2)), WRNumber(Arg(3)));
		AWRBuildPiece* Piece = nullptr;
		for (TActorIterator<AWRBuildPiece> It(GetWorld()); It; ++It)
		{
			const FWRPieceDef* D = It->bGhost ? nullptr : It->GetDef();
			if (D && D->Kind == TEXT("stable") && FVector::Dist(It->GetActorLocation(), At) < 50.f) { Piece = *It; break; }
		}
		if (Piece && (!GetPawn() || FVector::Dist(Piece->GetActorLocation(), GetPawn()->GetActorLocation()) > 1200.f)) Piece = nullptr;
		TArray<FString> Rest;
		for (int32 i = 4; i < Args.Num(); ++i) Rest.Add(Args[i]);
		OutResult = FWRTaming::StableCommand(this, Piece, Rest);
		ClientNotify(OutResult);
		return true;
	}
	if (Cmd == TEXT("incubator"))
	{
		// "incubator <x> <y> <z> in 5": the incubator standing there, within reach of you.
		const FVector At(WRNumber(Arg(1)), WRNumber(Arg(2)), WRNumber(Arg(3)));
		AWRBuildPiece* Piece = nullptr;
		for (TActorIterator<AWRBuildPiece> It(GetWorld()); It; ++It)
		{
			const FWRPieceDef* D = It->bGhost ? nullptr : It->GetDef();
			if (D && D->Kind == TEXT("incubator") && FVector::Dist(It->GetActorLocation(), At) < 50.f) { Piece = *It; break; }
		}
		if (Piece && (!GetPawn() || FVector::Dist(Piece->GetActorLocation(), GetPawn()->GetActorLocation()) > 800.f)) Piece = nullptr;
		TArray<FString> Rest;
		for (int32 i = 4; i < Args.Num(); ++i) Rest.Add(Args[i]);
		OutResult = FWRTaming::IncubatorCommand(this, Piece, Rest);
		ClientNotify(OutResult);
		return true;
	}
	if (Cmd == TEXT("tameall") && PS && GetPawn())
	{
		// A whistle: every tame of yours within 30 m takes the order.
		int32 Count = 0;
		for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
		{
			if (It->IsAlive() && It->TamedBy == PS->GetPlayerName() && FVector::Dist(It->GetActorLocation(), GetPawn()->GetActorLocation()) < 3000.f)
			{
				It->Order(this, Arg(1));
				++Count;
			}
		}
		OutResult = FString::Printf(TEXT("%d tames: %s"), Count, *Arg(1));
		ClientNotify(OutResult);
		return true;
	}
	if (Cmd == TEXT("whistle") && PS && GetPawn())
	{
		// The whistle (H, or hold Interact with nothing in front): every tame of yours in earshot takes the order. You
		// whistle for everyone near to hear; each tame that heard answers with its own call, a beat apart.
		const FString Order = Arg(1);
		static const TSet<FString> Allowed = { TEXT("follow"), TEXT("stay"), TEXT("passive"), TEXT("aggressive"), TEXT("siege"), TEXT("call") };
		if (Order == TEXT("mount"))
		{
			// Call your mount (cooks/cookpass-taming.md 3.8): the one you rode last comes to your side from afar.
			WRSound::Broadcast(GetPawn(), TEXT("tame.whistle"));
			OutResult = FWRTaming::CallMount(this);
			ClientNotify(OutResult);
			return true;
		}
		if (Order == TEXT("call"))
		{
			// Call: a tame's own call on order (a Lumenhorn's Bellow, crystal 2.12.1): the one you ride, or those in earshot.
			int32 Called = 0;
			if (AWRCreature* Mount = Cast<AWRCreature>(GetPawn())) Called += FWRCrystalAI::Bellow(Mount, Mount) ? 1 : 0;
			if (Called == 0)
			{
				WRSound::Broadcast(GetPawn(), TEXT("tame.whistle"));
				for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
				{
					if (It->IsAlive() && It->TamedBy == PS->GetPlayerName() && FVector::Dist(It->GetActorLocation(), GetPawn()->GetActorLocation()) < WRTune(TEXT("taming.whistleRange"), 3000.f))
					{
						Called += FWRCrystalAI::Bellow(*It, GetPawn()) ? 1 : 0;
					}
				}
			}
			OutResult = Called > 0 ? FString(TEXT("The call goes up")) : FString(TEXT("None of your tames in earshot has a call to give"));
			ClientNotify(OutResult);
			return true;
		}
		if (Order == TEXT("siege"))
		{
			// Break that: every biting tame in earshot goes for the building under your crosshair (WRRaiding).
			WRSound::Broadcast(GetPawn(), TEXT("tame.whistle"));
			OutResult = FWRRaiding::OrderTamesToBreak(this);
			ClientNotify(OutResult);
			return true;
		}
		if (!Allowed.Contains(Order))
		{
			OutResult = TEXT("the whistle can't give that order");
			ClientNotify(OutResult);
			return true;
		}
		APawn* Me = GetPawn();
		WRSound::Broadcast(Me, TEXT("tame.whistle"));
		const float Range = WRTune(TEXT("taming.whistleRange"), 3000.f);
		int32 Count = 0;
		for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
		{
			AWRCreature* Tame = *It;
			if (!Tame->IsAlive() || Tame->TamedBy != PS->GetPlayerName() || Tame->Rider.IsValid() || FVector::Dist(Tame->GetActorLocation(), Me->GetActorLocation()) >= Range)
			{
				continue;
			}
			Tame->Order(this, Order);
			FWRForestAI::Whistled(Tame, Me);   // a Glimmerfinch flock lifts over the nearest ripe plant or hive
			if (Order == TEXT("follow") && Tame->IsAsleep()) Tame->SetAsleep(false);   // a whistle wakes them
			++Count;
			FTimerHandle Answer;
			const TWeakObjectPtr<AWRCreature> Weak = Tame;
			GetWorldTimerManager().SetTimer(Answer, FTimerDelegate::CreateLambda([Weak]()
			{
				if (AWRCreature* T = Weak.Get(); T && T->IsAlive()) T->MulticastSound(TEXT("voice.answer"));
			}), FMath::FRandRange(0.35f, 0.35f + 0.18f * FMath::Min(Count, 6)), false);
		}
		static const TMap<FString, FString> Said = { { TEXT("follow"), TEXT("come to you") }, { TEXT("stay"), TEXT("stay put") }, { TEXT("passive"), TEXT("won't fight") }, { TEXT("aggressive"), TEXT("will fight your enemies") } };
		OutResult = Count == 0 ? FString(TEXT("No tames of yours in earshot"))
			: FString::Printf(TEXT("%d %s %s"), Count, Count == 1 ? TEXT("tame") : TEXT("tames"), *Said.FindRef(Order));
		UE_LOG(LogWildreach, Log, TEXT("TAME %s whistled %s: %d tames"), *PS->GetPlayerName(), *Order, Count);
		ClientNotify(OutResult);
		return true;
	}
	if (Cmd == TEXT("interact"))
	{
		AWRBuildPiece* Piece = FindNearbyPiece(350.f, true);  // the door, not the wall beside it
		AWRNest* Nest = FindNearby<AWRNest>(GetWorld(), GetPawn(), 350.f);
		if (AWRLaidEgg* Laid = FindNearby<AWRLaidEgg>(GetWorld(), GetPawn(), 300.f))
		{
			OutResult = Laid->Take(this);
			if (!OutResult.IsEmpty())
			{
				WRSound::Broadcast(GetPawn(), TEXT("pickup"));
				ClientNotify(OutResult);
				return true;
			}
		}
		AWRLootBag* Bag = FindNearby<AWRLootBag>(GetWorld(), GetPawn(), 300.f);
		AWRRunbackStone* Stone = FindNearby<AWRRunbackStone>(GetWorld(), GetPawn(), 300.f);
		AWRCreature* Wild = FindNearbyCreature(false, 400.f);
		const FWRPieceDef* PieceDef = Piece ? Piece->GetDef() : nullptr;
		if ((Bag || Nest || Wild) && Cast<AWRCharacter>(GetPawn()))
		{
			Cast<AWRCharacter>(GetPawn())->MulticastBodyOneShot(TEXT("pickup"));
		}
		if (Bag || Nest)
		{
			WRSound::Broadcast(GetPawn(), TEXT("pickup"));
		}
		if (Bag)
		{
			OutResult = Bag->Loot(this);
		}
		else if (Stone)
		{
			OutResult = Stone->Bind(Cast<AWRCharacter>(GetPawn()));
		}
		else if (Nest)
		{
			OutResult = Nest->TakeEgg(this);
		}
		else if (Wild)
		{
			OutResult = Wild->Feed(this);
		}
		else if (PieceDef && PieceDef->Kind != TEXT("structure") && PieceDef->Kind != TEXT("decor") && PieceDef->Kind != TEXT("station"))
		{
			OutResult = Piece->Interact(this);
		}
		else if (AWRHearth* Hearth = FindNearbyHearth())
		{
			OutResult = Hearth->DepositCores(this);
		}
		else if (AWRBossAltar* Altar = FindNearbyAltar())
		{
			OutResult = Altar->Interact(this);
		}
		else
		{
			// In the water or at its edge: a drink (WRWater validates it).
			UWRWaterSubsystem* Water = UWRWaterSubsystem::Get(this);
			OutResult = Water ? Water->Drink(this) : FString();
			if (OutResult.IsEmpty())
			{
				// A bush or a plant in front of you: the hand goes to it (what comes off it says so itself).
				if (AWRCharacter* Me = Cast<AWRCharacter>(GetPawn()); Me && Me->PickInFront()) return true;
				OutResult = TEXT("nothing to interact with");
				return true;
			}
		}
	}
	else if (Cmd == TEXT("cook") || Cmd == TEXT("cookknown"))
	{
		// The Cook screen (WRUICook): "cook <bag slot> [slot...]" (1-4 ingredients, a slot twice = two from it), or
		// "cookknown <dish>" (a known dish again, its ingredients picked from the bag).
		AWRStation* Station = FindNearbyStation();
		if (!Station) OutResult = TEXT("no cooking pot nearby");
		else if (Cmd == TEXT("cookknown")) OutResult = FWRFarm::CookKnown(this, Station, FName(*Arg(1)));
		else
		{
			TArray<int32> Slots;
			for (int32 i = 1; i < 5 && !Arg(i).IsEmpty(); ++i) Slots.Add(FCString::Atoi(*Arg(i)));
			OutResult = FWRFarm::Cook(this, Station, Slots);
		}
		UE_LOG(LogWildreach, Log, TEXT("COOK %s: %s"), *PS->GetPlayerName(), *OutResult);
	}
	else if (Cmd == TEXT("craft") || Cmd == TEXT("repair") || Cmd == TEXT("upgrade") || Cmd == TEXT("craftcancel") || Cmd == TEXT("crafttake")
		|| Cmd == TEXT("salvage") || Cmd == TEXT("unsocket"))
	{
		AWRStation* Station = FindNearbyStation();
		if (!Station)
		{
			OutResult = TEXT("no station nearby");
		}
		else if (Cmd == TEXT("craft"))
		{
			// craft <recipe> <none|fire|frost> [times]: an order of that many (one after another, crafting time).
			OutResult = Station->Craft(this, FName(*Arg(1)), Arg(2) == TEXT("none") || Arg(2).IsEmpty() ? NAME_None : FName(*Arg(2)), FMath::Max(1, FCString::Atoi(*Arg(3))));
		}
		else if (Cmd == TEXT("craftcancel"))
		{
			OutResult = Station->CancelJob(this, FCString::Atoi(*Arg(1)));
		}
		else if (Cmd == TEXT("crafttake"))
		{
			OutResult = Station->TakeOutput(this);
		}
		else if (Cmd == TEXT("repair"))
		{
			OutResult = Station->Repair(this, SlotOf(Arg(1)));
		}
		else if (Cmd == TEXT("salvage"))
		{
			// salvage <bag slot>: gear broken down at its station, or a spare boss core into shards (WRGear).
			OutResult = Station->Salvage(this, FCString::Atoi(*Arg(1)));
		}
		else if (Cmd == TEXT("unsocket"))
		{
			// unsocket <socket>: the held weapon's extra comes out (destroyed; Careful hands may save it).
			OutResult = Station->RemoveExtra(this, FCString::Atoi(*Arg(1)));
		}
		else
		{
			OutResult = Station->Upgrade(this, SlotOf(Arg(1)));
		}
	}
	else if (Cmd == TEXT("move") || Cmd == TEXT("split") || Cmd == TEXT("drop"))
	{
		// The inventory screen's drag and drop: move / swap / merge two bag slots, split a stack into the first
		// empty slot, drop (part of) a stack on the ground in a bag anyone can pick up.
		TArray<FWRItemStack>& Slots = PS->GetInventory()->GetSlotsMutable();
		const int32 A = FCString::Atoi(*Arg(1));
		if (!Slots.IsValidIndex(A) || Slots[A].IsEmpty())
		{
			OutResult = TEXT("empty slot");
		}
		else if (Cmd == TEXT("move"))
		{
			const int32 B = FCString::Atoi(*Arg(2));
			const FWRItemDef* Def = FWRItemRegistry::Get().Find(Slots[A].ItemId);
			if (!Slots.IsValidIndex(B) || A == B) OutResult = TEXT("");
			else if (Def && !Slots[B].IsEmpty() && Slots[B].ItemId == Slots[A].ItemId && Def->StackSize > 1 && !Def->IsEquipment()
				&& FMath::IsNearlyEqual(Slots[A].Roll, Slots[B].Roll, 0.01f))
			{
				const int32 Moved = FMath::Min(Slots[A].Count, Def->StackSize - Slots[B].Count);
				if (Def->Perishes() && Moved > 0)
				{
					// Food joining food: freshness averages by count (cooks/build-farming.md 2.9).
					const double Now = FWRSpoil::ServerNow;
					const float FB = FWRSpoil::FreshOf(Slots[B], Now), FA = FWRSpoil::FreshOf(Slots[A], Now);
					Slots[B].Fresh = (FB * Slots[B].Count + FA * Moved) / float(Slots[B].Count + Moved);
					Slots[B].FreshAt = float(Now);
				}
				Slots[B].Count += Moved;
				Slots[A].Count -= Moved;
				if (Slots[A].Count <= 0) Slots[A] = FWRItemStack();
			}
			else
			{
				Swap(Slots[A], Slots[B]);
			}
			return true;   // silent: the screen shows the result
		}
		else if (Cmd == TEXT("split"))
		{
			const int32 N = FMath::Clamp(FCString::Atoi(*Arg(2)), 1, Slots[A].Count - 1);
			const int32 Free = Slots.IndexOfByPredicate([](const FWRItemStack& S) { return S.IsEmpty(); });
			if (Slots[A].Count < 2) OutResult = TEXT("nothing to split");
			else if (Free == INDEX_NONE) OutResult = TEXT("no empty slot");
			else
			{
				Slots[Free] = Slots[A];
				Slots[Free].Count = N;
				Slots[A].Count -= N;
				return true;
			}
		}
		else
		{
			APawn* Me = GetPawn();
			const int32 N = Arg(2).IsEmpty() ? Slots[A].Count : FMath::Clamp(FCString::Atoi(*Arg(2)), 1, Slots[A].Count);
			if (!Me) OutResult = TEXT("no body");
			else
			{
				FWRItemStack Dropped = Slots[A];
				Dropped.Count = N;
				Slots[A].Count -= N;
				if (Slots[A].Count <= 0) Slots[A] = FWRItemStack();
				FActorSpawnParameters Params;
				Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				const FVector At = Me->GetActorLocation() + Me->GetActorForwardVector() * 80.f - FVector(0.f, 0.f, Me->GetSimpleCollisionHalfHeight() - 25.f);
				if (AWRLootBag* Bag = GetWorld()->SpawnActor<AWRLootBag>(AWRLootBag::StaticClass(), At, FRotator::ZeroRotator, Params))
				{
					Bag->OwnerName = PS->GetPlayerName();
					Bag->bOwnerOnly = false;
					Bag->Items = { Dropped };
					Bag->SetLifeSpan(WRTune(TEXT("inventory.dropMinutes"), 10.f) * 60.f);
				}
				const FWRItemDef* Def = FWRItemRegistry::Get().Find(Dropped.ItemId);
				OutResult = FString::Printf(TEXT("Dropped %s x%d"), Def ? *Def->Name : *Dropped.ItemId.ToString(), N);
			}
		}
	}
	else if (Cmd == TEXT("slot"))
	{
		OutResult = PS->GetInventory()->UseSlot(FCString::Atoi(*Arg(1)));
		if (Arg(2) == TEXT("quiet") && OutResult.StartsWith(TEXT("Equipped"))) return true;   // the hotbar's: its name is over the bar
	}
	else if (Cmd == TEXT("hands"))
	{
		// An empty hotbar slot: bare hands, the weapon in the bag. Only said when it can't be.
		if (PS->GetInventory()->GetEquipped(EWREquipSlot::Weapon).IsEmpty() || PS->GetInventory()->Unequip(EWREquipSlot::Weapon) == TEXT("unequipped")) return true;
		OutResult = TEXT("Your bag is full: the weapon stays in your hand");
	}
	else if (Cmd == TEXT("unequip"))
	{
		OutResult = PS->GetInventory()->Unequip(SlotOf(Arg(1)));
	}
	else if (Cmd == TEXT("equipto"))
	{
		// equipto <bag slot> <slot word>: into that very slot (a ring dragged onto the second ring).
		OutResult = PS->GetInventory()->EquipTo(FCString::Atoi(*Arg(1)), SlotOf(Arg(2)));
	}
	else if (Cmd == TEXT("use"))
	{
		OutResult = PS->GetInventory()->UseCategory(FName(*Arg(1)));
	}
	else if (Cmd == TEXT("light"))
	{
		// The Light key / the belt's torch: light it or put it out (WRSurvival).
		OutResult = PS->GetSurvival()->ToggleLight();
		if (OutResult.IsEmpty()) return true;
	}
	else
	{
		return false;
	}
	ClientNotify(OutResult);
	return true;
}

void AWRPlayerController::WRWheel(int32 Which, int32 Hover)
{
	if (UI) UI->DebugWheel(Which, Hover);
}

void AWRPlayerController::WRHelp()
{
	if (UI) UI->ToggleHelp();
}

void AWRPlayerController::WRNear(float Metres)
{
	const APawn* P = GetPawn();
	if (!P) return;
	const float Reach = (Metres > 0.f ? Metres : 120.f) * 100.f;
	TMap<FName, FIntVector> Kinds;   // how many, the nearest (cm), the furthest from its home (cm)
	int32 Total = 0;
	for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
	{
		const float D = FVector::Dist2D(It->GetActorLocation(), P->GetActorLocation());
		if (D > Reach) continue;
		FIntVector& K = Kinds.FindOrAdd(It->CreatureId, FIntVector(0, MAX_int32, 0));
		++K.X;
		K.Y = FMath::Min(K.Y, int32(D));
		K.Z = FMath::Max(K.Z, int32(FVector::Dist(It->GetActorLocation(), It->GetHome())));
		++Total;
	}
	// Anything a long way from its home, wherever it is: one that fell out of where it lives, say.
	TArray<FString> Strays;
	int32 All = 0;
	for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
	{
		++All;
		const float Off = FVector::Dist(It->GetActorLocation(), It->GetHome());
		if (Off > 20000.f && !It->IsTamed()) Strays.Add(FString::Printf(TEXT("%s %.0f m off at %s"), *It->CreatureId.ToString(), Off / 100.f, *It->GetActorLocation().ToCompactString()));
	}
	UE_LOG(LogWildreach, Log, TEXT("NEAR %d creatures in the world, %d far from home: %s"), All, Strays.Num(), *FString::Join(Strays, TEXT("; ")));
	Kinds.ValueSort([](const FIntVector& A, const FIntVector& B) { return A.Y < B.Y; });
	TArray<FString> Each;
	for (const TPair<FName, FIntVector>& K : Kinds) Each.Add(FString::Printf(TEXT("%s x%d (%d m; home %d m)"), *K.Key.ToString(), K.Value.X, K.Value.Y / 100, K.Value.Z / 100));
	UE_LOG(LogWildreach, Log, TEXT("NEAR %d creatures within %.0f m of %.0f %.0f: %s"), Total, Reach / 100.f, P->GetActorLocation().X, P->GetActorLocation().Y, Each.Num() ? *FString::Join(Each, TEXT(", ")) : TEXT("none"));
}

void AWRPlayerController::WRProbe()
{
	APawn* P = GetPawn();
	if (!P)
	{
		return;
	}
	FCollisionQueryParams Query(TEXT("WRProbe"), true, P);
	const auto Report = [this, &Query](const TCHAR* What, const FVector& A, const FVector& B)
	{
		FHitResult Hit;
		if (!GetWorld()->LineTraceSingleByChannel(Hit, A, B, ECC_Visibility, Query))
		{
			UE_LOG(LogWildreach, Log, TEXT("PROBE %s: nothing"), What);
			return;
		}
		UPrimitiveComponent* C = Hit.GetComponent();
		UE_LOG(LogWildreach, Log, TEXT("PROBE %s: %s (%s) component %s (%s) material %s at %s visible %d hidden-in-game %d"), What,
			*GetNameSafe(Hit.GetActor()), Hit.GetActor() ? *Hit.GetActor()->GetClass()->GetName() : TEXT("-"), *GetNameSafe(C),
			C ? *C->GetClass()->GetName() : TEXT("-"), C ? *GetNameSafe(C->GetMaterial(0)) : TEXT("-"), *Hit.ImpactPoint.ToString(),
			C ? C->IsVisible() : 0, C ? C->bHiddenInGame : 0);
	};
	const FVector Here = P->GetActorLocation();
	Report(TEXT("down"), Here, Here - FVector(0.f, 0.f, 5000.f));
	FVector CamLoc;
	FRotator CamRot;
	GetPlayerViewPoint(CamLoc, CamRot);
	Report(TEXT("view"), CamLoc, CamLoc + CamRot.Vector() * 20000.f);
	// Anything big and flat over this spot (a plane, a water or fog volume, a sea tile), drawn or not.
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		for (UActorComponent* AC : It->GetComponents())
		{
			const UPrimitiveComponent* C = Cast<UPrimitiveComponent>(AC);
			if (!C || !C->IsRegistered())
			{
				continue;
			}
			const FBox B = C->Bounds.GetBox();
			if (B.GetSize().X > 4000.f && B.GetSize().Y > 4000.f && B.Min.X <= Here.X && B.Max.X >= Here.X && B.Min.Y <= Here.Y && B.Max.Y >= Here.Y)
			{
				UE_LOG(LogWildreach, Log, TEXT("PROBE over: %s (%s) component %s (%s) material %s z %.0f..%.0f visible %d"), *It->GetName(), *It->GetClass()->GetName(),
					*C->GetName(), *C->GetClass()->GetName(), *GetNameSafe(C->GetMaterial(0)), B.Min.Z, B.Max.Z, C->IsVisible());
			}
		}
	}
}

void AWRPlayerController::EscapePressed()
{
	if (IsPlacing())
	{
		CancelPlacement();
		return;
	}
	if (Menu != EWRMenu::None)
	{
		MenuClose();
		return;
	}
	if (UI && FWRScreens::Find(TEXT("settings")))
	{
		OpenJournal(EWRMenu::Settings);
	}
}
