// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HarmonyTrainingTypes.h"

/**
 * 28 Nov 2026: one view's pixels kept compressed in memory (Oodle Mermaid, lossless), so a capture of thousands of views
 * fits: about 3 MB a view at 1024 x 1024 instead of 10.5 MB (image, depth and background). Immutable and shared, so the
 * copies of a dataset (AppendRepeatedDataset's repeats) cost nothing. Null: that channel of the view is not packed (it is
 * either in the raw arrays or absent). Made by HarmonyTraining::PackView / PackPixelBytes, read by UnpackView.
 */
struct FHarmonyTrainingPackedView
{
	TSharedPtr<const TArray<uint8>, ESPMode::ThreadSafe> Image;        // W*H uint32 RGBA8 (alpha = the loss mask)
	TSharedPtr<const TArray<uint8>, ESPMode::ThreadSafe> Depth;        // W*H uint16 fp16 metres
	TSharedPtr<const TArray<uint8>, ESPMode::ThreadSafe> Background;   // W*H uint32 RGBA8
};

/**
 * A training dataset in memory.
 * Producers: HarmonyTraining::LoadColmapDataset (COLMAP text model + image folder; what TrainSplat uses) and
 * HarmonyTraining::AddDatasetImage (in-memory producers, e.g. the Phase 4 MRQ output). Consumer: TrainSplatFromDataset
 * (and the trainer core). Not thread-safe: fill it from one thread, then treat it as immutable while a run uses it.
 */
struct HARMONYTRAINING_API FHarmonyTrainingDataset
{
	/** Every camera, already downscaled, sorted by ImageName in case-sensitive byte order (as LoadColmapText). */
	TArray<FHarmonyTrainingCamera> Cameras;

	/** Per sorted camera index: Width*Height RGBA8 pixels in a uint32, R in the low byte, alpha 255.
	    Empty when not loaded (LoadColmapDataset leaves the val images empty when bLoadValImages is false). */
	TArray<TArray<uint32>> Images;

	/** Sorted camera indices of the train and val images: sorted position k is val when EvalInterval > 0 and
	    k % EvalInterval == 0 (gs_trainer.cpp:408), train otherwise. Ascending. Rebuilt by RebuildSplit. */
	TArray<int32> TrainIndices;
	TArray<int32> ValIndices;

	/** Split interval the index lists were built with (<= 0: no val split). */
	int32 EvalInterval = 8;

	/** Factor the cameras were divided by (images_2 -> 2). Informational (written to the _train.json summary). */
	int32 Downscale = 1;

	/** VkSplat scene_scale = ComputeSceneScale(Cameras) over ALL cameras; kept current by LoadColmapDataset and
	    AddDatasetImage. The option "scene_scale" overrides it per run. */
	double SceneScale = 0.0;

	/** COLMAP sparse dir: the points3D source of Init "colmap", and the summary's "colmap" field. May be empty. */
	FString SparseDir;

	/** Folder the images were decoded from (summary's "images" field only). May be empty. */
	FString ImagesDir;
	/** The images' alpha carries a per-pixel loss mask (0 = the pixel is ignored by the loss and the PSNR, 255 =
	    full weight; fractional at mask edges). False: alpha is 255 everywhere. */
	bool bHasMasks = false;
	/** Folder the masks were read from (informational). */
	FString MasksDir;
	/** Per sorted camera, W*H fp16 bit patterns of the capture's depth in metres (0 = no supervision: sky, masked,
	    behind glass). Empty arrays when absent. */
	TArray<TArray<uint16>> Depths;
	bool bHasDepth = false;
	FString DepthDir;
	/** Per sorted camera, W*H RGBA8 background (the far scene / sky beyond the capture radius; render = C + T * B
	    in the loss). Empty arrays when absent (no background: C over black, as VkSplat). */
	TArray<TArray<uint32>> Backgrounds;
	bool bHasBackground = false;
	FString BackgroundDir;

	/** 28 Nov 2026: per sorted camera, the channels kept compressed (FHarmonyTrainingPackedView). Empty when nothing is
	    packed; otherwise one entry per camera. A packed channel's raw array (Images / Depths / Backgrounds) is empty: read
	    the view with HarmonyTraining::UnpackView, or HasImage / HasDepth / HasBackground to ask whether it has one. */
	TArray<FHarmonyTrainingPackedView> Packed;

	/** Rebuilds TrainIndices / ValIndices from EvalInterval and Cameras.Num(). */
	void RebuildSplit();

	/** The view's image / depth / background is held, raw or packed (28 Nov 2026). */
	bool HasImage(int32 K) const;
	bool HasDepth(int32 K) const;
	bool HasBackground(int32 K) const;
	/** Some view is held packed. */
	bool IsPacked() const;
	/** The bytes the views' pixels take in memory now (raw arrays plus packed buffers), for logs. */
	int64 GetHeldPixelBytes() const;
};

namespace HarmonyTraining
{
	/**
	 * TrainSplat's dataset loading, moved as-is: downscale from the images folder suffix ("images_2" -> 2,
	 * "<x>_<n>_png" -> n and .png names), LoadColmapText (name-sorted), per-camera size check (11..4096 px per side),
	 * train/val split by EvalInterval (fails when no train image is left), parallel decode of the train images (and of
	 * the val images when bLoadValImages) to RGBA8 with alpha forced to 255, SceneScale = ComputeSceneScale(all cameras).
	 * Logs "TrainSplat: decoding ..." / "TrainSplat: decoded ..." as before. Game thread or any thread (ParallelFor inside).
	 * On failure OutError holds the message (no "ERROR: " prefix, nothing logged at Error level) and Out is reset.
	 */
	HARMONYTRAINING_API bool LoadColmapDataset(const FString& SparseDir, const FString& ImagesDir, int32 EvalInterval,
		FHarmonyTrainingDataset& Out, FString& OutError, bool bLoadValImages = true, const FString& MasksDir = FString(),
		const FString& DepthDir = FString(), const FString& BackgroundDir = FString(), bool bPack = false);

