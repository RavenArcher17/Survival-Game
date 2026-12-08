// The journal's Map tab (mockup "Map"): the parchment island map (Data/UI/map.png) with you and your heading, the
// island's places (camps, caves, bosses, passes from the dressing file, as the HUD compass uses), your Hearth, your
// tames, land claims and, when shown, other players this client knows about. A legend filters them; the wheel zooms
// about the cursor, a drag pans, a click picks a marker for the details panel. Sizes are mockup px x U.
// The death screen shows the same map with only the places you can wake (WRUIMap::MakeWakeMap, WRUIMap.h).
//
// World to map: map.png is Art/Terrain/island_height.r16 (4033 x 4033 samples, 1 m apart) sampled every 4 m into
// 1009 px, pixel (px, py) = sample (4 px, 4 py) (mock/gen_assets.mjs). The landscape is centred on the origin with
// 1 m per sample (Tools/terrain/import_island.py: world = sample x 100 cm - 201600), north (-Y) up, east (+X) right.
// So pixel centre px + 0.5 sits at world X = 400 px - 201600 cm: the picture spans X, Y in [-201800, 201800] cm.

#include "WRUIMap.h"
#include "Engine/Texture2D.h"
#include "WRMapReveal.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonWriter.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "WRSound.h"
#include "WRPadInput.h"
#include "WRWorlds.h"
#include "WRClanPins.h"
#include "GameFramework/GameStateBase.h"
#include "WRTuning.h"
#include "WRFarm.h"
#include "WRSurvival.h"
#include "WRPortals.h"
#include "WRWorldSystems.h"
#include "Wildreach.h"
#include "WRFlowTypes.h"
#include "WRPlayerUI.h"
#include "WRUIStyle.h"
#include "WRUIWidgets.h"
#include "WRBuilding.h"
#include "WRCharacter.h"
#include "WRCrafting.h"
#include "WRCreature.h"
#include "WRInventory.h"
#include "WRPlayerController.h"
#include "WRPlayerState.h"
#include "WRWorldDressing.h"
#include "WRDeeds.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/WidgetPath.h"
#include "GameFramework/PlayerState.h"
#include "Rendering/DrawElements.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "WRUI"

// Named (not anonymous): unity builds put several UI files in one translation unit.
namespace WRMapTab
{
	using WRUI::U;
	// The picture's world corner and size (cm): Data/UI/map.png covers every land on L_Island (the Old Island and Storm
	// peaks, Tools/terrain/world_map.py), so they're tuning (ui.mapMin / ui.mapSize), written by that script.
	// Read when used, never at file scope: a packaged game builds file-scope values before it can read Data/ (a fatal
	// error on startup), where the editor loads this module later.
	// (the round island has its own: WRMapPicture picks the map being played's)
	float MapMin() { return WRMapPicture::MinCm(); }    // world cm at the picture's left / top edge
	float MapSize() { return WRMapPicture::SizeCm(); }  // world cm across the picture
	constexpr float MaxZoom = 8.f;

	FLinearColor Hex(const TCHAR* H) { return FLinearColor(FColor::FromHex(H)); }
	const FSlateBrush* Glyph(const FString& Name) { return WRUI::Image(FName(*(TEXT("Glyphs/") + Name))); }

