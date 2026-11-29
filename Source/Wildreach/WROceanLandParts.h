// The Ocean shore's land places' own pieces (slice 10 look pass): the made shapes of Tools/art/ocean_land_meshes.py
// (/Game/Art/Gen/SM_OceanLand*) placed on a piece, the Saltkin houses with their doors, shutters, forecourts and yards,
// boats on ribs, racks, jars. Used by WROceanSites.cpp (the land sites and the kit). Names start Ol.
#pragma once

#include "CoreMinimal.h"
#include "WROceanSceneryParts.h"

namespace WROceanParts
{
	/** A made shape of ocean_land_meshes.py on the piece in its own colours (M_OceanRock), a static mesh part each (Nanite
	 *  draws them together), drawn as far as the piece. False if the shape isn't there. */
	bool OlGen(FOcCtx& C, const TCHAR* Name, const FVector& At, const FRotator& Rot, const FVector& Scale = FVector(1.f), bool bCollide = true, bool bShadow = true);
	/** A made shape in the look kit's tinted material as S (bronze, gold, carved wood: no colours of its own). */
	bool OlGenKit(FOcCtx& C, const TCHAR* Name, const FVector& At, const FRotator& Rot, const FVector& Scale, const FSurf& S, bool bCollide = false);
	/** A floor height (local Z) for a footprint HalfX x HalfY round Centre turned Yaw: the highest ground under it, but no
	 *  more than MaxDrop over the lowest (the house cut into the slope then). */
	float OlFloor(FBuild& B, const FVector& Centre, float Yaw, float HalfX, float HalfY, float MaxDrop = 140.f);

	enum class EOlHouse : uint8 { A, B, C, D, RuinA, RuinB, FloorA, FloorB, FloorC, Hall };
	struct FOlHouseOpts
	{
		bool bTerrace = true;      // the lookout forecourt before the door
		bool bYard = true;         // a dry-stone yard behind
		bool bDressing = true;     // jars, nets, racks
		bool bSail = false;        // re-roofed with sailcloth (the newcomers' village)
		bool bLived = false;       // lived in now (doors shut, a lamp, smoke)
		float MaxDrop = 140.f;
	};
	/** The house's size as its mesh has it (cm): length along its local Y, depth along X (the door wall +X), eaves. */
	FVector OlHouseSize(EOlHouse Kind);
	/** A Saltkin house of the given kind standing at XY (local; Z from the ground), its door wall turned to Yaw, with its
	 *  doors and shutters (painted, faded), its forecourt, yard and dressing as asked. Returns its floor Z. */
	float OlHouse(FOcCtx& C, const FVector& At, float Yaw, EOlHouse Kind, int32 Seed, const FOlHouseOpts& O = FOlHouseOpts());
	/** A run of dry-stone wall (SM_OceanLandDryWall_A) from A to B (local XY), each 5 m length on its own ground. */
	void OlDryWall(FOcCtx& C, const FVector& A, const FVector& Bt, float Scale = 1.f);
	/** A clay jar (Kind 0 amphora, 1 squat salt jar, 2 pitcher), its foot at Base, H tall. */
	void OlJar(FBuild& B, const FVector& Base, float H, int32 Kind, const FLinearColor& Col, float Tilt = 0.f, float Yaw = 0.f);
	/** Nets hung to dry over a rail on two posts (draped folds, cork floats, a heap on the ground). */
	void OlNetRack(FBuild& B, const FVector& Base, float Yaw, float Len, int32 Seed);
	/** A drying rack of poles hung with split fish (Kind 0) or kelp (Kind 1), Tall times the usual 1.75 m (kelp hung
	 *  thicker on a taller one). */
	void OlDryRack(FBuild& B, const FVector& Base, float Yaw, float Len, int32 Kind, int32 Seed, float Tall = 1.f);
	/** A boat on ribs: Length cm, its keel along X through Base, turned Rot; Planked 0..1 how far its strakes go up from
	 *  the keel; Broken 0..1 strakes missing; Seed; the planks' look. */
	void OlBoat(FBuild& B, const FVector& Base, const FRotator& Rot, float Length, float Planked, float Broken, int32 Seed, const FSurf& Plank, bool bCollide = true);
	/** A creel (a wicker lobster pot) on the ground. */
	void OlCreel(FBuild& B, const FVector& Base, float Yaw);
	/** A great stud-link chain from P0 to P1 sagging SagCm, its links Link cm long (SM_OceanLandLink_A in S, alternate
	 *  links turned a quarter round it); bBrokenEnd: its last link snapped open (_B) in Break. */
	void OlChain(FOcCtx& C, const FVector& P0, const FVector& P1, float Link, float SagCm, const FSurf& S, bool bBrokenEnd = false, const FSurf* Break = nullptr);
	/** A candle (its flame lit at night). */
	void OlCandle(FBuild& B, const FVector& Base, float H);
	/** The Drowned Colossus made (SM_OceanLandColossus_A) with its whaling chain, harpoons, stake and the eye's glint, on
	 *  a piece whose origin is the landmark's (the "colossus" kind; +X toward the pass): WROceanScenery.cpp's dispatch
	 *  builds it. Frame: the landmark's space in the piece's (identity on its own piece). */
	void OlColossus(FOcCtx& C, const FTransform& Frame = FTransform::Identity);
	/** A small faded paint for a door or shutter by seed (teal, ochre red, sea blue, sage, plain grey wood). */
	FSurf OlPaint(int32 Seed, float Fade = 1.f);
}
