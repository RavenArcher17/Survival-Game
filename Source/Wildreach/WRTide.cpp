#include "WRTide.h"
#include <atomic>
#include "Wildreach.h"
#include "WRFarm.h"
#include "WRGameState.h"
#include "WRLand.h"
#include "WROceanTypes.h"
#include "WRSea.h"
#include "WRTuning.h"
#include "Components/BrushComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "PhysicsEngine/BodySetup.h"

// ---------------------------------------------------------------- the state

AWROceanState::AWROceanState()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(2.f);
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AWROceanState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWROceanState, KingTide);
	DOREPLIFETIME(AWROceanState, KingTideStart);
	DOREPLIFETIME(AWROceanState, BoreStart);
	DOREPLIFETIME(AWROceanState, bSpawningNight);
	DOREPLIFETIME(AWROceanState, BeaconLitBy);
	DOREPLIFETIME(AWROceanState, BellRungAt);
	DOREPLIFETIME(AWROceanState, bSluicesBurst);
	DOREPLIFETIME(AWROceanState, SluicesBurstAt);
}

AWROceanState* AWROceanState::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World) return nullptr;
	static TWeakObjectPtr<AWROceanState> Cached;
	if (Cached.IsValid() && Cached->GetWorld() == World) return Cached.Get();
	for (TActorIterator<AWROceanState> It(World); It; ++It)
	{
		Cached = *It;
		return *It;
	}
	return nullptr;
}

float AWROceanState::KingTideDrop(double Now) const
{
	if (KingTide == EWRKingTide::None || KingTideStart < 0.0) return 0.f;
	const FWRTuning& T = FWRTuning::Get();
	const float Drop = -T.Num(TEXT("tide.kingTide.drop"), 600.f);
	const double Since = Now - KingTideStart;
	const float Warn = T.Num(TEXT("tide.kingTide.warnSeconds"), 300.f);
	if (Since < Warn)
	{
		// The sea draws back over the warning (smoothstep, like a real ebb: slow, faster, slow).
		const float A = FMath::Clamp(float(Since / Warn), 0.f, 1.f);
		return Drop * A * A * (3.f - 2.f * A);
	}
	if (BoreStart < 0.0 || Now < BoreStart) return Drop;
	// The bore's front comes in from the reef: the water behind it comes back over its run to the Tsunami Line.
	const float Run = FMath::Max(1.f, T.Num(TEXT("tide.kingTide.boreRun"), 150000.f) / FMath::Max(1.f, T.Num(TEXT("tide.kingTide.boreSpeed"), 600.f)));
	const float A = FMath::Clamp(float((Now - BoreStart) / Run), 0.f, 1.f);
	return Drop * (1.f - A);
}

// ---------------------------------------------------------------- the water

AWRTideWater::AWRTideWater(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bReplicates = false;   // every machine builds its own from the same data and moves it by the same clock
	SetHidden(true);
	UBrushComponent* B = GetBrushComponent();
	B->SetCollisionProfileName(UCollisionProfile::CustomCollisionProfileName);
	B->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	B->SetCollisionObjectType(ECC_WorldDynamic);
	B->SetCollisionResponseToAllChannels(ECR_Ignore);
	B->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	B->SetGenerateOverlapEvents(true);
	B->SetCanEverAffectNavigation(false);
	B->SetMobility(EComponentMobility::Movable);
}

void AWRTideWater::Shape(const FBox2D& Box, float FloorZ, float TopZ, bool bWater, int32 InPriority)
{
	Shape(TArray<FBox2D>{ Box }, FloorZ, TopZ, bWater, InPriority);
}

void AWRTideWater::Shape(const TArray<FBox2D>& Boxes, float FloorZ, float TopZ, bool bWater, int32 InPriority)
{
	Parts = Boxes;
	XY = FBox2D(ForceInit);
	for (const FBox2D& P : Parts) XY += P;
	Floor = FloorZ;
	Top = TopZ;
	bIsWater = bWater;
	bWaterVolume = bWater;
	Priority = InPriority;
	FluidFriction = bWater ? WRTune(TEXT("water.friction"), 2.f) : 0.3f;
	Rebuild();
}

