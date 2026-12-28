// The bow in the hand (see WRHeldBow.h). A real bow is a spring held bent by a string that can't stretch: everything that
// moves here comes from that. A limb is a line that curves by "Bend" from the riser to near its tip; the string runs tip
// to nock to tip, each half as long as it is at rest; pull the nock back and each limb's Bend is whatever brings its tip
// within that length of it. Sizes in cm from bows of the kind (a flat hunting bow of 1.2 m, a longbow of 1.5 m: a full
// 1.8 m one would dig into the ground at the side of a survivor walking).
#include "WRHeldBow.h"
#include "WRToolMesh.h"
#include "WRTuning.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "ProceduralMeshComponent.h"

namespace WRHeldBowDetail
{
	enum class EStuff : uint8 { Wood, Yew, Glass, Bone, Heartwood, Spine };
	struct FKind
	{
		float Limb = 60.f;       // grip to tip, along the limb
		float Brace = 15.f;      // the string's distance behind the grip at rest
		float Flat = 2.1f;       // half width past the riser
		float Thick = 1.25f;     // half thickness at the riser
		float Tip = 0.42f;       // the tip's share of the width
		float Recurve = 0.f;     // radians the tips turn forward
		FLinearColor Belly, Back, Wrap, Horn, Cord;
		float Rough = 0.62f;
		EStuff Stuff = EStuff::Wood;
	};

	const FKind& KindOf(FName Id)
	{
		static const TMap<FName, FKind> Kinds = []()
		{
			TMap<FName, FKind> M;
			// A plain ash flatbow, a rawhide grip, a string of twisted fibre.
			M.Add(TEXT("hunting_bow"), { 60.f, 15.f, 2.1f, 1.25f, 0.42f, 0.28f, FLinearColor(0.19f, 0.105f, 0.05f), FLinearColor(0.29f, 0.18f, 0.09f), FLinearColor(0.085f, 0.045f, 0.025f), FLinearColor(0.3f, 0.24f, 0.16f), FLinearColor(0.36f, 0.3f, 0.2f), 0.6f, EStuff::Wood });
			// Yew: a deep D section, orange heartwood inside, pale sapwood outside, horn nocks, a horsehair string.
			M.Add(TEXT("yew_longbow"), { 74.f, 15.f, 1.55f, 1.6f, 0.4f, 0.f, FLinearColor(0.33f, 0.125f, 0.04f), FLinearColor(0.5f, 0.36f, 0.18f), FLinearColor(0.03f, 0.03f, 0.035f), FLinearColor(0.055f, 0.05f, 0.045f), FLinearColor(0.09f, 0.08f, 0.07f), 0.42f, EStuff::Yew });
			// Spindleglass legs: jointed, smooth as bottle glass, a grey membrane at the grip.
			M.Add(TEXT("glassleg_bow"), { 62.f, 16.f, 1.35f, 1.15f, 0.34f, 0.45f, FLinearColor(0.1f, 0.3f, 0.34f), FLinearColor(0.24f, 0.52f, 0.55f), FLinearColor(0.12f, 0.11f, 0.13f), FLinearColor(0.42f, 0.66f, 0.68f), FLinearColor(0.42f, 0.42f, 0.46f), 0.12f, EStuff::Glass });
			// Nullwing bone on greywood, flight feathers left on, strung with a Voidstrider's violet filament.
			M.Add(TEXT("nullwing_bow"), { 65.f, 16.f, 1.7f, 1.3f, 0.36f, 0.4f, FLinearColor(0.1f, 0.095f, 0.105f), FLinearColor(0.36f, 0.33f, 0.31f), FLinearColor(0.035f, 0.025f, 0.05f), FLinearColor(0.42f, 0.39f, 0.36f), FLinearColor(0.24f, 0.1f, 0.42f), 0.5f, EStuff::Bone });
			// Heartwood: red as a cut cedar, bark left along the back, bound in green withy.
			M.Add(TEXT("heartwood_longbow"), { 72.f, 15.f, 1.75f, 1.55f, 0.42f, 0.12f, FLinearColor(0.27f, 0.07f, 0.03f), FLinearColor(0.1f, 0.06f, 0.035f), FLinearColor(0.05f, 0.1f, 0.03f), FLinearColor(0.34f, 0.17f, 0.05f), FLinearColor(0.3f, 0.27f, 0.17f), 0.55f, EStuff::Heartwood });
			// Aeolith's spine: a run of vertebrae each with its thorn, white mane hair for a string.
			M.Add(TEXT("galespine"), { 68.f, 16.f, 1.7f, 1.45f, 0.36f, 0.5f, FLinearColor(0.42f, 0.41f, 0.37f), FLinearColor(0.58f, 0.57f, 0.52f), FLinearColor(0.04f, 0.17f, 0.19f), FLinearColor(0.12f, 0.36f, 0.38f), FLinearColor(0.68f, 0.7f, 0.72f), 0.48f, EStuff::Spine });
			return M;
		}();
		static const FKind Plain = Kinds[TEXT("hunting_bow")];
		const FKind* K = Kinds.Find(Id);
		return K ? *K : Plain;
	}

