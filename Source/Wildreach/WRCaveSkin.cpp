// The ground's side of the layers' rock (see WRCaveSkin.h).

#include "WRCaveSkin.h"
#include "WRCaveBuild.h"
#include "WRLand.h"
#include "WRTuning.h"

namespace WRCaveSkinImpl
{
	// (tuning read on the game thread, WRCaveSkin::Prepare: the workers only read these)
	bool GFlatDiagonal = true;
	bool GLip = true;

	/** The sample whose ground a lip shows at sample (I, J): itself, or where it is hidden (a cut sample has no surface of
	 *  its own) the nearest drawn one, so a hole's floor of lip doesn't fall back to the zone's bare ground. */
	FIntPoint GroundSample(const FWRLandDef* L, int32 I, int32 J)
	{
		if (L->HfSurfaceAt(I, J) != FWRLandDef::HfHidden) return FIntPoint(I, J);
		for (int32 R = 1; R <= 4; ++R)
		{
			int32 BestD = MAX_int32;
			FIntPoint Best(I, J);
			for (int32 dj = -R; dj <= R; ++dj) for (int32 di = -R; di <= R; ++di)
			{
				if (FMath::Max(FMath::Abs(di), FMath::Abs(dj)) != R || L->HfSurfaceAt(I + di, J + dj) == FWRLandDef::HfHidden) continue;
				if (di * di + dj * dj < BestD) { BestD = di * di + dj * dj; Best = FIntPoint(I + di, J + dj); }
			}
			if (BestD < MAX_int32) return Best;
		}
		return FIntPoint(I, J);
	}

	/** The land's own vertex data at a world point (bilinear from its four samples): colour (alpha its gloss) and layers. */
	void LandLook(const FWRLandDef* L, const FVector& P, const FVector& Nrm, FLinearColor& OutC, float OutMix[6])
	{
		const FVector2D M = L->ToMap(P);
		const float GX = (M.X - L->HfOrigin.X) / L->HfStep, GY = (M.Y - L->HfOrigin.Y) / L->HfStep;
		const int32 I0 = FMath::FloorToInt(GX), J0 = FMath::FloorToInt(GY);
		const float TX = GX - I0, TY = GY - J0;
		OutC = FLinearColor(0.f, 0.f, 0.f, 0.f);
		for (int32 m = 0; m < 6; ++m) OutMix[m] = 0.f;
		for (int32 c = 0; c < 4; ++c)
		{
			const FIntPoint GS = GroundSample(L, I0 + (c & 1), J0 + (c >> 1));
			const float Wt = ((c & 1) ? TX : 1.f - TX) * ((c >> 1) ? TY : 1.f - TY);
			float Rough = 0.9f;
			FLinearColor Gc = L->HfGround(GS.X, GS.Y, Nrm, Rough);
			Gc.A = 1.f - Rough;
			OutC += Gc * Wt;
			if (L->bLayered)
			{
				float Lm[6];
				L->HfLayers(GS.X, GS.Y, Lm);
				for (int32 m = 0; m < 6; ++m) OutMix[m] += Lm[m] * Wt;
			}
		}
	}
}

float WRCaveSkin::GroundZ(const FWRLandDef* L, float X, float Y)
{
	const FVector2D M = L->ToMap(FVector(X, Y, 0.f));
	if (!L->bHeightfield) return L->ToWorld(M, L->Height(M)).Z;
	const float FX = (M.X - L->HfOrigin.X) / L->HfStep, FY = (M.Y - L->HfOrigin.Y) / L->HfStep;
	const int32 I = FMath::FloorToInt(FX), J = FMath::FloorToInt(FY);
	const float TX = FX - I, TY = FY - J;
	const float A = L->HfSample(I, J), B = L->HfSample(I + 1, J), C = L->HfSample(I, J + 1), E = L->HfSample(I + 1, J + 1);
	// (A far-detail land splits each square on its flatter diagonal, WRLand BuildLodChunk; the others always on A-E.)
	const bool bAE = !(L->bLod && WRCaveSkinImpl::GFlatDiagonal) || FMath::Abs(A - E) <= FMath::Abs(B - C);
	float H;
	if (bAE) H = TX >= TY ? A + (B - A) * TX + (E - B) * TY : A + (C - A) * TY + (E - C) * TX;
	else H = TX + TY <= 1.f ? A + (B - A) * TX + (C - A) * TY : E + (C - E) * (1.f - TX) + (B - E) * (1.f - TY);
	return L->ToWorld(M, H).Z;
}

