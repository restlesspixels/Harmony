// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "EditorSubsystem.h"
#include "HarmonyCaptureJobSubsystem.h"        // FHarmonyCaptureJobStatus
#include "HarmonyCaptureState.h"               // FHarmonyCaptureState, FHarmonyLiveProgress
#include "HarmonyExport.h"                     // 29 Nov 2026: the Export step's options
#include "HarmonyModeTypes.h"                  // EHarmonyStep, FHarmonyProgressData, HarmonyEditorMode::GetModeId()
#include "HarmonyTrainingEditorSubsystem.h"    // FHarmonyTrainingStatus
#include "UObject/ObjectKey.h"

#include <atomic>

#include "HarmonyModeModel.generated.h"

class AActor;
class AHarmonyCaptureRig;
class FEditorModeTools;
class FHarmonyRefreshPolicy;
class SWidget;
class UObject;
class UPackage;
class UWorld;
class FObjectPostSaveContext;
struct FAssetData;
struct FFileChangeData;
struct FPropertyChangedEvent;
enum class EHarmonyRefreshKind : uint8;

/**
 * The Harmony mode's model (Docs/Refinement/harmony-editor-mode-m2-design.md 2.2, 2.4, 2.5, 2.7): the one object that owns
 * what the panel shows. It holds the chosen rig (weak), the open step, the expanded rows, the last FHarmonyCaptureState, the
 * busy flag, the edit-lock flag, the state override and the gallery flag; it owns the refresh policy, the rig list, rig
 * creation, and the bindings to M1's job events and the training subsystem's event.
 *
 * It is an editor subsystem, so it outlives mode activations and the library reaches it with the mode off (the step, the rig
 * and the gallery flag can be set before the mode is entered and survive leaving it). Initialize touches neither the level
 * editor module nor the mode manager (a commandlet has neither); the mode manager's mode-changed event is bound once the
 * level editor exists (EnsureModeManagerBound).
 *
 * The panel never inspects the capture state itself: widgets read GetState(), and everything that might change the state
 * calls RequestRefresh; the refresh policy (HarmonyModeRefresh.h) decides when to inspect. A core ticker runs it every
 * 0.25 s while the mode is active. RefreshNow inspects at once, ignoring the policy (the refresh button, the library).
 *
 * The edit lock is on while the editor is busy (a capture job not Idle, or a training session: training, paused or saving)
 * and Harmony mode is active, unless the console variable Harmony.Mode.EditLock is 0. The mode's overrides (stage 6a) and the
 * other lock hooks (stage 6b) read IsEditLocked and OnEditLockChanged.
 *
 * Game thread only.
 */

/** The state, the step, the rig, the busy flag, the override or the gallery changed: the panel draws again. */
DECLARE_MULTICAST_DELEGATE(FOnHarmonyModeViewChanged);
/** Only the live progress changed (the progress line and bar, every 0.5 s while something runs; gap G19). */
DECLARE_MULTICAST_DELEGATE(FOnHarmonyModeProgressChanged);
/** The edit lock went on (true) or off (false). */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnHarmonyModeEditLockChanged, bool /*bLocked*/);
/** The rig the panel works on changed (null: none). Fired synchronously, also while the old rig is being deleted, so a
    settings view can let go of it at once (2.5). */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnHarmonyModeRigChanged, AHarmonyCaptureRig* /*NewRig*/);

/**
 * Functions later stages set, so the model's file stays in stage 4's hands (2.12): the gallery stage (7) sets the page
 * factory; the view model (stage 4, second half) may set the progress card's data, which the model uses for the
 * screen-reader announcement when a job starts. Set them from a module start-up hook.
 */
struct HARMONYEDITORMODE_API FHarmonyModeModelHooks
{
	/** Builds the gallery page Page (NAME_None: every section). Unset: the gallery can't be shown. */
	TFunction<TSharedRef<SWidget>(FName Page)> MakeGalleryPage;
	/** The gallery's page names, for the page picker and the library. */
	TFunction<TArray<FName>()> ListGalleryPages;
	/** The progress card's data for the model as it stands (title and line), for the start announcement. Unset: the model
	    announces its own "job title, progress line": UHarmonyModeModel::GetJobTitle and the live progress line, which is
	    what the card shows when its title also comes from GetJobTitle. */
	TFunction<FHarmonyProgressData(const class UHarmonyModeModel&)> MakeProgressData;
};

