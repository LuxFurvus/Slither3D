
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

    TArray<FVector2D> FixedSpawnOffsets;

    TArray<TWeakObjectPtr<ASlitherWormPawn>> SpawnSlotPawns;

    UPROPERTY(Transient)
    TObjectPtr<ASlitherArena> Arena = nullptr;

private:

    ASlitherGameMode();

    ASlitherArena* InitializeArena();

    void StartPlay() override;

    void PostLogin(
        APlayerController* NewPlayer) override;

    void Logout(
        AController* Exiting) override;

public:

    ASlitherArena* GetArena() const;

    TOptional<TPair<FTransform, int32>> TryGetSpawnTransform();

    void RestartPlayer(AController* NewPlayer) override;

    APawn* SpawnDefaultPawnAtTransform_Implementation(
        AController* NewPlayer,
        const FTransform& SpawnTransform) override;
};
