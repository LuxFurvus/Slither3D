
#include "SlitherPlayerUIComponent.h"


USlitherPlayerUIComponent::USlitherPlayerUIComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    SetIsReplicatedByDefault(false);
}

int32 USlitherPlayerUIComponent::GetMassNum() const
{
    return {};
}

int32 USlitherPlayerUIComponent::GetKillNum() const
{
    return {};
}

int32 USlitherPlayerUIComponent::GetSecondsFromRestart() const
{
    return {};
}

bool USlitherPlayerUIComponent::CanStartGame() const
{
    return {};
}

void USlitherPlayerUIComponent::UpdateLocalUI()
{
    
}

void USlitherPlayerUIComponent::HandleStartGameRequestResult(
    const uint32 ExpectedLifeId,
    const bool Accepted)
{
    if (!StartWaitForRequestAccepted
        || RequestedLifeId != ExpectedLifeId)
    {
        return;
    }

    if (!Accepted)
    {
        StartWaitForRequestAccepted = false;
    }
}

void USlitherPlayerUIComponent::RequestUIRefresh()
{
    
}

void USlitherPlayerUIComponent::StartGame()
{
    
}
