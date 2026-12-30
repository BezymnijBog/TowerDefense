// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "Interfaces/UnitPlacementSurface.h"

bool IUnitPlacementSurface::FindSpawnSite(const AActor* Surface, const FHitResult& Hit, EUnitSpawnType SpawnType, FUnitSpawnSite& OutSite)
{
    const ThisClass* AsInterface = IsValid(Surface) ? Cast<ThisClass>(Surface) : nullptr;
    return AsInterface && AsInterface->FindSpawnSite(Hit, SpawnType, OutSite);
}
