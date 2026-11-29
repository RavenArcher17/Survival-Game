#include "WROceanTypes.h"
#include "Wildreach.h"
#include "WRFarm.h"
#include "WRLand.h"
#include "WRTide.h"
#include "WRTuning.h"
#include "Dom/JsonObject.h"

namespace WROceanImpl
{
	static const FName OBiome(TEXT("ocean"));
	double ONum(const TSharedPtr<FJsonObject>& O, const TCHAR* K, double F = 0.0) { double V = F; return O.IsValid() && O->TryGetNumberField(K, V) ? V : F; }
	FString OStr(const TSharedPtr<FJsonObject>& O, const TCHAR* K) { FString V; if (O.IsValid()) O->TryGetStringField(K, V); return V; }
	FVector OPt(const TArray<TSharedPtr<FJsonValue>>& A, int32 From = 0)
	{
		return FVector(A.Num() > From ? A[From]->AsNumber() : 0.0, A.Num() > From + 1 ? A[From + 1]->AsNumber() : 0.0, A.Num() > From + 2 ? A[From + 2]->AsNumber() : 0.0) * 100.0;
	}
	FVector OPtField(const TSharedPtr<FJsonObject>& O, const TCHAR* K)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		return O.IsValid() && O->TryGetArrayField(K, A) ? OPt(*A) : FVector::ZeroVector;
	}
	FWROceanData::FPlace OPlace(const TSharedPtr<FJsonObject>& O)
	{
		FWROceanData::FPlace P;
		P.Id = FName(*OStr(O, TEXT("id")));
		P.Kind = FName(*OStr(O, TEXT("kind")));
		P.Name = OStr(O, TEXT("name"));
		P.Zone = FName(*OStr(O, TEXT("zone")));
		P.At = FVector(ONum(O, TEXT("x")), ONum(O, TEXT("y")), ONum(O, TEXT("z"))) * 100.0;
		P.Yaw = float(ONum(O, TEXT("yaw")));
		P.Variant = int32(ONum(O, TEXT("variant")));
		P.Size = float(ONum(O, TEXT("size"))) * 100.f;
		P.Lean = float(ONum(O, TEXT("lean")));
		P.Stack = float(ONum(O, TEXT("stack"))) * 100.f;
		bool B = false;
		if (O->TryGetBoolField(TEXT("sea"), B)) P.bSea = B;
		if (O->TryGetBoolField(TEXT("camp"), B)) P.bCamp = B;
		return P;
	}
	void ODecor(const TSharedPtr<FJsonObject>& Decor, const TCHAR* Key, TArray<FWROceanData::FDecor>& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!Decor.IsValid() || !Decor->TryGetArrayField(Key, A)) return;
		Out.Reserve(A->Num());
		for (const auto& V : *A)
		{
			const TArray<TSharedPtr<FJsonValue>>& R = V->AsArray();
			FWROceanData::FDecor D;
			D.At = OPt(R);
			D.Yaw = R.Num() > 3 ? float(R[3]->AsNumber()) : 0.f;
			D.Scale = R.Num() > 4 ? float(R[4]->AsNumber()) : 1.f;
			D.Variant = R.Num() > 5 ? int32(R[5]->AsNumber()) : 0;
			Out.Add(D);
		}
	}
	void OPoints(const TSharedPtr<FJsonObject>& J, const TCHAR* Key, TArray<FVector>& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!J->TryGetArrayField(Key, A)) return;
		for (const auto& V : *A) Out.Add(OPt(V->AsArray()));
	}
	void OGives(const TSharedPtr<FJsonObject>& O, const TCHAR* Key, TMap<FName, int32>& Out)
	{
		const TSharedPtr<FJsonObject>* P = nullptr;
		if (!O.IsValid() || !O->TryGetObjectField(Key, P)) return;
		for (const auto& KV : (*P)->Values) Out.Add(FName(*KV.Key), int32(KV.Value->AsNumber()));
	}
}

