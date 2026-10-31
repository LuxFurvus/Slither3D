
#pragma once

#include "Components/ActorComponent.h"

#include "SlitherFoodTypes.h"

#include "SlitherFoodManagerComponent.generated.h"

class ASlitherArena;
class ASlitherFood;
struct FSlitherWormDeathRecord;


UCLASS()
class USlitherFoodManagerComponent : public UActorComponent
{
    GENERATED_BODY()

private:

    TMap<uint64, TWeakObjectPtr<ASlitherFood>> Foods;
    TSet<uint64> NaturalFoodIds;
    TArray<uint64> DeathFoodIdsInCreationOrder;
    TArray<FSlitherPendingDeathFood> PendingDeathFood;
    double LastDeathFoodWarningTime = -1.0;
    uint64 NextFoodId = 1;
    bool EndingPlay = false;
    int32 LastLoggedNaturalCount = INDEX_NONE;
    int32 LastLoggedDeathCount = INDEX_NONE;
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

    void EnforceDeathFoodLimit();

    static int32 ChooseNaturalNutrition();

    static bool CanPlaceFood(
        const ASlitherArena* Arena,
        const FVector2D& Center,
        const double Radius,
        const TArray<TWeakObjectPtr<ASlitherWormPawn>>& WormPawns);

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

    void GatherCollisionEntries(TArray<FSlitherFoodCollisionEntry>& OutEntries);

    void CollectFood(TArray<FSlitherFoodContact>& Contacts);

    void QueueDeathFood(
        const ASlitherArena* Arena,
        const FSlitherWormDeathRecord& Death);

    void SpawnPendingDeathFood();

    void ReplenishNaturalFood(
        const ASlitherArena* Arena,
        const TArray<TWeakObjectPtr<ASlitherWormPawn>>& WormPawns);

    int32 GetNaturalFoodCount() const;

    int32 GetTotalFoodCount() const;

    int32 GetDeathFoodCount() const;
};
