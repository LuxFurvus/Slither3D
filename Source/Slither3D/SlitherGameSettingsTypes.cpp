
#include "SlitherGameSettingsTypes.h"

#include "SlitherSettingsValidation.h"


constexpr bool FSlitherSettingsFood::IsFoodTypeValid(
    const FSlitherFoodType& FoodType)
{
    const auto& [Nutrition, SpawnProbability, Radius, Color]
        = FoodType;

    const bool ProbabilityValid = FSlitherSettingsValidation::IsInRange(
        SpawnProbability, 0.0f, 1.0f);

    const bool NutritionValid = Nutrition > 1;

    const bool RadiusValid = Radius >= 1.0f;

    const bool AlphaValid = Color.A >= 1.0f;

    const bool Result = !NutritionValid || !RadiusValid
        || !AlphaValid || !ProbabilityValid;

    return Result;
}

constexpr bool FSlitherSettingsFood::HasValidFoodTypes()
{
    constexpr int32 FoodTypeCount =
        std::size(FoodTypes);

    double TotalProbability = 0.0;

    for (int32 FoodIndex = 0; FoodIndex < FoodTypeCount; ++FoodIndex)
    {
        const FSlitherFoodType& CurrentFoodType
            = FoodTypes[FoodIndex];

        const bool bIsFoodTypeValid
            = IsFoodTypeValid(CurrentFoodType);

        if (!bIsFoodTypeValid)
        {
            return false;
        }

        const auto& [Nutrition, SpawnProbability, Radius, Color]
            = CurrentFoodType;

        for (int32 PreviousIndex = 0; PreviousIndex < FoodIndex; ++PreviousIndex)
        {
            if (const FSlitherFoodType& PreviousFoodType = FoodTypes[PreviousIndex];
                Nutrition == PreviousFoodType.Nutrition)
            {
                return false;
            }
        }

        TotalProbability += SpawnProbability;
    }

    const bool TotalProbabilityValid =
        FSlitherSettingsValidation::IsNearlyEqual(
            TotalProbability, 1.0, 0.0001);

    return TotalProbabilityValid;
}

