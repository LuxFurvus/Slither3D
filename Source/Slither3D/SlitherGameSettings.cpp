
#include "SlitherGameSettings.h"
#include "SlitherGameSettingsTypes.h"
#include "SlitherSettingsValidation.h"


constexpr bool FSlitherGameSettings::HasValidMovementRelations()
{
    return FSlitherSettingsMovement::BoostSpeed
        > FSlitherSettingsMovement::BaseSpeed;
}

constexpr bool FSlitherGameSettings::HasValidGeometryRelations()
{
    constexpr double HeadRadius = FSlitherSettingsBody::HeadRadius;
    constexpr double BodySegmentRadius = FSlitherSettingsBody::BodySegmentRadius;
    constexpr double HeadDiameter = HeadRadius * 2.0;
    constexpr double BodyDiameter = BodySegmentRadius * 2.0;

    constexpr bool HeadFits =
        HeadDiameter < FSlitherSettingsArena::ArenaWidth
        && HeadDiameter < FSlitherSettingsArena::ArenaHeight;

    constexpr bool BodyFits =
        BodyDiameter < FSlitherSettingsArena::ArenaWidth
        && BodyDiameter < FSlitherSettingsArena::ArenaHeight;

    constexpr bool PathSpacingValid =
        FSlitherSettingsBody::PathSampleDistance
        <= FSlitherSettingsBody::SegmentSpacing;

    if (!HeadFits || !BodyFits || !PathSpacingValid)
    {
        return false;
    }

    for (const FSlitherFoodType& FoodType : FSlitherSettingsFood::FoodTypes)
    {
        const double FoodRadius = FoodType.Radius;
        const double FoodDiameter = FoodRadius * 2.0;

        const bool FoodFits =
            FoodDiameter < FSlitherSettingsArena::ArenaWidth
            && FoodDiameter < FSlitherSettingsArena::ArenaHeight;

        if (!FoodFits)
        {
            return false;
        }
    }

    return true;
}

constexpr bool FSlitherGameSettings::HasValidGrowthRelations()
{
    if (FSlitherSettingsGrowth::InitialMass > FSlitherSettingsGrowth::MaxMass
        || FSlitherSettingsGrowth::InitialElementCount
        > FSlitherSettingsGrowth::MaxElementCount)
    {
        return false;
    }

    constexpr double InitialElementCount = FSlitherSettingsGrowth::InitialElementCount;
    constexpr double MaxElementCount = FSlitherSettingsGrowth::MaxElementCount;
    constexpr double SegmentSpacing = FSlitherSettingsBody::SegmentSpacing;

    constexpr double InitialLength = (InitialElementCount - 1.0) * SegmentSpacing;
    constexpr double MaximumLength = (MaxElementCount - 1.0) * SegmentSpacing;

    constexpr double InitialMass = FSlitherSettingsGrowth::InitialMass;
    constexpr double MaxMass = FSlitherSettingsGrowth::MaxMass;
    constexpr double AdditionalMass = MaxMass - InitialMass;

    constexpr double AddedLength =
        AdditionalMass * FSlitherSettingsGrowth::LengthPerMassUnit;

    constexpr double LengthAtMaximumMass = InitialLength + AddedLength;

    const bool LimitsMatch = FSlitherSettingsValidation::IsNearlyEqual(
        LengthAtMaximumMass, MaximumLength, 0.01);

    return LimitsMatch;
}

constexpr bool FSlitherGameSettings::HasValidFoodRelations()
{
    return FSlitherSettingsFood::DeathFoodMassFraction <= 0.0f
        || FSlitherSettingsFood::MaxDeathFoodCount > 0;
}


static_assert(
    FSlitherSettingsValidation::IsInRange(
        FSlitherSettingsArena::ArenaWidth,
        1000.0,
        FSlitherSettingsValidation::MaximumDouble),
    "Arena.ArenaWidth must be finite and at least 1000.");

static_assert(
    FSlitherSettingsValidation::IsInRange(
        FSlitherSettingsArena::ArenaHeight,
        1000.0,
        FSlitherSettingsValidation::MaximumDouble),
    "Arena.ArenaHeight must be finite and at least 1000.");

static_assert(
    FSlitherSettingsValidation::IsInRange(
        FSlitherSettingsRespawn::RespawnDelay,
        0.001f,
        FSlitherSettingsValidation::MaximumFloat),
    "Respawn.RespawnDelay must be finite and at least 0.001 seconds.");

static_assert(
    FSlitherSettingsValidation::IsInRange(
        FSlitherSettingsNetwork::ServerSimulationRate,
        10.0f,
        FSlitherSettingsValidation::MaximumFloat),
    "Network.ServerSimulationRate must be finite and at least 10.");

static_assert(
    FSlitherSettingsValidation::IsInRange(
        FSlitherSettingsNetwork::InputSendRate,
        10.0f,
        FSlitherSettingsValidation::MaximumFloat),
    "Network.InputSendRate must be finite and at least 10.");

