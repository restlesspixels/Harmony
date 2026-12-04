// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "HarmonyFallbackSettings.h"
#include "HarmonyFallbackLibrary.generated.h"

class AActor;
class AHarmonyCaptureRig;
class UHarmonyDataAsset;

/**
 * Entry points of the native fallback-mesh builder.
 * Python: unreal.HarmonyFallbackLibrary.build_fallback_from_cache(cache, settings, "/Env_X/FallbackMesh/Native")
 */
UCLASS()
class HARMONYFALLBACKEDITOR_API UHarmonyFallbackLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Builds the fallback meshes of every tier in Settings from a dataset cache (a folder, or a cache name under the
	 * project dataset cache root) and writes the assets under OutputPackagePath (a long package path such as
	 * "/Env_Showroom/FallbackMesh/Native"; empty = "<mount of the OutAsset recorded in the cache>/FallbackMesh").
	 * Blocking, game thread. Returns "OK: ..." (a JSON summary follows the prefix) or "ERROR: ...".
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Fallback")
	static FString BuildFallbackFromCache(const FString& Cache, const FHarmonyFallbackSettings& Settings, const FString& OutputPackagePath);

	/**
	 * Builds variant options on top of a base fallback. BaseCache is the capture the
	 * base was built from, BaseOutputPackagePath the folder BuildFallbackFromCache wrote it to (it must hold
	 * SM_<name>_Fallback_<tier> of every tier in Settings). Every option's capture must have the base's poses. Per option
	 * the depth is compared with the base's: where nothing moved, the base meshes and UVs are kept and only the atlas
	 * pages (with the sky dome), the floor's cubemap and the material instances are baked from the option's capture;
	 * else the option is built as a complete fallback of its own. Assets go to <BaseOutputPackagePath>/<Set>_<Option>.
	 * With Settings.IntermediateDir, <dir>/<Set>_<Option>/detect.json (and the changed voxels) are written.
	 * Blocking, game thread. Returns "OK: ..." (a JSON summary follows the prefix) or "ERROR: ...".
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Fallback")
	static FString BuildFallbackOptions(const FString& BaseCache, const TArray<FHarmonyFallbackOptionSource>& Options,
		const FHarmonyFallbackSettings& Settings, const FString& BaseOutputPackagePath);

	/**
	 * Only the change detection of BuildFallbackOptions: compares the depth (and images) of two captures with the same
	 * poses and returns the report as JSON ("ERROR: ..." on failure); OutputDir, when set, receives detect.json and
	 * detect_voxels.npy. Uses the Variant* fields of Settings.
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Fallback")
	static FString DetectFallbackGeometryChange(const FString& BaseCache, const FString& OptionCache, const FHarmonyFallbackSettings& Settings,
		const FString& OutputDir);

	/**
	 * Editor review helper: shows one variant option on a placed fallback actor. The actor's static mesh component must
	 * show a mesh recorded in Asset->FallbackTiers (a tier's base mesh or one of its options' meshes). Option None (or the
	 * set's base option) restores the base. Not a runtime switch: it loads the option's assets synchronously and edits
	 * the component. Returns "OK: ..." or "ERROR: ...".
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Fallback")
	static FString ApplyFallbackOption(AActor* Actor, UHarmonyDataAsset* Asset, FName VariantSet, FName Option);

	/** The default settings (the default recipe with the cubemap floor), for scripts that only change a few fields. */
	UFUNCTION(BlueprintPure, Category = "Harmony|Fallback")
	static FHarmonyFallbackSettings GetDefaultFallbackSettings();

	/**
	 * Editor mode M6 (stage 6A, Docs/Refinement/harmony-editor-mode-m6-design.md 2.1): builds the mesh fallback of a capture
	 * rig, the one function behind the rig's "Build Fallback Mesh From Last Capture", the panel's Build mesh and scripts.
	 * Checks first (CheckBuildFallbackForRig) and refuses with its sentence. Then: the rig's newest base capture
	 * (FindLastBaseCapture, as Retrain From Last Capture finds it), built with the project's fallback settings next to the
	 * rig's splat asset and linked on it; then the rig's variant options whose captures are in the dataset cache and not
	 * older than the base (BuildFallbackOptions). The captures it reads are pinned while it builds. Shows the toast ("Harmony
	 * fallback meshes built", or the reason). Blocking, game thread, minutes: bShowProgress shows the editor's progress
	 * window meanwhile. Returns "OK: ..." or "ERROR: <a plain sentence>".
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Fallback")
	static FString BuildFallbackForRig(AHarmonyCaptureRig* Rig, bool bShowProgress = true);

	/**
	 * Whether BuildFallbackForRig can run for Rig now: "" when it can, else the first refusal as a plain sentence, in this
	 * order: no rig; a capture or training running; no base capture; a capture without depth images; the splat asset doesn't
	 * exist; its file is read-only. Reads files only (no asset is loaded). Game thread.
	 */
	UFUNCTION(BlueprintPure, Category = "Harmony|Fallback")
	static FString CheckBuildFallbackForRig(const AHarmonyCaptureRig* Rig);

	/** Tests only: BuildFallbackForRig calls Runner (base capture, option captures) in place of BuildFallbackFromCache and
	    BuildFallbackOptions, with everything around them (the check, the lookups, the pins, the toast) as it is. Runner's
	    return is BuildFallbackForRig's. An unset function puts the builder back. */
	static void SetBuildRunnerForTest(TFunction<FString(const FString& Cache, const TArray<FHarmonyFallbackOptionSource>& Options)> Runner);
};
