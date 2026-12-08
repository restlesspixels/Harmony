// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HarmonyCaptureState.h"     // FHarmonyCaptureState
#include "HarmonyModeTypes.h"        // EHarmonyModeDialogAnswer
#include "HarmonyStateMessage.h"     // EHarmonyStep
#include "Kismet/BlueprintFunctionLibrary.h"

#include "HarmonyModeLibrary.generated.h"

class AHarmonyCaptureRig;
class FEditorModeTools;

/**
 * Harmony mode control for Blueprint and Python (Docs/Refinement/harmony-editor-mode-m2-design.md 2.3); in Python
 * unreal.HarmonyModeLibrary, functions in snake case. Every action goes through the same code as the panel's buttons
 * (FHarmonyModeActions), so a script presses the same buttons a person does. Game thread only.
 *
 * - The mode manager is reached only through ULevelEditorSubsystem::GetLevelEditorModeManager(), which is null in a
 *   commandlet and before the level editor exists; then EnterHarmonyMode and ExitHarmonyMode return false with one log line,
 *   and IsHarmonyModeActive returns false. GLevelEditorModeTools() is never called (it stops a commandlet).
 * - The step, the rig and the gallery are held by the model (UHarmonyModeModel), so they can be set before the mode is
 *   entered and survive leaving it.
 * - The scripted answer is safe to forget: it applies to the next library action only (never to a click in the panel), and
 *   goes back to Ask after one use and when the mode is left. With Ask, a library action in an unattended run declines with
 *   one log line instead of opening the dialog.
 * - CaptureHarmonyModePanel and MeasureHarmonyModePanel draw a new panel on the model: the mode need not be active, but they
 *   need a real renderer (under -nullrhi they return false and -1).
 */
