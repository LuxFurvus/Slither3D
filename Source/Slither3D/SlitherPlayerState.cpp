
#include "SlitherPlayerState.h"

#include "Net/UnrealNetwork.h"


uint32 ASlitherPlayerState::GetLifeId() const
{
    return LifeData.LifeId;
}

int32 ASlitherPlayerState::GetMass() const
{
    return LifeData.Mass;
}

bool ASlitherPlayerState::IsAlive() const
{
    return LifeData.State == ESlitherLifeState::Alive;
}

int32 ASlitherPlayerState::GetKills() const
{
    return LifeData.Kills;
}

bool ASlitherPlayerState::TryEndLife(const uint32 ExpectedLifeId)
{
    const bool HasServerAuthority = HasAuthority();

    if (!HasServerAuthority || LifeData.State != ESlitherLifeState::Alive
        || ExpectedLifeId == 0 || LifeData.LifeId != ExpectedLifeId)
    {
        return false;
    }

    LifeData.State = ESlitherLifeState::Dead;
    return true;
}

void ASlitherPlayerState::AddKill(const uint32 ExpectedLifeId)
{
    const bool HasServerAuthority = HasAuthority();

    const bool CanAwardKill = LifeData.State == ESlitherLifeState::Alive
        || (LifeData.State == ESlitherLifeState::Dead
            && LifeData.DeathServerTime < 0.0);

    if (!HasServerAuthority || !CanAwardKill || ExpectedLifeId == 0
        || LifeData.LifeId != ExpectedLifeId || LifeData.Kills == MAX_int32)
    {
        return;
    }

    ++LifeData.Kills;
    ForceNetUpdate();
}

int32 ASlitherPlayerState::AddMass(const int32 Nutrition)
{
    const bool HasServerAuthority = HasAuthority();

    if (!HasServerAuthority || LifeData.State != ESlitherLifeState::Alive
        || Nutrition <= 0)
    {
        return 0;
    }

    const int32 RemainingMass = FSlitherSettingsGrowth::MaxMass - LifeData.Mass;
    const int32 AcceptedMass = FMath::Min(Nutrition, RemainingMass);

    if (AcceptedMass <= 0)
    {
        return 0;
    }

    LifeData.Mass += AcceptedMass;
    ForceNetUpdate();
    return AcceptedMass;
}

void ASlitherPlayerState::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ASlitherPlayerState, LifeData);
}

const FSlitherPlayerLifeData& ASlitherPlayerState::GetLifeData() const
{
    return LifeData;
}

bool ASlitherPlayerState::IsWaitingForSpawn() const
{
    return LifeData.State == ESlitherLifeState::WaitingForSpawn;
}

uint32 ASlitherPlayerState::CalculateNextLifeId() const
{
    uint32 NextLifeId = LifeData.LifeId + 1;

    if (NextLifeId == 0)
    {
        ++NextLifeId;
    }

    return NextLifeId;
}

bool ASlitherPlayerState::TryBeginNextLife(
    const uint32 ExpectedLifeId,
    const double SpawnServerTime)
{
    const bool HasServerAuthority = HasAuthority();

    if (!HasServerAuthority || LifeData.LifeId != ExpectedLifeId
        || LifeData.State != ESlitherLifeState::WaitingForSpawn
        || SpawnServerTime < 0.0)
    {
        return false;
    }

    FSlitherPlayerLifeData NewLifeData;
    NewLifeData.LifeId = CalculateNextLifeId();
    NewLifeData.State = ESlitherLifeState::Alive;
    NewLifeData.SpawnServerTime = SpawnServerTime;
    LifeData = NewLifeData;
    ForceNetUpdate();
    return true;
}

bool ASlitherPlayerState::TryQueueRespawn(
    const uint32 ExpectedLifeId,
    const double ServerTime)
{
    const bool HasServerAuthority = HasAuthority();

    if (!HasServerAuthority || ExpectedLifeId == 0
        || LifeData.LifeId != ExpectedLifeId
        || LifeData.State != ESlitherLifeState::Dead
        || LifeData.DeathServerTime < 0.0
        || LifeData.RespawnAvailableServerTime < 0.0
        || ServerTime < LifeData.RespawnAvailableServerTime)
    {
        return false;
    }

    LifeData.State = ESlitherLifeState::WaitingForSpawn;
    ForceNetUpdate();
    return true;
}

void ASlitherPlayerState::FinalizeLifeDeath(
    const uint32 ExpectedLifeId,
    const double ServerTime)
{
    const bool HasServerAuthority = HasAuthority();

    if (!HasServerAuthority || ExpectedLifeId == 0
        || LifeData.LifeId != ExpectedLifeId
        || LifeData.State != ESlitherLifeState::Dead
        || LifeData.DeathServerTime >= 0.0
        || ServerTime < LifeData.SpawnServerTime)
    {
        return;
    }

    LifeData.DeathServerTime = ServerTime;
    LifeData.RespawnAvailableServerTime =
        ServerTime + FSlitherSettingsRespawn::RespawnDelay;
    ForceNetUpdate();
}

double ASlitherPlayerState::GetLifeDuration(
    const double ServerTime) const
{
    if (LifeData.LifeId == 0
        || LifeData.SpawnServerTime < 0.0)
    {
        return 0.0;
    }

    const double EndTime
        = LifeData.State == ESlitherLifeState::Alive
        ? ServerTime : LifeData.DeathServerTime;

    const double Duration = EndTime - LifeData.SpawnServerTime;
    const double NonnegativeDuration = FMath::Max(Duration, 0.0);
    return NonnegativeDuration;
}

double ASlitherPlayerState::GetRespawnRemaining(
    const double ServerTime) const
{
    if (LifeData.LifeId == 0
        || LifeData.State == ESlitherLifeState::Alive
        || LifeData.RespawnAvailableServerTime < 0.0)
    {
        return 0.0;
    }

    const double Remaining
        = LifeData.RespawnAvailableServerTime - ServerTime;

    const double NonnegativeRemaining
        = FMath::Max(Remaining, 0.0);

    return NonnegativeRemaining;
}

bool ASlitherPlayerState::TryQueueFirstSpawn()
{
    const bool HasServerAuthority
        = HasAuthority();

    if (!HasServerAuthority
        || LifeData.LifeId != 0
        || LifeData.State != ESlitherLifeState::ReadyToStart)
    {
        return false;
    }

    LifeData.State
        = ESlitherLifeState::WaitingForSpawn;

    ForceNetUpdate();

    return true;
}

