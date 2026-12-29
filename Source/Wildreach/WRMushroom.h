// The mushrooms' flesh (12-28): the caverns' caps, stipes, gills, skirts and brackets as grown shapes. They were turned
// parts (FWRToolMesh::Lathe): flat discs on white pipes with even brown rings, one flat glowing sheet for the gills.

#pragma once

#include "CoreMinimal.h"

struct FWRToolMesh;
class UMaterialInterface;

namespace WRMushroom
{
	enum class EShape : uint8 { Parasol, Bell, Dome, Taut, Ball, House };

	/** A cap: At the middle of its rim, Up its axis, R across its half, H tall. */
	struct FCapDef
	{
		FVector At = FVector::ZeroVector;
		FVector Up = FVector::UpVector;
		float R = 50.f;
		float H = 20.f;
		EShape Shape = EShape::Dome;
		FLinearColor Top = FLinearColor(0.3f, 0.2f, 0.1f);      // its colour between middle and rim
		FLinearColor Centre = FLinearColor(0.2f, 0.12f, 0.06f); // its middle
		FLinearColor Rim = FLinearColor(0.4f, 0.32f, 0.22f);
		FLinearColor Fleck = FLinearColor(0.16f, 0.1f, 0.06f);  // the torn scales on it
		float Flecks = 0.f;   // 0 none .. 1 thick with them
		float Glow = -1.f;    // 0 and up: the cap itself glows (built for M_FungalGlow: alpha is light), else M_MushroomSkin's
		float Wave = 0.05f;   // how far its rim waves, of R
		int32 Seed = 1;
	};

	/** A stipe from Foot, H tall along Up, leaning Lean at its top. */
	struct FStipeDef
	{
		FVector Foot = FVector::ZeroVector;
		FVector Up = FVector::UpVector;
		FVector Lean = FVector::ZeroVector;
		float H = 100.f;
		float R = 10.f;
		float Bulb = 1.5f;    // its foot's swelling, times R
		float Flare = 1.2f;   // under the cap
		FLinearColor Colour = FLinearColor(0.45f, 0.42f, 0.36f);
		FLinearColor Soil = FLinearColor(0.16f, 0.12f, 0.08f);
		float Bands = 0.f;    // a parasol's snakeskin, 0..1
		int32 Seed = 1;
	};

	/** The cap's upper side with its rim rolled under. */
	void Cap(FWRToolMesh& M, const FCapDef& D);
	/** Its gills: thin blades from the stipe to the rim, the short ones between the long; alpha (light on M_FungalGlow, how
	 *  thin on M_MushroomSkin) Edge along each blade's edge, Groove deep between them. */
	void Gills(FWRToolMesh& M, const FCapDef& D, float StemR, const FLinearColor& Colour, float Edge, float Groove);
	/** How far above the rim's middle the gills meet the stipe (run the stipe up to it). */
	float GillTop(const FCapDef& D, float StemR);
	/** Builds the stipe and returns its top. */
	FVector Stipe(FWRToolMesh& M, const FStipeDef& D);
	/** The ragged skirt a veil left round the stipe at At: Drop long, Spread times the stem's radius wide. */
	void Skirt(FWRToolMesh& M, const FVector& At, const FVector& Up, float StemR, float Drop, float Spread, const FLinearColor& Colour, int32 Seed);
	/** A bracket fungus out of a wall at At facing Out: zoned rings on top, its pale growing edge, the pores below. */
	void Bracket(FWRToolMesh& M, const FVector& At, const FVector& Out, float R, float Th, float Droop, const FLinearColor& Inner, const FLinearColor& Outer, const FLinearColor& Edge, const FLinearColor& Under, int32 Seed);

	/** Vertex colour, a fine fibre in it, light through its thin parts (alpha): caps, stipes, brackets. */
	UMaterialInterface* SkinMaterial();
}
