#include "WRPlayerController.h"
#include "WRLand.h"
#include "GameFramework/WorldSettings.h"
#include "WRSiege.h"
#include "WRSporePath.h"
#include "WRCrystalCreatures.h"
#include "WROceanCreatures.h"
#include "WRDeeds.h"
#include "WRSurvival.h"
#include "Wildreach.h"
#include "WRAltar.h"
#include "WRCrafting.h"
#include "WRBuilding.h"
#include "WRAttributeSet.h"
#include "WRCharacter.h"
#include "WRCombatTypes.h"
#include "WRCreature.h"
#include "WRWeapons.h"
#include "WRBoss.h"
#include "WRCombatLibrary.h"
#include "WRLifeSkills.h"
#include "WRWorldDressing.h"
#include "WRWorldSystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "WRGameplayTags.h"
#include "WRGameState.h"
#include "WRInventory.h"
#include "WRPathComponent.h"
#include "WRPlayerState.h"
#include "WRResourceNode.h"
#include "WRSky.h"
#include "WRStatusComponent.h"
#include "WRTuning.h"
#include "WRWater.h"
#include "WRWildlife.h"
#include "AbilitySystemComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/MeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Camera/CameraActor.h"
#include "EngineUtils.h"
#include "LandscapeProxy.h"
#include "GameFramework/HUD.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "WRMainMenu.h"
#include "WRKeyBindings.h"
#include "WRGameMode.h"
#include "WRPlayerUI.h"
#include "WRPadInput.h"
#include "WRReport.h"
#include "WRPerf.h"
#include "WRRaids.h"
#include "WRUIFlow.h"
#include "WRForestCreatures.h"
#include "Kismet/GameplayStatics.h"
#include "WorldPartition/WorldPartitionStreamingSource.h"
#include "Engine/OverlapResult.h"

AWRPlayerController::AWRPlayerController()
{
	bBot = FParse::Param(FCommandLine::Get(), TEXT("wrbot")) || FParse::Param(FCommandLine::Get(), TEXT("wrbotpvp"));
	bBotPvP = FParse::Param(FCommandLine::Get(), TEXT("wrbotpvp"));
	bBotHunt = FParse::Param(FCommandLine::Get(), TEXT("wrbothunt"));
	bBotGather = FParse::Param(FCommandLine::Get(), TEXT("wrbotgather"));
	bBot = bBot || bBotGather;
}

void AWRPlayerController::BeginPlay()
{
	Super::BeginPlay();
	// The island's ground streams in around each player who joins (a server, the host's game too, loads all of it). At
	// the map's 256 m loading range the terrain past that wasn't drawn at all (empty distance from any hill); since 0.7
	// it's x24, the whole island from anywhere, as the host sees it: the landscape's own LODs keep the far ground cheap.
	const float RangeScale = WRTune(TEXT("world.streamingRangeScale"), 24.f);
	if (RangeScale > 1.f)
	{
		FStreamingSourceShape Shape;
		Shape.bUseGridLoadingRange = true;
		Shape.LoadingRangeScale = RangeScale;
		StreamingSourceShapes = { Shape };
	}
	// The stone-and-leather UI for the player at this screen (-oldui keeps the text menus for comparison).
	if (IsLocalController() && GetNetMode() != NM_DedicatedServer && !FParse::Param(FCommandLine::Get(), TEXT("oldui")) && GEngine && GEngine->GameViewport)
	{
		UI = MakeShared<FWRPlayerUI>(this);
	}
	// The game on its own (not connected to anyone) shows the front end over the island.
	if (IsLocalController() && GetNetMode() == NM_Standalone && !bBot && !GIsEditor && !FParse::Param(FCommandLine::Get(), TEXT("nomenu")))
	{
		SWRMainMenu::Open(this);
	}
}

FString AWRPlayerController::ConsoleCommand(const FString& Command, bool bWriteToLog)
{
	if (WRGod::IsQuick(Command))
	{
		ServerCommand(TEXT("quick ") + Command.TrimStartAndEnd());
		return FString();
	}
	return Super::ConsoleCommand(Command, bWriteToLog);
}

void AWRPlayerController::OpenChat()
{
	SWRChatBox::Open(this);
}

void AWRPlayerController::OpenCommandLine()
{
	SWRChatBox::Open(this, TEXT("/"));
}

void AWRPlayerController::ServerChat_Implementation(const FString& Message)
{
	FString Clean = Message.Left(260).TrimStartAndEnd();
	const FString From = PlayerState ? PlayerState->GetPlayerName() : TEXT("?");
	if (Clean.IsEmpty())
	{
		return;
	}
	// The testers' gate word (WRGod::ChatLine): "god-mode" from a verified tester toggles god mode and never reaches chat.
	if (WRGod::ChatLine(this, Clean))
	{
		return;
	}
	// "/fly" and "/ghost" work here too (with the slash: the plain words are just talk).
	if (Clean.StartsWith(TEXT("/")) && WRGod::Quick(this, Clean, true))
	{
		return;
	}
	// The channel, from the line's start (the chat box puts the one its chip shows; anyone can type them).
	uint8 Channel = WRChat::Global;
	FString Target;
	if (Clean.StartsWith(TEXT("/")))
	{
		FString Cmd, Rest;
		if (!Clean.Split(TEXT(" "), &Cmd, &Rest)) { Cmd = Clean; Rest.Reset(); }
		Cmd = Cmd.ToLower();
		Rest.TrimStartAndEndInline();
		if (Cmd == TEXT("/g") || Cmd == TEXT("/all")) Channel = WRChat::Global;
		else if (Cmd == TEXT("/l") || Cmd == TEXT("/local") || Cmd == TEXT("/near")) Channel = WRChat::Local;
		else if (Cmd == TEXT("/c") || Cmd == TEXT("/clan")) Channel = WRChat::Clan;
		else if (Cmd == TEXT("/w") || Cmd == TEXT("/whisper") || Cmd == TEXT("/msg"))
		{
			Channel = WRChat::Whisper;
			if (!Rest.Split(TEXT(" "), &Target, &Rest)) { Target = Rest; Rest.Reset(); }
		}
		else if (Cmd == TEXT("/r") || Cmd == TEXT("/reply"))
		{
			Channel = WRChat::Whisper;
			Target = LastWhisperFrom;
			if (Target.IsEmpty())
			{
				ClientNotify(TEXT("Nobody has whispered to you yet"));
				return;
			}
		}
		else
		{
			ClientNotify(FString(TEXT("Chat: /g everyone, /l nearby, /c your clan, /w name to whisper, /r to reply.")) + (WRGod::IsOwnWorld(this) ? TEXT(" /help lists the commands") : TEXT("")));
			return;
		}
		Clean = Rest.TrimStartAndEnd();
		// (The chip's channel rides in front: "/l god-mode" is the gate word too.)
		if (WRGod::ChatLine(this, Clean) || (Clean.StartsWith(TEXT("/")) && WRGod::Quick(this, Clean, true)))
		{
			return;
		}
	}
	Clean = Clean.Left(FMath::RoundToInt(WRTune(TEXT("chat.maxLength"), 200.f)));
	if (Clean.IsEmpty())
	{
		return;
	}
	// The allowance: chat.perSecond, chat.burst at once (a flood reaches nobody).
	const double Now = GetWorld()->GetTimeSeconds();
	const float Burst = FMath::Max(1.f, WRTune(TEXT("chat.burst"), 5.f));
	if (ChatTokens < 0.f) ChatTokens = Burst;
	ChatTokens = FMath::Min(Burst, ChatTokens + float(Now - ChatTokensAt) * WRTune(TEXT("chat.perSecond"), 1.f));
	ChatTokensAt = Now;
	if (ChatTokens < 1.f)
	{
		ClientNotify(TEXT("Slow down: chat is limited to a line a second"));
		return;
	}
	ChatTokens -= 1.f;
	const FString Channels[] = { TEXT("all"), TEXT("near"), TEXT("clan"), TEXT("whisper"), TEXT("system"), TEXT("whisper") };
	UE_LOG(LogWildreach, Log, TEXT("CHAT [%s%s] %s: %s"), *Channels[Channel], Target.IsEmpty() ? TEXT("") : *(TEXT(" ") + Target), *From, *Clean);
	// A worn title goes before the name: "‹Ember-sworn› Aaron: ..." (WRDeeds).
	const UWRDeedsComponent* Deeds = UWRDeedsComponent::For(PlayerState);
	const FString Shown = Deeds && !Deeds->ActiveTitle.IsEmpty() ? FString::Printf(TEXT("\u2039%s\u203A %s"), *Deeds->ActiveTitle, *From) : From;
	const AWRPlayerState* MyPS = GetPlayerState<AWRPlayerState>();
	if (Channel == WRChat::Clan && (!MyPS || MyPS->ClanName.IsEmpty()))
	{
		ClientNotify(TEXT("You're not in a clan: /g speaks to everyone"));
		return;
	}
	if (Channel == WRChat::Whisper)
	{
		AWRPlayerController* To = nullptr;
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It && !To; ++It)
		{
			AWRPlayerController* PC = Cast<AWRPlayerController>(It->Get());
			if (PC && PC->PlayerState && PC->PlayerState->GetPlayerName().Equals(Target, ESearchCase::IgnoreCase)) To = PC;
		}
		if (!To)
		{
			ClientNotify(FString::Printf(TEXT("Nobody called %s is here"), *Target));
			return;
		}
		if (To == this)
		{
			ClientNotify(TEXT("Whispering to yourself?"));
			return;
		}
		To->LastWhisperFrom = From;
		To->ClientChat(Shown, Clean, WRChat::Whisper);
		ClientChat(To->PlayerState->GetPlayerName(), Clean, WRChat::WhisperSent);
		return;
	}
	const APawn* Me = GetPawn();
	const FVector Here = Me ? Me->GetActorLocation() : (PlayerCameraManager ? PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector);
	const float Range = WRTune(TEXT("chat.localRangeCm"), 4000.f);
	int32 Heard = 0;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AWRPlayerController* PC = Cast<AWRPlayerController>(It->Get());
		if (!PC) continue;
		if (Channel == WRChat::Local && PC != this)
		{
			const APawn* Them = PC->GetPawn();
			if (!Them || FVector::Dist(Them->GetActorLocation(), Here) > Range) continue;
		}
		if (Channel == WRChat::Clan)
		{
			const AWRPlayerState* Their = PC->GetPlayerState<AWRPlayerState>();
			if (!Their || Their->ClanName != MyPS->ClanName) continue;
		}
		PC->ClientChat(Shown, Clean, Channel);
		Heard += PC != this ? 1 : 0;
	}
	if (Channel == WRChat::Local && Heard == 0)
	{
		ClientNotify(TEXT("Nobody is near enough to hear you"));
	}
}

FLinearColor AWRPlayerController::ChatColor(uint8 Channel)
{
	static const TCHAR* const Keys[] = { TEXT("global"), TEXT("local"), TEXT("clan"), TEXT("whisper"), TEXT("system"), TEXT("whisper") };
	static const FColor Defaults[] = { FColor(217, 235, 250), FColor(214, 200, 176), FColor(140, 214, 120), FColor(205, 172, 232), FColor(226, 190, 118), FColor(205, 172, 232) };
	const uint8 C = Channel < 6 ? Channel : 0;
	const FString Hex = FWRTuning::Get().Str(FString::Printf(TEXT("chat.colors.%s"), Keys[C]), TEXT(""));
	return FLinearColor(Hex.IsEmpty() ? Defaults[C] : FColor::FromHex(Hex));
}

void AWRPlayerController::ClientChat_Implementation(const FString& From, const FString& Message, uint8 Channel)
{
	FString Line;
	switch (Channel)
	{
	case WRChat::Local: Line = FString::Printf(TEXT("[Nearby] %s: %s"), *From, *Message); break;
	case WRChat::Clan: Line = FString::Printf(TEXT("[Clan] %s: %s"), *From, *Message); break;
	case WRChat::Whisper: Line = FString::Printf(TEXT("%s whispers: %s"), *From, *Message); break;
	case WRChat::WhisperSent: Line = FString::Printf(TEXT("To %s: %s"), *From, *Message); break;
	default: Line = From.IsEmpty() ? Message : FString::Printf(TEXT("%s: %s"), *From, *Message); break;
	}
	Chat.Add({ Line, GetWorld()->GetTimeSeconds(), Channel });
	const int32 Keep = FMath::Max(8, FMath::RoundToInt(WRTune(TEXT("chat.history"), 50.f)));
	if (Chat.Num() > Keep) Chat.RemoveAt(0, Chat.Num() - Keep);
	if (bBot) BotHeard.Add(FString::Printf(TEXT("%s: %s"), *From, *Message));   // (waitchat)
	UE_LOG(LogWildreach, Log, TEXT("NOTICE chat %s"), *Line);
}

void AWRPlayerController::ReturnToMenu()
{
	if (SWRMainMenu::IsOpen())
	{
		return;
	}
	if (GetNetMode() == NM_Standalone)
	{
		SWRMainMenu::Open(this);
		return;
	}
	// Back to the front end: the game's own map (the round island's since 11-29: GameDefaultMap).
	FString Front;
	if (!GConfig || !GConfig->GetString(TEXT("/Script/EngineSettings.GameMapsSettings"), TEXT("GameDefaultMap"), Front, GEngineIni) || Front.IsEmpty()) Front = TEXT("/Game/Maps/L_Wildreach");
	Front = FPackageName::ObjectPathToPackageName(Front);
	// The host leaving closes the world for everyone: they're told it closed and was saved, a moment before it goes.
	if (AnnounceHostClosing())
	{
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this, Front]() { UGameplayStatics::OpenLevel(this, FName(*Front), true); }),
			FMath::Max(0.1f, WRTune(TEXT("access.hostCloseDelay"), 0.5f)), false);
		return;
	}
	UGameplayStatics::OpenLevel(this, FName(*Front), true);
}

bool AWRPlayerController::AnnounceHostClosing()
{
	if (GetNetMode() != NM_ListenServer || !IsLocalController() || !GetWorld())
	{
		return false;
	}
	int32 Told = 0;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AWRPlayerController* Other = Cast<AWRPlayerController>(It->Get());
		if (Other && Other != this && !Other->IsLocalController())
		{
			Other->ClientHostClosing();
			++Told;
		}
	}
	if (Told > 0)
	{
		if (AWRGameMode* GM = GetWorld()->GetAuthGameMode<AWRGameMode>())
		{
			GM->SaveAllPlayers(false);
			GM->SaveWorld();
		}
		UE_LOG(LogWildreach, Log, TEXT("HOST closing the world: told %d player(s), everyone saved"), Told);
	}
	return Told > 0;
}

void AWRPlayerController::ClientHostClosing_Implementation()
{
	SWRMainMenu::NoteLeaving(TEXT("The world closed"), TEXT("The host closed the world. Everything was saved: join again when they host it."));
}

void AWRPlayerController::ClientWasKicked_Implementation(const FText& KickReason)
{
	const FString Why = KickReason.ToString();
	SWRMainMenu::NoteLeaving(Why.StartsWith(TEXT("Banned")) ? TEXT("Banned") : TEXT("Kicked"), Why.IsEmpty() ? FString(TEXT("The host removed you from the world.")) : Why);
}

void AWRPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	BindKeys();
	if (!KeysChangedHandle.IsValid())
	{
		KeysChangedHandle = FWRKeyBindings::Get().OnChanged.AddWeakLambda(this, [this]() { BindKeys(); });
	}
}