void AWRTideWater::SetLevel(float Z)
{
	if (FixedHeight > 0.f)
	{
		// Boxes of one height that ride the level (a map file's bands): the water's top or the air's bottom at Z, the body
		// never rebuilt (scaling it remakes every box's shape) and one move asks the physics what it overlaps once.
		if (bIsWater) { Top = Z; Floor = Z - FixedHeight; } else { Floor = Z; Top = Z + FixedHeight; }
		SetActorLocation(FVector(XY.GetCenter().X, XY.GetCenter().Y, (Floor + Top) * 0.5f));
		return;
	}
	if (bIsWater) Top = Z; else Floor = Z;
	// The box is built round the actor; moving the actor moves it (cheap: no new body).
	SetActorLocation(FVector(XY.GetCenter().X, XY.GetCenter().Y, (Floor + Top) * 0.5f));
	const float H = FMath::Max(10.f, Top - Floor);
	SetActorScale3D(FVector(1.f, 1.f, H / 1000.f));
}

void AWRTideWater::Rebuild()
{
	UBrushComponent* B = GetBrushComponent();
	UBodySetup* Setup = NewObject<UBodySetup>(B);
	Setup->CollisionTraceFlag = CTF_UseSimpleAsComplex;
	Setup->bNeverNeedsCookedCollisionData = true;
	// Unit-tall boxes (10 m) scaled to the water's height, so the level moves by moving and scaling the actor (which stands
	// at the boxes' middle: one box is centred on it); a map file's bands are FixedHeight tall and only move.
	for (const FBox2D& P : Parts)
	{
		FKBoxElem Box(P.GetSize().X, P.GetSize().Y, FixedHeight > 0.f ? FixedHeight : 1000.f);
		Box.Center = FVector(P.GetCenter() - XY.GetCenter(), 0.0);
		Setup->AggGeom.BoxElems.Add(Box);
	}
	Setup->CreatePhysicsMeshes();
	B->BrushBodySetup = Setup;
	B->RecreatePhysicsState();
	SetLevel(bIsWater ? Top : Floor);
	B->UpdateBounds();
}

// ---------------------------------------------------------------- the region

namespace WRTideImpl
{
	/**
	 * The tide's region on the map being played, made once per map. The Old Island: tuning's tide.box (map metres), its
	 * west side the Spine's ridge (no ramp). A map with a land of its own: the outline of the Ocean's map file
	 * (FWROceanData::TideOutline, the old box as the map moved it: a ring round the Ocean's land and out over its sea),
	 * ramped all round, with its distance field (cm, 0 inside) at cell centres over its bounds grown by the ramp; or none
	 * where the map doesn't bring the Ocean (the Old Island's box would lie in that map's sea far from its Ocean).
	 */
	struct FTideRegion
	{
		FString Map;
		bool bValid = false;
		bool bOutline = false;
		FBox2D Box = FBox2D(ForceInit);   // cm: the box, or the outline's bounds
		float Ramp = 0.f;                 // cm
		TArray<FVector2D> Outline;        // cm
		FVector2D FieldMin = FVector2D::ZeroVector;   // the field's first cell's corner (cm)
		float FieldCell = 5000.f;
		int32 FieldW = 0, FieldH = 0;
		TArray<float> FieldDist;
		/** Distance (cm) to the outline between the cell centres (0 inside), or a big number off the field. */
		float DistAt(const FVector2D& P) const
		{
			const double FX = (P.X - FieldMin.X) / FieldCell - 0.5, FY = (P.Y - FieldMin.Y) / FieldCell - 0.5;
			if (FieldW < 2 || FieldH < 2 || FX < 0.0 || FY < 0.0 || FX > FieldW - 1 || FY > FieldH - 1) return 1.0e9f;
			const int32 I = FMath::Min(FMath::FloorToInt(FX), FieldW - 2), J = FMath::Min(FMath::FloorToInt(FY), FieldH - 2);
			const float AX = float(FX - I), AY = float(FY - J);
			const float* Row = &FieldDist[J * FieldW + I];
			return FMath::Lerp(FMath::Lerp(Row[0], Row[1], AX), FMath::Lerp(Row[FieldW], Row[FieldW + 1], AX), AY);
		}
	};

	/** The ramp's weight D cm outside the region (a smoothstep down to 0 at Ramp cm). */
	static float TideRampWeight(double D, double Ramp)
	{
		if (D <= 0.0) return 1.f;
		if (D >= Ramp) return 0.f;
		const float A = 1.f - float(D / Ramp);
		return A * A * (3.f - 2.f * A);
	}

