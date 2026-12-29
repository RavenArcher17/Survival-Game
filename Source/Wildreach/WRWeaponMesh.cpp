// The melee weapons and the shield (WRWeaponMesh.h). References: Bronze Age leaf swords (Naue II), Viking and arming
// swords, seaxes, winged boar spears, bearded axes, war mauls and war scythes, viking round shields.
#include "WRWeaponMesh.h"
#include "WRToolMesh.h"
#include "WRRangedMesh.h"
#include "WRInventory.h"
#include "WRResourceNode.h"
#include "Wildreach.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/Package.h"

namespace WRWeaponMeshDetail
{
	// How a part takes the light, carried in its UVs' V (FWRToolMesh::Finish; read by M_HeldWeapon).
	constexpr float Plain = 0.f, Metal = 10.f, Glow = 20.f;

	const FLinearColor Ash(0.33f, 0.215f, 0.11f), Oak(0.2f, 0.115f, 0.05f), Walnut(0.12f, 0.062f, 0.03f), Yew(0.035f, 0.024f, 0.018f), Leather(0.13f, 0.066f, 0.034f), DarkLeather(0.05f, 0.03f, 0.022f),
		Rawhide(0.5f, 0.39f, 0.23f), Cord(0.4f, 0.31f, 0.18f), Bone(0.62f, 0.54f, 0.38f), Heartwood(0.045f, 0.02f, 0.012f);

	float Rand(int32 A, int32 B)
	{
		uint32 H = uint32(A) * 374761393u + uint32(B) * 668265263u + 2246822519u;
		H = (H ^ (H >> 13)) * 1274126177u;
		return float((H ^ (H >> 16)) % 10007u) / 10006.f;
	}

	/** A metal as it is worked: its flats, its ground edge, its hollows and black scale, the fittings made to go with it. */
	struct FMetal { int32 Tier; FLinearColor Body, Edge, Dark, Fit; float Rough, EdgeRough; };
	FMetal MetalOf(FName Name)
	{
		if (Name == TEXT("bronze")) return { 1, FLinearColor(0.6f, 0.41f, 0.17f), FLinearColor(0.86f, 0.66f, 0.34f), FLinearColor(0.24f, 0.15f, 0.06f), FLinearColor(0.5f, 0.33f, 0.13f), 0.34f, 0.2f };
		if (Name == TEXT("iron")) return { 2, FLinearColor(0.27f, 0.265f, 0.26f), FLinearColor(0.6f, 0.6f, 0.6f), FLinearColor(0.1f, 0.097f, 0.095f), FLinearColor(0.17f, 0.165f, 0.16f), 0.46f, 0.26f };
		if (Name == TEXT("steel")) return { 3, FLinearColor(0.5f, 0.51f, 0.53f), FLinearColor(0.8f, 0.81f, 0.83f), FLinearColor(0.2f, 0.205f, 0.215f), FLinearColor(0.36f, 0.36f, 0.37f), 0.27f, 0.15f };
		if (Name == TEXT("starsteel")) return { 4, FLinearColor(0.095f, 0.105f, 0.145f), FLinearColor(0.48f, 0.54f, 0.66f), FLinearColor(0.03f, 0.034f, 0.05f), FLinearColor(0.5f, 0.47f, 0.4f), 0.24f, 0.12f };
		if (Name == TEXT("silver")) return { 3, FLinearColor(0.66f, 0.64f, 0.59f), FLinearColor(0.92f, 0.91f, 0.87f), FLinearColor(0.2f, 0.19f, 0.17f), FLinearColor(0.5f, 0.48f, 0.44f), 0.28f, 0.16f };
		return { 0, FLinearColor(0.62f, 0.25f, 0.11f), FLinearColor(0.88f, 0.48f, 0.29f), FLinearColor(0.2f, 0.09f, 0.045f), FLinearColor(0.5f, 0.22f, 0.11f), 0.38f, 0.22f };
	}

	/** Four corners seen from Out. */
	void Quad(FWRToolMesh& M, const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector& Out, const FLinearColor& Colour, float Rough, const FVector2D& UA, const FVector2D& UB, const FVector2D& UC, const FVector2D& UD)
	{
		const FColor Col = FWRToolMesh::Pack(Colour, Rough);
		const auto Face = [&](const FVector& P, const FVector& Q, const FVector& R, const FVector2D& U, const FVector2D& V, const FVector2D& W)
		{
			const FVector N = FVector::CrossProduct(Q - P, R - P);
			if (N.SizeSquared() < 1e-10) return;
			if ((N | Out) >= 0.) M.Tri(P, Q, R, Col, U, V, W); else M.Tri(P, R, Q, Col, U, W, V);
		};
		Face(A, B, C, UA, UB, UC);
		Face(A, C, D, UA, UC, UD);
	}

	/** A skin over cross-section rings (each the same count, going round): flat faces, or rounded ones (bSmooth). */
	void Skin(FWRToolMesh& M, const TArray<TArray<FVector>>& Rings, const FLinearColor& Colour, float Rough, bool bSmooth = false, bool bCaps = true, float Mottle = 0.f)
	{
		const int32 N = Rings.Num() ? Rings[0].Num() : 0;
		if (Rings.Num() < 2 || N < 3) return;
		TArray<FVector> Mid;
		for (const TArray<FVector>& R : Rings) { FVector C = FVector::ZeroVector; for (const FVector& P : R) C += P; Mid.Add(C / N); }
		double Along = 0.;
		for (int32 r = 0; r + 1 < Rings.Num(); ++r)
		{
			const double Next = Along + FVector::Dist(Mid[r], Mid[r + 1]);
			for (int32 s = 0; s < N; ++s)
			{
				const int32 s1 = (s + 1) % N;
				const FVector &A = Rings[r][s], &B = Rings[r][s1], &C = Rings[r + 1][s1], &D = Rings[r + 1][s];
				const FVector2D UA(Along / 12., s / double(N)), UB(Along / 12., (s + 1) / double(N)), UC(Next / 12., (s + 1) / double(N)), UD(Next / 12., s / double(N));
				const FVector Out = (A + B + C + D) * 0.25 - (Mid[r] + Mid[r + 1]) * 0.5;
				const int32 First = M.Normals.Num();
				Quad(M, A, B, C, D, Out, Colour * (1.f + Mottle * (Rand(r * 31 + 7, s) - 0.5f)), Rough, UA, UB, UC, UD);
				if (bSmooth) for (int32 i = First; i < M.Normals.Num(); ++i)
				{
					const FVector& P = M.Verts[i];
					const int32 Ring = FMath::Min(FVector::DistSquared(P, A), FVector::DistSquared(P, B)) < FMath::Min(FVector::DistSquared(P, C), FVector::DistSquared(P, D)) ? r : r + 1;
					// round the ring, leaning with the way it widens or narrows
					const FVector Round = (P - Mid[Ring]).GetSafeNormal();
					const FVector Axis = (Mid[FMath::Min(Ring + 1, Rings.Num() - 1)] - Mid[FMath::Max(Ring - 1, 0)]).GetSafeNormal();
					M.Normals[i] = (Round + Axis * (M.Normals[i] | Axis)).GetSafeNormal();
				}
			}
			Along = Next;
		}
		if (!bCaps) return;
		for (int32 e = 0; e < 2; ++e)
		{
			const TArray<FVector>& R = e ? Rings.Last() : Rings[0];
			const FVector C = e ? Mid.Last() : Mid[0], Out = e ? Mid.Last() - Mid[Mid.Num() - 2] : Mid[0] - Mid[1];
			for (int32 s = 0; s < N; ++s) Quad(M, C, C, R[s], R[(s + 1) % N], Out, Colour, Rough, FVector2D(0.5, 0.5), FVector2D(0.5, 0.5), FVector2D(0.6, 0.4), FVector2D(0.6, 0.6));
		}
	}

	/** Everything in Part, turned and moved, into M. */
	void Append(FWRToolMesh& M, const FWRToolMesh& Part, const FTransform& T)
	{
		const int32 Base = M.Verts.Num();
		for (const FVector& V : Part.Verts) M.Verts.Add(T.TransformPosition(V));
		for (const FVector& N : Part.Normals) M.Normals.Add(T.TransformVectorNoScale(N));
		M.UVs.Append(Part.UVs);
		M.Colors.Append(Part.Colors);
		for (const int32 I : Part.Tris) M.Tris.Add(Base + I);
	}

	void Ball(FWRToolMesh& M, const FVector& At, const FVector& R, const FLinearColor& Colour, float Rough, int32 Sides = 12)
	{
		TArray<FVector> P;
		for (int32 i = 0; i <= 8; ++i) { const float A = PI * i / 8.f, S = FMath::Max(0.03f, FMath::Sin(A)); P.Add(FVector(0.5f - 0.5f * FMath::Cos(A), S * R.Y, S * R.Z)); }
		const bool bWas = M.bProfileNormals;
		M.bProfileNormals = true;
		M.Lathe(At - FVector(R.X, 0., 0.), FVector::XAxisVector, R.X * 2., P, Sides, Colour, Rough, 0.f, 0.f, false);
		M.bProfileNormals = bWas;
	}

	/** An oval turned part along X from From to To: (share along, half height across Y, half thickness across Z). */
	void Turned(FWRToolMesh& M, float From, float To, const TArray<FVector>& Profile, const FLinearColor& Colour, float Rough, int32 Sides = 14, float Seed = 0.f, float Bend = 0.f)
	{
		const bool bWas = M.bProfileNormals;
		M.bProfileNormals = true;
		M.Lathe(FVector(From, 0.f, 0.f), FVector::XAxisVector, To - From, Profile, Sides, Colour, Rough, Bend, Seed);
		M.bProfileNormals = bWas;
	}

	/** Cord or thong wound round an oval handle, Gap apart (0: turn against turn). */
	void Wind(FWRToolMesh& M, float From, float To, float RY, float RZ, float Thick, const FLinearColor& Colour, float Rough = 0.8f, float Gap = 0.f, float Way = 1.f, const FVector& Mid = FVector::ZeroVector)
	{
		const float Pitch = Thick * 1.85f + Gap, Turns = FMath::Max(1.f, (To - From) / Pitch);
		const int32 N = FMath::CeilToInt(Turns * 12.f);
		TArray<FVector> P;
		for (int32 i = 0; i <= N; ++i)
		{
			const float T = float(i) / N, A = T * Turns * 2.f * PI * Way;
			P.Add(Mid + FVector(FMath::Lerp(From, To, T), FMath::Cos(A) * RY, FMath::Sin(A) * RZ));
		}
		M.Tube(P, Thick, 5, Colour, Rough);
	}

	/** One band round an oval handle. */
	void Ring(FWRToolMesh& M, float X, float RY, float RZ, float Thick, const FLinearColor& Colour, float Rough)
	{
		TArray<FVector> P;
		for (int32 i = 0; i < 18; ++i) { const float A = 2.f * PI * i / 18.f; P.Add(FVector(X, FMath::Cos(A) * RY, FMath::Sin(A) * RZ)); }
		M.Tube(P, Thick, 6, Colour, Rough, true);
	}

	/** A bar across the weapon along Y: stations (y, half depth along X, half thickness along Z, X). Corners eased by Ease. */
	void Bar(FWRToolMesh& M, const TArray<FVector4>& Stations, float Ease, const FLinearColor& Colour, float Rough)
	{
		TArray<TArray<FVector>> Rings;
		for (const FVector4& S : Stations)
		{
			const double D = S.Y, T = S.Z, E = Ease * FMath::Min(D, T);
			Rings.Add({ FVector(S.W + D, S.X, T - E), FVector(S.W + D - E, S.X, T), FVector(S.W - D + E, S.X, T), FVector(S.W - D, S.X, T - E), FVector(S.W - D, S.X, -T + E), FVector(S.W - D + E, S.X, -T), FVector(S.W + D - E, S.X, -T), FVector(S.W + D, S.X, -T + E) });
		}
		Skin(M, Rings, Colour, Rough);
	}

	/** A prism of crystal from At along Dir, coming to a point. */
	void Shard(FWRToolMesh& M, const FVector& At, const FVector& Dir, float Length, float R, const FLinearColor& Colour, float Rough, int32 Sides = 6, float Tip = 0.32f)
	{
		const FVector D = Dir.GetSafeNormal(), U = FVector::CrossProduct(D, FMath::Abs(D.Z) > 0.9 ? FVector::XAxisVector : FVector::ZAxisVector).GetSafeNormal(), V = FVector::CrossProduct(D, U);
		TArray<TArray<FVector>> Rings;
		for (const FVector2D& K : { FVector2D(0., 0.8), FVector2D(1. - Tip, 1.), FVector2D(1., 0.04) })
		{
			TArray<FVector> Round;
			for (int32 s = 0; s < Sides; ++s) { const float A = 2.f * PI * (s + 0.3f) / Sides; Round.Add(At + D * (K.X * Length) + (U * FMath::Cos(A) + V * FMath::Sin(A)) * (R * K.Y * (0.85f + 0.3f * Rand(s, 3)))); }
			Rings.Add(Round);
		}
		Skin(M, Rings, Colour, Rough, false, true, 0.5f);
	}

