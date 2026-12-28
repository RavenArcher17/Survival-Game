// Every island's dressing (SKY 2.4 decoration rule, build 2.4; look round 12-03 "the tops are flat green discs with a
// couple of low-poly trees"): cloudpines in groves and alone leaning downwind, scrub along the lips and the terraces'
// banks, outcrops and boulders of the zone's rock lichened and half sunk (tors on the rock islands, scree round them),
// dry-stone walls along a terraced top's risers, kerbs along a garden's beds, a temple's court paved in white slabs,
// reeds round a lagoon's and a pool's water, wind-poles round the lip, levistone glints in the rim. What grows where is the
// top's model (WRSkyTop): nothing on its paths, in its water or its beds (but the odd weed). The grass and flowers are
// grown near the view (WRSkyCover). Everything is instanced; only trunks and the big rocks collide (every machine alike).

#include "WRSkySceneryParts.h"
#include "WRSkyWorld.h"
#include "WRSkyTop.h"
#include "WRTreeKit.h"
#include "WRTuning.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/Package.h"

using namespace WRSkyLook;

namespace WRSkyDecorImpl
{
	UStaticMesh* Load(const FString& Path) { return LoadObject<UStaticMesh>(nullptr, *Path); }
	FString Prop(const TCHAR* Folder, const TCHAR* Name) { return FString::Printf(TEXT("/Game/Props/%s/%s/StaticMeshes/%s.%s"), Folder, Name, Name, Name); }

	/** The island's instanced parts, one per mesh (and per look): a solid one is built on every machine (the server's
	 *  collision), a look-only one on clients. */
	struct FParts
	{
		AWRSkyScenery* A = nullptr;
		bool bServer = false;
		TMap<TPair<UStaticMesh*, UMaterialInterface*>, UHierarchicalInstancedStaticMeshComponent*> Look, Solid;
		UHierarchicalInstancedStaticMeshComponent* Get(UStaticMesh* M, bool bSolid, float Cull, bool bShadow, UMaterialInterface* Mat = nullptr)
		{
			if (!M || (bServer && !bSolid)) return nullptr;
			UHierarchicalInstancedStaticMeshComponent*& H = (bSolid ? Solid : Look).FindOrAdd(TPair<UStaticMesh*, UMaterialInterface*>(M, Mat));
			if (H) return H;
			H = NewObject<UHierarchicalInstancedStaticMeshComponent>(A);
			H->SetStaticMesh(M);
			if (Mat && !bServer) for (int32 s = 0; s < M->GetStaticMaterials().Num(); ++s) H->SetMaterial(s, Mat);
			H->SetupAttachment(A->GetRootComponent());
			if (bSolid)
			{
				H->SetCollisionProfileName(TEXT("BlockAll"));
				H->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			}
			else
			{
				H->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
			H->SetCanEverAffectNavigation(false);
			H->SetCastShadow(bShadow);
			H->SetCullDistances(0, int32(Cull));
			H->RegisterComponent();
			return H;
		}
		/** A mesh fitted to Size (cm, all three axes; zero: Height only), its bottom at Base sunk Sink cm, turned Rot. */
		void Fit(UStaticMesh* M, const FVector& Base, const FRotator& Rot, const FVector& Size, float Height, float Sink, bool bSolid, float Cull, bool bShadow, UMaterialInterface* Mat = nullptr)
		{
			UHierarchicalInstancedStaticMeshComponent* H = Get(M, bSolid, Cull, bShadow, Mat);
			if (!H) return;
			const FBox B = M->GetBoundingBox();
			const FVector Ext = B.GetSize().ComponentMax(FVector(1.f));
			const FVector Sc = Size.IsNearlyZero() ? FVector(Height / Ext.Z) : Size / Ext;
			const FVector Off(-B.GetCenter().X * Sc.X, -B.GetCenter().Y * Sc.Y, -B.Min.Z * Sc.Z - Sink);
			H->AddInstance(FTransform(Rot, Base + Rot.RotateVector(Off), Sc));
		}
	};

