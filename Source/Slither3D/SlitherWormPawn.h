
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"

#include "SlitherWormPawn.generated.h"

class USphereComponent;


UCLASS()
class ASlitherWormPawn : public APawn
{
    GENERATED_BODY()

private:

    UPROPERTY(VisibleAnywhere, Category = "Worm")
    TObjectPtr<USceneComponent> WormRoot = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "Worm")
    TObjectPtr<USphereComponent> HeadCollision = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "Worm")
    TObjectPtr<UStaticMeshComponent> HeadMesh = nullptr;

private:

    ASlitherWormPawn();

    FVector GetVisualHeadLocation() const;
};
