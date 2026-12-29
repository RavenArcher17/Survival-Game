#include "WRRangedMesh.h"
#include "WRToolMesh.h"
#include "WRWeaponMesh.h"
#include "Engine/StaticMesh.h"
#include "UObject/Package.h"

namespace WRRangedMeshDetail
{
	const FLinearColor Ash(0.36f, 0.25f, 0.13f), Walnut(0.13f, 0.068f, 0.032f), Sinew(0.45f, 0.36f, 0.22f), Iron(0.2f, 0.2f, 0.205f), Steel(0.5f, 0.51f, 0.53f), Bone(0.6f, 0.53f, 0.38f), Hide(0.16f, 0.09f, 0.05f);

	float Rand(int32 A, int32 B)
	{
		uint32 H = uint32(A) * 374761393u + uint32(B) * 668265263u;
		H = (H ^ (H >> 13)) * 1274126177u;
		return float((H ^ (H >> 16)) % 10007u) / 10006.f;
	}

	/** Turns of cord round a shaft along X. */
	void Wrap(FWRToolMesh& M, float From, float To, float R, float Cord, const FLinearColor& Colour, const FVector& Mid = FVector::ZeroVector)
	{
		TArray<FVector> P;
		const float Turns = FMath::Max(1.f, (To - From) / (Cord * 2.1f));
		const int32 N = FMath::CeilToInt(Turns * 8.f);
		for (int32 i = 0; i <= N; ++i)
		{
			const float T = float(i) / N, A = T * Turns * 2.f * PI;
			P.Add(Mid + FVector(FMath::Lerp(From, To, T), FMath::Cos(A) * R, FMath::Sin(A) * R));
		}
		M.Tube(P, Cord, 5, Colour, 0.75f);
	}

	/** A knapped leaf from Base (its tang) to the tip: scalloped edges, an off-centre ridge, flat facets. */
	void Knapped(FWRToolMesh& M, float Base, float Length, float Width, float Thick, const FLinearColor& Colour, float Rough, int32 Seed)
	{
		TArray<TArray<FVector>> Rings;
		const int32 N = 9;
		for (int32 i = 0; i <= N; ++i)
		{
			const float T = float(i) / N;
			const float Leaf = T < 0.22f ? FMath::Lerp(0.42f, 1.f, FMath::Sqrt(T / 0.22f)) : FMath::Pow(1.f - (T - 0.22f) / 0.78f, 0.8f);
			const float L = FMath::Max(0.02f, Leaf * (0.9f + 0.2f * Rand(Seed, i))), R = FMath::Max(0.02f, Leaf * (0.9f + 0.2f * Rand(Seed + 7, i)));
			const float Up = FMath::Max(0.03f, Thick * (0.35f + 0.65f * Leaf) * (0.8f + 0.4f * Rand(Seed + 13, i)));
			const float Off = Width * 0.12f * (Rand(Seed + 19, i) - 0.5f);
			const float X = Base + T * Length;
			Rings.Add({ FVector(X, Width * 0.5f * L, 0.f), FVector(X, Width * 0.2f * L + Off, Up * 0.42f), FVector(X, -Width * 0.18f * R + Off, Up * 0.5f), FVector(X, -Width * 0.5f * R, 0.f), FVector(X, -Width * 0.2f * R - Off, -Up * 0.5f), FVector(X, Width * 0.2f * L - Off, -Up * 0.42f) });
		}
		M.Loft(Rings, Colour, Rough, true);
	}

	/** A round point: a tooth (Bend curves it), a spine, a bodkin (four-sided). */
	void Point(FWRToolMesh& M, float Base, float Length, float R, int32 Sides, float Bend, const FLinearColor& Colour, float Rough, float Fat = 0.75f)
	{
		TArray<TArray<FVector>> Rings;
		for (int32 i = 0; i <= 7; ++i)
		{
			const float T = i / 7.f, Now = FMath::Max(0.02f, R * FMath::Pow(1.f - T, Fat));
			TArray<FVector> Ring;
			for (int32 s = 0; s < Sides; ++s) { const float A = 2.f * PI * (s + 0.5f) / Sides; Ring.Add(FVector(Base + T * Length, FMath::Cos(A) * Now + Bend * T * T, FMath::Sin(A) * Now)); }
			Rings.Add(Ring);
		}
		M.Loft(Rings, Colour, Rough, true);
	}

