#include "WRSky.h"
#include "WRDesertHazards.h"
#include "WRDesertTypes.h"
#include "WRUnderwater.h"
#include "WRSurvival.h"
#include "WRInventory.h"
#include "Wildreach.h"
#include "WRGameState.h"
#include "WRSea.h"
#include "WRSwampTypes.h"
#include "WRForestTypes.h"
#include "WRGraveTypes.h"
#include "WRCrystalTypes.h"
#include "WRFungalTypes.h"
#include "WRSkyIsleTypes.h"
#include "WRFx.h"
#include "WRSound.h"
#include "WRTuning.h"
#include "WRLand.h"
#include "WRFarm.h"
#include "Dom/JsonObject.h"
#include "ProceduralMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/UObjectIterator.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/PostProcessVolume.h"
#include "EngineUtils.h"
#include "WRLandCaves.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"

// The Swamp's air (cooks/biome-swamp.md 2.1 read rules; build-biome-swamp.md 1.1 Blighttown lesson: the fog is a sky
// parameter, never volumes): flat, grey-green, low light, and knee fog held at 0-2.5 m over the water on calm days (the
// height fog's second layer), raised only by the Fog and Miasma weathers. Blended by how much of a 60 m ring round the
// camera is swamp. Numbers: tuning swampWorld.sky.
namespace WRSwampSky
{
	float Air = -1.f;
	float Raise = 0.f;
	float Miasma = 0.f;
	/** The round island: the knee fog holds the second fog layer (the weather's when it blows). */
	bool bKnee = false;

	/** 0..1: the share of the camera's spot and a ring round it inside the swamp. */
	float Share(const FVector& View, float Ring)
	{
		if (!WRSwamp::IsLive()) return 0.f;
		int32 In = WRSwamp::Contains(View) ? 2 : 0;
		for (int32 i = 0; i < 8; ++i)
		{
			const float A = i * PI * 0.25f;
			if (WRSwamp::Contains(View + FVector(FMath::Cos(A) * Ring, FMath::Sin(A) * Ring, 0.f))) ++In;
		}
		return In / 10.f;
	}
}

// ---------------------------------------------------------------- rules

FVector FWRSkyRules::SunDirection(float Hour, float Dawn, float Dusk, float NoonElevation, float MidnightDepth)
{
	// Azimuth 0 = east (+X), a quarter turn = south (+Y): the day is the first half turn, the night the second.
	const float DayLength = FMath::Clamp(Dusk - Dawn, 1.f, 23.f);
	float Azimuth, Elevation;
	if (Hour >= Dawn && Hour < Dusk)
	{
		const float T = (Hour - Dawn) / DayLength;
		Azimuth = T * PI;
		Elevation = FMath::Sin(T * PI) * NoonElevation;
	}
	else
	{
		const float T = FMath::Fmod(Hour - Dusk + 24.f, 24.f) / (24.f - DayLength);
		Azimuth = PI + T * PI;
		Elevation = -FMath::Sin(T * PI) * MidnightDepth;
	}
	const float E = FMath::DegreesToRadians(Elevation);
	return FVector(FMath::Cos(E) * FMath::Cos(Azimuth), FMath::Cos(E) * FMath::Sin(Azimuth), FMath::Sin(E));
}

float FWRSkyRules::BiomeBlend(float X, float Centre, float Width)
{
	const float Half = FMath::Max(1.f, Width * 0.5f);
	return FMath::SmoothStep(Centre - Half, Centre + Half, X);
}

float FWRSkyRules::LowSun(float SunElevation, float FadeAbove)
{
	return FMath::SmoothStep(-2.f, 1.f, SunElevation) * (1.f - FMath::SmoothStep(3.f, FMath::Max(4.f, FadeAbove), SunElevation));
}

namespace WRSkyDetail
{
	/** A colour from tuning as "r,g,b" in sRGB 0-255 (how a designer picks it), or the fallback. */
	static FLinearColor SRGB(const TCHAR* Path, const FColor& Fallback)
	{
		TArray<FString> Parts;
		FWRTuning::Get().Str(Path, FString()).ParseIntoArray(Parts, TEXT(","));
		if (Parts.Num() < 3)
		{
			return FLinearColor(Fallback);
		}
		return FLinearColor(FColor(FCString::Atoi(*Parts[0]), FCString::Atoi(*Parts[1]), FCString::Atoi(*Parts[2])));
	}

	/** Three plain numbers from tuning as "a,b,c" (multipliers, linear colours). */
	static FVector Vec(const TCHAR* Path, const FVector& Fallback)
	{
		TArray<FString> Parts;
		FWRTuning::Get().Str(Path, FString()).ParseIntoArray(Parts, TEXT(","));
		return Parts.Num() < 3 ? Fallback : FVector(FCString::Atof(*Parts[0]), FCString::Atof(*Parts[1]), FCString::Atof(*Parts[2]));
	}

	/** wr.Cam X Y Z Yaw Pitch: look from a fixed point (screenshots of places the survivor can't stand); wr.Cam off. */
	static void Cam(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		if (!PC)
		{
			return;
		}
		static TWeakObjectPtr<ACameraActor> Camera;
		// wr.Cam rel DX DY DZ Yaw Pitch: from that far off the survivor (a probe that doesn't know the ground's height).
		TArray<FString> A = Args;
		FVector Base = FVector::ZeroVector;
		if (A.Num() >= 6 && A[0] == TEXT("rel") && PC->GetPawn()) { Base = PC->GetPawn()->GetActorLocation(); A.RemoveAt(0); }
		if (A.Num() < 5)
		{
			if (PC->GetPawn())
			{
				PC->SetViewTarget(PC->GetPawn());
			}
			return;
		}
		if (!Camera.IsValid() || Camera->GetWorld() != World)
		{
			Camera = World->SpawnActor<ACameraActor>();
		}
		Camera->SetActorLocationAndRotation(Base + FVector(FCString::Atof(*A[0]), FCString::Atof(*A[1]), FCString::Atof(*A[2])),
			FRotator(FCString::Atof(*A[4]), FCString::Atof(*A[3]), 0.f));
		PC->SetViewTarget(Camera.Get());
		const FVector At = Camera->GetActorLocation();
		const FWRLandDef* Land = WRLand::At(At);
		UE_LOG(LogWildreach, Log, TEXT("CAM at %s: biome %s, land %s, zone %c"), *At.ToCompactString(), *WRBiome::At(World, At).ToString(),
			Land ? *Land->Id.ToString() : TEXT("-"), Land && Land->GridLetter(Land->ToMap(At)) ? Land->GridLetter(Land->ToMap(At)) : TEXT('-'));
	}

	static void FrameStats(const TArray<FString>& Args, UWorld* World)
	{
		const UWRSkySubsystem* Sub = World ? World->GetSubsystem<UWRSkySubsystem>() : nullptr;
		if (AWRSky* Sky = Sub ? Sub->GetSky() : nullptr)
		{
			Sky->StartFrameStats(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 4.f);
		}
	}

