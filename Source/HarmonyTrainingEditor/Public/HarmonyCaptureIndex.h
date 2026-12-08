// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HarmonyTrainingDatasetCache.h"
#include "Misc/DateTime.h"

/**
 * Editor mode M1 (Docs/Refinement/harmony-editor-mode-m1-design.md 2.9): every capture manifest of one or more roots,
 * parsed once. "The last capture of ..." lookups, the prune plan and the state function all read this instead of walking
 * the folders themselves, so they agree on what is there and on what "newest" means (the manifest file's time, as
 * ListDatasetCaches). Nothing is loaded but the manifests: no images, no assets. Game thread.
 */
namespace HarmonyTrainingEditor
{
	struct HARMONYTRAININGEDITOR_API FHarmonyCaptureIndexEntry
	{
		FString Dir;                                         // absolute folder
		FString Root;                                        // the root it was found in (absolute, normalised)
		FString Name;                                        // folder name
		FHarmonyDatasetCacheManifest Manifest;               // defaults when !bParsed
		FDateTime ManifestTimeUtc = FDateTime::MinValue();   // the manifest file's modification time
		bool bParsed = false;
		FString Error;                                       // why not: unreadable, not a manifest, or from a newer build
	};

	/** What FindNewest looks for. An empty field asks for nothing. Texts are compared without case. */
	struct HARMONYTRAININGEDITOR_API FHarmonyCaptureQuery
	{
		FString Job;                 // the manifest's job (the MRQ job name: <map>_Base, <map>_<set>_<option>)
		FString AssetPackage;        // the manifest's out_asset; a capture that recorded none matches any asset, as before M1
		FString RigPath;             // a capture of another rig never matches; one without a rig path (before M1) does
		FString VariantSet;          // the manifest's variant set / option (M1 option captures; older ones: ask by Job)
		FString VariantOption;
		FString Role;                // base / option; a capture without a role (before M1, script captures) matches
		bool bSameRootOnly = false;  // only captures in Root
		FString Root;                // with bSameRootOnly: which root; empty = the first root the index was built from
	};

	class HARMONYTRAININGEDITOR_API FHarmonyCaptureIndex
	{
	public:
		/** Subfolders with a manifest of every root (empty root: the project setting root), each root once however it is
		    written. Dot-folders are skipped. */
		static FHarmonyCaptureIndex Build(const TArray<FString>& Roots);

		/** The newest match by manifest time over all the roots (ties: the greater path, as ListDatasetCaches), or null.
		    Manifests that could not be parsed never match. */
		const FHarmonyCaptureIndexEntry* FindNewest(const FHarmonyCaptureQuery& Query) const;

		/** The folder called Name in Root (empty: the first root), parsed or not; null when it has no manifest. */
		const FHarmonyCaptureIndexEntry* FindByName(const FString& Name, const FString& Root = FString()) const;

		/** The entry of an absolute folder; null when it is not in the index. */
		const FHarmonyCaptureIndexEntry* FindByDir(const FString& Dir) const;

		/** Every entry, newest first. */
		const TArray<FHarmonyCaptureIndexEntry>& GetEntries() const { return Entries; }

		/** The roots, as built: absolute, normalised, without repeats, in the order given. */
		const TArray<FString>& GetRoots() const { return Roots; }

		bool HasRoot(const FString& Root) const;

		static bool Matches(const FHarmonyCaptureIndexEntry& Entry, const FHarmonyCaptureQuery& Query);

	private:
		TArray<FString> Roots;
		TArray<FHarmonyCaptureIndexEntry> Entries;
	};

	/** PlanDatasetPrune (HarmonyTrainingDatasetCache.h) on an index that already holds Root, with the limit given instead
	    of read from the project settings. Root must be one of the index's roots. The live pins are read after the index
	    was built, which can miss a pin handed over meanwhile: a plan that deletes, and the state function's plan (what it
	    shows is what the prune will do), pass a pin snapshot taken before the index (below). */
	HARMONYTRAININGEDITOR_API TArray<FHarmonyPruneDecision> PlanDatasetPrune(const FHarmonyCaptureIndex& Index, const FString& Root, const FString& Keep,
		int32 MaxCachedDatasets);

	/** The same with the pins given (ListDatasetCachePins(Root)). A plan that deletes takes them before it builds the
	    index: writers update a manifest before they unpin, so a pin the snapshot misses is already in a manifest the
	    index reads. Pins read after the index can miss both (a training source handed over from its pin meanwhile). */
	HARMONYTRAININGEDITOR_API TArray<FHarmonyPruneDecision> PlanDatasetPrune(const FHarmonyCaptureIndex& Index, const FString& Root, const FString& Keep,
		int32 MaxCachedDatasets, const TMap<FString, FHarmonyPinInfo>& Pins);
}
