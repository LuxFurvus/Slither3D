
#pragma once

#include "GameFramework/PlayerController.h"

#include "SlitherPlayerController.generated.h"


class ACameraActor;
class USlitherPlayerInputComponent;
class USlitherPlayerServerComponent;


UCLASS()
class ASlitherPlayerController : public APlayerController
{
    GENERATED_BODY()
private:

    bool CameraHasTrackedPawn = false;

    UPROPERTY()
    TObjectPtr<USlitherPlayerInputComponent> PlayerInputComponent = nullptr;

    UPROPERTY()
    TObjectPtr<USlitherPlayerServerComponent> PlayerServerComponent = nullptr;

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

    void UpdateLocalCamera(
        const float DeltaSeconds);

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
