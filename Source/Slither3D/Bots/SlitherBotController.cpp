#include "SlitherBotController.h"

#include "Slither3D/GameMode/SlitherFood.h"
#include "Slither3D/GameMode/SlitherFoodTypes.h"
#include "Slither3D/GameMode/SlitherWormSimulationTypes.h"
#include "Slither3D/Settings/SlitherGameSettingsTypes.h"
#include "Slither3D/SlitherArena.h"
#include "Slither3D/WormPawn/SlitherWormPawn.h"


ASlitherBotController::ASlitherBotController()
{
    bWantsPlayerState = true;
    bReplicates = false;
    PrimaryActorTick.bCanEverTick = false;
    PrimaryActorTick.bStartWithTickEnabled = false;
    bSetControlRotationFromPawnOrientation = false;
}

void ASlitherBotController::ResetForLife(
    const uint32 NewLifeId, const FVector& ForwardDirection)
{
    ActiveLifeId = NewLifeId;
    InputSequence = 0;
    TargetFood.Reset();
    TargetFoodId = 0;
    Obstacles.Reset();
    AimDirection = ForwardDirection;
    DecisionAccumulator = FSlitherSettingsBots::DecisionInterval;
    ProgressSeconds = 0.0;
    ProgressStartDistance = 0.0;
    BestProgressDistance = 0.0;
    EscapeSecondsRemaining = 0.0;
}

FVector ASlitherBotController::SelectGoal(
    const ASlitherWormPawn* WormPawn,
    const ASlitherArena* Arena,
    const TArray<FSlitherFoodCollisionEntry>& FoodEntries)
{
    const FVector HeadLocation = WormPawn->GetActorLocation();
    const FVector ForwardDirection = WormPawn->GetActorForwardVector();

    if (EscapeSecondsRemaining > 0.0)
    {
        return HeadLocation + ForwardDirection * FSlitherSettingsMovement::BaseSpeed;
    }

    ASlitherFood* NearestFood = nullptr;
    uint64 NearestFoodId = MAX_uint64;
    double NearestDistanceSquared = TNumericLimits<double>::Max();
    FVector Goal = HeadLocation;

    for (const FSlitherFoodCollisionEntry& Entry : FoodEntries)
    {
        ASlitherFood* Food = Entry.Food.Get();

        if (!Food)
        {
            continue;
        }

        const bool Available = Food->IsAvailable();

        if (!Available)
        {
            continue;
        }

        const double DistanceSquared = FVector::DistSquaredXY(HeadLocation, Entry.Location);

        if (DistanceSquared < NearestDistanceSquared
            || (DistanceSquared == NearestDistanceSquared && Entry.FoodId < NearestFoodId))
        {
            NearestFood = Food;
            NearestFoodId = Entry.FoodId;
            NearestDistanceSquared = DistanceSquared;
            Goal = Entry.Location;
        }
    }

    const ASlitherFood* PreviousFood = TargetFood.Get();

    if (NearestFood)
    {
        const double Distance = FMath::Sqrt(NearestDistanceSquared);

        if (PreviousFood != NearestFood)
        {
            TargetFood = NearestFood;
            TargetFoodId = NearestFoodId;
            ProgressSeconds = 0.0;
            ProgressStartDistance = Distance;
            BestProgressDistance = Distance;
        }
        else
        {
            BestProgressDistance = FMath::Min(BestProgressDistance, Distance);

            if (ProgressSeconds >= FSlitherSettingsBots::StuckInterval)
            {
                const double Progress = ProgressStartDistance - BestProgressDistance;

                if (Progress < FSlitherSettingsBody::HeadRadius)
                {
                    EscapeSecondsRemaining = FSlitherSettingsBots::EscapeDuration;
                    TargetFood.Reset();
                    TargetFoodId = 0;
                    Goal = HeadLocation + ForwardDirection * FSlitherSettingsMovement::BaseSpeed;
                }

                ProgressSeconds = 0.0;
                ProgressStartDistance = Distance;
                BestProgressDistance = Distance;
            }
        }
    }
    else
    {
        TargetFood.Reset();
        TargetFoodId = 0;
        ProgressSeconds = 0.0;
        const FBox2D Bounds = Arena->GetPlayableBounds();
        const FVector2D Center = Bounds.GetCenter();
        Goal = FVector(Center.X, Center.Y, HeadLocation.Z);
        const double CenterDistanceSquared = FVector::DistSquaredXY(HeadLocation, Goal);

        if (CenterDistanceSquared <= UE_SMALL_NUMBER)
        {
            Goal = HeadLocation + ForwardDirection * FSlitherSettingsMovement::BaseSpeed;
        }
    }

    return Goal;
}

