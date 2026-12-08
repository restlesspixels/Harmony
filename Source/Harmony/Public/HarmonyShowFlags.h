#pragma once

#include "CoreMinimal.h"

struct FEngineShowFlags;

/**
 * The "Harmony Splats" show flag: per viewport (and per view family), whether Harmony's splats are drawn. On by default; the
 * level viewport's Show menu lists it. A view whose family has it off renders as if no splat existed (no splat passes, no
 * tonemap replacement, no exposure mask). The splats stay uploaded for the other views.
 *
 * The editor mode's per-viewport View (Scene / Splats / Mesh) sets it on each level viewport.
 */
namespace HarmonyShowFlags
{
	/** The flag's name, as the Show menu and FEngineShowFlags::FindIndexByName know it. */
	HARMONY_API extern const TCHAR* const SplatsName;

	/** Whether Flags draw the splats (true when the flag is not registered, which does not happen once the module is loaded). */
	HARMONY_API bool AreSplatsShown(const FEngineShowFlags& Flags);

	/** Shows or hides the splats in Flags; false when the flag is not registered. */
	HARMONY_API bool SetSplatsShown(FEngineShowFlags& Flags, bool bShown);
}
