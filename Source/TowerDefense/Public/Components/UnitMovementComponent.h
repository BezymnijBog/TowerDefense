// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UnitMovementComponent.generated.h"

class UWayComponent;

UCLASS()
class TOWERDEFENSE_API UUnitMovementComponent : public UCharacterMovementComponent
{
    GENERATED_BODY()

public:
    bool StartFollowingRoute(UWayComponent& Route);
    FSimpleDelegate OnRouteFinished;

protected:
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
    virtual void PhysCustom(float DeltaTime, int32 Iterations) override;

private:
    static constexpr uint8 SplineMovementMode = 0;

    TWeakObjectPtr<UWayComponent> WayComponent;
    float RouteDistance = 0.f;
    bool bReachedRouteEnd = false;
};