	/** A forged blade. */
	struct FBlade
	{
		float From = 6.f, Length = 86.f, Width = 5.f, Thick = 0.8f;
		TFunction<float(float)> Shape;          // the width's share at t (0 the hilt, 1 the point)
		TFunction<float(float)> Curve;          // how far its middle has swung toward the edge (+Y) by t
		float Bevel = 0.68f;                    // where the ground edge begins, a share of the half width
		float Fuller = 0.42f, FullerEnd = 0.8f, Floor = 0.42f;   // the groove: half its width, how far it runs, its floor's thickness left (over 1: a rib)
		bool bBack = false;                     // one edge: the other side is a thick back
		float Nicks = 0.012f;
		int32 Rings = 30;
		bool bInlay = false; FLinearColor Inlay = FLinearColor::White; float InlayFinish = Glow;
	};
	void Blade(FWRToolMesh& M, const FBlade& B, const FMetal& Of, float Finish = Metal)
	{
		const int32 N = B.Rings;
		TArray<TArray<FVector>> Row;   // the upper face's points, edge to edge (or edge to back)
		for (int32 k = 0; k <= N; ++k)
		{
			// (closer rings toward the point)
			const float T = 1.f - FMath::Pow(1.f - float(k) / N, 1.35f);
			const float Share = FMath::Max(0.004f, B.Shape ? B.Shape(T) : 1.f), Y0 = B.Curve ? B.Curve(T) : 0.f, X = B.From + T * B.Length;
			const float W = B.Width * 0.5f * Share, Th = B.Thick * 0.5f * FMath::Clamp(FMath::Lerp(1.f, 0.62f, T) * FMath::Min(1.f, Share * 1.6f), 0.03f, 1.f);
			const float E = W * (1.f - B.Nicks * 2.f * Rand(k, 11)), E2 = W * (1.f - B.Nicks * 2.f * Rand(k, 23));
			const float Fade = B.Floor > 1.f ? 1.f : FMath::SmoothStep(B.FullerEnd - 0.05f, B.FullerEnd, T), FloorZ = Th * FMath::Lerp(B.Floor, 1.f, Fade), F = W * B.Fuller;
			if (B.bBack) Row.Add({ FVector(X, Y0 + E, 0.f), FVector(X, Y0 + W * (2.f * B.Bevel - 1.f), Th * 0.66f), FVector(X, Y0 - W * 0.42f, Th * 0.94f), FVector(X, Y0 - W * 0.55f, FloorZ), FVector(X, Y0 - W * 0.78f, FloorZ), FVector(X, Y0 - W * 0.88f, Th), FVector(X, Y0 - W, Th * 0.9f) });
			else Row.Add({ FVector(X, Y0 + E, 0.f), FVector(X, Y0 + W * B.Bevel, Th * 0.6f), FVector(X, Y0 + F, Th), FVector(X, Y0 + F * (B.Floor > 1.f ? 0.12f : 0.62f), FloorZ), FVector(X, Y0 - F * (B.Floor > 1.f ? 0.12f : 0.62f), FloorZ), FVector(X, Y0 - F, Th), FVector(X, Y0 - W * B.Bevel, Th * 0.6f), FVector(X, Y0 - E2, 0.f) });
		}
		const int32 S = Row[0].Num();
		const float Was = M.Finish;
		for (int32 k = 0; k < N; ++k) for (const double Side : { 1., -1. }) for (int32 s = 0; s + 1 < S; ++s)
		{
			const FVector Flip(1., 1., Side);
			const bool bEdge = s == 0 || (!B.bBack && s == S - 2), bFloor = s == 3, bLip = s == 2 || (!B.bBack && s == 4) || (B.bBack && s == 4);
			const float Worn = 1.f + 0.1f * (Rand(k * 7 + s, 5) - 0.5f);
			FLinearColor C = (bEdge ? Of.Edge : bFloor && B.Floor < 1.f ? FMath::Lerp(Of.Dark, Of.Body, 0.45f) : bLip && B.Floor < 1.f ? Of.Body * 0.82f : Of.Body) * Worn;
			float Rough = bEdge ? Of.EdgeRough : bFloor && B.Floor < 1.f ? Of.Rough + 0.14f : Of.Rough;
			M.Finish = Finish;
			if (B.bInlay && bFloor && B.From + 0.f < Row[k][0].X && k < N * 3 / 4) { C = B.Inlay; M.Finish = B.InlayFinish; Rough = 0.3f; }
			const FVector &P = Row[k][s], &Q = Row[k][s + 1], &R = Row[k + 1][s + 1], &T = Row[k + 1][s];
			const auto Uv = [](const FVector& At) { return FVector2D(At.X / 12., At.Y / 8. + 0.5); };
			Quad(M, P * Flip, Q * Flip, R * Flip, T * Flip, FVector(0., 0., Side), C, Rough, Uv(P), Uv(Q), Uv(R), Uv(T));
		}
		M.Finish = Finish;
		if (B.bBack) for (int32 k = 0; k < N; ++k)
		{
			const FVector P = Row[k].Last(), Q = Row[k + 1].Last(), Down(1., 1., -1.);
			Quad(M, P, Q, Q * Down, P * Down, FVector(0., -1., 0.), Of.Dark * 1.3f, Of.Rough + 0.1f, FVector2D(P.X / 12., 0.4), FVector2D(Q.X / 12., 0.4), FVector2D(Q.X / 12., 0.5), FVector2D(P.X / 12., 0.5));
		}
		for (int32 s = 0; s + 1 < S; ++s) Quad(M, Row[0][s], Row[0][s + 1], Row[0][s + 1] * FVector(1., 1., -1.), Row[0][s] * FVector(1., 1., -1.), FVector(-1., 0., 0.), Of.Dark, Of.Rough + 0.2f, FVector2D(0., 0.), FVector2D(0., 0.1), FVector2D(0.1, 0.1), FVector2D(0.1, 0.));
		M.Finish = Was;
	}

	/** A rivet's head on the flat, both faces. */
	void Rivet(FWRToolMesh& M, float X, float Y, float Z, float R, const FLinearColor& Colour, float Rough)
	{
		const float Was = M.Finish; M.Finish = Metal;
		for (const float S : { 1.f, -1.f }) Ball(M, FVector(X, Y, S * Z), FVector(R, R, R * 0.6f), Colour, Rough, 8);
		M.Finish = Was;
	}

	/** A handle in the fist: its core, its winding, the bands that stop it. */
	void Grip(FWRToolMesh& M, float From, float To, float RY, float RZ, const FLinearColor& Hide, bool bRisers, const FLinearColor& Band)
	{
		M.Finish = Plain;
		Turned(M, From, To, { FVector(0.f, RY * 0.94f, RZ * 0.94f), FVector(0.45f, RY, RZ), FVector(1.f, RY * 0.9f, RZ * 0.9f) }, Hide * 0.8f, 0.85f, 14, 3.f);
		Wind(M, From + 0.2f, To - 0.2f, RY * 0.99f, RZ * 0.99f, 0.2f, Hide, 0.72f, 0.02f);
		if (bRisers) for (const float T : { 0.02f, 0.5f, 0.98f }) { M.Finish = T == 0.5f ? Plain : Metal; Ring(M, FMath::Lerp(From, To, T), RY + 0.16f, RZ + 0.16f, 0.24f, T == 0.5f ? Hide * 0.7f : Band, 0.4f); }
		M.Finish = Plain;
	}

