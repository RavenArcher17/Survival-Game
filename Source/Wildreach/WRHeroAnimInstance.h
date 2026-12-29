#pragma once

#include "CoreMinimal.h"
#include "WRAnimInstance.h"
#include "Animation/TrajectoryTypes.h"
#include "PoseSearch/PoseSearchHistory.h"
#include "WRHeroAnimInstance.generated.h"

class UPoseSearchDatabase;

/**
 * The player hero's animation (the MetaHuman male / female, Docs: cooks/hero.md 2.7 and 3.2, cooks/build-hero-anim.md).
 *
 * Built on UWRAnimInstance, which keeps everything above the legs exactly as before: the upper-body loops (block, bow
 * and rifle aim), the one-shots on the upper body or the whole body (swings, casts, hits, rolls, deaths, gathering),
 * turn in place and the feet planted on slopes. What changes is the bottom layer: locomotion is **motion matching**
 * over the GASP 5.8 clip library retargeted onto the hero (Content/Wildreach/Characters/Hero/Anims):
 *
 *   game thread  AWRCharacter fills HeroInput every tick. The trajectory is built here: the body's last 0.4 s as it
 *                really moved, and the next 1.0 s simulated the way the character movement will move it (the same
 *                acceleration, braking and turn rate, toward where the stick / the replicated acceleration points).
 *                The chooser (player_art.json hero.locomotion: state x gait x stance -> databases) picks what to
 *                search.
 *   worker       the proxy searches (every frame for your own hero, every anim.mm.remoteSearchInterval for others),
 *                jumps only when a better pose is found (the databases' own continuing-pose biases), and plays the
 *                result on a small blend stack at a rate that matches the real ground speed (stride matching).
 *                The clip's travel direction is warped onto the real one (orientation warping, the spine turning back
 *                so the chest keeps its facing), and the shown pose is fed back into the pose history the next search
 *                matches against.
 *   last         every bone but the root and pelvis takes the playing body's own bone lengths (one clip set fits the
 *                male, the female and every build), the pelvis scaled by the hips' height; the female idle stance
 *                (hero.md 2.3), the aim pitch over the spine, and foot plants for footsteps.
 *
 * Combat windows ride the clips as UWRANS_Window notify states (Data/anim_windows.json); one-shots forward them
 * through the proxy so they fire on every machine that draws the body.
 */

UENUM()
enum class EWRHeroGait : uint8 { Walk, Run, Sprint };

UENUM()
enum class EWRHeroMove : uint8 { Idle, Moving, Air, Land, Swim };

UENUM()
enum class EWRHeroStance : uint8 { Melee, Ranged, BowAim, RifleAim, Block };

/** One chooser row (player_art.json hero.locomotion): the first row that matches the hero's state wins. */
struct FWRHeroLocoRow
{
	EWRHeroMove State = EWRHeroMove::Idle;
	int32 Gait = -1;     // -1: any
	int32 Stance = -1;   // -1: any
	TArray<TObjectPtr<const UPoseSearchDatabase>> Databases;
};

