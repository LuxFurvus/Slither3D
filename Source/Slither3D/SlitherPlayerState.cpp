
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

int32 ASlitherPlayerState::AddMass(const int32 Nutrition)
{
    const bool HasServerAuthority = HasAuthority();

    if (!HasServerAuthority || Nutrition <= 0)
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
    ForceNetUpdate();
    ++LifeId;

    if (LifeId == 0)
    {
        ++LifeId;
    }

    return LifeId;
}

