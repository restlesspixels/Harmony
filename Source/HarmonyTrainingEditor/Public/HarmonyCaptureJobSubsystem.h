// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "HarmonyCaptureEditorHooks.h"
#include "HarmonyCaptureRig.h"
#include "HarmonyRunRecords.h"
#include "HarmonyStateMessage.h"
#include "HarmonyTrainingDatasetCache.h"            // FHarmonyCaptureTiming
#include "HarmonyTrainingEditorSubsystem.h"         // FHarmonyTrainingRequest (M5 test seam)
#include "HarmonyTrainingMoviePipelineOutput.h"     // EHarmonyCapturePart
#include "HarmonyVariantSource.h"
#include "TickableEditorObject.h"

#include "HarmonyCaptureJobSubsystem.generated.h"

class SNotificationItem;
namespace UE::Harmony::Licensing { class FLicensedJob; }
class ULevelSequence;
class UMoviePipelineExecutorBase;
class UMoviePipelineQueue;

namespace HarmonyTrainingEditor
{
	class FHarmonyCaptureIndex;
	class FHarmonyVariantBakeTask;
	class IHarmonyVariantBakeOps;
}

/** What the capture job is doing (UHarmonyCaptureJobSubsystem::GetJobStatus). Python: unreal.HarmonyCaptureJobPhase. */
UENUM(BlueprintType)
enum class EHarmonyCaptureJobPhase : uint8
{
	Idle,
	/** The Movie Render Queue executor runs. */
	Rendering,
	/** Waiting for the render's Play In Editor session to end. */
	AfterRender,
	/** The base trains in UHarmonyTrainingEditorSubsystem. */
	Training,
	/** Waiting for the training session to let go of the GPU. */
	NextRender,
	/** A variant option is baked: since M5b without blocking (FHarmonyVariantBakeTask: masks, the option's training runs
	    on the training subsystem's session, its delta, the commit), ticked by the job. */
	Baking
};

// EHarmonyCaptureJobKind, the capture job's actions, is declared in HarmonyStateMessage.h (included above).

/** One capture of a job: the base (Set None), then one per variant option. */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyCaptureJobStepInfo
{
	GENERATED_BODY()

	/** None: the base capture. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	FName Set;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	FName Option;

	/** What the set shows when the job starts (restored after the option's capture). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	FName BaseOption;

	/** The step's capture folder (absolute); empty until it is captured (or, for a reused base, the reused folder). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	FString CacheDir;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	EHarmonyJobStepState State = EHarmonyJobStepState::Pending;

	/** The job has switched the editor's level to this step's Option for its render: from the start of the render until
	    the render's Play In Editor session has ended, the set shows Option, not BaseOption (the state function judges the
	    rig as if it showed BaseOption meanwhile). False for the base and once the base option is back. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	bool bApplied = false;

	/** M5 (design 2.3 item 2, D86): an option step that bakes from an earlier capture of the option (paired with the same
	    base capture and poses) instead of rendering it: CacheDir is that capture from the start, and the step goes
	    straight to its bake. State stays Pending until then (the run record's states have no "reused"). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	bool bReused = false;
};

/** M5 (design 2.3): one variant option of a splat asset or a variant source, by name. Python: unreal.HarmonyVariantKey. */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyVariantKey
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Capture")
	FName Set;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony|Capture")
	FName Option;

	FHarmonyVariantKey() = default;
	FHarmonyVariantKey(FName InSet, FName InOption) : Set(InSet), Option(InOption) {}

	bool operator==(const FHarmonyVariantKey& Other) const { return Set == Other.Set && Option == Other.Option; }
	FString ToString() const { return FString::Printf(TEXT("%s / %s"), *Set.ToString(), *Option.ToString()); }
};

/** M5 (C++ only): what a job would do, as PlanStart planned it (UHarmonyCaptureJobSubsystem::CheckStartOnIndex's
    OutPlan), for the state's texts ("2 reuse their captures; 1 is captured again"). Filled also when the plan is refused,
    as far as it got. */
struct HARMONYTRAININGEDITOR_API FHarmonyCaptureJobPlan
{
	/** The steps: the base (Set None), then one per option to bake. CacheDir and bReused as the job would start them. */
	TArray<FHarmonyCaptureJobStepInfo> Steps;
	/** The job trains the base (and so replaces the splat and must re-bake every variant on it). */
	bool bTrainsBase = false;
	/** The base trains from the rig's Train from folder (ResolveTrainingSource), Steps[0].CacheDir. */
	bool bExternalSource = false;
	/** Option steps that bake from an earlier capture, and those that render. */
	int32 NumReused = 0;
	int32 NumRendered = 0;
	/** Variants on the asset that the job would not bake again (variants_would_be_lost). */
	TArray<FHarmonyVariantKey> LostVariants;
};

