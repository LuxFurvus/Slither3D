
#pragma once

#include "CoreMinimal.h"

class ASlitherFood;
class ASlitherPlayerState;
class ASlitherWormPawn;


struct FSlitherWormStepState
{
public:

    TWeakObjectPtr<ASlitherWormPawn> WormPawn;
    TWeakObjectPtr<ASlitherPlayerState> PlayerState;
    uint32 LifeId = 0;
    int32 PlayerId = 0;
    FVector PreviousHeadLocation = FVector::ZeroVector;
    FVector CurrentHeadLocation = FVector::ZeroVector;
    double MovedDistance = 0.0;
};

struct FSlitherFoodContact
{
public:

    TWeakObjectPtr<ASlitherFood> Food;
    TWeakObjectPtr<ASlitherWormPawn> WormPawn;
    TWeakObjectPtr<ASlitherPlayerState> PlayerState;
    uint32 LifeId = 0;
    int32 PlayerId = 0;
    uint64 FoodId = 0;
    double ContactAlpha = 0.0;
};
