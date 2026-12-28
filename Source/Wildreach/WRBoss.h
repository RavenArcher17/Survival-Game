#pragma once

#include "CoreMinimal.h"
#include "WRCreature.h"
#include "WRAttackRows.h"
#include "WRBoss.generated.h"

class UStaticMeshComponent;

/** Flat ground marker: attack telegraphs, footprints. Replicated so every player sees it. */
UCLASS()
class WILDREACH_API AWRGroundMarker : public AActor
{
	GENERATED_BODY()

public:
	AWRGroundMarker();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server: spawn a marker. bBox = rectangle (Size = length, width), else a disc (Size.X = radius). */
	static AWRGroundMarker* Spawn(UWorld* World, const FVector& Location, const FRotator& Rotation, const FVector2D& Size, bool bBox, const FLinearColor& Color, float Seconds);

	UPROPERTY(ReplicatedUsing=OnRep_Shape) FVector2D Size = FVector2D(100.f, 100.f);
	UPROPERTY(ReplicatedUsing=OnRep_Shape) bool bBox = false;
	UPROPERTY(ReplicatedUsing=OnRep_Shape) FLinearColor Color = FLinearColor::Red;

private:
	UFUNCTION() void OnRep_Shape();
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Disc;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Box;
};

/** Lingering ground hazard: lava cracks, the lava flood, slick ice. Damages (or slows) on a timer. */
UCLASS()
class WILDREACH_API AWRHazard : public AActor
{
	GENERATED_BODY()

public:
	AWRHazard();
	virtual void Tick(float DeltaSeconds) override;

	/** Server. A flood hurts everyone on the ground in the radius except those standing on a boss prop (anvils).
	 *  bMarker = false: no flat disc (the caller shows the area with an effect instead, as the player's spells do). */
	static AWRHazard* Spawn(UWorld* World, AActor* Source, const FVector& Location, float Radius, float Seconds, float DamagePerSecond, FName Kind, bool bMarker = true);

	TWeakObjectPtr<AActor> Source;
	float Radius = 250.f;
	float DamagePerSecond = 8.f;
	FName Kind = TEXT("lava");   // lava, flood, ice
	/** An oval: its half-width across its own Y, a part of Radius (1: round); how far over or under it feet are still in it. */
	float Across = 1.f;
	float UpReach = 600.f;
	/** A player's fire (a fire pot, Fire wall, Lava pool): burns the wood of buildings it touches once a second, as
	 *  FWRRaiding's fire source for Raider (PathId: the spell's path, for its raid multiplier). */
	bool bBurnsPieces = false;
	FString Raider;
	FName PathId;
	float PieceClock = 0.f;

private:
	float Clock = 0.f;
	TWeakObjectPtr<AWRGroundMarker> Marker;
};

/** Arena prop a boss owns: Vulkarn's anvils (safe from floods, melt in phase 2), Skaldrith's ice pillars (block breath, shatter). */
UCLASS()
class WILDREACH_API AWRBossProp : public AActor
{
	GENERATED_BODY()

public:
	AWRBossProp();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	UPROPERTY(ReplicatedUsing=OnRep_Kind) FName Kind = TEXT("anvil");
	float Radius = 150.f;

	void Setup(FName InKind);
	/** Server: smash it. */
	void Shatter();

private:
	UFUNCTION() void OnRep_Kind();
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Mesh;
};

UENUM()
enum class EWRBossShape : uint8
{
	SelfCircle,    // around the boss
	TargetCircle,  // where the target stands when the windup starts (thrown / slammed)
	Cone,          // in front of the boss
	Line,          // straight ahead (grabs, lunges, charges)
};

