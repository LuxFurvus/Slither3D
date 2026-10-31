
#pragma once

#include "Components/ActorComponent.h"

#include "SlitherWormMovementTypes.h"

#include "SlitherWormVisualComponent.generated.h"

class USceneComponent;
class UStaticMeshComponent;


UCLASS()
class USlitherWormVisualComponent : public UActorComponent
{
    GENERATED_BODY()

private:

    TArray<FSlitherWormSnapshot> SnapshotBuffer;

    uint32 BufferedLifeId = 0;
    uint64 LastVisualUpdateFrame = MAX_uint64;
    double LastRenderTime = -1.0;

    UPROPERTY()
    TObjectPtr<USceneComponent> WormRoot = nullptr;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> HeadMesh = nullptr;

private:

    USlitherWormVisualComponent();

    void ApplyVisualTransform(
        const FVector& HeadLocation,
        const FVector& HeadDirection) const;

protected:

    void BeginPlay() override;

    void EndPlay(
        const EEndPlayReason::Type EndPlayReason) override;

public:

    void TickComponent(
        float DeltaSeconds,
        ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;

    void InitializeVisualComponents(
        USceneComponent* InWormRoot,
        UStaticMeshComponent* InHeadMesh);

    void InitializeVisualState();

    FVector GetVisualHeadLocation() const;

    void ResetForLife(
        const uint32 LifeId);

    bool TryBufferSnapshot(
        const FSlitherWormSnapshot& Snapshot);

    void UpdateVisualState();
};
