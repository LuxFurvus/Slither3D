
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

    UPROPERTY(Category = "Worm")
    TObjectPtr<USlitherWormSimulationComponent> WormSimulationComponent = nullptr;

    UPROPERTY(Category = "Worm")
    TObjectPtr<USlitherWormSpawnComponent> WormSpawnComponent = nullptr;

private:

    ASlitherGameMode();

    ASlitherArena* InitializeArena();

    void StartPlay() override;

public:

    void Tick(float DeltaSeconds) override;

    ASlitherArena* GetArena() const;

    TOptional<TPair<FTransform, int32>> TryGetSpawnTransform();

    void RestartPlayer(AController* NewPlayer) override;

    APawn* SpawnDefaultPawnAtTransform_Implementation(
        AController* NewPlayer,
        const FTransform& SpawnTransform) override;
};
