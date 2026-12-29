#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "WRFlowTypes.h"
#include "WRGod.h"
#include "WRClanPins.h"
#include "WRPlayerController.generated.h"

class AWRCharacterBase;
class AWRCharacter;
class AWRStation;
class AWRHearth;

enum class EWRMenu : uint8
{
	None,
	Craft,
	Inventory,
	Build,
	Chest,
	Claim,
	Tame,
	Taming,    // a knocked-out wild creature: give food, kibble, narcotics
	Skills,
	Paths,
	Map,       // the journal's map tab
	Hearth,    // the Hearth: tech level, cores, unlocks
	Settings,  // settings: controls (key bindings) and more
	Door,      // a code-lock door's keypad (MenuPiece)
	Clan,      // the journal's Clan tab
	Cook,      // a cooking pot or oven's Cook screen (MenuStation): discovery cooking (WRUICook)
	Machine,   // a machine's screen (MenuPiece): power, slots, switches (WRUIMachine)
	TameCard,  // a tame's card (MenuCreature): stats, skills, tack, family, packs (WRUITameCard; the wheel's Tend)
	Incubator, // an incubator's screen (MenuPiece): the egg, its fuel (WRUIIncubator)
	Stable,    // a stable's screen (MenuPiece): your tames in its stalls and near it (WRUIStable; cooks/cookpass-taming.md 3.9)
	World,     // a world system's screen (WorldScreen / WorldTarget): shrine, talk, trade, messages (WRUIWorld)
	Quests,    // the journal's Quests tab (WRUIWorld)
	Artifacts, // the journal's Artifacts tab: the belt, the pouch, geis records, the band (WRUIPortals)
	Deeds,     // the journal's Deeds tab: achievements, records, titles, cosmetics, prestige marks (WRUIEndgame)
	God,       // the testers' god mode panel (WRUIGod): only a verified tester ever opens it (WRGod)
};

class AWRBuildPiece;

/** One line of a menu and the server command it runs (or empty for a header line). */
struct FWRMenuEntry
{
	FString Label;
	FString Command;
	bool bAvailable = true;
};

/**
 * Lock-on targeting, developer commands (WR*), and a scripted test bot (-wrbot) used
 * by headless multiplayer tests.
 */
/** Chat channels (AWRPlayerController::ServerChat; cooks/cookpass-multiplayer.md 3.3). WhisperSent: your own whisper, as you see it. */
namespace WRChat
{
	enum EChannel : uint8 { Global = 0, Local = 1, Clan = 2, Whisper = 3, System = 4, WhisperSent = 5 };
}

