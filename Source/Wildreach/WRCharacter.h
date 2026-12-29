#pragma once

#include "CoreMinimal.h"
#include "WRCharacterBase.h"
#include "WRCombatTypes.h"
#include "WRCraftWork.h"
#include "WRCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UGroomComponent;
class ULODSyncComponent;

/** Acceleration for other machines' copies of a survivor (Lyra's pattern): motion matching sees a start or a stop the
 *  moment the stick moves, not a round trip later when the velocity shows it. 3 bytes, plus the gait / stance bits. */
USTRUCT()
struct FWRReplicatedAccel
{
	GENERATED_BODY()
	UPROPERTY() uint8 Angle = 0;      // direction on the ground, 0..255 = 0..360 degrees
	UPROPERTY() uint8 Magnitude = 0;  // 0..255 = 0..the movement's max acceleration
	UPROPERTY() int8 Z = 0;           // -127..127 = -max..max
	UPROPERTY() uint8 Bits = 0;       // gait (2 bits), stance (3 bits), locked on (1 bit)
};
/** How a survivor looks on every machine (cook hero-look-2 3.9): the face and build picked in the menu (?Look=), and the
 *  look of the armour worn (player_art.json "armorLooks"), its element (the trim palette) and tier-6 inlay. Server set. */
USTRUCT()
struct FWRHeroLook
{
	GENERATED_BODY()
	UPROPERTY() uint8 Face = 0;           // index into player_art.json hero.<sex>.faces
	UPROPERTY() uint8 Build = 1;          // 0 lean, 1 athletic, 2 strong (hero.<sex>.builds)
	/** Per visual slot (head, chest, hands, legs: cooks/build-crafting.md 2.4): the look of the piece worn there (None =
	 *  the tier-0 Survivor Wraps' piece), its element (TrimColor palette; None = the look's own trim). */
	UPROPERTY() FName Looks[4];
	UPROPERTY() FName Elements[4];
	UPROPERTY() uint8 AscendantMask = 0;  // tier 6 pieces by slot bit: starsteel inlay; an Ascendant helm wears the halo-crest
	UPROPERTY() bool bHideHelmet = false; // the hide-helmet option (the Head slot shows the face; tier 0 always does)
	bool SameBody(const FWRHeroLook& O) const { return Face == O.Face && Build == O.Build; }
	bool operator==(const FWRHeroLook& O) const
	{
		for (int32 i = 0; i < 4; ++i)
		{
			if (Looks[i] != O.Looks[i] || Elements[i] != O.Elements[i]) return false;
		}
		return SameBody(O) && AscendantMask == O.AscendantMask && bHideHelmet == O.bHideHelmet;
	}
};

/** The path marks every machine draws (server computes from the PlayerState's path progress, which only the owner gets):
 *  main and sub path and their strengths 0..255 (hero.md 2.6: smoothstep(0.08, 1, points / max)). */
USTRUCT()
struct FWRPathMarks
{
	GENERATED_BODY()
	UPROPERTY() FName Main;
	UPROPERTY() FName Sub;
	UPROPERTY() uint8 MainS = 0;
	UPROPERTY() uint8 SubS = 0;
	bool operator==(const FWRPathMarks& O) const { return Main == O.Main && Sub == O.Sub && MainS == O.MainS && SubS == O.SubS; }
};

class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/**
 * Player survivor. One pawn, two views (first/third person, V). Input is built in code
 * (no input assets) and routed to GAS by ability input id.
 */
