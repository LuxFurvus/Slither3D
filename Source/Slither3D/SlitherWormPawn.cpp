
#include "SlitherWormPawn.h"

#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Logging/LogMacros.h"
#include "Net/UnrealNetwork.h"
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

uint32 ASlitherWormPawn::GetLifeId() const
{
    return LifeId;
}

const FSlitherWormInputState& ASlitherWormPawn::GetInputState() const
{
    return InputState;
}

void ASlitherWormPawn::InitializeLife(const uint32 NewLifeId)
{
    const bool HasServerAuthority = HasAuthority();

    if (!HasServerAuthority || NewLifeId == 0 || LifeId > 0)
    {
        return;
    }

    LifeId = NewLifeId;
    ResetInputState();
}

void ASlitherWormPawn::ResetInputState()
{
    const bool HasServerAuthority = HasAuthority();

    if (!HasServerAuthority)
    {
        return;
    }

    const FSlitherWormInputState InitialInputState;
    InputState = InitialInputState;
    InputState.AimDirection = GetActorForwardVector();
}

bool ASlitherWormPawn::SubmitInput(
    const uint32 InputLifeId,
    const uint32 InputSequence,
    const FVector& AimDirection,
    const bool WantsBoost,
    const double InputTime)
{
    const bool HasServerAuthority = HasAuthority();

    if (!HasServerAuthority || LifeId == 0 || InputLifeId != LifeId)
    {
        return false;
    }

    if (InputState.HasInput)
    {
        const uint32 SequenceDelta
            = InputSequence - InputState.LastInputSequence;

        if (SequenceDelta == 0 || SequenceDelta > 0x7FFFFFFFu)
        {
            return false;
        }
    }

    InputState.AimDirection = AimDirection;
    InputState.WantsBoost = WantsBoost;
    InputState.LastInputSequence = InputSequence;
    InputState.LastInputTime = InputTime;
    InputState.HasInput = true;

    return true;
}

void ASlitherWormPawn::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ASlitherWormPawn, LifeId);
}