void AWRPlayerController::BindKeys()
{
	if (!InputComponent)
	{
		return;
	}
	InputComponent->KeyBindings.Reset();
	const FWRKeyBindings& Keys = FWRKeyBindings::Get();
	const auto Bind = [this, &Keys](const TCHAR* Action, EInputEvent Event, auto Func)
	{
		const FKey Key = Keys.Key(FName(Action));
		if (Key.IsValid()) InputComponent->BindKey(Key, Event, this, Func);
	};
	Bind(TEXT("LockOn"), IE_Pressed, &AWRPlayerController::LockOnPressed);
	Bind(TEXT("Interact"), IE_Pressed, &AWRPlayerController::InteractPressed);
	Bind(TEXT("Interact"), IE_Released, &AWRPlayerController::InteractReleased);
	Bind(TEXT("Whistle"), IE_Pressed, &AWRPlayerController::WhistlePressed);
	Bind(TEXT("Whistle"), IE_Released, &AWRPlayerController::WhistleReleased);
	Bind(TEXT("LightToggle"), IE_Pressed, &AWRPlayerController::LightTogglePressed);
	Bind(TEXT("Inventory"), IE_Pressed, &AWRPlayerController::ToggleInventory);
	Bind(TEXT("Skills"), IE_Pressed, &AWRPlayerController::ToggleSkills);
	Bind(TEXT("Paths"), IE_Pressed, &AWRPlayerController::TogglePaths);
	Bind(TEXT("BackToMenu"), IE_Pressed, &AWRPlayerController::ReturnToMenu);
	Bind(TEXT("Map"), IE_Pressed, &AWRPlayerController::ToggleMap);
	Bind(TEXT("Clan"), IE_Pressed, &AWRPlayerController::ToggleClan);
	Bind(TEXT("Quests"), IE_Pressed, &AWRPlayerController::ToggleQuests);
	Bind(TEXT("Artifacts"), IE_Pressed, &AWRPlayerController::ToggleArtifacts);
	Bind(TEXT("Deeds"), IE_Pressed, &AWRPlayerController::ToggleDeeds);
	Bind(TEXT("Chat"), IE_Pressed, &AWRPlayerController::OpenChat);
	// "/" opens the chat line with the slash typed: /fly, /tp... So does ~ in a build without the engine's console (the
	// players' one).
	if (Keys.WhoUses(EKeys::Slash).IsNone()) InputComponent->BindKey(EKeys::Slash, IE_Pressed, this, &AWRPlayerController::OpenCommandLine);
#if !ALLOW_CONSOLE
	if (Keys.WhoUses(EKeys::Tilde).IsNone()) InputComponent->BindKey(EKeys::Tilde, IE_Pressed, this, &AWRPlayerController::OpenCommandLine);
#endif
	Bind(TEXT("Build"), IE_Pressed, &AWRPlayerController::ToggleBuildMenu);
	Bind(TEXT("Snap"), IE_Pressed, &AWRPlayerController::ToggleSnap);
	Bind(TEXT("Demolish"), IE_Pressed, &AWRPlayerController::ToggleDemolish);
	Bind(TEXT("BuildCopy"), IE_Pressed, &AWRPlayerController::CopyAimedPiece);
	// The old text menus' keys (bots and -oldui still use them); Esc always closes what's open.
	InputComponent->BindKey(EKeys::Up, IE_Pressed, this, &AWRPlayerController::MenuUp);
	InputComponent->BindKey(EKeys::Down, IE_Pressed, this, &AWRPlayerController::MenuDown);
	InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &AWRPlayerController::MenuConfirmKey);
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AWRPlayerController::EscapePressed);
	// Keys that pass a value: lambdas through FInputKeyBinding.
	const auto BindLambda = [this](const FKey& Key, EInputEvent Event, TFunction<void()> Fn)
	{
		if (!Key.IsValid()) return;
		FInputKeyBinding KB(FInputChord(Key), Event);
		KB.KeyDelegate.GetDelegateForManualSet().BindWeakLambda(this, MoveTemp(Fn));
		InputComponent->KeyBindings.Add(KB);
	};
	BindLambda(Keys.Key(TEXT("Crafting")), IE_Pressed, [this]() { OpenJournal(EWRMenu::Craft); });
	// (F1, the controls page, and F8, the report, are caught by the pad's input processor so they work in every menu.)
	// The pad's gameplay buttons (Data/gamepad.json) that aren't the character's: one verb each (COMBAT-AND-LESSONS L4).
	const FWRPadLayout& Pad = FWRPadLayout::Get();
	const auto PadPress = [this, &BindLambda, &Pad](const TCHAR* Verb, TFunction<void()> Fn)
	{
		BindLambda(Pad.Key(FName(Verb)), IE_Pressed, [this, Fn]() { if (WRInput::AllowPress(this)) Fn(); });
	};
	BindLambda(Pad.Key(TEXT("Interact")), IE_Pressed, [this]() { InteractPressed(); });
	BindLambda(Pad.Key(TEXT("Interact")), IE_Released, [this]() { InteractReleased(); });
	PadPress(TEXT("LockOn"), [this]() { ToggleLockOn(); });
	PadPress(TEXT("QuickFire"), [this]() { if (UI) UI->PadQuickFire(); });
	BindLambda(Pad.Key(TEXT("QuickFire")), IE_Released, [this]() { if (UI) UI->ReleaseQuickSlot(); });
	PadPress(TEXT("QuickPrev"), [this]() { if (AWRCharacter* C = Cast<AWRCharacter>(GetPawn()); C && C->IsAimingRanged()) C->CycleAmmo(-1); else if (UI) UI->PadQuickStep(-1); });
	// D-pad right: a tap is the next ability (ammo while aiming), a hold the item wheel (FWRPlayerUI::ItemWheelKey).
	PadPress(TEXT("QuickNext"), [this]() { if (UI) UI->ItemWheelKey(true); });
	BindLambda(Pad.Key(TEXT("QuickNext")), IE_Released, [this]() { if (UI) UI->ItemWheelKey(false); });
	// D-pad down: a tap steps the belt, a hold two-hands the weapon (combat.md 2.1: a hold is its own verb, never a chord).
	BindLambda(Pad.Key(TEXT("BeltNext")), IE_Pressed, [this]() { if (WRInput::AllowPress(this)) BeginTwoHandHold(true); });
	BindLambda(Pad.Key(TEXT("BeltNext")), IE_Released, [this]() { EndTwoHandHold(true); });
	BindLambda(Keys.Key(TEXT("TwoHand")), IE_Pressed, [this]() { if (WRInput::AllowPress(this)) BeginTwoHandHold(false); });
	BindLambda(Keys.Key(TEXT("TwoHand")), IE_Released, [this]() { EndTwoHandHold(false); });
	PadPress(TEXT("UseBelt"), [this]() { if (UI) UI->PadBeltUse(); });
	for (int32 i = 0; i < 8; ++i)
	{
		BindLambda(Keys.Key(FName(*FString::Printf(TEXT("Hotbar%d"), i + 1))), IE_Pressed, [this, i]()
		{
			if (UI) UI->SelectHotbar(i);
			else if (AWRCharacter* C = Cast<AWRCharacter>(GetPawn())) { C->PressAbilityInput(static_cast<EWRAbilityInput>(static_cast<int32>(EWRAbilityInput::Slot1) + i)); C->ReleaseAbilityInput(static_cast<EWRAbilityInput>(static_cast<int32>(EWRAbilityInput::Slot1) + i)); }
		});
	}
	for (int32 W = 0; W < 2; ++W)
	{
		const FKey WheelKey = Keys.Key(W == 0 ? TEXT("Wheel1") : TEXT("Wheel2"));
		BindLambda(WheelKey, IE_Pressed, [this, W]() { if (UI) UI->WheelKey(W, true); });
		BindLambda(WheelKey, IE_Released, [this, W]() { if (UI) UI->WheelKey(W, false); });
	}
	// Abilities with their own keys (Settings > Controls, "Own keys" or "Both").
	if (Keys.GetCastMode() != EWRCastMode::Wheel)
	{
		for (const FWRActionKey& A : Keys.Actions())
		{
			if (A.Group != TEXT("Abilities") || !A.Key.IsValid()) continue;
			const FName Node(*A.Id.ToString().RightChop(8));   // "Ability." + path.node
			BindLambda(A.Key, IE_Pressed, [this, Node]() { if (UI) UI->CastAbilityHeld(Node); });
			BindLambda(A.Key, IE_Released, [this]() { if (UI) UI->ReleaseQuickSlot(); });
		}
	}
}

void AWRPlayerController::InteractPressed()
{
	// (Menus keep E: it closes a chest or a station's screen.) Just after leaving a mode, the press that left it doesn't act.
	if (Menu == EWRMenu::None && !WRInput::AllowPress(this)) return;
	// At a siege engine of yours (WRSiege; Aaron 11-16 r-packup): a tap takes a post or steps off it, a hold packs it up
	// (FWRPlayerUI::SiegeKey). On someone else's: a tap as before (step off, or take a post).
	if (Menu == EWRMenu::None)
	{
		AWRSiegeEngine* On = FWRSiege::CrewingOf(GetPawn());
		AWRSiegeEngine* Near = On ? On : FWRSiege::NearOf(GetPawn(), WRTune(TEXT("siege.packReachCm"), 350.f));
		const bool bMine = Near && PlayerState && (Near->OwnerName == PlayerState->GetPlayerName() || !Near->PackBlock(GetPawn()).StartsWith(TEXT("It's ")));
		if (UI && Near && bMine)
		{
			UI->SiegeKey(true, Near);
			return;
		}
		if (On)
		{
			ServerCommand(TEXT("siege leave"));
			return;
		}
	}
	if (UI && Menu == EWRMenu::None)
	{
		// Your own tame in front of you: hold for the order wheel, tap for the usual (see FWRPlayerUI::TameKey).
		AWRCreature* Tame = FindNearbyCreature(true);
		AWRCreature* Wild = FindNearbyCreature(false, 400.f);
		const APawn* Me = GetPawn();
		if (Tame && Me && (!Wild || FVector::Dist2D(Tame->GetActorLocation(), Me->GetActorLocation()) < FVector::Dist2D(Wild->GetActorLocation(), Me->GetActorLocation())))
		{
			UI->TameKey(true);
			return;
		}
		// Your own (or your clan's) code-lock door: hold for its keypad, tap to open or shut it (FWRPlayerUI::DoorKey).
		AActor* UseTarget = FindUseTarget();
		AWRBuildPiece* Door = Cast<AWRBuildPiece>(UseTarget);
		const FWRPieceDef* DoorDef = Door ? Door->GetDef() : nullptr;
		if (DoorDef && DoorDef->bLockable && !(Wild && Me && FVector::Dist2D(Wild->GetActorLocation(), Me->GetActorLocation()) < FVector::Dist2D(Door->GetActorLocation(), Me->GetActorLocation()))
			&& Door->SeemsShared(this))
		{
			UI->DoorKey(true, Door);
			return;
		}
		// Nothing in front to use, but tames of yours in earshot: hold for the whistle's wheel (the pad has no Whistle
		// button), tap to interact as usual (on release).
		if (!UseTarget && !Wild && TamesInEarshot() > 0)
		{
			UI->TameKey(true, true);
			return;
		}
	}
	WRInteract();
}

void AWRPlayerController::LightTogglePressed()
{
	// The torch or lantern in the Light slot on / off (or the first one in the bag into it). On a pad: its belt slot.
	if (Menu == EWRMenu::None && WRInput::AllowPress(this)) SendCommand(TEXT("light"));
}

void AWRPlayerController::WhistlePressed()
{
	if (UI && Menu == EWRMenu::None && WRInput::AllowPress(this)) UI->WhistleKey(true);
}

void AWRPlayerController::WhistleReleased()
{
	if (UI) UI->WhistleKey(false);
}

int32 AWRPlayerController::TamesInEarshot(TArray<AWRCreature*>* Out) const
{
	const APawn* Me = GetPawn();
	const APlayerState* PS = PlayerState;
	if (!Me || !PS)
	{
		return 0;
	}
	const float Range = WRTune(TEXT("taming.whistleRange"), 3000.f);
	TArray<AWRCreature*> Found;
	for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
	{
		if (It->IsAlive() && It->TamedBy == PS->GetPlayerName() && !It->Rider.IsValid() && FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()) < Range)
		{
			Found.Add(*It);
		}
	}
	Found.Sort([Me](const AWRCreature& A, const AWRCreature& B) { return FVector::DistSquared(A.GetActorLocation(), Me->GetActorLocation()) < FVector::DistSquared(B.GetActorLocation(), Me->GetActorLocation()); });
	if (Out) *Out = Found;
	return Found.Num();
}

void AWRPlayerController::InteractReleased()
{
	if (UI)
	{
		UI->TameKey(false);
		UI->DoorKey(false, nullptr);
		UI->SiegeKey(false, nullptr);
	}
	// A hand on a Mossmaul's moss (the Nature path's calm, WRForestCreatures): letting go stops it (a tap feeds instead).
	if (FWRForestAI::PathTameNear(this))
	{
		ServerCommand(TEXT("world fpathtame"));
	}
	// A hand on a Prismback's plates (the Arcane path's ward, WRCrystalCreatures): the same.
	if (FWRCrystalAI::PathTameNear(this))
	{
		ServerCommand(TEXT("world cpathtame"));
	}
	// A hand on a Sporestalker's crest (the Spore path's calm, WRSporePath): the same.
	if (WRSporePath::PathTameNear(this))
	{
		ServerCommand(TEXT("world spathtame"));
	}
	// A hand on a Reefjaw's snout (the Tide path's calm) or in a sleeping Wavecharger's pouch (WROceanCreatures): the same.
	if (FWROceanAI::PathTameNear(this))
	{
		ServerCommand(TEXT("world opathtame"));
	}
}

void AWRPlayerController::OpenDoorKeypad(AWRBuildPiece* Door)
{
	if (!Door || Menu != EWRMenu::None) return;
	Menu = EWRMenu::Door;
	MenuPiece = Door;
	MenuIndex = 0;
	UE_LOG(LogWildreach, Log, TEXT("DOOR keypad for %s's door (%s)"), *Door->OwnerName, Door->SeemsShared(this) ? TEXT("theirs: set or remove the code") : TEXT("enter the code"));
}

void AWRPlayerController::OpenJournal(EWRMenu Tab)
{
	if (!UI)
	{
		if (Tab == EWRMenu::Craft) ToggleBuildMenu();   // the old Build & craft list
		return;
	}
	if (Menu == Tab)
	{
		MenuClose();
		return;
	}
	// Crafting opens at the station you stand by (or by hand).
	if (Tab == EWRMenu::Craft && Menu != EWRMenu::Craft) MenuStation = FindNearbyStation();
	Menu = Tab;
	MenuIndex = 0;
}

void AWRPlayerController::SetMenu(EWRMenu NewMenu)
{
	if (NewMenu == EWRMenu::None)
	{
		MenuClose();
		return;
	}
	OpenJournal(NewMenu);
}

void AWRPlayerController::ShowLocalNotice(const FString& Message)
{
	Notice = Message;
	NoticeTime = GetWorld()->GetTimeSeconds();
	if (UI) UI->NoteNotice(Message);
}

void AWRPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (KeysChangedHandle.IsValid())
	{
		FWRKeyBindings::Get().OnChanged.Remove(KeysChangedHandle);
		KeysChangedHandle.Reset();
	}
	UI.Reset();
	Super::EndPlay(Reason);
}

void AWRPlayerController::UsePotion() { ServerCommand(TEXT("use potion")); }
void AWRPlayerController::UseFood() { ServerCommand(TEXT("use food")); }
void AWRPlayerController::UseDrink() { ServerCommand(TEXT("use drink")); }
void AWRPlayerController::WRTeleport(float X, float Y) { ServerCommand(FString::Printf(TEXT("tp %.0f %.0f"), X, Y)); }
void AWRPlayerController::WRLook(float Yaw, float Pitch) { SetControlRotation(FRotator(Pitch, Yaw, 0.f)); }

void AWRPlayerController::WRWalkTo(float X, float Y, float Radius)
{
	bWalking = true;
	WalkRadius = Radius > 0.f ? Radius : 400.f;
	WalkTarget = FVector2D(X, Y);
	WalkStart = WalkLastProgress = WalkNextLog = BotClock;
	WalkBestDist = TNumericLimits<float>::Max();
	WalkLastHere = FVector::ZeroVector;
	WalkDetourUntil = -1.f;
	WalkDetours = 0;
	UE_LOG(LogWildreach, Log, TEXT("WALK start toward (%.0f, %.0f)"), X, Y);
}

void AWRPlayerController::WRRanged(int32 bOn) { if (AWRCharacter* C = Cast<AWRCharacter>(GetPawn())) C->SetRangedMode(bOn != 0); }
void AWRPlayerController::WRAim(int32 bOn) { if (AWRCharacter* C = Cast<AWRCharacter>(GetPawn())) C->SetAiming(bOn != 0); }
void AWRPlayerController::WRBody(FName Sex, int32 Face, int32 Build) { if (AWRCharacter* C = Cast<AWRCharacter>(GetPawn())) C->TestLook(Sex, uint8(FMath::Clamp(Face, 0, 255)), uint8(FMath::Clamp(Build, 0, 2))); }
void AWRPlayerController::WRFire() { if (AWRCharacter* C = Cast<AWRCharacter>(GetPawn())) C->FireRanged(); }
void AWRPlayerController::WRAmmo(int32 Dir) { if (AWRCharacter* C = Cast<AWRCharacter>(GetPawn())) C->CycleAmmo(Dir); }
void AWRPlayerController::WRHold(float Seconds) { ServerCommand(FString::Printf(TEXT("hold %.1f"), Seconds)); }
void AWRPlayerController::WRClearCreatures() { ServerCommand(TEXT("clearcreatures")); }
void AWRPlayerController::WRHour(float Hour) { ServerCommand(FString::Printf(TEXT("hour %.2f"), Hour)); }
void AWRPlayerController::WRWildlife() { ServerCommand(TEXT("wildlife")); }
void AWRPlayerController::WRStreaming()
{
	// This machine's own view (not the server's): the landscape pieces loaded here and the box they cover.
	int32 Pieces = 0, Components = 0;
	FBox Area(ForceInit);
	for (TActorIterator<ALandscapeProxy> It(GetWorld()); It; ++It)
	{
		++Pieces;
		Components += It->LandscapeComponents.Num();
		Area += It->GetComponentsBoundingBox(true);
	}
	int32 Actors = 0;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It) ++Actors;
	const TCHAR* Mode = GetNetMode() == NM_Client ? TEXT("client") : GetNetMode() == NM_ListenServer ? TEXT("listen host") : GetNetMode() == NM_DedicatedServer ? TEXT("server") : TEXT("standalone");
	UE_LOG(LogWildreach, Log, TEXT("STREAMING %s: %d landscape pieces (%d components) loaded, covering X %.0f..%.0f m, Y %.0f..%.0f m; %d actors; range x%.1f"),
		Mode, Pieces, Components, Area.IsValid ? Area.Min.X / 100.f : 0.f, Area.IsValid ? Area.Max.X / 100.f : 0.f, Area.IsValid ? Area.Min.Y / 100.f : 0.f, Area.IsValid ? Area.Max.Y / 100.f : 0.f,
		Actors, WRTune(TEXT("world.streamingRangeScale"), 24.f));
}
void AWRPlayerController::WRTameDev(const FString& What) { ServerCommand(TEXT("tamedev ") + What); }
void AWRPlayerController::WRSpawnAt(FName Creature, float X, float Y) { ServerCommand(FString::Printf(TEXT("spawnat %s %.0f %.0f"), *Creature.ToString(), X, Y)); }
void AWRPlayerController::WRCreatureHP(FName Creature, float Fraction) { ServerCommand(FString::Printf(TEXT("creaturehp %s %.3f"), *Creature.ToString(), Fraction)); }
void AWRPlayerController::WRCreatureDrive(FName Creature, float Yaw, float Seconds, float Scale)
{
	ServerCommand(FString::Printf(TEXT("creaturedrive %s %.2f %.3f %.3f"), *Creature.ToString(), Yaw, Seconds, Scale));
}
void AWRPlayerController::WRCreatureFace(FName Creature, float Yaw) { ServerCommand(FString::Printf(TEXT("creatureface %s %.2f"), *Creature.ToString(), Yaw)); }
void AWRPlayerController::WRCreatureAttack(FName Creature) { ServerCommand(FString::Printf(TEXT("creatureattack %s"), *Creature.ToString())); }
void AWRPlayerController::WRCreatureFlinch(FName Creature) { ServerCommand(FString::Printf(TEXT("creatureflinch %s"), *Creature.ToString())); }
void AWRPlayerController::WRCreatureFree(FName Creature) { ServerCommand(FString::Printf(TEXT("creaturefree %s"), *Creature.ToString())); }