static_assert(
    FSlitherSettingsValidation::IsInRange(
        FSlitherSettingsNetwork::WormStatePublishRate,
        10.0f,
        FSlitherSettingsValidation::MaximumFloat),
    "Network.WormStatePublishRate must be finite and at least 10.");

static_assert(
    FSlitherSettingsValidation::IsInRange(
        FSlitherSettingsNetwork::ClientInterpolationDelay,
        0.1f,
        FSlitherSettingsValidation::MaximumFloat),
    "Network.ClientInterpolationDelay must be finite and at least 0.1 seconds.");

static_assert(
    FSlitherSettingsValidation::IsInRange(
        FSlitherSettingsMovement::BaseSpeed,
        100.0f,
        FSlitherSettingsValidation::MaximumFloat),
    "Movement.BaseSpeed must be finite and at least 100.");

static_assert(
    FSlitherSettingsValidation::IsInRange(
        FSlitherSettingsMovement::BoostSpeed,
        100.0f,
        FSlitherSettingsValidation::MaximumFloat),
    "Movement.BoostSpeed must be finite and at least 100.");

static_assert(
    FSlitherSettingsValidation::IsInRange(
        FSlitherSettingsMovement::MaxTurnRate,
        1.0f,
        FSlitherSettingsValidation::MaximumFloat),
    "Movement.MaxTurnRate must be finite and at least 1.");

static_assert(
    FSlitherSettingsValidation::IsInRange(
        FSlitherSettingsBody::HeadRadius,
        1.0f,
        FSlitherSettingsValidation::MaximumFloat),
    "Body.HeadRadius must be finite and at least 1.");

static_assert(
    FSlitherSettingsValidation::IsInRange(
        FSlitherSettingsBody::BodySegmentRadius,
        1.0f,
        FSlitherSettingsValidation::MaximumFloat),
    "Body.BodySegmentRadius must be finite and at least 1.");

static_assert(
    FSlitherSettingsValidation::IsInRange(
        FSlitherSettingsBody::SegmentSpacing,
        1.0f,
        FSlitherSettingsValidation::MaximumFloat),
    "Body.SegmentSpacing must be finite and at least 1.");

static_assert(
    FSlitherSettingsValidation::IsInRange(
        FSlitherSettingsBody::PathSampleDistance,
        1.0f,
        FSlitherSettingsValidation::MaximumFloat),
    "Body.PathSampleDistance must be finite and at least 1.");

static_assert(
    FSlitherSettingsValidation::IsInRange(
        FSlitherSettingsGrowth::LengthPerMassUnit,
        0.001f,
        FSlitherSettingsValidation::MaximumFloat),
    "Growth.LengthPerMassUnit must be finite and at least 0.001.");

static_assert(
    FSlitherSettingsValidation::IsInRange(
        FSlitherSettingsFood::DeathFoodMassFraction,
        0.001f,
        1.0f),
    "Food.DeathFoodMassFraction must be finite and between 0.001 and 1.");

static_assert(
    FSlitherSettingsValidation::IsInRange(
        FSlitherSettingsFood::DeathFoodLifetime,
        0.001f,
        FSlitherSettingsValidation::MaximumFloat),
    "Food.DeathFoodLifetime must be finite and at least 0.001 seconds.");

static_assert(
    FSlitherSettingsGrowth::InitialMass >= 1,
    "Growth.InitialMass must be at least 1.");

static_assert(
    FSlitherSettingsGrowth::MaxMass >= 1,
    "Growth.MaxMass must be at least 1.");

static_assert(
    FSlitherSettingsGrowth::InitialElementCount >= 2
        && FSlitherSettingsGrowth::InitialElementCount <= 128,
    "Growth.InitialElementCount must be between 2 and 128.");

static_assert(
    FSlitherSettingsGrowth::MaxElementCount >= 2
        && FSlitherSettingsGrowth::MaxElementCount <= 128,
    "Growth.MaxElementCount must be between 2 and 128.");

static_assert(
    FSlitherSettingsFood::NaturalFoodCount >= 0,
    "Food.NaturalFoodCount must be nonnegative.");

static_assert(
    FSlitherSettingsFood::MaxDeathFoodCount >= 0,
    "Food.MaxDeathFoodCount must be nonnegative.");

static_assert(
    FSlitherSettingsFood::HasValidFoodTypes(),
    "FoodTypes contain invalid values, duplicate nutrition, or invalid probabilities.");

static_assert(
    FSlitherGameSettings::HasValidMovementRelations(),
    "Movement.BoostSpeed must exceed Movement.BaseSpeed.");

static_assert(
    FSlitherGameSettings::HasValidGeometryRelations(),
    "Body.PathSampleDistance must not exceed SegmentSpacing; head, body, and food diameters must fit inside the arena.");

static_assert(
    FSlitherGameSettings::HasValidGrowthRelations(),
    "Growth initial values must not exceed maxima; maximum mass must produce maximum body length.");

static_assert(
    FSlitherGameSettings::HasValidFoodRelations(),
    "Food.MaxDeathFoodCount must be positive when DeathFoodMassFraction is positive.");
