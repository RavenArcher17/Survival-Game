// The journal (mockups "Inventory", "Crafting", "Paths", "Life skills", "Map"): one stone window with a leather tab
// strip; each tab's content is a factory registered by name with WR_REGISTER_JOURNAL_TAB ("inventory", "crafting",
// "paths", "skills", "map", "clan"). The window follows the controller's menu state, so I / J / P / K / M / O switch tabs.

#include "WRPlayerUI.h"
#include "WRPadInput.h"
#include "WRUIStyle.h"
#include "WRUIWidgets.h"
#include "WRKeyBindings.h"
#include "WRPathComponent.h"
#include "WRPlayerController.h"
#include "WRPlayerState.h"
#include "WRTuning.h"
#include "WRUIMotion.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "WRUI"

using WRUI::U;

class SWRJournal : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SWRJournal) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AWRPlayerController>, PC)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		PC = InArgs._PC;
		struct FTab { EWRMenu Menu; FText Name; const TCHAR* Action; };
		const FTab Tabs[] = {
			{ EWRMenu::Inventory, LOCTEXT("TabInventory", "Inventory"), TEXT("Inventory") },
			{ EWRMenu::Craft, LOCTEXT("TabCrafting", "Crafting"), TEXT("Crafting") },
			{ EWRMenu::Paths, LOCTEXT("TabPaths", "Paths"), TEXT("Paths") },
			{ EWRMenu::Skills, LOCTEXT("TabSkills", "Skills"), TEXT("Skills") },
			{ EWRMenu::Map, LOCTEXT("TabMap", "Map"), TEXT("Map") },
			{ EWRMenu::Quests, LOCTEXT("TabQuests", "Quests"), TEXT("Quests") },
			{ EWRMenu::Artifacts, LOCTEXT("TabArtifacts", "Artifacts"), TEXT("Artifacts") },
			{ EWRMenu::Deeds, LOCTEXT("TabDeeds", "Deeds"), TEXT("Deeds") },
			{ EWRMenu::Clan, LOCTEXT("TabClan", "Clan"), TEXT("Clan") },
		};
		TSharedRef<SHorizontalBox> Strip = SNew(SHorizontalBox);
		// On a pad, LB / RB walk the pages (WRPlayerUI::PadTab): their buttons sit at the strip's ends.
		const auto PadCap = [](const TCHAR* Verb)
		{
			const FName V(Verb);
			return SNew(SWRKeyCap).FontSize(11).Text_Lambda([V]() { return WRInput::UsingPad() ? WRInput::PadButton(V) : FText::GetEmpty(); });
		};
		Strip->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 10.f * U, 0.f)[PadCap(TEXT("TabPrev"))];
		for (const FTab& T : Tabs)
		{
			const EWRMenu Menu = T.Menu;
			const FName Action(T.Action);
			Strip->AddSlot().AutoWidth().Padding(0.f, 0.f, 4.f * U, 0.f)
			[
				SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").Cursor(EMouseCursor::Hand)
				.OnClicked_Lambda([this, Menu]() { if (PC.IsValid() && !IsOn(Menu)) PC->SetMenu(Menu); return FReply::Handled(); })   // (the open tab's key closes the journal; clicking it doesn't)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(11.f * U, 8.f * U, 11.f * U, 6.f * U)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							WRUI::Text(T.Name, WRUI::Title(15), TAttribute<FSlateColor>::CreateLambda([this, Menu]() { return FSlateColor(IsOn(Menu) ? WRUI::Ink : WRUI::Ink3); }), true)
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(7.f * U, 0.f, 0.f, 0.f)
						[
							SNew(SWRKeyCap).FontSize(10).Text_Lambda([Action]() { return WRInput::ActionKey(Action); })
						]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SBox).HeightOverride(2.f)[SNew(SImage).Image(WRUI::White()).ColorAndOpacity_Lambda([this, Menu]() { return IsOn(Menu) ? WRUI::Brass : FLinearColor::Transparent; })]
					]
				]
			];
		}

		Strip->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(4.f * U, 0.f, 0.f, 0.f)[PadCap(TEXT("TabNext"))];

		ChildSlot
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SBackgroundBlur).BlurStrength(8.f)[SNew(SImage).Image(WRUI::White()).ColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.5f))]]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(1440.f * U).HeightOverride(812.f * U)
				[
					SNew(SWRPanel).Kind(EWRPanel::Stone).Rivets(true).BrassTrim(true).Padding(FMargin(10.f * U))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SBox).HeightOverride(60.f * U)
							[
								SNew(SWRPanel).Kind(EWRPanel::Leather).Padding(FMargin(18.f * U, 0.f))
								[
									// The tabs at their own width; your name and level in what's left, ending in an ellipsis
									// when that's too little (12-07: the strip was the slot that gave way, and squeezed, its nine
									// tabs ran on under the name: Clan's key under "Snapper · Level 3 · Fire" at 1280x720).
									SNew(SHorizontalBox)
									+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Strip]
									+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).HAlign(HAlign_Right).Padding(12.f * U, 0.f, 14.f * U, 0.f)
									[
										SNew(STextBlock)
										.Text(TAttribute<FText>::CreateLambda([this]() { return WhoLine(); }))
										.Font(WRUI::Caps(13))
										.ColorAndOpacity(WRUI::Ink2)
										.ShadowOffset(FVector2D(1.f, 1.f))
										.ShadowColorAndOpacity(WRUI::Shadow)
										.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
									]
									+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
									[
										SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").Cursor(EMouseCursor::Hand).ToolTipText(LOCTEXT("Close", "Close (Esc)"))
										.OnClicked_Lambda([this]() { if (PC.IsValid()) PC->SetMenu(EWRMenu::None); return FReply::Handled(); })
										[
											SNew(SBox).WidthOverride(36.f * U).HeightOverride(36.f * U)
											[
												SNew(SOverlay)
												+ SOverlay::Slot()[SNew(SImage).Image(WRUI::Box(FLinearColor(0.f, 0.f, 0.f, 0.35f), 4.f, WRUI::Brass2, 1.f))]
												+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[WRUI::Text(FText::FromString(TEXT("X")), WRUI::Title(15), WRUI::Ink)]
											]
										]
									]
								]
							]
						]
						+ SVerticalBox::Slot().FillHeight(1.f).Padding(FMargin(16.f * U, 22.f * U, 16.f * U, 14.f * U))
						[
							SAssignNew(Content, SBox)
						]
					]
				]
			]
		];
		ShowTab();
	}

	virtual void Tick(const FGeometry& Geo, const double Time, const float Delta) override
	{
		SCompoundWidget::Tick(Geo, Time, Delta);
		if (PC.IsValid() && PC->GetMenu() != Shown)
		{
			ShowTab();
			WRUI::MeasureNow(*Content, Geo.Scale);   // (this is inside Slate's paint: see MeasureNow)
		}
	}