	/** A sword, a dagger, a greatsword: one hilt and blade for each metal's age. */
	void Hilted(FWRToolMesh& M, const FMetal& Of, float Back, float Front, float Length, float Width, float K, bool bGreat)
	{
		const float GuardX = Front + 0.7f;
		FBlade B;
		B.From = GuardX + 0.4f; B.Length = Length; B.Width = Width; B.Thick = 0.62f + 0.28f * K;
		if (Of.Tier == 0)
		{
			// Copper: cast in a leaf, broad below the point where the weight does the work; two slips of wood riveted on for a grip.
			B.From = Front - 0.6f; B.Length = Length * 0.94f; B.Width = Width * 1.06f; B.Fuller = 0.2f; B.Floor = 1.22f; B.Nicks = 0.03f; B.Bevel = 0.74f;
			B.Shape = [](float T) { const float Leaf = 0.74f + 0.3f * FMath::Sin(PI * FMath::Clamp((T - 0.1f) / 0.86f, 0.f, 1.f)); const float Heel = 0.34f * FMath::Clamp(1.f - T / 0.07f, 0.f, 1.f); return (Leaf + Heel) * (T < 0.72f ? 1.f : FMath::Pow(FMath::Max(0.f, 1.f - (T - 0.72f) / 0.28f), 0.62f)); };
			Blade(M, B, Of);
			M.Finish = Plain;
			Turned(M, Back, Front + 0.8f * K, { FVector(0.f, 1.5f * K, 1.05f * K), FVector(0.1f, 1.6f * K, 1.15f * K), FVector(0.45f, 1.45f * K, 1.1f * K), FVector(0.85f, 1.55f * K, 1.1f * K), FVector(1.f, 2.3f * K, 0.9f * K) }, Oak, 0.62f, 14, 5.f);
			Wind(M, Back + 2.2f * K, Front - 2.4f * K, 1.54f * K, 1.18f * K, 0.22f, Leather, 0.8f, 0.03f);
			for (const float X : { Back + 1.1f * K, Front - 1.f * K }) Rivet(M, X, 0.f, 1.1f * K, 0.34f * K, Of.Fit * 1.3f, 0.35f);
			M.Finish = Metal;
			Turned(M, Back - 1.9f * K, Back + 0.1f, { FVector(0.f, 1.f * K, 0.8f * K), FVector(0.3f, 2.1f * K, 1.6f * K), FVector(0.75f, 2.2f * K, 1.65f * K), FVector(1.f, 1.6f * K, 1.2f * K) }, Of.Fit, 0.45f);
			M.Finish = Plain;
			return;
		}
		if (Of.Tier == 1)
		{
			// Bronze: one casting, hilt and all; a rib down the leaf, drooping shoulders, a fishtail at the end.
			B.Fuller = 0.3f; B.Floor = 1.45f; B.Nicks = 0.015f; B.Bevel = 0.78f; B.Width = Width * 1.04f; B.Length = Length * 0.97f;
			B.Shape = [](float T) { const float Leaf = 0.7f + 0.32f * FMath::SmoothStep(0.12f, 0.6f, T); return Leaf * (1.f - 0.18f * FMath::Exp(-FMath::Square((T - 0.09f) / 0.05f))) * (T < 0.74f ? 1.f : FMath::Pow(FMath::Max(0.f, 1.f - (T - 0.74f) / 0.26f), 0.66f)); };
			Blade(M, B, Of);
			M.Finish = Metal;
			Bar(M, { FVector4(-3.6 * K, 0.35 * K, 0.45 * K, GuardX - 1.7 * K), FVector4(-2.9 * K, 0.9 * K, 0.8 * K, GuardX - 1.1 * K), FVector4(-1.4 * K, 1.1 * K, 1.05 * K, GuardX - 0.2 * K), FVector4(1.4 * K, 1.1 * K, 1.05 * K, GuardX - 0.2 * K), FVector4(2.9 * K, 0.9 * K, 0.8 * K, GuardX - 1.1 * K), FVector4(3.6 * K, 0.35 * K, 0.45 * K, GuardX - 1.7 * K) }, 0.5f, Of.Fit * 1.15f, 0.36f);
			Turned(M, Back, Front, { FVector(0.f, 1.35f * K, 1.05f * K), FVector(0.5f, 1.65f * K, 1.25f * K), FVector(1.f, 1.35f * K, 1.05f * K) }, Of.Fit, 0.42f);
			for (int32 i = 0; i < (bGreat ? 9 : 5); ++i) { const float T = (i + 0.5f) / (bGreat ? 9.f : 5.f); Ring(M, FMath::Lerp(Back, Front - 0.6f, T), FMath::Lerp(1.42f, 1.68f, FMath::Sin(PI * T)) * K, FMath::Lerp(1.1f, 1.28f, FMath::Sin(PI * T)) * K, 0.16f, Of.Body * 1.1f, 0.3f); }
			Bar(M, { FVector4(-3.4 * K, 0.5 * K, 0.5 * K, Back - 1.9 * K), FVector4(-2. * K, 0.75 * K, 0.9 * K, Back - 1. * K), FVector4(0., 0.95 * K, 1.15 * K, Back - 0.5 * K), FVector4(2. * K, 0.75 * K, 0.9 * K, Back - 1. * K), FVector4(3.4 * K, 0.5 * K, 0.5 * K, Back - 1.9 * K) }, 0.6f, Of.Fit * 1.15f, 0.36f);
			M.Finish = Plain;
			return;
		}
		if (Of.Tier == 2)
		{
			// Iron: straight and broad, a wide groove down it, a short thick guard and a lobed pommel.
			B.Fuller = 0.44f; B.FullerEnd = 0.84f; B.Floor = 0.4f; B.Nicks = 0.02f; B.Bevel = 0.7f; B.Width = Width * 1.02f;
			B.Shape = [](float T) { return (1.f - 0.2f * T) * (T < 0.88f ? 1.f : FMath::Pow(FMath::Max(0.f, 1.f - (T - 0.88f) / 0.12f), 0.5f)); };
			Blade(M, B, Of);
			M.Finish = Metal;
			const float Half = (bGreat ? 9.5f : 5.2f) * (bGreat ? 1.f : K);
			Bar(M, { FVector4(-Half, 0.6 * K, 0.8 * K, GuardX), FVector4(-Half * 0.9, 0.95 * K, 1.15 * K, GuardX), FVector4(0., 1.05 * K, 1.35 * K, GuardX), FVector4(Half * 0.9, 0.95 * K, 1.15 * K, GuardX), FVector4(Half, 0.6 * K, 0.8 * K, GuardX) }, 0.6f, Of.Fit, 0.44f);
			Bar(M, { FVector4(-3. * K, 0.5 * K, 0.7 * K, Back - 0.6 * K), FVector4(-2.6 * K, 0.7 * K, 1.1 * K, Back - 0.6 * K), FVector4(2.6 * K, 0.7 * K, 1.1 * K, Back - 0.6 * K), FVector4(3. * K, 0.5 * K, 0.7 * K, Back - 0.6 * K) }, 0.55f, Of.Fit, 0.44f);
			Ball(M, FVector(Back - 1.9f * K, 0.f, 0.f), FVector(1.7f, 1.35f, 1.2f) * K, Of.Fit * 1.1f, 0.4f);
			for (const float S : { -1.f, 1.f }) Ball(M, FVector(Back - 1.5f * K, S * 1.75f * K, 0.f), FVector(1.15f, 0.95f, 1.f) * K, Of.Fit * 1.1f, 0.4f);
			Grip(M, Back, Front, 1.5f * K, 1.12f * K, Leather, false, Of.Fit);
			return;
		}
		if (Of.Tier == 3)
		{
			// Steel: tapering to a point that finds gaps, a narrow groove, long straight quillons, a wheel to balance it.
			B.Fuller = 0.24f; B.FullerEnd = bGreat ? 0.45f : 0.62f; B.Floor = 0.4f; B.Bevel = 0.62f; B.Nicks = 0.006f; B.Width = Width;
			B.Shape = [](float T) { return (1.f - 0.46f * T) * (T < 0.9f ? 1.f : FMath::Pow(FMath::Max(0.f, 1.f - (T - 0.9f) / 0.1f), 0.72f)); };
			Blade(M, B, Of);
			M.Finish = Metal;
			const float Half = bGreat ? 14.f : 9.2f * K;
			TArray<FVector4> Q;
			for (const float T : { -1.f, -0.94f, -0.84f, -0.4f, 0.f, 0.4f, 0.84f, 0.94f, 1.f }) { const float A = FMath::Abs(T), D = A > 0.9f ? (A > 0.97f ? 0.45f : 0.95f) : FMath::Lerp(0.85f, 0.52f, A); Q.Add(FVector4(T * Half, D * K, D * K * 0.95f, GuardX + 0.9f * K * A * A)); }
			Bar(M, Q, 0.6f, Of.Fit * 1.1f, 0.3f);
			const float R = (bGreat ? 2.7f : 2.35f) * K, H = 2.f * K;
			Turned(M, Back - 0.6f, Back + 0.2f, { FVector(0.f, 1.1f * K, 1.f * K), FVector(1.f, 1.3f * K, 1.05f * K) }, Of.Fit, 0.34f);
			const bool bWas = M.bProfileNormals; M.bProfileNormals = true;
			M.Lathe(FVector(Back - 0.4f - R, 0.f, -H * 0.5f), FVector::ZAxisVector, H, { FVector(0.f, R * 0.5f, R * 0.5f), FVector(0.04f, R * 0.62f, R * 0.62f), FVector(0.2f, R * 0.74f, R * 0.74f), FVector(0.26f, R, R), FVector(0.74f, R, R), FVector(0.8f, R * 0.74f, R * 0.74f), FVector(0.96f, R * 0.62f, R * 0.62f), FVector(1.f, R * 0.5f, R * 0.5f) }, 22, Of.Fit * 1.1f, 0.3f);
			M.bProfileNormals = bWas;
			Grip(M, Back, Front, 1.5f * K, 1.15f * K, DarkLeather * 1.4f, true, Of.Fit);
			if (bGreat)
			{
				// Two-handed: a hide sleeve above the guard, and lugs to catch a blade sliding down.
				M.Finish = Plain;
				Turned(M, GuardX + 1.f, GuardX + 11.f, { FVector(0.f, 2.5f, 0.75f), FVector(1.f, 2.4f, 0.7f) }, Leather, 0.8f);
				M.Finish = Metal;
				for (const float S : { -1.f, 1.f }) Bar(M, { FVector4(S * 1.8, 1.7, 0.42, GuardX + 13.6), FVector4(S * 4.4, 0.2, 0.12, GuardX + 15.4) }, 0.3f, Of.Body, 0.3f);
				M.Finish = Plain;
			}
			return;
		}
		// Starsteel: dark, watered with the pattern it fell with; a line of its own light let into the blade; wings for a guard.
		B.Fuller = 0.52f; B.Floor = 1.12f; B.Bevel = 0.8f; B.Nicks = 0.f; B.Width = Width * 1.05f; B.bInlay = true; B.Inlay = FLinearColor(0.32f, 0.55f, 1.f);
		B.Shape = [](float T) { return (0.86f + 0.12f * FMath::Sin(PI * FMath::Clamp(T * 1.25f, 0.f, 1.f)) - 0.22f * T) * (T < 0.84f ? 1.f : FMath::Pow(FMath::Max(0.f, 1.f - (T - 0.84f) / 0.16f), 0.85f)); };
		Blade(M, B, Of);
		M.Finish = Metal;
		{
			const float Half = bGreat ? 13.f : 7.6f * K;
			for (const float S : { -1.f, 1.f })
			{
				TArray<FVector4> W;
				for (int32 i = 0; i <= 8; ++i) { const float A = i / 8.f; W.Add(FVector4(S * (0.6f + A * Half), FMath::Lerp(1.25f, 0.16f, FMath::Pow(A, 0.8f)) * K, FMath::Lerp(1.15f, 0.14f, A) * K, GuardX + (4.2f * A * A - 0.5f * FMath::Sin(PI * A)) * K)); }
				Bar(M, W, 0.55f, Of.Fit, 0.24f);
			}
			Ball(M, FVector(GuardX, 0.f, 0.f), FVector(1.35f, 1.5f, 1.45f) * K, Of.Fit, 0.24f);
			M.Finish = Glow;
			for (const float S : { -1.f, 1.f }) Ball(M, FVector(GuardX, 0.f, S * 1.2f * K), FVector(0.55f, 0.55f, 0.42f) * K, B.Inlay, 0.2f, 8);
			M.Finish = Metal;
			TArray<TArray<FVector>> Cut;
			for (const FVector2D& P : { FVector2D(0.3, 1.05), FVector2D(-0.9, 1.7), FVector2D(-2.2, 1.75), FVector2D(-3.7, 0.5) }) { TArray<FVector> R; for (int32 s = 0; s < 7; ++s) { const float A = 2.f * PI * s / 7.f; R.Add(FVector(Back + P.X * K, FMath::Cos(A) * P.Y * K, FMath::Sin(A) * P.Y * 0.88f * K)); } Cut.Add(R); }
			Skin(M, Cut, Of.Fit, 0.22f);
		}
		Grip(M, Back, Front, 1.45f * K, 1.12f * K, FLinearColor(0.035f, 0.042f, 0.07f), true, Of.Fit);
	}

	/** A long shaft from Back behind the fist to Front, worn smooth, its grip bound. */
	void Shaft(FWRToolMesh& M, float Back, float Front, float R, const FLinearColor& Wood, float Rough, const FLinearColor& Hide, bool bGrip = true, float Bend = 0.5f)
	{
		M.Finish = Plain;
		TArray<FVector> P;
		for (int32 i = 0; i <= 14; ++i) { const float T = i / 14.f; P.Add(FVector(T, R * (1.02f - 0.14f * T) * (1.f + 0.03f * (Rand(i, 3) - 0.5f)), R * (0.98f - 0.14f * T))); }
		Turned(M, -Back, Front, P, Wood, Rough, 14, 4.f, Bend);
		if (bGrip)
		{
			Wind(M, -9.f, 9.f, R + 0.12f, R + 0.12f, 0.24f, Hide, 0.8f, 0.05f);
			for (const float X : { -9.4f, 9.4f }) Wind(M, X - 0.5f, X + 0.5f, R + 0.18f, R + 0.18f, 0.16f, Cord, 0.85f);
		}
	}

	/** A socket up the shaft to a spearhead, and the pin through it. */
	void Socket(FWRToolMesh& M, float From, float To, float R, const FMetal& Of)
	{
		M.Finish = Metal;
		Turned(M, From, To, { FVector(0.f, R + 0.42f, R + 0.42f), FVector(0.05f, R + 0.5f, R + 0.5f), FVector(0.1f, R + 0.24f, R + 0.24f), FVector(0.7f, R + 0.05f, R + 0.05f), FVector(1.f, R * 0.62f, R * 0.5f) }, Of.Body * 0.8f, Of.Rough + 0.06f);
		M.Finish = Plain;
		Rivet(M, FMath::Lerp(From, To, 0.28f), 0.f, R + 0.2f, 0.32f, Of.Edge, 0.3f);
	}

	void Spear(FWRToolMesh& M, const FMetal& Of)
	{
		const float R = 1.5f;
		Shaft(M, 70.f, 124.f, R, Of.Tier == 4 ? Yew * 1.4f : Ash, Of.Tier == 4 ? 0.35f : 0.6f, Of.Tier == 4 ? FLinearColor(0.035f, 0.042f, 0.07f) : Leather);
		FBlade B;
		B.From = 125.f; B.Length = 41.f; B.Width = 6.4f; B.Thick = 1.05f; B.Rings = 22; B.Fuller = 0.16f; B.Floor = 1.5f; B.Bevel = 0.7f;
		const auto Leaf = [](float T) { return T < 0.3f ? FMath::Lerp(0.3f, 1.f, FMath::SmoothStep(0.f, 1.f, T / 0.3f)) : FMath::Pow(FMath::Max(0.f, 1.f - (T - 0.3f) / 0.7f), 0.82f); };
		B.Shape = Leaf;
		if (Of.Tier == 0)
		{
			// A tanged leaf let into the split end and bound.
			B.From = 122.f; B.Length = 32.f; B.Width = 5.6f; B.Nicks = 0.03f; B.Fuller = 0.2f; B.Floor = 1.2f;
			Blade(M, B, Of);
			Wind(M, 113.f, 126.f, R + 0.12f, R + 0.12f, 0.26f, Rawhide, 0.75f);
			Wind(M, 116.f, 123.f, R + 0.42f, R + 0.42f, 0.2f, Rawhide * 0.8f, 0.75f, 1.4f, -1.f);
			return;
		}
		if (Of.Tier == 3) { B.Width = 5.2f; B.Shape = [](float T) { return T < 0.16f ? FMath::Lerp(0.34f, 1.f, T / 0.16f) : FMath::Pow(FMath::Max(0.f, 1.f - (T - 0.16f) / 0.84f), 0.95f); }; }
		if (Of.Tier == 4) { B.Width = 5.4f; B.bInlay = true; B.Inlay = FLinearColor(0.32f, 0.55f, 1.f); B.Nicks = 0.f; B.Fuller = 0.3f; B.Shape = [](float T) { return T < 0.22f ? FMath::Lerp(0.3f, 1.f, FMath::Pow(T / 0.22f, 1.6f)) : FMath::Pow(FMath::Max(0.f, 1.f - (T - 0.22f) / 0.78f), 1.05f); }; }
		Socket(M, 108.f, 127.f, R - 0.12f, Of);
		Blade(M, B, Of);
		M.Finish = Metal;
		if (Of.Tier >= 2) for (const float S : { -1.f, 1.f })
		{
			// The wings that stop a boar (or a man) running up the shaft.
			if (Of.Tier == 4) { TArray<FVector4> W; for (int32 i = 0; i <= 6; ++i) { const float A = i / 6.f; W.Add(FVector4(S * (1.f + 6.f * A), FMath::Lerp(1.6f, 0.12f, A), FMath::Lerp(0.8f, 0.1f, A), 121.f + 6.f * A * A)); } Bar(M, W, 0.5f, Of.Fit, 0.24f); }
			else Bar(M, { FVector4(S * 1.1, 1.9, 0.6, 119.5), FVector4(S * 3.2, 1.2, 0.42, 119.9), FVector4(S * 5., 0.75, 0.3, 121.), FVector4(S * 5.5, 0.3, 0.2, 121.6) }, 0.4f, Of.Body * 0.9f, Of.Rough);
		}
		// The butt: a cap, then a spike to stand it in the ground.
		Turned(M, -77.f, -66.f, { FVector(0.f, 0.12f, 0.12f), FVector(0.45f, 0.85f, 0.85f), FVector(0.5f, R + 0.35f, R + 0.35f), FVector(0.95f, R + 0.28f, R + 0.28f), FVector(1.f, R + 0.06f, R + 0.06f) }, Of.Fit, 0.4f);
		M.Finish = Plain;
	}

