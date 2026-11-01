
#pragma once

#include "Components/ActorComponent.h"

#include "SlitherPlayerUIComponent.generated.h"


    DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnStartReadyEvent);

    DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnPlayerWormDeadEvent,
        const int32, MassNum,
        const int32, KillNum,
        const int32, SecondsFromRestart);

    DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKillEvent,
        const int32, KillNum);

    DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMassAddedEvent,
        const int32, MassNum);

UCLASS()
class USlitherPlayerUIComponent : public UActorComponent
{
    GENERATED_BODY()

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

    UPROPERTY(BlueprintAssignable, Category = "SlitherUi")
    FOnUIStateChangedEvent OnUIStateChanged;

private:

    USlitherPlayerUIComponent();

public:
    void HandleStartGameRequestResult(
        const uint32 ExpectedLifeId,
        const bool Accepted);

    UFUNCTION(BlueprintCallable, Category = "SlitherUi")
    void GetSessionResults(
        int32& FinalKills,
        int32& FinalMass,
        int32& FinalSeconds);

    UFUNCTION(BlueprintCallable, Category="SlitherUi",
        meta=(ToolTip="The player can call it with the button in RestartMenu widget"))
    void StartGame();
};
