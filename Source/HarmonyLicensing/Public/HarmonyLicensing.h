// Copyright Restless Pixels. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "Containers/ArrayView.h"
#include "Containers/UnrealString.h"
#include "Delegates/Delegate.h"
#include "Internationalization/Text.h"
#include "Misc/DateTime.h"
#include "Misc/Timespan.h"
#include "Templates/Function.h"
#include "Templates/SharedPointer.h"

/**
 * Harmony licences.
 *
 * Each PC signs in to the Restless Pixels portal once (browser or a code) and holds a machine token in
 * ~/.config/restlesspixels/<portal host>/harmony/. With it the PC fetches a 30-day licence: a compact JWS signed with
 * Harmony's Ed25519 key, bound to this PC's fingerprint, carrying prd "harmony" and the "harmony.use" entitlement.
 * Making Harmony assets (import, capture, training, variant bakes, fallback meshes, export) needs a valid licence.
 * Packaged games never load this module. See Docs/Licensing.md and Docs/Dev/LicensingContract.md.
 *
 * Threading: everything here is game-thread only unless noted.
 */
namespace UE::Harmony::Licensing
{
	/** What a gate protects. Used for messages and logs only; every action needs the same licence. */
	enum class EAction : uint8
	{
		Import,
		Capture,
		Train,
		BakeVariant,
		BuildFallback,
		Export,
	};

	HARMONYLICENSING_API const TCHAR* LexToString(EAction Action);

	/** A refusal as the portal sent it (or as the plugin made it when there was no portal answer). */
	struct FRefusal
	{
		/** Contract code: sign_in_required, email_unconfirmed, not_enrolled, payment_required, plan_expired, suspended, ... */
		FString Code;
		/** Shown as-is. */
		FText Message;
		/** Optional button: label and the URL it opens. */
		FText ActionLabel;
		FString ActionUrl;

		bool IsSet() const { return !Code.IsEmpty(); }
	};

	/** In-memory licence state; cheap to read, refreshed on sign-in, renewal, sign-out and expiry. */
	struct FStatus
	{
		bool bSignedIn = false;
		/** A cached licence that verifies for this PC right now. */
		bool bLicensed = false;
		FString Email;
		FString LicenceId;
		FString Plan;
		FDateTime Expires;
		/** Set when the last renewal attempt failed to reach the portal (the cached licence is still used until Expires). */
		bool bPortalUnreachable = false;
		/** Why this PC isn't licensed (or the last refusal while renewing); empty when licensed and nothing to report. */
		FRefusal Refusal;
	};

	/** Current status. Cheap: no disk, no network. */
	HARMONYLICENSING_API FStatus GetStatus();

	/** Broadcast on the game thread whenever GetStatus() changes. */
	HARMONYLICENSING_API FSimpleMulticastDelegate& OnStatusChanged();

	/** Starts an asynchronous renewal if the licence is missing or within the renewal window (or always with bForce). */
	HARMONYLICENSING_API void RenewInBackground(bool bForce = false);

	/**
	 * Asks the portal for this PC's licence now, asynchronously, ignoring any back-off (also after a refusal such as
	 * email_unconfirmed, so "Check again" works once the account is fixed). No-op when not signed in or a request is
	 * already in flight. OnStatusChanged fires when it completes (if the status changed).
	 */
	HARMONYLICENSING_API void CheckAgain();

	struct FCheckResult
	{
		bool bLicensed = false;
		/** Someone needs to sign in (rather than just retry or fix the account). */
		bool bNeedsSignIn = false;
		FRefusal Refusal;
		FString LicenceId;
		FDateTime Expires;
	};

	/**
	 * The gate. Verifies the cached licence (signature, product, entitlement, PC, expiry). When there is no valid licence
	 * or little time remains (a day, or 5% of the licence's lifetime if less) and the PC is signed in, renews first
	 * (blocking, bounded at about 20 s; ticks HTTP itself so it works in commandlets). Within the back-off after the
	 * portal refused (email_unconfirmed, plan_expired, ...) it returns that refusal without asking again; CheckAgain()
	 * asks at once. Passes at once while a licensed job is running (see FLicensedJob).
	 * Off the game thread it only verifies the cache and never renews.
	 */
	HARMONYLICENSING_API FCheckResult CheckLicence(EAction Action);

	/**
	 * CheckLicence plus reporting: on refusal logs a warning (LogHarmonyLicensing) and, in an interactive editor, shows
	 * a notification with a Sign in / action button. Returns whether the action may go ahead; OutError gets the message.
	 */
	HARMONYLICENSING_API bool RequireLicence(EAction Action, FText* OutError = nullptr);

	/**
	 * Admission for a whole job: a capture and its training, or a variant bake and its many runs. Begin checks once;
	 * while any job handle is alive, nested gates pass without checking, so a long job never fails halfway.
	 */
	class HARMONYLICENSING_API FLicensedJob
	{
	public:
		/** Checks (like RequireLicence) and returns a handle, or null when refused (OutError says why). */
		static TSharedPtr<FLicensedJob> Begin(EAction Action, FText* OutError = nullptr);
		~FLicensedJob();