	/** An axe's bit from the eye (y 1.6) out along Way * Y, its cheek hollowed, its edge a curve from the toe to the beard. */
	void Bit(FWRToolMesh& M, float X, float Way, float Reach, float Toe, float Beard, const FMetal& Of)
	{
		const int32 NY = 9, NX = 12;
		TArray<TArray<FVector>> G;
		for (int32 j = 0; j <= NY; ++j)
		{
			const float V = j < NY ? 0.93f * j / (NY - 1.f) : 1.f, Spread = FMath::Pow(V, 1.9f);
			TArray<FVector> Line;
			for (int32 i = 0; i <= NX; ++i)
			{
				const float U = i / float(NX) * 2.f - 1.f;
				const float Xi = X + (U > 0.f ? U * FMath::Lerp(3.1f, Toe, Spread) : U * FMath::Lerp(3.1f, Beard, FMath::Pow(V, 2.6f)));
				const float Y = 1.4f + V * Reach + V * V * (1.f - U * U) * 1.6f - (j == NY ? 0.f : 0.f);
				const float Z = j == NY ? 0.f : FMath::Lerp(1.75f, 0.22f, FMath::Pow(V, 0.62f)) * (1.f - 0.22f * U * U);
				Line.Add(FVector(Xi, Way * Y, Z));
			}
			G.Add(Line);
		}
		M.Finish = Metal;
		const FVector Down(1., 1., -1.);
		const auto Uv = [](const FVector& P) { return FVector2D(P.Y / 12., P.X / 9.); };
		for (int32 j = 0; j < NY; ++j) for (int32 i = 0; i < NX; ++i) for (const double S : { 1., -1. })
		{
			const FVector Flip(1., 1., S), &A = G[j][i], &B = G[j][i + 1], &C = G[j + 1][i + 1], &D = G[j + 1][i];
			const bool bEdge = j == NY - 1;
			Quad(M, A * Flip, B * Flip, C * Flip, D * Flip, FVector(0., 0., S), (bEdge ? Of.Edge : FMath::Lerp(Of.Dark * 1.6f, Of.Body, FMath::Clamp(j / 5.f, 0.f, 1.f))) * (1.f + 0.12f * (Rand(i + j * 17, 9) - 0.5f)), bEdge ? Of.EdgeRough : Of.Rough + 0.05f, Uv(A), Uv(B), Uv(C), Uv(D));
		}
		for (int32 j = 0; j < NY; ++j) for (const int32 i : { 0, NX }) Quad(M, G[j][i], G[j + 1][i], G[j + 1][i] * Down, G[j][i] * Down, FVector(i ? 1. : -1., 0., 0.), Of.Body * 0.85f, Of.Rough + 0.05f, FVector2D(0., 0.), FVector2D(0.2, 0.), FVector2D(0.2, 0.1), FVector2D(0., 0.1));
		M.Finish = Plain;
	}

	/** A haft with a swell at its foot, from Back behind the fist to Front, a little swept. */
	void Haft(FWRToolMesh& M, float Back, float Front, float R, const FLinearColor& Wood, float Sweep, float GripTo, const FLinearColor& Hide)
	{
		TArray<TArray<FVector>> Rings;
		for (int32 i = 0; i <= 22; ++i)
		{
			const float T = i / 22.f, X = FMath::Lerp(-Back, Front, T);
			const float K = T < 0.06f ? FMath::Lerp(0.9f, 1.32f, T / 0.06f) : FMath::Lerp(1.32f, 1.f, FMath::SmoothStep(0.06f, 0.18f, T));
			// (straight through the fist, then easing over)
			const float Y = Sweep * FMath::Sin(PI * FMath::Clamp((X - 12.f) / (Front - 12.f), 0.f, 1.f)) - Sweep * 0.7f * FMath::Square(FMath::Clamp((-X - 4.f) / Back, 0.f, 1.f));
			TArray<FVector> Round;
			for (int32 s = 0; s < 14; ++s) { const float A = 2.f * PI * s / 14.f; Round.Add(FVector(X, Y + FMath::Cos(A) * R * 1.16f * K * (1.f + 0.025f * (Rand(i, s) - 0.5f)), FMath::Sin(A) * R * 0.88f * K)); }
			Rings.Add(Round);
		}
		M.Finish = Plain;
		Skin(M, Rings, Wood, 0.55f, true, true);
		if (GripTo > -Back) Wind(M, -Back + 3.f, GripTo, R * 1.2f, R * 0.94f, 0.22f, Hide, 0.78f, 0.05f);
	}

	void Axe(FWRToolMesh& M, const FMetal& Of)
	{
		const float X = 58.f;
		Haft(M, 13.f, 66.f, 1.55f, Ash, -1.1f, 8.f, Leather);
		// The eye round the haft, its poll squared to drive a peg with, a wedge in the top.
		M.Finish = Metal;
		Bar(M, { FVector4(-4.9, 2.1, 1.5, X), FVector4(-4.5, 2.5, 1.8, X), FVector4(-2.4, 2.7, 1.9, X), FVector4(-0.4, 3., 2.2, X), FVector4(1.8, 3.1, 1.85, X) }, 0.35f, Of.Dark * 1.7f, Of.Rough + 0.08f);
		Bit(M, X, 1.f, 13.5f, 6.4f, 9.8f, Of);
		M.Finish = Metal;
		Bar(M, { FVector4(-1.2, 0.35, 0.3, 66.1), FVector4(1.2, 0.35, 0.3, 66.1) }, 0.3f, Of.Dark * 2.f, 0.5f);
		M.Finish = Plain;
		Wind(M, 49.f, 54.f, 1.86f, 1.5f, 0.2f, Rawhide, 0.75f);
	}

	void PickHammer(FWRToolMesh& M, const FMetal& Of)
	{
		const float X = 60.f;
		Haft(M, 14.f, 66.f, 1.5f, Walnut * 1.3f, 0.f, 9.f, DarkLeather * 1.5f);
		M.Finish = Metal;
		Bar(M, { FVector4(-2.4, 2.9, 1.9, X), FVector4(-1.8, 3.2, 2.2, X), FVector4(1.8, 3.2, 2.2, X), FVector4(2.4, 2.9, 1.9, X) }, 0.3f, Of.Dark * 1.5f, Of.Rough + 0.1f);
		// The hammer behind, its face crowned; the pick before, square in section, bowed down to its point.
		Bar(M, { FVector4(-2.2, 1.6, 1.4, X), FVector4(-5.4, 1.5, 1.3, X), FVector4(-6.2, 2.2, 1.9, X), FVector4(-9., 2.3, 2., X), FVector4(-9.7, 1.8, 1.55, X) }, 0.4f, Of.Body, Of.Rough);
		TArray<FVector4> P;
		for (int32 i = 0; i <= 12; ++i) { const float T = i / 12.f; P.Add(FVector4(2.f + 19.f * T, FMath::Lerp(1.9f, 0.1f, FMath::Pow(T, 1.15f)), FMath::Lerp(1.5f, 0.1f, FMath::Pow(T, 1.15f)), X + 0.8f * FMath::Sin(PI * T * 0.6f) - 5.5f * T * T)); }
		Bar(M, P, 0.25f, Of.Body, Of.Rough);
		for (const float S : { -1.f, 1.f }) Skin(M, { { FVector(38., -0.8, S * 1.32), FVector(38., 0.8, S * 1.32), FVector(38., 0.8, S * 1.6), FVector(38., -0.8, S * 1.6) }, { FVector(58., -1., S * 1.36), FVector(58., 1., S * 1.36), FVector(58., 1., S * 1.75), FVector(58., -1., S * 1.75) } }, Of.Body * 0.7f, 0.4f);
		M.Finish = Plain;
		for (const float At : { 41.f, 48.f }) Rivet(M, At, 0.f, 1.6f, 0.36f, Of.Edge, 0.3f);
	}

	/** A maul's haft: two handed, bound where each hand goes, strapped to its head. */
	void MaulHaft(FWRToolMesh& M, const FLinearColor& Wood, const FMetal& Of, bool bStraps, const FLinearColor& Hide)
	{
		M.Finish = Plain;
		Turned(M, -36.f, 73.f, { FVector(0.f, 2.f, 1.9f), FVector(0.025f, 2.5f, 2.35f), FVector(0.07f, 2.1f, 1.95f), FVector(0.5f, 1.95f, 1.8f), FVector(0.9f, 2.1f, 1.95f), FVector(1.f, 2.1f, 1.95f) }, Wood, 0.55f, 16, 7.f, 0.3f);
		for (const FVector2D& G : { FVector2D(-31., -13.), FVector2D(-9., 9.) }) Wind(M, G.X, G.Y, 2.14f, 2.f, 0.26f, Hide, 0.8f, 0.05f);
		M.Finish = Metal;
		Turned(M, -38.f, -33.f, { FVector(0.f, 1.5f, 1.5f), FVector(0.2f, 2.6f, 2.5f), FVector(0.85f, 2.75f, 2.6f), FVector(1.f, 2.4f, 2.3f) }, Of.Fit, 0.42f);
		if (bStraps) for (const float S : { -1.f, 1.f })
		{
			Skin(M, { { FVector(30., -0.9, S * 1.86), FVector(30., 0.9, S * 1.86), FVector(30., 0.9, S * 2.2), FVector(30., -0.9, S * 2.2) }, { FVector(60., -1.2, S * 1.9), FVector(60., 1.2, S * 1.9), FVector(60., 1.2, S * 2.4), FVector(60., -1.2, S * 2.4) } }, Of.Dark * 1.5f, 0.45f);
			for (const float X : { 33.f, 42.f, 51.f }) Ball(M, FVector(X, 0.f, S * 2.3f), FVector(0.45f, 0.45f, 0.3f), Of.Edge * 0.8f, 0.35f, 8);
		}
		M.Finish = Plain;
	}

