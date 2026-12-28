#include "WRRoundIsland.h"
#include "WRLandCaves.h"
#include "WRFarCanopy.h"
#include "Wildreach.h"
#include "WRBuildLook.h"
#include "WRLand.h"
#include "WRSkyIsleTypes.h"
#include "WRFarm.h"
#include "WRSea.h"
#include "WRTuning.h"
#include "WRWater.h"
#include "WRGameState.h"
#include "WRSocial.h"
#include "WRSky.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/BoxComponent.h"
#include "WRFx.h"
#include "WRSound.h"
#include "WRWorldSystems.h"
#include "WRCreature.h"
#include "WRAltar.h"
#include "WRResourceNode.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

namespace WRRoundIslandImpl
{
	float At(const TArray<TSharedPtr<FJsonValue>>& Row, int32 i) { return Row.IsValidIndex(i) ? float(Row[i]->AsNumber()) : 0.f; }

	/** Small blocks under Root: out of the bounced light's scene and the distance fields, drawn to Reach cm (0: always). */
	void KeepSmall(USceneComponent* Root, float Reach)
	{
		TArray<USceneComponent*> Parts;
		Root->GetChildrenComponents(false, Parts);
		for (USceneComponent* P : Parts)
		{
			UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(P);
			if (!I) continue;
			I->SetAffectDynamicIndirectLighting(false);
			I->SetAffectDistanceFieldLighting(false);
			if (Reach > 0.f) I->SetCullDistances(int32(Reach * 0.8f), int32(Reach));
		}
	}

	/** A cell of the houses' furniture (StepRooms), cm. */
	constexpr float RoomCell = 3200.f;

	/** The land of this map (the round island's ground and its lake), or null. */
	const FWRLandDef* MapLand()
	{
		for (const FWRLandDef& D : WRLand::All())
		{
			if (!D.Map.IsEmpty() && D.Map == WRLand::CurrentMap()) return &D;
		}
		return nullptr;
	}
}

// ================================================================================================ the subsystem

bool UWRRoundIslandSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld();
}

void UWRRoundIslandSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (!WRRoundIslandImpl::MapLand()) return;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	InWorld.SpawnActor<AWRRoundIsland>(AWRRoundIsland::StaticClass(), FTransform::Identity, P);
}

// ================================================================================================ the actor

AWRRoundIsland::AWRRoundIsland()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.25f;   // the lake's day and night look, the low plants round the view
	bReplicates = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Static);
}

void AWRRoundIsland::BeginPlay()
{
	Super::BeginPlay();
	BuildCity();
	BuildWater();
	BuildLava();
	BuildCamps();
	BuildSafeZone();
	// The land's underground caves' rock (every machine: the server's collision, the clients' look).
	{
		FActorSpawnParameters P;
		P.Owner = this;
		GetWorld()->SpawnActor<AWRLandCaves>(AWRLandCaves::StaticClass(), FTransform::Identity, P);
	}
	// The woods' crowns as they read from past the trees' reach (clients: AWRFarCanopy, Tools/terrain/far_canopy.mjs).
	if (GetNetMode() != NM_DedicatedServer)
	{
		FActorSpawnParameters P;
		P.Owner = this;
		GetWorld()->SpawnActor<AWRFarCanopy>(AWRFarCanopy::StaticClass(), FTransform::Identity, P);
	}
	if (HasAuthority()) PlaceLife();
	if (GetNetMode() != NM_DedicatedServer)
	{
		// The grass: thin blades of the building look's tinted material (each blade its own green from custom data).
		BladeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		DiscMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		BladeMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Building/M_BuildTinted.M_BuildTinted"));
		for (const TCHAR* Crop : { TEXT("SM_WheatClump_A"), TEXT("SM_WheatClump_B"), TEXT("SM_BarleyClump_A"), TEXT("SM_BarleyClump_B"), TEXT("SM_Cabbage_A"), TEXT("SM_Cabbage_B") })
		{
			if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Art/Gen/%s.%s"), Crop, Crop)))
			{
				CropMeshes.Add(M);
			}
		}
		if (CropMeshes.Num() != 6) CropMeshes.Reset();
		// Real grass (11-22: the cube blades read as green matchsticks): the MW pack's four clumps, each grass its own tint.
		static const TCHAR* Clumps[4] = { TEXT("A"), TEXT("B"), TEXT("C"), TEXT("D") };
		for (const TCHAR* C : Clumps)
		{
			if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/MWLandscapeAutoMaterial/Meshes/Plants/SM_MWAM_Grass%s.SM_MWAM_Grass%s"), C, C))) GrassMeshes.Add(M);
		}
		UMaterialInterface* GrassBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/MWLandscapeAutoMaterial/Materials/Plants/MTL_MWAM_PlantsGrass.MTL_MWAM_PlantsGrass"));
		if (GrassMeshes.Num() == 4 && GrassBase)
		{
			// The meadow's green, the steppe's gold and straw, the cinder grass's green going brown, the thaw's sedge,
			// the kipuka's lush green (the pack's tint multiplies its own blades).
			const FWRTuning& T = FWRTuning::Get();
			static const FLinearColor Tints[5] = { { 0.085f, 0.16f, 0.035f }, { 0.30f, 0.22f, 0.08f }, { 0.11f, 0.13f, 0.04f }, { 0.16f, 0.15f, 0.05f }, { 0.07f, 0.17f, 0.04f } };
			for (const FLinearColor& Tint : Tints)
			{
				UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(GrassBase, this);
				M->SetVectorParameterValue(TEXT("MW_BaseColorCorrection"), Tint);
				M->SetScalarParameterValue(TEXT("MW_CameraFadeOffset"), T.Num(TEXT("roundIsland.grassFadeFrom"), 5500.f));
				M->SetScalarParameterValue(TEXT("MW_CameraFadeRange"), T.Num(TEXT("roundIsland.grassFadeRange"), 2000.f));
				GrassMats.Add(M);
			}
		}
		else
		{
			GrassMeshes.Reset();
		}
	}
}

void AWRRoundIsland::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	StepCover();
	StepPeople(DeltaSeconds);
	if (HasAuthority()) StepLife(DeltaSeconds);
	const AWRGameState* State = AWRGameState::Get(this);
	const float Daylight = State ? State->GetDaylight() : 1.f;
	StepLights(Daylight);
	StepGlint();
	if (!LakeMat || LakeDay.Num() == 0) return;
	if (FMath::Abs(Daylight - LastDaylight) < 0.01f) return;
	LastDaylight = Daylight;
	const float Dim = FMath::Lerp(FWRTuning::Get().Num(TEXT("sea.nightDim"), 0.08f), 1.f, Daylight);
	for (const TPair<FName, float>& P : LakeDay) LakeMat->SetScalarParameterValue(P.Key, P.Value * Dim);
}

void AWRRoundIsland::StepGlint()
{
	if (!Glint || !GlintMat) return;
	const UWRSkySubsystem* Sub = GetWorld()->GetSubsystem<UWRSkySubsystem>();
	const AWRSky* Sky = Sub ? Sub->GetSky() : nullptr;
	const FWRTuning& T = FWRTuning::Get();
	const float Amount = Sky ? Sky->GetMoonGlint() * T.Num(TEXT("roundIsland.glintStrength"), 1.f) : 0.f;
	Glint->SetVisibility(Amount > 0.002f);
	if (Amount <= 0.002f) return;
	const FVector D = Sky->GetMoonDirection();
	GlintMat->SetVectorParameterValue(TEXT("LightDir"), FLinearColor(D.X, D.Y, D.Z, 0.f));
	GlintMat->SetScalarParameterValue(TEXT("Strength"), Amount);
	GlintMat->SetScalarParameterValue(TEXT("Level"), T.Num(TEXT("roundIsland.glintLevel"), 1.f));
	GlintMat->SetScalarParameterValue(TEXT("Sharp"), T.Num(TEXT("roundIsland.glintSharp"), 1400.f));
	GlintMat->SetScalarParameterValue(TEXT("Ripple"), T.Num(TEXT("roundIsland.glintRipple"), 0.07f));
}

void AWRRoundIsland::BuildCity()
{
	using namespace WRRoundIslandImpl;
	const TSharedPtr<FJsonObject> J = FWRTuning::LoadDataFile(TEXT("hearthmoot.json"));
	const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
	if (!J.IsValid() || !J->TryGetArrayField(TEXT("blocks"), Rows))
	{
		UE_LOG(LogWildreach, Warning, TEXT("ROUND no Data/hearthmoot.json (node Tools/terrain/hearthmoot.mjs): no Hearthmoot"));
		return;
	}
	struct FPal { FLinearColor C; float Metal, Rough, Glow, Pattern; };
	TArray<FPal> Pal;
	const TArray<TSharedPtr<FJsonValue>>* PalRows = nullptr;
	if (J->TryGetArrayField(TEXT("palette"), PalRows))
	{
		for (const TSharedPtr<FJsonValue>& V : *PalRows)
		{
			const TArray<TSharedPtr<FJsonValue>>& R = V->AsArray();
			Pal.Add({ FLinearColor(FColor(uint8(At(R, 0)), uint8(At(R, 1)), uint8(At(R, 2)))), At(R, 3), At(R, 4), At(R, 5), At(R, 6) });
		}
	}
	// Every block as the building look draws a built piece's: its shade from where it stands, its grain along its
	// longest side; coloured ones (roofs, banners, iron, glass, the hearth's embers) in the tinted look.
	const auto Read = [&Pal](const TArray<TSharedPtr<FJsonValue>>& In)
	{
		TArray<FWRLookBlock> Blocks;
		Blocks.Reserve(In.Num());
		for (const TSharedPtr<FJsonValue>& V : In)
		{
			const TArray<TSharedPtr<FJsonValue>>& R = V->AsArray();
			FWRLookBlock B;
			B.Mesh = static_cast<EWRLookMesh>(FMath::Clamp(int32(At(R, 0)), 0, 7));   // cube, cylinder, cone, tent, sphere, awning, haystack, rowboat
			B.Mat = static_cast<EWRLookMat>(FMath::Clamp(int32(At(R, 1)), 0, 4));
			B.Centre = FVector(At(R, 2), At(R, 3), At(R, 4));
			B.Size = FVector(At(R, 5), At(R, 6), At(R, 7)).ComponentMax(FVector(1.f));
			B.Rot = FRotator(At(R, 9), At(R, 8), At(R, 10));
			const int32 PalIdx = int32(At(R, 11));
			if (Pal.IsValidIndex(PalIdx))
			{
				if (B.Mat == EWRLookMat::Cloth || B.Mat == EWRLookMat::Wood) B.Mat = EWRLookMat::Tinted;
				B.bStoneTint = B.Mat == EWRLookMat::Stone;   // (stone with a colour: tinted stone, the forts' own, round 9)
				const FPal& P = Pal[PalIdx];
				B.Color = P.C;
				B.Metal = P.Metal;
				B.Rough = P.Rough;
				B.Glow = P.Glow;
				B.Pattern = P.Pattern;
			}
			B.Tone = FWRBuildLook::Hash01(B.Centre, static_cast<int32>(B.Mat) * 7 + 1);
			const FVector Long = B.Mesh != EWRLookMesh::Cube ? FVector::ZAxisVector
				: B.Size.X >= B.Size.Y && B.Size.X >= B.Size.Z ? FVector::XAxisVector : B.Size.Y >= B.Size.Z ? FVector::YAxisVector : FVector::ZAxisVector;
			const FVector Dir = B.Rot.RotateVector(Long).GetAbs();
			B.Axis = Dir.Z > 0.7f ? 2.f : Dir.X >= Dir.Y ? 0.f : 1.f;
			Blocks.Add(B);
		}
		return Blocks;
	};
	const TArray<FWRLookBlock> Blocks = Read(*Rows);
	// Walls and roofs apart from the small stuff (beams, frames, paving, stall boards): only the big blocks are worth the
	// bounced light's and the distance fields' while. (12-27: turning round in the plaza had the light system photograph
	// tens of thousands of little blocks, 80-120 ms at a time.) The small ones aren't drawn 300 m off either.
	TArray<FWRLookBlock> Big, Small;
	for (const FWRLookBlock& B : Blocks)
	{
		const float Second = FMath::Max(FMath::Min(B.Size.X, B.Size.Y), FMath::Min(FMath::Max(B.Size.X, B.Size.Y), B.Size.Z));
		(Second >= 130.f ? Big : Small).Add(B);
	}
	int32 Parts = FWRBuildLook::Spawn(this, RootComponent, Big, FLinearColor(0.3f, 0.1f, 0.08f), false);
	USceneComponent* SmallRoot = NewObject<USceneComponent>(this, TEXT("SmallRoot"));
	SmallRoot->SetupAttachment(RootComponent);
	SmallRoot->RegisterComponent();
	Parts += FWRBuildLook::Spawn(this, SmallRoot, Small, FLinearColor(0.3f, 0.1f, 0.08f), false);
	KeepSmall(SmallRoot, FWRTuning::Get().Num(TEXT("roundIsland.smallReach"), 30000.f));
	UE_LOG(LogWildreach, Log, TEXT("ROUND Hearthmoot: %d big blocks, %d small"), Big.Num(), Small.Num());
	// After dusk: the lit windows and the lanterns' glass, under a root the clock shows and hides (StepLights).
	const TArray<TSharedPtr<FJsonValue>>* NightRows = nullptr;
	int32 NumNight = 0;
	if (GetNetMode() != NM_DedicatedServer && J->TryGetArrayField(TEXT("nightBlocks"), NightRows) && NightRows->Num())
	{
		NightRoot = NewObject<USceneComponent>(this, TEXT("NightRoot"));
		NightRoot->SetupAttachment(RootComponent);
		NightRoot->RegisterComponent();
		const TArray<FWRLookBlock> Night = Read(*NightRows);
		FWRBuildLook::Spawn(this, NightRoot, Night, FLinearColor(0.3f, 0.1f, 0.08f), false);
		KeepSmall(NightRoot, 0.f);
		NightRoot->SetVisibility(false, true);
		NumNight = Night.Num();
	}
	// The houses' furniture, sorted into cells of the town (StepRooms makes the near ones).
	const TArray<TSharedPtr<FJsonValue>>* RoomRows = nullptr;
	int32 NumRoom = 0;
	if (GetNetMode() != NM_DedicatedServer && J->TryGetArrayField(TEXT("roomBlocks"), RoomRows))
	{
		for (FWRLookBlock& B : Read(*RoomRows))
		{
			RoomCells.FindOrAdd(FIntPoint(FMath::FloorToInt(B.Centre.X / RoomCell), FMath::FloorToInt(B.Centre.Y / RoomCell))).Add(MoveTemp(B));
			++NumRoom;
		}
	}
	// The fires and lamps: a light each (the hearth's, the braziers', the lanterns'), off until dusk but the hearth's.
	const TArray<TSharedPtr<FJsonValue>>* FireRows = nullptr;
	if (GetNetMode() != NM_DedicatedServer && J->TryGetArrayField(TEXT("fires"), FireRows))
	{
		for (const TSharedPtr<FJsonValue>& V : *FireRows)
		{
			const TArray<TSharedPtr<FJsonValue>>& R = V->AsArray();
			FFire& F = Fires.AddDefaulted_GetRef();
			F.Kind = uint8(FMath::Clamp(int32(At(R, 0)), 0, 7));
			F.At = FVector(At(R, 1), At(R, 2), At(R, 3));
			F.Scale = FMath::Max(0.1f, At(R, 4));
			F.Phase = FWRBuildLook::Hash01(F.At, 5) * 6.f;
			if (F.Kind != 3 && F.Kind < 6) MakeFireLight(F);   // (the houses' own come and go with you: StepLights)
		}
	}
	// What you bump into: one hidden box per wall length, tower, house, hall (every machine, so movement agrees).
	const TArray<TSharedPtr<FJsonValue>>* SolidRows = nullptr;
	int32 NumSolids = 0;
	if (J->TryGetArrayField(TEXT("solids"), SolidRows) && SolidRows->Num())
	{
		Solids = NewObject<UInstancedStaticMeshComponent>(this, TEXT("Solids"));
		Solids->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Solids->SetupAttachment(RootComponent);
		Solids->SetVisibility(false);
		Solids->SetCastShadow(false);
		Solids->SetCollisionProfileName(TEXT("BlockAll"));
		Solids->SetCollisionObjectType(ECC_WorldStatic);
		Solids->SetCanEverAffectNavigation(false);
		Solids->RegisterComponent();
		TArray<FTransform> T;
		T.Reserve(SolidRows->Num());
		for (const TSharedPtr<FJsonValue>& V : *SolidRows)
		{
			const TArray<TSharedPtr<FJsonValue>>& R = V->AsArray();
			T.Emplace(FRotator(At(R, 7), At(R, 6), At(R, 8)), FVector(At(R, 0), At(R, 1), At(R, 2)), FVector(At(R, 3), At(R, 4), At(R, 5)).ComponentMax(FVector(1.f)) / 100.f);
		}
		Solids->AddInstances(T, false, false, false);
		NumSolids = T.Num();
	}
	UE_LOG(LogWildreach, Log, TEXT("ROUND Hearthmoot: %d blocks in %d parts, %d night blocks, %d in the houses' rooms (%d cells), %d fires, %d solids"), Blocks.Num(), Parts, NumNight, NumRoom, RoomCells.Num(), Fires.Num(), NumSolids);
	BuildPlants(J);
	LoadPeople(J);
	// The rooms' floors (StepCover keeps the grass out of them).
	const TArray<TSharedPtr<FJsonValue>>* FloorRows = nullptr;
	if (J->TryGetArrayField(TEXT("floors"), FloorRows))
	{
		for (const TSharedPtr<FJsonValue>& V : *FloorRows)
		{
			const TArray<TSharedPtr<FJsonValue>>& R = V->AsArray();
			Floors.Add({ FVector2D(At(R, 0), At(R, 1)) / 100.f, FVector2D(At(R, 2), At(R, 3)) / 100.f, At(R, 4) });
		}
	}
}

