// The Graveyard's content (cooks/build-biome-graveyard.md 2.1-2.10): Data/graveyard.json parsed once, and the calls the
// Graveyard's parts share. See WRGraveTypes.h.

#include "WRGraveTypes.h"
#include "Wildreach.h"
#include "WRLand.h"
#include "WRFarm.h"
#include "WRTuning.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"

namespace WRGraveTypesImpl
{
	const FName GBiome(TEXT("graveyard"));

	double GNum(const TSharedPtr<FJsonObject>& O, const TCHAR* K, double Def = 0.0)
	{
		double V = Def;
		if (O.IsValid()) O->TryGetNumberField(K, V);
		return V;
	}
	bool GBool(const TSharedPtr<FJsonObject>& O, const TCHAR* K)
	{
		bool B = false;
		if (O.IsValid()) O->TryGetBoolField(K, B);
		return B;
	}
	FName GName(const TSharedPtr<FJsonObject>& O, const TCHAR* K)
	{
		FString S;
		if (O.IsValid() && O->TryGetStringField(K, S) && !S.IsEmpty()) return FName(*S);
		return NAME_None;
	}
	/** Map metres -> world cm. */
	FVector Cm(double X, double Y, double Z) { return FVector(X * 100.0, Y * 100.0, Z * 100.0); }
	/** [x, y, z...] -> world cm (z optional). */
	FVector PointOf(const TSharedPtr<FJsonValue>& V)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!V.IsValid() || !V->TryGetArray(A) || A->Num() < 2) return FVector::ZeroVector;
		return Cm((*A)[0]->AsNumber(), (*A)[1]->AsNumber(), A->Num() > 2 ? (*A)[2]->AsNumber() : 0.0);
	}
	TArray<FVector> Points(const TSharedPtr<FJsonObject>& O, const TCHAR* K)
	{
		TArray<FVector> Out;
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (O.IsValid() && O->TryGetArrayField(K, A)) for (const TSharedPtr<FJsonValue>& V : *A) Out.Add(PointOf(V));
		return Out;
	}
	FWRGraveData::FSite Site(const TSharedPtr<FJsonObject>& O)
	{
		FWRGraveData::FSite S;
		S.Id = GName(O, TEXT("id"));
		S.Kind = GName(O, TEXT("kind"));
		O->TryGetStringField(TEXT("name"), S.Name);
		S.At = Cm(GNum(O, TEXT("x")), GNum(O, TEXT("y")), GNum(O, TEXT("z")));
		S.Yaw = float(GNum(O, TEXT("yaw")));
		S.Variant = int32(GNum(O, TEXT("variant")));
		S.bLandmark = GBool(O, TEXT("landmark"));
		S.bHand = GBool(O, TEXT("hand"));
		S.bCamp = GBool(O, TEXT("camp"));
		S.bFill = GBool(O, TEXT("fill"));
		FString Z;
		if (O->TryGetStringField(TEXT("zone"), Z) && Z.Len()) S.Zone = Z[0];
		S.Arena = GName(O, TEXT("arena"));
		S.Lair = GName(O, TEXT("lair"));
		S.Room = GName(O, TEXT("room"));
		const TSharedPtr<FJsonValue> Top = O->TryGetField(TEXT("top"));
		if (Top.IsValid() && !Top->IsNull()) S.Top = PointOf(Top);
		return S;
	}
	const FWRLandDef* GLand()
	{
		static const FWRLandDef* L = nullptr;
		static bool bTried = false;
		if (!bTried)
		{
			bTried = true;
			for (const FWRLandDef& D : WRLand::All()) if (D.Biome == GBiome) L = &D;
		}
		return L;
	}
}

bool FWRGraveData::FRoom::Contains(const FVector& P, float Grow) const
{
	if (P.Z < At.Z - 150.f - Grow) return false;
	const float Top = bSpiral || bRamp ? FMath::Max(At.Z, Bottom) + 400.f : At.Z + H * 1.f;
	if (P.Z > Top + Grow) return false;
	if (bSpiral || bRamp)
	{
		if (P.Z < FMath::Min(At.Z, Bottom) - 150.f - Grow) return false;
	}
	const FVector2D Lp = Local(P);
	if (bRound) return Lp.Size() <= W * 0.5f + Grow;
	return FMath::Abs(Lp.X) <= W * 0.5f + Grow && FMath::Abs(Lp.Y) <= L * 0.5f + Grow;
}

FVector2D FWRGraveData::FRoom::Local(const FVector& P) const
{
	const FVector2D D(P.X - At.X, P.Y - At.Y);
	const float C = FMath::Cos(FMath::DegreesToRadians(Yaw)), S = FMath::Sin(FMath::DegreesToRadians(Yaw));
	return FVector2D(D.X * C + D.Y * S, -D.X * S + D.Y * C);
}

