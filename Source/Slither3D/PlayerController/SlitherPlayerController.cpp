
#include "SlitherPlayerController.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Logging/LogMacros.h"
#include "Math/UnrealMathUtility.h"
#include "Misc/AssertionMacros.h"

#include "Slither3D/Slither3D.h"
#include "Slither3D/SlitherArena.h"
#include "Slither3D/SlitherWormPawn.h"
#include "SlitherPlayerInputComponent.h"
#include "SlitherPlayerServerComponent.h"


ASlitherPlayerController::ASlitherPlayerController()
{
    bAutoManageActiveCameraTarget = false;

    PlayerInputComponent
        = CreateDefaultSubobject<USlitherPlayerInputComponent>(
            TEXT("PlayerInputComponent"));

    PlayerServerComponent
        = CreateDefaultSubobject<USlitherPlayerServerComponent>(
            TEXT("PlayerServerComponent"));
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

    PlayerInputComponent->ConfigureLocalInput();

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
    if (const ENetMode NetMode
            = GetNetMode();
        NetMode == NM_DedicatedServer)
    {
        return nullptr;
    }

    if (const bool ControllerIsLocal
            = IsLocalController();
        !ControllerIsLocal)
    {
        return nullptr;
    }

    check(LocalCamera == nullptr);
    check(CameraPitch >= -90.0f && CameraPitch < 0.0f);
    check(CameraDistance > 0.0f);
    check(CameraFieldOfView > 0.0f && CameraFieldOfView < 180.0f);
    check(CameraFollowSpeed > 0.0f);

    UWorld* ThisWorld = GetWorld();
    check(ThisWorld);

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
            TargetLocation.Z = FoundArena->GetWormHeadPlaneZ();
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

void ASlitherPlayerController::UpdateLocalCamera(
    const float DeltaSeconds)
{
    if (const ENetMode NetMode = GetNetMode();
        NetMode == NM_DedicatedServer)
    {
        return;
    }

    if (const bool bIsControllerLocal
            = IsLocalController();
        !bIsControllerLocal)
    {
        return;
    }

    ACameraActor* CameraPointer = LocalCamera.Get();

    if (CameraPointer == nullptr)
    {
        return;
    }

    if (const bool bIsCameraBeingDestroyed
        = CameraPointer->IsActorBeingDestroyed())
    {
        return;
    }

    if (const AActor* CurrentViewTarget = GetViewTarget();
        CurrentViewTarget != CameraPointer)
    {
        const FViewTargetTransitionParams TransitionParameters;
        SetViewTarget(CameraPointer, TransitionParameters);
    }

    APawn* CurrentPawn = GetPawn();
    const ASlitherWormPawn* WormPawn = Cast<ASlitherWormPawn>(CurrentPawn);

    if (WormPawn == nullptr)
    {
        return;
    }

    if (const bool bIsPawnBeingDestroyed
        = WormPawn->IsActorBeingDestroyed())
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

void ASlitherPlayerController::PlayerTick(const float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);

    PlayerInputComponent->UpdateLocalInput(DeltaSeconds, PlayerServerComponent);
}

void ASlitherPlayerController::ReceivedPlayer()
{
    Super::ReceivedPlayer();

    InitializeLocalPresentation();
}

void ASlitherPlayerController::UpdateCameraManager(const float DeltaSeconds)
{
    if (const bool ControllerIsLocal = IsLocalController())
    {
        APawn* CurrentPawn = GetPawn();

        if (ASlitherWormPawn* WormPawn
            = Cast<ASlitherWormPawn>(CurrentPawn))
        {
            WormPawn->UpdateVisualState();
        }
    }

    UpdateLocalCamera(DeltaSeconds);

    Super::UpdateCameraManager(DeltaSeconds);
}
