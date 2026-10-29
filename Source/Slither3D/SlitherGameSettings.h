
#pragma once

#include "Engine/DataAsset.h"

#include "SlitherGameSettingsTypes.h"

#include "SlitherGameSettings.generated.h"


UCLASS(BlueprintType)
class USlitherGameSettings : public UDataAsset
{
    GENERATED_BODY()
public:

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
        Category = "SlitherGameSettings")
    FSlitherSettingsArena ArenaSettings;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
        Category = "SlitherGameSettings")
    FSlitherSettingsRespawn RespawnSettings;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
        Category = "SlitherGameSettings")
    FSlitherSettingsNetwork NetworkSettings;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
        Category = "SlitherGameSettings")
    FSlitherSettingsMovement MovementSettings;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
        Category = "SlitherGameSettings")
    FSlitherSettingsBody BodySettings;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
        Category = "SlitherGameSettings")
    FSlitherSettingsGrowth GrowthSettings;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
        Category = "SlitherGameSettings")
    FSlitherSettingsFood FoodSettings;

};
