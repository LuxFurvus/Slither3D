
#pragma once

#include "GameFramework/GameMode.h"

#include "SlitherGameMode.generated.h"

class ASlitherArena;
class ASlitherWormPawn;


UCLASS()
class ASlitherGameMode : public AGameMode
{
    GENERATED_BODY()
private:

    static constexpr int32 SpawnSlotCount = 8;

    bool ArenaInitializationAttempted = false;

    uint32 SimulationFrame = 0;

    double SimulationAccumulator = 0.0;
    double PublishAccumulator = 0.0;
    double LastSimulationTime = 0.0;
    double LastDebtWarningTime = -1.0;

    TArray<FVector2D> FixedSpawnOffsets;

    TArray<TWeakObjectPtr<ASlitherWormPawn>> SpawnSlotPawns;

    UPROPERTY(Transient)
    TObjectPtr<ASlitherArena> Arena = nullptr;

private:

    ASlitherGameMode();

    ASlitherArena* InitializeArena();

    void StartPlay() override;

    void SimulateStep(double StepSeconds, double ServerTime);

    void PublishSnapshots();

public:

    void Tick(float DeltaSeconds) override;

    ASlitherArena* GetArena() const;

    TOptional<TPair<FTransform, int32>> TryGetSpawnTransform();

    void RestartPlayer(AController* NewPlayer) override;

    APawn* SpawnDefaultPawnAtTransform_Implementation(
        AController* NewPlayer,
        const FTransform& SpawnTransform) override;
};
