#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "WRHeldBow.generated.h"

class UProceduralMeshComponent;
class UStaticMeshComponent;
struct FWRToolMesh;

/**
 * A bow in the hand that draws (Raven 12-27: "no pulling back, no holding it, it just shoots and it doesn't look right").
 * The old bow was one stiff model with its string carved on. This one is built in code, a shape and a stuff per kind
 * (hunting, yew, glassleg, nullwing, heartwood, Galespine): two limbs that bend, a string of a fixed length from tip to
 * tip that follows the drawing hand (so the limbs bend exactly as far as that string pulls them), and the arrow on it.
 *
 * Its own space: the grip in the fist at 0, X up the bow, Y away from the archer, Z to their right. The character fits it
 * to the fist (AWRCharacter::AttachHeld) and says each frame where the drawing fingers are.
 */
UCLASS()
class WILDREACH_API UWRHeldBow : public USceneComponent
{
	GENERATED_BODY()

public:
	UWRHeldBow();
	/** Which bow (an item id); builds it at rest. The same one again does nothing. */
	void Fit(FName BowId);
	/** This frame's pull: 0 at rest, 1 the whole way. Fingers: where they are in the bow's space (they take the string over
	 *  the first of the pull). SinceShot: seconds since it was loosed (the string hums; negative: long ago). */
	void Draw(float Pull, const FVector& Fingers, float SinceShot);
	/** The arrow on the string: its model and which way that runs (items.json ammo); an empty model: none. */
	void Nock(const FString& Model, const FString& Along);
	void SetShown(bool bShow);
	/** Where the string sits at rest where an arrow is nocked, in the bow's space (the hand reaches for it). */
	static FVector RestNock(FName BowId);

private:
	void Build(const FVector& NockAt);

	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Look;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Arrow;
	FName Kind;
	FString ArrowModel;
	FVector ArrowAlong = FVector::XAxisVector;
	float ArrowTail = 0.f;          // the tail's place along ArrowAlong in the arrow's own space
	FVector Nocked = FVector::ZeroVector;
	bool bBuilt = false;
	int32 BuiltVerts = 0;
};