UPointLightComponent* AWRRoundIsland::MakeFireLight(FFire& F)
{
	const FWRTuning& T = FWRTuning::Get();
	const float Radius[8] = { T.Num(TEXT("roundIsland.hearthLightRadius"), 4200.f), T.Num(TEXT("roundIsland.brazierLightRadius"), 1600.f), T.Num(TEXT("roundIsland.lanternLightRadius"), 1100.f), 0.f,
		T.Num(TEXT("roundIsland.fireplaceLightRadius"), 1300.f), T.Num(TEXT("roundIsland.lampLightRadius"), 1500.f), T.Num(TEXT("roundIsland.homeFireRadius"), 850.f), T.Num(TEXT("roundIsland.roomLampRadius"), 700.f) };
	const bool bHome = F.Kind >= 6, bLamp = F.Kind == 5 || F.Kind == 7;
	UPointLightComponent* L = NewObject<UPointLightComponent>(this);
	L->SetupAttachment(RootComponent);
	L->SetMobility(EComponentMobility::Movable);
	L->SetWorldLocation(F.At + FVector(0.f, 0.f, F.Kind == 0 ? 220.f : bLamp ? 0.f : F.Kind == 4 ? 70.f : F.Kind == 6 ? 35.f : 40.f));
	L->SetLightColor(bLamp ? FLinearColor(FColor(255, 214, 170)) : F.Kind == 2 ? FLinearColor(FColor(255, 190, 120)) : FLinearColor(FColor(255, 150, 70)));
	L->SetAttenuationRadius(Radius[F.Kind]);
	// A house's walls are 35 cm of plaster with the street right outside: its lights cast shadows, or they'd shine through.
	L->SetCastShadows(bHome);
	if (F.Kind == 6) L->SetSourceRadius(12.f);
	L->SetIntensity(0.f);
	L->SetVisibility(false);
	L->MaxDrawDistance = T.Num(TEXT("roundIsland.lightDistance"), 30000.f);
	L->MaxDistanceFadeRange = 4000.f;
	L->RegisterComponent();
	F.Light = L;
	return L;
}

void AWRRoundIsland::StepRooms(const FVector& View)
{
	using namespace WRRoundIslandImpl;
	if (RoomCells.IsEmpty()) return;
	const float Near = FWRTuning::Get().Num(TEXT("roundIsland.roomReach"), 5500.f);
	const auto Gap = [&View](const FIntPoint& C)   // how far the view is from a cell's square
	{
		const FVector2D Lo(C.X * RoomCell, C.Y * RoomCell);
		return FVector2D(FMath::Max3(Lo.X - View.X, 0.0, View.X - Lo.X - RoomCell), FMath::Max3(Lo.Y - View.Y, 0.0, View.Y - Lo.Y - RoomCell)).Size();
	};
	for (auto It = RoomRoots.CreateIterator(); It; ++It)
	{
		if (Gap(It.Key()) < Near + 2000.f) continue;
		if (USceneComponent* Root = It.Value())
		{
			TArray<USceneComponent*> Parts;
			Root->GetChildrenComponents(false, Parts);
			for (USceneComponent* P : Parts) P->DestroyComponent();
			Root->DestroyComponent();
		}
		It.RemoveCurrent();
	}
	const FIntPoint* Best = nullptr;
	double BestGap = Near;
	for (const TPair<FIntPoint, TArray<FWRLookBlock>>& C : RoomCells)
	{
		const double G = Gap(C.Key);
		if (G < BestGap && !RoomRoots.Contains(C.Key)) { BestGap = G; Best = &C.Key; }
	}
	if (!Best) return;
	USceneComponent* Root = NewObject<USceneComponent>(this);
	Root->SetupAttachment(RootComponent);
	Root->RegisterComponent();
	FWRBuildLook::Spawn(this, Root, RoomCells[*Best], FLinearColor(0.3f, 0.1f, 0.08f), false);
	KeepSmall(Root, Near);
	RoomRoots.Add(*Best, Root);
}

void AWRRoundIsland::StepLights(float Daylight)
{
	if (GetNetMode() == NM_DedicatedServer) return;
	const FWRTuning& T = FWRTuning::Get();
	// 0 by day, 1 by night, eased over the dusk (as the Old Island's places light up: places.nightFrom).
	const float NightOn = T.Num(TEXT("places.nightFrom"), 0.3f);
	const float Night = FMath::Clamp((NightOn - Daylight) / FMath::Max(0.05f, NightOn), 0.f, 1.f);
	const bool bShow = Night > 0.12f;
	if (NightRoot && bShow != bNightShown) { NightRoot->SetVisibility(bShow, true); bNightShown = bShow; }
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const FVector View = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : FVector(1e9);
	const float Reach = T.Num(TEXT("roundIsland.fireReach"), 30000.f);
	const float Now = float(GetWorld()->GetTimeSeconds());
	StepRooms(View);
	const float HomeReach = T.Num(TEXT("roundIsland.homeReach"), 1700.f);
	const float Base[8] = { T.Num(TEXT("roundIsland.hearthLight"), 26000.f), T.Num(TEXT("roundIsland.brazierLight"), 7000.f), T.Num(TEXT("roundIsland.lanternLight"), 2600.f), 0.f,
		T.Num(TEXT("roundIsland.fireplaceLight"), 4500.f), T.Num(TEXT("roundIsland.lampLight"), 4000.f),
		T.Num(TEXT("roundIsland.homeFireLight"), 22000.f), T.Num(TEXT("roundIsland.roomLampLight"), 15000.f) };
	for (FFire& F : Fires)
	{
		// The hearth burns day and night; the rest from dusk.
		// The hearth and the rooms' fires and lamps burn day and night; the rest from dusk. Rooms' only near (indoors).
		const bool bAlways = F.Kind == 0 || F.Kind >= 4;
		const float On = bAlways ? 1.f : Night;
		const float Away = float(FVector::Dist(View, F.At));
		const bool bHome = F.Kind >= 6;
		const bool bNear = Away < (bHome ? HomeReach : Reach * (F.Kind == 0 ? 2.f : F.Kind >= 4 ? 0.25f : 1.f));
		if (bHome && !bNear && !F.Light.IsValid() && !F.Fx.IsValid()) continue;
		static const FName Row[8] = { TEXT("hearth.fire"), TEXT("brazier.fire"), NAME_None, TEXT("torch.fire"), TEXT("brazier.fire"), NAME_None, TEXT("brazier.fire"), NAME_None };
		if (!Row[F.Kind].IsNone())
		{
			const bool bWant = bNear && On > 0.15f;
			if (bWant && !F.Fx.IsValid())
			{
				if (USceneComponent* Fx = WRFx::Attach(RootComponent, Row[F.Kind], NAME_None, F.Scale)) { Fx->SetWorldLocation(F.At); F.Fx = Fx; }
			}
			else if (!bWant && F.Fx.IsValid()) { WRFx::Stop(F.Fx.Get()); F.Fx.Reset(); }
		}
		if (F.Kind == 0 && FVector::Dist(View, F.At) < T.Num(TEXT("roundIsland.crackleReach"), 2500.f))
		{
			CrackleClock -= 0.25f;
			if (CrackleClock <= 0.f) { CrackleClock = FMath::FRandRange(5.f, 11.f); WRSound::PlayAt(this, TEXT("hearth.feed"), F.At, 0.7f); }
		}
		if (bHome && bNear && !F.Light.IsValid()) MakeFireLight(F);
		if (UPointLightComponent* L = F.Light.Get())
		{
			if (bHome && Away > HomeReach + 800.f) { L->DestroyComponent(); F.Light.Reset(); continue; }
			// A flame's slow breathing on top, so the fires don't read as bulbs; by day the hearth's light is a glow.
			const float Flick = F.Kind == 2 || F.Kind == 5 || F.Kind == 7 ? 1.f : 1.f + 0.07f * FMath::Sin(Now * 2.3f + F.Phase) + 0.04f * FMath::Sin(Now * 5.7f + F.Phase * 1.7f);
			const float Strength = F.Kind == 0 ? FMath::Lerp(0.25f, 1.f, Night) : bHome ? FMath::Clamp((HomeReach - Away) / 600.f, 0.f, 1.f) : On;
			L->SetIntensity(Base[F.Kind] * Strength * Flick);
			L->SetVisibility(Strength > 0.01f && bNear);
		}
	}
}

void AWRRoundIsland::LoadPeople(const TSharedPtr<FJsonObject>& J)
{
	using namespace WRRoundIslandImpl;
	const TSharedPtr<FJsonObject>* P = nullptr;
	if (GetNetMode() == NM_Client || !J.IsValid() || !J->TryGetObjectField(TEXT("people"), P)) return;
	const float Z = float(J->GetNumberField(TEXT("cityTop"))) * 100.f;
	const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
	const auto Str = [](const TArray<TSharedPtr<FJsonValue>>& R, int32 i) { return R.IsValidIndex(i) ? R[i]->AsString() : FString(); };
	if ((*P)->TryGetArrayField(TEXT("walks"), A))
	{
		for (const TSharedPtr<FJsonValue>& V : *A)
		{
			FWalk& Wk = Walks.AddDefaulted_GetRef();
			Wk.bClosed = V->AsObject()->GetBoolField(TEXT("closed"));
			for (const TSharedPtr<FJsonValue>& Pt : V->AsObject()->GetArrayField(TEXT("pts"))) Wk.Pts.Add(FVector(At(Pt->AsArray(), 0), At(Pt->AsArray(), 1), Z));
		}
	}
	// walkers [walk, start, dir, name, sex, face, build, outfit]
	if ((*P)->TryGetArrayField(TEXT("walkers"), A))
	{
		for (const TSharedPtr<FJsonValue>& V : *A)
		{
			const TArray<TSharedPtr<FJsonValue>>& R = V->AsArray();
			const int32 Wi = int32(At(R, 0));
			if (!Walks.IsValidIndex(Wi) || Walks[Wi].Pts.Num() < 2) continue;
			FPerson& Pn = People.AddDefaulted_GetRef();
			Pn.Kind = 0; Pn.Role = TEXT("townsfolk"); Pn.Walk = Wi;
			Pn.Point = FMath::Clamp(int32(At(R, 1)), 0, Walks[Wi].Pts.Num() - 1); Pn.Dir = At(R, 2) < 0.f ? -1 : 1;
			Pn.Name = Str(R, 3); Pn.Sex = FName(*Str(R, 4)); Pn.Face = int32(At(R, 5)); Pn.Build = int32(At(R, 6)); Pn.Outfit = FName(*Str(R, 7));
			Pn.Id = FString::Printf(TEXT("hm_walker_%d"), People.Num() - 1);
		}
	}
	// sellers [x, y, z, yaw, table, name, sex, face, build, outfit]; standers [x, y, z, yaw, role, name, sex, face, build, outfit]
	for (const TCHAR* Field : { TEXT("sellers"), TEXT("standers") })
	{
		if (!(*P)->TryGetArrayField(Field, A)) continue;
		const bool bSeller = FCString::Strcmp(Field, TEXT("sellers")) == 0;
		int32 Count = 0;
		for (const TSharedPtr<FJsonValue>& V : *A)
		{
			const TArray<TSharedPtr<FJsonValue>>& R = V->AsArray();
			FPerson& Pn = People.AddDefaulted_GetRef();
			Pn.Kind = bSeller ? 1 : 2;
			Pn.At = FVector(At(R, 0), At(R, 1), At(R, 2));
			Pn.Yaw = At(R, 3);
			if (bSeller) { Pn.Role = TEXT("seller"); Pn.Table = FName(*Str(R, 4)); }
			else Pn.Role = FName(*Str(R, 4));
			Pn.Name = Str(R, 5); Pn.Sex = FName(*Str(R, 6)); Pn.Face = int32(At(R, 7)); Pn.Build = int32(At(R, 8)); Pn.Outfit = FName(*Str(R, 9));
			// Sellers by their stall's number (hm_seller_0 is the first stall's), the rest by their place in the list.
			Pn.Id = bSeller ? FString::Printf(TEXT("hm_seller_%d"), Count) : FString::Printf(TEXT("hm_%s_%d"), *Pn.Role.ToString(), Count);
			++Count;
		}
	}
	UE_LOG(LogWildreach, Log, TEXT("ROUND Hearthmoot's people: %d (%d walks)"), People.Num(), Walks.Num());
}

