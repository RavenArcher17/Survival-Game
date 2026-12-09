// The build bar (mockup "Building"), shown while the controller is in EWRMenu::Build: piece categories, piece cards
// with their cost against your bag, and the picked piece's details (cost, upkeep in a claim). Clicking a card starts
// placing it the way the old B menu did (the controller's ghost); while a piece is out, the bar stays up and the keys
// to place, rotate, cancel and toggle snap sit above it, a chip over the ghost says whether it will go (and why not),
// and the claim you stand in shows top right. The screen keeps movement; the UI hides the cursor while you place.
// Demolish mode (the Demolish button at the end of the tab strip, or its key, X by default): the piece under the
// crosshair turns red, the chip says what comes back (or why it can't come down), a click takes it down; the key
// again, Esc or right mouse stop.

#include "WRPlayerUI.h"
#include "WRPadInput.h"
#include "WRUIStyle.h"
#include "WRUIWidgets.h"
#include "WRBuilding.h"
#include "WRBuildBar.h"
#include "Wildreach.h"
#include "WRMachine.h"
#include "WRBuildSets.h"
#include "WRSurvival.h"
#include "WRGear.h"
#include "WRBuildLook.h"
#include "WRFarm.h"
#include "WRInventory.h"
#include "WRKeyBindings.h"
#include "WRLifeSkills.h"
#include "WRPlayerController.h"
#include "WRPlayerState.h"
#include "WRSocial.h"
#include "WRTuning.h"
#include "Algo/StableSort.h"
#include "EngineUtils.h"
#include "Misc/ConfigCacheIni.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Layout/ArrangedChildren.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"

#define LOCTEXT_NAMESPACE "WRUI"

// A named namespace, not an anonymous one: unity builds put several UI files in one translation unit.
namespace WRBuildUI
{
	using WRUI::U;   // mockup px -> 1080p units
	/** The bar starts right of the HUD's vitals panel (24 + 360 + a gap, in mockup px). */
	constexpr float BarLeft = 398.f;
	constexpr float BarHeight = 240.f;
	/** Cards the row shows at once; more go on further pages (arrows, the mouse wheel, "4–6 of 8"). */
	constexpr int32 PerPage = 3;

