// The Fungal caverns' rock (see WRFungalCaves.h; cooks/build-biome-fungal.md 2.2-2.4).

#include "WRFungalCaves.h"
#include "Wildreach.h"
#include "WRCaveSkin.h"
#include "WRFungalTypes.h"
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
#include "WRCharacterBase.h"

namespace WRFungalCavesImpl
{
	FLinearColor FcLin(uint8 R, uint8 G, uint8 B) { return FLinearColor(FColor(R, G, B)); }
	float FcSm(float E0, float E1, float X) { const float T = FMath::Clamp((X - E0) / (E1 - E0), 0.f, 1.f); return T * T * (3.f - 2.f * T); }
	float FcN2(float X, float Y)
	{
		const int32 X0 = FMath::FloorToInt(X), Y0 = FMath::FloorToInt(Y);
		const float FX = X - X0, FY = Y - Y0;
		const auto H = [](int32 A, int32 B) { uint32 V = uint32(A) * 0x8da6b343u ^ uint32(B) * 0xd8163841u ^ 0x8821u; V ^= V >> 13; V *= 0x5bd1e995u; V ^= V >> 15; return float(V & 0xffff) / 32767.5f - 1.f; };
		const float SX = FX * FX * (3.f - 2.f * FX), SY = FY * FY * (3.f - 2.f * FY);
		return FMath::Lerp(FMath::Lerp(H(X0, Y0), H(X0 + 1, Y0), SX), FMath::Lerp(H(X0, Y0 + 1), H(X0 + 1, Y0 + 1), SX), SY);
	}
	float FcN3(const FVector& P) { return FcN2(P.X + P.Z * 0.37f, P.Y - P.Z * 0.61f) * 0.6f + FcN2(P.Y * 0.73f + 11.f, P.Z + P.X * 0.29f) * 0.4f; }

	float FcGroundZ(const FWRLandDef* L, float X, float Y)
	{
		// (on the land's own triangles, WRCaveSkin: the skin round a mouth lies exactly on its ground)
		return L ? WRCaveSkin::GroundZ(L, X, Y) : -1.0e7f;
	}
	bool FcLandDraws(const FWRLandDef* L, float X, float Y)
	{
		if (!L) return false;
		const FVector2D M = L->ToMap(FVector(X, Y, 0.f));
		const float S = L->HfStep;
		const FVector2D G = (M - L->HfOrigin) / S;
		const int32 I = FMath::FloorToInt(G.X), J = FMath::FloorToInt(G.Y);
		for (int32 dj = 0; dj <= 1; ++dj) for (int32 di = 0; di <= 1; ++di)
		{
			const FVector2D C = L->HfOrigin + FVector2D(float(I + di), float(J + dj)) * S;
			if (L->HfHiddenAt(C)) return false;
		}
		return true;
	}

	/** What the rock's material draws per pixel at a vertex (M_FungalRock's UV1-3): the height over the floor (m), how much
	 *  flowstone banding, glow-moss, starthread, amber fissures, and a smooth glow (teal over 0, amber under it). */
	struct FFcLook
	{
		float Up = 0.f, Bands = 0.f, Moss = 0.f, Star = 0.f, Vein = 0.f, Smooth = 0.f;
		FFcLook Lerp(const FFcLook& B, float T) const
		{
			FFcLook O;
			O.Up = FMath::Lerp(Up, B.Up, T); O.Bands = FMath::Lerp(Bands, B.Bands, T); O.Moss = FMath::Lerp(Moss, B.Moss, T);
			O.Star = FMath::Lerp(Star, B.Star, T); O.Vein = FMath::Lerp(Vein, B.Vein, T); O.Smooth = FMath::Lerp(Smooth, B.Smooth, T);
			return O;
		}
	};

