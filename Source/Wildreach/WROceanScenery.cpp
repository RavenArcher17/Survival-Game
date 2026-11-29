// The Ocean's landmarks, shrines' settings, camps, caves, the Drowned Hall and the decoration (cooks/biome-ocean.md
// 2.3-2.5, cooks/build-biome-ocean.md 2.2-2.5), modelled in code at real scale on the forest's FBuild.
#include "WROceanSceneryParts.h"
#include "WROceanLandParts.h"
#include "Wildreach.h"
#include "WRFx.h"
#include "WRTide.h"
#include "WRTuning.h"
#include "Components/PointLightComponent.h"
#include "Components/LightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "WRGraveLook.h"
#include "WRLand.h"
#include "EngineUtils.h"
#include "UObject/UObjectIterator.h"

namespace WROceanParts
{
	float FOcCtx::WRTideMeanZ() { return WRTide::MeanZ(); }

	// ------------------------------------------------------------------------------------------------ helpers

	/** A triangle of the code mesh seen from Toward's side (FWRToolMesh::Tri draws the side its winding's normal points to). */
	inline void OcTriToward(FBuild& B, const FVector& X, const FVector& Y, const FVector& Z, const FColor& C, const FVector& Toward)
	{
		if (FVector::DotProduct(FVector::CrossProduct(Y - X, Z - X), Toward - (X + Y + Z) / 3.f) >= 0.f) B.M.Tri(X, Y, Z, C, FVector2D(0, 0), FVector2D(1, 0), FVector2D(0, 1));
		else B.M.Tri(X, Z, Y, C, FVector2D(0, 0), FVector2D(0, 1), FVector2D(1, 0));
	}

	/** Whether a direction out of a room's middle (flat, unit) at radius R falls in one of its openings, Slack wider. */
	bool OcInOpening(const TArray<FOcOpening>& Open, const FVector& Dir, float R, float Slack)
	{
		for (const FOcOpening& O : Open)
		{
			const float Fwd = float(FVector::DotProduct(Dir, O.Dir));
			const float Lat = FMath::Abs(float(FVector::CrossProduct(O.Dir, Dir).Z)) * R;
			if (Fwd > 0.f && Lat < O.HalfW + Slack) return true;
		}
		return false;
	}

	/** A rock room seen from inside (a cave's or a Drowned Hall room's): a wall rising from its floor to the openings'
	 *  height (or half the room's), then a dome to H, jittered like water-cut limestone, every face toward the middle; the
	 *  wall is left open where a passage or the way in meets it (the passage's own walls close round the gap). Floor not
	 *  included. (The old shell was a dome from the floor up, faced outward: invisible from inside, sealed all round.) */
	void OcRoomShell(FBuild& B, const FVector& Centre, float R, float H, const FLinearColor& Col, float Jitter, const TArray<FOcOpening>& Open)
	{
		// The wall's rings: its foot, every opening's head (each opening is cut up to its own head), its top (the highest
		// head, or under half the room's height without openings); then four up the dome toward its crown.
		TArray<float> Zs = { 0.f };
		for (const FOcOpening& O : Open) Zs.AddUnique(FMath::RoundToFloat(FMath::Min(O.Top, H - 60.f)));
		if (Open.Num() == 0) Zs.Add(H * 0.45f);
		Zs.Sort();
		const int32 NWall = Zs.Num();
		const float WallH = Zs.Last();
		const int32 Sides = FMath::Clamp(FMath::CeilToInt(2.f * PI * R / 170.f), 16, 128);
		TArray<float> Rs;
		Rs.Init(1.f, NWall);
		for (int32 k = 1; k <= 4; ++k)
		{
			const float A = float(k) / 5.f * 0.5f * PI;
			Rs.Add(FMath::Cos(A));
			Zs.Add(WallH + (H - WallH) * FMath::Sin(A));
		}
		TArray<TArray<FVector>> P;
		for (int32 r = 0; r < Rs.Num(); ++r)
		{
			TArray<FVector>& Ring = P.AddDefaulted_GetRef();
			for (int32 s = 0; s < Sides; ++s)
			{
				const float T = float(s) / Sides * 2.f * PI;
				const float J = 1.f + Jitter * (B.Rand(r * 97 + s * 13) - 0.5f);
				const float Jz = r == 0 ? 0.f : (r < NWall ? 0.1f : 0.5f) * Jitter * (B.Rand(r * 31 + s * 7) - 0.5f);
				Ring.Add(Centre + FVector(FMath::Cos(T) * R * Rs[r] * J, FMath::Sin(T) * R * Rs[r] * J, Zs[r] * (1.f + Jz)));
			}
		}
		const FColor C = FWRToolMesh::Pack(Col, 0.9f);
		const FVector In = Centre + FVector(0, 0, H * 0.4f);
		for (int32 r = 0; r + 1 < P.Num(); ++r)
		{
			// (the wall's bands below an opening's head: left out across it, judged by the quad's middle)
			TArray<FOcOpening> Cut;
			if (r < NWall - 1) for (const FOcOpening& O : Open) if (O.Top >= Zs[r + 1] - 5.f) Cut.Add(O);
			for (int32 s = 0; s < Sides; ++s)
			{
				const int32 s1 = (s + 1) % Sides;
				if (Cut.Num())
				{
					const float Tm = (s + 0.5f) / Sides * 2.f * PI;
					if (OcInOpening(Cut, FVector(FMath::Cos(Tm), FMath::Sin(Tm), 0.f), R, 0.f)) continue;
				}
				OcTriToward(B, P[r][s], P[r][s1], P[r + 1][s1], C, In);
				OcTriToward(B, P[r][s], P[r + 1][s1], P[r + 1][s], C, In);
			}
		}
		const FVector Crown = Centre + FVector(0, 0, H);
		for (int32 s = 0; s < Sides; ++s) OcTriToward(B, P.Last()[s], P.Last()[(s + 1) % Sides], Crown, C, Centre);
	}

	/** Collision for a room: a ring of wall boxes (one every 2 m or so) and its roof, the ring left open where its openings
	 *  are (the passages' side walls close it), a lintel over an opening lower than the room. */
	void OcRoomCollision(FBuild& B, const FVector& Centre, float R, float H, const TArray<FOcOpening>& Open, bool bUnderGround)
	{
		// Under the ground (a buried cave's room): the ground is its roof where it comes down over it, so no box stands up
		// through the ground there (on the Blowhole Shelf the grotto's roof boxes stood 1 m out of the shelf, unseen).
		const auto Ceil = [&](float X, float Y) { return bUnderGround ? FMath::Min(H + 60.f, B.G(X, Y, Centre.Z + H + 1.0e6f) - 20.f - float(Centre.Z)) : H + 60.f; };
		const int32 N = FMath::Max(14, FMath::CeilToInt(2.f * PI * R / 200.f));
		for (int32 i = 0; i < N; ++i)
		{
			const float A = (i + 0.5f) / N * 2.f * PI;
			const FVector Dir(FMath::Cos(A), FMath::Sin(A), 0.f);
			if (OcInOpening(Open, Dir, R + 60.f, 100.f)) continue;
			const FVector At = Centre + Dir * (R + 60.f);
			const float Top = Ceil(At.X, At.Y);
			if (Top < 60.f) continue;
			B.Box(At + FVector(0, 0, (Top - 60.f) * 0.5f), FVector(60.f, PI * R / N + 30.f, (Top + 60.f) * 0.5f), FRotator(0.f, FMath::RadiansToDegrees(A), 0.f));
		}
		for (const FOcOpening& O : Open)
		{
			const FVector At = Centre + O.Dir * (R + 60.f);
			const float Top = Ceil(At.X, At.Y);
			if (Top - O.Top < 40.f) continue;
			B.Box(At + FVector(0, 0, (O.Top + Top) * 0.5f), FVector(60.f, O.HalfW + 160.f, (Top - O.Top) * 0.5f), FRotator(0.f, O.Dir.Rotation().Yaw, 0.f));
		}
		if (Ceil(Centre.X, Centre.Y) < H + 60.f) return;
		// The roof: slabs kept inside the room's round (square ones of its width reached into the rooms beside it, as the
		// Air Dome's into the King's Tower and the Archive at its rim).
		for (int32 k = 0; k < 2; ++k)
		{
			B.Box(Centre + FVector(0, 0, H + 60.f), FVector(R * 0.62f, R * 0.62f, 60.f), FRotator(0.f, 45.f * k, 0.f));
			B.Box(Centre + FVector(0, 0, H * 0.8f + 60.f), FVector(R * 0.5f, R * 0.5f, 60.f), FRotator(0.f, 22.5f + 45.f * k, 0.f));
		}
	}

	/** A room's floor's collision, round (a square box's corners stood out under passages leaving at another height):
	 *  a square to 0.45 of its radius, a ring of slabs to 0.76 and an outer ring to its wall, the outer ring left open
	 *  where its openings are (under each the floor runs on to where its passage starts, 0.85 of the way out, and no
	 *  further: a passage leaving at another height falls or climbs from there). */
	void OcRoomFloor(FBuild& B, const FVector& Centre, float R, const TArray<FOcOpening>& Open)
	{
		B.Box(Centre - FVector(0, 0, 40.f), FVector(R * 0.45f, R * 0.45f, 40.f));
		for (int32 Ring = 0; Ring < 2; ++Ring)
		{
			const float R0 = Ring == 0 ? R * 0.4f : R * 0.75f, R1 = Ring == 0 ? R * 0.77f : R + 20.f;
			const int32 N = FMath::Max(12, FMath::CeilToInt(2.f * PI * R1 / 220.f));
			for (int32 i = 0; i < N; ++i)
			{
				const float A = (i + 0.5f) / N * 2.f * PI;
				const FVector Dir(FMath::Cos(A), FMath::Sin(A), 0.f);
				if (Ring == 1 && OcInOpening(Open, Dir, R * 0.9f, 60.f)) continue;
				B.Box(Centre + Dir * ((R0 + R1) * 0.5f) - FVector(0, 0, 40.f), FVector((R1 - R0) * 0.5f, PI * R1 / N + 25.f, 40.f), FRotator(0.f, FMath::RadiansToDegrees(A), 0.f));
			}
		}
		for (const FOcOpening& O : Open) B.Box(Centre + O.Dir * (R * 0.805f) - FVector(0, 0, 40.f), FVector(R * 0.055f + 5.f, O.HalfW + 60.f, 40.f), FRotator(0.f, O.Dir.Rotation().Yaw, 0.f));
	}

	/** A passage between two floor points (local): a rock tube seen from inside (a flat floor, walls, a low vault), HalfW
	 *  across, its roof Ha over A's floor and Hb over B's, widened by FlareA / FlareB over its last 2 m at each end (so it
	 *  covers the opening it meets in a room's wall); collision: floor, sides and roof. Jitter 0 for laid stone. */
	void OcPassage(FBuild& B, const FVector& A, const FVector& Bp, float HalfW, float Ha, float Hb, const FLinearColor& Col, float Jitter, float FlareA, float FlareB)
	{
		const FVector D = Bp - A;
		const float L = float(D.Size2D());
		if (L < 50.f) return;
		const FVector Fl = FVector(D.X, D.Y, 0.f) / L, Side(-Fl.Y, Fl.X, 0.f);
		const int32 Stations = FMath::Max(2, FMath::CeilToInt(L / 260.f) + 1);
		const FColor C = FWRToolMesh::Pack(Col, 0.92f);
		// The cross-section (across, up as a share of the height), round from the floor's left edge to its right.
		static const float Prof[][2] = { { -1.f, 0.f }, { -1.04f, 0.45f }, { -0.88f, 0.82f }, { -0.42f, 1.f }, { 0.42f, 1.f }, { 0.88f, 0.82f }, { 1.04f, 0.45f }, { 1.f, 0.f } };
		const int32 NP = UE_ARRAY_COUNT(Prof);
		TArray<TArray<FVector>> Rings;
		TArray<FVector> Axis;
		for (int32 i = 0; i < Stations; ++i)
		{
			const float T = float(i) / (Stations - 1), S = T * L;
			const FVector P = A + D * T;
			const float H = FMath::Lerp(Ha, Hb, T);
			const bool bEnd = i == 0 || i == Stations - 1;
			const float W = HalfW + FlareA * FMath::Max(0.f, 1.f - S / 200.f) + FlareB * FMath::Max(0.f, 1.f - (L - S) / 200.f);
			TArray<FVector>& Ring = Rings.AddDefaulted_GetRef();
			if (Jitter <= 0.f)
			{
				// (laid stone, look round 4: walls straight up to the springing, a round vault over them)
				const float Hs = FMath::Max(60.f, H - W);
				Ring.Add(P - Side * W);
				Ring.Add(P - Side * W + FVector(0, 0, Hs));
				for (int32 a = 1; a < 10; ++a) { const float Th = PI - PI * a / 10.f; Ring.Add(P + Side * (FMath::Cos(Th) * W) + FVector(0, 0, Hs + FMath::Sin(Th) * FMath::Min(W, H - Hs))); }
				Ring.Add(P + Side * W + FVector(0, 0, Hs));
				Ring.Add(P + Side * W);
				Axis.Add(P + FVector(0, 0, H * 0.45f));
				continue;
			}
			for (int32 k = 0; k < NP; ++k)
			{
				const float Jl = bEnd ? 1.f : 1.f + Jitter * (B.Rand(i * 37 + k * 11) - 0.5f);
				const float Jh = bEnd || Prof[k][1] == 0.f ? 1.f : 1.f + 0.6f * Jitter * (B.Rand(i * 53 + k * 5) - 0.5f);
				Ring.Add(P + Side * (Prof[k][0] * W * Jl) + FVector(0, 0, Prof[k][1] * H * Jh));
			}
			Axis.Add(P + FVector(0, 0, H * 0.45f));
		}
		const int32 NR = Rings[0].Num();
		for (int32 i = 0; i + 1 < Stations; ++i)
		{
			const FVector Mid = (Axis[i] + Axis[i + 1]) * 0.5f;
			for (int32 k = 0; k < NR; ++k)
			{
				const int32 k1 = (k + 1) % NR;     // (the last band closes the floor)
				OcTriToward(B, Rings[i][k], Rings[i][k1], Rings[i + 1][k1], C, Mid);
				OcTriToward(B, Rings[i][k], Rings[i + 1][k1], Rings[i + 1][k], C, Mid);
			}
		}
		const float Hm = FMath::Max(Ha, Hb);
		B.SegBox(A - FVector(0, 0, 40.f), Bp - FVector(0, 0, 40.f), HalfW + 60.f, 40.f);
		for (int32 sd = -1; sd <= 1; sd += 2) B.SegBox(A + Side * sd * (HalfW + 60.f) + FVector(0, 0, Ha * 0.5f), Bp + Side * sd * (HalfW + 60.f) + FVector(0, 0, Hb * 0.5f), 60.f, Hm * 0.5f + 60.f);
		B.SegBox(A + FVector(0, 0, Ha + 50.f), Bp + FVector(0, 0, Hb + 50.f), HalfW + 120.f, 50.f);
		OcNoteWay(B, A + FVector(0, 0, 110.f), Bp + FVector(0, 0, 110.f));
	}

	/** The ways a swimmer or walker should get through (each passage's floor line), kept per actor for wr.OceanPass. */
	TMap<TWeakObjectPtr<AActor>, TArray<FVector>>& OcWays() { static TMap<TWeakObjectPtr<AActor>, TArray<FVector>> W; return W; }
	void OcNoteWay(FBuild& B, const FVector& LocalA, const FVector& LocalB)
	{
		TArray<FVector>& W = OcWays().FindOrAdd(B.Act);
		W.Add(B.T.TransformPosition(LocalA));
		W.Add(B.T.TransformPosition(LocalB));
	}

	/** A rock mound seen from outside (the Pearl Cave's reef outcrop, Siren's Hollow's headland): a lumpy dome. */
	void OcMoundOutward(FBuild& B, const FVector& Base, float R, float H, const FLinearColor& Col, int32 Seed)
	{
		TArray<FVector> Prof;
		for (int32 i = 0; i <= 8; ++i)
		{
			const float T = i / 8.f;
			const float Rr = R * FMath::Sqrt(FMath::Max(0.f, 1.f - T * T)) * (0.92f + 0.16f * B.Rand(i + Seed));
			Prof.Add(FVector(T, FMath::Max(20.f, Rr), FMath::Max(20.f, Rr * (0.85f + 0.2f * B.Rand(i * 3 + Seed)))));
		}
		// (no caps: its flat underside was the Air Dome's ceiling, under the vault)
		B.M.Lathe(Base - FVector(0, 0, 200.f), FVector::UpVector, H + 200.f, Prof, 18, Col, 0.92f, 0.f, float(Seed % 50 + 1), false);
	}

	// ------------------------------------------------------------------------------------------------ made shapes

	/** A shape made by Tools/art/ocean_meshes.py (/Game/Art/Gen), or null (said once) if it isn't there. */
	UStaticMesh* OcGenMesh(const TCHAR* Name)
	{
		static TMap<FString, TWeakObjectPtr<UStaticMesh>> Cache;
		static TSet<FString> Missing;
		if (const TWeakObjectPtr<UStaticMesh>* Found = Cache.Find(Name)) if (Found->IsValid()) return Found->Get();
		if (Missing.Contains(Name)) return nullptr;
		UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Art/Gen/%s.%s"), Name, Name));
		if (!M) { Missing.Add(Name); UE_LOG(LogWildreach, Warning, TEXT("OCEAN scenery: /Game/Art/Gen/%s is missing (Tools/art/ocean_meshes.py); the place keeps its plain shape"), Name); return nullptr; }
		Cache.Add(Name, M);
		return M;
	}