UCLASS()
class HARMONYEDITORMODE_API UHarmonyModeModel : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	UHarmonyModeModel();
	virtual ~UHarmonyModeModel() override;

	/** The editor's model; null before the editor subsystems exist and after they are gone. */
	static UHarmonyModeModel* Get();

	/** The hooks of later stages (static: they can be set before the subsystem exists). */
	static FHarmonyModeModelHooks& Hooks();

	// ---- UEditorSubsystem ----
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// ---- events ----
	FOnHarmonyModeViewChanged OnViewChanged;
	FOnHarmonyModeProgressChanged OnProgressChanged;
	FOnHarmonyModeEditLockChanged OnEditLockChanged;
	FOnHarmonyModeRigChanged OnRigChanged;

	// ---- the rig (2.5) ----

	/** The editor world: the level the user edits, never the Play In Editor world (a test world while one is set). */
	UWorld* GetEditorWorld() const;

	/** The capture rigs of the editor world, by label. */
	TArray<AHarmonyCaptureRig*> ListRigs() const;
	int32 GetRigCount() const { return ListRigs().Num(); }

	/** The capture rigs of World that are not being destroyed, sorted by label (then name); Ignore is left out. */
	static TArray<AHarmonyCaptureRig*> ListRigsInWorld(UWorld* World, const AActor* Ignore = nullptr);

	/** The rig the panel works on; null for none. */
	AHarmonyCaptureRig* GetRig() const;

	/** Its path in the editor's level (as captures record it); empty without a rig. */
	FString GetRigPath() const;

	/**
	 * Picks Rig (null clears). False, and nothing changes, when Rig is not a rig of the editor world. Remembered as this
	 * level's last-used rig (per-user editor settings, section HarmonyEditorMode; never in an unattended run). With
	 * bSelectInLevel the rig is also made the level's selection (the picker's behaviour). Requests an immediate refresh.
	 */
	bool SetRig(AHarmonyCaptureRig* Rig, bool bSelectInLevel = false);

	/**
	 * "Create capture rig": one transaction of that name that spawns a rig at the point the active level viewport looks at
	 * (a line trace from its camera; 5 m in front of it when nothing is hit; the origin without a viewport on this world),
	 * with no rotation, selects it and picks it. The rig's own PostActorCreated sets its pattern, box and cameras. Null when
	 * it could not be spawned. It refuses nothing itself: the actions (stage 4, second half) refuse a sample state.
	 */
	AHarmonyCaptureRig* CreateRig();

	/**
	 * Which rig to work on, in order: the one rig selected in the level; else the current rig while it is still live; else
	 * the rig last used for this level; else the first by label; else none (2.5). Ignore is left out (a rig being deleted).
	 * Does not remember the choice. True when a rig was chosen.
	 */
	bool ResolveRig(const AActor* Ignore = nullptr);

	// ---- step and expansion (2.4) ----

	EHarmonyStep GetStep() const { return Step; }

	/** Opens Step, remembered for this level for the editor session. */
	void SetStep(EHarmonyStep InStep);

	/** The step to open when the mode is entered: the step last open for this level in this session; else the first step
	    whose status isn't Done; else Generate. */
	EHarmonyStep ChooseEntryStep() const;

	/** Whether the row ItemKey of the current rig is expanded. Kept per rig path for the editor session, never saved. */
	bool IsRowExpanded(FName ItemKey) const;
	void SetRowExpanded(FName ItemKey, bool bExpanded);

	/** The key of a step's Settings row ("settings.setup", "settings.capture", "settings.generate"). */
	static FName GetSettingsRowKey(EHarmonyStep InStep);
	/** 30 Nov 2026: Capture's camera settings, a settings row of their own above the camera areas
	    ("settings.capture.cameras"); the rest of Capture's settings are its settings row (GetSettingsRowKey) below. */
	static FName GetCameraSettingsRowKey();

	// ---- state (2.4) ----

	/** The state the panel shows: the state override while one is set, else the last inspected state. No work. */
	const FHarmonyCaptureState& GetState() const;

	/** Inspects now, ignoring the policy, and returns the state (the override while one is set: nothing is inspected). */
	const FHarmonyCaptureState& RefreshNow();

	/** Something may have changed; the policy decides when to inspect. Reason is for the log only. */
	void RequestRefresh(EHarmonyRefreshKind Kind, FName Reason = NAME_None);

	/** Goes up by one every time GetState() changes (an inspection, an override set or cleared, a map change), so the view
	    model can cache what it built from a state. */
	int32 GetStateSerial() const { return StateSerial; }

	/** How long the last inspection took, in seconds; below 0 before the first. */
	double GetLastInspectionSeconds() const { return LastInspectionSeconds; }

	/** When the state was last inspected (UTC); MinValue before the first. The refresh button's tooltip says it. */
	FDateTime GetLastInspectionUtc() const { return LastInspectionUtc; }

	/** The panel's tab is in front (stage 5 and 6a set it). While hidden, requests only mark the state stale. */
	void SetPanelVisible(bool bVisible);
	bool IsPanelVisible() const { return bPanelVisible; }

	// ---- live progress (2.7, gap G19) ----

	/** What runs for the current rig, read every 0.5 s while busy and the mode is active, whether or not the panel's tab is
	    in front (the viewport strips show it too), and at every inspection. */
	const FHarmonyLiveProgress& GetLiveProgress() const { return LiveProgress; }
	/** The capture job's status from its last event, inspection or progress read. */
	const FHarmonyCaptureJobStatus& GetJobStatus() const { return JobStatus; }
	/** The training subsystem's status from the last progress read. */
	const FHarmonyTrainingStatus& GetTrainingStatus() const { return TrainingStatus; }
	/** Reads the live progress, the job status and the training status now, and broadcasts OnProgressChanged. */
	void UpdateLiveProgress();

	// ---- announcements (1.4.10: "job title, progress line" when a job starts and when it ends) ----

	/**
	 * The progress card's title (1.6 F, Overlay titles). While a capture job runs (bJobRunning), by its kind: "Capturing"
	 * (Capture, and a job of no known kind), "Capturing and training" (Capture and train), "Baking variants" (Bake variants),
	 * "Capturing, training and baking" (the one-go Capture, train and bake / Retrain and re-bake, for the whole job; Stage
	 * I-fix), "Retraining" (Retrain). Else a
	 * training on its own: "Training", or "Training paused" while it is paused. Stage 4b's card takes its title from here,
	 * so the card and the announcement say the same.
	 */
	static FText GetJobTitle(const FHarmonyCaptureJobStatus& Job, bool bJobRunning, const FHarmonyTrainingStatus& Training);

	/** The end announcement for a job titled Title: "<Title> finished." or "<Title> stopped before the end. The panel says
	    why." (the two endings are the proposed 1.6 F row "Announcements"). */
	static FText MakeEndSentence(const FText& Title, bool bSuccess);

	/** The start announcement as it stands: the MakeProgressData hook's card when set, else GetJobTitle for what runs and
	    the live progress line, joined as the card's accessible sentence. */
	FText MakeStartSentence() const;

	/** The last sentence announced (empty before the first). Announcements are made only while the mode is active. */
	const FText& GetLastAnnouncement() const { return LastAnnouncement; }

	// ---- busy and the edit lock (2.7) ----

	/** A capture job is not Idle, or a training session exists (training, paused or saving). Re-read on every tick and
	    refresh, and on every job and training event. */
	bool IsBusy() const { return bBusy; }

	/** Busy, and Harmony mode is active, and Harmony.Mode.EditLock is not 0. */
	bool IsEditLocked() const { return bEditLocked; }

	/** Feedback 1 F14: Hide scene was switched on by the mode for the live training preview of the job in progress (once
	    per job and mode entry; Show scene still brings the level back). Reset when the job ends and when the mode is left,
	    which also restore the scene, as for a Hide scene clicked by the user. */
	bool HasAutoHiddenScene() const { return bSceneAutoHidden; }

	/** Feedback round 1 (F8): the base option of each variant set that Setup's "Show in level" changed, by set; empty while
	    the level shows its base. A set that showed none of its options has no base to go back to, so it isn't listed (the
	    option shown becomes the set's option). */
	const TMap<FName, FName>& GetVariantPreviewBase() const { return VariantPreviewBase; }
	/** F8: shows Option of Set in the level through the rig's variant source (ApplyVariant), noting the set's base option
	    first. Not transacted (the source's swap isn't), so Back to base, every job start and leaving the mode restore it.
	    "" when shown, else the reason. */
	FString ShowVariantInLevel(FName Set, FName Option);
	/** F8: shows again the base option of every set Show in level changed, and forgets them. True when there was one. */
	bool RestoreVariantBase();

	/**
	 * Feedback round 2: the flow Setup's Source choice picks. External (a COLMAP folder made elsewhere) while the rig trains
	 * from a folder of its own (its Train from is set), or while the user chose it and hasn't picked a folder yet; otherwise
	 * Unreal capture. The choice is the model's until a folder is picked (the rig then holds it); a new map forgets it.
	 */
	bool IsExternalSource() const;
	/** Feedback round 2: notes the Source choice. Unreal capture also clears the rig's Train from (one undo step), so the rig
	    trains from its own capture again. "" when done, else the reason (a job runs, a sample is shown). */
	FString SetExternalSource(bool bExternal);

	/**
	 * Feedback round 2: what Generate's View choice shows in the level while the mode is open: Level ("Scene") the level
	 * without the splats, Splat ("Splats") the splats alone, Mesh the fallback mesh alone.
	 */
	EHarmonySceneView GetSceneView() const { return SceneView; }
	/**
	 * Feedback round 2: shows View in the active level viewport (the one last used, FHarmonyViewportViews): each viewport
	 * filters its own render, so the level is never hidden, dirtied or locked and the other viewports are untouched. Level
	 * ("Scene") draws the level without the splats; Splat draws the splats alone (the live preview alone while a training
	 * shows one: the placed splat it replaces is hidden then); Mesh draws only a temporary actor at the origin with the rig's
	 * fallback mesh (the High tier when there is one, else Mid), under a neutral post-process and without fog. While Compare is on, View
	 * is the right viewport's (Scene ends Compare). Applied while the mode is open and no capture runs; a training's live
	 * preview starts at Splat; leaving the mode, a new map or another rig put every viewport back as the editor draws it.
	 * "" when shown, else the reason (a sample, a capture runs, no rig, no splat, no mesh).
	 */
	FString SetSceneView(EHarmonySceneView View);

	/**
	 * Feedback round 2: Compare: two level viewports side by side with linked cameras, the left in Scene and the right in View
	 * (Splats when View is Scene). Off puts the earlier layout back. "" when done, else the reason (as SetSceneView, or no
	 * level viewport to arrange).
	 */
	FString SetSceneViewCompare(bool bCompare);
	bool IsSceneViewComparing() const;

	/**
	 * 29 Nov 2026: the splat's variant shown in Preview's Splats view, by variant set of the rig's asset (set -> option; a
	 * set not listed shows its base option). Only the temporary preview splat shows it: with an option other than the base,
	 * that actor shows the splat even when the level has it placed, and the placed actors are hidden meanwhile (the editor's
	 * temporary hide), so the level is never changed. Forgotten when the asset changes, the map changes or the mode leaves.
	 */
	const TMap<FName, FName>& GetPreviewVariants() const { return PreviewVariants; }
	/** Shows Option (NAME_None or the set's base option: the base) of Set. "" when shown, else the reason (no splat, no such
	    set or option, a sample, a job runs). */
	FString SetPreviewVariant(FName Set, FName Option);

	// ---- 29 Nov 2026: the Export step ----

	/** What Export writes and where: the panel's choices for this session (Folder: the one chosen, else Saved/Export/<level>). */
	HarmonyExport::FOptions GetExportOptions() const;
	/** "" when taken, else the reason (a sample, a job runs). */
	FString SetExportOptions(const HarmonyExport::FOptions& Options);
	/** Asks for the folder with the system's dialog. "" when picked or cancelled, else the reason. */
	FString PickExportFolder();
	/** The rig's asset, loaded (Export needs its data); null with no trained splat. */
	UHarmonyDataAsset* LoadExportAsset() const;
	/** 30 Nov 2026: the rig's asset if it is in memory; else null, with an async load started (the view is built again when
	    it arrives), so opening Export never waits for a large splat to load. OutLoading: a load is under way. */
	const UHarmonyDataAsset* FindExportAssetOrStartLoading(bool& bOutLoading) const;
	/** Writes the files GetExportOptions plans (HarmonyExport::Export). "" when written, else the reason. */
	FString RunExport();
	/** After RunExport: "Exported 2 files (812 MB)." while the options stay as they were; empty otherwise. */
	const FText& GetLastExportNote() const { return LastExportNote; }
	/** 7 Dec 2026: the last export note carries Export's warning ("Written without the transparent meshes. ..."), so the
	    panel draws it as a warning. */
	bool IsLastExportNoteWarning() const { return bLastExportNoteIsWarning; }

	/** 30 Nov 2026: "Harmony moved this level's ... Save the level to keep them." while the level whose settings moved this
	    session is open and not saved; empty otherwise. */
	FText GetSettingsMovedNotice() const;
	// ---- 27 Nov 2026: added views ----

	/** Appends the active level viewport's camera to the rig's added views (one undo step), with the viewport's field of view
	    when GetAddViewUsesViewportFOV, else the rig's. "" when added, else the reason (a sample, a job runs, no rig, no
	    level viewport). */
	FString AddViewFromViewport();
	/** Removes every added view of the rig (one undo step). "" when done, else the reason. */
	FString ClearAddedViews();
	/** Starts Train added views on the rig (UHarmonyCaptureJobSubsystem::TrainAddedViews). "" when started, else why not. */
	FString TrainAddedViews();
	/** Capture's Use viewport FOV box (off by default; kept for the session). */
	bool GetAddViewUsesViewportFOV() const { return bAddViewUsesViewportFOV; }
	void SetAddViewUsesViewportFOV(bool bUse);

	/** Harmony mode is active in the level editor (from the mode manager's mode-changed event). */
	bool IsModeActive() const;

	/** The console variable Harmony.Mode.EditLock (default 1): 0 turns the whole lock off, for diagnosis. */
	static bool IsEditLockEnabled();

	/** Binds the level editor's mode manager's mode-changed event once the level editor exists (ULevelEditorSubsystem; null
	    in a commandlet). Called on its own at start-up, when the editor is initialised and when the level editor is made;
	    safe to call any number of times. True when bound. */
	bool EnsureModeManagerBound();

	// ---- state override and gallery (2.7, 2.9) ----

	/** Shows State instead of inspecting (fixtures, gallery samples, tests). Every action is inert while it is shown. Cleared
	    when the map changes and when the mode is left. */
	void SetStateOverride(const FHarmonyCaptureState& InState);
	/** The same from JSON (FJsonObjectConverter, as GetHarmonyModeState writes it). False and OutError when it does not
	    parse; nothing changes then. */
	bool SetStateOverrideJson(const FString& Json, FString* OutError = nullptr);
	void ClearStateOverride();
	bool HasStateOverride() const { return bHasOverride; }

	/** Shows the component gallery (Page: NAME_None for every section) in the panel instead of the step, or hides it. False
	    when it can't be shown (the gallery stage has not set its hook). Survives leaving the mode. */
	bool ShowGallery(bool bShow, FName Page = NAME_None);
	bool IsGalleryShown() const { return bGalleryShown; }
	FName GetGalleryPage() const { return GalleryPage; }
	/** The gallery page the panel hosts; null when the gallery hook is not set. */
	TSharedPtr<SWidget> MakeGalleryPage() const;

	/** A state override or the gallery is shown: what the panel shows is a sample, not the real rig, so every action and fix
	    does nothing and returns "sample state" (2.7) and the panel draws the "Sample state" marker. */
	bool IsShowingSample() const { return bHasOverride || bGalleryShown; }

	// ---- the ticker (2.4) ----

	/** The core ticker runs (every 0.25 s while the mode is active; started and stopped by the mode-changed event). */
	bool IsTickerRunning() const { return TickerHandle.IsValid(); }
	void StartTicker();
	void StopTicker();

	/** One tick of the ticker: rig still there, busy, lock, live progress, then the policy's decision. Tests call it. */
	bool TickModel(float DeltaTime);

	// ---- the stamp (2.4) ----

	/**
	 * The cheap stamp of State as the rig and the level are now: one directory listing with timestamps per root (which holds
	 * the pins folder's timestamp), the run records folder's timestamp, whether the output asset's file exists with its
	 * timestamp and read-only flag, the number of rigs in World, the level's dirty flag and the rig's CountShots(). Reads no
	 * file and computes no fingerprint.
	 */
	static uint64 ComputeStamp(const FHarmonyCaptureState& InState, const AHarmonyCaptureRig* InRig, UWorld* World);

	/** Every time in InState that a relative-time wording can be made from (every FDateTime, through structs, arrays, sets
	    and maps), except InspectedAtUtc. The model asks for one inspection when the next of their wordings changes (2.4). */
	static TArray<FDateTime> CollectStateTimes(const FHarmonyCaptureState& InState);

	// ---- test seams (tests only; nothing in the editor calls them) ----

	/** Lists, picks and creates rigs in World instead of the editor world; null goes back to the editor world. */
	void SetWorldForTest(UWorld* World);
	/** Acts as if the mode-changed event said Harmony mode was entered (true) or left (false). */
	void SetModeActiveForTest(bool bActive);
	/** Busy as given instead of as the subsystems say; unset goes back to the subsystems. */
	void SetBusyForTest(TOptional<bool> bInBusy);
	/** Binds and unbinds the editor, engine, asset and job events as Initialize and Deinitialize do, for a model made with
	    NewObject in a test (which is no subsystem and has no Initialize). */
	void BindEventsForTest() { BindEvents(); }
	void UnbindEventsForTest() { UnbindEvents(); }
	/** The policy, and a clock of the test's own for it. */
	FHarmonyRefreshPolicy& GetRefreshPolicy() const { return *Policy; }
	void SetRefreshClockForTest(TFunction<double()> Clock);
	/** The folders watched now (absolute). */
	TArray<FString> GetWatchedFolders() const;
	/** Sets the job status as a progress read would (a read that sees M1's new phase before M1's OnJobChanged arrives). */
	void SetJobStatusForTest(const FHarmonyCaptureJobStatus& Status) { JobStatus = Status; }
	/** F14: what the live progress read does with the training's preview state (bPreviewActive), keeping Keep visible. */
	void NoteTrainingPreviewForTest(bool bPreviewActive, const AActor* Keep) { NoteTrainingPreview(bPreviewActive, Keep); }

	// ---- event handlers (public so tests can raise an event without the engine) ----

	void HandleObjectPropertyChanged(UObject* Object, FPropertyChangedEvent& Event);
	void HandleLevelActorAdded(AActor* Actor);
	void HandleLevelActorDeleted(AActor* Actor);
	void HandleLevelActorListChanged();
	void HandlePostUndoRedo();
	void HandleMapChange(uint32 MapChangeFlags);
	void HandleMapOpened(const FString& Filename, bool bAsTemplate);
	void HandleSelectionChanged(UObject* Selection);
	void HandleEditorModeIDChanged(const FName& ModeId, bool bIsEntering);
	void HandleDirectoryChanged(const TArray<FFileChangeData>& Changes);

	UFUNCTION()
	void HandleJobChanged(const FHarmonyCaptureJobStatus& Status);
	UFUNCTION()
	void HandleJobFinished(bool bSuccess, const FString& Result);
	UFUNCTION()
	void HandleJobRefused(const FString& Reason);
	UFUNCTION()
	void HandleTrainingFinished(bool bSuccess, const FString& Result);

