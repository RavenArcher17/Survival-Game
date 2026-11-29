#include "Wildreach.h"
#include "WRStore.h"
#include "WRNet.h"
#include "Engine/ReplicationDriver.h"
#include "Modules/ModuleManager.h"
#include "Misc/CoreDelegates.h"
#include "WRMainMenu.h"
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
	 *  isn't drawn for flow.firstDrawSeconds and flow.firstDrawFrames after a map is in. */
	static void OnMapLoaded(UWorld* World)
	{
		if (GIsEditor || IsRunningDedicatedServer() || !World || !World->IsGameWorld() || !GEngine || !GEngine->GameViewport) return;
		GEngine->GameViewport->bDisableWorldRendering = true;
		const double Until = FPlatformTime::Seconds() + WRTune(TEXT("flow.firstDrawSeconds"), 2.f);
		const uint64 UntilFrame = GFrameCounter + uint64(FMath::Max(0.f, WRTune(TEXT("flow.firstDrawFrames"), 20.f)));
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Until, UntilFrame](float)
		{
			if (FPlatformTime::Seconds() < Until || GFrameCounter < UntilFrame) return true;
			if (GEngine && GEngine->GameViewport) GEngine->GameViewport->bDisableWorldRendering = false;
			UE_LOG(LogWildreach, Log, TEXT("FLOW world drawn from frame %llu"), GFrameCounter);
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
