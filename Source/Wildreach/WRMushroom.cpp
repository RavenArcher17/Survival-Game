// The mushrooms' flesh (see WRMushroom.h).

#include "WRMushroom.h"
#include "WRToolMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/StrongObjectPtr.h"

namespace WRMushroomImpl
{
	using namespace WRMushroom;

	float Hash(int32 X, int32 Y, int32 S)
	{
		uint32 H = uint32(X) * 374761393u + uint32(Y) * 668265263u + uint32(S) * 2246822519u;
		H = (H ^ (H >> 13)) * 1274126177u;
		return float((H ^ (H >> 16)) & 0xffffff) / 16777215.f;
	}

	/** Smooth noise 0..1; it closes on itself every Per cells of X (round a cap, round a stem). */
	float Noise(float X, float Y, int32 Per, int32 S)
	{
		const int32 Xi = FMath::FloorToInt(X), Yi = FMath::FloorToInt(Y);
		const float Fx = FMath::SmoothStep(0.f, 1.f, X - Xi), Fy = FMath::SmoothStep(0.f, 1.f, Y - Yi);
		const auto W = [Per](int32 V) { return ((V % Per) + Per) % Per; };
		return FMath::Lerp(FMath::Lerp(Hash(W(Xi), Yi, S), Hash(W(Xi + 1), Yi, S), Fx), FMath::Lerp(Hash(W(Xi), Yi + 1, S), Hash(W(Xi + 1), Yi + 1, S), Fx), Fy);
	}

	void Axes(const FVector& Up, FVector& U, FVector& X, FVector& Y)
	{
		U = Up.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		X = FVector::CrossProduct(FMath::Abs(U.X) < 0.9f ? FVector::ForwardVector : FVector::RightVector, U).GetSafeNormal();
		Y = FVector::CrossProduct(U, X);
	}

	/** A sheet of Rows x (Cols + 1) points already in M from Base: its triangles and smooth normals. Closed: its first and
	 *  last columns are one line. Ref: at the point RefAt the sheet's front should face along Ref. */
	void Sheet(FWRToolMesh& M, int32 Base, int32 Rows, int32 Cols, bool bClosed, int32 RefAt, const FVector& Ref)
	{
		const int32 W = Cols + 1;
		M.Normals.SetNumZeroed(Base + Rows * W);
		TArray<int32> T;
		T.Reserve((Rows - 1) * Cols * 6);
		for (int32 r = 0; r + 1 < Rows; ++r)
		{
			for (int32 c = 0; c < Cols; ++c)
			{
				const int32 A = Base + r * W + c, B = A + 1, C = A + W, D = C + 1;
				T.Append({ A, C, B, B, C, D });
			}
		}
		for (int32 i = 0; i < T.Num(); i += 3)
		{
			const FVector N = FVector::CrossProduct(M.Verts[T[i + 2]] - M.Verts[T[i]], M.Verts[T[i + 1]] - M.Verts[T[i]]);
			for (int32 k = 0; k < 3; ++k) M.Normals[T[i + k]] += N;
		}
		if (bClosed)
		{
			for (int32 r = 0; r < Rows; ++r)
			{
				const int32 A = Base + r * W, B = A + Cols;
				const FVector N = M.Normals[A] + M.Normals[B];
				M.Normals[A] = M.Normals[B] = N;
			}
		}
		const bool bFlip = FVector::DotProduct(M.Normals[Base + RefAt], Ref) < 0.f;
		for (int32 i = Base; i < M.Normals.Num(); ++i)
		{
			M.Normals[i] = M.Normals[i].GetSafeNormal(UE_SMALL_NUMBER, Ref);
			if (bFlip) M.Normals[i] = -M.Normals[i];
		}
		if (bFlip) for (int32 i = 0; i < T.Num(); i += 3) Swap(T[i + 1], T[i + 2]);
		M.Tris.Append(T);
	}

