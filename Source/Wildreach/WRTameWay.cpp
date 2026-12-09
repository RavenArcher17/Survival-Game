#include "WRTameWay.h"
#include "WRCreature.h"
#include "WRTuning.h"
#include "Wildreach.h"
#include "Algo/Reverse.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/PlatformTime.h"

namespace
{
	// One slice of each frame for every tame's search together (tame.way.frameMs).
	uint64 BudgetFrame = MAX_uint64;
	double BudgetLeftMs = 0.0;
	double FrameBudgetMs()
	{
		if (BudgetFrame != GFrameCounter)
		{
			BudgetFrame = GFrameCounter;
			BudgetLeftMs = WRTune(TEXT("tame.way.frameMs"), 4.f);
		}
		return BudgetLeftMs;
	}
	// The four straight steps first: a diagonal is only taken with both cells beside it open (not across a corner).
	const FIntPoint Steps8[8] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 } };
}

void FWRTameWay::Reset()
{
	Corners.Reset();
	Grid.Empty();
	Open.Empty();
	bSearching = false;
}

void FWRTameWay::Settle()
{
	Reset();
	NoWays = 0;
	LastCall = -100.0;
}

void FWRTameWay::ReadBody(const AWRCreature* Self, const AActor* GoalActor)
{
	const UCharacterMovementComponent* Move = Self->GetCharacterMovement();
	BodyR = FMath::Max(10.f, Self->BodyRadius());
	BodyHH = FMath::Max(BodyR, Self->BodyHalfHeight());
	Step = Move ? Move->MaxStepHeight : 45.f;
	FloorZ = (Move ? Move->GetWalkableFloorZ() : 0.71f) - 0.05f;
	Query = FCollisionQueryParams(SCENE_QUERY_STAT(WRTameWay), false, Self);
	// What it walks to isn't in its own way, nor anything it carries (a held tool's collision met the sweep 4 m behind its
	// owner and set it searching every look on a walk through the old growth).
	if (GoalActor)
	{
		Query.AddIgnoredActor(GoalActor);
		TArray<AActor*> Held;
		GoalActor->GetAttachedActors(Held, true, true);
		Query.AddIgnoredActors(Held);
	}
	// Bodies move out of the way (or get pushed); walls, rock and trees don't.
	Response = FCollisionResponseParams(ECR_Block);
	Response.CollisionResponse.SetResponse(ECC_Pawn, ECR_Ignore);
	Response.CollisionResponse.SetResponse(ECC_PhysicsBody, ECR_Ignore);
}

float FWRTameWay::Lift() const
{
	// Its body's room is tested a little off the ground, so a slope or a pebble underfoot isn't a wall.
	return FMath::Min(Step, BodyR * 0.5f) + 5.f;
}

float FWRTameWay::RoomHalfHeight() const
{
	// From a step off the ground to the top of its body: never taller than it is (a wide creature's room as tall as it
	// is wide met the forest's low branches it walks under).
	return FMath::Max(10.f, BodyHH - Lift() * 0.5f);
}

float FWRTameWay::RoomRadius() const
{
	return FMath::Min(BodyR * 0.9f, RoomHalfHeight());
}

FVector FWRTameWay::Toward(AWRCreature* Self, const FVector& Goal, float Stop, const AActor* GoalActor)
{
	const FVector Dir = Pick(Self, Goal, Stop, GoalActor);
	if (!Dir.IsNearlyZero())
	{
		LastDir = Dir;
	}
	return Dir;
}

