
#pragma once

#include "GameFramework/Pawn.h"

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
};
