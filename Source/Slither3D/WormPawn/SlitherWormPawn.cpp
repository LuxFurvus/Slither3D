
#include "SlitherWormPawn.h"

#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

#include "SlitherWormMovementComponent.h"
#include "SlitherWormReplicationComponent.h"
#include "SlitherWormVisualComponent.h"
#include "Slither3D/Settings/SlitherGameSettingsTypes.h"


ASlitherWormPawn::ASlitherWormPawn()
{
    PrimaryActorTick.bCanEverTick = false;
    PrimaryActorTick.bStartWithTickEnabled = false;

    AutoPossessPlayer = EAutoReceiveInput::Disabled;
    AutoPossessAI = EAutoPossessAI::Disabled;

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    bReplicates = true;
    AActor::SetReplicateMovement(false);
    SetNetUpdateFrequency(FSlitherSettingsNetwork::WormStatePublishRate);
    SetMinNetUpdateFrequency(FSlitherSettingsNetwork::WormStatePublishRate);
    bAlwaysRelevant = true;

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
    WormRoot->SetAbsolute(true, true, false);

    HeadMesh
        = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
    HeadMesh->SetupAttachment(WormRoot);
    HeadMesh->SetSimulatePhysics(false);
    HeadMesh->SetEnableGravity(false);
    HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HeadMesh->SetGenerateOverlapEvents(false);

    constexpr double HeadScaleFactor
        = HeadRadius / UnitSphereRadius;

    const FVector HeadScale(HeadScaleFactor);

    HeadMesh->SetRelativeScale3D(HeadScale);

    const ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMeshFinder(
        TEXT("/Engine/BasicShapes/Sphere.Sphere"));

    const bool SphereMeshFound = SphereMeshFinder.Succeeded();
    check(SphereMeshFound);

    UStaticMesh* SphereMesh = SphereMeshFinder.Object;

    HeadMesh->SetStaticMesh(SphereMesh);

    WormMovementComponent
        = CreateDefaultSubobject<USlitherWormMovementComponent>(
            TEXT("WormMovementComponent"));

    WormReplicationComponent
        = CreateDefaultSubobject<USlitherWormReplicationComponent>(
            TEXT("WormReplicationComponent"));

    WormVisualComponent
        = CreateDefaultSubobject<USlitherWormVisualComponent>(
            TEXT("WormVisualComponent"));
}

FVector ASlitherWormPawn::GetVisualHeadLocation() const
{
    const FVector VisualHeadLocation
        = WormVisualComponent->GetVisualHeadLocation();

    return VisualHeadLocation;
}

uint32 ASlitherWormPawn::GetLifeId() const
{
    return LifeId;
}

const FSlitherWormInputState& ASlitherWormPawn::GetInputState() const
{
    const FSlitherWormInputState& InputState
        = WormMovementComponent->GetInputState();

    return InputState;
}

void ASlitherWormPawn::InitializeLife(
    const uint32 NewLifeId,
    const uint32 InitialSimulationFrame)
{
    const bool HasServerAuthority = HasAuthority();

    if (!HasServerAuthority || NewLifeId == 0 || LifeId > 0)
    {
        return;
    }

    LifeId = NewLifeId;
    ResetInputState();

    if (const UWorld* ThisWorld = GetWorld())
    {
        const double ServerTime = ThisWorld->GetTimeSeconds();
        PublishSnapshot(InitialSimulationFrame, ServerTime);
    }
}

void ASlitherWormPawn::ResetInputState() const
{
    WormMovementComponent->ResetInputState();
}

bool ASlitherWormPawn::SubmitInput(
    const uint32 InputLifeId,
    const uint32 InputSequence,
    const FVector& AimDirection,
    const bool WantsBoost,
    const double InputTime) const
{
    const bool InputAccepted = WormMovementComponent->SubmitInput(
        InputLifeId, InputSequence, AimDirection, WantsBoost, InputTime);
    return InputAccepted;
}

void ASlitherWormPawn::SimulateMovement(
    const ASlitherArena* Arena,
    const double StepSeconds,
    const double ServerTime) const
{
    WormMovementComponent->SimulateMovement(
        Arena, StepSeconds, ServerTime);
}

void ASlitherWormPawn::PublishSnapshot(
    const uint32 SimulationFrame,
    const double ServerTime) const
{
    const float CurrentSpeed
        = WormMovementComponent->GetCurrentSpeed();
    WormReplicationComponent->PublishSnapshot(
        SimulationFrame, ServerTime, CurrentSpeed);
}

void ASlitherWormPawn::OnRep_LifeId() const
{
    WormVisualComponent->ResetForLife(LifeId);
    WormReplicationComponent->ProcessLatestSnapshot();
}

void ASlitherWormPawn::PostInitializeComponents()
{
    Super::PostInitializeComponents();

    WormVisualComponent->InitializeVisualComponents(WormRoot, HeadMesh);
}

void ASlitherWormPawn::BeginPlay()
{
    Super::BeginPlay();

    WormVisualComponent->InitializeVisualState();
    WormReplicationComponent->ProcessLatestSnapshot();
}

void ASlitherWormPawn::UpdateVisualState() const
{
    WormVisualComponent->UpdateVisualState();
}

bool ASlitherWormPawn::TryBufferVisualSnapshot(
    const FSlitherWormSnapshot& Snapshot) const
{
    const bool SnapshotAccepted
        = WormVisualComponent->TryBufferSnapshot(Snapshot);
    return SnapshotAccepted;
}

void ASlitherWormPawn::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ASlitherWormPawn, LifeId);
}
