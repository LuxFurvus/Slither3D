
#pragma once

#include "GameFramework/Pawn.h"

#include "SlitherWormMovementTypes.h"

#include "SlitherWormPawn.generated.h"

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

    UPROPERTY(Replicated)
    uint32 LifeId = 0;

    UPROPERTY(VisibleAnywhere, Category = "Worm")
    TObjectPtr<USphereComponent> HeadCollision = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "Worm")
    TObjectPtr<USceneComponent> WormRoot = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "Worm")
    TObjectPtr<UStaticMeshComponent> HeadMesh = nullptr;

private:

    ASlitherWormPawn();

public:

    FVector GetVisualHeadLocation() const;

    uint32 GetLifeId() const;

    const FSlitherWormInputState& GetInputState() const;

    void InitializeLife(const uint32 NewLifeId);

    void ResetInputState();

    bool SubmitInput(
        const uint32 InputLifeId,
        const uint32 InputSequence,
        const FVector& AimDirection,
        const bool WantsBoost,
        const double InputTime);

    void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