	/** Three feathers round the shaft, barred, the cock feather paler. */
	void Fletch(FWRToolMesh& M, float From, float Length, float Shaft, float Height, const FLinearColor& Feather, const FLinearColor& Bar, const FLinearColor& Cock, int32 Vanes = 3)
	{
		for (int32 v = 0; v < Vanes; ++v)
		{
			const float A = PI * 0.5f + 2.f * PI * v / Vanes;
			const FVector Up(0.f, FMath::Cos(A), FMath::Sin(A)), Side(0.f, -FMath::Sin(A), FMath::Cos(A));
			const int32 N = 10;
			for (int32 i = 0; i < N; ++i)
			{
				const auto Ring = [&](float T)
				{
					// low at the front, swept to its height by the back third, cut off square-ish at the nock
					const float H = Height * (T < 0.3f ? FMath::Lerp(0.6f, 1.f, T / 0.3f) : FMath::Pow(1.f - (T - 0.3f) / 0.72f, 0.7f));
					const FVector X(From + T * Length, 0.f, 0.f), Lean(-0.9f * H, 0.f, 0.f);
					const float Th = 0.035f;
					return TArray<FVector>{ X + Up * (Shaft * 0.9f) + Side * Th * 2.f, X + Up * (Shaft + H) + Lean + Side * Th, X + Up * (Shaft + H) + Lean - Side * Th, X + Up * (Shaft * 0.9f) - Side * Th * 2.f };
				};
				const float T0 = float(i) / N, T1 = float(i + 1) / N;
				const FLinearColor C = v == 0 ? (i % 4 == 3 ? FMath::Lerp(Cock, Bar, 0.35f) : Cock) : (i % 3 == 2 ? Bar : Feather);
				M.Loft({ Ring(T0), Ring(T1) }, C * (0.92f + 0.16f * Rand(v, i)), 0.85f, true);
			}
		}
		Wrap(M, From - 1.4f, From - 0.1f, Shaft + 0.05f, 0.07f, Sinew);
		Wrap(M, From + Length - 0.2f, From + Length + 1.2f, Shaft + 0.05f, 0.07f, Sinew);
	}

