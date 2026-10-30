
#pragma once

#include "GameFramework/GameMode.h"

#include "SlitherGameMode.generated.h"

class ASlitherArena;


UCLASS()
class ASlitherGameMode : public AGameMode
{
    GENERATED_BODY()
private:

    UPROPERTY(Transient)
    TObjectPtr<ASlitherArena> Arena = nullptr;

private:

    ASlitherGameMode();

    void InitializeArena();

    void StartPlay() override;

    void PostLogin(
        APlayerController* NewPlayer) override;

    void Logout(
        AController* Exiting) override;

public:

    ASlitherArena* GetArena() const;
};
