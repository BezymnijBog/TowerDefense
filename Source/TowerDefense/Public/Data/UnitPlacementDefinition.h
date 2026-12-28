// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Interfaces/UnitPlacementSurface.h"
#include "UnitPlacementDefinition.generated.h"

UCLASS(BlueprintType)
class TOWERDEFENSE_API UUnitPlacementDefinition : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Placement")
    TSubclassOf<AActor> ActorClass;

    UPROPERTY(EditAnywhere, Category = "Placement")
    EUnitSpawnType SpawnType = EUnitSpawnType::BuildSite;
};
