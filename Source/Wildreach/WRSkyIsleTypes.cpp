// The Sky islands' content (cooks/build-biome-sky.md 2.1-2.10): Data/sky.json parsed once, the islands' shape, and the
// calls the Sky's parts share (where, which zone, the wind, the updrafts, the rotors and downbursts). See WRSkyIsleTypes.h.

#include "WRSkyIsleTypes.h"
#include "Wildreach.h"
#include "WRLand.h"
#include "WRFarm.h"
#include "WRSurvival.h"
#include "WRTuning.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"

namespace WRSkyIsleImpl
{
	const FName SBiome(TEXT("sky_islands"));
	TArray<FVector> GDrift;

	double SNum(const TSharedPtr<FJsonObject>& O, const TCHAR* K, double Def = 0.0)
	{
		double V = Def;
		if (O.IsValid()) O->TryGetNumberField(K, V);
		return V;
	}
	bool SBool(const TSharedPtr<FJsonObject>& O, const TCHAR* K)
	{
		bool B = false;
		if (O.IsValid() && !O->TryGetBoolField(K, B))
		{
			double N = 0.0;
			if (O->TryGetNumberField(K, N)) B = N != 0.0;
		}
		return B;
	}
	FName SName(const TSharedPtr<FJsonObject>& O, const TCHAR* K)
	{
		FString S;
		if (O.IsValid() && O->TryGetStringField(K, S) && !S.IsEmpty()) return FName(*S);
		return NAME_None;
	}
	FVector Cm(double X, double Y, double Z) { return FVector(X * 100.0, Y * 100.0, Z * 100.0); }
	/** [x, y, z...] -> world cm (z optional). */
	FVector PointOf(const TSharedPtr<FJsonValue>& V)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!V.IsValid() || !V->TryGetArray(A) || A->Num() < 2) return FVector::ZeroVector;
		const double Z = A->Num() > 2 && (*A)[2]->Type == EJson::Number ? (*A)[2]->AsNumber() : 0.0;
		return Cm((*A)[0]->AsNumber(), (*A)[1]->AsNumber(), Z);
	}
	FVector PointField(const TSharedPtr<FJsonObject>& O, const TCHAR* K)
	{
		return O.IsValid() && O->HasField(K) ? PointOf(O->TryGetField(K)) : FVector::ZeroVector;
	}
	TMap<FName, int32> Gives(const TSharedPtr<FJsonObject>& O)
	{
		TMap<FName, int32> Out;
		const TSharedPtr<FJsonObject>* G = nullptr;
		if (O.IsValid() && O->TryGetObjectField(TEXT("gives"), G))
		{
			for (const auto& Pair : (*G)->Values) Out.Add(FName(*Pair.Key), int32(Pair.Value->AsNumber()));
		}
		return Out;
	}
	TCHAR ZoneLetter(const FString& Z) { return Z.Len() >= 2 && Z[0] == 'W' ? Z[1] : (Z.Len() ? Z[0] : TCHAR('1')); }
	/** A seeded wobble in -1..1 round an outline (three harmonics). */
	float Wobble(int32 Seed, float A)
	{
		const float S1 = float(Seed % 97) * 0.37f, S2 = float(Seed % 61) * 0.71f, S3 = float(Seed % 43) * 1.13f;
		return 0.5f * FMath::Sin(3.f * A + S1) + 0.3f * FMath::Sin(5.f * A + S2) + 0.2f * FMath::Sin(7.f * A + S3);
	}
	FWRSkyIsleData::FSite Site(const TSharedPtr<FJsonObject>& O, const FWRSkyIsleData& D)
	{
		FWRSkyIsleData::FSite S;
		S.Id = SName(O, TEXT("id"));
		S.Kind = SName(O, TEXT("kind"));
		O->TryGetStringField(TEXT("name"), S.Name);
		S.Island = SName(O, TEXT("island"));
		S.Shrine = SName(O, TEXT("shrine"));
		S.Yaw = float(SNum(O, TEXT("yaw")));
		S.Variant = int32(SNum(O, TEXT("variant")));
		S.Cave = int32(SNum(O, TEXT("cave")));
		S.bLandmark = SBool(O, TEXT("landmark"));
		S.bHand = SBool(O, TEXT("hand"));
		S.bCamp = SBool(O, TEXT("camp"));
		S.bFill = SBool(O, TEXT("fill"));
		S.bGround = SBool(O, TEXT("ground"));
		S.bUnder = SBool(O, TEXT("under"));
		S.bSecret = SBool(O, TEXT("secret"));
		S.At = Cm(SNum(O, TEXT("x")), SNum(O, TEXT("y")), SNum(O, TEXT("z")));
		if (const FWRSkyIsleData::FIsland* I = D.FindIsland(S.Island))
		{
			S.At.Z = I->TopZ(S.At);
		}
		else if (!O->HasField(TEXT("z")))
		{
			float Z = 0.f;
			if (WRLand::GroundUnder(FVector(S.At.X, S.At.Y, 2.0e5f), Z)) S.At.Z = Z;
		}
		if (O->HasField(TEXT("to"))) S.To = PointField(O, TEXT("to"));
		S.ToIsland = SName(O, TEXT("toIsland"));
		if (const FWRSkyIsleData::FIsland* T = D.FindIsland(S.ToIsland)) S.To.Z = T->TopZ(S.To);
		return S;
	}
	float Smooth(float E0, float E1, float X)
	{
		const float T = FMath::Clamp((X - E0) / (E1 - E0), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}
	/** Smooth value noise in -1..1 over a unit lattice (the same on every machine: an island's ground collides). */
	float Noise2(float X, float Y)
	{
		const auto H = [](int32 A, int32 B) { uint32 V = uint32(A) * 374761393u + uint32(B) * 668265263u; V = (V ^ (V >> 13)) * 1274126177u; return float((V ^ (V >> 16)) & 0xffffu) / 65535.f; };
		const int32 X0 = FMath::FloorToInt(X), Y0 = FMath::FloorToInt(Y);
		const float Fx = X - X0, Fy = Y - Y0, Sx = Fx * Fx * (3.f - 2.f * Fx), Sy = Fy * Fy * (3.f - 2.f * Fy);
		const float A = FMath::Lerp(H(X0, Y0), H(X0 + 1, Y0), Sx), B = FMath::Lerp(H(X0, Y0 + 1), H(X0 + 1, Y0 + 1), Sx);
		return FMath::Lerp(A, B, Sy) * 2.f - 1.f;
	}
}

// ================================================================================================ an island's shape

FVector WRSkyIsles::DriftOf(int32 IslandIndex)
{
	return WRSkyIsleImpl::GDrift.IsValidIndex(IslandIndex) ? WRSkyIsleImpl::GDrift[IslandIndex] : FVector::ZeroVector;
}

void WRSkyIsles::SetDrift(int32 IslandIndex, const FVector& Offset)
{
	if (IslandIndex < 0) return;
	if (WRSkyIsleImpl::GDrift.Num() <= IslandIndex) WRSkyIsleImpl::GDrift.SetNumZeroed(IslandIndex + 1);
	WRSkyIsleImpl::GDrift[IslandIndex] = Offset;
}

FVector FWRSkyIsleData::FIsland::Now() const
{
	return Centre + WRSkyIsles::DriftOf(Index);
}

