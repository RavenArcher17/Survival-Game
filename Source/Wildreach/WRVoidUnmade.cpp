// The Unmade Place and the Descent lift (see WRVoidUnmade.h; cooks/biome-void.md 2.5).
#include "WRVoidUnmade.h"
#include "Wildreach.h"
#include "WRBuildLook.h"
#include "WRBuildLookKit.h"
#include "WRCharacter.h"
#include "WRCreature.h"
#include "WRFarm.h"
#include "WRFx.h"
#include "WRInventory.h"
#include "WRLand.h"
#include "WRPlayerController.h"
#include "WRPortalsInternal.h"
#include "WRResourceNode.h"
#include "WRSocial.h"
#include "WRSound.h"
#include "WRTuning.h"
#include "WRVoid.h"
#include "WRVoidWorld.h"
#include "WRGameState.h"
#include "WRToolMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "ProceduralMeshComponent.h"

namespace WRUnmadeImpl
{
	using WRLookKit::FSurf;
	using WRLookKit::FKit;
	float UmT(const TCHAR* Key, float F) { return WRTune(*FString::Printf(TEXT("voidUnmade.%s"), Key), F); }
	const FLinearColor UmDolo = FLinearColor(FColor(201, 195, 184));
	const FLinearColor UmViolet = FLinearColor(FColor(0x7B, 0x4F, 0xD6));

	/** The land's Great Rift: its centre (map m), radius (m), lip height (m). */
	bool UmRift(const FWRLandDef& D, FVector2D& C, float& R, float& Lip)
	{
		const FWRLandFeature* F = D.Feature(TEXT("great_rift"));
		if (!F || F->Levels.Num() == 0) return false;
		C = F->A;
		R = F->R;
		Lip = F->Levels[0] - F->LipDrop;
		return true;
	}
	FVector UmAt(const FWRLandDef& D, const FVector2D& M, float Lip, float Depth)
	{
		return D.ToWorld(M, Lip - Depth);
	}
	/** An angle (radians) about the rift's middle as the Old Island laid it, where the land's map moved it (slice 9: the
	 *  round island turned and mirrored the rift whole, FWRLandDef::WholeTurn; unchanged on the Old Island). */
	float UmAng(const FWRLandDef& D, float OldRad)
	{
		return FMath::DegreesToRadians(D.WholeTurn) + D.WholeSense * OldRad;
	}
	/** A place's own layout (an offset in cm along the Old Island's axes, a yaw) turned and mirrored the same way. */
	FVector UmOff(const FWRLandDef& D, const FVector& V)
	{
		const FVector2D O = D.WholeOffset(FVector2D(V.X, V.Y));
		return FVector(O.X, O.Y, V.Z);
	}
	FRotator UmRot(const FWRLandDef& D, const FRotator& R)
	{
		return FRotator(R.Pitch, D.WholeYaw(R.Yaw), R.Roll);
	}

	struct FUmNightMat { TWeakObjectPtr<UMaterialInstanceDynamic> M; FName Param; float Day = 0.f, Night = 0.f, Last = -1.f; };
	struct FUmNightLight { TWeakObjectPtr<ULightComponent> L; float Day = 0.f, Night = 0.f, Last = -1.f; };
	TArray<FUmNightMat>& UmNightMats() { static TArray<FUmNightMat> A; return A; }
	TArray<FUmNightLight>& UmNightLights() { static TArray<FUmNightLight> A; return A; }

	/** The stair's distance from the rift's middle (m) at an angle and depth: hugging the wall (its outer edge cut 0.1 m
	 *  into the wall's face), so it reads as cut into it wherever the wall comes in or stands back. */
	float UmStairR(const FWRLandDef& D, const FWRLandFeature& F, float Ang, float Down)
	{
		return WRVoidLook::HoleWallR(D, F, Ang, Down) - 1.75f;
	}
	constexpr float UmStairWidth = 3.7f;   // m across (the lining stands 0.5-1.6 m off the wall: 2 m or more to walk)
}
using namespace WRUnmadeImpl;

// ================================================================================================ the dark's looks

void WRVoidNight::Material(UMaterialInstanceDynamic* M, FName Param, float Day, float Night)
{
	if (!M) return;
	M->SetScalarParameterValue(Param, FMath::Lerp(Day, Night, Amount(M)));
	UmNightMats().Add({ M, Param, Day, Night, -1.f });
}

void WRVoidNight::Light(ULightComponent* L, float Day, float Night)
{
	if (!L) return;
	L->SetIntensity(FMath::Lerp(Day, Night, Amount(L)));
	UmNightLights().Add({ L, Day, Night, -1.f });
}

float WRVoidNight::Amount(const UObject* WorldContext)
{
	const AWRGameState* GS = AWRGameState::Get(WorldContext);
	return GS ? 1.f - FMath::Clamp(GS->GetDaylight(), 0.f, 1.f) : 0.f;
}

void WRVoidNight::Step(const UObject* WorldContext)
{
	const float N = Amount(WorldContext);
	TArray<FUmNightMat>& Mats = UmNightMats();
	for (int32 i = Mats.Num() - 1; i >= 0; --i)
	{
		UMaterialInstanceDynamic* M = Mats[i].M.Get();
		if (!M) { Mats.RemoveAtSwap(i); continue; }
		if (FMath::Abs(N - Mats[i].Last) < 0.004f) continue;
		Mats[i].Last = N;
		M->SetScalarParameterValue(Mats[i].Param, FMath::Lerp(Mats[i].Day, Mats[i].Night, N));
	}
	TArray<FUmNightLight>& Lights = UmNightLights();
	for (int32 i = Lights.Num() - 1; i >= 0; --i)
	{
		ULightComponent* L = Lights[i].L.Get();
		if (!L) { Lights.RemoveAtSwap(i); continue; }
		if (FMath::Abs(N - Lights[i].Last) < 0.004f) continue;
		Lights[i].Last = N;
		const float I = FMath::Lerp(Lights[i].Day, Lights[i].Night, N);
		L->SetIntensity(I);
		L->SetVisibility(I > 1.f);
	}
}

// ================================================================================================ the made shapes

UStaticMesh* WRVoidLook::Mesh(const TCHAR* Name)
{
	static TMap<FString, TWeakObjectPtr<UStaticMesh>> Cache;
	static TSet<FString> Failed;   // (logged once each, not once a stone)
	if (const TWeakObjectPtr<UStaticMesh>* Found = Cache.Find(Name)) if (Found->IsValid()) return Found->Get();
	if (Failed.Contains(Name)) return nullptr;
	UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Art/Gen/%s.%s"), Name, Name));
	if (!M)
	{
		Failed.Add(Name);
		UE_LOG(LogWildreach, Error, TEXT("VOID LOOK: /Game/Art/Gen/%s failed to load; it is not drawn (make it with Tools/art/void_meshes.py)"), Name);
		return nullptr;
	}
	Cache.Add(Name, M);
	return M;
}

UMaterialInterface* WRVoidLook::Stone(UObject* Outer, const FLinearColor& Tint)
{
	static TMap<FString, TWeakObjectPtr<UMaterialInterface>> Cache;
	const FString Key = (Outer ? Outer->GetPathName() : FString()) + Tint.ToString();
	if (const TWeakObjectPtr<UMaterialInterface>* Found = Cache.Find(Key)) if (Found->IsValid()) return Found->Get();
	UMaterialInterface* M = WRFoldLook::RockMat(Outer ? Outer : GetTransientPackage(), Tint);
	Cache.Add(Key, M);
	return M;
}

UMaterialInterface* WRVoidLook::Obsidian()
{
	static TWeakObjectPtr<UMaterialInterface> M;
	if (!M.IsValid())
	{
		M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Obsidian.M_Obsidian"));
		if (!M.IsValid()) UE_LOG(LogWildreach, Error, TEXT("VOID LOOK: /Game/Terrain/M_Obsidian failed to load; the glass takes the engine default"));
	}
	return M.Get();
}

