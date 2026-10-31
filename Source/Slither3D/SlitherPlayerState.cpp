#include "SlitherPlayerState.h"


uint32 ASlitherPlayerState::GetLifeId() const
{
    return LifeId;
}

uint32 ASlitherPlayerState::BeginNextLife()
{
    const bool HasServerAuthority = HasAuthority();

    if (!HasServerAuthority)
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