FVector2D FWRSkyIsleData::FIsland::Local(const FVector& P) const
{
	const FVector C = Now();
	const FVector2D D(P.X - C.X, P.Y - C.Y);
	const float Cs = FMath::Cos(FMath::DegreesToRadians(Yaw)), Sn = FMath::Sin(FMath::DegreesToRadians(Yaw));
	return FVector2D(D.X * Cs + D.Y * Sn, -D.X * Sn + D.Y * Cs);
}

FVector2D FWRSkyIsleData::FIsland::World2D(const FVector2D& L) const
{
	const FVector C = Now();
	const float Cs = FMath::Cos(FMath::DegreesToRadians(Yaw)), Sn = FMath::Sin(FMath::DegreesToRadians(Yaw));
	return FVector2D(C.X + L.X * Cs - L.Y * Sn, C.Y + L.X * Sn + L.Y * Cs);
}

float FWRSkyIsleData::FIsland::EdgeRadius(float A) const
{
	const float Ca = FMath::Cos(A) / R(), Sa = FMath::Sin(A) / RMin();
	const float Ellipse = 1.f / FMath::Max(1e-6f, FMath::Sqrt(Ca * Ca + Sa * Sa));
	return Ellipse * (0.98f + 0.06f * WRSkyIsleImpl::Wobble(Seed, A));
}

float FWRSkyIsleData::FIsland::Rho(const FVector& P) const
{
	const FVector2D L = Local(P);
	const float D = L.Size();
	if (D < 1.f) return 0.f;
	return D / EdgeRadius(FMath::Atan2(L.Y, L.X));
}

float FWRSkyIsleData::FIsland::Dome() const
{
	if (bSpire) return 900.f;
	return FMath::Clamp(Size * 0.03f, 300.f, 1200.f);
}

float FWRSkyIsleData::FIsland::RootDepth() const
{
	// Floating-island roots taper 1.5-3x the radius under the rim (the Hallelujah pillars' proportions), seeded.
	const float K = 1.5f + 1.5f * FMath::Frac(float(Seed) * 0.618034f);
	return FMath::Clamp(RMin() * K + Beard * 0.5f, 2500.f, 42000.f);
}

float FWRSkyIsleData::FIsland::WaterZ() const
{
	if (bLagoon) return Centre.Z + WRSkyIsles::DriftOf(Index).Z + 100.f;
	if (bPool) return Centre.Z + WRSkyIsles::DriftOf(Index).Z + Dome() * (1.f - 0.25f * 0.25f) - 30.f;
	return -1.0e9f;
}

float FWRSkyIsleData::FIsland::TopZ(const FVector& P) const
{
	using WRSkyIsleImpl::Smooth;
	const FVector C = Now();
	const float Rh = FMath::Min(Rho(P), 1.05f);
	const float D = Dome();
	float H = D * (1.f - Rh * Rh);
	// Terraces (the Kitewrights' farm steps): the dome cut into flats with 35-degree risers a walk can take.
	if (Terraces > 0)
	{
		// (the dome's fall past the rim, Rho over 1, stays a smooth fall: not cut into a step down)
		const float Below = FMath::Min(H, 0.f);
		const float Step = D / float(Terraces + 1);
		const float Lvl = FMath::Max(H, 0.f) / Step;
		const float Base = FMath::FloorToFloat(Lvl);
		const float Fr = Lvl - Base;
		H = (Base + Smooth(0.72f, 1.f, Fr)) * Step + Below;
	}
	// The lip rolls over the last 6% (turf overhanging the rim, the Faroe cliffs' way). (After the terraces: cut into
	// steps, its 60 cm roll became a whole step down, a 50-degree bank 2-2.7 m high round a terraced island's rim that a
	// lift's gangway ran into and nobody could climb, 12-05.)
	H -= 60.f * Smooth(0.94f, 1.f, Rh);
	// Rolling ground on a big plain top (the Drift's landmasses, 300-830 m since 12-03): low hills and hollows up to 3% of
	// its size over 300 m (15 m on an 800 m island), none at the lip (it rolls over as ever) nor round a pool; none on
	// terraces, a lagoon, a hill, a tilt or a spire. (A 12 m dome over 800 m read as a flat green plate.)
	if (Size > 30000.f && Terraces <= 0 && !bLagoon && !bHill && !bSpire && FMath::Abs(Tilt) <= 0.1f)
	{
		const FVector2D L = Local(P);
		const float Amp = FMath::Min(2400.f, (Size - 30000.f) * 0.03f), Sc = Size * 0.16f;
		const float Nz = WRSkyIsleImpl::Noise2(L.X / Sc + float(Seed % 97) * 0.37f, L.Y / Sc - float(Seed % 89) * 0.21f) * 0.65f
			+ WRSkyIsleImpl::Noise2(L.X / (Sc * 0.45f) + 11.f, L.Y / (Sc * 0.45f) + float(Seed % 83) * 0.13f) * 0.35f;
		float Fade = Smooth(1.f, 0.8f, Rh);
		if (bPool) Fade *= Smooth(0.2f, 0.42f, Rh);
		H += Amp * Nz * Fade;
	}
	// The Kitefield's hill, up which the death-kites stand.
	if (bHill)
	{
		const FVector2D L = Local(P);
		const float Dh = FVector2D::Distance(L, FVector2D(R() * 0.2f, 0.f));
		H += 2500.f * FMath::Exp(-FMath::Square(Dh / (RMin() * 0.55f)));
	}
	// A rain lagoon: a basin 12 m deep inside a rim of turf (Gulper's Bight).
	if (bLagoon)
	{
		const float W = WaterZ() - C.Z;
		const float Basin = W - 1200.f * Smooth(0.78f, 0.45f, Rh);
		H = FMath::Lerp(H, FMath::Min(H, Basin), Smooth(0.86f, 0.74f, Rh));
	}
	// A still pool in the middle (2.5 m deep).
	if (bPool)
	{
		const float W = WaterZ() - C.Z;
		H = FMath::Min(H, FMath::Lerp(H, W - 250.f, Smooth(0.27f, 0.12f, Rh)));
	}
	// A tilted island (the Drowned Garden, its keel half spent): the whole top leans along its long axis.
	if (FMath::Abs(Tilt) > 0.1f)
	{
		H += Local(P).X * FMath::Tan(FMath::DegreesToRadians(Tilt));
	}
	return C.Z + H;
}

// ================================================================================================ the file

