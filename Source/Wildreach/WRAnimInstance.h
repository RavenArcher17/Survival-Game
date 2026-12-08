#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "WRAnimInstance.generated.h"

class UAnimSequenceBase;

/**
 * Layered, blended animation for the player and the creatures, built in code (no animation blueprint), so it runs the
 * same headless, in the editor and in packaged builds.
 *
 * Layers, bottom to top:
 *   locomotion  idle / walk / run, blended by speed and by the direction of travel against the facing (forward, back,
 *               strafes, diagonals between them), all on one shared foot phase so the cycles stay in step; the phase
 *               runs at the real ground speed over each clip's stride, so the feet don't skate.
 *   upper       loops (block, rifle aim) and one-shots (swings, casts, hits, shots) from the upper-body root up; the
 *               legs keep the locomotion while moving and join in while standing.
 *   full        loops (fall, swim) and one-shots (dodge, death, gathering) over the whole body.
 * Every change crossfades (anim.* in tuning.json). Standing still, the legs stay put while the facing swings (the
 * upper body twists to follow) until a turn-in-place clip steps them round.
 * On uneven ground, last: the survivor standing on a slope sinks its hips to the lower foot and bends the other leg up
 * (SetLegs, Input.FootLift); a creature with the generated four- or six-legged skeleton (SetCreatureLegs, Input.Feet)
 * tilts its body to the ground under its feet, sinks so the lowest can reach, and every leg reaches its own ground,
 * standing or walking (two-bone IK; the knees bend as the clips bend them, a stepping foot keeps its lift). A legless
 * creature with a spine chain (SetCreatureSpine, Input.Spine: Glacimaw) lies along the ground under every joint.
 *
 * Game thread: the owner fills Input every tick and calls PlayOneShot; NativeUpdateAnimation steps the state and hands
 * the proxy a list of weighted clip samples, which it blends on the animation thread.
 */

/** Where a one-shot or loop plays. */
enum class EWRAnimLayer : uint8
{
	Upper,
	Full,
};

/** One locomotion clip for AddLocoSet. */
struct FWRLocoClipDesc
{
	UAnimSequenceBase* Clip = nullptr;
	float Angle = 0.f;   // travel direction against the facing: 0 forward, 90 right, 180 back, -90 left
	int32 Gait = 0;      // 0 walk, 1 run
	float Speed = 0.f;   // cm/s at play rate 1; 0 = measure it from the clip's feet; < 0 = never speed-match (a wing flap)
	int32 Way = 0;       // 0: which way by its feet; 1: as filed; -1: backward (a gait whose feet mislead the measure)
};

/** What a clip's feet say about it (measured once per clip, see WRAnimDetail). */
struct FWRClipGait
{
	float Speed = 0.f;             // mesh units / s of ground speed at play rate 1 (0: couldn't tell)
	FVector2D Travel = FVector2D::ZeroVector;  // which way the clip walks, in mesh space
	float FirstPlant = 0.f;        // cycle phase (0..1) where the first foot touches down
	TArray<float> Plants;          // every foot's touch-down phase, lined up so FirstPlant is 0
	float FirstPlantBackward = 0.f;  // the same for the clip played backward (a gait whose feet cycle the wrong way)
	TArray<float> PlantsBackward;
	FString Detail;                // each foot's planted slide (bone, steps, x y), for the warning when the way is off
	bool bWayUnclear = false;      // the feet's slides cancel out: no way to tell which way it walks (Travel zero)
	FVector2D Swing = FVector2D::ZeroVector;  // which way the lifted feet move (forward, for a gait that walks), mesh space
	float StridePace = 0.f;        // pace from each foot's stride (its reach along the way) over its time planted, mesh units / s
};

/** A creature leg (the generated quadruped / hexapod skeleton: <leg>_upper, _lower, _foot; the foot runs ankle to toe). */
struct FWRCreatureLeg
{
	FName Upper, Lower, Foot;
};

/** Up to six legs of a creature on uneven ground, filled by the owner (game thread traces under each foot). Mesh space:
 *  lengths in mesh units, the clip's ground is z = 0. */
struct FWRCreatureFeet
{
	static constexpr int32 MaxLegs = 6;
	float Ground[MaxLegs] = { 0.f };                  // height of the ground under each foot
	FVector Normal[MaxLegs];                          // the ground's normal there
	FVector2D At[MaxLegs];                            // where it was sampled (the foot's position)
	float BodyAlpha = 0.f;                            // 0..1: the body tilts to the ground (and sits on it)
	float LegAlpha = 0.f;                             // 0..1: each foot reaches its own ground (off while dead)
	FWRCreatureFeet() { for (int32 i = 0; i < MaxLegs; ++i) { Normal[i] = FVector::UpVector; At[i] = FVector2D::ZeroVector; } }
};

