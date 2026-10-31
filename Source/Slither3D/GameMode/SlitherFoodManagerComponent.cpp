
#include "SlitherFoodManagerComponent.h"

#include "Engine/World.h"
#include "Misc/AssertionMacros.h"

#include "Slither3D/Food/SlitherFood.h"
#include "Slither3D/Settings/SlitherGameSettingsTypes.h"
#include "Slither3D/Slither3D.h"
#include "Slither3D/SlitherArena.h"
#include "Slither3D/SlitherPlayerState.h"
#include "Slither3D/WormPawn/SlitherBodyComponent.h"
#include "Slither3D/WormPawn/SlitherWormPawn.h"


USlitherFoodManagerComponent::USlitherFoodManagerComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    SetIsReplicatedByDefault(false);
}

bool USlitherFoodManagerComponent::HasServerAuthority() const
{
    const AActor* OwnerActor = GetOwner();

    if (!OwnerActor)
    {
        return false;
    }

    const bool Authority = OwnerActor->HasAuthority();
    return Authority;
}

UClass* USlitherFoodManagerComponent::GetRequiredFoodClass() const
{
    UClass* AssignedFoodClass = FoodClass.Get();

    checkf(AssignedFoodClass,
        TEXT("Assign BP_SlitherFood to FoodClass on FoodManagerComponent in BP_SlitherGameMode."));

    return AssignedFoodClass;
}

void USlitherFoodManagerComponent::RegisterFood(
    ASlitherFood* Food,
    const bool NaturalFood)
{
    if (!Food || EndingPlay)
    {
        return;
    }

    const bool Authority = HasServerAuthority();
    const bool Available = Food->IsAvailable();

    if (!Authority || !Available)
    {
        return;
    }

    const uint64 FoodId = Food->GetFoodId();
    Foods.Add(FoodId, Food);

    if (NaturalFood)
    {
        NaturalFoodIds.Add(FoodId);
    }
}

void USlitherFoodManagerComponent::UnregisterFood(const uint64 FoodId)
{
    const bool Authority = HasServerAuthority();

    if (!Authority || EndingPlay)
    {
        return;
    }

    Foods.Remove(FoodId);
    NaturalFoodIds.Remove(FoodId);
}

void USlitherFoodManagerComponent::RemoveUnavailableFood()
{
    for (auto FoodIterator = Foods.CreateIterator(); FoodIterator; ++FoodIterator)
    {
        const TWeakObjectPtr<ASlitherFood>& FoodReference = FoodIterator.Value();
        const ASlitherFood* Food = FoodReference.Get();
        bool Available = false;

        if (Food)
        {
            Available = Food->IsAvailable();
        }

        if (!Available)
        {
            const uint64 FoodId = FoodIterator.Key();
            NaturalFoodIds.Remove(FoodId);
            FoodIterator.RemoveCurrent();
        }
    }
}

void USlitherFoodManagerComponent::LogCounts()
{
#if !UE_BUILD_SHIPPING
    if (!LogFoodCounts)
    {
        return;
    }

    const int32 NaturalCount = NaturalFoodIds.Num();
    const int32 TotalCount = Foods.Num();

    if (NaturalCount != LastLoggedNaturalCount || TotalCount != LastLoggedTotalCount)
    {
        UE_LOG(SlitherLog, Log, TEXT("Food: natural=%d total=%d"), NaturalCount, TotalCount);
        LastLoggedNaturalCount = NaturalCount;
        LastLoggedTotalCount = TotalCount;
    }
#endif
}

int32 USlitherFoodManagerComponent::ChooseNaturalNutrition()
{
    const float Roll = FMath::FRand();
    float CumulativeProbability = 0.0f;

    for (const FSlitherFoodType& FoodType : FSlitherSettingsFood::FoodTypes)
    {
        CumulativeProbability += FoodType.SpawnProbability;

        if (Roll < CumulativeProbability)
        {
            return FoodType.Nutrition;
        }
    }

    constexpr int32 LastIndex = UE_ARRAY_COUNT(FSlitherSettingsFood::FoodTypes) - 1;
    return FSlitherSettingsFood::FoodTypes[LastIndex].Nutrition;
}

