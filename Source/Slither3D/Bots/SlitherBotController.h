#pragma once

#include "AIController.h"
#include "SlitherBotTypes.h"

#include "SlitherBotController.generated.h"

class ASlitherArena;
class ASlitherFood;
class ASlitherWormPawn;
struct FSlitherFoodCollisionEntry;
struct FSlitherWormStepState;


UCLASS()
class ASlitherBotController : public AAIController
{
    GENERATED_BODY()

private:

    TWeakObjectPtr<ASlitherFood> TargetFood;
    TArray<FSlitherBotObstacle> Obstacles;

    uint64 TargetFoodId = 0;
    uint32 ActiveLifeId = 0;
    uint32 InputSequence = 0;

    FVector AimDirection = FVector::ForwardVector;
    double DecisionAccumulator = 0.0;
    double ProgressSeconds = 0.0;
    double ProgressStartDistance = 0.0;
    double BestProgressDistance = 0.0;
    double EscapeSecondsRemaining = 0.0;

private:

    void ResetForLife(
        const uint32 NewLifeId, const FVector& ForwardDirection);

    FVector SelectGoal(
        const ASlitherWormPawn* WormPawn,
        const ASlitherArena* Arena,
        const TArray<FSlitherFoodCollisionEntry>& FoodEntries);

    void GatherObstacles(
        const ASlitherWormPawn* WormPawn,
        const TArray<FSlitherWormStepState>& StepStates,
        const double ServerTime);

    FSlitherBotPrediction PredictDirection(
        const ASlitherWormPawn* WormPawn,
        const FBox2D& Bounds,
        const FVector& Direction,
        const FVector& Goal,
        const double StepSeconds) const;

    FVector ChooseDirection(
        const ASlitherWormPawn* WormPawn,
        const ASlitherArena* Arena,
        const FVector& Goal,
        const double StepSeconds) const;

    static double GetClosestDistanceSquared(
        const FVector& Start, const FVector& End, const FVector& Point);

public:

    ASlitherBotController();

    void UpdateBotInput(
        const ASlitherArena* Arena,
        const TArray<FSlitherFoodCollisionEntry>& FoodEntries,
        const TArray<FSlitherWormStepState>& StepStates,
        const double StepSeconds,
        const double ServerTime);
};
