#include "Wildreach.h"
#include "WRStore.h"
#include "WRNet.h"
#include "Engine/ReplicationDriver.h"
#include "Modules/ModuleManager.h"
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
	 *  were short, up to flow.firstDrawMostSeconds. The loading cover then stays until the drawn frames run smoothly
	 *  (WRPerf::Settled), so nobody sees the arrival's stumbles. */
	static void OnMapLoaded(UWorld* World)
	{
		if (GIsEditor || IsRunningDedicatedServer() || !World || !World->IsGameWorld() || !GEngine || !GEngine->GameViewport) return;
		GEngine->GameViewport->bDisableWorldRendering = true;
		const double Until = FPlatformTime::Seconds() + WRTune(TEXT("flow.firstDrawSeconds"), 2.f);
		const uint64 UntilFrame = GFrameCounter + uint64(FMath::Max(0.f, WRTune(TEXT("flow.firstDrawFrames"), 20.f)));
		const double Began = FPlatformTime::Seconds();
		WRPerf::NoteSettled(false);
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Until, UntilFrame, Began, W = TWeakObjectPtr<UWorld>(World), Quiet = 0, Drawn = 0.0, Last = Began, Packages = 0](float) mutable
		{
			const double Now = FPlatformTime::Seconds();
			const float Frame = float(Now - Last);
			Last = Now;
			if (!W.IsValid())   // left again before it was drawn: the next map has its own hold
			{
				WRPerf::NoteSettled(true);
				return false;
			}
			if (Drawn <= 0.0)
			{
				// (packages that never finish, a background install's, count as nothing loading once their number stands still)
				const int32 Loading = GetNumAsyncPackages();
				Quiet = Frame < 0.25f && Loading == Packages && WRPerf::ArtIn(W.Get()) ? Quiet + 1 : 0;
				Packages = Loading;
				const bool bQuiet = Quiet >= FMath::RoundToInt(WRTune(TEXT("flow.firstDrawQuiet"), 8.f));
				if (Now < Until || GFrameCounter < UntilFrame || (!bQuiet && Now - Began < WRTune(TEXT("flow.firstDrawMostSeconds"), 25.f))) return true;
				if (GEngine && GEngine->GameViewport) GEngine->GameViewport->bDisableWorldRendering = false;
				UE_LOG(LogWildreach, Log, TEXT("FLOW world drawn from frame %llu, %.1f s in%s"), GFrameCounter, Now - Began, bQuiet ? TEXT("") : TEXT(" (still loading: gave up waiting)"));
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
