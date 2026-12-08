// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

// 30 Nov 2026 (Docs/Refinement/harmony-level-settings-plan.md): a level's Harmony settings that are not about capturing,
// stored in the level itself (its World Settings' Asset User Data), not on the capture rig: where the splat goes and what
// it is trained from, the training, the variant training, and the fallback mesh. The rig keeps what decides what the
// cameras see (its position, cameras, areas, exclusions, image quality, exposure, lighting outputs, variant source).
//
// Moving phase: a level whose rig still holds these values and has no level settings works as before (the rig's values
// are read). UHarmonyLevelSettings::FindOrCreate copies them into new level settings (the editor mode does it when it opens
// such a level, and any edit of these settings does it first), and from then on the level settings are read and written.
// The rig's copies are removed once every level is moved (the plan's step 6).

#include "CoreMinimal.h"
#include "Engine/AssetUserData.h"
#include "Engine/EngineTypes.h"
#include "HarmonyCaptureRig.h"
#include "HarmonyLevelSettings.generated.h"

class AHarmonyCaptureRig;
class UWorld;

/** The fallback mesh a level builds (the main tier's budget and the build's look). */
USTRUCT(BlueprintType)
struct HARMONYCAPTURE_API FHarmonyLevelFallbackSettings
{
	GENERATED_BODY()

	/** How many triangles the fallback mesh is simplified to (the sky dome adds 1,280). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fallback mesh", meta = (ClampMin = "1000", DisplayName = "Target triangles"))
	int32 Triangles = 750000;

	/** Texture pages (Page size squared each). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fallback mesh", meta = (ClampMin = "1", ClampMax = "16"))
	int32 Pages = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fallback mesh", meta = (ClampMin = "256", ClampMax = "8192"))
	int32 PageSize = 4096;

	/** The finest detail the mesh keeps, in metres. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fallback mesh", meta = (ClampMin = "0.005", DisplayName = "Voxel size (m)"))
	float Voxel = 0.03f;

	/** Gives a polished floor a reflection, when the capture has one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fallback mesh")
	bool bGlossyFloor = true;
};

/** A variant made outside Unreal (reserved: Generate will bake it from its folder in a later round). */
USTRUCT(BlueprintType)
struct HARMONYCAPTURE_API FHarmonyExternalVariant
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variants")
	FName VariantSet;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variants")
	FName Option;

	/** A COLMAP text model and its images, ideally from the base capture's camera positions. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variants")
	FDirectoryPath Folder;
};

/**
 * A level's Harmony settings (see the top of this file). Editor only: left out of packaged games. Edit them through the
 * Harmony panel; they are also under World Settings > Asset User Data.
 */
UCLASS(BlueprintType, EditInlineNew, DefaultToInstanced, meta = (DisplayName = "Harmony level settings"))
class HARMONYCAPTURE_API UHarmonyLevelSettings : public UAssetUserData
{
	GENERATED_BODY()

public:
	// ---- where the splat goes, and what it is made from ----

	/** Splat asset the training writes. Empty: <map's content root>/Splats/SPL_<map name>. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Output")
	FString OutputAsset;

	/** Folder for the captures (renders, camera data, manifests). Empty: the project's Dataset Cache Root. Relative paths are
	    relative to the project folder. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Output", meta = (DisplayName = "Working folder"))
	FString WorkingDirectory;

	/** A folder of images and COLMAP data to train from instead of the rig's captures. Empty: the rig's own capture. */
	UPROPERTY(EditAnywhere, Category = "Source", meta = (DisplayName = "Train from", ContentDir = "false"))
	FDirectoryPath TrainingSource;

	// ---- training ----

