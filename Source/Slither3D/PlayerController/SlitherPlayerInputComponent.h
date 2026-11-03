
#pragma once

#include "Components/ActorComponent.h"
#include "InputCoreTypes.h"

#include "SlitherPlayerInputComponent.generated.h"


class APlayerController;
class ASlitherArena;
class ASlitherWormPawn;
class UInputComponent;
class USlitherPlayerServerComponent;


UCLASS()
class USlitherPlayerInputComponent : public UActorComponent
{
    GENERATED_BODY()

private:

    static constexpr double RayParallelTolerance
        = UE_KINDA_SMALL_NUMBER;

    bool BoostRequiresRelease = true;
    bool LocalWantsBoost = false;

    TWeakObjectPtr<ASlitherArena> InputArena;
    TWeakObjectPtr<ASlitherWormPawn> InputPawn;

    FVector LastAimDirection = FVector::ForwardVector;

    uint32 InputLifeId = 0;
    uint32 InputSequence = 0;

    double InputSendAccumulator = 0.0;

#if PLATFORM_ANDROID
    bool TouchInputConfigured = false;
    bool TouchGameplayEnabled = false;
    bool TouchRequiresRelease = true;
    bool ApplicationActive = true;
    bool ApplicationInForeground = true;

    ETouchIndex::Type SteeringFinger = ETouchIndex::MAX_TOUCHES;
    ETouchIndex::Type BoostFinger = ETouchIndex::MAX_TOUCHES;
    FVector2D SteeringTouchPosition = FVector2D::ZeroVector;

    TSet<ETouchIndex::Type> HeldTouchFingers;
    TArray<TWeakObjectPtr<UInputComponent>> BoundInputComponents;
#endif

private:

    bool HasLocalInputFocus() const;

    void ResetLocalInput();

    ASlitherArena* FindInputArena();

    void UpdateLocalAim(
        const ASlitherWormPawn* WormPawn);

    void UpdateAimFromRay(
        const ASlitherWormPawn* WormPawn,
        const FVector& RayOrigin,
        const FVector& RayDirection);

    void UpdateDesktopInput(
        const APlayerController* PlayerController,
        const ASlitherWormPawn* WormPawn);

#if PLATFORM_ANDROID
    bool CanAcceptGameplayTouch() const;

    void ResetTouchInput();

    void ReleaseTouchFinger(
        const ETouchIndex::Type FingerIndex);

    void HandleTouchStarted(
        const ETouchIndex::Type FingerIndex,
        const FVector TouchLocation);

    void HandleTouchEnded(
        const ETouchIndex::Type FingerIndex,
        const FVector TouchLocation);

    void UpdateTouchInput(
        const APlayerController* PlayerController,
        const ASlitherWormPawn* WormPawn);

    void HandleApplicationDeactivated();
    void HandleApplicationReactivated();
    void HandleApplicationEnteredBackground();
    void HandleApplicationEnteredForeground();
#endif

protected:

    void BeginPlay() override;

    void EndPlay(
        const EEndPlayReason::Type EndPlayReason) override;

public:

    USlitherPlayerInputComponent();

    void ConfigureLocalInput();

#if PLATFORM_ANDROID
    void BindInput(
        UInputComponent* InputComponent);

    void SetTouchGameplayEnabled(
        const bool Enabled);
#endif

    void UpdateLocalInput(
        const float DeltaSeconds,
        USlitherPlayerServerComponent* ServerComponent);
};
