// Driving the UI the way a player does, for tests. WRClick presses the mouse on a piece of on-screen text (a button's
// label, a tab, a recipe) and WRKey presses a key, both handed to Slate as the real mouse and keyboard are, so they go
// through hit-testing, mouse capture and keyboard focus. WRMenu, WRSettings and WRCraft call the menus' code directly
// and skip all of that, which is how menus that wouldn't take clicks went unnoticed. Tools\menutest.ps1 uses these.

#include "Wildreach.h"
#include "WRCharacter.h"
#include "WRPlayerController.h"
#include "WRUIFlow.h"
#include "WRUIMap.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Layout/WidgetPath.h"
#include "Widgets/SWindow.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"

namespace WRUIDrive
{
	struct FFound
	{
		TSharedPtr<SWidget> Widget;
		FString Text;
		FVector2D Centre = FVector2D::ZeroVector;
	};

	TSharedPtr<SWindow> GameWindow()
	{
		return GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWindow() : nullptr;
	}

	void CollectText(const TSharedRef<SWidget>& W, TArray<TSharedRef<SWidget>>& Out)
	{
		const EVisibility V = W->GetVisibility();
		if (V == EVisibility::Collapsed || V == EVisibility::Hidden) return;
		if (W->GetType() == TEXT("STextBlock")) Out.Add(W);
		FChildren* Children = W->GetChildren();
		for (int32 i = 0; Children && i < Children->Num(); ++i) CollectText(Children->GetChildAt(i), Out);
	}

	/** Every piece of text drawn in the game window, top to bottom then left to right, with its centre on screen (or, with
	 *  bOffWindowToo, anywhere: a list's rows scrolled far past its foot). */
	TArray<FFound> VisibleText(bool bOffWindowToo = false)
	{
		TArray<FFound> Out;
		const TSharedPtr<SWindow> Window = GameWindow();
		if (!Window.IsValid() || !FSlateApplication::IsInitialized()) return Out;
		TArray<TSharedRef<SWidget>> Texts;
		CollectText(Window.ToSharedRef(), Texts);
		const FSlateRect Client = Window->GetClientRectInScreen();
		for (const TSharedRef<SWidget>& W : Texts)
		{
			FWidgetPath Path;
			if (!FSlateApplication::Get().FindPathToWidget(W, Path) || !Path.IsValid()) continue;
			const FString Text = StaticCastSharedRef<STextBlock>(W)->GetText().ToString().TrimStartAndEnd();
			if (Text.IsEmpty()) continue;
			const FVector2D Centre(Path.Widgets.Last().Geometry.GetAbsolutePositionAtCoordinates(FVector2D(0.5, 0.5)));
			if (!bOffWindowToo && !Client.ContainsPoint(Centre)) continue;
			Out.Add({ W, Text, Centre });
		}
		Out.Sort([](const FFound& A, const FFound& B) { return FMath::Abs(A.Centre.Y - B.Centre.Y) > 4.0 ? A.Centre.Y < B.Centre.Y : A.Centre.X < B.Centre.X; });
		return Out;
	}

	/** Text equal to Label (or, failing that, containing it). "On/Off" (a slash and no spaces) matches either. */
	TArray<FFound> Matching(const TArray<FFound>& All, const FString& Label)
	{
		TArray<FString> Alts;
		if (!Label.Contains(TEXT(" ")) && Label.Contains(TEXT("/"))) Label.ParseIntoArray(Alts, TEXT("/"));
		else Alts.Add(Label);
		const auto Is = [&Alts](const FFound& F, bool bExact)
		{
			return Alts.ContainsByPredicate([&F, bExact](const FString& A) { return bExact ? F.Text.Equals(A, ESearchCase::IgnoreCase) : F.Text.Contains(A, ESearchCase::IgnoreCase); });
		};
		TArray<FFound> Out = All.FilterByPredicate([&Is](const FFound& F) { return Is(F, true); });
		if (Out.Num() == 0) Out = All.FilterByPredicate([&Is](const FFound& F) { return Is(F, false); });
		return Out;
	}

