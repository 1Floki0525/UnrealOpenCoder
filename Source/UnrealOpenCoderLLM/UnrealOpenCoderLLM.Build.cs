// Copyright UnrealOpenCoder. All Rights Reserved.

using UnrealBuildTool;

public class UnrealOpenCoderLLM : ModuleRules
{
	public UnrealOpenCoderLLM(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"HTTP",
			"Json",
			"JsonUtilities",
			"UnrealOpenCoderCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"ApplicationCore"
		});
	}
}
