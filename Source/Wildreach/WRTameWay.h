#pragma once

#include "CoreMinimal.h"
#include "CollisionQueryParams.h"

class AWRCreature;
class UWorld;

/**
 * A tame's way round walls (12-09). Following its owner, walking back to the spot it was told to stay at, or called, it
 * used to walk straight at the spot and stand pushing into the first wall, fence or rock between (a tame left in a
 * walled yard never came out to its owner back at camp).
 *
 * Now it looks ahead now and then: when something steep is in its way (a sweep of its body toward the goal, tame.way.look
 * ahead) or it has made no headway for a moment (tame.way.stuckSeconds), it searches a small grid over the ground around
 * it for a way. Cells are tested only as the search reaches them (ground under the cell, room for its body over it, a
 * climb or drop it can walk), a slice of the search each tick (tame.way.tickMs each, tame.way.frameMs for every tame
 * together), and it walks the way found corner to corner. A goal beyond the grid gets the cell nearest it, and it looks
 * again from there. A tame shut in with no way out goes straight as before for a while (tame.way.noWaySeconds, longer
 * each time). Flying and swimming tames go straight.
 */
struct FWRTameWay
{
	/** Which way to walk toward Goal this tick (flat, unit length), or zero while it thinks. Stop: how close is close;
	 *  GoalActor (its owner, a rider who called it): never in its own way, nor what it holds. */
	FVector Toward(AWRCreature* Self, const FVector& Goal, float Stop, const AActor* GoalActor = nullptr);
	/** It has got there (or stopped for something else): the next walk starts fresh. */
	void Settle();
	void Reset();

private:
	struct FCell
	{
		float Z = 0.f;
		float Spent = MAX_flt;
		int32 From = INDEX_NONE;
		uint8 Ground = 0;   // 0 untested, 1 it can stand there, 2 it can't
		bool bDone = false;
	};
	struct FOpen
	{
		float Rank = 0.f;
		float Spent = 0.f;
		int32 Index = INDEX_NONE;
	};

	FVector Pick(AWRCreature* Self, const FVector& Goal, float Stop, const AActor* GoalActor);
	void ReadBody(const AWRCreature* Self, const AActor* GoalActor);
	float Lift() const;
	float RoomHalfHeight() const;
	float RoomRadius() const;
	void StartSearch(AWRCreature* Self, const FVector& Goal, float Stop, const AActor* GoalActor, const FString& Why);
	/** A slice of the search; true when it has finished (Corners filled, or nothing found). */
	bool Search(AWRCreature* Self, double Now);
	void FinishSearch(AWRCreature* Self, int32 End, bool bReached, double Now);
	bool TestCell(const UWorld* World, int32 Index, int32 FromIndex);
	bool Blocked(AWRCreature* Self, const FVector& Goal, float Stop, const AActor* GoalActor);
	/** Every cell on the line from A to B tested open, with walkable steps between: no need to turn at the corner between. */
	bool ClearLine(const FVector& A, const FVector& B) const;
	bool CanStep(float FromZ, float ToZ, float Run) const;
	int32 IndexAt(const FVector2D& P) const;
	FVector2D Centre(int32 Index) const;

	// The way being walked (feet height), and where the goal was when it was found.
	TArray<FVector> Corners;
	FVector WayGoal = FVector::ZeroVector;

	// The search, spread over ticks; the grid is kept while its way is walked (ClearLine looks through it).
	TArray<FCell> Grid;
	TArray<FOpen> Open;
	FVector2D Low = FVector2D::ZeroVector;
	FVector SearchGoal = FVector::ZeroVector;
	float SearchStop = 0.f;
	float Cell = 100.f;
	int32 Side = 0;
	int32 StartIndex = INDEX_NONE;
	int32 BestIndex = INDEX_NONE;
	float BestLeft = MAX_flt;
	float StartLeft = 0.f;
	int32 Tested = 0;
	int32 Slices = 0;
	double SearchMs = 0.0;
	bool bSearching = false;
	bool bGoalOutside = false;
	FString SearchWhy;   // what set it looking (the log)

	// Its body, read when a search starts.
	float BodyR = 34.f, BodyHH = 88.f, Step = 45.f, FloorZ = 0.7f;
	FCollisionQueryParams Query;
	FCollisionResponseParams Response;
	FString InTheWay;   // what the last look met

	// Headway, looking ahead, and the wait after finding no way.
	FVector HeadwayAt = FVector::ZeroVector;
	double HeadwaySince = 0.0;
	double LastCall = -100.0;
	double NextLookAt = 0.0;
	double NextSkipAt = 0.0;
	double StraightUntil = 0.0;
	int32 NoWays = 0;
	FVector LastDir = FVector::ZeroVector;
	TArray<FVector4> Sticks;   // where it got stuck lately (W: when), kept out of its searches (tame.way.stuckMemory s)
};