	/** The rock's colour (linear), roughness and look at a point of the skin, from the shape it belongs to. Only smooth
	 *  values (patches of 4 m and up): the moss's clumps, the starthread, the fissures and the flowstone's bands are the
	 *  material's, per pixel (worked out per vertex on 1.5 m cells, the fine noise and the specks broke into flat-shaded
	 *  triangles, and the glow mixed into the colour washed whole ceilings out to white). */
	FLinearColor FcRock(const FWRFungalData& D, int32 Shape, const FVector& P, const FVector& N, float GroundZw, float& OutRough, FFcLook& Look)
	{
		const float Patch = FcN2(P.X / 430.f, P.Y / 430.f) * 0.7f + FcN2(P.X / 1250.f + 3.f, P.Y / 1250.f) * 0.3f;
		const bool bFloor = N.Z > 0.6f, bCeil = N.Z < -0.55f;
		const FLinearColor Lime = FMath::Lerp(FcLin(167, 164, 152), FcLin(142, 139, 128), FcSm(-0.3f, 0.5f, Patch)) * 0.8f;
		OutRough = 0.85f;
		Look = FFcLook();
		// The skin that rolls over a mouth's lip is the plateau's limestone, mossed at the lip (its first 90 cm the land's
		// own ground: the lip).
		if (P.Z > GroundZw - 400.f)
		{
			const float Lip = FcSm(GroundZw - 400.f, GroundZw - 50.f, P.Z);
			return FMath::Lerp(Lime, FcLin(94, 122, 58) * 0.8f, Lip * FcSm(-0.2f, 0.4f, Patch));
		}
		FName Zone = D.ShapeZone(Shape);
		float Floor = P.Z, H = 1000.f, Blend = 0.f;
		bool bDoline = false, bRiver = false, bChasm = false;
		float LakeUp = -1.f;
		FName BlendZone = NAME_None;
		if (Shape >= 0 && Shape < D.Halls.Num())
		{
			const FWRFungalData::FHall& Hl = D.Halls[Shape];
			Floor = Hl.At.Z;
			H = Hl.IsDoline() ? FMath::Max(1000.f, Hl.Top - Hl.At.Z) : Hl.H;
			bDoline = Hl.IsDoline();
			bChasm = Hl.IsChasm();
			if (Hl.Lake > 0.f) LakeUp = Hl.Lake;
		}
		else if (Shape >= D.Halls.Num() && Shape < D.Halls.Num() + D.Tubes.Num())
		{
			const FWRFungalData::FTube& T = D.Tubes[Shape - D.Halls.Num()];
			float Fl = 0.f, Tt = 0.f; int32 Seg = 0; FVector Dir;
			T.Nearest(P, Fl, Seg, Tt, Dir);
			Floor = Fl;
			H = T.Roof();
			bRiver = T.bRiver;
			// A tube that joins two zones fades from one to the other along its length (fungal 2.2 blends).
			if (!T.Blend.IsNone() && T.Pts.Num() > 1) { Blend = 1.f - FcSm(0.15f, 0.85f, (Seg + Tt) / float(T.Pts.Num() - 1)); BlendZone = T.Blend; }
		}
		const float Up = FMath::Max(0.f, float(P.Z) - Floor);
		const float Rel = Up / FMath::Max(100.f, H);
		const auto ZoneColour = [&](FName Z, float& R, FFcLook& L) -> FLinearColor
		{
			L.Up = Up / 100.f;
			if (Z == TEXT("F2"))
			{
				// The Gardens: loam and moss on the floor where the daylight lands; limestone walls, fern-green moss at their
				// foot, clumps of cyan glow-moss here and there (a hall) and on the ceilings. A doline's moss (open to the sky)
				// is moss: its cushions drawn, unlit (a negative Moss, M_FungalRock: its light in full sun read as cyan paint
				// splashed down the Garden Doline's walls).
				const float MossSign = bDoline ? -1.f : 1.f;
				if (bFloor) { L.Moss = MossSign * 0.15f * FcSm(0.3f, 0.8f, Patch); R = 0.95f; return FMath::Lerp(FcLin(70, 56, 40), FcLin(94, 122, 58), FcSm(-0.4f, 0.3f, Patch)) * 0.8f; }
				// (less of it, 12-05: the Cloud Room's walls and roof were covered in cyan like camouflage paint)
				// (thinner again, 12-06: the Waking Hollow's roof was flecked all over in cyan blotches)
				if (bCeil) { L.Moss = 0.05f + 0.16f * FcSm(0.1f, 0.7f, Patch); return Lime * 0.75f; }
				const float Moss = FcSm(0.25f, -0.15f, Rel - 0.3f * Patch);
				L.Moss = bDoline ? -FcSm(0.35f, 0.7f, Rel) * FcSm(-0.2f, 0.4f, Patch) : 0.03f + 0.27f * FcSm(0.15f, 0.7f, Patch);
				return FMath::Lerp(Lime, FcLin(94, 122, 58) * 0.75f, Moss * 0.8f);
			}
			if (Z == TEXT("F3"))
			{
				// The Halls: floors carpeted in glow-moss, flowstone cream walls in bands, cave black ceilings with white
				// starthread specks (every ceiling glows a little: its height must read).
				if (bFloor)
				{
					const float Carpet = FcSm(-0.35f, 0.15f, Patch);
					// (a carpet in patches, 12-05: all of Starfall Hall's floor glowed in a cyan camouflage; thinner, 12-06: the
					// Lure Gallery's and the Sand Falls' floors still read as a cyan camouflage carpet)
					L.Moss = 0.05f + 0.28f * Carpet;
					R = 0.92f;
					return FMath::Lerp(FcLin(70, 66, 58), FcLin(86, 92, 70), Carpet) * 0.8f;
				}
				// The roof fades in up the walls by height alone (12-06: switched on where a face turned down, every bump of a
				// lumpy roof that faced sideways stayed pale flowstone, hard-edged patches like static over the Sand Falls' roof).
				const float Roof = FcSm(0.45f, 0.8f, Rel);
				L.Star = Roof;
				L.Bands = 1.f - Roof;
				L.Moss = 0.1f * FcSm(0.5f, 0.9f, Patch) * (1.f - Roof);
				R = FMath::Lerp(0.6f, 0.7f, Roof);
				return FMath::Lerp(FMath::Lerp(FcLin(216, 203, 176), FcLin(190, 176, 150), FcSm(-0.3f, 0.5f, Patch)) * 0.72f, FcLin(18, 20, 22), Roof);
			}
			if (Z == TEXT("F4"))
			{
				// The Webs: black rhizomorph-veined rock, mycelium sheets in white patches, amber light leaking from fissures. (The
				// fissures in patches, 12-05: everywhere, every wall and floor read as cracked glass.)
				const float Sheet = FcSm(0.25f, 0.55f, Patch);
				L.Vein = 0.35f + 0.65f * FcSm(-0.2f, 0.45f, Patch);
				FLinearColor C = FMath::Lerp(FcLin(26, 23, 20), FcLin(232, 228, 218) * 0.8f, Sheet * 0.85f);
				if (bFloor && bChasm) C = FMath::Lerp(FcLin(46, 40, 34), FcLin(184, 184, 176), Sheet * 0.5f);   // talus, silk-strewn
				return C;
			}
			if (Z == TEXT("F5"))
			{
				// The Grottos: rimstone cream floors and dams, teal-tinted walls, a glowing teal band at the waterline.
				if (bFloor) { R = 0.55f; return bRiver ? FMath::Lerp(FcLin(224, 212, 188), FcLin(120, 112, 98), FcSm(0.f, 0.6f, Patch)) * 0.78f : FcLin(224, 212, 188) * 0.78f; }
				// The waterline's glow only where there is water, a lake's shore or a river's banks, soft over metres. (12-06: a
				// 1.2 m band 1.5 m up every grotto's wall, water or none, its edges stepped by the skin's 1.5 m cells, read as a
				// jagged neon strip round the Steeping Vats and the Toad Leaps.)
				const float WaterUp = LakeUp > 0.f ? LakeUp : bRiver ? 30.f : -1.f;
				const float Line = WaterUp > 0.f ? FcSm(450.f, 0.f, FMath::Abs(Up - WaterUp)) : 0.f;
				L.Smooth = 0.16f * Line;
				L.Moss = bCeil ? 0.25f : 0.f;
				R = 0.6f;
				return FMath::Lerp(FMath::Lerp(FcLin(150, 170, 160), FcLin(200, 196, 180), FcSm(-0.3f, 0.5f, Patch)) * 0.75f, FcLin(30, 140, 134) * 0.7f, Line * 0.4f);
			}
			if (Z == TEXT("HG"))
			{
				// The Heart Grotto: a grown city: a living mycelium membrane, warm amber veins, honey light everywhere.
				L.Vein = bFloor ? 0.12f : 0.4f;   // (sparse, 12-05: the whole chamber was netted in amber cracks)
				// (12-06: the honey light in patches and low, the membrane a paler cream, so the lamps and the amber veins carry
				// the light: at -0.22 everywhere, walls, lamps and glow all one amber, the grotto glowed one flat orange haze, no
				// shape to a wall, every stall and the Elders' Tower black against it)
				L.Smooth = -(0.015f + 0.035f * FcSm(-0.2f, 0.6f, Patch));
				R = 0.6f;
				if (bFloor) return FMath::Lerp(FcLin(196, 186, 160), FcLin(232, 160, 64), 0.1f) * 0.75f;
				return FMath::Lerp(FcLin(214, 200, 172), FcLin(232, 160, 64), 0.12f) * 0.75f;
			}
			return Lime;
		};
		FLinearColor C = ZoneColour(Zone, OutRough, Look);
		if (Blend > 0.f && !BlendZone.IsNone())
		{
			float R2 = 0.85f;
			FFcLook L2;
			C = FMath::Lerp(C, ZoneColour(BlendZone, R2, L2), Blend);
			OutRough = FMath::Lerp(OutRough, R2, Blend);
			Look = Look.Lerp(L2, Blend);
		}
		return C;
	}
}

