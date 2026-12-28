// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/UnitPlacementSurface.h"
#include "UnitPlacementTiles.generated.h"

class UInstancedStaticMeshComponent;

UCLASS(Abstract)
class TOWERDEFENSE_API AUnitPlacementTiles : public AActor
{
    GENERATED_BODY()

public:
    AUnitPlacementTiles();

protected:
    UInstancedStaticMeshComponent* CreateTileComponent(FName Name);
    bool FindNearestSite(const FHitResult& Hit, TConstArrayView<FVector> Points, TConstArrayView<FVector2D> CellOffsets, FUnitSpawnSite& OutSite) const;
};

UCLASS(Blueprintable)
class TOWERDEFENSE_API ARoadPlacementTiles : public AUnitPlacementTiles, public IUnitPlacementSurface
{
    GENERATED_BODY()

public:
    ARoadPlacementTiles();
    virtual bool FindSpawnSite(const FHitResult& Hit, EUnitSpawnType SpawnType, FUnitSpawnSite& OutSite) const override;

protected:
    UPROPERTY(VisibleAnywhere, Category = "Tiles")
    TObjectPtr<UInstancedStaticMeshComponent> StraightTiles;

    UPROPERTY(VisibleAnywhere, Category = "Tiles")
    TObjectPtr<UInstancedStaticMeshComponent> TurnTiles;

    UPROPERTY(VisibleAnywhere, Category = "Tiles")
    TObjectPtr<UInstancedStaticMeshComponent> RampTiles;

    UPROPERTY(EditAnywhere, Category = "Placement")
    TArray<FVector> StraightSpawnPoints;

    UPROPERTY(EditAnywhere, Category = "Placement")
    TArray<FVector> TurnSpawnPoints;
};

UCLASS(Blueprintable)
class TOWERDEFENSE_API ABuildPlacementTiles : public AUnitPlacementTiles, public IUnitPlacementSurface
{
    GENERATED_BODY()

public:
    ABuildPlacementTiles();
    virtual bool FindSpawnSite(const FHitResult& Hit, EUnitSpawnType SpawnType, FUnitSpawnSite& OutSite) const override;

protected:
    UPROPERTY(VisibleAnywhere, Category = "Tiles")
    TObjectPtr<UInstancedStaticMeshComponent> GroundTiles;

    UPROPERTY(EditAnywhere, Category = "Placement")
    FVector BuildPoint = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, Category = "Placement")
    TArray<FVector2D> BuildCellOffsets;
};