const FWROceanData& FWROceanData::Get()
{
	// One parse per file: the Old Island's ocean.json, or the map's own (WRBiome::DataFile) where a map brings the Ocean
	// (the round island's wildreach_ocean.json, Tools/terrain/ocean_content.mjs). Asked often (every Contains, every rip
	// check), so the map's answer is kept until the map changes. Never freed: callers keep pointers into it (a cave, a site).
	static TMap<FString, FWROceanData*> ByFile;
	static FString ForMap;
	static FWROceanData* Cur = nullptr;
	if (Cur && ForMap == WRLand::CurrentMap()) return *Cur;
	ForMap = WRLand::CurrentMap();
	const FString File = WRBiome::DataFile(WROceanImpl::OBiome, TEXT("ocean.json"));
	if (FWROceanData** Found = ByFile.Find(File)) { Cur = *Found; return *Cur; }
	FWROceanData& D = *ByFile.Add(File, new FWROceanData());
	Cur = &D;
	D.File = File;
	D.bMapFile = File != TEXT("ocean.json");
	const TSharedPtr<FJsonObject> J = FWRTuning::LoadDataFile(File);
	if (!J.IsValid())
	{
		UE_LOG(LogWildreach, Error, TEXT("OCEAN: Data/%s is missing (node Tools/terrain/%s)"), *File, D.bMapFile ? TEXT("ocean_content.mjs") : TEXT("ocean.mjs"));
		return D;
	}
	D.bLoaded = D.Parse(J);
	if (D.bMapFile)
	{
		// (A map file: the land's box is its zone grid's; the round island mirrored the old land unless the file says not.)
		if (D.ZoneW > 0 && D.ZoneH > 0) D.Frame = FBox2D(D.ZoneOrigin, D.ZoneOrigin + FVector2D(D.ZoneW, D.ZoneH) * D.ZoneCell);
		bool bMirror = true;
		J->TryGetBoolField(TEXT("mirrored"), bMirror);
		D.bMirrored = bMirror;
		if (D.ZoneW <= 0 || D.ZoneH <= 0) UE_LOG(LogWildreach, Warning, TEXT("OCEAN %s has no zoneGrid: the Ocean is nowhere on this map"), *File);
	}
	UE_LOG(LogWildreach, Log, TEXT("OCEAN from Data/%s%s: hall turn %.0f, pound yaw %.0f, bore line %d points"), *File, D.bMapFile ? TEXT(" (the map's own)") : TEXT(""), D.HallTurn, D.PoundYaw, D.BoreLine.Num());
	return D;
}

