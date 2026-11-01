
#include "SlitherHUD.h"

#include "Blueprint/UserWidget.h"


bool ASlitherHUD::AreWidgetsReady() const
{
    return RestartMenuWidget && PlayerHudWidget;
}

bool ASlitherHUD::InitializeWidgets()
{
    if (const bool WidgetsReady
        = AreWidgetsReady())
    {
        return true;
    }

    if (!RestartMenuClass || !PlayerHudClass)
    {
        return false;
    }

    APlayerController* PlayerController
        = GetOwningPlayerController();

    if (!PlayerController)
    {
        return false;
    }

    if (const bool LocalController
            = PlayerController->IsLocalController();
        !LocalController)
    {
        return false;
    }

    if (!RestartMenuWidget)
    {
        RestartMenuWidget = CreateWidget<UUserWidget>(
            PlayerController, RestartMenuClass, NAME_None);
    }

    if (!PlayerHudWidget)
    {
        PlayerHudWidget = CreateWidget<UUserWidget>(
            PlayerController, PlayerHudClass, NAME_None);
    }

    const bool CreatedBothWidgets
        = AreWidgetsReady();

    return CreatedBothWidgets;
}

void ASlitherHUD::ShowRestartMenu() const
{
    if (const bool WidgetsReady
            = AreWidgetsReady();
        !WidgetsReady)
    {
        return;
    }

    if (const bool PlayerHudVisible
        = PlayerHudWidget->IsInViewport())
    {
        PlayerHudWidget->RemoveFromParent();
    }

    if (const bool RestartMenuVisible
            = RestartMenuWidget->IsInViewport();
        !RestartMenuVisible)
    {
        RestartMenuWidget->AddToPlayerScreen(0);
    }
}

void ASlitherHUD::ShowPlayerHud() const
{
    if (const bool WidgetsReady
            = AreWidgetsReady();
        !WidgetsReady)
    {
        return;
    }

    if (const bool RestartMenuVisible
        = RestartMenuWidget->IsInViewport())
    {
        RestartMenuWidget->RemoveFromParent();
    }

    if (const bool PlayerHudVisible
            = PlayerHudWidget->IsInViewport();
        !PlayerHudVisible)
    {
        PlayerHudWidget->AddToPlayerScreen(0);
    }
}