const FWRSkyIsleData& FWRSkyIsleData::Get()
{
	using namespace WRSkyIsleImpl;
	// One parse per file: the Old Island's sky.json, or the map's own (WRBiome::DataFile) where a map brings the Sky (the
	// round island's wildreach_sky_islands.json, Tools/terrain/sky_content.mjs). Asked very often (every Contains, every
	// mover's tick), so the map's answer is kept until the map changes. Never freed: callers keep pointers into it.
	static TMap<FString, FWRSkyIsleData*> ByFile;
	static FString ForMap;
	static FWRSkyIsleData* Cur = nullptr;
	if (Cur && ForMap == WRLand::CurrentMap()) return *Cur;
	ForMap = WRLand::CurrentMap();
	const FString File = WRBiome::DataFile(SBiome, TEXT("sky.json"));
	if (FWRSkyIsleData** Found = ByFile.Find(File)) { Cur = *Found; return *Cur; }
	FWRSkyIsleData& D = *ByFile.Add(File, new FWRSkyIsleData());
	Cur = &D;
	D.File = File;
	D.bMapFile = File != TEXT("sky.json");
	// A map file stands on the map's own land (its heights under the islands, the lifts, the camps); the Old Island's
	// ground is the cape's (Data/lands/sky.json), asked through WRLand as before.
	D.LandDef = D.bMapFile ? WRLand::MapLand() : nullptr;
	const TSharedPtr<FJsonObject> J = FWRTuning::LoadDataFile(File);
	if (!J.IsValid())
	{
		UE_LOG(LogWildreach, Error, TEXT("SKY: Data/%s is missing (node Tools/terrain/%s)"), *File, D.bMapFile ? TEXT("sky_content.mjs") : TEXT("sky.mjs"));
		return D;
	}
	D.Parse(J);
	D.bLoaded = D.Islands.Num() > 0;
	if (D.bMapFile)
	{
		UE_LOG(LogWildreach, Log, TEXT("SKY: %d islands, %d sites, %d kit, %d bridges, %d updrafts, %d lanes (Data/%s: %d discs, band %s, %.0f m over the ground; the Flue's hole %.0f m, rim %.0f m)"),
			D.Islands.Num(), D.Sites.Num(), D.Kit.Num(), D.Bridges.Num(), D.Updrafts.Num(), D.Lanes.Num(), *File, D.Area.Discs.Num(),
			D.Area.bBand ? *FString::Printf(TEXT("%.1f-%.1f deg %.0f-%.0f m"), D.Area.From, D.Area.To, D.Area.R1 / 100.f, D.Area.R2 / 100.f) : TEXT("none"),
			D.Area.Over / 100.f, D.FlueHole / 100.f, D.FlueRim / 100.f);
	}
	else
	{
		UE_LOG(LogWildreach, Log, TEXT("SKY: %d islands, %d sites, %d kit, %d bridges, %d updrafts, %d lanes"), D.Islands.Num(), D.Sites.Num(), D.Kit.Num(), D.Bridges.Num(), D.Updrafts.Num(), D.Lanes.Num());
	}
	return D;
}

float FWRSkyIsleData::LandZ(const FVector& P, float Fallback) const
{
	if (!LandDef) return Fallback;
	const FVector2D M = LandDef->ToMap(P);
	return float(LandDef->ToWorld(M, LandDef->Height(M)).Z);
}