UStaticMeshComponent* WRVoidLook::Place(AActor* Owner, USceneComponent* Parent, const TCHAR* Name, const FTransform& Local, UMaterialInterface* Mat, bool bCollide)
{
	const float Cull = 60000.f;
	UStaticMesh* Mesh = WRVoidLook::Mesh(Name);
	if (!Owner || !Mesh) return nullptr;
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
	C->SetStaticMesh(Mesh);
	C->SetupAttachment(Parent ? Parent : Owner->GetRootComponent());
	C->SetRelativeTransform(Local);
	if (Mat) for (int32 m = 0; m < FMath::Max(1, C->GetNumMaterials()); ++m) C->SetMaterial(m, Mat);
	C->SetCollisionProfileName(bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
	C->SetCanEverAffectNavigation(false);
	C->SetCullDistance(Cull);
	C->SetCachedMaxDrawDistance(Cull);
	C->RegisterComponent();
	return C;
}

const TCHAR* WRVoidLook::WallKind(float Ruin, int32 K, int32 Seed)
{
	const uint32 H = HashCombine(GetTypeHash(K * 7919 + 13), GetTypeHash(Seed * 104729 + 7));
	const float Pick = float(H % 1000u) / 1000.f;
	if (Ruin < 0.08f) return Pick < 0.8f ? TEXT("SM_VoidWall_A") : TEXT("SM_VoidWall_B");
	if (Ruin < 0.3f) return Pick < 0.25f ? TEXT("SM_VoidWall_A") : Pick < 0.85f ? TEXT("SM_VoidWall_B") : TEXT("SM_VoidWall_C");
	if (Ruin < 0.6f) return Pick < 0.6f ? TEXT("SM_VoidWall_B") : TEXT("SM_VoidWall_C");
	return Pick < 0.2f ? TEXT("SM_VoidWall_B") : TEXT("SM_VoidWall_C");
}

void WRVoidLook::Wall(AActor* Owner, USceneComponent* Parent, const FVector& A, const FVector& B, float H, float Thick, float Ruin, UMaterialInterface* Mat, bool bCollide, int32 Seed)
{
	const FVector2D D2(B.X - A.X, B.Y - A.Y);
	const float Len = D2.Size();
	if (Len < 20.f || H < 20.f) return;
	const FVector2D Dir = D2 / Len;
	const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
	const int32 N = FMath::Max(1, FMath::RoundToInt(Len / 400.f));
	const int32 Rows = FMath::Max(1, FMath::RoundToInt(H / 300.f));
	// (a thick wall is laid two or more stones across, each about a stone's depth, so its top stones do not stretch into
	// slabs; every other one turned end for end so their faces do not repeat)
	const int32 Across = FMath::Max(1, FMath::CeilToInt(Thick / 130.f));
	const float SegL = Len / N, RowH = H / Rows, Part = Thick / Across;
	const FVector2D Side(-Dir.Y, Dir.X);
	for (int32 i = 0; i < N; ++i)
	{
		const float T = (i + 0.5f) / N;
		const FVector At(A.X + D2.X * T, A.Y + D2.Y * T, FMath::Lerp(A.Z, B.Z, T));
		for (int32 a = 0; a < Across; ++a)
		{
			const FVector2D Off = Side * (-Thick * 0.5f + Part * (a + 0.5f));
			for (int32 r = 0; r < Rows; ++r)
			{
				const TCHAR* Kind = r < Rows - 1 ? TEXT("SM_VoidWall_A") : WallKind(Ruin, i * 5 + r + a * 3, Seed);
				Place(Owner, Parent, Kind, FTransform(FRotator(0.f, Yaw + (a % 2 ? 180.f : 0.f), 0.f), At + FVector(Off.X, Off.Y, r * RowH), FVector(SegL / 400.f, Part / 90.f, RowH / 300.f)), Mat, bCollide);
			}
		}
	}
}

float WRVoidLook::HoleWallR(const FWRLandDef& D, const FWRLandFeature& F, float Ang, float Down)
{
	// (AWRLand::BuildHoles: 160 columns, a row every Depth / Rows m; each point pushed out from the circle by noise. A
	// content land's walls stand 2 m in from its radius, where its ground land's cut starts: WRLandContentCutIn.)
	const int32 Cols = 160;
	const int32 Rows = FMath::Max(4, FMath::RoundToInt(F.Depth / 8.f));
	const float WallR = D.IsContentOnly() ? F.R - WRLandContentCutIn : F.R;
	const auto Push = [&](int32 c, int32 r)
	{
		if (r <= 0) return 0.f;
		const float Dn = F.Depth * FMath::Min(r, Rows) / Rows;
		const float A = 2.f * PI * (((c % Cols) + Cols) % Cols) / Cols;
		return D.Noise(FVector2D(A * 9.f, Dn / 14.f) + FVector2D(3.f, 7.f)) * 5.f + D.Noise(FVector2D(A * 31.f, Dn / 5.f)) * 1.6f + (Dn / F.Depth) * 6.f;
	};
	float A01 = Ang / (2.f * PI);
	A01 -= FMath::FloorToFloat(A01);
	const float Cf = A01 * Cols;
	const int32 C0 = FMath::FloorToInt(Cf);
	const float Fc = Cf - C0;
	const float Rf = FMath::Clamp(Down, 0.f, F.Depth) / F.Depth * Rows;
	const int32 R0 = FMath::Min(FMath::FloorToInt(Rf), Rows - 1);
	const float Fr = Rf - R0;
	const float P = FMath::Lerp(FMath::Lerp(Push(C0, R0), Push(C0 + 1, R0), Fc), FMath::Lerp(Push(C0, R0 + 1), Push(C0 + 1, R0 + 1), Fc), Fr);
	return WallR + P;
}

// ================================================================================================ the place

AWRUnmadePlace::AWRUnmadePlace()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.25f;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(false);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AWRUnmadePlace::Spawn(AWRLand* Land)
{
	const FWRLandDef* D = Land ? Land->Def() : nullptr;
	if (!D || Land->GetNetMode() == NM_Client || !D->Section(TEXT("unmade")).IsValid()) return;
	for (TActorIterator<AWRUnmadePlace> It(Land->GetWorld()); It; ++It) return;
	const FTransform T(D->Origin);
	if (AWRUnmadePlace* P = Land->GetWorld()->SpawnActorDeferred<AWRUnmadePlace>(AWRUnmadePlace::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		P->LandId = Land->LandId;
		P->FinishSpawning(T);
	}
	// The lift on the north lip (X5).
	const TArray<TSharedPtr<FJsonValue>>* Pois = nullptr;
	if (D->Json->TryGetArrayField(TEXT("pois"), Pois))
	{
		for (const TSharedPtr<FJsonValue>& V : *Pois)
		{
			const TSharedPtr<FJsonObject> O = V->AsObject();
			if (O->GetStringField(TEXT("kind")) != TEXT("descent_lift")) continue;
			FVector2D C; float R = 0.f, Lip = 0.f;
			if (!UmRift(*D, C, R, Lip)) break;
			const FVector2D A = WRLand::Vec2(O->TryGetField(TEXT("at")));
			const FVector2D Face = WRLand::Vec2(O->TryGetField(TEXT("face")));
			const FTransform LT(FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(Face.Y - A.Y, Face.X - A.X)), 0.f), D->GroundPoint(A));
			Land->GetWorld()->SpawnActor<AWRDescentLift>(AWRDescentLift::StaticClass(), LT);
		}
	}
}

void AWRUnmadePlace::BeginPlay()
{
	Super::BeginPlay();
	// (A client: the live land with the Unmade Place, the Old Island's or the round island's content land, slice 9; both are
	// in the list on every map.)
	if (LandId.IsNone()) for (const FWRLandDef& D : WRLand::All()) if (D.Section(TEXT("unmade")).IsValid() && WRLand::IsLive(D)) LandId = D.Id;
	if (LandId.IsNone()) for (const FWRLandDef& D : WRLand::All()) if (D.Section(TEXT("unmade")).IsValid() && !D.IsContentOnly()) LandId = D.Id;
	Build();
}