const FWRGraveData& FWRGraveData::Get()
{
	using namespace WRGraveTypesImpl;
	// One parse per file: the Old Island's graveyard.json, or the map's own (WRBiome::DataFile) where a map brings the
	// Graveyard (the round island's wildreach_graveyard.json, Tools/terrain/grave_waste_content.mjs). Asked often (every
	// Contains, every catacomb check), so the map's answer is kept until the map changes. Never freed: callers keep
	// pointers into it (a room, a site).
	static TMap<FString, FWRGraveData*> ByFile;
	static FString ForMap;
	static FWRGraveData* Cur = nullptr;
	if (Cur && ForMap == WRLand::CurrentMap()) return *Cur;
	ForMap = WRLand::CurrentMap();
	const FString File = WRBiome::DataFile(GBiome, TEXT("graveyard.json"));
	if (FWRGraveData** Found = ByFile.Find(File)) { Cur = *Found; return *Cur; }
	FWRGraveData& D = *ByFile.Add(File, new FWRGraveData());
	Cur = &D;
	D.File = File;
	D.bMapFile = File != TEXT("graveyard.json");
	const TSharedPtr<FJsonObject> J = FWRTuning::LoadDataFile(File);
	if (!J.IsValid())
	{
		UE_LOG(LogWildreach, Error, TEXT("GRAVEYARD: Data/%s is missing (node Tools/terrain/%s)"), *File, D.bMapFile ? TEXT("grave_waste_content.mjs") : TEXT("graveyard.mjs"));
		return D;
	}
	D.Parse(J);
	if (D.bMapFile)
	{
		// (A map file: the land's box is its zone grid's, the file's frame there being the whole map's heightfield.)
		if (D.ZoneW > 0 && D.ZoneH > 0)
		{
			D.FrameMin = D.ZoneOrigin;
			D.FrameMax = D.ZoneOrigin + FVector2D(D.ZoneW, D.ZoneH) * D.ZoneCell;
		}
		D.MendMapFile();
	}
	D.bLoaded = true;
	UE_LOG(LogWildreach, Log, TEXT("GRAVEYARD from Data/%s: %d sites, %d kit, %d roads, %d tōrō, %d fields, %d trees, %d rooms, %d links"),
		*File, D.Sites.Num(), D.Kit.Num(), D.Roads.Num(), D.Toro.Num(), D.Fields.Num(), D.Trees.Num(), D.Rooms.Num(), D.Links.Num());
	return D;
}