	/** wr.Pick FracX FracY [Metres]: what lies along the view's ray through that point of the screen (0..1 across, 0..1
	 *  down), out to Metres (120 by default; a far shape needs more). */
	static TArray<FString> PickLines(const TArray<FString>& Args, UWorld* World)
	{
		TArray<FString> Lines;
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		if (!PC || Args.Num() < 2) return Lines;
		int32 W = 0, H = 0;
		PC->GetViewportSize(W, H);
		const FVector2D Px(FCString::Atof(*Args[0]) * W, FCString::Atof(*Args[1]) * H);
		FVector O, Dir;
		if (!UGameplayStatics::DeprojectScreenToWorld(PC, Px, O, Dir)) return Lines;
		const float Reach = Args.Num() > 2 ? FMath::Max(1.f, FCString::Atof(*Args[2])) * 100.f : 12000.f;
		const FVector E = O + Dir * Reach;
		FHitResult Hit;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(WRPick), true);
		if (PC->GetPawn()) Q.AddIgnoredActor(PC->GetPawn());
		if (World->LineTraceSingleByChannel(Hit, O, E, ECC_Visibility, Q))
		{
			Lines.Add(FString::Printf(TEXT("trace hit %s / %s at %.0f cm (%s)"), *GetNameSafe(Hit.GetActor()), *GetNameSafe(Hit.GetComponent()), Hit.Distance, *Hit.ImpactPoint.ToCompactString()));
		}
		struct FFound { float D; FString What; };
		TArray<FFound> Found;
		const auto MatName = [](UPrimitiveComponent* P) { UMaterialInterface* M = P->GetMaterial(0); return M ? M->GetName() : FString(TEXT("-")); };
		for (TObjectIterator<UPrimitiveComponent> It; It; ++It)
		{
			UPrimitiveComponent* P = *It;
			if (!P || P->GetWorld() != World || !P->IsRegistered() || !P->IsVisible() || P->bHiddenInGame) continue;
			FVector HitAt, HitN;
			float T = 0.f;
			if (!FMath::LineExtentBoxIntersection(P->Bounds.GetBox(), O, E, FVector::ZeroVector, HitAt, HitN, T)) continue;
			// (the pooled effects' and the debug lines' boxes hold everything: never what was asked)
			if (P->GetClass()->GetName().Contains(TEXT("FxSprite")) || P->GetClass()->GetName().Contains(TEXT("LineBatch")) || P->GetClass()->GetName().Contains(TEXT("GameplayDebugger"))) continue;
			if (UProceduralMeshComponent* PM = Cast<UProceduralMeshComponent>(P))
			{
				const FTransform Tr = PM->GetComponentTransform();
				for (int32 Sec = 0; Sec < PM->GetNumSections(); ++Sec)
				{
					const FProcMeshSection* S = PM->GetProcMeshSection(Sec);
					if (!S || !S->bSectionVisible) continue;
					float Best = 1.0e9f;
					FVector BestN = FVector::ZeroVector;
					for (int32 t = 0; t + 2 < S->ProcIndexBuffer.Num(); t += 3)
					{
						const FVector A = Tr.TransformPosition(S->ProcVertexBuffer[S->ProcIndexBuffer[t]].Position);
						const FVector B = Tr.TransformPosition(S->ProcVertexBuffer[S->ProcIndexBuffer[t + 1]].Position);
						const FVector C = Tr.TransformPosition(S->ProcVertexBuffer[S->ProcIndexBuffer[t + 2]].Position);
						FVector X, Nn;
						if (FMath::SegmentTriangleIntersection(O, E, A, B, C, X, Nn))
						{
							const float D = FVector::Dist(O, X);
							if (D < Best) { Best = D; BestN = S->ProcVertexBuffer[S->ProcIndexBuffer[t]].Normal; }
						}
					}
					if (Best < 1.0e9f) Found.Add({ Best, FString::Printf(TEXT("procmesh %s / %s section %d mat %s (n %s)"), *GetNameSafe(P->GetOwner()), *P->GetName(), Sec, *GetNameSafe(PM->GetMaterial(Sec)), *BestN.ToCompactString()) });
				}
				continue;
			}
			if (UInstancedStaticMeshComponent* IS = Cast<UInstancedStaticMeshComponent>(P))
			{
				if (!IS->GetStaticMesh()) continue;
				const FBox MB = IS->GetStaticMesh()->GetBoundingBox();
				for (int32 i = 0; i < IS->GetInstanceCount(); ++i)
				{
					FTransform IT;
					if (!IS->GetInstanceTransform(i, IT, true)) continue;
					FVector Hi, Hn;
					float Ti = 0.f;
					if (FMath::LineExtentBoxIntersection(MB.TransformBy(IT), O, E, FVector::ZeroVector, Hi, Hn, Ti))
					{
						Found.Add({ float(FVector::Dist(O, Hi)), FString::Printf(TEXT("instance %d of %s / %s mesh %s mat %s"), i, *GetNameSafe(P->GetOwner()), *P->GetName(), *GetNameSafe(IS->GetStaticMesh()), *MatName(P)) });
					}
				}
				continue;
			}
			Found.Add({ float(FVector::Dist(O, HitAt)), FString::Printf(TEXT("%s %s / %s mat %s (bounds)"), *P->GetClass()->GetName(), *GetNameSafe(P->GetOwner()), *P->GetName(), *MatName(P)) });
		}
		Found.Sort([](const FFound& A, const FFound& B) { return A.D < B.D; });
		for (TActorIterator<AWRLandCaves> Lc(World); Lc; ++Lc) Lines.Append(Lc->RayLines(O, (E - O).GetSafeNormal()));
		for (int32 i = 0; i < FMath::Min(14, Found.Num()); ++i) Lines.Add(FString::Printf(TEXT("%.0f cm %s"), Found[i].D, *Found[i].What));
		return Lines;
	}
	static void Pick(const TArray<FString>& Args, UWorld* World)
	{
		for (const FString& L : PickLines(Args, World)) UE_LOG(LogWildreach, Log, TEXT("PICK %s %s: %s"), *Args[0], *Args[1], *L);
	}

	/** wr.HideClass Name [0|1]: hides (or shows again) every drawn thing whose class name holds Name (look checks). */
	static void HideClass(const TArray<FString>& Args, UWorld* World)
	{
		if (!World || Args.Num() < 1) return;
		const bool bShow = Args.Num() > 1 && Args[1] == TEXT("1");
		int32 N = 0;
		for (TObjectIterator<UPrimitiveComponent> It; It; ++It)
		{
			if (*It && It->GetWorld() == World && It->GetClass()->GetName().Contains(Args[0])) { It->SetVisibility(bShow, true); ++N; }
		}
		UE_LOG(LogWildreach, Log, TEXT("HIDECLASS %s: %d %s"), *Args[0], N, bShow ? TEXT("shown") : TEXT("hidden"));
	}
	static FAutoConsoleCommandWithWorldAndArgs HideClassCommand(TEXT("wr.HideClass"),
		TEXT("wr.HideClass Name [0|1]: hides (or shows) every drawn thing whose class name holds Name (look checks)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&HideClass));

	/** Frame-cost checks: an actor class's ticks off (and its components') and back, to see what they cost (wr.FrameStats). */
	static void TickClass(const TArray<FString>& Args, UWorld* World)
	{
		if (!World || Args.Num() < 1) return;
		const bool bOn = Args.Num() > 1 && Args[1] == TEXT("1");
		int32 Actors = 0, Comps = 0;
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			if (!It->GetClass()->GetName().Contains(Args[0])) continue;
			It->SetActorTickEnabled(bOn);
			++Actors;
			TInlineComponentArray<UActorComponent*> Parts(*It);
			for (UActorComponent* C : Parts)
			{
				if (C && C->PrimaryComponentTick.bCanEverTick) { C->SetComponentTickEnabled(bOn); ++Comps; }
			}
		}
		UE_LOG(LogWildreach, Log, TEXT("TICKCLASS %s: %d actors, %d components %s"), *Args[0], Actors, Comps, bOn ? TEXT("ticking") : TEXT("stopped"));
	}
	static FAutoConsoleCommandWithWorldAndArgs TickClassCommand(TEXT("wr.TickClass"),
		TEXT("wr.TickClass Name [0|1]: stops (or starts) the ticks of every actor whose class name holds Name, and its components' (frame-cost checks)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&TickClass));
	static FAutoConsoleCommandWithWorldAndArgs PickCommand(TEXT("wr.Pick"),
		TEXT("wr.Pick FracX FracY: logs what lies along the view's ray through that point of the screen (look checks)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Pick));
	static FAutoConsoleCommandWithWorldAndArgs CamCommand(TEXT("wr.Cam"),
		TEXT("Screenshot camera: wr.Cam X Y Z Yaw Pitch looks from that point (wr.Cam rel DX DY DZ Yaw Pitch: from that far off the survivor); wr.Cam off goes back to the survivor."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Cam));
	static FAutoConsoleCommandWithWorldAndArgs FrameStatsCommand(TEXT("wr.FrameStats"),
		TEXT("wr.FrameStats [seconds]: average frame / game / draw / GPU ms over that long (stat unit must be on), logged as FRAMESTATS."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FrameStats));

	/** Look checks: scale the valley mist (0 = off) to compare a view with and without it. */
	static float MistScale = 1.f;
	static FAutoConsoleVariableRef MistScaleVar(TEXT("wr.MistScale"), MistScale, TEXT("Valley mist density multiplier (look checks; 1 = as tuned, 0 = off)."));
}

TArray<FString> AWRSky::LookedAt(UWorld* World, float FracX, float FracY, float Metres)
{
	return WRSkyDetail::PickLines({ FString::SanitizeFloat(FracX), FString::SanitizeFloat(FracY), FString::SanitizeFloat(Metres) }, World);
}

// ---------------------------------------------------------------- sky driver

AWRSky::AWRSky()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	// The moon: a second atmosphere light, so the sky draws its disc and it lights the night sky, clouds and fog.
	Moon = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Moon"));
	RootComponent = Moon;
	Moon->SetMobility(EComponentMobility::Movable);
	Moon->bAtmosphereSunLight = true;
	Moon->AtmosphereSunLightIndex = 1;
	Moon->LightSourceAngle = 0.6f;
	Moon->Intensity = 0.f;
	Moon->LightColor = FColor(158, 184, 255);
	Moon->SetVisibility(false);
	// Exposure: auto-exposure would brighten a moonlit night back to day; at night it may only go so far. The same
	// unbound volume carries the grade (white balance, saturation, contrast, tint) that follows the biome.
	Exposure = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Exposure"));
	Exposure->SetupAttachment(RootComponent);
	Exposure->bUnbound = true;
	Exposure->Priority = 10.f;
	FPostProcessSettings& S = Exposure->Settings;
	S.bOverride_AutoExposureMinBrightness = true;
	S.bOverride_WhiteTemp = true;
	S.bOverride_ColorSaturation = true;
	S.bOverride_ColorContrast = true;
	S.bOverride_ColorGain = true;
	S.bOverride_ColorOffsetShadows = true;
	S.bOverride_VignetteIntensity = true;
	S.bOverride_AutoExposureBias = true;
}

void AWRSky::BeginPlay()
{
	Super::BeginPlay();
	FindMapLights();
	// The round island's map (a map that has its own lands, Data/lands "map"): its own air, none of the Old Island's.
	for (const FWRLandDef& L : WRLand::All()) bRoundIsland |= !L.Map.IsEmpty() && L.Map == WRLand::CurrentMap();
	BuildMist();
	BuildSkylightDust();
	BuildStars();
	Apply(true);
}

void AWRSky::BuildStars()
{
	if (!bRoundIsland || GetNetMode() == NM_DedicatedServer) return;
	UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_NightSky.M_NightSky"));
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (!Mat || !Sphere) return;
	Stars = NewObject<UStaticMeshComponent>(this, TEXT("Stars"));
	Stars->SetupAttachment(RootComponent);
	Stars->SetUsingAbsoluteLocation(true);
	Stars->SetUsingAbsoluteRotation(true);
	Stars->SetUsingAbsoluteScale(true);
	Stars->SetStaticMesh(Sphere);
	StarsMID = UMaterialInstanceDynamic::Create(Mat, this);
	Stars->SetMaterial(0, StarsMID);
	Stars->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Stars->SetCastShadow(false);
	Stars->SetCanEverAffectNavigation(false);
	Stars->bVisibleInReflectionCaptures = false;
	Stars->bVisibleInRealTimeSkyCaptures = false;
	Stars->bAffectDistanceFieldLighting = false;
	Stars->SetReceivesDecals(false);
	// The engine sphere is 100 cm across: 60 km, past the clouds, so they draw over the stars.
	Stars->SetWorldScale3D(FVector(FWRTuning::Get().Num(TEXT("sky.starDomeKm"), 60.f) * 1000.f));
	Stars->SetVisibility(false);
	Stars->RegisterComponent();
}

void AWRSky::TickStars()
{
	if (!Stars || !StarsMID) return;
	const FWRTuning& T = FWRTuning::Get();
	// Out as the sun sinks past 2 degrees under the horizon, full by 12; the weather's cloud and fog take them.
	const float Night = (1.f - FMath::SmoothStep(-12.f, -2.f, SunElevation)) * (1.f - FMath::Clamp(WeatherAmount, 0.f, 1.f) * 0.9f);
	Stars->SetVisibility(Night > 0.001f);
	if (Night <= 0.001f) return;
	FVector View;
	if (GetViewLocation(View)) Stars->SetWorldLocation(View);
	StarsMID->SetScalarParameterValue(TEXT("Night"), Night);
	StarsMID->SetScalarParameterValue(TEXT("StarLevel"), T.Num(TEXT("sky.starLevel"), 2.f));
	// The sky turns about the pole (north, sky.starPole degrees up) once a day.
	if (const AWRGameState* State = AWRGameState::Get(this))
	{
		const float Pole = FMath::DegreesToRadians(T.Num(TEXT("sky.starPole"), 50.f));
		const FVector Axis(0.f, -FMath::Cos(Pole), FMath::Sin(Pole));   // north is -Y on the island's map
		Stars->SetWorldRotation(FQuat(Axis, State->GetHour() / 24.f * 2.f * PI));
	}
}

void AWRSky::BuildSkylightDust()
{
	if (!bRoundIsland) return;
	const FWRTuning& T = FWRTuning::Get();
	for (const FWRLandDef& D : WRLand::All())
	{
		if (!D.bHeightfield || !WRLand::IsLive(D)) continue;
		for (const FWRLandCave& C : D.Caves) for (const FWRLandCaveShape& S : C.Shapes)
		{
			if (S.Kind != 2 || S.Talus.Y <= 0.f) continue;
			// A sphere of dust over the debris cone filling the chamber, thinning toward its rim, cut off a metre up the hole
			// (the height term is a mask: thick under its offset, gone a metre over it), so none hangs in the open air.
			const float Rm = float(S.R.X) + T.Num(TEXT("sky.skylightDustReach"), 7.f);
			const float Zc = float(S.Talus.X) + T.Num(TEXT("sky.skylightDustUp"), 3.f);
			const float Top = float(S.Z0) + 1.5f + 1.f;   // the roof (the shaft starts 1.5 m under it) and a metre up the hole
			ULocalFogVolumeComponent* V = NewObject<ULocalFogVolumeComponent>(this);
			V->SetupAttachment(RootComponent);
			V->SetUsingAbsoluteLocation(true);
			V->SetUsingAbsoluteRotation(true);
			V->SetUsingAbsoluteScale(true);
			V->SetWorldLocationAndRotation(D.ToWorld(FVector2D(S.C), Zc), FRotator::ZeroRotator);
			V->SetWorldScale3D(FVector(Rm * 100.f / ULocalFogVolumeComponent::GetBaseVolumeSize()));
			V->RadialFogExtinction = T.Num(TEXT("sky.skylightDust"), 0.03f);
			V->HeightFogExtinction = 20.f;
			V->HeightFogFalloff = 300.f * Rm;            // x0.01 in the sphere's own units (radius 1): fades over ~1 m
			V->HeightFogOffset = (Top - Zc) / Rm;
			V->FogAlbedo = WRSkyDetail::SRGB(TEXT("sky.skylightDustColor"), FColor(226, 216, 198));
			V->SetVisibility(false);
			V->RegisterComponent();
			SkylightDust.Add(V);
		}
	}
	if (SkylightDust.Num() > 0)
	{
		// (Local fog starts 10 m from the eye by default: in a chamber that size the beam faded away as you walked up to it.)
		if (IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("r.LocalFogVolume.GlobalStartDistance")))
		{
			Cv->Set(T.Num(TEXT("sky.skylightDustStart"), 50.f), ECVF_SetByCode);
		}
	}
	UE_LOG(LogWildreach, Log, TEXT("SKY skylight dust: %d volumes"), SkylightDust.Num());
}

void AWRSky::BuildMist()
{
	if (bRoundIsland) return;   // the valleys in valley_fog.json are the Old Island's
	const TSharedPtr<FJsonObject> File = FWRTuning::LoadDataFile(TEXT("valley_fog.json"));
	const TArray<TSharedPtr<FJsonValue>>* Valleys = nullptr;
	if (!File.IsValid() || !File->TryGetArrayField(TEXT("valleys"), Valleys))
	{
		return;
	}
	const FWRTuning& T = FWRTuning::Get();
	const float Lift = T.Num(TEXT("sky.mistLift"), 300.f);
	const float Scale = T.Num(TEXT("sky.mistRadiusScale"), 1.f);
	for (const TSharedPtr<FJsonValue>& V : *Valleys)
	{
		const TSharedPtr<FJsonObject> O = V->AsObject();
		const FVector Floor(O->GetNumberField(TEXT("x")), O->GetNumberField(TEXT("y")), O->GetNumberField(TEXT("z")));
		ULocalFogVolumeComponent* Volume = NewObject<ULocalFogVolumeComponent>(this);
		Volume->SetupAttachment(RootComponent);
		Volume->SetUsingAbsoluteLocation(true);
		Volume->SetUsingAbsoluteRotation(true);
		Volume->SetUsingAbsoluteScale(true);
		// A sphere centred on the hollow's floor whose fog lies low in it (the height fog fades within a few metres of
		// its middle) and fades softly toward its rim; a touch warm on the ash side, cold over the snow.
		Volume->SetWorldLocationAndRotation(Floor + FVector(0.f, 0.f, Lift), FRotator::ZeroRotator);
		Volume->SetWorldScale3D(FVector(O->GetNumberField(TEXT("radius")) * Scale / ULocalFogVolumeComponent::GetBaseVolumeSize()));
		Volume->HeightFogFalloff = T.Num(TEXT("sky.mistFalloff"), 1000.f);
		Volume->HeightFogOffset = T.Num(TEXT("sky.mistHeightOffset"), 0.f);
		Volume->RadialFogExtinction = 0.f;
		Volume->HeightFogExtinction = 0.f;
		Volume->FogAlbedo = Floor.X < 0.f ? WRSkyDetail::SRGB(TEXT("sky.volcanicMistColor"), FColor(232, 220, 206)) : WRSkyDetail::SRGB(TEXT("sky.tundraMistColor"), FColor(214, 226, 240));
		Volume->RegisterComponent();
		Mist.Add(Volume);
	}
	UE_LOG(LogWildreach, Log, TEXT("SKY valley mist: %d volumes"), Mist.Num());
}

void AWRSky::FindMapLights()
{
	for (TActorIterator<ADirectionalLight> It(GetWorld()); It && !Sun.IsValid(); ++It)
	{
		if (UDirectionalLightComponent* C = Cast<UDirectionalLightComponent>(It->GetLightComponent()))
		{
			C->SetMobility(EComponentMobility::Movable);
			Sun = C;
			SunLux = C->Intensity;
			SunScatterBase = C->VolumetricScatteringIntensity;
			SunColorBase = FLinearColor(C->LightColor);
		}
	}
	// The map's own exposure compensation (this driver's grade overrides it, so its day/night/golden biases add to it).
	for (TActorIterator<APostProcessVolume> It(GetWorld()); It; ++It)
	{
		if (It->bUnbound && It->Settings.bOverride_AutoExposureBias)
		{
			ExposureBiasBase = It->Settings.AutoExposureBias;
			break;
		}
	}
	for (TActorIterator<ASkyLight> It(GetWorld()); It && !SkyLight.IsValid(); ++It)
	{
		SkyLight = It->GetLightComponent();
		SkyIntensity = SkyLight.IsValid() ? SkyLight->Intensity : 1.f;
	}
	// Light from below the horizon: the land and the sea throw some of the day back up (12-06: with the engine's black
	// lower half, every face turned down high over the land, the sky islands' roots and the plank bridges' undersides,
	// drew black; near the ground Lumen's own bounce wins anyway). sky.lowerHemisphere "r,g,b" sRGB, "" to leave it.
	if (USkyLightComponent* SkyL = SkyLight.Get())
	{
		const FString Lh = FWRTuning::Get().Str(TEXT("sky.lowerHemisphere"), TEXT("96,94,88"));
		TArray<FString> C;
		Lh.ParseIntoArray(C, TEXT(","));
		if (C.Num() >= 3) SkyL->SetLowerHemisphereColor(FLinearColor(FColor(uint8(FCString::Atoi(*C[0])), uint8(FCString::Atoi(*C[1])), uint8(FCString::Atoi(*C[2])))));
	}
	for (TActorIterator<ASkyAtmosphere> It(GetWorld()); It && !Atmosphere.IsValid(); ++It)
	{
		Atmosphere = It->GetComponent();
		if (Atmosphere.IsValid()) SkyFactorBase = Atmosphere->SkyLuminanceFactor;
	}
	for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It && !Fog.IsValid(); ++It)
	{
		Fog = It->GetComponent();
		if (UExponentialHeightFogComponent* F = Fog.Get())
		{
			FogAmbientBase = F->SkyAtmosphereAmbientContributionColorScale;
			FogColor = F->FogInscatteringLuminance;
			FogDensity = F->FogDensity;
			FogFalloff = F->FogHeightFalloff;
			if (WRTune(TEXT("sky.volumetricFog"), 0.f) > 0.f)
			{
				F->SetVolumetricFog(true);
			}
		}
	}
	UE_LOG(LogWildreach, Log, TEXT("SKY sun %s (%.1f lux), sky light %s, fog %s (density %.3f falloff %.2f)"), Sun.IsValid() ? TEXT("found") : TEXT("MISSING"), SunLux,
		SkyLight.IsValid() ? TEXT("found") : TEXT("missing"), Fog.IsValid() ? TEXT("found") : TEXT("missing"), FogDensity, FogFalloff);
}

void AWRSky::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Apply(false);
	if (const AWRGameState* State = AWRGameState::Get(this))
	{
		// The Long Noon holds the Desert's light at noon (WRDesertHazards); everywhere else the clock's own.
		float Daylight = State->GetDaylight();
		WRDesertHz::SkyHour(this, State->GetHour(), Daylight);
		ApplyAtmosphere(DeltaSeconds, Daylight);
		UpdateExposure(DeltaSeconds, Daylight);
	}
	TickStars();
	TickFrameStats(DeltaSeconds);
}

