// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HarmonyVariantSource.h"
#include "HarmonyLevelVariantSource.generated.h"

class UWorld;

/** One option of a sublevel variant set: the sublevels it shows. */
USTRUCT(BlueprintType)
struct HARMONYCAPTURE_API FHarmonySublevelVariantOption
{
    GENERATED_BODY()

    /** The option's name, for example Day. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Variants")
    FName Name;

    /** The sublevels this option shows (streaming levels of the capture's level). The set's other options' sublevels are
        hidden while it shows. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Variants")
    TArray<TSoftObjectPtr<UWorld>> Levels;

    /** The option is captured at its own exposure (a darker or brighter look, such as Dusk at EV100 7); off: the rig's. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Variants", meta=(InlineEditConditionToggle))
    bool bOwnExposure = false;

    /** The option's capture exposure (EV100), when bOwnExposure. Recorded in its lighting probe, so the splat applies it when
        the option shows. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Variants", meta=(EditCondition="bOwnExposure", UIMin="-2.0", UIMax="18.0"))
    float ExposureEV100 = 10.0f;
};

/** One sublevel variant set, for example TimeOfDay with Day and Dusk. */
USTRUCT(BlueprintType)
struct HARMONYCAPTURE_API FHarmonySublevelVariantSet
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Variants")
    FName Name;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Variants")
    TArray<FHarmonySublevelVariantOption> Options;
};

/**
 * 27 Nov 2026: options that show different sublevels of the level, the way an environment keeps its lighting looks (a base
 * level streaming a Day and a Dusk lighting level). Applying an option shows its sublevels in the editor and hides the
 * other options' ones; the capture renders the sublevels the editor shows (the job's Level Visibility tracks). The option
 * whose sublevels all show, and no other option's, is the set's current one. The Variant Manager can't do this: it changes
 * actors, not which levels are streamed in.
 */
UCLASS(meta=(DisplayName="Lighting Levels"))
class HARMONYCAPTURE_API UHarmonyLevelVisibilityVariantSource : public UHarmonyVariantSource
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Variants")
    TArray<FHarmonySublevelVariantSet> Sets;

    virtual TArray<FHarmonyCaptureVariantSet> GetVariantSets_Implementation(UObject* WorldContextObject) const override;
    virtual bool ApplyVariant_Implementation(UObject* WorldContextObject, FName SetName, FName OptionName) override;
    virtual bool GetOptionExposureEV100(FName SetName, FName OptionName, float& OutEV100) const override;
};
