// Copyright Restless Pixels. All Rights Reserved.

// Licensing v1 (Docs/Dev/LicensingContract.md, LicensingPlan.md section 9): what the capture state, the Harmony panel and
// the gated flows (Capture, Generate, fallback, Export) say when this PC isn't licensed. The gates themselves call
// UE::Harmony::Licensing (HarmonyLicensing.h); this only turns a refusal into the state's message rows.

#pragma once

#include "CoreMinimal.h"
#include "HarmonyStateMessage.h"

namespace UE::Harmony::Licensing
{
	enum class EAction : uint8;
	struct FRefusal;
}

/** Codes of the licence messages (their texts are in HarmonyStateText.cpp). */
namespace HarmonyLicenceCode
{
	/** Blocking: nobody is signed in on this PC (or the sign-in has to be done again). Args: Action. Fix: sign_in. */
	inline const TCHAR* const LicenceRequired = TEXT("licence_required");
	/** Blocking: paid plans are on and this account has none. Args: Message (the portal's). Fix: open_licence_page. */
	inline const TCHAR* const PaymentRequired = TEXT("payment_required");
	/** Blocking: any other refusal (email unconfirmed, plan expired, suspended, ...). Args: Message. Fix: open_licence_page. */
	inline const TCHAR* const LicenceRefused = TEXT("licence_refused");
	/** Blocking: signed in, but the licence ended while the licence server couldn't be reached. Args: Date. Fix: check_licence_again.
	    licence_offline_no_date words it when the end date isn't known (MakeStateMessage's TextCode). */
	inline const TCHAR* const LicenceOffline = TEXT("licence_offline");
	inline const TCHAR* const LicenceOfflineNoDate = TEXT("licence_offline_no_date");
}

/** The licence fix actions the Harmony panel carries out. */
namespace HarmonyLicenceFix
{
	/** Opens the sign-in dialog (UE::Harmony::Licensing::Editor::OpenSignInDialog). */
	inline const TCHAR* const SignIn = TEXT("sign_in");
	/** Opens the refusal's action URL (the portal's button), or the account page when it has none. */
	inline const TCHAR* const OpenLicencePage = TEXT("open_licence_page");
	/** Asks the licence server again now (UE::Harmony::Licensing::CheckAgain); the panel refreshes when the status changes. The
	    fix of licence_offline, and a second button on payment_required and licence_refused (OffersCheckAgain). */
	inline const TCHAR* const CheckAgain = TEXT("check_licence_again");
}

namespace HarmonyTrainingEditor
{
	/** The words for {Action}: "import", "capture", "train", "bake variants", "build meshes", "export". */
	HARMONYTRAININGEDITOR_API FText GetLicenceActionWords(UE::Harmony::Licensing::EAction Action);

	/**
	 * The Blocking message for a refusal: licence_required when someone has to sign in (bNeedsSignIn, no refusal code, or
	 * sign_in_required / machine_mismatch), payment_required, else licence_refused with the portal's message. The fix
	 * button carries the refusal's own label when it has an action URL. Details[0] is the refusal's sentence.
	 */
	HARMONYTRAININGEDITOR_API FHarmonyStateMessage MakeLicenceMessage(EHarmonyStep Step, UE::Harmony::Licensing::EAction Action,
		const UE::Harmony::Licensing::FRefusal& Refusal, bool bNeedsSignIn);

	/**
	 * Cheap (GetStatus: no disk, no network): the Blocking licence message when this PC can't make assets right now. A
	 * signed-in PC whose licence ended while the licence server couldn't be reached gets licence_offline (so the action is
	 * disabled rather than each click waiting for the server). A signed-in PC with no refusal on record isn't blocked (its
	 * licence only needs renewing, which the gate does when the job starts); a background renewal is asked for instead.
	 * False when licensed.
	 */
	HARMONYTRAININGEDITOR_API bool GetLicenceBlocker(EHarmonyStep Step, UE::Harmony::Licensing::EAction Action, FHarmonyStateMessage& OutMessage);

	/**
	 * The notice line's warning: "Harmony can't reach the licence server; your licence ends on {Date}." when the last
	 * renewal couldn't reach the portal and the licence ends within 7 days; empty otherwise. Cheap.
	 */
	HARMONYTRAININGEDITOR_API FText GetLicenceExpiryWarning();

	/** licence_offline (Blocking, fix check_licence_again): Ended is when the licence ended; zero: the wording without a date. */
	HARMONYTRAININGEDITOR_API FHarmonyStateMessage MakeLicenceOfflineMessage(EHarmonyStep Step, const FDateTime& Ended);

	/** Whether a licence message also offers Check again beside its own fix: a refusal the account can fix on the portal
	    (payment_required, licence_refused), after which asking again is enough. */
	HARMONYTRAININGEDITOR_API bool OffersCheckAgain(FName Code);

	/** "Check again", and its tooltip. */
	HARMONYTRAININGEDITOR_API FText GetCheckAgainLabel();
	HARMONYTRAININGEDITOR_API FText GetCheckAgainTooltip();
}