void AWRSky::UpdateExposure(float DeltaSeconds, float Daylight)
{
	// With no floor by day, auto-exposure brightened dark ground (Vulkarn's basalt arena) until everything lighter on it
	// blew out to white. By day it may now only brighten to about an ordinary scene's level; under cover (a cave, a roof,
	// a canopy) it may go further, so interiors still read; at night the floor that keeps a moonlit night dark.
	const FWRTuning& T = FWRTuning::Get();
	ShelterClock -= DeltaSeconds;
	if (ShelterClock <= 0.f)
	{
		ShelterClock = 0.25f;
		FVector View;
		bSheltered = false;
		if (GetViewLocation(View))
		{
			FCollisionQueryParams Query(SCENE_QUERY_STAT(WRSkyShelter), false);
			if (const APlayerController* PC = GetWorld()->GetFirstPlayerController())
			{
				Query.AddIgnoredActor(PC->GetPawn());
			}
			FHitResult Hit;
			const float Far = T.Num(TEXT("sky.shelterHeight"), 2500.f);
			bSheltered = GetWorld()->LineTraceSingleByChannel(Hit, View, View + FVector(0.f, 0.f, Far), ECC_Visibility, Query);
			// Something straight above isn't a roof yet: under an eave, a branch or a floating island's edge the open day is
			// still all round (12-28: a street seen from under a jettied house blew out to white). Six more looks, up and out.
			if (bSheltered)
			{
				int32 Closed = 0;
				for (int32 i = 0; i < 6; ++i) Closed += GetWorld()->LineTraceSingleByChannel(Hit, View, View + FRotator(38.f, 60.f * i, 0.f).Vector() * Far, ECC_Visibility, Query) ? 1 : 0;
				bSheltered = Closed >= int32(T.Num(TEXT("sky.shelterSides"), 5.f));
			}
		}
	}
	// Overcast over the Elder Canopy: the eye may not open up as far as under a sunlit canopy, so the deep wood reads
	// near-dark by day and the foxfire shows (cooks/biome-forest.md 2.9).
	// The ground's own brightness: the Volcanic's black rock is not opened up to grey by day, nor is moonlit snow made
	// daylight by night (the biome under the camera).
	{
		FVector Here;
		const FName B = GetViewLocation(Here) ? WRBiome::At(this, Here) : NAME_None;
		static const FName Volcanic(TEXT("volcanic")), Tundra(TEXT("tundra"));
		if (B != GroundBiome)
		{
			GroundBiome = B;
			UE_LOG(LogWildreach, Log, TEXT("SKY ground biome %s at %s"), *B.ToString(), *Here.ToString());
		}
		// High over the ground (a flying mount, an overview) the land is seen whole, sky and all: the black-rock floor partly
		// eases out between 40 and 200 m up (to groundFloorAirKeep of it), so the Volcanic is neither a black blot nor washed out.
		const float Up = GroundBiome.IsNone() ? 0.f : (Here.Z - WRLand::GroundZAt(Here, Here.Z)) / 100.f;
		const float Low = FMath::Lerp(1.f, T.Num(TEXT("sky.groundFloorAirKeep"), 0.8f), FMath::SmoothStep(T.Num(TEXT("sky.groundFloorFrom"), 40.f), T.Num(TEXT("sky.groundFloorTo"), 200.f), Up));
		LavaGround = FMath::FInterpTo(LavaGround, B == Volcanic ? Low : 0.f, DeltaSeconds, 0.6f);
		SnowGround = FMath::FInterpTo(SnowGround, B == Tundra ? Low : 0.f, DeltaSeconds, 0.6f);
	}
	// In the open under a clear sun the eye settles near sunlitEV100 on sunlit ground; a view that is mostly shade may open
	// up only sunlitOpen stops past that, or whatever the sun still falls on goes white. It follows the sun's own light on the
	// ground (its strength times its height), so a storm, a murky land or a low sun lowers it by as much.
	const UDirectionalLightComponent* SunNow = Sun.Get();
	const float OnGround = SunNow && SunNow->IsVisible() ? SunNow->Intensity * FMath::Sin(FMath::DegreesToRadians(FMath::Max(0.f, SunElevation))) : 0.f;
	const float SunlitEV = T.Num(TEXT("sky.sunlitEV100"), 3.5f) - T.Num(TEXT("sky.sunlitOpen"), 0.7f) + FMath::Log2(FMath::Max(0.02f, OnGround / FMath::Max(0.1f, T.Num(TEXT("sky.sunlitLux"), 7.75f))));
	const float OpenDayEV = FMath::Lerp(FMath::Max(T.Num(TEXT("sky.dayMinEV100"), -2.f), SunlitEV), T.Num(TEXT("sky.volcanicDayMinEV100"), -2.f), LavaGround);
	float DayEV = FMath::Lerp(bSheltered ? T.Num(TEXT("sky.shelteredMinEV100"), -5.5f) : OpenDayEV,
		T.Num(TEXT("sky.forestOvercastMinEV100"), 0.5f), ForestDark);
	// Under the trees by day the eye opens up less far (the canopy's shade set the exposure, and the sunlit floor between
	// its shadows blew out pale beige); down a big open hole (the Sinkroot) it opens up as under a roof, the walls seen.
	if (bRoundIsland)
	{
		DayEV = FMath::Lerp(DayEV, FMath::Max(DayEV, T.Num(TEXT("sky.forestCanopyMinEV100"), -1.f)), FMath::Clamp(ForestCanopy * ForestAir, 0.f, 1.f));
		FVector HoleView;
		if (GetViewLocation(HoleView)) DayEV = FMath::Lerp(DayEV, T.Num(TEXT("sky.shelteredMinEV100"), -5.5f), FMath::SmoothStep(3.f, 14.f, WRLand::OpenHoleDepth(HoleView)));
	}
	// In a cave by a skylight the sunbeam on the floor holds the eye back: it doesn't open up as far as in the dark, so
	// the sunlit floor keeps its stones and moss (opened all the way, it blew out to a flat white shape).
	{
		FVector View;
		const float Sky = GetViewLocation(View) ? WRLand::SkylightNear(View) : 0.f;
		SkylitCave = FMath::FInterpTo(SkylitCave, Sky, DeltaSeconds, 1.f);
		DayEV = FMath::Lerp(DayEV, FMath::Max(DayEV, T.Num(TEXT("sky.skylitCaveMinEV100"), 3.5f)), SkylitCave);
		// And local exposure holds the sunlit floor back further while the dim chamber round it stays seen (a camera can't
		// keep both; an eye does): the sunlit patch kept clipping to a flat white shape.
		FPostProcessSettings& Pp = Exposure->Settings;
		const float SkyLx = SkylitCave * FMath::SmoothStep(0.05f, 0.3f, Daylight);
		// By day in the open, too, a little: the bright sky sets the exposure, so dark ground under it (the Volcanic's black
		// rock, a street in a wall's shade) sank to murk while the sky and white plaster clipped; the eye keeps both
		// (sky.dayHighlightContrast / dayShadowContrast, 1 = off).
		const float DayHi = FMath::Lerp(1.f, T.Num(TEXT("sky.dayHighlightContrast"), 1.f), FMath::Clamp(Daylight, 0.f, 1.f));
		const float DaySh = FMath::Lerp(1.f, T.Num(TEXT("sky.dayShadowContrast"), 1.f), FMath::Clamp(Daylight, 0.f, 1.f));
		Pp.bOverride_LocalExposureHighlightContrastScale = Pp.bOverride_LocalExposureShadowContrastScale = SkyLx > 0.001f || DayHi < 0.999f || DaySh < 0.999f;
		Pp.LocalExposureHighlightContrastScale = FMath::Lerp(DayHi, T.Num(TEXT("sky.skylitHighlightContrast"), 0.25f), SkyLx);
		Pp.LocalExposureShadowContrastScale = FMath::Lerp(DaySh, T.Num(TEXT("sky.skylitShadowContrast"), 0.7f), SkyLx);
		// A little of the day's sky reaches indoors whatever is in the way (12-28: the far corner of a wooden house with two
		// windows was black at ten in the morning); none in a cave, less as the daylight goes.
		Pp.bOverride_LumenSkylightLeaking = true;
		Pp.LumenSkylightLeaking = T.Num(TEXT("sky.indoorLeak"), 0.04f) * FMath::Clamp(Daylight, 0.f, 1.f) * (1.f - FMath::Clamp(CrystalCave, 0.f, 1.f));
	}
	const float NightEV = FMath::Lerp(T.Num(TEXT("sky.nightMinEV100"), 2.f), T.Num(TEXT("sky.tundraNightMinEV100"), 2.f), SnowGround);
	const float Target = FMath::Lerp(NightEV, DayEV, Daylight);
	// Eased, so stepping under a branch or through a doorway doesn't pump the exposure.
	FloorEV = FloorEV < -50.f || DeltaSeconds <= 0.f ? Target : FMath::FInterpTo(FloorEV, Target, DeltaSeconds, 1.5f);
	// The setting is EV100 only with the extended luminance range on; this project leaves it off, where the same
	// setting is a luminance (cd/m2, EV100 = log2(L * 8)), and a negative "EV" there meant no floor at all.
	static const IConsoleVariable* Extended = IConsoleManager::Get().FindConsoleVariable(TEXT("r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange"));
	const bool bEV = Extended && Extended->GetInt() != 0;
	Exposure->Settings.AutoExposureMinBrightness = bEV ? FloorEV : 0.125f * FMath::Pow(2.f, FloorEV);
}

