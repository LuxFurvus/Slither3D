
#include "SlitherWormPawn.h"

#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineGlobals.h"
#include "Logging/LogMacros.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

#include "Slither3D/SlitherArena.h"
#include "Slither3D/SlitherGameState.h"
#include "Slither3D/Settings/SlitherGameSettingsTypes.h"


ASlitherWormPawn::ASlitherWormPawn()
{
    PrimaryActorTick.bCanEverTick = true;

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

void ASlitherWormPawn::SimulateMovement(
    const ASlitherArena* Arena,
    const double StepSeconds,
    const double ServerTime)
{
    const bool HasServerAuthority = HasAuthority();

    const bool bCanSimulateMovement
        = HasServerAuthority
        && Arena
        && LifeId != 0
        && StepSeconds >= 0.0;

    if (!bCanSimulateMovement)
    {
        return;
    }

    const double InputAge = ServerTime - InputState.LastInputTime;
    const bool InputIsFresh = InputState.HasInput
        && InputAge >= 0.0
        && InputAge <= FSlitherSettingsNetwork::InputTimeout;

    if (!InputIsFresh)
    {
        InputState.WantsBoost = false;
    }

    const float Speed = InputState.WantsBoost
        ? FSlitherSettingsMovement::BoostSpeed
        : FSlitherSettingsMovement::BaseSpeed;
    const FRotator CurrentRotation = GetActorRotation();
    const FRotator TargetRotation = InputState.AimDirection.Rotation();
    double YawDelta = FMath::FindDeltaAngleDegrees(
        CurrentRotation.Yaw, TargetRotation.Yaw);

    if (YawDelta <= -180.0)
    {
        YawDelta = 180.0;
    }

    const double MaxYawStep = FSlitherSettingsMovement::MaxTurnRate * StepSeconds;
    const double AppliedYawDelta = FMath::Clamp(YawDelta, -MaxYawStep, MaxYawStep);
    const double NewYaw = CurrentRotation.Yaw + AppliedYawDelta;
    const FRotator NewRotation(0.0, NewYaw, 0.0);
    const FVector NewDirection = NewRotation.Vector();
    const double MoveDistance = Speed * StepSeconds;
    const FVector MoveDelta = NewDirection * MoveDistance;
    const FVector OldLocation = GetActorLocation();
    const FBox2D Bounds = Arena->GetPlayableBounds();
    constexpr double HeadRadius = FSlitherSettingsBody::HeadRadius;
    const double MinimumX = Bounds.Min.X + HeadRadius;
    const double MaximumX = Bounds.Max.X - HeadRadius;
    const double MinimumY = Bounds.Min.Y + HeadRadius;
    const double MaximumY = Bounds.Max.Y - HeadRadius;
    double MoveFraction = 1.0;

    if (MoveDelta.X > 0.0)
    {
        const double WallFraction = (MaximumX - OldLocation.X) / MoveDelta.X;
        MoveFraction = FMath::Min(MoveFraction, WallFraction);
    }
    else if (MoveDelta.X < 0.0)
    {
        const double WallFraction = (MinimumX - OldLocation.X) / MoveDelta.X;
        MoveFraction = FMath::Min(MoveFraction, WallFraction);
    }

    if (MoveDelta.Y > 0.0)
    {
        const double WallFraction = (MaximumY - OldLocation.Y) / MoveDelta.Y;
        MoveFraction = FMath::Min(MoveFraction, WallFraction);
    }
    else if (MoveDelta.Y < 0.0)
    {
        const double WallFraction = (MinimumY - OldLocation.Y) / MoveDelta.Y;
        MoveFraction = FMath::Min(MoveFraction, WallFraction);
    }

    MoveFraction = FMath::Clamp(MoveFraction, 0.0, 1.0);
    const FVector AppliedDelta = MoveDelta * MoveFraction;
    FVector NewLocation = OldLocation + AppliedDelta;
    NewLocation.X = FMath::Clamp(NewLocation.X, MinimumX, MaximumX);
    NewLocation.Y = FMath::Clamp(NewLocation.Y, MinimumY, MaximumY);
    NewLocation.Z = Arena->GetWormHeadPlaneZ();
    const double AppliedDistance = AppliedDelta.Size();
    CurrentSpeed = static_cast<float>(AppliedDistance / StepSeconds);

    SetActorLocationAndRotation(
        NewLocation, NewRotation, false, nullptr, ETeleportType::None);
}

void ASlitherWormPawn::PublishSnapshot(
    const uint32 SimulationFrame,
    const double ServerTime)
{
    if (const bool HasServerAuthority = HasAuthority();
        !HasServerAuthority || LifeId == 0)
    {
        return;
    }

    if (LatestSnapshot.LifeId == LifeId)
    {
        if (const uint32 FrameDelta = SimulationFrame - LatestSnapshot.SimulationFrame;
            FrameDelta == 0 || FrameDelta > 0x7FFFFFFFu
            || ServerTime <= LatestSnapshot.ServerTime)
        {
            return;
        }
    }

    LatestSnapshot.LifeId = LifeId;
    LatestSnapshot.SimulationFrame = SimulationFrame;
    LatestSnapshot.ServerTime = ServerTime;
    LatestSnapshot.HeadLocation = GetActorLocation();
    LatestSnapshot.HeadDirection = GetActorForwardVector();
    LatestSnapshot.Speed = CurrentSpeed;

    if (const ENetMode NetMode
            = GetNetMode();
        NetMode != NM_DedicatedServer)
    {
        ReceiveSnapshot(LatestSnapshot);
    }

    ForceNetUpdate();
}

void ASlitherWormPawn::ApplyVisualTransform(
    const FVector& HeadLocation,
    const FVector& HeadDirection) const
{
    const FRotator HeadRotation = HeadDirection.Rotation();
    WormRoot->SetWorldLocationAndRotation(
        HeadLocation, HeadRotation, false, nullptr, ETeleportType::None);
}

void ASlitherWormPawn::ReceiveSnapshot(const FSlitherWormSnapshot& Snapshot)
{
    if (LifeId == 0 || Snapshot.LifeId != LifeId)
    {
        return;
    }

    const bool LocationHasInvalidNumbers = Snapshot.HeadLocation.ContainsNaN();
    const bool DirectionHasInvalidNumbers = Snapshot.HeadDirection.ContainsNaN();
    const bool DirectionIsNormalized = Snapshot.HeadDirection.IsNormalized();
    const double AbsoluteZ = FMath::Abs(Snapshot.HeadDirection.Z);

    if (LocationHasInvalidNumbers || DirectionHasInvalidNumbers
        || !DirectionIsNormalized
        || AbsoluteZ > UE_SMALL_NUMBER || Snapshot.Speed < 0.0f)
    {
        return;
    }

    if (BufferedLifeId != LifeId)
    {
        SnapshotBuffer.Reset();
        BufferedLifeId = LifeId;
        LastVisualUpdateFrame = MAX_uint64;
        LastRenderTime = -1.0;
    }

    const int32 SnapshotCount = SnapshotBuffer.Num();

    if (SnapshotCount > 0)
    {
        const FSlitherWormSnapshot& LastSnapshot = SnapshotBuffer[SnapshotCount - 1];
        const uint32 FrameDelta = Snapshot.SimulationFrame - LastSnapshot.SimulationFrame;

        if (FrameDelta == 0 || FrameDelta > 0x7FFFFFFFu
            || Snapshot.ServerTime <= LastSnapshot.ServerTime)
        {
            return;
        }
    }

    SnapshotBuffer.Add(Snapshot);

    const int32 NewCount = SnapshotBuffer.Num();
    const int32 ExcessCount = NewCount - FSlitherSettingsNetwork::MaxSnapshotCount;

    if (ExcessCount > 0)
    {
        SnapshotBuffer.RemoveAt(0, ExcessCount, EAllowShrinking::No);
    }

    if (const bool HasServerAuthority
            = HasAuthority();
        !HasServerAuthority)
    {
        const FRotator HeadRotation = Snapshot.HeadDirection.Rotation();
        SetActorLocationAndRotation(
            Snapshot.HeadLocation, HeadRotation, false, nullptr, ETeleportType::None);
    }

    if (SnapshotCount == 0)
    {
        ApplyVisualTransform(Snapshot.HeadLocation, Snapshot.HeadDirection);
    }
}

void ASlitherWormPawn::OnRep_LifeId()
{
    if (BufferedLifeId != LifeId)
    {
        SnapshotBuffer.Reset();
        BufferedLifeId = LifeId;
        LastVisualUpdateFrame = MAX_uint64;
        LastRenderTime = -1.0;
    }

    ReceiveSnapshot(LatestSnapshot);
}

void ASlitherWormPawn::OnRep_LatestSnapshot()
{
    ReceiveSnapshot(LatestSnapshot);
}

void ASlitherWormPawn::BeginPlay()
{
    Super::BeginPlay();

    const FVector HeadLocation = GetActorLocation();
    const FVector HeadDirection = GetActorForwardVector();
    ApplyVisualTransform(HeadLocation, HeadDirection);

    if (const ENetMode NetMode
            = GetNetMode();
        NetMode == NM_DedicatedServer)
    {
        SetActorTickEnabled(false);
    }
    else
    {
        ReceiveSnapshot(LatestSnapshot);
    }
}

void ASlitherWormPawn::EndPlay(
    const EEndPlayReason::Type EndPlayReason)
{
    SnapshotBuffer.Reset();
    BufferedLifeId = 0;
    LastVisualUpdateFrame = MAX_uint64;
    LastRenderTime = -1.0;
    ResetInputState();

    Super::EndPlay(EndPlayReason);
}

void ASlitherWormPawn::Tick(
    const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    UpdateVisualState();
}

void ASlitherWormPawn::UpdateVisualState()
{
    const ENetMode NetMode = GetNetMode();

    if (NetMode == NM_DedicatedServer || LastVisualUpdateFrame == GFrameCounter)
    {
        return;
    }

    int32 SnapshotCount = SnapshotBuffer.Num();

    if (SnapshotCount == 0)
    {
        return;
    }

    const UWorld* ThisWorld = GetWorld();

    if (!ThisWorld)
    {
        return;
    }

    const ASlitherGameState* SlitherGameState
        = ThisWorld->GetGameState<ASlitherGameState>();

    if (!SlitherGameState)
    {
        return;
    }

    const double ServerNow = SlitherGameState->GetServerWorldTimeSeconds();
    const double TargetTime = ServerNow - FSlitherSettingsNetwork::ClientInterpolationDelay;
    const double RenderTime = FMath::Max(TargetTime, LastRenderTime);
    LastRenderTime = RenderTime;
    LastVisualUpdateFrame = GFrameCounter;

    while (SnapshotCount > 2 && SnapshotBuffer[1].ServerTime <= RenderTime)
    {
        SnapshotBuffer.RemoveAt(0, 1, EAllowShrinking::No);
        --SnapshotCount;
    }

    const FSlitherWormSnapshot& FirstSnapshot = SnapshotBuffer[0];

    if (SnapshotCount == 1 || RenderTime <= FirstSnapshot.ServerTime)
    {
        ApplyVisualTransform(FirstSnapshot.HeadLocation, FirstSnapshot.HeadDirection);
        return;
    }

    const FSlitherWormSnapshot& SecondSnapshot = SnapshotBuffer[1];

    if (RenderTime >= SecondSnapshot.ServerTime)
    {
        ApplyVisualTransform(SecondSnapshot.HeadLocation, SecondSnapshot.HeadDirection);
        return;
    }

    const double Interval = SecondSnapshot.ServerTime - FirstSnapshot.ServerTime;
    const double Alpha = (RenderTime - FirstSnapshot.ServerTime) / Interval;
    const FVector HeadLocation = FMath::Lerp(
        FirstSnapshot.HeadLocation, SecondSnapshot.HeadLocation, Alpha);
    const FRotator FirstRotation = FirstSnapshot.HeadDirection.Rotation();
    const FRotator SecondRotation = SecondSnapshot.HeadDirection.Rotation();
    const double YawDelta = FMath::FindDeltaAngleDegrees(
        FirstRotation.Yaw, SecondRotation.Yaw);
    const double HeadYaw = FirstRotation.Yaw + YawDelta * Alpha;
    const FRotator HeadRotation(0.0, HeadYaw, 0.0);
    const FVector HeadDirection = HeadRotation.Vector();

    ApplyVisualTransform(HeadLocation, HeadDirection);
}

void ASlitherWormPawn::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ASlitherWormPawn, LifeId);
    DOREPLIFETIME(ASlitherWormPawn, LatestSnapshot);
}
