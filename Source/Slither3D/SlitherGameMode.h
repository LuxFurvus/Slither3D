
#pragma once

#include "GameFramework/GameMode.h"

#include "SlitherGameMode.generated.h"


UCLASS()
class ASlitherGameMode : public AGameMode
{
    GENERATED_BODY()
private:

    ASlitherGameMode();

    void PostLogin(
        APlayerController* NewPlayer) override;

    void Logout(
        AController* Exiting) override;
};
