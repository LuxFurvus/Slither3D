
#pragma once

#include "GameFramework/HUD.h"

#include "SlitherHUD.generated.h"


UCLASS()
class ASlitherHUD : public AHUD
{
    GENERATED_BODY()
public:

    UPROPERTY(EditDefaultsOnly, Category="SlitherUi")
    TSubclassOf<UUserWidget> RestartMenuClass = nullptr;

    UPROPERTY(EditDefaultsOnly, Category="SlitherUi")
    TSubclassOf<UUserWidget> PlayerHudClass = nullptr;

    UPROPERTY()
    TObjectPtr<UUserWidget> RestartMenuWidget = nullptr;

    UPROPERTY()
    TObjectPtr<UUserWidget> PlayerHudWidget = nullptr;
};
