// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "Abilities/Tasks/AbilityTask_TraceCursor.h"
#include "Utils/BaseUtils.h"

UAbilityTask_TraceCursor* UAbilityTask_TraceCursor::TraceCursorTask(UGameplayAbility* OwningAbility, FName InstanceName, APlayerController* TrackedController)
{
    UAbilityTask_TraceCursor* const NewTask = NewAbilityTask<ThisClass>(OwningAbility, InstanceName);
    NewTask->TrackingController = TrackedController;
    return NewTask;
}

UAbilityTask_TraceCursor::UAbilityTask_TraceCursor(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
    bTickingTask = true;
}

void UAbilityTask_TraceCursor::Activate()
{
    Super::Activate();
}

void UAbilityTask_TraceCursor::TickTask(float DeltaTime)
{
    Super::TickTask(DeltaTime);

    if (const APlayerController* Controller = TrackingController.Get(); IsValid(Controller))
    {
        FHitResult HitResult;
        Controller->GetHitResultUnderCursor(Collision::UnitPlacement, false, HitResult);
        std::ignore = CursorPositionChanged.ExecuteIfBound(HitResult);
    }
}
