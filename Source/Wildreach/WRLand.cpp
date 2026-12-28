// Runtime lands (cooks/build-biome-void.md 2.1-2.3). The ground is a pure function of the world-map's metres: a base
// height from the distance to the Spine crest (the world-map's band rule), coast falloff into the sea, low noise, then
// the data's features (the Great Rift's hole, the Severance gorge, the viaduct's ravine, flattened courts, the Gauntlet
// Road's even grade). Every machine computes the same ground, so nothing about it is sent or saved; it is built in
// time-sliced chunks so no frame hitches.
#include "WRLand.h"
#include "WRVoidWorld.h"
#include "Wildreach.h"
#include "WRLandSites.h"
#include "WRLandThings.h"
#include "WRVoid.h"
#include "WRTuning.h"
#include "WRFarm.h"
#include "WRSocial.h"
#include "WRCrafting.h"
#include "WRSurvival.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Compression.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	float LNum(const TSharedPtr<FJsonObject>& O, const TCHAR* Key, float Fallback)
	{
		double V = 0.0;
		return O.IsValid() && O->TryGetNumberField(Key, V) ? float(V) : Fallback;
	}

	TArray<FVector2D> LLine(const TSharedPtr<FJsonObject>& O, const TCHAR* Key)
	{
		TArray<FVector2D> Out;
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (O.IsValid() && O->TryGetArrayField(Key, A))
		{
			for (const TSharedPtr<FJsonValue>& V : *A) Out.Add(WRLand::Vec2(V));
		}
		return Out;
	}

	bool InPoly(const FVector2D& P, const TArray<FVector2D>& Poly)
	{
		bool bIn = false;
		for (int32 i = 0, j = Poly.Num() - 1; i < Poly.Num(); j = i++)
		{
			const FVector2D& A = Poly[i];
			const FVector2D& B = Poly[j];
			if (((A.Y > P.Y) != (B.Y > P.Y)) && (P.X < (B.X - A.X) * (P.Y - A.Y) / (B.Y - A.Y) + A.X)) bIn = !bIn;
		}
		return bIn;
	}

	float Smooth(float E0, float E1, float X)
	{
		if (FMath::IsNearlyEqual(E0, E1)) return X < E0 ? 0.f : 1.f;
		const float T = FMath::Clamp((X - E0) / (E1 - E0), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	uint32 HashI(int32 X, int32 Y, int32 Seed)
	{
		uint32 H = uint32(X) * 0x8da6b343u ^ uint32(Y) * 0xd8163841u ^ uint32(Seed) * 0xcb1ab31fu;
		H ^= H >> 13; H *= 0x5bd1e995u; H ^= H >> 15;
		return H;
	}

	FString& CurrentMapRef()
	{
		static FString Map;
		return Map;
	}

	void WRLandFinishContent();

	TArray<FWRLandDef>& Registry()
	{
		static TArray<FWRLandDef> Lands;
		static bool bLoaded = false;
		if (!bLoaded)
		{
			bLoaded = true;
			const FString Dir = FPaths::Combine(FWRTuning::DataDir(), TEXT("lands"));
			TArray<FString> Files;
			IFileManager::Get().FindFiles(Files, *FPaths::Combine(Dir, TEXT("*.json")), true, false);
			Files.Sort();
			for (const FString& File : Files)
			{
				FString Text;
				TSharedPtr<FJsonObject> J;
				if (FFileHelper::LoadFileToString(Text, *FPaths::Combine(Dir, File)))
				{
					const TSharedRef<TJsonReader<>> R = TJsonReaderFactory<>::Create(Text);
					FJsonSerializer::Deserialize(R, J);
				}
				FWRLandDef Def;
				if (J.IsValid() && Def.Parse(J)) Lands.Add(MoveTemp(Def));
				else UE_LOG(LogWildreach, Error, TEXT("LAND could not load %s"), *File);
			}
			// The content lands a map brings by its own file (slice 9, the round island: the Wasteland's
			// Data/wildreach_wasteland.json): for each map's own land, each biome of its zones whose Old Island land is a
			// function land (no heightfield: all its content lives in its land file), Data/<map>_<biome>.json when it says
			// "groundFrom". Added last, so every land above keeps its place in the list (the first land of a map is its
			// ground); live only on its map (WRLand::IsLive). Its id is the Old Island land's and the map's, so the Old
			// Island's land keeps "wasteland" on every map.
			TArray<FWRLandDef> Content;
			for (const FWRLandDef& L : Lands)
			{
				if (L.Map.IsEmpty() || L.ZoneBiomes.Num() == 0) continue;
				const FString Short = L.Map.StartsWith(TEXT("L_")) ? L.Map.Mid(2).ToLower() : L.Map.ToLower();
				TSet<FName> Biomes;
				for (const TPair<TCHAR, FName>& ZB : L.ZoneBiomes) Biomes.Add(ZB.Value);
				for (const FName& B : Biomes)
				{
					const bool bFunctionLand = Lands.ContainsByPredicate([B](const FWRLandDef& O)
					{
						return O.Map.IsEmpty() && O.Biome == B && O.Json.IsValid() && !O.Json->HasField(TEXT("heightfield"));
					});
					if (!bFunctionLand) continue;
					const FString Path = FPaths::Combine(FWRTuning::DataDir(), Short + TEXT("_") + B.ToString() + TEXT(".json"));
					FString Text;
					TSharedPtr<FJsonObject> J;
					if (!FFileHelper::LoadFileToString(Text, *Path)) continue;
					const TSharedRef<TJsonReader<>> R = TJsonReaderFactory<>::Create(Text);
					FJsonSerializer::Deserialize(R, J);
					if (!J.IsValid() || !J->HasField(TEXT("groundFrom"))) continue;
					FWRLandDef Def;
					if (!Def.Parse(J))
					{
						UE_LOG(LogWildreach, Error, TEXT("LAND could not load the content land %s"), *Path);
						continue;
					}
					Def.MovedFrom = Def.Id;
					Def.Id = FName(*FString::Printf(TEXT("%s_%s"), *Def.Id.ToString(), *Short));
					Content.Add(MoveTemp(Def));
				}
			}
			for (FWRLandDef& C : Content) Lands.Add(MoveTemp(C));
			// (the list is whole now: a content land whose ground land's samples are already read finishes here)
			WRLandFinishContent();
		}
		return Lands;
	}

	void WRLandFinishContent()
	{
		// Every content land still waiting whose ground land's samples are read: its features' levels, its coast, its turn.
		for (FWRLandDef& D : Registry())
		{
			if (!D.bContentPending) continue;
			const FWRLandDef* G = Registry().FindByPredicate([&D](const FWRLandDef& O) { return O.Id == D.GroundFrom; });
			if (G && G->bHeightfield && G->HfN > 1) D.FinishContent(*G);
		}
	}
}

// A heightfield land's parsing (the Ancient forest, cooks/build-biome-forest.md 2.1-2.3): its samples file, zone grid,
// surface classes, colour bands and underground places. Named apart from the anonymous helpers above (unity builds).
namespace WRLandHfImpl
{
	/** "layers": { "litter": .., "moss": .., "soil": .., "grass": .., "stones": .., "sand": .. } into the six weights. */
	bool LLayers(const TSharedPtr<FJsonObject>& O, float Out[6])
	{
		const TSharedPtr<FJsonObject>* L = nullptr;
		if (!O.IsValid() || !O->TryGetObjectField(TEXT("layers"), L)) return false;
		static const TCHAR* Names[6] = { TEXT("litter"), TEXT("moss"), TEXT("soil"), TEXT("grass"), TEXT("stones"), TEXT("sand") };
		float Sum = 0.f;
		for (int32 k = 0; k < 6; ++k)
		{
			double V = 0.0;
			(*L)->TryGetNumberField(Names[k], V);
			Out[k] = FMath::Max(0.f, float(V));
			Sum += Out[k];
		}
		if (Sum <= 0.f) return false;
		for (int32 k = 0; k < 6; ++k) Out[k] /= Sum;
		return true;
	}

	void LSpeck(const TSharedPtr<FJsonObject>& O, TArray<FLinearColor>& OutColours, float& OutAmount, float& OutScale)
	{
		const TSharedPtr<FJsonObject>* S = nullptr;
		if (!O.IsValid() || !O->TryGetObjectField(TEXT("speck"), S)) return;
		const TArray<TSharedPtr<FJsonValue>>* Cols = nullptr;
		if ((*S)->TryGetArrayField(TEXT("colors"), Cols))
		{
			for (const TSharedPtr<FJsonValue>& V : *Cols)
			{
				const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
				if (V->TryGetArray(A) && A->Num() >= 3) OutColours.Add(FLinearColor(FColor(uint8((*A)[0]->AsNumber()), uint8((*A)[1]->AsNumber()), uint8((*A)[2]->AsNumber()))));
			}
		}
		OutAmount = LNum(*S, TEXT("amount"), 0.f);
		OutScale = FMath::Max(0.5f, LNum(*S, TEXT("scale"), 5.f));
	}

	void ParseHeightfield(FWRLandDef& D, const TSharedPtr<FJsonObject>& J, const TSharedPtr<FJsonObject>& Hf)
	{
		FString File;
		if (!Hf->TryGetStringField(TEXT("file"), File)) return;
		TArray<uint8> Bytes;
		const FString Path = FPaths::Combine(FWRTuning::DataDir(), TEXT("lands"), File);
		if (!FFileHelper::LoadFileToArray(Bytes, *Path))
		{
			UE_LOG(LogWildreach, Error, TEXT("LAND %s: its heightfield %s is missing"), *D.Id.ToString(), *Path);
			return;
		}
		// A packed file (the round island's: "compressed": "zlib", "rawBytes" its unpacked size).
		FString Packing;
		if (Hf->TryGetStringField(TEXT("compressed"), Packing) && Packing == TEXT("zlib"))
		{
			// (Read as a whole number: a float can't hold 32,689,803 exactly.)
			int64 RawBytes64 = 0;
			Hf->TryGetNumberField(TEXT("rawBytes"), RawBytes64);
			const int32 RawBytes = int32(RawBytes64);
			TArray<uint8> Raw;
			Raw.SetNumUninitialized(FMath::Max(0, RawBytes));
			if (RawBytes <= 0 || !FCompression::UncompressMemory(NAME_Zlib, Raw.GetData(), RawBytes, Bytes.GetData(), Bytes.Num()))
			{
				UE_LOG(LogWildreach, Error, TEXT("LAND %s: its heightfield %s would not unpack"), *D.Id.ToString(), *Path);
				return;
			}
			Bytes = MoveTemp(Raw);
		}
		D.HfOrigin = FVector2D(LNum(Hf, TEXT("x0"), 0.f), LNum(Hf, TEXT("y0"), 0.f));
		D.HfStep = FMath::Max(0.5f, LNum(Hf, TEXT("step"), 4.f));
		D.HfN = int32(LNum(Hf, TEXT("samples"), 0.f));
		D.HfUnits = FMath::Max(1.f, LNum(Hf, TEXT("unitsPerMetre"), 16.f));
		D.HfOffset = LNum(Hf, TEXT("offset"), 32768.f);
		const int64 Count = int64(D.HfN) * D.HfN;
		bool bSurface = false;
		Hf->TryGetBoolField(TEXT("surface"), bSurface);
		if (D.HfN < 2 || Bytes.Num() < Count * 2 + (bSurface ? Count : 0))
		{
			UE_LOG(LogWildreach, Error, TEXT("LAND %s: %s holds %d bytes, not %d samples"), *D.Id.ToString(), *File, Bytes.Num(), D.HfN);
			D.HfN = 0;
			return;
		}
		// Little-endian uint16 heights row by row (the file is written that way on every platform we ship).
		D.HfHeights.SetNumUninitialized(int32(Count));
		for (int64 k = 0; k < Count; ++k) D.HfHeights[int32(k)] = uint16(Bytes[int32(k * 2)]) | (uint16(Bytes[int32(k * 2 + 1)]) << 8);
		if (bSurface) D.HfSurface = TArray<uint8>(Bytes.GetData() + Count * 2, int32(Count));
		// The sea floor falls away over the heightfield's last band ("edgeFall": [band m, depth m]). The ground stops at its
		// edge, and where its floor was still shallow there the clear water showed a straight-edged shelf with nothing past
		// it, a slab on the sea from the Eyrie (12-07). Underwater samples only, eased down toward the depth; land never moves.
		if (const TArray<TSharedPtr<FJsonValue>>* EF = nullptr; J->TryGetArrayField(TEXT("edgeFall"), EF) && EF->Num() >= 2)
		{
			const float Band = FMath::Max(D.HfStep, float((*EF)[0]->AsNumber()));
			const float Deep = float((*EF)[1]->AsNumber());
			const int32 N = D.HfN, In = FMath::Min(N / 2, FMath::CeilToInt(Band / D.HfStep));
			int32 Lowered = 0;
			const auto Fall = [&](int32 i, int32 j)
			{
				const int32 Edge = FMath::Min(FMath::Min(i, j), FMath::Min(N - 1 - i, N - 1 - j));
				if (Edge >= In) return;
				uint16& U = D.HfHeights[j * N + i];
				const float H = (float(U) - D.HfOffset) / D.HfUnits;
				if (H >= 0.f || Deep >= H) return;
				const float T = 1.f - float(Edge) / float(In);
				const float S = T * T * (3.f - 2.f * T);
				U = uint16(FMath::Clamp(FMath::RoundToInt(D.HfOffset + FMath::Lerp(H, Deep, S) * D.HfUnits), 0, 65535));
				++Lowered;
			};
			for (int32 j = 0; j < N; ++j)
			{
				if (j < In || j >= N - In) { for (int32 i = 0; i < N; ++i) Fall(i, j); }
				else { for (int32 i = 0; i < In; ++i) { Fall(i, j); Fall(N - 1 - i, j); } }
			}
			UE_LOG(LogWildreach, Log, TEXT("LAND %s: the sea floor falls to %.0f m over its last %.0f m (%d samples)"), *D.Id.ToString(), Deep, Band, Lowered);
			D.EdgeBand = Band;
			D.EdgeDeep = Deep;
		}
		D.bHeightfield = true;
		const float Span = (D.HfN - 1) * D.HfStep;
		D.MapBox = FBox2D(D.HfOrigin, D.HfOrigin + FVector2D(Span, Span));
		D.OwnFromY = LNum(J, TEXT("ownFromY"), -1.0e9f);
		const TSharedPtr<FJsonObject>* G = nullptr;
		if (J->TryGetObjectField(TEXT("zoneGrid"), G))
		{
			D.GridOrigin = FVector2D(LNum(*G, TEXT("x0"), D.HfOrigin.X), LNum(*G, TEXT("y0"), D.HfOrigin.Y));
			D.GridCell = FMath::Max(1.f, LNum(*G, TEXT("cell"), 16.f));
			D.GridW = int32(LNum(*G, TEXT("width"), 0.f));
			D.GridH = int32(LNum(*G, TEXT("height"), 0.f));
			const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
			if ((*G)->TryGetArrayField(TEXT("rows"), Rows)) for (const TSharedPtr<FJsonValue>& V : *Rows) D.GridRows.Add(V->AsString());
			D.GridH = FMath::Min(D.GridH, D.GridRows.Num());
		}
		D.ZoneBlend = LNum(J, TEXT("zoneBlend"), 45.f);
		if (const TSharedPtr<FJsonObject>* GP = nullptr; J->TryGetObjectField(TEXT("groundPatch"), GP))
		{
			D.PatchScale = FMath::Max(4.f, LNum(*GP, TEXT("scale"), 34.f));
			D.PatchSoft = FMath::Max(0.f, LNum(*GP, TEXT("soft"), 0.f));
			D.bFarBlend = LNum(*GP, TEXT("farBlend"), 0.f) > 0.f;
		}
		if (const TArray<TSharedPtr<FJsonValue>>* DM = nullptr; J->TryGetArrayField(TEXT("dampMoss"), DM) && DM->Num() >= 2)
		{
			D.DampReach = FMath::Clamp(int32((*DM)[0]->AsNumber()), 0, 3);
			D.DampMost = FMath::Clamp(float((*DM)[1]->AsNumber()), 0.f, 1.f);
		}
		if (const TSharedPtr<FJsonObject>* WS = nullptr; J->TryGetObjectField(TEXT("wetShore"), WS))
		{
			D.WetSea = LNum(*WS, TEXT("sea"), 0.f);
			D.WetLake = LNum(*WS, TEXT("lake"), 0.f);
			D.WetDark = LNum(*WS, TEXT("dark"), 0.7f);
			D.WetShown = LNum(*WS, TEXT("shown"), 0.f);
			const TSharedPtr<FJsonObject>* Lk = nullptr;
			const TArray<TSharedPtr<FJsonValue>>* Outline = nullptr;
			if (D.WetLake > 0.f && J->TryGetObjectField(TEXT("lake"), Lk) && (*Lk)->TryGetArrayField(TEXT("outline"), Outline))
			{
				D.LakeLevel = LNum(*Lk, TEXT("level"), 0.f);
				for (const TSharedPtr<FJsonValue>& P : *Outline) D.LakeBox += WRLand::Vec2(P);
				D.LakeBox = D.LakeBox.ExpandBy(30.f);
			}
		}
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (J->TryGetArrayField(TEXT("surfaces"), A))
		{
			for (const TSharedPtr<FJsonValue>& V : *A)
			{
				const TSharedPtr<FJsonObject> O = V->AsObject();
				if (!O.IsValid()) continue;
				FWRLandSurface& S = D.Surfaces.AddDefaulted_GetRef();
				S.Class = uint8(LNum(O, TEXT("class"), 0.f));
				S.Color = WRLand::Colour(O, TEXT("color"), FColor(128, 120, 100));
				S.Rough = LNum(O, TEXT("rough"), 0.9f);
				LSpeck(O, S.Speck, S.SpeckAmount, S.SpeckScale);
				S.bLayers = LLayers(O, S.Layers);
				S.bSoft = LNum(O, TEXT("soft"), 0.f) > 0.f;
				S.SoftScale = FMath::Clamp(LNum(O, TEXT("soft"), 1.f), 0.05f, 1.f);
			}
			D.SurfaceIndex.Init(-1, 256);
			for (int32 s = 0; s < D.Surfaces.Num(); ++s) if (D.SurfaceIndex[D.Surfaces[s].Class] < 0) D.SurfaceIndex[D.Surfaces[s].Class] = int16(s);
		}
		D.SurfaceBlend = FMath::Max(0.f, LNum(J, TEXT("surfaceBlend"), 0.f));
		if (J->TryGetArrayField(TEXT("bands"), A))
		{
			for (const TSharedPtr<FJsonValue>& V : *A)
			{
				const TSharedPtr<FJsonObject> O = V->AsObject();
				if (!O.IsValid()) continue;
				FWRLandBand& B = D.Bands.AddDefaulted_GetRef();
				B.Y0 = LNum(O, TEXT("y0"), 0.f);
				B.Y1 = LNum(O, TEXT("y1"), 0.f);
				B.Amount = LNum(O, TEXT("amount"), 0.f);
				B.NoiseM = FMath::Max(1.f, LNum(O, TEXT("noise"), 30.f));
				B.Color = WRLand::Colour(O, TEXT("color"), FColor::White);
			}
		}
		const TSharedPtr<FJsonObject>* SR = nullptr;
		if (J->TryGetObjectField(TEXT("slopeRock"), SR) && (*SR)->HasField(TEXT("ledge"))) D.LedgeColor = WRLand::Colour(*SR, TEXT("ledge"), FColor(78, 107, 42));
		const TSharedPtr<FJsonObject>* U = nullptr;
		if (J->TryGetObjectField(TEXT("underground"), U))
		{
			(*U)->TryGetStringField(TEXT("letters"), D.UndergroundLetters);
			if ((*U)->TryGetArrayField(TEXT("ways"), A))
			{
				for (const TSharedPtr<FJsonValue>& V : *A)
				{
					const TArray<TSharedPtr<FJsonValue>>* W = nullptr;
					if (V->TryGetArray(W) && W->Num() >= 5)
					{
						D.UndergroundWays.Add(FVector4f(float((*W)[0]->AsNumber()), float((*W)[1]->AsNumber()), float((*W)[2]->AsNumber()), float((*W)[3]->AsNumber())));
						D.UndergroundRadii.Add(float((*W)[4]->AsNumber()));
					}
				}
			}
		}
		D.BuildFirst = LLine(J, TEXT("buildFirst"));
		if (J->TryGetArrayField(TEXT("crevasses"), A))
		{
			for (const TSharedPtr<FJsonValue>& V : *A)
			{
				const TSharedPtr<FJsonObject> O = V->AsObject();
				if (!O.IsValid()) continue;
				FWRLandCrevasses& F = D.Crevasses.AddDefaulted_GetRef();
				FString S;
				if (O->TryGetStringField(TEXT("id"), S)) F.Id = FName(*S);
				const auto V2 = [&O](const TCHAR* Key, const FVector2D& Def)
				{
					const TArray<TSharedPtr<FJsonValue>>* X = nullptr;
					return O->TryGetArrayField(Key, X) && X->Num() >= 2 ? FVector2D((*X)[0]->AsNumber(), (*X)[1]->AsNumber()) : Def;
				};
				F.At = V2(TEXT("at"), FVector2D::ZeroVector);
				F.U = V2(TEXT("u"), FVector2D(1.f, 0.f));
				F.V = V2(TEXT("v"), FVector2D(0.f, 1.f));
				const TArray<TSharedPtr<FJsonValue>>* Sl = nullptr;
				if (O->TryGetArrayField(TEXT("slots"), Sl))
				{
					for (const TSharedPtr<FJsonValue>& SV : *Sl)
					{
						const TArray<TSharedPtr<FJsonValue>>* X = nullptr;
						if (!SV->TryGetArray(X) || X->Num() < 6) continue;
						FWRLandCrevasses::FSlot& T = F.Slots.AddDefaulted_GetRef();
						T.C = FVector2D((*X)[0]->AsNumber(), (*X)[1]->AsNumber());
						T.HalfLen = float((*X)[2]->AsNumber());
						T.HalfW = float((*X)[3]->AsNumber());
						T.Depth = float((*X)[4]->AsNumber());
						T.Ramp = float((*X)[5]->AsNumber());
					}
				}
			}
		}
		if (J->TryGetArrayField(TEXT("caves"), A))
		{
			const auto Num = [](const TArray<TSharedPtr<FJsonValue>>& X, int32 i) { return X.IsValidIndex(i) ? float(X[i]->AsNumber()) : 0.f; };
			const auto V3 = [&Num](const TArray<TSharedPtr<FJsonValue>>& X) { return FVector(Num(X, 0), Num(X, 1), Num(X, 2)); };
			for (const TSharedPtr<FJsonValue>& V : *A)
			{
				const TSharedPtr<FJsonObject> O = V->AsObject();
				if (!O.IsValid()) continue;
				FWRLandCave& C = D.Caves.AddDefaulted_GetRef();
				FString S;
				if (O->TryGetStringField(TEXT("id"), S)) C.Id = FName(*S);
				if (O->TryGetStringField(TEXT("biome"), S)) C.Biome = FName(*S);
				O->TryGetStringField(TEXT("name"), C.Name);
				if (O->TryGetStringField(TEXT("site"), S)) C.Site = FName(*S);
				C.bRoom = O->HasField(TEXT("room"));
				O->TryGetBoolField(TEXT("cavern"), C.bCavern);
				const TArray<TSharedPtr<FJsonValue>>* X = nullptr;
				if (O->TryGetArrayField(TEXT("dir"), X)) C.Dir = FVector2D(V3(*X)).GetSafeNormal();
				if (O->TryGetArrayField(TEXT("mouth"), X)) C.Mouth = V3(*X);
				if (O->TryGetArrayField(TEXT("hall"), X)) C.Hall = V3(*X);
				if (O->TryGetArrayField(TEXT("shapes"), X)) for (const TSharedPtr<FJsonValue>& SV : *X)
				{
					const TSharedPtr<FJsonObject> SO = SV->AsObject();
					if (!SO.IsValid()) continue;
					FWRLandCaveShape Sh;
					FString K;
					SO->TryGetStringField(TEXT("k"), K);
					if (SO->TryGetStringField(TEXT("role"), S)) Sh.Role = FName(*S);
					const TArray<TSharedPtr<FJsonValue>>* Y = nullptr;
					if ((K == TEXT("tube") || K == TEXT("fill")) && SO->TryGetArrayField(TEXT("p"), Y))
					{
						const bool bFill = K == TEXT("fill");
						Sh.Kind = bFill ? 4 : 0;
						for (const TSharedPtr<FJsonValue>& PV : *Y)
						{
							const TArray<TSharedPtr<FJsonValue>>* Q = nullptr;
							if (!PV->TryGetArray(Q)) continue;
							Sh.P.Add(FVector4f(Num(*Q, 0), Num(*Q, 1), Num(*Q, 2), Num(*Q, 3)));
							Sh.PH.Add(Num(*Q, 4));
							const float W = Num(*Q, 3) + 1.f;
							if (bFill) { Sh.Box += FVector(Num(*Q, 0), Num(*Q, 1), Num(*Q, 2)); continue; }
							Sh.Box += FVector(Num(*Q, 0) - W, Num(*Q, 1) - W, Num(*Q, 2) - 0.5f);
							Sh.Box += FVector(Num(*Q, 0) + W, Num(*Q, 1) + W, Num(*Q, 2) + Num(*Q, 4) + 0.5f);
						}
						if (Sh.P.Num() < 2) continue;
					}
					else if (K == TEXT("hall"))
					{
						Sh.Kind = 1;
						if (SO->TryGetArrayField(TEXT("c"), Y)) Sh.C = V3(*Y);
						if (SO->TryGetArrayField(TEXT("r"), Y)) Sh.R = FVector2D(Num(*Y, 0), Num(*Y, 1));
						Sh.Yaw = float(SO->GetNumberField(TEXT("yaw")));
						Sh.H = float(SO->GetNumberField(TEXT("h")));
						const float Rm = FMath::Max(Sh.R.X, Sh.R.Y) + 0.5f;
						Sh.Box = FBox(Sh.C - FVector(Rm, Rm, 0.5f), Sh.C + FVector(Rm, Rm, Sh.H + 0.5f));
					}
					else if (K == TEXT("shaft"))
					{
						Sh.Kind = 2;
						if (SO->TryGetArrayField(TEXT("c"), Y)) Sh.C = FVector(Num(*Y, 0), Num(*Y, 1), 0.f);
						Sh.R = FVector2D(float(SO->GetNumberField(TEXT("r"))), 0.f);
						if (SO->TryGetArrayField(TEXT("z"), Y)) { Sh.Z0 = Num(*Y, 0); Sh.Z1 = Num(*Y, 1); }
						if (SO->TryGetArrayField(TEXT("talus"), Y) && Y->Num() >= 3) Sh.Talus = FVector(Num(*Y, 0), Num(*Y, 1), Num(*Y, 2));
						Sh.Box = FBox(FVector(Sh.C.X - Sh.R.X - 0.5f, Sh.C.Y - Sh.R.X - 0.5f, Sh.Z0 - 0.5f), FVector(Sh.C.X + Sh.R.X + 0.5f, Sh.C.Y + Sh.R.X + 0.5f, Sh.Z1 + 0.5f));
					}
					else if (K == TEXT("dish"))
					{
						Sh.Kind = 3;
						if (SO->TryGetArrayField(TEXT("c"), Y)) Sh.C = V3(*Y);
						if (SO->TryGetArrayField(TEXT("r"), Y)) Sh.R = FVector2D(Num(*Y, 0), Num(*Y, 1));
						Sh.Yaw = float(SO->GetNumberField(TEXT("yaw")));
						Sh.H = float(SO->GetNumberField(TEXT("d")));
						const float Rm = FMath::Max(Sh.R.X, Sh.R.Y) + 0.5f;
						Sh.Box = FBox(Sh.C - FVector(Rm, Rm, Sh.H + 0.5f), Sh.C + FVector(Rm, Rm, 0.6f));
					}
					else if (K == TEXT("pillar"))
					{
						Sh.Kind = 5;
						if (SO->TryGetArrayField(TEXT("c"), Y)) Sh.C = FVector(Num(*Y, 0), Num(*Y, 1), 0.f);
						Sh.R = FVector2D(float(SO->GetNumberField(TEXT("r"))), 0.f);
						if (SO->TryGetArrayField(TEXT("z"), Y)) { Sh.Z0 = Num(*Y, 0); Sh.Z1 = Num(*Y, 1); }
						Sh.Box = FBox(FVector(Sh.C.X, Sh.C.Y, Sh.Z0), FVector(Sh.C.X, Sh.C.Y, Sh.Z1));
					}
					else continue;
					C.Shapes.Add(MoveTemp(Sh));
				}
				if (O->TryGetArrayField(TEXT("bench"), X) && X->Num() >= 2) C.Bench = FVector2f(float((*X)[0]->AsNumber()), float((*X)[1]->AsNumber()));
				if (O->TryGetArrayField(TEXT("brow"), X) && X->Num() >= 7)
				{
					C.bHasBrow = true;
					C.BrowC = FVector(Num(*X, 0), Num(*X, 1), Num(*X, 2));
					C.BrowR = FVector(Num(*X, 3), Num(*X, 4), Num(*X, 5));
					C.BrowYaw = Num(*X, 6);
				}
				if (O->TryGetArrayField(TEXT("feats"), X)) for (const TSharedPtr<FJsonValue>& FV : *X)
				{
					const TArray<TSharedPtr<FJsonValue>>* Q = nullptr;
					if (!FV->TryGetArray(Q) || Q->Num() < 7) continue;
					FWRLandCaveFeat& F = C.Feats.AddDefaulted_GetRef();
					F.Kind = FName(*(*Q)[0]->AsString());
					F.At = FVector(Num(*Q, 1), Num(*Q, 2), Num(*Q, 3));
					F.A = Num(*Q, 4); F.B = Num(*Q, 5); F.Yaw = Num(*Q, 6);
				}
				if (O->TryGetArrayField(TEXT("lights"), X)) for (const TSharedPtr<FJsonValue>& LV : *X)
				{
					const TArray<TSharedPtr<FJsonValue>>* Q = nullptr;
					if (!LV->TryGetArray(Q) || Q->Num() < 8) continue;
					FWRLandCaveLight& L = C.Lights.AddDefaulted_GetRef();
					L.At = FVector(Num(*Q, 0), Num(*Q, 1), Num(*Q, 2));
					L.Color = FLinearColor(Num(*Q, 3), Num(*Q, 4), Num(*Q, 5));
					L.Intensity = Num(*Q, 6); L.Radius = Num(*Q, 7);
					L.bDay = Q->Num() >= 9 && Num(*Q, 8) > 0.f;
				}
				const TSharedPtr<FJsonObject>* Sp = nullptr;
				if (O->TryGetObjectField(TEXT("spots"), Sp))
				{
					C.bHasSpots = true;
					if ((*Sp)->TryGetArrayField(TEXT("ore"), X)) for (const TSharedPtr<FJsonValue>& PV : *X) { const TArray<TSharedPtr<FJsonValue>>* Q = nullptr; if (PV->TryGetArray(Q)) C.OreSpots.Add(V3(*Q)); }
					if ((*Sp)->TryGetArrayField(TEXT("star"), X)) C.StarSpot = V3(*X);
					if ((*Sp)->TryGetArrayField(TEXT("hazard"), X)) C.HazardSpot = V3(*X);
					if ((*Sp)->TryGetArrayField(TEXT("den"), X)) C.DenSpot = V3(*X);
					if ((*Sp)->TryGetArrayField(TEXT("cache"), X)) { C.CacheSpot = V3(*X); C.CacheYaw = Num(*X, 3); C.bHasCache = true; }
					if ((*Sp)->TryGetArrayField(TEXT("veins"), X)) for (const TSharedPtr<FJsonValue>& PV : *X) { const TArray<TSharedPtr<FJsonValue>>* Q = nullptr; if (PV->TryGetArray(Q)) C.Veins.Add(V3(*Q)); }
					if ((*Sp)->TryGetArrayField(TEXT("packs"), X)) for (const TSharedPtr<FJsonValue>& PV : *X) { const TArray<TSharedPtr<FJsonValue>>* Q = nullptr; if (PV->TryGetArray(Q)) C.Packs.Add(FVector4(V3(*Q), Num(*Q, 3))); }
					if ((*Sp)->TryGetArrayField(TEXT("chests"), X)) for (const TSharedPtr<FJsonValue>& PV : *X)
					{
						const TArray<TSharedPtr<FJsonValue>>* Q = nullptr;
						if (!PV->TryGetArray(Q)) continue;
						FWRLandCave::FChest& Ch = C.Chests.AddDefaulted_GetRef();
						Ch.At = V3(*Q); Ch.Yaw = Num(*Q, 3); Ch.Tier = FMath::RoundToInt(Num(*Q, 4));
					}
				}
				if (C.Shapes.Num() == 0) D.Caves.Pop();
				else C.AirBox = C.Bounds(0.f);
			}
		}
		UE_LOG(LogWildreach, Log, TEXT("LAND %s: heightfield %d x %d at %.0f m from (%.0f, %.0f)"), *D.Id.ToString(), D.HfN, D.HfN, D.HfStep, D.HfOrigin.X, D.HfOrigin.Y);
	}

	/** A colour picked out of a speck list by noise (wildflowers: mostly the first, now and then the others). */
	FLinearColor SpeckPick(const TArray<FLinearColor>& Colours, float N01)
	{
		return Colours[FMath::Clamp(int32(N01 * Colours.Num()), 0, Colours.Num() - 1)];
	}
}

// ================================================================================================ helpers

FVector2D WRLand::Vec2(const TSharedPtr<FJsonValue>& V)
{
	const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
	if (V.IsValid() && V->TryGetArray(A) && A->Num() >= 2) return FVector2D((*A)[0]->AsNumber(), (*A)[1]->AsNumber());
	return FVector2D::ZeroVector;
}

FLinearColor WRLand::Colour(const TSharedPtr<FJsonObject>& O, const TCHAR* Key, const FColor& Fallback)
{
	const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
	if (O.IsValid() && O->TryGetArrayField(Key, A) && A->Num() >= 3)
	{
		return FLinearColor(FColor(uint8((*A)[0]->AsNumber()), uint8((*A)[1]->AsNumber()), uint8((*A)[2]->AsNumber())));
	}
	return FLinearColor(Fallback);
}

float WRLand::DistToSegment(const FVector2D& P, const FVector2D& A, const FVector2D& B, float* OutT)
{
	const FVector2D AB = B - A;
	const float L2 = AB.SizeSquared();
	const float T = L2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(P - A, AB) / L2, 0.f, 1.f) : 0.f;
	if (OutT) *OutT = T;
	return FVector2D::Distance(P, A + AB * T);
}