UCLASS()
class WILDREACH_API AWRCharacter : public AWRCharacterBase
{
	GENERATED_BODY()

public:
	/** The glider every machine draws on the back (WRSkyAir): 0 none, 1 crude, 2 levistone, 3 the wind's (Path Glide or
	 *  Skysilk). The server sets it from the bag and the path; spread or folded follows the replicated movement mode. */
	UPROPERTY(Replicated) uint8 GliderKind = 0;
	/** A held rite under way (the bone altar's binding, WRNecro): when it ends (the server's world time) and how long it
	 *  runs; 0: none. The HUD's hold bar fills from them. */
	UPROPERTY(Replicated) float ChannelEndsAt = 0.f;
	UPROPERTY(Replicated) float ChannelSeconds = 0.f;
	/** 0..1 through the rite, -1 with none. */
	float ChannelFraction() const;
	/** This machine: the storm picked this body (cooks/biome-lightning.md 2.5): the hair lifts on the path marks' lift
	 *  channel and flickers for Seconds, whatever path it's on (WRStormWorld's pre-tell). */
	void StrikePreTell(float Seconds);
	double StrikeTellUntil = 0.0;
	AWRCharacter(const FObjectInitializer& ObjectInitializer);

	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintPure, Category="Camera") bool IsFirstPerson() const { return bFirstPerson; }
	UFUNCTION(BlueprintCallable, Category="Camera") void SetFirstPerson(bool bNewFirstPerson);

	virtual void Tick(float DeltaSeconds) override;
	/** Put somewhere else (a respawn, /tp, a rescue): the ground there is made solid first, or the body fell through it. */
	virtual bool TeleportTo(const FVector& Dest, const FRotator& Rot, bool bIsATest = false, bool bNoCheck = false) override;
	/** Someone who only stands, walks and talks (the city's people): none of a survivor's steps (paths, needs, tools, bow,
	 *  crafting) run for them, only the body's. */
	virtual bool IsPlainFolk() const { return false; }
	float FolkClock = 0.f;
	/** Standing on slick ice without ice resistance (set on the server and the owning client). */
	bool IsOnIce() const { return bOnIce; }

	/** Press/release an ability input (used by real input and by the test bot). */
	void PressAbilityInput(EWRAbilityInput Input);
	void ReleaseAbilityInput(EWRAbilityInput Input);
	/** The test bot's press / release (WRPress): held as a key is, so what reads a held button (a guard held through a
	 *  stagger comes back up) sees it; without the menu gate or the guard-toggle setting. */
	void BotInput(EWRAbilityInput Input, bool bDown);
	/** Let go of every held gameplay input (block, a charging heavy, sprint, jump): a menu, wheel, build placing, a mount
	 *  or the death screen took the buttons (WRInput::Transition). The input buffer empties too. */
	void DropHeldInputs();

	/** This machine: what a Light would crit right now, if the prompt for its kind hasn't done its job yet (the HUD's one
	 *  prompt: shown once per species, COMBAT-AND-LESSONS L6). */
	const AWRCharacterBase* CritPromptTarget() const;
	/** This machine: the crit prompt for this target's species has been used: saved, never shown again. */
	void NoteCritPromptSeen(const AWRCharacterBase* Target);

	virtual bool CanJumpInternal_Implementation() const override;
	virtual void OnJumped_Implementation() override;

	/** Everyone: play a one-shot body clip from Data/player_art.json (e.g. "pickup" when looting). */
	UFUNCTION(NetMulticast, Unreliable) void MulticastBodyOneShot(FName Key);
	/** Everyone: eating or drinking Item for Seconds (cooks/cookpass-survival.md 3.1): the off hand brings it to the
	 *  mouth (two bites, or a long pull with the head back), the food itself in the hand (WRHeldFood.cpp). */
	UFUNCTION(NetMulticast, Unreliable) void MulticastConsume(FName Item, float Seconds, bool bDrink);
	// --- What the hotbar holds ready in the hand: food, a drink, a potion, anything you use (WRHeldFood.cpp; Raven 12-27,
	// Minecraft's way: picking it only holds it, the attack held down eats it).
	/** None: the weapon, the tool or bare hands. */
	FName GetHeldItem() const { return HeldItem; }
	/** Owner: hold this (None: back to the weapon). */
	void SetHeldItem(FName Item);
	/** Owner: the attack on what's held. Eaten or drunk for as long as it's down (let go early: nothing is lost); anything
	 *  that isn't eaten is used once a press. */
	void UseHeld(bool bDown);
	/** 0..1 how far into eating or drinking (-1: not). */
	float ConsumeFraction() const;
	/** Everyone: the hand goes out to a bush and plucks at it (ARK's way: standing, a lean and a reach), or deep, down to
	 *  something on the ground. The pose is AWRCharacter::FillConsumeInput's (Raven 12-27: the crouch clips bent the knees in). */
	void StartReach(bool bDeep);
	/** Server: E at a bush or a plant: the reach, and what comes off it at the pluck. False: nothing there to pick. */
	bool PickInFront();
	/** This machine: a bush or a plant in front of you, and you're still enough to pick it (the prompt's; looked up a few times a second). */
	bool CanPickInFront() const;
	/** Food, a drink or a potion: held down to have it. */
	static bool IsEaten(FName Item);
	/** The hand has what's held in it now (a swing, a cast or the guard brings the weapon back while it lasts). */
	bool HoldsReady() const;
	/** Fishing (WRFishing): a rod is in the weapon hand. */
	bool IsHoldingRod() const;
	/** This machine: how long the cast has been wound up (0 when it isn't), for the HUD's charge ring. */
	double GetFishChargeSeconds() const;
	/** The body picked in the menu (None = the default body); the sound pass picks the voice by it. */
	FName GetBodyStyle() const { return BodyStyle; }
	/** Server: the armour now worn (WRInventory ApplyEquipment) picks the outfit look, its trim and its inlay. */
	/** Server: the four armour slots' items and elements (head, chest, hands, legs) set what the hero wears. */
	void SetWornArmor(const FName (&ItemIds)[4], const FName (&InElements)[4]);
	/** Server: the face and build from the menu (?Look=), clamped to what player_art.json has. */
	void SetHeroAppearance(uint8 Face, uint8 Build);
	/** Server: the hide-helmet option. */
	UFUNCTION(Server, Reliable) void ServerSetHideHelmet(bool bHide);
	/** The main menu's look picker (cookpass-ui 3.5): in the menu's own standalone world only, the survivor behind the
	 *  menu wears the body, face, build and helmet being picked, so the player sees them before joining. */
	void PreviewLook(FName InBodyStyle, uint8 Face, uint8 Build, bool bHideHelmet);
	/** A host's own test bodies (WRBody m|f face build): every face and hairstyle can be looked at in one game. */
	void TestLook(FName InBodyStyle, uint8 InFace, uint8 InBuild);
	/** A path ability was used (UWRGameplayAbility commit): the path marks flare (hero.md 2.6 combat pulse). */
	void OnPathAbilityUsed(FName PathId);
	const FWRHeroLook& GetHeroLook() const { return HeroLook; }

	// Held tools (WRHeldTool.cpp).
	/** Server (from the inventory): what's in the weapon hand, None for bare hands. A tool there shows in the hand. */
	void SetMeleeItem(FName ItemId);
	/** Two-handing (combat.md 2.4.0): the owner asks, the server sets bTwoHanded (one-handed weapons only). */
	UFUNCTION(Server, Reliable) void ServerSetTwoHanded(bool bOn);
	virtual void OnRep_TwoHanded() override;
	/** Players: a press while frozen breaks free sooner. */
	UFUNCTION(Server, Unreliable) void ServerMashFrozen();
	/** Giant framing and hiding the hero from a camera pressed against it (WRCharacterCombat.cpp). */
	void TickCombatCamera(float DeltaSeconds);
	float GiantBlend = 0.f;
	bool bHiddenByCamera = false;
	FName GetMeleeItem() const { return MeleeItem; }

	// Ranged weapons (WRRanged.cpp).
	/** Server (from the inventory): the weapon in the ranged slot, None if empty. */
	void SetRangedItem(FName ItemId);
	/** Owner: swap between sword-and-shield and the ranged weapon (G). */
	void ToggleWeaponSet();
	void SetRangedMode(bool bOn);
	/** Owner: aim the ranged weapon (right mouse while it's out). */
	void SetAiming(bool bOn);
	/** Owner: fire or throw at the crosshair (left mouse while it's out). A bow: draws and lets go by itself at full draw. */
	void FireRanged();
	// The bow (Raven 12-27): hold the attack to pull it back, hold it there as long as you like, let go to shoot. How far
	// back it is when it goes is how hard and how straight; the least pull is let down again and the arrow kept.
	/** Owner: the attack goes down with a bow out: the draw begins as soon as the hands are free (the last arrow away). */
	void StartDraw(bool bLooseWhenFull = false);
	/** Owner: the attack let go. */
	void LooseDraw();
	/** Lets the string down with no shot (a menu, a stagger, a dodge, the bow put away). bForget: the button still held
	 *  doesn't start it again. Owner or server. */
	void CancelDraw(bool bForget = true);
	/** Server (an archer of a garrison): draws over Seconds; 0: loosed (bShot) or let down. */
	void SetDrawing(float Seconds, bool bShot = false);
	bool IsBowOut() const { return IsRangedOut() && RangedAnimGroup() == TEXT("bow"); }
	bool IsDrawing() const { return DrawFor > 0.f; }
	/** How far the draw has come, 0..1, by this machine's clock (1: full draw). */
	float DrawPower() const;
	/** The bow up in front of the face: aimed, drawn, or an arrow only just gone. */
	bool IsBowRaised() const;
	/** Where the crosshair looks from: the survivor's camera and control rotation. */
	void GetAimView(FVector& OutLoc, FRotator& OutRot) const;
	/** The control rotation that puts the crosshair on a world point (WRAimAt). */
	FRotator AimRotationAt(const FVector& Target) const;
	/**
	 * Where the crosshair's ray lands, out to Range past the survivor (the camera's own place behind them doesn't count, so
	 * a rock at their back can't stop it). Works on the server too: the camera's place comes from the control rotation.
	 * bPawns: creatures and players count, not just the ground and what's built. False: it met nothing that far.
	 */
	bool CrosshairPoint(float Range, bool bPawns, FVector& OutPoint) const;
	/** Owner: next / previous ammo type (mouse wheel). */
	void CycleAmmo(int32 Dir);
	bool IsRangedOut() const { return bRangedMode && !RangedItem.IsNone(); }
	/** Aiming (right mouse) or drawing a bow: faces the crosshair, walks, shows the crosshair. */
	bool IsAimingRanged() const { return (bAiming || DrawFor > 0.f) && IsRangedOut(); }
	FName GetRangedItem() const { return RangedItem; }
	FName GetSelectedAmmo() const { return SelectedAmmo; }