	FVector2D Measure(const FText& Text, const FSlateFontInfo& Font)
	{
		return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font);
	}

	FString Distance(float Cm)
	{
		const float M = Cm / 100.f;
		return M < 1000.f ? FString::Printf(TEXT("%d m"), FMath::RoundToInt(M / 5.f) * 5) : FString::Printf(TEXT("%.1f km"), M / 1000.f);
	}

	/** Legend categories (the order of the legend). */
	enum class ECat : uint8 { Camp, Cave, Boss, Pass, Shrine, Base, Bed, Tame, Claim, Player, Count };

	struct FMarker
	{
		FString Key;
		ECat Cat = ECat::Camp;
		FString Name;
		FString Kind;            // poi kind: boss, mini-boss, camp, cave, pass
		FVector World = FVector::ZeroVector;
		FName CreatureId;        // bosses and tames: portrait / drops
		float Radius = 0.f;      // claims
		FName Sigil;             // claims: the boss sigil woven on its owner's banners, or its monument's (WRDeeds)
		bool bMine = false;
		float Alpha = 1.f;       // a resting bed on the death screen's map is dimmed
		TWeakObjectPtr<AActor> Actor;
	};

	/** A claim's sigil on the map: the boss its owner weaves on their banners, else the boss of a monument raised inside
	 *  it (looked up every few seconds, not every frame). None: a plain claim mark. */
	FName ClaimSigil(const UWorld* World, const AWRClaimTotem* Claim)
	{
		struct FSeen { double At = -100.0; FName Sigil; };
		static TMap<TWeakObjectPtr<const AWRClaimTotem>, FSeen> Cache;
		FSeen& S = Cache.FindOrAdd(Claim);
		const double Now = FPlatformTime::Seconds();
		if (Now - S.At < 3.0) return S.Sigil;
		S.At = Now;
		S.Sigil = NAME_None;
		if (World && World->GetGameState())
		{
			for (APlayerState* P : World->GetGameState()->PlayerArray)
			{
				const UWRDeedsComponent* D = P && P->GetPlayerName() == Claim->OwnerName ? UWRDeedsComponent::For(P) : nullptr;
				if (D && !D->BannerSigil.IsNone()) S.Sigil = D->BannerSigil;
			}
		}
		if (S.Sigil.IsNone())
		{
			for (TActorIterator<AWRBuildPiece> It(World); It; ++It)
			{
				const FWRPieceDef* Def = It->GetDef();
				if (Def && !Def->Monument.IsNone() && !It->IsGhost() && It->OwnerName == Claim->OwnerName && FVector::Dist2D(It->GetActorLocation(), Claim->GetActorLocation()) <= Claim->Radius) { S.Sigil = Def->Monument; break; }
			}
		}
		if (WRDeeds::Sigil(S.Sigil).Num() == 0) S.Sigil = NAME_None;
		return S.Sigil;
	}

	/** View and filters, kept while the game runs (reopening the map shows it as you left it). */
	struct FMapState
	{
		float Zoom = 1.f;
		float ZoomLimit = MaxZoom;
		FVector2D Centre = FVector2D::ZeroVector;   // world cm at the middle of the view
		bool bShow[static_cast<int32>(ECat::Count)] = { true, true, true, true, true, true, true, true, true, false };
		FString Selected;
		bool bPicked = false;
		/** Your Hearths and claims as last seen: they stop replicating once you walk out of range, but they're still there. */
		TMap<FString, FMarker> Known;
	};
	FMapState& State() { static FMapState S; return S; }

	/** A vision's places flashing on the map until a real time (WRUIMap::Flash: the Thrumming Root). */
	struct FMapFlash { TArray<FVector> Where; FString Name; double From = 0.0, Until = 0.0; };
	FMapFlash& MapFlash() { static FMapFlash F; return F; }

	// ---------------------------------------------------------------- pins (cookpass-ui 3.6)
	/** The pins of one world, loaded from its file the first time that world asks. */
	struct FPinStore { FString Key; TArray<WRUIMap::FPin> Pins; };
	FPinStore& PinStore() { static FPinStore P; return P; }

	/** Which world's pins: the host's world id, or for a client the address it joined (each friend's world its own). */
	FString PinKey(const UWorld* World)
	{
		FString Key = World && World->GetNetMode() == NM_Client ? FString::Printf(TEXT("join_%s_%d"), *World->URL.Host, World->URL.Port) : FString(TEXT("world_")) + WRWorlds::Current();
		for (TCHAR& C : Key) if (!FChar::IsAlnum(C) && C != TEXT('_') && C != TEXT('-')) C = TEXT('_');
		return Key;
	}
	FString PinFile(const FString& Key) { return FPaths::ProjectSavedDir() / TEXT("Wildreach") / TEXT("Pins") / (Key + TEXT(".json")); }

	TArray<WRUIMap::FPin>& PinsFor(const UWorld* World)
	{
		FPinStore& P = PinStore();
		const FString Key = PinKey(World);
		if (P.Key == Key) return P.Pins;
		P.Key = Key;
		P.Pins.Reset();
		// This world's pins go up to its server once loaded (shared with the clan: WRClanPins).
		WRClanPins::NoteOwnChanged();
		FString Json;
		TSharedPtr<FJsonObject> Root;
		if (FFileHelper::LoadFileToString(Json, *PinFile(Key)) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) && Root.IsValid())
		{
			const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
			if (Root->TryGetArrayField(TEXT("pins"), List))
			{
				for (const TSharedPtr<FJsonValue>& V : *List)
				{
					const TSharedPtr<FJsonObject> O = V.IsValid() ? V->AsObject() : nullptr;
					if (!O.IsValid()) continue;
					WRUIMap::FPin& Pin = P.Pins.AddDefaulted_GetRef();
					Pin.Where = FVector2D(O->GetNumberField(TEXT("x")), O->GetNumberField(TEXT("y")));
					Pin.Glyph = uint8(FMath::Clamp(static_cast<int32>(O->GetNumberField(TEXT("glyph"))), 0, 5));
					O->TryGetStringField(TEXT("label"), Pin.Label);
				}
			}
		}
		return P.Pins;
	}

	void SavePins()
	{
		const FPinStore& P = PinStore();
		if (P.Key.IsEmpty()) return;
		TArray<TSharedPtr<FJsonValue>> List;
		for (const WRUIMap::FPin& Pin : P.Pins)
		{
			TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
			O->SetNumberField(TEXT("x"), FMath::RoundToDouble(Pin.Where.X));
			O->SetNumberField(TEXT("y"), FMath::RoundToDouble(Pin.Where.Y));
			O->SetNumberField(TEXT("glyph"), Pin.Glyph);
			O->SetStringField(TEXT("label"), Pin.Label);
			List.Add(MakeShared<FJsonValueObject>(O));
		}
		TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
		Root->SetArrayField(TEXT("pins"), List);
		FString Out;
		FJsonSerializer::Serialize(Root, TJsonWriterFactory<>::Create(&Out));
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(PinFile(P.Key)), true);
		FFileHelper::SaveStringToFile(Out, *PinFile(P.Key), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		WRClanPins::NoteOwnChanged();
	}

	/** The pin card over the map: where it was asked (the view's local point), and for which pin (-1: a new one). */
	struct FPinCard
	{
		bool bOpen = false; int32 Index = -1; FVector2D World = FVector2D::ZeroVector; FVector2D Local = FVector2D::ZeroVector; uint8 Glyph = 5;
		/** A clanmate's pin (read-only: Waypoint here, Copy to my pins): its index in WRClanPins::Clan, else -1. */
		int32 Clan = -1;
		FWRSharedPin ClanPin;
	};
	FPinCard& PinCard() { static FPinCard C; return C; }

	/** A glyph as a widget (the card's buttons). */
	class SWRPinGlyphIcon : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWRPinGlyphIcon) : _Glyph(5), _Size(22.f) {}
			SLATE_ARGUMENT(uint8, Glyph)
			SLATE_ARGUMENT(float, Size)
			SLATE_ATTRIBUTE(FLinearColor, Color)
		SLATE_END_ARGS()
		void Construct(const FArguments& InArgs) { Glyph = InArgs._Glyph; Size = InArgs._Size; Color = InArgs._Color; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Size, Size); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			WRUIMap::DrawPinGlyph(Out, Layer, Geo, Geo.GetLocalSize() * 0.5f, FMath::Min(Geo.GetLocalSize().X, Geo.GetLocalSize().Y), Glyph, Color.Get());
			return Layer + 1;
		}
	private:
		uint8 Glyph = 5;
		float Size = 22.f;
		TAttribute<FLinearColor> Color;
	};

	// ---------------------------------------------------------------- the fill-in map's fog (cookpass-ui 3.9)
	/** A texture over the map picture: parchment-dark where you haven't been, clear where you have, each texel two
	 *  cells across with a share of alpha for each cell seen, so the bilinear filter feathers the edge. */
	struct FRevealFog
	{
		// Rooted while the game runs (a function-static strong pointer would be torn down after the GC at exit).
		TWeakObjectPtr<UTexture2D> Tex;
		FSlateBrush Brush;
		int32 Version = -1;
		int32 Width = 0;
		double BuiltAt = -100.0;
		TWeakObjectPtr<const UWRMapRevealComponent> For;
	};
	FRevealFog& RevealFog() { static FRevealFog F; return F; }

	const FSlateBrush* FogBrush(const UWRMapRevealComponent* Reveal, float& OutCoverCm)
	{
		FRevealFog& F = RevealFog();
		if (!Reveal || Reveal->Cells() <= 0) return nullptr;
		const int32 W = FMath::DivideAndRoundUp(Reveal->Cells(), 2);
		OutCoverCm = W * 2.f * WRTune(TEXT("ui.reveal.cellCm"), 800.f);
		const double Now = FPlatformTime::Seconds();
		const bool bNew = !F.Tex.IsValid() || F.Width != W || F.For.Get() != Reveal;
		// Rebuilt when what's seen changed, at most once a second (a walk marks new cells every second).
		if (bNew || (F.Version != Reveal->GetVersion() && Now - F.BuiltAt > WRTune(TEXT("ui.reveal.redrawSeconds"), 1.f)))
		{
			if (bNew)
			{
				if (UTexture2D* Old = F.Tex.Get()) Old->RemoveFromRoot();
				UTexture2D* NewTex = UTexture2D::CreateTransient(W, W, PF_B8G8R8A8);
				if (!NewTex) return nullptr;
				NewTex->AddToRoot();
				F.Tex = NewTex;
				F.Tex->Filter = TF_Bilinear;
				F.Tex->SRGB = true;
				F.Tex->AddressX = TA_Clamp;
				F.Tex->AddressY = TA_Clamp;
				F.Tex->UpdateResource();
				F.Width = W;
				F.For = Reveal;
				F.Brush = FSlateBrush();
				F.Brush.SetResourceObject(F.Tex.Get());
				F.Brush.ImageSize = FVector2D(W, W);
				F.Brush.DrawAs = ESlateBrushDrawType::Image;
			}
			const FColor Ink = FColor::FromHex(FWRTuning::Get().Str(TEXT("ui.reveal.fogColor"), TEXT("2A241C")));
			const float MaxA = FMath::Clamp(WRTune(TEXT("ui.reveal.fogAlpha"), 0.86f), 0.f, 1.f) * 255.f;
			uint8* Data = new uint8[W * W * 4];
			for (int32 Y = 0; Y < W; ++Y)
			{
				for (int32 X = 0; X < W; ++X)
				{
					const int32 Seen = int32(Reveal->Cell(2 * X, 2 * Y)) + int32(Reveal->Cell(2 * X + 1, 2 * Y)) + int32(Reveal->Cell(2 * X, 2 * Y + 1)) + int32(Reveal->Cell(2 * X + 1, 2 * Y + 1));
					uint8* P = Data + (Y * W + X) * 4;
					P[0] = Ink.B; P[1] = Ink.G; P[2] = Ink.R;
					P[3] = uint8(MaxA * (4 - Seen) / 4.f);
				}
			}
			FUpdateTextureRegion2D* Region = new FUpdateTextureRegion2D(0, 0, 0, 0, W, W);
			F.Tex->UpdateTextureRegions(0, 1, Region, W * 4, 4, Data, [](uint8* SrcData, const FUpdateTextureRegion2D* Regions) { delete[] SrcData; delete Regions; });
			F.Version = Reveal->GetVersion();
			F.BuiltAt = Now;
		}
		return &F.Brush;
	}

	/** The waypoint (WRUIMap::GetWaypoint): where, and the world it belongs to. */
	struct FWaypoint { TWeakObjectPtr<const UWorld> World; FVector Where = FVector::ZeroVector; bool bSet = false; };
	FWaypoint& Waypoint() { static FWaypoint W; return W; }

	struct FCatLook { FLinearColor Ring, Fill, Icon; const TCHAR* Glyph; float Size; bool bSquare; };
	FCatLook LookFor(const FMarker& M)
	{
		switch (M.Cat)
		{
		case ECat::Camp: return { Hex(TEXT("9CCB74")), FLinearColor(0.012f, 0.02f, 0.008f, 0.92f), Hex(TEXT("9CCB74")), TEXT("camp"), 24.f, false };
		case ECat::Cave: return { Hex(TEXT("A3AAB2")), FLinearColor(0.012f, 0.013f, 0.015f, 0.92f), Hex(TEXT("BCC3CA")), TEXT("cave"), 20.f, true };
		case ECat::Boss: return M.Kind == TEXT("boss") ? FCatLook{ Hex(TEXT("EC6A48")), Hex(TEXT("3A1208")), Hex(TEXT("EC6A48")), TEXT("skull"), 34.f, false }
			: FCatLook{ Hex(TEXT("EAB95A")), FLinearColor(0.025f, 0.012f, 0.002f, 0.94f), Hex(TEXT("EAB95A")), TEXT("skull"), 24.f, false };
		case ECat::Pass: return { WRUI::Ink3, FLinearColor(0.01f, 0.01f, 0.012f, 0.9f), WRUI::Ink2, TEXT("mountain"), 22.f, false };
		case ECat::Shrine: return M.Kind == TEXT("vision")   // a Thrumming Root vision (WRUIMap::Flash): sap green
			? FCatLook{ Hex(TEXT("8FE07A")), FLinearColor(0.006f, 0.03f, 0.008f, 0.94f), Hex(TEXT("C8F5A8")), TEXT("flame"), 30.f, false }
			: M.Kind == TEXT("village") ? FCatLook{ Hex(TEXT("E8C27A")), FLinearColor(0.02f, 0.014f, 0.004f, 0.94f), Hex(TEXT("E8C27A")), TEXT("house"), 26.f, false }
			: M.bMine ? FCatLook{ Hex(TEXT("FF9B45")), FLinearColor(0.03f, 0.012f, 0.002f, 0.94f), Hex(TEXT("FFB065")), TEXT("flame"), 24.f, false }
			: FCatLook{ Hex(TEXT("9DB8D8")), FLinearColor(0.01f, 0.012f, 0.02f, 0.94f), Hex(TEXT("9DB8D8")), TEXT("flame"), 22.f, false };
		case ECat::Base: return { WRUI::Brass, FLinearColor(0.02f, 0.012f, 0.004f, 0.94f), WRUI::Brass, TEXT("house"), 24.f, false };
		case ECat::Bed: return { M.bMine ? WRUI::Brass : WRUI::Frost, FLinearColor(0.02f, 0.012f, 0.004f, 0.94f), M.bMine ? WRUI::Brass : WRUI::Frost, TEXT("bed"), 20.f, false };
		case ECat::Tame: return { WRUI::Brass, FLinearColor(0.02f, 0.012f, 0.004f, 0.94f), WRUI::Brass, TEXT("paw"), 22.f, false };
		case ECat::Claim: return M.Kind == TEXT("attacked")   // its raid bell rang in the last minute (WRRaiding)
			? FCatLook{ WRUI::Bad, FLinearColor(0.06f, 0.008f, 0.004f, 0.96f), WRUI::Bad, TEXT("flag"), 26.f, false }
			: FCatLook{ M.bMine ? WRUI::Brass : WRUI::Bad, FLinearColor(0.02f, 0.012f, 0.004f, 0.94f), M.bMine ? WRUI::Brass : WRUI::Bad, TEXT("flag"), 20.f, false };
		default: return { WRUI::Frost, Hex(TEXT("0C141B")), WRUI::Frost, TEXT("person"), 22.f, false };
		}
	}

	/** Everything this client knows to put on the map, freshly each frame (actors come and go with relevancy). */
	TArray<FMarker> Gather(const AWRPlayerController* PC)
	{
		TArray<FMarker> Out;
		// The fill-in map: camps, caves, passes, mini-bosses and villages show once you've seen where they are; the major
		// bosses always (their volcano, glacier or spire is seen from afar: the landmarks you steer by).
		const UWRMapRevealComponent* Reveal = PC ? UWRMapRevealComponent::For(PC->PlayerState) : nullptr;
		const auto WasSeen = [Reveal](const FVector& At) { return !Reveal || Reveal->IsRevealed(FVector2D(At)); };
		for (const FWRPoi& P : FWRPoi::All)
		{
			if (P.Kind != TEXT("boss") && !WasSeen(P.Location)) continue;
			FMarker& M = Out.AddDefaulted_GetRef();
			M.Key = TEXT("poi:") + P.Name;
			M.Name = P.Name;
			M.Kind = P.Kind;
			M.World = P.Location;
			M.Cat = P.Kind == TEXT("camp") ? ECat::Camp : P.Kind == TEXT("cave") ? ECat::Cave : P.Kind.Contains(TEXT("boss")) ? ECat::Boss : ECat::Pass;
			if (M.Cat == ECat::Boss) M.CreatureId = FName(*P.Name.ToLower().Replace(TEXT(" "), TEXT("_")));
		}
		UWorld* World = PC ? PC->GetWorld() : nullptr;
		const APlayerState* PS = PC ? PC->PlayerState : nullptr;
		if (!World || !PS) return Out;
		// Villages, and the shrines you or your clan have found (lit: warm; dark or held: cold) (WRWorldSystems).
		for (TActorIterator<AWRVillage> It(World); It; ++It)
		{
			if (!WasSeen(It->GetActorLocation())) continue;
			FMarker& M = Out.AddDefaulted_GetRef();
			M.Key = TEXT("village:") + It->VillageId.ToString();
			M.Cat = ECat::Shrine;
			M.Kind = TEXT("village");
			M.Name = It->DisplayName;
			M.World = It->GetActorLocation();
			M.Actor = *It;
		}
		const UWRQuestLog* QLog = UWRQuestLog::For(PS);
		for (TActorIterator<AWRShrine> It(World); It; ++It)
		{
			if (!QLog || !QLog->HasFound(It->ShrineId) || It->bGreat) continue;   // a Great Shrine is its village's marker
			FMarker& M = Out.AddDefaulted_GetRef();
			M.Key = TEXT("shrine:") + It->ShrineId.ToString();
			M.Cat = ECat::Shrine;
			M.Kind = TEXT("shrine");
			M.Name = It->DisplayName;
			M.World = It->GetActorLocation();
			M.bMine = It->bLit && !It->bHeld;
			M.Actor = *It;
		}
		// A place a master showed you on your map for a finished quest (world.json quests: "mark" [x, y, z] map metres,
		// "markName"): Yara Kesh shows you the Lid Gate (cooks/biome-sky.md 2.13).
		// (WRWorld::QuestMark: on the round island its own, moved with the land; world.json's are the Old Island's)
		if (QLog)
		{
			for (const FWRQuestRep& Q : QLog->Quests)
			{
				for (int32 i = 0; i < Q.Index; ++i)
				{
					FVector At;
					FString Name;
					if (!WRWorld::QuestMark(Q.Master, i, At, Name)) continue;
					FMarker& M = Out.AddDefaulted_GetRef();
					M.Key = FString::Printf(TEXT("mark:%s:%d"), *Q.Master.ToString(), i);
					M.Cat = ECat::Boss;
					M.Kind = TEXT("mark");
					M.Name = Name;
					M.World = At;
				}
			}
		}
		const FString Me = PS->GetPlayerName();
		for (TActorIterator<AWRHearth> It(World); It; ++It)
		{
			// A Hearth belongs to whoever placed the piece it stands on (its owner actor, which replicates).
			const AWRBuildPiece* Piece = Cast<AWRBuildPiece>(It->GetOwner());
			if (!Piece || Piece->OwnerName != Me) continue;
			FMarker& M = Out.AddDefaulted_GetRef();
			M.Key = FString::Printf(TEXT("hearth:%d,%d"), FMath::RoundToInt(It->GetActorLocation().X / 100.f), FMath::RoundToInt(It->GetActorLocation().Y / 100.f));
			M.Cat = ECat::Base;
			M.Name = TEXT("Your Hearth");
			M.World = It->GetActorLocation();
			M.bMine = true;
			M.Actor = *It;
		}
		// Your beds and your clan's (the server sends their list: they don't replicate from across the island).
		if (const AWRPlayerState* WPS = Cast<AWRPlayerState>(PS))
		{
			for (const FWRBedSpot& B : WPS->Beds)
			{
				FMarker& M = Out.AddDefaulted_GetRef();
				M.Key = FString::Printf(TEXT("bed:%d,%d"), FMath::RoundToInt(B.At.X / 100.f), FMath::RoundToInt(B.At.Y / 100.f));
				M.Cat = ECat::Bed;
				M.Name = B.Name;
				M.Kind = B.bBedroll ? TEXT("bedroll") : TEXT("bed");
				M.World = B.At;
				M.bMine = !B.bClan;
			}
		}
		for (TActorIterator<AWRCreature> It(World); It; ++It)
		{
			if (!It->IsAlive() || !It->IsTamed() || It->GetTameOwner() != Me) continue;
			FMarker& M = Out.AddDefaulted_GetRef();
			M.Key = TEXT("tame:") + It->GetName();
			M.Cat = ECat::Tame;
			M.Name = It->GetDisplayLabel();
			M.World = It->GetActorLocation();
			M.CreatureId = It->CreatureId;
			M.bMine = true;
			M.Actor = *It;
		}
		const APawn* Viewer = PC->GetPawn();
		for (TActorIterator<AWRClaimTotem> It(World); It; ++It)
		{
			// Every claim reaches every player now (for your own base's sake); someone else's shows only once you're
			// near it, as when they replicated only within 150 m: the map doesn't give away bases across the island.
			if (It->OwnerName != Me && (!Viewer || FVector::Dist2D(Viewer->GetActorLocation(), It->GetActorLocation()) > 15000.f)) continue;
			FMarker& M = Out.AddDefaulted_GetRef();
			M.Key = FString::Printf(TEXT("claim:%d,%d"), FMath::RoundToInt(It->GetActorLocation().X / 100.f), FMath::RoundToInt(It->GetActorLocation().Y / 100.f));
			M.Cat = ECat::Claim;
			M.bMine = It->OwnerName == Me;
			M.Name = M.bMine ? TEXT("Your land claim") : FString::Printf(TEXT("%s's claim"), *It->OwnerName);
			// Under attack: its bell rang within raiding.bell.pingSeconds (the totem's replicated strike time).
			if (const AGameStateBase* GS = World->GetGameState(); GS && GS->GetServerWorldTimeSeconds() - It->BellRungAt < WRTune(TEXT("raiding.bell.pingSeconds"), 60.f))
			{
				M.Kind = TEXT("attacked");
				M.Name += TEXT(": UNDER ATTACK");
			}
			M.World = It->GetActorLocation();
			M.Radius = It->Radius;
			M.Actor = *It;
			M.Sigil = ClaimSigil(World, *It);
		}
		for (TActorIterator<AWRCharacter> It(World); It; ++It)
		{
			if (*It == PC->GetPawn() || !It->IsAlive() || !It->GetPlayerState()) continue;
			FMarker& M = Out.AddDefaulted_GetRef();
			M.Key = TEXT("player:") + It->GetPlayerState()->GetPlayerName();
			M.Cat = ECat::Player;
			M.Name = It->GetPlayerState()->GetPlayerName();
			M.World = It->GetActorLocation();
			M.Actor = *It;
		}
		// A vision (WRUIMap::Flash): its places pulse for its seconds, then they're gone (the map never keeps them).
		{
			const FMapFlash& Fl = MapFlash();
			const double T = FPlatformTime::Seconds();
			if (T < Fl.Until)
			{
				for (int32 i = 0; i < Fl.Where.Num(); ++i)
				{
					FMarker& M = Out.AddDefaulted_GetRef();
					M.Key = FString::Printf(TEXT("vision:%d"), i);
					M.Cat = ECat::Shrine;
					M.Kind = TEXT("vision");
					M.Name = Fl.Name;
					M.World = Fl.Where[i];
					M.Alpha = 0.55f + 0.45f * FMath::Abs(FMath::Sin(float(T - Fl.From) * 4.f));
				}
			}
		}
		// Remember what's yours; keep showing it out of range, and forget it only when you're close enough that it
		// would replicate and it doesn't (it's gone).
		TMap<FString, FMarker>& Known = State().Known;
		TSet<FString> Seen;
		for (const FMarker& M : Out)
		{
			if (M.bMine && (M.Cat == ECat::Base || M.Cat == ECat::Claim)) { Known.Add(M.Key, M); Seen.Add(M.Key); }
		}
		const APawn* Pawn = PC->GetPawn();
		for (auto It = Known.CreateIterator(); It; ++It)
		{
			if (Seen.Contains(It.Key())) continue;
			if (Pawn && FVector::Dist2D(Pawn->GetActorLocation(), It.Value().World) < 12000.f) { It.RemoveCurrent(); continue; }
			FMarker& M = Out.Add_GetRef(It.Value());
			M.Actor = nullptr;
		}
		return Out;
	}

	FString CatName(ECat C)
	{
		static const TCHAR* Names[] = { TEXT("Camps"), TEXT("Caves"), TEXT("Bosses"), TEXT("Passes"), TEXT("Shrines & villages"), TEXT("Your base"), TEXT("Beds"), TEXT("Tames"), TEXT("Land claims"), TEXT("Other players") };
		return Names[static_cast<int32>(C)];
	}

	/** The picture and everything on it; wheel zooms about the cursor, drag pans, click picks a marker. */
	class SWRMapView : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWRMapView) {}
			SLATE_ARGUMENT(TWeakObjectPtr<AWRPlayerController>, PC)
			/** Its own view (zoom, centre, filters) instead of the journal map's. */
			SLATE_ARGUMENT(TSharedPtr<FMapState>, ViewState)
			/** Only these markers, every one named, and no "you" (the death screen: the places to wake). */
			SLATE_ARGUMENT(TFunction<TArray<FMarker>()>, Markers)
			/** A click on a marker calls this instead of picking it for the details panel. */
			SLATE_ARGUMENT(TFunction<void(const FString&)>, OnPick)
			/** The marker drawn as chosen. */
			SLATE_ARGUMENT(TFunction<FString()>, Chosen)
			/** Where you fell, drawn as a pin (unset: none). */
			SLATE_ARGUMENT(TFunction<FVector()>, Fell)
			/** When it changes, frame every marker (and where you fell) again. */
			SLATE_ARGUMENT(TFunction<int32()>, FitVersion)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			PC = InArgs._PC;
			OwnedState = InArgs._ViewState;
			ViewState = OwnedState.IsValid() ? OwnedState.Get() : &State();
			MarkersFn = InArgs._Markers;
			OnPick = InArgs._OnPick;
			Chosen = InArgs._Chosen;
			Fell = InArgs._Fell;
			FitVersion = InArgs._FitVersion;
			SetClipping(EWidgetClipping::ClipToBounds);
		}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(862.f, 678.f) * U; }

		FMapState& View() const { return *ViewState; }
		TArray<FMarker> Markers() const { return MarkersFn ? MarkersFn() : Gather(PC.Get()); }

		// --- view maths
		static float Frac(float W) { return (W - MapMin()) / MapSize(); }
		FVector2D ToLocal(const FVector& W, const FVector2D& Size) const
		{
			const FMapState& S = View();
			const float Img = Size.Y * S.Zoom;
			return FVector2D((Frac(W.X) - Frac(S.Centre.X)) * Img, (Frac(W.Y) - Frac(S.Centre.Y)) * Img) + Size * 0.5f;
		}
		FVector2D ToWorld(const FVector2D& L, const FVector2D& Size) const
		{
			const FMapState& S = View();
			const float Img = Size.Y * S.Zoom;
			const FVector2D F = (L - Size * 0.5f) / Img + FVector2D(Frac(S.Centre.X), Frac(S.Centre.Y));
			return F * MapSize() + FVector2D(MapMin(), MapMin());
		}
		static void Clamp(FMapState& S)
		{
			S.Zoom = FMath::Clamp(S.Zoom, 1.f, S.ZoomLimit);
			S.Centre.X = FMath::Clamp(S.Centre.X, MapMin(), MapMin() + MapSize());
			S.Centre.Y = FMath::Clamp(S.Centre.Y, MapMin(), MapMin() + MapSize());
		}
		static void ZoomBy(FMapState& S, float Factor) { S.Zoom *= Factor; Clamp(S); }

		/** Frame the markers (and where you fell) once per FitVersion: centred on them, as close as they all fit. */
		virtual void Tick(const FGeometry& Geo, const double Time, const float Delta) override
		{
			if (!FitVersion) return;
			const int32 Version = FitVersion();
			const FVector2D Size = Geo.GetLocalSize();
			if (Version == FittedFor || Size.X < 10.f || Size.Y < 10.f) return;
			FittedFor = Version;
			FBox2D Box(ForceInit);
			for (const FMarker& M : Markers()) Box += FVector2D(M.World.X, M.World.Y);
			if (Fell) { const FVector F = Fell(); Box += FVector2D(F.X, F.Y); }
			if (!Box.bIsValid) return;
			// At least 150 m across, so a bed beside where you fell isn't blown up past the map's detail.
			const FVector2D Extent = FVector2D::Max(Box.GetSize(), FVector2D(15000.f, 15000.f));
			FMapState& S = View();
			S.Centre = Box.GetCenter();
			S.Zoom = FMath::Min(0.8f * Size.X * MapSize() / (Extent.X * Size.Y), 0.72f * MapSize() / Extent.Y);
			Clamp(S);
		}

		virtual FReply OnMouseWheel(const FGeometry& Geo, const FPointerEvent& Event) override
		{
			// Keep the point under the cursor where it is.
			const FVector2D Size = Geo.GetLocalSize();
			const FVector2D L = Geo.AbsoluteToLocal(Event.GetScreenSpacePosition());
			const FVector2D Before = ToWorld(L, Size);
			View().Zoom *= Event.GetWheelDelta() > 0.f ? 1.25f : 0.8f;
			Clamp(View());
			const FVector2D After = ToWorld(L, Size);
			View().Centre += Before - After;
			Clamp(View());
			return FReply::Handled();
		}
		virtual FReply OnMouseButtonDown(const FGeometry& Geo, const FPointerEvent& Event) override
		{
			// Right-click on the journal map: your waypoint there (or, on the one you have, off). Not on the death screen.
			if (Event.GetEffectingButton() == EKeys::RightMouseButton && !MarkersFn && PC.IsValid())
			{
				const FVector2D L = Geo.AbsoluteToLocal(Event.GetScreenSpacePosition());
				FVector Have;
				// On your waypoint: off. On a pin: its card. Anywhere else: the card to pin it or set the waypoint there.
				if (WRUIMap::GetWaypoint(PC->GetWorld(), Have) && FVector2D::Distance(ToLocal(Have, Geo.GetLocalSize()), L) < 16.f * U)
				{
					WRUIMap::ClearWaypoint();
					PinCard().bOpen = false;
					return FReply::Handled();
				}
				FPinCard& Card = PinCard();
				Card = FPinCard();
				Card.bOpen = true;
				Card.Local = L;
				Card.World = ToWorld(L, Geo.GetLocalSize());
				const TArray<WRUIMap::FPin>& Pins = PinsFor(PC->GetWorld());
				for (int32 i = 0; i < Pins.Num(); ++i)
				{
					if (FVector2D::Distance(ToLocal(FVector(Pins[i].Where, 0.f), Geo.GetLocalSize()), L) < 14.f * U)
					{
						Card.Index = i;
						Card.World = Pins[i].Where;
						Card.Glyph = Pins[i].Glyph;
						break;
					}
				}
				// Not one of yours: a clanmate's (when they're shown) opens its read-only card.
				if (Card.Index < 0 && WRClanPins::ShowClan())
				{
					const TArray<FWRSharedPin>& Clan = WRClanPins::Clan(PC->GetWorld());
					for (int32 i = 0; i < Clan.Num(); ++i)
					{
						if (FVector2D::Distance(ToLocal(FVector(Clan[i].Where, 0.f), Geo.GetLocalSize()), L) < 13.f * U)
						{
							Card.Clan = i;
							Card.ClanPin = Clan[i];
							Card.World = Clan[i].Where;
							Card.Glyph = Clan[i].Glyph;
							break;
						}
					}
				}
				WRSound::PlayUI(nullptr, TEXT("ui.click"));
				return FReply::Handled();
			}
			if (Event.GetEffectingButton() != EKeys::LeftMouseButton) return FReply::Unhandled();
			bDown = true;
			bDragged = false;
			DownAt = LastAt = Event.GetScreenSpacePosition();
			return FReply::Handled().CaptureMouse(SharedThis(this));
		}
		virtual FReply OnMouseMove(const FGeometry& Geo, const FPointerEvent& Event) override
		{
			const FVector2D Size = Geo.GetLocalSize();
			MouseLocal = Geo.AbsoluteToLocal(Event.GetScreenSpacePosition());
			if (bDown && HasMouseCapture())
			{
				if (FVector2D::Distance(Event.GetScreenSpacePosition(), DownAt) > 4.f) bDragged = true;
				if (bDragged)
				{
					const FVector2D DL = Geo.AbsoluteToLocal(Event.GetScreenSpacePosition()) - Geo.AbsoluteToLocal(LastAt);
					View().Centre -= DL / (Size.Y * View().Zoom) * MapSize();
					Clamp(View());
				}
				LastAt = Event.GetScreenSpacePosition();
				return FReply::Handled();
			}
			return FReply::Unhandled();
		}
		virtual FReply OnMouseButtonUp(const FGeometry& Geo, const FPointerEvent& Event) override
		{
			if (!bDown) return FReply::Unhandled();
			bDown = false;
			if (!bDragged)
			{
				const FString Hit = MarkerAt(Geo.AbsoluteToLocal(Event.GetScreenSpacePosition()), Geo.GetLocalSize());
				if (!Hit.IsEmpty() && OnPick) OnPick(Hit);
				else if (!Hit.IsEmpty()) { View().Selected = Hit; View().bPicked = true; }
			}
			return FReply::Handled().ReleaseMouseCapture();
		}
		virtual void OnMouseLeave(const FPointerEvent& Event) override { MouseLocal = FVector2D(-1e6f, -1e6f); }
		virtual FCursorReply OnCursorQuery(const FGeometry& Geo, const FPointerEvent& Event) const override
		{
			return FCursorReply::Cursor(bDragged && bDown ? EMouseCursor::GrabHandClosed : !MarkerAt(MouseLocal, Geo.GetLocalSize()).IsEmpty() ? EMouseCursor::Hand : EMouseCursor::GrabHand);
		}

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
		{
			const FVector2D Size = Geo.GetLocalSize();
			const FMapState& S = View();
			// Tests find the markers of the map drawn last on the screen (WRUIMap::FindMarkerOnScreen).
			LastPaintFrame = GFrameCounter;
			LastPainted() = SharedThis(this);
			const auto Box = [&](int32 L, const FVector2D& Pos, const FVector2D& Sz, const FSlateBrush* B, const FLinearColor& Tint = FLinearColor::White)
			{
				FSlateDrawElement::MakeBox(Out, L, Geo.ToPaintGeometry(Sz, FSlateLayoutTransform(Pos)), B, ESlateDrawEffect::None, B && Tint == FLinearColor::White ? B->TintColor.GetSpecifiedColor() : Tint);
			};
			const auto Text = [&](int32 L, const FText& T, const FSlateFontInfo& F, const FVector2D& Pos, const FLinearColor& C, bool bShadow)
			{
				const FVector2D TS = Measure(T, F);
				if (bShadow) FSlateDrawElement::MakeText(Out, L, Geo.ToPaintGeometry(TS, FSlateLayoutTransform(Pos + FVector2D(1.f, 1.f))), T, F, ESlateDrawEffect::None, WRUI::Shadow);
				FSlateDrawElement::MakeText(Out, L + 1, Geo.ToPaintGeometry(TS, FSlateLayoutTransform(Pos)), T, F, ESlateDrawEffect::None, C);
			};
			// Inside a portal's fold the map shows only the fold: the rooms you've walked into, drawn as you go (no chests,
			// no exits marked: cooks/build-portals-artifacts.md 2.5), the entry stone and you.
			if (const AWRFold* Fold = PC.IsValid() ? WRPortals::FoldOf(PC.Get()) : nullptr)
			{
				Box(Layer, FVector2D::ZeroVector, Size, WRUI::White(), Hex(TEXT("100C0A")));
				const TArray<int32> Seen = WRPortals::SeenRooms(PC.Get());
				FBox2D All(ForceInit);
				for (int32 i = 0; i < Fold->Rooms.Num(); ++i)
				{
					const FWRFoldRoomRep& R = Fold->Rooms[i];
					const FTransform F = Fold->RoomFrame(i);
					All += FVector2D(F.TransformPosition(FVector(0.f, -R.D * 0.5f, 0.f)));
					All += FVector2D(F.TransformPosition(FVector(R.W, R.D * 0.5f, 0.f)));
				}
				const FVector2D Span = All.GetSize();
				const float Fit = FMath::Min((Size.X - 80.f) / FMath::Max(1.0, Span.X), (Size.Y - 80.f) / FMath::Max(1.0, Span.Y));
				const auto Map = [&](const FVector& W) { return FVector2D(40.f, 40.f) + (FVector2D(W) - All.Min) * Fit + FVector2D((Size.X - 80.f - Span.X * Fit) * 0.5f, (Size.Y - 80.f - Span.Y * Fit) * 0.5f); };
				const FLinearColor Edge = FLinearColor(WRPortals::RankColour(Fold->Rank));
				for (const int32 i : Seen)
				{
					if (!Fold->Rooms.IsValidIndex(i)) continue;
					const FWRFoldRoomRep& R = Fold->Rooms[i];
					const FTransform F = Fold->RoomFrame(i);
					const FVector2D A = Map(F.TransformPosition(FVector(0.f, -R.D * 0.5f, 0.f))), B = Map(F.TransformPosition(FVector(R.W, R.D * 0.5f, 0.f)));
					const FVector2D Min(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y)), Max(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y));
					Box(Layer + 1, Min, Max - Min, WRUI::White(), FLinearColor(0.16f, 0.13f, 0.1f, 1.f));
					for (const FVector2D& E : { FVector2D(Max.X - Min.X, 2.f), FVector2D(2.f, Max.Y - Min.Y) })
					{
						Box(Layer + 2, Min, E, WRUI::White(), Edge);
						Box(Layer + 2, Max - E, E, WRUI::White(), Edge);
					}
					if (const TSharedPtr<FJsonObject> Row = Fold->RoomRow(i))
					{
						FString Name;
						Row->TryGetStringField(TEXT("name"), Name);
						const FText T = FText::FromString(Name);
						const FSlateFontInfo Font = WRUI::Body(12, 600);
						const FVector2D TS = Measure(T, Font);
						if (TS.X < Max.X - Min.X) Text(Layer + 3, T, Font, (Min + Max) * 0.5f - TS * 0.5f, WRUI::Ink2, true);
					}
				}
				Box(Layer + 4, Map(Fold->EntryPoint()) - FVector2D(5.f), FVector2D(10.f), WRUI::White(), Edge);
				if (const APawn* Me = PC->GetPawn()) Box(Layer + 5, Map(Me->GetActorLocation()) - FVector2D(6.f), FVector2D(12.f), WRUI::White(), WRUI::Brass);
				Text(Layer + 6, FText::FromString(WRPortals::HudLine(PC.Get())), WRUI::Caps(13), FVector2D(24.f, 16.f), WRUI::Ink, true);
				return Layer + 7;
			}
			// Sea, then the island picture.
			Box(Layer, FVector2D::ZeroVector, Size, WRUI::White(), Hex(TEXT("18242E")));
			const float Img = Size.Y * S.Zoom;
			const FVector2D ImgPos = ToLocal(FVector(MapMin(), MapMin(), 0.f), Size);
			if (const FSlateBrush* Map = WRUI::Image(WRMapPicture::Image()))
			{
				FSlateDrawElement::MakeBox(Out, Layer + 1, Geo.ToPaintGeometry(FVector2D(Img, Img), FSlateLayoutTransform(ImgPos)), Map);
			}
			// The fill-in map: where you haven't been lies under the fog (the coast and mountains faintly through).
			float CoverCm = MapSize();
			if (const FSlateBrush* Fog = PC.IsValid() ? FogBrush(UWRMapRevealComponent::For(PC->PlayerState), CoverCm) : nullptr)
			{
				const float FogPx = Img * CoverCm / MapSize();
				FSlateDrawElement::MakeBox(Out, Layer + 1, Geo.ToPaintGeometry(FVector2D(FogPx, FogPx), FSlateLayoutTransform(ImgPos)), Fog);
			}
			// A 500 m grid over everything.
			const float Step = 50000.f;
			for (float W = 0.f; W <= MapSize() * 0.5f; W += Step)
			{
				for (const float Sign : { -1.f, 1.f })
				{
					if (W == 0.f && Sign < 0.f) continue;
					const FVector2D A = ToLocal(FVector(Sign * W, Sign * W, 0.f), Size);
					FSlateDrawElement::MakeBox(Out, Layer + 2, Geo.ToPaintGeometry(FVector2D(1.f, Size.Y), FSlateLayoutTransform(FVector2D(A.X, 0.f))), WRUI::White(), ESlateDrawEffect::None, WRUI::Alpha(WRUI::Ink, 0.07f));
					FSlateDrawElement::MakeBox(Out, Layer + 2, Geo.ToPaintGeometry(FVector2D(Size.X, 1.f), FSlateLayoutTransform(FVector2D(0.f, A.Y))), WRUI::White(), ESlateDrawEffect::None, WRUI::Alpha(WRUI::Ink, 0.07f));
					FSlateDrawElement::MakeBox(Out, Layer + 2, Geo.ToPaintGeometry(FVector2D(1.f, Img), FSlateLayoutTransform(FVector2D(A.X, ImgPos.Y))), WRUI::White(), ESlateDrawEffect::None, FLinearColor(0.008f, 0.005f, 0.002f, 0.22f));
					FSlateDrawElement::MakeBox(Out, Layer + 2, Geo.ToPaintGeometry(FVector2D(Img, 1.f), FSlateLayoutTransform(FVector2D(ImgPos.X, A.Y))), WRUI::White(), ESlateDrawEffect::None, FLinearColor(0.008f, 0.005f, 0.002f, 0.22f));
				}
			}
			// Region names, carved into the picture.
			const FSlateFontInfo RegionFont = WRUI::Title(FMath::Min(30, FMath::RoundToInt(14.f + 2.f * (S.Zoom - 1.f))));
			const auto Region = [&](const TCHAR* Name, const FVector& At, const FLinearColor& C)
			{
				const FText T = FText::FromString(Name);
				const FVector2D TS = Measure(T, RegionFont);
				Text(Layer + 3, T, RegionFont, ToLocal(At, Size) - TS * 0.5f, C, false);
			};
			Region(TEXT("V  O  L  C  A  N  I  C"), FVector(-56600.f, 113400.f, 0.f), FLinearColor(1.f, 0.82f, 0.6f, 0.55f));
			Region(TEXT("T  U  N  D  R  A"), FVector(78400.f, -101600.f, 0.f), FLinearColor(0.02f, 0.05f, 0.1f, 0.55f));

			const TArray<FMarker> All = Markers();
			const FString Hover = MarkerAt(MouseLocal, Size);
			const FString Pick = Chosen ? Chosen() : FString();
			int32 L = Layer + 6;
			// On the death screen every place is named: names go where nothing else is (markers, names already placed).
			TArray<FSlateRect> Taken;
			const auto IsFree = [&Taken](const FSlateRect& R) { return !Taken.ContainsByPredicate([&R](const FSlateRect& O) { return FSlateRect::DoRectanglesIntersect(R, O); }); };
			// The first spot round a marker (centre C, size D) where a name of size TS is clear of what's there: below or
			// above first, then the sides and corners, then the same a little farther out. That spot is taken then.
			// (TryPlaceName: the same, false and nothing taken when no spot is clear.)
			const auto TryPlaceName = [&Taken, &IsFree](const FVector2D& C, float D, const FVector2D& TS, const FVector2D& Pad, bool bBelowFirst, FVector2D& Out)
			{
				for (const float Extra : { 0.f, 14.f })
				{
					const float R = D * 0.5f + 4.f + Extra, K = R * 0.7f;
					const FVector2D Below = C + FVector2D(-TS.X * 0.5f, R), Above = C + FVector2D(-TS.X * 0.5f, -R - TS.Y);
					const FVector2D Right = C + FVector2D(R + 4.f, -TS.Y * 0.5f), Left = C + FVector2D(-R - 4.f - TS.X, -TS.Y * 0.5f);
					const FVector2D BR = C + FVector2D(K, K), BL = C + FVector2D(-K - TS.X, K), AR = C + FVector2D(K, -K - TS.Y), AL = C + FVector2D(-K - TS.X, -K - TS.Y);
					for (const FVector2D& Try : bBelowFirst ? TArray<FVector2D>{ Below, Above, Right, Left, BR, BL, AR, AL } : TArray<FVector2D>{ Above, Below, Left, Right, AL, AR, BL, BR })
					{
						if (IsFree(FSlateRect(Try - Pad, Try + TS + Pad))) { Taken.Add(FSlateRect(Try - Pad, Try + TS + Pad)); Out = Try; return true; }
					}
				}
				return false;
			};
			const auto PlaceName = [&Taken, &IsFree](const FVector2D& C, float D, const FVector2D& TS, const FVector2D& Pad, bool bBelowFirst)
			{
				TArray<FVector2D> Tries;
				for (const float Extra : { 0.f, 14.f })
				{
					const float R = D * 0.5f + 4.f + Extra, K = R * 0.7f;
					const FVector2D Below = C + FVector2D(-TS.X * 0.5f, R), Above = C + FVector2D(-TS.X * 0.5f, -R - TS.Y);
					const FVector2D Right = C + FVector2D(R + 4.f, -TS.Y * 0.5f), Left = C + FVector2D(-R - 4.f - TS.X, -TS.Y * 0.5f);
					const FVector2D BR = C + FVector2D(K, K), BL = C + FVector2D(-K - TS.X, K), AR = C + FVector2D(K, -K - TS.Y), AL = C + FVector2D(-K - TS.X, -K - TS.Y);
					Tries.Append(bBelowFirst ? TArray<FVector2D>{ Below, Above, Right, Left, BR, BL, AR, AL } : TArray<FVector2D>{ Above, Below, Left, Right, AL, AR, BL, BR });
				}
				FVector2D Pos = Tries[0];
				for (const FVector2D& Try : Tries)
				{
					if (IsFree(FSlateRect(Try - Pad, Try + TS + Pad))) { Pos = Try; break; }
				}
				Taken.Add(FSlateRect(Pos - Pad, Pos + TS + Pad));
				return Pos;
			};
			// (12-07: the journal's map put every camp's, shrine's and boss's name under its marker whatever was there; zoomed
			// out on the Old Island, Vulkarn's and Skaldrith's ran into one, and three camps' names were stacked on a village's.)
			{
				for (const FMarker& M : All)
				{
					if (!MarkersFn && !S.bShow[static_cast<int32>(M.Cat)]) continue;
					const FVector2D C = ToLocal(M.World, Size);
					const bool bChosen = !Pick.IsEmpty() && M.Key == Pick;
					const float R = LookFor(M).Size * U * (bChosen ? 0.65f : 0.5f) + (bChosen ? 12.f : 0.f);
					Taken.Add(FSlateRect(C - FVector2D(R), C + FVector2D(R)));
				}
			}
			// Where you fell: a red pin under the places to wake.
			if (Fell)
			{
				const FVector2D C = ToLocal(Fell(), Size);
				const float D = 20.f * U;
				Box(L, C - FVector2D(D * 0.5f + 1.f), FVector2D(D + 2.f), WRUI::Box(FLinearColor::Black, D * 0.5f + 1.f));
				Box(L + 1, C - FVector2D(D * 0.5f), FVector2D(D), WRUI::Box(FLinearColor(0.06f, 0.012f, 0.008f, 0.94f), D * 0.5f, WRUI::Ember, 1.5f));
				Box(L + 2, C - FVector2D(D * 0.3f), FVector2D(D * 0.6f), Glyph(TEXT("map_pin")), WRUI::Ember);
				const FSlateFontInfo F = WRUI::Body(11, 700);
				const FText T = LOCTEXT("WhereYouFell", "Where you fell");
				const FVector2D TS = Measure(T, F);
				Taken.Add(FSlateRect(C - FVector2D(D * 0.5f), C + FVector2D(D * 0.5f)));
				Text(L + 3, T, F, PlaceName(C, D, TS, FVector2D(2.f), false), Hex(TEXT("F2A48C")), true);
			}
			// Claims: their reach as a ring.
			for (const FMarker& M : All)
			{
				if (M.Cat != ECat::Claim || !S.bShow[static_cast<int32>(ECat::Claim)]) continue;
				const FVector2D C = ToLocal(M.World, Size);
				const float R = M.Radius / MapSize() * Img;
				TArray<FVector2f> Ring;
				for (int32 i = 0; i <= 64; ++i) { const float A = 2.f * PI * i / 64.f; Ring.Add(FVector2f(C + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R)); }
				FSlateDrawElement::MakeLines(Out, L, Geo.ToPaintGeometry(), Ring, ESlateDrawEffect::None, WRUI::Alpha(M.bMine ? WRUI::Brass : WRUI::Bad, 0.75f), true, 2.f);
			}
			// Names, gathered with the markers and placed after them, the ones that matter most first: what you point at or
			// chose, the great bosses, the rest of the bosses, people and tames, shrines and villages, camps. Each takes the
			// first clear spot round its marker; when none is clear, a lesser name waits for the pointer (all of them stay
			// on the death screen, where every place to wake is named).
			struct FLabel { FText T; FSlateFontInfo F; FVector2D C; float D = 0.f; FVector2D TS; FVector2D SidePos; bool bSide = false; bool bMajor = false; bool bMust = false; int32 Rank = 9; FLinearColor TextC; };
			TArray<FLabel> Labels;
			// Markers, small things first so bosses sit on top.
			const ECat Order[] = { ECat::Cave, ECat::Pass, ECat::Claim, ECat::Shrine, ECat::Camp, ECat::Boss, ECat::Base, ECat::Bed, ECat::Tame, ECat::Player };
			for (const ECat Cat : Order)
			{
				if (!S.bShow[static_cast<int32>(Cat)]) continue;
				for (const FMarker& M : All)
				{
					if (M.Cat != Cat) continue;
					FCatLook Lk = LookFor(M);
					Lk.Ring.A *= M.Alpha;
					Lk.Fill.A *= M.Alpha;
					Lk.Icon.A *= M.Alpha;
					const FVector2D C = ToLocal(M.World, Size);
					const bool bChosen = !Pick.IsEmpty() && M.Key == Pick;
					// The chosen place to wake stands out: bigger, in a brass halo.
					const float D = Lk.Size * U * (bChosen ? 1.3f : 1.f);
					const bool bMajor = M.Kind == TEXT("boss");
					const bool bHot = M.Key == Hover || M.Key == S.Selected || bChosen;
					if (bMajor) Box(L, C - FVector2D(D * 0.75f), FVector2D(D * 1.5f), WRUI::Box(WRUI::Alpha(Lk.Ring, 0.22f), D * 0.75f));
					if (bChosen) Box(L, C - FVector2D(D * 0.5f + 12.f), FVector2D(D + 24.f), WRUI::Box(WRUI::Alpha(WRUI::Brass, 0.2f), D * 0.5f + 12.f));
					if (bHot) Box(L, C - FVector2D(D * 0.5f + 5.f), FVector2D(D + 10.f), WRUI::Box(FLinearColor::Transparent, Lk.bSquare ? 8.f : D * 0.5f + 5.f, WRUI::Brass, bChosen ? 2.5f : 2.f));
					Box(L + 1, C - FVector2D(D * 0.5f + 1.f), FVector2D(D + 2.f), WRUI::Box(FLinearColor(0.f, 0.f, 0.f, M.Alpha), Lk.bSquare ? 6.f : D * 0.5f + 1.f));
					Box(L + 2, C - FVector2D(D * 0.5f), FVector2D(D), WRUI::Box(Lk.Fill, Lk.bSquare ? 5.f : D * 0.5f, Lk.Ring, bMajor ? 2.f : 1.5f));
					const float G = D * (bMajor ? 0.64f : 0.6f);
					const TArray<FString> SigilRows = Cat == ECat::Claim && !M.Sigil.IsNone() ? WRDeeds::Sigil(M.Sigil) : TArray<FString>();
					if (SigilRows.Num() > 0)
					{
						// A claim under a boss's sigil: the sigil's woven grid in place of the claim glyph.
						int32 Cols = 0;
						for (const FString& Rw : SigilRows) Cols = FMath::Max(Cols, Rw.Len());
						const float Cell = G / FMath::Max(SigilRows.Num(), FMath::Max(1, Cols));
						const FVector2D O = C - FVector2D(Cell * Cols, Cell * SigilRows.Num()) * 0.5f;
						for (int32 y = 0; y < SigilRows.Num(); ++y)
							for (int32 x = 0; x < SigilRows[y].Len(); ++x)
								if (SigilRows[y][x] == TEXT('#')) Box(L + 3, O + FVector2D(x * Cell, y * Cell), FVector2D(Cell * 0.9f), WRUI::White(), Lk.Icon);
					}
					else Box(L + 3, C - FVector2D(G * 0.5f), FVector2D(G), Glyph(Lk.Glyph), Lk.Icon);
					// Names: camps and bosses always, the rest when you point at them (on the death screen, all of them).
					const bool bLabel = MarkersFn || Cat == ECat::Camp || Cat == ECat::Shrine || Cat == ECat::Boss || Cat == ECat::Tame || Cat == ECat::Player || bHot;
					if (!bLabel) continue;
					const FSlateFontInfo F = bMajor ? WRUI::Title(13) : WRUI::Body(11, 800);
					// (Alegreya Sans ExtraBold's space is 0.145 em: at 11 on a 1280x720 screen about a pixel and a half, and
					// "Volcanic camp 1", "Obsidian Warden" read as one word, 12-08. Its labels take two.)
					const FText T = FText::FromString(bMajor ? M.Name.ToUpper() : M.Name.Replace(TEXT(" "), TEXT("  ")));
					const FVector2D TS = Measure(T, F);
					const bool bSide = Cat == ECat::Tame || Cat == ECat::Player;
					// Side names go seaward (left in the west half, right in the east), away from the bosses on the ridge.
					const float SideX = M.World.X < 0.f ? -D * 0.5f - 5.f - TS.X : D * 0.5f + 5.f;
					FLinearColor TextC = bChosen ? Hex(TEXT("F0D49B")) : bMajor ? Hex(TEXT("FFB7A0")) : Cat == ECat::Camp ? Hex(TEXT("E2F2D2")) : M.Kind == TEXT("mini-boss") ? Hex(TEXT("F4D99C")) : Cat == ECat::Tame || Cat == ECat::Base ? Hex(TEXT("F0D49B")) : WRUI::Ink;
					TextC.A *= M.Alpha;
					FLabel& Lb = Labels.AddDefaulted_GetRef();
					Lb.T = T; Lb.F = F; Lb.C = C; Lb.D = D; Lb.TS = TS; Lb.SidePos = C + FVector2D(SideX, -TS.Y * 0.5f); Lb.bSide = bSide; Lb.bMajor = bMajor; Lb.TextC = TextC;
					Lb.bMust = MarkersFn || bHot || bMajor;
					Lb.Rank = bHot ? 0 : bMajor ? 1 : Cat == ECat::Boss ? 2 : bSide ? 3 : Cat == ECat::Shrine ? 4 : Cat == ECat::Camp ? 5 : 6;
				}
			}
			Labels.StableSort([](const FLabel& A, const FLabel& B) { return A.Rank < B.Rank; });
			for (const FLabel& Lb : Labels)
			{
				FVector2D Pos;
				const FVector2D Pad(Lb.bSide ? 2.f : 6.f, 1.f);
				if (Lb.bSide && IsFree(FSlateRect(Lb.SidePos - Pad, Lb.SidePos + Lb.TS + Pad))) { Pos = Lb.SidePos; Taken.Add(FSlateRect(Pos - Pad, Pos + Lb.TS + Pad)); }
				else if (!TryPlaceName(Lb.C, Lb.D, Lb.TS, Pad, true, Pos))
				{
					if (!Lb.bMust) continue;
					Pos = Lb.bSide ? Lb.SidePos : PlaceName(Lb.C, Lb.D, Lb.TS, Pad, true);
				}
				if (!Lb.bSide)
				{
					Box(L + 4, Pos - FVector2D(6.f, 1.f), Lb.TS + FVector2D(12.f, 2.f), Lb.bMajor ? WRUI::Box(FLinearColor(0.09f, 0.025f, 0.01f, 0.8f), 3.f, WRUI::Alpha(Hex(TEXT("EC6A48")), 0.45f), 1.f) : WRUI::Box(FLinearColor(0.03f, 0.035f, 0.03f, 0.65f), 3.f));
				}
				Text(L + 5, Lb.T, Lb.F, Pos, Lb.TextC, true);
			}
			// Your pins: a dark brass-rimmed badge with its glyph; the label under it once zoomed in (or hovered).
			if (!MarkersFn && PC.IsValid())
			{
				const TArray<WRUIMap::FPin>& Pins = PinsFor(PC->GetWorld());
				for (int32 i = 0; i < Pins.Num(); ++i)
				{
					const FVector2D C = ToLocal(FVector(Pins[i].Where, 0.f), Size);
					if (C.X < -30.f || C.Y < -30.f || C.X > Size.X + 30.f || C.Y > Size.Y + 30.f) continue;
					const float D = 22.f * U;
					const bool bHot = FVector2D::Distance(C, MouseLocal) < 14.f * U || (PinCard().bOpen && PinCard().Index == i);
					Box(L + 5, C - FVector2D(D * 0.5f + 1.f), FVector2D(D + 2.f), WRUI::Box(FLinearColor::Black, D * 0.5f + 1.f));
					Box(L + 5, C - FVector2D(D * 0.5f), FVector2D(D), WRUI::Box(FLinearColor(0.07f, 0.045f, 0.012f, 0.95f), D * 0.5f, bHot ? Hex(TEXT("F0D49B")) : WRUI::Brass2, bHot ? 2.f : 1.5f));
					WRUIMap::DrawPinGlyph(Out, L + 6, Geo, C, D * 0.62f, Pins[i].Glyph, Hex(TEXT("F0D49B")));
					if (S.Zoom >= 2.f || bHot)
					{
						const FSlateFontInfo F = WRUI::Body(11, 700);
						const FText T = FText::FromString(Pins[i].Label.IsEmpty() ? WRUIMap::PinGlyphName(Pins[i].Glyph) : Pins[i].Label);
						const FVector2D TS = Measure(T, F);
						const FVector2D Pos = C + FVector2D(-TS.X * 0.5f, D * 0.5f + 2.f);
						Box(L + 6, Pos - FVector2D(5.f, 1.f), TS + FVector2D(10.f, 2.f), WRUI::Box(FLinearColor(0.03f, 0.035f, 0.03f, 0.7f), 3.f));
						Text(L + 6, T, F, Pos, Hex(TEXT("F0D49B")), true);
					}
				}
			}
			// Clanmates' pins (WRClanPins), only with "Clan pins" ticked on the legend: a sage-ringed badge so they never read as
			// yours (Valheim's shared pins), the owner's initial on its shoulder, "Name · label" once zoomed in or hovered.
			if (!MarkersFn && PC.IsValid() && WRClanPins::ShowClan())
			{
				const TArray<FWRSharedPin>& Clan = WRClanPins::Clan(PC->GetWorld());
				const FLinearColor Sage = Hex(TEXT("A9CDA0"));
				for (int32 i = 0; i < Clan.Num(); ++i)
				{
					const FVector2D C = ToLocal(FVector(Clan[i].Where, 0.f), Size);
					if (C.X < -30.f || C.Y < -30.f || C.X > Size.X + 30.f || C.Y > Size.Y + 30.f) continue;
					const float D = 20.f * U;
					const bool bHot = FVector2D::Distance(C, MouseLocal) < 13.f * U || (PinCard().bOpen && PinCard().Clan == i);
					Box(L + 5, C - FVector2D(D * 0.5f + 1.f), FVector2D(D + 2.f), WRUI::Box(FLinearColor::Black, D * 0.5f + 1.f));
					Box(L + 5, C - FVector2D(D * 0.5f), FVector2D(D), WRUI::Box(FLinearColor(0.02f, 0.045f, 0.03f, 0.95f), D * 0.5f, bHot ? Hex(TEXT("E4F2DD")) : Sage, bHot ? 2.f : 1.5f));
					WRUIMap::DrawPinGlyph(Out, L + 6, Geo, C, D * 0.6f, Clan[i].Glyph, Hex(TEXT("D8ECD2")));
					// The owner's initial in a small disc on the badge's upper right.
					{
						const FText Init = FText::FromString(Clan[i].Owner.Left(1).ToUpper());
						const FSlateFontInfo IF = WRUI::Body(8, 800);
						const FVector2D IS = Measure(Init, IF);
						const float Dot = FMath::Max(IS.X, IS.Y) + 3.f;
						const FVector2D At = C + FVector2D(D * 0.42f, -D * 0.42f);
						Box(L + 6, At - FVector2D(Dot * 0.5f), FVector2D(Dot), WRUI::Box(Sage, Dot * 0.5f, FLinearColor::Black, 1.f));
						Text(L + 7, Init, IF, At - IS * 0.5f, Hex(TEXT("10200F")), false);
					}
					if (S.Zoom >= 2.f || bHot)
					{
						const FSlateFontInfo F = WRUI::Body(11, 700);
						const FText T = FText::FromString(FString::Printf(TEXT("%s · %s"), *Clan[i].Owner, *(Clan[i].Label.IsEmpty() ? WRUIMap::PinGlyphName(Clan[i].Glyph) : Clan[i].Label)));
						const FVector2D TS = Measure(T, F);
						const FVector2D Pos = C + FVector2D(-TS.X * 0.5f, D * 0.5f + 2.f);
						Box(L + 6, Pos - FVector2D(5.f, 1.f), TS + FVector2D(10.f, 2.f), WRUI::Box(FLinearColor(0.02f, 0.04f, 0.03f, 0.72f), 3.f, WRUI::Alpha(Sage, 0.45f), 1.f));
						Text(L + 6, T, F, Pos, Hex(TEXT("D8ECD2")), true);
					}
				}
			}
			// Your waypoint: a brass pin and how far it is.
			FVector Way;
			if (!MarkersFn && PC.IsValid() && WRUIMap::GetWaypoint(PC->GetWorld(), Way))
			{
				const FVector2D C = ToLocal(Way, Size);
				const float D = 24.f * U;
				Box(L + 6, C - FVector2D(D * 0.5f + 1.f), FVector2D(D + 2.f), WRUI::Box(FLinearColor::Black, D * 0.5f + 1.f));
				Box(L + 6, C - FVector2D(D * 0.5f), FVector2D(D), WRUI::Box(FLinearColor(0.07f, 0.045f, 0.012f, 0.95f), D * 0.5f, WRUI::Brass, 2.f));
				Box(L + 7, C - FVector2D(D * 0.32f), FVector2D(D * 0.64f), Glyph(TEXT("map_pin")), WRUI::Brass);
				const APawn* Me = PC->GetPawn();
				const FSlateFontInfo F = WRUI::Body(11, 800);
				const FText T = FText::FromString(Me ? FString::Printf(TEXT("Waypoint · %s"), *Distance(FVector::Dist2D(Me->GetActorLocation(), Way))) : FString(TEXT("Waypoint")));
				const FVector2D TS = Measure(T, F);
				const FVector2D Pos = C + FVector2D(-TS.X * 0.5f, D * 0.5f + 3.f);
				Box(L + 7, Pos - FVector2D(6.f, 1.f), TS + FVector2D(12.f, 2.f), WRUI::Box(FLinearColor(0.03f, 0.035f, 0.03f, 0.75f), 3.f, WRUI::Alpha(WRUI::Brass, 0.5f), 1.f));
				Text(L + 7, T, F, Pos, Hex(TEXT("F0D49B")), true);
			}
			// You: a soft halo and the arrow turned to where you look (not on the death screen: that body is gone).
			if (const APawn* Pawn = PC.IsValid() && !MarkersFn ? PC->GetPawn() : nullptr)
			{
				const FVector2D C = ToLocal(Pawn->GetActorLocation(), Size);
				const float H = 38.f * U, A = 28.f * U;
				Box(L + 8, C - FVector2D(H * 0.5f), FVector2D(H), WRUI::Box(WRUI::Alpha(WRUI::Brass, 0.18f), H * 0.5f, FLinearColor(0.94f, 0.83f, 0.61f, 0.55f), 1.5f));
				// Map up is north (-Y), right is east (+X): a yaw of 0 (facing +X) points the arrow right.
				const float Yaw = PC->GetControlRotation().Yaw;
				FSlateDrawElement::MakeRotatedBox(Out, L + 9, Geo.ToPaintGeometry(FVector2D(A, A), FSlateLayoutTransform(C - FVector2D(A * 0.5f))), Glyph(TEXT("map_player")), ESlateDrawEffect::None,
					FMath::DegreesToRadians(Yaw + 90.f));
			}
			// The frame's inner shadow.
			Box(L + 10, FVector2D::ZeroVector, Size, WRUI::Box(FLinearColor::Transparent, 3.f, FLinearColor(0.f, 0.f, 0.f, 0.22f), 30.f));
			Box(L + 10, FVector2D::ZeroVector, Size, WRUI::Box(FLinearColor::Transparent, 3.f, FLinearColor(0.f, 0.f, 0.f, 0.3f), 12.f));
			Box(L + 10, FVector2D::ZeroVector, Size, WRUI::Box(FLinearColor::Transparent, 3.f, FLinearColor::Black, 1.f));
			// Scale bar: 0 · half · whole, the longest of 10 / 5 / 2 / 1 km, 500 / 200 / 100 / 50 m that fits a short bar at this
			// zoom (12-07: it stopped at 1 km, a bar 40 px long on the whole Old Island, its "500 m" and "1 km" run together).
			{
				float Metres = 10000.f;
				for (const float Try : { 10000.f, 5000.f, 2000.f, 1000.f, 500.f, 200.f, 100.f, 50.f })
				{
					Metres = Try;
					if (Try * 100.f / MapSize() * Img <= 200.f * U) break;
				}
				const float Km = Metres * 100.f / MapSize() * Img;
				const FVector2D Base(18.f * U, Size.Y - 16.f * U - 8.f * U);
				const FSlateFontInfo F = WRUI::Body(11, 700);
				Text(L + 11, FText::FromString(TEXT("0")), F, Base + FVector2D(0.f, -18.f * U), WRUI::Ink2, true);
				const auto Label = [](float M) { return FText::FromString(M >= 1000.f ? (FMath::IsNearlyEqual(FMath::Fmod(M, 1000.f), 0.f) ? FString::Printf(TEXT("%.0f km"), M / 1000.f) : FString::Printf(TEXT("%.1f km"), M / 1000.f)) : FString::Printf(TEXT("%.0f m"), M)); };
				const FText Half = Label(Metres * 0.5f), One = Label(Metres);
				const float ZeroW = Measure(FText::FromString(TEXT("0")), F).X, HalfW = Measure(Half, F).X, OneW = Measure(One, F).X;
				// The half mark only with room either side of it; the whole one never over the 0.
				if (Km * 0.5f - HalfW * 0.5f > ZeroW + 6.f * U && Km - OneW > Km * 0.5f + HalfW * 0.5f + 6.f * U)
				{
					Text(L + 11, Half, F, Base + FVector2D(Km * 0.5f - HalfW * 0.5f, -18.f * U), WRUI::Ink2, true);
				}
				Text(L + 11, One, F, Base + FVector2D(FMath::Max(Km - OneW, ZeroW + 6.f * U), -18.f * U), WRUI::Ink, true);
				Box(L + 11, Base - FVector2D(1.f), FVector2D(Km + 2.f, 8.f * U + 2.f), WRUI::White(), FLinearColor::Black);
				for (int32 i = 0; i < 4; ++i)
				{
					Box(L + 12, Base + FVector2D(Km * i / 4.f, 0.f), FVector2D(Km / 4.f, 8.f * U), WRUI::White(), i % 2 ? Hex(TEXT("16181B")) : WRUI::Brass);
				}
			}
			return L + 13;
		}

		/** The marker under a local point (within its disc, a little forgiving), or empty. */
		FString MarkerAt(const FVector2D& Local, const FVector2D& Size) const
		{
			const FMapState& S = View();
			FString Best;
			float BestD = 16.f * U;
			for (const FMarker& M : Markers())
			{
				if (!S.bShow[static_cast<int32>(M.Cat)]) continue;
				const float D = FVector2D::Distance(ToLocal(M.World, Size), Local) - (M.Kind == TEXT("boss") ? 6.f * U : 0.f);
				if (D < BestD) { BestD = D; Best = M.Key; }
			}
			return Best;
		}

		/**
		 * Where the marker named Name sits on the screen (false: no such marker, or the map isn't drawn now). From the
		 * widget's path, as clicks see it: the paint geometry of a widget over the game viewport is in the window's space.
		 */
		bool ScreenPosOf(const FString& Name, FVector2D& Out) const
		{
			FWidgetPath Path;
			if (GFrameCounter - LastPaintFrame > 5 || !FSlateApplication::Get().FindPathToWidget(ConstCastSharedRef<SWidget>(AsShared()), Path) || !Path.IsValid()) return false;
			const FGeometry& G = Path.Widgets.Last().Geometry;
			for (const FMarker& M : Markers())
			{
				if (!M.Name.Equals(Name, ESearchCase::IgnoreCase)) continue;
				Out = FVector2D(G.LocalToAbsolute(ToLocal(M.World, G.GetLocalSize())));
				return true;
			}
			return false;
		}

		static TWeakPtr<const SWRMapView>& LastPainted() { static TWeakPtr<const SWRMapView> P; return P; }

	private:
		TWeakObjectPtr<AWRPlayerController> PC;
		TSharedPtr<FMapState> OwnedState;
		FMapState* ViewState = nullptr;
		TFunction<TArray<FMarker>()> MarkersFn;
		TFunction<void(const FString&)> OnPick;
		TFunction<FString()> Chosen;
		TFunction<FVector()> Fell;
		TFunction<int32()> FitVersion;
		int32 FittedFor = INDEX_NONE;
		mutable uint64 LastPaintFrame = 0;
		bool bDown = false;
		bool bDragged = false;
		FVector2D DownAt = FVector2D::ZeroVector;
		FVector2D LastAt = FVector2D::ZeroVector;
		FVector2D MouseLocal = FVector2D(-1e6f, -1e6f);
	};

	/** The compass rose in the map's top left corner. */
	TSharedRef<SWidget> Compass()
	{
		return SNew(SBox).WidthOverride(92.f * U).HeightOverride(92.f * U).Visibility(EVisibility::HitTestInvisible)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SImage).Image(Glyph(TEXT("map_compass")))]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, -2.f * U, 0.f, 0.f)[WRUI::Text(FText::FromString(TEXT("N")), WRUI::Title(12), Hex(TEXT("F0C878")), true)]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, -4.f * U)[WRUI::Text(FText::FromString(TEXT("S")), WRUI::Title(9), WRUI::Ink2, true)]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center)[WRUI::Text(FText::FromString(TEXT("E")), WRUI::Title(9), WRUI::Ink2, true)]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center)[WRUI::Text(FText::FromString(TEXT("W")), WRUI::Title(9), WRUI::Ink2, true)]
			];
	}

	/** A small square button over the map (zoom in, zoom out, centre). */
	TSharedRef<SWidget> MapButton(const FString& Icon, const FText& Tip, TFunction<void()> OnClick)
	{
		return SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(0.f).Cursor(EMouseCursor::Hand).ToolTipText(Tip)
			.OnClicked_Lambda([OnClick]() { OnClick(); return FReply::Handled(); })
			[
				SNew(SBox).WidthOverride(34.f * U).HeightOverride(34.f * U)
				[
					SNew(SOverlay)
					+ SOverlay::Slot()[SNew(SImage).Image(WRUI::Box(FLinearColor(0.055f, 0.06f, 0.067f, 0.88f), 4.f, WRUI::Brass2, 1.f))]
					+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						SNew(SBox).WidthOverride(16.f * U).HeightOverride(Icon == TEXT("minus") ? 3.f * U : 16.f * U)
						[
							Icon == TEXT("minus") ? SNew(SImage).Image(WRUI::Box(WRUI::Ink, 1.5f * U)) : SNew(SImage).Image(Glyph(Icon)).ColorAndOpacity(Icon == TEXT("target") ? WRUI::Brass : WRUI::Ink)
						]
					]
				]
			];
	}

	class SWRMapTabWidget : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWRMapTabWidget) {}
			SLATE_ARGUMENT(TWeakObjectPtr<AWRPlayerController>, PC)
		SLATE_END_ARGS()

		virtual ~SWRMapTabWidget() override
		{
			WRInput::PopPadHandler(this);
			PinCard().bOpen = false;
		}

		/** The pin card: a name, the six marks (a new spot: picking one places it; a pin: picking one changes it),
		 *  Waypoint here, and for a pin Save / Remove. B or Esc closes it. */
		TSharedRef<SWidget> PinCardWidget()
		{
			TSharedRef<SHorizontalBox> Glyphs = SNew(SHorizontalBox);
			for (uint8 G = 0; G < 6; ++G)
			{
				Glyphs->AddSlot().FillWidth(1.f).Padding(G > 0 ? 3.f * U : 0.f, 0.f, 0.f, 0.f)
				[
					SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).ContentPadding(0.f)
					.ToolTipText(FText::FromString(WRUIMap::PinGlyphName(G)))
					.IsEnabled_Lambda([this]() { return PinCard().Index >= 0 || CanAddPin(); })
					.OnClicked_Lambda([this, G]() { PickGlyph(G); return FReply::Handled(); })
					[
						SNew(SBox).HeightOverride(40.f * U)
						[
							SNew(SBorder).HAlign(HAlign_Center).VAlign(VAlign_Center)
							.BorderImage_Lambda([G]() { const bool bOn = PinCard().Index >= 0 && PinCard().Glyph == G; return WRUI::Box(bOn ? FLinearColor(FColor(0x4D, 0x39, 0x20)) : FLinearColor(0.f, 0.f, 0.f, 0.45f), 4.f, bOn ? WRUI::Brass : WRUI::Brass2, 1.f); })
							[
								SNew(SWRPinGlyphIcon).Glyph(G).Size(22.f * U).Color(Hex(TEXT("F0D49B")))
							]
						]
					]
				];
			}
			SAssignNew(PinLabel, SEditableTextBox).Font(WRUI::Body(13, 700))
				.HintText(LOCTEXT("PinLabelHint", "Name it (optional)"))
				.OnTextChanged_Lambda([this](const FText& T) { if (T.ToString().Len() > PinLabelMax()) PinLabel->SetText(FText::FromString(T.ToString().Left(PinLabelMax()))); });
			return SNew(SBox).WidthOverride(320.f * U).Visibility_Lambda([]() { return PinCard().bOpen ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				SNew(SWRPanel).Kind(EWRPanel::Stone).Rivets(true).Padding(FMargin(14.f * U, 12.f * U))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						WRUI::Text(TAttribute<FText>::CreateLambda([this]()
						{
							const FPinCard& C = PinCard();
							if (C.Clan >= 0) return FText::Format(LOCTEXT("PinClanTitle", "{0}'s pin · {1}"), FText::FromString(C.ClanPin.Owner),
								FText::FromString(C.ClanPin.Label.IsEmpty() ? WRUIMap::PinGlyphName(C.ClanPin.Glyph) : C.ClanPin.Label));
							if (C.Index < 0) return LOCTEXT("PinNew", "Mark this spot");
							const TArray<WRUIMap::FPin>& Pins = PinsFor(PC.IsValid() ? PC->GetWorld() : nullptr);
							return Pins.IsValidIndex(C.Index) ? FText::FromString(Pins[C.Index].Label.IsEmpty() ? WRUIMap::PinGlyphName(Pins[C.Index].Glyph) : Pins[C.Index].Label) : LOCTEXT("PinNew", "Mark this spot");
						}), WRUI::Title(14), WRUI::Ink, true)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f * U, 0.f, 0.f)[SNew(SBox).HeightOverride(36.f * U).Visibility_Lambda([]() { return PinCard().Clan >= 0 ? EVisibility::Collapsed : EVisibility::Visible; })[PinLabel.ToSharedRef()]]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f * U, 0.f, 4.f * U)
					[
						WRUI::Text(TAttribute<FText>::CreateLambda([this]()
						{
							if (PinCard().Clan >= 0) return LOCTEXT("PinClanNote", "Shared by your clan");
							if (PinCard().Index >= 0) return LOCTEXT("PinChange", "Its mark");
							return CanAddPin() ? LOCTEXT("PinPick", "Pick a mark to pin it") : FText::Format(LOCTEXT("PinFull", "{0} pins already: remove one first"), PinMax());
						}), WRUI::Caps(11), WRUI::Ink2)
					]
					+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).Visibility_Lambda([]() { return PinCard().Clan >= 0 ? EVisibility::Collapsed : EVisibility::Visible; })[Glyphs]]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 10.f * U, 0.f, 0.f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 3.f * U, 0.f)
						[
							SNew(SWRButton).Ghost(true).FontSize(12).Text(LOCTEXT("PinWaypoint", "Waypoint here"))
							.OnClicked_Lambda([this]()
							{
								if (PC.IsValid()) WRUIMap::SetWaypoint(PC->GetWorld(), FVector(PinCard().World, 0.f));
								CloseCard();
								return FReply::Handled();
							})
						]
						+ SHorizontalBox::Slot().FillWidth(1.f).Padding(3.f * U, 0.f, 0.f, 0.f)
						[
							SNew(SWidgetSwitcher).WidgetIndex_Lambda([]() { return PinCard().Clan >= 0 ? 2 : PinCard().Index >= 0 ? 1 : 0; })
							+ SWidgetSwitcher::Slot()[SNew(SWRButton).Ghost(true).FontSize(12).Text(LOCTEXT("PinCancel", "Cancel")).OnClicked_Lambda([this]() { CloseCard(); return FReply::Handled(); })]
							+ SWidgetSwitcher::Slot()[SNew(SWRButton).Ghost(true).FontSize(12).Text(LOCTEXT("PinRemove", "Remove")).OnClicked_Lambda([this]() { RemovePin(); return FReply::Handled(); })]
							// A clanmate's pin: make it one of yours (it stays theirs too).
							+ SWidgetSwitcher::Slot()
							[
								SNew(SWRButton).Ghost(true).FontSize(12).Text(LOCTEXT("PinCopy", "Copy to my pins"))
								.IsEnabled_Lambda([this]() { return CanAddPin(); })
								.ToolTipText_Lambda([this]() { return CanAddPin() ? FText::GetEmpty() : FText::Format(LOCTEXT("PinCopyFull", "{0} pins already: remove one first"), PinMax()); })
								.OnClicked_Lambda([this]() { CopyClanPin(); return FReply::Handled(); })
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f * U, 0.f, 0.f)
					[
						SNew(SBox).Visibility_Lambda([]() { return PinCard().Index >= 0 ? EVisibility::Visible : EVisibility::Collapsed; })
						[
							SNew(SWRButton).Primary(true).FontSize(12).Text(LOCTEXT("PinSave", "Save")).OnClicked_Lambda([this]() { SaveCard(); return FReply::Handled(); })
						]
					]
				]
			];
		}

		static int32 PinMax() { return FMath::Max(1, static_cast<int32>(WRTune(TEXT("ui.pins.max"), 30.f))); }
		static int32 PinLabelMax() { return FMath::Max(4, static_cast<int32>(WRTune(TEXT("ui.pins.labelMax"), 24.f))); }
		bool CanAddPin() const { return PC.IsValid() && PinsFor(PC->GetWorld()).Num() < PinMax(); }

		void PickGlyph(uint8 G)
		{
			FPinCard& C = PinCard();
			if (!PC.IsValid()) return;
			TArray<WRUIMap::FPin>& Pins = PinsFor(PC->GetWorld());
			if (C.Index >= 0)
			{
				C.Glyph = G;   // a pin's mark changes on Save
				return;
			}
			if (Pins.Num() >= PinMax()) return;
			WRUIMap::FPin& Pin = Pins.AddDefaulted_GetRef();
			Pin.Where = C.World;
			Pin.Glyph = G;
			Pin.Label = PinLabel.IsValid() ? PinLabel->GetText().ToString().TrimStartAndEnd().Left(PinLabelMax()) : FString();
			SavePins();
			UE_LOG(LogWildreach, Log, TEXT("PIN added %s at %.0f %.0f"), *WRUIMap::PinGlyphName(G), C.World.X, C.World.Y);
			CloseCard();
		}
		void CopyClanPin()
		{
			FPinCard& C = PinCard();
			if (!PC.IsValid() || C.Clan < 0 || !CanAddPin()) return;
			TArray<WRUIMap::FPin>& Pins = PinsFor(PC->GetWorld());
			WRUIMap::FPin& Pin = Pins.AddDefaulted_GetRef();
			Pin.Where = C.ClanPin.Where;
			Pin.Glyph = C.ClanPin.Glyph;
			Pin.Label = (C.ClanPin.Label.IsEmpty() ? FString::Printf(TEXT("%s's %s"), *C.ClanPin.Owner, *WRUIMap::PinGlyphName(C.ClanPin.Glyph)) : C.ClanPin.Label).Left(PinLabelMax());
			SavePins();
			UE_LOG(LogWildreach, Log, TEXT("PIN copied from %s at %.0f %.0f"), *C.ClanPin.Owner, Pin.Where.X, Pin.Where.Y);
			CloseCard();
		}
		void SaveCard()
		{
			FPinCard& C = PinCard();
			TArray<WRUIMap::FPin>& Pins = PinsFor(PC.IsValid() ? PC->GetWorld() : nullptr);
			if (Pins.IsValidIndex(C.Index))
			{
				Pins[C.Index].Glyph = C.Glyph;
				Pins[C.Index].Label = PinLabel.IsValid() ? PinLabel->GetText().ToString().TrimStartAndEnd().Left(PinLabelMax()) : Pins[C.Index].Label;
				SavePins();
			}
			CloseCard();
		}
		void RemovePin()
		{
			FPinCard& C = PinCard();
			TArray<WRUIMap::FPin>& Pins = PinsFor(PC.IsValid() ? PC->GetWorld() : nullptr);
			if (Pins.IsValidIndex(C.Index))
			{
				Pins.RemoveAt(C.Index);
				SavePins();
				UE_LOG(LogWildreach, Log, TEXT("PIN removed"));
			}
			CloseCard();
		}
		void CloseCard()
		{
			PinCard().bOpen = false;
			if (PinLabel.IsValid()) PinLabel->SetText(FText::GetEmpty());
			WRSound::PlayUI(nullptr, TEXT("ui.click"));
		}

		void TickPinCard()
		{
			// A card just opened on a pin: its name in the box (once per opening).
			const FPinCard& C = PinCard();
			const int32 Opened = C.bOpen ? C.Index + 2 : 0;
			if (Opened != LastCardFor)
			{
				LastCardFor = Opened;
				const TArray<WRUIMap::FPin>& Pins = PinsFor(PC.IsValid() ? PC->GetWorld() : nullptr);
				if (PinLabel.IsValid()) PinLabel->SetText(C.bOpen && Pins.IsValidIndex(C.Index) ? FText::FromString(Pins[C.Index].Label) : FText::GetEmpty());
			}
		}

		virtual FReply OnKeyDown(const FGeometry& Geo, const FKeyEvent& E) override
		{
			if (PinCard().bOpen && E.GetKey() == EKeys::Escape) { CloseCard(); return FReply::Handled(); }
			return FReply::Unhandled();
		}

		TSharedPtr<SEditableTextBox> PinLabel;
		int32 LastCardFor = 0;

		void Construct(const FArguments& InArgs)
		{
			PC = InArgs._PC;
			PinCard().bOpen = false;
			// On a pad, B closes the pin card (not the whole journal).
			WRInput::PushPadHandler(this, [this](FName Verb)
			{
				if (PinCard().bOpen && Verb == TEXT("MenuBack")) { CloseCard(); return true; }
				return false;
			});
			// Until you pick a marker, the panel shows the major boss nearest you.
			if (!State().bPicked) State().Selected = NearestBoss();

			ChildSlot
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox).WidthOverride(880.f * U)
					[
						SNew(SWRPanel).Kind(EWRPanel::Leather).Padding(FMargin(9.f * U))
						[
							SNew(SOverlay)
							+ SOverlay::Slot()[SAssignNew(View, SWRMapView).PC(PC)]
							+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(14.f * U)[Compass()]
							// The pin card, beside where it was asked (kept inside the map).
							+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)
							.Padding(TAttribute<FMargin>::CreateLambda([this]()
							{
								const FVector2D Area = View.IsValid() ? View->GetCachedGeometry().GetLocalSize() : FVector2D(862.f, 678.f) * U;
								const FVector2D At = PinCard().Local + FVector2D(18.f, -20.f) * U;
								return FMargin(FMath::Clamp(At.X, 6.f, FMath::Max(6.f, Area.X - 326.f * U)), FMath::Clamp(At.Y, 6.f, FMath::Max(6.f, Area.Y - 300.f * U)), 0.f, 0.f);
							}))
							[
								PinCardWidget()
							]
							+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(14.f * U)
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot().AutoHeight()[MapButton(TEXT("plus"), LOCTEXT("ZoomIn", "Zoom in"), []() { SWRMapView::ZoomBy(State(), 1.4f); })]
								+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f * U, 0.f, 0.f)[MapButton(TEXT("minus"), LOCTEXT("ZoomOut", "Zoom out"), []() { SWRMapView::ZoomBy(State(), 1.f / 1.4f); })]
								+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f * U, 0.f, 0.f)[MapButton(TEXT("target"), LOCTEXT("CentreYou", "Centre on you"), [this]() { CentreOnYou(); })]
							]
						]
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(22.f * U, 0.f, 0.f, 0.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Bottom)[WRUI::Text(LOCTEXT("TheIsland", "The island"), WRUI::Title(20), WRUI::Ink)]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 3.f * U)
						[
							WRUI::Text(TAttribute<FText>::CreateLambda([this]() { return WhereLine(); }), WRUI::Body(12, 500), WRUI::Ink3)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f * U, 0.f, 0.f)[Legend()]
					+ SVerticalBox::Slot().FillHeight(1.f).Padding(0.f, 14.f * U, 0.f, 0.f)
					[
						SNew(SBorder).BorderImage(WRUI::Box(FLinearColor(0.f, 0.f, 0.f, 0.34f), 6.f, WRUI::Brass2, 1.f)).Padding(FMargin(18.f * U, 14.f * U, 18.f * U, 16.f * U))
						[
							SAssignNew(PickedBox, SBox)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f * U, 0.f, 0.f)[Controls()]
				]
			];
		}

		virtual void Tick(const FGeometry& Geo, const double Time, const float Delta) override
		{
			SCompoundWidget::Tick(Geo, Time, Delta);
			TickPinCard();
			if (PC.IsValid()) WRUIMap::GetPins(PC->GetWorld());   // sends a changed pin list up while the journal hides the compass
			// Look the picked marker up again now and then (tames move, a Hearth gains cores): the panel's distance and
			// state lines read it live. The panel itself is rebuilt only when it shows something else (another pick, or
			// the marker came or went). 0.4.1 rebuilt it twice a second, here inside Slate's paint, so each rebuild drew
			// one frame unmeasured: the flash Raven saw at the bottom right of the map.
			if (State().Selected != ShownKey || Time > NextRefresh)
			{
				NextRefresh = Time + 0.5;
				const TArray<FMarker> All = Gather(PC.Get());
				const FMarker* M = All.FindByPredicate([](const FMarker& X) { return X.Key == State().Selected; });
				if (M) Live = *M;
				if (State().Selected != ShownKey || (M != nullptr) != bLive)
				{
					ShownKey = State().Selected;
					bLive = M != nullptr;
					WRUI::SetContentMeasured(*PickedBox, Picked(), Geo.Scale);
				}
			}
		}

	private:
		TWeakObjectPtr<AWRPlayerController> PC;
		TSharedPtr<SWRMapView> View;
		TSharedPtr<SBox> PickedBox;
		FString ShownKey = TEXT("-");
		double NextRefresh = 0.0;
		/** The picked marker as last looked up (bLive: it's there). */
		FMarker Live;
		bool bLive = false;

		FVector Here() const { const APawn* P = PC.IsValid() ? PC->GetPawn() : nullptr; return P ? P->GetActorLocation() : FVector::ZeroVector; }

		FString NearestBoss() const
		{
			FString Best;
			float BestD = TNumericLimits<float>::Max();
			for (const FWRPoi& P : FWRPoi::All)
			{
				if (P.Kind != TEXT("boss")) continue;
				const float D = FVector::Dist2D(P.Location, Here());
				if (D < BestD) { BestD = D; Best = TEXT("poi:") + P.Name; }
			}
			return Best;
		}

		void CentreOnYou()
		{
			const FVector H = Here();
			State().Centre = FVector2D(H.X, H.Y);
			State().Zoom = FMath::Max(State().Zoom, 2.5f);
			SWRMapView::Clamp(State());
		}

		FText WhereLine() const
		{
			// The land under you by name (the island's two sides, Storm peaks to the north).
			return FText::Format(LOCTEXT("WhereLand", "you are in {0}"), FText::FromString(WRBiome::Name(WRBiome::At(PC.Get(), Here()))));
		}

		// ---------------------------------------------------------------- legend

		int32 CountOf(ECat C, int32* OutMajor = nullptr) const
		{
			int32 N = 0, Major = 0;
			for (const FMarker& M : Gather(PC.Get()))
			{
				if (M.Cat != C) continue;
				++N;
				Major += M.Kind == TEXT("boss");
			}
			if (OutMajor) *OutMajor = Major;
			return N;
		}

		FText CatSub(ECat C) const
		{
			switch (C)
			{
			case ECat::Camp: return LOCTEXT("SubCamp", "· where survivors wake");
			case ECat::Boss: { int32 Major = 0; const int32 N = CountOf(C, &Major); return FText::Format(LOCTEXT("SubBoss", "· {0} major, {1} mini"), Major, N - Major); }
			case ECat::Pass: return LOCTEXT("SubPass", "· over the ridge");
			case ECat::Bed: return LOCTEXT("SubBed", "· where you can wake");
			case ECat::Player: return State().bShow[static_cast<int32>(ECat::Player)] ? LOCTEXT("SubPlayersOn", "· those near you") : LOCTEXT("SubPlayersOff", "· hidden");
			default: return FText::GetEmpty();
			}
		}

		TSharedRef<SWidget> LegendIcon(ECat C)
		{
			FMarker M;
			M.Cat = C;
			M.bMine = true;
			const FCatLook Lk = LookFor(M);
			return SNew(SBox).WidthOverride(24.f * U).HeightOverride(24.f * U)
				[
					SNew(SOverlay)
					+ SOverlay::Slot()[SNew(SImage).Image(WRUI::Box(Lk.Fill, Lk.bSquare ? 5.f : 12.f * U, Lk.Ring, 1.5f))]
					+ SOverlay::Slot().Padding(5.f * U)[SNew(SImage).Image(Glyph(Lk.Glyph)).ColorAndOpacity(Lk.Icon)]
				];
		}

		TSharedRef<SWidget> Legend()
		{
			const FLinearColor Ink = WRUI::InkDark, Soft = Hex(TEXT("5E4630"));
			TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
			for (int32 i = 0; i < static_cast<int32>(ECat::Count); ++i)
			{
				const ECat C = static_cast<ECat>(i);
				Rows->AddSlot().AutoHeight().Padding(0.f, i > 0 ? 4.f * U : 0.f, 0.f, 0.f)
				[
					SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(0.f).Cursor(EMouseCursor::Hand)
					.OnClicked_Lambda([i]() { State().bShow[i] = !State().bShow[i]; return FReply::Handled(); })
					[
						SNew(SBox).HeightOverride(26.f * U)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f * U, 0.f)
							[
								SNew(SBox).WidthOverride(20.f * U).HeightOverride(20.f * U)
								[
									SNew(SOverlay)
									+ SOverlay::Slot()[SNew(SImage).Image_Lambda([i]() { return State().bShow[i] ? WRUI::Box(Hex(TEXT("4A3520")), 3.f, Hex(TEXT("2A1D12")), 1.5f) : WRUI::Box(FLinearColor(1.f, 0.97f, 0.9f, 0.55f), 3.f, Hex(TEXT("2A1D12")), 1.5f); })]
									+ SOverlay::Slot().Padding(3.f * U)[SNew(SImage).Image(Glyph(TEXT("check"))).ColorAndOpacity_Lambda([i]() { return State().bShow[i] ? Hex(TEXT("F0D49B")) : FLinearColor::Transparent; })]
								]
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f * U, 0.f)
							[
								SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBorder")).Padding(0.f).ColorAndOpacity_Lambda([i]() { return FLinearColor(1.f, 1.f, 1.f, State().bShow[i] ? 1.f : 0.5f); })[LegendIcon(C)]
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								WRUI::Text(FText::FromString(CatName(C)), WRUI::Body(14, 700), TAttribute<FSlateColor>::CreateLambda([i, Ink]() { return FSlateColor(State().bShow[i] ? Ink : Hex(TEXT("6B5640"))); }))
							]
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(5.f * U, 0.f, 0.f, 0.f)
							[
								WRUI::Text(TAttribute<FText>::CreateLambda([this, C]() { return CatSub(C); }), WRUI::Body(14, 500), Soft)
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								WRUI::Text(TAttribute<FText>::CreateLambda([this, C]() { return FText::AsNumber(CountOf(C)); }), WRUI::Body(13, 500), Soft)
							]
						]
					]
				];
			}
			// Clan pins (WRClanPins; Aaron 11-16): clanmates' pins on the map and the compass. Off by default, kept between
			// runs; a click (or the pad's A on it) flips it like the rows above.
			Rows->AddSlot().AutoHeight().Padding(0.f, 4.f * U, 0.f, 0.f)
			[
				SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(0.f).Cursor(EMouseCursor::Hand)
				.ToolTipText(LOCTEXT("ClanPinsTip", "Show the pins your clanmates have made. Yours are shared with them either way."))
				.OnClicked_Lambda([]() { WRClanPins::SetShowClan(!WRClanPins::ShowClan()); WRSound::PlayUI(nullptr, TEXT("ui.click")); return FReply::Handled(); })
				[
					SNew(SBox).HeightOverride(26.f * U)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f * U, 0.f)
						[
							SNew(SBox).WidthOverride(20.f * U).HeightOverride(20.f * U)
							[
								SNew(SOverlay)
								+ SOverlay::Slot()[SNew(SImage).Image_Lambda([]() { return WRClanPins::ShowClan() ? WRUI::Box(Hex(TEXT("4A3520")), 3.f, Hex(TEXT("2A1D12")), 1.5f) : WRUI::Box(FLinearColor(1.f, 0.97f, 0.9f, 0.55f), 3.f, Hex(TEXT("2A1D12")), 1.5f); })]
								+ SOverlay::Slot().Padding(3.f * U)[SNew(SImage).Image(Glyph(TEXT("check"))).ColorAndOpacity_Lambda([]() { return WRClanPins::ShowClan() ? Hex(TEXT("F0D49B")) : FLinearColor::Transparent; })]
							]
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f * U, 0.f)
						[
							SNew(SBox).WidthOverride(24.f * U).HeightOverride(24.f * U)
							[
								SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBorder")).Padding(0.f).ColorAndOpacity_Lambda([]() { return FLinearColor(1.f, 1.f, 1.f, WRClanPins::ShowClan() ? 1.f : 0.5f); })
								[
									SNew(SOverlay)
									+ SOverlay::Slot()[SNew(SImage).Image(WRUI::Box(FLinearColor(0.02f, 0.045f, 0.03f, 0.95f), 12.f * U, Hex(TEXT("A9CDA0")), 1.5f))]
									+ SOverlay::Slot().Padding(4.f * U)[SNew(SWRPinGlyphIcon).Glyph(5).Size(16.f * U).Color(Hex(TEXT("D8ECD2")))]
								]
							]
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							WRUI::Text(LOCTEXT("ClanPins", "Clan pins"), WRUI::Body(14, 700), TAttribute<FSlateColor>::CreateLambda([Ink]() { return FSlateColor(WRClanPins::ShowClan() ? Ink : Hex(TEXT("6B5640"))); }))
						]
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(5.f * U, 0.f, 0.f, 0.f)
						[
							WRUI::Text(TAttribute<FText>::CreateLambda([this]()
							{
								const AWRPlayerState* PS = PC.IsValid() ? PC->GetPlayerState<AWRPlayerState>() : nullptr;
								if (!PS || PS->ClanName.IsEmpty()) return LOCTEXT("SubClanPinsNone", "· join a clan to share");
								return WRClanPins::ShowClan() ? LOCTEXT("SubClanPinsOn", "· your clan's marks") : LOCTEXT("SubClanPinsOff", "· only yours shown");
							}), WRUI::Body(14, 500), Soft)
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							WRUI::Text(TAttribute<FText>::CreateLambda([this]() { return FText::AsNumber(PC.IsValid() ? WRClanPins::Clan(PC->GetWorld()).Num() : 0); }), WRUI::Body(13, 500), Soft)
						]
					]
				]
			];
			return SNew(SWRPanel).Kind(EWRPanel::Parchment).Padding(FMargin(18.f * U, 12.f * U, 18.f * U, 16.f * U))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f * U)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Bottom)[WRUI::Text(LOCTEXT("Legend", "Legend"), WRUI::Title(15), Ink)]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom)[WRUI::Text(LOCTEXT("ShowOnMap", "Show on map"), WRUI::Body(12, 700), Soft)]
					]
					+ SVerticalBox::Slot().AutoHeight()[Rows]
				];
		}

		// ---------------------------------------------------------------- the picked marker

		/** What the game says about a marker; a Hearth's cores and a tame's orders change, so the panel reads it live. */
		FText About(const FMarker& M) const
		{
			const bool bWest = M.World.X < 0.f;
			switch (M.Cat)
			{
			case ECat::Camp: return LOCTEXT("AboutCamp", "Where new survivors of this side wake up. Wild creatures don't nest close by.");
			case ECat::Cave: return bWest ? LOCTEXT("AboutCaveV", "A dark chamber of rich ore (better gem odds), sulfur gas and a burrower colony.") : LOCTEXT("AboutCaveT", "A dark chamber of rich ore (better gem odds), ice underfoot and a burrower colony.");
			case ECat::Pass: return LOCTEXT("AboutPass", "A way over the ridge between the volcanic west and the tundra east.");
			case ECat::Shrine:
			{
				if (M.Kind == TEXT("village")) return LOCTEXT("AboutVillage", "A newcomers' village round its Great Shrine: the path master, the merchant's stall when the caravan's home. Safe ground.");
				const AWRShrine* S = Cast<AWRShrine>(M.Actor.Get());
				if (!S) return FText::GetEmpty();
				const FString Why = UWRWorldSystems::TravelBlock(PC.Get(), S);
				return FText::FromString(FString::Printf(TEXT("%s. %s"), S->bHeld ? TEXT("Invaders hold it") : S->bLit ? TEXT("Its fire is lit") : S->bGuarded ? TEXT("Dark and guarded") : TEXT("Dark: kindle it again"),
					Why.IsEmpty() ? TEXT("You can travel there from here.") : *FString::Printf(TEXT("Travel: %s."), *Why)));
			}
			case ECat::Base:
			{
				const AWRHearth* H = Cast<AWRHearth>(M.Actor.Get());
				return H ? FText::Format(LOCTEXT("AboutHearth", "Tech level {0}, {1} {1}|plural(one=core,other=cores) fed{2}."), H->GetTechLevel(), H->GetCores().Num(), H->IsBroken() ? LOCTEXT("Broken", ", broken: repair it to craft") : FText::GetEmpty()) : FText::GetEmpty();
			}
			case ECat::Tame:
			{
				const AWRCreature* T = Cast<AWRCreature>(M.Actor.Get());
				return T ? FText::Format(LOCTEXT("AboutTame", "{0}, {1}."), T->TameOrder == EWRTameOrder::Follow ? LOCTEXT("Following", "Following you") : LOCTEXT("Staying", "Staying put"), T->bTameAggressive ? LOCTEXT("Aggressive", "aggressive") : LOCTEXT("Passive", "passive")) : FText::GetEmpty();
			}
			case ECat::Bed: return M.bMine ? LOCTEXT("AboutBedMine", "You can wake here after you die (pick it on the death screen).") : LOCTEXT("AboutBedClan", "A clanmate's: you can wake here after you die too.");
			case ECat::Claim: return FText::Format(LOCTEXT("AboutClaim", "Only its owner and their clan build within {0}."), FText::FromString(Distance(M.Radius)));
			case ECat::Player: return LOCTEXT("AboutPlayer", "Another survivor near enough for you to know of.");
			default: return FText::GetEmpty();
			}
		}

		/** The details of the picked marker (Live). Its distance, height and state lines follow Live as Tick refreshes it. */
		TSharedRef<SWidget> Picked()
		{
			const FMarker* M = bLive ? &Live : nullptr;
			if (!M)
			{
				return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)[WRUI::Text(LOCTEXT("PickMarker", "Click a marker on the map to read about it."), WRUI::Body(14, 500), WRUI::Ink3)];
			}
			const FCatLook Lk = LookFor(*M);
			const bool bWest = M->World.X < 0.f;
			const FWRCreatureDef* Creature = M->CreatureId.IsNone() ? nullptr : FWRCreatureRegistry::Get().Find(M->CreatureId);
			const FSlateBrush* Portrait = M->CreatureId.IsNone() ? nullptr : WRUI::Portrait(M->CreatureId);

			// The kind chip.
			FText Chip;
			FLinearColor ChipColor = Lk.Ring;
			switch (M->Cat)
			{
			case ECat::Boss:
				Chip = FText::Format(LOCTEXT("ChipBoss", "{0} · {1}"), M->Kind == TEXT("boss") ? LOCTEXT("MajorBoss", "Major boss") : LOCTEXT("MiniBoss", "Mini-boss"),
					FText::FromString(Creature && !Creature->Element.IsNone() ? Creature->Element.ToString() : FString(bWest ? TEXT("fire") : TEXT("frost"))));
				ChipColor = M->Kind == TEXT("boss") ? WRUI::Ember : WRUI::Warn;
				break;
			case ECat::Camp: Chip = LOCTEXT("ChipCamp", "Camp"); break;
			case ECat::Cave: Chip = LOCTEXT("ChipCave", "Cave"); break;
			case ECat::Pass: Chip = LOCTEXT("ChipPass", "Pass"); break;
			case ECat::Shrine: Chip = M->Kind == TEXT("village") ? LOCTEXT("ChipVillage", "Village") : LOCTEXT("ChipShrine", "Shrine"); break;
			case ECat::Base: Chip = LOCTEXT("ChipBase", "Your base"); break;
			case ECat::Bed: Chip = M->Kind == TEXT("bedroll") ? LOCTEXT("ChipBedroll", "Bedroll") : LOCTEXT("ChipBed", "Bed"); break;
			case ECat::Tame: Chip = LOCTEXT("ChipTame", "Your tame"); break;
			case ECat::Claim: Chip = M->bMine ? LOCTEXT("ChipClaimMine", "Your claim") : LOCTEXT("ChipClaim", "Land claim"); break;
			default: Chip = LOCTEXT("ChipPlayer", "Survivor"); break;
			}

			TSharedRef<SVerticalBox> Box = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[WRUI::Text(LOCTEXT("SelectedMarker", "Selected marker"), WRUI::Caps(13), WRUI::Ink2)]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[WRUI::Text(TAttribute<FText>::CreateLambda([this]() { return FText::Format(LOCTEXT("FromYou", "{0} from you"), FText::FromString(Distance(FVector::Dist2D(Live.World, Here())))); }), WRUI::Body(12, 500), WRUI::Ink2)]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f * U, 0.f, 0.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 16.f * U, 0.f)
					[
						SNew(SBox).WidthOverride(96.f * U).HeightOverride(96.f * U)
						[
							SNew(SOverlay)
							+ SOverlay::Slot()[SNew(SImage).Image(WRUI::Box(FLinearColor(0.05f, 0.05f, 0.055f, 1.f), 4.f, WRUI::Brass2, 2.f))]
							+ SOverlay::Slot().Padding(2.f)[Portrait ? StaticCastSharedRef<SWidget>(SNew(SImage).Image(Portrait)) : StaticCastSharedRef<SWidget>(SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(46.f * U).HeightOverride(46.f * U)[SNew(SImage).Image(Glyph(Lk.Glyph)).ColorAndOpacity(Lk.Icon)]])]
							+ SOverlay::Slot().Padding(2.f).VAlign(VAlign_Bottom)[SNew(SBox).HeightOverride(36.f * U).Visibility(Portrait ? EVisibility::HitTestInvisible : EVisibility::Collapsed)[SNew(SImage).Image(WRUI::White()).ColorAndOpacity(FLinearColor(0.2f, 0.05f, 0.01f, 0.35f))]]
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(M->Name)).Font(WRUI::Title(M->Name.Len() > 13 ? 18 : 24)).ColorAndOpacity(WRUI::Ink).AutoWrapText(true)]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 7.f * U, 0.f, 0.f)[SNew(SWRChip).Text(Chip).Color(ChipColor).FontSize(12)]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 7.f * U, 0.f, 0.f)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 6.f * U, 0.f)[SNew(SBox).WidthOverride(14.f * U).HeightOverride(14.f * U)[SNew(SImage).Image(Glyph(TEXT("mountain"))).ColorAndOpacity(WRUI::Ink3)]]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								WRUI::Text(TAttribute<FText>::CreateLambda([this]()
								{
									return FText::Format(LOCTEXT("SideLand", "{0} · {1} m up"), FText::FromString(WRBiome::Name(WRBiome::At(PC.Get(), Live.World))), FMath::Max(0, FMath::RoundToInt(Live.World.Z / 100.f)));
								}), WRUI::Body(13, 500), WRUI::Ink2)
							]
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f * U)[WRUI::Divider()];

			// Bosses: what they drop (creature loot); everything else: what the game says it is.
			if (Creature && M->Cat == ECat::Boss && Creature->Loot.Num() > 0)
			{
				TSharedRef<SHorizontalBox> Slots = SNew(SHorizontalBox);
				FString Names;
				for (const TPair<FName, int32>& Drop : Creature->Loot)
				{
					const FName Item = Drop.Key;
					const int32 Count = Drop.Value;
					Slots->AddSlot().AutoWidth().Padding(0.f, 0.f, 6.f * U, 0.f)[SNew(SWRSlot).Size(48.f * U).View_Lambda([Item, Count]() { FWRSlotView V; V.ItemId = Item; V.Count = Count; return V; })];
					const FWRItemDef* Def = FWRItemRegistry::Get().Find(Item);
					Names += (Names.IsEmpty() ? TEXT("") : TEXT(", ")) + (Def ? Def->Name : Item.ToString());
				}
				Box->AddSlot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f * U, 0.f)[Slots]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::Format(LOCTEXT("Drops", "Drops: {0}"), FText::FromString(Names))).Font(WRUI::Body(13, 700)).ColorAndOpacity(WRUI::Ink).AutoWrapText(true)]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Font(WRUI::Body(12, 500)).ColorAndOpacity(WRUI::Ink2).AutoWrapText(true)
							.Text(M->Kind == TEXT("boss") ? LOCTEXT("CoreNote", "(its core raises your Hearth to the next tech level)") : LOCTEXT("ShardNote", "(shards upgrade your gear)"))
						]
					]
				];
			}
			else
			{
				Box->AddSlot().AutoHeight()[SNew(STextBlock).Text_Lambda([this]() { return About(Live); }).Font(WRUI::Body(14, 500)).ColorAndOpacity(WRUI::Ink2).AutoWrapText(true)];
			}

			if (M->Cat == ECat::Shrine && M->Kind == TEXT("shrine"))
			{
				// Travel from the lit shrine you stand at to this one (WRWorldSystems: the server checks it again).
				const TWeakObjectPtr<AWRShrine> To = Cast<AWRShrine>(M->Actor.Get());
				Box->AddSlot().AutoHeight().Padding(0.f, 12.f * U, 0.f, 0.f)
				[
					SNew(SBox).HeightOverride(44.f * U)
					[
						SNew(SWRButton).Primary(true).FontSize(14)
						.Text_Lambda([this, To]() { const FString Why = UWRWorldSystems::TravelBlock(PC.Get(), To.Get()); return Why.IsEmpty() ? LOCTEXT("TravelHere", "Travel here") : FText::FromString(Why); })
						.IsEnabled_Lambda([this, To]() { return UWRWorldSystems::TravelBlock(PC.Get(), To.Get()).IsEmpty(); })
						.OnClicked_Lambda([this, To]()
						{
							if (PC.IsValid() && To.IsValid() && UWRWorldSystems::TravelBlock(PC.Get(), To.Get()).IsEmpty())
							{
								PC->SendCommand(FString::Printf(TEXT("world travel %s"), *To->ShrineId.ToString()));
								PC->SetMenu(EWRMenu::None);
							}
							return FReply::Handled();
						})
					]
				];
			}
			// What it says scrolls; its two buttons stay at the panel's foot. (12-07: at 1280x720 a boss's card, its drops and
			// their note, ran taller than the panel, and Show on map and Whole island drew over the mouse hints under it.)
			return SNew(SVerticalBox)
			+ SVerticalBox::Slot().FillHeight(1.f)
			[
				SNew(SScrollBox).ScrollBarThickness(FVector2D(4.f, 4.f))
				+ SScrollBox::Slot()[Box]
			]
			// SWRButton's leather tile would size it to 256 units in an auto-height slot: give it its height.
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 10.f * U, 0.f, 0.f)
			[
				SNew(SBox).HeightOverride(44.f * U)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.5f)
					[
						SNew(SWRButton).Text(LOCTEXT("ShowOnMapBtn", "Show on map")).Primary(true).FontSize(14)
						.OnClicked_Lambda([this]() { State().Centre = FVector2D(Live.World.X, Live.World.Y); State().Zoom = FMath::Max(State().Zoom, 3.f); SWRMapView::Clamp(State()); return FReply::Handled(); })
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).Padding(10.f * U, 0.f, 0.f, 0.f)
					[
						SNew(SWRButton).Text(LOCTEXT("WholeIsland", "Whole island")).Ghost(true).FontSize(14)
						.OnClicked_Lambda([]() { State().Centre = FVector2D::ZeroVector; State().Zoom = 1.f; return FReply::Handled(); })
					]
				]
			];
		}

		TSharedRef<SWidget> Controls()
		{
			const auto Hint = [](const TCHAR* Icon, const FText& Text) -> TSharedRef<SWidget>
			{
				return SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 7.f * U, 0.f)[SNew(SBox).WidthOverride(18.f * U).HeightOverride(18.f * U)[SNew(SImage).Image(Glyph(Icon)).ColorAndOpacity(WRUI::Ink2)]]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[WRUI::Text(Text, WRUI::Body(12, 500), WRUI::Ink2)];
			};
			return SNew(SWRPanel).Kind(EWRPanel::Inset).Padding(FMargin(14.f * U, 10.f * U))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()[Hint(TEXT("mouse_left"), LOCTEXT("DragPan", "Drag: pan"))]
					+ SHorizontalBox::Slot().FillWidth(1.f)
					+ SHorizontalBox::Slot().AutoWidth()[Hint(TEXT("mouse_wheel"), LOCTEXT("WheelZoom", "Wheel: zoom"))]
					+ SHorizontalBox::Slot().FillWidth(1.f)
					+ SHorizontalBox::Slot().AutoWidth()[Hint(TEXT("mouse_left"), LOCTEXT("ClickMarker", "Click: details"))]
					+ SHorizontalBox::Slot().FillWidth(1.f)
					+ SHorizontalBox::Slot().AutoWidth()[Hint(TEXT("mouse_right"), LOCTEXT("RightClickPin", "Right-click: pin or waypoint"))]
				];
		}
	};
} // namespace WRMapTab

