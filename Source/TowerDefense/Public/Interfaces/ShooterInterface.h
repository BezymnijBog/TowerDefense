

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ShooterInterface.generated.h"

UINTERFACE(MinimalAPI)
class UShooterInterface : public UInterface
{
    GENERATED_BODY()
};

class TOWERDEFENSE_API IShooterInterface : public IInterface
{
    GENERATED_BODY()

public:
    static bool CanFire(const AActor* Actor);

    virtual bool CanFire() const = 0;
    virtual void ActivateProjectile() = 0;
    virtual void LaunchActiveProjectile() = 0;
};