void ASlitherBotController::GatherObstacles(
    const ASlitherWormPawn* WormPawn,
    const TArray<FSlitherWormStepState>& StepStates,
    const double ServerTime)
{
    Obstacles.Reset();
    const FVector HeadLocation = WormPawn->GetActorLocation();
    constexpr double Horizon = FSlitherSettingsBots::PredictionHorizon;
    constexpr double Clearance = FSlitherSettingsBots::ObstacleClearance;
    constexpr double OwnReach = FSlitherSettingsMovement::BaseSpeed * Horizon;
    constexpr double HeadReach = OwnReach + FSlitherSettingsMovement::BoostSpeed * Horizon
        + 2.0 * FSlitherSettingsBody::HeadRadius + Clearance;
    constexpr double BodyReach = OwnReach + FSlitherSettingsBody::HeadRadius
        + FSlitherSettingsBody::BodySegmentRadius + Clearance;

    for (const FSlitherWormStepState& State : StepStates)
    {
        const ASlitherWormPawn* OtherWorm = State.WormPawn.Get();

        if (!OtherWorm || OtherWorm == WormPawn)
        {
            continue;
        }

        const double HeadDistanceSquared = FVector::DistSquaredXY(
            HeadLocation, State.PreviousHeadLocation);

        if (HeadDistanceSquared <= HeadReach * HeadReach)
        {
            const FSlitherWormInputState& Input = OtherWorm->GetInputState();
            const double InputAge = ServerTime - Input.LastInputTime;
            const bool Boosting = Input.HasInput && Input.WantsBoost
                && InputAge >= 0.0 && InputAge <= FSlitherSettingsNetwork::InputTimeout;
            const double Speed = Boosting
                ? FSlitherSettingsMovement::BoostSpeed : FSlitherSettingsMovement::BaseSpeed;
            const FVector ForwardDirection = OtherWorm->GetActorForwardVector();
            FSlitherBotObstacle Head;
            Head.Location = State.PreviousHeadLocation;
            Head.Velocity = ForwardDirection * Speed;
            Head.Radius = 2.0 * FSlitherSettingsBody::HeadRadius + Clearance;
            Obstacles.Emplace(Head);
        }

        for (const FVector& Location : State.PreviousSegmentLocations)
        {
            const double DistanceSquared = FVector::DistSquaredXY(HeadLocation, Location);

            if (DistanceSquared <= BodyReach * BodyReach)
            {
                FSlitherBotObstacle Segment;
                Segment.Location = Location;
                Segment.Radius = FSlitherSettingsBody::HeadRadius
                    + FSlitherSettingsBody::BodySegmentRadius + Clearance;
                Obstacles.Emplace(Segment);
            }
        }
    }
}

double ASlitherBotController::GetClosestDistanceSquared(
    const FVector& Start, const FVector& End, const FVector& Point)
{
    const FVector Movement = End - Start;
    const double LengthSquared = Movement.SizeSquared2D();
    double Fraction = 0.0;

    if (LengthSquared > UE_SMALL_NUMBER)
    {
        const FVector Offset = Point - Start;
        const double Projection = Offset.X * Movement.X + Offset.Y * Movement.Y;
        Fraction = FMath::Clamp(Projection / LengthSquared, 0.0, 1.0);
    }

    const FVector ClosestPoint = Start + Movement * Fraction;
    const double DistanceSquared = FVector::DistSquaredXY(ClosestPoint, Point);
    return DistanceSquared;
}