/** The capture job as it is now, or as the last job ended (UHarmonyCaptureJobSubsystem::GetJobStatus). */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyCaptureJobStatus
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	EHarmonyCaptureJobPhase Phase = EHarmonyCaptureJobPhase::Idle;

	/** The running or last job's action; None before the first job started. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	EHarmonyCaptureJobKind Kind = EHarmonyCaptureJobKind::None;

	/** GUID digits; every capture of the job records it (manifest job_id) and its run record is job_<id>.json. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	FString JobId;

	/** The rig's path in the editor's level. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	FString RigPath;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	FString MapName;

	/** Long package name of the splat asset. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	FString OutputAsset;

	/** The folder the job captures into (the rig's working directory, resolved). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	FString WorkingDirectory;

	/** Index into Steps of the step in progress (a reused base starts at 1). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	int32 StepIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	int32 StepCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	TArray<FHarmonyCaptureJobStepInfo> Steps;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	int32 NumShots = 0;

	/** "Set / Option" of every option baked so far. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	TArray<FString> Baked;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	bool bCancelRequested = false;

	/** Seconds since the render or the training in progress started; 0 when idle. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	float PhaseSeconds = 0.0f;

	/** When the job started (UTC, set when Start commits; MinValue before the first job): "Capturing the scene · started 2
	    minutes ago" (M2 gap G18). Kept as the job ended. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	FDateTime StartedUtc = FDateTime::MinValue();

	/** GetStatus(). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	FString Status;

	/** GetLastResult(). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	FString LastResult;

	// ---- Editor mode M4 (M2 gap G11, M4 gap G40, design 2.8): the capture in progress (step StepIndex), while Phase is
	//      Rendering or AfterRender; None, 0, 0 and -1 otherwise. ----

	/** Starting until the render's first frame (also before the Harmony output has set up), then the output's parts;
	    Saving once the output has finished and the job is closing the render. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	EHarmonyCapturePart CapturePart = EHarmonyCapturePart::None;

	/** Rendering: images received; MeasuringDepth: images measured (both passes in one count); of ImagesTotal. Never
	    decreases within a part. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	int32 ImagesDone = 0;

	/** Rendering: NumShots (the job's sequence has one frame a shot); MeasuringDepth: the capture's images (the output's
	    count of views); the other parts: NumShots. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	int32 ImagesTotal = 0;

	/** Seconds left of this capture (HarmonyTrainingEditor::EstimateCaptureSecondsLeft), never negative; -1 when not known. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	float SecondsLeft = -1.0f;

	// ---- Editor mode M5b (design 1.2, 2.5): the option being baked, while Phase is Baking; "", -1, 0, 0, -1 otherwise ----

	/** The bake's stage: masks, prepare, training, completing_run, delta, commit (FHarmonyVariantBakeTask::LexStage). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	FString BakeStage;

	/** The card's bar: the option's training steps done over all of its runs' steps, 0..1 (1 once it trains no more). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	float BakeFraction = -1.0f;

	/** The option's training run in progress (1-based) and the runs planned. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	int32 BakeRunIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	int32 BakeRunCount = 0;

	/** "About 4 min left for this variant": seconds left of the option's training; -1 when not known. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	float BakeSecondsLeft = -1.0f;

	/** The option step being baked (index into Steps), and how many option steps the job bakes: "2 of 3". */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	int32 BakeOptionIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	int32 BakeOptionCount = 0;
};

/** What Bake Variants does with one variant set. Python: unreal.HarmonyVariantSetPlanKind (the struct below has the
    plain name). */
UENUM(BlueprintType, meta = (ScriptName = "HarmonyVariantSetPlanKind"))
enum class EHarmonyVariantSetPlan : uint8
{
	/** Every option but the one the scene shows now is captured and baked. */
	Bake,
	/** Not in the rig's Variant Sets To Bake. */
	FilteredOut,
	/** The scene shows none of the set's options, so there is no base to compare an option with. */
	SkippedNoCurrentOption
};

/** One variant set as Bake Variants plans it (UHarmonyCaptureJobSubsystem::GetVariantPlan). */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyVariantSetPlan
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	FName Set;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	EHarmonyVariantSetPlan Plan = EHarmonyVariantSetPlan::Bake;

	/** The option the scene shows now: the base the other options are baked against. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	FName CurrentOption;

	/** Every option of the set, as the variant source lists them (the current one included). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	TArray<FName> Options;

	/** Options the variant source left out, and why (FHarmonyCaptureVariantSet::SkippedOptions). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture")
	TArray<FHarmonyCaptureVariantSkip> SkippedOptions;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHarmonyCaptureJobChanged, const FHarmonyCaptureJobStatus&, Status);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FHarmonyCaptureJobFinished, bool, bSuccess, const FString&, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHarmonyCaptureJobRefused, const FString&, Reason);

/** Codes of the messages CheckStart returns (their texts are in HarmonyStateText.cpp). */
namespace HarmonyJobCode
{
	inline const TCHAR* const NoJobKind = TEXT("no_job_kind");
	inline const TCHAR* const JobBusy = TEXT("job_busy");
	inline const TCHAR* const NeedsEditor = TEXT("needs_editor");
	inline const TCHAR* const PlayInEditor = TEXT("play_in_editor");
	inline const TCHAR* const TrainingRunning = TEXT("training_running");
	inline const TCHAR* const NoRig = TEXT("no_rig");
	inline const TCHAR* const LevelUnsaved = TEXT("level_unsaved");
	inline const TCHAR* const OutputAssetInvalid = TEXT("output_asset_invalid");
	inline const TCHAR* const OutputAssetReadOnly = TEXT("output_asset_read_only");
	/** M3 gap G25: not a code of its own but the second wording of output_asset_invalid (the message keeps that code): a
	    path outside this project's content (a root no content folder is mounted at, engine content, an engine plugin's). */
	inline const TCHAR* const OutputAssetNotInContent = TEXT("output_asset_not_in_content");
	inline const TCHAR* const WorkingFolderInCapture = TEXT("working_folder_in_capture");
	/** M2 gap G6: the working folder can't be made (the nearest thing on its path that exists is a file, or nothing on it
	    exists). Refuses every job that captures (not Retrain); also setup.working_folder's Not available code. */
	inline const TCHAR* const WorkingFolderUnavailable = TEXT("working_folder_unavailable");
	inline const TCHAR* const NoBaseCapture = TEXT("no_base_capture");
	inline const TCHAR* const BaseInOtherRoot = TEXT("base_in_other_root");
	inline const TCHAR* const ReuseBaseNeedsSplat = TEXT("reuse_base_needs_splat");
	inline const TCHAR* const BaseUnreadable = TEXT("base_unreadable");
	inline const TCHAR* const NoVariantSource = TEXT("no_variant_source");
	inline const TCHAR* const NoVariantOptions = TEXT("no_variant_options");
	/** Info, not a refusal: only from the state function, whose inspection loads nothing, when the variant source's sets
	    are in an asset that is not loaded (no_variant_options is then not checked; Start loads the asset and checks it). */
	inline const TCHAR* const VariantSetsNotLoaded = TEXT("variant_sets_not_loaded");
	/** M4 gap G38: the rig has include boxes, but none of their camera positions is left (keep-outs, geometry, Shot Set). */
	inline const TCHAR* const NoShots = TEXT("no_shots");
	/** M4 gap G38: no shots because the rig has no include box at all (custom views alone still capture). */
	inline const TCHAR* const NoIncludeVolume = TEXT("no_include_volume");
	inline const TCHAR* const BaseViewCount = TEXT("base_view_count");
	inline const TCHAR* const BasePosesChanged = TEXT("base_poses_changed");
	inline const TCHAR* const SequenceFailed = TEXT("sequence_failed");