void AWRRoundIsland::StepPeople(float DeltaSeconds)
{
	if (GetNetMode() == NM_Client || People.Num() == 0) return;
	const FWRTuning& T = FWRTuning::Get();
	UWorld* World = GetWorld();
	// Out while anyone is within reach of the city (roundIsland.peopleRange cm from its middle); in after peopleLinger s alone.
	bool bNear = false;
	const float Range = T.Num(TEXT("roundIsland.peopleRange"), 90000.f);
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APawn* Pw = It->Get() ? It->Get()->GetPawn() : nullptr;
		if (Pw && FVector2D(Pw->GetActorLocation()).Size() < Range) { bNear = true; break; }
	}
	AloneFor = bNear ? 0.f : AloneFor + DeltaSeconds;
	if (bNear) bPeopleOut = true;
	else if (bPeopleOut && AloneFor > T.Num(TEXT("roundIsland.peopleLinger"), 30.f))
	{
		bPeopleOut = false;
		for (FPerson& Pn : People) if (AWRWorldNpc* N = Pn.Npc.Get()) N->Destroy();
		UE_LOG(LogWildreach, Log, TEXT("ROUND Hearthmoot's people in for the night (nobody near)"));
	}
	if (!bPeopleOut) return;
	int32 Made = 0, Out = 0;
	const int32 PerTick = int32(T.Num(TEXT("roundIsland.peoplePerTick"), 8.f));
	for (int32 i = 0; i < People.Num(); ++i)
	{
		FPerson& Pn = People[i];
		AWRWorldNpc* N = Pn.Npc.Get();
		if (!N && Made < PerTick)
		{
			++Made;
			FVector Where = Pn.At;
			float Yaw = Pn.Yaw;
			if (Pn.Kind == 0)
			{
				const FWalk& Wk = Walks[Pn.Walk];
				Where = Wk.Pts[Pn.Point];
				const int32 Next = FMath::Clamp(Pn.Point + Pn.Dir, 0, Wk.Pts.Num() - 1);
				Yaw = (Wk.Pts[Next] - Where).Rotation().Yaw;
			}
			const FTransform Xf(FRotator(0.f, Yaw, 0.f), Where + FVector(0.f, 0.f, 100.f));
			N = World->SpawnActorDeferred<AWRWorldNpc>(AWRWorldNpc::StaticClass(), Xf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
			if (!N) continue;
			N->NpcRole = Pn.Role;
			N->NpcId = FName(*Pn.Id);
			N->NpcName = Pn.Name;
			N->TradeTable = Pn.Table;
			N->bTrading = Pn.Kind == 1;
			// What they wear: everyday clothes (none), a set's body, hands and legs, or the watch's iron with its helm.
			FName Armor[4], Elements[4];
			const FString O = Pn.Outfit.ToString();
			if (O == TEXT("iron")) { Armor[0] = TEXT("iron_head"); Armor[1] = TEXT("iron_armor"); Armor[2] = TEXT("iron_hands"); Armor[3] = TEXT("iron_legs"); }
			else if (!O.IsEmpty() && O != TEXT("plain") && O != TEXT("None"))
			{
				// "set" or "set+" (with its hood).
				const FString Set = O.Replace(TEXT("+"), TEXT(""));
				if (O.EndsWith(TEXT("+"))) Armor[0] = FName(*(Set + TEXT("_head")));
				Armor[1] = FName(*(Set + TEXT("_armor"))); Armor[2] = FName(*(Set + TEXT("_hands"))); Armor[3] = FName(*(Set + TEXT("_legs")));
			}
			N->SetLook(Pn.Sex, Pn.Face, Pn.Build, Armor, Elements);
			N->FinishSpawning(Xf);
			Pn.Npc = N;
		}
		if (!N) continue;
		++Out;
		if (Pn.Kind != 0) continue;
		// A walker: on to the next point when this one is reached; an open walk turns back at its ends.
		const FWalk& Wk = Walks[Pn.Walk];
		if (FVector::Dist2D(N->GetActorLocation(), Wk.Pts[Pn.Point]) < 260.f)
		{
			int32 Next = Pn.Point + Pn.Dir;
			if (Wk.bClosed) Next = (Next + Wk.Pts.Num()) % Wk.Pts.Num();
			else if (Next < 0 || Next >= Wk.Pts.Num()) { Pn.Dir = -Pn.Dir; Next = FMath::Clamp(Pn.Point + Pn.Dir, 0, Wk.Pts.Num() - 1); }
			Pn.Point = Next;
		}
		N->WalkTo = Wk.Pts[Pn.Point];
		N->bWalking = true;
	}
	static int32 LastOut = -1;
	if (Out != LastOut && (Out == People.Num() || Out == 0)) { UE_LOG(LogWildreach, Log, TEXT("ROUND Hearthmoot's people out: %d"), Out); LastOut = Out; }
}

void AWRRoundIsland::BuildPlants(const TSharedPtr<FJsonObject>& J)
{
	using namespace WRRoundIslandImpl;
	const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
	if (!J.IsValid() || !J->TryGetArrayField(TEXT("plants"), Rows) || GetNetMode() == NM_DedicatedServer) return;
	// Each kind's meshes: Electric Dreams' hornbeams and elderberries where the kit is installed (the Ancient forest's),
	// else the island's own birch and the shrubs pack.
	const auto Load = [](const FString& Path) { return LoadObject<UStaticMesh>(nullptr, *Path); };
	TArray<UStaticMesh*> Kinds[4];
	for (int32 i = 1; i <= 8; ++i) if (UStaticMesh* M = Load(FString::Printf(TEXT("/Game/Megascans/3D_Plants/EuropeanHornbeam/Geometry/SimpleWind/SM_EuropeanHornbeam_Forest_%02d.SM_EuropeanHornbeam_Forest_%02d"), i, i))) Kinds[0].Add(M);
	for (int32 i = 1; i <= 6; ++i) if (UStaticMesh* M = Load(FString::Printf(TEXT("/Game/Megascans/3D_Plants/EuropeanHornbeam/Geometry/SimpleWind/SM_EuropeanHornbeam_Sapling_%02d.SM_EuropeanHornbeam_Sapling_%02d"), i, i))) Kinds[1].Add(M);
	for (const int32 i : { 1, 2, 3, 4, 5, 6, 10, 11, 12, 13 }) if (UStaticMesh* M = Load(FString::Printf(TEXT("/Game/Megascans/3D_Plants/Elderberry/SM_Elderberry_%02d.SM_Elderberry_%02d"), i, i))) Kinds[2].Add(M);
	// Kind 3, reeds in the lake's shallows: the MW pack's grass clumps drawn tall (kept on its own, tinted reed green).
	for (const TCHAR* C : { TEXT("A"), TEXT("B"), TEXT("C"), TEXT("D") }) if (UStaticMesh* M = Load(FString::Printf(TEXT("/Game/MWLandscapeAutoMaterial/Meshes/Plants/SM_MWAM_Grass%s.SM_MWAM_Grass%s"), C, C))) Kinds[3].Add(M);
	float FallbackScale[4] = { 1.f, 1.f, 1.f, 1.f };
	if (Kinds[0].Num() == 0) { if (UStaticMesh* M = Load(TEXT("/Game/Props/BirchA/birch_a_textured/StaticMeshes/birch_a_textured.birch_a_textured"))) Kinds[0].Add(M); }
	if (Kinds[1].Num() == 0) { Kinds[1] = Kinds[0]; FallbackScale[1] = 0.25f; }
	if (Kinds[2].Num() == 0) { if (UStaticMesh* M = Load(TEXT("/Game/GV_FreeShrubsPack/Meshes/Shrubs/Wind/Shrub_A/GV_Vol7_Shrub_A_full_type1.GV_Vol7_Shrub_A_full_type1"))) Kinds[2].Add(M); }
	const FWRTuning& T = FWRTuning::Get();
	const float Cull[4] = { T.Num(TEXT("roundIsland.treeCull"), 350000.f), T.Num(TEXT("roundIsland.saplingCull"), 120000.f), T.Num(TEXT("roundIsland.shrubCull"), 90000.f), T.Num(TEXT("roundIsland.reedCull"), 60000.f) };
	TMap<UStaticMesh*, UHierarchicalInstancedStaticMeshComponent*> Parts;
	TMap<UStaticMesh*, TArray<FTransform>> Xf;
	TMap<UStaticMesh*, int32> KindOf;
	for (const TSharedPtr<FJsonValue>& V : *Rows)
	{
		const TArray<TSharedPtr<FJsonValue>>& R = V->AsArray();
		const int32 Kind = FMath::Clamp(int32(At(R, 0)), 0, 3);
		if (Kinds[Kind].Num() == 0) continue;
		UStaticMesh* M = Kinds[Kind][int32(At(R, 1)) % Kinds[Kind].Num()];
		const float Sc = At(R, 6) * FallbackScale[Kind];
		Xf.FindOrAdd(M).Emplace(FRotator(0.f, At(R, 5), 0.f), FVector(At(R, 2), At(R, 3), At(R, 4)), Kind == 3 ? FVector(Sc * 0.8f, Sc * 0.8f, Sc * 3.2f) : FVector(Sc));
		KindOf.Add(M, Kind);
	}
	int32 Count = 0;
	for (TPair<UStaticMesh*, TArray<FTransform>>& P : Xf)
	{
		UHierarchicalInstancedStaticMeshComponent* H = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
		H->SetStaticMesh(P.Key);
		H->SetupAttachment(RootComponent);
		H->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		H->SetCanEverAffectNavigation(false);
		const int32 Kind = KindOf.FindRef(P.Key);
		H->SetCullDistances(0, int32(Cull[Kind]));
		H->SetCastShadow(Kind != 2 || T.Num(TEXT("roundIsland.shrubShadows"), 1.f) > 0.f);
		if (Kind == 3)
		{
			if (UMaterialInterface* Gm = P.Key->GetMaterial(0))
			{
				UMaterialInstanceDynamic* Rd = UMaterialInstanceDynamic::Create(Gm, this);
				Rd->SetVectorParameterValue(TEXT("MW_BaseColorCorrection"), FLinearColor(0.1f, 0.13f, 0.045f));
				H->SetMaterial(0, Rd);
			}
		}
		// The leaves a little brighter and letting more light through (11-22: in the meadow's sun every canopy read
		// near-black). Megascans' foliage master: its leaves' albedo tint and subsurface strength.
		for (int32 Slot = 0; Slot < P.Key->GetStaticMaterials().Num(); ++Slot)
		{
			UMaterialInterface* Mi = P.Key->GetMaterial(Slot);
			if (!Mi || !Mi->GetPathName().Contains(TEXT("TwoSided"))) continue;
			UMaterialInstanceDynamic* L = UMaterialInstanceDynamic::Create(Mi, this);
			const float B = T.Num(TEXT("roundIsland.leafBright"), 1.45f);
			L->SetVectorParameterValue(TEXT("Albedo Tint Leaves"), FLinearColor(B, B, B * 0.92f));
			L->SetScalarParameterValue(TEXT("LightInfluence Subsurface Strength"), T.Num(TEXT("roundIsland.leafSubsurface"), 0.55f));
			L->SetScalarParameterValue(TEXT("Specular Leaves"), T.Num(TEXT("roundIsland.leafSpecular"), 0.8f));   // (the pack's 1.8: a sky-blue sheen on the crowns)
			H->SetMaterial(Slot, L);
		}
		H->RegisterComponent();
		H->AddInstances(P.Value, false, true, false);
		Count += P.Value.Num();
	}
	UE_LOG(LogWildreach, Log, TEXT("ROUND plants: %d in %d meshes (trees %d kinds, saplings %d, shrubs %d)"), Count, Xf.Num(), Kinds[0].Num(), Kinds[1].Num(), Kinds[2].Num());
}

void AWRRoundIsland::BuildSafeZone()
{
	// The meadow is the Commons (Raven's answers: fully safe, nothing owned): one safe zone over it, from the server.
	if (GetNetMode() == NM_Client) return;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AWRSafeZone* Z = GetWorld()->SpawnActor<AWRSafeZone>(AWRSafeZone::StaticClass(), FTransform(FVector(0.f, 0.f, 4100.f)), P))
	{
		Z->Radius = FWRTuning::Get().Num(TEXT("roundIsland.safeRadius"), 130000.f);
		UE_LOG(LogWildreach, Log, TEXT("ROUND the meadow is safe: %.0f m round Hearthmoot"), Z->Radius / 100.f);
	}
}