bool FWRGraveData::Parse(const TSharedPtr<FJsonObject>& J)
{
	using namespace WRGraveTypesImpl;
	FWRGraveData& D = *this;
	if (!J.IsValid()) return false;
	const TSharedPtr<FJsonObject>* O = nullptr;
	if (J->TryGetObjectField(TEXT("frame"), O))
	{
		D.FrameMin = FVector2D(GNum(*O, TEXT("x0")), GNum(*O, TEXT("y0"))) * 100.f;
		D.FrameMax = FVector2D(GNum(*O, TEXT("x1")), GNum(*O, TEXT("y1"))) * 100.f;
	}
	if (J->TryGetObjectField(TEXT("borders"), O))
	{
		D.VoidFromY = float(GNum(*O, TEXT("voidFrom"), 4450.0)) * 100.f;
		D.VolcanicToY = float(GNum(*O, TEXT("volcanicTo"), 2560.0)) * 100.f;
	}
	// A map's own file: the old land's zone letters over the wedge (the Old Island's are its land's grid, Data/lands).
	if (J->TryGetObjectField(TEXT("zoneGrid"), O))
	{
		D.ZoneCell = FMath::Max(100.f, float(GNum(*O, TEXT("cell"), 16.0)) * 100.f);
		D.ZoneOrigin = FVector2D(GNum(*O, TEXT("x0")), GNum(*O, TEXT("y0"))) * 100.0;
		D.ZoneW = int32(GNum(*O, TEXT("width")));
		(*O)->TryGetStringArrayField(TEXT("rows"), D.ZoneRows);
		D.ZoneH = D.ZoneRows.Num();
	}
	const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
	if (J->TryGetArrayField(TEXT("sites"), A)) for (const auto& V : *A) D.Sites.Add(Site(V->AsObject()));
	if (J->TryGetArrayField(TEXT("kit"), A)) for (const auto& V : *A) D.Kit.Add(Site(V->AsObject()));
	if (J->TryGetArrayField(TEXT("shrines"), A))
	{
		for (const auto& V : *A)
		{
			const TSharedPtr<FJsonObject> S = V->AsObject();
			FShrine& Sh = D.Shrines.AddDefaulted_GetRef();
			Sh.Id = GName(S, TEXT("id"));
			S->TryGetStringField(TEXT("name"), Sh.Name);
			Sh.At = Cm(GNum(S, TEXT("x")), GNum(S, TEXT("y")), GNum(S, TEXT("z")));
			Sh.bGreat = GBool(S, TEXT("great"));
			Sh.Under = GName(S, TEXT("under"));
		}
	}
	if (J->TryGetArrayField(TEXT("runback"), A))
	{
		for (const auto& V : *A)
		{
			const TSharedPtr<FJsonObject> S = V->AsObject();
			D.Runback.Add({ GName(S, TEXT("boss")), Cm(GNum(S, TEXT("x")), GNum(S, TEXT("y")), GNum(S, TEXT("z"))) });
		}
	}
	if (J->TryGetArrayField(TEXT("roads"), A))
	{
		for (const auto& V : *A)
		{
			const TSharedPtr<FJsonObject> S = V->AsObject();
			FPath& P = D.Roads.AddDefaulted_GetRef();
			P.Id = GName(S, TEXT("id"));
			S->TryGetStringField(TEXT("name"), P.Name);
			P.Width = float(GNum(S, TEXT("w"), 4.0)) * 100.f;
			P.Points = Points(S, TEXT("pts"));
		}
	}
	if (J->TryGetArrayField(TEXT("toro"), A))
	{
		for (const auto& V : *A)
		{
			const TArray<TSharedPtr<FJsonValue>>& T = V->AsArray();
			if (T.Num() < 5) continue;
			D.Toro.Add({ Cm(T[0]->AsNumber(), T[1]->AsNumber(), T[2]->AsNumber()), float(T[3]->AsNumber()), T[4]->AsNumber() > 0.5 });
		}
	}
	if (J->TryGetArrayField(TEXT("fields"), A))
	{
		for (const auto& V : *A)
		{
			const TSharedPtr<FJsonObject> S = V->AsObject();
			FField& F = D.Fields.AddDefaulted_GetRef();
			F.Id = GName(S, TEXT("id"));
			F.Centre = FVector2D(GNum(S, TEXT("x")), GNum(S, TEXT("y"))) * 100.f;
			F.Half = FVector2D(GNum(S, TEXT("hu")), GNum(S, TEXT("hv"))) * 100.f;
			F.bWall = GBool(S, TEXT("wall"));
			F.bSmiths = GBool(S, TEXT("smiths"));
			F.bEnds = GBool(S, TEXT("ends"));
			F.bStaked = GBool(S, TEXT("staked"));
			FString Z;
			if (S->TryGetStringField(TEXT("zone"), Z) && Z.Len()) F.Zone = Z[0];
			const TArray<TSharedPtr<FJsonValue>>* R = nullptr;
			if (S->TryGetArrayField(TEXT("rows"), R))
			{
				for (const auto& RV : *R)
				{
					const TArray<TSharedPtr<FJsonValue>>& Q = RV->AsArray();
					if (Q.Num() < 5) continue;
					F.Rows.Add({ FVector2D(Q[0]->AsNumber(), Q[1]->AsNumber()) * 100.f, FVector2D(Q[2]->AsNumber(), Q[3]->AsNumber()) * 100.f, int32(Q[4]->AsNumber()) });
				}
			}
		}
	}
	if (J->TryGetArrayField(TEXT("trees"), A))
	{
		for (const auto& V : *A)
		{
			const TArray<TSharedPtr<FJsonValue>>& T = V->AsArray();
			if (T.Num() < 7) continue;
			D.Trees.Add({ FName(*T[0]->AsString()), Cm(T[1]->AsNumber(), T[2]->AsNumber(), T[3]->AsNumber()), float(T[4]->AsNumber()) * 100.f, float(T[5]->AsNumber()), float(T[6]->AsNumber()) });
		}
	}
	if (J->TryGetArrayField(TEXT("walls"), A))
	{
		for (const auto& V : *A)
		{
			const TSharedPtr<FJsonObject> S = V->AsObject();
			FWall& W = D.Walls.AddDefaulted_GetRef();
			W.Kind = GName(S, TEXT("kind"));
			W.Field = GName(S, TEXT("field"));
			for (const FVector& P : Points(S, TEXT("pts"))) W.Points.Add(FVector2D(P.X, P.Y));
		}
	}
	if (J->TryGetArrayField(TEXT("stream"), A))
	{
		for (const auto& V : *A)
		{
			const TArray<TSharedPtr<FJsonValue>>& T = V->AsArray();
			if (T.Num() >= 4) D.Stream.Add(FVector4f(float(T[0]->AsNumber() * 100.0), float(T[1]->AsNumber() * 100.0), float(T[2]->AsNumber() * 100.0), float(T[3]->AsNumber() * 100.0)));
		}
	}
	if (J->TryGetObjectField(TEXT("pond"), O))
	{
		D.PondAt = Cm(GNum(*O, TEXT("x")), GNum(*O, TEXT("y")), GNum(*O, TEXT("z")));
		D.PondRadii = FVector2D(GNum(*O, TEXT("rx"), 30.0), GNum(*O, TEXT("ry"), 20.0)) * 100.f;
	}
	if (J->TryGetArrayField(TEXT("bonePits"), A))
	{
		for (const auto& V : *A)
		{
			const TArray<TSharedPtr<FJsonValue>>& T = V->AsArray();
			if (T.Num() < 5) continue;
			D.BonePits.Add(FVector4f(float(T[0]->AsNumber() * 100.0), float(T[1]->AsNumber() * 100.0), float(T[4]->AsNumber() * 100.0), float(T[2]->AsNumber() * 100.0)));
			D.BonePitDepth.Add(float(T[3]->AsNumber() * 100.0));
		}
	}
	if (J->TryGetObjectField(TEXT("hazards"), O))
	{
		if ((*O)->TryGetArrayField(TEXT("subsidence"), A))
		{
			for (const auto& V : *A)
			{
				const TArray<TSharedPtr<FJsonValue>>& T = V->AsArray();
				if (T.Num() < 5) continue;
				D.Subsidence.Add({ Cm(T[0]->AsNumber(), T[1]->AsNumber(), T[2]->AsNumber()), float(T[3]->AsNumber() * 100.0), T[4]->AsNumber() > 0.5 });
			}
		}
		if ((*O)->TryGetArrayField(TEXT("lime"), A))
		{
			for (const auto& V : *A)
			{
				const TArray<TSharedPtr<FJsonValue>>& T = V->AsArray();
				if (T.Num() >= 4) D.Lime.Add({ Cm(T[0]->AsNumber(), T[1]->AsNumber(), T[3]->AsNumber()), float(T[2]->AsNumber() * 100.0) });
			}
		}
	}
	if (J->TryGetArrayField(TEXT("crypts"), A))
	{
		for (const auto& V : *A)
		{
			const TSharedPtr<FJsonObject> S = V->AsObject();
			FCrypt& C = D.Crypts.AddDefaulted_GetRef();
			C.Id = GName(S, TEXT("id"));
			C.Room = GName(S, TEXT("room"));
			C.At = Cm(GNum(S, TEXT("x")), GNum(S, TEXT("y")), GNum(S, TEXT("z")));
			C.Yaw = float(GNum(S, TEXT("yaw")));
			C.Drop = float(GNum(S, TEXT("drop"), 20.0)) * 100.f;
			C.Run = float(GNum(S, TEXT("run"), 30.0)) * 100.f;
			const TArray<TSharedPtr<FJsonValue>>* H = nullptr;
			if (S->TryGetArrayField(TEXT("hole"), H) && H->Num() >= 4)
			{
				C.HoleCentre = Cm((*H)[0]->AsNumber(), (*H)[1]->AsNumber(), GNum(S, TEXT("z")));
				C.HoleHalf = FVector2D((*H)[2]->AsNumber(), (*H)[3]->AsNumber()) * 100.f;
			}
		}
	}
	if (J->TryGetArrayField(TEXT("holes"), A))
	{
		for (const auto& V : *A)
		{
			const TSharedPtr<FJsonObject> S = V->AsObject();
			D.Holes.Add({ GName(S, TEXT("id")), GName(S, TEXT("room")), Cm(GNum(S, TEXT("x")), GNum(S, TEXT("y")), GNum(S, TEXT("z"))), float(GNum(S, TEXT("drop"), 20.0)) * 100.f });
		}
	}
	if (J->TryGetObjectField(TEXT("starMound"), O)) D.StarMound = Cm(GNum(*O, TEXT("x")), GNum(*O, TEXT("y")), GNum(*O, TEXT("z")));
	if (J->TryGetObjectField(TEXT("chapelStair"), O)) D.ChapelStair = Cm(GNum(*O, TEXT("x")), GNum(*O, TEXT("y")), GNum(*O, TEXT("z")));
	if (J->TryGetObjectField(TEXT("catacombs"), O))
	{
		if ((*O)->TryGetArrayField(TEXT("rooms"), A))
		{
			for (const auto& V : *A)
			{
				const TSharedPtr<FJsonObject> S = V->AsObject();
				FRoom& R = D.Rooms.AddDefaulted_GetRef();
				R.Id = GName(S, TEXT("id"));
				R.Kind = GName(S, TEXT("kind"));
				S->TryGetStringField(TEXT("name"), R.Name);
				R.Level = int32(GNum(S, TEXT("level"), 1.0));
				R.At = Cm(GNum(S, TEXT("x")), GNum(S, TEXT("y")), GNum(S, TEXT("z")));
				R.W = float(GNum(S, TEXT("w"), 10.0)) * 100.f;
				R.L = float(GNum(S, TEXT("l"), 10.0)) * 100.f;
				R.H = float(GNum(S, TEXT("h"), 4.0)) * 100.f;
				R.Yaw = float(GNum(S, TEXT("yaw")));
				R.bHand = GBool(S, TEXT("hand"));
				R.bKit = GBool(S, TEXT("kit"));
				R.bRound = GBool(S, TEXT("round"));
				R.bCorridor = GBool(S, TEXT("corridor"));
				R.bDraught = GBool(S, TEXT("draught"));
				R.bSpiral = GBool(S, TEXT("spiral"));
				R.bRamp = GBool(S, TEXT("ramp"));
				double B = 0.0;
				R.Bottom = S->TryGetNumberField(TEXT("bottom"), B) ? float(B * 100.0) : R.At.Z;
				R.Arena = GName(S, TEXT("arena"));
				R.Shrine = GName(S, TEXT("shrine"));
				R.Sealed = GName(S, TEXT("sealed"));
				R.Mouth = GName(S, TEXT("mouth"));
				R.Hole = GName(S, TEXT("hole"));
				const TSharedPtr<FJsonValue> Off = S->TryGetField(TEXT("off"));
				if (Off.IsValid() && !Off->IsNull()) { const FVector P = PointOf(Off); R.Off = FVector2D(P.X, P.Y); }
			}
		}
		if ((*O)->TryGetArrayField(TEXT("links"), A))
		{
			for (const auto& V : *A)
			{
				const TSharedPtr<FJsonObject> S = V->AsObject();
				FLink& L = D.Links.AddDefaulted_GetRef();
				L.A = GName(S, TEXT("a"));
				L.B = GName(S, TEXT("b"));
				L.Level = int32(GNum(S, TEXT("level"), 1.0));
				L.bStub = GBool(S, TEXT("stub"));
				L.Width = float(GNum(S, TEXT("w"), 2.8)) * 100.f;
				L.Height = float(GNum(S, TEXT("h"), 3.0)) * 100.f;
				L.Points = Points(S, TEXT("pts"));
			}
		}
	}
	if (J->TryGetArrayField(TEXT("stair"), A)) for (const auto& V : *A) D.Stair.Add(PointOf(V));
	if (J->TryGetObjectField(TEXT("gravedigger"), O))
	{
		const TSharedPtr<FJsonValue> L = (*O)->TryGetField(TEXT("lair"));
		D.GravediggerLair = PointOf(L);
		D.GravediggerRoute = Points(*O, TEXT("route"));
		D.GravediggerStops = Points(*O, TEXT("stops"));
	}
	if (J->TryGetArrayField(TEXT("processions"), A)) for (const auto& V : *A) D.ProcessionRoads.Add(FName(*V->AsString()));
	if (J->TryGetObjectField(TEXT("resources"), O))
	{
		for (const auto& Pair : (*O)->Values)
		{
			TArray<FNode>& List = D.Resources.FindOrAdd(FName(*Pair.Key));
			const TArray<TSharedPtr<FJsonValue>>* R = nullptr;
			if (!Pair.Value->TryGetArray(R)) continue;
			for (const auto& RV : *R)
			{
				const TArray<TSharedPtr<FJsonValue>>& Q = RV->AsArray();
				if (Q.Num() < 3) continue;
				List.Add({ Cm(Q[0]->AsNumber(), Q[1]->AsNumber(), Q[2]->AsNumber()), Q.Num() > 3 ? FName(*Q[3]->AsString()) : NAME_None });
			}
		}
	}
	if (J->TryGetArrayField(TEXT("secrets"), A))
	{
		for (const auto& V : *A)
		{
			const TSharedPtr<FJsonObject> S = V->AsObject();
			FSecret& X = D.Secrets.AddDefaulted_GetRef();
			X.Id = GName(S, TEXT("id"));
			X.Kind = GName(S, TEXT("kind"));
			X.Room = GName(S, TEXT("room"));
			X.Needs = GName(S, TEXT("needs"));
			X.Tool = GName(S, TEXT("tool"));
			X.At = Cm(GNum(S, TEXT("x")), GNum(S, TEXT("y")), GNum(S, TEXT("z")));
			X.Seconds = float(GNum(S, TEXT("dig"), GNum(S, TEXT("hold"), 3.0)));
			X.Xp = int32(GNum(S, TEXT("xp")));
			const TSharedPtr<FJsonObject>* G = nullptr;
			if (S->TryGetObjectField(TEXT("gives"), G)) for (const auto& P : (*G)->Values) X.Gives.Add(FName(*P.Key), int32(P.Value->AsNumber()));
		}
	}
	if (J->TryGetArrayField(TEXT("lore"), A))
	{
		for (const auto& V : *A)
		{
			const TSharedPtr<FJsonObject> S = V->AsObject();
			D.Lore.Add({ GName(S, TEXT("item")), GName(S, TEXT("site")), GName(S, TEXT("room")) });
		}
	}
	return true;
}