FVector FWRTameWay::Pick(AWRCreature* Self, const FVector& Goal, float Stop, const AActor* GoalActor)
{
	const UWorld* World = Self->GetWorld();
	const double Now = World->GetTimeSeconds();
	const FVector At = Self->GetActorLocation();
	const FVector Straight = (Goal - At).GetSafeNormal2D();
	const UCharacterMovementComponent* Move = Self->GetCharacterMovement();
	if (WRTune(TEXT("tame.way.enabled"), 1.f) <= 0.f || !Move || Move->IsFlying() || Move->IsSwimming())
	{
		Reset();
		return Straight;
	}
	if (Move->IsFalling())
	{
		// Off a ledge on its way: keep heading where it was, and look again on the ground.
		return Corners.Num() ? (Corners[0] - At).GetSafeNormal2D() : Straight;
	}
	// Back to walking after a stop (it stood by its owner, or did something else): its headway counts from here.
	if (Now - LastCall > 0.5)
	{
		HeadwayAt = At;
		HeadwaySince = Now;
	}
	LastCall = Now;

	// The goal has moved off (its owner walked on): a way to where it was is no use.
	const float Far = FVector::Dist2D(At, Goal);
	if ((Corners.Num() || bSearching) && FVector::Dist2D(Goal, bSearching ? SearchGoal : WayGoal) > FMath::Max(WRTune(TEXT("tame.way.goalMoved"), 600.f), Far * 0.3f))
	{
		Reset();
		NextLookAt = 0.0;
	}
	if (bSearching)
	{
		if (!Search(Self, Now))
		{
			return FVector::ZeroVector;   // still thinking: it stands a moment
		}
		HeadwayAt = At;
		HeadwaySince = Now;
	}

	// Headway: hardly any ground covered in a while, walking, is stuck.
	bool bStuck = false;
	if (FVector::Dist2D(At, HeadwayAt) > WRTune(TEXT("tame.way.headway"), 60.f))
	{
		HeadwayAt = At;
		HeadwaySince = Now;
	}
	else if (Now - HeadwaySince > WRTune(TEXT("tame.way.stuckSeconds"), 1.5f))
	{
		bStuck = true;
		HeadwayAt = At;
		HeadwaySince = Now;
		// Where it was pushing is kept out of its next searches for a while: a ledge the cells call a step, a gap its body
		// doesn't quite fit, a creature standing there. (The queries and its walk disagreeing can't keep it at one spot.)
		const double Keep = WRTune(TEXT("tame.way.stuckMemory"), 20.f);
		Sticks.RemoveAll([&](const FVector4& S) { return Now - S.W > Keep; });
		if (Sticks.Num() >= 8)
		{
			Sticks.RemoveAt(0);
		}
		const FVector Pushed = At + LastDir.GetSafeNormal2D() * (BodyR + 40.f);
		Sticks.Add(FVector4(Pushed.X, Pushed.Y, Pushed.Z, Now));
	}

	if (Corners.Num())
	{
		const float Near = FMath::Max(Cell * 0.6f, BodyR * 0.8f);
		while (Corners.Num() && FVector::Dist2D(At, Corners[0]) < Near)
		{
			Corners.RemoveAt(0);
		}
		// Cutting the corner where the line to the one after it is open.
		if (Corners.Num() >= 2 && Now >= NextSkipAt)
		{
			NextSkipAt = Now + 0.25;
			if (ClearLine(At - FVector(0.f, 0.f, BodyHH), Corners[1]))
			{
				Corners.RemoveAt(0);
			}
		}
		if (Corners.Num() && !bStuck)
		{
			return (Corners[0] - At).GetSafeNormal2D();
		}
		// The end of the way (or something new in it: another creature, a door shut): look again from here.
		Corners.Reset();
		Grid.Empty();
		NextLookAt = 0.0;
	}
	if (Now < StraightUntil)
	{
		return Straight;   // no way found a moment ago: straight on, as before, till it looks again
	}
	bool bLook = bStuck;
	if (!bLook && Now >= NextLookAt)
	{
		NextLookAt = Now + WRTune(TEXT("tame.way.lookSeconds"), 0.4f);
		bLook = Blocked(Self, Goal, Stop, GoalActor);
	}
	if (!bLook)
	{
		return Straight;
	}
	StartSearch(Self, Goal, Stop, GoalActor, bStuck ? FString(TEXT("no headway")) : InTheWay);
	if (!Search(Self, Now))
	{
		return FVector::ZeroVector;
	}
	return Corners.Num() ? (Corners[0] - At).GetSafeNormal2D() : Straight;
}

