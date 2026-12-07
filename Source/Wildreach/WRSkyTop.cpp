// An island's top as it is dressed (look round 12-03): its plan (the places on it, the worn paths between them, a terraced
// top's risers) and what any point of it is (see WRSkyTop.h). Real reference: Faroese and Hebridean island tops (sheep-
// cropped turf, thrift on the cliff edges, tracks worn to bare earth and stone), alpine granite with map lichen, Kitewright
// farm terraces gone back to grass, the paved courts of the Delphi sanctuary with grass in every joint.

#include "WRSkyTop.h"
#include "WRSkyLook.h"

namespace WRSkyTopImpl
{
	using WRSkyLook::SkSRGB;

	float Smooth(float A, float B, float X)
	{
		const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}
	float Hash01(int32 A, int32 B, int32 C)
	{
		uint32 H = uint32(A) * 73856093u ^ uint32(B) * 19349663u ^ uint32(C) * 83492791u;
		H ^= H >> 13;
		H *= 0x5bd1e995u;
		H ^= H >> 15;
		return float(H & 0xffffffu) / float(0xffffff);
	}

	/** A ground: its colour and its six layers (litter, moss, soil, grass, stones, sand). */
	struct FG
	{
		FLinearColor C = FLinearColor::White;
		float L[6] = { 0.f, 0.f, 0.f, 1.f, 0.f, 0.f };
	};
	FG G(const FLinearColor& C, float Litter, float Moss, float Soil, float Grass, float Stones, float Sand)
	{
		FG Out;
		Out.C = C;
		const float V[6] = { Litter, Moss, Soil, Grass, Stones, Sand };
		for (int32 k = 0; k < 6; ++k) Out.L[k] = V[k];
		return Out;
	}
	void Mix(FG& A, const FG& B, float T)
	{
		T = FMath::Clamp(T, 0.f, 1.f);
		if (T <= 0.f) return;
		A.C = FMath::Lerp(A.C, B.C, T);
		for (int32 k = 0; k < 6; ++k) A.L[k] = FMath::Lerp(A.L[k], B.L[k], T);
	}
	void Tint(FG& A, const FLinearColor& C, float T) { A.C = FMath::Lerp(A.C, C, FMath::Clamp(T, 0.f, 1.f)); }

	/** A zone's turf: its lush and wind-combed silver greens, its patches (moss, or the Cloud Gardens' gold), the straw of
	 *  its windward edge, the deeper green of its lee (cooks/biome-sky.md 2.2 palettes, a little darker: the island ground
	 *  takes nearly all its colour from these). */
	struct FTurf { FLinearColor Lush, Silver, Patch, Straw, Deep; };
	FTurf TurfOf(TCHAR Zone)
	{
		switch (Zone)
		{
		case '2': return { SkSRGB(104, 138, 72), SkSRGB(134, 156, 100), SkSRGB(150, 146, 84), SkSRGB(160, 152, 102), SkSRGB(80, 108, 58) };
		case '3': return { SkSRGB(122, 132, 96), SkSRGB(146, 152, 122), SkSRGB(136, 130, 98), SkSRGB(168, 162, 128), SkSRGB(102, 114, 82) };
		case '4': return { SkSRGB(132, 146, 114), SkSRGB(172, 176, 156), SkSRGB(148, 154, 132), SkSRGB(186, 184, 164), SkSRGB(110, 124, 96) };
		case '5': return { SkSRGB(90, 102, 80), SkSRGB(108, 116, 98), SkSRGB(64, 80, 54), SkSRGB(116, 116, 98), SkSRGB(70, 86, 60) };
		default: return { SkSRGB(110, 134, 84), SkSRGB(144, 158, 120), SkSRGB(98, 116, 68), SkSRGB(168, 158, 110), SkSRGB(88, 112, 66) };
		}
	}
}

float WRSkyTop::Noise(float X, float Y, int32 Seed)
{
	const int32 X0 = FMath::FloorToInt(X), Y0 = FMath::FloorToInt(Y);
	const float FX = X - X0, FY = Y - Y0;
	auto H = [Seed](int32 A, int32 B) { return FMath::Frac(FMath::Sin(float(A) * 127.1f + float(B) * 311.7f + float(Seed) * 74.7f) * 43758.5453f); };
	const float SX = FX * FX * (3.f - 2.f * FX), SY = FY * FY * (3.f - 2.f * FY);
	const float A = FMath::Lerp(H(X0, Y0), H(X0 + 1, Y0), SX), B = FMath::Lerp(H(X0, Y0 + 1), H(X0 + 1, Y0 + 1), SX);
	return FMath::Lerp(A, B, SY) * 2.f - 1.f;
}