float WRLand::DistToPolyline(const FVector2D& P, const TArray<FVector2D>& Line, int32* OutSeg, float* OutT)
{
	float Best = TNumericLimits<float>::Max();
	for (int32 i = 0; i + 1 < Line.Num(); ++i)
	{
		float T = 0.f;
		const float D = DistToSegment(P, Line[i], Line[i + 1], &T);
		if (D < Best)
		{
			Best = D;
			if (OutSeg) *OutSeg = i;
			if (OutT) *OutT = T;
		}
	}
	return Best;
}

// ================================================================================================ the definition

bool FWRLandZone::Contains(const FVector2D& M) const
{
	if (Road.Num() >= 2) return WRLand::DistToPolyline(M, Road) <= RoadWidth * 0.5f;
	for (const TArray<FVector2D>& P : Polys) if (InPoly(M, P)) return true;
	return false;
}

bool FWRLandDef::Parse(const TSharedPtr<FJsonObject>& J)
{
	Json = J;
	FString S;
	if (!J->TryGetStringField(TEXT("id"), S) || S.IsEmpty()) return false;
	Id = FName(*S);
	Biome = FName(*J->GetStringField(TEXT("biome")));
	J->TryGetStringField(TEXT("name"), Name);
	const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
	if (J->TryGetArrayField(TEXT("origin"), A) && A->Num() >= 3) Origin = FVector((*A)[0]->AsNumber(), (*A)[1]->AsNumber(), (*A)[2]->AsNumber());
	if (J->TryGetArrayField(TEXT("mapCentre"), A)) MapCentre = WRLand::Vec2(J->TryGetField(TEXT("mapCentre")));
	Seed = int32(LNum(J, TEXT("seed"), 1.f));
	Grid = FMath::Max(1.f, LNum(J, TEXT("grid"), 5.f));
	Chunk = FMath::Max(Grid * 4.f, LNum(J, TEXT("chunk"), 200.f));
	DrawDistance = LNum(J, TEXT("drawDistance"), 900000.f);
	ChunksPerFrame = FMath::Max(1, int32(LNum(J, TEXT("chunksPerFrame"), 3.f)));
	Crest = LLine(J, TEXT("crest"));
	HeightCurve = LLine(J, TEXT("heightCurve"));
	const TSharedPtr<FJsonObject>* N = nullptr;
	if (J->TryGetObjectField(TEXT("noise"), N))
	{
		NoiseScale = FMath::Max(1.f, LNum(*N, TEXT("scale"), 180.f));
		NoiseAmp = LNum(*N, TEXT("amp"), 4.f);
		FineScale = FMath::Max(1.f, LNum(*N, TEXT("fineScale"), 55.f));
		FineAmp = LNum(*N, TEXT("fineAmp"), 1.f);
	}
	Coast = LLine(J, TEXT("coast"));
	CoastBeach = LNum(J, TEXT("coastBeach"), 90.f);
	CoastSea = LNum(J, TEXT("coastSea"), 140.f);
	SeaFloor = LNum(J, TEXT("seaFloor"), -12.f);
	Priority = int32(LNum(J, TEXT("priority"), 0.f));
	J->TryGetStringField(TEXT("map"), Map);
	FString GroundStr;
	if (J->TryGetStringField(TEXT("groundFrom"), GroundStr) && !GroundStr.IsEmpty()) GroundFrom = FName(*GroundStr);
	const TSharedPtr<FJsonObject>* ZB = nullptr;
	if (J->TryGetObjectField(TEXT("zoneBiomes"), ZB))
	{
		for (const TPair<FString, TSharedPtr<FJsonValue>>& P : (*ZB)->Values)
		{
			if (P.Key.Len() == 1 && P.Value.IsValid()) ZoneBiomes.Add(P.Key[0], FName(*P.Value->AsString()));
		}
	}
	const TSharedPtr<FJsonObject>* Lod = nullptr;
	if (J->TryGetObjectField(TEXT("lod"), Lod))
	{
		bLod = true;
		const TArray<TSharedPtr<FJsonValue>>* R = nullptr;
		if ((*Lod)->TryGetArrayField(TEXT("ranges"), R)) for (const TSharedPtr<FJsonValue>& V : *R) LodRanges.Add(float(V->AsNumber()));
		CollisionRange = LNum(*Lod, TEXT("collisionRange"), 600.f);
	}
	if (J->TryGetArrayField(TEXT("cuts"), A))
	{
		for (const TSharedPtr<FJsonValue>& V : *A)
		{
			const TSharedPtr<FJsonObject> O = V->AsObject();
			const TArray<TSharedPtr<FJsonValue>>* B = nullptr;
			if (!O.IsValid() || !O->TryGetArrayField(TEXT("box"), B) || B->Num() < 4) continue;
			FCut& Cut = Cuts.AddDefaulted_GetRef();
			Cut.Land = FName(*O->GetStringField(TEXT("land")));
			Cut.Box = FBox2D(FVector2D((*B)[0]->AsNumber(), (*B)[1]->AsNumber()), FVector2D((*B)[2]->AsNumber(), (*B)[3]->AsNumber()));
		}
	}
	for (const FVector2D& P : Coast) MapBox += P;
	if (J->TryGetObjectField(TEXT("slopeRock"), N))
	{
		SlopeRock = WRLand::Colour(*N, TEXT("color"), FColor(104, 100, 95));
		SlopeFrom = LNum(*N, TEXT("fromDeg"), 30.f);
		SlopeTo = LNum(*N, TEXT("toDeg"), 44.f);
		const TArray<TSharedPtr<FJsonValue>>* IceC = nullptr;
		if ((*N)->HasField(TEXT("ice")) && (*N)->TryGetArrayField(TEXT("iceClasses"), IceC))
		{
			SlopeIce = WRLand::Colour(*N, TEXT("ice"), FColor(172, 198, 222));
			for (const TSharedPtr<FJsonValue>& V : *IceC) SlopeIceClasses.Add(uint8(V->AsNumber()));
		}
		const TArray<TSharedPtr<FJsonValue>>* RockC = nullptr;
		FString RockB;
		if ((*N)->TryGetArrayField(TEXT("rockWallClasses"), RockC) && (*N)->TryGetStringField(TEXT("rockWallBiome"), RockB))
		{
			for (const TSharedPtr<FJsonValue>& V : *RockC) RockWallClasses.Add(uint8(V->AsNumber()));
			RockWallBiome = FName(*RockB);
			if ((*N)->TryGetArrayField(TEXT("rockWallBasalt"), RockC)) for (const TSharedPtr<FJsonValue>& V : *RockC) RockWallBasalt.Add(uint8(V->AsNumber()));
			if ((*N)->TryGetArrayField(TEXT("rockWallAnywhere"), RockC)) for (const TSharedPtr<FJsonValue>& V : *RockC) RockWallAnywhere.Add(uint8(V->AsNumber()));
			double RF = 0.0;
			if ((*N)->TryGetNumberField(TEXT("rockWallFrom"), RF)) RockWallFrom = float(RF);
		}
		if ((*N)->TryGetArrayField(TEXT("noWallClasses"), RockC)) for (const TSharedPtr<FJsonValue>& V : *RockC) NoWallClasses.Add(uint8(V->AsNumber()));
	}
	if (J->TryGetArrayField(TEXT("zones"), A))
	{
		for (const TSharedPtr<FJsonValue>& V : *A)
		{
			const TSharedPtr<FJsonObject> Z = V->AsObject();
			if (!Z.IsValid()) continue;
			FWRLandZone& Zone = Zones.AddDefaulted_GetRef();
			Zone.Id = FName(*Z->GetStringField(TEXT("id")));
			Z->TryGetStringField(TEXT("name"), Zone.Name);
			Zone.Road = LLine(Z, TEXT("road"));
			Zone.RoadWidth = LNum(Z, TEXT("width"), 80.f);
			const TArray<TSharedPtr<FJsonValue>>* Polys = nullptr;
			if (Z->TryGetArrayField(TEXT("polys"), Polys))
			{
				for (const TSharedPtr<FJsonValue>& PV : *Polys)
				{
					TArray<FVector2D>& Poly = Zone.Polys.AddDefaulted_GetRef();
					const TArray<TSharedPtr<FJsonValue>>* Pts = nullptr;
					if (PV->TryGetArray(Pts)) for (const TSharedPtr<FJsonValue>& Pt : *Pts) Poly.Add(WRLand::Vec2(Pt));
				}
			}
			Zone.Ground = WRLand::Colour(Z, TEXT("ground"), FColor(150, 146, 140));
			Zone.GroundAlt = WRLand::Colour(Z, TEXT("groundAlt"), FColor(150, 146, 140));
			Zone.bOwnSlope = Z->HasField(TEXT("slopeRock"));
			if (Zone.bOwnSlope) Zone.SlopeRock = WRLand::Colour(Z, TEXT("slopeRock"), FColor(104, 100, 95));
			Zone.Rough = LNum(Z, TEXT("rough"), 0.9f);
			FString Str;
			if (Z->TryGetStringField(TEXT("region"), Str)) Zone.Region = FName(*Str);
			if (Z->TryGetStringField(TEXT("bed"), Str)) Zone.Bed = FName(*Str);
			const TSharedPtr<FJsonObject>* D = nullptr;
			if (Z->TryGetObjectField(TEXT("decor"), D)) Zone.Decor = *D;
			if (Z->TryGetStringField(TEXT("letter"), Str) && Str.Len() > 0) Zone.Letter = Str[0];
			// A zone's own biome (case-safe: zoneBiomes is a JSON object, whose keys are matched without case, so "c" and
			// "C" were one key there).
			if (Zone.Letter && Z->TryGetStringField(TEXT("biome"), Str) && !Str.IsEmpty()) ZoneBiomes.Add(Zone.Letter, FName(*Str));
			WRLandHfImpl::LSpeck(Z, Zone.Speck, Zone.SpeckAmount, Zone.SpeckScale);
			Zone.bLayers = WRLandHfImpl::LLayers(Z, Zone.Layers);
		}
	}
	J->TryGetStringField(TEXT("groundMaterial"), GroundMaterial);
	for (const FWRLandZone& Z : Zones) bLayered |= Z.bLayers;
	bLayered = bLayered && !GroundMaterial.IsEmpty();
	if (J->TryGetObjectField(TEXT("heightfield"), N))
	{
		// A land of another map (the round island's, while the Old Island plays) waits: its ground is read when its own
		// map begins (WRLand::SetCurrentMap), so no other map pays for it.
		if (!Map.IsEmpty() && Map != CurrentMapRef()) bHeightfieldPending = true;
		else WRLandHfImpl::ParseHeightfield(*this, J, *N);
	}
	if (IsContentOnly())
	{
		// A content land (slice 9, the round island): no ground of its own. Its zones per cell ("zoneGrid": the old zones
		// over the map's wedge, one letter a cell, "~" where it isn't this land), its box that grid's; its features and
		// coast wait for its ground land's samples (FinishContent, from the registry or SetCurrentMap).
		const TSharedPtr<FJsonObject>* G = nullptr;
		if (J->TryGetObjectField(TEXT("zoneGrid"), G))
		{
			ZoneCellSize = FMath::Max(1.f, LNum(*G, TEXT("cell"), 16.f));
			ZoneCellOrigin = FVector2D(LNum(*G, TEXT("x0"), 0.f), LNum(*G, TEXT("y0"), 0.f));
			ZoneCellW = FMath::Max(0, int32(LNum(*G, TEXT("width"), 0.f)));
			ZoneCellH = FMath::Max(0, int32(LNum(*G, TEXT("height"), 0.f)));
			ZoneCells.Init(INDEX_NONE, ZoneCellW * ZoneCellH);
			// A row names each cell's zone by its one-letter "letter".
			const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
			int32 Short = 0;
			if ((*G)->TryGetArrayField(TEXT("rows"), Rows))
			{
				for (int32 j = 0; j < ZoneCellH && j < Rows->Num(); ++j)
				{
					const FString Row = (*Rows)[j]->AsString();
					int32 i = 0;
					for (; i < Row.Len() && i < ZoneCellW; ++i)
					{
						int32 Found = INDEX_NONE;
						if (Row[i] != TEXT('~')) for (int32 z = 0; z < Zones.Num() && Found == INDEX_NONE; ++z) if (Zones[z].Letter == Row[i]) Found = z;
						ZoneCells[j * ZoneCellW + i] = int8(Found);
					}
					if (i != ZoneCellW || i != Row.Len()) ++Short;
				}
			}
			if (Short) UE_LOG(LogWildreach, Warning, TEXT("LAND %s: %d of its zone grid's rows don't spell %d cells"), *Id.ToString(), Short, ZoneCellW);
			MapBox = FBox2D(ZoneCellOrigin, ZoneCellOrigin + FVector2D(ZoneCellW, ZoneCellH) * ZoneCellSize);
		}
		bContentPending = true;
		return Zones.Num() > 0 && !Map.IsEmpty() && MapBox.bIsValid;
	}
	ParseFeatures(J);
	if (bHeightfieldPending) return true;   // read when its map begins
	if (bHeightfield) return HfN > 1 && HfHeights.Num() == HfN * HfN;
	return Coast.Num() >= 3 && HeightCurve.Num() >= 2;
}

void FWRLandDef::ParseFeatures(const TSharedPtr<FJsonObject>& J)
{
	Features.Reset();
	const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
	// Features last: their levels read the base ground (crest + noise + coast) at their own points.
	if (J->TryGetArrayField(TEXT("features"), A))
	{
		for (const TSharedPtr<FJsonValue>& V : *A)
		{
			const TSharedPtr<FJsonObject> F = V->AsObject();
			if (!F.IsValid()) continue;
			FWRLandFeature& Fe = Features.AddDefaulted_GetRef();
			Fe.Kind = FName(*F->GetStringField(TEXT("kind")));
			FString Str;
			if (F->TryGetStringField(TEXT("id"), Str)) Fe.Id = FName(*Str);
			Fe.A = WRLand::Vec2(F->TryGetField(TEXT("at")).IsValid() ? F->TryGetField(TEXT("at")) : F->TryGetField(TEXT("a")));
			Fe.B = WRLand::Vec2(F->TryGetField(TEXT("b")));
			Fe.Points = LLine(F, TEXT("points"));
			Fe.R = LNum(F, TEXT("r"), 0.f);
			Fe.Width = LNum(F, TEXT("width"), 0.f);
			Fe.Depth = LNum(F, TEXT("depth"), 0.f);
			Fe.Walls = LNum(F, TEXT("walls"), 20.f);
			Fe.Blend = LNum(F, TEXT("blend"), 30.f);
			Fe.LipDrop = LNum(F, TEXT("lipDrop"), 0.f);
			if (Fe.Kind == TEXT("flatten"))
			{
				Fe.Levels.Add(F->HasField(TEXT("level")) ? LNum(F, TEXT("level"), 0.f) : BaseHeight(Fe.A));
			}
			else if (Fe.Kind == TEXT("road"))
			{
				// An even grade between the road's points; each point at the ground's own height there.
				for (const FVector2D& P : Fe.Points) Fe.Levels.Add(BaseHeight(P));
			}
			else if (Fe.Kind == TEXT("gorge"))
			{
				const float FA = BaseHeight(Fe.A) - Fe.Depth;
				Fe.Levels = { FA, FMath::Min(FA, BaseHeight(Fe.B) - Fe.Depth) };
			}
			else if (Fe.Kind == TEXT("hole"))
			{
				// The lip: the ring's own ground, so the walls start where the ground ends. (A content land's file carries
				// it, "level": the ring's level its ground land's hole was cut to, before the lip's drop: round_ground.mjs.)
				if (F->HasField(TEXT("level")))
				{
					Fe.Levels.Add(LNum(F, TEXT("level"), 0.f));
					continue;
				}
				float Sum = 0.f;
				for (int32 i = 0; i < 16; ++i)
				{
					const float Ang = 2.f * PI * i / 16.f;
					Sum += BaseHeight(Fe.A + FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * (Fe.R + 10.f));
				}
				Fe.Levels.Add(Sum / 16.f);
			}
		}
	}
	// Each hollow-crust patch is a pocket in the ground under it (WRVoidHazards lays the crust over).
	if (J->TryGetArrayField(TEXT("crust"), A))
	{
		for (const TSharedPtr<FJsonValue>& V : *A)
		{
			const TSharedPtr<FJsonObject> C = V->AsObject();
			if (!C.IsValid()) continue;
			FWRLandFeature& Fe = Features.AddDefaulted_GetRef();
			Fe.Kind = TEXT("pit");
			Fe.A = WRLand::Vec2(C->TryGetField(TEXT("at")));
			Fe.R = LNum(C, TEXT("r"), 8.f);
			Fe.Depth = LNum(C, TEXT("depth"), 5.f);
		}
	}
}

FVector2D FWRLandDef::WholeOffset(const FVector2D& Old) const
{
	const float A = FMath::DegreesToRadians(WholeTurn);
	const FVector2D E(Old.X, Old.Y * WholeSense);
	return FVector2D(E.X * FMath::Cos(A) - E.Y * FMath::Sin(A), E.X * FMath::Sin(A) + E.Y * FMath::Cos(A));
}