/** Numbers for the creature feet, read on the game thread (tuning anim.creatureFeet) and handed to the proxy. */
struct FWRCreatureFeetTune
{
	float MaxPitch = 30.f, MaxRoll = 15.f;   // degrees the body may tilt to the ground
	float TiltScale = 1.f;                   // share of the ground's slope the body takes
	float Pivot = 1.f;                       // the tilt turns about the feet (0) .. the hips (1)
	float MaxDrop = 0.35f, MaxRaise = 0.5f;  // x leg length: the body may sink / a foot may rise this far
	float FootMaxTilt = 35.f;                // degrees a foot may lie over to its ground
};

/** A legless creature's body on uneven ground (Tools/art/rig_special.py's worm: spine1 .. spineN, then its head),
 *  filled by the owner: the ground under each joint, tail end first, in mesh space (the clip's ground is z = 0). */
struct FWRCreatureSpine
{
	static constexpr int32 MaxJoints = 16;
	float Ground[MaxJoints] = { 0.f };
	float Alpha = 0.f;                 // 0..1: the body lies along that ground
};

/** A creature's body language over every clip (cooks/cookpass-creatures.md 3.1), degrees, filled by its owner each
 *  tick: the head's aim spread over the neck (60%) and head (40%), the neck's dip / lift, the head's tilt, and the spine's
 *  gesture / flinch / pant / slump spread evenly over the spine bones. Yaw + turns right, pitch + noses up, roll + lifts
 *  the right side. */
struct FWRCreatureBodyInput
{
	float LookYaw = 0.f, LookPitch = 0.f, LookAlpha = 0.f;
	float NeckPitch = 0.f;
	float HeadYaw = 0.f, HeadRoll = 0.f;
	float SpineYaw = 0.f, SpinePitch = 0.f, SpineRoll = 0.f;
};

/** A bone's proportion (cookpass-creatures 3.5): its uniform scale (it and everything under it) and its length (its
 *  offset from its parent x Length: a longer neck or tail without a thicker one). */
struct FWRBoneShape
{
	FName Bone;
	float Scale = 1.f;
	float Length = 1.f;
};

/** Per-tick input from the owner. */
struct FWRAnimInput
{
	FName Set = NAME_None;             // locomotion set (AddLocoSet)
	float Speed = 0.f;                 // ground speed, cm/s
	float Angle = 0.f;                 // travel direction against the actor's facing, degrees
	float ActorYaw = 0.f;              // world yaw of the actor (turn in place keeps the legs while it swings)
	float TurnStepSpeed = 0.f;         // creatures turning on the spot: cm/s of stepping to show
	bool bTurnInPlace = false;         // standing and free to turn in place (not falling, swimming, mid one-shot)
	bool bGrounded = true;             // footsteps only on the ground
	float IdleRate = 1.f;              // e.g. slow breathing while asleep
	UAnimSequenceBase* UpperLoop = nullptr;  // e.g. block idle, rifle aim
	UAnimSequenceBase* FullLoop = nullptr;   // e.g. swimming, falling
	float FullLoopStart = 0.f;         // seconds into FullLoop to start from
	bool bFullLoopHold = false;        // play FullLoop once and hold its last frame (falling)
	float ExtraTwist = 0.f;            // degrees of upper-body turn on top of turn in place (a crossbow held across the body)
	float FootLift[2] = { 0.f, 0.f };  // cm the ground under the left / right foot sits above the capsule's bottom (slopes)
	FWRCreatureFeet Feet;              // creatures with SetCreatureLegs: the ground under every foot
	FWRCreatureSpine Spine;            // creatures with SetCreatureSpine: the ground under every joint
	FWRCreatureBodyInput Body;         // creatures with SetBodyChains: head aim, dips, the spine's gestures
};

/** A clip sample for the animation thread. */
struct FWRAnimSample
{
	const UAnimSequenceBase* Clip = nullptr;
	float Time = 0.f;
	float Weight = 0.f;
	float RemoveYaw = 0.f;  // degrees taken off the pose's root about the vertical (a turn clip's own turn)
	bool bLoop = false;
};