	/** The rock material (M_Rock, world-projected: its texture is about 0.03 of its tint, so a pale stone wants 4-7) in
	 *  a tint, one instance per tint for every place (they batch). */
	UMaterialInterface* OcRockMat(const FLinearColor& Tint)
	{
		static TMap<FString, TWeakObjectPtr<UMaterialInterface>> Cache;
		const FString Key = Tint.ToString();
		if (const TWeakObjectPtr<UMaterialInterface>* Found = Cache.Find(Key)) if (Found->IsValid()) return Found->Get();
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_Rock.M_Rock"));
		if (!Base) return nullptr;
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, GetTransientPackage());
		M->SetVectorParameterValue(TEXT("Tint"), Tint);
		M->AddToRoot();
		Cache.Add(Key, M);
		return M;
	}
	/** A boulder of the rock set (as FBuild::Rock: fitted to Size, its bottom at Base sunk Sink, turned) drawn as an
	 *  instance of one part per rock and tint on the piece (the decoration's 963 granite boulders were a component each). */
	void OcRockInst(FOcCtx& C, int32 Which, const FVector& Size, const FVector& Base, const FRotator& Rot, const FLinearColor& Tint, bool bCollide, float Sink, const FSurf* KitSurf)
	{
		UStaticMesh* Mesh = RockMesh(Which + C.B.Seed);
		if (!Mesh || (C.B.bServer && !bCollide)) return;
		const FString Key = FString::Printf(TEXT("rock|%s|%s|%d"), *Mesh->GetName(), KitSurf ? *FString::Printf(TEXT("kit%.3f%.3f%.3f%.1f"), KitSurf->Color.R, KitSurf->Color.G, KitSurf->Color.B, KitSurf->Pattern) : *Tint.ToString(), bCollide ? 1 : 0);
		UInstancedStaticMeshComponent*& Part = C.GenParts.FindOrAdd(Key);
		if (!Part)
		{
			Part = NewObject<UInstancedStaticMeshComponent>(C.A);
			Part->SetStaticMesh(Mesh);
			Part->SetupAttachment(C.A->GetRootComponent());
			if (!C.B.bServer && KitSurf) { if (UMaterialInterface* Tinted = FWRBuildLook::Material(EWRLookMat::Tinted)) Part->SetMaterial(0, Tinted); Part->SetNumCustomDataFloats(10); }
			else if (!C.B.bServer) if (UMaterialInterface* Mat = OcRockMat(Tint)) Part->SetMaterial(0, Mat);
			Part->SetCollisionProfileName(bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
			Part->SetCanEverAffectNavigation(false);
			Part->SetCullDistances(0, int32(C.B.Cull));
			Part->SetCachedMaxDrawDistance(C.B.Cull);
			Part->RegisterComponent();
		}
		const FBox Bx = Mesh->GetBoundingBox();
		const FVector S = Bx.GetSize();
		const FVector Scale(Size.X / FMath::Max(1.f, float(S.X)), Size.Y / FMath::Max(1.f, float(S.Y)), Size.Z / FMath::Max(1.f, float(S.Z)));
		const FVector At = Base + Rot.RotateVector(FVector(-Bx.GetCenter().X * Scale.X, -Bx.GetCenter().Y * Scale.Y, -Bx.Min.Z * Scale.Z - Sink));
		const int32 I = Part->AddInstance(FTransform(Rot, At, Scale), false);
		if (KitSurf && !C.B.bServer)
		{
			const float Data[10] = { FWRBuildLook::Hash01(C.B.T.TransformPosition(At), 17), 2.f, 1.f, KitSurf->Color.R, KitSurf->Color.G, KitSurf->Color.B, KitSurf->Metal, KitSurf->Rough, KitSurf->Glow, KitSurf->Pattern };
			Part->SetCustomData(I, Data, true);
		}
	}

	/** A made shape on this piece at a local point, turned, at its own size times Scale, in M_Rock tinted (Kit: the
	 *  look kit's material as S instead); it collides as its own shape when asked (every machine), drawn as far as the
	 *  piece. Null if the shape isn't there. */
	bool OcGen(FOcCtx& C, const TCHAR* Name, const FVector& At, const FRotator& Rot, const FVector& Scale, const FLinearColor& Tint, bool bCollide, const FSurf* KitSurf, bool bShadow)
	{
		UStaticMesh* Mesh = OcGenMesh(Name);
		if (!Mesh) return false;
		if (C.B.bServer && !bCollide) return true;
		// One instanced part per shape, material and collision on the piece (a kit-material shape reads its look from
		// its instance's data, as a kit block does).
		const FString Key = FString::Printf(TEXT("%s|%s|%d|%d"), Name, KitSurf ? *FString::Printf(TEXT("kit%.3f%.3f%.3f%.1f"), KitSurf->Color.R, KitSurf->Color.G, KitSurf->Color.B, KitSurf->Pattern) : *Tint.ToString(), bCollide ? 1 : 0, bShadow ? 1 : 0);
		UInstancedStaticMeshComponent*& Part = C.GenParts.FindOrAdd(Key);
		if (!Part)
		{
			Part = NewObject<UInstancedStaticMeshComponent>(C.A);
			Part->SetStaticMesh(Mesh);
			Part->SetupAttachment(C.A->GetRootComponent());
			if (!C.B.bServer)
			{
				if (KitSurf) { if (UMaterialInterface* Tinted = FWRBuildLook::Material(EWRLookMat::Tinted)) Part->SetMaterial(0, Tinted); Part->SetNumCustomDataFloats(10); }
				else if (UMaterialInterface* Mat = OcRockMat(Tint)) for (int32 m = 0; m < FMath::Max(1, Part->GetNumMaterials()); ++m) Part->SetMaterial(m, Mat);
			}
			Part->SetCollisionProfileName(bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
			Part->SetCanEverAffectNavigation(false);
			Part->SetCastShadow(bShadow);
			Part->SetCullDistances(0, int32(C.B.Cull));
			Part->SetCachedMaxDrawDistance(C.B.Cull);
			Part->RegisterComponent();
		}
		const int32 I = Part->AddInstance(FTransform(Rot, At, Scale), false);
		if (KitSurf && !C.B.bServer)
		{
			const float Data[10] = { FWRBuildLook::Hash01(C.B.T.TransformPosition(At), 17), 2.f, 1.f, KitSurf->Color.R, KitSurf->Color.G, KitSurf->Color.B, KitSurf->Metal, KitSurf->Rough, KitSurf->Glow, KitSurf->Pattern };
			Part->SetCustomData(I, Data, true);
		}
		return true;
	}

	/** (look round 3) A made rock carrying its own colours (ocean_meshes.py save_coloured: beds, joints, the tide's wet and
	 *  weed, whitewash, lichen) drawn in the caves' M_CaveRock, the MW rock's grain and bumps over it (the kit's rock
	 *  pattern drew the stacks as smooth clay). A static mesh part each (M_CaveRock is made for the caves' meshes, not for
	 *  instancing: on an instanced part it drew the engine's grey), drawn as far as the piece. */
	bool OcGenRock(FOcCtx& C, const TCHAR* Name, const FVector& At, const FRotator& Rot, const FVector& Scale, bool bCollide, bool bShadow)
	{
		UStaticMesh* Mesh = OcGenMesh(Name);
		if (!Mesh) return false;
		if (C.B.bServer && !bCollide) return true;
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(C.A);
		Part->SetStaticMesh(Mesh);
		Part->SetupAttachment(C.A->GetRootComponent());
		Part->SetRelativeTransform(FTransform(Rot, At, Scale));
		// (M_OceanRock: ocean_meshes.py ocean_rock_material, the colour near 1x; the caves' M_CaveRock if it is missing)
		static UMaterialInterface* CaveRock = [] { UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Gen/M_OceanRock.M_OceanRock")); return M ? M : LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_CaveRock.M_CaveRock")); }();
		if (!C.B.bServer && CaveRock) for (int32 m = 0; m < FMath::Max(1, Part->GetNumMaterials()); ++m) Part->SetMaterial(m, CaveRock);
		Part->SetCollisionProfileName(bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
		Part->SetCanEverAffectNavigation(false);
		Part->SetCastShadow(bShadow);
		Part->SetCachedMaxDrawDistance(C.B.Cull);
		Part->RegisterComponent();
		return true;
	}

	/** (look round 2) The bearing (local yaw, degrees) of the open sea from a point: of 16 bearings, the one whose ground
	 *  lies deepest out to Reach (a stack's seaward faces carry its wave-cut notch: the mesh's +X). */
	float OcSeaYaw(FBuild& B, const FVector& At, float Reach)
	{
		float Best = 0.f, BestG = 1.0e9f;
		for (int32 k = 0; k < 16; ++k)
		{
			const FVector Dir = FRotator(0.f, k * 22.5f, 0.f).Vector();
			float Gs = 0.f;
			for (int32 s = 1; s <= 3; ++s) { const FVector Q = At + Dir * (Reach * s / 3.f); Gs += B.G(Q.X, Q.Y, -1.0e5f); }
			if (Gs < BestG) { BestG = Gs; Best = k * 22.5f; }
		}
		return Best;
	}

	/** (look round 2) The sea-pinks' turf over a broken stack's flat middle (its made cap skin followed the broken rim and
	 *  stood up in green blades): low tussocks round Centre (local) within R at Z, a few pink with flowers. */
	void OcTurfTop(FOcCtx& C, const FVector& Centre, float R, int32 Seed)
	{
		FBuild& B = C.B;
		const FSurf Turf = OcTurf(), Dark = FSurf::Cloth(OcSRGB(0x5E, 0x70, 0x3A) * 0.5f), Pink = FSurf::Cloth(OcSRGB(0xE0, 0x9A, 0xB0) * 0.55f);
		const int32 N = FMath::Clamp(int32(R / 22.f), 6, 22);
		for (int32 t = 0; t < N; ++t)
		{
			const float A = 360.f * B.Rand(Seed + t * 7), D = R * FMath::Sqrt(B.Rand(Seed + t * 11));
			const float Sz = 50.f + 70.f * B.Rand(Seed + t * 13);
			const FVector P = Centre + FRotator(0.f, A, 0.f).Vector() * D;
			B.K.Add(t % 3 ? Turf : Dark, FVector(Sz, Sz * (0.7f + 0.3f * B.Rand(t + Seed)), Sz * 0.45f), P, FRotator(0.f, A, 0.f), EWRLookMesh::Sphere);
			if (t % 4 == 1) B.K.Add(Pink, FVector(Sz * 0.5f, Sz * 0.45f, Sz * 0.28f), P + FVector(0, 0, Sz * 0.16f), FRotator(0.f, A, 0.f), EWRLookMesh::Sphere);
		}
	}

	/** (look round 4) Siren's Hollow's headland: the land's ground over the cave's great hall (a cliffed mesa laid in rock
	 *  by round_ground.mjs rockHeadland) with crags of the stacks' rock round its foot (SM_OceanStack_C in its own colours,
	 *  from the sea up through the ground); none in the way in or the sea way, none into the hall (its ellipsoid under the
	 *  ground, a margin round it). (The slabs on its top and the ledges jutting from its flanks read as tabs stuck on once
	 *  the ground had beds of its own: gone.) */
	void OcSirensHeadland(FOcCtx& C, const FWROceanData::FCave* Cv)
	{
		FBuild& B = C.B;
		const FWRLandDef* SL = nullptr;
		const FWRLandCave* SC = Cv ? WRLand::FindCave(Cv->LandCave, &SL) : nullptr;
		if (!SC || !SL) return;
		const FWRLandCaveShape* SHall = SC->Shapes.FindByPredicate([](const FWRLandCaveShape& S) { return S.Kind == 1; });
		if (!SHall) return;
		const float Ya = FMath::DegreesToRadians(SHall->Yaw), Ca = FMath::Cos(Ya), Sa = FMath::Sin(Ya);
		const auto InHall = [&](const FVector& W, float Margin)
		{
			const FVector2D M = SL->ToMap(W);
			const float Zm = (float(W.Z) - float(SL->Origin.Z)) / 100.f;
			const float Dx = float(M.X - SHall->C.X), Dy = float(M.Y - SHall->C.Y);
			const float U = (Dx * Ca + Dy * Sa) / (SHall->R.X + Margin), V = (-Dx * Sa + Dy * Ca) / (SHall->R.Y + Margin), Wz = (Zm - float(SHall->C.Z)) / (SHall->H + Margin);
			return U * U + V * V + Wz * Wz < 1.f && Zm > float(SHall->C.Z) - Margin;
		};
		// the ways out (the way in's and the sea way's points), kept clear
		TArray<FVector2D> SWays;
		for (const FWRLandCaveShape& S : SC->Shapes) if (S.Kind == 0) for (const FVector4f& Q : S.P) SWays.Add(FVector2D(Q.X, Q.Y));
		SWays.Add(FVector2D(SC->Mouth));
		const auto NearWay = [&](const FVector2D& M) { for (const FVector2D& Wm : SWays) if (FVector2D::Distance(M, Wm) < 13.f) return true; return false; };
		const float Sea = C.SeaZ();
		int32 Placed = 0;
		for (int32 k = 0; k < 40; ++k)
		{
			const float A = 2.f * PI * (k + 0.6f * B.Rand(k * 7 + 1)) / 40.f;
			const float Rr = 0.35f + 1.05f * B.Rand(k * 11 + 2);
			const FVector2D Off(FMath::Cos(A) * SHall->R.X * Rr, FMath::Sin(A) * SHall->R.Y * Rr);
			const FVector2D M = FVector2D(SHall->C) + FVector2D(Off.X * Ca - Off.Y * Sa, Off.X * Sa + Off.Y * Ca);
			if (NearWay(M)) continue;
			const FVector Wg = SL->ToWorld(M, 0.f);
			const FVector Lp = C.L(Wg);
			const float G = B.G(Lp.X, Lp.Y, -1.0e7f);
			if (G < Sea + 120.f) continue;                                   // (the dome only, not the flats round it)
			const FVector Ground = C.A->GetActorTransform().TransformPosition(FVector(Lp.X, Lp.Y, G));
			if (Rr > 1.0f && !InHall(Ground - FVector(0, 0, 200.f), 2.f) && !InHall(FVector(Ground.X, Ground.Y, C.A->GetActorTransform().TransformPosition(FVector(0, 0, Sea)).Z), 2.f))
			{
				// a crag off the hall: from the sea up through the ground, standing 3-7 m out of it
				const float Up = 300.f + 400.f * B.Rand(k * 13 + 3), Wd = 0.55f + 0.5f * B.Rand(k * 17 + 4);
				const FVector Sc(Wd, Wd * (0.8f + 0.3f * B.Rand(k)), FMath::Max(0.3f, (G + Up - Sea) / 1275.f));
				OcGenRock(C, TEXT("SM_OceanStack_C"), FVector(Lp.X, Lp.Y, Sea), FRotator(0.f, 360.f * B.Rand(k * 19 + 5), 0.f), Sc, true, true);
				++Placed;
			}
		}
		UE_LOG(LogWildreach, Log, TEXT("OCEAN Siren's headland: %d crags"), Placed);
	}

	/** (look round 5) A made shape carrying its own colours (ocean_meshes.py: kelp, clams, the whale fall, the wrecks, the
	 *  market, mangroves, boulders...) drawn in M_OceanPaint (two-sided, its glow where the colour's alpha is low) or, Mat 1,
	 *  M_OceanRock, or, Mat 2, M_OceanKelp (the paint swaying in the swell); one instanced part per shape on the piece (the decor's thousand kelp are one part a cell), drawn as far
	 *  as Cull (the piece's when 0). */
	bool OcGenPaint(FOcCtx& C, const TCHAR* Name, const FVector& At, const FRotator& Rot, const FVector& Scale, bool bCollide, bool bShadow, int32 Mat, float Cull)
	{
		UStaticMesh* Mesh = OcGenMesh(Name);
		if (!Mesh) return false;
		if (C.B.bServer && !bCollide) return true;
		const FString Key = FString::Printf(TEXT("%s|paint%d|%d|%d"), Name, Mat, bCollide ? 1 : 0, bShadow ? 1 : 0);
		UInstancedStaticMeshComponent*& Part = C.GenParts.FindOrAdd(Key);
		if (!Part)
		{
			Part = NewObject<UInstancedStaticMeshComponent>(C.A);
			Part->SetStaticMesh(Mesh);
			Part->SetupAttachment(C.A->GetRootComponent());
			static UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Gen/M_OceanPaint.M_OceanPaint"));
			static UMaterialInterface* RockM = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Gen/M_OceanRock.M_OceanRock"));
			static UMaterialInterface* KelpM = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Gen/M_OceanKelp.M_OceanKelp"));
			UMaterialInterface* M = Mat == 1 ? RockM : Mat == 2 && KelpM ? KelpM : Paint;
			if (!C.B.bServer && M) for (int32 m = 0; m < FMath::Max(1, Part->GetNumMaterials()); ++m) Part->SetMaterial(m, M);
			Part->SetCollisionProfileName(bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
			Part->SetCanEverAffectNavigation(false);
			Part->SetCastShadow(bShadow);
			const float Reach = Cull > 0.f ? Cull : C.B.Cull;
			Part->SetCullDistances(0, int32(Reach));
			Part->SetCachedMaxDrawDistance(Reach);
			if (Mat == 2) Part->SetWorldPositionOffsetDisableDistance(int32(WRTune(TEXT("oceanWorld.kelpSwayReach"), 5000.f)));   // (the far kelp stands still)
			Part->RegisterComponent();
		}
		Part->AddInstance(FTransform(Rot, At, Scale), false);
		return true;
	}

	/** (look round 5) A giant kelp plant (SM_OceanKelp_A/B, 10 m as made; _Tall 26 m, the Cathedral's): its holdfast on the
	 *  floor at Floor (local), stretched to stand Height or to 30 cm under the sea, its canopy along the drift (Yaw); the old
	 *  stipe of tubes where the shapes aren't there. */
	void OcKelpPlant(FOcCtx& C, const FVector& Floor, float Height, float Yaw, int32 Seed, bool bTall)
	{
		FBuild& B = C.B;
		const float Sea = C.SeaZ();
		const float H = FMath::Max(150.f, FMath::Min(Height, Sea - 30.f - float(Floor.Z)));
		const TCHAR* Name = bTall ? TEXT("SM_OceanKelp_Tall") : (Seed % 2 ? TEXT("SM_OceanKelp_A") : TEXT("SM_OceanKelp_B"));
		const float Made = bTall ? 2600.f : 1000.f, Wd = 0.8f + 0.45f * B.Rand(Seed * 7 + 1);
		if (!OcGenPaint(C, Name, Floor - FVector(0, 0, 8.f), FRotator(0.f, Yaw, 0.f), FVector(Wd, Wd, H / Made), false, false, 2, WRTune(TEXT("oceanWorld.kelpCull"), 9000.f)))
			OcKelpStipe(B, Floor, Height, Yaw, Seed, Sea);
	}

	/** (look round 5) A giant clam (SM_OceanClam_Blue/Green/Purple: 1 m long as made, its lower third in the sand) at Base
	 *  (local, on the sand), turned Yaw, Scale its size; the kit's clam where the shapes aren't there. */
	void OcClamMade(FOcCtx& C, const FVector& Base, float Yaw, float Scale, int32 Seed)
	{
		static const TCHAR* Names[3] = { TEXT("SM_OceanClam_Blue"), TEXT("SM_OceanClam_Green"), TEXT("SM_OceanClam_Purple") };
		const float S = Scale * (0.6f + 0.3f * C.B.Rand(Seed * 3 + 2));
		if (!OcGenPaint(C, Names[FMath::Abs(Seed) % 3], Base - FVector(0, 0, 4.f * S), FRotator(4.f * (C.B.Rand(Seed) - 0.5f), Yaw, 6.f * (C.B.Rand(Seed + 1) - 0.5f)), FVector(S), false, false, false, 0.f))
			OcClam(C.B, Base, Yaw, Scale);
	}

	/** (look round 5) A red mangrove thicket: the tree (SM_OceanMangrove_A/B, 6 m as made) at Base (local, its trunk's
	 *  mud), Scale its size, and two smaller ones beside it where the ground's still low; collision on the trunks. The
	 *  Swamp border's decor and the Mangrove Mouth both stand theirs so. */
	void OcMangrove(FOcCtx& C, const FVector& Base, float Yaw, float Scale, int32 Seed, bool bThicket)
	{
		FBuild& B = C.B;
		const int32 N = bThicket ? 3 : 1;
		for (int32 t = 0; t < N; ++t)
		{
			FVector P = Base;
			float S = Scale;
			if (t > 0)
			{
				const float A = 360.f * B.Rand(Seed * 11 + t * 7), D = (320.f + 220.f * B.Rand(Seed * 13 + t)) * Scale;
				P = Base + FRotator(0.f, A, 0.f).Vector() * D;
				P.Z = B.G(P.X, P.Y, Base.Z);
				if (FMath::Abs(P.Z - Base.Z) > 150.f) continue;
				S = Scale * (0.55f + 0.3f * B.Rand(Seed * 17 + t));
			}
			const TCHAR* Name = (Seed + t) % 2 ? TEXT("SM_OceanMangrove_A") : TEXT("SM_OceanMangrove_B");
			if (!OcGenPaint(C, Name, P - FVector(0, 0, 15.f * S), FRotator(0.f, Yaw + 137.f * t, 0.f), FVector(S), false, true, false, 0.f)) return;
			B.Box(P + FVector(0, 0, 200.f * S), FVector(22.f, 22.f, 200.f) * S);
		}
	}

	/** (look round 2) Fallen blocks round a stack's foot (Centre local at the sea's level, R its radius there): N blocks of
	 *  the rock set in the stack's stone, standing out of the water or just under it, none within SkipHalf degrees of the
	 *  bearing Skip (a causeway, a stair's foot). Big ones collide (you climb out onto them). */
	void OcApron(FOcCtx& C, const FVector& Centre, float R, int32 N, int32 Seed, float Skip, float SkipHalf, float Scale)
	{
		FBuild& B = C.B;
		const float Sea = C.SeaZ();
		// (look round 3: their sunk parts read as pale cyan slabs through the water: dark wet weeded rock, close in)
		const FSurf Rk = FSurf::Rock(OcSRGB(0x4E, 0x52, 0x40) * 0.5f, 0.45f);
		for (int32 k = 0; k < N; ++k)
		{
			const float A = 360.f * (k + 0.7f * B.Rand(Seed + k * 3)) / N;
			if (SkipHalf > 0.f && FMath::Abs(FRotator::NormalizeAxis(A - Skip)) < SkipHalf) continue;
			const float D = R + (20.f + 380.f * FMath::Square(B.Rand(Seed + k * 7))) * Scale;
			const FVector P = Centre + FRotator(0.f, A, 0.f).Vector() * D;
			const float G = B.G(P.X, P.Y, Sea - 450.f);
			const float Sz = (160.f + 300.f * B.Rand(Seed + k * 11)) * Scale;
			// (on the floor where it is shallow; where it is deep, a fallen block standing on the stack's skirt, its top
			// a little out of the water or just under it)
			const float Base = FMath::Max(G, Sea - 350.f * Scale);
			const float Top = Sea + (40.f + 170.f * B.Rand(Seed + k * 19)) * Scale;
			const float Hz = FMath::Max(Sz * 0.55f, Top - Base);
			// (look round 5: the rock set read flat-shaded and green-grey at the waterline: the made boulders of the stacks'
			// bedded limestone, wet and weeded low, about 2 m across as made)
			static const TCHAR* Bn[3] = { TEXT("SM_OceanBoulder_A"), TEXT("SM_OceanBoulder_B"), TEXT("SM_OceanBoulder_C") };
			const FRotator Rb(10.f * (B.Rand(k) - 0.5f), A + 50.f * B.Rand(Seed + k * 13), 12.f * (B.Rand(k + 2) - 0.5f));
			const FVector Sb(Sz * (1.f + 0.6f * B.Rand(Seed + k)) / 200.f, Sz / 160.f, Hz / 130.f);
			if (!OcGenPaint(C, Bn[(Seed + k) % 3], FVector(P.X, P.Y, Base - 15.f), Rb, Sb, Sz > 240.f * Scale, true, true, 0.f))
				OcRockInst(C, Seed + k, FVector(Sz * (1.f + 0.6f * B.Rand(Seed + k)), Sz, Hz), FVector(P.X, P.Y, Base), Rb, OcLimeRock(), Sz > 240.f * Scale, 10.f, &Rk);
		}
	}

	/** A low mound of rock (the reef's rubble over a buried room, a stack's foot): the made reef mound fitted to R across
	 *  and H tall over Base, or a lumpy dome if it isn't there. */
	void OcRockMound(FOcCtx& C, const FVector& Base, float R, float H, const FLinearColor& Tint, int32 Seed)
	{
		// SM_OceanReefMound_B: 20 m across, 6 m over its foot (its skirt runs 2 m under).
		if (OcGen(C, TEXT("SM_OceanReefMound_B"), Base, FRotator(0.f, float(Seed % 360) * 37.f, 0.f), FVector(R / 1000.f, R / 1000.f, H / 600.f), Tint, false)) return;
		if (C.B.bServer) return;
		OcMoundOutward(C.B, Base, R, H, OcSRGB(0xD8, 0xCD, 0xB0) * 0.45f, Seed);
	}

	/** A room of the Drowned Hall (or a cave) whose crown stands over the sea floor here: reef rock heaped over it, so
	 *  nothing unseen stands in the water (the room's shell is seen from inside only). */
	void OcCoverOverGround(FOcCtx& C, const FVector& P, float R, float H)
	{
		const float G = C.B.G(P.X, P.Y, -1.0e7f);
		if (G < -1.0e6f || P.Z + H + 40.f < G) return;
		OcRockMound(C, FVector(P.X, P.Y, G - 150.f), R + 150.f, P.Z + H + 120.f - (G - 150.f), OcReefRock(), int32(FMath::Abs(P.X + P.Y)) % 97);
	}

	/** The same along a passage (A to Bp on its floor, HalfW across, H tall): rubble rocks over each stretch whose roof
	 *  stands over the sea floor. */
	void OcCoverPassage(FOcCtx& C, const FVector& A, const FVector& Bp, float HalfW, float H)
	{
		const float L = float(FVector::Dist2D(A, Bp));
		const int32 N = FMath::Max(1, FMath::CeilToInt(L / 250.f));
		const float Yaw = (Bp - A).Rotation().Yaw;
		// Each run of stations whose roof stands over the floor gets one long low reef mound laid along it.
		int32 Run0 = -1;
		float Up = 0.f, Low = 1.0e9f;
		for (int32 i = 0; i <= N + 1; ++i)
		{
			bool bPoke = false;
			if (i <= N)
			{
				const FVector P = FMath::Lerp(A, Bp, float(i) / N);
				const float G = C.B.G(P.X, P.Y, -1.0e7f);
				bPoke = G > -1.0e6f && P.Z + H + 90.f > G;
				if (bPoke) { Up = FMath::Max(Up, P.Z + H + 90.f - G); Low = FMath::Min(Low, G); if (Run0 < 0) Run0 = i; }
			}
			if (bPoke || Run0 < 0) continue;
			const float T0 = float(Run0) / N, T1 = float(i - 1) / N;
			const FVector Mid = FMath::Lerp(A, Bp, (T0 + T1) * 0.5f);
			const float Len = (T1 - T0) * L + 600.f;
			if (!OcGen(C, TEXT("SM_OceanReefMound_B"), FVector(Mid.X, Mid.Y, Low - 150.f), FRotator(0.f, Yaw, 0.f), FVector(Len * 0.5f / 1000.f, (HalfW + 300.f) / 1000.f, (Up + 150.f) / 600.f), OcReefRock(), false))
			{
				OcRockInst(C, i * 7 + 3, FVector(Len, HalfW * 2.f + 300.f, Up * 2.f + 180.f), FVector(Mid.X, Mid.Y, Low - Up - 90.f), FRotator(0.f, Yaw, 0.f), OcReefRock(), false, 0.f);
			}
			Run0 = -1;
			Up = 0.f;
			Low = 1.0e9f;
		}
	}

	/** How far into the Spine's face the Saltkin Mine's open cut runs before the drift goes under (the ground's porch
	 *  hole: round_ground.mjs cuts it 7 m in from the mouth; the Old Island's runs 8 m). */
	constexpr float OcAditCut = 650.f;

	/** The Saltkin Mine's portal (Mouth: the drift's floor where it leaves the slope; Dir: into the face): an open cut
	 *  6.5 m long through the ground's porch hole, walled in jointed granite on both sides (as high as the ground there)
	 *  and floored with spoil, then the headwall cut square round the timbered portal at its end (two sets of posts
	 *  and caps, lagging over), the drift going on under the rock. */
	void OcAditPortal(FOcCtx& C, const FVector& MouthIn, const FVector& Dir)
	{
		FBuild& B = C.B;
		const FVector Side(-Dir.Y, Dir.X, 0.f);
		const FRotator Rd = Dir.Rotation();
		const FLinearColor Granite = OcGranite() * 0.55f;
		// The cut's sides: granite walls their face toward the cut, their tops a metre over the ground along them (round
		// 2: at the highest ground behind them they stood up out of the porch's hollow as pillars).
		for (int32 sd = -1; sd <= 1; sd += 2)
		{
			const FVector At = MouthIn + Dir * (OcAditCut * 0.5f - 50.f) + Side * (sd * 330.f);
			float Gs = 0.f;
			for (int32 q = -1; q <= 1; ++q) { const FVector Q = At + Side * (sd * 120.f) + Dir * (q * 280.f); Gs += B.G(Q.X, Q.Y, At.Z + 600.f) / 3.f; }
			const float Zs = FMath::Clamp((Gs - At.Z + 100.f) / 1600.f, 0.2f, 1.2f);
			OcGen(C, TEXT("SM_OceanAditCut_A"), At, (Side * float(-sd)).Rotation(), FVector(1.f, 1.f, Zs), Granite, true);
		}
		// The cut's floor of trodden spoil (the ground over it is open), under the rails' sleepers.
		B.K.Add(FSurf::Stone(OcSRGB(0x6E, 0x66, 0x5C) * 0.45f, 0.95f), FVector(OcAditCut + 300.f, 700.f, 40.f), MouthIn + Dir * (OcAditCut * 0.5f - 100.f) + FVector(0, 0, -22.f), Rd);
		// The headwall at the cut's end, its face out of the slope, its opening on the drift.
		const FVector Mouth = MouthIn + Dir * OcAditCut;
		OcGen(C, TEXT("SM_OceanAditFace_A"), Mouth, (-Dir).Rotation(), FVector(1.f), Granite, true);
		// The portal sets: posts and cap of squared, tarred timber, lagging boards over the caps.
		for (int32 k = 0; k < 2; ++k)
		{
			const FVector P = Mouth + Dir * (20.f + k * 180.f);
			const float Sc = k == 0 ? 1.15f : 1.f;
			for (int32 s = -1; s <= 1; s += 2) B.K.Add(OcTimber(0.62f), FVector(34.f * Sc, 34.f * Sc, 440.f), P + Side * (s * 252.f) + FVector(0, 0, 220.f), Rd + FRotator(0.f, 0.f, s * 3.f));
			B.K.Add(OcTimber(0.58f), FVector(44.f * Sc, 600.f, 44.f * Sc), P + FVector(0, 0, 462.f), Rd);
		}
		for (int32 l = 0; l < 9; ++l) B.K.Add(OcTimber(0.5f + 0.1f * B.Rand(l)), FVector(260.f, 52.f, 8.f), Mouth + Dir * 110.f + Side * (-232.f + l * 58.f) + FVector(0, 0, 490.f), Rd + FRotator(-3.f, 0.f, 0.f));
		// A Saltkin wave carved on the cap's face and a whale-oil lamp hung from it (unlit: bring your own).
		B.K.Ring(OcLimeDark(), Mouth - Dir * 4.f + FVector(0, 0, 470.f), 26.f, 6.f, 6.f, 6, 0.f, 180.f, 0.6f);
		B.K.Rod(OcIron(), Mouth + Dir * 30.f + Side * 120.f + FVector(0, 0, 440.f), Mouth + Dir * 30.f + Side * 120.f + FVector(0, 0, 380.f), 2.f);
		B.K.Add(OcBronze(), FVector(22.f, 22.f, 30.f), Mouth + Dir * 30.f + Side * 120.f + FVector(0, 0, 365.f), Rd, EWRLookMesh::Cylinder);
	}

	/** (look round 2) The Saltkin Mine's portal at its land cave's mouth (Mouth: the floor there, local; Dir: inward): two
	 *  sets of squared, tarred posts and caps, the first heavier, lagging boards over them into the rock, a whale-oil
	 *  lamp on its hook (lit at night), the cart rails coming out and turning off to a spoil heap of broken grey rock
	 *  beside the way, a wheelbarrow-sized ore cart tipped on it. */
	void OcMinePortal(FOcCtx& C, const FVector& Mouth, const FVector& DirIn)
	{
		FBuild& B = C.B;
		const FVector Dir = FVector(DirIn.X, DirIn.Y, 0.f).GetSafeNormal(), Side(-Dir.Y, Dir.X, 0.f);
		const FRotator Rd = Dir.Rotation();
		for (int32 k = 0; k < 2; ++k)
		{
			const FVector P = Mouth + Dir * (60.f + k * 200.f);
			const float Sc = k == 0 ? 1.2f : 1.f;
			for (int32 s = -1; s <= 1; s += 2) B.K.Add(OcTimber(0.6f), FVector(34.f * Sc, 34.f * Sc, 420.f), P + Side * (s * 240.f) + FVector(0, 0, 200.f), Rd + FRotator(0.f, 0.f, s * 3.f));
			B.K.Add(OcTimber(0.55f), FVector(42.f * Sc, 580.f, 42.f * Sc), P + FVector(0, 0, 430.f), Rd);
		}
		for (int32 l = 0; l < 9; ++l) B.K.Add(OcTimber(0.48f + 0.12f * B.Rand(l)), FVector(300.f, 50.f, 8.f), Mouth + Dir * 160.f + Side * (-224.f + l * 56.f) + FVector(0, 0, 458.f), Rd + FRotator(-3.f, 0.f, 0.f));
		B.K.Ring(OcLimeDark(), Mouth + Dir * 36.f + FVector(0, 0, 432.f), 24.f, 6.f, 6.f, 6, 0.f, 180.f, 0.6f);
		const FVector Hook = Mouth + Dir * 50.f + Side * 150.f;
		B.K.Rod(OcIron(), Hook + FVector(0, 0, 400.f), Hook + FVector(0, 0, 340.f), 2.f);
		B.K.Add(OcBronze(), FVector(24.f, 24.f, 32.f), Hook + FVector(0, 0, 322.f), Rd, EWRLookMesh::Cylinder);
		B.N.Add(FSurf::Lit(OcSRGB(0xFF, 0xC8, 0x80), 2.f), FVector(14.f, 14.f, 16.f), Hook + FVector(0, 0, 322.f), Rd, EWRLookMesh::Cylinder);
		B.Lamp(Hook + FVector(0, 0, 300.f), OcSRGB(0xFF, 0xC0, 0x78), 1400.f, 900.f);
		// The rails out of the drift, turning off to the spoil heap; the heap of broken rock, the tipped cart.
		const FVector Out = -Dir;
		FVector Prev = Mouth + Dir * 300.f;
		for (int32 k = 0; k <= 8; ++k)
		{
			const float T = float(k) / 8.f;
			const FVector Q2 = Mouth + Out * (T * 900.f) + Side * (FMath::Square(T) * 420.f);
			const FVector Q(Q2.X, Q2.Y, B.G(Q2.X, Q2.Y, Mouth.Z) + 2.f);
			if (k > 0) for (int32 s = -1; s <= 1; s += 2) B.K.Rod(OcRust(), Prev + Side * (s * 48.f) + FVector(0, 0, 14.f), Q + Side * (s * 48.f) + FVector(0, 0, 14.f), 5.f, true);
			B.K.Add(OcTimber(0.55f), FVector(26.f, 150.f, 12.f), Q + FVector(0, 0, 5.f), (Q - Prev).Rotation());
			Prev = Q;
		}
		const FVector Heap = Mouth + Out * 1150.f + Side * 650.f;
		const float Gh = B.G(Heap.X, Heap.Y, Mouth.Z);
		for (int32 r = 0; r < 7; ++r) OcRockInst(C, r, FVector(260.f, 220.f, 130.f) * (0.5f + 0.7f * B.Rand(r + 40)), FVector(Heap.X + (B.Rand(r) - 0.5f) * 500.f, Heap.Y + (B.Rand(r + 5) - 0.5f) * 500.f, Gh), FRotator(0.f, r * 51.f, 0.f), OcGranite() * 0.6f, false, 30.f);
		B.K.Add(FSurf::Stone(OcSRGB(0x6E, 0x66, 0x5C) * 0.45f, 0.95f), FVector(700.f, 600.f, 180.f), FVector(Heap.X, Heap.Y, Gh - 20.f), FRotator(0.f, 20.f, 0.f), EWRLookMesh::Sphere);
		const FVector Cart = Heap - Side * 300.f + Out * 100.f;
		const FRotator Rc(0.f, Rd.Yaw + 30.f, 24.f);
		const float Gc = B.G(Cart.X, Cart.Y, Mouth.Z);
		B.K.Add(OcTimber(0.5f), FVector(160.f, 100.f, 70.f), FVector(Cart.X, Cart.Y, Gc + 60.f), Rc);
		for (int32 w = 0; w < 2; ++w) B.K.Disc(OcIron(), FVector(Cart.X, Cart.Y, Gc + 22.f) + Rc.RotateVector(FVector(w ? 50.f : -50.f, -55.f, 0.f)), Rc.RotateVector(FVector(0, 1, 0)), 44.f, 8.f);
	}

	// ------------------------------------------------------------------------------------------------ the Pound

	void Pound(FOcCtx& C)
	{
		FBuild& B = C.B;
		const float R = C.D.PoundRadius();                 // the wall's inner face
		const float Thick = 500.f, H = C.D.ArenaNum(TEXT("thalassor"), TEXT("wallTop"), 30.f) * 100.f;
		const float Flat = C.D.PoundAt().Z - float(C.A->GetActorLocation().Z);   // the flat's level (the actor stands on the pool floor)
		const int32 Segs = 96;
		// The data's bearings (world yaws: FWROceanData::PoundBearings, the boss's mirrors ask the same) in this piece's frame.
		const float PieceYaw = float(C.A->GetActorRotation().Yaw);
		const auto LocalBearings = [&](const TCHAR* Key)
		{
			TArray<float> Out;
			for (const float W : C.D.PoundBearings(Key)) Out.Add(FRotator::NormalizeAxis(W - PieceYaw));
			return Out;
		};
		const TArray<float> StairAt = LocalBearings(TEXT("stairs"));
		// The parapets open where the stairs come onto the walkway: the outer flight at its bearing, the inner flight's
		// head 3 m round from it (each gap 2.6 m).
		TArray<FVector2D> OuterGaps, InnerGaps;
		for (const float S : StairAt)
		{
			const float Go = FMath::RadiansToDegrees(130.f / (R + Thick - 30.f)), Gi = FMath::RadiansToDegrees(130.f / (R + 25.f));
			OuterGaps.Add(FVector2D(S - Go, S + Go));
			const float Head = S + FMath::RadiansToDegrees(300.f / (R - 110.f));
			InnerGaps.Add(FVector2D(Head - Gi - 0.6f, Head + Gi + 0.6f));
		}
		// One parapet's stones and collision round [A0, A1] (degrees) at radius Rp, less the gaps.
		const auto Parapet = [&](float A0, float A1, float Rp, float Wd, float Ht, float Zc, const TArray<FVector2D>& Gaps)
		{
			TArray<FVector2D> Runs = { FVector2D(A0, A1) };
			for (const FVector2D& G : Gaps)
			{
				TArray<FVector2D> Next;
				for (const FVector2D& Rn : Runs)
				{
					// (the gap brought round to this run's turn)
					const float Mid = (Rn.X + Rn.Y) * 0.5f, D = FRotator::NormalizeAxis((G.X + G.Y) * 0.5f - Mid), Hg = (G.Y - G.X) * 0.5f;
					const float G0 = Mid + D - Hg, G1 = Mid + D + Hg;
					if (G1 <= Rn.X || G0 >= Rn.Y) { Next.Add(Rn); continue; }
					if (G0 > Rn.X) Next.Add(FVector2D(Rn.X, G0));
					if (G1 < Rn.Y) Next.Add(FVector2D(G1, Rn.Y));
				}
				Runs = Next;
			}
			for (const FVector2D& Rn : Runs)
			{
				if (Rn.Y - Rn.X < 0.05f) continue;
				const FRotator Rr(0.f, (Rn.X + Rn.Y) * 0.5f, 0.f);
				const float Ch = 2.f * Rp * FMath::Sin(FMath::DegreesToRadians((Rn.Y - Rn.X) * 0.5f));
				B.K.Add(OcLime(0.9f), FVector(Wd, Ch * 0.98f + 2.f, Ht), Rr.RotateVector(FVector(Rp, 0, Zc)), Rr);
				B.Box(Rr.RotateVector(FVector(Rp, 0, Zc)), FVector(Wd * 0.5f, Ch * 0.5f + 1.f, Ht * 0.5f), Rr);
			}
		};
		// (look round 2: the wall's faces were one turned mesh each in the tool material, a black slab in its own shade.)
		// The wall in dressed blocks of the pale limestone: 1.2 m courses of 2.4-4 m blocks breaking joint, each a little off
		// true, on a dark core (a joint reads as a shadowed groove), a battered plinth at the foot. The lagoon face's foot
		// wet and darker to the flat's high water, a band of weed and barnacles at the flat; outside, pilasters between the
		// buttresses, a string course under the walkway, drain spouts with the stains run down under them, a crenellated
		// parapet; here and there the top broken (the parapet gone, the top courses fallen to the foot).
		const TArray<float> SluiceAt = LocalBearings(TEXT("sluices"));
		const auto NearAny = [](float A, const TArray<float>& L, float Half) { for (const float X : L) if (FMath::Abs(FRotator::NormalizeAxis(A - X)) < Half) return true; return false; };
		TArray<float> Broken;
		for (int32 k = 0; k < 12 && Broken.Num() < 5; ++k)
		{
			const float Ab = 360.f * B.Rand(k * 37 + 11);
			if (NearAny(Ab, StairAt, 24.f) || NearAny(Ab, SluiceAt, 16.f) || NearAny(Ab, Broken, 35.f)) continue;
			Broken.Add(Ab);
		}
		{
			FString Ws;
			for (const float Ab : Broken) Ws += FString::Printf(TEXT(" %.0f"), FRotator::NormalizeAxis(Ab + PieceYaw));
			UE_LOG(LogWildreach, Log, TEXT("OCEAN Pound: broken stretches at world yaws%s"), *Ws);
		}
		const float Z0w = Flat - 60.f, Ztop = Flat + H - 30.f, GateTop = 820.f;
		// The angular parts of a segment [S0, S1] (degrees) clear of every sluice opening (half 300 cm at radius Rr).
		const auto ClearOfGates = [&](float S0, float S1, float Rr)
		{
			TArray<FVector2D> Runs = { FVector2D(S0, S1) };
			const float Hd = FMath::RadiansToDegrees(300.f / Rr);
			for (const float Gb : SluiceAt)
			{
				TArray<FVector2D> Next;
				for (const FVector2D& Rn : Runs)
				{
					const float Mid = (Rn.X + Rn.Y) * 0.5f, Gm = Mid + FRotator::NormalizeAxis(Gb - Mid);
					if (Gm + Hd <= Rn.X || Gm - Hd >= Rn.Y) { Next.Add(Rn); continue; }
					if (Gm - Hd > Rn.X) Next.Add(FVector2D(Rn.X, Gm - Hd));
					if (Gm + Hd < Rn.Y) Next.Add(FVector2D(Gm + Hd, Rn.Y));
				}
				Runs = Next;
			}
			return Runs;
		};
		const int32 Courses = FMath::Max(1, FMath::RoundToInt((Ztop - Z0w) / 120.f));
		const float Ch = (Ztop - Z0w) / Courses;
		for (int32 Face = 0; Face < 2; ++Face)
		{
			const bool bIn = Face == 0;
			for (int32 c = 0; c < Courses; ++c)
			{
				const float Zc = Z0w + Ch * (c + 0.5f);
				const float Batter = c == 0 ? 60.f : c == 1 ? 30.f : 0.f;
				const float Depth = 70.f;
				const float Rf = bIn ? R - Batter : R + Thick + Batter;
				const float Rc = bIn ? Rf + Depth * 0.5f : Rf - Depth * 0.5f;
				const float Wet = bIn ? FMath::Clamp((Flat + 420.f - Zc) / 420.f, 0.f, 1.f) : 0.f;
				float U = 360.f * B.Rand(c * 7 + Face * 3);
				const float Uend = U + 360.f;
				for (int32 n = 0; U < Uend - 0.01f; ++n)
				{
					float Da = (240.f + 160.f * B.Rand(c * 977 + n * 13 + Face)) / (2.f * PI * Rf) * 360.f;
					if (Uend - (U + Da) < 0.4f) Da = Uend - U;
					const float Am = U + Da * 0.5f;
					U += Da;
					// (a broken stretch: the outer face's top courses gone, ragged)
					if (!bIn && c >= Courses - 1 - int32(2.9f * B.Rand(n * 5 + c)) && NearAny(Am, Broken, 2.5f + 2.5f * B.Rand(n * 3 + c))) continue;
					// (look round 3: the sluices were frames on a solid face: the blocks stop at each opening, 6 m wide and
					// 8.2 m high through the wall, its piers and lintel the frame round it)
					if (Zc - Ch * 0.5f < Flat + GateTop)
					{
						const float Hd = FMath::RadiansToDegrees(300.f / Rf);
						float Cut0 = 0.f, Cut1 = 0.f;
						bool bCut = false;
						for (const float Gb : SluiceAt)
						{
							const float D0 = FRotator::NormalizeAxis(Am - Da * 0.5f - Gb), D1 = D0 + Da;
							if (D1 <= -Hd || D0 >= Hd) continue;
							bCut = true;
							Cut0 = D0 < -Hd ? Gb - Hd : 1.0e9f;      // (a part left of the opening: from the block's start to it)
							Cut1 = D1 > Hd ? Gb + Hd : -1.0e9f;      // (a part right of it)
							const float A0 = Am - Da * 0.5f, A1 = Am + Da * 0.5f;
							const auto Part = [&](float P0, float P1)
							{
								if (P1 - P0 < 0.05f) return;
								const float Pm = (P0 + P1) * 0.5f, Pc = 2.f * Rf * FMath::Sin(FMath::DegreesToRadians((P1 - P0) * 0.5f));
								const FRotator Rp(0.f, Pm, 0.f);
								B.K.Add(OcLime(0.86f + 0.18f * B.Rand(c * 131 + n * 7 + Face * 5)), FVector(Depth, Pc - 3.f, Ch - 3.f), Rp.RotateVector(FVector(Rc, 0, Zc)), Rp);
							};
							if (Cut0 < 1.0e8f) Part(A0, A0 + FRotator::NormalizeAxis(Cut0 - A0));
							if (Cut1 > -1.0e8f) Part(A1 - FRotator::NormalizeAxis(A1 - Cut1), A1);
						}
						if (bCut) continue;
					}
					const float Chord = 2.f * Rf * FMath::Sin(FMath::DegreesToRadians(Da * 0.5f));
					const FRotator Ra(0.f, Am, 0.f);
					const float Tone = (0.86f + 0.18f * B.Rand(c * 131 + n * 7 + Face * 5)) * (B.Rand(n * 19 + c * 3 + Face) < 0.06f ? 0.88f : 1.f);
					FSurf S = OcLime(Tone);
					if (Wet > 0.f) { S.Color = FMath::Lerp(S.Color, OcWetLime(Tone).Color, Wet); S.Rough = FMath::Lerp(S.Rough, 0.45f, Wet); }
					const float Off = 1.6f * (B.Rand(c * 53 + n * 29 + Face) - 0.5f) * (bIn ? -1.f : 1.f);
					B.K.Add(S, FVector(Depth, Chord - 3.f, Ch - 3.f), Ra.RotateVector(FVector(Rc + Off, 0, Zc)), Ra + FRotator(0.f, 0.15f * (B.Rand(n * 31 + c) - 0.5f), 0.f));
					// The weed over the lagoon face's foot (to 1.2 m over the flat, its top ragged), the barnacles over it.
					if (bIn)
					{
						const float Zb = Zc - Ch * 0.5f, Zt = Zc + Ch * 0.5f;
						const float WeedTop = Flat + 100.f + 50.f * B.Rand(n * 11 + c), BarnTop = WeedTop + 40.f + 50.f * B.Rand(n * 17 + c);
						const float Rw = Rf - 2.f;
						if (Zb < WeedTop) { const float Zt2 = FMath::Min(Zt, WeedTop); B.K.Add(OcWeedBand(), FVector(4.f, Chord - 1.f, Zt2 - Zb), Ra.RotateVector(FVector(Rw, 0, (Zb + Zt2) * 0.5f)), Ra); }
						if (Zt > WeedTop && Zb < BarnTop) { const float Zb2 = FMath::Max(Zb, WeedTop), Zt2 = FMath::Min(Zt, BarnTop); B.K.Add(OcBarnacle(), FVector(3.f, Chord - 1.f, Zt2 - Zb2), Ra.RotateVector(FVector(Rw + 0.5f, 0, (Zb2 + Zt2) * 0.5f)), Ra); }
					}
				}
			}
		}
		// The walkway's paving (4 m) and its parapets, a little lower on the lagoon side (you look in over it). Each block
		// runs radially its thickness and round the wall its chord, as its collision does.
		for (int32 s = 0; s < Segs; ++s)
		{
			const float A = (s + 0.5f) / Segs * 360.f;
			const FRotator Ry(0.f, A, 0.f);
			const float Chord = 2.f * PI * (R + Thick * 0.5f) / Segs + 6.f;
			const bool bBroken = NearAny(A, Broken, 2.5f);
			// (a broken stretch: the walkway's outer edge gone with the parapet, its paving broken off ragged at the middle,
			// the dark core showing under it)
			if (!bBroken) B.K.Add(OcLime(0.95f + 0.1f * B.Rand(s)), FVector(Thick, Chord, 30.f), Ry.RotateVector(FVector(R + Thick * 0.5f, 0, Flat + H - 15.f)), Ry);
			else
			{
				const float Keep = Thick * (0.45f + 0.2f * B.Rand(s * 3 + 1));
				B.K.Add(OcLime(0.95f + 0.1f * B.Rand(s)), FVector(Keep, Chord, 30.f), Ry.RotateVector(FVector(R + Keep * 0.5f, 0, Flat + H - 15.f)), Ry + FRotator(0.f, 0.f, 2.f * (B.Rand(s) - 0.5f)));
				for (int32 c2 = 0; c2 < 3; ++c2)
				{
					const float Zs = Flat + H - 90.f - c2 * 120.f - 100.f * B.Rand(s * 5 + c2), Ws = Thick - Keep - 40.f - 60.f * c2;
					if (Ws > 40.f) B.K.Add(OcLime(0.8f + 0.12f * B.Rand(s + c2)), FVector(Ws, Chord * (0.5f + 0.5f * B.Rand(s * 7 + c2)), 110.f), Ry.RotateVector(FVector(R + Keep + Ws * 0.5f, (B.Rand(s * 9 + c2) - 0.5f) * Chord * 0.4f, Zs)), Ry);
				}
			}
			// (the core: dark behind the blocks' joints; round a sluice, over its opening and beside it)
			const float S0d = float(s) / Segs * 360.f, S1d = float(s + 1) / Segs * 360.f;
			const TArray<FVector2D> Clear = ClearOfGates(S0d, S1d, R + Thick * 0.5f);
			const bool bGateHere = Clear.Num() != 1 || FMath::Abs(Clear[0].X - S0d) > 0.01f || FMath::Abs(Clear[0].Y - S1d) > 0.01f;
			if (!bGateHere) B.K.Add(OcLimeDark(0.45f), FVector(Thick - 14.f, 2.f * PI * (R + Thick * 0.5f) / Segs + 2.f, Ztop - Z0w), Ry.RotateVector(FVector(R + Thick * 0.5f, 0, (Z0w + Ztop) * 0.5f - (bBroken ? 240.f : 0.f))), Ry);
			else
			{
				const float Zg = Flat + GateTop;
				B.K.Add(OcLimeDark(0.45f), FVector(Thick - 14.f, 2.f * PI * (R + Thick * 0.5f) / Segs + 2.f, Ztop - Zg), Ry.RotateVector(FVector(R + Thick * 0.5f, 0, (Zg + Ztop) * 0.5f)), Ry);
				B.Box(Ry.RotateVector(FVector(R + Thick * 0.5f, 0, (Zg + Flat + H) * 0.5f)), FVector(Thick * 0.5f, Chord * 0.5f, (Flat + H - Zg) * 0.5f), Ry);
				for (const FVector2D& Cr : Clear)
				{
					const FRotator Rc2(0.f, (Cr.X + Cr.Y) * 0.5f, 0.f);
					const float Cc = 2.f * (R + Thick * 0.5f) * FMath::Sin(FMath::DegreesToRadians((Cr.Y - Cr.X) * 0.5f));
					B.K.Add(OcLimeDark(0.45f), FVector(Thick - 14.f, Cc + 2.f, Zg - Z0w), Rc2.RotateVector(FVector(R + Thick * 0.5f, 0, (Z0w + Zg) * 0.5f)), Rc2);
					B.Box(Rc2.RotateVector(FVector(R + Thick * 0.5f, 0, (Zg + Flat - 60.f) * 0.5f)), FVector(Thick * 0.5f, Cc * 0.5f, (Zg - Flat + 60.f) * 0.5f), Rc2);
				}
			}
			Parapet(float(s) / Segs * 360.f, float(s + 1) / Segs * 360.f, R + 25.f, 50.f, 80.f, Flat + H + 40.f, InnerGaps);
			if (!bBroken)
			{
				Parapet(float(s) / Segs * 360.f, float(s + 1) / Segs * 360.f, R + Thick - 30.f, 60.f, 110.f, Flat + H + 55.f, OuterGaps);
				// Merlons on the outer parapet, two a stretch (not over a stair's gap).
				for (int32 m = 0; m < 2; ++m)
				{
					const float Am = (s + 0.25f + 0.5f * m) / Segs * 360.f;
					if (NearAny(Am, StairAt, 2.4f)) continue;
					const FRotator Rm(0.f, Am, 0.f);
					B.K.Add(OcLime(0.92f + 0.1f * B.Rand(s * 2 + m)), FVector(64.f, 250.f, 72.f), Rm.RotateVector(FVector(R + Thick - 30.f, 0, Flat + H + 146.f)), Rm);
					B.Box(Rm.RotateVector(FVector(R + Thick - 30.f, 0, Flat + H + 146.f)), FVector(32.f, 125.f, 36.f), Rm);
				}
			}
			else
			{
				// The walkway's outer edge broken away, its blocks at the foot.
				for (int32 f = 0; f < 3; ++f)
				{
					const float Af = A + 3.f * (B.Rand(s * 7 + f) - 0.5f);
					const float Df = R + Thick + 250.f + 900.f * B.Rand(s * 11 + f);
					const FVector Fp = FRotator(0.f, Af, 0.f).Vector() * Df;
					B.K.Add(OcLime(0.8f + 0.15f * B.Rand(f + s)), FVector(70.f + 30.f * B.Rand(f), 260.f + 100.f * B.Rand(f * 3 + s), 116.f), FVector(Fp.X, Fp.Y, B.G(Fp.X, Fp.Y, Flat) + 30.f), FRotator(25.f * (B.Rand(f * 5 + s) - 0.5f), Af + 90.f * B.Rand(f * 9 + s), 30.f * (B.Rand(f * 13 + s) - 0.5f)));
				}
			}
			// The string course under the walkway, outside.
			if (!NearAny(A, StairAt, 2.2f) && !bBroken) B.K.Add(OcLime(1.02f), FVector(34.f, Chord, 24.f), Ry.RotateVector(FVector(R + Thick + 12.f, 0, Flat + H - 52.f)), Ry);
			// Collision: the wall body (the walkway on top; round a sluice, above).
			if (!bGateHere) B.Box(Ry.RotateVector(FVector(R + Thick * 0.5f, 0, Flat + H * 0.5f - 30.f)), FVector(Thick * 0.5f, Chord * 0.5f, H * 0.5f + 30.f), Ry);
			// Buttresses outside every 30 degrees (the wall holds the terraces back): coursed, set back once, a weathered cap;
			// pilasters half between them.
			if (s % 8 == 0 || s % 8 == 4)
			{
				const bool bButt = s % 8 == 0;
				const float Hb = bButt ? H - 300.f : H - 120.f;
				for (int32 c = 0; c < Courses; ++c)
				{
					const float Zb = Z0w + Ch * c;
					if (Zb + Ch > Flat + Hb) break;
					const bool bUpper = Zb > Flat + Hb * 0.55f;
					const float Wd = bButt ? (bUpper ? 240.f : 300.f) : 170.f, Dp = bButt ? (bUpper ? 200.f : 260.f) : 50.f;
					B.K.Add(OcLime(0.86f + 0.16f * B.Rand(s * 41 + c)), FVector(Dp, Wd - 3.f, Ch - 3.f), Ry.RotateVector(FVector(R + Thick + Dp * 0.5f, 0, Zb + Ch * 0.5f)), Ry);
				}
				if (bButt)
				{
					B.K.Add(OcLime(1.0f), FVector(220.f, 250.f, 60.f), Ry.RotateVector(FVector(R + Thick + 90.f, 0, Flat + Hb + 10.f)), Ry + FRotator(-24.f, 0.f, 0.f));
					B.Box(Ry.RotateVector(FVector(R + Thick + 120.f, 0, Flat + (H - 300.f) * 0.5f)), FVector(130.f, 150.f, (H - 300.f) * 0.5f), Ry);
				}
			}
			// Drain spouts under the walkway every 22.5 degrees, each with its stain down the face.
			if (s % 6 == 3 && !bBroken)
			{
				const FVector Sp = Ry.RotateVector(FVector(R + Thick + 55.f, 0, Flat + H - 92.f));
				B.K.Add(OcLime(0.95f), FVector(130.f, 38.f, 30.f), Sp, Ry);
				B.K.Add(OcLimeDark(0.4f), FVector(118.f, 16.f, 4.f), Sp + FVector(0, 0, 15.f), Ry);
				const float L1 = 700.f + 900.f * B.Rand(s * 3), L2 = L1 * (0.5f + 0.3f * B.Rand(s * 5));
				const FSurf Stain = FSurf::Stone(OcSRGB(0xB0, 0xAE, 0x9C) * 0.5f, 0.6f), Stain2 = FSurf::Stone(OcSRGB(0x9A, 0x9A, 0x86) * 0.48f, 0.55f);
				B.K.Add(Stain, FVector(3.f, 150.f, L1), Ry.RotateVector(FVector(R + Thick + 2.5f, 0, Flat + H - 110.f - L1 * 0.5f)), Ry);
				B.K.Add(Stain2, FVector(3.f, 44.f, L2), Ry.RotateVector(FVector(R + Thick + 3.2f, 8.f, Flat + H - 110.f - L2 * 0.5f)), Ry);
			}
		}
		// The sluice gates (east, toward the sea, cook 2.14): four openings 6 m wide and 8 m tall through the wall's foot, a
		// bronze sill beam at +1.4 m, two leaves each on hinge drums; the north-east one burst outward long ago (its leaves
		// bent like foil), the other three shut until Thalassor's transition swings them out (AWROceanScenery::Leaves).
		const TArray<float> GateAngles = LocalBearings(TEXT("sluices"));
		const int32 Burst = 0;
		for (int32 g = 0; g < GateAngles.Num(); ++g)
		{
			const FRotator Ry(0.f, GateAngles[g], 0.f);
			const FVector Mid = Ry.RotateVector(FVector(R + Thick * 0.5f, 0, Flat));
			// The gate's frame: two bronze-capped piers and a lintel of three voussoir blocks.
			for (int32 s = -1; s <= 1; s += 2)
			{
				B.K.Add(OcLime(1.05f), FVector(Thick + 40.f, 90.f, 900.f), Mid + Ry.RotateVector(FVector(0, s * 345.f, 450.f)), Ry);
				B.K.Add(OcVerdigris(), FVector(Thick + 50.f, 30.f, 40.f), Mid + Ry.RotateVector(FVector(0, s * 300.f, 880.f)), Ry);
			}
			B.K.Add(OcLime(1.1f), FVector(Thick + 30.f, 780.f, 120.f), Mid + Ry.RotateVector(FVector(0, 0, 960.f)), Ry);
			B.K.Add(OcVerdigris(), FVector(Thick, 600.f, 30.f), Mid + Ry.RotateVector(FVector(0, 0, 140.f)), Ry);   // the sill beam
			// (the opening's soffit, and its floor of worn flags through the wall)
			B.K.Add(OcLime(0.8f), FVector(Thick + 6.f, 604.f, 40.f), Mid + Ry.RotateVector(FVector(0, 0, GateTop + 20.f)), Ry);
			B.K.Add(OcWetLime(0.8f), FVector(Thick, 600.f, 20.f), Mid + Ry.RotateVector(FVector(0, 0, -10.f)), Ry);
			if (g == Burst)
			{
				for (int32 f = 0; f < 9; ++f) B.K.Add(OcLime(0.75f + 0.2f * B.Rand(f + 70)), FVector(110.f + 60.f * B.Rand(f), 150.f + 90.f * B.Rand(f + 3), 80.f + 40.f * B.Rand(f + 6)), Mid + Ry.RotateVector(FVector(-Thick * 0.2f + 140.f * (B.Rand(f + 9) - 0.5f), 520.f * (B.Rand(f + 12) - 0.5f), 40.f + 60.f * (f % 3))), Ry + FRotator(20.f * (B.Rand(f + 15) - 0.5f), 30.f * B.Rand(f + 18), 20.f * (B.Rand(f + 21) - 0.5f)));
				B.Box(Mid + Ry.RotateVector(FVector(-Thick * 0.2f, 0, 220.f)), FVector(90.f, 300.f, 220.f), Ry);
			}
			B.Box(Mid + Ry.RotateVector(FVector(0, 0, 70.f)), FVector(Thick * 0.5f, 300.f, 70.f), Ry);
			for (int32 s = -1; s <= 1; s += 2)
			{
				// The hinge drum on the pier's lagoon face, its leaf hung from it (the leaf's 3 m swings about the drum).
				const FVector Hinge = Mid + Ry.RotateVector(FVector(-Thick * 0.5f + 20.f, s * 300.f, 140.f));
				B.K.Add(OcBronze(), FVector(40.f, 40.f, 760.f), Hinge + FVector(0, 0, 380.f), Ry, EWRLookMesh::Cylinder);
				if (g == Burst)
				{
					// Burst: the leaves bent out past the wall, twisted and torn at their free edge.
					const FRotator Rl = Ry + FRotator(6.f * s, s * 74.f, s * 9.f);
					B.K.Add(OcVerdigris(), FVector(30.f, 300.f, 700.f), Hinge + Rl.RotateVector(FVector(0, -s * 150.f, 360.f)), Rl);
					B.K.Add(OcBright(), FVector(6.f, 40.f, 600.f), Hinge + Rl.RotateVector(FVector(14.f, -s * 296.f, 360.f)), Rl);   // fresh-bright tear
					continue;
				}
				if (C.A->GetNetMode() == NM_DedicatedServer) { B.Box(Hinge + Ry.RotateVector(FVector(0, -s * 150.f, 380.f)), FVector(15.f, 150.f, 380.f), Ry); continue; }
				// A shut leaf: its own pivot so it can swing (every machine), with its bronze ribs.
				USceneComponent* Pivot = NewObject<USceneComponent>(C.A);
				Pivot->SetupAttachment(C.A->GetRootComponent());
				Pivot->SetRelativeLocation(Hinge);
				Pivot->SetRelativeRotation(Ry);
				Pivot->RegisterComponent();
				TArray<FWRLookBlock> Leaf;
				FKit LK(FTransform::Identity, Leaf);
				LK.Add(OcVerdigris(), FVector(30.f, 300.f, 740.f), FVector(0, -s * 150.f, 370.f));
				for (int32 rb = 0; rb < 5; ++rb) LK.Add(OcBronze(), FVector(40.f, 290.f, 24.f), FVector(-10.f, -s * 150.f, 60.f + rb * 160.f));
				LK.Add(OcBronze(), FVector(44.f, 24.f, 740.f), FVector(-10.f, -s * 290.f, 370.f));
				FWRBuildLook::Spawn(C.A, Pivot, Leaf, FLinearColor::Black, false);
				C.A->Leaves.Add(Pivot);
				C.A->LeafSign.Add(-float(s));
				B.Box(Hinge + Ry.RotateVector(FVector(0, -s * 150.f, 380.f)), FVector(15.f, 150.f, 380.f), Ry);
			}
		}
		// The stair towers (N, W, S on the Old Island): an outer flight from the ground outside up onto the walkway, an
		// inner flight down the lagoon face to the flat; 2.2 m wide, risers under 30 cm, the treads of dressed slabs.
		const float Zw = Flat + H, R0 = R + Thick;
		for (int32 st = 0; st < StairAt.Num(); ++st)
		{
			const FRotator Ry(0.f, StairAt[st], 0.f);
			const FVector Radial = Ry.Vector(), Tangent = FRotator(0.f, StairAt[st] + 90.f, 0.f).Vector();
			// Outer flight: straight out from the wall's face through the parapet's gap, falling (or rising) at no more
			// than 31 degrees until it meets the ground (the ground at the wall's foot lies far under the walkway: the
			// stair flies over the ditch on its own sloping slab to the terraces).
			float Rf = R0 + 600.f, Gf = B.G(Radial.X * Rf, Radial.Y * Rf, Zw - 600.f);
			for (float Rr = R0 + 150.f; Rr <= R0 + 5000.f; Rr += 50.f)
			{
				const float G = B.G(Radial.X * Rr, Radial.Y * Rr, Zw - 3000.f);
				Rf = Rr;
				Gf = G;
				if (FMath::Abs(G - Zw) <= (Rr - R0) * 0.6f) break;
			}
			const int32 Steps = FMath::Max(3, FMath::CeilToInt(FMath::Abs(Zw - Gf) / 28.f));
			const float Run = (Rf - R0) / Steps, Fall = (Gf - Zw) / Steps;
			const float Pitch = FMath::RadiansToDegrees(FMath::Atan2(Gf - Zw, Rf - R0));
			for (int32 k = 1; k <= Steps; ++k)
			{
				const float Rk = R0 + Run * (k - 0.5f), Zk = Zw + Fall * k;
				B.K.Add(OcLime(0.95f + 0.08f * B.Rand(k)), FVector(Run + 6.f, 220.f, 30.f), Radial * Rk + FVector(0, 0, Zk - 15.f), Ry);
			}
			// Its slab (a flying stair's), its curbs, its footing on the ground.
			const FVector Top = Radial * R0 + FVector(0, 0, Zw), Foot = Radial * Rf + FVector(0, 0, Gf);
			const float SlabL = float(FVector::Dist(Top, Foot)) + 40.f;
			const FRotator Rs(Pitch, StairAt[st], 0.f);   // (Pitch < 0: falling outward)
			B.K.Add(OcLime(0.86f), FVector(SlabL, 240.f, 90.f), (Top + Foot) * 0.5f + FVector(0, 0, -FMath::Abs(Fall) * 0.5f - 70.f), Rs);
			for (int32 s = -1; s <= 1; s += 2)
			{
				B.K.Add(OcLime(0.9f), FVector(SlabL, 30.f, 70.f), (Top + Foot) * 0.5f + Tangent * (s * 125.f) + FVector(0, 0, 25.f), Rs);
				B.SegBox(Top + Tangent * (s * 125.f) + FVector(0, 0, 35.f), Foot + Tangent * (s * 125.f) + FVector(0, 0, 35.f), 15.f, 40.f);
			}
			B.K.Add(OcLime(0.82f), FVector(260.f, 280.f, 160.f), Foot + Radial * 60.f + FVector(0, 0, -60.f), Ry);
			// (look round 3: from below the flight read as a flat black band. It stands on a coursed wall of the wall's
			// own stone down to the ground under it, 60 cm courses breaking joint, its faces lit from the side; the flight's
			// slab its coping.)
			{
				const float Len = float(FVector::Dist2D(Top, Foot));
				const int32 Cols = FMath::Max(2, FMath::CeilToInt(Len / 160.f));
				for (int32 q = 0; q < Cols; ++q)
				{
					const float T0 = float(q) / Cols, T1 = float(q + 1) / Cols, Tm = (T0 + T1) * 0.5f;
					const FVector P = FMath::Lerp(Top, Foot, Tm);
					const float Under = FMath::Lerp(Top.Z, Foot.Z, Tm) - FMath::Abs(Fall) * 0.5f - 115.f;   // (the slab's underside)
					const float Gq = B.G(P.X, P.Y, Under - 400.f) - 30.f;
					if (Under - Gq < 30.f) continue;
					const int32 Nc = FMath::Max(1, FMath::RoundToInt((Under - Gq) / 60.f));
					const float Hc = (Under - Gq) / Nc;
					for (int32 cc = 0; cc < Nc; ++cc)
					{
						const float Sh = (cc % 2) ? 0.5f : 0.f;   // (joints broken course to course)
						const float A0 = FMath::Clamp(T0 + (T1 - T0) * Sh, 0.f, 1.f), A1 = FMath::Clamp(T1 + (T1 - T0) * Sh, 0.f, 1.f);
						const FVector Pa = FMath::Lerp(Top, Foot, (A0 + A1) * 0.5f);
						B.K.Add(OcLime(0.84f + 0.18f * B.Rand(q * 31 + cc * 7 + st)), FVector((A1 - A0) * Len - 3.f, 232.f, Hc - 3.f), FVector(Pa.X, Pa.Y, Gq + Hc * (cc + 0.5f)), Ry);
					}
				}
				B.SegBox(FVector(Top.X, Top.Y, Top.Z - 300.f), FVector(Foot.X, Foot.Y, Foot.Z - 300.f), 115.f, 160.f);
			}
			// (the ramp under the treads runs on their line from the walkway's edge, so its top meets the walkway level)
			const FVector Along = (Foot - Top).GetSafeNormal();
			B.SegBox(Top + FVector(0, 0, -25.f), Foot + Along * 80.f + FVector(0, 0, -25.f), 110.f, 25.f);
			// Inner flight down to the flat from the inner parapet's gap, round the lagoon face (a straight flight drifted
			// into the wall: the face curves away from a tangent).
			const int32 InSteps = int32(H / 30.f);
			const float InR = R - 110.f, Head = StairAt[st] + FMath::RadiansToDegrees(300.f / InR), Sweep = FMath::RadiansToDegrees(H * 1.4f / InR);
			const auto InAt = [&](float T, float Z) { const float A = Head - Sweep * T; return FRotator(0.f, A, 0.f).Vector() * InR + FVector(0, 0, Z); };
			for (int32 k = 0; k < InSteps; ++k)
			{
				const float T = (k + 0.5f) / InSteps;
				B.K.Add(OcLime(0.92f + 0.08f * B.Rand(k + 50)), FVector(H * 1.4f / InSteps + 6.f, 200.f, 38.f), InAt(T, Zw - k * H / InSteps - 19.f), FRotator(0.f, Head - Sweep * T + 90.f, 0.f));
			}
			for (int32 q = 0; q < 8; ++q) B.SegBox(InAt(q / 8.f, Zw - q * H / 8.f - 20.f), InAt((q + 1) / 8.f, Zw - (q + 1) * H / 8.f - 20.f), 100.f, 25.f);
			OcNoteWay(B, Foot + FVector(0, 0, 112.f), Top + FVector(0, 0, 112.f));
			OcNoteWay(B, Top + FVector(0, 0, 112.f), Top - Radial * 250.f + FVector(0, 0, 112.f));
			// The mirror plinth: a stone drum on the walkway with a bronze trunnion yoke (the dish is the mirror's own).
			const FVector Pl = Radial * (R + Thick * 0.5f) - Tangent * 500.f + FVector(0, 0, Flat + H);
			B.K.Add(OcLime(1.0f), FVector(160.f, 160.f, 90.f), Pl + FVector(0, 0, 45.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			B.K.Add(OcBronze(), FVector(30.f, 220.f, 30.f), Pl + FVector(0, 0, 110.f), Ry + FRotator(0, 90.f, 0));
			B.Box(Pl + FVector(0, 0, 45.f), FVector(80.f, 80.f, 45.f));
		}
		// The flat's eight stilt-tower stumps are AWROceanBossProp towers (WROceanBosses: Thalassor's breach breaks them);
		// its four bronze bollards are scenery.
		for (const FVector& Bo : C.D.ArenaPoints(TEXT("thalassor"), TEXT("bollards")))
		{
			const FVector Lp = C.L(FVector(Bo.X, Bo.Y, C.A->GetActorLocation().Z));
			OcBollard(B, FVector(Lp.X, Lp.Y, B.G(Lp.X, Lp.Y, Flat)), 30.f, 0.8f);
		}
		// Harpoons rusting in the flat's mud, here and there (the hunters' leavings).
		for (int32 h = 0; h < 22; ++h)
		{
			const float A = B.Rand(h * 3) * 2.f * PI, D = 4500.f + 6000.f * B.Rand(h * 7);
			const FVector P(FMath::Cos(A) * D, FMath::Sin(A) * D, 0.f);
			OcHarpoon(B, FVector(P.X, P.Y, B.G(P.X, P.Y, Flat) - 60.f), FVector(B.Rand(h) - 0.5f, B.Rand(h + 9) - 0.5f, 1.6f), 240.f, true);
		}
		B.Loop(TEXT("ocean.pound_spray"), C.L(C.A->GetActorLocation() + C.D.PoundSluiceDir() * (R + Thick)) * FVector(1.f, 1.f, 0.f) + FVector(0, 0, Flat + H), FRotator::ZeroRotator, 2.f);
	}

	// (the Colossus: the land's OlColossus (WROceanLandParts.cpp) since round 6: SM_OceanLandColossus_A face down in the
	// Gate Inlet, its chains, stake and the eye's glint; the inflatable figure of kit shapes it replaced is gone)

	// ------------------------------------------------------------------------------------------------ the Beacon Stack

	void BeaconStack(FOcCtx& C)
	{
		// A 70 m sea stack of eroded limestone drums 120 m off the shelf (its foot on the sea floor), a half-fallen Saltkin
		// causeway of block piers back to the shelf, a keeper's stair round the stack on corbels, the driftwood beacon (a
		// 6 m cone of lashed driftwood) under a cage of shell chimes on an iron hoop. Lit by a clan, its fire burns.
		FBuild& B = C.B;
		const float Foot = 0.f, Top = 7000.f - float(C.A->GetActorLocation().Z);   // the summit at 70 m over the sea
		const FLinearColor Lime = OcSRGB(0xC9, 0xA4, 0x6A) * 0.5f;
		const float Sea = C.SeaZ();
		// The stack: the made one (SM_OceanStack_A, origin at the sea on its axis, its summit 69.4 m over it: bedded
		// limestone, its soft beds weathered back, the wave-cut notch at the tide's reach, clefts down its joints). Its
		// radius at a height over the sea as the mesh lays it (ocean_meshes.py stack_a), for the stair round it.
		const auto BeaconR = [](float Zs) { return 1500.f - 600.f * (Zs + 360.f) / 7300.f; };
		const float Zscale = (Foot + Top - Sea) / 6940.f;
		// (look round 2: in the kit's rock, its seaward +X away from the causeway; its skins; fallen blocks round its foot,
		// and a broken stump of a second stack off its seaward side)
		// (in its own colours: OcGenRock)
		const bool bMade = OcGenRock(C, TEXT("SM_OceanStack_A"), FVector(0, 0, Sea), FRotator::ZeroRotator, FVector(1.f, 1.f, Zscale), true, true);
		if (bMade)
		{
			OcApron(C, FVector(0, 0, Sea), BeaconR(0.f), 18, 301, 180.f, 28.f, 1.4f);
			const FVector Stump(2600.f, -2100.f, Sea);
			const FRotator Rs(0.f, 140.f, 0.f);
			OcGenRock(C, TEXT("SM_OceanStack_C"), Stump, Rs, FVector(0.85f, 0.85f, 0.42f), true, true);
			OcTurfTop(C, Stump + FVector(0, 0, 1275.f * 0.42f - 8.f), 150.f, 341);
			OcApron(C, Stump, 470.f, 7, 331, 0.f, 0.f, 0.8f);
		}
		else
		{
			TArray<FVector> Prof;
			for (int32 d = 0; d <= 14; ++d)
			{
				const float T = d / 14.f;
				const float R = FMath::Lerp(1500.f, 900.f, T) * (0.9f + 0.18f * B.Rand(d)) - ((d % 3 == 1) ? 120.f : 0.f);   // drums with notches
				Prof.Add(FVector(T, R, R * 0.92f));
			}
			B.M.Lathe(FVector(0, 0, Foot - 400.f), FVector::UpVector, Top + 400.f, Prof, 20, Lime, 0.9f, 0.f, 7.f);
			for (int32 b = 0; b < 8; ++b) B.Box(FVector(0, 0, Foot + Top * 0.5f), FVector(1150.f, 400.f, Top * 0.5f + 300.f), FRotator(0.f, b * 22.5f, 0.f));
		}
		// The keeper's stair: two and a half turns up the stack. (look round 2: on the made stack its treads are cut into
		// the rock, a ledge 1.5 m deep with 2.7 m of headroom carved out of it along the same helix (stack_a's groove);
		// corbelled steps round the stand-in.)
		const int32 Steps = 240;
		for (int32 k = 0; k < Steps; ++k)
		{
			const float T = float(k) / Steps;
			const float A = T * 2.5f * 2.f * PI + PI;
			const float Z = Sea + 200.f + T * (Foot + Top - Sea - 200.f);
			const float R = BeaconR((Z - Sea) / Zscale) + (bMade ? -110.f : 120.f);
			const FVector P(FMath::Cos(A) * R, FMath::Sin(A) * R, Z);
			const FRotator Rt(0.f, FMath::RadiansToDegrees(A), 0.f);
			if (bMade)
			{
				B.K.Add(OcLime(0.86f + 0.12f * B.Rand(k)), FVector(300.f, 74.f, 24.f), P, Rt + FRotator(0.f, 0.f, 1.5f * (B.Rand(k + 9) - 0.5f)));
				B.Box(P, FVector(150.f, 37.f, 12.f), Rt);
				continue;
			}
			B.K.Add(OcLime(0.95f + 0.1f * B.Rand(k)), FVector(170.f, 70.f, 24.f), P, Rt);
			if (k % 3 == 0) B.K.Add(OcLime(0.82f), FVector(60.f, 50.f, 60.f), P - FVector(0, 0, 40.f) - Rt.RotateVector(FVector(60.f, 0, 0)), Rt);
			B.Box(P, FVector(85.f, 35.f, 12.f), Rt);
		}
		// The causeway: piers of blocks every 12 m west to the shelf, the middle two fallen (stubs in the surf).
		for (int32 p = 1; p <= 9; ++p)
		{
			const FVector At(-1500.f - p * 1200.f, 0.f, 0.f);
			const float G = B.G(At.X, At.Y, Foot - 300.f);
			const bool bFallen = p == 4 || p == 5;
			const float H = bFallen ? FMath::Max(80.f, Sea - G - 60.f) : Sea - G + 260.f;
			B.K.Add(OcLime(0.9f), FVector(300.f, 380.f, H), FVector(At.X, At.Y, G + H * 0.5f), FRotator(0.f, B.Rand(p) * 6.f, 0.f));
			B.Box(FVector(At.X, At.Y, G + H * 0.5f), FVector(150.f, 190.f, H * 0.5f));
			if (!bFallen && p != 3 && p != 6) B.K.Add(OcLime(1.0f), FVector(1240.f, 300.f, 40.f), FVector(At.X + 600.f, 0, Sea + 280.f));
			if (!bFallen && p != 3 && p != 6) B.Box(FVector(At.X + 600.f, 0, Sea + 280.f), FVector(620.f, 150.f, 20.f));
		}
		// The beacon: a cone of lashed driftwood on the summit, the shell-chime cage over it on an iron hoop.
		const FVector Sum(0, 0, Foot + Top + 50.f);
		for (int32 l = 0; l < 22; ++l)
		{
			const float A = l / 22.f * 2.f * PI;
			B.Limb(Sum + FVector(FMath::Cos(A) * 260.f, FMath::Sin(A) * 260.f, 0.f), Sum + FVector(FMath::Cos(A) * 30.f, FMath::Sin(A) * 30.f, 600.f), 14.f, 8.f, OcSRGB(0xA8, 0xA3, 0x9A) * 0.5f, 6);
		}
		for (int32 r = 0; r < 4; ++r) B.Line(Sum + FVector(-200.f + r * 30.f, -200.f, 120.f + r * 120.f), Sum + FVector(200.f - r * 30.f, 200.f, 120.f + r * 120.f), 3.f, 10.f, OcSRGB(0x8C, 0x7A, 0x5A) * 0.45f);
		for (int32 u = 0; u < 4; ++u) B.K.Rod(OcIron(), Sum + FRotator(0.f, u * 90.f, 0.f).RotateVector(FVector(380.f, 0, 0)), Sum + FVector(0, 0, 820.f), 8.f);
		B.K.Disc(OcIron(), Sum + FVector(0, 0, 720.f), FVector::UpVector, 520.f, 8.f);
		for (int32 s = 0; s < 18; ++s)
		{
			const FVector H = Sum + FRotator(0.f, s * 20.f, 0.f).RotateVector(FVector(255.f, 0, 715.f));
			B.K.Rod(OcNet(), H, H - FVector(0, 0, 60.f + 30.f * B.Rand(s)), 1.5f);
			B.K.Add(s % 2 ? OcShellPink() : OcShell(), FVector(14.f, 10.f, 5.f), H - FVector(0, 0, 70.f + 30.f * B.Rand(s)), FRotator(70.f, s * 20.f, 0.f), EWRLookMesh::Cone);
		}
		B.Box(Sum + FVector(0, 0, 300.f), FVector(220.f, 220.f, 300.f));
		B.Loop(TEXT("ocean.chime_wind"), Sum + FVector(0, 0, 700.f));
		// The fire (shows for the clans that lit it): its flame, its embers, a light that reaches 300 m over the shelf.
		if (C.A->GetNetMode() != NM_DedicatedServer)
		{
			USceneComponent* Fire = NewObject<USceneComponent>(C.A);
			Fire->SetupAttachment(C.A->GetRootComponent());
			Fire->SetRelativeLocation(Sum + FVector(0, 0, 250.f));
			Fire->RegisterComponent();
			if (USceneComponent* Fx = WRFx::Attach(Fire, TEXT("ocean.beacon_fire"), NAME_None, 3.f)) Fx->SetRelativeLocation(FVector::ZeroVector);
			UPointLightComponent* Lt = NewObject<UPointLightComponent>(C.A);
			Lt->SetupAttachment(Fire);
			Lt->SetLightColor(OcSRGB(0xFF, 0xA8, 0x58));
			Lt->SetIntensity(WRTune(TEXT("oceanWorld.beaconLight"), 200000.f));
			Lt->SetAttenuationRadius(WRTune(TEXT("oceanWorld.beaconRadius"), 30000.f));
			Lt->SetCastShadows(false);
			Lt->RegisterComponent();
			Fire->SetVisibility(false, true);
			C.A->Fire = Fire;
		}
	}

	// ------------------------------------------------------------------------------------------------ the Spouting Horn

	void SpoutingHorn(FOcCtx& C)
	{
		// A 3 m vent in the shelf down into the Blowhole Grotto (its surge drives the column: rising and high water only),
		// a Saltkin arch round it (two leaning pillars, a capstone carved with a wave), the worn footholds round the rim
		// that show where to stand to ride it (O-S3), and a 22 m rock stack beside it with the hidden ledge at 18 m.
		FBuild& B = C.B;
		const float G = B.G(0, 0, 0.f);
		for (int32 r = 0; r < 18; ++r)
		{
			const float A = r / 18.f * 360.f;
			const FRotator Ra(0.f, A, 0.f);
			B.K.Add(OcLime(0.8f + 0.15f * B.Rand(r)), FVector(90.f, 110.f, 70.f), Ra.RotateVector(FVector(200.f, 0, G - 10.f)), Ra);
			B.Box(Ra.RotateVector(FVector(200.f, 0, G - 10.f)), FVector(45.f, 55.f, 35.f), Ra);
			if (r % 3 == 0) B.K.Disc(FSurf::Stone(OcSRGB(0x5A, 0x50, 0x40) * 0.5f, 0.6f), Ra.RotateVector(FVector(290.f, 0, G + 2.f)), FVector::UpVector, 50.f, 4.f);   // a foothold
		}
		// (the vent's dark throat, where the Grotto isn't a land cave: a land cave's vent is a real shaft down into it)
		const bool bLandVent = C.D.Caves.ContainsByPredicate([](const FWROceanData::FCave& Cv) { return Cv.Id == TEXT("blowhole_grotto") && !Cv.LandCave.IsNone(); });
		if (!bLandVent) B.M.Lathe(FVector(0, 0, G - 900.f), FVector::UpVector, 900.f, { FVector(0.f, 160.f, 160.f), FVector(1.f, 150.f, 150.f) }, 14, OcSRGB(0x2A, 0x2A, 0x28) * 0.5f, 0.3f);
		// (look round 4: the arch, seen end on from the flats, read as a stone post with a box on it in new-cut stone. The
		// Saltkin's arch of the design, weathered: each pillar's stones their own size and shade, worn and a little out of
		// true, salt-white and lichened high up, wet, weeded and darker at the foot where the spray falls; a rough capstone.)
		const auto Worn = [&](float Tone, float Up, int32 Sd)
		{
			FSurf S = FSurf::Rock(FMath::Lerp(OcSRGB(0x9C, 0x98, 0x86), OcSRGB(0xC8, 0xC2, 0xAE), B.Rand(Sd)) * 0.5f * Tone, 0.9f);
			if (Up < 0.25f) S.Color = FMath::Lerp(S.Color, OcSRGB(0x4E, 0x52, 0x3C) * 0.45f, 1.f - Up / 0.25f);
			else if (B.Rand(Sd + 3) < 0.2f) S.Color = FMath::Lerp(S.Color, OcSRGB(0xB8, 0x8A, 0x3A) * 0.5f, 0.45f);
			return S;
		};
		for (int32 s = -1; s <= 1; s += 2)
		{
			const FVector Foot(0.f, s * 420.f, G);
			float Z = 0.f;
			for (int32 c = 0; c < 8; ++c)
			{
				const float Hc = 55.f + 25.f * B.Rand(c * 7 + s);
				const float Wc = 100.f + 30.f * B.Rand(c * 11 + s) - c * 3.f;
				B.K.Add(Worn(0.85f + 0.2f * B.Rand(c * 13 + s), Z / 540.f, c * 17 + s * 5), FVector(Wc, Wc * (0.85f + 0.2f * B.Rand(c + s)), Hc - 3.f), Foot + FVector(6.f * (B.Rand(c * 3 + s) - 0.5f), -s * Z * 0.14f, Z + Hc * 0.5f), FRotator(3.f * (B.Rand(c * 5) - 0.5f), 12.f * (B.Rand(c * 9 + s) - 0.5f), s * 8.f));
				Z += Hc;
				if (Z > 520.f) break;
			}
			B.Box(Foot + FVector(0, -s * 60.f, 270.f), FVector(55.f, 60.f, 270.f), FRotator(0.f, 0.f, s * 8.f));
		}
		B.K.Add(Worn(1.0f, 1.f, 91), FVector(150.f, 800.f, 85.f), FVector(0, 0, G + 580.f), FRotator(1.5f, 2.f, -1.f));
		B.K.Add(Worn(0.9f, 1.f, 92), FVector(110.f, 260.f, 30.f), FVector(10.f, 240.f, G + 632.f), FRotator(0.f, 6.f, 4.f));
		for (int32 w = 0; w < 3; ++w) B.K.Ring(OcLimeDark(), FVector(76.f, -120.f + w * 120.f, G + 570.f), 28.f, 6.f, 6.f, 6, 0.f, 180.f, 1.f);
		// The stack and its hidden ledge (O-S3: the Horn's launch throws you up to it).
		const FVector St(-1400.f, 600.f, G);
		// (the made stack: SM_OceanStack_C, origin at the sea, 14 m over it, stretched to 22 m over the shelf and a little
		// broader; its notch where the waves reach it)
		const float StSea = C.SeaZ();
		// (in its own colours: OcGenRock)
		const FRotator Rh(0.f, OcSeaYaw(B, FVector(St.X, St.Y, 0.f), 3000.f), 0.f);
		const FVector Sh(1.15f, 1.15f, FMath::Max(0.5f, (G + 2200.f - StSea) / 1400.f));
		if (OcGenRock(C, TEXT("SM_OceanStack_C"), FVector(St.X, St.Y, StSea), Rh, Sh, true, true))
		{
			OcTurfTop(C, FVector(St.X, St.Y, StSea + 1275.f * Sh.Z - 8.f), 170.f, 361);
			OcApron(C, FVector(St.X, St.Y, StSea), 600.f, 10, 351, FMath::RadiansToDegrees(FMath::Atan2(-St.Y, -St.X)), 35.f, 1.f);
		}
		else
		{
			B.M.Lathe(St - FVector(0, 0, 300.f), FVector::UpVector, 2500.f, { FVector(0.f, 600.f, 560.f), FVector(0.5f, 480.f, 440.f), FVector(0.8f, 420.f, 400.f), FVector(1.f, 300.f, 280.f) }, 14, OcSRGB(0xC9, 0xA4, 0x6A) * 0.5f, 0.9f, 0.f, 3.f);
			for (int32 b = 0; b < 4; ++b) B.Box(St + FVector(0, 0, 1100.f), FVector(500.f, 260.f, 1400.f), FRotator(0.f, b * 45.f, 0.f));
		}
		const FVector Ledge = St + FVector(450.f, -150.f, 1800.f);
		B.K.Add(OcLime(0.95f), FVector(500.f, 360.f, 60.f), Ledge);
		B.Box(Ledge, FVector(250.f, 180.f, 30.f));
		// The Saltkin watch hut on the ledge: three low walls, a driftwood roof, a sleeping mat.
		OcCoursedWall(B, Ledge + FVector(-200.f, -150.f, 30.f), Ledge + FVector(-200.f, 150.f, 30.f), 160.f, 40.f, 80.f, 40.f);
		OcCoursedWall(B, Ledge + FVector(-200.f, 150.f, 30.f), Ledge + FVector(80.f, 150.f, 30.f), 160.f, 40.f, 80.f, 40.f);
		for (int32 r = 0; r < 6; ++r) B.K.Rod(OcDrift(), Ledge + FVector(-220.f, -160.f + r * 60.f, 200.f), Ledge + FVector(100.f, -160.f + r * 60.f, 180.f), 9.f);
		B.K.Add(OcNet(), FVector(180.f, 80.f, 6.f), Ledge + FVector(-80.f, -60.f, 34.f));
	}

	// ------------------------------------------------------------------------------------------------ the Dyke

	void DykeHead(FOcCtx& C)
	{
		// The landward tower of the Long Dyke: 8 m square, 25 m tall in big coursed blocks, a gate stair up the land side
		// to a door at 3 m, and on the seaward face the door the dyke's wall top leaves by; over it the empty iron
		// key-hook the size of a man (the key the king held, gone: story beat 5), and under the hook the iron-bound vault
		// door (O-S2: the Sluice key opens it). A phosphor lamp niche high on the sea face.
		FBuild& B = C.B;
		const float G = B.G(0, 0, 0.f);
		const float S = 800.f, H = 2500.f;
		// (the made tower: SM_OceanDykeTower_A, its top here, 7 m of it in the ground)
		// (look round 2: in the kit's rock as the Pound's dressed stone, near black in M_Rock; the tide's band round its foot)
		// (in its own colours: OcGenRock)
		// (look round 3: a plain dark box with crenellations; now the stumps' weathered stone, its top courses broken)
		// (look round 5: the stumps' mesh is weeded dark from 5 m under its top (its sea line): on the strand the head stood
		// black. Its own: dark only at its wet foot.)
		const bool bMadeHead = OcGenRock(C, OcGenMesh(TEXT("SM_OceanDykeHead_A")) ? TEXT("SM_OceanDykeHead_A") : TEXT("SM_OceanDykeTower_B"), FVector(0, 0, G + H + 120.f), FRotator(0.f, 90.f, 0.f), FVector(1.f), true, true);
		if (bMadeHead)
		{
			const float MeanL = WRTide::MeanZ() - float(C.A->GetActorLocation().Z);
			if (MeanL + 160.f > G)
			{
				for (int32 sd = 0; sd < 4; ++sd)
				{
					const FRotator Rb(0.f, sd * 90.f, 0.f);
					const float Zw0 = G - 20.f, Zw1 = MeanL + 70.f;
					if (Zw1 > Zw0) B.K.Add(OcWeedBand(), FVector(5.f, S + 6.f, Zw1 - Zw0), Rb.RotateVector(FVector(S * 0.5f + 3.5f, 0, (Zw0 + Zw1) * 0.5f)), Rb);
					if (Zw1 > Zw0) B.K.Add(OcWeedBand(), FVector(52.f, 98.f, Zw1 - Zw0), Rb.RotateVector(FVector(S * 0.5f + 24.f, S * 0.5f, (Zw0 + Zw1) * 0.5f)), Rb);   // (its corners' bonded stones)
					B.K.Add(FSurf::Stone(OcSRGB(0x9A, 0x96, 0x86) * 0.45f, 0.95f), FVector(4.f, S + 4.f, 50.f), Rb.RotateVector(FVector(S * 0.5f + 3.f, 0, MeanL + 95.f)), Rb);
				}
			}
		}
		else
		{
			for (int32 sd = 0; sd < 4; ++sd)
			{
				const FRotator R(0.f, sd * 90.f, 0.f);
				const FVector A = R.RotateVector(FVector(S * 0.5f, -S * 0.5f, G)), Bt = R.RotateVector(FVector(S * 0.5f, S * 0.5f, G));
				OcCoursedWall(B, A, Bt, H, 90.f, 160.f, 80.f, 1.f, true);
			}
		}
		if (!bMadeHead)
		{
			B.K.Add(OcLime(1.05f), FVector(S + 60.f, S + 60.f, 50.f), FVector(0, 0, G + H + 25.f));
			for (int32 m = 0; m < 12; ++m) B.K.Add(OcLime(0.95f), FVector(90.f, 90.f, 70.f), FRotator(0.f, m * 30.f, 0.f).RotateVector(FVector(S * 0.5f, 0, 0)) * FVector(1, 1, 0) + FVector(0, 0, G + H + 85.f));
			B.Box(FVector(0, 0, G + H + 25.f), FVector(S * 0.5f + 30.f, S * 0.5f + 30.f, 25.f));
		}
		// The gate stair (land side, -X): 10 steps up to the door's sill at 3 m.
		for (int32 k = 0; k < 10; ++k)
		{
			B.K.Add(OcLime(0.95f), FVector(40.f, 260.f, 300.f - k * 30.f), FVector(-S * 0.5f - 60.f - (9 - k) * 40.f, 0.f, G + (300.f - k * 30.f) * 0.5f));
			B.Box(FVector(-S * 0.5f - 60.f - (9 - k) * 40.f, 0.f, G + (300.f - k * 30.f) * 0.5f), FVector(20.f, 130.f, (300.f - k * 30.f) * 0.5f));
		}
		B.K.Add(OcTimber(0.6f), FVector(14.f, 160.f, 240.f), FVector(-S * 0.5f - 6.f, 0, G + 420.f));
		// The seaward face (+X): the dyke's door at the wall top's level, the key-hook over it, the vault door under.
		const float Wt = WRTide::MeanZ() + C.D.DykeWallTop - C.A->GetActorLocation().Z;
		B.K.Add(OcIron(), FVector(10.f, 180.f, 230.f), FVector(S * 0.5f + 8.f, 0, Wt + 140.f));
		B.K.Ring(OcLime(1.1f), FVector(S * 0.5f + 20.f, 0, Wt + 250.f), 100.f, 40.f, 60.f, 7, 0.f, 180.f, 2.f);
		const FVector Hook(S * 0.5f + 30.f, 0, Wt + 520.f);
		B.K.Add(OcRust(), FVector(40.f, 40.f, 60.f), Hook);                                                // the hook's boss
		B.K.Rod(OcRust(), Hook + FVector(10.f, 0, -20.f), Hook + FVector(70.f, 0, -20.f), 18.f);
		B.K.Rod(OcRust(), Hook + FVector(70.f, 0, -20.f), Hook + FVector(70.f, 0, -200.f), 18.f);
		B.K.Rod(OcRust(), Hook + FVector(70.f, 0, -200.f), Hook + FVector(30.f, 0, -170.f), 16.f);         // empty
		// The vault door (land floor level on the sea face's foot): planks, three iron straps, a keyhole plate.
		B.K.Add(OcTimber(0.5f), FVector(16.f, 150.f, 220.f), FVector(S * 0.5f + 10.f, 260.f, G + 110.f));
		for (int32 st = 0; st < 3; ++st) B.K.Add(OcIron(), FVector(20.f, 156.f, 14.f), FVector(S * 0.5f + 16.f, 260.f, G + 30.f + st * 80.f));
		B.K.Add(OcIron(), FVector(22.f, 26.f, 36.f), FVector(S * 0.5f + 18.f, 300.f, G + 110.f));
		B.N.Add(OcPhosphor(), FVector(10.f, 60.f, 60.f), FVector(S * 0.5f + 6.f, -250.f, G + H - 300.f));
		B.Lamp(FVector(S * 0.5f + 80.f, -250.f, G + H - 300.f), OcSRGB(0x5A, 0xE0, 0xC8), 1800.f, 1400.f);
	}

	void LongDyke(FOcCtx& C)
	{
		// Eleven tower stumps 200 m apart from the Dyke Head out to the reef and curving north, joined by the sunken wall
		// top (3 m wide at -1.0 m: dry at low tide, 2.2 m under at high). Each stump 8 m square, standing 2-6 m over mean
		// water, a phosphor lamp niche on its sea face. Stump 7 holds the Drowned Hall's one-way Sluice Door.
		FBuild& B = C.B;
		const float Mean = WRTide::MeanZ();
		const float WallTop = Mean + C.D.DykeWallTop - C.A->GetActorLocation().Z;
		const TArray<FVector>& T = C.D.DykeTowers;
		for (int32 i = 0; i < T.Num(); ++i)
		{
			const FVector Lp = C.L(FVector(T[i].X, T[i].Y, C.A->GetActorLocation().Z));
			const float G = B.G(Lp.X, Lp.Y, WallTop - 300.f);
			const float Top = WallTop + 100.f + 200.f + 400.f * B.Rand(i * 11);
			if (i > 0)
			{
				// The stump: the made one (SM_OceanDykeTower_A: dressed limestone in 80 cm courses, its top worn round, 32 m
				// down from its top into the sea floor), turned a quarter at a time and a little off true. (look round 2: in the
				// Pound's dressed stone; every third one broken at its top (_B: its top courses half gone), its fallen blocks
				// in the shallows round it; the tide's band of weed and barnacles round each.)
				const float SYaw = 90.f * FMath::FloorToFloat(4.f * B.Rand(i * 7 + 1)) + 6.f * (B.Rand(i) - 0.5f);
				const bool bBrokenTop = i % 3 == 2;
				const float MadeTop = Top + (bBrokenTop ? 300.f : 0.f);   // (its broken courses stood over its neighbours' tops)
				// (in its own colours: OcGenRock)
				const bool bMadeStump = OcGenRock(C, bBrokenTop ? TEXT("SM_OceanDykeTower_B") : TEXT("SM_OceanDykeTower_A"), Lp + FVector(0, 0, MadeTop), FRotator(0.f, SYaw, 0.f), FVector(1.f), true, true);
				if (bMadeStump)
				{
					const FRotator Rsy(0.f, SYaw, 0.f);
					const float MeanL = Mean - float(C.A->GetActorLocation().Z);
					for (int32 sd = 0; sd < 4; ++sd)
					{
						const FRotator Rb = Rsy + FRotator(0.f, sd * 90.f, 0.f);
						const float Zw0 = G - 20.f, Zw1 = MeanL + 60.f + 30.f * B.Rand(i * 9 + sd);   // (to the floor: its pale stones under the water read as a pale slab round it)
						if (Zw1 > Zw0) B.K.Add(OcWeedBand(), FVector(5.f, 806.f, Zw1 - Zw0), Lp + Rb.RotateVector(FVector(403.5f, 0, 0)) + FVector(0, 0, (Zw0 + Zw1) * 0.5f), Rb);
						B.K.Add(FSurf::Stone(OcSRGB(0x9A, 0x96, 0x86) * 0.45f, 0.95f), FVector(4.f, 804.f, 40.f + 30.f * B.Rand(i + sd)), Lp + Rb.RotateVector(FVector(403.f, 0, 0)) + FVector(0, 0, Zw1 + 20.f), Rb);
						// (look round 4: each corner's bonded stones stand 45 cm past the next face, course by course, and under the
						// water they drew a stair-stepped pale column down every corner: the weed over them too)
						if (MeanL - 15.f > Zw0)
						{
							const float WTop = MeanL - 15.f, Zc = (Zw0 + WTop) * 0.5f, Hc = WTop - Zw0;
							B.K.Add(OcWeedBand(), FVector(52.f, 98.f, Hc), Lp + Rb.RotateVector(FVector(424.f, 400.f, 0)) + FVector(0, 0, Zc), Rb);
							B.K.Add(OcWeedBand(), FVector(98.f, 52.f, Hc), Lp + Rb.RotateVector(FVector(400.f, 424.f, 0)) + FVector(0, 0, Zc), Rb);
						}
					}
					if (bBrokenTop)
					{
						for (int32 f = 0; f < 6; ++f)
						{
							const float Af = 360.f * B.Rand(i * 31 + f * 7), Df = 520.f + 700.f * B.Rand(i * 17 + f);
							const FVector Fp = Lp + FRotator(0.f, Af, 0.f).Vector() * Df;
							const float Gf = B.G(Fp.X, Fp.Y, WallTop - 300.f);
							B.K.Add(OcLime(0.82f + 0.15f * B.Rand(f + i)), FVector(150.f + 60.f * B.Rand(f * 3 + i), 45.f, 78.f), FVector(Fp.X, Fp.Y, Gf + 22.f), FRotator(30.f * (B.Rand(f * 5 + i) - 0.5f), Af + 90.f * B.Rand(f * 9 + i), 40.f * (B.Rand(f * 13 + i) - 0.5f)));
						}
					}
				}
				else
				{
					for (int32 sd = 0; sd < 4; ++sd)
					{
						const FRotator R(0.f, sd * 90.f + 8.f * B.Rand(i), 0.f);
						OcCoursedWall(B, Lp + R.RotateVector(FVector(400.f, -400.f, 0.f)) + FVector(0, 0, G), Lp + R.RotateVector(FVector(400.f, 400.f, 0.f)) + FVector(0, 0, G), Top - G, 80.f, 160.f, 80.f, 0.9f, true);
					}
					B.K.Add(OcLime(0.85f), FVector(780.f, 780.f, 40.f), Lp + FVector(0, 0, Top + 10.f));
					B.Box(Lp + FVector(0, 0, Top + 10.f), FVector(390.f, 390.f, 20.f));
				}
				B.N.Add(OcPhosphor(), FVector(10.f, 50.f, 50.f), Lp + FVector(405.f, 0, Top - 120.f));
				B.Lamp(Lp + FVector(470.f, 0, Top - 120.f), OcSRGB(0x5A, 0xE0, 0xC8), 900.f, 1000.f);
				if (i == 6)
				{
					// The Sluice Door: a bronze-bound hatch in the stump's landward face at the wall top, barred inside.
					B.K.Add(OcVerdigris(), FVector(16.f, 160.f, 200.f), Lp + FVector(-408.f, 0, WallTop + 110.f));
					B.K.Add(OcBronze(), FVector(20.f, 170.f, 18.f), Lp + FVector(-412.f, 0, WallTop + 150.f));
				}
			}
			// The wall top to the next stump.
			if (i + 1 < T.Num())
			{
				const FVector Ln = C.L(FVector(T[i + 1].X, T[i + 1].Y, C.A->GetActorLocation().Z));
				const FVector A(Lp.X, Lp.Y, 0.f), Bn(Ln.X, Ln.Y, 0.f);
				const FVector D = (Bn - A).GetSafeNormal2D();
				const FVector From = A + D * 420.f, To = Bn - D * 420.f;
				const float L = FVector::Dist2D(From, To);
				const FRotator R(0.f, FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)), 0.f);
				for (float s = 0.f; s < L; s += 180.f)
				{
					// Its blocks: the wall's top course (worn) and its sides down to the sea floor (two courses showing).
					const FVector P = From + D * (s + 90.f);
					const float Gp = B.G(P.X, P.Y, WallTop - 300.f);
					// (look round 3: pale limestone a metre under the sea's shallow glow read as a pale slab ringing the stumps:
					// grown over dark with weed and wrack, as a causeway the tide covers twice a day is)
					const FSurf Wrack = FSurf::Stone(FMath::Lerp(OcSRGB(0x3A, 0x40, 0x26), OcSRGB(0x5A, 0x58, 0x46), B.Rand(int32(s) + i * 7)) * 0.45f, 0.5f);
					// (look round 4: each block tipped its own way drew a stair-stepped edge under the sea's surface: laid true
					// with the wall, the course below flush with it)
					B.K.Add(Wrack, FVector(178.f, 300.f, 60.f), FVector(P.X, P.Y, WallTop - 30.f), R);
					if (WallTop - 60.f > Gp) B.K.Add(FSurf::Stone(OcSRGB(0x2E, 0x34, 0x22) * 0.45f, 0.5f), FVector(180.f, 300.f, WallTop - 60.f - Gp), FVector(P.X, P.Y, (WallTop - 60.f + Gp) * 0.5f), R);
				}
				B.SegBox(From + FVector(0, 0, WallTop - 30.f), To + FVector(0, 0, WallTop - 30.f), 150.f, 30.f);
			}
		}
	}

	// ------------------------------------------------------------------------------------------------ the reef towers

	void ReefLighthouse(FOcCtx& C)
	{
		// A Saltkin lighthouse on the reef crest: a round tower 6 m across, broken at 20 m and leaning 8 degrees seaward
		// (east), a stair inside up to the open lamp room where the shrine is; bronze ladles with their bottoms knocked out
		// hang from every sill (the funayurei charm), clinking.
		FBuild& B = C.B;
		const float G = B.G(0, 0, -100.f);
		const FRotator Lean(-8.f, 0.f, 0.f);             // pitch down toward +X (seaward)
		const auto P = [&](float X, float Y, float Z) { return FVector(0, 0, G) + Lean.RotateVector(FVector(X, Y, Z)); };
		const float H = 2000.f;
		for (int32 c = 0; c < int32(H / 50.f); ++c)
		{
			const int32 N = 22;
			for (int32 s = 0; s < N; ++s)
			{
				const float A = (s + (c % 2) * 0.5f) / N * 360.f;
				// Broken top: courses above 17 m only on the landward half, jagged.
				if (c * 50.f > 1700.f && (FMath::Cos(FMath::DegreesToRadians(A)) > -0.1f || B.Rand(c * 31 + s) < 0.4f)) continue;
				// Windows every 4 m (one a course band): a gap.
				if (c % 80 > 0 && (c % 16) >= 12 && (c % 16) <= 14 && (s == 0 || s == 11)) continue;
				const FRotator Ra = Lean + FRotator(0.f, A, 0.f);
				B.K.Add(OcLime(0.88f + 0.18f * B.Rand(c * 19 + s)), FVector(60.f, 2.f * PI * 300.f / N + 2.f, 48.f), P(0, 0, 25.f + c * 50.f) + Ra.RotateVector(FVector(300.f, 0, 0)), Ra);
			}
		}
		for (int32 b = 0; b < 6; ++b) B.Box(P(0, 0, H * 0.5f), FVector(320.f, 140.f, H * 0.5f), Lean + FRotator(0.f, b * 30.f, 0.f));
		// The stair inside (blocks winding up the inner wall; collision per step).
		for (int32 k = 0; k < 64; ++k)
		{
			const float A = k / 64.f * 4.f * PI;
			const FVector Sp = P(FMath::Cos(A) * 200.f, FMath::Sin(A) * 200.f, 30.f + k * 28.f);
			B.K.Add(OcLime(0.92f), FVector(150.f, 60.f, 26.f), Sp, Lean + FRotator(0.f, FMath::RadiansToDegrees(A) + 90.f, 0.f));
			B.Box(Sp, FVector(75.f, 30.f, 13.f), Lean + FRotator(0.f, FMath::RadiansToDegrees(A) + 90.f, 0.f));
		}
		B.K.Add(OcLime(0.95f), FVector(560.f, 560.f, 30.f), P(0, 0, 1820.f), Lean, EWRLookMesh::Cylinder);
		B.Box(P(0, 0, 1820.f), FVector(270.f, 270.f, 15.f), Lean);
		// The ladles: on cords from the window sills and the broken rim, bottoms knocked out.
		for (int32 l = 0; l < 24; ++l)
		{
			const float A = l / 24.f * 2.f * PI;
			const FVector Hang = P(FMath::Cos(A) * 340.f, FMath::Sin(A) * 340.f, 700.f + (l % 3) * 400.f);
			B.K.Rod(OcNet(), Hang, Hang - FVector(0, 0, 50.f), 1.5f);
			B.K.Add(OcVerdigris(), FVector(18.f, 18.f, 10.f), Hang - FVector(0, 0, 60.f), FRotator(0.f, l * 15.f, 0.f), EWRLookMesh::Cylinder);
			B.K.Rod(OcVerdigris(), Hang - FVector(0, 0, 55.f), Hang - FVector(0, 0, 10.f), 2.5f);
		}
		B.Loop(TEXT("ocean.ladles_clink"), P(0, 0, 900.f));
		B.Loop(TEXT("ocean.surf_crest"), FVector(400.f, 0, C.SeaZ()), FRotator::ZeroRotator, 2.f);
	}

	void BellTower(FOcCtx& C)
	{
		// The top of the Drowned Hall's bell tower in the crest's lee: 4 m square, its louvred openings and the phosphor
		// finial, its stairwell running down 18 m into the Bell Chamber (way in 1). At midnight high tide the shutter over
		// its east window stands open (O-S1).
		FBuild& B = C.B;
		const float Mean = WRTide::MeanZ() - C.A->GetActorLocation().Z;
		// Its well runs down to the Bell Chamber's floor and opens into the passage to it (the Hall builds the passage),
		// a door in the side facing the chamber; without a Hall in the data, 18 m down as the cook has it.
		const FWROceanData::FHallRoom* Chamber = C.D.FindHallRoom(TEXT("bell_chamber"));
		const float Base = Chamber ? float(Chamber->At.Z - C.A->GetActorLocation().Z) : Mean - 1800.f, Top = Mean + 540.f;
		int32 DoorSide = -1;
		if (Chamber)
		{
			const FVector To = C.L(FVector(Chamber->At.X, Chamber->At.Y, C.A->GetActorLocation().Z));
			const float Ang = FMath::RadiansToDegrees(FMath::Atan2(float(To.Y), float(To.X)));
			DoorSide = (FMath::RoundToInt(FRotator::ClampAxis(Ang) / 90.f)) % 4;
		}
		const float DoorH = 460.f, DoorW = 150.f;
		// (look round 2: a course was one block a side, a stack of slabs. Now dressed blocks breaking joint, the corners
		// quoined (long and short stones by turns), the shaft's foot wet and weeded to the tide's band, a string course
		// where the belfry stage starts, round arches over its openings, a cornice, a stepped stone spire with corner
		// pinnacles.)
		const float Gr = B.G(0, 0, Mean - 300.f);
		for (int32 c = 0; c < int32((Top - Base) / 50.f); ++c)
		{
			const float Z = Base + 25.f + c * 50.f;
			const float Wet = FMath::Clamp((Mean + 80.f - Z) / 160.f, 0.f, 1.f);
			for (int32 sd = 0; sd < 4; ++sd)
			{
				const FRotator R(0.f, sd * 90.f, 0.f);
				// The louvred openings near the top (the bell's voice comes out), the window low on the east face, the door
				// at the foot toward the chamber.
				const bool bLouvre = Z > Mean + 100.f && Z < Mean + 400.f;
				const bool bWindow = sd == 0 && Z > Mean - 320.f && Z < Mean - 120.f;
				const bool bDoor = sd == DoorSide && Z < Base + DoorH;
				const float Half = bLouvre || bWindow || bDoor ? (bDoor ? (200.f - DoorW) * 0.5f : 35.f) : 0.f;
				// This course's run along the face: corners bonded by turns (the quoin runs past the corner every other course).
				const float Run0 = -225.f + ((c + sd) % 2 ? 50.f : 0.f), Run1 = 225.f - ((c + sd) % 2 ? 0.f : 50.f);
				float U = Run0;
				for (int32 n = 0; U < Run1 - 5.f; ++n)
				{
					const bool bQuoin = n == 0;
					float Ln = bQuoin ? ((c % 2) ? 110.f : 70.f) : 90.f + 60.f * B.Rand(c * 31 + sd * 7 + n);
					if (Run1 - (U + Ln) < 40.f) Ln = Run1 - U;
					const float U0 = U, U1 = U + Ln;
					U = U1;
					// (the opening's gap)
					float A0 = U0, A1 = U1;
					if (Half > 0.f)
					{
						const float G0 = -200.f + Half * 2.f, G1 = -G0;   // (the gap between its piers)
						if (U0 >= G0 && U1 <= G1) continue;
						if (U0 < G0 && U1 > G0) A1 = G0;
						if (U0 < G1 && U1 > G1) A0 = G1;
						if (A1 - A0 < 10.f) continue;
					}
					FSurf S = OcLime((bQuoin ? 1.04f : 0.84f + 0.16f * B.Rand(c * 9 + sd * 3 + n)));
					if (Wet > 0.f) { S.Color = FMath::Lerp(S.Color, OcWetLime().Color, Wet); S.Rough = FMath::Lerp(S.Rough, 0.45f, Wet); }
					B.K.Add(S, FVector(50.f, A1 - A0 - 2.f, 48.f), R.RotateVector(FVector(200.f + (bQuoin ? 2.f : 0.f), (A0 + A1) * 0.5f, Z)), R);
				}
				if (bLouvre && c % 2 == 0) B.K.Add(OcTimber(0.5f), FVector(16.f, 260.f, 10.f), R.RotateVector(FVector(196.f, 0, Z)), R + FRotator(30.f, 0.f, 0.f));
			}
		}
		for (int32 sd = 0; sd < 4; ++sd)
		{
			const FRotator R(0.f, sd * 90.f, 0.f);
			// the plinth where it meets the reef, the string course under the belfry, the cornice
			if (Gr > Base) B.K.Add(OcLime(0.78f), FVector(80.f, 490.f, 60.f), R.RotateVector(FVector(205.f, 0, Gr + 20.f)), R);
			B.K.Add(OcLime(1.02f), FVector(70.f, 500.f, 24.f), R.RotateVector(FVector(210.f, 0, Mean + 75.f)), R);
			B.K.Add(OcLime(1.04f), FVector(84.f, 530.f, 34.f), R.RotateVector(FVector(214.f, 0, Top + 8.f)), R);
			// a round arch over the belfry opening (voussoirs in the face's plane)
			B.K.Frame = FTransform(R + FRotator(0.f, 90.f, 0.f), R.RotateVector(FVector(200.f, 0, Mean + 370.f)));
			B.K.Ring(OcLime(1.0f), FVector::ZeroVector, 130.f, 28.f, 52.f, 7, 0.f, 180.f, 1.5f);
			B.K.Frame = FTransform::Identity;
			// the tide's weed and barnacles round the shaft's foot
			if (Gr < Mean + 60.f)
			{
				const float W0 = Gr - 20.f, W1 = Mean + 40.f + 30.f * B.Rand(sd);
				if (W1 > W0) B.K.Add(OcWeedBand(), FVector(4.f, 452.f, W1 - W0), R.RotateVector(FVector(227.f, 0, (W0 + W1) * 0.5f)), R);
				B.K.Add(OcBarnacle(), FVector(3.f, 450.f, 40.f), R.RotateVector(FVector(227.f, 0, W1 + 20.f)), R);
			}
			// a pinnacle on each corner of the cornice
			const FVector Cn = FRotator(0.f, sd * 90.f + 45.f, 0.f).Vector() * 300.f + FVector(0, 0, Top + 25.f);
			B.K.Add(OcLime(0.98f), FVector(50.f, 50.f, 60.f), Cn + FVector(0, 0, 30.f), FRotator(0.f, 45.f, 0.f));
			B.K.Spike(OcLime(1.02f), Cn + FVector(0, 0, 60.f), FVector::UpVector, 46.f, 140.f);
		}
		for (int32 sd = 0; sd < 4; ++sd)
		{
			const FRotator R(0.f, sd * 90.f, 0.f);
			if (sd != DoorSide) { B.Box(R.RotateVector(FVector(200.f, 0, (Base + Top) * 0.5f)), FVector(25.f, 200.f, (Top - Base) * 0.5f), R); continue; }
			B.Box(R.RotateVector(FVector(200.f, 0, (Base + DoorH + Top) * 0.5f)), FVector(25.f, 200.f, (Top - Base - DoorH) * 0.5f), R);
			for (int32 s = -1; s <= 1; s += 2) B.Box(R.RotateVector(FVector(200.f, s * (200.f + DoorW) * 0.5f, Base + DoorH * 0.5f)), FVector(25.f, (200.f - DoorW) * 0.5f, DoorH * 0.5f), R);
		}
		// The well's floor at its foot.
		B.K.Add(OcLime(0.8f), FVector(380.f, 380.f, 30.f), FVector(0, 0, Base - 15.f));
		B.Box(FVector(0, 0, Base - 20.f), FVector(190.f, 190.f, 20.f));
		// The spire (stepped stone, a cone over it) and the finial (a bronze fish on a rod, phosphor-painted).
		for (int32 st = 0; st < 3; ++st) B.K.Add(OcLime(0.95f + 0.04f * st), FVector(430.f - st * 70.f, 430.f - st * 70.f, 30.f), FVector(0, 0, Top + 40.f + st * 30.f));
		B.K.Spike(OcLime(1.0f), FVector(0, 0, Top + 120.f), FVector::UpVector, 300.f, 300.f);
		B.K.Rod(OcVerdigris(), FVector(0, 0, Top + 400.f), FVector(0, 0, Top + 560.f), 8.f);
		B.K.Add(OcVerdigris(), FVector(70.f, 14.f, 26.f), FVector(0, 0, Top + 570.f));
		B.N.Add(OcPhosphor(), FVector(74.f, 16.f, 28.f), FVector(0, 0, Top + 570.f));
		B.Lamp(FVector(0, 0, Top + 580.f), OcSRGB(0x5A, 0xE0, 0xC8), 700.f, 900.f);
		// The stair down the well: steps round the inner walls to the Bell Chamber.
		const int32 StairSteps = FMath::Clamp(int32((Mean + 200.f - Base) / 33.f), 4, 80);
		for (int32 k = 0; k < StairSteps; ++k)
		{
			const int32 Side = (k / 15) % 4;
			const float T = (k % 15) / 15.f;
			const FRotator R(0.f, Side * 90.f, 0.f);
			const FVector Sp = R.RotateVector(FVector(130.f, -150.f + T * 300.f, Mean + 200.f - k * 33.f));
			B.K.Add(OcLime(0.85f), FVector(90.f, 30.f, 24.f), Sp, R);
			B.Box(Sp, FVector(45.f, 15.f, 12.f), R);
		}
		// The O-S1 shutter: a weed-hung bronze shutter over the east window (the secret's spot opens it).
		B.K.Add(OcVerdigris(), FVector(10.f, 300.f, 190.f), FVector(228.f, 0, Mean - 220.f));
		B.K.Add(OcWeed(), FVector(6.f, 280.f, 120.f), FVector(234.f, 0, Mean - 250.f));
	}

	// ------------------------------------------------------------------------------------------------ shrines' settings

	void Shrine(FOcCtx& C)
	{
		// The settings round each shrine (the brazier itself is the shrine's own: WRWorldSites' Ocean look).
		FBuild& B = C.B;
		const float G = B.G(0, 0, 0.f);
		if (C.A->Kind == TEXT("shrine_mirror_pool"))
		{
			// A round Saltkin tide pool 12 m across carved into a basin: a dressed rim of curved blocks, three steps down,
			// the water standing in it (the sea's: it fills on every tide), a stone post in the middle for the bowl.
			for (int32 s = 0; s < 32; ++s)
			{
				const FRotator R(0.f, s * 11.25f, 0.f);
				B.K.Add(OcLime(0.98f + 0.08f * B.Rand(s)), FVector(80.f, 125.f, 50.f), R.RotateVector(FVector(640.f, 0, G + 10.f)), R);
				B.K.Add(OcLime(0.85f), FVector(70.f, 110.f, 40.f), R.RotateVector(FVector(560.f, 0, G - 40.f)), R);
				B.Box(R.RotateVector(FVector(640.f, 0, G + 10.f)), FVector(40.f, 62.f, 25.f), R);
			}
			B.K.Add(FSurf::Glaze(OcSRGB(0x3E, 0x8C, 0x7A) * 0.45f, 0.05f), FVector(1100.f, 1100.f, 8.f), FVector(0, 0, G - 60.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			return;
		}
		if (C.A->Kind == TEXT("shrine_gate"))
		{
			// A ring of seven bronze bollards on the salt flat round where the brazier stands.
			for (int32 b = 0; b < 7; ++b) OcBollard(B, FRotator(0.f, b * 360.f / 7.f, 0.f).RotateVector(FVector(420.f, 0, 0)) + FVector(0, 0, B.G(0, 0, 0.f)), b * 51.f, 0.45f);
			return;
		}
		if (C.A->Kind == TEXT("shrine_driftwood"))
		{
			// Shell chimes on driftwood posts round the brazier, a ring of white stones.
			for (int32 p = 0; p < 5; ++p) OcChimeBeacon(B, FRotator(0.f, p * 72.f + 20.f, 0.f).RotateVector(FVector(380.f, 0, 0)) + FVector(0, 0, B.G(0, 0, 0.f)), p * 72.f, 3.f, p % 3);
			for (int32 s = 0; s < 16; ++s) B.K.Add(OcShell(), FVector(30.f, 24.f, 14.f), FRotator(0.f, s * 22.5f, 0.f).RotateVector(FVector(240.f, 0, G + 6.f)), FRotator(0.f, s * 22.5f, 0.f));
			return;
		}
		if (C.A->Kind == TEXT("shrine_kelp_stack"))
		{
			// A 14 m sea stack you climb out of the water to: ledges like steps up its weather side, a cleft at the top
			// for the brazier, gulls' white streaks down the faces.
			const FWROceanData::FPlace* Site = C.D.FindSite(TEXT("shrine_kelp_stack"));
			const float H = Site && Site->Stack > 0.f ? Site->Stack : 1400.f;
			const float Sea = C.SeaZ();
			const float Top = Sea + H;
			// The stack (SM_OceanStack_B, origin at the sea, its broken top H over it) and its radius at a height over the
			// sea as the mesh lays it (ocean_meshes.py stack_b), for the ledges up it.
			const float Zs = H / 1400.f;
			const auto StackR = [Zs](float Z) { const float M = Z / Zs; return M >= 0.f ? 520.f - 160.f * M / 1400.f : 520.f + 180.f * FMath::Min(1.f, -M / 1380.f); };
			// (in its own colours: OcGenRock)
			const FRotator Rst(0.f, OcSeaYaw(B, FVector::ZeroVector, 3000.f), 0.f);
			const bool bMade = OcGenRock(C, TEXT("SM_OceanStack_B"), FVector(0, 0, Sea), Rst, FVector(1.f, 1.f, Zs), true, true);
			if (bMade)
			{
				OcApron(C, FVector(0, 0, Sea), 540.f, 9, 371, -40.f, 30.f, 0.9f);
			}
			if (!bMade)
			{
				B.M.Lathe(FVector(0, 0, G - 100.f), FVector::UpVector, Top - G + 100.f, { FVector(0.f, 700.f, 640.f), FVector(0.6f, 520.f, 480.f), FVector(1.f, 380.f, 360.f) }, 14, OcSRGB(0xC9, 0xA4, 0x6A) * 0.5f, 0.9f, 0.f, 5.f);
				for (int32 b = 0; b < 4; ++b) B.Box(FVector(0, 0, (G + Top) * 0.5f), FVector(520.f, 260.f, (Top - G) * 0.5f), FRotator(0.f, b * 45.f, 0.f));
			}
			for (int32 k = 0; k < 9; ++k)
			{
				const float Zk = Sea + 60.f + k * (H - 100.f) / 9.f;
				const FVector Lp = FRotator(0.f, -40.f + k * 22.f, 0.f).RotateVector(FVector(bMade ? StackR(Zk - Sea) + 45.f : 620.f - k * 25.f, 0, Zk));
				B.K.Add(OcLime(0.9f), FVector(150.f, 130.f, 40.f), Lp, FRotator(0.f, -40.f + k * 22.f, 0.f));
				B.Box(Lp, FVector(75.f, 65.f, 20.f), FRotator(0.f, -40.f + k * 22.f, 0.f));
			}
			// The brazier stands on a drum of dressed stone set into the broken top.
			B.K.Add(OcLime(0.95f), FVector(560.f, 560.f, 110.f), FVector(0, 0, Top - 35.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			B.Box(FVector(0, 0, Top - 35.f), FVector(280.f, 280.f, 55.f));
			if (!bMade) for (int32 g = 0; g < 6; ++g) B.K.Add(FSurf::Stone(OcSRGB(0xF2, 0xEF, 0xE6) * 0.75f, 0.9f), FVector(26.f, 40.f, 300.f), FRotator(0.f, g * 60.f, 0.f).RotateVector(FVector(StackR(H - 300.f) + 8.f, 0, Top - 300.f)), FRotator(0.f, g * 60.f, 0.f));
			B.Loop(TEXT("ocean.gull_colony"), FVector(0, 0, Top + 200.f));
			return;
		}
		// The lighthouse's shrine: its brazier stands in the broken lamp room (the lighthouse builds the room).
	}

	// ------------------------------------------------------------------------------------------------ camps

	void Camp(FOcCtx& C)
	{
		// A newcomers' camp (world-map: everyone came the same way): a curved windbreak of driftwood posts and sailcloth on
		// the seaward side, a fire ring of beach stones, the broken skiff they came in turned over for a shelter.
		FBuild& B = C.B;
		const float G = B.G(0, 0, 0.f);
		for (int32 p = 0; p < 9; ++p)
		{
			const float A = FMath::DegreesToRadians(-60.f + p * 15.f);
			const FVector Pp(FMath::Cos(A) * 700.f, FMath::Sin(A) * 700.f, 0.f);
			B.Limb(FVector(Pp.X, Pp.Y, B.G(Pp.X, Pp.Y, G) - 30.f), FVector(Pp.X, Pp.Y, B.G(Pp.X, Pp.Y, G) + 230.f), 9.f, 6.f, OcSRGB(0xA8, 0xA3, 0x9A) * 0.5f, 6);
			if (p < 8)
			{
				const float A2 = FMath::DegreesToRadians(-60.f + (p + 0.5f) * 15.f);
				B.K.Add(OcSail(), FVector(8.f, 190.f, 170.f), FVector(FMath::Cos(A2) * 700.f, FMath::Sin(A2) * 700.f, B.G(Pp.X, Pp.Y, G) + 130.f), FRotator(0.f, FMath::RadiansToDegrees(A2), 0.f));
			}
		}
		for (int32 s = 0; s < 10; ++s) B.K.Add(OcLime(0.7f), FVector(36.f, 30.f, 24.f), FRotator(0.f, s * 36.f, 0.f).RotateVector(FVector(110.f, 0, G + 8.f)), FRotator(0.f, s * 36.f + 10.f, 0.f));
		B.K.Add(OcEmber(), FVector(120.f, 120.f, 8.f), FVector(0, 0, G + 4.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		B.Loop(TEXT("brazier.fire"), FVector(0, 0, G + 10.f));
		B.Lamp(FVector(0, 0, G + 120.f), OcSRGB(0xFF, 0xA8, 0x60), 2000.f, 1500.f);
		OcHull(B, FVector(-400.f, 500.f, B.G(-400.f, 500.f, G)), 30.f, 620.f, 175.f, 0.3f, OcTimber(0.7f));
	}

	void Runback(FOcCtx& C) {}

	void CaveMouth(FOcCtx& C)
	{
		// Siren's Hollow's shore mouth at the cliff foot: a sea-worn arch of limestone, weed to the tide's band, the drip of
		// the cave inside (the cave itself is built with the cave).
		FBuild& B = C.B;
		const float G = B.G(0, 0, 0.f);
		// (look round 2: where the Hollow is a land cave its mouth is the land's own opening at the sea, not here: only
		// the drip heard there)
		for (const FWROceanData::FCave& Cv : C.D.Caves)
		{
			if (Cv.Id != TEXT("sirens_hollow") || Cv.LandCave.IsNone()) continue;
			const FVector M = C.L(FVector(Cv.At.X + Cv.MouthOffset.X, Cv.At.Y + Cv.MouthOffset.Y, Cv.bMouthZ ? Cv.MouthZ : Cv.At.Z));
			B.Loop(TEXT("ocean.cave_drip"), M + FVector(0, 0, 300.f));
			return;
		}
		B.K.Ring(OcLime(0.85f), FVector(0, 0, G), 520.f, 180.f, 400.f, 11, 0.f, 180.f, 6.f);
		B.K.Add(OcWeed(), FVector(380.f, 1000.f, 120.f), FVector(-20.f, 0, C.SeaZ() + 20.f));
		B.Loop(TEXT("ocean.cave_drip"), FVector(-300.f, 0, G + 300.f));
	}

	// ------------------------------------------------------------------------------------------------ the caves

	void Cave(FOcCtx& C)
	{
		FBuild& B = C.B;
		const FWROceanData::FCave* Cv = C.D.Caves.IsValidIndex(C.A->Index) ? &C.D.Caves[C.A->Index] : nullptr;
		if (!Cv) return;
		// The actor stands at the cave's first point (floor level), turned as the map turned the cave (0 on the Old Island:
		// the world's axes). The data's offsets (rooms, mouth, islands) are in world axes: each is brought into the piece's
		// frame, and the builder's own straight lines (the mine's adit) turn with it.
		C.A->SetActorRotation(FRotator(0.f, Cv->Turn, 0.f));
		const FRotator Turn(0.f, Cv->Turn, 0.f);
		const auto In = [&Turn](const FVector& WorldOffset) { return Turn.UnrotateVector(FVector(WorldOffset.X, WorldOffset.Y, 0.f)); };
		const auto RoomAt = [&](int32 i) { return In(Cv->Rooms[i]); };
		const FLinearColor Rock = OcSRGB(0xC9, 0xA4, 0x6A) * 0.36f, RockWet = OcSRGB(0x5A, 0x50, 0x40) * 0.4f;
		if (!Cv->LandCave.IsNone())
		{
			// (look round 2) A land cave (WRLandCaves builds its rock, halls and tubes from the island land's "caves", the
			// old rooms at their floors): the scenery keeps only what is played or lit here. Siren's Hollow's arena (its
			// islands and ring ledge), the phosphor in the sea caves' water, Lazarus Deep's black pool and its diver's
			// crate, and the Saltkin Mine's timbered portal at the cave's own mouth.
			if (!Cv->bDry) for (int32 i = 0; i < Cv->Rooms.Num(); ++i) B.Lamp(RoomAt(i) + FVector(0, 0, Cv->Roof * 0.4f), OcSRGB(0x5A, 0xC8, 0xD0), 600.f, Cv->Rooms[i].Z * 1.5f);
			// (look round 3) The things that glow in a flooded sea cave's dark, day and night: glints of blue-green on its halls'
			// floors and low on their walls, thickest in the deep chamber, and a soft glow over each hall under the water.
			const FWRLandDef* CaveLand = nullptr;
			const FWRLandCave* LCave = Cv->bDry ? nullptr : WRLand::FindCave(Cv->LandCave, &CaveLand);
			if (LCave && CaveLand && !B.bServer && Cv->Id != TEXT("saltkin_mine"))
			{
				const float SeaM = (WRTide::MeanZ() - float(CaveLand->Origin.Z)) / 100.f;
				const bool bCold = Cv->Id == TEXT("lazarus_deep");
				const bool bShutCave = Cv->Id == TEXT("blowhole_grotto");
				int32 Gs = 0;
				for (const FWRLandCaveShape& Sh : LCave->Shapes)
				{
					if (Sh.Kind != 1 || Sh.C.Z > SeaM - 0.5f) continue;
					const FVector Mid = C.L(CaveLand->ToWorld(FVector2D(Sh.C), Sh.C.Z));
					const float Ya = FMath::DegreesToRadians(Sh.Yaw);
					const int32 Ng = Sh.Role == TEXT("deep") ? 34 : 18;
					for (int32 g = 0; g < Ng; ++g)
					{
						const float A = 2.f * PI * B.Rand(Gs * 7 + 1), D = FMath::Sqrt(B.Rand(Gs * 11 + 2)) * 0.85f;
						const FVector2D Off(FMath::Cos(A) * Sh.R.X * D, FMath::Sin(A) * Sh.R.Y * D);
						const FVector2D Wm = FVector2D(Sh.C) + FVector2D(Off.X * FMath::Cos(Ya) - Off.Y * FMath::Sin(Ya), Off.X * FMath::Sin(Ya) + Off.Y * FMath::Cos(Ya));
						const FVector Gp = C.L(CaveLand->ToWorld(Wm, Sh.C.Z)) + FVector(0, 0, 4.f + (D > 0.7f ? 60.f * B.Rand(Gs * 13 + 3) : 0.f));
						const float Sz = 5.f + 8.f * B.Rand(Gs * 17 + 4);
						const FLinearColor Gc = bCold ? OcSRGB(0x6A, 0x9A, 0xF0) : (Gs % 4 ? OcSRGB(0x5A, 0xE0, 0xC8) : OcSRGB(0x7A, 0xB8, 0xF0));
						B.K.Add(FSurf::Lit(Gc, bCold ? 1.5f : 2.5f), FVector(Sz, Sz, Sz * 0.6f), Gp, FRotator::ZeroRotator, EWRLookMesh::Sphere);
						++Gs;
					}
					for (int32 gl = bShutCave ? -1 : 0; gl <= (bShutCave ? 1 : 0); ++gl)
					{
					const FVector Along = FRotator(0.f, Sh.Yaw, 0.f).Vector() * (Sh.R.X * 100.f * 0.5f * gl);
					UPointLightComponent* Glow = NewObject<UPointLightComponent>(C.A);
					Glow->SetupAttachment(C.A->GetRootComponent());
					Glow->SetRelativeLocation(Mid + C.A->GetActorTransform().InverseTransformVectorNoScale(Along) + FVector(0, 0, 320.f));
					Glow->SetLightColor(bCold ? OcSRGB(0x50, 0x78, 0xD8) : OcSRGB(0x50, 0xC8, 0xC0));
					// (look round 4: the underwater view is volumetric fog, lit by what light reaches it: the Pearl Cave's and
					// Lazarus Deep's by the day through their wide mouths, the Blowhole Grotto's, at the end of a long tube
					// under the flats, by nothing, so it was black. The glow scatters in the water's fog; the grotto's more.)
					const bool bShut = Cv->Id == TEXT("blowhole_grotto");
					Glow->SetIntensity(bCold ? 500.f : bShut ? 7000.f : 1100.f);
					Glow->SetSourceRadius(bShut ? 300.f : 100.f);
					Glow->SetAttenuationRadius(FMath::Max(Sh.R.X, Sh.R.Y) * 100.f * 1.3f);
					Glow->SetCastShadows(false);
					Glow->SetVolumetricScatteringIntensity(bShut ? 0.6f : 1.2f);
					Glow->MaxDrawDistance = 6000.f;
					Glow->MaxDistanceFadeRange = 1500.f;
					Glow->RegisterComponent();
					}
				}
			}
			if (Cv->Id == TEXT("sirens_hollow") && Cv->Rooms.Num() > 0)
			{
				for (const FVector& I : Cv->Islands)
				{
					const FVector P = In(I);
					// (look round 2: dark turned drums; now rocks of the stack's bedded limestone, wet, out of the water 3.5 m,
					// their feet on the hall's floor; the arena's boxes as before)
					// (look round 3: cream crumpled paper in the kit's rock; now the wet dark isle rock (SM_OceanIsle_A, its weed
					// band at the sea), 3.5 m out of the water, and a broader one under it down to the floor)
					const float Ox = I.Z / 520.f;
					const FRotator Ri(0.f, 360.f * B.Rand(int32(I.X + I.Y)), 0.f);
					OcGenRock(C, TEXT("SM_OceanIsle_A"), FVector(P.X, P.Y, C.SeaZ() - 900.f), Ri + FRotator(0.f, 70.f, 0.f), FVector(Ox * 1.2f, Ox * 1.2f, 0.6f), false, false);
					if (!OcGenRock(C, TEXT("SM_OceanIsle_A"), FVector(P.X, P.Y, C.SeaZ()), Ri, FVector(Ox, Ox, 0.25f), false, true))
						B.M.Lathe(P - FVector(0, 0, 200.f), FVector::UpVector, C.SeaZ() + 350.f + 200.f, { FVector(0.f, I.Z * 1.2f, I.Z * 1.1f), FVector(0.85f, I.Z * 1.f, I.Z * 0.9f), FVector(1.f, I.Z * 0.6f, I.Z * 0.55f) }, 12, OcSRGB(0x5A, 0x50, 0x40) * 0.45f, 0.5f);
					B.Box(P + FVector(0, 0, (C.SeaZ() + 150.f) * 0.5f), FVector(I.Z * 0.8f, I.Z * 0.8f, (C.SeaZ() + 150.f) * 0.5f));
				}
				// (the ring ledge at +4 m is the land cave's own bench now, in its rock)
				const float LedgeZ = C.SeaZ() + 400.f;
				B.Lamp(FVector(0, 0, C.SeaZ() + 100.f), OcSRGB(0x5A, 0xE0, 0xC8), 2400.f, 4000.f);
				B.Loop(TEXT("ocean.cave_drip"), FVector(0, 0, LedgeZ + 600.f), FRotator::ZeroRotator, 2.f);
				OcSirensHeadland(C, Cv);
			}
			if (Cv->Id == TEXT("lazarus_deep") && Cv->Rooms.Num() > 0)
			{
				const FVector Back = RoomAt(Cv->Rooms.Num() - 1);
				B.K.Add(FSurf::Glaze(OcSRGB(0x06, 0x0A, 0x10), 0.02f), FVector(700.f, 700.f, 10.f), Back + FVector(0, 0, 10.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
				const FVector Side(Cv->Side.X, C.D.bMapFile && C.D.bMirrored ? -Cv->Side.Y : Cv->Side.Y, Cv->Side.Z - Cv->At.Z);
				B.K.Add(OcRust(), FVector(60.f, 50.f, 70.f), Side + FVector(0, 0, 35.f));
			}
			if (Cv->Id == TEXT("saltkin_mine"))
			{
				const FVector Mouth = In(Cv->MouthOffset) + FVector(0, 0, Cv->bMouthZ ? Cv->MouthZ - float(Cv->At.Z) : 0.f);
				OcMinePortal(C, Mouth, -FRotator(0.f, Cv->MouthYaw - Cv->Turn, 0.f).Vector());   // (mouth.yaw faces out of the cave)
			}
			return;
		}
		const bool bMound = Cv->Id == TEXT("pearl_cave") || Cv->Id == TEXT("sirens_hollow");
		const bool bAdit = Cv->Id == TEXT("saltkin_mine");
		const int32 NR = Cv->Rooms.Num();
		if (NR == 0) return;
		// The ways through (cook 2.5: you walk or swim from the mouth through every room): each room's wall is open where
		// the passage to the room before and after meets it, and the first room's toward the way in.
		const float Hp = FMath::Min(480.f, Cv->Roof * 0.8f), Wp = 260.f, Flare = 120.f;
		const FVector Mouth = In(Cv->MouthOffset);
		const FVector R0 = RoomAt(0);
		const float Rad0 = Cv->Rooms[0].Z;
		const FVector ToMouth = (Mouth - R0).GetSafeNormal2D();
		const float MouthDist = float(FVector::Dist2D(Mouth, R0));
		const float Wm = bAdit ? 290.f : FMath::Clamp(Cv->MouthW * 0.5f, 200.f, Rad0 * 0.6f);
		const float Hm = bAdit ? 430.f : FMath::Clamp(Cv->MouthH, 250.f, Cv->Roof * 0.75f);
		const bool bWayIn = MouthDist > Rad0 * 0.6f;     // (a mouth inside the first room needs no way through its wall)
		TArray<TArray<FOcOpening>> Open;
		Open.SetNum(NR);
		// (rooms that overlap, as the Blowhole Grotto's do, open into each other across the whole arc where they meet:
		// no passage between them)
		const auto Overlap = [&](int32 i) { return float(FVector::Dist2D(RoomAt(i), RoomAt(i + 1))) < Cv->Rooms[i].Z + Cv->Rooms[i + 1].Z - 50.f; };
		const auto MeetHalfW = [&](int32 i)
		{
			const float Dd = float(FVector::Dist2D(RoomAt(i), RoomAt(i + 1))), Ra = Cv->Rooms[i].Z, Rb = Cv->Rooms[i + 1].Z;
			const float X = (Dd * Dd + Ra * Ra - Rb * Rb) / (2.f * FMath::Max(1.f, Dd));
			return FMath::Max(Wp, FMath::Sqrt(FMath::Max(0.f, Ra * Ra - X * X)) + 60.f);
		};
		for (int32 i = 0; i + 1 < NR; ++i)
		{
			const FVector D = (RoomAt(i + 1) - RoomAt(i)).GetSafeNormal2D();
			const float W = Overlap(i) ? MeetHalfW(i) : Wp;
			Open[i].Add({ D, W, Hp });
			Open[i + 1].Add({ -D, W, Hp });
		}
		if (bWayIn) Open[0].Add({ ToMouth, Wm, Hm });
		for (int32 i = 0; i < NR; ++i)
		{
			const FVector R = Cv->Rooms[i];
			const FVector Centre = RoomAt(i);
			const float Rad = R.Z, H = Cv->Roof;
			OcRoomShell(B, Centre, Rad, H, (Cv->bDry ? Rock : RockWet), FMath::Min(0.16f, 200.f / Rad), Open[i]);
			OcRoomCollision(B, Centre, Rad, H, Open[i], !bMound);
			// The floor: a rough disc of sand and broken limestone.
			B.M.Lathe(Centre - FVector(0, 0, 40.f), FVector::UpVector, 40.f, { FVector(0.f, Rad * 1.02f, Rad * 1.02f), FVector(1.f, Rad, Rad) }, 22, Cv->bDry ? Rock * 1.1f : OcSRGB(0xD8, 0xCD, 0xB0) * 0.4f, 0.95f);
			OcRoomFloor(B, Centre, Rad, Open[i]);
			// Stalactites over the room (dripping), fallen blocks on its floor (off the ways across it).
			for (int32 s = 0; s < int32(Rad / 150.f); ++s)
			{
				const float A = B.Rand(i * 50 + s) * 2.f * PI, D = Rad * 0.8f * FMath::Sqrt(B.Rand(i * 50 + s + 7));
				const float Wall = FMath::Min(H, Open[i].Num() ? FMath::Max(H * 0.45f, Hp) : H * 0.45f);
				const float Roof = D < Rad * 0.98f ? Wall + (H - Wall) * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square(D / Rad))) : Wall;
				B.K.Spike(FSurf::Stone(Rock * 1.2f, 0.4f), Centre + FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, Roof - 20.f), FVector(0, 0, -1), 40.f + 30.f * B.Rand(s), 120.f + 200.f * B.Rand(s + 3));
			}
			for (int32 f = 0; f < 4; ++f)
			{
				const FVector At = Centre + FVector((B.Rand(f * 3 + i) - 0.5f) * Rad, (B.Rand(f * 5 + i) - 0.5f) * Rad, 0.f);
				bool bInWay = false;
				for (const FOcOpening& O : Open[i]) bInWay |= FMath::Abs(float(FVector::CrossProduct(O.Dir, At - Centre).Z)) < O.HalfW + 160.f;
				if (!bInWay) OcRockInst(C, f, FVector(160.f, 140.f, 100.f) * (0.6f + B.Rand(f + i * 9)), At, FRotator(0.f, f * 70.f, 0.f), OcLimeRock() * 0.7f, true);
			}
			// Light: phosphor in the water (sea caves) or nothing at all (the mine: bring a lamp).
			if (!Cv->bDry) B.Lamp(Centre + FVector(0, 0, H * 0.4f), OcSRGB(0x5A, 0xC8, 0xD0), 600.f, Rad * 1.5f);
			// The passage to the next room: a rock tube from inside this room's wall to inside the next's.
			if (i + 1 < NR)
			{
				const FVector N = RoomAt(i + 1);
				const FVector D = (N - Centre).GetSafeNormal2D();
				if (Overlap(i)) OcNoteWay(B, Centre + FVector(0, 0, 112.f), N + FVector(0, 0, 112.f));
				else OcPassage(B, Centre + D * (Rad * 0.85f), N - D * (Cv->Rooms[i + 1].Z * 0.85f), Wp, Hp, Hp, Cv->bDry ? Rock : RockWet, 0.16f, Flare, Flare);
			}
		}
		// The way in.
		if (bAdit)
		{
			// An adit into the Spine's face: timber sets (posts and caps) every 2 m down the drift to the first room, cart
			// rails on sleepers, a tide-tablet on the wall at the first room (story: the Saltkin mined here). It runs from the
			// mouth to just inside the first room's wall (the room's wall is open there).
			const FVector Dir = -ToMouth, Side(-Dir.Y, Dir.X, 0.f);
			const FRotator Rd = Dir.Rotation();
			const float Len = FMath::Max(400.f, MouthDist - Rad0 * 0.85f);
			const FVector End = Mouth + Dir * Len;
			// (the first 6.5 m is the open cut, under the sky: the sets, walls and roof start at the portal)
			const float Cut = FMath::Min(OcAditCut, Len - 400.f), Under = Len - Cut;
			for (int32 s = 0; Cut + s * 200.f < Len - 50.f; ++s)
			{
				const FVector P = Mouth + Dir * (Cut + s * 200.f);
				for (int32 sd = -1; sd <= 1; sd += 2) B.K.Add(OcTimber(0.7f), FVector(24.f, 24.f, 300.f), P + Side * (sd * 230.f) + FVector(0, 0, 150.f), Rd);
				B.K.Add(OcTimber(0.65f), FVector(30.f, 500.f, 30.f), P + FVector(0, 0, 310.f), Rd);
				B.K.Add(OcTimber(0.6f), FVector(30.f, 160.f, 12.f), P + FVector(0, 0, 6.f), Rd);
			}
			for (int32 sd = -1; sd <= 1; sd += 2)
			{
				B.K.Rod(OcRust(), Mouth + Side * (sd * 50.f) + FVector(0, 0, 14.f) - Dir * 300.f, End + Side * (sd * 50.f) + FVector(0, 0, 14.f), 5.f, true);
				B.SegBox(Mouth - Dir * 100.f + Side * (sd * 300.f) + FVector(0, 0, 160.f), End + Side * (sd * 300.f) + FVector(0, 0, 160.f), 60.f, 220.f);
				// The drift's walls, and the jambs where it opens into the room (they cover the cut in the room's wall).
				B.K.Add(FSurf::Stone(Rock, 0.9f), FVector(Under, 60.f, 420.f), Mouth + Dir * (Cut + Under * 0.5f) + Side * (sd * 280.f) + FVector(0, 0, 190.f), Rd);
				B.K.Add(FSurf::Stone(Rock * 0.92f, 0.9f), FVector(300.f, 180.f, 440.f), End - Dir * 150.f + Side * (sd * 360.f) + FVector(0, 0, 200.f), Rd);
			}
			B.SegBox(Mouth + Dir * Cut + FVector(0, 0, 380.f), End + FVector(0, 0, 380.f), 360.f, 50.f);
			B.SegBox(Mouth - Dir * 300.f + FVector(0, 0, -30.f), End + FVector(0, 0, -30.f), 300.f, 30.f);
			B.K.Add(FSurf::Stone(Rock * 0.9f, 0.9f), FVector(Under, 640.f, 60.f), Mouth + Dir * (Cut + Under * 0.5f) + FVector(0, 0, 400.f), Rd);
			B.K.Add(OcClay(), FVector(10.f, 80.f, 110.f), End - Dir * 200.f - Side * 268.f + FVector(0, 0, 180.f), Rd);   // the tide-tablet
			OcNoteWay(B, Mouth - Dir * 200.f + FVector(0, 0, 110.f), R0 + FVector(0, 0, 110.f));
			// The portal where the drift leaves the Spine's face.
			OcAditPortal(C, Mouth, Dir);
			return;
		}
		// The way in from the mouth to the first room's wall: a sea-worn tube as wide as the mouth.
		if (bWayIn) OcPassage(B, Mouth, R0 + ToMouth * (Rad0 * 0.85f), Wm, Hm, Hm, RockWet, 0.2f, 0.f, Flare);
		if (bMound)
		{
			// The rock outcrop round the rooms (the Pearl Cave's reef mound, Siren's Hollow's headland), its mouth an arch.
			// (made: Siren's Hollow's headland is SM_OceanHeadland_A at its real size, its long side toward the mouth, bedded,
			// notched at the sea; the Pearl Cave's rooms each under a coral reef mound, SM_OceanReefMound_A fitted to them)
			const bool bHeadland = Cv->Id == TEXT("sirens_hollow");
			bool bMade = false;
			if (bHeadland) bMade = OcGen(C, TEXT("SM_OceanHeadland_A"), R0, FRotator(0.f, ToMouth.Rotation().Yaw, 0.f), FVector(1.f), OcLimeRock(), true);
			else
			{
				// (no collision of their own: each mound's shell crossed the passage to the next room; the rooms and passages
				// inside have theirs)
				bMade = OcGen(C, TEXT("SM_OceanReefMound_A"), R0 - FVector(0, 0, 300.f), FRotator(0.f, 33.f, 0.f), FVector((Rad0 + 600.f) / 1000.f, (Rad0 + 600.f) / 1000.f, (Cv->Roof + 900.f) / 1000.f), OcReefRock(), false);
				for (int32 k = 1; bMade && k < NR; ++k) OcGen(C, TEXT("SM_OceanReefMound_A"), RoomAt(k) - FVector(0, 0, 300.f), FRotator(0.f, 70.f * k, 0.f), FVector((Cv->Rooms[k].Z + 500.f) / 1000.f, (Cv->Rooms[k].Z + 500.f) / 1000.f, (Cv->Roof + 600.f) / 1000.f), OcReefRock(), false);
			}
			if (!bMade && !B.bServer)
			{
				OcMoundOutward(B, R0 - FVector(0, 0, 300.f), Cv->Rooms[0].Z + 600.f, Cv->Roof + 900.f, OcSRGB(0xC9, 0xA4, 0x6A) * 0.45f, C.A->Index * 17);
				for (int32 k = 1; k < Cv->Rooms.Num(); ++k) OcMoundOutward(B, RoomAt(k) - FVector(0, 0, 300.f), Cv->Rooms[k].Z + 500.f, Cv->Roof + 600.f, OcSRGB(0xC9, 0xA4, 0x6A) * 0.45f, C.A->Index * 17 + k);
			}
			B.K.Ring(OcLime(0.8f), Mouth + FVector(0, 0, 0), Cv->MouthW * 0.5f, 160.f, 300.f, 9, 0.f, 180.f, 6.f);
			// Coral and weed on the reef mound's flanks (it's in the sea).
			for (int32 k = 0; !bHeadland && k < 18; ++k)
			{
				const float A = B.Rand(k * 3 + 1) * 2.f * PI;
				OcCoralHead(B, R0 + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * (Cv->Rooms[0].Z + 650.f) + FVector(0, 0, 100.f + 600.f * B.Rand(k)), 0.6f + B.Rand(k + 2), k % 6, k + C.A->Index);
			}
			if (Cv->Id == TEXT("sirens_hollow"))
			{
				// The arena: five rock islands in the lake, a ring ledge round its edge 4 m up, the stalactites she brings
				// down (the boss's), phosphor in the water.
				// (The islands are parsed in cm, (dx, dy, radius): each a rock 1.2 x its radius at its foot, from 2 m under the
				// lake's floor to 3.5 m over the sea; SeaZ is already in the piece's frame.)
				for (const FVector& I : Cv->Islands)
				{
					const FVector P = In(I);
					B.M.Lathe(P - FVector(0, 0, 200.f), FVector::UpVector, C.SeaZ() + 350.f + 200.f, { FVector(0.f, I.Z * 1.2f, I.Z * 1.1f), FVector(0.85f, I.Z * 1.f, I.Z * 0.9f), FVector(1.f, I.Z * 0.6f, I.Z * 0.55f) }, 12, OcSRGB(0x5A, 0x50, 0x40) * 0.45f, 0.5f);
					B.Box(P + FVector(0, 0, (C.SeaZ() + 150.f) * 0.5f), FVector(I.Z * 0.8f, I.Z * 0.8f, (C.SeaZ() + 150.f) * 0.5f));
				}
				const float LedgeZ = C.SeaZ() + 400.f;
				for (int32 s = 0; s < 40; ++s)
				{
					const FRotator R(0.f, s * 9.f, 0.f);
					B.K.Add(OcLime(0.7f), FVector(300.f, 480.f, 60.f), R.RotateVector(FVector(Cv->Rooms[0].Z - 260.f, 0, LedgeZ)), R);
					B.Box(R.RotateVector(FVector(Cv->Rooms[0].Z - 260.f, 0, LedgeZ)), FVector(150.f, 240.f, 30.f), R);
				}
				B.Lamp(FVector(0, 0, C.SeaZ() + 100.f), OcSRGB(0x5A, 0xE0, 0xC8), 2400.f, 4000.f);
				B.Loop(TEXT("ocean.cave_drip"), FVector(0, 0, LedgeZ + 600.f), FRotator::ZeroRotator, 2.f);
			}
			return;
		}
		// The grotto's sea mouth (an arch in the shelf edge under the water's reach) and Lazarus Deep's in the Blue Wall.
		B.K.Ring(OcLime(0.7f), Mouth, Cv->MouthW * 0.5f, 140.f, 260.f, 9, 0.f, 180.f, 6.f);
		if (Cv->Id == TEXT("lazarus_deep"))
		{
			// The black pool at the back (the Lazarus Fish), and the side pocket at 40 m a Pearldiver finds (O-S5).
			const FVector Back = RoomAt(Cv->Rooms.Num() - 1);
			B.K.Add(FSurf::Glaze(OcSRGB(0x06, 0x0A, 0x10), 0.02f), FVector(700.f, 700.f, 10.f), Back + FVector(0, 0, 10.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
			// (Its offset is the old land's, in its world axes: a map file doesn't turn it, so it mirrors with the map here;
			// the piece's frame turns it.)
			const FVector Side(Cv->Side.X, C.D.bMapFile && C.D.bMirrored ? -Cv->Side.Y : Cv->Side.Y, Cv->Side.Z - Cv->At.Z);
			OcRoomShell(B, Side, 300.f, 260.f, RockWet, 0.2f, {});
			B.K.Add(OcRust(), FVector(60.f, 50.f, 70.f), Side + FVector(0, 0, 35.f));     // the diver's last cache's crate
		}
	}

	// ------------------------------------------------------------------------------------------------ the Drowned Hall

	/** (look round 2) A Drowned Hall room's walls in dressed stone (to the catacombs' standard: the round shell was bare
	 *  rock): 60 cm courses of 80-140 cm blocks round its wall from the floor to the vault's spring (WallH), breaking joint,
	 *  a plinth course, pilasters every 5 m or so, a cornice where the vault springs; niches between the pilasters in the
	 *  dry rooms. Left open where its passages meet it. Flooded (under the water from Wet up): the stone darker and greener
	 *  under it, and the drowned dressing: weed at the wall's foot, barnacle crusts, silt drifted against the wall, a fallen
	 *  column and rubble, the glints of things that glow in the dark. */
	void OcHallMasonry(FBuild& B, const FVector& P, float R, float WallH, float VaultH, const TArray<FOcOpening>& Open, int32 Salt, float Wet, bool bNiches, bool bDeep)
	{
		const float Rf = R - 20.f, Depth = 32.f;
		const auto Opened = [&](float Deg, float Slack) { return OcInOpening(Open, FRotator(0.f, Deg, 0.f).Vector(), Rf, Slack); };
		const int32 Courses = FMath::Max(2, FMath::RoundToInt(WallH / 60.f));
		const float Ch = WallH / Courses;
		for (int32 c = 0; c < Courses; ++c)
		{
			const float Zc = Ch * (c + 0.5f);
			const bool bPlinth = c == 0;
			float U = 360.f * B.Rand(Salt + c * 7);
			const float Uend = U + 360.f;
			for (int32 n = 0; U < Uend - 0.01f; ++n)
			{
				float Da = (80.f + 60.f * B.Rand(Salt + c * 977 + n * 13)) / (2.f * PI * Rf) * 360.f;
				if (Uend - (U + Da) < 0.5f) Da = Uend - U;
				const float Am = U + Da * 0.5f;
				U += Da;
				if (Opened(Am, 30.f)) continue;
				const float Rb = bPlinth ? Rf - 8.f : Rf;
				const float Chord = 2.f * Rb * FMath::Sin(FMath::DegreesToRadians(Da * 0.5f));
				const FRotator Ra(0.f, Am + 180.f, 0.f);    // (its X toward the middle)
				const float Tone = (bPlinth ? 0.78f : 0.82f + 0.18f * B.Rand(Salt + c * 131 + n * 7));
				FSurf S = OcLime(Tone);
				const float Under = Wet > 0.f ? FMath::Clamp((Wet - Zc) / 120.f + 0.5f, 0.f, 1.f) : 0.f;
				if (Under > 0.f) { S.Color = FMath::Lerp(S.Color, OcSRGB(0x6E, 0x78, 0x62) * 0.42f * Tone, Under); S.Rough = FMath::Lerp(S.Rough, 0.5f, Under); }
				B.K.Add(S, FVector(Depth, Chord - 2.5f, Ch - 2.5f), P + FRotator(0.f, Am, 0.f).Vector() * (Rb + Depth * 0.5f) + FVector(0, 0, Zc), Ra);
			}
		}
		// The core behind (a joint is a groove, not a slot onto the rock behind): the shell stands at R.
		// Cornice and pilasters.
		const int32 NPil = FMath::Max(6, FMath::RoundToInt(2.f * PI * Rf / 500.f));
		for (int32 k = 0; k < NPil; ++k)
		{
			const float A0 = 360.f * k / NPil, A1 = 360.f * (k + 1) / NPil;
			const float Am = (A0 + A1) * 0.5f;
			const FVector Dir = FRotator(0.f, Am, 0.f).Vector();
			const FRotator Ra(0.f, Am + 180.f, 0.f);
			const float Chord = 2.f * (Rf - 14.f) * FMath::Sin(FMath::DegreesToRadians((A1 - A0) * 0.5f));
			if (!Opened(Am, 60.f)) B.K.Add(OcLime(1.0f), FVector(30.f, Chord + 4.f, 26.f), P + Dir * (Rf - 14.f) + FVector(0, 0, WallH + 2.f), Ra);
			const FVector Pd = FRotator(0.f, A0, 0.f).Vector();
			if (Opened(A0, 90.f)) continue;
			B.K.Add(OcLime(0.95f), FVector(22.f, 56.f, WallH - 64.f), P + Pd * (Rf - 10.f) + FVector(0, 0, 60.f + (WallH - 64.f) * 0.5f), FRotator(0.f, A0 + 180.f, 0.f));
			B.K.Add(OcLime(1.02f), FVector(34.f, 70.f, 20.f), P + Pd * (Rf - 15.f) + FVector(0, 0, WallH - 14.f), FRotator(0.f, A0 + 180.f, 0.f));
			if (bNiches && !Opened(Am, 80.f))
			{
				// A niche between two pilasters: its dark recess, a sill and a lintel; a tablet or a shell in some.
				const FVector Np = P + Dir * (Rf - 1.f) + FVector(0, 0, 150.f);
				B.K.Add(FSurf::Stone(OcSRGB(0x24, 0x22, 0x1E) * 0.5f, 0.9f), FVector(4.f, 70.f, 90.f), Np, Ra);
				B.K.Add(OcLime(1.0f), FVector(22.f, 92.f, 10.f), Np - FVector(0, 0, 50.f) - Dir * 9.f, Ra);
				B.K.Add(OcLime(1.05f), FVector(20.f, 100.f, 16.f), Np + FVector(0, 0, 53.f) - Dir * 8.f, Ra);
				if (B.Rand(Salt + k * 3) < 0.5f) B.K.Add(k % 2 ? OcClay() : OcShell(), FVector(12.f, 26.f, 30.f), Np - FVector(0, 0, 28.f) - Dir * 8.f, Ra);
			}
		}
		// The vault's ribs, springing from the pilasters to the crown (the shell's own profile: OcRoomShell's rings, a
		// little inside it).
		if (VaultH > WallH + 40.f)
		{
			for (int32 k = 0; k < NPil; ++k)
			{
				const float A0 = 360.f * k / NPil;
				if (Opened(A0, 90.f)) continue;
				const FVector Dir = FRotator(0.f, A0, 0.f).Vector();
				FVector Prev = P + Dir * (Rf - 16.f) + FVector(0, 0, WallH + 14.f);
				for (int32 s = 1; s <= 5; ++s)
				{
					// (on the shell's own rings, a hand inside them: following the true curve they ran behind its flat facets)
					const float Ang = float(s) / 5.f * 0.5f * PI;
					const float Rr = s < 5 ? R * FMath::Cos(Ang) - 24.f : 0.f, Zr = s < 5 ? WallH + (VaultH - WallH) * FMath::Sin(Ang) - 24.f : VaultH - 24.f;
					const FVector Pt = P + Dir * Rr + FVector(0, 0, Zr);
					const FVector D = Pt - Prev;
					B.K.Add(OcLime(0.98f), FVector(float(D.Size()) + 10.f, 34.f, 26.f), (Prev + Pt) * 0.5f, FRotationMatrix::MakeFromXZ(D.GetSafeNormal(), -Dir).Rotator());
					Prev = Pt;
				}
			}
		}
		if (Wet <= 0.f) return;
		// The drowned dressing.
		const float WetTop = FMath::Min(Wet, WallH);
		for (int32 k = 0; k < 26; ++k)
		{
			const float Am = 360.f * B.Rand(Salt + k * 17);
			if (Opened(Am, 60.f)) continue;
			const FVector Dir = FRotator(0.f, Am, 0.f).Vector();
			const FVector Foot = P + Dir * (Rf - 30.f - 60.f * B.Rand(Salt + k * 5));
			const float Ht = 60.f + 120.f * B.Rand(Salt + k * 9);
			// weed in clumps at the wall's foot
			for (int32 w = 0; w < 3; ++w) B.K.Spike(OcWeed(), Foot + FVector(30.f * (B.Rand(k * 3 + w) - 0.5f), 30.f * (B.Rand(k * 7 + w) - 0.5f), 0.f), FVector(0.15f * (B.Rand(k + w * 5) - 0.5f), 0.15f * (B.Rand(k * 2 + w) - 0.5f), 1.f), 14.f + 10.f * B.Rand(k + w), FMath::Min(Ht * (0.6f + 0.5f * B.Rand(w + k * 11)), WetTop));
			// a barnacle crust on the wall: a cluster of small cones and lumps (one big flat one read as a cushion)
			const float Zb = 30.f + FMath::Max(10.f, WetTop - 70.f) * B.Rand(Salt + k * 23);
			const FSurf Crust = FSurf::Stone(OcSRGB(0xA8, 0xA2, 0x8E) * (0.42f + 0.12f * B.Rand(k * 37)), 0.95f);
			const FVector Side(-Dir.Y, Dir.X, 0.f);
			for (int32 b = 0; b < 9; ++b)
			{
				const FVector Bp = P + Dir * (Rf - 3.f) + Side * (70.f * (B.Rand(k * 41 + b) - 0.5f)) + FVector(0, 0, Zb + 50.f * (B.Rand(k * 43 + b) - 0.5f));
				const float Bs = 7.f + 9.f * B.Rand(k * 47 + b);
				B.K.Add(Crust, FVector(Bs, Bs, Bs * 0.9f), Bp, FRotator(-90.f, Am, 0.f), b % 3 ? EWRLookMesh::Cone : EWRLookMesh::Sphere);
			}
		}
		// silt drifted against the wall, a fallen column, rubble
		for (int32 k = 0; k < 7; ++k)
		{
			const float Am = 360.f * B.Rand(Salt + k * 41 + 3);
			if (Opened(Am, 80.f)) continue;
			const FVector Dir = FRotator(0.f, Am, 0.f).Vector();
			B.K.Add(FSurf::Cloth(OcSRGB(0xA8, 0xA0, 0x84) * 0.45f), FVector(160.f + 140.f * B.Rand(k), 300.f + 300.f * B.Rand(k * 3), 30.f + 24.f * B.Rand(k * 5)), P + Dir * (Rf - 70.f) - FVector(0, 0, 6.f), FRotator(0.f, Am, 0.f), EWRLookMesh::Sphere);
		}
		{
			const float Am = 360.f * B.Rand(Salt + 91);
			const FVector Dir = FRotator(0.f, Am, 0.f).Vector(), Side(-Dir.Y, Dir.X, 0.f);
			const FVector Cp = P + Dir * (R * 0.45f);
			const float L = FMath::Min(R * 0.7f, 520.f);
			B.K.Add(OcLime(0.85f), FVector(64.f, 64.f, L), Cp + FVector(0, 0, 30.f), FRotator(90.f, Am + 90.f + 30.f * B.Rand(Salt + 92), 0.f), EWRLookMesh::Cylinder);
			B.K.Add(OcLime(0.9f), FVector(64.f, 64.f, 120.f), Cp + Side * (L * 0.5f + 90.f) + FVector(0, 0, 30.f), FRotator(80.f, Am + 20.f, 0.f), EWRLookMesh::Cylinder);
			B.K.Add(OcLime(0.95f), FVector(90.f, 90.f, 34.f), Cp - Side * (L * 0.5f + 40.f) + FVector(0, 0, 20.f), FRotator(20.f, Am, 10.f));
			for (int32 r = 0; r < 7; ++r) B.K.Add(OcLime(0.75f + 0.2f * B.Rand(r + Salt)), FVector(40.f + 50.f * B.Rand(r * 3), 30.f + 40.f * B.Rand(r * 5), 24.f + 20.f * B.Rand(r * 7)), Cp + FVector(260.f * (B.Rand(r * 11 + Salt) - 0.5f), 260.f * (B.Rand(r * 13 + Salt) - 0.5f), 14.f), FRotator(20.f * (B.Rand(r) - 0.5f), 360.f * B.Rand(r * 17), 20.f * (B.Rand(r + 4) - 0.5f)));
		}
		if (!bDeep) return;
		// The glints (a deep room's only light: things on the walls and the floor that glow blue-green).
		for (int32 g = 0; g < 28; ++g)
		{
			const float Am = 360.f * B.Rand(Salt + g * 61);
			const FVector Dir = FRotator(0.f, Am, 0.f).Vector();
			const bool bWall = g % 3 != 0;
			const FVector Gp = bWall ? P + Dir * (Rf - 4.f) + FVector(0, 0, 30.f + (WetTop - 60.f) * B.Rand(g * 7 + Salt)) : P + Dir * (R * 0.85f * B.Rand(g * 5 + Salt)) + FVector(0, 0, 4.f);
			const float Sz = 5.f + 7.f * B.Rand(g * 3);
			B.K.Add(FSurf::Lit(g % 4 ? OcSRGB(0x5A, 0xE0, 0xC8) : OcSRGB(0x7A, 0xB8, 0xF0), 2.5f), FVector(Sz, Sz, Sz * 0.7f), Gp, FRotator::ZeroRotator, EWRLookMesh::Sphere);
		}
		B.Lamp(P + FVector(0, 0, WallH * 0.5f), OcSRGB(0x4A, 0xC8, 0xC0), 500.f, R * 1.6f);
	}

	/** (look round 4) A Drowned Hall passage as the Saltkin laid it (the rock tube's pale facets read as placeholder rock
	 *  at the Air Dome's walls): the tube laid true (straight walls, a round vault) and dark behind the stones as a joint
	 *  is; over it coursed blocks up both walls, the vault's voussoir courses, flags on the floor, all in the hall
	 *  masonry's stone and wet and greener below the water (WetZ, local); where it leaves a room's wall (RoomA / RoomB:
	 *  centre at its floor, radius in W; W 0 for none) a round arch of voussoirs on two jambs frames it. */
	void OcHallPassage(FBuild& B, const FVector& A, const FVector& Bp, float HalfW, float H, float FlareA, float FlareB, float WetZ, const FVector4& RoomA, const FVector4& RoomB, int32 Salt)
	{
		OcPassage(B, A, Bp, HalfW, H, H, OcSRGB(0x5E, 0x5A, 0x50) * 0.3f, 0.f, FlareA, FlareB);
		if (B.bServer) return;
		const FVector D = Bp - A;
		const float L = float(D.Size2D());
		if (L < 50.f) return;
		const FVector Fl = FVector(D.X, D.Y, 0.f) / L, Side(-Fl.Y, Fl.X, 0.f), Along = D.GetSafeNormal();
		const float W = HalfW, Hs = FMath::Max(60.f, H - W);
		const auto PStone = [&](float Zc, int32 Seed)
		{
			const float Tone = 0.8f + 0.2f * B.Rand(Salt + Seed);
			FSurf S = OcLime(Tone);
			const float Under = FMath::Clamp((WetZ - Zc) / 120.f + 0.5f, 0.f, 1.f);
			if (Under > 0.f) { S.Color = FMath::Lerp(S.Color, OcSRGB(0x6E, 0x78, 0x62) * 0.42f * Tone, Under); S.Rough = FMath::Lerp(S.Rough, 0.5f, Under); }
			return S;
		};
		// The courses: a section point at angle Th round the vault (0 the right springing, PI the left) or on a wall.
		const int32 NV = 7;
		const float Arc = PI * W / NV;
		int32 n = 0;
		const auto PLay = [&](float S0, float S1, const FVector& Off, const FVector& Out, const FVector& Tan, float Chord, int32 Seed)
		{
			// one block from S0 to S1 along the passage (from A), its face 2 cm inside the tube at Off (across and up)
			const float Sm = (S0 + S1) * 0.5f;
			const FVector Ctr = FVector(A.X + Fl.X * Sm, A.Y + Fl.Y * Sm, FMath::Lerp(float(A.Z), float(Bp.Z), Sm / L)) + Off + Out * 10.f;
			B.K.Add(PStone(float(Ctr.Z), Seed), FVector(S1 - S0 - 3.f, Chord - 3.f, 24.f), Ctr, FRotationMatrix::MakeFromXY(Along, Tan).Rotator());
			++n;
		};
		const float S0e = FMath::Min(L * 0.5f, 60.f), S1e = L - FMath::Min(L * 0.5f, 60.f);   // (the ends inside the rooms' arches)
		// the walls: 55 cm courses breaking joint
		const int32 Courses = FMath::Max(1, FMath::RoundToInt(Hs / 55.f));
		const float Ch = Hs / Courses;
		for (int32 sd = -1; sd <= 1; sd += 2)
		{
			for (int32 c = 0; c < Courses; ++c)
			{
				float S = S0e - (c % 2) * 50.f;
				for (int32 k = 0; S < S1e - 5.f; ++k)
				{
					const float Ln = FMath::Min(S1e - FMath::Max(S, S0e), 80.f + 60.f * B.Rand(Salt + c * 131 + k * 7 + sd));
					const float Sa = FMath::Max(S, S0e);
					if (Ln > 20.f) PLay(Sa, Sa + Ln, Side * (sd * W) + FVector(0, 0, Ch * (c + 0.5f)), Side * float(sd), FVector::UpVector, Ch, c * 97 + k + sd * 13);
					S = Sa + Ln;
				}
			}
		}
		// the vault: NV courses round it, their joints broken
		for (int32 v = 0; v < NV; ++v)
		{
			const float Th = PI * (v + 0.5f) / NV;
			const FVector Out = Side * FMath::Cos(Th) + FVector(0, 0, FMath::Sin(Th));
			const FVector Tan = Side * (-FMath::Sin(Th)) + FVector(0, 0, FMath::Cos(Th));
			const FVector Off = Side * (FMath::Cos(Th) * W) + FVector(0, 0, Hs + FMath::Sin(Th) * W);
			float S = S0e - (v % 2) * 45.f;
			for (int32 k = 0; S < S1e - 5.f; ++k)
			{
				const float Sa = FMath::Max(S, S0e);
				const float Ln = FMath::Min(S1e - Sa, 90.f + 50.f * B.Rand(Salt + v * 71 + k * 13));
				if (Ln > 20.f) PLay(Sa, Sa + Ln, Off, Out, Tan, Arc, 500 + v * 31 + k);
				S = Sa + Ln;
			}
		}
		// the floor's flags, two across
		for (float S = S0e; S < S1e - 20.f; S += 110.f)
		{
			const float Ln = FMath::Min(110.f, S1e - S);
			for (int32 sd = -1; sd <= 1; sd += 2)
			{
				const float Sm = S + Ln * 0.5f;
				const FVector Ctr(A.X + Fl.X * Sm + Side.X * sd * W * 0.5f, A.Y + Fl.Y * Sm + Side.Y * sd * W * 0.5f, FMath::Lerp(float(A.Z), float(Bp.Z), Sm / L) + 3.f);
				B.K.Add(PStone(float(Ctr.Z), 900 + int32(S) + sd), FVector(Ln - 4.f, W - 6.f, 8.f), Ctr, FRotationMatrix::MakeFromXY(Along, Side).Rotator());
			}
		}
		// The arches where it leaves each room's wall.
		const auto PArch = [&](const FVector4& Room, const FVector& Dir, int32 Seed)
		{
			if (Room.W <= 0.f) return;
			const FVector Ctr = FVector(Room.X, Room.Y, Room.Z) + Dir * (Room.W - 34.f);
			const FVector Sd(-Dir.Y, Dir.X, 0.f);
			const float Ra = W + 30.f, Hj = FMath::Max(60.f, H - W);
			for (int32 s = -1; s <= 1; s += 2)
			{
				const int32 Nj = FMath::Max(1, FMath::RoundToInt(Hj / 55.f));
				for (int32 j = 0; j < Nj; ++j) B.K.Add(PStone(float(Room.Z) + Hj * (j + 0.5f) / Nj, Seed + s * 7 + j), FVector(46.f, j % 2 ? 54.f : 70.f, Hj / Nj - 3.f), Ctr + Sd * (s * Ra) + FVector(0, 0, Hj * (j + 0.5f) / Nj), Dir.Rotation());
				B.K.Add(PStone(float(Room.Z) + Hj, Seed + s * 11), FVector(54.f, 82.f, 18.f), Ctr + Sd * (s * Ra) + FVector(0, 0, Hj + 9.f), Dir.Rotation());   // the impost
			}
			const int32 NVs = 11;
			for (int32 v = 0; v < NVs; ++v)
			{
				const float Th = PI * (v + 0.5f) / NVs;
				const FVector Out = Sd * FMath::Cos(Th) + FVector(0, 0, FMath::Sin(Th));
				const FVector Tan = Sd * (-FMath::Sin(Th)) + FVector(0, 0, FMath::Cos(Th));
				const bool bKey = v == NVs / 2;
				const FVector Pv = Ctr + Out * (Ra + 26.f) + FVector(0, 0, Hj + 18.f);
				B.K.Add(PStone(float(Pv.Z), Seed + 40 + v), FVector(bKey ? 60.f : 48.f, PI * (Ra + 26.f) / NVs - 3.f, bKey ? 64.f : 52.f), Pv + Dir * (bKey ? -4.f : 0.f), FRotationMatrix::MakeFromYZ(Tan, Out).Rotator());
			}
		};
		PArch(RoomA, Fl, Salt + 300);
		PArch(RoomB, -Fl, Salt + 600);
	}

	void Hall(FOcCtx& C)
	{
		// The Saltkin city's great hall under the reef crest (cook 2.5): its rooms in rock and coral cement, the Air Dome a
		// 40 m dome holding a lake of trapped air over waist-deep water, the dry rooms (the Bell Chamber, the King's
		// Tower, the Archive), the flooded ones (the Sluice Works' gears, the Pearl Beds, the Warren), the Low Gate Hall's
		// ramp. Long tables, fallen shell chandeliers, the dais and its empty throne; the king on his bed; the woman at the
		// lever with the key still in the lock and a Sunwatch sun-disc on her wrist.
		FBuild& B = C.B;
		// Turned as the map turned the Hall (0 on the Old Island): its rooms stand where the data says (world points), the
		// furniture in them (the tables, the gears' shafts, the Low Gate's ramp) is laid out in the piece's frame.
		const FRotator Turn(0.f, C.D.HallTurn, 0.f);
		C.A->SetActorRotation(Turn);
		const FVector O = C.A->GetActorLocation();
		const auto In = [&](const FVector& W) { return Turn.UnrotateVector(W - O); };
		// (look round 2: the honey lime read dark; the Saltkin's pale stone, the vaults coral-cemented)
		const FLinearColor Coral = OcSRGB(0xE2, 0xDA, 0xC6) * 0.42f, Lime = OcSRGB(0xD2, 0xCA, 0xB4) * 0.42f;
		// The ways through (the data gives rooms, not how they join): every room joined to the hall by a short vaulted
		// passage, the nearest first from the Air Dome out (a spanning tree by the gap between walls); the ways in meet
		// their rooms the same way (the Bell Tower's stairwell, the Low Gate, the Sluice culvert to the Long Dyke).
		const TArray<FWROceanData::FHallRoom>& Rooms = C.D.HallRooms;
		const int32 NR = Rooms.Num();
		const auto RoomH = [](const FWROceanData::FHallRoom& R) { return R.bDome ? (R.AirTop - float(R.At.Z)) + 200.f : 600.f; };
		const float Hp = 450.f, Wp = 250.f, Flare = 120.f;
		TArray<TArray<FOcOpening>> Open;
		Open.SetNum(NR);
		TArray<FIntPoint> Links;
		{
			TArray<bool> Joined;
			Joined.Init(false, NR);
			int32 Root = 0;
			for (int32 i = 0; i < NR; ++i) if (Rooms[i].bDome) { Root = i; break; }
			if (NR > 0) Joined[Root] = true;
			for (int32 n = 1; n < NR; ++n)
			{
				int32 Ba = -1, Bb = -1;
				float Best = 1.0e12f;
				for (int32 a = 0; a < NR; ++a) for (int32 b = 0; b < NR; ++b)
				{
					if (!Joined[a] || Joined[b]) continue;
					const float Apart = float(FVector::Dist2D(Rooms[a].At, Rooms[b].At)) - Rooms[a].R - Rooms[b].R;
					if (Apart < 150.f) continue;     // (overlapping or touching rooms at their own floors: joined through others)
					const float Gap = Apart + 0.5f * FMath::Abs(float(Rooms[a].At.Z - Rooms[b].At.Z));
					if (Gap < Best) { Best = Gap; Ba = a; Bb = b; }
				}
				if (Bb < 0) break;
				Joined[Bb] = true;
				Links.Add(FIntPoint(Ba, Bb));
			}
		}
		// The ways in: (room, the point outside it, where that way's passage ends: a tower's foot, a gate, a culvert's head)
		struct FWayIn { int32 Room; FVector To; FName Kind; };
		TArray<FWayIn> Ways;
		const auto RoomIndex = [&](FName Id) { return Rooms.IndexOfByPredicate([Id](const FWROceanData::FHallRoom& R) { return R.Id == Id; }); };
		if (!C.D.BellDiveFrom.IsZero()) { const int32 i = RoomIndex(TEXT("bell_chamber")); if (i >= 0) Ways.Add({ i, In(C.D.BellDiveFrom), TEXT("bell") }); }
		if (!C.D.LowGateAt.IsZero()) { const int32 i = RoomIndex(TEXT("low_gate_hall")); if (i >= 0) Ways.Add({ i, In(C.D.LowGateAt), TEXT("gate") }); }
		if (!C.D.SluiceDoorTo.IsZero()) { const int32 i = RoomIndex(TEXT("sluice_works")); if (i >= 0) Ways.Add({ i, In(C.D.SluiceDoorTo), TEXT("sluice") }); }
		// Each link or way as legs: a way that runs through another room goes in and out of it (the Sluice culvert passed
		// straight through the Tidecoil Warren's wall), from one room's wall to the next's.
		struct FLeg { int32 A; int32 Bi; FVector To; FName Kind; };
		TArray<FLeg> Legs;
		const auto Crossed = [&](const FVector& From, const FVector& To, int32 Skip0, int32 Skip1)
		{
			TArray<TPair<float, int32>> Hits;
			const FVector2D A2(From), B2(To), Ab = B2 - A2;
			const float L2 = FMath::Max(1.f, float(Ab.SizeSquared()));
			for (int32 k = 0; k < NR; ++k)
			{
				if (k == Skip0 || k == Skip1) continue;
				const FVector2D Pk(In(Rooms[k].At));
				const float T = float(FVector2D::DotProduct(Pk - A2, Ab)) / L2;
				if (T <= 0.f || T >= 1.f) continue;
				if (FVector2D::Distance(Pk, A2 + Ab * T) < Rooms[k].R + Wp + 100.f) Hits.Add(TPair<float, int32>(T, k));
			}
			Hits.Sort([](const TPair<float, int32>& X, const TPair<float, int32>& Y) { return X.Key < Y.Key; });
			TArray<int32> Out;
			for (const TPair<float, int32>& H : Hits) Out.Add(H.Value);
			return Out;
		};
		for (const FIntPoint& L : Links)
		{
			TArray<int32> Chain = { L.X };
			Chain.Append(Crossed(In(Rooms[L.X].At), In(Rooms[L.Y].At), L.X, L.Y));
			Chain.Add(L.Y);
			for (int32 i = 0; i + 1 < Chain.Num(); ++i) Legs.Add({ Chain[i], Chain[i + 1], FVector::ZeroVector, NAME_None });
		}
		for (const FWayIn& Wi : Ways)
		{
			TArray<int32> Chain = { Wi.Room };
			Chain.Append(Crossed(In(Rooms[Wi.Room].At), Wi.To, Wi.Room, -1));
			for (int32 i = 0; i + 1 < Chain.Num(); ++i) Legs.Add({ Chain[i], Chain[i + 1], FVector::ZeroVector, NAME_None });
			// (a way that comes down inside its room needs no gap: the Old Island's Bell Tower stands at its chamber's wall)
			if (FVector::Dist2D(Wi.To, In(Rooms[Chain.Last()].At)) >= Rooms[Chain.Last()].R + 150.f) Legs.Add({ Chain.Last(), -1, Wi.To, Wi.Kind });
		}
		for (const FLeg& Lg : Legs)
		{
			const FVector Pa = In(Rooms[Lg.A].At), Pb = Lg.Bi >= 0 ? In(Rooms[Lg.Bi].At) : Lg.To;
			const FVector D = (Pb - Pa).GetSafeNormal2D();
			Open[Lg.A].Add({ D, Wp, Hp });
			if (Lg.Bi >= 0) Open[Lg.Bi].Add({ -D, Wp, Hp });
		}
		for (int32 ri = 0; ri < NR; ++ri)
		{
			const FWROceanData::FHallRoom& R = Rooms[ri];
			const FVector P = In(R.At);
			const float H = RoomH(R);
			OcRoomShell(B, P, R.R, H, R.bDome ? Coral : Lime, 0.f, Open[ri]);
			{
				// (the shell's wall stands to the highest opening's head, as OcRoomShell's)
				float WallH = Open[ri].Num() ? 0.f : H * 0.45f;
				for (const FOcOpening& Oo : Open[ri]) WallH = FMath::Max(WallH, FMath::Min(Oo.Top, H - 60.f));
				const float WetZ = R.bDome ? float(R.WaterTop - R.At.Z) : (R.bAir ? 0.f : WallH + 100.f);
				const bool bDry = R.Id == TEXT("archive") || R.Id == TEXT("kings_tower") || R.Id == TEXT("bell_chamber");
				OcHallMasonry(B, P, R.R, WallH, H, Open[ri], 500 + ri * 97, WetZ, bDry, !R.bAir && !R.bDome);
			}
			OcRoomCollision(B, P, R.R, H, Open[ri]);
			OcCoverOverGround(C, P, R.R, H);
			B.M.Lathe(P - FVector(0, 0, 40.f), FVector::UpVector, 40.f, { FVector(0.f, R.R, R.R), FVector(1.f, R.R, R.R) }, R.bDome ? 32 : 18, OcSRGB(0xB8, 0xA8, 0x88) * 0.4f, 0.8f);
			OcRoomFloor(B, P, R.R, Open[ri]);
			// The flagged floor's joints (a grid of darker lines).
			for (int32 g = -int32(R.R / 200.f); g <= int32(R.R / 200.f); ++g) B.K.Add(FSurf::Stone(Lime * 0.7f, 0.9f), FVector(4.f, R.R * 1.6f, 2.f), P + FVector(g * 200.f, 0, 2.f));
			if (R.Id == TEXT("air_dome"))
			{
				// Long tables in two rows, benches, fallen shell chandeliers, the raised dais and the empty throne; glowray
				// light through gaps in the coral (shafts) and on the trapped air's lake.
				for (int32 t = -1; t <= 1; t += 2)
				{
					B.K.Add(OcTimber(0.45f), FVector(1600.f, 140.f, 16.f), P + FVector(-200.f, t * 500.f, 80.f));
					for (int32 l = 0; l < 6; ++l) B.K.Add(OcTimber(0.4f), FVector(14.f, 14.f, 80.f), P + FVector(-900.f + l * 300.f, t * 500.f + 50.f, 40.f));
					for (int32 s = -1; s <= 1; s += 2) B.K.Add(OcTimber(0.42f), FVector(1600.f, 40.f, 8.f), P + FVector(-200.f, t * 500.f + s * 120.f, 46.f));
				}
				for (int32 ch = 0; ch < 3; ++ch)
				{
					const FVector Cp = P + FVector(-700.f + ch * 600.f, (ch - 1) * 200.f, 20.f);
					B.K.Disc(OcVerdigris(), Cp, FVector(0.2f, 0.1f, 1.f), 260.f, 12.f);
					for (int32 s = 0; s < 14; ++s) B.K.Add(s % 2 ? OcShell() : OcShellPink(), FVector(18.f, 14.f, 6.f), Cp + FRotator(0.f, s * 25.7f, 0.f).RotateVector(FVector(110.f + 30.f * B.Rand(s), 0, 6.f)), FRotator(0.f, s * 25.7f, 0.f));
				}
				B.K.Add(OcLime(1.0f), FVector(600.f, 900.f, 90.f), P + FVector(1300.f, 0, 45.f));
				B.Box(P + FVector(1300.f, 0, 45.f), FVector(300.f, 450.f, 45.f));
				for (int32 st = 0; st < 3; ++st) B.K.Add(OcLime(0.95f), FVector(60.f, 900.f, 30.f * (st + 1)), P + FVector(970.f + st * 30.f, 0, 15.f * (st + 1)));
				B.K.Add(OcLime(1.1f), FVector(120.f, 160.f, 90.f), P + FVector(1440.f, 0, 135.f));
				B.K.Add(OcLime(1.1f), FVector(40.f, 160.f, 260.f), P + FVector(1500.f, 0, 220.f));
				B.K.Add(OcVerdigris(), FVector(30.f, 30.f, 120.f), P + FVector(1440.f, -80.f, 160.f));
				B.K.Add(OcVerdigris(), FVector(30.f, 30.f, 120.f), P + FVector(1440.f, 80.f, 160.f));
				// Glowray light: soft blue shafts from gaps in the dome's coral, a light over the air's lake.
				for (int32 g = 0; g < 5; ++g)
				{
					const FVector Gp = P + FRotator(0.f, g * 72.f, 0.f).RotateVector(FVector(R.R * 0.5f, 0, H * 0.9f));
					B.K.Add(FSurf::Lit(OcSRGB(0x5A, 0xC8, 0xE0), 1.2f), FVector(80.f, 80.f, 6.f), Gp, FRotator::ZeroRotator, EWRLookMesh::Cylinder);
					B.Lamp(Gp - FVector(0, 0, 300.f), OcSRGB(0x5A, 0xC8, 0xE0), 900.f, 1600.f);
				}
				// The waist-deep water's surface inside the dome is the pocket's own (look round 2: a glazed disc here z-fought it,
				// the striped band in the dome's pictures; oceanWorld.domeDisc 1 puts it back). Its line on
				// the walls, a dark wet band with a pale scum line at the water, the weed over it)
				// (the round island's still lake water, calm, as the Graveyard's ponds: a disc to the walls; the glazed disc where
				// there is none)
				UMaterialInterface* Still = B.bServer ? nullptr : WRGraveLook::MapStillWater(C.A);
				if (UMaterialInstanceDynamic* Calm = Cast<UMaterialInstanceDynamic>(Still))
				{
					// (look round 3: the lake's ripples drew chrome waves in a still pool: the ripples and their normals down)
					static const TPair<const TCHAR*, float> Still3[] = { { TEXT("Wave Speed"), 0.05f }, { TEXT("Wave Height"), 0.f }, { TEXT("Wave Normal Speed"), 0.3f }, { TEXT("Roughness"), 0.2f }, { TEXT("Specular"), 0.2f }, { TEXT("Emissive"), 0.04f }, { TEXT("FakeSpec_Intensity"), 0.f } };
					for (const TPair<const TCHAR*, float>& Sp : Still3) Calm->SetScalarParameterValue(Sp.Key, Sp.Value);
					Calm->SetVectorParameterValue(TEXT("Normal_Intensity"), FLinearColor(0.f, 0.f, 1.f, 1.f));   // (its "Ripples" are their tiling: turned down they made the waves longer, the chrome worse; the normals flat)
				}
				if (Still)
				{
					UProceduralMeshComponent* StillPm = NewObject<UProceduralMeshComponent>(C.A);
					StillPm->SetupAttachment(C.A->GetRootComponent());
					StillPm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					StillPm->SetCanEverAffectNavigation(false);
					StillPm->SetCastShadow(false);
					StillPm->RegisterComponent();
					TArray<FVector> V = { FVector(P.X, P.Y, R.WaterTop - O.Z) };
					TArray<int32> Tr;
					TArray<FVector> Nm = { FVector::UpVector };
					TArray<FVector2D> Uv = { FVector2D(0.5f, 0.5f) };
					const int32 Ns = 64;
					for (int32 s = 0; s < Ns; ++s)
					{
						const float A = 2.f * PI * s / Ns;
						V.Add(FVector(P.X + FMath::Cos(A) * (R.R - 15.f), P.Y + FMath::Sin(A) * (R.R - 15.f), R.WaterTop - O.Z));
						Nm.Add(FVector::UpVector);
						Uv.Add(FVector2D(0.5f + 0.5f * FMath::Cos(A), 0.5f + 0.5f * FMath::Sin(A)) * (R.R / 400.f));
						Tr.Append({ 0, 1 + (s + 1) % Ns, 1 + s });
					}
					StillPm->CreateMeshSection(0, V, Tr, Nm, Uv, TArray<FColor>(), TArray<FProcMeshTangent>(), false);
					StillPm->SetMaterial(0, Still);
				}
				else if (!B.bServer) B.K.Add(FSurf::Glaze(OcSRGB(0x1E, 0x6E, 0x80) * 0.4f, 0.3f), FVector(R.R * 1.9f, R.R * 1.9f, 4.f), FVector(P.X, P.Y, R.WaterTop - O.Z), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
				{
					const float Wz = float(R.WaterTop - R.At.Z);   // (over the room's floor: P is at it)
					const int32 Nw = FMath::CeilToInt(2.f * PI * R.R / 160.f);
					for (int32 w = 0; w < Nw; ++w)
					{
						const float Am = (w + 0.5f) / Nw * 360.f;
						if (OcInOpening(Open[ri], FRotator(0.f, Am, 0.f).Vector(), R.R - 20.f, 30.f)) continue;
						const FVector Dir = FRotator(0.f, Am, 0.f).Vector();
						const float Chd = 2.f * (R.R - 22.f) * FMath::Sin(PI / Nw) + 2.f;
						B.K.Add(OcWetLime(0.55f), FVector(3.f, Chd, 70.f + 30.f * B.Rand(w)), P + Dir * (R.R - 21.5f) + FVector(0, 0, Wz + 10.f), FRotator(0.f, Am + 180.f, 0.f));
						B.K.Add(FSurf::Stone(OcSRGB(0xD8, 0xD4, 0xC0) * 0.6f, 0.8f), FVector(4.f, Chd, 5.f), P + Dir * (R.R - 24.5f) + FVector(0, 0, Wz + 2.f), FRotator(0.f, Am + 180.f, 0.f));
						if (w % 2 == 0) B.K.Add(OcWeedBand(), FVector(4.f, Chd, 30.f + 30.f * B.Rand(w * 3)), P + Dir * (R.R - 22.5f) + FVector(0, 0, Wz - 20.f), FRotator(0.f, Am + 180.f, 0.f));
					}
				}
			}
			else if (R.Id == TEXT("bell_chamber"))
			{
				// The bronze bell (3 m) in its headstock, its clapper bound in rope; it swings on every machine when rung.
				if (C.A->GetNetMode() != NM_DedicatedServer)
				{
					USceneComponent* Head = NewObject<USceneComponent>(C.A);
					Head->SetupAttachment(C.A->GetRootComponent());
					Head->SetRelativeLocation(P + FVector(0, 0, 520.f));
					Head->RegisterComponent();
					TArray<FWRLookBlock> Bell;
					FKit BK(FTransform::Identity, Bell);
					BK.Add(OcTimber(0.5f), FVector(80.f, 400.f, 60.f), FVector(0, 0, 30.f));
					BK.Add(OcVerdigris(), FVector(260.f, 260.f, 300.f), FVector(0, 0, -150.f), FRotator::ZeroRotator, EWRLookMesh::Cone);
					BK.Add(OcVerdigris(), FVector(300.f, 300.f, 40.f), FVector(0, 0, -300.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
					BK.Add(OcRust(), FVector(30.f, 30.f, 220.f), FVector(0, 0, -200.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
					BK.Add(OcNet(), FVector(46.f, 46.f, 60.f), FVector(0, 0, -300.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
					FWRBuildLook::Spawn(C.A, Head, Bell, FLinearColor::Black, false);
					C.A->Bell = Head;
				}
				for (int32 s = -1; s <= 1; s += 2) B.K.Add(OcTimber(0.5f), FVector(40.f, 40.f, 560.f), P + FVector(0, s * 220.f, 280.f));
				B.K.Rod(OcNet(), P + FVector(0, 0, 220.f), P + FVector(80.f, 40.f, 40.f), 3.f);
			}
			else if (R.Id == TEXT("kings_tower"))
			{
				// A bed, a skeleton on it in a gold circlet, one hand at its own throat where a neck-chain is broken.
				B.K.Add(OcTimber(0.5f), FVector(220.f, 140.f, 50.f), P + FVector(0, 0, 25.f));
				B.K.Add(OcSail(), FVector(200.f, 130.f, 10.f), P + FVector(0, 0, 55.f));
				for (int32 r = 0; r < 6; ++r) B.K.Add(OcBone(), FVector(8.f, 50.f, 6.f), P + FVector(-40.f + r * 14.f, 0, 64.f));
				B.Ball(P + FVector(80.f, 0, 70.f), 13.f, OcSRGB(0xE8, 0xE0, 0xCC) * 0.7f, 0.7f);
				B.K.Disc(OcGold(), P + FVector(80.f, 0, 80.f), FVector::UpVector, 30.f, 4.f);
				B.K.Rod(OcBone(), P + FVector(20.f, 30.f, 62.f), P + FVector(55.f, 6.f, 68.f), 4.f);
				B.K.Rod(OcGold(), P + FVector(58.f, -4.f, 66.f), P + FVector(48.f, -30.f, 60.f), 1.5f);   // the broken chain
				// The empty key-hook beside the bed (its twin is over the dyke door).
				B.K.Rod(OcRust(), P + FVector(-R.R + 60.f, 0, 260.f), P + FVector(-R.R + 110.f, 0, 260.f), 6.f);
				B.K.Rod(OcRust(), P + FVector(-R.R + 110.f, 0, 260.f), P + FVector(-R.R + 110.f, 0, 200.f), 6.f);
			}
			else if (R.Id == TEXT("sluice_works"))
			{
				// A flooded machine hall: bronze gear wheels meshed on their shafts (a pinion on the lever's shaft driving
				// the great wheel, whose shaft runs to the sluice chain drum), the chains leading up into the dark, the great
				// lever standing open, the key in its lock, the woman at the lever.
				// (look round 3: its teeth turned about the wrong axis, a ring of floating cubes. Spoked bronze gears: hub, six
				// spokes, a rim of segments, its teeth standing out of the rim, all in the plane across their shaft.)
				const auto Gear = [&](const FVector& At, float Rr, int32 Teeth, float Thk)
				{
					B.K.Disc(OcBronze(), At, FVector(1, 0, 0), Rr * 0.42f, Thk + 24.f);
					const int32 Ns = FMath::Max(12, Teeth);
					for (int32 k = 0; k < Ns; ++k)
					{
						const FRotator Rk(0.f, 0.f, 360.f * (k + 0.5f) / Ns);
						B.K.Add(OcVerdigris(), FVector(Thk, 2.f * Rr * FMath::Sin(PI / Ns) + 6.f, Rr * 0.17f), At + Rk.RotateVector(FVector(0, 0, Rr)), Rk);
					}
					for (int32 t = 0; t < Teeth; ++t)
					{
						const FRotator Rt(0.f, 0.f, 360.f * t / Teeth);
						B.K.Add(OcVerdigris(), FVector(Thk * 0.9f, PI * Rr / Teeth, Rr * 0.16f), At + Rt.RotateVector(FVector(0, 0, Rr * 1.15f)), Rt);
					}
					for (int32 k = 0; k < 6; ++k)
					{
						const FRotator Rs(0.f, 0.f, 60.f * k + 15.f);
						B.K.Rod(OcBronze(), At + Rs.RotateVector(FVector(0, 0, Rr * 0.2f)), At + Rs.RotateVector(FVector(0, 0, Rr * 0.92f)), FMath::Max(10.f, Rr * 0.09f), true);
					}
				};
				const FVector Wheel = P + FVector(-200.f, 300.f, 300.f);
				Gear(Wheel, 250.f, 24, 40.f);
				const FVector Pinion = Wheel + FVector(0, -360.f, -100.f);
				Gear(Pinion, 86.f, 10, 40.f);
				B.K.Rod(OcBronze(), Wheel + FVector(-300.f, 0, 0), Wheel + FVector(300.f, 0, 0), 40.f);
				B.K.Rod(OcBronze(), Pinion + FVector(-300.f, 0, 0), Pinion + FVector(300.f, 0, 0), 30.f);
				const FVector Drum = Wheel + FVector(300.f, 0, 0);
				B.K.Disc(OcRust(), Drum, FVector(1, 0, 0), 160.f, 120.f);
				OcChain(B, Drum + FVector(0, 0, 80.f), Drum + FVector(0, 200.f, 600.f), 40.f, 0.f, OcRust());
				// The lever: from the pinion's shaft out and up, standing open; the lock plate with the key in it.
				const FVector Lever = Pinion + FVector(300.f, 0, 0);
				B.K.Rod(OcBronze(), Lever, Lever + FVector(0, 200.f, 380.f), 22.f);
				B.K.Add(OcIron(), FVector(30.f, 60.f, 60.f), Lever + FVector(0, 60.f, 120.f));
				B.K.Rod(OcRust(), Lever + FVector(-20.f, 60.f, 120.f), Lever + FVector(-70.f, 60.f, 120.f), 5.f);   // the key
				// The woman at the lever: a seated skeleton in Saltkin pearls, a gold sun-disc bracelet.
				const FVector Wm = Lever + FVector(0, -100.f, 0.f);
				B.Ball(Wm + FVector(0, 0, 110.f), 13.f, OcSRGB(0xE8, 0xE0, 0xCC) * 0.7f, 0.7f);
				for (int32 r = 0; r < 5; ++r) B.K.Add(OcBone(), FVector(40.f, 8.f, 6.f), Wm + FVector(0, 0, 50.f + r * 10.f));
				for (int32 pl = 0; pl < 9; ++pl) B.Ball(Wm + FVector(FMath::Cos(pl * 0.7f) * 12.f, FMath::Sin(pl * 0.7f) * 12.f, 92.f), 2.5f, OcSRGB(0xF4, 0xF0, 0xE6) * 0.8f, 0.2f);
				B.K.Rod(OcBone(), Wm + FVector(0, 0, 80.f), Lever + FVector(-10.f, 40.f, 100.f), 4.f);
				B.K.Disc(OcGold(), Lever + FVector(-10.f, 30.f, 96.f), FVector(1, 0, 0), 12.f, 3.f);
				B.Box(Wheel, FVector(30.f, 260.f, 260.f));
			}
			else if (R.Id == TEXT("pearl_beds"))
			{
				for (int32 k = 0; k < 8; ++k) OcClamMade(C, P + FRotator(0.f, k * 45.f, 0.f).RotateVector(FVector(700.f, 0, 0)), k * 45.f + 90.f, 1.4f, k);
			}
			else if (R.Id == TEXT("tidecoil_warren"))
			{
				// Collapsed houses full of eel holes: wall stubs, fallen roof slabs, dark holes in every course.
				for (int32 h = 0; h < 4; ++h) OcSaltkinHouse(B, P + FRotator(0.f, h * 90.f, 0.f).RotateVector(FVector(600.f, 0, 0)), h * 90.f, false, h);
				for (int32 hole = 0; hole < 14; ++hole) B.K.Disc(FSurf::Stone(FLinearColor(0.01f, 0.01f, 0.012f), 0.9f), P + FRotator(0.f, hole * 25.7f, 0.f).RotateVector(FVector(R.R - 40.f, 0, 60.f + 90.f * (hole % 3))), FRotator(0.f, hole * 25.7f, 0.f).Vector(), 60.f, 6.f);
			}
			else if (R.Id == TEXT("archive"))
			{
				// Shelves of clay tide-tablets, harpoon heads in rows with date-notch tags.
				// (look round 3: coloured cubes on a dark board. Pigeonhole racks of salt-greyed timber, five by five, each
				// hole stacked with rolled tide-charts (their ends showing, a cord round some) or a clay tablet stood on
				// edge; a few holes empty; two charts fallen on the floor.)
				const FSurf Frame = OcTimber(0.62f), Back = OcTimber(0.3f), Vellum = FSurf::Cloth(OcSRGB(0xD8, 0xC8, 0xA0) * 0.55f), VellumOld = FSurf::Cloth(OcSRGB(0xB8, 0xA0, 0x74) * 0.5f), Cord = FSurf::Cloth(OcSRGB(0x7A, 0x3A, 0x26) * 0.5f);
				for (int32 sh = 0; sh < 3; ++sh)
				{
					const FVector Rk = P + FVector(-R.R + 70.f + sh * 130.f, 0.f, 0.f);
					const float W = 400.f, Ht = 230.f, Dp = 46.f;
					B.K.Add(Back, FVector(4.f, W, Ht), Rk + FVector(-Dp * 0.5f, 0.f, Ht * 0.5f));
					for (int32 v = 0; v <= 5; ++v) B.K.Add(Frame, FVector(Dp, v % 5 == 0 ? 8.f : 4.f, Ht), Rk + FVector(0.f, -W * 0.5f + v * W / 5.f, Ht * 0.5f));
					for (int32 h = 0; h <= 5; ++h) B.K.Add(Frame, FVector(Dp, W, h % 5 == 0 ? 8.f : 3.5f), Rk + FVector(0.f, 0.f, 4.f + h * (Ht - 8.f) / 5.f));
					for (int32 cx = 0; cx < 5; ++cx) for (int32 cz = 0; cz < 5; ++cz)
					{
						const int32 Cell = sh * 25 + cx * 5 + cz;
						const float Ry0 = B.Rand(Cell * 7 + 3);
						if (Ry0 < 0.12f) continue;   // empty
						const FVector Cc = Rk + FVector(2.f, -W * 0.5f + (cx + 0.5f) * W / 5.f, 6.f + (cz + 0.5f) * (Ht - 8.f) / 5.f - (Ht - 8.f) / 10.f + 4.f);
						if (Ry0 < 0.27f)
						{
							B.K.Add(OcClay(), FVector(6.f, 56.f, 36.f), Cc + FVector(0.f, 0.f, 18.f), FRotator(0.f, 0.f, 6.f * (B.Rand(Cell) - 0.5f)));   // a tablet on edge
							continue;
						}
						const int32 Rolls = 2 + int32(B.Rand(Cell * 3) * 4.f);
						for (int32 r2 = 0; r2 < Rolls; ++r2)
						{
							const float D2 = 10.f + 4.f * B.Rand(Cell * 5 + r2);
							const FVector Rp = Cc + FVector(4.f * B.Rand(Cell + r2 * 9), -26.f + (r2 % 3) * 24.f + 4.f * B.Rand(Cell * 11 + r2), D2 * 0.5f + (r2 / 3) * D2);
							B.K.Add(B.Rand(Cell * 13 + r2) < 0.3f ? VellumOld : Vellum, FVector(D2, D2, Dp - 4.f), Rp, FRotator(90.f, 0.f, 0.f), EWRLookMesh::Cylinder);
							if (B.Rand(Cell * 17 + r2) < 0.3f) B.K.Add(Cord, FVector(D2 + 1.f, D2 + 1.f, 2.f), Rp + FVector(6.f, 0.f, 0.f), FRotator(90.f, 0.f, 0.f), EWRLookMesh::Cylinder);
						}
					}
					B.Box(Rk + FVector(0.f, 0.f, Ht * 0.5f), FVector(Dp * 0.5f, W * 0.5f, Ht * 0.5f));
				}
				for (int32 f = 0; f < 2; ++f) B.K.Add(Vellum, FVector(12.f, 12.f, 44.f), P + FVector(-R.R + 140.f + f * 60.f, 90.f - f * 140.f, 6.f), FRotator(90.f, 30.f + f * 70.f, 0.f), EWRLookMesh::Cylinder);
				for (int32 h = 0; h < 10; ++h) B.K.Spike(OcRust(), P + FVector(200.f, -200.f + h * 40.f, 120.f), FVector(1, 0, 0), 12.f, 34.f);
			}
		}
		// The passages between the rooms (vaulted, coral-cemented: the Saltkin built them), floors from room to room.
		for (const FLeg& Lg : Legs)
		{
			if (Lg.Bi < 0) continue;
			const FVector A = In(Rooms[Lg.A].At), Bc = In(Rooms[Lg.Bi].At);
			const FVector D = (Bc - A).GetSafeNormal2D();
			const FVector Pa = A + D * (Rooms[Lg.A].R * 0.85f), Pb = Bc - D * (Rooms[Lg.Bi].R * 0.85f);
			if (FVector::DotProduct(Pb - Pa, D) < 100.f) { OcNoteWay(B, A + FVector(0, 0, 112.f), Bc + FVector(0, 0, 112.f)); continue; }
			// (the water's line in it: the higher of its rooms', a flooded room's over everything)
			const auto WaterOf = [&](const FWROceanData::FHallRoom& Rm) { return Rm.bDome ? float(Rm.WaterTop - O.Z) : Rm.bAir ? float(Rm.At.Z - O.Z) : 1.0e6f; };
			const float WetZ = FMath::Max(WaterOf(Rooms[Lg.A]), WaterOf(Rooms[Lg.Bi]));
			OcHallPassage(B, Pa, Pb, Wp, Hp, Flare, Flare, WetZ, FVector4(A.X, A.Y, A.Z, Rooms[Lg.A].R), FVector4(Bc.X, Bc.Y, Bc.Z, Rooms[Lg.Bi].R), 7000 + Lg.A * 31 + Lg.Bi);
			OcCoverPassage(C, Pa, Pb, Wp, Hp);
		}
		// The ways in, each from its (last) room's wall out to where it comes up.
		for (const FLeg& Lg : Legs)
		{
			if (Lg.Bi >= 0) continue;
			const FWayIn Wi = { Lg.A, Lg.To, Lg.Kind };
			const FWROceanData::FHallRoom& R = Rooms[Wi.Room];
			const FVector P = In(R.At);
			const FVector D = (Wi.To - P).GetSafeNormal2D();
			const FVector From = P + D * (R.R * 0.85f);
			if (Wi.Kind == TEXT("bell"))
			{
				// The Bell Tower's stairwell comes down to its chamber's floor (BellTower); its door faces the chamber.
				const FVector To(Wi.To.X - D.X * 200.f, Wi.To.Y - D.Y * 200.f, P.Z);
				OcHallPassage(B, From, To, Wp, Hp, Flare, 0.f, 1.0e6f, FVector4(P.X, P.Y, P.Z, R.R), FVector4(0, 0, 0, 0), 8100);
				OcCoverPassage(C, From, To, Wp, Hp);
			}
			else if (Wi.Kind == TEXT("gate"))
			{
				// The Low Gate Hall's paved ramp up to the Low Gate in the reef floor; the sand that seals it (slumps in the
				// King Tide's Low: Sand). The gate's frame stands at the passage's head.
				const float Top = float(Wi.To.Z) - 60.f;
				const FVector To(Wi.To.X, Wi.To.Y, FMath::Max(float(P.Z), Top - Hp + 60.f));
				OcHallPassage(B, From, To, Wp, Hp, Flare, 0.f, 1.0e6f, FVector4(P.X, P.Y, P.Z, R.R), FVector4(0, 0, 0, 0), 8200);
				const FVector Up = (To - From).GetSafeNormal();
				const int32 Steps = FMath::Max(4, int32(FVector::Dist(From, To) / 100.f));
				for (int32 k = 0; k < Steps; ++k) B.K.Add(OcLime(0.88f + 0.08f * B.Rand(k)), FVector(FVector::Dist(From, To) / Steps + 4.f, Wp * 2.f - 20.f, 16.f), From + (To - From) * ((k + 0.5f) / Steps) + FVector(0, 0, 8.f), Up.Rotation());
				const FRotator Rg(0.f, D.Rotation().Yaw, 0.f);
				for (int32 s = -1; s <= 1; s += 2) B.K.Add(OcLime(1.0f), FVector(120.f, 90.f, Hp + 80.f), To + Rg.RotateVector(FVector(-60.f, s * (Wp + 45.f), (Hp + 80.f) * 0.5f)), Rg);
				B.K.Add(OcLime(1.05f), FVector(140.f, Wp * 2.f + 200.f, 90.f), To + Rg.RotateVector(FVector(-60.f, 0.f, Hp + 125.f)), Rg);
				if (C.A->GetNetMode() != NM_DedicatedServer)
				{
					USceneComponent* Sand = NewObject<USceneComponent>(C.A);
					Sand->SetupAttachment(C.A->GetRootComponent());
					Sand->SetRelativeLocation(To - Rg.RotateVector(FVector(150.f, 0.f, 0.f)));
					Sand->SetRelativeRotation(Rg);
					Sand->RegisterComponent();
					TArray<FWRLookBlock> SandBlocks;
					FKit SK(FTransform::Identity, SandBlocks);
					SK.Add(FSurf::Stone(OcSRGB(0xD8, 0xCD, 0xB0) * 0.55f, 0.95f), FVector(300.f, Wp * 2.f + 40.f, Hp), FVector(0, 0, Hp * 0.5f), FRotator(0.f, 0.f, 0.f));
					FWRBuildLook::Spawn(C.A, Sand, SandBlocks, FLinearColor::Black, false);
					C.A->Sand = Sand;
				}
				OcCoverPassage(C, From, To, Wp, Hp);
			}
			else
			{
				// The Sluice culvert: a long low drain under the reef to below the Long Dyke's seventh stump, where a shaft
				// comes up into the stump (the one-way Sluice Door). Kept under the reef floor all the way.
				// (it stops at the stump's buried foot, 6 m short of its middle: the stump stands 32 m down into the floor)
				const FVector To(Wi.To.X - D.X * 600.f, Wi.To.Y - D.Y * 600.f, FMath::Min(float(Wi.To.Z) - 400.f, B.G(Wi.To.X, Wi.To.Y, float(Wi.To.Z)) - Hp - 150.f));
				OcHallPassage(B, From, To, Wp * 0.8f, Hp * 0.8f, Flare, 0.f, 1.0e6f, FVector4(P.X, P.Y, P.Z, R.R), FVector4(0, 0, 0, 0), 8300);
				OcCoverPassage(C, From, To, Wp * 0.8f, Hp * 0.8f);
			}
		}
		// The coral mound over the dome on the reef flat (its top 2 m under at low tide) and the gaps glowray light comes
		// through; collision over it (it's the reef there).
		const FWROceanData::FHallRoom* Dome = C.D.FindHallRoom(TEXT("air_dome"));
		if (Dome)
		{
			const FVector P = In(Dome->At);
			OcMoundOutward(B, FVector(P.X, P.Y, Dome->AirTop - O.Z - 300.f), Dome->R + 300.f, 600.f, OcSRGB(0xEA, 0xDF, 0xC8) * 0.5f, 77);
			for (int32 k = 0; k < 24; ++k) OcCoralHead(B, P + FRotator(0.f, k * 15.f, 0.f).RotateVector(FVector((Dome->R + 200.f) * B.Rand(k), 0, Dome->AirTop - O.Z + 250.f)), 0.8f + B.Rand(k + 1), k % 6, k);
		}
	}

	void TsunamiStone(FOcCtx& C)
	{
		OcTsunamiStone(C.B, FVector(0, 0, C.B.G(0, 0, 0.f)), 0.f, false);
	}

	// ------------------------------------------------------------------------------------------------ decoration cells

	void Decor(FOcCtx& C)
	{
		// One 250 m cell of the decoration rule (build plan 2.2): its sea-grass, driftwood, tamarisk, walls, rocks,
		// barnacle bands, kelp, coral, clams, urchins and mangroves. The actor isn't turned.
		FBuild& B = C.B;
		C.A->SetActorRotation(FRotator::ZeroRotator);
		const float Cell = C.A->Size;
		const FVector O = C.A->GetActorLocation();
		const auto In = [&](const FVector& W) { return FMath::Abs(W.X - O.X) <= Cell * 0.5f && FMath::Abs(W.Y - O.Y) <= Cell * 0.5f; };
		const auto Lp = [&](const FVector& W) { return W - O; };
		int32 n = 0;
		for (const auto& D : C.D.Grass)
		{
			if (!In(D.At)) continue;
			// A tuft of marram: 6-9 blades leaning with the wind off the sea.
			const FVector P = Lp(D.At);
			for (int32 b = 0; b < 7; ++b) B.K.Spike(FSurf::Cloth(OcSRGB(0x8F, 0xA6, 0x5A) * (0.42f + 0.1f * B.Rand(n * 7 + b))), P + FVector((b - 3) * 4.f, (b % 2) * 4.f, -2.f), FVector(-0.25f + 0.1f * (b - 3), 0.08f * (b % 3), 1.f), 3.f, 50.f * D.Scale + 12.f * B.Rand(b + n));
			++n;
		}
		for (const auto& D : C.D.Driftwood)
		{
			if (!In(D.At)) continue;
			// A silver log at the drift line (where the high tide leaves it), roots at one end.
			const FVector P = Lp(D.At);
			const FVector Dir = FRotator(0.f, D.Yaw, 0.f).Vector();
			B.Limb(P - Dir * 180.f * D.Scale + FVector(0, 0, 12.f), P + Dir * 180.f * D.Scale + FVector(0, 0, 10.f), 18.f * D.Scale, 12.f * D.Scale, OcSRGB(0xA8, 0xA3, 0x9A) * 0.5f, 7);
			for (int32 r = 0; r < 4; ++r) B.Limb(P - Dir * 180.f * D.Scale + FVector(0, 0, 14.f), P - Dir * (220.f + 40.f * B.Rand(r)) * D.Scale + FRotator(r * 40.f - 60.f, D.Yaw + 90.f, 0.f).Vector() * 60.f, 8.f, 3.f, OcSRGB(0x98, 0x93, 0x8A) * 0.5f, 5);
			B.SegBox(P - Dir * 170.f * D.Scale + FVector(0, 0, 14.f), P + Dir * 170.f * D.Scale + FVector(0, 0, 12.f), 16.f * D.Scale, 14.f * D.Scale);
		}
		for (const auto& D : C.D.Tamarisk)
		{
			if (!In(D.At)) continue;
			// A tamarisk: a few grey-brown stems from a knot, feathery grey-green sprays (the salt-tolerant scrub).
			const FVector P = Lp(D.At);
			for (int32 s = 0; s < 4; ++s)
			{
				const FVector Tip = P + FRotator(70.f - 12.f * s, D.Yaw + s * 90.f, 0.f).Vector() * 160.f * D.Scale + FVector(0, 0, 60.f * D.Scale);
				B.Limb(P, Tip, 5.f * D.Scale, 2.f * D.Scale, OcSRGB(0x6E, 0x5E, 0x4E) * 0.5f, 5);
				B.Ball(Tip, 55.f * D.Scale, OcSRGB(0x8C, 0x9A, 0x7A) * 0.45f, 0.95f, 0.7f);
			}
		}
		for (const auto& W : C.D.Walls)
		{
			if (!In(W.A)) continue;
			// A dry-stone terrace wall along a bench edge (knee high, stones laid without mortar). (look round 6: rows of white
			// blocks from afar, white dominoes stepping down a slope: SM_OceanTerraceWall_A/B, rubble of the land's grey-brown
			// stone with lichen, in 4 m lengths each on its own ground so its top follows the bench, its face to the downhill
			// side, a few stones fallen at its foot)
			const FVector Wa = Lp(W.A), Wb = Lp(W.B);
			const FVector Wd = FVector(Wb.X - Wa.X, Wb.Y - Wa.Y, 0.f);
			const float Wl = float(Wd.Size());
			if (Wl < 50.f) continue;
			const FVector Wu = Wd / Wl, Wn(-Wu.Y, Wu.X, 0.f);
			const int32 Segs = FMath::Max(1, FMath::RoundToInt(Wl / 400.f));
			bool bMade = true;
			for (int32 s = 0; s < Segs && bMade; ++s)
			{
				const FVector Pm = Wa + Wd * ((s + 0.5f) / Segs);
				const float Gm = B.G(Pm.X, Pm.Y, Wa.Z);
				const float Down = B.G(Pm.X + Wn.X * 180.f, Pm.Y + Wn.Y * 180.f, Gm) - B.G(Pm.X - Wn.X * 180.f, Pm.Y - Wn.Y * 180.f, Gm);
				// (mesh +X is its face: toward the lower side of the bench; its length (mesh Y) tilted along the ground under
				// its ends, so its top follows the bench and the lengths meet without steps)
				const FVector Half = Wd / Segs * 0.5f;
				const float Ga = B.G(Pm.X - Half.X, Pm.Y - Half.Y, Gm), Gb = B.G(Pm.X + Half.X, Pm.Y + Half.Y, Gm);
				const FVector DownDir = Down > 0.f ? -Wn : Wn;
				FVector Al = FVector(Half.X, Half.Y, 0.5f * (Gb - Ga)).GetSafeNormal();
				if (FVector::DotProduct(FVector::CrossProduct(Al, FVector::UpVector), DownDir) < 0.f) Al = -Al;
				const FRotator Rw = FRotationMatrix::MakeFromYZ(Al, FVector::UpVector).Rotator();
				const float Base = 0.5f * (Ga + Gb) - 4.f;
				bMade = OcGenPaint(C, (n + s) % 2 ? TEXT("SM_OceanTerraceWall_B") : TEXT("SM_OceanTerraceWall_A"), FVector(Pm.X, Pm.Y, FMath::Min(Base, Gm - 4.f)), Rw,
					FVector(1.f, Half.Size2D() * 2.f / 400.f * 1.03f, 0.9f + 0.2f * B.Rand(n * 7 + s)), false, true, 1, 0.f);
				if (bMade) B.SegBox(FVector(Pm.X - Half.X, Pm.Y - Half.Y, Ga + 41.f), FVector(Pm.X + Half.X, Pm.Y + Half.Y, Gb + 41.f), 30.f, 45.f);
			}
			++n;
			if (!bMade) OcCoursedWall(B, Wa, Wb, 70.f, 60.f, 50.f, 22.f, 0.85f, true);
		}
		int32 r = 0;
		for (const auto& D : C.D.Rocks)
		{
			if (!In(D.At)) continue;
			OcRockInst(C, r++, FVector(160.f, 140.f, 110.f) * D.Scale, Lp(D.At), FRotator(0.f, D.Yaw, 0.f), OcGranite(), D.Scale > 1.6f);
		}
		for (const auto& D : C.D.Barnacles)
		{
			if (!In(D.At)) continue;
			// A barnacle-and-weed crust on the intertidal rock. (look round 4: a low cream disc, it read as a white plate lying
			// on the flats.) A low dark wet rock, the barnacles a crust of small grey cones on it, wrack fringing its foot.
			const FVector P = Lp(D.At);
			const FSurf WetRk = FSurf::Rock(OcSRGB(0x4C, 0x4A, 0x3E) * 0.45f, 0.5f), Barn = FSurf::Stone(OcSRGB(0x9A, 0x96, 0x86) * 0.4f, 0.95f);
			const float S = D.Scale;
			OcRockInst(C, r++, FVector(170.f, 130.f, 45.f) * S, P, FRotator(0.f, D.Yaw, 0.f), OcGranite(), false, 18.f * S, &WetRk);
			const int32 Seed = int32(FMath::Abs(P.X * 0.37f + P.Y));
			for (int32 b = 0; b < 9; ++b)
			{
				const float A = 360.f * B.Rand(Seed + b * 7), Dd = 55.f * S * FMath::Sqrt(B.Rand(Seed + b * 11));
				const FVector Bp = P + FRotator(0.f, A, 0.f).Vector() * Dd + FVector(0, 0, (24.f - 10.f * Dd / (55.f * S)) * S);
				const float Bs = (8.f + 8.f * B.Rand(Seed + b * 13)) * S;
				B.K.Add(Barn, FVector(Bs, Bs, Bs * 0.8f), Bp, FRotator::ZeroRotator, b % 3 ? EWRLookMesh::Cone : EWRLookMesh::Sphere);
			}
			B.K.Add(FSurf::Cloth(OcSRGB(0x3E, 0x40, 0x1E) * 0.42f), FVector(110.f, 70.f, 10.f) * S, P + FRotator(0.f, D.Yaw + 40.f, 0.f).Vector() * (70.f * S) + FVector(0, 0, 3.f), FRotator(0.f, D.Yaw + 40.f, 0.f), EWRLookMesh::Sphere);
		}
		for (const auto& D : C.D.Kelp) if (In(D.At)) OcKelpPlant(C, Lp(D.At), D.Scale * 100.f, D.Yaw, n++, false);
		for (const auto& D : C.D.Coral) if (In(D.At)) OcCoralHead(B, Lp(D.At), D.Scale, D.Variant, n++);
		for (const auto& D : C.D.Clams) if (In(D.At)) OcClamMade(C, Lp(D.At), D.Yaw, D.Scale, n++);
		for (const auto& D : C.D.Urchins)
		{
			if (!In(D.At)) continue;
			// A cluster of purple urchins (the barren's grazers): spined balls on the rock.
			const FVector P = Lp(D.At);
			for (int32 u = 0; u < 5; ++u)
			{
				const FVector Up = P + FVector((B.Rand(u + n) - 0.5f) * 90.f, (B.Rand(u * 3 + n) - 0.5f) * 90.f, 6.f);
				B.Ball(Up, 7.f, OcUrchin(), 0.6f);
				for (int32 s = 0; s < 6; ++s) B.K.Spike(FSurf::Stone(OcUrchin() * 1.2f, 0.5f), Up, FRotator(30.f + s * 10.f, s * 60.f, 0.f).Vector(), 2.f, 12.f);
			}
			++n;
		}
		for (const auto& D : C.D.Mangroves)
		{
			if (!In(D.At)) continue;
			// A red mangrove where the Swamp's estuary creeps in: arching prop roots into the mud, a dense crown. (look round
			// 5: black lollipops; the made trees in thickets)
			const FVector P = Lp(D.At);
			const float S = D.Scale;
			if (OcGenMesh(TEXT("SM_OceanMangrove_A"))) { OcMangrove(C, P, D.Yaw, S, n++, true); continue; }
			for (int32 pr = 0; pr < 7; ++pr)
			{
				const float A = pr / 7.f * 2.f * PI + D.Yaw;
				const FVector Foot = P + FVector(FMath::Cos(A) * 220.f * S, FMath::Sin(A) * 220.f * S, -20.f);
				B.Root({ Foot, Foot + FVector(-FMath::Cos(A) * 80.f, -FMath::Sin(A) * 80.f, 160.f) * S, P + FVector(0, 0, 240.f * S) }, 7.f * S, 9.f * S, OcSRGB(0x5E, 0x4A, 0x3A) * 0.5f, 6);
			}
			B.Limb(P + FVector(0, 0, 230.f * S), P + FVector(0, 0, 420.f * S), 14.f * S, 9.f * S, OcSRGB(0x5E, 0x4A, 0x3A) * 0.5f, 7);
			B.Ball(P + FVector(0, 0, 520.f * S), 220.f * S, OcSRGB(0x3E, 0x5E, 0x2E) * 0.45f, 0.9f, 0.6f);
			B.Box(P + FVector(0, 0, 250.f * S), FVector(25.f, 25.f, 250.f) * S);
		}
	}

	// ------------------------------------------------------------------------------------------------ Hae-won's house

	void HaewonHouse(FOcCtx& C)
	{
		// A stilt house over the Mirror Pool's edge (cook 2.11): a plank floor 2 m up on driftwood stilts braced in X, a
		// porch on the pool side with her lamp, a sailcloth-and-shell-tile roof, nets and lines drying on a rail, a ladder.
		FBuild& B = C.B;
		const float G = B.G(0, 0, 0.f);
		const float Floor = G + 220.f;
		for (int32 sx = -1; sx <= 1; sx += 2) for (int32 sy = -1; sy <= 1; sy += 2)
		{
			const FVector Foot(sx * 260.f, sy * 220.f, B.G(sx * 260.f, sy * 220.f, G) - 40.f);
			B.Limb(Foot, FVector(Foot.X, Foot.Y, Floor), 12.f, 10.f, OcSRGB(0xA8, 0xA3, 0x9A) * 0.5f, 7);
			B.Box(FVector(Foot.X, Foot.Y, (Foot.Z + Floor) * 0.5f), FVector(12.f, 12.f, (Floor - Foot.Z) * 0.5f));
		}
		for (int32 s = -1; s <= 1; s += 2) { B.K.Rod(OcDrift(0.9f), FVector(-260.f, s * 220.f, G + 30.f), FVector(260.f, s * 220.f, Floor - 20.f), 6.f); B.K.Rod(OcDrift(0.9f), FVector(260.f, s * 220.f, G + 30.f), FVector(-260.f, s * 220.f, Floor - 20.f), 6.f); }
		for (int32 p = 0; p < 12; ++p) B.K.Add(OcTimber(0.75f + 0.1f * B.Rand(p)), FVector(780.f, 40.f, 8.f), FVector(80.f, -240.f + p * 42.f, Floor));
		B.Box(FVector(80.f, 0, Floor), FVector(390.f, 250.f, 6.f));
		// The room (-X): driftwood walls with a door to the porch (+X), the roof. (look round 5: a box hut. Walls of grey
		// driftwood boards set upright, each its own width and shade and a little out of true, a window with a shutter
		// propped, corner posts; a thick reed-thatch roof over it; the porch's rail hung with nets and their floats.)
		const auto Board = [&](const FVector& A, const FVector& E, float H, int32 Salt, bool bGapForDoor)
		{
			const FVector D = E - A;
			const float L = float(D.Size2D());
			const FVector U = FVector(D.X, D.Y, 0.f) / FMath::Max(1.f, L);
			const FRotator R(0.f, FMath::RadiansToDegrees(FMath::Atan2(U.Y, U.X)), 0.f);
			for (float S = 0.f; S < L - 4.f;)
			{
				const float W = FMath::Min(L - S, 18.f + 16.f * B.Rand(Salt + int32(S)));
				const float Mid = S + W * 0.5f;
				S += W + 1.5f;
				if (bGapForDoor && FMath::Abs(Mid - L * 0.5f) < 55.f) { B.K.Add(OcDrift(0.7f), FVector(W - 1.f, 9.f, 40.f), A + U * Mid + FVector(0, 0, H - 20.f), R); continue; }
				const float Hb = H - 12.f * B.Rand(Salt + int32(S) * 3);
				const float Tone = 0.62f + 0.35f * B.Rand(Salt + int32(S) * 7);
				B.K.Add(B.Rand(Salt + int32(S) * 11) < 0.15f ? OcTimber(0.7f) : OcDrift(Tone), FVector(W - 1.f, 8.f, Hb), A + U * Mid + FVector(0, 0, Hb * 0.5f), R + FRotator(0.f, 0.f, 1.5f * (B.Rand(Salt + int32(S)) - 0.5f)));
			}
			B.SegBox(A + FVector(0, 0, H * 0.5f), E + FVector(0, 0, H * 0.5f), 6.f, H * 0.5f);
		};
		Board(FVector(-260.f, -230.f, Floor), FVector(-260.f, 230.f, Floor), 240.f, 11, false);
		Board(FVector(-260.f, -230.f, Floor), FVector(130.f, -230.f, Floor), 240.f, 23, false);
		Board(FVector(-260.f, 230.f, Floor), FVector(130.f, 230.f, Floor), 240.f, 37, false);
		Board(FVector(130.f, -230.f, Floor), FVector(130.f, 230.f, Floor), 240.f, 41, true);
		for (int32 cx = 0; cx < 2; ++cx) for (int32 cy = -1; cy <= 1; cy += 2) B.Limb(FVector(cx ? 130.f : -260.f, cy * 230.f, Floor), FVector(cx ? 130.f : -260.f, cy * 230.f, Floor + 250.f), 9.f, 8.f, OcSRGB(0x8A, 0x84, 0x78) * 0.5f, 6);
		// the window on the pool side, its shutter propped open on a stick
		B.K.Add(FSurf::Stone(OcSRGB(0x1A, 0x18, 0x14) * 0.5f, 0.9f), FVector(4.f, 70.f, 60.f), FVector(-60.f, -235.f, Floor + 140.f), FRotator(0.f, 90.f, 0.f));
		B.K.Add(OcDrift(0.75f), FVector(80.f, 6.f, 70.f), FVector(-60.f, -268.f, Floor + 186.f), FRotator(0.f, 0.f, -40.f));
		B.K.Rod(OcDrift(0.6f), FVector(-60.f, -238.f, Floor + 110.f), FVector(-60.f, -290.f, Floor + 160.f), 2.f);
		if (!OcGenPaint(C, TEXT("SM_OceanThatchRoof_A"), FVector(-65.f, 0.f, Floor + 236.f), FRotator::ZeroRotator, FVector(0.68f, 0.95f, 0.9f), false, true, false, 0.f))
			for (int32 s = -1; s <= 1; s += 2) B.K.Add(OcShellTile(), FVector(560.f, 280.f, 10.f), FVector(-90.f, s * 120.f, Floor + 280.f), FRotator(0.f, 0.f, s * 16.f));
		B.Box(FVector(-65.f, 0.f, Floor + 330.f), FVector(240.f, 270.f, 60.f));
		// the gables: boards set upright under the roof's ends, each cut to the pitch (the thatch's underside falls 234 cm
		// over 304 from the ridge)
		for (const float Gx : { -260.f, 130.f })
			for (float Gy = -222.f; Gy <= 222.f; Gy += 24.f)
			{
				const float Top = 236.f + 234.f * (1.f - FMath::Abs(Gy) / 304.f) - 8.f;
				if (Top <= 242.f) continue;
				B.K.Add(OcDrift(0.62f + 0.3f * B.Rand(int32(Gy) + int32(Gx))), FVector(8.f, 22.f, Top - 232.f), FVector(Gx, Gy, Floor + (Top + 232.f) * 0.5f));
			}
		// the nets on the rail, their cork floats; a fish-trap and floats on the deck, fish drying on a line
		// (round 5 second pass: the nets drew as hung cloths) each net a mesh of cords: the cords down from the rail and the
		// knotted rows across them, sagging between the cords, its cork floats along the head rope
		const FSurf Cord = FSurf::Cloth(OcSRGB(0x5A, 0x4C, 0x36) * 0.45f);
		for (int32 n2 = 0; n2 < 3; ++n2)
		{
			const float Y0 = -220.f + n2 * 150.f, Wn = 130.f, Hn = 110.f + 20.f * B.Rand(n2 + 5);
			for (int32 v = 0; v <= 8; ++v)
			{
				const float Yv = Y0 + Wn * v / 8.f;
				const float Sag = 10.f * FMath::Sin(PI * v / 8.f);
				B.K.Rod(Cord, FVector(468.f, Yv, Floor + 100.f), FVector(472.f + Sag * 0.4f, Yv + 6.f * FMath::Sin(v * 1.3f), Floor + 100.f - Hn + Sag), 1.2f);
			}
			for (int32 h = 1; h <= 6; ++h)
			{
				const float Zh = Floor + 100.f - Hn * h / 6.5f;
				for (int32 v = 0; v < 8; ++v)
				{
					const float Ya = Y0 + Wn * v / 8.f, Yb = Y0 + Wn * (v + 1) / 8.f;
					B.K.Rod(Cord, FVector(469.f, Ya, Zh + 6.f * FMath::Sin(PI * v / 8.f) * h / 6.f), FVector(469.f, Yb, Zh + 6.f * FMath::Sin(PI * (v + 1) / 8.f) * h / 6.f - 2.f), 1.f);
				}
			}
			for (int32 f = 0; f < 4; ++f) B.Ball(FVector(472.f, Y0 + 10.f + f * 36.f, Floor + 98.f), 6.f, OcSRGB(0x9A, 0x6E, 0x3A) * 0.5f, 0.9f);
		}
		for (int32 f = 0; f < 3; ++f) B.Ball(FVector(300.f + f * 40.f, 170.f, Floor + 14.f), 12.f, f == 1 ? OcSRGB(0x6E, 0xB0, 0xA0) * 0.45f : OcSRGB(0x9A, 0x6E, 0x3A) * 0.5f, f == 1 ? 0.15f : 0.9f);
		B.K.Add(FSurf::Wood(OcSRGB(0x8A, 0x74, 0x50) * 0.45f), FVector(70.f, 70.f, 50.f), FVector(250.f, -160.f, Floor + 25.f), FRotator(0.f, 20.f, 0.f), EWRLookMesh::Cylinder);
		B.K.Rod(OcNet(), FVector(160.f, -240.f, Floor + 200.f), FVector(160.f, 240.f, Floor + 200.f), 1.f);
		for (int32 f = 0; f < 6; ++f) B.K.Add(FSurf::Stone(OcSRGB(0x8A, 0x86, 0x7A) * 0.45f, 0.6f), FVector(6.f, 14.f, 36.f), FVector(160.f, -180.f + f * 60.f, Floor + 176.f), FRotator(0.f, 0.f, 8.f * (B.Rand(f) - 0.5f)));
		// The porch over the pool: her lamp on a hook, a stool, nets and fishing lines on a rail.
		B.K.Rod(OcDrift(), FVector(460.f, -240.f, Floor + 100.f), FVector(460.f, 240.f, Floor + 100.f), 6.f);

		B.K.Add(OcTimber(0.6f), FVector(40.f, 40.f, 50.f), FVector(380.f, 120.f, Floor + 25.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		B.K.Add(OcBronze(), FVector(26.f, 26.f, 36.f), FVector(420.f, -180.f, Floor + 160.f), FRotator::ZeroRotator, EWRLookMesh::Cylinder);
		B.Lamp(FVector(420.f, -180.f, Floor + 150.f), OcSRGB(0xFF, 0xC8, 0x80), 1600.f, 1200.f);
		for (int32 k = 0; k < 8; ++k) B.K.Add(OcTimber(0.6f), FVector(8.f, 60.f, 6.f), FVector(-290.f, 0, G + 30.f + k * 26.f));
		for (int32 s = -1; s <= 1; s += 2) B.K.Rod(OcTimber(0.6f), FVector(-290.f, s * 30.f, G), FVector(-290.f, s * 30.f, Floor + 20.f), 4.f);
		// Her harpoons on pegs by the door.
		for (int32 h = 0; h < 2; ++h) OcHarpoon(B, FVector(-240.f, -210.f + h * 40.f, Floor + 20.f), FVector(0.05f, 0.f, 1.f), 260.f);
	}

	// ------------------------------------------------------------------------------------------------ dispatch

	void Build(AWROceanScenery* A)
	{
		const FName K = A->Kind;
		const bool bDecor = K == TEXT("decor");
		const float Cull = bDecor ? WRTune(TEXT("oceanWorld.decorCull"), 20000.f) : K == TEXT("pound") || K == TEXT("beacon_stack") || K == TEXT("reef_lighthouse") || K == TEXT("colossus") || K == TEXT("dyke_head") || K == TEXT("long_dyke")
			? WRTune(TEXT("oceanWorld.landmarkCull"), 300000.f) : WRTune(TEXT("oceanWorld.siteCull"), 40000.f);
		FOcCtx C(A, Cull);
		if (K == TEXT("pound")) Pound(C);
		else if (K == TEXT("colossus")) OlColossus(C);
		else if (K == TEXT("beacon_stack")) BeaconStack(C);
		else if (K == TEXT("spouting_horn")) SpoutingHorn(C);
		else if (K == TEXT("dyke_head")) DykeHead(C);
		else if (K == TEXT("long_dyke")) LongDyke(C);
		else if (K == TEXT("reef_lighthouse")) ReefLighthouse(C);
		else if (K == TEXT("bell_tower")) BellTower(C);
		else if (K.ToString().StartsWith(TEXT("shrine_"))) Shrine(C);
		else if (K == TEXT("camp")) Camp(C);
		else if (K == TEXT("runback")) Runback(C);
		else if (K == TEXT("cave_mouth")) CaveMouth(C);
		else if (K == TEXT("cave")) Cave(C);
		else if (K == TEXT("hall")) Hall(C);
		else if (K == TEXT("tsunami_stone")) TsunamiStone(C);
		else if (bDecor) Decor(C);
		else if (K == TEXT("haewon_house")) HaewonHouse(C);
		else if (!Site(C) && !Kit(C))
		{
			UE_LOG(LogWildreach, Warning, TEXT("OCEAN scenery: no builder for %s (%s)"), *K.ToString(), *A->SiteId.ToString());
		}
		C.B.Finish();
		if (A->GetNetMode() == NM_DedicatedServer) return;
		// (11-28 the reef's frame: the look kit's instanced blocks had no reach, so every place's and every decoration
		// cell's blocks were drawn from anywhere on the island, each a draw in every pass: they get the piece's reach;
		// the decoration's small things cast no shadow. oceanWorld.lean 0 puts it back as it was, to measure.)
		if (WRTune(TEXT("oceanWorld.lean"), 1.f) > 0.5f)
		{
			// (a decoration cell under the sea casts no shadow at all: its coral, kelp and clams are seen through the water
			// and its murk, where the sun's shadow of a coral head is lost; on land the scrub and walls keep theirs)
			const bool bSeaCell = bDecor && C.B.G(0.f, 0.f, 0.f) < C.SeaZ() - 250.f;
			for (UActorComponent* Cmp : A->GetComponents())
			{
				if (UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(Cmp))
				{
					int32 S0 = 0, S1 = 0; I->GetCullDistances(S0, S1); if (S1 <= 0) { I->SetCullDistances(0, int32(Cull)); I->SetCachedMaxDrawDistance(Cull); }
					if (bDecor && (bSeaCell || I->GetStaticMesh() == nullptr || !I->GetStaticMesh()->GetName().StartsWith(TEXT("SM_SimpleRock")))) I->SetCastShadow(false);
				}
				else if (bDecor)
				{
					if (UProceduralMeshComponent* P = Cast<UProceduralMeshComponent>(Cmp)) P->SetCastShadow(!bSeaCell && WRTune(TEXT("oceanWorld.decorShadow"), 1.f) > 0.5f);
				}
			}
		}
	}
}

// ------------------------------------------------------------------------------------------------ checks (console)

namespace WROceanSceneryChecks
{
	using namespace WROceanParts;

	/** A piece's group for the checks: the decoration, the caves, the Hall, the landmarks, the hand sites, the kit. */
	const TCHAR* GroupOf(const AWROceanScenery* A)
	{
		const FName K = A->Kind;
		if (K == TEXT("decor")) return TEXT("decor");
		if (K == TEXT("cave")) return TEXT("cave");
		if (K == TEXT("hall")) return TEXT("hall");
		if (K == TEXT("tsunami_stone")) return TEXT("stone");
		static const TCHAR* Marks[] = { TEXT("pound"), TEXT("colossus"), TEXT("beacon_stack"), TEXT("spouting_horn"), TEXT("dyke_head"), TEXT("long_dyke"), TEXT("reef_lighthouse"), TEXT("bell_tower") };
		for (const TCHAR* M : Marks) if (K == M) return TEXT("landmark");
		return A->SiteId.IsNone() ? TEXT("kit") : TEXT("site");
	}

	/** wr.OceanCost: what the Ocean's scenery puts in the scene by group (pieces, instanced parts and their instances,
	 *  procedural meshes and vertices, boxes, lights, shadow casters), and the whole scene's drawn primitives by owner
	 *  class (the draw thread's cost is per primitive and per pass). */
	void Cost(const TArray<FString>& Args, UWorld* World)
	{
		struct FCount { int32 Actors = 0, Ism = 0, IsmNoCull = 0, Pmc = 0, Sm = 0, Boxes = 0, Lights = 0, Shadow = 0; int64 Inst = 0, Verts = 0; };
		TMap<FString, FCount> By;
		for (TActorIterator<AWROceanScenery> It(World); It; ++It)
		{
			FCount& Cn = By.FindOrAdd(GroupOf(*It));
			++Cn.Actors;
			for (UActorComponent* Cmp : It->GetComponents())
			{
				if (UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(Cmp)) { ++Cn.Ism; Cn.Inst += I->GetInstanceCount(); int32 S0 = 0, S1 = 0; I->GetCullDistances(S0, S1); Cn.IsmNoCull += S1 <= 0 && I->CachedMaxDrawDistance <= 0.f; Cn.Shadow += I->CastShadow; }
				else if (UProceduralMeshComponent* P = Cast<UProceduralMeshComponent>(Cmp)) { ++Cn.Pmc; for (int32 s = 0; s < P->GetNumSections(); ++s) if (const FProcMeshSection* Sec = P->GetProcMeshSection(s)) Cn.Verts += Sec->ProcVertexBuffer.Num(); Cn.Shadow += P->CastShadow; }
				else if (UStaticMeshComponent* S = Cast<UStaticMeshComponent>(Cmp)) { ++Cn.Sm; Cn.Shadow += S->CastShadow; }
				else if (Cast<UBoxComponent>(Cmp)) ++Cn.Boxes;
				else if (Cast<ULightComponent>(Cmp)) ++Cn.Lights;
			}
		}
		for (const TPair<FString, FCount>& P : By)
		{
			const FCount& Cn = P.Value;
			UE_LOG(LogWildreach, Log, TEXT("OCEANCOST %s: %d pieces, %d instanced parts (%d without reach) %lld instances, %d code meshes %lld verts, %d static meshes, %d boxes, %d lights, %d shadow casters"),
				*P.Key, Cn.Actors, Cn.Ism, Cn.IsmNoCull, Cn.Inst, Cn.Pmc, Cn.Verts, Cn.Sm, Cn.Boxes, Cn.Lights, Cn.Shadow);
		}
		// The whole scene: primitives with a proxy (drawn or culled per view), by their owner's class.
		struct FPrim { int32 N = 0, Visible = 0, Shadow = 0; int64 Inst = 0; };
		TMap<FString, FPrim> Prims;
		for (TObjectIterator<UPrimitiveComponent> It; It; ++It)
		{
			UPrimitiveComponent* P = *It;
			if (!P || P->GetWorld() != World || !P->IsRegistered() || !P->SceneProxy) continue;
			const AActor* O = P->GetOwner();
			FPrim& F = Prims.FindOrAdd(FString::Printf(TEXT("%s/%s"), O ? *O->GetClass()->GetName() : TEXT("-"), *P->GetClass()->GetName()));
			++F.N;
			F.Visible += P->IsVisible() && !P->bHiddenInGame && !(O && O->IsHidden());
			F.Shadow += P->CastShadow && P->IsVisible();
			if (const UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(P)) F.Inst += I->GetInstanceCount();
		}
		Prims.ValueSort([](const FPrim& A, const FPrim& B) { return A.Visible > B.Visible; });
		int32 n = 0, All = 0;
		for (const TPair<FString, FPrim>& P : Prims) All += P.Value.Visible;
		UE_LOG(LogWildreach, Log, TEXT("OCEANCOST scene: %d visible primitives with proxies"), All);
		for (const TPair<FString, FPrim>& P : Prims)
		{
			if (n++ >= 30) break;
			UE_LOG(LogWildreach, Log, TEXT("OCEANCOST prims %s: %d (%d visible, %d shadow casters, %lld instances)"), *P.Key, P.Value.N, P.Value.Visible, P.Value.Shadow, P.Value.Inst);
		}
	}

	/** wr.OceanHide <group | class:Name | none>: hide the Ocean's pieces of a group (decor, kit, site, landmark, cave,
	 *  hall, stone, all) or any actors whose class name holds Name, to see what the frame spends on them. */
	void Hide(const TArray<FString>& Args, UWorld* World)
	{
		const FString What = Args.Num() ? Args[0] : TEXT("none");
		int32 n = 0;
		if (What.StartsWith(TEXT("class:")))
		{
			const FString Cls = What.Mid(6);
			for (TActorIterator<AActor> It(World); It; ++It) if (It->GetClass()->GetName().Contains(Cls)) { It->SetActorHiddenInGame(!It->IsHidden()); ++n; }
		}
		else
		{
			for (TActorIterator<AWROceanScenery> It(World); It; ++It)
			{
				const bool bHide = What != TEXT("none") && (What == TEXT("all") || What == GroupOf(*It));
				if (It->IsHidden() != bHide) { It->SetActorHiddenInGame(bHide); ++n; }
			}
		}
		UE_LOG(LogWildreach, Log, TEXT("OCEANHIDE %s: %d actors changed"), *What, n);
	}

	/** wr.OceanPass: sweeps a body (a capsule a little smaller than a survivor's) along every way the caves, the Hall and
	 *  the Pound's stairs were built to let through, logging each clear or what stops it. */
	void Pass(const TArray<FString>& Args, UWorld* World)
	{
		int32 Clear = 0, Blocked = 0;
		FCollisionQueryParams Q(TEXT("OceanPass"), false);
		for (TActorIterator<APawn> It(World); It; ++It) Q.AddIgnoredActor(*It);
		const FCollisionShape Body = FCollisionShape::MakeCapsule(30.f, 55.f);
		for (const TPair<TWeakObjectPtr<AActor>, TArray<FVector>>& W : OcWays())
		{
			const AWROceanScenery* A = Cast<AWROceanScenery>(W.Key.Get());
			if (!A || A->GetWorld() != World) continue;
			for (int32 i = 0; i + 1 < W.Value.Num(); i += 2)
			{
				FHitResult Hit;
				const FVector Lift(0, 0, 25.f);
				const bool bHit = World->SweepSingleByChannel(Hit, W.Value[i] + Lift, W.Value[i + 1] + Lift, FQuat::Identity, ECC_Pawn, Body, Q);
				const FString Name = FString::Printf(TEXT("%s %s way %d"), *A->Kind.ToString(), *A->SiteId.ToString(), i / 2);
				if (!bHit) { ++Clear; UE_LOG(LogWildreach, Log, TEXT("OCEANPASS %s clear (%.0f m)"), *Name, FVector::Dist(W.Value[i], W.Value[i + 1]) / 100.f); continue; }
				++Blocked;
				const UPrimitiveComponent* Hc = Hit.GetComponent();
				const AActor* Ho = Hit.GetActor();
				UE_LOG(LogWildreach, Log, TEXT("OCEANPASS %s BLOCKED %.0f m along by %s %s (%s) at %s"), *Name, Hit.Distance / 100.f, Ho ? *Ho->GetClass()->GetName() : TEXT("-"),
					Ho ? *Ho->GetName() : TEXT("-"), Hc ? *Hc->GetClass()->GetName() : TEXT("-"), *Hit.ImpactPoint.ToCompactString());
			}
		}
		UE_LOG(LogWildreach, Log, TEXT("OCEANPASS %d clear, %d blocked"), Clear, Blocked);
	}

	FAutoConsoleCommandWithWorldAndArgs CostCommand(TEXT("wr.OceanCost"), TEXT("Log what the Ocean's scenery puts in the scene by group, and the scene's primitives by owner class."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Cost));
	FAutoConsoleCommandWithWorldAndArgs HideCommand(TEXT("wr.OceanHide"), TEXT("wr.OceanHide <decor|kit|site|landmark|cave|hall|stone|all|none|class:Name>: hide part of the Ocean's scenery (or actors of a class) to measure it."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Hide));
	FAutoConsoleCommandWithWorldAndArgs PassCommand(TEXT("wr.OceanPass"), TEXT("Sweep a body along every way through the Ocean's caves, the Drowned Hall and the Pound's stairs, logging what blocks."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Pass));
}
