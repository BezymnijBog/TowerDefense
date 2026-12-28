// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "Actors/WayActor.h"

#include "AI/EnemyCharacter.h"
#include "Algo/RandomShuffle.h"
#include "Components/SplineComponent.h"
#include "Components/UnitSpawnComponent.h"
#include "Components/WayComponent.h"
#include "Subsystems/WorldRoadSubsystem.h"

AWayActor::AWayActor()
{
    SplineComponent = CreateDefaultSubobject<USplineComponent>(TEXT("SplineComponent"));
    SetRootComponent(SplineComponent);

    SpawnComponent = CreateDefaultSubobject<UUnitSpawnComponent>(TEXT("SpawnComponent"));
    SpawnComponent->SetupAttachment(SplineComponent);
}

USplineComponent* AWayActor::GetWay() const
{
    return SplineComponent;
}

bool AWayActor::CanSpawnUnit(const FVector& SpawnLocation) const
{
    return (SplineComponent->FindLocationClosestToWorldLocation(SpawnLocation, ESplineCoordinateSpace::World) - SpawnLocation).SquaredLength()
        <= MaxSpawnDistance * MaxSpawnDistance;
}

void AWayActor::SetWaveDefinition(FWaveDefinition NewDefinition)
{
    WaveDefinition = MoveTemp(NewDefinition);
    PendingSpawns = 0;
    Algo::RandomShuffle(WaveDefinition.SpawnGroup);
    if (FMath::IsNearlyZero(WaveDefinition.WaveStartDelay))
    {
        SetupWave();
    }
    else
    {
        GetWorldTimerManager().SetTimer(WaveTimer, this, &ThisClass::SetupWave, WaveDefinition.WaveStartDelay);
    }
}

void AWayActor::BeginPlay()
{
    Super::BeginPlay();
    if (UWorldRoadSubsystem* const RoadSubsystem = GetWorld()->GetSubsystem<UWorldRoadSubsystem>(); IsValid(RoadSubsystem))
    {
        RoadSubsystem->RegisterActor(this);
    }
    SpawnComponent->UnitStartSpawn.BindUObject(this, &ThisClass::OnUnitStartedSpawn);
    StartRotation = SplineComponent->GetRotationAtSplineInputKey(0.f, ESplineCoordinateSpace::Local);
}

void AWayActor::CancelWave()
{
    GetWorldTimerManager().ClearTimer(WaveTimer);
    WaveDefinition.SpawnGroup.Reset();
    PendingSpawns = 0;
    SpawnComponent->CancelPendingSpawn();
}

void AWayActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UWorldRoadSubsystem* const RoadSubsystem = GetWorld()->GetSubsystem<UWorldRoadSubsystem>(); IsValid(RoadSubsystem))
    {
        RoadSubsystem->UnRegisterActor(this);
    }
    Super::EndPlay(EndPlayReason);
}

bool AWayActor::HaveAllUnitsSpawned() const
{
    return WaveDefinition.SpawnGroup.IsEmpty() && PendingSpawns == 0;
}

void AWayActor::SetupWave()
{
    if (WaveDefinition.SpawnGroup.IsEmpty())
    {
        WaveDefinition.SpawnGroup.Reset();
        std::ignore = WaveIsOver.ExecuteIfBound();
        return;
    }

    SpawnComponent->SetSpawnInterval(WaveDefinition.WaveDuration / WaveDefinition.SpawnGroup.Num());
    if (!WaveDefinition.SpawnGroup.IsEmpty())
    {
        ++PendingSpawns;
        SpawnComponent->EnqueueSpawn(WaveDefinition.SpawnGroup.Pop());
    }
}

void AWayActor::OnUnitStartedSpawn(ATowerDefenseAICharacter* SpawnedUnit)
{
    PendingSpawns = FMath::Max(0, PendingSpawns - 1);
    if (UWayComponent* WayComponent = IWayInterface::GetWayComponent(SpawnedUnit); IsValid(WayComponent))
    {
        SpawnedUnits.Emplace(SpawnedUnit);
        SpawnedUnit->DeathDelegate.AddUObject(this, &ThisClass::OnSpawnedUnitDead, SpawnedUnit);
        WayComponent->SetWayActor(this);
        WayComponent->SetSpawnOffset(StartRotation.UnrotateVector(SpawnComponent->GetRelativeLocation()));
        SpawnedUnit->FinishSpawning(SpawnComponent->GetComponentTransform());
    }
    else if (IsValid(SpawnedUnit))
    {
        UE_LOG(LogSpawn, Error, TEXT("Wave unit %s must have UWayComponent."), *GetNameSafe(SpawnedUnit));
        SpawnedUnit->Destroy();
    }

    if (!WaveDefinition.SpawnGroup.IsEmpty())
    {
        ++PendingSpawns;
        SpawnComponent->EnqueueSpawn(WaveDefinition.SpawnGroup.Pop());
    }
    if (SpawnedUnits.IsEmpty() && HaveAllUnitsSpawned())
    {
        std::ignore = WaveIsOver.ExecuteIfBound();
    }
}

void AWayActor::OnSpawnedUnitDead(ATowerDefenseAICharacter* DeadUnit)
{
    if (!IsValid(DeadUnit))
    {
        return;
    }

    SpawnedUnits.Remove(DeadUnit);
    if (SpawnedUnits.IsEmpty() && HaveAllUnitsSpawned())
    {
        std::ignore = WaveIsOver.ExecuteIfBound();
    }
}