void AWRRoundIsland::StepCover()
{
	// Low plants in 24 m cells round the view (roundIsland.coverCell / coverRange / coverPerCell), on the meadow and the
	// yards (zone letters M, Y, C), and out in the lands on their grassy grounds (the steppe, the cinder grass, the thaw,
	// the kipuka): grass and now and then a clump of wildflowers where the ground is plain (no road,
	// sand or bed, never in the lake), and in the fields their crop (roundIsland.cropPerCell more tries there).
	using namespace WRRoundIslandImpl;
	if (!BladeMesh || !BladeMat) return;
	const FWRLandDef* D = MapLand();
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!D || !D->bHeightfield || !PC || !PC->PlayerCameraManager) return;
	const FWRTuning& T = FWRTuning::Get();
	const float Cell = T.Num(TEXT("roundIsland.coverCell"), 24.f), Range = T.Num(TEXT("roundIsland.coverRange"), 75.f);
	const int32 PerCell = int32(T.Num(TEXT("roundIsland.coverPerCell"), 240.f));
	const FVector2D View = D->ToMap(PC->PlayerCameraManager->GetCameraLocation());
	const float ViewZ = PC->PlayerCameraManager->GetCameraLocation().Z / 100.f;
	TSet<FIntPoint> Want;
	// High above (a camera over the meadow) the low plants wouldn't show: none.
	if (ViewZ - D->Height(View) < T.Num(TEXT("roundIsland.coverMaxHeight"), 60.f))
	{
		const int32 C0x = FMath::FloorToInt((View.X - Range) / Cell), C1x = FMath::FloorToInt((View.X + Range) / Cell);
		const int32 C0y = FMath::FloorToInt((View.Y - Range) / Cell), C1y = FMath::FloorToInt((View.Y + Range) / Cell);
		for (int32 y = C0y; y <= C1y; ++y) for (int32 x = C0x; x <= C1x; ++x)
		{
			if (FVector2D::Distance(View, (FVector2D(x, y) + FVector2D(0.5f, 0.5f)) * Cell) < Range + Cell * 0.71f) Want.Add(FIntPoint(x, y));
		}
	}
	for (auto It = CoverCells.CreateIterator(); It; ++It)
	{
		if (Want.Contains(It.Key())) continue;
		for (UInstancedStaticMeshComponent* C : It.Value()) if (C) C->DestroyComponent();
		It.RemoveCurrent();
	}
	int32 Made = 0;
	for (const FIntPoint& C : Want)
	{
		if (CoverCells.Contains(C) || Made >= 8) continue;
		++Made;
		TArray<TObjectPtr<UInstancedStaticMeshComponent>>& Parts = CoverCells.Add(C);
		FRandomStream Rng(HashCombine(GetTypeHash(C.X * 92821), GetTypeHash(C.Y * 68917)));
		TArray<FTransform> Xf, Xd;
		TArray<FLinearColor> Col, ColD;
		// The crops' clumps by mesh (CropMeshes' index) and their colours.
		TMap<int32, TArray<FTransform>> CropXf;
		TMap<int32, TArray<FLinearColor>> CropCol;
		// Real grass clumps by grass (0 meadow, 1-4 the wild grasses as Wild + 1) and clump mesh.
		TMap<int32, TArray<FTransform>> Clump;
		const bool bClumps = GrassMeshes.Num() == 4 && GrassMats.Num() == 5;
		const int32 ClumpsPerTuft = int32(T.Num(TEXT("roundIsland.clumpsPerTuft"), 3.f));
		const auto AddClumps = [&](int32 Kind, const FVector& Root, const FVector2D& Scale, float Spread)
		{
			for (int32 k = 0; k < ClumpsPerTuft; ++k)
			{
				const FVector2D Off = FVector2D(Rng.FRandRange(-Spread, Spread), Rng.FRandRange(-Spread, Spread));
				const FVector2D Mp = D->ToMap(Root) + Off / 100.f;
				const FVector At = D->ToWorld(Mp, D->Height(Mp) - 0.03f);
				const float S = Rng.FRandRange(Scale.X, Scale.Y);
				Clump.FindOrAdd(Kind * 4 + Rng.RandHelper(4)).Emplace(FRotator(Rng.FRandRange(-4.f, 4.f), Rng.FRand() * 360.f, Rng.FRandRange(-4.f, 4.f)), At, FVector(S, S, S * Rng.FRandRange(0.85f, 1.2f)));
			}
		};
		const float BladeW = T.Num(TEXT("roundIsland.grassBladeWidth"), 2.2f), BladeT = 0.8f;
		const float EdgeJitter = T.Num(TEXT("roundIsland.coverEdgeJitter"), 9.f);   // m
		const FVector2D BladeH(T.Num(TEXT("roundIsland.grassMin"), 20.f), T.Num(TEXT("roundIsland.grassMax"), 50.f));
		const int32 CropPerCell = int32(T.Num(TEXT("roundIsland.cropPerCell"), 480.f));
		const float FlowerChance = T.Num(TEXT("roundIsland.flowerChance"), 0.09f);
		// Wildflower colours (linear): white, buttercup yellow, clover purple, cornflower blue, campion pink.
		static const FLinearColor Petal[5] = { { 0.78f, 0.78f, 0.72f }, { 0.78f, 0.52f, 0.04f }, { 0.30f, 0.12f, 0.48f }, { 0.14f, 0.24f, 0.66f }, { 0.74f, 0.26f, 0.42f } };
		for (int32 n = 0; n < PerCell + CropPerCell; ++n)
		{
			const FVector2D M = (FVector2D(C) + FVector2D(Rng.FRand(), Rng.FRand())) * Cell;
			const int32 I = FMath::RoundToInt((M.X - D->HfOrigin.X) / D->HfStep), J = FMath::RoundToInt((M.Y - D->HfOrigin.Y) / D->HfStep);
			const uint8 Surf = D->HfSurfaceAt(I, J);
			// Which grass grows here is asked a few metres off, a different way for each tuft (round 10: the meadow's grass
			// stopped at the zone grid's 16 m squares and the lands' at their 4 m samples, in staircases): where two meet
			// they mix over a band. Not off a line's samples (a road, a field), which keep their own edges.
			const bool bArea = Surf == 0 || D->IsSoftSurface(Surf);
			const uint32 Hj = HashCombineFast(GetTypeHash(M.X), GetTypeHash(M.Y));
			const FVector2D Mj = M + FVector2D(float(Hj & 0xffffu) / 65535.f - 0.5f, float(Hj >> 16) / 65535.f - 0.5f) * (2.f * EdgeJitter);
			const TCHAR L = D->GridLetter(Mj);
			const bool bMeadow = L == TEXT('M') || L == TEXT('Y') || L == TEXT('C');
			const uint8 SurfJ = bArea ? D->HfSurfaceAt(FMath::RoundToInt((Mj.X - D->HfOrigin.X) / D->HfStep), FMath::RoundToInt((Mj.Y - D->HfOrigin.Y) / D->HfStep)) : Surf;
			// Out in the lands, the grassy grounds grow their own (round_ground.mjs SURF): 50 the Mammoth Steppe's dry
			// grass, 35 the Cinder Terraces' sparse grass, 44 the Thaw's sedge, 36 the kipuka's green.
			// (A land's own grassy ground grows its grass wherever it lies: the zone grid's meadow letters reach up to 60 m
			// over the meadow's edge in 16 m squares, and their meadow grass cut into the Thaw's sedge in steps.)
			int32 WildJ = SurfJ == 50 ? 0 : SurfJ == 35 ? 1 : SurfJ == 44 ? 2 : SurfJ == 36 ? 3 : -2;
			// (round 14) the Thaw's and the Steppe's own zone ground (the band along the meadow's edge, round_ground.mjs)
			// grows their grass too; it would have been a bare strip
			if (WildJ == -2 && SurfJ == 0) WildJ = L == TEXT('l') ? 2 : L == TEXT('n') ? 0 : -2;
			const int32 Wild = WildJ >= 0 ? WildJ : bMeadow ? -1 : -2;
			if (Wild == -2) continue;
			if (Wild >= 0)
			{
				static const float Density[4] = { 1.f, 0.45f, 0.55f, 0.9f };
				static const FVector2D WildH[4] = { { 28.f, 64.f }, { 14.f, 34.f }, { 8.f, 24.f }, { 20.f, 48.f } };
				// Linear colours: the steppe gold and straw with a little grey-green; the cinder grass green and burnt brown;
				// the thaw's sedge yellow-green and russet; the kipuka green.
				static const FLinearColor WildCol[4][3] = {
					{ { 0.30f, 0.21f, 0.07f }, { 0.24f, 0.20f, 0.09f }, { 0.12f, 0.13f, 0.06f } },
					{ { 0.06f, 0.11f, 0.03f }, { 0.14f, 0.09f, 0.04f }, { 0.09f, 0.12f, 0.04f } },
					{ { 0.13f, 0.15f, 0.04f }, { 0.22f, 0.08f, 0.03f }, { 0.05f, 0.12f, 0.03f } },
					{ { 0.05f, 0.15f, 0.03f }, { 0.04f, 0.10f, 0.025f }, { 0.08f, 0.16f, 0.04f } } };
				if (n >= int32(PerCell * Density[Wild])) continue;
				const FVector Root = D->ToWorld(M, D->Height(M) - 0.02f);
				if (bClumps)
				{
					static const FVector2D WildScale[4] = { { 0.65f, 1.25f }, { 0.35f, 0.7f }, { 0.25f, 0.5f }, { 0.5f, 1.f } };
					AddClumps(Wild + 1, Root, WildScale[Wild], 60.f);
					continue;
				}
				const int32 Blades = Wild == 2 ? 6 + Rng.RandHelper(5) : 8 + Rng.RandHelper(7);
				const FLinearColor Tint = WildCol[Wild][Rng.FRand() < 0.6f ? 0 : Rng.FRand() < 0.6f ? 1 : 2];
				for (int32 b = 0; b < Blades; ++b)
				{
					const float H = Rng.FRandRange(WildH[Wild].X, WildH[Wild].Y), Lean = Rng.FRandRange(6.f, Wild == 0 ? 36.f : 28.f);
					const FRotator Rot(Lean, Rng.FRand() * 360.f, 0.f);
					const FVector Off(Rng.FRandRange(-7.f, 7.f), Rng.FRandRange(-7.f, 7.f), 0.f);
					Xf.Emplace(Rot, Root + Off + Rot.RotateVector(FVector(0.f, 0.f, H * 0.5f)), FVector(BladeW * (Wild == 0 ? 0.8f : 1.f), BladeT, H) / 100.f);
					Col.Add(Tint * Rng.FRandRange(0.85f, 1.15f));
				}
				continue;
			}
			bool bIndoors = false;
			for (const FFloor& Fl : Floors)
			{
				const FVector2D Rel = (M - Fl.C).GetRotated(-Fl.Yaw);
				if (FMath::Abs(Rel.X) < Fl.Half.X + 0.4f && FMath::Abs(Rel.Y) < Fl.Half.Y + 0.4f) { bIndoors = true; break; }
			}
			if (bIndoors) continue;
			// The fields' crops (Tools/terrain/round_ground.mjs SURF): 14/15 wheat, 16/17 barley, 18 greens, 22/23 fallow;
			// 19 (greens' bare rows) and 20/21 (ploughed) stay bare soil.
			const bool bCrop = Surf == 14 || Surf == 15 || Surf == 16 || Surf == 17 || Surf == 18 || Surf == 22 || Surf == 23;
			if (n >= PerCell && !bCrop) continue;
			// (58: a road's verge, round 9: grass thinner there, trodden)
			if (!bCrop && Surf != 58 && !bArea) continue;
			if (Surf == 58 && n >= PerCell * 0.4f) continue;
			// (round 14: 2, the lake's and the stream's bank, mud and trodden grass: the meadow's grass grew over it to the
			// water, and the shore read as a lawn running into the lake; a few tufts there)
			if (Surf == 2 && n >= PerCell * 0.2f) continue;
			const FVector Root = D->ToWorld(M, D->Height(M) - 0.02f);
			if (bCrop && CropMeshes.Num() == 6)
			{
				// (round 8) A clump of the crop itself: wheat (~50 stalks with ears, 0.9 m across), barley nodding, a
				// cabbage, every other try (a clump covers what eight blades didn't); fallow is the meadow's grass grown
				// rough and long. Golden wheat, straw-green barley, blue-green cabbages, each a shade of its own.
				const bool bWheat = Surf <= 15, bBarley = Surf == 16 || Surf == 17, bGreens = Surf == 18;
				if (!bWheat && !bBarley && !bGreens)
				{
					if (bClumps && (n & 1)) AddClumps(0, Root, FVector2D(0.85f, 1.35f), 60.f);
					continue;
				}
				if (n & 1) continue;
				const int32 Mi = (bWheat ? 0 : bBarley ? 2 : 4) + Rng.RandHelper(2);
				const float Sc = bGreens ? Rng.FRandRange(0.8f, 1.15f) : Rng.FRandRange(0.9f, 1.25f);
				// (ripe: the thin stalks read dark brown in their own shade at 0.44, 0.31, 0.09)
				const FLinearColor Base = bWheat ? FLinearColor(0.66f, 0.47f, 0.15f) : bBarley ? FLinearColor(0.50f, 0.47f, 0.22f) : FLinearColor(0.10f, 0.19f, 0.09f);
				CropXf.FindOrAdd(Mi).Emplace(FRotator(Rng.FRandRange(-3.f, 3.f), Rng.FRand() * 360.f, Rng.FRandRange(-3.f, 3.f)), Root, FVector(Sc, Sc, Sc * Rng.FRandRange(0.9f, 1.1f)));
				CropCol.FindOrAdd(Mi).Add(Base * Rng.FRandRange(0.82f, 1.15f));
				continue;
			}
			if (bCrop)
			{
				// A crop tuft: wheat and barley tall and gold with their ears, greens low and leafy, fallow rough grass.
				const bool bWheat = Surf <= 15, bBarley = Surf == 16 || Surf == 17, bGreens = Surf == 18;
				const int32 Stalks = bGreens ? 5 + Rng.RandHelper(3) : 8 + Rng.RandHelper(5);
				const FLinearColor Base = bWheat ? FLinearColor(0.38f, 0.26f, 0.065f) : bBarley ? FLinearColor(0.30f, 0.30f, 0.10f)
					: bGreens ? FLinearColor(0.035f, 0.12f, 0.025f) : FLinearColor(0.12f, 0.15f, 0.04f);
				for (int32 b = 0; b < Stalks; ++b)
				{
					const float H = bGreens ? Rng.FRandRange(14.f, 26.f) : bWheat ? Rng.FRandRange(68.f, 92.f) : bBarley ? Rng.FRandRange(58.f, 78.f) : Rng.FRandRange(28.f, 55.f);
					const float Lean = bGreens ? Rng.FRandRange(30.f, 60.f) : Rng.FRandRange(0.f, 12.f);
					const FRotator Rot(Lean, Rng.FRand() * 360.f, 0.f);
					const FVector Off(Rng.FRandRange(-9.f, 9.f), Rng.FRandRange(-9.f, 9.f), 0.f);
					const float W = bGreens ? 9.f : 1.3f;
					Xf.Emplace(Rot, Root + Off + Rot.RotateVector(FVector(0.f, 0.f, H * 0.5f)), FVector(W, BladeT, H) / 100.f);
					Col.Add(Base * Rng.FRandRange(0.85f, 1.15f));
					if (bWheat || bBarley)
					{
						// The ear: a little head at the top, barley's nodding over.
						const FRotator Ear(Lean + (bBarley ? 40.f : 4.f), Rot.Yaw, 0.f);
						Xd.Emplace(Ear, Root + Off + Rot.RotateVector(FVector(0.f, 0.f, H)) + Ear.RotateVector(FVector(0.f, 0.f, 4.f)), FVector(2.4f, 2.2f, 9.f) / 100.f);
						ColD.Add(Base * 1.12f);
					}
				}
				continue;
			}
			if (L != TEXT('C') && Rng.FRand() < FlowerChance)
			{
				// A clump of wildflowers: a few thin stems, each with its head, one colour to the clump.
				const FLinearColor P = Petal[Rng.RandHelper(5)];
				const int32 Stems = 3 + Rng.RandHelper(5);
				for (int32 b = 0; b < Stems; ++b)
				{
					const float H = Rng.FRandRange(16.f, 38.f);
					const FRotator Rot(Rng.FRandRange(0.f, 18.f), Rng.FRand() * 360.f, 0.f);
					const FVector Off(Rng.FRandRange(-14.f, 14.f), Rng.FRandRange(-14.f, 14.f), 0.f);
					Xf.Emplace(Rot, Root + Off + Rot.RotateVector(FVector(0.f, 0.f, H * 0.5f)), FVector(1.4f, BladeT, H) / 100.f);
					Col.Add(FLinearColor(0.05f, 0.14f, 0.03f));
					// (a flat round head: a cube read as a sugar lump)
					const float Hd = Rng.FRandRange(4.f, 7.f);
					Xd.Emplace(FRotator(Rng.FRandRange(-25.f, 25.f), Rng.FRand() * 360.f, 0.f), Root + Off + Rot.RotateVector(FVector(0.f, 0.f, H)), FVector(Hd, Hd, 1.2f) / 100.f);
					ColD.Add(P * Rng.FRandRange(0.9f, 1.1f));
				}
				continue;
			}
			// A tuft: real grass clumps round the spot (with the pack), else blades fanned out from one root, leaning away
			// from it, mostly green, now and then a dry one.
			if (bClumps)
			{
				AddClumps(0, Root, FVector2D(T.Num(TEXT("roundIsland.meadowGrassMin"), 0.45f), T.Num(TEXT("roundIsland.meadowGrassMax"), 0.95f)), 70.f);
				continue;
			}
			const int32 Blades = 9 + Rng.RandHelper(7);
			const FLinearColor Green(Rng.FRandRange(0.045f, 0.09f), Rng.FRandRange(0.15f, 0.24f), Rng.FRandRange(0.025f, 0.05f));
			for (int32 b = 0; b < Blades; ++b)
			{
				const float H = Rng.FRandRange(BladeH.X, BladeH.Y), Yaw = Rng.FRand() * 360.f, Lean = Rng.FRandRange(6.f, 30.f);
				const FRotator Rot(Lean, Yaw, 0.f);
				const FVector Off(Rng.FRandRange(-6.f, 6.f), Rng.FRandRange(-6.f, 6.f), 0.f);
				Xf.Emplace(Rot, Root + Off + Rot.RotateVector(FVector(0.f, 0.f, H * 0.5f)), FVector(BladeW, BladeT, H) / 100.f);
				Col.Add(Rng.FRand() < 0.14f ? FLinearColor(0.2f, 0.19f, 0.07f) : Green * Rng.FRandRange(0.85f, 1.2f));
			}
		}
		if (Xf.Num())
		{
			UInstancedStaticMeshComponent* P = NewObject<UInstancedStaticMeshComponent>(this);
			P->SetStaticMesh(BladeMesh);
			P->SetMaterial(0, BladeMat);
			P->SetupAttachment(RootComponent);
			P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			P->SetCanEverAffectNavigation(false);
			P->SetCastShadow(false);
			P->SetCullDistances(0, int32((Range + Cell) * 100.f));
			P->SetNumCustomDataFloats(10);
			P->RegisterComponent();
			P->AddInstances(Xf, false, false, false);
			for (int32 i = 0; i < Xf.Num(); ++i)
			{
				// M_BuildTinted: shade, grain axis, brightness, colour, metallic, roughness, glow, pattern (smooth).
				const float Data[10] = { 0.5f, 2.f, 1.f, Col[i].R, Col[i].G, Col[i].B, 0.f, 0.9f, 0.f, 3.f };
				P->SetCustomData(i, Data, i == Xf.Num() - 1);
			}
			Parts.Add(P);
		}
		if (Xd.Num() && DiscMesh)
		{
			UInstancedStaticMeshComponent* P = NewObject<UInstancedStaticMeshComponent>(this);
			P->SetStaticMesh(DiscMesh);
			P->SetMaterial(0, BladeMat);
			P->SetupAttachment(RootComponent);
			P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			P->SetCanEverAffectNavigation(false);
			P->SetCastShadow(false);
			P->SetCullDistances(0, int32((Range + Cell) * 100.f));
			P->SetNumCustomDataFloats(10);
			P->RegisterComponent();
			P->AddInstances(Xd, false, false, false);
			for (int32 i = 0; i < Xd.Num(); ++i)
			{
				const float Data[10] = { 0.5f, 2.f, 1.f, ColD[i].R, ColD[i].G, ColD[i].B, 0.f, 0.8f, 0.f, 3.f };
				P->SetCustomData(i, Data, i == Xd.Num() - 1);
			}
			Parts.Add(P);
		}
		for (const TPair<int32, TArray<FTransform>>& G : CropXf)
		{
			UInstancedStaticMeshComponent* P = NewObject<UInstancedStaticMeshComponent>(this);
			P->SetStaticMesh(CropMeshes[G.Key]);
			P->SetMaterial(0, BladeMat);
			P->SetupAttachment(RootComponent);
			P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			P->SetCanEverAffectNavigation(false);
			P->SetCastShadow(true);
			P->SetCullDistances(0, int32((Range + Cell) * 100.f));
			P->SetNumCustomDataFloats(10);
			P->RegisterComponent();
			P->AddInstances(G.Value, false, false, false);
			const TArray<FLinearColor>& Cc = CropCol.FindChecked(G.Key);
			for (int32 i = 0; i < G.Value.Num(); ++i)
			{
				// M_BuildTinted: shade, grain axis (up), brightness, colour, metallic, roughness, glow, pattern (smooth).
				const float Data[10] = { 0.5f, 2.f, 1.f, Cc[i].R, Cc[i].G, Cc[i].B, 0.f, 0.85f, 0.f, 3.f };
				P->SetCustomData(i, Data, i == G.Value.Num() - 1);
			}
			Parts.Add(P);
		}
		for (const TPair<int32, TArray<FTransform>>& G : Clump)
		{
			UInstancedStaticMeshComponent* P = NewObject<UInstancedStaticMeshComponent>(this);
			P->SetStaticMesh(GrassMeshes[G.Key % 4]);
			P->SetMaterial(0, GrassMats[G.Key / 4]);
			P->SetupAttachment(RootComponent);
			P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			P->SetCanEverAffectNavigation(false);
			P->SetCastShadow(true);
			P->bCastDynamicShadow = true;
			P->SetCullDistances(0, int32((Range + Cell) * 100.f));
			P->RegisterComponent();
			P->AddInstances(G.Value, false, false, false);
			Parts.Add(P);
		}
	}
}