	/** Distance (cm) from P to a closed outline. */
	static double TideOutlineDist(const TArray<FVector2D>& Ring, const FVector2D& P)
	{
		double Best = 1.0e30;
		for (int32 a = 0, b = Ring.Num() - 1; a < Ring.Num(); b = a++)
		{
			const FVector2D& A = Ring[b];
			const FVector2D AB = Ring[a] - A;
			const double Len2 = AB.SizeSquared();
			const double T = Len2 > 1.0 ? FMath::Clamp(FVector2D::DotProduct(P - A, AB) / Len2, 0.0, 1.0) : 0.0;
			Best = FMath::Min(Best, FVector2D::DistSquared(P, A + AB * T));
		}
		return FMath::Sqrt(Best);
	}

	/** The outline's distance field over its bounds grown by the ramp (inside cells by the rows' crossings, even-odd). */
	static void TideMakeField(FTideRegion& R)
	{
		const FBox2D Grown = R.Box.ExpandBy(R.Ramp + R.FieldCell);
		R.FieldMin = Grown.Min;
		R.FieldW = FMath::CeilToInt((Grown.Max.X - Grown.Min.X) / R.FieldCell);
		R.FieldH = FMath::CeilToInt((Grown.Max.Y - Grown.Min.Y) / R.FieldCell);
		R.FieldDist.Init(0.f, R.FieldW * R.FieldH);
		TArray<double> Crossings;
		for (int32 j = 0; j < R.FieldH; ++j)
		{
			const double Y = R.FieldMin.Y + (j + 0.5) * R.FieldCell;
			Crossings.Reset();
			for (int32 a = 0, b = R.Outline.Num() - 1; a < R.Outline.Num(); b = a++)
			{
				const FVector2D& A = R.Outline[a];
				const FVector2D& B = R.Outline[b];
				if ((A.Y > Y) != (B.Y > Y)) Crossings.Add(A.X + (Y - A.Y) * (B.X - A.X) / (B.Y - A.Y));
			}
			Crossings.Sort();
			int32 k = 0;
			for (int32 i = 0; i < R.FieldW; ++i)
			{
				const double X = R.FieldMin.X + (i + 0.5) * R.FieldCell;
				while (k < Crossings.Num() && Crossings[k] <= X) ++k;
				if ((k & 1) == 0) R.FieldDist[j * R.FieldW + i] = float(TideOutlineDist(R.Outline, FVector2D(X, Y)));
			}
		}
	}

	/** The field's cells (W x H of Cell cm from Min) that In takes, merged into rectangles (cm): each row's run grown down
	 *  the rows while the whole run is still in, every cell in exactly one. */
	static TArray<FBox2D> TideMerge(int32 W, int32 H, const FVector2D& Min, float Cell, TFunctionRef<bool(int32)> In)
	{
		TArray<FBox2D> Out;
		TBitArray<> Used(false, W * H);
		const auto Open = [&](int32 X, int32 Y) { const int32 C = Y * W + X; return !Used[C] && In(C); };
		for (int32 y = 0; y < H; ++y)
		{
			for (int32 x = 0; x < W; ++x)
			{
				if (!Open(x, y)) continue;
				int32 X1 = x;
				while (X1 < W && Open(X1, y)) ++X1;
				int32 Y1 = y + 1;
				for (; Y1 < H; ++Y1)
				{
					bool bRow = true;
					for (int32 k = x; k < X1 && bRow; ++k) bRow = Open(k, Y1);
					if (!bRow) break;
				}
				for (int32 jj = y; jj < Y1; ++jj) for (int32 kk = x; kk < X1; ++kk) Used[jj * W + kk] = true;
				Out.Add(FBox2D(Min + FVector2D(double(x), double(y)) * Cell, Min + FVector2D(double(X1), double(Y1)) * Cell));
			}
		}
		return Out;
	}

