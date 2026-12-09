// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "Engine/AssetUserData.h"
#include "GameplayTagContainer.h"
#include "UnitCharacterRecipe.generated.h"

class UUnitAttributeDefinition;

// Saved inside the generated mesh, not as a fourth asset. Stripped from cooked builds.
UCLASS()
class UUnitCharacterRecipe : public UAssetUserData
{
    GENERATED_BODY()

public:
    UPROPERTY()
    TObjectPtr<UUnitAttributeDefinition> Strength;

    UPROPERTY()
    TObjectPtr<UUnitAttributeDefinition> Dexterity;

    UPROPERTY()
    TObjectPtr<UUnitAttributeDefinition> Health;

    UPROPERTY()
    TObjectPtr<UUnitAttributeDefinition> DeathThresholds;

    UPROPERTY()
    TObjectPtr<UUnitAttributeDefinition> Reward;

    UPROPERTY()
    FGameplayTagContainer InnateTags;

    UPROPERTY()
    FString UnitName;

    UPROPERTY()
    FSoftObjectPath Blueprint;

    virtual bool IsEditorOnly() const override { return true; }
};