private:
	TWeakObjectPtr<AWRPlayerController> PC;
	TSharedPtr<SBox> Content;
	EWRMenu Shown = EWRMenu::None;

	bool IsOn(EWRMenu Menu) const { return PC.IsValid() && PC->GetMenu() == Menu; }

	FText WhoLine() const
	{
		const AWRPlayerState* PS = PC.IsValid() ? PC->GetPlayerState<AWRPlayerState>() : nullptr;
		const UWRPathComponent* Paths = PC.IsValid() && PC->GetPawn() ? UWRPathComponent::FindFor(PC->GetPawn()) : nullptr;
		if (!PS) return FText::GetEmpty();
		return FText::FromString(FString::Printf(TEXT("%s · Level %d%s"), *PS->GetPlayerName(), Paths ? Paths->GetCharacterLevel() : 1,
			Paths && !Paths->GetMainPath().IsNone() ? *(TEXT(" · ") + Paths->GetMainPath().ToString()) : TEXT("")));
	}

	void ShowTab()
	{
		if (!PC.IsValid() || !Content.IsValid()) return;
		Shown = PC->GetMenu();
		const TCHAR* Tab = Shown == EWRMenu::Inventory ? TEXT("inventory") : Shown == EWRMenu::Craft ? TEXT("crafting") : Shown == EWRMenu::Paths ? TEXT("paths")
			: Shown == EWRMenu::Skills ? TEXT("skills") : Shown == EWRMenu::Map ? TEXT("map") : Shown == EWRMenu::Clan ? TEXT("clan") : Shown == EWRMenu::Quests ? TEXT("quests") : Shown == EWRMenu::Artifacts ? TEXT("artifacts") : Shown == EWRMenu::Deeds ? TEXT("deeds") : nullptr;
		const FWRScreenFactory* Factory = Tab ? FWRScreens::FindTab(Tab) : nullptr;
		TSharedRef<SWidget> Page = Factory ? (*Factory)(PC.Get())
			: StaticCastSharedRef<SWidget>(SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)[WRUI::Text(LOCTEXT("TabSoon", "This page is on its way."), WRUI::Title(18), WRUI::Ink3)]);
		// A new tab eases in (the window itself already does when it opens, so not the first one).
		if (bShownOnce)
		{
			Page = SNew(SWRAppear).Seconds(WRTune(TEXT("flow.tabInSeconds"), 0.15f)).Offset(FVector2D(0.f, 10.f))[Page];
		}
		bShownOnce = true;
		Content->SetContent(Page);
	}
	bool bShownOnce = false;
};

WR_REGISTER_SCREEN("journal", [](AWRPlayerController* PC) -> TSharedRef<SWidget> { return SNew(SWRJournal).PC(PC); });

#undef LOCTEXT_NAMESPACE