	constexpr int32 Steps = 16;          // stations along a limb
	constexpr int32 Around = 10;         // round its section
	constexpr float NockUp = 4.6f;       // the arrow crosses the bow just over the fist
	constexpr float ArrowSide = -1.9f;   // on its left (a right-handed archer's)

	float Smooth(float A, float B, float X) { return FMath::SmoothStep(A, B, X); }

	/** The upper limb's line for a bend (radians): Steps + 1 points and the angle each leans back. */
	void Line(const FKind& K, float Bend, FVector2D (&P)[Steps + 1], float (&Lean)[Steps + 1])
	{
		const auto At = [&K, Bend](float S) { return Bend * FMath::Clamp((S - 0.1f) / 0.78f, 0.f, 1.f) - K.Recurve * Smooth(0.68f, 1.f, S); };
		P[0] = FVector2D::ZeroVector;
		Lean[0] = At(0.f);
		const float Ds = K.Limb / Steps;
		for (int32 i = 1; i <= Steps; ++i)
		{
			const float Mid = At((i - 0.5f) / Steps);
			P[i] = P[i - 1] + FVector2D(FMath::Cos(Mid), -FMath::Sin(Mid)) * Ds;
			Lean[i] = At(float(i) / Steps);
		}
	}
	FVector2D TipAt(const FKind& K, float Bend)
	{
		FVector2D P[Steps + 1];
		float L[Steps + 1];
		Line(K, Bend, P, L);
		return P[Steps];
	}
	/** How bent it is strung and at rest: the tips level with the string. */
	float RestBend(const FKind& K)
	{
		float Lo = 0.f, Hi = 1.6f;
		for (int32 i = 0; i < 24; ++i)
		{
			const float Mid = (Lo + Hi) * 0.5f;
			(TipAt(K, Mid).Y > -K.Brace ? Lo : Hi) = Mid;
		}
		return (Lo + Hi) * 0.5f;
	}
	/** The bend that lets half a string of Length reach from the tip to Nock (the upper limb's side: X up). */
	float BendFor(const FKind& K, float Rest, float Length, const FVector2D& Nock)
	{
		if (FVector2D::Distance(TipAt(K, Rest), Nock) <= Length) return Rest;
		float Lo = Rest, Hi = 2.6f;
		for (int32 i = 0; i < 20; ++i)
		{
			const float Mid = (Lo + Hi) * 0.5f;
			(FVector2D::Distance(TipAt(K, Mid), Nock) > Length ? Lo : Hi) = Mid;
		}
		return (Lo + Hi) * 0.5f;
	}

