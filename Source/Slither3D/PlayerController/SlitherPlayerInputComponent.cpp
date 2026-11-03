
#include "SlitherPlayerInputComponent.h"

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/InputComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Math/UnrealMathUtility.h"
#include "Misc/CoreDelegates.h"
#include "UnrealClient.h"

#include "Slither3D/SlitherArena.h"
#include "Slither3D/PlayerState/SlitherPlayerState.h"
#include "SlitherPlayerServerComponent.h"
#include "Slither3D/WormPawn/SlitherWormPawn.h"
#include "Slither3D/Settings/SlitherGameSettingsTypes.h"


USlitherPlayerInputComponent::USlitherPlayerInputComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    SetIsReplicatedByDefault(false);
}

void USlitherPlayerInputComponent::BeginPlay()
{
    Super::BeginPlay();

#if PLATFORM_ANDROID
    FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(
        this, &USlitherPlayerInputComponent::HandleApplicationDeactivated);
    FCoreDelegates::ApplicationHasReactivatedDelegate.AddUObject(
        this, &USlitherPlayerInputComponent::HandleApplicationReactivated);
    FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddUObject(
        this, &USlitherPlayerInputComponent::HandleApplicationEnteredBackground);
    FCoreDelegates::ApplicationHasEnteredForegroundDelegate.AddUObject(
        this, &USlitherPlayerInputComponent::HandleApplicationEnteredForeground);
#endif
}

void USlitherPlayerInputComponent::ConfigureLocalInput()
{
    AActor* OwnerActor = GetOwner();
    APlayerController* PlayerController
        = Cast<APlayerController>(OwnerActor);

    if (!PlayerController)
    {
        return;
    }

#if PLATFORM_ANDROID
    if (TouchInputConfigured)
    {
        return;
    }

    PlayerController->SetShowMouseCursor(false);
    PlayerController->ActivateTouchInterface(nullptr);
    TouchInputConfigured = true;
#else
    PlayerController->SetShowMouseCursor(true);
#endif

    FInputModeGameAndUI InputMode;
    InputMode.SetHideCursorDuringCapture(false);
    InputMode.SetLockMouseToViewportBehavior(
        EMouseLockMode::DoNotLock);

    PlayerController->SetInputMode(InputMode);

    UWidgetBlueprintLibrary::SetFocusToGameViewport();
}

bool USlitherPlayerInputComponent::HasLocalInputFocus() const
{
    const AActor* OwnerActor = GetOwner();
    const APlayerController* PlayerController
        = Cast<APlayerController>(OwnerActor);

    if (!PlayerController)
    {
        return false;
    }

    const ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();

    if (!LocalPlayer)
    {
        return false;
    }

    const UGameViewportClient* ViewportClient
        = LocalPlayer->ViewportClient;

    if (!ViewportClient || !ViewportClient->Viewport)
    {
        return false;
    }

#if PLATFORM_ANDROID
    return ApplicationActive && ApplicationInForeground;
#else
    const FViewport* Viewport = ViewportClient->Viewport;
    const bool ViewportHasFocus = Viewport->HasFocus();
    const bool WindowIsForeground = Viewport->IsForegroundWindow();

    return ViewportHasFocus && WindowIsForeground;
#endif
}

void USlitherPlayerInputComponent::ResetLocalInput()
{
    InputPawn.Reset();
    InputLifeId = 0;
    InputSequence = 0;
    InputSendAccumulator = 0.0;
    LastAimDirection = FVector::ForwardVector;
    BoostRequiresRelease = true;
    LocalWantsBoost = false;
#if PLATFORM_ANDROID
    ResetTouchInput();
#endif
}

ASlitherArena* USlitherPlayerInputComponent::FindInputArena()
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

void USlitherPlayerInputComponent::UpdateLocalAim(
    const ASlitherWormPawn* WormPawn)
{
    AActor* OwnerActor = GetOwner();
    const APlayerController* PlayerController
        = Cast<APlayerController>(OwnerActor);

    if (!PlayerController)
    {
        return;
    }

    FVector RayOrigin;
    FVector RayDirection;
    const bool RayWasDeprojected
        = PlayerController->DeprojectMousePositionToWorld(RayOrigin, RayDirection);

    if (!RayWasDeprojected)
    {
        return;
    }

    UpdateAimFromRay(WormPawn, RayOrigin, RayDirection);
}

void USlitherPlayerInputComponent::UpdateAimFromRay(
    const ASlitherWormPawn* WormPawn,
    const FVector& RayOrigin,
    const FVector& RayDirection)
{
    const ASlitherArena* ArenaPointer = FindInputArena();

    if (!ArenaPointer)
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

    if (const bool DirectionIsNormalized
            = AimDirection.Normalize();
        !DirectionIsNormalized)
    {
        return;
    }

    FVector NormalizedDirection;
    const bool DirectionIsAcceptable
        = USlitherPlayerServerComponent::TryNormalizeAimDirection(
            AimDirection, NormalizedDirection);

    if (DirectionIsAcceptable)
    {
        LastAimDirection = NormalizedDirection;
    }
}