/** Per-tick input from the owner (game thread). */
struct FWRHeroAnimInput
{
	FVector Velocity = FVector::ZeroVector;      // world, cm/s
	FVector Acceleration = FVector::ZeroVector;  // world, cm/s/s: where the stick (or the replicated acceleration) points
	float MaxSpeed = 450.f;                      // the speed the movement accelerates toward
	float MaxAcceleration = 5000.f;
	float BrakingDeceleration = 4000.f;
	float TurnRate = 540.f;                      // degrees/s the body turns toward its travel
	bool bOrientToMovement = true;               // false: the body keeps DesiredYaw (block, aim, first person, lock-on)
	float DesiredYaw = 0.f;                      // actor yaw it turns to when not oriented to movement
	EWRHeroGait Gait = EWRHeroGait::Run;
	EWRHeroMove Move = EWRHeroMove::Idle;
	EWRHeroStance Stance = EWRHeroStance::Melee;
	bool bLockedOn = false;
	bool bLocal = false;                         // your own hero: searches every frame
	float AimPitch = 0.f;                        // degrees, + up; spread over the spine while AimPitchAlpha > 0
	float AimPitchAlpha = 0.f;
	float Seat = 0.f;                            // 0..1 seated on a mount (cooks/cookpass-taming.md 3.6)
	float SeatSpread = 22.f;                     // degrees each thigh opens round the mount's back
	float SeatLean = 0.f;                        // 0 at a walk .. 1 at a gallop (the torso leans forward)
	float Climb = 0.f;                           // 0..1 on a ladder (cookpass-building 3.5): hand over hand
	float ClimbPhase = 0.f;                      // radians: one cycle per two rungs climbed (from the body's height)
	float Crew = 0.f;                            // 0..1 working a siege engine's post
	int32 CrewKind = 0;                          // 0 push (a ram's handle), 1 crank (winch, windlass), 2 aim (the gunner)
	float CrewPhase = 0.f;                       // radians: the crank's angle
	// Eating or drinking (cooks/cookpass-survival.md 3.1): the off hand to the mouth (0..1), a bite pushing in (0..1),
	// a drink's pull with the head tipped back.
	float Consume = 0.f;
	float ConsumeBite = 0.f;
	bool bConsumeDrink = false;
	// Lying asleep on a bed (3.7): 0..1, and the breath (0..1 over a breath).
	float Sleep = 0.f;
	float Breath = 0.f;
	// The lit torch carried at the chest in the off hand (3.7): 0..1.
	float TorchCarry = 0.f;
	// Hands-on crafting (cooks/cookpass-crafting.md 3.1, 3.3): 0..1, the kind (EWRWork as int) and the beat's cycle 0..1.
	float Work = 0.f;
	int32 WorkKind = 0;
	float WorkPhase = 0.f;
	// The hand reached out to pick something (a bush) or down to the ground or the water: 0..1, how far down (0 a bush, 1
	// the ground), and the hand's pull back at each pluck (0..1).
	float Reach = 0.f;
	float ReachDeep = 0.f;
	float ReachPluck = 0.f;
	// Something held ready in the right hand (food, a drink, a potion: the hotbar): 0..1.
	float Carry = 0.f;
	// A weapon or tool in the right hand and nothing being done with it: 0..1. The wrist lets its point down.
	float WeaponRest = 0.f;
	// A bow up (WRHeldBow.h): the right hand's hold on its string 0..1, how far back that is 0..1, and where the bow and the
	// string at rest are: BowFrame in BowBone's space, BowRest in the bow's.
	float BowHold = 0.f, BowPull = 0.f;
	FTransform BowFrame = FTransform::Identity;
	FVector BowRest = FVector::ZeroVector;
	FName BowBone;
	// Your own eyes (first person, AWRCharacter::FillViewHands): each hand held up in front of them 0..1, where (cm forward,
	// right and up of the eye, turning with the look) and, for what the right hand grips, which way it stands out of the
	// fist (ViewBlade, the same frame; ViewGrip is the fist's frame in the hand bone's space).
	float ViewRight = 0.f, ViewLeft = 0.f;
	FVector ViewAtRight = FVector::ZeroVector, ViewAtLeft = FVector::ZeroVector, ViewBlade = FVector::UpVector;
	bool bViewGrip = false;
	FQuat ViewGrip = FQuat::Identity;
	float GripRight = 0.f, GripLeft = 0.f;       // 0..1 the fingers closed round what the hand holds
	// A crossbow or a blowgun, both hands on it, on everyone's screen: which way each hand's knuckles lie (zero: they run on
	// from the forearm), what the left hand grips (zero: the torch), and each hand's grip in its bone's space (GripIn):
	// ViewAt is then where the grip goes, not the wrist.
	FVector ViewAlongRight = FVector::ZeroVector, ViewAlongLeft = FVector::ZeroVector, ViewBladeLeft = FVector::ZeroVector;
	FVector GripInRight = FVector::ZeroVector, GripInLeft = FVector::ZeroVector;
	// The shield on the left forearm: which way its face looks (the view's frame; zero: none), and that face in the
	// forearm bone's own space.
	FVector ViewShield = FVector::ZeroVector, ShieldFace = FVector::ZeroVector;
};

/** A build (lean, athletic, strong): how thick each part of the body is over the model's, across its bones. Whatever is worn
 *  follows the same bones, so clothes and armour fit every build. Tuning anim.build.<m|f>.<lean|athletic|strong>. */
struct FWRHeroBuild
{
	enum EPart { Hips, Waist, Chest, Shoulders, Neck, Arms, Forearms, Thighs, Calves, NumParts };
	float Width[NumParts] = { 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f };
	bool bPlain = true;              // the model's own body: nothing to do
};

