#pragma once

#include "CoreMinimal.h"
#include "Templates/UniquePtr.h"

class AHarmonyActor;
class UHarmonyDataAsset;

// .harmony: a Harmony asset - and optionally a placed AHarmonyActor's placement and component settings - as one file that
// does not depend on the engine version: the splat buffers byte for byte in the asset's own encoding (a compressed asset
// stays compressed), the variant sets, the lighting probes' HDR images, the shadow and reflection proxies. Made to carry
// assets between engine versions (a package saved by a newer engine cannot be loaded by an older one) and readable outside
// Unreal. The layout is described in Docs/08_HarmonyFile.md and at the top of HarmonyFile.cpp.
//
// The contents are written by reflection: every saved (non-transient) property of UHarmonyDataAsset and of the Harmony
// components, so fields added later travel without format changes. A reader skips fields it does not know and keeps its
// defaults for fields the file does not have. Editor-only properties are not written (the asset's records of what it was
// made from, UHarmonyDataAsset::Provenance and the like): an imported asset has none.
namespace HarmonyFile
{
    inline constexpr uint32 FormatVersion = 1;
    inline constexpr const TCHAR* Extension = TEXT("harmony");

    // 29 Nov 2026: a fallback mesh look carried in the file as a glTF binary (chunk type "GLB ", the manifest's
    // "fallbackMeshes"; written by the Export step, HarmonyTrainingEditor's HarmonyExportMesh.cpp). Readers that do not know
    // it skip it. 7 Dec 2026: the same chunk type also carries the transparent-mesh mode's translucent meshes (the manifest's
    // "translucentMeshes", FWriteOptions::TranslucentMeshes; written by HarmonyTrainingEditor's HarmonyExportTranslucent.cpp).
    struct FEmbeddedMesh
    {
        FName Tier;            // the UHarmonyDataAsset::FallbackTiers entry it was made from
        FName VariantSet;      // None: the tier's base mesh
        FName Option;          // None: the tier's base mesh
        FString Name;          // a name for the imported mesh's assets ("Base", "Paint_Blue")
        TArray<uint8> Glb;     // the .glb file's bytes
        // Writing only, when Glb is empty: a .glb file read when its chunk is written, so a file with many looks holds one
        // in memory at a time.
        FString GlbFile;
        // 7 Dec 2026: translucentMeshes only (FWriteOptions::TranslucentMeshes): where the mesh shows, in the asset's frame
        // (Unreal units and axes, as the actor's transform); one placement each. Empty for fallback meshes.
        TArray<FTransform> Transforms;
    };

    struct FWriteOptions
    {
        // zlib each chunk (in 8 MiB blocks, in parallel). Blocks that do not get smaller are stored as they are.
        bool bCompress = true;

        // 29 Nov 2026: false leaves the lighting outputs out: the asset's LightingProbe, ShadowProxy and ReflectionProxy and
        // every variant option's LightingProbe (those properties, by identity; the reader keeps its defaults: no lighting).
        bool bIncludeLighting = true;

        // 30 Nov 2026: false leaves the asset's VariantSets out (the estimate of a file of one look; a written one-look file
        // is a copy of the asset without them, HarmonyExport's MakeLookAsset).
        bool bIncludeVariantSets = true;

        // 29 Nov 2026: fallback mesh looks to embed (see FEmbeddedMesh).
        TArray<FEmbeddedMesh> Meshes;

        // 7 Dec 2026: transparent-mesh mode: translucent meshes kept as meshes (the manifest's "translucentMeshes"; Tier unused,
        // VariantSet/Option None for every look).
        TArray<FEmbeddedMesh> TranslucentMeshes;

        // 30 Nov 2026: called on the writing thread after each chunk is written, with the share of the file's bytes written
        // so far (0..1, before zlib), for a progress bar.
        TFunction<void(float)> OnProgress;
    };

    // Writes Asset to Path; with Actor (whose asset it should be), also its transform, label and Harmony component settings.
    HARMONYEDITOR_API bool Write(const FString& Path, const UHarmonyDataAsset& Asset, const AHarmonyActor* Actor, FString& OutError,
        const FWriteOptions& Options = FWriteOptions());

