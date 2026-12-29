#include "Wildreach.h"
#include "WRStore.h"
#include "WRNet.h"
#include "Engine/ReplicationDriver.h"
#include "Modules/ModuleManager.h"
#include "Misc/App.h"
#include "Misc/CoreDelegates.h"
#include "WRMainMenu.h"
#include "WRPerf.h"
#include "WRTuning.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY(LogWildreach);

namespace WRFirstDraw
{
	/** (11-29) The first frames after a map loads drew the world while its assets were still coming in, and the GPU
	 *  faulted there one load in two with a world loaded (a hosted or solo world, either map: Nanite's virtual shadow
	 *  culling, NodeAndClusterCull, reading an unmapped page). The loading cover is over the world then anyway: the world
	 *  isn't drawn for flow.firstDrawSeconds and flow.firstDrawFrames after a map is in.
	 *  (12-27) Twenty frames weren't always enough (the same fault two frames later, places still being built and their
	 *  meshes loaded): it also waits until the preload is in, nothing is loading and flow.firstDrawQuiet frames running
	 *  were short. (12-28) A flat 25 seconds of patience wasn't enough either: a slow load was then drawn with thousands
	 *  of files still coming, and faulted. It now gives up only when loading stands still (nothing has moved for
	 *  flow.firstDrawStallSeconds, after flow.firstDrawMostSeconds), or at flow.firstDrawHardSeconds; the loading cover
	 *  waits with it (WRPerf::Held), saying what is still coming. The loading cover then stays until the drawn frames run smoothly
	 *  (WRPerf::Settled), so nobody sees the arrival's stumbles. */
	static void OnMapLoaded(UWorld* World)
	{
		if (GIsEditor || IsRunningDedicatedServer() || !FApp::CanEverRender() || !World || !World->IsGameWorld() || !GEngine || !GEngine->GameViewport) return;
		GEngine->GameViewport->bDisableWorldRendering = true;
		const double Until = FPlatformTime::Seconds() + WRTune(TEXT("flow.firstDrawSeconds"), 2.f);
		const uint64 UntilFrame = GFrameCounter + uint64(FMath::Max(0.f, WRTune(TEXT("flow.firstDrawFrames"), 20.f)));
		const double Began = FPlatformTime::Seconds();
		WRPerf::NoteSettled(false);
		WRPerf::NoteHeld(true);
		static int32 GHold = 0;   // (this hold's number: an older map's, still ticking, must not end the newer one's)
		const int32 Mine = ++GHold;
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Mine, Until, UntilFrame, Began, W = TWeakObjectPtr<UWorld>(World), Quiet = 0, Drawn = 0.0, Last = Began, Moved = Began, Said = Began, Packages = 0](float) mutable
		{
			const double Now = FPlatformTime::Seconds();
			const float Frame = float(Now - Last);
			Last = Now;
			if (!W.IsValid())   // left again before it was drawn: the next map has its own hold
			{
				if (Mine == GHold) { WRPerf::NoteSettled(true); WRPerf::NoteHeld(false); }
				return false;
			}
			if (Drawn <= 0.0)
			{
				// (Nothing else is on screen: loading gets up to flow.firstDrawLoadMs of each frame. Left to the engine's few ms it
				// stood still while the lands were being built.)
				if (GetNumAsyncPackages() > 0) ProcessAsyncLoading(true, false, WRTune(TEXT("flow.firstDrawLoadMs"), 60.f) / 1000.f);
				// (packages that never finish, a background install's, count as nothing loading once their number stands still)
				const int32 Loading = GetNumAsyncPackages();
				Quiet = Frame < 0.25f && Loading == Packages && WRPerf::ArtIn(W.Get()) ? Quiet + 1 : 0;
				if (Loading != Packages) Moved = Now;
				if (Now - Said > 5.0)
				{
					Said = Now;
					UE_LOG(LogWildreach, Log, TEXT("FLOW not drawn yet, %.0f s in: %d files coming, art %s, a frame %.0f ms"), Now - Began, Loading, WRPerf::ArtIn(W.Get()) ? TEXT("in") : TEXT("coming"), Frame * 1000.f);
				}
				Packages = Loading;
				const bool bQuiet = Quiet >= FMath::RoundToInt(WRTune(TEXT("flow.firstDrawQuiet"), 8.f));
				const bool bStalled = Now - Began > WRTune(TEXT("flow.firstDrawMostSeconds"), 25.f) && Now - Moved > WRTune(TEXT("flow.firstDrawStallSeconds"), 10.f);
				const bool bGiveUp = bStalled || Now - Began > WRTune(TEXT("flow.firstDrawHardSeconds"), 180.f);
				if (Now < Until || GFrameCounter < UntilFrame || (!bQuiet && !bGiveUp)) return true;
				if (GEngine && GEngine->GameViewport) GEngine->GameViewport->bDisableWorldRendering = false;
				WRPerf::NoteHeld(false);
				UE_LOG(LogWildreach, Log, TEXT("FLOW world drawn from frame %llu, %.1f s in%s"), GFrameCounter, Now - Began, bQuiet ? TEXT("") : *FString::Printf(TEXT(" (gave up waiting: %d files still coming, nothing moved for %.0f s)"), Loading, Now - Moved));
				Drawn = Now;
				Quiet = 0;
				return true;
			}
			Quiet = Frame < WRTune(TEXT("flow.settledFrame"), 0.08f) ? Quiet + 1 : 0;
			if (Quiet < 10 && Now - Drawn < WRTune(TEXT("flow.settleMostSeconds"), 8.f)) return true;
			WRPerf::NoteSettled(true);
			UE_LOG(LogWildreach, Log, TEXT("FLOW frames smooth %.1f s after the first drawn"), Now - Drawn);
			return false;
		}), 0.f);
		UE_LOG(LogWildreach, Log, TEXT("FLOW world held from drawing for its first moments (%s)"), *GetNameSafe(World));
	}
}

/** The game module: on shutdown, the world store commits what's pending and takes its shutdown backup (WRStore). */
class FWildreachModule : public FDefaultGameModuleImpl
{
public:
	/** A server's game net driver gets the Wildreach Replication Graph when net.graph.mode asks (WRNet; 100 players). */
	virtual void StartupModule() override
	{
		WRNet::InstallGraphFactory();
		// Slate widgets held in statics go while the engine is still up, not in the C runtime's exit (SWRMainMenu::ReleaseAtExit).
		FCoreDelegates::OnEnginePreExit.AddStatic(&SWRMainMenu::ReleaseAtExit);
		FCoreUObjectDelegates::PostLoadMapWithWorld.AddStatic(&WRFirstDraw::OnMapLoaded);
	}

	virtual void ShutdownModule() override
	{
		UReplicationDriver::CreateReplicationDriverDelegate().Unbind();
		WRStore::Close();
	}
};

IMPLEMENT_PRIMARY_GAME_MODULE(FWildreachModule, Wildreach, "Wildreach");
