// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "AI/EnemyCharacter.h"

#include "Abilities/TowerDefenceTags.h"
#include "Actors/MainBuilding.h"
#include "Attributes/BuildingAttributeSet.h"
#include "Components/SplineComponent.h"
#include "Components/UnitAbilitySystemComponent.h"
#include "Components/UnitMovementComponent.h"
#include "Components/WayComponent.h"
#include "EngineUtils.h"
#include "Utils/BaseUtils.h"

AEnemyCharacter::AEnemyCharacter(const FObjectInitializer& ObjectInitializer) :
    Super(ObjectInitializer.SetDefaultSubobjectClass<UUnitMovementComponent>(ACharacter::CharacterMovementComponentName))
{
    PrimaryActorTick.bCanEverTick = false;
    WayComponent = CreateDefaultSubobject<UWayComponent>(TEXT("WayComponent"));
    TeamId = Teams::TeamEnemy;
    AIControllerClass = nullptr;
    AutoPossessAI = EAutoPossessAI::Disabled;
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
    InitializeRoute();
}

void AEnemyCharacter::InitializeRoute()
{
    UUnitMovementComponent* Movement = CastChecked<UUnitMovementComponent>(GetCharacterMovement());
    if (!Movement->StartFollowingRoute(*WayComponent))
    {
        UE_LOG(LogTemp, Error, TEXT("Enemy %s needs a route with at least two spline points."), *GetName());
        Movement->SetComponentTickEnabled(false);
        return;
    }
    Movement->OnRouteFinished.BindUObject(this, &ThisClass::OnRouteFinished);
    const USplineComponent* Spline = WayComponent->GetSpline();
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

void AEnemyCharacter::OnRouteFinished()
{
    if (const AMainBuilding* Building = MainBuilding.Get(); IsValid(Building))
    {
        ReachMainBuilding(Building);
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
    GetCharacterMovement()->DisableMovement();
    GetCharacterMovement()->SetComponentTickEnabled(false);
    AbilitySystemComponent->CancelAllAbilities();
    SetActorEnableCollision(false);
    DeathDelegate.Broadcast();
    Destroy();
}

void AEnemyCharacter::OnDeath()
{
    GetCharacterMovement()->SetComponentTickEnabled(false);
    Super::OnDeath();
}
