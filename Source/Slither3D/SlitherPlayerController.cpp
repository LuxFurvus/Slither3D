
#include "SlitherPlayerController.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "UnrealClient.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"
#include "Logging/LogMacros.h"
#include "Math/UnrealMathUtility.h"
#include "Misc/AssertionMacros.h"

#include "Slither3D.h"
#include "SlitherArena.h"
#include "SlitherWormPawn.h"
#include "Settings/SlitherGameSettingsTypes.h"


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

bool ASlitherPlayerController::HasLocalInputFocus() const
{
    const ULocalPlayer* LocalPlayer = GetLocalPlayer();

    if (!LocalPlayer)
    {
        return false;
    }

    const UGameViewportClient* ViewportClient = LocalPlayer->ViewportClient;

    if (!ViewportClient || !ViewportClient->Viewport)
    {
        return false;
    }

    FViewport* Viewport = ViewportClient->Viewport;
    const bool ViewportHasFocus = Viewport->HasFocus();
    const bool WindowIsForeground = Viewport->IsForegroundWindow();

    return ViewportHasFocus && WindowIsForeground;
}

void ASlitherPlayerController::ResetLocalInput()
{
    InputPawn.Reset();
    InputLifeId = 0;
    InputSequence = 0;
    InputSendAccumulator = 0.0;
    LastAimDirection = FVector::ForwardVector;
    BoostRequiresRelease = true;
    LocalWantsBoost = false;
}

ASlitherArena* ASlitherPlayerController::FindInputArena()
{
    if (ASlitherArena* ArenaPointer
        = InputArena.Get())
    {
        return ArenaPointer;
    }

    const UWorld* ThisWorld = GetWorld();

    if (!ThisWorld)
    {
        return nullptr;
    }

    ASlitherArena* FoundArena = nullptr;
    int32 ArenaCount = 0;

    for (TActorIterator<ASlitherArena> ArenaIterator(ThisWorld);
        ArenaIterator; ++ArenaIterator)
    {
        ASlitherArena* CandidateArena = *ArenaIterator;

        if (!CandidateArena)
        {
            continue;
        }

        const bool ArenaIsBeingDestroyed
            = CandidateArena->IsActorBeingDestroyed();

        if (ArenaIsBeingDestroyed)
        {
            continue;
        }

        FoundArena = CandidateArena;
        ++ArenaCount;
    }

    if (ArenaCount != 1)
    {
        return nullptr;
    }

    InputArena = FoundArena;

    return FoundArena;
}

void ASlitherPlayerController::UpdateLocalAim(
    const ASlitherWormPawn* WormPawn)
{
    const ASlitherArena* ArenaPointer
        = FindInputArena();

    if (!ArenaPointer)
    {
        return;
    }

    FVector RayOrigin;
    FVector RayDirection;
    const bool RayWasDeprojected
        = DeprojectMousePositionToWorld(RayOrigin, RayDirection);

    if (!RayWasDeprojected)
    {
        return;
    }

    const FPlane GameplayPlane = ArenaPointer->GetWormMovementPlane();
    const FVector PlaneNormal = GameplayPlane.GetNormal();
    const double RayDotNormal = FVector::DotProduct(RayDirection, PlaneNormal);

    if (const double AbsoluteRayDotNormal
            = FMath::Abs(RayDotNormal);
        AbsoluteRayDotNormal <= RayParallelTolerance)
    {
        return;
    }

    const double OriginPlaneDistance = GameplayPlane.PlaneDot(RayOrigin);
    const double RayDistance = -OriginPlaneDistance / RayDotNormal;

    if (RayDistance < 0.0)
    {
        return;
    }

    const FVector RayOffset = RayDirection * RayDistance;
    const FVector Intersection = RayOrigin + RayOffset;
    const FVector HeadLocation = WormPawn->GetVisualHeadLocation();
    FVector AimDirection = Intersection - HeadLocation;
    AimDirection.Z = 0.0;

    constexpr double AimDeadZoneSquared
        = FSlitherSettingsMovement::AimDeadZone
        * FSlitherSettingsMovement::AimDeadZone;

    if (const double DirectionLengthSquared
            = AimDirection.SizeSquared();
        DirectionLengthSquared < AimDeadZoneSquared)
    {
        return;
    }

    if (const bool bIsDirectionNormalized
            = AimDirection.Normalize();
        !bIsDirectionNormalized)
    {
        return;
    }

    FVector NormalizedDirection;
    const bool DirectionIsAcceptable
        = TryNormalizeAimDirection(AimDirection, NormalizedDirection);

    if (DirectionIsAcceptable)
    {
        LastAimDirection = NormalizedDirection;
    }
}

