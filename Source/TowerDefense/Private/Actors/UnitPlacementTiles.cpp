// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "Actors/UnitPlacementTiles.h"

#include "Algo/MinElement.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Subsystems/WorldGridSubsystem.h"
#include "Utils/BaseUtils.h"

AUnitPlacementTiles::AUnitPlacementTiles()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    GetRootComponent()->SetMobility(EComponentMobility::Static);
}

UInstancedStaticMeshComponent* AUnitPlacementTiles::CreateTileComponent(FName Name)
{
    UInstancedStaticMeshComponent* Component = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
    Component->SetupAttachment(GetRootComponent());
    Component->SetMobility(EComponentMobility::Static);
    Component->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
    Component->SetCollisionResponseToChannel(Collision::UnitPlacement, ECR_Block);
    return Component;
}

bool AUnitPlacementTiles::FindNearestSite(const FHitResult& Hit,
                                          TConstArrayView<FVector> Points,
                                          TConstArrayView<FVector2D> CellOffsets,
                                          FUnitSpawnSite& OutSite) const
{
    const auto* Component = Cast<UInstancedStaticMeshComponent>(Hit.GetComponent());
    const UWorldGridSubsystem* Grid = Utils::GetWorldSubsystem<UWorldGridSubsystem>(this);
    FTransform InstanceTransform;
    if (Points.IsEmpty() || !IsValid(Grid) || !IsValid(Component) || !Component->GetInstanceTransform(Hit.Item, InstanceTransform, true)
        || InstanceTransform.GetRotation().GetUpVector().Z < 1. - UE_KINDA_SMALL_NUMBER)
    {
        return false;
    }

    const FVector* NearestPoint =
        Algo::MinElementBy(Points, [&](const FVector& Point) { return FVector::DistSquared2D(InstanceTransform.TransformPosition(Point), Hit.ImpactPoint); });
    const FVector Location = InstanceTransform.TransformPosition(*NearestPoint);
    const FRotator Rotation(0., InstanceTransform.Rotator().Yaw, 0.);
    OutSite.Transform = FTransform(Rotation, Location);
    OutSite.Cells.Reset();
    // Resolve half-cell ties consistently after rotating an authored tile.
    const FVector GridBias(UE_KINDA_SMALL_NUMBER, UE_KINDA_SMALL_NUMBER, 0.);
    if (CellOffsets.IsEmpty())
    {
        OutSite.Cells.Add(Grid->ClosestGridCell(Location + GridBias));
    }
    for (const FVector2D& Offset : CellOffsets)
    {
        const FVector Center = InstanceTransform.TransformPosition(*NearestPoint + FVector(Offset, 0.));
        OutSite.Cells.AddUnique(Grid->ClosestGridCell(Center + GridBias));
    }
    return true;
}

ARoadPlacementTiles::ARoadPlacementTiles()
{
    StraightTiles = CreateTileComponent(TEXT("StraightTiles"));
    TurnTiles = CreateTileComponent(TEXT("TurnTiles"));
    RampTiles = CreateTileComponent(TEXT("RampTiles"));

    for (const double Y : { -150., -50., 50., 150. })
    {
        StraightSpawnPoints.Emplace(-150., Y, 0.);
        StraightSpawnPoints.Emplace(150., Y, 0.);
    }
    const double OuterCorner = 5. + 145. / FMath::Sqrt(2.);
    TurnSpawnPoints = {
        { -150., 150., 0. }, { 150., 150., 0. },  { 150., 75., 0. },    { 150., -5., 0. }, { OuterCorner, -OuterCorner, 0. },
        { 5., -150., 0. },   { -75., -150., 0. }, { -150., -150., 0. },
    };
}

bool ARoadPlacementTiles::FindSpawnSite(const FHitResult& Hit, EUnitSpawnType SpawnType, FUnitSpawnSite& OutSite) const
{
    if (SpawnType != EUnitSpawnType::Roadside)
    {
        return false;
    }
    const UPrimitiveComponent* Component = Hit.GetComponent();
    if (Component == StraightTiles)
    {
        return FindNearestSite(Hit, StraightSpawnPoints, {}, OutSite);
    }
    if (Component == TurnTiles)
    {
        return FindNearestSite(Hit, TurnSpawnPoints, {}, OutSite);
    }
    return false;
}

ABuildPlacementTiles::ABuildPlacementTiles()
{
    GroundTiles = CreateTileComponent(TEXT("GroundTiles"));
    for (const double X : { -150., -50., 50., 150. })
    {
        for (const double Y : { -150., -50., 50., 150. })
        {
            BuildCellOffsets.Emplace(X, Y);
        }
    }
}

bool ABuildPlacementTiles::FindSpawnSite(const FHitResult& Hit, EUnitSpawnType SpawnType, FUnitSpawnSite& OutSite) const
{
    return SpawnType == EUnitSpawnType::BuildSite && Hit.GetComponent() == GroundTiles
        && FindNearestSite(Hit, MakeArrayView(&BuildPoint, 1), BuildCellOffsets, OutSite);
}
