
#pragma once

#include "GameFramework/PlayerState.h"

#include "SlitherPlayerState.generated.h"


UCLASS()
class ASlitherPlayerState : public APlayerState
{
    GENERATED_BODY()

private:

    uint32 LifeId = 0;

public:

    uint32 GetLifeId() const;

    uint32 BeginNextLife();
};
