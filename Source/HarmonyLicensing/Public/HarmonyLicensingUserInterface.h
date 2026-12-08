// Copyright Restless Pixels. All Rights Reserved.

#pragma once

#include "HarmonyLicensing.h"

/**
 * How HarmonyLicensing (no Slate, no editor) reaches the editor UI. HarmonyLicensingEditor registers this at startup
 * and clears it at shutdown; without it refusals are only logged. Not for other modules.
 */
namespace UE::Harmony::Licensing
{
	struct FUserInterface
	{
		/** A gate refused: show Message with a Sign in button (bNeedsSignIn) or the refusal's own button. Game thread. */
		TFunction<void(const FText& Message, const FRefusal& Refusal, bool bNeedsSignIn)> ShowRefusal;
		/**
		 * The licence server refused this PC's licence with a different refusal from the last one (renewal, Check again,
		 * signed out elsewhere). Never called for a local sign-out or an unreachable server. Game thread.
		 */
		TFunction<void(const FRefusal& Refusal, bool bNeedsSignIn)> ShowPortalRefusal;
	};

	HARMONYLICENSING_API void SetUserInterface(FUserInterface UserInterface);
	HARMONYLICENSING_API void ClearUserInterface();
}
