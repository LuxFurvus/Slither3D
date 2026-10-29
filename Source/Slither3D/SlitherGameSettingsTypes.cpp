
#include "SlitherGameSettingsTypes.h"

FSlitherSettingsFood::FSlitherSettingsFood()
{
    FSlitherFoodType GreenFoodType;
    GreenFoodType.Nutrition = 5;
    GreenFoodType.SpawnProbability = 0.60f;
    GreenFoodType.Radius = 10.0f;
    constexpr FColor GreenSrgbColor(102, 204, 102, 255);
    GreenFoodType.Color
        = FLinearColor::FromSRGBColor(GreenSrgbColor);
    FoodTypes.Emplace(GreenFoodType);

    FSlitherFoodType BlueFoodType;
    BlueFoodType.Nutrition = 10;
    BlueFoodType.SpawnProbability = 0.25f;
    BlueFoodType.Radius = 14.0f;
    constexpr FColor BlueSrgbColor(102, 204, 255, 255);
    BlueFoodType.Color
        = FLinearColor::FromSRGBColor(BlueSrgbColor);
    FoodTypes.Emplace(BlueFoodType);

    FSlitherFoodType RedFoodType;
    RedFoodType.Nutrition = 25;
    RedFoodType.SpawnProbability = 0.10f;
    RedFoodType.Radius = 18.0f;
    constexpr FColor RedSrgbColor(255, 102, 102, 255);
    RedFoodType.Color
        = FLinearColor::FromSRGBColor(RedSrgbColor);
    FoodTypes.Emplace(RedFoodType);

    FSlitherFoodType GoldFoodType;
    GoldFoodType.Nutrition = 50;
    GoldFoodType.SpawnProbability = 0.05f;
    GoldFoodType.Radius = 24.0f;
    constexpr FColor GoldSrgbColor(255, 204, 51, 255);
    GoldFoodType.Color
        = FLinearColor::FromSRGBColor(GoldSrgbColor);
    FoodTypes.Emplace(GoldFoodType);
}