void AWRPlayerController::WRArtGhost(int32 bOn)
{
	AActor* Target = ArtCamTarget.Get();
	if (!Target) return;
	TArray<AActor*> Parts{ Target };
	Target->GetAttachedActors(Parts, false, true);
	int32 Count = 0;
	for (AActor* Part : Parts)
	{
		TInlineComponentArray<UPrimitiveComponent*> Prims(Part);
		for (UPrimitiveComponent* P : Prims)
		{
			// (Out of the depth pass too: left in it, the body still hid what's behind it and came out a black shape, and
			// a dark creature matched its own silhouette, 12-08.)
			P->SetRenderInMainPass(bOn == 0);
			P->SetRenderInDepthPass(bOn == 0);
			++Count;
		}
	}
	UE_LOG(LogWildreach, Log, TEXT("ART %s: %d parts %s"), *GetNameSafe(Target), Count, bOn ? TEXT("not drawn (shadows kept)") : TEXT("drawn"));
}

void AWRPlayerController::WRArtHold(int32 bOn)
{
	AActor* Target = ArtCamTarget.Get();
	if (!Target) return;
	TArray<AActor*> Parts{ Target };
	Target->GetAttachedActors(Parts, false, true);
	// (Not quite 0: a tick's delta divides by it here and there.)
	for (AActor* Part : Parts) Part->CustomTimeDilation = bOn ? 0.0001f : 1.f;
	UE_LOG(LogWildreach, Log, TEXT("ART %s %s"), *GetNameSafe(Target), bOn ? TEXT("held still") : TEXT("let go"));
}

void AWRPlayerController::WRHideMe(int32 bHide)
{
	if (APawn* Me = GetPawn())
	{
		Me->SetActorHiddenInGame(bHide != 0);
		TArray<AActor*> Held;
		Me->GetAttachedActors(Held, true, true);
		for (AActor* Actor : Held)
		{
			Actor->SetActorHiddenInGame(bHide != 0);
		}
	}
}
void AWRPlayerController::WRSky()
{
	const UWRSkySubsystem* Sub = GetWorld()->GetSubsystem<UWRSkySubsystem>();
	const AWRSky* Sky = Sub ? Sub->GetSky() : nullptr;
	UE_LOG(LogWildreach, Log, TEXT("SKY %s"), Sky ? *Sky->Describe() : TEXT("none (no sky in this world)"));
}

void AWRPlayerController::WRAimAt(FName Creature)
{
	APawn* Me = GetPawn();
	if (!Me)
	{
		return;
	}
	AActor* Best = nullptr;
	float BestDist = TNumericLimits<float>::Max();
	for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
	{
		const float Dist = FVector::Dist(It->GetActorLocation(), Me->GetActorLocation());
		if (It->IsAlive() && (Creature.IsNone() || It->CreatureId == Creature) && Dist < BestDist)
		{
			BestDist = Dist;
			Best = *It;
		}
	}
	if (Best)
	{
		FVector ViewLoc;
		FRotator ViewRot;
		GetPlayerViewPoint(ViewLoc, ViewRot);
		const AWRCharacter* Survivor = Cast<AWRCharacter>(Me);
		FVector At = Best->GetActorLocation();
		if (const FWRItemDef* Gun = Survivor && Survivor->IsRangedOut() ? FWRItemRegistry::Get().Find(Survivor->GetRangedItem()) : nullptr)
		{
			// Hold over for the shot's drop, as a player would.
			const float Flight = FVector::Dist(At, Me->GetActorLocation() + FVector(0.f, 0.f, 55.f)) / FMath::Max(100.f, Gun->ProjectileSpeed);
			At.Z += 0.5f * FMath::Abs(GetWorld()->GetGravityZ()) * Gun->ProjectileGravity * Flight * Flight;
		}
		// The survivor's crosshair camera, even while the art camera is the view.
		SetControlRotation(Survivor ? Survivor->AimRotationAt(At) : (At - ViewLoc).Rotation());
	}
}

void AWRPlayerController::WRGive(FName Item, int32 Count) { ServerCommand(FString::Printf(TEXT("give %s %d"), *Item.ToString(), FMath::Max(1, Count))); }
void AWRPlayerController::WRHearthLevel(int32 Level) { ServerCommand(FString::Printf(TEXT("hearthlevel %d"), Level)); }

AWRBossAltar* AWRPlayerController::FindNearbyAltar() const
{
	const APawn* Self = GetPawn();
	if (!Self)
	{
		return nullptr;
	}
	AWRBossAltar* Best = nullptr;
	float BestDist = AWRBossAltar::InteractRange;
	for (TActorIterator<AWRBossAltar> It(GetWorld()); It; ++It)
	{
		const float Dist = FVector::Dist2D(It->GetActorLocation(), Self->GetActorLocation());
		if (Dist < BestDist)
		{
			BestDist = Dist;
			Best = *It;
		}
	}
	return Best;
}

void AWRPlayerController::ClientNotify_Implementation(const FString& Message)
{
	Notice = Message;
	NoticeTime = GetWorld()->GetTimeSeconds();
	if (UI)
	{
		UI->NoteNotice(Message);
	}
	UE_LOG(LogWildreach, Log, TEXT("NOTICE %s"), *Message);
}

void AWRPlayerController::ClientRaid_Implementation(FName Portrait, const FString& Title, const FString& Message, uint8 Stage)
{
	if (Stage == 0 && UI && UI->GetFlow())
	{
		// The card says it all: no centre notice as well (it sat under the card and showed through it).
		Notice = Message;
		NoticeTime = GetWorld()->GetTimeSeconds();
		UE_LOG(LogWildreach, Log, TEXT("NOTICE %s"), *Message);
		UI->GetFlow()->ShowRaid(Portrait, Title, Message);
		return;
	}
	if (Stage == 2) RaidTrackAt = -100.0;   // over: the tracker goes at once
	ClientNotify_Implementation(Message);
}

void AWRPlayerController::ClientRaidTrack_Implementation(uint8 Stage, uint8 Left, uint8 Total, float Seconds, const FString& Way)
{
	if (RaidTrackAt < 0.0 || RaidTrackStage != Stage || RaidTrackLeft != Left)
	{
		UE_LOG(LogWildreach, Log, TEXT("RAIDTRACK stage %d, %d of %d left, %.0f s, from the %s"), Stage, Left, Total, Seconds, *Way);
	}
	RaidTrackStage = Stage;
	RaidTrackLeft = Left;
	RaidTrackTotal = Total;
	RaidTrackSeconds = Seconds;
	RaidTrackWay = Way;
	RaidTrackAt = GetWorld()->GetTimeSeconds();
}

bool AWRPlayerController::GetRaidTrack(uint8& OutStage, int32& OutLeft, int32& OutTotal, float& OutSeconds, FString& OutWay) const
{
	const double Since = GetWorld()->GetTimeSeconds() - RaidTrackAt;
	// Sent every raid step (raid.stepSeconds): a few missed means it's over, or you left the claim's people.
	if (RaidTrackAt < 0.0 || Since > FMath::Max(6.f, WRTune(TEXT("raid.stepSeconds"), 2.f) * 3.f)) return false;
	OutStage = RaidTrackStage;
	OutLeft = RaidTrackLeft;
	OutTotal = RaidTrackTotal;
	OutSeconds = FMath::Max(0.f, RaidTrackSeconds - static_cast<float>(Since));
	OutWay = RaidTrackWay;
	return true;
}

void AWRPlayerController::WRBotPause(int32 bPause)
{
	bBotPaused = bPause != 0;
	if (bBotPaused)
	{
		SetLockTarget(nullptr);  // otherwise lock-on keeps steering the camera
	}
}

void AWRPlayerController::WRGather(const FString& What)
{
	bBotGather = What != TEXT("off");
	BotGatherGroup = bBotGather ? What.ToLower() : FString(TEXT("node"));
	SetLockTarget(nullptr);
}

void AWRPlayerController::WRArtCam(FName Creature, float Yaw)
{
	ArtCamTarget = nullptr;
	const APawn* Self = GetPawn();
	float BestDist = TNumericLimits<float>::Max();
	if (Creature == TEXT("me"))
	{
		ArtCamTarget = GetPawn();  // the player's own body (art checks)
		BestDist = 0.f;
	}
	if (Self && (Creature == TEXT("folk") || Creature == TEXT("walker")))   // the nearest townsperson, or the nearest one walking
	{
		for (TActorIterator<AWRWorldNpc> It(GetWorld()); It; ++It)
		{
			const float Dist = FVector::Dist(It->GetActorLocation(), Self->GetActorLocation());
			if (Dist >= BestDist || (Creature == TEXT("walker") && It->GetVelocity().SizeSquared2D() < 2500.f)) continue;
			BestDist = Dist;
			ArtCamTarget = *It;
		}
		if (ArtCamTarget.IsValid()) BestDist = 0.f;
	}
	AWRCreature* AnyOfId = nullptr;
	for (TActorIterator<AWRCreature> It(GetWorld()); It && Self && BestDist > 0.f; ++It)
	{
		const float Dist = FVector::Dist(It->GetActorLocation(), Self->GetActorLocation());
		if (It->CreatureId != Creature) continue;
		if (!AnyOfId) AnyOfId = *It;
		if ((It->IsAlive() || It->IsHarvestableBody()) && Dist < BestDist)  // a body too (art checks)
		{
			BestDist = Dist;
			ArtCamTarget = *It;
		}
	}
	// None alive nor a body, but one there: that one, and say so (12-08: the Sailbell's portrait showed only its shadow,
	// the camera left on the hidden survivor's view).
	if (!ArtCamTarget.IsValid() && AnyOfId)
	{
		ArtCamTarget = AnyOfId;
		UE_LOG(LogWildreach, Log, TEXT("ART cam: no %s alive or a body; framing %s anyway (health %.0f)"), *Creature.ToString(), *AnyOfId->GetName(),
			AnyOfId->GetAttributes() ? AnyOfId->GetAttributes()->GetHealth() : -1.f);
	}
	else if (!ArtCamTarget.IsValid() && Creature != TEXT("me"))
	{
		UE_LOG(LogWildreach, Log, TEXT("ART cam: no %s here"), *Creature.ToString());
	}
	if (!ArtCamTarget.IsValid())
	{
		if (Self)
		{
			SetViewTarget(GetPawn());
		}
		return;
	}
	if (!ArtCam)
	{
		ArtCam = GetWorld()->SpawnActor<ACameraActor>();
	}
	ArtCamYaw = Yaw;
	SetViewTarget(ArtCam);
	UpdateArtCam(0.f);
	if (bArtMask) WRArtMask(1);  // a new subject goes into the mask too
}

namespace WRArtMaskImpl
{
	/** A part that goes into the portrait's mask: a visible mesh (body, tack, hair, a held weapon) drawn solid. Not a
	 *  collision shape, a sprite or a see-through card (a glow, a wing blur): one of those put its whole square of the
	 *  frame into the mask (12-07, Nullwing's icon came out as the frame inside a frame). */
	bool Maskable(const UPrimitiveComponent* P)
	{
		if (!P || !P->IsVisible() || !P->IsA<UMeshComponent>()) return false;
		// Any solid slot (only those draw into custom depth): a body whose first slot is its see-through glow is still a
		// body (12-08: Raiju's and Sailbell's portraits had nothing in their masks, the glow being slot 0).
		const int32 N = FMath::Max(1, P->GetNumMaterials());
		for (int32 i = 0; i < N; ++i)
		{
			const UMaterialInterface* M = P->GetMaterial(i);
			const EBlendMode B = M ? M->GetBlendMode() : BLEND_Opaque;
			if (B != BLEND_Translucent && B != BLEND_Additive && B != BLEND_Modulate) return true;
		}
		return false;
	}
}

void AWRPlayerController::UpdateArtCam(float DeltaTime)
{
	const AActor* Target = ArtCamTarget.Get();
	if (!Target || !ArtCam)
	{
		return;
	}
	// The mask (WRArtMask) takes the subject's parts as they come: a body still loading shows its art a moment after the
	// mask was set (12-07: Nullwing's did, and its icon came out as the whole frame).
	if (bArtMask && DeltaTime > 0.f)
	{
		TArray<AActor*> Parts{ const_cast<AActor*>(Target) };
		Target->GetAttachedActors(Parts, false, true);
		for (AActor* Part : Parts)
		{
			TInlineComponentArray<UPrimitiveComponent*> Prims(Part);
			for (UPrimitiveComponent* P : Prims)
			{
				if (!P->bRenderCustomDepth && WRArtMaskImpl::Maskable(P)) P->SetRenderCustomDepth(true);
			}
		}
	}
	// Far enough to fit the whole creature, a little above it, swinging with its facing so the angle stays put.
	FVector Origin, Extent;
	Target->GetActorBounds(true, Origin, Extent);
	// A creature's art, not its capsule: a moth's wings or a boss's arms reach well past it.
	// (The visible one with a model: a creature also carries the character's own empty mesh.)
	const USkeletalMeshComponent* Art = nullptr;
	if (Target->IsA<AWRCreature>())
	{
		TInlineComponentArray<USkeletalMeshComponent*> Meshes(Target);
		for (const USkeletalMeshComponent* M : Meshes)
		{
			Art = !Art && M->IsVisible() && M->GetSkeletalMeshAsset() ? M : Art;
		}
	}
	if (Art)
	{
		// The model's own size (the physics bodies can be far smaller, a moth's wings have none), carried along as far as
		// the animation moves its bones off their rest places (a moth hovers well above where its model rests).
		const FBoxSphereBounds Model = Art->GetSkeletalMeshAsset()->GetImportedBounds().TransformBy(Art->GetComponentTransform());
		const FReferenceSkeleton& Ref = Art->GetSkeletalMeshAsset()->GetRefSkeleton();
		TArray<FTransform> RefCS;
		RefCS.SetNum(Ref.GetNum());
		FVector Moved = FVector::ZeroVector;
		for (int32 Bone = 0; Bone < Ref.GetNum(); ++Bone)
		{
			const int32 Parent = Ref.GetParentIndex(Bone);
			RefCS[Bone] = Parent == INDEX_NONE ? Ref.GetRefBonePose()[Bone] : Ref.GetRefBonePose()[Bone] * RefCS[Parent];
			Moved += Art->GetBoneLocation(Ref.GetBoneName(Bone)) - Art->GetComponentTransform().TransformPosition(RefCS[Bone].GetLocation());
		}
		Origin = Model.Origin + Moved / FMath::Max(1, Ref.GetNum());
		Extent = Model.BoxExtent;
	}
	const float Size = FMath::Max3(Extent.X, Extent.Y, Extent.Z);
	if (bArtCamFixed && DeltaTime > 0.f)
	{
		if (!bArtCamFrozen) ArtCam->SetActorRotation((Origin - ArtCam->GetActorLocation()).Rotation());  // held in place, just watching
		return;
	}
	// Locked to where the subject is (it stays in frame however fast it runs); only the angle it looks from eases round
	// when the subject turns.
	const float WantAngle = Target->GetActorRotation().Yaw + ArtCamYaw;
	ArtCamAngle = DeltaTime > 0.f ? ArtCamAngle + FMath::FInterpTo(0.f, FMath::FindDeltaAngleDegrees(ArtCamAngle, WantAngle), DeltaTime, 4.f) : WantAngle;
	const FVector Dir = FRotator(0.f, ArtCamAngle, 0.f).Vector();
	const float Back = Size * WRTune(TEXT("artCam.sizes"), 3.2f) + WRTune(TEXT("artCam.extra"), 150.f);  // videos frame tighter
	FVector Goal = Origin + Dir * Back + FVector(0.f, 0.f, Size * 0.6f);
	// Never in the ground: on a slope the side it looks from can be higher than the creature stands.
	FHitResult Ground;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(WRArtCam), false, Target);
	if (GetWorld()->LineTraceSingleByObjectType(Ground, FVector(Goal.X, Goal.Y, Origin.Z + Size * 2.f + 100.f), Goal - FVector(0.f, 0.f, 300.f), FCollisionObjectQueryParams(ECC_WorldStatic), Query))
	{
		Goal.Z = FMath::Max(Goal.Z, Ground.ImpactPoint.Z + 30.f);
	}
	FVector At = Goal;
	if (DeltaTime > 0.f)
	{
		At.Z = FMath::FInterpTo(ArtCam->GetActorLocation().Z, Goal.Z, DeltaTime, 6.f);  // over a ledge or a ramp's foot, glides
	}
	ArtCam->SetActorLocationAndRotation(At, (Origin - At).Rotation());
}

void AWRPlayerController::WRView(FName Mode)
{
	if (AWRCharacter* Survivor = Cast<AWRCharacter>(GetPawn()))
	{
		Survivor->SetFirstPerson(Mode == TEXT("fp"));
	}
}
void AWRPlayerController::WRGoToAltar(FName Path) { ServerCommand(FString::Printf(TEXT("gotoaltar %s"), *Path.ToString())); }

void AWRPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (!IsLocalController())
	{
		return;
	}
	if (bBot)
	{
		TickBot(DeltaTime);
	}
	UpdateArtCam(DeltaTime);
	TickRecord();
	if (IsPlacing())
	{
		UpdatePlacement();
	}
	UpdateBuildTint(DeltaTime);
	UpdateLockOn(DeltaTime);
	if (UI)
	{
		UI->Tick(DeltaTime);
	}
}

// ---------------------------------------------------------------- lock-on

AWRCharacterBase* AWRPlayerController::FindTarget(float MaxDistance, float MaxAngleDegrees) const
{
	const AWRCharacterBase* Self = Cast<AWRCharacterBase>(GetPawn());
	if (!Self)
	{
		return nullptr;
	}
	const FVector ViewDir = GetControlRotation().Vector().GetSafeNormal2D();
	const float MinCos = FMath::Cos(FMath::DegreesToRadians(MaxAngleDegrees));

	AWRCharacterBase* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	for (TActorIterator<AWRCharacterBase> It(GetWorld()); It; ++It)
	{
		AWRCharacterBase* Other = *It;
		if (!Self->IsHostileTo(Other) || !Other->IsAlive() || Other->IsHidden())   // (hidden: gone underground)
		{
			continue;
		}
		if (bBot && !bBotPvP && !Other->IsCreature())
		{
			continue;
		}
		if (bBotPvP && Other->IsCreature())
		{
			continue;
		}
		if (bBotHunt && Other->IsA<AWRTrainingDummy>())
		{
			continue;
		}
		const FVector To = Other->GetActorLocation() - Self->GetActorLocation();
		const float Dist = To.Size();
		if (Dist > MaxDistance || FVector::DotProduct(To.GetSafeNormal2D(), ViewDir) < MinCos)
		{
			continue;
		}
		if (Dist < BestScore)
		{
			BestScore = Dist;
			Best = Other;
		}
	}
	return Best;
}