const TArray<WRUIMap::FPin>& WRUIMap::GetPins(const UWorld* World)
{
	const TArray<WRUIMap::FPin>& Pins = WRMapTab::PinsFor(World);
	// Read every frame by the compass and the map: the moment to send a changed list up (WRClanPins, once a second).
	if (World && WRClanPins::FlushDue())
	{
		TArray<FWRSharedPin> Own;
		for (const WRUIMap::FPin& Pin : Pins)
		{
			FWRSharedPin& S = Own.AddDefaulted_GetRef();
			S.Where = Pin.Where;
			S.Glyph = Pin.Glyph;
			S.Label = Pin.Label;
		}
		WRClanPins::Send(World, Own);
	}
	return Pins;
}

FString WRUIMap::PinGlyphName(uint8 Glyph)
{
	static const TCHAR* Names[] = { TEXT("Camp"), TEXT("Ore"), TEXT("Danger"), TEXT("Creature"), TEXT("Loot"), TEXT("Flag") };
	return Names[FMath::Min<uint8>(Glyph, 5)];
}

void WRUIMap::DrawPinGlyph(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geo, const FVector2D& Centre, float Size, uint8 Glyph, const FLinearColor& Color)
{
	// Unit shapes (-1..1, y down) stroked at Size / 2 a unit: a tent, a cut gem, a warning triangle, a paw, a chest, a flag.
	const float H = Size * 0.5f;
	const float W = FMath::Max(1.f, Size * 0.09f);
	const auto P = [&](float X, float Y) { return FVector2f(Centre.X + X * H, Centre.Y + Y * H); };
	const auto Lines = [&](std::initializer_list<FVector2f> Pts, bool bClosed)
	{
		TArray<FVector2f> A(Pts);
		if (bClosed && A.Num() > 0) { const FVector2f First = A[0]; A.Add(First); }   // a copy: Add may move the array
		FSlateDrawElement::MakeLines(Out, Layer, Geo.ToPaintGeometry(), MoveTemp(A), ESlateDrawEffect::None, Color, true, W);
	};
	const auto Ring = [&](float CX, float CY, float R)
	{
		TArray<FVector2f> A;
		for (int32 i = 0; i <= 12; ++i) { const float Ang = i * 2.f * PI / 12.f; A.Add(P(CX + FMath::Cos(Ang) * R, CY + FMath::Sin(Ang) * R)); }
		FSlateDrawElement::MakeLines(Out, Layer, Geo.ToPaintGeometry(), MoveTemp(A), ESlateDrawEffect::None, Color, true, W);
	};
	switch (FMath::Min<uint8>(Glyph, 5))
	{
	case 0:   // camp: a tent on the ground, its door open
		Lines({ P(-0.85f, 0.7f), P(0.f, -0.75f), P(0.85f, 0.7f) }, false);
		Lines({ P(-1.f, 0.7f), P(1.f, 0.7f) }, false);
		Lines({ P(0.f, -0.1f), P(-0.25f, 0.7f) }, false);
		break;
	case 1:   // ore: a cut gem
		Lines({ P(-0.55f, -0.65f), P(0.55f, -0.65f), P(0.85f, -0.2f), P(0.f, 0.85f), P(-0.85f, -0.2f) }, true);
		Lines({ P(-0.85f, -0.2f), P(0.85f, -0.2f) }, false);
		Lines({ P(-0.25f, -0.65f), P(0.f, 0.85f), P(0.25f, -0.65f) }, false);
		break;
	case 2:   // danger: a warning triangle with its mark
		Lines({ P(0.f, -0.85f), P(0.9f, 0.75f), P(-0.9f, 0.75f) }, true);
		Lines({ P(0.f, -0.3f), P(0.f, 0.25f) }, false);
		Ring(0.f, 0.5f, 0.06f);
		break;
	case 3:   // creature: a paw
		Ring(0.f, 0.35f, 0.38f);
		Ring(-0.62f, -0.2f, 0.2f);
		Ring(-0.22f, -0.6f, 0.2f);
		Ring(0.22f, -0.6f, 0.2f);
		Ring(0.62f, -0.2f, 0.2f);
		break;
	case 4:   // loot: a chest with its lid and lock
		Lines({ P(-0.85f, -0.15f), P(0.85f, -0.15f), P(0.85f, 0.7f), P(-0.85f, 0.7f) }, true);
		Lines({ P(-0.85f, -0.15f), P(-0.7f, -0.6f), P(0.7f, -0.6f), P(0.85f, -0.15f) }, false);
		Lines({ P(0.f, -0.15f), P(0.f, 0.25f) }, false);
		break;
	default:  // flag: a pole and its cloth
		Lines({ P(-0.55f, 0.9f), P(-0.55f, -0.9f) }, false);
		Lines({ P(-0.55f, -0.85f), P(0.75f, -0.5f), P(-0.55f, -0.1f) }, false);
		break;
	}
}