AWRFungalCaves::AWRFungalCaves()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

float AWRFungalCaves::CubeSize()
{
	return FMath::Max(80.f, WRTune(TEXT("fungalWorld.caves.cell"), 150.f)) * FMath::Max(8, int32(WRTune(TEXT("fungalWorld.caves.cells"), 20.f)));
}

void AWRFungalCaves::BeginPlay()
{
	Super::BeginPlay();
	Cell = FMath::Max(80.f, WRTune(TEXT("fungalWorld.caves.cell"), 150.f));
	Cells = FMath::Max(8, int32(WRTune(TEXT("fungalWorld.caves.cells"), 20.f)));
	WRCaveSkin::Prepare();
	// A map's own file: the rock streams round the players (see the header); the Old Island's is built whole (tuning
	// fungalCaves.stream 1 streams it there too: a test of the streaming where the caverns already stand).
	bStream = FWRFungalData::Get().bMapFile || WRTune(TEXT("fungalCaves.stream"), 0.f) > 0.f;
	if (GetNetMode() != NM_DedicatedServer)
	{
		// The rock's own material (its glow driven by the fungal world's clock through GlowScale).
		if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_FungalRock.M_FungalRock")))
		{
			RockMID = UMaterialInstanceDynamic::Create(M, this);
			RockMID->SetVectorParameterValue(TEXT("GlowColor"), FLinearColor::White);
			RockMID->SetScalarParameterValue(TEXT("GlowScale"), WRTune(TEXT("fungalWorld.glow.rock"), 3.f));
			RockMID->SetScalarParameterValue(TEXT("Shimmer"), 0.2f);
		}
		else UE_LOG(LogWildreach, Warning, TEXT("FUNGAL caverns: /Game/Terrain/M_FungalRock is missing (Tools/terrain/build_cave_rock_materials.py): the rock draws in M_HeldTool"));
	}
	QueueCubes();
}

