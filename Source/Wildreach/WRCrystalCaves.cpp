// The Crystal caves' rock and crystal linings (see WRCrystalCaves.h; cooks/build-biome-crystal.md 2.3, 2.6).

#include "WRCrystalCaves.h"
#include "Wildreach.h"
#include "WRCaveSkin.h"
#include "WRCrystalTypes.h"
#include "WRLand.h"
#include "WRToolMesh.h"
#include "WRTuning.h"
#include "Async/ParallelFor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace WRCrystalCavesImpl
{
	FLinearColor Lin(uint8 R, uint8 G, uint8 B) { return FLinearColor(FColor(R, G, B)); }
	float Sm(float E0, float E1, float X) { const float T = FMath::Clamp((X - E0) / (E1 - E0), 0.f, 1.f); return T * T * (3.f - 2.f * T); }
	float N2(float X, float Y)
	{
		const int32 X0 = FMath::FloorToInt(X), Y0 = FMath::FloorToInt(Y);
		const float FX = X - X0, FY = Y - Y0;
		const auto H = [](int32 A, int32 B) { uint32 V = uint32(A) * 0x8da6b343u ^ uint32(B) * 0xd8163841u ^ 0x51ed27u; V ^= V >> 13; V *= 0x5bd1e995u; V ^= V >> 15; return float(V & 0xffff) / 32767.5f - 1.f; };
		const float SX = FX * FX * (3.f - 2.f * FX), SY = FY * FY * (3.f - 2.f * FY);
		return FMath::Lerp(FMath::Lerp(H(X0, Y0), H(X0 + 1, Y0), SX), FMath::Lerp(H(X0, Y0 + 1), H(X0 + 1, Y0 + 1), SX), SY);
	}
	float N3(const FVector& P) { return N2(P.X + P.Z * 0.37f, P.Y - P.Z * 0.61f) * 0.6f + N2(P.Y * 0.73f + 11.f, P.Z + P.X * 0.29f) * 0.4f; }

	/** The Old Island's Wasteland, whose Spine tip stands over the caves' east end (never on a map file: there the map's
	 *  own land is the ground over everything). */
	const FWRLandDef* Waste()
	{
		const FWRLandDef* W = WRLand::Find(TEXT("wasteland"));
		return W && WRLand::IsLive(*W) ? W : nullptr;
	}
	/** The ground (world cm) over the caves: the Crystal land's (a map file: the map's own), and the Wasteland's Spine tip
	 *  where it stands higher. */
	float GroundZ(const FWRLandDef* L, const FWRLandDef* W, float X, float Y)
	{
		float Z = -1.0e7f;
		// (on the land's own triangles, WRCaveSkin: the skin round a mouth lies exactly on its ground)
		if (L) Z = WRCaveSkin::GroundZ(L, X, Y);
		if (W)
		{
			const FVector2D M = W->ToMap(FVector(X, Y, 0.f));
			if (W->CoastDistance(M) > -40.f) Z = FMath::Max(Z, float(W->ToWorld(M, W->Height(M)).Z));
		}
		return Z;
	}
	/** Whether a land draws its own ground at this point (the caves' skin there is dropped). */
	bool LandDraws(const FWRLandDef* L, const FWRLandDef* W, float X, float Y)
	{
		if (L)
		{
			const FVector2D M = L->ToMap(FVector(X, Y, 0.f));
			const float S = L->HfStep;
			const FVector2D G = (M - L->HfOrigin) / S;
			const int32 I = FMath::FloorToInt(G.X), J = FMath::FloorToInt(G.Y);
			bool bAll = true;
			for (int32 dj = 0; dj <= 1 && bAll; ++dj) for (int32 di = 0; di <= 1; ++di)
			{
				const FVector2D C = L->HfOrigin + FVector2D(float(I + di), float(J + dj)) * S;
				if (L->HfHiddenAt(C)) { bAll = false; break; }
			}
			if (bAll) return true;
		}
		if (W) return W->CoastDistance(W->ToMap(FVector(X, Y, 0.f))) > 0.f;
		return false;
	}

	/** What the rock's material draws per pixel at a vertex (M_CrystalRock's UV1-3): the height over the floor (m), how
	 *  much of it is druse (crystal points), agate, hewn courses, gypsum bands, glitter. */
	struct FCrLook
	{
		float Up = 0.f, Druse = 0.f, Agate = 0.f, Courses = 0.f, Bands = 0.f, Glitter = 0.f;
		FCrLook Lerp(const FCrLook& B, float T) const
		{
			FCrLook O;
			O.Up = FMath::Lerp(Up, B.Up, T); O.Druse = FMath::Lerp(Druse, B.Druse, T); O.Agate = FMath::Lerp(Agate, B.Agate, T);
			O.Courses = FMath::Lerp(Courses, B.Courses, T); O.Bands = FMath::Lerp(Bands, B.Bands, T); O.Glitter = FMath::Lerp(Glitter, B.Glitter, T);
			return O;
		}
	};

	/** The rock's colour (linear), gloss and look at a point of the cave's skin, from the shape it belongs to. Only smooth
	 *  values (patches of 4 m and up): the agate's bands, the courses' joints, the crystal points and the specks are the
	 *  material's, per pixel (worked out per vertex on 1.25 m cells they broke into stripes and sharp triangles). */
	FLinearColor RockColour(const FWRCrystalData& D, int32 Shape, const FVector& P, const FVector& N, float GroundZw, float& OutGloss, FCrLook& Look)
	{
		const float Patch = N2(P.X / 410.f, P.Y / 410.f) * 0.7f + N2(P.X / 1300.f + 3.f, P.Y / 1300.f) * 0.3f;
		const bool bFloor = N.Z > 0.62f;
		Look = FCrLook();
		// The skin that rolls over a mouth's lip is the plateau's basalt (its first 90 cm the land's own ground: the lip).
		if (P.Z > GroundZw - 300.f)
		{
			OutGloss = 0.15f;
			return Lin(28, 28, 32) * (0.9f + 0.2f * Patch);
		}
		const FName Zone = D.ShapeZone(Shape);
		FName Kind = NAME_None;
		float Floor = P.Z, H = 1000.f;
		float Blend = 0.f;
		if (Shape >= 0 && Shape < D.Halls.Num())
		{
			const FWRCrystalData::FHall& Hl = D.Halls[Shape];
			Kind = Hl.Kind;
			Floor = Hl.At.Z;
			H = Hl.H;
		}
		else if (Shape >= D.Halls.Num() && Shape < D.Halls.Num() + D.Tubes.Num())
		{
			const FWRCrystalData::FTube& T = D.Tubes[Shape - D.Halls.Num()];
			Kind = T.Kind;
			float Fl = 0.f, Tt = 0.f; int32 Seg = 0; FVector Dir;
			T.Nearest(P, Fl, Seg, Tt, Dir);
			Floor = Fl;
			H = T.Kind == TEXT("passage") ? T.H : T.R * 1.55f;
			// The throat from the Geode Halls: violet fades into the tubes' black over its length (crystal 2.2 blends).
			if (!T.Blend.IsNone() && T.Pts.Num() > 1) Blend = 1.f - Sm(0.15f, 0.85f, (Seg + Tt) / float(T.Pts.Num() - 1));
		}
		const float Up = FMath::Max(0.f, float(P.Z) - Floor);
		const float Rel = Up / FMath::Max(100.f, H);
		Look.Up = Up / 100.f;
		const auto Geode = [&](float& G, FCrLook& L) -> FLinearColor
		{
			if (bFloor)
			{
				// Quartz sand worn level, crystal dust drifted into lilac-white patches, its specks glittering. (Dry and
				// rough: at 0.45 gloss the sand mirrored the dark dome and every geode's floor read as wet navy slate.)
				// (12-06: a darker sand, with grit and fallen stones in it (the material's): pale lilac-white all over, the
				// floors read as a plain of cloud under the dome)
				G = 0.12f;
				L.Glitter = 1.f;
				return FMath::Lerp(Lin(150, 142, 138), Lin(178, 168, 202), Sm(0.15f, 0.55f, Patch)) * 1.0f;   // (x 0.8 read near black navy under the bright dome, 12-06)
			}
			// The geode's lining: agate bands round the lower walls (the real cross-section, cream, rust and blue-grey),
			// then the crystal: quartz points white giving way to amethyst violet up the dome.
			L.Agate = 1.f - Sm(0.2f, 0.3f, Rel);
			L.Druse = Sm(0.22f, 0.32f, Rel);
			G = FMath::Lerp(0.65f, 0.86f, L.Druse);
			return FMath::Lerp(Lin(226, 222, 236) * 0.5f, FMath::Lerp(Lin(107, 63, 160), Lin(78, 46, 122), Sm(-0.3f, 0.5f, Patch)) * 0.72f, Sm(0.3f, 0.5f, Rel));
		};
		const auto Tubes = [&](float& G, FCrLook& L) -> FLinearColor
		{
			if (bFloor)
			{
				// Old lava shelf; guano grey drifted in patches under the roosts.
				G = 0.3f;
				return FMath::Lerp(Lin(30, 28, 32), Lin(140, 134, 120), Sm(0.25f, 0.6f, Patch)) * 0.62f;
			}
			// Lava glaze: dark grey with a glassy sheen (12-05: black, ~2% back, the Guano Mines read as black space round their
			// crystals; its glow and the halls' lights need some rock to land on).
			G = 0.55f;
			return Lin(118, 112, 120) * (0.8f + 0.35f * Patch);
		};
		const auto Hewn = [&](float& G, FCrLook& L) -> FLinearColor
		{
			if (bFloor)
			{
				// Polished black basalt flagstones (the material's joints), the Chladni dust lying lilac-white on it. (12-06: at
				// 0.7 gloss with the rock's grain for relief, the Vault's and the Severance's floors read as choppy water.)
				G = 0.55f;
				L.Glitter = 0.4f;
				L.Courses = 1.f;
				return FMath::Lerp(Lin(20, 20, 24), Lin(216, 208, 255) * 0.7f, Sm(0.35f, 0.75f, Patch) * 0.6f) * 0.7f;
			}
			// Dressed basalt in courses (a darker joint every 60 cm: the material's).
			G = 0.25f;
			L.Courses = 1.f;
			return Lin(74, 74, 80) * (0.9f + 0.15f * Patch);
		};
		FLinearColor C;
		// A shaft (a descent's throat, a vent, a light shaft) is bored through the plateau's basalt, not grown in a geode: its
		// own floor is where you stand, so the geode's floor-level agate ran all the way up it (12-06: the Bell Throat's
		// walls, seen from its hall, were marbled cream-and-rust swirls). The tubes' lava glaze, a little paler with height.
		// (The Severance's stair shaft was cut by the Wardcarvers: dressed courses, as its hall.)
		const bool bShaft = Shape >= D.Halls.Num() + D.Tubes.Num();
		if (bShaft && Zone != TEXT("V"))
		{
			const FWRCrystalData::FShaft& Sh = D.Shafts[Shape - D.Halls.Num() - D.Tubes.Num()];
			float G = 0.5f;
			C = Sh.Kind == TEXT("stair") ? Hewn(G, Look) : Tubes(G, Look);
			OutGloss = G;
			if (!bFloor) C *= 0.9f + 0.2f * Sm(-2000.f, 2000.f, float(P.Z) - Sh.Z0);
			return C;
		}
		if (Zone == TEXT("V"))
		{
			// (the Silent Vault's basalt a grey you can see by its lamps and the rock's own faint light: at 74 sRGB x 0.8,
			// about 5% back, the Lake was black walls over black water, 12-05)
			C = Hewn(OutGloss, Look) * 1.6f;
		}
		else if (Kind == TEXT("chamber") || Kind == TEXT("passage"))
		{
			C = Hewn(OutGloss, Look);
		}
		else if (Kind == TEXT("prism"))
		{
			// (its floor is the dark polished floor only down on it: a ledge up its walls faces up too, and they were painted the
			// floor's near-black in jagged blots all over the violet, 12-05)
			if (bFloor && Up < 250.f) { OutGloss = 0.6f; C = Lin(22, 22, 26) * (0.8f + 0.2f * Patch); }
			else
			{
				// The Prism Hall's walls: violet points over pale gypsum growth bands. (Points all over, its 50 m walls' bulges read
				// as smeared, melted violet glass, 12-05: the points too small to see at its size, the bulges glossy. Agate bands
				// after that: their near-black band, bent by its noise, lay over the violet in dark worms metres long.)
				OutGloss = 0.6f;
				Look.Druse = 0.62f;
				Look.Bands = 0.35f;
				// (its colour even: dark violet patches 30 m across read as smears over the bands)
				C = FMath::Lerp(Lin(104, 62, 156), Lin(86, 52, 132), Sm(-0.2f, 0.6f, Patch)) * 0.7f;
			}
		}
		else if (Zone == TEXT("C3"))
		{
			if (bFloor)
			{
				// Mineral crust: pale, with gold where the hot water stood.
				OutGloss = 0.5f;
				Look.Glitter = 0.5f;
				C = FMath::Lerp(Lin(214, 205, 176), Lin(200, 160, 72), Sm(0.3f, 0.7f, Patch)) * 0.5f;
			}
			else
			{
				// Gypsum walls: mist grey with white growth bands (the material's).
				OutGloss = 0.55f;
				Look.Bands = 1.f;
				C = Lin(184, 188, 192) * 0.56f;
			}
		}
		else if (Zone == TEXT("C4"))
		{
			C = Tubes(OutGloss, Look);
			if (Blend > 0.f)
			{
				float G2 = 0.5f;
				FCrLook L2;
				L2.Up = Look.Up;
				C = FMath::Lerp(C, Geode(G2, L2), Blend);
				OutGloss = FMath::Lerp(OutGloss, G2, Blend);
				Look = Look.Lerp(L2, Blend);
			}
		}
		else
		{
			C = Geode(OutGloss, Look);
		}
		return C;
	}

	// ---- the crystal lining's mesh (flat-shaded prisms, M_CrystalGlow vertex colours: rgb colour, alpha glow)
	struct FLining
	{
		TArray<FVector> V;
		TArray<int32> I;
		TArray<FVector> N;
		TArray<FColor> C;
		TArray<FVector2D> UV;
		/** A face seen from outside its solid: Out is the outward side. */
		void Tri(const FVector& A, const FVector& B, const FVector& Cc, const FColor& CA, const FColor& CB, const FColor& CC, const FVector& Out)
		{
			FVector Nrm = FVector::CrossProduct(B - A, Cc - A).GetSafeNormal();
			const int32 F = V.Num();
			// Unreal draws the side where the stored order's cross points away from the viewer: store it pointing in.
			if (FVector::DotProduct(Nrm, Out) > 0.f) { V.Append({ A, Cc, B }); C.Append({ CA, CC, CB }); }
			else { V.Append({ A, B, Cc }); C.Append({ CA, CB, CC }); Nrm = -Nrm; }
			if (FVector::DotProduct(Nrm, Out) < 0.f) Nrm = -Nrm;
			N.Append({ Nrm, Nrm, Nrm });
			UV.Append({ FVector2D::ZeroVector, FVector2D::ZeroVector, FVector2D::ZeroVector });
			I.Append({ F, F + 1, F + 2 });
		}
		/** One quartz point: a six-sided prism from Root along Dir, its six-faced pyramid tip (the real habit). */
		void Point(const FVector& Root, const FVector& Dir, float Len, float Thick, const FLinearColor& Base, const FLinearColor& Mid, const FLinearColor& Tip, float Turn)
		{
			FVector AY, AZ;
			Dir.FindBestAxisVectors(AY, AZ);
			const float R = Thick * 0.5f;
			const FVector Sh = Root + Dir * (Len * 0.8f), Tp = Root + Dir * Len;
			const FColor C0 = FWRToolMesh::Pack(Base, 0.3f), C1 = FWRToolMesh::Pack(Mid, 0.75f), C2 = FWRToolMesh::Pack(Tip, 1.f);
			FVector Ring0[6], Ring1[6];
			for (int32 k = 0; k < 6; ++k)
			{
				const float A = FMath::DegreesToRadians(Turn + 60.f * k);
				const FVector O = AY * FMath::Cos(A) + AZ * FMath::Sin(A);
				Ring0[k] = Root + O * R * 0.92f;
				Ring1[k] = Sh + O * R;
			}
			for (int32 k = 0; k < 6; ++k)
			{
				const int32 k1 = (k + 1) % 6;
				const FVector Out = ((Ring1[k] + Ring1[k1]) * 0.5f - Sh).GetSafeNormal();
				Tri(Ring0[k], Ring0[k1], Ring1[k1], C0, C0, C1, Out);
				Tri(Ring0[k], Ring1[k1], Ring1[k], C0, C1, C1, Out);
				const FVector OutT = (((Ring1[k] + Ring1[k1]) * 0.5f - Sh).GetSafeNormal() + Dir * 0.6f).GetSafeNormal();
				Tri(Ring1[k], Ring1[k1], Tp, C1, C1, C2, OutT);
			}
		}
	};
}