bool FWROceanData::Parse(const TSharedPtr<FJsonObject>& J)
{
	using namespace WROceanImpl;
	SeaM = float(ONum(J, TEXT("sea"), 0.6));
	const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
	if (J->TryGetArrayField(TEXT("frame"), A) && A->Num() >= 4)
	{
		Frame = FBox2D(FVector2D((*A)[0]->AsNumber(), (*A)[1]->AsNumber()) * 100.0, FVector2D((*A)[2]->AsNumber(), (*A)[3]->AsNumber()) * 100.0);
	}
	if (const TSharedPtr<FJsonObject>* Z = nullptr; J->TryGetObjectField(TEXT("zones"), Z))
	{
		for (const auto& KV : (*Z)->Values) ZoneNames.Add(FName(*KV.Key), KV.Value->AsString());
	}
	OPoints(J, TEXT("coast"), Coast);
	if (const TSharedPtr<FJsonObject>* T = nullptr; J->TryGetObjectField(TEXT("tide"), T)) OPoints(*T, TEXT("outline"), TideOutline);
	const auto Places = [&J](const TCHAR* Key, TArray<FPlace>& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* L = nullptr;
		if (!J->TryGetArrayField(Key, L)) return;
		for (const auto& V : *L) Out.Add(OPlace(V->AsObject()));
	};
	Places(TEXT("landmarks"), Landmarks);
	Places(TEXT("sites"), Sites);
	Places(TEXT("kit"), Kit);
	if (const TSharedPtr<FJsonObject>* Dc = nullptr; J->TryGetObjectField(TEXT("decor"), Dc))
	{
		ODecor(*Dc, TEXT("grass"), Grass);
		ODecor(*Dc, TEXT("driftwood"), Driftwood);
		ODecor(*Dc, TEXT("tamarisk"), Tamarisk);
		ODecor(*Dc, TEXT("kelp"), Kelp);
		ODecor(*Dc, TEXT("coral"), Coral);
		ODecor(*Dc, TEXT("clam"), Clams);
		ODecor(*Dc, TEXT("rock"), Rocks);
		ODecor(*Dc, TEXT("barnacle"), Barnacles);
		ODecor(*Dc, TEXT("urchin"), Urchins);
		ODecor(*Dc, TEXT("mangrove"), Mangroves);
		const TArray<TSharedPtr<FJsonValue>>* W = nullptr;
		if ((*Dc)->TryGetArrayField(TEXT("wall"), W))
		{
			for (const auto& V : *W) { const auto& R = V->AsArray(); FWall Wl; Wl.A = OPt(R, 0); Wl.B = OPt(R, 3); Walls.Add(Wl); }
		}
	}
	if (J->TryGetArrayField(TEXT("caves"), A))
	{
		for (const auto& V : *A)
		{
			const TSharedPtr<FJsonObject> O = V->AsObject();
			FCave C;
			C.Id = FName(*OStr(O, TEXT("id")));
			C.Name = OStr(O, TEXT("name"));
			C.Zone = FName(*OStr(O, TEXT("zone")));
			C.At = FVector(ONum(O, TEXT("x")), ONum(O, TEXT("y")), ONum(O, TEXT("z"))) * 100.0;
			C.Roof = float(ONum(O, TEXT("roof"), 6.0)) * 100.f;
			bool B = false;
			if (O->TryGetBoolField(TEXT("dry"), B)) C.bDry = B;
			const TArray<TSharedPtr<FJsonValue>>* R = nullptr;
			if (O->TryGetArrayField(TEXT("rooms"), R)) for (const auto& Rv : *R) C.Rooms.Add(OPt(Rv->AsArray()));
			if (const TSharedPtr<FJsonObject>* M = nullptr; O->TryGetObjectField(TEXT("mouth"), M))
			{
				C.MouthOffset = FVector(ONum(*M, TEXT("dx")), ONum(*M, TEXT("dy")), 0.0) * 100.0;
				C.MouthYaw = float(ONum(*M, TEXT("yaw")));
				C.MouthW = float(ONum(*M, TEXT("w"), 6.0)) * 100.f;
				C.MouthH = float(ONum(*M, TEXT("h"), 5.0)) * 100.f;
				double Mz = 0.0;
				if ((*M)->TryGetNumberField(TEXT("z"), Mz)) { C.MouthZ = float(Mz) * 100.f; C.bMouthZ = true; }
			}
			C.Arena = FName(*OStr(O, TEXT("arena")));
			C.Legendary = FName(*OStr(O, TEXT("legendary")));
			C.Side = OPtField(O, TEXT("side"));
			if (O->TryGetArrayField(TEXT("islands"), R)) for (const auto& Rv : *R) C.Islands.Add(OPt(Rv->AsArray()));
			OGives(O, TEXT("creatures"), C.Creatures);
			C.Turn = float(ONum(O, TEXT("turn")));
			C.LandCave = FName(*OStr(O, TEXT("landCave")));
			Caves.Add(C);
		}
	}
	if (const TSharedPtr<FJsonObject>* H = nullptr; J->TryGetObjectField(TEXT("hall"), H))
	{
		HallAt = OPtField(*H, TEXT("at"));
		HallTurn = float(ONum(*H, TEXT("turn")));
		if ((*H)->TryGetArrayField(TEXT("rooms"), A))
		{
			for (const auto& V : *A)
			{
				const TSharedPtr<FJsonObject> O = V->AsObject();
				FHallRoom R;
				R.Id = FName(*OStr(O, TEXT("id")));
				R.Name = OStr(O, TEXT("name"));
				R.At = FVector(HallAt.X + ONum(O, TEXT("dx")) * 100.0, HallAt.Y + ONum(O, TEXT("dy")) * 100.0, ONum(O, TEXT("z")) * 100.0);
				R.R = float(ONum(O, TEXT("r"), 8.0)) * 100.f;
				FString Air;
				bool bAir = false;
				if (O->TryGetBoolField(TEXT("air"), bAir)) R.bAir = bAir;
				else if (O->TryGetStringField(TEXT("air"), Air) && Air == TEXT("dome")) { R.bAir = true; R.bDome = true; }
				R.AirTop = float(ONum(O, TEXT("airTop"))) * 100.f;
				R.WaterTop = float(ONum(O, TEXT("waterTop"))) * 100.f;
				HallRooms.Add(R);
			}
		}
		if ((*H)->TryGetArrayField(TEXT("ways"), A))
		{
			for (const auto& V : *A)
			{
				const TSharedPtr<FJsonObject> O = V->AsObject();
				const FString Id = OStr(O, TEXT("id"));
				if (Id == TEXT("low_gate")) LowGateAt = OPtField(O, TEXT("at"));
				else if (Id == TEXT("sluice_door")) SluiceDoorTo = OPtField(O, TEXT("to"));
				else if (Id == TEXT("bell_dive")) BellDiveFrom = OPtField(O, TEXT("from"));
			}
		}
	}
	if (J->TryGetArrayField(TEXT("resources"), A))
	{
		Nodes.Reserve(A->Num());
		for (const auto& V : *A)
		{
			const TSharedPtr<FJsonObject> O = V->AsObject();
			FNode N;
			N.Item = FName(*OStr(O, TEXT("item")));
			N.At = FVector(ONum(O, TEXT("x")), ONum(O, TEXT("y")), ONum(O, TEXT("z"))) * 100.0;
			bool B = false;
			if (O->TryGetBoolField(TEXT("under"), B)) N.bUnder = B;
			if (O->TryGetBoolField(TEXT("wild"), B)) N.bWild = B;
			N.Cave = FName(*OStr(O, TEXT("cave")));
			N.Size = float(ONum(O, TEXT("size"), 1.0));
			Nodes.Add(N);
		}
	}
	if (const TSharedPtr<FJsonObject>* T = nullptr; J->TryGetObjectField(TEXT("tsunami"), T))
	{
		TsunamiContour = float(ONum(*T, TEXT("contour"), 6.0)) * 100.f;
		if ((*T)->TryGetArrayField(TEXT("stones"), A))
		{
			for (const auto& V : *A) { const auto& R = V->AsArray(); TsunamiStones.Add(OPt(R)); TsunamiYaw.Add(R.Num() > 3 ? float(R[3]->AsNumber()) : 0.f); }
		}
	}
	if (const TSharedPtr<FJsonObject>* Dk = nullptr; J->TryGetObjectField(TEXT("dyke"), Dk))
	{
		OPoints(*Dk, TEXT("towers"), DykeTowers);
		DykeWallTop = float(ONum(*Dk, TEXT("wallTop"), -1.0)) * 100.f;
	}
	OPoints(J, TEXT("sluiceway"), Sluiceway);
	OPoints(J, TEXT("inlet"), Inlet);
	OPoints(J, TEXT("road"), Road);
	OPoints(J, TEXT("saltgate"), Saltgate);
	OPoints(J, TEXT("mooringStones"), MooringStones);
	if (J->TryGetArrayField(TEXT("rips"), A))
	{
		for (const auto& V : *A)
		{
			const auto O = V->AsObject();
			FRip R;
			R.At = FVector(ONum(O, TEXT("x")), ONum(O, TEXT("y")), 0.0) * 100.0;
			R.Length = float(ONum(O, TEXT("length"), 120.0)) * 100.f;
			R.Width = float(ONum(O, TEXT("width"), 8.0)) * 100.f;
			// Its seaward way: a yaw (degrees; 0, +X, on the Old Island; the map's turned bearing on a map file).
			R.DirYaw = float(ONum(O, TEXT("dir"), 0.0));
			R.Dir = FRotator(0.f, R.DirYaw, 0.f).Vector();
			Rips.Add(R);
		}
	}
	// The King Tide's bore (a map file): its white line and the way it runs in.
	if (const TSharedPtr<FJsonObject>* Bo = nullptr; J->TryGetObjectField(TEXT("bore"), Bo))
	{
		OPoints(*Bo, TEXT("line"), BoreLine);
		BoreInlandYaw = float(ONum(*Bo, TEXT("inland"), 180.0));
		BoreInland = FRotator(0.f, BoreInlandYaw, 0.f).Vector();
		float L = 0.f;
		for (int32 i = 0; i < BoreLine.Num(); ++i)
		{
			BoreLine[i].Z = 0.f;
			if (i > 0) L += float(FVector::Dist2D(BoreLine[i - 1], BoreLine[i]));
			BoreLength.Add(L);
		}
	}
	// A map file's zone grid (the old land's letters over its wedge and sea).
	if (const TSharedPtr<FJsonObject>* Zg = nullptr; J->TryGetObjectField(TEXT("zoneGrid"), Zg))
	{
		ZoneCell = FMath::Max(100.f, float(ONum(*Zg, TEXT("cell"), 20.0)) * 100.f);
		ZoneOrigin = FVector2D(ONum(*Zg, TEXT("x0")), ONum(*Zg, TEXT("y0"))) * 100.0;
		ZoneW = int32(ONum(*Zg, TEXT("width")));
		(*Zg)->TryGetStringArrayField(TEXT("rows"), ZoneRows);
		ZoneH = ZoneRows.Num();
	}
	if (J->TryGetArrayField(TEXT("blowholes"), A))
	{
		for (const auto& V : *A)
		{
			const auto O = V->AsObject(); FBlowhole B;
			B.At = FVector(ONum(O, TEXT("x")), ONum(O, TEXT("y")), ONum(O, TEXT("z"))) * 100.0;
			bool H = false; if (O->TryGetBoolField(TEXT("horn"), H)) B.bHorn = H;
			B.Ledge = OPtField(O, TEXT("ledge"));
			Blowholes.Add(B);
		}
	}
	if (J->TryGetArrayField(TEXT("surges"), A))
	{
		for (const auto& V : *A) { const auto O = V->AsObject(); FSurge S; S.At = FVector(ONum(O, TEXT("x")), ONum(O, TEXT("y")), ONum(O, TEXT("z"))) * 100.0; S.Length = float(ONum(O, TEXT("length"), 60.0)) * 100.f; S.Yaw = float(ONum(O, TEXT("yaw"), 180.0)); Surges.Add(S); }
	}
	if (J->TryGetArrayField(TEXT("fleets"), A))
	{
		for (const auto& V : *A) { const auto O = V->AsObject(); FFleet F; F.At = FVector(ONum(O, TEXT("x")), ONum(O, TEXT("y")), 0.0) * 100.0; F.Count = int32(ONum(O, TEXT("count"), 10.0)); Fleets.Add(F); }
	}
	if (J->TryGetArrayField(TEXT("airPockets"), A))
	{
		for (const auto& V : *A)
		{
			const auto O = V->AsObject(); FPocket P;
			P.Cave = FName(*OStr(O, TEXT("cave")));
			P.Hall = FName(*OStr(O, TEXT("hall")));
			P.At = FVector(ONum(O, TEXT("x")), ONum(O, TEXT("y")), ONum(O, TEXT("z"))) * 100.0;
			P.R = float(ONum(O, TEXT("r"), 10.0)) * 100.f;
			P.Top = float(ONum(O, TEXT("top"), ONum(O, TEXT("z")) + 4.0)) * 100.f;
			Pockets.Add(P);
		}
	}
	if (const TSharedPtr<FJsonObject>* R = nullptr; J->TryGetObjectField(TEXT("routes"), R))
	{
		for (const auto& KV : (*R)->Values)
		{
			TArray<FVector>& Pts = Routes.Add(FName(*KV.Key));
			for (const auto& V : KV.Value->AsArray()) Pts.Add(OPt(V->AsArray()));
		}
	}
	if (J->TryGetArrayField(TEXT("secrets"), A))
	{
		for (const auto& V : *A)
		{
			const auto O = V->AsObject(); FSecret S;
			S.Id = FName(*OStr(O, TEXT("id")));
			S.Kind = FName(*OStr(O, TEXT("kind")));
			S.At = OPtField(O, TEXT("at"));
			S.When = FName(*OStr(O, TEXT("when")));
			S.Needs = FName(*OStr(O, TEXT("needs")));
			OGives(O, TEXT("pays"), S.Pays);
			Secrets.Add(S);
		}
	}
	if (J->TryGetArrayField(TEXT("portalSlots"), A))
	{
		for (const auto& V : *A) { const auto O = V->AsObject(); FSlot S; S.Rank = FName(*OStr(O, TEXT("rank"))); S.At = FVector(ONum(O, TEXT("x")), ONum(O, TEXT("y")), ONum(O, TEXT("z"))) * 100.0; PortalSlots.Add(S); }
	}
	// The hand spots and the caches (the server spawns them: UWROceanWorld::SpawnServerActors).
	if (J->TryGetArrayField(TEXT("spots"), A))
	{
		for (const auto& V : *A)
		{
			const auto O = V->AsObject();
			FSpot S;
			S.Kind = FName(*OStr(O, TEXT("kind")));
			S.Id = FName(*OStr(O, TEXT("id")));
			S.At = FVector(ONum(O, TEXT("x")), ONum(O, TEXT("y")), ONum(O, TEXT("z"))) * 100.0;
			S.Title = OStr(O, TEXT("title"));
			S.Verb = OStr(O, TEXT("verb"));
			S.Lore = OStr(O, TEXT("lore"));
			S.Seconds = float(ONum(O, TEXT("seconds")));
			S.RespawnHours = float(ONum(O, TEXT("respawnHours")));
			OGives(O, TEXT("gives"), S.Gives);
			Spots.Add(S);
		}
	}
	if (J->TryGetArrayField(TEXT("caches"), A))
	{
		for (const auto& V : *A)
		{
			const auto O = V->AsObject();
			FCache Cc;
			Cc.At = FVector(ONum(O, TEXT("x")), ONum(O, TEXT("y")), ONum(O, TEXT("z"))) * 100.0;
			Cc.Yaw = float(ONum(O, TEXT("yaw")));
			Cc.Title = OStr(O, TEXT("title"));
			Cc.Lore = OStr(O, TEXT("lore"));
			Cc.RefillHours = float(ONum(O, TEXT("refillHours")));
			OGives(O, TEXT("items"), Cc.Items);
			Caches.Add(Cc);
		}
	}
	const TSharedPtr<FJsonObject>* Ar = nullptr;
	if (J->TryGetObjectField(TEXT("arenas"), Ar)) Arenas = *Ar;
	PoundYaw = ArenaNum(TEXT("thalassor"), TEXT("yaw"), 0.f);
	UE_LOG(LogWildreach, Log, TEXT("OCEAN data: %d landmarks, %d sites, %d kit, %d caves, %d hall rooms, %d nodes, %d decor (kelp %d, coral %d)"),
		Landmarks.Num(), Sites.Num(), Kit.Num(), Caves.Num(), HallRooms.Num(), Nodes.Num(),
		Grass.Num() + Driftwood.Num() + Tamarisk.Num() + Kelp.Num() + Coral.Num() + Clams.Num() + Rocks.Num() + Barnacles.Num() + Urchins.Num() + Mangroves.Num(), Kelp.Num(), Coral.Num());
	return Sites.Num() > 0;
}

