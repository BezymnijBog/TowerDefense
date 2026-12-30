// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "Actors/WatchTower.h"

#include "Abilities/GameplayAbility_LaunchProjectile.h"
#include "Abilities/TowerDefenceTags.h"
#include "Abilities/WatchTowerDamageEffect.h"
#include "AbilitySystemComponent.h"
#include "Actors/Projectile.h"
#include "Attributes/BuildingAttributeSet.h"
#include "Components/BuildingConstructionComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/UnitAbilitySystemComponent.h"
#include "Interfaces/InterfaceFunctionLibrary.h"

AWatchTower::AWatchTower(const FObjectInitializer& ObjectInitializer) :
    Super(ObjectInitializer.SetDefaultSubobjectClass(TEXT("AbilitySystem"), UUnitAbilitySystemComponent::StaticClass()))
{
    PrimaryActorTick.bCanEverTick = false;
    Construction->SetConstructedTierDefaults(3);
    ProjectileClass = AProjectile::StaticClass();
    ProjectileLaunchAbility = UGameplayAbility_LaunchProjectile::StaticClass();
    ProjectileDamageEffect = UWatchTowerDamageEffect::StaticClass();

    AttackRange = CreateDefaultSubobject<USphereComponent>(TEXT("AttackRange"));
    AttackRange->SetupAttachment(GetRootComponent());
    AttackRange->InitSphereRadius(1200.f);
    AttackRange->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    AttackRange->SetCollisionResponseToAllChannels(ECR_Ignore);
    AttackRange->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    AttackRange->SetGenerateOverlapEvents(true);
    AttackRange->SetCanEverAffectNavigation(false);
}

void AWatchTower::BeginPlay()
{
    // Keep the detection sphere out of the building footprint calculated by the base class.
    AttackRange->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (!IsValid(AbilitySystemComponent->GetSet<UBuildingAttributeSet>()))
    {
        AbilitySystemComponent->AddSet<UBuildingAttributeSet>();
        AbilitySystemComponent->SetNumericAttributeBase(UBuildingAttributeSet::GetMaxHealthAttribute(), 100.f);
        AbilitySystemComponent->SetNumericAttributeBase(UBuildingAttributeSet::GetHealthAttribute(), 100.f);
    }
    Super::BeginPlay();
    if (!HasAuthority())
    {
        return;
    }

    if (IsValid(ProjectileLaunchAbility.Get()))
    {
        AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(ProjectileLaunchAbility.Get()));
        AttackCooldownHandle = AbilitySystemComponent->RegisterGameplayTagEvent(Action_Attack_Cooldown).AddUObject(this, &ThisClass::OnAttackCooldownChanged);
    }
    ProjectileDamageHandle =
        AbilitySystemComponent->GenericGameplayEventCallbacks.FindOrAdd(Action_Damage_Take).AddUObject(this, &ThisClass::ApplyProjectileDamage);
    AttackRange->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    AttackRange->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnEnemyEntered);
    AttackRange->OnComponentEndOverlap.AddDynamic(this, &ThisClass::OnEnemyLeft);

    TArray<AActor*> OverlappingActors;
    AttackRange->GetOverlappingActors(OverlappingActors);
    for (AActor* Actor : OverlappingActors)
    {
        TrackEnemy(Actor);
    }
    TryFire();
}

void AWatchTower::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    AttackRange->OnComponentBeginOverlap.RemoveAll(this);
    AttackRange->OnComponentEndOverlap.RemoveAll(this);
    if (AttackCooldownHandle.IsValid())
    {
        AbilitySystemComponent->UnregisterGameplayTagEvent(AttackCooldownHandle, Action_Attack_Cooldown);
        AttackCooldownHandle.Reset();
    }
    ActiveProjectile.Reset();
    AvailableProjectiles.Reset();
    for (const TWeakObjectPtr<AProjectile>& OwnedProjectile : OwnedProjectiles)
    {
        if (AProjectile* Projectile = OwnedProjectile.Get())
        {
            Projectile->OnHitDelegate.Unbind();
            Projectile->Destroy();
        }
    }
    OwnedProjectiles.Reset();
    SetTarget(nullptr);
    if (FGameplayEventMulticastDelegate* Callback = AbilitySystemComponent->GenericGameplayEventCallbacks.Find(Action_Damage_Take))
    {
        Callback->Remove(ProjectileDamageHandle);
    }
    Super::EndPlay(EndPlayReason);
}

void AWatchTower::ApplyConstructionState(bool bActive, UStaticMesh* StageMesh)
{
    Super::ApplyConstructionState(bActive, StageMesh);
    if (bActive && !Construction->IsConstructing())
    {
        TryFire();
    }
    else
    {
        RecycleActiveProjectile();
    }
}

void AWatchTower::OnEnemyEntered(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
    TrackEnemy(OtherActor);
    if (!CurrentTarget.IsValid())
    {
        TryFire();
    }
}

void AWatchTower::OnEnemyLeft(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, int32)
{
    ForgetEnemy(OtherActor);
}

void AWatchTower::TrackEnemy(AActor* Enemy)
{
    if (IsEnemy(Enemy))
    {
        EnemiesInRange.Emplace(Enemy);
    }
}

void AWatchTower::ForgetEnemy(AActor* Enemy)
{
    EnemiesInRange.Remove(Enemy);
    if (CurrentTarget == Enemy)
    {
        SelectTarget();
        TryFire();
    }
}

