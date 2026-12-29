// The Sky's scenery builders: bridges and chain walks, wind-poles, waterfalls, the Flue's shaft, the Undercloud's bank,
// the Paper Titan, the Great Kite, the Ring's cloud cap and spore column, the Chain Cliffs' head (cooks/biome-sky.md
// 2.1-2.4, 2.7; cooks/build-biome-sky.md 2.2-2.5). See WRSkySceneryParts.h; the islands' decoration is WRSkyDecor.cpp.

#include "WRSkySceneryParts.h"
#include "WRSkyWorld.h"
#include "Wildreach.h"
#include "WRSkyTop.h"
#include "WRForestWorld.h"
#include "WRBuildLook.h"
#include "WRLand.h"
#include "WRFungalTypes.h"
#include "WRTreeKit.h"
#include "WRTuning.h"
#include "Components/BoxComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UObject/Package.h"

using namespace WRSkyLook;

namespace WRSkyParts
{
	USceneComponent* Pivot(AWRSkyScenery* A, const FVector& Local, const FRotator& Rot)
	{
		USceneComponent* P = NewObject<USceneComponent>(A);
		P->SetupAttachment(A->GetRootComponent());
		P->SetRelativeLocation(Local);
		P->SetRelativeRotation(Rot);
		P->RegisterComponent();
		return P;
	}
	void SpawnUnder(AWRSkyScenery* A, USceneComponent* Under, const TFunctionRef<void(WRLookKit::FKit&)>& Fill)
	{
		if (A->GetNetMode() == NM_DedicatedServer || !Under) return;
		TArray<FWRLookBlock> Blocks;
		const FTransform Xf = Under->GetComponentTransform();
		WRLookKit::FKit K(Xf, Blocks);
		Fill(K);
		FWRBuildLook::Spawn(A, Under, Blocks, FLinearColor(0.25f, 0.2f, 0.15f), false);
	}
	void AddStreamer(AWRSkyScenery* A, const FVector& Top, int32 Var)
	{
		USceneComponent* P = Pivot(A, Top);
		SpawnUnder(A, P, [Var](WRLookKit::FKit& K)
		{
			for (int32 s = 0; s < 5; ++s)
			{
				K.Add(SkCloth(s + Var, 0.9f), FVector(50.f, 2.f, 46.f - s * 5.f), FVector(30.f + s * 52.f, 0, -30.f), FRotator(0.f, 0.f, (s % 2) ? 4.f : -4.f));
			}
			K.Rod(SkBronze(), FVector(0, 0, -5.f), FVector(10.f, 0, -5.f), 6.f);
		});
		A->Cloths.Add(P);
		A->ClothPhase.Add(float(Var) * 1.7f);
		A->SetActorTickEnabled(true);
	}
}

using namespace WRSkyParts;

// ================================================================================================ the context

WRSkyParts::FCtx::FCtx(AWRSkyScenery* InA, float Cull)
	: A(InA), B(InA, Cull), D(FWRSkyIsleData::Get())
{
	I = D.FindIsland(InA->Island);
	if (!I && InA->Kind == TEXT("island") && D.Islands.IsValidIndex(InA->Index)) I = &D.Islands[InA->Index];
}

float WRSkyParts::FCtx::G(float X, float Y) const
{
	if (I)
	{
		// Built at home (a drifting island's pieces ride its actor): the island's shape is read where it is now and
		// brought back by its drift, so a piece built mid-drift (a late joiner) still sits on the turf.
		const FVector W = A->GetActorTransform().TransformPosition(FVector(X, Y, 0.f));
		const FVector Drift = WRSkyIsles::DriftOf(I->Index);
		return I->TopZ(W + Drift) - Drift.Z - A->GetActorLocation().Z;
	}
	return B.G(X, Y);
}

FVector WRSkyParts::FCtx::L(const FVector& World) const
{
	return A->GetActorTransform().InverseTransformPosition(World);
}

bool WRSkyParts::FCtx::OnTop(float X, float Y, float Margin) const
{
	if (!I) return true;
	const FVector W = A->GetActorTransform().TransformPosition(FVector(X, Y, 0.f));
	const FVector2D L2 = I->Local(W);
	return L2.Size() + Margin <= I->EdgeRadius(FMath::Atan2(L2.Y, L2.X));
}

// (decoration: WRSkyDecor.cpp)

// ================================================================================================ bridges

namespace WRSkyPartsImpl
{
	/** A walkable slab: look + collision box, both along A -> B (local), Width across, Thick deep. */
	void Slab(WRSkyParts::FCtx& C, const FSurf& S, const FVector& P0, const FVector& P1, float Width, float Thick)
	{
		const FVector D = P1 - P0;
		const float L = D.Size();
		if (L < 1.f) return;
		const FRotator R = D.Rotation();
		C.B.K.Add(S, FVector(L, Width, Thick), (P0 + P1) * 0.5f - R.RotateVector(FVector(0, 0, Thick * 0.5f)), R);
		C.B.Box((P0 + P1) * 0.5f - R.RotateVector(FVector(0, 0, Thick * 0.5f)), FVector(L * 0.5f, Width * 0.5f, Thick * 0.5f), R);
	}
}

void WRSkyParts::Bridge(FCtx& C)
{
	if (!C.D.Bridges.IsValidIndex(C.A->Index)) return;
	const FWRSkyIsleData::FBridge& Br = C.D.Bridges[C.A->Index];
	AWRSkyScenery* A = C.A;
	const FVector P0 = C.L(Br.A), P1 = C.L(Br.B);
	const FVector Along = (P1 - P0).GetSafeNormal2D();
	const FVector Side = FVector::CrossProduct(FVector::UpVector, Along).GetSafeNormal();
	const float Span = FVector::Dist2D(P0, P1);
	const FWRSkyIsleData::FIsland* IA = C.D.FindIsland(Br.From);
	const TCHAR Zone = IA ? IA->Zone : '3';
	const float W = Br.Width;
	const FName K = Br.Kind;
	if (K == TEXT("deck") || K == TEXT("planks") || K == TEXT("stub"))
	{
		const bool bStone = K == TEXT("deck") || (K == TEXT("stub") && W >= 400.f);
		const bool bStub = K == TEXT("stub");
		const float Reach = bStub ? Br.Reach : 1.f;
		const float Sag = Span * (bStone ? 0.015f : 0.03f);
		const float Step = bStone ? 200.f : 60.f;
		const int32 N = FMath::Max(2, int32(Span * Reach / Step));
		const bool bSentinel = Br.Id == TEXT("sentinel_deck");
		// The chains: two under each edge carrying the deck, two at hand height on iron posts (the Luding bridge's way).
		const FVector End = WRForestLook::Sag(P0, P1, Reach, Sag);
		for (int32 e = -1; e <= 1; e += 2)
		{
			const FVector Off = Side * (W * 0.5f - 15.f) * e;
			if (!bStub)
			{
				SkChain(C.B, P0 + Off - FVector(0, 0, 25.f), P1 + Off - FVector(0, 0, 25.f), Sag, 26.f, 40);
				SkChain(C.B, P0 + Off + FVector(0, 0, 105.f), P1 + Off + FVector(0, 0, 105.f), Sag * 1.1f, 22.f, 40);
			}
			else
			{
				// A broken end: the chains run out to where it broke, then hang down in loose falls, swaying in the wind.
				C.B.Line(P0 + Off - FVector(0, 0, 25.f), End + Off - FVector(0, 0, 25.f), 4.f, Sag * Reach, SkChainC(), 16);
				C.B.Line(End + Off - FVector(0, 0, 25.f), End + Off - FVector(0, 0, 1200.f + 900.f * C.Rand(e + 3)) + Along * 120.f, 4.f, 40.f, SkChainC(), 10);
			}
		}
		for (int32 i = 0; i < N; ++i)
		{
			const float T0 = Reach * float(i) / N, T1 = Reach * float(i + 1) / N;
			const FVector A0 = WRForestLook::Sag(P0, P1, T0, Sag), A1 = WRForestLook::Sag(P0, P1, T1, Sag);
			// A stub's last pieces are cracked and tilted down into the drop.
			const bool bBroken = bStub && i >= N - 2;
			const FVector Tip = bBroken ? FVector(0, 0, -60.f * (i - N + 3)) : FVector::ZeroVector;
			const FSurf S = bStone ? SkRimStone(Zone, 0.9f + 0.15f * C.Rand(i)) : SkPlank(0.85f + 0.25f * C.Rand(i));
			if (bSentinel)
			{
				// The Sentinel's deck: each slab its own part so a broken one can go (WRSkyBosses); weak slabs (5
				// sections) are cracked, darker, with fresh chips under them.
				bool bWeak = false;
				for (const float Wk : Br.Weak) if (FMath::Abs((T0 + T1) * 0.5f - Wk) < 0.035f) bWeak = true;
				UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(A);
				M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
				M->SetupAttachment(A->GetRootComponent());
				const FVector D = A1 - A0;
				M->SetRelativeLocation((A0 + A1) * 0.5f - FVector(0, 0, 25.f));
				M->SetRelativeRotation(D.Rotation());
				M->SetRelativeScale3D(FVector(D.Size() / 100.f, W / 100.f, 0.5f));
				M->SetCollisionProfileName(TEXT("BlockAll"));
				// (12-06: in M_Rock, the boulders' deep bump, the 8 m deck read as choppy dark water from its end and navy in an
				// island's shadow: dressed stone of its own, M_SkyDeck, a little of the day's light off the clouds in it (its
				// Bounce set with the roots' by UWRSkyWorld). The weak sections a shade darker, as cracked.)
				if (A->GetNetMode() != NM_DedicatedServer)
				{
					bool bNew = false;
					UWRSkyWorld* SW = UWRSkyWorld::Get(A);
					UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_SkyDeck.M_SkyDeck"));
					if (UMaterialInstanceDynamic* MID = SW && Mat ? SW->SkyDecorLook(bWeak ? TEXT("deck_weak") : TEXT("deck"), Mat, bNew) : nullptr)
					{
						if (bNew) MID->SetVectorParameterValue(TEXT("Tint"), SkRimColour(Zone, 0.4f) * (bWeak ? 1.1f : 1.45f));
						M->SetMaterial(0, MID);
					}
				}
				M->RegisterComponent();
				A->Slabs.Add(M);
				A->SlabWeak.Add(bWeak);
				if (bWeak)
				{
					for (int32 cr = 0; cr < 3; ++cr) C.B.K.Add(FSurf::Stone(SkSRGB(0x3A, 0x38, 0x34) * 0.5f, 0.9f), FVector(D.Size() * 0.8f, 4.f, 52.f), (A0 + A1) * 0.5f + Side * (cr - 1) * W * 0.25f, D.Rotation() + FRotator(0.f, 20.f * (cr - 1), 0.f));
				}
				continue;
			}
			WRSkyPartsImpl::Slab(C, S, A0 + Tip * 0.5f, A1 + Tip, bStone ? W : W - 20.f, bStone ? 45.f : 8.f);
			// Plank decks: a gap between boards, the cross-ties underneath on the chains.
			if (!bStone && i % 3 == 0) C.B.K.Rod(SkCedar(0.8f), A0 - Side * W * 0.55f - FVector(0, 0, 14.f), A0 + Side * W * 0.55f - FVector(0, 0, 14.f), 8.f, true);
			// Handrail posts every 4 m.
			const int32 PostEvery = FMath::Max(1, int32(400.f / Step + 0.5f));
			if (i % PostEvery == 0)
			{
				// (the hand chains hold you: post to post a rail a gust can't throw you through. Drawn only, a lane's
				// gust, 12 m/s for 0.8 s, put a survivor over the chains of a 2.5 m plank bridge even braced, 12-05)
				const int32 Next = FMath::Min(i + PostEvery, bBroken ? i : N - (bStub ? 2 : 0));
				const FVector An = WRForestLook::Sag(P0, P1, Reach * float(Next) / N, Sag);
				for (int32 e = -1; e <= 1; e += 2)
				{
					const FVector Post = A0 + Side * (W * 0.5f - 15.f) * e;
					C.B.K.Rod(bStone ? SkRustIron() : SkCedar(0.85f), Post, Post + FVector(0, 0, 110.f), bStone ? 7.f : 9.f);
					if (Next > i) C.B.SegBox(Post + FVector(0, 0, 60.f), An + Side * (W * 0.5f - 15.f) * e + FVector(0, 0, 60.f), 6.f, 60.f);
				}
			}
		}
		// The deck's ends: stone tower-houses where the chains are anchored (the Ruined Sky-bridges' toll towers), or a
		// plank span's two cedar posts and a stone anchor block.
		if (bStone && !bStub)
		{
			SkTollTower(C.B, P0 - Along * 250.f + FVector(0, 0, -10.f), Along, Zone, false);
			const FWRSkyIsleData::FIsland* IB = C.D.FindIsland(Br.To);
			SkTollTower(C.B, P1 + Along * 250.f + FVector(0, 0, -10.f), -Along, IB ? IB->Zone : Zone, Br.Id == TEXT("sentinel_deck") ? false : C.Rand(77) < 0.4f);
		}
		else
		{
			for (const FVector& End0 : { P0, bStub ? P0 : P1 })
			{
				const FVector Back = End0 == P0 ? -Along : Along;
				C.B.K.Add(SkRimStone(Zone, 0.85f), FVector(140.f, W + 80.f, 80.f), End0 + Back * 90.f + FVector(0, 0, 10.f), Back.Rotation());
				for (int32 e = -1; e <= 1; e += 2) C.B.K.Rod(SkCedar(0.8f), End0 + Side * (W * 0.5f + 20.f) * e, End0 + Side * (W * 0.5f + 20.f) * e + FVector(0, 0, 160.f), 16.f);
			}
		}
		return;
	}
	if (K == TEXT("hanging"))
	{
		// The Fallen Span (L3): the deck's north half hangs straight down from Span North's lip on its chains, 120 m, its
		// lower end swinging slowly (a pendulum on the server time: 0.6 degrees, 22 s). Lanterns on it once the Toll
		// Shrine is lit.
		A->Swing = Pivot(A, P0 + FVector(0, 0, -20.f), FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(Along.Y, Along.X)), 0.f));
		A->SwingPeriod = WRTune(TEXT("skyWorld.fallenSpan.period"), 22.f);
		A->SwingDegrees = WRTune(TEXT("skyWorld.fallenSpan.degrees"), 0.6f);
		A->SetActorTickEnabled(true);
		const float Hang = FMath::Max(2000.f, Br.Hang);
		A->TollLamps = Pivot(A, FVector::ZeroVector);
		A->TollLamps->AttachToComponent(A->Swing, FAttachmentTransformRules::KeepRelativeTransform);
		const TCHAR Zn = Zone;
		SpawnUnder(A, A->Swing, [W, Hang, Zn](WRLookKit::FKit& Kk)
		{
			// Local to the pivot: X along where the bridge ran, down -Z. The slabs face out (+X), 2 m tall each.
			for (int32 s = 0; s < int32(Hang / 200.f); ++s)
			{
				const float Z = -150.f - s * 200.f;
				const float Kick = 18.f * FMath::Sin(s * 0.7f);
				Kk.Add(SkRimStone(Zn, 0.85f + 0.1f * (s % 3)), FVector(45.f, W, 196.f), FVector(60.f + Kick, 0, Z), FRotator(0.f, 0.f, 0.f));
				for (int32 e = -1; e <= 1; e += 2)
				{
					Kk.Add(SkChainIron(), FVector(10.f, 10.f, 200.f), FVector(30.f, (W * 0.5f - 15.f) * e, Z), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
					if (s % 2 == 0) Kk.Rod(SkRustIron(), FVector(85.f + Kick, (W * 0.5f - 15.f) * e, Z), FVector(185.f + Kick, (W * 0.5f - 15.f) * e, Z + 30.f), 7.f);
				}
			}
			// The broken end: jagged slabs, a handrail post bent out.
			Kk.Add(SkRimStone(Zn, 0.7f), FVector(45.f, W * 0.6f, 120.f), FVector(70.f, W * 0.2f, -Hang - 120.f), FRotator(0.f, 0.f, 18.f));
		});
		SpawnUnder(A, A->TollLamps, [Hang](WRLookKit::FKit& Kk)
		{
			for (int32 l = 0; l < 8; ++l) Kk.Add(SkLampGlow(7.f), FVector(28.f, 28.f, 40.f), FVector(200.f, (l % 2 ? 1.f : -1.f) * 140.f, -300.f - l * Hang / 9.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		});
		if (A->TollLamps) A->TollLamps->SetVisibility(false, true);
		// Collision: the hanging deck is a wall you can cling to the face of and climb its chains... a slab column.
		C.B.Box(P0 + FVector(0, 0, -Hang * 0.5f) + Along * 60.f, FVector(25.f, W * 0.5f, Hang * 0.5f), FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(Along.Y, Along.X)), 0.f));
		// Its anchors on the lip: two chain eyes in a stone sill.
		C.B.K.Add(SkRimStone(Zone, 0.9f), FVector(120.f, W + 60.f, 70.f), P0 - Along * 60.f + FVector(0, 0, 10.f), Along.Rotation());
		return;
	}
	if (K == TEXT("chainwalk"))
	{
		// One heavy chain to walk (the Wheel's drive chain; the Lid Gate's walk to the Ring): big links you set your feet
		// on, a 60 cm walking width, a gentle sag. No rail.
		const float Sag = Span * 0.02f;
		const int32 N = FMath::Max(4, int32(Span / 150.f));
		for (int32 i = 0; i < N; ++i)
		{
			const FVector A0 = WRForestLook::Sag(P0, P1, float(i) / N, Sag), A1 = WRForestLook::Sag(P0, P1, float(i + 1) / N, Sag);
			C.B.Box((A0 + A1) * 0.5f - FVector(0, 0, 12.f), FVector(FVector::Dist(A0, A1) * 0.5f, FMath::Max(30.f, W * 0.5f), 12.f), (A1 - A0).Rotation());
		}
		const int32 Links = int32(Span / 55.f);
		for (int32 l = 0; l < Links; ++l)
		{
			const FVector A0 = WRForestLook::Sag(P0, P1, float(l) / Links, Sag), A1 = WRForestLook::Sag(P0, P1, float(l + 1) / Links, Sag);
			const FVector D = (A1 - A0).GetSafeNormal();
			const FRotator R = FRotationMatrix::MakeFromXZ(D, (l % 2) ? FVector::UpVector : Side).Rotator();
			C.B.K.Add(SkRustIron(), FVector(70.f, 14.f, 34.f), (A0 + A1) * 0.5f - FVector(0, 0, 10.f), R);
		}
		return;
	}
	// ladder / line: built by AWRSkyLine (they're climbed): only their anchors here.
	C.B.K.Add(SkRimStone(Zone, 0.85f), FVector(80.f, 80.f, 60.f), P0 + FVector(0, 0, 20.f), FRotator::ZeroRotator);
	for (int32 e = -1; e <= 1; e += 2) C.B.K.Disc(SkRustIron(), P0 + Side * 20.f * e + FVector(0, 0, 55.f), Along, 18.f, 6.f);
}