	// ---- M5 (design 1.4, 2.1, 2.3) ----
	/** Blocking on Generate's variants: a job that trains the base would leave variants of the asset that it does not
	    bake again (filtered out, skipped, gone from the variant source). Details: [0] the refusal, then one "Set / Option"
	    per variant. Args: Count, Variant (the first), Asset. */
	inline const TCHAR* const VariantsWouldBeLost = TEXT("variants_would_be_lost");
	/** Blocking on Generate's splat: the rig's Train from folder can't be trained from. Details: [0] the refusal, [1] the
	    first CheckDatasetFolder code (folder_missing, no_model, ...), then CheckDatasetFolder's errors. Args: Folder. */
	inline const TCHAR* const SourceFolderUnusable = TEXT("source_folder_unusable");
	/** Blocking on Generate's splat: a folder trains the splat only, and the asset has variants. Args: Asset, Count. */
	inline const TCHAR* const SourceExternalHasVariants = TEXT("source_external_has_variants");
	/** Start only (bug 8's pre-flight): the variant source could not apply an option the job would render, or put its
	    set back. Details: [0] the refusal, [1] "Set / Option". Args: Variant. */
	inline const TCHAR* const VariantCannotApply = TEXT("variant_cannot_apply");
	/** M5b (5T2): Resume without a saved training, and a saved training whose capture is gone. Declared in 5J1. */
	inline const TCHAR* const NoSavedTraining = TEXT("no_saved_training");
	inline const TCHAR* const ResumeSourceMissing = TEXT("resume_source_missing");
	/** 27 Nov 2026, Train added views: the rig has no enabled added view; the splat isn't trained yet; the splat has variants
	    (which a refined splat would lose: retrain and re-bake instead). */
	inline const TCHAR* const NoAddedViews = TEXT("no_added_views");
	inline const TCHAR* const AddedViewsNeedSplat = TEXT("added_views_need_splat");
	inline const TCHAR* const AddedViewsHaveVariants = TEXT("added_views_have_variants");
}

/** M3 gap G25 (design 2.4): what UHarmonyCaptureJobSubsystem::CheckOutputAsset finds about an output asset's path. */
enum class EHarmonyOutputAssetCheck : uint8
{
	Ok,
	/** Not a valid long package name: bad characters, spaces, empty, a read-only root such as /Temp or /Script. */
	Invalid,
	/** Outside this project's content: a root no content folder is mounted at, engine content or an engine plugin's. */
	NotInProjectContent,
	/** A valid name whose package file exists and is read-only. */
	ReadOnly
};

/**
 * One-click capture (the capture rig's Capture buttons): no Level Sequence, Movie Render Queue preset or post process
 * volume to set up by hand. From the rig in the open level it builds, in memory:
 *   - a Level Sequence that steps the rig's ShotIndex through every shot (one frame each) with a camera cut to the rig;
 *   - a Movie Render Queue job (deferred, square Resolution, TemporalSamples, Harmony Training output, the exposure lock
 *     and lens-effect switches of the rig's Capture settings);
 * renders it in Play In Editor and then:
 *   - Capture Only: keeps the dataset cache (in the rig's working directory, else the project's Dataset Cache Root) for
 *     TrainFromCache;
 *   - Capture and Train: trains the splat in the editor (live preview) into the rig's OutputAsset (its capture is cached
 *     too, whatever the project's Cache Capture Datasets says: Retrain and Reuse Base need the asset's own last capture);
 *   - Bake Variants: captures and trains the base as above, then, per option of the rig's Variant Source (only the sets
 *     in VariantSetsToBake, all when empty), applies the option, captures it, restores the base and bakes the option into
 *     the asset as a sparse appearance delta (BuildVariantMasks -> TrainVariant -> BakeVariantOption).
 * Every job has an id (each capture's manifest records it), pins its captures until it ends, and leaves a run record in
 * Saved/HarmonyTraining/Runs (HarmonyRunRecords.h), so a failure or an interrupted job is still visible after a restart.
 * Python: unreal.get_editor_subsystem(unreal.HarmonyCaptureJobSubsystem).capture_and_train(rig) etc.; is_busy(),
 * get_status(), get_last_result(), get_job_status(), check_start(rig, kind); on_job_changed / on_job_finished /
 * on_job_refused.
 */