AWRCrystalCaves::AWRCrystalCaves()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

float AWRCrystalCaves::CubeSize()
{
	return FMath::Max(50.f, WRTune(TEXT("crystalWorld.caves.cell"), 125.f)) * FMath::Max(8, int32(WRTune(TEXT("crystalWorld.caves.cells"), 25.f)));
}

void AWRCrystalCaves::BeginPlay()
{
	Super::BeginPlay();
	Cell = FMath::Max(50.f, WRTune(TEXT("crystalWorld.caves.cell"), 125.f));
	Cells = FMath::Max(8, int32(WRTune(TEXT("crystalWorld.caves.cells"), 25.f)));
	WRCaveSkin::Prepare();
	if (GetNetMode() != NM_DedicatedServer)
	{
		RockMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_CrystalRock.M_CrystalRock"));
		if (!RockMat) UE_LOG(LogWildreach, Warning, TEXT("CRYSTAL caves: /Game/Terrain/M_CrystalRock is missing (Tools/terrain/build_cave_rock_materials.py): the rock draws in M_HeldTool"));
	}
	QueueCubes();
}

void AWRCrystalCaves::QueueCubes()
{
	using namespace WRCrystalCavesImpl;
	const FWRCrystalData& D = FWRCrystalData::Get();
	if (!D.bLoaded) return;
	// What the workers read: this map's content and the ground over it (a map file: the map's own land, no Wasteland).
	Data = &D;
	GroundL = D.GroundLand();
	WasteL = D.bMapFile ? nullptr : Waste();
	const float S = Cell * Cells;
	TSet<FIntVector> Set;
	for (int32 s = 0; s < D.NumShapes(); ++s)
	{
		const FBox B = D.ShapeBounds(s).ExpandBy(Cell * 2.f);
		const FIntVector A(FMath::FloorToInt(B.Min.X / S), FMath::FloorToInt(B.Min.Y / S), FMath::FloorToInt(B.Min.Z / S));
		const FIntVector Z(FMath::FloorToInt(B.Max.X / S), FMath::FloorToInt(B.Max.Y / S), FMath::FloorToInt(B.Max.Z / S));
		for (int32 z = A.Z; z <= Z.Z; ++z) for (int32 y = A.Y; y <= Z.Y; ++y) for (int32 x = A.X; x <= Z.X; ++x) Set.Add(FIntVector(x, y, z));
	}
	for (int32 h = 0; h < D.Halls.Num(); ++h)
	{
		const FName K = D.Halls[h].Kind;
		if (K == TEXT("geode") || K == TEXT("beams") || K == TEXT("prism") || K == TEXT("alcove")) HallOrder.Add(h);
	}
	if (D.bMapFile)
	{
		// A map file (the round island): the cubes are only known here; Refresh builds those near a player, nearest first.
		bStream = true;
		Keys = Set.Array();
		Keys.Sort([](const FIntVector& A, const FIntVector& B) { return A.Z != B.Z ? A.Z < B.Z : A.Y != B.Y ? A.Y < B.Y : A.X < B.X; });
		KeyIndex.Reserve(Keys.Num());
		for (int32 i = 0; i < Keys.Num(); ++i) KeyIndex.Add(Keys[i], i);
		KeyState.Init(0, Keys.Num());
		KeyMesh.SetNum(Keys.Num());
		KeyFarSince.Init(-1.0, Keys.Num());
		bQueued = true;
		UE_LOG(LogWildreach, Log, TEXT("CRYSTAL caves: %d rock cubes of %.0f m and %d linings, built within %.0f m of a player and let go past %.0f m (Data/%s)"),
			Keys.Num(), S / 100.f, HallOrder.Num(), WRTune(TEXT("crystalCaves.streamIn"), 30000.f) / 100.f, WRTune(TEXT("crystalCaves.streamOut"), 42000.f) / 100.f, *D.File);
		return;
	}
	Queue = Set.Array();
	// The descents and the camps' ways down first (where a newcomer goes in), then outward.
	FVector Focus = D.CaveBounds.GetCenter();
	if (const FWRCrystalData::FDescent* Dn = D.Descents.Num() ? &D.Descents[0] : nullptr) Focus = Dn->At;
	Queue.Sort([S, Focus](const FIntVector& A, const FIntVector& B)
	{
		const FVector CA((A.X + 0.5f) * S, (A.Y + 0.5f) * S, (A.Z + 0.5f) * S), CB((B.X + 0.5f) * S, (B.Y + 0.5f) * S, (B.Z + 0.5f) * S);
		return FVector::DistSquared(CA, Focus) < FVector::DistSquared(CB, Focus);
	});
	bQueued = true;
	UE_LOG(LogWildreach, Log, TEXT("CRYSTAL caves: %d rock cubes of %.0f m and %d linings to build"), Queue.Num(), S / 100.f, HallOrder.Num());
}