FSlitherBotPrediction ASlitherBotController::PredictDirection(
    const ASlitherWormPawn* WormPawn,
    const FBox2D& Bounds,
    const FVector& Direction,
    const FVector& Goal,
    const double StepSeconds) const
{
    FVector Location = WormPawn->GetActorLocation();
    const FRotator InitialRotation = WormPawn->GetActorRotation();
    const FRotator TargetRotation = Direction.Rotation();
    double Yaw = InitialRotation.Yaw;
    double Elapsed = 0.0;
    FSlitherBotPrediction Result;
    Result.CollisionTime = FSlitherSettingsBots::PredictionHorizon + StepSeconds;
    Result.ClosestDistanceSquared = FVector::DistSquaredXY(Location, Goal);
    Result.FinalDistanceSquared = Result.ClosestDistanceSquared;
    constexpr double WallMargin = FSlitherSettingsBody::HeadRadius
        + FSlitherSettingsBots::ObstacleClearance;

    while (Elapsed < FSlitherSettingsBots::PredictionHorizon)
    {
        const double Remaining = FSlitherSettingsBots::PredictionHorizon - Elapsed;
        const double Duration = FMath::Min(StepSeconds, Remaining);
        double YawDelta = FMath::FindDeltaAngleDegrees(Yaw, TargetRotation.Yaw);

        if (YawDelta <= -180.0)
        {
            YawDelta = 180.0;
        }

        const double MaximumTurn = FSlitherSettingsMovement::MaxTurnRate * Duration;
        const double AppliedTurn = FMath::Clamp(YawDelta, -MaximumTurn, MaximumTurn);
        Yaw += AppliedTurn;
        const FRotator Rotation(0.0, Yaw, 0.0);
        const FVector ForwardDirection = Rotation.Vector();
        const double Distance = FSlitherSettingsMovement::BaseSpeed * Duration;
        const FVector NextLocation = Location + ForwardDirection * Distance;
        const bool HitWall = NextLocation.X <= Bounds.Min.X + WallMargin
            || NextLocation.X >= Bounds.Max.X - WallMargin
            || NextLocation.Y <= Bounds.Min.Y + WallMargin
            || NextLocation.Y >= Bounds.Max.Y - WallMargin;

        if (HitWall)
        {
            Result.CollisionTime = Elapsed;
            return Result;
        }

        for (const FSlitherBotObstacle& Obstacle : Obstacles)
        {
            const FVector ObstacleStart = Obstacle.Location + Obstacle.Velocity * Elapsed;
            const FVector ObstacleEnd = ObstacleStart + Obstacle.Velocity * Duration;
            const FVector RelativeStart = Location - ObstacleStart;
            const FVector RelativeEnd = NextLocation - ObstacleEnd;
            const double DistanceSquared = GetClosestDistanceSquared(
                RelativeStart, RelativeEnd, FVector::ZeroVector);
            const double RadiusSquared = Obstacle.Radius * Obstacle.Radius;
            const double StartDistanceSquared = RelativeStart.SizeSquared2D();
            const double EndDistanceSquared = RelativeEnd.SizeSquared2D();
            // Permit leaving the safety margin when already inside it.
            const bool MovingOut = StartDistanceSquared <= RadiusSquared
                && EndDistanceSquared > StartDistanceSquared;

            if (DistanceSquared <= RadiusSquared && !MovingOut)
            {
                Result.CollisionTime = Elapsed;
                return Result;
            }
        }

        const double GoalDistanceSquared = GetClosestDistanceSquared(Location, NextLocation, Goal);
        Result.ClosestDistanceSquared = FMath::Min(
            Result.ClosestDistanceSquared, GoalDistanceSquared);
        Location = NextLocation;
        Result.FinalDistanceSquared = FVector::DistSquaredXY(Location, Goal);
        Elapsed += Duration;
    }

    return Result;
}