private:
	void BindEvents();
	void UnbindEvents();
	void UnbindModeManager();

	void HandlePackageSaved(const FString& PackageFileName, UPackage* Package, FObjectPostSaveContext Context);
	void HandleAssetEvent(const FAssetData& AssetData);
	void HandleAssetRenamed(const FAssetData& AssetData, const FString& OldObjectPath);
	void HandleEditorInitialized(double Duration);

	void OnModeEntered();
	void OnModeLeft();

	/** Inspects (or, with an override, only answers the policy), then the stamp, the busy flag, the watchers, the next
	    wording change, and OnViewChanged. */
	void Inspect(FName Reason);
	void CheckStamp();
	void ScheduleWordingChange();

	/** 30 Nov 2026: moves the rig's settings that aren't about capturing into its level (HarmonyLevelSettings.h), once. */
	bool MoveRigSettingsToLevel(AHarmonyCaptureRig* NewRig, bool bModeOpen);
	/** 30 Nov 2026: the package of the level whose settings moved this session (GetSettingsMovedNotice). */
	FString SettingsMovedPackage;
	/** Sets the rig, broadcasts OnRigChanged when it changed. */
	void SetRigInternal(AHarmonyCaptureRig* NewRig);
	/** Drops a rig that is gone (deleted, undone, another world) and falls back to another. True when the rig changed. */
	bool ValidateRig(const AActor* Ignore = nullptr);
	bool IsRigOfEditorWorld(const AActor* Actor) const;
	FString GetLevelKey() const;
	FString MakeExpansionKey(FName ItemKey) const;
	void RememberRig(const AHarmonyCaptureRig* InRig) const;
	FString RecallRigName() const;

	/** Clears what belongs to the old map: watchers, rig, override, state; then looks for a rig again. */
	void ResetForMap();

	/** Re-reads busy. Turning busy on or off asks for an immediate refresh, unless the state was read just now
	    (bJustInspected: the inspection that read busy also read what the job had done). */
	void UpdateBusy(bool bJustInspected = false);
	bool ComputeBusy() const;
	void UpdateEditLock();
	/** F14: the first time a progress read sees the training's live preview active while busy and in the mode, switches
	    Hide scene on in the rig's world, keeping Keep (the preview actor) visible. */
	void NoteTrainingPreview(bool bPreviewActive, const AActor* Keep);
	void AnnounceStart();
	void AnnounceEnd(const FText& Title, bool bSuccess);
	void Announce(const FText& Sentence);

	/** Notes the editor world's rigs (identity, not order); true when they differ from the last noted list. */
	bool NoteRigList();

	void UpdateWatchers();
	void DropWatchers();
	void BroadcastViewChanged();

	TWeakObjectPtr<AHarmonyCaptureRig> Rig;
	bool bAddViewUsesViewportFOV = false;   // 27 Nov 2026
	TWeakObjectPtr<UWorld> TestWorld;
	EHarmonyStep Step = EHarmonyStep::Setup;
	TMap<FString, EHarmonyStep> LastStepByLevel;
	TSet<FString> ExpandedRows;

	FHarmonyCaptureState State;
	FHarmonyCaptureState OverrideState;
	bool bHasOverride = false;
	int32 StateSerial = 0;
	double LastInspectionSeconds = -1.0;
	FDateTime LastInspectionUtc = FDateTime::MinValue();
	uint64 LastStamp = 0;
	bool bHasStamp = false;

	FHarmonyLiveProgress LiveProgress;
	/** The job status as last read (event, inspection or progress read): what the panel shows. */
	FHarmonyCaptureJobStatus JobStatus;
	/** The job status of the last OnJobChanged only: what the next event's phase, step and job id are compared with. A
	    progress read may see M1's new phase a frame before M1's event, so JobStatus can't be the comparison. */
	FHarmonyCaptureJobStatus LastEventJobStatus;
	FText LastAnnouncement;

	/** The editor world's rigs when last noted (HandleLevelActorListChanged, Inspect). */
	TArray<FObjectKey> LastRigList;
	bool bHasRigList = false;
	FHarmonyTrainingStatus TrainingStatus;
	double LastLiveProgressTime = -1.0;

	bool bBusy = false;
	TOptional<bool> BusyForTest;
	bool bEditLocked = false;
	bool bSceneAutoHidden = false;   // F14: HasAutoHiddenScene
	/** F8: GetVariantPreviewBase, and the rig whose variant source changed them. */
	TMap<FName, FName> VariantPreviewBase;
	/** 29 Nov 2026: GetPreviewVariants, and the asset (path) they are for. */
	TMap<FName, FName> PreviewVariants;
	FString PreviewVariantsAsset;
	/** 29 Nov 2026: GetExportOptions (Folder empty: the default), GetLastExportNote. */
	HarmonyExport::FOptions ExportOptions;
	FText LastExportNote;
	bool bLastExportNoteIsWarning = false;   // 7 Dec 2026: IsLastExportNoteWarning
	/** 30 Nov 2026: when the step last changed (FPlatformTime::Seconds; TickModel logs a slow frame soon after). */
	double StepChangedSeconds = 0.0;
	/** 30 Nov 2026: FindExportAssetOrStartLoading's load under way (the package's name; empty: none). */
	mutable FString ExportAssetLoading;
	TWeakObjectPtr<AHarmonyCaptureRig> VariantPreviewRig;
	/** Feedback round 2: IsExternalSource's choice while no folder is picked. */
	bool bExternalSourceChosen = false;
	/** Feedback round 2: a training finished well; once nothing runs, the splat is placed in the level if no actor shows it. */
	bool bPlaceSplatPending = false;
	/** The asset the finished training wrote (empty: not known); PlaceSplatIfPending places only the shown rig's own. */
	FString PendingPlaceAsset;
	void PlaceSplatIfPending();
	/** Feedback round 2: GetSceneView's choice, and the temporary actor that shows the fallback mesh (Mesh only). */
	EHarmonySceneView SceneView = EHarmonySceneView::Level;
	TWeakObjectPtr<AActor> SceneMeshActor;
	/** 27 Nov 2026: the temporary actor that shows the rig's splat in Splats when no actor in the level shows it (transient,
	    editor-only, out of the Outliner and the undo history: never saved, never copied into a capture's render). */
	TWeakObjectPtr<AActor> ScenePreviewSplat;
	/** Feedback round 2: the level doesn't show SceneView yet (a new choice, a splat placed or deleted): TickModel applies it. */
	bool bSceneViewDirty = true;
	/** What the last ApplySceneView saw: the view was live, and the live preview actor it kept or hid. A change applies again. */
	bool bSceneViewAppliedLive = false;
	TWeakObjectPtr<const AActor> SceneViewAppliedPreview;
	/** The level viewport the View last applied to (an FLevelEditorViewportClient, only compared): a click in another viewport
	    shows that one's View, or gives it the current one. */
	const void* SceneViewActiveViewport = nullptr;
	/** Whether View can be shown now (places the splat for Splats, spawns the mesh actor for Mesh): "" when it can. */
	FString CheckSceneView(EHarmonySceneView View);
	/** Feedback round 2: back to Level: shows the scene again and destroys the mesh actor (leaving the mode, a new map, another
	    rig). True when the view was Splat or Mesh. */
	bool ResetSceneView();
	/** Feedback round 2: puts SceneView in the level (see SetSceneView); falls back to Level when its splat or mesh is gone. */
	void ApplySceneView();
