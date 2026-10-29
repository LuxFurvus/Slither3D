
#pragma once

struct FSlitherFoodType;

USTRUCT(BlueprintType)
struct FSlitherSettingsArena
{
    GENERATED_BODY()
public:

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FVector2D ArenaSize = FVector2D(12000.0, 12000.0);
};

USTRUCT(BlueprintType)
struct FSlitherRespawnSettings
{
    GENERATED_BODY()
public:

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Respawn", meta = (ClampMin = "0.0", Units = "s"))
    float RespawnDelay = 3.0f;
};

USTRUCT(BlueprintType)
struct FSlitherSettingsNetwork
{
    GENERATED_BODY()
public:

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Network", meta = (ClampMin = "0.0", Units = "Hz"))
    float ServerSimulationRate = 30.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Network", meta = (ClampMin = "0.0", Units = "Hz"))
    float InputSendRate = 20.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Network", meta = (ClampMin = "0.0", Units = "Hz"))
    float WormStatePublishRate = 20.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Network", meta = (ClampMin = "0.0", Units = "s"))
    float ClientInterpolationDelay = 0.1f;
};

USTRUCT(BlueprintType)
struct FSlitherSettingsMovement
{
    GENERATED_BODY()
public:

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Movement", meta = (ClampMin = "0.0", Units = "cm/s"))
    float BaseSpeed = 600.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Movement", meta = (ClampMin = "0.0", Units = "cm/s"))
    float BoostSpeed = 900.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Movement", meta = (ClampMin = "0.0", Units = "deg/s"))
    float MaxTurnRate = 180.0f;
};

USTRUCT(BlueprintType)
struct FSlitherSettingsBody
{
    GENERATED_BODY()
public:

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Geometry", meta = (ClampMin = "0.0", Units = "cm"))
    float HeadRadius = 32.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Geometry", meta = (ClampMin = "0.0", Units = "cm"))
    float BodySegmentRadius = 28.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Geometry", meta = (ClampMin = "0.0", Units = "cm"))
    float SegmentSpacing = 50.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Geometry", meta = (ClampMin = "0.0", Units = "cm"))
    float PathSampleDistance = 25.0f;
};

USTRUCT(BlueprintType)
struct FSlitherSettingsGrowth
{
    GENERATED_BODY()
public:

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Growth", meta = (ClampMin = "1"))
    int32 InitialMass = 100;

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Growth", meta = (ClampMin = "2"))
    int32 InitialElementCount = 8;

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Growth", meta = (ClampMin = "2"))
    int32 MaxElementCount = 128;

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Growth", meta = (ClampMin = "0.0", Units = "cm"))
    float LengthPerMass = 5.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Growth", meta = (ClampMin = "1"))
    int32 MaxMass = 1300;
};

USTRUCT(BlueprintType)
struct FSlitherSettingsFood
{
    GENERATED_BODY()
public:

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Food", meta = (ClampMin = "0"))
    int32 NaturalFoodCount = 750;

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "Food")
    TArray<FSlitherFoodType> FoodTypes;

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "DeathFood", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float DeathFoodMassFraction = 0.5f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "DeathFood", meta = (ClampMin = "0.0", Units = "s"))
    float DeathFoodLifetime = 30.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        Category = "DeathFood", meta = (ClampMin = "0"))
    int32 MaxDeathFoodCount = 1000;
};