FVector ASlitherBotController::ChooseDirection(
    const ASlitherWormPawn* WormPawn,
    const ASlitherArena* Arena,
    const FVector& Goal,
    const double StepSeconds) const
{
    const FVector HeadLocation = WormPawn->GetActorLocation();
    const FRotator CurrentRotation = WormPawn->GetActorRotation();
    const FBox2D Bounds = Arena->GetPlayableBounds();
    FVector GoalDirection = Goal - HeadLocation;
    GoalDirection.Z = 0.0;
    const bool HasGoalDirection = GoalDirection.Normalize();

    if (!HasGoalDirection)
    {
        GoalDirection = WormPawn->GetActorForwardVector();
    }

    const double Offsets[] = {0.0, 45.0, -45.0, 90.0, -90.0, 180.0};
    FVector BestDirection = GoalDirection;
    FSlitherBotPrediction BestPrediction = PredictDirection(
        WormPawn, Bounds, BestDirection, Goal, StepSeconds);
    const FRotator GoalRotation = GoalDirection.Rotation();
    const double GoalTurn = FMath::FindDeltaAngleDegrees(CurrentRotation.Yaw, GoalRotation.Yaw);
    double BestTurn = FMath::Abs(GoalTurn);

    for (const double Offset : Offsets)
    {
        const FRotator CandidateRotation(0.0, CurrentRotation.Yaw + Offset, 0.0);
        const FVector CandidateDirection = CandidateRotation.Vector();
        const FSlitherBotPrediction Prediction = PredictDirection(
            WormPawn, Bounds, CandidateDirection, Goal, StepSeconds);
        const double Turn = FMath::Abs(Offset);
        const bool Safe = Prediction.CollisionTime > FSlitherSettingsBots::PredictionHorizon;
        const bool BestSafe = BestPrediction.CollisionTime > FSlitherSettingsBots::PredictionHorizon;
        const bool EqualSafety = Safe == BestSafe
            && (Safe || Prediction.CollisionTime == BestPrediction.CollisionTime);
        constexpr double CaptureDistanceSquared = FSlitherSettingsBody::HeadRadius
            * FSlitherSettingsBody::HeadRadius;
        // Prefer collecting food along the arc; otherwise compare its endpoint.
        const double Score = Prediction.ClosestDistanceSquared <= CaptureDistanceSquared
            ? 0.0 : Prediction.FinalDistanceSquared;
        const double BestScore = BestPrediction.ClosestDistanceSquared <= CaptureDistanceSquared
            ? 0.0 : BestPrediction.FinalDistanceSquared;
        const bool BetterProgress = Score < BestScore;
        const bool EqualProgress = Score == BestScore;
        const bool PreferCandidate = (Safe && !BestSafe)
            || (!Safe && !BestSafe && Prediction.CollisionTime > BestPrediction.CollisionTime)
            || (EqualSafety && (BetterProgress || (EqualProgress && Turn < BestTurn)));

        if (PreferCandidate)
        {
            BestDirection = CandidateDirection;
            BestPrediction = Prediction;
            BestTurn = Turn;
        }
    }

    return BestDirection;
}

void ASlitherBotController::UpdateBotInput(
    const ASlitherArena* Arena,
    const TArray<FSlitherFoodCollisionEntry>& FoodEntries,
    const TArray<FSlitherWormStepState>& StepStates,
    const double StepSeconds,
    const double ServerTime)
{
    const bool Authority = HasAuthority();

    if (!Authority || !Arena || StepSeconds <= 0.0 || ServerTime < 0.0)
    {
        return;
    }

    APawn* ControlledPawn = GetPawn();
    const ASlitherWormPawn* WormPawn = Cast<ASlitherWormPawn>(ControlledPawn);

    if (!WormPawn)
    {
        return;
    }

    const bool LifeActive = WormPawn->HasActiveLife();

    if (!LifeActive)
    {
        return;
    }

    const uint32 LifeId = WormPawn->GetLifeId();

    if (ActiveLifeId != LifeId)
    {
        const FVector ForwardDirection = WormPawn->GetActorForwardVector();
        ResetForLife(LifeId, ForwardDirection);
    }

    DecisionAccumulator += StepSeconds;
    ProgressSeconds += StepSeconds;
    const bool WasEscaping = EscapeSecondsRemaining > 0.0;
    EscapeSecondsRemaining = FMath::Max(0.0, EscapeSecondsRemaining - StepSeconds);
    const bool EscapeEnded = WasEscaping && EscapeSecondsRemaining <= 0.0;
    const ASlitherFood* CurrentFood = TargetFood.Get();
    bool TargetAvailable = false;

    if (CurrentFood)
    {
        TargetAvailable = CurrentFood->IsAvailable();
    }

    const bool TargetLost = !WasEscaping && TargetFoodId > 0 && !TargetAvailable;

    if (DecisionAccumulator >= FSlitherSettingsBots::DecisionInterval || TargetLost || EscapeEnded)
    {
        DecisionAccumulator = 0.0;
        const FVector Goal = SelectGoal(WormPawn, Arena, FoodEntries);
        GatherObstacles(WormPawn, StepStates, ServerTime);
        AimDirection = ChooseDirection(WormPawn, Arena, Goal, StepSeconds);
    }

    ++InputSequence;
    WormPawn->SubmitInput(LifeId, InputSequence, AimDirection, false, ServerTime);
}