	/** A cap's outline from its middle to its rim: (radius 0..1, height 0..1), the last three rolled under. */
	const TArray<FVector2D>& Outline(EShape S)
	{
		static const TArray<FVector2D> Parasol = { { 0.f, 1.f }, { 0.06f, 0.99f }, { 0.13f, 0.93f }, { 0.22f, 0.8f }, { 0.36f, 0.68f }, { 0.55f, 0.52f }, { 0.74f, 0.32f }, { 0.89f, 0.1f }, { 0.97f, -0.06f }, { 1.f, -0.17f }, { 0.985f, -0.25f }, { 0.945f, -0.23f } };
		static const TArray<FVector2D> Bell = { { 0.f, 1.f }, { 0.12f, 0.985f }, { 0.27f, 0.94f }, { 0.44f, 0.85f }, { 0.6f, 0.7f }, { 0.74f, 0.5f }, { 0.87f, 0.28f }, { 0.96f, 0.09f }, { 1.02f, 0.f }, { 1.04f, -0.03f }, { 1.02f, -0.045f }, { 0.96f, -0.03f } };
		static const TArray<FVector2D> Dome = { { 0.f, 1.f }, { 0.12f, 0.985f }, { 0.28f, 0.93f }, { 0.47f, 0.8f }, { 0.67f, 0.6f }, { 0.85f, 0.34f }, { 0.96f, 0.1f }, { 1.f, -0.05f }, { 0.985f, -0.14f }, { 0.94f, -0.13f } };
		static const TArray<FVector2D> Taut = { { 0.f, 1.f }, { 0.2f, 0.98f }, { 0.45f, 0.9f }, { 0.72f, 0.72f }, { 0.91f, 0.5f }, { 1.f, 0.28f }, { 0.98f, 0.1f }, { 0.92f, 0.f }, { 0.87f, -0.03f }, { 0.82f, 0.f } };
		static const TArray<FVector2D> Ball = { { 0.f, 1.f }, { 0.2f, 0.975f }, { 0.45f, 0.89f }, { 0.7f, 0.75f }, { 0.93f, 0.55f }, { 1.f, 0.4f }, { 0.94f, 0.24f }, { 0.76f, 0.1f }, { 0.52f, 0.01f }, { 0.3f, -0.03f } };
		static const TArray<FVector2D> House = { { 0.f, 1.f }, { 0.12f, 0.985f }, { 0.28f, 0.93f }, { 0.46f, 0.81f }, { 0.64f, 0.63f }, { 0.8f, 0.41f }, { 0.92f, 0.19f }, { 0.985f, 0.f }, { 1.f, -0.13f }, { 0.98f, -0.2f }, { 0.94f, -0.18f } };
		switch (S)
		{
		case EShape::Parasol: return Parasol;
		case EShape::Bell: return Bell;
		case EShape::Taut: return Taut;
		case EShape::Ball: return Ball;
		case EShape::House: return House;
		default: return Dome;
		}
	}

	FVector2D OutlineAt(const TArray<FVector2D>& P, float T)
	{
		const float F = FMath::Clamp(T, 0.f, 1.f) * (P.Num() - 1);
		const int32 I = FMath::Min(FMath::FloorToInt(F), P.Num() - 2);
		const float K = F - I;
		const FVector2D A = P[FMath::Max(0, I - 1)], B = P[I], C = P[I + 1], D = P[FMath::Min(P.Num() - 1, I + 2)];
		return 0.5f * ((2.f * B) + (C - A) * K + (2.f * A - 5.f * B + 4.f * C - D) * K * K + (3.f * B - A - 3.f * C + D) * K * K * K);
	}

	/** The rim's waves at angle A, about -1..1. */
	float Waves(float A, int32 S)
	{
		const auto Ph = [S](int32 k) { return 2.f * PI * Hash(k, 77, S); };
		return 0.5f * FMath::Sin(2.f * A + Ph(1)) + 0.34f * FMath::Sin(3.f * A + Ph(2)) + 0.24f * FMath::Sin(5.f * A + Ph(3)) + 0.12f * FMath::Sin(9.f * A + Ph(4));
	}
	float RimLift(const FCapDef& D, float A, float Rho) { return D.Wave * D.R * FMath::Pow(FMath::Clamp(Rho, 0.f, 1.1f), 2.6f) * Waves(A, D.Seed); }
	float RimReach(const FCapDef& D, float A, float Rho) { return 1.f + D.Wave * 0.9f * Rho * Rho * Waves(A, D.Seed + 501); }