UCLASS()
class WILDREACH_API AWRPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AWRPlayerController();

	virtual void PlayerTick(float DeltaTime) override;
	virtual void SetupInputComponent() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** The stone-and-leather UI (local players; null on servers and with -oldui). */
	class FWRPlayerUI* GetUI() const { return UI.Get(); }
	/** Open a menu / journal tab (None closes it). */
	void SetMenu(EWRMenu NewMenu);
	/** Send a gameplay command to the server ("slot 3", "craft hunting_bow none", "store 4 20"...). */
	void SendCommand(const FString& Command) { ServerCommand(Command); }
	/** A notice shown like the server's, without a round trip. */
	void ShowLocalNotice(const FString& Message);
	/** What E does right now (the same as a tap of it). */
	void InteractNow() { WRInteract(); }
	/** The keypad of a code-lock door (EWRMenu::Door): to enter its code, or, yours, to set or remove it. */
	void OpenDoorKeypad(AWRBuildPiece* Door);
	AWRStation* GetMenuStation() const { return MenuStation.Get(); }
	AWRBuildPiece* GetMenuPiece() const { return MenuPiece.Get(); }
	class AWRCreature* GetMenuCreature() const { return MenuCreature.Get(); }
	/** Building: snap pieces to each other (F). */
	bool IsSnapOn() const { return SnapMode != 0; }
	/** 0 off (placed freely, any angle), 1 the grid, 2 the fine grid: F goes round them. */
	int32 GetSnapMode() const { return SnapMode; }
	/** Building: how far the rotate key turns the piece right now; 0 = it's free, facing the way you look. */
	float GetPlaceStep() const { return PlaceStep; }
	/** F10: leave the game and go back to the main menu. */
	void ReturnToMenu();

	AWRCharacterBase* GetLockTarget() const { return LockTarget.Get(); }
	/** Where the lock aims (the lock point of a big body, else just over its middle): the lock mark sits there. */
	FVector GetLockAimLocation() const;
	/** Seconds since the lock landed or moved to another point (the mark's ring eases in over the first moments). */
	float GetLockAge() const { return LockAge; }
	/** The pad's right stick flicked while locked on: the lock moves to the nearest target that way on screen. */
	void FlickLock(FVector2D Stick);
	/** A fast sideways mouse sweep while locked on (WRInput::MouseLook). */
	void MouseFlick(FVector2D Delta);
	/** Two-handing on a hold (keyboard TwoHand, pad D-pad down whose tap stays the belt). */
	void BeginTwoHandHold(bool bPadBelt);
	void EndTwoHandHold(bool bPadBelt);
	FTimerHandle TwoHandTimer;
	bool bTwoHandFired = false;
	bool bTwoHandFromBelt = false;
	/** The lock point of a big body being aimed at (INDEX_NONE: its centre). */
	int32 GetLockPoint() const { return LockPoint; }
	/** Building: snap off / grid / fine grid in turn (the Snap key; D-pad down while placing on a pad). */
	void CycleSnap() { ToggleSnap(); }

	/** Report a problem: a client's report travels to the host in pieces (WRReport), Kind 0 the JSON, 1 the picture. */
	UFUNCTION(Server, Reliable) void ServerReportPart(int32 Id, int32 Part, int32 Parts, uint8 Kind, const TArray<uint8>& Bytes);
	/** Server: what this player has locked on to (spells lead and curve toward it). */
	AWRCharacterBase* GetServerLock() const { return ServerLock.Get(); }

	/** Nearest altar in interact range (client-side, for the HUD prompt). */
	class AWRBossAltar* FindNearbyAltar() const;
	AWRStation* FindNearbyStation() const;
	AWRHearth* FindNearbyHearth() const;

	// --- Menus (client-side state; actions go to the server as validated commands) ---
	EWRMenu GetMenu() const { return Menu; }
	int32 GetMenuIndex() const { return MenuIndex; }
	FName GetMenuElement() const { return MenuElement; }
	FString GetMenuTitle() const;
	TArray<FWRMenuEntry> BuildMenuEntries() const;

	UFUNCTION(Exec) void WRCraft(FName Recipe, FName Element);
	UFUNCTION(Exec) void WRUseSlot(int32 Slot);
	UFUNCTION(Exec) void WRRepair(FName Slot);
	UFUNCTION(Exec) void WRUpgrade(FName Slot);
	UFUNCTION(Exec) void WRUnequip(FName Slot);
	/** Use the first inventory slot holding this item (testing). */
	UFUNCTION(Exec) void WREquip(FName Item);
	/** Teleport next to the nearest station of a type, or "hearth" (testing). */
	UFUNCTION(Exec) void WRGoTo(FName What, FName Extra);
	UFUNCTION(Exec) void WRTame(FName Order);
	/** Every tame of yours within 30 m takes the order (follow, stay, aggressive, passive). */
	UFUNCTION(Exec) void WRTameAll(FName Order);
	void WhistlePressed();
	void LightTogglePressed();
	void WhistleReleased();
	UFUNCTION(Exec) void WRDismount();
	UFUNCTION(Exec) void WRTorpor(float Amount);
	UFUNCTION(Exec) void WRTameStat();
	/** Testing (cooks/build-taming.md): "now" tames the nearest wild creature; "bond N", "grow X", "care", "mate", "hatch". */
	UFUNCTION(Exec) void WRTameDev(const FString& What);
	/** Knockout taming (the Taming menu's lines): all of a food into the nearest knocked-out creature's stash / a narcotic. */
	UFUNCTION(Exec) void WRTameGive(FName Item);
	UFUNCTION(Exec) void WRNarcotic();
	/** Dev/test: send a gameplay command to the server as a screen's button does ("WRCmd hearthfeed", "WRCmd claimdeposit"). */
	UFUNCTION(Exec) void WRCmd(const FString& Command);
	/** Dev: deal damage (optionally fire/frost) to the nearest boss as this player. */
	UFUNCTION(Exec) void WRBossDmg(float Amount, FName Element);
	UFUNCTION(Exec) void WRArtifacts(int32 bOn);
	UFUNCTION(Exec) void WRBossDmgPct(float Percent, FName Element);
	/** Clans: WRClan create|invite|join|leave|kick|info [name]. */
	UFUNCTION(Exec) void WRClan(const FString& Action, const FString& Name);
	UFUNCTION(Exec) void WRPerk(FName Skill, int32 TierLevel, int32 Option);
	/** Dev: set a life skill level / award XP. */
	UFUNCTION(Exec) void WRSkill(FName Skill, int32 Level);
	UFUNCTION(Exec) void WRSkillXP(FName Skill, int32 XP);
	UFUNCTION(Exec) void WRSkillStat(FName Stat);
	UFUNCTION(Exec) void WRHitPlayer(const FString& Name, float Damage);
	/** Dev: what biome hazard is underfoot, and does it affect me. */
	UFUNCTION(Exec) void WRHazard();
	/** Dev/test: press the ability in quick slot 1-8 (as the number keys do). */
	UFUNCTION(Exec) void WRCast(int32 Slot);
	/** Dev/test: learn a tree node through the same server command the Paths menu sends. */
	UFUNCTION(Exec) void WRLearn(FName Path, FName Node);
	/** Dev/test: chat a message; toggle the map list. */
	UFUNCTION(Exec) void WRSay(const FString& Message);
	/** The ~ console: the plain commands (/fly, /ghost: WRGod::Quick) go to the server; everything else as usual. */
	virtual FString ConsoleCommand(const FString& Command, bool bWriteToLog = true) override;
	/** The chat line with a "/" typed, for the plain commands. */
	void OpenCommandLine();
	UFUNCTION(Exec) void WRMap();

	// --- Building ---
	bool IsPlacing() const { return !PlacingPiece.IsNone(); }
	FName GetPlacingPiece() const { return PlacingPiece; }
	bool IsPlacementValid() const { return bPlaceValid; }
	const FString& GetPlacementWhy() const { return PlaceWhy; }
	void ConfirmPlacement();
	/** The rotate key went down: one step on a grid; free, a small turn, and held it keeps turning. */
	void RotatePlacement();
	void RotatePlacementEnd();
	/** The mouse wheel while placing: a step on a grid, free a fine turn. */
	void WheelPlacement(int32 Dir);
	void CancelPlacement();
	/** The pad's build mode (cookpass-building 3.1; ui-controls 2.1): LB / RB turn -/+ a step (22.5 deg free, the grid's
	 *  step on a grid), held they repeat (building.padRepeat); D-pad left / right the previous / next piece of the open
	 *  category, D-pad up the next category. */
	void PadTurn(int32 Dir);
	void PadTurnEnd(int32 Dir);
	void CycleBuildPiece(int32 Dir);
	void CycleBuildTab();
	/** Copy (pad X, the BuildCopy key, middle mouse): start placing the built piece you aim at, turned as it is. */
	void CopyAimedPiece();
	/** The build bar's open tab (the bar and the pad's D-pad share it). */
	FName GetBuildTab() const { return BuildTab; }
	void SetBuildTab(FName Tab) { BuildTab = Tab; }
	/** Demolish mode (the build bar's button, the Demolish key): on, bringing the build bar up, or back off to the bar. */
	void ToggleDemolish();
	bool IsDemolishing() const { return PlacingPiece == TEXT("demolish"); }
	/** Nearest built piece in range; bUsableOnly skips walls, floors, decor and stations (what E can't use on the piece itself). */
	AWRBuildPiece* FindNearbyPiece(float Range = 350.f, bool bUsableOnly = false) const;
	/** What E uses (and the prompt shows): the nearer of the nearest usable piece (door, chest, bed, crop, claim) and station. */
	AActor* FindUseTarget() const;
	class AWRCreature* FindNearbyCreature(bool bOwnTame, float Range = 450.f) const;
	/** Your living tames within the whistle's earshot (tuning taming.whistleRange), nearest first (this machine's view). */
	int32 TamesInEarshot(TArray<class AWRCreature*>* Out = nullptr) const;

	/** Place a piece at a world spot (testing; normal play uses the build ghost). */
	UFUNCTION(Exec) void WRPlace(FName Piece, float X, float Y, float Z, float Yaw);
	UFUNCTION(Exec) void WRSetCode(const FString& Code);
	UFUNCTION(Exec) void WRCode(const FString& Code);
	/** Remove your piece standing at X Y Z (no arguments: the nearest one); half the cost back. */
	UFUNCTION(Exec) void WRDemolish(float X = 0.f, float Y = 0.f, float Z = 0.f);
	/** Bots: the build ghost as a player gets it (B menu pick): WRGhost <piece>, aim with WRLook, then WRGhostPlace logs where it snapped and places it. */
	UFUNCTION(Exec) void WRGhost(FName Piece);
	UFUNCTION(Exec) void WRGhostPlace();
	/** Testing: where the build ghost is now and how it looks, without placing it. */
	UFUNCTION(Exec) void WRGhostInfo();
	/** Testing: press the rotate key (WRGhostTurn), or wheel Dir notches (WRGhostTurn 1 / -1). */
	UFUNCTION(Exec) void WRGhostTurn(int32 WheelDir = 0);
	/** Testing: WRSnap off | grid | fine. */
	UFUNCTION(Exec) void WRSnap(FName Mode);
	/** Testing: press the lock-on key. */
	UFUNCTION(Exec) void WRLockOn();
	/** N sword hits on the nearest building piece (testing raids/collapse). */
	UFUNCTION(Exec) void WRHitPiece(int32 Hits);

	/** Short message from the server ("Frost is now your subclass."), shown by the HUD for a few seconds. */
	const FString& GetNotice() const { return Notice; }
	double GetNoticeTime() const { return NoticeTime; }

	UFUNCTION(Client, Reliable) void ClientNotify(const FString& Message);
	/** The host is closing the world (cooks/cookpass-multiplayer.md 3.4): this client's card will say so, not "lost". */
	UFUNCTION(Client, Reliable) void ClientHostClosing();
	/** Kicked or banned: the reason goes on the main menu's card. */
	virtual void ClientWasKicked_Implementation(const FText& KickReason) override;
	/** Server, the listen host leaving: tells everyone else the world is closing and saves them all; true if anyone
	 *  else was here (leave a moment later, so the word reaches them first). */
	bool AnnounceHostClosing();
	/** The testers' god mode (WRGod, cooks/build-godmode.md): the server's nonce at login; a tester's proof for it (from the
	 *  Freedom35 site); the Travel page's list of places. */
	UFUNCTION(Client, Reliable) void ClientGodChallenge(const FString& Nonce);
	UFUNCTION(Server, Reliable) void ServerGodProof(const FString& Proof);
	UFUNCTION(Client, Reliable) void ClientGodPlaces(const TArray<FWRGodPlace>& Places);
	/** Map pins shared with the clan (WRClanPins, cooks/wild-answers-1116.md 4.2): this player's own pins up to the server
	 *  (it fills in the owner and clamps them); their clanmates' pins down from it. */
	UFUNCTION(Server, Reliable) void ServerMapPins(const TArray<FWRSharedPin>& Pins);
	UFUNCTION(Client, Reliable) void ClientClanPins(const TArray<FWRSharedPin>& Pins);
	/** Server only (not an RPC): a command as the controller's own testing commands run it (the god commands' jump-starts). */
	void RunDevCommand(const FString& Command) { RunServerCommand(Command); }
	/** The god-mode panel open / shut (its key, the pad's page cycle): nothing at all unless this player is a verified tester. */
	void ToggleGod();
	/** World systems (WRWorldSystems.h): open one of their screens (shrine, talk, trade, msgwrite, msgread) about Target. */
	UFUNCTION(Client, Reliable) void ClientOpenWorldScreen(FName Screen, AActor* Target);
	/** An achievement earned (WRDeeds): its toast, top-centre for 3 s, queued. */
	UFUNCTION(Client, Reliable) void ClientDeed(FName Id);
	/** A kill-time board (WRRecords) as JSON: Board None is the summary of every board. */
	UFUNCTION(Client, Reliable) void ClientRecords(FName Board, const FString& Json);
	/** The toasts waiting to show (the UI takes them in order). */
	TArray<FName> DeedToasts;
	/** Which world screen shows under EWRMenu::World, and the thing it's about. */
	FName WorldScreen;
	TWeakObjectPtr<AActor> WorldTarget;
	/** A creature raid on your claim (WRRaids): the notice, and for the warning (Stage 0) a banner with the raiders'
	 *  portrait and Title ("Cinderfangs"). Stage 1: they're here; 2: it's over. */
	UFUNCTION(Client, Reliable) void ClientRaid(FName Portrait, const FString& Title, const FString& Message, uint8 Stage);
	/** The raid on your claim as the HUD's tracker shows it, sent each raid step: Stage 0 coming (Seconds until they do,
	 *  from Way), 1 on (Left of Total still alive, Seconds until the rest give up). It goes when the updates stop. */
	UFUNCTION(Client, Unreliable) void ClientRaidTrack(uint8 Stage, uint8 Left, uint8 Total, float Seconds, const FString& Way);
	/** The tracker's line now; false when no raid is on your claim. */
	bool GetRaidTrack(uint8& OutStage, int32& OutLeft, int32& OutTotal, float& OutSeconds, FString& OutWay) const;
	/** You died: the death screen's killer, bag and respawn (WRFlowDeath.cpp sends it, WRUIFlow shows it). */
	UFUNCTION(Client, Reliable) void ClientDeathNote(const FWRDeathNote& Note);
	/** The death screen's pick of where to wake (an index into the note's Wake list). */
	UFUNCTION(Server, Reliable) void ServerChooseWake(int32 Index);
	/** The death screen's Wake button: wake at this place (an index into the note's Wake list). */
	UFUNCTION(Server, Reliable) void ServerWake(int32 Index);

	UFUNCTION(Exec) void WRInteract();
	/** Testing / screenshot aid: open a menu (inventory, build, skills, paths) on line Select, toggle the map (map),
	 *  press Enter on the selected line (confirm) or close it (none). Tools\menushots.ps1 uses it. */
	UFUNCTION(Exec) void WRMenu(FName Which, int32 Select);
	/** Testing / screenshot aid: hold a wheel open with a wedge lit (0, 1 ability wheels, 2 tame orders; -1 closes); toggle the controls help. */
	UFUNCTION(Exec) void WRWheel(int32 Which, int32 Hover);
	UFUNCTION(Exec) void WRHelp();
	/** Dev: log what's under the player and at the middle of the view (actor, component, material), and any big flat
	 *  surface over this spot: for rendering faults such as ground that draws as something else. */
	UFUNCTION(Exec) void WRProbe();
	/** Logs "NEAR ...": the creatures within Metres (default 120), each kind's count and its nearest one's distance. */
	UFUNCTION(Exec) void WRNear(float Metres = 120.f);
	UFUNCTION(Exec) void WRGive(FName Item, int32 Count);
	/** Testing (cooks/build-crafting.md): set the nearest Hearth to tech level 1-5 (steel at 4, starsteel at 5) by giving it
	 *  that many different cores; the island's real cores stay first. */
	UFUNCTION(Exec) void WRHearthLevel(int32 Level);
	/** Ranged weapon (bots): out (1) / away (0), aim, fire, cycle ammo, face the nearest creature of an id. */
	UFUNCTION(Exec) void WRRanged(int32 bOn);
	UFUNCTION(Exec) void WRAim(int32 bOn);
	UFUNCTION(Exec) void WRBody(FName Sex, int32 Face, int32 Build);
	UFUNCTION(Exec) void WRFire();
	UFUNCTION(Exec) void WRAmmo(int32 Dir);
	UFUNCTION(Exec) void WRAimAt(FName Creature);
	/** Testing aid: root the wild creatures within 30 m for some seconds / remove them and the training dummies. */
	UFUNCTION(Exec) void WRHold(float Seconds);
	UFUNCTION(Exec) void WRClearCreatures();
	/** Set the world clock to an hour (0-24; jumps forward to the next time it's that hour). */
	UFUNCTION(Exec) void WRHour(float Hour);
	/** Log the island wildlife: sites, how many packs are out, what lives within 300 m, the nearest quiet site. */
	UFUNCTION(Exec) void WRWildlife();
	/** Testing aid: what of the island this machine has loaded (landscape pieces, the area they cover, the range). */
	UFUNCTION(Exec) void WRStreaming();
	/** Testing aid: spawn a creature at world X/Y (on the ground) / set the nearest wild one of an id to a fraction of its health. */
	UFUNCTION(Exec) void WRSpawnAt(FName Creature, float X, float Y);
	UFUNCTION(Exec) void WRCreatureHP(FName Creature, float Fraction);
	/** Log what this machine's sky shows: hour, sun and moon height and light, exposure (SKY ...). */
	UFUNCTION(Exec) void WRSky();
	/** Teleport to world X/Y (cm), dropped onto the ground. */
	UFUNCTION(Exec) void WRTeleport(float X, float Y);
	/** Set the camera direction (local). */
	UFUNCTION(Exec) void WRLook(float Yaw, float Pitch);
	/** Bot walks straight toward world X/Y (cm) and logs the time it takes, or where it got stuck; it has arrived within
	 *  Radius cm (4 m if not given: a cave walk wants ~1.2 m, or it cuts the corners of narrow passages). */
	UFUNCTION(Exec) void WRWalkTo(float X, float Y, float Radius = 400.f);
	void UsePotion();
	void UseFood();
	void UseDrink();
	/** First or third person (same as V). */
	UFUNCTION(Exec) void WRView(FName Mode);
	/** Stop/start the test bot's own actions (it keeps running queued commands). */
	UFUNCTION(Exec) void WRBotPause(int32 bPause);
	/** Bot: walk to the nearest tree / rock / shrub (the island's), node (resource nodes) or any, and gather with light attacks; off stops. */
	UFUNCTION(Exec) void WRGather(const FString& What);
	/** Art check: frame the nearest creature of this kind ("me" = your own body) from Yaw degrees off its nose and follow it ("off" = back to the pawn). */
	UFUNCTION(Exec) void WRArtCam(FName Creature, float Yaw = 60.f);
	/** Animation captures (Tools\animshots.ps1): move Angle degrees off the camera's heading (0 ahead, 90 right, 180
	 *  back) at Scale x full input for Seconds, turning the camera TurnRate degrees a second (Scale 0: turn on the spot). */
	UFUNCTION(Exec) void WRAnimDrive(float Angle, float Seconds, float Scale = 1.f, float TurnRate = 0.f);
	/** Hold an attack input (light, heavy, block, dodge) for Seconds, as the bot does. */
	UFUNCTION(Exec) void WRPress(FName Input, float Seconds = 0.05f);
	/** Hold the art camera where it is (it keeps watching its subject but stops swinging round with its facing); 2: hold
	 *  its aim too, the view frozen (two shots of one view: a portrait's plate). */
	UFUNCTION(Exec) void WRArtCamFix(int32 bFix);
	/** The art camera's subject draws into custom depth, so "HighResShot 1600x900 0 0 0 0 1" saves it cut out (the
	 *  picture's alpha: creatureportraits.ps1 -Icons frames each portrait by it and lays it on a backdrop). */
	UFUNCTION(Exec) void WRArtMask(int32 bOn);
	/** Art checks: the art camera's subject (and what it carries) drawn or not, its shadow kept: a "plate" shot of the
	 *  scene as it is round the subject. The mask takes a subject's parts under the floor too (custom depth isn't hidden
	 *  by the scene): where the masked shot matches the plate, the floor shows there, not the creature (Sylvaroth's roots,
	 *  Rodcrest's tail and the Lanterntoad's sac came out as checker floor in their shapes). */
	UFUNCTION(Exec) void WRArtGhost(int32 bOn);
	/** Art checks: the art camera's subject (and what it carries) held still, its own time all but stopped (pose, look
	 *  parts, its lights), the rest of the world going on: a portrait's two shots of one moment. */
	UFUNCTION(Exec) void WRArtHold(int32 bOn);
	/** Art checks: set a tuning number on this machine only, e.g. WRTuneSet artCam.sizes 4 (frame one big subject wider). */
	UFUNCTION(Exec) void WRTuneSet(const FString& Path, float Value);
	/** Take Count screenshots (1280x720) Every seconds apart, named <Prefix>00, <Prefix>01, ... (animation captures). */
	UFUNCTION(Exec) void WRShotSeq(const FString& Prefix, int32 Count, float Every);
	/** Video captures (Tools\creaturevideo.ps1): a screenshot of every rendered frame for Frames frames, Width x Height,
	 *  named <Prefix>0000, <Prefix>0001, ... (in Saved\Screenshots, or a path with forward slashes and no spaces), the
	 *  HUD off meanwhile; each frame's world time goes to the log (RECORD ...) and to <Prefix>timing.csv. Doesn't hold
	 *  up the bot's commands. Run the game with -UseFixedTimeStep -FPS=30 for every frame to be 1/30 s. Keep: which frames
	 *  are saved, as windows "first-last/step,..." (e.g. "0-89/30,120-167/2": every 30th of the first 90, every 2nd of
	 *  120-167, none of the rest); empty saves every frame. Saved frames keep their own numbers, and every frame's time
	 *  is still logged (with a "saved" column), so a frame number is always its time. */
	UFUNCTION(Exec) void WRRecord(const FString& Prefix, int32 Frames, int32 Width = 1280, int32 Height = 720, const FString& Keep = TEXT(""));
	/** Hide your own body (and what it holds) from view, e.g. out of a capture. */
	UFUNCTION(Exec) void WRHideMe(int32 bHide);
	/** Testing aid, the nearest creature of an id: walk / run toward world Yaw at Scale x its speed (0.4 its wander walk,
	 *  1 its run) for Seconds, then stand / stand still turning to face world Yaw / bite as it would at you (wind-up,
	 *  glow, call, clip) / flinch as if hit (no damage) / back under its own brain. Its brain is off from the first of
	 *  these until WRCreatureFree. (WRCreatureHP <id> 0 kills it.) */
	UFUNCTION(Exec) void WRCreatureDrive(FName Creature, float Yaw, float Seconds, float Scale = 0.4f);
	UFUNCTION(Exec) void WRCreatureFace(FName Creature, float Yaw);
	UFUNCTION(Exec) void WRCreatureAttack(FName Creature);
	UFUNCTION(Exec) void WRCreatureFlinch(FName Creature);
	UFUNCTION(Exec) void WRCreatureFree(FName Creature);
	/** Teleport next to the altar of a path (testing). */
	UFUNCTION(Exec) void WRGoToAltar(FName Path);

	// --- Developer commands (console, or -ExecCmds) ---
	UFUNCTION(Exec) void WRSetMain(FName Path);
	UFUNCTION(Exec) void WRSetSub(FName Path);
	UFUNCTION(Exec) void WRGivePoints(FName Path, int32 Points);
	UFUNCTION(Exec) void WRAutoSpend(FName Path, int32 Points);
	UFUNCTION(Exec) void WRBuy(FName Path, FName Node);
	UFUNCTION(Exec) void WRWeapon(FName Metal, FName Quality, int32 Upgrade);
	UFUNCTION(Exec) void WRSpawn(FName Creature, int32 Count);
	/** Server log: hunger, thirst and the clock, for tests that measure how fast they go. */
	UFUNCTION(Exec) void WRVitals();
	/** Server log: every roaming pack in view, and how close its creatures keep to it. */
	UFUNCTION(Exec) void WRPacks();
	/** For pictures: stand this far from the middle of the creatures of a kind in view, at this bearing (degrees); Distance 0: aim at them. */
	UFUNCTION(Exec) void WRFaceHerd(FName Creature, float Distance, float Bearing);
	/** Of the nearest roaming pack in view (a kind, or "any"): kill this many, leave the rest at this share of their health. */
	UFUNCTION(Exec) void WRHurtPack(FName Creature, int32 Kills, float Share);
	UFUNCTION(Exec) void WRStatus(FName Status);
	UFUNCTION(Exec) void WRHeal();
	UFUNCTION(Exec) void WRKillMe();
	UFUNCTION(Exec) void WRStarve();