bool AWRCrystalCaves::IsBuiltAt(const FVector& World) const
{
	const float S = Cell * Cells;
	return Done.Contains(FIntVector(FMath::FloorToInt(World.X / S), FMath::FloorToInt(World.Y / S), FMath::FloorToInt(World.Z / S)));
}

UMaterialInstanceDynamic* AWRCrystalCaves::HallGlow(int32 Hall) const
{
	const TObjectPtr<UMaterialInstanceDynamic>* M = Glows.Find(Hall);
	return M ? M->Get() : nullptr;
}

void AWRCrystalCaves::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bQueued) return;
	// The cubes' fields are worked out on worker threads (a few in flight); the game thread only turns finished ones
	// into meshes, inside a time budget a frame, so loading in never stalls the frame (WRCaveBuild.h).
	const double Budget = WRTune(TEXT("crystalWorld.caves.msPerFrame"), 6.f) / 1000.0;
	const double Start = FPlatformTime::Seconds();
	if (bStream) { StepStream(DeltaSeconds, Start, Budget); return; }
	for (int32 i = 0; i < InFlight.Num() && FPlatformTime::Seconds() - Start < Budget;)
	{
		if (!InFlight[i].Task.IsCompleted()) { ++i; continue; }
		const FWRCaveMeshPtr M = InFlight[i].Mesh;
		InFlight.RemoveAtSwap(i);
		if (M.IsValid()) { FinishCube(*M); Done.Add(M->Key); }
	}
	const int32 MaxInFlight = FMath::Max(1, int32(WRTune(TEXT("crystalWorld.caves.inFlight"), 4.f)));
	const float GroundSkin = WRTune(TEXT("crystalWorld.caves.groundSkin"), 120.f);
	while (Next < Queue.Num() && InFlight.Num() < MaxInFlight) Launch(Queue[Next++], GroundSkin);
	if (Next >= Queue.Num() && InFlight.Num() == 0 && GetNetMode() != NM_DedicatedServer)
	{
		while (NextHall < HallOrder.Num() && FPlatformTime::Seconds() - Start < Budget) BuildLining(HallOrder[NextHall++]);
	}
	else if (Next >= Queue.Num() && InFlight.Num() == 0) NextHall = HallOrder.Num();
	if (IsBuilt())
	{
		SetActorTickEnabled(false);
		UE_LOG(LogWildreach, Log, TEXT("CRYSTAL caves built: %d rock meshes, %d linings"), Rock.Num(), Linings.Num());
	}
}

