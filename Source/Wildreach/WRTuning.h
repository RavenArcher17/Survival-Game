#pragma once

#include "CoreMinimal.h"
#include <atomic>

class FJsonObject;

/**
 * Read-only access to Data/tuning.json (and other Data/*.json files).
 * Every gameplay number goes through here so tuning never needs a code change.
 * Values are looked up by dotted path: WRTune(TEXT("weapon.lightTiming.windup"), 0.25f).
 * The fallback is used (and logged once) when the file or key is missing.
 */
class WILDREACH_API FWRTuning
{
public:
	static FWRTuning& Get();

	float Num(const FString& Path, float Fallback) const;
	/** The same for a path written out in the code (nearly every one of the ~3,700 there are): each thread remembers what it
	 *  found, so asking again costs a string compare. (12-27: each ask split the path and walked the file's tables again,
	 *  1-2 microseconds, thousands a frame.) */
	float Num(const TCHAR* Path, float Fallback) const;
	FString Str(const FString& Path, const FString& Fallback) const;
	/** The object at a dotted path (a data row: wildbrands.flame_slash, status.defs.bleed), or null; no warning. */
	TSharedPtr<FJsonObject> Object(const FString& Path) const;
	/** True if a number / value exists at the path (optional rows), without the missing-key warning. */
	bool Has(const FString& Path) const;

	/** Re-read the file (console: WR.ReloadTuning) and the -wrtune=key:value,key:value overrides. */
	void Reload();
	/** Override a number at runtime (server settings presets, tests). */
	void Set(const FString& Path, float Value) { Overrides.Add(Path, Value); Changed(); }
	/** Active server preset (Data/server_presets.json): pvp_standard, pve, casual_coop, playtest or custom. */
	const FString& GetPreset() const { return Preset; }
	/** Server -> clients: every server.* value as "key=number" or "key=s:text". */
	TArray<FString> ExportServerSettings() const;
	void ImportServerSettings(const FString& InPreset, const TArray<FString>& Pairs);

	/** Loads any JSON file under the project's Data/ folder. Null on failure. */
	static TSharedPtr<FJsonObject> LoadDataFile(const FString& RelativePath);
	static FString DataDir();

private:
	FWRTuning();
	TSharedPtr<FJsonObject> Find(const FString& Path) const;
	/** Looks it up; false if it isn't there. */
	bool Look(const FString& Path, float& Out) const;
	/** The same from this thread's memory. */
	bool Recall(const FString& Path, float& Out) const;
	/** The numbers changed (a reload, a setting, a host's settings): every thread's memory of them starts afresh. */
	void Changed() { ++Version; }
	std::atomic<uint32> Version{ 1 };
	TSharedPtr<FJsonObject> Root;
	mutable TSet<FString> WarnedKeys;
	TMap<FString, float> Overrides;
	TMap<FString, FString> StrOverrides;
	FString Preset;
	void ApplyServerPreset();
};

inline float WRTune(const TCHAR* Path, float Fallback) { return FWRTuning::Get().Num(Path, Fallback); }
/** A number someone sent (a command's argument): "nan" and "inf" are numbers to Atof, and one in a place or a turn takes the
 *  world down. Those are 0. */
inline float WRNumber(const FString& Text) { const float V = FCString::Atof(*Text); return FMath::IsFinite(V) ? V : 0.f; }
