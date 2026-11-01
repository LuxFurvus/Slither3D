
#include "SlitherPlayerUIComponent.h"


USlitherPlayerUIComponent::USlitherPlayerUIComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    SetIsReplicatedByDefault(false);
}

void USlitherPlayerUIComponent::GetSessionResults(
    int32& FinalKills,
    int32& FinalMass,
    int32& FinalSeconds)
{
    
}

void USlitherPlayerUIComponent::StartGame()
{
    
}
