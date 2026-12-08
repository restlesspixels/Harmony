// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HarmonyCaptureFingerprint.h"
#include "HarmonyVariantSource.h"
#include "HarmonyCaptureRig.generated.h"

class UCineCameraComponent;
class UHarmonyCaptureSampleMarker;
class UHarmonyCaptureBoundsComponent;
class UHarmonyCaptureGridSampler;
class UHarmonyCaptureRadialSampler;

/** How far from the world origin a capture trains (Python: unreal.HarmonyCaptureRadiusMode.PROJECT_DEFAULT ...). */
UENUM(BlueprintType)
enum class EHarmonyCaptureRadiusMode : uint8
{
    /** Project Settings > Plugins > Harmony Training (bTrainToInfinity / DefaultCaptureRadiusMeters). */
    ProjectDefault,
    /** Train everything the cameras see, however far (sky and distant scenery become splats). */
    Infinite,
    /** CaptureRadiusMeters from the world origin: pixels showing anything farther (and the sky) are masked out of the
        loss, no init point is placed there, and splats that drift beyond it are removed. UE draws its own sky / scenery
        behind the splats at runtime. */
    Custom
};

/** Which shots the rig's ShotIndex walks (Python: unreal.HarmonyCaptureShotSet.ALL ...).
    27 Nov 2026: the added views (CustomViews) are no longer part of a capture of the pattern: they are rendered on their
    own and trained into the splat by Train added views (UHarmonyCaptureJobSubsystem::TrainAddedViews), which sets
    CustomViewsOnly while it renders. All and SamplesOnly both mean the pattern's shots. */
UENUM(BlueprintType)
enum class EHarmonyCaptureShotSet : uint8
{
    /** The pattern's shots (the added views are trained in on their own: Train added views). */
    All,
    /** The pattern's shots (as All). */
    SamplesOnly,
    /** Only the added views (what Train added views renders). */
    CustomViewsOnly
};

/** How a capture locks its exposure (every view must share one exposure, or auto-exposure changes are learned as colour). */
UENUM(BlueprintType)
enum class EHarmonyCaptureExposure : uint8
{
    /** Use the scene's own exposure if an unbound post process volume already locks it (Min = Max, or Manual with
        Apply Physical Camera Exposure off) and no volume has an exposure compensation curve; when the scene is
        otherwise fixed (a curve, or Manual with the physical camera on) lock at the EV100 the viewport shows; with no
        lock at all, lock at ExposureEV100. */
    Auto,
    /** Always lock at ExposureEV100. */
    Locked,
    /** Leave the scene's exposure alone (only if you know it is fixed). */
    Scene
};

/** The rig's capture-and-train settings (defaults suit most scenes). */
/** Whether a variant option keeps a lighting probe of its own. */
UENUM(BlueprintType)
enum class EHarmonyVariantProbeStore : uint8
{
    /** Keep it when the option's lighting differs from the base's by more than the capture's noise (a time of day does;
        a paint colour mostly does not). Otherwise the option stores none and uses the base's probe. */
    Auto,
    /** Always keep the option's own probe. */
    AlwaysStore,
    /** Never: the option uses the base's probe. */
    NeverStore
};

/** Whether a capture bakes the floor's material so that a Harmony actor can reflect a vehicle in it. */
UENUM(BlueprintType)
enum class EHarmonyFloorReflectionBake : uint8
{
    /** Bake it when a reflection would show: when enough of the floor within a few metres of the stand is smooth enough
        (low roughness), weighted by its reflectance. A polished floor or a wet road: yes; gravel, dirt, grass: no. The
        capture log and lighting_probe.json give the numbers. */
    Auto,
    /** Always bake it. */
    Always,
    /** Never: no reflections, no extra data. */
    Never
};

/** How hard the editor trains (M5 design 2.1, D93): the training's share of each editor frame. */
UENUM(BlueprintType)
enum class EHarmonyTrainingPace : uint8
{
    /** The editor stays responsive: training gets what is left of a 33 ms frame. */
    Smooth UMETA(DisplayName="Keep editor smooth"),
    /** Training takes every frame it can; the editor responds slowly meanwhile. */
    Fastest UMETA(DisplayName="Train fastest")
};

/** The lighting probe rule of one variant option (an option that is not listed: Auto). */
USTRUCT(BlueprintType)
struct HARMONYCAPTURE_API FHarmonyVariantProbeOverride
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture")
    FName Set;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture")
    FName Option;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture")
    EHarmonyVariantProbeStore Store = EHarmonyVariantProbeStore::Auto;
};

USTRUCT(BlueprintType)
struct HARMONYCAPTURE_API FHarmonyCaptureJobSettings
{
    GENERATED_BODY()