const FWROceanData::FPlace* FWROceanData::FindSite(FName Id) const { return Sites.FindByPredicate([Id](const FPlace& P) { return P.Id == Id; }); }
const FWROceanData::FPlace* FWROceanData::FindLandmark(FName Id) const { return Landmarks.FindByPredicate([Id](const FPlace& P) { return P.Id == Id; }); }
const FWROceanData::FCave* FWROceanData::FindCave(FName Id) const { return Caves.FindByPredicate([Id](const FCave& C) { return C.Id == Id; }); }
const FWROceanData::FHallRoom* FWROceanData::FindHallRoom(FName Id) const { return HallRooms.FindByPredicate([Id](const FHallRoom& R) { return R.Id == Id; }); }

FVector FWROceanData::PoundAt() const
{
	FVector P;
	if (!ArenaPoint(TEXT("thalassor"), TEXT("at"), P)) return FVector::ZeroVector;
	P.Z = ArenaNum(TEXT("thalassor"), TEXT("flat"), -0.1f) * 100.f;
	return P;
}

float FWROceanData::PoundRadius() const { return ArenaNum(TEXT("thalassor"), TEXT("wall"), 120.f) * 100.f; }

float FWROceanData::ArenaNum(const TCHAR* Arena, const TCHAR* Key, float Fallback) const
{
	const TSharedPtr<FJsonObject>* O = nullptr;
	double V = Fallback;
	return Arenas.IsValid() && Arenas->TryGetObjectField(Arena, O) && (*O)->TryGetNumberField(Key, V) ? float(V) : Fallback;
}

