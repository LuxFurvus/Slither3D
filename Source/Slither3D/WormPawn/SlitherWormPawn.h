
#pragma once

#include "GameFramework/Pawn.h"

#include "SlitherWormMovementTypes.h"

#include "SlitherWormPawn.generated.h"

class ASlitherArena;
class USceneComponent;
class USphereComponent;
class UStaticMeshComponent;


UCLASS()
class ASlitherWormPawn : public APawn
{
    GENERATED_BODY()

private:

    static constexpr double UnitSphereRadius = 50.0;

    FSlitherWormInputState InputState;

    TArray<FSlitherWormSnapshot> SnapshotBuffer;

    uint32 BufferedLifeId = 0;
    uint64 LastVisualUpdateFrame = MAX_uint64;
    float CurrentSpeed = 0.0f;
    double LastRenderTime = -1.0;

    UPROPERTY(ReplicatedUsing = OnRep_LifeId)
    uint32 LifeId = 0;

    UPROPERTY(ReplicatedUsing = OnRep_LatestSnapshot)
    FSlitherWormSnapshot LatestSnapshot;

    UPROPERTY(VisibleAnywhere, Category = "Worm")
    TObjectPtr<USphereComponent> HeadCollision = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "Worm")
    TObjectPtr<USceneComponent> WormRoot = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "Worm")
    TObjectPtr<UStaticMeshComponent> HeadMesh = nullptr;

private:

    ASlitherWormPawn();

    void ReceiveSnapshot(
        const FSlitherWormSnapshot& Snapshot);

    void ApplyVisualTransform(
        const FVector& HeadLocation,
        const FVector& HeadDirection) const;

    UFUNCTION()
    void OnRep_LifeId();

    UFUNCTION()
    void OnRep_LatestSnapshot();

protected:

    void BeginPlay() override;

    void EndPlay(
        const EEndPlayReason::Type EndPlayReason) override;

public:

    void Tick(float DeltaSeconds) override;

    FVector GetVisualHeadLocation() const;

    uint32 GetLifeId() const;

    const FSlitherWormInputState& GetInputState() const;

    void InitializeLife(
        const uint32 NewLifeId,
        const uint32 InitialSimulationFrame);

    void ResetInputState();

    bool SubmitInput(
        const uint32 InputLifeId,
        const uint32 InputSequence,
        const FVector& AimDirection,
        const bool WantsBoost,
        const double InputTime);

    void SimulateMovement(
        const ASlitherArena* Arena,
        double StepSeconds,
        double ServerTime);

    void PublishSnapshot(
        const uint32 SimulationFrame,
        double ServerTime);

    void UpdateVisualState();

    void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