    /** Splat asset the training writes. Empty: <map's content root>/Splats/SPL_<map name>. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture")
    FString OutputAsset;

    /** Square size of each shot, rendered and saved: the training images (and depth, masks...) are this size. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture", meta=(ClampMin="256", ClampMax="4096"))
    int32 Resolution = 1024;

    /** Temporal samples per shot (the pose does not move: more samples settle Lumen / denoise). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture", AdvancedDisplay, meta=(ClampMin="1", ClampMax="64"))
    int32 TemporalSamples = 8;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture")
    EHarmonyCaptureExposure Exposure = EHarmonyCaptureExposure::Auto;

    /** Locked exposure (EV100): interiors ~6-9, overcast ~11-12, sun ~13-15. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture", meta=(EditCondition="Exposure != EHarmonyCaptureExposure::Scene"))
    float ExposureEV100 = 10.5f;

    /** Bloom, vignette, flares, fringe, grain and motion blur off during the capture (they change from view to view). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture", AdvancedDisplay)
    bool bDisableLensEffects = true;

    // 7 Dec 2026: transparent-mesh mode. Static meshes with a material slot whose blend mode is neither Opaque nor Masked are
    // hidden while the views render (HarmonyTranslucentMeshes::GatherComponents); the capture records them in its dataset
    // manifest ("translucent_meshes"), Export (.harmony, Transparent meshes) bakes them to GLB, and a Harmony actor shows them
    // with the splat (UHarmonyTranslucentMeshComponent).
    /** Hides glass and other see-through meshes while the views render, so the splat learns what is behind them. Export's
        Transparent meshes option then carries them in the .harmony file as meshes. Excluded actors, skeletal meshes, effects
        and spline meshes are not hidden. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture")
    bool bHideTranslucentMeshes = false;

    /** Also capture the scene's lighting from the rig's origin (a 360 degree HDR probe): the trained asset carries it,
        one per variant option too, and a Harmony actor lights the level with it (a vehicle put into the splat gets the
        scene's own lighting). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture")
    bool bCaptureLightingProbe = true;

    /** Width of the lighting probe's long-lat image (the height is half). 2048 keeps reflections on glossy paint sharp
        (the Harmony actor's sky light filters it at 512 a face); 1024 is plenty for lighting alone at a quarter of the
        size, 4096 is four times it. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture", AdvancedDisplay, meta=(ClampMin="128", ClampMax="4096", EditCondition="bCaptureLightingProbe"))
    int32 LightingProbeResolution = 2048;

    /** Height (cm) of the lighting probe above the rig's origin: where the lit object will stand. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture", AdvancedDisplay, meta=(EditCondition="bCaptureLightingProbe"))
    float LightingProbeHeight = 120.0f;

    /** With the lighting probe, also capture the ground around the rig's origin from above (a heightfield, 24 m square)
        and measure the sun's share of its light: a Harmony actor uses them to let the splats catch the shadows of what
        is put into the environment. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture", AdvancedDisplay, meta=(EditCondition="bCaptureLightingProbe"))
    bool bCaptureShadowProxy = true;

    /** With the lighting probe, also bake the floor's material around the rig's origin (roughness, specular, metallic,
        from above, over the shadow proxy's square) so that a Harmony actor reflects a vehicle in a shiny floor. Auto:
        only when a reflection would show (a polished floor, a wet road; not gravel or dirt). Variants share it. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture", AdvancedDisplay, meta=(EditCondition="bCaptureLightingProbe"))
    EHarmonyFloorReflectionBake FloorReflection = EHarmonyFloorReflectionBake::Auto;

    /** Bake Variants: per variant option, whether it keeps a lighting probe of its own. An option that is not listed is
        Auto: its probe is kept only when it differs from the base's by more than the capture's noise (the log has the
        numbers of every option). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture", AdvancedDisplay, meta=(EditCondition="bCaptureLightingProbe"))
    TArray<FHarmonyVariantProbeOverride> VariantLightingProbes;

    /** Training steps (0: Project Settings > Harmony Training default). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture", meta=(ClampMin="0"))
    int32 TrainingSteps = 0;

    // The MCMC strategy's cap. 0: the training options' cap_max, else the project default (Project Settings > Harmony
    // Training). A larger value set from code is clamped to 2,097,120. A new capture's seed is capped at it too when the
    // strategy is MCMC. Set it from code with UHarmonyTrainingOptionsLibrary::SetRigSplatBudget (one undo step; it also
    // removes cap_max from TrainingOptionsJson so there is one value). The ToolTip below is the user's text (M3 design 1.4 F).
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture", meta=(ClampMin="0", ClampMax="2097120", UIMin="100000", UIMax="2097120",
        ToolTip="The most splats the training may grow to. More splats hold more detail and take more graphics memory and disk. Empty uses the project's default."))
    int32 SplatBudget = 0;

    /** M5 (design 2.1, D93): how hard the editor trains. Not part of the capture fingerprint (it changes how fast, not
        what is trained). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture", meta=(DisplayName="Training speed",
        ToolTip="Keep editor smooth trains in what is left of each frame. Train fastest finishes sooner and makes the editor slow meanwhile."))
    EHarmonyTrainingPace TrainingPace = EHarmonyTrainingPace::Smooth;

    /** Extra trainer options (JSON) over the project defaults. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture", AdvancedDisplay)
    FString TrainingOptionsJson;

    /** Bake Variants: keep the Output Asset and this rig's last base capture, and only capture and bake the options
        (to add or redo options). Only while the base look of the scene is unchanged since that capture. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture", AdvancedDisplay)
    bool bReuseBaseForVariants = false;

    /** Bake Variants: training steps per option, from the base splat (a fifth SH-only warm-up, then the splats whose
        opacity / position / shape the option needs are unlocked for the rest). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture", AdvancedDisplay, meta=(ClampMin="1000"))
    int32 VariantTrainingSteps = 25000;

    /** Train added views: the steps of the short training that adds the rig's added views to the splat (from the splat
        as it is, on its capture plus the added views). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture", meta=(ClampMin="500", ClampMax="200000", UIMin="1000", UIMax="50000"))
    int32 AddedViewsTrainingSteps = 10000;

    /** Bake Variants: a point joins an option's delta when its colour moves more than this (0..1). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture", AdvancedDisplay, meta=(ClampMin="0.0", ClampMax="0.5"))
    float VariantThreshold = 0.01f;

    // Editor only (not cooked), so it cannot be Blueprint-exposed: UHT rejects that on a struct member. Python reads
    // and writes it as capture.working_directory. Not part of the capture fingerprint.
#if WITH_EDITORONLY_DATA
    /** Folder for this rig's captures (renders, camera data, manifests). Empty: the project's Dataset Cache Root.
        Relative paths are relative to the project folder; prefer those. The data is disposable and regenerable:
        keep it out of Content/ and out of source control. */
    UPROPERTY(EditAnywhere, Category="Capture", AdvancedDisplay)
    FString WorkingDirectory;