bool FWROceanData::ArenaPoint(const TCHAR* Arena, const TCHAR* Key, FVector& Out) const
{
	const TSharedPtr<FJsonObject>* O = nullptr;
	const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
	if (!Arenas.IsValid() || !Arenas->TryGetObjectField(Arena, O) || !(*O)->TryGetArrayField(Key, A) || A->Num() < 2) return false;
	Out = WROceanImpl::OPt(*A);
	return true;
}

TArray<FVector> FWROceanData::ArenaPoints(const TCHAR* Arena, const TCHAR* Key) const
{
	TArray<FVector> Out;
	const TSharedPtr<FJsonObject>* O = nullptr;
	const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
	if (!Arenas.IsValid() || !Arenas->TryGetObjectField(Arena, O) || !(*O)->TryGetArrayField(Key, A)) return Out;
	for (const auto& V : *A) Out.Add(WROceanImpl::OPt(V->AsArray()));
	return Out;
}

TArray<float> FWROceanData::PoundBearings(const TCHAR* Key) const
{
	// The Old Island's Pound (yaw 0) as its wall's builder always laid it: the stair towers north, west and south (the
	// Sunwatch mirrors on their plinths beside them), the four sluice gates east toward the sea.
	const bool bSluices = FCString::Strcmp(Key, TEXT("sluices")) == 0;
	TArray<float> Old = bSluices ? TArray<float>{ -24.f, -8.f, 8.f, 24.f } : TArray<float>{ -90.f, 180.f, 90.f };
	if (!bMapFile) return Old;
	// A map file: the data's bearings, world yaws (Data/ocean.json wrote compass bearings, 0 north: ocean_content.mjs turns
	// them into the map's yaws). They must stand where the wall's builder lays its stairs (the Pound's yaw -90 / 180 / +90
	// as a set, mirrored or turned alike); if they don't, the builder's own layout turned by the yaw.
	const auto Turned = [this](const TArray<float>& Local) { TArray<float> Out; for (const float L : Local) Out.Add(FRotator::NormalizeAxis(PoundYaw + L)); return Out; };
	const auto Layout = [&]() { return Turned(Old); };
	const TSharedPtr<FJsonObject>* O = nullptr;
	const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
	if (!Arenas.IsValid() || !Arenas->TryGetObjectField(TEXT("thalassor"), O) || !(*O)->TryGetArrayField(Key, A) || A->Num() == 0) return Layout();
	TArray<float> Out;
	for (const auto& V : *A) Out.Add(FRotator::NormalizeAxis(float(V->AsNumber())));
	// (the stairs checked against the builder's layout; the sluices go with them)
	TArray<float> Stairs;
	if ((*O)->TryGetArrayField(TEXT("stairs"), A)) for (const auto& V : *A) Stairs.Add(FRotator::NormalizeAxis(float(V->AsNumber())));
	bool bFits = Stairs.Num() == 3;
	const TArray<float> StairLayout = Turned({ -90.f, 180.f, 90.f });
	for (const float S : Stairs)
	{
		bool bNear = false;
		for (const float L : StairLayout) bNear |= FMath::Abs(FMath::FindDeltaAngleDegrees(S, L)) < 10.f;
		bFits &= bNear;
	}
	if (!bFits)
	{
		static bool bTold = false;
		if (!bTold) { bTold = true; UE_LOG(LogWildreach, Warning, TEXT("OCEAN %s: the Pound's stairs don't stand round its yaw %.0f as its wall is built; its own layout is used"), *File, PoundYaw); }
		return Layout();
	}
	return Out;
}

