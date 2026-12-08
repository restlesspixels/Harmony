// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "HarmonyCaptureFingerprint.h"        // FHarmonyCaptureFingerprint
#include "HarmonyCaptureRig.h"                  // EHarmonyFloorReflectionBake
#include "HarmonyTrainingEditorSubsystem.h"   // FHarmonyTrainingRequest
#include "MoviePipelineOutputBase.h"

#include "HarmonyTrainingMoviePipelineOutput.generated.h"

class ULevel;
class UMoviePipeline;
class UMoviePipelineExecutorJob;
class UWorld;
struct FMoviePipelineMergerOutputFrame;

namespace HarmonyTrainingEditor
{
	struct FMrqCaptureState;
	struct FMrqView;

	/** A capture manifest's rendered_poses_hash: "<schema>:<16 hex digits>" over the COLMAP text of the poses that were
	    rendered, that is every data line of cameras.txt and the pose line of every image in images.txt (comment lines and
	    the POINTS2D lines are left out, so the text in memory and the files the capture wrote give the same hash). Two
	    captures with the same hash were rendered from the same cameras. Empty when there is no pose. */
	HARMONYTRAININGEDITOR_API FString HashRenderedPoses(const TArray<FString>& CamerasTxt, const TArray<FString>& ImagesTxt);
}

/** How UHarmonyTrainingMoviePipelineOutput builds the training init (Python: unreal.HarmonyTrainingInitMode.SAMPLER, ...). */
UENUM(BlueprintType)
enum class EHarmonyTrainingInitMode : uint8
{
	/** RotorSplatRenderTools' COLMAP points3D sampler, ported (HarmonyTraining::FColmapPointSampler): the same points3D as
	    Rotor's COLMAP output of the same render, then TrainSplat's Init "colmap" (KNN scale etc.). */
	Sampler,
	/** HarmonyTraining::FDepthSeedAccumulator (P2 depth seeding, notes/phase4_depth.md). */
	DepthSeed,
	/** No init (train with TrainingInit = a state dir / PLY, or "colmap" with ColmapInitSparseDir). */
	None
};

/** Whether a capture writes its dataset to the on-disk cache (Python: unreal.HarmonyTrainingCacheMode.PROJECT_DEFAULT ...). */
UENUM(BlueprintType)
enum class EHarmonyTrainingCacheMode : uint8
{
	/** UHarmonyTrainingSettings::bCacheCaptureDatasets (Project Settings > Plugins > Harmony Training). */
	ProjectDefault,
	Always,
	Never
};

/**
 * Editor mode M4 (M2 gap G11, M4 gap G40, design 2.8): the part of a capture the Harmony output is working on, in the
 * order the output runs them. Python: unreal.HarmonyCapturePart.
 */
UENUM(BlueprintType)
enum class EHarmonyCapturePart : uint8
{
	/** No capture is rendering (or none of this output's). */
	None,
	/** The render is starting: Play In Editor, the engine and render warm-up, until the first frame arrives. */
	Starting,
	/** Frames arrive (Done of Total), then the last ones are converted and the dataset is built. */
	Rendering,
	/** The lighting probe, shadow proxy and floor reflection: one blocking capture, so a job's tick never sees it. */
	Lighting,
	/** Every pose is replayed for its depth (Done of Total, the translucency replay counted as a second pass). */
	MeasuringDepth,
	/** The starting splats, the manifest and the prune of older captures. */
	Saving
};