	void Arrow(FWRToolMesh& M, const FString& Id)
	{
		const bool bBolt = Id.Contains(TEXT("bolt")), bDart = Id.Contains(TEXT("dart"));
		const bool bTranq = Id.StartsWith(TEXT("tranq")) || bDart;
		if (bDart)
		{
			// A thorn with a tuft of down that fills the pipe.
			M.Lathe(FVector::ZeroVector, FVector::XAxisVector, 9.f, { FVector(0.f, 0.13f, 0.13f), FVector(1.f, 0.16f, 0.16f) }, 6, Ash, 0.6f);
			Point(M, 9.f, 4.5f, 0.17f, 6, 0.f, FLinearColor(0.09f, 0.05f, 0.03f), 0.35f);
			for (int32 i = 0; i < 26; ++i)
			{
				const float A = i * 2.4f, L = 1.6f + 0.7f * Rand(i, 3);
				const FVector From(1.f + 2.4f * Rand(i, 1), 0.f, 0.f), Dir = FVector(-0.75f, FMath::Cos(A), FMath::Sin(A)).GetSafeNormal();
				M.Tube({ From, From + Dir * L * 0.6f, From + Dir * L + FVector(-0.4f, 0.f, 0.f) }, 0.12f, 3, FLinearColor(0.66f, 0.6f, 0.48f), 0.95f);
			}
			return;
		}
		const float Length = bBolt ? 36.f : 74.f, R = bBolt ? 0.55f : 0.42f;
		FLinearColor Shaft = Ash, Feather(0.22f, 0.17f, 0.12f), Bar(0.09f, 0.07f, 0.055f), Cock(0.55f, 0.51f, 0.43f);
		if (Id.StartsWith(TEXT("murkjaw"))) { Feather = FLinearColor(0.03f, 0.03f, 0.038f); Bar = FLinearColor(0.015f, 0.015f, 0.02f); }
		else if (Id.StartsWith(TEXT("gnawer"))) { Shaft = FLinearColor(0.27f, 0.26f, 0.24f); }
		else if (Id.StartsWith(TEXT("palp"))) { Shaft = FLinearColor(0.3f, 0.13f, 0.06f); Feather = FLinearColor(0.12f, 0.11f, 0.12f); }
		else if (Id.StartsWith(TEXT("gale"))) { Shaft = FLinearColor(0.48f, 0.4f, 0.28f); Feather = FLinearColor(0.36f, 0.4f, 0.45f); Bar = FLinearColor(0.14f, 0.16f, 0.2f); }
		else if (Id.StartsWith(TEXT("hush"))) { Shaft = FLinearColor(0.1f, 0.08f, 0.07f); Feather = FLinearColor(0.36f, 0.27f, 0.16f); Bar = FLinearColor(0.17f, 0.11f, 0.06f); }
		else if (Id.StartsWith(TEXT("stormglass"))) { Feather = FLinearColor(0.5f, 0.42f, 0.3f); Bar = FLinearColor(0.2f, 0.1f, 0.06f); }
		else if (bTranq) { Feather = FLinearColor(0.12f, 0.2f, 0.08f); Bar = FLinearColor(0.05f, 0.09f, 0.035f); }

		// The shaft, a breath barrelled, and its nock: a bone sliver bound in, slotted for the string.
		M.Lathe(FVector(0.8f, 0.f, 0.f), FVector::XAxisVector, Length - 0.8f, { FVector(0.f, R * 0.9f, R * 0.9f), FVector(0.4f, R, R), FVector(1.f, R * 0.92f, R * 0.92f) }, 10, Shaft, 0.75f, 0.f, 3.f);
		for (const float S : { -1.f, 1.f }) M.Loft({ { FVector(-0.2f, S * 0.16f, -R * 0.75f), FVector(-0.2f, S * R * 0.8f, -R * 0.55f), FVector(-0.2f, S * R * 0.8f, R * 0.55f), FVector(-0.2f, S * 0.16f, R * 0.75f) }, { FVector(1.3f, S * 0.02f, -R * 0.9f), FVector(1.3f, S * R * 0.95f, -R * 0.6f), FVector(1.3f, S * R * 0.95f, R * 0.6f), FVector(1.3f, S * 0.02f, R * 0.9f) } }, Bone, 0.4f, true);
		if (bBolt) Fletch(M, 3.f, 7.f, R, 0.95f, Hide * 1.6f, Hide, Hide * 1.6f, 2);
		else Fletch(M, 4.2f, 11.f, R, 1.55f, Feather, Bar, Cock);

		// The head, bound in with sinew.
		const float Tip = Length;
		const auto Bind = [&](float Span) { Wrap(M, Tip - Span, Tip + 0.5f, R + 0.06f, 0.09f, Sinew); };
		if (bBolt && !bTranq)
		{
			M.Finish = 10.f;
			M.Lathe(FVector(Tip - 2.6f, 0.f, 0.f), FVector::XAxisVector, 3.4f, { FVector(0.f, R + 0.12f, R + 0.12f), FVector(1.f, R * 0.8f, R * 0.8f) }, 8, Iron, 0.4f);
			M.Finish = 0.f;
			M.Finish = 10.f;
			Point(M, Tip + 0.6f, 4.6f, 0.72f, 4, 0.f, Steel, 0.32f, 0.9f);
			M.Finish = 0.f;
			return;
		}
		Bind(2.6f);
		if (bTranq)
		{
			// A bone needle behind a wad soaked in narcotic.
			Point(M, Tip - 0.4f, 5.4f, 0.32f, 6, 0.f, Bone, 0.4f);
			M.bProfileNormals = true;
			M.Lathe(FVector(Tip - 0.6f, 0.f, 0.f), FVector::XAxisVector, 2.6f, { FVector(0.f, 0.5f, 0.5f), FVector(0.3f, 0.86f, 0.82f), FVector(0.7f, 0.8f, 0.85f), FVector(1.f, 0.34f, 0.34f) }, 9, FLinearColor(0.14f, 0.05f, 0.17f), 0.9f, 0.f, 5.f);
			M.bProfileNormals = false;
		}
		else if (Id.StartsWith(TEXT("murkjaw"))) Point(M, Tip - 0.6f, 5.6f, 0.95f, 9, 0.5f, Bone, 0.32f);
		else if (Id.StartsWith(TEXT("gnawer")))
		{
			// An incisor: a flat chisel, orange outside.
			M.Loft({ { FVector(Tip - 0.6f, -0.7f, -0.35f), FVector(Tip - 0.6f, 0.7f, -0.35f), FVector(Tip - 0.6f, 0.7f, 0.4f), FVector(Tip - 0.6f, -0.7f, 0.4f) }, { FVector(Tip + 3.2f, -0.75f, -0.2f), FVector(Tip + 3.2f, 0.75f, -0.2f), FVector(Tip + 3.2f, 0.7f, 0.5f), FVector(Tip + 3.2f, -0.7f, 0.5f) }, { FVector(Tip + 5.f, -0.62f, 0.42f), FVector(Tip + 5.f, 0.62f, 0.42f), FVector(Tip + 5.f, 0.6f, 0.47f), FVector(Tip + 5.f, -0.6f, 0.47f) } }, FLinearColor(0.62f, 0.4f, 0.13f), 0.3f, true);
		}
		else if (Id.StartsWith(TEXT("palp")))
		{
			Point(M, Tip - 0.6f, 8.5f, 0.42f, 7, 0.f, FLinearColor(0.045f, 0.03f, 0.035f), 0.25f);
			for (int32 i = 0; i < 6; ++i)
			{
				const float A = i * 2.1f; const FVector O(0.f, FMath::Cos(A), FMath::Sin(A)), B(Tip + 1.f + i * 0.85f, 0.f, 0.f);
				M.Tri(B + O * 0.25f + FVector(0.5f, 0.f, 0.f), B + O * 0.2f - FVector(0.3f, 0.f, 0.f), B + O * 0.95f - FVector(0.9f, 0.f, 0.f), FWRToolMesh::Pack(FLinearColor(0.09f, 0.06f, 0.06f), 0.3f), FVector2D::ZeroVector, FVector2D::ZeroVector, FVector2D::ZeroVector);
				M.Tri(B + O * 0.2f - FVector(0.3f, 0.f, 0.f), B + O * 0.25f + FVector(0.5f, 0.f, 0.f), B + O * 0.95f - FVector(0.9f, 0.f, 0.f), FWRToolMesh::Pack(FLinearColor(0.09f, 0.06f, 0.06f), 0.3f), FVector2D::ZeroVector, FVector2D::ZeroVector, FVector2D::ZeroVector);
			}
		}
		else if (Id.StartsWith(TEXT("chitin"))) Point(M, Tip - 0.6f, 8.f, 0.55f, 5, 0.f, FLinearColor(0.2f, 0.085f, 0.03f), 0.22f, 0.9f);
		else if (Id.StartsWith(TEXT("shark")))
		{
			Knapped(M, Tip - 0.7f, 4.4f, 3.f, 0.6f, FLinearColor(0.68f, 0.66f, 0.6f), 0.25f, 41);
		}
		else if (Id.StartsWith(TEXT("sunglass"))) Knapped(M, Tip - 0.8f, 6.f, 2.2f, 0.75f, FLinearColor(0.62f, 0.33f, 0.05f), 0.1f, 11);
		else if (Id.StartsWith(TEXT("obsidian"))) Knapped(M, Tip - 0.8f, 6.4f, 2.1f, 0.6f, FLinearColor(0.018f, 0.018f, 0.022f), 0.08f, 17);
		else if (Id.StartsWith(TEXT("stormglass"))) Knapped(M, Tip - 0.8f, 6.8f, 1.7f, 0.8f, FLinearColor(0.42f, 0.54f, 0.62f), 0.12f, 23);
		else if (Id.StartsWith(TEXT("gale"))) Knapped(M, Tip - 0.8f, 5.8f, 1.9f, 0.6f, FLinearColor(0.2f, 0.42f, 0.44f), 0.2f, 29);
		else if (Id.StartsWith(TEXT("flint")) || Id.StartsWith(TEXT("thorned")) || Id.StartsWith(TEXT("hush")))
		{
			Knapped(M, Tip - 0.8f, 6.2f, 2.f, 0.55f, FLinearColor(0.085f, 0.07f, 0.055f), 0.28f, 31);
			if (Id.StartsWith(TEXT("thorned"))) for (int32 i = 0; i < 5; ++i)
			{
				const float A = i * 1.257f; const FVector O(0.f, FMath::Cos(A), FMath::Sin(A));
				const FVector B = FVector(Tip - 1.8f + 0.3f * i, 0.f, 0.f) + O * R;
				M.Tube({ B, B + O * 0.8f - FVector(0.5f, 0.f, 0.f), B + O * 1.25f - FVector(1.3f, 0.f, 0.f) }, 0.13f, 4, FLinearColor(0.17f, 0.055f, 0.03f), 0.45f);
			}
		}
		else Knapped(M, Tip - 0.8f, 5.6f, 2.3f, 0.95f, FLinearColor(0.2f, 0.19f, 0.175f), 0.7f, 5);
	}