	void GreatHammer(FWRToolMesh& M, const FMetal& Of)
	{
		const float X = 65.f;
		MaulHaft(M, Of.Tier == 4 ? Yew * 1.4f : Oak, Of, Of.Tier >= 2, Of.Tier == 4 ? FLinearColor(0.035f, 0.042f, 0.07f) : Leather);
		M.Finish = Metal;
		if (Of.Tier == 0)
		{
			// Copper: a cast lump with a waist for its rawhide.
			Bar(M, { FVector4(-15.5, 5.2, 5., X), FVector4(-14.6, 6.4, 6.1, X), FVector4(-7., 6.6, 6.3, X), FVector4(-5., 5.7, 5.5, X), FVector4(5., 5.7, 5.5, X), FVector4(7., 6.6, 6.3, X), FVector4(14.6, 6.4, 6.1, X), FVector4(15.5, 5.2, 5., X) }, 0.75f, Of.Body, Of.Rough + 0.08f);
			M.Finish = Plain;
			for (int32 i = 0; i < 6; ++i)
			{
				TArray<FVector> P; const float Y = -4.2f + 1.7f * i;
				for (int32 s = 0; s < 20; ++s) { const float A = 2.f * PI * s / 20.f; P.Add(FVector(X + FMath::Cos(A) * 6.f, Y + 0.7f * FMath::Sin(A * 2.f + i), FMath::Sin(A) * 5.8f)); }
				M.Tube(P, 0.75f, 5, Rawhide * (0.85f + 0.25f * Rand(i, 2)), 0.75f, true);
			}
			Wind(M, 54.f, 60.f, 2.35f, 2.2f, 0.4f, Rawhide, 0.75f);
		}
		else if (Of.Tier == 1)
		{
			// Bronze: a drum, ribbed, a boss on each face.
			TArray<FVector> P = { FVector(0.f, 2.6f, 2.6f), FVector(0.03f, 5.8f, 5.8f), FVector(0.05f, 6.5f, 6.5f), FVector(0.12f, 6.6f, 6.6f), FVector(0.14f, 5.6f, 5.6f), FVector(0.34f, 5.4f, 5.4f), FVector(0.36f, 6.f, 6.f), FVector(0.4f, 6.f, 6.f), FVector(0.42f, 5.4f, 5.4f), FVector(0.58f, 5.4f, 5.4f), FVector(0.6f, 6.f, 6.f), FVector(0.64f, 6.f, 6.f), FVector(0.66f, 5.4f, 5.4f), FVector(0.86f, 5.6f, 5.6f), FVector(0.88f, 6.6f, 6.6f), FVector(0.95f, 6.5f, 6.5f), FVector(0.97f, 5.8f, 5.8f), FVector(1.f, 2.6f, 2.6f) };
			M.bProfileNormals = true;
			M.Lathe(FVector(X, -16.5f, 0.f), FVector::YAxisVector, 33.f, P, 24, Of.Body, Of.Rough);
			M.bProfileNormals = false;
			Turned(M, X - 9.5f, X + 8.5f, { FVector(0.f, 2.6f, 2.5f), FVector(0.1f, 3.3f, 3.1f), FVector(0.9f, 3.3f, 3.1f), FVector(1.f, 2.6f, 2.5f) }, Of.Fit, 0.4f);
		}
		else if (Of.Tier == 4)
		{
			// Starsteel: faceted, waisted, seams of its light between the face and the waist.
			Bar(M, { FVector4(-16.5, 5.4, 5., X), FVector4(-15.4, 7., 6.4, X), FVector4(-10., 7.2, 6.6, X), FVector4(-8.6, 6., 5.4, X), FVector4(0., 4.6, 4.2, X), FVector4(8.6, 6., 5.4, X), FVector4(10., 7.2, 6.6, X), FVector4(15.4, 7., 6.4, X), FVector4(16.5, 5.4, 5., X) }, 0.55f, Of.Body * 1.3f, Of.Rough);
			for (const float S : { -1.f, 1.f }) Bar(M, { FVector4(S * 2.6, 5.4, 4.95, X), FVector4(S * 3.6, 5.6, 5.1, X) }, 0.55f, Of.Fit, 0.24f);
			M.Finish = Glow;
			for (const float S : { -1.f, 1.f }) Bar(M, { FVector4(S * 7.7, 6.02, 5.44, X), FVector4(S * 8.3, 6.2, 5.62, X) }, 0.55f, FLinearColor(0.32f, 0.55f, 1.f), 0.3f);
		}
		else
		{
			const bool bSteel = Of.Tier == 3;
			TArray<FVector4> Block = { FVector4(16.2, 6., 5.6, X), FVector4(15.2, 7.1, 6.7, X), FVector4(11.4, 7.1, 6.7, X), FVector4(10.6, 6.2, 5.8, X), FVector4(-2.6, 6., 5.6, X) };
			if (bSteel) { Block.Append({ FVector4(-6., 5.6, 5.2, X), FVector4(-11., 3.6, 3.3, X + 0.4), FVector4(-16., 1.7, 1.6, X - 0.6), FVector4(-20.5, 0.15, 0.15, X - 2.4) }); }
			else Block.Append({ FVector4(-10.6, 6.2, 5.8, X), FVector4(-11.4, 7.1, 6.7, X), FVector4(-15.2, 7.1, 6.7, X), FVector4(-16.2, 6., 5.6, X) });
			Bar(M, Block, 0.28f, Of.Body, Of.Rough);
			// Bands round it, and (steel) teeth on the face.
			for (const float Y : { -3.4f, 3.4f }) Bar(M, { FVector4(Y - 1.1, 6.3, 5.9, X), FVector4(Y - 0.8, 6.55, 6.15, X), FVector4(Y + 0.8, 6.55, 6.15, X), FVector4(Y + 1.1, 6.3, 5.9, X) }, 0.28f, Of.Dark * 1.5f, 0.45f);
			for (const float Y : { -3.4f, 3.4f }) for (const float A : { -3.6f, 3.6f }) for (const float S : { -1.f, 1.f }) Ball(M, FVector(X + A, Y, S * 6.15f), FVector(0.55f, 0.55f, 0.35f), Of.Edge * 0.8f, 0.35f, 8);
			if (bSteel) for (int32 a = -1; a <= 1; ++a) for (int32 b = -1; b <= 1; ++b)
			{
				const FVector C(X + a * 3.9f, 0., b * 3.7f);
				TArray<TArray<FVector>> Tooth;
				for (const FVector2D& P : { FVector2D(16., 1.75), FVector2D(18., 0.1) }) Tooth.Add({ C + FVector(P.Y, P.X, P.Y), C + FVector(-P.Y, P.X, P.Y), C + FVector(-P.Y, P.X, -P.Y), C + FVector(P.Y, P.X, -P.Y) });
				Skin(M, Tooth, Of.Edge * 0.9f, Of.EdgeRough + 0.05f);
			}
		}
		M.Finish = Plain;
	}

	/** The scythe's blade, rib and all, swept back toward the wielder; Rime lights its edge. */
	void ScytheBlade(FWRToolMesh& M, const FMetal& Of, const FLinearColor* Rime)
	{
		FBlade B;
		B.From = 0.f; B.Length = 80.f; B.Width = 8.2f; B.Thick = 1.f; B.bBack = true; B.Rings = 30; B.Bevel = 0.72f; B.Floor = 0.55f; B.FullerEnd = 0.9f;
		B.Shape = [](float T) { return (0.62f + 0.38f * FMath::SmoothStep(0.f, 0.18f, T)) * FMath::Pow(FMath::Max(0.f, 1.f - T), 0.62f) + 0.06f * (1.f - T); };
		B.Curve = [](float T) { return -3.f + 24.f * T * T; };
		FWRToolMesh Part;
		FMetal Lit = Of;
		if (Rime) { Lit.Edge = *Rime; Lit.EdgeRough = 0.25f; }
		Blade(Part, B, Lit);
		if (Rime)
		{
			TArray<FVector> Edge;
			for (int32 i = 0; i <= 34; ++i) { const float T = 0.03f + 0.95f * i / 34.f; Edge.Add(FVector(T * 80.f, B.Curve(T) + B.Width * 0.5f * B.Shape(T), 0.f)); }
			Part.Finish = Glow;
			Part.Tube(Edge, 0.16f, 4, *Rime, 0.4f);
			Part.Finish = Plain;
		}
		Append(M, Part, FTransform(FQuat(FVector::ZAxisVector, HALF_PI), FVector(99.f, -1.f, 0.f)));
	}

	void Scythe(FWRToolMesh& M, const FMetal& Of, const FLinearColor& Wood, const FLinearColor& Hide, const FLinearColor* Rime = nullptr)
	{
		// The snath: a gentle S, two pegs to turn it by, the blade ringed on at the top.
		TArray<TArray<FVector>> Rings;
		for (int32 i = 0; i <= 30; ++i)
		{
			const float T = i / 30.f, X = FMath::Lerp(-60.f, 100.f, T), Y = 2.2f * FMath::Sin((X - 4.f) / 104.f * PI) * (X > 4.f ? -1.f : 1.f), R = FMath::Lerp(1.75f, 1.5f, T);
			TArray<FVector> Round;
			for (int32 s = 0; s < 14; ++s) { const float A = 2.f * PI * s / 14.f; Round.Add(FVector(X, Y + FMath::Cos(A) * R * (1.f + 0.05f * (Rand(i, s) - 0.5f)), FMath::Sin(A) * R)); }
			Rings.Add(Round);
		}
		M.Finish = Plain;
		Skin(M, Rings, Wood, 0.5f, true);
		Wind(M, -8.f, 8.f, 1.72f, 1.72f, 0.24f, Hide, 0.8f, 0.05f);
		for (const float X : { -34.f, 30.f })
		{
			M.bProfileNormals = true;
			M.Lathe(FVector(X, X > 0.f ? -1.4f : 1.4f, 0.f), FVector::ZAxisVector, 12.f, { FVector(0.f, 0.9f, 0.9f), FVector(0.3f, 0.8f, 0.8f), FVector(0.8f, 1.15f, 1.15f), FVector(1.f, 0.7f, 0.7f) }, 10, Wood * 0.9f, 0.5f, 0.f, 3.f);
			M.bProfileNormals = false;
		}
		M.Finish = Metal;
		Turned(M, 90.f, 101.5f, { FVector(0.f, 1.75f, 1.8f), FVector(0.05f, 2.15f, 2.1f), FVector(0.3f, 2.f, 1.95f), FVector(0.55f, 2.6f, 2.3f), FVector(0.95f, 2.6f, 2.3f), FVector(1.f, 1.9f, 1.8f) }, Of.Fit, 0.4f);
		Turned(M, -63.f, -57.f, { FVector(0.f, 0.9f, 0.9f), FVector(0.4f, 2.f, 2.f), FVector(1.f, 1.95f, 1.95f) }, Of.Fit, 0.4f);
		M.Finish = Plain;
		ScytheBlade(M, Of, Rime);
	}

	// ---- the named ones ----

	/** A knapped blade of glass: scalloped edges, an off-centre ridge, no two facets alike. */
	void Glass(FWRToolMesh& M, float From, float Length, float Width, float Thick, const FLinearColor& Colour, int32 Seed)
	{
		TArray<TArray<FVector>> Rings;
		const int32 N = 13;
		for (int32 i = 0; i <= N; ++i)
		{
			const float T = float(i) / N, Leaf = T < 0.16f ? FMath::Lerp(0.6f, 1.f, FMath::Sqrt(T / 0.16f)) : FMath::Pow(1.f - (T - 0.16f) / 0.84f, 0.72f);
			const float L = FMath::Max(0.02f, Leaf * (0.86f + 0.28f * Rand(Seed, i))), R = FMath::Max(0.02f, Leaf * (0.86f + 0.28f * Rand(Seed + 7, i))), Up = FMath::Max(0.03f, Thick * (0.3f + 0.7f * Leaf) * (0.8f + 0.4f * Rand(Seed + 13, i))), Off = Width * 0.14f * (Rand(Seed + 19, i) - 0.5f), X = From + T * Length;
			Rings.Add({ FVector(X, Width * 0.5f * L, 0.f), FVector(X, Width * 0.22f * L + Off, Up * 0.42f), FVector(X, -Width * 0.18f * R + Off, Up * 0.5f), FVector(X, -Width * 0.5f * R, 0.f), FVector(X, -Width * 0.2f * R - Off, -Up * 0.5f), FVector(X, Width * 0.2f * L - Off, -Up * 0.42f) });
		}
		Skin(M, Rings, Colour, 0.06f, false, true, 0.9f);
	}