/** What the Harmony output is capturing now (UHarmonyTrainingMoviePipelineOutput::GetLiveCaptureProgress). */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyCaptureLiveProgress
{
	GENERATED_BODY()

	/** GetLastCaptureCount() + 1 while it runs: a job compares it with its own render's, so another render is never taken
	    for its own. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int64 CaptureSerial = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") EHarmonyCapturePart Part = EHarmonyCapturePart::None;
	/** Rendering: frames received; MeasuringDepth: images measured (the poses replayed over the depth pass and, when it
	    runs, the translucency pass, spread over the passes: HarmonyTrainingEditor::DepthImagesDone). 0 for the other parts. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 Done = 0;
	/** Rendering: the sequence's output frames (0 until the render says); MeasuringDepth: the capture's images (its views). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 Total = 0;
	/** Seconds since the part started. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") double PartSeconds = 0.0;
};

/** What the last finished UHarmonyTrainingMoviePipelineOutput produced (UHarmonyTrainingMoviePipelineOutput::GetLastCaptureResult). */
USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyTrainingCaptureResult
{
	GENERATED_BODY()

	/** The dataset was built (and, with depth seeding on, the init state dir written). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") bool bSuccess = false;
	/** "OK: ..." or "ERROR: ..." (also logged). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FString Message;

	/** Frames with a camera pose and a FinalImage; dataset images; train / val split. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 NumFrames = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 NumImages = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 NumTrain = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 NumVal = 0;
	/** Rendered (full) resolution and the dataset (downscaled) resolution of the first image. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 FullWidth = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 FullHeight = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 Width = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 Height = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 Downscale = 1;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 EvalInterval = 8;
	/** 28 Nov 2026: the memory the dataset's views take when the capture ends (compressed with bKeepViewsCompressed), and
	    what they would take uncompressed, in MiB. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") float ViewMemoryMiB = 0.0f;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") float ViewMemoryRawMiB = 0.0f;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") double SceneScale = 0.0;
	/** FHarmonyTrainingDataset::SparseDir (points3D of Init "colmap"); may be empty. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FString SparseDir;

	/** "sampler", "depth_seed" or "none". */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FString InitMode;
	/** The init (empty / 0 when off or failed): state dir, its points (sampler: <sparse>/points3D.txt; depth seed: the seeds),
	    point count. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FString InitStateDir;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FString SeedPointsTxt;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 NumSeeds = 0;
	/** Sampler: its COLMAP sparse dir (cameras / images with POINTS2D / points3D, as Rotor writes them) and the peak memory of
	    the per-frame colour summaries it held (MiB). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FString SamplerSparseDir;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") double SamplerColorMiB = 0.0;
	/** Sampler: frames whose colour arrived before their pose (kept at full resolution until finalize; normally 0). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 SamplerLateFrames = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 DepthViews = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 DepthCaptures = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 DepthUnsettled = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 ScaleClampRaised = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 ScaleClampLowered = 0;
	/** "views=.. tiles=.. ..." (FHarmonyTrainingDepthSeedStats::ToString) or the sampler's statistics. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FString SeedStats;

	/** Depth check against a reference points3D (VerifyPointsSparseDir): see the depth tool (HarmonyTrainingDepthCapture.h).
	    MatchRatio = match / (match + near + front); FrontRatio = front / (match + near + front). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int32 VerifyViews = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int64 VerifyInside = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int64 VerifyMatch = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int64 VerifyNear = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int64 VerifyFront = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int64 VerifyBehind = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") int64 VerifyNoDepth = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") double VerifyMatchRatio = 0.0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") double VerifyFrontRatio = 0.0;

	/** Debug COLMAP output (<dir>/sparse/0, <dir>/images, <dir>/images_<ds>); empty when off. With the dataset cache on
	    (and no DebugOutputDir) this is the cache folder. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FString DebugOutputDir;

	/** The dataset cache folder this capture wrote (harmony_dataset.json + COLMAP + PNGs); empty when off. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FString DatasetCacheDir;

	/** The dataset carries loss masks (excluded actors / capture radius); fraction of rendered pixels masked. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") bool bMasked = false;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") double MaskedFraction = 0.0;

	/** TrainSplat options the capture implies ({"cull_radius": m, "cull_boxes": [[...]]}), merged under the
	    training request's own keys by the hand-off, StartTrainingFromLastCapture, TrainLastCaptureBlocking and the cache. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FString CaptureTrainingOptionsJson;

	/** Seconds: waiting for the image tasks after the last frame, depth replay + accumulation, seeding + init write. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") double ImageWaitSeconds = 0.0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") double DepthSeconds = 0.0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") double SeedSeconds = 0.0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") double FinalizeSeconds = 0.0;

	/** Editor mode M4 (gap G39): seconds of each part of the capture (EHarmonyCapturePart), 0 for a part that did not run,
	    -1 when the output never set up (no part was timed). The capture job writes them into the manifest's timing. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") double StartPartSeconds = -1.0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") double RenderPartSeconds = -1.0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") double LightingPartSeconds = -1.0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") double DepthPartSeconds = -1.0;
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") double SavePartSeconds = -1.0;

	/** bStartTraining: "" (not requested), "pending" (waiting for PIE to end), "started", or the start error. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") FString TrainingStart;

	/** Dataset cache folders the prune after this capture deleted (superseded captures beyond the project's limit, and
	    failed captures); empty when nothing was deleted or the capture was not cached. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Training") TArray<FString> PrunedCaches;
};

/**
 * MRQ (legacy pipeline) output that turns a capture render into a HarmonyTraining dataset in memory, without the PNG /
 * COLMAP round trip.
 *
 *  1. Pose: at the centre temporal sample of every output frame (FWorldDelegates::OnWorldPostActorTick, because legacy
 *     MRQ never dispatches OnPostTick) the active cine camera of the player's view target is recorded: location (cm),
 *     UE right / up / forward, focal length, filmback. Same code and arithmetic as RotorSplatRenderTools'
 *     UColmapRenderMoviePipelineOutput::CaptureCameraState, ported (Harmony does not depend on Rotor).
 *  2. Pixels: the "FinalImage" pass is copied and converted on a worker task exactly like Rotor's CopyFinalImage
 *     (FImageCore::CopyImage to BGRA8 sRGB, alpha 255), then box-downscaled ((a+b+c+d+2)>>2 per channel, alpha 255) and
 *     stored as RGBA8 with R in the low byte. HasFinishedProcessing stays false until every task is done (critic 2.1).
 *  3. Dataset: frames are ordered and turned into COLMAP cameras exactly as Rotor's payload generator does (same
 *     frame conversion, quaternion, %.9g text); each FHarmonyTrainingCamera is built from that text's parsed values the
 *     way LoadColmapText does, then added with HarmonyTraining::AddDatasetImage. So the in-memory dataset is bit-identical
 *     to LoadColmapDataset(<Rotor sparse>, <images_N>) of the same render.
 *  4. Init (InitMode): every pose is replayed inside the MRQ (PIE) world with a transient SceneCapture2D (SCS_SceneDepth,
 *     R32F, Rotor's ReplayDepthCapture settings), time-sliced over HasFinishedProcessing calls.
 *     Sampler (default): all frames, in Rotor's order, feed HarmonyTraining::FColmapPointSampler (Rotor's points3D sampler,
 *     ported); each frame's colour was reduced to the sampler's candidate pixels when it was rendered
 *     (FColmapPointSampler::BuildColor), so no full-resolution image is kept. A worker task then selects the points, writes
 *     the COLMAP model (as Rotor) and builds TrainSplat's Init "colmap" from it into InitStateDir.
 *     DepthSeed: the seeded poses feed HarmonyTraining::FDepthSeedAccumulator; then FinalizeSeeds -> BuildInitFromSeeds ->
 *     WriteStateDir(InitStateDir) on a worker task.
 *  5. Optional debug output (DebugOutputDir): <dir>/sparse/0/{cameras,images,points3D}.txt (with the sampler: Rotor's
 *     model, POINTS2D included, plus <dir>/validation_report.txt), <dir>/images/<name>.png (the full-resolution PNG,
 *     byte-identical to Rotor's) and <dir>/images_<ds>/<name>.png.
 *  6. Hand-off: the dataset and the init are kept as the "last capture" (GetLastCaptureResult, StartTrainingFromLastCapture,
 *     TrainLastCaptureBlocking, ReleaseLastCapture: Python), and with bStartTraining they are handed to
 *     UHarmonyTrainingEditorSubsystem once PIE has ended.
 * One shot per job (frame names restart per shot). No mask support (Rotor's MaskType None).
 */
UCLASS(BlueprintType, meta = (DisplayName = "Harmony Training"))
class HARMONYTRAININGEDITOR_API UHarmonyTrainingMoviePipelineOutput : public UMoviePipelineOutputBase
{
	GENERATED_BODY()

public:
	UHarmonyTrainingMoviePipelineOutput();

	// ---- Dataset ----

	/** Training images are the render downscaled by this factor (1 or 2; 2 reproduces images_2 exactly). Intrinsics are
	    divided by it as LoadColmapText does. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dataset", meta = (ClampMin = 1, ClampMax = 2, UIMin = 1, UIMax = 2))
	int32 Downscale = 2;

	/** Train / val split of the name-sorted images: index k is val when k % EvalInterval == 0 (<= 0: no val). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dataset")
	int32 EvalInterval = 8;

	/** 28 Nov 2026: keep every view compressed in memory (lossless) during the capture and in the dataset it hands to
	    training, which unpacks the few views it is about to use. About 3 MB a view at 1024 x 1024 instead of 10.5 MB
	    (image, depth and background), so a capture of thousands of views fits. Off: every view stays uncompressed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dataset", AdvancedDisplay)
	bool bKeepViewsCompressed = true;

	/** Record the pose at the temporal sample nearest the shutter centre (Rotor's default); false: the first sample. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dataset", AdvancedDisplay)
	bool bCaptureCenterTemporalSample = true;

	/** FHarmonyTrainingDataset::SparseDir: the points3D Init "colmap" reads (e.g. a Rotor sparse/0 for A/B runs). Empty: with
	    InitMode Sampler the sampler's sparse dir (DebugOutputDir/sparse/0, else <InitStateDir>/sparse/0); with DepthSeed the
	    debug sparse dir when DebugOutputDir is set (its points3D.txt holds the depth seeds); else none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dataset", AdvancedDisplay)
	FString ColmapInitSparseDir;

	// ---- Init ----

	/** Sampler (default): replay depth per frame in the MRQ world, in Rotor's frame order, and run the ported Rotor COLMAP
	    sampler on it (same points3D as Rotor), then TrainSplat's Init "colmap" into InitStateDir. DepthSeed: P2's depth
	    seeding. None: no init. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Init")
	EHarmonyTrainingInitMode InitMode = EHarmonyTrainingInitMode::Sampler;

	/** Where the init state dir is written (TrainSplat / session Init). Empty: <Project>/Saved/HarmonyTraining/MRQ/<time>/init. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Init", meta = (EditCondition = "InitMode != EHarmonyTrainingInitMode::None"))
	FString InitStateDir;

	/** Game-thread time spent on depth captures (+ sampling) per finalize tick (the editor keeps ticking in between). At
	    least one pose per tick. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Init", AdvancedDisplay, meta = (ClampMin = 1.0, EditCondition = "InitMode != EHarmonyTrainingInitMode::None"))
	float DepthTimeSliceMs = 200.0f;

	// ---- Sampler (Rotor's COLMAP output settings, same defaults) ----

	/** Rotor UColmapRenderMoviePipelineOutput::TargetPoints (Rotor's default 500000). 16 Nov 2026: 1M by default - a 1M seed
	    scored 0.15 dB above 500k at the default cap_max 1M on the 1024 Showroom test (QUALITY_LOG "Seed count vs cap"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sampler", meta = (ClampMin = 1, EditCondition = "InitMode == EHarmonyTrainingInitMode::Sampler"))
	int32 SamplerTargetPoints = 1000000;

	/** Rotor TileSizePx (detail tiles; coverage tiles are 4x). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sampler", AdvancedDisplay, meta = (ClampMin = 1, EditCondition = "InitMode == EHarmonyTrainingInitMode::Sampler"))
	int32 SamplerTileSizePx = 16;

	/** Rotor MaxDepthMeters: depth at or beyond this is background (and the capture's MaxViewDistanceOverride). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sampler", meta = (ClampMin = 1.0, EditCondition = "InitMode == EHarmonyTrainingInitMode::Sampler"))
	double SamplerMaxDepthMeters = 10000.0;

	/** Actor class-name substrings (incl. super classes) hidden from the sampler's depth replay. Empty (default) = Rotor:
	    nothing hidden. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sampler", AdvancedDisplay, meta = (EditCondition = "InitMode == EHarmonyTrainingInitMode::Sampler"))
	TArray<FString> SamplerHideActorClasses;

	// ---- Depth seed (InitMode DepthSeed) ----

	/** HarmonyTraining::ParseDepthSeedOptions keys (target_points, tile_px, ..., init_scale, init_opacity, rot_seed,
	    seed_views, max_views, settle_max, first_settle_max, hide_actor_classes, verify_views). Here settle_max and
	    first_settle_max default to 0 (one capture per pose, as Rotor) and eval_interval is ignored (EvalInterval wins). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Depth Seed", meta = (EditCondition = "InitMode == EHarmonyTrainingInitMode::DepthSeed"))
	FString DepthSeedOptionsJson;

	/** Optional COLMAP sparse dir whose points3D.txt checks the replayed depth (pose / FOV / world test; Rotor's points3D are
	    depth samples of the same render). verify_views views are checked. Empty: off. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Depth Seed", AdvancedDisplay, meta = (EditCondition = "InitMode == EHarmonyTrainingInitMode::DepthSeed"))
	FString VerifyPointsSparseDir;

	// ---- Training hand-off ----

	/** Start an in-editor training session (UHarmonyTrainingEditorSubsystem) on the dataset once the render's PIE has ended. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Training")
	bool bStartTraining = false;

	/** Session Init: empty = the init state dir written above (sampler or depth seed); else "colmap" (points3D of the dataset's
	    SparseDir), a state dir or a PLY. The sampler's state dir uses init_scale / init_opacity / rot_seed of TrainingOptionsJson. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Training", meta = (EditCondition = "bStartTraining"))
	FString TrainingInit;

	/** 0 = the project default (UHarmonyTrainingSettings::DefaultTrainingSteps). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Training", meta = (ClampMin = 0, EditCondition = "bStartTraining"))
	int32 TrainingSteps = 0;

	/** TrainSplat's OptionsJson keys (HarmonyTrainingLibrary.h), merged over the project's DefaultTrainingOptionsJson. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Training", meta = (EditCondition = "bStartTraining"))
	FString TrainingOptionsJson;

	/** Long package name of the asset saved when training is done (e.g. /Env_Showroom/Splats/SPL_Day). Empty: no asset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Training", meta = (EditCondition = "bStartTraining"))
	FString OutAsset;

	/** Optional PLY (+ _train.json / _loss.f32) written by the session. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Training", AdvancedDisplay, meta = (EditCondition = "bStartTraining"))
	FString TrainingOutPly;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Training", AdvancedDisplay, meta = (EditCondition = "bStartTraining"))
	bool bLivePreview = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Training", AdvancedDisplay, meta = (EditCondition = "bStartTraining"))
	float FrameBudgetMs = 33.0f;

	// ---- Geometry ----

	/** Store each view's depth at the dataset resolution (fp16 metres; 0 where masked, sky or not all sub-pixels have
	    depth) for depth supervision (TrainSplat option depth_lambda). Needs the depth replay (InitMode != None). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Geometry")
	bool bCaptureDepth = true;

	/** With bCaptureDepth: replay every view once more with only the translucent surfaces (drawn opaque) and clear the
	    depth wherever glass lies in front of the opaque surface, so depth supervision never pulls glass towards what is
	    behind it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Geometry", meta = (EditCondition = "bCaptureDepth"))
	bool bTranslucencyCoverage = true;

	/** Replay every view once more with Unreal's roughness buffer visualisation and clear the depth on glossy
	    pixels (roughness below GlossyRoughnessThreshold): reflections are learned as geometry behind the surface, which
	    depth supervision would otherwise forbid. Only the training depth is cleared: depth_opaque (the fallback mesh's)
	    is saved before the clear. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Geometry", meta = (EditCondition = "bCaptureDepth"))
	bool bGlossyDepthMask = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Geometry", meta = (ClampMin = 0.0, ClampMax = 1.0, EditCondition = "bCaptureDepth && bGlossyDepthMask"))
	float GlossyRoughnessThreshold = 0.3f;

	/** 15 Nov 2026: save every view's material buffers next to its depth, at the dataset resolution (cache channels,
	    8-bit PNGs named like the images; values are linear, not tone-mapped or gamma-encoded, except as stated):
	    roughness_<ds>   grey, Unreal's roughness: roughness = v / 255;
	    reflectance_<ds> RGB, the specular reflectance at normal incidence F0 = lerp(0.08 * Specular, BaseColor, Metallic)
	                     (what the surface mirrors: ~0.04 for dielectrics, the base colour for metals), stored as its
	                     square root: F0 = (v / 255)^2 (0.04 -> 51);
	    normal_<ds>      RGB, the unit world normal in Unreal's axes (X, Y, Z = R, G, B): n = 2 * v / 255 - 1
	                     (0.5 + 0.5 n; pixels without a surface are 128, 128, 128). In the dataset's COLMAP frame the
	                     normal is (n.X, -n.Z, -n.Y).
	    depth_opaque_<ds> (with bTranslucencyCoverage) fp16 metres like depth_<ds>, but before the depth is cleared
	                     behind glass: pixels with depth here and none in depth_<ds> are seen through glass.
	    Glass is translucent, so its pixels carry the opaque surface behind it. Five extra scene captures per view at
	    the dataset resolution, read back as linear floats (roughness / metallic / specular: buffer visualisation
	    materials through SCS_FinalColorHDR; base colour and normal: the GBuffer). For reflection-aware training
	    (e.g. seeding virtual reflection points, reflectivity-dependent opacity) without a separate render. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Geometry", meta = (EditCondition = "bCaptureDepth"))
	bool bCaptureMaterialBuffers = true;

	// ---- Background ----

	/** Render each view's sky (no primitives: atmosphere / clouds / fog only) and train with it composited behind the
	    splats (render = splats + transmittance * sky): sky pixels are no longer painted with giant far splats, glass in
	    front of the sky learns only its own tint and reflection, and UE's sky shows through at runtime. Far geometry stays
	    splats (masked beyond a finite capture radius). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Background")
	bool bCaptureBackground = true;

	/** Lock the exposure of every view at LockedExposureEV100 (an unbound post process volume of the top priority, spawned
	    in the render world for the capture only: Min = Max brightness in the units the project's luminance range uses, no
	    exposure compensation, a flat exposure compensation curve). Off: the scene's own exposure (it must already be fixed). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exposure")
	bool bLockExposure = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exposure", meta = (EditCondition = "bLockExposure"))
	float LockedExposureEV100 = 10.5f;

	/** With Lock Exposure off: the EV100 the scene itself locks the views at, when known (the capture job sets it from the
	    scene's post process volume). Recorded with the lighting probe only; it changes nothing in the render. Below -999:
	    unknown (the probe then estimates its exposure from its own mean luminance). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exposure", AdvancedDisplay, meta = (EditCondition = "!bLockExposure"))
	float SceneExposureEV100 = -1000.0f;

	/** Vignette, bloom, flares, fringe, grain and motion blur off during the capture (they change from view to view). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exposure")
	bool bDisableLensEffects = false;

	// ---- Lighting probe ----

	/** Also capture the scene's lighting from the rig's centre (a 360 degree HDR probe, lighting_probe.hdr in the dataset
	    cache): the trained asset carries it and AHarmonyActor lights the level with it. Needs the dataset cache. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lighting Probe")
	bool bCaptureLightingProbe = true;

	/** Width of the probe's long-lat image (its height is half). 2048 keeps reflections on glossy paint sharp; 1024 is
	    plenty for lighting alone at a quarter of the size, 4096 is four times it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lighting Probe", meta = (ClampMin = 128, ClampMax = 4096, EditCondition = "bCaptureLightingProbe"))
	int32 LightingProbeResolution = 2048;

	/** Height (cm) of the probe above the capture rig's origin: where the lit object will stand. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lighting Probe", meta = (EditCondition = "bCaptureLightingProbe"))
	float LightingProbeHeight = 120.0f;

	/** Also capture the ground around the rig's origin from above (the shadow proxy) and measure the sun's share of its
	    light, for the Harmony actor's shadow catcher. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lighting Probe", meta = (EditCondition = "bCaptureLightingProbe"))
	bool bCaptureShadowProxy = true;

	/** Also bake the floor's material around the rig's origin (roughness, specular, metallic from above, over the
	    shadow proxy's square) for the Harmony actor's floor reflections. Auto: only when a reflection would show; the
	    decision and its numbers go to the log and lighting_probe.json. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lighting Probe", meta = (EditCondition = "bCaptureLightingProbe"))
	EHarmonyFloorReflectionBake FloorReflection = EHarmonyFloorReflectionBake::Auto;

	/** Capture the probe twice and store how far the two are apart (the noise floor, in lighting_probe.json). Bake
	    Variants judges every option's probe against the base capture's floor; the one-click job turns this on for the
	    base capture only. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lighting Probe", meta = (EditCondition = "bCaptureLightingProbe"))
	bool bMeasureLightingProbeNoise = true;

	// ---- Dataset cache ----

	/** Write the dataset (COLMAP text with the sampler's points, downscaled PNGs, harmony_dataset.json) to
	    <project DatasetCacheRoot>/<name>, so it can be trained again without rendering (TrainFromCache /
	    StartTrainingFromCache). Ignored when DebugOutputDir is set (that folder is the dataset then). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dataset Cache")
	EHarmonyTrainingCacheMode CacheDataset = EHarmonyTrainingCacheMode::ProjectDefault;

	/** Cache folder name prefix (a timestamp is appended). Empty: the MRQ job name, else the map name. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dataset Cache")
	FString DatasetCacheName;

	// ---- Harmony job (what the capture job tells the output about the capture; all empty for a preset or a script) ----

	/** The capture rig this render is of: its excluded actors and capture radius make the masks, the lighting probe stands
	    at its origin, and the dataset's manifest names it. The capture job sets it (the rig of the editor level; its copy
	    in the render's world is found from it). Empty: the rig the camera cut shows, else the first rig in the level
	    (with a warning). Leave it empty in a saved preset: it would point from the preset into a level. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony Job", AdvancedDisplay)
	TSoftObjectPtr<AHarmonyCaptureRig> CaptureRig;

	/** Folder the dataset cache folder is made in (a capture rig's working directory). Empty: the project's Dataset Cache
	    Root. Relative paths are relative to the project folder. Ignored while the project setting Ignore Rig Working
	    Directories is on. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony Job", AdvancedDisplay)
	FString DatasetCacheRoot;

	/** Id of the capture job this render belongs to (the manifest's job_id; every capture of one job has the same). The
	    output pins its cache folder as "capturing" only while it captures. With an id a finished capture stays pinned as
	    "job <id>", for the job to release when it finishes; without one the folder is let go when the capture is done. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony Job", AdvancedDisplay)
	FString JobId;

	/** "base" or "option" (the manifest's role). Empty: a capture that is neither (a script's). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony Job", AdvancedDisplay)
	FString CaptureRole;

	/** An option capture: the variant set, the option the scene shows, and the set's base option (the manifest's variant). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony Job", AdvancedDisplay)
	FName VariantSet;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony Job", AdvancedDisplay)
	FName VariantOption;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony Job", AdvancedDisplay)
	FName VariantBaseOption;

	/** An option capture: the folder name of the base capture it belongs to, in the same root (the manifest's
	    base_cache_name). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony Job", AdvancedDisplay)
	FString BaseCacheName;

	/** What the capture is made from, as the job took it from the editor's rig before it applied a variant (the
	    manifest's fingerprint). Empty: the output takes it from the rig of the render's world when the capture ends. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony Job", AdvancedDisplay)
	FHarmonyCaptureFingerprint CaptureFingerprint;

	/** 7 Dec 2026: transparent-mesh mode: what the job hid in the editor's level for this render
	    (HarmonyTranslucentMeshes::MakeRecordJson). Set (even with no component): the output also hides the translucent meshes
	    in the render's own world, when it starts and in every level streamed in while it renders, and writes what it hid
	    there as the manifest's translucent_meshes. Empty: the mode is off. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Harmony Job", AdvancedDisplay)
	FString TranslucentMeshesJson;

	// ---- Debug ----

	/** Debug switch (default off): also write the dataset as a COLMAP text model + PNGs into this absolute folder. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug")
	FString DebugOutputDir;

	/** With DebugOutputDir: also write the full-resolution PNGs (<dir>/images; byte-identical to Rotor's). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug")
	bool bDebugWriteFullResImages = true;

	// ---- Python / Blueprint: the last capture of this process ----

	/** Result of the last finished capture (bSuccess false when there was none). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Training")
	static FHarmonyTrainingCaptureResult GetLastCaptureResult();

	/** Captures finished in this process, successful or not (each one replaces GetLastCaptureResult). A render that ends
	    without changing it never reached the end of this output (e.g. Play In Editor did not start): the last result is
	    then an earlier render's. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Training")
	static int64 GetLastCaptureCount();

	/** The capture rendering now: its serial (GetLastCaptureCount() + 1), part, images or poses done of the total, and the
	    part's seconds; Part None when no capture is running. Game thread. (Editor mode M4, design 2.8.) */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Training")
	static FHarmonyCaptureLiveProgress GetLiveCaptureProgress();

	// ---- tests only (M4 Job.CaptureProgress, Job.ShotsChangedAtStart: the capture job without a render) ----
	/** Fake: GetLiveCaptureProgress returns Progress (PartSeconds as given) until it is called again with null. */
	static void SetLiveCaptureProgressForTest(const FHarmonyCaptureLiveProgress* Progress);
	/** Fake: Result becomes the last capture's result (no dataset), as a finished capture's: GetLastCaptureCount goes up. */
	static void PublishCaptureResultForTest(const FHarmonyTrainingCaptureResult& Result);

	/** True while the last capture's in-memory dataset is held (until ReleaseLastCapture, a capture job that has started
	    its training from it, or the start of the next capture). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Training")
	static bool HasLastCapture();

	/** UHarmonyTrainingEditorSubsystem::StartTrainingWithDataset on the last capture. Request.Init "" = its init state
	    dir; Request.ColmapSparseDir / ImagesDir are ignored. Returns "" (started) or the error. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Training")
	static FString StartTrainingFromLastCapture(const FHarmonyTrainingRequest& Request);

	/** HarmonyTraining::TrainSplatFromDataset (blocking, TrainSplat's exact path) on the last capture. Init "" = its
	    init state dir. Returns TrainSplat's "OK: ..." / "ERROR: ..." line. Refused while a subsystem session runs. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Training")
	static FString TrainLastCaptureBlocking(const FString& Init, int32 Steps, const FString& OutPly, const FString& OptionsJson);

	/** Loads the last capture's dataset cache from disk (LoadColmapDataset, val images included) and compares it
	    with the in-memory dataset exactly (cameras, split, scene scale, every image byte). Returns "" when identical. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Training")
	static FString VerifyLastCaptureCache();

	/** Drops this process's reference to the last capture's dataset (a running session keeps its own). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Training")
	static void ReleaseLastCapture();

	/** The manifest's rig.path for Rig, the rig of the render's world: the rig's path in the editor's level, as
	    UHarmonyCaptureJobSubsystem::GetEditorRigPath gives it for the editor's rig, so the job's lookups find the capture.
	    The render's copy has a path of its own (a World Partition level puts it in /Memory/<map>_<cell>), so it is never
	    used while there is better: NamedRig (the output's CaptureRig, without a PIE prefix) when How is "explicit" or
	    "explicit_fixup", or when Rig has its actor name in its map (the camera cut is on the rig the job named: Rig's level
	    is NamedRig's map, or, for a World Partition cell in /Memory/, Rig's world is), else the rig's counterpart in the
	    editor's level, else Rig's own path without the PIE prefix. Empty for no rig. */
	static FString GetManifestRigPath(AHarmonyCaptureRig* Rig, const FString& How, const FSoftObjectPath& NamedRig);

#if WITH_EDITOR
	// UMoviePipelineSetting (public there, MoviePipelineSetting.h:99-104)
	virtual FText GetDisplayText() const override;
	virtual FText GetFooterText(UMoviePipelineExecutorJob* InJob) const override;
#endif

protected:
	// UMoviePipelineSetting
	virtual void SetupForPipelineImpl(UMoviePipeline* InPipeline) override;
	virtual void TeardownForPipelineImpl(UMoviePipeline* InPipeline) override;
	// UMoviePipelineOutputBase
	virtual void OnPostTickImpl() override;
	virtual void OnReceiveImageDataImpl(FMoviePipelineMergerOutputFrame* InMergedOutputFrame) override;
	virtual void BeginFinalizeImpl() override;
	virtual bool HasFinishedProcessingImpl() override;
	virtual void FinalizeImpl() override;
	virtual void OnPipelineFinishedImpl() override;
	// UObject
	virtual void BeginDestroy() override;

private:
	void HandleWorldPostActorTick(UWorld* World, ELevelTick TickType, float DeltaSeconds);
	/** 7 Dec 2026: transparent-mesh mode (TranslucentMeshesJson set): hides the translucent meshes of the render's world
	    (Level null: all of it, else that level's) and writes each down for the manifest. */
	void HideTranslucentMeshes(UWorld& World, ULevel* Level);
	void HandleLevelAddedToWorld(ULevel* Level, UWorld* World);
	void CapturePoseIfWanted();
	bool BuildDataset();
	void CaptureLightingProbeForDataset();
	/** The copy of CaptureRig in the render's world: the pointer itself or its counterpart there (OutHow "explicit"), else
	    its path rewritten for that world ("explicit_fixup"). Null, and OutHow empty, when CaptureRig is not set or names
	    nothing in that world: the rig is then taken from the view target at the first pose (UseCaptureRigOfViewTarget). */
	AHarmonyCaptureRig* ResolveCaptureRig(UWorld* PIEWorld, FString& OutHow);
	/** No rig yet: the view target when it is a rig ("view_target"), else the first rig of the world, with a warning
	    ("first_rig"), else none (a hand-made sequence in a level without a rig). */
	void UseCaptureRigOfViewTarget(AActor* ViewTarget);
	/** Keeps the capture's rig (State->Rig and what the manifest says of it) and warns when the level has more than one. */
	void SetCaptureRig(AHarmonyCaptureRig* Rig, const TCHAR* How);
	/** Reads the capture's rig (excluded actors, capture radius) and turns masks on when needed. */
	void SetupMasks(UWorld* World);
	/** One view's mask (excluded-actor replay + radius test) -> dataset alpha, mask PNG, masked depth = 0. */
	bool ApplyViewMask(UWorld* World, const HarmonyTrainingEditor::FMrqView& View, TArray<float>& InOutDepthCm, FString& OutError);
	/** One view's depth at the dataset resolution -> Dataset->Depths. */
	void StoreViewDepth(const HarmonyTrainingEditor::FMrqView& View, const TArray<float>& DepthCm);
	/** Translucency sweep (time-sliced like TickDepth). Begin returns false when there is nothing to do. */
	bool BeginTranslucency(UWorld* World);
	void TickTranslucency();
	void EndTranslucency();
	/** One view's far scene / sky -> Dataset->Backgrounds (+ cache PNG). Phase 8b: glossy pixels -> depth 0. */
	bool CaptureViewBackground(UWorld* World, const HarmonyTrainingEditor::FMrqView& View, const TArray<float>& FarMaskFull, FString& OutError);
	bool ApplyViewGlossy(UWorld* World, const HarmonyTrainingEditor::FMrqView& View, FString& OutError);
	/** 27 Nov 2026: saves one view's depth as the depth_opaque channel (the fallback mesh's depth): before the glossy and
	    glass clears. No-op without the channel. Counts its empty pixels for the capture's check. */
	void WriteOpaqueDepth(const HarmonyTrainingEditor::FMrqView& View, const TArray<uint16>& Depth);
	/** 15 Nov 2026: one view's roughness / reflectance / normal buffers -> the cache (bCaptureMaterialBuffers). */
	bool CaptureViewMaterials(UWorld* World, const HarmonyTrainingEditor::FMrqView& View, FString& OutError);
	FString ResolveInitDir() const;
	bool BeginDepth();
	void TickDepth();
	void LaunchSeedTask();
	void FinishCapture();
	void ResetState();

	/** All per-render state (frames, tasks, dataset, depth replay, accumulator); null outside a render. */
	TSharedPtr<HarmonyTrainingEditor::FMrqCaptureState> State;
};