void FWRLandDef::FinishContent(const FWRLandDef& GroundLand)
{
	// (slice 9, the round island) Its ground is its ground land's from here: the same frame (that land's origin and map
	// centre), its features' levels read off those samples (the walls, the road's grade), its coast that land's shore.
	GroundDef = &GroundLand;
	Origin = GroundLand.Origin;
	MapCentre = GroundLand.MapCentre;
	bContentPending = false;
	if (Json.IsValid()) ParseFeatures(Json);
	// How the map moved the land's middle whole (the Great Rift, the Unmade Place in it, Vorhollow's dais and the stair on
	// its wall): each place it moved with the hole, at its angle about the hole here against its angle about the Old
	// Island's (the places in reach of the old hole, and the Unmade Place's), averaged; mirrored when the file says so.
	bool bMirrored = false;
	if (Json.IsValid()) Json->TryGetBoolField(TEXT("mirrored"), bMirrored);
	WholeSense = bMirrored ? -1.f : 1.f;
	WholeTurn = 0.f;
	int32 Pairs = 0;
	const FWRLandDef* Old = MovedFrom.IsNone() ? nullptr : WRLand::Find(MovedFrom);
	const FWRLandFeature* HoleNew = Features.FindByPredicate([](const FWRLandFeature& F) { return F.Kind == TEXT("hole"); });
	const FWRLandFeature* HoleOld = Old ? Old->Features.FindByPredicate([](const FWRLandFeature& F) { return F.Kind == TEXT("hole"); }) : nullptr;
	if (Old && Old->Json.IsValid() && HoleNew && HoleOld)
	{
		FVector2D Sum = FVector2D::ZeroVector;
		const auto Match = [&](const TArray<TSharedPtr<FJsonValue>>* NewList, const TArray<TSharedPtr<FJsonValue>>* OldList, float Reach)
		{
			if (!NewList || !OldList) return;
			for (const TSharedPtr<FJsonValue>& OV : *OldList)
			{
				const TSharedPtr<FJsonObject> O = OV->AsObject();
				FString PoiId;
				if (!O.IsValid() || !O->TryGetStringField(TEXT("id"), PoiId)) continue;
				const FVector2D OldOff = WRLand::Vec2(O->TryGetField(TEXT("at"))) - HoleOld->A;
				if (OldOff.Size() < 5.f || OldOff.Size() > Reach) continue;
				for (const TSharedPtr<FJsonValue>& NV : *NewList)
				{
					const TSharedPtr<FJsonObject> P = NV->AsObject();
					FString NewId;
					if (!P.IsValid() || !P->TryGetStringField(TEXT("id"), NewId) || NewId != PoiId) continue;
					const FVector2D NewOff = WRLand::Vec2(P->TryGetField(TEXT("at"))) - HoleNew->A;
					if (NewOff.Size() < 5.f) break;
					const float A = FMath::Atan2(NewOff.Y, NewOff.X) - WholeSense * FMath::Atan2(OldOff.Y, OldOff.X);
					Sum += FVector2D(FMath::Cos(A), FMath::Sin(A));
					++Pairs;
					break;
				}
			}
		};
		const TArray<TSharedPtr<FJsonValue>>* NewPois = nullptr;
		const TArray<TSharedPtr<FJsonValue>>* OldPois = nullptr;
		Json->TryGetArrayField(TEXT("pois"), NewPois);
		Old->Json->TryGetArrayField(TEXT("pois"), OldPois);
		Match(NewPois, OldPois, HoleOld->R + 40.f);
		const TSharedPtr<FJsonObject> NewUm = Section(TEXT("unmade")), OldUm = Old->Section(TEXT("unmade"));
		NewPois = OldPois = nullptr;
		if (NewUm.IsValid()) NewUm->TryGetArrayField(TEXT("pois"), NewPois);
		if (OldUm.IsValid()) OldUm->TryGetArrayField(TEXT("pois"), OldPois);
		Match(NewPois, OldPois, 1.0e6f);
		if (!Sum.IsNearlyZero()) WholeTurn = FMath::RadiansToDegrees(FMath::Atan2(Sum.Y, Sum.X));
	}
	// The coast: the ground land's samples above the sea (0 m) are land; each cell's distance to the nearest of the other
	// kind (an 8-neighbour chamfer, two passes), over the land's box and a margin (its sea edge reaches past its zones).
	const float Margin = 300.f;
	CoastCell = 8.f;
	CoastOrigin = MapBox.Min - FVector2D(Margin);
	CoastW = FMath::CeilToInt((MapBox.Max.X - MapBox.Min.X + 2.f * Margin) / CoastCell) + 1;
	CoastH = FMath::CeilToInt((MapBox.Max.Y - MapBox.Min.Y + 2.f * Margin) / CoastCell) + 1;
	const int32 Cells = CoastW * CoastH;
	TArray<uint8> Dry;
	Dry.SetNumUninitialized(Cells);
	int32 NDry = 0;
	for (int32 j = 0; j < CoastH; ++j)
	{
		for (int32 i = 0; i < CoastW; ++i)
		{
			const bool b = GroundLand.Height(CoastOrigin + FVector2D(i, j) * CoastCell) > 0.f;
			Dry[j * CoastW + i] = b ? 1 : 0;
			NDry += b ? 1 : 0;
		}
	}
	constexpr float Far = 1.0e6f;
	TArray<float> ToSea, ToLand;
	ToSea.SetNumUninitialized(Cells);
	ToLand.SetNumUninitialized(Cells);
	for (int32 k = 0; k < Cells; ++k) { ToSea[k] = Dry[k] ? Far : 0.f; ToLand[k] = Dry[k] ? 0.f : Far; }
	const auto Chamfer = [this](TArray<float>& Dist)
	{
		constexpr float Dg = 1.41421356f;
		for (int32 j = 0; j < CoastH; ++j) for (int32 i = 0; i < CoastW; ++i)
		{
			float& V = Dist[j * CoastW + i];
			if (i > 0) V = FMath::Min(V, Dist[j * CoastW + i - 1] + 1.f);
			if (j > 0)
			{
				V = FMath::Min(V, Dist[(j - 1) * CoastW + i] + 1.f);
				if (i > 0) V = FMath::Min(V, Dist[(j - 1) * CoastW + i - 1] + Dg);
				if (i + 1 < CoastW) V = FMath::Min(V, Dist[(j - 1) * CoastW + i + 1] + Dg);
			}
		}
		for (int32 j = CoastH - 1; j >= 0; --j) for (int32 i = CoastW - 1; i >= 0; --i)
		{
			float& V = Dist[j * CoastW + i];
			if (i + 1 < CoastW) V = FMath::Min(V, Dist[j * CoastW + i + 1] + 1.f);
			if (j + 1 < CoastH)
			{
				V = FMath::Min(V, Dist[(j + 1) * CoastW + i] + 1.f);
				if (i + 1 < CoastW) V = FMath::Min(V, Dist[(j + 1) * CoastW + i + 1] + Dg);
				if (i > 0) V = FMath::Min(V, Dist[(j + 1) * CoastW + i - 1] + Dg);
			}
		}
	};
	Chamfer(ToSea);
	Chamfer(ToLand);
	CoastField.SetNumUninitialized(Cells);
	for (int32 k = 0; k < Cells; ++k)
	{
		// (half a cell either side of the line between a dry and a wet cell)
		CoastField[k] = Dry[k] ? FMath::Min(Far, ToSea[k] * CoastCell - CoastCell * 0.5f) : -FMath::Min(Far, ToLand[k] * CoastCell - CoastCell * 0.5f);
	}
	UE_LOG(LogWildreach, Log, TEXT("LAND %s: content on %s's ground (%d features; moved whole %.1f deg%s, from %d places; coast %d x %d cells, %d%% dry)"),
		*Id.ToString(), *GroundLand.Id.ToString(), Features.Num(), WholeTurn, bMirrored ? TEXT(" mirrored") : TEXT(""), Pairs, CoastW, CoastH, Cells ? NDry * 100 / Cells : 0);
}

bool FWRLandDef::Contains(const FVector& W, float MarginM) const
{
	const FVector2D M = ToMap(W);
	// A heightfield land is exactly its frame (no margin: the island's landscape meets it), and only south of where
	// another land's ground ends (the overlap strip under the island's south shore stays the island's).
	if (bHeightfield) return MapBox.IsInside(M) && M.Y >= OwnFromY;
	return M.X >= MapBox.Min.X - MarginM && M.X <= MapBox.Max.X + MarginM && M.Y >= MapBox.Min.Y - MarginM && M.Y <= MapBox.Max.Y + MarginM;
}

TSharedPtr<FJsonObject> FWRLandDef::Section(const TCHAR* Key) const
{
	const TSharedPtr<FJsonObject>* O = nullptr;
	return Json.IsValid() && Json->TryGetObjectField(Key, O) ? *O : nullptr;
}

float FWRLandDef::Noise(const FVector2D& P) const
{
	const int32 X0 = FMath::FloorToInt(P.X), Y0 = FMath::FloorToInt(P.Y);
	const float FX = P.X - X0, FY = P.Y - Y0;
	const auto V = [this](int32 X, int32 Y) { return float(HashI(X, Y, Seed) & 0xffff) / 32767.5f - 1.f; };
	const float SX = FX * FX * (3.f - 2.f * FX), SY = FY * FY * (3.f - 2.f * FY);
	return FMath::Lerp(FMath::Lerp(V(X0, Y0), V(X0 + 1, Y0), SX), FMath::Lerp(V(X0, Y0 + 1), V(X0 + 1, Y0 + 1), SX), SY);
}

float FWRLandDef::CoastDistance(const FVector2D& M) const
{
	if (IsContentOnly())
	{
		// (slice 9, the round island) Its ground land's shore (FinishContent's field, bilinear): the Grey Strand's edge
		// where the map's sea is, a long way inland everywhere else (its old west and north shores are other lands now).
		if (CoastField.Num() != CoastW * CoastH || CoastW < 2 || CoastH < 2) return 1.0e6f;
		const float FX = (M.X - CoastOrigin.X) / CoastCell, FY = (M.Y - CoastOrigin.Y) / CoastCell;
		if (FX < 0.f || FY < 0.f || FX > CoastW - 1 || FY > CoastH - 1) return 1.0e6f;
		const int32 I = FMath::Min(FMath::FloorToInt(FX), CoastW - 2), J = FMath::Min(FMath::FloorToInt(FY), CoastH - 2);
		const float TX = FX - I, TY = FY - J;
		const auto F = [this](int32 X, int32 Y) { return CoastField[Y * CoastW + X]; };
		return FMath::Lerp(FMath::Lerp(F(I, J), F(I + 1, J), TX), FMath::Lerp(F(I, J + 1), F(I + 1, J + 1), TX), TY);
	}
	float Best = TNumericLimits<float>::Max();
	for (int32 i = 0, j = Coast.Num() - 1; i < Coast.Num(); j = i++) Best = FMath::Min(Best, WRLand::DistToSegment(M, Coast[j], Coast[i]));
	return InPoly(M, Coast) ? Best : -Best;
}

float FWRLandDef::BaseHeight(const FVector2D& M) const
{
	// (A content land: its ground land's, slice 9; before its ground is read, the sea's floor.)
	if (IsContentOnly()) return GroundDef ? GroundDef->Height(M) : SeaFloor;
	if (bHeightfield) return HfHeight(M);
	// The Spine: height by distance from its crest, eased between the curve's keys.
	const float D = Crest.Num() >= 2 ? WRLand::DistToPolyline(M, Crest) : 1000.f;
	float H = HeightCurve.Last().Y;
	for (int32 i = 0; i + 1 < HeightCurve.Num(); ++i)
	{
		if (D <= HeightCurve[i + 1].X)
		{
			H = FMath::Lerp(HeightCurve[i].Y, HeightCurve[i + 1].Y, Smooth(HeightCurve[i].X, HeightCurve[i + 1].X, D));
			break;
		}
	}
	if (D < HeightCurve[0].X) H = HeightCurve[0].Y;
	// Low ground rolls; the highland is rougher (the same noise, stronger with height).
	const float Rough = 1.f + FMath::Clamp(H / 150.f, 0.f, 1.5f);
	H += Noise(M / NoiseScale) * NoiseAmp * Rough + Noise(M / FineScale + FVector2D(37.1f, 11.7f)) * FineAmp;
	// The coast: a beach down to a metre over the sea, then the sea floor.
	const float S = CoastDistance(M);
	if (S < CoastBeach)
	{
		H = S >= 0.f ? FMath::Lerp(1.0f, H, Smooth(0.f, CoastBeach, S)) : FMath::Lerp(1.0f, SeaFloor, Smooth(0.f, CoastSea, -S));
	}
	return H;
}

float FWRLandDef::Height(const FVector2D& M) const
{
	// A content land's features are already in its ground land's samples (round_ground.mjs cut the rift's round hole and
	// its lip, dug the crust's pits; the flats, the road's grade, the gorge and the ravine came over with the old ground).
	if (IsContentOnly()) return BaseHeight(M);
	float H = BaseHeight(M);
	for (const FWRLandFeature& F : Features)
	{
		if (F.Kind == TEXT("flatten"))
		{
			const float D = FVector2D::Distance(M, F.A);
			if (D < F.R + F.Blend) H = FMath::Lerp(H, F.Levels[0], 1.f - Smooth(F.R, F.R + F.Blend, D));
		}
		else if (F.Kind == TEXT("road") && F.Points.Num() >= 2)
		{
			int32 Seg = 0;
			float T = 0.f;
			const float D = WRLand::DistToPolyline(M, F.Points, &Seg, &T);
			const float Half = F.Width * 0.5f;
			if (D < Half + F.Blend) H = FMath::Lerp(H, FMath::Lerp(F.Levels[Seg], F.Levels[Seg + 1], T), 1.f - Smooth(Half, Half + F.Blend, D));
		}
		else if (F.Kind == TEXT("ravine"))
		{
			const float D = WRLand::DistToSegment(M, F.A, F.B);
			if (D < F.Width * 0.5f) H -= F.Depth * (1.f - Smooth(F.Width * 0.16f, F.Width * 0.5f, D));
		}
		else if (F.Kind == TEXT("gorge"))
		{
			float T = 0.f;
			const float D = WRLand::DistToSegment(M, F.A, F.B, &T);
			const float Half = F.Width * 0.5f;
			if (D < Half + F.Walls) H = FMath::Lerp(H, FMath::Min(H, FMath::Lerp(F.Levels[0], F.Levels[1], T)), 1.f - Smooth(Half, Half + F.Walls, D));
		}
		else if (F.Kind == TEXT("pit"))
		{
			// A pocket under hollow crust: steep sides, its floor Depth down (the crust lies over it: WRVoidHazards).
			const float D = FVector2D::Distance(M, F.A);
			if (D < F.R) H -= F.Depth * (1.f - Smooth(F.R - 1.5f, F.R, D));
		}
		else if (F.Kind == TEXT("hole"))
		{
			// The lip breaks off: the last metres before the edge drop a little (a worn rim), so it reads from afar.
			const float D = FVector2D::Distance(M, F.A);
			if (D < F.R + 12.f) H = FMath::Lerp(F.Levels[0] - F.LipDrop, H, Smooth(F.R, F.R + 12.f, D));
		}
	}
	return H;
}

const FWRLandFeature* FWRLandDef::HoleAt(const FVector2D& M, float Grow) const
{
	for (const FWRLandFeature& F : Features)
	{
		if (F.Kind == TEXT("hole") && FVector2D::Distance(M, F.A) < F.R + Grow) return &F;
	}
	return nullptr;
}

const FWRLandFeature* FWRLandDef::Feature(FName FeatureId) const
{
	return Features.FindByPredicate([FeatureId](const FWRLandFeature& F) { return F.Id == FeatureId; });
}

const FWRLandZone* FWRLandDef::ZoneAt(const FVector2D& M) const
{
	if (IsContentOnly())
	{
		// (slice 9, the round island) The road's corridor first, as on the Old Island; then the zone cells its file carries
		// (the map's own sub-zones there, the ground's colours match them). Nothing outside them: past its wedge the ground
		// is another land's.
		for (const FWRLandZone& Z : Zones) if (Z.Road.Num() >= 2 && Z.Contains(M)) return &Z;
		if (ZoneCells.Num() == ZoneCellW * ZoneCellH && ZoneCellW > 0)
		{
			const int32 I = FMath::FloorToInt((M.X - ZoneCellOrigin.X) / ZoneCellSize), J = FMath::FloorToInt((M.Y - ZoneCellOrigin.Y) / ZoneCellSize);
			if (I < 0 || J < 0 || I >= ZoneCellW || J >= ZoneCellH) return nullptr;
			const int32 Z = ZoneCells[J * ZoneCellW + I];
			return Zones.IsValidIndex(Z) ? &Zones[Z] : nullptr;
		}
		return nullptr;
	}
	if (bHeightfield)
	{
		const TCHAR L = GridLetter(M);
		for (const FWRLandZone& Z : Zones) if (Z.Letter == L) return &Z;
		return Zones.Num() ? &Zones.Last() : nullptr;
	}
	for (const FWRLandZone& Z : Zones) if (Z.Contains(M)) return &Z;
	return Zones.Num() ? &Zones.Last() : nullptr;
}

FLinearColor FWRLandDef::Ground(const FVector2D& M, const FVector& N, float& OutRough) const
{
	const FWRLandZone* Z = ZoneAt(M);
	FLinearColor C = Z ? Z->Ground : FLinearColor::Gray;
	OutRough = Z ? Z->Rough : 0.9f;
	if (Z)
	{
		// Patches of the zone's second ground (needle litter, salt crust behind the black sand, worn dust) by noise.
		const float P = Smooth(-0.1f, 0.35f, Noise(M / 38.f + FVector2D(5.3f, 2.9f)) + Noise(M / 11.f) * 0.25f);
		if (Z->Id == TEXT("V2"))
		{
			// The Grey Strand: black glass sand at the water, the salt pans' white crust only well behind it.
			const float Behind = Smooth(CoastBeach * 0.6f, CoastBeach * 2.2f, CoastDistance(M));
			C = FMath::Lerp(Z->Ground, Z->GroundAlt, P * Behind);
			OutRough = FMath::Lerp(0.35f, 0.92f, Behind);
		}
		else
		{
			C = FMath::Lerp(Z->Ground, Z->GroundAlt, P);
		}
	}
	// Glass rings round the rifts, the Glass Sea, the burned stand: from the rift list and the POIs.
	if (const TSharedPtr<FJsonObject> Rifts = Section(TEXT("rifts")))
	{
		const TArray<TSharedPtr<FJsonValue>>* L = nullptr;
		if (Rifts->TryGetArrayField(TEXT("list"), L))
		{
			for (const TSharedPtr<FJsonValue>& V : *L)
			{
				const TSharedPtr<FJsonObject> R = V->AsObject();
				const FVector2D At = WRLand::Vec2(R->TryGetField(TEXT("at")));
				const bool bLarge = R->GetStringField(TEXT("size")) == TEXT("large");
				const float Ring = bLarge ? 9.f : 5.f;
				const float D = FVector2D::Distance(M, At);
				if (D < Ring + 6.f)
				{
					const float G = 1.f - Smooth(Ring - 1.5f, Ring + 6.f, D + Noise(M / 3.f) * 1.5f);
					C = FMath::Lerp(C, FLinearColor(FColor(11, 10, 16)), G);
					OutRough = FMath::Lerp(OutRough, 0.12f, G);
				}
				else if (D < 60.f)
				{
					// Grey grass inside the zone stands straight; the dust is paler there (the void draws the colour out).
					C = FMath::Lerp(C, C * 1.08f, (1.f - Smooth(20.f, 60.f, D)) * 0.6f);
				}
			}
		}
	}
	if (const FWRLandFeature* Glass = Feature(TEXT("glass_sea")))
	{
		const float D = FVector2D::Distance(M, Glass->A);
		if (D < Glass->R + 8.f)
		{
			const float G = 1.f - Smooth(Glass->R - 6.f, Glass->R + 8.f, D + Noise(M / 6.f) * 4.f);
			C = FMath::Lerp(C, FLinearColor(FColor(12, 11, 17)), G);
			OutRough = FMath::Lerp(OutRough, 0.08f, G);
		}
	}
	if (const TArray<TSharedPtr<FJsonValue>>* Pois = nullptr; Json->TryGetArrayField(TEXT("pois"), Pois))
	{
		for (const TSharedPtr<FJsonValue>& V : *Pois)
		{
			const TSharedPtr<FJsonObject> P = V->AsObject();
			if (P->GetStringField(TEXT("kind")) != TEXT("burned_stand")) continue;
			const FVector2D At = WRLand::Vec2(P->TryGetField(TEXT("at")));
			const float R = LNum(P, TEXT("r"), 100.f);
			const float D = FVector2D::Distance(M, At);
			if (D < R + 20.f)
			{
				C = FMath::Lerp(C, FLinearColor(FColor(40, 38, 37)), 1.f - Smooth(R - 15.f, R + 20.f, D + Noise(M / 9.f) * 10.f));
			}
		}
	}
	// Under the water: the sea floor darkens and smooths.
	const float S = CoastDistance(M);
	if (S < 0.f) C = FMath::Lerp(C, FLinearColor(FColor(30, 31, 34)), Smooth(0.f, 30.f, -S));
	// Steep ground is bare rock.
	const float Slope = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(N.Z, -1.f, 1.f)));
	const float Rock = Smooth(SlopeFrom, SlopeTo, Slope);
	C = FMath::Lerp(C, SlopeRock * (0.85f + 0.3f * (Noise(M / 7.f) * 0.5f + 0.5f)), Rock);
	OutRough = FMath::Lerp(OutRough, 0.86f, Rock);
	return C;
}

// ================================================================================================ a heightfield land

float FWRLandDef::HfHeight(const FVector2D& M) const
{
	if (HfN < 2) return SeaFloor;
	const float FX = (M.X - HfOrigin.X) / HfStep, FY = (M.Y - HfOrigin.Y) / HfStep;
	const int32 I = FMath::Clamp(FMath::FloorToInt(FX), 0, HfN - 2), J = FMath::Clamp(FMath::FloorToInt(FY), 0, HfN - 2);
	const float TX = FMath::Clamp(FX - I, 0.f, 1.f), TY = FMath::Clamp(FY - J, 0.f, 1.f);
	return FMath::Lerp(FMath::Lerp(HfSample(I, J), HfSample(I + 1, J), TX), FMath::Lerp(HfSample(I, J + 1), HfSample(I + 1, J + 1), TX), TY);
}

bool FWRLandDef::CutAt(const FVector2D& M) const
{
	// Another live land replaces this land's ground inside one of its cut boxes (strictly inside: the box's edge ring
	// stays this land's, so the two grounds share those samples). Map metres are the same frame on both lands.
	for (const FWRLandDef& Other : WRLand::All())
	{
		if (Other.Id == Id || Other.Cuts.Num() == 0 || !WRLand::IsLive(Other)) continue;
		for (const FCut& C : Other.Cuts)
		{
			if (C.Land == Id && M.X > C.Box.Min.X && M.X < C.Box.Max.X && M.Y > C.Box.Min.Y && M.Y < C.Box.Max.Y) return true;
		}
	}
	return false;
}

bool FWRLandDef::HfHiddenAt(const FVector2D& M) const
{
	if (CutAt(M)) return true;
	if (!bHeightfield || HfSurface.Num() != HfHeights.Num()) return false;
	const int32 I = FMath::RoundToInt((M.X - HfOrigin.X) / HfStep), J = FMath::RoundToInt((M.Y - HfOrigin.Y) / HfStep);
	if (I < 0 || J < 0 || I >= HfN || J >= HfN) return true;
	return HfSurface[J * HfN + I] == HfHidden;
}

FName FWRLandDef::BiomeAtMap(const FVector2D& M) const
{
	if (ZoneBiomes.Num())
	{
		if (const FName* B = ZoneBiomes.Find(GridLetter(M))) return *B;
	}
	return Biome;
}

TCHAR FWRLandDef::GridLetter(const FVector2D& M) const
{
	const int32 I = FMath::FloorToInt((M.X - GridOrigin.X) / GridCell), J = FMath::FloorToInt((M.Y - GridOrigin.Y) / GridCell);
	if (I < 0 || J < 0 || J >= GridH || I >= GridW || I >= GridRows[J].Len()) return 0;
	return GridRows[J][I];
}

namespace
{
	/** The lava bench's cut at a height above the floor (cave_shape.mjs benchCut). */
	float WRBenchCut(const FVector2f& Bench, float Width, float ZRel)
	{
		if (Bench.Y <= 0.f) return 0.f;
		const auto Sm = [](float E0, float E1, float X) { const float T = FMath::Clamp((X - E0) / (E1 - E0), 0.f, 1.f); return T * T * (3.f - 2.f * T); };
		return Bench.Y * Sm(1.7f, 2.1f, Width) * (1.f - Sm(Bench.X - 0.15f, Bench.X + 0.05f, ZRel));
	}
}

float FWRLandCaveShape::Air(const FVector& Pm, float& OutFloor, float& OutWidth, const FVector2f& Bench) const
{
	if (Kind == 0)
	{
		// The cross-section of the passage's nearest point in plan (cave_shape.mjs tubeAir): its floor runs on through every
		// bend, with no pit and step at a joint where the grade changes.
		float Near = TNumericLimits<float>::Max(), F = 0.f, W = 1.f, Hh = 1.f;
		for (int32 i = 1; i < P.Num(); ++i)
		{
			const FVector2D A(P[i - 1].X, P[i - 1].Y), B(P[i].X, P[i].Y), AB = B - A;
			const float U = FMath::Clamp(FVector2D::DotProduct(FVector2D(Pm) - A, AB) / FMath::Max(1e-6f, float(AB.SizeSquared())), 0.f, 1.f);
			const float Lat = FVector2D::Distance(FVector2D(Pm), A + AB * U);
			if (Lat < Near) { Near = Lat; F = FMath::Lerp(P[i - 1].Z, P[i].Z, U); W = FMath::Lerp(P[i - 1].W, P[i].W, U); Hh = FMath::Lerp(PH[i - 1], PH[i], U); }
		}
		const float Bv = 0.62f * Hh, Lv = Hh - Bv, We = W - WRBenchCut(Bench, W, float(Pm.Z) - F);
		OutFloor = F;
		OutWidth = W;
		return FMath::Max((FMath::Sqrt(FMath::Square(Near / We) + FMath::Square((float(Pm.Z) - F - Lv) / Bv)) - 1.f) * FMath::Min(We, Bv), F - float(Pm.Z));
	}
	if (Kind == 1)
	{
		const float Ar = FMath::DegreesToRadians(Yaw), Ca = FMath::Cos(Ar), Sa = FMath::Sin(Ar);
		const float Dx = float(Pm.X - C.X), Dy = float(Pm.Y - C.Y), U = Dx * Ca + Dy * Sa, Vv = -Dx * Sa + Dy * Ca;
		const float Bv = 0.85f * H, Lv = H - Bv;
		const float Cut = WRBenchCut(Bench, FMath::Min(float(R.X), float(R.Y)), float(Pm.Z) - float(C.Z)), Rx = float(R.X) - Cut, Ry = float(R.Y) - Cut;
		OutFloor = float(C.Z);
		OutWidth = FMath::Min(float(R.X), float(R.Y));
		return FMath::Max((FMath::Sqrt(FMath::Square(U / Rx) + FMath::Square(Vv / Ry) + FMath::Square((float(Pm.Z) - float(C.Z) - Lv) / Bv)) - 1.f)
			* FMath::Min3(Rx, Ry, Bv), float(C.Z) - float(Pm.Z));
	}
	OutFloor = Z0;
	OutWidth = float(R.X);
	return FMath::Max3(float(FVector2D::Distance(FVector2D(Pm), FVector2D(C))) - float(R.X), Z0 - float(Pm.Z), float(Pm.Z) - Z1);
}

