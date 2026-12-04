// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HarmonyCaptureFingerprint.h"
#include "HarmonyCaptureJobSubsystem.h"
#include "HarmonyDataAsset.h"
#include "HarmonyStateMessage.h"
#include "HarmonyTrainingDatasetCache.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "HarmonyCaptureState.generated.h"

class AHarmonyCaptureRig;

/**
 * Editor mode M1 (Docs/Refinement/harmony-editor-mode-m1-design.md section 5): one call that reads a working folder (and,
 * with a capture rig, the rig, its splat asset and the jobs) and says where everything stands, in the seven states of the
 * UI guide, with plain-language reasons and the actions each step can take. Everything is read from disk (manifests, pin
 * files, run records, the asset or its registry tags), so the answer survives a restart; the live job and training only
 * add In progress and Paused on top. Nothing is loaded but manifests and small JSON files: no image, no asset.
 *
 * Every struct here is plain data (no object pointers), so FJsonObjectConverter can write it out whole. Python:
 * unreal.HarmonyCaptureStateLibrary.inspect_capture_state(working_directory, rig).
 *
 * Item keys (FHarmonyStateMessage::ItemKey, FHarmonyStepState::ItemKeys, UHarmonyCaptureStateLibrary::FindStateItem):
 * setup.rig, setup.output_asset, setup.working_folder, capture.base, splat, variant.<set>.<option> (one item per variant,
 * M2 gap G14), output.<kind>; the groups variants and outputs.lighting (M2 gap G5); for Detail, a variant's capture and bake
 * on their own, variant.<set>.<option>.capture and variant.<set>.<option>.bake. A folder's own messages use
 * folder.<folder name>. The variant source's messages (skipped sets and options, variants lost on retrain, no source or no
 * option to bake) use variants, on the Generate step, where the variant settings are (M2 design 3.3).
 *
 * M4 gap G37, on the Capture step: the groups volumes and exclusions, one item per box volume.<component name> and one per
 * excluded actor excluded.<actor path> (the actor's full path name). Match these keys as a prefix plus the rest, never by
 * splitting on dots: paths contain dots. Their statuses do not roll up into Capture (its ItemKeys stay capture.base).
 *
 * M5 (Docs/Refinement/harmony-editor-mode-m5-design.md 1.4, 2.3, 2.4; stage 5J2a declares, 5J2b fills): Generate keeps its
 * five rows; splat.source is the Splat row's data source for Detail only (FHarmonyRigState::TrainingSourceItem, like a
 * variant's .capture and .bake: no row, no roll-up). The M5 codes of items and live cards are in HarmonyStateCode below;
 * the messages' codes stay in HarmonyJobCode (HarmonyCaptureJobSubsystem.h).
 */

/** Item keys the M5 stages name in code (HarmonyStateItemKey::Splat == FName("splat")). */
namespace HarmonyStateItemKey
{
	inline const TCHAR* const CaptureBase = TEXT("capture.base");
	inline const TCHAR* const Splat = TEXT("splat");
	inline const TCHAR* const Variants = TEXT("variants");
	inline const TCHAR* const LightingOutputs = TEXT("outputs.lighting");
	/** M5: where the splat trains from (the rig's Train from folder, or its own capture): Detail of the Splat row. */
	inline const TCHAR* const SplatSource = TEXT("splat.source");
}

/** M5 codes of items and of the live card (their texts are in HarmonyStateText.cpp, stage 5J2b). */
namespace HarmonyStateCode
{
	/** splat Paused: a saved training of this asset is on disk ("Stopped at step 12,000 of 30,000 · can resume"). */
	inline const TCHAR* const TrainingResumable = TEXT("training_resumable");
	/** splat Failed: the saved training's capture was deleted (the same code as the job's refusal and the message). */
	inline const TCHAR* const ResumeSourceMissing = TEXT("resume_source_missing");
	/** splat Not started / Done, and variant.*, variants and the lighting rows Not available: the rig trains from a folder. */
	inline const TCHAR* const SourceExternal = TEXT("source_external");
	/** Live card: Pause asked, the checkpoint is being written ("Pausing · saving progress"). */
	inline const TCHAR* const TrainingPausing = TEXT("training_pausing");
	/** Live card: Cancel asked, the checkpoint is being written ("Cancelling · saving progress"). */
	inline const TCHAR* const TrainingCancelling = TEXT("training_cancelling");
	/** Live card (M5b): a variant's training run is paused ("Paused · Car paint / Red · 2 of 3"). */
	inline const TCHAR* const BakePaused = TEXT("bake_paused");
}

/** The UI guide's seven states. */
UENUM(BlueprintType)
enum class EHarmonyItemStatus : uint8
{
	NotStarted,
	InProgress,
	Paused,
	Done,
	OutOfDate,
	Failed,
	/** Cannot be done here or now (needs something first, or is not this build's to read); never rolls up. */
	NotAvailable
};