public:
	/** Feedback round 2: Generate's View is applied now: the mode is open, no sample, an editor world, and no job runs other
	    than a training that shows its live preview. */
	bool IsSceneViewLive() const;
private:
	/** Feedback round 2: the training's live preview actor while a training runs and shows one (null otherwise). */
	const AActor* GetLivePreviewActor() const;
	/** Feedback round 2: the training's preview actor in the editor world, also the one a finished training leaves. */
	const AActor* GetPreviewActorInLevel() const;
	/** Feedback round 2: the temporary actor that shows the rig's fallback mesh, spawned when needed; null and a reason when
	    there is no mesh to show. */
	AActor* EnsureSceneMeshActor(UWorld* World, FString& OutReason);
	/** Feedback round 2: the rig's splat asset (its output asset, else the one a capture would train). */
	FString GetSceneViewAsset() const;
	void DestroySceneMeshActor();
	/** 27 Nov 2026: the temporary splat actor for Splats (ScenePreviewSplat), spawned when needed; null and a reason when the
	    rig has no trained splat. */
	AActor* EnsureScenePreviewSplat(UWorld* World, FString& OutReason);
	void DestroyScenePreviewSplat();
	bool bModeActive = false;
	bool bPanelVisible = true;

	bool bGalleryShown = false;
	FName GalleryPage;

	/** Shared, not unique: the policy's type is private to the module, and a shared pointer deletes it where it was made. */
	TSharedPtr<FHarmonyRefreshPolicy> Policy;
	FTSTicker::FDelegateHandle TickerHandle;
	/** An asset registry event for the output asset came from another thread; the next tick turns it into a request. */
	std::atomic<bool> bAssetEventPending { false };

	bool bEventsBound = false;
	FDelegateHandle PropertyChangedHandle;
	FDelegateHandle ActorAddedHandle;
	FDelegateHandle ActorDeletedHandle;
	FDelegateHandle ActorListChangedHandle;
	FDelegateHandle PostUndoRedoHandle;
	FDelegateHandle MapChangeHandle;
	FDelegateHandle MapOpenedHandle;
	FDelegateHandle SelectionChangedHandle;
	FDelegateHandle PackageSavedHandle;
	FDelegateHandle AssetAddedHandle;
	FDelegateHandle AssetRemovedHandle;
	FDelegateHandle AssetRenamedHandle;
	FDelegateHandle EditorInitializedHandle;
	FDelegateHandle LevelEditorCreatedHandle;
	/** Licensing v1: UE::Harmony::Licensing::OnStatusChanged (sign-in, renewal, sign-out, expiry) refreshes the panel. */
	FDelegateHandle LicenceStatusHandle;
	TWeakObjectPtr<UHarmonyCaptureJobSubsystem> BoundJobs;
	TWeakObjectPtr<UHarmonyTrainingEditorSubsystem> BoundTraining;

	FEditorModeTools* BoundModeManager = nullptr;
	FDelegateHandle ModeChangedHandle;

	/** Watched folder -> its handle. */
	TMap<FString, FDelegateHandle> Watchers;
};