void AWRSky::Apply(bool bForce)
{
	const AWRGameState* State = AWRGameState::Get(this);
	if (!State)
	{
		return;
	}
	const FWRTuning& T = FWRTuning::Get();
	// The Long Noon: in the Desert the sun stands at noon for the day (and eases back through a short dusk after).
	float Daylight = State->GetDaylight();
	const float Hour = WRDesertHz::SkyHour(this, State->GetHour(), Daylight);
	const FVector SunDir = FWRSkyRules::SunDirection(Hour, T.Num(TEXT("clock.dawnHour"), 6.f), T.Num(TEXT("clock.duskHour"), 20.f),
		T.Num(TEXT("sky.noonElevation"), 65.f), T.Num(TEXT("sky.midnightDepth"), 50.f));
	// The moon rides opposite the sun, lifted a little so it's up all night.
	const FVector MoonDir = (-SunDir + FVector(0.f, 0.f, T.Num(TEXT("sky.moonLift"), 0.3f))).GetSafeNormal();
	SunElevation = FWRSkyRules::Elevation(SunDir);
	MoonElevation = FWRSkyRules::Elevation(MoonDir);
	MoonDirNow = MoonDir;

	// Lights turn only once the sun has moved a little (each turn redraws their shadow maps); a clock jump turns them now.
	const bool bJumped = !LastSunDir.IsZero() && FVector::DotProduct(SunDir, LastSunDir) < FMath::Cos(FMath::DegreesToRadians(3.f));
	if (bForce || bJumped || FVector::DotProduct(SunDir, LastSunDir) < FMath::Cos(FMath::DegreesToRadians(0.05f)))
	{
		LastSunDir = SunDir;
		if (UDirectionalLightComponent* S = Sun.Get())
		{
			S->SetWorldRotation((-SunDir).Rotation());
		}
		Moon->SetWorldRotation((-MoonDir).Rotation());
	}
	// The sun fades as it sets (the atmosphere reddens it on the way down), the moon comes up as it goes.
	const float SunUp = FMath::SmoothStep(-4.f, 3.f, SunElevation);
	if (UDirectionalLightComponent* S = Sun.Get())
	{
		// (Overcast over the Elder Canopy takes most of what's left under the leaves: ForestDark, cooks/biome-forest.md 2.9.)
		S->SetIntensity(SunLux * SunUp * (1.f - WeatherSkyDim * WeatherAmount) * (1.f - ForestDark * T.Num(TEXT("sky.forestOvercastSunDim"), 0.6f)));
		S->SetVisibility(SunUp > 0.f);
		// Golden hour: the low sun's light warms further than the atmosphere alone turns it (the sky's reddening is weak
		// over a few degrees), so the hour before dusk reads gold on walls and ground, not a pale afternoon.
		Golden = FWRSkyRules::LowSun(SunElevation, T.Num(TEXT("sky.goldenHourBelow"), 18.f)) * (1.f - WeatherAmount);
		const FLinearColor Want = FMath::Lerp(SunColorBase, WRSkyDetail::SRGB(TEXT("sky.goldenSunColor"), FColor(255, 186, 120)), Golden * T.Num(TEXT("sky.goldenSunTint"), 0.f));
		if (!Want.Equals(SunColorSet, 0.003f))
		{
			SunColorSet = Want;
			S->SetLightColor(Want);
		}
	}
	// The Graveyard has no moon (cooks/biome-graveyard.md 2.7: moonless nights, only the lanterns), unless the Blood Moon
	// is up: then it comes back red and brighter than any island night.
	const float GraveMoonless = FMath::Max(GraveAir, 0.f) * (1.f - WRGraveSky::BloodMoon);
	const float MoonLux = T.Num(TEXT("sky.moonLux"), 0.5f) * FMath::SmoothStep(-2.f, 10.f, MoonElevation) * (1.f - SunUp)
		* (1.f - GraveMoonless) * (1.f + WRGraveSky::BloodMoon * T.Num(TEXT("graveyardWorld.sky.bloodMoonLux"), 0.6f));
	Moon->SetIntensity(MoonLux);
	Moon->SetVisibility(MoonLux > 0.f);
	MoonGlint = FMath::SmoothStep(-2.f, 10.f, MoonElevation) * (1.f - SunUp) * (1.f - GraveMoonless) * (1.f - FMath::Clamp(WeatherAmount, 0.f, 1.f) * 0.9f);
	Moon->SetLightColor(FMath::Lerp(FLinearColor::White, WRSkyDetail::SRGB(TEXT("graveyardWorld.sky.bloodMoonColor"), FColor(200, 40, 30)), WRGraveSky::BloodMoon));
	// Night: the sky light (it captures the dark sky) is lifted so shapes still read, and exposure may only brighten
	// so far. (The fog's colour and density are ApplyAtmosphere's.)
	if (USkyLightComponent* Sky = SkyLight.Get())
	{
		Sky->SetIntensity(SkyIntensity * FMath::Lerp(T.Num(TEXT("sky.nightSkyLight"), 3.f), T.Num(TEXT("sky.daySkyLight"), 1.8f), Daylight));
	}
	if (bForce)
	{
		UpdateExposure(0.f, Daylight);
	}

	if (bForce || bJumped || FMath::FloorToInt(Hour) != FMath::FloorToInt(LastLoggedHour))
	{
		LastLoggedHour = Hour;
		UE_LOG(LogWildreach, Log, TEXT("SKY %s"), *Describe());
	}
}

bool AWRSky::GetViewLocation(FVector& Out) const
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !PC->PlayerCameraManager)
	{
		return false;
	}
	Out = PC->PlayerCameraManager->GetCameraLocation();
	return !Out.IsNearlyZero();
}