    // 29 Nov 2026: the bytes Write would put in the file before zlib, without the manifest: the asset's bulk arrays and
    // cubemaps (the ones Options keeps) and Options.Meshes (and, 7 Dec 2026, Options.TranslucentMeshes). Walks the same properties as Write; reads no texture pixels.
    HARMONYEDITOR_API int64 EstimateRawBytes(const UHarmonyDataAsset& Asset, const FWriteOptions& Options = FWriteOptions());

    // 30 Nov 2026: the size Write's file would have, from samples: each bulk array's bytes times the zlib ratio of up to
    // six 16 KiB pieces spread over it (the writer's level), the cubemaps likewise, plus Options.Meshes and (7 Dec 2026)
    // Options.TranslucentMeshes as they are (their
    // zlib ratio is not known here: the caller adds it) and the manifest. Within a few percent of the real file for splat
    // data; much cheaper than compressing it all.
    HARMONYEDITOR_API int64 EstimateFileBytes(const UHarmonyDataAsset& Asset, const FWriteOptions& Options = FWriteOptions());

    // 29 Nov 2026: imports the file's embedded fallback meshes (FReader::ReadEmbeddedMeshes) into Asset's project as static
    // meshes, with the engine's glTF importer, under "<Asset's folder>/<Asset name>_Fallback/<mesh name>", and points Asset's
    // FallbackTiers at them: the base at the tier's Mesh, an option at an OwnMesh record of its own (its materials cannot be
    // split back out). bSave saves the imported packages. False with OutWarning when some or all could not be imported;
    // nothing about the asset's splat is touched then. Implemented in HarmonyFileLibrary.cpp.
    class FReader;
    HARMONYEDITOR_API bool ImportEmbeddedMeshes(FReader& Reader, UHarmonyDataAsset& Asset, bool bSave, FString& OutWarning);

    // 7 Dec 2026: imports the file's translucent meshes (FReader::ReadTranslucentMeshes) with the engine's glTF importer under
    // "<Asset's folder>/<Asset name>_Translucent/<mesh name>", turns Nanite off on them, and replaces Asset.TranslucentMeshes
    // with them and their transforms. Each translucent material slot is moved onto a glass parent material that writes custom
    // depth, a copy of the importer's own made once in that folder ("M_HarmonyGlass_<parent>"), so the splat's translucent
    // custom depth split sees the glass. bSave saves the imported packages and those copies. False with OutWarning when some
    // or all could not be imported. Implemented in HarmonyFileLibrary.cpp.
    HARMONYEDITOR_API bool ImportTranslucentMeshes(FReader& Reader, UHarmonyDataAsset& Asset, bool bSave, FString& OutWarning);

    class HARMONYEDITOR_API FReader
    {
    public:
        FReader();
        ~FReader();

        // Reads the header, the chunk table and the manifest (not the bulk data).
        bool Open(const FString& Path, FString& OutError);

        // The name the asset had when it was written.
        FString GetAssetName() const;
        // Engine version and plugin of the writer, for logs.
        FString GetGeneratorDescription() const;

        // Fills Asset (normally a new one) from the file. The lighting probes' cubemaps are created inside Asset.
        // Warnings (fields the file has that this build does not) are appended to OutWarnings.
        bool ReadAsset(UHarmonyDataAsset& Asset, FString& OutError, TArray<FString>* OutWarnings = nullptr);

        // Whether the file was written from a placed actor.
        bool HasActor() const;
        FTransform GetActorTransform() const;
        FString GetActorLabel() const;

        // Applies the file's actor transform, label and component settings to Actor (not its asset: set that first).
        bool ApplyActor(AHarmonyActor& Actor, FString& OutError, TArray<FString>* OutWarnings = nullptr);

        // 29 Nov 2026: whether the file carries fallback meshes (FWriteOptions::Meshes), and those meshes. A file without any
        // reads as an empty list.
        bool HasEmbeddedMeshes() const;
        bool ReadEmbeddedMeshes(TArray<FEmbeddedMesh>& OutMeshes, FString& OutError);

        // 7 Dec 2026: whether the file carries translucent meshes (FWriteOptions::TranslucentMeshes), and those meshes with their
        // transforms. A file without any reads as an empty list.
        bool HasTranslucentMeshes() const;
        bool ReadTranslucentMeshes(TArray<FEmbeddedMesh>& OutMeshes, FString& OutError);

        // The file's path (as given to Open).
        FString GetPath() const;

        struct FImpl;   // implementation detail (HarmonyFile.cpp)

    private:
        TUniquePtr<FImpl> Impl;
    };
}
