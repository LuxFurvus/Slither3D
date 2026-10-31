
#pragma once

#include "GameFramework/PlayerController.h"

#include "SlitherPlayerController.generated.h"


class ACameraActor;
class ASlitherArena;
class ASlitherWormPawn;


UCLASS()
class ASlitherPlayerController : public APlayerController
{
    GENERATED_BODY()
private:

    static constexpr double RayParallelTolerance = 0.000001;
    static constexpr double DirectionZTolerance = 0.001;
    static constexpr double MinimumDirectionLength = 0.99;
    static constexpr double MaximumDirectionLength = 1.01;

    bool CameraHasTrackedPawn = false;
    bool BoostRequiresRelease = true;
    bool LocalWantsBoost = false;

    TWeakObjectPtr<ASlitherArena> InputArena;
    TWeakObjectPtr<ASlitherWormPawn> InputPawn;

    FVector LastAimDirection = FVector::ForwardVector;

    uint32 InputLifeId = 0;
    uint32 InputSequence = 0;

    double InputSendAccumulator = 0.0;
    double InputBudgetTime = -1.0;
    double InputTokens = 0.0;

    UPROPERTY(Transient)
    TObjectPtr<ACameraActor> LocalCamera = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "Camera",
        meta = (ClampMin = "-90.0", ClampMax = "-0.001"))
    float CameraPitch = -75.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Camera")
    float CameraYaw = 0.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Camera",
        meta = (ClampMin = "1.0"))
    float CameraDistance = 2000.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Camera",
        meta = (ClampMin = "1.0", ClampMax = "179.0"))
    float CameraFieldOfView = 60.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Camera",
        meta = (ClampMin = "0.001"))
    float CameraFollowSpeed = 6.0f;

private:

    ASlitherPlayerController();

    void InitializeLocalPresentation();

    ACameraActor* CreateLocalCamera();

    void ConfigureLocalInput();

    void UpdateLocalCamera(
        const float DeltaSeconds);

    bool HasLocalInputFocus() const;

    void ResetLocalInput();

    ASlitherArena* FindInputArena();

    void UpdateLocalAim(
        const ASlitherWormPawn* WormPawn);

    void UpdateLocalInput(
        const float DeltaSeconds);

    bool ConsumeInputBudget(
        const double InputTime);

    static bool TryNormalizeAimDirection(
        const FVector& AimDirection,
        FVector& NormalizedDirection);

    UFUNCTION(Server, Unreliable)
    void ServerSubmitInput(
        uint32 LifeId,
        uint32 Sequence,
        FVector AimDirection,
        bool WantsBoost);

protected:

    void BeginPlay() override;

    void EndPlay(
        const EEndPlayReason::Type EndPlayReason) override;

public:

    void PlayerTick(
        const float DeltaSeconds) override;

    void ReceivedPlayer() override;

    void UpdateCameraManager(
        const float DeltaSeconds) override;
};
