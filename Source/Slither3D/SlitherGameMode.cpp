
#include "SlitherGameMode.h"

#include "Logging/LogMacros.h"
#include "GameFramework/PlayerController.h"

#include "Slither3D.h"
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