/** What the proxy needs for the motion matching, handed over each frame. */
struct FWRHeroFrame
{
	FWRHeroBuild Build;
	FTransformTrajectory Trajectory;
	TArray<TObjectPtr<const UPoseSearchDatabase>> Databases;
	bool bActive = false;            // locomotion matches (not swimming, not dead)
	bool bInterrupt = false;         // the state changed (took off, landed): search now and take what's best
	float SearchInterval = 0.f;      // seconds between searches (0: every frame)
	float BlendTime = 0.2f;
	float Speed = 0.f;               // real ground speed, cm/s
	FVector MeshVelocity = FVector::ZeroVector;  // real velocity in the body mesh's space
	float MinRate = 0.8f, MaxRate = 1.25f;
	float WarpMaxDegrees = 45.f;
	float FemaleStance = 0.f;        // 0..1 (idle only)
	float PelvisScale = 1.f;         // the playing body's hip height over the clips' (1 when the body has the engine do it)
	bool bRetargetBones = false;     // bone lengths from the playing body (off when it's the body the clips were made on)
	float AimPitch = 0.f, AimPitchAlpha = 0.f;
	float FootContactHeight = 12.f;  // cm above the ground a foot counts as planted
	// The seated rider (cooks/cookpass-taming.md 3.6): its weight, the thigh spread, and the pose's degrees (tuning
	// tame.seat, read on the game thread).
	float Seat = 0.f, SeatSpread = 22.f, SeatLeanDeg = 4.f, SeatArms = 0.f;
	float HipFlex = 72.f, KneeBend = 76.f, FootLevel = -4.f, ArmForward = 28.f, ArmIn = 10.f, ElbowBend = 64.f;
	float Climb = 0.f, ClimbPhase = 0.f, Crew = 0.f, CrewPhase = 0.f;
	int32 CrewKind = 0;
	// The hand to the mouth (cooks/cookpass-survival.md 3.1; tuning food.pose), lying asleep and the torch carry (3.7).
	float Consume = 0.f, ConsumeBite = 0.f, ConsumeArms = 1.f, WeaponRest = 0.f;
	bool bConsumeDrink = false;
	float EatArmForward = 58.f, EatArmIn = 26.f, EatElbowBend = 128.f, EatBiteDip = 6.f, EatDrinkTilt = 22.f, EatDrinkLift = 10.f;
	float Sleep = 0.f, Breath = 0.f;
	float TorchCarry = 0.f, TorchArmForward = 32.f, TorchElbowBend = 70.f, TorchArmOut = 8.f;
	float Work = 0.f, WorkPhase = 0.f;
	int32 WorkKind = 0;
	float Reach = 0.f, ReachDeep = 0.f, ReachPluck = 0.f, Carry = 0.f;
	float BowHold = 0.f, BowPull = 0.f;
	FTransform BowFrame = FTransform::Identity;
	FVector BowRest = FVector::ZeroVector;
	FName BowBone;
	float ViewRight = 0.f, ViewLeft = 0.f;
	FVector ViewAtRight = FVector::ZeroVector, ViewAtLeft = FVector::ZeroVector, ViewBlade = FVector::UpVector;
	bool bViewGrip = false;
	FQuat ViewGrip = FQuat::Identity;
	float GripRight = 0.f, GripLeft = 0.f;       // 0..1 the fingers closed round what the hand holds
	// A crossbow or a blowgun, both hands on it, on everyone's screen: which way each hand's knuckles lie (zero: they run on
	// from the forearm), what the left hand grips (zero: the torch), and each hand's grip in its bone's space (GripIn):
	// ViewAt is then where the grip goes, not the wrist.
	FVector ViewAlongRight = FVector::ZeroVector, ViewAlongLeft = FVector::ZeroVector, ViewBladeLeft = FVector::ZeroVector;
	FVector GripInRight = FVector::ZeroVector, GripInLeft = FVector::ZeroVector;
	// The shield on the left forearm: which way its face looks (the view's frame; zero: none), and that face in the
	// forearm bone's own space.
	FVector ViewShield = FVector::ZeroVector, ShieldFace = FVector::ZeroVector;
	struct FShotNotify { const UAnimSequenceBase* Clip = nullptr; float From = 0.f, Delta = 0.f, Weight = 1.f; };
	TArray<FShotNotify> ShotNotifies;
};