FVector2D WRSkyTop::HomeLocal(const FWRSkyIsleData::FIsland& I, const FVector& World)
{
	const FVector2D D(World.X - I.Centre.X, World.Y - I.Centre.Y);
	const float Cs = FMath::Cos(FMath::DegreesToRadians(I.Yaw)), Sn = FMath::Sin(FMath::DegreesToRadians(I.Yaw));
	return FVector2D(D.X * Cs + D.Y * Sn, -D.X * Sn + D.Y * Cs);
}

FVector2D WRSkyTop::HomeWorld(const FWRSkyIsleData::FIsland& I, const FVector2D& L)
{
	const float Cs = FMath::Cos(FMath::DegreesToRadians(I.Yaw)), Sn = FMath::Sin(FMath::DegreesToRadians(I.Yaw));
	return FVector2D(I.Centre.X + L.X * Cs - L.Y * Sn, I.Centre.Y + L.X * Sn + L.Y * Cs);
}

float WRSkyTop::RhoOf(const FWRSkyIsleData::FIsland& I, const FVector2D& L)
{
	const float D = L.Size();
	return D < 1.f ? 0.f : D / I.EdgeRadius(FMath::Atan2(L.Y, L.X));
}

FIntPoint WRSkyTop::SlabAt(const FVector2D& L, float* OutJoint)
{
	// Coursed like a pavement (each row shifted half a slab), square to the island's long axis.
	const float Uy = L.Y / SlabSize + 1000.f;
	const int32 J = FMath::FloorToInt(Uy);
	const float Ux = L.X / SlabSize + 1000.f + ((J & 1) ? 0.5f : 0.f);
	const int32 I = FMath::FloorToInt(Ux);
	if (OutJoint)
	{
		const float Fx = Ux - I, Fy = Uy - J;
		*OutJoint = FMath::Min(FMath::Min(Fx, 1.f - Fx), FMath::Min(Fy, 1.f - Fy)) * SlabSize;
	}
	return FIntPoint(I, J);
}

bool WRSkyTop::GangwayEnd(const FWRSkyIsleData::FIsland& I, const FVector& Foot, const FVector& Landing, FVector& OutEnd)
{
	const FVector2D A(Foot.X, Foot.Y), B(Landing.X, Landing.Y);
	const float Len = FVector2D::Distance(A, B);
	if (Len < 100.f) return false;
	for (float T = 0.f; T <= Len; T += 25.f)
	{
		const FVector2D Q = A + (B - A) * (T / Len);
		// (a couple of metres onto the turf's roll-over: further in, the deck hung over the roll for metres)
		if (RhoOf(I, HomeLocal(I, FVector(Q, 0.f))) <= 0.985f)
		{
			OutEnd = FVector(Q, 0.f);
			return true;
		}
	}
	return false;
}