	/** True when a click at Pos would reach Widget's own control (it, or one of the few widgets holding it), not
	 *  something drawn on top. OutUnder: the innermost widgets the click lands on. */
	bool Reaches(const FVector2D& Pos, const TSharedPtr<SWidget>& Widget, FString& OutUnder)
	{
		const TSharedPtr<SWindow> Window = GameWindow();
		if (!Window.IsValid()) return false;
		const FWidgetPath Hit = FSlateApplication::Get().LocateWindowUnderMouse(Pos, { Window.ToSharedRef() });
		TArray<FString> Tail;
		for (int32 i = Hit.Widgets.Num() - 1; i >= 0 && Tail.Num() < 5; --i) Tail.Add(Hit.Widgets[i].Widget->GetTypeAsString());
		OutUnder = Tail.Num() > 0 ? FString::Join(Tail, TEXT("<")) : TEXT("nothing");
		int32 Depth = 0;
		for (TSharedPtr<SWidget> W = Widget; W.IsValid() && Depth < 6; W = W->GetParentWidget(), ++Depth)
		{
			if (Hit.ContainsWidget(W.Get())) return true;
		}
		return false;
	}

	/** The button holding Widget, if it's in one. */
	TSharedPtr<SButton> ButtonOf(const TSharedPtr<SWidget>& Widget)
	{
		for (TSharedPtr<SWidget> W = Widget; W.IsValid(); W = W->GetParentWidget())
		{
			if (W->GetType() == TEXT("SButton")) return StaticCastSharedPtr<SButton>(W);
		}
		return nullptr;
	}

	/** A mouse move to Pos, a press and a release. OutButton: how the button under it took it (hovered / pressed). */
	void Click(const FVector2D& Pos, const FKey& Button, const TSharedPtr<SButton>& Target, FString& OutButton)
	{
		FSlateApplication& App = FSlateApplication::Get();
		const uint32 User = FSlateApplication::CursorUserIndex, Pointer = FSlateApplication::CursorPointerIndex;
		App.ProcessMouseMoveEvent(FPointerEvent(User, Pointer, Pos, App.GetCursorPos(), TSet<FKey>(), EKeys::Invalid, 0.f, FModifierKeysState()));
		const bool bHovered = Target.IsValid() && Target->IsHovered();
		// Slate only lets a widget capture the mouse (which a button needs between press and release) while the game is
		// the active app. A test's window behind another (the host's, under the friend's) isn't, so every click there
		// fell through; a player's real click makes the game active first. And no native window: that would have
		// Windows capture the mouse for a window that may not be in front.
		const bool bWasAllowed = App.GetHandleDeviceInputWhenApplicationNotActive();
		App.SetHandleDeviceInputWhenApplicationNotActive(true);
		App.ProcessMouseButtonDownEvent(nullptr, FPointerEvent(User, Pointer, Pos, Pos, TSet<FKey>({ Button }), Button, 0.f, FModifierKeysState()));
		const bool bPressed = Target.IsValid() && Target->IsPressed();
		const bool bHeld = Target.IsValid() && Target->HasMouseCapture();
		App.ProcessMouseButtonUpEvent(FPointerEvent(User, Pointer, Pos, Pos, TSet<FKey>(), Button, 0.f, FModifierKeysState()));
		App.SetHandleDeviceInputWhenApplicationNotActive(bWasAllowed);
		OutButton = Target.IsValid() ? FString::Printf(TEXT("button hovered=%d pressed=%d captured=%d enabled=%d"), bHovered, bPressed, bHeld, Target->IsEnabled()) : TEXT("no button");
	}