void AWRRoundIsland::BuildCamps()
{
	const FWRLandDef* D = WRRoundIslandImpl::MapLand();
	const TSharedPtr<FJsonObject> Top = D ? D->Section(TEXT("camps")) : nullptr;
	const TArray<TSharedPtr<FJsonValue>>* Groups = nullptr;
	if (!Top.IsValid() || !Top->TryGetArrayField(TEXT("groups"), Groups)) return;
	const bool bLook = GetNetMode() != NM_DedicatedServer;
	TArray<FWRLookBlock> Blocks;
	int32 Camps = 0;
	for (const TSharedPtr<FJsonValue>& GV : *Groups)
	{
		const TSharedPtr<FJsonObject> G = GV->AsObject();
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (!G.IsValid() || !G->TryGetArrayField(TEXT("list"), List)) continue;
		FString Tag;
		G->TryGetStringField(TEXT("tag"), Tag);
		const bool bFrost = Tag == TEXT("tundra");
		for (const TSharedPtr<FJsonValue>& RV : *List)
		{
			const TArray<TSharedPtr<FJsonValue>>& Row = RV->AsArray();
			if (Row.Num() < 3) continue;
			const FVector2D M(Row[0]->AsNumber(), Row[1]->AsNumber());
			// The camp's own frame: X inland (its row's yaw looks out to sea), Y to the left.
			const float Yaw = float(Row[2]->AsNumber()) + 180.f;
			const FRotator R0(0.f, Yaw, 0.f);
			FRandomStream Rng(GetTypeHash(FIntPoint(int32(M.X), int32(M.Y))));
			// A row with a floor of its own (a 4th number: WRLand::SpawnCamps) isn't on the land: the waking isle's camp stands
			// on the isle's top; the waking halls under the ground have their own furniture and get none. (12-27: all three
			// had their tents on the land straight above or below.)
			const FWRSkyIsleData::FIsland* Isle = Row.Num() >= 4 ? FWRSkyIsleData::Get().IslandAt(D->ToWorld(M, float(Row[3]->AsNumber())), 300.f, 20000.f, 20000.f) : nullptr;
			if (Row.Num() >= 4 && !Isle) continue;
			const auto Ground = [&](const FVector2D& P)
			{
				FVector W = D->ToWorld(P, Isle ? 0.f : D->Height(P));
				if (Isle) W.Z = Isle->TopZ(W);
				return W;
			};
			const auto At = [&](float X, float Y) { return Ground(M + FVector2D(R0.RotateVector(FVector(X, Y, 0.f)))); };
			// The lowest ground under a footprint (centre C, turned R, half sizes in cm): a long thing set on the ground at its
			// middle stood off it at its low end on any slope (11-22: the tents' hems and the log seat hung in the air).
			const auto Lowest = [&](const FVector& C, const FRotator& R, float HalfX, float HalfY)
			{
				float Z = C.Z;
				for (const float SX : { -1.f, 0.f, 1.f }) for (const float SY : { -1.f, 0.f, 1.f })
				{
					const FVector2D P = D->ToMap(C + R.RotateVector(FVector(SX * HalfX, SY * HalfY, 0.f)));
					Z = FMath::Min(Z, Ground(P).Z);
				}
				return FVector(C.X, C.Y, Z);
			};
			const auto Add = [&](EWRLookMat Mat, EWRLookMesh Mesh, const FVector& Size, const FVector& Centre, const FRotator& Rot, const FLinearColor& Col, float Pattern, float Rough = 0.9f, float Metal = 0.f, float Glow = 0.f)
			{
				FWRLookBlock B;
				B.Mat = Mat;
				B.Mesh = Mesh;
				B.Size = Size;
				B.Centre = Centre;
				B.Rot = Rot;
				B.Color = Col;
				B.Pattern = Pattern;
				B.Rough = Rough;
				B.Metal = Metal;
				B.Glow = Glow;
				B.Tone = Rng.FRand();
				const FVector Long = Mesh == EWRLookMesh::Tent ? FVector::XAxisVector : Mesh != EWRLookMesh::Cube ? FVector::ZAxisVector
					: Size.X >= Size.Y && Size.X >= Size.Z ? FVector::XAxisVector : Size.Y >= Size.Z ? FVector::YAxisVector : FVector::ZAxisVector;
				const FVector Dir = Rot.RotateVector(Long).GetAbs();
				B.Axis = Dir.Z > 0.7f ? 2.f : Dir.X >= Dir.Y ? 0.f : 1.f;
				Blocks.Add(B);
			};
			const auto Solid = [&](const FVector& Centre, const FVector& Half, float BoxYaw)
			{
				UBoxComponent* Box = NewObject<UBoxComponent>(this);
				Box->SetupAttachment(RootComponent);
				Box->SetBoxExtent(Half);
				Box->SetWorldLocationAndRotation(Centre, FRotator(0.f, BoxYaw, 0.f));
				Box->SetCollisionProfileName(TEXT("BlockAll"));
				Box->SetHiddenInGame(true);
				Box->RegisterComponent();
			};
			// (weathered canvas: light canvas read as a flat beige sheet in the sun)
			const FLinearColor Canvas = bFrost ? FLinearColor(0.2f, 0.16f, 0.11f) : FLinearColor(0.18f, 0.15f, 0.11f);
			const FLinearColor Wood(0.12f, 0.08f, 0.05f), Ash(0.04f, 0.035f, 0.03f);
			// The fire: a ring of stones, its ash, logs laid across, burning, a warm light.
			const FVector Fire = At(6.f, 0.f);
			for (int32 k = 0; k < 10; ++k)
			{
				const float A = 360.f * k / 10.f + Rng.FRandRange(-8.f, 8.f);
				const FVector P = Fire + FRotator(0.f, A, 0.f).Vector() * 62.f + FVector(0.f, 0.f, 4.f);
				Add(EWRLookMat::Tinted, EWRLookMesh::Cube, FVector(28.f, 20.f, 16.f) * Rng.FRandRange(0.8f, 1.2f), P, FRotator(Rng.FRandRange(-10.f, 10.f), A, Rng.FRandRange(-10.f, 10.f)), FLinearColor(0.09f, 0.085f, 0.08f), 0.f);
			}
			Add(EWRLookMat::Tinted, EWRLookMesh::Cylinder, FVector(105.f, 105.f, 3.f), Fire + FVector(0.f, 0.f, 1.f), FRotator::ZeroRotator, Ash, 0.f, 0.98f);
			for (int32 k = 0; k < 4; ++k)
			{
				const float A = 45.f * k + Rng.FRandRange(-10.f, 10.f);
				Add(EWRLookMat::Tinted, EWRLookMesh::Cylinder, FVector(13.f, 13.f, 95.f), Fire + FVector(0.f, 0.f, 9.f + 4.f * (k % 2)), FRotator(90.f - 12.f, A, 0.f), Wood * 0.6f, 1.f, 0.95f, 0.f, k < 2 ? 0.25f : 0.f);
			}
			if (bLook)
			{
				USceneComponent* F = NewObject<USceneComponent>(this);
				F->SetupAttachment(RootComponent);
				F->SetWorldLocation(Fire + FVector(0.f, 0.f, 30.f));
				F->RegisterComponent();
				WRFx::Attach(F, TEXT("hearth.fire"), NAME_None, 0.45f);
				UPointLightComponent* L = NewObject<UPointLightComponent>(this);
				L->SetupAttachment(F);
				L->SetRelativeLocation(FVector(0.f, 0.f, 50.f));
				L->SetLightColor(FLinearColor(1.f, 0.55f, 0.25f));
				L->SetIntensity(5000.f);
				L->SetAttenuationRadius(1200.f);
				L->SetCastShadows(false);
				L->RegisterComponent();
			}
			// Tents either side of the fire (clear of the way inland to the stations): canvas ridge tents (SM_TentRidge_A:
			// sagging panels, the hem tucked into the ground, the doorway open toward the fire), a pole at each end of the
			// ridge, guy ropes from the ridge to pegs in the ground. (11-22: they were a cube turned 45 degrees.)
			const int32 Tents = 2 + Rng.RandHelper(2);
			for (int32 t = 0; t < Tents; ++t)
			{
				const float SideSign = (t % 2) ? 1.f : -1.f, A = SideSign * Rng.FRandRange(75.f, 120.f) + (t >= 2 ? 180.f : 0.f);
				const FVector2D Off = FVector2D(FRotator(0.f, A, 0.f).Vector()) * Rng.FRandRange(560.f, 680.f);
				// the ridge points at the fire: the door's gable faces it
				const float TYaw = Yaw + A + 180.f, Len = Rng.FRandRange(240.f, 300.f), Side = Rng.FRandRange(190.f, 220.f);
				const FVector P = Lowest(At(6.f + Off.X / 100.f, Off.Y / 100.f), FRotator(0.f, TYaw, 0.f), Len * 0.5f, Side * 0.5f);
				const FLinearColor C = Canvas * Rng.FRandRange(0.85f, 1.2f);
				// the canvas: the mesh at 100 = 280 cm long, 150 cm to the ridge (sunk 4 cm so the hem sits in the ground)
				const float Scale = Side / 205.f;
				Add(EWRLookMat::Tinted, EWRLookMesh::Tent, FVector(100.f * Len / 280.f, 100.f * Scale, 100.f * Scale), P - FVector(0.f, 0.f, 4.f), FRotator(0.f, TYaw, 0.f), C, 9.f, 0.97f);
				const FRotator TR(0.f, TYaw, 0.f);
				const float Ridge = 150.f * Scale - 4.f;
				for (const float E : { -0.5f, 0.5f }) Add(EWRLookMat::Tinted, EWRLookMesh::Cylinder, FVector(5.f, 5.f, Ridge + 26.f), P + TR.RotateVector(FVector(E * (Len + 4.f), 0.f, (Ridge + 26.f) * 0.5f - 4.f)), FRotator::ZeroRotator, Wood, 1.f);
				// guy ropes, ridge end to a peg out along the ridge line
				for (const float E : { -1.f, 1.f })
				{
					const FVector RopeTop = P + TR.RotateVector(FVector(E * (Len * 0.5f + 4.f), 0.f, Ridge + 18.f)), Peg = Lowest(P + TR.RotateVector(FVector(E * (Len * 0.5f + 120.f), 0.f, 0.f)), TR, 0.f, 0.f);
					const FVector RopeMid = (RopeTop + Peg) * 0.5f, Dir = (RopeTop - Peg).GetSafeNormal();
					Add(EWRLookMat::Tinted, EWRLookMesh::Cylinder, FVector(1.2f, 1.2f, FVector::Dist(RopeTop, Peg)), RopeMid, FRotationMatrix::MakeFromZ(Dir).Rotator(), FLinearColor(0.2f, 0.17f, 0.12f), 9.f);
					Add(EWRLookMat::Tinted, EWRLookMesh::Cylinder, FVector(4.f, 4.f, 22.f), Peg + FVector(0.f, 0.f, 4.f), FRotator(15.f * E, TYaw, 0.f), Wood, 1.f);
				}
				Solid(P + FVector(0.f, 0.f, Side * 0.35f), FVector(Len * 0.5f, Side * 0.6f, Side * 0.35f), TYaw);
			}
			// Bedrolls by the fire, a log seat, the camp's crates and a barrel by the first tent.
			for (int32 b = 0; b < 2; ++b)
			{
				const float A = (b ? 150.f : 210.f) + Rng.FRandRange(-10.f, 10.f);
				const FVector P = Lowest(Fire + FRotator(0.f, Yaw + A, 0.f).Vector() * 190.f, FRotator(0.f, Yaw + A + 90.f, 0.f), 88.f, 17.f) + FVector(0.f, 0.f, 8.f);
				const FLinearColor Wool = (b ? FLinearColor(0.16f, 0.1f, 0.06f) : FLinearColor(0.08f, 0.1f, 0.07f)) * Rng.FRandRange(0.9f, 1.1f);
				Add(EWRLookMat::Tinted, EWRLookMesh::Cylinder, FVector(30.f, 34.f, 175.f), P, FRotator(90.f, Yaw + A + 90.f, 0.f), Wool, 9.f, 0.98f);
			}
			Add(EWRLookMat::Tinted, EWRLookMesh::Cylinder, FVector(36.f, 36.f, 220.f), Lowest(Fire + FRotator(0.f, Yaw - 90.f, 0.f).Vector() * 170.f, R0, 110.f, 18.f) + FVector(0.f, 0.f, 15.f), FRotator(90.f, Yaw, 0.f), Wood * 0.8f, 1.f);
			const FVector Store = Lowest(At(9.5f, -6.f), R0, 110.f, 70.f);
			for (int32 c = 0; c < 2; ++c) Add(EWRLookMat::Tinted, EWRLookMesh::Cube, FVector(62.f), Store + FRotator(0.f, Yaw, 0.f).RotateVector(FVector(c * 70.f, 0.f, 31.f + (c ? 0.f : 0.f))), FRotator(0.f, Yaw + Rng.FRandRange(-12.f, 12.f), 0.f), FLinearColor(0.16f, 0.11f, 0.07f), 1.f);
			Add(EWRLookMat::Tinted, EWRLookMesh::Cube, FVector(56.f), Store + FRotator(0.f, Yaw, 0.f).RotateVector(FVector(30.f, 0.f, 62.f + 28.f)), FRotator(0.f, Yaw + 20.f, 0.f), FLinearColor(0.14f, 0.1f, 0.06f), 1.f);
			const FVector Barrel = Store + FRotator(0.f, Yaw, 0.f).RotateVector(FVector(-70.f, 40.f, 45.f));
			Add(EWRLookMat::Tinted, EWRLookMesh::Cylinder, FVector(58.f, 58.f, 90.f), Barrel, FRotator::ZeroRotator, FLinearColor(0.14f, 0.09f, 0.05f), 1.f);
			for (const float Z : { -28.f, 28.f }) Add(EWRLookMat::Tinted, EWRLookMesh::Cylinder, FVector(60.f, 60.f, 5.f), Barrel + FVector(0.f, 0.f, Z), FRotator::ZeroRotator, FLinearColor(0.05f, 0.045f, 0.04f), 2.f, 0.5f, 0.8f);
			Solid(Store + FRotator(0.f, Yaw, 0.f).RotateVector(FVector(20.f, 10.f, 45.f)), FVector(90.f, 60.f, 45.f), Yaw);
			++Camps;
		}
	}
	if (bLook && Blocks.Num()) FWRBuildLook::Spawn(this, RootComponent, Blocks, FLinearColor::Gray, false);
	UE_LOG(LogWildreach, Log, TEXT("ROUND camps: %d lived-in campsites (%d blocks)"), Camps, Blocks.Num());
}

