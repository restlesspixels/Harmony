// Copyright Restless Pixels. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/** Editor UI for Harmony licences: what the Harmony panel and gates call to let the user act on a refusal. */
namespace UE::Harmony::Licensing::Editor
{
	/** Opens the sign-in dialog (browser by default, with a "use a code instead" option). No-op if one is already open. */
	HARMONYLICENSINGEDITOR_API void OpenSignInDialog();

	/** Opens the Harmony Account window (status, email, plan, Sign in / Sign out / Manage PCs, server message + button). */
	HARMONYLICENSINGEDITOR_API void OpenAccountWindow();
}
