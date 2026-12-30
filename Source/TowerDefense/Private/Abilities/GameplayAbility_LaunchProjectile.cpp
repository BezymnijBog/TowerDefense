// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "Abilities/GameplayAbility_LaunchProjectile.h"

#include "Abilities/TowerDefenceTags.h"
#include "Interfaces/ShooterInterface.h"

UGameplayAbility_LaunchProjectile::UGameplayAbility_LaunchProjectile()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
    SetAssetTags(FGameplayTagContainer(Action_Projectile_Launch));
}

void UGameplayAbility_LaunchProjectile::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                        const FGameplayAbilityActorInfo* ActorInfo,
                                                        const FGameplayAbilityActivationInfo ActivationInfo,
                                                        const FGameplayEventData*)
{
    if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    IShooterInterface* Shooter = Cast<IShooterInterface>(ActorInfo->AvatarActor.Get());
    if (Shooter)
    {
        Shooter->ActivateProjectile();
        Shooter->LaunchActiveProjectile();
    }
    EndAbility(Handle, ActorInfo, ActivationInfo, true, !Shooter);
}

bool UGameplayAbility_LaunchProjectile::CommitAbility(const FGameplayAbilitySpecHandle Handle,
                                                      const FGameplayAbilityActorInfo* ActorInfo,
                                                      const FGameplayAbilityActivationInfo ActivationInfo,
                                                      FGameplayTagContainer* OptionalRelevantTags)
{
    return ActorInfo && IShooterInterface::CanFire(ActorInfo->AvatarActor.Get())
        && Super::CommitAbility(Handle, ActorInfo, ActivationInfo, OptionalRelevantTags);
}