void WRSkyParts::Pole(FCtx& C)
{
	SkWindPole(C.B, C.At(0.f, 0.f), C.A->Index, true);
	AddStreamer(C.A, C.At(0.f, 0.f, 455.f), C.A->Index);
}

// ================================================================================================ waterfalls

void WRSkyParts::Falls(FCtx& C)
{
	// Off an island's lip into nothing (SKY L2, 2.6): a sheet thrown out from the lip on a jet's arc, narrowing and
	// breaking into strands, then mist trails all the way down (a fall over ~300 m becomes mist: Angel Falls,
	// Staubbach). Twice as heavy in Rain (WRSkyWorld steps the mist).
	if (!C.D.Falls.IsValidIndex(C.A->Index)) return;
	const FWRSkyIsleData::FFall& F = C.D.Falls[C.A->Index];
	AWRSkyScenery* A = C.A;
	// (12-28: most are 3-6 m of water; from the land under them, half a kilometre off, they were white threads. Out from the
	// lip each opens to a curtain you can see from there, and runs on down until it is mist, not to a cut end.)
	const float Lp = F.Width, Wd = FMath::Max(F.Width * 1.4f, WRTune(TEXT("skyWorld.fallLeastWidth"), 1300.f)), Drop = F.Drop;
	// Where the lip really is: out along the island's own bearing to its outline, the water going straight out from it.
	// (12-06: the islands grew when the sky's landmasses were made larger, and every fall hung where the data put its lip,
	// inside the rock: no water showed off any island. The rock's reach by depth (AWRSkyScenery::RockOut) keeps the sheet
	// clear of a rim's foot or a root that bellies out under it: there the water slides down its face.)
	const FWRSkyIsleData::FIsland* I = C.D.FindIsland(F.Island);
	AWRSkyScenery* IA = nullptr;
	if (UWRSkyWorld* SW = UWRSkyWorld::Get(A)) IA = SW->IslandActor(F.Island);
	FVector Lip(0, 0, 0), Flow(1, 0, 0);
	float Ang = 0.f, Edge = 0.f, RimZ = 0.f, LipZw = A->GetActorLocation().Z;
	if (I)
	{
		const FVector2D L = I->Local(A->GetActorLocation());
		Ang = FMath::Atan2(L.Y, L.X);
		Edge = I->EdgeRadius(Ang);
		const FVector2D Dir(FMath::Cos(Ang), FMath::Sin(Ang));
		const FVector2D E2 = I->World2D(Dir * (Edge + 60.f)), O2 = I->World2D(FVector2D::ZeroVector);
		LipZw = I->TopZ(FVector(I->World2D(Dir * (Edge - 100.f)), 0.f));
		Lip = C.L(FVector(E2.X, E2.Y, LipZw));
		Flow = A->GetActorTransform().InverseTransformVectorNoScale(FVector((E2 - O2).GetSafeNormal(), 0.f)).GetSafeNormal2D();
		RimZ = I->Now().Z;
	}
	const FVector Side(-Flow.Y, Flow.X, 0.f);
	// The stream that feeds it, from a spring in the turf out to the lip: real water (the river material) on a strip laid
	// 6 cm over the turf, wandering a little and widening to the lip, stones along its banks and round its spring; its
	// shape is the top's (WRSkyTop's plan: the top paints its bed and keeps the grass out of it). (12-06: a run of flat
	// lagoon-blue boxes as wide as the fall, 14 m, read from the turf as a blue plate laid on the grass; then 7 m of water
	// starting from nothing, the grass through it.)
	const WRSkyTop::FPlan::FStream* St = nullptr;
	if (I) for (const WRSkyTop::FPlan::FStream& S2 : WRSkyTop::PlanOf(*I).Streams) if (S2.Fall == C.A->Index) St = &S2;
	if (St)
	{
		const FVector2D SideL(-FMath::Sin(St->Ang), FMath::Cos(St->Ang));
		const auto Here = [&](const FVector2D& Local) { const FVector2D W = WRSkyTop::HomeWorld(*I, Local); return C.L(FVector(W.X, W.Y, 0.f)); };
		// (past the island's outline the ground is the land's, a kilometre under it: a row that fell there drew the strip as a
		// grey thread from the lip to the ground. Raven, 12-27: "strings coming down from the floating islands")
		const auto Turf = [&](const FVector& Q) { const float Z = C.G(Q.X, Q.Y); return Z > Lip.Z - 1500.f ? Z : float(Lip.Z); };
		const int32 Rows = FMath::Max(4, int32(St->Run / 150.f));
		TArray<FVector> SV, SN;
		TArray<int32> ST;
		TArray<FVector2D> SU;
		TArray<FColor> SC;
		for (int32 r = 0; r <= Rows; ++r)
		{
			const float T = float(r) / Rows;
			FVector2D Mid;
			float Half = 0.f;
			WRSkyTop::StreamAt(*St, T, Mid, Half);
			for (int32 c = 0; c < 2; ++c)
			{
				const FVector Q = Here(Mid + SideL * Half * (c ? 1.f : -1.f) + (r == Rows ? FVector2D(FMath::Cos(St->Ang), FMath::Sin(St->Ang)) * 30.f : FVector2D::ZeroVector));
				SV.Add(FVector(Q.X, Q.Y, r == Rows ? Lip.Z + 4.f : Turf(Q) + 6.f));
				SN.Add(FVector::UpVector);
				SU.Add(FVector2D(St->Run * T / 600.f, float(c)));
				SC.Add(FColor::White);
			}
			if (r > 0)
			{
				const int32 V0 = (r - 1) * 2, V1 = V0 + 1, V2 = V0 + 2, V3 = V0 + 3;
				ST.Append({ V0, V1, V2, V1, V3, V2 });   // (facing up: the river material is one-sided)
			}
			// Bank stones, half sunk, every few metres a side.
			if (r % 2 == 1 && r < Rows)
			{
				for (int32 e = -1; e <= 1; e += 2)
				{
					const float Sz = 50.f + 70.f * C.Rand(r * 7 + e + 900);
					const FVector Q = Here(Mid + SideL * (Half + 40.f + Sz * 0.3f) * e);
					C.B.Rock(r * 2 + (e > 0 ? 1 : 0) + 40, FVector(Sz, Sz * 0.8f, Sz * 0.5f), FVector(Q.X, Q.Y, Turf(Q) - Sz * 0.12f),
						FRotator(0.f, 360.f * C.Rand(r * 7 + e + 980), 0.f), SkRimColour('2', 0.3f) * 0.55f, false, 10.f);
				}
			}
		}
		// The spring: stones heaped round its head, the water welling out between them.
		{
			FVector2D Mid;
			float Half = 0.f;
			WRSkyTop::StreamAt(*St, 0.f, Mid, Half);
			const FVector2D Back(-FMath::Cos(St->Ang), -FMath::Sin(St->Ang));
			for (int32 k = 0; k < 6; ++k)
			{
				const float Aa = PI * (k / 5.f - 0.5f);
				const FVector2D Off = (Back * FMath::Cos(Aa) + SideL * FMath::Sin(Aa)) * (Half + 30.f);
				const float Sz = 70.f + 90.f * C.Rand(k + 1300);
				const FVector Q = Here(Mid + Off);
				C.B.Rock(k + 120, FVector(Sz, Sz * 0.85f, Sz * 0.6f), FVector(Q.X, Q.Y, Turf(Q) - Sz * 0.15f), FRotator(0.f, 360.f * C.Rand(k + 1340), 8.f * C.Rand(k + 1380)),
					SkRimColour('2', 0.3f) * 0.5f, false, 10.f);
			}
		}
		if (A->GetNetMode() != NM_DedicatedServer)
		{
			UProceduralMeshComponent* Stream = NewObject<UProceduralMeshComponent>(A);
			Stream->SetupAttachment(A->GetRootComponent());
			Stream->RegisterComponent();
			Stream->CreateMeshSection(0, SV, ST, SN, SU, SC, TArray<FProcMeshTangent>(), false);
			if (UMaterialInterface* RiverMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/WaterMaterials/Materials/M_River.M_River")))
			{
				Stream->SetMaterial(0, UMaterialInstanceDynamic::Create(RiverMat, A));
			}
			Stream->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Stream->SetCastShadow(false);
		}
	}
	for (int32 e = -1; e <= 1; e += 2)
	{
		const FVector R = Lip - Flow * 200.f + Side * (Lp * 0.5f + 80.f) * e;
		const float Rz = C.G(R.X, R.Y);
		C.B.Rock(e + 3, FVector(220.f, 160.f, 120.f), FVector(R.X, R.Y, (Rz > Lip.Z - 1500.f ? Rz : float(Lip.Z)) - 60.f), FRotator(0.f, Flow.Rotation().Yaw + 30.f * e, 0.f), SkRimColour('2', 0.3f) * 0.6f, true, 30.f);
	}
	if (A->GetNetMode() == NM_DedicatedServer) return;
	// The sheet in tiers: the jet's arc out from the lip (never back in) while it is clear of the rock; where a ledge or a
	// root's belly reaches out under it the water lands on it (that tier ends inside the rock) and pours off its edge, the
	// next tier starting 1.8 m out from it. (Kept 1.8 m out step by step, it slid out sideways in a long white shelf.)
	TArray<TArray<FVector>> Tiers;
	TArray<TArray<float>> TierT;
	const float Sheet = FMath::Min(Drop * 0.85f, 19000.f);
	const int32 Steps = 30;
	float Reach = Edge + 60.f;
	int32 Slid = 0;
	Tiers.AddDefaulted();
	TierT.AddDefaulted();
	for (int32 i = 0; i <= Steps; ++i)
	{
		const float Fallen = Sheet * float(i) / Steps;
		const float Jet = Edge + 100.f + 7.f * FMath::Sqrt(Fallen);
		float Rock = 0.f;
		if (IA && I && i > 0)
		{
			const float Dep = RimZ - (LipZw - Fallen);
			Rock = IA->RockReach(Ang, Dep - 300.f, Dep + 300.f) + 180.f;
		}
		if (Rock > FMath::Max(Reach, Jet) + 150.f && Tiers.Last().Num() >= 2)
		{
			// It lands here: this tier ends a step into the rock, the next pours off the ledge's edge.
			Tiers.Last().Add(Lip + Flow * (Reach - Edge - 60.f) - FVector(0, 0, Fallen));
			TierT.Last().Add(float(i) / Steps);
			Tiers.AddDefaulted();
			TierT.AddDefaulted();
			++Slid;
		}
		Reach = FMath::Max(Reach, FMath::Max(Jet, Rock));
		Tiers.Last().Add(Lip + Flow * (Reach - Edge - 60.f) - FVector(0, 0, Fallen));
		TierT.Last().Add(float(i) / Steps);
	}
	if (Tiers.Last().Num() < 2) { Tiers.Pop(); TierT.Pop(); }
	const TArray<FVector>& Prof = Tiers.Last();
	TArray<FVector> Verts, Normals;
	TArray<int32> Tris;
	TArray<FVector2D> UVs;
	TArray<FColor> Cols;
	// (12-06: two flat sheets of three columns in the river material read as thin strips of glass hung off the lip. Now
	// M_SkyFall (white aerated water in streaks streaming down, along V; the water pack's waterfall drew nothing up here) on a curtain of nine columns that bows out
	// in the middle, spreads as it falls and frays at its edges, its sides wavering; a veil in front and one behind.)
	UMaterialInterface* FallMat = LoadObject<UMaterialInterface>(nullptr, *FWRTuning::Get().Str(TEXT("skyWorld.fallMaterial"), TEXT("/Game/Terrain/M_SkyFall.M_SkyFall")));
	const bool bFallMat = FallMat != nullptr;
	const float UvLen = WRTune(TEXT("skyWorld.fallUvLength"), 2600.f);
	const int32 Cols9 = 9;
	const auto Sheet2 = [&](float Forward, float WidthK, float Spread, float Bow, int32 Seed)
	{
		// (M_SkyFall is two-sided: one face; the river material, the fallback, is one-sided: both)
		for (int32 Face = 0; Face < (bFallMat ? 1 : 2); ++Face)
		{
			float AlongV = 0.f;
			for (int32 tr = 0; tr < Tiers.Num(); ++tr)
			{
				const TArray<FVector>& Pf = Tiers[tr];
				const int32 Start = Verts.Num();
				for (int32 i = 0; i < Pf.Num(); ++i)
				{
					const FVector Prev = Pf[FMath::Max(0, i - 1)], Next = Pf[FMath::Min(Pf.Num() - 1, i + 1)];
					const FVector Tan = (Next - Prev).GetSafeNormal();
					FVector Nrm = FVector::CrossProduct(Side, Tan).GetSafeNormal();
					if (FVector::DotProduct(Nrm, Flow) < 0.f) Nrm = -Nrm;
					if (i > 0) AlongV += FVector::Dist(Pf[i], Pf[i - 1]);
					const float T = TierT[tr][i];
					// Spreads as it falls (the jet loosens), its edges ragged and swaying in and out a little down its length; thin
					// where a lower tier starts pouring off a ledge, thinning away into strands at its foot (vertex alpha).
					const float Wi = FMath::Lerp(Lp, Wd, FMath::SmoothStep(0.f, 0.3f, T)) * WidthK * FMath::Lerp(1.f, Spread, T);
					const float Alpha = (1.f - FMath::SmoothStep(0.3f, 1.f, T)) * (tr > 0 && i == 0 ? 0.35f : 1.f);
					for (int32 c = 0; c < Cols9; ++c)
					{
						const float S = float(c) / (Cols9 - 1) * 2.f - 1.f;
						const float Rim = FMath::Abs(S);
						const float Rag = Rim > 0.7f ? (FMath::Sin(i * 1.7f + Seed * 3.1f + S * 5.f) * 0.5f + 0.5f) * 0.12f * T : 0.f;
						const float Out = Bow * (1.f - S * S) * (0.4f + 0.6f * T) + 30.f * FMath::Sin(i * 0.9f + c * 1.3f + Seed) * T;
						Verts.Add(Pf[i] + Side * S * 0.5f * Wi * (1.f - Rag) + Nrm * (Forward + Out));
						Normals.Add(Face == 0 ? Nrm : -Nrm);
						UVs.Add(bFallMat ? FVector2D(float(c) / (Cols9 - 1), AlongV / UvLen + Seed * 0.37f) : FVector2D(AlongV / 600.f, float(c) / (Cols9 - 1)));
						Cols.Add(FColor(255, 255, 255, uint8(FMath::Clamp(Alpha, 0.f, 1.f) * 255.f)));
					}
				}
				for (int32 i = 0; i + 1 < Pf.Num(); ++i)
				{
					for (int32 c = 0; c + 1 < Cols9; ++c)
					{
						const int32 V0 = Start + i * Cols9 + c, V1 = V0 + 1, V2 = V0 + Cols9, V3 = V2 + 1;
						if (Face == 0) Tris.Append({ V0, V2, V1, V1, V2, V3 });
						else Tris.Append({ V0, V1, V2, V1, V3, V2 });
					}
				}
			}
		}
	};
	Sheet2(0.f, 1.f, 1.35f, 60.f, 0);
	Sheet2(45.f, 0.6f, 1.6f, 40.f, 1);
	Sheet2(-40.f, 0.8f, 1.2f, 30.f, 2);
	UProceduralMeshComponent* Water = NewObject<UProceduralMeshComponent>(A);
	Water->SetupAttachment(A->GetRootComponent());
	Water->RegisterComponent();
	Water->CreateMeshSection(0, Verts, Tris, Normals, UVs, Cols, TArray<FProcMeshTangent>(), false);
	if (UMaterialInterface* Base = FallMat ? FallMat : LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/WaterMaterials/Materials/M_River.M_River")))
	{
		UMaterialInstanceDynamic* Mi = UMaterialInstanceDynamic::Create(Base, A);
		if (bFallMat)
		{
			Mi->SetScalarParameterValue(TEXT("Opacity"), WRTune(TEXT("skyWorld.fallOpacity"), 0.85f));
			Mi->SetScalarParameterValue(TEXT("Glow"), WRTune(TEXT("skyWorld.fallGlow"), 0.12f));
		}
		Water->SetMaterial(0, Mi);
	}
	Water->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Water->SetCastShadow(false);
	Water->SetCullDistance(0.f);
	UE_LOG(LogWildreach, Log, TEXT("SKY fall %d (%s): lip %s (moved %.0f m out to the edge), sheet to %s, %d tier(s)"), A->Index, *F.Island.ToString(),
		*A->GetActorTransform().TransformPosition(Lip).ToCompactString(), FVector::Dist2D(Lip, FVector::ZeroVector) / 100.f, *A->GetActorTransform().TransformPosition(Prof.Last()).ToCompactString(), Slid + 1);
	// Strands breaking off the sheet's end, then the mist all the way down to where it's gone; spray where a tier lands on
	// a ledge.
	C.B.Loop(TEXT("sky.fallStrands"), Prof.Last() + FVector(0, 0, -200.f), FRotator::ZeroRotator, Wd / 1200.f);
	for (int32 tr = 0; tr + 1 < Tiers.Num(); ++tr) C.B.Loop(TEXT("sky.fallMist"), Tiers[tr + 1][0] + FVector(0, 0, 150.f) - Flow * 120.f, FRotator::ZeroRotator, Wd / 1400.f);
	for (int32 m = 0; m < 4; ++m)
	{
		const float Z = Lip.Z - Sheet - (Drop - Sheet) * (m + 0.5f) / 4.f;
		const FVector M = Prof.Last() + Flow * (200.f + m * 150.f);
		C.B.Loop(TEXT("sky.fallMist"), FVector(M.X, M.Y, Z), FRotator::ZeroRotator, (Wd / 1000.f) * (1.f + m * 0.6f));
	}
	// The moonlit mist trail (L2's night read).
	C.B.Lamp(Lip + Flow * 400.f - FVector(0, 0, Sheet * 0.6f), FLinearColor(0.75f, 0.85f, 1.f), 2200.f, Wd * 3.f);
}

// ================================================================================================ the Flue's shaft

void WRSkyParts::Flue(FCtx& C)
{
	// The Flue (world-map SPEC: Þríhnúkagígur-style open volcanic throat): a 48-sided wall (192 on a map file) of dark rock from the rim at
	// 700 m down to the cavern floor at -40 m, its radius wavering; bird ledges and wind-scoured rock high up, fungus
	// shelves and spore crust low down, a cyan glow from the floor; the floor itself a disc of mycelium and rock so a
	// Featherfall drop lands alive. The actor stands on the throat's axis at the floor.
	AWRSkyScenery* A = C.A;
	const FWRSkyIsleData& D = C.D;
	// The wall's top sits 2 m under the rim's turf and flares out past the land's hidden throat (133 m), so the shaft
	// and the ground overlap and there is no slit between them to fall through.
	const float Rr = D.FlueThroat, Top = D.FlueRim - D.FlueFloor - 200.f;
	// A map file has no crown: the map's own ground round the hole its land hides (D.FlueHole) is uneven (33-88 m round
	// the round island's), so each column of the wall flares up to this bearing's edge of the ground, half a metre under
	// it, and a lip row runs on out under the ground two samples further (the ground's last quads end there in steps:
	// a lip lower than the ground showed the sky through the slit under it on the uphill side; the collar covers it now).
	TArray<float> ColTop, ColEdge;
	const FWRLandDef* Land = D.bMapFile ? D.GroundLand() : nullptr;
	// (a map file: four columns to each of the Old Island's 48, and the lip in four rings 2 m apart, so the wall's top and
	// its lip follow the ground: 7.5 degrees apart and 8 m out in one step, the lip ran straight across a hollow in the rim at
	// bearing 28 and stood 2.6 m out of the ground there, a dark wedge on the rim seen from the south-east, 12-03)
	const int32 Per = Land ? 4 : 1, LipRings = Land ? 4 : 0;
	const int32 Sides = 48 * Per, Rows = 40;
	// The ground's height (map m) as its seen part has it: in a square with a corner its land hides (the hole's edge) the
	// hidden corners take their seen neighbours' mean (their own heights are the hidden throat's, metres lower in places, and
	// pulled the wall's top and the collar down into a notch the ground itself doesn't have).
	const auto SeenHeight = [Land](const FVector2D& M)
	{
		const float Fx = (M.X - Land->HfOrigin.X) / Land->HfStep, Fy = (M.Y - Land->HfOrigin.Y) / Land->HfStep;
		const int32 I0 = FMath::FloorToInt(Fx), J0 = FMath::FloorToInt(Fy);
		const float Tx = Fx - I0, Ty = Fy - J0;
		float H[4], Sum = 0.f;
		bool bHid[4];
		int32 Seen = 0;
		for (int32 c = 0; c < 4; ++c)
		{
			const int32 Si = I0 + (c & 1), Sj = J0 + (c >> 1);
			H[c] = Land->HfSample(Si, Sj);
			bHid[c] = Land->HfSurfaceAt(Si, Sj) == FWRLandDef::HfHidden;
			if (!bHid[c]) { Sum += H[c]; ++Seen; }
		}
		if (Seen > 0 && Seen < 4) for (int32 c = 0; c < 4; ++c) if (bHid[c]) H[c] = Sum / Seen;
		return FMath::Lerp(FMath::Lerp(H[0], H[1], Tx), FMath::Lerp(H[2], H[3], Tx), Ty);
	};
	TArray<float> LipOut, LipZ;   // per column, LipRings each: how far out, how high
	if (Land)
	{
		const float Step = FMath::Max(100.f, Land->HfStep * 100.f);
		// Each bearing's edge: the first ground out from the throat; then eased along the rim (the hidden throat ends in the
		// ground's 4 m steps: followed column by column, the wall's top ran round the rim in saw teeth; the collar covers the
		// metres either side).
		TArray<float> RawEdge;
		for (int32 s = 0; s < Sides; ++s)
		{
			const FVector2D Dir(FMath::Cos(2.f * PI * s / Sides), FMath::Sin(2.f * PI * s / Sides));
			float Edge = Rr;
			while (Edge < Rr * 3.f && Land->HfHiddenAt(Land->ToMap(FVector(D.FlueAt + Dir * Edge, 0.f)))) Edge += 50.f;
			RawEdge.Add(Edge);
		}
		for (int32 s = 0; s <= Sides; ++s)
		{
			const float Ang = 2.f * PI * s / Sides;
			const FVector2D Dir(FMath::Cos(Ang), FMath::Sin(Ang));
			float Edge = 0.f, Wsum = 0.f;
			for (int32 k = -Per; k <= Per; ++k)
			{
				const float W = float(Per + 1 - FMath::Abs(k));
				Edge += RawEdge[((s + k) % Sides + Sides) % Sides] * W;
				Wsum += W;
			}
			Edge /= Wsum;
			const auto GroundAt = [&](float R) { const FVector2D M = Land->ToMap(FVector(D.FlueAt + Dir * R, 0.f)); return float(Land->ToWorld(M, SeenHeight(M)).Z) - D.FlueFloor; };
			ColTop.Add(GroundAt(Edge) - 60.f);
			ColEdge.Add(Edge);
			for (int32 k = 1; k <= LipRings; ++k)
			{
				const float R = Edge + Step * 2.f * k / LipRings;
				LipOut.Add(R);
				LipZ.Add(GroundAt(R) - 80.f);
			}
		}
	}
	TArray<FVector> V, N;
	TArray<int32> T;
	TArray<FVector2D> UV;
	TArray<FLinearColor> Col;
	TArray<FProcMeshTangent> Tan;
	// (a map file: more rings, the lip under the ground)
	const int32 Rings = Rows + LipRings;
	for (int32 r = 0; r <= Rings; ++r)
	{
		for (int32 s = 0; s <= Sides; ++s)
		{
			const float ColH = Land ? ColTop[s] : Top;
			const float Z = r > Rows ? LipZ[s * LipRings + (r - Rows - 1)] : ColH * float(r) / Rows;
			const float Hn = float(FMath::Min(r, Rows)) / Rows;
			const float Ang = 2.f * PI * s / Sides;
			const float Wv = 1.f + 0.06f * FMath::Sin(Ang * 3.f + Hn * 9.f) + 0.04f * FMath::Sin(Ang * 7.f - Hn * 15.f) + 0.03f * FMath::Sin(Hn * 40.f + Ang);
			const float Flare = FMath::Square(FMath::Clamp((Hn - 0.92f) / 0.08f, 0.f, 1.f));
			float Rad = Rr * Wv * (1.08f - 0.08f * Hn) * (1.f + 0.3f * Flare);
			// (a map file: the flare reaches this bearing's own edge of the ground; the lip's rings out past it)
			if (Land) Rad = r > Rows ? LipOut[s * LipRings + (r - Rows - 1)] : Rr * Wv * (1.08f - 0.08f * Hn) + (ColEdge[s] - Rr * Wv) * Flare;
			const FVector P(FMath::Cos(Ang) * Rad, FMath::Sin(Ang) * Rad, Z);
			V.Add(P);
			N.Add(-FVector(P.X, P.Y, 0.f).GetSafeNormal());
			UV.Add(FVector2D(Ang * Rr / 400.f, Z / 400.f));
			FLinearColor Cc = FMath::Lerp(SkSRGB(0x3E, 0x3B, 0x38), SkSRGB(0x6E, 0x6A, 0x62), 0.5f + 0.5f * FMath::Sin(Z * 0.003f + Ang * 4.f)) * 0.8f;
			if (Hn < 0.3f) Cc = FMath::Lerp(SkSRGB(0x8A, 0x8A, 0x80) * 0.6f, Cc, Hn / 0.3f);   // spore crust low down
			Cc.A = 0.15f;
			Col.Add(Cc);
			Tan.Add(FProcMeshTangent(FVector(0, 0, 1), false));
		}
	}
	// The Fungal caverns' river passage comes through the wall at the floor (cooks/build-biome-fungal.md 2.0.7): while they
	// are live, the quads in its window are left out (the caverns' rock closes round the hole's edges).
	float MouthYaw = 0.f, MouthHalf = 0.f, MouthTop = 0.f;
	const bool bMouth = WRFungal::FlueMouth(MouthYaw, MouthHalf, MouthTop);
	for (int32 r = 0; r < Rings; ++r)
	{
		for (int32 s = 0; s < Sides; ++s)
		{
			if (bMouth && (Land ? ColTop[s] : Top) * float(r) / Rows < MouthTop)
			{
				// (the old 48 panels' window: the mouth chamber is built to close round it)
				const float Mid = 360.f * (s / Per + 0.5f) / 48.f;
				if (FMath::Abs(FMath::FindDeltaAngleDegrees(Mid, MouthYaw)) <= MouthHalf + 180.f / 48.f) continue;   // the one panel the mouth chamber covers
			}
			const int32 A0 = r * (Sides + 1) + s, A1 = A0 + 1, B0 = A0 + Sides + 1, B1 = B0 + 1;
			T.Append({ A0, A1, B1, A0, B1, B0 });
		}
	}
	UProceduralMeshComponent* Wall = NewObject<UProceduralMeshComponent>(A);
	Wall->SetupAttachment(A->GetRootComponent());
	Wall->bUseAsyncCooking = true;
	Wall->SetCollisionProfileName(TEXT("BlockAll"));
	Wall->CreateMeshSection_LinearColor(0, V, T, N, UV, Col, Tan, true);
	if (A->GetNetMode() != NM_DedicatedServer)
	{
		if (UMaterialInterface* Ground = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_LandGround.M_LandGround"))) Wall->SetMaterial(0, Ground);
	}
	Wall->RegisterComponent();
	// (a map file) A collar of the ground's own look over the hole's edge: the ground's last quads round the hidden throat
	// end in 4 m steps, a saw-tooth ring from above with the shaft showing between the teeth. The collar lies 10 cm over
	// the ground from the wall's top out 12 m in the land's own material, colours and layers, and is solid (the teeth were
	// holes to step into).
	if (Land)
	{
		const AWRLand* LandActor = UWRLandSubsystem::FindLand(A->GetWorld(), Land->Id);
		const int32 CPer = 2, Segs = Sides * CPer, Bands = 8;
		const float Out = 1200.f, In = 100.f;
		const FVector Base = A->GetActorLocation();
		TArray<FVector> CV, CN;
		TArray<int32> CT;
		TArray<FVector2D> U0, U1, U2, U3;
		TArray<FLinearColor> CC;
		TArray<FProcMeshTangent> CTan;
		for (int32 s = 0; s <= Segs; ++s)
		{
			const int32 S0 = FMath::Min(Sides - 1, s / CPer);
			const float Ft = float(s - S0 * CPer) / CPer;
			const float Edge = FMath::Lerp(ColEdge[S0], ColEdge[S0 + 1], Ft), WallTop = FMath::Lerp(ColTop[S0], ColTop[S0 + 1], Ft);
			const float Ang = 2.f * PI * s / Segs;
			const FVector2D Dir(FMath::Cos(Ang), FMath::Sin(Ang));
			for (int32 b = 0; b <= Bands; ++b)
			{
				const float R = Edge - In + (Out + In) * float(b) / Bands;
				const FVector2D M = Land->ToMap(FVector(D.FlueAt + Dir * R, 0.f));
				// (on the ground as its seen part has it: over the hidden throat's corners it sank into notches the wall's lip
				// stood out of)
				FVector P = Land->ToWorld(M, SeenHeight(M)) - Base + FVector(0.f, 0.f, 10.f);
				// (its inner edge on the wall's top, which stands half a metre under the ground there)
				if (b == 0) P.Z = WallTop + 70.f;
				const float Dx = SeenHeight(M + FVector2D(1.f, 0.f)) - SeenHeight(M - FVector2D(1.f, 0.f)), Dy = SeenHeight(M + FVector2D(0.f, 1.f)) - SeenHeight(M - FVector2D(0.f, 1.f));
				const FVector Nrm = FVector(-Dx, -Dy, 2.f).GetSafeNormal();
				const int32 SI = FMath::RoundToInt((M.X - Land->HfOrigin.X) / Land->HfStep), SJ = FMath::RoundToInt((M.Y - Land->HfOrigin.Y) / Land->HfStep);
				float Rough = 0.9f;
				FLinearColor Cc = Land->HfGround(SI, SJ, Nrm, Rough);
				Cc.A = 1.f - Rough;
				CV.Add(P);
				CN.Add(Nrm);
				CC.Add(Cc);
				U0.Add(M / 4.f);
				float L6[6] = { 0.f, 0.f, 0.f, 0.f, 0.f, 0.f };
				if (Land->bLayered) Land->HfLayers(SI, SJ, L6);
				U1.Add(FVector2D(L6[0], L6[1]));
				U2.Add(FVector2D(L6[2], L6[3]));
				U3.Add(FVector2D(L6[4], L6[5]));
				CTan.Add(FProcMeshTangent(FVector(1.f, 0.f, 0.f), false));
			}
		}
		for (int32 s = 0; s < Segs; ++s) for (int32 b = 0; b < Bands; ++b)
		{
			const int32 A0 = s * (Bands + 1) + b, A1 = A0 + 1, B0 = A0 + Bands + 1, B1 = B0 + 1;
			CT.Append({ A0, B0, B1, A0, B1, A1 });
		}
		UProceduralMeshComponent* Collar = NewObject<UProceduralMeshComponent>(A);
		Collar->SetupAttachment(A->GetRootComponent());
		Collar->bUseAsyncCooking = true;
		Collar->SetCollisionProfileName(TEXT("BlockAll"));
		Collar->CreateMeshSection_LinearColor(0, CV, CT, CN, U0, U1, U2, U3, CC, CTan, true);
		if (A->GetNetMode() != NM_DedicatedServer)
		{
			UMaterialInterface* Look = LandActor ? LandActor->GroundLook() : nullptr;
			if (!Look) Look = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_LandGround.M_LandGround"));
			if (Look) Collar->SetMaterial(0, Look);
		}
		Collar->RegisterComponent();
	}
	// The floor: mycelium over rock, and the fungus shelves round the low wall; bird ledges up high (on a map file under
	// its lowest column's top).
	const float Low = Land ? FMath::Min(ColTop) : Top;
	// (a map file's floor reaches the wall's widest foot, 1.22 x the throat: from the rim the sky showed through the ring
	// between the two)
	// (dark rock under pale mycelium mats, fallen rock about: one pale disc in the woven cloth look read as a tiled floor
	// under the Flue, 12-05)
	C.B.K.Disc(FSurf::Rock(SkSRGB(0x6E, 0x69, 0x60) * 0.5f, 0.92f), FVector(0, 0, -10.f), FVector::UpVector, Rr * (Land ? 2.5f : 2.1f), 40.f);   // (rock: in the plain stone look it read as paving)
	for (int32 m = 0; m < 46; ++m)
	{
		const float Ang = 2.f * PI * C.Rand(m + 300), Rad = Rr * 0.92f * FMath::Sqrt(C.Rand(m + 340));
		const float Sz = 250.f + 700.f * C.Rand(m + 380) * C.Rand(m + 381);
		C.B.K.Disc(FSurf::Cloth(SkSRGB(0xC8, 0xC4, 0xB6) * (0.42f + 0.1f * C.Rand(m + 420))), FVector(FMath::Cos(Ang) * Rad, FMath::Sin(Ang) * Rad, 12.f + m * 0.2f), FVector::UpVector, Sz, 4.f);
	}
	for (int32 r = 0; r < 30; ++r)
	{
		const float Ang = 2.f * PI * C.Rand(r + 500), Rad = Rr * (0.15f + 0.8f * C.Rand(r + 540));
		const float Sz = 60.f + 260.f * C.Rand(r + 580) * C.Rand(r + 581);
		C.B.Rock(r, FVector(Sz, Sz * 0.8f, Sz * 0.55f), FVector(FMath::Cos(Ang) * Rad, FMath::Sin(Ang) * Rad, 30.f), FRotator(0.f, 360.f * C.Rand(r + 620), 0.f), SkSRGB(0x7A, 0x75, 0x6C) * 0.55f, Sz > 160.f, 18.f);
	}
	C.B.Box(FVector(0, 0, -30.f), FVector(Rr * 1.05f, Rr * 1.05f, 30.f));
	for (int32 s = 0; s < 36; ++s)
	{
		const float Ang = 2.f * PI * (s + C.Rand(s)) / 36.f;
		const float Z = s < 24 ? 200.f + 9000.f * C.Rand(s + 50) : Low * (0.55f + 0.4f * C.Rand(s + 51));
		const FVector P(FMath::Cos(Ang) * Rr * 0.97f, FMath::Sin(Ang) * Rr * 0.97f, Z);
		if (s < 24)
		{
			// A bracket shelf of fungus, pale with a cyan rim at night.
			C.B.K.Add(FSurf::Cloth(SkSRGB(0xC9, 0xC2, 0xB0) * 0.5f), FVector(260.f, 420.f, 50.f), P - FVector(FMath::Cos(Ang), FMath::Sin(Ang), 0.f) * 120.f, FRotator(0.f, FMath::RadiansToDegrees(Ang), 0.f), EWRLookMesh::Cylinder);
			C.B.N.Add(SkSporeGlow(3.f), FVector(270.f, 430.f, 12.f), P - FVector(FMath::Cos(Ang), FMath::Sin(Ang), 0.f) * 120.f - FVector(0, 0, 26.f), FRotator(0.f, FMath::RadiansToDegrees(Ang), 0.f), EWRLookMesh::Cylinder);
		}
		else
		{
			C.B.K.Add(FSurf::Stone(SkSRGB(0x5E, 0x5A, 0x55) * 0.55f, 0.9f), FVector(200.f, 500.f, 60.f), P - FVector(FMath::Cos(Ang), FMath::Sin(Ang), 0.f) * 90.f, FRotator(0.f, FMath::RadiansToDegrees(Ang), 0.f));
			C.B.K.Add(FSurf::Stone(SkSRGB(0xE8, 0xE2, 0xD8) * 0.6f, 0.9f), FVector(150.f, 400.f, 6.f), P - FVector(FMath::Cos(Ang), FMath::Sin(Ang), 0.f) * 90.f + FVector(0, 0, 33.f), FRotator(0.f, FMath::RadiansToDegrees(Ang), 0.f));   // guano
		}
	}
	// The spore glow from the floor and the column of spores carried up the updraft (fx), seen from the islands.
	C.B.Lamp(FVector(0, 0, 600.f), SkSRGB(0x39, 0xE6, 0xC2), 30000.f, Rr * 3.f);
	C.B.Loop(TEXT("sky.flueSpores"), FVector(0, 0, 400.f));
	C.B.Loop(TEXT("sky.flueSpores"), FVector(0, 0, Low * 0.5f));
	C.B.Loop(TEXT("sky.flueSpores"), FVector(0, 0, Low - 600.f));
}

namespace
{
	/** A cloud with a shape of its own (Tools/art/billows.py): air to walk and fly through, gone as you come near it. */
	void Cloud(AWRSkyScenery* A, const TCHAR* Path, const FVector& At, float Yaw, const FVector& Scale)
	{
		if (A->GetNetMode() == NM_DedicatedServer) return;
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, Path);
		if (!Mesh) return;
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(A);
		M->SetStaticMesh(Mesh);
		M->SetMobility(EComponentMobility::Movable);
		M->SetupAttachment(A->GetRootComponent());
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetGenerateOverlapEvents(false);
		M->SetCanEverAffectNavigation(false);
		M->SetCastShadow(false);
		M->bAffectDistanceFieldLighting = false;
		M->bAffectDynamicIndirectLighting = false;
		M->bReceivesDecals = false;
		M->SetRelativeLocationAndRotation(At, FRotator(0.f, Yaw, 0.f));
		M->SetRelativeScale3D(Scale);
		M->RegisterComponent();
	}
}

void WRSkyParts::Bank(FCtx& C)
{
	// The Undercloud's bank (SKY 2.7): a cloud bank 1.3 km across at 500-600 m that never moves; from outside a white
	// heap of cloud with the ocean showing round it; inside, fog (WRSky's look: vision 25 m). The gap in its top under
	// the Kitefield's lip is the hole the Mistlarks dive into. (12-28: one sculpted bank, 650 m in radius with its gap at
	// (130, 611) m; cloud cards round its rim read from half the island as a ring of white smoke hung in the sky.)
	const FWRSkyIsleData& D = C.D;
	const FVector2D G = D.UnderGap - FVector2D(D.UnderAt);
	const float Yaw = G.IsNearlyZero() ? 0.f : float(FMath::RadiansToDegrees(FMath::Atan2(G.Y, G.X) - FMath::Atan2(611.0, 130.0)));
	const float Wide = D.UnderRadius / 65000.f;
	Cloud(C.A, TEXT("/Game/Art/Gen/SM_CloudBank_A.SM_CloudBank_A"), FVector::ZeroVector, Yaw, FVector(Wide, Wide, (D.UnderTop - D.UnderBottom) / 13000.f));
}

// ================================================================================================ landmarks

namespace WRSkyPartsImpl
{
	// The Paper Titan's mesh measured at 40 m (Tools/art/titan/paper_titan_finish.py: REST, BOX, SPEAR, NECK).
	// Where it meets the ground (x, y, how high that part is over its bottom).
	static const float PtRest[][3] = {
		{ 1405.f, 110.f, 74.f }, { 1074.f, 206.f, 1.f }, { 704.f, 241.f, 1.f }, { 429.f, 1413.f, 7.f }, { -830.f, -19.f, 128.f }, { 362.f, -154.f, 4.f },
		{ 292.f, 1209.f, 1.f }, { 87.f, 852.f, 1.f }, { -45.f, 356.f, 1.f }, { 4.f, 362.f, 1.f }, { 361.f, 1336.f, 1.f }, { -361.f, 517.f, 1.f },
		{ -39.f, 702.f, 1.f }, { 641.f, 255.f, 1.f }, { 408.f, 377.f, 1.f }, { 762.f, -4.f, 220.f }, { 192.f, 109.f, 0.f }, { 353.f, -373.f, 18.f },
		{ 270.f, -366.f, 12.f }, { 178.f, -174.f, 1.f }, { 204.f, 1408.f, 2.f }, { -98.f, 226.f, 0.f }, { -30.f, 1070.f, 6.f }, { -354.f, 751.f, 29.f },
		{ -351.f, 331.f, 29.f }, { -428.f, 1066.f, 204.f }, { -666.f, -94.f, 223.f }, { -789.f, 750.f, 99.f }, { -803.f, 276.f, 107.f }, { -700.f, 1060.f, 220.f },
		{ -770.f, 547.f, 97.f }, { -1052.f, 763.f, 195.f }, { -1052.f, 111.f, 201.f }, { -1055.f, 452.f, 199.f }, { -1097.f, -11.f, 255.f } };
	// Collision boxes (centre, half size).
	static const float PtBoxes[][6] = {
		{ 286.f, -472.f, 150.f, 300.f, 100.f, 150.f }, { -814.f, -272.f, 150.f, 200.f, 100.f, 150.f }, { 286.f, -272.f, 150.f, 300.f, 100.f, 150.f }, { -814.f, -72.f, 150.f, 400.f, 100.f, 150.f },
		{ 486.f, -72.f, 150.f, 500.f, 100.f, 150.f }, { 186.f, 128.f, 150.f, 1400.f, 100.f, 150.f }, { -14.f, 328.f, 150.f, 1200.f, 100.f, 150.f }, { -314.f, 528.f, 150.f, 900.f, 100.f, 150.f },
		{ -414.f, 728.f, 150.f, 800.f, 100.f, 150.f }, { -414.f, 928.f, 150.f, 800.f, 100.f, 150.f }, { -214.f, 1128.f, 150.f, 800.f, 100.f, 150.f }, { 286.f, 1328.f, 150.f, 300.f, 100.f, 150.f },
		{ 286.f, 1528.f, 150.f, 300.f, 100.f, 150.f }, { 286.f, 1728.f, 150.f, 100.f, 100.f, 150.f }, { -614.f, -472.f, 450.f, 200.f, 100.f, 150.f }, { -414.f, -272.f, 450.f, 800.f, 100.f, 150.f },
		{ -514.f, -72.f, 450.f, 900.f, 100.f, 150.f }, { -214.f, 128.f, 450.f, 1200.f, 100.f, 150.f }, { -314.f, 328.f, 450.f, 1100.f, 100.f, 150.f }, { -414.f, 528.f, 450.f, 1000.f, 100.f, 150.f },
		{ -514.f, 728.f, 450.f, 900.f, 100.f, 150.f }, { -514.f, 928.f, 450.f, 900.f, 100.f, 150.f }, { -414.f, 1128.f, 450.f, 800.f, 100.f, 150.f }, { -214.f, 1328.f, 450.f, 600.f, 100.f, 150.f },
		{ -14.f, 1528.f, 450.f, 400.f, 100.f, 150.f }, { 86.f, -672.f, 750.f, 100.f, 100.f, 150.f }, { -214.f, -472.f, 750.f, 600.f, 100.f, 150.f }, { -414.f, -272.f, 750.f, 800.f, 100.f, 150.f },
		{ -514.f, -72.f, 750.f, 900.f, 100.f, 150.f }, { -514.f, 128.f, 750.f, 900.f, 100.f, 150.f }, { -814.f, 328.f, 750.f, 600.f, 100.f, 150.f }, { -814.f, 528.f, 750.f, 600.f, 100.f, 150.f },
		{ -514.f, 728.f, 750.f, 900.f, 100.f, 150.f }, { -514.f, 928.f, 750.f, 900.f, 100.f, 150.f }, { -414.f, 1128.f, 750.f, 800.f, 100.f, 150.f }, { -214.f, 1328.f, 750.f, 600.f, 100.f, 150.f },
		{ -14.f, 1528.f, 750.f, 400.f, 100.f, 150.f }, { 86.f, 1728.f, 750.f, 300.f, 100.f, 150.f }, { 86.f, -672.f, 1050.f, 300.f, 100.f, 150.f }, { -214.f, -472.f, 1050.f, 600.f, 100.f, 150.f },
		{ -214.f, -272.f, 1050.f, 600.f, 100.f, 150.f }, { -414.f, -72.f, 1050.f, 800.f, 100.f, 150.f }, { -614.f, 128.f, 1050.f, 800.f, 100.f, 150.f }, { -914.f, 328.f, 1050.f, 500.f, 100.f, 150.f },
		{ -914.f, 528.f, 1050.f, 500.f, 100.f, 150.f }, { -914.f, 728.f, 1050.f, 500.f, 100.f, 150.f }, { -1014.f, 928.f, 1050.f, 400.f, 100.f, 150.f }, { -114.f, 1128.f, 1050.f, 300.f, 100.f, 150.f },
		{ -14.f, 1328.f, 1050.f, 400.f, 100.f, 150.f }, { -14.f, 1528.f, 1050.f, 400.f, 100.f, 150.f }, { -14.f, 1728.f, 1050.f, 200.f, 100.f, 150.f }, { 86.f, -472.f, 1350.f, 300.f, 100.f, 150.f },
		{ -14.f, -272.f, 1350.f, 400.f, 100.f, 150.f }, { -1014.f, -72.f, 1350.f, 400.f, 100.f, 150.f }, { -14.f, -72.f, 1350.f, 200.f, 100.f, 150.f }, { -914.f, 128.f, 1350.f, 500.f, 100.f, 150.f },
		{ -914.f, 328.f, 1350.f, 500.f, 100.f, 150.f }, { -914.f, 528.f, 1350.f, 500.f, 100.f, 150.f }, { -914.f, 728.f, 1350.f, 500.f, 100.f, 150.f }, { -1014.f, 928.f, 1350.f, 400.f, 100.f, 150.f },
		{ -314.f, 1128.f, 1350.f, 300.f, 100.f, 150.f }, { -214.f, 1328.f, 1350.f, 400.f, 100.f, 150.f }, { -214.f, 1528.f, 1350.f, 200.f, 100.f, 150.f }, { -1014.f, -272.f, 1650.f, 200.f, 100.f, 150.f },
		{ -914.f, -72.f, 1650.f, 500.f, 100.f, 150.f }, { -914.f, 128.f, 1650.f, 500.f, 100.f, 150.f }, { -914.f, 328.f, 1650.f, 500.f, 100.f, 150.f }, { -914.f, 528.f, 1650.f, 500.f, 100.f, 150.f },
		{ -914.f, 728.f, 1650.f, 500.f, 100.f, 150.f }, { -914.f, 928.f, 1650.f, 500.f, 100.f, 150.f }, { -614.f, 1128.f, 1650.f, 600.f, 100.f, 150.f }, { -414.f, 1328.f, 1650.f, 400.f, 100.f, 150.f },
		{ -214.f, -672.f, 1950.f, 200.f, 100.f, 150.f }, { -414.f, -472.f, 1950.f, 400.f, 100.f, 150.f }, { -614.f, -272.f, 1950.f, 600.f, 100.f, 150.f }, { -814.f, -72.f, 1950.f, 600.f, 100.f, 150.f },
		{ -814.f, 128.f, 1950.f, 600.f, 100.f, 150.f }, { -814.f, 328.f, 1950.f, 600.f, 100.f, 150.f }, { -814.f, 528.f, 1950.f, 600.f, 100.f, 150.f }, { -814.f, 728.f, 1950.f, 600.f, 100.f, 150.f },
		{ -814.f, 928.f, 1950.f, 600.f, 100.f, 150.f }, { -714.f, 1128.f, 1950.f, 500.f, 100.f, 150.f }, { -614.f, 1328.f, 1950.f, 400.f, 100.f, 150.f }, { -614.f, 1528.f, 1950.f, 200.f, 100.f, 150.f },
		{ -214.f, -872.f, 2250.f, 200.f, 100.f, 150.f }, { -214.f, -672.f, 2250.f, 200.f, 100.f, 150.f }, { -414.f, -472.f, 2250.f, 400.f, 100.f, 150.f }, { -514.f, -272.f, 2250.f, 500.f, 100.f, 150.f },
		{ -814.f, -72.f, 2250.f, 600.f, 100.f, 150.f }, { -814.f, 128.f, 2250.f, 600.f, 100.f, 150.f }, { 86.f, 128.f, 2250.f, 100.f, 100.f, 150.f }, { -514.f, 328.f, 2250.f, 900.f, 100.f, 150.f },
		{ -414.f, 528.f, 2250.f, 1000.f, 100.f, 150.f }, { -414.f, 728.f, 2250.f, 1000.f, 100.f, 150.f }, { -614.f, 928.f, 2250.f, 800.f, 100.f, 150.f }, { -714.f, 1128.f, 2250.f, 500.f, 100.f, 150.f },
		{ -614.f, 1328.f, 2250.f, 400.f, 100.f, 150.f }, { -714.f, 1528.f, 2250.f, 300.f, 100.f, 150.f }, { -114.f, -872.f, 2550.f, 300.f, 100.f, 150.f }, { -114.f, -672.f, 2550.f, 300.f, 100.f, 150.f },
		{ -214.f, -472.f, 2550.f, 200.f, 100.f, 150.f }, { -614.f, -272.f, 2550.f, 400.f, 100.f, 150.f }, { -714.f, -72.f, 2550.f, 500.f, 100.f, 150.f }, { -514.f, 128.f, 2550.f, 700.f, 100.f, 150.f },
		{ -414.f, 328.f, 2550.f, 1000.f, 100.f, 150.f }, { -414.f, 528.f, 2550.f, 1000.f, 100.f, 150.f }, { -414.f, 728.f, 2550.f, 1000.f, 100.f, 150.f }, { -514.f, 928.f, 2550.f, 700.f, 100.f, 150.f },
		{ -814.f, 1128.f, 2550.f, 400.f, 100.f, 150.f }, { -714.f, 1328.f, 2550.f, 300.f, 100.f, 150.f }, { -214.f, -1072.f, 2850.f, 200.f, 100.f, 150.f }, { -114.f, -872.f, 2850.f, 300.f, 100.f, 150.f },
		{ -114.f, -672.f, 2850.f, 300.f, 100.f, 150.f }, { 786.f, -472.f, 2850.f, 200.f, 100.f, 150.f }, { 986.f, -272.f, 2850.f, 200.f, 100.f, 150.f }, { -714.f, -72.f, 2850.f, 100.f, 100.f, 150.f },
		{ 1086.f, -72.f, 2850.f, 300.f, 100.f, 150.f }, { -214.f, 128.f, 2850.f, 800.f, 100.f, 150.f }, { 1086.f, 128.f, 2850.f, 300.f, 100.f, 150.f }, { 286.f, 328.f, 2850.f, 1300.f, 100.f, 150.f },
		{ 286.f, 528.f, 2850.f, 1300.f, 100.f, 150.f }, { 286.f, 728.f, 2850.f, 1300.f, 100.f, 150.f }, { -214.f, 928.f, 2850.f, 800.f, 100.f, 150.f }, { 1086.f, 928.f, 2850.f, 300.f, 100.f, 150.f },
		{ 1086.f, 1128.f, 2850.f, 300.f, 100.f, 150.f }, { 986.f, 1328.f, 2850.f, 200.f, 100.f, 150.f }, { 886.f, 1528.f, 2850.f, 300.f, 100.f, 150.f }, { -14.f, -1072.f, 3150.f, 200.f, 100.f, 150.f },
		{ -14.f, -872.f, 3150.f, 200.f, 100.f, 150.f }, { 286.f, -672.f, 3150.f, 500.f, 100.f, 150.f }, { 386.f, -472.f, 3150.f, 800.f, 100.f, 150.f }, { 286.f, -272.f, 3150.f, 900.f, 100.f, 150.f },
		{ 286.f, -72.f, 3150.f, 1100.f, 100.f, 150.f }, { 286.f, 128.f, 3150.f, 1100.f, 100.f, 150.f }, { 286.f, 328.f, 3150.f, 1100.f, 100.f, 150.f }, { 286.f, 528.f, 3150.f, 1100.f, 100.f, 150.f },
		{ 286.f, 728.f, 3150.f, 1100.f, 100.f, 150.f }, { 286.f, 928.f, 3150.f, 1100.f, 100.f, 150.f }, { 286.f, 1128.f, 3150.f, 1100.f, 100.f, 150.f }, { 186.f, 1328.f, 3150.f, 1000.f, 100.f, 150.f },
		{ 386.f, 1528.f, 3150.f, 800.f, 100.f, 150.f }, { 286.f, 1728.f, 3150.f, 500.f, 100.f, 150.f }, { 386.f, -1672.f, 3450.f, 200.f, 100.f, 150.f }, { 286.f, -1472.f, 3450.f, 300.f, 100.f, 150.f },
		{ 186.f, -1272.f, 3450.f, 400.f, 100.f, 150.f }, { 86.f, -1072.f, 3450.f, 300.f, 100.f, 150.f }, { 86.f, -872.f, 3450.f, 300.f, 100.f, 150.f }, { 186.f, -472.f, 3450.f, 600.f, 100.f, 150.f },
		{ 186.f, -272.f, 3450.f, 800.f, 100.f, 150.f }, { 186.f, -72.f, 3450.f, 1000.f, 100.f, 150.f }, { 186.f, 128.f, 3450.f, 1000.f, 100.f, 150.f }, { 186.f, 328.f, 3450.f, 1000.f, 100.f, 150.f },
		{ 86.f, 528.f, 3450.f, 1100.f, 100.f, 150.f }, { 86.f, 728.f, 3450.f, 1100.f, 100.f, 150.f }, { 186.f, 928.f, 3450.f, 1000.f, 100.f, 150.f }, { 186.f, 1128.f, 3450.f, 1000.f, 100.f, 150.f },
		{ 186.f, 1328.f, 3450.f, 800.f, 100.f, 150.f }, { 286.f, 1528.f, 3450.f, 700.f, 100.f, 150.f }, { 386.f, -1672.f, 3750.f, 200.f, 100.f, 150.f }, { 186.f, -1472.f, 3750.f, 400.f, 100.f, 150.f },
		{ 186.f, -1272.f, 3750.f, 400.f, 100.f, 150.f }, { 86.f, -1072.f, 3750.f, 300.f, 100.f, 150.f }, { 286.f, -272.f, 3750.f, 500.f, 100.f, 150.f }, { 286.f, -72.f, 3750.f, 700.f, 100.f, 150.f },
		{ 286.f, 128.f, 3750.f, 700.f, 100.f, 150.f }, { 286.f, 328.f, 3750.f, 900.f, 100.f, 150.f }, { 286.f, 528.f, 3750.f, 900.f, 100.f, 150.f }, { 286.f, 728.f, 3750.f, 900.f, 100.f, 150.f },
		{ 286.f, 928.f, 3750.f, 700.f, 100.f, 150.f }, { 286.f, 1128.f, 3750.f, 700.f, 100.f, 150.f }, { 286.f, 1328.f, 3750.f, 500.f, 100.f, 150.f }, { 486.f, -72.f, 3950.f, 100.f, 100.f, 50.f },
		{ 386.f, 128.f, 3950.f, 400.f, 100.f, 50.f }, { 386.f, 328.f, 3950.f, 400.f, 100.f, 50.f }, { 286.f, 528.f, 3950.f, 500.f, 100.f, 50.f }, { 386.f, 728.f, 3950.f, 400.f, 100.f, 50.f },
		{ 386.f, 928.f, 3950.f, 400.f, 100.f, 50.f }, { 386.f, 1128.f, 3950.f, 200.f, 100.f, 50.f } };
	// Spears: where each went in, and the outward normal there.
	static const float PtSpears[][6] = {
		{ -1128.f, 1020.f, 2089.f, -0.53f, 0.84f, -0.15f }, { 344.f, 680.f, 2438.f, 0.02f, 1.f, -0.1f }, { -17.f, -737.f, 2959.f, -0.08f, 0.94f, 0.34f },
		{ -1290.f, -42.f, 1734.f, -0.68f, -0.72f, -0.12f }, { -551.f, 1469.f, 2102.f, 0.15f, 0.96f, -0.24f }, { -186.f, -283.f, 2084.f, -0.94f, 0.23f, -0.24f } };
	// The kite line round its neck: 16 points hugging the body under the cap.
	static const float PtNeck[4] = { -204.f, 303.f, 2725.f, 826.f };
	static const float PtRing[][3] = {
		{ -1049.f, 825.f, 2725.f }, { -1045.f, 465.f, 2725.f }, { -1026.f, 103.f, 2725.f }, { -835.f, -207.f, 2725.f }, { -623.f, -505.f, 2725.f }, { -413.f, -797.f, 2725.f },
		{ -148.f, -1010.f, 2725.f }, { 73.f, -764.f, 2725.f }, { 185.f, -423.f, 2725.f }, { 298.f, -75.f, 2725.f }, { 404.f, 275.f, 2725.f }, { 453.f, 625.f, 2725.f },
		{ 213.f, 858.f, 2725.f }, { -139.f, 950.f, 2725.f }, { -492.f, 1037.f, 2725.f }, { -843.f, 1090.f, 2725.f } };

	void PaperTitanMesh(WRSkyParts::FCtx& C, UStaticMesh* Mesh)
	{
		AWRSkyScenery* A = C.A;
		const FBox Mb = Mesh->GetBoundingBox();
		const float Sc = WRTune(TEXT("skyWorld.paperTitan.height"), 4000.f) / FMath::Max(1.f, float(Mb.Max.Z - Mb.Min.Z));
		const float K = Sc * float(Mb.Max.Z - Mb.Min.Z) / 4000.f;   // the tables are at 40 m
		// It goes down until the lowest of its resting points is a metre under the ground, so on the crown's slope the
		// uphill side sinks deeper and no knee floats.
		float Base = TNumericLimits<float>::Max();
		for (const auto& R : PtRest) Base = FMath::Min(Base, C.G(R[0] * K, R[1] * K) - R[2] * K);
		const FVector Org(0.f, 0.f, Base - 100.f);
		if (A->GetNetMode() != NM_DedicatedServer)
		{
			UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(A);
			M->SetStaticMesh(Mesh);
			M->SetupAttachment(A->GetRootComponent());
			M->SetRelativeScale3D(FVector(Sc));
			M->SetRelativeLocation(Org - FVector(float(Mb.GetCenter().X), float(Mb.GetCenter().Y), float(Mb.Min.Z)) * Sc);
			M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			M->SetCanEverAffectNavigation(false);
			M->RegisterComponent();
		}
		// Collision: its body in 3 m slabs, each slab's cross-section in 2 m boxes (you can climb its knee and its arm, not
		// walk into it).
		for (const auto& B : PtBoxes) C.B.Box(Org + FVector(B[0], B[1], B[2]) * K, FVector(B[3], B[4], B[5]) * K);
		// Kitewright spears in its back and flanks: cedar shafts thrown from the islands round, their butts standing out with
		// a rag of cloth, their bronze blades gone in.
		for (int32 s = 0; s < int32(UE_ARRAY_COUNT(PtSpears)); ++s)
		{
			const FVector In = Org + FVector(PtSpears[s][0], PtSpears[s][1], PtSpears[s][2]) * K;
			const FVector Nout = FVector(PtSpears[s][3], PtSpears[s][4], PtSpears[s][5]).GetSafeNormal();
			// thrown from below and to the side: the shaft leans out and down from where it went in
			const FVector Dir = (Nout + FVector(0.f, (s % 2 ? 0.35f : -0.35f), -0.3f)).GetSafeNormal();
			C.B.K.Rod(SkCedar(0.7f), In - Dir * 260.f, In + Dir * 1100.f, 14.f);
			C.B.K.Add(SkCloth(s, 0.6f), FVector(4.f, 40.f, 90.f), In + Dir * 1040.f - FVector(0, 0, 50.f), Dir.Rotation());
		}
		// The broken kite line round its neck, trailing off the island's lip.
		// (it hugs the body, each point 25 cm out from its surface in that bearing, sagging a little between; PtNeck is the
		// slab's middle and spread, kept with the tables)
		TArray<FVector> Ring;
		const int32 Nring = int32(UE_ARRAY_COUNT(PtRing));
		int32 Side = 0;
		for (int32 k = 0; k <= Nring; ++k)
		{
			const float* R = PtRing[k % Nring];
			Ring.Add(Org + FVector(R[0], R[1], R[2] - 30.f * (k % 2)) * K);
			if (R[1] > PtRing[Side][1]) Side = k % Nring;
		}
		(void)PtNeck;
		C.B.M.Tube(Ring, 4.f, 6, SkRopeC(), 0.95f);
		const FVector From = Ring[Side];
		C.B.Line(From, From + FVector(2700.f, 2600.f, -From.Z - 1500.f), 3.f, 300.f, SkRopeC(), 14);
		// Spore glow at its roots (faint, cyan).
		C.B.Loop(TEXT("sky.sporeDrift"), FVector(0, 0, Org.Z + 200.f), FRotator::ZeroRotator, 1.5f);
		C.B.Lamp(FVector(100, 0, Org.Z + 250.f), SkSRGB(0x39, 0xE6, 0xC2), 2500.f, 1800.f);
	}
}

void WRSkyParts::PaperTitan(FCtx& C)
{
	// L4 / H15 (world-map SPEC): the Deepfarmers' mushroom titan, 40 m tall, kneeling on the highest island, dried by the
	// wind to grey paper; Kitewright spears through it; a broken kite line round its neck; its gill-ribs catch the moon;
	// a faint spore glow at its roots. Built facing +X (the actor's yaw).
	// (12-06: built from limbs and a lathed cap it read as a grey robot with a lampshade. A concept of a kneeling mushroom
	// giant of grey paper made 3D by the art pipeline (Tools/art: concept_batch batch_paper_titan.json, build3d_batch) and
	// finished in Blender (Tools/art/titan/paper_titan_finish.py): turned to face +X, its texture wind-dried grey paper,
	// and (Raven's list, 12-06) the arm that reached down to the ground ahead of its knee swung up past the cap's rim to
	// reach for the sky, as the design has it (--raise-arm: no concept drew it).
	// Every number below was measured off that mesh at 40 m in its own frame (+X the way it faces, its bottom at 0, centred
	// over the origin). The limbs further down are the fallback when the mesh is missing.)
	if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Props/PaperTitan/paper_titan/StaticMeshes/paper_titan.paper_titan")))
	{
		WRSkyPartsImpl::PaperTitanMesh(C, Mesh);
		return;
	}
	const FLinearColor PaperC = SkSRGB(0xB9, 0xB9, 0xAE) * 0.55f, Dark = SkSRGB(0x8A, 0x8A, 0x80) * 0.5f;
	const float Kneel = C.G(0, 0);
	const FVector Hip(0, 0, Kneel + 900.f);
	// Legs: a thigh down to a knee on the ground forward, a shin back; the other leg folded under.
	C.B.Limb(Hip + FVector(0, 350, 0), FVector(600.f, 380.f, Kneel + 120.f), 260.f, 200.f, PaperC, 12);
	C.B.Limb(FVector(600.f, 380.f, Kneel + 120.f), FVector(-200.f, 420.f, Kneel + 60.f), 200.f, 140.f, PaperC, 12);
	C.B.Limb(Hip - FVector(0, 350, 0), FVector(-300.f, -420.f, Kneel + 80.f), 260.f, 180.f, PaperC, 12);
	// The stalk-body, bent forward over the knee, ringed with a torn annulus.
	TArray<FVector> Spine = { Hip, Hip + FVector(150, 0, 900), Hip + FVector(450, 0, 1800), Hip + FVector(800, 0, 2500) };
	C.B.Root(Spine, 520.f, 380.f, PaperC, 14);
	C.B.M.Lathe(Hip + FVector(300, 0, 1400) - FVector(0, 0, 60.f), FVector(0.25f, 0, 1).GetSafeNormal(), 120.f, { FVector(0, 470, 470), FVector(0.5f, 640, 640), FVector(1, 470, 470) }, 18, Dark, 0.9f);
	// Arms: one hanging to the ground, one reaching up to the sky (the last thing it did).
	const FVector Shoulder = Hip + FVector(700, 0, 2200);
	C.B.Root({ Shoulder + FVector(0, 420, 0), Shoulder + FVector(500, 900, -900), Shoulder + FVector(900, 1000, -2000) }, 170.f, 90.f, PaperC, 10);
	C.B.Root({ Shoulder - FVector(0, 420, 0), Shoulder + FVector(200, -900, 800), Shoulder + FVector(500, -1100, 1700) }, 170.f, 80.f, PaperC, 10);
	// The cap: a 22 m paper dome tipped forward, gill-ribs under it in two hundred thin sheets.
	const FVector CapC = Hip + FVector(1000, 0, 2900);
	C.B.M.Lathe(CapC - FVector(0, 0, 200.f), FVector(0.3f, 0, 1).GetSafeNormal(), 900.f, { FVector(0, 1100, 1100), FVector(0.15f, 1150, 1150), FVector(0.45f, 1000, 1000), FVector(0.8f, 600, 600), FVector(1, 80, 80) }, 24, PaperC, 0.95f);
	for (int32 g = 0; g < 72; ++g)
	{
		const float Ang = 2.f * PI * g / 72.f;
		const FVector Dir(FMath::Cos(Ang), FMath::Sin(Ang), 0.f);
		C.B.K.Add(FSurf::Cloth(SkSRGB(0xC9, 0xC6, 0xBA) * 0.5f), FVector(1000.f, 3.f, 180.f), CapC + Dir * 560.f - FVector(0, 0, 260.f), FRotator(-8.f, FMath::RadiansToDegrees(Ang), 0.f));
	}
	// Kitewright spears through it: six long cedar shafts with bronze blades, at the angles they were thrown.
	for (int32 s = 0; s < 6; ++s)
	{
		const FVector In = Hip + FVector(200.f + 150.f * s, (s % 2 ? 1 : -1) * 150.f, 600.f + 280.f * s);
		const FVector Dir = FVector(-0.4f + 0.15f * s, (s % 2 ? -1.f : 1.f) * 0.6f, -0.35f + 0.1f * (s % 3)).GetSafeNormal();
		C.B.K.Rod(SkCedar(0.7f), In - Dir * 1100.f, In + Dir * 700.f, 14.f);
		C.B.K.Spike(SkBronze(), In + Dir * 700.f, Dir, 26.f, 90.f);
		C.B.K.Add(SkCloth(s, 0.6f), FVector(4.f, 40.f, 90.f), In - Dir * 1050.f, Dir.Rotation());
	}
	// The broken kite line round its neck, trailing off the island's lip.
	TArray<FVector> Neck;
	for (int32 k = 0; k <= 12; ++k) { const float Ang = 2.f * PI * k / 12.f; Neck.Add(Hip + FVector(800, 0, 2550) + FVector(FMath::Cos(Ang) * 420.f, FMath::Sin(Ang) * 420.f, 30.f * FMath::Sin(Ang * 2.f))); }
	C.B.M.Tube(Neck, 4.f, 6, SkRopeC(), 0.95f);
	C.B.Line(Hip + FVector(800, 420, 2550), Hip + FVector(3500, 2600, -1500), 3.f, 300.f, SkRopeC(), 14);
	// Collision: the body, the knee and the cap's rim (you can climb onto its knee).
	C.B.SegBox(Hip, Hip + FVector(800, 0, 2500), 450.f, 450.f);
	C.B.SegBox(Hip + FVector(0, 380, 0), FVector(600.f, 380.f, Kneel + 120.f), 200.f, 200.f);
	C.B.Box(CapC + FVector(0, 0, 200.f), FVector(1000.f, 1000.f, 300.f));
	// Spore glow at its roots (faint, cyan), moon on the gills.
	C.B.Loop(TEXT("sky.sporeDrift"), FVector(0, 0, Kneel + 100.f), FRotator::ZeroRotator, 1.5f);
	C.B.Lamp(FVector(100, 0, Kneel + 150.f), SkSRGB(0x39, 0xE6, 0xC2), 2500.f, 1800.f);
}

void WRSkyParts::GreatKite(FCtx& C)
{
	// L5: a 60 m Kitewright kite of faded red, yellow, green and blue on a chain-and-silk line, still flying, tethered to
	// the anchor drum at the Titan's feet. It always streams downwind: the world's weathervane (WRSkyScenery::Tick turns
	// it). Its line is a 300 m catenary with 12 lanterns. The anchor drum (H15) is a bronze-bound cedar drum on a stone
	// plinth, the line wound round it.
	AWRSkyScenery* A = C.A;
	const FVector Drum = C.At(0, 0);
	C.B.K.Add(SkTempleWhite(0.85f), FVector(500.f, 500.f, 120.f), Drum + FVector(0, 0, 60.f), FRotator::ZeroRotator);
	C.B.K.Add(SkCedar(0.9f), FVector(260.f, 260.f, 320.f), Drum + FVector(0, 0, 300.f), FRotator(90.f, 0.f, 0.f), EWRLookMesh::Cylinder);
	for (int32 b = -1; b <= 1; ++b) C.B.K.Disc(SkBronze(), Drum + FVector(0, b * 140.f, 300.f), FVector(0, 1, 0), 285.f, 14.f);
	for (int32 r = 0; r < 6; ++r) C.B.K.Disc(FSurf::Cloth(SkSRGB(0xC9, 0xB8, 0x90) * 0.5f), Drum + FVector(0, -100.f + r * 40.f, 300.f), FVector(0, 1, 0), 270.f, 30.f);
	C.B.Box(Drum + FVector(0, 0, 220.f), FVector(250.f, 250.f, 220.f));
	A->Swing = Pivot(A, Drum + FVector(0, 0, 420.f));
	A->SetActorTickEnabled(true);
	const float Out = WRTune(TEXT("skyWorld.greatKite.out"), 22000.f), Up = WRTune(TEXT("skyWorld.greatKite.up"), 14000.f);
	// The kite in its own frame: a 60 m hexagon (a corner straight down, where the tail hangs), its face toward the line
	// (-X, tilted back 55 degrees). (12-06: twelve overlapping boards round three spars, seen from the islands its back was
	// a black octagon against the sky: now six silk panels in the Kitewrights' faded red, yellow, green and blue, each a
	// triangle from the hub to the rim, a rim cord of cedar, a white eye at the hub, a bridle, and by day the sun through
	// the silk (it glows its colour from behind as well as in front).)
	const FVector KiteAt(Out, 0, Up);
	const FRotator Face(55.f, 0.f, 0.f);
	const FVector Up2 = Face.RotateVector(FVector(0, 0, 1)), Side(0, 1, 0);
	const FVector Nrm = FVector::CrossProduct(Side, Up2).GetSafeNormal();   // out of the face, downwind
	const float R = 3000.f, Apo = R * FMath::Cos(PI / 6.f);
	const auto Corner = [&](int32 k) { const float Ang = PI / 6.f + k * PI / 3.f; return KiteAt + (Side * FMath::Cos(Ang) + Up2 * FMath::Sin(Ang)) * R; };
	const int32 Colours[6] = { 2, 4, 3, 0, 2, 4 };
	const auto Silk = [&](WRLookKit::FKit& K, float Glow)
	{
		for (int32 k = 0; k < 6; ++k)
		{
			const FVector C0 = Corner(k), C1 = Corner(k + 1);
			const FVector Edge = (C1 - C0).GetSafeNormal();
			const FVector Bis = ((C0 + C1) * 0.5f - KiteAt).GetSafeNormal();
			FSurf S = SkCloth(Colours[k], 0.8f);
			S.Glow = Glow;
			// The triangle in seven strips across it, each as long as the triangle is wide there (a hair of overlap).
			const int32 Strips = 7;
			for (int32 s = 0; s < Strips; ++s)
			{
				const float T0 = float(s) / Strips, T1 = float(s + 1) / Strips, Tm = (T0 + T1) * 0.5f;
				// a slight billow: the silk bellies back from the spars toward the middle of each panel
				const float Belly = 220.f * FMath::Sin(PI * Tm) * (0.6f + 0.4f * FMath::Sin(PI * Tm));
				K.Add(S, FVector(5.f, Tm * R * 1.02f + 30.f, (T1 - T0) * Apo + 12.f), KiteAt + Bis * (Tm * Apo) + Nrm * Belly, FRotationMatrix::MakeFromXY(Nrm, Edge).Rotator());
			}
		}
		// The eye at the hub: a white disc in a dark ring (the Kitewrights' mark).
		FSurf Eye = SkCloth(1, 0.9f);
		Eye.Glow = Glow;
		K.Disc(SkCloth(3, 0.35f), KiteAt - Nrm * 8.f, Nrm, 1300.f, 4.f);
		K.Disc(Eye, KiteAt - Nrm * 14.f, Nrm, 900.f, 4.f);
	};
	SpawnUnder(A, A->Swing, [&](WRLookKit::FKit& K)
	{
		// The bridle: four lines from the hub and three corners to a ring 18 m in front of the face, the line from there.
		const FVector Ring = KiteAt - Nrm * 1800.f;
		K.Rod(SkRope(), Ring, KiteAt, 5.f);
		for (int32 k = 0; k < 6; k += 2) K.Rod(SkRope(), Ring, Corner(k), 4.f);
		K.Add(SkBronze(), FVector(40.f, 40.f, 10.f), Ring, FRotationMatrix::MakeFromZ(Nrm).Rotator(), EWRLookMesh::Cylinder);
		// The line: chain near the drum, silk beyond, a catenary out (+X downwind) and up to the bridle; 12 lanterns.
		for (int32 s = 0; s < 60; ++s)
		{
			const float T0 = s / 60.f, T1 = (s + 1) / 60.f;
			const FVector P0 = FMath::Lerp(FVector::ZeroVector, Ring, T0) - FVector(0, 0, 4.f * 2600.f * T0 * (1.f - T0));
			const FVector P1 = FMath::Lerp(FVector::ZeroVector, Ring, T1) - FVector(0, 0, 4.f * 2600.f * T1 * (1.f - T1));
			K.Rod(s < 6 ? SkChainIron() : SkRope(), P0, P1, s < 6 ? 9.f : 4.f);
			if (s % 5 == 2) K.Add(SkLampGlow(4.f), FVector(24.f, 24.f, 36.f), P0 - FVector(0, 0, 30.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		}
		// The frame: three cedar spars corner to corner through the hub, a cedar rim round the six corners.
		for (int32 k = 0; k < 3; ++k) K.Rod(SkCedar(0.8f), Corner(k), Corner(k + 3), 30.f);
		for (int32 k = 0; k < 6; ++k) K.Rod(SkCedar(0.7f), Corner(k), Corner(k + 1), 16.f);
		// The tail off the bottom corner: a rope streaming downwind with knotted bows of the five cloths along it.
		const FVector Tail0 = Corner(4);
		FVector Prev = Tail0;
		for (int32 t = 1; t <= 22; ++t)
		{
			const FVector P = Tail0 + FVector(520.f * t, 90.f * FMath::Sin(t * 0.7f), -160.f * t + 70.f * FMath::Sin(t * 0.9f));
			K.Rod(SkRope(), Prev, P, 3.f);
			K.Add(SkCloth(t, 0.85f), FVector(3.f, 240.f, 110.f), P, FRotator(0.f, 0.f, 30.f * FMath::Sin(t * 1.3f)));
			Prev = P;
		}
	});
	// The silk: by day lit through from behind (its colour glowing on the shaded side too), by night plain cloth.
	A->DayRoot = Pivot(A, FVector::ZeroVector);
	A->DayRoot->AttachToComponent(A->Swing, FAttachmentTransformRules::KeepRelativeTransform);
	A->DayRootNight = Pivot(A, FVector::ZeroVector);
	A->DayRootNight->AttachToComponent(A->Swing, FAttachmentTransformRules::KeepRelativeTransform);
	const float SilkGlow = WRTune(TEXT("skyWorld.greatKite.silkGlow"), 0.45f);
	SpawnUnder(A, A->DayRoot, [&](WRLookKit::FKit& K) { Silk(K, SilkGlow); });
	SpawnUnder(A, A->DayRootNight, [&](WRLookKit::FKit& K) { Silk(K, 0.f); });
	if (A->DayRootNight) A->DayRootNight->SetVisibility(false, true);
}

void WRSkyParts::RingSky(FCtx& C)
{
	// L1's sky: the spore glow rising up the Flue's column at night. (It had a lens of cloud over it, a sculpted mesh: from
	// half the island it was a flat white saucer among the sky's own soft clouds, 12-28.) (The platforms, chains, wind-stones and braziers are the arena's: WRSkyBosses.)
	C.B.Loop(TEXT("sky.flueSpores"), FVector(0, 0, -2000.f), FRotator::ZeroRotator, 2.f);
	C.B.Lamp(FVector(0, 0, -1500.f), SkSRGB(0x39, 0xE6, 0xC2), 12000.f, 9000.f);
}

void WRSkyParts::ChainCliffs(FCtx& C)
{
	// L6's head (the Chain Cliffs, world-map SPEC): where the Windward Cliffs meet the Blowhole Shelf, the Kitewrights'
	// old anchor stones stand on the lip with the snapped ends of earlier lift chains running down the cliff face into the
	// surf; a cairn and a brazier the lift-keepers lit. The three working lifts are AWRSkyLift.
	// (A map file has no cliff here: the anchors stand on the open ground under the Lift Steps, their snapped chains run
	// out along the ground toward the island they held, the nearest.)
	FVector Toward(1.f, 0.f, 0.f);
	if (C.D.bMapFile)
	{
		if (const FWRSkyIsleData::FIsland* Held = C.D.NearestIsland(C.A->GetActorLocation()))
		{
			const FVector To = C.A->GetActorTransform().InverseTransformVector(Held->Centre - C.A->GetActorLocation()).GetSafeNormal2D();
			if (!To.IsNearlyZero()) Toward = To;
		}
	}
	for (int32 a = 0; a < 3; ++a)
	{
		const FVector P = C.At(-300.f + a * 300.f, -200.f + a * 120.f);
		C.B.K.Add(SkCliffGranite(0.9f), FVector(160.f, 160.f, 220.f), P + FVector(0, 0, 100.f), FRotator(0.f, a * 25.f, 0.f));
		C.B.Box(P + FVector(0, 0, 100.f), FVector(80.f, 80.f, 110.f), FRotator(0.f, a * 25.f, 0.f));
		C.B.K.Disc(SkRustIron(), P + FVector(85.f, 0, 170.f), FVector(1, 0, 0), 40.f, 10.f);
		if (C.D.bMapFile)
		{
			const FVector Side(-Toward.Y, Toward.X, 0.f);
			const FVector Mid = P + Toward * 1800.f, End = Mid + Toward * 1600.f + Side * (a * 150.f);
			C.B.Line(P + FVector(90.f, 0, 170.f), FVector(Mid.X, Mid.Y, C.G(Mid.X, Mid.Y) + 20.f), 6.f, 30.f, SkChainC(), 10);
			C.B.Line(FVector(Mid.X, Mid.Y, C.G(Mid.X, Mid.Y) + 20.f), FVector(End.X, End.Y, C.G(End.X, End.Y) + 15.f), 6.f, 10.f, SkChainC(), 14);
			continue;
		}
		// The chain over the lip and down the face (east, +X), lying on the rock.
		const FVector Lip = P + FVector(1800.f, 0, 0);
		C.B.Line(P + FVector(90.f, 0, 170.f), FVector(Lip.X, Lip.Y, C.G(Lip.X, Lip.Y) + 20.f), 6.f, 30.f, SkChainC(), 10);
		C.B.Line(FVector(Lip.X, Lip.Y, C.G(Lip.X, Lip.Y) + 20.f), Lip + FVector(1600.f, a * 150.f, -9000.f), 6.f, 200.f, SkChainC(), 14);
	}
	SkWindPole(C.B, C.At(200.f, 300.f), 3, true);
	AddStreamer(C.A, C.At(200.f, 300.f, 455.f), 3);
	SkBrazier(C.B, C.At(-200.f, 400.f), 3600.f);
}
