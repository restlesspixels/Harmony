// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Internationalization/Text.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "HarmonyStateMessage.generated.h"

/**
 * Editor mode M1 (Docs/Refinement/harmony-editor-mode-m1-design.md 5.2): what the capture job's start check
 * (UHarmonyCaptureJobSubsystem::CheckStart) and the state function tell the user, as data. Every text comes from one
 * table (HarmonyStateText.cpp), keyed by a code, so the same situation reads the same everywhere and can be translated;
 * raw strings (refusal texts, paths, messages from disk) go only into Details.
 */

/**
 * The capture job's actions (the rig's Capture buttons; UHarmonyCaptureJobSubsystem). Declared here, not in
 * HarmonyCaptureJobSubsystem.h, so that a state message can say which actions it refuses (FHarmonyStateMessage::Blocks):
 * HarmonyCaptureJobSubsystem.h includes this header, so code that used the enum from there sees it as before (M2 stage A1).
 * Python: unreal.HarmonyCaptureJobKind. Later stages append values: never switch on it exhaustively without a default.
 */
UENUM(BlueprintType)
enum class EHarmonyCaptureJobKind : uint8
{
	None,
	CaptureOnly,
	CaptureAndTrain,
	BakeVariants,
	RetrainFromLastCapture,
	/** The one-go job of M2 gap G21 (design 3.3): Bake variants with Reuse base off, whatever the rig's setting: it
	    captures the scene, trains the splat, then captures and bakes every variant. Labelled "Capture, train and bake"
	    without a splat, "Retrain and re-bake" with one. Its run record's kind is bake_variants. */
	CaptureTrainAndBake,
	/** M5 (design 2.4, D105): a retrain that carries on from the asset's saved training (its checkpoint), then re-bakes
	    the variants like any retrain. Declared in stage 5J1; UHarmonyCaptureJobSubsystem::ResumeTraining arrives in 5T2
	    (until then CheckStart and Start refuse it as no_job_kind). */
	ResumeTraining,
	/** 27 Nov 2026: renders the rig's added views and trains them into the splat as it is (UHarmonyCaptureJobSubsystem::
	    TrainAddedViews). Its run record's kind is capture_and_train. */
	TrainAddedViews
};

/** How much a message matters. */
UENUM(BlueprintType)
enum class EHarmonyMessageSeverity : uint8
{
	/** The action cannot run until this is fixed. */
	Blocking,
	/** The action runs, but the result is not what the user may expect. */
	AffectsResult,
	/** Worth knowing; nothing to fix. */
	Info
};

/** The steps of the capture workflow, in the order the UI shows them. */
UENUM(BlueprintType)
enum class EHarmonyStep : uint8
{
	Setup,
	Capture,
	Generate,
	/** 28 Nov 2026: shows what Generate made (the splat, its fallback mesh) in the level. No message is placed here. */
	Preview,
	/** 29 Nov 2026: writes the splat or its fallback mesh as files (.harmony, .ply, .spz, .glb). No state step: the panel
	    builds it from the asset. Last, so the steps' indexes stay. */
	Export
};

USTRUCT(BlueprintType)
struct HARMONYTRAININGEDITOR_API FHarmonyStateMessage
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	EHarmonyMessageSeverity Severity = EHarmonyMessageSeverity::Info;

	/** The step whose row shows the message. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	EHarmonyStep Step = EHarmonyStep::Setup;

	/** The item the message is about (setup.rig, setup.output_asset, capture.base, splat, ...); none for the step itself. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName ItemKey;

	/** The text table's key: stable, for scripts and tests. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName Code;

	/** What happened, in a few words (M2 gap G2): a callout's title (about 50 characters at most) and, for a message that
	    affects the result, the inline warning's phrase (about 40). Names and paths in it are shortened (ShortenNameForText). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FText Title;

	/** Why it matters, in plain language. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FText Text;

	/** What to do about it ("Nothing to do" when nothing). */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FText Fix;

	/** A UI action that fixes it (save_level, go_to_capture, check_out_output_asset, ...); none when the fix is the user's to
	    make. Only the actions of GetImplementedFixActions have a FixLabel. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FName FixAction;

	/** The fix button's or link's text, a verb of at most 18 characters ("Check out", "Go to Capture"); empty when the
	    editor mode cannot do the fix itself (then Fix is the sentence to show). M2 gap G3. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	FText FixLabel;

	/** The actions a Blocking message refuses (each code once in FHarmonyCaptureState::Messages, with every action that
	    gave it); empty for the other severities. M2 gap G4. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<EHarmonyCaptureJobKind> Blocks;

	/** The technical facts: for a Blocking message of CheckStart, Details[0] is the job's refusal text, as Start returns it. */
	UPROPERTY(BlueprintReadOnly, Category = "Harmony|Capture State")
	TArray<FString> Details;
};

namespace HarmonyTrainingEditor
{
	/** One row of the text table. A message row has a Title; an item's code may give its own Summary (the row's text in
	    an item's place); Short is the few words a joined sentence or a group's reason uses. */
	struct FHarmonyStateTextEntry
	{
		/** A message's title (empty for a row that is only an item's code or a run's reason). */
		FText Title;
		FText Text;
		FText Fix;
		FName FixAction;
		/** Set only when FixAction is one the editor mode implements (GetImplementedFixActions). */
		FText FixLabel;
		/** An item's summary when it differs from Text (the message's sentence); empty: Text. */
		FText Summary;
		/** A short phrase of the reason (about 30 characters), sentence case; empty: Text. */
		FText Short;
	};

	/** The table's row for Code; null when the table has none. */
	HARMONYTRAININGEDITOR_API const FHarmonyStateTextEntry* FindStateText(FName Code);