bool AWRPlayerController::CanSeeTarget(const AWRCharacterBase* Target) const
{
	const APawn* Self = GetPawn();
	if (!Target || !Self)
	{
		return false;
	}
	FCollisionQueryParams Query(SCENE_QUERY_STAT(WRLockSight), false, Self);
	Query.AddIgnoredActor(Target);
	const FVector Middle = Target->GetActorLocation();
	const FVector Top = Middle + FVector(0.f, 0.f, Target->GetSimpleCollisionHalfHeight() * 0.8f);
	const FVector Camera = PlayerCameraManager ? PlayerCameraManager->GetCameraLocation() : Self->GetActorLocation();
	const FVector Head = Self->GetActorLocation() + FVector(0.f, 0.f, 60.f);
	const UWorld* World = GetWorld();
	return !World->LineTraceTestByChannel(Camera, Middle, ECC_Visibility, Query) || !World->LineTraceTestByChannel(Camera, Top, ECC_Visibility, Query)
		|| !World->LineTraceTestByChannel(Head, Middle, ECC_Visibility, Query) || !World->LineTraceTestByChannel(Head, Top, ECC_Visibility, Query);
}

AWRCharacterBase* AWRPlayerController::FindLockTarget() const
{
	const AWRCharacterBase* Self = Cast<AWRCharacterBase>(GetPawn());
	if (!Self || !PlayerCameraManager)
	{
		return nullptr;
	}
	const FVector Eye = PlayerCameraManager->GetCameraLocation();
	const FVector Forward = PlayerCameraManager->GetCameraRotation().Vector();
	const float Range = WRTune(TEXT("camera.lockOnRange"), 2500.f);
	const float MinCos = FMath::Cos(FMath::DegreesToRadians(WRTune(TEXT("camera.lockOnAngle"), 40.f)));
	const float DistanceWeight = WRTune(TEXT("camera.lockOnDistanceWeight"), 15.f);
	AWRCharacterBase* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	int32 Hidden = 0, OutOfSight = 0;
	for (TActorIterator<AWRCharacterBase> It(GetWorld()); It; ++It)
	{
		AWRCharacterBase* Other = *It;
		if (Other == Self || !Other->IsAlive() || !Self->IsHostileTo(Other))
		{
			continue;
		}
		const float Dist = FVector::Dist(Other->GetActorLocation(), Self->GetActorLocation());
		const float Cos = FVector::DotProduct((Other->GetActorLocation() - Eye).GetSafeNormal(), Forward);
		if (Dist > Range || Cos < MinCos)
		{
			continue;
		}
		// A buried burrower is there, but you can't see it: nothing to lock on to (it once turned the camera to a bare patch
		// of a cave, or the lava beside it).
		if (Other->IsHidden())
		{
			++Hidden;
			continue;
		}
		// Whatever's nearest the crosshair, the nearer of two about as close to it.
		const float Score = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Cos, -1.f, 1.f))) + Dist / Range * DistanceWeight;
		if (Score >= BestScore)
		{
			continue;
		}
		if (!CanSeeTarget(Other))
		{
			++OutOfSight;
			continue;
		}
		BestScore = Score;
		Best = Other;
	}
	UE_LOG(LogWildreach, Log, TEXT("LOCK %s (%d buried, %d out of sight)"), Best ? *FString::Printf(TEXT("on %s %.0f cm away"), *Best->GetName(), FVector::Dist(Best->GetActorLocation(), Self->GetActorLocation())) : TEXT("nothing to lock on to"), Hidden, OutOfSight);
	return Best;
}

void AWRPlayerController::SetLockTarget(AWRCharacterBase* Target)
{
	if (LockTarget.Get() == Target)
	{
		return;
	}
	// A big body's lock point nearest the crosshair (combat.md 2.15: head, chest, the parts).
	LockPoint = INDEX_NONE;
	if (const AWRCreature* Creature = Cast<AWRCreature>(Target); Creature && Creature->NumLockPoints() > 0 && PlayerCameraManager)
	{
		const FVector Eye = PlayerCameraManager->GetCameraLocation(), Fwd = PlayerCameraManager->GetCameraRotation().Vector();
		float Best = -2.f;
		for (int32 i = 0; i < Creature->NumLockPoints(); ++i)
		{
			const float Dot = FVector::DotProduct((Creature->LockPointLocation(i) - Eye).GetSafeNormal(), Fwd);
			if (Dot > Best) { Best = Dot; LockPoint = i; }
		}
	}
	LockTarget = Target;
	LockAge = 0.f;
	LockUnseen = 0.f;
	if (IsLocalController())
	{
		ServerSetLock(Target);
	}
}

void AWRPlayerController::ServerSetLock_Implementation(AWRCharacterBase* Target)
{
	ServerLock = Target;
}

void AWRPlayerController::LockOnPressed()
{
	if (WRInput::AllowPress(this)) ToggleLockOn();
}

void AWRPlayerController::FlickLock(FVector2D Stick)
{
	AWRCharacterBase* Current = LockTarget.Get();
	const AWRCharacterBase* Self = Cast<AWRCharacterBase>(GetPawn());
	if (!Current || !Self) return;
	FVector2D From;
	if (!ProjectWorldLocationToScreen(Current->GetActorLocation(), From, true)) return;
	// Screen y grows downward; the stick's up is +y.
	const FVector2D Dir = FVector2D(Stick.X, -Stick.Y).GetSafeNormal();
	// First the next lock point of the same body that way (a wing, the head), then the next body.
	if (const AWRCreature* Body = Cast<AWRCreature>(Current); Body && Body->NumLockPoints() > 1)
	{
		FVector2D FromPoint;
		if (ProjectWorldLocationToScreen(Body->LockPointLocation(FMath::Max(0, LockPoint)), FromPoint, true))
		{
			int32 BestPoint = INDEX_NONE;
			float BestPointScore = TNumericLimits<float>::Max();
			for (int32 i = 0; i < Body->NumLockPoints(); ++i)
			{
				FVector2D At;
				if (i == LockPoint || !ProjectWorldLocationToScreen(Body->LockPointLocation(i), At, true)) continue;
				const FVector2D D = At - FromPoint;
				const float Along = FVector2D::DotProduct(D, Dir);
				if (Along <= 1.f) continue;
				const float Score = Along + FMath::Abs(FVector2D::CrossProduct(D, Dir)) * 1.5f;
				if (Score < BestPointScore) { BestPointScore = Score; BestPoint = i; }
			}
			if (BestPoint != INDEX_NONE)
			{
				LockPoint = BestPoint;
				LockAge = 0.f;
				UE_LOG(LogWildreach, Log, TEXT("LOCK flick to %s point %d"), *Body->GetName(), BestPoint);
				return;
			}
		}
	}
	const float Range = WRTune(TEXT("camera.lockOnRange"), 2500.f);
	const float Cross = WRTune(TEXT("look.flickCrossWeight"), 1.5f);
	AWRCharacterBase* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	for (TActorIterator<AWRCharacterBase> It(GetWorld()); It; ++It)
	{
		AWRCharacterBase* Other = *It;
		if (Other == Self || Other == Current || !Other->IsAlive() || Other->IsHidden() || !Self->IsHostileTo(Other)) continue;
		if (FVector::Dist(Other->GetActorLocation(), Self->GetActorLocation()) > Range) continue;
		FVector2D At;
		if (!ProjectWorldLocationToScreen(Other->GetActorLocation(), At, true)) continue;
		const FVector2D D = At - From;
		const float Along = FVector2D::DotProduct(D, Dir);
		if (Along <= 1.f) continue;
		const float Score = Along + FMath::Abs(FVector2D::CrossProduct(D, Dir)) * Cross;
		if (Score >= BestScore || !CanSeeTarget(Other)) continue;
		BestScore = Score;
		Best = Other;
	}
	if (Best)
	{
		UE_LOG(LogWildreach, Log, TEXT("LOCK flick to %s"), *Best->GetName());
		SetLockTarget(Best);
	}
}

void AWRPlayerController::ServerReportPart_Implementation(int32 Id, int32 Part, int32 Parts, uint8 Kind, const TArray<uint8>& Bytes)
{
	WRReport::HostReceive(this, Id, Part, Parts, Kind, Bytes);
}

void AWRPlayerController::ToggleLockOn()
{
	// Blinded: nothing to lock on to (combat.md 2.11).
	const AWRCharacterBase* Me = Cast<AWRCharacterBase>(GetPawn());
	if (!LockTarget.IsValid() && Me && (Me->HasTag(WRTags::Status_Blind) || Me->HasTag(WRTags::Status_Glare)))
	{
		return;
	}
	SetLockTarget(LockTarget.IsValid() ? nullptr : FindLockTarget());
}

void AWRPlayerController::BeginTwoHandHold(bool bPadBelt)
{
	bTwoHandFired = false;
	bTwoHandFromBelt = bPadBelt;
	GetWorldTimerManager().SetTimer(TwoHandTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		bTwoHandFired = true;
		AWRCharacter* Hero = Cast<AWRCharacter>(GetPawn());
		const FWRWeaponClass& Class = FWRWeapons::Get().ClassFor(Hero);
		if (!Hero || Class.Hands != TEXT("1h"))
		{
			ShowLocalNotice(Hero && Class.bGreat ? TEXT("A great weapon is always held in both hands") : TEXT("Nothing to two-hand"));
			return;
		}
		Hero->ServerSetTwoHanded(!Hero->bTwoHanded);
		ShowLocalNotice(Hero->bTwoHanded ? TEXT("Shield up") : TEXT("Two-handed"));
	}), WRTune(TEXT("combat.twoHand.holdSeconds"), 0.5f), false);
}

void AWRPlayerController::EndTwoHandHold(bool bPadBelt)
{
	GetWorldTimerManager().ClearTimer(TwoHandTimer);
	// A tap of D-pad down is still the belt.
	if (bPadBelt && bTwoHandFromBelt && !bTwoHandFired && UI)
	{
		UI->PadBeltStep(1);
	}
	bTwoHandFired = false;
}

void AWRPlayerController::MouseFlick(FVector2D Delta)
{
	// A quick sideways mouse sweep with a lock on switches target (CAL 1.15: mouseFlickPx px/s over at least
	// mouseFlickMinPx), re-armed after flickRearm s.
	const double Now = GetWorld()->GetTimeSeconds();
	const float Dt = FMath::Max(0.001f, GetWorld()->GetDeltaSeconds());
	if (Now - FlickWindowStart > 0.15)
	{
		FlickWindowStart = Now;
		FlickAccum = 0.f;
	}
	FlickAccum += Delta.X;
	if (Now < NextMouseFlick || FMath::Abs(Delta.X) / Dt < WRTune(TEXT("camera.mouseFlickPx"), 300.f) || FMath::Abs(FlickAccum) < WRTune(TEXT("camera.mouseFlickMinPx"), 40.f))
	{
		return;
	}
	NextMouseFlick = Now + WRTune(TEXT("camera.flickRearm"), 0.25f);
	FlickAccum = 0.f;
	FlickLock(FVector2D(FMath::Sign(Delta.X), 0.f));
}

FVector AWRPlayerController::GetLockAimLocation() const
{
	const AWRCharacterBase* Target = LockTarget.Get();
	if (!Target)
	{
		return FVector::ZeroVector;
	}
	const AWRCreature* Body = Cast<AWRCreature>(Target);
	return Body && Body->NumLockPoints() > 0 ? Body->LockPointLocation(FMath::Clamp(LockPoint, 0, Body->NumLockPoints() - 1)) : Target->GetActorLocation() + FVector(0.f, 0.f, 30.f);
}

void AWRPlayerController::WRLockOn()
{
	ToggleLockOn();
}

void AWRPlayerController::UpdateLockOn(float DeltaTime)
{
	AWRCharacterBase* Target = LockTarget.Get();
	APawn* Self = GetPawn();
	if (!Target || !Self)
	{
		return;
	}
	const AWRCharacterBase* Me = Cast<AWRCharacterBase>(Self);
	const FString Lost = !Target->IsAlive() ? FString(TEXT("it died"))
		: Me && !Me->IsAlive() ? FString(TEXT("you died"))
		: Target->IsHidden() ? FString(TEXT("it went underground"))
		// (a hunting bot picks from further off than a lock holds: it would let go and lock again every frame)
		: (!bBot || bBotPaused) && FVector::Dist(Target->GetActorLocation(), Self->GetActorLocation()) > WRTune(TEXT("camera.lockOnKeepRange"), 3500.f) ? FString(TEXT("too far")) : FString();
	if (!Lost.IsEmpty())
	{
		UE_LOG(LogWildreach, Log, TEXT("LOCK lost: %s"), *Lost);
		SetLockTarget(nullptr);
		return;
	}
	// Behind a wall or a hill for a moment is fine; gone for good, the camera stops staring at the rock (hunting bots don't look).
	if (!bBot || bBotPaused)
	{
		LockUnseen = CanSeeTarget(Target) ? 0.f : LockUnseen + DeltaTime;
		if (LockUnseen > WRTune(TEXT("camera.lockOnLostSeconds"), 2.5f))
		{
			UE_LOG(LogWildreach, Log, TEXT("LOCK lost: out of sight"));
			SetLockTarget(nullptr);
			return;
		}
	}
	if (Me && (Me->HasTag(WRTags::Status_Blind) || Me->HasTag(WRTags::Status_Glare)))
	{
		UE_LOG(LogWildreach, Log, TEXT("LOCK lost: blinded"));
		SetLockTarget(nullptr);
		return;
	}
	const FVector Eye = PlayerCameraManager ? PlayerCameraManager->GetCameraLocation() : Self->GetActorLocation();
	// Aim at the lock point (a big body's head, chest, a wing), not the feet; at a giant the view tips up a little more.
	const FVector AimAt = GetLockAimLocation();
	FRotator Desired = (AimAt - Eye).Rotation();
	if (Me && Target->GetSimpleCollisionHalfHeight() > Me->GetSimpleCollisionHalfHeight() * WRTune(TEXT("camera.giantRatio"), 3.f))
	{
		Desired.Pitch = FMath::Clamp(Desired.Pitch + WRTune(TEXT("camera.giantPitch"), 10.f), -70.f, 60.f);
	}
	// Soft lock: the turn toward a new target starts gently and firms up over camera.lockOnEaseSeconds (bots snap).
	LockAge += DeltaTime;
	const float Ease = FMath::SmoothStep(0.f, FMath::Max(0.01f, WRTune(TEXT("camera.lockOnEaseSeconds"), 0.5f)), LockAge);
	const float Speed = bBot ? 30.f : FMath::Lerp(WRTune(TEXT("camera.lockOnStartSpeed"), 2.5f), WRTune(TEXT("camera.lockOnSpeed"), 7.f), Ease);
	SetControlRotation(FMath::RInterpTo(GetControlRotation(), Desired, DeltaTime, Speed));
}

// ---------------------------------------------------------------- developer commands

void AWRPlayerController::WRSetMain(FName Path) { ServerCommand(FString::Printf(TEXT("setmain %s"), *Path.ToString())); }
void AWRPlayerController::WRSetSub(FName Path) { ServerCommand(FString::Printf(TEXT("setsub %s"), *Path.ToString())); }
void AWRPlayerController::WRGivePoints(FName Path, int32 Points) { ServerCommand(FString::Printf(TEXT("givepoints %s %d"), *Path.ToString(), Points)); }
void AWRPlayerController::WRAutoSpend(FName Path, int32 Points) { ServerCommand(FString::Printf(TEXT("autospend %s %d"), *Path.ToString(), Points)); }
void AWRPlayerController::WRBuy(FName Path, FName Node) { ServerCommand(FString::Printf(TEXT("buy %s %s"), *Path.ToString(), *Node.ToString())); }
void AWRPlayerController::WRWeapon(FName Metal, FName Quality, int32 Upgrade) { ServerCommand(FString::Printf(TEXT("weapon %s %s %d"), *Metal.ToString(), *Quality.ToString(), Upgrade)); }
void AWRPlayerController::WRSpawn(FName Creature, int32 Count) { ServerCommand(FString::Printf(TEXT("spawn %s %d"), *Creature.ToString(), FMath::Max(1, Count))); }
void AWRPlayerController::WRVitals() { ServerCommand(TEXT("vitals")); }
void AWRPlayerController::WRPacks() { ServerCommand(TEXT("packs")); }
void AWRPlayerController::WRFaceHerd(FName Creature, float Distance, float Bearing)
{
	const AWRCharacter* Survivor = Cast<AWRCharacter>(GetPawn());
	FVector Sum = FVector::ZeroVector;
	int32 N = 0;
	for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
	{
		if (It->CreatureId == Creature && It->IsAlive())
		{
			Sum += It->GetActorLocation();
			++N;
		}
	}
	if (!Survivor || N == 0)
	{
		UE_LOG(LogWildreach, Log, TEXT("FACEHERD no %s in view"), *Creature.ToString());
		return;
	}
	const FVector Middle = Sum / N;
	if (Distance > 0.f)
	{
		const float Rad = FMath::DegreesToRadians(Bearing);
		WRTeleport(Middle.X + FMath::Cos(Rad) * Distance, Middle.Y + FMath::Sin(Rad) * Distance);
	}
	else
	{
		SetControlRotation(Survivor->AimRotationAt(Middle));
	}
}
void AWRPlayerController::WRHurtPack(FName Creature, int32 Kills, float Share) { ServerCommand(FString::Printf(TEXT("hurtpack %s %d %.2f"), *Creature.ToString(), Kills, Share)); }
void AWRPlayerController::WRStatus(FName Status) { ServerCommand(FString::Printf(TEXT("status %s"), *Status.ToString())); }
void AWRPlayerController::WRHeal() { ServerCommand(TEXT("heal")); }
void AWRPlayerController::WRKillMe() { ServerCommand(TEXT("killme")); }
void AWRPlayerController::WRStarve() { ServerCommand(TEXT("starve")); }

void AWRPlayerController::ServerExecRPC_Implementation(const FString& Msg)
{
	if (IsLocalController() || WRGod::TestRun()) Super::ServerExecRPC_Implementation(Msg);
	else UE_LOG(LogWildreach, Warning, TEXT("ACCESS refused console line '%s' from %s"), *Msg.Left(80), PlayerState ? *PlayerState->GetPlayerName() : TEXT("?"));
}