UCLASS()
class HARMONYTRAININGEDITOR_API UHarmonyCaptureJobSubsystem : public UEditorSubsystem, public FTickableEditorObject
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	/** Each returns "" when the job started, else why it could not (also shown as a notification and broadcast through
	    OnJobRefused). A job that started but failed before this returns (its render or training could not start) returns
	    the error as well, and OnJobFinished(false, ...) follows at the next editor tick (not from inside this call). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture")
	FString CaptureOnly(AHarmonyCaptureRig* Rig);

	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture")
	FString CaptureAndTrain(AHarmonyCaptureRig* Rig);

	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture")
	FString BakeVariants(AHarmonyCaptureRig* Rig);

	/** Trains the rig's output asset again from its newest base capture (FindLastBaseCapture): no render. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture")
	FString RetrainFromLastCapture(AHarmonyCaptureRig* Rig);

	/** The one-go job (EHarmonyCaptureJobKind::CaptureTrainAndBake, M2 gap G21): Bake Variants with Reuse Base For Variants
	    off whatever the rig says: captures the scene, trains the splat, then captures and bakes every variant option. The
	    rig's setting is not changed. Its run record's kind is bake_variants. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture")
	FString CaptureTrainAndBake(AHarmonyCaptureRig* Rig);

	/**
	 * M5 (design 2.3 item 6, D92): bakes (or re-bakes) these variant options of the rig's variant source onto the current
	 * splat: Bake Variants with Reuse Base forced on (the base is never retrained; the rig's setting is not changed), its
	 * plan cut to these options (a set the rig's Variant Sets To Bake leaves out is still baked when asked for here). An
	 * option with an earlier capture paired with the splat's base capture bakes from it without a render. Refused as
	 * Reuse Base is (reuse_base_needs_splat, no_base_capture, base_poses_changed), and no_variant_options when none of
	 * them is in the variant source. Its kind is BakeVariants.
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture")
	FString BakeVariantOptions(AHarmonyCaptureRig* Rig, const TArray<FHarmonyVariantKey>& Variants);

	/**
	 * M5b (design 2.4, D105): carries on with the saved training of the rig's output asset (its checkpoint slot,
	 * GetSavedTrainingDir): Retrain From Last Capture with the base trained from the checkpoint's own capture and options
	 * (TrainRequest.ResumeFrom), then the asset's variants baked again as after any retrain. Refused with no_saved_training
	 * when the asset has no saved training, and resume_source_missing when the capture it trained from is gone. Its run
	 * record's kind is retrain.
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture")
	FString ResumeTraining(AHarmonyCaptureRig* Rig);

	/**
	 * 27 Nov 2026 (EHarmonyCaptureJobKind::TrainAddedViews): renders the rig's enabled added views (its CustomViews, one
	 * camera each) into a capture of their own (role "added_views"; never a base capture), then trains the splat on from
	 * itself for the rig's AddedViewsTrainingSteps, on its newest base capture plus the added views repeated, at a fifth of
	 * a first training's learning rates, and saves it into the output asset. The views are marked trained when it
	 * succeeds. Refused with no_added_views, added_views_need_splat, no_base_capture and added_views_have_variants.
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture")
	FString TrainAddedViews(AHarmonyCaptureRig* Rig);

	/** M5b (design 2.4, D98): the checkpoint slot of Rig's output asset when it holds a saved training (absolute, as
	    HarmonyTraining::ResolveTrainingCheckpointDir finds it: the slot, or its .writing / .old during a swap); "" when none. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture")
	static FString GetSavedTrainingDir(const AHarmonyCaptureRig* Rig);

	/** M5b ("Start over", D95): deletes the saved training of Rig's output asset. The splat is not changed. True when there
	    was one and it is gone, or there was none. Refused (false) while a job or a training runs. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture")
	bool DiscardSavedTraining(AHarmonyCaptureRig* Rig);

	/** M5 (design 2.1): the rig's Train from folder as Retrain uses it: absolute (a relative path is under the project
	    folder), normalised; "" when the rig has none (Retrain trains from the rig's own capture). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture")
	static FString ResolveTrainingSource(const AHarmonyCaptureRig* Rig);

	/** Whether a job can make Folder its working folder (M2 gap G6): it exists as a folder, or the nearest thing above it
	    that exists is a folder (the job makes the rest). False when that nearest thing is a file, or nothing on the path
	    exists (a drive that isn't there). OutBlocker: the file or the path's root that stops it. One rule for CheckStart,
	    Start and the state's setup.working_folder item. */
	static bool CanMakeWorkingFolder(const FString& Folder, FString* OutBlocker = nullptr);

	/**
	 * What Start would say to Kind on Rig now, without changing anything (no member, no marker, nothing loaded): "" when it
	 * would start, else the refusal text Start would return. OutMessages: every Blocking reason found (in the order Start
	 * checks them; the first is the one returned, and Details[0] of each is its refusal text), in plain language. The shot
	 * checks run on the rig's markers as they are (CountShots); Start regenerates them first, so a rig edited since its
	 * markers were made can still be refused by Start for its shots.
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture")
	FString CheckStart(AHarmonyCaptureRig* Rig, EHarmonyCaptureJobKind Kind, TArray<FHarmonyStateMessage>& OutMessages) const;

	/** CheckStart on an index the caller built (the state function shares one per call). The index must hold the rig's
	    resolved root (ResolveRigCacheRoot) and the project's root. M5: OutPlan (optional) gets the steps the job would
	    run, which option captures it would reuse, and the variants it would lose. */
	FString CheckStartOnIndex(AHarmonyCaptureRig* Rig, EHarmonyCaptureJobKind Kind, const HarmonyTrainingEditor::FHarmonyCaptureIndex& Index,
		TArray<FHarmonyStateMessage>& OutMessages, FHarmonyCaptureJobPlan* OutPlan = nullptr) const;

	/** The job and its steps as they are now (or as the last job ended). */
	UFUNCTION(BlueprintPure, Category = "Harmony|Capture")
	FHarmonyCaptureJobStatus GetJobStatus() const;

	/** The newest dataset cache of this map's base capture for OutputAsset ("" when there is none): its manifest's job is
	    <map>_Base (exactly: not a variant set named Base, not another map sharing the prefix) and its out_asset is
	    OutputAsset (a long package name; ".Object" is ignored). Caches written before out_asset was recorded match any
	    asset, and OutputAsset "" matches any cache of the map. Searched: WorkingDirectory resolved as a rig's
	    (UHarmonyTrainingSettings::ResolveDatasetCacheRoot; "" is the project's Dataset Cache Root) and the project's root,
	    newest of both. RigPath (a rig's path in the editor level) leaves out captures of other rigs; captures that recorded
	    no rig (before editor mode M1) still match. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture")
	static FString FindLastBaseCapture(const FString& MapName, const FString& OutputAsset, const FString& WorkingDirectory = TEXT(""),
		const FString& RigPath = TEXT(""));

	/** The newest dataset cache of this map's capture of one variant option ("" when there is none): its manifest's job is
	    <map>_<set>_<option> (the name Bake Variants gives the option's capture); out_asset, roots and rig as in
	    FindLastBaseCapture. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture")
	static FString FindLastOptionCapture(const FString& MapName, const FString& OutputAsset, FName VariantSet, FName Option,
		const FString& WorkingDirectory = TEXT(""), const FString& RigPath = TEXT(""));

	/** The splat asset a job of Rig writes (long package name): Capture.OutputAsset without ".Object", or, when empty,
	    /<the map's mount>/Splats/SPL_<map>. "" without a rig or a world. Not checked for validity (CheckStart does). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture")
	static FString ResolveCaptureOutputAsset(const AHarmonyCaptureRig* Rig);

	/**
	 * Whether an output asset path can take a splat (M3 gap G25, design 2.4). One rule for the state's Output asset row and
	 * PlanStart, so they can't disagree:
	 *   - not a valid long package name (FPackageName::IsValidLongPackageName's EErrorCode): PackageNamePathNotMounted for a
	 *     root that no content folder is mounted at gives NotInProjectContent; a read-only root (/Temp, /Script, which the
	 *     engine also reports as not mounted for a writable name) and every other code give Invalid;
	 *   - valid, and the mount's content folder is in the engine's folder (/Engine, an engine plugin's): NotInProjectContent;
	 *   - valid, and the package's file exists and is read-only: ReadOnly;
	 *   - else Ok (a project plugin's content and a runtime mount of the project's are project content).
	 * OutFile: the .uasset file the name maps to (empty when it maps to none). OutReason: the engine's or this function's
	 * reason, for Detail (empty for Ok).
	 */
	static EHarmonyOutputAssetCheck CheckOutputAsset(const FString& PackageName, FString& OutFile, FText& OutReason);

	/** The level of Rig has a file (a level never saved has a /Temp package): a capture renders the saved level. False
	    without a rig or a world. */
	static bool HasSavedLevel(const AHarmonyCaptureRig* Rig);

	/** True when Rig's output asset is the default one (Capture.OutputAsset empty) and its level has never been saved: the
	    default path follows the map's name, which the first save gives, so it is not judged yet (level_unsaved says what to
	    do). M2 stage 9-fix; since M3 (G22) the state reads it as "Needs a saved level". */
	static bool IsOutputAssetNamedOnSave(const AHarmonyCaptureRig* Rig);

	/** The folder a job of Rig captures into: its Capture.WorkingDirectory through
	    UHarmonyTrainingSettings::ResolveDatasetCacheRoot (absolute; the project's root when empty or ignored). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture")
	static FString ResolveRigCacheRoot(const AHarmonyCaptureRig* Rig);

	/** Rig's path in the editor's level (a Play In Editor copy gives its editor rig's path): what captures record as rig.path. */
	static FString GetEditorRigPath(const AHarmonyCaptureRig* Rig);

	/** How Bake Variants would treat each variant set of Rig's Variant Source now (one GetVariantSets call). Empty without
	    a source. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture")
	static TArray<FHarmonyVariantSetPlan> GetVariantPlan(AHarmonyCaptureRig* Rig);

	/** The same from sets the caller already has (Source->GetVariantSets(World)). */
	static TArray<FHarmonyVariantSetPlan> PlanVariantSets(const AHarmonyCaptureRig& Rig, const TArray<FHarmonyCaptureVariantSet>& Sets);

	/** Stops the render, the training or the bake. A training saves its progress first (M5b: it can be resumed, see
	    ResumeTraining); a variant bake stops at once (M5b), keeping the options baked so far and leaving the one in progress
	    off the asset. Once the trained asset is being saved the save cannot be stopped: the job then ends after it,
	    reporting the asset as written. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture")
	void Cancel();

	UFUNCTION(BlueprintPure, Category = "Harmony|Capture")
	bool IsBusy() const { return Phase != EHarmonyCaptureJobPhase::Idle; }

	/** What the job is doing now. */
	UFUNCTION(BlueprintPure, Category = "Harmony|Capture")
	FString GetStatus() const { return Status; }

	/** How the last job ended: "OK: ..." or "ERROR: ..." ("" before the first one ends). */
	UFUNCTION(BlueprintPure, Category = "Harmony|Capture")
	FString GetLastResult() const { return LastResult; }

	/** The phase, the step, a step's state or the status text changed. Coalesced and broadcast from the editor tick (before
	    the tick acts on the phase, so a listener sees Baking before the blocking bake), never from inside a job function
	    (the render's callbacks, the bake, a request, Cancel, the training's end). A job's end is one last change (Idle),
	    broadcast right before its OnJobFinished. */
	UPROPERTY(BlueprintAssignable, Category = "Harmony|Capture")
	FHarmonyCaptureJobChanged OnJobChanged;

	/** Once per started job, at the editor tick after it ended (never from inside the call that ended it: the bake, a
	    request, Cancel, the training's end), after its Idle OnJobChanged. Its run record, manifests and pins are final;
	    the job is idle unless another one was started since it ended, so a listener may start another. Result is the
	    job's GetLastResult() as it ended. Not broadcast while the editor shuts down. */
	UPROPERTY(BlueprintAssignable, Category = "Harmony|Capture")
	FHarmonyCaptureJobFinished OnJobFinished;

	/** A request was refused (Reason: the text the request returned). Also for the rig's buttons, which discard it. */
	UPROPERTY(BlueprintAssignable, Category = "Harmony|Capture")
	FHarmonyCaptureJobRefused OnJobRefused;

	/** The rig buttons' entry point (FHarmonyCaptureEditorHooks, bound by the module). */
	void HandleRequest(AHarmonyCaptureRig* Rig, EHarmonyCaptureRequest Request);

	/** Feedback 1 F11: true while the Harmony editor mode is open (it calls this on enter and exit), whose panel shows the
	    job's progress and Cancel. While true no pending progress toast is shown: one already up goes, and a job that
	    starts shows none. The toast that says a job finished or failed still shows. Back to false while a job runs: the
	    pending toast (with Cancel) comes back with the current status, as for the rig's own buttons. */
	void SetProgressToastSuppressed(bool bSuppressed);
	bool IsProgressToastSuppressed() const { return bProgressToastSuppressed; }
	/** Whether the job in progress shows its pending progress toast now (tests). */
	bool HasProgressToastForTest() const { return Notification.IsValid(); }

	// ---- tests only (M2 gap G17: where the bake sits in the tick, checked without a render) ----
	/** Puts an idle job in Baking: one variant step (Set / Option, Running), this rig path, no render, run record, pin or
	    applied option. While the job runs, each tick's bake calls OnBake instead of TickBake (the phase stays Baking,
	    as after a bake that has not finished the job). False when a job runs. End it with Cancel. */
	bool BeginBakingForTest(const FString& InRigPath, FName Set, FName Option, TFunction<void()> OnBake);
	/** SetPhase(Baking) again, as the job does before each variant's bake. */
	void BakeNextForTest();
	/** SetStatus(Text): a change of the status text during the same bake. */
	void SetStatusForTest(const FString& Text);

	// ---- tests only (M4 Job.CaptureProgress, Job.ShotsChangedAtStart: a job that commits without a render) ----
	/** Set: Start calls this instead of the rig's GenerateCameraSamples (a regenerate that changes the count). */
	void SetRegenerateForTest(TFunction<void(AHarmonyCaptureRig&)> InRegenerate) { RegenerateForTest = MoveTemp(InRegenerate); }
	/** True: StartRender sets the step up and enters Rendering as usual but starts no Movie Render Queue executor; the test
	    ends the render with EndRenderForTest (after UHarmonyTrainingMoviePipelineOutput::PublishCaptureResultForTest). */
	void SetNoRenderForTest(bool bInNoRender) { bNoRenderForTest = bInNoRender; }
	/** The render of a SetNoRenderForTest job ended (as OnExecutorFinished): the next tick runs AfterRender. */
	void EndRenderForTest(bool bSuccess);
	/** Set: the job's clock (seconds, as FPlatformTime::Seconds) for its progress and time left. */
	void SetClockForTest(TFunction<double()> InClock) { ClockForTest = MoveTemp(InClock); }

	// ---- tests only (M5 Job.PreflightApply: a variant source that fails to apply one option) ----
	/** Set: Start's pre-flight (bug 8) asks this instead of the variant source whether Set / Option applies; it is called
	    for the option and then for the set's base option, as the source would be. */
	void SetPreflightApplyForTest(TFunction<bool(FName Set, FName Option)> InApply) { PreflightApplyForTest = MoveTemp(InApply); }
	/** Set: the job's training is not started; StartBaseTraining succeeds and the job waits in Training until the test
	    calls FinishTrainingForTest (as the training subsystem's OnFinished). */
	void SetNoTrainingForTest(bool bInNoTraining) { bNoTrainingForTest = bInNoTraining; }
	/** The last training request StartBaseTraining made (also with SetNoTrainingForTest). */
	const FHarmonyTrainingRequest& GetLastTrainRequestForTest() const { return LastTrainRequestForTest; }
	/** OnTrainingFinished, as the training subsystem would call it, for a SetNoTrainingForTest job in Training. */
	void FinishTrainingForTest(bool bSuccess, const FString& Result);

	// ---- tests only (M5b Job.BakeTaskStages, Job.BakeCancelMidOption: the bake task with fake stages) ----
	/** Set: each option's bake task gets its stages from this factory instead of the real bake (masks, trainer, session,
	    delta, commit). */
	void SetBakeOpsForTest(TFunction<TSharedRef<HarmonyTrainingEditor::IHarmonyVariantBakeOps, ESPMode::ThreadSafe>()> InFactory) { BakeOpsForTest = MoveTemp(InFactory); }
	/** The bake task of the option in progress (null when none). */
	const HarmonyTrainingEditor::FHarmonyVariantBakeTask* GetBakeTaskForTest() const { return BakeTask.Get(); }

	//~ FTickableEditorObject
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual ETickableTickType GetTickableTickType() const override { return ETickableTickType::Always; }

