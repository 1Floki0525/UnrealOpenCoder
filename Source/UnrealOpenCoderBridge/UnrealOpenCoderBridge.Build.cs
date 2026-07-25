using UnrealBuildTool;

public class UnrealOpenCoderBridge : ModuleRules
{
    public UnrealOpenCoderBridge(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "HTTP",
            "HTTPServer",
            "Json",
            "JsonUtilities",
            "Projects",
            "UnrealOpenCoderCore",
            "UnrealOpenCoderEngine",
            "UnrealOpenCoderActions"
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "UnrealEd"
        });
    }
}
