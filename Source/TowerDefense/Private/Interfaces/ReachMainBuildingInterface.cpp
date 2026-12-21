// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "Interfaces/ReachMainBuildingInterface.h"

#include "GameFramework/Actor.h"

void IReachMainBuildingInterface::TryReachMainBuilding(AActor* Actor, const AMainBuilding* Building)
{
    if (IReachMainBuildingInterface* Receiver = Cast<IReachMainBuildingInterface>(Actor))
    {
        Receiver->ReachMainBuilding(Building);
    }
}
