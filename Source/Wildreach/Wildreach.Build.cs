using UnrealBuildTool;

public class Wildreach : ModuleRules
{
	public Wildreach(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Lets files in subfolders (Tests/) include the module's headers directly.
		PrivateIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"GameplayAbilities",
			"GameplayTags",
			"GameplayTasks",
			"AIModule",
			"Json",
			"NetCore",
			"Landscape"
		});
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "ProceduralMeshComponent", "HTTP", "ImageWrapper" });  // lava / ice surfaces; the main menu's update check
		// Sound: OGG files from Data/Audio decoded with the engine's Vorbis decoder (WRSound); its quality-info struct lives in TargetPlatform.
		PrivateDependencyModuleNames.AddRange(new string[] { "VorbisAudioDecoder", "AudioExtensions", "AudioMixer" });  // AudioExtensions: the procedural wave subclass (UWRPcmSound); AudioMixer: WRSoundRecord
		PrivateIncludePathModuleNames.Add("TargetPlatform");
		PrivateDependencyModuleNames.Add("AnimationCore");  // two-bone IK: the survivor's feet planted on slopes (WRAnimInstance)
		PrivateDependencyModuleNames.Add("MoviePlayer");  // the loading screen during map loads (WRUIFlow)
		PrivateDependencyModuleNames.AddRange(new string[] { "RenderCore", "RHI" });  // effects: WRFx draws its sprites with its own scene proxy
		PrivateDependencyModuleNames.AddRange(new string[] { "MeshDescription", "StaticMeshDescription" });  // the forest's tree kit builds static meshes at runtime (WRTreeKit)
		// The MetaHuman hero (WRHeroAnimInstance, WRCharacter): motion matching over the GASP clips, the hair grooms.
		PrivateDependencyModuleNames.AddRange(new string[] { "PoseSearch", "HairStrandsCore" });

		// The world store (WRStore): SQLite through the engine's SQLiteCore plugin; the identity key's random bytes (WRIdentity).
		PrivateDependencyModuleNames.Add("SQLiteCore");
		// 100 players on a dedicated server: the Replication Graph (WRNetGraph; cooks/build-wild-100players.md 3.2).
		PrivateDependencyModuleNames.Add("ReplicationGraph");
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PublicSystemLibraries.Add("bcrypt.lib");
			PublicSystemLibraries.Add("dxgi.lib");  // graphics memory in use and its budget (WRPerf: Video page, frame time readout)
		}
		// The testers' god mode (WRGodAuth): the Freedom35 site's Ed25519 proofs checked with the engine's OpenSSL.
		AddEngineThirdPartyPrivateStaticDependencies(Target, "OpenSSL");

		// Editor-only map-building helpers (UWREditorTerrainLibrary).
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.Add("UnrealEd");
			PrivateDependencyModuleNames.AddRange(new string[] { "MeshDescription", "SkeletalMeshDescription", "AnimationCore", "SkeletalMeshUtilitiesCommon" });  // the tailor's pieces (UWRTailorTools)
			PrivateDependencyModuleNames.Add("AnimationBlueprintLibrary");  // the hero's window notifies (UWRHeroAnimTools)
		}
	}
}
