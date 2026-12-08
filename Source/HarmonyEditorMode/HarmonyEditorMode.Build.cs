// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

// HarmonyEditorMode (Docs/Refinement/harmony-editor-mode-m2-design.md 2.1): the Harmony editor mode, its side panel, the
// shared components of the UI guide, the component gallery and the review tooling (panel capture, state fixtures, mode
// control from Python). Editor only.
//
// The dependency list is the design's (2.1), complete for every M2 stage, so later stages never edit this file. Each
// module is listed for what this module's code includes; nothing relies on what UnrealEd re-exports. Not listed on purpose:
// EditorStyle (FAppStyle is used), SlateRHIRenderer (the widget renderer loads it by name), InteractiveToolsFramework
// (reached through UnrealEd until the mode owns a gizmo). M3 (stage M3I) adds DesktopPlatform for the Working folder's
// folder button (M3 design 1.2 row 17).
public class HarmonyEditorMode : ModuleRules
{
	public HarmonyEditorMode(ReadOnlyTargetRules Target) : base(Target)
	{
		bUsePrecompiled = true;
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new[]
			{
				"Core",
				"CoreUObject",
				"Engine",                 // UBlueprintFunctionLibrary (the mode library, the test library)
				"HarmonyCapture",         // AHarmonyCaptureRig in the library's signatures
				"HarmonyTrainingEditor"   // EHarmonyItemStatus, EHarmonyStep, EHarmonyMessageSeverity, EHarmonyCaptureJobKind,
				                          // FHarmonyCaptureState (HarmonyModeTypes.h, the library)
			});

		PrivateDependencyModuleNames.AddRange(
			new[]
			{
				"ClassViewer",   // 27 Nov 2026: the rig settings view's class picker filter
				// Harmony
				"Harmony",                // the asset record (UHarmonyDataAsset)
				"HarmonyTraining",        // headers that HarmonyTrainingEditor's public headers include
				"HarmonyFallbackEditor",  // the fallback library (first used in M6; listed so the module graph is fixed now)
				"HarmonyLicensing",       // Licensing v1: the licence status, its changes and the gate (StartJob)
				"HarmonyLicensingEditor", // ... the sign_in fix (OpenSignInDialog)

				// editor
				"UnrealEd",               // the mode, GEditor, transactions, FEditorDelegates
				"EditorFramework",        // UEdMode, the mode UI layer, FModeToolkit
				"LevelEditor",            // FLevelEditorModule hooks, ULevelEditorSubsystem, SLevelViewport overlays
				"EditorSubsystem",        // UHarmonyModeModel is a UEditorSubsystem
				"PropertyEditor",         // the filtered details view on the rig
				"ToolMenus",              // the two menu entries
				"ToolWidgets",            // SCustomDialog (the consequence dialog)
				"TypedElementFramework",  // M4 (stage F, G46): element handles and lists for the test library's gizmo move
				"TypedElementRuntime",    // M4 (stage F, G46): the selection set's functions (stage L's test may call them directly)

				// Slate
				"Slate",
				"SlateCore",              // FSlateStyleSet, FAppStyle, FStyleColors (HarmonyModeStyle)
				"InputCore",              // keys
				"ApplicationCore",        // clipboard ("Copy details")

				// panel capture
				"UMG",                    // FWidgetRenderer
				"RenderCore",             // FlushRenderingCommands
				"ImageCore",              // FImage

				// other
				"Projects",               // IPluginManager: the style set's resource folder
				"DirectoryWatcher",       // watching the working folder
				"AssetRegistry",          // asset events of the output asset
				"Json",                   // the state and the view as JSON
				"JsonUtilities",          // FJsonObjectConverter
				"SourceControl",          // the "Check out" fix
				"DesktopPlatform",        // the Working folder's folder picker (M3)
				"DeveloperSettings"       // Feedback round 2: UHarmonyFallbackBuildSettings::OnSettingChanged (Generate's Mesh group)
			});
	}
}
