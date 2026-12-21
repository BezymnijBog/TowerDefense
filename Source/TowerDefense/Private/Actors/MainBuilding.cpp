// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "Actors/MainBuilding.h"
#include "Interfaces/ReachMainBuildingInterface.h"
#include "Components/BoxComponent.h"

#include "Subsystems/RunSubsystem.h"
#include "Utils/BaseUtils.h"

void AMainBuilding::BeginPlay()
{
    Super::BeginPlay();
    HitBox->SetGenerateOverlapEvents(true);
    HitBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    HitBox->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnEnemyEntered);
}

void AMainBuilding::OnEnemyEntered(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
    IReachMainBuildingInterface::TryReachMainBuilding(OtherActor, this);
}

void AMainBuilding::OnBuildingDestroyed()
{
    Super::OnBuildingDestroyed();
    if (URunSubsystem* Run = Utils::GetGameInstanceSubsystem<URunSubsystem>(this); IsValid(Run))
    {
        Run->FailRun();
    }
}
