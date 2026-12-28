// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "WorldGridSubsystem.generated.h"

class ATowerDefenseWorldSettings;

USTRUCT()
struct TOWERDEFENSE_API FGridCellInfo
{
    GENERATED_BODY()

    FGridCellInfo() = default;
    FGridCellInfo(const FIntVector2& GridCoordinate, const FVector& WorldCoordinate);

    UPROPERTY(EditAnywhere)
    FIntVector2 GridCoordinate = FIntVector2::ZeroValue;

    UPROPERTY(EditAnywhere)
    FVector WorldCoordinate = FVector::ZeroVector;

    UPROPERTY(EditAnywhere)
    TWeakObjectPtr<AActor> Occupant = nullptr;
};

UCLASS()
class TOWERDEFENSE_API UWorldGridSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;

    void RegisterActor(AActor* Actor);

    UFUNCTION()
    void UnRegisterActor(AActor* Actor);

    bool AreCellsFree(TConstArrayView<FIntVector2> Cells) const;
    bool TryOccupyCells(AActor* Actor, TConstArrayView<FIntVector2> Cells);

    FIntVector2 ClosestGridCell(const FVector& Location) const;
    const FVector& ClosestGridCellLocation(const FVector& Location) const;

    const FGridCellInfo* GetCellInfo(const FIntVector2& CellCoordinate) const;

private:
    void CacheSettingsFromWorld(const UWorld& InWorld);
    void CreateGrid();

    TWeakObjectPtr<const ATowerDefenseWorldSettings> WorldSettings;
    TMap<FIntVector2, FGridCellInfo> WorldGrid;
    TMap<TWeakObjectPtr<AActor>, TArray<FIntVector2>> OccupiedCellsByActor;
};