	static const FTideRegion& TideRegion()
	{
		static FTideRegion R;
		static bool bMade = false;
		const FString& Map = WRLand::CurrentMap();
		if (bMade && R.Map == Map) return R;
		bMade = true;
		R = FTideRegion();
		R.Map = Map;
		const FWRTuning& T = FWRTuning::Get();
		R.Ramp = T.Num(TEXT("tide.ramp"), 300.f) * 100.f;
		if (!WRLand::OwnLandMap())
		{
			// The Old Island (and any map without a land of its own): tuning's box, as always.
			const float X0 = T.Num(TEXT("tide.box.x0"), -300.f), Y0 = T.Num(TEXT("tide.box.y0"), -7955.f);
			const float X1 = T.Num(TEXT("tide.box.x1"), 4700.f), Y1 = T.Num(TEXT("tide.box.y1"), -5700.f);
			R.Box = FBox2D(FVector2D(X0, Y0) * 100.0, FVector2D(X1, Y1) * 100.0);
			R.bValid = R.Box.bIsValid;
			return R;
		}
		// A map with a land of its own (the round island): only where its Ocean's map file brings the Ocean and its region.
		if (!WRBiome::IsLive(TEXT("ocean")))
		{
			UE_LOG(LogWildreach, Log, TEXT("TIDE none on %s: the Ocean isn't brought here"), *Map);
			return R;
		}
		for (const FVector& P : FWROceanData::Get().TideOutline)
		{
			const FVector2D Q(P.X, P.Y);
			if (R.Outline.Num() == 0 || FVector2D::DistSquared(R.Outline.Last(), Q) > 1.0) R.Outline.Add(Q);
		}
		if (R.Outline.Num() > 1 && FVector2D::DistSquared(R.Outline[0], R.Outline.Last()) <= 1.0) R.Outline.Pop();
		if (R.Outline.Num() < 3)
		{
			UE_LOG(LogWildreach, Warning, TEXT("TIDE none on %s: the Ocean's map file has no tide outline (tide.outline)"), *Map);
			R.Outline.Reset();
			return R;
		}
		const double Began = FPlatformTime::Seconds();
		for (const FVector2D& Q : R.Outline) R.Box += Q;
		R.FieldCell = FMath::Max(500.f, WRTune(TEXT("tide.cell"), 5000.f));
		TideMakeField(R);
		R.bValid = true;
		R.bOutline = true;
		UE_LOG(LogWildreach, Log, TEXT("TIDE region on %s: the Ocean's outline, %d points, x %.0f..%.0f m, y %.0f..%.0f m, ramp %.0f m all round (field %d x %d cells of %.0f m, %.1f ms)"),
			*Map, R.Outline.Num(), R.Box.Min.X / 100.f, R.Box.Max.X / 100.f, R.Box.Min.Y / 100.f, R.Box.Max.Y / 100.f, R.Ramp / 100.f,
			R.FieldW, R.FieldH, R.FieldCell / 100.f, (FPlatformTime::Seconds() - Began) * 1000.0);
		return R;
	}
}

// ---------------------------------------------------------------- the level

bool WRTide::Box(FBox2D& OutBox, float& OutRamp)
{
	const WRTideImpl::FTideRegion& R = WRTideImpl::TideRegion();
	OutBox = R.Box;
	OutRamp = R.Ramp;
	return R.bValid;
}

bool WRTide::Active()
{
	return WRBiome::IsLive(TEXT("ocean")) && WRTideImpl::TideRegion().bValid;
}

float WRTide::Weight(const FVector2D& XY)
{
	const WRTideImpl::FTideRegion& Rg = WRTideImpl::TideRegion();
	if (!Rg.bValid) return 0.f;
	if (Rg.bOutline) return WRTideImpl::TideRampWeight(Rg.DistAt(XY), Rg.Ramp);
	const FBox2D& B = Rg.Box;
	const float R = Rg.Ramp;
	// The west side is the Spine's ridge (land): no ramp, the box simply ends there.
	const double Dx = XY.X < B.Min.X ? 1.0e9 : FMath::Max(0.0, XY.X - B.Max.X);
	const double Dy = FMath::Max3(0.0, B.Min.Y - XY.Y, XY.Y - B.Max.Y);
	const double D = FMath::Max(Dx, Dy);
	if (D <= 0.0) return 1.f;
	if (D >= R) return 0.f;
	const float A = 1.f - float(D / R);
	return A * A * (3.f - 2.f * A);
}

float WRTide::CurveAt(double TotalHours)
{
	const FWRTuning& T = FWRTuning::Get();
	const float Range = T.Num(TEXT("tide.range"), 240.f) * 0.5f;
	const float Period = FMath::Max(1.f, T.Num(TEXT("tide.periodHours"), 12.f));
	const float HighAt = T.Num(TEXT("tide.highHour"), 0.f);
	return Range * FMath::Cos(2.0 * PI * (TotalHours - HighAt) / Period);
}