float FWRLandCaveShape::Dish(const FVector& Pm) const
{
	const float Ar = FMath::DegreesToRadians(Yaw), Ca = FMath::Cos(Ar), Sa = FMath::Sin(Ar), Dx = float(Pm.X - C.X), Dy = float(Pm.Y - C.Y), Up = float(Pm.Z - C.Z);
	const float T = FMath::Sqrt(FMath::Square((Dx * Ca + Dy * Sa) / float(R.X)) + FMath::Square((-Dx * Sa + Dy * Ca) / float(R.Y))), Q = FMath::Max(0.f, 1.f - T * T);
	return FMath::Max3((T - 1.f) * float(FMath::Min(R.X, R.Y)), -H * Q * Q - Up, Up - 0.6f);
}

float FWRLandCaveShape::Solid(const FVector& Pm, float& Calm) const
{
	const float Z = float(Pm.Z);
	if (Kind == 5)
	{
		const float Mid = (Z0 + Z1) * 0.5f, Half = FMath::Max(0.5f, (Z1 - Z0) * 0.5f), U = FMath::Min(1.1f, FMath::Abs(Z - Mid) / Half), U2 = U * U;
		const float D = float(FVector2D::Distance(FVector2D(Pm), FVector2D(C))) - float(R.X) * (1.f + 0.3f * U2 + 0.6f * U2 * U2 * U2);
		// (the walls' great lumps kept off it: they ate a waist through, a pillar hung from the roof by a thread)
		const float T = FMath::Clamp((D - 0.6f) / 1.6f, 0.f, 1.f);
		Calm = FMath::Max(Calm, 0.72f * (1.f - T * T * (3.f - 2.f * T)));
		return D;
	}
	float Near = TNumericLimits<float>::Max(), Top = 0.f, W = 1.f, Th = 0.f;
	for (int32 i = 1; i < P.Num(); ++i)
	{
		const float Ax = P[i - 1].X, Ay = P[i - 1].Y, Dx = P[i].X - Ax, Dy = P[i].Y - Ay;
		const float U = FMath::Clamp(((float(Pm.X) - Ax) * Dx + (float(Pm.Y) - Ay) * Dy) / FMath::Max(1e-6f, Dx * Dx + Dy * Dy), 0.f, 1.f);
		const float Lat = FMath::Sqrt(FMath::Square(float(Pm.X) - Ax - Dx * U) + FMath::Square(float(Pm.Y) - Ay - Dy * U));
		if (Lat < Near) { Near = Lat; Top = FMath::Lerp(P[i - 1].Z, P[i].Z, U); W = FMath::Lerp(P[i - 1].W, P[i].W, U); Th = FMath::Lerp(PH[i - 1], PH[i], U); }
	}
	const auto Sm = [](float E0, float E1, float X) { const float T = FMath::Clamp((X - E0) / (E1 - E0), 0.f, 1.f); return T * T * (3.f - 2.f * T); };
	const float Under = Th > 0.f ? Top - Th - Z : -99.f, Foot = Th > 0.f ? 0.f : FMath::Min(2.5f, 0.28f * FMath::Max(0.f, Top - Z));
	Calm = FMath::Max(Calm, (1.f - Sm(0.3f, 0.9f, Near - W)) * Sm(-1.f, -0.4f, Z - Top) * (1.f - Sm(0.4f, 1.6f, Z - Top)));
	return FMath::Max3(Near - W - Foot, Z - Top, Under);
}

float FWRLandCave::Air(const FVector& P, float* OutFloor, float* OutWidth, float* OutCalm, const TArray<int32>* Only) const
{
	const int32 Num = Only ? Only->Num() : Shapes.Num();
	const auto Sh = [this, Only](int32 i) -> const FWRLandCaveShape& { return Shapes[Only ? (*Only)[i] : i]; };
	// The union of the shapes, joined smoothly in order (cave_shape.mjs caveAir).
	float V = TNumericLimits<float>::Max(), Best = V, Floor = 0.f, Width = 1.f;
	bool bFirst = true;
	for (int32 q = 0; q < Num; ++q)
	{
		const FWRLandCaveShape& S = Sh(q);
		if (S.Kind > 2) continue;
		float F = 0.f, W = 1.f;
		const float D = S.Air(P, F, W, Bench);
		if (D < Best) { Best = D; Floor = F; Width = W; }
		if (bFirst) { V = D; bFirst = false; continue; }
		const float H = FMath::Max(WRCaveShape::Join - FMath::Abs(V - D), 0.f) / WRCaveShape::Join;
		V = FMath::Min(V, D) - H * H * WRCaveShape::Join * 0.25f;
	}
	// A cavern's hollows and the rock put back into it (cave_shape.mjs solidCut).
	float Calm = 0.f;
	if (bCavern)
	{
		for (int32 q = 0; q < Num; ++q) if (Sh(q).Kind == 3) V = FMath::Min(V, Sh(q).Dish(P));
		for (int32 q = 0; q < Num; ++q)
		{
			const FWRLandCaveShape& S = Sh(q);
			if (S.Kind != 4 && S.Kind != 5) continue;
			const float D = S.Solid(P, Calm), H = FMath::Max(0.8f - FMath::Abs(V + D), 0.f) / 0.8f;
			V = FMath::Max(V, -D) + H * H * 0.8f * 0.25f;
		}
	}
	if (OutCalm) *OutCalm = Calm;
	// The skylights' debris cones: rock heaped on the floor under the hole (cave_shape.mjs talusCut).
	for (const FWRLandCaveShape& S : Shapes)
	{
		if (S.Kind != 2 || S.Talus.Y <= 0.f) continue;
		const float Rho = float(FVector2D::Distance(FVector2D(P), FVector2D(S.C)));
		const float D = ((float(P.Z) - float(S.Talus.X)) / float(S.Talus.Y) + Rho / float(S.Talus.Z) - 1.f) * float(S.Talus.Y) / FMath::Sqrt(1.f + FMath::Square(float(S.Talus.Y / S.Talus.Z)));
		const float Hh = FMath::Max(0.4f - FMath::Abs(V + D), 0.f) / 0.4f;
		V = FMath::Max(V, -D) + Hh * Hh * 0.4f * 0.25f;
	}
	if (OutFloor) *OutFloor = Floor;
	if (OutWidth) *OutWidth = Width;
	return V;
}

FBox FWRLandCave::Bounds(float Grow) const
{
	FBox B(ForceInit);
	for (const FWRLandCaveShape& S : Shapes) B += S.Box;
	if (bHasBrow) { const float Rm = FMath::Max3(BrowR.X, BrowR.Y, BrowR.Z) + 0.6f; B += FBox(BrowC - FVector(Rm), BrowC + FVector(Rm)); }
	return B.ExpandBy(Grow);
}

bool FWRLandDef::IsUnderground(const FVector2D& M) const
{
	if (!bHeightfield) return false;
	const TCHAR L = GridLetter(M);
	int32 Found = INDEX_NONE;
	if (L && UndergroundLetters.FindChar(L, Found)) return true;
	for (int32 i = 0; i < UndergroundWays.Num() && i < UndergroundRadii.Num(); ++i)
	{
		const FVector4f& W = UndergroundWays[i];
		if (WRLand::DistToSegment(M, FVector2D(W.X, W.Y), FVector2D(W.Z, W.W)) <= UndergroundRadii[i]) return true;
	}
	return false;
}

FLinearColor FWRLandDef::HfGround(int32 I, int32 J, const FVector& Nrm, float& OutRough) const
{
	// The ground tells the zone (cooks/biome-forest.md 2.1-2.2; build plan 2.3): each sub-zone's own ground in patches of
	// its second colour, specks (wildflowers in the meadow, moss in the litter), blended across the zone grid's edges over
	// zoneBlend m (nine samples on a ring the noise turns, so the blend is ragged too), then the sample's surface (the
	// river's stones and gravel, sand and dunes, roads and trails, the Hollow Root's floor), the frost band, the sea floor
	// under the water, and rock on the steep ground with moss on the Spine's ledges.
	const FVector2D M = HfOrigin + FVector2D(float(I), float(J)) * HfStep;
	const float H = HfSample(I, J);
	const float Patch = PatchSoft > 0.f
		? Smooth(-PatchSoft, PatchSoft, Noise(M / PatchScale + FVector2D(5.3f, 2.9f)) * 0.65f + Noise(M / (PatchScale * 0.31f) + FVector2D(1.7f, 8.1f)) * 0.25f + Noise(M / 9.f) * 0.1f)
		: Smooth(-0.15f, 0.35f, Noise(M / 34.f + FVector2D(5.3f, 2.9f)) + Noise(M / 9.f) * 0.3f);
	const auto ZoneColour = [&](const FWRLandZone& Z, float& OutR) -> FLinearColor
	{
		FLinearColor C = FMath::Lerp(Z.Ground, Z.GroundAlt, Patch);
		OutR = Z.Rough;
		if (Z.Speck.Num() && Z.SpeckAmount > 0.f)
		{
			const float S = Noise(M / Z.SpeckScale + FVector2D(31.7f, 4.1f)) * 0.75f + Noise(M / (Z.SpeckScale * 0.37f) + FVector2D(2.2f, 17.3f)) * 0.45f;
			const float W = Smooth(1.f - 2.2f * Z.SpeckAmount, 1.f - 1.4f * Z.SpeckAmount, S * 0.5f + 0.5f);
			if (W > 0.f) C = FMath::Lerp(C, WRLandHfImpl::SpeckPick(Z.Speck, Noise(M / 23.f + FVector2D(9.f, 9.f)) * 0.5f + 0.5f), W * 0.8f);
		}
		return C;
	};
	FLinearColor Sum(0.f, 0.f, 0.f, 0.f), SlopeSum(0.f, 0.f, 0.f, 0.f);
	float RSum = 0.f, WSum = 0.f, SpineW = 0.f;
	const float Turn = Noise(M / 41.f + FVector2D(1.3f, 8.8f)) * PI;
	for (int32 k = 0; k < 9; ++k)
	{
		FVector2D P = M;
		float W = 2.f;
		if (k > 0)
		{
			const float A = Turn + (k - 1) * (PI / 4.f);
			const float R = ZoneBlend * (0.55f + 0.45f * (Noise(M / 13.f + FVector2D(float(k) * 3.1f, 1.f)) * 0.5f + 0.5f));
			P = M + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R;
			W = 1.f;
		}
		const TCHAR L = GridLetter(P);
		const FWRLandZone* Z = nullptr;
		for (const FWRLandZone& Q : Zones) if (Q.Letter == L) { Z = &Q; break; }
		if (!Z) continue;
		float R = 0.9f;
		Sum += ZoneColour(*Z, R) * W;
		SlopeSum += (Z->bOwnSlope ? Z->SlopeRock : SlopeRock) * W;
		RSum += R * W;
		WSum += W;
		if (L == TEXT('s')) SpineW += W;
	}
	FLinearColor C = WSum > 0.f ? Sum / WSum : FLinearColor(FColor(90, 96, 70));
	const FLinearColor SlopeHere = WSum > 0.f ? SlopeSum / WSum : SlopeRock;
	OutRough = WSum > 0.f ? RSum / WSum : 0.9f;
	SpineW = WSum > 0.f ? SpineW / WSum : 0.f;
	// A surface's own colour here: its tone wandering over 23 m, its specks.
	const auto SurfaceColour = [&](const FWRLandSurface& S)
	{
		// (round 8: a 6 m noise sampled every 4 m aliased into stripes across a surface: 23 m)
		FLinearColor SC = S.Color * (0.9f + 0.2f * (Noise(M / 23.f + FVector2D(4.f, 0.f)) * 0.5f + 0.5f));
		if (S.Speck.Num() && S.SpeckAmount > 0.f)
		{
			const float SN = Noise(M / S.SpeckScale + FVector2D(12.f, 3.f)) * 0.5f + 0.5f;
			SC = FMath::Lerp(SC, WRLandHfImpl::SpeckPick(S.Speck, Noise(M / 17.f) * 0.5f + 0.5f), Smooth(1.f - S.SpeckAmount, 1.f - S.SpeckAmount * 0.5f, SN) * 0.7f);
		}
		return SC;
	};
	const uint8 Cls = HfSurfaceAt(I, J);
	// The soft surfaces (areas: snow, moss, cinder) over a ragged ring of samples, the zone's own ground where the ring finds
	// none (round 10: a snowfield's edge stepped along the 4 m samples); a line's sample (a road) leaves it to those round it.
	uint8 RC[9];
	float RW[9];
	if (HfSoftRing(I, J, RC, RW))
	{
		// (each surface's colour once: a ring is mostly one or two of them, and the colour costs a few noises)
		uint8 Seen[9];
		float SeenW[9];
		int32 NSeen = 0;
		float WZone = 0.f, WAll = 0.f;
		for (int32 n = 0; n < 9; ++n)
		{
			const FWRLandSurface* S = RC[n] == 0 || RC[n] == HfHidden ? nullptr : SurfaceOf(RC[n]);
			if (S && !S->bSoft) continue;
			WAll += RW[n];
			if (!S) { WZone += RW[n]; continue; }
			int32 k = 0;
			while (k < NSeen && Seen[k] != RC[n]) ++k;
			if (k == NSeen) { Seen[NSeen] = RC[n]; SeenW[NSeen++] = 0.f; }
			SeenW[k] += RW[n];
		}
		if (WAll > 0.f)
		{
			FLinearColor Acc = C * WZone;
			float RAcc = OutRough * WZone;
			for (int32 k = 0; k < NSeen; ++k)
			{
				const FWRLandSurface& S = *SurfaceOf(Seen[k]);
				Acc += FMath::Lerp(C, SurfaceColour(S), 0.9f) * SeenW[k];
				RAcc += FMath::Lerp(OutRough, S.Rough, 0.9f) * SeenW[k];
			}
			C = Acc / WAll;
			OutRough = RAcc / WAll;
		}
	}
	// The sample's surface, softened where its neighbours are something else (a road's edge, a beach's back).
	if (Cls != 0 && Cls != HfHidden && !IsSoftSurface(Cls))
	{
		if (const FWRLandSurface* SP = SurfaceOf(Cls))
		{
			const FWRLandSurface& S = *SP;
			int32 Same = 0;
			Same += HfSurfaceAt(I + 1, J) == Cls; Same += HfSurfaceAt(I - 1, J) == Cls; Same += HfSurfaceAt(I, J + 1) == Cls; Same += HfSurfaceAt(I, J - 1) == Cls;
			const float W = 0.5f + 0.4f * (Same / 4.f);
			C = FMath::Lerp(C, SurfaceColour(S), W);
			OutRough = FMath::Lerp(OutRough, S.Rough, W);
		}
	}
	// Colour bands (the frost on the tundra neck's ferns), patchy, never on the water's own ground.
	for (const FWRLandBand& B : Bands)
	{
		if (H < 0.5f || Cls == 1 || Cls == 2) continue;
		const float In = Smooth(B.Y0, B.Y0 + 50.f, M.Y) * (1.f - Smooth(B.Y1 - 70.f, B.Y1, M.Y));
		if (In <= 0.f) continue;
		C = FMath::Lerp(C, B.Color, In * B.Amount * Smooth(-0.2f, 0.4f, Noise(M / B.NoiseM + FVector2D(13.f, 7.f))));
	}
	// Under the sea the ground darkens and smooths toward the sea zone's floor.
	if (H < 0.f)
	{
		for (const FWRLandZone& Q : Zones)
		{
			if (Q.Letter != TEXT('~')) continue;
			const float S = Smooth(0.f, 4.f, -H);
			C = FMath::Lerp(C, Q.Ground * (0.8f + 0.2f * Patch), S);
			OutRough = FMath::Lerp(OutRough, Q.Rough, S);
			break;
		}
	}
	// The wet band along the sea and the lake.
	if (const float Wet = HfWet(I, J); Wet > 0.f)
	{
		C = FMath::Lerp(C, C * WetDark, Wet);
		OutRough = FMath::Lerp(OutRough, 0.35f, Wet);
	}
	// Steep ground is bare rock (basalt on the Spine's face); its ledges keep a mat of moss.
	const float Slope = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Nrm.Z, -1.f, 1.f)));
	const float Rock = Smooth(SlopeFrom, SlopeTo, Slope);
	if (LedgeColor.A > 0.f && SpineW > 0.f)
	{
		const float Ledge = SpineW * (1.f - Rock) * Smooth(8.f, SlopeFrom, Slope) * Smooth(-0.3f, 0.3f, Noise(M / 15.f + FVector2D(6.f, 6.f)));
		C = FMath::Lerp(C, LedgeColor, Ledge * 0.8f);
	}
	const bool bIceFace = SlopeIce.A > 0.f && SlopeIceClasses.Contains(Cls);
	C = FMath::Lerp(C, (bIceFace ? SlopeIce : SlopeHere) * (0.85f + 0.3f * (Noise(M / 19.f) * 0.5f + 0.5f)), Rock);
	OutRough = FMath::Lerp(OutRough, 0.86f, Rock);
	return C;
}

float FWRLandDef::HfWet(int32 I, int32 J) const
{
	if (WetSea <= 0.f && WetLake <= 0.f) return -1.f;
	const FVector2D M = HfOrigin + FVector2D(float(I), float(J)) * HfStep;
	const float H = HfSample(I, J);
	// (up from where the sea's edge is drawn, wetShore.shown: measured from its level the band lay under the water)
	float Wet = WetSea > 0.f && H > -0.3f ? 1.f - FMath::Clamp((H - WetShown) / WetSea, 0.f, 1.f) : 0.f;
	if (WetLake > 0.f && LakeBox.bIsValid && LakeBox.IsInside(M))
	{
		const float Above = H - LakeLevel;
		if (Above > -0.3f) Wet = FMath::Max(Wet, 1.f - FMath::Clamp(Above / WetLake, 0.f, 1.f));
	}
	return Wet * Wet * (3.f - 2.f * Wet);
}

bool FWRLandDef::HfSoftRing(int32 I, int32 J, uint8 OutCls[9], float OutW[9]) const
{
	if (SurfaceBlend <= 0.f || SurfaceIndex.Num() != 256) return false;
	// First the square the ring can reach, without noise: no soft surface in it, no ring; all one soft surface, the ring is
	// all that (most of a snowfield's samples), so only an edge pays for the ragged ring.
	const int32 Reach = FMath::CeilToInt(SurfaceBlend / HfStep);
	const uint8 C0 = HfSurfaceAt(I, J);
	bool bAnySoft = false, bSame = true;
	float Scale = 1.f;   // (the narrowest soft surface's share of the ring within reach)
	for (int32 dj = -Reach; dj <= Reach; ++dj)
	{
		for (int32 di = -Reach; di <= Reach; ++di)
		{
			const uint8 Cn = HfSurfaceAt(I + di, J + dj);
			bSame &= Cn == C0;
			if (const FWRLandSurface* S = SurfaceOf(Cn)) if (S->bSoft) { bAnySoft = true; Scale = FMath::Min(Scale, S->SoftScale); }
		}
	}
	if (!bAnySoft) return false;
	if (bSame)
	{
		for (int32 n = 0; n < 9; ++n) { OutCls[n] = C0; OutW[n] = n ? 1.f : 2.f; }
		return true;
	}
	const FVector2D M = HfOrigin + FVector2D(float(I), float(J)) * HfStep;
	const float Turn = Noise(M / 29.f + FVector2D(4.1f, 7.3f)) * PI, Spread = Noise(M / 11.f + FVector2D(2.3f, 5.f)) * 0.5f + 0.5f;
	for (int32 n = 0; n < 9; ++n)
	{
		int32 SI = I, SJ = J;
		OutW[n] = 2.f;
		if (n > 0)
		{
			// each ring point out its own way, 0.5-1 x surfaceBlend (one noise and the golden ratio: nine noises a sample
			// made a chunk's ground slow to build)
			const float A = Turn + (n - 1) * (PI / 4.f);
			const float R = SurfaceBlend * Scale * (0.5f + 0.5f * FMath::Frac(Spread + n * 0.618034f)) / HfStep;
			SI = I + FMath::RoundToInt(FMath::Cos(A) * R);
			SJ = J + FMath::RoundToInt(FMath::Sin(A) * R);
			OutW[n] = 1.f;
		}
		OutCls[n] = HfSurfaceAt(SI, SJ);
	}
	return true;
}

void FWRLandDef::HfLayers(int32 I, int32 J, float Out[6]) const
{
	for (int32 k = 0; k < 6; ++k) Out[k] = 0.f;
	const FVector2D M = HfOrigin + FVector2D(float(I), float(J)) * HfStep;
	// The sub-zone's mix, blended across its edges on the same ragged ring of nine samples as its colour.
	float WSum = 0.f;
	const float Turn = Noise(M / 41.f + FVector2D(1.3f, 8.8f)) * PI;
	for (int32 n = 0; n < 9; ++n)
	{
		FVector2D P = M;
		float W = 2.f;
		if (n > 0)
		{
			const float A = Turn + (n - 1) * (PI / 4.f);
			const float R = ZoneBlend * (0.55f + 0.45f * (Noise(M / 13.f + FVector2D(float(n) * 3.1f, 1.f)) * 0.5f + 0.5f));
			P = M + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R;
			W = 1.f;
		}
		const TCHAR L = GridLetter(P);
		for (const FWRLandZone& Z : Zones)
		{
			if (Z.Letter != L || !Z.bLayers) continue;
			for (int32 k = 0; k < 6; ++k) Out[k] += Z.Layers[k] * W;
			WSum += W;
			break;
		}
	}
	if (WSum > 0.f) for (int32 k = 0; k < 6; ++k) Out[k] /= WSum;
	else Out[0] = 1.f;
	// Patches: within a zone the litter and the moss trade places by noise (a mossy hollow, a drift of leaves), so no
	// stretch of floor is one even mix (Electric Dreams' clustering, never uniform cover).
	const float Patch = Noise(M / 17.f + FVector2D(3.7f, 9.1f)) * 0.6f + Noise(M / 13.f + FVector2D(11.f, 2.f)) * 0.25f;
	const float Shift = FMath::Clamp(Patch, -0.5f, 0.5f) * FMath::Min(Out[0], Out[1]) * 1.6f;
	Out[0] = FMath::Max(0.f, Out[0] - Shift);
	Out[1] = FMath::Max(0.f, Out[1] + Shift);
	// The soft surfaces' mix over their ragged ring (as their colour, HfGround), the zone's where the ring finds none.
	const uint8 Cls = HfSurfaceAt(I, J);
	uint8 RC[9];
	float RW[9];
	if (HfSoftRing(I, J, RC, RW))
	{
		float Acc[6] = { 0.f, 0.f, 0.f, 0.f, 0.f, 0.f }, WAcc = 0.f;
		for (int32 n = 0; n < 9; ++n)
		{
			const FWRLandSurface* S = RC[n] == 0 || RC[n] == HfHidden ? nullptr : SurfaceOf(RC[n]);
			if (S && !S->bSoft) continue;
			const float* From = S && S->bLayers ? S->Layers : Out;
			for (int32 k = 0; k < 6; ++k) Acc[k] += From[k] * RW[n];
			WAcc += RW[n];
		}
		if (WAcc > 0.f) for (int32 k = 0; k < 6; ++k) Out[k] = Acc[k] / WAcc;
	}
	// The sample's surface over it (a river bed's stones, a trail's trodden soil), softened where its neighbours differ.
	if (Cls != 0 && Cls != HfHidden && !IsSoftSurface(Cls))
	{
		const FWRLandSurface* S = SurfaceOf(Cls);
		if (S && S->bLayers)
		{
			int32 Same = 0;
			Same += HfSurfaceAt(I + 1, J) == Cls; Same += HfSurfaceAt(I - 1, J) == Cls; Same += HfSurfaceAt(I, J + 1) == Cls; Same += HfSurfaceAt(I, J - 1) == Cls;
			const float W = 0.5f + 0.5f * (Same / 4.f);
			for (int32 k = 0; k < 6; ++k) Out[k] = FMath::Lerp(Out[k], S->Layers[k], W);
		}
	}
	// Damp ground beside water grows moss (a bank's edge; Trails' creek-bank strip).
	if (Cls == 0 && DampReach > 0)
	{
		int32 Wet = 0;
		for (int32 dj = -DampReach; dj <= DampReach; ++dj) for (int32 di = -DampReach; di <= DampReach; ++di)
		{
			const uint8 C2 = HfSurfaceAt(I + di, J + dj);
			Wet += (C2 == 1 || C2 == 2 || C2 == 5) ? 1 : 0;   // bed, bank, marsh
		}
		const float Damp = FMath::Clamp(Wet / 8.f, 0.f, DampMost);
		for (int32 k = 0; k < 6; ++k) Out[k] *= 1.f - Damp;
		Out[1] += Damp;
	}
	float Sum = 0.f;
	for (int32 k = 0; k < 6; ++k) Sum += Out[k];
	if (Sum > 0.f) for (int32 k = 0; k < 6; ++k) Out[k] /= Sum;
}