	/** An eight-sided section of the crossbow's stock at X: width, from Bottom to Top, its corners eased. */
	TArray<FVector> Stock(float X, float W, float Bottom, float Top, float Ease = 0.28f)
	{
		const float H = W * 0.5f, EY = H * Ease, EZ = (Top - Bottom) * Ease * 0.5f;
		return { FVector(X, H, Bottom + EZ), FVector(X, H, Top - EZ), FVector(X, H - EY, Top), FVector(X, -H + EY, Top), FVector(X, -H, Top - EZ), FVector(X, -H, Bottom + EZ), FVector(X, -H + EY, Bottom), FVector(X, H - EY, Bottom) };
	}

	void Crossbow(FWRToolMesh& M, bool bSpanned)
	{
		// The grip in the fist runs up Z into the tiller, whose top (the bolt's groove) is 11.5 cm over it.
		const float Top = 11.5f;
		M.Loft({ Stock(-37.f, 3.4f, -1.5f, 9.4f), Stock(-35.5f, 3.9f, -2.2f, 10.2f), Stock(-24.f, 3.7f, 1.8f, 10.6f), Stock(-13.f, 3.5f, 4.6f, 10.4f), Stock(-5.f, 3.9f, 4.6f, Top - 0.4f), Stock(4.f, 4.6f, 4.8f, Top), Stock(22.f, 4.5f, 5.4f, Top), Stock(40.f, 4.2f, 6.6f, Top), Stock(47.f, 3.8f, 7.2f, Top - 0.2f) }, Walnut, 0.78f, true);
		// The grip, raked back, wrapped in hide.
		{
			TArray<TArray<FVector>> Rings;
			for (const FVector& G : { FVector(-5.4f, 0.f, 0.86f), FVector(-4.8f, 0.f, 1.f), FVector(-1.f, 0.f, 0.96f), FVector(3.f, 0.f, 0.98f), FVector(6.5f, 0.f, 1.15f) })
			{
				TArray<FVector> Ring;
				for (int32 s = 0; s < 10; ++s) { const float A = 2.f * PI * s / 10; Ring.Add(FVector(G.X * 0.22f - 0.6f + FMath::Cos(A) * 2.1f * G.Z, FMath::Sin(A) * 1.65f * G.Z, G.X)); }
				Rings.Add(Ring);
			}
			M.Loft(Rings, Hide, 0.8f, true);
		}
		// Plates of bone let into the top either side of the groove; the groove itself, dark.
		for (const float S : { -1.f, 1.f }) M.Loft({ { FVector(9.f, S * 0.55f, Top - 0.1f), FVector(9.f, S * 1.5f, Top - 0.1f), FVector(9.f, S * 1.5f, Top + 0.16f), FVector(9.f, S * 0.55f, Top + 0.16f) }, { FVector(44.f, S * 0.55f, Top - 0.2f), FVector(44.f, S * 1.5f, Top - 0.2f), FVector(44.f, S * 1.5f, Top + 0.1f), FVector(44.f, S * 0.55f, Top + 0.1f) } }, Bone * 0.7f, 0.6f, true);
		M.Loft({ { FVector(7.f, -0.55f, Top - 0.1f), FVector(7.f, 0.55f, Top - 0.1f), FVector(7.f, 0.55f, Top + 0.05f), FVector(7.f, -0.55f, Top + 0.05f) }, { FVector(46.f, -0.55f, Top - 0.2f), FVector(46.f, 0.55f, Top - 0.2f), FVector(46.f, 0.55f, Top), FVector(46.f, -0.55f, Top) } }, FLinearColor(0.03f, 0.018f, 0.01f), 0.6f, true);
		// The nut that holds the string, and the long iron tickler under the stock.
		M.Lathe(FVector(5.f, -1.3f, Top - 0.5f), FVector::YAxisVector, 2.6f, { FVector(0.f, 1.55f, 1.55f), FVector(1.f, 1.55f, 1.55f) }, 14, Bone * 0.8f, 0.5f);
		M.Finish = 10.f;
		M.Tube({ FVector(4.f, 0.f, 5.4f), FVector(3.6f, 0.f, 3.6f), FVector(1.f + 2.8f, 0.f, 1.8f), FVector(4.6f, 0.f, 0.2f), FVector(5.6f, 0.f, -0.8f) }, 0.32f, 6, Iron, 0.4f);
		M.Finish = 0.f;
		M.Finish = 10.f;
		M.Tube({ FVector(9.f, 0.f, 5.2f), FVector(9.4f, 0.f, 2.f), FVector(8.6f, 0.f, -1.2f), FVector(5.4f, 0.f, -2.6f), FVector(1.8f, 0.f, -2.f) }, 0.24f, 6, Iron, 0.4f);
		M.Finish = 0.f;
		// Iron straps, pins.
		M.Finish = 10.f;
		for (const float X : { 3.f, 7.4f }) for (const float S : { -1.f, 1.f }) M.Lathe(FVector(X, S * 2.2f, 8.4f), FVector(0.f, S, 0.f), 0.35f, { FVector(0.f, 0.5f, 0.5f), FVector(1.f, 0.4f, 0.4f) }, 8, Iron, 0.35f);
		M.Finish = 0.f;
		M.Finish = 10.f;
		M.Loft({ Stock(37.f, 4.6f, 6.1f, Top + 0.12f, 0.24f), Stock(39.f, 4.55f, 6.2f, Top + 0.12f, 0.24f) }, Iron, 0.42f, true);
		M.Finish = 0.f;

		// The steel prod across the front, bent back more when it's spanned, bound in with cord.
		const float Px = 43.f, Pz = 8.6f, Span = 31.f, Back = bSpanned ? 11.f : 5.f;
		const auto Limb = [&](float T) { return FVector(Px - Back * T * T, Span * T, Pz + 0.6f * T * T); };
		TArray<TArray<FVector>> Prod;
		for (int32 i = -12; i <= 12; ++i)
		{
			const float T = i / 12.f, K = 1.f - 0.45f * FMath::Abs(T);
			const FVector C = Limb(FMath::Abs(T)) * FVector(1.f, T < 0.f ? -1.f : 1.f, 1.f), Along = FVector(-2.f * Back * T / Span, 1.f, 0.f).GetSafeNormal(), Fore(Along.Y, -Along.X, 0.f);
			const float H = 1.45f * K, D = 0.55f * K;
			Prod.Add({ C + Fore * D - FVector(0, 0, H), C + Fore * D + FVector(0, 0, H), C - Fore * D + FVector(0, 0, H * 0.8f), C - Fore * D - FVector(0, 0, H * 0.8f) });
		}
		M.Finish = 10.f;
		M.Loft(Prod, Steel, 0.3f, true);
		M.Finish = 0.f;
		for (const float S : { -1.f, 1.f }) for (int32 k = 0; k < 4; ++k)
		{
			const float O = k * 0.62f;
			M.Tube({ FVector(Px + 1.2f, S * (2.4f + O), Pz - 1.6f), FVector(Px + 1.3f, S * (2.4f + O), Pz + 1.6f), FVector(Px - 2.4f, S * (1.5f + O * 0.3f), Pz + 2.5f), FVector(Px - 6.f - O, S * 2.2f, Pz + 1.f), FVector(Px - 6.f - O, S * 2.2f, Pz - 1.f), FVector(Px - 2.4f, S * (1.5f + O * 0.3f), Pz - 2.2f) }, 0.28f, 5, Sinew * 0.8f, 0.8f, true);
		}
		// The stirrup you stand on to span it.
		{
			TArray<FVector> P;
			for (int32 i = 0; i <= 12; ++i) { const float A = PI * (float(i) / 12.f - 0.5f); P.Add(FVector(47.f + FMath::Cos(A) * 9.f, FMath::Sin(A) * 4.f, Pz)); }
			M.Finish = 10.f;
			M.Tube(P, 0.42f, 7, Iron, 0.4f, true);
			M.Finish = 0.f;
		}
		// The string.
		const FVector Tip = Limb(0.97f);
		const FLinearColor Cord(0.42f, 0.36f, 0.25f);
		if (bSpanned) M.Tube({ Tip, FVector(6.6f, 1.2f, Top + 0.55f), FVector(6.3f, 0.f, Top + 0.6f), FVector(6.6f, -1.2f, Top + 0.55f), Tip * FVector(1.f, -1.f, 1.f) }, 0.2f, 6, Cord, 0.7f);
		else M.Tube({ Tip, FVector(Tip.X - 1.f, 8.f, Top + 0.3f), FVector(Tip.X - 1.4f, 0.f, Top + 0.45f), FVector(Tip.X - 1.f, -8.f, Top + 0.3f), Tip * FVector(1.f, -1.f, 1.f) }, 0.2f, 6, Cord, 0.7f);
		for (const float S : { -1.f, 1.f }) M.Lathe(Tip * FVector(1.f, S, 1.f) - FVector(0.f, S * 0.6f, 0.f), FVector(0.f, S, 0.f), 1.2f, { FVector(0.f, 0.5f, 0.85f), FVector(0.5f, 0.6f, 0.9f), FVector(1.f, 0.45f, 0.75f) }, 7, Cord * 0.8f, 0.8f);
		if (bSpanned)
		{
			// A bolt in the groove.
			FWRToolMesh B;
			Arrow(B, TEXT("crossbow_bolt"));
			const int32 First = M.Verts.Num();
			for (const FVector& V : B.Verts) M.Verts.Add(V + FVector(7.6f, 0.f, Top + 0.62f));
			for (const int32 I : B.Tris) M.Tris.Add(First + I);
			M.Normals.Append(B.Normals); M.UVs.Append(B.UVs); M.Colors.Append(B.Colors);
		}
	}

