// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "Components/UnitMovementComponent.h"

#include "Components/SplineComponent.h"
#include "Components/WayComponent.h"

bool UUnitMovementComponent::StartFollowingRoute(UWayComponent& Route)
{
    const USplineComponent* Spline = Route.GetSpline();
    if (!HasValidData() || !IsValid(Spline) || Spline->GetNumberOfSplinePoints() < 2)
    {
        DisableMovement();
        return false;
    }

    WayComponent = &Route;
    RouteDistance = Spline->GetDistanceAlongSplineAtLocation(UpdatedComponent->GetComponentLocation(), ESplineCoordinateSpace::World);
    bReachedRouteEnd = false;
    bRunPhysicsWithNoController = true;
    bOrientRotationToMovement = false;
    bUseControllerDesiredRotation = false;
    SetMovementMode(MOVE_Custom, SplineMovementMode);
    return true;
}

void UUnitMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (bReachedRouteEnd && HasValidData() && MovementMode == MOVE_Custom)
    {
        bReachedRouteEnd = false;
        DisableMovement();
        // The character may be destroyed by either a castle overlap or this callback.
        std::ignore = OnRouteFinished.ExecuteIfBound();
    }
}

void UUnitMovementComponent::PhysCustom(float DeltaTime, int32 Iterations)
{
    if (CustomMovementMode != SplineMovementMode)
    {
        Super::PhysCustom(DeltaTime, Iterations);
        return;
    }

    const UWayComponent* Route = WayComponent.Get();
    const USplineComponent* Spline = IsValid(Route) ? Route->GetSpline() : nullptr;
    if (!IsValid(Spline))
    {
        DisableMovement();
        return;
    }
    if (DeltaTime < MIN_TICK_TIME)
    {
        return;
    }

    const float RouteLength = Spline->GetSplineLength();
    RouteDistance = FMath::Min(RouteDistance + FMath::Max(MaxWalkSpeed, 0.f) * DeltaTime, RouteLength);
    const FVector PreviousLocation = UpdatedComponent->GetComponentLocation();
    const FVector Delta = Route->GetPositionAtDistance(*Spline, RouteDistance) - PreviousLocation;
    const double Yaw =
        Delta.SizeSquared2D() > UE_KINDA_SMALL_NUMBER ? FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X)) : UpdatedComponent->GetComponentRotation().Yaw;
    MoveUpdatedComponent(Delta, FRotator(0.f, Yaw, 0.f), false);
    if (HasValidData())
    {
        Velocity = (UpdatedComponent->GetComponentLocation() - PreviousLocation) / DeltaTime;
        bReachedRouteEnd = RouteDistance >= RouteLength;
    }
}