// ================================================================================================ the registry

const TArray<FWRLandDef>& WRLand::All()
{
	return Registry();
}

void WRLand::SetCurrentMap(const FString& Map)
{
	CurrentMapRef() = Map;
	// This map's own lands read their ground now, if they waited (FWRLandDef::bHeightfieldPending).
	for (FWRLandDef& D : Registry())
	{
		if (!D.bHeightfieldPending || D.Map != Map) continue;
		D.bHeightfieldPending = false;
		const TSharedPtr<FJsonObject>* Hf = nullptr;
		if (D.Json.IsValid() && D.Json->TryGetObjectField(TEXT("heightfield"), Hf)) WRLandHfImpl::ParseHeightfield(D, D.Json, *Hf);
	}
	// And the content lands that stand on them (slice 9, the round island's Wasteland): their features and coast now.
	WRLandFinishContent();
}

const FString& WRLand::CurrentMap()
{
	return CurrentMapRef();
}

bool WRLand::OwnLandMap()
{
	static FString Seen;
	static bool bOwn = false;
	const FString& Cur = CurrentMapRef();
	if (Cur != Seen)
	{
		Seen = Cur;
		bOwn = !Cur.IsEmpty() && Registry().ContainsByPredicate([&Cur](const FWRLandDef& D) { return !D.Map.IsEmpty() && D.Map == Cur; });
	}
	return bOwn;
}

const FWRLandDef* WRLand::MapLand()
{
	const FString& Cur = CurrentMapRef();
	if (Cur.IsEmpty()) return nullptr;
	return Registry().FindByPredicate([&Cur](const FWRLandDef& D) { return !D.Map.IsEmpty() && D.Map == Cur && D.bHeightfield; });
}

bool WRLand::IsLive(const FWRLandDef& Def)
{
	// A land with its own map (the round island) is there and nowhere else; the Old Island's lands only on the island's
	// map (or before any world has begun), when their biome is live.
	const FString& Cur = CurrentMapRef();
	// (A content land, slice 9: on its map while its biome is brought there by its map file and live, its ground read.)
	if (Def.IsContentOnly()) return Def.Map == Cur && Def.GroundDef && WRBiome::IsLive(Def.Biome);
	if (!Def.Map.IsEmpty()) return Def.Map == Cur;
	if (!Cur.IsEmpty() && !Cur.Contains(TEXT("Island"))) return false;
	return WRBiome::IsLive(Def.Biome);
}

const FWRLandDef* WRLand::Find(FName Id)
{
	return Registry().FindByPredicate([Id](const FWRLandDef& D) { return D.Id == Id; });
}

const FWRLandDef* WRLand::ContentLand(FName Biome)
{
	return Registry().FindByPredicate([Biome](const FWRLandDef& D) { return D.IsContentOnly() && D.Biome == Biome && IsLive(D); });
}

const FWRLandDef* WRLand::LiveOf(FName Biome)
{
	if (const FWRLandDef* C = ContentLand(Biome)) return C;
	return Registry().FindByPredicate([Biome](const FWRLandDef& D) { return D.Biome == Biome && !D.IsContentOnly() && IsLive(D); });
}

const FWRLandDef* WRLand::At(const FVector& World)
{
	// Lands may overlap (the Graveyard over the forest's west face of the Spine, the pass it cuts open): the land whose
	// ground is there wins, the higher priority on a tie; a land with no ground there is only the answer if none has.
	// (A content land never: its ground is its ground land's, which answers there.)
	const FWRLandDef* Best = nullptr;
	bool bBestGround = false;
	for (const FWRLandDef& D : Registry())
	{
		if (D.IsContentOnly() || !D.Contains(World) || !IsLive(D)) continue;
		const bool bGround = !D.HfHiddenAt(D.ToMap(World));
		if (!Best || (bGround && !bBestGround) || (bGround == bBestGround && D.Priority > Best->Priority))
		{
			Best = &D;
			bBestGround = bGround;
		}
	}
	return Best;
}

FName WRLand::BiomeAt(const FVector& World)
{
	const FWRLandDef* D = At(World);
	return D ? D->BiomeAtMap(D->ToMap(World)) : NAME_None;
}

bool WRLand::PlaceOn(FName LandId, const FVector2D& MapM, FVector& OutWorld)
{
	const FWRLandDef* D = Find(LandId);
	if (!D || !IsLive(*D)) return false;
	OutWorld = D->GroundPoint(MapM);
	return true;
}

float WRLand::GroundZAt(const FVector& World, float Fallback)
{
	const FWRLandDef* D = At(World);
	if (!D) return Fallback;
	const FVector2D M = D->ToMap(World);
	if (D->HoleAt(M)) return Fallback;
	// (A content land's hole in this ground, slice 9: the round island's Great Rift, cut in its samples, is open there too.)
	for (const FWRLandDef& C : Registry())
	{
		if (C.GroundDef != D || !C.IsContentOnly()) continue;
		if (C.HoleAt(C.ToMap(World)) && IsLive(C)) return Fallback;
	}
	return D->Origin.Z + D->Height(M) * 100.f;
}

bool WRLand::RayToGround(const FVector& From, const FVector& To, FVector& OutHit, float StepCm)
{
	const float Len = float(FVector::Dist(From, To));
	const int32 N = FMath::Clamp(FMath::CeilToInt(Len / FMath::Max(10.f, StepCm)), 1, 4000);
	constexpr float None = -1.0e9f;
	// Height above the ground at a point along the ray (+ in the air), or None off every land.
	const auto Above = [](const FVector& P) { const float G = GroundZAt(P, None); return G < None * 0.5f ? None : float(P.Z) - G; };
	FVector Prev = From;
	float PrevA = Above(From);
	for (int32 i = 1; i <= N; ++i)
	{
		const FVector P = FMath::Lerp(From, To, float(i) / N);
		const float A = Above(P);
		if (A != None && PrevA != None && PrevA > 0.f && A <= 0.f)
		{
			// In between: halve the step a few times to the crossing.
			FVector Lo = Prev, Hi = P;
			for (int32 k = 0; k < 8; ++k)
			{
				const FVector Mid = (Lo + Hi) * 0.5f;
				const float Am = Above(Mid);
				if (Am != None && Am <= 0.f) Hi = Mid; else Lo = Mid;
			}
			OutHit = Hi;
			return true;
		}
		Prev = P;
		PrevA = A;
	}
	return false;
}

FName WRLand::ZoneAt(const FVector& World)
{
	const FWRLandDef* D = At(World);
	const FWRLandZone* Z = D ? D->ZoneAt(D->ToMap(World)) : nullptr;
	return Z ? Z->Id : NAME_None;
}

bool WRLand::InHole(const FVector& World)
{
	const FWRLandDef* D = At(World);
	if (!D) return false;
	const FVector2D M = D->ToMap(World);
	if (D->IsUnderground(M)) return true;
	const FWRLandFeature* H = D->HoleAt(M, 2.f);
	return H && World.Z < D->ToWorld(M, H->Levels[0]).Z + 200.f;
}

const FWRLandCave* WRLand::FindCave(FName Id, const FWRLandDef** OutLand)
{
	for (const FWRLandDef& D : All())
	{
		if (!D.bHeightfield || D.Caves.Num() == 0 || !IsLive(D)) continue;
		for (const FWRLandCave& C : D.Caves) if (C.Id == Id) { if (OutLand) *OutLand = &D; return &C; }
	}
	return nullptr;
}

const FWRLandCave* WRLand::FindCaveBySite(FName Site, const FWRLandDef** OutLand)
{
	if (Site.IsNone()) return nullptr;
	for (const FWRLandDef& D : All())
	{
		if (!D.bHeightfield || D.Caves.Num() == 0 || !IsLive(D)) continue;
		for (const FWRLandCave& C : D.Caves) if (C.Site == Site) { if (OutLand) *OutLand = &D; return &C; }
	}
	return nullptr;
}

bool WRLand::InLandCave(const FVector& World, float Depth, const FWRLandCave** Which)
{
	const FWRLandDef* D = At(World);
	if (!D || D->Caves.Num() == 0) return false;
	const FVector2D M = D->ToMap(World);
	const FVector Pm(M.X, M.Y, (World.Z - D->Origin.Z) / 100.f);
	for (const FWRLandCave& C : D->Caves)
	{
		if (!C.AirBox.ExpandBy(1.0).IsInsideOrOn(Pm) || C.Air(Pm) >= 0.5f) continue;
		// (an open hole, the Sinkroot's shaft and the ledge round its wall: under the sky, not in a cave, so the sky's light
		// and the weather reach down it; a skylight's narrow shaft over a chamber still is a cave's)
		for (const FWRLandCaveShape& S : C.Shapes)
		{
			if (S.Kind == 2 && S.R.X >= 6.f && S.Z1 >= D->Height(FVector2D(S.C)) && FVector2D::Distance(M, FVector2D(S.C)) < S.R.X + 3.5f) return false;
		}
		if (Which) *Which = &C;
		return D->Height(M) > Pm.Z + Depth / 100.f;
	}
	return false;
}

float WRLand::CaveAir(const FVector& World)
{
	const FWRLandDef* D = At(World);
	if (!D || D->Caves.Num() == 0) return 1.0e6f;
	const FVector2D M = D->ToMap(World);
	const FVector Pm(M.X, M.Y, (World.Z - D->Origin.Z) / 100.f);
	float Best = 1.0e6f;
	// (the air is never nearer than the box round it: a cave whose box is further than the best so far isn't asked)
	for (const FWRLandCave& C : D->Caves) if (C.AirBox.ComputeSquaredDistanceToPoint(Pm) < FMath::Square(double(FMath::Max(0.f, Best) + 2.f))) Best = FMath::Min(Best, C.Air(Pm));
	return Best;
}

float WRLand::SkylightNear(const FVector& World)
{
	const FWRLandDef* D = At(World);
	if (!D || D->Caves.Num() == 0) return 0.f;
	const FVector2D M = D->ToMap(World);
	const FVector Pm(M.X, M.Y, (World.Z - D->Origin.Z) / 100.f);
	for (const FWRLandCave& C : D->Caves)
	{
		if (!C.AirBox.ExpandBy(1.0).IsInsideOrOn(Pm) || C.Air(Pm) >= 0.5f) continue;
		float Best = 0.f;
		for (const FWRLandCaveShape& S : C.Shapes)
		{
			if (S.Kind != 2) continue;
			// (a big open hole is open ground, not a cave's skylight: OpenHoleDepth)
			if (S.R.X >= 6.f && S.Z1 >= D->Height(FVector2D(S.C))) { if (FVector2D::Distance(M, FVector2D(S.C)) < S.R.X + 3.5f) return 0.f; continue; }
			const float Edge = float(FVector2D::Distance(M, FVector2D(S.C))) - float(S.R.X);
			Best = FMath::Max(Best, 1.f - FMath::SmoothStep(6.f, 20.f, Edge));
		}
		return Best;
	}
	return 0.f;
}

float WRLand::OpenHoleDepth(const FVector& World)
{
	const FWRLandDef* D = At(World);
	if (!D || D->Caves.Num() == 0) return 0.f;
	const FVector2D M = D->ToMap(World);
	const float Zm = float((World.Z - D->Origin.Z) / 100.0);
	for (const FWRLandCave& C : D->Caves)
	{
		for (const FWRLandCaveShape& S : C.Shapes)
		{
			if (S.Kind != 2 || S.R.X < 6.f) continue;
			const float Top = D->Height(FVector2D(S.C));
			if (S.Z1 < Top || FVector2D::Distance(M, FVector2D(S.C)) > S.R.X + 3.5f) continue;
			return FMath::Max(0.f, Top - Zm);
		}
	}
	return 0.f;
}

bool WRLand::GroundUnder(const FVector& World, float& OutZ)
{
	const FWRLandDef* D = At(World);
	if (!D) return false;
	const FVector2D M = D->ToMap(World);
	// Heightfield lands only (the forest): the wasteland's ground keeps its own rules, unchanged.
	if (!D->bHeightfield || D->HfHiddenAt(M)) return false;
	OutZ = D->ToWorld(M, D->Height(M)).Z;
	return true;
}

void WRLand::SolidAt(UWorld* World, const FVector& At)
{
	if (!World || !OwnLandMap()) return;
	for (TActorIterator<AWRLand> It(World); It; ++It) It->SolidAt(At);
}

void AWRLand::SolidAt(const FVector& At)
{
	const FWRLandDef* D = Def();
	if (!D || !D->bHeightfield || !D->bLod || LodCells.Num() == 0) return;
	const int32 Q = FMath::Max(1, FMath::RoundToInt(D->Chunk / D->HfStep));
	const float Span = Q * D->HfStep;
	const FVector2D M = D->ToMap(At);
	const FIntPoint Cell(FMath::FloorToInt((M.X - D->HfOrigin.X) / Span), FMath::FloorToInt((M.Y - D->HfOrigin.Y) / Span));
	const FLodChunk* Have = LodChunks.Find(Cell);
	if ((!Have || !Have->bCollision) && LodCells.Contains(Cell)) BuildLodChunk(Cell, 0, true, false);
}

// ================================================================================================ the subsystem

bool UWRLandSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld();
}

FString UWRLandSubsystem::MapOf(const UWorld& World)
{
	FString Map = UWorld::RemovePIEPrefix(World.GetMapName());
	Map.RemoveFromStart(World.StreamingLevelsPrefix);
	return Map;
}

void UWRLandSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// Which lands are live depends on the map (WRLand::IsLive): known before any other world system begins play.
	if (const UWorld* W = GetWorld()) WRLand::SetCurrentMap(MapOf(*W));
}

void UWRLandSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	// Lands sit in their map's sea: the Old Island's lands only on the island's map (test arenas and stages hold none),
	// the round island's on its own map (FWRLandDef::Map).
	const FString Map = MapOf(InWorld);
	WRLand::SetCurrentMap(Map);
	const bool bOldIsland = Map.Contains(TEXT("Island"));
	for (const FWRLandDef& Def : WRLand::All())
	{
		if (!WRLand::IsLive(Def)) continue;
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		P.bDeferConstruction = true;
		AWRLand* Land = InWorld.SpawnActor<AWRLand>(AWRLand::StaticClass(), FTransform(Def.Origin), P);
		if (!Land) continue;
		Land->LandId = Def.Id;
		Land->FinishSpawning(FTransform(Def.Origin));
		Lands.Add(Land);
		const FString OnGround = Def.IsContentOnly() ? FString::Printf(TEXT(" (its content only, on %s's ground)"), *Def.GroundFrom.ToString()) : FString();
		UE_LOG(LogWildreach, Log, TEXT("LAND %s (%s) building at %s%s"), *Def.Id.ToString(), *Def.Biome.ToString(), *Def.Origin.ToCompactString(), *OnGround);
		// Its camps (PlayerStarts, safe zones, starter stations): before the game mode picks anyone's start this frame. (A
		// content land's camps are its map's own land's.)
		if (InWorld.GetNetMode() != NM_Client && !Def.IsContentOnly()) AWRLand::SpawnCamps(&InWorld, Def);
	}
	if (!bOldIsland)
	{
		// (slice 9, the round island) A content land's rifts take max health as the Old Island's do: Rest gives it back
		// (WRVoid::Start). Its Grey Crossing is the Old Island's way in alone: no boats here (WRLandThings::Start).
		for (const TWeakObjectPtr<AWRLand>& L : Lands)
		{
			const FWRLandDef* D = L.IsValid() ? L->Def() : nullptr;
			if (D && D->IsContentOnly()) { WRVoid::Start(&InWorld); break; }
		}
		return;
	}
	// The server's live things (the crossings, rifts, machines): replicated, so only it spawns them.
	if (InWorld.GetNetMode() != NM_Client && Lands.Num()) WRLandThings::Start(&InWorld);
	WRVoid::Start(&InWorld);
}

AWRLand* UWRLandSubsystem::FindLand(const UWorld* World, FName Id)
{
	const UWRLandSubsystem* S = World ? World->GetSubsystem<UWRLandSubsystem>() : nullptr;
	if (!S) return nullptr;
	for (const TWeakObjectPtr<AWRLand>& L : S->Lands)
	{
		if (L.IsValid() && (Id.IsNone() || L->LandId == Id)) return L.Get();
	}
	return nullptr;
}

// ================================================================================================ the land actor

AWRLand::AWRLand()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Static);
}

UMaterialInterface* AWRLand::GroundMaterial() const { return GroundMat; }
UMaterialInterface* AWRLand::GroundLook() const { return GroundMID ? static_cast<UMaterialInterface*>(GroundMID) : GroundMat.Get(); }
UMaterialInterface* AWRLand::LightMaterial() const { return LightMat; }

double AWRLand::ServerTime() const
{
	const UWorld* W = GetWorld();
	const AGameStateBase* GS = W ? W->GetGameState() : nullptr;
	return GS ? GS->GetServerWorldTimeSeconds() : (W ? W->GetTimeSeconds() : 0.0);
}

void AWRLand::BeginPlay()
{
	Super::BeginPlay();
	GroundMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_LandGround.M_LandGround"));
	// A layered land's own ground material (the Ancient forest's M_ForestGround); the plain one if it isn't built.
	if (const FWRLandDef* LD = Def(); LD && !LD->GroundMaterial.IsEmpty())
	{
		if (UMaterialInterface* Own = LoadObject<UMaterialInterface>(nullptr, *LD->GroundMaterial)) GroundMat = Own;
		else UE_LOG(LogWildreach, Warning, TEXT("LAND %s: %s is missing (Tools/terrain/build_forest_ground.py); the plain ground is used"), *LandId.ToString(), *LD->GroundMaterial);
	}
	TearMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_VoidTear.M_VoidTear"));
	LightMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Terrain/M_VoidLight.M_VoidLight"));
	if (!GroundMat) UE_LOG(LogWildreach, Error, TEXT("LAND %s: /Game/Terrain/M_LandGround is missing (Tools/terrain/build_void_materials.py)"), *LandId.ToString());
	const FWRLandDef* D = Def();
	// A content land (slice 9, the round island) builds no ground: it waits for its ground land's (Tick).
	if (D && D->IsContentOnly()) return;
	if (D && D->bHeightfield && GroundMat && GetNetMode() != NM_DedicatedServer)
	{
		// One instance for the whole land so rain can wet all of it at once (StepWet).
		GroundMID = UMaterialInstanceDynamic::Create(GroundMat, this);
		GroundMID->SetScalarParameterValue(TEXT("Wet"), 0.f);
	}
	if (D && D->bHeightfield && D->bLod)
	{
		LodStart();
		return;
	}
	QueueChunks();
	// A heightfield land's camps are where new players of its path first stand, and the game mode places them right
	// after this (before the land's first tick): their chunks are built now, collision cooked at once, so nobody spawns
	// over nothing. The rest comes in over the next frames, nearest the camps first.
	if (D && D->bHeightfield && D->BuildFirst.Num())
	{
		const float Span = FMath::Max(1, FMath::RoundToInt(D->Chunk / D->HfStep)) * D->HfStep;
		TSet<FIntPoint> Now;
		for (const FVector2D& P : D->BuildFirst)
		{
			for (int32 dy = -1; dy <= 1; ++dy) for (int32 dx = -1; dx <= 1; ++dx)
			{
				// The camp's cell and any neighbour within 70 m of it (its safe zone and stations reach 40 m).
				const FVector2D Q = P + FVector2D(dx, dy) * 70.f;
				Now.Add(FIntPoint(FMath::FloorToInt((Q.X - D->HfOrigin.X) / Span), FMath::FloorToInt((Q.Y - D->HfOrigin.Y) / Span)));
			}
		}
		int32 Made = 0;
		for (const FIntPoint& Cell : Now)
		{
			if (Queue.Remove(Cell) > 0 && BuildHeightfieldChunk(Cell, false)) ++Made;
		}
		UE_LOG(LogWildreach, Log, TEXT("LAND %s: %d chunks round its camps built at load"), *LandId.ToString(), Made);
	}
}

float AWRLand::GroundZ(const FVector& World) const
{
	const FWRLandDef* D = Def();
	return D ? D->ToWorld(D->ToMap(World), D->Height(D->ToMap(World))).Z : World.Z;
}

void AWRLand::QueueChunks()
{
	const FWRLandDef* D = Def();
	if (!D) return;
	if (D->bHeightfield)
	{
		// The heightfield's own grid: chunks of Chunk m (whole samples), the last row and column what's left.
		const int32 Q = FMath::Max(1, FMath::RoundToInt(D->Chunk / D->HfStep));
		const int32 NC = FMath::DivideAndRoundUp(D->HfN - 1, Q);
		for (int32 y = 0; y < NC; ++y) for (int32 x = 0; x < NC; ++x) Queue.Add(FIntPoint(x, y));
		// Nearest a camp first (else the land's middle): where players arrive comes in before the far sea floor.
		const float Span = Q * D->HfStep;
		TArray<FVector2D> First = D->BuildFirst;
		if (First.Num() == 0) First.Add(D->MapBox.GetCenter());
		const FVector2D O = D->HfOrigin;
		const auto Dist = [&](const FIntPoint& Cl)
		{
			const FVector2D Cc = O + FVector2D(Cl.X + 0.5f, Cl.Y + 0.5f) * Span;
			float Best = TNumericLimits<float>::Max();
			for (const FVector2D& P : First) Best = FMath::Min(Best, float(FVector2D::DistSquared(Cc, P)));
			return Best;
		};
		Queue.Sort([&](const FIntPoint& A, const FIntPoint& B) { return Dist(A) > Dist(B); });
		return;
	}
	const FBox2D Box(D->MapBox.Min - FVector2D(D->CoastSea), D->MapBox.Max + FVector2D(D->CoastSea));
	const int32 NX = FMath::CeilToInt((Box.Max.X - Box.Min.X) / D->Chunk);
	const int32 NY = FMath::CeilToInt((Box.Max.Y - Box.Min.Y) / D->Chunk);
	for (int32 y = 0; y < NY; ++y) for (int32 x = 0; x < NX; ++x) Queue.Add(FIntPoint(x, y));
	// Nearest the land's middle first: the camps and the crossing's cove come in before the far sea floor.
	const FVector2D Mid = D->MapBox.GetCenter();
	const FVector2D Min = Box.Min;
	const float C = D->Chunk;
	Queue.Sort([&](const FIntPoint& A, const FIntPoint& B)
	{
		return FVector2D::DistSquared(Min + FVector2D(A.X + 0.5f, A.Y + 0.5f) * C, Mid) > FVector2D::DistSquared(Min + FVector2D(B.X + 0.5f, B.Y + 0.5f) * C, Mid);
	});
}

void AWRLand::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const FWRLandDef* D = Def();
	if (!D) return;
	if (D->bHeightfield && D->bLod)
	{
		LodTick(DeltaSeconds);
		StepWet(DeltaSeconds);
		return;
	}
	if (D->IsContentOnly() && !bGroundDone)
	{
		// (slice 9, the round island) A content land's places wait for its ground land's first pass (its chunks round the
		// views and the camps are in; its heights are known everywhere from the samples): then its hole walls meet that
		// land's cut, and next tick its places, rifts and live things go up as the Old Island's land's did.
		const AWRLand* G = UWRLandSubsystem::FindLand(GetWorld(), D->GroundFrom);
		if (!G || !G->IsGroundReady() || !D->GroundDef)
		{
			ContentWait += DeltaSeconds;
			if (ContentWait > 60.f)
			{
				ContentWait = 0.f;
				UE_LOG(LogWildreach, Warning, TEXT("LAND %s still waiting for %s's ground"), *LandId.ToString(), *D->GroundFrom.ToString());
			}
			return;
		}
		BuildHoles();
		bGroundDone = true;
		UE_LOG(LogWildreach, Log, TEXT("LAND %s: %s's ground is in; its hole walls built"), *LandId.ToString(), *D->GroundFrom.ToString());
		return;
	}
	if (!bGroundDone)
	{
		for (int32 n = 0; n < D->ChunksPerFrame && Queue.Num(); ++n)
		{
			const FIntPoint Cell = Queue.Pop(EAllowShrinking::No);
			if (D->bHeightfield) BuildHeightfieldChunk(Cell);
			else BuildChunk(Cell);
		}
		if (Queue.Num() == 0)
		{
			BuildHoles();
			bGroundDone = true;
			UE_LOG(LogWildreach, Log, TEXT("LAND %s ground done: %d chunks"), *LandId.ToString(), Built);
		}
		return;
	}
	StepWet(DeltaSeconds);
	if (!bSitesDone)
	{
		bSitesDone = true;
		// A heightfield land's places are its own world's (the Ancient forest: UWRForestWorld builds them from
		// Data/forest.json); the land file's pois and kit are the function lands' (and a content land's, slice 9: the
		// round island's Wasteland from its own file, on its ground land's ground).
		if (D->bHeightfield) return;
		WRLandSites::Build(this);
		// The server's rifts sit on the places just made (the kit pass's rift rings among them).
		if (GetNetMode() != NM_Client) WRVoid::SpawnRifts(GetWorld(), LandId);
		// Its gathering, keepsakes and the rest of the land's live things (WRVoidWorld; the server's nodes, every
		// machine's looks).
		WRVoidWorld::LandReady(this);
		return;
	}
	// The floating things: each one's place from the server's clock (never set from a previous frame).
	const double T = ServerTime();
	for (int32 i = Movers.Num() - 1; i >= 0; --i)
	{
		const FWRLandMover& M = Movers[i];
		USceneComponent* C = M.Comp.Get();
		if (!C) { Movers.RemoveAtSwap(i); continue; }
		const float B = M.Bob * FMath::Sin(2.f * PI * (float(FMath::Fmod(T, double(M.BobPeriod))) / M.BobPeriod + M.Phase));
		const float S = FMath::Sin(2.f * PI * (float(FMath::Fmod(T, double(M.SwayPeriod))) / M.SwayPeriod + M.Phase * 0.37f));
		const FRotator R = M.Spin != 0.f ? M.Rot + FRotator(0.f, float(FMath::Fmod(T * M.Spin, 360.0)), 0.f) : M.Rot;
		C->SetRelativeLocationAndRotation(M.Base + FVector(0.f, 0.f, B) + M.Sway * S, R);
	}
}