	void Blowgun(FWRToolMesh& M)
	{
		// A cane 130 cm long, its joints ringed, a gourd mouthpiece, the grips wrapped.
		const FLinearColor Cane(0.4f, 0.29f, 0.13f);
		TArray<FVector> P;
		for (int32 i = 0; i <= 52; ++i) { const float T = i / 52.f, Joint = FMath::Abs(FMath::Frac(T * 6.5f) - 0.5f) < 0.035f ? 1.16f : 1.f; P.Add(FVector(T, 1.25f * Joint * (1.f - 0.12f * T), 1.25f * Joint * (1.f - 0.12f * T))); }
		M.Lathe(FVector(-16.f, 0.f, 0.f), FVector::XAxisVector, 130.f, P, 12, Cane, 0.62f, 0.4f, 2.f);
		M.bProfileNormals = true;
		M.Lathe(FVector(-19.5f, 0.f, 0.f), FVector::XAxisVector, 5.5f, { FVector(0.f, 2.f, 2.f), FVector(0.2f, 2.15f, 2.15f), FVector(0.65f, 1.6f, 1.6f), FVector(1.f, 1.4f, 1.4f) }, 14, Walnut, 0.35f);
		M.bProfileNormals = false;
		Wrap(M, -5.f, 6.f, 1.4f, 0.22f, Hide);
		Wrap(M, 24.f, 34.f, 1.36f, 0.22f, Hide);
		Wrap(M, 111.f, 113.2f, 1.2f, 0.18f, Sinew);
	}

