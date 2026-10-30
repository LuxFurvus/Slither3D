
#pragma once

#include "Engine/DataAsset.h"

#include "SlitherGameSettingsTypes.h"

#include "SlitherGameSettings.generated.h"


UCLASS(BlueprintType)
class USlitherGameSettings : public UDataAsset
{
    GENERATED_BODY()
public:

    UPROPERTY(BlueprintReadOnly,
        Category = "SlitherGameSettings")
    FSlitherSettingsArena ArenaSettings;

    UPROPERTY(BlueprintReadOnly,
        Category = "SlitherGameSettings")
    FSlitherSettingsRespawn RespawnSettings;

    UPROPERTY(BlueprintReadOnly,
        Category = "SlitherGameSettings")
    FSlitherSettingsNetwork NetworkSettings;

    UPROPERTY(BlueprintReadOnly,
        Category = "SlitherGameSettings")
    FSlitherSettingsMovement MovementSettings;

    UPROPERTY(BlueprintReadOnly,
        Category = "SlitherGameSettings")
    FSlitherSettingsBody BodySettings;

    UPROPERTY(BlueprintReadOnly,
        Category = "SlitherGameSettings")
    FSlitherSettingsGrowth GrowthSettings;

    UPROPERTY(BlueprintReadOnly,
        Category = "SlitherGameSettings")
    FSlitherSettingsFood FoodSettings;

public:

    void ValidateAndFix() const;
};