bool WRCaveSkin::LandDraws(const FWRLandDef* L, float X, float Y)
{
	if (!L) return false;
	const FVector2D M = L->ToMap(FVector(X, Y, 0.f));
	const float S = L->HfStep;
	const FVector2D G = (M - L->HfOrigin) / S;
	const int32 I = FMath::FloorToInt(G.X), J = FMath::FloorToInt(G.Y);
	for (int32 dj = 0; dj <= 1; ++dj) for (int32 di = 0; di <= 1; ++di)
	{
		if (L->HfSurfaceAt(I + di, J + dj) == FWRLandDef::HfHidden) return false;
	}
	return true;
}

bool WRCaveSkin::LandAround(const FWRLandDef* L, float X, float Y, float Reach)
{
	static const int32 Off[8][2] = { {1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1} };
	for (int32 d = 0; d < 8; ++d) if (!LandDraws(L, X + Off[d][0] * Reach, Y + Off[d][1] * Reach)) return false;
	return true;
}

void WRCaveSkin::Prepare()
{
	WRCaveSkinImpl::GFlatDiagonal = WRTune(TEXT("land.flatDiagonal"), 1.f) > 0.f;
	WRCaveSkinImpl::GLip = WRTune(TEXT("layers.lip"), 1.f) > 0.f;
}

bool WRCaveSkin::HasLip(const FWRLandDef* L)
{
	return L && L->bHeightfield && L->HfN > 1 && WRCaveSkinImpl::GLip;
}