protected:
	virtual void BeginPlay() override;
	virtual void OnDeath(AActor* Killer) override;
	virtual void OnSwingVisual(EWRSwingKind Kind, float Duration) override;
	virtual void OnDeathVisual() override;
	virtual void OnHitVisual(EWRHitResult Result) override;

	/** Animated survivor body (Data/player_art.json); the placeholder shapes are hidden once it loads. */
	UPROPERTY(VisibleAnywhere, Category="Mesh") TObjectPtr<class USkeletalMeshComponent> Body;
	/** The MetaHuman head (its own face rig follows the body's pose), the hair grooms bound to it, the outfit pieces
	 *  (Head, Chest, Hands, Legs) following the body's bones, and one LOD for them all. */
	UPROPERTY(VisibleAnywhere, Category="Mesh") TObjectPtr<class USkeletalMeshComponent> Face;
	UPROPERTY(VisibleAnywhere, Category="Mesh") TArray<TObjectPtr<UGroomComponent>> Grooms;
	UPROPERTY(VisibleAnywhere, Category="Mesh") TArray<TObjectPtr<class USkeletalMeshComponent>> Outfit;
	UPROPERTY(VisibleAnywhere, Category="Mesh") TObjectPtr<ULODSyncComponent> LODSync;
	/** Breath and depth (WRUnderwater). */
	UPROPERTY(VisibleAnywhere, Category="Water") TObjectPtr<class UWRDiveComponent> Dive;
	/** Shield strapped to the body's left forearm (player_art.json "shieldMesh"). */
	UPROPERTY(VisibleAnywhere, Category="Mesh") TObjectPtr<UStaticMeshComponent> ShieldMesh;
	/** The ranged weapon in hand while it's out. */
	UPROPERTY(VisibleAnywhere, Category="Mesh") TObjectPtr<UStaticMeshComponent> RangedMesh;
	bool bShieldShown = false;
	/** A crowd's face: the head follows the body's pose with no face rig of its own (blinks, the jaw), which is most of
	 *  what a person costs to draw (the city's people, AWRWorldNpc::IsTownsfolk). Set before BeginPlay. */
	bool bPlainFace = false;
	/** Body picked in the menu (?Body= on the join URL, kept on the PlayerState): a variant under "bodies" in
	 *  Data/player_art.json. None = the default body. */
	UPROPERTY(ReplicatedUsing=OnRep_BodyStyle) FName BodyStyle;
	/** A person of the world (AWRWorldNpc): its path marks are set, not read from a PlayerState it doesn't have. */
	bool bNpcMarks = false;
	FWRPathMarks NpcMarks;

	UPROPERTY(VisibleAnywhere, Category="Camera") TObjectPtr<USpringArmComponent> ThirdPersonBoom;
	UPROPERTY(VisibleAnywhere, Category="Camera") TObjectPtr<UCameraComponent> ThirdPersonCamera;
	UPROPERTY(VisibleAnywhere, Category="Camera") TObjectPtr<UCameraComponent> FirstPersonCamera;

	UPROPERTY(ReplicatedUsing=OnRep_FirstPerson) bool bFirstPerson = false;

