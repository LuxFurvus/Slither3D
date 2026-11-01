
#include "SlitherPlayerUIComponent.h"


USlitherPlayerUIComponent::USlitherPlayerUIComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    SetIsReplicatedByDefault(false);
}

void USlitherPlayerUIComponent::SetSessionResults(
    const int32 InResultKills,
    const int32 InResultMass,
    const int32 InResultSeconds)
{
    LastSessionKills = InResultKills;
    LastSessionMass = InResultMass;
    LastSessionSeconds = InResultSeconds;
}

bool USlitherPlayerUIComponent::IsNewGame() const
{
    return bIsNewGame;
}

void USlitherPlayerUIComponent::GetSessionResults(
    int32& FinalKills,
    int32& FinalMass,
    int32& FinalSeconds) const
{
    FinalKills = LastSessionKills;
    FinalMass = LastSessionMass;
    FinalSeconds = LastSessionSeconds;
}

void USlitherPlayerUIComponent::StartGame()
{
    bIsNewGame = false;
}