FVector FWROceanData::PoundSluiceDir() const
{
	if (!bMapFile) return FVector(1.f, 0.f, 0.f);
	FVector2D Sum = FVector2D::ZeroVector;
	for (const float B : PoundBearings(TEXT("sluices"))) Sum += FVector2D(FMath::Cos(FMath::DegreesToRadians(B)), FMath::Sin(FMath::DegreesToRadians(B)));
	return Sum.IsNearlyZero() ? FRotator(0.f, PoundYaw, 0.f).Vector() : FVector(Sum.GetSafeNormal(), 0.f);
}

TCHAR FWROceanData::GridLetter(const FVector& World) const
{
	if (ZoneW <= 0 || ZoneH <= 0) return TEXT('~');
	const int32 I = FMath::FloorToInt((World.X - ZoneOrigin.X) / ZoneCell), J = FMath::FloorToInt((World.Y - ZoneOrigin.Y) / ZoneCell);
	if (I < 0 || J < 0 || I >= ZoneW || J >= ZoneH || !ZoneRows[J].IsValidIndex(I)) return TEXT('~');
	return ZoneRows[J][I];
}

bool FWROceanData::BoreInlandOf(const FVector& P, float& OutInland) const
{
	if (BoreLine.Num() < 2) return false;
	// In the bore's own axes: In (the way it runs to the shore) and Across (along its front). The line's place along In
	// at P's Across, from the segment that spans it (the nearest, should the line fold).
	const FVector2D In(BoreInland.X, BoreInland.Y), Ac(-In.Y, In.X), Q(P.X, P.Y);
	const double QA = FVector2D::DotProduct(Q, Ac), QI = FVector2D::DotProduct(Q, In);
	bool bAny = false;
	for (int32 i = 0; i + 1 < BoreLine.Num(); ++i)
	{
		const FVector2D A(BoreLine[i].X, BoreLine[i].Y), B(BoreLine[i + 1].X, BoreLine[i + 1].Y);
		const double A0 = FVector2D::DotProduct(A, Ac), A1 = FVector2D::DotProduct(B, Ac);
		if (QA < FMath::Min(A0, A1) || QA > FMath::Max(A0, A1)) continue;
		const double T = FMath::Abs(A1 - A0) > 1.0 ? (QA - A0) / (A1 - A0) : 0.0;
		const float Inland = float(QI - FMath::Lerp(FVector2D::DotProduct(A, In), FVector2D::DotProduct(B, In), T));
		if (!bAny || FMath::Abs(Inland) < FMath::Abs(OutInland)) OutInland = Inland;
		bAny = true;
	}
	return bAny;
}