void AWRPlayerController::ServerCommand_Implementation(const FString& Command)
{
	// From another machine: no longer than any screen sends, and no faster than hands can (a flood would stall everyone).
	if (!IsLocalController() && !WRGod::TestRun())
	{
		const double Now = FPlatformTime::Seconds();
		const float Burst = WRTune(TEXT("net.commandBurst"), 80.f);
		if (CommandTokens < 0.f) CommandTokens = Burst;
		CommandTokens = FMath::Min(Burst, CommandTokens + float(Now - CommandTokensAt) * WRTune(TEXT("net.commandsPerSecond"), 25.f));
		CommandTokensAt = Now;
		if (CommandTokens < 1.f) return;
		CommandTokens -= 1.f;
		if (Command.Len() > 900)
		{
			UE_LOG(LogWildreach, Warning, TEXT("ACCESS dropped a command of %d letters from %s"), Command.Len(), PlayerState ? *PlayerState->GetPlayerName() : TEXT("?"));
			return;
		}
	}
	// The testers' god mode (WRGod): "god ..." re-checks the tester flag every time; the old testing commands need a
	// verified tester too in a packaged game (editor runs and the test scripts keep them as before). Refused: logged.
	{
		TArray<FString> Args;
		Command.ParseIntoArrayWS(Args);
		if (Args.Num() > 0 && Args[0] == TEXT("god"))
		{
			WRGod::Run(this, Args);
			return;
		}
		if (Args.Num() > 1 && Args[0] == TEXT("quick"))
		{
			WRGod::Quick(this, Command.TrimStart().RightChop(5));   // the ~ console's /fly and /ghost
			return;
		}
		if (!WRGod::TestRun() && WRGod::IsDevCommand(Args))
		{
			const FString Why = WRGod::Block(this);
			if (!Why.IsEmpty())
			{
				UE_LOG(LogWildreach, Warning, TEXT("GOD refused '%s' from %s: %s"), *Command, PlayerState ? *PlayerState->GetPlayerName() : TEXT("?"), *Why);
				return;
			}
			if (UWRGodWorld* GodWorld = UWRGodWorld::Get(this))
			{
				const UWRGodComponent* God = UWRGodComponent::For(this);
				GodWorld->Mark(PlayerState ? PlayerState->GetPlayerName() : FString(), God ? God->Label : FString(), true);
			}
		}
	}
	// (0.8.2, wild-f35: players get the Shipping build now.) Shipping used to let through only an allow-list of gameplay
	// verbs written long before most screens: deeds, portal, hearth, artifacts and the rest would have been dead there.
	// Every packaged build (Development and Shipping alike) refuses the testing commands above instead, by name
	// (WRGod::IsDevCommand) unless a verified tester has god mode on; everything else is gameplay the server checks itself.
	RunServerCommand(Command);
}

void AWRPlayerController::ClientGodChallenge_Implementation(const FString& Nonce)
{
	WRGod::OnChallenge(this, Nonce);
}

void AWRPlayerController::ServerGodProof_Implementation(const FString& Proof)
{
	WRGod::ReceiveProof(this, Proof.Left(2000));
}

void AWRPlayerController::ClientGodPlaces_Implementation(const TArray<FWRGodPlace>& Places)
{
	WRGod::ReceivePlaces(this, Places);
}

void AWRPlayerController::ServerMapPins_Implementation(const TArray<FWRSharedPin>& Pins)
{
	// The client already holds itself to the pin cap; a list far past it is dropped whole, never partly trusted.
	if (!PlayerState || Pins.Num() > 4 * FMath::Max(1, static_cast<int32>(WRTune(TEXT("ui.pins.max"), 30.f)))) return;
	// (their game sends one a second at most)
	const double Now = FPlatformTime::Seconds();
	if (!IsLocalController() && Now - PinsAt < 0.3) return;
	PinsAt = Now;
	WRClanPins::SetPlayerPins(GetWorld(), PlayerState->GetPlayerName(), Pins);
}

void AWRPlayerController::ClientClanPins_Implementation(const TArray<FWRSharedPin>& Pins)
{
	WRClanPins::SetClan(GetWorld(), Pins);
}

void AWRPlayerController::ToggleGod()
{
	// No god mode for anyone the server hasn't verified: the key, the pad stop and the screen don't exist for them. A
	// verified tester who hasn't typed the gate word yet is told how (nobody else hears anything).
	const UWRGodComponent* God = UWRGodComponent::For(this);
	if (UI && God && God->bTester && !God->bArmed)
	{
		ShowLocalNotice(TEXT("Type god-mode in the chat line first"));
		return;
	}
	if (!UI || !WRGod::IsLocalTester(this)) return;
	OpenJournal(EWRMenu::God);
}

