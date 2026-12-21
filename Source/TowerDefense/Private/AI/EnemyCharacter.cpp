// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "AI/EnemyCharacter.h"

#include "AI/EnemyController.h"
#include "Abilities/TowerDefenceTags.h"
#include "Actors/MainBuilding.h"
#include "Attributes/BuildingAttributeSet.h"
#include "Components/SplineComponent.h"
#include "Components/UnitAbilitySystemComponent.h"
#include "Components/WayComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interfaces/InterfaceFunctionLibrary.h"
#include "Utils/BaseUtils.h"

AEnemyCharacter::AEnemyCharacter(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
    WayComponent = CreateDefaultSubobject<UWayComponent>(TEXT("WayComponent"));
    TeamId = Teams::TeamEnemy;
    AIControllerClass = AEnemyController::StaticClass();
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

UWayComponent* AEnemyCharacter::GetWayComponent() const
{
    return WayComponent;
}

void AEnemyCharacter::BeginPlay()
{
    Super::BeginPlay();
    const FGameplayTagContainer AttackTags(Action_Attack_Make);
    AbilitySystemComponent->BlockAbilitiesWithTags(AttackTags);
    AbilitySystemComponent->CancelAbilities(&AttackTags);
    GetCharacterMovement()->DisableMovement();
    GetCharacterMovement()->SetComponentTickEnabled(false);
    InitializeRoute();
}

void AEnemyCharacter::InitializeRoute()
{
    const USplineComponent* Spline = WayComponent->GetSpline();
    if (!Spline || Spline->GetNumberOfSplinePoints() < 2)
    {
        UE_LOG(LogTemp, Error, TEXT("Enemy %s needs a route with at least two spline points."), *GetName());
        SetActorTickEnabled(false);
        return;
    }
    RouteDistance = Spline->GetDistanceAlongSplineAtLocation(GetActorLocation(), ESplineCoordinateSpace::World);
    SetActorTickEnabled(true);
    const FVector End = Spline->GetLocationAtDistanceAlongSpline(Spline->GetSplineLength(), ESplineCoordinateSpace::World);
    double Closest = TNumericLimits<double>::Max();
    for (TActorIterator<AMainBuilding> It(GetWorld()); It; ++It)
    {
        const double Distance = FVector::DistSquared(End, It->GetActorLocation());
        if (Distance < Closest && !It->IsDead())
        {
            MainBuilding = *It;
            Closest = Distance;
        }
    }
}

void AEnemyCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (IsDead() || bReachedGoal || DeltaSeconds <= 0.f)
    {
        return;
    }
    const USplineComponent* Spline = WayComponent->GetSpline();
    if (!Spline)
    {
        return;
    }
    RouteDistance = FMath::Min(RouteDistance + GetCharacterMovement()->MaxWalkSpeed * DeltaSeconds, Spline->GetSplineLength());
    const FVector Position = WayComponent->GetPositionAtDistance(RouteDistance);
    GetCharacterMovement()->Velocity = (Position - GetActorLocation()) / DeltaSeconds;
    SetActorRotation(Spline->GetRotationAtDistanceAlongSpline(RouteDistance, ESplineCoordinateSpace::World));
    SetActorLocation(Position, false);
    if (!bReachedGoal && RouteDistance >= Spline->GetSplineLength() && MainBuilding.IsValid())
    {
        ReachMainBuilding(MainBuilding.Get());
    }
}

void AEnemyCharacter::ReachMainBuilding(const AMainBuilding* Building)
{
    if (bReachedGoal || IsDead() || !IsValid(Building) || Building->IsDead())
    {
        return;
    }
    bReachedGoal = true;
    if (UAbilitySystemComponent* AbilitySystem = Building->GetAbilitySystemComponent(); IsValid(AbilitySystem))
    {
        AbilitySystem->ApplyModToAttributeUnsafe(UBuildingAttributeSet::GetHealthAttribute(), EGameplayModOp::Additive, -GoalDamage);
    }
    if (IsValid(this))
    {
        DespawnAtGoal();
    }
}

void AEnemyCharacter::DespawnAtGoal()
{
    if (IsDead())
    {
        return;
    }
    bIsDead = true;
    SetActorTickEnabled(false);
    AbilitySystemComponent->CancelAllAbilities();
    SetActorEnableCollision(false);
    UInterfaceFunctionLibrary::CallOnDeath(GetController());
    DeathDelegate.Broadcast();
    Destroy();
}

void AEnemyCharacter::OnDeath()
{
    SetActorTickEnabled(false);
    Super::OnDeath();
}