	private:
		FLicensedJob() = default;
	};

	/** What an editor without a licence does with splats; set on the portal. */
	enum class EEditorPolicy : uint8
	{
		Render,
		Watermark,
		Hide,
	};

	/** Cheap: from the licence's pol claim when signed in, else the cached public policy, else Render. */
	HARMONYLICENSING_API EEditorPolicy GetUnlicensedEditorPolicy();

	/** Cheap: whether this editor holds a valid licence right now (in-memory status). */
	HARMONYLICENSING_API bool IsEditorLicensed();

	/** The portal: HARMONY_PORTAL_URL if set, otherwise the production portal. No trailing slash. */
	HARMONYLICENSING_API FString GetPortalUrl();

	/** The account page on the portal, with ?product=harmony. */
	HARMONYLICENSING_API FString GetAccountUrl();

	/** SHA-256 of "harmony:v1:" + the OS machine id, lower-case hex. */
	HARMONYLICENSING_API FString GetMachineFingerprint();

	/** Revokes this PC's Harmony sign-in on the portal (best effort, asynchronous) and forgets it locally at once. */
	HARMONYLICENSING_API void SignOut();

	/**
	 * Signs this PC in. With bUseBrowser the browser opens on the portal's approval page and the result comes straight
	 * back to a listener on 127.0.0.1 (RFC 8252 loopback + PKCE); otherwise OnWaiting reports a code to approve from
	 * any device (RFC 8628). Driven by the core ticker: callbacks arrive on the game thread.
	 */
	class HARMONYLICENSING_API FSignIn : public TSharedFromThis<FSignIn>
	{
	public:
		struct FCallbacks
		{
			/** Waiting for approval: the code (empty in browser mode) and the page to approve on. */
			TFunction<void(const FString& UserCode, const FString& Url)> OnWaiting;
			/** Finished: signed in and licensed, or the reason it didn't work (Refusal may carry a button). */
			TFunction<void(bool bSuccess, const FText& Message, const FRefusal& Refusal)> OnFinished;
		};

		static TSharedRef<FSignIn> Start(bool bUseBrowser, FCallbacks Callbacks);

		/** Stops waiting. No callback follows. */
		virtual void Cancel() = 0;

		/** Drives the sign-in from a modal loop (Slate modal windows don't tick the core ticker): HTTP, then this. */
		virtual void TickModal(float DeltaTime) = 0;

		virtual ~FSignIn() = default;
	};

	/** A portal signing key: key id and the raw 32-byte Ed25519 public key, base64url. */
	struct FPublicKey
	{
		const TCHAR* Kid;
		const TCHAR* X;
	};

	/** The Harmony keys this build trusts (compiled in). The development key only in builds made from source. */
	HARMONYLICENSING_API TConstArrayView<FPublicKey> GetTrustedKeys();

	enum class EVerifyResult : uint8
	{
		Valid,
		Malformed,
		UnknownKey,
		BadSignature,
		Expired,
		NotYetValid,
		WrongMachine,
		WrongType,
		WrongProduct,
		NotEntitled,
	};

	HARMONYLICENSING_API const TCHAR* LexToString(EVerifyResult Result);

	struct FTokenClaims
	{
		FString Type;
		FString Product;
		FString Issuer;
		FString LicenceId;
		FString Fingerprint;
		FString Plan;
		FString Policy;
		TArray<FString> Entitlements;
		int64 IssuedAt = 0;
		int64 ExpiresAt = 0;
	};

	/** How far this PC's clock may run behind the portal's when checking nbf. */
	inline constexpr int64 NotBeforeLeewaySeconds = 5 * 60;

	/**
	 * Verifies a Harmony licence: Ed25519 signature against Keys (by kid), typ "licence", prd "harmony", ent contains
	 * "harmony.use", nbf - leeway <= Now < exp, and fpr == ExpectedFingerprint when that is set.
	 */
	HARMONYLICENSING_API EVerifyResult VerifyToken(const FString& Token, TConstArrayView<FPublicKey> Keys, int64 NowUnix,
		const FString& ExpectedFingerprint, FTokenClaims& OutClaims);

#if WITH_DEV_AUTOMATION_TESTS && HARMONY_LICENCE_TEST_HOOKS
	/** Release builds (HARMONY_RELEASE_BUILD=1) have no override: HARMONY_LICENCE_TEST_HOOKS is 0 there. */
	namespace Testing
	{
		/** While alive, CheckLicence passes (bLicensed) or refuses (code sign_in_required), without touching disk or network. */
		class HARMONYLICENSING_API FScopedLicenceOverride
		{
		public:
			explicit FScopedLicenceOverride(bool bLicensed);
			~FScopedLicenceOverride();

		private:
			int32 Previous;
		};
	}
#endif
}