bool USlitherFoodManagerComponent::CanPlaceFood(
    const ASlitherArena* Arena,
    const FVector2D& Center,
    const double Radius,
    const TArray<TWeakObjectPtr<ASlitherWormPawn>>& WormPawns)
{
    const bool InsideArena = Arena->CanPlaceCircle(Center, Radius);

    if (!InsideArena)
    {
        return false;
    }

    for (const TWeakObjectPtr<ASlitherWormPawn>& PawnReference : WormPawns)
    {
        const ASlitherWormPawn* WormPawn = PawnReference.Get();

        if (!WormPawn)
        {
            continue;
        }

        const bool BeingDestroyed = WormPawn->IsActorBeingDestroyed();
        const uint32 LifeId = WormPawn->GetLifeId();

        if (BeingDestroyed || LifeId == 0)
        {
            continue;
        }

        const FVector HeadLocation = WormPawn->GetActorLocation();
        const FVector2D HeadCenter(HeadLocation.X, HeadLocation.Y);
        const FVector2D HeadDelta = Center - HeadCenter;
        const double HeadDistanceSquared = HeadDelta.SizeSquared();
        const double HeadSeparation = Radius + FSlitherSettingsBody::HeadRadius;

        if (HeadDistanceSquared <= HeadSeparation * HeadSeparation)
        {
            return false;
        }

        const USlitherBodyComponent* BodyComponent = WormPawn->GetBodyComponent();

        if (!BodyComponent)
        {
            continue;
        }

        const TArray<FVector>& Segments = BodyComponent->GetServerSegmentLocations();
        const double BodySeparation = Radius + FSlitherSettingsBody::BodySegmentRadius;

        for (const FVector& Segment : Segments)
        {
            const FVector2D SegmentCenter(Segment.X, Segment.Y);
            const FVector2D SegmentDelta = Center - SegmentCenter;
            const double SegmentDistanceSquared = SegmentDelta.SizeSquared();

            if (SegmentDistanceSquared <= BodySeparation * BodySeparation)
            {
                return false;
            }
        }
    }

    return true;
}

bool USlitherFoodManagerComponent::TryFindFoodContact(
    const FVector& PreviousHeadLocation,
    const FVector& CurrentHeadLocation,
    const FVector& FoodLocation,
    const double Radius,
    double& OutContactAlpha)
{
    const FVector2D Offset(
        PreviousHeadLocation.X - FoodLocation.X,
        PreviousHeadLocation.Y - FoodLocation.Y);
    const FVector2D Movement(
        CurrentHeadLocation.X - PreviousHeadLocation.X,
        CurrentHeadLocation.Y - PreviousHeadLocation.Y);
    const double OffsetSquared = Offset.SizeSquared();
    const double C = OffsetSquared - Radius * Radius;

    if (C <= 0.0)
    {
        OutContactAlpha = 0.0;
        return true;
    }

    const double A = Movement.SizeSquared();

    if (A <= 0.0)
    {
        return false;
    }

    const double OffsetDotMovement = FVector2D::DotProduct(Offset, Movement);
    const double B = 2.0 * OffsetDotMovement;
    const double Discriminant = B * B - 4.0 * A * C;

    if (Discriminant < 0.0)
    {
        return false;
    }

    const double Root = FMath::Sqrt(Discriminant);
    const double Alpha = (-B - Root) / (2.0 * A);

    if (Alpha < 0.0 || Alpha > 1.0)
    {
        return false;
    }

    OutContactAlpha = Alpha;
    return true;
}