void AWRSky::ApplyAtmosphere(float DeltaSeconds, float Daylight)
{
	using namespace WRSkyDetail;
	const FWRTuning& T = FWRTuning::Get();
	FVector View;
	if (!GetViewLocation(View))
	{
		return;
	}
	const AWRGameState* State = AWRGameState::Get(this);
	const float Hour = State ? State->GetHour() : 12.f;

	// Which air we're in: the camera's side of the ridge, eased so a teleport doesn't snap the whole grade.
	const float Target = FWRSkyRules::BiomeBlend(View.X, T.Num(TEXT("sky.biomeCentre"), 0.f), T.Num(TEXT("sky.biomeWidth"), 60000.f));
	Biome = Biome < 0.f ? Target : FMath::FInterpTo(Biome, Target, DeltaSeconds, 1.5f);
	const float B = Biome;
	// Storm peaks' air north of the island (cooks/biome-lightning.md 2.1): iron-dark haze, a cool slate grade, blended in
	// across the Ash Sound and the neck.
	if (bRoundIsland)
	{
		// The round island's air: the haze of the land under the camera (sky.roundAir.<biome> "r,g,b,density", sRGB; .default
		// where a biome has none), eased so a border or a teleport fades rather than snaps.
		const FName Here = WRBiome::At(this, View);
		FString Row = T.Str(*FString::Printf(TEXT("sky.roundAir.%s"), *Here.ToString()), TEXT(""));
		if (Row.IsEmpty()) Row = T.Str(TEXT("sky.roundAir.default"), TEXT("196,212,230,0.0035"));
		TArray<FString> P;
		Row.ParseIntoArray(P, TEXT(","));
		const FLinearColor Want = P.Num() >= 3 ? FLinearColor(FColor(uint8(FCString::Atoi(*P[0])), uint8(FCString::Atoi(*P[1])), uint8(FCString::Atoi(*P[2])))) : FLinearColor(0.55f, 0.65f, 0.78f);
		const float WantDensity = P.Num() >= 4 ? FCString::Atof(*P[3]) : 0.0035f;
		if (RoundDensity < 0.f) { RoundFog = Want; RoundDensity = WantDensity; }
		else
		{
			RoundFog = FMath::CInterpTo(RoundFog, Want, DeltaSeconds, 0.8f);
			RoundDensity = FMath::FInterpTo(RoundDensity, WantDensity, DeltaSeconds, 0.8f);
		}
	}
	const float StormTarget = bRoundIsland ? 0.f : FMath::SmoothStep(0.f, 1.f, float((T.Num(TEXT("world.islandNorthEdge"), -201600.f) + T.Num(TEXT("sky.stormBlendFrom"), 15000.f) - View.Y) / T.Num(TEXT("sky.stormBlendWidth"), 40000.f)));
	StormAir = StormAir < 0.f ? StormTarget : FMath::FInterpTo(StormAir, StormTarget, DeltaSeconds, 1.5f);
	const float SA = StormAir;
	// Up in the Sky's band (its islands over whatever land lies under them: WRSkyIsles::Contains on a map file, from a little
	// over the ground up) the air is the Sky's: no land's haze, mist or canopy reaches up there. (12-07: the Graveyard's
	// bruise-violet painted the whole sea lilac from the Ring 900 m up, and the Forest's canopy dimmed the islands' sky light.)
	const bool bSkyAir = bRoundIsland && WRSkyIsles::Contains(View);
	// The Swamp blends over Storm peaks' air where it lies (its frame is inside the north lands); on the round island where
	// its map file brings it (WRSwamp::Contains asks the land's zones there).
	const float SwampTarget = bSkyAir ? 0.f : WRSwampSky::Share(View, T.Num(TEXT("swampWorld.sky.blendRing"), 6000.f));
	WRSwampSky::Air = WRSwampSky::Air < 0.f ? SwampTarget : FMath::FInterpTo(WRSwampSky::Air, SwampTarget, DeltaSeconds, 1.2f);
	const float SW = WRSwampSky::Air;
	// The Ancient forest's air south of the island (cooks/biome-forest.md 2.1; build plan 2.4): green-gold light and a
	// soft haze on its own ground, and under the trees the canopy closes the light down (0 at the coast, 0.4 in the
	// streams and the villages, 0.75 in the old growth, 0.9 in the Elder Canopy: green dusk at noon), eased so a step
	// into a clearing opens the light over a second or two instead of snapping.
	// (On the round island where its map file brings it: WRForest::Contains asks the land's zones there; not in its caves.)
	const float ForestTarget = !bSkyAir && WRForest::Contains(View) && !(bRoundIsland && WRLand::InLandCave(View)) ? 1.f : 0.f;
	ForestAir = ForestAir < 0.f ? ForestTarget : FMath::FInterpTo(ForestAir, ForestTarget, DeltaSeconds, T.Num(TEXT("sky.forestBlendSpeed"), 0.7f));
	ForestCanopy = FMath::FInterpTo(ForestCanopy, ForestTarget > 0.f ? WRForest::Canopy(View) : 0.f, DeltaSeconds, T.Num(TEXT("sky.forestCanopySpeed"), 1.2f));
	const float FA = ForestAir, CN = ForestCanopy * ForestAir;
	// Under the Crystal caves' rock the open sky is gone (crystal 2.8 full dark): the sky light fades out within a second
	// or two of going in, so only carried light, tames and crystals woken by sound light the caves (the caves' rock is
	// procedural mesh, which the sky light's occlusion can't see).
	// (and in the Graveyard's catacombs, on either island: their rooms drew lit as by day)
	const bool bCatacombs = WRGrave::InCatacombs(View);
	CrystalCave = FMath::FInterpTo(CrystalCave, WRCrystal::InCave(View) || WRFungal::UnderRock(View) || (bRoundIsland && WRLand::InLandCave(View)) || bCatacombs ? 1.f : 0.f, DeltaSeconds, T.Num(TEXT("crystalWorld.sky.caveFadeSpeed"), 1.5f));
	// (look round 4, the catacombs: their own air below, GraveUnder; the fog's part is with the Graveyard's haze)
	GraveUnder = FMath::FInterpTo(GraveUnder, bCatacombs ? 1.f : 0.f, DeltaSeconds, T.Num(TEXT("crystalWorld.sky.caveFadeSpeed"), 1.5f));
	// The Graveyard's air west of the Spine (cooks/biome-graveyard.md 2.7): a bruise-violet haze by day that never quite
	// clears, a sickly yellow-green rim on the dusk instead of gold, and its two mists: Ground mist pooled knee-deep over
	// the graves by day, Corpse fog standing chest-high at night (the second fog layer, its floor at your feet).
	// (slice 8: on the round island too, where its map file brings it: WRGrave::Contains asks the island's zones there)
	const float GraveTarget = !bSkyAir && WRGrave::Contains(View) && !(bRoundIsland && WRLand::InLandCave(View)) ? 1.f : 0.f;
	GraveAir = GraveAir < 0.f ? GraveTarget : FMath::FInterpTo(GraveAir, GraveTarget, DeltaSeconds, T.Num(TEXT("graveyardWorld.sky.blendSpeed"), 0.7f));
	const float GA = GraveAir;
	{
		float MistTarget = 0.f, TopTarget = GraveMistTop;
		if (GA > 0.f)
		{
			if (const FWRWeatherNow* W = UWRWeatherSubsystem::For(this, WRGrave::Biome()))
			{
				const float Now = UWRWeatherSubsystem::Now(this);
				const float Str = W->IsComing(Now) ? W->Approach(Now) * 0.45f : W->Strength(Now);
				if (W->Kind == TEXT("groundmist")) { MistTarget = Str; TopTarget = T.Num(TEXT("graveyardWorld.sky.kneeTop"), 60.f); }
				if (W->Kind == TEXT("corpsefog")) { MistTarget = Str; TopTarget = T.Num(TEXT("graveyardWorld.sky.chestTop"), 150.f); }
			}
		}
		// (no mist in the catacombs: its floor at your feet stood a lit grey layer through the rooms)
		GraveMist = FMath::FInterpTo(GraveMist, MistTarget * GA * (1.f - GraveUnder), DeltaSeconds, 0.5f);
		GraveMistTop = MistTarget > 0.f ? TopTarget : GraveMistTop;
	}
	{
		// The forest's weather looks (cooks/biome-forest.md 2.9). Clear (no weather): green light shafts through the gaps
		// in the old growth (canopy 0.75) and the Elder Canopy (0.9) while the sun stands high enough to reach the floor.
		// Overcast: the Elder Canopy goes from its green dusk to near-dark by day (the foxfire shows: UWRForestWorld).
		float ClearTarget = 0.f, DarkTarget = 0.f;
		if (FA > 0.f)
		{
			const FWRWeatherNow* FW = UWRWeatherSubsystem::For(this, FName(TEXT("forest")));
			const float WNow = UWRWeatherSubsystem::Now(this);
			const bool bWeather = FW && (FW->IsOn(WNow) || FW->IsComing(WNow));
			const float Str = !bWeather ? 0.f : FW->IsComing(WNow) ? FW->Approach(WNow) * 0.45f : FW->Strength(WNow);
			const float Old = FMath::GetMappedRangeValueClamped(FVector2f(T.Num(TEXT("sky.forestShaftCanopyFrom"), 0.5f), 0.75f), FVector2f(0.f, 1.f), ForestCanopy);
			const float Elder = FMath::GetMappedRangeValueClamped(FVector2f(T.Num(TEXT("sky.forestDarkCanopyFrom"), 0.78f), 0.9f), FVector2f(0.f, 1.f), ForestCanopy);
			const float SunHigh = FMath::SmoothStep(T.Num(TEXT("sky.forestShaftSunFrom"), 8.f), T.Num(TEXT("sky.forestShaftSunFull"), 25.f), SunElevation);
			ClearTarget = FA * Old * SunHigh * (1.f - Str);
			if (bWeather && FW->Kind == TEXT("overcast")) DarkTarget = FA * Elder * Str * Daylight;
		}
		ForestClear = FMath::FInterpTo(ForestClear, ClearTarget, DeltaSeconds, 0.5f);
		ForestDark = FMath::FInterpTo(ForestDark, DarkTarget, DeltaSeconds, 0.35f);
	}
	{
		// Fog and Miasma lift the knee fog into a wall (cook 2.9); Miasma turns it oxblood.
		float RaiseTarget = 0.f, MiasmaTarget = 0.f;
		if (SW > 0.f)
		{
			if (const FWRWeatherNow* W = UWRWeatherSubsystem::For(this, FName(TEXT("swamp"))))
			{
				const float Now = UWRWeatherSubsystem::Now(this);
				const float Str = W->IsComing(Now) ? W->Approach(Now) * 0.45f : W->Strength(Now);
				if (W->Kind == TEXT("fog") || W->Kind == TEXT("miasma")) RaiseTarget = Str;
				if (W->Kind == TEXT("miasma")) MiasmaTarget = Str;
			}
		}
		WRSwampSky::Raise = FMath::FInterpTo(WRSwampSky::Raise, RaiseTarget, DeltaSeconds, 0.5f);
		WRSwampSky::Miasma = FMath::FInterpTo(WRSwampSky::Miasma, MiasmaTarget, DeltaSeconds, 0.5f);
	}
	const float Low = FWRSkyRules::LowSun(SunElevation, T.Num(TEXT("sky.goldenHourBelow"), 18.f));

	// Weather (WRSurvival, Data/weather.json): the biome's weather at the camera thickens and tints the haze. Over the
	// 60 s warning the fog comes in from the far distance first (the storm wall on the horizon), then it closes to the
	// weather's vision; it lifts over the last 30 s.
	{
		float WTarget = 0.f;
		const FName WBiome = WRBiome::At(this, View);
		if (const FWRWeatherNow* W = UWRWeatherSubsystem::For(this, WBiome))
		{
			const float Now = UWRWeatherSubsystem::Now(this);
			if (const FWRWeatherKind* K = FWRWeatherDefs::Get().Kind(WBiome, W->Kind))
			{
				WTarget = W->IsComing(Now) ? W->Approach(Now) * 0.45f : W->Strength(Now);
				// Stalker fang talisman (the Pale Hunter's eye for snow): a blizzard doesn't close in on its wearer.
				const APlayerController* LocalPC = GetWorld()->GetFirstPlayerController();
				if (W->Kind == TEXT("blizzard") && LocalPC && LocalPC->GetPawn() && UWRInventoryComponent::GearStatFor(LocalPC->GetPawn(), TEXT("blizzardSight")) > 0.f)
				{
					WTarget *= T.Num(TEXT("gear.blizzardSightFog"), 0.2f);
				}
				if (WTarget > 0.f)
				{
					WeatherFogDensity = K->FogDensity;
					WeatherFogColor = K->FogColor;
					WeatherSkyDim = K->SkyDim;
					WeatherLayerDensity = K->FogDensity * T.Num(TEXT("sky.roundWeatherDensity"), 0.35f);
					// The round island's own look for a weather where the Old Island's doesn't suit it (sky.roundWeather.<kind>
					// "r,g,b,density", sRGB; the density the weather layer's own): an eruption you see 300 m into, not 50.
					const FString Own = bRoundIsland ? T.Str(*FString::Printf(TEXT("sky.roundWeather.%s"), *W->Kind.ToString()), TEXT("")) : FString();
					TArray<FString> P;
					if (Own.ParseIntoArray(P, TEXT(",")) >= 4)
					{
						WeatherFogColor = FLinearColor(FColor(uint8(FCString::Atoi(*P[0])), uint8(FCString::Atoi(*P[1])), uint8(FCString::Atoi(*P[2]))));
						WeatherLayerDensity = FCString::Atof(*P[3]);
					}
				}
			}
		}
		WeatherAmount = FMath::FInterpTo(WeatherAmount, WTarget, DeltaSeconds, 0.6f);
	}
	if (UExponentialHeightFogComponent* F = Fog.Get())
	{
		// Haze: warm ash west, cold blue east, deep blue at night (readable, not black).
		const FLinearColor DayFog = bRoundIsland ? RoundFog : FMath::Lerp(FMath::Lerp(SRGB(TEXT("sky.volcanicFogColor"), FColor(176, 146, 120)), SRGB(TEXT("sky.tundraFogColor"), FColor(160, 190, 228)), B),
			SRGB(TEXT("sky.stormFogColor"), FColor(132, 140, 156)), SA);
		const FVector Night = Vec(TEXT("sky.nightFogColor"), FVector(0.01f, 0.015f, 0.035f));
		const FLinearColor Haze = FMath::Lerp(FLinearColor(Night.X, Night.Y, Night.Z), DayFog * T.Num(TEXT("sky.fogBrightness"), 1.f), Daylight);
		const FLinearColor Storm = WeatherFogColor * FMath::Lerp(T.Num(TEXT("sky.weatherNightFog"), 0.06f), T.Num(TEXT("sky.fogBrightness"), 1.f), Daylight);
		F->SetFogInscatteringColor(FMath::Lerp(Haze, Storm, WeatherAmount));
		const float BaseDensity = bRoundIsland ? RoundDensity : FMath::Lerp(FMath::Lerp(T.Num(TEXT("sky.volcanicFogDensity"), 0.027f), T.Num(TEXT("sky.tundraFogDensity"), 0.022f), B), T.Num(TEXT("sky.stormFogDensity"), 0.018f), SA);
		F->SetFogDensity(FMath::Lerp(BaseDensity, FMath::Max(BaseDensity, WeatherFogDensity), WeatherAmount));
		if (bRoundIsland)
		{
			// The round island's weather (an eruption's ash, a whiteout's snow) stands on the ground under the camera: its
			// lands lie from the sea to 300 m up (the volcano, the ice shelf), far from the main haze's height, so the
			// weather is the second fog layer there, its floor at the ground and reaching high (a low falloff) so the
			// air overhead is as thick as round you; the main haze keeps the land's own density.
			F->SetFogDensity(BaseDensity);
			const float Ground = WRLand::GroundZAt(View, 0.f);
			WeatherGround = WeatherGround < -1e6f || WeatherAmount < 0.001f ? Ground : FMath::FInterpTo(WeatherGround, Ground, DeltaSeconds, 0.6f);
			if (WeatherAmount > 0.001f)
			{
				F->SetSecondFogHeightOffset(WeatherGround + T.Num(TEXT("sky.roundWeatherLift"), 0.f) - F->GetComponentLocation().Z);
				F->SetSecondFogHeightFalloff(T.Num(TEXT("sky.roundWeatherFalloff"), 0.04f));
				// (Not in a cave: the ground over you there is the land's surface above the roof, and the weather stood
				// thick through the halls under it.)
				F->SetSecondFogDensity(WeatherLayerDensity * WeatherAmount * (1.f - CrystalCave));
				bWeatherLayerSet = true;
			}
			else if (bWeatherLayerSet)
			{
				F->SetSecondFogDensity(0.f);
				bWeatherLayerSet = false;
			}
		}
		// Thick weather closes the sky too: the sky's light tinted toward the weather's haze, so the fogged ground and
		// the sky meet without a line on the horizon, and the sky no longer adds its blue to the haze (which turned the
		// eruption's brown ash pink). Full at sky.weatherSkyFullAt density; set only when it moves. The round island's
		// only so far (the Old Island's weather looks are as they shipped).
		{
			const float WeatherThick = !bRoundIsland ? 0.f : WeatherAmount * FMath::Clamp(WeatherFogDensity / FMath::Max(0.01f, T.Num(TEXT("sky.weatherSkyFullAt"), 0.3f)), 0.f, 1.f) * T.Num(TEXT("sky.weatherSkyTint"), 0.9f);
			// (the Desert's sandstorm belt closes it the same way, in its dust's colour: with the sky's blue added the belt's
			// ochre dust read purple-grey at noon. BeltAir is the last frame's, set with the Desert's air below.)
			const float BeltThick = bRoundIsland ? BeltAir * T.Num(TEXT("sky.weatherSkyTint"), 0.9f) : 0.f;
			const float Thick = FMath::Max(WeatherThick, BeltThick);
			// (and none of the sky's light in the catacombs' air: it lit their haze as the open sky's by day)
			const float AmbientOff = FMath::Max3(Thick, GraveUnder, LandUnder);   // (nor in the round island's caves)
			if (FMath::Abs(AmbientOff - WeatherSkySet) > 0.004f)
			{
				WeatherSkySet = AmbientOff;
				F->SetSkyAtmosphereAmbientContributionColorScale(FMath::Lerp(FogAmbientBase, FLinearColor::Black, AmbientOff));
			}
			if (USkyAtmosphereComponent* Air = Atmosphere.Get())
			{
				// The sky's horizon is a light blue: the factor that turns it into the weather's colour (its hue, at
				// sky.weatherSkyLevel of the sky's brightness) darkens and greys the rest of it alike.
				const FVector H = Vec(TEXT("sky.weatherSkyHorizon"), FVector(0.62f, 0.76f, 1.f));
				const FLinearColor SkyCol = BeltThick > WeatherThick ? SRGB(TEXT("hazards.desert.sky.dustColor"), FColor(176, 128, 74)) : WeatherFogColor;
				const FLinearColor C = SkyCol / FMath::Max(0.01f, SkyCol.GetMax());
				const FLinearColor Tint = FLinearColor(C.R / FMath::Max(0.05f, float(H.X)), C.G / FMath::Max(0.05f, float(H.Y)), C.B / FMath::Max(0.05f, float(H.Z)));
				FLinearColor Want = FMath::Lerp(SkyFactorBase, Tint / FMath::Max(0.01f, Tint.GetMax()) * T.Num(TEXT("sky.weatherSkyLevel"), 0.45f), Thick);
				// The moonlit sky: the moon lights the air as the sun does, so with the eye opened up for the night it read
				// as a pale blue evening; held darker than the ground it lights (sky.nightSkyLuminance), it's a night sky
				// the stars show in. (The round island's; the Old Island's nights are as they shipped.)
				if (bRoundIsland) Want *= FMath::Lerp(T.Num(TEXT("sky.nightSkyLuminance"), 1.f), 1.f, Daylight);
				if (!Want.Equals(SkyFactorSet, 0.002f))
				{
					SkyFactorSet = Want;
					Air->SetSkyLuminanceFactor(Want);
				}
			}
		}
		// Toward a low sun the haze glows warm: the dawn and dusk glare across a valley.
		F->SetDirectionalInscatteringExponent(T.Num(TEXT("sky.sunGlowExponent"), 6.f));
		F->SetDirectionalInscatteringColor(SRGB(TEXT("sky.sunGlowColor"), FColor(255, 150, 80)) * (Low * T.Num(TEXT("sky.sunGlow"), 0.6f)));
		if (WRSwamp::IsLive())
		{
			// The swamp's haze over whatever the land's was: grey-green by day (moss and still water), denser; the
			// weather's own colour still wins while it blows (Fog's grey-green, Miasma's oxblood: weather.json).
			const FLinearColor SwampDay = FMath::Lerp(SRGB(TEXT("swampWorld.sky.fogColor"), FColor(138, 144, 126)), SRGB(TEXT("swampWorld.sky.miasmaColor"), FColor(74, 10, 15)), WRSwampSky::Miasma);
			const FLinearColor SwampHaze = FMath::Lerp(FLinearColor(Night.X, Night.Y, Night.Z), SwampDay * T.Num(TEXT("sky.fogBrightness"), 1.f), Daylight);
			const FLinearColor Weather = FMath::Lerp(SwampHaze, WeatherFogColor * FMath::Lerp(T.Num(TEXT("sky.weatherNightFog"), 0.06f), T.Num(TEXT("sky.fogBrightness"), 1.f), Daylight), WeatherAmount * (1.f - WRSwampSky::Miasma));
			F->SetFogInscatteringColor(FMath::Lerp(FMath::Lerp(Haze, Storm, WeatherAmount), Weather, SW));
			const float SwampDensity = T.Num(TEXT("swampWorld.sky.fogDensity"), 0.03f);
			// (The round island's haze keeps its own density: sky.roundAir.swamp is the Swamp's there.)
			if (!bRoundIsland) F->SetFogDensity(FMath::Lerp(FMath::Lerp(BaseDensity, FMath::Max(BaseDensity, WeatherFogDensity), WeatherAmount), FMath::Max(SwampDensity, WeatherFogDensity * WeatherAmount), SW));
			// Knee fog: the second layer, its floor at the water, thick under kneeTop and gone by a man's chest; Fog and
			// Miasma lift its top to raisedTop. Off outside the swamp (density 0). On the round island the second layer is
			// the weather's while it blows: the knee fog takes it only in the Swamp with no weather layer up, and gives it
			// back (density 0) once, on the way out.
			const float Water = FWRSwampData::Get().SeaZ;
			const float Top = FMath::Lerp(T.Num(TEXT("swampWorld.sky.kneeTop"), 250.f), T.Num(TEXT("swampWorld.sky.raisedTop"), 2500.f), WRSwampSky::Raise);
			const float Calm = FMath::Lerp(T.Num(TEXT("swampWorld.sky.kneeNight"), 0.6f), 1.f, Daylight);
			// (none in the land's caves: their halls lie under the water's level, and the knee fog filled them)
			const float Knee = SW * Calm * T.Num(TEXT("swampWorld.sky.kneeDensity"), 0.35f) * (1.f + WRSwampSky::Raise * T.Num(TEXT("swampWorld.sky.raisedMult"), 1.5f))
				* (bRoundIsland ? 1.f - CrystalCave : 1.f);
			if (!bRoundIsland || (!bWeatherLayerSet && SW > 0.001f))
			{
				F->SetSecondFogHeightOffset(Water + Top * 0.35f - F->GetComponentLocation().Z);
				F->SetSecondFogHeightFalloff(T.Num(TEXT("swampWorld.sky.kneeFalloff"), 2.6f) * 250.f / FMath::Max(50.f, Top));
				F->SetSecondFogDensity(Knee);
				WRSwampSky::bKnee = bRoundIsland;
			}
			else if (WRSwampSky::bKnee)
			{
				if (!bWeatherLayerSet) F->SetSecondFogDensity(0.f);
				WRSwampSky::bKnee = false;
			}
		}
		if (FA > 0.001f)
		{
			// The forest's haze: a soft green-gold over the meadows, deepening to moss-green under a closed canopy and
			// thicker there (the far trunks fade into it); the weather's own colour still wins while it blows.
			const FLinearColor ForestDay = FMath::Lerp(SRGB(TEXT("sky.forestFogColor"), FColor(176, 186, 140)), SRGB(TEXT("sky.forestCanopyFogColor"), FColor(66, 86, 54)), CN)
				* (1.f - ForestDark * T.Num(TEXT("sky.forestOvercastFogDim"), 0.6f));
			const FLinearColor ForestHaze = FMath::Lerp(FLinearColor(Night.X, Night.Y, Night.Z), ForestDay * T.Num(TEXT("sky.fogBrightness"), 1.f), Daylight);
			F->SetFogInscatteringColor(FMath::Lerp(FMath::Lerp(Haze, Storm, WeatherAmount), FMath::Lerp(ForestHaze, Storm, WeatherAmount), FA));
			const float ForestDensity = T.Num(TEXT("sky.forestFogDensity"), 0.02f) + CN * T.Num(TEXT("sky.forestCanopyFog"), 0.04f);
			// The round island's haze keeps its own density (sky.roundAir.forest), only thickened under the canopy.
			if (bRoundIsland) F->SetFogDensity(F->FogDensity * (1.f + CN * T.Num(TEXT("sky.roundCanopyFog"), 1.f)));
			else F->SetFogDensity(FMath::Lerp(FMath::Lerp(BaseDensity, FMath::Max(BaseDensity, WeatherFogDensity), WeatherAmount), FMath::Max(ForestDensity, WeatherFogDensity * WeatherAmount), FA));
		}
		if (GA > 0.001f)
		{
			// The Graveyard's haze: bruise-violet grey by day, a touch thicker than the island's; the weather's own colour
			// still wins while it blows. Toward a low sun the glow is yellow-green, not gold.
			const FLinearColor GraveHaze = FMath::Lerp(FLinearColor(Night.X, Night.Y, Night.Z), SRGB(TEXT("graveyardWorld.sky.fogColor"), FColor(124, 112, 132)) * T.Num(TEXT("sky.fogBrightness"), 1.f), Daylight);
			F->SetFogInscatteringColor(FMath::Lerp(F->FogInscatteringLuminance, FMath::Lerp(GraveHaze, Storm, WeatherAmount), GA));
			const float GraveDensity = T.Num(TEXT("graveyardWorld.sky.fogDensity"), 0.032f);
			F->SetFogDensity(FMath::Lerp(F->FogDensity, FMath::Max(GraveDensity, WeatherFogDensity * WeatherAmount), GA));
			F->SetDirectionalInscatteringColor(FMath::Lerp(SRGB(TEXT("sky.sunGlowColor"), FColor(255, 150, 80)), SRGB(TEXT("graveyardWorld.sky.duskColor"), FColor(196, 204, 92)), GA)
				* (Low * T.Num(TEXT("sky.sunGlow"), 0.6f)));
		}
		if (GraveUnder > 0.001f)
		{
			// (look round 4, the catacombs: their rooms 40-140 m under the downs took the Graveyard's haze, its bruise colour
			// lit as by day and the thicker the lower they lie (the height fog), so the deep ones read as flat grey-lilac
			// boxes. Under the ground it is always night: the air of a closed vault, near black and thin, the far end of a long
			// hall fading into the dark beyond the candles (graveyardWorld.sky.underFogColor, underFogDensity as it is at
			// the camera, whatever its depth: the height fog's exp2 falloff undone there), no sun's glow in it.)
			const float AtView = FMath::Pow(2.f, -F->FogHeightFalloff * 0.001f * float(View.Z - F->GetComponentLocation().Z));
			const float Want = T.Num(TEXT("graveyardWorld.sky.underFogDensity"), 0.02f) / FMath::Max(AtView, 0.01f);
			F->SetFogInscatteringColor(FMath::Lerp(F->FogInscatteringLuminance, SRGB(TEXT("graveyardWorld.sky.underFogColor"), FColor(9, 8, 7)), GraveUnder));
			F->SetFogDensity(FMath::Lerp(F->FogDensity, Want, GraveUnder));
			F->SetDirectionalInscatteringColor(F->DirectionalInscatteringLuminance * (1.f - GraveUnder));
		}
		// The layers' caves (the Crystal caves, the Fungal caverns) as the catacombs: the height fog as it is at the camera,
		// whatever its depth, thin and dark (12-05: its exp2 falloff thickened 100-250 m down into a wall of lilac haze: the
		// Shoestring Chasm was fog and nothing else, the Heart Grotto and the Deep Geode washed out).
		const float LayerUnder = (WRCrystal::InCave(View) || WRFungal::UnderRock(View)) ? FMath::Max(0.f, CrystalCave - GraveUnder) : 0.f;
		if (LayerUnder > 0.001f)
		{
			const float AtView = FMath::Pow(2.f, -F->FogHeightFalloff * 0.001f * float(View.Z - F->GetComponentLocation().Z));
			const float Want = T.Num(TEXT("sky.caveFogDensity"), 0.012f) / FMath::Max(AtView, 0.01f);
			F->SetFogDensity(FMath::Lerp(F->FogDensity, FMath::Min(F->FogDensity, Want), LayerUnder));
			F->SetFogInscatteringColor(FMath::Lerp(F->FogInscatteringLuminance, SRGB(TEXT("sky.caveFogColor"), FColor(16, 16, 20)), LayerUnder));
			F->SetDirectionalInscatteringColor(F->DirectionalInscatteringLuminance * (1.f - LayerUnder));
		}
		// The round island's own caves the same (12-28: the day's haze of the land overhead stood in them, so every hall's
		// far side was one flat grey and nothing in it had a shadow): the dark between the lights, with a breath of the
		// colour of the light that lives there. Eased, as a cave is walked in and out of.
		{
			const FWRLandCave* Which = nullptr;
			const bool bIn = bRoundIsland && WRLand::InLandCave(View, 150.f, &Which) && Which;
			LandUnder = FMath::FInterpTo(LandUnder, bIn ? 1.f : 0.f, DeltaSeconds, T.Num(TEXT("crystalWorld.sky.caveFadeSpeed"), 1.5f));
			if (bIn)
			{
				const FName Bm = Which->Biome;
				const FColor C = Bm == TEXT("volcanic") ? FColor(38, 23, 16) : Bm == TEXT("tundra") ? FColor(26, 40, 62) : Bm == TEXT("forest") ? FColor(16, 32, 25) : Bm == TEXT("swamp") ? FColor(15, 33, 33)
					: Bm == TEXT("storm_peaks") ? FColor(26, 25, 42) : Bm == TEXT("desert") ? FColor(42, 32, 20) : Bm == TEXT("wasteland") ? FColor(28, 18, 42) : FColor(20, 26, 32);
				const FLinearColor Lc = FLinearColor::FromSRGBColor(C) * T.Num(TEXT("sky.landCaveFogBright"), 1.f);
				LandUnderColor = LandUnder < 0.05f ? Lc : FMath::Lerp(LandUnderColor, Lc, FMath::Clamp(DeltaSeconds * 1.5f, 0.f, 1.f));
			}
			if (LandUnder > 0.001f)
			{
				const float AtView = FMath::Pow(2.f, -F->FogHeightFalloff * 0.001f * float(View.Z - F->GetComponentLocation().Z));
				const float Want = T.Num(TEXT("sky.landCaveFogDensity"), 0.016f) / FMath::Max(AtView, 0.01f);
				F->SetFogDensity(FMath::Lerp(F->FogDensity, Want, LandUnder));
				F->SetFogInscatteringColor(FMath::Lerp(F->FogInscatteringLuminance, LandUnderColor, LandUnder));
				F->SetDirectionalInscatteringColor(F->DirectionalInscatteringLuminance * (1.f - LandUnder));
			}
		}
		if (GraveMist > 0.001f && !WRSwamp::IsLive())
		{
			// The mist layer: its floor at the survivor's feet, thick under its top and gone a little above it.
			const APlayerController* LocalPC = GetWorld()->GetFirstPlayerController();
			const APawn* Me = LocalPC ? LocalPC->GetPawn() : nullptr;
			const float Feet = Me ? Me->GetActorLocation().Z - Me->GetSimpleCollisionHalfHeight() : View.Z - 170.f;
			const float Top = FMath::Max(40.f, GraveMistTop);
			F->SetSecondFogHeightOffset(Feet + Top * 0.35f - F->GetComponentLocation().Z);
			F->SetSecondFogHeightFalloff(T.Num(TEXT("graveyardWorld.sky.mistFalloff"), 2.6f) * 250.f / Top);
			F->SetSecondFogDensity(GraveMist * T.Num(TEXT("graveyardWorld.sky.mistDensity"), 0.4f));
			bGraveFogSet = true;
		}
		else if (bGraveFogSet && !WRSwamp::IsLive())
		{
			F->SetSecondFogDensity(0.f);
			bGraveFogSet = false;
		}
	}
	// The Desert's air (cooks/biome-desert.md 2.1, 2.8): a pale warm haze over the sand by day; in the belt or a
	// sandstorm a wall of ochre dust you see 25 m into (60 m in a sand veil or Dunewrap 4: WRDesertHz::BeltAmount).
	if (UExponentialHeightFogComponent* F = Fog.Get(); F && WRDesert::Live())
	{
		const APlayerController* LocalPC = GetWorld()->GetFirstPlayerController();
		const APawn* Me = LocalPC ? LocalPC->GetPawn() : nullptr;
		float Vision = 0.f;
		// (on the round island where its map file brings the Desert: its belt is the Haboob Wall's sub-zone there; its haze is
		// the round island's own air, sky.roundAir.desert)
		const float BeltTarget = (bRoundIsland && !WRBiome::FromMapFile(TEXT("desert"))) || (bRoundIsland && WRSkyIsles::Contains(View)) ? 0.f : WRDesertHz::BeltAmount(Me, Vision);
		const float DesertTarget = !bRoundIsland && WRDesert::Contains(View) && !WRDesert::InCave(View) && !WRDesert::InHourhold(View) ? 1.f : 0.f;
		DesertAir = DesertAir < 0.f ? DesertTarget : FMath::FInterpTo(DesertAir, DesertTarget, DeltaSeconds, 0.7f);
		BeltAir = FMath::FInterpTo(BeltAir, BeltTarget, DeltaSeconds, 0.8f);
		if (Vision > 0.f) BeltVision = Vision;
		if (DesertAir > 0.001f)
		{
			const FLinearColor DesertDay = SRGB(TEXT("hazards.desert.sky.hazeColor"), FColor(236, 214, 170)) * T.Num(TEXT("sky.fogBrightness"), 1.f);
			const FLinearColor DesertHaze = FMath::Lerp(FLinearColor(0.05f, 0.06f, 0.1f), DesertDay, Daylight);
			F->SetFogInscatteringColor(FMath::Lerp(F->FogInscatteringLuminance, DesertHaze, DesertAir * (1.f - WeatherAmount * 0.5f)));
			F->SetFogDensity(FMath::Lerp(F->FogDensity, FMath::Max(T.Num(TEXT("hazards.desert.sky.hazeDensity"), 0.012f), F->FogDensity * 0.6f), DesertAir));
		}
		if (BeltAir > 0.001f)
		{
			// Exponential fog: density ~ 3 / (the distance you see, in metres x 1000) gets ~95% at that distance.
			const float Dense = FMath::Clamp(3.f / FMath::Max(1.f, BeltVision / 100.f), 0.f, 0.5f) * T.Num(TEXT("hazards.desert.sky.beltDensityScale"), 8.f);
			const FLinearColor Dust = SRGB(TEXT("hazards.desert.sky.dustColor"), FColor(176, 128, 74)) * FMath::Lerp(0.08f, 1.f, Daylight);
			F->SetFogInscatteringColor(FMath::Lerp(F->FogInscatteringLuminance, Dust, BeltAir));
			F->SetFogDensity(FMath::Lerp(F->FogDensity, Dense, BeltAir));
		}
	}
	// Inside the Undercloud (SKY 2.7): white fog you see a few dozen metres into, over its barrows (12-28: it had never been
	// drawn; the bank was a ring of puffs with clear air in it).
	if (UExponentialHeightFogComponent* F = Fog.Get())
	{
		const float InCloud = WRSkyIsles::Live() && WRSkyIsles::InUndercloud(View) ? 1.f : 0.f;
		CloudAir = FMath::FInterpTo(CloudAir, InCloud, DeltaSeconds, 1.2f);
		if (CloudAir > 0.001f)
		{
			// (the height fog thins with height; asked for as it is to be up here)
			const float AtView = FMath::Exp2(-F->FogHeightFalloff * 0.001f * float(FMath::Max(0.0, View.Z - F->GetComponentLocation().Z)));
			// (what is left of the light after L cm is 2^(-density / 1000 * L): a twentieth at 43.2 / density metres)
			const float Want = 43.2f / FMath::Max(10.f, T.Num(TEXT("sky.undercloudVision"), 55.f)) * T.Num(TEXT("sky.undercloudDensity"), 1.f) / FMath::Max(AtView, 1.e-6f);
			const FLinearColor White = SRGB(TEXT("sky.undercloudColor"), FColor(226, 226, 226)) * FMath::Lerp(0.05f, T.Num(TEXT("sky.undercloudBright"), 2.6f), Daylight);
			F->SetFogInscatteringColor(FMath::Lerp(F->FogInscatteringLuminance, White, CloudAir));
			F->SetFogDensity(FMath::Lerp(F->FogDensity, Want, CloudAir * CloudAir));
		}
	}
	// Under water (cooks/biome-ocean.md 2.1, 2.6): the murk closes in round the local head, blue-green, by depth band.
	if (UExponentialHeightFogComponent* F = Fog.Get()) WRUnderwater::ApplyFog(F, GetWorld(), DeltaSeconds);
	// Under the canopy the open sky's light is mostly leaves away: the sky light dims with the cover (the sun's own light
	// is the trees' shadows' job). Only touched when the value moves, so the rest of the world never pays for it.
	if (USkyLightComponent* SkyL = SkyLight.Get(); SkyL && (FA > 0.f || CrystalCave > 0.001f || ForestSkySet >= 0.f))
	{
		const float Want = SkyIntensity * FMath::Lerp(T.Num(TEXT("sky.nightSkyLight"), 3.f), T.Num(TEXT("sky.daySkyLight"), 1.8f), Daylight) * (1.f - CN * T.Num(TEXT("sky.forestCanopyDim"), 0.6f))
			* (1.f - ForestDark * T.Num(TEXT("sky.forestOvercastDim"), 0.7f)) * (1.f - CrystalCave * T.Num(TEXT("crystalWorld.sky.caveSkyDim"), 0.97f));
		if (FMath::Abs(Want - SkyL->Intensity) > 0.005f * FMath::Max(SkyIntensity, 0.01f))
		{
			SkyL->SetIntensity(Want);
			ForestSkySet = FA > 0.f || CrystalCave > 0.001f ? Want : -1.f;
		}
	}

	// Valley mist: local fog volumes sitting in the island's hollows (Data/valley_fog.json), thickest around dawn, a
	// little at dusk, thin by day and light at night so it never hides the way. Updated a few times a second.
	MistClock -= DeltaSeconds;
	if (MistClock <= 0.f && Mist.Num() > 0)
	{
		MistClock = 0.25f;
		const float Dawn = T.Num(TEXT("clock.dawnHour"), 6.f), Dusk = T.Num(TEXT("clock.duskHour"), 20.f);
		const float DawnPeak = FMath::Exp(-FMath::Square((Hour - Dawn - 0.5f) / T.Num(TEXT("sky.mistDawnHours"), 1.8f)));
		const float DuskPeak = FMath::Exp(-FMath::Square((Hour - Dusk - 0.5f) / 1.5f));
		const float Amount = FMath::Lerp(T.Num(TEXT("sky.mistNight"), 0.04f), T.Num(TEXT("sky.mistDay"), 0.12f), Daylight)
			+ DawnPeak * T.Num(TEXT("sky.mistDawn"), 1.f) + DuskPeak * T.Num(TEXT("sky.mistDusk"), 0.45f);
		const float Density = Amount * T.Num(TEXT("sky.mistDensity"), 1.2f) * WRSkyDetail::MistScale;
		if (!FMath::IsNearlyEqual(Density, MistDensity, 0.005f))
		{
			MistDensity = Density;
			for (ULocalFogVolumeComponent* V : Mist)
			{
				V->SetRadialFogExtinction(Density);
				V->SetHeightFogExtinction(Density);
			}
		}
	}

	// Light shafts: screen-space god rays around a low sun (they're what dawn and dusk look like through trees).
	// Under a clear sky in the forest's old growth the same rays stand all day, green-gold (cooks/biome-forest.md 2.9).
	if (UDirectionalLightComponent* S = Sun.Get())
	{
		const float Green = ForestClear > 0.02f ? ForestClear : 0.f;
		const bool bShafts = Low > 0.02f || Green > 0.f;
		if (bShafts != bShaftsOn)
		{
			bShaftsOn = bShafts;
			S->SetEnableLightShaftBloom(bShafts);
			S->SetEnableLightShaftOcclusion(bShafts);
			S->SetBloomThreshold(T.Num(TEXT("sky.shaftThreshold"), 2.f));
			S->SetOcclusionMaskDarkness(T.Num(TEXT("sky.shaftDarkness"), 0.6f));
		}
		if (bShafts)
		{
			S->SetBloomScale(FMath::Max(Low * T.Num(TEXT("sky.shaftBloom"), 0.4f), Green * T.Num(TEXT("sky.forestShaftBloom"), 0.5f)));
			const FLinearColor Tint = FMath::Lerp(SRGB(TEXT("sky.shaftTint"), FColor(255, 210, 160)), SRGB(TEXT("sky.forestShaftTint"), FColor(200, 236, 150)), Green);
			S->SetBloomTint(Tint.ToFColor(true));
		}

		// The shafts themselves: volumetric fog scattering the sun, so every gap in the canopy throws a beam through the
		// haze (the trees' shadows cut it). Volumetric fog is costly, so it's on only while the shafts are (unless the map
		// keeps it on anyway: sky.volumetricFog).
		// In a cave by a skylight by day, the same: the sun's beam down through the hole lit in the chamber's dust (its own
		// fog volume, shown only then: drawn without the volumetric fog it isn't shadowed, a lit ball in the dark).
		const float Beam = SkylightDust.Num() > 0 && T.Num(TEXT("sky.skylightBeams"), 1.f) > 0.f ? SkylitCave * FMath::SmoothStep(0.05f, 0.3f, Daylight) : 0.f;
		const bool bBeams = bSkylightBeams ? Beam > 0.01f : Beam > 0.03f;
		if (bBeams != bSkylightBeams)
		{
			bSkylightBeams = bBeams;
			for (ULocalFogVolumeComponent* V : SkylightDust) if (V) V->SetVisibility(bBeams);
		}
		const bool bForest = Green > 0.05f && T.Num(TEXT("sky.forestShaftVolumetric"), 1.f) > 0.f;
		const bool bVolumetric = bForest || bBeams;
		UExponentialHeightFogComponent* F = Fog.Get();
		if (F && bVolumetric != bForestVolumetric)
		{
			bForestVolumetric = bVolumetric;
			F->SetVolumetricFog(bVolumetric || T.Num(TEXT("sky.volumetricFog"), 0.f) > 0.f);
			if (!bVolumetric) S->SetVolumetricScatteringIntensity(SunScatterBase);
		}
		if (F && bBeams && !bForest)
		{
			F->SetVolumetricFogScatteringDistribution(T.Num(TEXT("sky.skylightForward"), 0.3f));
			F->SetVolumetricFogAlbedo(SRGB(TEXT("sky.skylightDustColor"), FColor(226, 216, 198)).ToFColor(true));
			F->SetVolumetricFogExtinctionScale(1.f);
			F->SetVolumetricFogDistance(T.Num(TEXT("sky.skylightBeamDistance"), 5000.f));
			S->SetVolumetricScatteringIntensity(SunScatterBase * (1.f + Beam * T.Num(TEXT("sky.skylightScatter"), 2.f)));
		}
		if (F && bForest)
		{
			F->SetVolumetricFogScatteringDistribution(T.Num(TEXT("sky.forestShaftForward"), 0.75f));
			F->SetVolumetricFogAlbedo(SRGB(TEXT("sky.forestShaftAlbedo"), FColor(214, 240, 170)).ToFColor(true));
			F->SetVolumetricFogExtinctionScale(T.Num(TEXT("sky.forestShaftExtinction"), 1.5f));
			F->SetVolumetricFogDistance(T.Num(TEXT("sky.forestShaftDistance"), 9000.f));
			S->SetVolumetricScatteringIntensity(SunScatterBase * (1.f + Green * T.Num(TEXT("sky.forestShaftScatter"), 3.f)));
		}

		// And round the viewer: soft beams slanting down the sun's line and motes drifting in them (Data/fx.json
		// forest.light_shafts), laid in the world where they spawn so you walk through them. Hysteresis so a cloud
		// edge doesn't start and stop it.
		const bool bWantFx = ShaftFx ? Green > 0.35f : Green > 0.5f;
		if (bWantFx && !ShaftFx)
		{
			ShaftFx = WRFx::Attach(GetRootComponent(), TEXT("forest.light_shafts"));
		}
		else if (!bWantFx && ShaftFx)
		{
			WRFx::Stop(ShaftFx);
			ShaftFx = nullptr;
		}
		if (ShaftFx)
		{
			// X down the light's line (from the sun toward the ground), centred a little ahead of the camera.
			const FVector LightDir = LastSunDir.IsNearlyZero() ? FVector(0.f, 0.f, -1.f) : -LastSunDir;
			FVector Ahead = FVector::ZeroVector;
			if (const APlayerController* PC = GetWorld()->GetFirstPlayerController(); PC && PC->PlayerCameraManager)
			{
				Ahead = PC->PlayerCameraManager->GetCameraRotation().Vector().GetSafeNormal2D() * T.Num(TEXT("sky.forestShaftAhead"), 800.f);
			}
			ShaftFx->SetWorldLocationAndRotation(View + Ahead, LightDir.Rotation());
		}
	}

	// The grade: warm and a touch desaturated in the ash, cool on the snow; a faint shadow lift so night and caves
	// never go to flat black; vignette kept light.
	FPostProcessSettings& P = Exposure->Settings;
	P.WhiteTemp = FMath::Lerp(FMath::Lerp(FMath::Lerp(T.Num(TEXT("sky.volcanicWhiteTemp"), 7000.f), T.Num(TEXT("sky.tundraWhiteTemp"), 5900.f), B), T.Num(TEXT("sky.stormWhiteTemp"), 6200.f), SA),
		T.Num(TEXT("swampWorld.sky.whiteTemp"), 6000.f), SW);
	// The swamp's light is flat: less saturation and contrast, a grey-green gain (cook 2.1 "flat light").
	const float Sat = FMath::Lerp(FMath::Lerp(FMath::Lerp(T.Num(TEXT("sky.volcanicSaturation"), 0.94f), T.Num(TEXT("sky.tundraSaturation"), 0.97f), B), T.Num(TEXT("sky.stormSaturation"), 0.9f), SA),
		T.Num(TEXT("swampWorld.sky.saturation"), 0.86f), SW);
	P.ColorSaturation = FVector4(Sat, Sat, Sat, 1.f);
	const float Contrast = FMath::Lerp(T.Num(TEXT("sky.contrast"), 1.04f), T.Num(TEXT("swampWorld.sky.contrast"), 0.96f), SW);
	P.ColorContrast = FVector4(Contrast, Contrast, Contrast, 1.f);
	const FVector Gain = FMath::Lerp(FMath::Lerp(Vec(TEXT("sky.volcanicGain"), FVector(1.03f, 1.f, 0.95f)), Vec(TEXT("sky.tundraGain"), FVector(0.96f, 0.99f, 1.04f)), B),
		Vec(TEXT("sky.stormGain"), FVector(0.97f, 0.98f, 1.03f)), SA);
	const FVector SwampGain = FMath::Lerp(Gain, Vec(TEXT("swampWorld.sky.gain"), FVector(0.97f, 1.0f, 0.95f)), SW);
	P.ColorGain = FVector4(SwampGain.X, SwampGain.Y, SwampGain.Z, 1.f);
	if (FA > 0.f)
	{
		// The forest's grade: warm green-gold light, full colour (its meadows are the brightest ground in the world).
		P.WhiteTemp = FMath::Lerp(P.WhiteTemp, T.Num(TEXT("sky.forestWhiteTemp"), 5800.f), FA);
		const float FSat = FMath::Lerp(Sat, T.Num(TEXT("sky.forestSaturation"), 1.02f), FA);
		P.ColorSaturation = FVector4(FSat, FSat, FSat, 1.f);
		const FVector FGain = FMath::Lerp(SwampGain, Vec(TEXT("sky.forestGain"), FVector(0.98f, 1.02f, 0.94f)), FA);
		P.ColorGain = FVector4(FGain.X, FGain.Y, FGain.Z, 1.f);
	}
	{
		// Golden hour warms the grade and lifts its colour (the eye keeps the day's white balance as the light turns gold);
		// night cools it and drains colour (moonlight: the eye sees in blue-grey), so a red roof by the moon isn't a red
		// roof by day; and the exposure leans by daylight (sky.dayExposureBias, nightExposureBias, goldenExposureBias, in
		// stops, on the map's own).
		const float Dark = 1.f - FMath::Clamp(Daylight, 0.f, 1.f);
		P.WhiteTemp += Golden * T.Num(TEXT("sky.goldenWhiteTemp"), 0.f);
		P.WhiteTemp = FMath::Lerp(P.WhiteTemp, T.Num(TEXT("sky.nightWhiteTemp"), P.WhiteTemp), Dark);
		const float GSat = P.ColorSaturation.X * (1.f + Golden * T.Num(TEXT("sky.goldenSaturation"), 0.f)) * FMath::Lerp(1.f, T.Num(TEXT("sky.nightSaturation"), 1.f), Dark);
		P.ColorSaturation = FVector4(GSat, GSat, GSat, 1.f);
		P.AutoExposureBias = ExposureBiasBase + FMath::Lerp(T.Num(TEXT("sky.nightExposureBias"), 0.f), T.Num(TEXT("sky.dayExposureBias"), 0.f), FMath::Clamp(Daylight, 0.f, 1.f))
			+ Golden * T.Num(TEXT("sky.goldenExposureBias"), 0.f);
	}
	const FVector Lift =Vec(TEXT("sky.shadowLift"), FVector(0.004f, 0.005f, 0.008f)) * FMath::Lerp(T.Num(TEXT("sky.nightShadowLift"), 2.f), 1.f, Daylight);
	P.ColorOffsetShadows = FVector4(Lift.X, Lift.Y, Lift.Z, 0.f);
	P.VignetteIntensity = T.Num(TEXT("sky.vignette"), 0.3f);
	{
		// The Graveyard's grade (cooks/biome-graveyard.md 2.7): cool, washed-out colour, a faint violet in the gain.
		// Its Corruption reads in the picture (2.15): from 50 the colour drains out (grey by 100) and the edges close in;
		// from 75 something whispers just behind you now and then; at 100 the tōrō flicker (UWRGraveWorld::StepLights).
		float Corr = 0.f;
		if (GA > 0.001f)
		{
			P.WhiteTemp = FMath::Lerp(P.WhiteTemp, T.Num(TEXT("graveyardWorld.sky.whiteTemp"), 6700.f), GA);
			const float GSat = FMath::Lerp(P.ColorSaturation.X, T.Num(TEXT("graveyardWorld.sky.saturation"), 0.82f), GA);
			P.ColorSaturation = FVector4(GSat, GSat, GSat, 1.f);
			const FVector GG = FMath::Lerp(FVector(P.ColorGain.X, P.ColorGain.Y, P.ColorGain.Z), Vec(TEXT("graveyardWorld.sky.gain"), FVector(0.98f, 0.96f, 1.02f)), GA);
			P.ColorGain = FVector4(GG.X, GG.Y, GG.Z, 1.f);
			APlayerController* LocalPC = GetWorld()->GetFirstPlayerController();
			if (const UWRSurvivalComponent* S = LocalPC ? UWRSurvivalComponent::For(LocalPC->GetPawn()) : nullptr) Corr = S->GetCorruption() * GA;
			const float Drain = FMath::GetMappedRangeValueClamped(FVector2f(50.f, 100.f), FVector2f(0.f, 1.f), Corr);
			const float DSat = P.ColorSaturation.X * (1.f - Drain * T.Num(TEXT("graveyardWorld.corruption.drain"), 0.7f));
			P.ColorSaturation = FVector4(DSat, DSat, DSat, 1.f);
			P.VignetteIntensity += Drain * T.Num(TEXT("graveyardWorld.corruption.vignette"), 0.35f);
			const double Now = GetWorld()->GetTimeSeconds();
			if (Corr >= 75.f && Now >= NextWhisperAt)
			{
				if (NextWhisperAt > 0.0)
				{
					FVector Eye; FRotator EyeRot(0.f);
					LocalPC->GetPlayerViewPoint(Eye, EyeRot);
					const FVector Behind = View - FRotator(0.f, EyeRot.Yaw, 0.f).Vector() * 250.f + FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * 120.f;
					WRSound::PlayAt(this, TEXT("grave.whisper"), Behind, FMath::GetMappedRangeValueClamped(FVector2f(75.f, 100.f), FVector2f(0.6f, 1.f), Corr));
				}
				NextWhisperAt = Now + FMath::FRandRange(T.Num(TEXT("graveyardWorld.corruption.whisperMin"), 14.f), T.Num(TEXT("graveyardWorld.corruption.whisperMax"), 30.f));
			}
		}
		WRGraveSky::Corruption = Corr;
	}
}

