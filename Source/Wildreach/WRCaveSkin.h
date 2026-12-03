#pragma once

// The ground's side of the layers' rock (the Crystal caves, the Fungal caverns; WRCaveBuild.h): where a cave opens through
// a heightfield land's ground (a doline, a descent, a shaft, a vent, a gate's notch) the land leaves out every grid
// square with a hidden corner, so its edge runs in 4 m steps. The caves' skin over the ground round the hole is kept as
// far as two cells past that edge, sunk a few centimetres under the land where the land draws (the land wins there), and
// the part of it lying on the ground (from half a metre over it to 90 cm under it) is drawn as the land draws its ground:
// its material, colours and layers (the lip). So the stepped edge lies over ground of its own look: no slivers of sky,
// no steps. As the round island's own caves (WRLandCaves) do it.

#include "CoreMinimal.h"

struct FWRLandDef;
struct FWRCaveMesh;

namespace WRCaveSkin
{
	/** The ground (world cm) at a world point's column on the land's own triangles (each grid square split on the
	 *  diagonal the land splits it on), so the skin lies exactly on the land's ground. */
	WILDREACH_API float GroundZ(const FWRLandDef* L, float X, float Y);
	/** The land draws the grid square at this point (none of its corners hidden). */
	WILDREACH_API bool LandDraws(const FWRLandDef* L, float X, float Y);
	/** ... and the squares Reach cm off it all round (a quad of the skin reaching over a cut square's corner is kept). */
	WILDREACH_API bool LandAround(const FWRLandDef* L, float X, float Y, float Reach);
	/** Reads the tuning the workers use (land.flatDiagonal, layers.lip 0: no lip): on the game thread, before a cube. */
	WILDREACH_API void Prepare();
	/** A heightfield land a lip can be drawn for. */
	WILDREACH_API bool HasLip(const FWRLandDef* L);

	constexpr float LipDepth = 90.f, LipAbove = 50.f;

	/**
	 * The skin's triangles (Faced: in their facing order, indices into M's vertices) split into the rock (M.Tris) and the
	 * lip (M.Lip*: vertices of its own, the land's look), cut along a smooth line where they cross LipDepth under the
	 * ground. Depth: each vertex's depth under the ground's surface (cm). Vertices are in the caves actor's space
	 * (ActorLoc added gives world). M's rock arrays are compacted to the vertices the rock uses.
	 */
	WILDREACH_API void SplitLip(const FWRLandDef* L, FWRCaveMesh& M, TArray<float>& Depth, const TArray<int32>& Faced, const FVector& ActorLoc);
}
