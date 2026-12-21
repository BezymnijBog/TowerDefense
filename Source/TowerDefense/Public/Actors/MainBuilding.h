// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "Actors/BaseBuilding.h"
#include "MainBuilding.generated.h"

UCLASS()
class TOWERDEFENSE_API AMainBuilding : public ABaseBuilding
{
    GENERATED_BODY()

protected:
    virtual void BeginPlay() override;
    virtual void OnBuildingDestroyed() override;

private:
    UFUNCTION()
    void OnEnemyEntered(UPrimitiveComponent* OverlappedComponent,
                        AActor* OtherActor,
                        UPrimitiveComponent* OtherComponent,
                        int32 OtherBodyIndex,
                        bool bFromSweep,
                        const FHitResult& SweepResult);
};
