
#include "SlitherWormPawn.h"

#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Logging/LogMacros.h"
#include "UObject/ConstructorHelpers.h"

#include "Settings/SlitherGameSettingsTypes.h"


ASlitherWormPawn::ASlitherWormPawn()
{
    PrimaryActorTick.bCanEverTick = false;

    AutoPossessPlayer = EAutoReceiveInput::Disabled;
    AutoPossessAI = EAutoPossessAI::Disabled;

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    bReplicates = true;
    AActor::SetReplicateMovement(true);

    HeadCollision
        = CreateDefaultSubobject<USphereComponent>(TEXT("HeadCollision"));
    SetRootComponent(HeadCollision);

    constexpr float HeadRadius = FSlitherSettingsBody::HeadRadius;

    HeadCollision->SetSphereRadius(HeadRadius, false);
    HeadCollision->SetSimulatePhysics(false);
    HeadCollision->SetEnableGravity(false);
    HeadCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    HeadCollision->SetCollisionObjectType(ECC_Pawn);
    HeadCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
    HeadCollision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
    HeadCollision->SetGenerateOverlapEvents(false);

    WormRoot
        = CreateDefaultSubobject<USceneComponent>(TEXT("WormRoot"));
    WormRoot->SetupAttachment(HeadCollision);

    HeadMesh
        = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
    HeadMesh->SetupAttachment(WormRoot);
    HeadMesh->SetSimulatePhysics(false);
    HeadMesh->SetEnableGravity(false);
    HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HeadMesh->SetGenerateOverlapEvents(false);

    constexpr double HeadScaleFactor = HeadRadius / UnitSphereRadius;
    const FVector HeadScale(HeadScaleFactor);

    HeadMesh->SetRelativeScale3D(HeadScale);

    const ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMeshFinder(
        TEXT("/Engine/BasicShapes/Sphere.Sphere"));

    const bool SphereMeshFound = SphereMeshFinder.Succeeded();
    check(SphereMeshFound);

    UStaticMesh* SphereMesh = SphereMeshFinder.Object;

    HeadMesh->SetStaticMesh(SphereMesh);
}

FVector ASlitherWormPawn::GetVisualHeadLocation() const
{
    const UStaticMeshComponent* HeadMeshPointer
        = HeadMesh.Get();
    check(HeadMeshPointer);

    const FVector VisualHeadLocation
        = HeadMeshPointer->GetComponentLocation();

    return VisualHeadLocation;
}
