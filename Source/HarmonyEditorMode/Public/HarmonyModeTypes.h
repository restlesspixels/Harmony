// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HarmonyCaptureJobSubsystem.h"  // EHarmonyCaptureJobKind (A2 appends CaptureTrainAndBake: never switch on it without a default)
#include "HarmonyCaptureState.h"         // EHarmonyItemStatus
#include "HarmonyStateMessage.h"         // EHarmonyStep, EHarmonyMessageSeverity

#include "HarmonyModeTypes.generated.h"

/**
 * The Harmony editor mode's view structs and enums (Docs/Refinement/harmony-editor-mode-m2-design.md 1.4, 2.2). The view
 * model fills these from M1's FHarmonyCaptureState; the shared components take them and nothing from M1 but the status
 * enum, so the gallery and the tests build every component from plain data.
 *
 * Conventions: a progress or fraction below 0 means "not known"; an empty FText hides the part it fills; every disabled
 * control carries a reason (UI guide 5). Structs are USTRUCTs so the view can be written as JSON
 * (GetHarmonyModeViewJson) with FJsonObjectConverter; delegates and the row's children are plain members (not reflected),
 * which the view JSON writes itself.
 */

namespace HarmonyEditorMode
{
	/**
	 * The mode's ID, "EM_Harmony": the one name used everywhere (UHarmonyEdMode::EM_Harmony is built from it). A plain
	 * string constant, so it is safe in static initialisers of any file; GetModeId() gives the FName.
	 */
	inline constexpr const TCHAR* ModeIdName = TEXT("EM_Harmony");

	inline FName GetModeId()
	{
		static const FName Id(ModeIdName);
		return Id;
	}
}

/** The two sizes of the status chip (1.3, 1.4.1). */
UENUM(BlueprintType)
enum class EHarmonyChipSize : uint8
{
	/** 16 unit icon, normal text; step headers. */
	Regular,
	/** 12 unit icon, small text; stepper tabs. */
	Compact
};

/** The two button weights (1.4.7). */
UENUM(BlueprintType)
enum class EHarmonyButtonWeight : uint8
{
	Primary,
	Secondary
};

/** The scripted answer for the consequence dialog (2.3, 2.7). Ask is the default and comes back after one use. */
UENUM(BlueprintType)
enum class EHarmonyModeDialogAnswer : uint8
{
	/** Show the dialog; in an unattended run, decline. */
	Ask,
	Confirm,
	Decline
};

/** Feedback round 2: what Generate's View choice shows in the level. Splat and Mesh hide the rest of the level for a while
    (the editor's temporary hide: not saved, not undoable). */
UENUM(BlueprintType)
enum class EHarmonySceneView : uint8
{
	/** The whole level. */
	Level,
	/** Only the actors that show the rig's splat. */
	Splat,
	/** Only the fallback mesh, on a temporary actor at the origin. */
	Mesh
};

/** A clickable thing that is not a message's fix: a row button, a row menu entry, a Detail link, an overlay button. */
USTRUCT(BlueprintType)
struct HARMONYEDITORMODE_API FHarmonyButtonView
{
	GENERATED_BODY()

	/** Starts with a verb; at most 18 characters for a button (1.4.7). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText Label;

	/** What it does, by name ("show_in_explorer", "browse_to_asset", "copy_details", "cancel_job", a fix action, ...). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FName Action;

	/** What it acts on, when the action needs it: a path, an asset, an item key. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FString Argument;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	EHarmonyButtonWeight Weight = EHarmonyButtonWeight::Secondary;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	bool bEnabled = true;

	/** Why it is disabled and what to do; required when bEnabled is false. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText DisabledReason;

	/** At most three sentences. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText Tooltip;

	/**
	 * M5 (stage 5U1, design 2.6, D94): the control changes nothing that the lock protects (the live preview's Hide scene and
	 * View from camera), so a locked row (FHarmonyRowData::bLocked) leaves it as it is: it keeps its own bEnabled and reason
	 * instead of the row's LockedReason. Off by default: every other row button is disabled while a job runs.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	bool bAllowedWhileLocked = false;

	/** Optional direct handler; when unbound, the owner handles Action. Not reflected. */
	FSimpleDelegate OnClicked;