private:
	void InitAbilityActorInfo();
	void ClearStaleTags();

	bool bOnIce = false;

	// Body animation (UWRAnimInstance): locomotion blended by speed and direction, block / swings / casts / shots on
	// the upper body, dodge / falls / swimming / gathering over the whole body. One-shots keep the gameplay's timing:
	// BodyOneShotUntil is when the current one ends (nothing new starts before then, as before).
	struct FBodyAnimSet { TArray<TObjectPtr<class UAnimSequenceBase>> Clips; int32 Next = 0; };
	TMap<FName, FBodyAnimSet> BodyAnims;
	UPROPERTY(Transient) TArray<TObjectPtr<class UAnimSequenceBase>> BodyAnimRefs;  // keeps the clips loaded
	TSet<FName> FullBodyKeys;  // one-shots over the whole body (player_art.json "fullBody"); the rest are upper body
	FName BodyAnim;            // the one-shot playing (None once it's done)
	double BodyOneShotUntil = 0.0;
	// The reach to a bush or the ground (StartReach).
	double ReachStart = -100.0;
	float ReachSeconds = 0.f;
	bool bReachDeep = false;
	/** Turning to the bush the hand goes to. */
	bool bReachTurn = false;
	float ReachYaw = 0.f;
	double PickAgainAt = 0.0;                 // server
	FTimerHandle PickTimer;                   // server: the pluck
	mutable double PickLookedAt = -1.0;
	mutable bool bPickThere = false;
	class UWRHeroAnimInstance* BodyAnimInstance() const;
	/** Locomotion sets, turn clips and the upper body for the animation instance, from the loaded clips. */
	void SetupBodyAnim(const TSharedPtr<class FJsonObject>& Art, const TSharedPtr<class FJsonObject>& Variant);
	class UAnimSequenceBase* BodyClip(FName Key) const;
	FName LoadedBodyStyle;
	bool bBodyLoaded = false;
	/** Load (or swap to) the body for BodyStyle; does nothing if that body is already on. */
	void LoadBodyArt();

	// ---- the hero's look (WRHeroLook.cpp, cook hero-look-2) ----
	UPROPERTY(ReplicatedUsing=OnRep_HeroLook) FWRHeroLook HeroLook;
	FWRHeroLook LoadedLook;               // what the drawn body was built for
	FString LoadedFaceKey;                // "<sex><face>-<build>": the body/face/grooms on now
	FName LoadedOutfit;                   // the look whose pieces are on now ("wraps" for tier 0)
	UFUNCTION() void OnRep_HeroLook();
	/** Put on the worn look's 4 slot pieces, their trims and the body-hide masks (or the Wraps). */
	void ApplyOutfit(const TSharedPtr<class FJsonObject>& Art);
	/** Skin, eye and hair materials made dynamic once per body so path marks and hide masks can be set. */
	void BuildLookMaterials();
	/** Path marks on the skin, eyes and hair from the main and sub paths (hero.md 2.6), refreshed when they change. */
	void ApplyPathMarks(bool bForce);
	void TickPathMarks(float DeltaSeconds);
	UFUNCTION(NetMulticast, Unreliable) void MulticastPathPulse(FName PathId);
	UPROPERTY(Transient) TArray<TObjectPtr<class UMaterialInstanceDynamic>> SkinMIDs;   // [0] = body, then the head's
	UPROPERTY(Transient) TArray<TObjectPtr<class UMaterialInstanceDynamic>> EyeMIDs;
	UPROPERTY(Transient) TArray<TObjectPtr<class UMaterialInstanceDynamic>> HairMIDs;
	UPROPERTY(Transient) TArray<TObjectPtr<class UMaterialInstanceDynamic>> OutfitMIDs;
	/** Each of those materials' share of the seam glow: 0 on the starting wraps, which have no seams. */
	TArray<float> OutfitSeams;
	UPROPERTY(VisibleAnywhere, Category="Mesh") TObjectPtr<UStaticMeshComponent> Canines;  // Blood path (hero.md 2.6)
	UPROPERTY(VisibleAnywhere, Category="Mesh") TObjectPtr<USkeletalMeshComponent> HaloCrest; // Ascendant
	/** A look's shoes (its legs piece's "shoes": the townsfolk's; round 10, they went barefoot), one on each foot bone,
	 *  made when first worn. */
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> ShoeL;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> ShoeR;
	void ApplyShoes(const TSharedPtr<class FJsonObject>& LegsLook);
	/** A code-modelled head piece on the head bone (a look row's "headPiece": the Huntsman's crown, the Heartwood circlet;
	 *  WRHeroLook.cpp), made the first time one is worn; the piece it shows. */
	UPROPERTY(Transient) TObjectPtr<class UProceduralMeshComponent> HeadPiece;
	FName HeadPieceShown;
	TMap<FName, float> FaceHairParams;    // the face's hair colour (hairMelanin, hairRedness) on the shared plugin grooms
	TMap<FName, float> EyeDefaults;       // the eye/hair material's own values, so marks blend from them
	TMap<FName, FLinearColor> EyeDefaultColors;
	UPROPERTY(Replicated) FWRPathMarks PathMarks;
	void RefreshLODSync();
	uint32 PathMarkSig = 0;
	float PathMarkCheck = 0.f;
	float PathMarkLook = 0.f;   // until the marks are next looked at
	FName PulsePath;
	double PulseUntil = -1.0;
	float PulseSeconds = 1.5f;
	bool bHairHiddenByHelm = false;
	UFUNCTION() void OnRep_BodyStyle();
	FName QueuedOneShot;          // played when the current one-shot ends (a bow's nock, a crossbow's reload)
	float QueuedOneShotSeconds = 0.f;

	UPROPERTY(ReplicatedUsing=OnRep_RangedLook) FName RangedItem;
	UPROPERTY(ReplicatedUsing=OnRep_RangedLook) bool bRangedMode = false;
	UPROPERTY(Replicated) bool bAiming = false;
	/** A bow being drawn: the seconds the whole draw takes (0: not drawing). Everyone but the owner, who runs ahead. */
	UPROPERTY(ReplicatedUsing=OnRep_DrawFor) float DrawFor = 0.f;
	UFUNCTION() void OnRep_DrawFor();
	double DrawBeganAt = -1.0;     // this machine's clock
	double BowLoosedAt = -100.0;   // this machine's clock
	bool bDrawWanted = false;      // owner: the attack is held, the draw starts when it can
	bool bLooseWhenFull = false;   // owner: let go by itself at full draw (FireRanged: tests, the WRFire command)
	float BowPull = 0.f;           // what's shown: 0 at rest, 1 full draw
	float BowHold = 0.f;           // the drawing hand's weight on the string
	float ShotPower = 1.f;         // server: the shot being launched
	float BowDrawSeconds() const;
	/** Owner: begins the draw now if everything allows it. */
	void TryDraw();
	/** Something stops a draw (reeling, frozen, out cold, mid dodge, dead, the bow put away, under water). */
	bool DrawStopped() const;
	/** Every machine, each frame: the draw's rules, the bow's bend, the arrow on the string. */
	void TickBow(float DeltaSeconds);
	void AimPointNow(FVector& OutPoint, FVector& OutDir) const;
	UFUNCTION(Server, Reliable) void ServerSetDraw(bool bOn);
	UFUNCTION(Client, Reliable) void ClientDrawOver(bool bForget);
	/** The bow in the hand, built in code (WRHeldBow.h); RangedMesh keeps every other ranged weapon. */
	UPROPERTY() TObjectPtr<class UWRHeldBow> HeldBow;
	FQuat RangedMeshFrame = FQuat::Identity;   // AttachHeld: the model's own along / face frame
	UPROPERTY(Replicated) FName SelectedAmmo;
	double NextShotAt = 0.0;       // server: the weapon is ready again
	double BowNockAt = 0.0;        // server: the hands are free of the last arrow (a bow's own: a crossbow's reload doesn't hold it)
	double LocalNextShotAt = 0.0;  // owner: don't flood the server
	float AimBlend = 0.f;          // owner camera, 0 = normal, 1 = aiming
	float BodyYaw = 0.f;           // the body art's meshYaw
	float RangedAimYaw = 0.f;      // extra upper-body turn while aiming, so a weapon held across the body points ahead
	float BodyAimTurn = 0.f;       // that turn, eased in and out (a spine twist, so walking legs keep their line)
	float BodyBaseZ = 0.f;         // the body art's height on the capsule (feet on its bottom)
	float SwimLift = 0.f;          // how much higher the body rides while swimming (WRWater), eased
	// Riding (cooks/cookpass-taming.md 3.6, 3.7): the seated pose's weight, the body eased onto / off the saddle from
	// where it stood (a world offset that dies away), and the saddle bone's rise and fall the body follows.
	float SeatBlend = 0.f;
	/** The ladder's climbing pose and a siege post's working pose, eased in and out (cookpass-building 3.5). */
	float ClimbBlend = 0.f;
	float CrewBlend = 0.f;
	int32 LastCrewKind = 0;