	void ThrowingSpear(FWRToolMesh& M, bool bHarpoon)
	{
		const float Back = 78.f, Long = 166.f;
		M.Lathe(FVector(-Back, 0.f, 0.f), FVector::XAxisVector, Long, { FVector(0.f, 0.8f, 0.8f), FVector(0.45f, 1.3f, 1.3f), FVector(1.f, 1.1f, 1.1f) }, 10, bHarpoon ? Ash * 0.7f : Ash * 0.85f, 0.75f, 0.35f, 4.f);
		Wrap(M, -7.f, 8.f, 1.42f, 0.24f, Hide);
		const float Tip = Long - Back;
		if (bHarpoon)
		{
			M.Finish = 10.f;
			M.Lathe(FVector(Tip - 7.f, 0.f, 0.f), FVector::XAxisVector, 9.f, { FVector(0.f, 1.5f, 1.5f), FVector(1.f, 0.9f, 0.9f) }, 9, Iron, 0.4f);
			M.Finish = 0.f;
			M.Finish = 10.f;
			M.Lathe(FVector(Tip + 1.f, 0.f, 0.f), FVector::XAxisVector, 26.f, { FVector(0.f, 0.6f, 0.6f), FVector(1.f, 0.5f, 0.5f) }, 8, Iron, 0.38f);
			M.Finish = 0.f;
			M.Finish = 10.f;
			Point(M, Tip + 26.f, 8.f, 1.f, 4, 0.f, Steel, 0.3f, 0.9f);
			M.Finish = 0.f;
			M.Finish = 10.f;
			for (const float S : { -1.f, 1.f }) M.Loft({ { FVector(Tip + 29.f, S * 0.6f, -0.35f), FVector(Tip + 31.f, S * 0.5f, -0.35f), FVector(Tip + 31.f, S * 0.5f, 0.35f), FVector(Tip + 29.f, S * 0.6f, 0.35f) }, { FVector(Tip + 21.f, S * 3.3f, -0.06f), FVector(Tip + 22.f, S * 3.5f, -0.06f), FVector(Tip + 22.f, S * 3.5f, 0.06f), FVector(Tip + 21.f, S * 3.3f, 0.06f) } }, Steel, 0.32f, true);
			M.Finish = 0.f;
			// The line, made fast behind the socket and wound along the shaft.
			Wrap(M, 40.f, 58.f, 1.55f, 0.42f, Sinew * 0.85f);
			M.Tube({ FVector(58.f, 1.4f, 0.f), FVector(70.f, 1.9f, -1.f), FVector(Tip - 5.f, 1.5f, -0.4f) }, 0.4f, 6, Sinew * 0.85f, 0.8f);
			return;
		}
		Wrap(M, Tip - 7.f, Tip + 0.5f, 1.22f, 0.17f, Sinew);
		Knapped(M, Tip - 2.f, 15.f, 4.6f, 1.2f, FLinearColor(0.1f, 0.085f, 0.07f), 0.3f, 37);
	}
}