void FWRSkyIsleData::Parse(const TSharedPtr<FJsonObject>& J)
{
	using namespace WRSkyIsleImpl;
	FWRSkyIsleData& D = *this;
	const TSharedPtr<FJsonObject>* O = nullptr;
	if (J->TryGetObjectField(TEXT("frame"), O))
	{
		D.FrameMin = FVector2D(SNum(*O, TEXT("x0")), SNum(*O, TEXT("y0"))) * 100.f;
		D.FrameMax = FVector2D(SNum(*O, TEXT("x1")), SNum(*O, TEXT("y1"))) * 100.f;
	}
	if (J->TryGetObjectField(TEXT("flue"), O))
	{
		D.FlueAt = FVector2D(SNum(*O, TEXT("x")), SNum(*O, TEXT("y"))) * 100.f;
		D.FlueThroat = float(SNum(*O, TEXT("throat"), 125.0)) * 100.f;
		D.FlueRim = float(SNum(*O, TEXT("rim"), 700.0)) * 100.f;
		D.FlueFloor = float(SNum(*O, TEXT("floor"), -40.0)) * 100.f;
	}
	if (D.bMapFile && J->TryGetObjectField(TEXT("area"), O))
	{
		const TSharedPtr<FJsonObject>* Band = nullptr;
		if ((*O)->TryGetObjectField(TEXT("band"), Band))
		{
			D.Area.bBand = true;
			D.Area.From = float(FMath::Fmod(SNum(*Band, TEXT("from")) + 360.0, 360.0));
			D.Area.To = float(FMath::Fmod(SNum(*Band, TEXT("to")) + 360.0, 360.0));
			D.Area.R1 = float(SNum(*Band, TEXT("r1"))) * 100.f;
			D.Area.R2 = float(SNum(*Band, TEXT("r2"))) * 100.f;
		}
		const TArray<TSharedPtr<FJsonValue>>* Discs = nullptr;
		if ((*O)->TryGetArrayField(TEXT("discs"), Discs))
		{
			for (const TSharedPtr<FJsonValue>& V : *Discs)
			{
				const TArray<TSharedPtr<FJsonValue>>* Q = nullptr;
				if (V->TryGetArray(Q) && Q->Num() >= 3) D.Area.Discs.Add(Cm((*Q)[0]->AsNumber(), (*Q)[1]->AsNumber(), (*Q)[2]->AsNumber()));
			}
		}
		D.Area.Over = float(SNum(*O, TEXT("over"), 250.0)) * 100.f;
	}
	// A map file: how far out its land hides the ground round the Flue (the shaft's wall lines that hole: WRSkyScenery2),
	// the widest of 16 bearings, stepped out a metre at a time from the throat.
	if (D.bMapFile && D.LandDef)
	{
		for (int32 a = 0; a < 16; ++a)
		{
			const FVector2D Dir(FMath::Cos(a * PI / 8.f), FMath::Sin(a * PI / 8.f));
			float R = D.FlueThroat;
			while (R < D.FlueThroat * 3.f && D.LandDef->HfHiddenAt(D.LandDef->ToMap(FVector(D.FlueAt + Dir * R, 0.f)))) R += 100.f;
			D.FlueHole = FMath::Max(D.FlueHole, R);
		}
	}
	const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
	if (J->TryGetArrayField(TEXT("islands"), A))
	{
		for (const auto& V : *A)
		{
			const TSharedPtr<FJsonObject> S = V->AsObject();
			FIsland& I = D.Islands.AddDefaulted_GetRef();
			I.Index = D.Islands.Num() - 1;
			I.Id = SName(S, TEXT("id"));
			I.Kind = SName(S, TEXT("kind"));
			S->TryGetStringField(TEXT("name"), I.Name);
			FString Z;
			S->TryGetStringField(TEXT("zone"), Z);
			I.Zone = ZoneLetter(Z);
			I.Centre = Cm(SNum(S, TEXT("x")), SNum(S, TEXT("y")), SNum(S, TEXT("z")));
			I.Size = float(SNum(S, TEXT("size"), 100.0)) * 100.f;
			I.Aspect = float(SNum(S, TEXT("aspect"), 1.2));
			I.Yaw = float(SNum(S, TEXT("yaw")));
			I.Seed = int32(SNum(S, TEXT("seed"), 1.0));
			I.bClaim = SBool(S, TEXT("claim"));
			I.Terraces = int32(SNum(S, TEXT("terraces")));
			I.Falls = int32(SNum(S, TEXT("falls")));
			I.Caves = int32(SNum(S, TEXT("caves")));
			I.Beard = float(SNum(S, TEXT("beard"))) * 100.f;
			I.Tilt = float(SNum(S, TEXT("tilt")));
			I.bPool = SBool(S, TEXT("pool"));
			I.bLagoon = SBool(S, TEXT("lagoon"));
			I.bHill = SBool(S, TEXT("hill"));
			I.bSpore = SBool(S, TEXT("spore"));
			I.bSpire = SBool(S, TEXT("spire"));
			I.bOverhang = SBool(S, TEXT("overhang"));
			I.bLedges = SBool(S, TEXT("ledges"));
		}
	}
	if (J->TryGetObjectField(TEXT("ring"), O))
	{
		D.RingAt = Cm(SNum(*O, TEXT("x")), SNum(*O, TEXT("y")), SNum(*O, TEXT("z")));
		D.RingRadius = float(SNum(*O, TEXT("radius"), 28.0)) * 100.f;
		const TArray<TSharedPtr<FJsonValue>>* P = nullptr;
		if ((*O)->TryGetArrayField(TEXT("platforms"), P))
		{
			for (const auto& V : *P)
			{
				FPlatform& Pl = D.Platforms.AddDefaulted_GetRef();
				Pl.Angle = float(SNum(V->AsObject(), TEXT("a")));
				Pl.Size = float(SNum(V->AsObject(), TEXT("size"), 16.0)) * 100.f;
			}
		}
	}
	if (J->TryGetObjectField(TEXT("undercloud"), O))
	{
		D.UnderAt = Cm(SNum(*O, TEXT("x")), SNum(*O, TEXT("y")), SNum(*O, TEXT("bottom")));
		D.UnderRadius = float(SNum(*O, TEXT("r"), 500.0)) * 100.f;
		D.UnderBottom = float(SNum(*O, TEXT("bottom"), 500.0)) * 100.f;
		D.UnderTop = float(SNum(*O, TEXT("top"), 600.0)) * 100.f;
		const FVector G = PointField(*O, TEXT("gap"));
		D.UnderGap = FVector2D(G.X, G.Y);
	}
	if (J->TryGetArrayField(TEXT("camps"), A)) for (const auto& V : *A) D.Camps.Add(PointOf(V));
	// (a map file's camps stand on its land's ground as it is now, not as the generator read it)
	if (D.bMapFile) for (FVector& C : D.Camps) C.Z = D.LandZ(C, C.Z);
	if (J->TryGetArrayField(TEXT("road"), A)) for (const auto& V : *A) D.Road.Add(PointOf(V));
	if (J->TryGetArrayField(TEXT("sites"), A)) for (const auto& V : *A) D.Sites.Add(Site(V->AsObject(), D));
	if (J->TryGetArrayField(TEXT("kit"), A)) for (const auto& V : *A) D.Kit.Add(Site(V->AsObject(), D));
	if (FSite* L1 = const_cast<FSite*>(D.FindSite(TEXT("L1")))) L1->At = D.RingAt;
	if (J->TryGetArrayField(TEXT("lifts"), A))
	{
		for (const auto& V : *A)
		{
			const TSharedPtr<FJsonObject> S = V->AsObject();
			FLift& L = D.Lifts.AddDefaulted_GetRef();
			L.Id = SName(S, TEXT("id"));
			L.Camp = SName(S, TEXT("camp"));
			L.Island = SName(S, TEXT("island"));
			L.Foot = PointField(S, TEXT("foot"));
			L.TopZ = float(SNum(S, TEXT("top"))) * 100.f;
			// (a map file's foot stage stands on its land's ground)
			if (D.bMapFile) L.Foot.Z = D.LandZ(L.Foot, L.Foot.Z);
			// Its gangway's landing on the island's top, where its shaft stands off the island.
			if (S->HasField(TEXT("lip")))
			{
				L.Lip = PointField(S, TEXT("lip"));
				L.bLip = true;
				if (const FIsland* I = D.FindIsland(L.Island)) L.Lip.Z = I->TopZ(L.Lip);
			}
		}
	}
	if (J->TryGetArrayField(TEXT("bridges"), A))
	{
		for (const auto& V : *A)
		{
			const TSharedPtr<FJsonObject> S = V->AsObject();
			FBridge& B = D.Bridges.AddDefaulted_GetRef();
			B.Id = SName(S, TEXT("id"));
			B.Kind = SName(S, TEXT("kind"));
			B.From = SName(S, TEXT("from"));
			B.To = SName(S, TEXT("to"));
			B.A = PointField(S, TEXT("a"));
			B.B = PointField(S, TEXT("b"));
			B.Width = float(SNum(S, TEXT("width"), 4.0)) * 100.f;
			B.Reach = float(SNum(S, TEXT("reach"), 1.0));
			B.Hang = float(SNum(S, TEXT("hang"))) * 100.f;
			const TArray<TSharedPtr<FJsonValue>>* W = nullptr;
			if (S->TryGetArrayField(TEXT("weak"), W)) for (const auto& X : *W) B.Weak.Add(float(X->AsNumber()));
			// The deck's ends stand on their islands' tops (the generator wrote the rim altitude). (A map file's line from an
			// island's lip plumb down to the land under it, the waking isle's: that end, far under the island, stays on the
			// land's ground.)
			bool bFootA = false, bFootB = false;
			if (D.bMapFile && B.Kind == TEXT("line"))
			{
				if (const FIsland* I = D.FindIsland(B.From); I && B.A.Z < I->Centre.Z - 5000.f) { bFootA = true; B.A.Z = D.LandZ(B.A, B.A.Z); }
				if (const FIsland* I = D.FindIsland(B.To); I && B.B.Z < I->Centre.Z - 5000.f) { bFootB = true; B.B.Z = D.LandZ(B.B, B.B.Z); }
			}
			if (const FIsland* I = D.FindIsland(B.From); I && !bFootA) B.A.Z = FMath::Max(B.A.Z, I->TopZ(B.A));
			if (const FIsland* I = D.FindIsland(B.To); I && !bFootB && B.Kind != TEXT("ladder")) B.B.Z = FMath::Max(B.B.Z, I->TopZ(B.B));
		}
	}
	if (J->TryGetArrayField(TEXT("poles"), A))
	{
		for (const auto& V : *A)
		{
			const TArray<TSharedPtr<FJsonValue>>& P = V->AsArray();
			if (P.Num() < 4) continue;
			FPole& Pl = D.Poles.AddDefaulted_GetRef();
			Pl.At = Cm(P[0]->AsNumber(), P[1]->AsNumber(), P[2]->AsNumber());
			Pl.Yaw = float(P[3]->AsNumber());
			// A lane's pole at a bridge's end stands beside its head, outside the rail (12-05: the Needle's stood in the
			// middle of the 2.5 m plank bridge's mouth, and a walker stepping round it went out past the rail's end).
			for (const FBridge& B : D.Bridges)
			{
				for (int32 e = 0; e < 2; ++e)
				{
					const FVector End = e ? B.B : B.A, Other = e ? B.A : B.B;
					if (FVector::Dist2D(Pl.At, End) > B.Width * 0.5f + 100.f) continue;
					const FVector Along = (Other - End).GetSafeNormal2D();
					const FVector Side(-Along.Y, Along.X, 0.f);
					Pl.At = FVector(End.X, End.Y, Pl.At.Z) + Side * (B.Width * 0.5f + 160.f) - Along * 120.f;
				}
			}
		}
	}
	if (J->TryGetArrayField(TEXT("updrafts"), A))
	{
		for (const auto& V : *A)
		{
			const TSharedPtr<FJsonObject> S = V->AsObject();
			FUpdraft& U = D.Updrafts.AddDefaulted_GetRef();
			U.Kind = SName(S, TEXT("kind"));
			U.Island = SName(S, TEXT("island"));
			U.At = FVector2D(SNum(S, TEXT("x")), SNum(S, TEXT("y"))) * 100.f;
			U.Radius = float(SNum(S, TEXT("r"), 22.0)) * 100.f;
			U.Lift = float(SNum(S, TEXT("lift"), 10.0)) * 100.f;
			U.Base = float(SNum(S, TEXT("base"))) * 100.f;
			U.Top = float(SNum(S, TEXT("top"))) * 100.f;
			const FVector N = PointField(S, TEXT("normal"));
			U.Normal = FVector2D(N.X, N.Y) / 100.f;
		}
	}
	if (J->TryGetArrayField(TEXT("gustLanes"), A))
	{
		for (const auto& V : *A)
		{
			const TSharedPtr<FJsonObject> S = V->AsObject();
			FLane& L = D.Lanes.AddDefaulted_GetRef();
			L.Id = SName(S, TEXT("id"));
			L.Island = SName(S, TEXT("island"));
			const TArray<TSharedPtr<FJsonValue>>* P = nullptr;
			if (S->TryGetArrayField(TEXT("points"), P)) for (const auto& X : *P) L.Points.Add(PointOf(X));
			const FVector Dr = PointField(S, TEXT("drop"));
			L.Drop = FVector2D(Dr.X, Dr.Y).GetSafeNormal();
			L.Width = float(SNum(S, TEXT("width"), 8.0)) * 100.f;
			L.bTeacher = SBool(S, TEXT("teacher"));
			// Lanes along an island's lip ride its top. (A map file's teacher lane is on the land's own ground.)
			if (const FIsland* I = D.FindIsland(L.Island)) for (FVector& X : L.Points) X.Z = I->TopZ(X);
			else if (D.bMapFile && L.bTeacher) for (FVector& X : L.Points) X.Z = D.LandZ(X, X.Z);
		}
	}
	if (J->TryGetArrayField(TEXT("rotors"), A))
	{
		for (const auto& V : *A)
		{
			const TSharedPtr<FJsonObject> S = V->AsObject();
			FRotor& R = D.Rotors.AddDefaulted_GetRef();
			R.Island = SName(S, TEXT("island"));
			R.At = Cm(SNum(S, TEXT("x")), SNum(S, TEXT("y")), SNum(S, TEXT("z")));
			R.Radius = float(SNum(S, TEXT("r"), 40.0)) * 100.f;
			R.Height = float(SNum(S, TEXT("h"), 70.0)) * 100.f;
		}
	}
	if (J->TryGetArrayField(TEXT("stones"), A))
	{
		int32 Line = 0;
		for (const auto& V : *A)
		{
			const TArray<TSharedPtr<FJsonValue>>* P = nullptr;
			if (V->AsObject()->TryGetArrayField(TEXT("stones"), P))
			{
				for (const auto& X : *P)
				{
					const TArray<TSharedPtr<FJsonValue>>& Q = X->AsArray();
					if (Q.Num() < 4) continue;
					FStone& St = D.Stones.AddDefaulted_GetRef();
					St.At = Cm(Q[0]->AsNumber(), Q[1]->AsNumber(), Q[2]->AsNumber());
					St.Size = float(Q[3]->AsNumber()) * 100.f;
					St.Line = Line;
				}
			}
			++Line;
		}
	}
	if (J->TryGetArrayField(TEXT("downbursts"), A))
	{
		for (const auto& V : *A)
		{
			const TSharedPtr<FJsonObject> S = V->AsObject();
			FDownburst& B = D.Downbursts.AddDefaulted_GetRef();
			B.At = PointField(S, TEXT("at"));
			B.Radius = float(SNum(S, TEXT("r"), 15.0)) * 100.f;
			B.From = SName(S, TEXT("from"));
			B.To = SName(S, TEXT("to"));
		}
	}
	if (J->TryGetArrayField(TEXT("falls"), A))
	{
		for (const auto& V : *A)
		{
			const TSharedPtr<FJsonObject> S = V->AsObject();
			FFall& F = D.Falls.AddDefaulted_GetRef();
			F.Island = SName(S, TEXT("island"));
			F.At = Cm(SNum(S, TEXT("x")), SNum(S, TEXT("y")), SNum(S, TEXT("z")));
			F.Width = float(SNum(S, TEXT("width"), 6.0)) * 100.f;
			F.Drop = float(SNum(S, TEXT("drop"), 150.0)) * 100.f;
			F.Yaw = float(SNum(S, TEXT("yaw")));
		}
	}
	if (J->TryGetObjectField(TEXT("resources"), O))
	{
		for (const auto& Pair : (*O)->Values)
		{
			TArray<FNode>& Out = D.Resources.FindOrAdd(FName(*Pair.Key));
			const TArray<TSharedPtr<FJsonValue>>* P = nullptr;
			if (!Pair.Value->TryGetArray(P)) continue;
			for (const auto& X : *P)
			{
				const TArray<TSharedPtr<FJsonValue>>& Q = X->AsArray();
				if (Q.Num() < 2) continue;
				FNode& N = Out.AddDefaulted_GetRef();
				N.At = Cm(Q[0]->AsNumber(), Q[1]->AsNumber(), 0.0);
				if (Q.Num() > 2)
				{
					if (Q[2]->Type == EJson::String) N.Island = FName(*Q[2]->AsString());
					else N.At.Z = Q[2]->AsNumber() * 100.0;
				}
				if (Q.Num() > 3) N.Cave = int32(Q[3]->AsNumber());
				if (Q.Num() > 4) N.Slot = int32(Q[4]->AsNumber());
				if (const FIsland* I = D.FindIsland(N.Island)) N.At.Z = I->TopZ(N.At);
				// (a map file's ground nodes, the shards and the copper under the Lift Steps: on its land's ground)
				else if (D.bMapFile) N.At.Z = D.LandZ(N.At, N.At.Z);
			}
		}
	}
	if (J->TryGetObjectField(TEXT("graph"), O))
	{
		const TArray<TSharedPtr<FJsonValue>>* P = nullptr;
		if ((*O)->TryGetArrayField(TEXT("nodes"), P))
		{
			for (const auto& X : *P)
			{
				const TArray<TSharedPtr<FJsonValue>>& Q = X->AsArray();
				if (Q.Num() < 5) continue;
				FGraphNode& N = D.Graph.AddDefaulted_GetRef();
				N.At = Cm(Q[0]->AsNumber(), Q[1]->AsNumber(), Q[2]->AsNumber());
				N.Island = FName(*Q[3]->AsString());
				N.Kind = FName(*Q[4]->AsString());
			}
		}
		D.GraphLinks.SetNum(D.Graph.Num());
		if ((*O)->TryGetArrayField(TEXT("edges"), P))
		{
			for (const auto& X : *P)
			{
				const TArray<TSharedPtr<FJsonValue>>& Q = X->AsArray();
				if (Q.Num() < 2) continue;
				const int32 Ia = int32(Q[0]->AsNumber()), Ib = int32(Q[1]->AsNumber());
				if (!D.GraphLinks.IsValidIndex(Ia) || !D.GraphLinks.IsValidIndex(Ib)) continue;
				D.GraphLinks[Ia].Add(Ib);
				D.GraphLinks[Ib].Add(Ia);
			}
		}
	}
	if (J->TryGetObjectField(TEXT("arenas"), O))
	{
		for (const auto& Pair : (*O)->Values)
		{
			const TSharedPtr<FJsonObject> S = Pair.Value->AsObject();
			FArena& Ar = D.Arenas.Add(FName(*Pair.Key));
			Ar.Id = FName(*Pair.Key);
			Ar.At = Cm(SNum(S, TEXT("x")), SNum(S, TEXT("y")), SNum(S, TEXT("z")));
			Ar.Radius = float(SNum(S, TEXT("radius"), 65.0)) * 100.f;
			Ar.Runback = PointField(S, TEXT("runback"));
			Ar.Altar = PointField(S, TEXT("altar"));
			Ar.Door = PointField(S, TEXT("door"));
			Ar.FallTo = PointField(S, TEXT("fallTo"));
			for (FVector* P : { &Ar.Runback, &Ar.Altar, &Ar.Door, &Ar.FallTo })
			{
				if (P->IsZero()) continue;
				if (const FIsland* I = D.IslandAt(*P, 500.f, 20000.f, 20000.f)) P->Z = I->TopZ(*P);
			}
		}
	}
	if (J->TryGetObjectField(TEXT("kyrra"), O))
	{
		const TArray<TSharedPtr<FJsonValue>>* P = nullptr;
		if ((*O)->TryGetArrayField(TEXT("route"), P)) for (const auto& X : *P) D.KyrraRoute.Add(PointOf(X));
		if ((*O)->TryGetArrayField(TEXT("lands"), P)) for (const auto& X : *P) D.KyrraLands.Add(FName(*X->AsString()));
	}
	if (J->TryGetObjectField(TEXT("event"), O))
	{
		const TArray<TSharedPtr<FJsonValue>>* P = nullptr;
		if ((*O)->TryGetArrayField(TEXT("drift"), P))
		{
			for (const auto& X : *P)
			{
				FDrift& Dr = D.Drift.AddDefaulted_GetRef();
				Dr.Island = SName(X->AsObject(), TEXT("island"));
				Dr.To = PointField(X->AsObject(), TEXT("to"));
			}
		}
		if ((*O)->TryGetArrayField(TEXT("cloudBridges"), P))
		{
			for (const auto& X : *P)
			{
				const TSharedPtr<FJsonObject> S = X->AsObject();
				FCloudBridge& B = D.CloudBridges.AddDefaulted_GetRef();
				B.From = SName(S, TEXT("from"));
				B.To = SName(S, TEXT("to"));
				B.A = PointField(S, TEXT("a"));
				B.B = PointField(S, TEXT("b"));
				B.Width = float(SNum(S, TEXT("width"), 4.0)) * 100.f;
				if (const FIsland* I = D.FindIsland(B.From)) B.A.Z = I->TopZ(B.A);
				if (const FIsland* I = D.FindIsland(B.To)) B.B.Z = I->TopZ(B.B);
			}
		}
		if ((*O)->TryGetArrayField(TEXT("shardFalls"), P))
		{
			for (const auto& X : *P)
			{
				const TArray<TSharedPtr<FJsonValue>>& Q = X->AsArray();
				if (Q.Num() < 3) continue;
				FNode& N = D.ShardFalls.AddDefaulted_GetRef();
				N.At = Cm(Q[0]->AsNumber(), Q[1]->AsNumber(), 0.0);
				N.Island = FName(*Q[2]->AsString());
				if (const FIsland* I = D.FindIsland(N.Island)) N.At.Z = I->TopZ(N.At);
			}
		}
	}
	if (J->TryGetArrayField(TEXT("secrets"), A))
	{
		for (const auto& V : *A)
		{
			const TSharedPtr<FJsonObject> S = V->AsObject();
			FSecret& Se = D.Secrets.AddDefaulted_GetRef();
			Se.Id = SName(S, TEXT("id"));
			Se.Kind = SName(S, TEXT("kind"));
			Se.Island = SName(S, TEXT("island"));
			Se.Bridge = SName(S, TEXT("bridge"));
			Se.At = PointField(S, TEXT("at"));
			Se.Under = float(SNum(S, TEXT("under"))) * 100.f;
			Se.Depth = float(SNum(S, TEXT("depth"))) * 100.f;
			Se.Gives = Gives(S);
		}
	}
	if (J->TryGetArrayField(TEXT("lore"), A))
	{
		for (const auto& V : *A)
		{
			const TArray<TSharedPtr<FJsonValue>>& Q = V->AsArray();
			if (Q.Num() < 2) continue;
			D.Lore.Add({ FName(*Q[0]->AsString()), FName(*Q[1]->AsString()) });
		}
	}
	if (!D.bMapFile) return;
	// A map file: each island's root's tip (BuildIsland's depth, clear of the ground under it) and the cells it touches,
	// so InArea can ask "on or near an island" in a few compares.
	TMap<FName, float> DriftLen;
	for (const FDrift& Dr : D.Drift) if (const FIsland* I = D.FindIsland(Dr.Island)) DriftLen.Add(Dr.Island, float(FVector::Dist(Dr.To, I->Centre)));
	constexpr float Cell = 25000.f;
	for (FIsland& I : D.Islands)
	{
		const float RimH = FMath::Clamp(I.R() * 0.12f, 800.f, 2500.f);
		float Depth = I.RootDepth();
		const float GroundZ = D.LandZ(FVector(I.Centre.X, I.Centre.Y, 0.f), -1.0e9f);
		if (GroundZ > -1.0e8f) Depth = FMath::Min(Depth, I.Centre.Z - RimH - GroundZ - 4000.f);
		I.Bottom = I.Centre.Z - RimH - FMath::Max(Depth, 1500.f);
		const float Reach = I.R() * 1.1f + 3000.f + DriftLen.FindRef(I.Id);
		const int32 X0 = FMath::FloorToInt((I.Centre.X - Reach) / Cell), X1 = FMath::FloorToInt((I.Centre.X + Reach) / Cell);
		const int32 Y0 = FMath::FloorToInt((I.Centre.Y - Reach) / Cell), Y1 = FMath::FloorToInt((I.Centre.Y + Reach) / Cell);
		for (int32 y = Y0; y <= Y1; ++y) for (int32 x = X0; x <= X1; ++x) D.IslandCells.FindOrAdd(FIntPoint(x, y)).Add(I.Index);
	}
}

