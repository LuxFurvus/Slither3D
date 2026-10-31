
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"

#include "SlitherWormSimulationComponent.generated.h"

class ASlitherArena;
class USlitherFoodManagerComponent;
class ASlitherWormPawn;


UCLASS()
class USlitherWormSimulationComponent : public UActorComponent
{
    GENERATED_BODY()

private:

    uint32 SimulationFrame = 0;

    double SimulationAccumulator = 0.0;
    double PublishAccumulator = 0.0;
    double LastSimulationTime = 0.0;
    double LastDebtWarningTime = -1.0;

private:

    void SimulateStep(
        const ASlitherArena* Arena,
        const TArray<TWeakObjectPtr<ASlitherWormPawn>>& WormPawns,
        double StepSeconds,
        double ServerTime,
        USlitherFoodManagerComponent* FoodManager);

    void PublishSnapshots(
        const TArray<TWeakObjectPtr<ASlitherWormPawn>>& WormPawns) const;

public:

    USlitherWormSimulationComponent();

    void UpdateSimulation(
        const float DeltaSeconds,
        const ASlitherArena* Arena,
        const TArray<TWeakObjectPtr<ASlitherWormPawn>>& WormPawns,
        USlitherFoodManagerComponent* FoodManager);

    uint32 GetSimulationFrame() const;
};