void ASlitherPlayerController::UpdateLocalInput(
    const float DeltaSeconds)
{
    if (const bool bIsControllerLocal
            = IsLocalController();
        !bIsControllerLocal)
    {
        return;
    }

    APawn* CurrentPawn = GetPawn();
    ASlitherWormPawn* WormPawn = Cast<ASlitherWormPawn>(CurrentPawn);

    if (!WormPawn)
    {
        ResetLocalInput();
        return;
    }

    const bool PawnIsBeingDestroyed = WormPawn->IsActorBeingDestroyed();
    const uint32 CurrentLifeId = WormPawn->GetLifeId();

    if (PawnIsBeingDestroyed || CurrentLifeId == 0)
    {
        ResetLocalInput();
        return;
    }

    const ASlitherWormPawn* PreviousPawn = InputPawn.Get();

    if (PreviousPawn != WormPawn || InputLifeId != CurrentLifeId)
    {
        ResetLocalInput();
        InputPawn = WormPawn;
        InputLifeId = CurrentLifeId;
        LastAimDirection = WormPawn->GetActorForwardVector();
        LastAimDirection.Z = 0.0;
        const bool DirectionWasNormalized = LastAimDirection.Normalize();

        if (!DirectionWasNormalized)
        {
            LastAimDirection = FVector::ForwardVector;
        }

        InputSendAccumulator = FSlitherSettingsNetwork::InputSendInterval;
    }
    else
    {
        if (DeltaSeconds > 0.0f)
        {
            InputSendAccumulator += DeltaSeconds;
        }
    }

    const bool InputHasFocus = HasLocalInputFocus();
    const bool MouseIsDown = IsInputKeyDown(EKeys::LeftMouseButton);

    if (!InputHasFocus)
    {
        BoostRequiresRelease = true;
        LocalWantsBoost = false;
    }
    else
    {
        if (!MouseIsDown)
        {
            BoostRequiresRelease = false;
        }

        LocalWantsBoost = MouseIsDown && !BoostRequiresRelease;
        UpdateLocalAim(WormPawn);
    }

    constexpr double SendInterval = FSlitherSettingsNetwork::InputSendInterval;

    if (InputSendAccumulator < SendInterval)
    {
        return;
    }

    InputSendAccumulator = FMath::Fmod(InputSendAccumulator, SendInterval);
    ++InputSequence;

    ServerSubmitInput(InputLifeId, InputSequence, LastAimDirection, LocalWantsBoost);
}

bool ASlitherPlayerController::ConsumeInputBudget(const double InputTime)
{
    constexpr double Capacity = FSlitherSettingsNetwork::InputBurstCapacity;

    if (InputBudgetTime < 0.0)
    {
        InputBudgetTime = InputTime;
        InputTokens = Capacity;
    }

    const double Elapsed = InputTime - InputBudgetTime;
    const double RefilledTokens
        = InputTokens + Elapsed * FSlitherSettingsNetwork::InputSendRate;
    InputTokens = FMath::Clamp(RefilledTokens, 0.0, Capacity);
    InputBudgetTime = InputTime;

    if (InputTokens < 1.0)
    {
        return false;
    }

    InputTokens -= 1.0;

    return true;
}

