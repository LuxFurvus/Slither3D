#pragma once

#include "Components/ActorComponent.h"

#include "SlitherBotManagerComponent.generated.h"

class AController;
class ASlitherBotController;
class ASlitherGameMode;


UCLASS()
class USlitherBotManagerComponent : public UActorComponent
{
    GENERATED_BODY()

private:

    bool EndingPlay = false;
    double NextCreationAttemptTime = 0.0;

    UPROPERTY()
    TArray<TObjectPtr<ASlitherBotController>> Bots;

private:

    ASlitherBotController* CreateBot(
        ASlitherGameMode* GameMode, const int32 BotIndex);

    static void DestroyBot(
        ASlitherGameMode* GameMode, ASlitherBotController* Bot);

protected:

    void EndPlay(
        const EEndPlayReason::Type EndPlayReason) override;

public:

    USlitherBotManagerComponent();

    bool IsRegisteredBot(
        const AController* Controller) const;

    void UpdateBots(
        ASlitherGameMode* GameMode, const double ServerTime);

    void ShutdownBots(
        ASlitherGameMode* GameMode);
};