/** Everything the animation thread needs for one frame. */
struct FWRAnimFrame
{
	TArray<FWRAnimSample> Loco, UpperLoop, UpperShot, FullLoop, FullShot;
	float UpperLoopAlpha = 0.f, UpperShotAlpha = 0.f, FullLoopAlpha = 0.f, FullShotAlpha = 0.f;
	float LegsMoving = 0.f;   // 0: the upper layer takes the whole body, 1: the legs keep the locomotion
	float RootYaw = 0.f;      // degrees: the whole pose about the vertical (legs left behind by a swinging facing)
	float SpineTwist = 0.f;   // degrees: spread over SpineBones so the upper body faces the actor
	FName UpperRoot;
	TArray<FName> SpineBones;
	float FootLift[2] = { 0.f, 0.f };
	// How far the pelvis may drop / a foot rise on a slope (cm): read on the game thread (tuning isn't safe to read from
	// the animation workers while the host changes the world's settings).
	float FootMaxDrop = 35.f, FootMaxRaise = 45.f;
	TArray<FName> LegBones;   // left thigh, knee, foot, then right: feet planted on slopes (pelvis down, two-bone IK)
	// Creatures: the body tilts to the ground under its feet, sinks so the lowest can reach, each leg reaches its own.
	TArray<FWRCreatureLeg> CreatureLegs;
	FWRCreatureFeet Feet;
	FWRCreatureFeetTune FeetTune;
	// Legless creatures: each spine bone turns so the joints lie along the ground under them.
	TArray<FName> CreatureSpine;
	FWRCreatureSpine Spine;
	float SpineMaxBend = 35.f;  // degrees a bone may turn to follow the ground
	FVector MeshForward = FVector::ForwardVector;
	TArray<TPair<FName, float>> PoseLift;  // bones turned nose-up (degrees, about the body's side axis) over every clip
	float TurnWeight = 0.f;   // a turn-in-place clip's share of the locomotion (the hero blends it over motion matching)
	// Creatures' body language and proportions (cookpass-creatures 3.1, 3.5).
	FWRCreatureBodyInput Body;
	TArray<FName> BodyNeck;   // the neck bones root first, the head last
	TArray<FName> BodySpine;  // the spine bones under the neck, root first
	TArray<FWRBoneShape> Shape;
};

struct FWRAnimProxy : public FAnimInstanceProxy
{
	FWRAnimProxy() = default;
	explicit FWRAnimProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

	virtual bool Evaluate(FPoseContext& Output) override;

	FWRAnimFrame Frame;

protected:
	/** The bottom layer (locomotion) into Output; false leaves the reference pose. A subclass may swap in its own
	 *  locomotion (UWRHeroAnimInstance: motion matching). */
	virtual bool EvaluateLoco(FPoseContext& Output) { return SampleBlend(Frame.Loco, Output); }
	/** After every layer and the lifts, before the feet are planted: a subclass's last touches (the hero's proportions,
	 *  stance, aim). */
	virtual void PostLayers(FPoseContext& Output) {}
	/** A creature's proportions (Frame.Shape) and body language (Frame.Body over BodyNeck / BodySpine). */
	void ApplyCreatureShape(FCompactPose& Pose) const;
	void ApplyCreatureBody(FCompactPose& Pose) const;
	/** Sample and blend a weighted list into Out; false if the list is empty. */
	bool SampleBlend(const TArray<FWRAnimSample>& Samples, FPoseContext& Out) const;
private:
	void RefreshMasks(const FBoneContainer& Bones);
	void PlantFeet(FCompactPose& Pose) const;
	void PlaceCreatureFeet(FCompactPose& Pose) const;
	void PlaceCreatureSpine(FCompactPose& Pose) const;
	TArray<uint8> UpperMask;  // per compact bone: 1 from the upper-body root up
	uint16 MaskSerial = 0;
	FName MaskRoot;
	bool bMaskValid = false;
};