bool ASlitherPlayerController::TryNormalizeAimDirection(
    const FVector& AimDirection,
    FVector& NormalizedDirection)
{
    const bool DirectionHasInvalidNumbers = AimDirection.ContainsNaN();

    if (DirectionHasInvalidNumbers)
    {
        return false;
    }

    if (const double AbsoluteZ
            = FMath::Abs(AimDirection.Z);
        AbsoluteZ > DirectionZTolerance)
    {
        return false;
    }

    constexpr double MinimumLengthSquared
        = MinimumDirectionLength * MinimumDirectionLength;
    constexpr double MaximumLengthSquared
        = MaximumDirectionLength * MaximumDirectionLength;
    const double LengthSquared
        = AimDirection.X * AimDirection.X + AimDirection.Y * AimDirection.Y;

    if (LengthSquared < MinimumLengthSquared
        || LengthSquared > MaximumLengthSquared)
    {
        return false;
    }

    NormalizedDirection = AimDirection;
    NormalizedDirection.Z = 0.0;
    const bool DirectionWasNormalized = NormalizedDirection.Normalize();

    return DirectionWasNormalized;
}

void ASlitherPlayerController::ServerSubmitInput_Implementation(
    const uint32 LifeId,
    const uint32 Sequence,
    const FVector AimDirection,
    const bool WantsBoost)
{
    if (const bool HasServerAuthority = HasAuthority();
        !HasServerAuthority)
    {
        return;
    }

    const UWorld* ThisWorld = GetWorld();

    if (!ThisWorld)
    {
        return;
    }

    const double InputTime = ThisWorld->GetTimeSeconds();

    if (const bool HasInputBudget
            = ConsumeInputBudget(InputTime);
        !HasInputBudget)
    {
        return;
    }

    APawn* CurrentPawn = GetPawn();
    ASlitherWormPawn* WormPawn = Cast<ASlitherWormPawn>(CurrentPawn);

    if (!WormPawn)
    {
        return;
    }

    const AController* PawnController = WormPawn->GetController();
    const AActor* PawnOwner = WormPawn->GetOwner();
    const bool PawnIsBeingDestroyed = WormPawn->IsActorBeingDestroyed();
    const uint32 CurrentLifeId = WormPawn->GetLifeId();

    const bool InputMustBeRejected
        = PawnController != this
        || PawnOwner != this
        || PawnIsBeingDestroyed
        || CurrentLifeId == 0
        || LifeId != CurrentLifeId;

    if (InputMustBeRejected)
    {
        return;
    }

    FVector NormalizedDirection;
    const bool DirectionIsAcceptable
        = TryNormalizeAimDirection(AimDirection, NormalizedDirection);

    if (!DirectionIsAcceptable)
    {
        return;
    }

    WormPawn->SubmitInput(
        LifeId, Sequence, NormalizedDirection, WantsBoost, InputTime);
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

    ResetLocalInput();
    InputArena.Reset();

    if (CameraPointer)
    {
        if (const bool CameraIsBeingDestroyed
                = CameraPointer->IsActorBeingDestroyed();
            !CameraIsBeingDestroyed)
        {
            CameraPointer->Destroy();
        }
    }

    InputBudgetTime = -1.0;
    InputTokens = 0.0;

    Super::EndPlay(EndPlayReason);
}

void ASlitherPlayerController::PlayerTick(const float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);

    UpdateLocalInput(DeltaSeconds);
}

void ASlitherPlayerController::ReceivedPlayer()
{
    Super::ReceivedPlayer();

    InitializeLocalPresentation();
}

void ASlitherPlayerController::UpdateCameraManager(const float DeltaSeconds)
{
    const bool ControllerIsLocal = IsLocalController();

    if (ControllerIsLocal)
    {
        APawn* CurrentPawn = GetPawn();
        ASlitherWormPawn* WormPawn = Cast<ASlitherWormPawn>(CurrentPawn);

        if (WormPawn)
        {
            WormPawn->UpdateVisualState();
        }
    }

    UpdateLocalCamera(DeltaSeconds);

    Super::UpdateCameraManager(DeltaSeconds);
}
