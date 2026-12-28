#include "WRTuning.h"
#include "Wildreach.h"
#include "WRWorlds.h"
#include "Dom/JsonObject.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

static FAutoConsoleCommand GReloadTuningCmd(
	TEXT("WR.ReloadTuning"),
	TEXT("Re-read Data/tuning.json"),
	FConsoleCommandDelegate::CreateLambda([]() { FWRTuning::Get().Reload(); }));

FWRTuning& FWRTuning::Get()
{
	static FWRTuning Instance;
	return Instance;
}

FWRTuning::FWRTuning()
{
	Reload();
}

FString FWRTuning::DataDir()
{
	return FPaths::Combine(FPaths::ProjectDir(), TEXT("Data"));
}

TSharedPtr<FJsonObject> FWRTuning::LoadDataFile(const FString& RelativePath)
{
	FString Text;
	const FString Full = FPaths::Combine(DataDir(), RelativePath);
	if (!FFileHelper::LoadFileToString(Text, *Full))
	{
		UE_LOG(LogWildreach, Warning, TEXT("Data file missing: %s"), *Full);
		return nullptr;
	}

	TSharedPtr<FJsonObject> Obj;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
	if (!FJsonSerializer::Deserialize(Reader, Obj) || !Obj.IsValid())
	{
		UE_LOG(LogWildreach, Error, TEXT("Data file is not valid JSON: %s"), *Full);
		return nullptr;
	}
	return Obj;
}

void FWRTuning::Reload()
{
	Root = LoadDataFile(TEXT("tuning.json"));
	WarnedKeys.Reset();
	Overrides.Reset();
	StrOverrides.Reset();
	ApplyServerPreset();
	FString Cli;
	if (FParse::Value(FCommandLine::Get(), TEXT("wrtune="), Cli, false))
	{
		TArray<FString> Pairs;
		Cli.ParseIntoArray(Pairs, TEXT(","));
		for (const FString& P : Pairs)
		{
			FString Key, Value;
			if (P.Split(TEXT(":"), &Key, &Value))
			{
				Overrides.Add(Key, FCString::Atof(*Value));
				UE_LOG(LogWildreach, Log, TEXT("Tuning override %s = %s"), *Key, *Value);
			}
		}
	}
	Changed();
	UE_LOG(LogWildreach, Log, TEXT("Tuning %s"), Root.IsValid() ? TEXT("loaded") : TEXT("NOT loaded, using code fallbacks"));
}

TSharedPtr<FJsonObject> FWRTuning::Find(const FString& Path) const
{
	// Returns the object that holds the last path segment.
	TArray<FString> Parts;
	Path.ParseIntoArray(Parts, TEXT("."));
	TSharedPtr<FJsonObject> Cur = Root;
	for (int32 i = 0; Cur.IsValid() && i < Parts.Num() - 1; ++i)
	{
		const TSharedPtr<FJsonObject>* Next = nullptr;
		Cur = Cur->TryGetObjectField(Parts[i], Next) ? *Next : nullptr;
	}
	return Cur;
}

TSharedPtr<FJsonObject> FWRTuning::Object(const FString& Path) const
{
	const TSharedPtr<FJsonObject> Holder = Find(Path);
	FString Leaf;
	if (!Path.Split(TEXT("."), nullptr, &Leaf, ESearchCase::IgnoreCase, ESearchDir::FromEnd))
	{
		Leaf = Path;
	}
	const TSharedPtr<FJsonObject>* Obj = nullptr;
	return Holder.IsValid() && Holder->TryGetObjectField(Leaf, Obj) ? *Obj : nullptr;
}

bool FWRTuning::Has(const FString& Path) const
{
	if (Overrides.Contains(Path))
	{
		return true;
	}
	const TSharedPtr<FJsonObject> Holder = Find(Path);
	FString Leaf;
	if (!Path.Split(TEXT("."), nullptr, &Leaf, ESearchCase::IgnoreCase, ESearchDir::FromEnd))
	{
		Leaf = Path;
	}
	return Holder.IsValid() && Holder->HasField(Leaf);
}

