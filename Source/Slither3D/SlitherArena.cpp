
#include "SlitherArena.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"


void ASlitherArena::UpdateGeometry()
{
    
}

ASlitherArena::ASlitherArena()
{
    PrimaryActorTick.bCanEverTick = false;

    ArenaRoot
        = CreateDefaultSubobject<USceneComponent>(TEXT("ArenaRoot"));
    SetRootComponent(ArenaRoot);
    ArenaRoot->SetMobility(EComponentMobility::Static);

    Floor
        = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Floor"));
    Floor->SetupAttachment(ArenaRoot);
    Floor->SetMobility(EComponentMobility::Static);

    NegativeXWall
        = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NegativeXWall"));
    NegativeXWall->SetupAttachment(ArenaRoot);
    NegativeXWall->SetMobility(EComponentMobility::Static);

    PositiveXWall
        = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PositiveXWall"));
    PositiveXWall->SetupAttachment(ArenaRoot);
    PositiveXWall->SetMobility(EComponentMobility::Static);

    NegativeYWall
        = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NegativeYWall"));
    NegativeYWall->SetupAttachment(ArenaRoot);
    NegativeYWall->SetMobility(EComponentMobility::Static);

    PositiveYWall
        = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PositiveYWall"));
    PositiveYWall->SetupAttachment(ArenaRoot);
    PositiveYWall->SetMobility(EComponentMobility::Static);
}
