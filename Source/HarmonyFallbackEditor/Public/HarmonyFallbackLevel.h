// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

// 30 Nov 2026 (Docs/Refinement/harmony-level-settings-plan.md): a level's fallback mesh settings (UHarmonyLevelSettings::
// Fallback) and the build's (FHarmonyFallbackSettings), both ways.

#include "CoreMinimal.h"
#include "HarmonyFallbackSettings.h"
#include "HarmonyLevelSettings.h"

namespace HarmonyFallbackLevel
{
	/** The name of the one tier a level builds: "High", so a rebuild writes over the mesh earlier builds made. */
	inline const TCHAR* LevelTierName() { return TEXT("High"); }

	/** The level's settings over a build's: one tier (LevelTierName) with the level's triangles and pages, and its page
	    size, voxel and glossy floor. */
	inline void ApplyLevelFallback(const FHarmonyLevelFallbackSettings& In, FHarmonyFallbackSettings& Out)
	{
		Out.Tiers.Reset();
		Out.Tiers.Emplace(LevelTierName(), In.Triangles, In.Pages);
		Out.PageSize = In.PageSize;
		Out.Voxel = In.Voxel;
		Out.bGlossyFloor = In.bGlossyFloor;
	}

	/** A level's settings from a build's: the main tier's (High, else Mid, else the first) triangles and pages. */
	inline void ReadProjectFallback(const FHarmonyFallbackSettings& In, FHarmonyLevelFallbackSettings& Out)
	{
		const FHarmonyFallbackTier* Main = In.Tiers.FindByPredicate([](const FHarmonyFallbackTier& Tier) { return Tier.Name == TEXT("High"); });
		if (Main == nullptr)
		{
			Main = In.Tiers.FindByPredicate([](const FHarmonyFallbackTier& Tier) { return Tier.Name == TEXT("Mid"); });
		}
		if (Main == nullptr && In.Tiers.Num() > 0)
		{
			Main = &In.Tiers[0];
		}
		if (Main != nullptr)
		{
			Out.Triangles = Main->Triangles;
			Out.Pages = Main->Pages;
		}
		Out.PageSize = In.PageSize;
		Out.Voxel = In.Voxel;
		Out.bGlossyFloor = In.bGlossyFloor;
	}
}
