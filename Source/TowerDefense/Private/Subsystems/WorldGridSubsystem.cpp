// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "Subsystems/WorldGridSubsystem.h"

#include "Algo/AllOf.h"
#include "Interfaces/DeathInterface.h"
#include "Interfaces/InterfaceFunctionLibrary.h"
#include "Settings/TowerDefenseWorldSettings.h"

FGridCellInfo::FGridCellInfo(const FIntVector2& GridCoordinate, const FVector& WorldCoordinate) :
    GridCoordinate(GridCoordinate), WorldCoordinate(WorldCoordinate)
{}

void UWorldGridSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);
    CacheSettingsFromWorld(InWorld);
    CreateGrid();
}

void UWorldGridSubsystem::RegisterActor(AActor* Actor)
{
    if (IsValid(Actor) && !OccupiedCellsByActor.Contains(Actor))
    {
        TryOccupyCells(Actor, UInterfaceFunctionLibrary::GetOccupiedCells(Actor));
    }
}

bool UWorldGridSubsystem::AreCellsFree(TConstArrayView<FIntVector2> Cells) const
{
    return !Cells.IsEmpty()
        && Algo::AllOf(Cells,
                       [this](const FIntVector2& Coordinate)
                       {
                           const FGridCellInfo* Cell = WorldGrid.Find(Coordinate);
                           return Cell && !Cell->Occupant.IsValid();
                       });
}

bool UWorldGridSubsystem::TryOccupyCells(AActor* Actor, TConstArrayView<FIntVector2> Cells)
{
    if (!IsValid(Actor) || OccupiedCellsByActor.Contains(Actor) || !AreCellsFree(Cells))
    {
        return false;
    }

    for (const FIntVector2& Coordinate : Cells)
    {
        WorldGrid.FindChecked(Coordinate).Occupant = Actor;
    }
    OccupiedCellsByActor.Emplace(Actor, TArray<FIntVector2>(Cells));
    Actor->OnDestroyed.AddUniqueDynamic(this, &ThisClass::UnRegisterActor);
    if (IDeathInterface* Death = Cast<IDeathInterface>(Actor))
    {
        Death->GetDeathDelegate().AddUObject(this, &ThisClass::UnRegisterActor, Actor);
    }
    return true;
}

void UWorldGridSubsystem::UnRegisterActor(AActor* Actor)
{
    const TWeakObjectPtr<AActor> Occupant(Actor);
    TArray<FIntVector2> Cells;
    if (OccupiedCellsByActor.RemoveAndCopyValue(Occupant, Cells))
    {
        for (const FIntVector2& Coordinate : Cells)
        {
            FGridCellInfo& Cell = WorldGrid.FindChecked(Coordinate);
            if (Cell.Occupant.HasSameIndexAndSerialNumber(Occupant))
            {
                Cell.Occupant.Reset();
            }
        }
    }
}

FIntVector2 UWorldGridSubsystem::ClosestGridCell(const FVector& Location) const
{
    check(WorldSettings.IsValid());
    return WorldSettings->WorldToGridLocation(Location);
}

const FVector& UWorldGridSubsystem::ClosestGridCellLocation(const FVector& Location) const
{
    if (const FGridCellInfo* const GridCell = WorldGrid.Find(ClosestGridCell(Location)); GridCell)
    {
        return GridCell->WorldCoordinate;
    }
    return FVector::ZeroVector;
}

const FGridCellInfo* UWorldGridSubsystem::GetCellInfo(const FIntVector2& CellCoordinate) const
{
    return WorldGrid.Find(CellCoordinate);
}

void UWorldGridSubsystem::CacheSettingsFromWorld(const UWorld& InWorld)
{
    WorldSettings = Cast<ATowerDefenseWorldSettings>(InWorld.GetWorldSettings());
    check(WorldSettings.IsValid());
}

void UWorldGridSubsystem::CreateGrid()
{
    const FIntVector2& GridSize = WorldSettings->GetGridSize();
    WorldGrid.Reserve(GridSize.X * GridSize.Y);
    for (int32 IdX = -GridSize.X / 2; IdX < GridSize.X / 2; ++IdX)
    {
        for (int32 IdY = -GridSize.Y / 2; IdY < GridSize.Y / 2; ++IdY)
        {
            const FIntVector2 Coordinate(IdX, IdY);
            const FVector WorldLoc = WorldSettings->GridToWorldLocation(Coordinate);
            WorldGrid.Emplace(Coordinate, { Coordinate, WorldLoc });
        }
    }
}
