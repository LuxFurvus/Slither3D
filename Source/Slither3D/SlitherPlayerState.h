
#pragma once

#include "GameFramework/PlayerState.h"

#include "Settings/SlitherGameSettingsTypes.h"

#include "SlitherPlayerState.generated.h"


UCLASS()
class ASlitherPlayerState : public APlayerState
{
    GENERATED_BODY()

private:

    uint32 LifeId = 0;

    UPROPERTY(Replicated)
    int32 Mass = FSlitherSettingsGrowth::InitialMass;

    UPROPERTY(Replicated)
    bool Alive = false;

    UPROPERTY(Replicated)
    int32 Kills = 0;

public:

    uint32 GetLifeId() const;

    int32 GetMass() const;

    bool IsAlive() const;

    int32 GetKills() const;

    bool TryEndLife(const uint32 ExpectedLifeId);

    void AddKill();

    int32 AddMass(const int32 Nutrition);

    void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    uint32 BeginNextLife();
};