void AWRRoundIsland::BuildLava()
{
	using namespace WRRoundIslandImpl;
	const FWRLandDef* D = MapLand();
	const TSharedPtr<FJsonObject> L = D ? D->Section(TEXT("lava")) : nullptr;
	const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
	if (!L.IsValid() || GetNetMode() == NM_DedicatedServer || !L->TryGetArrayField(TEXT("river"), Rows) || Rows->Num() < 2) return;
	const FWRTuning& T = FWRTuning::Get();
	TArray<FVector> Pts;
	for (const TSharedPtr<FJsonValue>& V : *Rows) { const TArray<TSharedPtr<FJsonValue>>& R = V->AsArray(); Pts.Add(FVector(At(R, 0), At(R, 1), At(R, 2)) * 100.f); }
	// Nine across (M_Lava: R = heat, G = 0 at the sunk rim): a molten streak down the middle, crusting over toward the
	// banks, rafts of crust drifting in it (round 11: molten all across, it read as a bright orange strip of paint), the
	// rims tucked under the levees.
	const float Half = float(L->GetNumberField(TEXT("width"))) * 50.f * 1.15f;
	static const float Across[9] = { -1.f, -0.75f, -0.5f, -0.25f, 0.f, 0.25f, 0.5f, 0.75f, 1.f };
	constexpr int32 NA = UE_ARRAY_COUNT(Across);
	const float CrustAt = T.Num(TEXT("roundIsland.lavaCrust"), 0.75f), Rafts = T.Num(TEXT("roundIsland.lavaRafts"), 0.45f);
	TArray<FVector> V, N;
	TArray<int32> Tri;
	TArray<FVector2D> UV;
	TArray<FLinearColor> Col;
	TArray<FProcMeshTangent> Tan;
	// (round 14: cut straight across at its head, the flow read as a flat red triangle on the ash from its vent; it now
	// wells out of the vent narrow and spreads to its width over the first 60 m, its end rounded)
	const float HeadSpread = T.Num(TEXT("roundIsland.lavaHeadSpread"), 6000.f);
	// (a point a few metres back up its line, so the head's end closes round; then every 15 m, so the spread is smooth)
	Pts.Insert(Pts[0] - (Pts[1] - Pts[0]).GetSafeNormal2D() * 300.f + FVector(0.f, 0.f, 20.f), 0);
	// (round 14: its last point lies on the beach 3 m over the sea, and it ended there cut square, a slab of lava on the
	// sand; it now runs on down the beach and under the water, the steam over it)
	if (Pts.Num() >= 2 && Pts.Last().Z > -100.f)
	{
		const FVector Dir = (Pts.Last() - Pts[Pts.Num() - 2]).GetSafeNormal2D();
		Pts.Add(Pts.Last() + Dir * 2500.f + FVector(0.f, 0.f, -float(Pts.Last().Z) - 250.f));
	}
	{
		TArray<FVector> Dense;
		for (int32 i = 0; i + 1 < Pts.Num(); ++i)
		{
			const int32 Steps = FMath::Max(1, FMath::CeilToInt(FVector::Dist2D(Pts[i], Pts[i + 1]) / 1500.f));
			for (int32 s = 0; s < Steps; ++s) Dense.Add(FMath::Lerp(Pts[i], Pts[i + 1], float(s) / Steps));
		}
		Dense.Add(Pts.Last());
		Pts = MoveTemp(Dense);
	}
	float Along = 0.f;
	for (int32 i = 0; i < Pts.Num(); ++i)
	{
		if (i) Along += FVector::Dist2D(Pts[i], Pts[i - 1]);
		const FVector Dir = (Pts[FMath::Min(i + 1, Pts.Num() - 1)] - Pts[FMath::Max(i - 1, 0)]).GetSafeNormal2D();
		const FVector Side(-Dir.Y, Dir.X, 0.f);
		const float HalfHere = Half * FMath::Lerp(0.05f, 1.f, FMath::SmoothStep(0.f, HeadSpread, Along));
		for (const float A : Across)
		{
			const bool bRim = FMath::Abs(A) > 0.9f;
			V.Add(Pts[i] + Side * (A * HalfHere) - FVector(0.f, 0.f, bRim ? 25.f : 0.f));
			N.Add(FVector::UpVector);
			UV.Add(FVector2D(Along / 600.f, A * 0.5f + 0.5f));
			// heat: 1 down the middle, falling to (1 - CrustAt) at the banks; rafts of crust (Perlin, ~25 m) cool it in places
			const float Profile = 1.f - CrustAt * FMath::SmoothStep(0.2f, 0.95f, FMath::Abs(A));
			const float Raft = FMath::SmoothStep(-0.15f, 0.35f, FMath::PerlinNoise2D(FVector2D(Along / 2500.f + 7.1f, A * 1.4f + 3.3f)));
			Col.Add(FLinearColor(Profile * FMath::Lerp(1.f - Rafts, 1.f, Raft), bRim ? 0.4f : 1.f, 0.f, 1.f));
			Tan.Add(FProcMeshTangent(Dir, false));
		}
	}
	for (int32 i = 0; i + 1 < Pts.Num(); ++i) for (int32 k = 0; k < NA - 1; ++k)
	{
		const int32 a = i * NA + k, b = a + 1, c = a + NA, d = a + NA + 1;
		Tri.Append({ a, b, c, b, d, c });   // counter-clockwise from above (face up), as the dressing's hazard sheets
	}
	Lava = NewObject<UProceduralMeshComponent>(this, TEXT("Lava"));
	Lava->SetupAttachment(RootComponent);
	Lava->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Lava->SetCastShadow(false);
	Lava->RegisterComponent();
	Lava->CreateMeshSection_LinearColor(0, V, Tri, N, UV, Col, Tan, false);
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Lava.M_Lava"));
	UMaterialInstanceDynamic* Mat = Base ? UMaterialInstanceDynamic::Create(Base, this) : nullptr;
	if (Mat)
	{
		Mat->SetScalarParameterValue(TEXT("Glow"), T.Num(TEXT("roundIsland.lavaGlow"), 3.f));
		// (Its other looks at the material's own defaults: the flowing molten swirl.)
		Lava->SetMaterial(0, Mat);
	}
	// Its glow on the banks: a warm light every lavaLightEvery m along it.
	const float Every = T.Num(TEXT("roundIsland.lavaLightEvery"), 90.f) * 100.f;
	int32 Lights = 0;
	for (float S = 0.f, Run = 0.f; ; S += Every)
	{
		int32 i = 1; float Acc = 0.f;
		for (; i < Pts.Num(); ++i) { const float Seg = FVector::Dist2D(Pts[i], Pts[i - 1]); if (Acc + Seg >= S) break; Acc += Seg; }
		if (i >= Pts.Num()) break;
		const float Seg = FMath::Max(1.f, FVector::Dist2D(Pts[i], Pts[i - 1]));
		const FVector P = FMath::Lerp(Pts[i - 1], Pts[i], (S - Acc) / Seg) + FVector(0.f, 0.f, 250.f);
		UPointLightComponent* Lt = NewObject<UPointLightComponent>(this);
		Lt->SetupAttachment(RootComponent);
		Lt->SetMobility(EComponentMobility::Movable);
		Lt->SetWorldLocation(P);
		Lt->SetLightColor(FLinearColor(FColor(255, 110, 40)));
		Lt->SetIntensity(T.Num(TEXT("roundIsland.lavaLight"), 7000.f));
		Lt->SetAttenuationRadius(T.Num(TEXT("roundIsland.lavaLightRadius"), 3500.f));
		Lt->SetCastShadows(false);
		Lt->MaxDrawDistance = 40000.f;
		Lt->RegisterComponent();
		++Lights;
		(void)Run;
	}
	// (round 11) Where it runs into the sea, a wall of steam boils off (it ended at the water in a bright flat strip).
	if (Pts.Num() >= 2)
	{
		const FVector MouthDir = (Pts.Last() - Pts[Pts.Num() - 2]).GetSafeNormal2D();
		if (USceneComponent* Steam = WRFx::Attach(RootComponent, TEXT("lava.sea_steam"), NAME_None, T.Num(TEXT("roundIsland.lavaSteamScale"), 1.f)))
		{
			Steam->SetWorldLocation(Pts.Last() + MouthDir * T.Num(TEXT("roundIsland.lavaSteamOut"), 1500.f) + FVector(0.f, 0.f, 150.f));
		}
	}
	UE_LOG(LogWildreach, Log, TEXT("ROUND the lava river: %d points, %.0f m, %d glow lights"), Pts.Num(), Along / 100.f, Lights);
}

void AWRRoundIsland::KeepGrassOff(const UWorld* World, const FVector2D& CentreM, const FVector2D& HalfM, float Yaw)
{
	if (!World) return;
	for (TActorIterator<AWRRoundIsland> It(World); It; ++It) It->Floors.Add({ CentreM, HalfM, Yaw });
}

namespace WRRoundIslandImpl
{
	constexpr float LifeCell = 10000.f;   // the dens' lookup cells, cm
}

void AWRRoundIsland::MakeDen(FDen& Den)
{
	Den.bMade = true;
	const FWRLandDef* D = WRRoundIslandImpl::MapLand();
	const auto Make = [&](int32 k, uint8 Shift)
	{
		const FName Kind = Den.Kind[k];
		const FWRCreatureDef* Def = Kind.IsNone() ? nullptr : FWRCreatureRegistry::Get().Find(Kind);
		if (!Def) return;
		// The world's creature numbers (World settings) scale each pack, as they scale the Old Island's wildlife: at 2 a
		// pair is four, at 0.5 one, and a lone animal's den stands empty half the time (the dens never read it before:
		// the setting did nothing here).
		const float Numbers = FMath::Max(0.1f, FWRTuning::Get().Num(TEXT("server.creatureNumbers"), 1.f));
		const int32 Count = FMath::FloorToInt(FMath::RandRange(Def->PackMin, FMath::Max(Def->PackMin, Def->PackMax)) * Numbers + FMath::FRand());
		if (Count <= 0) return;
		const FTransform T(Den.At + FVector(400.f * k, 0.f, 0.f));
		AWRCreatureSpawner* Sp = GetWorld()->SpawnActorDeferred<AWRCreatureSpawner>(AWRCreatureSpawner::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Sp) return;
		const FWRTuning& Tn = FWRTuning::Get();
		Sp->CreatureId = Kind;
		Sp->Count = Count;
		// (by the body: 1.2 m an animal put a mammoth pack in a 6 m circle)
		Sp->Radius = FMath::Max(250.f, FMath::Max(120.f, Def->Radius * 1.7f) * Sp->Count);
		Sp->RespawnSeconds = DenRespawn;
		Sp->ActivationRadius = Tn.Num(TEXT("roundIsland.life.reach"), 20000.f);
		Sp->QuietSeconds = Tn.Num(TEXT("roundIsland.life.quietSeconds"), 15.f);
		Sp->bHeldBack = true;
		Sp->RoamReach = Def->Archetype == TEXT("burrower") ? 0.f : Tn.Num(TEXT("roundIsland.life.roam"), 4500.f);
		Sp->CanWalk = [this, D](const FVector2D& A, const FVector2D& B)
		{
			if (!D) return false;
			const UWRWaterSubsystem* Wet = UWRWaterSubsystem::Get(this);
			const FVector2D Ma = D->ToMap(FVector(A, 0.0)), Mb = D->ToMap(FVector(B, 0.0));
			const int32 N = FMath::Max(1, FMath::CeilToInt(FVector2D::Distance(Ma, Mb) / 4.0));
			float Was = D->Height(Ma);
			for (int32 i = 1; i <= N; ++i)
			{
				const FVector2D M = FMath::Lerp(Ma, Mb, double(i) / N);
				const float H = D->Height(M);
				if (FMath::Abs(H - Was) > 2.3f || H < 1.f || D->HoleAt(M, 6.f)) return false;   // (30 degrees over 4 m)
				if (NoWalk.Contains(D->HfSurfaceAt(FMath::RoundToInt((M.X - D->HfOrigin.X) / D->HfStep), FMath::RoundToInt((M.Y - D->HfOrigin.Y) / D->HfStep)))) return false;
				if (Wet && (i & 1) && Wet->DepthAt(D->ToWorld(M, H + 0.1f)) > 20.f) return false;
				Was = H;
			}
			return true;
		};
		Sp->bTraceGround = true;
		Sp->Shift = Shift;
		Sp->Tags.Add(TEXT("round_den"));
		Sp->FinishSpawning(T);
		Den.Out[k] = Sp;
	};
	if (Den.Kind[0] == Den.Kind[1]) Make(0, 0);
	else
	{
		Make(0, 1);
		Make(1, 2);
	}
}