void AWRFungalCaves::QueueCubes()
{
	const FWRFungalData& D = FWRFungalData::Get();
	if (!D.bLoaded) return;
	const float S = Cell * Cells;
	TSet<FIntVector> Keys;
	for (int32 s = 0; s < D.NumShapes(); ++s)
	{
		const FBox B = D.ShapeBounds(s).ExpandBy(Cell * 2.f);
		const FIntVector A(FMath::FloorToInt(B.Min.X / S), FMath::FloorToInt(B.Min.Y / S), FMath::FloorToInt(B.Min.Z / S));
		const FIntVector Z(FMath::FloorToInt(B.Max.X / S), FMath::FloorToInt(B.Max.Y / S), FMath::FloorToInt(B.Max.Z / S));
		for (int32 z = A.Z; z <= Z.Z; ++z) for (int32 y = A.Y; y <= Z.Y; ++y) for (int32 x = A.X; x <= Z.X; ++x) Keys.Add(FIntVector(x, y, z));
	}
	Queue = Keys.Array();
	bQueued = true;
	if (bStream)
	{
		// Streamed: every cube is a candidate, built only while a player is near it (StepStream picks them, nearest first).
		AllKeys = MoveTemp(Keys);
		UE_LOG(LogWildreach, Log, TEXT("FUNGAL caverns: %d rock cubes of %.0f m, streamed round the players (in %.0f m, out %.0f m after %.0f s)"), Queue.Num(), S / 100.f,
			WRTune(TEXT("fungalCaves.streamIn"), 30000.f) / 100.f, WRTune(TEXT("fungalCaves.streamOut"), 42000.f) / 100.f, WRTune(TEXT("fungalCaves.streamLinger"), 20.f));
		return;
	}
	// The descents first (where a newcomer goes in: the Garden Doline), then outward.
	FVector Focus = D.CaveBounds.GetCenter();
	if (const FWRFungalData::FDescent* Dn = D.Descents.Num() ? &D.Descents[0] : nullptr) Focus = Dn->At;
	Queue.Sort([S, Focus](const FIntVector& A, const FIntVector& B)
	{
		const FVector CA((A.X + 0.5f) * S, (A.Y + 0.5f) * S, (A.Z + 0.5f) * S), CB((B.X + 0.5f) * S, (B.Y + 0.5f) * S, (B.Z + 0.5f) * S);
		return FVector::DistSquared(CA, Focus) < FVector::DistSquared(CB, Focus);
	});
	UE_LOG(LogWildreach, Log, TEXT("FUNGAL caverns: %d rock cubes of %.0f m to build"), Queue.Num(), S / 100.f);
}

bool AWRFungalCaves::IsBuiltAt(const FVector& World) const
{
	const float S = Cell * Cells;
	return Done.Contains(FIntVector(FMath::FloorToInt(World.X / S), FMath::FloorToInt(World.Y / S), FMath::FloorToInt(World.Z / S)));
}