bool FWRTameWay::Blocked(AWRCreature* Self, const FVector& Goal, float Stop, const AActor* GoalActor)
{
	ReadBody(Self, GoalActor);
	const FVector At = Self->GetActorLocation();
	// Only the ground it will walk: it stops Stop short of the goal (a trunk its owner stood beside, 3 m on, set it
	// searching on every look as it trailed 4 m behind through the old growth).
	const float Ahead = FMath::Min(FVector::Dist2D(At, Goal) - Stop + BodyR * 0.5f, WRTune(TEXT("tame.way.look"), 700.f));
	if (Ahead < BodyR)
	{
		return false;
	}
	// Its body swept toward the goal, a step off the ground: something steep (a wall, a fence, rock, a trunk) in the way.
	// A slope it can walk answers with a floor's normal; the far side of a wall it hasn't reached yet is for the next look.
	const float HalfH = RoomHalfHeight();
	const FVector From(At.X, At.Y, At.Z - BodyHH + Lift() + HalfH);
	FHitResult Hit;
	if (!Self->GetWorld()->SweepSingleByChannel(Hit, From, From + (Goal - At).GetSafeNormal2D() * Ahead, FQuat::Identity, ECC_Pawn,
		FCollisionShape::MakeCapsule(RoomRadius(), HalfH), Query, Response))
	{
		return false;
	}
	if (Hit.bStartPenetrating || Hit.ImpactNormal.Z >= FloorZ)
	{
		return false;
	}
	// Something low it steps up onto or over (a stone, a root, a kerb): the same sweep a climb higher gets past it. The
	// cells call that ground it can walk on, so searching would only find the straight line again.
	const FVector Up(0.f, 0.f, FMath::Max(Step, FMath::Clamp(BodyR * WRTune(TEXT("tame.way.cellPerRadius"), 0.7f), 50.f, 150.f)));
	FHitResult High;
	const FVector Along = (Goal - At).GetSafeNormal2D() * FMath::Min(Ahead, Hit.Distance + BodyR);
	if (!Self->GetWorld()->SweepSingleByChannel(High, From + Up, From + Up + Along, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(RoomRadius(), HalfH), Query, Response)
		|| (!High.bStartPenetrating && High.ImpactNormal.Z >= FloorZ))
	{
		return false;
	}
	const UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Hit.GetComponent());
	InTheWay = FString::Printf(TEXT("%s (%s) %.1f m ahead, %.0f cm up, facing %.2f; a climb higher %s"), *GetNameSafe(Hit.GetActor()),
		Mesh ? *GetNameSafe(Mesh->GetStaticMesh()) : *GetNameSafe(Hit.GetComponent()), Hit.Distance / 100.f, Hit.ImpactPoint.Z - (At.Z - BodyHH),
		Hit.ImpactNormal.Z, High.bStartPenetrating ? TEXT("starts in something") : *FString::Printf(TEXT("meets %s %.1f m ahead"), *GetNameSafe(High.GetComponent()), High.Distance / 100.f));
	return true;
}