void AWRRoundIsland::StepLife(float DeltaSeconds)
{
	using namespace WRRoundIslandImpl;
	LifeClock -= DeltaSeconds;
	if (LifeClock > 0.f || Dens.Num() == 0) return;
	const FWRTuning& T = FWRTuning::Get();
	LifeClock = T.Num(TEXT("roundIsland.life.everySeconds"), 0.4f);
	if (T.Num(TEXT("creature.mapSpawners"), 1.f) <= 0.f) return;
	const double Now = GetWorld()->GetTimeSeconds();
	const float Reach = T.Num(TEXT("roundIsland.life.reach"), 20000.f), Unseen = T.Num(TEXT("roundIsland.life.unseen"), 9000.f);
	const float ComeInSeconds = T.Num(TEXT("roundIsland.life.comeInSeconds"), 12.f);
	const FWRLandDef* D = MapLand();
	struct FEye { FVector At; FVector Look; bool bFresh; };
	TArray<FEye> Eyes;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		const APawn* P = PC ? PC->GetPawn() : nullptr;
		if (!P || !D) continue;
		const FVector At = P->GetActorLocation();
		// Down in a cave or up on a sky island nobody is among them.
		const float Over = At.Z - D->GroundPoint(D->ToMap(At)).Z;
		FComer& Come = Comers.FindOrAdd(PC);
		if (FVector::DistSquared2D(At, Come.Was) > FMath::Square(6000.f)) Come.Since = Now;
		Come.Was = At;
		if (Over < -1200.f || Over > T.Num(TEXT("roundIsland.life.height"), 12000.f)) continue;
		Eyes.Add({ At, PC->GetControlRotation().Vector().GetSafeNormal2D(), Now - Come.Since < ComeInSeconds });
	}
	if (Eyes.Num() == 0) return;
	// How many are out, and which dens near someone could send theirs.
	int32 Out = 0, Near = 0;
	TArray<TPair<float, AWRCreatureSpawner*>> Ready;
	TSet<int32> Seen;
	const int32 Span = FMath::CeilToInt(Reach / LifeCell);
	for (const FEye& E : Eyes)
	{
		const FIntPoint C(FMath::FloorToInt(E.At.X / LifeCell), FMath::FloorToInt(E.At.Y / LifeCell));
		for (int32 dx = -Span - 1; dx <= Span + 1; ++dx) for (int32 dy = -Span - 1; dy <= Span + 1; ++dy)
		{
			const TArray<int32>* In = DenCells.Find(C + FIntPoint(dx, dy));
			if (!In) continue;
			for (int32 i : *In)
			{
				if (Seen.Contains(i)) continue;
				FDen& Den = Dens[i];
				float Best = TNumericLimits<float>::Max();
				bool bInView = false;
				for (const FEye& Q : Eyes)
				{
					const FVector To = Den.At - Q.At;
					const float Dist = To.Size2D();
					Best = FMath::Min(Best, Dist);
					// Close by, only behind their back; just arrived, anywhere but at their feet.
					bInView |= Q.bFresh ? Dist < 2000.f : Dist < Unseen && (Dist < Unseen * 0.45f || FVector::DotProduct(To.GetSafeNormal2D(), Q.Look) > -0.1f);
				}
				if (!Den.bMade)
				{
					if (Best > Reach) continue;
					MakeDen(Den);
				}
				Seen.Add(i);
				for (const TWeakObjectPtr<AWRCreatureSpawner>& S : Den.Out)
				{
					if (!S.IsValid()) continue;
					if (S->IsActive()) { Out += S->NumAlive(); if (Best < Reach) Near += S->NumAlive(); }
					else if (Best < Reach && !bInView && !S->IsLyingUp() && S->HasAnyoneToBring()) Ready.Add({ Best, S.Get() });
				}
			}
		}
	}
	const int32 Most = FMath::RoundToInt(T.Num(TEXT("roundIsland.life.most"), 40.f) * FMath::Max(1.f, 0.6f + 0.4f * Eyes.Num()) * FMath::Clamp(T.Num(TEXT("server.creatureNumbers"), 1.f), 0.5f, 2.f));
	Ready.Sort([](const TPair<float, AWRCreatureSpawner*>& A, const TPair<float, AWRCreatureSpawner*>& B) { return A.Key < B.Key; });
	int32 Sent = 0;
	const int32 AtOnce = FMath::Max(1, FMath::RoundToInt(T.Num(TEXT("roundIsland.life.packsAtOnce"), 1.f)));
	for (const TPair<float, AWRCreatureSpawner*>& R : Ready)
	{
		if (Sent >= AtOnce || Out >= Most) break;
		R.Value->BringOut();
		Out += R.Value->NumAlive();
		++Sent;
	}
	LifeLog -= T.Num(TEXT("roundIsland.life.everySeconds"), 0.4f);
	if (LifeLog <= 0.f)
	{
		LifeLog = 30.f;
		UE_LOG(LogWildreach, Log, TEXT("ROUND life: %d animals near, %d out in all (at most %d), %d dens waiting"), Near, Out, Most, Ready.Num());
	}
}

