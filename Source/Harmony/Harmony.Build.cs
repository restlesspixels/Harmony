// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.IO;

public class Harmony : ModuleRules
{
    public Harmony(ReadOnlyTargetRules Target) : base(Target)
    {
        bUsePrecompiled = true;
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new[]
            {
                "Core",
                "CoreUObject",
                "Engine"
            });

        PrivateDependencyModuleNames.AddRange(
            new[]
            {
                "DeveloperSettings",
                "RHI",
                "Renderer",
                "RenderCore",
                "Projects"
            });

        // Licensing v1 (Docs/Licensing.md): the editor-only soft gate on drawing splats (UHarmonyComponent::IsHiddenByLicence).
        // HarmonyLicensing is UncookedOnly: packaged games and -game targets built without the editor never link it.
        if (Target.bBuildEditor)
        {
            PrivateDependencyModuleNames.Add("HarmonyLicensing");
        }

        PrivateIncludePaths.AddRange(
            new[]
            {
                Path.Combine(EngineDirectory, "Source/Runtime/Renderer/Internal"),
                Path.Combine(EngineDirectory, "Source/Runtime/Renderer/Private")
            });
    }
}