float WRTide::Level(const UObject* WorldContext)
{
	if (!Active() || !WorldContext) return 0.f;
	const AWRGameState* GS = AWRGameState::Get(WorldContext);
	float L = GS ? CurveAt(GS->GetTotalHours()) : 0.f;
	if (const AWROceanState* S = AWROceanState::Get(WorldContext))
	{
		const UWorld* W = WorldContext->GetWorld();
		L += S->KingTideDrop(W && W->GetGameState() ? W->GetGameState()->GetServerWorldTimeSeconds() : 0.0);
	}
	return L;
}

float WRTide::MeanZ()
{
	// (The caves' workers ask too, and the tuning may change under them as a player joins: they get the last one asked for here.)
	static std::atomic<float> Last{ 60.f };
	if (!IsInGameThread()) return Last.load(std::memory_order_relaxed);
	const FWRTuning& T = FWRTuning::Get();
	const float Z = T.Num(TEXT("sea.level"), -20.f) + T.Num(TEXT("water.surfaceOffset"), 80.f);
	Last.store(Z, std::memory_order_relaxed);
	return Z;
}

float WRTide::SurfaceAt(const UObject* WorldContext, const FVector& Point)
{
	const float W = Weight(FVector2D(Point.X, Point.Y));
	return MeanZ() + (W > 0.f ? Level(WorldContext) * W : 0.f);
}

float WRTide::Fullness(const UObject* WorldContext)
{
	const float Range = FMath::Max(1.f, WRTune(TEXT("tide.range"), 240.f) * 0.5f);
	return FMath::Clamp(0.5f + 0.5f * Level(WorldContext) / Range, 0.f, 1.f);
}

bool WRTide::Rising(const UObject* WorldContext)
{
	const AWRGameState* GS = AWRGameState::Get(WorldContext);
	if (!GS) return false;
	const double H = GS->GetTotalHours();
	return CurveAt(H + 0.05) > CurveAt(H);
}

// ---------------------------------------------------------------- the subsystem

bool UWRTideSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && (W->WorldType == EWorldType::Game || W->WorldType == EWorldType::PIE);
}

TStatId UWRTideSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UWRTideSubsystem, STATGROUP_Tickables);
}

void UWRTideSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (WRLand::OwnLandMap())
	{
		// A map with a land of its own (the round island): wherever the Ocean's map file brings it with its tide region.
		bOn = WRTide::Active();
		return;
	}
	const FString Map = FWRTuning::Get().Str(TEXT("water.map"), TEXT("L_Island"));
	bOn = WRTide::Active() && UWorld::RemovePIEPrefix(InWorld.GetMapName()) == Map;
}

void UWRTideSubsystem::Build()
{
	bBuilt = true;
	FBox2D B;
	float R = 0.f;
	if (!WRTide::Box(B, R)) return;
	if (WRTideImpl::TideRegion().bOutline)
	{
		BuildOutline();
		return;
	}
	const FWRTuning& T = FWRTuning::Get();
	const float Floor = T.Num(TEXT("tide.floor"), -11000.f);
	const float AirTop = WRTide::MeanZ() + T.Num(TEXT("tide.airAbove"), 250.f);
	const int32 Priority = FMath::RoundToInt(T.Num(TEXT("tide.priority"), 2.f));
	const int32 Rings = FMath::Clamp(FMath::RoundToInt(T.Num(TEXT("tide.rampStrips"), 6.f)), 1, 20);
	const auto Make = [&](const FBox2D& Box, float W)
	{
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		for (const bool bWater : { true, false })
		{
			AWRTideWater* V = GetWorld()->SpawnActor<AWRTideWater>(AWRTideWater::StaticClass(), FTransform(FVector(Box.GetCenter(), 0.0)), P);
			if (!V) continue;
			V->Weight = W;
			const float Mid = WRTide::MeanZ();
			V->Shape(Box, bWater ? Floor : Mid, bWater ? Mid : AirTop, bWater, Priority);
			Volumes.Add(V);
		}
	};
	Make(B, 1.f);
	// The ramp in strips (north, south: across the box; east: down the whole grown side, corners included).
	const double Step = R / Rings;
	for (int32 i = 0; i < Rings; ++i)
	{
		const float W = WRTide::Weight(FVector2D(B.Max.X + Step * (i + 0.5), B.GetCenter().Y));
		const double A = Step * i, Z = Step * (i + 1);
		Make(FBox2D(FVector2D(B.Min.X, B.Min.Y - Z), FVector2D(B.Max.X, B.Min.Y - A)), W);
		Make(FBox2D(FVector2D(B.Min.X, B.Max.Y + A), FVector2D(B.Max.X, B.Max.Y + Z)), W);
		Make(FBox2D(FVector2D(B.Max.X + A, B.Min.Y - R), FVector2D(B.Max.X + Z, B.Max.Y + R)), W);
	}
	UE_LOG(LogWildreach, Log, TEXT("TIDE up: %d volumes over the Ocean's box (%s), ramp %.0f m"), Volumes.Num(), *B.ToString(), R / 100.f);
	Move(true);
}

