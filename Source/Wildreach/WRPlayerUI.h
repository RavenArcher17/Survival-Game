#pragma once

#include "CoreMinimal.h"
#include "Widgets/SWidget.h"
#include "WRUIWidgets.h"
#include "WRCombatTypes.h"

class AWRPlayerController;
class SWidget;

/**
 * The stone-and-leather UI for one local player: the HUD overlay, the screen that matches the controller's menu
 * state (journal tabs, storage, Hearth, claim, taming, build bar, settings), the item hotbar and the ability wheels.
 * Screens and journal tabs live in their own files and register a factory by name (WR_REGISTER_SCREEN /
 * WR_REGISTER_JOURNAL_TAB), so new screens don't touch this one. Gameplay still goes through the controller's
 * server commands; the UI only reads replicated state and sends those commands.
 */

using FWRScreenFactory = TFunction<TSharedRef<SWidget>(AWRPlayerController*)>;

struct WILDREACH_API FWRScreens
{
	static void Register(FName Name, FWRScreenFactory Factory);
	static void RegisterTab(FName Tab, FWRScreenFactory Factory);
	static const FWRScreenFactory* Find(FName Name);
	static const FWRScreenFactory* FindTab(FName Tab);
};

struct FWRScreenAutoRegister
{
	FWRScreenAutoRegister(FName Name, FWRScreenFactory Factory, bool bTab) { bTab ? FWRScreens::RegisterTab(Name, MoveTemp(Factory)) : FWRScreens::Register(Name, MoveTemp(Factory)); }
};
#define WR_REGISTER_SCREEN(Name, Factory) static FWRScreenAutoRegister UE_JOIN(GWRScreen_, __COUNTER__)(FName(TEXT(Name)), Factory, false)
#define WR_REGISTER_JOURNAL_TAB(Name, Factory) static FWRScreenAutoRegister UE_JOIN(GWRTab_, __COUNTER__)(FName(TEXT(Name)), Factory, true)

/** A castable path ability as the wheel and the HUD show it. */
struct FWRCastable
{
	FName NodeId;          // the path node ("fire_bolt")
	FText Name;
	FName Path;            // fire / frost
	int32 InputIndex = -1; // quick slot 0-7 (the ability's GAS input id is Slot1 + this)
	float Cooldown = 0.f;  // seconds left
	float Cost = 0.f;      // Heat / Chill
	bool bLearned = true;
	/** Why it can't be used right now (a Wildbrand that doesn't fit the held weapon: "needs a spear"); empty: it can. */
	FString Blocked;
};

class WILDREACH_API FWRPlayerUI
{
public:
	explicit FWRPlayerUI(AWRPlayerController* InPC);
	~FWRPlayerUI();

	void Tick(float DeltaTime);
	/** The screen shown right now (NAME_None: just the HUD). */
	FName GetScreen() const { return ScreenName; }
	bool IsScreenOpen() const { return ScreenWidget.IsValid(); }
	AWRPlayerController* GetPC() const { return PC.Get(); }

	// --- Item hotbar (1-8): each key holds an item id; pressing it equips or uses that item from the bag.
	FName GetHotbarItem(int32 Index) const { return Hotbar.IsValidIndex(Index) ? Hotbar[Index] : NAME_None; }
	int32 GetHotbarSelected() const { return HotbarSelected; }
	void SetHotbarItem(int32 Index, FName ItemId);
	/** The pad's way (and riding): what's on this slot is equipped or used at once. */
	void UseHotbar(int32 Index);
	/** The keyboard's and the mouse wheel's way (Raven 12-27, Minecraft's hotbar): this slot is the one in your hand. A
	 *  weapon, a tool or a bow comes out, an empty slot is bare hands, and food, drink, potions and the rest are only held:
	 *  the attack has them (AWRCharacter::UseHeld). A torch's key lights it or puts it out, armour's puts it on. */
	void SelectHotbar(int32 Index, bool bWheel = false);
	void CycleHotbar(int32 Dir);
	FWRSlotView HotbarView(int32 Index) const;