float FWRSkyIsleData::AreaGround(const FVector& P) const
{
	// Over the Flue's hole the land has no ground: its rim (the highest ground round it) stands in.
	if (FlueHole > 0.f && FVector2D::DistSquared(FVector2D(P), FlueAt) < FMath::Square(FlueHole)) return FlueRim;
	return LandZ(P, 0.f);
}

bool FWRSkyIsleData::NearIsland(const FVector& P) const
{
	const TArray<int32>* In = IslandCells.Find(FIntPoint(FMath::FloorToInt(P.X / 25000.f), FMath::FloorToInt(P.Y / 25000.f)));
	if (!In) return false;
	for (const int32 Ix : *In)
	{
		const FIsland& I = Islands[Ix];
		const FVector C = I.Now();
		const float Up = float(C.Z - I.Centre.Z);
		if (P.Z < I.Bottom + Up - 3000.f || P.Z > C.Z + I.Dome() + 6000.f) continue;
		if (FMath::Abs(P.X - C.X) > I.R() * 1.1f + 3000.f || FMath::Abs(P.Y - C.Y) > I.R() * 1.1f + 3000.f) continue;
		const FVector2D L = I.Local(P);
		if (L.Size() <= I.EdgeRadius(FMath::Atan2(L.Y, L.X)) + 3000.f) return true;
	}
	return false;
}

