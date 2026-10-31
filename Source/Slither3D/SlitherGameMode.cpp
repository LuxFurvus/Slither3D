
#include "SlitherGameMode.h"

#include "Logging/LogMacros.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AssertionMacros.h"

#include "Slither3D.h"
#include "SlitherArena.h"
#include "SlitherGameState.h"
#include "SlitherPlayerController.h"
#include "SlitherPlayerState.h"
#include "SlitherWormPawn.h"
#include "SlitherWormSimulationComponent.h"
#include "SlitherWormSpawnComponent.h"


ASlitherGameMode::ASlitherGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;

    GameStateClass
        = ASlitherGameState::StaticClass();
    PlayerStateClass
        = ASlitherPlayerState::StaticClass();
    PlayerControllerClass
        = ASlitherPlayerController::StaticClass();
    DefaultPawnClass
        = ASlitherWormPawn::StaticClass();

    WormSimulationComponent
        = CreateDefaultSubobject<USlitherWormSimulationComponent>(
            TEXT("WormSimulationComponent"));
    WormSpawnComponent
        = CreateDefaultSubobject<USlitherWormSpawnComponent>(
            TEXT("WormSpawnComponent"));
}

ASlitherArena* ASlitherGameMode::InitializeArena()
{
    const bool HasServerAuthority
        = HasAuthority();
    check(HasServerAuthority);

    if (ArenaInitializationAttempted)
    {
        ASlitherArena* ArenaPointer = GetArena();

        return ArenaPointer;
    }

    check(Arena == nullptr);
    ArenaInitializationAttempted = true;

    const UWorld* ThisWorld = GetWorld();
    check(ThisWorld);

    UClass* ArenaClass = ASlitherArena::StaticClass();
    TArray<AActor*> FoundActors;

    UGameplayStatics::GetAllActorsOfClass(ThisWorld, ArenaClass, FoundActors);

    const int32 ArenaCount = FoundActors.Num();
    if (ArenaCount != 1)
    {
        UE_LOG(SlitherLog, Error,
            TEXT("Expected exactly one arena, found %d; simulation is disabled."),
            ArenaCount);
        return nullptr;
    }

    AActor* FoundActor = FoundActors[0];
    ASlitherArena* FoundArena = Cast<ASlitherArena>(FoundActor);
    check(FoundArena);

    constexpr double TransformTolerance = 0.0001;

    const FQuat ArenaRotation = FoundArena->GetActorQuat();
    const bool RotationIsIdentity
        = ArenaRotation.Equals(FQuat::Identity, TransformTolerance);

    const FVector ArenaScale = FoundArena->GetActorScale3D();
    const bool ScaleIsUnit
        = ArenaScale.Equals(FVector::OneVector, TransformTolerance);
    if (!RotationIsIdentity || !ScaleIsUnit)
    {
        UE_LOG(SlitherLog, Error,
            TEXT("Arena must have identity rotation and unit scale; simulation is disabled."));
        return nullptr;
    }

    Arena = FoundArena;

    return FoundArena;
}

void ASlitherGameMode::StartPlay()
{
    const ASlitherArena* ArenaPointer
        = InitializeArena();

    const bool ArenaIsReady
        = static_cast<bool>(ArenaPointer);

    Super::StartPlay();

    SetActorTickEnabled(ArenaIsReady);
}

void ASlitherGameMode::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    const bool HasServerAuthority = HasAuthority();
    const ASlitherArena* ArenaPointer = GetArena();

    if (!HasServerAuthority || !ArenaPointer || DeltaSeconds <= 0.0f)
    {
        return;
    }

    if (const bool ArenaIsBeingDestroyed
        = ArenaPointer->IsActorBeingDestroyed())
    {
        SetActorTickEnabled(false);
        return;
    }

    const TArray<TWeakObjectPtr<ASlitherWormPawn>>& WormPawns
        = WormSpawnComponent->GetSpawnSlotPawns();
    WormSimulationComponent->UpdateSimulation(
        DeltaSeconds, ArenaPointer, WormPawns);
}

ASlitherArena* ASlitherGameMode::GetArena() const
{
    ASlitherArena* ArenaPointer
        = Arena.Get();
    return ArenaPointer;
}

TOptional<TPair<FTransform, int32>> ASlitherGameMode::TryGetSpawnTransform()
{
    const ASlitherArena* ArenaPointer = InitializeArena();
    const TOptional<TPair<FTransform, int32>> OptionalSpawnResult
        = WormSpawnComponent->TryGetSpawnTransform(ArenaPointer);

    return OptionalSpawnResult;
}

void ASlitherGameMode::RestartPlayer(AController* NewPlayer)
{
    const bool HasServerAuthority = HasAuthority();
    check(HasServerAuthority);

    check(NewPlayer);

    const bool ControllerIsPlayer
        = NewPlayer->IsPlayerController();
    check(ControllerIsPlayer);

    if (const APawn* ExistingPawn
        = NewPlayer->GetPawn())
    {
        return;
    }

    const TOptional<TPair<FTransform, int32>> OptionalSpawnResult
        = TryGetSpawnTransform();

    if (const bool SpawnPositionIsAvailable
            = OptionalSpawnResult.IsSet();
        !SpawnPositionIsAvailable)
    {
        UE_LOG(SlitherLog, Warning,
            TEXT("No free worm spawn position; player remains without a Pawn."));
        return;
    }

    const TPair<FTransform, int32>& SpawnResult
        = OptionalSpawnResult.GetValue();
    const FTransform SpawnTransform = SpawnResult.Key;
    const int32 SpawnSlotIndex = SpawnResult.Value;

    ASlitherPlayerState* WormPlayerState
        = NewPlayer->GetPlayerState<ASlitherPlayerState>();
    check(WormPlayerState);

    APawn* SpawnedPawn = SpawnDefaultPawnAtTransform(NewPlayer, SpawnTransform);
    check(SpawnedPawn);

    ASlitherWormPawn* WormPawn = Cast<ASlitherWormPawn>(SpawnedPawn);
    check(WormPawn);

    WormSpawnComponent->RegisterSpawnSlotPawn(SpawnSlotIndex, WormPawn);

    const FRotator SpawnRotation = SpawnTransform.Rotator();

    NewPlayer->SetPawn(SpawnedPawn);
    FinishRestartPlayer(NewPlayer, SpawnRotation);

    const APawn* PossessedPawn = NewPlayer->GetPawn();
    check(PossessedPawn == SpawnedPawn);

    const AController* PawnController = SpawnedPawn->GetController();
    check(PawnController == NewPlayer);

    if (PossessedPawn != SpawnedPawn || PawnController != NewPlayer)
    {
        return;
    }

    const uint32 NewLifeId = WormPlayerState->BeginNextLife();
    const uint32 InitialSimulationFrame
        = WormSimulationComponent->GetSimulationFrame();
    WormPawn->InitializeLife(NewLifeId, InitialSimulationFrame);
}

APawn* ASlitherGameMode::SpawnDefaultPawnAtTransform_Implementation(
    AController* NewPlayer,
    const FTransform& SpawnTransform)
{
    const bool HasServerAuthority = HasAuthority();
    check(HasServerAuthority);

    check(NewPlayer);

    UClass* PawnClass = GetDefaultPawnClassForController(NewPlayer);
    ASlitherWormPawn* SpawnedPawn = WormSpawnComponent->SpawnWorm(
        NewPlayer, PawnClass, SpawnTransform);

    return SpawnedPawn;
}