	/** One limb's skin: an oval section swept up its line (Sign -1: the lower one, upside down). */
	void Limb(FWRToolMesh& M, const FKind& K, float Bend, float Sign, FVector& OutTip, FVector& OutAlong)
	{
		FVector2D P[Steps + 1];
		float Lean[Steps + 1];
		Line(K, Bend, P, Lean);
		const int32 Base = M.Verts.Num();
		for (int32 i = 0; i <= Steps; ++i)
		{
			const float S = float(i) / Steps;
			float W = FMath::Lerp(1.35f, K.Flat, Smooth(0.06f, 0.2f, S)) * FMath::Lerp(1.f, K.Tip, Smooth(0.2f, 1.f, S));
			float T = K.Thick * FMath::Lerp(1.f, 0.5f, S);
			if (K.Stuff == EStuff::Glass || K.Stuff == EStuff::Spine || K.Stuff == EStuff::Bone)
			{
				// Joints: legs' knees, vertebrae, a wing's knuckles.
				const float Every = K.Stuff == EStuff::Spine ? 8.f : K.Stuff == EStuff::Glass ? 4.f : 3.f;
				const float Knuckle = FMath::Pow(0.5f + 0.5f * FMath::Cos(2.f * PI * S * Every), K.Stuff == EStuff::Spine ? 1.f : 5.f) * Smooth(0.08f, 0.16f, S) * (1.f - 0.6f * S);
				W *= 1.f + 0.42f * Knuckle;
				T *= 1.f + 0.5f * Knuckle;
			}
			const FVector Along(Sign * FMath::Cos(Lean[i]), -FMath::Sin(Lean[i]), 0.f);
			const FVector Back(Sign * FMath::Sin(Lean[i]), FMath::Cos(Lean[i]), 0.f);
			const FVector C(Sign * P[i].X, P[i].Y, 0.f);
			for (int32 s = 0; s < Around; ++s)
			{
				const float A = 2.f * PI * s / Around, Ca = FMath::Cos(A), Sa = FMath::Sin(A);
				// A flat back and a rounder belly (yew and heartwood deeper still).
				const float Deep = Sa > 0.f ? 0.8f : (K.Stuff == EStuff::Yew || K.Stuff == EStuff::Heartwood ? 1.35f : 1.f);
				M.Verts.Add(C + FVector(0.f, 0.f, Ca * W) + Back * (Sa * T * Deep));
				M.Normals.Add((FVector(0.f, 0.f, Ca / FMath::Max(0.1f, W)) + Back * (Sa / FMath::Max(0.1f, T * Deep))).GetSafeNormal());
				M.UVs.Add(FVector2D(S * K.Limb / 5.f, float(s) / Around));
				FLinearColor Col = FMath::Lerp(K.Belly, K.Back, Smooth(-0.25f, 0.25f, Sa));
				// (worn darker by the hand near the grip, paler where it bends)
				Col *= FMath::Lerp(0.72f, 1.f, Smooth(0.05f, 0.3f, S)) * (0.94f + 0.12f * FMath::Frac(FMath::Sin((i * 12.9f + s * 78.2f)) * 437.5f));
				M.Colors.Add(FWRToolMesh::Pack(Col, K.Rough));
			}
			OutTip = C;
			OutAlong = Along;
		}
		for (int32 i = 0; i < Steps; ++i) for (int32 s = 0; s < Around; ++s)
		{
			const int32 A = Base + i * Around + s, B = Base + i * Around + (s + 1) % Around, C = A + Around, D = B + Around;
			if (Sign > 0.f) M.Tris.Append({ A, B, C, B, D, C });
			else M.Tris.Append({ A, C, B, B, C, D });
		}
		// The horn at the tip that the string's loop sits in, and the loop.
		M.Tube({ OutTip - OutAlong * 2.6f, OutTip - OutAlong * 0.6f, OutTip + OutAlong * 1.5f }, 0.62f, 7, K.Horn, 0.35f);
		M.Tube({ OutTip - OutAlong * 1.5f, OutTip - OutAlong * 0.5f }, 0.8f, 7, K.Cord, 0.85f);
		const auto Point = [&](float S, FVector& C, FVector& Along, FVector& Back)
		{
			const int32 i = FMath::Clamp(FMath::RoundToInt(S * Steps), 0, Steps);
			C = FVector(Sign * P[i].X, P[i].Y, 0.f);
			Along = FVector(Sign * FMath::Cos(Lean[i]), -FMath::Sin(Lean[i]), 0.f);
			Back = FVector(Sign * FMath::Sin(Lean[i]), FMath::Cos(Lean[i]), 0.f);
		};
		const auto Both = [&M](const FVector& A, const FVector& B, const FVector& C, const FColor& Col)
		{
			M.Tri(A, B, C, Col, FVector2D(0, 0), FVector2D(1, 0), FVector2D(0.5f, 1.f));
			M.Tri(A, C, B, Col, FVector2D(0, 0), FVector2D(0.5f, 1.f), FVector2D(1, 0));
		};
		if (K.Stuff == EStuff::Spine)
		{
			// Each vertebra's thorn, leaning toward the tip.
			for (int32 v = 1; v < 7; ++v)
			{
				FVector C, Al, Bk;
				Point(v / 8.f, C, Al, Bk);
				const float H = 2.7f * (1.f - 0.07f * v);
				const FVector Top = C + Bk * (K.Thick + H) + Al * 1.6f, F = C + Bk * K.Thick * 0.5f;
				const FVector Q[4] = { F + Al * 1.1f, F + FVector(0, 0, 0.75f), F - Al * 1.1f, F - FVector(0, 0, 0.75f) };
				for (int32 q = 0; q < 4; ++q) Both(Q[q], Q[(q + 1) % 4], Top, FWRToolMesh::Pack(K.Back * 0.92f, 0.5f));
			}
		}
		if (K.Stuff == EStuff::Bone)
		{
			// Flight feathers left along the wing bone, swept back from the archer's side of it.
			for (int32 v = 0; v < 5; ++v)
			{
				FVector C, Al, Bk;
				Point(0.34f + 0.11f * v, C, Al, Bk);
				const float Len = 10.5f - 1.1f * v;
				const FVector Root = C + Bk * 0.6f, Out = (Bk * 0.55f - Al * 0.85f).GetSafeNormal(), Wide = Al * 1.2f;
				const FColor Col = FWRToolMesh::Pack(FLinearColor(0.028f, 0.022f, 0.045f), 0.7f);
				Both(Root - Wide * 0.4f, Root + Wide * 0.6f, Root + Out * Len * 0.55f + Wide, Col);
				Both(Root - Wide * 0.4f, Root + Out * Len * 0.55f + Wide, Root + Out * Len, Col);
			}
		}
		if (K.Stuff == EStuff::Wood || K.Stuff == EStuff::Heartwood)
		{
			// Bindings where the limb leaves the riser and halfway up: sinew, or a green withy.
			for (const float S : { 0.19f, K.Stuff == EStuff::Heartwood ? 0.5f : 0.69f })
			{
				FVector C, Al, Bk;
				Point(S, C, Al, Bk);
				TArray<TArray<FVector>> Rings;
				const float W = FMath::Lerp(1.35f, K.Flat, Smooth(0.06f, 0.2f, S)) * FMath::Lerp(1.f, K.Tip, Smooth(0.2f, 1.f, S)) + 0.14f, T = K.Thick * FMath::Lerp(1.f, 0.5f, S) * (K.Stuff == EStuff::Heartwood ? 1.3f : 1.f) + 0.12f;
				for (const float X : { -1.3f, 1.3f })
				{
					TArray<FVector>& R = Rings.AddDefaulted_GetRef();
					for (int32 s = 0; s < 10; ++s) { const float A = 2.f * PI * s / 10.f * Sign; R.Add(C + Al * X + FVector(0, 0, FMath::Cos(A) * W) + Bk * FMath::Sin(A) * T); }
				}
				M.Loft(Rings, K.Stuff == EStuff::Heartwood ? K.Wrap * 1.3f : K.Cord * 0.6f, 0.85f);
			}
		}
	}

