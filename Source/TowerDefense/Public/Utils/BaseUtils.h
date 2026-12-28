// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Engine/GameInstance.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "GenericTeamAgentInterface.h"
#include "Kismet/GameplayStatics.h"
#include "BaseUtils.generated.h"

class ATowerDefenseAICharacter;
class UAbilityTask;
class UGameplayAbility;
class UUnitPlacementDefinition;

namespace Teams
{
enum ETeamId : uint8
{
    TeamPlayer = 0,
    TeamEnemy = 1,
    TeamNone = 255
};

ETeamAttitude::Type AttitudeSolveFunction(FGenericTeamId Left, FGenericTeamId Right);
bool CanAttackEachOther(const AActor* Left, const AActor* Right);
} // namespace Teams

namespace Collision
{
inline constexpr ECollisionChannel UnitPlacement = ECC_GameTraceChannel1;
inline constexpr ECollisionChannel UnitHitTarget = ECC_GameTraceChannel2;
const FName NoCollisionProfile = TEXT("NoCollision");
} // namespace Collision

USTRUCT()
struct FHireInfo
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere)
    uint32 Cost = 0;

    UPROPERTY(EditAnywhere)
    TSubclassOf<ATowerDefenseAICharacter> Class;

    UPROPERTY(EditAnywhere)
    TObjectPtr<UUnitPlacementDefinition> Placement;
};

USTRUCT()
struct FHireWidgetRow : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere)
    uint32 Cost = 0;

    UPROPERTY(EditAnywhere)
    TSubclassOf<ATowerDefenseAICharacter> Class;

    UPROPERTY(EditAnywhere)
    FText Name;

    UPROPERTY(EditAnywhere)
    TObjectPtr<UTexture2D> Image;

    UPROPERTY(EditAnywhere)
    FVector2f ImageSize;

    UPROPERTY(EditAnywhere)
    TObjectPtr<UUnitPlacementDefinition> Placement;
};

namespace AbilitySystem
{
void SendGameplayEventToInstigator(AActor* Instigator, AActor* Target, FGameplayTag Tag, float Magnitude = 0.f);
void SendGameplayEventToTarget(AActor* Instigator, AActor* Target, FGameplayTag Tag, float Magnitude = 0.f);
void EndTask(UAbilityTask* Task);
} // namespace AbilitySystem

namespace RollUtils
{
enum ERollResult
{
    CriticalFailure,
    Failure,
    Success,
    CriticalSuccess
};

int32 RollDice(int32 N = 1);
ERollResult CheckSuccessMargin(int32& Margin, int32 Difficulty = 10);
bool IsCheckSuccessful(int32 Difficulty = 10);
} // namespace RollUtils

namespace Utils
{
template <std::derived_from<AActor> T>
T* GetActorOfClass(UObject* WorldContext)
{
    return Cast<T>(UGameplayStatics::GetActorOfClass(WorldContext, T::StaticClass()));
}

template <std::derived_from<UWorldSubsystem> TSubsystem>
TSubsystem* GetWorldSubsystem(const UObject* WorldContext)
{
    const UWorld* World = IsValid(WorldContext) ? WorldContext->GetWorld() : nullptr;
    return IsValid(World) ? World->GetSubsystem<TSubsystem>() : nullptr;
}

template <std::derived_from<UGameInstanceSubsystem> TSubsystem>
TSubsystem* GetGameInstanceSubsystem(const UWidget* GameInstanceContext)
{
    const UGameInstance* GameInstance = IsValid(GameInstanceContext) ? GameInstanceContext->GetGameInstance() : nullptr;
    return IsValid(GameInstance) ? GameInstance->GetSubsystem<TSubsystem>() : nullptr;
}

template <std::derived_from<UGameInstanceSubsystem> TSubsystem>
TSubsystem* GetGameInstanceSubsystem(const AActor* GameInstanceContext)
{
    const UGameInstance* GameInstance = IsValid(GameInstanceContext) ? GameInstanceContext->GetGameInstance() : nullptr;
    return IsValid(GameInstance) ? GameInstance->GetSubsystem<TSubsystem>() : nullptr;
}
} // namespace Utils