void AWRRoundIsland::PlaceLife()
{
	using namespace WRRoundIslandImpl;
	const TSharedPtr<FJsonObject> J = FWRTuning::LoadDataFile(TEXT("wildreach_life.json"));
	const FWRLandDef* D = MapLand();
	if (!J.IsValid() || !D) return;
	const auto Ground = [D](const FVector2D& M) { return D->GroundPoint(M); };
	// The lands the map brings by their own files (the forest, the Swamp) keep their creatures off until
	// roundIsland.landCreatures (WRBiome::CreaturesHeld): none of their kinds, nothing in their zones.
	const auto Held = [D](const FWRCreatureDef* Def, const FVector& At) { return (Def && WRBiome::CreaturesHeld(Def->Biome)) || WRBiome::CreaturesHeld(D->BiomeAtMap(D->ToMap(At))); };
	// The roaming minis' own loops here.
	const TSharedPtr<FJsonObject>* Roam = nullptr;
	int32 Loops = 0;
	if (J->TryGetObjectField(TEXT("roam"), Roam))
	{
		for (const TPair<FString, TSharedPtr<FJsonValue>>& KV : (*Roam)->Values)
		{
			TArray<FVector> Pts;
			for (const TSharedPtr<FJsonValue>& P : KV.Value->AsArray())
			{
				const TArray<TSharedPtr<FJsonValue>>& A = P->AsArray();
				if (A.Num() >= 2) Pts.Add(Ground(FVector2D(A[0]->AsNumber(), A[1]->AsNumber())));
			}
			if (Pts.Num() >= 2 && Held(FWRCreatureRegistry::Get().Find(FName(*KV.Key)), Pts[0])) continue;
			if (Pts.Num() >= 2) { FWRCreatureRegistry::Get().SetMapRoam(FName(*KV.Key), Pts); ++Loops; }
		}
	}
	// The dens: each a day pack and a night pack of its sub-zone's kinds, out when a player comes near.
	DenRespawn = float(J->GetNumberField(TEXT("respawn")));
	int32 Packs = 0;
	const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
	if (J->TryGetArrayField(TEXT("noWalk"), Rows)) for (const TSharedPtr<FJsonValue>& V : *Rows) NoWalk.Add(uint8(V->AsNumber()));
	if (J->TryGetArrayField(TEXT("dens"), Rows))
	{
		for (const TSharedPtr<FJsonValue>& V : *Rows)
		{
			const TArray<TSharedPtr<FJsonValue>>& R = V->AsArray();
			if (R.Num() < 4) continue;
			const FVector At = Ground(FVector2D(R[0]->AsNumber(), R[1]->AsNumber())) + FVector(0.f, 0.f, 100.f);
			// (only noted here: there are thousands, each made when someone first comes near: StepLife)
			FDen Den;
			Den.At = At;
			for (int32 k = 0; k < 2; ++k)
			{
				const FString Kind = R[2 + k]->AsString();
				const FWRCreatureDef* Def = Kind.IsEmpty() ? nullptr : FWRCreatureRegistry::Get().Find(FName(*Kind));
				if (!Kind.IsEmpty() && !Def) UE_LOG(LogWildreach, Warning, TEXT("ROUND life: no creature %s"), *Kind);
				if (Def && !Held(Def, At)) { Den.Kind[k] = FName(*Kind); ++Packs; }
			}
			if (Den.Kind[0].IsNone() && Den.Kind[1].IsNone()) continue;
			DenCells.FindOrAdd(FIntPoint(FMath::FloorToInt(At.X / LifeCell), FMath::FloorToInt(At.Y / LifeCell))).Add(Dens.Add(Den));
		}
	}
	// The bosses and minis at their arenas (one each, back server.bossRespawnHours after it falls), the paths' altars
	// beside the majors.
	int32 Bosses = 0;
	if (J->TryGetArrayField(TEXT("bosses"), Rows))
	{
		for (const TSharedPtr<FJsonValue>& V : *Rows)
		{
			const TSharedPtr<FJsonObject> B = V->AsObject();
			const TArray<TSharedPtr<FJsonValue>>* At = nullptr;
			if (!B.IsValid() || !B->TryGetArrayField(TEXT("at"), At) || At->Num() < 2) continue;
			const FName Id(*B->GetStringField(TEXT("id")));
			if (!FWRCreatureRegistry::Get().Find(Id)) { UE_LOG(LogWildreach, Warning, TEXT("ROUND life: no boss %s"), *Id.ToString()); continue; }
			const FVector G = Ground(FVector2D((*At)[0]->AsNumber(), (*At)[1]->AsNumber()));
			if (Held(FWRCreatureRegistry::Get().Find(Id), G)) continue;
			const FTransform T(FRotator(0.f, B->HasField(TEXT("yaw")) ? float(B->GetNumberField(TEXT("yaw"))) : 0.f, 0.f), G + FVector(0.f, 0.f, 150.f));
			if (AWRCreatureSpawner* Sp = GetWorld()->SpawnActorDeferred<AWRCreatureSpawner>(AWRCreatureSpawner::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
			{
				Sp->CreatureId = Id;
				Sp->Count = 1;
				Sp->Radius = 0.f;
				Sp->RespawnSeconds = FWRTuning::Get().Num(TEXT("server.bossRespawnHours"), 4.f) * 3600.f;
				Sp->bTraceGround = true;
				Sp->Tags.Add(TEXT("round_boss"));
				Sp->FinishSpawning(T);
				++Bosses;
			}
			FString Path;
			if (B->TryGetStringField(TEXT("altar"), Path))
			{
				const TArray<TSharedPtr<FJsonValue>>* AA = nullptr;
				const FVector AG = B->TryGetArrayField(TEXT("altarAt"), AA) && AA->Num() >= 2 ? Ground(FVector2D((*AA)[0]->AsNumber(), (*AA)[1]->AsNumber())) : G + FVector(4000.f, 0.f, 0.f);
				const FTransform AT(FRotator::ZeroRotator, AG + FVector(0.f, 0.f, 50.f));
				if (AWRBossAltar* Altar = GetWorld()->SpawnActorDeferred<AWRBossAltar>(AWRBossAltar::StaticClass(), AT, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
				{
					Altar->PathId = FName(*Path);
					Altar->FinishSpawning(AT);
				}
			}
		}
	}
	// The gathering that isn't a tree, a rock or a shrub (those are the dressing's): ore, sulfur, lichen, berries.
	int32 Nodes = 0;
	if (J->TryGetArrayField(TEXT("nodes"), Rows))
	{
		for (const TSharedPtr<FJsonValue>& V : *Rows)
		{
			const TArray<TSharedPtr<FJsonValue>>& R = V->AsArray();
			if (R.Num() < 4) continue;
			const FTransform T(FRotator(0.f, float(R[3]->AsNumber()), 0.f), Ground(FVector2D(R[0]->AsNumber(), R[1]->AsNumber())));
			if (AWRResourceNode* N = GetWorld()->SpawnActorDeferred<AWRResourceNode>(AWRResourceNode::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
			{
				N->ItemId = FName(*R[2]->AsString());
				N->Tags.Add(TEXT("round_node"));
				N->FinishSpawning(T);
				++Nodes;
			}
		}
	}
	UE_LOG(LogWildreach, Log, TEXT("ROUND life: %d dens (%d packs), %d roaming loops, %d bosses, %d resource nodes"), Dens.Num(), Packs, Loops, Bosses, Nodes);
}

void AWRRoundIsland::BuildWater()
{
	using namespace WRRoundIslandImpl;
	const FWRLandDef* D = MapLand();
	const TSharedPtr<FJsonObject> L = D ? D->Section(TEXT("lake")) : nullptr;
	if (!L.IsValid()) return;
	const FWRTuning& T = FWRTuning::Get();
	const float Level = float(L->GetNumberField(TEXT("level"))) * 100.f;
	TArray<FVector2D> Outline;
	const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
	if (L->TryGetArrayField(TEXT("outline"), A)) for (const TSharedPtr<FJsonValue>& V : *A) Outline.Add(WRLand::Vec2(V) * 100.f);
	FVector2D Mid = FVector2D::ZeroVector;
	if (L->TryGetArrayField(TEXT("at"), A)) Mid = WRLand::Vec2(L->TryGetField(TEXT("at"))) * 100.f;
	Water = NewObject<UProceduralMeshComponent>(this, TEXT("Water"));
	Water->SetupAttachment(RootComponent);
	Water->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Water->SetCastShadow(false);
	Water->SetCanEverAffectNavigation(false);
	Water->RegisterComponent();
	const bool bLook = GetNetMode() != NM_DedicatedServer;
	// The lake: a fan from its middle to its shore (it is round enough from there), a little past the shore so the
	// bank meets the water rather than a gap.
	if (Outline.Num() >= 3 && bLook)
	{
		TArray<FVector> V;
		TArray<int32> Tri;
		TArray<FVector> N;
		TArray<FVector2D> UV;
		TArray<FLinearColor> Col;
		TArray<FProcMeshTangent> Tan;
		// (The sea's material lifts its surface about a metre over its mesh: drawn at the level, the lake stood a metre
		// over the water you swim in, over the jetty's deck and the reeds. The mesh goes down that much, roundIsland.lakeLift.)
		const float Drawn = Level - T.Num(TEXT("roundIsland.lakeLift"), 100.f);
		V.Add(FVector(Mid, Drawn));
		for (const FVector2D& P : Outline) V.Add(FVector(Mid + (P - Mid) * 1.04f, Drawn));
		for (const FVector& P : V) { N.Add(FVector::UpVector); UV.Add(FVector2D(P.X, P.Y) / 1500.f); Col.Add(FLinearColor::White); Tan.Add(FProcMeshTangent(1.f, 0.f, 0.f)); }
		// Both windings: the water faces up to you on the shore and down to you under it, whichever way the outline runs.
		for (int32 i = 0; i < Outline.Num(); ++i) Tri.Append({ 0, 1 + (i + 1) % Outline.Num(), 1 + i, 0, 1 + i, 1 + (i + 1) % Outline.Num() });
		Water->CreateMeshSection_LinearColor(0, V, Tri, N, UV, Col, Tan, false);
		// The sea's own water (its reflections and ripples) in a fresh lake's colours (roundIsland.lakeColour /
		// lakeColourDeep, sRGB; lakeOpacity).
		if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, *T.Str(TEXT("roundIsland.lakeMaterial"), *T.Str(TEXT("sea.material"), TEXT("/Game/Sea/MI_Ocean.MI_Ocean")))))
		{
			const auto Rgb = [&T](const TCHAR* Key, const TCHAR* Fallback)
			{
				TArray<FString> P;
				T.Str(Key, Fallback).ParseIntoArray(P, TEXT(","));
				return P.Num() >= 3 ? FLinearColor(FColor(uint8(FCString::Atoi(*P[0])), uint8(FCString::Atoi(*P[1])), uint8(FCString::Atoi(*P[2])))) : FLinearColor::Blue;
			};
			LakeMat = UMaterialInstanceDynamic::Create(Base, this);
			LakeMat->SetVectorParameterValue(TEXT("Colour"), Rgb(TEXT("roundIsland.lakeColour"), TEXT("44,104,104")));
			LakeMat->SetVectorParameterValue(TEXT("ColourDeep"), Rgb(TEXT("roundIsland.lakeColourDeep"), TEXT("12,44,52")));
			LakeMat->SetVectorParameterValue(TEXT("ColourVariation"), Rgb(TEXT("roundIsland.lakeColourVariation"), TEXT("30,80,84")));
			if (const TSharedPtr<FJsonObject> Sc = T.Object(TEXT("sea.scalars"))) for (const TPair<FString, TSharedPtr<FJsonValue>>& P : Sc->Values) LakeMat->SetScalarParameterValue(FName(*P.Key), P.Value->AsNumber());
			if (const TSharedPtr<FJsonObject> Dm = T.Object(TEXT("sea.dim"))) for (const TPair<FString, TSharedPtr<FJsonValue>>& P : Dm->Values) LakeDay.Add(FName(*P.Key), float(P.Value->AsNumber()));
			// The lake's own daytime values: the sea's glow and its foam's glow are what drew white surf on it; a little sky
			// and a few sun glints instead (roundIsland.lakeDim overrides these).
			LakeDay.Add(TEXT("Emissive"), 0.3f);
			LakeDay.Add(TEXT("EdgeFoam_Emissive"), 0.f);
			LakeDay.Add(TEXT("SeaFoam_Emissive"), 0.f);
			LakeDay.Add(TEXT("CubeMap_Intensity"), 0.05f);
			LakeDay.Add(TEXT("FakeSpec_Intensity"), 0.12f);
			if (const TSharedPtr<FJsonObject> Ld = T.Object(TEXT("roundIsland.lakeDim"))) for (const TPair<FString, TSharedPtr<FJsonValue>>& P : Ld->Values) LakeDay.Add(FName(*P.Key), float(P.Value->AsNumber()));
			for (const TPair<FName, float>& P : LakeDay) LakeMat->SetScalarParameterValue(P.Key, P.Value);
			LakeMat->SetScalarParameterValue(TEXT("Opacity"), T.Num(TEXT("roundIsland.lakeOpacity"), 0.8f));
			// A lake, not the sea: no breaking foam, no swell, gentler ripples (roundIsland.lakeScalars overrides these).
			static const TPair<const TCHAR*, float> Calm[] = {
				{ TEXT("Wave1_Scale"), 0.f }, { TEXT("Wave2_Scale"), 0.f }, { TEXT("Wave3_Scale"), 0.f },
				{ TEXT("Foam1_Scale"), 0.f }, { TEXT("Foam2_Scale"), 0.f }, { TEXT("Foam3_Scale"), 0.f },
				{ TEXT("EdgeFoam_Scale"), 3.f }, { TEXT("Master_Intensity"), 0.f },
				// (and no lift: the sea's surface stands 1 m over its mesh, which put the jetty's deck under the lake)
				{ TEXT("Ocean_Offset"), 0.f }, { TEXT("Foam1_HeightOffset"), 0.f },
				{ TEXT("Ocean1_NormalIntensity"), 0.5f }, { TEXT("Ocean2_NormalIntensity"), 0.5f }, { TEXT("OceanShore_NormalIntensity"), 0.4f },
				// Gentle ripples, and next to no refraction: seen low across the water, the sea's bending of the view showed the
				// lake bed over the whole surface.
				{ TEXT("NearNormal_Flatten"), 0.6f }, { TEXT("FarNormal_Flatten"), 0.7f }, { TEXT("Refraction"), 0.01f } };
			for (const TPair<const TCHAR*, float>& P : Calm) LakeMat->SetScalarParameterValue(P.Key, P.Value);
			if (const TSharedPtr<FJsonObject> Lk = T.Object(TEXT("roundIsland.lakeScalars"))) for (const TPair<FString, TSharedPtr<FJsonValue>>& P : Lk->Values) LakeMat->SetScalarParameterValue(FName(*P.Key), P.Value->AsNumber());
			// (round 10) a material's own colours by name, "r,g,b" sRGB (the opaque water's Water_Colour_Dark / _Light): the
			// sea's water was lit through the translucency volume, a flat teal sheet that mirrored nothing round the lake.
			if (const TSharedPtr<FJsonObject> Lv = T.Object(TEXT("roundIsland.lakeVectors")))
			{
				for (const TPair<FString, TSharedPtr<FJsonValue>>& P : Lv->Values)
				{
					TArray<FString> C;
					P.Value->AsString().ParseIntoArray(C, TEXT(","));
					if (C.Num() >= 3) LakeMat->SetVectorParameterValue(FName(*P.Key), FLinearColor(FColor(uint8(FCString::Atoi(*C[0])), uint8(FCString::Atoi(*C[1])), uint8(FCString::Atoi(*C[2])))));
				}
			}
			Water->SetMaterial(0, LakeMat);
		}
		// The moon on the water (round 7: at night the lake mirrored nothing): the pack's water is lit through the
		// translucency volume, its highlight a painted texture and its reflections a fixed cubemap, so no light ever shows
		// on it. A second sheet a centimetre over it draws the moon's path of glints (M_WaterGlint: the view reflected off
		// rippling water against the moon, additive), drawn after the water (its sort priority), shown while the moon is up
		// and the sky clear (StepGlint).
		if (UMaterialInterface* GM = LoadObject<UMaterialInterface>(nullptr, *T.Str(TEXT("roundIsland.glintMaterial"), TEXT("/Game/Terrain/M_WaterGlint.M_WaterGlint"))))
		{
			Glint = NewObject<UProceduralMeshComponent>(this, TEXT("Glint"));
			Glint->SetupAttachment(RootComponent);
			Glint->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Glint->SetCastShadow(false);
			Glint->SetCanEverAffectNavigation(false);
			Glint->bVisibleInReflectionCaptures = false;
			Glint->bVisibleInRealTimeSkyCaptures = false;
			Glint->TranslucencySortPriority = 1;
			Glint->RegisterComponent();
			TArray<FVector> GV;
			for (const FVector& P : V) GV.Add(P + FVector(0.f, 0.f, T.Num(TEXT("roundIsland.glintLift"), 2.f)));
			Glint->CreateMeshSection_LinearColor(0, GV, Tri, N, UV, Col, Tan, false);
			GlintMat = UMaterialInstanceDynamic::Create(GM, this);
			Glint->SetMaterial(0, GlintMat);
			Glint->SetVisibility(false);
		}
	}
	// The stream: a ribbon of water down its bed from the lake to the sea (each point's level from the land file).
	const TArray<TSharedPtr<FJsonValue>>* S = nullptr;
	if (bLook && L->TryGetArrayField(TEXT("stream"), S) && S->Num() >= 2)
	{
		TArray<FVector> Pts;
		for (const TSharedPtr<FJsonValue>& V : *S)
		{
			const TArray<TSharedPtr<FJsonValue>>& R = V->AsArray();
			Pts.Add(FVector(At(R, 0), At(R, 1), At(R, 2)) * 100.f);
		}
		const float Half = T.Num(TEXT("roundIsland.streamWidth"), 700.f) * 0.5f;
		TArray<FVector> V, N;
		TArray<int32> Tri;
		TArray<FVector2D> UV;
		TArray<FLinearColor> Col;
		TArray<FProcMeshTangent> Tan;
		float Along = 0.f;
		for (int32 i = 0; i < Pts.Num(); ++i)
		{
			if (i) Along += FVector::Dist2D(Pts[i], Pts[i - 1]);
			const FVector Dir = (Pts[FMath::Min(i + 1, Pts.Num() - 1)] - Pts[FMath::Max(i - 1, 0)]).GetSafeNormal2D();
			const FVector Side(-Dir.Y, Dir.X, 0.f);
			for (int32 k = 0; k < 3; ++k)
			{
				V.Add(Pts[i] + Side * ((k - 1) * Half));
				N.Add(FVector::UpVector);
				UV.Add(FVector2D(Along / 800.f, k * 0.5f));
				Col.Add(FLinearColor::White);
				Tan.Add(FProcMeshTangent(Dir, false));
			}
		}
		for (int32 i = 0; i + 1 < Pts.Num(); ++i) for (int32 k = 0; k < 2; ++k)
		{
			const int32 a = i * 3 + k, b = a + 1, c = a + 3, d = a + 4;
			// Both windings (it faced down, a dry ditch from above; the lava ribbon had the same fault).
			Tri.Append({ a, c, b, b, c, d, a, b, c, b, d, c });
		}
		Water->CreateMeshSection_LinearColor(1, V, Tri, N, UV, Col, Tan, false);
		if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, *T.Str(TEXT("roundIsland.streamMaterial"), TEXT("/Game/WaterMaterials/Materials/M_River.M_River"))))
		{
			StreamMat = UMaterialInstanceDynamic::Create(Base, this);
			StreamMat->SetVectorParameterValue(TEXT("Colour"), FLinearColor(0.05f, 0.085f, 0.07f));
			StreamMat->SetVectorParameterValue(TEXT("ColourDeep"), FLinearColor(0.012f, 0.03f, 0.025f));
			StreamMat->SetScalarParameterValue(TEXT("River_Speed"), T.Num(TEXT("roundIsland.streamSpeed"), 0.5f));
			Water->SetMaterial(1, StreamMat);
		}
	}
	// The lake you swim in: its 4 m cells inside the shore, merged into boxes, from its bed up to its surface.
	if (Outline.Num() >= 3)
	{
		FBox2D Box(ForceInit);
		for (const FVector2D& P : Outline) Box += P;
		FWRSeaMask Mask;
		Mask.Cell = 400.f;
		Mask.Origin = Box.Min;
		Mask.Width = FMath::CeilToInt((Box.Max.X - Box.Min.X) / Mask.Cell);
		Mask.Height = FMath::CeilToInt((Box.Max.Y - Box.Min.Y) / Mask.Cell);
		Mask.Sea.SetNumZeroed(Mask.Width * Mask.Height);
		int32 Cells = 0;
		for (int32 y = 0; y < Mask.Height; ++y) for (int32 x = 0; x < Mask.Width; ++x)
		{
			const FVector2D C = Mask.Origin + FVector2D(x + 0.5f, y + 0.5f) * Mask.Cell;
			bool bIn = false;
			for (int32 i = 0, j = Outline.Num() - 1; i < Outline.Num(); j = i++)
			{
				if ((Outline[i].Y > C.Y) != (Outline[j].Y > C.Y) && C.X < (Outline[j].X - Outline[i].X) * (C.Y - Outline[i].Y) / (Outline[j].Y - Outline[i].Y) + Outline[i].X) bIn = !bIn;
			}
			Mask.Sea[y * Mask.Width + x] = bIn ? 1 : 0;
			Cells += bIn ? 1 : 0;
		}
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (AWRWaterVolume* Vol = GetWorld()->SpawnActor<AWRWaterVolume>(AWRWaterVolume::StaticClass(), FTransform::Identity, P))
		{
			const int32 Boxes = Vol->Build(Mask, Level + T.Num(TEXT("roundIsland.lakeSurfaceOffset"), 0.f), Level - 900.f, 0.f, false);
			UE_LOG(LogWildreach, Log, TEXT("ROUND the lake: %d cells, %d swim boxes, level %.0f cm"), Cells, Boxes, Level);
		}
	}
}

namespace WRRoundIslandImpl
{
	/** Look checks: every thin, tall thing in the world (a column of light, a pole): wr.FindTall [minHeightM]. */
	void FindTall(const TArray<FString>& Args, UWorld* World)
	{
		const float MinH = (Args.Num() ? FCString::Atof(*Args[0]) : 60.f) * 100.f;
		int32 N = 0;
		for (TActorIterator<AActor> It(World); It && N < 60; ++It)
		{
			TArray<UPrimitiveComponent*> Prims;
			It->GetComponents(Prims);
			for (const UPrimitiveComponent* P : Prims)
			{
				if (!P || !P->IsRegistered() || !P->IsVisible()) continue;
				const FBoxSphereBounds B = P->Bounds;
				if (B.BoxExtent.Z * 2.f >= MinH && FMath::Max(B.BoxExtent.X, B.BoxExtent.Y) < B.BoxExtent.Z * 0.25f)
				{
					UE_LOG(LogWildreach, Log, TEXT("TALL %s . %s (%s) at %s, %.0f m tall"), *It->GetClass()->GetName(), *P->GetName(), *P->GetClass()->GetName(), *B.Origin.ToCompactString(), B.BoxExtent.Z * 0.02f);
					++N;
				}
			}
		}
		UE_LOG(LogWildreach, Log, TEXT("TALL %d found"), N);
	}
	/** Look checks: every actor whose root stands farther than Km from the island's middle, of a class whose name holds
	 *  the filter if one's given (wr.FarActors [km] [class]). */
	void FarActors(const TArray<FString>& Args, UWorld* World)
	{
		const double Far = (Args.Num() ? FCString::Atod(*Args[0]) : 6.0) * 100000.0;
		const FString Only = Args.Num() > 1 ? Args[1] : FString();
		int32 N = 0;
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			const FVector L = It->GetActorLocation();
			if (FVector2D(L.X, L.Y).Size() < Far || (!Only.IsEmpty() && !It->GetClass()->GetName().Contains(Only))) continue;
			if (++N <= 80) UE_LOG(LogWildreach, Log, TEXT("FAR %s (%s) at %s"), *It->GetName(), *It->GetClass()->GetName(), *L.ToCompactString());
		}
		UE_LOG(LogWildreach, Log, TEXT("FAR %d actors"), N);
	}
	/** Look checks: how many actors of each class, with where one of them stands (wr.ActorCensus). */
	void ActorCensus(const TArray<FString>& Args, UWorld* World)
	{
		TMap<FString, TPair<int32, FVector>> Count;
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			TPair<int32, FVector>& C = Count.FindOrAdd(It->GetClass()->GetName(), TPair<int32, FVector>(0, It->GetActorLocation()));
			++C.Key;
		}
		for (const TPair<FString, TPair<int32, FVector>>& P : Count) UE_LOG(LogWildreach, Log, TEXT("CENSUS %s x%d (one at %s)"), *P.Key, P.Value.Key, *P.Value.Value.ToCompactString());
	}
	/** Look checks: every visible thing whose bounds lie within Deg degrees of the view's centre line (wr.Ahead [deg]). */
	void Ahead(const TArray<FString>& Args, UWorld* World)
	{
		const APlayerController* PC = World->GetFirstPlayerController();
		if (!PC || !PC->PlayerCameraManager) return;
		const FVector From = PC->PlayerCameraManager->GetCameraLocation(), Dir = PC->PlayerCameraManager->GetCameraRotation().Vector();
		const float MaxDeg = Args.Num() ? FCString::Atof(*Args[0]) : 1.5f;
		int32 N = 0;
		for (TObjectIterator<UPrimitiveComponent> It; It; ++It)
		{
			UPrimitiveComponent* P = *It;
			if (!P || P->GetWorld() != World || !P->IsRegistered() || !P->IsVisible()) continue;
			const FVector To = P->Bounds.Origin - From;
			const float Dist = To.Size();
			if (Dist < 100.f) continue;
			const float Deg = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(To / Dist, Dir), -1.f, 1.f)));
			const float Spread = FMath::RadiansToDegrees(FMath::Atan(P->Bounds.SphereRadius / Dist));
			if (Deg - Spread > MaxDeg || P->Bounds.SphereRadius > 300000.f) continue;
			if (++N <= 60) UE_LOG(LogWildreach, Log, TEXT("AHEAD %.2f deg, %.0f m: %s . %s (%s) bounds %s"), Deg, Dist / 100.f, P->GetOwner() ? *P->GetOwner()->GetName() : TEXT("-"), *P->GetName(), *P->GetClass()->GetName(), *P->Bounds.BoxExtent.ToCompactString());
		}
		UE_LOG(LogWildreach, Log, TEXT("AHEAD %d found"), N);
	}
	static FAutoConsoleCommandWithWorldAndArgs AheadCmd(TEXT("wr.Ahead"), TEXT("Logs every visible thing within [deg] of the view's centre line."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Ahead));
	static FAutoConsoleCommandWithWorldAndArgs CensusCmd(TEXT("wr.ActorCensus"), TEXT("Logs how many actors of each class are in the world."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ActorCensus));
	static FAutoConsoleCommandWithWorldAndArgs FarCmd(TEXT("wr.FarActors"), TEXT("Logs every actor farther than Km from the middle, of a class holding the filter (wr.FarActors [km] [class])."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FarActors));
	static FAutoConsoleCommandWithWorldAndArgs FindTallCmd(TEXT("wr.FindTall"), TEXT("Logs every thin, tall visible thing (wr.FindTall [min metres])."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FindTall));
}