	/**
	 * M4 (D71): an optional reason the widget asks for every frame it draws the control, for a control whose state follows
	 * something no inspection reports (Excluded from splat's "Add selected", disabled while no actor is selected in the
	 * level). Non-empty: the control is drawn disabled, greyed, with that reason as its tooltip, and a click does nothing;
	 * empty: bEnabled and DisabledReason decide. Unbound: never asked. Not reflected (the view JSON writes the reason it gives
	 * at the time, GetEffectiveDisabledReason).
	 */
	TFunction<FText()> PollDisabledReason;

	/** Enabled now: bEnabled, and no polled reason. */
	bool IsEnabledNow() const
	{
		return bEnabled && !(PollDisabledReason && !PollDisabledReason().IsEmpty());
	}

	/** Why it is disabled now: the polled reason when there is one, else DisabledReason; empty while enabled. */
	FText GetEffectiveDisabledReason() const
	{
		if (PollDisabledReason)
		{
			FText Polled = PollDisabledReason();
			if (!Polled.IsEmpty())
			{
				return Polled;
			}
		}
		return bEnabled ? FText::GetEmpty() : DisabledReason;
	}

	/** This control as drawn now: bEnabled and DisabledReason set from the polled reason (the poll itself is kept). */
	FHarmonyButtonView ResolvedNow() const
	{
		FHarmonyButtonView Out = *this;
		const bool bNow = IsEnabledNow();
		if (!bNow)
		{
			Out.DisabledReason = GetEffectiveDisabledReason();
		}
		Out.bEnabled = bNow;
		return Out;
	}
};

/** One message as the panel draws it: a callout entry (Blocking) or an inline warning (Affects the result). */
USTRUCT(BlueprintType)
struct HARMONYEDITORMODE_API FHarmonyMessageView
{
	GENERATED_BODY()

	/** The message's code (M1's FHarmonyStateMessage::Code); the fix handlers are called with it. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FName Code;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	EHarmonyMessageSeverity Severity = EHarmonyMessageSeverity::Info;

	/** What happened: the callout's title, or the inline warning's short phrase (at most about 50 and 40 characters). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText Title;

	/** Why it matters; without a fix, it ends with what to do (or "Nothing to do here."). The inline warning's tooltip. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText Body;

	/** The fix button's or link's label; empty when M2 implements no fix for it (then nothing is drawn). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText FixLabel;

	/** The fix action's name (M1's FixAction), for the view JSON and the fix handlers. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FName FixAction;

	/** The fix's tooltip: the message's "what to do" sentence. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText FixTooltip;

	/** Why the fix can't run now (a job runs and the fix would change something); empty: it can. A link with a reason is drawn
	    disabled, with the reason as its tooltip (UI guide 5: never a disabled control without a reason). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText FixDisabledReason;

	/** M4 (D71): an optional reason asked for every frame the fix link is drawn (FHarmonyButtonView::PollDisabledReason's
	    rule); non-empty disables the link with it. Not reflected. */
	TFunction<FText()> PollFixDisabledReason;

	/** Licensing v1: a second fix button beside the first (the callout only): Check again on a licence refusal the account
	    can fix (payment_required, licence_refused), next to the licence server's own button. Empty label: none. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText SecondFixLabel;

	/** The second fix's action name (check_licence_again); the callout runs it through FHarmonyModeActions::RunFixAction. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FName SecondFixAction;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText SecondFixTooltip;

	bool HasFix() const { return !FixLabel.IsEmpty(); }
	bool HasSecondFix() const { return !SecondFixLabel.IsEmpty() && !SecondFixAction.IsNone(); }
	bool IsFixEnabled() const { return GetFixDisabledReasonNow().IsEmpty(); }

	/** Why the fix can't run now: the polled reason when there is one, else FixDisabledReason; empty when it can. */
	FText GetFixDisabledReasonNow() const
	{
		if (PollFixDisabledReason)
		{
			FText Polled = PollFixDisabledReason();
			if (!Polled.IsEmpty())
			{
				return Polled;
			}
		}
		return FixDisabledReason;
	}
};

