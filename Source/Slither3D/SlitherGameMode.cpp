
#include "SlitherGameMode.h"

#include "Logging/LogMacros.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AssertionMacros.h"

#include "Slither3D.h"
#include "SlitherArena.h"
#include "SlitherGameState.h"
#include "SlitherPlayerController.h"
#include "SlitherPlayerState.h"
#include "SlitherWormPawn.h"
#include "Settings/SlitherGameSettingsTypes.h"


ASlitherGameMode::ASlitherGameMode()
{
    GameStateClass
        = ASlitherGameState::StaticClass();
    PlayerStateClass
        = ASlitherPlayerState::StaticClass();
    PlayerControllerClass
        = ASlitherPlayerController::StaticClass();
    DefaultPawnClass
        = ASlitherWormPawn::StaticClass();

    FixedSpawnOffsets.Emplace(-500.0, -500.0);
    FixedSpawnOffsets.Emplace(0.0, -500.0);
    FixedSpawnOffsets.Emplace(500.0, -500.0);
    FixedSpawnOffsets.Emplace(-500.0, 0.0);
    FixedSpawnOffsets.Emplace(500.0, 0.0);
    FixedSpawnOffsets.Emplace(-500.0, 500.0);
    FixedSpawnOffsets.Emplace(0.0, 500.0);
    FixedSpawnOffsets.Emplace(500.0, 500.0);

    const int32 SpawnOffsetCount = FixedSpawnOffsets.Num();
    check(SpawnOffsetCount == SpawnSlotCount);

    SpawnSlotPawns.SetNum(SpawnSlotCount);
}

ASlitherArena* ASlitherGameMode::InitializeArena()
{
    const bool HasServerAuthority = HasAuthority();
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
    check(ArenaCount == 1);

    AActor* FoundActor = FoundActors[0];
    ASlitherArena* FoundArena = Cast<ASlitherArena>(FoundActor);
    check(FoundArena);

    constexpr double TransformTolerance = 0.0001;

    const FQuat ArenaRotation = FoundArena->GetActorQuat();
    const bool RotationIsIdentity
        = ArenaRotation.Equals(FQuat::Identity, TransformTolerance);
    check(RotationIsIdentity);

    const FVector ArenaScale = FoundArena->GetActorScale3D();
    const bool ScaleIsUnit
        = ArenaScale.Equals(FVector::OneVector, TransformTolerance);
    check(ScaleIsUnit);

    Arena = FoundArena;

    return FoundArena;
}

void ASlitherGameMode::StartPlay()
{
    const ASlitherArena* ArenaPointer
        = InitializeArena();
    check(ArenaPointer);

    Super::StartPlay();
}

ASlitherArena* ASlitherGameMode::GetArena() const
{
    ASlitherArena* ArenaPointer
        = Arena.Get();
    check(ArenaPointer);

    return ArenaPointer;
}

