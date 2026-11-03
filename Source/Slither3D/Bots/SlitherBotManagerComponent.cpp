#include "SlitherBotManagerComponent.h"

#include "Engine/World.h"
#include "GameFramework/GameSession.h"
#include "SlitherBotController.h"
#include "Slither3D/GameMode/SlitherGameMode.h"
#include "Slither3D/PlayerState/SlitherPlayerState.h"
#include "Slither3D/Settings/SlitherGameSettingsTypes.h"
#include "Slither3D/SlitherGameState.h"


USlitherBotManagerComponent::USlitherBotManagerComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    PrimaryComponentTick.bStartWithTickEnabled = false;
}

ASlitherBotController* USlitherBotManagerComponent::CreateBot(
    ASlitherGameMode* GameMode, const int32 BotIndex)
{
    UWorld* ThisWorld = GetWorld();
    AGameSession* Session = GameMode->GameSession;

    if (!ThisWorld || !Session)
    {
        return nullptr;
    }

    FActorSpawnParameters Parameters;
    Parameters.Owner = GameMode;
    Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    UClass* ControllerClass = ASlitherBotController::StaticClass();
    ASlitherBotController* Bot = ThisWorld->SpawnActor<ASlitherBotController>(
        ControllerClass, FTransform::Identity, Parameters);

    if (!Bot)
    {
        return nullptr;
    }

    ASlitherPlayerState* BotState = Bot->GetPlayerState<ASlitherPlayerState>();

    if (!BotState)
    {
        DestroyBot(GameMode, Bot);
        return nullptr;
    }

    const int32 PlayerId = Session->GetNextPlayerID();
    const FString BotName = FString::Printf(TEXT("Bot %d"), BotIndex + 1);
    BotState->SetPlayerId(PlayerId);
    BotState->SetPlayerName(BotName);
    BotState->SetIsABot(true);
    BotState->ForceNetUpdate();
    return Bot;
}

void USlitherBotManagerComponent::DestroyBot(
    ASlitherGameMode* GameMode, ASlitherBotController* Bot)
{
    if (!Bot)
    {
        return;
    }

    if (GameMode)
    {
        GameMode->UnregisterController(Bot);
    }

    APawn* ControlledPawn = Bot->GetPawn();
    ASlitherPlayerState* BotState = Bot->GetPlayerState<ASlitherPlayerState>();
    Bot->UnPossess();

    if (ControlledPawn)
    {
        const bool PawnBeingDestroyed = ControlledPawn->IsActorBeingDestroyed();

        if (!PawnBeingDestroyed)
        {
            ControlledPawn->Destroy();
        }
    }

    const bool ControllerBeingDestroyed = Bot->IsActorBeingDestroyed();

    if (!ControllerBeingDestroyed)
    {
        Bot->Destroy();
    }

    if (BotState)
    {
        const bool StateBeingDestroyed = BotState->IsActorBeingDestroyed();

        if (!StateBeingDestroyed)
        {
            BotState->Destroy();
        }
    }
}

bool USlitherBotManagerComponent::IsRegisteredBot(
    const AController* Controller) const
{
    if (!Controller || EndingPlay)
    {
        return false;
    }

    for (const TObjectPtr<ASlitherBotController>& BotReference : Bots)
    {
        const ASlitherBotController* Bot = BotReference.Get();

        if (Bot == Controller)
        {
            return true;
        }
    }

    return false;
}

void USlitherBotManagerComponent::UpdateBots(
    ASlitherGameMode* GameMode, const double ServerTime)
{
    if (!GameMode || EndingPlay || ServerTime < 0.0 || FSlitherSettingsBots::BotCount <= 0)
    {
        return;
    }

    const bool Authority = GameMode->HasAuthority();
    const AActor* OwnerActor = GetOwner();
    const UWorld* ThisWorld = GetWorld();

    if (!Authority || OwnerActor != GameMode || !ThisWorld)
    {
        return;
    }

    const ASlitherGameState* GameState = ThisWorld->GetGameState<ASlitherGameState>();

    if (!GameState)
    {
        return;
    }

    const bool WorldReady = GameState->IsWorldReady();

    if (!WorldReady)
    {
        return;
    }

    const int32 SlotCount = Bots.Num();

    if (SlotCount == 0)
    {
        Bots.SetNum(FSlitherSettingsBots::BotCount);
    }

    const bool CanCreate = ServerTime >= NextCreationAttemptTime;

    if (CanCreate)
    {
        NextCreationAttemptTime = ServerTime + FSlitherSettingsRespawn::SpawnRetryInterval;
    }

    for (int32 BotIndex = 0; BotIndex < FSlitherSettingsBots::BotCount; ++BotIndex)
    {
        ASlitherBotController* Bot = Bots[BotIndex].Get();

        if (Bot)
        {
            const bool BeingDestroyed = Bot->IsActorBeingDestroyed();

            if (BeingDestroyed)
            {
                DestroyBot(GameMode, Bot);
                Bots[BotIndex] = nullptr;
                Bot = nullptr;
            }
        }

        if (!Bot && CanCreate)
        {
            Bot = CreateBot(GameMode, BotIndex);
            Bots[BotIndex] = Bot;
        }

        if (!Bot)
        {
            continue;
        }

        const APawn* ExistingPawn = Bot->GetPawn();
        const ASlitherPlayerState* BotState = Bot->GetPlayerState<ASlitherPlayerState>();

        if (ExistingPawn || !BotState)
        {
            continue;
        }

        const bool Waiting = BotState->IsWaitingForSpawn();

        if (Waiting)
        {
            continue;
        }

        const FSlitherPlayerLifeData& Life = BotState->GetLifeData();
        const bool FirstSpawn = Life.State == ESlitherLifeState::ReadyToStart;
        const bool RespawnReady = Life.State == ESlitherLifeState::Dead
            && Life.DeathServerTime >= 0.0
            && ServerTime >= Life.RespawnAvailableServerTime;

        if (FirstSpawn || RespawnReady)
        {
            GameMode->TryRequestStartGame(Bot, Life.LifeId);
        }
    }
}

void USlitherBotManagerComponent::ShutdownBots(
    ASlitherGameMode* GameMode)
{
    EndingPlay = true;

    for (const TObjectPtr<ASlitherBotController>& BotReference : Bots)
    {
        ASlitherBotController* Bot = BotReference.Get();
        DestroyBot(GameMode, Bot);
    }

    Bots.Reset();
}

void USlitherBotManagerComponent::EndPlay(
    const EEndPlayReason::Type EndPlayReason)
{
    AActor* OwnerActor = GetOwner();
    ASlitherGameMode* GameMode = Cast<ASlitherGameMode>(OwnerActor);
    ShutdownBots(GameMode);
    Super::EndPlay(EndPlayReason);
}
