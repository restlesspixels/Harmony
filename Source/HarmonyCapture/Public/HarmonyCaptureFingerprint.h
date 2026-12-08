// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "HarmonyCaptureFingerprint.generated.h"

/**
 * What a capture was made from, as one short hash per group of settings: a capture's manifest stores the fingerprint of
 * the rig that rendered it, and comparing it with the rig's fingerprint now says which kinds of settings changed since
 * (AHarmonyCaptureRig::GetCaptureFingerprint, UHarmonyCaptureFingerprintLibrary::DiffCaptureFingerprints).
 *
 * Each hash is "<schema>:<16 hex digits>" (CityHash64 of the group's canonical text); empty means unknown. The schema
 * number belongs to its group and only goes up when an existing entry of that group changes meaning: two hashes with
 * different schemas cannot be compared, which reads as unknown, never as changed.
 */
USTRUCT(BlueprintType)
struct HARMONYCAPTURE_API FHarmonyCaptureFingerprint
{
    GENERATED_BODY()

    /** Layout version of this struct (not of the groups: each hash carries its own schema). */
    UPROPERTY(BlueprintReadOnly, Category="Harmony|Capture")
    int32 Version = 1;

    /** The rig's transform and its include / exclude boxes. */
    UPROPERTY(BlueprintReadOnly, Category="Harmony|Capture")
    FString VolumesHash;

    /** The sampling pattern, the settings of that pattern only, the custom views and the shot set. */
    UPROPERTY(BlueprintReadOnly, Category="Harmony|Capture")
    FString SamplingHash;

    /** FOV, resolution, temporal samples, exposure and lens effects. */
    UPROPERTY(BlueprintReadOnly, Category="Harmony|Capture")
    FString CameraHash;

    /** The excluded actors (by name), the exclude tag and the capture radius. */
    UPROPERTY(BlueprintReadOnly, Category="Harmony|Capture")
    FString ExclusionsHash;

    /** The lighting probe, shadow proxy and floor reflection settings. */
    UPROPERTY(BlueprintReadOnly, Category="Harmony|Capture")
    FString LightingHash;

    /** Training steps and options (UHarmonyCaptureFingerprintLibrary::HashTrainingSettings). */
    UPROPERTY(BlueprintReadOnly, Category="Harmony|Capture")
    FString TrainingHash;

    /** The option every variant set of the rig's variant source shows. */
    UPROPERTY(BlueprintReadOnly, Category="Harmony|Capture")
    FString VariantsHash;

    /** Every shot's world position and rotation, in shot order (no FOV: that is in the camera group). */
    UPROPERTY(BlueprintReadOnly, Category="Harmony|Capture")
    FString PosesHash;

    UPROPERTY(BlueprintReadOnly, Category="Harmony|Capture")
    int32 NumShots = 0;

    /** Variant set -> the option the scene showed, from the rig's variant source (what VariantsHash is made of). */
    UPROPERTY(BlueprintReadOnly, Category="Harmony|Capture")
    TMap<FName, FName> VariantState;

    /** True when no group has a hash (a capture from before fingerprints, or a default-constructed struct). */
    bool IsEmpty() const
    {
        return VolumesHash.IsEmpty() && SamplingHash.IsEmpty() && CameraHash.IsEmpty() && ExclusionsHash.IsEmpty()
            && LightingHash.IsEmpty() && TrainingHash.IsEmpty() && VariantsHash.IsEmpty() && PosesHash.IsEmpty();
    }
};

/** Comparing and storing capture fingerprints (Python: unreal.HarmonyCaptureFingerprintLibrary). */
UCLASS()
class HARMONYCAPTURE_API UHarmonyCaptureFingerprintLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    /** The groups whose hashes differ, from: volumes, sampling, camera, exclusions, lighting, training, variants, poses
        (in that order). A group that is empty on either side, or whose two hashes have different schemas, is unknown
        and is not listed. */
    UFUNCTION(BlueprintPure, Category="Harmony|Capture")
    static TArray<FString> DiffCaptureFingerprints(const FHarmonyCaptureFingerprint& A, const FHarmonyCaptureFingerprint& B);

    /** DiffCaptureFingerprints, and also the groups that cannot be compared (empty on either side, or different schemas). */
    UFUNCTION(BlueprintPure, Category="Harmony|Capture")
    static void CompareCaptureFingerprints(const FHarmonyCaptureFingerprint& A, const FHarmonyCaptureFingerprint& B,
        TArray<FString>& OutChanged, TArray<FString>& OutUnknown);

    /** {version, volumes, sampling, camera, exclusions, lighting, training, variants, poses, num_shots,
        variant_state: {set: option}} on one line (what a capture's manifest stores under "fingerprint"). */
    UFUNCTION(BlueprintPure, Category="Harmony|Capture")
    static FString CaptureFingerprintToJson(const FHarmonyCaptureFingerprint& Fingerprint);

    /** Reads CaptureFingerprintToJson's text. A missing key leaves its field empty (unknown). False when Json is not a
        JSON object (Out is then an empty fingerprint). */
    UFUNCTION(BlueprintPure, Category="Harmony|Capture")
    static bool CaptureFingerprintFromJson(const FString& Json, FHarmonyCaptureFingerprint& Out);

    /** The training group's hash of a step count and trainer options. OptionsJson that parses as a JSON object is
        compared by content (whitespace and key order do not matter; no options and {} are the same); anything else by
        its trimmed text. The rig and the training subsystem both use this, so their hashes compare exactly. */
    UFUNCTION(BlueprintPure, Category="Harmony|Capture")
    static FString HashTrainingSettings(int32 Steps, const FString& OptionsJson);
};
