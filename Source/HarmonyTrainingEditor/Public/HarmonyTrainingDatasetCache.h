// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "HarmonyTrainingDatasetCache.generated.h"

class FJsonObject;
struct FHarmonyTrainingDataset;

/** What a prune does with one folder of a working folder (HarmonyTrainingEditor::PlanDatasetPrune). */
UENUM(BlueprintType)
enum class EHarmonyPruneFate : uint8
{
	/** Never deleted, whatever the limit: something depends on it, or it is not a capture. ReasonCode says which rule. */
	Protected,
	/** A superseded capture, among the newest MaxCachedDatasets of them. */
	KeptByLimit,
	/** Deleted by the next prune of this folder. */
	Delete
};

/**
 * One folder of a prune plan. ReasonCode:
 * - Protected: unreadable (the manifest cannot be read, or is from a newer build), not_a_capture (an external folder, or a
 *   manifest without job and job_id), pinned, keep (the capture that asked for the prune), newest (the newest capture of its
 *   rig, job name and asset), training_source (the capture an asset was last trained from), same_job (made by the same job
 *   as a protected capture), base_of_option (the base capture of a protected option capture), nested_data (a folder the
 *   prune would delete that holds data that is not its own: FindNestedDatasetData).
 * - KeptByLimit: within_limit, or no_limit when MaxCachedDatasets is 0.
 * - Delete: over_limit, or failed_capture (no manifest, mrq_capture.json reports "success": false).
 */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyPruneDecision
{
	GENERATED_BODY()

	/** Absolute folder. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Dataset Cache")
	FString Dir;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Dataset Cache")
	EHarmonyPruneFate Fate = EHarmonyPruneFate::Protected;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Dataset Cache")
	FName ReasonCode;
};

/**
 * HarmonyTraining Phase 6: the on-disk dataset cache of a capture.
 *
 * Layout of one cache folder (exactly what LoadColmapDataset / TrainSplat read, plus a manifest):
 *   <dir>/harmony_dataset.json     manifest (FHarmonyDatasetCacheManifest; its presence marks a cache folder)
 *   <dir>/sparse/0/cameras.txt     COLMAP text model of the capture (Rotor's layout, sampler points with POINTS2D)
 *   <dir>/sparse/0/images.txt
 *   <dir>/sparse/0/points3D.txt    the sampler's init points (Init "colmap" rebuilds the session's exact init)
 *   <dir>/images_<ds>/frame_*.png  the training images (8-bit, the downscaled pixels the capture trained on)
 *   <dir>/mrq_capture.json         the capture summary (as before)
 * Later phases add channels next to images_<ds> (masks, normals, depth) and list them in the manifest.
 *
 * A root (the project's Dataset Cache Root, or a capture rig's working directory) holds such folders side by side, plus
 * Harmony's own dot-folders, which every scan skips: .harmony_pins (who is using which folder, see PinDatasetCache) and
 * .harmony_work (a job's variant work files, see MakeVariantWorkDir).
 */
namespace HarmonyTrainingEditor
{
	constexpr int32 DatasetCacheVersion = 1;
	extern HARMONYTRAININGEDITOR_API const TCHAR* const DatasetCacheManifestName;   // "harmony_dataset.json"
	extern HARMONYTRAININGEDITOR_API const TCHAR* const DatasetCachePinsFolderName; // ".harmony_pins"
	extern HARMONYTRAININGEDITOR_API const TCHAR* const DatasetCacheWorkFolderName; // ".harmony_work"
	/** M5 (design 2.4, D98): a root's folder of saved trainings, one slot per asset (GetTrainingCheckpointDir). Not a
	    capture: ListDatasetCaches, the prune and the capture index never list it, and a prune never deletes it. */
	extern HARMONYTRAININGEDITOR_API const TCHAR* const CheckpointsFolderName;      // "Checkpoints"

	/** True for the folders of a root that are Harmony's own and never captures: dot-folders (.harmony_pins,
	    .harmony_work) and Checkpoints. Name is a folder name, not a path; compared without case. */
	HARMONYTRAININGEDITOR_API bool IsHarmonyRootFolderName(const FString& Name);

	/** M5 (design 2.4, D98): the one checkpoint slot of an asset in a root: <CacheRoot resolved>/Checkpoints/<SPL name>_<8
	    hex digits of the package name, lower case, CRC32>. AssetPackage may carry ".Object" (ignored). "" for an empty
	    asset. Nothing is created. */
	HARMONYTRAININGEDITOR_API FString GetTrainingCheckpointDir(const FString& CacheRoot, const FString& AssetPackage);

	/** training["<asset package>"] of a manifest: one successful training of that asset from this capture. */
	struct HARMONYTRAININGEDITOR_API FHarmonyManifestTrainingEntry
	{
		FString AssetPackage;        // the key (long package name)
		FString PointSetId;          // the asset's PointSetId after the training (32 hex digits)
		int32 StepsRequested = 0;
		int32 StepsDone = 0;
		int32 NumSplats = 0;
		double ValPsnrMean = -1.0;   // negative: not measured (the key is left out)
		FString TrainingHash;        // UHarmonyCaptureFingerprintLibrary::HashTrainingSettings of what was used
		FString TrainedUtc;          // ISO 8601, UTC
	};

	/** bake["<asset package>"] of an option capture's manifest: one successful bake of that option into that asset. */
	struct HARMONYTRAININGEDITOR_API FHarmonyManifestBakeEntry
	{
		FString AssetPackage;        // the key
		FString PointSetId;          // the asset's PointSetId the option was baked for
		FString BaseCacheName;       // folder name of the base capture its masks and deltas used
		FString BakedUtc;            // ISO 8601, UTC
	};

	/**
	 * Editor mode M4 (gap G39, design 2.7): how long a capture took, part by part, as the capture job recorded it when the
	 * capture's step ended (the manifest's "timing"). Seconds of a part that did not run are 0; -1 is "not recorded".
	 * The parts are those of the MRQ output (EHarmonyCapturePart): Starting (the render's start and warm-up), Rendering
	 * (first frame to the dataset built: the frames received, then converted and written), Lighting (the lighting probe),
	 * MeasuringDepth (the depth replay, translucency included) and Saving (the seed and the manifest).
	 */
	struct HARMONYTRAININGEDITOR_API FHarmonyCaptureTiming
	{
		double StartSeconds = -1.0;      // "start_seconds"
		double RenderSeconds = -1.0;     // "render_seconds"
		double LightingSeconds = -1.0;   // "lighting_seconds"
		double DepthSeconds = -1.0;      // "depth_seconds"
		double SaveSeconds = -1.0;       // "save_seconds"
		double TotalSeconds = -1.0;      // "total_seconds": the job's step, from the render's start to the end of AfterRender
		int32 Images = 0;                // "images"
		int32 Resolution = 0;            // "resolution": the render's square size (the rig's Capture.Resolution)
		int32 TemporalSamples = 0;       // "temporal_samples"

		/** A total and an image count: what the time estimate needs (EstimateCaptureSeconds). */
		bool IsKnown() const { return TotalSeconds > 0.0 && Images > 0; }

		/** The JSON object of the manifest's "timing" (condensed). */
		FString ToJson() const;
		/** False (Out left as not recorded) for anything that isn't an object with a positive total and image count. */
		static bool FromJsonObject(const TSharedPtr<FJsonObject>& Object, FHarmonyCaptureTiming& Out);
	};

	struct HARMONYTRAININGEDITOR_API FHarmonyDatasetCacheManifest
	{
		int32 Version = DatasetCacheVersion;
		FString Name;               // folder name
		FString Created;            // ISO 8601, local time
		FString Map;                // capture world (PIE prefix removed)
		FString Job;                // MRQ job name
		FString OutAsset;           // the capture's OutAsset (long package name; "" when none, or written before it was recorded)
		int32 NumImages = 0;
		int32 Downscale = 2;
		int32 EvalInterval = 8;
		int32 Width = 0;            // dataset (downscaled) size of the first image
		int32 Height = 0;
		double SceneScale = 0.0;
		FString InitMode;           // sampler / depth_seed / none ("": the key is left out, with num_points; external folders)
		int32 NumPoints = 0;        // points3D rows (sampler / depth seeds)
		FString SparseRel = TEXT("sparse/0");
		FString ImagesRel;          // images_<ds> (images for downscale 1)
		TMap<FString, FString> Channels;   // name -> relative folder ("mask" -> "masks_2", Phase 7)
		FString TrainOptionsJson;          // Phase 7: options the capture implies (cull_radius, cull_boxes); merged under the request's

		// ---- Editor mode M1: what the capture was made from, and what was made from it. Every key below is optional on
		//      disk: it is written only when its member is set, and a missing key reads as empty, which means "not known"
		//      (a capture from before M1, or a script capture), never a value. ----

		FString Source;             // "source": "capture" (the MRQ output) / "external" (CreateDatasetManifest); "" before M1
		FString CreatedUtc;         // "created_utc": ISO 8601, UTC (Created stays local time, for older readers)
		FString JobId;              // "job_id": the capture job's id (GUID digits); every capture of one job has the same
		FString Role;               // "role": "base" / "option"; "" for a script capture
		FString VariantSet;         // "variant": {set, option, base_option}; option captures only
		FString VariantOption;
		FString VariantBaseOption;
		FString BaseCacheName;      // "base_cache_name": an option capture's base capture, a folder name in the same root
		FString RigPath;            // "rig": {path, label, how}; path = the rig's editor path (no PIE prefix)
		FString RigLabel;
		FString RigHow;             // how the MRQ output found the rig: explicit / explicit_fixup / view_target / first_rig
		FString FingerprintJson;    // "fingerprint": UHarmonyCaptureFingerprintLibrary::CaptureFingerprintToJson, as an object
		FString RenderedPosesHash;  // "rendered_poses_hash": hash of the poses that were rendered
		FString CaptureSettingsJson;   // "capture_settings": {resolution, temporal_samples, training_steps, training_options}
		FString OutputsJson;           // "outputs": {lighting_probe, shadow_proxy, floor_reflection}
		FString TranslucentMeshesJson; // "translucent_meshes": 7 Dec 2026, transparent-mesh mode: what the capture hid
		                               // (HarmonyTranslucentMeshes::MakeRecordJson); absent: the mode was off (or before it)
		FString TrainingIndexJson;     // "training": {"<asset package>": {...}}; use Get / SetTrainingEntry
		FString BakeIndexJson;         // "bake": {"<asset package>": {...}}; use Get / SetBakeEntry
		TArray<FString> Warnings;      // "warnings"

		// ---- Editor mode M3 (gap G27): written by the capture job when a capture's step ends (RecordCaptureSizeAndSeed).
		//      -1 = not recorded (a capture from before M3, or from the script path): the key is left out. ----

		int64 SizeBytes = -1;          // "size_bytes": the folder's size on disk when its step ended
		int32 SeedPoints = -1;         // "seed_points": the splats a training from this capture starts with (the seed's points)

		// ---- Editor mode M4: written by the capture job when a capture's step ends (RecordCaptureStepFacts). Absent = not
		//      recorded (a capture from before M4, or from the script path). ----

		FHarmonyCaptureTiming Timing;  // "timing" (gap G39); written only when Timing.IsKnown()
		/** "shots_changed_at_start": {estimated, rendered} (gap G48): the job's own regenerate at its start gave another shot
		    count (Rendered) than the rig's markers did before it (Estimated, what the panel showed). Both -1, or equal: the key
		    is left out. */
		int32 ShotsEstimatedAtStart = -1;
		int32 ShotsRenderedAtStart = -1;

		/** shots_changed_at_start is recorded. */
		bool HasShotsChangedAtStart() const { return ShotsEstimatedAtStart >= 0 && ShotsRenderedAtStart >= 0 && ShotsEstimatedAtStart != ShotsRenderedAtStart; }

		/** The whole object FromJson parsed. ToJson starts from a copy of it and replaces only the keys above, so a key
		    written by a newer build survives a rewrite by this one. Null for a manifest made in memory. */
		TSharedPtr<FJsonObject> Extra;

		FString ToJson() const;
		static bool FromJson(const FString& Json, FHarmonyDatasetCacheManifest& Out, FString& OutError);

		/** source == "external": a folder Harmony did not capture. */
		bool IsExternal() const;
		/** What a prune may count and delete: not external, and made by a job or an MRQ capture (job or job_id set). */
		bool IsCapture() const;

		TArray<FHarmonyManifestTrainingEntry> GetTrainingEntries() const;
		/** Adds or replaces training[Entry.AssetPackage] (the package name is compared without case). */
		void SetTrainingEntry(const FHarmonyManifestTrainingEntry& Entry);
		TArray<FHarmonyManifestBakeEntry> GetBakeEntries() const;
		void SetBakeEntry(const FHarmonyManifestBakeEntry& Entry);
	};

	/** Who holds a dataset cache folder (PinDatasetCache). */
	struct HARMONYTRAININGEDITOR_API FHarmonyPinInfo
	{
		FString Folder;             // folder name
		FString Host;
		uint32 Pid = 0;
		FString Exe;
		FString ProcessCreatedUtc;  // ISO 8601, UTC
		FString PinnedUtc;          // ISO 8601, UTC
		FString Reason;             // capturing / job <id> / training (several: comma separated)
		bool bThisProcess = false;
	};

	/** "/Game/X/SPL_A.SPL_A" or " /Game/X/SPL_A " -> "/Game/X/SPL_A": how the job, the lookups and the prune name an asset. */
	HARMONYTRAININGEDITOR_API FString AssetPackageName(const FString& In);

	/** Root as an absolute, normalised folder. Empty: the project's Dataset Cache Root. Relative: under the project folder.
	    Root is taken as given: bIgnoreRigWorkingDirectories is applied where a rig's working directory becomes a root
	    (UHarmonyTrainingSettings::ResolveDatasetCacheRoot), not here. */
	HARMONYTRAININGEDITOR_API FString NormalizeDatasetCacheRoot(const FString& Root);

	/** NormalizeDatasetCacheRoot in lower case: compare roots with this, never as written. */
	HARMONYTRAININGEDITOR_API FString RootKey(const FString& Root);

	/** Absolute folder for a new cache, created and so claimed for the caller: <root>/<Prefix>_<yyyymmdd_hhmmss>, with _2,
	    _3, ... while another capture (of this or any other editor) has the name (Prefix sanitised). The root is
	    UHarmonyTrainingSettings::ResolveDatasetCacheRoot(Root): empty, or bIgnoreRigWorkingDirectories set, means the
	    project's. If the folder cannot be created the name is still returned, and the capture's own create reports it. */
	HARMONYTRAININGEDITOR_API FString MakeDatasetCacheDir(const FString& Prefix, const FString& Root = FString());

	/** Writes <Dir>/harmony_dataset.json through a temporary file and one rename: a reader never sees half a manifest, and
	    on failure the manifest that was there is kept. */
	HARMONYTRAININGEDITOR_API bool WriteDatasetCacheManifest(const FString& Dir, const FHarmonyDatasetCacheManifest& Manifest, FString& OutError);

	/** Reads <Dir>/harmony_dataset.json alone (no check of the folder's files). */
	HARMONYTRAININGEDITOR_API bool ReadDatasetCacheManifest(const FString& Dir, FHarmonyDatasetCacheManifest& Out, FString& OutError);

	/** Read, Patch, write back (as WriteDatasetCacheManifest), keeping the keys this build does not know and the file's
	    modification time: ListDatasetCaches orders by it, so recording a training must not make an old capture the newest.
	    A manifest that cannot be read is left alone. */
	HARMONYTRAININGEDITOR_API bool UpdateDatasetCacheManifest(const FString& Dir, TFunctionRef<void(FHarmonyDatasetCacheManifest&)> Patch, FString& OutError);

	/** Bytes of every file under Dir, in one walk; links to folders are not followed (as a prune deletes them). 0 for a
	    folder that doesn't exist. */
	HARMONYTRAININGEDITOR_API int64 MeasureDatasetFolderBytes(const FString& Dir);

	/** How many points the capture's seed holds, which is how many splats a training from it starts with (the trainer
	    allocates the larger of that and the splat budget, M3 design 2.1.3): the "# Number of points: N" header of
	    <sparse>/points3D.txt (the sampler and the depth seed both write it); without that header, the manifest's num_points
	    when it names an init mode; else -1 (not known). */
	HARMONYTRAININGEDITOR_API int32 ReadSeedPointCount(const FString& Dir, const FHarmonyDatasetCacheManifest& Manifest);

	/** M3 gap G27: what the capture job records when a capture's step ends: size_bytes (MeasureDatasetFolderBytes, the
	    manifest as it was before this write included) and seed_points (ReadSeedPointCount), through
	    UpdateDatasetCacheManifest, so the folder keeps its place among the newest. False (OutError) when the manifest
	    can't be read or written; nothing else is changed then. */
	HARMONYTRAININGEDITOR_API bool RecordCaptureSizeAndSeed(const FString& Dir, FString& OutError);

	/** Editor mode M4: everything the capture job records when a capture's step ends, in one manifest write (through
	    UpdateDatasetCacheManifest, so the folder keeps its place among the newest): M3's size_bytes and seed_points
	    (as RecordCaptureSizeAndSeed), the timing when Timing is given and known (gap G39), and shots_changed_at_start when
	    ShotsEstimated and ShotsRendered are both set and differ (gap G48; otherwise the key is left as it is). False
	    (OutError) when the manifest can't be read or written; nothing else is changed then. */
	HARMONYTRAININGEDITOR_API bool RecordCaptureStepFacts(const FString& Dir, const FHarmonyCaptureTiming* Timing, int32 ShotsEstimated, int32 ShotsRendered,
		FString& OutError);

	/** Reads and checks a cache folder (manifest, sparse dir with cameras / images text and points3D text or binary, images
	    folder). Dir may also be a cache name under Root (empty: the project setting root). OutDir = the absolute folder. */
	HARMONYTRAININGEDITOR_API bool ReadDatasetCache(const FString& DirOrName, FHarmonyDatasetCacheManifest& Out, FString& OutDir, FString& OutError,
		const FString& Root = FString());

	/** Cache folders under Root (empty: the project setting root): its subfolders holding a manifest, newest first
	    (manifest file time). Dot-folders are skipped. */
	HARMONYTRAININGEDITOR_API TArray<FString> ListDatasetCaches(const FString& Root = FString());

	/**
	 * What a prune of Root (empty: the project setting root) would do, without deleting anything. Keep: the capture that
	 * asks (never deleted). One entry per subfolder holding a manifest, newest first, then the folders of failed captures.
	 *
	 * Failed captures: a folder without a manifest whose mrq_capture.json reports "success": false is deleted, unless it
	 * is Keep or pinned. Folders with a manifest, in one pass:
	 *  A. protected: an unreadable manifest; an external folder or a manifest without job and job_id; pinned; Keep; the
	 *     newest capture of each (rig path, job name, output asset); per asset, the capture it was last trained from.
	 *  B. protected: every capture with the job id of a capture in A.
	 *  C. protected: the base capture of every option capture in A or B.
	 *  The rest, newest first: the first MaxCachedDatasets (project setting) are kept, the others deleted; 0 keeps all.
	 * B and C are not repeated: a base protected by C does not protect the other captures of its job.
	 * A folder (failed captures too) that would be deleted but holds data that is not its own (FindNestedDatasetData) is
	 * protected as nested_data instead: a delete takes the folder whole.
	 */
	HARMONYTRAININGEDITOR_API TArray<FHarmonyPruneDecision> PlanDatasetPrune(const FString& Root, const FString& Keep = FString());

	/** What in Dir is not part of the capture in Dir, the first one found: a harmony_dataset.json or mrq_capture.json in a
	    subfolder (another dataset or capture), or a .harmony_pins / .harmony_work folder at any level (a working folder, with
	    its captures and pins). Links are not followed (a prune deletes them as links). "" when there is none. */
	HARMONYTRAININGEDITOR_API FString FindNestedDatasetData(const FString& Dir);

	/** The nearest folder above Dir (bIncludeSelf: Dir itself first) that is a capture or dataset folder, one that holds
	    harmony_dataset.json or mrq_capture.json; "" when none. A prune deletes a capture folder with everything in it, so
	    CreateDatasetManifest and a capture job's start refuse a folder inside one. */
	HARMONYTRAININGEDITOR_API FString FindEnclosingDatasetFolder(const FString& Dir, bool bIncludeSelf);

	/** Deletes what PlanDatasetPrune(folder of Keep, Keep) marks Delete (a folder pinned since the plan is left), without
	    following links inside the folders. Returns the deleted folders. A folder that cannot be deleted whole (a file in
	    it is open in another program) is not in the list and keeps its manifest (a failed capture its mrq_capture.json),
	    whatever else of it is gone: it is still listed, and the next prune deletes the rest. */
	HARMONYTRAININGEDITOR_API TArray<FString> PruneDatasetCaches(const FString& Keep);

	/**
	 * Pinned cache folders are never pruned, by this editor or by any other on a build with pins: besides this process's
	 * own list, a pin is a small file <root>/.harmony_pins/<folder>.<host>.<pid>.json that names the process, and holds
	 * for as long as that process runs (48 hours for one on another computer). Nothing is written into the folder itself.
	 * A folder may be pinned for several reasons at once (a job and the training it started): bPinned false with a Reason
	 * releases that one, with an empty Reason all of this process's. A folder whose manifest says external gets no pin
	 * file (it is never pruned).
	 */
	HARMONYTRAININGEDITOR_API void PinDatasetCache(const FString& Dir, bool bPinned, const FString& Reason = FString());

	/** Pinned by this process, or by a pin file of a process that is still alive. Pin files of dead processes are deleted
	    as they are found. */
	HARMONYTRAININGEDITOR_API bool IsDatasetCachePinned(const FString& Dir, FHarmonyPinInfo* OutPin = nullptr);

	/** Every pinned folder of Root (empty: the project setting root), by lower-case folder name. One read of the pins
	    folder, for callers that ask about many folders (the prune plan, the state function). */
	HARMONYTRAININGEDITOR_API TMap<FString, FHarmonyPinInfo> ListDatasetCachePins(const FString& Root = FString());

	/** A new, empty folder for one run's variant work files, <Kind>_<yyyymmdd_hhmmss>_<pid>_<n>, never inside the space
	    where captures are listed: <root>/../Variants for the project setting root (CacheRoot empty, or that root), and
	    <root>/.harmony_work for any other root (a rig's working directory). The caller removes it when done. */
	HARMONYTRAININGEDITOR_API FString MakeVariantWorkDir(const TCHAR* Kind, const FString& CacheRoot = FString());

	/** Keys of Over on top of Under (both JSON objects; an empty side counts as {}). Invalid Over is returned as-is so the
	    trainer reports it. */
	HARMONYTRAININGEDITOR_API FString MergeJsonObjects(const FString& Under, const FString& Over);

	/** The options a cached dataset implies (its train_options, masks_dir, eval_interval) under RequestOptions. */
	HARMONYTRAININGEDITOR_API FString MakeCacheTrainingOptions(const FHarmonyDatasetCacheManifest& Manifest, const FString& Dir, const FString& RequestOptions);

	/** Exact comparison of two datasets (cameras field by field, train / val split, and every image both have loaded, byte
	    for byte). Returns "" when equal, else the first difference. */
	HARMONYTRAININGEDITOR_API FString CompareDatasets(const FHarmonyTrainingDataset& A, const FHarmonyTrainingDataset& B);
}
