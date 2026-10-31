
#include "SlitherGameMode.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Logging/LogMacros.h"
#include "Misc/AssertionMacros.h"

#include "SlitherFoodManagerComponent.h"
#include "SlitherWormSimulationComponent.h"
#include "SlitherWormCollisionComponent.h"
#include "SlitherWormSpawnComponent.h"
#include "Slither3D/SlitherArena.h"
#include "Slither3D/SlitherGameState.h"
#include "Slither3D/SlitherPlayerState.h"
#include "Slither3D/WormPawn/SlitherWormPawn.h"
#include "Slither3D/PlayerController/SlitherPlayerController.h"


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

    FoodManagerComponent = CreateDefaultSubobject<USlitherFoodManagerComponent>(
        TEXT("FoodManagerComponent"));

    WormCollisionComponent = CreateDefaultSubobject<USlitherWormCollisionComponent>(
        TEXT("WormCollisionComponent"));
}

ASlitherArena* ASlitherGameMode::GetSingletonArena() const
{
    const UWorld* ThisWorld = GetWorld();
    check(ThisWorld);

    UClass* ArenaClass = ASlitherArena::StaticClass();
    TArray<AActor*> FoundActors;

    UGameplayStatics::GetAllActorsOfClass(
        ThisWorld, ArenaClass, FoundActors);

    const int32 ArenaCount = FoundActors.Num();
    checkf(ArenaCount == 1,
        TEXT("There must be only one arena actor in this world!"));

    AActor* FoundActor
        = FoundActors[0];

    ASlitherArena* FoundArena
        = Cast<ASlitherArena>(FoundActor);

    check(FoundArena);

    return FoundArena;
}

void ASlitherGameMode::CheckArenaRotationAndScale(
    const AActor* InArenaActor)
{
    constexpr double TransformTolerance = 0.0001;

    const FQuat ArenaRotation = InArenaActor->GetActorQuat();
    const bool RotationIsIdentity
        = ArenaRotation.Equals(FQuat::Identity, TransformTolerance);

    const FVector ArenaScale = InArenaActor->GetActorScale3D();
    const bool ScaleIsUnit
        = ArenaScale.Equals(FVector::OneVector, TransformTolerance);

    const bool bAreRotationAndScaleCorrect
        = RotationIsIdentity
        && ScaleIsUnit;

    checkf(bAreRotationAndScaleCorrect,
        TEXT("Arena must have identity rotation and unit scale."));
}

void ASlitherGameMode::InitializeArena()
{
    const bool HasServerAuthority
        = HasAuthority();
    check(HasServerAuthority);

    if (ArenaInitializationAttempted)
    {
        return;
    }

    check(ArenaActor == nullptr);
    ArenaInitializationAttempted = true;

    ASlitherArena* FoundArena
        = GetSingletonArena();

    CheckArenaRotationAndScale(FoundArena);

    ArenaActor = FoundArena;
}

void ASlitherGameMode::StartPlay()
{
    InitializeArena();

    check(ArenaActor);

    Super::StartPlay();

    AActor::SetActorTickEnabled(true);
}

void ASlitherGameMode::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (const bool HasServerAuthority = HasAuthority();
        !HasServerAuthority || !ArenaActor || DeltaSeconds <= 0.0f)
    {
        return;
    }

    if (const bool ArenaIsBeingDestroyed
        = ArenaActor->IsActorBeingDestroyed())
    {
        SetActorTickEnabled(false);
        return;
    }

    const TArray<TWeakObjectPtr<ASlitherWormPawn>>& WormPawns
        = WormSpawnComponent->GetSpawnSlotPawns();
    WormSimulationComponent->UpdateSimulation(
        DeltaSeconds, ArenaActor, WormPawns, FoodManagerComponent,
        WormCollisionComponent, WormSpawnComponent);
}

TOptional<TPair<FTransform, int32>> ASlitherGameMode::TryGetSpawnTransform()
{
    if (!ArenaActor)
    {
        InitializeArena();
    }
    check(ArenaActor);

    const TOptional<TPair<FTransform, int32>> OptionalSpawnResult
        = WormSpawnComponent->TryGetSpawnTransform(ArenaActor);

    return OptionalSpawnResult;
}

void ASlitherGameMode::RestartPlayer(AController* NewPlayer)
{
    check(NewPlayer);

    const bool HasServerAuthority = HasAuthority();
    check(HasServerAuthority);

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

    const bool SpawnPositionIsAvailable
        = OptionalSpawnResult.IsSet();

    checkf(SpawnPositionIsAvailable,
        TEXT("No free worm spawn position; player remains without a Pawn."));

    const auto& [SpawnTransform, SpawnSlotIndex]
        = OptionalSpawnResult.GetValue();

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
    const bool HasServerAuthority
        = HasAuthority();
    check(HasServerAuthority);

    check(NewPlayer);

    UClass* PawnClass
        = GetDefaultPawnClassForController(NewPlayer);

    ASlitherWormPawn* SpawnedPawn = WormSpawnComponent->SpawnWorm(
        NewPlayer, PawnClass, SpawnTransform);

    return SpawnedPawn;
}