	FVector Axis(const FString& Of, const FVector& Else)
	{
		if (Of.Len() != 2) return Else;
		const float S = Of[0] == TEXT('-') ? -1.f : 1.f;
		const TCHAR C = FChar::ToUpper(Of[1]);
		return C == TEXT('X') ? FVector(S, 0, 0) : C == TEXT('Y') ? FVector(0, S, 0) : FVector(0, 0, S);
	}
}

UWRHeldBow::UWRHeldBow()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FVector UWRHeldBow::RestNock(FName BowId)
{
	using namespace WRHeldBowDetail;
	return FVector(NockUp, -KindOf(BowId).Brace, 0.f);
}

void UWRHeldBow::Fit(FName BowId)
{
	if (bBuilt && Kind == BowId) return;
	Kind = BowId;
	if (!Look)
	{
		Look = NewObject<UProceduralMeshComponent>(GetOwner());
		Look->SetupAttachment(this);
		Look->SetGenerateOverlapEvents(false);
		Look->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Look->RegisterComponent();
		Arrow = NewObject<UStaticMeshComponent>(GetOwner());
		Arrow->SetupAttachment(this);
		Arrow->SetGenerateOverlapEvents(false);
		Arrow->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Arrow->RegisterComponent();
		Arrow->SetVisibility(false);
	}
	bBuilt = false;
	BuiltVerts = 0;
	Build(RestNock(Kind));
}