    /** M5 (design 1.3, 2.1, D82): the folder Retrain trains from instead of this rig's own capture. Editor only, like
        WorkingDirectory (Python: capture.training_source.path); not part of the capture fingerprint. Relative paths are
        relative to the project folder. Capture and train and the one-go job ignore it: they capture. */
    UPROPERTY(EditAnywhere, Category="Capture", meta=(DisplayName="Train from",
        ToolTip="A folder of images and COLMAP data to train from. Empty: this rig's own capture."))
    FDirectoryPath TrainingSource;
#endif
};

/** An added view: one camera where the splat needs more training data (the Harmony panel's Add view takes the viewport's
    camera). Rendered and trained into the splat by Train added views, not by a capture of the pattern. */
USTRUCT(BlueprintType)
struct HARMONYCAPTURE_API FHarmonyCaptureCustomView
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Custom View")
    FString Label;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Custom View")
    bool bEnabled = true;

    /** Camera position and orientation (world). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Custom View")
    FVector Location = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Custom View")
    FRotator Rotation = FRotator::ZeroRotator;

    /** The view has its own field of view (FOV below); otherwise it uses the rig's, as every other shot. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Custom View", meta=(InlineEditConditionToggle))
    bool bOwnFOV = false;

    /** Horizontal field of view in degrees (the shot is square, so vertical too), when bOwnFOV. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Custom View", meta=(EditCondition="bOwnFOV", ClampMin="5.0", ClampMax="170.0"))
    float FOV = 90.0f;

    /** The view is in the splat: Train added views trained it in since the splat was last trained from a capture. Set by
        the job; a new view, and every view after a Train or Retrain, is not. */
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category="Custom View")
    bool bTrained = false;

    /** Extra cameras on a ring around the view (perpendicular to its forward axis), all aimed at the same focus point.
        0 (the default) = the view only. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Custom View", AdvancedDisplay, meta=(ClampMin="0", ClampMax="64"))
    int32 ClusterSize = 0;

    /** Ring radius (cm). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Custom View", AdvancedDisplay, meta=(ClampMin="0.0"))
    float ClusterRadius = 30.0f;

    /** Distance (cm) along the view's forward axis of the point the ring cameras look at. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Custom View", AdvancedDisplay, meta=(ClampMin="10.0"))
    float FocusDistance = 400.0f;
};

/** One box of the rig (an include or exclude box), as the panel and scripts see it (AHarmonyCaptureRig::GetCaptureVolumes).
    Location and Rotation are relative to the rig, as BoundsLocation and the component's RelativeRotation are. */
USTRUCT(BlueprintType)
struct HARMONYCAPTURE_API FHarmonyCaptureVolumeInfo
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Camera Locations")
    TObjectPtr<UHarmonyCaptureBoundsComponent> Box;

    /** An exclude box (ExcludeBounds), else an include box (IncludeBounds). */
    UPROPERTY(BlueprintReadOnly, Category="Camera Locations")
    bool bExclude = false;

    /** The box's index within its own array. */
    UPROPERTY(BlueprintReadOnly, Category="Camera Locations")
    int32 Index = 0;

    /** Full size in cm (UHarmonyCaptureBoundsComponent::GetFullSize: twice the extent, times the world scale). */
    UPROPERTY(BlueprintReadOnly, Category="Camera Locations")
    FVector Size = FVector::ZeroVector;

    /** BoundsLocation: relative to the rig, in cm. */
    UPROPERTY(BlueprintReadOnly, Category="Camera Locations")
    FVector Location = FVector::ZeroVector;

    /** The component's RelativeRotation: relative to the rig. */
    UPROPERTY(BlueprintReadOnly, Category="Camera Locations")
    FRotator Rotation = FRotator::ZeroRotator;

    /** Every axis of the box's world transform lies along a world axis (UHarmonyCaptureBoundsComponent::IsAxisAligned):
        false for a box turned by its own rotation or the rig's. */
    UPROPERTY(BlueprintReadOnly, Category="Camera Locations")
    bool bAxisAligned = true;

    /** Include boxes: the camera positions placed from this box (markers whose SourceVolume is its index). Exclude boxes:
        0. -1 when not known (markers placed by a build before M4, until the cameras are placed again). */
    UPROPERTY(BlueprintReadOnly, Category="Camera Locations")
    int32 Positions = -1;

    /** The shots of those positions (0 for an exclude box, and for every box with ShotSet CustomViewsOnly); -1 when not
        known. The include boxes' shots add up to the rig's sample shots (CountShots() without the custom views). */
    UPROPERTY(BlueprintReadOnly, Category="Camera Locations")
    int32 Shots = -1;
};