	/** The row's Text, formatted with Args ({Name} arguments); the code itself when the table has no such row. */
	HARMONYTRAININGEDITOR_API FText GetStateText(FName Code, const FFormatNamedArguments& Args = FFormatNamedArguments());

	/** What an item with this code says: the row's Summary, else its Text (formatted with Args); the code itself when the
	    table has no such row. */
	HARMONYTRAININGEDITOR_API FText GetStateSummary(FName Code, const FFormatNamedArguments& Args = FFormatNamedArguments());

	/** The row's Short phrase, else its Text (formatted with Args); the code itself when the table has no such row. */
	HARMONYTRAININGEDITOR_API FText GetStateShort(FName Code, const FFormatNamedArguments& Args = FFormatNamedArguments());

	/** A message with the table's Title, Text, Fix, FixLabel and FixAction for Code (formatted with Args). TextCode names
	    another row whose words are used while the message keeps Code (a second wording of one situation, such as
	    output_asset_read_only without source control); none: Code's own row. An unknown code gives the code as Text and an
	    empty Fix, and logs a warning once: every code a caller uses must have a row. */
	HARMONYTRAININGEDITOR_API FHarmonyStateMessage MakeStateMessage(EHarmonyMessageSeverity Severity, EHarmonyStep Step, FName ItemKey, FName Code,
		TArray<FString> Details = TArray<FString>(), const FFormatNamedArguments& Args = FFormatNamedArguments(), FName TextCode = NAME_None);

	/** Every code the table has (tests check that each has a Text and a Fix). */
	HARMONYTRAININGEDITOR_API TArray<FName> GetStateTextCodes();

	/** The fix actions the editor mode carries out itself (M2 notes, stage 0, table J): only these get a FixLabel. */
	HARMONYTRAININGEDITOR_API TConstArrayView<FName> GetImplementedFixActions();

	/** The fix action of an item (ItemKey) whose code is Code: the row's FixAction, except where one code is on several
	    items whose fixes differ. output_turned_off (output.lighting_probe, output.shadow_proxy, output.reflection_proxy)
	    opens each output's own setting: set_lighting_probe_output, set_shadow_output, set_reflection_output (M3 D39).
	    None when the table has no row for Code. */
	HARMONYTRAININGEDITOR_API FName GetItemFixAction(FName ItemKey, FName Code);

	/** The row that words a read-only output asset now: output_asset_read_only (check it out) while a source control
	    provider is enabled, else output_asset_read_only_on_disk (make it writable). The message's code stays
	    output_asset_read_only either way. */
	HARMONYTRAININGEDITOR_API FName GetReadOnlyAssetTextCode();

	// ---- the sentence table: step summaries, joined phrases, consequence texts (no code, no fix) ---------------------------

	/** A sentence of the sentence table (HarmonyStateText.cpp), formatted with Args; the key itself, and a warning once,
	    when there is none. */
	HARMONYTRAININGEDITOR_API FText GetStateSentence(FName Key, const FFormatNamedArguments& Args = FFormatNamedArguments());

	/** Every key of the sentence table (the tests format each one and check its length). */
	HARMONYTRAININGEDITOR_API TArray<FName> GetStateSentenceKeys();

	// ---- how names, paths and numbers read in a sentence (UI guide 6, M2 design 1.4) ---------------------------------------

	/** A name inside a sentence: as it is up to MaxChars, else its first and last 12 characters with an ellipsis between. */
	HARMONYTRAININGEDITOR_API FString ShortenNameForText(const FString& Name, int32 MaxChars = 28);

	/** A path inside a sentence: its end, at most MaxChars, starting at a folder when it can ("…/Datasets/Showroom"). */
	HARMONYTRAININGEDITOR_API FString ShortenPathForText(const FString& Path, int32 MaxChars = 28);

	/** A count as people read it: up to 9,999 in full ("1,234"), then "30k", "12.5k", then "1.2 M". */
	HARMONYTRAININGEDITOR_API FText FormatCompactCount(int64 Count);

	/** A count to two significant figures, as an "about" number: 4,324 reads "4,300", 15 reads "15". */
	HARMONYTRAININGEDITOR_API FText FormatAboutCount(int64 Count);

	/** How long ago Then was: "just now", "5 minutes ago", "2 hours ago", "2 days ago", "3 months ago". Empty for MinValue. */
	HARMONYTRAININGEDITOR_API FText FormatTimeAgo(const FDateTime& ThenUtc, const FDateTime& NowUtc);

	/** A disk size: "820 MB", "3.1 GB". */
	HARMONYTRAININGEDITOR_API FText FormatDiskSize(int64 Bytes);

	/** "Asset is read-only" as it reads after the first clause of a joined sentence ("asset is read-only"): the first
	    letter in lower case unless the first word is a name (a capital after its first letter, or a digit). */
	HARMONYTRAININGEDITOR_API FString LowerFirstForJoin(const FString& Phrase);
}

/** The text table for Blueprint and Python: a UI that shows a run record's reason code, or a message it kept. */
UCLASS()
class HARMONYTRAININGEDITOR_API UHarmonyStateTextLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** The table's row for Code. False (and empty texts) when it has none. */
	UFUNCTION(BlueprintPure, Category = "Harmony|Capture State")
	static bool GetStateText(FName Code, FText& Text, FText& Fix, FName& FixAction);

	/** The words the editor mode adds to the row for Code (M2 gaps G1 to G3): a message's Title, the FixLabel of a fix the
	    mode can do, an item's own Summary and the Short phrase (each empty when the row has none). False when there is no
	    such row. */
	UFUNCTION(BlueprintPure, Category = "Harmony|Capture State")
	static bool GetStateTextExtras(FName Code, FText& Title, FText& FixLabel, FText& Summary, FText& Short);
};
