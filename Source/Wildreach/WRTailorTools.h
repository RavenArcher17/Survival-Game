#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "WRTailorTools.generated.h"

class USkeletalMesh;

/**
 * The hero's clothes and armour, cut in Blender (Tools/art/tailor) and put into the game's outfit meshes: called from
 * Python (Tools/art/tailor/import_outfits.py). Not through FBX: a round trip turns the bones' rest frames, and a piece
 * that follows the body's pose must have the body's own. Editor builds only; elsewhere they do nothing.
 */
UCLASS()
class WILDREACH_API UWRTailorTools : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Put a tailored shape (a .wrt file, tailor/wrt.py) into an outfit mesh in place of what it held: points, weights by
	 *  bone name, surfaces and materials. Its skeleton stays; Bones, a body mesh, gives a new asset its own. Its lower
	 *  levels are dropped (make them again after). Returns what went wrong, or nothing. */
	UFUNCTION(BlueprintCallable, Category = "Wildreach|Editor")
	static FString BuildPiece(USkeletalMesh* Mesh, const FString& File, USkeletalMesh* Bones = nullptr);

	/** Move every level of a body mesh's points by a shape file (tailor/builds.py: points and how far each goes, cm), each
	 *  taking the move of the nearest given points. Returns what went wrong, or nothing. */
	UFUNCTION(BlueprintCallable, Category = "Wildreach|Editor")
	static FString ShapeBody(USkeletalMesh* Mesh, const FString& File);
};