UENUM(BlueprintType)
enum class EHarmonyCaptureSamplingPattern : uint8
{
    /** One position every GridSpacing cm (the original rig; shots: NumberOfYawSteps x NumberOfPitchSteps). */
    Grid,
    Radial,
    /** A set number of rows along each axis of every include box, spread edge to edge, each position jittered inside
        its cell; per position RowsYawSteps yaws (random start) at each of RowsTilts, outer rows looking inward. */
    Rows UMETA(DisplayName="Rows (jittered)")
};

/**
 * Gaussian-splat capture rig: a square-filmback cine camera that visits every camera sample in turn as the Sequencer
 * keys ShotIndex 0 .. TotalShots-1 (one pose per output frame).
 *
 * A port of RotorSplatRenderTools' ASpatialCaptureRig with identical behaviour: the same settings give the same marker
 * positions and the same camera pose for every ShotIndex, bit for bit (Scripts/EnvGen/compare_rig_poses.py checks it).
 * Property names match the Rotor rig so the build scripts read the same; only the class names differ.
 *
 * Sample layout per location (marker): shot 0 looks straight up (pitch +90), the last shot straight down (pitch -90),
 * the shots between run over NumberOfYawSteps yaws for each of the NumberOfPitchSteps-2 inner pitches.
 */
UCLASS(HideCategories=("Rendering", "Physics", "Tags", "AssetUserData", "Activation", "Navigation", "Replication", "Collision", "HLOD", "Networking", "Actor", "Input", "LOD", "LevelInstance"))
class HARMONYCAPTURE_API AHarmonyCaptureRig : public AActor
{
    GENERATED_BODY()

public:
    AHarmonyCaptureRig();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<USceneComponent> RootSceneComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<UCineCameraComponent> MainCamera;

    /** Continuous Sequencer input. It is never overwritten by derived/clamped state. */
    UPROPERTY(Interp, EditAnywhere, BlueprintReadWrite, BlueprintSetter=SetShotIndex, Category="Camera Shot", meta=(ClampMin="0", UIMin="0"))
    float ShotIndex = 0.0f;

    /** Rounded and clamped camera pose used by the rig. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera Shot")
    int32 ResolvedShotIndex = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera Rotation", meta=(ClampMin="1", UIMin="1"))
    int32 NumberOfYawSteps = 8;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera Rotation", meta=(ClampMin="2", UIMin="2"))
    int32 NumberOfPitchSteps = 5;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera Shot")
    int32 LocationIndex = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera Shot")
    int32 YawIndex = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera Shot")
    int32 PitchIndex = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera Shot")
    int32 TotalShots = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera Locations")
    EHarmonyCaptureSamplingPattern SamplingPattern = EHarmonyCaptureSamplingPattern::Grid;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera Locations")
    bool bShowCameraSampleMarkers = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera Locations", meta=(EditConditionHides, EditCondition="SamplingPattern == EHarmonyCaptureSamplingPattern::Grid", ClampMin="1.0", UIMin="1.0"))
    float GridSpacing = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera Locations", meta=(EditConditionHides, EditCondition="SamplingPattern == EHarmonyCaptureSamplingPattern::Radial", ClampMin="1", UIMin="1"))
    int32 RadialHeightSteps = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera Locations", meta=(EditConditionHides, EditCondition="SamplingPattern == EHarmonyCaptureSamplingPattern::Radial", ClampMin="1", UIMin="1", ClampMax="360", UIMax="360"))
    int32 RadialAngleSteps = 10;

    // ---- Rows sampling (13 Nov 2026): rows per axis, jittered cells, few shots per position ----

    /** Rows of camera positions along each axis of every include box (X, Y, Z in the box's frame), spread edge to edge:
        3 gives one row on each face and one in the middle. Resizing the box changes the spacing, not the camera count. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera Locations", meta=(EditConditionHides, EditCondition="SamplingPattern == EHarmonyCaptureSamplingPattern::Rows", ClampMin="1", UIMin="1"))
    FIntVector RowsPerAxis = FIntVector(9, 9, 5);

    /** 27 Nov 2026: when an axis is above 0, the rows along it follow from each box's size: one row every this many cm
        (at least one; edge to edge, as Rows Per Axis), so boxes of different sizes get the same density and a large
        building can be covered room by room. 0 on an axis: Rows Per Axis's count on it. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera Locations", meta=(EditConditionHides, EditCondition="SamplingPattern == EHarmonyCaptureSamplingPattern::Rows", ClampMin="0", UIMin="0", Units="cm"))
    FVector RowSpacing = FVector::ZeroVector;

    /** The rows of an include box along each axis: RowsPerAxis, or from its full size (cm) where RowSpacing is set. */
    FIntVector GetRowsForBox(const FVector& FullSize) const;
    /** 1 Dec 2026: the rows a camera area gets: its own Rows on each axis where set (above 0), else GetRowsForBox of its
        full size. */
    FIntVector GetRowsForArea(const UHarmonyCaptureBoundsComponent* Box) const;

