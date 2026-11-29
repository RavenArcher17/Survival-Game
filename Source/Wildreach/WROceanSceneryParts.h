// The Ocean's scenery builders (cooks/build-biome-ocean.md 2.2-2.5): one function a kind, split across
// WROceanScenery.cpp (landmarks, shrines, camps, caves, the Drowned Hall, decoration) and WROceanSites.cpp (the hand
// sites and the kit). Internal to those files.
#pragma once

#include "CoreMinimal.h"
#include "WROceanLook.h"
#include "WROceanTypes.h"
#include "WROceanWorld.h"

namespace WROceanParts
{
	using namespace WROceanLook;

	struct FOcCtx
	{
		AWROceanScenery* A;
		FBuild B;
		const FWROceanData& D;
		FOcCtx(AWROceanScenery* InA, float Cull) : A(InA), B(InA, Cull), D(FWROceanData::Get()) {}
		/** The made shapes' instanced parts on this piece (OcGen), by shape, material and collision. */
		TMap<FString, UInstancedStaticMeshComponent*> GenParts;
		/** A world point (cm) in this piece's local space. */
		FVector L(const FVector& W) const { return B.Local(W); }
		/** The mean sea surface in local Z. */
		float SeaZ() const { return float(B.Local(FVector(A->GetActorLocation().X, A->GetActorLocation().Y, WRTideMeanZ())).Z); }
		static float WRTideMeanZ();
	};

	/** A gap in a room's wall where a passage or the way in meets it: toward Dir (local, flat, unit), HalfW across, Top
	 *  over the room's floor. */
	struct FOcOpening
	{
		FVector Dir = FVector::ForwardVector;
		float HalfW = 260.f;
		float Top = 450.f;
	};

	// WROceanScenery.cpp: rooms and passages (caves, the Drowned Hall)
	bool OcInOpening(const TArray<FOcOpening>& Open, const FVector& Dir, float R, float Slack);
	void OcRoomShell(FBuild& B, const FVector& Centre, float R, float H, const FLinearColor& Col, float Jitter, const TArray<FOcOpening>& Open);
	void OcRoomCollision(FBuild& B, const FVector& Centre, float R, float H, const TArray<FOcOpening>& Open, bool bUnderGround = false);
	void OcPassage(FBuild& B, const FVector& A, const FVector& Bp, float HalfW, float Ha, float Hb, const FLinearColor& Col, float Jitter, float FlareA, float FlareB);
	TMap<TWeakObjectPtr<AActor>, TArray<FVector>>& OcWays();
	void OcNoteWay(FBuild& B, const FVector& LocalA, const FVector& LocalB);
	/** A made shape (/Game/Art/Gen, Tools/art/ocean_meshes.py) on the piece, in M_Rock tinted (or the kit's material as
	 *  *Kit); false if the shape isn't there (the caller keeps its own). */
	bool OcGen(FOcCtx& C, const TCHAR* Name, const FVector& At, const FRotator& Rot, const FVector& Scale, const FLinearColor& Tint, bool bCollide, const FSurf* KitSurf = nullptr, bool bShadow = true);
	/** A boulder of the rock set fitted to Size, its bottom at Base sunk Sink, turned; one instanced part per rock and tint
	 *  (M_Rock tinted, or the kit's material as *Kit). */
	void OcRockInst(FOcCtx& C, int32 Which, const FVector& Size, const FVector& Base, const FRotator& Rot, const FLinearColor& Tint, bool bCollide, float Sink = 15.f, const FSurf* KitSurf = nullptr);
	/** (look round 2) The open sea's bearing from a point (local yaw); fallen blocks round a stack's foot. */
	float OcSeaYaw(FBuild& B, const FVector& At, float Reach);
	bool OcGenRock(FOcCtx& C, const TCHAR* Name, const FVector& At, const FRotator& Rot, const FVector& Scale, bool bCollide, bool bShadow = true);
	void OcTurfTop(FOcCtx& C, const FVector& Centre, float R, int32 Seed);
	/** (look round 5) A made shape in its own colours, instanced (M_OceanPaint, or M_OceanRock: bRock); giant kelp, a giant
	 *  clam, a red mangrove (and its thicket); see WROceanScenery.cpp. */
	bool OcGenPaint(FOcCtx& C, const TCHAR* Name, const FVector& At, const FRotator& Rot, const FVector& Scale, bool bCollide, bool bShadow = true, int32 Mat = 0, float Cull = 0.f);
	void OcKelpPlant(FOcCtx& C, const FVector& Floor, float Height, float Yaw, int32 Seed, bool bTall);
	void OcClamMade(FOcCtx& C, const FVector& Base, float Yaw, float Scale, int32 Seed);
	void OcMangrove(FOcCtx& C, const FVector& Base, float Yaw, float Scale, int32 Seed, bool bThicket = true);
	void OcSirensHeadland(FOcCtx& C, const FWROceanData::FCave* Cv);
	void OcApron(FOcCtx& C, const FVector& Centre, float R, int32 N, int32 Seed, float Skip = 0.f, float SkipHalf = 0.f, float Scale = 1.f);

	// WROceanScenery.cpp
	void Pound(FOcCtx& C);
	void BeaconStack(FOcCtx& C);
	void SpoutingHorn(FOcCtx& C);
	void DykeHead(FOcCtx& C);
	void LongDyke(FOcCtx& C);
	void ReefLighthouse(FOcCtx& C);
	void BellTower(FOcCtx& C);
	void Shrine(FOcCtx& C);
	void Camp(FOcCtx& C);
	void Runback(FOcCtx& C);
	void CaveMouth(FOcCtx& C);
	void Cave(FOcCtx& C);
	void Hall(FOcCtx& C);
	void TsunamiStone(FOcCtx& C);
	void Decor(FOcCtx& C);
	void HaewonHouse(FOcCtx& C);
	// WROceanSites.cpp
	bool Site(FOcCtx& C);
	/** The sea's sites (WROceanSitesSea.cpp), asked by Site. */
	bool SeaSite(FOcCtx& C);
	bool Kit(FOcCtx& C);
}