bool FWRSkyIsleData::InArea(const FVector& P) const
{
	// In plan: the band (a ring sector round the map's middle; bearings clockwise from north, north = -y) or a disc.
	bool bIn = false;
	if (Area.bBand)
	{
		const double R2 = P.X * P.X + P.Y * P.Y;
		if (R2 >= double(Area.R1) * Area.R1 && R2 <= double(Area.R2) * Area.R2)
		{
			float B = FMath::RadiansToDegrees(FMath::Atan2(float(P.X), float(-P.Y)));
			if (B < 0.f) B += 360.f;
			bIn = Area.From <= Area.To ? (B >= Area.From && B <= Area.To) : (B >= Area.From || B <= Area.To);
		}
	}
	for (int32 i = 0; !bIn && i < Area.Discs.Num(); ++i)
	{
		const FVector& Dc = Area.Discs[i];
		bIn = FMath::Square(P.X - Dc.X) + FMath::Square(P.Y - Dc.Y) <= FMath::Square(Dc.Z);
	}
	if (!bIn) return false;
	// In height: Over over the ground and up, or round an island (its root may hang lower than that); under it the land's.
	return P.Z >= AreaGround(P) + Area.Over || NearIsland(P);
}

const FWRSkyIsleData::FIsland* FWRSkyIsleData::FindIsland(FName Id) const
{
	if (Id.IsNone()) return nullptr;
	return Islands.FindByPredicate([Id](const FIsland& I) { return I.Id == Id; });
}

