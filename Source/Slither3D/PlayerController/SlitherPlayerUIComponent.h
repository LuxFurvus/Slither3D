
#pragma once

#include "Components/ActorComponent.h"

#include "SlitherPlayerUIComponent.generated.h"


UCLASS()
class USlitherPlayerUIComponent : public UActorComponent
{
    GENERATED_BODY()

    DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnStartReadyEvent);

    DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnPlayerWormDeadEvent,
        const int, MassNum, const int, KillNum, const int, SecondsFromRestart);

    DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKillEvent, const int, KillNum);

    DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMassAddedEvent, const int, MassNum);

public:

    UPROPERTY(BlueprintAssignable, Category="SlitherUi",
        meta=(ToolTip="When the system is ready for the player to start the first session"))
    FOnStartReadyEvent OnFirstStartReady;

    UPROPERTY(BlueprintAssignable, Category="SlitherUi",
        meta=(ToolTip="When the system is ready for the player to start a new session"))
    FOnStartReadyEvent OnNewStartReady;

    UPROPERTY(BlueprintAssignable, Category="SlitherUi")
    FOnPlayerWormDeadEvent OnPlayerWormDies;

    UPROPERTY(BlueprintAssignable, Category="SlitherUi",
        meta=(ToolTip="When some worm bumpdies against the player's worm"))
    FOnKillEvent OnKill;

    UPROPERTY(BlueprintAssignable, Category="SlitherUi",
        meta=(ToolTip="When the player's worm increases its mass"))
    FOnMassAddedEvent OnMassIncreased;

public:

    UFUNCTION(BlueprintCallable, Category="SlitherUi",
        meta=(ToolTip="The player can call it with the button in RestartMenu widget"))
    void StartGame();
};
