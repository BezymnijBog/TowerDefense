// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "UnitEditorModel.h"

#include "Attributes/AICharacterAttributeSet.h"
#include "Attributes/UnitAttributeDefinition.h"
#include "Engine/Blueprint.h"
#include "Engine/SkeletalMesh.h"
#include "Equipment/UnitEquipmentAssembly.h"
#include "UnitCharacterRecipe.h"
#include "UnitMeshAssembly.h"
#include "UnitMeshEditorModel.h"
#include "UObject/UnrealType.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
void AddEquipmentValues(TMap<FName, double>& Totals, const FUnitEquipmentLoadout& Equipment)
{
    double StrengthBonus = 0.;
    double ExtraHitPointsBonus = 0.;
    for (const UUnitEquipmentDefinition* Item : Equipment.GetItems())
    {
        if (!IsValid(Item))
        {
            continue;
        }
        for (const FUnitEquipmentModifier& Entry : Item->Modifiers)
        {
            Totals.FindOrAdd(Entry.Attribute.GetUProperty()->GetFName()) += Entry.Bonus;
            if (Entry.Attribute == UAICharacterAttributeSet::GetStrengthAttribute())
            {
                StrengthBonus += Entry.Bonus;
            }
            if (Entry.Attribute == UAICharacterAttributeSet::GetExtraHitPointsAttribute())
            {
                ExtraHitPointsBonus += Entry.Bonus;
            }
        }
    }
    // Mirror ASC strength-to-damage updates and preserve missing HP during initial equipment application.
    Totals.FindOrAdd(TEXT("Damage")) += StrengthBonus;
    Totals.FindOrAdd(TEXT("HitPoints")) += StrengthBonus + ExtraHitPointsBonus;
}
} // namespace

bool UUnitEditorModel::ValidateInputs(FText& OutError) const
{
    if (!IsValid(Equipment.Body) || !IsValid(Equipment.Head) || !IsValid(StrengthAttributes) || !IsValid(DexterityAttributes) || !IsValid(HealthAttributes))
    {
        OutError = FText::FromString(TEXT("Select body, head, Strength, Dexterity and Health assets. Hands, quiver and Reward are optional."));
        return false;
    }
    if (!Equipment.Validate(OutError))
    {
        return false;
    }
    for (const UUnitAttributeDefinition* Set :
         { StrengthAttributes.Get(), DexterityAttributes.Get(), HealthAttributes.Get(), DeathThresholdAttributes.Get(), RewardAttributes.Get() })
    {
        if (IsValid(Set) && !Set->Validate(OutError))
        {
            OutError = FText::Format(FText::FromString(TEXT("{0}: {1}")), FText::FromString(Set->GetName()), OutError);
            return false;
        }
    }
    return true;
}

bool UUnitEditorModel::ComposeAttributes(TArray<FUnitEditorAttribute>& OutAttributes, FText& OutError) const
{
    if (!ValidateInputs(OutError))
    {
        return false;
    }
    TMap<FName, double> Totals;
    for (const UUnitAttributeDefinition* Set :
         { StrengthAttributes.Get(), DexterityAttributes.Get(), HealthAttributes.Get(), DeathThresholdAttributes.Get(), RewardAttributes.Get() })
    {
        if (IsValid(Set))
        {
            for (const FUnitAttributeValue& Entry : Set->Attributes)
            {
                Totals.FindOrAdd(Entry.Attribute.GetUProperty()->GetFName()) += Entry.BaseValue;
            }
        }
    }
    for (TFieldIterator<FStructProperty> It(UAICharacterAttributeSet::StaticClass()); It; ++It)
    {
        if (It->Struct == FGameplayAttributeData::StaticStruct() && !Totals.Contains(It->GetFName()))
        {
            Totals.Add(It->GetFName(), FGameplayAttribute(*It).GetNumericValue(GetDefault<UAICharacterAttributeSet>()));
        }
    }
    AddEquipmentValues(Totals, Equipment);
    OutAttributes.Reset();
    for (TFieldIterator<FStructProperty> It(UAICharacterAttributeSet::StaticClass()); It; ++It)
    {
        if (It->Struct != FGameplayAttributeData::StaticStruct())
        {
            continue;
        }
        const double* Total = Totals.Find(It->GetFName());
        const double Value = Total ? *Total : FGameplayAttribute(*It).GetNumericValue(GetDefault<UAICharacterAttributeSet>());
        if (!FMath::IsFinite(Value) || FMath::Abs(Value) > MAX_flt)
        {
            OutError = FText::FromString(TEXT("A combined attribute value exceeds the supported numeric range."));
            return false;
        }
        FUnitEditorAttribute& Row = OutAttributes.AddDefaulted_GetRef();
        Row.Name = It->GetFName();
        Row.BaseValue = static_cast<float>(Value);
    }
    return true;
}

bool UUnitEditorModel::RefreshAttributes(FText& OutError)
{
    Attributes.Reset();
    return ComposeAttributes(Attributes, OutError);
}

USkeletalMesh* UUnitEditorModel::BuildMesh(FText& OutError) const
{
    const TStrongObjectPtr<UUnitMeshEditorModel> Builder(NewObject<UUnitMeshEditorModel>());
    Builder->Parts.Equipment = Equipment;
    return Builder->Build(OutError);
}

void UUnitEditorModel::WriteMeshRecipe(USkeletalMesh* Mesh, UBlueprint* Blueprint) const
{
    UUnitEquipmentAssembly* Assembly = NewObject<UUnitEquipmentAssembly>(Mesh);
    Assembly->Loadout = Equipment;
    Assembly->bBakedIntoUnitDefaults = true;
    Mesh->AddAssetUserData(Assembly);
    UUnitMeshAssembly* Parts = NewObject<UUnitMeshAssembly>(Mesh);
    Parts->Parts.Equipment = Equipment;
    Mesh->AddAssetUserData(Parts);
    UUnitCharacterRecipe* Recipe = NewObject<UUnitCharacterRecipe>(Mesh);
    Recipe->Strength = StrengthAttributes;
    Recipe->Dexterity = DexterityAttributes;
    Recipe->Health = HealthAttributes;
    Recipe->DeathThresholds = DeathThresholdAttributes;
    Recipe->Reward = RewardAttributes;
    Recipe->InnateTags = DefaultTags;
    Recipe->UnitName = UnitName;
    Recipe->Blueprint = FSoftObjectPath(Blueprint);
    Mesh->AddAssetUserData(Recipe);
    std::ignore = Mesh->MarkPackageDirty();
}