void UWRTideSubsystem::BuildOutline()
{
	// A map file's region (the round island): the outline's field cells by band, 0 inside, 1..Rings across the ramp (each
	// Ramp / Rings wide), none past it, each band's cells merged into rectangles (WRTideImpl::TideMerge).
	// Below the lowest the tide ever goes (half its range under the mean, the King Tide's drop, a metre more) the water
	// never moves: one still volume over every cell from tide.floor (under the abyss's -90 m) up to 3 m over that, a little
	// lower in priority than the bands, its surface the tide's (WRUnderwater::SurfaceZ asks WRTide). The bands, water
	// and air volumes at each band's weight, are boxes of one height that ride the level (the water's top and the air's
	// bottom at it, the water reaching down into the still water at the highest tide, the air up past tide.airAbove at the
	// lowest: a body's centre picks its volume, so one swimming across a seam is wholly in water either way), and only
	// where the tide can reach: not over land higher than their air (every heightfield sample under the cell), except round
	// the Ocean's caves, the Drowned Hall's rooms and the air pockets dug under it. Moving a box only moves it (stretching
	// one remakes its body), and a short box over the sea asks the physics about far less than one down to the abyss.
	const WRTideImpl::FTideRegion& Rg = WRTideImpl::TideRegion();
	const FWRTuning& T = FWRTuning::Get();
	const float Floor = T.Num(TEXT("tide.floor"), -11000.f);
	const float AirTop = WRTide::MeanZ() + T.Num(TEXT("tide.airAbove"), 250.f);
	const int32 Priority = FMath::RoundToInt(T.Num(TEXT("tide.priority"), 2.f));
	const int32 Rings = FMath::Clamp(FMath::RoundToInt(T.Num(TEXT("tide.rampStrips"), 6.f)), 1, 20);
	const float HalfRange = T.Num(TEXT("tide.range"), 240.f) * 0.5f;
	const float LowestSurface = WRTide::MeanZ() - HalfRange - T.Num(TEXT("tide.kingTide.drop"), 600.f);
	const float StillTop = LowestSurface - 100.f + 300.f;
	const float WaterHeight = FMath::Max(1000.f, WRTide::MeanZ() + HalfRange - StillTop + 200.f);
	const float AirHeight = FMath::Max(1000.f, AirTop - LowestSurface);
	const int32 CW = Rg.FieldW, CH = Rg.FieldH;
	const double Step = Rg.Ramp / Rings;
	TArray<int8> Band;
	Band.Init(-1, CW * CH);
	for (int32 c = 0; c < CW * CH; ++c)
	{
		const float Dc = Rg.FieldDist[c];
		if (Dc <= 0.f) Band[c] = 0;
		else if (Dc < Rg.Ramp) Band[c] = int8(1 + FMath::Min(Rings - 1, FMath::FloorToInt(Dc / Step)));
	}
	// The cells the moving bands leave out: land over their air everywhere, with no cave of the Ocean's under it.
	TBitArray<> Dry(false, CW * CH);
	int32 DryCells = 0;
	const FWRLandDef* Land = WRLand::MapLand();
	if (Land && Land->bHeightfield && Land->HfN > 1)
	{
		const float DryAbove = (AirTop + 100.f) / 100.f;   // map metres (the island's origin is at sea level)
		TArray<FVector> Under;                             // (x, y, reach) cm: the Ocean's rooms under its ground
		const FWROceanData& OD = FWROceanData::Get();
		for (const FWROceanData::FCave& Cv : OD.Caves) for (const FVector& R : Cv.Rooms) Under.Add(FVector(Cv.At.X + R.X, Cv.At.Y + R.Y, R.Z + 3000.f));
		for (const FWROceanData::FCave& Cv : OD.Caves) Under.Add(FVector(Cv.At.X, Cv.At.Y, 4000.f));
		for (const FWROceanData::FHallRoom& R : OD.HallRooms) Under.Add(FVector(R.At.X, R.At.Y, R.R + 3000.f));
		for (const FWROceanData::FPocket& P : OD.Pockets) Under.Add(FVector(P.At.X, P.At.Y, P.R + 3000.f));
		for (int32 j = 0; j < CH; ++j)
		{
			for (int32 i = 0; i < CW; ++i)
			{
				const int32 c = j * CW + i;
				if (Band[c] < 0) continue;
				const FVector2D C0 = Rg.FieldMin + FVector2D(double(i), double(j)) * Rg.FieldCell;
				const FVector2D C1 = C0 + FVector2D(Rg.FieldCell, Rg.FieldCell);
				const FVector2D M0 = Land->ToMap(FVector(C0, 0.0)), M1 = Land->ToMap(FVector(C1, 0.0));
				const int32 I0 = FMath::FloorToInt((M0.X - Land->HfOrigin.X) / Land->HfStep) - 1, I1 = FMath::CeilToInt((M1.X - Land->HfOrigin.X) / Land->HfStep) + 1;
				const int32 J0 = FMath::FloorToInt((M0.Y - Land->HfOrigin.Y) / Land->HfStep) - 1, J1 = FMath::CeilToInt((M1.Y - Land->HfOrigin.Y) / Land->HfStep) + 1;
				bool bLow = false;
				for (int32 sj = J0; sj <= J1 && !bLow; ++sj) for (int32 si = I0; si <= I1 && !bLow; ++si) bLow = Land->HfSample(si, sj) < DryAbove;
				if (bLow) continue;
				const FVector Mid((C0 + C1) * 0.5, 0.0);
				const float Half = Rg.FieldCell * 0.7072f;
				if (Under.ContainsByPredicate([&Mid, Half](const FVector& U) { return FVector::Dist2D(Mid, FVector(U.X, U.Y, 0.0)) < U.Z + Half; })) continue;
				Dry[c] = true;
				++DryCells;
			}
		}
	}
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	int32 StillBoxes = 0;
	{
		const TArray<FBox2D> Boxes = WRTideImpl::TideMerge(CW, CH, Rg.FieldMin, Rg.FieldCell, [&Band](int32 c) { return Band[c] >= 0; });
		FBox2D Bounds(ForceInit);
		for (const FBox2D& Q : Boxes) Bounds += Q;
		if (AWRTideWater* V = GetWorld()->SpawnActor<AWRTideWater>(AWRTideWater::StaticClass(), FTransform(FVector(Bounds.GetCenter(), 0.0)), P))
		{
			V->bStill = true;
			V->Shape(Boxes, Floor, StillTop, true, Priority - 1);
			Still = V;
			StillBoxes = Boxes.Num();
		}
	}
	int32 Rects = 0;
	for (int32 b = 0; b <= Rings; ++b)
	{
		const TArray<FBox2D> Boxes = WRTideImpl::TideMerge(CW, CH, Rg.FieldMin, Rg.FieldCell, [&Band, &Dry, b](int32 c) { return Band[c] == b && !Dry[c]; });
		if (Boxes.Num() == 0) continue;
		Rects += Boxes.Num();
		const float BandWeight = b == 0 ? 1.f : WRTideImpl::TideRampWeight((b - 0.5) * Step, Rg.Ramp);
		// A band in volumes of at most GroupBoxes boxes (in the merge's row order, so each is one stretch of the region): a
		// volume moves a frame (StepBand), and a smaller one asks the physics about less.
		constexpr int32 GroupBoxes = 24;
		for (int32 g = 0; g < Boxes.Num(); g += GroupBoxes)
		{
			const TArray<FBox2D> Group(Boxes.GetData() + g, FMath::Min(GroupBoxes, Boxes.Num() - g));
			FBox2D Bounds(ForceInit);
			for (const FBox2D& Q : Group) Bounds += Q;
			for (const bool bWater : { true, false })
			{
				AWRTideWater* V = GetWorld()->SpawnActor<AWRTideWater>(AWRTideWater::StaticClass(), FTransform(FVector(Bounds.GetCenter(), 0.0)), P);
				if (!V) continue;
				V->Weight = BandWeight;
				V->Band = b;
				V->FixedHeight = bWater ? WaterHeight : AirHeight;
				const float Mid = WRTide::MeanZ();
				V->Shape(Group, bWater ? Mid - WaterHeight : Mid, bWater ? Mid : Mid + AirHeight, bWater, Priority);
				Volumes.Add(V);
			}
		}
	}
	bOneAFrame = true;
	const double Began = FPlatformTime::Seconds();
	Move(true);
	UE_LOG(LogWildreach, Log, TEXT("TIDE up on %s: still water from %.0f m to %.1f m in %d boxes; %d moving volumes (water %.1f m and air %.1f m tall in %d bands, %d boxes each way, %d dry cells of %.0f m left out) over the Ocean's outline (x %.0f..%.0f m, y %.0f..%.0f m), ramp %.0f m in %d strips; first move %.2f ms"),
		*Rg.Map, Floor / 100.f, StillTop / 100.f, StillBoxes, Volumes.Num(), WaterHeight / 100.f, AirHeight / 100.f, Rings + 1, Rects, DryCells, Rg.FieldCell / 100.f,
		Rg.Box.Min.X / 100.f, Rg.Box.Max.X / 100.f, Rg.Box.Min.Y / 100.f, Rg.Box.Max.Y / 100.f, Rg.Ramp / 100.f, Rings, (FPlatformTime::Seconds() - Began) * 1000.0);
}

