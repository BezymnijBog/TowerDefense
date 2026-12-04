// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "Engine/DataAsset.h"
#include "UnitAttributeDefinition.generated.h"

USTRUCT(BlueprintType)
struct TOWERDEFENSE_API FUnitAttributeValue
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
    FGameplayAttribute Attribute;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
    float BaseValue = 0.f;
};

// A partial set of explicit base values. Missing attributes are not implicitly zeroed.
UCLASS(BlueprintType)
class TOWERDEFENSE_API UUnitAttributeDefinition : public UDataAsset
{
    GENERATED_BODY()

public:
    bool Validate(FText& OutError) const;
    TMap<FGameplayAttribute, float> GetBaseValues() const;

    UPROPERTY(EditAnywhere,
              BlueprintReadOnly,
              Category = "Attributes",
              meta = (TitleProperty = "{Attribute}: {BaseValue}",
                      ToolTip = "Explicit base values of AICharacterAttributeSet attributes. Repeated attributes add together; an explicit zero is retained."))
    TArray<FUnitAttributeValue> Attributes;
};
