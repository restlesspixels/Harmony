// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "HarmonySplatPlacementLibrary.generated.h"

class AActor;
class UWorld;

/**
 * Editor mode M6 (stage 6A, Docs/Refinement/harmony-editor-mode-m6-design.md 2.2): placing a trained splat in the level
 * from the panel (the Splat row's Place in level), and counting the actors that show it (the row's "In the level: N actors").
 * Python: unreal.HarmonySplatPlacementLibrary.place_splat_in_level("/Env_Showroom/Splats/SPL_Showroom")
 */
UCLASS()
class HARMONYTRAININGEDITOR_API UHarmonySplatPlacementLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Adds a Harmony actor showing the splat asset AssetPath (a long package name or an object path) to the editor's level,
	 * at the identity transform (the trainer's frame, where the live preview shows it, so it lands where it was captured),
	 * labelled after the asset, and selects it alone. One undo step ("Place splat"). Null when there is no editor world or
	 * the asset doesn't load as a Harmony asset. Game thread.
	 */
	UFUNCTION(BlueprintCallable, Category = "Harmony|Editor Mode")
	static AActor* PlaceSplatInLevel(const FString& AssetPath);

	/**
	 * The Harmony actors in the editor's level whose splat component shows AssetPath (a long package name or an object
	 * path). Transient actors (the training's live preview among them) and editor preview actors are not counted. 0 without
	 * an editor world or for an empty path.
	 */
	UFUNCTION(BlueprintPure, Category = "Harmony|Editor Mode")
	static int32 CountSplatActors(const FString& AssetPath);

	/** PlaceSplatInLevel in a given world (tests use a world of their own). */
	static AActor* PlaceSplatInWorld(UWorld* World, const FString& AssetPath);

	/** CountSplatActors in a given world. */
	static int32 CountSplatActorsInWorld(const UWorld* World, const FString& AssetPath);
};