void UWRHeldBow::Build(const FVector& NockAt)
{
	using namespace WRHeldBowDetail;
	if (bBuilt && NockAt.Equals(Nocked, 0.02)) return;
	Nocked = NockAt;
	const FKind& K = KindOf(Kind);
	const float Rest = RestBend(K);
	const float Half = float(TipAt(K, Rest).X);
	FWRToolMesh M;
	FVector TipU, TipL, AlongU, AlongL;
	Limb(M, K, BendFor(K, Rest, Half - NockUp, FVector2D(NockAt.X, NockAt.Y)), 1.f, TipU, AlongU);
	Limb(M, K, BendFor(K, Rest, Half + NockUp, FVector2D(-NockAt.X, NockAt.Y)), -1.f, TipL, AlongL);
	// The grip: hide wound round the riser, thickest at the middle of the fist, its ends sunk into the wood.
	{
		TArray<FVector> Shape;
		for (int32 i = 0; i <= 8; ++i)
		{
			const float T = i / 8.f, Full = FMath::Sin(PI * T);
			Shape.Add(FVector(T, 1.15f * K.Thick + 0.42f * FMath::Sqrt(Full) - 0.12f, 1.35f + 0.4f * FMath::Sqrt(Full) - 0.12f));
		}
		M.Lathe(FVector(-6.4f, 0.f, 0.f), FVector::XAxisVector, 12.8f, Shape, 12, K.Wrap, 0.88f);
		for (const float X : { -5.9f, 5.9f }) M.Tube({ FVector(X - 0.35f, 0, 0), FVector(X + 0.35f, 0, 0) }, 1.62f, 10, K.Cord * 0.55f, 0.85f);
	}
	// The string, its middle served with thread where the arrow and the fingers go.
	const FVector Up = (TipU - NockAt).GetSafeNormal(), Dn = (TipL - NockAt).GetSafeNormal();
	M.Tube({ TipU, NockAt, TipL }, 0.15f, 5, K.Cord, 0.8f);
	M.Tube({ NockAt + Up * 5.f, NockAt, NockAt + Dn * 6.f }, 0.23f, 5, K.Wrap * 1.4f, 0.8f);
	if (bBuilt && M.Verts.Num() == BuiltVerts)
	{
		Look->UpdateMeshSection(0, M.Verts, M.Normals, M.UVs, M.Colors, TArray<FProcMeshTangent>());
	}
	else
	{
		M.ApplyTo(Look);
		// (its box is a frame behind while it draws; it's small and always by its archer)
		BuiltVerts = M.Verts.Num();
	}
	bBuilt = true;
	// The arrow: its nock on the string, over the fist, on the left of the bow.
	if (Arrow && !ArrowModel.IsEmpty())
	{
		const FVector Over(NockUp, 0.f, ArrowSide);
		const FVector Dir = (Over - NockAt).GetSafeNormal();
		const FQuat Turn = FQuat::FindBetweenNormals(ArrowAlong, Dir);
		Arrow->SetRelativeLocationAndRotation(NockAt - Dir * (ArrowTail + 0.6f), Turn);
	}
}

void UWRHeldBow::Draw(float Pull, const FVector& Fingers, float SinceShot)
{
	using namespace WRHeldBowDetail;
	if (!Look || Kind.IsNone()) return;
	const FVector Rest = RestNock(Kind);
	FVector At = Rest;
	if (Pull > 0.001f)
	{
		// The fingers have the string from the first of the pull. A hand the arm couldn't bring all the way across to the
		// bow doesn't drag it forward.
		FVector F = Fingers;
		F.Y = FMath::Clamp(F.Y, -78.0, Rest.Y);
		F.X = FMath::Clamp(F.X, Rest.X - 14.0, Rest.X + 14.0);
		F.Z = FMath::Clamp(F.Z, -10.0, 10.0);
		At = FMath::Lerp(Rest, F, double(Smooth(0.f, 0.18f, Pull)));
	}
	else if (SinceShot >= 0.f && SinceShot < 0.35f)
	{
		At.Y += 3.2f * FMath::Exp(-SinceShot * 13.f) * FMath::Sin(SinceShot * 95.f);   // it hums as it stops
	}
	Build(At);
}

void UWRHeldBow::Nock(const FString& Model, const FString& Along)
{
	using namespace WRHeldBowDetail;
	if (!Arrow) return;
	if (Model != ArrowModel)
	{
		ArrowModel = Model;
		UStaticMesh* Mesh = Model.IsEmpty() ? nullptr : LoadObject<UStaticMesh>(nullptr, *Model);
		if (!Mesh) ArrowModel.Reset();
		else
		{
			Arrow->SetStaticMesh(Mesh);
			ArrowAlong = Axis(Along, FVector::XAxisVector);
			const FBox Box = Mesh->GetBoundingBox();
			ArrowTail = float(FMath::Min(FVector::DotProduct(Box.Min, ArrowAlong), FVector::DotProduct(Box.Max, ArrowAlong)));
			const FVector Was = Nocked;
			Nocked = FVector(1e6);   // (placed at once)
			Build(Was);
		}
	}
	const bool bShow = !ArrowModel.IsEmpty() && Look && Look->IsVisible();
	if (Arrow->IsVisible() != bShow) Arrow->SetVisibility(bShow);
}

void UWRHeldBow::SetShown(bool bShow)
{
	if (Look && Look->IsVisible() != bShow) Look->SetVisibility(bShow);
	if (Arrow && !bShow && Arrow->IsVisible()) Arrow->SetVisibility(false);
}