    /** How far each position may move from its row point, as a fraction of the row spacing: 0 = a regular grid, 1 =
        anywhere in its cell. Positions never leave the box (the edge rows only move inward). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera Locations", meta=(EditConditionHides, EditCondition="SamplingPattern == EHarmonyCaptureSamplingPattern::Rows", ClampMin="0.0", ClampMax="1.0", UIMin="0.0", UIMax="1.0"))
    float RowJitter = 1.0f;

    /** Seed of the jitter and the start yaws. The same seed and settings give the same poses (variant captures need
        the base's exact poses). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera Locations", meta=(EditConditionHides, EditCondition="SamplingPattern == EHarmonyCaptureSamplingPattern::Rows"))
    int32 RandomSeed = 1;

    /** A position that would sit inside scene geometry is drawn again inside its cell (and dropped if no free spot is
        found). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera Locations", meta=(EditConditionHides, EditCondition="SamplingPattern == EHarmonyCaptureSamplingPattern::Rows"))
    bool bAvoidGeometry = true;

    /** Rows: positions, shots and an estimate of the capture time (read only). */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera Locations", meta=(EditConditionHides, EditCondition="SamplingPattern == EHarmonyCaptureSamplingPattern::Rows"))
    FString RowsSummary;

    /** Rows: yaws per tilt at every position, evenly spaced. 5 at FOV 90 overlaps neighbours by 18 degrees. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera Rotation", meta=(EditConditionHides, EditCondition="SamplingPattern == EHarmonyCaptureSamplingPattern::Rows", ClampMin="1", UIMin="1"))
    int32 RowsYawSteps = 5;

    /** Rows: camera tilts in degrees (+ looks up). -60 / 0 / +60 with FOV 90 covers the whole sphere. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera Rotation", meta=(EditConditionHides, EditCondition="SamplingPattern == EHarmonyCaptureSamplingPattern::Rows"))
    TArray<float> RowsTilts = { -60.0f, 0.0f, 60.0f };

    /** Rows: every position starts its yaws at a random angle, so frame edges do not line up across positions. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera Rotation", meta=(EditConditionHides, EditCondition="SamplingPattern == EHarmonyCaptureSamplingPattern::Rows"))
    bool bRandomStartYaw = true;

    /** Rows: the bottom row (near the floor) skips downward tilts, so it looks out along the floor. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera Rotation", meta=(EditConditionHides, EditCondition="SamplingPattern == EHarmonyCaptureSamplingPattern::Rows"))
    bool bSkipDownTiltsOnBottomRow = true;

    /** Rows: the top row skips upward tilts. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera Rotation", meta=(EditConditionHides, EditCondition="SamplingPattern == EHarmonyCaptureSamplingPattern::Rows"))
    bool bSkipUpTiltsOnTopRow = true;

    /** Rows: positions on the box's outer rows (X or Y) keep only shots heading within this many degrees of the box
        centre (where the product stands): they look in and across, not out of the scene. 180 = keep every shot. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera Rotation", meta=(EditConditionHides, EditCondition="SamplingPattern == EHarmonyCaptureSamplingPattern::Rows", ClampMin="0.0", ClampMax="180.0", UIMin="0.0", UIMax="180.0"))
    float OuterRowsInwardCone = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera Rotation", meta=(ClampMin="1.0", ClampMax="170.0"))
    float FOV = 90.0f;

    /** Generated marker components. Serialized so the rig remains usable after reopening a map. Not shown in the Details
        panel (M2 stage I): components are instanced, so a visible array made the Details panel build every property of
        every marker (hundreds of components), about 14 s on each selection of the rig. Scripts still read it
        (BlueprintReadOnly), and the components stay listed in the Details panel's component tree. */
    UPROPERTY(BlueprintReadOnly, Category="Camera Locations")
    TArray<UHarmonyCaptureSampleMarker*> CameraSampleMarkers;

    UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category="Camera Locations")
    TArray<UHarmonyCaptureBoundsComponent*> IncludeBounds;

    UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category="Camera Locations")
    TArray<UHarmonyCaptureBoundsComponent*> ExcludeBounds;

    // ---- Volumes (M4, engine work item 10 and G36) ----
    //
    // One function per edit. In the editor each opens its own transaction (or joins the one that is open), so the panel,
    // the viewport, Python and Blueprint make the same change and undo it in one step; each places the cameras again in
    // that transaction. Every Location and Rotation these functions take or return is relative to the rig, as
    // BoundsLocation and the component's RelativeRotation are: a caller with a world point converts it with
    // GetActorTransform().InverseTransformPosition, and a box that should line up with the rig passes a zero rotation.
    // Scripts move a box with SetCaptureVolumeTransform (or set_editor_property("relative_location", ...)), not a raw
    // set_relative_location, which calls no editor hook.

    /** Adds an include box (bExclude false) or an exclude box at Location and Rotation (relative to the rig) with the
        unscaled half size Extent (cm), named HarmonyVolume_<n>, and places the cameras again. Null when an axis of
        Extent is not positive. */
    UFUNCTION(BlueprintCallable, Category="Camera Locations")
    UHarmonyCaptureBoundsComponent* AddCaptureVolume(bool bExclude, FVector Location, FVector Extent, FRotator Rotation);

    /** Deletes Box (one of this rig's boxes) and places the cameras again. False when Box isn't this rig's. */
    UFUNCTION(BlueprintCallable, Category="Camera Locations")
    bool RemoveCaptureVolume(UHarmonyCaptureBoundsComponent* Box);

    /** Moves Box between IncludeBounds and ExcludeBounds (to the end of the other list), keeping the component, its place,
        size and rotation; recolours it and places the cameras again. False when Box isn't this rig's or is already
        there. */
    UFUNCTION(BlueprintCallable, Category="Camera Locations")
    bool SetCaptureVolumeExcluded(UHarmonyCaptureBoundsComponent* Box, bool bExclude);

    /** Sets Box's place (BoundsLocation), rotation (RelativeRotation), both relative to the rig, and unscaled half size
        (cm), then places the cameras again. False when Box isn't this rig's or an axis of Extent is not positive. */
    UFUNCTION(BlueprintCallable, Category="Camera Locations")
    bool SetCaptureVolumeTransform(UHarmonyCaptureBoundsComponent* Box, FVector Location, FRotator Rotation, FVector Extent);

    /** Every box of the rig: the include boxes in IncludeBounds order, then the exclude boxes, each with its size, place,
        rotation and, for an include box, the camera positions and shots placed from it. Changes nothing. */
    UFUNCTION(BlueprintPure, Category="Camera Locations")
    TArray<FHarmonyCaptureVolumeInfo> GetCaptureVolumes() const;

    /** How many times this rig has placed its cameras since it was spawned or loaded (every GenerateCameraSamples that
        ran, and the fallback after an undo). Not saved, not undone: scripts and tests read it to check that an edit
        placed the cameras exactly once, or not at all. */
    UFUNCTION(BlueprintPure, Category="Camera Locations")
    int32 GetCameraPlacementCount() const { return CameraPlacementCount; }

    /** Called by a box's OnComponentDestroyed (deleted from the component tree or with Delete in the viewport): drops it
        from IncludeBounds or ExcludeBounds and places the cameras again, only if it was found there. */
    void OnCaptureVolumeDestroyed(UHarmonyCaptureBoundsComponent* Box);

    // ---- Custom views ----

    /** Added views: single cameras where the splat needs more data (saved with the map, so they are shared through source
        control). The Harmony panel's Add view appends the viewport's camera; Train added views renders them and trains
        them into the splat. A capture of the pattern leaves them out, so adding one never makes the capture out of date. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Custom Views", meta=(DisplayName="Added Views"))
    TArray<FHarmonyCaptureCustomView> CustomViews;

    /** What ShotIndex walks: the pattern's shots (All, SamplesOnly), or only the added views (CustomViewsOnly, which Train
        added views sets while it renders). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Custom Views", AdvancedDisplay)
    EHarmonyCaptureShotSet ShotSet = EHarmonyCaptureShotSet::All;

    /** Appends the level viewport's current camera as an added view, with the rig's field of view (editor only). */
    UFUNCTION(CallInEditor, Category="Custom Views", meta=(DisplayName="Add Current View"))
    void CaptureCurrentView();

    /** Appends a custom view (Python / Blueprint). Regenerates the shot list. */
    UFUNCTION(BlueprintCallable, Category="Custom Views")
    void AddCustomView(const FVector& Location, const FRotator& Rotation, const FString& Label, int32 ClusterSize = 0);

    /** Appends an added view: one camera at Location looking along Rotation. OwnFOV > 0: the view's own horizontal field of
        view (degrees); 0: the rig's. Records the rig for undo (call inside a transaction). Returns the view's index. */
    UFUNCTION(BlueprintCallable, Category="Custom Views")
    int32 AddView(const FVector& Location, const FRotator& Rotation, float OwnFOV = 0.0f);

    /** The enabled added views. */
    UFUNCTION(BlueprintPure, Category="Custom Views")
    int32 GetNumViews() const;

    /** The enabled added views not trained into the splat yet (what Train added views is for). */
    UFUNCTION(BlueprintPure, Category="Custom Views")
    int32 GetNumNewViews() const;

    /** Marks the enabled views trained (Train added views succeeded), or every view not trained (the splat was trained again
        from a capture, which leaves them out). Does not record an undo step. */
    UFUNCTION(BlueprintCallable, Category="Custom Views")
    void SetViewsTrained(bool bTrained);

    /** Shots of the custom view clusters (enabled views only). */
    UFUNCTION(BlueprintPure, Category="Custom Views")
    int32 GetNumCustomShots() const;

    /** World pose of custom shot Index (0-based over the enabled views' clusters). False when out of range. */
    UFUNCTION(BlueprintCallable, Category="Custom Views")
    bool GetCustomShotPose(int32 Index, FVector& OutLocation, FRotator& OutRotation) const;

    /** The horizontal field of view of shot Shot (0 .. CountShots() - 1): an added view's own, else the rig's FOV. */
    UFUNCTION(BlueprintPure, Category="Custom Views")
    float GetShotFOV(int32 Shot) const;

    /** Sets ShotSet for a render and updates the shot count and the camera, without recording an undo step or dirtying the
        level (Train added views renders the added views alone, then puts the rig's own ShotSet back). */
    void SetShotSetForCapture(EHarmonyCaptureShotSet InShotSet);

    // ---- Training ----

    /** Actors that are never trained (e.g. the configurator car's orbit zone): every pixel showing them is masked out of
        the loss (no gradient, so other views are not pushed to "see through" them), no init point lands on them, and
        splats inside their bounds are removed during training. Actors tagged ExcludeActorTag count too.
        Soft references, so an actor of a sublevel can be listed and the rig's level still saves (a hard reference into
        another level is an illegal reference on save); an entry whose level is not loaded counts as missing. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Training")
    TArray<TSoftObjectPtr<AActor>> ExcludedActors;

    /** Actor tag that marks an actor as excluded (see ExcludedActors). Empty: tags are not used. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Training")
    FName ExcludeActorTag = TEXT("HarmonyExclude");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Training")
    EHarmonyCaptureRadiusMode CaptureRadiusMode = EHarmonyCaptureRadiusMode::ProjectDefault;

    /** With CaptureRadiusMode Custom: metres from the world origin. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Training", meta=(ClampMin="1.0", EditCondition="CaptureRadiusMode == EHarmonyCaptureRadiusMode::Custom"))
    float CaptureRadiusMeters = 2000.0f;

    /** Every excluded actor of this rig's world: ExcludedActors plus the actors carrying ExcludeActorTag. */
    UFUNCTION(BlueprintCallable, Category="Training")
    TArray<AActor*> GetExcludedActors() const;

    // ---- Excluded from splat (M4, 2.5): each in its own transaction in the editor, like the volume functions ----

    /** Adds Actors to ExcludedActors, skipping nulls, the rig itself and actors already listed (or listed twice in
        Actors). Returns how many were added. */
    UFUNCTION(BlueprintCallable, Category="Training")
    int32 AddExcludedActors(const TArray<AActor*>& Actors);

    /** Puts Actor back in the splat in one step: removes it from ExcludedActors and, when it carries ExcludeActorTag,
        the tag from the actor. False when it was neither. */
    UFUNCTION(BlueprintCallable, Category="Training")
    bool IncludeActorInSplat(AActor* Actor);

    /** Removes Actor from ExcludedActors only (its tag, if any, stays). A null Actor removes the empty entries (null or
        deleted actors). False when nothing was removed. */
    UFUNCTION(BlueprintCallable, Category="Training")
    bool RemoveExcludedActor(AActor* Actor);

    /** Where the scene's configuration options come from (Material Swaps
        built in; Level Variant Sets in the HarmonyVariantManager module; or your own UHarmonyVariantSource). A variant
        bake captures the base and every option of VariantSetsToBake with the same poses and stores each option as a sparse
        appearance delta in the trained Harmony asset (UHarmonyComponent::SetVariant switches them). */
    UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category="Variants")
    TObjectPtr<UHarmonyVariantSource> VariantSource;

    /** Variant sets to bake (empty: all of the source's sets). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Variants")
    TArray<FName> VariantSetsToBake;

    /** How the buttons below render and train (sensible defaults: most captures need no changes here). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Capture", meta=(ShowOnlyInnerProperties))
    FHarmonyCaptureJobSettings Capture;

    /** Renders every shot of this rig (Movie Render Queue, in the editor, no setup needed) and trains the splat into
        Capture.OutputAsset with a live preview. */
    UFUNCTION(CallInEditor, Category="Capture", meta=(DisplayName="Capture and Train"))
    void CaptureAndTrain();

    /** Renders every shot into a dataset cache without training (train it later from the cache). */
    UFUNCTION(CallInEditor, Category="Capture", meta=(DisplayName="Capture Only"))
    void CaptureOnly();

    /** Experimental: captures the base and every option of the variant source with the same shots, trains the
        base and bakes each option into the asset as a sparse appearance delta. */
    UFUNCTION(CallInEditor, Category="Capture", meta=(DisplayName="Bake Variants"))
    void BakeVariants();

    /** Trains Capture.OutputAsset again from this rig's last capture (the dataset cache), without rendering: for new
        training steps or options. */
    UFUNCTION(CallInEditor, Category="Capture", meta=(DisplayName="Retrain From Last Capture"))
    void RetrainFromLastCapture();

    /** Builds the low-end fallback meshes (simplified, textured static meshes)
        from this rig's last capture and writes them next to the Output Asset. Settings: Editor Preferences > Plugins >
        Harmony Fallback Mesh. Takes minutes and blocks the editor while it runs. */
    UFUNCTION(CallInEditor, Category="Capture", meta=(DisplayName="Build Fallback Mesh From Last Capture"))
    void BuildFallbackFromLastCapture();

    /** Stops a running capture / bake after the current step. */
    UFUNCTION(CallInEditor, Category="Capture", meta=(DisplayName="Cancel Capture"))
    void CancelCapture();

    /** Rebuilds the camera sample markers from the include / exclude bounds and re-applies the current ShotIndex. */
    UFUNCTION(BlueprintCallable, CallInEditor, Category="Camera Locations", meta=(DisplayName="Generate Camera Samples"))
    void GenerateCameraSamples();

    UFUNCTION(BlueprintSetter, CallInEditor, Category="Camera Shot")
    void SetShotIndex(float InShotIndex);

    UFUNCTION(BlueprintPure, Category="Camera Shot")
    int32 GetShotsPerLocation() const;

    /** The number of shots the markers, custom views and ShotSet give now: what TotalShots becomes at the next
        SetShotIndex, without changing anything on the rig. */
    UFUNCTION(BlueprintPure, Category="Camera Shot")
    int32 CountShots() const;

    /** World pose of shot Shot (0 .. CountShots() - 1): where SetShotIndex(Shot) puts the camera, without moving it or
        changing anything on the rig. False when out of range. */
    UFUNCTION(BlueprintCallable, Category="Camera Shot")
    bool GetShotPose(int32 Shot, FVector& OutLocation, FRotator& OutRotation) const;

    // ---- Capture fingerprint ----

    /** The fingerprint of a capture rendered with Used: camera, lighting and training come from Used; volumes, sampling,
        exclusions, variants and poses from the rig as it is (the markers as they are: regenerate first if settings
        changed without it). Changes nothing on the rig. OutGroupStrings: the text each hash was made from, by group
        name (for tests and for showing what differs). VariantOverrides: set -> the option to record for that set instead
        of the one the variant source reports now (a set the source does not list is ignored): the scene as it will be
        once a variant the capture job applied for its render is switched back (the state function, design 5.4). Inside
        an FHarmonyVariantInspection the variant source is read without loading (HarmonyVariantSource.h): when its sets
        are not known that way, VariantsHash and VariantState are left empty (not recorded) and OutGroupStrings has no
        variants entry. */
    FHarmonyCaptureFingerprint ComputeCaptureFingerprint(const FHarmonyCaptureJobSettings& Used, TMap<FName, FString>* OutGroupStrings = nullptr,
        const TMap<FName, FName>* VariantOverrides = nullptr) const;

    /** The fingerprint of a capture made with the rig's own Capture settings now: compare it with a capture's
        (UHarmonyCaptureFingerprintLibrary::DiffCaptureFingerprints) to see which kinds of settings changed since. */
    UFUNCTION(BlueprintCallable, Category="Harmony|Capture")
    FHarmonyCaptureFingerprint GetCaptureFingerprint() const;

    /** 30 Nov 2026: what a capture or training of this rig uses: Capture, with the level's Harmony settings over it when the
        level has them (HarmonyLevelSettings.h). Read these settings through this, never Capture's moved fields directly. */
    FHarmonyCaptureJobSettings GetJobSettings() const;

