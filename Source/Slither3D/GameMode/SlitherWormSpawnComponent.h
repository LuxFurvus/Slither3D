
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"

#include "SlitherWormSpawnComponent.generated.h"

class AController;
class ASlitherArena;
class ASlitherWormPawn;


UCLASS()
class USlitherWormSpawnComponent : public UActorComponent
{
    GENERATED_BODY()

private:

    static constexpr int32 SpawnSlotCount = 8;

    TArray<FVector2D> FixedSpawnOffsets;

    TArray<TWeakObjectPtr<ASlitherWormPawn>> SpawnSlotPawns;

public:

    USlitherWormSpawnComponent();

    TOptional<TPair<FTransform, int32>> TryGetSpawnTransform(
        const ASlitherArena* Arena);

    ASlitherWormPawn* SpawnWorm(
        AController* NewPlayer,
        UClass* PawnClass,
        const FTransform& SpawnTransform);

    void RegisterSpawnSlotPawn(
        int32 SpawnSlotIndex,
        ASlitherWormPawn* WormPawn);

    void UnregisterSpawnSlotPawn(const ASlitherWormPawn* WormPawn);

    const TArray<TWeakObjectPtr<ASlitherWormPawn>>& GetSpawnSlotPawns() const;
};
