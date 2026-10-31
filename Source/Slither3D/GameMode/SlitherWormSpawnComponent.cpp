
#include "SlitherWormSpawnComponent.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Controller.h"
#include "Misc/AssertionMacros.h"

#include "Slither3D/SlitherArena.h"
#include "Slither3D/WormPawn/SlitherWormPawn.h"
#include "Slither3D/Settings/SlitherGameSettingsTypes.h"


USlitherWormSpawnComponent::USlitherWormSpawnComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    PrimaryComponentTick.bStartWithTickEnabled = false;

    FixedSpawnOffsets.Emplace(-500.0, -500.0);
    FixedSpawnOffsets.Emplace(0.0, -500.0);
    FixedSpawnOffsets.Emplace(500.0, -500.0);
    FixedSpawnOffsets.Emplace(-500.0, 0.0);
    FixedSpawnOffsets.Emplace(500.0, 0.0);
    FixedSpawnOffsets.Emplace(-500.0, 500.0);
    FixedSpawnOffsets.Emplace(0.0, 500.0);
    FixedSpawnOffsets.Emplace(500.0, 500.0);

    const int32 SpawnOffsetCount = FixedSpawnOffsets.Num();
    check(SpawnOffsetCount == SpawnSlotCount);

    SpawnSlotPawns.SetNum(SpawnSlotCount);
}

TOptional<TPair<FTransform, int32>> USlitherWormSpawnComponent::TryGetSpawnTransform(
    const ASlitherArena* Arena)
{
    const int32 SpawnOffsetCount = FixedSpawnOffsets.Num();
    check(SpawnOffsetCount == SpawnSlotCount);

    const int32 SpawnPawnCount = SpawnSlotPawns.Num();
    check(SpawnPawnCount == SpawnSlotCount);

    if (!Arena)
    {
        return {};
    }

    const FVector ArenaLocation = Arena->GetActorLocation();
    const double GameplayPlaneZ = Arena->GetWormHeadPlaneZ();

    constexpr double HeadRadius = FSlitherSettingsBody::HeadRadius;
    check(HeadRadius > 0.0);

    constexpr double MinimumHeadSeparation = HeadRadius * 2.0;
    constexpr double MinimumSeparationSquared
        = MinimumHeadSeparation * MinimumHeadSeparation;

    UWorld* ThisWorld = GetWorld();
    check(ThisWorld);

    TArray<ASlitherWormPawn*> ExistingWormPawns;

    for (TActorIterator<ASlitherWormPawn> PawnIterator(ThisWorld);
        PawnIterator; ++PawnIterator)
    {
        if (ASlitherWormPawn* WormPawn = *PawnIterator)
        {
            ExistingWormPawns.Emplace(WormPawn);
        }
    }

    for (int32 SpawnSlotIndex = 0;
        SpawnSlotIndex < SpawnSlotCount; ++SpawnSlotIndex)
    {
        const ASlitherWormPawn* SlotPawn
            = SpawnSlotPawns[SpawnSlotIndex].Get();

        if (SlotPawn)
        {
            continue;
        }

        const FVector2D SpawnOffset = FixedSpawnOffsets[SpawnSlotIndex];
        const FVector2D SpawnCenter(
            ArenaLocation.X + SpawnOffset.X,
            ArenaLocation.Y + SpawnOffset.Y);

        const bool CanPlaceHead
            = Arena->CanPlaceCircle(SpawnCenter, HeadRadius);
        check(CanPlaceHead);

        bool SpawnPositionIsFree = true;

        for (ASlitherWormPawn* WormPawn : ExistingWormPawns)
        {
            const FVector HeadLocation = WormPawn->GetActorLocation();

            const FVector2D HeadCenter(HeadLocation.X, HeadLocation.Y);
            const FVector2D HeadDelta = SpawnCenter - HeadCenter;

            if (const double SeparationSquared = HeadDelta.SizeSquared();
                SeparationSquared <= MinimumSeparationSquared)
            {
                SpawnPositionIsFree = false;
                break;
            }
        }

        if (!SpawnPositionIsFree)
        {
            continue;
        }

        const FVector SpawnLocation(
            SpawnCenter.X, SpawnCenter.Y, GameplayPlaneZ);
        const FTransform SpawnTransform(
            FRotator::ZeroRotator, SpawnLocation, FVector::OneVector);
        const TPair<FTransform, int32> SpawnResult(
            SpawnTransform, SpawnSlotIndex);
        const TOptional<TPair<FTransform, int32>> OptionalSpawnResult(
            SpawnResult);

        return OptionalSpawnResult;
    }

    return {};
}

ASlitherWormPawn* USlitherWormSpawnComponent::SpawnWorm(
    AController* NewPlayer,
    UClass* PawnClass,
    const FTransform& SpawnTransform)
{
    const AActor* OwnerActor = GetOwner();
    check(OwnerActor);

    const bool HasServerAuthority = OwnerActor->HasAuthority();
    check(HasServerAuthority);

    check(NewPlayer);

    UWorld* ThisWorld = GetWorld();
    check(ThisWorld);

    check(PawnClass);

    UClass* WormPawnClass = ASlitherWormPawn::StaticClass();
    const bool PawnClassIsWorm = PawnClass->IsChildOf(WormPawnClass);
    check(PawnClassIsWorm);

    FActorSpawnParameters SpawnParameters;
    SpawnParameters.Owner = NewPlayer;
    SpawnParameters.SpawnCollisionHandlingOverride
        = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    ASlitherWormPawn* SpawnedPawn = ThisWorld->SpawnActor<ASlitherWormPawn>(
        PawnClass, SpawnTransform, SpawnParameters);
    check(SpawnedPawn);

    return SpawnedPawn;
}

void USlitherWormSpawnComponent::RegisterSpawnSlotPawn(
    const int32 SpawnSlotIndex,
    ASlitherWormPawn* WormPawn)
{
    const int32 SpawnPawnCount = SpawnSlotPawns.Num();
    check(SpawnSlotIndex >= 0 && SpawnSlotIndex < SpawnPawnCount);
    check(WormPawn);

    SpawnSlotPawns[SpawnSlotIndex] = WormPawn;
}

void USlitherWormSpawnComponent::UnregisterSpawnSlotPawn(
    const ASlitherWormPawn* WormPawn)
{
    if (!WormPawn)
    {
        return;
    }

    for (TWeakObjectPtr<ASlitherWormPawn>& PawnReference : SpawnSlotPawns)
    {
        const ASlitherWormPawn* SlotPawn = PawnReference.Get();

        if (SlotPawn == WormPawn)
        {
            PawnReference.Reset();
        }
    }
}

const TArray<TWeakObjectPtr<ASlitherWormPawn>>&
USlitherWormSpawnComponent::GetSpawnSlotPawns() const
{
    return SpawnSlotPawns;
}