/** One boss attack. Numbers come from tuning.json bosses.<boss>.<attack>.* with these as fallbacks. */
struct FWRBossAttack
{
	FName Id;
	EWRBossShape Shape = EWRBossShape::Cone;
	float Range = 400.f;      // reach (Line/Cone length, TargetCircle max throw distance)
	float Size = 300.f;       // radius (circles), half-angle in degrees (cones), half-width (lines)
	float Windup = 0.8f;
	float Damage = 40.f;
	float Poise = 30.f;
	float Cooldown = 6.f;
	float Buildup = 0.f;      // burn/frost buildup, by the boss's element
	int32 Repeats = 1;
	float RepeatGap = 0.55f;
	int32 MinPhase = 1;
	uint8 Height = 0;         // 0 = only on the ground, 1 = only airborne, 2 = either
	bool bMelee = true;       // blockable
	// COMBAT-AND-LESSONS 1.3 / 1.13 flags (tuning bosses.<id>.<attack>.*): parryable only where marked (boss grabs are),
	// low passes under a jump, a grab ignores guards and hyperarmor, impact 1-5 (poise.reactions).
	bool bParryable = false;
	bool bLow = false;
	bool bGrab = false;
	bool bUnblockable = false;
	uint8 Impact = 3;
	double ReadyAt = 0.0;
	/** Its Data/attacks.json row (hold, active, punish, combo, bands, tell...): bRow false = the built-in move. */
	FWRAttackRow Row;
	bool bRow = false;
};

/**
 * A shrine-stone by a boss arena's approach (combat.md 2.17.1, ER's stake): interact to wake there after a death, so the
 * run back is the way you came in. Spawned by its boss; carved standing stone, a pale rune glow (never gold: gold is
 * yours and the guard).
 */
UCLASS()
class WILDREACH_API AWRRunbackStone : public AActor
{
	GENERATED_BODY()

public:
	AWRRunbackStone();
	virtual void BeginPlay() override;
	/** Server: a survivor touched it: their wake point is set here. */
	FString Bind(class AWRCharacter* Who);
	UPROPERTY(Replicated) FName BossId;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Stone;
	UPROPERTY(Transient) TObjectPtr<USceneComponent> Rune;
};

/**
 * A named boss's first-kill reward (CAL L14, combat.md 2.17.1): a gold light (gold = yours) rises from the body and flies
 * to the player who earned it after firstKillFlySeconds or when they come within firstKillPickup cm, then the item and
 * its name card are theirs. Only its owner can take it.
 */
UCLASS()
class WILDREACH_API AWRFirstKillDrop : public AActor
{
	GENERATED_BODY()

public:
	AWRFirstKillDrop();
	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	UPROPERTY(Replicated) TWeakObjectPtr<APawn> ForPawn;
	FName Item;
	FString BossName;
	FString OwnerName;

private:
	double Born = 0.0;
	bool bFlying = false;
	UPROPERTY(Transient) TObjectPtr<USceneComponent> Glow;
};

/**
 * Major boss or mini-boss. Phases by health, telegraphed attacks, a damage ledger (>= 10% of max
 * health earns personal loot), health that scales with the party (each tame counts), arena
 * reset when everyone leaves or dies. Each boss's counterplay lives in its Special* hooks.
 */
