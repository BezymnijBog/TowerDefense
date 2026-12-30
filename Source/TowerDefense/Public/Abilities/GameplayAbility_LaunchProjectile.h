// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "GameplayAbility_LaunchProjectile.generated.h"

UCLASS()
class TOWERDEFENSE_API UGameplayAbility_LaunchProjectile : public UGameplayAbility
{
    GENERATED_BODY()

public:
    UGameplayAbility_LaunchProjectile();

    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                 const FGameplayAbilityActorInfo* ActorInfo,
                                 const FGameplayAbilityActivationInfo ActivationInfo,
                                 const FGameplayEventData* TriggerEventData) override;
    virtual bool CommitAbility(const FGameplayAbilitySpecHandle Handle,
                               const FGameplayAbilityActorInfo* ActorInfo,
                               const FGameplayAbilityActivationInfo ActivationInfo,
                               FGameplayTagContainer* OptionalRelevantTags = nullptr) override;
};
