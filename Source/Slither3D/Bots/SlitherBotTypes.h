#pragma once

#include "CoreMinimal.h"


struct FSlitherBotObstacle
{
public:

    FVector Location = FVector::ZeroVector;
    FVector Velocity = FVector::ZeroVector;
    double Radius = 0.0;
};


struct FSlitherBotPrediction
{
public:

    double CollisionTime = 0.0;
    double ClosestDistanceSquared = 0.0;
    double FinalDistanceSquared = 0.0;
};
