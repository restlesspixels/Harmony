// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HarmonyTrainingTypes.h"

struct FHarmonyTrainingDataset;

/**
 * Editor mode M5b (harmony-editor-mode-m5-design.md 2.4): a training checkpoint, the exact state of a run between two
 * steps, so a paused, cancelled or interrupted training can carry on from the same step.
 *
 * One checkpoint is a folder:
 *   checkpoint.json   FHarmonyTrainingCheckpointMeta (written last: a folder without it is not a checkpoint)
 *   state/            the parameters, WriteStateDir's format (logical N rows)
 *   adam.bin          Adam's moments in device layout, fp32 (FHarmonyTrainingAdamCPU)
 *   err.bin           the relocation error sums, float2 per row (only when the run's reloc_score uses them)
 *   loss.f32          (loss, l1, ssim, mse) of steps 0 to Step - 1
 * Writes go to <Dir>.writing, then the old folder becomes <Dir>.old, the new one is renamed in and .old is deleted, so a
 * crash mid-write keeps the previous checkpoint (the readers fall back to a complete .writing or to .old).
 */
struct HARMONYTRAINING_API FHarmonyTrainingCheckpointMeta
{
	int32 Version = 1;
	/** Steps done: the run carries on with step Step. */
	int32 Step = 0;
	/** The run's planned steps and its LR schedule length (max_steps, else Steps). */
	int32 Steps = 0;
	int32 MaxSteps = 0;
	/** Logical N of the saved state (rows of state/, adam.bin, err.bin) and the GPU state's capacity (cap_max for MCMC). */
	int32 NumSplats = 0;
	int32 StateCapacity = 0;
	/** N of the run's init splats: the per-step N schedule is rebuilt from it (an addition to the design's field list). */
	int32 InitNumSplats = 0;
	/** The run's merged options (resume uses these, not today's defaults), their FNV-1a 64 hash (hex), and the run's init. */
	FString OptionsJson;
	FString OptionsHash;
	FString Init;
	/** Train images of the dataset and FNV-1a 64 (hex) over their sorted names: a resume on other images is refused. */
	int32 NumTrainImages = 0;
	FString TrainNamesHash;
	/** Context the caller fills (CheckpointContext of the session): the source capture folder, the asset, the job, the
	    training hash; and who wrote it. */
	FString SourceCache;
	FString AssetPath;
	FString JobId;
	FString TrainingHash;
	FString Host;
	uint32 Pid = 0;
	/** Filled by WriteTrainingCheckpoint. */
	FDateTime SavedUtc;
	double WriteSeconds = 0.0;
	int64 Bytes = 0;
};

namespace HarmonyTraining
{
	/** The checkpoint files (FHarmonyTrainingCheckpointMeta's comment). */
	inline const TCHAR* const CheckpointMetaFileName = TEXT("checkpoint.json");

	/**
	 * Writes a checkpoint into Dir through <Dir>.writing and the atomic swap above. Fills Meta's SavedUtc, WriteSeconds and
	 * Bytes in the file (and in OutWritten when given). Params, Adam and ErrSums hold Meta.NumSplats rows (ErrSums may
	 * be empty); Loss holds Meta.Step rows. Any thread. False + OutError on failure, with the previous checkpoint kept.
	 */
	HARMONYTRAINING_API bool WriteTrainingCheckpoint(const FString& Dir, const FHarmonyTrainingCheckpointMeta& Meta, const FHarmonyTrainingSplatsCPU& Params,
		const FHarmonyTrainingAdamCPU& Adam, TConstArrayView<FVector2f> ErrSums, TConstArrayView<FVector4f> Loss, FString& OutError,
		FHarmonyTrainingCheckpointMeta* OutWritten = nullptr);

	/** checkpoint.json only (cheap: the state reads it to show "Stopped at step N"). False when there is no complete
	    checkpoint at Dir (nor a complete .writing or an .old beside it). */
	HARMONYTRAINING_API bool ReadTrainingCheckpointMeta(const FString& Dir, FHarmonyTrainingCheckpointMeta& Out, FString& OutError);

	/** Everything, with every size checked against the meta. Any thread. */
	HARMONYTRAINING_API bool LoadTrainingCheckpoint(const FString& Dir, FHarmonyTrainingCheckpointMeta& OutMeta, FHarmonyTrainingSplatsCPU& OutParams,
		FHarmonyTrainingAdamCPU& OutAdam, TArray<FVector2f>& OutErrSums, TArray<FVector4f>& OutLoss, FString& OutError);

	/** The folder that holds Dir's checkpoint: Dir when complete, else a complete <Dir>.writing (a swap interrupted after
	    the write), else <Dir>.old (interrupted between the two renames); empty when none. */
	HARMONYTRAINING_API FString ResolveTrainingCheckpointDir(const FString& Dir);

	/** Deletes Dir and its .writing / .old siblings. True when none of them is left. */
	HARMONYTRAINING_API bool DeleteTrainingCheckpoint(const FString& Dir);

	/** FNV-1a 64 over the sorted names of the dataset's train images ("\n"-joined UTF-8), as 16 hex digits. */
	HARMONYTRAINING_API FString ComputeTrainNamesHash(const FHarmonyTrainingDataset& Dataset);
	/** FNV-1a 64 over a string's UTF-8 bytes, as 16 hex digits. */
	HARMONYTRAINING_API FString HashCheckpointString(const FString& Text);

	/** A resume's dataset must have the checkpoint's train images: same count and same names hash. False + a plain
	    OutError ("the capture's images changed since this training was saved ...") otherwise. */
	HARMONYTRAINING_API bool CheckCheckpointDataset(const FHarmonyTrainingCheckpointMeta& Meta, const FHarmonyTrainingDataset& Dataset, FString& OutError);

	/** Test hook (automation tests of this module only): the next write fails after its files, before checkpoint.json. */
	void SetTrainingCheckpointWriteFailureForTest(bool bFail);
}