	/** A zone's rock as M_Rock draws it (its texture is about 0.03 of its tint): the Lift Steps' grey granite, the gardens'
	 *  warm limestone, the bridges' pale granite, the shrines' white, the Undercloud's wet grey; lichen on all of it. */
	void RockLook(TCHAR Zone, FLinearColor& OutTint, float& OutLichen)
	{
		switch (Zone)
		{
		case '2': OutTint = FLinearColor(6.2f, 6.f, 5.5f); OutLichen = 0.15f; break;
		case '3': OutTint = FLinearColor(4.6f, 4.55f, 4.5f); OutLichen = 0.35f; break;
		case '4': OutTint = FLinearColor(7.f, 6.9f, 6.6f); OutLichen = 0.1f; break;
		case '5': OutTint = FLinearColor(2.2f, 2.3f, 2.4f); OutLichen = 0.45f; break;
		default: OutTint = FLinearColor(4.f, 4.02f, 4.1f); OutLichen = 0.22f; break;
		}
	}
}

void WRSkyParts::Decorate(FCtx& C)
{
	using namespace WRSkyDecorImpl;
	if (!C.I) return;
	const FWRSkyIsleData::FIsland& I = *C.I;
	AWRSkyScenery* A = C.A;
	const bool bServer = A->GetNetMode() == NM_DedicatedServer;
	UWRSkyWorld* SkyW = UWRSkyWorld::Get(A);
	// Nothing within 15 m of a site, a kit place, a bridge's end or a lift (the trees and rocks; less for scrub).
	TArray<FVector2D> Keep;
	for (const FWRSkyIsleData::FSite& S : C.D.Sites) if (S.Island == I.Id) Keep.Add(FVector2D(C.L(S.At)));
	for (const FWRSkyIsleData::FSite& S : C.D.Kit) if (S.Island == I.Id) Keep.Add(FVector2D(C.L(S.At)));
	for (const FWRSkyIsleData::FBridge& Br : C.D.Bridges)
	{
		if (Br.From == I.Id) Keep.Add(FVector2D(C.L(Br.A)));
		if (Br.To == I.Id) Keep.Add(FVector2D(C.L(Br.B)));
	}
	for (const FWRSkyIsleData::FLift& Lf : C.D.Lifts) if (Lf.Island == I.Id) Keep.Add(FVector2D(C.L(FVector(Lf.Foot.X, Lf.Foot.Y, 0.f))));
	// (a gangway lift's landing on the top: kept clear for the gangway's end)
	for (const FWRSkyIsleData::FLift& Lf : C.D.Lifts) if (Lf.Island == I.Id && Lf.bLip) Keep.Add(FVector2D(C.L(FVector(Lf.Lip.X, Lf.Lip.Y, 0.f))));
	const float Clear = WRTune(TEXT("skyWorld.decor.clear"), 1500.f);
	auto Free = [&](const FVector2D& P, float R) { for (const FVector2D& K : Keep) if (FVector2D::Distance(K, P) < R) return false; return true; };
	const float Area = PI * I.R() * I.RMin() / 10000.f;   // m2
	const float WindLocal = 180.f - I.Yaw;                 // downwind in the island's frame (the wind blows west)
	const TCHAR Zn = I.Zone;
	const bool bTemple = I.Kind == TEXT("temple"), bRock = I.Kind == TEXT("rock"), bWet = Zn == '5', bCrown = I.Kind == TEXT("crown");
	const bool bGarden = I.Kind == TEXT("garden") || I.Terraces > 0;
	const WRSkyTop::FPlan& Plan = WRSkyTop::PlanOf(I);
	// (seeded by the island: every machine places the same, so the trunks and rocks collide alike everywhere)
	FRandomStream Rs(I.Seed * 7919 + 101);
	FParts Parts;
	Parts.A = A;
	Parts.bServer = bServer;
	const auto Polar = [&](float R0, float R1)
	{
		const float Ang = Rs.FRand() * 2.f * PI;
		const float Rho = FMath::Sqrt(FMath::Lerp(R0 * R0, R1 * R1, Rs.FRand()));
		return FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * I.EdgeRadius(Ang) * Rho;
	};
	const auto Gauss = [&](float Sigma)
	{
		const float U = FMath::Max(1e-4f, Rs.FRand());
		const float Rr = Sigma * FMath::Sqrt(-2.f * FMath::Loge(U)), Th = 2.f * PI * Rs.FRand();
		return FVector2D(FMath::Cos(Th), FMath::Sin(Th)) * Rr;
	};
	const auto Rho = [&](const FVector2D& P) { return WRSkyTop::RhoOf(I, P); };
	const auto Ground = [&](const FVector2D& P) { return C.G(P.X, P.Y); };
	const auto Normal = [&](const FVector2D& P)
	{
		const float Dx = Ground(P + FVector2D(80.f, 0.f)) - Ground(P - FVector2D(80.f, 0.f));
		const float Dy = Ground(P + FVector2D(0.f, 80.f)) - Ground(P - FVector2D(0.f, 80.f));
		return FVector(-Dx, -Dy, 160.f).GetSafeNormal();
	};

	// ---- cloudpines: wind-sculpted pines in groves and alone, leaning downwind (the art pack's gnarled red-trunked pine
	// and its dark one: the tree kit's low cedars read as paper cut-outs, 12-03); a trunk box each ----
	const float TreeArea = WRTune(TEXT("skyWorld.decor.treeArea"), 650.f);
	const float TreeCull = WRTune(TEXT("skyWorld.decor.treeCull"), 90000.f);
	// (12-28: our own wind-bent pines and spruces, Tools/art/conifers.py, and the scanned hornbeams of the meadow among them)
	const auto Gen = [](const TCHAR* Name, TCHAR L) { return FString::Printf(TEXT("/Game/Art/Gen/%s_%c.%s_%c"), Name, L, Name, L); };
	TArray<UStaticMesh*> WindPines, Spruces, Leafy, Saplings, Elders;
	const FString Horn = TEXT("/Game/Megascans/3D_Plants/EuropeanHornbeam/Geometry/SimpleWind/SM_EuropeanHornbeam_");
	if (!bServer)
	{
		for (const TCHAR L : { TEXT('A'), TEXT('B'), TEXT('C') })
		{
			if (UStaticMesh* M = Load(Gen(TEXT("SM_WindPine"), L))) WindPines.Add(M);
			if (UStaticMesh* M = Load(Gen(TEXT("SM_Spruce"), L))) Spruces.Add(M);
		}
		for (int32 i = 1; i <= 8; ++i) if (UStaticMesh* M = Load(FString::Printf(TEXT("%sForest_%02d.SM_EuropeanHornbeam_Forest_%02d"), *Horn, i, i))) Leafy.Add(M);
		for (int32 i = 1; i <= 6; ++i) if (UStaticMesh* M = Load(FString::Printf(TEXT("%sSapling_%02d.SM_EuropeanHornbeam_Sapling_%02d"), *Horn, i, i))) Saplings.Add(M);
		for (const int32 i : { 1, 3, 5, 10, 12 }) if (UStaticMesh* M = Load(FString::Printf(TEXT("/Game/Megascans/3D_Plants/Elderberry/SM_Elderberry_%02d.SM_Elderberry_%02d"), i, i))) Elders.Add(M);
	}
	// A scanned tree or sapling, its leaves as the meadow's are (brighter, more light through them: AWRRoundIsland::BuildPlants).
	TSet<UStaticMesh*> LeavesSet;
	const auto FitLeafy = [&](UStaticMesh* M, const FVector& Base, const FRotator& Rot, float H, float Sink, float Cull)
	{
		Parts.Fit(M, Base, Rot, FVector::ZeroVector, H, Sink, false, Cull, true);
		if (LeavesSet.Contains(M)) return;
		LeavesSet.Add(M);
		UHierarchicalInstancedStaticMeshComponent* Hm = Parts.Get(M, false, Cull, true);
		for (int32 Slot = 0; Hm && SkyW && Slot < M->GetStaticMaterials().Num(); ++Slot)
		{
			UMaterialInterface* Mi = M->GetMaterial(Slot);
			if (!Mi || !Mi->GetPathName().Contains(TEXT("TwoSided"))) continue;
			bool bNew = false;
			UMaterialInstanceDynamic* L = SkyW->SkyDecorLook(FName(*(TEXT("leaf_") + Mi->GetName())), Mi, bNew);
			if (!L) continue;
			if (bNew)
			{
				const float Br = WRTune(TEXT("roundIsland.leafBright"), 1.45f);
				L->SetVectorParameterValue(TEXT("Albedo Tint Leaves"), FLinearColor(Br, Br, Br * 0.92f));
				L->SetScalarParameterValue(TEXT("LightInfluence Subsurface Strength"), WRTune(TEXT("roundIsland.leafSubsurface"), 0.55f));
				L->SetScalarParameterValue(TEXT("Specular Leaves"), WRTune(TEXT("roundIsland.leafSpecular"), 0.8f));
			}
			Hm->SetMaterial(Slot, L);
		}
	};
	UStaticMesh* Dead[4] = { Load(Prop(TEXT("CharTreeA"), TEXT("char_tree_a_textured"))), Load(Prop(TEXT("CharTreeB"), TEXT("char_tree_b_textured"))),
		Load(Prop(TEXT("CharTreeC"), TEXT("char_tree_c_textured"))), Load(Prop(TEXT("CharTreeD"), TEXT("char_tree_d_textured"))) };
	// (up to 420: the Drift's landmasses, to 830 m since 12-03, kept the small islands' density; at 140 they stood bare)
	int32 NTrees = FMath::Clamp(int32(Area / TreeArea), 2, 420);
	if (bRock || Zn == '4' || bCrown) NTrees = FMath::Clamp(int32(Area / (TreeArea * 2.5f)), 1, 110);
	if (bTemple) NTrees = 3 + Rs.RandHelper(3);
	if (I.bSpore) NTrees = FMath::Clamp(int32(Area / (TreeArea * 3.f)), 1, 12);
	TArray<FVector2D> Groves;
	for (int32 g = 0; g < FMath::Max(1, NTrees / 7); ++g)
	{
		for (int32 Try = 0; Try < 24; ++Try)
		{
			const FVector2D P = Polar(0.3f, 0.86f);
			const WRSkyTop::FSample S = WRSkyTop::At(I, P);
			if (S.bWater || S.Path > 0.01f || S.Paved > 0.1f || S.Bed >= 0 || !Free(P, Clear)) continue;
			Groves.Add(P);
			break;
		}
	}
	TArray<FVector2D> TreeAt;
	const float GroveSigma = 650.f + 160.f * FMath::Sqrt(float(NTrees) / FMath::Max(1, Groves.Num()));
	for (int32 t = 0; t < NTrees * 6 && TreeAt.Num() < NTrees; ++t)
	{
		const FVector2D P = Groves.Num() && Rs.FRand() < 0.7f ? Groves[Rs.RandHelper(Groves.Num())] + Gauss(GroveSigma) : Polar(0.15f, 0.9f);
		if (Rho(P) > 0.9f || !Free(P, Clear * 0.8f)) continue;
		bool bNear = false;
		for (const FVector2D& Q : TreeAt) bNear |= FVector2D::DistSquared(P, Q) < 350.f * 350.f;
		if (bNear) continue;
		const WRSkyTop::FSample S = WRSkyTop::At(I, P);
		if (S.bWater || S.Path > 0.01f || S.Paved > 0.2f || (S.Bed >= 0 && Rs.FRand() > 0.1f) || (bRock && S.Grass < 0.3f)) continue;
		TreeAt.Add(P);
		const bool bDark = bWet || (!bRock && Zn != '4' && Rs.FRand() < 0.45f);
		const float Hr = Rs.FRand();
		float H = bDark ? FMath::Lerp(750.f, 1400.f, Hr) : FMath::Lerp(500.f, 950.f, Hr);
		if (bWet) H *= 0.75f;
		if (I.R() < 5000.f || Zn == '4') H *= 0.75f;
		const FVector Base(P, Ground(P) - 15.f);
		// (each draw its own statement: the trunks collide, so every machine must draw them in the same order)
		const float Lean = Rs.FRandRange(5.f, 14.f);
		const float Turn = Rs.FRandRange(-25.f, 25.f);
		const float Roll = Rs.FRandRange(-3.f, 3.f);
		const int32 Pick = Rs.RandHelper(4);
		const FRotator Rot(-Lean, WindLocal + Turn, Roll);
		const float TrunkR = FMath::Max(16.f, H * 0.02f);
		C.B.Box(Base + FVector(0, 0, H * 0.2f), FVector(TrunkR, TrunkR, H * 0.2f));
		if (bServer) continue;
		if (!I.bSpore && bDark && !bWet && Leafy.Num())
		{
			FitLeafy(Leafy[(Pick * 2 + (Hr > 0.5f ? 1 : 0)) % Leafy.Num()], Base, Rot, H, 0.f, TreeCull);
			continue;
		}
		const TArray<UStaticMesh*>& Pines = bDark && Spruces.Num() ? Spruces : WindPines;
		UStaticMesh* M = I.bSpore ? Dead[Pick] : Pines.Num() ? Pines[Pick % Pines.Num()] : nullptr;
		if (M) Parts.Fit(M, Base, Rot, FVector::ZeroVector, H, 0.f, false, TreeCull, true);
		else if (UStaticMesh* Kit = WRTreeKit::Mesh(GetTransientPackage(), TEXT("cloud_cedar"), Pick))
		{
			Parts.Fit(Kit, Base, FRotator(0.f, WindLocal, 0.f), FVector::ZeroVector, H, 0.f, false, TreeCull, true);
		}
	}

	// ---- scrub: in clumps along the lip (a windbreak), round the groves, on a terrace's banks; ferns in the Undercloud,
	// dead brush on the Spore Scar ----
	const float ShrubArea = WRTune(TEXT("skyWorld.decor.shrubArea"), 150.f);
	const float ShrubCull = WRTune(TEXT("skyWorld.decor.shrubCull"), 18000.f);
	TArray<UStaticMesh*> Shrubs, Ferns;
	for (const TCHAR* L : { TEXT("A"), TEXT("B"), TEXT("D") })
	{
		if (UStaticMesh* M = Load(FString::Printf(TEXT("/Game/GV_FreeShrubsPack/Meshes/Shrubs/Wind/Shrub_%s/GV_Vol7_Shrub_%s_full_type1.GV_Vol7_Shrub_%s_full_type1"), L, L, L))) Shrubs.Add(M);
	}
	for (int32 f = 1; f <= 6; ++f) if (UStaticMesh* M = Load(FString::Printf(TEXT("/Game/Megascans/3D_Plants/Fern/SM_Fern_%02d.SM_Fern_%02d"), f, f))) Ferns.Add(M);
	// (12-28: one coat, of the bark's material, went over the leaves too, and every bush was black. Now the scrub is young
	// hornbeams and elder in the lee, and pines the wind has kept down on the open zones; the shrubs pack's in its own leaves
	// among them, or alone where the scans aren't installed.)
	const bool bExposed = bRock || Zn == '3' || Zn == '4' || bCrown;
	const auto Scrub = [&](const FVector& Base, const FRotator& Rot, float H)
	{
		const float Kind = Rs.FRand();
		const int32 Which = Rs.RandHelper(60);
		if (WindPines.Num() && Kind < (bExposed ? 0.6f : 0.14f)) Parts.Fit(WindPines[Which % WindPines.Num()], Base, FRotator(-6.f, WindLocal + 40.f * (Rot.Yaw / 360.f - 0.5f), 0.f), FVector::ZeroVector, H * 0.95f, 10.f, false, ShrubCull, true);
		else if (Saplings.Num() && Kind < (bExposed ? 0.72f : 0.55f)) FitLeafy(Saplings[Which % Saplings.Num()], Base, Rot, H * 1.05f, 5.f, ShrubCull);
		else if (Elders.Num() && Kind < 0.82f) Parts.Fit(Elders[Which % Elders.Num()], Base, Rot, FVector::ZeroVector, H * 0.55f, 5.f, false, ShrubCull, true);
		else if (Shrubs.Num()) Parts.Fit(Shrubs[Which % Shrubs.Num()], Base, Rot, FVector::ZeroVector, H, 5.f, false, ShrubCull, true);
	};
	// (the scrub draws from its own stream: it doesn't collide, and a server builds none of it)
	Rs.Initialize(I.Seed * 7919 + 202);
	{
		float K = 1.f;
		if (bGarden) K = 1.25f;
		if (bRock) K = 0.35f;
		if (bTemple) K = 0.3f;
		if (Zn == '4' || bCrown) K = FMath::Min(K, 0.6f);
		if (bWet) K = 1.4f;
		const int32 NShrubs = FMath::Clamp(int32(Area / ShrubArea * K), 4, 1800);
		int32 Placed = 0;
		for (int32 c = 0; c < NShrubs && Placed < NShrubs; ++c)
		{
			const float Pick = Rs.FRand();
			const FVector2D Mid = Pick < 0.4f ? Polar(0.84f, 0.93f) : Pick < 0.65f && TreeAt.Num() ? TreeAt[Rs.RandHelper(TreeAt.Num())] + Gauss(450.f) : Polar(0.1f, 0.9f);
			const int32 N = 1 + Rs.RandHelper(4);
			for (int32 k = 0; k < N; ++k)
			{
				const FVector2D P = Mid + Gauss(170.f);
				if (Rho(P) > 0.94f || !Free(P, Clear * 0.45f)) continue;
				const WRSkyTop::FSample S = WRSkyTop::At(I, P);
				if (S.bWater || S.Path > 0.02f || S.Paved > 0.3f || (S.Bed >= 0 && Rs.FRand() > 0.15f) || (bRock && S.Grass < 0.25f)) continue;
				++Placed;
				if (bServer) continue;
				const FRotator Rot(-Rs.FRandRange(0.f, 6.f), Rs.FRand() * 360.f, 0.f);
				const FVector Base(P, Ground(P));
				if (bWet && Ferns.Num()) Parts.Fit(Ferns[Rs.RandHelper(Ferns.Num())], Base, Rot, FVector::ZeroVector, Rs.FRandRange(70.f, 140.f), 6.f, false, ShrubCull, true);
				else if (I.bSpore && Dead[0]) Parts.Fit(Dead[Rs.RandHelper(4)], Base, Rot, FVector::ZeroVector, Rs.FRandRange(150.f, 260.f), 8.f, false, ShrubCull, true);
				else if (Shrubs.Num())
				{
					Scrub(Base, Rot, Rs.FRandRange(170.f, 300.f) * (S.bBank ? 1.15f : 1.f));
				}
			}
		}
		// A terrace's banks gone to scrub here and there.
		for (int32 k = 0; k < Plan.Risers.Num() && Shrubs.Num(); ++k)
		{
			const float Circ = 2.f * PI * Plan.Risers[k] * (I.R() + I.RMin()) * 0.5f;
			const int32 Ns = int32(Circ / 900.f);
			for (int32 s = 0; s < Ns; ++s)
			{
				const float Ang = 2.f * PI * (s + Rs.FRand()) / Ns;
				const FVector2D P = FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * I.EdgeRadius(Ang) * Plan.Risers[k];
				if (Rs.FRand() < 0.5f || !Free(P, Clear * 0.45f) || WRSkyTop::At(I, P).Path > 0.02f || bServer) continue;
				const float Yaw = Rs.FRand() * 360.f;
				Scrub(FVector(P, Ground(P)), FRotator(0.f, Yaw, 0.f), Rs.FRandRange(180.f, 280.f));
			}
		}
	}

	// ---- outcrops and boulders of the zone's rock, lichened and half sunk, in clusters (on the rock islands tors big
	// enough to climb); stones scattered; scree on the rock islands. The big ones collide. ----
	TArray<UStaticMesh*> Rocks;
	for (const TCHAR* Nm : { TEXT("01A"), TEXT("02A"), TEXT("03A"), TEXT("05A"), TEXT("08A"), TEXT("12A") })
	{
		if (UStaticMesh* M = Load(FString::Printf(TEXT("/Game/SimpleRocks/3D_Assets/Meshes/Rocks/SM_SimpleRock_%s.SM_SimpleRock_%s"), Nm, Nm))) Rocks.Add(M);
	}
	{
		TArray<UStaticMesh*> Pebbles;
		for (const TCHAR* L : { TEXT("A"), TEXT("B"), TEXT("C") }) if (UStaticMesh* M = Load(FString::Printf(TEXT("/Game/Art/Gen/SM_Pebbles_%s.SM_Pebbles_%s"), L, L))) Pebbles.Add(M);
		UMaterialInterface* RockMat = nullptr;
		if (!bServer && SkyW)
		{
			bool bNew = false;
			UMaterialInstanceDynamic* M = SkyW->SkyDecorLook(FName(*FString::Printf(TEXT("rock_%c"), Zn)), LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Rock.M_Rock")), bNew);
			if (M && bNew)
			{
				FLinearColor Tint;
				float Lichen = 0.f;
				RockLook(Zn, Tint, Lichen);
				M->SetVectorParameterValue(TEXT("Tint"), Tint);
				M->SetScalarParameterValue(TEXT("Lichen"), Lichen);
			}
			RockMat = M;
		}
		const float RockCull = WRTune(TEXT("skyWorld.decor.rockCull"), 40000.f), StoneCull = WRTune(TEXT("skyWorld.decor.stoneCull"), 12000.f);
		// (their own stream, each draw its own statement: the big ones collide, so every machine draws them alike)
		Rs.Initialize(I.Seed * 7919 + 303);
		int32 NOut = FMath::Clamp(int32(Area / 2500.f), 1, 40);
		if (bRock) NOut = FMath::Clamp(int32(Area / 700.f), 3, 140);
		if (bCrown) NOut = FMath::Clamp(int32(Area / 1500.f), 2, 20);
		if (bTemple) NOut = FMath::Clamp(int32(Area / 4000.f), 0, 3);
		if (bWet) NOut = FMath::Clamp(int32(Area / 1800.f), 1, 10);
		for (int32 o = 0; o < NOut && Rocks.Num(); ++o)
		{
			FVector2D Mid = FVector2D::ZeroVector;
			bool bOk = false;
			for (int32 Try = 0; Try < 10 && !bOk; ++Try)
			{
				Mid = Rs.FRand() < 0.5f ? Polar(0.8f, 0.92f) : Polar(0.15f, 0.85f);
				const WRSkyTop::FSample S = WRSkyTop::At(I, Mid);
				bOk = !S.bWater && S.Path < 0.05f && S.Paved < 0.2f && S.Bed < 0 && Free(Mid, Clear * 0.7f);
			}
			if (!bOk) continue;
			const int32 N = bRock ? 4 + Rs.RandHelper(6) : 3 + Rs.RandHelper(4);
			const float S0 = bRock ? Rs.FRandRange(250.f, 650.f) : Rs.FRandRange(140.f, 360.f);
			for (int32 k = 0; k < N; ++k)
			{
				const float Sz = k == 0 ? S0 : S0 * Rs.FRandRange(0.3f, 0.75f);
				const FVector2D P = k == 0 ? Mid : Mid + Gauss(S0 * 0.55f);
				if (Rho(P) > 0.95f || WRSkyTop::At(I, P).Path > 0.1f) continue;
				const float Long = Rs.FRandRange(1.f, 1.5f);
				const float Tall = Rs.FRandRange(0.55f, 0.85f);
				const float Pitch = Rs.FRandRange(-12.f, 12.f);
				const float Yaw = Rs.FRand() * 360.f;
				const float RollR = Rs.FRandRange(-12.f, 12.f);
				const int32 Mi = Rs.RandHelper(Rocks.Num());
				const FVector Size(Sz * Long, Sz, Sz * Tall);
				const bool bSolid = FMath::Min(Size.X, Size.Y) >= 170.f;
				Parts.Fit(Rocks[Mi], FVector(P, Ground(P)), FRotator(Pitch, Yaw, RollR), Size, 0.f, Size.Z * 0.3f, bSolid, RockCull, true, RockMat);
			}
		}
		// Bare bedrock on the rock islands: whalebacks of granite breaking through the thin soil, low enough to walk over.
		const int32 NSheets = bRock ? FMath::Clamp(int32(Area / 450.f), 4, 60) : 0;
		for (int32 s = 0; s < NSheets && Rocks.Num(); ++s)
		{
			const FVector2D P = Polar(0.08f, 0.88f);
			const float Sz = Rs.FRandRange(300.f, 900.f);
			const float Long = Rs.FRandRange(1.2f, 1.9f);
			const float Yaw = Rs.FRand() * 360.f;
			const float Tip = Rs.FRandRange(-4.f, 4.f);
			const int32 Mi = Rs.RandHelper(Rocks.Num());
			const WRSkyTop::FSample S = WRSkyTop::At(I, P);
			if (S.bWater || S.Path > 0.05f || !Free(P, Clear * 0.6f)) continue;
			const FVector Size(Sz * Long, Sz, Sz * 0.22f);
			Parts.Fit(Rocks[Mi], FVector(P, Ground(P)), FRotator(Tip, Yaw, -Tip), Size, 0.f, Size.Z * 0.6f, true, RockCull, true, RockMat);
		}
		// Stones lying about (field stones on the turf, many on the rock islands), and patches of scree.
		const int32 NStones = bRock ? FMath::Clamp(int32(Area / 220.f), 10, 400) : FMath::Clamp(int32(Area / 1500.f), 0, 60);
		for (int32 s = 0; s < NStones && Rocks.Num(); ++s)
		{
			const FVector2D P = Polar(0.05f, 0.94f);
			const WRSkyTop::FSample S = WRSkyTop::At(I, P);
			if (S.bWater || S.Path > 0.4f || S.Paved > 0.2f || S.Bed >= 0) continue;
			const float Sz = Rs.FRandRange(35.f, 95.f);
			Parts.Fit(Rocks[Rs.RandHelper(Rocks.Num())], FVector(P, Ground(P)), FRotator(Rs.FRandRange(-20.f, 20.f), Rs.FRand() * 360.f, Rs.FRandRange(-20.f, 20.f)),
				FVector(Sz * Rs.FRandRange(1.f, 1.4f), Sz, Sz * 0.6f), 0.f, Sz * 0.25f, false, StoneCull, false, RockMat);
		}
		const int32 NScree = (bRock || bCrown) ? FMath::Clamp(int32(Area / 600.f), 1, 60) : 0;
		for (int32 s = 0; s < NScree && Pebbles.Num(); ++s)
		{
			const FVector2D P = Polar(0.1f, 0.92f);
			const WRSkyTop::FSample S = WRSkyTop::At(I, P);
			if (S.bWater || S.Path > 0.3f || S.Grass > 0.5f) continue;
			// (tipped to the slope under it)
			const FVector Nrm = Normal(P);
			const FQuat Q = FQuat::FindBetweenNormals(FVector::UpVector, Nrm) * FQuat(FVector::UpVector, Rs.FRand() * 2.f * PI);
			UHierarchicalInstancedStaticMeshComponent* H = Parts.Get(Pebbles[Rs.RandHelper(Pebbles.Num())], false, StoneCull, false, RockMat);
			if (H) H->AddInstance(FTransform(Q, FVector(P, Ground(P) - 3.f), FVector(Rs.FRandRange(0.7f, 1.3f))));
		}
	}

	// ---- built stone (culled near): a terraced top's retaining walls and a garden's bed kerbs, rubble of the rock set; a
	// temple's court in look blocks
	WRForestLook::FBuild Dress(A, 0.f);
	Rs.Initialize(I.Seed * 7919 + 404);
	if (!bServer)
	{
		// (field stone, weathered darker and lichened: in fresh limestone the walls read as white lines painted round the
		// terraces from the air, and as cubes from the turf)
		UMaterialInterface* WallMat = nullptr;
		if (SkyW)
		{
			bool bNew = false;
			UMaterialInstanceDynamic* M = SkyW->SkyDecorLook(FName(*FString::Printf(TEXT("wall_%c"), Zn)), LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Rock.M_Rock")), bNew);
			if (M && bNew)
			{
				FLinearColor Tint;
				float Lichen = 0.f;
				RockLook(Zn, Tint, Lichen);
				// (0.7 of the boulders' tint still drew them white from the air in full sun: field stone about half as bright,
				// lichened over)
				M->SetVectorParameterValue(TEXT("Tint"), Tint * 0.38f);
				M->SetScalarParameterValue(TEXT("Lichen"), FMath::Max(Lichen, 0.6f));
			}
			WallMat = M;
		}
		const float BuiltCull = WRTune(TEXT("skyWorld.decor.builtCull"), 60000.f);
		// Dry-stone walls along each riser, mostly sunk into the bank, fallen in stretches, a gap where a path climbs it.
		const float Step = I.Dome() / float(I.Terraces + 1);
		for (int32 k = 0; k < Plan.Risers.Num(); ++k)
		{
			const float Rk = Plan.Risers[k];
			const float Circ = 2.f * PI * Rk * (I.R() + I.RMin()) * 0.5f;
			const int32 Ns = FMath::Max(12, int32(Circ / 72.f));
			for (int32 s = 0; s < Ns; ++s)
			{
				const float Ang = 2.f * PI * (s + 0.25f * Rs.FRand()) / Ns;
				const auto OnRing = [&](float Aa) { return FVector2D(FMath::Cos(Aa), FMath::Sin(Aa)) * I.EdgeRadius(Aa) * Rk; };
				const FVector2D P = OnRing(Ang);
				if (WRSkyTop::Noise(Ang * Rk * I.R() / 700.f, float(k) * 3.7f, I.Seed + 91) < -0.25f || !Free(P, 450.f) || Rs.FRand() < 0.12f) continue;
				if (WRSkyTop::At(I, P).Path > 0.25f) continue;
				const FVector2D Tan = (OnRing(Ang + 0.01f) - OnRing(Ang - 0.01f)).GetSafeNormal();
				const float Hs = FMath::Clamp(Step * 0.45f, 40.f, 95.f) * Rs.FRandRange(0.7f, 1.1f);
				const FRotator Rot(Rs.FRandRange(-6.f, 6.f), FMath::RadiansToDegrees(FMath::Atan2(Tan.Y, Tan.X)) + Rs.FRandRange(-20.f, 20.f), Rs.FRandRange(-8.f, 8.f));
				const FVector Size(Rs.FRandRange(60.f, 95.f), Rs.FRandRange(42.f, 62.f), Hs * 1.1f);
				if (Rocks.Num()) Parts.Fit(Rocks[Rs.RandHelper(Rocks.Num())], FVector(P, Ground(P)), Rot, Size, 0.f, Size.Z * 0.3f, false, BuiltCull, true, WallMat);
				// (and now and then a second course on it)
				if (Rocks.Num() && Rs.FRand() < 0.35f)
				{
					const FVector Top(P, Ground(P) + Size.Z * 0.55f);
					Parts.Fit(Rocks[Rs.RandHelper(Rocks.Num())], Top, Rot + FRotator(0.f, Rs.FRandRange(-30.f, 30.f), 0.f), Size * FVector(0.7f, 0.8f, 0.55f), 0.f, 6.f, false, BuiltCull, true, WallMat);
				}
			}
		}
		// A garden's beds (no terraces): low kerbs of stone along every other row, broken where it's gone wild.
		if (bGarden && Plan.Risers.Num() == 0 && !bTemple)
		{
			for (float Y = -I.RMin() * 0.84f; Y < I.RMin() * 0.84f; Y += 470.f)
			{
				const float Yb = FMath::RoundToFloat((Y + 100000.f) / 470.f) * 470.f - 100000.f;
				if ((int32(FMath::RoundToFloat((Yb + 100000.f) / 470.f)) & 1) == 0) continue;
				for (float X = -I.R(); X < I.R(); X += 66.f)
				{
					const FVector2D P(X, Yb);
					if (Rho(P) > 0.85f || !Free(P, 350.f)) continue;
					const WRSkyTop::FSample S = WRSkyTop::At(I, P + FVector2D(0.f, 60.f));
					if (S.Bed < 0 || S.Path > 0.1f || Rs.FRand() < 0.12f) continue;
					if (Rocks.Num()) Parts.Fit(Rocks[Rs.RandHelper(Rocks.Num())], FVector(P, Ground(P)), FRotator(Rs.FRandRange(-5.f, 5.f), Rs.FRandRange(-12.f, 12.f), Rs.FRandRange(-5.f, 5.f)), FVector(Rs.FRandRange(50.f, 66.f), 30.f, 26.f), 0.f, 10.f, false, BuiltCull, false, WallMat);
				}
			}
		}
		// A temple's court: square slabs in courses (each row half a slab along), each its own shade and a little out of
		// true, lichen and moss on some, one in a dozen gone (grass in its place; WRSkyCover grows it in the joints).
		if (bTemple)
		{
			const float Sz = WRSkyTop::SlabSize;
			TArray<FVector2D> SiteAt;
			for (const FWRSkyIsleData::FSite& S : C.D.Sites) if (S.Island == I.Id) SiteAt.Add(FVector2D(C.L(S.At)));
			const int32 Ni = FMath::CeilToInt(I.R() / Sz) + 2, Nj = FMath::CeilToInt(I.RMin() / Sz) + 2;
			for (int32 j = -Nj; j <= Nj; ++j)
			{
				for (int32 i = -Ni; i <= Ni; ++i)
				{
					const FVector2D P((i + 0.5f - ((j & 1) ? 0.5f : 0.f)) * Sz, (j + 0.5f) * Sz);
					const WRSkyTop::FSample S = WRSkyTop::At(I, P);
					// (gone more often toward the court's edge, where the turf takes it back)
					if (S.Paved < 0.5f || WRSkyTop::Noise(P.X / 500.f, P.Y / 500.f, I.Seed + 97) > 0.72f - FMath::Max(0.f, Rho(P) - 0.6f) * 3.f) continue;
					bool bAltar = false;
					for (const FVector2D& Q : SiteAt) bAltar |= FVector2D::Distance(Q, P) < 260.f;
					if (bAltar) continue;
					const FVector Nrm = Normal(P);
					const FRotator Rot = FRotationMatrix::MakeFromZX(Nrm, FVector(1.f, 0.f, 0.f)).Rotator() + FRotator(Rs.FRandRange(-0.4f, 0.4f), Rs.FRandRange(-0.8f, 0.8f), Rs.FRandRange(-0.4f, 0.4f));
					const float Pick = Rs.FRand();
					FLinearColor Col = FMath::Lerp(SkSRGB(0xF0, 0xED, 0xE6), SkSRGB(0xCC, 0xC6, 0xBA), Rs.FRand()) * 0.58f;
					if (Pick < 0.24f) Col = FMath::Lerp(Col, SkSRGB(0xB0, 0xA8, 0x80) * 0.55f, 0.5f);        // lichen-stained
					else if (Pick < 0.36f) Col = FMath::Lerp(Col, SkSRGB(0x8A, 0x96, 0x6A) * 0.5f, 0.45f);  // moss creeping over
					else if (Pick < 0.52f) Col *= 0.82f;                                                    // weathered darker
					// (rough worn stone: the build kit's dressed stone drew courses of little bricks in every slab)
					Dress.K.Add(FSurf::Rock(Col, 0.85f), FVector(Sz - 7.f, Sz - 7.f, 14.f), FVector(P, Ground(P) - 5.f), Rot);
				}
			}
		}
	}
	{
		TSet<UActorComponent*> Before(A->GetComponents());
		Dress.Finish();
		const float BuiltCull = WRTune(TEXT("skyWorld.decor.builtCull"), 60000.f);
		for (UActorComponent* Cmp : A->GetComponents())
		{
			if (Before.Contains(Cmp)) continue;
			if (UInstancedStaticMeshComponent* Ism = Cast<UInstancedStaticMeshComponent>(Cmp)) Ism->SetCullDistances(0, int32(BuiltCull));
		}
	}

	// ---- reeds round a lagoon's and a pool's water ----
	if (!bServer && (I.bLagoon || I.bPool) && SkyW && SkyW->SkyGrass().Num() == 4)
	{
		const TArray<UStaticMesh*> Gm = SkyW->SkyGrass();
		bool bNew = false;
		UMaterialInstanceDynamic* Reed = SkyW->SkyDecorLook(TEXT("reed"), Gm[0]->GetMaterial(0), bNew);
		if (Reed && bNew)
		{
			Reed->SetVectorParameterValue(TEXT("MW_BaseColorCorrection"), FLinearColor(0.15f, 0.14f, 0.055f));
			Reed->SetScalarParameterValue(TEXT("MW_CameraFadeOffset"), 1.0e6f);
		}
		const float WZ = I.WaterZ() - float(A->GetActorLocation().Z);
		const float Circ = 2.f * PI * (I.bLagoon ? 0.75f : 0.28f) * I.RMin();
		const int32 Ns = FMath::Clamp(int32(Circ / 110.f), 12, 900);
		for (int32 s = 0; s < Ns; ++s)
		{
			if (WRSkyTop::Noise(float(s) * 0.21f, 1.7f, I.Seed + 13) < -0.35f) continue;
			const float Ang = 2.f * PI * (s + Rs.FRand()) / Ns;
			const FVector2D Dir(FMath::Cos(Ang), FMath::Sin(Ang));
			// The waterline: in from the shore until the ground goes under.
			float Rr = I.bLagoon ? 0.86f : 0.4f;
			while (Rr > 0.05f && Ground(Dir * I.EdgeRadius(Ang) * Rr) > WZ + 4.f) Rr -= 0.004f;
			for (int32 k = 0; k < 2; ++k)
			{
				const FVector2D P = Dir * I.EdgeRadius(Ang) * Rr + Gauss(45.f);
				const int32 Mi = Rs.RandHelper(4);
				const FBox Mb = Gm[Mi]->GetBoundingBox();
				const float H = Rs.FRandRange(110.f, 190.f), Sc = H / FMath::Max(10.f, float(Mb.Max.Z - Mb.Min.Z));
				UHierarchicalInstancedStaticMeshComponent* Hm = Parts.Get(Gm[Mi], false, WRTune(TEXT("skyWorld.decor.stoneCull"), 12000.f), false, Reed);
				if (Hm) Hm->AddInstance(FTransform(FRotator(-Rs.FRandRange(0.f, 8.f), WindLocal + Rs.FRandRange(-40.f, 40.f), 0.f), FVector(P, FMath::Max(Ground(P), WZ - 60.f) - 5.f), FVector(Sc * 0.6f, Sc * 0.6f, Sc)));
			}
		}
	}

	// ---- levistone glints in the rim, and wind-poles every 150 m round the lip (at least one on any island over 60 m) ----
	const float Perim = 2.f * PI * I.R() * 0.8f;
	{
		const int32 NGlints = FMath::Clamp(int32(Perim / 10500.f), 1, 10);
		for (int32 r = 0; r < NGlints; ++r)
		{
			const float Ang = 2.f * PI * (r + C.Rand(r + 900)) / NGlints;
			const FVector Lip(FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * I.EdgeRadius(Ang) * 1.0f, -300.f - 600.f * C.Rand(r + 903));
			C.B.K.Spike(SkLevistone(1.f), Lip, FVector(FMath::Cos(Ang), FMath::Sin(Ang), -0.2f).GetSafeNormal(), 40.f, 110.f);
			C.B.N.Spike(SkLiftGlow(5.f), Lip, FVector(FMath::Cos(Ang), FMath::Sin(Ang), -0.2f).GetSafeNormal(), 22.f, 116.f);
		}
	}
	if (I.Size >= 6000.f && I.Zone != '5')
	{
		const int32 NPoles = FMath::Max(1, int32(Perim / WRTune(TEXT("skyWorld.decor.poleSpacing"), 15000.f)));
		for (int32 p = 0; p < NPoles; ++p)
		{
			const float Ang = 2.f * PI * (p + 0.37f) / NPoles;
			const FVector2D P = FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * I.EdgeRadius(Ang) * 0.86f;
			if (!Free(P, 800.f)) continue;
			const FVector Base(P.X, P.Y, C.G(P.X, P.Y));
			SkWindPole(C.B, Base, p + I.Seed, true);
			AddStreamer(A, Base + FVector(0, 0, 455.f), p + I.Seed);
		}
	}
}
