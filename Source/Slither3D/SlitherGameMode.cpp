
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

ASlitherGameMode::ASlitherGameMode()
{
    GameStateClass
        = ASlitherGameState::StaticClass();
    PlayerStateClass
        = ASlitherPlayerState::StaticClass();
    PlayerControllerClass
        = ASlitherPlayerController::StaticClass();
}

void ASlitherGameMode::InitializeArena()
{
    check(Arena == nullptr);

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

    Arena = FoundArena;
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