	bool Named(FWRToolMesh& M, const FString& Id, const FMetal& Of)
	{
		const FMetal Iron = MetalOf(TEXT("iron")), Steel = MetalOf(TEXT("steel")), Bronze = MetalOf(TEXT("bronze")), Copper = MetalOf(TEXT("copper"));
		if (Id == TEXT("heartwood_spear"))
		{
			// One piece of black heartwood, grown twisted, scraped to a blade: nothing on it but its own polish.
			Shaft(M, 72.f, 126.f, 1.6f, Heartwood, 0.3f, Rawhide * 0.6f, true, 1.6f);
			for (const float W : { 0.f, PI }) { TArray<FVector> P; for (int32 i = 0; i <= 90; ++i) { const float T = i / 90.f, A = W + T * 20.f; P.Add(FVector(-66.f + 190.f * T, FMath::Cos(A) * 1.42f, FMath::Sin(A) * 1.42f)); } M.Tube(P, 0.4f, 5, Heartwood * 1.7f, 0.32f); }
			FBlade B; B.From = 120.f; B.Length = 46.f; B.Width = 6.6f; B.Thick = 2.1f; B.Rings = 22; B.Fuller = 0.24f; B.Floor = 1.2f; B.Nicks = 0.02f;
			B.Shape = [](float T) { return T < 0.34f ? FMath::Lerp(0.42f, 1.f, FMath::SmoothStep(0.f, 1.f, T / 0.34f)) : FMath::Pow(FMath::Max(0.f, 1.f - (T - 0.34f) / 0.66f), 0.85f); };
			Blade(M, B, FMetal{ 0, Heartwood * 1.15f, Heartwood * 2.6f, Heartwood * 0.7f, Heartwood, 0.28f, 0.22f }, Plain);
			return true;
		}
		if (Id == TEXT("prismglass_spear"))
		{
			// A shaft of clear glass in steel ferrules, the doubling spar held in a steel fork.
			const FLinearColor Clear(0.42f, 0.56f, 0.62f), Spar(0.62f, 0.86f, 0.98f);
			M.Finish = Plain;
			TArray<TArray<FVector>> Six;
			for (const float X : { -68.f, -20.f, 60.f, 118.f }) { TArray<FVector> R; for (int32 s = 0; s < 6; ++s) { const float A = 2.f * PI * s / 6.f; R.Add(FVector(X, FMath::Cos(A) * 1.5f, FMath::Sin(A) * 1.5f)); } Six.Add(R); }
			Skin(M, Six, Clear, 0.06f, false, true, 0.25f);
			Wind(M, -9.f, 9.f, 1.62f, 1.62f, 0.24f, FLinearColor(0.16f, 0.18f, 0.2f), 0.7f, 0.05f);
			M.Finish = Metal;
			for (const FVector2D& F : { FVector2D(-74., -62.), FVector2D(48., 53.), FVector2D(108., 124.) }) Turned(M, F.X, F.Y, { FVector(0.f, F.X < 0. ? 0.4f : 1.75f, F.X < 0. ? 0.4f : 1.75f), FVector(0.25f, 2.f, 2.f), FVector(0.9f, 1.95f, 1.95f), FVector(1.f, 1.7f, 1.7f) }, Steel.Body, 0.26f);
			for (const float S : { -1.f, 1.f }) { TArray<FVector4> W; for (int32 i = 0; i <= 8; ++i) { const float A = i / 8.f; W.Add(FVector4(S * (0.8f + 3.6f * FMath::Sin(PI * FMath::Pow(A, 0.8f) * 0.72f)), FMath::Lerp(1.3f, 0.5f, A), FMath::Lerp(0.7f, 0.2f, A), 122.f + 20.f * A)); } Bar(M, W, 0.4f, Steel.Body, 0.24f); }
			M.Finish = Glow; Shard(M, FVector(123.f, 0.f, 0.f), FVector::XAxisVector, 43.f, 2.5f, Spar * 0.55f, 0.08f, 6, 0.6f);
			M.Finish = Plain; for (const float S : { -1.f, 1.f }) Shard(M, FVector(124.f, 0.f, S * 1.2f), FVector(1., 0., S * 0.24), 17.f, 1.1f, Spar * 0.7f, 0.06f);
			return true;
		}
		if (Id == TEXT("cinderbrand"))
		{
			// Vulkarn's hammer: a block of the mountain, black where it has cooled, alight in every crack.
			const FLinearColor Crust(0.035f, 0.028f, 0.026f), Fire(1.f, 0.27f, 0.04f);
			MaulHaft(M, Yew, Iron, true, DarkLeather * 1.5f);
			TArray<TArray<FVector>> Rings;
			for (int32 i = 0; i <= 12; ++i)
			{
				const float Y = -17.f + 34.f * i / 12.f, End = i == 0 || i == 12 ? 0.62f : 1.f;
				TArray<FVector> R;
				for (int32 s = 0; s < 12; ++s) { const float A = 2.f * PI * (s + 0.5f) / 12.f, C = FMath::Cos(A), D = FMath::Sin(A), Sq = 1.f / FMath::Pow(FMath::Pow(FMath::Abs(C), 5.f) + FMath::Pow(FMath::Abs(D), 5.f), 0.2f), K = End * Sq * (0.9f + 0.2f * Rand(i * 13, s)); R.Add(FVector(65.f + C * 7.2f * K, Y + 0.8f * (Rand(i, s + 40) - 0.5f), D * 6.7f * K)); }
				Rings.Add(R);
			}
			M.Finish = Plain; Skin(M, Rings, Crust, 0.55f, false, true, 0.6f);
			M.Finish = Glow;
			for (int32 c = 0; c < 26; ++c)
			{
				// A crack: from facet to facet over the stone.
				TArray<FVector> P; int32 s = int32(Rand(c, 71) * 12.f); int32 i = 1 + int32(Rand(c, 72) * 7.f);
				for (int32 k = 0; k < 6 && i < 12; ++k) { P.Add(Rings[i][s % 12] + (Rings[i][s % 12] - FVector(65., Rings[i][s % 12].Y, 0.)).GetSafeNormal() * 0.05); if (Rand(c * 5, k) < 0.6f) ++i; else s += Rand(c * 7, k) < 0.5f ? 1 : 11; }
				if (P.Num() > 2) M.Tube(P, 0.16f + 0.16f * Rand(c, 73), 4, Fire, 0.6f);
			}
			M.Finish = Metal;
			for (const float Y : { -5.f, 5.f }) Bar(M, { FVector4(Y - 1.2, 7.3, 6.8, 65.), FVector4(Y + 1.2, 7.3, 6.8, 65.) }, 0.4f, Iron.Fit, 0.5f);
			M.Finish = Plain;
			return true;
		}
		if (Id == TEXT("rimefang"))
		{
			// Skaldrith's fang, still cold, bedded in ice on a shaft of pale birch.
			const FLinearColor Ivory(0.66f, 0.68f, 0.66f), Ice(0.42f, 0.66f, 0.82f);
			Shaft(M, 70.f, 124.f, 1.5f, FLinearColor(0.46f, 0.42f, 0.36f), 0.55f, FLinearColor(0.12f, 0.15f, 0.19f));
			TArray<TArray<FVector>> Rings;
			for (int32 i = 0; i <= 16; ++i) { const float T = i / 16.f, R = FMath::Max(0.05f, 2.5f * FMath::Pow(1.f - T, 0.72f)); TArray<FVector> Q; for (int32 s = 0; s < 12; ++s) { const float A = 2.f * PI * s / 12.f; Q.Add(FVector(120.f + 47.f * T, 5.5f * FMath::Sin(T * PI * 0.8f) - 3.4f * T + FMath::Cos(A) * R * 1.12f, FMath::Sin(A) * R * 0.82f)); } Rings.Add(Q); }
			M.Finish = Plain; Skin(M, Rings, Ivory, 0.24f, true);
			for (int32 i = 0; i < 13; ++i) { const float A = i * 2.4f; M.Finish = i % 4 == 0 ? Glow : Plain; Shard(M, FVector(114.f + 0.95f * i, FMath::Cos(A) * 1.4f, FMath::Sin(A) * 1.4f), FVector(1.1f, FMath::Cos(A), FMath::Sin(A)), 4.f + 5.f * Rand(i, 4), 0.62f + 0.5f * Rand(i, 6), i % 4 == 0 ? Ice * 0.3f : Ice, 0.1f, 5); }
			M.Finish = Plain; Wind(M, 104.f, 113.f, 1.55f, 1.55f, 0.24f, FLinearColor(0.2f, 0.24f, 0.28f), 0.7f);
			M.Finish = Metal; Turned(M, -76.f, -66.f, { FVector(0.f, 0.12f, 0.12f), FVector(0.45f, 0.9f, 0.9f), FVector(0.5f, 1.85f, 1.85f), FVector(1.f, 1.7f, 1.7f) }, Steel.Fit, 0.3f);
			M.Finish = Plain;
			return true;
		}
		if (Id == TEXT("rodwarden_spear"))
		{
			// A copper rod drawn out to a leaf, gone green in its hollows, a thunderstone caged in the butt.
			M.Finish = Metal;
			Turned(M, -62.f, 128.f, { FVector(0.f, 1.15f, 1.15f), FVector(0.9f, 1.f, 1.f), FVector(1.f, 0.9f, 0.9f) }, Copper.Body * 0.8f, 0.36f);
			for (int32 i = 0; i < 9; ++i) { const float X = 20.f + 11.f * i; Ring(M, X, 1.2f, 1.2f, 0.34f, i % 2 ? FLinearColor(0.12f, 0.3f, 0.24f) : Copper.Body, i % 2 ? 0.7f : 0.3f); }
			FBlade B; B.From = 124.f; B.Length = 42.f; B.Width = 6.f; B.Thick = 1.f; B.Rings = 22; B.Fuller = 0.18f; B.Floor = 1.6f; B.Shape = [](float T) { return T < 0.3f ? FMath::Lerp(0.26f, 1.f, FMath::SmoothStep(0.f, 1.f, T / 0.3f)) : FMath::Pow(FMath::Max(0.f, 1.f - (T - 0.3f) / 0.7f), 0.85f); };
			Blade(M, B, Copper);
			M.Finish = Plain; Turned(M, -10.f, 10.f, { FVector(0.f, 1.35f, 1.35f), FVector(1.f, 1.35f, 1.35f) }, DarkLeather, 0.85f); Wind(M, -9.5f, 9.5f, 1.4f, 1.4f, 0.24f, Leather, 0.8f, 0.05f);
			M.Finish = Glow; Ball(M, FVector(-67.f, 0.f, 0.f), FVector(3.4f, 2.4f, 2.4f), FLinearColor(0.2f, 0.42f, 0.85f), 0.2f, 9);
			M.Finish = Metal; for (int32 i = 0; i < 4; ++i) { const float A = i * HALF_PI; TArray<FVector> P; for (int32 k = 0; k <= 8; ++k) { const float T = k / 8.f, R = 0.9f + 1.95f * FMath::Sin(PI * T); P.Add(FVector(-61.f - 11.5f * T, FMath::Cos(A) * R, FMath::Sin(A) * R)); } M.Tube(P, 0.36f, 5, Copper.Fit, 0.4f); }
			M.Finish = Plain;
			return true;
		}
		if (Id == TEXT("gnashblade"))
		{
			// A broad dark blade set along both edges with Riftmaw's own teeth, the void showing where they were driven in.
			const FMetal Void{ 4, FLinearColor(0.09f, 0.08f, 0.11f), FLinearColor(0.2f, 0.18f, 0.25f), FLinearColor(0.03f, 0.025f, 0.04f), FLinearColor(0.12f, 0.1f, 0.14f), 0.36f, 0.3f };
			const FLinearColor Tooth(0.03f, 0.018f, 0.05f), Rift(0.42f, 0.09f, 0.85f);
			FBlade B; B.From = 15.f; B.Length = 114.f; B.Width = 5.2f; B.Thick = 1.3f; B.Fuller = 0.3f; B.FullerEnd = 0.8f; B.Floor = 0.4f; B.Bevel = 0.8f; B.bInlay = true; B.Inlay = Rift * 0.5f;
			B.Shape = [](float T) { return (1.f - 0.28f * T) * (T < 0.9f ? 1.f : FMath::Max(0.f, 1.f - (T - 0.9f) / 0.1f)); };
			Blade(M, B, Void);
			M.Finish = Plain;
			for (int32 i = 0; i < 15; ++i) for (const float S : { -1.f, 1.f })
			{
				const float T = 0.05f + 0.86f * (i + (S > 0.f ? 0.f : 0.5f)) / 15.f, W = 2.6f * (1.f - 0.28f * T), Big = 3.4f * (1.f - 0.4f * T) * (0.8f + 0.4f * Rand(i, S > 0.f ? 1 : 2));
				Shard(M, FVector(15.f + 114.f * T, S * (W - 0.9f), 0.f), FVector(0.75, S, 0.), Big, 1.15f, Tooth, 0.06f, 4, 0.75f);
			}
			M.Finish = Metal;
			for (const float S : { -1.f, 1.f }) { TArray<FVector4> W; for (int32 i = 0; i <= 8; ++i) { const float A = i / 8.f; W.Add(FVector4(S * (0.5f + 12.f * A), FMath::Lerp(1.6f, 0.14f, A), FMath::Lerp(1.4f, 0.14f, A), 14.4f + 6.f * A * A - 2.4f * FMath::Sin(PI * A))); } Bar(M, W, 0.4f, Void.Fit * 1.6f, 0.36f); }
			Ball(M, FVector(-16.4f, 0.f, 0.f), FVector(2.8f, 2.3f, 2.1f), Void.Fit * 1.6f, 0.36f, 7);
			Grip(M, -14.f, 14.f, 1.75f, 1.35f, FLinearColor(0.06f, 0.035f, 0.075f), true, Void.Fit * 2.f);
			return true;
		}
		if (Id == TEXT("hushfinger_spear"))
		{
			// A finger bone as long as an arm: three joints, the last filed to a point, holes bored for the wind.
			Shaft(M, 70.f, 112.f, 1.5f, FLinearColor(0.24f, 0.23f, 0.21f), 0.6f, DarkLeather * 1.6f);
			TArray<FVector> P = { FVector(0.f, 1.7f, 1.6f), FVector(0.03f, 2.9f, 2.5f), FVector(0.07f, 2.8f, 2.4f), FVector(0.13f, 1.7f, 1.5f), FVector(0.3f, 1.4f, 1.25f), FVector(0.4f, 1.8f, 1.6f), FVector(0.44f, 2.4f, 2.1f), FVector(0.48f, 2.2f, 1.9f), FVector(0.54f, 1.35f, 1.2f), FVector(0.66f, 1.1f, 1.f), FVector(0.72f, 1.6f, 1.4f), FVector(0.76f, 1.5f, 1.3f), FVector(0.82f, 0.9f, 0.75f), FVector(1.f, 0.05f, 0.05f) };
			Turned(M, 106.f, 196.f, P, Bone * 0.95f, 0.42f, 14, 9.f);
			for (int32 i = 0; i < 5; ++i) for (const float S : { -1.f, 1.f }) Ball(M, FVector(122.f + 4.2f * i, 0.f, S * 1.24f), FVector(0.55f, 0.5f, 0.12f), FLinearColor(0.02f, 0.016f, 0.012f), 0.9f, 8);
			Wind(M, 100.f, 109.f, 1.7f, 1.6f, 0.26f, Rawhide * 0.7f, 0.75f);
			for (int32 i = 0; i < 3; ++i) M.Tube({ FVector(104., 1.6, 0.), FVector(102. - i, 3.4 + i, 1. - i), FVector(97. - 2. * i, 4.4 + i * 0.6, 1.6 - 1.4 * i) }, 0.16f, 4, Cord * 0.6f, 0.9f);
			M.Finish = Metal; Turned(M, -75.f, -67.f, { FVector(0.f, 0.4f, 0.4f), FVector(0.4f, 1.8f, 1.8f), FVector(1.f, 1.7f, 1.7f) }, Steel.Fit, 0.4f); M.Finish = Plain;
			return true;
		}
		if (Id == TEXT("voidglass_dagger"))
		{
			M.Finish = Plain; Glass(M, 5.f, 31.f, 5.4f, 1.7f, FLinearColor(0.05f, 0.022f, 0.085f), 47);
			M.Finish = Glow; M.Tube({ FVector(6., 0.2, 0.), FVector(14., -0.3, 0.), FVector(22., 0.2, 0.), FVector(31., 0., 0.) }, 0.5f, 5, FLinearColor(0.3f, 0.06f, 0.6f) * 0.6f, 0.3f);
			M.Finish = Metal; Bar(M, { FVector4(-3., 0.5, 0.6, 5.), FVector4(-2., 0.9, 1.1, 5.4), FVector4(2., 0.9, 1.1, 5.4), FVector4(3., 0.5, 0.6, 5.) }, 0.5f, Steel.Fit, 0.3f);
			Ball(M, FVector(-7.4f, 0.f, 0.f), FVector(1.7f, 1.6f, 1.4f), Steel.Fit, 0.3f, 8);
			Grip(M, -6.f, 5.f, 1.45f, 1.1f, FLinearColor(0.07f, 0.045f, 0.085f), true, Steel.Fit);
			return true;
		}
		if (Id == TEXT("world_root_maul"))
		{
			// The butt of a heartwood log, held in root that is still alive.
			const FLinearColor Root(0.17f, 0.115f, 0.06f), Leaf(0.1f, 0.24f, 0.045f);
			MaulHaft(M, Heartwood * 1.6f, Iron, false, Rawhide * 0.5f);
			TArray<TArray<FVector>> Rings;
			for (int32 i = 0; i <= 10; ++i) { const float Y = -17.f + 34.f * i / 10.f, K = i == 0 || i == 10 ? 0.86f : 1.f - 0.07f * FMath::Sin(PI * i / 10.f); TArray<FVector> R; for (int32 s = 0; s < 16; ++s) { const float A = 2.f * PI * s / 16.f; const float J = K * (0.95f + 0.1f * Rand(3, s)); R.Add(FVector(65.f + FMath::Cos(A) * 7.4f * J, Y, FMath::Sin(A) * 7.f * J)); } Rings.Add(R); }
			M.Finish = Plain; Skin(M, Rings, Heartwood * 1.5f, 0.42f, false, true, 0.3f);
			for (const float S : { -1.f, 1.f }) for (int32 k = 1; k <= 4; ++k) { TArray<FVector> R; for (int32 s = 0; s < 24; ++s) { const float A = 2.f * PI * s / 24.f; R.Add(FVector(65.2f + FMath::Cos(A) * 1.45f * k, S * 17.02f, FMath::Sin(A) * 1.4f * k)); } M.Tube(R, 0.13f, 3, Heartwood * 4.f, 0.6f, true); }
			for (int32 r = 0; r < 8; ++r)
			{
				// A root: up the haft, over the head, round and back into itself.
				TArray<FVector> P; const float A0 = 2.f * PI * r / 8.f, Way = r % 2 ? 1.f : -1.f;
				for (int32 k = 0; k <= 8; ++k) { const float T = k / 8.f, A = A0 + T * 2.2f * Way; P.Add(FVector(30.f + 28.f * T, FMath::Cos(A) * 2.7f, FMath::Sin(A) * 2.5f)); }
				for (int32 k = 0; k <= 14; ++k) { const float T = k / 14.f, A = PI + T * 5.4f * Way + 0.3f * Rand(r, 8), Y = (Rand(r, 9) - 0.5f) * 9.f + (r - 3.5f) * 2.4f * T + 1.2f * FMath::Sin(T * 7.f + r); P.Add(FVector(65.f + FMath::Cos(A) * 7.7f, Y, FMath::Sin(A) * 7.3f)); }
				M.Tube(P, 0.75f + 0.45f * Rand(r, 10), 6, Root * (0.8f + 0.5f * Rand(r, 11)), 0.85f);
				for (int32 l = 0; l < 3; ++l) { const FVector At = P[12 + l * 4], Out = (At - FVector(65., At.Y, 0.)).GetSafeNormal(), Side = FVector::CrossProduct(Out, FVector(0.3, 1., 0.2)).GetSafeNormal(); const FVector Tip = At + Out * 2.6 + Side * 2.4, Mid = (At + Tip) * 0.5 + Out * 0.5, W = FVector::CrossProduct(Tip - At, Out).GetSafeNormal() * 1.05; for (const double F : { 1., -1. }) Quad(M, At, Mid + W, Tip, Mid - W, Out * F, Leaf * (0.7f + 0.6f * Rand(r, l)), 0.6f, FVector2D(0., 0.), FVector2D(0.2, 0.2), FVector2D(0.4, 0.), FVector2D(0.2, 0.1)); }
			}
			return true;
		}
		if (Id == TEXT("mourners_scythe"))
		{
			const FLinearColor Soul(0.16f, 0.62f, 0.5f);
			Scythe(M, Bronze, Yew, DarkLeather * 1.4f, &Soul);
			// A mourner's band, and the little bell that goes with it.
			M.Finish = Plain; Wind(M, 76.f, 88.f, 1.8f, 1.8f, 0.3f, FLinearColor(0.025f, 0.022f, 0.026f), 0.9f, 0.05f);
			M.Tube({ FVector(82., -1.6, 0.), FVector(80., -3.2, 0.), FVector(76., -3.8, 0.) }, 0.14f, 4, Cord * 0.5f, 0.9f);
			M.Finish = Metal; M.bProfileNormals = true; M.Lathe(FVector(76.5f, -3.8f, 0.f), -FVector::XAxisVector, 3.6f, { FVector(0.f, 0.3f, 0.3f), FVector(0.15f, 0.9f, 0.9f), FVector(0.7f, 1.2f, 1.2f), FVector(1.f, 1.8f, 1.8f) }, 14, Bronze.Body, 0.3f); M.bProfileNormals = false; M.Finish = Plain;
			return true;
		}
		if (Id == TEXT("kitewright_glaive"))
		{
			// Cloudpine and skysilk; a long bronze blade with one edge; a levistone hung where a counterweight would be.
			const FLinearColor Silk(0.24f, 0.42f, 0.55f), Stone(0.32f, 0.72f, 0.78f);
			Shaft(M, 74.f, 112.f, 1.4f, FLinearColor(0.5f, 0.42f, 0.3f), 0.5f, Silk);
			for (const FVector2D& F : { FVector2D(-52., -34.), FVector2D(60., 84.) }) Wind(M, F.X, F.Y, 1.46f, 1.46f, 0.2f, Silk, 0.55f, 0.03f);
			Socket(M, 98.f, 116.f, 1.3f, Bronze);
			FBlade B; B.From = 114.f; B.Length = 53.f; B.Width = 7.2f; B.Thick = 1.1f; B.bBack = true; B.Floor = 0.5f; B.FullerEnd = 0.7f; B.Bevel = 0.7f;
			B.Shape = [](float T) { return (0.5f + 0.5f * FMath::SmoothStep(0.f, 0.55f, T)) * (T < 0.66f ? 1.f : FMath::Pow(FMath::Max(0.f, 1.f - (T - 0.66f) / 0.34f), 0.7f)); };
			B.Curve = [](float T) { return 1.2f * FMath::Sin(PI * T) - 5.f * T * T; };
			Blade(M, B, Bronze);
			M.Finish = Metal; Turned(M, -78.f, -70.f, { FVector(0.f, 0.8f, 0.8f), FVector(0.3f, 1.8f, 1.8f), FVector(1.f, 1.6f, 1.6f) }, Bronze.Fit, 0.36f);
			M.Finish = Glow; Shard(M, FVector(-77.f, 0.f, 0.f), -FVector::XAxisVector, 7.f, 1.9f, Stone * 0.4f, 0.12f, 6, 0.5f);
			M.Finish = Plain; for (int32 i = 0; i < 3; ++i) M.Tube({ FVector(97., 1.2, 0.), FVector(94. - i, 3. + i * 0.5, 0.8 * (i - 1)), FVector(86. - 3. * i, 3.4 + i, 1.6 * (i - 1)), FVector(79. - 4. * i, 2.6 + i, 2. * (i - 1)) }, 0.34f, 4, Silk * (0.8f + 0.2f * i), 0.6f);
			return true;
		}
		if (Id == TEXT("worn_harpoon"))
		{
			// Ash gone grey with salt, a bronze toggle that turns in the wound, its line whipped down the shaft.
			Shaft(M, 74.f, 140.f, 1.5f, FLinearColor(0.32f, 0.27f, 0.2f), 0.8f, Rawhide * 0.7f);
			M.Finish = Metal; Turned(M, 132.f, 152.f, { FVector(0.f, 1.75f, 1.75f), FVector(0.3f, 1.3f, 1.3f), FVector(1.f, 0.7f, 0.7f) }, Bronze.Dark * 1.8f, 0.55f);
			FBlade B; B.From = 146.f; B.Length = 20.f; B.Width = 4.6f; B.Thick = 1.3f; B.Rings = 16; B.Fuller = 0.2f; B.Floor = 1.2f; B.Nicks = 0.05f; B.Shape = [](float T) { return FMath::Pow(FMath::Max(0.f, 1.f - T), 0.8f); }; Blade(M, B, Bronze);
			M.Finish = Metal; Bar(M, { FVector4(0.4, 1.5, 0.6, 147.), FVector4(3., 1., 0.45, 144.6), FVector4(5.2, 0.15, 0.12, 140.6) }, 0.4f, Bronze.Body, 0.4f);
			M.Finish = Plain; Wind(M, 118.f, 132.f, 1.56f, 1.56f, 0.34f, Cord * 0.85f, 0.9f); Wind(M, 30.f, 116.f, 1.5f, 1.5f, 0.26f, Cord * 0.8f, 0.9f, 9.f);
			return true;
		}
		if (Id == TEXT("haewons_knife"))
		{
			// A diver's knife: short, broad, a hook in its back for lines, tidecoral grown along the edge.
			const FLinearColor Coral(0.62f, 0.16f, 0.13f);
			FMetal K = Steel; K.Edge = Coral; K.EdgeRough = 0.35f;
			FBlade B; B.From = 5.4f; B.Length = 30.f; B.Width = 4.6f; B.Thick = 0.9f; B.bBack = true; B.Floor = 0.5f; B.FullerEnd = 0.6f; B.Nicks = 0.05f; B.Bevel = 0.66f;
			B.Shape = [](float T) { return (0.86f + 0.14f * FMath::Sin(PI * T)) * (T < 0.72f ? 1.f : FMath::Pow(FMath::Max(0.f, 1.f - (T - 0.72f) / 0.28f), 0.6f)); };
			Blade(M, B, K);
			M.Finish = Plain; for (int32 i = 0; i < 16; ++i) { const float X = 7.5f + 1.55f * i; Ball(M, FVector(X, 2.1f - (X > 27.f ? (X - 27.f) * 0.22f : 0.f), 0.f), FVector(0.5f, 0.34f + 0.2f * Rand(i, 2), 0.3f), Coral * (0.8f + 0.5f * Rand(i, 3)), 0.5f, 6); }
			Turned(M, -7.f, 5.6f, { FVector(0.f, 1.7f, 1.3f), FVector(0.12f, 1.75f, 1.3f), FVector(0.45f, 1.4f, 1.1f), FVector(0.8f, 1.6f, 1.15f), FVector(1.f, 1.8f, 1.1f) }, Oak * 0.8f, 0.6f, 14, 3.f);
			Wind(M, -4.6f, 3.6f, 1.52f, 1.2f, 0.2f, Cord, 0.85f, 0.02f);
			M.Tube({ FVector(-6.6, 0., 0.), FVector(-9., 1.4, 0.4), FVector(-13., 1.6, 0.), FVector(-15., 0., -0.4), FVector(-12., -1.4, -0.2), FVector(-8.6, -0.8, 0.), FVector(-6.6, 0., 0.) }, 0.2f, 5, Cord * 0.8f, 0.9f);
			return true;
		}
		return false;
	}

