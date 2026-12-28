// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WayComponent.generated.h"

class AWayActor;
class USplineComponent;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TOWERDEFENSE_API UWayComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    const USplineComponent* GetSpline() const;
    FVector GetPositionAtDistance(const USplineComponent& Spline, float Distance) const;

    void SetSpawnOffset(const FVector& Offset);
    void SetWayActor(AWayActor* InActor);

protected:
    UPROPERTY(EditAnywhere, Category = WayComponent)
    TWeakObjectPtr<AWayActor> WayActor;

    UPROPERTY(VisibleInstanceOnly, Category = WayComponent)
    FVector SpawnOffset = FVector::ZeroVector;
};
