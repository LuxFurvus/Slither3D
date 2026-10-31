
#pragma once

#include "Components/ActorComponent.h"

#include "SlitherWormMovementTypes.h"

#include "SlitherWormReplicationComponent.generated.h"

class ASlitherWormPawn;


UCLASS()
class USlitherWormReplicationComponent : public UActorComponent
{
    GENERATED_BODY()

private:

    UPROPERTY(ReplicatedUsing = OnRep_LatestSnapshot)
    FSlitherWormSnapshot LatestSnapshot;

private:

    USlitherWormReplicationComponent();

    ASlitherWormPawn* GetWormPawn() const;

    void ReceiveSnapshot(
        const FSlitherWormSnapshot& Snapshot);

    UFUNCTION()
    void OnRep_LatestSnapshot();

public:

    void PublishSnapshot(
        const uint32 SimulationFrame,
        const double ServerTime,
        const float CurrentSpeed);

    void ProcessLatestSnapshot();

    void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