	void Round(FWRToolMesh& M)
	{
		// Seven planks, dished, a hide rim laced on, an iron boss over the fist and bands to hold it together. Its face is
		// quartered in ox-blood over bare wood, the colours meeting under the bands and between two planks.
		const float R = 39.f, Th = 1.1f;
		const FMetal Iron = MetalOf(TEXT("iron"));
		const auto Dish = [R](float X, float Y) { return -4.6f * (X * X + Y * Y) / (R * R); };
		const FLinearColor Paint(0.2f, 0.022f, 0.014f), Raw(0.34f, 0.235f, 0.13f);
		const int32 Planks = 8, NY = 14;
		for (int32 p = 0; p < Planks; ++p)
		{
			const float X0 = -R + 2.f * R * p / Planks, X1 = -R + 2.f * R * (p + 1) / Planks;
			const float Xs[4] = { X0, X0 + 0.45f, X1 - 0.45f, X1 };
			const float Tone = 0.78f + 0.44f * Rand(p, 5);
			for (int32 s = 0; s < 3; ++s) for (int32 k = 0; k < NY; ++k)
			{
				const auto At = [&](int32 si, int32 ki, bool bFront)
				{
					const float X = Xs[si], Half = FMath::Sqrt(FMath::Max(0.f, R * R - X * X)), Y = Half * (2.f * ki / NY - 1.f);
					const float Z = Dish(X, Y) + (bFront ? Th * 0.5f : -Th * 0.5f) - (si == 0 || si == 3 ? (bFront ? 0.4f : -0.4f) : 0.f);
					return FVector(X, Y, Z);
				};
				const FVector A = At(s, k, true), B = At(s + 1, k, true), C = At(s + 1, k + 1, true), D = At(s, k + 1, true), Mid = (A + C) * 0.5;
				const bool bPainted = (Mid.X > 0.) == (Mid.Y > 0.);
				const FLinearColor Wood = (bPainted ? FMath::Lerp(Paint, Raw, 0.05f + 0.1f * Rand(p * 5 + s, k)) : Raw * 0.95f) * Tone * (s == 1 ? 1.f : 0.45f);
				const auto Uv = [p](const FVector& P) { return FVector2D(P.Y / 12. + p * 0.37, P.X / 11.); };
				Quad(M, A, B, C, D, FVector::ZAxisVector, Wood, bPainted ? 0.6f : 0.75f, Uv(A), Uv(B), Uv(C), Uv(D));
				const FVector E = At(s, k, false), F = At(s + 1, k, false), G = At(s + 1, k + 1, false), H = At(s, k + 1, false);
				Quad(M, E, F, G, H, -FVector::ZAxisVector, Raw * 0.8f * Tone * (s == 1 ? 1.f : 0.5f), 0.8f, Uv(E), Uv(F), Uv(G), Uv(H));
			}
		}
		// The rim: rawhide folded over the edge, laced through the wood.
		{
			TArray<FVector> Edge;
			for (int32 i = 0; i < 72; ++i) { const float A = 2.f * PI * i / 72.f; Edge.Add(FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, Dish(R, 0.f))); }
			M.Tube(Edge, 1.25f, 8, Rawhide * 0.42f, 0.7f, true);
			for (int32 i = 0; i < 48; ++i)
			{
				const float A = 2.f * PI * i / 48.f, B = A + 0.03f; const FVector O(FMath::Cos(A), FMath::Sin(A), 0.), Q(FMath::Cos(B), FMath::Sin(B), 0.); const float Z = Dish(R, 0.f);
				M.Tube({ O * (R - 2.6f) + FVector(0., 0., Z + 0.7f), O * (R - 0.4f) + FVector(0., 0., Z + 1.36f), Q * (R + 1.25f) + FVector(0., 0., Z), Q * (R - 0.4f) + FVector(0., 0., Z - 1.36f), Q * (R - 2.6f) + FVector(0., 0., Z - 0.6f) }, 0.2f, 4, Rawhide, 0.75f);
			}
		}
		// The bands: a cross of iron following the dish, a stud where it is nailed to each plank.
		M.Finish = Metal;
		for (const bool bUp : { false, true })
		{
			const auto At = [&](float L, float W, float Lift) { const float X = bUp ? W : L, Y = bUp ? L : W; return FVector(X, Y, Dish(X, Y) + Th * 0.5f + Lift); };
			for (int32 k = 0; k < 20; ++k)
			{
				const float L0 = (R - 1.f) * (k / 10.f - 1.f), L1 = (R - 1.f) * ((k + 1) / 10.f - 1.f);
				const FLinearColor C = Iron.Fit * (0.9f + 0.3f * Rand(k, bUp ? 1 : 2));
				Quad(M, At(L0, -1.9f, 0.3f), At(L0, 1.9f, 0.3f), At(L1, 1.9f, 0.3f), At(L1, -1.9f, 0.3f), FVector::ZAxisVector, C, 0.46f, FVector2D(L0 / 12., 0.), FVector2D(L0 / 12., 0.5), FVector2D(L1 / 12., 0.5), FVector2D(L1 / 12., 0.));
				for (const float S : { -1.f, 1.f }) Quad(M, At(L0, S * 1.9f, 0.3f), At(L1, S * 1.9f, 0.3f), At(L1, S * 2.f, -0.3f), At(L0, S * 2.f, -0.3f), bUp ? FVector(S, 0., 0.) : FVector(0., S, 0.), C * 0.8f, 0.5f, FVector2D(L0 / 12., 0.), FVector2D(L1 / 12., 0.), FVector2D(L1 / 12., 0.1), FVector2D(L0 / 12., 0.1));
			}
			for (const float L : { -35.f, -26.f, -17.f, 17.f, 26.f, 35.f }) Ball(M, At(L, 0.f, 0.35f), FVector(0.85f, 0.85f, 0.6f), Iron.Body, 0.36f, 10);
		}
		// The boss.
		M.bProfileNormals = true;
		M.Lathe(FVector(0.f, 0.f, 0.3f), FVector::ZAxisVector, 7.4f, { FVector(0.f, 10.8f, 10.8f), FVector(0.09f, 10.7f, 10.7f), FVector(0.13f, 8.2f, 8.2f), FVector(0.3f, 7.9f, 7.9f), FVector(0.55f, 6.9f, 6.9f), FVector(0.78f, 5.f, 5.f), FVector(0.93f, 2.5f, 2.5f), FVector(1.f, 0.2f, 0.2f) }, 28, Iron.Body * 0.9f, 0.4f);
		M.bProfileNormals = false;
		for (int32 i = 0; i < 8; ++i) { const float A = 2.f * PI * (i + 0.5f) / 8.f; Ball(M, FVector(FMath::Cos(A) * 9.5f, FMath::Sin(A) * 9.5f, 1.05f), FVector(0.7f, 0.7f, 0.5f), Iron.Edge * 0.7f, 0.34f, 10); }
		M.Finish = Plain;
		// Behind: two battens across the planks, the bar for the fist and the strap for the arm.
		for (const float Y : { -17.f, 17.f }) { const float H = FMath::Sqrt(R * R - Y * Y) - 3.f; TArray<TArray<FVector>> B; for (int32 k = 0; k <= 8; ++k) { const float X = H * (k / 4.f - 1.f), Z = Dish(X, Y) - Th * 0.5f; B.Add({ FVector(X, Y - 2., Z + 0.2), FVector(X, Y + 2., Z + 0.2), FVector(X, Y + 1.5, Z - 1.3), FVector(X, Y - 1.5, Z - 1.3) }); } Skin(M, B, Raw * 0.62f, 0.8f); }
		{
			TArray<TArray<FVector>> S;
			for (int32 k = 0; k <= 12; ++k) { const float A = PI * k / 12.f, X = -7.f * FMath::Cos(A), Z = -1.f - 6.2f * FMath::Sin(A); S.Add({ FVector(X, -10., Z), FVector(X, -4.6, Z), FVector(X * 1.07, -4.6, Z - 0.45), FVector(X * 1.07, -10., Z - 0.45) }); }
			Skin(M, S, Leather, 0.8f);
			M.Tube({ FVector(-6.5, 12., -1.4), FVector(-4., 12., -4.2), FVector(0., 12., -4.8), FVector(4., 12., -4.2), FVector(6.5, 12., -1.4) }, 1.05f, 9, Oak, 0.6f);
			Wind(M, -3.4f, 3.4f, 1.18f, 1.18f, 0.22f, Leather, 0.8f, 0.03f, 1.f, FVector(0., 12., -4.7));
		}
	}
}

