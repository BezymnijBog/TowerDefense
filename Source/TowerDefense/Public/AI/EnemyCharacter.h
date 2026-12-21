// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "AI/TowerDefenseAICharacter.h"
#include "Interfaces/ReachMainBuildingInterface.h"
#include "Interfaces/WayInterface.h"
#include "EnemyCharacter.generated.h"

class AMainBuilding;
class UWayComponent;

UCLASS()
class TOWERDEFENSE_API AEnemyCharacter : public ATowerDefenseAICharacter, public IWayInterface, public IReachMainBuildingInterface
{
    GENERATED_BODY()

public:
    AEnemyCharacter(const FObjectInitializer& ObjectInitializer);
    virtual void Tick(float DeltaSeconds) override;
    virtual void OnDeath() override;
    virtual UWayComponent* GetWayComponent() const override;
    virtual void ReachMainBuilding(const AMainBuilding* Building) override;

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, Category = "Components")
    TObjectPtr<UWayComponent> WayComponent;

    UPROPERTY(EditDefaultsOnly, Category = "Route", meta = (ClampMin = "0"))
    float GoalDamage = 1.f;

private:
    void InitializeRoute();
    void DespawnAtGoal();

    float RouteDistance = 0.f;
    bool bReachedGoal = false;
    TWeakObjectPtr<AMainBuilding> MainBuilding;
};