namespace WRTuningMemory
{
	struct FSlot
	{
		const TCHAR* From = nullptr;   // where the path is written (a literal keeps its address)
		uint32 Version = 0;
		float Value = 0.f;
		bool bFound = false;
		FString Path;                  // what it said: the address may be a built string's, used again for another
	};
	constexpr uint32 Slots = 8192;   // (a power of two)

	struct FBuilt { uint32 Version = 0; float Value = 0.f; bool bFound = false; };
}

float FWRTuning::Num(const TCHAR* Path, float Fallback) const
{
	using namespace WRTuningMemory;
	static thread_local TArray<FSlot> Memory;
	if (Memory.Num() == 0) Memory.SetNum(Slots);
	const uint32 V = Version.load(std::memory_order_relaxed);
	FSlot& S = Memory[(uint32(UPTRINT(Path) >> 1) * 2654435769u) >> 19];
	if (S.From != Path || S.Version != V || FCString::Strcmp(*S.Path, Path) != 0)
	{
		S.Path = Path;
		S.bFound = Recall(S.Path, S.Value);
		S.From = Path;
		S.Version = V;
	}
	return S.bFound ? S.Value : Fallback;
}

float FWRTuning::Num(const FString& Path, float Fallback) const
{
	float Value = 0.f;
	return Recall(Path, Value) ? Value : Fallback;
}

bool FWRTuning::Recall(const FString& Path, float& Out) const
{
	using namespace WRTuningMemory;
	// (paths put together as it goes: by what they say)
	static thread_local TMap<FString, FBuilt> Memory;
	const uint32 V = Version.load(std::memory_order_relaxed);
	FBuilt* B = Memory.Find(Path);
	if (!B)
	{
		if (Memory.Num() > 20000) Memory.Reset();
		B = &Memory.Add(Path);
	}
	if (B->Version != V)
	{
		B->bFound = Look(Path, B->Value);
		B->Version = V;
	}
	Out = B->Value;
	return B->bFound;
}

bool FWRTuning::Look(const FString& Path, float& Out) const
{
	if (const float* Override = Overrides.Find(Path))
	{
		Out = *Override;
		return true;
	}
	if (const TSharedPtr<FJsonObject> Holder = Find(Path))
	{
		FString Leaf;
		Path.Split(TEXT("."), nullptr, &Leaf, ESearchCase::IgnoreCase, ESearchDir::FromEnd);
		if (Leaf.IsEmpty())
		{
			Leaf = Path;
		}
		double Value = 0.0;
		if (Holder->TryGetNumberField(Leaf, Value))
		{
			Out = static_cast<float>(Value);
			return true;
		}
	}
	// (The once-only warning's set is the game thread's: two threads adding to it at once corrupted it, the 0.7 crash in
	// the animation workers. Off the game thread a missing key just takes its fallback.)
	if (IsInGameThread() && !WarnedKeys.Contains(Path))
	{
		WarnedKeys.Add(Path);
		UE_LOG(LogWildreach, Verbose, TEXT("Tuning key %s missing, using the code's own"), *Path);
	}
	return false;
}

TArray<FString> FWRTuning::ExportServerSettings() const
{
	TArray<FString> Out;
	for (const TPair<FString, float>& KV : Overrides)
	{
		if (KV.Key.StartsWith(TEXT("server."))) Out.Add(FString::Printf(TEXT("%s=%g"), *KV.Key, KV.Value));
	}
	for (const TPair<FString, FString>& KV : StrOverrides)
	{
		if (KV.Key.StartsWith(TEXT("server."))) Out.Add(FString::Printf(TEXT("%s=s:%s"), *KV.Key, *KV.Value));
	}
	return Out;
}