void FWRTameWay::StartSearch(AWRCreature* Self, const FVector& Goal, float Stop, const AActor* GoalActor, const FString& Why)
{
	Reset();
	ReadBody(Self, GoalActor);
	SearchWhy = Why;
	// Cells a little smaller than its body, so a gap it fits through has a cell centre in it.
	Cell = FMath::Clamp(BodyR * WRTune(TEXT("tame.way.cellPerRadius"), 0.7f), 50.f, 150.f);
	const FVector At = Self->GetActorLocation();
	const float Reach = FMath::Clamp(FVector::Dist2D(At, Goal) + 1500.f, 2500.f, WRTune(TEXT("tame.way.reach"), 6000.f));
	const int32 Half = FMath::Clamp(FMath::CeilToInt(Reach / Cell), 4, int32(WRTune(TEXT("tame.way.maxHalfCells"), 80.f)));
	Side = Half * 2 + 1;
	Low = FVector2D(At) - FVector2D((Half + 0.5f) * Cell);
	Grid.SetNum(Side * Side);
	StartIndex = Half * Side + Half;
	FCell& Start = Grid[StartIndex];
	Start.Z = At.Z - BodyHH;
	Start.Ground = 1;   // where it stands (pressed against a wall its body's room test there would fail)
	Start.Spent = 0.f;
	SearchGoal = Goal;
	WayGoal = Goal;
	SearchStop = Stop;
	bGoalOutside = IndexAt(FVector2D(Goal)) == INDEX_NONE;
	BestIndex = StartIndex;
	StartLeft = BestLeft = FVector::Dist2D(At, Goal);
	Tested = 0;
	Slices = 0;
	SearchMs = 0.0;
	// Where it got stuck lately is no way through.
	for (const FVector4& S : Sticks)
	{
		const FVector2D P(S.X, S.Y);
		for (float DX = -BodyR * 0.5f; DX <= BodyR * 0.5f + 1.f; DX += Cell * 0.5f)
		{
			for (float DY = -BodyR * 0.5f; DY <= BodyR * 0.5f + 1.f; DY += Cell * 0.5f)
			{
				const int32 I = IndexAt(P + FVector2D(DX, DY));
				if (I != INDEX_NONE && I != StartIndex)
				{
					Grid[I].Ground = 2;
				}
			}
		}
	}
	Open.Add({ StartLeft, 0.f, StartIndex });
	bSearching = true;
}

bool FWRTameWay::Search(AWRCreature* Self, double Now)
{
	const double BudgetMs = FMath::Min<double>(WRTune(TEXT("tame.way.tickMs"), 2.f), FrameBudgetMs());
	if (BudgetMs <= 0.0)
	{
		return false;   // the frame's share went to other tames: next tick
	}
	const UWorld* World = Self->GetWorld();
	const double T0 = FPlatformTime::Seconds();
	++Slices;
	const int32 MaxTested = int32(WRTune(TEXT("tame.way.maxCells"), 8000.f));
	const float Greed = WRTune(TEXT("tame.way.greed"), 1.5f);
	const FVector2D Goal2(SearchGoal);
	const float Reached = FMath::Max(SearchStop * 0.8f, Cell * 1.5f);
	auto Guess = [&](int32 I)
	{
		const FVector2D D = (Centre(I) - Goal2).GetAbs();
		return float(FMath::Max(D.X, D.Y) + 0.41421356 * FMath::Min(D.X, D.Y));
	};
	auto Rank = [](const FOpen& A, const FOpen& B) { return A.Rank < B.Rank; };
	bool bDone = false, bReached = false;
	int32 End = INDEX_NONE;
	for (int32 Count = 1; ; ++Count)
	{
		if ((Count & 7) == 0 && (FPlatformTime::Seconds() - T0) * 1000.0 >= BudgetMs)
		{
			break;
		}
		if (Open.Num() == 0 || Tested >= MaxTested)
		{
			bDone = true;
			End = BestIndex;
			break;
		}
		FOpen Top;
		Open.HeapPop(Top, Rank, EAllowShrinking::No);
		FCell& Here = Grid[Top.Index];
		if (Here.bDone || Top.Spent > Here.Spent + 0.01f)
		{
			continue;   // reached since by a shorter way
		}
		Here.bDone = true;
		const float Left = float(FVector2D::Distance(Centre(Top.Index), Goal2));
		if (Left < BestLeft)
		{
			BestLeft = Left;
			BestIndex = Top.Index;
		}
		if (Left <= Reached)
		{
			bDone = bReached = true;
			End = Top.Index;
			break;
		}
		const int32 X = Top.Index % Side, Y = Top.Index / Side;
		// A goal beyond the grid: the first edge cell reached nearer the goal is as far as this search goes (it walks there
		// and looks again). Searching on would test every cell it can reach in the grid before giving up.
		if (bGoalOutside && Left < StartLeft - Cell * 2.f && (X == 0 || Y == 0 || X == Side - 1 || Y == Side - 1))
		{
			bDone = true;
			End = Top.Index;
			break;
		}
		const float HereZ = Here.Z;
		for (int32 k = 0; k < 8; ++k)
		{
			const int32 NX = X + Steps8[k].X, NY = Y + Steps8[k].Y;
			if (NX < 0 || NY < 0 || NX >= Side || NY >= Side)
			{
				continue;
			}
			const int32 N = NY * Side + NX;
			FCell& Next = Grid[N];
			if (Next.bDone)
			{
				continue;
			}
			if (Next.Ground == 0)
			{
				TestCell(World, N, Top.Index);
				++Tested;
			}
			const bool bDiagonal = k >= 4;
			const float Run = bDiagonal ? Cell * 1.41421356f : Cell;
			if (Next.Ground != 1 || !CanStep(HereZ, Next.Z, Run))
			{
				continue;
			}
			if (bDiagonal && (Grid[Y * Side + NX].Ground != 1 || Grid[NY * Side + X].Ground != 1))
			{
				continue;
			}
			const float Spent = Top.Spent + Run + FMath::Abs(Next.Z - HereZ) * 0.5f;
			if (Spent < Next.Spent)
			{
				Next.Spent = Spent;
				Next.From = Top.Index;
				Open.HeapPush({ Spent + Guess(N) * Greed, Spent, N }, Rank);
			}
		}
	}
	const double TookMs = (FPlatformTime::Seconds() - T0) * 1000.0;
	SearchMs += TookMs;
	BudgetLeftMs -= TookMs;
	if (bDone)
	{
		FinishSearch(Self, End, bReached, Now);
	}
	return bDone;
}

