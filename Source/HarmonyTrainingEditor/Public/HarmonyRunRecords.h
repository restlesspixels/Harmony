// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "HarmonyRunRecords.generated.h"

/**
 * Editor mode M1 (Docs/Refinement/harmony-editor-mode-m1-design.md 2.8): one small JSON file per capture job and per
 * training session in <project>/Saved/HarmonyTraining/Runs, rewritten as the run moves on. It is what is left of a run
 * that failed, was cancelled or was cut off by the editor closing, so the state function can still say so after a
 * restart: a capture's manifest only ever records what succeeded.
 *
 * Records are per machine by design (they live with the project's Saved folder, not in a working folder that several
 * machines may share): a training session has no working folder, and a job can fail before its capture folder exists.
 */

/** Where a run stands. On disk: running / ok / failed / cancelled. */
UENUM(BlueprintType)
enum class EHarmonyRunState : uint8
{
	Running,
	Ok,
	Failed,
	Cancelled
};

/** One step of a capture job (the base capture, then one per variant option). On disk: pending / running / done / failed /
    skipped. Also the step state of the job's live status. */
UENUM(BlueprintType)
enum class EHarmonyJobStepState : uint8
{
	Pending,
	Running,
	Done,
	Failed,
	Skipped
};

USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyRunRecordStep
{
	GENERATED_BODY()

	/** Variant set and option of the step; both none for the base capture. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FName Set;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FName Option;

	/** The step's capture folder (absolute); empty until it has one. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FString Cache;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	EHarmonyJobStepState State = EHarmonyJobStepState::Pending;

	/** Why it failed or was skipped (HarmonyRunReason); none otherwise. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FName ReasonCode;

	/** The raw message that came with ReasonCode. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FString Message;

	/** Capture folders the prune after this step's capture deleted. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	TArray<FString> Pruned;
};

USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyRunRecord
{
	GENERATED_BODY()

	/** The job id of a capture job, or a training session's own id (GUID digits). Names the file. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FString Id;

	/** capture_only / capture_and_train / bake_variants / retrain (capture jobs: file job_<id>.json), or training (a
	    training session: file train_<id>.json). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FString Kind;

	/** The capture job a training session belongs to; empty for a training started on its own. For a job record: Id. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FString JobId;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FString RigPath;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FString RigLabel;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FString Map;

	/** The output asset (long package name). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FString Asset;

	/** The job's working folder (resolved). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FString WorkingDirectory;

	/** The capture folder a training reads. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FString SourceCache;

	/** The editor process that ran it. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FString ProcessHost;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	int32 ProcessId = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FString ProcessExe;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FString ProcessCreatedUtc;

	/** ISO 8601, UTC. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FString StartedUtc;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FString UpdatedUtc;

	/** As read: a record left Running by a process that is gone reads as Failed with ReasonCode editor_closed (see
	    bInterrupted). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	EHarmonyRunState State = EHarmonyRunState::Running;

	/** The job's phase when the record was last written (rendering, training, baking, ...); free text. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FString Phase;

	/** The run's result line (the job's LastResult, a training's Result) once it has ended. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FString Result;

	/** Why it failed or was cancelled (HarmonyRunReason); none while running and when ok. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FName ReasonCode;

	/** The raw message that came with ReasonCode. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FString Message;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	TArray<FHarmonyRunRecordStep> Steps;

	/** Not on disk. The file says running, but its process is no longer alive (the editor closed or crashed): State and
	    ReasonCode were set to Failed / editor_closed by the read. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	bool bInterrupted = false;

	/** Not on disk: the file the record was read from, or last written to. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Run Record")
	FString File;
};

/** The reason codes of run records and their steps. The plain-language text of each is in the state text table. */
namespace HarmonyRunReason
{
	inline const TCHAR* const EditorClosed = TEXT("editor_closed");               // the editor closed, or crashed, mid-run
	inline const TCHAR* const CaptureFailed = TEXT("capture_failed");             // the render stopped early
	inline const TCHAR* const RigGone = TEXT("rig_gone");                         // the level or the rig was closed before a render (M2 stage A2)
	inline const TCHAR* const NotCached = TEXT("not_cached");                     // the render ended without a capture folder
	inline const TCHAR* const TrainingFailed = TEXT("training_failed");
	inline const TCHAR* const AssetNotSaved = TEXT("asset_not_saved");
	inline const TCHAR* const MasksFailed = TEXT("masks_failed");
	inline const TCHAR* const BakeFailed = TEXT("bake_failed");
	inline const TCHAR* const VariantNotApplied = TEXT("variant_not_applied");
	inline const TCHAR* const Cancelled = TEXT("cancelled");
}

/** Kind values of FHarmonyRunRecord. */
namespace HarmonyRunKind
{
	inline const TCHAR* const CaptureOnly = TEXT("capture_only");
	inline const TCHAR* const CaptureAndTrain = TEXT("capture_and_train");
	inline const TCHAR* const BakeVariants = TEXT("bake_variants");
	inline const TCHAR* const Retrain = TEXT("retrain");
	inline const TCHAR* const Training = TEXT("training");
}

namespace HarmonyTrainingEditor
{
	/** Finished records kept when a new one is written. */
	constexpr int32 MaxFinishedRunRecords = 200;

	/** The project's Run Records Dir (UHarmonyTrainingSettings::RunRecordsDir, M2 gap G9), absolute: empty is
	    <project>/Saved/HarmonyTraining/Runs, a relative path is under the project. Read on every call, so -ini at launch and
	    the settings object changed at runtime both take effect at the next call. Every function below takes a Dir that is
	    this folder when empty. */
	HARMONYTRAININGEDITOR_API FString GetRunRecordsDir();

	/** A new id (GUID digits): a capture job's JobId, a training session's record id. */
	HARMONYTRAININGEDITOR_API FString NewRunId();

	/** A record of this process, Running, started now. Not written yet. */
	HARMONYTRAININGEDITOR_API FHarmonyRunRecord MakeRunRecord(const FString& Kind, const FString& Id);

	/** job_<Id>.json, or train_<Id>.json for Kind training, in Dir. */
	HARMONYTRAININGEDITOR_API FString GetRunRecordFile(const FHarmonyRunRecord& Record, const FString& Dir = FString());

	/** Writes the record (one rename: a reader never sees half of one), setting UpdatedUtc and File. The first write of a
	    record also removes the oldest finished records beyond MaxFinishedRunRecords. bInterrupted and File are not
	    written; a record that was read as interrupted is written as what it reads as (Failed, editor_closed). */
	HARMONYTRAININGEDITOR_API bool WriteRunRecord(FHarmonyRunRecord& Record, FString& OutError, const FString& Dir = FString());

	/** Reads one record file. A record that says running whose process is not alive (the same test as for pins; another
	    computer's is alive until 48 hours after its last update) comes back Failed / editor_closed with bInterrupted. */
	HARMONYTRAININGEDITOR_API bool ReadRunRecord(const FString& File, FHarmonyRunRecord& Out, FString& OutError);

	/** Every readable record in Dir, newest first (StartedUtc). */
	HARMONYTRAININGEDITOR_API TArray<FHarmonyRunRecord> ListRunRecords(const FString& Dir = FString());

	/** Deletes the oldest finished records (anything not running, interrupted ones included) beyond MaxFinished. Returns
	    how many were deleted. WriteRunRecord calls it; exposed for tests. */
	HARMONYTRAININGEDITOR_API int32 PruneRunRecords(const FString& Dir = FString(), int32 MaxFinished = MaxFinishedRunRecords);

	HARMONYTRAININGEDITOR_API FString RunRecordToJson(const FHarmonyRunRecord& Record);
	/** The record as the file has it: no process check (ReadRunRecord does that). */
	HARMONYTRAININGEDITOR_API bool RunRecordFromJson(const FString& Json, FHarmonyRunRecord& Out, FString& OutError);
}
