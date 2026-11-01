
#pragma once

#include "GameFramework/HUD.h"

#include "SlitherHUD.generated.h"


UCLASS()
class ASlitherHUD : public AHUD
{
    GENERATED_BODY()

private:

    UPROPERTY(EditDefaultsOnly, Category = "SlitherUi")
    TSubclassOf<UUserWidget> RestartMenuClass = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "SlitherUi")
    TSubclassOf<UUserWidget> PlayerHudClass = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UUserWidget> RestartMenuWidget = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UUserWidget> PlayerHudWidget = nullptr;

public:

    bool InitializeWidgets();

    bool AreWidgetsReady() const;

    void ShowRestartMenu() const;

    void ShowPlayerHud() const;
};
