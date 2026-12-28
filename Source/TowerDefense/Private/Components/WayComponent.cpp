// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "Components/WayComponent.h"

#include "Actors/WayActor.h"
#include "Components/SplineComponent.h"

const USplineComponent* UWayComponent::GetSpline() const
{
    return WayActor.IsValid() ? WayActor->GetWay() : nullptr;
}

FVector UWayComponent::GetPositionAtDistance(float Distance) const
{
    const USplineComponent* Spline = GetSpline();
    if (!Spline)
    {
        return GetOwner()->GetActorLocation();
    }

    const FVector Position = Spline->GetLocationAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World);
    if (FMath::IsNearlyZero(SpawnOffset.X) && FMath::IsNearlyZero(SpawnOffset.Y))
    {
        return Position + FVector(0., 0., SpawnOffset.Z);
    }

    const FVector Direction = Spline->GetDirectionAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World);
    const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(Direction.Y, Direction.X));
    return Position + FRotator(0., Yaw, 0.).RotateVector(SpawnOffset);
}

void UWayComponent::SetSpawnOffset(const FVector& Offset)
{
    SpawnOffset = Offset;
}

void UWayComponent::SetWayActor(AWayActor* InActor)
{
    WayActor = InActor;
}
