
#pragma once

#include "Components/ActorComponent.h"
#include "SlitherFoodTypes.h"
#include "SlitherWormSimulationTypes.h"

#include "SlitherWormCollisionComponent.generated.h"


UCLASS()
class USlitherWormCollisionComponent : public UActorComponent
{
    GENERATED_BODY()

private:

    static constexpr double NumericalTolerance = 0.000000000001;

    TArray<FSlitherCollisionElement> Elements;
    TMap<FIntPoint, TArray<int32>> Cells;
    TArray<int32> HeadElementIndices;
    TArray<FSlitherWormContact> Contacts;
    TSet<int32> CandidateIndices;
    TSet<FIntPoint> QueriedCells;
    TArray<int32> DeathContactIndices;
    TArray<int32> EarlierDeathContactIndices;

private:

    bool HasServerAuthority() const;

    static void GetCellBounds(
        const FSlitherCollisionElement& Element,
        FIntPoint& OutMinimum,
        FIntPoint& OutMaximum);

    void AddElement(const FSlitherCollisionElement& Element);

    void FindHeadContacts(
        const int32 StepIndex,
        const TArray<FSlitherWormStepState>& StepStates,
        const TArray<FSlitherFoodCollisionEntry>& FoodEntries,
        TArray<FSlitherFoodContact>& OutFoodContacts);

    void ResolveDeaths(
        const TArray<FSlitherWormStepState>& StepStates,
        TArray<FSlitherWormDeathRecord>& OutDeaths);

    static void AddDeathRecord(
        const int32 StepIndex,
        const FSlitherWormContact& Contact,
        const TArray<FSlitherWormStepState>& StepStates,
        TArray<FSlitherWormDeathRecord>& OutDeaths);

    static bool CompareContacts(
        const FSlitherWormContact& First,
        const FSlitherWormContact& Second);

    static bool CompareDeaths(
        const FSlitherWormDeathRecord& First,
        const FSlitherWormDeathRecord& Second);

    static bool TryFindSphereContact(
        const FVector& FirstStart,
        const FVector& FirstEnd,
        const FVector& SecondStart,
        const FVector& SecondEnd,
        const double CombinedRadius,
        const double MaximumAlpha,
        double& OutContactAlpha);

public:

    USlitherWormCollisionComponent();

    void BuildCollisionGrid(
        const TArray<FSlitherWormStepState>& StepStates,
        const TArray<FSlitherFoodCollisionEntry>& FoodEntries);

    void FindContacts(
        const TArray<FSlitherWormStepState>& StepStates,
        const TArray<FSlitherFoodCollisionEntry>& FoodEntries,
        TArray<FSlitherFoodContact>& OutFoodContacts,
        TArray<FSlitherWormDeathRecord>& OutDeaths);
};