const FWRGraveData::FSite* FWRGraveData::FindSite(FName Id) const
{
	if (const FSite* S = Sites.FindByPredicate([Id](const FSite& Q) { return Q.Id == Id; })) return S;
	return Kit.FindByPredicate([Id](const FSite& Q) { return Q.Id == Id; });
}

const FWRGraveData::FRoom* FWRGraveData::FindRoom(FName Id) const
{
	return Rooms.FindByPredicate([Id](const FRoom& R) { return R.Id == Id; });
}

const FWRGraveData::FPath* FWRGraveData::FindRoad(FName Id) const
{
	return Roads.FindByPredicate([Id](const FPath& R) { return R.Id == Id; });
}

TCHAR FWRGraveData::ZoneAt(const FVector& Pos) const
{
	if (bMapFile)
	{
		// (A map file: the old land's letters carried over the wedge, zoneGrid; '~' outside it.)
		if (ZoneW <= 0 || ZoneH <= 0) return TEXT('~');
		const int32 I = FMath::FloorToInt((Pos.X - ZoneOrigin.X) / ZoneCell), J = FMath::FloorToInt((Pos.Y - ZoneOrigin.Y) / ZoneCell);
		if (I < 0 || J < 0 || I >= ZoneW || J >= ZoneH || !ZoneRows[J].IsValidIndex(I)) return TEXT('~');
		return ZoneRows[J][I];
	}
	const FWRLandDef* L = WRGraveTypesImpl::GLand();
	return L ? L->GridLetter(L->ToMap(Pos)) : TCHAR(0);
}

