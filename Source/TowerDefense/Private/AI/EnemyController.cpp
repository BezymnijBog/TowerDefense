// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "AI/EnemyController.h"

#include "Perception/AIPerceptionComponent.h"

AEnemyController::AEnemyController()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AEnemyController::InitializePawnBehavior(APawn*)
{
    PerceptionComponent->Deactivate();
    SetActorTickEnabled(false);
}
