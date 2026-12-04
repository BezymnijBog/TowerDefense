// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "Attributes/UnitAttributeDefinition.h"

#include "Attributes/AICharacterAttributeSet.h"

bool UUnitAttributeDefinition::Validate(FText& OutError) const
{
    TMap<FGameplayAttribute, double> Totals;
    for (int32 Index = 0; Index < Attributes.Num(); ++Index)
    {
        const FUnitAttributeValue& Entry = Attributes[Index];
        if (!Entry.Attribute.IsValid() || Entry.Attribute.GetAttributeSetClass() != UAICharacterAttributeSet::StaticClass()
            || !FMath::IsFinite(Entry.BaseValue))
        {
            OutError =
                FText::Format(NSLOCTEXT("UnitAttributes", "InvalidEntry", "Row {0}: select an AICharacterAttributeSet attribute and a finite base value."),
                              FText::AsNumber(Index + 1));
            return false;
        }
        const double Total = Totals.FindOrAdd(Entry.Attribute) += Entry.BaseValue;
        if (FMath::Abs(Total) > MAX_flt)
        {
            OutError = FText::Format(NSLOCTEXT("UnitAttributes", "Overflow", "The sum for {0} is outside the supported numeric range."),
                                     FText::FromString(Entry.Attribute.GetName()));
            return false;
        }
    }
    return true;
}

TMap<FGameplayAttribute, float> UUnitAttributeDefinition::GetBaseValues() const
{
    TMap<FGameplayAttribute, float> Values;
    for (const FUnitAttributeValue& Entry : Attributes)
    {
        Values.FindOrAdd(Entry.Attribute) += Entry.BaseValue;
    }
    return Values;
}