void UWRTideSubsystem::Move(bool bForce)
{
	const float L = WRTide::Level(this);
	if (!bForce && FMath::Abs(L - LastLevel) < 0.5f) return;
	LastLevel = L;
	const double Began = FPlatformTime::Seconds();
	// A map file's bands follow one a frame (StepBand: a band's box moving asks the physics what it overlaps, a
	// millisecond for the biggest) unless they're being put in place; the Old Island's all at once, as always.
	if (bForce || !bOneAFrame)
	{
		const float Mean = WRTide::MeanZ();
		for (const TWeakObjectPtr<AWRTideWater>& W : Volumes)
		{
			if (AWRTideWater* V = W.Get()) V->SetLevel(Mean + L * V->Weight);
		}
	}
	if (GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		if (AWRSea* Sea = AWRSea::Find(GetWorld())) Sea->SetRegionOffset(L);
	}
	const float Ms = float((FPlatformTime::Seconds() - Began) * 1000.0);
	if (Ms > 2.f && Ms > SlowestMove)
	{
		SlowestMove = Ms;
		UE_LOG(LogWildreach, Log, TEXT("TIDE move to %.1f cm took %.2f ms (%d volumes%s, the drawn sea's tiles too)"), L, Ms, Volumes.Num(), bOneAFrame && !bForce ? TEXT(" left to follow one a frame") : TEXT(""));
	}
}

