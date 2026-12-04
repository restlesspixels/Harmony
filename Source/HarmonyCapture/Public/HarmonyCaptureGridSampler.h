// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "HarmonyCaptureGridSampler.generated.h"

class AHarmonyCaptureRig;
class UHarmonyCaptureBoundsComponent;

/**
 * Grid camera sampler of AHarmonyCaptureRig (port of RotorSplatRenderTools' UGridCameraSampler): one marker every
 * GridSpacing cm over each include box, in the box's local frame, from -extent upwards, skipping exclude boxes.
 */
UCLASS()
class HARMONYCAPTURE_API UHarmonyCaptureGridSampler : public UObject
{
    GENERATED_BODY()

public:
    /** Replaces the rig's markers; returns the number spawned. The rig's markers are cleared first, before any early
        return (M4, M0 audit bug 7): with no include box, or an invalid spacing, the rig is left with no markers. Each
        marker's SourceVolume is the index of its box in AddVolumes (the rig's IncludeBounds). */
    int32 SpawnGridComponents(AHarmonyCaptureRig* InCaptureRig, float GridSpacing, TArray<UHarmonyCaptureBoundsComponent*> AddVolumes, TArray<UHarmonyCaptureBoundsComponent*> RemoveVolumes);

private:
    void ClearPreviousLocations();
    int32 SpawnComponentsInVolume(UHarmonyCaptureBoundsComponent* Volume, int32 VolumeIndex, float GridSpacing, const TArray<UHarmonyCaptureBoundsComponent*>& RemoveVolumes);
    bool IsPointInsideRemoveVolumes(const FVector& Point, const TArray<UHarmonyCaptureBoundsComponent*>& RemoveVolumes);
    void SpawnComponentAtPoint(const FVector& Point, int32 VolumeIndex);
    bool ValidatePoint(const FVector& Point, TArray<UHarmonyCaptureBoundsComponent*> AddVolumes, TArray<UHarmonyCaptureBoundsComponent*> RemoveVolumes, float GridSpacing);

    UPROPERTY()
    TObjectPtr<AHarmonyCaptureRig> CaptureRig;
};
