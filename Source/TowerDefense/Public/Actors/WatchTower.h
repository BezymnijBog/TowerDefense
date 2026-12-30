// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "Actors/BaseBuilding.h"
#include "Interfaces/ShooterInterface.h"
#include "WatchTower.generated.h"

class AProjectile;
class UGameplayAbility_LaunchProjectile;
class UGameplayEffect;
class USphereComponent;
struct FGameplayEventData;

UCLASS()
class TOWERDEFENSE_API AWatchTower : public ABaseBuilding, public IShooterInterface
{
    GENERATED_BODY()

public:
    AWatchTower(const FObjectInitializer& ObjectInitializer);

    virtual bool CanFire() const override;
    virtual void ActivateProjectile() override;
    virtual void LaunchActiveProjectile() override;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void ApplyConstructionState(bool bActive, UStaticMesh* StageMesh) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shooting")
    TObjectPtr<USphereComponent> AttackRange;

    UPROPERTY(EditDefaultsOnly, Category = "Shooting")
    TSubclassOf<AProjectile> ProjectileClass;

    UPROPERTY(EditDefaultsOnly, Category = "Shooting")
    TSubclassOf<UGameplayAbility_LaunchProjectile> ProjectileLaunchAbility;

    UPROPERTY(EditDefaultsOnly, Category = "Shooting")
    FName MuzzleSocket = TEXT("Muzzle");

    UPROPERTY(EditDefaultsOnly, Category = "Shooting", meta = (ClampMin = "0"))
    float DamagePerHit = 10.f;

    UPROPERTY(EditDefaultsOnly, Category = "Shooting")
    TSubclassOf<UGameplayEffect> ProjectileDamageEffect;

private:
    UFUNCTION()
    void OnEnemyEntered(UPrimitiveComponent* OverlappedComponent,
                        AActor* OtherActor,
                        UPrimitiveComponent* OtherComponent,
                        int32 OtherBodyIndex,
                        bool bFromSweep,
                        const FHitResult& SweepResult);

    UFUNCTION()
    void OnEnemyLeft(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex);

    void TrackEnemy(AActor* Enemy);
    void ForgetEnemy(AActor* Enemy);
    void SelectTarget();
    void SetTarget(AActor* Target);
    void OnAttackCooldownChanged(FGameplayTag Tag, int32 NewCount);
    void TryFire();
    void RecycleActiveProjectile();
    void RecycleProjectile(AProjectile* Projectile);
    void ApplyProjectileDamage(const FGameplayEventData* Event);
    bool IsEnemy(const AActor* Actor) const;

    TSet<TWeakObjectPtr<AActor>> EnemiesInRange;
    TWeakObjectPtr<AActor> CurrentTarget;
    TWeakObjectPtr<AProjectile> ActiveProjectile;
    TArray<TWeakObjectPtr<AProjectile>> AvailableProjectiles;
    TArray<TWeakObjectPtr<AProjectile>> OwnedProjectiles;
    FDelegateHandle TargetDeathHandle;
    FDelegateHandle ProjectileDamageHandle;
    FDelegateHandle AttackCooldownHandle;
};