float FWRGraveData::TurnAt(const FVector& Pos) const
{
	// The samples' turns round Pos, weighted by nearness (a sample under Pos is the answer: a site asks at its own spot),
	// averaged as directions so 179 and -179 meet.
	if (!bMapFile || TurnPoints.Num() == 0) return 0.f;
	const FVector2D P(Pos);
	constexpr int32 K = 8;
	int32 Best[K];
	float BestD[K];
	int32 Have = 0;
	for (int32 i = 0; i < TurnPoints.Num(); ++i)
	{
		const float Dd = float(FVector2D::DistSquared(TurnPoints[i], P));
		if (Have < K) { Best[Have] = i; BestD[Have] = Dd; ++Have; }
		else
		{
			int32 Worst = 0;
			for (int32 k = 1; k < K; ++k) if (BestD[k] > BestD[Worst]) Worst = k;
			if (Dd >= BestD[Worst]) continue;
			Best[Worst] = i;
			BestD[Worst] = Dd;
		}
	}
	FVector2D Sum = FVector2D::ZeroVector;
	for (int32 k = 0; k < Have; ++k)
	{
		// (1 at the sample's own spot, a hundredth 10 m off)
		const float W = 1.e4f / (BestD[k] + 1.e4f);
		const float A = FMath::DegreesToRadians(TurnDegrees[Best[k]]);
		Sum += FVector2D(FMath::Cos(A), FMath::Sin(A)) * W;
	}
	return Sum.IsNearlyZero(1.e-9) ? 0.f : float(FMath::RadiansToDegrees(FMath::Atan2(Sum.Y, Sum.X)));
}