/** One stepper tab (1.4.3). */
USTRUCT(BlueprintType)
struct HARMONYEDITORMODE_API FHarmonyStepperTab
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	EHarmonyStep Step = EHarmonyStep::Setup;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText Title;

	/** The step's rolled-up status. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	EHarmonyItemStatus Status = EHarmonyItemStatus::NotStarted;

	/** 0 to 1 for In progress and Paused; below 0: not known (the bar is full width and striped). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	float Progress = -1.f;

	/** The step's summary sentence: the tab's tooltip. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText Summary;

	/** 29 Nov 2026: the chip's word when not the status's own: Preview says "Ready" (nothing in it is done or not done). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText StatusWord;

	/**
	 * Feedback round 1 (F3): the step can't be opened from the stepper now (Capture and Generate while the level has no capture
	 * rig). The tab is drawn disabled, LockedReason is its tooltip, and neither a click nor Ctrl+1 to Ctrl+3 opens it. Scripts
	 * (SetHarmonyModeStep) still open any step.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	bool bLocked = false;

	/** Why the tab is locked and what to do (required when bLocked). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText LockedReason;

	/**
	 * Feedback round 1 (F3, for F9): the step doesn't apply and its tab isn't drawn (Capture while the data source is the
	 * user's own folder). A hidden tab takes no space and can't be opened from the stepper or the shortcuts.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	bool bHidden = false;

	/** The stepper (a click, Enter, Ctrl+1 to Ctrl+3) may open this step. */
	bool CanOpen() const { return !bLocked && !bHidden; }
};

/** The next-step link under a step summary (0.3, 1.4.2): "Next: train the splat in Generate". */
USTRUCT(BlueprintType)
struct HARMONYEDITORMODE_API FHarmonyNextStepView
{
	GENERATED_BODY()

	/** Empty hides the line. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText Text;

	/** The step the link opens. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	EHarmonyStep Step = EHarmonyStep::Setup;

	bool IsShown() const { return !Text.IsEmpty(); }
};

/** One line of an item row's Detail area. */
USTRUCT(BlueprintType)
struct HARMONYEDITORMODE_API FHarmonyDetailLine
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText Text;

	/** A path stays on one line and keeps its end, with the full path in the tooltip (1.4); other lines wrap. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	bool bIsPath = false;
};

/** One item row (1.4.4): a status row, a group row with children, or a settings row (no chip). */
USTRUCT(BlueprintType)
struct HARMONYEDITORMODE_API FHarmonyRowData
{
	GENERATED_BODY()

	/** M1's item key ("splat", "variant.<set>.<option>", "variants"), or "settings.<step>" for a settings row. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FName Key;

	/** The panel's label for the item, or "Set / Option" for a variant (see bIsVariantName). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText Name;

	/** The name is "Set / Option": a shortened name shortens the set and keeps the option whole. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	bool bIsVariantName = false;

	/**
	 * M6 (stage 6A, design 2.3): what the row is, at most three sentences ("The trained splat, saved in the output asset.").
	 * The name's tooltip: this alone while the name is whole; the full name, a blank line and this while it is shortened.
	 * Empty: the name's tooltip is the full name while shortened, else none (M2's rule).
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText NameTooltip;

	/** False for a settings row. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	bool bHasChip = true;

	/**
	 * Feedback round 2: drawn always open, as a section rather than a row: no expander, chip or menu; the name (when there is
	 * one) is the section's heading, and the Detail, its content and the children always show. The settings rows (no name:
	 * their details view's groups are the headings) and Setup's Volumes and Excluded from splat.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	bool bFlat = false;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	EHarmonyItemStatus Status = EHarmonyItemStatus::NotStarted;

	/** 0 to 1; below 0: not known. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	float Progress = -1.f;

	/** Line 2; empty collapses it (and a running or paused item shows none: the card carries the progress). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText Summary;

	/**
	 * M5 (stage 5U1): the summary is shown whatever the status, for a Paused or In progress row whose state no progress card
	 * carries (saved training: "Stopped at step 12,000 of 30,000 · can resume") and for the folder drop hint. Off: M2's rule.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	bool bAlwaysShowSummary = false;

	/** Affects-the-result messages placed on this row; at most two drawn, then "+N more". */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	TArray<FHarmonyMessageView> Warnings;