const FWRSkyIsleData::FSite* FWRSkyIsleData::FindSite(FName Id) const
{
	if (const FSite* S = Sites.FindByPredicate([Id](const FSite& X) { return X.Id == Id; })) return S;
	return Kit.FindByPredicate([Id](const FSite& X) { return X.Id == Id; });
}

const FWRSkyIsleData::FBridge* FWRSkyIsleData::FindBridge(FName Id) const
{
	return Bridges.FindByPredicate([Id](const FBridge& B) { return B.Id == Id; });
}

const FWRSkyIsleData::FArena* FWRSkyIsleData::FindArena(FName Id) const
{
	return Arenas.Find(Id);
}

const FWRSkyIsleData::FIsland* FWRSkyIsleData::IslandAt(const FVector& P, float Grow, float Above, float Below) const
{
	for (const FIsland& I : Islands)
	{
		const FVector C = I.Now();
		if (FMath::Abs(P.X - C.X) > I.R() * 1.1f + Grow || FMath::Abs(P.Y - C.Y) > I.R() * 1.1f + Grow) continue;
		const FVector2D L = I.Local(P);
		const float Edge = I.EdgeRadius(FMath::Atan2(L.Y, L.X)) + Grow;
		if (L.Size() > Edge) continue;
		const float Top = I.TopZ(P);
		if (P.Z < Top - Below || P.Z > Top + Above) continue;
		return &I;
	}
	return nullptr;
}

const FWRSkyIsleData::FIsland* FWRSkyIsleData::NearestIsland(const FVector& P, float* OutGap) const
{
	const FIsland* Best = nullptr;
	float BestGap = TNumericLimits<float>::Max();
	for (const FIsland& I : Islands)
	{
		// (its gap is at least its centre's distance less its widest outline, 1.04 R: one that can't beat the best is skipped
		// before the trigonometry, with the same answer; a map file has ~120 islands)
		const FVector C = I.Now();
		if (FMath::Sqrt(FMath::Square(P.X - C.X) + FMath::Square(P.Y - C.Y)) - I.R() * 1.05f >= BestGap) continue;
		const FVector2D L = I.Local(P);
		const float Edge = I.EdgeRadius(FMath::Atan2(L.Y, L.X));
		const float Gap2D = FMath::Max(0.f, L.Size() - Edge);
		const float Gz = FMath::Max(0.f, FMath::Abs(P.Z - I.Now().Z) - I.Dome());
		const float Gap = FMath::Sqrt(Gap2D * Gap2D + Gz * Gz);
		if (Gap < BestGap) { BestGap = Gap; Best = &I; }
	}
	if (OutGap) *OutGap = BestGap;
	return Best;
}

FVector FWRSkyIsleData::OnIsland(const FIsland& I, float U, float V) const
{
	const FVector2D W = I.World2D(FVector2D(U * I.R(), V * I.RMin()));
	const FVector P(W.X, W.Y, 0.f);
	return FVector(W.X, W.Y, I.TopZ(P));
}

// ================================================================================================ where

FName WRSkyIsles::Biome() { return WRSkyIsleImpl::SBiome; }

bool WRSkyIsles::Live()
{
	// Per map: the round island's map has none of the Old Island's lands (WRLand::OwnLandMap).
	static int32 Cached = -1;
	static FString CachedMap;
	if (Cached < 0 || CachedMap != WRLand::CurrentMap()) { CachedMap = WRLand::CurrentMap(); Cached = WRBiome::IsLive(WRSkyIsleImpl::SBiome) && FWRSkyIsleData::Get().bLoaded ? 1 : 0; }
	return Cached == 1;
}

bool WRSkyIsles::Contains(const FVector& Pos)
{
	if (!Live()) return false;
	const FWRSkyIsleData& D = FWRSkyIsleData::Get();
	// A map file: its band and discs, over the ground (its frame is only the islands' bounding box, over other lands).
	if (D.bMapFile) return D.InArea(Pos);
	return Pos.X >= D.FrameMin.X && Pos.X <= D.FrameMax.X && Pos.Y >= D.FrameMin.Y && Pos.Y <= D.FrameMax.Y;
}

bool WRSkyIsles::InUndercloud(const FVector& Pos)
{
	if (!Live()) return false;
	const FWRSkyIsleData& D = FWRSkyIsleData::Get();
	if (Pos.Z < D.UnderBottom - 4000.f || Pos.Z > D.UnderTop) return false;
	return FVector2D::Distance(FVector2D(Pos), FVector2D(D.UnderAt)) < D.UnderRadius;
}

bool WRSkyIsles::InFlue(const FVector& Pos)
{
	if (!Live()) return false;
	const FWRSkyIsleData& D = FWRSkyIsleData::Get();
	// (A map file: up to where the Sky's air starts over its hole, so the Flue's updraft has no gap between the two.)
	const float Top = D.bMapFile ? D.FlueRim + D.Area.Over : D.FlueRim;
	return Pos.Z < Top && Pos.Z > D.FlueFloor - 500.f && FVector2D::Distance(FVector2D(Pos), D.FlueAt) < D.FlueThroat;
}

TCHAR WRSkyIsles::ZoneAt(const FVector& Pos)
{
	// A map file has no cape: wherever the Sky's air is, the nearest island's zone (the Undercloud's bank its own).
	if (Live() && FWRSkyIsleData::Get().bMapFile)
	{
		if (!Contains(Pos)) return 0;
		if (InUndercloud(Pos)) return '5';
		const FWRSkyIsleData::FIsland* I = FWRSkyIsleData::Get().NearestIsland(Pos);
		return I ? I->Zone : '1';
	}
	if (!Contains(Pos) && WRLand::BiomeAt(Pos) != WRSkyIsleImpl::SBiome) return 0;
	if (InUndercloud(Pos)) return '5';
	const FWRSkyIsleData& D = FWRSkyIsleData::Get();
	// Near an island (300 m): its zone. The air between islands is the nearest island's.
	float Gap = 0.f;
	const FWRSkyIsleData::FIsland* I = D.NearestIsland(Pos, &Gap);
	float GroundZ = 0.f;
	const bool bGround = WRLand::GroundUnder(Pos, GroundZ) && Pos.Z < GroundZ + 25000.f;
	if (I && (Gap < 30000.f || !bGround)) return I->Zone;
	const FName Z = WRLand::ZoneAt(Pos);
	if (Z == TEXT("W1")) return '1';
	if (!Z.IsNone()) return 'f';
	return I ? I->Zone : '1';
}

bool WRSkyIsles::GroundUnder(const FVector& Pos, float& OutZ)
{
	if (const FWRSkyIsleData::FIsland* I = FWRSkyIsleData::Get().IslandAt(Pos, 0.f, 1.0e6f, 50.f))
	{
		OutZ = I->TopZ(Pos);
		return true;
	}
	return WRLand::GroundUnder(Pos, OutZ);
}