private:
	struct FStep
	{
		FName Set;          // None: the base capture
		FName Option;
		FName BaseOption;   // what the set shows when the job starts (restored after the option's capture)
		FString CacheName;
		FString CacheDir;
		bool bApplied = false;
		EHarmonyJobStepState State = EHarmonyJobStepState::Pending;
		FName ReasonCode;          // why it failed (HarmonyRunReason)
		FString Message;
		TArray<FString> Pruned;    // what the prune after its capture deleted
		HarmonyTrainingEditor::FHarmonyCaptureTiming Timing;   // M4: taken at the end of its AfterRender, written at the step's end
		bool bReused = false;      // M5: an option step whose CacheDir is an earlier capture of the option (no render)
	};

	/** Everything Start decides before it commits (PlanStart): nothing of it is a member until the last check passed. */
	struct FStartPlan
	{
		EHarmonyCaptureRequest Request = EHarmonyCaptureRequest::CaptureOnly;
		/** The action asked for: CaptureTrainAndBake runs the BakeVariants request without reusing the base. */
		EHarmonyCaptureJobKind Kind = EHarmonyCaptureJobKind::None;
		AHarmonyCaptureRig* Rig = nullptr;
		UWorld* World = nullptr;
		FHarmonyCaptureJobSettings Settings;
		FString MapPackage;
		FString MapName;
		FString OutputAsset;
		FString CacheRoot;          // resolved
		FString RigPath;
		FString RigLabel;
		TArray<FStep> Steps;
		bool bReuseBase = false;    // Retrain, or Bake Variants with Reuse Base: Steps[0].CacheDir is the base found
		int32 BaseNumImages = -1;   // Bake Variants with Reuse Base: the base manifest's views, and its fingerprint's poses
		FString BasePosesHash;
		bool bLockExposure = false;
		float LockEV100 = 0.0f;
		bool bExposureKnown = false;
		FString ExposureNote;
		// ---- M5 ----
		bool bTrainsBase = false;        // the job trains the base, so every variant on the asset must be baked again
		bool bExternalSource = false;    // Retrain from the rig's Train from folder (Steps[0].CacheDir)
		bool bSourceNeedsManifest = false;   // that folder passes CheckDatasetFolder but has no manifest yet: Start writes one
		bool bRenders = false;           // some step renders (the base, or an option that is not reused)
		FString BaseRenderedPosesHash;   // a reused base's manifest rendered_poses_hash (pairs the option captures)
		TArray<FHarmonyVariantKey> LostVariants;
		// ---- M5b ----
		FString ResumeFrom;              // ResumeTraining: the checkpoint folder the base training carries on from
		FString ResumeTrainingHash;      // its meta's training hash (the asset's record keeps the original training's)
		// ---- 27 Nov 2026: Train added views ----
		FString AddedViewsBase;          // the base capture the splat goes on training from (with the added views' capture)
	};

	/** A job's end as Finish left it, for the next Tick to broadcast (its Idle OnJobChanged, then OnJobFinished). */
	struct FEndedJob
	{
		FHarmonyCaptureJobStatus Status;
		bool bSuccess = false;
		FString Result;
	};

	/** InKind: the action (None: the request's own kind; CaptureTrainAndBake with the BakeVariants request). OnlyVariants
	    (M5, BakeVariantOptions): the bake request with Reuse Base forced on and the plan cut to these options. */
	FString Start(AHarmonyCaptureRig* InRig, EHarmonyCaptureRequest InRequest, EHarmonyCaptureJobKind InKind = EHarmonyCaptureJobKind::None,
		const TArray<FHarmonyVariantKey>* OnlyVariants = nullptr);
	/** The checks before the rig's markers are regenerated, into Out and OutMessages; writes no member. bShotChecks (the
	    CheckStart form): goes on past a Blocking reason where the later checks can still run, adds the shot checks on the
	    markers as they are, and loads nothing. Otherwise (Start): returns at the first Blocking reason. InIndex: the
	    captures to look a reused base up in (the rig's root and the project's); null builds one when a base is looked up.
	    False: a Blocking message was added. */
	bool PlanStart(AHarmonyCaptureRig* InRig, EHarmonyCaptureJobKind InKind, bool bShotChecks, const HarmonyTrainingEditor::FHarmonyCaptureIndex* InIndex,
		FStartPlan& Out, TArray<FHarmonyStateMessage>& OutMessages, const TArray<FHarmonyVariantKey>* OnlyVariants = nullptr) const;
	/** M5 (design 2.3 item 2): the newest capture of Set / Option in the base's root whose manifest pairs it with the base
	    step's capture (base_cache_name is the base's folder name, and rendered_poses_hash the base's); "" when none. */
	static FString FindReusableOptionCapture(const HarmonyTrainingEditor::FHarmonyCaptureIndex& Index, const FStartPlan& Plan, const FStep& Base,
		FName Set, FName Option);
	/** M5 (bug 8, design 2.3 item 4): every option step that will render is applied and its set put back, before anything
	    is changed; the level's and the rig's dirty flags are put back as they were. False: the first that failed, in
	    OutMessages (variant_cannot_apply). */
	bool PreflightVariants(const FStartPlan& Plan, TArray<FHarmonyStateMessage>& OutMessages) const;
	/** The plan as FHarmonyCaptureJobPlan (CheckStartOnIndex's OutPlan). */
	static void SummarisePlan(const FStartPlan& Plan, FHarmonyCaptureJobPlan& Out);
	/** M5: an option step's bake starts (a reused capture goes straight here, without a render). */
	void BeginBake();
	/** M5b: ticks the option's bake task (made on the first call), and ends the step when the task has. */
	void TickBake();
	/** M5b: the rest of the option's step once its bake committed: the bake entry in its capture's manifest, the option's
	    lighting, Baked, then the next step. */
	void FinishBakedStep(const FString& CommitResult);
	/** M5b: drops the bake task (cancelling what it runs) and lets the training subsystem drop its variant session. */
	void EndBakeTask();
	/** The checks that need the shots: their count, and a reused base's views and poses (PosesHash: the rig's). No shots on
	    a kind that renders: no_include_volume when the rig has no include box, else no_shots (M4 gap G38). */
	void CheckShots(const FStartPlan& Plan, int32 Shots, const FString& PosesHash, TArray<FHarmonyStateMessage>& OutMessages) const;
	/** M4 (design 2.8): reads the Harmony output's progress for this job's render and publishes it in the status, marking
	    the job changed on a change of part, and at most every 0.5 s for progress. Phase Rendering or AfterRender only. */
	void PollCaptureProgress();
	/** M4 gaps G39, G48: what a capture step records at its end (size, seed, timing, the shot change at Start). */
	void RecordStepCapture(const FStep& Step) const;
	double JobClock() const;
	bool BuildSequence(AHarmonyCaptureRig& InRig, int32 NumShots, TObjectPtr<ULevelSequence>& OutSequence, FString& OutError) const;
	bool StartRender(FString& OutError, FName& OutReasonCode);
	void OnExecutorFinished(UMoviePipelineExecutorBase* InExecutor, bool bSuccess);
	void AfterRender();
	bool StartBaseTraining(FString& OutError, const FString& FromCache = FString());
	UFUNCTION()
	void OnTrainingFinished(bool bSuccess, const FString& Result);
	void AdvanceToNextStep();
	void RestoreVariant(FStep& Step);
	/** True: lock the capture's exposure at OutEV100 (else the scene's own exposure is used as it is). bOutKnown: OutEV100 is
	    the exposure the views are rendered at, also when the scene locks it itself (16 Nov 2026: then it goes to the lighting
	    probe only, so the Harmony actor shows the level at the splats' exposure). */
	static bool ResolveExposureLock(const FHarmonyCaptureJobSettings& InSettings, UWorld* World, float& OutEV100, bool& bOutKnown, FString& OutDescription);
	/** Ends the job: ReasonCode (HarmonyRunReason) goes to the run record and the step that was running. */
	void Finish(bool bSuccess, const FString& Message, FName ReasonCode = NAME_None);
	void SetPhase(EHarmonyCaptureJobPhase NewPhase);
	void SetStatus(const FString& Text);
	/** Shows the pending progress toast (throbber, Cancel) with Text, unless it shows or is suppressed (F11). */
	void ShowProgressToast(const FText& Text);
	void SetStepState(int32 Index, EHarmonyJobStepState State);
	/** Writes RunRecord with the steps as they are now (a failed write is logged; the job goes on). */
	void WriteJobRecord();
	/** The pin reason of this job's captures: "job <id>", as the MRQ output writes it. */
	FString JobPinReason() const;
	void UnbindTraining();

	UPROPERTY(Transient)
	TObjectPtr<ULevelSequence> Sequence;

	UPROPERTY(Transient)
	TObjectPtr<UMoviePipelineQueue> Queue;

	UPROPERTY(Transient)
	TObjectPtr<UMoviePipelineExecutorBase> Executor;

	TWeakObjectPtr<AHarmonyCaptureRig> Rig;
	TWeakObjectPtr<UWorld> World;
	EHarmonyCaptureRequest Request = EHarmonyCaptureRequest::CaptureOnly;
	EHarmonyCaptureJobKind Kind = EHarmonyCaptureJobKind::None;
	FHarmonyCaptureJobSettings Settings;
	FString JobId;
	FString MapName;
	FString OutputAsset;
	FString CacheRoot;                // the resolved root this job captures into
	FString RigPath;
	FString RigLabel;
	int32 NumShots = 0;
	bool bLockExposure = false;
	float LockEV100 = 0.0f;           // with bLockExposure: the EV100 the capture is locked at (ResolveExposureLock)
	bool bExposureKnown = false;      // LockEV100 is the views' exposure (locked by the job or by the scene)
	int64 RenderCaptureCount = 0;     // GetLastCaptureCount when the current render started (AfterRender: is the last result ours?)
	TArray<FStep> Steps;
	int32 StepIndex = 0;
	EHarmonyCaptureJobPhase Phase = EHarmonyCaptureJobPhase::Idle;
	bool bRenderSucceeded = false;
	bool bCancelRequested = false;
	bool bTrainingBound = false;
	bool bBaking = false;             // TickBake is running (the commit's SavePackages may pump a tick)
	bool bJobChanged = false;         // OnJobChanged is due at the next tick
	bool bBakingAnnounced = false;    // Baking was broadcast for the current bake (M2 gap G17: one paint before the editor blocks)
	TFunction<void()> BakeForTest;    // BeginBakingForTest: called in place of BakeCurrentStep until the job ends
	FDateTime StartedUtc = FDateTime::MinValue();   // when the job committed (FHarmonyCaptureJobStatus::StartedUtc)
	bool bDeinitializing = false;
	/** Licensing v1: the job's admission (FLicensedJob::Begin in Start), held until Finish so the job's own training, bakes
	    and fallback pass without checking again. */
	TSharedPtr<UE::Harmony::Licensing::FLicensedJob> LicensedJob;
	bool bRecordActive = false;       // RunRecord belongs to the job in progress
	TArray<FEndedJob> EndedJobs;      // ends Finish left for the next tick to broadcast, in the order the jobs ended
	FHarmonyRunRecord RunRecord;
	TArray<FString> Baked;
	FString Status;
	FString LastResult;
	double PhaseStartSeconds = 0.0;
	TSharedPtr<SNotificationItem> Notification;
	bool bProgressToastSuppressed = false;    // F11: the editor mode is open (SetProgressToastSuppressed)

	// ---- M4: the capture in progress (design 2.8) and what the job's start found (2.6, 2.7) ----
	EHarmonyCapturePart CapturePart = EHarmonyCapturePart::None;
	int32 ImagesDone = 0;
	int32 ImagesTotal = 0;
	double SecondsLeft = -1.0;
	double RenderStartSeconds = 0.0;          // JobClock when this step's render started
	double CapturePartStartSeconds = 0.0;     // JobClock when CapturePart last changed
	double LastProgressBroadcastSeconds = 0.0;
	int32 LastBroadcastDone = 0;
	int32 LastBroadcastSecondsLeft = -1;      // whole seconds
	double RenderSecondsPerImage = -1.0;      // this render's frames' rate, once its frames are in
	double RenderFramesInSeconds = -1.0;      // Rendering's part seconds when the last frame came in (-1 before)
	double LastRenderPartSeconds = 0.0;       // the last Rendering progress seen
	int32 LastRenderDone = 0;
	double CaptureEstimateSeconds = -1.0;     // one capture of this job (EstimateCaptureSeconds), the time left's prior
	bool bHasRecordedTiming = false;          // RecordedTiming: this rig's newest timed capture
	HarmonyTrainingEditor::FHarmonyCaptureTiming RecordedTiming;
	int32 ShotsEstimatedAtStart = -1;         // G48: CountShots before Start's regenerate, and TotalShots after it, when
	int32 ShotsRenderedAtStart = -1;          // they differ (both -1 otherwise)
	TFunction<void(AHarmonyCaptureRig&)> RegenerateForTest;
	bool bNoRenderForTest = false;
	TFunction<double()> ClockForTest;
	// ---- M5 test seams ----
	TFunction<bool(FName, FName)> PreflightApplyForTest;
	bool bNoTrainingForTest = false;
	FHarmonyTrainingRequest LastTrainRequestForTest;
	// ---- M5b ----
	FString ResumeFrom;                 // ResumeTraining: the checkpoint the base training carries on from ("" otherwise)
	FString ResumeTrainingHash;
	// ---- 27 Nov 2026: Train added views ----
	FString AddedViewsBase;             // the base capture it trains from (pinned for the job)
	bool bShotSetOverridden = false;    // the rig's ShotSet is CustomViewsOnly for the render; SavedShotSet is put back
	EHarmonyCaptureShotSet SavedShotSet = EHarmonyCaptureShotSet::All;
	TArray<FHarmonyCaptureCustomView> AddedViewsRendered;   // the views the render took (marked trained when the job succeeds)
	void RestoreShotSet();
	// 27 Nov 2026: a job that trains the base trains the rig's enabled added views into it right after (render them, then
	// the refinement), before any option is baked: a full Capture, train and bake keeps them. The added views' capture is
	// a step of its own outside Steps (Steps stays the base and the options, as the panel and the run record read it).
	bool bChainAddedViews = false;      // decided at Start: the base is trained and the rig has enabled added views
	bool bAddedViewsPending = false;    // the base is trained: the next NextRender tick starts the added views
	bool bAddedViewsPhase = false;      // rendering or training the chained added views
	FStep AddedViewsStep;               // their capture (CacheDir pinned for the job)
	int32 PatternNumShots = 0;          // the pattern's shot count and sequence, back once the added views are done
	UPROPERTY(Transient)
	TObjectPtr<ULevelSequence> PatternSequence;
	/** The step the render or training works on: the chained added views' while bAddedViewsPhase, else Steps[StepIndex]. */
	FStep& CurrentStep() { return bAddedViewsPhase ? AddedViewsStep : Steps[StepIndex]; }
	/** Train added views, the job or the chained phase: the render is the added views alone and the training refines. */
	bool IsAddedViewsPass() const { return Kind == EHarmonyCaptureJobKind::TrainAddedViews || bAddedViewsPhase; }
	/** Starts the chained added views' render (the rig on CustomViewsOnly, a sequence of their shots). */
	bool StartChainedAddedViews(FString& OutError, FName& OutReasonCode);
	/** The chained added views are trained: the pattern's sequence back; Finish, or on to the options. */
	void EndChainedAddedViews(const FString& Result);
	// 27 Nov 2026: the rig's own output is hidden while a capture renders (a capture of its splat or fallback mesh would
	// train the splat on its own result): the level's visible components that show the output asset's splat or one of its
	// fallback meshes, put back after the render. Other splats and meshes are the scene's content and are captured.
	// 7 Dec 2026: also the translucent meshes the transparent-mesh mode hides (HideTranslucentForRender), put back the same way.
	TArray<TWeakObjectPtr<USceneComponent>> SplatsHiddenForRender;
	void HideSplatsForRender(UWorld* InWorld);
	void RestoreSplatsAfterRender();
	/** 7 Dec 2026: transparent-mesh mode (Settings.bHideTranslucentMeshes): hides InWorld's translucent static mesh components
	    for this render (HarmonyTranslucentMeshes::GatherComponents, run after the option is applied) and adds them to
	    SplatsHiddenForRender, so RestoreSplatsAfterRender puts them back (AfterRender, Finish). Returns the record of what it hid
	    here, for the Harmony output (TranslucentMeshesJson), which hides them again in the render's own world and records
	    what it hid there as the capture's. */
	FString HideTranslucentForRender(UWorld* InWorld, const AHarmonyCaptureRig& InRig);
	TSharedPtr<HarmonyTrainingEditor::FHarmonyVariantBakeTask> BakeTask;   // the option being baked (phase Baking)
	TFunction<TSharedRef<HarmonyTrainingEditor::IHarmonyVariantBakeOps, ESPMode::ThreadSafe>()> BakeOpsForTest;
};
