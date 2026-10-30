
#include "SlitherPlayerController.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/AssertionMacros.h"

#include "SlitherArena.h"
#include "SlitherWormPawn.h"


ASlitherPlayerController::ASlitherPlayerController()
{
    bAutoManageActiveCameraTarget = false;
}

void ASlitherPlayerController::InitializeLocalPresentation()
{
    if (const ENetMode NetMode = GetNetMode();
        NetMode == NM_DedicatedServer)
    {
        return;
    }

    if (const bool ControllerIsLocal = IsLocalController();
        !ControllerIsLocal)
    {
        return;
    }

    if (const ACameraActor* CameraPointer = LocalCamera.Get();
        CameraPointer)
    {
        const bool CameraIsValid = IsValid(CameraPointer);
        check(CameraIsValid);

        return;
    }

    ACameraActor* CreatedCamera = CreateLocalCamera();
    LocalCamera = CreatedCamera;

    const FViewTargetTransitionParams TransitionParameters;
    SetViewTarget(CreatedCamera, TransitionParameters);
}

ACameraActor* ASlitherPlayerController::CreateLocalCamera()
{
    const ENetMode NetMode = GetNetMode();
    check(NetMode != NM_DedicatedServer);

    const bool ControllerIsLocal = IsLocalController();
    check(ControllerIsLocal);

    check(LocalCamera == nullptr);
    check(CameraPitch >= -90.0f && CameraPitch < 0.0f);
    check(CameraDistance > 0.0f);
    check(CameraFieldOfView > 0.0f && CameraFieldOfView < 180.0f);
    check(CameraFollowSpeed > 0.0f);

    UWorld* ThisWorld = GetWorld();
    check(ThisWorld);

    FVector TargetLocation = FVector::ZeroVector;

    if (APawn* CurrentPawn = GetPawn())
    {
        ASlitherWormPawn* WormPawn
            = Cast<ASlitherWormPawn>(CurrentPawn);
        check(WormPawn);

        TargetLocation = WormPawn->GetActorLocation();
        CameraHasTrackedPawn = true;
    }
    else
    {
        ASlitherArena* FoundArena = nullptr;

        for (TActorIterator<ASlitherArena> ArenaIterator(ThisWorld);
            ArenaIterator; ++ArenaIterator)
        {
            check(FoundArena == nullptr);

            FoundArena = *ArenaIterator;
            const bool ArenaIsValid = IsValid(FoundArena);
            check(ArenaIsValid);
        }

        check(FoundArena);

        TargetLocation = FoundArena->GetActorLocation();
        TargetLocation.Z = FoundArena->GetGameplayPlaneZ();
    }

    const FRotator CameraRotation(CameraPitch, CameraYaw, 0.0f);
    const FVector ForwardDirection = CameraRotation.Vector();
    const FVector CameraOffset = ForwardDirection * CameraDistance;
    const FVector CameraLocation = TargetLocation - CameraOffset;
    const FTransform CameraTransform(
        CameraRotation, CameraLocation, FVector::OneVector);

    FActorSpawnParameters SpawnParameters;
    SpawnParameters.Owner = this;
    SpawnParameters.SpawnCollisionHandlingOverride
        = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    UClass* CameraClass = ACameraActor::StaticClass();
    ACameraActor* CreatedCamera = ThisWorld->SpawnActor<ACameraActor>(
        CameraClass, CameraTransform, SpawnParameters);
    check(CreatedCamera);

    CreatedCamera->SetReplicates(false);
    CreatedCamera->SetReplicateMovement(false);

    UCameraComponent* CameraComponent
        = CreatedCamera->GetCameraComponent();
    check(CameraComponent);

    CameraComponent->SetProjectionMode(ECameraProjectionMode::Perspective);
    CameraComponent->SetFieldOfView(CameraFieldOfView);

    return CreatedCamera;
}

void ASlitherPlayerController::BeginPlay()
{
    Super::BeginPlay();

    InitializeLocalPresentation();
}

void ASlitherPlayerController::EndPlay(
    const EEndPlayReason::Type EndPlayReason)
{
    if (ACameraActor* CameraPointer = LocalCamera.Get())
    {
        const bool CameraWasDestroyed = CameraPointer->Destroy();
        check(CameraWasDestroyed);

        LocalCamera = nullptr;
    }

    Super::EndPlay(EndPlayReason);
}

void ASlitherPlayerController::ReceivedPlayer()
{
    Super::ReceivedPlayer();

    InitializeLocalPresentation();
}