void AWRPlayerController::RunServerCommand(const FString& Command)
{
	TArray<FString> Args;
	Command.ParseIntoArrayWS(Args);
	if (Args.Num() == 0)
	{
		return;
	}
	AWRPlayerState* PS = GetPlayerState<AWRPlayerState>();
	UWRPathComponent* Paths = PS ? PS->GetPaths() : nullptr;
	AWRCharacter* Survivor = Cast<AWRCharacter>(GetPawn());
	UAbilitySystemComponent* ASC = PS ? PS->GetAbilitySystemComponent() : nullptr;
	const FString& Cmd = Args[0];
	const auto Arg = [&Args](int32 i) { return Args.IsValidIndex(i) ? Args[i] : FString(); };
	FString Result = TEXT("ok");

	if (Cmd == TEXT("setmain") && Paths) { Paths->DevSetMainPath(FName(*Arg(1))); }
	else if (Cmd == TEXT("setsub") && Paths) { Result = Paths->SetSubPath(Arg(1) == TEXT("none") ? NAME_None : FName(*Arg(1))); }
	else if (Cmd == TEXT("givepoints") && Paths) { Paths->GivePoints(FName(*Arg(1)), FCString::Atoi(*Arg(2))); }
	// (tests: a blueprint known, a piece's or a recipe's: "learnbp quest_bone_altar", not "learn", the Paths menu's; Souls on the bar, up to its top)
	else if (Cmd == TEXT("learnbp") && PS) { PS->KnownBlueprints.AddUnique(FName(*Arg(1))); Result = FString::Printf(TEXT("knows %s"), *Arg(1)); }
	else if (Cmd == TEXT("souls") && ASC && PS->GetAttributes())
	{
		const float Souls = FMath::Clamp(WRNumber(Arg(1)), 0.f, PS->GetAttributes()->GetMaxSouls());
		ASC->SetNumericAttributeBase(UWRAttributeSet::GetSoulsAttribute(), Souls);
		Result = FString::Printf(TEXT("%.0f Souls (of %.0f)"), Souls, PS->GetAttributes()->GetMaxSouls());
	}
	else if (Cmd == TEXT("autospend") && Paths) { Result = FString::Printf(TEXT("spent %d"), Paths->AutoSpend(FName(*Arg(1)), FCString::Atoi(*Arg(2)))); }
	else if (Cmd == TEXT("buy") && Paths) { Result = Paths->BuyNode(FName(*Arg(1)), FName(*Arg(2))); }
	else if (Cmd == TEXT("weapon") && Survivor)
	{
		Survivor->Weapon.Metal = FName(*Arg(1));
		Survivor->Weapon.Quality = FName(*Arg(2));
		Survivor->Weapon.Upgrade = FCString::Atoi(*Arg(3));
	}
	else if (Cmd == TEXT("spawn") && Survivor)
	{
		const int32 Count = FMath::Max(1, FCString::Atoi(*Arg(2)));
		for (int32 i = 0; i < Count; ++i)
		{
			const float Ahead = Args.IsValidIndex(3) ? WRNumber(Args[3]) : 700.f;   // (spawn <id> <count> [cm ahead]: a probe's creature by an altar)
			const FVector At = Survivor->GetActorLocation() + Survivor->GetActorForwardVector() * Ahead + FVector(FMath::FRandRange(-200.f, 200.f), FMath::FRandRange(-200.f, 200.f), 0.f);
			if (AWRCreature* Spawned = AWRCreature::SpawnCreature(GetWorld(), FName(*Arg(1)), At, FRotator(0.f, Survivor->GetActorRotation().Yaw + 180.f, 0.f)))
			{
				// Last, its health before its wild genes (they move it up to wildClamp either way): the world's difficulty alone.
				UE_LOG(LogWildreach, Log, TEXT("SPAWN %s: %.0f hp, %.0f damage, %.0f hp before its genes"), *Arg(1), Spawned->GetAttributes()->GetMaxHealth(),
					Spawned->Weapon.FlatDamage, Spawned->GetDef() ? Spawned->GetDef()->Health * FMath::Max(0.1f, WRTune(TEXT("server.creatureDifficulty"), 1.f)) : 0.f);
			}
		}
	}
	else if (Cmd == TEXT("bossinfo"))
	{
		// Each boss: how far it is from its home and from the nearest player, and what it's doing (bosschasetest).
		for (TActorIterator<AWRBoss> It(GetWorld()); It; ++It)
		{
			float Nearest = -1.f;
			for (TActorIterator<AWRCharacter> P(GetWorld()); P; ++P)
			{
				const float D = FVector::Dist2D(P->GetActorLocation(), It->GetActorLocation());
				if (P->IsAlive() && (Nearest < 0.f || D < Nearest)) Nearest = D;
			}
			const UWRAttributeSet* BA = It->GetAttributes();
			UE_LOG(LogWildreach, Log, TEXT("BOSSINFO %s: %.0f m from home, nearest player %.0f m, %s, %.0f/%.0f hp (chases within %.0f m)"), *It->GetDisplayLabel(),
				FVector::Dist2D(It->GetActorLocation(), It->GetHome()) / 100.f, Nearest / 100.f,
				It->bEngaged ? TEXT("fighting") : It->IsReturning() ? TEXT("walking home") : TEXT("idle"), BA ? BA->GetHealth() : 0.f, BA ? BA->GetMaxHealth() : 0.f, It->GetChaseRadius() / 100.f);
		}
	}
	else if (Cmd == TEXT("vitals") && Survivor)
	{
		const UWRAttributeSet* A = Survivor->GetAttributes();
		const AWRGameState* State = GetWorld()->GetGameState<AWRGameState>();
		UE_LOG(LogWildreach, Log, TEXT("VITALS hunger %.3f thirst %.3f, clock %.3f h, at %.1f s"), A->GetHunger(), A->GetThirst(), State ? State->GetTotalHours() : 0.0, GetWorld()->GetTimeSeconds());
	}
	else if (Cmd == TEXT("status") && Survivor)
	{
		const FString S = Arg(1).ToLower();
		if (S == TEXT("burn")) Survivor->Status->ApplyStatus(WRTags::Status_Burn, 6.f);
		else if (S == TEXT("frostbite")) { Survivor->Status->ApplyStatus(WRTags::Status_Frostbite, 6.f); Survivor->Status->ApplyStatus(WRTags::Status_Slowed, 6.f); }
		else if (S == TEXT("frozen")) Survivor->Status->ApplyStatus(WRTags::Status_Frozen, 2.5f);
		else if (S == TEXT("stagger")) Survivor->Status->Stagger(1.5f);
		else Result = TEXT("unknown status");
	}
	else if (Cmd == TEXT("heal") && ASC && PS->GetAttributes())
	{
		const UWRAttributeSet* A = PS->GetAttributes();
		ASC->SetNumericAttributeBase(UWRAttributeSet::GetHealthAttribute(), A->GetMaxHealth());
		ASC->SetNumericAttributeBase(UWRAttributeSet::GetStaminaAttribute(), A->GetMaxStamina());
		ASC->SetNumericAttributeBase(UWRAttributeSet::GetHungerAttribute(), 100.f);
		ASC->SetNumericAttributeBase(UWRAttributeSet::GetThirstAttribute(), 100.f);
	}
	else if (Cmd == TEXT("unhurt"))
	{
		// A walk suite's walker: nothing harms it or hunts it, so a walk tests the ground, not who it meets on the way.
		if (UWRGodComponent* G = UWRGodComponent::For(this))
		{
			G->bBotUnhurt = Arg(1) != TEXT("0");
			Result = G->bBotUnhurt ? TEXT("unhurt on") : TEXT("unhurt off");
		}
		else Result = TEXT("no god component");
	}
	else if (Cmd == TEXT("killme") && Survivor) { Survivor->Die(nullptr); }
	else if (Cmd == TEXT("goto") && Survivor)
	{
		AActor* Best = nullptr;
		float BestDist = TNumericLimits<float>::Max();
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			const AWRStation* Station = Cast<AWRStation>(*It);
			const AWRCreature* Creature = Cast<AWRCreature>(*It);
			const AWRNest* Nest = Cast<AWRNest>(*It);
			const bool bMatch = (Station && Station->StationType == FName(*Arg(1))) || (Arg(1) == TEXT("hearth") && It->IsA<AWRHearth>())
				|| (Creature && (Creature->IsAlive() || Creature->IsHarvestableBody()) && Creature->CreatureId == FName(*Arg(1)) && (Arg(2) == TEXT("tame")) == Creature->IsTamed())
				|| (Nest && Arg(1) == TEXT("nest") && Nest->CreatureId == FName(*Arg(2)))
				|| (Cast<AWRBuildPiece>(*It) && !Cast<AWRBuildPiece>(*It)->bGhost && Cast<AWRBuildPiece>(*It)->PieceId == FName(*Arg(1)));   // a piece by its id (goto sun_mirror)
			const float D = FVector::Dist(It->GetActorLocation(), Survivor->GetActorLocation());
			if (bMatch && D < BestDist)
			{
				BestDist = D;
				Best = *It;
			}
		}
		if (Best)
		{
			// Stand in front of it (stations sit in a row along X).
			Survivor->TeleportTo(Best->GetActorLocation() + FVector(0.f, 200.f, 100.f), Survivor->GetActorRotation());
		}
		Result = Best ? FString::Printf(TEXT("at %s"), *Best->GetName()) : TEXT("none found");
	}
	else if (RunGameplayCommand(Args, Result)) {}
	else if (Cmd == TEXT("torpor") || Cmd == TEXT("tamestat"))
	{
		// Testing aid: knock out / inspect the nearest creature.
		AWRCreature* Best = nullptr;
		float BestDist = 1500.f;
		for (TActorIterator<AWRCreature> It(GetWorld()); It && GetPawn(); ++It)
		{
			const float D = FVector::Dist(It->GetActorLocation(), GetPawn()->GetActorLocation());
			if (It->IsAlive() && !It->IsA<AWRTrainingDummy>() && (Cmd == TEXT("tamestat") || !It->IsTamed()) && D < BestDist) { BestDist = D; Best = *It; }
		}
		if (Best && Cmd == TEXT("torpor")) Best->AddTorpor(WRNumber(Arg(1)));
		Result = Best ? FString::Printf(TEXT("%s torpor %.0f/%.0f tame %.0f%% eff %.0f%% stash %d %s%s rider %s bonus +%.0f%% hp %.0f at %s"), *Best->GetDisplayLabel(),
			Best->Torpor, Best->MaxTorpor, Best->TameProgress * 100.f, Best->TameEffectiveness * 100.f, Best->TameFoodCount,
			Best->IsUnconscious() ? TEXT("unconscious ") : TEXT(""), Best->TameOrder == EWRTameOrder::Stay ? TEXT("stay") : TEXT("follow"),
			*GetNameSafe(Best->GetRider()), Best->TameBonus * 100.f, Best->GetAttributes() ? Best->GetAttributes()->GetMaxHealth() : 0.f,
			*Best->GetActorLocation().ToCompactString()) : TEXT("no creature nearby");
		ClientNotify(Result);
	}
	else if (Cmd == TEXT("tamedev") && GetPawn())
	{
		// Testing aid (cooks/build-taming.md): "tamedev now" tames the nearest wild creature for you; "tamedev bond 5"
		// gives your nearest tame bond levels; "tamedev grow 1" sets its growth; "tamedev care" answers its care;
		// "tamedev mate" fills a mating bar; "tamedev hatch" finishes the nearest incubator's egg.
		const FString Me = PlayerState ? PlayerState->GetPlayerName() : FString();
		AWRCreature* Best = nullptr;
		float BestDist = 2000.f;
		for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
		{
			const float D = FVector::Dist(It->GetActorLocation(), GetPawn()->GetActorLocation());
			const bool bWant = Arg(1) == TEXT("now") ? !It->IsTamed() && It->GetDef() && It->GetDef()->Archetype != TEXT("boss") : It->TamedBy == Me;
			if (It->IsAlive() && bWant && !It->IsA<AWRTrainingDummy>() && D < BestDist) { BestDist = D; Best = *It; }
		}
		if (Arg(1) == TEXT("hatch"))
		{
			if (AWRBuildPiece* Inc = FindNearbyPiece(800.f, true); Inc && Inc->GetDef() && Inc->GetDef()->Kind == TEXT("incubator")) { Inc->Growth = 1.f; Inc->FuelClock = FMath::Max(Inc->FuelClock, 1.f); Result = TEXT("egg ready"); }
			else Result = TEXT("no incubator near");
		}
		else if (!Best) Result = TEXT("no creature near");
		else if (Arg(1) == TEXT("now")) { Best->CompleteTame(Me); Result = FString::Printf(TEXT("tamed %s"), *Best->GetDisplayLabel()); }
		else if (Arg(1) == TEXT("bond"))
		{
			// One bond level's XP at a time (the server's XP multiplier taken back out).
			const float Mult = FMath::Max(0.01f, WRTune(TEXT("server.xpMultiplier"), 1.f));
			for (int32 i = 0; i < FMath::Max(1, FCString::Atoi(*Arg(2))); ++i)
			{
				Best->GainBondXP((WRTune(TEXT("tame.bondBase"), 100.f) + WRTune(TEXT("tame.bondPer"), 40.f) * (Best->TameRep.Bond + 1)) / Mult + 0.01f, TEXT("dev"));
			}
			Result = FString::Printf(TEXT("bond %d"), Best->TameRep.Bond);
		}
		else if (Arg(1) == TEXT("grow")) { Best->TameRep.Growth = FMath::Clamp(WRNumber(Arg(2)), 0.1f, 1.f); Best->SetActorScale3D(FVector(Best->TameRep.Growth)); Best->RecomputeStats(); Result = FString::Printf(TEXT("growth %.2f"), Best->TameRep.Growth); }
		else if (Arg(1) == TEXT("care")) { Best->AnswerCare(Me); Result = FString::Printf(TEXT("imprint %.0f%%"), Best->TameRep.Imprint * 100.f); }
		else if (Arg(1) == TEXT("mate")) { Best->TameRep.bMating = true; Best->TameRep.MateBar = 0.99f; Result = TEXT("mating"); }
		else Result = TEXT("tamedev now | bond N | grow X | care | mate | hatch");
		ClientNotify(Result);
	}
	else if (Cmd == TEXT("spawnat"))
	{
		FVector At(WRNumber(Arg(2)), WRNumber(Arg(3)), 5000.f);
		FHitResult Ground;
		if (GetWorld()->LineTraceSingleByChannel(Ground, At, At - FVector(0.f, 0.f, 10000.f), ECC_WorldStatic))
		{
			At = Ground.ImpactPoint + FVector(0.f, 0.f, 100.f);
		}
		AWRCreature* Spawned = AWRCreature::SpawnCreature(GetWorld(), FName(*Arg(1)), At, FRotator::ZeroRotator);
		Result = Spawned ? FString::Printf(TEXT("%s at %s"), *Spawned->GetName(), *At.ToCompactString()) : TEXT("couldn't spawn");
	}
	else if (Cmd == TEXT("wildlife") && Survivor)
	{
		// The island's packs: how many are out, what's around you, the nearest one still quiet.
		int32 Sites = 0, Animals = 0, Active = 0, Out = 0;
		TMap<FName, int32> Near;
		const AWRCreatureSpawner* Quiet = nullptr;
		float QuietDist = TNumericLimits<float>::Max();
		for (TActorIterator<AWRCreatureSpawner> It(GetWorld()); It; ++It)
		{
			if (It->ActivationRadius <= 0.f)
			{
				continue;
			}
			++Sites;
			Animals += It->Count;
			const float D = FVector::Dist2D(It->GetActorLocation(), Survivor->GetActorLocation());
			if (It->IsActive())
			{
				++Active;
				Out += It->NumAlive();
			}
			else if (D < QuietDist)
			{
				QuietDist = D;
				Quiet = *It;
			}
		}
		for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
		{
			if (It->IsAlive() && !It->IsTamed() && !It->IsA<AWRTrainingDummy>() && FVector::Dist2D(It->GetActorLocation(), Survivor->GetActorLocation()) < 30000.f)
			{
				Near.FindOrAdd(It->CreatureId)++;
			}
		}
		FString NearText;
		for (const TPair<FName, int32>& N : Near) NearText += FString::Printf(TEXT("%s%s %d"), NearText.IsEmpty() ? TEXT("") : TEXT(", "), *N.Key.ToString(), N.Value);
		Result = FString::Printf(TEXT("packs %d, animals %d, active %d, out %d; within 300 m: %s; nearest quiet pack %s"), Sites, Animals, Active, Out, NearText.IsEmpty() ? TEXT("none") : *NearText,
			Quiet ? *FString::Printf(TEXT("%s x%d %s %.0f m at %.0f %.0f"), *Quiet->CreatureId.ToString(), Quiet->Count, WRWildlife::DoingName(Quiet->Doing), QuietDist / 100.f, Quiet->GetActorLocation().X, Quiet->GetActorLocation().Y) : TEXT("none"));
		ClientNotify(Result);
	}
	else if (Cmd == TEXT("packs") && Survivor)
	{
		// Testing: every roaming pack in view, and how close its creatures keep to it.
		for (TActorIterator<AWRCreatureSpawner> It(GetWorld()); It; ++It)
		{
			if (!It->bRoams || !It->IsActive())
			{
				continue;
			}
			float Sum = 0.f, Far = 0.f, Health = 0.f;
			int32 N = 0;
			for (TActorIterator<AWRCreature> C(GetWorld()); C; ++C)
			{
				if (C->Spawner.Get() == *It && C->IsAlive() && !C->IsTamed())
				{
					const float D = FVector::Dist2D(C->GetActorLocation(), It->GetActorLocation());
					Sum += D;
					Far = FMath::Max(Far, D);
					Health += C->GetHealthFraction();
					++N;
				}
			}
			UE_LOG(LogWildreach, Log, TEXT("PACK %s x%d %s at %.0f %.0f; %d bodies, %.0f m away on average, %.0f at most, health %.2f; %.0f m from you"), *It->CreatureId.ToString(), It->Count, WRWildlife::DoingName(It->Doing),
				It->GetActorLocation().X, It->GetActorLocation().Y, N, N > 0 ? Sum / N / 100.f : 0.f, Far / 100.f, N > 0 ? Health / N : 0.f, FVector::Dist2D(It->GetActorLocation(), Survivor->GetActorLocation()) / 100.f);
		}
	}
	else if (Cmd == TEXT("hurtpack") && Survivor)
	{
		// Testing: of the nearest roaming pack in view, kill this many and leave the rest at this share of their health.
		AWRCreatureSpawner* Pack = nullptr;
		float Best = TNumericLimits<float>::Max();
		for (TActorIterator<AWRCreatureSpawner> It(GetWorld()); It; ++It)
		{
			const float D = FVector::Dist2D(It->GetActorLocation(), Survivor->GetActorLocation());
			if (It->bRoams && It->IsActive() && It->NumAlive() > 0 && (Arg(1).IsEmpty() || Arg(1) == TEXT("any") || It->CreatureId == FName(*Arg(1))) && D < Best) { Best = D; Pack = *It; }
		}
		int32 Kills = FCString::Atoi(*Arg(2));
		const float Share = Arg(3).IsEmpty() ? 1.f : WRNumber(Arg(3));
		int32 Left = 0;
		for (TActorIterator<AWRCreature> It(GetWorld()); Pack && It; ++It)
		{
			if (It->Spawner.Get() != Pack || !It->IsAlive() || It->IsTamed()) continue;
			if (Kills > 0) { --Kills; It->Die(Survivor); }
			else { It->SetHealthFraction(Share); ++Left; }
		}
		Result = Pack ? FString::Printf(TEXT("%s at %.0f %.0f: %d left, Count %d"), *Pack->CreatureId.ToString(), Pack->GetActorLocation().X, Pack->GetActorLocation().Y, Left, Pack->Count) : FString(TEXT("no pack in view"));
		ClientNotify(Result);
	}
	else if (Cmd == TEXT("creaturehp") && Survivor)
	{
		AWRCreature* Best = nullptr;
		float BestDist = TNumericLimits<float>::Max();
		for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
		{
			const float D = FVector::Dist(It->GetActorLocation(), Survivor->GetActorLocation());
			if (It->IsAlive() && !It->IsTamed() && It->CreatureId == FName(*Arg(1)) && D < BestDist) { BestDist = D; Best = *It; }
		}
		UAbilitySystemComponent* CreatureASC = Best ? Best->GetAbilitySystemComponent() : nullptr;
		if (CreatureASC && Best->GetAttributes() && WRNumber(Arg(2)) <= 0.f)
		{
			Best->Die(Survivor);  // 0: dead, down where it stands (a wild one stays down as a body)
			Result = FString::Printf(TEXT("%s killed"), *Best->GetName());
		}
		else if (CreatureASC && Best->GetAttributes())
		{
			CreatureASC->SetNumericAttributeBase(UWRAttributeSet::GetHealthAttribute(), Best->GetAttributes()->GetMaxHealth() * FMath::Clamp(WRNumber(Arg(2)), 0.01f, 1.f));
			Result = FString::Printf(TEXT("%s health %.0f"), *Best->GetName(), Best->GetAttributes()->GetHealth());
		}
		else
		{
			Result = TEXT("none found");
		}
	}
	else if ((Cmd == TEXT("creaturedrive") || Cmd == TEXT("creatureface") || Cmd == TEXT("creatureattack") || Cmd == TEXT("creatureflinch") || Cmd == TEXT("creaturefree")) && GetPawn())
	{
		// Testing aid (animation captures): the nearest living creature of an id does as it's told, its brain off.
		AWRCreature* Best = nullptr;
		float BestDist = TNumericLimits<float>::Max();
		for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
		{
			const float D = FVector::Dist(It->GetActorLocation(), GetPawn()->GetActorLocation());
			if (It->IsAlive() && It->CreatureId == FName(*Arg(1)) && D < BestDist) { BestDist = D; Best = *It; }
		}
		if (!Best) Result = TEXT("none found");
		else if (Cmd == TEXT("creaturedrive")) Best->TestDrive(WRNumber(Arg(2)), WRNumber(Arg(3)), Args.IsValidIndex(4) ? WRNumber(Arg(4)) : 0.4f);
		else if (Cmd == TEXT("creatureface")) Best->TestFace(WRNumber(Arg(2)));
		else if (Cmd == TEXT("creatureattack")) Result = Best->TestAttack() ? TEXT("biting") : TEXT("can't bite now");
		else if (Cmd == TEXT("creatureflinch")) Best->TestFlinch();
		else Best->TestRelease();
		if (Best) Result = FString::Printf(TEXT("%s at %s yaw %.0f: %s"), *Best->GetName(), *Best->GetActorLocation().ToCompactString(), Best->GetActorRotation().Yaw, *Result);
	}
	else if (Cmd == TEXT("hour"))
	{
		if (AWRGameState* State = GetWorld()->GetGameState<AWRGameState>())
		{
			State->SetHour(WRNumber(Arg(1)));
			Result = FString::Printf(TEXT("day %d %05.2f%s"), State->GetDay(), State->GetHour(), State->IsNight() ? TEXT(" (night)") : TEXT(""));
		}
	}
	else if ((Cmd == TEXT("hold") || Cmd == TEXT("clearcreatures")) && Survivor)
	{
		// Testing aid: a target that stays put (rooted) / a clean slate for the next one (training dummies too: a clear
		// line of fire).
		// ("clearcreatures all": every wild one on the map but the bosses, for a test of the ground alone. 12-08: on the Old
		// Island a creature the map places itself fled a hunter onto the walk test's middle line and stood in its way.)
		const bool bAll = Cmd == TEXT("clearcreatures") && Arg(1) == TEXT("all");
		int32 Count = 0;
		for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
		{
			if ((Cmd == TEXT("hold") && It->IsA<AWRTrainingDummy>()) || It->IsTamed() || (bAll ? It->IsA<AWRBoss>() : FVector::Dist(It->GetActorLocation(), Survivor->GetActorLocation()) > 3000.f))
			{
				continue;
			}
			if (Cmd == TEXT("clearcreatures"))
			{
				It->Destroy();
				++Count;
			}
			else if (It->IsAlive() && It->Status)
			{
				It->Status->ApplyStatus(WRTags::Status_Rooted, FMath::Max(1.f, WRNumber(Arg(1))));
				++Count;
			}
		}
		Result = FString::Printf(TEXT("%s %d creatures"), Cmd == TEXT("hold") ? TEXT("held") : TEXT("removed"), Count);
	}
	else if (Cmd == TEXT("bossdmg") && Survivor)
	{
		AWRBoss* Boss = nullptr;
		for (TActorIterator<AWRBoss> It(GetWorld()); It; ++It) if (It->IsAlive()) { Boss = *It; break; }
		if (Boss)
		{
			FWRHit Hit;
			Hit.Instigator = Survivor;
			Hit.Damage = WRNumber(Arg(1)) * (Arg(1).EndsWith(TEXT("%")) ? Boss->GetAttributes()->GetMaxHealth() / 100.f : 1.f);
			Hit.Element = Arg(2) == TEXT("fire") ? WRTags::Element_Fire : Arg(2) == TEXT("frost") ? WRTags::Element_Frost : WRTags::Element_Physical;
			Hit.Origin = Boss->GetActorLocation();
			UWRCombatLibrary::ApplyHit(Boss, Hit);
			Result = FString::Printf(TEXT("%s hp %.0f/%.0f phase %d shell %.0f%% %s%s"), *Boss->GetDisplayLabel(), Boss->GetAttributes()->GetHealth(), Boss->GetAttributes()->GetMaxHealth(),
				Boss->Phase, Boss->ShellFraction * 100.f, Boss->bAirborne ? TEXT("airborne ") : TEXT(""), Boss->IsHidden() ? TEXT("hidden") : TEXT(""));
		}
		else Result = TEXT("no boss");
		ClientNotify(Result);
	}
	else if ((Cmd == TEXT("skill") || Cmd == TEXT("skillxp")) && PS)
	{
		UWRLifeSkillsComponent* Skills = PS->GetLifeSkills();
		if (Cmd == TEXT("skill")) Skills->DevSetLevel(FName(*Arg(1)), FCString::Atoi(*Arg(2)));
		else Skills->AwardXP(FName(*Arg(1)), WRNumber(Arg(2)));
		const FWRSkillProgress* P = Skills->FindProgress(FName(*Arg(1)));
		Result = P ? FString::Printf(TEXT("%s level %d (%d xp)"), *Arg(1), P->Level, P->XP) : TEXT("unknown skill");
		ClientNotify(Result);
	}
	else if (Cmd == TEXT("hitplayer") && Survivor)
	{
		AWRCharacterBase* Victim = nullptr;
		for (TActorIterator<AWRCharacter> It(GetWorld()); It; ++It)
		{
			if (It->GetPlayerState() && It->GetPlayerState()->GetPlayerName() == Arg(1)) Victim = *It;
		}
		FWRHit Hit;
		Hit.Instigator = Survivor;
		Hit.Damage = WRNumber(Arg(2));
		Hit.Origin = Survivor->GetActorLocation();
		Result = Victim ? FString::Printf(TEXT("hit %s: %s"), *Arg(1), UWRCombatLibrary::ResultName(UWRCombatLibrary::ApplyHit(Victim, Hit))) : TEXT("no such player");
		ClientNotify(Result);
	}
	else if (Cmd == TEXT("hazard") && Survivor)
	{
		const FVector Feet = Survivor->GetActorLocation() - FVector(0.f, 0.f, Survivor->GetSimpleCollisionHalfHeight());
		const FName Kind = FWRBiomeHazards::KindAt(Feet);
		// (grounded: the server's own view of the body; lava burns only bodies on the ground, not one still falling.)
		Result = FString::Printf(TEXT("hazard %s resist %s onIce %s friction %.1f hp %.0f grounded %s"), Kind.IsNone() ? TEXT("none") : *Kind.ToString(),
			FWRBiomeHazards::Resists(Survivor, Kind) ? TEXT("yes") : TEXT("no"), Survivor->IsOnIce() ? TEXT("yes") : TEXT("no"),
			Survivor->GetCharacterMovement()->GroundFriction, Survivor->GetAttributes()->GetHealth(),
			Survivor->GetCharacterMovement()->IsMovingOnGround() ? TEXT("yes") : TEXT("no"));
		ClientNotify(Result);
	}
	else if (Cmd == TEXT("skillstat") && PS)
	{
		Result = FString::Printf(TEXT("stat %s = %.3f"), *Arg(1), PS->GetLifeSkills()->Stat(FName(*Arg(1))));
		ClientNotify(Result);
	}
	else if (Cmd == TEXT("artifacts") && PS) { PS->bArtifactModifiers = Arg(1) == TEXT("1"); }
	else if (Cmd == TEXT("saveworld"))
	{
		// Testing aid: write the world's save now (it's every minute otherwise).
		if (AWRGameMode* Mode = GetWorld()->GetAuthGameMode<AWRGameMode>()) Mode->SaveWorld();
		Result = TEXT("world saved");
	}
	else if (Cmd == TEXT("raid"))
	{
		// Testing aid (WRCmd raid now [warn s] | due | status | plan | end): creature raids on the nearest claim.
		Result = WRRaids::Command(this, Args);
		ClientNotify(Result);
	}
	else if (Cmd == TEXT("hitpiece"))
	{
		// Testing aid: N copper-sword hits on the nearest building piece.
		if (AWRBuildPiece* Piece = FindNearbyPiece(450.f))
		{
			Piece->TakeBuildDamage(12.f * FMath::Max(1, FCString::Atoi(*Arg(1))), GetPawn());
			Result = IsValid(Piece) && !Piece->IsActorBeingDestroyed() ? FString::Printf(TEXT("%s hp %.0f"), *Piece->PieceId.ToString(), Piece->Health) : TEXT("destroyed");
		}
		else Result = TEXT("no piece nearby");
		ClientNotify(Result);
	}
	else if (Cmd == TEXT("equip") && PS)
	{
		// Testing aid: use the first inventory slot holding this item (equip / socket / consume).
		const int32 Slot = PS->GetInventory()->GetSlots().IndexOfByPredicate([&Arg](const FWRItemStack& S) { return S.ItemId == FName(*Arg(1)); });
		Result = Slot == INDEX_NONE ? TEXT("not carried") : PS->GetInventory()->UseSlot(Slot);
		ClientNotify(Result);
	}
	else if (Cmd == TEXT("wear") && PS)
	{
		// Testing aid (WRCmd wear N): wear the item in the weapon hand down by N (tool durability, breaking).
		PS->GetInventory()->WearEquipped(EWREquipSlot::Weapon, WRNumber(Arg(1)));
		const FWRItemStack& Held = PS->GetInventory()->GetEquipped(EWREquipSlot::Weapon);
		Result = Held.IsEmpty() ? FString(TEXT("nothing held")) : FString::Printf(TEXT("%s durability %.0f"), *Held.ItemId.ToString(), Held.Durability);
		ClientNotify(Result);
	}
	else if (Cmd == TEXT("hearthlevel"))
	{
		// Testing: the nearest Hearth at a tech level (0 / 1 / 2 / 4 / 6 different major cores), its real cores kept first.
		AWRHearth* Hearth = FindNearbyHearth();
		const int32 Level = FMath::Clamp(FCString::Atoi(*Arg(1)), 1, 5);
		static const int32 Needed[] = { 0, 1, 2, 4, 6 };
		if (!Hearth)
		{
			Result = TEXT("no Hearth nearby");
		}
		else
		{
			TArray<FName> Cores;
			for (const FName& C : Hearth->GetCores()) if (Cores.Num() < Needed[Level - 1]) Cores.AddUnique(C);
			for (int32 i = 1; Cores.Num() < Needed[Level - 1]; ++i) Cores.AddUnique(FName(*FString::Printf(TEXT("core_test_%d"), i)));
			Hearth->SetCores(Cores);
			Result = FString::Printf(TEXT("Hearth at tech level %d (%d cores)"), Hearth->GetTechLevel(), Cores.Num());
		}
	}
	else if (Cmd == TEXT("give") && PS)
	{
		const int32 Left = PS->GetInventory()->AddItem(FName(*Arg(1)), FMath::Max(1, FCString::Atoi(*Arg(2))));
		Result = Left > 0 ? FString::Printf(TEXT("%d didn't fit or unknown item"), Left) : TEXT("ok");
	}
	else if (Cmd == TEXT("tp") && Survivor)
	{
		// Drop onto whatever is below (landscape or floor); tp x y z drops from z instead (a room under the ground).
		const bool bFromZ = !Arg(3).IsEmpty();
		const FVector Top(WRNumber(Arg(1)), WRNumber(Arg(2)), bFromZ ? WRNumber(Arg(3)) : 200000.f);
		FHitResult Ground;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(WRTeleport), false, Survivor);
		bool bHit = GetWorld()->LineTraceSingleByChannel(Ground, Top, Top - FVector(0.f, 0.f, 400000.f), ECC_WorldStatic, Query);
		// (On a map with lands of its own, far from players the land has no collision yet: its height, then.)
		if (WRLand::OwnLandMap() && !bFromZ) { const float Z = WRLand::GroundZAt(Top, -1.0e9f); if (Z > -1.0e8f && (!bHit || Ground.ImpactPoint.Z < Z - 50.f)) { Ground.ImpactPoint = FVector(Top.X, Top.Y, Z); bHit = true; } }
		// (dropped from a height with no collision under it yet, the deep sea floor far from anyone: at that height, not 10 m over
		// the sea: a dive to the Whale Fall came up at the surface)
		const FVector Dest = bHit ? Ground.ImpactPoint + FVector(0.f, 0.f, 120.f) : bFromZ ? Top : FVector(Top.X, Top.Y, 1000.f);
		Survivor->TeleportTo(Dest, Survivor->GetActorRotation());
		Result = FString::Printf(TEXT("at %s (ground %s)"), *Dest.ToCompactString(), bHit ? TEXT("found") : TEXT("NOT found"));
	}
	else if (Cmd == TEXT("floorscan") && Survivor)
	{
		// Testing aid: "floorscan x y z [half-width m] [step m]": over a grid round (x, y), a ray and a body-sized sweep
		// straight down from z, 8 m deep; logs each point where the ray finds a floor the body would pass through (a
		// collision hole: the ray meets a surface whichever way it faces, the body only one that faces it).
		const FVector C(WRNumber(Arg(1)), WRNumber(Arg(2)), WRNumber(Arg(3)));
		const float Half = (Arg(4).IsEmpty() ? 6.f : WRNumber(Arg(4))) * 100.f, Step = FMath::Max(5.f, (Arg(5).IsEmpty() ? 0.5f : WRNumber(Arg(5))) * 100.f);
		const FCollisionShape Body = FCollisionShape::MakeCapsule(Survivor->GetSimpleCollisionRadius() * 0.5f, Survivor->GetSimpleCollisionRadius() * 0.5f);
		FCollisionQueryParams Q(SCENE_QUERY_STAT(WRFloorScan), false, Survivor);
		int32 Points = 0, Holes = 0;
		for (float dy = -Half; dy <= Half + 1.f; dy += Step) for (float dx = -Half; dx <= Half + 1.f; dx += Step)
		{
			const FVector Top = C + FVector(dx, dy, 0.f), Bottom = Top - FVector(0.f, 0.f, 800.f);
			FHitResult Ray, Sw;
			if (!GetWorld()->LineTraceSingleByChannel(Ray, Top, Bottom, ECC_Pawn, Q)) continue;
			++Points;
			const bool bSw = GetWorld()->SweepSingleByChannel(Sw, Top, Bottom, FQuat::Identity, ECC_Pawn, Body, Q);
			if (!bSw || Sw.bStartPenetrating || Sw.ImpactPoint.Z < Ray.ImpactPoint.Z - 40.f)
			{
				++Holes;
				UE_LOG(LogWildreach, Log, TEXT("FLOORSCAN hole at %s: ray floor %.0f (%s), body %s"), *FVector(Top.X, Top.Y, 0.f).ToCompactString(), Ray.ImpactPoint.Z,
					Ray.GetComponent() ? *Ray.GetComponent()->GetName() : TEXT("?"), !bSw ? TEXT("falls through") : Sw.bStartPenetrating ? TEXT("starts in something") : *FString::Printf(TEXT("lands at %.0f"), Sw.ImpactPoint.Z));
			}
		}
		Result = FString::Printf(TEXT("%d points with a floor, %d holes"), Points, Holes);
	}
	else if (Cmd == TEXT("setdown") && Survivor)
	{
		// Testing aid for a grab's release: "setdown x y z" puts the survivor there as a grab leaves it (collision off,
		// held), then lets go as a grab does (WRCharacterBase::SetDownClear), the nearest creature within 15 m standing in for
		// the holder. x y z in rock: it must come out where it fits.
		AActor* Holder = nullptr;
		float Best = 1500.f;
		for (TActorIterator<AWRCreature> It(GetWorld()); It; ++It)
		{
			const float D = FVector::Dist(It->GetActorLocation(), Survivor->GetActorLocation());
			if (It->IsAlive() && D < Best) { Best = D; Holder = *It; }
		}
		const FVector At(WRNumber(Arg(1)), WRNumber(Arg(2)), WRNumber(Arg(3)));
		Survivor->SetActorEnableCollision(false);
		Survivor->GetCharacterMovement()->DisableMovement();
		Survivor->SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
		{
			// What the queries see there: what the body's capsule overlaps, and the first thing each way out from its middle.
			TArray<FOverlapResult> Over;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(WRSetDownProbe), false, Survivor);
			GetWorld()->OverlapMultiByChannel(Over, At, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Survivor->BodyRadius(), Survivor->BodyHalfHeight()), Q);
			FString Seen;
			for (const FOverlapResult& O : Over) Seen += FString::Printf(TEXT(" %s%s"), O.GetComponent() ? *O.GetComponent()->GetName() : TEXT("?"), O.bBlockingHit ? TEXT("(blocks)") : TEXT(""));
			for (const FVector& Dir : { FVector::UpVector, -FVector::UpVector, FVector::ForwardVector, -FVector::ForwardVector, FVector::RightVector, -FVector::RightVector })
			{
				FHitResult H;
				if (GetWorld()->LineTraceSingleByChannel(H, At, At + Dir * 400.f, ECC_Pawn, Q))
					Seen += FString::Printf(TEXT(" | %s %.0f cm %s (%s)"), *Dir.ToCompactString(), H.Distance, H.GetComponent() ? *H.GetComponent()->GetName() : TEXT("?"), FVector::DotProduct(H.ImpactNormal, Dir) < 0.f ? TEXT("its face") : TEXT("its back"));
			}
			UE_LOG(LogWildreach, Log, TEXT("SETDOWN probe at %s: a body %s there; overlaps%s"), *At.ToCompactString(),
				AWRCharacterBase::BodyFitsAt(GetWorld(), At, Survivor->BodyRadius(), Survivor->BodyHalfHeight(), Q) ? TEXT("fits") : TEXT("doesn't fit"),
				Seen.IsEmpty() ? TEXT(" nothing") : *Seen);
		}
		Survivor->SetDownClear(Holder);
		Survivor->SetActorEnableCollision(true);
		Survivor->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		Result = FString::Printf(TEXT("let go at %s by %s: now at %s"), *At.ToCompactString(), Holder ? *Holder->GetName() : TEXT("nothing"), *Survivor->GetActorLocation().ToCompactString());
	}
	else if (Cmd == TEXT("gotoaltar") && Survivor)
	{
		for (TActorIterator<AWRBossAltar> It(GetWorld()); It; ++It)
		{
			if (It->PathId == FName(*Arg(1)))
			{
				Survivor->TeleportTo(It->GetActorLocation() + FVector(150.f, 0.f, 100.f), Survivor->GetActorRotation());
				break;
			}
		}
	}
	else if (Cmd == TEXT("starve") && ASC)
	{
		ASC->SetNumericAttributeBase(UWRAttributeSet::GetHungerAttribute(), 0.f);
		ASC->SetNumericAttributeBase(UWRAttributeSet::GetThirstAttribute(), 0.f);
	}
	else if (Cmd == TEXT("water") && UWRWaterSubsystem::Get(this)) { Result = UWRWaterSubsystem::Get(this)->DevCommand(this, Args); }  // swim / drink checks
	else if (Cmd == TEXT("weather") && Args.Num() >= 3 && GetWorld()->GetSubsystem<UWRWeatherSubsystem>())
	{
		// weather <biome> <kind> [minutes] (kind "clear" ends it): start a weather now, for trying its look and counters.
		GetWorld()->GetSubsystem<UWRWeatherSubsystem>()->Force(FName(*Args[1]), FName(*Args[2]), Args.Num() >= 4 ? WRNumber(Args[3]) : 10.f);
	}
	else if (Cmd == TEXT("corruption") && Args.Num() >= 2 && PS && PS->GetSurvival()) { PS->GetSurvival()->AddCorruption(WRNumber(Args[1])); }
	else { Result = TEXT("unknown command or no pawn"); }

	UE_LOG(LogWildreach, Log, TEXT("CMD %s: %s -> %s"), *GetNameSafe(PS), *Command, Result.IsEmpty() ? TEXT("ok") : *Result);
}

