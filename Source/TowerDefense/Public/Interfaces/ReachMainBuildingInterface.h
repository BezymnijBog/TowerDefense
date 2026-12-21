// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ReachMainBuildingInterface.generated.h"

class AActor;
class AMainBuilding;

UINTERFACE(MinimalAPI)
class UReachMainBuildingInterface : public UInterface
{
    GENERATED_BODY()
};

class TOWERDEFENSE_API IReachMainBuildingInterface : public IInterface
{
    GENERATED_BODY()

public:
    static void TryReachMainBuilding(AActor* Actor, const AMainBuilding* Building);
    virtual void ReachMainBuilding(const AMainBuilding* Building) = 0;
};