struct FWRHeroAnimProxy : public FWRAnimProxy
{
	FWRHeroAnimProxy() = default;
	explicit FWRHeroAnimProxy(UAnimInstance* Instance) : FWRAnimProxy(Instance) {}

	FWRHeroFrame Hero;
	/** Read on the game thread: a foot touched down (bit 0 left, bit 1 right) since it was last cleared. */
	uint8 FootPlants = 0;
	/** The clip motion matching plays (for the log). */
	const UAnimSequenceBase* PlayingClip = nullptr;

protected:
	virtual void Initialize(UAnimInstance* InAnimInstance) override;
	virtual void Update(float DeltaSeconds) override;
	virtual bool EvaluateLoco(FPoseContext& Output) override;
	virtual void PostLayers(FPoseContext& Output) override;

private:
	struct FEntry
	{
		const UAnimSequenceBase* Clip = nullptr;
		const UPoseSearchDatabase* Database = nullptr;
		float Time = 0.f;
		float Blend = 0.f;    // 0..1 how far it has blended in
		float Weight = 0.f;   // final share this frame
		bool bLoop = false;
	};
	void Search(float DeltaSeconds);
	void StepStack(float DeltaSeconds);
	float RootSpeed(const FEntry& Entry, FVector* OutDir = nullptr) const;
	void TwistSpine(FCompactPose& Pose, float Degrees, const FVector& Axis) const;
	/** The hips Down (and Back) cm with both feet left where they stand: each knee bends the way its own toes point, a
	 *  little outward, so the knees never meet. */
	void LowerHips(FCompactPose& Pose, float Down, float Back, const FVector& Forward, const FVector& Side) const;
	/** First person: the hands and what they hold up where the eye sees them (the owner's own machine only). */
	void HoldInView(FCompactPose& Pose, const FVector& Forward, const FVector& Side) const;
	/** The fingers of one hand closed round a haft. */
	void CloseHand(FCompactPose& Pose, bool bRight, float W) const;

	UE::PoseSearch::FPoseHistory History;
	bool bHistoryReady = false;
	bool bCacheBones = true;
	TArray<FBoneIndexType> HistoryBones;
	TArray<FEntry> Stack;
	float SinceSearch = 1000.f;
	bool bFootDown[2] = { true, true };
};

UCLASS(Transient, NotBlueprintable)
class WILDREACH_API UWRHeroAnimInstance : public UWRAnimInstance
{
	GENERATED_BODY()

public:
	/** The chooser rows (resolved databases) and the clips' source body (for the proportions). */
	void SetLocomotion(const TArray<FWRHeroLocoRow>& Rows, const TArray<FWRHeroLocoRow>& FallbackRows);
	/** The playing body is female: the idle stance. */
	void SetFemale(bool bInFemale) { bFemale = bInFemale; }
	/** The build picked in the menu: 0 lean, 1 athletic, 2 strong. */
	void SetBuild(int32 Index);
	/** Work out the proportion fix for the playing mesh from a clip's source body (its retarget pose). */
	void SetupProportions(const UAnimSequenceBase* AnyClip);

	FWRHeroAnimInput HeroInput;

	/** Footstep sound at each plant (WRSound::Footstep; your own always, others in earshot). */
	bool bHeroFootsteps = true;

	UPROPERTY(Transient) TArray<TObjectPtr<const UPoseSearchDatabase>> DatabaseRefs;  // keeps them loaded

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual void PostStep(float DeltaSeconds, FWRAnimFrame& Frame) override;

private:
	void BuildTrajectory(float DeltaSeconds, FTransformTrajectory& Out);
	const FWRHeroLocoRow* Choose() const;

	TArray<FWRHeroLocoRow> LocoRows;
	TArray<FWRHeroLocoRow> FallbackRows;
	struct FPast { float Age = 0.f; FVector Position = FVector::ZeroVector; FQuat Facing = FQuat::Identity; };
	TArray<FPast> Past;           // newest first
	float SincePast = 0.f;
	EWRHeroMove LastMove = EWRHeroMove::Idle;
	double LandUntil = 0.0;
	bool bFemale = false;
	FWRHeroBuild Build;
	float StanceWeight = 0.f;
	float PelvisScale = 1.f;
	bool bRetargetBones = false;
	TMap<const UAnimSequenceBase*, float> ShotTimes;  // where each one-shot was last frame (for its notifies)
};
