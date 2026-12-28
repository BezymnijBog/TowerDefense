// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "AI/TowerDefenseAICharacter.h"
#include "Interfaces/CellPlacedInterface.h"
#include "Interfaces/AttackerInterface.h"
#include "DefenderCharacter.generated.h"

UCLASS()
class TOWERDEFENSE_API ADefenderCharacter : public ATowerDefenseAICharacter, public ICellPlacedInterface, public IAttackerInterface
{
    GENERATED_BODY()

public:
    ADefenderCharacter(const FObjectInitializer& ObjectInitializer);
    virtual void OnDeath() override;

    static bool IsCellInAttackRange(EUnitAttackPattern Pattern, const FIntVector2& Delta, int32 Radius);
    virtual float GetAttackRange() const override;
    virtual EUnitAttackPattern GetAttackPattern() const override;
    virtual int32 GetAttackRadiusInCells() const override;
    virtual bool CanAttackFrom(const FVector& Position, const AActor* Target) const override;
    virtual bool CanAttack(const AActor* Target) const override;

    virtual const TArray<FIntVector2>& GetOccupiedCells() const override;
    virtual FIntVector2 GetSize() const override;
    void SetPlacementCells(const TArray<FIntVector2>& Cells) { OccupiedCells = Cells; }

protected:
    virtual void BeginPlay() override;

    UPROPERTY(EditDefaultsOnly, Category = "AICharacter")
    float AttackRange = 0.f;

    UPROPERTY(EditDefaultsOnly, Category = "AICharacter|Combat")
    EUnitAttackPattern AttackPattern = EUnitAttackPattern::Adjacent;

    UPROPERTY(EditDefaultsOnly, Category = "AICharacter|Combat", meta = (ClampMin = "1", ClampMax = "20"))
    int32 AttackRadiusInCells = 1;

    UPROPERTY(EditDefaultsOnly, Category = Defender)
    bool bOccupiesStationaryGridCells = true;

    UPROPERTY(VisibleInstanceOnly, Category = Defender)
    TArray<FIntVector2> OccupiedCells;

private:
    bool IsTargetInRange(const FVector& Position, const AActor* Target) const;
};