	/** The height (of H) of the cap's underside at Rho: a shallow hollow, a bell's deep one. */
	float Under(EShape S, float Rho)
	{
		const TArray<FVector2D>& P = Outline(S);
		const float RimZ = P.Last().Y;
		float TopZ = 1.f;
		for (int32 i = 0; i + 1 < P.Num() - 3; ++i)
		{
			if (Rho >= P[i].X && Rho <= P[i + 1].X) { TopZ = FMath::Lerp(P[i].Y, P[i + 1].Y, (Rho - P[i].X) / FMath::Max(0.001f, P[i + 1].X - P[i].X)); break; }
			if (Rho > P[i + 1].X) TopZ = P[i + 1].Y;
		}
		const float Flesh = S == EShape::Bell ? 0.12f : 0.42f;
		return FMath::Lerp(RimZ, FMath::Max(RimZ, TopZ - Flesh), FMath::Clamp((0.95f - Rho) * 3.f, 0.f, 1.f));
	}

	FColor Pack(const FLinearColor& C, float A) { return FWRToolMesh::Pack(C, FMath::Clamp(A, 0.f, 1.f)); }
}

void WRMushroom::Cap(FWRToolMesh& M, const FCapDef& D)
{
	using namespace WRMushroomImpl;
	FVector U, X, Y;
	Axes(D.Up, U, X, Y);
	const TArray<FVector2D>& P = Outline(D.Shape);
	const int32 Sides = FMath::Clamp(FMath::RoundToInt(D.R / 6.f) * 2, 14, 80), Rows = FMath::Clamp(FMath::RoundToInt(D.R / 14.f) + 7, 8, 22);
	const int32 Base = M.Verts.Num();
	const float TileU = FMath::Clamp(D.R * 0.5f, 8.f, 110.f), Around = FMath::Max(1.f, FMath::RoundToFloat(2.f * PI * D.R * 0.6f / TileU));
	const float RimT = float(P.Num() - 4) / (P.Num() - 1);
	const int32 Cells = 11 + D.Seed % 5;
	for (int32 r = 0; r < Rows; ++r)
	{
		const float T = float(r) / (Rows - 1);
		const FVector2D O = OutlineAt(P, T);
		const float Rho = FMath::Max(0.003f, float(O.X));
		const bool bUnder = T > RimT + 0.12f;
		for (int32 s = 0; s <= Sides; ++s)
		{
			const float A = 2.f * PI * (s % Sides) / Sides, Turn = float(s % Sides) / Sides;
			// Torn scales: thick round the middle, further apart toward the rim, a little proud of the skin.
			float Fl = 0.f;
			if (D.Flecks > 0.f && !bUnder)
			{
				const float N = Noise(Turn * Cells, Rho * 7.f + 3.f, Cells, D.Seed + 11) * 0.7f + 0.3f * Noise(Turn * Cells * 3, Rho * 15.f, Cells * 3, D.Seed + 12);
				Fl = FMath::SmoothStep(0.f, 0.09f, N - (0.78f - 0.36f * D.Flecks + 0.2f * Rho));
			}
			const float Lift = RimLift(D, A, Rho) + Fl * D.R * 0.012f + D.R * 0.016f * (Noise(Turn * 7.f, Rho * 4.f, 7, D.Seed + 13) - 0.5f);
			const float Rr = D.R * Rho * RimReach(D, A, Rho);
			M.Verts.Add(D.At + X * (FMath::Cos(A) * Rr) + Y * (FMath::Sin(A) * Rr) + U * (O.Y * D.H + Lift));
			M.UVs.Add(FVector2D(Around * s / Sides, T * D.R * 1.2f / (TileU * 2.5f)));
			// Its colours: dark in the middle, paler to the rim, blotched, the gills' lines showing through where it's thin.
			const float Line = (s % 2) ? 1.f : 0.f, Thin = FMath::SmoothStep(0.45f, 1.f, Rho);
			const float Blot = Noise(Turn * 5.f, Rho * 3.f, 5, D.Seed + 14), Fine = Noise(Turn * 23.f, Rho * 11.f, 23, D.Seed + 15);
			if (D.Glow >= 0.f)
			{
				const float Lt = D.Glow * (0.3f + 0.3f * Thin + 0.22f * Line * Thin + 0.3f * FMath::Square(Fine) * (1.f - 0.5f * Thin));
				M.Colors.Add(Pack(FMath::Lerp(D.Centre, D.Top, FMath::SmoothStep(0.05f, 0.6f, Rho)) * (0.75f + 0.4f * Blot), Lt));
				continue;
			}
			FLinearColor C = FMath::Lerp(D.Centre, D.Top, FMath::SmoothStep(0.06f, 0.5f, Rho + 0.12f * (Blot - 0.5f)));
			C = FMath::Lerp(C, D.Rim, FMath::SmoothStep(0.72f, 1.02f, Rho) * 0.8f);
			C *= (0.8f + 0.3f * Blot + 0.14f * (Fine - 0.5f)) * (1.f - 0.13f * Line * Thin);
			C = FMath::Lerp(C, D.Fleck * (0.8f + 0.4f * Fine), Fl * 0.85f);
			if (bUnder) C *= 0.8f;
			M.Colors.Add(Pack(C, 0.12f + 0.6f * Thin * (1.f - 0.6f * Fl)));
		}
	}
	Sheet(M, Base, Rows, Sides, true, (Rows / 3) * (Sides + 1), U);
}