bool AWRLand::BuildChunk(const FIntPoint& Cell)
{
	const FWRLandDef& D = *Def();
	const FVector2D Min = D.MapBox.Min - FVector2D(D.CoastSea) + FVector2D(Cell.X, Cell.Y) * D.Chunk;
	const int32 N = FMath::RoundToInt(D.Chunk / D.Grid);   // quads per side
	const int32 W = N + 3;                                    // heights with a one-cell border for normals
	TArray<float> H;
	H.SetNumUninitialized(W * W);
	float Top = -1e6f;
	for (int32 j = 0; j < W; ++j)
	{
		for (int32 i = 0; i < W; ++i)
		{
			const float Z = D.Height(Min + FVector2D(i - 1, j - 1) * D.Grid);
			H[j * W + i] = Z;
			Top = FMath::Max(Top, Z);
		}
	}
	// Open sea floor far from any coast: the sea covers it, so it isn't built.
	if (Top < D.SeaFloor + 1.5f) return false;
	const FWRLandFeature* Hole = nullptr;
	for (const FWRLandFeature& F : D.Features)
	{
		if (F.Kind == TEXT("hole") && FBox2D(Min - FVector2D(F.R), Min + FVector2D(D.Chunk + F.R)).IsInside(F.A)) Hole = &F;
	}
	TArray<FVector> Verts;
	TArray<FVector> Normals;
	TArray<FLinearColor> Colours;
	TArray<FVector2D> UV;
	TArray<FProcMeshTangent> Tangents;
	TArray<int32> Tris;
	TArray<uint8> InHole;
	const int32 V = N + 1;
	Verts.Reserve(V * V);
	for (int32 j = 0; j < V; ++j)
	{
		for (int32 i = 0; i < V; ++i)
		{
			FVector2D M = Min + FVector2D(i, j) * D.Grid;
			float Z = H[(j + 1) * W + (i + 1)];
			bool bHole = false;
			if (Hole && FVector2D::Distance(M, Hole->A) < Hole->R)
			{
				// Points inside the hole move out to its edge: the ground ends on a clean circle where the walls begin.
				M = Hole->A + (M - Hole->A).GetSafeNormal() * Hole->R;
				Z = D.Height(M);
				bHole = true;
			}
			const float DX = H[(j + 1) * W + (i + 2)] - H[(j + 1) * W + i];
			const float DY = H[(j + 2) * W + (i + 1)] - H[j * W + (i + 1)];
			const FVector Nrm = FVector(-DX, -DY, 2.f * D.Grid).GetSafeNormal();
			float Rough = 0.9f;
			FLinearColor C = D.Ground(M, Nrm, Rough);
			C.A = 1.f - Rough;
			Verts.Add(D.ToWorld(M, Z) - D.Origin);
			Normals.Add(Nrm);
			Colours.Add(C);
			UV.Add(M / 4.f);
			Tangents.Add(FProcMeshTangent(FVector(1.f, 0.f, 0.f).GetSafeNormal(), false));
			InHole.Add(bHole ? 1 : 0);
		}
	}
	Tris.Reserve(N * N * 6);
	for (int32 j = 0; j < N; ++j)
	{
		for (int32 i = 0; i < N; ++i)
		{
			const int32 A = j * V + i, B = A + 1, C = A + V, E = C + 1;
			// A quad wholly in the hole is gone; one on its edge keeps its outer corners.
			if (InHole[A] && InHole[B] && InHole[C] && InHole[E]) continue;
			if (!(InHole[A] && InHole[E] && InHole[C])) { Tris.Add(A); Tris.Add(C); Tris.Add(E); }
			if (!(InHole[A] && InHole[B] && InHole[E])) { Tris.Add(A); Tris.Add(E); Tris.Add(B); }
		}
	}
	if (Tris.Num() == 0) return false;
	UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(this);
	Mesh->SetupAttachment(RootComponent);
	Mesh->bUseAsyncCooking = true;
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
	Mesh->SetCollisionObjectType(ECC_WorldStatic);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->LDMaxDrawDistance = D.DrawDistance;
	Mesh->SetCachedMaxDrawDistance(D.DrawDistance);
	Mesh->CreateMeshSection_LinearColor(0, Verts, Tris, Normals, UV, Colours, Tangents, true);
	if (GroundMat) Mesh->SetMaterial(0, GroundMat);
	Mesh->RegisterComponent();
	Chunks.Add(Mesh);
	BuiltCells.Add(Cell);
	++Built;
	return true;
}

namespace WRLandDeepSea
{
	/** (slice 10) A map's own land (the round island) keeps the chunks of its Ocean's sea however deep: the Kelp Forest's
	 *  and the Reef and the Drop's zones (O4, O5, as on the Old Island) run out past the reef to the Blue Wall and the abyss
	 *  (-90 m), under the land's seaFloor, and are ground divers swim down to. True when any zone cell of the chunk's box
	 *  (map metres) is one of theirs. The Old Island's lands (no map of their own) never keep one. */
	static bool Keeps(const FWRLandDef& D, const FVector2D& Min, const FVector2D& Max)
	{
		// (12-08) The edge's band, all of it: under the shallow floor's cut-off it went unbuilt, and the floor ended in a
		// straight line partway down its fall, nothing past it.
		if (D.bHeightfield && D.EdgeBand > 0.f && (Min.X < D.MapBox.Min.X + D.EdgeBand || Min.Y < D.MapBox.Min.Y + D.EdgeBand
			|| Max.X > D.MapBox.Max.X - D.EdgeBand || Max.Y > D.MapBox.Max.Y - D.EdgeBand)) return true;
		if (D.Map.IsEmpty() || !D.bHeightfield || D.GridRows.Num() == 0 || D.GridCell <= 0.f) return false;
		static const FName Kelp(TEXT("O4")), Reef(TEXT("O5"));
		TArray<TCHAR, TInlineAllocator<4>> Letters;
		for (const FWRLandZone& Z : D.Zones) if (Z.Letter != 0 && (Z.Id == Kelp || Z.Id == Reef)) Letters.Add(Z.Letter);
		if (Letters.Num() == 0) return false;
		for (double Y = Min.Y + D.GridCell * 0.5; Y < Max.Y; Y += D.GridCell)
		{
			for (double X = Min.X + D.GridCell * 0.5; X < Max.X; X += D.GridCell)
			{
				if (Letters.Contains(D.GridLetter(FVector2D(X, Y)))) return true;
			}
		}
		return false;
	}
}

bool AWRLand::BuildHeightfieldChunk(const FIntPoint& Cell, bool bAsync)
{
	// One chunk of a heightfield land: its samples as vertices (so the ground is exactly the file's, every machine the
	// same), normals from the neighbouring samples, colours from the zone grid and the sample's surface, and no triangle
	// with a corner where the land has no ground (the strip under the island's own landscape).
	const FWRLandDef& D = *Def();
	const int32 Q = FMath::Max(1, FMath::RoundToInt(D.Chunk / D.HfStep));
	const int32 I0 = Cell.X * Q, J0 = Cell.Y * Q;
	const int32 NI = FMath::Min(Q, D.HfN - 1 - I0), NJ = FMath::Min(Q, D.HfN - 1 - J0);
	if (NI <= 0 || NJ <= 0) return false;
	const bool bSurface = D.HfSurface.Num() == D.HfHeights.Num();
	// Another live land cuts part of this one (the Graveyard opening Rootgrave in the forest's ground): test only chunks
	// that touch a cut box.
	bool bCuts = false;
	{
		const FBox2D ChunkBox(D.HfOrigin + FVector2D(float(I0), float(J0)) * D.HfStep, D.HfOrigin + FVector2D(float(I0 + NI), float(J0 + NJ)) * D.HfStep);
		for (const FWRLandDef& Other : WRLand::All())
		{
			if (Other.Id == D.Id || !WRLand::IsLive(Other)) continue;
			for (const FWRLandDef::FCut& C : Other.Cuts) bCuts |= C.Land == D.Id && C.Box.Intersect(ChunkBox);
		}
	}
	float Top = -1e6f;
	bool bAny = false;
	for (int32 j = 0; j <= NJ; ++j)
	{
		for (int32 i = 0; i <= NI; ++i)
		{
			Top = FMath::Max(Top, D.HfSample(I0 + i, J0 + j));
			bAny |= !bSurface || D.HfSurface[(J0 + j) * D.HfN + (I0 + i)] != FWRLandDef::HfHidden;
		}
	}
	// All of it the island's, or open sea floor the sea covers: nothing to build (but a map's own Ocean's deep sea).
	if (!bAny) return false;
	if (Top < D.SeaFloor + 1.5f && !WRLandDeepSea::Keeps(D, D.HfOrigin + FVector2D(float(I0), float(J0)) * D.HfStep, D.HfOrigin + FVector2D(float(I0 + NI), float(J0 + NJ)) * D.HfStep)) return false;
	const int32 VX = NI + 1, VY = NJ + 1;
	const bool bLook = GetNetMode() != NM_DedicatedServer;
	TArray<FVector> Verts;
	TArray<FVector> Normals;
	TArray<FLinearColor> Colours;
	TArray<FVector2D> UV;
	TArray<FVector2D> UV1, UV2, UV3;   // a layered ground's mix (FWRLandDef::HfLayers)
	const bool bLayers = bLook && D.bLayered;
	TArray<FProcMeshTangent> Tangents;
	TArray<int32> Tris;
	TArray<uint8> Gone;
	Verts.Reserve(VX * VY);
	Normals.Reserve(VX * VY);
	Colours.Reserve(VX * VY);
	UV.Reserve(VX * VY);
	Tangents.Reserve(VX * VY);
	Gone.Reserve(VX * VY);
	for (int32 j = 0; j < VY; ++j)
	{
		for (int32 i = 0; i < VX; ++i)
		{
			const int32 SI = I0 + i, SJ = J0 + j;
			const FVector2D M = D.HfOrigin + FVector2D(float(SI), float(SJ)) * D.HfStep;
			const float Z = D.HfSample(SI, SJ);
			const float DX = D.HfSample(SI + 1, SJ) - D.HfSample(SI - 1, SJ);
			const float DY = D.HfSample(SI, SJ + 1) - D.HfSample(SI, SJ - 1);
			const FVector Nrm = FVector(-DX, -DY, 2.f * D.HfStep).GetSafeNormal();
			// The colour is looks only: a dedicated server builds the shape (collision) and skips it.
			float Rough = 0.9f;
			FLinearColor C = bLook ? D.HfGround(SI, SJ, Nrm, Rough) : FLinearColor::White;
			C.A = 1.f - Rough;
			Verts.Add(D.ToWorld(M, Z) - D.Origin);
			Normals.Add(Nrm);
			Colours.Add(C);
			const float ShoreWet = D.HfWet(SI, SJ);
			UV.Add(ShoreWet >= 0.f ? FVector2D(ShoreWet, 0.f) : M / 4.f);
			if (bLayers)
			{
				float L[6];
				D.HfLayers(SI, SJ, L);
				UV1.Add(FVector2D(L[0], L[1]));
				UV2.Add(FVector2D(L[2], L[3]));
				UV3.Add(FVector2D(L[4], L[5]));
			}
			Tangents.Add(FProcMeshTangent(FVector(1.f, 0.f, 0.f), false));
			Gone.Add((bSurface && D.HfSurface[SJ * D.HfN + SI] == FWRLandDef::HfHidden) || (bCuts && D.CutAt(M)) ? 1 : 0);
		}
	}
	Tris.Reserve(NI * NJ * 6);
	for (int32 j = 0; j < NJ; ++j)
	{
		for (int32 i = 0; i < NI; ++i)
		{
			const int32 A = j * VX + i, B = A + 1, C = A + VX, E = C + 1;
			if (Gone[A] || Gone[B] || Gone[C] || Gone[E]) continue;
			Tris.Append({ A, C, E, A, E, B });
		}
	}
	if (Tris.Num() == 0) return false;
	UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(this);
	Mesh->SetupAttachment(RootComponent);
	Mesh->bUseAsyncCooking = bAsync;
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
	Mesh->SetCollisionObjectType(ECC_WorldStatic);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->LDMaxDrawDistance = D.DrawDistance;
	Mesh->SetCachedMaxDrawDistance(D.DrawDistance);
	if (bLayers) Mesh->CreateMeshSection_LinearColor(0, Verts, Tris, Normals, UV, UV1, UV2, UV3, Colours, Tangents, true);
	else Mesh->CreateMeshSection_LinearColor(0, Verts, Tris, Normals, UV, Colours, Tangents, true);
	if (GroundMID) Mesh->SetMaterial(0, GroundMID);
	else if (GroundMat) Mesh->SetMaterial(0, GroundMat);
	Mesh->RegisterComponent();
	Chunks.Add(Mesh);
	BuiltCells.Add(Cell);
	++Built;
	return true;
}

// ================================================================================================ far detail levels
// The round island (FWRLandDef::bLod) is too big to build whole at full detail: each chunk is built at the detail its
// distance from your view wants (every sample near you, every 2nd, 4th, 8th further off), with a skirt hanging under its
// edge so a coarser neighbour never shows a crack, and it has collision only near a body that could stand on it (players
// within CollisionRange, anyone else on their own chunk and the next). A dedicated server draws nothing, so it only
// builds the ground under bodies. Rebuilt as you move, nearest first, a few a frame.

void AWRLand::LodStart()
{
	const FWRLandDef& D = *Def();
	const int32 Q = FMath::Max(1, FMath::RoundToInt(D.Chunk / D.HfStep));
	const int32 NC = FMath::DivideAndRoundUp(D.HfN - 1, Q);
	const float Span = Q * D.HfStep;
	int32 DeepSea = 0;
	for (int32 y = 0; y < NC; ++y)
	{
		for (int32 x = 0; x < NC; ++x)
		{
			float Top = -1e6f;
			for (int32 j = 0; j <= Q; j += 2) for (int32 i = 0; i <= Q; i += 2) Top = FMath::Max(Top, D.HfSample(x * Q + i, y * Q + j));
			if (Top >= D.SeaFloor + 1.5f) LodCells.Add(FIntPoint(x, y));
			else if (WRLandDeepSea::Keeps(D, D.HfOrigin + FVector2D(float(x), float(y)) * Span, D.HfOrigin + FVector2D(float(x + 1), float(y + 1)) * Span))
			{
				// (Its Ocean's deep sea: built and drawn as every other chunk, far detail levels and collision near bodies.)
				LodCells.Add(FIntPoint(x, y));
				++DeepSea;
			}
		}
	}
	if (DeepSea > 0) UE_LOG(LogWildreach, Log, TEXT("LAND %s: %d chunks of its Ocean's sea kept under the sea floor (%.0f m)"), *LandId.ToString(), DeepSea, D.SeaFloor);
	// Where players first stand (the camps, Hearthmoot's gates): solid at once, the game mode places people right after.
	int32 Made = 0;
	for (const FVector2D& P : D.BuildFirst)
	{
		for (int32 dy = -1; dy <= 1; ++dy) for (int32 dx = -1; dx <= 1; ++dx)
		{
			const FVector2D At = P + FVector2D(dx, dy) * 70.f;
			const FIntPoint Cell(FMath::FloorToInt((At.X - D.HfOrigin.X) / Span), FMath::FloorToInt((At.Y - D.HfOrigin.Y) / Span));
			const FLodChunk* Have = LodChunks.Find(Cell);
			if ((!Have || !Have->bCollision) && LodCells.Contains(Cell) && BuildLodChunk(Cell, 0, true, false)) ++Made;
		}
	}
	UE_LOG(LogWildreach, Log, TEXT("LAND %s: %d chunks above the sea floor, %d built solid at load where players first stand"), *LandId.ToString(), LodCells.Num(), Made);
	if (GetNetMode() != NM_DedicatedServer && D.EdgeBand > 0.f) BuildFarFloor();
}

void AWRLand::BuildFarFloor()
{
	// The sea is see-through (the ocean's Opacity 0.6): past the grid's edge, with no floor under it, the water showed
	// the empty fog there, and from high up (the Storm peaks' Eyrie) the grid's square stood out on the sea as a straight
	// edge however deep the floor fell before it (12-07/08). A ring of floor from the edge out under the whole sea: at
	// the edge exactly the band's depth (so the two meet on one line), easing down to sea.farFloorDepth further out.
	const FWRLandDef& D = *Def();
	if (!D.bHeightfield || D.HfN < 2) return;
	// From each edge sample's own height (the band's fall, or deeper where the sea is: the Blue Wall's), easing down to
	// sea.farFloorDepth. (12-08: a 130 m fall over the band's last 240 m was a 28 degree slope shaded darker than the
	// flat floor either side of it, and the edge showed as a straight dark stripe instead: the fall is gentle now, 30 m
	// over 600 m, and this floor eases on from it.)
	const float FarDepth = WRTune(TEXT("sea.farFloorDepth"), -420.f);
	const float Ease = FMath::Max(100.f, WRTune(TEXT("sea.farFloorEase"), 5000.f));
	const FVector2D Lo = D.MapBox.Min, Hi = D.MapBox.Max;
	// Out to the sea's own edge, not past it (a floor with no water over it would lie in the open far off).
	const float SeaHalf = WRTune(TEXT("sea.extent"), 6553600.f) / 200.f;
	const float GridHalf = FMath::Max(FMath::Max(FMath::Abs(Lo.X), FMath::Abs(Lo.Y)), FMath::Max(FMath::Abs(Hi.X), FMath::Abs(Hi.Y)));
	const float Reach = FMath::Max(1000.f, FMath::Min(WRTune(TEXT("sea.farFloorReach"), 25000.f), SeaHalf - GridHalf - 300.f));
	// The rings' distances out from the edge (m), closer together near it where the floor still bends.
	TArray<float> Rings;
	for (const float R : { 0.f, 150.f, 400.f, 900.f, 1800.f, 3500.f, 7000.f, 14000.f }) if (R < Reach) Rings.Add(R);
	Rings.Add(Reach);
	const int32 Seg = FMath::Max(8, FMath::RoundToInt((D.HfN - 1) * D.HfStep / FMath::Max(50.f, D.Chunk)));   // along each side
	const bool bLayers = D.bLayered;
	TArray<FVector> Verts;
	TArray<FVector> Normals;
	TArray<FLinearColor> Colours;
	TArray<FVector2D> UV, UV1, UV2, UV3;
	TArray<FProcMeshTangent> Tangents;
	TArray<int32> Tris;
	// Each side a strip from corner to corner, its square grown by r at each ring (the corners meet on the diagonals).
	const FVector2D Corner[4] = { FVector2D(Lo.X, Lo.Y), FVector2D(Hi.X, Lo.Y), FVector2D(Hi.X, Hi.Y), FVector2D(Lo.X, Hi.Y) };
	const FVector2D Out[4] = { FVector2D(-1, -1), FVector2D(1, -1), FVector2D(1, 1), FVector2D(-1, 1) };
	for (int32 s = 0; s < 4; ++s)
	{
		const int32 A = s, B = (s + 1) % 4;
		const int32 Base = Verts.Num();
		for (int32 k = 0; k < Rings.Num(); ++k)
		{
			const float R = Rings[k];
			for (int32 t = 0; t <= Seg; ++t)
			{
				const float F = float(t) / Seg;
				const FVector2D OnEdge = FMath::Lerp(Corner[A], Corner[B], F);
				const FVector2D M = FMath::Lerp(Corner[A] + Out[A] * R, Corner[B] + Out[B] * R, F);
				// Its height, colour and mix from the edge's own sample there (the band's chunks end in the same).
				const int32 SI = FMath::Clamp(FMath::RoundToInt((OnEdge.X - D.HfOrigin.X) / D.HfStep), 0, D.HfN - 1);
				const int32 SJ = FMath::Clamp(FMath::RoundToInt((OnEdge.Y - D.HfOrigin.Y) / D.HfStep), 0, D.HfN - 1);
				const float Edge = D.HfSample(SI, SJ);
				const float Z = FMath::Lerp(Edge, FMath::Min(Edge, FarDepth), 1.f - FMath::Exp(-R / Ease));
				float Rough = 0.9f;
				FLinearColor C = D.HfGround(SI, SJ, FVector::UpVector, Rough);
				C.A = 1.f - Rough;
				Verts.Add(D.ToWorld(M, Z) - D.Origin);
				Normals.Add(FVector::UpVector);
				Colours.Add(C);
				UV.Add(M / 4.f);
				if (bLayers)
				{
					float L[6];
					D.HfLayers(SI, SJ, L);
					UV1.Add(FVector2D(L[0], L[1]));
					UV2.Add(FVector2D(L[2], L[3]));
					UV3.Add(FVector2D(L[4], L[5]));
				}
				Tangents.Add(FProcMeshTangent(FVector(1.f, 0.f, 0.f), false));
			}
		}
		// Facing up: the edge runs A to B clockwise seen from above (x east, y south), the rings outward.
		for (int32 k = 0; k + 1 < Rings.Num(); ++k)
		{
			for (int32 t = 0; t < Seg; ++t)
			{
				const int32 P = Base + k * (Seg + 1) + t, Q = P + 1, P2 = P + Seg + 1, Q2 = P2 + 1;
				Tris.Append({ P, Q, Q2, P, Q2, P2 });
			}
		}
	}
	// Face every triangle up, wound as the chunks' are (A, C, E: seen from above their corners go one way, the cross of
	// the first two sides points down in Unreal's left-handed axes). 12-08: wound the other way, it faced down, was culled
	// from above, and past the edge the sea showed no floor again with the seam as straight as before.
	for (int32 i = 0; i + 2 < Tris.Num(); i += 3)
	{
		const FVector N = FVector::CrossProduct(Verts[Tris[i + 1]] - Verts[Tris[i]], Verts[Tris[i + 2]] - Verts[Tris[i]]);
		if (N.Z > 0.f) Swap(Tris[i + 1], Tris[i + 2]);
	}
	UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(this);
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetCastShadow(false);
	if (bLayers) Mesh->CreateMeshSection_LinearColor(0, Verts, Tris, Normals, UV, UV1, UV2, UV3, Colours, Tangents, false);
	else Mesh->CreateMeshSection_LinearColor(0, Verts, Tris, Normals, UV, Colours, Tangents, false);
	if (GroundMID) Mesh->SetMaterial(0, GroundMID);
	else if (GroundMat) Mesh->SetMaterial(0, GroundMat);
	Mesh->RegisterComponent();
	UE_LOG(LogWildreach, Log, TEXT("LAND %s: the sea floor past the edge, on from the edge's own depth down to %.0f m, %.0f km out (%d triangles)"), *LandId.ToString(), FarDepth, Reach / 1000.f, Tris.Num() / 3);
}

void AWRLand::LodTick(float DeltaSeconds)
{
	const FWRLandDef& D = *Def();
	UWorld* W = GetWorld();
	if (!W) return;
	const int32 Q = FMath::Max(1, FMath::RoundToInt(D.Chunk / D.HfStep));
	const float Span = Q * D.HfStep;
	const bool bDraw = GetNetMode() != NM_DedicatedServer;
	const auto CellOf = [&](const FVector2D& M) { return FIntPoint(FMath::FloorToInt((M.X - D.HfOrigin.X) / Span), FMath::FloorToInt((M.Y - D.HfOrigin.Y) / Span)); };
	LodCheck -= DeltaSeconds;
	if (LodCheck <= 0.f)
	{
		LodCheck = 0.4f;
		++LodPasses;
		// Where the views are (ground drawn) and where bodies are (ground to stand on), in map metres.
		TArray<FVector2D> Views;
		struct FBody { FVector2D At; float R; };
		TArray<FBody> Bodies;
		for (FConstPlayerControllerIterator It = W->GetPlayerControllerIterator(); It; ++It)
		{
			const APlayerController* PC = It->Get();
			if (!PC) continue;
			if (bDraw && PC->IsLocalController())
			{
				const APawn* P = PC->GetPawn();
				const FVector Cam = PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : (P ? P->GetActorLocation() : FVector::ZeroVector);
				Views.Add(D.ToMap(Cam));
			}
			if (const APawn* P = PC->GetPawn()) Bodies.Add({ D.ToMap(P->GetActorLocation()), D.CollisionRange });
		}
		// Everyone else (creatures, mounts, other players on a client): their own chunk and the next.
		for (TActorIterator<APawn> It(W); It; ++It) Bodies.Add({ D.ToMap(It->GetActorLocation()), Span });
		// Nobody may stand on nothing: a body's own chunk without collision is made solid now, not in the queue.
		for (const FBody& B : Bodies)
		{
			const FIntPoint Cell = CellOf(B.At);
			const FLodChunk* Have = LodChunks.Find(Cell);
			if ((!Have || !Have->bCollision) && LodCells.Contains(Cell)) BuildLodChunk(Cell, 0, true, false);
		}
		const int32 MaxLevel = D.LodRanges.Num();
		const float HalfDiag = Span * 0.7072f;
		TArray<FLodJob> Jobs;
		// Which chunks are near a body, from the bodies' side (12-27: every chunk asked every body, 1,700 by 300, a few ms
		// of one frame every 0.4 s).
		TMap<FIntPoint, float> Stand;
		for (const FBody& B : Bodies)
		{
			const FIntPoint Mid = CellOf(B.At);
			const int32 Reach = FMath::CeilToInt((B.R + HalfDiag) / Span);
			for (int32 y = -Reach; y <= Reach; ++y)
			{
				for (int32 x = -Reach; x <= Reach; ++x)
				{
					const FIntPoint Cell = Mid + FIntPoint(x, y);
					const FVector2D C = D.HfOrigin + (FVector2D(Cell) + FVector2D(0.5f, 0.5f)) * Span;
					const float Dist = FMath::Max(0.f, float(FVector2D::Distance(C, B.At)) - HalfDiag);
					if (Dist >= B.R) continue;
					float& Best = Stand.FindOrAdd(Cell, 1e12f);
					Best = FMath::Min(Best, Dist);
				}
			}
		}
		for (const FIntPoint& Cell : LodCells)
		{
			const FVector2D C = D.HfOrigin + (FVector2D(Cell) + FVector2D(0.5f, 0.5f)) * Span;
			float DV = 1e12f;
			for (const FVector2D& V : Views) DV = FMath::Min(DV, float(FVector2D::Distance(C, V)));
			DV = FMath::Max(0.f, DV - HalfDiag);
			int32 Level = -1;
			if (Views.Num())
			{
				Level = MaxLevel;
				for (int32 k = 0; k < MaxLevel; ++k) if (DV < D.LodRanges[k]) { Level = k; break; }
			}
			const float* Near = Stand.Find(Cell);
			const bool bCol = Near != nullptr;
			const float DB = Near ? *Near : 1e12f;
			if (bCol) Level = 0;
			const FLodChunk* Have = LodChunks.Find(Cell);
			if ((Have ? Have->Level : -1) == Level && (Have && Have->bCollision) == bCol) continue;
			// Ground to stand on first (nearest first), then what you see (nearest first), a chunk going away last.
			Jobs.Add({ Cell, int8(Level), bCol, bCol ? DB - 1e9f : (Level < 0 ? 1e12f : DV) });
		}
		Jobs.Sort([](const FLodJob& A, const FLodJob& B) { return A.Priority > B.Priority; });
		LodJobs = MoveTemp(Jobs);
	}
	// A few chunks a frame (a far one is a fraction of a near one's work); more while the island first comes in.
	float Budget = bLodFirstPass ? 24.f : float(D.ChunksPerFrame);
	// (12-27) and no more than a few ms of it once you're playing: running or flying fast it was long frame after long frame.
	const double Until = bLodFirstPass ? TNumericLimits<double>::Max() : FPlatformTime::Seconds() + WRTune(TEXT("perf.groundMsPerFrame"), 2.5f) / 1000.0;
	while (LodJobs.Num() && Budget > 0.f && FPlatformTime::Seconds() < Until)
	{
		const FLodJob J = LodJobs.Pop(EAllowShrinking::No);
		FLodChunk* Have = LodChunks.Find(J.Cell);
		if ((Have ? Have->Level : -1) == J.Level && (Have && Have->bCollision) == J.bCollision) continue;
		if (J.Level < 0)
		{
			if (Have && Have->Mesh)
			{
				Chunks.Remove(Have->Mesh);
				Have->Mesh->DestroyComponent();
			}
			LodChunks.Remove(J.Cell);
			Budget -= 0.05f;
			continue;
		}
		BuildLodChunk(J.Cell, J.Level, J.bCollision, true);
		Budget -= 1.f / float(1 << (2 * J.Level));
	}
	if (bLodFirstPass && LodPasses > 0 && LodJobs.Num() == 0)
	{
		bLodFirstPass = false;
		bGroundDone = true;
		UE_LOG(LogWildreach, Log, TEXT("LAND %s ground in: %d chunks drawn"), *LandId.ToString(), LodChunks.Num());
	}
}

