
#pragma once

#include "CoreMinimal.h"

#include "SlitherFoodType.h"


struct FSlitherSettingsArena
{
public:

    static constexpr double ArenaWidth = 12000.0;
    static constexpr double ArenaHeight = 12000.0;
};

struct FSlitherSettingsRespawn
{
public:

    static constexpr float RespawnDelay = 3.0f;
};

struct FSlitherSettingsNetwork
{
public:

    static constexpr float ServerSimulationRate = 30.0f;

    static constexpr float InputSendRate = 20.0f;

    static constexpr float WormStatePublishRate = 20.0f;

    static constexpr float ClientInterpolationDelay = 0.1f;
};

struct FSlitherSettingsMovement
{
public:

    static constexpr float BaseSpeed = 600.0f;

    static constexpr float BoostSpeed = 900.0f;

    static constexpr float MaxTurnRate = 180.0f;
};

struct FSlitherSettingsBody
{
public:

    static constexpr float HeadRadius = 32.0f;

    static constexpr float BodySegmentRadius = 28.0f;

    static constexpr float SegmentSpacing = 50.0f;

    static constexpr float PathSampleDistance = 25.0f;
};

struct FSlitherSettingsGrowth
{
public:

    static constexpr int32 InitialMass = 100;

    static constexpr int32 InitialElementCount = 8;

    static constexpr int32 MaxElementCount = 128;

    static constexpr float LengthPerMassUnit = 5.0f;

    static constexpr int32 MaxMass = 1300;
};

struct FSlitherSettingsFood
{
private:

    static constexpr FColor GreenSrgbColor{102, 204, 102, 255};
    static constexpr FColor BlueSrgbColor{102, 204, 255, 255};
    static constexpr FColor RedSrgbColor{255, 102, 102, 255};
    static constexpr FColor GoldSrgbColor{255, 204, 51, 255};

    static constexpr FLinearColor GreenColor{GreenSrgbColor};
    static constexpr FLinearColor BlueColor{BlueSrgbColor};
    static constexpr FLinearColor RedColor{RedSrgbColor};
    static constexpr FLinearColor GoldColor{GoldSrgbColor};

public:

    static constexpr int32 NaturalFoodCount = 750;

    static constexpr FSlitherFoodType FoodTypes[4] =
    {
        {.Nutrition = 5, .SpawnProbability = 0.60f, .Radius = 10.0f, .FoodColor = GreenColor},
        {.Nutrition = 10, .SpawnProbability = 0.25f, .Radius = 14.0f, .FoodColor = BlueColor},
        {.Nutrition = 25, .SpawnProbability = 0.10f, .Radius = 18.0f, .FoodColor = RedColor},
        {.Nutrition = 50, .SpawnProbability = 0.05f, .Radius = 24.0f, .FoodColor = GoldColor}
    };

    static constexpr float DeathFoodMassFraction = 0.5f;

    static constexpr float DeathFoodLifetime = 30.0f;

    static constexpr int32 MaxDeathFoodCount = 1000;

private:

    static constexpr bool IsFoodTypeValid(
        const FSlitherFoodType& FoodType);

public:

    static constexpr bool HasValidFoodTypes();
};
