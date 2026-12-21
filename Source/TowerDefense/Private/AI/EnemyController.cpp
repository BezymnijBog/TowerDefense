// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "AI/EnemyController.h"

#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AISense_Damage.h"

AEnemyController::AEnemyController()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AEnemyController::OnPossess(APawn* InPawn)
{
    // EnemyCharacter owns route movement; do not start the defender combat behavior.
    ADetourCrowdAIController::OnPossess(InPawn);
    PerceptionComponent->SetSenseEnabled(UAISense_Sight::StaticClass(), false);
    PerceptionComponent->SetSenseEnabled(UAISense_Damage::StaticClass(), false);
    PerceptionComponent->Deactivate();
    SetGenericTeamId(FGenericTeamId::GetTeamIdentifier(InPawn));
    SetActorTickEnabled(false);
}
