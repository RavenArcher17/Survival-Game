#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WRResourceNode.generated.h"

class AWRCharacterBase;
class UStaticMeshComponent;
struct FWRItemStack;

/**
 * A gathering tool from Data/items.json ("tool": {"kind": "hatchet" | "pick", "yield": 1.5, "damage": 7, "head": [r,g,b]}).
 * Tools go in the weapon hand ("equip": {"slot": "weapon", "durability": N}): held, they're what you swing.
 */
struct FWRToolDef
{
	FName ItemId;
	FName Kind;
	float Yield = 1.f;
	/** Light-attack damage as a weapon (heavy x1.6, the flat-damage rule); halved when broken. */
	float Damage = 6.f;
	/** The head's colour on the hand model (linear). */
	FLinearColor Head = FLinearColor(0.3f, 0.3f, 0.29f);
};

/**
 * Everything that gives materials when hit (resource nodes, the island's trees, rocks and shrubs) yields through here.
 * The held item decides: a hatchet in hand chops wood at its yield, a pick breaks stone and ore at its own; a sword,
 * bare hands, the wrong tool or a broken one gathers at the base rate. The held item wears with each gathering hit.
 */
struct WILDREACH_API FWRGathering
{
	static const TArray<FWRToolDef>& Tools();
	/** The tool definition of an item, or null if it isn't a tool. */
	static const FWRToolDef* FindTool(FName ItemId);
	/** The tool kind that speeds up gathering an item (hatchet for wood, pick for stone/ore/sulfur), or None. */
	static FName ToolKindFor(FName ItemId);
	/** The held tool that gives its yield for a kind: the held item if it's that kind of tool and not broken, else null
	 *  (the base rate). Pure, for tests. */
	static const FWRToolDef* HeldTool(FName Kind, FName HeldItem, float Durability);
	/** A blade in hand: a hatchet or a sword that isn't broken (a body gives it its whole share). */
	static bool IsSharp(const FWRItemStack& Held);
	/** Server: one hit's worth of ItemId into the gatherer's bag (held tool, server multiplier, life skills). Returns how many went in. */
	/** Set while a hand is picking (E on a bush): what's in the weapon hand neither helps nor wears. Server, game thread. */
	static bool bByHand;
	static int32 Gather(AWRCharacterBase* Gatherer, FName ItemId, float PerHit, bool bHeavy, const FString& Source);
	/** Server: the held tool or weapon wears for one gathering hit (gather.tools.wearPerHit for the right tool,
	 *  wearOther for anything else). Returns true if that hit broke it. */
	static bool WearHeld(AWRCharacterBase* Gatherer, bool bRightTool);
};

/**
 * Gatherable node (tree, rock, ore vein, crystal, lichen patch). Melee hits give its item to the
 * hitter's inventory; heavy hits give more. Depletes after a number of hits, then respawns.
 * Ore only appears in caves and mines (Crafting tab); placement enforces that, not this class.
 */
UCLASS()
class WILDREACH_API AWRResourceNode : public AActor
{
	GENERATED_BODY()

public:
	AWRResourceNode();

	/** Item id from Data/items.json (wood, stone, copper_ore, sulfur_crystal, lichen). */
	UPROPERTY(EditAnywhere, ReplicatedUsing=OnRep_Look, Category="Resource") FName ItemId = TEXT("wood");
	UPROPERTY(EditAnywhere, Category="Resource") int32 Hits = 6;
	UPROPERTY(EditAnywhere, Category="Resource") int32 PerHit = 2;
	UPROPERTY(EditAnywhere, Category="Resource") float RespawnSeconds = 60.f;
	/** Chance per ore hit of a gem (caves are richer). */
	UPROPERTY(EditAnywhere, Category="Resource") float GemChance = 0.04f;

	/** Server: a melee swing landed on this node. */
	void Harvest(AWRCharacterBase* Gatherer, bool bHeavy);
	/** A plant: picked with the hand (E), not chopped or mined. */
	bool IsPlant() const;
	/** The nearest plant that can be picked in front of Who within Reach (cm, centre to centre), or null. */
	static AWRResourceNode* FindPlant(const class APawn* Who, float Reach);
	/** Whether To (flat, from Who) lies ahead of them: the way they look or the way their body points, whichever is nearer. */
	static bool AheadToPick(const class APawn* Who, const FVector& To, float MinDot);
	/** Server: a mining charge went off in it (FWRRaiding): all it had left x YieldMult lies in a heap where it stood
	 *  (loose on the ground for anyone), and it's spent until it grows back. */
	void Blast(AWRCharacterBase* By, const FString& Placer, float YieldMult);

	bool IsDepleted() const { return bDepleted; }
	/** Server: grow back now, whatever its timer says (the Crystal caves' Resonance regrows every resonant node). */
	void RegrowNow();
	/** Server: a running drill stands on this vein (WRMachine): it never runs out while drilled. */
	bool bDrilled = false;

	/** Server, optional (a land's own nodes, WRForestWorld): may this gatherer take from it now (the right tool in hand)?
	 *  False: the swing does nothing (the hook tells them why). */
	TFunction<bool(AWRCharacterBase*)> CanHarvest;
	/** Server, optional: a multiplier on this hit's yield for this gatherer (a tame beside them, an event's plenty). */
	TFunction<float(AWRCharacterBase*)> YieldScale;
	/** Server, optional: after a hit gave its share (wax with the honey, a seed, a quest deed, a glow). */
	TFunction<void(AWRCharacterBase*)> OnHarvested;
	/** A land's own yield in place of the bag (the Sky's levistone floats up loose for 3 s: WRSkyWorld). */
	TFunction<void(AWRCharacterBase*, bool)> Divert;
	/** Blows left before it's spent (OnHarvested sees the count before this blow is taken off). */
	int32 GetHitsLeft() const { return HitsLeft; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION() void OnRep_Look();
	/** The item the look was last built for (a client gets OnRep_Look for its first ItemId and then BeginPlay). */
	FName LookBuiltFor;
	UFUNCTION() void OnRep_Depleted();

	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY(ReplicatedUsing=OnRep_Depleted) bool bDepleted = false;
	int32 HitsLeft = 0;
	FTimerHandle RespawnTimer;
};