// ================================================================================================ the air

double WRSkyIsles::ServerTime(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World) return 0.0;
	if (const AGameStateBase* GS = World->GetGameState()) return GS->GetServerWorldTimeSeconds();
	return World->GetTimeSeconds();
}

namespace WRSkyIsleImpl
{
	/** The Turning Wind's swing (0..180 degrees), set by WRSkyEvents on every machine. */
	float GTurn = 0.f;
}

void WRSkyIsles::SetTurn(float Degrees) { WRSkyIsleImpl::GTurn = Degrees; }
float WRSkyIsles::Turn() { return WRSkyIsleImpl::GTurn; }

float WRSkyIsles::WindYaw(const UObject* WorldContext)
{
	const double T = ServerTime(WorldContext);
	const float Wander = WRTune(TEXT("skyWorld.wind.wander"), 15.f) * FMath::Sin(float(FMath::Fmod(T, 86400.0)) * 2.f * PI / WRTune(TEXT("skyWorld.wind.wanderSeconds"), 600.f));
	return FRotator::NormalizeAxis(WRTune(TEXT("skyWorld.wind.yaw"), 180.f) + Wander + WRSkyIsleImpl::GTurn);
}

FVector2D WRSkyIsles::WindDir(const UObject* WorldContext)
{
	const float Y = FMath::DegreesToRadians(WindYaw(WorldContext));
	return FVector2D(FMath::Cos(Y), FMath::Sin(Y));
}

float WRSkyIsles::WindStrength(const UObject* WorldContext)
{
	if (const FWRWeatherKind* K = UWRWeatherSubsystem::ActiveKind(WorldContext, WRSkyIsleImpl::SBiome))
	{
		if (K->Id == TEXT("gale")) return WRTune(TEXT("skyWorld.wind.gale"), 2.f);
		if (K->Id == TEXT("overcast") || K->Id == TEXT("rain")) return WRTune(TEXT("skyWorld.wind.rain"), 1.2f);
	}
	return 1.f;
}

float WRSkyIsles::LiftAt(const UObject* WorldContext, const FVector& Pos)
{
	if (!Contains(Pos) && !InFlue(Pos)) return 0.f;
	using WRSkyIsleImpl::Smooth;
	const FWRSkyIsleData& D = FWRSkyIsleData::Get();
	const float FadeTop = WRTune(TEXT("skyWorld.updraft.fadeTop"), 3000.f);
	float Best = 0.f;
	FVector2D Wind = FVector2D::ZeroVector;
	bool bWind = false;
	for (const FWRSkyIsleData::FUpdraft& U : D.Updrafts)
	{
		if (Pos.Z < U.Base || Pos.Z > U.Top) continue;
		// (out of reach even if its island drifted 150 m: skipped before the island is looked up; a map file has ~280)
		if (FVector2D::DistSquared(FVector2D(Pos), U.At) > FMath::Square(U.Radius + 15000.f)) continue;
		FVector2D C = U.At;
		if (const FWRSkyIsleData::FIsland* I = D.FindIsland(U.Island)) C += FVector2D(WRSkyIsles::DriftOf(I->Index));
		const float Dist = FVector2D::Distance(FVector2D(Pos), C);
		if (Dist > U.Radius) continue;
		float Lift = U.Lift;
		if (U.Kind == TEXT("ridge"))
		{
			// Ridge lift only while the wind blows onto the cliff (from the sea: its angle to the cliff's seaward normal).
			if (!bWind) { Wind = WindDir(WorldContext); bWind = true; }
			const FVector2D N = U.Normal.IsNearlyZero() ? FVector2D(1.f, 0.f) : U.Normal;
			const float Onto = FVector2D::DotProduct(-Wind, N);
			if (Onto < FMath::Cos(FMath::DegreesToRadians(WRTune(TEXT("skyWorld.updraft.ridgeAngle"), 60.f)))) continue;
			Lift *= WindStrength(WorldContext);
		}
		// Fades over the top and the outer fifth of the radius.
		Lift *= Smooth(U.Top, U.Top - FadeTop, Pos.Z) * Smooth(U.Radius, U.Radius * 0.8f, Dist);
		Best = FMath::Max(Best, Lift);
	}
	return Best;
}

float WRSkyIsles::SinkAt(const UObject* WorldContext, const FVector& Pos, FVector& OutShove)
{
	OutShove = FVector::ZeroVector;
	if (!Contains(Pos)) return 0.f;
	const FWRSkyIsleData& D = FWRSkyIsleData::Get();
	const double T = ServerTime(WorldContext);
	float Sink = 0.f;
	// Lee rotors (W1): live while the wind puts them in the lee (blowing west, toward them, from their island). Each
	// pulses on its own clock: tell (1.0 s), the shove (0.6 s) and +3 m/s sink for 2 s from the shove.
	const FVector2D Wind = WindDir(WorldContext);
	const float Period = WRTune(TEXT("hazards.sky.rotor.period"), 4.f);
	const float Tell = WRTune(TEXT("hazards.sky.rotor.tell"), 1.f);
	for (int32 i = 0; i < D.Rotors.Num(); ++i)
	{
		const FWRSkyIsleData::FRotor& R = D.Rotors[i];
		if (Pos.Z < R.At.Z - R.Height * 0.5f || Pos.Z > R.At.Z + R.Height * 0.5f) continue;
		if (FVector2D::Distance(FVector2D(Pos), FVector2D(R.At)) > R.Radius) continue;
		const FWRSkyIsleData::FIsland* I = D.FindIsland(R.Island);
		if (I && FVector2D::DotProduct(Wind, (FVector2D(R.At) - FVector2D(I->Now())).GetSafeNormal()) < 0.3f) continue;
		const float Ph = float(FMath::Fmod(T + i * 1.37, double(Period)));
		if (Ph >= Tell && Ph < Tell + WRTune(TEXT("hazards.sky.rotor.shoveSeconds"), 0.6f))
		{
			const FVector2D Side(-Wind.Y, Wind.X);
			OutShove = FVector(Side * WRTune(TEXT("hazards.sky.rotor.shove"), 600.f) * ((i % 2) ? 1.f : -1.f), 0.f);
		}
		if (Ph >= Tell && Ph < Tell + WRTune(TEXT("hazards.sky.rotor.sinkSeconds"), 2.f)) Sink = FMath::Max(Sink, WRTune(TEXT("hazards.sky.rotor.sink"), 300.f));
	}
	// Downbursts (W3): each cycles 28-44 s; live the last 8 s (the virga hangs, a 30 m column sinks gliders +6 m/s).
	for (int32 i = 0; i < D.Downbursts.Num(); ++i)
	{
		const FWRSkyIsleData::FDownburst& B = D.Downbursts[i];
		if (FVector2D::Distance(FVector2D(Pos), FVector2D(B.At)) > B.Radius) continue;
		if (Pos.Z > B.At.Z + 4000.f || Pos.Z < B.At.Z - 40000.f) continue;
		const float Cycle = WRTune(TEXT("hazards.sky.downburst.cycleMin"), 28.f) + float((i * 7) % 17);
		const float Live = WRTune(TEXT("hazards.sky.downburst.live"), 8.f);
		const float Ph = float(FMath::Fmod(T + i * 11.3, double(Cycle)));
		if (Ph >= Cycle - Live) Sink = FMath::Max(Sink, WRTune(TEXT("hazards.sky.downburst.sink"), 600.f));
	}
	return Sink;
}