void FWRTameWay::FinishSearch(AWRCreature* Self, int32 End, bool bReached, double Now)
{
	bSearching = false;
	Open.Empty();
	Corners.Reset();
	if (End != INDEX_NONE && End != StartIndex && (bReached || BestLeft < StartLeft - Cell * 2.f))
	{
		// The cells back to the start, then only its corners: a run through open cells needs nothing between.
		TArray<FVector> Cells;
		for (int32 I = End; I != INDEX_NONE && I != StartIndex; I = Grid[I].From)
		{
			Cells.Add(FVector(Centre(I), Grid[I].Z));
		}
		Algo::Reverse(Cells);
		FVector From(Centre(StartIndex), Grid[StartIndex].Z);
		for (int32 i = 0; i < Cells.Num(); ++i)
		{
			if (i + 1 < Cells.Num() && ClearLine(From, Cells[i + 1]))
			{
				continue;
			}
			Corners.Add(Cells[i]);
			From = Cells[i];
		}
		NoWays = 0;
	}
	else
	{
		// Shut in (or the goal is up where it can't climb): straight on as before for a while, longer each time.
		++NoWays;
		StraightUntil = Now + FMath::Min(WRTune(TEXT("tame.way.noWaySeconds"), 4.f) * float(1 << FMath::Min(NoWays - 1, 3)), 30.f);
		Grid.Empty();
	}
	UE_LOG(LogWildreach, Log, TEXT("TAMEWAY %s: %s, %d corners, %.0f m short of the goal at its end (%.0f m from here), %d cells tested in %.1f ms over %d ticks; looked for %s"),
		*Self->GetName(), bReached ? TEXT("a way round") : Corners.Num() ? TEXT("part of a way") : TEXT("no way"), Corners.Num(),
		BestLeft / 100.f, StartLeft / 100.f, Tested, SearchMs, Slices, *SearchWhy);
}

