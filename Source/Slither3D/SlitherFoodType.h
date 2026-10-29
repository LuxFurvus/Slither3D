
#pragma once

#include "CoreMinimal.h"

#include "SlitherFoodType.generated.h"


USTRUCT(BlueprintType)
struct FSlitherFoodType
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Food", meta = (ClampMin = "1"))
    int32 Nutrition = 5;

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Food", meta = (ClampMin = "0.1", ClampMax = "1.0"))
    float SpawnProbability = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Food", meta = (ClampMin = "1.0", Units = "cm"))
    float Radius = 10.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Food")
    FLinearColor Color;

public:

    FSlitherFoodType()
    {
        constexpr FColor DefaultColor(102, 204, 102, 255);

        Color = FLinearColor::FromSRGBColor(DefaultColor);
    }
};