	void Press(const FKey& Key, bool bShift = false)
	{
		const FModifierKeysState Mods(bShift, false, false, false, false, false, false, false, false);
		FSlateApplication& App = FSlateApplication::Get();
		const uint32* KeyCodePtr = nullptr;
		const uint32* CharCodePtr = nullptr;
		FInputKeyManager::Get().GetCodesFromKey(Key, KeyCodePtr, CharCodePtr);
		const uint32 KeyCode = KeyCodePtr ? *KeyCodePtr : 0, CharCode = CharCodePtr ? *CharCodePtr : 0;
		const uint32 User = FSlateApplication::CursorUserIndex;
		App.ProcessKeyDownEvent(FKeyEvent(Key, Mods, User, false, CharCode, KeyCode));
		if (CharCode >= 32 && !bShift) App.ProcessKeyCharEvent(FCharacterEvent(TCHAR(CharCode), FModifierKeysState(), User, false));
		App.ProcessKeyUpEvent(FKeyEvent(Key, FModifierKeysState(), User, false, CharCode, KeyCode));
	}

	const TCHAR* MenuName(EWRMenu M)
	{
		static const TCHAR* Names[] = { TEXT("none"), TEXT("crafting"), TEXT("inventory"), TEXT("build"), TEXT("chest"), TEXT("claim"), TEXT("tame"),
			TEXT("taming"), TEXT("skills"), TEXT("paths"), TEXT("map"), TEXT("hearth"), TEXT("settings"), TEXT("door"), TEXT("clan"),
			TEXT("cook"), TEXT("machine"), TEXT("tamecard"), TEXT("incubator"), TEXT("stable"), TEXT("world"), TEXT("quests"),
			TEXT("artifacts"), TEXT("deeds"), TEXT("god") };
		static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EWRMenu::God) + 1, "a name for every EWRMenu");
		const int32 i = static_cast<int32>(M);
		return i >= 0 && i < UE_ARRAY_COUNT(Names) ? Names[i] : TEXT("?");
	}

	/** True when a click at Pos lands on Widget itself (or inside it), as drawn last. */
	bool LandsOn(const FVector2D& Pos, const TSharedPtr<SWidget>& Widget)
	{
		const TSharedPtr<SWindow> Window = GameWindow();
		return Window.IsValid() && Widget.IsValid() && FSlateApplication::Get().LocateWindowUnderMouse(Pos, { Window.ToSharedRef() }).ContainsWidget(Widget.Get());
	}

	static constexpr int32 ClickTries = 20;   // 0.1 s apart

	/** The scroll box holding Widget, if it's in one. */
	TSharedPtr<SScrollBox> ScrollOf(const TSharedPtr<SWidget>& Widget)
	{
		for (TSharedPtr<SWidget> W = Widget; W.IsValid(); W = W->GetParentWidget())
		{
			if (W->GetType() == TEXT("SScrollBox")) return StaticCastSharedPtr<SScrollBox>(W);
		}
		return nullptr;
	}

	/** Text a list has scrolled out of sight (a row below its fold, or above): each list holding one brought round to it,
	 *  as a player scrolls to the row they want before clicking. True when there was one to scroll. */
	bool ScrollIntoSight(const TArray<FFound>& In)
	{
		FString Ignored;
		if (In.ContainsByPredicate([&Ignored](const FFound& F) { return Reaches(F.Centre, F.Widget, Ignored); })) return false;
		bool bAny = false;
		for (const FFound& F : In)
		{
			if (const TSharedPtr<SScrollBox> S = ScrollOf(F.Widget)) { S->ScrollDescendantIntoView(F.Widget, false, EDescendantScrollDestination::Center); bAny = true; }
		}
		return bAny;
	}

	/** WRClick's work, for the whole line it was given. A label's button that a click there wouldn't land on yet (the
	 *  panel changed and a slow client hasn't drawn it since: what the mouse hits is still the old layout, the friend's
	 *  Craft button at 5 frames a second) is looked for again every 0.1 s, for up to 2 s, as a player clicks what they
	 *  see. Something that stays on top of it still takes the click, and the log says what it was. */
	void ClickText(const FString& Whole, int32 TriesLeft)
	{
		FString Line = Whole;
		FKey Button = EKeys::LeftMouseButton;
		if (Line.EndsWith(TEXT(" rmb"))) { Button = EKeys::RightMouseButton; Line.LeftChopInline(4); }
		FString Label = Line, Anchor;
		Line.Split(TEXT("@"), &Label, &Anchor);
		int32 Nth = 1;
		FString Base, Num;
		if (Label.Split(TEXT("#"), &Base, &Num, ESearchCase::IgnoreCase, ESearchDir::FromEnd) && Num.TrimStartAndEnd().IsNumeric())
		{
			Label = Base;
			Nth = FMath::Max(1, FCString::Atoi(*Num));
		}
		Label.TrimStartAndEndInline();
		Anchor.TrimStartAndEndInline();
		const TArray<FFound> All = VisibleText();
		// A row out of sight in its list (the New world form's Day length, under the fold at 1600x900): the list scrolled to
		// it first, once, and looked for again when that's drawn.
		if (TriesLeft == ClickTries && ScrollIntoSight(Matching(VisibleText(true), Anchor.IsEmpty() ? Label : Anchor)))
		{
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Whole, TriesLeft](float) { ClickText(Whole, TriesLeft - 1); return false; }), 0.3f);
			return;
		}
		// Of the matches, the ones a click would reach, as a player only clicks what they can see: text covered by a
		// window on top (the settings window's World page is built behind the main menu, its rows under the New world
		// form's) isn't a candidate. When nothing reaches, all stay: the click's own log shows it fell on something else.
		const auto InSight = [](TArray<FFound> In)
		{
			FString Ignored;
			TArray<FFound> Seen = In.FilterByPredicate([&Ignored](const FFound& F) { return Reaches(F.Centre, F.Widget, Ignored); });
			return Seen.Num() > 0 ? Seen : In;
		};
		TArray<FFound> Hits = InSight(Matching(All, Label));
		if (!Anchor.IsEmpty())
		{
			const TArray<FFound> Anchors = InSight(Matching(All, Anchor));
			if (Anchors.Num() == 0) Hits.Reset();
			else
			{
				const FVector2D At = Anchors[0].Centre;
				Hits.Sort([At](const FFound& A, const FFound& B) { return FMath::Abs(A.Centre.Y - At.Y) + 0.01 * FMath::Abs(A.Centre.X - At.X) < FMath::Abs(B.Centre.Y - At.Y) + 0.01 * FMath::Abs(B.Centre.X - At.X); });
			}
		}
		if (Hits.Num() < Nth)
		{
			TArray<FString> Seen;
			for (const FFound& F : All) Seen.AddUnique(F.Text.Left(30));
			UE_LOG(LogWildreach, Warning, TEXT("CLICK \"%s\" not on screen (%d matches); on screen: %s"), *Line, Hits.Num(), *FString::Join(Seen, TEXT(" | ")).Left(1500));
			return;
		}
		const FFound& F = Hits[Nth - 1];
		const TSharedPtr<SButton> Target = ButtonOf(F.Widget);
		if (Target.IsValid() && TriesLeft > 0 && !LandsOn(F.Centre, Target))
		{
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Whole, TriesLeft](float) { ClickText(Whole, TriesLeft - 1); return false; }), 0.1f);
			return;
		}
		FString Under, Took;
		const bool bReaches = Reaches(F.Centre, F.Widget, Under);
		Click(F.Centre, Button, Target, Took);
		const FString Waited = TriesLeft < ClickTries ? FString::Printf(TEXT(", looked for again %d times (scrolled to, or its button drawn)"), ClickTries - TriesLeft) : FString();
		UE_LOG(LogWildreach, Log, TEXT("CLICK \"%s\" at %.0f,%.0f reaches=%d (%s; under %s%s)"), *F.Text, F.Centre.X, F.Centre.Y, bReaches ? 1 : 0, *Took, *Under, *Waited);
	}

	// WRClick <text> [#n] [@ <text on the same row>]: click the nth match (from 1, top to bottom), or the match nearest
	// the row of another label ("WRClick Off @ Vertical sync"). Exact text wins over text that only contains it.
	FAutoConsoleCommandWithWorldAndArgs ClickCommand(TEXT("WRClick"),
		TEXT("Testing: click on-screen text as the mouse would. WRClick <text> [#n] [@ <text on the same row>] [rmb]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld*) { ClickText(FString::Join(Args, TEXT(" ")), ClickTries); }));

	// WRClickMap <name>: click a place on the map that's up (the death screen's places to wake, or the journal map's
	// markers), as the mouse would: a move there, a press and a release.
	FAutoConsoleCommandWithWorldAndArgs ClickMapCommand(TEXT("WRClickMap"),
		TEXT("Testing: click a named place on the map that is up, as the mouse would. WRClickMap <name>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld*)
		{
			const FString Name = FString::Join(Args, TEXT(" ")).TrimStartAndEnd();
			FVector2D Pos;
			if (!FSlateApplication::IsInitialized() || !WRUIMap::FindMarkerOnScreen(Name, Pos))
			{
				UE_LOG(LogWildreach, Warning, TEXT("CLICKMAP \"%s\" is on no map that's up"), *Name);
				return;
			}
			FString Under, Took;
			Reaches(Pos, nullptr, Under);
			Click(Pos, EKeys::LeftMouseButton, nullptr, Took);
			UE_LOG(LogWildreach, Log, TEXT("CLICKMAP \"%s\" at %.0f,%.0f (under %s)"), *Name, Pos.X, Pos.Y, *Under);
		}));

	// WRWheel <notches> <text>: turn the mouse wheel over a piece of text, as over a list to scroll it (negative goes down).
	FAutoConsoleCommandWithWorldAndArgs WheelCommand(TEXT("WRWheel"),
		TEXT("Testing: turn the mouse wheel over on-screen text. WRWheel <notches> <text>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld*)
		{
			if (Args.Num() < 2) return;
			const FString Label = FString::Join(TArray<FString>(Args.GetData() + 1, Args.Num() - 1), TEXT(" "));
			const TArray<FFound> Hits = Matching(VisibleText(), Label);
			if (Hits.Num() == 0)
			{
				UE_LOG(LogWildreach, Warning, TEXT("WHEEL \"%s\" not on screen"), *Label);
				return;
			}
			const FVector2D Pos = Hits[0].Centre;
			FSlateApplication& App = FSlateApplication::Get();
			const uint32 User = FSlateApplication::CursorUserIndex, Pointer = FSlateApplication::CursorPointerIndex;
			const bool bWasAllowed = App.GetHandleDeviceInputWhenApplicationNotActive();
			App.SetHandleDeviceInputWhenApplicationNotActive(true);
			App.ProcessMouseMoveEvent(FPointerEvent(User, Pointer, Pos, App.GetCursorPos(), TSet<FKey>(), EKeys::Invalid, 0.f, FModifierKeysState()));
			App.ProcessMouseWheelOrGestureEvent(FPointerEvent(User, Pointer, Pos, Pos, TSet<FKey>(), EKeys::Invalid, FCString::Atof(*Args[0]), FModifierKeysState()), nullptr);
			App.SetHandleDeviceInputWhenApplicationNotActive(bWasAllowed);
			UE_LOG(LogWildreach, Log, TEXT("WHEEL %s over \"%s\""), *Args[0], *Hits[0].Text);
		}));

	FAutoConsoleCommandWithWorldAndArgs KeyCommand(TEXT("WRKey"),
		TEXT("Testing: press and release a key as the keyboard would (WRKey I, WRKey Escape, WRKey Enter); WRKey E hold 0.6 keeps it down that long"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld*)
		{
			const FKey Key(Args.Num() > 0 ? FName(*Args[0]) : NAME_None);
			if (!Key.IsValid())
			{
				UE_LOG(LogWildreach, Warning, TEXT("KEY %s is not a key"), Args.Num() > 0 ? *Args[0] : TEXT("(none)"));
				return;
			}
			if (Args.Num() >= 3 && Args[1] == TEXT("hold"))
			{
				// Down now, up after a while (a held key: E on your own door or tame).
				const float Seconds = FMath::Max(0.05f, FCString::Atof(*Args[2]));
				FSlateApplication& App = FSlateApplication::Get();
				const uint32* KeyCodePtr = nullptr;
				const uint32* CharCodePtr = nullptr;
				FInputKeyManager::Get().GetCodesFromKey(Key, KeyCodePtr, CharCodePtr);
				const uint32 KeyCode = KeyCodePtr ? *KeyCodePtr : 0, CharCode = CharCodePtr ? *CharCodePtr : 0;
				const uint32 User = FSlateApplication::CursorUserIndex;
				App.ProcessKeyDownEvent(FKeyEvent(Key, FModifierKeysState(), User, false, CharCode, KeyCode));
				// Up that long after the game has surely read it down (two frames on, its input ticked between): timed from
				// the press itself, a hitch over the hold (the Graveyard's scenery built in the middle of one) had the game read
				// the press and the release in one frame, a tap (the door test's keypad never came up).
				const double DownAt = FPlatformTime::Seconds();
				const uint64 DownFrame = GFrameCounter;
				const TSharedRef<double> SeenAt = MakeShared<double>(-1.0);
				FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Key, User, CharCode, KeyCode, DownAt, DownFrame, Seconds, SeenAt](float)
				{
					const double Now = FPlatformTime::Seconds();
					if (GFrameCounter < DownFrame + 2) return true;
					if (*SeenAt < 0.0) *SeenAt = Now;
					if (Now - *SeenAt < Seconds) return true;
					if (FSlateApplication::IsInitialized()) FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(Key, FModifierKeysState(), User, false, CharCode, KeyCode));
					UE_LOG(LogWildreach, Log, TEXT("KEY %s up (%.2f s after the press, %d frames)"), *Key.ToString(), Now - DownAt, int32(GFrameCounter - DownFrame));
					return false;
				}), 0.f);
				UE_LOG(LogWildreach, Log, TEXT("KEY %s held %.2f s"), *Key.ToString(), Seconds);
				return;
			}
			Press(Key, Args.Num() >= 2 && Args[1] == TEXT("shift"));   // WRKey Slash shift: "?"
			UE_LOG(LogWildreach, Log, TEXT("KEY %s"), *Key.ToString());
		}));

	// WRMouseClick [x y] [rmb]: press the mouse at a point of the game window (fractions of its size; by default the
	// middle, where the crosshair is), for clicks in the world: placing and demolishing in build mode. The mouse doesn't
	// travel there first (with the cursor hidden, a move turns the camera and spoils the aim).
	bool HasCaptor()
	{
		const TSharedPtr<FSlateUser> User = FSlateApplication::Get().GetCursorUser();
		return User.IsValid() && User->GetCursorCaptor().IsValid();
	}

	FString CaptorName()
	{
		const TSharedPtr<FSlateUser> User = FSlateApplication::Get().GetCursorUser();
		return User.IsValid() && User->GetCursorCaptor().IsValid() ? User->GetCursorCaptor()->GetTypeAsString() : FString(TEXT("none"));
	}

	FAutoConsoleCommandWithWorldAndArgs MouseClickCommand(TEXT("WRMouseClick"),
		TEXT("Testing: click the mouse in the game window as a player would (WRMouseClick [x y] [rmb] [once]; fractions, default the middle)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld*)
		{
			const TSharedPtr<SWindow> Window = GameWindow();
			if (!Window.IsValid() || !FSlateApplication::IsInitialized()) return;
			const FKey Button = Args.Contains(TEXT("rmb")) ? EKeys::RightMouseButton : EKeys::LeftMouseButton;
			const float FX = Args.Num() >= 2 && Args[0].IsNumeric() ? FCString::Atof(*Args[0]) : 0.5f;
			const float FY = Args.Num() >= 2 && Args[1].IsNumeric() ? FCString::Atof(*Args[1]) : 0.5f;
			const FSlateRect R = Window->GetClientRectInScreen();
			const FVector2D Pos(FMath::Lerp(R.Left, R.Right, FX), FMath::Lerp(R.Top, R.Bottom, FY));
			FSlateApplication& App = FSlateApplication::Get();
			const uint32 User = FSlateApplication::CursorUserIndex, Pointer = FSlateApplication::CursorPointerIndex;
			const FWidgetPath Hit = App.LocateWindowUnderMouse(Pos, { Window.ToSharedRef() });
			const FString Under = Hit.IsValid() ? Hit.Widgets.Last().Widget->GetTypeAsString() : FString(TEXT("nothing"));
			const auto Down = [Pos, Button, User, Pointer]() { FSlateApplication::Get().ProcessMouseButtonDownEvent(nullptr, FPointerEvent(User, Pointer, Pos, Pos, TSet<FKey>({ Button }), Button, 0.f, FModifierKeysState())); };
			const auto Up = [Pos, Button, User, Pointer]() { FSlateApplication::Get().ProcessMouseButtonUpEvent(FPointerEvent(User, Pointer, Pos, Pos, TSet<FKey>(), Button, 0.f, FModifierKeysState())); };
			// As WRClick: take the click even when another window is in front (see Click).
			const bool bWasAllowed = App.GetHandleDeviceInputWhenApplicationNotActive();
			App.SetHandleDeviceInputWhenApplicationNotActive(true);
			// A game window that isn't in front hasn't got the mouse: a player's first click there only takes it back (the
			// game swallows the click that captures the mouse), so click once more, as they would.
			// "once": a menu with the cursor up takes the click as it is (a second click would undo a toggle: the map's waypoint).
			const bool bTakeBack = !HasCaptor() && !Args.Contains(TEXT("once"));
			if (bTakeBack)
			{
				Down();
				Up();
				UE_LOG(LogWildreach, Log, TEXT("MOUSECLICK %s at %.0f,%.0f takes the mouse back first (under %s, captor now %s)"), *Button.ToString(), Pos.X, Pos.Y, *Under, *CaptorName());
			}
			// The button comes up a tenth of a second after it goes down, as a finger's does: game input reads keys once
			// a frame, so a press and release in the same frame might never be seen as a press.
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Pos, Button, Under, Down, Up, bWasAllowed](float)
			{
				if (!FSlateApplication::IsInitialized()) return false;
				Down();
				UE_LOG(LogWildreach, Log, TEXT("MOUSECLICK %s at %.0f,%.0f (under %s, captor %s)"), *Button.ToString(), Pos.X, Pos.Y, *Under, *CaptorName());
				FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Up, bWasAllowed](float)
				{
					if (FSlateApplication::IsInitialized())
					{
						Up();
						FSlateApplication::Get().SetHandleDeviceInputWhenApplicationNotActive(bWasAllowed);
					}
					return false;
				}), 0.1f);
				return false;
			}), bTakeBack ? 0.15f : 0.f);
		}));

	// WRLookAt X Y Z: turn the camera so the crosshair sits on a world point, as a player aims the build ghost (or the
	// demolish highlight) at a spot before clicking.
	FAutoConsoleCommandWithWorldAndArgs LookAtCommand(TEXT("WRLookAt"),
		TEXT("Testing: aim the crosshair at a world point (WRLookAt X Y Z, cm)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			AWRPlayerController* PC = World ? Cast<AWRPlayerController>(World->GetFirstPlayerController()) : nullptr;
			const AWRCharacter* Survivor = PC ? Cast<AWRCharacter>(PC->GetPawn()) : nullptr;
			if (!Survivor || Args.Num() < 3) return;
			const FVector At(FCString::Atof(*Args[0]), FCString::Atof(*Args[1]), FCString::Atof(*Args[2]));
			PC->SetControlRotation(Survivor->AimRotationAt(At));
			UE_LOG(LogWildreach, Log, TEXT("LOOKAT %s"), *At.ToCompactString());
		}));

	// WRType <text>: type characters into whatever has keyboard focus (a text box after WRClick on it).
	FAutoConsoleCommandWithWorldAndArgs TypeCommand(TEXT("WRType"),
		TEXT("Testing: type text into the focused text box as the keyboard would"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld*)
		{
			const FString Text = FString::Join(Args, TEXT(" "));
			for (const TCHAR C : Text) FSlateApplication::Get().ProcessKeyCharEvent(FCharacterEvent(C, FModifierKeysState(), FSlateApplication::CursorUserIndex, false));
			UE_LOG(LogWildreach, Log, TEXT("TYPE \"%s\""), *Text);
		}));

	FAutoConsoleCommandWithWorld TextCommand(TEXT("WRUIText"),
		TEXT("Testing: log every piece of text on screen with its position"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld*)
		{
			// UIFRAME starts each look: a long burst can cross the log's own frame counter, so it can't tell them apart.
			static int32 Looks = 0;
			UE_LOG(LogWildreach, Log, TEXT("UIFRAME %d"), ++Looks);
			for (const FFound& F : VisibleText()) UE_LOG(LogWildreach, Log, TEXT("UITEXT %4.0f,%4.0f %s"), F.Centre.X, F.Centre.Y, *F.Text.Left(60));
		}));

	// WRUIState: what a player would notice. The open menu, the cursor, whether game input and the mouse are free, where
	// keyboard focus sits, the settings the menu test changes, and what build mode holds (a piece, "demolish", none).
	FAutoConsoleCommandWithWorld StateCommand(TEXT("WRUIState"),
		TEXT("Testing: log the open menu, cursor, input mode, keyboard focus and a few settings"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			const AWRPlayerController* PC = World ? Cast<AWRPlayerController>(World->GetFirstPlayerController()) : nullptr;
			UGameViewportClient* VC = GEngine ? GEngine->GameViewport : nullptr;
			FSlateApplication& App = FSlateApplication::Get();
			const TSharedPtr<SWidget> Focus = App.GetKeyboardFocusedWidget();
			const UGameUserSettings* S = GEngine ? GEngine->GetGameUserSettings() : nullptr;
			UE_LOG(LogWildreach, Log, TEXT("UISTATE menu=%s cursor=%d ignoreinput=%d capturemode=%d mousecaptor=%d focus=%s ignoremove=%d ignorelook=%d hints=%d vsync=%d placing=%s"),
				PC ? MenuName(PC->GetMenu()) : TEXT("?"), PC ? PC->bShowMouseCursor : -1, VC ? VC->IgnoreInput() : -1,
				VC ? static_cast<int32>(VC->GetMouseCaptureMode()) : -1, App.HasAnyMouseCaptor() ? 1 : 0,
				Focus.IsValid() ? *Focus->GetTypeAsString() : TEXT("none"), PC ? PC->IsMoveInputIgnored() : -1, PC ? PC->IsLookInputIgnored() : -1,
				FWRFlow::HintsEnabled() ? 1 : 0, S && S->IsVSyncEnabled() ? 1 : 0, PC && PC->IsPlacing() ? *PC->GetPlacingPiece().ToString() : TEXT("none"));
		}));
}