	// --- Ability wheels: two wheels of 8, each with a picked ability that a tap of its key casts.
	TArray<FWRCastable> GetCastables() const;
	FName GetWheelAbility(int32 Wheel, int32 Pos) const;
	void SetWheelAbility(int32 Wheel, int32 Pos, FName NodeId);
	int32 GetWheelPicked(int32 Wheel) const { return WheelPicked[FMath::Clamp(Wheel, 0, 1)]; }
	void SetWheelPicked(int32 Wheel, int32 Pos);
	/** Wheel key pressed / released (a tap casts the picked ability, a hold opens the wheel). */
	void WheelKey(int32 Wheel, bool bDown);
	int32 GetOpenWheel() const { return OpenWheel; }
	int32 GetWheelHover() const { return WheelHover; }
	void CastAbility(FName NodeId);
	const FWRCastable* FindCastable(FName NodeId, const TArray<FWRCastable>& In) const;

	// --- Tame order wheel (hold E on your tame).
	/** Interact key on your own tame: a hold opens the order wheel (release on an order), a tap interacts as usual.
	 *  bWhistle: nothing in front to use but tames in earshot, so the hold opens the whistle's wheel instead. */
	void TameKey(bool bDown, bool bWhistle = false);
	/** The Whistle key (H): a tap calls every tame of yours in earshot to you, a hold opens the whistle's wheel. */
	void WhistleKey(bool bDown);
	bool IsTameWheelOpen() const { return bTameWheel; }
	/** The open order wheel is the whistle's (orders every tame in earshot), not one tame's. */
	bool IsWhistleWheel() const { return bTameWheel && bWhistle; }
	/** The wheel was opened by a tap and waits for a click. */
	bool IsTameWheelSticky() const { return bTameSticky; }
	int32 GetTameHover() const { return TameHover; }
	/** Give the order at a wheel position (a click on the wheel, or the hold released) and close it. */
	void PickTameOrder(int32 Pos);
	static const TArray<TPair<FName, FText>>& TameOrders();
	/** The whistle's wedges: the same places as one tame's, without Ride and Release (one-tame acts). */
	static const TArray<TPair<FName, FText>>& WhistleOrders();

	// --- Your own code-lock door: hold E for its keypad (set or remove the code), tap to open or shut it.
	void DoorKey(bool bDown, class AWRBuildPiece* Door);
	/** Interact at your own siege engine (Aaron 11-16, r-packup): a tap takes a post or steps off, a hold packs it up
	 *  (siege.packTapSeconds, then siege.packHoldSeconds with the prompt's bar filling). */
	void SiegeKey(bool bDown, class AWRSiegeEngine* Engine);
	/** The pack-up hold's progress 0..1 (the prompt's bar), or -1 when there's none. */
	float SiegePackFraction() const;

	/** Short-lived "+3 Wood" lines (from the server's notices); more of the same item stacks onto its line. */
	struct FPickup
	{
		FString Text;
		double Time = 0.0;      // last added to (WRUIMotion::Now)
		FString Item;           // "Wood" (empty: a line that doesn't stack)
		int32 Count = 0;
		FString Tail;           // "  (Stone hatchet)"
		double Bumped = -100.0; // when it last stacked (a little pulse)
	};
	const TArray<FPickup>& GetPickups() const { return Pickups; }
	/** When the newest line came in (the stack eases up to make room). */
	double GetPickupAddedAt() const { return PickupAddedAt; }
	void NoteNotice(const FString& Text);
	/** The centre notice showing now and its fade (0..1); empty when none. Notices queue, so none is lost. */
	const FString& GetCentreNotice(float& OutAlpha) const;
	/** The moments between play: death and loading covers, banners, hints (WRUIFlow). */
	class FWRFlow* GetFlow() const { return Flow.Get(); }

	/** Testing / screenshots: hold a wheel open (0, 1 = ability wheels, 2 = tame orders) with a wedge lit; -1 closes. */
	void DebugWheel(int32 Which, int32 Hover);

