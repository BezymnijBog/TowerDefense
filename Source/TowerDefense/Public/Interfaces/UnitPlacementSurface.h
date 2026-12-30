// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "UnitPlacementSurface.generated.h"

UENUM(BlueprintType)
enum class EUnitSpawnType : uint8
{
    Roadside,
    BuildSite
};

struct FUnitSpawnSite
{
    FTransform Transform = FTransform::Identity;
    TArray<FIntVector2> Cells;
};

UINTERFACE(MinimalAPI)
class UUnitPlacementSurface : public UInterface
{
    GENERATED_BODY()
};

class TOWERDEFENSE_API IUnitPlacementSurface
{
    GENERATED_BODY()

public:
    virtual bool FindSpawnSite(const FHitResult& Hit, EUnitSpawnType SpawnType, FUnitSpawnSite& OutSite) const = 0;

    static bool FindSpawnSite(const AActor* Surface, const FHitResult& Hit, EUnitSpawnType SpawnType, FUnitSpawnSite& OutSite);
};
