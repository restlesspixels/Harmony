// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "HarmonyTrainingSettings.generated.h"

/**
 * Project-wide defaults of Harmony training (Project Settings > Plugins > Harmony Training, saved to
 * Config/DefaultGame.ini). Per-capture settings (the MRQ output, the capture rig) override them; a training request's
 * own Steps / OptionsJson keys override them too.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Harmony Training"))
class HARMONYTRAININGEDITOR_API UHarmonyTrainingSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UHarmonyTrainingSettings();

	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }

	// ---- Training ----

	/** Steps of a training request whose Steps is 0 (MRQ output TrainingSteps 0, subsystem requests with Steps 0). */
	UPROPERTY(config, EditAnywhere, Category = "Training", meta = (ClampMin = 100))
	int32 DefaultTrainingSteps = 100000;

	/** TrainSplat options every in-editor request starts from; the request's own keys win (merged per key). */
	UPROPERTY(config, EditAnywhere, Category = "Training")
	FString DefaultTrainingOptionsJson = TEXT("{\"strategy\":\"mcmc\"}");

	/** Editor mode M5b: a base training through the capture job saves its progress every that many steps, so a crash or a
	    power cut loses at most that much (0 = off). Pausing, cancelling and closing the editor always save, whatever this
	    is. One saved training per asset, overwritten each time, deleted once the splat is saved. */
	UPROPERTY(config, EditAnywhere, Category = "Training", meta = (ClampMin = 0))
	int32 CheckpointEverySteps = 10000;

	// ---- Dataset cache ----

	/** Captures write their dataset (COLMAP text model with the sampler's points, downscaled PNGs, harmony_dataset.json)
	    into <DatasetCacheRoot>/<capture name>, so they can be trained again without rendering (TrainFromCache,
	    StartTrainingFromCache). A capture's own setting can override this; the capture rig's buttons always cache
	    (Retrain From Last Capture and Bake Variants need it). */
	UPROPERTY(config, EditAnywhere, Category = "Dataset Cache")
	bool bCacheCaptureDatasets = true;

	/** Root folder of the dataset cache. Relative paths are relative to the project folder. Empty: Saved/HarmonyTraining/Datasets. */
	UPROPERTY(config, EditAnywhere, Category = "Dataset Cache")
	FString DatasetCacheRoot = TEXT("Saved/HarmonyTraining/Datasets");

	/** Use Dataset Cache Root for every capture, ignoring rigs' working directories. Scripts that pass their own root set this. */
	UPROPERTY(config, EditAnywhere, Category = "Dataset Cache")
	bool bIgnoreRigWorkingDirectories = false;

	/** How many superseded capture-job captures to keep in each working folder. The newest capture of each rig, map, variant
	    and asset, the capture each splat was trained from, and everything they depend on are always kept. External folders
	    are never deleted. Editors on older Harmony builds don't know these rules: give them MaxCachedDatasets=0.
	    0 = keep all. Folders of failed captures (no manifest, mrq_capture.json success false) are always removed. */
	UPROPERTY(config, EditAnywhere, Category = "Dataset Cache", meta = (ClampMin = 0))
	int32 MaxCachedDatasets = 3;

	/** Where capture jobs and training sessions keep their run records (job_<id>.json, train_<id>.json), which say how a
	    job ended after a restart. Empty: Saved/HarmonyTraining/Runs. Relative paths are relative to the project folder.
	    Read on every use, so -ini:Game:[/Script/HarmonyTrainingEditor.HarmonyTrainingSettings]:RunRecordsDir=<dir> at
	    launch and a change of the settings object at runtime both apply at once (test fixtures keep their records apart
	    with it; M2 gap G9). */
	UPROPERTY(config, EditAnywhere, AdvancedDisplay, Category = "Dataset Cache")
	FString RunRecordsDir;

	/** Disk a capture takes in the working folder per pixel of each shot's render (Resolution x Resolution), with
	    everything a capture keeps (training images, depth and the other channels, the camera model, the seed). The panel's
	    disk estimate uses it for a rig with no capture of its own at that resolution yet; a rig's own newest capture of the
	    same resolution, whose size the job recorded, is used instead when there is one (M3 gap G27). 0: no estimate
	    without such a capture. */
	UPROPERTY(config, EditAnywhere, AdvancedDisplay, Category = "Dataset Cache", meta = (ClampMin = 0.0))
	float EstimatedCaptureBytesPerPixel = 7.0f;   // measured: 7.2 per saved pixel (Env_Showroom, 1173 shots); a render pixel is a saved one

	// ---- Capture ----

	/** Seconds a capture takes per image at 1024 px and 8 temporal samples, for the panel's time estimate of a rig with no
	    timed capture of its own yet (editor mode M4, gap G39). Scaled by resolution squared times samples for other
	    settings. A rig's own captures, which record how long they took, replace it from the second capture on. 0: no
	    estimate without such a capture. */
	UPROPERTY(config, EditAnywhere, AdvancedDisplay, Category = "Capture", meta = (ClampMin = 0.0))
	float EstimatedCaptureSecondsPerImage = 0.56f;

	/** Seconds a capture takes once, whatever its size: the render's start and warm-up, and the lighting capture. Added
	    once per capture to an estimate made from Estimated Capture Seconds Per Image. */
	UPROPERTY(config, EditAnywhere, AdvancedDisplay, Category = "Capture", meta = (ClampMin = 0.0))
	float EstimatedCaptureOverheadSeconds = 60.0f;

	/** A capture rig whose CaptureRadiusMode is ProjectDefault trains everything the cameras see when true; when false,
	    only what lies within DefaultCaptureRadiusMeters of the world origin (farther pixels and the sky are masked out of
	    the loss and UE's own sky shows behind the splats at runtime).
	    Default true for now: masking the sky also masks the glass in front of it, so glass seen against
	    the sky goes unsupervised until training composites a background image (roadmap P7b). */
	UPROPERTY(config, EditAnywhere, Category = "Capture")
	bool bTrainToInfinity = true;

	UPROPERTY(config, EditAnywhere, Category = "Capture", meta = (ClampMin = 1.0, EditCondition = "!bTrainToInfinity"))
	float DefaultCaptureRadiusMeters = 2000.0f;

	/** Absolute path of DatasetCacheRoot. */
	FString GetDatasetCacheRootAbsolute() const;

	/** Absolute path of RunRecordsDir (empty: <project>/Saved/HarmonyTraining/Runs). HarmonyTrainingEditor::GetRunRecordsDir
	    reads this. */
	FString GetRunRecordsDirAbsolute() const;

	/** The folder a capture goes to when its rig (or its MRQ output) names Override as its working directory: the project's
	    root for an empty Override or when bIgnoreRigWorkingDirectories is set, else Override (relative: under the project
	    folder). Absolute, normalised. */
	static FString ResolveDatasetCacheRoot(const FString& Override);

	/** A training request's CheckpointEverySteps: RequestValue when it is 0 or more, else (-1) CheckpointEverySteps. */
	int32 ResolveCheckpointEverySteps(int32 RequestValue) const;

	/** DefaultTrainingOptionsJson with Override's keys on top (both JSON objects; an empty / invalid side is skipped). */
	FString MergeTrainingOptions(const FString& Override) const;

	/** The splat budget a training gets when neither the rig's Splat budget nor its options set one:
	    DefaultTrainingOptionsJson's cap_max (rounded), else HarmonyTraining::DefaultCapMax (M3 design 2.1.3). */
	int32 GetDefaultSplatBudget() const;

	/** Bytes one shot of a capture at Resolution takes from EstimatedCaptureBytesPerPixel; -1 when that is 0 or
	    Resolution isn't positive (M3 gap G27). */
	int64 EstimateCaptureBytesPerShot(int32 Resolution) const;
};
