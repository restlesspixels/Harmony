#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "PrimitiveComponentId.h"

#include "HarmonyTranslucentMeshComponent.generated.h"

class UStaticMeshComponent;
class UWorld;

// 7 Dec 2026: transparent-mesh mode: shows the Harmony asset's translucent meshes (UHarmonyDataAsset::TranslucentMeshes) with the
// splat, as transient static mesh components made at run time (OnRegister and tick: editor, PIE, packaged games alike; nothing is
// saved with the level).
UCLASS(ClassGroup=(Harmony), meta=(ToolTip="Shows the Harmony asset's translucent meshes (glass kept as meshes) with the splat."))
class HARMONY_API UHarmonyTranslucentMeshComponent : public USceneComponent
{
    GENERATED_BODY()
public:
    UHarmonyTranslucentMeshComponent();

    // Show the asset's translucent meshes (UHarmonyDataAsset::TranslucentMeshes) while the splat shows.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Translucent Meshes")
    bool bShowTranslucentMeshes = true;

    // The mesh components shown now (transient, made at run time; empty when the asset has none).
    const TArray<TObjectPtr<UStaticMeshComponent>>& GetMeshComponents() const { return MeshComponents; }

    // Brings the meshes in step with the asset, the active variants and the splat's visibility now (else on the next tick).
    void Refresh();

    // 7 Dec 2026: game thread. Whether any component is registered now (in any world): one test, for callers that must cost
    // nothing in a level without glass.
    static bool AnyRegistered();

    // 7 Dec 2026: game thread. Appends the scene ids of the glass shown in World (the mesh children of the components
    // registered there), from the registry of live components: no actor walk. Nothing when no component is registered.
    // The runtime view extension hides these in every view that skips the splats.
    static void GatherMeshIds(const UWorld* World, TArray<FPrimitiveComponentId>& OutIds);

    virtual void OnRegister() override;
    virtual void OnUnregister() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
#if WITH_EDITOR
    virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

private:
    void DestroyMeshes();

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> MeshComponents;

    uint32 BuiltHash = 0;
};
