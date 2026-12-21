// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru
#pragma once

#include "CoreMinimal.h"
#include "AI/TowerDefenseAIController.h"
#include "EnemyController.generated.h"

UCLASS()
class TOWERDEFENSE_API AEnemyController : public ATowerDefenseAIController
{
    GENERATED_BODY()
public:
    AEnemyController();

protected:
    virtual void OnPossess(APawn* InPawn) override;
    virtual void SelectNextTarget() override {}
    virtual void ActorsPerceptionUpdated(const TArray<AActor*>& UpdatedActors) override {}
};