UStaticMesh* WRRangedMesh::Find(const FString& Path)
{
	using namespace WRRangedMeshDetail;
	if (Path.IsEmpty()) return nullptr;
	if (!IsMade(Path)) return Path.StartsWith(TEXT("code:")) ? nullptr : LoadObject<UStaticMesh>(nullptr, *Path);
	static TMap<FString, UStaticMesh*> Kept;   // (rooted: a handful of small meshes)
	if (UStaticMesh** Had = Kept.Find(Path)) return *Had;
	const FString What = Path.RightChop(5);
	FWRToolMesh M;
	if (What.StartsWith(TEXT("arrow:"))) Arrow(M, What.RightChop(6));
	else if (What == TEXT("crossbow")) Crossbow(M, true);
	else if (What == TEXT("crossbow_loosed")) Crossbow(M, false);
	else if (What == TEXT("blowgun")) Blowgun(M);
	else if (What == TEXT("throwing_spear")) ThrowingSpear(M, false);
	else if (What == TEXT("harpoon")) ThrowingSpear(M, true);
	UStaticMesh* Mesh = M.ToStaticMesh(GetTransientPackage(), WRWeaponMesh::Material());
	if (Mesh) Mesh->AddToRoot();
	Kept.Add(Path, Mesh);
	return Mesh;
}