bool WRUIMap::GetWaypoint(const UWorld* World, FVector& OutWhere)
{
	const WRMapTab::FWaypoint& W = WRMapTab::Waypoint();
	if (!W.bSet || !World || W.World.Get() != World) return false;
	OutWhere = W.Where;
	return true;
}

void WRUIMap::SetWaypoint(const UWorld* World, const FVector& Where)
{
	WRMapTab::FWaypoint& W = WRMapTab::Waypoint();
	W.World = World;
	W.Where = Where;
	W.bSet = World != nullptr;
	UE_LOG(LogWildreach, Log, TEXT("WAYPOINT set at %.0f %.0f"), Where.X, Where.Y);
}

void WRUIMap::ClearWaypoint()
{
	if (WRMapTab::Waypoint().bSet) UE_LOG(LogWildreach, Log, TEXT("WAYPOINT cleared"));
	WRMapTab::Waypoint() = WRMapTab::FWaypoint();
}

void WRUIMap::Flash(const TArray<FVector>& Where, const FString& Name, float Seconds)
{
	WRMapTab::FMapFlash& F = WRMapTab::MapFlash();
	F.Where = Where;
	F.Name = Name;
	F.From = FPlatformTime::Seconds();
	F.Until = F.From + FMath::Max(0.5f, Seconds);
	if (Where.Num() == 0) return;
	// Centre the view on the vision, close enough in that the places read as a group.
	FVector2D Sum = FVector2D::ZeroVector;
	for (const FVector& P : Where) Sum += FVector2D(P.X, P.Y);
	WRMapTab::FMapState& S = WRMapTab::State();
	S.Centre = Sum / float(Where.Num());
	S.Zoom = FMath::Min(S.ZoomLimit, FMath::Max(S.Zoom, 4.f));
}