const WRSkyTop::FPlan& WRSkyTop::PlanOf(const FWRSkyIsleData::FIsland& I)
{
	using namespace WRSkyTopImpl;
	// (the data never moves: islands live in a parsed file that is never freed)
	static TMap<const FWRSkyIsleData::FIsland*, FPlan> Plans;
	if (const FPlan* Have = Plans.Find(&I)) return *Have;
	FPlan& P = Plans.Add(&I);
	const FWRSkyIsleData& D = FWRSkyIsleData::Get();
	const auto AddPlace = [&](FVector2D L)
	{
		// (a bridge's end, a fall's head, a lip landing: on the lip; its path comes to just inside it)
		const float R = RhoOf(I, L);
		if (R > 0.92f) L *= 0.92f / R;
		for (const FVector2D& Q : P.Places) if (FVector2D::Distance(Q, L) < 600.f) return;
		P.Places.Add(L);
	};
	for (const FWRSkyIsleData::FSite& S : D.Sites)
	{
		if (S.Island != I.Id || S.bUnder || S.bGround) continue;
		if (S.Kind == TEXT("weeping_cave"))
		{
			// The stair down to a cave's mouth starts on the top, along the lip from it (WRSkyIsland's caves).
			const FVector2D L = HomeLocal(I, S.At);
			const float A = FMath::Atan2(L.Y, L.X);
			const FVector2D Out(FMath::Cos(A), FMath::Sin(A)), Side(-Out.Y, Out.X);
			AddPlace(Out * (I.EdgeRadius(A) - 120.f) + Side * (S.bSecret ? 900.f : 700.f));
			continue;
		}
		AddPlace(HomeLocal(I, S.At));
	}
	for (const FWRSkyIsleData::FSite& S : D.Kit)
	{
		// (not the ones on its flanks or under it)
		if (S.Island != I.Id || S.bUnder || S.Kind == TEXT("keel_outcrop") || S.Kind == TEXT("mane_ledge")) continue;
		AddPlace(HomeLocal(I, S.At));
	}
	for (const FWRSkyIsleData::FBridge& B : D.Bridges)
	{
		if (B.From == I.Id) AddPlace(HomeLocal(I, B.A));
		if (B.To == I.Id) AddPlace(HomeLocal(I, B.B));
	}
	for (const FWRSkyIsleData::FLift& Lf : D.Lifts)
	{
		if (Lf.Island != I.Id || !Lf.bLip) continue;
		FVector End;
		if (GangwayEnd(I, Lf.Foot, Lf.Lip, End)) AddPlace(HomeLocal(I, End));
		AddPlace(HomeLocal(I, Lf.Lip));
	}
	for (int32 f = 0; f < D.Falls.Num(); ++f)
	{
		// The fall's stream: out along the bearing of where the data put the fall to the outline (the islands grew past
		// the data's lips, 12-03), from a spring at least 15 m in (and its width more), never past 60% of the way in. A
		// path comes to its spring.
		const FWRSkyIsleData::FFall& F = D.Falls[f];
		if (F.Island != I.Id) continue;
		const FVector2D L = HomeLocal(I, F.At);
		FPlan::FStream& St = P.Streams.AddDefaulted_GetRef();
		St.Fall = f;
		St.Ang = FMath::Atan2(L.Y, L.X);
		St.Edge = I.EdgeRadius(St.Ang);
		St.Width = F.Width;
		St.Run = FMath::Min(FMath::Max(St.Edge + 60.f - float(L.Size()) + 450.f, 1500.f + F.Width), FMath::Max(600.f, (St.Edge + 60.f) * 0.6f));
		const FVector2D Dir(FMath::Cos(St.Ang), FMath::Sin(St.Ang));
		AddPlace(Dir * (St.Edge + 60.f - St.Run - 250.f));
	}
	// One place alone: a path from it in toward the middle (where the top is highest), so the turf round it is trodden.
	if (P.Places.Num() == 1 && I.R() > 6000.f) P.Places.Add(P.Places[0] * 0.2f);

	// The paths: the shortest web joining every place (Prim's), each link a worn track that wanders a little; round a
	// lagoon or a pool they keep to the shore.
	const int32 N = P.Places.Num();
	if (N >= 2)
	{
		TArray<bool> In;
		In.SetNumZeroed(N);
		In[0] = true;
		for (int32 Added = 1; Added < N; ++Added)
		{
			float Best = 1e12f;
			int32 Ba = -1, Bb = -1;
			for (int32 a = 0; a < N; ++a)
			{
				if (!In[a]) continue;
				for (int32 b = 0; b < N; ++b)
				{
					if (In[b]) continue;
					const float Dd = FVector2D::DistSquared(P.Places[a], P.Places[b]);
					if (Dd < Best) { Best = Dd; Ba = a; Bb = b; }
				}
			}
			if (Bb < 0) break;
			In[Bb] = true;
			const FVector2D A = P.Places[Ba], B = P.Places[Bb];
			FPlan::FPath& Pa = P.Paths.AddDefaulted_GetRef();
			const int32 Salt = Ba * 31 + Bb;
			Pa.Width = 170.f + 80.f * Hash01(I.Seed, Salt, 3);
			const float Len = FVector2D::Distance(A, B);
			const int32 Steps = FMath::Max(2, FMath::CeilToInt(Len / 300.f));
			const bool bPolar = I.bLagoon || I.bPool;
			const float MinRho = I.bLagoon ? 0.85f : I.bPool ? 0.42f : 0.f;
			const FVector2D Dir = (B - A) / FMath::Max(1.f, Len), Side(-Dir.Y, Dir.X);
			const float Aa = FMath::Atan2(A.Y, A.X), Ab = FMath::Atan2(B.Y, B.X), Da = FMath::FindDeltaAngleRadians(Aa, Ab);
			const float Ra = RhoOf(I, A), Rb = RhoOf(I, B);
			for (int32 k = 0; k <= Steps; ++k)
			{
				const float T = float(k) / Steps;
				FVector2D Q = FMath::Lerp(A, B, T);
				if (bPolar && k > 0 && k < Steps)
				{
					const float Ang = Aa + Da * T;
					Q = FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * I.EdgeRadius(Ang) * FMath::Max(FMath::Lerp(Ra, Rb, T), MinRho);
				}
				Q += Side * (Len * 0.05f * FMath::Sin(PI * T) * Noise(T * 2.3f, float(Salt), I.Seed + 41));
				const float Rq = RhoOf(I, Q);
				if (Rq > 0.93f) Q *= 0.93f / Rq;
				Pa.Pts.Add(Q);
				Pa.Box += Q;
			}
			Pa.Box = Pa.Box.ExpandBy(Pa.Width);
		}
	}
	// A terraced top's risers (WRSkyIsleTypes TopZ: the dome cut into flats, each riser where the dome's height runs
	// through the last 28% of a step): the middle of riser k where (steps + 1)(1 - rho^2) = k - 0.14.
	if (I.Terraces > 0 && !I.bHill && !I.bLagoon && FMath::Abs(I.Tilt) < 0.1f)
	{
		for (int32 k = 1; k <= I.Terraces; ++k) P.Risers.Add(FMath::Sqrt(FMath::Max(0.f, 1.f - (k - 0.14f) / float(I.Terraces + 1))));
		P.Risers.Sort();
	}
	return P;
}

