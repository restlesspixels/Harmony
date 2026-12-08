// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "HarmonyCaptureBoundsComponent.generated.h"

class AHarmonyCaptureRig;

/**
 * An include or exclude box of an AHarmonyCaptureRig (port of RotorSplatRenderTools' UCaptureBoundsComponent). The rig
 * attaches it to its root, colours it (include green, exclude red) and places it at BoundsLocation relative to the rig.
 *
 * M4 (engine work item 10): BoundsLocation stays the stored place (D43), and every move of the component itself writes
 * it: the viewport gizmo (PostEditComponentMove), the box's own Details transform (RelativeLocation) and
 * set_editor_property("relative_location", ...) from Python. Once a move ends the rig places its cameras again, in the
 * same undo step. A raw set_relative_location() from a script calls no editor hook: scripts use
 * AHarmonyCaptureRig::SetCaptureVolumeTransform instead.
 */
UCLASS()
class HARMONYCAPTURE_API UHarmonyCaptureBoundsComponent : public UBoxComponent
{
    GENERATED_BODY()

public:
    /** Location relative to the owning capture rig, allowing each bounds entry to be positioned independently. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shape", meta=(DisplayName="Location"))
    FVector BoundsLocation = FVector::ZeroVector;

    /** 1 Dec 2026: a camera area's own rows of camera positions across its width, depth and height (the Rows
        pattern; an include box). 0 on an axis: the rig's rule for it (Row Spacing, else Rows Per Axis), so an area made
        before this keeps its cameras (AHarmonyCaptureRig::GetRowsForArea). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shape", meta=(ClampMin="0", UIMin="0", ClampMax="200"))
    FIntVector Rows = FIntVector::ZeroValue;

    /** Called by the rig for each of its boxes on every regenerate and rig edit: puts the component at BoundsLocation
        and records the relative transform the rig's cameras are placed from. */
    void Setup(AHarmonyCaptureRig* InCaptureRig);

    /** The rig this box was last set up by (null before its first Setup). */
    AHarmonyCaptureRig* GetCaptureRig() const { return CaptureRig; }

    /** Whether WorldPoint is inside this box, grown by WorldMargin cm on every side: the exact world axis-aligned test of
        before M4 for a box whose axes are the world's, the box's own rotated shape otherwise (M0 bug 3). Strict, as
        FBox::IsInside: a point on a face is outside. */
    bool ContainsPoint(const FVector& WorldPoint, double WorldMargin = 0.0) const;

    /** Every local axis of the box's world transform lies along a world axis (rotations of 0, 90, 180 or 270 degrees,
        the rig's rotation included), within 1e-9. */
    UFUNCTION(BlueprintPure, Category="Shape")
    bool IsAxisAligned() const;

    /** Full size in cm: 2 x the unscaled extent x |the component's world scale|. */
    UFUNCTION(BlueprintPure, Category="Shape")
    FVector GetFullSize() const;

    /** Registered (spawn, map load, duplication): the sampled transform starts as the transform the box has, which is
        the one its saved markers were placed from, so the first rig move after a load places no camera again. Only the
        first registration sets it: later ones (a re-register during an edit or a construction-script rerun) keep the
        transform the cameras were really placed from. */
    virtual void OnRegister() override;

#if WITH_EDITOR
    /** A move of the component itself (the viewport gizmo, the element framework): BoundsLocation follows it; once the
        move ends, the rig places its cameras again when the box's relative transform changed (not when the whole rig
        moved). */
    virtual void PostEditComponentMove(bool bFinished) override;
    /** Undo and redo restore the transform and the markers together: the sampled transform takes the restored one. */
    virtual void PostEditUndo() override;
    virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
    /** Deleted from the component tree or with Delete in the viewport: the rig drops it from its list and places its
        cameras again. Nothing during garbage collection, the rig's own destruction, undo and redo, or in a game world. */
    virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;

protected:
    UPROPERTY()
    TObjectPtr<AHarmonyCaptureRig> CaptureRig;

private:
    /** The relative transform the rig last placed cameras from. Transient, so it is set on every path that can make it
        stale: Setup (every regenerate and rig edit), the first OnRegister (load, spawn, duplication) and PostEditUndo. */
    FTransform SampledRelativeTransform = FTransform::Identity;
    /** SampledRelativeTransform has been set at least once since this object was made or loaded. */
    bool bHasSampledTransform = false;
    /** A move of the box itself is under way (a drag that left SampledRelativeTransform), so every frame keeps
        BoundsLocation in step even when the drag comes back to where it started. */
    bool bOwnMoveInProgress = false;

    void RecordSampledTransform();
};
