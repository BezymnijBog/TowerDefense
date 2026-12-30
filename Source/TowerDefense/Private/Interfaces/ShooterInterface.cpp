

#include "Interfaces/ShooterInterface.h"

#include "GameFramework/Actor.h"

bool IShooterInterface::CanFire(const AActor* Actor)
{
    const IShooterInterface* Shooter = IsValid(Actor) ? Cast<IShooterInterface>(Actor) : nullptr;
    return Shooter && Shooter->CanFire();
}