void AWRUnmadePlace::Build()
{
	const FWRLandDef* Dp = WRLand::Find(LandId);
	if (!Dp) return;
	const FWRLandDef& D = *Dp;
	FVector2D C; float R = 0.f, Lip = 0.f;
	if (!UmRift(D, C, R, Lip)) return;
	LipZ = D.Origin.Z + Lip * 100.f;
	Centre = D.ToWorld(C, Lip);
	RadiusCm = R * 100.f;
	const TSharedPtr<FJsonObject> UmSec = D.Section(TEXT("unmade"));
	const bool bDraw = GetNetMode() != NM_DedicatedServer;
	// (M_Rock's texture is ~0.03 of its tint: the old tints, 0.004-0.2, drew the whole pocket pitch black)
	UMaterialInterface* Stone = WRVoidLook::Stone(this, WRVoidLook::Dolo);
	UMaterialInterface* Dark = WRVoidLook::Stone(this, WRVoidLook::Rock * 0.2f);   // (the floating stones: paler, their sunlit tops read as white beads)
	UMaterialInterface* Glass = WRVoidLook::Obsidian();
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	const FWRLandFeature* Hole = D.Feature(TEXT("great_rift"));   // (never null: UmRift found it)

	// The Choir's Descent: 0.35 m steps cut into the north wall, 120 m down, spiralling round the rift. Each step hugs
	// the wall where it is at that depth (its outer edge in the rock), so it reads as cut into it.
	const float Rise = 0.35f;
	TArray<FTransform> Treads;
	{
		const float StairR = R - 6.f, Tread = 1.25f;
		const int32 N = FMath::CeilToInt(UmT(TEXT("stairDepth"), 120.f) / Rise);
		const float A0 = FMath::Atan2(-1.f, 0.f);   // the north lip (map -Y)
		for (int32 i = 0; i < N; ++i)
		{
			// (where the map moved the rift whole, slice 9: the stair starts under the Choir's Descent there and winds the
			// other way when the map mirrors the land)
			const float A = UmAng(D, A0 + i * Tread / StairR);
			const float Sr = UmStairR(D, *Hole, A, i * Rise);
			const FVector2D M = C + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Sr;
			const FVector P = UmAt(D, M, Lip, i * Rise + 0.15f);
			Treads.Add(FTransform(FRotator(0.f, FMath::RadiansToDegrees(A) + 90.f, 0.f), P, FVector(Tread * 1.04f, UmStairWidth, Rise)));
		}
	}
	// (its walls' strata, and the treads drawn in their beds: in M_Rock the treads read as pale slabs under a noon sun)
	if (bDraw) BuildLining(D, *Hole, Treads, Rise);
	// The treads' solid boxes, every machine (never drawn: BuildLining draws them; the walk is on these).
	if (Cube)
	{
		UInstancedStaticMeshComponent* Steps = NewObject<UInstancedStaticMeshComponent>(this);
		Steps->SetStaticMesh(Cube);
		Steps->SetupAttachment(RootComponent);
		Steps->SetCollisionProfileName(TEXT("BlockAll"));
		Steps->SetCanEverAffectNavigation(false);
		Steps->SetUsingAbsoluteLocation(true);
		Steps->SetUsingAbsoluteRotation(true);
		Steps->SetVisibility(false);
		Steps->RegisterComponent();
		for (const FTransform& T : Treads) Steps->AddInstance(T, true);
	}
	// The floating stones and the eight places.
	const TArray<TSharedPtr<FJsonValue>>* L = nullptr;
	if (!UmSec->TryGetArrayField(TEXT("pois"), L)) return;
	TMap<FString, FVector> Place;
	for (const TSharedPtr<FJsonValue>& V : *L)
	{
		const TSharedPtr<FJsonObject> O = V->AsObject();
		Place.Add(O->GetStringField(TEXT("id")), UmAt(D, WRLand::Vec2(O->TryGetField(TEXT("at"))), Lip, float(O->GetNumberField(TEXT("depth")))));
	}
	// The stair's foot (where the rock ends) and the tour between the places.
	{
		const float StairR = R - 6.f;
		const int32 N = FMath::CeilToInt(UmT(TEXT("stairDepth"), 120.f) / 0.35f);
		const float A = UmAng(D, FMath::Atan2(-1.f, 0.f) + N * 1.25f / StairR);
		const float Sr = UmStairR(D, *Hole, A, UmT(TEXT("stairDepth"), 120.f));
		Place.Add(TEXT("foot"), UmAt(D, C + FVector2D(FMath::Cos(A), FMath::Sin(A)) * (Sr - 3.f), Lip, UmT(TEXT("stairDepth"), 120.f)));
	}
	TArray<TPair<FString, FString>> Legs = { { TEXT("U1"), TEXT("U4") }, { TEXT("U4"), TEXT("U2") }, { TEXT("U2"), TEXT("U3") }, { TEXT("U3"), TEXT("U5") }, { TEXT("U5"), TEXT("U7") },
		{ TEXT("U7"), TEXT("U6") }, { TEXT("U6"), TEXT("U8") }, { TEXT("foot"), TEXT("U6") } };
	int32 Seed = 0;
	for (const TPair<FString, FString>& Leg : Legs)
	{
		const FVector* A = Place.Find(Leg.Key);
		const FVector* B = Place.Find(Leg.Value);
		if (!A || !B) continue;
		const float Dist = FVector::Dist2D(*A, *B);
		const int32 N = FMath::Max(FMath::CeilToInt(Dist / 520.f), FMath::CeilToInt(FMath::Abs(B->Z - A->Z) / 90.f));
		for (int32 k = 1; k < N; ++k)
		{
			const float T = float(k) / N;
			const FVector P = FMath::Lerp(*A, *B, T) + FVector(FMath::Sin(k * 1.7f + Seed) * 120.f, FMath::Cos(k * 1.3f + Seed) * 120.f, 0.f);
			// A flat-topped stone 3-4 m across, its voidglass keel showing below (the floating rule).
			const float S = 300.f + 80.f * FMath::Abs(FMath::Sin(k * 2.1f + Seed));
			WRFoldLook::Rock(this, RootComponent, (k + Seed) % 5, FVector(S, S * 0.9f, 140.f), P - FVector(0, 0, 120.f) - GetActorLocation(), FRotator(0.f, k * 37.f, 0.f), Dark, true, 0.f);
			if (bDraw) WRFoldLook::Shape(this, RootComponent, TEXT("Cone"), FVector(70.f, 70.f, 160.f + 60.f * (k % 3)), P - FVector(0, 0, 250.f) - GetActorLocation(), FRotator(180.f, 0.f, 0.f), Glass);
		}
		++Seed;
	}
	TArray<FWRLookBlock> Blocks;
	FKit K(FTransform::Identity, Blocks);
	const FSurf DoloS = FSurf::Stone(UmDolo, 0.85f), Ash = FSurf::Stone(FLinearColor(FColor(150, 146, 140)), 0.95f), GlassS = FSurf::Glaze(FLinearColor(0.004f, 0.0035f, 0.006f), 0.08f);
	const FSurf Lit = FSurf::Lit(UmViolet, 2.5f);
	// (Each place's own layout below is along the Old Island's axes; where the map moved the rift whole, slice 9, it turns
	// and mirrors with it: UmOff, UmRot, the platforms' yaws. Unchanged on the Old Island.)
	const auto Platform = [&](const FVector& P, float W, float L, float OldYaw)
	{
		// A slab of Choir paving on its rock body with a voidglass keel.
		const float Yaw = D.WholeYaw(OldYaw);
		WRFoldLook::Shape(this, RootComponent, TEXT("Cube"), FVector(W, L, 80.f), P - FVector(0, 0, 40.f) - GetActorLocation(), FRotator(0.f, Yaw, 0.f), Stone)->SetCollisionProfileName(TEXT("BlockAll"));
		if (bDraw)
		{
			// Its rock body: a torn-off boulder hanging point-down under the paving (an engine cone read as a funnel), the
			// voidglass keel grown out of its underside.
			const int32 Which = int32(FMath::Abs(P.X * 0.013f + P.Y * 0.007f)) % 6;
			WRFoldLook::Rock(this, RootComponent, Which, FVector(W * 1.02f, L * 1.02f, 520.f + 0.35f * FMath::Min(W, L)), P - FVector(0, 0, 70.f) - GetActorLocation(), FRotator(180.f, Yaw + 30.f, 0.f), Dark, false, 0.f);
			WRFoldLook::Shape(this, RootComponent, TEXT("Cone"), FVector(140.f, 140.f, 900.f), P - FVector(0, 0, 900.f + 0.3f * FMath::Min(W, L)) - GetActorLocation(), FRotator(180.f, 0.f, 0.f), Glass);
		}
	};
	const FVector LocalOf = GetActorLocation();
	// The Choir's dead (SM_VoidSeated_A, ash-grey), instanced.
	UInstancedStaticMeshComponent* Dead = nullptr;
	if (bDraw)
	{
		if (UStaticMesh* SeatedMesh = WRVoidLook::Mesh(TEXT("SM_VoidSeated_A")))   // (WRVoidLook::Mesh logs one missing)
		{
			Dead = NewObject<UInstancedStaticMeshComponent>(this);
			Dead->SetStaticMesh(SeatedMesh);
			Dead->SetupAttachment(RootComponent);
			Dead->SetMaterial(0, WRVoidLook::Stone(this, WRVoidLook::Ash));
			Dead->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Dead->SetCanEverAffectNavigation(false);
			Dead->RegisterComponent();
		}
	}
	if (const FVector* P = Place.Find(TEXT("U1")))
	{
		// U1, the Descent's foot: the landing ledge, the cage's rest, a rope anchor, a brazier.
		Platform(*P, 1200.f, 800.f, 0.f);
		K.Add(DoloS, FVector(80.f, 80.f, 120.f), *P - LocalOf + UmOff(D, FVector(300.f, 200.f, 60.f)), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		K.Add(Ash, FVector(120.f, 120.f, 20.f), *P - LocalOf + UmOff(D, FVector(300.f, 200.f, 128.f)), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		K.Add(DoloS, FVector(40.f, 40.f, 160.f), *P - LocalOf + UmOff(D, FVector(-400.f, -200.f, 80.f)), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		if (bDraw)
		{
			if (USceneComponent* F = WRFx::Attach(RootComponent, TEXT("brazier.fire"), NAME_None, 1.4f)) { F->SetUsingAbsoluteLocation(true); F->SetWorldLocation(*P + UmOff(D, FVector(300.f, 200.f, 150.f))); }
			WRFoldLook::Light(this, RootComponent, *P - LocalOf + UmOff(D, FVector(300.f, 200.f, 300.f)), FLinearColor(1.f, 0.6f, 0.3f), 3000.f, 1500.f);
		}
	}
	if (const FVector* P = Place.Find(TEXT("U2")))
	{
		// U2, the Seated Choir: 200 dead on floating terraces in a great curve facing one point of black, mouths open.
		for (int32 tier = 0; tier < 4; ++tier)
		{
			const float RR = 1400.f + 300.f * tier;
			Platform(*P + FVector(0, 0, tier * 120.f) + FVector(-RR, 0, 0) * 0.f, 2.f * RR * 0.6f, 280.f, 0.f);
			for (int32 s = 0; s < 50; ++s)
			{
				const float A = FMath::DegreesToRadians(-50.f + 100.f * s / 49.f);
				const FVector Seat = *P - LocalOf + UmOff(D, FVector(FMath::Cos(A) * RR * 0.5f - RR * 0.25f, FMath::Sin(A) * RR * 0.55f, tier * 120.f + 10.f));
				const float Yaw = D.WholeYaw(FMath::RadiansToDegrees(A) + 180.f);
				// A seat block, and one of the dead on it facing the point of black.
				K.Add(FSurf::Stone(FLinearColor(FColor(120, 116, 110)), 0.9f), FVector(52.f, 56.f, 42.f), Seat + FRotator(0.f, Yaw, 0.f).RotateVector(FVector(-6.f, 0.f, 21.f)), FRotator(0.f, Yaw, 0.f));
				if (Dead) Dead->AddInstance(FTransform(FRotator(0.f, Yaw, 0.f), Seat, FVector(0.95f + 0.1f * FMath::Frac(s * 0.37f + tier * 0.21f))));
			}
		}
		if (bDraw) WRFoldLook::Light(this, RootComponent, *P - LocalOf + FVector(0, 0, 900.f), UmViolet, 2500.f, 3500.f);
	}
	if (const FVector* P = Place.Find(TEXT("U3")))
	{
		// U3, the pool of the Fish That Isn't: a floating basin of black water reflecting stars that aren't there.
		Platform(*P, 1100.f, 1100.f, 0.f);
		K.Add(DoloS, FVector(900.f, 900.f, 60.f), *P - LocalOf + FVector(0, 0, 20.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		K.Add(GlassS, FVector(820.f, 820.f, 8.f), *P - LocalOf + FVector(0, 0, 52.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		for (int32 s = 0; s < 30; ++s) K.Add(FSurf::Lit(FLinearColor(0.9f, 0.88f, 1.f), 6.f), FVector(4.f, 4.f, 1.f), *P - LocalOf + UmOff(D, FVector(FMath::Sin(s * 2.3f) * 350.f, FMath::Cos(s * 1.9f) * 350.f, 57.f)));
	}
	if (const FVector* P = Place.Find(TEXT("U4")))
	{
		// U4, the Inverted Tower: a horn-tower hanging point-down from its floating foundation, a stair down to its mouth.
		Platform(*P, 900.f, 900.f, 0.f);
		// (a Choir horn-tower, SM_VoidHorn_A, hung upside down from its foundation: 24 m to its mouth)
		WRVoidLook::Place(this, RootComponent, TEXT("SM_VoidHorn_A"), FTransform(FRotator(180.f, D.WholeYaw(20.f), 0.f), *P - LocalOf - FVector(0, 0, 60.f), FVector(0.74f, 0.74f, 1.1f)), Stone, true);
		K.Add(Lit, FVector(160.f, 160.f, 10.f), *P - LocalOf - FVector(0, 0, 2480.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
	}
	if (const FVector* P = Place.Find(TEXT("U5")))
	{
		// U5, the rubble garden: floating stones on voidglass keels 1-2 m long, the richest voidglass (x2).
		Platform(*P, 1400.f, 1000.f, 15.f);
		if (HasAuthority())
		{
			for (int32 n = 0; n < 10; ++n)
			{
				const FVector NP = *P + UmOff(D, FVector(FMath::Cos(n * 0.63f) * 450.f, FMath::Sin(n * 0.63f) * 350.f, 0.f));
				if (AWRResourceNode* Node = GetWorld()->SpawnActorDeferred<AWRResourceNode>(AWRResourceNode::StaticClass(), FTransform(NP), nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
				{
					Node->ItemId = TEXT("voidglass");
					Node->Hits = 4;
					Node->PerHit = int32(UmT(TEXT("gardenPerHit"), 6.f));
					Node->RespawnSeconds = UmT(TEXT("gardenRespawn"), 1800.f);
					Node->GemChance = 0.f;
					Node->FinishSpawning(FTransform(NP));
				}
			}
		}
	}
	if (const FVector* P = Place.Find(TEXT("U6")))
	{
		// U6, the Riftmaw drift: a nest slab with three sleeping Riftmaws (the hardest Riftmaw fight).
		Platform(*P, 1800.f, 1400.f, 30.f);
		for (int32 b = 0; b < 14; ++b) K.Add(FSurf::Stone(FLinearColor(FColor(217, 207, 184)), 0.8f), FVector(80.f, 20.f, 14.f), *P - LocalOf + UmOff(D, FVector(FMath::Sin(b * 2.f) * 500.f, FMath::Cos(b * 1.5f) * 400.f, 10.f)), UmRot(D, FRotator(0.f, b * 41.f, 0.f)));
		// (Its Riftmaws are creatures: held off where the Wasteland comes by a map's own file, WRBiome::CreaturesHeld.)
		if (HasAuthority() && !WRBiome::CreaturesHeld(D.Biome))
		{
			const FTransform ST(*P + FVector(0, 0, 150.f));
			if (AWRCreatureSpawner* Sp = GetWorld()->SpawnActorDeferred<AWRCreatureSpawner>(AWRCreatureSpawner::StaticClass(), ST, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
			{
				Sp->CreatureId = TEXT("riftmaw");
				Sp->Count = 3;
				Sp->Radius = 500.f;
				Sp->RespawnSeconds = 3600.f;
				Sp->ActivationRadius = 9000.f;
				Sp->bTraceGround = true;
				Sp->FinishSpawning(ST);
			}
		}
	}
	if (const FVector* P = Place.Find(TEXT("U7")))
	{
		// U7, the Cantor's reliquary: a small sealed chapel on its own stone, a stone box inside.
		Platform(*P, 1000.f, 1000.f, 0.f);
		const FRotator Square = UmRot(D, FRotator::ZeroRotator);
		// Three coursed walls (SM_VoidWall_*, colliding as laid) and a roof slab; open at the -X end.
		const FVector Pl = *P - LocalOf;
		for (const float Side : { -1.f, 1.f }) WRVoidLook::Wall(this, RootComponent, Pl + UmOff(D, FVector(-300.f, Side * 300.f, 0.f)), Pl + UmOff(D, FVector(300.f, Side * 300.f, 0.f)), 400.f, 50.f, 0.f, Stone, true, 7 + int32(Side));
		WRVoidLook::Wall(this, RootComponent, Pl + UmOff(D, FVector(300.f, -320.f, 0.f)), Pl + UmOff(D, FVector(300.f, 320.f, 0.f)), 400.f, 50.f, 0.f, Stone, true, 9);
		WRFoldLook::Shape(this, RootComponent, TEXT("Cube"), FVector(700.f, 720.f, 40.f), Pl + FVector(0, 0, 420.f), Square, Stone);
		K.Add(DoloS, FVector(160.f, 80.f, 80.f), *P - LocalOf + UmOff(D, FVector(150.f, 0, 40.f)), Square);
		if (HasAuthority())
		{
			TArray<FWRItemStack> Cache;
			Cache.Add(FWRInventoryRules::MakeInstance(TEXT("void_essence")));
			Cache[0].Count = int32(UmT(TEXT("reliquaryEssence"), 6.f));
			if (AWRLootBag* Bag = AWRLootBag::Spill(GetWorld(), *P + UmOff(D, FVector(150.f, 0, 100.f)), FString(), Cache)) Bag->bOwnerOnly = false;
		}
	}
	if (const FVector* P = Place.Find(TEXT("U8")))
	{
		// U8, the last note: the farthest stone, and one woman standing alone at its edge holding a carved stone up toward
		// the black, as if offering it.
		U8 = *P;
		Platform(*P, 700.f, 600.f, 0.f);
		const FVector F = *P - LocalOf + UmOff(D, FVector(250.f, 0, 0));
		// (a Choir statue's figure, SM_VoidWatcher_A at life size: her arm out over the edge, the stone in her hand)
		WRVoidLook::Place(this, RootComponent, TEXT("SM_VoidWatcher_A"), FTransform(UmRot(D, FRotator::ZeroRotator), F, FVector(0.52f)), WRVoidLook::Stone(this, WRVoidLook::Ash), true);
		K.Add(FSurf::Stone(FLinearColor(0.15f, 0.14f, 0.15f), 0.6f), FVector(16.f, 14.f, 12.f), F + UmOff(D, FVector(57.f, 15.f, 143.f)), UmRot(D, FRotator::ZeroRotator));
		if (bDraw) WRFoldLook::Light(this, RootComponent, F + FVector(0, 0, 400.f), FLinearColor(0.85f, 0.82f, 1.f), 1500.f, 900.f);
	}
	if (bDraw && Blocks.Num()) FWRBuildLook::Spawn(this, RootComponent, Blocks, FLinearColor(FColor(150, 146, 140)), false);
}

void AWRUnmadePlace::BuildLining(const FWRLandDef& D, const FWRLandFeature& F, const TArray<FTransform>& Treads, float Rise)
{
	// The rift's walls as rock. AWRLand::BuildHoles lays them as one dark face pushed in and out by noise (it read flat
	// black). Over it, a face of strata: beds 0.4-9 m thick, each its own stone (ash soil at the lip, pale dolomite, grey
	// limestone, dark basalt, rust-stained beds, thin voidglass seams), each standing its own way out with a ledge where
	// it meets the next, jointed top to bottom; voidglass running down from the lip; darker deeper. It stands 0.3-1.9 m
	// proud of BuildHoles' walls (whose collision stays the rift's), in M_CaveRock (colour and roughness in the vertex
	// colour, as the caves').
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_CaveRock.M_CaveRock"));
	if (!Base) UE_LOG(LogWildreach, Error, TEXT("VOID the Great Rift: /Game/Terrain/M_CaveRock failed to load; its walls and stair are not dressed"));
	if (!Base || F.Depth <= 0.f) return;
	struct FBed { float Top = 0.f, Bot = 0.f, Out = 1.f, Slant = 0.f, Joint = 6.f, Phase = 0.f; FLinearColor C; float Rough = 0.85f; };
	FRandomStream Rs(D.Seed * 31 + 977);
	const auto Lin = [](uint8 R, uint8 G, uint8 B) { return FLinearColor(FColor(R, G, B)); };
	const FLinearColor Kinds[] = { Lin(168, 160, 148), Lin(132, 128, 121), Lin(64, 62, 61), Lin(122, 100, 82), Lin(146, 140, 131), Lin(92, 90, 88) };
	TArray<FBed> Beds;
	const float Bottom = F.Depth + 4.f;
	for (float Z = 0.f; Z < Bottom;)
	{
		FBed B;
		B.Top = Z;
		const bool bSeam = Beds.Num() > 2 && Rs.FRand() < 0.14f;
		const float Th = Beds.Num() == 0 ? 1.6f : bSeam ? Rs.FRandRange(0.35f, 0.9f) : Beds.Num() < 4 ? Rs.FRandRange(1.5f, 4.f) : Rs.FRandRange(2.5f, 9.f);
		B.Bot = FMath::Min(Bottom, Z + Th);
		B.Out = bSeam ? Rs.FRandRange(0.3f, 0.5f) : Rs.FRandRange(0.55f, 1.6f);
		B.Slant = Rs.FRandRange(-0.35f, 0.35f);
		B.Joint = Rs.FRandRange(3.5f, 8.5f);
		B.Phase = Rs.FRand();
		B.C = Beds.Num() == 0 ? Lin(118, 112, 104) : bSeam ? Lin(16, 14, 22) : Kinds[Rs.RandRange(0, UE_ARRAY_COUNT(Kinds) - 1)];
		B.Rough = bSeam ? 0.25f : Rs.FRandRange(0.78f, 0.95f);
		Beds.Add(B);
		Z = B.Bot;
	}
	// Rows: each bed's top and bottom a hand apart (the ledge where they meet), every ~2.2 m between, the lip just over.
	TArray<float> Downs = { -0.35f };
	for (const FBed& B : Beds)
	{
		Downs.Add(B.Top + 0.1f);
		const int32 Inner = FMath::Max(0, FMath::FloorToInt((B.Bot - B.Top - 0.2f) / 2.2f));
		for (int32 k = 1; k <= Inner; ++k) Downs.Add(FMath::Lerp(B.Top + 0.1f, B.Bot - 0.1f, float(k) / (Inner + 1)));
		Downs.Add(B.Bot - 0.1f);
	}
	const auto BedAt = [&](float Down) -> const FBed&
	{
		for (const FBed& B : Beds) if (Down < B.Bot) return B;
		return Beds.Last();
	};
	const int32 Cols = 480;
	const float WallR = D.IsContentOnly() ? F.R - WRLandContentCutIn : F.R;
	const int32 NR = Downs.Num();
	const FVector Me = GetActorLocation();
	TArray<FVector> V;
	TArray<FColor> Col;
	TArray<FVector2D> UV0, UV1, UV2;
	V.Reserve(NR * (Cols + 1));
	TArray<float> Tops;
	for (int32 c = 0; c <= Cols; ++c)
	{
		const float Ang = 2.f * PI * (c % Cols) / Cols;
		Tops.Add(D.Height(F.A + FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * WallR));
	}
	for (int32 r = 0; r < NR; ++r)
	{
		const float Down = Downs[r];
		for (int32 c = 0; c <= Cols; ++c)
		{
			const float Ang = 2.f * PI * (c % Cols) / Cols;
			const FVector2D Dir(FMath::Cos(Ang), FMath::Sin(Ang));
			float Rr = WallR - 0.25f, Rough = 0.95f;
			FLinearColor Cc = Lin(118, 112, 104);
			if (Down >= 0.f)
			{
				const FBed& B = BedAt(Down);
				const float InBed = (Down - B.Top) / FMath::Max(0.2f, B.Bot - B.Top);
				// joints: V-cracks round the wall every few metres (each bed its own), the face set back into them
				const float Around = Ang * WallR / B.Joint + B.Phase + 0.35f * D.Noise(FVector2D(Ang * 40.f, Down / 6.f) + FVector2D(11.f, 5.f));
				const float Fj = Around - FMath::FloorToFloat(Around);
				const float Crack = FMath::Max(0.f, 1.f - FMath::Min(Fj, 1.f - Fj) * B.Joint / 0.9f);
				const float Grain = 0.22f * D.Noise(FVector2D(Ang * 90.f, Down / 2.f) + FVector2D(2.f, 9.f)) + 0.12f * D.Noise(FVector2D(Ang * 260.f, Down / 0.8f));
				const float Out = FMath::Clamp(B.Out + B.Slant * (InBed - 0.5f) + Grain - 0.45f * Crack, 0.3f, 1.9f);
				Rr = WRVoidLook::HoleWallR(D, F, Ang, Down) - Out;
				// its stone: the bed's, varied, the joints dark; voidglass streaks down from the lip; darker deeper
				Cc = B.C * (0.88f + 0.24f * (0.5f + 0.5f * D.Noise(FVector2D(Ang * 25.f, Down / 3.f) + FVector2D(7.f, 1.f))));
				Cc *= 1.f - 0.45f * Crack;
				const float Streak = FMath::Clamp((D.Noise(FVector2D(Ang * 34.f, 0.5f)) - 0.45f) * 4.f, 0.f, 1.f) * FMath::Clamp(1.f - Down / 16.f, 0.f, 1.f);
				Cc = FMath::Lerp(Cc, Lin(16, 14, 22), Streak * 0.85f);
				Cc *= FMath::Lerp(1.f, 0.5f, FMath::Clamp(Down / F.Depth, 0.f, 1.f));
				Rough = FMath::Lerp(B.Rough, 0.3f, Streak);
			}
			V.Add(D.ToWorld(F.A + Dir * Rr, Tops[c] - Down) - Me);
			Col.Add(FWRToolMesh::Pack(Cc, Rough));
			UV0.Add(FVector2D(c * 2.f, Down / 4.f));
			UV1.Add(FVector2D::ZeroVector);
			UV2.Add(FVector2D(0.f, 1.f));   // (M_CaveRock: far from any glowing seam)
		}
	}
	// Normals from the grid (into the rift); the triangles wound as BuildHoles' (facing in).
	TArray<FVector> N;
	N.SetNum(V.Num());
	const FVector Mid = D.ToWorld(F.A, 0.f) - Me;
	for (int32 r = 0; r < NR; ++r)
	{
		for (int32 c = 0; c <= Cols; ++c)
		{
			const int32 I = r * (Cols + 1) + c;
			const FVector Tc = V[r * (Cols + 1) + FMath::Min(c + 1, Cols)] - V[r * (Cols + 1) + FMath::Max(c - 1, 0)];
			const FVector Tr = V[FMath::Min(r + 1, NR - 1) * (Cols + 1) + c] - V[FMath::Max(r - 1, 0) * (Cols + 1) + c];
			FVector Nn = FVector::CrossProduct(Tc, Tr).GetSafeNormal();
			const FVector In = Mid - V[I];
			if (FVector::DotProduct(Nn, FVector(In.X, In.Y, 0.f)) < 0.f) Nn = -Nn;
			N[I] = Nn;
		}
	}
	TArray<int32> Tris;
	Tris.Reserve(NR * Cols * 6);
	for (int32 r = 0; r + 1 < NR; ++r)
	{
		for (int32 c = 0; c < Cols; ++c)
		{
			const int32 A = r * (Cols + 1) + c, B = A + 1, C = A + Cols + 1, E = C + 1;
			Tris.Append({ A, E, B, A, C, E });
		}
	}
	UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(this);
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->CreateMeshSection(0, V, Tris, N, UV0, UV1, UV2, UV0, Col, TArray<FProcMeshTangent>(), false);
	UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Base, this);
	Mesh->SetMaterial(0, Mat);

	// The stair's treads, cut in the same beds (each the stone of the bed it is cut through, darker deeper, its seams
	// dark basalt), and worn: the rift edge of each broken back in a chamfer, the top a hand lower in its middle-front,
	// each a little off true. Drawn over the solid boxes Build lays (same top, same reach), darker than the wall face
	// itself, as the sun falls flat on them.
	TArray<FVector> Tv, Tn;
	TArray<FColor> Tc;
	TArray<FVector2D> T0, T1, T2;
	TArray<int32> Tt;
	const auto Quad = [&](const FVector& A, const FVector& B, const FVector& Cq, const FVector& Dq, const FColor& Cc)
	{
		// (a face A-B-C-D wound either way; its normal turned out of the tread's middle, set below by the caller's order)
		const FVector Nq = FVector::CrossProduct(B - A, Dq - A).GetSafeNormal();
		const int32 I = Tv.Num();
		for (const FVector& P : { A, B, Cq, Dq })
		{
			Tv.Add(P);
			Tn.Add(Nq);
			Tc.Add(Cc);
			// (a world-space projection on the face's plane, the lining's texture size)
			const FVector W = P + Me;
			T0.Add(FMath::Abs(Nq.Z) > 0.6f ? FVector2D(W.X, W.Y) / 400.f : FVector2D((W.X + W.Y) / 400.f, W.Z / 400.f));
			T1.Add(FVector2D::ZeroVector);
			T2.Add(FVector2D(0.f, 1.f));
		}
		Tt.Append({ I, I + 2, I + 1, I, I + 3, I + 2 });
	};
	for (int32 i = 0; i < Treads.Num(); ++i)
	{
		const FTransform& X = Treads[i];
		const FVector S = X.GetScale3D() * 50.f;   // half sizes, cm (the boxes are the engine's 1 m cube scaled)
		const float Down = i * Rise;
		const FBed& B = BedAt(Down);
		const float Nz = 0.5f + 0.5f * D.Noise(FVector2D(i * 0.71f, 3.f));
		FLinearColor Cc = (B.Rough < 0.3f ? Lin(64, 62, 61) : B.C) * (0.84f + 0.24f * Nz);
		Cc *= FMath::Lerp(1.f, 0.5f, FMath::Clamp(Down / F.Depth, 0.f, 1.f)) * 0.62f;
		const FColor Pc = FWRToolMesh::Pack(Cc, 0.93f);
		const FColor Pd = FWRToolMesh::Pack(Cc * 0.7f, 0.95f);   // (the worn edge and the riser, in their own shade)
		// Local frame: X along the stair, +Y to the rift's middle (the open edge), Z up. Off true by half a degree or so (a few cm at its ends: feet stay on it).
		const FTransform R(FRotator(0.6f * D.Noise(FVector2D(i * 0.37f, 1.f)), X.Rotator().Yaw, 0.6f * D.Noise(FVector2D(i * 0.53f, 2.f))), X.GetLocation() - Me);
		const float Ch = 6.f + 5.f * Nz, Wear = 1.5f + 2.5f * (1.f - Nz);
		const auto At = [&](float Lx, float Ly, float Lz) { return R.TransformPosition(FVector(Lx, Ly, Lz)); };
		const float L = S.X, Wb = -S.Y, Wf = S.Y, Zt = S.Z, Zb = -S.Z;
		// top (worn a hand lower at the open edge), the chamfer, the open edge's face, the bottom
		Quad(At(-L, Wb, Zt), At(-L, Wf - Ch, Zt - Wear), At(L, Wf - Ch, Zt - Wear), At(L, Wb, Zt), Pc);
		Quad(At(-L, Wf - Ch, Zt - Wear), At(-L, Wf, Zt - Ch - Wear), At(L, Wf, Zt - Ch - Wear), At(L, Wf - Ch, Zt - Wear), Pd);
		Quad(At(-L, Wf, Zt - Ch - Wear), At(-L, Wf, Zb), At(L, Wf, Zb), At(L, Wf, Zt - Ch - Wear), Pd);
		Quad(At(-L, Wf, Zb), At(-L, Wb, Zb), At(L, Wb, Zb), At(L, Wf, Zb), Pd);
		// the ends (the riser that shows where the next step stands lower)
		for (const float E : { -1.f, 1.f })
		{
			const float Ex = E * L;
			Quad(At(Ex, Wb, Zt), At(Ex, Wb, Zb), At(Ex, Wf, Zb), At(Ex, Wf, Zt - Ch - Wear), Pd);
			Quad(At(Ex, Wb, Zt), At(Ex, Wf, Zt - Ch - Wear), At(Ex, Wf - Ch, Zt - Wear), At(Ex, Wf - Ch, Zt - Wear), Pd);
		}
	}
	// (each face's normal turned out of its tread: the quads above are wound by hand and some come out inward)
	for (int32 q = 0; q < Tv.Num(); q += 4)
	{
		const int32 Tr = q / 4 / 8;
		const FVector Ctr = Treads[FMath::Min(Tr, Treads.Num() - 1)].GetLocation() - Me;
		const FVector Fc = (Tv[q] + Tv[q + 1] + Tv[q + 2] + Tv[q + 3]) * 0.25f;
		if (FVector::DotProduct(Tn[q], Fc - Ctr) < 0.f)
		{
			for (int32 k = 0; k < 4; ++k) Tn[q + k] = -Tn[q + k];
			const int32 Ti = q / 4 * 6;
			Swap(Tt[Ti + 1], Tt[Ti + 2]);
			Swap(Tt[Ti + 4], Tt[Ti + 5]);
		}
	}
	if (Tv.Num())
	{
		Mesh->CreateMeshSection(1, Tv, Tt, Tn, T0, T1, T2, T0, Tc, TArray<FProcMeshTangent>(), false);
		Mesh->SetMaterial(1, Mat);
	}
	Mesh->RegisterComponent();
	UE_LOG(LogWildreach, Log, TEXT("VOID the Great Rift's walls dressed: %d beds, %d x %d points, %d stair treads"), Beds.Num(), Cols + 1, NR, Treads.Num());
}

void AWRUnmadePlace::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// Every machine that draws: the looks that come with the dark (the rift's shaft and haze, the Beacon's cone).
	if (GetNetMode() != NM_DedicatedServer) WRVoidNight::Step(this);
	if (!HasAuthority() || LipZ == 0.f) return;
	// Inside the pocket the drain is x1.5 (the passes apply); reaching the last note is Maren's fifth quest.
	const float Top = LipZ - UmT(TEXT("top"), 5000.f);
	for (TActorIterator<AWRCharacter> It(GetWorld()); It; ++It)
	{
		// Only inside the Great Rift itself: InHole alone is true in every land's caves (the Crystal and Fungal caverns
		// sit below the lip too), which drained anyone exploring them to death (landmarks audit 11-18).
		if (!It->IsAlive() || !WRLand::InHole(It->GetActorLocation()) || It->GetActorLocation().Z > Top) continue;
		if (RadiusCm <= 0.f || FVector::Dist2D(It->GetActorLocation(), Centre) > RadiusCm + UmT(TEXT("drainMargin"), 2000.f)) continue;
		const float Mult = WRVoid::RiftDrainMult(*It);
		if (Mult > 0.f) WRVoid::LoseMaxHealth(*It, WRTune(TEXT("void.riftDrain"), 2.f) * UmT(TEXT("drainMult"), 1.5f) * Mult * DeltaSeconds, this, true);
		if (!U8.IsZero() && FVector::Dist(It->GetActorLocation(), U8) < UmT(TEXT("lastNoteReach"), 800.f) && It->GetPlayerState())
		{
			const FString Who = It->GetPlayerState()->GetPlayerName();
			if (!ReachedLastNote.Contains(Who))
			{
				ReachedLastNote.Add(Who);
				WRVoidWorld::QuestEvent(*It, TEXT("last_note"));
				if (AWRPlayerController* PC = Cast<AWRPlayerController>(It->GetController())) PC->ClientNotify(TEXT("The last note: she holds it out to the black, still."));
			}
		}
	}
}

// ================================================================================================ the Descent lift

AWRDescentLift::AWRDescentLift()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(false);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AWRDescentLift::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWRDescentLift, bRepaired);
	DOREPLIFETIME(AWRDescentLift, CageDepth);
	DOREPLIFETIME(AWRDescentLift, Moving);
}

AWRDescentLift* AWRDescentLift::Find(const UWorld* World)
{
	if (!World) return nullptr;
	for (TActorIterator<AWRDescentLift> It(World); It; ++It) return *It;
	return nullptr;
}

void AWRDescentLift::BeginPlay()
{
	Super::BeginPlay();
	Drop = UmT(TEXT("liftDrop"), 100.f);
	// The jib reaches out far enough that the cage hangs clear of the rift's walls (and their rock) all the way down:
	// the nearest the walls come in under it, less the rock's 1.9 m and the cage's half width and a hand.
	for (const FWRLandDef& D : WRLand::All())
	{
		if (!D.Section(TEXT("unmade")).IsValid() || !WRLand::IsLive(D)) continue;
		const FWRLandFeature* F = D.Feature(TEXT("great_rift"));
		if (!F) break;
		const FVector2D Me = D.ToMap(GetActorLocation());
		const FVector2D Out = Me - F->A;
		const float Dist = Out.Size();
		const float Ang = FMath::Atan2(Out.Y, Out.X);
		float Wall = 1e6f;
		for (float Dn = 0.f; Dn <= Drop + 4.f; Dn += 2.f) Wall = FMath::Min(Wall, WRVoidLook::HoleWallR(D, *F, Ang, Dn));
		JibX = FMath::Clamp((Dist - (Wall - 1.9f - 1.75f - 0.4f)) * 100.f, 340.f, 1400.f);
		break;
	}
	Build();
}

void AWRDescentLift::Build()
{
	// Local frame: X out over the rift (the jib reaches that way). On the lip: two stone bearing blocks carrying an iron
	// axle; on it the timber drum 2 m across with a ratchet wheel at one end and its pawl on a pin; a crank handle at each
	// end; a cantilevered timber jib over the edge with a sheave at its tip; the rope from the drum over the sheave down to
	// a basket cage of iron straps. Snapped, a frayed end hangs from the sheave and the cage rests at the bottom.
	// (M_Rock's texture is ~0.03 of its tint: the old tints drew the winch black; the timber is the build kit's planks)
	UMaterialInterface* Stone = WRVoidLook::Stone(this, WRVoidLook::Dolo);
	UMaterialInterface* Wood = WRVoidLook::Stone(this, FLinearColor(2.4f, 2.15f, 1.85f));   // weathered grey timber (the build kit's planks drew bright orange)
	UMaterialInterface* Iron = WRVoidLook::Stone(this, WRVoidLook::Iron);
	UMaterialInterface* Hemp = WRVoidLook::Stone(this, FLinearColor(5.2f, 4.4f, 3.0f));
	const auto S = [&](USceneComponent* Parent, const TCHAR* Shape, const FVector& Size, const FVector& At, const FRotator& Rot, UMaterialInterface* M, bool bCollide)
	{
		UStaticMeshComponent* C = WRFoldLook::Shape(this, Parent, Shape, Size, At, Rot, M);
		if (C && bCollide) { C->SetCollisionProfileName(TEXT("BlockAll")); C->SetMobility(EComponentMobility::Movable); }
		return C;
	};
	for (const float Side : { -1.f, 1.f }) S(RootComponent, TEXT("Cube"), FVector(80.f, 70.f, 160.f), FVector(-200.f, Side * 160.f, 80.f), FRotator::ZeroRotator, Stone, true);
	S(RootComponent, TEXT("Cylinder"), FVector(14.f, 14.f, 380.f), FVector(-200.f, 0, 150.f), FRotator(0.f, 0.f, 90.f), Iron, false);
	Drum = NewObject<USceneComponent>(this);
	Drum->SetupAttachment(RootComponent);
	Drum->SetRelativeLocation(FVector(-200.f, 0, 150.f));
	Drum->RegisterComponent();
	S(Drum, TEXT("Cylinder"), FVector(200.f, 200.f, 220.f), FVector::ZeroVector, FRotator(0.f, 0.f, 90.f), Wood, false);
	for (int32 r = 0; r < 12; ++r) S(Drum, TEXT("Cube"), FVector(16.f, 230.f, 10.f), FRotator(r * 30.f, 0.f, 0.f).RotateVector(FVector(0, 0, 100.f)), FRotator(r * 30.f, 0.f, 0.f), Wood, false);
	S(Drum, TEXT("Cylinder"), FVector(240.f, 240.f, 12.f), FVector(0, 125.f, 0), FRotator(0.f, 0.f, 90.f), Iron, false);   // the ratchet wheel
	for (int32 t = 0; t < 16; ++t) S(Drum, TEXT("Cone"), FVector(16.f, 12.f, 20.f), FVector(0, 125.f, 0) + FRotator(t * 22.5f, 0.f, 0.f).RotateVector(FVector(0, 0, 125.f)), FRotator(t * 22.5f, 0.f, 0.f), Iron, false);
	for (const float Side : { -1.f, 1.f })
	{
		S(Drum, TEXT("Cube"), FVector(12.f, 12.f, 70.f), FVector(0, Side * 190.f, 35.f), FRotator::ZeroRotator, Iron, false);
		S(Drum, TEXT("Cylinder"), FVector(10.f, 10.f, 40.f), FVector(0, Side * 210.f, 70.f), FRotator(0.f, 0.f, 90.f), Wood, false);
	}
	Pawl = NewObject<USceneComponent>(this);
	Pawl->SetupAttachment(RootComponent);
	Pawl->SetRelativeLocation(FVector(-200.f, 125.f, 290.f));
	Pawl->RegisterComponent();
	S(Pawl, TEXT("Cube"), FVector(50.f, 10.f, 10.f), FVector(20.f, 0, 0), FRotator(-25.f, 0.f, 0.f), Iron, false);
	// The jib: two timbers raking out over the edge from the post to the sheave (as far out as the walls need), a brace
	// under them from the post's foot, a sheave at the tip.
	const FVector Heel(-150.f, 0.f, 300.f), Tip(JibX, 0.f, 400.f);
	const FVector Run = Tip - Heel;
	for (const float Side : { -1.f, 1.f }) S(RootComponent, TEXT("Cube"), FVector(Run.Size() + 40.f, 24.f, 24.f), (Heel + Tip) * 0.5f + FVector(0, Side * 40.f, 0), Run.Rotation(), Wood, false);
	const FVector BraceA(-120.f, 0.f, 40.f), BraceB = FMath::Lerp(Heel, Tip, 0.55f) - FVector(0, 0, 14.f);
	S(RootComponent, TEXT("Cube"), FVector((BraceB - BraceA).Size(), 20.f, 20.f), (BraceA + BraceB) * 0.5f, (BraceB - BraceA).Rotation(), Wood, false);
	S(RootComponent, TEXT("Cube"), FVector(24.f, 24.f, 330.f), FVector(-150.f, 0, 165.f), FRotator(0.f, 0.f, 0.f), Wood, false);
	S(RootComponent, TEXT("Cylinder"), FVector(60.f, 60.f, 20.f), FVector(JibX, 0, 390.f), FRotator(0.f, 0.f, 90.f), Iron, false);
	Rope = NewObject<USceneComponent>(this);
	Rope->SetupAttachment(RootComponent);
	Rope->SetRelativeLocation(FVector(JibX, 0, 360.f));
	Rope->RegisterComponent();
	S(Rope, TEXT("Cylinder"), FVector(5.f, 5.f, 100.f), FVector(0, 0, -50.f), FRotator::ZeroRotator, Hemp, false);
	SnappedRope = NewObject<USceneComponent>(this);
	SnappedRope->SetupAttachment(RootComponent);
	SnappedRope->SetRelativeLocation(FVector(JibX, 0, 360.f));
	SnappedRope->RegisterComponent();
	S(SnappedRope, TEXT("Cylinder"), FVector(5.f, 5.f, 300.f), FVector(0, 0, -150.f), FRotator::ZeroRotator, Hemp, false);
	for (int32 f = 0; f < 4; ++f) S(SnappedRope, TEXT("Cone"), FVector(4.f, 4.f, 30.f), FVector(FMath::Sin(float(f)) * 4.f, FMath::Cos(float(f)) * 4.f, -310.f), FRotator(180.f + 15.f * f, 90.f * f, 0.f), Hemp, false);
	// The basket cage: a floor and iron straps, open on the jib side (4 can ride).
	Cage = NewObject<USceneComponent>(this);
	Cage->SetupAttachment(RootComponent);
	Cage->SetMobility(EComponentMobility::Movable);
	Cage->SetRelativeLocation(FVector(JibX, 0, 0.f));
	Cage->RegisterComponent();
	S(Cage, TEXT("Cube"), FVector(320.f, 320.f, 20.f), FVector(0, 0, -10.f), FRotator::ZeroRotator, Wood, true);
	for (int32 p = 0; p < 4; ++p)
	{
		const FVector Corner((p & 1 ? 1.f : -1.f) * 150.f, (p & 2 ? 1.f : -1.f) * 150.f, 110.f);
		S(Cage, TEXT("Cube"), FVector(10.f, 10.f, 220.f), Corner, FRotator::ZeroRotator, Iron, false);
	}
	for (const float Side : { -1.f, 1.f }) S(Cage, TEXT("Cube"), FVector(320.f, 8.f, 120.f), FVector(0, Side * 155.f, 60.f), FRotator::ZeroRotator, Iron, true);
	S(Cage, TEXT("Cube"), FVector(8.f, 320.f, 120.f), FVector(155.f, 0, 60.f), FRotator::ZeroRotator, Iron, true);
	S(Cage, TEXT("Cube"), FVector(320.f, 320.f, 8.f), FVector(0, 0, 220.f), FRotator::ZeroRotator, Iron, false);
	ShownDepth = CageDepth;
}

FVector AWRDescentLift::CageTop() const
{
	return GetActorTransform().TransformPosition(FVector(JibX, 0, -ShownDepth * 100.f));
}

bool AWRDescentLift::NearCrank(const FVector& At) const
{
	return FVector::Dist(GetActorTransform().TransformPosition(FVector(-200.f, 0, 100.f)), At) < 350.f;
}

bool AWRDescentLift::InCage(const FVector& At) const
{
	const FVector L = GetActorTransform().InverseTransformPosition(At);
	return FMath::Abs(L.X - JibX) < 190.f && FMath::Abs(L.Y) < 190.f && FMath::Abs(L.Z + CageDepth * 100.f - 90.f) < 250.f;
}

bool AWRDescentLift::PromptFor(const FVector& At, FString& OutVerb) const
{
	if (!NearCrank(At) && !InCage(At)) return false;
	if (!bRepaired)
	{
		if (!NearCrank(At)) return false;
		OutVerb = TEXT("Hold E: mend the rope (rope 10, iron 4; 5 s)");
		return true;
	}
	OutVerb = Moving != 0 ? TEXT("E: let go of the crank (the pawl holds it)") : CageDepth < 1.f ? TEXT("E: crank the cage down") : TEXT("E: crank the cage up");
	return true;
}

FString AWRDescentLift::Use(AWRPlayerController* By)
{
	APawn* Me = By ? By->GetPawn() : nullptr;
	if (!Me || !HasAuthority()) return FString();
	if (!bRepaired)
	{
		if (!NearCrank(Me->GetActorLocation())) return TEXT("Too far from the winch.");
		UWRInventoryComponent* Inv = UWRInventoryComponent::FindFor(Me);
		if (!Inv || Inv->CountOf(TEXT("rope")) < 10 || Inv->CountOf(TEXT("iron_ingot")) < 4) return TEXT("Mending it needs rope 10 and iron 4.");
		Repairer = Me;
		RepairStarted = GetWorld()->GetTimeSeconds();
		return TEXT("You splice the rope and set the iron. Stay with it.");
	}
	if (Moving != 0) { Moving = 0; Cranker = nullptr; return TEXT("The pawl drops: it holds."); }
	Cranker = Me;
	Moving = CageDepth < Drop * 0.5f ? 1 : -1;
	return Moving > 0 ? TEXT("You lean on the crank: the cage goes down.") : TEXT("You haul on the crank: the cage comes up.");
}

void AWRDescentLift::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority())
	{
		// The mending: 5 s beside the winch with the rope and iron in your bag.
		if (APawn* R = Repairer.Get())
		{
			if (!NearCrank(R->GetActorLocation()) || R->GetVelocity().Size2D() > 150.f) Repairer = nullptr;
			else if (GetWorld()->GetTimeSeconds() - RepairStarted >= UmT(TEXT("repairSeconds"), 5.f))
			{
				if (UWRInventoryComponent* Inv = UWRInventoryComponent::FindFor(R); Inv && Inv->CountOf(TEXT("rope")) >= 10 && Inv->CountOf(TEXT("iron_ingot")) >= 4)
				{
					Inv->RemoveItem(TEXT("rope"), 10);
					Inv->RemoveItem(TEXT("iron_ingot"), 4);
					bRepaired = true;
					CageDepth = Drop;   // the cage was lying at the bottom
					WRSound::PlayAt(this, TEXT("void.lift.mended"), GetActorLocation());
				}
				Repairer = nullptr;
			}
		}
		// The crank: the cage moves 1.2 m/s while someone keeps at it (beside the drum or in the cage); let go and the pawl holds.
		if (Moving != 0)
		{
			const APawn* C = Cranker.Get();
			if (!C || (!NearCrank(C->GetActorLocation()) && !InCage(C->GetActorLocation()))) { Moving = 0; Cranker = nullptr; }
			else
			{
				CageDepth = FMath::Clamp(CageDepth + Moving * UmT(TEXT("liftSpeed"), 1.2f) * DeltaSeconds, 0.f, Drop);
				if (CageDepth <= 0.f || CageDepth >= Drop) { Moving = 0; Cranker = nullptr; }
			}
		}
	}
	// Every machine: the cage eases to where the server has it; the drum turns with the rope it winds (2 m across: the
	// rope's length over its circumference), the pawl clicks every 20 cm, the rope runs from the sheave to the cage.
	ShownDepth = HasAuthority() ? CageDepth : FMath::FInterpTo(ShownDepth, CageDepth, DeltaSeconds, 6.f);
	if (Cage) Cage->SetRelativeLocation(FVector(JibX, 0, -ShownDepth * 100.f));
	if (Drum) Drum->SetRelativeRotation(FRotator(0.f, 0.f, -ShownDepth * 100.f / (PI * 200.f) * 360.f));
	if (Rope) { Rope->SetVisibility(bRepaired, true); Rope->SetRelativeScale3D(FVector(1.f, 1.f, FMath::Max(0.01f, (ShownDepth * 100.f + 360.f) / 100.f))); }
	if (SnappedRope) SnappedRope->SetVisibility(!bRepaired, true);
	if (GetNetMode() != NM_DedicatedServer && FMath::Abs(ShownDepth - LastClick) >= 0.2f)
	{
		LastClick = ShownDepth;
		WRSound::PlayAt(this, TEXT("void.lift.pawl"), GetActorTransform().TransformPosition(FVector(-200.f, 125.f, 290.f)));
		if (Pawl) Pawl->SetRelativeRotation(FRotator(FMath::FRandRange(-6.f, 0.f), 0.f, 0.f));
	}
}