	/** Shrinks its content to the width it's given (never grows it), centred up and down; asks for no width of its own,
	 *  so a wide content never pushes its neighbours. (SScaleBox's ScaleToFitX only clipped the tab strip here.) */
	class SFitWidth : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SFitWidth) {}
			SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_END_ARGS()
		void Construct(const FArguments& InArgs) { ChildSlot[InArgs._Content.Widget]; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(0.f, ChildSlot.GetWidget()->GetDesiredSize().Y); }
		virtual void OnArrangeChildren(const FGeometry& Geo, FArrangedChildren& Out) const override
		{
			const TSharedRef<SWidget> Child = ChildSlot.GetWidget();
			if (!Out.Accepts(Child->GetVisibility())) return;
			const FVector2D Want = Child->GetDesiredSize(), Have = Geo.GetLocalSize();
			const float Scale = Want.X > Have.X && Want.X > 0.f ? Have.X / Want.X : 1.f;
			Out.AddWidget(Geo.MakeChild(Child, Want, FSlateLayoutTransform(Scale, FVector2D(0.f, (Have.Y - Want.Y * Scale) * 0.5f))));
		}
	};

	/** Hands the mouse wheel over its content to OnWheel (the card row pages with it). */
	class SWheelArea : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWheelArea) {}
			SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_END_ARGS()
		void Construct(const FArguments& InArgs) { ChildSlot[InArgs._Content.Widget]; }
		TFunction<bool(float)> OnWheel;
		virtual FReply OnMouseWheel(const FGeometry& Geo, const FPointerEvent& Event) override
		{
			return OnWheel && OnWheel(Event.GetWheelDelta()) ? FReply::Handled() : FReply::Unhandled();
		}
	};

	struct FTab { FName Id; FText Name; };
	const TArray<FTab>& Tabs()
	{
		static const TArray<FTab> List = {
			// The first night's pieces (pieces.json "starter"), first for a new survivor (cookpass-building 3.2).
			{ TEXT("survival"), LOCTEXT("TabSurvival", "Survival") },
			{ TEXT("foundations"), LOCTEXT("TabFoundations", "Foundations") },
			{ TEXT("walls"), LOCTEXT("TabWalls", "Walls") },
			{ TEXT("floors"), LOCTEXT("TabFloors", "Floors & roofs") },
			{ TEXT("doors"), LOCTEXT("TabDoors", "Doors & windows") },
			{ TEXT("stairs"), LOCTEXT("TabStairs", "Stairs") },
			{ TEXT("beams"), LOCTEXT("TabBeams", "Beams & posts") },
			{ TEXT("stations"), LOCTEXT("TabStations", "Stations") },
			{ TEXT("farm"), LOCTEXT("TabFarm", "Farm & kitchen") },
			{ TEXT("machines"), LOCTEXT("TabMachines", "Machines & power") },
			{ TEXT("claim"), LOCTEXT("TabClaim", "Claim") },
			{ TEXT("storage"), LOCTEXT("TabStorage", "Storage & beds") },
			{ TEXT("defense"), LOCTEXT("TabDefense", "Defense") },
			{ TEXT("light"), LOCTEXT("TabLight", "Light") },
			{ TEXT("decor"), LOCTEXT("TabDecor", "Decor") },
		};
		return List;
	}

	FName TabOf(const FWRPieceDef& D)
	{
		const FName S = D.Shape, K = D.Kind;
		// Farm pieces of a land that isn't in the game yet (a paddy before the swamp...) aren't shown at all.
		if (!FWRFarm::IsPieceLive(D)) return NAME_None;
		if (D.Category == TEXT("farm") || D.Category == TEXT("kitchen")) return TEXT("farm");
		if (D.Category == TEXT("machines"))
		{
			// Machines whose builder needs a perk (Long lines) show to everyone; the card says what it needs.
			return TEXT("machines");
		}
		if (D.Category == TEXT("defense")) return TEXT("defense");
		if (D.IsBeam()) return TEXT("beams");
		if (S == TEXT("foundation") || S == TEXT("pillar")) return TEXT("foundations");
		if (S == TEXT("wall") || S == TEXT("halfwall") || S == TEXT("upperwall")) return TEXT("walls");
		if (S == TEXT("floor") || S == TEXT("roof") || S == TEXT("gable")) return TEXT("floors");
		if (S == TEXT("door") || S == TEXT("doorway") || S == TEXT("window")) return TEXT("doors");
		if (S == TEXT("stairs")) return TEXT("stairs");
		// The claim totem and the Hearth have a tab of their own: as the last two of eight stations they sat past the
		// card row's edge, and players never found the Hearth (0.6.2).
		if (K == TEXT("totem") || K == TEXT("hearth")) return TEXT("claim");
		if (K == TEXT("station") || K == TEXT("crop") || K == TEXT("pen")) return TEXT("stations");
		if (K == TEXT("chest") || K == TEXT("bed")) return TEXT("storage");
		if (K == TEXT("light")) return TEXT("light");
		return TEXT("decor");
	}

	/** On this tab? Survival holds the starter pieces (they keep their own tab too). */
	bool InTabId(const FWRPieceDef& D, FName T)
	{
		const FName Own = TabOf(D);
		if (Own.IsNone()) return false;
		return T == TEXT("survival") ? D.bStarter : Own == T;
	}

	/** A tab's pieces in pieces.json order, kept together by shape (wood and stone foundations, then pillars); the
	 *  structure tabs run material by material (wood, stone, metal, then each biome set): a page is a material. */
	TArray<const FWRPieceDef*> PiecesInTab(FName T)
	{
		TArray<const FWRPieceDef*> Out;
		TArray<FName> Shapes;
		for (const FWRPieceDef& D : FWRBuildRegistry::Get().All())
		{
			if (!InTabId(D, T)) continue;
			Out.Add(&D);
			Shapes.AddUnique(D.Shape.IsNone() ? D.Id : D.Shape);
		}
		const bool bStructure = T == TEXT("foundations") || T == TEXT("walls") || T == TEXT("floors") || T == TEXT("doors") || T == TEXT("stairs") || T == TEXT("beams");
		const auto TierRank = [](const FWRPieceDef* D)
		{
			if (D->Material == TEXT("wood") || D->Material.IsNone()) return 0;
			if (D->Material == TEXT("stone")) return 1;
			const int32 i = FWRBuildSets::Get().All().IndexOfByPredicate([D](const FWRTierDef& Tier) { return Tier.Id == D->Material; });
			return i == INDEX_NONE ? 99 : 2 + i;
		};
		Algo::StableSortBy(Out, [&Shapes, &TierRank, bStructure](const FWRPieceDef* D) { return (bStructure ? TierRank(D) * 100 : 0) + Shapes.IndexOfByKey(D->Shape.IsNone() ? D->Id : D->Shape); });
		return Out;
	}

	/** The chip over the ghost: why it won't go, in one to four words (ui-controls 2.11); the full reason goes under it. */
	FString ShortWhy(const FString& Why)
	{
		const FString L = Why.ToLower();
		if (L.IsEmpty()) return TEXT("It won't go here");
		if (L.StartsWith(TEXT("aim at the ground"))) return TEXT("Aim at the ground");
		if (L.StartsWith(TEXT("aim at a piece"))) return TEXT("Aim at your piece");
		if (L.StartsWith(TEXT("need ")))
		{
			// "need 3 wood" -> "Missing 3 Wood" (the item's name).
			TArray<FString> W;
			Why.ParseIntoArray(W, TEXT(" "), true);
			if (W.Num() >= 3)
			{
				const FName Item(*Why.RightChop(W[0].Len() + W[1].Len() + 2).TrimStartAndEnd());
				const FWRItemDef* Def = FWRItemRegistry::Get().Find(Item);
				return FString::Printf(TEXT("Missing %s %s"), *W[1], Def ? *Def->Name : *Item.ToString().Replace(TEXT("_"), TEXT(" ")));
			}
			return TEXT("Missing materials");
		}
		if (L.Contains(TEXT("support"))) return TEXT("Needs support");
		if (L.Contains(TEXT("underground"))) return TEXT("Not underground");
		if (L.Contains(TEXT("steep"))) return TEXT("Too steep");
		if (L.Contains(TEXT("too far"))) return TEXT("Too far");
		if (L.Contains(TEXT("blueprint"))) return TEXT("Needs its blueprint");
		if (L.Contains(TEXT("not yours"))) return TEXT("Not yours");
		if (L.Contains(TEXT("safe zone"))) return TEXT("Safe zone");
		if (L.Contains(TEXT("too close"))) return TEXT("Too close to a claim");
		if (L.Contains(TEXT("claim")))
		{
			return L.Contains(TEXT("'s")) ? FString(TEXT("Someone's claim")) : FString(TEXT("Outside your claim"));
		}
		if (L.Contains(TEXT("hearth"))) return TEXT("Needs a Hearth");
		if (L.Contains(TEXT("vent")) || L.Contains(TEXT("hot spring"))) return TEXT("Needs a vent");
		if (L.Contains(TEXT("water"))) return TEXT("Needs water");
		if (L.Contains(TEXT("already there")) || L.Contains(TEXT("overlaps")) || L.Contains(TEXT("blocked")) || L.Contains(TEXT("in the way")) || L.Contains(TEXT("opening"))) return TEXT("Blocked");
		// Anything else: its first four words.
		TArray<FString> W;
		Why.ParseIntoArray(W, TEXT(" "), true);
		FString Out;
		for (int32 i = 0; i < FMath::Min(4, W.Num()); ++i) Out += (i ? TEXT(" ") : TEXT("")) + W[i];
		Out.RemoveFromEnd(TEXT(":"));
		Out.RemoveFromEnd(TEXT(","));
		if (Out.Len() > 0) Out[0] = FChar::ToUpper(Out[0]);
		return Out;
	}


	FString ItemName(FName Id)
	{
		const FWRItemDef* Def = FWRItemRegistry::Get().Find(Id);
		return Def ? Def->Name.ToLower() : Id.ToString().Replace(TEXT("_"), TEXT(" "));
	}

	/** What a piece is for, true to the building rules (one or two short sentences). */
	FString DescribeBase(const FWRPieceDef& D);

	/** What the piece is, and what it adds to the comfort of a bed near it (survival-crafting 2.2). */
	FString Describe(const FWRPieceDef& D)
	{
		FString Out = DescribeBase(D);
		if (D.HearthLevel > 1) Out += FString::Printf(TEXT(" Needs a Hearth of level %d."), D.HearthLevel);
		if (D.Comfort > 0)
		{
			Out += FString::Printf(TEXT(" Comfort +%d (%s) under a roof within %.0f m of a bed: longer Rested."), D.Comfort, *D.ComfortGroup.ToString(),
				FWRTuning::Get().Num(TEXT("comfort.radius"), 1200.f) / 100.f);
		}
		return Out;
	}

	FString DescribeBase(const FWRPieceDef& D)
	{
		const FName S = D.Shape, K = D.Kind;
		// Pieces that say it themselves (pieces.json "note": every machine).
		if (!D.Note.IsEmpty() && (K == TEXT("machine") || D.Category == TEXT("machines")))
		{
			return D.HearthLevel > 1 ? FString::Printf(TEXT("%s Needs a Hearth of level %d (one of yours, anywhere)."), *D.Note, D.HearthLevel) : D.Note;
		}
		const FWRTierDef* TierDef = FWRBuildSets::Get().Tier(D.Tier);
		const FString MatName = TierDef ? TierDef->Name.ToLower() : D.Material.ToString();
		const FString Span = FString::Printf(TEXT(" Needs support: %s spans %d pieces from the ground."), *MatName, FWRBuildRules::SpanFor(D.Material));
		if (D.IsBeam())
		{
			const FString Base = D.Shape == TEXT("post") ? TEXT("A 3 m post: stands straight up from where you aim (aimed under a floor, its top meets it) and bears like a pillar.")
				: D.Shape == TEXT("brace") ? TEXT("A 45-degree brace: from a wall to a pillar or post it lets that wall reach one piece further.")
				: FString::Printf(TEXT("A %.0f m beam: starts where you aim (on a wall it runs out toward you) and slopes as you look; it holds what rests on it."), D.FreeLength / 100.f);
			return Base + FString::Printf(TEXT(" Each 2 m it reaches out costs a step of %s's span (%d)."), *MatName, FWRBuildRules::SpanFor(D.Material));
		}
		if (TierDef && TierDef->IsBiome() && S == TEXT("foundation")) return FString::Printf(TEXT("%s: the base for walls, floors and stairs, in %s. Its pieces pay upkeep in %s."), *TierDef->Name, *WRBiome::Name(TierDef->Biome), *ItemName(TierDef->Block));
		if (TierDef && TierDef->Id == TEXT("metal") && S == TEXT("foundation")) return TEXT("Steel on a stone footing: the base for walls, floors and stairs. Metal pieces pay upkeep in steel plate.");
		if (S == TEXT("foundation")) return TEXT("The base for walls, floors and stairs. Lines up with the foundations beside it.");
		if (S == TEXT("pillar")) return TEXT("Stands on a cell corner and carries what's stacked on it at no span cost.");
		if (S == TEXT("wall")) return TEXT("Stands on a cell edge: on a foundation, a floor or another wall.") + Span;
		if (S == TEXT("halfwall")) return TEXT("A waist-high wall on a cell edge.") + Span;
		if (S == TEXT("upperwall")) return TEXT("Fills the gap under a roof's high side.") + Span;
		if (S == TEXT("floor")) return TEXT("A floor, or the ceiling of the storey below.") + Span;
		if (S == TEXT("roof")) return TEXT("A sloped roof over a cell; R turns which way it rises.") + Span;
		if (S == TEXT("gable")) return TEXT("Closes a roof's open side; R flips which end is high.") + Span;
		if (S == TEXT("stairs")) return TEXT("Climbs one storey across a cell; the floor above must leave its opening.") + Span;
		if (S == TEXT("door") && D.bLockable) return TEXT("A doorway with a heavy door that takes a 4-digit code lock.");
		if (S == TEXT("door")) return TEXT("A doorway with a door: E opens and closes it.");
		if (S == TEXT("doorway")) return TEXT("A wall with an opening and no door, between rooms.");
		if (S == TEXT("window")) return TEXT("A wall with a window in it.") + Span;
		if (S == TEXT("palisade")) return TEXT("A tall log wall that stands on the ground on its own.");
		if (S == TEXT("gate")) return TEXT("A wide gate for a palisade: E opens it.");
		if (S == TEXT("tower")) return TEXT("A guard tower with a lookout platform on top.");
		if (K == TEXT("station")) return FString::Printf(TEXT("A crafting station (%s recipes). Its tier follows the Hearth in your claim."), *D.Name.ToLower());
		if (K == TEXT("hearth")) return TEXT("Goes inside your own land claim, one per claim. E on it: feed it major bosses' cores to raise every station's tier.");
		if (K == TEXT("totem")) return TEXT("Claims the land around it: only you and your clan build there. Stock it with wood and stone for upkeep.");
		if (K == TEXT("chest")) return TEXT("Stores what doesn't fit in your bag. Only you and your clan can open it.");
		if (K == TEXT("bed") && D.Id == TEXT("bedroll")) return TEXT("Where you wake up after you die (used up when you do). E: sleep 10 s for 10 min of Rested.");
		if (K == TEXT("bed")) return TEXT("Where you wake up after you die. E: sleep 10 s for Rested, longer in a furnished room under a roof.");
		if (K == TEXT("light")) return FString::Printf(TEXT("Lights %.0f m around it at night and in caves (the dark-hunters lose their edge), and keeps corruption from building there."),
			FWRTuning::Get().Num(FString::Printf(TEXT("lights.%s.radius"), *D.Id.ToString()), 600.f) / 100.f);
		if (D.Plot == TEXT("ashpit")) return TEXT("A round bed of black ash behind a crescent of stacked basalt (volcanic slopes only). Ember grapes grow only here; fire peppers too. 9 seeds a planting.");
		if (K == TEXT("crop")) return TEXT("Plant 9 seeds of a crop of this land (E) and harvest them all when ripe. Within 8 m of water, a well or a running channel it grows a third faster; compost or bone meal (E) adds a quarter.");
		if (K == TEXT("pen")) return TEXT("Keep up to 4 tamed farm animals inside. Fill the trough with what they eat (E): each makes its own products onto the shelf by the gate, and two of a kind with feed to spare raise young.");
		if (K == TEXT("hive")) return TEXT("Tell a tamed Hiveback to stay at it: honey and wax while crops or flowers grow within 40 m, and crops within 20 m grow faster.");
		if (K == TEXT("trap")) return TEXT("Set in water at least 50 cm deep: catches a common fish of these waters every 20 min, up to 6.");
		if (K == TEXT("saltpan")) return TEXT("Lay it on the upper beach by the sea: the sun dries 1 salt every 10 min of daylight, for salting meat and fish.");
		if (K == TEXT("well")) return TEXT("Groundwater: crop plots within 8 m are watered, and irrigation channels laid end to end from it carry the water on.");
		if (K == TEXT("channel")) return TEXT("A stone trough 4 m long. Lay them end to end from the sea's edge or a well: water runs along (never uphill) and waters plots within 8 m.");
		if (D.bGlass) return TEXT("Glazing: daylight comes through. A crop plot under a glass roof with walls around it is a greenhouse and grows any land's crops.") + Span;
		if (D.Cold > 0.f) return TEXT("A cold chest: food in it keeps five times as long while it has an ice block burning (one every 4 h), and needs none in the tundra.");
		if (!D.Trophy.IsNone()) return TEXT("Mounts the legendary fish you caught on an oak board. Counts as a trophy for comfort.");
		if (D.Station == TEXT("campfire")) return TEXT("Roasts meat, fish and vegetables, and lights 10 m around it. Learn Camp chef to cook any dish on it.");
		if (D.Station == TEXT("cooking_pot")) return TEXT("Discovery cooking: put 1 to 4 ingredients in and see what they make. Each dish you find joins your list for one-click cooking.");
		if (D.Station == TEXT("oven")) return TEXT("Bakes bread, pies and cakes: find them by putting ingredients in, like the cooking pot.");
		if (D.Station == TEXT("smokehouse")) return TEXT("Smokes meat and fish ten at a time over a wood fire: smoked food keeps two days.");
		if (D.Station == TEXT("salting_barrel")) return TEXT("Packs meat and fish in salt: salted food keeps a day.");
		if (D.Station == TEXT("drying_rack")) return TEXT("Dries strips of meat, fish and fruit in the open air: they keep three days.");
		if (D.Station == TEXT("compost_bin")) return TEXT("Turns spoiled food and fish scraps into compost for your crops (and worms for bait).");
		if (!D.Note.IsEmpty()) return D.Note;
		if (D.Needs == TEXT("vent")) return TEXT("A stone bath fed by hot water: it only goes on a volcanic vent (lava within 8 m) or a hot spring.");
		return TEXT("Decoration. Places freely, no grid.");
	}

	// ---------------------------------------------------------------- piece pictures

	/** A little isometric drawing of a piece from blocks (sizes from AWRBuildPiece::ApplyLook), for the cards. */
	class SPieceArt : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SPieceArt) : _Size(FVector2D(120.f, 72.f)) {}
			SLATE_ARGUMENT(FName, PieceId)
			SLATE_ARGUMENT(FVector2D, Size)
		SLATE_END_ARGS()

		struct FBlock { FVector Size; FVector Centre; float Pitch = 0.f; FLinearColor Color; FQuat Rot = FQuat::Identity; bool bFull = false; };

		void Construct(const FArguments& InArgs)
		{
			Size = InArgs._Size;
			if (const FWRPieceDef* D = FWRBuildRegistry::Get().Find(InArgs._PieceId)) Blocks = BlocksFor(*D);
		}
		virtual FVector2D ComputeDesiredSize(float) const override { return Size; }

		static TArray<FBlock> BlocksFor(const FWRPieceDef& D)
		{
			const auto C = [](uint8 R, uint8 G, uint8 B) { return FLinearColor(FColor(R, G, B)); };
			const FLinearColor Wood = C(0xA8, 0x74, 0x3F), Stone = C(0x8B, 0x8F, 0x94), Dark = C(0x6E, 0x45, 0x24), Cloth = C(0xC9, 0xB4, 0x8A);
			const FLinearColor Red = C(0x9A, 0x2E, 0x22), Ember = C(0xEC, 0x7A, 0x34), Soil = C(0x4A, 0x30, 0x20), Green = C(0x5F, 0x9E, 0x3E);
			FLinearColor M = D.Material == TEXT("stone") ? Stone : Wood;
			if (!D.Tier.IsNone()) M = FWRBuildLook::TierCardColor(D.Tier);
			const FName S = D.Shape, K = D.Kind;
			TArray<FBlock> B;
			// Modelled furniture and machines draw their own blocks; a beam is one bar along its length.
			if (!D.Arch.IsNone() || D.IsBeam())
			{
				for (const FWRLookBlock& L : D.IsBeam() ? FWRBuildLook::TierBlocks(D, FTransform(FRotator(D.Shape == TEXT("post") ? 90.f : D.Shape == TEXT("brace") ? 45.f : 0.f, 0.f, 0.f), FVector(-D.FreeLength * 0.4f, 0.f, 0.f)))
					: FWRBuildLook::DecorBlocks(D, FTransform::Identity))
				{
					if (L.Size.GetMin() < 1.f) continue;
					const FLinearColor Lin = L.Mat == EWRLookMat::Tinted ? L.Color : L.Mat == EWRLookMat::Wood ? Wood : Stone;
					const FLinearColor Col = L.Mat == EWRLookMat::Tinted ? FLinearColor(FMath::Pow(Lin.R, 1.f / 2.2f), FMath::Pow(Lin.G, 1.f / 2.2f), FMath::Pow(Lin.B, 1.f / 2.2f)) : Lin;
					B.Add({ L.Size, L.Centre, 0.f, Col * FMath::Clamp(L.Dim, 0.3f, 1.2f), L.Rot.Quaternion(), true });
				}
				if (B.Num() > 0) return B;
			}
			// Farm and kitchen pieces: their own modelled blocks (WRBuildLook), coloured by what each is made of.
			if (FWRFarm::IsPieceLive(D) && (D.Category == TEXT("farm") || D.Category == TEXT("kitchen") || D.bGlass || !D.Trophy.IsNone()))
			{
				const FLinearColor ClothCol = FWRBuildLook::ClothColor(D);
				for (const FWRLookBlock& L : FWRBuildLook::Blocks(D, FTransform::Identity))
				{
					if (L.Mesh != EWRLookMesh::Cube && L.Size.Z < 1.f) continue;
					const FLinearColor Base = L.Mat == EWRLookMat::Wood ? Wood : L.Mat == EWRLookMat::Stone ? Stone : L.Mat == EWRLookMat::Trim ? Cloth
						: FLinearColor(FMath::Pow(ClothCol.R, 1.f / 2.2f), FMath::Pow(ClothCol.G, 1.f / 2.2f), FMath::Pow(ClothCol.B, 1.f / 2.2f));
					B.Add({ L.Size, L.Centre, 0.f, Base * FMath::Clamp(L.Dim, 0.15f, 1.3f), L.Rot.Quaternion(), true });
				}
				if (D.Kind == TEXT("crop")) for (int32 i = 0; i < 9; ++i) B.Add({ FVector(30, 30, 50), FVector(-110 + (i % 3) * 110, -110 + (i / 3) * 110, 40), 0.f, Green });
				if (B.Num() > 0) return B;
			}
			const auto Add = [&B](FVector Sz, FVector Ce, const FLinearColor& Col, float Pitch = 0.f) { B.Add({ Sz, Ce, Pitch, Col }); };
			const auto Frame = [&](float Len, float Opening, float Height, bool bLeaf)
			{
				const float Side = (Len - Opening) * 0.5f;
				Add(FVector(Side, 20, Height), FVector(-Len * 0.5f + Side * 0.5f, 0, Height * 0.5f), M);
				Add(FVector(Side, 20, Height), FVector(Len * 0.5f - Side * 0.5f, 0, Height * 0.5f), M);
				Add(FVector(Opening, 20, Height - 240), FVector(0, 0, 240 + (Height - 240) * 0.5f), M);
				if (bLeaf) Add(FVector(Opening, 10, 240), FVector(0, 0, 120), M * 0.7f);
			};
			if (S == TEXT("foundation")) Add(FVector(400, 400, 80), FVector(0, 0, 40), M);
			else if (S == TEXT("wall")) Add(FVector(420, 20, 300), FVector(0, 0, 150), M);
			else if (S == TEXT("halfwall")) Add(FVector(420, 20, 150), FVector(0, 0, 75), M);
			else if (S == TEXT("upperwall")) Add(FVector(420, 20, 210), FVector(0, 0, 105), M);
			else if (S == TEXT("floor")) Add(FVector(400, 400, 20), FVector(0, 0, 10), M);
			else if (S == TEXT("roof"))
			{
				const float Slope = FMath::Atan2(200.f, 400.f);
				Add(FVector(450.f / FMath::Cos(Slope), 420, 15), FVector(-15, 0, 100), M, -FMath::RadiansToDegrees(Slope));
			}
			else if (S == TEXT("gable"))
			{
				// The triangle as steps.
				for (int32 i = 0; i < 6; ++i) Add(FVector(420.f - i * 70.f, 20, 35), FVector(i * 35.f, 0, 17.5f + i * 35.f), M);
			}
			else if (S == TEXT("pillar")) Add(FVector(40, 40, 300), FVector(0, 0, 150), M);
			else if (S == TEXT("stairs")) { for (int32 k = 1; k <= 8; ++k) Add(FVector(50, 200, 37.5f * k), FVector(-225 + 50 * k, 0, 18.75f * k), M); }
			else if (S == TEXT("window"))
			{
				Add(FVector(420, 20, 100), FVector(0, 0, 50), M);
				Add(FVector(420, 20, 80), FVector(0, 0, 260), M);
				Add(FVector(130, 20, 120), FVector(-145, 0, 160), M);
				Add(FVector(130, 20, 120), FVector(145, 0, 160), M);
			}
			else if (S == TEXT("door")) Frame(420, 140, 300, true);
			else if (S == TEXT("doorway")) Frame(420, 140, 300, false);
			else if (S == TEXT("gate")) Frame(440, 300, 400, true);
			else if (S == TEXT("palisade")) { for (int32 i = 0; i < 6; ++i) Add(FVector(70, 40, 380 + (i % 2) * 30), FVector(-185 + i * 74, 0, 190 + (i % 2) * 15), M); }
			else if (S == TEXT("tower"))
			{
				Add(FVector(200, 200, 500), FVector(0, 0, 250), M);
				Add(FVector(400, 400, 20), FVector(0, 0, 510), M * 0.85f);
			}
			else if (K == TEXT("chest")) { Add(FVector(100, 60, 50), FVector(0, 0, 25), Wood); Add(FVector(104, 64, 12), FVector(0, 0, 56), Dark); }
			else if (K == TEXT("bed"))
			{
				if (D.Id == TEXT("bedroll")) Add(FVector(200, 80, 15), FVector(0, 0, 8), Cloth);
				else { Add(FVector(220, 100, 35), FVector(0, 0, 18), Wood); Add(FVector(200, 90, 15), FVector(5, 0, 43), Cloth); }
			}
			else if (K == TEXT("light"))
			{
				if (D.Id == TEXT("brazier")) { Add(FVector(60, 60, 70), FVector(0, 0, 35), Stone); Add(FVector(40, 40, 25), FVector(0, 0, 82), Ember); }
				else { Add(FVector(12, 12, 150), FVector(0, 0, 75), Dark); Add(FVector(20, 20, 26), FVector(0, 0, 160), Ember); }
			}
			else if (K == TEXT("crop"))
			{
				Add(FVector(400, 400, 30), FVector(0, 0, 15), Soil);
				for (int32 i = 0; i < 4; ++i) Add(FVector(50, 50, 40), FVector(-110 + (i % 2) * 220, -110 + (i / 2) * 220, 50), Green);
			}
			else if (K == TEXT("pen"))
			{
				Add(FVector(800, 20, 120), FVector(0, -400, 60), Wood);
				Add(FVector(20, 800, 120), FVector(-400, 0, 60), Wood);
				Add(FVector(20, 800, 120), FVector(400, 0, 60), Wood);
				Add(FVector(800, 20, 120), FVector(0, 400, 60), Wood);
			}
			else if (K == TEXT("station"))
			{
				const bool bForge = D.Station == TEXT("forge");
				Add(FVector(120, 80, 80), FVector(0, 0, 40), bForge || D.Station == TEXT("armorer") ? Stone : Wood);
				Add(FVector(126, 86, 12), FVector(0, 0, 86), bForge ? Ember : Dark);
			}
			else if (K == TEXT("hearth")) { Add(FVector(150, 150, 60), FVector(0, 0, 30), Stone); Add(FVector(80, 80, 30), FVector(0, 0, 75), Ember); }
			else if (K == TEXT("totem")) { Add(FVector(40, 40, 250), FVector(0, 0, 125), Wood); Add(FVector(100, 24, 30), FVector(0, 0, 215), Dark); }
			else if (K == TEXT("bone_altar"))
			{
				// The bone altar: its stones and slab, bones in courses on it, the soulstone's green.
				const FLinearColor Bone = C(0xD6, 0xCC, 0xB6), Soul = C(0x9F, 0xE3, 0xC0);
				for (const float X : { -70.f, 70.f }) Add(FVector(60, 100, 70), FVector(X, 0, 35), Stone);
				Add(FVector(210, 124, 20), FVector(0, 0, 80), Stone);
				Add(FVector(160, 60, 18), FVector(0, 26, 100), Bone);
				Add(FVector(14, 14, 26), FVector(0, -22, 104), Soul);
			}
			else if (K == TEXT("mirror"))
			{
				// The Sun mirror: its drum, the yoke's arms, the bronze dish standing between them.
				const FLinearColor Bronze = C(0xC8, 0x94, 0x48);
				Add(FVector(120, 120, 90), FVector(0, 0, 45), Stone);
				for (const float Y : { -165.f, 165.f }) Add(FVector(16, 16, 240), FVector(0, Y, 210), Dark);
				Add(FVector(20, 300, 300), FVector(0, 0, 350), Bronze);
			}
			else if (D.Id == TEXT("table"))
			{
				Add(FVector(150, 90, 10), FVector(0, 0, 75), Wood);
				for (int32 i = 0; i < 4; ++i) Add(FVector(10, 10, 70), FVector(i % 2 ? 65 : -65, i / 2 ? 35 : -35, 35), Dark);
			}
			else if (D.Id == TEXT("chair"))
			{
				Add(FVector(50, 50, 8), FVector(0, 0, 45), Wood);
				Add(FVector(8, 50, 50), FVector(-21, 0, 74), Wood);
				for (int32 i = 0; i < 4; ++i) Add(FVector(6, 6, 42), FVector(i % 2 ? 20 : -20, i / 2 ? 20 : -20, 21), Dark);
			}
			else if (D.Id == TEXT("rug")) Add(FVector(200, 150, 4), FVector(0, 0, 2), Red);
			else if (D.Id == TEXT("banner")) { Add(FVector(8, 8, 250), FVector(0, 0, 125), Dark); Add(FVector(6, 70, 150), FVector(5, 0, 160), Red); }
			else Add(FVector(80, 20, 80), FVector(0, 0, 40), Wood);
			return B;
		}

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
		{
			if (Blocks.Num() == 0) return Layer;
			// A camera from the front-right corner, 30 degrees up: right, up and toward-the-viewer axes.
			const FVector V = FVector(0.612f, 0.612f, 0.5f).GetSafeNormal();
			const FVector R(-0.7071f, 0.7071f, 0.f);
			const FVector Up = FVector::CrossProduct(V, R).GetSafeNormal() * -1.f;
			const FVector Light = FVector(0.5f, 0.2f, 1.f).GetSafeNormal();
			struct FFace { FVector P[4]; FVector N; float Depth; FLinearColor Color; };
			TArray<FFace> Faces;
			FBox2D Bounds(ForceInit);
			static const int32 Quads[6][4] = { { 0, 1, 3, 2 }, { 4, 6, 7, 5 }, { 0, 4, 5, 1 }, { 2, 3, 7, 6 }, { 0, 2, 6, 4 }, { 1, 5, 7, 3 } };
			static const FVector Normals[6] = { FVector(-1, 0, 0), FVector(1, 0, 0), FVector(0, -1, 0), FVector(0, 1, 0), FVector(0, 0, -1), FVector(0, 0, 1) };
			for (const FBlock& B : Blocks)
			{
				const FQuat Rot = B.bFull ? B.Rot : FRotator(B.Pitch, 0.f, 0.f).Quaternion();
				FVector Corner[8];
				for (int32 i = 0; i < 8; ++i)
				{
					const FVector Local((i & 4 ? 0.5f : -0.5f) * B.Size.X, (i & 2 ? 0.5f : -0.5f) * B.Size.Y, (i & 1 ? 0.5f : -0.5f) * B.Size.Z);
					Corner[i] = B.Centre + Rot.RotateVector(Local);
					Bounds += FVector2D(FVector::DotProduct(Corner[i], R), -FVector::DotProduct(Corner[i], Up));
				}
				for (int32 f = 0; f < 6; ++f)
				{
					const FVector N = Rot.RotateVector(Normals[f]);
					if (FVector::DotProduct(N, V) <= 0.01f) continue;
					FFace Face;
					FVector Mid = FVector::ZeroVector;
					for (int32 k = 0; k < 4; ++k) { Face.P[k] = Corner[Quads[f][k]]; Mid += Face.P[k] * 0.25f; }
					Face.N = N;
					Face.Depth = FVector::DotProduct(Mid, V);
					const float Shade = 0.55f + 0.45f * FMath::Max(0.f, FVector::DotProduct(N, Light));
					Face.Color = FLinearColor(B.Color.R * Shade, B.Color.G * Shade, B.Color.B * Shade, 1.f);
					Faces.Add(Face);
				}
			}
			Faces.Sort([](const FFace& A, const FFace& B) { return A.Depth < B.Depth; });
			const FVector2D S = Geo.GetLocalSize();
			const FVector2D Ext = Bounds.GetSize();
			const float Scale = FMath::Min(S.X * 0.9f / FMath::Max(1.f, Ext.X), S.Y * 0.82f / FMath::Max(1.f, Ext.Y));
			const FVector2D Origin = FVector2D(S.X * 0.5f, S.Y * 0.46f) - Bounds.GetCenter() * Scale;
			const auto Project = [&](const FVector& P) { return Origin + FVector2D(FVector::DotProduct(P, R), -FVector::DotProduct(P, Up)) * Scale; };

			// The shadow it casts, then each face back to front with a dark edge.
			const FVector2D ShadowSize(Ext.X * Scale * 0.86f, FMath::Max(6.f, S.Y * 0.16f));
			WRUI::DrawBox(Out, Layer, Geo.ToPaintGeometry(ShadowSize, FSlateLayoutTransform(FVector2D((S.X - ShadowSize.X) * 0.5f, Origin.Y + Bounds.Max.Y * Scale - ShadowSize.Y * 0.85f))),
				WRUI::Box(FLinearColor(0.f, 0.f, 0.f, 0.35f), ShadowSize.Y * 0.5f));
			const FSlateResourceHandle Handle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*WRUI::White());
			const FSlateRenderTransform& Xf = Geo.GetAccumulatedRenderTransform();
			int32 L = Layer + 1;
			for (const FFace& F : Faces)
			{
				TArray<FSlateVertex> Verts;
				TArray<FVector2D> Edge;
				const FColor Col = F.Color.ToFColor(true);
				for (int32 k = 0; k < 4; ++k)
				{
					const FVector2D P = Project(F.P[k]);
					Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Xf, FVector2f(P), FVector2f(0.f, 0.f), Col));
					Edge.Add(P);
				}
				const FVector2D Closing = Edge[0];   // (not Edge[0] itself: Add may reallocate under it)
				Edge.Add(Closing);
				const TArray<SlateIndex> Index = { 0, 1, 2, 0, 2, 3 };
				FSlateDrawElement::MakeCustomVerts(Out, L, Handle, Verts, Index, nullptr, 0, 0);
				FSlateDrawElement::MakeLines(Out, L + 1, Geo.ToPaintGeometry(), Edge, ESlateDrawEffect::None, FLinearColor(0.03f, 0.02f, 0.01f, 0.75f), true, 1.f);
				L += 2;
			}
			return L;
		}

	private:
		FVector2D Size;
		TArray<FBlock> Blocks;
	};

	/** Small drawn marks: a filled disc with a check or a cross (the ghost chip), the hammer, the claim flag. */
	class SMark : public SLeafWidget
	{
	public:
		enum class EKind : uint8 { Yes, No, Hammer, HammerRed, Flag };
		SLATE_BEGIN_ARGS(SMark) : _Kind(EKind::Yes), _Size(22.f), _Color(WRUI::Good) {}
			SLATE_ATTRIBUTE(EKind, Kind)
			SLATE_ARGUMENT(float, Size)
			SLATE_ATTRIBUTE(FLinearColor, Color)
		SLATE_END_ARGS()
		void Construct(const FArguments& InArgs) { Kind = InArgs._Kind; Size = InArgs._Size; Color = InArgs._Color; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Size, Size); }
		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
		{
			const float K = Geo.GetLocalSize().X / 24.f;
			const auto P = [K](float X, float Y) { return FVector2D(X * K, Y * K); };
			const auto Line = [&](TArray<FVector2D> Pts, const FLinearColor& C, float W, int32 L) { FSlateDrawElement::MakeLines(Out, L, Geo.ToPaintGeometry(), Pts, ESlateDrawEffect::None, C, true, W * K); };
			const auto Fill = [&](TArray<FVector2D> Pts, const FLinearColor& C, int32 L)
			{
				const FSlateResourceHandle Handle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*WRUI::White());
				TArray<FSlateVertex> Verts;
				TArray<SlateIndex> Index;
				for (const FVector2D& X : Pts) Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Geo.GetAccumulatedRenderTransform(), FVector2f(X), FVector2f(0.f, 0.f), C.ToFColor(true)));
				for (int32 i = 1; i + 1 < Pts.Num(); ++i) Index.Append({ 0, SlateIndex(i), SlateIndex(i + 1) });
				FSlateDrawElement::MakeCustomVerts(Out, L, Handle, Verts, Index, nullptr, 0, 0);
				TArray<FVector2D> Edge = Pts;
				Edge.Add(Pts[0]);
				Line(Edge, FLinearColor(0.08f, 0.05f, 0.03f), 1.2f, L + 1);
			};
			switch (Kind.Get())
			{
			case EKind::Yes:
				WRUI::DrawBox(Out, Layer, Geo.ToPaintGeometry(P(20, 20), FSlateLayoutTransform(P(2, 2))), WRUI::Box(FLinearColor(FColor(0x4F, 0x8F, 0x3A)), 10.f * K, FLinearColor(FColor(0x0F, 0x1A, 0x0A)), 1.4f * K));
				Line({ P(7.5f, 12.3f), P(10.5f, 15.3f), P(16.5f, 9) }, FLinearColor::White, 2.4f, Layer + 1);
				break;
			case EKind::No:
				WRUI::DrawBox(Out, Layer, Geo.ToPaintGeometry(P(20, 20), FSlateLayoutTransform(P(2, 2))), WRUI::Box(FLinearColor(FColor(0xC8, 0x40, 0x2C)), 10.f * K, FLinearColor(FColor(0x2A, 0x0D, 0x0A)), 1.4f * K));
				Line({ P(8.2f, 8.2f), P(15.8f, 15.8f) }, FLinearColor::White, 2.4f, Layer + 1);
				Line({ P(15.8f, 8.2f), P(8.2f, 15.8f) }, FLinearColor::White, 2.4f, Layer + 1);
				break;
			case EKind::Hammer:
			case EKind::HammerRed:
				Line({ P(4, 20), P(11.5f, 12.5f) }, FLinearColor(FColor(0xC9, 0xA2, 0x7A)), 2.6f, Layer);
				Fill({ P(7.5f, 8), P(11, 4.5f), P(19.5f, 13), P(16, 16.5f) }, Kind.Get() == EKind::Hammer ? WRUI::Brass : WRUI::Bad, Layer + 1);
				break;
			case EKind::Flag:
				Line({ P(7, 22), P(7, 3) }, WRUI::Ink, 2.f, Layer);
				Fill({ P(7.5f, 4), P(18.5f, 4), P(15.5f, 8.5f), P(18.5f, 13), P(7.5f, 13) }, Color.Get(), Layer + 1);
				break;
			}
			return Layer + 3;
		}
	private:
		TAttribute<EKind> Kind;
		float Size = 22.f;
		TAttribute<FLinearColor> Color;
	};
}

