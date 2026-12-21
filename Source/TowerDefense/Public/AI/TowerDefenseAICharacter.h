// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "GameplayEffectTypes.h"
#include "GenericTeamAgentInterface.h"
#include "Interfaces/DeathInterface.h"
#include "Utils/AbilityDescription.h"
#include "TowerDefenseAICharacter.generated.h"

class UUnitAbilitySystemComponent;
class ATowerDefenseAIController;
class UAICharacterAttributeSet;
class UBehaviorTree;
class UProgressBarWidget;
class UWidgetComponent;

UCLASS()
class TOWERDEFENSE_API ATowerDefenseAICharacter : public ACharacter, public IGenericTeamAgentInterface, public IAbilitySystemInterface, public IDeathInterface
{
    GENERATED_BODY()

public:
    ATowerDefenseAICharacter(const FObjectInitializer& ObjectInitializer);

    virtual FGenericTeamId GetGenericTeamId() const override;
    virtual void SetGenericTeamId(const FGenericTeamId& TeamID) override;

    virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

    virtual bool IsDead() const override;
    virtual void OnDeath() override;
    virtual FDeathDelegate& GetDeathDelegate() override;
    FDeathDelegate DeathDelegate;

protected:
    virtual void BeginPlay() override;
    virtual void PostInitializeComponents() override;

    UPROPERTY(VisibleAnywhere, Category = "Components")
    TObjectPtr<UWidgetComponent> WidgetComponent;

    UPROPERTY(VisibleAnywhere, Category = "Components")
    TWeakObjectPtr<UProgressBarWidget> HealthWidget;

    UPROPERTY(VisibleAnywhere, Category = "Components")
    TObjectPtr<UUnitAbilitySystemComponent> AbilitySystemComponent;

    UPROPERTY(EditDefaultsOnly, Category = "AICharacter")
    FGenericTeamId TeamId;

    UPROPERTY(EditDefaultsOnly, Category = "AICharacter")
    float DeathDestroyInterval = 5.f;

    UPROPERTY(VisibleInstanceOnly, Category = "AICharacter")
    TWeakObjectPtr<ATowerDefenseAIController> AICharacterController;

    UPROPERTY(VisibleInstanceOnly, Category = "AICharacter")
    bool bIsDead = false;

private:
    void OnDeathTimerElapsed();
    void GiveReward();

    FTimerHandle DeathTimer;
};
