
#pragma once

#include "GameFramework/GameMode.h"

#include "SlitherGameMode.generated.h"

class ASlitherArena;
class USlitherWormSimulationComponent;
class USlitherWormSpawnComponent;


UCLASS()
class ASlitherGameMode : public AGameMode
{
    GENERATED_BODY()
private:

    bool ArenaInitializationAttempted = false;

    UPROPERTY(Transient)
    TObjectPtr<ASlitherArena> Arena = nullptr;

    UPROPERTY()
    TObjectPtr<USlitherWormSimulationComponent> WormSimulationComponent = nullptr;

    UPROPERTY()
    TObjectPtr<USlitherWormSpawnComponent> WormSpawnComponent = nullptr;

private:

    ASlitherGameMode();

    ASlitherArena* GetSingletonArena() const;

    static void CheckArenaRotationAndScale(
        const AActor* InArenaActor);

    void InitializeArena();

    TOptional<TPair<FTransform, int32>> TryGetSpawnTransform();

    ASlitherArena* GetArena() const;

    void StartPlay() override;

public:

    void Tick(const float DeltaSeconds) override;

    void RestartPlayer(AController* NewPlayer) override;

    APawn* SpawnDefaultPawnAtTransform_Implementation(
        AController* NewPlayer,
        const FTransform& SpawnTransform) override;
};
