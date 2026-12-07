#pragma once

// An island's top as it is dressed (look round 12-03; cooks/biome-sky.md 2.2, 2.4, 2.14): the worn paths between its
// places, its terraces' beds, its paving, and what grows at any point of it. One model for the ground's colour and layers
// (WRSkyIsland.cpp), the dressing built with the island (WRSkyDecor.cpp) and the grass near the view (WRSkyCover.cpp), so
// a path the ground shows is a path the shrubs and the grass keep off. Points are island-local cm at home (X along its
// long axis), as the island's actor lays them out.

#include "CoreMinimal.h"
#include "WRSkyIsleTypes.h"

namespace WRSkyTop
{
	/** What a point of the top is. */
	struct FSample
	{
		/** The ground's colour (linear; alpha 1 - roughness) and its six layers (litter, moss, soil, grass, stones, sand: the
		 *  island ground's UV1-UV3). */
		FLinearColor Col = FLinearColor::White;
		float Layers[6] = { 0.f, 0.f, 0.f, 1.f, 0.f, 0.f };
		/** How wet it is (the island ground's first UV: darker and glossier). */
		float Wet = 0.f;
		/** How thick the grass grows there (0 bare .. 1), on a worn path (0 .. 1 its middle), under paving (0 .. 1). */
		float Grass = 1.f, Path = 0.f, Paved = 0.f;
		/** A garden bed's crop: -1 none, 0 flax, 1 cloudberry, 2 dug ground gone to weeds. */
		int32 Bed = -1;
		/** Wildflowers in drifts (0..1) and their colour (linear). */
		float Flowers = 0.f;
		FLinearColor Petal = FLinearColor::White;
		/** Under a lagoon's or a pool's water; on a terrace's bank (its riser). */
		bool bWater = false, bBank = false;
	};

	struct FPlan
	{
		/** The top's places (sites, kit, bridge ends, a gangway's end, a fall's head). */
		TArray<FVector2D> Places;
		/** Worn paths between them: polylines, their widths and boxes. */
		struct FPath { TArray<FVector2D> Pts; float Width = 200.f; FBox2D Box = FBox2D(ForceInit); };
		TArray<FPath> Paths;
		/** The falls' streams across the top, each straight out along its bearing from the middle to its lip (60 cm past
		 *  the outline), from a spring Run cm in, wandering a little and widening to the lip (WRSkyScenery2 Falls draws
		 *  the water; the top paints its bed and keeps the grass out of it). */
		struct FStream { int32 Fall = 0; float Ang = 0.f, Edge = 0.f, Run = 0.f, Width = 600.f; };
		TArray<FStream> Streams;
		/** A terraced top's risers, the middle of each as a fraction of the way out (inner to outer). */
		TArray<float> Risers;
	};

	/** The island's plan (made on first ask, kept: the data it is made from never changes). */
	const FPlan& PlanOf(const FWRSkyIsleData::FIsland& I);
	/** A stream's middle (local cm) and half its width at T (0 its spring .. 1 its lip): one shape for the water and the
	 *  top under it. */
	void StreamAt(const FPlan::FStream& St, float T, FVector2D& OutMid, float& OutHalf);
	/** A world point in the island's frame at home (its drift taken off), and back (cm). */
	FVector2D HomeLocal(const FWRSkyIsleData::FIsland& I, const FVector& World);
	FVector2D HomeWorld(const FWRSkyIsleData::FIsland& I, const FVector2D& Local);
	/** How far out a local point is (0 the middle, 1 the outline). */
	float RhoOf(const FWRSkyIsleData::FIsland& I, const FVector2D& Local);
	/** The top at a local point. Slope: 1 - the surface normal's Z (the lip's roll-over shows rock); bNearFlue: the
	 *  Flue's spore crust on the islands round it. */
	FSample At(const FWRSkyIsleData::FIsland& I, const FVector2D& Local, float Slope = 0.f, bool bNearFlue = false);
	/** Where a gangway lift's deck reaches the island (its lip, just inside the turf's roll-over), going from its shaft's
	 *  foot toward its landing (world cm, xy). False when the line never crosses the outline. */
	bool GangwayEnd(const FWRSkyIsleData::FIsland& I, const FVector& Foot, const FVector& Landing, FVector& OutEnd);
	/** Seeded smooth value noise, -1..1. */
	float Noise(float X, float Y, int32 Seed);
	/** The slab grid a temple's paving is laid on (local cm): the slab a point falls in, and how far it is from its
	 *  nearest joint (cm). */
	constexpr float SlabSize = 180.f;
	FIntPoint SlabAt(const FVector2D& Local, float* OutJoint = nullptr);
}