void USlitherPlayerInputComponent::UpdateDesktopInput(
    const APlayerController* PlayerController,
    const ASlitherWormPawn* WormPawn)
{
    const bool InputHasFocus = HasLocalInputFocus();
    const bool MouseIsDown
        = PlayerController->IsInputKeyDown(EKeys::LeftMouseButton);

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
}

#if PLATFORM_ANDROID
void USlitherPlayerInputComponent::BindInput(
    UInputComponent* InputComponent)
{
    if (!InputComponent)
    {
        return;
    }

    const TWeakObjectPtr<UInputComponent> InputReference = InputComponent;
    const bool AlreadyBound = BoundInputComponents.Contains(InputReference);

    if (AlreadyBound)
    {
        return;
    }

    InputComponent->BindTouch(
        IE_Pressed, this, &USlitherPlayerInputComponent::HandleTouchStarted);
    InputComponent->BindTouch(
        IE_Released, this, &USlitherPlayerInputComponent::HandleTouchEnded);
    BoundInputComponents.Add(InputReference);
}

void USlitherPlayerInputComponent::SetTouchGameplayEnabled(
    const bool Enabled)
{
    if (TouchGameplayEnabled == Enabled)
    {
        return;
    }

    TouchGameplayEnabled = Enabled;
    ResetTouchInput();
}

bool USlitherPlayerInputComponent::CanAcceptGameplayTouch() const
{
    if (!TouchGameplayEnabled || TouchRequiresRelease || InputLifeId == 0)
    {
        return false;
    }

    const bool InputHasFocus = HasLocalInputFocus();

    if (!InputHasFocus)
    {
        return false;
    }

    const ASlitherWormPawn* WormPawn = InputPawn.Get();

    if (!WormPawn)
    {
        return false;
    }

    const AActor* OwnerActor = GetOwner();
    const APlayerController* PlayerController
        = Cast<APlayerController>(OwnerActor);

    if (!PlayerController)
    {
        return false;
    }

    const APawn* CurrentPawn = PlayerController->GetPawn();
    const uint32 CurrentLifeId = WormPawn->GetLifeId();
    const bool LifeActive = WormPawn->HasActiveLife();
    const bool BeingDestroyed = WormPawn->IsActorBeingDestroyed();

    return CurrentPawn == WormPawn && CurrentLifeId == InputLifeId
        && LifeActive && !BeingDestroyed;
}

void USlitherPlayerInputComponent::ResetTouchInput()
{
    SteeringFinger = ETouchIndex::MAX_TOUCHES;
    BoostFinger = ETouchIndex::MAX_TOUCHES;
    HeldTouchFingers.Reset();
    TouchRequiresRelease = true;
    LocalWantsBoost = false;
}

void USlitherPlayerInputComponent::ReleaseTouchFinger(
    const ETouchIndex::Type FingerIndex)
{
    HeldTouchFingers.Remove(FingerIndex);

    if (SteeringFinger == FingerIndex)
    {
        // Remaining held fingers cannot take over steering.
        SteeringFinger = ETouchIndex::MAX_TOUCHES;
        BoostFinger = ETouchIndex::MAX_TOUCHES;
        LocalWantsBoost = false;
    }
    else if (BoostFinger == FingerIndex)
    {
        BoostFinger = ETouchIndex::MAX_TOUCHES;
        LocalWantsBoost = false;
    }
}

void USlitherPlayerInputComponent::HandleTouchStarted(
    const ETouchIndex::Type FingerIndex,
    const FVector TouchLocation)
{
    const bool FingerAlreadyHeld = HeldTouchFingers.Contains(FingerIndex);

    if (FingerAlreadyHeld || FingerIndex >= ETouchIndex::MAX_TOUCHES)
    {
        return;
    }

    HeldTouchFingers.Add(FingerIndex);
    const bool TouchAccepted = CanAcceptGameplayTouch();

    if (!TouchAccepted)
    {
        return;
    }

    if (SteeringFinger == ETouchIndex::MAX_TOUCHES)
    {
        SteeringFinger = FingerIndex;
        SteeringTouchPosition = FVector2D(TouchLocation.X, TouchLocation.Y);
    }
    else if (BoostFinger == ETouchIndex::MAX_TOUCHES)
    {
        BoostFinger = FingerIndex;
    }
}

void USlitherPlayerInputComponent::HandleTouchEnded(
    const ETouchIndex::Type FingerIndex,
    const FVector)
{
    ReleaseTouchFinger(FingerIndex);
}