// The screen itself, in the same namespace (a using-directive would leak into the unity file).
namespace WRBuildUI
{
class SWRBuildBar : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SWRBuildBar) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AWRPlayerController>, PC)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		PC = InArgs._PC;
		// Survival while you have no claim; after that the tab you used last (cookpass-building 3.2).
		Tab = WRBuildBar::OpeningTab(PC.Get());
		if (const FWRPieceDef* D = PC.IsValid() ? FWRBuildRegistry::Get().Find(PC->GetPlacingPiece()) : nullptr)
		{
			if (!InTabId(*D, Tab)) Tab = TabOf(*D);
			Picked = D->Id;
			ShowPicked();
		}
		if (PC.IsValid()) PC->SetBuildTab(Tab);
		ChildSlot
		[
			SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 20.f * U, 0.f, 0.f)[Banner()]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 20.f * U, 24.f * U, 0.f)[ClaimStatus()]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)[GhostChip()]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 24.f * U, (24.f + BarHeight + 14.f) * U)[KeysPanel()]
			+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom).Padding(BarLeft * U, 0.f, 24.f * U, 24.f * U)[Bar()]
		];
		Rebuild();
	}

	virtual void Tick(const FGeometry& Geo, const double Time, const float Delta) override
	{
		SCompoundWidget::Tick(Geo, Time, Delta);
		LocalSize = Geo.GetLocalSize();
		if (!PC.IsValid()) return;
		// While placing, the bar follows the piece in hand.
		if (const FWRPieceDef* D = FWRBuildRegistry::Get().Find(PC->GetPlacingPiece()); D && D->Id != Picked)
		{
			// (A piece picked on the Survival tab stays there; the pad's D-pad up moves the controller's tab.)
			Picked = D->Id;
			const FName Want = InTabId(*D, PC->GetBuildTab()) ? PC->GetBuildTab() : InTabId(*D, Tab) ? Tab : TabOf(*D);
			if (Want != Tab) SetTab(Want);
			ShowPicked();
			bDirty = true;
		}
		else if (PC->GetBuildTab() != Tab && !PC->GetBuildTab().IsNone())
		{
			Tab = PC->GetBuildTab();
			Page = 0;
			bDirty = true;
		}
		const uint32 Hash = BagHash();
		if (bDirty || Hash != LastHash)
		{
			LastHash = Hash;
			bDirty = false;
			Rebuild();
			WRUI::MeasureNow(*this, Geo.Scale);   // (this is inside Slate's paint: see MeasureNow)
		}
	}