// ---------------------------------------------------------------- test bot

void AWRPlayerController::WRArtCamFix(int32 bFix)
{
	bArtCamFixed = bFix != 0;
	bArtCamFrozen = bFix >= 2;
}

void AWRPlayerController::WRArtMask(int32 bOn)
{
	bArtMask = bOn != 0;
	if (AActor* Target = ArtCamTarget.Get())
	{
		// The subject and what it carries (tack, a held weapon): every visible part goes into the mask.
		TArray<AActor*> Parts{ Target };
		Target->GetAttachedActors(Parts, false, true);
		for (AActor* Part : Parts)
		{
			TInlineComponentArray<UPrimitiveComponent*> Prims(Part);
			for (UPrimitiveComponent* P : Prims)
			{
				if (WRArtMaskImpl::Maskable(P) || (!bArtMask && P->bRenderCustomDepth)) P->SetRenderCustomDepth(bArtMask);
				// Each part that goes in, and how big (12-08: half of a Hornwarden portrait was a flat green shape near the
				// camera that came in with him).
				if (bArtMask && P->bRenderCustomDepth)
				{
					const UMaterialInterface* M = P->GetMaterial(0);
					const USceneComponent* Parent = P->GetAttachParent();
					const FName Bone = Parent && Parent->GetAttachParent() ? Parent->GetAttachSocketName() : P->GetAttachSocketName();
					UE_LOG(LogWildreach, Log, TEXT("ART mask %s / %s (%s, %s) %.0f cm across, scale %.2f, on %s"), *GetNameSafe(Part), *P->GetName(), *P->GetClass()->GetName(),
						*GetNameSafe(M), P->Bounds.SphereRadius * 2.f, P->GetComponentScale().GetMax(), *Bone.ToString());
				}
			}
		}
	}
}

void AWRPlayerController::WRTuneSet(const FString& Path, float Value)
{
	FWRTuning::Get().Set(Path, Value);
}

void AWRPlayerController::WRShotSeq(const FString& Prefix, int32 Count, float Every)
{
	ShotSeqPrefix = Prefix;
	ShotSeqTaken = 0;
	ShotSeqCount = FMath::Max(0, Count);
	ShotSeqEvery = FMath::Max(0.02f, Every);
	ShotSeqNext = BotClock;
}

void AWRPlayerController::WRRecord(const FString& Prefix, int32 Frames, int32 Width, int32 Height, const FString& Keep)
{
	RecordPrefix = Prefix.IsEmpty() ? FString(TEXT("rec_")) : Prefix;
	RecordFrame = 0;
	RecordSaved = 0;
	RecordFrames = FMath::Max(0, Frames);
	RecordSize = FIntPoint(FMath::Clamp(Width, 64, 7680), FMath::Clamp(Height, 64, 4320));
	// "first-last/step,...": the windows of frames that are saved (most of a performance is a still pose)
	RecordKeep.Reset();
	TArray<FString> Windows;
	Keep.ParseIntoArray(Windows, TEXT(","));
	for (const FString& W : Windows)
	{
		FString Range, Step, First, Last;
		if (!W.Split(TEXT("/"), &Range, &Step))
		{
			Range = W;
			Step = TEXT("1");
		}
		if (!Range.Split(TEXT("-"), &First, &Last))
		{
			First = Last = Range;
		}
		RecordKeep.Add(FIntVector(FCString::Atoi(*First), FCString::Atoi(*Last), FMath::Max(1, FCString::Atoi(*Step))));
	}
	RecordTimes.Reset();
	RecordTimes.Add(TEXT("frame,world_seconds,world_delta,engine_delta,real_seconds,saved"));
	RecordRealStart = FPlatformTime::Seconds();
	if (MyHUD && RecordFrames > 0)
	{
		bRecordHUDWas = MyHUD->bShowHUD;
		MyHUD->bShowHUD = false;  // nameplates and text panels stay out of the frames
	}
	UE_LOG(LogWildreach, Log, TEXT("RECORD start %s: %d frames at %dx%d, fixed time step %s (%.4f s)"), *RecordPrefix, RecordFrames, RecordSize.X, RecordSize.Y,
		FApp::UseFixedTimeStep() ? TEXT("on") : TEXT("OFF"), FApp::GetFixedDeltaTime());
}

void AWRPlayerController::TickRecord()
{
	if (RecordFrame >= RecordFrames)
	{
		return;
	}
	// This frame's picture: the request is taken when this frame is drawn (after every tick), so the frames follow the
	// game frame for frame however long each takes to render and save.
	const double Now = GetWorld()->GetTimeSeconds();
	const double Delta = RecordFrame > 0 ? Now - RecordLastTime : double(GetWorld()->GetDeltaSeconds());
	if (RecordFrame == 0)
	{
		RecordWorldStart = Now;
	}
	bool bSave = RecordKeep.IsEmpty();
	for (const FIntVector& W : RecordKeep)
	{
		bSave |= RecordFrame >= W.X && RecordFrame <= W.Y && (RecordFrame - W.X) % W.Z == 0;
	}
	if (bSave)
	{
		ConsoleCommand(FString::Printf(TEXT("HighResShot %dx%d filename=%s%04d"), RecordSize.X, RecordSize.Y, *RecordPrefix, RecordFrame));
		++RecordSaved;
	}
	RecordTimes.Add(FString::Printf(TEXT("%d,%.6f,%.6f,%.6f,%.3f,%d"), RecordFrame, Now, Delta, FApp::GetDeltaTime(), FPlatformTime::Seconds() - RecordRealStart, bSave ? 1 : 0));
	UE_LOG(LogWildreach, Log, TEXT("RECORD frame %d world %.4f dt %.5f%s"), RecordFrame, Now, Delta, bSave ? TEXT(" saved") : TEXT(""));
	RecordLastTime = Now;
	if (++RecordFrame < RecordFrames)
	{
		return;
	}
	// Done: the timing beside the frames, and a summary for the script.
	double MinDt = TNumericLimits<double>::Max(), MaxDt = 0.0;
	for (int32 i = 2; i < RecordTimes.Num(); ++i)  // (the first frame's delta is the frame before it started)
	{
		TArray<FString> Cols;
		RecordTimes[i].ParseIntoArray(Cols, TEXT(","));
		const double Dt = Cols.Num() > 2 ? FCString::Atod(*Cols[2]) : 0.0;
		MinDt = FMath::Min(MinDt, Dt);
		MaxDt = FMath::Max(MaxDt, Dt);
	}
	const FString Csv = RecordPrefix.Contains(TEXT("/")) ? RecordPrefix + TEXT("timing.csv") : FPaths::ScreenShotDir() / RecordPrefix + TEXT("timing.csv");
	FFileHelper::SaveStringToFile(FString::Join(RecordTimes, TEXT("\n")) + TEXT("\n"), *Csv);
	UE_LOG(LogWildreach, Log, TEXT("RECORD done %s: %d frames (%d saved) over %.3f s of world time, frame step %.5f..%.5f s, %.1f s real (timing: %s)"), *RecordPrefix,
		RecordFrames, RecordSaved, Now - RecordWorldStart, RecordFrames > 2 ? MinDt : 0.0, MaxDt, FPlatformTime::Seconds() - RecordRealStart, *Csv);
	if (MyHUD)
	{
		MyHUD->bShowHUD = bRecordHUDWas;
	}
}

void AWRPlayerController::WRAnimDrive(float Angle, float Seconds, float Scale, float TurnRate)
{
	DriveAngle = Angle;
	DriveUntil = BotClock + Seconds;
	DriveScale = Scale;
	DriveTurn = TurnRate;
}

void AWRPlayerController::WRPress(FName Input, float Seconds)
{
	const EWRAbilityInput Which = Input == TEXT("heavy") ? EWRAbilityInput::Heavy : Input == TEXT("block") ? EWRAbilityInput::Block
		: Input == TEXT("dodge") ? EWRAbilityInput::Dodge : EWRAbilityInput::Light;
	BotPress(static_cast<int32>(Which), Seconds);
}

void AWRPlayerController::BotPress(int32 Input, float HoldSeconds)
{
	if (AWRCharacter* Survivor = Cast<AWRCharacter>(GetPawn()))
	{
		Survivor->BotInput(static_cast<EWRAbilityInput>(Input), true);
		BotHeld.Add({ Input, BotClock + HoldSeconds });
	}
}