void USlitherPlayerInputComponent::UpdateTouchInput(
    const APlayerController* PlayerController,
    const ASlitherWormPawn* WormPawn)
{
    const bool InputHasFocus = HasLocalInputFocus();

    if (!TouchGameplayEnabled || !InputHasFocus)
    {
        ResetTouchInput();
        return;
    }

    bool AnyTouchHeld = false;

    for (int32 Finger = 0; Finger < ETouchIndex::MAX_TOUCHES; ++Finger)
    {
        const ETouchIndex::Type FingerIndex
            = static_cast<ETouchIndex::Type>(Finger);
        float ScreenX = 0.0f;
        float ScreenY = 0.0f;
        bool FingerPressed = false;
        PlayerController->GetInputTouchState(
            FingerIndex, ScreenX, ScreenY, FingerPressed);

        if (!FingerPressed)
        {
            ReleaseTouchFinger(FingerIndex);
            continue;
        }

        AnyTouchHeld = true;

        if (SteeringFinger == FingerIndex)
        {
            SteeringTouchPosition = FVector2D(ScreenX, ScreenY);
        }
    }

    if (TouchRequiresRelease)
    {
        if (!AnyTouchHeld)
        {
            TouchRequiresRelease = false;
        }

        return;
    }

    LocalWantsBoost = SteeringFinger < ETouchIndex::MAX_TOUCHES
        && BoostFinger < ETouchIndex::MAX_TOUCHES;

    if (SteeringFinger == ETouchIndex::MAX_TOUCHES)
    {
        return;
    }

    FVector RayOrigin;
    FVector RayDirection;
    const bool RayWasDeprojected
        = PlayerController->DeprojectScreenPositionToWorld(
            SteeringTouchPosition.X, SteeringTouchPosition.Y,
            RayOrigin, RayDirection);

    if (RayWasDeprojected)
    {
        UpdateAimFromRay(WormPawn, RayOrigin, RayDirection);
    }
}

void USlitherPlayerInputComponent::HandleApplicationDeactivated()
{
    ApplicationActive = false;
    ResetTouchInput();
}

void USlitherPlayerInputComponent::HandleApplicationReactivated()
{
    ApplicationActive = true;
    ResetTouchInput();
}

void USlitherPlayerInputComponent::HandleApplicationEnteredBackground()
{
    ApplicationInForeground = false;
    ResetTouchInput();
}

void USlitherPlayerInputComponent::HandleApplicationEnteredForeground()
{
    ApplicationInForeground = true;
    ResetTouchInput();
}
#endif

void USlitherPlayerInputComponent::UpdateLocalInput(
    const float DeltaSeconds,
    USlitherPlayerServerComponent* ServerComponent)
{
    AActor* OwnerActor = GetOwner();
    const APlayerController* PlayerController
        = Cast<APlayerController>(OwnerActor);

    if (!PlayerController || !ServerComponent)
    {
        return;
    }

    if (const bool ControllerIsLocal
            = PlayerController->IsLocalController();
        !ControllerIsLocal)
    {
        return;
    }

    APawn* CurrentPawn = PlayerController->GetPawn();
    ASlitherWormPawn* WormPawn = Cast<ASlitherWormPawn>(CurrentPawn);

    if (!WormPawn)
    {
        ResetLocalInput();
        return;
    }

    const bool PawnIsBeingDestroyed = WormPawn->IsActorBeingDestroyed();
    const uint32 CurrentLifeId = WormPawn->GetLifeId();

    const ASlitherPlayerState* SlitherPlayerState =
        PlayerController->GetPlayerState<ASlitherPlayerState>();

    if (!SlitherPlayerState)
    {
        ResetLocalInput();
        return;
    }

    const uint32 PlayerLifeId = SlitherPlayerState->GetLifeId();
    const bool Alive = SlitherPlayerState->IsAlive();

    if (PawnIsBeingDestroyed || CurrentLifeId == 0
        || !Alive || PlayerLifeId != CurrentLifeId)
    {
        ResetLocalInput();
        return;
    }

    if (const ASlitherWormPawn* PreviousPawn
            = InputPawn.Get();
        PreviousPawn != WormPawn || InputLifeId != CurrentLifeId)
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

#if PLATFORM_ANDROID
    UpdateTouchInput(PlayerController, WormPawn);
#else
    UpdateDesktopInput(PlayerController, WormPawn);
#endif

    constexpr double SendInterval = FSlitherSettingsNetwork::InputSendInterval;

    if (InputSendAccumulator < SendInterval)
    {
        return;
    }

    InputSendAccumulator = FMath::Fmod(InputSendAccumulator, SendInterval);
    ++InputSequence;

    ServerComponent->ServerSubmitInput(
        InputLifeId, InputSequence, LastAimDirection, LocalWantsBoost);
}

void USlitherPlayerInputComponent::EndPlay(
    const EEndPlayReason::Type EndPlayReason)
{
#if PLATFORM_ANDROID
    FCoreDelegates::ApplicationWillDeactivateDelegate.RemoveAll(this);
    FCoreDelegates::ApplicationHasReactivatedDelegate.RemoveAll(this);
    FCoreDelegates::ApplicationWillEnterBackgroundDelegate.RemoveAll(this);
    FCoreDelegates::ApplicationHasEnteredForegroundDelegate.RemoveAll(this);
    BoundInputComponents.Reset();
#endif
    ResetLocalInput();
    InputArena.Reset();

    Super::EndPlay(EndPlayReason);
}