float WRMushroom::GillTop(const FCapDef& D, float StemR)
{
	return WRMushroomImpl::Under(D.Shape, StemR / FMath::Max(1.f, D.R)) * D.H;
}

void WRMushroom::Gills(FWRToolMesh& M, const FCapDef& D, float StemR, const FLinearColor& Colour, float Edge, float Groove)
{
	using namespace WRMushroomImpl;
	FVector U, X, Y;
	Axes(D.Up, U, X, Y);
	const int32 N = D.R > 1500.f ? 130 : D.R > 300.f ? 76 : D.R > 120.f ? 56 : D.R > 45.f ? 36 : D.R > 15.f ? 22 : 12;
	const int32 Rows = D.R > 300.f ? 6 : D.R > 45.f ? 5 : 3;
	const float R0 = FMath::Clamp(StemR * 0.95f / D.R, 0.02f, 0.8f), R1 = 0.95f;
	const float Deep = D.R * (D.Shape == EShape::Bell ? 0.05f : D.Shape == EShape::House ? 0.06f : 0.085f);
	const auto At = [&](float A, float Rho, float Down)
	{
		const float Rr = D.R * Rho * RimReach(D, A, Rho);
		return D.At + X * (FMath::Cos(A) * Rr) + Y * (FMath::Sin(A) * Rr) + U * (Under(D.Shape, Rho) * D.H + RimLift(D, A, Rho) - Down);
	};
	const FColor EdgeC = Pack(Colour, Edge), DeepC = Pack(Colour * 0.55f, Groove);
	for (int32 g = 0; g < N; ++g)
	{
		const float Mid = 2.f * PI * (g + 0.3f * (Hash(g, 3, D.Seed) - 0.5f)) / N, Lo = 2.f * PI * (g - 0.5f) / N, Hi = 2.f * PI * (g + 0.5f) / N;
		const bool bShort = g % 2 == 1;
		const float From = bShort ? 0.34f + 0.2f * Hash(g, 5, D.Seed) : 0.f;
		for (const float Side : { Lo, Hi })
		{
			const int32 Base = M.Verts.Num();
			for (int32 r = 0; r < Rows; ++r)
			{
				const float T = float(r) / (Rows - 1), Rho = FMath::Lerp(R0, R1, T);
				// A blade hangs deepest a third of the way out and runs up into the rim; a short one starts partway.
				float Dp = Deep * (0.3f + 0.7f * FMath::SmoothStep(0.f, 0.3f, T)) * (1.f - 0.92f * FMath::SmoothStep(0.55f, 1.f, T));
				if (bShort) Dp *= FMath::SmoothStep(From, From + 0.22f, T) * 0.8f;
				M.Verts.Add(At(Side, Rho, 0.f));
				M.Verts.Add(At(Mid, Rho, Dp));
				M.UVs.Add(FVector2D(0.f, T));
				M.UVs.Add(FVector2D(0.1f, T));
				M.Colors.Add(DeepC);
				M.Colors.Add(bShort && Dp < Deep * 0.1f ? DeepC : EdgeC);
			}
			const float Am = 0.5f * (Side + Mid);
			const FVector Face = (X * -FMath::Sin(Am) + Y * FMath::Cos(Am)) * (Side == Lo ? -1.f : 1.f);
			Sheet(M, Base, Rows, 1, false, 2, Face);
		}
	}
}

