#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "HarmonyActor.generated.h"

class UHarmonyComponent;
class UHarmonyLightingComponent;
class UHarmonyShadowCatcherComponent;
class UHarmonyTranslucentMeshComponent;

UCLASS(showcategories=(Transform), hidecategories=(Replication, Collision, Physics, Networking, Input, HLOD, WorldPartition, LevelInstance, Cooking, DataLayers))
class HARMONY_API AHarmonyActor : public AActor
{
    GENERATED_BODY()

public:
    AHarmonyActor();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Gaussian Splat")
    TObjectPtr<UHarmonyComponent> GaussianSplatComponent;

    // Lights the level with the asset's lighting probe (a sky light), if the asset has one.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Lighting")
    TObjectPtr<UHarmonyLightingComponent> LightingComponent;

    // The splats catch the shadows of the caster actors (a vehicle put into the environment).
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Lighting")
    TObjectPtr<UHarmonyShadowCatcherComponent> ShadowCatcherComponent;

    // 7 Dec 2026: the asset's translucent meshes (glass kept as meshes), shown with the splat.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Translucent Meshes")
    TObjectPtr<UHarmonyTranslucentMeshComponent> TranslucentMeshComponent;

    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void SetActorHiddenInGame(bool bNewHidden) override;

#if WITH_EDITOR
    virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

private:
    void SyncComponentVisibilityFromActor();
};