private:
	TWeakObjectPtr<AWRPlayerController> PC;
	FName Tab = TEXT("foundations");
	FName Picked;
	FName Hovered;
	/** The card row's page in the open tab (PerPage cards each). */
	int32 Page = 0;
	TSharedPtr<SHorizontalBox> TabStrip;
	TSharedPtr<SHorizontalBox> Cards;
	TSharedPtr<SBox> Details;
	TSharedPtr<SWidget> Chip;
	TSharedPtr<SButton> DemolishBtn;
	FVector2D LocalSize = FVector2D(1920.f, 1080.f);
	bool bDirty = false;
	uint32 LastHash = 0;

	// ---------------------------------------------------------------- state

	const UWRInventoryComponent* Inv() const
	{
		const AWRPlayerState* PS = PC.IsValid() ? PC->GetPlayerState<AWRPlayerState>() : nullptr;
		return PS ? PS->GetInventory() : nullptr;
	}
	/** What the bag can pay with (planks pay for wood one for one). */
	int32 Have(FName Item) const { return FWRMachines::CanPay(Inv(), Item) + InChests(Item); }
	/** What your chests near you in your claim hold toward a cost (building from storage, cookpass-building 3.2). */
	int32 InChests(FName Item) const
	{
		const APawn* P = PC.IsValid() ? PC->GetPawn() : nullptr;
		return P ? WRBuildStock::InChests(P->GetWorld(), Me(), P->GetActorLocation(), Item) : 0;
	}
	void SetTab(FName Id)
	{
		Tab = Id;
		if (PC.IsValid()) PC->SetBuildTab(Id);
		WRBuildBar::RememberTab(Id);
	}
	FString Me() const { const AWRPlayerState* PS = PC.IsValid() ? PC->GetPlayerState<AWRPlayerState>() : nullptr; return PS ? PS->GetPlayerName() : FString(); }

	uint32 BagHash() const
	{
		uint32 H = HashCombine(GetTypeHash(PC.IsValid() && PC->IsPlacing()), GetTypeHash(PC.IsValid() ? PC->GetPlacingPiece() : FName()));
		if (const UWRInventoryComponent* I = Inv())
		{
			for (const FWRItemStack& S : I->GetSlots()) H = HashCombine(H, HashCombine(GetTypeHash(S.ItemId), GetTypeHash(S.Count)));
		}
		// The chests that pay too (a clanmate filling one changes the cards).
		if (const APawn* P = PC.IsValid() ? PC->GetPawn() : nullptr)
		{
			const float Reach = WRTune(TEXT("building.storageReachCm"), 2000.f);
			for (TActorIterator<AWRBuildPiece> It(P->GetWorld()); It; ++It)
			{
				const FWRPieceDef* D = It->GetDef();
				if (!D || D->Kind != TEXT("chest") || It->bGhost || FVector::DistSquared(It->GetActorLocation(), P->GetActorLocation()) > Reach * Reach) continue;
				for (const FWRItemStack& S : It->Storage) H = HashCombine(H, HashCombine(GetTypeHash(S.ItemId), GetTypeHash(S.Count)));
			}
		}
		return H;
	}

	/** What a piece costs you: the server's price (the Thrifty perk makes building cheaper). */
	TArray<TPair<FName, int32>> CostOf(const FWRPieceDef& D) const
	{
		const bool bMachine = D.Kind == TEXT("station") || D.Kind == TEXT("machine") || D.bLockable;   // Tinkerer (engineering perk)
		const float Mult = FMath::Max(0.1f, 1.f + UWRLifeSkillsComponent::StatFor(PC.Get(), TEXT("buildCost"))
			+ (bMachine ? UWRLifeSkillsComponent::StatFor(PC.Get(), TEXT("machineCost")) : 0.f)
			+ (FWRBuildSets::IsHighTier(D) ? UWRLifeSkillsComponent::StatFor(PC.Get(), TEXT("highTierCost")) : 0.f));
		TArray<TPair<FName, int32>> Out;
		for (const TPair<FName, int32>& C : D.Cost) Out.Add({ C.Key, FMath::Max(1, FMath::CeilToInt(C.Value * Mult)) });
		return Out;
	}
	/** The open tab's pieces (PiecesInTab). */
	TArray<const FWRPieceDef*> InTab() const { return PiecesInTab(Tab); }
	int32 Pages() const { return FMath::Max(1, FMath::DivideAndRoundUp(InTab().Num(), PerPage)); }
	/** Turn the card row to the page holding the picked piece. */
	void ShowPicked()
	{
		const int32 i = InTab().IndexOfByPredicate([this](const FWRPieceDef* D) { return D->Id == Picked; });
		if (i != INDEX_NONE) Page = i / PerPage;
	}
	/** Another page of cards (Delta -1 back, +1 on); false when there's none that way. */
	bool TurnPage(int32 Delta)
	{
		const int32 To = FMath::Clamp(Page + Delta, 0, Pages() - 1);
		if (To == Page) return false;
		Page = To;
		Hovered = NAME_None;
		bDirty = true;
		return true;
	}
	int32 Affordable(const FWRPieceDef& D) const
	{
		int32 N = 999;
		for (const TPair<FName, int32>& C : CostOf(D)) N = FMath::Min(N, Have(C.Key) / FMath::Max(1, C.Value));
		return N;
	}
	const FWRPieceDef* Shown() const
	{
		const FWRBuildRegistry& Reg = FWRBuildRegistry::Get();
		if (PC.IsValid() && PC->IsPlacing() && Reg.Find(PC->GetPlacingPiece())) return Reg.Find(PC->GetPlacingPiece());
		if (const FWRPieceDef* H = Reg.Find(Hovered)) return H;
		if (const FWRPieceDef* P = Reg.Find(Picked); P && TabOf(*P) == Tab) return P;
		const TArray<const FWRPieceDef*> Pieces = InTab();
		return Pieces.Num() > 0 ? Pieces[0] : nullptr;
	}
	FKey KeyOf(const TCHAR* Action) const { return FWRKeyBindings::Get().Key(FName(Action)); }

	/** The build ghost the controller moves around (local only). */
	const AWRBuildPiece* Ghost() const
	{
		if (!PC.IsValid() || !PC->IsPlacing()) return nullptr;
		for (TActorIterator<AWRBuildPiece> It(PC->GetWorld()); It; ++It)
		{
			if (It->bGhost) return *It;
		}
		return nullptr;
	}
	const AWRClaimTotem* ClaimHere() const
	{
		const APawn* P = PC.IsValid() ? PC->GetPawn() : nullptr;
		return P ? AWRClaimTotem::FindAt(P->GetWorld(), P->GetActorLocation()) : nullptr;
	}

	// ---------------------------------------------------------------- building

	void Rebuild()
	{
		TabStrip->ClearChildren();
		for (const FTab& T : Tabs())
		{
			if (!FWRBuildRegistry::Get().All().ContainsByPredicate([&T](const FWRPieceDef& D) { return InTabId(D, T.Id); })) continue;
			const FName Id = T.Id;
			const bool bOn = Tab == Id;
			TabStrip->AddSlot().AutoWidth().VAlign(VAlign_Fill)
			[
				SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(0.f).Cursor(EMouseCursor::Hand)
				.OnClicked_Lambda([this, Id]() { if (Tab != Id) Page = 0; SetTab(Id); Hovered = NAME_None; bDirty = true; return FReply::Handled(); })
				[
					SNew(SBox).HeightOverride(44.f * U)   // the strip's height (the scale box sizes the strip by what it holds)
					[
						SNew(SOverlay)
						+ SOverlay::Slot().VAlign(VAlign_Center).Padding(FMargin(8.f * U, 0.f))[WRUI::Text(T.Name, WRUI::Title(12), bOn ? WRUI::Ink : WRUI::Ink3, bOn)]
						+ SOverlay::Slot().VAlign(VAlign_Bottom).Padding(FMargin(8.f * U, 0.f, 8.f * U, 4.f * U))
						[
							SNew(SBox).HeightOverride(2.f).Visibility(bOn ? EVisibility::HitTestInvisible : EVisibility::Collapsed)[SNew(SImage).Image(WRUI::White()).ColorAndOpacity(WRUI::Brass)]
						]
					]
				]
			];
		}
		Cards->ClearChildren();
		const TArray<const FWRPieceDef*> Pieces = InTab();
		Page = FMath::Clamp(Page, 0, Pages() - 1);
		for (int32 i = Page * PerPage; i < FMath::Min(Pieces.Num(), (Page + 1) * PerPage); ++i)
		{
			Cards->AddSlot().AutoWidth().Padding(Cards->GetChildren()->Num() == 0 ? 0.f : 12.f * U, 0.f, 0.f, 0.f)[Card(*Pieces[i])];
		}
		Details->SetContent(BuildDetails());
	}

	TSharedRef<SWidget> Bar()
	{
		return SNew(SBox).HeightOverride(BarHeight * U)
		[
			SNew(SWRPanel).Kind(EWRPanel::Stone).Rivets(true).BrassTrim(true).Padding(FMargin(16.f * U, 12.f * U, 16.f * U, 14.f * U))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f * U)
				[
					SNew(SBox).HeightOverride(44.f * U)
					[
						SNew(SWRPanel).Kind(EWRPanel::Inset).Padding(FMargin(8.f * U, 0.f))
						[
							SNew(SHorizontalBox)
							// Shrinks to fit (never grows): eleven tabs are wider than the strip on a 16:10 screen.
							+ SHorizontalBox::Slot().FillWidth(1.f)
							[
								SNew(SFitWidth)[SAssignNew(TabStrip, SHorizontalBox)]
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4.f * U, 0.f)[SNew(SBox).WidthOverride(1.f).HeightOverride(24.f * U)[SNew(SImage).Image(WRUI::White()).ColorAndOpacity(WRUI::Brass2)]]
							+ SHorizontalBox::Slot().AutoWidth()[DemolishButton()]
						]
					]
				]
				+ SVerticalBox::Slot().FillHeight(1.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SBox).WidthOverride((PerPage * 200.f + (PerPage - 1) * 12.f) * U)
						[
							CardRow()
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).Padding(12.f * U, 0.f, 0.f, 0.f)
					[
						SNew(SWRPanel).Kind(EWRPanel::Inset).Padding(FMargin(18.f * U, 11.f * U))[SAssignNew(Details, SBox)]
					]
				]
			]
		];
	}

	/** The cards, a page at a time: round arrow buttons on the row's ends when there's a page that way (the wheel turns
	 *  pages too) and a "4–6 of 8" tag on its top edge. 0.6.2 had a scroll box with a 4 px bar under it: nobody saw that
	 *  most tabs went on past the third card. */
	TSharedRef<SWidget> CardRow()
	{
		TSharedRef<SWheelArea> Area = SNew(SWheelArea)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[SAssignNew(Cards, SHorizontalBox)]
			// Level with the cards' pictures, clear of their names and costs.
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(-14.f * U, 24.f * U, 0.f, 0.f)[Arrow(-1)]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 24.f * U, -14.f * U, 0.f)[Arrow(1)]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, -10.f * U, 22.f * U, 0.f)
			[
				SNew(SBorder).Visibility_Lambda([this]() { return InTab().Num() > PerPage || (InTab().Num() > 0 && InTab()[0]->Category == TEXT("structure")) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				.BorderImage(WRUI::Box(FLinearColor(FColor(0x16, 0x18, 0x1B)), 8.f, WRUI::Brass2, 1.f)).Padding(FMargin(8.f * U, 1.f * U))
				[
					WRUI::Text(TAttribute<FText>::CreateLambda([this]()
					{
						const TArray<const FWRPieceDef*> All = InTab();
						const int32 N = All.Num(), From = Page * PerPage + 1, To = FMath::Min(N, (Page + 1) * PerPage);
						// A structure tab's page names its material (Metal, Basalt hall...).
						FString Mat;
						if (All.IsValidIndex(From - 1) && All[From - 1]->Category == TEXT("structure"))
						{
							const FWRTierDef* T = FWRBuildSets::Get().Tier(All[From - 1]->Material);
							Mat = T ? T->Name : All[From - 1]->Material.ToString().Left(1).ToUpper() + All[From - 1]->Material.ToString().Mid(1);
							Mat += TEXT(" · ");
						}
						return FText::FromString(Mat + (From == To ? FString::Printf(TEXT("%d of %d"), From, N) : FString::Printf(TEXT("%d–%d of %d"), From, To, N)));
					}), WRUI::Body(11, 800), WRUI::Ink2)
				]
			]
		];
		Area->OnWheel = [this](float Delta) { return TurnPage(Delta < 0.f ? 1 : -1); };
		return Area;
	}

	/** A round arrow on the card row's end: Dir -1 the page before, +1 the next. Shown only when there is one. */
	TSharedRef<SWidget> Arrow(int32 Dir)
	{
		TSharedPtr<SButton> Btn;
		SAssignNew(Btn, SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(0.f).Cursor(EMouseCursor::Hand)
			.ToolTipText(Dir < 0 ? LOCTEXT("PageBack", "The pieces before these (mouse wheel up)") : LOCTEXT("PageOn", "More pieces in this tab (mouse wheel down)"))
			.Visibility_Lambda([this, Dir]() { return (Dir < 0 ? Page > 0 : Page < Pages() - 1) ? EVisibility::Visible : EVisibility::Collapsed; })
			.OnClicked_Lambda([this, Dir]() { TurnPage(Dir); return FReply::Handled(); });
		TWeakPtr<SButton> Weak = Btn;
		Btn->SetContent(
			SNew(SBox).WidthOverride(34.f * U).HeightOverride(34.f * U)
			[
				SNew(SBorder).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(FMargin(0.f, 0.f, 0.f, 3.f * U))
				.BorderImage_Lambda([Weak]()
				{
					const TSharedPtr<SButton> B = Weak.Pin();
					const bool bHover = B && B->IsHovered();
					return WRUI::Box(bHover ? FLinearColor(FColor(0x3A, 0x31, 0x24)) : FLinearColor(FColor(0x1C, 0x1E, 0x22)), 17.f, bHover ? WRUI::Brass : WRUI::Brass2, 1.5f);
				})
				[
					WRUI::Text(FText::FromString(Dir < 0 ? TEXT("‹") : TEXT("›")), WRUI::Body(24, 800), WRUI::Ink)
				]
			]);
		return Btn.ToSharedRef();
	}

	bool Demolishing() const { return PC.IsValid() && PC->IsDemolishing(); }

	/** Into demolish mode and out: a red-rimmed button with the hammer, "Demolish" and its key, lit while it's on. (0.4.1
	 *  had only red words at the end of the tab strip, which read as one more tab: Raven found no demolish button.) */
	TSharedRef<SWidget> DemolishButton()
	{
		return SNew(SBox).VAlign(VAlign_Center).Padding(FMargin(6.f * U, 0.f, 0.f, 0.f))
			[
				SNew(SBox).HeightOverride(32.f * U)
				[
					SAssignNew(DemolishBtn, SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(0.f).Cursor(EMouseCursor::Hand)
					.ToolTipText(LOCTEXT("DemolishTip", "Take down a piece you built: aim at it and click. Half its cost comes back."))
					.OnClicked_Lambda([this]() { if (PC.IsValid()) PC->ToggleDemolish(); return FReply::Handled(); })
					[
						SNew(SBorder).VAlign(VAlign_Center).Padding(FMargin(10.f * U, 0.f, 6.f * U, 0.f))
						.BorderImage_Lambda([this]()
						{
							const bool bHover = DemolishBtn.IsValid() && DemolishBtn->IsHovered();
							return Demolishing() ? WRUI::Box(FLinearColor(FColor(0x6A, 0x22, 0x14)), 4.f, WRUI::Ember, 1.5f)
								: WRUI::Box(bHover ? FLinearColor(FColor(0x42, 0x19, 0x12)) : FLinearColor(FColor(0x2A, 0x14, 0x10)), 4.f, WRUI::Alpha(WRUI::Bad, bHover ? 1.f : 0.75f), 1.f);
						})
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 7.f * U, 0.f)[SNew(SMark).Kind(SMark::EKind::HammerRed).Size(17.f * U)]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f * U, 0.f)
							[
								WRUI::Text(LOCTEXT("Demolish", "Demolish"), WRUI::Title(12), TAttribute<FSlateColor>::CreateLambda([this]() { return FSlateColor(Demolishing() ? FLinearColor::White : WRUI::Ink); }), true)
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								SNew(SWRKeyCap).FontSize(11).Text_Lambda([this]() { return WRInput::ActionKey(FName(TEXT("Demolish"))); })
							]
						]
					]
				]
			];
	}

	TSharedRef<SWidget> Card(const FWRPieceDef& D)
	{
		const FName Id = D.Id;
		const TArray<TPair<FName, int32>> Cost = CostOf(D);
		const int32 Can = Affordable(D);
		const bool bPicked = PC.IsValid() && PC->GetPlacingPiece() == Id;
		const bool bShort = Can <= 0;

		TSharedRef<SVerticalBox> Lines = SNew(SVerticalBox);
		if (Cost.Num() == 1)
		{
			const int32 H = Have(Cost[0].Key);
			Lines->AddSlot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 6.f * U, 0.f)[SNew(SBox).WidthOverride(22.f * U).HeightOverride(22.f * U)[SNew(SImage).Image(WRUI::Icon(Cost[0].Key))]]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[WRUI::Text(FText::FromString(FString::Printf(TEXT("%d %s"), Cost[0].Value, *ItemName(Cost[0].Key))), WRUI::Body(13, 800), H >= Cost[0].Value ? WRUI::Ink : WRUI::Bad)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(5.f * U, 0.f, 0.f, 0.f)[WRUI::Text(FText::FromString(InChests(Cost[0].Key) > 0 ? FString::Printf(TEXT("· you have %d (%d in chests)"), H, InChests(Cost[0].Key)) : FString::Printf(TEXT("· you have %d"), H)), WRUI::Body(12, 500), H >= Cost[0].Value ? WRUI::Ink3 : WRUI::Bad)]
			];
		}
		else
		{
			TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
			for (int32 i = 0; i < Cost.Num(); ++i)
			{
				Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(i == 0 ? 0.f : 8.f * U, 0.f, 0.f, 0.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 3.f * U, 0.f)[SNew(SBox).WidthOverride(20.f * U).HeightOverride(20.f * U)[SNew(SImage).Image(WRUI::Icon(Cost[i].Key))]]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[WRUI::Text(FText::AsNumber(Cost[i].Value), WRUI::Body(13, 800), Have(Cost[i].Key) >= Cost[i].Value ? WRUI::Ink : WRUI::Bad)]
				];
			}
			Lines->AddSlot().AutoHeight()[Row];
		}
		FString Enough;
		FLinearColor EnoughColor = WRUI::Good;
		if (!D.Blueprint.IsNone() && !FWRBlueprints::Knows(PC.Get(), D.Blueprint))
		{
			// A biome set's furnishing: its blueprint comes from the land's major boss.
			Enough = FString::Printf(TEXT("Blueprint: %s drops it"), *FWRBuildSets::BlueprintSource(D.Blueprint));
			EnoughColor = WRUI::Warn;
		}
		else if (bShort)
		{
			for (const TPair<FName, int32>& C : Cost)
			{
				if (Have(C.Key) < C.Value) { Enough = FString::Printf(TEXT("Need %d more %s"), C.Value - Have(C.Key), *ItemName(C.Key)); break; }
			}
			EnoughColor = WRUI::Bad;
		}
		else
		{
			Enough = Can >= 999 ? FString(TEXT("Free")) : FString::Printf(TEXT("Enough for %d"), Can);
			EnoughColor = Can == 1 ? WRUI::Warn : WRUI::Good;
		}
		Lines->AddSlot().AutoHeight().Padding(0.f, 2.f * U, 0.f, 0.f)[WRUI::Text(FText::FromString(Enough), WRUI::Body(11, 700), EnoughColor)];

		TSharedPtr<SButton> Button;
		SAssignNew(Button, SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(0.f).Cursor(EMouseCursor::Hand)
			.OnHovered_Lambda([this, Id]() { if (Hovered != Id) { Hovered = Id; Details->SetContent(BuildDetails()); } })
			.OnUnhovered_Lambda([this, Id]() { if (Hovered == Id) { Hovered = NAME_None; Details->SetContent(BuildDetails()); } })
			.OnClicked_Lambda([this, Id]()
			{
				// Start placing it, exactly as the old menu's pick did: the controller's ghost, checked by the server on LMB.
				Picked = Id;
				if (PC.IsValid()) PC->WRGhost(Id);
				bDirty = true;
				return FReply::Handled();
			})
		[
			SNew(SBox).WidthOverride(200.f * U)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SImage).Image(bPicked ? WRUI::Box(FLinearColor(FColor(0x33, 0x2C, 0x22)), 5.f, WRUI::Brass, 1.5f)
					: WRUI::Box(FLinearColor(FColor(0x22, 0x25, 0x29)), 5.f, bShort ? WRUI::Alpha(WRUI::Bad, 0.45f) : FLinearColor(0.02f, 0.02f, 0.025f), 1.f))]
				+ SOverlay::Slot().Padding(1.f)[SNew(SImage).Image(WRUI::Box(FLinearColor::Transparent, 4.f, bPicked ? WRUI::Alpha(WRUI::Brass, 0.6f) : FLinearColor(FColor(0x3B, 0x40, 0x47)), 1.f))]
				+ SOverlay::Slot().Padding(FMargin(12.f * U, 8.f * U, 12.f * U, 10.f * U))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(SBox).HeightOverride(66.f * U).RenderOpacity(bShort ? 0.75f : 1.f)[SNew(SPieceArt).PieceId(Id).Size(FVector2D(130.f * U, 66.f * U))]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f * U, 0.f, 3.f * U)[WRUI::Text(FText::FromString(D.Name), WRUI::Body(14, 800), WRUI::Ink)]
					+ SVerticalBox::Slot().AutoHeight()[Lines]
				]
			]
		];
		TWeakPtr<SButton> WeakButton = Button;
		return SNew(SOverlay)
			+ SOverlay::Slot().Padding(-3.f)[SNew(SImage).Visibility(EVisibility::HitTestInvisible).Image(bPicked ? WRUI::Box(FLinearColor::Transparent, 8.f, WRUI::Alpha(WRUI::Ember, 0.4f), 2.f) : WRUI::Box(FLinearColor::Transparent, 8.f))]
			+ SOverlay::Slot()[Button.ToSharedRef()]
			+ SOverlay::Slot()[SNew(SImage).Visibility(EVisibility::HitTestInvisible).Image_Lambda([WeakButton, bPicked]()
			{
				const TSharedPtr<SButton> B = WeakButton.Pin();
				return B && B->IsHovered() && !bPicked ? WRUI::Box(FLinearColor(1.f, 0.85f, 0.6f, 0.05f), 5.f, WRUI::Brass2, 1.f) : WRUI::Box(FLinearColor::Transparent, 5.f);
			})];
	}

	/** The piece the demolish ghost covers (what a click would take down), or null. */
	const FWRPieceDef* DemolishTarget() const
	{
		const AWRBuildPiece* G = Demolishing() ? Ghost() : nullptr;
		return G ? G->GetDef() : nullptr;
	}

	/** Half of each of a piece's costs: what demolishing it gives back (the server's refund). */
	static FString RefundOf(const FWRPieceDef& D)
	{
		TArray<FString> Bits;
		for (const TPair<FName, int32>& C : D.Cost) if (C.Value / 2 > 0) Bits.Add(FString::Printf(TEXT("%d %s"), C.Value / 2, *ItemName(C.Key)));
		return Bits.Num() > 0 ? FString::Join(Bits, TEXT(", ")) : FString(TEXT("nothing"));
	}

	TSharedRef<SWidget> DemolishDetails()
	{
		const auto Stat = [](const FText& Label, const TSharedRef<SWidget>& Value)
		{
			return SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[WRUI::Text(Label, WRUI::Caps(11), WRUI::Ink2)]
				+ SVerticalBox::Slot().AutoHeight()[Value];
		};
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 10.f * U, 0.f)[WRUI::Text(LOCTEXT("DemolishTitle", "Demolish"), WRUI::Title(17), WRUI::Ink, true)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SWRChip).Text(LOCTEXT("Demolishing", "Demolishing")).Color(WRUI::Bad).FontSize(11)]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f * U, 0.f, 0.f)
			[
				WRUI::Text(FText::Format(LOCTEXT("DemolishAbout", "Aim at a piece you built and click: it comes down and half its cost goes back in your bag. Only whoever built a piece can take it down. {0}, Esc or right mouse stop."),
					WRInput::ActionKey(FName(TEXT("Demolish")))), WRUI::Body(12, 500), WRUI::Ink2, false, true)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 9.f * U, 0.f, 0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 22.f * U, 0.f)
				[
					Stat(LOCTEXT("AimingAt", "Aiming at"), WRUI::Text(TAttribute<FText>::CreateLambda([this]() { const FWRPieceDef* T = DemolishTarget(); return T ? FText::FromString(T->Name) : LOCTEXT("AimNothing", "Nothing yet"); }), WRUI::Body(13, 700),
						TAttribute<FSlateColor>::CreateLambda([this]() { return FSlateColor(DemolishTarget() ? WRUI::Ink : WRUI::Ink3); })))
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					Stat(LOCTEXT("YouGetBack", "You get back"), WRUI::Text(TAttribute<FText>::CreateLambda([this]()
					{
						const FWRPieceDef* T = DemolishTarget();
						if (!T) return FText::FromString(TEXT("-"));
						return PC.IsValid() && PC->IsPlacementValid() ? FText::FromString(RefundOf(*T))
							: FText::Format(LOCTEXT("NothingBecause", "Nothing ({0})"), FText::FromString(PC.IsValid() ? PC->GetPlacementWhy() : FString()));
					}), WRUI::Body(13, 700), TAttribute<FSlateColor>::CreateLambda([this]() { return FSlateColor(DemolishTarget() && PC.IsValid() && !PC->IsPlacementValid() ? WRUI::Bad : WRUI::Ink); })))
				]
			];
	}

	TSharedRef<SWidget> BuildDetails()
	{
		if (Demolishing()) return DemolishDetails();
		const FWRPieceDef* D = Shown();
		if (!D) return SNullWidget::NullWidget;
		const TArray<TPair<FName, int32>> Cost = CostOf(*D);
		const int32 Can = Affordable(*D);
		const bool bPlacing = PC.IsValid() && PC->GetPlacingPiece() == D->Id;
		FText ChipText = bPlacing ? LOCTEXT("Placing", "Placing") : Can > 0 ? LOCTEXT("ReadyToPlace", "Ready to place") : LOCTEXT("CantAfford", "Can't afford");
		const FLinearColor ChipColor = bPlacing ? WRUI::Brass : Can > 0 ? WRUI::Good : WRUI::Bad;

		TArray<FString> CostBits, BagBits;
		for (const TPair<FName, int32>& C : Cost)
		{
			CostBits.Add(FString::Printf(TEXT("%d %s"), C.Value, *ItemName(C.Key)));
			BagBits.Add(FString::Printf(TEXT("%d %s"), Have(C.Key), *ItemName(C.Key)));
		}
		FWRSlotView First;
		if (Cost.Num() > 0) { First.ItemId = Cost[0].Key; First.Count = Cost[0].Value; First.bShowCount = true; }

		// Upkeep: wood and stone pieces each cost their material per hour inside a claim (pieces.json).
		const float PerHour = FWRBuildRegistry::Get().UpkeepPerPiecePerHour.FindRef(D->Material);
		const bool bUpkeep = PerHour > 0.f && D->IsStructural();
		const FName UpkeepItem = FWRBuildRegistry::Get().UpkeepItemFor(D->Material);
		TSharedRef<SWidget> Upkeep = bUpkeep
			? StaticCastSharedRef<SWidget>(SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 4.f * U, 0.f)[SNew(SBox).WidthOverride(18.f * U).HeightOverride(18.f * U)[SNew(SImage).Image(WRUI::Icon(UpkeepItem))]]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[WRUI::Text(FText::FromString(PerHour >= 1.f ? FString::FromInt(FMath::RoundToInt(PerHour)) : FString::Printf(TEXT("%.1f"), PerHour)), WRUI::Body(13, 700), WRUI::Ink)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(5.f * U, 0.f, 0.f, 0.f)[WRUI::Text(LOCTEXT("PerHour", "per hour"), WRUI::Body(12, 500), WRUI::Ink3)])
			: WRUI::Text(LOCTEXT("NoUpkeep", "None"), WRUI::Body(13, 700), WRUI::Ink);

		// What placing it here does to the claim's upkeep.
		FString Effect;
		const AWRClaimTotem* Claim = ClaimHere();
		if (!bUpkeep) Effect = FString::Printf(TEXT("%s pays no upkeep."), *D->Name);
		else if (!Claim) Effect = TEXT("Outside a land claim nothing pays upkeep, but nothing stops others building beside it.");
		else
		{
			TMap<FName, int32> Pieces;
			for (TActorIterator<AWRBuildPiece> It(Claim->GetWorld()); It; ++It)
			{
				const FWRPieceDef* O = It->GetDef();
				if (O && !It->bGhost && It->OwnerName == Claim->OwnerName && FVector::Dist2D(It->GetActorLocation(), Claim->GetActorLocation()) <= Claim->Radius && FWRBuildRegistry::Get().UpkeepPerPiecePerHour.Contains(O->Material))
				{
					Pieces.FindOrAdd(O->Material)++;
				}
			}
			Pieces.FindOrAdd(D->Material)++;
			int32 Total = 0;
			TArray<FString> Bits;
			for (const TPair<FName, float>& P : FWRBuildRules::UpkeepPerHour(Pieces))
			{
				Bits.Add(P.Value >= 1.f ? FString::Printf(TEXT("%.0f %s"), P.Value, *ItemName(P.Key)) : FString::Printf(TEXT("%.1f %s"), P.Value, *ItemName(P.Key)));
			}
			for (const TPair<FName, int32>& P : Pieces) Total += P.Value;
			Effect = FString::Printf(TEXT("Placing it makes %d pieces in %s's claim: upkeep goes to %s per hour."), Total, *Claim->OwnerName, *FString::Join(Bits, TEXT(" + ")));
		}

		const auto Stat = [](const FText& Label, const TSharedRef<SWidget>& Value)
		{
			return SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[WRUI::Text(Label, WRUI::Caps(11), WRUI::Ink2)]
				+ SVerticalBox::Slot().AutoHeight()[Value];
		};
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 10.f * U, 0.f)[WRUI::Text(FText::FromString(D->Name), WRUI::Title(17), WRUI::Ink, true)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SWRChip).Text(ChipText).Color(ChipColor).FontSize(11)]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f * U, 0.f, 0.f)[WRUI::Text(FText::FromString(Describe(*D)), WRUI::Body(12, 500), WRUI::Ink2, false, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 7.f * U, 0.f, 0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f * U, 0.f)
				[
					SNew(SBox).Visibility(Cost.Num() > 0 ? EVisibility::HitTestInvisible : EVisibility::Collapsed)[SNew(SWRSlot).Size(44.f * U).View(First)]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 22.f * U, 0.f)[Stat(LOCTEXT("Cost", "Cost"), WRUI::Text(FText::FromString(FString::Join(CostBits, TEXT(", "))), WRUI::Body(13, 700), Can > 0 ? WRUI::Ink : WRUI::Bad))]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 22.f * U, 0.f)[Stat(LOCTEXT("InYourBag", "In your bag"), WRUI::Text(FText::FromString(FString::Join(BagBits, TEXT(", "))), WRUI::Body(13, 700), WRUI::Ink))]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Stat(LOCTEXT("UpkeepInClaim", "Upkeep in a claim"), Upkeep)]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f * U, 0.f, 0.f)[WRUI::Text(FText::FromString(Effect), WRUI::Body(11, 500), WRUI::Ink3, false, true)];
	}

	// ---------------------------------------------------------------- over the world

	TSharedRef<SWidget> Banner()
	{
		return SNew(SWRPanel).Kind(EWRPanel::Glass).Padding(FMargin(16.f * U, 8.f * U))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f * U, 0.f)[SNew(SMark).Kind_Lambda([this]() { return Demolishing() ? SMark::EKind::HammerRed : SMark::EKind::Hammer; }).Size(20.f * U)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f * U, 0.f)
			[
				WRUI::Text(TAttribute<FText>::CreateLambda([this]() { return Demolishing() ? LOCTEXT("DemolishMode", "Demolish mode") : LOCTEXT("BuildMode", "Build mode"); }), WRUI::Title(14),
					TAttribute<FSlateColor>::CreateLambda([this]() { return FSlateColor(Demolishing() ? FLinearColor(FColor(0xFF, 0x9A, 0x80)) : WRUI::Ink); }), true)
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f * U, 0.f)[SNew(SBox).WidthOverride(1.f).HeightOverride(20.f * U)[SNew(SImage).Image(WRUI::White()).ColorAndOpacity(WRUI::Brass2)]]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f * U, 0.f)[SNew(SWRKeyCap).FontSize(12).Text_Lambda([this]() { return WRInput::ActionKey(FName(TEXT("Build"))); })]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[WRUI::Text(LOCTEXT("Leave", "Leave"), WRUI::Body(12, 500), WRUI::Ink2)]
		];
	}

	TSharedRef<SWidget> ClaimStatus()
	{
		return SNew(SWRPanel).Kind(EWRPanel::Glass).Padding(FMargin(12.f * U, 9.f * U, 16.f * U, 10.f * U))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 11.f * U, 0.f)
			[
				SNew(SMark).Kind(SMark::EKind::Flag).Size(22.f * U).Color_Lambda([this]() { FString A, B; FLinearColor C; ClaimLines(A, B, C); return C; })
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()[WRUI::Text(TAttribute<FText>::CreateLambda([this]() { FString A, B; FLinearColor C; ClaimLines(A, B, C); return FText::FromString(A); }), WRUI::Body(14, 800),
						TAttribute<FSlateColor>::CreateLambda([this]() { FString A, B; FLinearColor C; ClaimLines(A, B, C); return FSlateColor(C); }))]
					+ SHorizontalBox::Slot().AutoWidth().Padding(5.f * U, 0.f, 0.f, 0.f)[WRUI::Text(TAttribute<FText>::CreateLambda([this]() { const AWRClaimTotem* T = ClaimHere(); return T ? FText::FromString(FString::Printf(TEXT("· %s's claim"), *T->OwnerName)) : FText::GetEmpty(); }), WRUI::Body(14, 500), WRUI::Ink2)]
				]
				+ SVerticalBox::Slot().AutoHeight()[WRUI::Text(TAttribute<FText>::CreateLambda([this]() { FString A, B; FLinearColor C; ClaimLines(A, B, C); return FText::FromString(B); }), WRUI::Body(12, 500), WRUI::Ink2)]
			]
		];
	}

	/** The claim you stand in: first line, second line, the flag's colour. */
	void ClaimLines(FString& OutA, FString& OutB, FLinearColor& OutColor) const
	{
		const APawn* P = PC.IsValid() ? PC->GetPawn() : nullptr;
		OutColor = WRUI::Ink3;
		if (!P) return;
		FString Why;
		const AWRClaimTotem* T = ClaimHere();
		if (FWRSocialRules::IsInSafeZone(P->GetWorld(), P->GetActorLocation()))
		{
			OutA = TEXT("Safe zone");
			OutB = TEXT("No building here");
			OutColor = WRUI::Bad;
		}
		else if (!T)
		{
			OutA = TEXT("No land claim here");
			OutB = TEXT("A claim totem stops others building near you");
		}
		else if (!AWRClaimTotem::CanBuild(P->GetWorld(), P->GetActorLocation(), Me(), Why))
		{
			OutA = TEXT("Someone else's claim");
			OutB = TEXT("You can't build here");
			OutColor = WRUI::Bad;
		}
		else
		{
			OutA = T->OwnerName == Me() ? TEXT("In your claim") : TEXT("In your clan's claim");
			OutColor = WRUI::Good;
			float Hours = -1.f;
			for (const TPair<FName, float>& C : T->CurrentUpkeepPerHour())
			{
				if (C.Value <= 0.f) continue;
				const float H = FWRInventoryRules::CountOf(T->UpkeepStorage, C.Key) / C.Value;
				Hours = Hours < 0.f ? H : FMath::Min(Hours, H);
			}
			if (T->bUnpaid) { OutB = TEXT("Upkeep unpaid: your pieces are decaying"); OutColor = WRUI::Bad; }
			else if (Hours < 0.f) OutB = TEXT("No upkeep due yet");
			else OutB = FString::Printf(TEXT("Upkeep stocked for %d h %02d m"), FMath::FloorToInt(Hours), FMath::FloorToInt(Hours * 60.f) % 60);
		}
	}

	/** Over the ghost: will it go, and if not, why. Follows the ghost on screen. */
	TSharedRef<SWidget> GhostChip()
	{
		return SAssignNew(Chip, SBox)
			.Visibility_Lambda([this]() { FVector2D At; return ChipAt(At) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			.RenderTransform_Lambda([this]()
			{
				FVector2D At;
				ChipAt(At);
				const FVector2D S = Chip.IsValid() ? Chip->GetDesiredSize() : FVector2D::ZeroVector;
				const FVector2D Pos(FMath::Clamp(At.X - S.X * 0.5f, 8.f, LocalSize.X - S.X - 8.f), FMath::Clamp(At.Y - S.Y - 10.f, 8.f, LocalSize.Y - S.Y - 8.f));
				return FSlateRenderTransform(Pos);
			})
			[
				SNew(SBorder)
				.BorderImage_Lambda([this]() { return PC.IsValid() && PC->IsPlacementValid() ? WRUI::Box(FLinearColor(FColor(0x18, 0x1A, 0x1E, 0xE6)), 6.f, FLinearColor::Black, 1.f) : WRUI::Box(FLinearColor(FColor(0x0E, 0x0C, 0x0C, 0xF0)), 6.f, WRUI::Alpha(WRUI::Bad, 0.7f), 1.f); })
				.Padding(FMargin(8.f * U, 6.f * U, 14.f * U, 6.f * U))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 9.f * U, 0.f)
					[
						SNew(SMark).Size(22.f * U).Kind_Lambda([this]() { return PC.IsValid() && PC->IsPlacementValid() ? (Demolishing() ? SMark::EKind::HammerRed : SMark::EKind::Yes) : SMark::EKind::No; })
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						WRUI::Text(TAttribute<FText>::CreateLambda([this]() { return FText::FromString(ChipTitle()); }), WRUI::Body(14, 800),
							TAttribute<FSlateColor>::CreateLambda([this]() { return FSlateColor(PC.IsValid() && PC->IsPlacementValid() ? WRUI::Ink : FLinearColor::White); }))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(9.f * U, 0.f, 0.f, 0.f)
					[
						SNew(SBox).Visibility_Lambda([this]() { return ChipCost().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 9.f * U, 0.f)[WRUI::Text(FText::FromString(TEXT("·")), WRUI::Body(14, 500), WRUI::Ink3)]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 6.f * U, 0.f)
							[
								SNew(SBox).WidthOverride(18.f * U).HeightOverride(18.f * U)[SNew(SImage).Image_Lambda([this]() { const FWRPieceDef* D = PC.IsValid() ? FWRBuildRegistry::Get().Find(PC->GetPlacingPiece()) : nullptr; return WRUI::Icon(D && D->Cost.Num() > 0 ? D->Cost[0].Key : FName(TEXT("wood"))); })]
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[WRUI::Text(TAttribute<FText>::CreateLambda([this]() { return FText::FromString(ChipCost()); }), WRUI::Body(14, 500), WRUI::Ink2)]
						]
					]
				]
			];
	}

	/** Where the chip goes (local units): above the ghost's top, or false when there's no ghost on screen. */
	bool ChipAt(FVector2D& Out) const
	{
		const AWRBuildPiece* G = Ghost();
		if (!G) return false;
		if (Demolishing() && !G->GetDef())
		{
			// Aiming at nothing: the chip sits over the crosshair and says what to do.
			Out = FVector2D(LocalSize.X * 0.5f, LocalSize.Y * 0.5f - 24.f * U);
			return true;
		}
		FVector Origin, Extent;
		G->GetActorBounds(false, Origin, Extent);
		if (Extent.IsNearlyZero()) { Origin = G->GetActorLocation(); Extent = FVector(0.f, 0.f, 100.f); }
		FVector2D Screen;
		if (!PC->ProjectWorldLocationToScreen(Origin + FVector(0.f, 0.f, Extent.Z + 20.f), Screen, true)) return false;
		int32 SX = 0, SY = 0;
		PC->GetViewportSize(SX, SY);
		if (SX <= 0 || SY <= 0) return false;
		Out = FVector2D(Screen.X * LocalSize.X / SX, Screen.Y * LocalSize.Y / SY);
		return true;
	}

	FString ChipTitle() const
	{
		if (!PC.IsValid()) return FString();
		const FWRPieceDef* D = FWRBuildRegistry::Get().Find(PC->GetPlacingPiece());
		if (!PC->IsPlacementValid())
		{
			return ShortWhy(PC->GetPlacementWhy());
		}
		if (!D)
		{
			const AWRBuildPiece* G = Ghost();
			const FWRPieceDef* Target = G ? G->GetDef() : nullptr;
			return Target ? FString::Printf(TEXT("Demolish %s"), *Target->Name) : FString(TEXT("Demolish"));
		}
		return D->Name;
	}

	FString ChipCost() const
	{
		if (!PC.IsValid()) return FString();
		if (!PC->IsPlacementValid())
		{
			// Under the short chip: the whole reason, when it says more than the chip.
			FString Why = PC->GetPlacementWhy();
			if (Why.IsEmpty() || ShortWhy(Why).Equals(Why, ESearchCase::IgnoreCase)) return FString();
			Why[0] = FChar::ToUpper(Why[0]);
			return Why;
		}
		const FWRPieceDef* D = FWRBuildRegistry::Get().Find(PC->GetPlacingPiece());
		if (D)
		{
			TArray<FString> Bits;
			for (const TPair<FName, int32>& C : CostOf(*D)) Bits.Add(FString::Printf(TEXT("%d %s"), C.Value, *ItemName(C.Key)));
			return FString::Join(Bits, TEXT(", "));
		}
		// Demolish: half the piece's cost comes back.
		const AWRBuildPiece* G = Ghost();
		const FWRPieceDef* Target = G ? G->GetDef() : nullptr;
		if (!Target) return FString();
		TArray<FString> Bits;
		for (const TPair<FName, int32>& C : Target->Cost) if (C.Value / 2 > 0) Bits.Add(FString::Printf(TEXT("%d %s back"), C.Value / 2, *ItemName(C.Key)));
		return FString::Join(Bits, TEXT(", "));
	}

	/** The keys, above the bar: what they do right now (browsing, placing, demolishing). */
	TSharedRef<SWidget> KeysPanel()
	{
		TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
		Rows->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f * U)
		[
			WRUI::Text(TAttribute<FText>::CreateLambda([this]() { return Mode() == 1 ? LOCTEXT("KPlacing", "Placing") : Mode() == 2 ? LOCTEXT("KDemolish", "Demolishing") : LOCTEXT("KBuilding", "Building"); }), WRUI::Caps(12), WRUI::Ink2)
		];
		for (int32 Row = 0; Row < 8; ++Row)
		{
			Rows->AddSlot().AutoHeight().Padding(0.f, 5.f * U, 0.f, 0.f)
			[
				SNew(SHorizontalBox).Visibility_Lambda([this, Row]() { FText K, L; bool bSnap = false; return KeyRow(Row, K, L, bSnap) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox).WidthOverride(84.f * U).HAlign(HAlign_Right).Padding(0.f, 0.f, 12.f * U, 0.f)
					[
						SNew(SWRKeyCap).FontSize(12).Text_Lambda([this, Row]() { FText K, L; bool bSnap = false; KeyRow(Row, K, L, bSnap); return K; })
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					WRUI::Text(TAttribute<FText>::CreateLambda([this, Row]() { FText K, L; bool bSnap = false; KeyRow(Row, K, L, bSnap); return L; }), WRUI::Body(14, 500), WRUI::Ink)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.f * U, 0.f, 0.f, 0.f)
				[
					SNew(SBox).Visibility_Lambda([this, Row]() { FText K, L; bool bSnap = false; KeyRow(Row, K, L, bSnap); return bSnap ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
					[
						SNew(SWRChip).FontSize(11)
						.Text_Lambda([this]() { const int32 S = PC.IsValid() ? PC->GetSnapMode() : 0; return S == 2 ? LOCTEXT("SnapFine", "Fine") : S == 1 ? LOCTEXT("SnapGrid", "Grid") : LOCTEXT("Off", "Off"); })
						.Color_Lambda([this]() { return PC.IsValid() && PC->IsSnapOn() ? WRUI::Good : WRUI::Warn; })
					]
				]
			];
		}
		return SNew(SBox).WidthOverride(252.f * U)
		[
			SNew(SWRPanel).Kind(EWRPanel::Glass).Rivets(true).Padding(FMargin(18.f * U, 14.f * U, 18.f * U, 16.f * U))[Rows]
		];
	}

	/** 0 browsing the bar, 1 placing a piece, 2 demolishing. */
	int32 Mode() const { return !PC.IsValid() || !PC->IsPlacing() ? 0 : PC->IsDemolishing() ? 2 : 1; }

	/** One line of the keys panel: its key and what it does (false: no line there in this mode). */
	bool KeyRow(int32 Row, FText& OutKey, FText& OutLabel, bool& bOutSnap) const
	{
		const int32 M = Mode();
		const float Step = PC.IsValid() ? PC->GetPlaceStep() : 0.f;
		struct FLine { FText Key; FText Label; bool bSnap; };
		const auto K = [this](const TCHAR* Action) { return WRInput::ActionKey(FName(Action)); };
		TArray<FLine> Lines;
		if (M == 1 && WRInput::UsingPad())
		{
			// The pad's build mode (ui-controls 2.1): RT place, LB / RB turn, D-pad pieces and categories, X copy.
			const auto P = [](const TCHAR* Verb) { return WRInput::PadButton(FName(Verb)); };
			Lines.Add({ P(TEXT("Heavy")), LOCTEXT("PKPlace", "Place"), false });
			Lines.Add({ FText::Format(LOCTEXT("PKTurnKeys", "{0} / {1}"), P(TEXT("Block")), P(TEXT("Light"))), LOCTEXT("PKTurn", "Turn (hold to keep turning)"), false });
			Lines.Add({ FText::Format(LOCTEXT("PKPieceKeys", "{0} / {1}"), P(TEXT("BuildPrev")), P(TEXT("BuildNext"))), LOCTEXT("PKPiece", "Previous / next piece"), false });
			Lines.Add({ P(TEXT("BuildCategory")), LOCTEXT("PKCategory", "Next category"), false });
			Lines.Add({ P(TEXT("BuildCopy")), LOCTEXT("PKCopy", "Copy the piece you aim at"), false });
			Lines.Add({ P(TEXT("BuildSnap")), LOCTEXT("KSnap", "Snap"), true });
			Lines.Add({ P(TEXT("BuildCancel")), LOCTEXT("PKAway", "Put it away (again: leave)"), false });
		}
		else if (M == 1)
		{
			Lines.Add({ K(TEXT("Light")), LOCTEXT("KPlace", "Place"), false });
			Lines.Add({ K(TEXT("Heavy")), Step >= 180.f ? LOCTEXT("KFlip", "Flip it") : Step >= 90.f ? LOCTEXT("KRotate90", "Rotate 90°") : Step > 0.f ? LOCTEXT("KRotate45", "Rotate 45°") : LOCTEXT("KTurnHold", "Turn, hold to spin"), false });
			if (!WRInput::UsingPad()) Lines.Add({ LOCTEXT("KWheel", "Wheel"), Step > 0.f ? LOCTEXT("KWheelStep", "Rotate either way") : LOCTEXT("KWheelFine", "Fine turn"), false });
			Lines.Add({ K(TEXT("Block")), LOCTEXT("KCancel", "Cancel"), false });
			Lines.Add({ K(TEXT("Snap")), LOCTEXT("KSnap", "Snap"), true });
			Lines.Add({ K(TEXT("Demolish")), LOCTEXT("KDemolishInstead", "Demolish instead"), false });
			Lines.Add({ K(TEXT("BuildCopy")), LOCTEXT("KCopy", "Copy the piece you aim at"), false });
			Lines.Add({ K(TEXT("Build")), LOCTEXT("KLeave", "Leave build mode"), false });
		}
		else if (M == 2)
		{
			Lines.Add({ K(TEXT("Light")), LOCTEXT("KRemove", "Take it down"), false });
			Lines.Add({ WRInput::UsingPad() ? K(TEXT("Demolish")) : FText::Format(LOCTEXT("KeyOrEsc", "{0} / Esc"), K(TEXT("Demolish"))), LOCTEXT("KStop", "Stop demolishing"), false });
			Lines.Add({ K(TEXT("Build")), LOCTEXT("KLeave", "Leave build mode"), false });
		}
		else
		{
			Lines.Add({ K(TEXT("Light")), LOCTEXT("KPick", "Pick a piece below"), false });
			Lines.Add({ K(TEXT("Demolish")), LOCTEXT("KDemolishMode", "Demolish mode"), false });
			Lines.Add({ K(TEXT("Snap")), LOCTEXT("KSnap", "Snap"), true });
			Lines.Add({ K(TEXT("Build")), LOCTEXT("KLeave", "Leave build mode"), false });
		}
		if (!Lines.IsValidIndex(Row)) return false;
		OutKey = Lines[Row].Key;
		OutLabel = Lines[Row].Label;
		bOutSnap = Lines[Row].bSnap;
		return true;
	}
};

	WR_REGISTER_SCREEN("build", [](AWRPlayerController* PC) -> TSharedRef<SWidget> { return SNew(SWRBuildBar).PC(PC); });
}

// ---------------------------------------------------------------- the bar's lists for the controller (WRBuildBar.h)

FName WRBuildBar::TabOf(const FWRPieceDef& D) { return WRBuildUI::TabOf(D); }

bool WRBuildBar::InTab(const FWRPieceDef& D, FName Tab) { return WRBuildUI::InTabId(D, Tab); }

bool WRBuildBar::CanPick(const AWRPlayerController* PC, const FWRPieceDef& D, FString* OutWhy)
{
	if (WRBuildUI::TabOf(D).IsNone())
	{
		if (OutWhy) *OutWhy = TEXT("You can't build that here yet");
		return false;
	}
	if (!D.Blueprint.IsNone() && !FWRBlueprints::Knows(PC, D.Blueprint))
	{
		if (OutWhy) *OutWhy = FString::Printf(TEXT("You don't know its blueprint (%s drops it)"), *FWRBuildSets::BlueprintSource(D.Blueprint));
		return false;
	}
	return true;
}

FName WRBuildBar::Step(const AWRPlayerController* PC, FName Tab, FName Current, int32 Dir)
{
	TArray<const FWRPieceDef*> List = WRBuildUI::PiecesInTab(Tab);
	List.RemoveAll([PC](const FWRPieceDef* D) { return !CanPick(PC, *D); });
	if (List.Num() == 0) return NAME_None;
	const int32 At = List.IndexOfByPredicate([Current](const FWRPieceDef* D) { return D->Id == Current; });
	if (At == INDEX_NONE) return Dir >= 0 ? List[0]->Id : List.Last()->Id;
	return List[(At + (Dir >= 0 ? 1 : -1) + List.Num()) % List.Num()]->Id;
}

FName WRBuildBar::NextTab(const AWRPlayerController* PC, FName Tab, FName& OutFirst)
{
	const TArray<WRBuildUI::FTab>& Tabs = WRBuildUI::Tabs();
	const int32 At = Tabs.IndexOfByPredicate([Tab](const WRBuildUI::FTab& T) { return T.Id == Tab; });
	for (int32 k = 1; k <= Tabs.Num(); ++k)
	{
		const FName Next = Tabs[(FMath::Max(0, At) + k) % Tabs.Num()].Id;
		OutFirst = Step(PC, Next, NAME_None, 1);
		if (!OutFirst.IsNone()) return Next;
	}
	OutFirst = NAME_None;
	return Tab;
}

FName WRBuildBar::OpeningTab(const AWRPlayerController* PC)
{
	const APlayerState* PS = PC ? PC->PlayerState.Get() : nullptr;
	bool bClaim = false;
	if (PS && PC->GetWorld())
	{
		for (TActorIterator<AWRClaimTotem> It(PC->GetWorld()); It; ++It)
		{
			if (It->OwnerName == PS->GetPlayerName()) { bClaim = true; break; }
		}
	}
	if (!bClaim) return TEXT("survival");
	FString Last;
	if (GConfig && GConfig->GetString(TEXT("Wildreach.Build"), TEXT("LastTab"), Last, GGameUserSettingsIni) && !Last.IsEmpty()
		&& WRBuildUI::Tabs().ContainsByPredicate([&Last](const WRBuildUI::FTab& T) { return T.Id == FName(*Last); }))
	{
		return FName(*Last);
	}
	return TEXT("foundations");
}

void WRBuildBar::RememberTab(FName Tab)
{
	if (!GConfig || Tab.IsNone()) return;
	GConfig->SetString(TEXT("Wildreach.Build"), TEXT("LastTab"), *Tab.ToString(), GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

// ---------------------------------------------------------------- building from storage (WRBuildStock)

namespace WRBuildStockDetail
{
	/** Chests that pay for Player standing at At: chests (not ghosts) Player may open, inside the claim At stands in,
	 *  within building.storageReachCm, nearest first. */
	TArray<AWRBuildPiece*> Chests(const UWorld* World, const FString& Player, const FVector& At)
	{
		TArray<AWRBuildPiece*> Out;
		if (!World || Player.IsEmpty()) return Out;
		const AWRClaimTotem* Claim = AWRClaimTotem::FindAt(World, At);
		if (!Claim || !FWRSocialRules::CanShare(Claim->OwnerName, Player)) return Out;
		const float Reach = WRTune(TEXT("building.storageReachCm"), 2000.f);
		for (TActorIterator<AWRBuildPiece> It(World); It; ++It)
		{
			const FWRPieceDef* D = It->GetDef();
			if (!D || D->Kind != TEXT("chest") || It->bGhost || It->Storage.Num() == 0) continue;
			if (FVector::DistSquared(It->GetActorLocation(), At) > Reach * Reach) continue;
			if (AWRClaimTotem::FindAt(World, It->GetActorLocation()) != Claim || !It->CanAccess(Player)) continue;
			Out.Add(*It);
		}
		Out.Sort([At](const AWRBuildPiece& A, const AWRBuildPiece& B) { return FVector::DistSquared(A.GetActorLocation(), At) < FVector::DistSquared(B.GetActorLocation(), At); });
		return Out;
	}
	int32 CountIn(const TArray<FWRItemStack>& Stacks, FName Item)
	{
		int32 N = 0;
		for (const FWRItemStack& S : Stacks) if (S.ItemId == Item) N += S.Count;
		return N;
	}
	int32 TakeFrom(TArray<FWRItemStack>& Stacks, FName Item, int32 Count)
	{
		int32 Took = 0;
		for (int32 i = Stacks.Num() - 1; i >= 0 && Took < Count; --i)
		{
			if (Stacks[i].ItemId != Item) continue;
			const int32 N = FMath::Min(Stacks[i].Count, Count - Took);
			Stacks[i].Count -= N;
			Took += N;
			if (Stacks[i].Count <= 0) Stacks.RemoveAt(i);
		}
		return Took;
	}
}

int32 WRBuildStock::InChests(const UWorld* World, const FString& Player, const FVector& At, FName Item)
{
	int32 N = 0;
	for (const AWRBuildPiece* C : WRBuildStockDetail::Chests(World, Player, At))
	{
		N += WRBuildStockDetail::CountIn(C->Storage, Item) + (Item == TEXT("wood") ? WRBuildStockDetail::CountIn(C->Storage, TEXT("planks")) : 0);
	}
	return N;
}

void WRBuildStock::Pay(UWorld* World, const FString& Player, const FVector& At, UWRInventoryComponent* Bag, FName Item, int32 Count)
{
	// The bag first (planks before wood: they were sawn for building), then each chest nearest first.
	const int32 FromBag = FMath::Min(Count, FWRMachines::CanPay(Bag, Item));
	FWRMachines::Pay(Bag, Item, FromBag);
	int32 Left = Count - FromBag;
	for (AWRBuildPiece* C : WRBuildStockDetail::Chests(World, Player, At))
	{
		if (Left <= 0) break;
		if (Item == TEXT("wood")) Left -= WRBuildStockDetail::TakeFrom(C->Storage, TEXT("planks"), Left);
		if (Left > 0) Left -= WRBuildStockDetail::TakeFrom(C->Storage, Item, Left);
		C->OnRep_Farm();
		C->ForceNetUpdate();
	}
	if (Left > 0) UE_LOG(LogWildreach, Warning, TEXT("BUILD %s paid %d %s short (storage changed)"), *Player, Left, *Item.ToString());
}

int32 WRBuildStock::InChestsExact(const UWorld* World, const FString& Player, const FVector& At, FName Item)
{
	int32 N = 0;
	for (const AWRBuildPiece* C : WRBuildStockDetail::Chests(World, Player, At)) N += WRBuildStockDetail::CountIn(C->Storage, Item);
	return N;
}

int32 WRBuildStock::TakeExact(UWorld* World, const FString& Player, const FVector& At, FName Item, int32 Count)
{
	int32 Took = 0;
	for (AWRBuildPiece* C : WRBuildStockDetail::Chests(World, Player, At))
	{
		if (Took >= Count) break;
		const int32 N = WRBuildStockDetail::TakeFrom(C->Storage, Item, Count - Took);
		if (N <= 0) continue;
		Took += N;
		C->OnRep_Farm();
		C->ForceNetUpdate();
	}
	return Took;
}

#undef LOCTEXT_NAMESPACE