FVector WRMushroom::Stipe(FWRToolMesh& M, const FStipeDef& D)
{
	using namespace WRMushroomImpl;
	FVector U, X, Y;
	Axes(D.Up, U, X, Y);
	const int32 Sides = FMath::Clamp(FMath::RoundToInt(D.R / 3.5f) + 7, 9, 34);
	const float Band = FMath::Max(D.R * 0.95f, D.H / 13.f);
	const int32 Rows = D.Bands > 0.f && D.R > 18.f ? FMath::Clamp(FMath::RoundToInt(D.H / (Band * 0.26f)), 14, 54) : FMath::Clamp(FMath::RoundToInt(D.H / (D.R * 0.8f)) + 4, 7, 20);
	const int32 Base = M.Verts.Num();
	const float Ph = 2.f * PI * Hash(1, 2, D.Seed);
	const FVector Sway = (X * FMath::Cos(Ph) + Y * FMath::Sin(Ph)) * D.R * 0.35f;
	const float TileU = FMath::Clamp(D.R * 1.2f, 6.f, 90.f), Around = FMath::Max(1.f, FMath::RoundToFloat(2.f * PI * D.R / TileU));
	const auto Mid = [&](float T) { return D.Foot + U * (D.H * T) + D.Lean * FMath::SmoothStep(0.f, 1.f, T) + Sway * FMath::Sin(PI * T * 1.7f) * (1.f - T); };
	for (int32 r = 0; r < Rows; ++r)
	{
		// (rows closer together at the foot, where it swells)
		const float Q = float(r) / (Rows - 1), T = D.Bands > 0.f ? Q : FMath::Lerp(Q * Q, Q, 0.55f), Z = D.H * T;
		for (int32 s = 0; s <= Sides; ++s)
		{
			const float Turn = float(s % Sides) / Sides, A = 2.f * PI * Turn;
			const float Foot = FMath::Exp(-Z / (D.R * 1.5f)), Head = FMath::Exp(-(D.H - Z) / (D.R * 1.1f));
			const float Fib = Noise(Turn * 17.f, T * 5.f, 17, D.Seed + 21);
			float Rr = D.R * (1.f - 0.09f * T) * (1.f + (D.Bulb - 1.f) * Foot + (D.Flare - 1.f) * Head);
			Rr *= 1.f + 0.11f * Foot * FMath::Sin(5.f * A + Ph) + 0.05f * (Fib - 0.5f) + 0.07f * (Noise(Turn * 4.f, Z / (D.R * 3.f), 4, D.Seed + 22) - 0.5f);
			M.Verts.Add(Mid(T) + X * (FMath::Cos(A) * Rr) + Y * (FMath::Sin(A) * Rr));
			M.UVs.Add(FVector2D(Around * s / Sides, Z / (TileU * 2.5f)));
			FLinearColor C = D.Colour * (0.78f + 0.34f * Fib);
			if (D.Bands > 0.f)
			{
				// A parasol's snakeskin: torn brown bands, broken and zigzag, gone above its skirt.
				const float V = Z / Band + 0.34f * FMath::Sin(3.f * A + Ph) + 0.22f * FMath::Sin(7.f * A + Ph * 2.f) + 0.5f * Noise(Turn * 6.f, Z / Band, 6, D.Seed + 23);
				const float F = FMath::Frac(V), B = FMath::SmoothStep(0.45f, 0.62f, F) * (1.f - FMath::SmoothStep(0.86f, 1.f, F)) * (1.f - FMath::SmoothStep(0.58f, 0.72f, T));
				C = FMath::Lerp(C, FLinearColor(0.135f, 0.085f, 0.05f) * (0.8f + 0.5f * Fib), B * D.Bands * (0.45f + 0.5f * Noise(Turn * 9.f, V, 9, D.Seed + 24)));
			}
			const float Dirt = 1.f - FMath::SmoothStep(0.f, 1.f, Z / (D.R * 2.6f) + 0.7f * (Noise(Turn * 8.f, Z / D.R, 8, D.Seed + 25) - 0.5f));
			M.Colors.Add(Pack(FMath::Lerp(C, D.Soil, Dirt * 0.8f), 0.1f));
		}
	}
	Sheet(M, Base, Rows, Sides, true, (Rows / 2) * (Sides + 1), X);
	return Mid(1.f);
}

