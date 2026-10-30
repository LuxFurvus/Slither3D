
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

    const UWorld* World = GetWorld();
    const bool WorldIsValid = IsValid(World);
    check(WorldIsValid);

    UClass* ArenaClass = ASlitherArena::StaticClass();
    TArray<AActor*> FoundActors;

    UGameplayStatics::GetAllActorsOfClass(World, ArenaClass, FoundActors);

    const int32 ArenaCount = FoundActors.Num();
    check(ArenaCount == 1);

    AActor* FoundActor = FoundActors[0];
    ASlitherArena* FoundArena = Cast<ASlitherArena>(FoundActor);
    const bool ArenaIsValid = IsValid(FoundArena);
    check(ArenaIsValid);

    constexpr double TransformTolerance = 0.0001;

    const FVector ArenaLocation = FoundArena->GetActorLocation();
    const bool LocationXIsFinite = FMath::IsFinite(ArenaLocation.X);
    const bool LocationYIsFinite = FMath::IsFinite(ArenaLocation.Y);
    const bool LocationZIsFinite = FMath::IsFinite(ArenaLocation.Z);

    check(LocationXIsFinite);
    check(LocationYIsFinite);
    check(LocationZIsFinite);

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
    ASlitherArena* ArenaPointer = Arena.Get();
    const bool ArenaIsValid = IsValid(ArenaPointer);
    check(ArenaIsValid);

    return ArenaPointer;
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