TSharedRef<SWidget> WRUIMap::MakeWakeMap(const FWakeMapArgs& Args)
{
	using namespace WRMapTab;
	// Its own view, apart from the journal map's: framed afresh each death, every place shown, closer zoom allowed (a
	// bed is often a few metres from where you fell; past 12x the picture's 4 m pixels blur).
	const TSharedRef<FMapState> ViewState = MakeShared<FMapState>();
	ViewState->ZoomLimit = 12.f;
	const TFunction<const FWRDeathNote*()> Note = Args.Note;
	const TFunction<bool(int32)> Resting = Args.Resting;
	const TFunction<void(int32)> Pick = Args.Pick;
	const TSharedRef<SWidget> View = SNew(SWRMapView)
		.ViewState(ViewState)
		.Markers([Note, Resting]()
		{
			TArray<FMarker> Out;
			const FWRDeathNote* N = Note ? Note() : nullptr;
			for (int32 i = 0; N && i < N->Wake.Num(); ++i)
			{
				const FWRWakeOption& O = N->Wake[i];
				FMarker& M = Out.AddDefaulted_GetRef();
				M.Key = FString::Printf(TEXT("wake:%d"), i);
				M.Cat = O.Kind == TEXT("camp") ? ECat::Camp : ECat::Bed;
				M.Name = O.Name;
				M.Kind = O.Kind.ToString();
				M.World = O.At;
				M.bMine = !O.bClan;
				M.Alpha = Resting && Resting(i) ? 0.45f : 1.f;
			}
			return Out;
		})
		.OnPick([Pick](const FString& Key) { if (Pick && Key.StartsWith(TEXT("wake:"))) Pick(FCString::Atoi(*Key.RightChop(5))); })
		.Chosen([Note]() { const FWRDeathNote* N = Note ? Note() : nullptr; return N ? FString::Printf(TEXT("wake:%d"), N->WakePick) : FString(); })
		.Fell([Note]() { const FWRDeathNote* N = Note ? Note() : nullptr; return N ? N->DeathAt : FVector::ZeroVector; })
		.FitVersion(Args.Version);
	return SNew(SWRPanel).Kind(EWRPanel::Leather).Padding(FMargin(9.f * U))
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[View]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(14.f * U)[Compass()]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(14.f * U)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[MapButton(TEXT("plus"), LOCTEXT("ZoomIn", "Zoom in"), [ViewState]() { SWRMapView::ZoomBy(*ViewState, 1.4f); })]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f * U, 0.f, 0.f)[MapButton(TEXT("minus"), LOCTEXT("ZoomOut", "Zoom out"), [ViewState]() { SWRMapView::ZoomBy(*ViewState, 1.f / 1.4f); })]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 16.f * U, 0.f, 0.f)
			[
				SNew(SBorder).Visibility(EVisibility::HitTestInvisible).BorderImage(WRUI::Box(FLinearColor(0.02f, 0.02f, 0.025f, 0.82f), 14.f * U, WRUI::Brass2, 1.f))
				.Padding(FMargin(16.f * U, 6.f * U))
				[
					WRUI::Text(LOCTEXT("WakeMapHint", "Click a bed or camp to wake there"), WRUI::Body(13, 600), WRUI::Ink2)
				]
			]
		];
}

bool WRUIMap::FindMarkerOnScreen(const FString& Name, FVector2D& OutScreen)
{
	const TSharedPtr<const WRMapTab::SWRMapView> View = WRMapTab::SWRMapView::LastPainted().Pin();
	return View.IsValid() && View->ScreenPosOf(Name, OutScreen);
}

WR_REGISTER_JOURNAL_TAB("map", [](AWRPlayerController* PC) -> TSharedRef<SWidget> { return SNew(WRMapTab::SWRMapTabWidget).PC(PC); });

#undef LOCTEXT_NAMESPACE