void WRMushroom::Skirt(FWRToolMesh& M, const FVector& At, const FVector& Up, float StemR, float Drop, float Spread, const FLinearColor& Colour, int32 Seed)
{
	using namespace WRMushroomImpl;
	FVector U, X, Y;
	Axes(Up, U, X, Y);
	const int32 Sides = FMath::Clamp(FMath::RoundToInt(StemR / 2.5f) * 2 + 12, 16, 44), Rows = 5;
	const int32 Base = M.Verts.Num();
	for (int32 r = 0; r < Rows; ++r)
	{
		const float T = float(r) / (Rows - 1);
		for (int32 s = 0; s <= Sides; ++s)
		{
			const float Turn = float(s % Sides) / Sides, A = 2.f * PI * Turn;
			const float Rag = Noise(Turn * 13.f, 0.5f, 13, Seed + 31), Fold = (s % 2) ? 1.f : -1.f;
			const float Rr = StemR * (0.98f + (Spread - 1.f) * FMath::Pow(T, 0.75f) * (1.f + 0.25f * Waves(A, Seed + 32)) + 0.05f * Fold * T);
			const float Z = -Drop * FMath::Pow(T, 1.5f) * (0.55f + 0.75f * Rag) - (r == Rows - 1 ? Drop * 0.22f * Hash(s % Sides, 9, Seed) : 0.f);
			M.Verts.Add(At + X * (FMath::Cos(A) * Rr) + Y * (FMath::Sin(A) * Rr) + U * Z);
			M.UVs.Add(FVector2D(6.f * s / Sides, T * 0.4f));
			M.Colors.Add(Pack(Colour * (0.85f + 0.14f * Fold * T) * FMath::Lerp(1.f, 0.62f, FMath::SmoothStep(0.7f, 1.f, T)), 0.3f + 0.5f * T));
		}
	}
	Sheet(M, Base, Rows, Sides, true, 2 * (Sides + 1), U);
}

void WRMushroom::Bracket(FWRToolMesh& M, const FVector& At, const FVector& Out, float R, float Th, float Droop, const FLinearColor& Inner, const FLinearColor& Outer, const FLinearColor& Edge, const FLinearColor& Under, int32 Seed)
{
	using namespace WRMushroomImpl;
	const FVector O = FVector(Out.X, Out.Y, 0.f).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector), Sd = FVector::CrossProduct(FVector::UpVector, O);
	const int32 Cols = FMath::Clamp(FMath::RoundToInt(R / 7.f) + 8, 10, 26), Tops = FMath::Clamp(FMath::RoundToInt(R / 10.f) + 6, 7, 14), Rows = Tops + 4;
	const int32 Base = M.Verts.Num();
	for (int32 r = 0; r < Rows; ++r)
	{
		const bool bLow = r >= Tops;
		const float T = bLow ? 1.f - float(r - Tops + 1) / 4.f : float(r) / (Tops - 1);
		for (int32 c = 0; c <= Cols; ++c)
		{
			const float V = float(c) / Cols, A = PI * (V - 0.5f) * 1.04f;
			const float Lobes = 1.f + 0.07f * FMath::Sin(A * 5.f + Seed) + 0.05f * FMath::Sin(A * 11.f + Seed * 2.f);
			const float Rr = R * FMath::Lerp(1.f, Lobes, T) * T;
			// On top: a hump at the wall falling to the rim, ringed by each year's growth; below: a wedge back to the wall.
			const float Year = FMath::Frac(T * 5.f + 0.35f * Noise(V * 6.f, T * 4.f, 64, Seed + 41));
			const float Z = bLow ? -Th * 0.95f * (1.f - T) - Droop * R * T * T - Th * 0.12f
				: Th * (1.f - T * T) - Droop * R * T * T + Th * 0.1f * FMath::Sin(Year * PI) * T;
			M.Verts.Add(At + O * (FMath::Cos(A) * Rr - R * 0.03f) + Sd * (FMath::Sin(A) * Rr * 1.15f) + FVector(0, 0, Z));
			M.UVs.Add(FVector2D(V * 3.f, T * 0.7f));
			FLinearColor C = bLow ? Under * (0.8f + 0.25f * Hash(c, r, Seed)) : FMath::Lerp(Inner, Outer, FMath::Clamp(T + 0.3f * (Year - 0.5f), 0.f, 1.f)) * (0.72f + 0.5f * Year);
			if (!bLow) C = FMath::Lerp(C, Edge, FMath::SmoothStep(0.86f, 0.97f, T));
			M.Colors.Add(Pack(C, 0.1f + 0.4f * T));
		}
	}
	Sheet(M, Base, Rows, Cols, false, (Tops / 2) * (Cols + 1) + Cols / 2, FVector::UpVector);
}

UMaterialInterface* WRMushroom::SkinMaterial()
{
	static TWeakObjectPtr<UMaterialInterface> Mat;
	if (!Mat.IsValid()) Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_MushroomSkin.M_MushroomSkin"));
	return Mat.IsValid() ? Mat.Get() : FWRToolMesh::Material();
}
