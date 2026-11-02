
#include "SlitherPlayerState.h"

#include "Net/UnrealNetwork.h"

#include "SlitherPlayerLifeComponent.h"
#include "SlitherPlayerSessionStatsComponent.h"
#include "Slither3D/SlitherGameState.h"
#include "Slither3D/PlayerController/SlitherPlayerController.h"
#include "Slither3D/PlayerController/SlitherPlayerServerComponent.h"


ASlitherPlayerState::ASlitherPlayerState()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;

    LifeComponent
        = CreateDefaultSubobject<USlitherPlayerLifeComponent>(
            TEXT("PlayerCameraComponent"));
    check(LifeComponent);

    SessionStatsComponent
        = CreateDefaultSubobject<USlitherPlayerSessionStatsComponent>(
            TEXT("PlayerInputComponent"));
    check(SessionStatsComponent);
}

void ASlitherPlayerState::PublishSessionSeconds(
    const double ServerTime)
{
    const double Duration
        = GetLifeDuration(ServerTime);

    const int32 CompleteSeconds
        = FMath::FloorToInt(Duration);

    while (PublishedSeconds < CompleteSeconds)
    {
        ++PublishedSeconds;

        NotifySessionUpdate(true);
    }
}

void ASlitherPlayerState::NotifySessionUpdate(
    const bool SessionActive) const
{
    const bool Authority = HasAuthority();

    if (!Authority || LifeData.LifeId == 0)
    {
        return;
    }

    AActor* OwnerActor = GetOwner();

    const ASlitherPlayerController* PlayerController
        = Cast<ASlitherPlayerController>(OwnerActor);

    if (!PlayerController)
    {
        return;
    }

    USlitherPlayerServerComponent* ServerComponent
        = PlayerController->GetPlayerServerComponent();

    if (!ServerComponent)
    {
        return;
    }

    const int32 AdditionalMass
        = LifeData.Mass - FSlitherSettingsGrowth::InitialMass;

    const int32 DisplayMass = FMath::Max(AdditionalMass, 0);

    ServerComponent->ClientSessionUpdate(
        LifeData.LifeId,
        LifeData.Kills,
        DisplayMass,
        TotalKillScore,
        TotalMassScore,
        PublishedSeconds,
        SessionActive,
        LifeData.RespawnAvailableServerTime);
}

void ASlitherPlayerState::Tick(
    const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    const bool Authority = HasAuthority();

    if (!Authority || LifeData.State != ESlitherLifeState::Alive)
    {
        return;
    }

    const UWorld* ThisWorld = GetWorld();

    if (!ThisWorld)
    {
        return;
    }

    const ASlitherGameState* GameState
        = ThisWorld->GetGameState<ASlitherGameState>();

    if (!GameState)
    {
        return;
    }

    const double ServerTime
        = GameState->GetServerWorldTimeSeconds();

    PublishSessionSeconds(ServerTime);
}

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

bool ASlitherPlayerState::TryEndLife(
    const uint32 ExpectedLifeId)
{
    const bool HasServerAuthority
        = HasAuthority();

    if (!HasServerAuthority
        || LifeData.State != ESlitherLifeState::Alive
        || ExpectedLifeId == 0
        || LifeData.LifeId != ExpectedLifeId)
    {
        return false;
    }

    LifeData.State = ESlitherLifeState::Dead;

    return true;
}

void ASlitherPlayerState::AddKill(
    const uint32 ExpectedLifeId)
{
    const bool HasServerAuthority = HasAuthority();

    const bool CanAwardKill
        = LifeData.State == ESlitherLifeState::Alive
        || (LifeData.State == ESlitherLifeState::Dead
            && LifeData.DeathServerTime < 0.0);

    if (!HasServerAuthority
        || !CanAwardKill
        || ExpectedLifeId == 0
        || LifeData.LifeId != ExpectedLifeId
        || LifeData.Kills == MAX_int32)
    {
        return;
    }

    ++LifeData.Kills;
    ForceNetUpdate();
    NotifySessionUpdate(true);
}

int32 ASlitherPlayerState::AddMass(
    const int32 Nutrition)
{
    const bool HasServerAuthority = HasAuthority();

    if (!HasServerAuthority
        || LifeData.State != ESlitherLifeState::Alive
        || Nutrition <= 0)
    {
        return 0;
    }

    const int32 RemainingMass = MAX_int32 - LifeData.Mass;
    const int32 AcceptedMass = FMath::Min(Nutrition, RemainingMass);

    if (AcceptedMass <= 0)
    {
        return 0;
    }

    LifeData.Mass += AcceptedMass;
    ForceNetUpdate();
    NotifySessionUpdate(true);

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
    const bool HasServerAuthority
        = HasAuthority();

    if (!HasServerAuthority
        || LifeData.LifeId != ExpectedLifeId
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

    PublishedSeconds = 0;

    SetActorTickEnabled(true);

    ForceNetUpdate();

    NotifySessionUpdate(true);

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

    const int32 SessionMassScore
        = LifeData.Mass - FSlitherSettingsGrowth::InitialMass;
    const int32 RemainingMassScore
        = MAX_int32 - TotalMassScore;
    const int32 AwardedMassScore
        = FMath::Min(SessionMassScore, RemainingMassScore);
    TotalMassScore += AwardedMassScore;

    const int32 RemainingKillScore
        = MAX_int32 - TotalKillScore;
    const int32 AwardedKillScore
        = FMath::Min(LifeData.Kills, RemainingKillScore);
    TotalKillScore += AwardedKillScore;

    LifeData.RespawnAvailableServerTime
        = ServerTime + FSlitherSettingsRespawn::RespawnDelay;

    PublishSessionSeconds(ServerTime);

    SetActorTickEnabled(false);

    ForceNetUpdate();

    NotifySessionUpdate(false);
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

    const double Duration
        = EndTime - LifeData.SpawnServerTime;
    const double NonnegativeDuration
        = FMath::Max(Duration, 0.0);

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