void WRSkyTop::StreamAt(const FPlan::FStream& St, float T, FVector2D& OutMid, float& OutHalf)
{
	const FVector2D Dir(FMath::Cos(St.Ang), FMath::Sin(St.Ang)), Side(-Dir.Y, Dir.X);
	const float Wander = (1.f - T) * St.Width * 0.12f * FMath::Sin(T * 7.f + St.Fall * 1.9f);
	OutHalf = St.Width * (0.12f + 0.34f * T * T) * (1.f + 0.12f * FMath::Sin(T * 11.f + St.Fall));   // (narrow from the spring, opening out to the fall's width at the lip)
	OutMid = Dir * (St.Edge + 60.f - St.Run * (1.f - T)) + Side * Wander;
}

WRSkyTop::FSample WRSkyTop::At(const FWRSkyIsleData::FIsland& I, const FVector2D& L, float Slope, bool bNearFlue)
{
	using namespace WRSkyTopImpl;
	FSample S;
	const FPlan& P = PlanOf(I);
	const float Rho = RhoOf(I, L);
	const FVector2D W = HomeWorld(I, L);
	const int32 Sd = I.Seed;
	// Broad patches (26 m), patches (9 m), fine (2.6 m), the flowers' drifts (6.4 m).
	const float N1 = Noise(W.X / 2600.f, W.Y / 2600.f, Sd) * 0.5f + 0.5f;
	const float N2 = Noise(W.X / 900.f, W.Y / 900.f, Sd + 7) * 0.5f + 0.5f;
	const float N3 = Noise(W.X / 260.f, W.Y / 260.f, Sd + 13) * 0.5f + 0.5f;
	const float Nf = Noise(W.X / 640.f, W.Y / 640.f, Sd + 29) * 0.5f + 0.5f;
	// The wind comes from the east (it blows west): an island's east edge is cropped short and straw-pale, its lee greener.
	const float Wind = FMath::Clamp((W.X - I.Centre.X) / FMath::Max(1.f, I.R()), -1.f, 1.f) * FMath::Clamp(Rho * 1.3f, 0.f, 1.f);
	const TCHAR Zn = I.Zone;
	const bool bTemple = I.Kind == TEXT("temple"), bRock = I.Kind == TEXT("rock"), bGarden = I.Kind == TEXT("garden") || I.Terraces > 0;
	const FTurf T = TurfOf(Zn);
	float Rough = Zn == '5' ? 0.72f : 0.9f;

	// ---- the turf
	const bool bWetZone = Zn == '5';
	FG Out = bWetZone ? G(FMath::Lerp(T.Lush, T.Silver, N1), 0.05f, 0.45f, 0.15f, 0.35f, 0.f, 0.f) : G(FMath::Lerp(T.Lush, T.Silver, N1), 0.05f, 0.12f, 0.08f, 0.75f, 0.f, 0.f);
	Tint(Out, T.Straw, FMath::Clamp(Wind, 0.f, 1.f) * 0.45f);
	Tint(Out, T.Deep, FMath::Clamp(-Wind, 0.f, 1.f) * 0.5f);
	{
		// Patches of moss (or the gardens' moss gold) in the turf.
		const float Pm = Smooth(0.6f, 0.82f, N2);
		Mix(Out, G(T.Patch, 0.05f, 0.55f, 0.1f, 0.3f, 0.f, 0.f), Pm * 0.55f);
	}
	// A terraced top's banks (the risers): longer, ranker grass and scrub.
	if (P.Risers.Num())
	{
		const float Lvl = float(I.Terraces + 1) * (1.f - Rho * Rho);
		const float Fr = Lvl - FMath::FloorToFloat(Lvl);
		if (Fr > 0.68f && Rho < 0.97f)
		{
			S.bBank = true;
			Tint(Out, T.Deep, 0.35f);
		}
	}

	// ---- bare granite with lichen (the rock islands), thin grass in its hollows
	float Pocket = 1.f;
	if (bRock)
	{
		FLinearColor Gr0 = SkSRGB(188, 186, 180), Gr1 = SkSRGB(160, 158, 152);
		if (Zn == '2' || Zn == '1') { Gr0 = SkSRGB(188, 182, 168); Gr1 = SkSRGB(160, 154, 142); }
		if (Zn == '4') { Gr0 = SkSRGB(212, 208, 198); Gr1 = SkSRGB(182, 178, 168); }
		if (Zn == '5') { Gr0 = SkSRGB(118, 122, 124); Gr1 = SkSRGB(96, 100, 102); }
		FG Rock = G(FMath::Lerp(Gr0, Gr1, N2), 0.f, 0.14f, 0.1f, 0.f, 0.66f, 0.1f);
		// Map lichen: yellow-orange blotches, grey-green crusts, dark spots.
		Tint(Rock, SkSRGB(196, 168, 104), Smooth(0.72f, 0.88f, N3) * 0.4f);
		Tint(Rock, SkSRGB(156, 168, 136), Smooth(0.6f, 0.82f, Nf) * 0.35f);
		Tint(Rock, SkSRGB(112, 110, 104), Smooth(0.84f, 0.96f, 1.f - N3) * 0.3f);
		Pocket = Smooth(0.5f, 0.72f, N1 * 0.55f + N2 * 0.45f);
		FG Grass = Out;
		Out = Rock;
		Mix(Out, Grass, Pocket);
	}

	// ---- a temple's court: under its paving (WRSkyDecor lays the slabs), grass and soil in the joints
	if (bTemple)
	{
		S.Paved = Smooth(0.82f, 0.77f, Rho);
		Mix(Out, G(SkSRGB(112, 116, 92), 0.05f, 0.25f, 0.3f, 0.3f, 0.1f, 0.f), S.Paved);
		Rough = FMath::Lerp(Rough, 0.8f, S.Paved);
	}

	// ---- the gardens' beds, gone wild: rows (rings on a terraced top, following its flats) of flax, cloudberry and dug
	// ground, the grass taking them back in drifts
	if (bGarden && !S.bBank && Rho < 0.86f && !bTemple)
	{
		float U, Sec;
		if (P.Risers.Num())
		{
			U = Rho * I.R() / 470.f;
			Sec = (FMath::Atan2(L.Y, L.X) + PI) * Rho * I.R() / 2600.f;
		}
		else
		{
			U = (L.Y + 100000.f) / 470.f;
			Sec = (L.X + 100000.f) / 2600.f;
		}
		const int32 Band = FMath::FloorToInt(U), Seg = FMath::FloorToInt(Sec);
		const float Fr = U - Band;
		const float Hh = Hash01(Sd, Band, Seg);
		const int32 Crop = Hh < 0.32f ? 0 : Hh < 0.58f ? 1 : Hh < 0.74f ? 2 : 3;
		const float Wild = Smooth(0.52f, 0.74f, Noise(W.X / 1300.f, W.Y / 1300.f, Sd + 51) * 0.5f + 0.5f);
		const float InBed = Smooth(0.05f, 0.16f, Fr) * Smooth(0.95f, 0.84f, Fr) * (1.f - Wild);
		if (Crop < 3 && InBed > 0.f)
		{
			// (the flax's ground only a little blue: pale blue earth read as puddles from the turf; its flowers are the
			// cover's)
			const FG Bed = Crop == 0 ? G(SkSRGB(90, 112, 116), 0.1f, 0.f, 0.35f, 0.55f, 0.f, 0.f)
				: Crop == 1 ? G(SkSRGB(150, 128, 78), 0.05f, 0.25f, 0.3f, 0.4f, 0.f, 0.f)
				: G(SkSRGB(110, 94, 72), 0.2f, 0.f, 0.75f, 0.05f, 0.f, 0.f);
			Mix(Out, Bed, InBed * 0.85f);
			if (InBed > 0.5f) S.Bed = Crop;
		}
	}

	// ---- wildflowers in drifts (thrift on the Lift Steps' edges, flax and gold in the gardens, white on the cold tops)
	{
		const float Zf = Zn == '2' ? 0.9f : Zn == '1' ? 0.75f : Zn == '4' ? 0.6f : Zn == '3' ? 0.4f : 0.25f;
		S.Flowers = Smooth(0.6f, 0.86f, Nf) * Zf * (bRock ? Pocket : 1.f) * (1.f - S.Paved);
		const float Pick = Noise(W.X / 2100.f, W.Y / 2100.f, Sd + 61) * 0.5f + 0.5f;
		switch (Zn)
		{
		case '1': S.Petal = Rho > 0.72f ? SkSRGB(226, 146, 184) : Pick < 0.5f ? SkSRGB(228, 196, 64) : SkSRGB(236, 236, 226); break;
		case '2': S.Petal = Pick < 0.45f ? SkSRGB(118, 150, 222) : Pick < 0.75f ? SkSRGB(232, 188, 76) : SkSRGB(236, 232, 220); break;
		case '3': S.Petal = Pick < 0.6f ? SkSRGB(222, 200, 86) : SkSRGB(236, 234, 226); break;
		case '4': S.Petal = Pick < 0.65f ? SkSRGB(242, 242, 236) : SkSRGB(192, 172, 224); break;
		default: S.Petal = SkSRGB(206, 214, 206); break;
		}
		Tint(Out, S.Petal * 0.85f, S.Flowers * 0.32f);
	}

	// ---- a lagoon's bone-white shore and its drowned basin; a still pool's mossy margin
	if (I.bLagoon)
	{
		const float Beach = Smooth(0.66f, 0.71f, Rho) * Smooth(0.86f, 0.8f, Rho);
		Mix(Out, G(SkSRGB(222, 216, 202), 0.f, 0.f, 0.f, 0.05f, 0.15f, 0.8f), Beach);
		if (Rho < 0.72f)
		{
			S.bWater = true;
			Mix(Out, G(SkSRGB(84, 92, 80), 0.1f, 0.3f, 0.45f, 0.f, 0.f, 0.15f), Smooth(0.72f, 0.64f, Rho));
		}
		S.Wet = Smooth(0.6f, 0.72f, Rho) * Smooth(0.8f, 0.72f, Rho) * 0.5f;
	}
	if (I.bPool)
	{
		const float Margin = Smooth(0.22f, 0.28f, Rho) * Smooth(0.36f, 0.3f, Rho);
		Mix(Out, G(SkSRGB(78, 98, 62), 0.f, 0.65f, 0.3f, 0.05f, 0.f, 0.f), Margin);
		S.Wet = FMath::Max(S.Wet, Margin * 0.45f);
		if (Rho < 0.25f) S.bWater = true;
	}

	// ---- worn paths between the top's places: bare earth and stones, the turf frayed along their edges
	{
		float Best = 1e12f, Wd = 200.f;
		for (const FPlan::FPath& Pa : P.Paths)
		{
			if (!Pa.Box.IsInside(L)) continue;
			for (int32 k = 0; k + 1 < Pa.Pts.Num(); ++k)
			{
				const float D2 = FMath::PointDistToSegmentSquared(FVector(L, 0.f), FVector(Pa.Pts[k], 0.f), FVector(Pa.Pts[k + 1], 0.f));
				if (D2 < Best) { Best = D2; Wd = Pa.Width; }
			}
		}
		if (Best < 1e11f)
		{
			const float Dd = FMath::Sqrt(Best);
			const float Half = Wd * 0.5f * (0.85f + 0.3f * N3);
			// (a wide soft edge: a narrow one beaded into blots round the top's vertices)
			S.Path = Smooth(Half + 150.f, Half * 0.35f, Dd);
			const FG Worn = bRock ? G(SkSRGB(166, 158, 142), 0.f, 0.f, 0.25f, 0.f, 0.55f, 0.2f) : G(SkSRGB(132, 118, 94), 0.05f, 0.f, 0.55f, 0.1f, 0.3f, 0.f);
			Mix(Out, Worn, S.Path * 0.85f);
			if (S.Path > 0.3f) S.Bed = -1;
		}
	}

	// ---- a fall's stream: its wet stony bed under the water (no grass in it), wet turf along its banks
	for (const FPlan::FStream& St : P.Streams)
	{
		const FVector2D Dir(FMath::Cos(St.Ang), FMath::Sin(St.Ang)), Side(-Dir.Y, Dir.X);
		const float R0 = St.Edge + 60.f - St.Run;
		const float Ts = (float(FVector2D::DotProduct(L, Dir)) - R0) / FMath::Max(1.f, St.Run);
		if (Ts < -0.15f || Ts > 1.05f) continue;
		FVector2D Mid;
		float Half = 0.f;
		StreamAt(St, FMath::Clamp(Ts, 0.f, 1.f), Mid, Half);
		const float Off = FMath::Abs(float(FVector2D::DotProduct(L - Mid, Side)));
		// (rounded off at the spring)
		const float Dd = Ts < 0.f ? FMath::Sqrt(FMath::Square(Off) + FMath::Square(-Ts * St.Run)) : Off;
		if (Dd < Half + 40.f)
		{
			S.bWater = true;
			// (the stones under the water darkened and greened by it, wet through: pale and dry, the bed read as a gravel road)
			Mix(Out, G(SkSRGB(56, 68, 64), 0.f, 0.3f, 0.15f, 0.f, 0.55f, 0.f), 1.f);
			S.Wet = 1.f;
		}
		S.Wet = FMath::Max(S.Wet, Smooth(Half + 260.f, Half, Dd) * 0.7f);
	}

	// ---- bare rock where it's steep and at the lip (the turf rolls over it)
	{
		// (only the roll's last metres: a wide pale band read as a sheet laid round the edge)
		const float Rock = FMath::Clamp((Slope - 0.45f) * 2.5f, 0.f, 1.f) + FMath::Clamp((Rho - 0.975f) * 16.f, 0.f, 0.45f);
		Mix(Out, G(WRSkyLook::SkRimColour(Zn, N3), 0.f, 0.1f, 0.1f, 0.f, 0.7f, 0.1f), FMath::Clamp(Rock, 0.f, 1.f));
	}
	// ---- the spore crust: grey over everything nearest the Flue, cyan specks
	if (bNearFlue || I.bSpore)
	{
		Mix(Out, G(SkSRGB(138, 138, 128), 0.3f, 0.3f, 0.4f, 0.f, 0.f, 0.f), I.bSpore ? 0.7f : 0.3f);
		if (N3 > 0.93f) Out.C = SkSRGB(0x39, 0xE6, 0xC2) * 0.6f;
	}

	if (bWetZone) S.Wet = FMath::Max(S.Wet, 0.25f);
	float Sum = 0.f;
	for (int32 k = 0; k < 6; ++k) Sum += FMath::Max(0.f, Out.L[k]);
	for (int32 k = 0; k < 6; ++k) S.Layers[k] = Sum > 0.f ? FMath::Max(0.f, Out.L[k]) / Sum : (k == 3 ? 1.f : 0.f);
	S.Col = Out.C;
	S.Col.A = 1.f - FMath::Lerp(Rough, 0.6f, S.Wet);
	S.Grass = FMath::Clamp(S.Layers[3] * 1.3f + S.Layers[1] * 0.25f - 0.08f, 0.f, 1.f) * (1.f - S.Path) * (1.f - 0.75f * S.Paved) * (S.bWater ? 0.f : 1.f);
	return S;
}