UCLASS()
class HARMONYEDITORMODE_API UHarmonyModeLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// ---- Mode ----

	/** Activates Harmony mode in the level editor (as its Modes menu does). When it is already active, opens its tab again or
	    brings it to the front instead. True when it is active afterwards. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode")
	static bool EnterHarmonyMode();

	/** Leaves Harmony mode by activating the default mode (the level editor's own way out). True when Harmony mode is not
	    active afterwards (also when it was not active). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode")
	static bool ExitHarmonyMode();

	/** Harmony mode is active in the level editor. */
	UFUNCTION(BlueprintPure, Category = "Harmony|Editor Mode")
	static bool IsHarmonyModeActive();

	// ---- Step and rig ----

	/** Opens Step in the panel (remembered for this level for the editor session). True when there is a model. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode")
	static bool SetHarmonyModeStep(EHarmonyStep Step);

	/** The step the panel shows. */
	UFUNCTION(BlueprintPure, Category = "Harmony|Editor Mode")
	static EHarmonyStep GetHarmonyModeStep();

	/** Makes Rig the panel's rig. It must be a capture rig of the editor's level (not the Play In Editor copy); null clears.
	    True when the rig is now the panel's. Remembered as the level's last-used rig (not in an unattended run). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode")
	static bool SetHarmonyModeRig(AHarmonyCaptureRig* Rig);

	/** The panel's rig; null for none. */
	UFUNCTION(BlueprintPure, Category = "Harmony|Editor Mode")
	static AHarmonyCaptureRig* GetHarmonyModeRig();

	/** What "Create capture rig" does: spawns a rig where the active viewport looks, selects it and makes it the panel's rig,
	    in one undoable transaction. Null when it was refused (a sample state is shown, or editing is locked); the reason is
	    logged. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode")
	static AHarmonyCaptureRig* CreateHarmonyModeRig();

	// ---- State ----

	/** Inspects now, ignoring the panel's refresh throttle, and returns the state (a state override while one is set). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode")
	static FHarmonyCaptureState RefreshHarmonyMode();

	/** The state the panel shows now (the last inspection, or the override); no work. */
	UFUNCTION(BlueprintPure, Category = "Harmony|Editor Mode")
	static FHarmonyCaptureState GetHarmonyModeState();

	/** Everything the panel draws, as JSON: the mode header, the stepper, and for each of the three steps its header,
	    next-step link, callout messages, primary action and rows (with their warnings, Detail and children), the progress
	    card, and where each message of the state is placed. "{}" without a model. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode")
	static FString GetHarmonyModeViewJson();

	/** Expands or collapses the row ItemKey of the panel's rig ("capture.base", "variants", "settings.capture", ...). Kept for
	    the editor session. True when there is a model. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode")
	static bool SetHarmonyModeRowExpanded(FName ItemKey, bool bExpanded);

	// ---- Actions (the same code path as the buttons) ----

	/** Presses the open step's primary button. "" when it was done or the job started, else the reason. A job start is
	    confirmed through the consequence dialog, answered by SetHarmonyModeDialogAnswer for this call. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode")
	static FString RunHarmonyModePrimaryAction();

	/** Feedback round 1 (F2): presses the open step's other footer button, the forward action ("Go to Generate" opens that
	    step, "Place in level" places the splat). RunHarmonyModePrimaryAction still starts the step's own job, whichever of
	    the two is drawn blue. "" when done, else the reason ("this step has no second button" when there is none). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode")
	static FString RunHarmonyModeSecondaryAction();

	/** Runs the fix of the message MessageCode (a callout's button, an inline warning's link). "" when done, else the reason. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode")
	static FString RunHarmonyModeFix(FName MessageCode);

	/**
	 * M4 (G44): presses a row's control as a click does: the button, menu entry or Detail link whose action is Action on the
	 * row ItemKey of the panel's view ("volumes" with "add_include_volume", "volume.<component name>" with "switch_volume",
	 * "excluded.<actor path>" with "include_actor", ...), or the fix link of an inline warning on that row whose fix is
	 * Action. The control is taken from the view as drawn now, so a disabled one returns its reason (the lock, "Select the
	 * actors to leave out first") and does nothing. "" when done, else the reason.
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode")
	static FString RunHarmonyModeRowAction(FName ItemKey, FName Action);

	/** M5: presses a button of the progress card as a click does ("pause_training", "resume_training", "stop_and_keep",
	    "cancel_training", "cancel_job"): the card's button with that action as drawn now (a disabled one returns its reason).
	    "" when done, else the reason. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode")
	static FString RunHarmonyModeProgressAction(FName Action);

	/** M5 (design 1.3, D91): what dropping Folder on Generate does: checks it (a readable manifest, else CheckDatasetFolder),
	    writes its manifest when it has none, and sets the rig's Train from to it in one undoable transaction. A folder that
	    can't be used changes nothing and returns the plain reason. "" when the rig now trains from the folder. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode")
	static FString DropHarmonyModeFolder(const FString& Folder);

	// ---- Consequence dialog ----

	/** The answer to the consequence dialog for the next library action only: Ask (the default), Confirm or Decline. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode")
	static void SetHarmonyModeDialogAnswer(EHarmonyModeDialogAnswer Answer);

	UFUNCTION(BlueprintPure, Category = "Harmony|Editor Mode")
	static EHarmonyModeDialogAnswer GetHarmonyModeDialogAnswer();

	/** The last consequence asked for, as JSON: title, body, confirm_label, action, answer, how ("scripted", "unattended",
	    "dialog"), from_script, time_utc; "{}" before the first. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode")
	static FString GetLastHarmonyModeConsequence();

	// ---- Review tooling ----

	/** Renders the mode's panel (not the viewport) to a PNG at Path, Width Slate units wide; Height 0 is as tall as the content,
	    above 0 exactly that tall (content that would scroll shows clipped). True when the PNG was written. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode")
	static bool CaptureHarmonyModePanel(const FString& Path, int32 Width = 400, int32 Height = 0);

	/** The height the panel's content needs at Width, with every row as it is; -1 when it can't be measured (no renderer). */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode")
	static int32 MeasureHarmonyModePanel(int32 Width = 400);

	/** Shows the component gallery in the panel (Page None: every section), or hides it. False when it can't be shown. */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode")
	static bool ShowHarmonyModeGallery(bool bShow, FName Page = NAME_None);

	UFUNCTION(BlueprintPure, Category = "Harmony|Editor Mode")
	static bool IsHarmonyModeGalleryShown();

	// ---- C++ only ----

	/** The level editor's mode manager, or null (a commandlet, no level editor yet, or the test override). */
	static FEditorModeTools* GetModeManager();

	/** Tests: act as if there were no level editor (GetModeManager returns null while set). */
	static void SetNoLevelEditorForTest(bool bNoLevelEditor);
};
