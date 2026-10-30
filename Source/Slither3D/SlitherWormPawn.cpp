
#include "SlitherWormPawn.h"

#include "Components/SphereComponent.h"


ASlitherWormPawn::ASlitherWormPawn()
{
    PrimaryActorTick.bCanEverTick = false;

    AutoPossessPlayer = EAutoReceiveInput::Disabled;
    AutoPossessAI = EAutoPossessAI::Disabled;

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    HeadCollision->SetSimulatePhysics(false);
    HeadCollision->SetEnableGravity(false);
    HeadCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    HeadCollision->SetCollisionObjectType(ECC_Pawn);
    HeadCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
    HeadCollision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
    HeadCollision->SetGenerateOverlapEvents(false);

    WormRoot
        = CreateDefaultSubobject<USceneComponent>(TEXT("VisualRoot"));
    SetRootComponent(WormRoot);

    HeadMesh
        = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
    HeadMesh->SetupAttachment(WormRoot);

    const ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMeshFinder(
        TEXT("/Engine/BasicShapes/Sphere.Sphere"));

    const bool SphereMeshFound = SphereMeshFinder.Succeeded();
    check(SphereMeshFound);
}

FVector ASlitherWormPawn::GetVisualHeadLocation() const
{
    return {};
}