	/** Something else set the input mode (the chat box or the main menu closing sets game-only): put back what the
	 *  open screen needs, or a menu left open has no cursor and the camera swings with the mouse. */
	void ReapplyInputMode();

	/** The controls page (F1; it replaced the old H overlay). */
	void ToggleHelp();

	// --- Controller (WRPadInput).
	/** The cursor is up for a screen, a wheel or the death screen. */
	bool WantsCursor() const { return bScreenWantsCursor; }
	/** A screen (or the death screen's choices), not just a wheel, wants the cursor. */
	bool WantsScreenCursor() const { return bScreenCursor; }
	bool IsWheelOpen() const { return OpenWheel >= 0 || bTameWheel || bItemWheel; }
	/**
	 * The pad's item wheel (cookpass-ui 3.7, ui-controls 2.13): D-pad right held past ui.itemWheel.holdSeconds opens the
	 * eight hotbar items on the wheel; releasing over one takes it in hand (UseHotbar), in the middle cancels. A tap is
	 * still the next ability (the next ammo while aiming).
	 */
	void ItemWheelKey(bool bDown);

	/**
	 * The tracked recipe (cookpass-ui 3.8): one recipe pinned from the crafting details; the HUD lists its ingredients
	 * against your bag until one is made (its output's count in the bag goes up) or it's untracked. This PC's own
	 * ([Wildreach.UI] Tracked).
	 */
	void SetTrackedRecipe(FName RecipeId);
	FName GetTrackedRecipe() const { return TrackedRecipe; }
	/** Each frame (FWRPlayerUI::Tick): clears the tracking once the output arrived in the bag. */
	void TickTracked();

	/**
	 * The set-complete moment (cookpass-ui, LATER-COOKS build-crafting): the frame a worn set reaches its last bonus
	 * (gear.json sets: the 4-piece), a chime (sounds.json gear.setComplete), a line naming the set and its bonus, and
	 * the doll's pieces of that set flashing brass for ui.setComplete.glowSeconds. Client-side, from the replicated
	 * equipment.
	 */
	void TickSetComplete();
	/** The set that just completed and since when (the inventory's doll glows its pieces). */
	FName GetSetCompleteId(double& OutSince) const { OutSince = SetCompleteAt; return SetCompleteId; }
	bool IsItemWheelOpen() const { return bItemWheel; }
	int32 GetItemHover() const { return ItemHover; }
	/** Menu on the pad: the journal at the page last used. */
	void PadOpenMenus();
	/** LB / RB in a menu: the previous / next of Inventory, Crafting, Build, Paths, Skills, Map, Clan, Settings. */
	void PadTab(int32 Dir);
	/** D-pad left / right: the previous / next ability on the two wheels (the quick slot); D-pad up casts it. */
	void PadQuickStep(int32 Dir);
	void PadQuickFire();
	/** Cast with the key still down (it charges what can charge); ReleaseQuickSlot lets it go. */
	void CastAbilityHeld(FName NodeId);
	void ReleaseQuickSlot();
	bool bQuickHeld = false;
	EWRAbilityInput HeldQuickInput = EWRAbilityInput::None;
	/** D-pad down: the next item on the belt (the hotbar); Y uses it (a drink, food, a potion; a weapon or tool goes in hand). */
	void PadBeltStep(int32 Dir);
	void PadBeltUse();
	int32 GetPadBelt() const { return PadBelt; }

private:
	void SyncScreen();
	void ShowScreen(FName Name);
	void CloseScreen();
	void UpdateInputMode();
	void LoadHotbar();
	void SaveHotbar() const;
	void AutoFillHotbar();
	void UpdateWheelHover(int32& OutHover, int32 Count) const;
	void CentreMouse();