void UWRTideSubsystem::StepBand()
{
	// The next volume (round and round) whose level is half a centimetre or more off the tide's: moved, and that's this
	// frame's. Every volume catches up within a frame per volume, even while the King Tide moves the sea.
	const float Mean = WRTide::MeanZ();
	for (int32 n = 0; n < Volumes.Num(); ++n)
	{
		NextBand = (NextBand + 1) % Volumes.Num();
		AWRTideWater* V = Volumes[NextBand].Get();
		if (!V) continue;
		const float Z = Mean + LastLevel * V->Weight;
		if (FMath::Abs(Z - (V->bIsWater ? V->Top : V->Floor)) < 0.5f) continue;
		const double Began = FPlatformTime::Seconds();
		V->SetLevel(Z);
		const float Ms = float((FPlatformTime::Seconds() - Began) * 1000.0);
		if (Ms > 1.f && Ms > SlowestStep)
		{
			SlowestStep = Ms;
			UE_LOG(LogWildreach, Log, TEXT("TIDE band %d %s (%d boxes) moved to %.1f cm in %.2f ms"), V->Band, V->bIsWater ? TEXT("water") : TEXT("air"), V->Parts.Num(), Z, Ms);
		}
		return;
	}
}

void UWRTideSubsystem::Tick(float DeltaTime)
{
	if (!bBuilt)
	{
		Build();
		return;
	}
	Clock += DeltaTime;
	// Faster while the King Tide moves the sea (6 m in 5 minutes), every couple of seconds otherwise.
	const AWROceanState* S = AWROceanState::Get(this);
	const float Every = S && S->KingTide != EWRKingTide::None ? 0.25f : WRTune(TEXT("tide.moveSeconds"), 2.f);
	if (Clock >= Every)
	{
		Clock = 0.f;
		Move(false);
	}
	if (bOneAFrame && Volumes.Num() > 0) StepBand();
}