public:
	/** On a siege engine's post (WRSiege): this frame's move stick, what was last sent, the aim last sent and when. */
	FVector2D CrewMove = FVector2D::ZeroVector;
	int32 CrewSentForward = 0, CrewSentRight = 0;
	FRotator CrewAimSent = FRotator::ZeroRotator;
	double CrewAimSentAt = 0.0;
	bool bCrewHeld = false;
private:
	TWeakObjectPtr<AActor> SeatParent;
	FVector SeatEaseFrom = FVector::ZeroVector;
	float SeatEaseT = 1.f, SeatEaseSeconds = 0.45f;
	FVector SeatLastAt = FVector::ZeroVector;
	bool bSeatHasLast = false;
	float SeatBoneAvg = 0.f, SeatBob = 0.f;
	bool bSeatBoneInit = false;
	bool bBodyOffset = false;      // the body is off its base (swimming, seated, easing): put back when done
	bool bWasSeated = false;       // seated last frame (the leather creak on and off)
	double SeatChangedAt = -10.0;  // when it last got on or off something (the jumps near it are eased)
	FVector SeatEaseWorld = FVector::ZeroVector;   // last frame's eased offset (a second jump continues from it)
	TWeakObjectPtr<AActor> SeatLastParent;          // what it rode last frame, and where it sat on it then
	FVector SeatLastRel = FVector::ZeroVector;
	float SwumCm = 0.f;            // server: distance swum since the last swimming XP
	FVector LastSwimAt = FVector::ZeroVector;
	float SwimCheck = 0.f;
	FName WeaponSocket;            // player_art.json sockets: where the sword, shield and held gear go
	FName ShieldSocket;
	FName TorchSocket;             // the off hand's torch grip (sockets.torch) and the left hip (sockets.hipLeft): the lantern
	FName HipSocket;
	float AimPitchBlend = 0.f;     // the spine's share of the aim pitch (first person, aiming), eased
	// First person: the eye on the head bone (hero.md 2.7).
	float EyeZ = 0.f, EyeZSpeed = 0.f;
	bool bEyeInit = false;
	FVector DodgeEye = FVector::ZeroVector;  // the eye's place on the capsule when a roll began (the view only drops)
	double DodgeStartedAt = -1.0;
	void TickFirstPersonCamera(float DeltaSeconds);
	/** The first person eye, set once this frame's pose is done (see TickFirstPersonCamera). */
	void EyeAfterPose();
	uint64 EyeFrame = 0;
	UPROPERTY(Replicated) FWRReplicatedAccel ReplicatedAccel;
	void UpdateReplicatedAccel();
	FTimerHandle ThrowTimer;
	UFUNCTION() void OnRep_RangedLook();
	void UpdateWeaponLook();
	void AttachHeld(UStaticMeshComponent* Comp, class UStaticMesh* Model, const struct FWRItemDef& Def);
	void ApplyAimRotation();
	void TickAimCamera(float DeltaSeconds);
	/** A toggled sprint ends when you stop (Settings > Look and controller > Sprint: Toggle). */
	void TickSprintToggle(float DeltaSeconds);
	float CameraSideBlend = 1.f;   // owner camera: +1 right shoulder, -1 left, 0 centred (eased to the setting)
	bool bSprintToggled = false;   // sprint was switched on by a toggle press (not held)
	float SprintStillSeconds = 0.f;
	bool bBlockToggled = false;    // guard / aim was switched on by a toggle press: the release is ignored
	FName RangedAnimGroup() const;  // bow / rifle (crossbow, blowgun) / throw
	void LaunchProjectile(const struct FWRItemDef& Launcher, FName AmmoId, const FVector& Dir, float LauncherMult = 1.f);
	UFUNCTION(Server, Reliable) void ServerSetRangedMode(bool bOn);
	UFUNCTION(Server, Reliable) void ServerSetAiming(bool bOn);
	UFUNCTION(Server, Reliable) void ServerFireRanged(FVector_NetQuantize AimPoint, FVector_NetQuantizeNormal ViewDir);
	UFUNCTION(Server, Reliable) void ServerCycleAmmo(int32 Dir);
	/** Fishing: the attack pressed / released with a rod in hand (cast, reel in, strike, reel), and Block (let it go). */
	UFUNCTION(Server, Reliable) void ServerFishInput(bool bDown);
	UFUNCTION(Server, Reliable) void ServerFishCancel();
	double FishDownAt = -1.0;        // server: when the cast started winding up (-1: it isn't)
	double FishChargeLocal = -1.0;   // owner: the same, for the HUD
	UFUNCTION(NetMulticast, Unreliable) void MulticastRangedShot(FName FireKey, FName ReloadKey, float Reload);
	/** The weapon hand's item (WRHeldTool.cpp): a tool there is built from engine shapes in place of the sword. */
	UPROPERTY(ReplicatedUsing=OnRep_RangedLook) FName MeleeItem;
	/** The held tool's modelled mesh (WRToolMesh), built on machines that draw. */
	UPROPERTY(Transient) TObjectPtr<class UProceduralMeshComponent> ToolMesh;
	/** The weapon socket's frame for a held blade or tool, from the body's reference pose: X runs out of the fist on the
	 *  index finger's side, Y toward the fingers (WRHeldTool.cpp, the sword). */
	FTransform FistFrame() const;
	FName ToolMeshFor;             // the tool ToolMesh was built for
	void UpdateToolLook(bool bShow);
	// --- Survival on the body (WRHeldLight.cpp): the lit torch in the off hand or the lantern on the hip, its light,
	// and lying on a bed while asleep. Clients draw them from the player state's UWRSurvivalComponent.
	UPROPERTY(Transient) TObjectPtr<class UProceduralMeshComponent> LightMesh;
	UPROPERTY(Transient) TObjectPtr<class UPointLightComponent> HeldLight;
	FName LightMeshFor;
	bool bSleepPose = false;
	double WakeAskedAt = -10.0;
	double LightLookCheckedAt = -10.0;
	void UpdateHeldLightLook();
	void TickSurvivalLook(float DeltaSeconds);
	// --- Eating and drinking on the body (WRHeldFood.cpp; cooks/cookpass-survival.md 3.1): what's in the off hand, when
	// it started and how long it lasts; the shield or torch in that hand is set out of sight meanwhile.
	UPROPERTY(Transient) TObjectPtr<class UProceduralMeshComponent> FoodMesh;
	FName ConsumeItem;
	double ConsumeStart = -10.0;
	float ConsumeSeconds = 0.f;
	bool bConsumeDrink = false;
	bool bOffHandStowed = false;
	int32 ConsumeBitesPlayed = 0;
	void TickConsumeLook(float DeltaSeconds);
	void FillConsumeInput(struct FWRHeroAnimInput& H);
	/** First person: which hands your own eyes see held up (FWRHeroAnimProxy::HoldInView). */
	void FillViewHands(struct FWRHeroAnimInput& H);
	float GripRightBlend = 0.f, GripLeftBlend = 0.f;
	/** A crossbow or blowgun in both hands (FillGunHands): out 0..1, raised to aim 0..1, the last shot and its reload. */
	float GunBlend = 0.f, GunAimBlend = 0.f, GunReload = 1.f;
	double GunShotAt = -100.0;
	void FillGunHands(FWRHeroAnimInput& H);
	float ViewRightBlend = 0.f, ViewLeftBlend = 0.f, ViewGuardBlend = 0.f, ViewSprintBlend = 0.f;
	/** When the shield comes back into your own sight after a swing. */
	double ShieldBackAt = 0.;
	float ViewRoll = 0.f, ViewRollShown = 0.f;   // the weapon turned in the fist, to your own eye
	/** The swing your own eyes see: its kind (light, heavy, chop, cast), when it began, its wind-up, strike and recovery. */
	FName ViewSwing;
	double ViewSwingAt = -100.0;
	float ViewSwingTimes[3] = { 0.2f, 0.12f, 0.3f };
	int32 ViewSwingVariant = 0;
	void StartViewSwing(FName Kind, float Duration);
	FName FoodMeshFor;
	float TorchCarryBlend = 0.f;
	/** The hotbar's item in the hand (the owner's pick, sent up; everyone else sees it). */
	UPROPERTY(Replicated) FName HeldItem;
	UFUNCTION(Server, Reliable) void ServerSetHeldItem(FName Item);
	UFUNCTION(Server, Reliable) void ServerUseHeld(bool bDown);
	bool bHeldLocal = false;     // owner: the attack is down on it
	bool bHeldDown = false;      // server: the same
	bool bHeldFresh = false;     // server: this press has had nothing yet
	void TickHeldUse();