protected:
    /** A rig placed in the editor starts with the Rows pattern and a 16 x 16 x 2.5 m include box from 20 cm above
        its origin (a rig loaded from a map, or one with include boxes already, is left alone). */
    virtual void PostActorCreated() override;

#if WITH_EDITOR
    virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
    /** Undo and redo restore the markers a regenerate destroyed or created (each regenerate is recorded in the open
        transaction); these bring the shot count, the camera and the markers' registration up to date with them, and
        remove live markers the restored list does not name (left by a regenerate outside every transaction), without
        creating a transaction. */
    virtual void PostEditUndo() override;
    virtual void PostEditUndo(TSharedPtr<ITransactionObjectAnnotation> TransactionAnnotation) override;
    void UpdateShotIndexMetaData();
#endif

private:
    /** GenerateCameraSamples' work, without its undo guard. Starts by destroying every marker the rig owns, listed or not. */
    void RegenerateCameraSamples();
    /** Destroys the rig's live markers that CameraSampleMarkers does not list (markers a regenerate outside every
        transaction left behind once an undo or redo put the list back). Returns how many it destroyed. With an empty
        list it does nothing: RestoreCameraSampleMarkerReferences adopts the rig's markers then. */
    int32 DestroyUnlistedMarkers();
#if WITH_EDITOR
    void RefreshCamerasAfterUndo();
