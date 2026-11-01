
#pragma once

#include "GameFramework/GameMode.h"
#include "SlitherWormSpawnTypes.h"

#include "SlitherGameMode.generated.h"

class ASlitherArena;
class ASlitherPlayerState;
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
    bool ProcessingSpawnRequests = false;
    bool EndingPlay = false;

    TArray<FSlitherSpawnRequest> SpawnRequests;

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

    double GetSpawnServerTime() const;

    ASlitherPlayerState* GetSpawnPlayerState(const AController* InController) const;

    int32 FindSpawnRequest(const AController* Controller) const;

    bool IsSpawnRequestCurrent(const FSlitherSpawnRequest& Request) const;

    static bool CompareSpawnRequests(
        const FSlitherSpawnRequest& First,
        const FSlitherSpawnRequest& Second);

    static void DiscardSpawnedPawn(AController* Controller, APawn* SpawnedPawn);

    bool TrySpawnRequest(const FSlitherSpawnRequest& Request);

    void ProcessSpawnRequests(const double ServerTime);

    void StartPlay() override;

protected:

    void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:

    void Tick(const float DeltaSeconds) override;

    void RestartPlayer(AController* NewPlayer) override;

    bool TryRequestStartGame(AController* InController, const uint32 ExpectedLifeId);

    void Logout(AController* Exiting) override;

    APawn* SpawnDefaultPawnAtTransform_Implementation(
        AController* NewPlayer,
        const FTransform& SpawnTransform) override;
};