UCLASS(Transient, NotBlueprintable)
class WILDREACH_API UWRAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** Forget every set and clip (before a new body's art is set up). */
	void ResetSetup();
	/** A locomotion set: an idle and walk / run clips by direction. Call after the mesh has its scale (measured paces
	 *  are in mesh units). */
	void AddLocoSet(FName Name, UAnimSequenceBase* Idle, const TArray<FWRLocoClipDesc>& Clips);
	/** Turn-in-place clips for a set (they turn the body ~90 degrees each way; their own turn is measured). */
	void SetTurnClips(FName Set, UAnimSequenceBase* Left, UAnimSequenceBase* Right);
	/** Upper-body layer: the bone it starts at (and everything below it in the hierarchy), and the spine bones that
	 *  share the twist when the upper body turns away from the legs. */
	void SetUpperBody(FName Root, const TArray<FName>& Spine);
	/** Leg chains for planting the feet on slopes: left thigh, knee, foot, right thigh, knee, foot (empty: off). */
	void SetLegs(const TArray<FName>& Bones) { LegBones = Bones.Num() == 6 ? Bones : TArray<FName>(); }
	bool HasLegs() const { return LegBones.Num() == 6; }
	FName FootBone(int32 Side) const { return HasLegs() ? LegBones[Side == 0 ? 2 : 5] : NAME_None; }
	/** Creature legs for uneven ground (4 or 6; anything else turns it off): the owner fills Input.Feet each tick. */
	void SetCreatureLegs(const TArray<FWRCreatureLeg>& Legs);
	const TArray<FWRCreatureLeg>& GetCreatureLegs() const { return CreatureLegs; }
	/** The generated quadruped / hexapod skeleton's legs (<FL|FR|ML|MR|RL|RR>_upper / _lower / _foot), front first; empty
	 *  if the skeleton has fewer than four of them (pack creatures, humanoids). */
	static TArray<FWRCreatureLeg> FindCreatureLegs(const FReferenceSkeleton& Ref);
	/** A legless creature's joints for uneven ground (3 to FWRCreatureSpine::MaxJoints; anything else turns it off): the
	 *  owner fills Input.Spine each tick. */
	void SetCreatureSpine(const TArray<FName>& Joints);
	const TArray<FName>& GetCreatureSpine() const { return CreatureSpine; }
	/** rig_special.py's worm: spine1, spine2 ... each the child of the one before, then that chain's first child (the
	 *  head); empty for anything with legs or fewer than three spine bones. */
	static TArray<FName> FindCreatureSpine(const FReferenceSkeleton& Ref);
	/** Where the cycles start: the foot phase (0..1 of a stride) and seconds into the idle, so a pack doesn't breathe and
	 *  step in unison. */
	void SetStartPhase(float LocoPhase, float IdleSeconds);
	/** The body's forward in mesh space (for finding an attack clip's strike). */
	void SetMeshForward(const FVector& Forward) { MeshForward = Forward; }
	/** Bones turned nose-up by these degrees on top of every clip, e.g. a bought mesh whose clips hang its head low. */
	void SetPoseLift(const TArray<TPair<FName, float>>& Lift) { PoseLift = Lift; }
	/** A creature's neck (root first, the head last) and the spine bones under it, for Input.Body (cookpass-creatures 3.1). */
	void SetBodyChains(const TArray<FName>& Neck, const TArray<FName>& Spine) { BodyNeck = Neck; BodySpine = Spine; }
	bool HasBodyChains() const { return BodyNeck.Num() > 0; }
	/** A creature's proportions: bones scaled / lengthened over every clip (creatures.json shape). */
	void SetShape(const TArray<FWRBoneShape>& In) { Shape = In; }

	/** Play a clip once. Rate 0 keeps 1. Start skips into it, Delay holds its first frame first, bHold keeps the last
	 *  frame until the layer gets something else. Returns its play time in seconds (Delay included). */
	float PlayOneShot(UAnimSequenceBase* Clip, EWRAnimLayer Layer, float Rate = 1.f, float Start = 0.f, float Delay = 0.f, bool bHold = false);
	/** A one-shot timed to gameplay (a swing warped to its move row): from Start at RateA until clip time SwitchAt, then
	 *  at RateB (the coil fitted to the wind-up, the strike to the active window, the follow-through after it). Returns
	 *  its play time. */
	float PlayOneShotWarped(UAnimSequenceBase* Clip, EWRAnimLayer Layer, float Start, float RateA, float SwitchAt, float RateB, float SwitchAt2, float RateC, float Delay = 0.f);
	/** Fade out whatever one-shot plays on a layer. */
	void StopOneShot(EWRAnimLayer Layer);
	/** Measured ground speed of a set's clip at rate 1, cm/s (0 if unknown); for logs and tests. */
	float LocoSpeed(FName Set, int32 Gait, float Angle) const;
	/** Where the strike of an attack clip lands (0..1 of its length), from how far forward its head reaches. */
	float StrikeFraction(UAnimSequenceBase* Clip) const;

	FWRAnimInput Input;
	/** Calls WRSound::Footstep on the owner at each foot plant (players: always; creatures: within earshot). */
	bool bFootsteps = true;

	/** Keeps every clip in use loaded. */
	UPROPERTY(Transient) TArray<TObjectPtr<UAnimSequenceBase>> Clips;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:  // (UWRHeroAnimInstance builds on these)
	/** End of NativeUpdateAnimation, the frame filled: a subclass adds its own data. */
	virtual void PostStep(float DeltaSeconds, FWRAnimFrame& Frame) {}
	struct FLocoClip
	{
		UAnimSequenceBase* Clip = nullptr;
		float Length = 1.f;
		float Speed = 0.f;      // cm/s at rate 1 (0: unknown, plays at rate 1)
		float Angle = 0.f;
		int32 Gait = 0;
		float Offset = 0.f;     // phase offset lining its first plant up with phase 0
		TArray<float> Plants;
		bool bBackward = false; // its feet cycle against its travel (a moonwalking gait): played backward
		float Weight = 0.f;     // smoothed
	};
	struct FLocoSet
	{
		FName Name;
		UAnimSequenceBase* Idle = nullptr;
		float IdleWeight = 1.f;
		TArray<FLocoClip> Clips;
		float GaitSpeed[2] = { 0.f, 0.f };
		bool bHasGait[2] = { false, false };
		float Weight = 0.f;
		UAnimSequenceBase* Turn[2] = { nullptr, nullptr };  // left, right
	};
	struct FTrack
	{
		UAnimSequenceBase* Clip = nullptr;
		float Time = 0.f, Rate = 1.f, Length = 1.f, Delay = 0.f;
		float RateB = -1.f, SwitchAt = -1.f;   // a warped one-shot: Rate until clip time SwitchAt, then RateB...
		float RateC = -1.f, SwitchAt2 = -1.f;  // ...until SwitchAt2, then RateC
		float Weight = 0.f, Target = 1.f;
		bool bLoop = false, bHold = false;
	};
	struct FChannel
	{
		TArray<FTrack> Tracks;
		void Play(UAnimSequenceBase* Clip, float Rate, bool bLoop, bool bHold, float Start, float Delay, bool bInstant);
		void Loop(UAnimSequenceBase* Clip, float Start, bool bHold, float BlendIn);
		void FadeAll();
		void Step(float DeltaSeconds, float BlendIn, float BlendOut);
		float Emit(TArray<FWRAnimSample>& Out) const;  // returns the layer's alpha
		bool IsPlaying() const;
	};
	struct FTurnCurve
	{
		TArray<float> Yaw;  // degrees turned, sampled evenly over the clip (unwrapped)
		float Total = 0.f;
		float At(float Fraction) const;
	};

	void StepLoco(float DeltaSeconds);
	void StepTurn(float DeltaSeconds, FLocoSet* Set);
	void EmitLoco(TArray<FWRAnimSample>& Out) const;
	void Footsteps(float OldPhase, float NewPhase) const;
	const FTurnCurve& TurnCurve(UAnimSequenceBase* Clip);
	float MeshScale() const;
	void MeasureSlide(float DeltaSeconds);  // wr.AnimFootSlide (testing)
	TArray<FName> SlideFeet;
	TArray<FVector> SlidePrev;
	TArray<float> SlideSamples;
	float SlideSpeed = 0.f, SlideTime = 0.f, SlideRate = 0.f;
	float LastRate = 1.f;   // the locomotion clips' play rate last step (wr.AnimFootSlide reports it)
	bool SlideHave = false;
	FLocoSet* FindSet(FName Name);

	TArray<FLocoSet> Sets;
	FChannel UpperLoop, UpperShot, FullLoop, FullShot;
	float Phase = 0.f;
	float IdleTime = 0.f;
	float LegsMoving = 0.f;
	float MovingWeight = 0.f;  // locomotion's non-idle share (footsteps only while really walking)
	FName UpperRoot;
	TArray<FName> SpineBones;
	TArray<FName> LegBones;
	TArray<FWRCreatureLeg> CreatureLegs;
	TArray<FName> CreatureSpine;
	FVector MeshForward = FVector::ForwardVector;
	TArray<TPair<FName, float>> PoseLift;
	TArray<FName> BodyNeck, BodySpine;
	TArray<FWRBoneShape> Shape;

	// Turn in place
	float YawOffset = 0.f;      // degrees the legs are behind the actor's facing
	float LastActorYaw = 0.f;
	bool bHaveYaw = false;
	UAnimSequenceBase* TurnClip = nullptr;
	float TurnTime = 0.f, TurnLength = 1.f, TurnScale = 1.f, TurnWeight = 0.f;
	bool bTurning = false;
	TMap<UAnimSequenceBase*, FTurnCurve> TurnCurves;
};