FVector FWROceanData::BorePoint(float T) const
{
	if (BoreLine.Num() == 0) return FVector::ZeroVector;
	if (BoreLine.Num() == 1 || BoreLength.Num() != BoreLine.Num()) return BoreLine[0];
	const float Want = FMath::Clamp(T, 0.f, 1.f) * BoreLength.Last();
	for (int32 i = 1; i < BoreLine.Num(); ++i)
	{
		if (BoreLength[i] < Want) continue;
		const float Seg = BoreLength[i] - BoreLength[i - 1];
		return FMath::Lerp(BoreLine[i - 1], BoreLine[i], Seg > 1.f ? (Want - BoreLength[i - 1]) / Seg : 0.f);
	}
	return BoreLine.Last();
}

float FWROceanData::CoastX(float Y) const
{
	if (Coast.Num() < 2) return 185000.f;
	for (int32 i = 0; i + 1 < Coast.Num(); ++i)
	{
		const FVector& A = Coast[i];
		const FVector& B = Coast[i + 1];
		if ((Y >= A.Y && Y <= B.Y) || (Y <= A.Y && Y >= B.Y))
		{
			const float T = FMath::Abs(B.Y - A.Y) > 1.f ? (Y - A.Y) / (B.Y - A.Y) : 0.f;
			return FMath::Lerp(A.X, B.X, T);
		}
	}
	return Y < Coast[0].Y ? Coast[0].X : Coast.Last().X;
}