private:
	UFUNCTION(Server, Reliable) void ServerCommand(const FString& Command);
	void RunServerCommand(const FString& Command);
	/** Handles gameplay commands (crafting, inventory, interaction); false if Cmd isn't one. */
	bool RunGameplayCommand(const TArray<FString>& Args, FString& OutResult);

	void ToggleInventory();
	void ToggleSkills();
	void ToggleClan();
	void ToggleQuests();
	void ToggleArtifacts();
	void ToggleDeeds();
	void TogglePaths();
public:
	void ToggleMap();
	void OpenChat();
	bool IsMapShown() const { return bShowMap; }

	/**
	 * Chat (cooks/cookpass-multiplayer.md 3.3): a line, its channel from its start: none or /g everyone, /l nearby
	 * (chat.localRangeCm), /c your clan, /w <name> a whisper, /r a reply to the last whisper. The server sends it on with
	 * its channel (WRChat::EChannel), at most chat.perSecond a second (chat.burst at once).
	 */
	UFUNCTION(Server, Reliable) void ServerChat(const FString& Message);
	UFUNCTION(Client, Reliable) void ClientChat(const FString& From, const FString& Message, uint8 Channel);
	/** A server effect near this player (WRFx::Broadcast / BroadcastOn: only the players within net.fxHearM get it). */
	UFUNCTION(Client, Reliable) void ClientFxAt(FName Effect, FVector_NetQuantize Location, FRotator Rotation, float Scale, float Seconds, FName Sound);
	UFUNCTION(Client, Reliable) void ClientFxOn(FName Effect, AActor* Target, FName Socket, float Scale, float Seconds, FName Sound);
	struct FChatLine { FString Text; double Time; uint8 Channel = 0; };
	const TArray<FChatLine>& GetChat() const { return Chat; }
	/** The colour a channel's lines are drawn in (sRGB from tuning chat.colors). */
	static FLinearColor ChatColor(uint8 Channel);