void AWRCrystalCaves::Launch(const FIntVector& Key, float GroundSkin)
{
	FWRCaveMeshPtr M = MakeShared<FWRCaveMesh, ESPMode::ThreadSafe>();
	M->Key = Key;
	const float C = Cell;
	const int32 N = Cells;
	const FVector Loc = GetActorLocation();
	const FWRCrystalData* D = Data;
	const FWRLandDef* L = GroundL;
	const FWRLandDef* W = WasteL;
	FWRCaveJob& J = InFlight.AddDefaulted_GetRef();
	J.Mesh = M;
	J.Task = UE::Tasks::Launch(UE_SOURCE_LOCATION, [M, D, L, W, C, N, Loc, GroundSkin]() { ComputeCube(*D, L, W, M->Key, C, N, Loc, GroundSkin, *M); });
}

void AWRCrystalCaves::EndPlay(const EEndPlayReason::Type Reason)
{
	// The workers only touch their own result and the static crystal data; wait for them so none outlives the world.
	for (FWRCaveJob& J : InFlight) J.Task.Wait();
	InFlight.Reset();
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- the streamed rock (a map file)

void AWRCrystalCaves::Gather(TArray<FVector>& Players, TArray<FVector>& Bodies, TArray<FVector>& Views, TArray<FVector>& Stand) const
{
	const UWorld* W = GetWorld();
	if (!W) return;
	const bool bServer = GetNetMode() != NM_Client;
	for (FConstPlayerControllerIterator It = W->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		if (!PC) continue;
		const APawn* P = PC->GetPawn();
		if (PC->IsLocalController())
		{
			// This machine's view (a free camera, a spectator) and its body: the rock round both, and the linings.
			FVector V;
			FRotator R;
			PC->GetPlayerViewPoint(V, R);
			Players.Add(V);
			Views.Add(V);
			if (P) { Players.Add(P->GetActorLocation()); Views.Add(P->GetActorLocation()); Stand.Add(P->GetActorLocation()); }
		}
		else if (bServer && P)
		{
			// The server stands everyone on it: every player's body.
			Players.Add(P->GetActorLocation());
			Stand.Add(P->GetActorLocation());
		}
	}
	// The server's other bodies in the caves (a boss in its hall, a tamed beast left in one, a wild one that walked in):
	// the cubes round each are kept, so nothing anyone isn't watching falls through a floor that was let go. (In the
	// caves' air only: the wildlife on the ground over them stands on the land.)
	if (!bServer || !Data) return;
	const FBox Caves = Data->CaveBounds.ExpandBy(Cell * Cells);
	for (TActorIterator<APawn> It(W); It; ++It)
	{
		if (It->IsPlayerControlled()) continue;
		const FVector P = It->GetActorLocation();
		if (Caves.IsInsideOrOn(P) && Data->Air(P) < 500.f) { Bodies.Add(P); Stand.Add(P); }
	}
}

void AWRCrystalCaves::Refresh()
{
	const FWRCrystalData* D = Data;
	UWorld* World = GetWorld();
	if (!D || !World) return;
	TArray<FVector> Players, Bodies, Views, Stand;
	Gather(Players, Bodies, Views, Stand);
	const double Now = World->GetTimeSeconds();
	const float In = FMath::Max(1000.f, WRTune(TEXT("crystalCaves.streamIn"), 30000.f));
	const float Out = FMath::Max(In, WRTune(TEXT("crystalCaves.streamOut"), 42000.f));
	const float Linger = FMath::Max(0.f, WRTune(TEXT("crystalCaves.streamLinger"), 20.f));
	const double In2 = double(In) * In, Out2 = double(Out) * Out;
	const float S = Cell * Cells;
	// Nobody may stand on nothing: the cube a body is in and the one under its feet are built now if they aren't yet (a
	// teleport, a respawn at a bed in a hall, a beast that walked into a cube nobody wanted), a few at a time.
	int32 NowLeft = FMath::Max(0, int32(WRTune(TEXT("crystalCaves.standNow"), 4.f)));
	for (const FVector& P : Stand)
	{
		for (const float Dz : { 0.f, -300.f })
		{
			const FIntVector K(FMath::FloorToInt(P.X / S), FMath::FloorToInt(P.Y / S), FMath::FloorToInt((P.Z + Dz) / S));
			const int32* Ix = KeyIndex.Find(K);
			if (!Ix || KeyState[*Ix] >= 2 || NowLeft <= 0) continue;
			BuildNow(*Ix);
			--NowLeft;
		}
	}
	const auto BoxOf = [S](const FIntVector& K) { const FVector Lo(K.X * S, K.Y * S, K.Z * S); return FBox(Lo, Lo + FVector(S)); };
	// The cubes a body holds: its own and any touching within a few cells of it (its floor may be the next one down).
	TSet<int32> Held;
	const double Hold2 = FMath::Square(double(Cell) * 4.0);
	for (const FVector& P : Bodies)
	{
		const FIntVector C(FMath::FloorToInt(P.X / S), FMath::FloorToInt(P.Y / S), FMath::FloorToInt(P.Z / S));
		for (int32 dz = -1; dz <= 1; ++dz) for (int32 dy = -1; dy <= 1; ++dy) for (int32 dx = -1; dx <= 1; ++dx)
		{
			const FIntVector K = C + FIntVector(dx, dy, dz);
			if (const int32* Ix = KeyIndex.Find(K); Ix && BoxOf(K).ComputeSquaredDistanceToPoint(P) <= Hold2) Held.Add(*Ix);
		}
	}
	// Every cube: wanted (within reach of a player, or held), or let go once it has been out of everyone's reach a while.
	TArray<TPair<double, int32>> Near;
	int32 NumBuilt = 0;
	for (int32 i = 0; i < Keys.Num(); ++i)
	{
		const bool bHeld = Held.Contains(i);
		double Best = TNumericLimits<double>::Max();
		if (!bHeld)
		{
			const FBox B = BoxOf(Keys[i]);
			for (const FVector& P : Players) Best = FMath::Min(Best, double(B.ComputeSquaredDistanceToPoint(P)));
		}
		else Best = 0.0;
		const uint8 St = KeyState[i];
		if (St == 0 && Best <= In2) Near.Add({ Best, i });
		if (St != 2) continue;
		if (Best <= Out2) KeyFarSince[i] = -1.0;
		else if (KeyFarSince[i] < 0.0) KeyFarSince[i] = Now;
		else if (Now - KeyFarSince[i] >= Linger) { DropCube(i); continue; }
		++NumBuilt;
	}
	Near.Sort([](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key < B.Key; });
	WantCubes.Reset(Near.Num());
	for (const TPair<double, int32>& N : Near) WantCubes.Add(N.Value);
	NextWant = 0;
	// The linings: what this machine draws, round its own view.
	int32 NumLinings = 0;
	if (GetNetMode() != NM_DedicatedServer)
	{
		TArray<TPair<double, int32>> NearH;
		for (const int32 h : HallOrder)
		{
			const FBox B = D->ShapeBounds(h);
			double Best = TNumericLimits<double>::Max();
			for (const FVector& V : Views) Best = FMath::Min(Best, double(B.ComputeSquaredDistanceToPoint(V)));
			if (!Linings.Contains(h))
			{
				if (Best <= In2 && !NoLining.Contains(h)) NearH.Add({ Best, h });
				continue;
			}
			double& Far = LiningFarSince.FindOrAdd(h, -1.0);
			if (Best <= Out2) Far = -1.0;
			else if (Far < 0.0) Far = Now;
			else if (Now - Far >= Linger) { DropLining(h); Far = -1.0; continue; }
			++NumLinings;
		}
		NearH.Sort([](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key < B.Key; });
		WantHalls.Reset(NearH.Num());
		for (const TPair<double, int32>& N : NearH) WantHalls.Add(N.Value);
		NextWantHall = 0;
	}
	// Now and then, what stands (only when it changed).
	if (Now >= StreamLogAt && NumBuilt != StreamLogged)
	{
		StreamLogAt = Now + 30.0;
		StreamLogged = NumBuilt;
		UE_LOG(LogWildreach, Log, TEXT("CRYSTAL caves streaming: %d of %d cubes standing (%d built, %d let go so far), %d linings, %d to build, %d players, %d other bodies"),
			NumBuilt, Keys.Num(), Built, Dropped, NumLinings, WantCubes.Num(), Players.Num(), Bodies.Num());
	}
}

void AWRCrystalCaves::StepStream(float DeltaSeconds, double Start, double Budget)
{
	// Finished cubes become meshes inside the frame's budget, as on the Old Island; then a few times a second which are
	// wanted and which let go; then the workers take the nearest wanted ones.
	for (int32 i = 0; i < InFlight.Num() && FPlatformTime::Seconds() - Start < Budget;)
	{
		if (!InFlight[i].Task.IsCompleted()) { ++i; continue; }
		const FWRCaveMeshPtr M = InFlight[i].Mesh;
		InFlight.RemoveAtSwap(i);
		const int32* Ix = M.IsValid() ? KeyIndex.Find(M->Key) : nullptr;
		if (Ix) PlaceCube(*Ix, *M, false);
	}
	StreamClock -= DeltaSeconds;
	if (StreamClock <= 0.f)
	{
		StreamClock = FMath::Max(0.05f, WRTune(TEXT("crystalCaves.streamEvery"), 0.25f));
		Refresh();
	}
	const int32 MaxInFlight = FMath::Max(1, int32(WRTune(TEXT("crystalWorld.caves.inFlight"), 4.f)));
	const float GroundSkin = WRTune(TEXT("crystalWorld.caves.groundSkin"), 120.f);
	while (NextWant < WantCubes.Num() && InFlight.Num() < MaxInFlight)
	{
		const int32 i = WantCubes[NextWant++];
		if (KeyState[i] != 0) continue;
		KeyState[i] = 1;
		Launch(Keys[i], GroundSkin);
	}
	if (GetNetMode() == NM_DedicatedServer) return;
	while (NextWantHall < WantHalls.Num() && FPlatformTime::Seconds() - Start < Budget)
	{
		const int32 h = WantHalls[NextWantHall++];
		if (!Linings.Contains(h) && !NoLining.Contains(h)) BuildLining(h);
	}
}

void AWRCrystalCaves::PlaceCube(int32 Index, const FWRCaveMesh& M, bool bNow)
{
	UProceduralMeshComponent* Mesh = FinishCube(M, bNow);
	KeyState[Index] = Mesh ? 2 : 3;
	KeyMesh[Index] = Mesh;
	KeyFarSince[Index] = -1.0;
	Done.Add(M.Key);
	Built += Mesh ? 1 : 0;
}

void AWRCrystalCaves::BuildNow(int32 Index)
{
	if (!Data) return;
	// At a worker already: wait for it (it is part done).
	if (KeyState[Index] == 1)
	{
		for (int32 j = 0; j < InFlight.Num(); ++j)
		{
			if (!InFlight[j].Mesh.IsValid() || InFlight[j].Mesh->Key != Keys[Index]) continue;
			InFlight[j].Task.Wait();
			const FWRCaveMeshPtr M = InFlight[j].Mesh;
			InFlight.RemoveAtSwap(j);
			PlaceCube(Index, *M, true);
			return;
		}
	}
	FWRCaveMesh M;
	M.Key = Keys[Index];
	ComputeCube(*Data, GroundL, WasteL, M.Key, Cell, Cells, GetActorLocation(), WRTune(TEXT("crystalWorld.caves.groundSkin"), 120.f), M);
	PlaceCube(Index, M, true);
}

void AWRCrystalCaves::DropCube(int32 Index)
{
	// Let go: its mesh and collision go (nothing else holds it: the rock array is the only list of them).
	if (UProceduralMeshComponent* M = KeyMesh[Index].Get())
	{
		Rock.RemoveSingleSwap(M);
		M->DestroyComponent();
	}
	KeyMesh[Index] = nullptr;
	KeyState[Index] = 0;
	KeyFarSince[Index] = -1.0;
	Done.Remove(Keys[Index]);
	++Dropped;
}

void AWRCrystalCaves::DropLining(int32 Hall)
{
	// Its glow goes with it (the crystal world asks HallGlow each frame and skips a hall without one); its clusters stay,
	// where the hall's lights stand, so they are where they were when it comes back.
	if (UProceduralMeshComponent* P = Linings.FindRef(Hall)) P->DestroyComponent();
	Linings.Remove(Hall);
	Glows.Remove(Hall);
}

UProceduralMeshComponent* AWRCrystalCaves::FinishCube(const FWRCaveMesh& M, bool bNow)
{
	if (M.Tris.Num() == 0 && M.LipTris.Num() == 0) return nullptr;
	UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(this);
	Mesh->SetupAttachment(RootComponent);
	Mesh->bUseAsyncCooking = !bNow;
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
	Mesh->SetCollisionObjectType(ECC_WorldStatic);
	Mesh->SetCanEverAffectNavigation(false);
	int32 Section = 0;
	if (M.Tris.Num() > 0)
	{
		// The rock in its own material (M_CrystalRock: its look in the vertex colour and UV1-3; M_HeldTool if it isn't built).
		if (RockMat && M.UV1.Num() == M.Verts.Num()) Mesh->CreateMeshSection(Section, M.Verts, M.Tris, M.Normals, M.UVs, M.UV1, M.UV2, M.UV3, M.Colours, TArray<FProcMeshTangent>(), true);
		else Mesh->CreateMeshSection(Section, M.Verts, M.Tris, M.Normals, M.UVs, M.Colours, TArray<FProcMeshTangent>(), true);
		Mesh->SetMaterial(Section++, RockMat ? RockMat.Get() : FWRToolMesh::Material());
	}
	if (M.LipTris.Num() > 0)
	{
		// The lip as the land draws its ground: its material and vertex data (WRCaveSkin.h, WRLand BuildChunk).
		if (!LipMat && GroundL)
		{
			for (TActorIterator<AWRLand> It(GetWorld()); It; ++It) if (It->LandId == GroundL->Id) { LipMat = It->GroundLook(); break; }
		}
		TArray<FProcMeshTangent> Tangents;
		Tangents.Reserve(M.LipTangentX.Num());
		for (const FVector& T : M.LipTangentX) Tangents.Add(FProcMeshTangent(T, false));
		if (GroundL && GroundL->bLayered) Mesh->CreateMeshSection_LinearColor(Section, M.LipVerts, M.LipTris, M.LipNormals, M.LipUV0, M.LipUV1, M.LipUV2, M.LipUV3, M.LipColours, Tangents, true);
		else Mesh->CreateMeshSection_LinearColor(Section, M.LipVerts, M.LipTris, M.LipNormals, M.LipUV0, M.LipColours, Tangents, true);
		Mesh->SetMaterial(Section, LipMat ? LipMat.Get() : FWRToolMesh::Material());
	}
	Mesh->SetCullDistance(WRTune(TEXT("crystalWorld.caves.cullDistance"), 30000.f));
	Mesh->RegisterComponent();
	Rock.Add(Mesh);
	return Mesh;
}

void AWRCrystalCaves::ComputeCube(const FWRCrystalData& D, const FWRLandDef* L, const FWRLandDef* W, const FIntVector& Key, float Cell, int32 Cells, const FVector& ActorLoc, float GroundSkin, FWRCaveMesh& Out)
{
	using namespace WRCrystalCavesImpl;
	const float S = Cell * Cells;
	const FVector O(Key.X * S, Key.Y * S, Key.Z * S);
	TArray<int32> Shapes;
	D.ShapesIn(FBox(O - FVector(Cell * 2.f), O + FVector(S + Cell * 2.f)), Shapes);
	if (Shapes.Num() == 0) return;
	const int32 NS = Cells + 3, NC = Cells + 2;
	// The ground over each column of samples (only matters where a cube reaches up near it: a mouth).
	TArray<float> Ground;
	Ground.SetNumUninitialized(NS * NS);
	float MinGround = 1.0e9f;
	for (int32 j = 0; j < NS; ++j) for (int32 i = 0; i < NS; ++i)
	{
		const float G = GroundZ(L, W, O.X + (i - 1) * Cell, O.Y + (j - 1) * Cell);
		Ground[j * NS + i] = G;
		MinGround = FMath::Min(MinGround, G);
	}
	const bool bNearGround = O.Z + S + Cell * 2.f > MinGround - 400.f;
	const bool bLip = bNearGround && W == nullptr && WRCaveSkin::HasLip(L);
	// The field at any point (the grid's samples, and the normals' differences round each vertex).
	const auto Field = [&](const FVector& P, float GroundAt)
	{
		float V = 1.0e6f;
		for (int32 s : Shapes) V = FMath::Min(V, D.ShapeAir(s, P));
		// The open air over the ground is air too (negative above it), so a mouth's rock rolls into the ground.
		if (bNearGround) V = FMath::Min(V, GroundAt - float(P.Z));
		return V;
	};
	TArray<float> F;
	F.SetNumUninitialized(NS * NS * NS);
	ParallelFor(NS, [&](int32 k)
	{
		for (int32 j = 0; j < NS; ++j) for (int32 i = 0; i < NS; ++i)
		{
			const FVector P = O + FVector((i - 1) * Cell, (j - 1) * Cell, (k - 1) * Cell);
			F[(k * NS + j) * NS + i] = Field(P, Ground[j * NS + i]);
		}
	});
	const auto Fv = [&](int32 i, int32 j, int32 k) { return F[((k + 1) * NS + (j + 1)) * NS + (i + 1)]; };
	// Surface nets: one vertex in every cell the surface crosses, at the mean of its edges' crossings.
	TArray<int32> CellVert;
	CellVert.Init(INDEX_NONE, NC * NC * NC);
	TArray<FVector> Verts, Normals;
	TArray<FColor> Colours;
	TArray<FVector2D> UVs, UV1, UV2, UV3;
	TArray<float> Depth;
	TArray<bool> LandAll;   // the land draws all round this vertex: a quad with all four such is the land's
	static const int32 Corner[8][3] = { {0,0,0},{1,0,0},{0,1,0},{1,1,0},{0,0,1},{1,0,1},{0,1,1},{1,1,1} };
	static const int32 Edge[12][2] = { {0,1},{2,3},{4,5},{6,7},{0,2},{1,3},{4,6},{5,7},{0,4},{1,5},{2,6},{3,7} };
	for (int32 k = -1; k <= Cells; ++k) for (int32 j = -1; j <= Cells; ++j) for (int32 i = -1; i <= Cells; ++i)
	{
		float Cv[8];
		int32 Neg = 0;
		for (int32 c = 0; c < 8; ++c) { Cv[c] = Fv(i + Corner[c][0], j + Corner[c][1], k + Corner[c][2]); Neg += Cv[c] < 0.f; }
		if (Neg == 0 || Neg == 8) continue;
		FVector Sum = FVector::ZeroVector;
		int32 Cnt = 0;
		for (int32 e = 0; e < 12; ++e)
		{
			const float A = Cv[Edge[e][0]], B = Cv[Edge[e][1]];
			if ((A < 0.f) == (B < 0.f)) continue;
			const float T = A / (A - B);
			const FVector PA(Corner[Edge[e][0]][0], Corner[Edge[e][0]][1], Corner[Edge[e][0]][2]);
			const FVector PB(Corner[Edge[e][1]][0], Corner[Edge[e][1]][1], Corner[Edge[e][1]][2]);
			Sum += FMath::Lerp(PA, PB, T);
			++Cnt;
		}
		const FVector Local = FVector(i, j, k) + Sum / FMath::Max(1, Cnt);
		FVector P = O + Local * Cell;
		const float Gz = GroundZ(L, W, P.X, P.Y);
		// The normal points into the air (down the field's slope): the field's own differences half a cell either side of
		// the vertex, the same for a vertex its neighbour cube makes (the cell's corner differences changed from cell to
		// cell, and the rock read as flat facets).
		const float H = Cell * 0.5f;
		const auto Gnd = [&](float X, float Y) { return bNearGround ? GroundZ(L, W, X, Y) : 0.f; };
		FVector Nrm = -FVector(
			Field(P + FVector(H, 0, 0), Gnd(P.X + H, P.Y)) - Field(P - FVector(H, 0, 0), Gnd(P.X - H, P.Y)),
			Field(P + FVector(0, H, 0), Gnd(P.X, P.Y + H)) - Field(P - FVector(0, H, 0), Gnd(P.X, P.Y - H)),
			Field(P + FVector(0, 0, H), Gz) - Field(P - FVector(0, 0, H), Gz));
		if (!Nrm.Normalize())
		{
			const FVector G(
				(Cv[1] - Cv[0]) + (Cv[3] - Cv[2]) + (Cv[5] - Cv[4]) + (Cv[7] - Cv[6]),
				(Cv[2] - Cv[0]) + (Cv[3] - Cv[1]) + (Cv[6] - Cv[4]) + (Cv[7] - Cv[5]),
				(Cv[4] - Cv[0]) + (Cv[5] - Cv[1]) + (Cv[6] - Cv[2]) + (Cv[7] - Cv[3]));
			Nrm = (-G).GetSafeNormal();
		}
		// (a vertex where both are flat had no normal at all: its triangles drew as white flakes; up, and counted)
		if (Nrm.IsNearlyZero() || Nrm.ContainsNaN()) { Nrm = FVector::UpVector; ++GWRCaveZeroNormals; if (GWRCaveZeroNormals <= 12) UE_LOG(LogWildreach, Log, TEXT("CAVE zero normal at %s"), *P.ToString()); }
		int32 Near = INDEX_NONE;
		float Best = 1.0e9f;
		for (int32 s : Shapes) { const float A = D.ShapeAir(s, P); if (A < Best) { Best = A; Near = s; } }
		const float GroundTerm = Gz - float(P.Z);
		// The ground's skin (its term the nearer to zero, not a cave's wall) lying on ground the land draws itself is the
		// land's: sunk a little under it (the land wins where both are); kept unless the land draws all round it as far as
		// a quad of the skin reaches, so the land's stepped edge round a hole always lies over skin.
		bool bAll = false;
		if (bNearGround)
		{
			const bool bGroundSkin = Best > GroundTerm + 5.f || (Nrm.Z > 0.7f && FMath::Abs(GroundTerm) < 30.f);
			const bool bUnderLand = bGroundSkin && FMath::Abs(GroundTerm) < GroundSkin && LandDraws(L, W, P.X, P.Y);
			bAll = bUnderLand && (!bLip || WRCaveSkin::LandAround(L, P.X, P.Y, Cell * 2.f));
			if (bUnderLand && bLip) P.Z -= 4.f / FMath::Max(0.3f, float(Nrm.Z));
		}
		CellVert[((k + 1) * NC + (j + 1)) * NC + (i + 1)] = Verts.Num();
		Verts.Add(P - ActorLoc);
		Normals.Add(Nrm);
		UVs.Add(FVector2D(P.X / 400.f, P.Y / 400.f));
		Depth.Add(GroundTerm);
		LandAll.Add(bAll);
		float Gloss = 0.5f;
		FCrLook Look;
		const FLinearColor C = RockColour(D, Near, P, Nrm, Gz, Gloss, Look);
		Colours.Add(FWRToolMesh::Pack(C, 1.f - Gloss));
		UV1.Add(FVector2D(Look.Up, Look.Druse));
		UV2.Add(FVector2D(Look.Agate, Look.Courses));
		UV3.Add(FVector2D(Look.Bands, Look.Glitter));
	}
	const auto CV = [&](int32 i, int32 j, int32 k) { return CellVert[((k + 1) * NC + (j + 1)) * NC + (i + 1)]; };
	TArray<int32> Tris;
	const auto Quad = [&](int32 A, int32 B, int32 C, int32 E, const FVector& RockDir)
	{
		if (A < 0 || B < 0 || C < 0 || E < 0) return;
		// The skin that lies on ground a land draws all round is that land's (dropped here, so nothing doubles up).
		if (bLip) { if (LandAll[A] && LandAll[B] && LandAll[C] && LandAll[E]) return; }
		else
		{
			const FVector Mid = (Verts[A] + Verts[B] + Verts[C] + Verts[E]) * 0.25f + ActorLoc;
			if (bNearGround && FMath::Abs(Mid.Z - GroundZ(L, W, Mid.X, Mid.Y)) < GroundSkin && LandDraws(L, W, Mid.X, Mid.Y)) return;
		}
		// Unreal draws the side where the stored order's cross points away from the viewer (who is in the air).
		// Each triangle faces the air on its own, judged by the surface's own normal at its corners (toward the air), as the
		// island's caves (WRLandCaves): judged by the quad's first triangle against its edge's axis, a folded quad's turned
		// whole or half, and showed as a white flake of sky through the wall.
		const auto Tri = [&](int32 X, int32 Y, int32 Z)
		{
			const FVector Air = Normals[X] + Normals[Y] + Normals[Z];
			const FVector Toward = Air.IsNearlyZero() ? -RockDir : Air;
			if (FVector::DotProduct(FVector::CrossProduct(Verts[Y] - Verts[X], Verts[Z] - Verts[X]), -Toward) >= 0.f) Tris.Append({ X, Y, Z });
			else Tris.Append({ X, Z, Y });
		};
		Tri(A, B, C);
		Tri(A, C, E);
	};
	for (int32 k = 0; k < Cells; ++k) for (int32 j = 0; j < Cells; ++j) for (int32 i = 0; i < Cells; ++i)
	{
		const float V0 = Fv(i, j, k);
		const float Sign = V0 < 0.f ? 1.f : -1.f;   // from the air at p0 the rock lies along +axis
		if ((V0 < 0.f) != (Fv(i + 1, j, k) < 0.f)) Quad(CV(i, j - 1, k - 1), CV(i, j, k - 1), CV(i, j, k), CV(i, j - 1, k), FVector(Sign, 0.f, 0.f));
		if ((V0 < 0.f) != (Fv(i, j + 1, k) < 0.f)) Quad(CV(i - 1, j, k - 1), CV(i - 1, j, k), CV(i, j, k), CV(i, j, k - 1), FVector(0.f, Sign, 0.f));
		if ((V0 < 0.f) != (Fv(i, j, k + 1) < 0.f)) Quad(CV(i - 1, j - 1, k), CV(i, j - 1, k), CV(i, j, k), CV(i - 1, j, k), FVector(0.f, 0.f, Sign));
	}
	if (Tris.Num() == 0) return;
	Out.Verts = MoveTemp(Verts);
	Out.Normals = MoveTemp(Normals);
	Out.UVs = MoveTemp(UVs);
	Out.Colours = MoveTemp(Colours);
	Out.UV1 = MoveTemp(UV1);
	Out.UV2 = MoveTemp(UV2);
	Out.UV3 = MoveTemp(UV3);
	// The rock, and round a hole in the ground the lip in the land's look (WRCaveSkin.h).
	WRCaveSkin::SplitLip(bLip ? L : nullptr, Out, Depth, Tris, ActorLoc);
}

void AWRCrystalCaves::BuildLining(int32 Hall)
{
	using namespace WRCrystalCavesImpl;
	const FWRCrystalData& D = FWRCrystalData::Get();
	if (!D.Halls.IsValidIndex(Hall)) return;
	const FWRCrystalData::FHall& H = D.Halls[Hall];
	FRandomStream R(int32(GetTypeHash(H.Id.ToString())) & 0x7fffffff);
	const FVector C = H.Centre();
	const FVector Rad(H.Rx, H.Ry, H.Rz());
	// Clusters by wall area (crystal 2.2: points 0.5-2 m long, clusters of 3-9 round a common root).
	const float A = 4.f * PI * FMath::Pow((FMath::Pow(Rad.X * Rad.Y, 1.6f) + FMath::Pow(Rad.X * Rad.Z, 1.6f) + FMath::Pow(Rad.Y * Rad.Z, 1.6f)) / 3.f, 1.f / 1.6f) / 10000.f;
	const bool bSelenite = H.Zone == TEXT("C3");
	// (a geode's walls are crystal all over now, M_CrystalRock's druse: its clusters twice as many and never small, the big
	// points standing out of the carpet of small ones)
	const bool bGeode = H.Kind == TEXT("geode");
	const float PerM2 = WRTune(bSelenite ? TEXT("crystalWorld.lining.selenitePerM2") : TEXT("crystalWorld.lining.clustersPerM2"), bSelenite ? 0.012f : 0.03f) * (bGeode && !bSelenite ? 2.f : 1.f);
	const int32 Want = FMath::Clamp(int32(A * 0.7f * PerM2), 6, int32(WRTune(TEXT("crystalWorld.lining.maxClusters"), 260.f)));
	const float Size = FMath::Clamp(FMath::Min(H.Rx, H.Ry) / 2500.f, bGeode ? 0.85f : 0.45f, 1.6f);
	FLinearColor Base = Lin(62, 34, 102), Mid = Lin(107, 63, 160), Tip = Lin(205, 184, 242);
	FLinearColor GlowCol = Lin(158, 108, 255);
	if (bSelenite) { Base = Lin(196, 192, 182); Mid = Lin(232, 228, 216); Tip = Lin(246, 244, 238); GlowCol = Lin(255, 236, 196); }
	else if (H.Zone == TEXT("C4")) { Base = Lin(120, 110, 150); Mid = Lin(200, 190, 240); Tip = Lin(216, 208, 255); GlowCol = Lin(216, 208, 255); }
	FLining M;
	TArray<TPair<float, FVector>> Big;
	int32 Made = 0;
	for (int32 Try = 0; Try < Want * 4 && Made < Want; ++Try)
	{
		// A direction weighted to the dome (most on the walls and ceiling, a few round the floor's edge).
		const float Az = R.FRandRange(0.f, 2.f * PI);
		const float El = FMath::Asin(R.FRandRange(-0.25f, 1.f));
		const FVector U(FMath::Cos(El) * FMath::Cos(Az), FMath::Cos(El) * FMath::Sin(Az), FMath::Sin(El));
		const FVector Ud = FVector(FRotator(0.f, H.Yaw, 0.f).RotateVector(FVector(U.X * Rad.X, U.Y * Rad.Y, U.Z * Rad.Z))).GetSafeNormal();
		const float MaxR = FMath::Max3(Rad.X, Rad.Y, Rad.Z) * 1.4f;
		float Lo = 0.f, Hi = -1.f;
		for (float T = 100.f; T < MaxR; T += 60.f)
		{
			if (D.Air(C + Ud * T) >= 0.f) { Hi = T; break; }
			Lo = T;
		}
		if (Hi < 0.f) continue;
		for (int32 b = 0; b < 7; ++b) { const float Md = (Lo + Hi) * 0.5f; (D.Air(C + Ud * Md) >= 0.f ? Hi : Lo) = Md; }
		const FVector W = C + Ud * Lo;
		int32 Near = INDEX_NONE;
		D.Air(W, &Near);
		if (Near != Hall) continue;   // a tube's mouth or a shaft: no lining there
		const FVector G(D.Air(W + FVector(30, 0, 0)) - D.Air(W - FVector(30, 0, 0)), D.Air(W + FVector(0, 30, 0)) - D.Air(W - FVector(0, 30, 0)), D.Air(W + FVector(0, 0, 30)) - D.Air(W - FVector(0, 0, 30)));
		const FVector Nrm = (-G).GetSafeNormal();
		if (Nrm.IsNearlyZero()) continue;
		// Never on the floor you walk (it would trip you): only where the wall meets it.
		if (W.Z < H.At.Z + 150.f && Nrm.Z > 0.45f) continue;
		const int32 K = R.RandRange(3, 9);
		const float L0 = R.FRandRange(50.f, 200.f) * Size;
		for (int32 p = 0; p < K; ++p)
		{
			FVector Dir = Nrm.RotateAngleAxis(R.FRandRange(-25.f, 25.f), FVector::CrossProduct(Nrm, FVector(R.FRandRange(-1.f, 1.f), R.FRandRange(-1.f, 1.f), R.FRandRange(-1.f, 1.f))).GetSafeNormal());
			if (Dir.IsNearlyZero()) Dir = Nrm;
			FVector T1, T2;
			Nrm.FindBestAxisVectors(T1, T2);
			const float Len = L0 * (p == 0 ? 1.f : R.FRandRange(0.35f, 0.85f));
			const FVector Root = W - Nrm * 25.f + (T1 * R.FRandRange(-1.f, 1.f) + T2 * R.FRandRange(-1.f, 1.f)) * L0 * 0.22f;
			const float Th = Len * R.FRandRange(bSelenite ? 0.12f : 0.18f, bSelenite ? 0.2f : 0.3f);
			M.Point(Root - GetActorLocation(), Dir, Len, Th, Base, Mid, Tip, R.FRandRange(0.f, 60.f));
		}
		// (where the hall's lights stand, UWRCrystalWorld: 2.2 m out from the wall into the hall; at the wall itself each lit
		// the nearest face of its cluster white-hot, a glowing white flake on the wall)
		Big.Add(TPair<float, FVector>(L0 * K * (W.Z > H.At.Z + H.H * 0.4f ? 1.5f : 1.f), W + Nrm * 220.f));
		++Made;
	}
	if (M.V.Num() == 0) { NoLining.Add(Hall); return; }
	UProceduralMeshComponent* P = NewObject<UProceduralMeshComponent>(this);
	P->SetupAttachment(RootComponent);
	P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	P->SetCanEverAffectNavigation(false);
	P->CreateMeshSection(0, M.V, M.I, M.N, M.UV, M.C, TArray<FProcMeshTangent>(), false);
	P->SetCastShadow(false);
	P->SetCullDistance(WRTune(TEXT("crystalWorld.caves.cullDistance"), 30000.f));
	if (UMaterialInterface* Base0 = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_CrystalGlow.M_CrystalGlow")))
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base0, this);
		MID->SetVectorParameterValue(TEXT("GlowColor"), GlowCol);
		MID->SetScalarParameterValue(TEXT("GlowScale"), WRTune(TEXT("crystalWorld.glow.scale"), 6.f));
		MID->SetScalarParameterValue(TEXT("Rest"), WRTune(TEXT("crystalWorld.glow.rest"), 0.15f));
		MID->SetScalarParameterValue(TEXT("Lit"), 0.f);
		P->SetMaterial(0, MID);
		Glows.Add(Hall, MID);
	}
	else
	{
		P->SetMaterial(0, FWRToolMesh::Material());
	}
	P->RegisterComponent();
	Linings.Add(Hall, P);
	Big.Sort([](const TPair<float, FVector>& X, const TPair<float, FVector>& Y) { return X.Key > Y.Key; });
	// (built again after it was let go: the same clusters, from the same seed)
	TArray<FVector>& Pts = Clusters.FindOrAdd(Hall);
	Pts.Reset();
	for (int32 i = 0; i < Big.Num() && Pts.Num() < 3; ++i)
	{
		bool bFar = true;
		for (const FVector& Q : Pts) bFar &= FVector::Dist(Q, Big[i].Value) > FMath::Min(H.Rx, H.Ry) * 0.6f;
		if (bFar) Pts.Add(Big[i].Value);
	}
}