#endif
    int32 GenerateRowsSamples();
    int32 GetMarkerShots(const UHarmonyCaptureSampleMarker* Marker) const;
    void ApplySamplingSettingsToMarkers();
    void RestoreCameraSampleMarkerReferences();

    // The shot walk, shared by SetCameraTransform (on CameraSampleMarkers, once restored) and the const read-outs
    // (CountShots, GetShotPose, the fingerprint; on GetShotMarkers' copy), so they cannot disagree.
    /** The markers RestoreCameraSampleMarkerReferences would leave in CameraSampleMarkers, without changing it. */
    void GetShotMarkers(TArray<UHarmonyCaptureSampleMarker*>& OutMarkers) const;
    /** Shots of the markers (0 with CustomViewsOnly). bOutExplicit: Rows markers, which carry their own shot lists. */
    int32 CountSampleShots(const TArray<UHarmonyCaptureSampleMarker*>& Markers, bool& bOutExplicit) const;
    void GetMarkerShotPose(const UHarmonyCaptureSampleMarker* Marker, int32 LocalShot, FVector& OutLocation, FRotator& OutRotation) const;
    bool ResolveShot(const TArray<UHarmonyCaptureSampleMarker*>& Markers, int32 Shot, FVector& OutLocation, FRotator& OutRotation,
        int32& OutLocationIndex, int32& OutYawIndex, int32& OutPitchIndex) const;
    /** Every shot's pose in shot order (GetShotPose for 0 .. CountShots() - 1, in one pass over the markers). */
    void GetAllShotPoses(TArray<FVector>& OutLocations, TArray<FRotator>& OutRotations) const;
    void AttachBoundsToRoot();
    void SetCameraTransform();
    void UpdateCameraSampleMarkerVisibility();

    /** Box is one of this rig's boxes: OutExclude says which array, OutIndex where. */
    bool FindCaptureVolume(const UHarmonyCaptureBoundsComponent* Box, bool& OutExclude, int32& OutIndex) const;
    /** After a volume or exclusion edit made by one of the functions above (not through the Details panel): tells the
        editor's listeners (the mode's model, open Details panels) that PropertyName of the rig changed. Editor only. */
    void NotifyRigEdited(FName PropertyName);

    /** GetCameraPlacementCount. Transient (not a property), so undo leaves it alone. */
    int32 CameraPlacementCount = 0;

    UPROPERTY()
    TObjectPtr<UHarmonyCaptureGridSampler> GridSampler;

    UPROPERTY()
    TObjectPtr<UHarmonyCaptureRadialSampler> RadialSampler;
};