void AWRFungalCaves::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bQueued) return;
	// Worked out on worker threads, a few cubes in flight; the game thread only makes the finished ones into meshes,
	// inside its budget (WRCaveBuild.h).
	const double Budget = WRTune(TEXT("fungalWorld.caves.msPerFrame"), 6.f) / 1000.0;
	const double Start = FPlatformTime::Seconds();
	for (int32 i = 0; i < InFlight.Num() && FPlatformTime::Seconds() - Start < Budget;)
	{
		if (!InFlight[i].Task.IsCompleted()) { ++i; continue; }
		const FWRCaveMeshPtr M = InFlight[i].Mesh;
		InFlight.RemoveAtSwap(i);
		if (M.IsValid()) TakeCube(*M);
	}
	const int32 MaxInFlight = FMath::Max(1, int32(WRTune(TEXT("fungalWorld.caves.inFlight"), 4.f)));
	if (bStream)
	{
		StepUnderPlayers();
		StepStream(DeltaSeconds);
		while (PendingNext < Pending.Num() && InFlight.Num() < MaxInFlight)
		{
			const FIntVector K = Pending[PendingNext++];
			if (Done.Contains(K) || Flying.Contains(K)) continue;
			Flying.Add(K);
			Launch(K);
		}
		return;
	}
	while (Next < Queue.Num() && InFlight.Num() < MaxInFlight) Launch(Queue[Next++]);
	if (IsBuilt())
	{
		SetActorTickEnabled(false);
		UE_LOG(LogWildreach, Log, TEXT("FUNGAL caverns built: %d rock meshes (%d empty cubes skipped)"), Rock.Num(), Skipped);
	}
}

void AWRFungalCaves::TakeCube(const FWRCaveMesh& M)
{
	UProceduralMeshComponent* Mesh = FinishCube(M);
	Done.Add(M.Key);
	if (!bStream) return;
	Flying.Remove(M.Key);
	if (Mesh) CubeMesh.Add(M.Key, Mesh);
}

void AWRFungalCaves::StepUnderPlayers()
{
	// The cube a player's feet are in and the one under them (2.5 m down, 1 m round): the server's every player, a
	// client's own. Their cubes are wanted long before they walk in (streamIn), so this only builds on a jump: a teleport,
	// a respawn below.
	UWorld* World = GetWorld();
	if (!World) return;
	const float S = Cell * Cells;
	const auto KeyAt = [S](const FVector& P) { return FIntVector(FMath::FloorToInt(P.X / S), FMath::FloorToInt(P.Y / S), FMath::FloorToInt(P.Z / S)); };
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APawn* P = It->Get() ? It->Get()->GetPawn() : nullptr;
		if (!P) continue;
		const FVector At = P->GetActorLocation();
		const FIntVector A = KeyAt(At - FVector(100.f, 100.f, 250.f)), B = KeyAt(At + FVector(100.f, 100.f, 0.f));
		for (int32 z = A.Z; z <= B.Z; ++z) for (int32 y = A.Y; y <= B.Y; ++y) for (int32 x = A.X; x <= B.X; ++x) BuildNow(FIntVector(x, y, z));
	}
}

void AWRFungalCaves::BuildNow(const FIntVector& Key)
{
	if (Done.Contains(Key) || !AllKeys.Contains(Key)) return;
	// Its collision cooked at once too (FinishCube reads Urgent).
	Urgent.Add(Key);
	// Already on a worker: wait for it here.
	for (int32 i = 0; i < InFlight.Num(); ++i)
	{
		if (!InFlight[i].Mesh.IsValid() || InFlight[i].Mesh->Key != Key) continue;
		InFlight[i].Task.Wait();
		const FWRCaveMeshPtr M = InFlight[i].Mesh;
		InFlight.RemoveAtSwap(i);
		TakeCube(*M);
		return;
	}
	FWRCaveMesh M;
	M.Key = Key;
	ComputeCube(&FWRFungalData::Get(), FWRFungalData::Land(), Key, Cell, Cells, GetActorLocation(), WRTune(TEXT("fungalWorld.caves.groundSkin"), 120.f), M);
	TakeCube(M);
	UE_LOG(LogWildreach, Log, TEXT("FUNGAL caverns: cube %s built at once under a player"), *Key.ToString());
}

void AWRFungalCaves::Launch(const FIntVector& Key)
{
	FWRCaveMeshPtr M = MakeShared<FWRCaveMesh, ESPMode::ThreadSafe>();
	M->Key = Key;
	const float C = Cell;
	const int32 N = Cells;
	const FVector Loc = GetActorLocation();
	const float GroundSkin = WRTune(TEXT("fungalWorld.caves.groundSkin"), 120.f);
	// The map's data and its ground land, found here on the game thread: the workers never look them up.
	const FWRFungalData* D = &FWRFungalData::Get();
	const FWRLandDef* L = FWRFungalData::Land();
	FWRCaveJob& J = InFlight.AddDefaulted_GetRef();
	J.Mesh = M;
	J.Task = UE::Tasks::Launch(UE_SOURCE_LOCATION, [D, L, M, C, N, Loc, GroundSkin]() { ComputeCube(D, L, M->Key, C, N, Loc, GroundSkin, *M); });
}

