// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "Interfaces/WayInterface.h"

UWayComponent* IWayInterface::GetWayComponent(const AActor* Actor)
{
    if (const IWayInterface* AsInterface = Cast<IWayInterface>(Actor); AsInterface)
    {
        return AsInterface->GetWayComponent();
    }
    return nullptr;
}
