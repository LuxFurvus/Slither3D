
#include "SlitherPlayerUIComponent.h"


void USlitherPlayerUIComponent::HandleStartGameRequestResult(
    const uint32 ExpectedLifeId,
    const bool Accepted)
{
    if (!StartWaitForRequestComplete
        || LifeIdStartRequested != ExpectedLifeId)
    {
        return;
    }

    if (!Accepted)
    {
        StartWaitForRequestComplete = false;
    }
}

void USlitherPlayerUIComponent::StartGame()
{
    
}
