using UnrealBuildTool;

public class HarmonyEditor : ModuleRules
{
    public HarmonyEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        bUsePrecompiled = true;
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new[]
            {
                "Core"
            });

        PrivateDependencyModuleNames.AddRange(
            new[]
            {
                "AssetRegistry",
                "AssetTools",
                "ContentBrowser",
                "CoreUObject",
                "DesktopPlatform",
                "DeveloperSettings",
                "Engine",
                "FileUtilities",
                "Harmony",
                "HarmonyLicensing",   // the Import gate (factories, UHarmonyFileLibrary)
                "ImageCore",
                "Json",
                "Slate",
                "SlateCore",
                "ToolMenus",
                "UnrealEd"
            });

        AddEngineThirdPartyPrivateStaticDependencies(Target, "zlib", "FreeImage");
    }
}