UCLASS()
class WILDREACH_API AWRBoss : public AWRCreature
{
	GENERATED_BODY()
	// The Storm peaks bosses' own mechanics drive this machine (WRStormBosses).
	friend struct FWRStormBoss;
	friend struct FWRSwampBoss;
	friend struct FWRVoidBoss;
	// The Ancient forest's bosses (WRForestBosses: Old Gnarl, the Bramblequeen, the Grey Matron, the Hornwarden, Sylvaroth).
	friend struct FWRForestBoss;
	// The Graveyard's (WRGraveBosses: the Bell-Ringer, the Crypt Mother, the Ossuary Lord, the Gravedigger, Nhal).
	friend struct FWRGraveBoss;
	friend struct FWRSkyBoss;     // the Sky islands' bosses (WRSkyBosses: Kyrra, the Bridge Sentinel, Old Gulper, Aeolith)
	// The Crystal caves' (WRCrystalBosses: the Mirrored Twins, the Echo Warden, the Geode Tyrant, Lyrathis).
	friend struct FWRCrystalBoss;
	// The Fungal caverns' (WRFungalBosses: the Sporemother, the Rot King, the Weaver, Mycelorn).
	friend struct FWRFungalBoss;
	// The Ocean's (WROceanBosses: Old Barnacle, the Siren Eel, the Reef Tyrant, Thalassor).
	friend struct FWROceanBoss;
	friend struct FWRDesertBoss;   // the Desert's bosses (WRDesertBosses: Ssarrok, the Mirage Matriarch, the Glass Empress, Ahrumet)

public:
	AWRBoss(const FObjectInitializer& ObjectInitializer);

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float ModifyIncomingDamage(const FWRHit& Hit, float Damage) override;
	virtual void OnDamageTaken(const FWRHit& Hit, float Damage) override;
	virtual void NotifyAttackedBy(AActor* Attacker) override;
	virtual FString GetDisplayLabel() const override;
	/** Its own element (fire or frost); the opposite one hurts it more (Beast lore shows it). */
	FGameplayTag GetBossElement() const { return BossElement(); }
	/** Test control (WRCreatureAttack, Tools\creaturevideo.ps1): its next attack clip where it stands; no telegraph, no hit. */
	virtual bool TestAttack() override;
	virtual void OnPartBroken(const FWRCreatureDef::FBodyPoint& Part, AActor* By) override;
	/** Old Tusker cooling his burns in the snow: his stance is open (x1.5 taken) until then. */
	double StanceOpenUntil = 0.0;

	bool IsMajor() const { return bMajor; }
	/** A war-hall's raid champion (creatures.json role "raid champion": its phases, its rival; WRWarHall). */
	bool IsChampion() const { return bChampion; }
	/** Skaldrith and the Burnt Wyrm fly the same way (the flight cycle, wings that ground it, the whiteout). */
	bool IsWyrm() const { return CreatureId == TEXT("skaldrith") || CreatureId == TEXT("burnt_wyrm"); }
	virtual bool IsHostileTo(const AWRCharacterBase* Other) const override;
	/** Server: the world time a survivor's first blow landed this fight (kill-time boards, WRRecords); 0 before. */
	double FirstHitAt = 0.0;
	/** Server: a survivor in this fight died (the deathless deeds). */
	bool bSomeoneDied = false;
	bool IsReturning() const { return bReturning; }
	float GetChaseRadius() const { return ChaseRadius; }

	UPROPERTY(ReplicatedUsing=OnRep_Phase) int32 Phase = 1;
	UPROPERTY(Replicated) bool bEngaged = false;
	UPROPERTY(Replicated) bool bAirborne = false;
	UPROPERTY(Replicated) int32 Participants = 1;
	/** Obsidian Warden's shell, 0..1 (0 = broken, core exposed). */
	UPROPERTY(Replicated) float ShellFraction = 0.f;

