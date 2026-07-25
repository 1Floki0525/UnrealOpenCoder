using UnrealBuildTool;

public class UnrealOpenCoderUI : ModuleRules
{
    public UnrealOpenCoderUI(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore",
            "Slate",
            "SlateCore",
            "UnrealOpenCoderCore"
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "UnrealEd",
            "ToolMenus",
            "Projects",
            "ApplicationCore"
        });
    }
}