	/** Training steps (0: Project Settings > Harmony Training default). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Training", meta = (ClampMin = "0"))
	int32 TrainingSteps = 0;

	/** The most splats the training may grow to (0: the training options' cap_max, else the project default). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Training", meta = (ClampMin = "0", ClampMax = "2097120"))
	int32 SplatBudget = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Training", meta = (DisplayName = "Training speed"))
	EHarmonyTrainingPace TrainingPace = EHarmonyTrainingPace::Smooth;

	/** Extra trainer options (JSON) over the project defaults. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Training", AdvancedDisplay)
	FString TrainingOptionsJson;

	/** Train added views: the steps of the short training that adds the rig's added views to the splat. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Training", meta = (ClampMin = "500", ClampMax = "200000"))
	int32 AddedViewsTrainingSteps = 10000;

	// ---- variant training (what the rig captured; the variant source stays on the rig) ----

	/** Keep the output asset and the rig's last base capture, and only capture and bake the options. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variants", meta = (DisplayName = "Reuse base"))
	bool bReuseBaseForVariants = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variants", meta = (ClampMin = "500", ClampMax = "200000"))
	int32 VariantTrainingSteps = 25000;

	/** A point joins an option's delta when its colour moves more than this (0..1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variants", AdvancedDisplay)
	float VariantThreshold = 0.01f;

	/** Reserved (a later round): variants made outside Unreal, baked from their folders. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variants", AdvancedDisplay)
	TArray<FHarmonyExternalVariant> ExternalVariants;

	// ---- the fallback mesh ----

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fallback mesh")
	FHarmonyLevelFallbackSettings Fallback;

	// ---- record ----

	/** Where these settings came from when they were made: the rig they were moved from ("" for a new level). */
	UPROPERTY(VisibleAnywhere, Category = "Record", AdvancedDisplay)
	FString MovedFromRig;

	virtual bool IsEditorOnly() const override { return true; }

	/** The level settings of World (its persistent level's World Settings); null when there are none yet. */
	static UHarmonyLevelSettings* Find(const UWorld* World);

	/** The level settings Rig reads: those of the level the rig is in (a map opened as a sublevel of another keeps its own);
	    null when that level has none yet. */
	static UHarmonyLevelSettings* FindForRig(const AHarmonyCaptureRig* Rig);

	/** World's level settings (MoveFrom's own level's, when given), made when there are none: moved from MoveFrom when given (its values copied in, then cleared
	    off the rig, so a saved level holds them once), else the defaults; the World Settings (and the rig) are Modify'd first
	    (undoable inside the caller's transaction). Null without a world or World Settings. bOutCreated: they were made now. */
	static UHarmonyLevelSettings* FindOrCreate(UWorld* World, AHarmonyCaptureRig* MoveFrom, bool* bOutCreated = nullptr);

	/** Called on every new level settings object (the fallback module fills Fallback from the project's settings when it
	    isn't moved from a rig). */
	static TFunction<void(UHarmonyLevelSettings&)>& OnCreated();

	/** These settings' values written over a job's (the fields the level holds). */
	void ApplyTo(FHarmonyCaptureJobSettings& Settings) const;
	/** A job's values of the fields the level holds, copied in. */
	void CopyFrom(const FHarmonyCaptureJobSettings& Settings);
};

namespace HarmonyLevelSettings
{
	/** What a capture or training of Rig uses: the rig's Capture settings, with the level's settings over them when the
	    level has them (before the move, the rig's own values). 30 Nov 2026: a moved setting the rig itself still sets (not
	    its default) wins over the level's: one a script set on the rig, or a second rig's own (TakeRigValues). */
	HARMONYCAPTURE_API FHarmonyCaptureJobSettings GetJobSettings(const AHarmonyCaptureRig* Rig);

	/** Changes Rig's job settings where they live: the level settings when the level has them, else the rig itself (before
	    the move). Edit gets the current values and changes them; the object written is Modify'd (call inside a transaction),
	    and gets PostEditChange so the editor (and the Harmony panel) hear of it. False with no rig. */
	HARMONYCAPTURE_API bool EditJobSettings(AHarmonyCaptureRig* Rig, TFunctionRef<void(FHarmonyCaptureJobSettings&)> Edit);

	/** True when Rig's level holds its settings (moved), false when the rig still does. */
	HARMONYCAPTURE_API bool IsMoved(const AHarmonyCaptureRig* Rig);

	/** The moved fields Rig sets (those not at their defaults) written over Into; true when there was one. */
	HARMONYCAPTURE_API bool TakeRigValues(FHarmonyCaptureJobSettings& Into, const FHarmonyCaptureJobSettings& Rig);

	/** The fields the level holds, reset to their defaults in Settings (the rig's copy after the move). */
	HARMONYCAPTURE_API void ResetMovedFields(FHarmonyCaptureJobSettings& Settings);

	/** After the move, a moved setting edited on the rig itself (its own Details panel) is taken into the level's settings and
	    cleared off the rig again (AHarmonyCaptureRig::PostEditChangeProperty). Nothing before the move. */
	HARMONYCAPTURE_API void TakeMovedFromRig(AHarmonyCaptureRig* Rig);
}
