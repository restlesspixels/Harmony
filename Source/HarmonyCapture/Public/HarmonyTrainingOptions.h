// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

// Typed training options (M3 engine work item 5, M3 design 2.1): the rig's Splat budget beside its Training Steps, and the
// one function that turns the rig's settings into the options a training gets (MakeEffectiveTrainingOptionsJson). Every
// place that hands options to a training, and every place that hashes them (the capture fingerprint's training group, the
// training hash on the splat record), goes through that function, so a rig with no Splat budget trains and hashes exactly
// as before. HarmonyCapture is a runtime module: nothing here trains or reads project settings (the project default
// budget and the memory estimate are in HarmonyTrainingEditor's UHarmonyTrainingBudgetLibrary).

#include "CoreMinimal.h"
#include "HarmonyCaptureRig.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "HarmonyTrainingOptions.generated.h"

namespace HarmonyTrainingOptions
{
    /** = HarmonyTraining::MaxSplats (65535 * 32): the largest splat count the training shaders handle. HarmonyCapture is a
        runtime module and can't include the uncooked-only trainer; HarmonyTrainingEditor static_asserts that they agree. */
    inline constexpr int32 MaxSplatBudget = 65535 * 32;
    /** Below this a typed budget is raised: a guard against a typo, not a capacity rule (M3 design 2.1.3, D35). */
    inline constexpr int32 MinSplatBudget = 10000;
    /** The trainer's option the budget is written to. */
    inline const TCHAR* const SplatBudgetKey = TEXT("cap_max");
}

/** Where a budget comes from: the project default, the rig's training options, or the rig's Splat budget
    (Python: unreal.HarmonySplatBudgetSource.DEFAULT, OPTIONS, SETTING). */
UENUM(BlueprintType)
enum class EHarmonySplatBudgetSource : uint8
{
    /** Neither the rig's Splat budget nor its training options set one: the project default applies. */
    Default,
    /** The rig's Training Options Json has a cap_max and its Splat budget is 0. */
    Options,
    /** The rig's Splat budget (above 0). */
    Setting
};

/** The rig's typed training options and a small JSON helper for the others (Python: unreal.HarmonyTrainingOptionsLibrary). */
UCLASS()
class HARMONYCAPTURE_API UHarmonyTrainingOptionsLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    // ---- the JSON helper (pure; an empty string is "no options") ----

    /** The number at Key of a JSON object (a number written as a string counts, as the trainer reads it). False when the
        JSON isn't an object or has no such number. */
    UFUNCTION(BlueprintPure, Category="Harmony|Training Options")
    static bool GetTrainingOptionNumber(const FString& OptionsJson, const FString& Key, double& OutValue);

    /** The options with Key set: replaced in place when it is there, added at the end when not; the other keys keep their
        order and values. Integers are written without a fraction. The result is condensed JSON. Invalid JSON (or JSON
        that isn't an object) comes back unchanged and OutError says why; OutError is empty otherwise. */
    UFUNCTION(BlueprintCallable, Category="Harmony|Training Options")
    static FString SetTrainingOptionNumber(const FString& OptionsJson, const FString& Key, double Value, FString& OutError);

    /** The options without Key; "" when nothing is left. Options without the key come back unchanged (byte for byte).
        Invalid JSON comes back unchanged and OutError says why. */
    UFUNCTION(BlueprintCallable, Category="Harmony|Training Options")
    static FString RemoveTrainingOption(const FString& OptionsJson, const FString& Key, FString& OutError);

    // ---- the typed settings ----

    /** The budget the settings ask for: ClampSplatBudget(SplatBudget) when SplatBudget is above 0 (Setting), else the
        options' cap_max rounded to a whole number, as it is (Options), else 0 (Default: the project default applies). */
    UFUNCTION(BlueprintPure, Category="Harmony|Training Options")
    static int32 GetSplatBudget(const FHarmonyCaptureJobSettings& Settings, EHarmonySplatBudgetSource& OutSource);

    /** 0 (or less) gives 0; otherwise clamped to [MinSplatBudget, MaxSplatBudget]. */
    UFUNCTION(BlueprintPure, Category="Harmony|Training Options")
    static int32 ClampSplatBudget(int32 Budget);

    /** What the trainer gets: TrainingOptionsJson with cap_max = ClampSplatBudget(SplatBudget) when SplatBudget is above
        0; otherwise TrainingOptionsJson exactly as it is. The one function every caller uses (M3 design 2.1.4). Options
        that aren't a JSON object come back as they are (the trainer reports them). */
    UFUNCTION(BlueprintPure, Category="Harmony|Training Options")
    static FString MakeEffectiveTrainingOptionsJson(const FHarmonyCaptureJobSettings& Settings);

    /** Sets SplatBudget (negative: 0) and removes cap_max from TrainingOptionsJson, so the typed value is the only one.
        No transaction, no notification: SetRigSplatBudget is the undoable edit of a rig. */
    static void SetSplatBudget(FHarmonyCaptureJobSettings& Settings, int32 Budget);

    /** SetSplatBudget on a rig's Capture settings as one undoable edit ("Set splat budget") with the rig's change
        notifications, as a Details panel edit (Python: set_rig_splat_budget). False with a reason for a null rig or a
        negative budget. */
    UFUNCTION(BlueprintCallable, Category="Harmony|Training Options")
    static bool SetRigSplatBudget(AHarmonyCaptureRig* Rig, int32 Budget, FString& OutError);
};