public:
	/** Server: knocked off it with the attack still down: the next go counts as a fresh press. */
	void RetryHeld() { bHeldFresh |= bHeldDown; }
private:
	float CarryBlend = 0.f;      // the carrying arm, 0..1
	float RestBlend = 0.f;       // the weapon let hang from the fist, 0..1
	float ConsumeBlend = 0.f;    // the hand at the mouth, 0..1 (comes down smoothly when it's let go)
	/** Whether the weapon hand's own things are out of sight, worked out afresh each frame from everything that hides them. */
	void RefreshStow();
	// The owner's body (cooks/cookpass-survival.md 3.3): when the stomach next growls and the dry throat next swallows.
	double NextStomachAt = -1.0;
	double NextDryAt = -1.0;
	void TickBodyNeeds();
	/** Owner: a move or jump while asleep gets you up (the server checks it too). */
	UFUNCTION(Server, Reliable) void ServerWakeUp();
public:
	// --- Hands-on crafting (cooks/cookpass-crafting.md 3.1, 3.3; WRCraftWork.cpp server, WRCraftWorkLook.cpp body).
	/** What the hero works now (none: nothing); set by the server, drawn on every machine. */
	UPROPERTY(ReplicatedUsing=OnRep_Work) FWRWorkRep Work;
	UFUNCTION() void OnRep_Work();
	/** Server: the hand batch (recipe, how many still to start, the infusion) and the one in the hands. */
	FName HandRecipe;
	int32 HandLeft = 0;
	FTimerHandle HandTimer;
	/** Server: at the station's spot now, and when the station work began (the walk in has arriveSeconds). */
	bool bWorkArrived = false;
	double WorkSince = 0.0;
	/** Server: what the work's piece of the hand batch took (given back if it's interrupted). */
	TArray<TPair<FName, int32>> HandTaken;
	/** Every machine: the beat's cycle (0..1), blend in and out, the beats played, the held tools. */
	float WorkPhase = 0.f;
	float WorkBlend = 0.f;
	double WorkLookStart = 0.0;
	uint8 WorkLookSerial = 255;
	EWRWork WorkLookKind = EWRWork::None;
	bool bWorkStowed = false;
	bool bWorkApproachDone = false;
	UPROPERTY(Transient) TObjectPtr<class UProceduralMeshComponent> WorkToolR;
	UPROPERTY(Transient) TObjectPtr<class UProceduralMeshComponent> WorkToolL;
	EWRWork WorkToolsFor = EWRWork::None;
	void TickWorkLook(float DeltaSeconds);
	void FillWorkInput(struct FWRHeroAnimInput& H);
	/** Re-dress the hands (the shield comes off for a torch; the torch / lantern shows): WRSurvival's light changes. */
	void RefreshHeldLook() { UpdateWeaponLook(); }
	/** The Wind path's Wind arrow (WRAbilitiesWind.cpp), server: every machine plays the ranged weapon's shot and its
	 *  reload; HoldNextShot keeps the next plain shot back until the bow is ready (server time). */
	void PlayAbilityShot(float Reload)
	{
		const FName Group = RangedAnimGroup();
		MulticastRangedShot(Group == TEXT("throw") ? FName(TEXT("throw")) : FName(*(Group.ToString() + TEXT("_fire"))),
			Group == TEXT("throw") ? NAME_None : FName(*(Group.ToString() + TEXT("_reload"))), Reload);
	}
	void HoldNextShot(double Until) { NextShotAt = FMath::Max(NextShotAt, Until); BowNockAt = FMath::Max(BowNockAt, Until); }
	/** The endgame look on this hero (WREndgameLook.cpp): a weapon glow, an armour dye, a raid mark, gold threads. */
	void ApplyDeedsLook();
	/** Where the held fishing rod's tip is in the world (the line leaves from there); the hand when the rod isn't drawn. */
	FVector RodTipLocation() const;