void AWRFungalCaves::StepStream(float Dt)
{
	// Twice a second: where the players are, which cubes they want (nearest first), and which built ones every player has
	// left behind long enough to let go.
	StreamClock -= Dt;
	StreamLogClock -= Dt;
	if (StreamClock > 0.f) return;
	StreamClock = WRTune(TEXT("fungalCaves.streamEvery"), 0.5f);
	UWorld* World = GetWorld();
	if (!World) return;
	const float In = WRTune(TEXT("fungalCaves.streamIn"), 30000.f);
	const float Out = FMath::Max(In, WRTune(TEXT("fungalCaves.streamOut"), 42000.f));
	const float Linger = WRTune(TEXT("fungalCaves.streamLinger"), 20.f);
	const double Now = World->GetTimeSeconds();
	const float S = Cell * Cells;
	const auto KeyAt = [S](const FVector& P) { return FIntVector(FMath::FloorToInt(P.X / S), FMath::FloorToInt(P.Y / S), FMath::FloorToInt(P.Z / S)); };
	// The eyes: the server's every player's pawn; a client's own (its pawn and its view, a free camera included).
	TArray<FVector> Eyes;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (!PC) continue;
		if (const APawn* P = PC->GetPawn()) Eyes.Add(P->GetActorLocation());
		if (PC->IsLocalController())
		{
			FVector V;
			FRotator R;
			PC->GetPlayerViewPoint(V, R);
			Eyes.Add(V);
		}
	}
	// The rock under a body standing in it is kept (the cube it stands in and the ones within 4 m), first in the queue and
	// its collision cooked at once when it isn't built yet: the server's every body (a boss asleep in its arena, a tame
	// left below, a den's beasts: with no player near they'd fall through what was let go), a client's own pawn (its
	// moves are predicted on its own rock).
	Urgent.Reset();
	TSet<FIntVector> Held;
	const auto HoldAround = [&](const FVector& P)
	{
		const FIntVector A = KeyAt(P - FVector(400.f)), B = KeyAt(P + FVector(400.f));
		for (int32 z = A.Z; z <= B.Z; ++z) for (int32 y = A.Y; y <= B.Y; ++y) for (int32 x = A.X; x <= B.X; ++x)
		{
			const FIntVector K(x, y, z);
			if (!AllKeys.Contains(K)) continue;
			Held.Add(K);
			if (!Done.Contains(K)) Urgent.Add(K);
		}
	};
	if (World->GetNetMode() != NM_Client)
	{
		for (TActorIterator<AWRCharacterBase> It(World); It; ++It) HoldAround(It->GetActorLocation());
	}
	else
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			if (const APawn* P = It->Get() ? It->Get()->GetPawn() : nullptr) HoldAround(P->GetActorLocation());
		}
	}
	TArray<TPair<float, FIntVector>> Want;
	TArray<FIntVector> Gone;
	for (const FIntVector& K : Queue)
	{
		const FBox Box(FVector(K) * S, FVector(K + FIntVector(1)) * S);
		float Best = TNumericLimits<float>::Max();
		for (const FVector& E : Eyes) Best = FMath::Min(Best, float(Box.ComputeSquaredDistanceToPoint(E)));
		Best = Best < TNumericLimits<float>::Max() ? FMath::Sqrt(Best) : Best;
		const bool bHeld = Held.Contains(K);
		if (bHeld) Best = 0.f;
		if (Best <= In && !Done.Contains(K) && !Flying.Contains(K)) Want.Add({ Best, K });
		// A built cube every player has left (and no body stands in): let go after a while; a near one forgets its clock.
		if (!CubeMesh.Contains(K)) continue;
		if (Best > Out)
		{
			const double Since = FarSince.FindOrAdd(K, Now);
			if (Now - Since >= Linger) Gone.Add(K);
		}
		else FarSince.Remove(K);
	}
	for (const FIntVector& K : Gone) Release(K);
	Want.Sort([](const TPair<float, FIntVector>& A, const TPair<float, FIntVector>& B) { return A.Key < B.Key; });
	Pending.Reset(Want.Num());
	for (const TPair<float, FIntVector>& W : Want) Pending.Add(W.Value);
	PendingNext = 0;
	// What the rock holds now, when it changed (at most every 30 s).
	if (StreamLogClock <= 0.f && Rock.Num() != LastLogged)
	{
		StreamLogClock = 30.f;
		LastLogged = Rock.Num();
		UE_LOG(LogWildreach, Log, TEXT("FUNGAL caverns streaming: %d rock meshes near %d eyes, %d cubes worked out, %d wanted, %d let go so far"), Rock.Num(), Eyes.Num(), Done.Num(), Pending.Num(), LetGo);
	}
}

void AWRFungalCaves::Release(const FIntVector& Key)
{
	TWeakObjectPtr<UProceduralMeshComponent> W;
	if (CubeMesh.RemoveAndCopyValue(Key, W))
	{
		if (UProceduralMeshComponent* Mesh = W.Get())
		{
			Rock.RemoveSingleSwap(Mesh);
			Mesh->DestroyComponent();
		}
		++LetGo;
	}
	Done.Remove(Key);
	FarSince.Remove(Key);
	Urgent.Remove(Key);
}

