// Copyright Restless Pixels. All Rights Reserved.

using UnrealBuildTool;

// HarmonyLicensingEditor: the sign-in dialog, the Harmony Account window, the Tools menu entry and the editor
// notifications for licence refusals and expiry warnings.
public class HarmonyLicensingEditor : ModuleRules
{
	public HarmonyLicensingEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		bUsePrecompiled = true;
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new[] { "Core" });
		PrivateDependencyModuleNames.AddRange(new[]
		{
			"CoreUObject", "Engine", "Slate", "SlateCore", "InputCore", "UnrealEd", "ToolMenus", "ApplicationCore",
			"HTTP", "Settings", "PropertyEditor", "HarmonyLicensing",
		});
	}
}