private:
	void TickBodyAnim();
	/** Play a one-shot clip from a set (its next variant), on the upper body or, for "fullBody" keys, the whole body.
	 *  Duration > 0 stretches it to fit. Returns its play time. bLoop is unused: loops follow the body's state. */
	float PlayBodyAnim(FName Key, bool bLoop, float PlayRate = 1.f, float Duration = 0.f);
	float DefaultFriction = 8.f;
	float DefaultBraking = 2048.f;
	float DefaultAcceleration = 2048.f;

	UFUNCTION() void OnRep_FirstPerson();
	UFUNCTION(Server, Reliable) void ServerSetFirstPerson(bool bNewFirstPerson);
	void ApplyViewMode();

	void BuildInput();
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	/** The pad's right stick (turn rates, curve and sensitivity in WRInput::PadLook); flicks switch the lock-on target. */
	void PadLook(const FInputActionValue& Value);
	/** Button presses from the input mapping, through the held-input gate (WRInput::AllowPress). */
	void InputPressed(EWRAbilityInput Input);
	void InputReleased(EWRAbilityInput Input);
	void InputJump();
	void InputSprint();
	void InputSprintReleased();
	void InputView();
	TSet<EWRAbilityInput> HeldInputs;
	bool bPadFlickReady = true;
	// The input buffer (COMBAT-AND-LESSONS 1.16): a press that can't start yet waits combat.bufferSeconds (a roll pressed
	// mid-swing up to combat.dodgeBufferMax) and fires the moment it can; the last press wins.
	EWRAbilityInput BufferedInput = EWRAbilityInput::None;
	double BufferedAt = 0.0;
	/** When a guard still held after something cut it (a stagger, a roll) last asked to go back up (at most 4 a second). */
	double GuardRetryAt = 0.0;
	bool CanStartNow(EWRAbilityInput Input) const;
	void FireAbilityInput(EWRAbilityInput Input);
	void TickInputBuffer();
	/** Light on a parried, guard-broken or stance-broken target in front (or an unaware one from behind): the critical. */
	bool TryCritical();
	// The guard's faint gold edge on the shield (COMBAT-AND-LESSONS 1.2, colour law: gold is block / parry).
	void TickGuardEdge();
	UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> GuardEdgeMaterial;
	/** The worn weapon glow (cosmetics.json glows: an element edge over the held weapon, WREndgameLook). */
	UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> DeedGlowMaterial;
	/** The dye and raid mark the outfit was last built with, and a guard while it rebuilds for them. */
	uint32 DeedsOutfitKey = 0;
	bool bInDeedsOutfit = false;
	bool bGuardEdgeOn = false;
	void StartSprint();
	void StopSprint();
	void ToggleView();

	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> MappingContext;
	UPROPERTY(Transient) TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> LookAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> PadLookAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> JumpAction;
	/** Underwater (cooks/build-biome-ocean.md 2.7): the Dive key (held), and the Dodge button held while swimming. */
	UPROPERTY(Transient) TObjectPtr<UInputAction> DiveAction;
	void InputDive();
	void InputDiveReleased();
	void InputJumpReleased();
	/** Swimming: when the Dodge press began (a tap kicks, a hold dives), or < 0. */
	double DodgeHeldSince = -1.0;
	float UnderwaterBlend = 0.f;
	bool bDiveKey = false;
	/** God flight (WRGod): Jump held rises, the Dodge button held sinks. */
	bool bGodRise = false;
	bool bGodSink = false;
	void TickDiveInput();
	UPROPERTY(Transient) TObjectPtr<UInputAction> SprintAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> ToggleViewAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> SwapWeaponAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> AmmoNextAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> AmmoPrevAction;
	void AmmoNext() { WheelStep(1); }
	void AmmoPrev() { WheelStep(-1); }
	/** The mouse wheel: ammo while aiming, the hotbar otherwise. */
	void WheelStep(int32 Dir);
	/** (Re)map every key from FWRKeyBindings. */
	void MapKeys();
	FDelegateHandle KeysChangedHandle;
	UPROPERTY(Transient) TMap<EWRAbilityInput, TObjectPtr<UInputAction>> AbilityActions;
};
