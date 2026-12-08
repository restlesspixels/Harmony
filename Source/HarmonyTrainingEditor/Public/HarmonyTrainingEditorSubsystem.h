// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "HarmonyRunRecords.h"
#include "Templates/SharedPointer.h"

#include "HarmonyTrainingEditorSubsystem.generated.h"

class AActor;
class FHarmonyExternalSplatSource;
class FHarmonyTrainingEditorTicker;
class FHarmonyTrainingSession;
class UHarmonyDataAsset;
class UWorld;
struct FHarmonySplatProvenance;
struct FHarmonyTrainingDataset;
namespace HarmonyTrainingEditor { class FHarmonyAssetWriteJob; }

/** What to train (UHarmonyTrainingEditorSubsystem::StartTraining). The training fields mirror UHarmonyTrainingLibrary::TrainSplat. */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyTrainingRequest
{
	GENERATED_BODY()

	/** Init splats: "colmap" (points3D of ColmapSparseDir), a state dir or a PLY. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	FString Init = TEXT("colmap");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	FString ColmapSparseDir;

	/** Images folder named as in images.txt; the downscale comes from a trailing "_<n>" (images_2 -> 2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	FString ImagesDir;

	/** 0 = the project default (Project Settings > Plugins > Harmony Training, DefaultTrainingSteps). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	int32 Steps = 0;

	/** TrainSplat's OptionsJson keys (HarmonyTrainingLibrary.h), merged per key over the project's
	    DefaultTrainingOptionsJson (default {"strategy":"mcmc"}). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	FString OptionsJson;

	/** Optional PLY (+ <base>_train.json / _loss.f32). Empty: no files. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	FString OutPly;

	/** Optional long package name (e.g. /Env_Showroom/Splats/SPL_Day): saved as a Harmony asset when training is done. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	FString AssetPath;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	bool bCompressAsset = true;

	/** Editor frame budget, training included (ms). 0 = turbo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	float FrameBudgetMs = 33.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	int32 MinStepsPerTick = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	int32 MaxStepsPerTick = 64;

	/** Draw the training splats live with Harmony's renderer in the editor world (zero-copy GPU buffers). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	bool bLivePreview = true;

	/** Minimum seconds between two preview refreshes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	float PreviewIntervalSeconds = 0.1f;

	/** Pause while Play-In-Editor runs (including the MRQ PIE executor), resume afterwards. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	bool bPauseDuringPIE = true;

	/** Keep the editor at full frame rate in the background while training (no 3 fps CPU throttling). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	bool bKeepTrainingInBackground = true;

	// ---- Editor mode M1: what the training is from (recorded on the asset, in the capture's manifest and in a run record).
	//      All optional. ----

	/** The capture folder the training reads (absolute, or a cache name under the project's Dataset Cache Root). It is
	    pinned for the session, and the asset records it as its source. StartTrainingFromCache sets it; set it when training
	    a cached capture through StartTraining. Empty: the source is not known (the asset gets no source in its record). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	FString SourceCache;

	/** UHarmonyCaptureFingerprintLibrary::HashTrainingSettings of the training settings, compared with a capture rig's.
	    Empty: StartTraining* sets it from Steps and OptionsJson as given, before any option is merged in. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	FString TrainingHash;

	/** The capture job this training belongs to (its run record names it); empty for a training started on its own. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	FString JobId;

	// ---- Editor mode M5 ----

	/** M5 (design 2.3 item 5, D88): AssetPath may be an asset with variant sets, which the new splats remove (the variants
	    were baked for the old ones). False (default): such a request is refused before anything starts. The capture job
	    sets it, because it re-bakes the variants in the same job. Python: replace_variants. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	bool bReplaceVariants = false;

	/** M5b (design 2.4): the folder this training saves its progress into (GetTrainingCheckpointDir). Empty: none. Declared
	    in stage 5J1, used from 5T2. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	FString CheckpointDir;

	/** M5b: save progress every N steps; 0 off, -1 the project setting (UHarmonyTrainingSettings::CheckpointEverySteps).
	    Declared in 5J1, used from 5T2. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	int32 CheckpointEverySteps = -1;

	/** M5b: a checkpoint folder to carry on from (its options and step count win over this request's). Empty: a new
	    training. Declared in 5J1, used from 5T2. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	FString ResumeFrom;

	// ---- 27 Nov 2026: Train added views ----

	/** A second capture folder (the added views' capture) loaded with the dataset and appended ExtraRepeat times, so its
	    few views count among the main capture's many (StartTrainingFromCache only). Empty: none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	FString ExtraCache;

	/** How many times ExtraCache's images are appended (1..256). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Training")
	int32 ExtraRepeat = 16;
};

/** Snapshot of the running (or last) session (UHarmonyTrainingEditorSubsystem::GetStatus). */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyTrainingStatus
{
	GENERATED_BODY()

	/** Idle, Loading, Uploading, Training, Paused, Draining, Finalizing, Saving (Request.AssetPath), Done, Failed, Cancelled. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FString State = TEXT("Idle");
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 Step = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 Steps = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 EnqueuedSteps = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 NumSplats = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 StateCapacity = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") float Loss = 0.0f;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") float Psnr = 0.0f;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") float MsPerStep = 0.0f;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 StepsPerTick = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") float GpuFrameMs = 0.0f;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 OverflowSteps = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 EvalDone = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 EvalTotal = 0;
	/** Val PSNR (Done, eval on). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") float ValPsnrMean = 0.0f;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") float ValPsnrMin = 0.0f;

	/** Editor frames while Training (not paused) since the start or ResetFrameStats: wall frame time and the
	    game thread's own time (GGameThreadTime), ms. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 NumFrames = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") float FrameMsP50 = 0.0f;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") float FrameMsP95 = 0.0f;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") float FrameMsMax = 0.0f;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") float GameThreadMsP50 = 0.0f;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") float GameThreadMsP95 = 0.0f;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") float FrameBudgetMs = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") bool bPaused = false;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") bool bPreviewActive = false;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int64 PreviewGeneration = 0;

	/** Process-wide leak counters: training states alive / with GPU buffers, preview buffer sets (render-thread
	    releases: read a few frames after a cancel). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 LiveTrainingStates = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 AllocatedTrainingStates = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 PreviewBufferSets = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FString Message;
	/** "OK: ..." (Done, the TrainSplat result line) or "ERROR: ...". */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FString Result;
	/** Object path of the last asset SaveAsset wrote. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FString SavedAsset;

	/** The session's Request.AssetPath, Request.SourceCache (absolute) and Request.JobId (empty without a session). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FString AssetPath;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FString SourceCache;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FString JobId;
	/** Paused because Play-In-Editor runs (bPaused is true too); it resumes by itself when Play-In-Editor ends. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") bool bPausedForPIE = false;
	/** When the session started (UTC; MinValue without a session): "Training the splat · started 5 minutes ago" (M2 gap
	    G18). Set just before its run record is made. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FDateTime StartedUtc = FDateTime::MinValue();

	// ---- Editor mode M5b (design 2.4, 2.5): declared in stage 5J1, filled since stage 5T2 ----

	/** A Pause or Cancel checkpoint is being read back or written: "Pausing · saving progress" / "Cancelling · saving
	    progress" (State "Checkpointing" while a cancel saves). Periodic checkpoints are not reported here. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") bool bSavingProgress = false;
	/** The step of the last checkpoint written by this session; -1 when none. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 LastCheckpointStep = -1;
	/** The session's Request.CheckpointDir. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FString CheckpointDir;
	/** The session trains one variant option of a bake (StartVariantRun), not a base. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") bool bVariantRun = false;
	/** A variant run's label ("Car paint / Red"); empty for a base training. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FString RunLabel;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHarmonyTrainingFinished, bool, bSuccess, const FString&, Result);
/** M5b (design 2.5): a variant run (StartVariantRun) ended: Result is the session's "OK: ..." line, "ERROR: cancelled", or
    the error. C++ only. */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnHarmonyVariantRunFinished, bool /*bSuccess*/, const FString& /*Result*/);

namespace HarmonyTrainingEditor { struct FHarmonyVariantRunSpec; }

/**
 * In-editor, non-blocking splat training. Drives one
 * FHarmonyTrainingSession per editor frame (FTickableEditorObject), optionally draws the training splats live with
 * Harmony's own renderer (a transient preview actor + zero-copy external buffers), and saves the result with the Harmony
 * asset writer. Python: s = unreal.get_editor_subsystem(unreal.HarmonyTrainingEditorSubsystem); s.start_training(req)
 * returns at once ("" or the error); poll s.get_status() or bind s.on_finished. Needs a ticking editor: launch probe
 * editors with -ExecCmds "py <script>" (a -run=pythonscript commandlet never ticks; use TrainSplat there).
 * One session at a time; starting a new one discards the previous (finished) one.
 */
UCLASS()
class HARMONYTRAININGEDITOR_API UHarmonyTrainingEditorSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Starts a session. Returns "" on success or the error (environment, options, a session already running). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Training")
	FString StartTraining(const FHarmonyTrainingRequest& Request);

	/**
	 * C++ only (Phase 4 P4, UHarmonyTrainingMoviePipelineOutput): StartTraining on an already built, in-memory dataset.
	 * Request.ColmapSparseDir / ImagesDir are not read (Init "colmap" reads Dataset->SparseDir); every other field is
	 * used as in StartTraining. The dataset must stay unchanged while the session holds it. Returns "" or the error.
	 */
	FString StartTrainingWithDataset(const FHarmonyTrainingRequest& Request, const TSharedPtr<const FHarmonyTrainingDataset>& Dataset);

	/**
	 * StartTraining on a cached capture dataset (a folder under the project's DatasetCacheRoot, or its name; see
	 * HarmonyTrainingDatasetCache.h). Request.ColmapSparseDir / ImagesDir are taken from the cache; Request.Init "" or
	 * "colmap" = the cache's points3D (the same init the capture's session used). Returns "" or the error.
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Training")
	FString StartTrainingFromCache(const FString& CacheDir, const FHarmonyTrainingRequest& Request);

	/** Cached capture datasets of Root (empty: the project's Dataset Cache Root), newest first (absolute folders). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Training")
	TArray<FString> ListDatasetCaches(const FString& Root = TEXT("")) const;

	/** M5b: a session with Request.CheckpointDir saves its progress there once paused (GetStatus().bSavingProgress until it
	    is on disk); Resume carries on from the same step. A variant run pauses in GPU memory only (D100); a pause asked
	    between two variant runs holds the next one (it starts paused). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Training")
	void PauseTraining();

	UFUNCTION(BlueprintCallable, Category = "Harmony|Training")
	void ResumeTraining();

	/** Cancels without waiting for the GPU (the release is enqueued). M5b: a session with Request.CheckpointDir first saves
	    its progress there (State "Checkpointing", bSavingProgress), then ends Cancelled; the saved training can be resumed
	    (UHarmonyCaptureJobSubsystem::ResumeTraining). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Training")
	void CancelTraining();

	/** Ends after the steps already enqueued and finalizes (files, eval, asset) as if Steps were reached. Not for a variant
	    run (D104: a half-trained option would bake a half-made delta): ignored then. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Training")
	void StopAndFinalize();

	/**
	 * M5b (design 2.5, D103), C++ only: one run of a variant bake (FHarmonyVariantDynamicTrainer's NextRun) on this
	 * subsystem's session, so it is ticked, previewed, paused (PauseTraining, ResumeTraining) and cancelled (CancelTraining)
	 * like a base training. No asset save, no run record, no checkpoint (D100), no OnFinished: OnVariantRunFinished says how
	 * it ended. Spec.OptionsJson is used as given (already merged with the project's defaults). Returns "" or the error (a
	 * session already running, the session's own checks).
	 */
	FString StartVariantRun(const HarmonyTrainingEditor::FHarmonyVariantRunSpec& Spec, const FString& Label, float FrameBudgetMs = 33.0f);

	/** M5b: the bake that ran variant runs ended (done, failed or cancelled): a variant session still there is dropped, a
	    held pause is cleared and the status no longer reads bVariantRun. Nothing when the session is a base training. */
	void EndVariantRuns();

	/** The session is a variant run (StartVariantRun). */
	bool IsVariantRun() const { return bVariantRun; }

	/** Steps consumed by the session (0 without one): GetStatus().Step without the frame statistics. */
	int32 GetSessionStep() const;

	/** Native: a variant run ended (see FOnHarmonyVariantRunFinished). Broadcast from the tick after the session finished. */
	FOnHarmonyVariantRunFinished OnVariantRunFinished;

	/** True while a session is loading, training, paused or finalizing. */
	UFUNCTION(BlueprintPure, Category = "Harmony|Training")
	bool IsTraining() const;

	/** True while a finished session's Request.AssetPath is converted, compressed and committed (GetStatus().State "Saving";
	    IsTraining() is true too). CancelTraining no longer stops anything then: the asset will be written. */
	UFUNCTION(BlueprintPure, Category = "Harmony|Training")
	bool IsSavingAsset() const { return SaveJob.IsValid(); }

	UFUNCTION(BlueprintPure, Category = "Harmony|Training")
	FHarmonyTrainingStatus GetStatus() const;

	/** Clears the frame-time statistics of GetStatus (e.g. after a warm-up). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Training")
	void ResetFrameStats();

	/** Enables / disables the live preview of the running session (it starts once the state is uploaded). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Training")
	void SetLivePreview(bool bEnabled);

	/** Writes the finished session's splats with HarmonyTrainingEditor::WriteHarmonyAsset (load-then-overwrite, non-finite
	    rows dropped, package saved), with the session's training record on the asset, and records the training in the
	    source capture's manifest (training[<package>], replacing an earlier entry for that package), so a prune keeps the
	    capture this asset says it was trained from. Returns "" or the error; a failed index write is logged only. Game
	    thread, blocking. (Request.AssetPath is saved without blocking instead: converted and compressed on a worker while
	    the status reads "Saving", then committed, with the same record and index entry.) */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Training")
	FString SaveAsset(const FString& LongPackageName, bool bCompress = true);

	/**
	 * Level-viewport pose of the ValIndex-th val camera of the running session (UE world: location cm, rotation, and the
	 * camera's horizontal FOV in degrees), from its COLMAP pose: C = -R^T t, UE = 100 * (x, -z, -y); forward = row 2 of
	 * R and up = -(row 1) mapped the same way. False (Python: None) before the dataset is loaded.
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Training")
	bool GetValCameraView(int32 ValIndex, FVector& Location, FRotator& Rotation, float& HorizontalFovDegrees) const;

	/** M5 (design 2.6, View from camera): how many val cameras GetValCameraView takes (0 before the dataset is loaded, and
	    without a session). */
	UFUNCTION(BlueprintPure, Category = "Harmony|Training")
	int32 GetNumValCameras() const;

	/** M5 (design 2.6, Hide scene): the transient actor that draws the live preview in the editor world; null when there
	    is none. Hide scene keeps it visible. */
	UFUNCTION(BlueprintPure, Category = "Harmony|Training")
	AActor* GetPreviewActor() const;

	/** M5 (design 2.3 item 5): the refusal StartTraining* gives Request now for its asset's variants, without starting:
	    "" when AssetPath is empty, has no variant sets, or Request.bReplaceVariants is set. Nothing is loaded (an asset
	    not in memory is read from its registry tags). */
	static FString CheckVariantLoss(const FHarmonyTrainingRequest& Request);

	UPROPERTY(BlueprintAssignable, Category = "Harmony|Training")
	FOnHarmonyTrainingFinished OnFinished;

	// ---- C++ (ticker) ----
	void TickTraining(float DeltaSeconds);
	bool NeedsTick() const;

	// ---- tests only (M2 gap G18: the session's start time, checked without a GPU session) ----
	/** What a session's start does after the session is made (BeginSessionRecords: the start time, the source pin, the run
	    record), for Request and without a session. False while a session or its save exists. */
	bool BeginSessionRecordsForTest(const FHarmonyTrainingRequest& Request);
	/** A session's end as far as its records go: the run record ends (cancelled) and the source pin is released. */
	void EndSessionRecordsForTest();
	/** FHarmonyTrainingStatus::StartedUtc as GetStatus gives it while a session exists. */
	FDateTime GetSessionStartedUtcForTest() const { return SessionStartedUtc; }

private:
	FString StartTrainingInternal(const FHarmonyTrainingRequest& Request, const TSharedPtr<const FHarmonyTrainingDataset>& Dataset);
	void ShutdownSession(bool bFlush);
	void ActivatePreview();
	void DeactivatePreview();
	void EnsurePreviewActor();
	void OnSessionFinished();
	/** Commits the async end-of-training save (waits for its worker if needed) and broadcasts OnFinished. */
	void FinishAsyncSave();
	bool ShouldDisableCPUThrottling() const;
	void HandleEditorPreExit();
	void HandlePreBeginPIE(const bool bIsSimulating);
	void HandleEndPIE(const bool bIsSimulating);
	void HandleMapOpened(const FString& Filename, bool bAsTemplate);
	void HandleWorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources);

	// ---- Editor mode M1 (design 4.3): the source pin, the asset's training record, the capture's training index and the
	//      session's run record ----
	/** Reads the source capture's manifest, pins the folder and writes the first run record (a session just started). */
	void BeginSessionRecords();
	/** The asset's training record of the session as it stands (the source, the steps, now). */
	FHarmonySplatProvenance MakeSplatProvenance() const;
	/** training[<asset package>] in the source capture's manifest, after a successful save, from the record that went onto
	    the asset (so the entry's trained_utc is the asset's TrainedAtUtc). */
	void RecordTrainingInSource(const UHarmonyDataAsset& Asset, const FString& LongPackageName, const FHarmonySplatProvenance& Provenance);
	/** Rewrites a running record with a new phase. */
	void UpdateRunRecord(const TCHAR* Phase);
	/** Ends a running record (nothing when it has ended already, so the first end wins: a cancel before the session's
	    own end). */
	void FinishRunRecord(EHarmonyRunState State, const TCHAR* ReasonCode, const FString& Result, const FString& Message);
	void WriteRunRecordNow();
	void ReleaseSourcePin();
	/** The editor is going away: a running record (not one whose asset is being saved: that save still completes) ends
	    as failed / editor_closed. */
	void EndRunForShutdown();
	/** M5b (D102): the editor is going away: a base training with a CheckpointDir that has not finished writes its
	    checkpoint now (blocking), so it can be resumed after the restart. */
	void SaveProgressForShutdown();

	// ---- M5b ----
	/** The session is a variant run (StartVariantRun); its label. */
	bool bVariantRun = false;
	FString VariantRunLabel;
	/** PauseTraining during a bake's variant runs: the next run starts paused until ResumeTraining (or EndVariantRuns). */
	bool bHoldVariantRuns = false;

	/** What the source capture's manifest said when the session started (read once: the folder is pinned meanwhile). */
	struct FSourceCaptureFacts
	{
		bool bRead = false;       // the manifest could be read
		bool bExternal = false;   // source == "external"
		FString JobId;
		FString RigPath;
		FString RigLabel;
		FString Map;
		FString RenderedPosesHash;
		FString FingerprintJson;
		FString TranslucentMeshesJson;   // 7 Dec 2026: "translucent_meshes" (transparent-mesh mode; empty: off), for the provenance
	};
	FSourceCaptureFacts SourceFacts;
	/** When the current (or last) session started: FHarmonyTrainingStatus::StartedUtc. */
	FDateTime SessionStartedUtc = FDateTime::MinValue();
	/** The folder this subsystem pinned for the session ("training"); empty when none. */
	FString PinnedSourceCache;
	/** The session's record (Saved/HarmonyTraining/Runs/train_<id>.json); unset before the first session. */
	TOptional<FHarmonyRunRecord> RunRecord;
	/** The record given to the end-of-training save, kept for the capture's training index. */
	TSharedPtr<FHarmonySplatProvenance> PendingProvenance;

	TSharedPtr<FHarmonyTrainingSession> Session;
	TSharedPtr<FHarmonyTrainingEditorTicker> Ticker;
	FHarmonyTrainingRequest ActiveRequest;

	/** Transient Expanded placeholder (StateCapacity empty rows) shown by the preview actor; Harmony draws the external
	    training buffers in its place (HarmonyExternalSplatSource.h). */
	UPROPERTY(Transient)
	TObjectPtr<UHarmonyDataAsset> PreviewPlaceholder;

	TWeakObjectPtr<AActor> PreviewActor;
	TSharedPtr<FHarmonyExternalSplatSource, ESPMode::ThreadSafe> PreviewSource;
	bool bPreviewWanted = false;
	bool bPausedForPIE = false;
	bool bFinishedHandled = true;
	bool bThrottleDelegateRegistered = false;
	FString SavedAssetPath;
	/** The end-of-training asset save (Request.AssetPath) while its build runs on a worker; null otherwise. */
	TSharedPtr<HarmonyTrainingEditor::FHarmonyAssetWriteJob> SaveJob;
	/** FinishAsyncSave is inside Commit (guards against re-entry from the Slate pumping of SavePackages). */
	bool bCommittingSave = false;
	/** The training result line, broadcast once SaveJob is committed. */
	FString PendingTrainingResult;

	TArray<float> FrameMsSamples;
	TArray<float> GameThreadMsSamples;

	FDelegateHandle PreExitHandle;
	FDelegateHandle PreBeginPIEHandle;
	FDelegateHandle EndPIEHandle;
	FDelegateHandle MapOpenedHandle;
	FDelegateHandle WorldCleanupHandle;
};