// (12-28) Cliffs. On the ground's 4 m grid a wall that crosses it on the slant came out as a comb (its rim a stair of
// squares, a fold down the face at every step), and a face 100 m tall was one flat stretched pane. Two things, both worked
// out from the samples alone, so every chunk, every machine and the ground's collision agree:
//  - the points along a cliff's rim and its foot slide (0.6 of a square at most) onto the smooth line the cliff really runs along;
//  - its tall edges are split into rows, pushed out and in as rock: buttresses with gullies between, ribs, layers.
// Heights never change. None of it within reach of a cave's mouth, on a road, where rock or ice walls are grown
// (AWRLandCaves), or round anything that stands on a cliff (Data/cliff_keep.json, Tools/terrain/cliff_keep.mjs).
namespace WRLandCliff
{
	struct FPoint
	{
		FVector2D Shift = FVector2D::ZeroVector;   // (m)
		FVector2D Out = FVector2D::ZeroVector;     // the way out of the face (unit)
		float Mid = 0.f;                           // how far down a face it is (0 at the rim and the foot)
		float Drop = 0.f;                          // the fall round it (m)
		float Keep = 0.f;                          // 0: left as it is
	};

	float Sm(float A, float B, float X)
	{
		const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	/** Cliff_keep.json's circles (map m: x, y, radius), by 40 m square. */
	const TMap<FIntPoint, TArray<FVector>>& Kept()
	{
		static TMap<FIntPoint, TArray<FVector>> All;
		static bool bRead = false;
		if (!bRead)
		{
			bRead = true;
			FString Text;
			TSharedPtr<FJsonObject> J;
			const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
			if (FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Data/cliff_keep.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) && J.IsValid() && J->TryGetArrayField(TEXT("keep"), List))
			{
				for (int32 i = 0; i + 2 < List->Num(); i += 3)
				{
					const FVector K((*List)[i]->AsNumber(), (*List)[i + 1]->AsNumber(), (*List)[i + 2]->AsNumber());
					const float R = K.Z + 8.f;
					for (int32 y = FMath::FloorToInt((K.Y - R) / 40.f); y <= FMath::FloorToInt((K.Y + R) / 40.f); ++y)
						for (int32 x = FMath::FloorToInt((K.X - R) / 40.f); x <= FMath::FloorToInt((K.X + R) / 40.f); ++x) All.FindOrAdd(FIntPoint(x, y)).Add(K);
				}
			}
		}
		return All;
	}

	FPoint At(const FWRLandDef& D, int32 SI, int32 SJ, int32 Sx)
	{
		FPoint P;
		const float Step = D.HfStep * Sx, H = D.HfSample(SI, SJ);
		float Hi = H, Lo = H;
		for (int32 j = -1; j <= 1; ++j) for (int32 i = -1; i <= 1; ++i)
		{
			const float V = D.HfSample(SI + i * Sx, SJ + j * Sx);
			Hi = FMath::Max(Hi, V);
			Lo = FMath::Min(Lo, V);
		}
		P.Drop = Hi - Lo;
		const float Steep = FMath::Max(Hi - H, H - Lo) / Step;
		if (Steep < 1.2f) return P;
		// The ground smoothed over a square or so: its slope there, and how far this point is from half way up the face.
		float Sum = 0.f, W = 0.f, Gx = 0.f, Gy = 0.f;
		for (int32 j = -2; j <= 2; ++j) for (int32 i = -2; i <= 2; ++i)
		{
			static const float K[3] = { 1.f, 0.6065f, 0.1353f };
			const float Wt = K[FMath::Abs(i)] * K[FMath::Abs(j)], V = D.HfSample(SI + i * Sx, SJ + j * Sx) - H;
			Sum += V * Wt;
			Gx += V * Wt * i;
			Gy += V * Wt * j;
			W += Wt;
		}
		const float G = FMath::Sqrt(Gx * Gx + Gy * Gy) / W;
		if (G < 0.12f * P.Drop || G < 0.01f) return P;   // (a blade or a needle one point wide: no face to follow)
		const FVector2D Up = FVector2D(Gx, Gy) / (G * W);
		P.Out = -Up;
		// what leaves it as it is
		const FVector2D M = D.HfOrigin + FVector2D(float(SI), float(SJ)) * D.HfStep;
		float Keep = Sm(0.12f, 0.2f, G / P.Drop);
		for (int32 j = -3; j <= 3 && Keep > 0.f; ++j) for (int32 i = -3; i <= 3; ++i)
		{
			const uint8 C = D.HfSurfaceAt(SI + i, SJ + j);
			if (C == FWRLandDef::HfHidden) { Keep = 0.f; break; }
			if (FMath::Abs(i) > 1 || FMath::Abs(j) > 1) continue;
			// (round_ground.mjs SURF: roads, the plaza, the snow road, verges, trails, the Desert's and the Graveyard's paving)
			if (C == 7 || C == 10 || C == 11 || C == 57 || C == 58 || C == 62 || C == 87 || C == 101 || C == 128 || D.SlopeIceClasses.Contains(C) || D.RockWallAnywhere.Contains(C)) { Keep = 0.f; break; }
		}
		if (Keep > 0.f && !D.RockWallBiome.IsNone() && D.BiomeAtMap(M) == D.RockWallBiome) Keep = 0.f;
		if (Keep > 0.f)
		{
			if (const TArray<FVector>* Here = Kept().Find(FIntPoint(FMath::FloorToInt(M.X / 40.f), FMath::FloorToInt(M.Y / 40.f))))
			{
				for (const FVector& K : *Here) Keep = FMath::Min(Keep, Sm(K.Z, K.Z + 8.f, float(FVector2D::Distance(M, FVector2D(K.X, K.Y)))));
			}
		}
		P.Keep = Keep;
		if (Keep <= 0.f) return P;
		const float R = (Hi - H) / FMath::Max(0.01f, P.Drop), End = 1.f - Sm(0.1f, 0.3f, FMath::Min(R, 1.f - R));
		const float Away = (Sum / W + H - (Hi + Lo) * 0.5f) / G;   // (squares uphill of the line half way up the face)
		const float Want = R < 0.5f ? 0.2f : -0.2f;
		P.Shift = Up * (FMath::Clamp(Want - Away, -0.6f, 0.6f) * Step * End * Sm(1.2f, 2.4f, Steep) * Keep);
		P.Mid = (1.f - End) * Sm(1.2f, 2.4f, Steep) * Keep;
		return P;
	}

	/** How far the rock stands out of (+) or back in (-) a face at P (map m), on a face Drop m tall. */
	float Relief(const FVector& P, float Drop)
	{
		const auto N = [](float X, float Y, float Z) { return FMath::PerlinNoise3D(FVector(X, Y, Z)); };
		const float Tall = Sm(6.f, 45.f, Drop);
		const float Butt = 2.4f * FMath::Abs(N(P.X / 37.f + 3.1f, P.Y / 37.f, P.Z / 190.f)) - 0.5f;
		const float Rib = 2.2f * FMath::Abs(N(P.X / 13.f, P.Y / 13.f + 7.7f, P.Z / 70.f)) - 0.45f;
		// its layers: each stands out or back by its own amount, the amount wandering along the face
		const float T = P.Z / 6.7f + 1.5f * N(P.X / 90.f, P.Y / 90.f, 3.3f), F = FMath::FloorToFloat(T);
		const auto Layer = [&](float K) { return N(K * 0.737f + 0.31f, P.X / 34.f, P.Y / 34.f); };
		const float Bed = FMath::Lerp(Layer(F), Layer(F + 1.f), Sm(0.72f, 1.f, T - F));
		return FMath::Clamp(Butt * (0.7f + 2.6f * Tall) + Rib * (0.5f + 0.7f * Tall) + Bed * 1.9f + 0.7f * N(P.X / 5.3f, P.Y / 5.3f, P.Z / 5.3f), -3.2f, 2.4f);
	}

	/** The face's own light and dark there: its layers, and the stains water leaves down it. */
	float Tone(const FVector& P)
	{
		const auto N = [](float X, float Y, float Z) { return FMath::PerlinNoise3D(FVector(X, Y, Z)); };
		const float T = P.Z / 6.7f + 1.5f * N(P.X / 90.f, P.Y / 90.f, 3.3f);
		return (1.f + 0.3f * N(FMath::FloorToFloat(T) * 0.913f + 0.17f, P.X / 120.f, P.Y / 120.f) + 0.24f * N(P.X / 60.f, P.Y / 60.f, P.Z / 40.f)) * (1.f - 0.34f * Sm(0.08f, 0.4f, N(P.X / 7.f, P.Y / 7.f, P.Z / 120.f)));
	}
}

bool AWRLand::BuildLodChunk(const FIntPoint& Cell, int32 Level, bool bCollision, bool bAsync)
{
	const FWRLandDef& D = *Def();
	const int32 Q = FMath::Max(1, FMath::RoundToInt(D.Chunk / D.HfStep));
	const int32 I0 = Cell.X * Q, J0 = Cell.Y * Q;
	const int32 NI = FMath::Min(Q, D.HfN - 1 - I0), NJ = FMath::Min(Q, D.HfN - 1 - J0);
	if (NI <= 0 || NJ <= 0) return false;
	const int32 Sx = 1 << FMath::Clamp(Level, 0, 6);
	TArray<int32> Is, Js;
	for (int32 i = 0; i < NI; i += Sx) Is.Add(i);
	Is.Add(NI);
	for (int32 j = 0; j < NJ; j += Sx) Js.Add(j);
	Js.Add(NJ);
	const int32 VX = Is.Num(), VY = Js.Num();
	const bool bLook = GetNetMode() != NM_DedicatedServer;
	const bool bLayers = bLook && D.bLayered;
	const bool bSurface = D.HfSurface.Num() == D.HfHeights.Num();
	struct FSection
	{
		TArray<FVector> Verts, Normals;
		TArray<FLinearColor> Colours;
		TArray<FVector2D> UV, UV1, UV2, UV3;
		TArray<FProcMeshTangent> Tangents;
		TArray<int32> Tris;
	};
	FSection G, Sk;
	const bool bCliffs = WRTune(TEXT("land.cliffs"), 1.f) > 0.f;
	TArray<WRLandCliff::FPoint> Cliff;   // (the grid's points; the skirts' take theirs again)
	TArray<FVector2D> On;                 // where each stands before its face's relief (map m)
	// (12-28: every tangent was +X, along the normal itself on a face looking that way: such a cliff lost its relief. On a
	// face it runs along the face, the way the rock's texture is laid on it.)
	const auto FaceTangent = [](const FVector& N)
	{
		if (N.Z > 0.7f) return FProcMeshTangent(FVector(1.f, 0.f, 0.f), false);
		FVector T(-N.Y, N.X, 0.f);
		if ((FMath::Abs(T.X) > FMath::Abs(T.Y) ? T.X : T.Y) < 0.f) T = -T;
		return FProcMeshTangent(T.GetSafeNormal(), (N ^ T).Z < 0.f);
	};
	const auto AddVert = [&](FSection& S, int32 SI, int32 SJ, float DropM)
	{
		const FVector2D M = D.HfOrigin + FVector2D(float(SI), float(SJ)) * D.HfStep;
		// (round 11) A far vertex whose square holds any river or stream bed takes that bed's lowest point: picked one sample in
		// Sx, a channel two samples wide was caught by one vertex and missed by the next, and its banks stepped in notches
		// along it seen from afar.
		float Ground = D.HfSample(SI, SJ);
		if (Sx > 1 && bSurface)
		{
			const int32 H2 = Sx / 2;
			for (int32 dj = -H2; dj <= H2; ++dj) for (int32 di = -H2; di <= H2; ++di)
			{
				if (D.HfSurfaceAt(SI + di, SJ + dj) == 1) Ground = FMath::Min(Ground, D.HfSample(SI + di, SJ + dj));
			}
		}
		const float Z = Ground - DropM;
		const float DX = D.HfSample(SI + Sx, SJ) - D.HfSample(SI - Sx, SJ);
		const float DY = D.HfSample(SI, SJ + Sx) - D.HfSample(SI, SJ - Sx);
		FVector Nrm = FVector(-DX, -DY, 2.f * D.HfStep * Sx).GetSafeNormal();
		const WRLandCliff::FPoint Cl = bCliffs ? WRLandCliff::At(D, SI, SJ, Sx) : WRLandCliff::FPoint();
		if (&S == &G) Cliff.Add(Cl);
		FVector2D Stand = M + Cl.Shift;
		if (&S == &G) On.Add(Stand);
		float Rough = 0.9f;
		FLinearColor C = bLook ? D.HfGround(SI, SJ, Nrm, Rough) : FLinearColor::White;
		float L[6] = { 0.f, 0.f, 0.f, 0.f, 0.f, 0.f };
		if (bLayers) D.HfLayers(SI, SJ, L);
		if (bLook && D.bFarBlend && Sx > 1)
		{
			// The ground (and its layers) averaged with four samples half a step off on the diagonals, the vertex's own twice.
			const int32 H2 = Sx / 2;
			C *= 2.f;
			float RSum = Rough * 2.f;
			for (int32 L2 = 0; L2 < 6; ++L2) L[L2] *= 2.f;
			for (const FIntPoint O : { FIntPoint(-H2, -H2), FIntPoint(H2, -H2), FIntPoint(-H2, H2), FIntPoint(H2, H2) })
			{
				const int32 OI = FMath::Clamp(SI + O.X, 0, D.HfN - 1), OJ = FMath::Clamp(SJ + O.Y, 0, D.HfN - 1);
				float R2 = 0.9f;
				C += D.HfGround(OI, OJ, Nrm, R2);
				RSum += R2;
				if (bLayers)
				{
					float L3[6];
					D.HfLayers(OI, OJ, L3);
					for (int32 L2 = 0; L2 < 6; ++L2) L[L2] += L3[L2];
				}
			}
			C /= 6.f;
			Rough = RSum / 6.f;
			for (int32 L2 = 0; L2 < 6; ++L2) L[L2] /= 6.f;
		}
		if (Cl.Mid > 0.f)
		{
			// part way down a face: out and in with its rock, turned to it
			const FVector P(M, Ground);
			const FVector2D T(-Cl.Out.Y, Cl.Out.X);
			const float R0 = WRLandCliff::Relief(P, Cl.Drop), Rs = WRLandCliff::Relief(P + FVector(T * 1.5f, 0.f), Cl.Drop), Rz = WRLandCliff::Relief(P + FVector(0.f, 0.f, 1.5f), Cl.Drop);
			Stand += Cl.Out * (R0 * Cl.Mid);
			Nrm = (Nrm - (FVector(T, 0.f) * (Rs - R0) + FVector(0.f, 0.f, Rz - R0)) * (Cl.Mid / 1.5f)).GetSafeNormal();
			if (bLook) C *= FMath::Lerp(1.f, WRLandCliff::Tone(P), Cl.Mid);
		}
		C.A = 1.f - Rough;
		S.Verts.Add(D.ToWorld(Stand, Z) - D.Origin);
		S.Normals.Add(Nrm);
		S.Colours.Add(C);
		const float ShoreWet = D.HfWet(SI, SJ);
		S.UV.Add(ShoreWet >= 0.f ? FVector2D(ShoreWet, 0.f) : M / 4.f);
		if (bLayers)
		{
			S.UV1.Add(FVector2D(L[0], L[1]));
			S.UV2.Add(FVector2D(L[2], L[3]));
			S.UV3.Add(FVector2D(L[4], L[5]));
		}
		S.Tangents.Add(FaceTangent(Nrm));
	};
	TArray<uint8> Gone;
	Gone.Reserve(VX * VY);
	for (int32 j = 0; j < VY; ++j)
	{
		for (int32 i = 0; i < VX; ++i)
		{
			const int32 SI = I0 + Is[i], SJ = J0 + Js[j];
			AddVert(G, SI, SJ, 0.f);
			Gone.Add(bSurface && D.HfSurface[SJ * D.HfN + SI] == FWRLandDef::HfHidden ? 1 : 0);
		}
	}
	const bool bFlatDiag = WRTune(TEXT("land.flatDiagonal"), 1.f) > 0.f;
	// A tall edge's rows of points between its two ends (the first one's index, how many), made once and shared by the
	// triangles on both its sides; a chunk's neighbour works out the same ones along their border.
	struct FRow { int32 First = 0, Num = 0; };
	TMap<uint64, FRow> Rows;
	const int32 GridVerts = VX * VY;
	TArray<FVector> Turned;   // (their normals, summed from the triangles)
	const float RowH = FMath::Max(1.5f, WRTune(TEXT("land.cliffRow"), 3.5f)) * Sx;
	const auto RowOf = [&](int32 A, int32 B) -> FRow
	{
		if (A > B) Swap(A, B);
		const FVector Pa = G.Verts[A], Pb = G.Verts[B];
		const float Fall = FMath::Abs(Pb.Z - Pa.Z) / 100.f;
		if (!bCliffs || Fall < 1.6f * RowH) return FRow();
		const uint64 Key = (uint64(A) << 32) | uint64(B);
		if (const FRow* Have = Rows.Find(Key)) return *Have;
		const WRLandCliff::FPoint &Ca = Cliff[A], &Cb = Cliff[B];
		FRow Row;
		Row.First = G.Verts.Num();
		Row.Num = FMath::Clamp(FMath::CeilToInt(Fall / RowH), 2, 60) - 1;
		const FVector2D Wa = On[A], Wb = On[B];
		const float Za = float(Pa.Z) / 100.f, Zb = float(Pb.Z) / 100.f, Keep = FMath::Min(Ca.Keep, Cb.Keep), Drop = FMath::Max3(Ca.Drop, Cb.Drop, Fall);
		for (int32 r = 1; r <= Row.Num; ++r)
		{
			const float T = float(r) / (Row.Num + 1);
			FVector2D Out = FMath::Lerp(Ca.Out, Cb.Out, T);
			if (!Out.Normalize()) Out = Ca.Out.IsNearlyZero() ? FVector2D(1.f, 0.f) : Ca.Out;
			// (nothing at an end that is the cliff's rim or foot, all of it 4 m from there)
			const float W = Keep * FMath::Max(FMath::Lerp(Ca.Mid, Cb.Mid, T), WRLandCliff::Sm(0.f, 4.f, FMath::Min(T, 1.f - T) * Fall));
			const FVector P(FMath::Lerp(Wa, Wb, T), FMath::Lerp(Za, Zb, T));
			G.Verts.Add(D.ToWorld(FVector2D(P) + Out * (WRLandCliff::Relief(P, Drop) * W), P.Z) - D.Origin);
			G.Normals.Add(FVector(Out, 0.f));
			FLinearColor C = FMath::Lerp(G.Colours[A], G.Colours[B], T);
			if (bLook) { const float Al = C.A; C *= FMath::Lerp(1.f, WRLandCliff::Tone(P), WRLandCliff::Sm(0.f, 4.f, FMath::Min(T, 1.f - T) * Fall)); C.A = Al; }
			G.Colours.Add(C);
			G.UV.Add(FMath::Lerp(G.UV[A], G.UV[B], T));
			if (bLayers)
			{
				G.UV1.Add(FMath::Lerp(G.UV1[A], G.UV1[B], T));
				G.UV2.Add(FMath::Lerp(G.UV2[A], G.UV2[B], T));
				G.UV3.Add(FMath::Lerp(G.UV3[A], G.UV3[B], T));
			}
			G.Tangents.Add(FaceTangent(FVector(Out, 0.f)));
			Turned.Add(FVector::ZeroVector);
		}
		Rows.Add(Key, Row);
		return Row;
	};
	// The points up an edge from its low end to its high one, both ends in.
	const auto Climb = [&](int32 Lo, int32 Hi, TArray<int32, TInlineAllocator<64>>& Out)
	{
		const FRow R = RowOf(Lo, Hi);
		if (Out.Num() == 0) Out.Add(Lo);
		for (int32 k = 0; k < R.Num; ++k) Out.Add(Lo < Hi ? R.First + k : R.First + R.Num - 1 - k);
		Out.Add(Hi);
	};
	const auto AddTri = [&](int32 A, int32 B, int32 C)
	{
		// Low, middle, high (Even: that order winds as A B C does); one side goes up the long edge, the other over the middle.
		int32 V[3] = { A, B, C };
		bool bEven = true;
		for (const int32 k : { 0, 1, 0 }) if (G.Verts[V[k]].Z > G.Verts[V[k + 1]].Z) { Swap(V[k], V[k + 1]); bEven = !bEven; }
		if ((G.Verts[V[2]].Z - G.Verts[V[0]].Z) / 100.f < 1.6f * RowH || !bCliffs) { G.Tris.Append({ A, B, C }); return; }
		TArray<int32, TInlineAllocator<64>> L, R;
		Climb(V[0], V[2], L);
		Climb(V[0], V[1], R);
		Climb(V[1], V[2], R);
		const auto Tri = [&](int32 P, int32 Q, int32 S)
		{
			if (P == Q || Q == S || P == S) return;
			if (!bEven) Swap(Q, S);
			G.Tris.Append({ P, Q, S });
			const FVector N = (G.Verts[S] - G.Verts[P]) ^ (G.Verts[Q] - G.Verts[P]);
			for (const int32 K : { P, Q, S }) if (K >= GridVerts) Turned[K - GridVerts] += N;
		};
		int32 i = 0, j = 0;
		while (i + 1 < L.Num() || j + 1 < R.Num())
		{
			const bool bRight = i + 1 >= L.Num() || (j + 1 < R.Num() && G.Verts[R[j + 1]].Z <= G.Verts[L[i + 1]].Z);
			if (bRight) { Tri(L[i], R[j], R[j + 1]); ++j; }
			else { Tri(L[i], R[j], L[i + 1]); ++i; }
		}
	};
	for (int32 j = 0; j + 1 < VY; ++j)
	{
		for (int32 i = 0; i + 1 < VX; ++i)
		{
			const int32 A = j * VX + i, B = A + 1, C = A + VX, E = C + 1;
			if (Gone[A] || Gone[B] || Gone[C] || Gone[E]) continue;
			// Split along the diagonal whose ends are closest in height: a steep face running across the grid
			// (a crater wall, a sea cliff, an ice cliff) then has no staircase in its edge or silhouette.
			if (!bFlatDiag || FMath::Abs(G.Verts[A].Z - G.Verts[E].Z) <= FMath::Abs(G.Verts[B].Z - G.Verts[C].Z)) { AddTri(A, C, E); AddTri(A, E, B); }
			else { AddTri(A, C, B); AddTri(C, E, B); }
		}
	}
	if (G.Tris.Num() == 0) return false;
	for (const TPair<uint64, FRow>& Row : Rows)
	{
		// (along the chunk's border the triangles of only one side are here: there the way out of the face, as next door)
		const int32 A = int32(Row.Key >> 32), B = int32(Row.Key & 0xffffffff);
		const bool bBorder = (A % VX == B % VX && (A % VX == 0 || A % VX == VX - 1)) || (A / VX == B / VX && (A / VX == 0 || A / VX == VY - 1));
		if (bBorder) continue;
		for (int32 k = 0; k < Row.Value.Num; ++k)
		{
			const int32 V = Row.Value.First + k;
			FVector N = Turned[V - GridVerts].GetSafeNormal();
			if (N.IsNearlyZero()) continue;
			G.Normals[V] = N;
			G.Tangents[V] = FaceTangent(N);
		}
	}
	if (bLook)
	{
		// The skirt: the chunk's rim, and the same points dropped, joined both ways round (seen from either side).
		TArray<FIntPoint> Rim;
		for (int32 i = 0; i < VX; ++i) Rim.Add(FIntPoint(i, 0));
		for (int32 j = 1; j < VY; ++j) Rim.Add(FIntPoint(VX - 1, j));
		for (int32 i = VX - 2; i >= 0; --i) Rim.Add(FIntPoint(i, VY - 1));
		for (int32 j = VY - 2; j >= 0; --j) Rim.Add(FIntPoint(0, j));
		const float Drop = 2.f + D.HfStep * Sx;
		// (12-28: the ground's own points, copied: up a cliff its rows too)
		const auto Copy = [&](int32 V)
		{
			for (int32 Low = 0; Low < 2; ++Low)
			{
				Sk.Verts.Add(G.Verts[V] - FVector(0.f, 0.f, Low ? Drop * 100.f : 0.f));
				Sk.Normals.Add(G.Normals[V]);
				Sk.Colours.Add(G.Colours[V]);
				Sk.UV.Add(G.UV[V]);
				if (bLayers) { Sk.UV1.Add(G.UV1[V]); Sk.UV2.Add(G.UV2[V]); Sk.UV3.Add(G.UV3[V]); }
				Sk.Tangents.Add(G.Tangents[V]);
			}
		};
		for (int32 r = 0; r + 1 < Rim.Num(); ++r)
		{
			// (Not along a stretch of the rim with no ground over it: a square with a corner in a cut is dropped on both
			// sides of the chunk's edge, so a skirt there hung in the open as a band across the cut. Slice 9: two bands
			// crossed the Great Rift's hole where the chunks' edges run through it.)
			if (Gone[Rim[r].Y * VX + Rim[r].X] || Gone[Rim[r + 1].Y * VX + Rim[r + 1].X]) continue;
			const int32 Va = Rim[r].Y * VX + Rim[r].X, Vb = Rim[r + 1].Y * VX + Rim[r + 1].X;
			const FRow Row = RowOf(Va, Vb);
			int32 T0 = Sk.Verts.Num();
			Copy(Va);
			for (int32 k = 0; k < Row.Num; ++k) Copy(Va < Vb ? Row.First + k : Row.First + Row.Num - 1 - k);
			Copy(Vb);
			for (; T0 + 3 < Sk.Verts.Num(); T0 += 2)
			{
				const int32 B0 = T0 + 1, T1 = T0 + 2, B1 = T0 + 3;
				Sk.Tris.Append({ T0, B0, T1, T1, B0, B1, T0, T1, B0, T1, B1, B0 });
			}
		}
		// And a short one round every cut in it (a cave's mouth, round 14): the caves' skin over the cut lies under the land
		// along its edge, and from inside the cut that step showed as a dark hairline along each edge of it, across the snow
		// in front of the Hollow Ice.
		const auto SquareGone = [&](int32 i, int32 j)
		{
			if (i < 0 || j < 0 || i + 1 >= VX || j + 1 >= VY) return false;   // past the chunk: its rim's skirt
			const int32 A = j * VX + i;
			return Gone[A] || Gone[A + 1] || Gone[A + VX] || Gone[A + VX + 1];
		};
		// (Not round a live content land's hole, slice 9: the Great Rift's own skirt lies a few centimetres under this ground
		// there, BuildHoleRim, and these stood out of it in the cut's notches as dark slivers along the lip.)
		TArray<FVector, TInlineAllocator<2>> RimHoles;   // middle x, y and reach (map m)
		for (const FWRLandDef& C : WRLand::All())
		{
			if (!C.IsContentOnly() || C.GroundDef != &D || !WRLand::IsLive(C)) continue;
			for (const FWRLandFeature& F : C.Features) if (F.Kind == TEXT("hole")) RimHoles.Add(FVector(F.A.X, F.A.Y, F.R + 44.f));
		}
		const auto HoleSkirt = [&](int32 Ai, int32 Aj, int32 Bi, int32 Bj)
		{
			if (RimHoles.Num())
			{
				const FVector2D Mid = D.HfOrigin + FVector2D(float(I0 + Is[Ai] + I0 + Is[Bi]) * 0.5f, float(J0 + Js[Aj] + J0 + Js[Bj]) * 0.5f) * D.HfStep;
				for (const FVector& H : RimHoles) if (FVector2D::Distance(Mid, FVector2D(H.X, H.Y)) < H.Z) return;
			}
			const int32 T0 = Sk.Verts.Num();
			AddVert(Sk, I0 + Is[Ai], J0 + Js[Aj], 0.f);
			// (m: the cave's floor just inside a mouth's cut runs in under the ground's level, and 15 cm left the crack;
			// a cut is only where the cave's air comes within 1.2 m of the surface, so 0.9 m stays in its rock)
			AddVert(Sk, I0 + Is[Ai], J0 + Js[Aj], 0.9f);
			AddVert(Sk, I0 + Is[Bi], J0 + Js[Bj], 0.f);
			AddVert(Sk, I0 + Is[Bi], J0 + Js[Bj], 0.9f);
			const int32 B0 = T0 + 1, T1 = T0 + 2, B1 = T0 + 3;
			Sk.Tris.Append({ T0, B0, T1, T1, B0, B1, T0, T1, B0, T1, B1, B0 });
		};
		for (int32 j = 0; j + 1 < VY; ++j)
		{
			for (int32 i = 0; i + 1 < VX; ++i)
			{
				if (SquareGone(i, j)) continue;
				if (SquareGone(i - 1, j)) HoleSkirt(i, j, i, j + 1);
				if (SquareGone(i + 1, j)) HoleSkirt(i + 1, j, i + 1, j + 1);
				if (SquareGone(i, j - 1)) HoleSkirt(i, j, i + 1, j);
				if (SquareGone(i, j + 1)) HoleSkirt(i, j + 1, i + 1, j + 1);
			}
		}
	}
	FLodChunk& Have = LodChunks.FindOrAdd(Cell);
	UProceduralMeshComponent* Mesh = Have.Mesh;
	if (!Mesh)
	{
		Mesh = NewObject<UProceduralMeshComponent>(this);
		Mesh->SetupAttachment(RootComponent);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->LDMaxDrawDistance = D.DrawDistance;
		Mesh->SetCachedMaxDrawDistance(D.DrawDistance);
		Mesh->RegisterComponent();
		Chunks.Add(Mesh);
		Have.Mesh = Mesh;
	}
	else
	{
		Mesh->ClearAllMeshSections();
	}
	Mesh->bUseAsyncCooking = bAsync;
	if (bCollision)
	{
		Mesh->SetCollisionProfileName(TEXT("BlockAll"));
		Mesh->SetCollisionObjectType(ECC_WorldStatic);
	}
	else
	{
		Mesh->SetCollisionProfileName(TEXT("NoCollision"));
	}
	if (bLayers)
	{
		Mesh->CreateMeshSection_LinearColor(0, G.Verts, G.Tris, G.Normals, G.UV, G.UV1, G.UV2, G.UV3, G.Colours, G.Tangents, bCollision);
		if (Sk.Tris.Num()) Mesh->CreateMeshSection_LinearColor(1, Sk.Verts, Sk.Tris, Sk.Normals, Sk.UV, Sk.UV1, Sk.UV2, Sk.UV3, Sk.Colours, Sk.Tangents, false);
	}
	else
	{
		Mesh->CreateMeshSection_LinearColor(0, G.Verts, G.Tris, G.Normals, G.UV, G.Colours, G.Tangents, bCollision);
		if (Sk.Tris.Num()) Mesh->CreateMeshSection_LinearColor(1, Sk.Verts, Sk.Tris, Sk.Normals, Sk.UV, Sk.Colours, Sk.Tangents, false);
	}
	UMaterialInterface* Mat = GroundMID ? GroundMID.Get() : GroundMat.Get();
	if (Mat)
	{
		Mesh->SetMaterial(0, Mat);
		if (Sk.Tris.Num()) Mesh->SetMaterial(1, Mat);
	}
	Have.Level = int8(Level);
	Have.bCollision = bCollision;
	return true;
}