void AWatchTower::SelectTarget()
{
    const FVector Origin = GetActorLocation();
    AActor* Nearest = nullptr;
    double ClosestDistance = TNumericLimits<double>::Max();
    for (const TWeakObjectPtr<AActor>& Candidate : EnemiesInRange)
    {
        AActor* Enemy = Candidate.Get();
        if (IsEnemy(Enemy))
        {
            const double Distance = FVector::DistSquared(Origin, Enemy->GetActorLocation());
            if (Distance < ClosestDistance)
            {
                ClosestDistance = Distance;
                Nearest = Enemy;
            }
        }
    }
    SetTarget(Nearest);
    if (!CurrentTarget.IsValid())
    {
        RecycleActiveProjectile();
    }
}

void AWatchTower::SetTarget(AActor* Target)
{
    if (IDeathInterface* Previous = Cast<IDeathInterface>(CurrentTarget.Get()))
    {
        Previous->GetDeathDelegate().Remove(TargetDeathHandle);
    }
    TargetDeathHandle.Reset();
    CurrentTarget = Target;
    if (IDeathInterface* Death = Cast<IDeathInterface>(Target))
    {
        TargetDeathHandle = Death->GetDeathDelegate().AddUObject(this, &ThisClass::ForgetEnemy, Target);
    }
}

bool AWatchTower::CanFire() const
{
    return IsValid(this) && HasAuthority() && !IsDead() && !Construction->IsConstructing() && IsValid(ProjectileClass.Get()) && IsEnemy(CurrentTarget.Get());
}

bool AWatchTower::IsEnemy(const AActor* Actor) const
{
    return UInterfaceFunctionLibrary::IsValidAndAlive(Actor) && FGenericTeamId::GetAttitude(this, Actor) == ETeamAttitude::Hostile;
}

void AWatchTower::OnAttackCooldownChanged(FGameplayTag, int32 NewCount)
{
    if (NewCount == 0)
    {
        TryFire();
    }
}

void AWatchTower::TryFire()
{
    if (!AttackCooldownHandle.IsValid())
    {
        return;
    }
    if (!IsEnemy(CurrentTarget.Get()))
    {
        SelectTarget();
    }
    if (CurrentTarget.IsValid() && !AbilitySystemComponent->HasMatchingGameplayTag(Action_Attack_Cooldown))
    {
        AbilitySystemComponent->TryActivateAbilitiesByTag(FGameplayTagContainer(Action_Projectile_Launch), false);
    }
}

void AWatchTower::ActivateProjectile()
{
    if (!IsEnemy(CurrentTarget.Get()))
    {
        SelectTarget();
    }
    if (!CanFire() || ActiveProjectile.IsValid())
    {
        return;
    }

    while (!AvailableProjectiles.IsEmpty())
    {
        ActiveProjectile = AvailableProjectiles.Pop(EAllowShrinking::No);
        if (ActiveProjectile.IsValid())
        {
            return;
        }
    }

    FActorSpawnParameters Parameters;
    Parameters.Owner = this;
    Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AProjectile* Projectile = GetWorld()->SpawnActor<AProjectile>(ProjectileClass, Parameters);
    if (IsValid(Projectile))
    {
        ActiveProjectile = Projectile;
        OwnedProjectiles.Emplace(Projectile);
        Projectile->OnHitDelegate.BindUObject(this, &ThisClass::RecycleProjectile);
    }
}

void AWatchTower::LaunchActiveProjectile()
{
    if (!CanFire())
    {
        RecycleActiveProjectile();
        return;
    }
    AProjectile* Projectile = ActiveProjectile.Get();
    if (!IsValid(Projectile))
    {
        return;
    }

    ActiveProjectile.Reset();
    const AActor* Target = CurrentTarget.Get();
    const FVector Origin = Mesh->GetSocketLocation(MuzzleSocket);
    Projectile->SetActorLocationAndRotation(Origin, (Target->GetActorLocation() - Origin).Rotation());
    Projectile->Activate(Target, this);
}

void AWatchTower::RecycleActiveProjectile()
{
    AProjectile* Projectile = ActiveProjectile.Get();
    ActiveProjectile.Reset();
    if (IsValid(Projectile))
    {
        RecycleProjectile(Projectile);
    }
}

void AWatchTower::RecycleProjectile(AProjectile* Projectile)
{
    AvailableProjectiles.Emplace(Projectile);
}

void AWatchTower::ApplyProjectileDamage(const FGameplayEventData* Event)
{
    if (!Event || Event->Instigator.Get() != this || !Teams::CanAttackEachOther(this, Event->Target.Get()) || !IsValid(ProjectileDamageEffect.Get()))
    {
        return;
    }
    UAbilitySystemComponent* TargetAbility = UInterfaceFunctionLibrary::GetAbilitySystemComponent(Event->Target.Get());
    if (!IsValid(TargetAbility))
    {
        return;
    }
    const FGameplayEffectSpecHandle Spec = AbilitySystemComponent->MakeOutgoingSpec(ProjectileDamageEffect, 1.f, AbilitySystemComponent->MakeEffectContext());
    if (Spec.IsValid())
    {
        Spec.Data->SetSetByCallerMagnitude(Action_Damage_Take, -FMath::Max(0.f, DamagePerHit));
        AbilitySystemComponent->ApplyGameplayEffectSpecToTarget(*Spec.Data, TargetAbility);
    }
}
