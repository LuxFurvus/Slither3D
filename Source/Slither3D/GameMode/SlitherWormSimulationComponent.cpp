
#include "SlitherWormSimulationComponent.h"

#include "SlitherFoodManagerComponent.h"
#include "SlitherFoodTypes.h"
#include "Slither3D/SlitherPlayerState.h"
#include "Slither3D/WormPawn/SlitherBodyComponent.h"

#include "Engine/World.h"
#include "Logging/LogMacros.h"
#include "Misc/AssertionMacros.h"

#include "Slither3D/Slither3D.h"
#include "Slither3D/SlitherGameState.h"
#include "Slither3D/WormPawn/SlitherWormPawn.h"
#include "Slither3D/Settings/SlitherGameSettingsTypes.h"


USlitherWormSimulationComponent::USlitherWormSimulationComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    PrimaryComponentTick.bStartWithTickEnabled = false;
}

void USlitherWormSimulationComponent::SimulateStep(
    const ASlitherArena* Arena,
    const TArray<TWeakObjectPtr<ASlitherWormPawn>>& WormPawns,
    const double StepSeconds,
    const double ServerTime,
    USlitherFoodManagerComponent* FoodManager)
{
    if (!Arena)
    {
        return;
    }

    ++SimulationFrame;

    TArray<FSlitherWormStepState> StepStates;

    for (const TWeakObjectPtr<ASlitherWormPawn>& PawnReference : WormPawns)
    {
        ASlitherWormPawn* WormPawn = PawnReference.Get();

        if (!WormPawn)
        {
            continue;
        }

        const bool BeingDestroyed = WormPawn->IsActorBeingDestroyed();
        const uint32 LifeId = WormPawn->GetLifeId();

        if (BeingDestroyed || LifeId == 0)
        {
            continue;
        }

        const AController* PawnController = WormPawn->GetController();

        if (!PawnController)
        {
            WormPawn->ResetInputState();
            continue;
        }

        ASlitherPlayerState* PlayerState =
            WormPawn->GetPlayerState<ASlitherPlayerState>();

        if (!PlayerState)
        {
            continue;
        }

        const uint32 PlayerLifeId = PlayerState->GetLifeId();
        const bool PlayerBeingDestroyed = PlayerState->IsActorBeingDestroyed();

        if (PlayerBeingDestroyed || PlayerLifeId != LifeId)
        {
            continue;
        }

        FSlitherWormStepState StepState;
        StepState.WormPawn = WormPawn;
        StepState.PlayerState = PlayerState;
        StepState.LifeId = LifeId;
        StepState.PlayerId = PlayerState->GetPlayerId();
        StepState.PreviousHeadLocation = WormPawn->GetActorLocation();
        StepStates.Add(StepState);
    }

    for (FSlitherWormStepState& StepState : StepStates)
    {
        ASlitherWormPawn* WormPawn = StepState.WormPawn.Get();

        if (!WormPawn)
        {
            continue;
        }

        WormPawn->SimulateMovement(Arena, StepSeconds, ServerTime);
        StepState.CurrentHeadLocation = WormPawn->GetActorLocation();
        const FVector Movement =
            StepState.CurrentHeadLocation - StepState.PreviousHeadLocation;
        StepState.MovedDistance = Movement.Size2D();
    }

    if (FoodManager)
    {
        FoodManager->CollectFood(StepStates);
    }

    for (const FSlitherWormStepState& StepState : StepStates)
    {
        ASlitherWormPawn* WormPawn = StepState.WormPawn.Get();
        const ASlitherPlayerState* PlayerState = StepState.PlayerState.Get();

        if (!WormPawn || !PlayerState)
        {
            continue;
        }

        const bool BeingDestroyed = WormPawn->IsActorBeingDestroyed();
        const uint32 LifeId = WormPawn->GetLifeId();

        if (BeingDestroyed || LifeId != StepState.LifeId)
        {
            continue;
        }

        USlitherBodyComponent* BodyComponent = WormPawn->GetBodyComponent();

        if (BodyComponent)
        {
            const int32 Mass = PlayerState->GetMass();
            BodyComponent->ApplyGrowth(Mass, StepState.MovedDistance);
        }
    }

    if (FoodManager)
    {
        FoodManager->ReplenishNaturalFood(Arena, WormPawns);
    }
}

void USlitherWormSimulationComponent::PublishSnapshots(
    const TArray<TWeakObjectPtr<ASlitherWormPawn>>& WormPawns) const
{
    for (const TWeakObjectPtr<ASlitherWormPawn>& PawnReference : WormPawns)
    {
        if (ASlitherWormPawn* WormPawn = PawnReference.Get())
        {
            WormPawn->PublishSnapshot(SimulationFrame, LastSimulationTime);
        }
    }
}

void USlitherWormSimulationComponent::UpdateSimulation(
    const float DeltaSeconds,
    const ASlitherArena* Arena,
    const TArray<TWeakObjectPtr<ASlitherWormPawn>>& WormPawns,
    USlitherFoodManagerComponent* FoodManager)
{
    if (!Arena || DeltaSeconds <= 0.0f)
    {
        return;
    }

    const UWorld* ThisWorld = GetWorld();
    check(ThisWorld);

    const ASlitherGameState* SlitherGameState
        = ThisWorld->GetGameState<ASlitherGameState>();

    if (!SlitherGameState)
    {
        return;
    }

    const double ServerNow = SlitherGameState->GetServerWorldTimeSeconds();
    constexpr double StepSeconds = FSlitherSettingsNetwork::ServerSimulationInterval;
    constexpr int32 MaxSubsteps = FSlitherSettingsNetwork::MaxCatchUpSubsteps;
    constexpr double MaximumDebt = StepSeconds * MaxSubsteps;
    SimulationAccumulator += DeltaSeconds;
    PublishAccumulator += DeltaSeconds;

    if (SimulationAccumulator >= MaximumDebt + StepSeconds)
    {
        const double Remainder = FMath::Fmod(SimulationAccumulator, StepSeconds);
        const double DroppedTime = SimulationAccumulator - MaximumDebt - Remainder;
        SimulationAccumulator = MaximumDebt + Remainder;

        if (LastDebtWarningTime < 0.0 || ServerNow - LastDebtWarningTime >= 1.0)
        {
            UE_LOG(SlitherLog, Warning,
                TEXT("Server simulation discarded %.3f seconds of accumulated time."),
                DroppedTime);
            LastDebtWarningTime = ServerNow;
        }
    }

    int32 SubstepCount = 0;

    while (SimulationAccumulator >= StepSeconds && SubstepCount < MaxSubsteps)
    {
        SimulationAccumulator -= StepSeconds;
        LastSimulationTime = ServerNow - SimulationAccumulator;
        SimulateStep(Arena, WormPawns, StepSeconds, ServerNow, FoodManager);
        ++SubstepCount;
    }

    if (constexpr double PublishInterval
            = FSlitherSettingsNetwork::WormStatePublishInterval;
        SubstepCount > 0 && PublishAccumulator >= PublishInterval)
    {
        PublishAccumulator = FMath::Fmod(PublishAccumulator, PublishInterval);
        PublishSnapshots(WormPawns);
    }
}

uint32 USlitherWormSimulationComponent::GetSimulationFrame() const
{
    return SimulationFrame;
}