UMaterialInterface* WRWeaponMesh::Material()
{
	static UMaterialInterface* Mat = nullptr;
	if (!Mat)
	{
		Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Wildreach/Materials/M_HeldWeapon.M_HeldWeapon"));
		if (!Mat)
		{
			UE_LOG(LogWildreach, Warning, TEXT("TOOLS M_HeldWeapon is missing (Tools/art/make_held_tool_material.py): weapons draw without their metal"));
			Mat = FWRToolMesh::Material();
		}
		if (Mat) Mat->AddToRoot();
	}
	return Mat;
}

UStaticMesh* WRWeaponMesh::Find(FName ItemId)
{
	using namespace WRWeaponMeshDetail;
	if (ItemId.IsNone()) return nullptr;
	static TMap<FName, UStaticMesh*> Kept;   // (rooted: one small mesh for each weapon seen)
	if (UStaticMesh** Had = Kept.Find(ItemId)) return *Had;
	const FWRItemDef* Def = FWRItemRegistry::Get().Find(ItemId);
	UStaticMesh* Mesh = nullptr;
	if (Def && Def->Slot == EWREquipSlot::Weapon && !FWRGathering::FindTool(ItemId) && Def->WeaponClass != TEXT("fists"))
	{
		const FMetal Of = MetalOf(Def->Metal);
		const FName Class = Def->WeaponClass.IsNone() ? FName(TEXT("sword")) : Def->WeaponClass;
		FWRToolMesh M;
		if (!Named(M, ItemId.ToString(), Of))
		{
			if (Class == TEXT("dagger")) Hilted(M, Of, -5.6f, 5.2f, 30.f, 3.5f, 0.8f, false);
			else if (Class == TEXT("greatsword")) Hilted(M, Of, -14.f, 13.6f, 116.f, 6.f, 1.12f, true);
			else if (Class == TEXT("spear")) Spear(M, Of);
			else if (Class == TEXT("axe")) Axe(M, Of);
			else if (Class == TEXT("pick_hammer")) PickHammer(M, Of);
			else if (Class == TEXT("great_hammer")) GreatHammer(M, Of);
			else if (Class == TEXT("scythe")) Scythe(M, Of, Of.Tier == 4 ? Yew * 1.4f : Ash, Of.Tier == 4 ? FLinearColor(0.035f, 0.042f, 0.07f) : Leather);
			else Hilted(M, Of, -6.2f, 5.f, 87.f, 5.f, 1.f, false);
		}
		Mesh = M.ToStaticMesh(GetTransientPackage(), Material());
		if (Mesh) Mesh->AddToRoot();
	}
	Kept.Add(ItemId, Mesh);
	return Mesh;
}

UStaticMesh* WRWeaponMesh::Shield()
{
	static UStaticMesh* Mesh = nullptr;
	if (!Mesh)
	{
		FWRToolMesh M;
		WRWeaponMeshDetail::Round(M);
		Mesh = M.ToStaticMesh(GetTransientPackage(), Material());
		if (Mesh) Mesh->AddToRoot();
	}
	return Mesh;
}

#if !UE_BUILD_SHIPPING
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

/** wr.WeaponRack [metres off] [cm apart] [turn] <id ...>: the named weapons stood in a row before the camera ("shield",
 *  "shieldback" for the shield; a ranged item by its id), to see the models for themselves. No ids: clears it. */
static FAutoConsoleCommandWithWorldAndArgs GWRWeaponRack(TEXT("wr.WeaponRack"), TEXT("Stand weapons in a row before the camera"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic([](const TArray<FString>& Args, UWorld* World)
{
	static TArray<TWeakObjectPtr<AActor>> Stood;
	for (const TWeakObjectPtr<AActor>& A : Stood) if (A.IsValid()) A->Destroy();
	Stood.Reset();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC || Args.Num() < 4) return;
	FVector Eye; FRotator Look;
	PC->GetPlayerViewPoint(Eye, Look);
	const float Off = FCString::Atof(*Args[0]) * 100.f, Apart = FCString::Atof(*Args[1]), Turn = FCString::Atof(*Args[2]);
	const FRotationMatrix View(Look);
	const FVector Ahead = View.GetUnitAxis(EAxis::X), Right = View.GetUnitAxis(EAxis::Y), Up = View.GetUnitAxis(EAxis::Z);
	const int32 N = Args.Num() - 3;
	for (int32 i = 0; i < N; ++i)
	{
		const FString Id = Args[i + 3];
		const bool bShield = Id.StartsWith(TEXT("shield"));
		const FWRItemDef* Def = FWRItemRegistry::Get().Find(FName(*Id));
		UStaticMesh* Mesh = bShield ? WRWeaponMesh::Shield() : WRWeaponMesh::Find(FName(*Id));
		if (!Mesh && Def) Mesh = WRRangedMesh::Find(Def->HeldMesh);
		UE_LOG(LogWildreach, Display, TEXT("RACK %s %s"), *Id, Mesh ? *Mesh->GetBoundingBox().GetSize().ToString() : TEXT("has no model"));
		if (!Mesh) continue;
		// Standing point up, its flat to the eye, then turned about its length.
		FQuat Q = FRotationMatrix::MakeFromXZ(Up, -Ahead).ToQuat();
		if (bShield) Q = FRotationMatrix::MakeFromZY(Id.EndsWith(TEXT("back")) ? Ahead : -Ahead, Up).ToQuat();
		Q = FQuat(Up, FMath::DegreesToRadians(Turn)) * Q;
		const FBox Box = Mesh->GetBoundingBox();
		const FVector At = Eye + Ahead * Off + Right * ((i - (N - 1) * 0.5f) * Apart) - Q.RotateVector(FVector(Box.GetCenter().X, 0., 0.));
		AStaticMeshActor* A = World->SpawnActor<AStaticMeshActor>(At, Q.Rotator());
		if (!A) continue;
		A->SetMobility(EComponentMobility::Movable);
		A->GetStaticMeshComponent()->SetStaticMesh(Mesh);
		A->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Stood.Add(A);
	}
}));
#endif