/** One thing the UI shows a state for: a capture folder, the base capture, the splat, a variant, an output. */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyItemState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	EHarmonyItemStatus Status = EHarmonyItemStatus::NotStarted;

	/** The text table's code for why (HarmonyStateText.cpp); none when nothing needs saying. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName Code;

	/** Plain language, about 60 characters; empty when Done or Not started need nothing said. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FText Summary;

	/** Why, in a few words (about 30 characters, sentence case: "Camera layout changed"): the text table's short phrase
	    for Code; empty when the code has none. A group's summary uses it (M2 gap G5). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FText Short;

	/** Technical facts and raw messages from disk (the UI's detail level). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FString> Details;

	/** 0..1 while something runs; -1 when there is no measure. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	float Progress = -1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FText ProgressText;

	/** A second line under ProgressText while something runs ("About 12 min left", "Capture 2 of 4 · about 5 min left for
	    it"); empty when there is nothing to add. M4 gap G40: the progress card's first note line. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FText ProgressNote;

	/** The actions the item's Detail offers as links, in order (M4 gaps G37, G43): go_to_generate on capture.base with variant
	    captures ("Open Generate"); add_include_volume and replace_cameras on volumes; add_selected_excluded on exclusions.
	    The panel gives each its label; empty when the Detail has no link. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FName> DetailActions;

	/** The folder the item is on disk, absolute (a capture's folder, the working folder); empty when it has none. M2 gap
	    G20: a row's "Show in Explorer". */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString Folder;

	/** The asset the item is in, as a long package name (the splat asset for the splat, its variants' bakes and its
	    outputs; the output asset of Setup); empty when it has none or the asset does not exist yet (Setup's output asset
	    excepted). M2 gap G20: a row's "Browse to asset". */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString AssetPath;
};

/** Who made a capture folder (FHarmonyCaptureFolderState::Source). */
UENUM(BlueprintType)
enum class EHarmonyCaptureSource : uint8
{
	/** Captured by this build or a later M1 build (manifest source "capture"). */
	Capture,
	/** A dataset made elsewhere, set up with CreateDatasetManifest (source "external"). */
	External,
	/** Captured before M1 (no source key, but a job name): a job's or a script's capture. */
	Legacy,
	/** Anything else: no manifest, a manifest that cannot be read, or one that names neither. */
	Unknown
};