void AWRSky::StartFrameStats(float Seconds)
{
	StatsLeft = FMath::Max(0.5f, Seconds);
	StatsFrames = 0;
	StatsFrame = StatsGame = StatsDraw = StatsGPU = StatsWorstFrame = 0.0;
}

void AWRSky::TickFrameStats(float DeltaSeconds)
{
	if (StatsLeft <= 0.f)
	{
		return;
	}
	// The numbers "stat unit" shows: whole frame, game thread, render thread, GPU.
	const double Frame = DeltaSeconds * 1000.0;
	StatsFrame += Frame;
	StatsWorstFrame = FMath::Max(StatsWorstFrame, Frame);
	// (Filled in while stat unit is on, which the capture script turns on first.)
	const UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (const FStatUnitData* Unit = Viewport ? Viewport->GetStatUnitData() : nullptr)
	{
		StatsGame += Unit->RawGameThreadTime;
		StatsDraw += Unit->RawRenderThreadTime;
		StatsGPU += Unit->RawGPUFrameTime[0];
	}
	++StatsFrames;
	StatsLeft -= DeltaSeconds;
	if (StatsLeft <= 0.f && StatsFrames > 0)
	{
		FVector View = FVector::ZeroVector;
		GetViewLocation(View);
		UE_LOG(LogWildreach, Log, TEXT("FRAMESTATS frame %.2f ms (worst %.1f) game %.2f draw %.2f gpu %.2f over %d frames at %s"),
			StatsFrame / StatsFrames, StatsWorstFrame, StatsGame / StatsFrames, StatsDraw / StatsFrames, StatsGPU / StatsFrames, StatsFrames, *View.ToCompactString());
	}
}