	/** At most two (UI guide 5); anything else goes in the menu. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	TArray<FHarmonyButtonView> Buttons;

	/** The "..." menu: Show in Explorer, Browse to asset, Copy details, the row's fix. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	TArray<FHarmonyButtonView> MenuEntries;

	/** M1's Details, then the full text of every message placed on this row. Empty with no links: no expander. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	TArray<FHarmonyDetailLine> DetailLines;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	TArray<FHarmonyButtonView> DetailLinks;

	/** While a job runs: buttons disabled with LockedReason; expander, Detail and menu keep working. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	bool bLocked = false;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText LockedReason;

	/**
	 * A group's children. The view model always fills them, expanded or not: HasDetail counts them, so a collapsed group with
	 * children and no Detail lines still gets its expander. Only the child row widgets are built while the row is expanded
	 * (1.4.4). Not reflected: UHT does not allow a struct to hold an array of itself.
	 */
	TArray<FHarmonyRowData> Children;

	bool HasDetail() const { return DetailLines.Num() > 0 || DetailLinks.Num() > 0 || Children.Num() > 0; }
};

/** The progress card and the viewport strip (1.4.10). */
USTRUCT(BlueprintType)
struct HARMONYEDITORMODE_API FHarmonyProgressData
{
	GENERATED_BODY()

	/** What kind of job ("Capturing", "Training", "Baking variants"). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText Title;

	/** "Rendering - capture 1 of 1"; starts with the rig's label for a job of another rig. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText Line;

	/** 0 to 1; below 0: not known (striped, full width). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	float Fraction = -1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	bool bPaused = false;

	/** Up to two. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	TArray<FText> Notes;

	/** Up to three; all secondary while running, exactly one primary ("Resume") while paused. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	TArray<FHarmonyButtonView> Buttons;

	/** Feedback 1 F10: a capture renders (offscreen): the card shows the latest finished frame as a small thumbnail, once
	    the render has one (HarmonyTrainingEditor::GetCaptureThumbnail). The viewport strip shows none. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	bool bShowsCaptureThumbnail = false;
};

/**
 * M5 (stage 5U1, design 1.3, 2.6, D81): a step as a drop target for one folder (Generate's data source). The step view
 * accepts an external drag of exactly one folder while bAccepts is true, and while such a drag is over the step it draws
 * Hint as the summary of the row RowKey ("Drop to train from this folder" on the Splat row). bAccepts false (the default,
 * and while a job runs): the step takes no drop and draws no hint.
 */
USTRUCT(BlueprintType)
struct HARMONYEDITORMODE_API FHarmonyFolderDropView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	bool bAccepts = false;

	/** The top-level row that shows the hint; none: the hint is drawn nowhere (the drop still works). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FName RowKey;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText Hint;
};

/** What the consequence dialog asks (1.4.8, 1.6 E). */
USTRUCT(BlueprintType)
struct HARMONYEDITORMODE_API FHarmonyConsequence
{
	GENERATED_BODY()

	/** A question: "Retrain the base splat?" */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText Title;

	/** Paragraphs: what the action does, what it replaces, removes or leaves out of date, the lock, the cost. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	TArray<FText> Body;

	/** Repeats the action ("Retrain and re-bake"); never "OK" or "Yes". */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	FText ConfirmLabel;

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Editor Mode")
	EHarmonyCaptureJobKind ActionKind = EHarmonyCaptureJobKind::None;
};

/** A stepper tab was chosen. */
DECLARE_DELEGATE_OneParam(FOnHarmonyStepChosen, EHarmonyStep /*Step*/);
/** A message's fix was clicked (callout button, inline warning link): the message's code. */
DECLARE_DELEGATE_OneParam(FOnHarmonyFix, FName /*Code*/);
/** A row was expanded or collapsed. */
DECLARE_DELEGATE_TwoParams(FOnHarmonyRowExpansionChanged, FName /*RowKey*/, bool /*bExpanded*/);
/** A row's button, menu entry or Detail link without its own OnClicked was clicked. */
DECLARE_DELEGATE_TwoParams(FOnHarmonyRowAction, FName /*RowKey*/, const FHarmonyButtonView& /*Button*/);
/** M5: one folder was dropped on a step (its full path, no trailing separator). */
DECLARE_DELEGATE_OneParam(FOnHarmonyFolderDropped, const FString& /*FolderPath*/);
