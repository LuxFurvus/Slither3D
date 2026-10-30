
#include "SlitherPlayerController.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Logging/LogMacros.h"
#include "Math/UnrealMathUtility.h"
#include "Misc/AssertionMacros.h"

#include "Slither3D.h"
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

    ConfigureLocalInput();

    if (const ACameraActor* CameraPointer = LocalCamera.Get())
    {
        if (const bool CameraIsBeingDestroyed
                = CameraPointer->IsActorBeingDestroyed();
            !CameraIsBeingDestroyed)
        {
            return;
        }

        LocalCamera = nullptr;
    }

    CameraHasTrackedPawn = false;

    ACameraActor* CreatedCamera = CreateLocalCamera();

    if (CreatedCamera == nullptr)
    {
        return;
    }

    LocalCamera = CreatedCamera;

    const FViewTargetTransitionParams TransitionParameters;
    SetViewTarget(CreatedCamera, TransitionParameters);
}

ACameraActor* ASlitherPlayerController::CreateLocalCamera()
{
    const ENetMode NetMode = GetNetMode();

    if (NetMode == NM_DedicatedServer)
    {
        return nullptr;
    }

    const bool ControllerIsLocal = IsLocalController();

    if (!ControllerIsLocal)
    {
        return nullptr;
    }

    check(LocalCamera == nullptr);
    check(CameraPitch >= -90.0f && CameraPitch < 0.0f);
    check(CameraDistance > 0.0f);
    check(CameraFieldOfView > 0.0f && CameraFieldOfView < 180.0f);
    check(CameraFollowSpeed > 0.0f);

    UWorld* ThisWorld = GetWorld();

    if (ThisWorld == nullptr)
    {
        UE_LOG(SlitherLog, Error, TEXT("Cannot create local camera without a world."));
        return nullptr;
    }

    FVector TargetLocation = FVector::ZeroVector;

    APawn* CurrentPawn = GetPawn();

    if (ASlitherWormPawn* WormPawn = Cast<ASlitherWormPawn>(CurrentPawn))
    {
        if (const bool PawnIsBeingDestroyed
                = WormPawn->IsActorBeingDestroyed();
            !PawnIsBeingDestroyed)
        {
            TargetLocation = WormPawn->GetVisualHeadLocation();
            CameraHasTrackedPawn = true;
        }
    }

    if (!CameraHasTrackedPawn)
    {
        ASlitherArena* FoundArena = nullptr;
        int32 ArenaCount = 0;

        for (TActorIterator<ASlitherArena> ArenaIterator(ThisWorld);
            ArenaIterator; ++ArenaIterator)
        {
            ASlitherArena* CandidateArena = *ArenaIterator;

            if (CandidateArena == nullptr)
            {
                continue;
            }

            if (const bool ArenaIsBeingDestroyed
                = CandidateArena->IsActorBeingDestroyed())
            {
                continue;
            }

            FoundArena = CandidateArena;
            ++ArenaCount;
        }

        if (ArenaCount == 1)
        {
            TargetLocation = FoundArena->GetActorLocation();
            TargetLocation.Z = FoundArena->GetGameplayPlaneZ();
        }
        else
        {
            UE_LOG(SlitherLog, Warning,
                TEXT("Expected one arena for local camera, found %d; using world origin."),
                ArenaCount);
        }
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
    if (CreatedCamera == nullptr)
    {
        UE_LOG(SlitherLog, Error, TEXT("Failed to spawn local camera."));
        return nullptr;
    }

    CreatedCamera->SetReplicates(false);
    CreatedCamera->SetReplicateMovement(false);

    UCameraComponent* CameraComponent
        = CreatedCamera->GetCameraComponent();
    if (CameraComponent == nullptr)
    {
        UE_LOG(SlitherLog, Error, TEXT("Local camera has no camera component."));
        CreatedCamera->Destroy();
        return nullptr;
    }

    CameraComponent->SetProjectionMode(ECameraProjectionMode::Perspective);
    CameraComponent->SetFieldOfView(CameraFieldOfView);

    return CreatedCamera;
}

void ASlitherPlayerController::ConfigureLocalInput()
{
    SetShowMouseCursor(true);

    FInputModeGameAndUI InputMode;
    InputMode.SetHideCursorDuringCapture(false);
    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

    SetInputMode(InputMode);
}

void ASlitherPlayerController::UpdateLocalCamera(
    const float DeltaSeconds)
{
    if (const ENetMode NetMode = GetNetMode();
        NetMode == NM_DedicatedServer)
    {
        return;
    }

    const bool ControllerIsLocal = IsLocalController();

    if (!ControllerIsLocal)
    {
        return;
    }

    ACameraActor* CameraPointer = LocalCamera.Get();

    if (CameraPointer == nullptr)
    {
        return;
    }

    const bool CameraIsBeingDestroyed = CameraPointer->IsActorBeingDestroyed();

    if (CameraIsBeingDestroyed)
    {
        return;
    }

    AActor* CurrentViewTarget = GetViewTarget();

    if (CurrentViewTarget != CameraPointer)
    {
        const FViewTargetTransitionParams TransitionParameters;
        SetViewTarget(CameraPointer, TransitionParameters);
    }

    APawn* CurrentPawn = GetPawn();
    ASlitherWormPawn* WormPawn = Cast<ASlitherWormPawn>(CurrentPawn);

    if (WormPawn == nullptr)
    {
        return;
    }

    const bool PawnIsBeingDestroyed = WormPawn->IsActorBeingDestroyed();

    if (PawnIsBeingDestroyed)
    {
        return;
    }

    const FVector VisualHeadLocation = WormPawn->GetVisualHeadLocation();
    const FRotator CameraRotation(CameraPitch, CameraYaw, 0.0f);
    const FVector ForwardDirection = CameraRotation.Vector();
    const FVector CameraOffset = ForwardDirection * CameraDistance;
    const FVector DesiredCameraLocation = VisualHeadLocation - CameraOffset;

    FVector CameraLocation = DesiredCameraLocation;

    if (CameraHasTrackedPawn)
    {
        const FVector CurrentCameraLocation = CameraPointer->GetActorLocation();
        CameraLocation = FMath::VInterpTo(
            CurrentCameraLocation,
            DesiredCameraLocation,
            DeltaSeconds,
            CameraFollowSpeed);
    }

    CameraPointer->SetActorLocation(
        CameraLocation,
        false,
        nullptr,
        ETeleportType::None);
    CameraPointer->SetActorRotation(CameraRotation, ETeleportType::None);

    CameraHasTrackedPawn = true;
}

void ASlitherPlayerController::BeginPlay()
{
    Super::BeginPlay();

    InitializeLocalPresentation();
}

void ASlitherPlayerController::EndPlay(
    const EEndPlayReason::Type EndPlayReason)
{
    ACameraActor* CameraPointer = LocalCamera.Get();
    LocalCamera = nullptr;
    CameraHasTrackedPawn = false;

    if (CameraPointer)
    {
        if (const bool CameraIsBeingDestroyed
                = CameraPointer->IsActorBeingDestroyed();
            !CameraIsBeingDestroyed)
        {
            CameraPointer->Destroy();
        }
    }

    Super::EndPlay(EndPlayReason);
}

void ASlitherPlayerController::ReceivedPlayer()
{
    Super::ReceivedPlayer();

    InitializeLocalPresentation();
}

void ASlitherPlayerController::UpdateCameraManager(float DeltaSeconds)
{
    UpdateLocalCamera(DeltaSeconds);

    Super::UpdateCameraManager(DeltaSeconds);
}
