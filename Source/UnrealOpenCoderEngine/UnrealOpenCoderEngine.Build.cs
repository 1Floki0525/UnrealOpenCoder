// Copyright UnrealOpenCoder. All Rights Reserved.

using UnrealBuildTool;

public class UnrealOpenCoderEngine : ModuleRules
{
	public UnrealOpenCoderEngine(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"Json",
			"JsonUtilities",
			"UnrealOpenCoderCore",
			"UnrealOpenCoderLLM"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"UnrealEd",
			"AssetTools",
			"AssetRegistry",
			"SourceControl",
			"Settings",
			"ContentBrowser",
			"EditorSubsystem",
			"Slate",
			"SlateCore",
			"InputCore",
			// Phase 1: UnrealOpenCoderIgnoreController + UnrealOpenCoderFileContextTracker use IDirectoryWatcher
			"DirectoryWatcher",
			// Phase 2: UnrealOpenCoderEnvironmentDetails uses blueprint/level editor APIs
			"LevelEditor",
			"MessageLog",
		});
	}
}