TOptional<TPair<FTransform, int32>> ASlitherGameMode::TryGetSpawnTransform()
{
    const int32 SpawnOffsetCount = FixedSpawnOffsets.Num();
    check(SpawnOffsetCount == SpawnSlotCount);

    const int32 SpawnPawnCount = SpawnSlotPawns.Num();
    check(SpawnPawnCount == SpawnSlotCount);

    ASlitherArena* ArenaPointer = InitializeArena();

    const FVector ArenaLocation = ArenaPointer->GetActorLocation();
    const double GameplayPlaneZ = ArenaPointer->GetGameplayPlaneZ();

    constexpr double HeadRadius = FSlitherSettingsBody::HeadRadius;
    check(HeadRadius > 0.0);

    constexpr double MinimumHeadSeparation = HeadRadius * 2.0;
    constexpr double MinimumSeparationSquared
        = MinimumHeadSeparation * MinimumHeadSeparation;

    UWorld* ThisWorld = GetWorld();
    check(ThisWorld);
    
    TArray<ASlitherWormPawn*> ExistingWormPawns;

    for (TActorIterator<ASlitherWormPawn> PawnIterator(ThisWorld);
        PawnIterator; ++PawnIterator)
    {
        if (ASlitherWormPawn* WormPawn = *PawnIterator)
        {
            ExistingWormPawns.Emplace(WormPawn);
        }
    }

    for (int32 SpawnSlotIndex = 0;
        SpawnSlotIndex < SpawnSlotCount; ++SpawnSlotIndex)
    {
        const ASlitherWormPawn* SlotPawn
            = SpawnSlotPawns[SpawnSlotIndex].Get();

        if (SlotPawn)
        {
            continue;
        }

        const FVector2D SpawnOffset = FixedSpawnOffsets[SpawnSlotIndex];
        const FVector2D SpawnCenter(
            ArenaLocation.X + SpawnOffset.X,
            ArenaLocation.Y + SpawnOffset.Y);

        const bool CanPlaceHead
            = ArenaPointer->CanPlaceCircle(SpawnCenter, HeadRadius);
        check(CanPlaceHead);

        bool SpawnPositionIsFree = true;

        for (ASlitherWormPawn* WormPawn : ExistingWormPawns)
        {
            const FVector HeadLocation = WormPawn->GetActorLocation();

            const FVector2D HeadCenter(HeadLocation.X, HeadLocation.Y);
            const FVector2D HeadDelta = SpawnCenter - HeadCenter;

            if (const double SeparationSquared = HeadDelta.SizeSquared();
                SeparationSquared <= MinimumSeparationSquared)
            {
                SpawnPositionIsFree = false;
                break;
            }
        }

        if (!SpawnPositionIsFree)
        {
            continue;
        }

        const FVector SpawnLocation(
            SpawnCenter.X, SpawnCenter.Y, GameplayPlaneZ);
        const FTransform SpawnTransform(
            FRotator::ZeroRotator, SpawnLocation, FVector::OneVector);
        const TPair<FTransform, int32> SpawnResult(
            SpawnTransform, SpawnSlotIndex);
        const TOptional<TPair<FTransform, int32>> OptionalSpawnResult(
            SpawnResult);

        return OptionalSpawnResult;
    }

    return {};
}

void ASlitherGameMode::RestartPlayer(AController* NewPlayer)
{
    const bool HasServerAuthority = HasAuthority();
    check(HasServerAuthority);

    check(NewPlayer);

    const bool ControllerIsPlayer = NewPlayer->IsPlayerController();
    check(ControllerIsPlayer);

    if (const APawn* ExistingPawn
        = NewPlayer->GetPawn())
    {
        return;
    }

    const TOptional<TPair<FTransform, int32>> OptionalSpawnResult
        = TryGetSpawnTransform();
    const bool SpawnPositionIsAvailable = OptionalSpawnResult.IsSet();

    if (!SpawnPositionIsAvailable)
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

    SpawnSlotPawns[SpawnSlotIndex] = WormPawn;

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
    WormPawn->InitializeLife(NewLifeId);
}

APawn* ASlitherGameMode::SpawnDefaultPawnAtTransform_Implementation(
    AController* NewPlayer,
    const FTransform& SpawnTransform)
{
    const bool HasServerAuthority = HasAuthority();
    check(HasServerAuthority);

    check(NewPlayer);

    UWorld* ThisWorld = GetWorld();
    check(ThisWorld);

    UClass* PawnClass = GetDefaultPawnClassForController(NewPlayer);
    check(PawnClass);

    UClass* WormPawnClass = ASlitherWormPawn::StaticClass();
    const bool PawnClassIsWorm = PawnClass->IsChildOf(WormPawnClass);
    check(PawnClassIsWorm);

    FActorSpawnParameters SpawnParameters;
    SpawnParameters.Owner = NewPlayer;
    SpawnParameters.SpawnCollisionHandlingOverride
        = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    ASlitherWormPawn* SpawnedPawn = ThisWorld->SpawnActor<ASlitherWormPawn>(
        PawnClass, SpawnTransform, SpawnParameters);
    check(SpawnedPawn);

    return SpawnedPawn;
}

void ASlitherGameMode::PostLogin(
    APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);

    const FString PlayerName
        = GetNameSafe(NewPlayer);
    const TCHAR* PlayerNameText
        = *PlayerName;

    UE_LOG(SlitherLog, Log,
        TEXT("Player joined: %s"), PlayerNameText);
}

void ASlitherGameMode::Logout(
    AController* Exiting)
{
    const FString PlayerName
        = GetNameSafe(Exiting);
    const TCHAR* PlayerNameText
        = *PlayerName;

    UE_LOG(SlitherLog, Log,
        TEXT("Player left: %s"), PlayerNameText);

    Super::Logout(Exiting);
}