// ================================================================================================ the rules

FName WROcean::Biome() { return WROceanImpl::OBiome; }

bool WROcean::Live()
{
	// Per map: the round island's map has none of the Old Island's lands (WRLand::OwnLandMap).
	static int32 Cached = -1;
	static FString CachedMap;
	if (Cached < 0 || CachedMap != WRLand::CurrentMap()) { CachedMap = WRLand::CurrentMap(); Cached = WRBiome::IsLive(WROceanImpl::OBiome) && FWROceanData::Get().bLoaded ? 1 : 0; }
	return Cached == 1;
}

bool WROcean::Contains(const FVector& World)
{
	if (!Live()) return false;
	const FWROceanData& D = FWROceanData::Get();
	if (!D.Frame.IsInside(FVector2D(World.X, World.Y))) return false;
	// A map that brings the Ocean by its own file (the round island): its zone grid says where it is, its wedge and its
	// sea sector (not the island's biome: every sea cell round the island is biome ocean).
	return !D.bMapFile || D.GridLetter(World) != TEXT('~');
}

FName WROcean::ZoneAt(const FVector& World)
{
	if (!Contains(World)) return NAME_None;
	const FWROceanData& D = FWROceanData::Get();
	static const FName O1(TEXT("O1")), O2(TEXT("O2")), O3(TEXT("O3")), O4(TEXT("O4")), O5(TEXT("O5")), O6(TEXT("O6"));
	if (D.bMapFile)
	{
		// The old land's letters over the wedge (the Spine counts as the Salt Terraces, as on the Old Island by x), and
		// the new ground behind the Spine, O6 the Saltgate Vale.
		switch (D.GridLetter(World))
		{
		case 's': return O1;
		case 'h': return O2;
		case 'k': return O4;
		case 'r': return O5;
		case 'v': return O6;
		default: return O3;
		}
	}
	if (World.X > 250000.f) return O5;
	if (World.X > D.CoastX(World.Y)) return O4;
	// The shelf: north of the cook's y -6,950 (squeezed: -6,865 m), east of x +1,100.
	const bool bShelf = World.Y < -686500.f;
	if (World.X < 130000.f && !(bShelf && World.X > 110000.f)) return O3;
	return bShelf ? O2 : O1;
}

bool WROcean::InSea(const FVector& World)
{
	if (!Contains(World)) return false;
	const FWROceanData& D = FWROceanData::Get();
	if (D.bMapFile)
	{
		// (A map file: the Kelp Forest and the Reef are the sea, as east of the coast was on the Old Island.)
		const TCHAR L = D.GridLetter(World);
		return L == TEXT('k') || L == TEXT('r') || World.Z < WRTide::MeanZ() - 100.f;
	}
	return World.X > D.CoastX(World.Y) || World.Z < WRTide::MeanZ() - 100.f;
}

bool WROcean::InCave(const FVector& World)
{
	if (!Contains(World)) return false;
	const FWROceanData& D = FWROceanData::Get();
	for (const FWROceanData::FCave& C : D.Caves)
	{
		for (const FVector& R : C.Rooms)
		{
			const FVector Centre(C.At.X + R.X, C.At.Y + R.Y, C.At.Z);
			if (FVector::Dist2D(World, Centre) < R.Z + 400.f && World.Z > C.At.Z - 300.f && World.Z < C.At.Z + C.Roof + 300.f) return true;
		}
	}
	return InHall(World);
}

bool WROcean::InHall(const FVector& World)
{
	if (!Contains(World)) return false;
	const FWROceanData& D = FWROceanData::Get();
	for (const FWROceanData::FHallRoom& R : D.HallRooms)
	{
		if (FVector::Dist2D(World, R.At) < R.R + 300.f && World.Z > R.At.Z - 400.f && World.Z < R.At.Z + 900.f) return true;
	}
	return false;
}

bool WROcean::BelowTsunamiLine(const UObject* WorldContext, const FVector& World)
{
	if (!Contains(World)) return false;
	// Seaward of the stones' line and lower than the contour (the bore runs up to the line and no further).
	const FWROceanData& D = FWROceanData::Get();
	const float Ground = WRLand::GroundZAt(World, World.Z);
	if (Ground >= D.TsunamiContour + 30.f) return false;
	// (Seaward of the Spine: the Old Island's west sea lay past x 900 m; a map file's Spine and the Vale behind it.)
	if (D.bMapFile) { const TCHAR L = D.GridLetter(World); return L != TEXT('p') && L != TEXT('v'); }
	return World.X > 90000.f;
}