void FWRGraveData::MendMapFile()
{
	using namespace WRGraveTypesImpl;
	// (slice 8, the round island: Tools/terrain/grave_waste_content.mjs moves the Old Island's rows onto the map in the
	// same order, so each row here pairs with its old self. The pairs give the map's turn everywhere (TurnAt), and mend
	// what the move left unusable: rows it couldn't read as points stayed where they stood on the Old Island, a lime pit's
	// radius was taken for a height, a spiral's lower floor didn't sink with its room, and things on a road that ran
	// where the round island's ground lies higher or lower (the neck, Rootgrave's pass) kept the old road's height.)
	FWRGraveData Old;
	if (!Old.Parse(FWRTuning::LoadDataFile(TEXT("graveyard.json"))))
	{
		UE_LOG(LogWildreach, Warning, TEXT("GRAVEYARD %s: Data/graveyard.json is missing: the map file's rows are taken as they are"), *File);
		return;
	}
	constexpr float NoGround = -1.0e9f;
	const auto Ground = [](const FVector& P) { return WRLand::GroundZAt(P, P.Z); };
	const auto Sample = [this](const FVector& At, float Turn) { TurnPoints.Add(FVector2D(At)); TurnDegrees.Add(Turn); };
	// On the Graveyard's ground here: its wedge's grid, or where the map's zones say graveyard (the grid's cells are
	// coarse at its wandering borders).
	const auto OnLand = [this](const FVector& P) { return ZoneAt(P) != TEXT('~') || WRLand::BiomeAt(P) == GBiome; };
	int32 Snapped = 0, Dropped = 0, Moved = 0;

	// ---- the sites and the kit: their turns; what the map put off the Graveyard isn't built; on the ground ----
	const auto MendSites = [&](TArray<FSite>& Now, const TArray<FSite>& Was)
	{
		for (int32 i = Now.Num() - 1; i >= 0; --i)
		{
			FSite& S = Now[i];
			if (!OnLand(S.At))
			{
				UE_LOG(LogWildreach, Log, TEXT("GRAVEYARD %s: %s (%s) lies off the Graveyard on this map, not built"), *File, *S.Id.ToString(), *S.Kind.ToString());
				Now.RemoveAt(i);
				++Dropped;
				continue;
			}
			if (const FSite* O = Was.FindByPredicate([&S](const FSite& Q) { return Q.Id == S.Id; }))
			{
				S.Turn = FMath::FindDeltaAngleDegrees(O->Yaw, S.Yaw);
				Sample(S.At, S.Turn);
			}
			// (The crypt mouths and the shafts keep their own heights: the porch's flat and the slumped rim the ground was
			// cut to; everything else stands on the map's ground, as the Old Island's did on its own.)
			if (S.Kind == TEXT("crypt_mouth") || S.Kind == TEXT("subsidence_hole")) continue;
			const float G = Ground(S.At);
			if (FMath::Abs(G - S.At.Z) > 50.f) ++Snapped;
			S.At.Z = G;
		}
	};
	MendSites(Sites, Old.Sites);
	MendSites(Kit, Old.Kit);

	// ---- the tōrō and the trees: their turns; the road tōrō on the ground (the Stair's stand on its flights) ----
	if (Toro.Num() == Old.Toro.Num())
	{
		for (int32 i = 0; i < Toro.Num(); ++i) Sample(Toro[i].At, FMath::FindDeltaAngleDegrees(Old.Toro[i].Yaw, Toro[i].Yaw));
	}
	for (FToro& T : Toro)
	{
		if (T.bStair) continue;
		const float G = Ground(T.At);
		if (FMath::Abs(G - T.At.Z) > 50.f) ++Snapped;
		T.At.Z = G;
	}
	if (Trees.Num() == Old.Trees.Num())
	{
		for (int32 i = 0; i < Trees.Num(); ++i)
		{
			Trees[i].Turn = FMath::FindDeltaAngleDegrees(Old.Trees[i].Yaw, Trees[i].Yaw);
			Sample(Trees[i].Base, Trees[i].Turn);
		}
	}
	for (FTree& T : Trees) T.Base.Z = Ground(T.Base);

	// ---- the catacombs: their turns; a spiral's lower floor sinks with its room ----
	for (FRoom& R : Rooms)
	{
		const FRoom* O = Old.FindRoom(R.Id);
		if (!O) continue;
		Sample(R.At, FMath::FindDeltaAngleDegrees(O->Yaw, R.Yaw));
		if ((R.bSpiral || R.bRamp) && FMath::IsNearlyEqual(R.Bottom, O->Bottom, 1.f) && !FMath::IsNearlyEqual(R.At.Z, O->At.Z, 1.f))
		{
			R.Bottom += R.At.Z - O->At.Z;
			++Moved;
		}
	}

	// ---- the crypts: their turns; the stair down to its room's floor, stopping short of the room, the passage on to it ----
	for (FCrypt& C : Crypts)
	{
		if (const FCrypt* O = Old.Crypts.FindByPredicate([&C](const FCrypt& Q) { return Q.Id == C.Id; }))
		{
			Sample(C.At, FMath::FindDeltaAngleDegrees(O->Yaw, C.Yaw));
			// Its hole where the map's ground was cut for it (round_ground.mjs: 2.5 m on along its yaw, square to it): the
			// move carried the hole's middle as a point of its own, a metre or two off the cut.
			if (!O->HoleCentre.IsZero()) C.HoleCentre = C.At + FRotator(0.f, C.Yaw, 0.f).RotateVector(FRotator(0.f, O->Yaw, 0.f).UnrotateVector(O->HoleCentre - O->At));
		}
		const FRoom* R = FindRoom(C.Room);
		if (!R) continue;
		// The stair ends on its room's floor (the move kept the drop as it was, the room sank or rose with its own ground).
		if (C.At.Z - R->At.Z > 300.f) C.Drop = C.At.Z - R->At.Z;
		// The room in the mouth's frame, and where along the mouth's line its box begins: the stair stops 2 m short of it
		// (the map stretched some rooms away and drew others closer; on the Old Island each lay 40 m straight on).
		const FRotator Yr(0.f, C.Yaw, 0.f);
		const FVector Lr = Yr.UnrotateVector(R->At - C.At);
		const float Rel = FMath::DegreesToRadians(R->Yaw - C.Yaw);
		const float HX = R->W * 0.5f, HY = R->bRound ? R->W * 0.5f : R->L * 0.5f;
		const float NearX = Lr.X - (R->bRound ? HX : FMath::Abs(FMath::Cos(Rel)) * HX + FMath::Abs(FMath::Sin(Rel)) * HY);
		C.Run = FMath::Max(C.Drop * 1.15f, FMath::Min(C.Run, NearX - 200.f));
		// The level passage from the stair's foot heads for the room's middle; its door is where that line enters the room.
		const FVector Foot = C.At + Yr.Vector() * C.Run - FVector(0.f, 0.f, C.Drop);
		const FVector2D F = R->Local(Foot);
		float T = 0.f;
		if (R->bRound) T = F.Size() > HX ? 1.f - HX / F.Size() : 0.f;
		else
		{
			if (FMath::Abs(F.X) > HX) T = FMath::Max(T, 1.f - HX / FMath::Abs(F.X));
			if (FMath::Abs(F.Y) > HY) T = FMath::Max(T, 1.f - HY / FMath::Abs(F.Y));
		}
		C.Door = FVector(FMath::Lerp(FVector2D(Foot), FVector2D(R->At), T), R->At.Z);
	}

	// ---- the fields: the turn of their rows (north to south on the Old Island), else the map's turn at their middle ----
	for (FField& F : Fields)
	{
		const FField* O = Old.Fields.FindByPredicate([&F](const FField& Q) { return Q.Id == F.Id; });
		bool bDone = false;
		for (int32 r = 0; O && r < F.Rows.Num() && r < O->Rows.Num() && !bDone; ++r)
		{
			const FVector2D A = F.Rows[r].B - F.Rows[r].A, B = O->Rows[r].B - O->Rows[r].A;
			if (A.Size() < 100.f || B.Size() < 100.f) continue;
			F.Turn = FMath::FindDeltaAngleDegrees(FMath::RadiansToDegrees(FMath::Atan2(B.Y, B.X)), FMath::RadiansToDegrees(FMath::Atan2(A.Y, A.X)));
			bDone = true;
		}
		if (!bDone) F.Turn = TurnAt(FVector(F.Centre, 0.f));
	}

	// ---- the lime pits: a radius the move took for a height comes back from the old file, the slurry as high over the
	// map's ground as it stood over the Old Island's (its land's samples are read on every map) ----
	const FWRLandDef* OldLand = WRLand::Find(GBiome);
	for (int32 i = 0; i < Lime.Num() && i < Old.Lime.Num(); ++i)
	{
		FLime& L = Lime[i];
		if (L.Radius > 0.f && FMath::IsNearlyEqual(L.Radius, Old.Lime[i].Radius, 1.f)) continue;
		L.Radius = Old.Lime[i].Radius;
		float Lift = 0.f;
		if (OldLand && OldLand->bHeightfield)
		{
			const FVector2D M = OldLand->ToMap(Old.Lime[i].At);
			Lift = FMath::Clamp(float(Old.Lime[i].At.Z - OldLand->ToWorld(M, OldLand->Height(M)).Z), -200.f, 200.f);
		}
		L.At.Z = Ground(L.At) + Lift;
		++Moved;
	}

	// ---- the gathering: a row the move couldn't read (an owner's id after its point) still stands where it stood on the
	// Old Island: it goes with its owner (a site or kit row, a field, a room) as the owner moved; then on the ground, but
	// in a room ----
	for (TPair<FName, TArray<FNode>>& Pair : Resources)
	{
		TArray<FNode>& List = Pair.Value;
		const TArray<FNode>* Was = Old.Resources.Find(Pair.Key);
		for (int32 i = List.Num() - 1; i >= 0; --i)
		{
			FNode& N = List[i];
			const FNode* O = Was && Was->IsValidIndex(i) ? &(*Was)[i] : nullptr;
			const FRoom* Room = N.Of.IsNone() ? nullptr : FindRoom(N.Of);
			if (O && FVector2D::Distance(FVector2D(N.At), FVector2D(O->At)) < 1.f)
			{
				bool bMended = false;
				const FSite* S = N.Of.IsNone() ? nullptr : FindSite(N.Of);
				const FSite* OS = N.Of.IsNone() ? nullptr : Old.FindSite(N.Of);
				const FField* Fd = Fields.FindByPredicate([&N](const FField& Q) { return Q.Id == N.Of; });
				const FField* OFd = Old.Fields.FindByPredicate([&N](const FField& Q) { return Q.Id == N.Of; });
				const FRoom* ORoom = N.Of.IsNone() ? nullptr : Old.FindRoom(N.Of);
				if (S && OS) { N.At = S->At + FRotator(0.f, S->Turn, 0.f).RotateVector(O->At - OS->At); bMended = true; }
				else if (Fd && OFd) { N.At = FVector(Fd->Centre, 0.f) + FRotator(0.f, Fd->Turn, 0.f).RotateVector(FVector(FVector2D(O->At) - OFd->Centre, 0.f)); bMended = true; }
				else if (Room && ORoom) { N.At = Room->At + FRotator(0.f, Room->Yaw - ORoom->Yaw, 0.f).RotateVector(O->At - ORoom->At); bMended = true; }
				if (!bMended || !OnLand(N.At))
				{
					// (its owner isn't on this map's Graveyard: k16, which the map put across the border)
					List.RemoveAt(i);
					++Dropped;
					continue;
				}
				++Moved;
			}
			if (Room) continue;
			const float G = WRLand::GroundZAt(N.At, NoGround);
			if (G > NoGround * 0.5f)
			{
				if (FMath::Abs(G - N.At.Z) > 50.f) ++Snapped;
				N.At.Z = G;
			}
		}
	}
	UE_LOG(LogWildreach, Log, TEXT("GRAVEYARD %s mended against Data/graveyard.json: %d turn samples, %d rows set on the map's ground, %d moved or mended, %d off the Graveyard dropped"),
		*File, TurnPoints.Num(), Snapped, Moved, Dropped);
}