void FWRTuning::ImportServerSettings(const FString& InPreset, const TArray<FString>& Pairs)
{
	Preset = InPreset;
	// The host's list is the whole of it (a setting it has since put back to its default isn't on the list any more).
	for (auto It = Overrides.CreateIterator(); It; ++It) if (It.Key().StartsWith(TEXT("server."))) It.RemoveCurrent();
	for (auto It = StrOverrides.CreateIterator(); It; ++It) if (It.Key().StartsWith(TEXT("server."))) It.RemoveCurrent();
	for (const FString& P : Pairs)
	{
		FString Key, Value;
		if (!P.Split(TEXT("="), &Key, &Value)) continue;
		if (Value.StartsWith(TEXT("s:"))) StrOverrides.Add(Key, Value.RightChop(2));
		else Overrides.Add(Key, FCString::Atof(*Value));
	}
	Changed();
}

void FWRTuning::ApplyServerPreset()
{
	// Preset: -wrpreset=<name>, else the world's settings.json {"preset": ..., "settings": {...}}, else
	// -wrdefaultpreset=<name> (the tests: playtest), else the file's default (pve).
	const TSharedPtr<FJsonObject> Presets = LoadDataFile(TEXT("server_presets.json"));
	const TSharedPtr<FJsonObject>* List = nullptr;
	if (!Presets.IsValid() || !Presets->TryGetObjectField(TEXT("presets"), List))
	{
		return;
	}
	TSharedPtr<FJsonObject> ServerFile;
	FString Text;
	const FString WorldDir = WRWorlds::CurrentDir();
	if (!WorldDir.IsEmpty() && FFileHelper::LoadFileToString(Text, *FPaths::Combine(WorldDir, TEXT("settings.json"))))
	{
		FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), ServerFile);
	}
	Preset = Presets->GetStringField(TEXT("default"));
	FParse::Value(FCommandLine::Get(), TEXT("-wrdefaultpreset="), Preset);
	if (ServerFile.IsValid()) ServerFile->TryGetStringField(TEXT("preset"), Preset);
	FParse::Value(FCommandLine::Get(), TEXT("wrpreset="), Preset);

	const auto ApplyObject = [this](const TSharedPtr<FJsonObject>& Settings)
	{
		for (const TPair<FString, TSharedPtr<FJsonValue>>& KV : Settings->Values)
		{
			const FString Key = TEXT("server.") + KV.Key;
			if (KV.Value->Type == EJson::String) StrOverrides.Add(Key, KV.Value->AsString());
			else if (KV.Value->Type == EJson::Boolean) Overrides.Add(Key, KV.Value->AsBool() ? 1.f : 0.f);
			else if (KV.Value->Type == EJson::Number) Overrides.Add(Key, KV.Value->AsNumber());
		}
	};
	// Custom starts from a base preset and takes the server file's settings; official presets are locked.
	FString Base = Preset;
	if (Preset == TEXT("custom") && ServerFile.IsValid()) ServerFile->TryGetStringField(TEXT("base"), Base);
	const TSharedPtr<FJsonObject>* Values = nullptr;
	if (!(*List)->TryGetObjectField(Base == TEXT("custom") ? TEXT("pve") : Base, Values))
	{
		UE_LOG(LogWildreach, Warning, TEXT("Unknown server preset %s, using defaults"), *Base);
		return;
	}
	ApplyObject(*Values);
	const TSharedPtr<FJsonObject>* Custom = nullptr;
	if (Preset == TEXT("custom") && ServerFile.IsValid() && ServerFile->TryGetObjectField(TEXT("settings"), Custom))
	{
		ApplyObject(*Custom);
	}
	UE_LOG(LogWildreach, Log, TEXT("Server preset: %s"), *Preset);
}

FString FWRTuning::Str(const FString& Path, const FString& Fallback) const
{
	if (const FString* Override = StrOverrides.Find(Path))
	{
		return *Override;
	}
	if (const TSharedPtr<FJsonObject> Holder = Find(Path))
	{
		FString Leaf;
		Path.Split(TEXT("."), nullptr, &Leaf, ESearchCase::IgnoreCase, ESearchDir::FromEnd);
		FString Value;
		if (Holder->TryGetStringField(Leaf.IsEmpty() ? Path : Leaf, Value))
		{
			return Value;
		}
	}
	return Fallback;
}
