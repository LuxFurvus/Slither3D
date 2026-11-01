
#pragma once

#include "Components/ActorComponent.h"

#include "SlitherPlayerUIComponent.generated.h"


    DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnStartReadyEvent);

    DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnPlayerWormDeadEvent,
        const int32, MassNum,
        const int32, KillNum,
        const int32, SecondsFromRestart);

    DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSessionValueChangedEvent,
        const int32, NewValue);

UCLASS()
class USlitherPlayerUIComponent : public UActorComponent
{
    GENERATED_BODY()

public:

    UPROPERTY(BlueprintAssignable, Category="SlitherUi",
        meta=(ToolTip="When the system is ready for the player to send request for a new game"))
    FOnStartReadyEvent OnReadyToRequestRestart;

    UPROPERTY(BlueprintAssignable, Category="SlitherUi")
    FOnPlayerWormDeadEvent OnPlayerWormDies;

    UPROPERTY(BlueprintAssignable, Category="SlitherUi",
        meta=(ToolTip="When some worm bumpdies against the player's worm"))
    FOnSessionValueChangedEvent OnKill;

    UPROPERTY(BlueprintAssignable, Category="SlitherUi",
        meta=(ToolTip="When the player's worm increases its mass"))
    FOnSessionValueChangedEvent OnMassIncreased;

    UPROPERTY(BlueprintAssignable, Category="SlitherUi",
        meta=(ToolTip="When another second passed on the server"))
    FOnSessionValueChangedEvent OnSecondPassed;

private:

    USlitherPlayerUIComponent();

private:

    int32 LastSessionKills = 0;
    int32 LastSessionMass = 0;
    int32 LastSessionSeconds = 0;

    bool bIsNewGame = false;

public:

    void SetSessionResults(
        const int32 InResultKills,
        const int32 InResultMass,
        const int32 InResultSeconds);

    UFUNCTION(BlueprintCallable, Category = "SlitherUi")
    bool IsNewGame() const;

    UFUNCTION(BlueprintCallable, Category = "SlitherUi")
    void GetSessionResults(
        int32& FinalKills,
        int32& FinalMass,
        int32& FinalSeconds) const;

    UFUNCTION(BlueprintCallable, Category="SlitherUi",
        meta=(ToolTip="The player can call it with the button in RestartMenu widget"))
    void StartGame();
};