void AWRFungalCaves::EndPlay(const EEndPlayReason::Type Reason)
{
	// The workers only touch their own result and the static fungal data; wait for them so none outlives the world.
	for (FWRCaveJob& J : InFlight) J.Task.Wait();
	InFlight.Reset();
	Super::EndPlay(Reason);
}

void AWRFungalCaves::ComputeCube(const FWRFungalData* InD, const FWRLandDef* L, const FIntVector& Key, float Cell, int32 Cells, const FVector& ActorLoc, float GroundSkin, FWRCaveMesh& Out)
{
	using namespace WRFungalCavesImpl;
	// (L: the ground over the caverns, the Fungal land's or a map file's own land's: FcGroundZ, FcLandDraws, the lip.)
	const FWRFungalData& D = *InD;
	const float S = Cell * Cells;
	const FVector O(Key.X * S, Key.Y * S, Key.Z * S);
	TArray<int32> Shapes;
	D.ShapesIn(FBox(O - FVector(Cell * 2.f), O + FVector(S + Cell * 2.f)), Shapes);
	if (Shapes.Num() == 0) return;
	const FVector Mid = O + FVector(S * 0.5f);
	const float HalfDiag = S * 0.8660254f + Cell * 2.f;
	// The ground over the cube's columns (only matters where a cube reaches up near it: a mouth).
	const int32 NS = Cells + 3, NC = Cells + 2;
	TArray<float> Ground;
	Ground.SetNumUninitialized(NS * NS);
	float MinGround = 1.0e9f;
	for (int32 j = 0; j < NS; ++j) for (int32 i = 0; i < NS; ++i)
	{
		const float G = FcGroundZ(L, O.X + (i - 1) * Cell, O.Y + (j - 1) * Cell);
		Ground[j * NS + i] = G;
		MinGround = FMath::Min(MinGround, G);
	}
	const bool bNearGround = O.Z + S + Cell * 2.f > MinGround - 500.f;
	const bool bLip = bNearGround && WRCaveSkin::HasLip(L);
	// The Flue (the Sky lane's shaft) is air too where a cube reaches it, so the river's mouth chamber opens into it; the
	// skin its cylinder would make is the Sky lane's wall and floor, dropped below. (From the file's flue row, on any map.)
	const FVector2D FlueXY(D.FlueAt);
	const float FlueR = D.FlueR, FlueFloor = D.FlueAt.Z - 600.f;
	const bool bFlue = D.bFlue && !D.FlueAt.IsZero() && FVector2D::Distance(FVector2D(Mid), FlueXY) < FlueR + S;
	// A cube far from every shape's boundary holds no surface (the shapes' distances are close bounds): skip it.
	if (!bNearGround && !bFlue)
	{
		float Centre = 1.0e6f;
		for (int32 s : Shapes) Centre = FMath::Min(Centre, D.ShapeAir(s, Mid));
		if (FMath::Abs(Centre) > HalfDiag * 1.6f) { Out.bSkipped = true; return; }
	}
	// The field at any point (the grid's samples, and the normals' differences round each vertex).
	const auto Field = [&](const FVector& P, float GroundAt)
	{
		float V = 1.0e6f;
		for (int32 s : Shapes) V = FMath::Min(V, D.ShapeAir(s, P));
		if (bNearGround) V = FMath::Min(V, GroundAt - float(P.Z));
		if (bFlue) V = FMath::Min(V, FMath::Max(FVector2D::Distance(FVector2D(P), FlueXY) - FlueR, FlueFloor - float(P.Z)));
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
		const float Gz = FcGroundZ(L, P.X, P.Y);
		// The normal points into the air: the field's own differences half a cell either side of the vertex, the same for a
		// vertex its neighbour cube makes (the cell's corner differences changed from cell to cell: flat-shaded facets).
		const float H = Cell * 0.5f;
		const auto Gnd = [&](float X, float Y) { return bNearGround ? FcGroundZ(L, X, Y) : 0.f; };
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
		// The ground's skin lying on ground the land draws itself is the land's: sunk a little under it (the land wins
		// where both are), kept unless the land draws all round it as far as a quad reaches (WRCaveSkin.h).
		bool bAll = false;
		if (bNearGround)
		{
			const bool bGroundSkin = Best > GroundTerm + 5.f || (Nrm.Z > 0.7f && FMath::Abs(GroundTerm) < 30.f);
			const bool bUnderLand = bGroundSkin && FMath::Abs(GroundTerm) < GroundSkin && FcLandDraws(L, P.X, P.Y);
			bAll = bUnderLand && (!bLip || WRCaveSkin::LandAround(L, P.X, P.Y, Cell * 2.f));
			if (bUnderLand && bLip) P.Z -= 4.f / FMath::Max(0.3f, float(Nrm.Z));
		}
		CellVert[((k + 1) * NC + (j + 1)) * NC + (i + 1)] = Verts.Num();
		Verts.Add(P - ActorLoc);
		Normals.Add(Nrm);
		UVs.Add(FVector2D(P.X / 400.f, P.Y / 400.f));
		Depth.Add(GroundTerm);
		LandAll.Add(bAll);
		float Rough = 0.85f;
		FFcLook Look;
		const FLinearColor C = FcRock(D, Near, P, Nrm, Gz, Rough, Look);
		Colours.Add(FWRToolMesh::Pack(C, Rough));
		UV1.Add(FVector2D(Look.Up, Look.Bands));
		UV2.Add(FVector2D(Look.Moss, Look.Star));
		UV3.Add(FVector2D(Look.Vein, Look.Smooth));
	}
	const auto CV = [&](int32 i, int32 j, int32 k) { return CellVert[((k + 1) * NC + (j + 1)) * NC + (i + 1)]; };
	TArray<int32> Tris;
	const auto Quad = [&](int32 A, int32 B, int32 C, int32 E, const FVector& RockDir)
	{
		if (A < 0 || B < 0 || C < 0 || E < 0) return;
		const FVector QM = (Verts[A] + Verts[B] + Verts[C] + Verts[E]) * 0.25f + ActorLoc;
		if (bLip) { if (LandAll[A] && LandAll[B] && LandAll[C] && LandAll[E]) return; }
		else if (bNearGround && FMath::Abs(QM.Z - FcGroundZ(L, QM.X, QM.Y)) < GroundSkin && FcLandDraws(L, QM.X, QM.Y)) return;
		if (bFlue)
		{
			const float Rq = FVector2D::Distance(FVector2D(QM), FlueXY);
			if (Rq > FlueR - 450.f && Rq < FlueR + 300.f && QM.Z > FlueFloor - 200.f) return;   // the shaft's wall: the Sky's
			if (Rq < FlueR && QM.Z < FlueFloor + 300.f) return;                                // its floor: the Sky's slab
		}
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
		const float Sign = V0 < 0.f ? 1.f : -1.f;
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

UProceduralMeshComponent* AWRFungalCaves::FinishCube(const FWRCaveMesh& M)
{
	if (M.bSkipped) ++Skipped;
	if (M.Tris.Num() == 0 && M.LipTris.Num() == 0) return nullptr;
	UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(this);
	Mesh->SetupAttachment(RootComponent);
	// (Streamed rock a body already stands in cooks its collision at once: a frame or two of async cooking could drop it.)
	Mesh->bUseAsyncCooking = !(bStream && Urgent.Contains(M.Key));
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
	Mesh->SetCollisionObjectType(ECC_WorldStatic);
	Mesh->SetCanEverAffectNavigation(false);
	int32 Section = 0;
	if (M.Tris.Num() > 0)
	{
		// The rock in its own material (M_FungalRock: its look in the vertex colour and UV1-3; M_HeldTool if it isn't built).
		if (RockMID && M.UV1.Num() == M.Verts.Num()) Mesh->CreateMeshSection(Section, M.Verts, M.Tris, M.Normals, M.UVs, M.UV1, M.UV2, M.UV3, M.Colours, TArray<FProcMeshTangent>(), true);
		else Mesh->CreateMeshSection(Section, M.Verts, M.Tris, M.Normals, M.UVs, M.Colours, TArray<FProcMeshTangent>(), true);
		Mesh->SetMaterial(Section++, RockMID ? static_cast<UMaterialInterface*>(RockMID) : FWRToolMesh::Material());
	}
	if (M.LipTris.Num() > 0)
	{
		// The lip as the land draws its ground: its material and vertex data (WRCaveSkin.h, WRLand BuildChunk).
		const FWRLandDef* L = FWRFungalData::Land();
		if (!LipMat && L)
		{
			for (TActorIterator<AWRLand> It(GetWorld()); It; ++It) if (It->LandId == L->Id) { LipMat = It->GroundLook(); break; }
		}
		TArray<FProcMeshTangent> Tangents;
		Tangents.Reserve(M.LipTangentX.Num());
		for (const FVector& T : M.LipTangentX) Tangents.Add(FProcMeshTangent(T, false));
		if (L && L->bLayered) Mesh->CreateMeshSection_LinearColor(Section, M.LipVerts, M.LipTris, M.LipNormals, M.LipUV0, M.LipUV1, M.LipUV2, M.LipUV3, M.LipColours, Tangents, true);
		else Mesh->CreateMeshSection_LinearColor(Section, M.LipVerts, M.LipTris, M.LipNormals, M.LipUV0, M.LipColours, Tangents, true);
		Mesh->SetMaterial(Section, LipMat ? LipMat.Get() : FWRToolMesh::Material());
	}
	Mesh->SetCullDistance(WRTune(TEXT("fungalWorld.caves.cullDistance"), 40000.f));
	Mesh->RegisterComponent();
	Rock.Add(Mesh);
	return Mesh;
}