FString AWRSky::Describe() const
{
	const AWRGameState* State = AWRGameState::Get(this);
	const UDirectionalLightComponent* S = Sun.Get();
	return FString::Printf(TEXT("day %d hour %.2f daylight %.2f sun %.1f deg %.2f lux, moon %.1f deg %.2f lux, exposure floor EV100 %.1f%s, ground lava %.2f snow %.2f (%s)"),
		State ? State->GetDay() : 0, State ? State->GetHour() : -1.f, State ? State->GetDaylight() : -1.f,
		SunElevation, S && S->IsVisible() ? S->Intensity : 0.f, MoonElevation, Moon->IsVisible() ? Moon->Intensity : 0.f,
		FloorEV, bSheltered ? TEXT(" (sheltered)") : TEXT(""), LavaGround, SnowGround, *GroundBiome.ToString());
}

// ---------------------------------------------------------------- subsystem

bool UWRSkySubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld();
}

void UWRSkySubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (InWorld.GetNetMode() == NM_DedicatedServer)
	{
		return;  // nothing to look at
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Sky = InWorld.SpawnActor<AWRSky>(AWRSky::StaticClass(), FTransform::Identity, Params);
	Sea = InWorld.SpawnActor<AWRSea>(AWRSea::StaticClass(), FTransform::Identity, Params);
}