bool USlitherFoodManagerComponent::CompareContacts(
    const FSlitherFoodContact& First,
    const FSlitherFoodContact& Second)
{
    if (First.ContactAlpha != Second.ContactAlpha)
    {
        return First.ContactAlpha < Second.ContactAlpha;
    }

    if (First.PlayerId != Second.PlayerId)
    {
        return First.PlayerId < Second.PlayerId;
    }

    return First.FoodId < Second.FoodId;
}

void USlitherFoodManagerComponent::BeginPlay()
{
    Super::BeginPlay();
    GetRequiredFoodClass();
}

void USlitherFoodManagerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    EndingPlay = true;
    Foods.Reset();
    NaturalFoodIds.Reset();
    Super::EndPlay(EndPlayReason);
}

ASlitherFood* USlitherFoodManagerComponent::SpawnFood(
    const int32 Nutrition,
    const FVector& Location,
    const bool NaturalFood)
{
    const bool Authority = HasServerAuthority();

    if (!Authority || EndingPlay || Nutrition <= 0)
    {
        return nullptr;
    }

    UWorld* ThisWorld = GetWorld();

    if (!ThisWorld)
    {
        return nullptr;
    }

    const FTransform SpawnTransform(
        FRotator::ZeroRotator, Location, FVector::OneVector);
    UClass* AssignedFoodClass = GetRequiredFoodClass();
    ASlitherFood* Food = ThisWorld->SpawnActorDeferred<ASlitherFood>(
        AssignedFoodClass, SpawnTransform, nullptr, nullptr,
        ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

    if (!Food)
    {
        return nullptr;
    }

    const uint64 FoodId = NextFoodId;
    ++NextFoodId;

    if (NextFoodId == 0)
    {
        ++NextFoodId;
    }

    Food->InitializeFood(Nutrition, FoodId, this);
    Food->FinishSpawning(SpawnTransform);

    const bool Available = Food->IsAvailable();

    if (!Available)
    {
        Food->Destroy();
        return nullptr;
    }

    RegisterFood(Food, NaturalFood);
    return Food;
}

void USlitherFoodManagerComponent::CollectFood(
    const TArray<FSlitherWormStepState>& StepStates)
{
    const bool Authority = HasServerAuthority();

    if (!Authority || EndingPlay)
    {
        return;
    }

    RemoveUnavailableFood();
    TArray<FSlitherFoodContact> Contacts;

    for (const auto& FoodEntry : Foods)
    {
        ASlitherFood* Food = FoodEntry.Value.Get();

        if (!Food)
        {
            continue;
        }

        const int32 Nutrition = Food->GetNutrition();
        const FVector FoodLocation = Food->GetActorLocation();
        double FoodRadius = 0.0;
        FLinearColor FoodColor;
        ASlitherFood::CalculateAppearance(Nutrition, FoodRadius, FoodColor);
        const double ContactRadius = FSlitherSettingsBody::HeadRadius + FoodRadius;

        for (const FSlitherWormStepState& StepState : StepStates)
        {
            double ContactAlpha = 0.0;
            const bool ContactFound = TryFindFoodContact(
                StepState.PreviousHeadLocation, StepState.CurrentHeadLocation,
                FoodLocation, ContactRadius, ContactAlpha);

            if (!ContactFound)
            {
                continue;
            }

            FSlitherFoodContact Contact;
            Contact.Food = Food;
            Contact.WormPawn = StepState.WormPawn;
            Contact.PlayerState = StepState.PlayerState;
            Contact.LifeId = StepState.LifeId;
            Contact.PlayerId = StepState.PlayerId;
            Contact.FoodId = FoodEntry.Key;
            Contact.ContactAlpha = ContactAlpha;
            Contacts.Add(Contact);
        }
    }

    Contacts.Sort(&USlitherFoodManagerComponent::CompareContacts);

    for (const FSlitherFoodContact& Contact : Contacts)
    {
        ASlitherFood* Food = Contact.Food.Get();
        const ASlitherWormPawn* WormPawn = Contact.WormPawn.Get();
        ASlitherPlayerState* PlayerState = Contact.PlayerState.Get();

        if (!Food || !WormPawn || !PlayerState)
        {
            continue;
        }

        const bool PawnBeingDestroyed = WormPawn->IsActorBeingDestroyed();
        const uint32 LifeId = WormPawn->GetLifeId();
        const AController* Controller = WormPawn->GetController();
        const ASlitherPlayerState* CurrentPlayerState =
            WormPawn->GetPlayerState<ASlitherPlayerState>();
        const uint32 PlayerLifeId = PlayerState->GetLifeId();
        const bool PlayerBeingDestroyed = PlayerState->IsActorBeingDestroyed();

        if (PawnBeingDestroyed || PlayerBeingDestroyed || !Controller
            || LifeId != Contact.LifeId || PlayerLifeId != Contact.LifeId
            || CurrentPlayerState != PlayerState)
        {
            continue;
        }

        int32 AcceptedMass = 0;
        const bool FoodConsumed = Food->TryConsumeBy(PlayerState, AcceptedMass);

        if (!FoodConsumed)
        {
            continue;
        }

#if !UE_BUILD_SHIPPING
        if (LogConsumption)
        {
            const int32 Mass = PlayerState->GetMass();
            UE_LOG(SlitherLog, Log,
                TEXT("Food=%llu Player=%d Life=%u AddedMass=%d Mass=%d"),
                Contact.FoodId, Contact.PlayerId, Contact.LifeId, AcceptedMass, Mass);
        }
#endif
    }
}

void USlitherFoodManagerComponent::ReplenishNaturalFood(
    const ASlitherArena* Arena,
    const TArray<TWeakObjectPtr<ASlitherWormPawn>>& WormPawns)
{
    const bool Authority = HasServerAuthority();

    if (!Authority || EndingPlay || !Arena)
    {
        return;
    }

    RemoveUnavailableFood();

    const int32 NaturalCount = NaturalFoodIds.Num();
    const int32 MissingCount = FSlitherSettingsFood::NaturalFoodCount - NaturalCount;
    const int32 SpawnBudget = FMath::Min(
        MissingCount, FSlitherSettingsFood::MaxNaturalFoodSpawnsPerSubstep);
    const FBox2D Bounds = Arena->GetPlayableBounds();
    const FVector ArenaLocation = Arena->GetActorLocation();

    for (int32 SpawnIndex = 0; SpawnIndex < SpawnBudget; ++SpawnIndex)
    {
        const int32 Nutrition = ChooseNaturalNutrition();
        double Radius = 0.0;
        FLinearColor Color;
        ASlitherFood::CalculateAppearance(Nutrition, Radius, Color);
        const double MinimumX = Bounds.Min.X + Radius;
        const double MaximumX = Bounds.Max.X - Radius;
        const double MinimumY = Bounds.Min.Y + Radius;
        const double MaximumY = Bounds.Max.Y - Radius;

        if (MinimumX > MaximumX || MinimumY > MaximumY)
        {
            continue;
        }

        for (int32 Attempt = 0;
            Attempt < FSlitherSettingsFood::MaxPlacementAttemptsPerFood; ++Attempt)
        {
            const double X = FMath::FRandRange(MinimumX, MaximumX);
            const double Y = FMath::FRandRange(MinimumY, MaximumY);
            const FVector2D Center(X, Y);
            const bool CanPlace = CanPlaceFood(Arena, Center, Radius, WormPawns);

            if (!CanPlace)
            {
                continue;
            }

            const FVector Location(X, Y, ArenaLocation.Z + Radius);
            SpawnFood(Nutrition, Location, true);
            break;
        }
    }

    LogCounts();
}

int32 USlitherFoodManagerComponent::GetNaturalFoodCount() const
{
    const int32 Count = NaturalFoodIds.Num();
    return Count;
}

int32 USlitherFoodManagerComponent::GetTotalFoodCount() const
{
    const int32 Count = Foods.Num();
    return Count;
}
