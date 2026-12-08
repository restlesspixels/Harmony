// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

// 29 Nov 2026: the Harmony editor mode's Export step (Docs/Refinement/mockups/export-step-mockup.html).
// Writes a trained splat asset, or its fallback mesh, as files for other projects and other tools:
//   .harmony  everything: the splat with all its variant sets, optionally the lighting outputs and the fallback mesh (GLB,
//             embedded), and (7 Dec 2026) the translucent meshes the capture hid (GLB each, embedded, with their placements);
//   .ply      the splat, one look (the base or one variant option baked in) or every look (a file each);
//   .spz      the same, compressed (Niantic's SPZ, version 3);
//   .glb      the fallback mesh (glTF binary), one look or every look that has a fallback of its own.
// Plain C++ (no reflection): the mode's panel holds an FOptions, asks Plan for the files it would write, and Export writes them.

#include "CoreMinimal.h"

class UHarmonyDataAsset;
class UStaticMesh;
struct FHarmonyFallbackTierAssets;

namespace HarmonyExport
{
	enum class EFormat : uint8
	{
		Harmony,   // .harmony
		Ply,       // .ply
		Spz,       // .spz
		Glb        // .glb (the fallback mesh)
	};

	// The axes and units a splat file (PLY, SPZ) is written in.
	enum class EAxes : uint8
	{
		// The 3D Gaussian Splatting convention (COLMAP's camera frame): x right, y down, z forward, metres. What the original
		// 3DGS code, most splat tools and Harmony's own PLY and SPZ importers read, so a file exported with the defaults
		// imports back in place.
		SplatStandard,
		// x right, y up, z back (the splat standard turned 180 degrees about x), metres. For tools that expect y up.
		YUp
	};

	enum class ETextureFormat : uint8
	{
		Png,    // lossless
		Jpeg,   // smaller, lossy (the pages have no alpha)
		WebP    // smallest, lossy; glTF's EXT_texture_webp (required by the file), which not every viewer reads
	};

	// One look of the asset: the base (every variant set at its base option) or one variant option of one set (the other
	// sets at their base). Base: Set and Option are None.
	struct HARMONYTRAININGEDITOR_API FLook
	{
		FName Set;
		FName Option;
		bool IsBase() const { return Set.IsNone(); }
		bool operator==(const FLook& Other) const { return Set == Other.Set && Option == Other.Option; }
	};

	// One choice of the panel's Variants list: the look, its label (the option's name as the variant source named it; the
	// base reads "<BaseOption> (base)", or "Base" with more than one set; with more than one set an option reads
	// "<Set>: <Option>").
	struct HARMONYTRAININGEDITOR_API FLookChoice
	{
		FLook Look;
		FText Label;
	};

	struct HARMONYTRAININGEDITOR_API FOptions
	{
		EFormat Format = EFormat::Harmony;

		// .harmony
		bool bLighting = true;        // the light probe, shadow proxy and floor reflection (all three, or none)
		// The fallback mesh (with its variant options), embedded as GLB with Textures and Quality; ignored when there is none.
		// 30 Nov 2026: off unless ticked.
		bool bFallbackMesh = false;
		// 7 Dec 2026: transparent-mesh mode: the translucent meshes the asset's capture hid (or the asset's imported ones), each
		// embedded as GLB with its materials baked (PNG) and its placements; ignored when there are none (HasTranslucentMeshes).
		bool bTranslucentMeshes = true;

		// .ply, .spz, .glb: every look, a file each (only the looks the format has: GetLooks), or Look.
		// .harmony (30 Nov 2026): every look in one file, or Look on its own: an option baked into the splat (as the PLY of
		// that option), with no variant sets, that option's light probe and fallback mesh.
		bool bAllLooks = true;
		FLook Look;                   // when !bAllLooks

		// .ply, .spz
		EAxes Axes = EAxes::SplatStandard;
		int32 SHDegree = 3;           // 0..3: the view-dependent colour bands kept (0: the base colour only)

		// .glb, and .harmony with bFallbackMesh (PNG or JPEG there: Unreal's glTF importer, which brings the mesh back in,
		// can't read WebP)
		ETextureFormat Textures = ETextureFormat::Png;
		int32 Quality = 85;           // JPEG and WebP, 1..100
		// 30 Nov 2026: the mesh's triangles, positions and UVs in Draco (glTF's KHR_draco_mesh_compression): a fraction
		// of the size; most viewers and Unreal's glTF importer read it.
		bool bCompressGeometry = true;

		// Where the files go (absolute). Created when missing.
		FString Folder;
	};

	struct HARMONYTRAININGEDITOR_API FPlannedFile
	{
		FString Path;                 // absolute
		FLook Look;
		int64 EstimatedBytes = 0;     // 0: unknown
		bool bEstimateIsUpperBound = false;   // (no longer set: every estimate is the expected size)
		bool bExists = false;         // a file of that name is there (Export replaces it)
		// 30 Nov 2026: EstimatedBytes is the size the last Export of this file with these options wrote (the file is still
		// that size): exact, not an estimate.
		bool bExact = false;
	};

	struct HARMONYTRAININGEDITOR_API FPlan
	{
		TArray<FPlannedFile> Files;
		FText Refusal;                // not empty: nothing can be exported with these options, and why
	};

	/** The fallback tier the export uses: the only one, else High, else Mid, else the first. Null: no fallback mesh. */
	HARMONYTRAININGEDITOR_API const FHarmonyFallbackTierAssets* FindExportFallbackTier(const UHarmonyDataAsset& Asset, FName* OutTierName = nullptr);

	/** True when the asset has a fallback mesh that can be exported. */
	HARMONYTRAININGEDITOR_API bool HasFallbackMesh(const UHarmonyDataAsset& Asset);

	/** 7 Dec 2026: true when a .harmony export can embed translucent meshes: the capture the asset was trained from hid at least
	    one (its manifest's "translucent_meshes"), or the asset holds imported ones (UHarmonyDataAsset::TranslucentMeshes).
	    Reads the capture's manifest at most every two seconds per capture folder (cached); cheap enough for every view build. */
	HARMONYTRAININGEDITOR_API bool HasTranslucentMeshes(const UHarmonyDataAsset& Asset);

	/** The looks the format can write, base first: every variant option for the splat formats (and .harmony, which holds
	    them all), for .glb the options the fallback tier has a record for. */
	HARMONYTRAININGEDITOR_API TArray<FLookChoice> GetLooks(const UHarmonyDataAsset& Asset, EFormat Format);

	/** The files Export would write with these options, with their estimated sizes. */
	HARMONYTRAININGEDITOR_API FPlan Plan(const UHarmonyDataAsset& Asset, const FOptions& Options);

	/** Writes the planned files (a slow task with a progress bar). Returns false on the first failure, with the error;
	    OutWritten holds the files written before it. OutWarning (7 Dec 2026, optional): a sentence for the panel's note
	    about something a written file left out (the transparent meshes when they couldn't be gathered); empty when none. */
	HARMONYTRAININGEDITOR_API bool Export(UHarmonyDataAsset& Asset, const FOptions& Options, TArray<FString>& OutWritten, FString& OutError,
		FString* OutWarning = nullptr);

	/** 30 Nov 2026: the texture formats a format can embed: .glb all three, .harmony PNG and JPEG (see FOptions::Textures). */
	HARMONYTRAININGEDITOR_API bool CanUseTextureFormat(EFormat Format, ETextureFormat Textures);

	/** The file extension of a format, without the dot. */
	HARMONYTRAININGEDITOR_API const TCHAR* GetExtension(EFormat Format);
}