	TWeakObjectPtr<AWRPlayerController> PC;
	TSharedPtr<SWidget> HudWidget;
	TSharedPtr<SWidget> ScreenWidget;
	/** The screen's motion wrapper (what the viewport holds), and closed screens still fading out. */
	TSharedPtr<class SWRAppear> ScreenHost;
	TArray<TSharedPtr<class SWRAppear>> LeavingScreens;
	TSharedPtr<SWidget> WheelWidget;
	TSharedPtr<class FWRFlow> Flow;
	FName ScreenName;
	bool bScreenWantsCursor = false;
	bool bScreenCursor = false;
	/** Held-input isolation: the modes last seen (a screen / page up, a wheel, build placing, the pawn). */
	void UpdateIsolation();
	bool bWasBusy = false, bWasWheel = false, bWasPlacing = false;
	TWeakObjectPtr<APawn> LastPawn;
	uint8 PadLastTab = 0;   // an EWRMenu (0: Inventory)
	int32 PadBelt = 0;
	bool bScreenStopsMove = false;
	double NextAbilityKeyCheck = 0.0;

	TArray<FName> Hotbar;
	int32 HotbarSelected = 0;
	/** The slot chosen, waiting to come into the hand: a turn of the wheel passes over slots without drawing each. */
	bool bHotbarPending = false;
	bool bHotbarAgain = false;       // its own key pressed on it again
	bool bHotbarQuiet = false;       // the wheel's: no notice for an item you've none of
	double HotbarPendingAt = 0.0;
	double HotbarSentAt = -10.0;     // our own change to the hands was sent then (what follows isn't someone else's)
	FName HotbarWeapon;              // the weapon hand and the bow as last seen, for changes made elsewhere
	bool bHotbarRanged = false;
	TWeakObjectPtr<APawn> HotbarPawn;
	void ApplyHotbar();
	void TickHotbar();
	bool bHotbarLoaded = false;
	/** Items you took off the bar: they don't come back on their own. */
	TSet<FName> RemovedFromBar;

	FName Wheels[2][8];
	int32 WheelPicked[2] = { 0, 0 };
	bool bWheelsLoaded = false;
	int32 OpenWheel = -1;
	TMap<FName, int32> LastSetPieces;   // worn pieces of each set, last frame
	bool bSetsSeeded = false;           // the first read only learns what's worn (joining in full armour is no moment)
	FName SetCompleteId;
	double SetCompleteAt = -100.0;
	FName TrackedRecipe;
	int32 TrackedOutBaseline = -1;   // the output's count in the bag when tracking began (-1: not read yet)
	bool bTrackedLoaded = false;
	bool bItemKeyDown = false;
	double ItemDownAt = 0.0;
	bool bItemWheel = false;
	int32 ItemHover = -1;
	int32 WheelHover = -1;
	int32 WheelDownKey = -1;
	double WheelDownAt = 0.0;
	bool bTameWheel = false;
	bool bTameSticky = false;
	bool bTameKeyDown = false;
	bool bTameKeyWhistle = false;   // the held Interact key opens the whistle's wheel
	double TameDownAt = 0.0;
	bool bWhistle = false;          // the open wheel is the whistle's
	bool bWhistleKeyDown = false;
	double WhistleDownAt = 0.0;
	int32 TameHover = -1;
	bool bDoorKeyDown = false;
	double DoorDownAt = 0.0;
	TWeakObjectPtr<class AWRBuildPiece> DoorKeyPiece;
	bool bSiegeKeyDown = false;
	bool bSiegePacking = false;
	double SiegeDownAt = 0.0;
	FVector SiegeFrom = FVector::ZeroVector;
	TWeakObjectPtr<class AWRSiegeEngine> SiegeKeyEngine;
	void TickSiegeKey(double Now);

	TArray<FPickup> Pickups;
	double PickupAddedAt = -100.0;
	void UpdateNotices();
	TArray<FString> NoticeQueue;
	FString CurNotice;
	double CurNoticeAt = -100.0;
	double CurNoticeEnd = -100.0;
	bool bDebugWheel = false;
	void LoadWheels();
	void SaveWheels() const;
	/** Put the main path's starter spell on wheel 1 (once) so a tap of the wheel key casts it. */
	void PlaceStarterSpell();
};
