
#pragma once

#include "Components/ActorComponent.h"

#include "SlitherFoodTypes.h"

#include "SlitherFoodManagerComponent.generated.h"

class ASlitherArena;
class ASlitherFood;


UCLASS()
class USlitherFoodManagerComponent : public UActorComponent
{
    GENERATED_BODY()

private:

    TMap<uint64, TWeakObjectPtr<ASlitherFood>> Foods;
    TSet<uint64> NaturalFoodIds;
    uint64 NextFoodId = 1;
    bool EndingPlay = false;
    int32 LastLoggedNaturalCount = INDEX_NONE;
    int32 LastLoggedTotalCount = INDEX_NONE;

    UPROPERTY(EditDefaultsOnly, Category = "Food")
    TSubclassOf<ASlitherFood> FoodClass;

    UPROPERTY(EditAnywhere, Category = "Food|Debug")
    bool LogConsumption = false;

    UPROPERTY(EditAnywhere, Category = "Food|Debug")
    bool LogFoodCounts = false;

private:

    bool HasServerAuthority() const;

    UClass* GetRequiredFoodClass() const;

    void RegisterFood(ASlitherFood* Food, const bool NaturalFood);

    void RemoveUnavailableFood();

    void LogCounts();

    static int32 ChooseNaturalNutrition();

    static bool CanPlaceFood(
        const ASlitherArena* Arena,
        const FVector2D& Center,
        const double Radius,
        const TArray<TWeakObjectPtr<ASlitherWormPawn>>& WormPawns);

    static bool TryFindFoodContact(
        const FVector& PreviousHeadLocation,
        const FVector& CurrentHeadLocation,
        const FVector& FoodLocation,
        const double Radius,
        double& OutContactAlpha);

    static bool CompareContacts(
        const FSlitherFoodContact& First,
        const FSlitherFoodContact& Second);

protected:

    void BeginPlay() override;

    void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:

    USlitherFoodManagerComponent();

    void UnregisterFood(const uint64 FoodId);

    ASlitherFood* SpawnFood(
        const int32 Nutrition,
        const FVector& Location,
        const bool NaturalFood);

    void CollectFood(const TArray<FSlitherWormStepState>& StepStates);

    void ReplenishNaturalFood(
        const ASlitherArena* Arena,
        const TArray<TWeakObjectPtr<ASlitherWormPawn>>& WormPawns);

    int32 GetNaturalFoodCount() const;

    int32 GetTotalFoodCount() const;
};
