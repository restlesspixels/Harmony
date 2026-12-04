// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HarmonyStateMessage.h"     // EHarmonyStep
#include "Kismet/BlueprintFunctionLibrary.h"

#include "HarmonyModeTestLibrary.generated.h"

class AActor;
class UActorComponent;
class UHarmonyCaptureBoundsComponent;

/**
 * Harmony mode calls for the state fixtures and the script-driven validation only (Docs/Refinement/
 * harmony-editor-mode-m2-design.md 2.9, 2.11); in Python unreal.HarmonyModeTestLibrary. Nothing in the editor's own UI calls
 * these. Each covers something Python can't reach: a mount point, the panel's settings views, the menu entries, the tab and
 * the edit lock. Game thread only.
 *
 * Results follow UHarmonyModeLibrary: an action returns "" when it was done, else the reason (also logged on LogHarmonyMode).
 */
UCLASS()
class HARMONYEDITORMODE_API UHarmonyModeTestLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// ---- fixture content ----

	/**
	 * Mounts Directory (a folder named Content) as the content root MountPoint ("/HarmonyM2/") for this editor session, so maps
	 * and assets saved there load and save like project content, and scans it into the asset registry. Python has no call
	 * for this. It is mounted as a content-only plugin named after the mount point, whose descriptor is written beside the
	 * folder when missing (<parent of Directory>/<name>.uplugin): the project's asset reference policy gives an asset the
	 * domain of the plugin it is in, and an asset of a bare mount point has none. DependsOnPlugins are the plugins its content
	 * may reference besides the engine (the fixture maps are copies of a map of Env_Showroom). True when the mount point exists
	 * afterwards (also when it already did, on the same folder).
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static bool MountHarmonyFixtureContent(const FString& Directory, const FString& MountPoint, const TArray<FString>& DependsOnPlugins);

	/** Scans MountPoint ("/HarmonyM2/" or a folder under it) into the asset registry again, synchronously (after files were
	    copied in from outside the editor). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static void RescanHarmonyFixtureContent(const FString& Path);

	/**
	 * The project's capture folder (DatasetCacheRoot), run records folder (RunRecordsDir) and prune limit
	 * (MaxCachedDatasets) of the Harmony training settings, for this editor session only: set on the settings object, never
	 * saved to config. A fixture state is activated with its own two folders (design 2.9). Python can't reach these: the
	 * settings class is not a Blueprint type.
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static void SetHarmonyFixtureSettings(const FString& DatasetCacheRoot, const FString& RunRecordsDir, int32 MaxCachedDatasets);

	/** The three settings above as JSON: dataset_cache_root, run_records_dir, max_cached_datasets, and the folders they
	    resolve to (dataset_cache_root_absolute, run_records_dir_absolute). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static FString GetHarmonyFixtureSettings();

	// ---- state override ----

	/** Shows State (JSON, as GetHarmonyModeState writes it) instead of inspecting; every action is inert while it is shown and
	    the panel draws the "Sample state" marker. "" when it was set, else why not. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static FString SetHarmonyModeStateOverrideJson(const FString& Json);

	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static void ClearHarmonyModeStateOverride();

	/** The height the canned state Name ("worst_case_long_names", design 1.5) needs on Step at Width, drawn as its sample
	    with every row collapsed, as Panel.Capture measures it (design 1.1, P13). The model is not touched. -1 when Name is
	    not a canned state or there is no renderer. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static int32 MeasureHarmonyModeCannedState(FName Name, EHarmonyStep Step, int32 Width = 400);

	// ---- the panel's settings views (design 2.5) ----

	/**
	 * Reads PropertyPath ("RowsYawSteps", "Capture.OutputAsset", "VariantSource") through the property handle of Step's
	 * settings view, as the panel draws it: the docked view when its row was opened, else a view built for this call.
	 * False when the step's view does not show the property (or there is no rig).
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static bool GetHarmonyModePanelProperty(EHarmonyStep Step, const FString& PropertyPath, FString& OutValue);

	/** Writes ValueText to PropertyPath through Step's settings view, as a user's edit does (one transaction). "" when it was
	    set, else the reason (read-only while a job runs, not shown on this step, a value the property refuses). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static FString SetHarmonyModePanelProperty(EHarmonyStep Step, const FString& PropertyPath, const FString& ValueText);

	/** Sets the instanced setting PropertyPath (the variant source) to a new object of Class through Step's settings view, as
	    its class picker does; Class None clears it. "" when it was set, else the reason. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static FString SetHarmonyModePanelInstancedClass(EHarmonyStep Step, const FString& PropertyPath, UClass* Class);

	/** Whether Step's settings view would take an edit now (a rig, no edit lock, no sample shown). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static bool IsHarmonyModePanelEditable(EHarmonyStep Step);

	// ---- menus (design 2.6) ----

	/** An entry named EntryName is registered in any section of the tool menu MenuName ("LevelEditor.MainMenu.Tools",
	    "LevelEditor.ActorContextMenu"). Python can't look up menu entries. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static bool HasHarmonyModeMenuEntry(FName MenuName, FName EntryName);

	/** Whether the actor menu's "Open Harmony Mode" entry is shown for the current level selection. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static bool IsHarmonyModeMenuEntryShown();

	/** What the actor menu's "Open Harmony Mode" does for the current level selection: enters the mode, on the one selected
	    rig when there is one. True when the mode is active afterwards. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static bool RunHarmonyModeMenuAction();

	// ---- the tab and the lock ----

	/** The mode's tab as JSON: alive, visible, in_details_stack, details_tab, floating, tab_id, label, icon, panel and window
	    sizes, dpi_scale. "alive" is false while the mode is off. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static FString GetHarmonyModeTabInfo();

	/** The edit lock as JSON: whether it is on, the state of each hook of design 2.7, the level viewports and the viewport
	    strips attached; and what each hook does now: show_widget_switch (the level editor mode manager's own gizmo switch),
	    show_widget (whether that manager would draw a gizmo), details_editable (the level editor's Details predicates on the
	    panel's rig), harmony_mode_active. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static FString GetHarmonyModeLockInfo();

	/** Selects (or deselects) Actor in the level editor as a click does: GEditor->SelectActor, which asks the active modes
	    (the lock's selection veto). Not the scripting call, which does nothing while a render's Play In Editor session runs.
	    True when Actor is selected afterwards. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static bool SelectHarmonyTestActor(AActor* Actor, bool bSelect = true);

	/** Selects Component through the level editor's selection set (SelectElement with its editor element handle), as a click
	    in the viewport does; true when it is selected right after. IsHarmonyTestComponentSelected reads it again later (the
	    lock deselects it at the next selection event). Final pass: from Python the element handle was not valid while a
	    render's Play In Editor session runs. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static bool SelectHarmonyTestComponent(UActorComponent* Component);

	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static bool IsHarmonyTestComponentSelected(UActorComponent* Component);

	/** Whether the editor mode ModeId ("EditMode.ControlRig", "SequencerToolsEditMode", "EM_Harmony") is active in the level
	    editor's mode manager. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static bool IsHarmonyTestEditorModeActive(FName ModeId);

	/** Activates the editor mode ModeId in the level editor's mode manager, as its Modes menu does (V1: another mode that uses
	    the same tab slot). True when it is active afterwards. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static bool ActivateHarmonyTestEditorMode(FName ModeId);

	// ---- editor helpers the validation needs ----

	/** The editor's undo (as Ctrl+Z). True when a transaction was undone (false at an undo barrier or with nothing to undo). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static bool UndoHarmonyModeEdit();

	/** The editor's redo (as Ctrl+Y). True when a transaction was redone. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static bool RedoHarmonyModeEdit();

	/** The engine's frame counter (GFrameCounter): it advances once per engine frame, also while Slate does not tick. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static int64 GetHarmonyModeEngineFrame();

	/** The title of the transaction undo would undo next ("" when none or at a barrier). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static FString GetHarmonyModeUndoTitle();

	/** Live checks (M2 stage 9): draws the editor's main window, or only the first active level viewport with its overlays
	    (bLevelViewportOnly), as the editor's renderer draws it, and saves it as a PNG at FilePath. FSlateApplication's
	    TakeScreenshot draws the window itself, so it works without a desktop to copy from. Returns "" or the reason. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static FString CaptureHarmonyTestEditorWindow(const FString& FilePath, bool bLevelViewportOnly = false);

	// ---- M4 (stage F, gap G46): volumes moved as the viewport moves them, a row's own settings view, capture folders ----

	/**
	 * Moves, turns and scales Box the way the level editor's gizmo does (M4 design 2.1, G46): the box's component element
	 * handle goes through UTypedElementViewportInteraction's BeginGizmoManipulation, UpdateGizmoManipulation (a few frames)
	 * and EndGizmoManipulation with the level editor's own component customization, inside the transaction the level
	 * viewport opens for a drag ("Move Elements", "Rotate Elements", "Scale Elements"), so whatever the box does at the end
	 * of a move (BoundsLocation, the cameras placed again) lands in that one undo step. Each non-zero part is its own drag, in
	 * this order: DeltaLocation (world cm, as the gizmo's world axes give it), DeltaRotation (world, about the box's centre),
	 * DeltaScale (added to the box's relative scale in one update, as the scale gizmo adds it, and snapped to the
	 * editor's scale grid when scale snapping is on, as there). The selection is not changed. "" when it
	 * was moved, else the reason (no box, the box has no rig, editing is locked while a job runs, nothing to move).
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static FString MoveHarmonyVolumeWithGizmo(UHarmonyCaptureBoundsComponent* Box, FVector DeltaLocation, FRotator DeltaRotation, FVector DeltaScale);

	/** Moves and turns Actor (a capture rig, say) through the same gizmo path, with the level editor's actor customization:
	    the rig move of C1 and Volumes.GizmoPath. DeltaLocation and DeltaRotation in world space. "" or the reason. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static FString MoveHarmonyActorWithGizmo(AActor* Actor, FVector DeltaLocation, FRotator DeltaRotation);

	/**
	 * Writes ValueText to PropertyPath through the settings view of the row ItemKey, as a user's edit there does (one
	 * transaction): "volume.<component name>" (a box's view: BoundsLocation, BoxExtent, RelativeRotation), "exclusions" (the
	 * Tag view: ExcludeActorTag), or a step's settings row ("settings.capture"). The row's live view when it is open
	 * (SHarmonyRigSettingsView::FindLiveViewForRow), else a view of its own built for this call through the panel's own hook.
	 * "" when it was set, else the reason (no such row, read-only while a job runs, a value the property refuses).
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static FString SetHarmonyModeRowProperty(FName ItemKey, const FString& PropertyPath, const FString& ValueText);

	/** Reads PropertyPath through the settings view of the row ItemKey, as SetHarmonyModeRowProperty finds or builds it.
	    False when the row has no such view or the view doesn't show the property. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static bool GetHarmonyModeRowProperty(FName ItemKey, const FString& PropertyPath, FString& OutValue);

	/**
	 * Compares two capture folders for C3 (M4 design 2.9, D63) and returns the result as JSON: "ok" (every part below
	 * passes); "files" (the relative file lists, the same or not, and what only one has); "manifest" (harmony_dataset.json
	 * equal outside the keys that name a run or measure a render: name, created, created_utc, job_id, timing, size_bytes,
	 * shots_changed_at_start; num_points within 2 %); "fingerprint" (equal); "poses" (sparse/0/images.txt and cameras.txt
	 * byte for byte); "images" (every pair of the manifest's images folder at or above 50 dB PSNR, with the lowest).
	 * Reads only.
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode|Tests")
	static FString CompareHarmonyCaptureFolders(const FString& FolderA, const FString& FolderB);
};