bool FWRTameWay::TestCell(const UWorld* World, int32 Index, int32 FromIndex)
{
	FCell& C = Grid[Index];
	C.Ground = 2;
	const FVector2D P = Centre(Index);
	const float FromZ = Grid[FromIndex].Z;
	// The ground there: up to a step or a cell's climb above where it comes from, a short drop below.
	const float Up = FMath::Max(Step, Cell) + 30.f;
	const float Down = Cell * 1.5f + Step + WRTune(TEXT("tame.way.drop"), 150.f);
	FHitResult Hit;
	if (!World->LineTraceSingleByChannel(Hit, FVector(P, FromZ + Up), FVector(P, FromZ - Down), ECC_Pawn, Query, Response)
		|| Hit.bStartPenetrating || Hit.ImpactNormal.Z < FloorZ)
	{
		return false;
	}
	C.Z = Hit.ImpactPoint.Z;
	// Room for its body standing there.
	const float HalfH = RoomHalfHeight();
	const FCollisionShape Room = FCollisionShape::MakeCapsule(RoomRadius(), HalfH);
	const FVector Stand(P, C.Z + Lift() + HalfH);
	if (World->OverlapBlockingTestByChannel(Stand, FQuat::Identity, ECC_Pawn, Room, Query, Response))
	{
		return false;
	}
	// And its body getting there from where the search came: a big rock or a cave wall is one-sided (a body wholly inside
	// it overlaps nothing, a ray starting in it meets nothing), so cells inside a boulder read as open ground. Coming in
	// from outside, the sweep meets its face (the forest walk's looks found trunks and boulders the cells walked through).
	FHitResult Into;
	if (World->SweepSingleByChannel(Into, FVector(Centre(FromIndex), FromZ + Lift() + HalfH), Stand, FQuat::Identity, ECC_Pawn, Room, Query, Response)
		&& !Into.bStartPenetrating && Into.ImpactNormal.Z < FloorZ)
	{
		return false;
	}
	C.Ground = 1;
	return true;
}

bool FWRTameWay::CanStep(float FromZ, float ToZ, float Run) const
{
	// Up a step, or a slope it can walk (about 45 degrees); down a little further (it drops off a low ledge).
	const float Climb = FMath::Max(Step, Run);
	return ToZ - FromZ <= Climb + 5.f && FromZ - ToZ <= Climb + WRTune(TEXT("tame.way.drop"), 150.f);
}

bool FWRTameWay::ClearLine(const FVector& A, const FVector& B) const
{
	int32 Prev = IndexAt(FVector2D(A));
	if (Prev == INDEX_NONE || Grid[Prev].Ground != 1)
	{
		return false;
	}
	const int32 N = FMath::Max(1, FMath::CeilToInt(FVector::Dist2D(A, B) / (Cell * 0.35f)));
	for (int32 i = 1; i <= N; ++i)
	{
		const int32 I = IndexAt(FMath::Lerp(FVector2D(A), FVector2D(B), float(i) / float(N)));
		if (I == INDEX_NONE || Grid[I].Ground != 1)
		{
			return false;
		}
		if (I != Prev)
		{
			if (!CanStep(Grid[Prev].Z, Grid[I].Z, Cell))
			{
				return false;
			}
			Prev = I;
		}
	}
	return true;
}

int32 FWRTameWay::IndexAt(const FVector2D& P) const
{
	if (Grid.Num() == 0)
	{
		return INDEX_NONE;
	}
	const int32 X = FMath::FloorToInt((P.X - Low.X) / Cell), Y = FMath::FloorToInt((P.Y - Low.Y) / Cell);
	return X < 0 || Y < 0 || X >= Side || Y >= Side ? INDEX_NONE : Y * Side + X;
}

FVector2D FWRTameWay::Centre(int32 Index) const
{
	return Low + FVector2D(Index % Side + 0.5f, Index / Side + 0.5f) * Cell;
}