void AWRPlayerController::TickBot(float DeltaTime)
{
	BotClock += DeltaTime;
	AWRCharacter* Survivor = Cast<AWRCharacter>(GetPawn());

	for (int32 i = BotHeld.Num() - 1; i >= 0; --i)
	{
		if (BotHeld[i].Value <= BotClock)
		{
			if (Survivor)
			{
				Survivor->BotInput(static_cast<EWRAbilityInput>(BotHeld[i].Key), false);
			}
			BotHeld.RemoveAt(i);
		}
	}
	const bool bRiding = Cast<AWRCreature>(GetPawn()) != nullptr;
	if (!bRiding && (!Survivor || !Survivor->IsAlive()))
	{
		// Dead: the rest wait for the next body, except commands marked "dead:" (clicks on the death screen), each with
		// the wait after it.
		while (bBotSetupDone && BotCmdQueue.Num() > 0 && BotClock >= BotCmdResume && BotCmdQueue[0].TrimStart().StartsWith(TEXT("dead:")))
		{
			const FString Cmd = BotCmdQueue[0].TrimStartAndEnd().RightChop(5).TrimStart();
			BotCmdQueue.RemoveAt(0);
			ConsoleCommand(Cmd);
			if (BotCmdQueue.Num() > 0 && BotCmdQueue[0].TrimStart().StartsWith(TEXT("wait ")))
			{
				BotCmdResume = BotClock + FCString::Atof(*BotCmdQueue[0].TrimStart().RightChop(5));
				BotCmdQueue.RemoveAt(0);
			}
		}
		// Then it presses Wake as soon as it can (at the place picked), unless its next command is for the death screen.
		FWRFlow* Flow = UI.IsValid() ? UI->GetFlow() : nullptr;
		if (Flow && (BotCmdQueue.Num() == 0 || !BotCmdQueue[0].TrimStart().StartsWith(TEXT("dead:"))))
		{
			Flow->Wake();
		}
		return;
	}

	// Run the setup commands from -wrbotcmds="cmd one|wait 3|cmd two" once the bot is in the world. They start over in
	// each world, so a run that goes through the main menu marks commands "solo:" (only on your own, before joining),
	// "net:" (only once connected to a game) or "@2:" (only in the second world this run enters: menu, game, menu...).
	if (!bBotSetupDone && BotClock > 1.5f)
	{
		bBotSetupDone = true;
		static int32 BotWorldsEntered = 0;
		BotWorld = ++BotWorldsEntered;
		FString Cmds;
		if (FParse::Value(FCommandLine::Get(), TEXT("wrbotcmds="), Cmds, false))
		{
			Cmds.ParseIntoArray(BotCmdQueue, TEXT("|"));
		}
		// (-wrbotfile=<path>: the same, a command a line: a command line holds 16,000 letters, a walk of every cave more)
		if (FParse::Value(FCommandLine::Get(), TEXT("wrbotfile="), Cmds, false))
		{
			TArray<FString> Lines;
			FFileHelper::LoadFileToStringArray(Lines, *Cmds);
			for (const FString& L : Lines) if (!L.TrimStartAndEnd().IsEmpty() && !L.StartsWith(TEXT("#"))) BotCmdQueue.Add(L.TrimStartAndEnd());
		}
	}
	while (BotCmdQueue.Num() > 0 && BotClock >= BotCmdResume && ShotSeqTaken >= ShotSeqCount)  // a shot sequence finishes first
	{
		FString Cmd = BotCmdQueue[0].TrimStartAndEnd();
		BotCmdQueue.RemoveAt(0);
		const bool bSolo = GetNetMode() == NM_Standalone;
		if (Cmd.StartsWith(TEXT("@")))
		{
			const int32 Colon = Cmd.Find(TEXT(":"));
			if (Colon < 0 || FCString::Atoi(*Cmd.Mid(1, Colon - 1)) != BotWorld) continue;
			Cmd = Cmd.RightChop(Colon + 1).TrimStart();
		}
		if (Cmd.StartsWith(TEXT("solo:")) || Cmd.StartsWith(TEXT("net:")))
		{
			if (Cmd.StartsWith(TEXT("solo:")) != bSolo) continue;
			Cmd = Cmd.RightChop(Cmd.Find(TEXT(":")) + 1).TrimStart();
		}
		if (Cmd.StartsWith(TEXT("wait ")))
		{
			BotCmdResume = BotClock + FCString::Atof(*Cmd.RightChop(5));
			break;
		}
		if (Cmd.StartsWith(TEXT("waitwalk")))
		{
			// Until the walk (WRWalkTo) ends, arrived or stuck, at most N s: a walk test needn't sit out a fixed wait.
			if (WaitWalkUntil < 0.f) WaitWalkUntil = BotClock + FMath::Max(1.f, FCString::Atof(*Cmd.RightChop(Cmd.StartsWith(TEXT("waitwalk!")) ? 9 : 8)));
			// (waitwalk! N: looks every frame and goes straight on, for a route of many short legs)
			const bool bQuick = Cmd.StartsWith(TEXT("waitwalk!"));
			if (bWalking && BotClock < WaitWalkUntil)
			{
				BotCmdQueue.Insert(Cmd, 0);
				BotCmdResume = BotClock + (bQuick ? 0.01f : 0.25f);
				break;
			}
			WaitWalkUntil = -1.f;
			BotCmdResume = BotClock + (bQuick ? 0.01f : 0.5f);
			break;
		}
		if (Cmd.StartsWith(TEXT("slomo ")))
		{
			// The world's clock x N (the engine's own slomo wants a cheat manager): a long walk test at 3x.
			if (AWorldSettings* Ws = GetWorldSettings(); Ws && HasAuthority()) Ws->SetTimeDilation(FMath::Clamp(FCString::Atof(*Cmd.RightChop(6)), 0.1f, 8.f));
			continue;
		}
		if (Cmd.StartsWith(TEXT("waitready")))
		{
			// Until the loading cover is gone (the island in, its art unpacked, the shaders made), at most N s: pictures
			// taken on fixed waits caught the loading screen at 1280x720 (uishots' first four, 12-07). And until the lands
			// stand: a test's game without graphics has no cover, and builds them at a few frames a second (12-28).
			if (WaitWalkUntil < 0.f) WaitWalkUntil = BotClock + FMath::Max(1.f, FCString::Atof(*Cmd.RightChop(9)));
			const FWRFlow* Flow = UI.IsValid() ? UI->GetFlow() : nullptr;
			if (Flow && (Flow->GetCover() != FWRFlow::ECover::None || WRPerf::SinceBuilding() < 3.0) && BotClock < WaitWalkUntil)
			{
				BotCmdQueue.Insert(Cmd, 0);
				BotCmdResume = BotClock + 0.25f;
				break;
			}
			WaitWalkUntil = -1.f;
			BotCmdResume = BotClock + 0.5f;
			break;
		}
		if (Cmd.StartsWith(TEXT("waitat ")))
		{
			// waitat X Y: until this client's survivor stands within 2 m of there (a teleport is the server's: one still loading
			// took over 2 s to answer, and the step after a fixed wait was done from the old spot), at most 20 s.
			if (WaitWalkUntil < 0.f) WaitWalkUntil = BotClock + 20.f;
			TArray<FString> Xy;
			Cmd.RightChop(7).ParseIntoArrayWS(Xy);
			const FVector2D Goal(Xy.Num() > 0 ? FCString::Atod(*Xy[0]) : 0.0, Xy.Num() > 1 ? FCString::Atod(*Xy[1]) : 0.0);
			if ((!Survivor || FVector2D::Distance(FVector2D(Survivor->GetActorLocation()), Goal) > 200.0) && BotClock < WaitWalkUntil)
			{
				BotCmdQueue.Insert(Cmd, 0);
				BotCmdResume = BotClock + 0.1f;
				break;
			}
			WaitWalkUntil = -1.f;
			continue;
		}
		if (Cmd.StartsWith(TEXT("waitchat ")))
		{
			// Two bots in step: wait until a chat line with this in it has come (anyone's, since this bot began).
			const FString Want = Cmd.RightChop(9).TrimStartAndEnd();
			if (!BotHeard.ContainsByPredicate([&Want](const FString& Line) { return Line.Contains(Want); }))
			{
				BotCmdQueue.Insert(Cmd, 0);
				BotCmdResume = BotClock + 0.25f;
				break;
			}
			continue;
		}
		ConsoleCommand(Cmd);
	}
	if (!Survivor)
	{
		return;
	}
	if (ShotSeqTaken < ShotSeqCount && BotClock >= ShotSeqNext)
	{
		ConsoleCommand(FString::Printf(TEXT("HighResShot 1280x720 filename=%s%02d"), *ShotSeqPrefix, ShotSeqTaken++));
		ShotSeqNext += ShotSeqEvery;
	}
	if (BotClock < DriveUntil)
	{
		// WRAnimDrive: strafe / back off / circle relative to the camera (animation captures).
		SetControlRotation(GetControlRotation() + FRotator(0.f, DriveTurn * DeltaTime, 0.f));
		if (DriveScale > 0.f)
		{
			Survivor->AddMovementInput(FRotator(0.f, GetControlRotation().Yaw + DriveAngle, 0.f).Vector(), DriveScale);
		}
	}
	if (bWalking)
	{
		const FVector Here = Survivor->GetActorLocation();
		const FVector2D To = WalkTarget - FVector2D(Here.X, Here.Y);
		const float Dist = To.Size();
		// Moved 50 m+ in a frame: a teleport that reached this client after the walk began (a slow load). Count from here.
		if (!WalkLastHere.IsZero() && FVector::Dist2D(Here, WalkLastHere) > 5000.f)
		{
			UE_LOG(LogWildreach, Log, TEXT("WALK moved to %s by the server: %.0f m to go from here"), *Here.ToCompactString(), Dist / 100.f);
			WalkBestDist = Dist;
			WalkLastProgress = BotClock;
		}
		WalkLastHere = Here;
		if (Dist < WalkBestDist - 100.f)
		{
			WalkBestDist = Dist;
			WalkLastProgress = BotClock;
			WalkDetours = 0;
		}
		if (Dist < WalkRadius)
		{
			UE_LOG(LogWildreach, Log, TEXT("WALK arrived after %.0f s (%.1f min) at %s"), BotClock - WalkStart, (BotClock - WalkStart) / 60.f, *Here.ToCompactString());
			bWalking = false;
		}
		else if (BotClock - WalkLastProgress > 15.f)
		{
			UE_LOG(LogWildreach, Log, TEXT("WALK stuck at %s, %.0f m from target after %.0f s"), *Here.ToCompactString(), Dist / 100.f, BotClock - WalkStart);
			// What stands in the way: the body swept a metre and a half on toward the target, at its feet, knees and chest.
			if (UCapsuleComponent* Cap = Survivor->GetCapsuleComponent())
			{
				const FVector Dir(To.GetSafeNormal(), 0.f);
				FCollisionQueryParams Q(TEXT("WalkStuck"), false, Survivor);
				for (const float Up : { -60.f, 0.f, 60.f })
				{
					FHitResult Hit;
					const FVector From = Here + FVector(0.f, 0.f, Up);
					if (GetWorld()->SweepSingleByChannel(Hit, From, From + Dir * 150.f, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(Cap->GetScaledCapsuleRadius() * 0.8f), Q))
					{
						UE_LOG(LogWildreach, Log, TEXT("WALK blocked (%+.0f cm) by %s / %s at %s, normal %s"), Up, *GetNameSafe(Hit.GetActor()), *GetNameSafe(Hit.GetComponent()), *Hit.ImpactPoint.ToCompactString(), *Hit.ImpactNormal.ToCompactString());
					}
				}
			}
			bWalking = false;
		}
		else
		{
			if (BotClock >= WalkNextLog)
			{
				WalkNextLog = BotClock + 30.f;
				UE_LOG(LogWildreach, Log, TEXT("WALK %.0f s: at %s, %.0f m to go"), BotClock - WalkStart, *Here.ToCompactString(), Dist / 100.f);
			}
			// Held up a few seconds: step round it as a person would, to one side then the other, wider each time (12-08:
			// the walker went straight at its target and a boss's 70 cm shrine-stone on the way stopped it for good). A wall
			// or a cliff still stops it: four tries in the 15 s before it counts as stuck.
			const float Held = BotClock - WalkLastProgress;
			if (BotClock >= WalkDetourUntil && Held > 3.f * (WalkDetours + 1) && WalkDetours < 4)
			{
				WalkDetourYaw = (WalkDetours % 2 == 0 ? 1.f : -1.f) * (60.f + 15.f * (WalkDetours / 2));
				WalkDetourUntil = BotClock + 1.5f;
				++WalkDetours;
				UE_LOG(LogWildreach, Log, TEXT("WALK held up at %s: stepping %.0f degrees off the line"), *Here.ToCompactString(), WalkDetourYaw);
			}
			const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)) + (BotClock < WalkDetourUntil ? WalkDetourYaw : 0.f);
			SetControlRotation(FRotator(0.f, Yaw, 0.f));
			Survivor->AddMovementInput(FRotator(0.f, Yaw, 0.f).Vector(), 1.f);
		}
		return;
	}
	if (bBotPaused)
	{
		return;
	}

	if (bBotGather)
	{
		// Walk to the nearest standing resource node (or island tree / rock / shrub, WRGather) and swing at it.
		const FVector Here = Survivor->GetActorLocation();
		FVector Best = FVector::ZeroVector;
		float BestDist = 1e9f;
		float Reach = 180.f;
		// (WRGather node: any of them; WRGather berr: the nearest whose item's name holds that)
		const bool bAnyNode = BotGatherGroup == TEXT("node") || BotGatherGroup == TEXT("any");
		const bool bByItem = !bAnyNode && BotGatherGroup != TEXT("tree") && BotGatherGroup != TEXT("rock") && BotGatherGroup != TEXT("shrub");
		for (TActorIterator<AWRResourceNode> It(GetWorld()); It && (bAnyNode || bByItem); ++It)
		{
			if (bByItem && !It->ItemId.ToString().Contains(BotGatherGroup)) continue;
			const float D = FVector::Dist2D(It->GetActorLocation(), Here);
			if (!It->IsDepleted() && D < BestDist)
			{
				BestDist = D;
				Best = It->GetActorLocation();
			}
		}
		const AWRDressing* Dressing = BotGatherGroup == TEXT("node") || bByItem ? nullptr : UWRDressingSubsystem::FindDressing(GetWorld());
		FVector Ground;
		if (Dressing && Dressing->FindNearest(Here, BotGatherGroup == TEXT("any") ? FString() : BotGatherGroup, FMath::Min(BestDist, 6000.f), Ground))
		{
			BestDist = FVector::Dist2D(Ground, Here);
			Best = Ground;
			Reach = 220.f;  // rocks are wide: stop outside them
		}
		if (BestDist < 1e9f)
		{
			const FVector To = Best - Here;
			SetControlRotation(To.Rotation());
			if (BestDist > Reach)
			{
				Survivor->AddMovementInput(To.GetSafeNormal2D(), 1.f);
			}
			else if (BotClock >= BotNextAttack)
			{
				BotNextAttack = BotClock + 0.9f;
				BotPress(static_cast<int32>(EWRAbilityInput::Light), 0.05f);
			}
		}
		return;
	}

	if (!LockTarget.IsValid() || !LockTarget->IsAlive())
	{
		SetLockTarget(FindTarget(8000.f, 180.f));
	}
	AWRCharacterBase* Target = LockTarget.Get();

	if (BotClock >= BotNextReport)
	{
		BotNextReport = BotClock + 5.f;
		const UWRAttributeSet* A = Survivor->GetAttributes();
		const UWRPathComponent* Paths = UWRPathComponent::FindFor(Survivor);
		UE_LOG(LogWildreach, Log, TEXT("BOT %s hp=%.0f/%.0f st=%.0f heat=%.0f chill=%.0f main=%s(%d/%d) sub=%s(%d) target=%s dist=%.0f"),
			*GetNameSafe(Survivor), A ? A->GetHealth() : -1.f, A ? A->GetMaxHealth() : -1.f, A ? A->GetStamina() : -1.f,
			A ? A->GetHeat() : -1.f, A ? A->GetChill() : -1.f,
			Paths ? *Paths->GetMainPath().ToString() : TEXT("?"), Paths ? Paths->GetSpent(Paths->GetMainPath()) : 0,
			Paths ? Paths->GetEarned(Paths->GetMainPath()) : 0,
			Paths ? *Paths->GetSubPath().ToString() : TEXT("?"), Paths ? Paths->GetSpent(Paths->GetSubPath()) : 0,
			*GetNameSafe(Target), Target ? FVector::Dist(Target->GetActorLocation(), Survivor->GetActorLocation()) : -1.f);
	}

	// Drink a potion when low (the belt cooldown paces it).
	if (const UWRAttributeSet* A = Survivor->GetAttributes())
	{
		if (A->GetHealth() < A->GetMaxHealth() * 0.4f && BotClock >= BotNextPotion)
		{
			BotNextPotion = BotClock + 3.f;
			UsePotion();
		}
	}

	if (!Target)
	{
		return;
	}

	const FVector To = Target->GetActorLocation() - Survivor->GetActorLocation();
	const float Dist = To.Size2D();
	if (Dist > 170.f)
	{
		Survivor->AddMovementInput(To.GetSafeNormal2D(), 1.f);
	}

	if (BotClock >= BotNextDodge)
	{
		BotNextDodge = BotClock + FMath::FRandRange(4.f, 7.f);
		BotPress(static_cast<int32>(EWRAbilityInput::Dodge), 0.05f);
		return;
	}
	if (Dist < 450.f && BotClock >= BotNextBlock)
	{
		// Raise the guard now and then (the first moments of a block are a parry). Hold off
		// attacking around it, since you can't block mid-swing.
		BotNextBlock = BotClock + FMath::FRandRange(3.f, 6.f);
		BotBlockAt = BotClock + 0.8f;
		BotNextAttack = FMath::Max(BotNextAttack, BotClock + 2.f);
		BotNextSpell = FMath::Max(BotNextSpell, BotClock + 2.f);
	}
	if (BotBlockAt > 0.f && BotClock >= BotBlockAt)
	{
		BotBlockAt = 0.f;
		BotPress(static_cast<int32>(EWRAbilityInput::Block), 1.0f);
		return;
	}
	if (Dist < 2500.f && BotClock >= BotNextSpell)
	{
		// Rotate through the path abilities in the quick slots (spells and weapon arts).
		// Pairs same-path abilities (shard, slash, shard, slash, bolt, slash...) like a player stacking buildup.
		// Slots 2 and 4 are weapon arts (melee), so only use those in reach.
		static const int32 Pattern[] = { 0, 1, 0, 1, 2, 3, 2, 3 };
		const int32 Slot = Pattern[BotSpellSlot++ % 8];
		if ((Slot == 1 || Slot == 3) && Dist > 260.f)
		{
			BotNextSpell = BotClock + 0.2f;
			return;
		}
		BotNextSpell = BotClock + 1.3f;
		BotPress(static_cast<int32>(EWRAbilityInput::Slot1) + Slot, 0.05f);
		return;
	}
	if (Dist <= 260.f && BotClock >= BotNextAttack)
	{
		BotNextAttack = BotClock + 0.8f;
		const bool bHeavy = FMath::RandRange(0, 3) == 0;
		BotPress(static_cast<int32>(bHeavy ? EWRAbilityInput::Heavy : EWRAbilityInput::Light), 0.05f);
	}
}