private:
	void MenuUp();
	void MenuDown();
	void MenuConfirm();
	/** Enter: the old text menu's confirm, unless a stone-and-leather screen (with its own buttons) is open. */
	void MenuConfirmKey();
	void MenuClose();
	void CycleInfuse();

	/** (Re)bind every key from FWRKeyBindings (called again when a binding changes). */
	void BindKeys();
	void InteractPressed();
	void InteractReleased();
	void OpenJournal(EWRMenu Tab);
	/** Esc: close what's open (a wheel, a menu, the build ghost); with nothing open, the game menu (settings). */
	void EscapePressed();
	void ToggleSnap() { SnapMode = SnapMode == 1 ? 2 : SnapMode == 2 ? 0 : 1; }
	TSharedPtr<class FWRPlayerUI> UI;
	FDelegateHandle KeysChangedHandle;
	int32 SnapMode = 1;

	EWRMenu Menu = EWRMenu::None;
	bool bShowMap = false;
	TArray<FChatLine> Chat;
	/** Server: the chat allowance (tokens, refilled chat.perSecond up to chat.burst) and who last whispered to this player. */
	float ChatTokens = -1.f;
	float CommandTokens = -1.f;              // server: how many more commands may come at once (net.commands)
	double CommandTokensAt = 0.0, PinsAt = -10.0;
	TArray<double> WrongCodes;               // server: when their last wrong door codes were
	virtual void ServerExecRPC_Implementation(const FString& Msg) override;   // the engine runs any client's console line on the server
	double ChatTokensAt = 0.0;
	FString LastWhisperFrom;
	int32 MenuIndex = 0;
	FName MenuElement;
	TWeakObjectPtr<AWRStation> MenuStation;
	TWeakObjectPtr<AWRBuildPiece> MenuPiece;
	TWeakObjectPtr<class AWRCreature> MenuCreature;

	void ToggleBuildMenu();
	void StartPlacing(FName Piece);
	void UpdatePlacement();
	TArray<FWRMenuEntry> BuildPieceMenu() const;
	bool RunBuildCommand(const TArray<FString>& Args, FString& OutResult);

	FName PlacingPiece;
	TWeakObjectPtr<AWRBuildPiece> Ghost;
	float PlaceYaw = 0.f;
	/** How far you've turned the piece from the way you're looking: it follows you, this on top. */
	float PlaceTurn = 0.f;
	/** Degrees a turn is right now (a grid's square steps); 0 = free. Worked out by UpdatePlacement. */
	float PlaceStep = 0.f;
	bool bPlaceSpin = false;
	double PlaceSpinAt = 0.0;
	/** The pad's held turn (-1, 0, +1) and when it next steps. */
	int32 PadSpinDir = 0;
	double PadSpinAt = 0.0;
	FName BuildTab;
	FVector PlaceLoc = FVector::ZeroVector;
	/** A beam's or brace's slope (degrees; a post stands at 90): the place command carries it (build-building). */
	float PlacePitch = 0.f;
	/** Build mode's stability colours on the structure around you (WRBuildIntegrity; client): on while the build bar is
	 *  open, refreshed a few times a second, cleared when it closes. */
	void UpdateBuildTint(float DeltaTime);
	float BuildTintClock = 0.f;
	bool bBuildTinting = false;
	bool bPlaceValid = false;
	FString PlaceWhy;
	/** The little marks on a foundation showing where a piece will snap (this machine only). */
	void ShowSnapDots(const AWRBuildPiece* On, float Step);
	TWeakObjectPtr<AActor> SnapDots;
	TWeakObjectPtr<const AActor> SnapDotsOn;
	float SnapDotsStep = 0.f;

	void ToggleLockOn();
	void LockOnPressed();
	void UpdateLockOn(float DeltaTime);
	AWRCharacterBase* FindTarget(float MaxDistance, float MaxAngleDegrees) const;
	/** What the lock-on key locks on to: visible, in the open, nearest the crosshair. */
	AWRCharacterBase* FindLockTarget() const;
	/** Is there a clear line to it, from the camera or the survivor (walls, rock and the ground block it)? */
	bool CanSeeTarget(const AWRCharacterBase* Target) const;
	/** Change the lock-on target, telling the server (spells aim with it). */
	void SetLockTarget(AWRCharacterBase* Target);
	UFUNCTION(Server, Reliable) void ServerSetLock(AWRCharacterBase* Target);

	void TickBot(float DeltaTime);
	void UpdateArtCam(float DeltaTime);
	void BotPress(int32 Input, float HoldSeconds);

	TWeakObjectPtr<AWRCharacterBase> LockTarget;
	/** The server's copy of it. */
	TWeakObjectPtr<AWRCharacterBase> ServerLock;
	/** Seconds since the lock-on target last changed (the camera eases into the turn). */
	float LockAge = 0.f;
	int32 LockPoint = INDEX_NONE;
	double NextMouseFlick = 0.0;
	double FlickWindowStart = 0.0;
	float FlickAccum = 0.f;
	/** Seconds the lock-on target has been out of sight: too long and the lock lets go. */
	float LockUnseen = 0.f;
	FString Notice;
	double NoticeTime = -100.0;
	/** Every chat line a bot has heard (its "waitchat <text>" waits for one). */
	TArray<FString> BotHeard;
	uint8 RaidTrackStage = 0, RaidTrackLeft = 0, RaidTrackTotal = 0;
	float RaidTrackSeconds = 0.f;
	FString RaidTrackWay;
	double RaidTrackAt = -100.0;

	bool bBot = false;
	bool bBotPvP = false;
	/** -wrbothunt: ignore training dummies, go after creature packs. */
	bool bBotHunt = false;
	bool bBotSetupDone = false;
	/** Which world of this run the bot is in (1 = the first): "@2:" commands are for that one only. */
	int32 BotWorld = 0;
	/** -wrbotgather: harvest resource nodes instead of fighting. */
	bool bBotGather = false;
	/** What the gathering bot goes for (WRGather): node, tree, rock, shrub or any. */
	FString BotGatherGroup = TEXT("node");
	TArray<FString> BotCmdQueue;
	float BotCmdResume = 0.f;
	bool bBotPaused = false;
	TWeakObjectPtr<AActor> ArtCamTarget;
	UPROPERTY() TObjectPtr<class ACameraActor> ArtCam;
	float ArtCamYaw = 60.f;
	float ArtCamAngle = 0.f;  // the world yaw it looks from, eased toward the subject's facing + ArtCamYaw
	bool bWalking = false;
	FVector2D WalkTarget = FVector2D::ZeroVector;
	float WalkStart = 0.f;
	float WalkLastProgress = 0.f;
	float WalkBestDist = 0.f;
	float WalkRadius = 400.f;
	float WaitWalkUntil = -1.f;   // a "waitwalk N" bot command's deadline (-1: none running)
	FVector WalkLastHere = FVector::ZeroVector;   // where the last walk tick was (a jump from there: moved by the server)
	float WalkNextLog = 0.f;
	float WalkDetourUntil = -1.f;   // stepping round something small till then (WRWalkTo)
	float WalkDetourYaw = 0.f;      // which way off the line (degrees)
	int32 WalkDetours = 0;          // tries since the last progress (each the other side, wider)
	float BotClock = 0.f;
	float BotNextAttack = 0.f;
	float BotNextDodge = 3.f;
	float BotNextSpell = 2.f;
	float BotNextBlock = 4.f;
	float BotBlockAt = 0.f;
	float BotNextPotion = 0.f;
	float BotNextReport = 5.f;
	int32 BotSpellSlot = 0;
	TArray<TPair<int32, float>> BotHeld;
	float DriveAngle = 0.f, DriveUntil = 0.f, DriveScale = 1.f, DriveTurn = 0.f;  // WRAnimDrive
	bool bArtCamFixed = false;
	bool bArtCamFrozen = false;   // WRArtCamFix 2: its aim held too
	bool bArtMask = false;
	FString ShotSeqPrefix;  // WRShotSeq
	int32 ShotSeqTaken = 0, ShotSeqCount = 0;
	float ShotSeqEvery = 0.125f, ShotSeqNext = 0.f;
	void TickRecord();      // WRRecord
	FString RecordPrefix;
	int32 RecordFrame = 0, RecordFrames = 0, RecordSaved = 0;
	TArray<FIntVector> RecordKeep;  // (first, last, step) windows of frames to save; none = all
	FIntPoint RecordSize = FIntPoint(1280, 720);
	double RecordLastTime = 0.0, RecordWorldStart = 0.0, RecordRealStart = 0.0;
	TArray<FString> RecordTimes;
	bool bRecordHUDWas = true;
};