// ================================================================================================ the land's calls

FName WRGrave::Biome() { return WRGraveTypesImpl::GBiome; }

float WRGraveSky::BloodMoon = 0.f;
float WRGraveSky::Corruption = 0.f;

bool WRGrave::Live()
{
	return WRBiome::IsLive(WRGraveTypesImpl::GBiome);
}

bool WRGrave::MapGround(const FVector& At, float Up, float Down, FVector& Out)
{
	if (!FWRGraveData::Get().bMapFile) return false;
	constexpr float NoGround = -1.0e9f;
	const float Z = WRLand::GroundZAt(At, NoGround);
	if (Z < NoGround * 0.5f || Z > At.Z + Up || Z < At.Z - Down) return false;
	Out = FVector(At.X, At.Y, Z);
	return true;
}

bool WRGrave::Contains(const FVector& Pos)
{
	if (!Live()) return false;
	// A map that brings the Graveyard by its own file (the round island): its land's zones say where it is (biome
	// "graveyard"; the file's frame is the whole map, and the zones' borders wander).
	if (FWRGraveData::Get().bMapFile) return WRLand::BiomeAt(Pos) == WRGraveTypesImpl::GBiome;
	const FWRLandDef* L = WRLand::At(Pos);
	if (!L || L->Biome != WRGraveTypesImpl::GBiome) return false;
	const TCHAR Z = FWRGraveData::Get().ZoneAt(Pos);
	return Z != 0 && Z != TEXT('~');
}