void AWRLand::StepWet(float DeltaSeconds)
{
	// Rain soaks the ground (darker, glossier) over ~20 s and it dries over a minute after: the land's weather row's kind
	// that waters crops (Rain) at its strength. Looks only, so no server work.
	if (!GroundMID) return;
	WetCheck -= DeltaSeconds;
	if (WetCheck > 0.f) return;
	const float Step = 0.5f;
	WetCheck = Step;
	const FWRLandDef* D = Def();
	float Want = 0.f;
	if (const FWRWeatherNow* W = D ? UWRWeatherSubsystem::For(this, D->Biome) : nullptr)
	{
		const FWRWeatherKind* K = FWRWeatherDefs::Get().Kind(D->Biome, W->Kind);
		if (K && K->bWatersCrops) Want = W->Strength(UWRWeatherSubsystem::Now(this));
	}
	const float Secs = Want > Wet ? WRTune(TEXT("world.landWetIn"), 20.f) : WRTune(TEXT("world.landDryOut"), 60.f);
	const float Next = FMath::FInterpConstantTo(Wet, Want, Step, 1.f / FMath::Max(Secs, 0.1f));
	if (Next != Wet)
	{
		Wet = Next;
		GroundMID->SetScalarParameterValue(TEXT("Wet"), Wet);
	}
}

void AWRLand::SpawnCamps(UWorld* World, const FWRLandDef& D)
{
	// The land's camps (world-map: three per land, the middle one with the starter stations): a PlayerStart tagged with
	// the biome its path starts in (WRGameMode::ChoosePlayerStart and WRBeds pick a new player's camp by it), a safe zone
	// round each (safeRadius m), and the forge, armourer, alchemy table and workbench a short walk inland of the middle
	// one, facing the camp. Only what the map does not already hold is made (a map with them placed keeps its own).
	const TSharedPtr<FJsonObject> Top = D.Section(TEXT("camps"));
	if (!World || World->GetNetMode() == NM_Client || !Top.IsValid()) return;
	// The round island holds several lands' camps: "groups" are more camp lists like the first, each with its own tag.
	TArray<TSharedPtr<FJsonObject>> Groups = { Top };
	const TArray<TSharedPtr<FJsonValue>>* More = nullptr;
	if (Top->TryGetArrayField(TEXT("groups"), More)) for (const TSharedPtr<FJsonValue>& G : *More) if (G->AsObject().IsValid()) Groups.Add(G->AsObject());
	for (const TSharedPtr<FJsonObject>& C : Groups)
	{
	FString TagStr = D.Biome.ToString();
	C->TryGetStringField(TEXT("tag"), TagStr);
	const FName Tag(*TagStr);
	const float SafeR = LNum(C, TEXT("safeRadius"), 40.f) * 100.f;
	const int32 StationsAt = int32(LNum(C, TEXT("stationsAt"), 1.f));
	const float BackM = LNum(C, TEXT("stationsBack"), 25.f);
	const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
	if (!C->TryGetArrayField(TEXT("list"), List)) return;
	bool bHaveStart = false;
	for (TActorIterator<APlayerStart> It(World); It; ++It) bHaveStart |= It->PlayerStartTag == Tag;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	int32 Made = 0;
	for (int32 c = 0; c < List->Num(); ++c)
	{
		const TArray<TSharedPtr<FJsonValue>>* Row = nullptr;
		if (!(*List)[c]->TryGetArray(Row) || Row->Num() < 2) continue;
		const FVector2D M((*Row)[0]->AsNumber(), (*Row)[1]->AsNumber());
		const float Yaw = Row->Num() >= 3 ? float((*Row)[2]->AsNumber()) : 0.f;   // toward the sea the camp looks out on
		// (a 4th number: the camp's floor, map metres: a camp under the ground, the round island's layers' waking halls, 12-02;
		// its starter stations stand on that floor too)
		const bool bFloor = Row->Num() >= 4;
		const float FloorM = bFloor ? float((*Row)[3]->AsNumber()) : 0.f;
		const FVector Camp = bFloor ? D.ToWorld(M, FloorM) : D.GroundPoint(M);
		if (!bHaveStart)
		{
			// A capsule's height over the camp's ground, facing inland (the forest the newcomer walks into).
			const FTransform T(FRotator(0.f, Yaw + 180.f, 0.f), Camp + FVector(0.f, 0.f, WRTune(TEXT("world.landStartLift"), 200.f)));
			if (APlayerStart* S = World->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), T, P))
			{
				S->PlayerStartTag = Tag;
				++Made;
			}
		}
		bool bSafe = false;
		for (TActorIterator<AWRSafeZone> It(World); It; ++It) bSafe |= FVector::Dist2D(It->GetActorLocation(), Camp) < SafeR;
		if (!bSafe)
		{
			if (AWRSafeZone* Z = World->SpawnActor<AWRSafeZone>(AWRSafeZone::StaticClass(), FTransform(Camp + FVector(0.f, 0.f, 100.f)), P))
			{
				Z->Radius = SafeR;
				++Made;
			}
		}
		const TArray<TSharedPtr<FJsonValue>>* Kinds = nullptr;
		if (c == StationsAt && C->TryGetArrayField(TEXT("stations"), Kinds) && Kinds->Num())
		{
			bool bStations = false;
			for (TActorIterator<AWRStation> It(World); It; ++It) bStations |= FVector::Dist2D(It->GetActorLocation(), Camp) < SafeR;
			if (!bStations)
			{
				const FVector2D Sea(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw)));
				const FVector2D Side(-Sea.Y, Sea.X);
				// Round a work yard BackM inland of the camp's middle: in a U open toward the camp, 8 m out from the yard's
				// middle, 30 degrees apart, each facing the middle (11-22: in a row across an empty plain).
				const FVector2D Yard = M - Sea * (BackM - 4.f);
				for (int32 k = 0; k < Kinds->Num(); ++k)
				{
					const float A = FMath::DegreesToRadians((k - (Kinds->Num() - 1) * 0.5f) * 30.f);
					const FVector2D Out = -Sea * FMath::Cos(A) + Side * FMath::Sin(A);
					const FVector2D Spot = Yard + Out * 8.f;
					const FTransform T(FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(-Out.Y, -Out.X)), 0.f), (bFloor ? D.ToWorld(Spot, FloorM) : D.GroundPoint(Spot)) + FVector(0.f, 0.f, 40.f));
					if (AWRStation* St = World->SpawnActorDeferred<AWRStation>(AWRStation::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
					{
						St->StationType = FName(*(*Kinds)[k]->AsString());
						St->FinishSpawning(T);
						++Made;
					}
				}
			}
		}
	}
	UE_LOG(LogWildreach, Log, TEXT("LAND %s camps %s: %s; made %d start(s) / safe zone(s) / station(s)"), *D.Id.ToString(), *Tag.ToString(), bHaveStart ? TEXT("starts already in the map") : TEXT("no starts in the map"), Made);
	}
}


void AWRLand::BuildHoles()
{
	const FWRLandDef& D = *Def();
	for (const FWRLandFeature& F : D.Features)
	{
		if (F.Kind != TEXT("hole")) continue;
		// The walls: fractured rock falling from the lip to the black, a ring of 160 columns, rows every 8 m, the face
		// pushed in and out by noise (overhangs near the top, a slow flare below) so it reads as torn ground, not a pipe.
		const int32 Cols = 160;
		const int32 Rows = FMath::Max(4, FMath::RoundToInt(F.Depth / 8.f));
		// (A content land, slice 9: its ground land's cut hides the samples within the hole's radius less 2 m, round_ground.mjs,
		// so its ground reaches in to there in squares: the walls start on that circle, the cut's steps lie over the skirt
		// round them (BuildHoleRim), and the hole's edge is the walls' clean ring, as on the Old Island.)
		const float WallR = D.IsContentOnly() ? F.R - WRLandContentCutIn : F.R;
		TArray<FVector> Verts;
		TArray<FVector> Normals;
		TArray<FLinearColor> Colours;
		TArray<FVector2D> UV;
		TArray<FProcMeshTangent> Tangents;
		TArray<int32> Tris;
		for (int32 r = 0; r <= Rows; ++r)
		{
			const float Down = F.Depth * r / Rows;
			for (int32 c = 0; c <= Cols; ++c)
			{
				const float Ang = 2.f * PI * (c % Cols) / Cols;
				const FVector2D Dir(FMath::Cos(Ang), FMath::Sin(Ang));
				const FVector2D Edge = F.A + Dir * WallR;
				const float Top = D.Height(Edge);
				const float Push = r == 0 ? 0.f : D.Noise(FVector2D(Ang * 9.f, Down / 14.f) + FVector2D(3.f, 7.f)) * 5.f + D.Noise(FVector2D(Ang * 31.f, Down / 5.f)) * 1.6f + (Down / F.Depth) * 6.f;
				const FVector2D P = F.A + Dir * (WallR + Push);
				Verts.Add(D.ToWorld(P, Top - Down) - D.Origin);
				Normals.Add(FVector(-Dir.X, -Dir.Y, 0.f));
				const float Band = 0.8f + 0.25f * D.Noise(FVector2D(Ang * 20.f, Down / 3.f));
				FLinearColor C = FLinearColor(FColor(78, 74, 72)) * Band;
				// Voidglass seams near the top (the ring's glass runs down the face), darker and wetter-looking deeper.
				C = FMath::Lerp(C, FLinearColor(FColor(14, 12, 20)), FMath::Clamp(1.f - Down / 14.f, 0.f, 1.f) * 0.85f);
				C = FMath::Lerp(C, FLinearColor(FColor(18, 16, 22)), FMath::Clamp(Down / F.Depth, 0.f, 1.f) * 0.7f);
				C.A = r < 2 ? 0.8f : 0.15f;
				Colours.Add(C);
				UV.Add(FVector2D(c * 2.f, Down / 4.f));
				Tangents.Add(FProcMeshTangent(FVector(-Dir.Y, Dir.X, 0.f), false));
			}
		}
		for (int32 r = 0; r < Rows; ++r)
		{
			for (int32 c = 0; c < Cols; ++c)
			{
				const int32 A = r * (Cols + 1) + c, B = A + 1, C = A + Cols + 1, E = C + 1;
				// Wound to face into the hole, as its normals do (Unreal draws a triangle whose cross product points away
				// from the viewer, see OcDomeInward): the other way round the walls faced outward, so from inside the
				// Great Rift they weren't drawn and it showed open sea and sky (landmarks audit 11-18).
				Tris.Append({ A, E, B, A, C, E });
			}
		}
		UProceduralMeshComponent* Wall = NewObject<UProceduralMeshComponent>(this);
		Wall->SetupAttachment(RootComponent);
		Wall->bUseAsyncCooking = true;
		Wall->SetCollisionProfileName(TEXT("BlockAll"));
		Wall->SetCollisionObjectType(ECC_WorldStatic);
		Wall->SetCanEverAffectNavigation(false);
		Wall->LDMaxDrawDistance = D.DrawDistance;
		Wall->CreateMeshSection_LinearColor(0, Verts, Tris, Normals, UV, Colours, Tangents, true);
		if (GroundMat) Wall->SetMaterial(0, GroundMat);
		Wall->RegisterComponent();
		Chunks.Add(Wall);
		// (A content land, slice 9: the ground round the walls' top is its ground land's, cut in squares: the skirt that
		// closes the gap between them.)
		if (D.IsContentOnly()) BuildHoleRim(F, WallR);
		// The black at the bottom: a disc of the tear's starless dark, no collision (falling past the lip is the end).
		TArray<FVector> DV;
		TArray<int32> DT;
		TArray<FVector> DN;
		const float FloorZ = F.Levels[0] - F.Depth;
		DV.Add(D.ToWorld(F.A, FloorZ) - D.Origin);
		DN.Add(FVector::UpVector);
		for (int32 c = 0; c <= 64; ++c)
		{
			const float Ang = 2.f * PI * c / 64.f;
			DV.Add(D.ToWorld(F.A + FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * (F.R + 16.f), FloorZ) - D.Origin);
			DN.Add(FVector::UpVector);
			if (c > 0) DT.Append({ 0, c + 1, c });
		}
		UProceduralMeshComponent* Floor = NewObject<UProceduralMeshComponent>(this);
		Floor->SetupAttachment(RootComponent);
		Floor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Floor->LDMaxDrawDistance = D.DrawDistance;
		Floor->CreateMeshSection_LinearColor(0, DV, DT, DN, TArray<FVector2D>(), TArray<FLinearColor>(), TArray<FProcMeshTangent>(), false);
		if (TearMat)
		{
			UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(TearMat, this);
			M->SetScalarParameterValue(TEXT("Glow"), 0.35f);
			M->SetScalarParameterValue(TEXT("Stars"), 0.f);
			Floor->SetMaterial(0, M);
		}
		Floor->RegisterComponent();
		Chunks.Add(Floor);
	}
}

void AWRLand::BuildHoleRim(const FWRLandFeature& F, float FromR)
{
	// The ground land drops every square with a corner inside its cut (its samples within the hole's radius less 2 m are
	// hidden: round_ground.mjs), so its edge steps round the hole between the walls' top ring and a square or two out, a
	// coarser square further from the view; through those steps you looked down past the walls' back into nothing. A ring
	// of that same ground (its colours, layers, wet look, its material) laid from the walls' top outward just under its
	// surface, solid, sinking a little at first and faster further out (the far squares are bigger, their ground coarser),
	// shows only where the ground land has none. (Near the walls only a centimetre or so under: it looks like that ground,
	// so where the two cross nothing shows, and a deeper step there threw a hairline shadow along each square's edge.)
	const FWRLandDef& D = *Def();
	const FWRLandDef* G = D.GroundDef;
	if (!G || !G->bHeightfield || G->HfN < 2) return;
	const AWRLand* GroundActor = UWRLandSubsystem::FindLand(GetWorld(), G->Id);
	UMaterialInterface* Look = GroundActor ? GroundActor->GroundLook() : GroundMat.Get();
	const bool bLook = GetNetMode() != NM_DedicatedServer;
	const bool bLayers = bLook && G->bLayered;
	const float WallTopDrop = 0.01f;   // (m: a centimetre under at the walls' top ring)
	static const float Out[] = { 0.f, 1.f, 2.5f, 4.5f, 7.f, 10.f, 14.f, 19.f, 25.f, 32.f, 40.f, 48.f };
	const int32 NR = UE_ARRAY_COUNT(Out);
	const int32 Cols = 160;
	TArray<FVector> Verts, Normals;
	TArray<FLinearColor> Colours;
	TArray<FVector2D> UV, UV1, UV2, UV3;
	TArray<FProcMeshTangent> Tangents;
	TArray<int32> Tris;
	for (int32 c = 0; c <= Cols; ++c)
	{
		const float Ang = 2.f * PI * (c % Cols) / Cols;
		const FVector2D Dir(FMath::Cos(Ang), FMath::Sin(Ang));
		for (int32 r = 0; r < NR; ++r)
		{
			const FVector2D P = F.A + Dir * (FromR + Out[r]);
			const float Sink = WallTopDrop + (Out[r] <= 12.f ? Out[r] * 0.012f : 0.144f + (Out[r] - 12.f) * 0.09f);
			Verts.Add(D.ToWorld(P, D.Height(P) - Sink) - D.Origin);
			const int32 SI = FMath::Clamp(FMath::RoundToInt((P.X - G->HfOrigin.X) / G->HfStep), 0, G->HfN - 1);
			const int32 SJ = FMath::Clamp(FMath::RoundToInt((P.Y - G->HfOrigin.Y) / G->HfStep), 0, G->HfN - 1);
			const float DX = G->HfSample(SI + 1, SJ) - G->HfSample(SI - 1, SJ), DY = G->HfSample(SI, SJ + 1) - G->HfSample(SI, SJ - 1);
			const FVector Nrm = FVector(-DX, -DY, 2.f * G->HfStep).GetSafeNormal();
			Normals.Add(Nrm);
			float Rough = 0.9f;
			FLinearColor C = bLook ? G->HfGround(SI, SJ, Nrm, Rough) : FLinearColor::White;
			C.A = 1.f - Rough;
			Colours.Add(C);
			const float ShoreWet = bLook ? G->HfWet(SI, SJ) : -1.f;
			UV.Add(ShoreWet >= 0.f ? FVector2D(ShoreWet, 0.f) : P / 4.f);
			if (bLayers)
			{
				float L[6] = { 0.f, 0.f, 0.f, 0.f, 0.f, 0.f };
				G->HfLayers(SI, SJ, L);
				UV1.Add(FVector2D(L[0], L[1]));
				UV2.Add(FVector2D(L[2], L[3]));
				UV3.Add(FVector2D(L[4], L[5]));
			}
			Tangents.Add(FProcMeshTangent(FVector(1.f, 0.f, 0.f), false));
		}
	}
	// Wound as the ground's chunks are (outward as their +X, round as their +Y): facing up.
	for (int32 c = 0; c < Cols; ++c)
	{
		for (int32 r = 0; r + 1 < NR; ++r)
		{
			const int32 A = c * NR + r, B = A + 1, Cn = A + NR, E = Cn + 1;
			Tris.Append({ A, Cn, E, A, E, B });
		}
	}
	UProceduralMeshComponent* Rim = NewObject<UProceduralMeshComponent>(this);
	Rim->SetupAttachment(RootComponent);
	Rim->bUseAsyncCooking = true;
	Rim->SetCollisionProfileName(TEXT("BlockAll"));
	Rim->SetCollisionObjectType(ECC_WorldStatic);
	Rim->SetCanEverAffectNavigation(false);
	Rim->LDMaxDrawDistance = D.DrawDistance;
	Rim->SetCachedMaxDrawDistance(D.DrawDistance);
	if (bLayers) Rim->CreateMeshSection_LinearColor(0, Verts, Tris, Normals, UV, UV1, UV2, UV3, Colours, Tangents, true);
	else Rim->CreateMeshSection_LinearColor(0, Verts, Tris, Normals, UV, Colours, Tangents, true);
	if (Look) Rim->SetMaterial(0, Look);
	Rim->RegisterComponent();
	Chunks.Add(Rim);
}
