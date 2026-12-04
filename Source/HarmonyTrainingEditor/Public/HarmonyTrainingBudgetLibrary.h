// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

// The splat budget as the next training will use it (M3 design 2.1.2 and 2.1.5): the rig's typed Splat budget, else its
// options' cap_max, else the project default, and the graphics memory a training of that size holds. The rig's own part
// (the typed field, the effective options) is UHarmonyTrainingOptionsLibrary in HarmonyCapture; this library adds what
// needs the project settings and the trainer's layout.

#include "CoreMinimal.h"
#include "HarmonyCaptureRig.h"
#include "HarmonyTrainingOptions.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "HarmonyTrainingBudgetLibrary.generated.h"

/** Python: unreal.HarmonyTrainingBudgetLibrary. */
UCLASS()
class HARMONYTRAININGEDITOR_API UHarmonyTrainingBudgetLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    /** The budget the next training of these settings uses, and where it comes from: the rig's Splat budget (Setting,
        clamped as the training gets it), its options' cap_max (Options), or the project default (Default:
        UHarmonyTrainingSettings::GetDefaultSplatBudget). */
    UFUNCTION(BlueprintPure, Category="Harmony|Training Options")
    static int32 ResolveSplatBudget(const FHarmonyCaptureJobSettings& Settings, EHarmonySplatBudgetSource& OutSource);

    /** HarmonyTraining::EstimateTrainingStateBytes(ResolveSplatBudget(...)): the graphics memory the training's state holds
        at that budget (images and the sort's buffers not counted). 0 when the strategy the training gets (the project's
        options merged with the rig's) has no cap: anything but "mcmc". */
    UFUNCTION(BlueprintPure, Category="Harmony|Training Options")
    static int64 EstimateTrainingMemoryBytes(const FHarmonyCaptureJobSettings& Settings);

    /** True when the strategy the training of these settings gets is "mcmc", the one strategy the budget caps. */
    UFUNCTION(BlueprintPure, Category="Harmony|Training Options")
    static bool IsSplatBudgetUsed(const FHarmonyCaptureJobSettings& Settings);

    /** The graphics card's dedicated memory as the RHI reports it (GRHIGlobals.GpuInfo.DedicatedVideoMemory, else
        RHIGetTextureMemoryStats' DedicatedVideoMemory); 0 when not known (as under -nullrhi). The console variable
        Harmony.Training.GraphicsMemoryOverrideMB (0: off) replaces it for tests and fixtures. */
    UFUNCTION(BlueprintPure, Category="Harmony|Training Options")
    static int64 GetGraphicsMemoryBytes();
};
