
#include "SlitherGameSettingsTypes.h"

#include "SlitherSettingsValidation.h"


constexpr bool FSlitherSettingsFood::IsFoodTypeValid(
    const FSlitherFoodType& FoodType)
{
    const bool NutritionValid = FoodType.Nutrition >= 1;
    const bool RadiusValid = FoodType.Radius >= 1.0f;
    const bool AlphaValid = FoodType.FoodColor.A >= 1;

    const bool ProbabilityValid =
        FSlitherSettingsValidation::IsInRange(
            FoodType.SpawnProbability, 0.0f, 1.0f);

    const bool Result =
        NutritionValid
        && RadiusValid
        && ProbabilityValid
        && AlphaValid;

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