/** training["<asset>"] of a capture's manifest: a successful training of that asset from this capture. */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyFolderTrainingEntry
{
	GENERATED_BODY()

	/** Long package name. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString Asset;

	/** The asset's PointSetId after that training. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FGuid PointSetId;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 StepsDone = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 NumSplats = 0;

	/** ISO 8601, UTC, as on disk (equal to the asset's Provenance.TrainedAtUtc for that training). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString TrainedAtUtc;
};

/** bake["<asset>"] of an option capture's manifest: a successful bake of this option into that asset. */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyFolderBakeEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString Asset;

	/** The asset's PointSetId the option was baked for. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FGuid PointSetId;

	/** The base capture the option's masks and deltas were made against. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString BaseCacheName;

	/** ISO 8601, UTC, as on disk. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString BakedAtUtc;
};

/** timing of a capture's manifest (M4 gap G39): how long its job step took, written when the step ended. bKnown false: not
    recorded (a capture from before M4, or from the script path), and the rest means nothing. Seconds of a part that did
    not run are 0; -1 is not recorded. */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyFolderTiming
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bKnown = false;

	/** The job's step, from the render's start to the end of its work on the folder (total_seconds). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	double TotalSeconds = -1.0;

	/** The warm-up before the first frame (start_seconds). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	double StartSeconds = -1.0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	double RenderSeconds = -1.0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	double LightingSeconds = -1.0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	double DepthSeconds = -1.0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	double SaveSeconds = -1.0;

	/** The images the timed render made. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 Images = 0;

	/** The render's resolution (px, before Downscale) and temporal samples: what the time per image depends on. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 Resolution = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 TemporalSamples = 0;
};

/**
 * One folder of a working folder (or one folder anywhere, InspectCaptureFolder). Item, the first rule that applies:
 *   manifest, model (cameras, images, points3D text or binary) and images folder present -> Done
 *   manifest from a newer build -> NotAvailable newer_version
 *   manifest that cannot be read -> Failed unreadable
 *   manifest, files missing -> Failed missing_images / missing_camera_data
 *   no manifest, a live pin -> InProgress capturing
 *   no manifest, mrq_capture.json says it failed -> Failed capture_failed
 *   no manifest, inside a working folder -> Failed incomplete
 *   no manifest, outside every working folder, mrq_capture.json (a capture of Harmony's own) -> NotAvailable capture_without_record
 *   no manifest, outside every working folder -> NotAvailable needs_manifest (with CheckDatasetFolder's errors as Messages)
 * A live "capturing" pin makes any folder InProgress (it is being written now).
 */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyCaptureFolderState
{
	GENERATED_BODY()

	/** Absolute folder. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString Folder;

	/** Folder name: how manifests, pins and the asset record name a capture. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString Name;

	/** The working folder it is in (absolute); empty for a folder outside every working folder. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString Root;

	/** When it was captured: created_utc; else the local created time converted (bCreatedApprox); else file times
	    (bCreatedApprox). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FDateTime CreatedUtc;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bCreatedApprox = false;

	/** The manifest file's time: what "newest" means everywhere (ListDatasetCaches, lookups, prune). MinValue without a
	    manifest. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FDateTime ManifestTimeUtc;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bHasManifest = false;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	EHarmonyCaptureSource Source = EHarmonyCaptureSource::Unknown;

	/** The capture job's id (every capture of one job has the same); empty before M1 and for script captures. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString JobId;

	/** base / option; empty for script captures and before M1. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString Role;

	/** An option capture's variant (the manifest's variant key); none otherwise. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName VariantSet;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName VariantOption;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName VariantBaseOption;

	/** What every variant set showed when it was captured (the fingerprint's variant_state). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TMap<FName, FName> VariantState;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString Map;

	/** The MRQ job name (<map>_Base, <map>_<set>_<option>, or a script's). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString Job;

	/** The splat asset the capture was for (long package name); empty when it recorded none. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString OutAsset;

	/** The rig's path in the editor's level, and its label; empty before M1. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString RigPath;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString RigLabel;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 NumImages = 0;

	/** Size of the training images (after Downscale). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 Width = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 Height = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 Downscale = 0;

	/** The folder's size on disk when its capture's job step ended (the manifest's size_bytes, M3 gap G27); -1 when not
	    recorded: a capture from before M3, or from the script path. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int64 SizeBytes = -1;

	/** How many splats a training from this capture starts with: its seed's point count (seed_points, G27, D38). A training
	    keeps the larger of this and the splat budget. -1 when not recorded. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 SeedPoints = -1;

	/** How long the capture took (the manifest's timing, M4 gap G39); bKnown false when not recorded. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyFolderTiming Timing;

	/** The manifest's shots_changed_at_start (M4 gap G48): the job placed the cameras again at its start and rendered another
	    count than the state had estimated. Both -1 when the manifest has none (the counts agreed, or a capture from before
	    M4). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 ShotsEstimatedAtStart = -1;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 ShotsRenderedAtStart = -1;

	/** cameras.txt and images.txt are there. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bHasColmap = false;

	/** The images folder is there (not looked into). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bHasImages = false;

	/** points3D.txt or points3D.bin is there. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bHasPoints = false;

	/** A depth channel (depth or depth_opaque) with files in it: what a fallback mesh is built from. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bHasDepth = false;

	/** A mask channel with files in it. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bHasMasks = false;

	/** From the manifest's outputs; for a capture without them, from its lighting_probe.json. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bHasLightingProbe = false;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bHasShadowProxy = false;

	/** What the capture was asked for (shadow_proxy.wanted, M3 gap G33): bShadowProxyWantedKnown is false for a capture
	    made before M3 (or by the library without a stand), and bShadowProxyWanted then means nothing. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bShadowProxyWantedKnown = false;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bShadowProxyWanted = false;

	/** A training from this capture takes the asset's shadow proxy off: it has a lighting probe and was asked for no shadow
	    (B5's CaptureImportRemovesShadowProxy rule). What the consequence dialog of a Retrain says (M3 design 1.4 E). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bImportRemovesShadowProxy = false;

	/** The capture's Floor Reflection setting: auto, always, never; empty when not known. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString FloorReflectionMode;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bFloorReflectionBaked = false;

	/** always, never, shiny, too_rough, no_ground, not_measured; none when not known. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName FloorReflectionReasonCode;

	/** What the capture was made from; empty (IsEmpty) when the manifest has no fingerprint (before M1): comparisons are
	    then skipped, never failed. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyCaptureFingerprint Fingerprint;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString RenderedPosesHash;

	/** An option capture's base capture (folder name in the same root): the manifest's, else harmony_variant.json's. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString BaseCacheName;

	/** A live pin of any editor holds the folder: no prune deletes it. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bPinned = false;

	/** "<host>/<pid> <reasons>" of that pin. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString PinnedBy;

	/** False for a folder no prune looks at (outside every working folder, or without a manifest and not a failed
	    capture): PruneFate then means nothing. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bHasPruneFate = false;

	/** What the next prune of its working folder does with it (HarmonyTrainingEditor::PlanDatasetPrune). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	EHarmonyPruneFate PruneFate = EHarmonyPruneFate::Protected;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName PruneReasonCode;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FHarmonyFolderTrainingEntry> TrainedAssets;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FHarmonyFolderBakeEntry> BakedAssets;

	/** The manifest's warnings. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FString> Warnings;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyItemState Item;

	/** What stops a folder outside every working folder from being set up for training (CheckDatasetFolder's errors,
	    Blocking, ItemKey folder.<name>). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FHarmonyStateMessage> Messages;
};

/** The captures of one job: by job_id; before M1, a base with the options whose harmony_variant.json names it. */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyCaptureJobGroup
{
	GENERATED_BODY()

	/** Empty for a group from before M1 (bLegacy). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString JobId;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString RigPath;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString Map;

	/** Long package name of the splat asset. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString Asset;

	/** Absolute folder of the base capture; empty when the group has none (its options name a base that is gone, or the
	    job reused a base it did not capture). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString BaseFolder;

	/** Absolute folders of the option captures, oldest first. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FString> OptionFolders;

	/** The earliest capture of the group. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FDateTime CreatedUtc;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bLegacy = false;
};

/** One variant option on the splat asset (from FHarmonyAssetRecord). */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonySplatRecordVariant
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName Set;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName Option;

	/** The set's base option. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName BaseOption;

	/** The splats the option was baked against (the asset's PointSetId when it is still valid). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FGuid PointSetId;

	/** The option's record (FHarmonyVariantProvenance); all empty: baked before change tracking. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString SourceCaptureName;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString BaseCaptureName;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString SourceJobId;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString BakedAtUtc;
};

/** One fallback tier on the splat asset (from FHarmonyAssetRecord). */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonySplatRecordFallbackTier
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName Tier;

	/** What its base mesh was built from; empty: built before change tracking. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString SourceCaptureName;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FGuid SourcePointSetId;
};

/**
 * What a splat asset records about itself (UHarmonyCaptureStateLibrary::GetSplatRecord), without loading it: the loaded
 * object when it is in memory, else the asset registry's tags of its package. bKnown false (the asset exists but its
 * record could not be read without loading it: a package saved before M1 that nothing has loaded in this session) means
 * "not known", never "no record".
 */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonySplatRecord
{
	GENERATED_BODY()

	/** Long package name asked about. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString AssetPath;

	/** The asset is in memory or the registry knows its package. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bExists = false;

	/** Read from the loaded object (else from registry tags). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bLoaded = false;

	/** The record below was read (from the object or from record tags). False with bExists: not known. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bKnown = false;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FGuid PointSetId;

	/** Splats in the asset (also when the record is not known: every Harmony package has this tag). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 NumSplats = 0;

	/** The training record and the lighting record (Provenance.Lighting). SourceKind empty: no training record. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonySplatProvenance Provenance;

	/** What the asset holds now, whatever the lighting record says. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bHasLightingProbe = false;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bHasShadowProxy = false;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bHasReflectionProxy = false;

	/** In the asset's order. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FHarmonySplatRecordVariant> Variants;

	/** Sorted by tier name. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FHarmonySplatRecordFallbackTier> FallbackTiers;
};

/** A variant option on the splat asset, as the Generate step sees it. */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyAssetVariant
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName Set;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName Option;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName BaseOption;

	/** The option's PointSetId is the asset's, or it has none (baked before the id existed), as the runtime's IsValidFor
	    rules: it still applies to the splats. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bValid = false;

	/** The rig's variant source still has it (design 5.4: bInSource; named so that Python does not read it as "source"). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bListedInSource = false;

	/** Bake Variants would bake it again. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bWillRebake = false;
};

/** One variant option's row (key variant.<set>.<option>, on Generate): Item, made of its capture and its bake, which are kept
    for Detail (keys variant.<set>.<option>.capture / .bake). */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyVariantState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName Set;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName Option;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName BaseOption;

	/** The newest capture of this option (absolute); empty when there is none. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString CaptureFolder;

	/** The splat asset has this option. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bOnAsset = false;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyItemState Capture;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyItemState Bake;

	/** The variant's one item (M2 gap G14): In progress (or queued) while its job captures or bakes it; Not available
	    "Needs a trained splat" while there is no splat; else the worse of its capture and its bake with that one's summary,
	    Not started "Not baked yet" before its first bake. Its Folder is the capture's, its AssetPath the bake's. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyItemState Item;

	/** M5 (design 2.3 item 2, D86): CaptureFolder was made against the current base capture and its poses, so Retrain and
	    re-bake and the row's Bake / Re-bake bake from it without rendering. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bCaptureReusable = false;
};

/** M5b (design 2.4): the saved training of the rig's asset, from its checkpoint slot's checkpoint.json only (no state, no
    image). bExists false: no slot, or one without a readable checkpoint.json. */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonySavedTrainingState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bExists = false;

	/** The slot (HarmonyTrainingEditor::GetTrainingCheckpointDir), absolute; empty without an asset. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString Dir;

	/** The step it stopped at, and the run's total ("Stopped at step 12,000 of 30,000"). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 Step = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 Steps = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 NumSplats = 0;

	/** The capture or folder it trains from (absolute), and whether it is still there (else resume_source_missing). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString SourceCache;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bSourceExists = false;

	/** The asset it saves to, the job that ran it, and the machine that wrote it. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString AssetPath;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString JobId;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString Host;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FDateTime SavedUtc = FDateTime::MinValue();

	/** The checkpoint's size on disk; 0 when not known. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int64 Bytes = 0;
};

/** One output of the Generate step. Key output.<kind>. */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyOutputState
{
	GENERATED_BODY()

	/** splat, lighting_probe, shadow_proxy, reflection_proxy, fallback. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName Kind;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyItemState Item;

	/** The capture (folder name) the output on the asset came from; empty when not known. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString SourceCapture;

	/** The variant options show this output too (the base's, not one of their own). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bSharedByVariants = false;

	/** reflection_proxy: the capture's Floor Reflection setting, whether it was baked, and why. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString ReflectionMode;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bReflectionBaked = false;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName ReflectionReasonCode;

	/** Nothing asks for it (the mesh fallback, M2 gap G7): never built, it reads Not available "Optional · not built yet"
	    and stays out of Generate's roll-up. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bOptional = false;
};

/** One box of the rig (key volume.<component name>, a child of the volumes group on Capture; M4 gap G37), from the rig's
    GetCaptureVolumes(): a camera area (include box) or a keep-out (exclude box). Plain data: the box is named by its
    component, never held. Location and Rotation are relative to the rig, as the rig's volume functions take them. */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyVolumeState
{
	GENERATED_BODY()

	/** volume.<component name>: stable when the box is switched between camera area and keep-out. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName Key;

	/** The box component's name, unique within the rig. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName ComponentName;

	/** Its row's name, as the state's sentences name it: "Camera area 1" ... then "Keep-out 1" ..., numbered from 1 within
	    each kind in the order of Volumes (M4 design 1.4 F, D49). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FText Name;

	/** A keep-out (in ExcludeBounds); false: a camera area (in IncludeBounds). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bExclude = false;

	/** Its index within its own array (IncludeBounds or ExcludeBounds). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 Index = 0;

	/** Full size in cm (twice the extent, times the component's scale). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FVector Size = FVector::ZeroVector;

	/** Relative to the rig (the box's BoundsLocation). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FVector Location = FVector::ZeroVector;

	/** Relative to the rig (the box's RelativeRotation). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FRotator Rotation = FRotator::ZeroRotator;

	/** Lined up with the world's axes; false: turned, which a summary says. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bAxisAligned = true;

	/** A camera area's camera positions and images, as the rig's GetCaptureVolumes() counts them: 0 for a keep-out; -1 when
	    not known (cameras placed by a build that did not record which box placed them, until they are placed again). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 Positions = -1;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 Shots = -1;

	/** Its row: Summary and Details; Folder and AssetPath empty. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyItemState Item;
};

/** One actor the rig leaves out of the splat (key excluded.<actor path>, a child of the exclusions group on Capture; M4 gap
    G37), from the rig's GetExcludedActors(): added by hand (its ExcludedActors list), tagged with its ExcludeActorTag, or
    both. Plain data: the actor is named by its path, never held. */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyExcludedActorState
{
	GENERATED_BODY()

	/** excluded.<actor path>. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName Key;

	/** The actor's label in the level. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString Label;

	/** The actor's full path name (GetPathName()): unique across the persistent level and its sublevels. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString Path;

	/** In the rig's ExcludedActors list (added by hand). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bListed = false;

	/** Carries the rig's ExcludeActorTag. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bTagged = false;

	/** Its row: Summary and Details; Folder and AssetPath empty. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyItemState Item;
};

/** What an action would make. Seconds (M4 gap G39, design 2.7): CaptureOnly's time from this rig's own timed captures,
    else the project constant (HarmonyTrainingEditor::EstimateCaptureSeconds); -1 for every other kind (the kinds that train
    have no time until M5a, D53) and when nothing is captured. DiskBytes (M3 gap G27): the working folder space
    its captures take, its frames x the bytes per frame of this rig's newest capture at the same resolution with a
    recorded size, else of UHarmonyTrainingSettings::EstimatedCaptureBytesPerPixel; -1 for an action that renders nothing
    (Retrain, a rig without shots) or when neither is known. */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyActionEstimate
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	EHarmonyCaptureJobKind Kind = EHarmonyCaptureJobKind::None;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 NumCaptures = 0;

	/** Captures x the rig's shots. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 NumFrames = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	double Seconds = -1.0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int64 DiskBytes = -1;
};

/** A capture rig's state (FHarmonyCaptureState::Rig, only with a rig). */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyRigState
{
	GENERATED_BODY()

	// ---- identity ----

	/** The rig's path in the editor's level: what its captures record as rig.path. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString RigPath;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString RigLabel;

	/** Short name of the rig's map, as manifests have it. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString MapName;

	/** The folder its jobs capture into (its working directory, resolved). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString WorkingDirectory;

	/** Long package name of the splat asset its jobs write. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString OutputAsset;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bOutputAssetExists = false;

	/** The asset's file is missing or not read-only. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bOutputAssetWritable = false;

	/** GetCaptureFingerprint() now. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyCaptureFingerprint CurrentFingerprint;

	/** CountShots() now. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 NumShots = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 NumRigsInLevel = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonySplatRecord Splat;

	/** The current base capture (absolute); empty when there is none. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString BaseCaptureFolder;

	// ---- items ----

	/** setup.rig */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyItemState SetupRig;

	/** setup.output_asset */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyItemState SetupOutputAsset;

	/** setup.working_folder */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyItemState SetupWorkingFolder;

	/** capture.base */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyItemState BaseCapture;

	/** splat (the record is Splat) */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyItemState SplatItem;

	/** What Bake Variants would do with each set of the rig's variant source. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FHarmonyVariantSetPlan> VariantPlan;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FHarmonyAssetVariant> AssetVariants;

	/** Every option of the plan and of the asset, once. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FHarmonyVariantState> Variants;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FHarmonyOutputState> Outputs;

	/** The group row of the variants (key variants, M2 gap G5): the roll-up of every variant's Item, summarised as the count
	    of the worst status and the reason they share ("3 out of date · camera layout changed", "2 out of date · reasons
	    differ", "3 done"). Not available "No variants to bake" when there are none. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyItemState VariantsGroup;

	/** The group row of the lighting outputs (key outputs.lighting: the lighting probe, the shadow proxy, the reflection
	    proxy), summarised the same way ("3 done · from the splat's capture", "3 not available · needs a trained splat"). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyItemState LightingOutputsGroup;

	/** The rig's boxes (M4 gap G37): camera areas in IncludeBounds order, then keep-outs in ExcludeBounds order. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FHarmonyVolumeState> Volumes;

	/** The group row of the boxes (key volumes, on Capture): "2 camera areas · 1 keep-out · 8,194 images". A row without a
	    chip: its status does not roll up into Capture. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyItemState VolumesGroup;

	/** The actors the rig leaves out of the splat (M4 gap G37), in GetExcludedActors() order. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FHarmonyExcludedActorState> ExcludedActors;

	/** The group row of the excluded actors (key exclusions, on Capture): "2 added · 1 tagged HarmonyExclude". A row without
	    a chip: its status does not roll up into Capture. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyItemState ExclusionsGroup;

	/** One per job kind. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FHarmonyActionEstimate> Estimates;

	// ---- M5 (design 1.3, 1.4, 2.1, 2.3, 2.4): declared in stage 5J2a, filled in 5J2b ----

	/** The rig's Train from folder (UHarmonyCaptureJobSubsystem::ResolveTrainingSource: absolute, normalised); empty: the
	    splat trains from this rig's own capture. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString TrainingSource;

	/** TrainingSource is set: Train / Retrain use the folder, which gives the splat only (no variants, no lighting outputs). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bSourceExternal = false;

	/** The folder can be trained from (a readable manifest, or CheckDatasetFolder passes); false without one. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bSourceUsable = false;

	/** Why it can't be (CheckDatasetFolder's first code: folder_missing, no_model, binary_model, ...); none when usable. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName SourceProblemCode;

	/** The folder's images ("Will train from a folder · 812 images"), their size after the downscale, and the downscale;
	    -1 / 0 when not known. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 SourceNumImages = -1;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 SourceImageWidth = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 SourceImageHeight = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 SourceDownscale = 1;

	/** splat.source: where the splat trains from, for the Splat row's Detail (Summary, Details; Folder for Show in Explorer). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyItemState TrainingSourceItem;

	/** M5b: the saved training of the output asset (Resume, Start over). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonySavedTrainingState SavedTraining;

	/** What a base training (Retrain and re-bake) does with the asset's variants: options that bake from an earlier capture,
	    options captured again ("2 reuse their captures; 1 is captured again"), and the variants it can't bake again
	    (variants_would_be_lost, Remove from splat). From CheckStartOnIndex's plan; 0 and empty when nothing is planned. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 NumRebakeReused = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 NumRebakeRendered = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FHarmonyVariantKey> LostVariants;
};

/** One of the job's actions (one per job kind) as it stands now. */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyActionState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	EHarmonyCaptureJobKind Kind = EHarmonyCaptureJobKind::None;

	/** CheckStart found nothing Blocking. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bCanRun = false;

	/** The button's text (Capture / Re-capture, ...). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FText Label;

	/** The first Blocking message's code; none when it can run. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName BlockingCode;

	/** What to do so it can run: the Fix sentence of the message named by BlockingCode ("Check out SPL_Showroom first"),
	    the disabled button's tooltip (M2 gap G4). Empty when it can run. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FText Reason;

	/** What the job itself would answer (CheckStart's return value: the existing refusal text). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString RefusalText;

	/** The action asks before it starts (every job does: a job is long). M2 gap G8; false without a rig. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bNeedsConfirm = false;

	/** The consequence dialog's question ("Retrain the splat?"). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FText ConfirmTitle;

	/** Its paragraphs, built from the state: what the action does; what it replaces, removes or leaves out of date; the
	    lock and the cost. A paragraph with nothing to say is left out. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FText> ConfirmBody;

	/** The confirm button, which repeats the action (the action's Label). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FText ConfirmLabel;
};

/** One of the three steps (Setup, Capture, Generate) as a row. */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyStepState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	EHarmonyStep Step = EHarmonyStep::Setup;

	/** RollUpStatus of the step's items, with the code, summary and details of its most urgent item. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyItemState Rolled;

	/** The step's one line (M2 design 1.6 A, gap G1): what is wrong first when the step is Out of date or Failed ("Camera
	    layout changed since this capture"), else its main item and how far the rest is ("Splat trained · 3 variants not
	    baked"), or what runs ("Training the splat"). Composed from the items, so it may differ from Rolled.Summary. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FText Summary;

	/** The items of the step (see the key list at the top of this file). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FName> ItemKeys;

	/** The action the step's main button runs; None for Setup. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	EHarmonyCaptureJobKind PrimaryAction = EHarmonyCaptureJobKind::None;
};

/** Everything InspectCaptureState found. */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyCaptureState
{
	GENERATED_BODY()

	/** The working folder inspected (absolute). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FString WorkingDirectory;

	/** The folders listed: WorkingDirectory, and with a rig the project's Dataset Cache Root when it is another folder. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FString> Roots;

	/** Every capture folder of the roots, newest first. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FHarmonyCaptureFolderState> Folders;

	/** The folders by job, newest first. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FHarmonyCaptureJobGroup> Jobs;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bHasRig = false;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyRigState Rig;

	/** Setup, Capture, Generate. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FHarmonyStepState> Steps;

	/** One per job kind (CaptureOnly, CaptureAndTrain, BakeVariants, RetrainFromLastCapture, CaptureTrainAndBake); find one by
	    its Kind, never by its index. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FHarmonyActionState> Actions;

	/** Each message once (a Blocking one with every action it refuses in Blocks), most important first: Blocking in the
	    order CheckStart gives them, then those that affect the result, then the informational ones (M2 gap G4). Without a
	    rig: the job's refusal no_rig (and anything that refuses every rig), blocking every action (gap G12). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FHarmonyStateMessage> Messages;

	/** The capture job now, or as its last job ended. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyCaptureJobStatus Job;

	/** Job is (or was) a job of this rig. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bJobIsThisRig = false;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FDateTime InspectedAtUtc;
};

/** What runs now, read cheaply between inspections (UHarmonyCaptureStateLibrary::GetLiveProgress, M2 gap G19). */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyLiveProgress
{
	GENERATED_BODY()

	/** A capture job of the rig runs (any job without a rig), or a training of its output asset. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bRunning = false;

	/** The item that runs (capture.base, splat, variant.<set>.<option>); none between two steps of a job. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName ItemKey;

	/** That item as the full state's live overlay shows it: In progress or Paused, its code, Progress and ProgressText. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FHarmonyItemState Item;

	/** The step it is on. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	EHarmonyStep Step = EHarmonyStep::Setup;

	/** The job's kind; None for a training on its own. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	EHarmonyCaptureJobKind JobKind = EHarmonyCaptureJobKind::None;

	/** When what runs started, as the step summaries say it: the training's start while the item is the training's (splat,
	    also during a job's Training phase), else the job's; MinValue when nothing runs or the start is not known. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FDateTime StartedUtc = FDateTime::MinValue();

	// ---- M5 (design 1.2, 2.6): what the progress card's buttons and lines depend on; declared in 5J2a, filled in 5J2b ----

	/** The training (base or a variant's run) is paused: the card's Resume. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bPaused = false;

	/** A checkpoint is being written (Pausing or Cancelling · saving progress): Pause and Stop and keep disabled. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bSavingProgress = false;

	/** Cancel was asked and the run is still ending: Cancel disabled. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bCancelling = false;

	/** The trained splat is being saved to the asset: Cancel disabled. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bSavingAsset = false;

	/** What trains is a variant option's run of a bake (M5b), not the base: a bake card (no Stop and keep). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	bool bVariantRun = false;

	/** The step of the last checkpoint this run wrote; -1 when none. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	int32 LastCheckpointStep = -1;
};

UCLASS()
class HARMONYTRAININGEDITOR_API UHarmonyCaptureStateLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Where everything stands in a working folder. WorkingDirectory empty: the rig's (resolved) when a rig is given, else
	 * the project's Dataset Cache Root; otherwise the folder named (relative: under the project). Lists every capture
	 * folder there and, with a rig, in the project's root too when that is another folder (captures from before the rig
	 * had its own); with a rig it also judges the rig, its asset, its variants and outputs, and the four actions. Loads no
	 * asset and no image. Game thread.
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture State")
	static FHarmonyCaptureState InspectCaptureState(const FString& WorkingDirectory, AHarmonyCaptureRig* Rig = nullptr);

	/** One folder, inside a working folder or anywhere else (an external dataset, or one to be set up as one). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture State")
	static FHarmonyCaptureFolderState InspectCaptureFolder(const FString& Folder);

	/** What a splat asset records, from the loaded object when it is in memory, else from its registry tags. Never loads
	    it. AssetPath: a long package name or an object path. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture State")
	static FHarmonySplatRecord GetSplatRecord(const FString& AssetPath);

	/** The state a group of items shows: Failed > OutOfDate > InProgress > Paused > NotStarted > Done. NotAvailable items
	    are left out; only NotAvailable (or nothing) gives NotAvailable. */
	UFUNCTION(BlueprintPure, Category = "Harmony|Capture State")
	static EHarmonyItemStatus RollUpStatus(const TArray<EHarmonyItemStatus>& Items);

	/** What the next prune of a working folder (empty: the project's Dataset Cache Root) would do with each folder, with
	    the project's MaxCachedDatasets. Deletes nothing. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture State")
	static TArray<FHarmonyPruneDecision> PlanPrune(const FString& WorkingDirectory);

	/** The rig's Working Directory as typed (empty: the project's Dataset Cache Root). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture State")
	static FString GetRigWorkingDirectory(const AHarmonyCaptureRig* Rig);

	/** Sets the rig's Working Directory as the Details panel would: one undoable transaction, the rig marked modified. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture State")
	static void SetRigWorkingDirectory(AHarmonyCaptureRig* Rig, const FString& Directory);

	/** The item an item key names in State (setup.rig, capture.base, splat, variant.<set>.<option> and its .capture / .bake,
	    output.<kind>, the groups variants, outputs.lighting, volumes and exclusions, and M4's volume.<component name> and
	    excluded.<actor path>, matched whole). False when State has no such item. */
	UFUNCTION(BlueprintPure, Category = "Harmony|Capture State")
	static bool FindStateItem(const FHarmonyCaptureState& State, FName ItemKey, FHarmonyItemState& OutItem);

	/** The box a volume message is about (M4 design 1.4 C: no_shots' keep-out or camera area, volume_no_positions' box): its
	    item key volume.<component name>, which the state puts in the message's Details; none for any other message. What
	    the fix select_volume selects. */
	UFUNCTION(BlueprintPure, Category = "Harmony|Capture State")
	static FName GetMessageVolumeKey(const FHarmonyStateMessage& Message);

	/** A time as the state writes it (M4 design 1.4 D): the short form of the card and Detail ("1 min" up to 90 s, minutes up
	    to 59, then "1 h 15 min" rounded to 5 minutes), or with bSpelledOut the sentence form of the empty state and the
	    dialog ("40 minutes", "1 hour 15 minutes"). Empty for a negative time (not known). */
	UFUNCTION(BlueprintPure, Category = "Harmony|Capture State")
	static FText FormatDuration(double Seconds, bool bSpelledOut);

	/** What runs now for Rig (null: any capture job), from the job and training subsystems only: no disk, no asset, no
	    variant source. The same item, code and sentences as the live overlay of InspectCaptureState, so a panel can move
	    its bar between inspections (M2 gap G19). Game thread. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Capture State")
	static FHarmonyLiveProgress GetLiveProgress(AHarmonyCaptureRig* Rig);
};