void WRCaveSkin::SplitLip(const FWRLandDef* L, FWRCaveMesh& M, TArray<float>& Depth, const TArray<int32>& Faced, const FVector& ActorLoc)
{
	using namespace WRCaveSkinImpl;
	const bool bLip = HasLip(L);
	const bool bLook = M.UV1.Num() == M.Verts.Num();
	// > 0 inside the lip's band (from LipAbove over the ground's surface to LipDepth under it).
	const auto LipS = [](float D) { return FMath::Min(LipDepth - D, D + LipAbove); };
	TArray<int32> Tris, Lip;
	Tris.Reserve(Faced.Num());
	TMap<uint64, int32> Mids;
	const auto LerpPacked = [](const FColor& A, const FColor& B, float T)
	{
		return FColor(uint8(FMath::RoundToInt(FMath::Lerp(float(A.R), float(B.R), T))), uint8(FMath::RoundToInt(FMath::Lerp(float(A.G), float(B.G), T))),
			uint8(FMath::RoundToInt(FMath::Lerp(float(A.B), float(B.B), T))), uint8(FMath::RoundToInt(FMath::Lerp(float(A.A), float(B.A), T))));
	};
	// The vertex where an edge crosses LipDepth (made once per edge, so the triangles either side share it: no crack).
	const auto Mid = [&](int32 X, int32 Y)
	{
		const uint64 Key = (uint64(FMath::Min(X, Y)) << 32) | uint64(FMath::Max(X, Y));
		if (const int32* Found = Mids.Find(Key)) return *Found;
		const int32 Lo = FMath::Min(X, Y), Hi = FMath::Max(X, Y);
		const float SL = LipS(Depth[Lo]), SH = LipS(Depth[Hi]);
		const float T = FMath::Clamp(SL / (SL - SH), 0.f, 1.f);
		const int32 N = M.Verts.Num();
		M.Verts.Add(FMath::Lerp(M.Verts[Lo], M.Verts[Hi], T));
		M.Normals.Add(FMath::Lerp(M.Normals[Lo], M.Normals[Hi], T).GetSafeNormal());
		M.UVs.Add(FMath::Lerp(M.UVs[Lo], M.UVs[Hi], T));
		M.Colours.Add(LerpPacked(M.Colours[Lo], M.Colours[Hi], T));
		if (bLook)
		{
			M.UV1.Add(FMath::Lerp(M.UV1[Lo], M.UV1[Hi], T));
			M.UV2.Add(FMath::Lerp(M.UV2[Lo], M.UV2[Hi], T));
			M.UV3.Add(FMath::Lerp(M.UV3[Lo], M.UV3[Hi], T));
		}
		Depth.Add(FMath::Lerp(Depth[Lo], Depth[Hi], T));
		Mids.Add(Key, N);
		return N;
	};
	for (int32 t = 0; t + 2 < Faced.Num(); t += 3)
	{
		const int32 V[3] = { Faced[t], Faced[t + 1], Faced[t + 2] };
		if (!bLip) { Tris.Append(V, 3); continue; }
		bool bIn[3];
		for (int32 n = 0; n < 3; ++n) bIn[n] = LipS(Depth[V[n]]) >= 0.f;
		if (bIn[0] && bIn[1] && bIn[2]) { Lip.Append(V, 3); continue; }
		if (!bIn[0] && !bIn[1] && !bIn[2]) { Tris.Append(V, 3); continue; }
		int32 Lone = 0;
		for (int32 n = 0; n < 3; ++n) if (bIn[n] != bIn[(n + 1) % 3] && bIn[n] != bIn[(n + 2) % 3]) Lone = n;
		const int32 A = V[Lone], B = V[(Lone + 1) % 3], C = V[(Lone + 2) % 3];
		const int32 AB = Mid(A, B), AC = Mid(A, C);
		TArray<int32>& Own = bIn[Lone] ? Lip : Tris;
		TArray<int32>& Rest = bIn[Lone] ? Tris : Lip;
		Own.Append({ A, AB, AC });
		Rest.Append({ AB, B, C });
		Rest.Append({ AB, C, AC });
	}
	// The lip's vertices, triangle by triangle: UVs from above on ground, from the side on a steep face (map metres / 4,
	// as the land's), each triangle with corners of its own (projected two ways, a triangle smeared the texture across it).
	if (Lip.Num() > 0)
	{
		struct FLook { FLinearColor C; float Mix[6]; };
		TMap<int32, FLook> Looks;
		M.LipVerts.Reserve(Lip.Num());
		for (int32 t = 0; t + 2 < Lip.Num(); t += 3)
		{
			const int32 Tri[3] = { Lip[t], Lip[t + 1], Lip[t + 2] };
			const FVector Fn = FVector::CrossProduct(M.Verts[Tri[1]] - M.Verts[Tri[0]], M.Verts[Tri[2]] - M.Verts[Tri[0]]).GetSafeNormal();
			const int32 Proj = FMath::Abs(Fn.Z) >= 0.6f ? 0 : FMath::Abs(Fn.X) > FMath::Abs(Fn.Y) ? 1 : 2;
			for (const int32 V : Tri)
			{
				const FVector P = M.Verts[V] + ActorLoc;
				FLook* Lk = Looks.Find(V);
				if (!Lk)
				{
					FLook New;
					LandLook(L, P, M.Normals[V], New.C, New.Mix);
					Lk = &Looks.Add(V, New);
				}
				const FVector2D Mp = L->ToMap(P);
				const float Zm = float(P.Z) / 100.f;
				// (The land keeps its shore's wetness in the first UV's X where it has one, WRLand HfWet: the lip too.)
				const float Wet = L->HfWet(FMath::RoundToInt((Mp.X - L->HfOrigin.X) / L->HfStep), FMath::RoundToInt((Mp.Y - L->HfOrigin.Y) / L->HfStep));
				const FVector2D U = Wet >= 0.f ? FVector2D(Wet, 0.f) : Proj == 0 ? Mp / 4.f : Proj == 1 ? FVector2D(Mp.Y, Zm) / 4.f : FVector2D(Mp.X, Zm) / 4.f;
				M.LipTris.Add(M.LipVerts.Num());
				M.LipVerts.Add(M.Verts[V]);
				M.LipNormals.Add(M.Normals[V]);
				M.LipTangentX.Add(Proj == 1 ? FVector(0.f, 1.f, 0.f) : FVector(1.f, 0.f, 0.f));
				M.LipUV0.Add(U);
				M.LipColours.Add(Lk->C);
				M.LipUV1.Add(FVector2D(Lk->Mix[0], Lk->Mix[1]));
				M.LipUV2.Add(FVector2D(Lk->Mix[2], Lk->Mix[3]));
				M.LipUV3.Add(FVector2D(Lk->Mix[4], Lk->Mix[5]));
			}
		}
	}
	// Only the vertices the rock's triangles use, renumbered (the dropped ground skin's and the lip's left out).
	TArray<int32> Map;
	Map.Init(INDEX_NONE, M.Verts.Num());
	int32 Used = 0;
	for (int32& I : Tris)
	{
		if (Map[I] == INDEX_NONE) Map[I] = Used++;
		I = Map[I];
	}
	const auto Pack = [&Map, Used](auto& Arr)
	{
		using FElem = typename std::remove_reference_t<decltype(Arr)>::ElementType;
		if (Arr.Num() == 0) return;
		TArray<FElem> Kept;
		Kept.SetNum(Used);
		for (int32 i = 0; i < Map.Num() && i < Arr.Num(); ++i) if (Map[i] != INDEX_NONE) Kept[Map[i]] = Arr[i];
		Arr = MoveTemp(Kept);
	};
	Pack(M.Verts); Pack(M.Normals); Pack(M.UVs); Pack(M.Colours);
	Pack(M.UV1); Pack(M.UV2); Pack(M.UV3);
	M.Tris = MoveTemp(Tris);
}
