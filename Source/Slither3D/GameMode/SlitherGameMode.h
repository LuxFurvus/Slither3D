
#pragma once

#include "GameFramework/GameMode.h"

#include "SlitherGameMode.generated.h"

class ASlitherArena;
class USlitherFoodManagerComponent;
class USlitherWormCollisionComponent;
class USlitherWormSimulationComponent;
class USlitherWormSpawnComponent;


UCLASS()
class ASlitherGameMode : public AGameMode
{
    GENERATED_BODY()
private:

    bool ArenaInitializationAttempted = false;

    UPROPERTY(Transient)
    TObjectPtr<ASlitherArena> ArenaActor = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Simulation",
        meta = (AllowPrivateAccess = "true"))
    TObjectPtr<USlitherWormSimulationComponent> WormSimulationComponent = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Collision",
        meta = (AllowPrivateAccess = "true"))
    TObjectPtr<USlitherWormCollisionComponent> WormCollisionComponent = nullptr;

    UPROPERTY()
    TObjectPtr<USlitherWormSpawnComponent> WormSpawnComponent = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Food",
        meta = (AllowPrivateAccess = "true"))
    TObjectPtr<USlitherFoodManagerComponent> FoodManagerComponent = nullptr;

private:

    ASlitherGameMode();

    ASlitherArena* GetSingletonArena() const;

    static void CheckArenaRotationAndScale(
        const AActor* InArenaActor);

    void InitializeArena();

    TOptional<TPair<FTransform, int32>> TryGetSpawnTransform();

    void StartPlay() override;

public:

    void Tick(const float DeltaSeconds) override;

    void RestartPlayer(AController* NewPlayer) override;

    APawn* SpawnDefaultPawnAtTransform_Implementation(
        AController* NewPlayer,
        const FTransform& SpawnTransform) override;
};