	/** Server: who has dealt how much (player name -> damage; tames count for their owner). */
	TMap<FString, float> Ledger;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void OnDeath(AActor* Killer) override;

private:
	/** Everyone: a new phase gets a roar, if the boss has the clip. */
	UFUNCTION() void OnRep_Phase();
	void BuildAttacks();
	FWRBossAttack MakeAttack(FName AttackId, EWRBossShape Shape, float Range, float Size, float Windup, float Damage, float Cooldown) const;
	void SpawnArena();
	void Engage();
	void ResetFight();
	void UpdateParticipants();
	AWRCharacterBase* PickBossTarget() const;
	void TickCombat(float DeltaSeconds);
	void StartAttack(FWRBossAttack& Attack, AWRCharacterBase* Target);
	void ResolveAttack();
	// --- The attack machine (WRBossCombat.cpp, cooks/build-combat-full.md 2.16) ---
	FWRBossAttack MakeFromRow(const FWRAttackRow& Row) const;
	/** Picks by range band and weight, never a third time running, the projectile cap, the tame-punish target. */
	int32 ChooseAttack(AWRCharacterBase* Target, float Dist, AWRCharacterBase*& OutTarget);
	void TickAttack(float DeltaSeconds);
	void BeginStrike();
	void TickStrike(float DeltaSeconds);
	void EndStrike();
	void StrikeHit(AWRCharacterBase* Victim);
	void Aftermath(const FWRBossAttack& Attack, const FVector& At);
	void TickRoam(float DeltaSeconds);
	void SpawnRoamProps();
	void SpawnRunbackStone();
	void FirstKillDrops();
	float Idle() const;
	enum class EStrike : uint8 { None, Windup, Strike };
	EStrike StrikeState = EStrike::None;
	int32 RepeatIndex = 0;
	double StrikeStarted = 0.0;
	double StrikeEnds = 0.0;
	bool bFinalCue = false;
	bool bThrown = false;
	FVector StrikeFrom = FVector::ZeroVector;
	FVector StrikeTo = FVector::ZeroVector;
	TSet<TWeakObjectPtr<AActor>> StrikeHits;
	TWeakObjectPtr<AWRCharacterBase> AttackTarget;
	FName LastAttackId;
	int32 SameInARow = 0;
	int32 PendingPhase = 0;
	TSet<FName> TransitionsDone;
	int32 InFlight = 0;
	double NoHammerUntil = 0.0;
	double TrailOffUntil = 0.0;
	double NextTrailAt = 0.0;
	double CoolUntil = 0.0;
	bool bBellowed = false;
	int32 RoamIndex = 0;
	TMap<TWeakObjectPtr<AActor>, int32> PillarHits;
	TWeakObjectPtr<AWRRunbackStone> Runback;
	bool InShape(const FWRBossAttack& Attack, const FVector& Point) const;
	bool BreathBlocked(const FVector& Point) const;
	void SetPhase(int32 NewPhase);
	void SetAirborne(bool bAir);
	void Flood();
	void SpawnWisps();
	FGameplayTag BossElement() const;
	bool AnyArtifactModifiers() const;
	float Tune(const TCHAR* Key, float Fallback) const;
	/** Phases by health, held while its stance is broken or it's in a crit (the crit finishes, then the phase turns). */
	void CheckPhase();

	bool bMajor = false;
	bool bChampion = false;
	float SoloHealth = 3000.f;
	/** The floor its floods and props cover (bosses.<id>.arenaRadius). */
	float ArenaRadius = 3000.f;
	/** How far from home it fights: who it chases and who's in the fight (bosses.chaseRadiusMajor / Mini). */
	float ChaseRadius = 9000.f;
	/** Reset with nobody left to fight: walking back home (TickCombat); put back only if it can't get there. */
	bool bReturning = false;
	double ReturnStarted = 0.0;
	TArray<FWRBossAttack> Attacks;
	TArray<TWeakObjectPtr<AWRBossProp>> Props;
	TArray<TWeakObjectPtr<AWRCreature>> Wisps;

	// Current attack.
	int32 Current = INDEX_NONE;
	int32 RepeatsLeft = 0;
	double ResolveAt = 0.0;
	double BusyUntil = 0.0;
	FVector AttackPoint = FVector::ZeroVector;
	FRotator AttackFacing = FRotator::ZeroRotator;

	double EmptySince = -1.0;
	double NextParticipantCheck = 0.0;
	double NextFloodAt = 0.0;
	/** The flood whose warning has shown (cookpass-combat 3.10). */
	double FloodWarnedFor = -1.0;
	double SpecialClock = 0.0;     // Ignessa landing / Pale Hunter blizzard / Skaldrith flight cycle
	double RevealedUntil = 0.0;
	double GroundedUntil = 0.0;
	double NextFootprint = 0.0;
	float WingHits = 0.f;
	float HealthBeforeHit = 0.f;
	float ShellHealth = 0.f;
	float MaxShell = 0.f;
	bool bWispsOut = false;
	bool bPhase3Ready = false;
	bool bFurnished = false;
	float LineTravelled = 0.f;
	bool bLineLeap = false;
	/** A point slam aimed past the arm's reach (cookpass-combat 3.10): the weapon comes down at its reach and an eruption
	 *  runs along the ground to the aim point (an AWRStrikeFront), which does all its hitting. */
	bool bFarSlam = false;
	double BossReadAt = -100.0;
	double NextFurnishTry = 0.0;
	double PlungeUntil = 0.0;
};
