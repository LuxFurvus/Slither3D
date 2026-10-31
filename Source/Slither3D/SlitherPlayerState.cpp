
#include "SlitherPlayerState.h"


uint32 ASlitherPlayerState::GetLifeId() const
{
    return LifeId;
}

uint32 ASlitherPlayerState::BeginNextLife()
{
    if (const bool HasServerAuthority
            = HasAuthority();
        !HasServerAuthority)
    {
        return LifeId;
    }

    ++LifeId;

    if (LifeId == 0)
    {
        ++LifeId;
    }

    return LifeId;
}

