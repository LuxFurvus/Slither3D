
#include "SlitherWormVisualComponent.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineGlobals.h"

#include "Slither3D/SlitherGameState.h"
#include "Slither3D/Settings/SlitherGameSettingsTypes.h"


USlitherWormVisualComponent::USlitherWormVisualComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PrePhysics;
    SetIsReplicatedByDefault(false);
}

void USlitherWormVisualComponent::BeginPlay()
{
    Super::BeginPlay();

    const AActor* OwnerActor = GetOwner();
    check(OwnerActor);
    const ENetMode NetMode = OwnerActor->GetNetMode();

    if (NetMode == NM_DedicatedServer)
    {
        SetComponentTickEnabled(false);
    }
}

void USlitherWormVisualComponent::EndPlay(
    const EEndPlayReason::Type EndPlayReason)
{
    ResetForLife(0);

    Super::EndPlay(EndPlayReason);
}

void USlitherWormVisualComponent::TickComponent(
    const float DeltaSeconds,
    const ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaSeconds, TickType, ThisTickFunction);

    UpdateVisualState();
}

void USlitherWormVisualComponent::InitializeVisualComponents(
    USceneComponent* InWormRoot,
    UStaticMeshComponent* InHeadMesh)
{
    check(InWormRoot);
    check(InHeadMesh);

    WormRoot = InWormRoot;
    HeadMesh = InHeadMesh;
}

void USlitherWormVisualComponent::InitializeVisualState()
{
    const AActor* OwnerActor = GetOwner();
    check(OwnerActor);

    const FVector HeadLocation = OwnerActor->GetActorLocation();
    const FVector HeadDirection = OwnerActor->GetActorForwardVector();
    ApplyVisualTransform(HeadLocation, HeadDirection);
}

void USlitherWormVisualComponent::ApplyVisualTransform(
    const FVector& HeadLocation,
    const FVector& HeadDirection) const
{
    const FRotator HeadRotation = HeadDirection.Rotation();
    WormRoot->SetWorldLocationAndRotation(
        HeadLocation, HeadRotation, false, nullptr, ETeleportType::None);
}

FVector USlitherWormVisualComponent::GetVisualHeadLocation() const
{
    const UStaticMeshComponent* HeadMeshPointer
        = HeadMesh.Get();
    check(HeadMeshPointer);

    const FVector VisualHeadLocation
        = HeadMeshPointer->GetComponentLocation();

    return VisualHeadLocation;
}

void USlitherWormVisualComponent::ResetForLife(
    const uint32 LifeId)
{
    if (BufferedLifeId != LifeId)
    {
        SnapshotBuffer.Reset();
        BufferedLifeId = LifeId;
        LastVisualUpdateFrame = MAX_uint64;
        LastRenderTime = -1.0;
    }
}

bool USlitherWormVisualComponent::TryBufferSnapshot(
    const FSlitherWormSnapshot& Snapshot)
{
    ResetForLife(Snapshot.LifeId);

    const int32 SnapshotCount = SnapshotBuffer.Num();

    if (SnapshotCount > 0)
    {
        const FSlitherWormSnapshot& LastSnapshot = SnapshotBuffer[SnapshotCount - 1];
        const uint32 FrameDelta = Snapshot.SimulationFrame - LastSnapshot.SimulationFrame;

        if (FrameDelta == 0 || FrameDelta > 0x7FFFFFFFu
            || Snapshot.ServerTime <= LastSnapshot.ServerTime)
        {
            return false;
        }
    }

    SnapshotBuffer.Add(Snapshot);

    const int32 NewCount = SnapshotBuffer.Num();
    const int32 ExcessCount = NewCount - FSlitherSettingsNetwork::MaxSnapshotCount;

    if (ExcessCount > 0)
    {
        SnapshotBuffer.RemoveAt(0, ExcessCount, EAllowShrinking::No);
    }

    if (SnapshotCount == 0)
    {
        ApplyVisualTransform(Snapshot.HeadLocation, Snapshot.HeadDirection);
    }

    return true;
}

void USlitherWormVisualComponent::UpdateVisualState()
{
    const AActor* OwnerActor = GetOwner();
    check(OwnerActor);
    const ENetMode NetMode = OwnerActor->GetNetMode();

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