const FWRGraveData::FRoom* WRGrave::RoomAt(const FVector& Pos)
{
	const FWRGraveData& D = FWRGraveData::Get();
	if (!D.bLoaded || Pos.X < D.FrameMin.X || Pos.Y < D.FrameMin.Y || Pos.X > D.FrameMax.X || Pos.Y > D.FrameMax.Y) return nullptr;
	for (const FWRGraveData::FRoom& R : D.Rooms) if (R.Contains(Pos, 50.f)) return &R;
	return nullptr;
}

bool WRGrave::InCatacombs(const FVector& Pos)
{
	if (!Live()) return false;
	const FWRGraveData& D = FWRGraveData::Get();
	if (!D.bLoaded || Pos.X < D.FrameMin.X || Pos.Y < D.FrameMin.Y || Pos.X > D.FrameMax.X || Pos.Y > D.FrameMax.Y) return false;
	// Fast out: anything well above the ground here is out in the open.
	float Ground = 0.f;
	if (WRLand::GroundUnder(Pos, Ground) && Pos.Z > Ground - 150.f) return false;
	if (RoomAt(Pos)) return true;
	for (const FWRGraveData::FLink& L : D.Links)
	{
		for (int32 i = 0; i + 1 < L.Points.Num(); ++i)
		{
			const FVector& A = L.Points[i];
			const FVector& B = L.Points[i + 1];
			if (FMath::Abs(Pos.Z - (A.Z + B.Z) * 0.5f - L.Height * 0.5f) > L.Height + 300.f) continue;
			if (FMath::PointDistToSegment(FVector(Pos.X, Pos.Y, 0.f), FVector(A.X, A.Y, 0.f), FVector(B.X, B.Y, 0.f)) < L.Width * 0.5f + 80.f) return true;
		}
	}
	for (const FWRGraveData::FCrypt& C : D.Crypts)
	{
		const FVector Dir = FRotator(0.f, C.Yaw, 0.f).Vector();
		const FVector Foot = C.At + Dir * (C.Run + 400.f) - FVector(0.f, 0.f, C.Drop);
		if (FMath::PointDistToSegment(Pos, C.At, Foot) < 350.f) return true;
		// (a map file: the level passage turning from the stair's foot to its room's door)
		if (!C.Door.IsZero() && FMath::PointDistToSegment(Pos, C.At + Dir * C.Run - FVector(0.f, 0.f, C.Drop), C.Door) < 350.f) return true;
	}
	for (const FWRGraveData::FHole& H : D.Holes)
	{
		if (FVector::Dist2D(Pos, H.At) < 350.f && Pos.Z < H.At.Z && Pos.Z > H.At.Z - H.Drop - 200.f) return true;
	}
	return false;
}

int32 WRGrave::LevelAt(const FVector& Pos)
{
	if (const FWRGraveData::FRoom* R = RoomAt(Pos)) return R->Level;
	if (!InCatacombs(Pos)) return 0;
	const FWRGraveData& D = FWRGraveData::Get();
	int32 Best = 1;
	float BestD = TNumericLimits<float>::Max();
	for (const FWRGraveData::FLink& L : D.Links)
	{
		for (const FVector& P : L.Points)
		{
			const float Dd = float(FVector::DistSquared(P, Pos));
			if (Dd < BestD) { BestD = Dd; Best = L.Level; }
		}
	}
	return Best;
}

bool WRGrave::InDraught(const FVector& Pos)
{
	const FWRGraveData::FRoom* R = RoomAt(Pos);
	return R && R->bDraught;
}

TCHAR WRGrave::ZoneAt(const FVector& Pos)
{
	if (!Live()) return 0;
	if (InCatacombs(Pos)) return TEXT('c');
	if (!Contains(Pos)) return 0;
	const FWRGraveData& D = FWRGraveData::Get();
	const TCHAR Z = D.ZoneAt(Pos);
	if (!D.bMapFile || Z != TEXT('~')) return Z;
	// (A map file where its zones say graveyard but its coarse grid doesn't: the island's own sub-zone, G5 the Downs as
	// the Grave Fields' grass and G6 the Spine's face as the Spine, as the grid writes them.)
	const FName Sub = WRLand::ZoneAt(Pos);
	return Sub == TEXT("G2") ? TEXT('2') : Sub == TEXT("G3") ? TEXT('3') : Sub == TEXT("G4") ? TEXT('4') : Sub == TEXT("G6") ? TEXT('s') : TEXT('1');
}