	/** 28 Nov 2026 (bPack above, the MRQ capture): the views compressed in memory (FHarmonyTrainingPackedView). */
	/** NumBytes of Data compressed (Oodle Mermaid, lossless). Null when NumBytes <= 0 or the compressor fails. Any thread. */
	HARMONYTRAINING_API TSharedPtr<const TArray<uint8>, ESPMode::ThreadSafe> PackPixelBytes(const void* Data, int64 NumBytes);
	/** Packed back into exactly NumBytes at Out. False when the buffer does not hold NumBytes (corrupt, or another size). */
	HARMONYTRAINING_API bool UnpackPixelBytes(const TArray<uint8>& Packed, void* Out, int64 NumBytes);
	/** Packs the raw channels view K holds (image, depth, background) and empties them. False when one fails (the view is
	    then left as it was). Views are independent: different views may be packed on different threads at once, once
	    Packed has its one entry per camera (PackView sizes it when it is empty; size it first when packing in parallel). */
	HARMONYTRAINING_API bool PackView(FHarmonyTrainingDataset& Dataset, int32 K);
	/** PackView for every view, in parallel. False when one failed. */
	HARMONYTRAINING_API bool PackDataset(FHarmonyTrainingDataset& Dataset);
	/**
	 * View K's channels, raw: each output that is not null gets the channel (copied from the raw array or unpacked), or is
	 * emptied when the view has none. False when a packed channel can't be unpacked (the output is then empty). Any thread,
	 * as long as nothing changes the view meanwhile.
	 */
	HARMONYTRAINING_API bool UnpackView(const FHarmonyTrainingDataset& Dataset, int32 K, TArray<uint32>* OutImage, TArray<uint16>* OutDepth = nullptr,
		TArray<uint32>* OutBackground = nullptr);
	/** Every packed view back into the raw arrays (Packed emptied). False when one fails. */
	HARMONYTRAINING_API bool UnpackDataset(FHarmonyTrainingDataset& Dataset);

	/**
	 * Inserts one camera + image into Dataset at its sorted position (case-sensitive byte order of ImageName), then
	 * rebuilds the split (Dataset.EvalInterval) and SceneScale. Pixels: Camera.Width*Camera.Height RGBA8, R in the low
	 * byte; alpha is forced to 255 here. Returns false (and logs a warning, Dataset unchanged) when the size is outside
	 * 11..4096 px per side, Pixels has the wrong count, or the ImageName is already present. Set Dataset.Downscale /
	 * SparseDir / EvalInterval yourself. Cost: O(N) per call (sorted insert + scene scale).
	 */
	HARMONYTRAINING_API bool AddDatasetImage(FHarmonyTrainingDataset& Dataset, const FHarmonyTrainingCamera& Camera, TArray<uint32>&& Pixels);
	/** AddDatasetImage of an image already packed (PackPixelBytes of its Width*Height RGBA8 pixels, alpha 255: not checked
	    or changed here). False (Dataset unchanged) as AddDatasetImage, or when PackedPixels is null. */
	HARMONYTRAINING_API bool AddDatasetImagePacked(FHarmonyTrainingDataset& Dataset, const FHarmonyTrainingCamera& Camera,
		const TSharedPtr<const TArray<uint8>, ESPMode::ThreadSafe>& PackedPixels);

	/**
	 * Refinement (27 Nov 2026, from UHarmonyTrainingEditorLibrary::RefineFromCaches): appends Extra's cameras to InOut
	 * Repeat times (1..256), each copy renamed <Prefix><k>_<name> so it sorts after InOut's own names, so a few new views
	 * are drawn as often as they need among many. Images, depths, backgrounds and the masks / depth flags follow; the split
	 * is rebuilt with InOut's EvalInterval (InOut's own images keep their positions, so their split does not change).
	 * Returns false (InOut unchanged) when Extra has no camera.
	 */
	HARMONYTRAINING_API bool AppendRepeatedDataset(FHarmonyTrainingDataset& InOut, const FHarmonyTrainingDataset& Extra, int32 Repeat,
		const FString& Prefix = TEXT("zz_refine_"));

	/**
	 * UHarmonyTrainingLibrary::TrainSplat on an already loaded dataset: same options (OptionsJson keys of TrainSplat plus
	 * "out_asset"), same blocking chunk loop, same outputs (<OutPly>, <OutPly base>_train.json / _loss.f32, optional
	 * state dir / eval renders / asset) and the same "OK: ..." / "ERROR: ..." result line. Init: state dir, PLY or
	 * "colmap" (points3D from Dataset.SparseDir). The dataset's own train/val split is used; a different
	 * "eval_interval" option is ignored with a warning. Every image of Dataset.TrainIndices (and of ValIndices when eval
	 * is on) must be loaded. Game thread, blocking; Dataset is only referenced until the call returns.
	 */
	HARMONYTRAINING_API FString TrainSplatFromDataset(const FHarmonyTrainingDataset& Dataset, const FString& Init, int32 Steps,
		const FString& OutPly, const FString& OptionsJson);
}
