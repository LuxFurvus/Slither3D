
#include "SlitherPlayerState.h"

#include "Net/UnrealNetwork.h"


uint32 ASlitherPlayerState::GetLifeId() const
{
    return LifeId;
}

int32 ASlitherPlayerState::GetMass() const
{
    return Mass;
}

bool ASlitherPlayerState::IsAlive() const
{
    return Alive;
}

int32 ASlitherPlayerState::GetKills() const
{
    return Kills;
}

bool ASlitherPlayerState::TryEndLife(const uint32 ExpectedLifeId)
{
    const bool HasServerAuthority = HasAuthority();

    if (!HasServerAuthority || !Alive || ExpectedLifeId == 0
        || LifeId != ExpectedLifeId)
    {
        return false;
    }

    Alive = false;
    ForceNetUpdate();
    return true;
}

void ASlitherPlayerState::AddKill()
{
    const bool HasServerAuthority = HasAuthority();

    if (!HasServerAuthority || LifeId == 0 || Kills == MAX_int32)
    {
        return;
    }

    ++Kills;
    ForceNetUpdate();
}

int32 ASlitherPlayerState::AddMass(const int32 Nutrition)
{
    const bool HasServerAuthority = HasAuthority();

    if (!HasServerAuthority || !Alive || Nutrition <= 0)
    {
        return 0;
    }

    const int32 RemainingMass = FSlitherSettingsGrowth::MaxMass - Mass;
    const int32 AcceptedMass = FMath::Min(Nutrition, RemainingMass);

    if (AcceptedMass <= 0)
    {
        return 0;
    }

    Mass += AcceptedMass;
    ForceNetUpdate();
    return AcceptedMass;
}

void ASlitherPlayerState::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ASlitherPlayerState, Mass);
    DOREPLIFETIME(ASlitherPlayerState, Alive);
    DOREPLIFETIME(ASlitherPlayerState, Kills);
}

uint32 ASlitherPlayerState::BeginNextLife()
{
    if (const bool HasServerAuthority
            = HasAuthority();
        !HasServerAuthority)
    {
        return LifeId;
    }

    Mass = FSlitherSettingsGrowth::InitialMass;
    Alive = true;
    Kills = 0;
    ForceNetUpdate();
    ++LifeId;

    if (LifeId == 0)
    {
        ++LifeId;
    }

    return LifeId;
}

