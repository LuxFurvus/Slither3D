
#pragma once

#include "Engine/DataAsset.h"

#include "SlitherGameSettingsTypes.h"

#include "SlitherGameSettings.generated.h"


UCLASS(BlueprintType)
class USlitherGameSettings : public UDataAsset
{
    GENERATED_BODY()
public:

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    FSlitherSettingsArena ArenaSettings;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    FSlitherSettingsRespawn RespawnSettings;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    FSlitherSettingsNetwork NetworkSettings;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    FSlitherSettingsMovement MovementSettings;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    FSlitherSettingsBody BodySettings;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    FSlitherSettingsGrowth GrowthSettings;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    FSlitherSettingsFood FoodSettings;

};
