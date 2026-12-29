// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "UnitEditorModel.h"

#include "Actors/Projectile.h"
#include "AI/AIShootingCharacter.h"
#include "AI/DefenderCharacter.h"
#include "AI/EnemyCharacter.h"
#include "AIController.h"
#include "Animation/AnimBlueprintGeneratedClass.h"
#include "Animation/AnimInstance.h"
#include "Animation/Skeleton.h"
#include "Attributes/AICharacterAttributeSet.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Blueprint.h"
#include "Engine/DataTable.h"
#include "Engine/SkeletalMesh.h"
#include "Equipment/UnitEquipmentAssembly.h"
#include "UnitCharacterRecipe.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "UObject/UnrealType.h"
#include "Utils/BaseUtils.h"

namespace
{
constexpr int32 AmbiguousAttributeDefaults = -2;

template <typename PropertyType>
PropertyType& GetPropertyValue(UObject* Object, const FName Name)
{
    FProperty* Property = FindFProperty<FProperty>(Object->GetClass(), Name);
    checkf(Property, TEXT("Missing unit editor property %s"), *Name.ToString());
    return *Property->ContainerPtrToValuePtr<PropertyType>(Object);
}

int32 FindAttributeDefaults(const UAbilitySystemComponent* AbilitySystem)
{
    int32 Index = INDEX_NONE;
    for (int32 EntryIndex = 0; EntryIndex < AbilitySystem->DefaultStartingData.Num(); ++EntryIndex)
    {
        const FAttributeDefaults& Entry = AbilitySystem->DefaultStartingData[EntryIndex];
        if (IsValid(Entry.Attributes.Get()) && Entry.Attributes->IsChildOf(UAICharacterAttributeSet::StaticClass()))
        {
            if (Index != INDEX_NONE)
            {
                return AmbiguousAttributeDefaults;
            }
            Index = EntryIndex;
        }
    }
    return Index;
}

FName MakeAttributeRowName(FName Attribute)
{
    return FName(*(UAICharacterAttributeSet::StaticClass()->GetName() + TEXT(".") + Attribute.ToString()));
}
} // namespace

UUnitEditorModel::UUnitEditorModel()
{
    CreationParentClass = ADefenderCharacter::StaticClass();
    MeshTransform = FTransform(FRotator(0., -90., 0.), FVector(0., 0., -90.));
    BlueprintOutputFolder.Path = TEXT("/Game/TowerDefense/Core/Units");
    AttributeTableOutputFolder.Path = TEXT("/Game/TowerDefense/Core/Units");
    SkeletalMeshOutputFolder.Path = TEXT("/Game/TowerDefense/Core/Units");
    ResetAttributes();
}

void UUnitEditorModel::ResetAttributes()
{
    Attributes.Reset();
    for (TFieldIterator<FStructProperty> It(UAICharacterAttributeSet::StaticClass()); It; ++It)
    {
        if (It->Struct != FGameplayAttributeData::StaticStruct())
        {
            continue;
        }
        FUnitEditorAttribute& Attribute = Attributes.AddDefaulted_GetRef();
        Attribute.Name = It->GetFName();
        Attribute.BaseValue = FGameplayAttribute(*It).GetNumericValue(GetDefault<UAICharacterAttributeSet>());
    }
}

bool UUnitEditorModel::LoadUnit(UBlueprint* Blueprint, FText& OutError)
{
    ATowerDefenseAICharacter* Unit =
        IsValid(Blueprint) && IsValid(Blueprint->GeneratedClass) ? Cast<ATowerDefenseAICharacter>(Blueprint->GeneratedClass->GetDefaultObject()) : nullptr;
    if (!IsValid(Unit) || Blueprint->Status == BS_Error)
    {
        OutError = FText::FromString(TEXT("Select a compiled Blueprint derived from TowerDefenseAICharacter."));
        return false;
    }
    UAbilitySystemComponent* AbilitySystem = Unit->GetAbilitySystemComponent();
    if (!IsValid(AbilitySystem) || !IsValid(Unit->GetMesh()))
    {
        OutError = FText::FromString(TEXT("The unit must have AbilitySystem and CharacterMesh components."));
        return false;
    }
    const int32 Index = FindAttributeDefaults(AbilitySystem);
    if (Index == AmbiguousAttributeDefaults)
    {
        OutError = FText::FromString(
            TEXT("Several AICharacterAttributeSet entries found in DefaultStartingData. Select a single attribute set in the Blueprint first."));
        return false;
    }
    UDataTable* Table = Index >= 0 ? AbilitySystem->DefaultStartingData[Index].DefaultStartingTable : nullptr;
    if (IsValid(Table) && Table->GetRowStruct() != FAttributeMetaData::StaticStruct())
    {
        OutError = FText::FromString(TEXT("The attribute table must use AttributeMetaData rows."));
        return false;
    }
    const uint8 TeamId = Unit->GetGenericTeamId().GetId();
    if (TeamId != Teams::TeamPlayer && TeamId != Teams::TeamEnemy)
    {
        OutError = FText::FromString(TEXT("Only Defender (0) and Enemy (1) teams are supported."));
        return false;
    }
    if (!ReadRecipe(Unit->GetMesh()->GetSkeletalMeshAsset(), Blueprint, OutError))
    {
        return false;
    }
    SourceUnit = Blueprint;
    LoadedUnit = Blueprint;
    CreationTemplate = nullptr;
    AttributeTable = Table;
    CreationParentClass = Blueprint->ParentClass;
    Team = TeamId == Teams::TeamPlayer ? EUnitEditorTeam::Defender : EUnitEditorTeam::Enemy;
    ReadCharacterSettings(Unit);
    BlueprintOutputFolder.Path = FPackageName::GetLongPackagePath(Blueprint->GetOutermost()->GetName());
    AttributeTableOutputFolder.Path = IsValid(Table) ? FPackageName::GetLongPackagePath(Table->GetOutermost()->GetName()) : BlueprintOutputFolder.Path;
    SkeletalMeshOutputFolder.Path = FPackageName::GetLongPackagePath(SkeletalMesh->GetOutermost()->GetName());
    const UUnitCharacterRecipe* Recipe = Cast<UUnitCharacterRecipe>(SkeletalMesh->GetAssetUserDataOfClass(UUnitCharacterRecipe::StaticClass()));
    DefaultTags = Recipe->InnateTags;
    return RefreshAttributes(OutError);
}

bool UUnitEditorModel::ReadRecipe(USkeletalMesh* Mesh, UBlueprint* Blueprint, FText& OutError)
{
    const UUnitCharacterRecipe* Recipe =
        IsValid(Mesh) ? Cast<UUnitCharacterRecipe>(Mesh->GetAssetUserDataOfClass(UUnitCharacterRecipe::StaticClass())) : nullptr;
    const UUnitEquipmentAssembly* Assembly =
        IsValid(Mesh) ? Cast<UUnitEquipmentAssembly>(Mesh->GetAssetUserDataOfClass(UUnitEquipmentAssembly::StaticClass())) : nullptr;
    if (!IsValid(Recipe) || !IsValid(Assembly) || Recipe->Blueprint != FSoftObjectPath(Blueprint))
    {
        OutError = FText::FromString(TEXT("This Blueprint has no owned unit recipe. Select its class as Base Class to create a new unit."));
        return false;
    }
    Equipment = Assembly->Loadout;
    StrengthAttributes = Recipe->Strength;
    DexterityAttributes = Recipe->Dexterity;
    HealthAttributes = Recipe->Health;
    DeathThresholdAttributes = Recipe->DeathThresholds;
    RewardAttributes = Recipe->Reward;
    UnitName = Recipe->UnitName;
    return true;
}

bool UUnitEditorModel::Validate(FText& OutError) const
{
    UClass* UnitClass = CreationParentClass.Get();
    if (!IsValid(UnitClass) || !UnitClass->IsChildOf(ATowerDefenseAICharacter::StaticClass()) || UnitClass->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated))
    {
        OutError = FText::FromString(TEXT("Choose a non-abstract character parent or load a unit template."));
        return false;
    }
    if ((Team == EUnitEditorTeam::Enemy && !UnitClass->IsChildOf(AEnemyCharacter::StaticClass()))
        || (Team == EUnitEditorTeam::Defender && !UnitClass->IsChildOf(ADefenderCharacter::StaticClass())))
    {
        OutError = FText::FromString(TEXT("Enemies require an EnemyCharacter parent; defenders require a DefenderCharacter parent."));
        return false;
    }
    if (!ValidateInputs(OutError))
    {
        return false;
    }
    if (!IsValid(AnimationClass.Get()) || !IsValid(ControllerClass.Get()))
    {
        OutError = FText::FromString(
            TEXT("The base class needs an animation class and AI controller. Select a configured Blueprint class or set the advanced unit settings."));
        return false;
    }
    const UAnimBlueprintGeneratedClass* AnimClass = Cast<UAnimBlueprintGeneratedClass>(AnimationClass.Get());
    if (IsValid(AnimClass) && IsValid(AnimClass->GetTargetSkeleton())
        && !AnimClass->GetTargetSkeleton()->IsCompatibleForEditor(Equipment.Body->SkeletalMesh->GetSkeleton()))
    {
        OutError = FText::FromString(TEXT("The animation Blueprint and mesh must use compatible skeletons."));
        return false;
    }
    if (Team == EUnitEditorTeam::Defender && (!FMath::IsFinite(AttackRange) || AttackRange < 0.f || AttackRadiusInCells < 1 || AttackRadiusInCells > 20))
    {
        OutError = FText::FromString(TEXT("Attack range must be non-negative; cell radius must be between 1 and 20."));
        return false;
    }
    if (Team == EUnitEditorTeam::Defender && AttackPattern == EUnitAttackPattern::Ranged
        && (!UnitClass->IsChildOf(AAIShootingCharacter::StaticClass()) || !IsValid(ProjectileClass.Get()) || SpawnSocketName.IsNone()
            || TargetBlackboardKey.IsNone()))
    {
        OutError = FText::FromString(TEXT("Ranged units require an AIShootingCharacter parent, projectile class, spawn socket and target Blackboard key."));
        return false;
    }
    return AreAbilitiesValid(OutError) && AreAttributesValid(OutError);
}

bool UUnitEditorModel::AreAttributesValid(FText& OutError) const
{
    TArray<FUnitEditorAttribute> Values;
    if (!ComposeAttributes(Values, OutError))
    {
        return false;
    }
    for (const FUnitEditorAttribute& Value : Values)
    {
        if ((Value.Name == TEXT("Strength") || Value.Name == TEXT("Dexterity") || Value.Name == TEXT("Health")) && Value.BaseValue <= 0.f)
        {
            OutError = FText::FromString(TEXT("Final Strength, Dexterity and Health must be positive."));
            return false;
        }
        if (Value.Name == TEXT("DeathThresholds") && (Value.BaseValue < 1.f || Value.BaseValue > 5.f))
        {
            OutError = FText::FromString(TEXT("Final DeathThresholds must be between 1 and 5. Include it in an input attribute set."));
            return false;
        }
    }
    return true;
}

bool UUnitEditorModel::ApplyTo(UBlueprint* Blueprint, UDataTable* Table, USkeletalMesh* Mesh, FText& OutError)
{
    if (!Validate(OutError))
    {
        return false;
    }
    ATowerDefenseAICharacter* Unit =
        IsValid(Blueprint) && IsValid(Blueprint->GeneratedClass) ? Cast<ATowerDefenseAICharacter>(Blueprint->GeneratedClass->GetDefaultObject()) : nullptr;
    UAbilitySystemComponent* AbilitySystem = IsValid(Unit) ? Unit->GetAbilitySystemComponent() : nullptr;
    if (!IsValid(Unit) || !IsValid(AbilitySystem) || !IsValid(Table) || !IsValid(Mesh) || Table->GetRowStruct() != FAttributeMetaData::StaticStruct()
        || FindAttributeDefaults(AbilitySystem) == AmbiguousAttributeDefaults)
    {
        OutError = FText::FromString(TEXT("Invalid character, AbilitySystem or attribute table."));
        return false;
    }
    Blueprint->Modify();
    Unit->Modify();
    AbilitySystem->Modify();
    Unit->GetMesh()->Modify();
    Table->Modify();
    SkeletalMesh = Mesh;
    ApplyCharacterSettings(Unit);
    ApplyAttributeTable(AbilitySystem, Table);
    WriteMeshRecipe(Mesh, Blueprint);
    FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);
    FKismetEditorUtilities::CompileBlueprint(Blueprint);
    if (Blueprint->Status == BS_Error)
    {
        OutError = FText::FromString(TEXT("Blueprint compilation failed. Changes remain unsaved; inspect the compiler log."));
        return false;
    }
    return true;
}

void UUnitEditorModel::ReadCharacterSettings(ATowerDefenseAICharacter* Unit)
{
    const ADefenderCharacter* Defender = Cast<ADefenderCharacter>(Unit);
    AttackPattern = IsValid(Defender) ? Defender->GetAttackPattern() : EUnitAttackPattern::Adjacent;
    AttackRange = IsValid(Defender) ? Defender->GetAttackRange() : 0.f;
    AttackRadiusInCells = IsValid(Defender) ? Defender->GetAttackRadiusInCells() : 1;
    ControllerClass = Unit->AIControllerClass;
    DefaultAbilities = GetPropertyValue<TArray<FDefaultAbilityDescription>>(Unit->GetAbilitySystemComponent(), TEXT("DefaultAbilities"));
    DefaultTags = GetPropertyValue<FGameplayTagContainer>(Unit->GetAbilitySystemComponent(), TEXT("DefaultTags"));
    SkeletalMesh = Unit->GetMesh()->GetSkeletalMeshAsset();
    AnimationClass = Unit->GetMesh()->GetAnimClass();
    MeshTransform = Unit->GetMesh()->GetRelativeTransform();
    ProjectileClass = nullptr;
    if (Unit->IsA<AAIShootingCharacter>())
    {
        ProjectileClass = GetPropertyValue<TSubclassOf<AProjectile>>(Unit, TEXT("ProjectileClass"));
        SpawnSocketName = GetPropertyValue<FName>(Unit, TEXT("SpawnSocketName"));
        TargetBlackboardKey = GetPropertyValue<FName>(Unit, TEXT("TargetBlackboardKey"));
    }
}

void UUnitEditorModel::UseParentDefaults()
{
    if (IsValid(CreationParentClass.Get()))
    {
        ATowerDefenseAICharacter* Unit = CreationParentClass->GetDefaultObject<ATowerDefenseAICharacter>();
        ReadCharacterSettings(Unit);
        const UUnitCharacterRecipe* Recipe =
            IsValid(SkeletalMesh) ? Cast<UUnitCharacterRecipe>(SkeletalMesh->GetAssetUserDataOfClass(UUnitCharacterRecipe::StaticClass())) : nullptr;
        if (IsValid(Recipe))
        {
            // Equipment is selected afresh; do not inherit baked tags from the parent's old loadout.
            DefaultTags = Recipe->InnateTags;
        }
        Team = Unit->GetGenericTeamId().GetId() == Teams::TeamEnemy ? EUnitEditorTeam::Enemy : EUnitEditorTeam::Defender;
        SkeletalMesh = nullptr;
    }
}

bool UUnitEditorModel::AreAbilitiesValid(FText& OutError) const
{
    for (const FDefaultAbilityDescription& Ability : DefaultAbilities)
    {
        if (!IsValid(Ability.Ability.Get()) || Ability.Ability->HasAnyClassFlags(CLASS_Abstract) || Ability.Level < 1)
        {
            OutError = FText::FromString(TEXT("Every ability needs a non-abstract class and a level of at least 1."));
            return false;
        }
    }
    return true;
}

void UUnitEditorModel::ApplyCharacterSettings(ATowerDefenseAICharacter* Unit) const
{
    Unit->SetGenericTeamId(Team == EUnitEditorTeam::Defender ? Teams::TeamPlayer : Teams::TeamEnemy);
    Unit->AIControllerClass = ControllerClass;
    Unit->AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
    if (Unit->IsA<ADefenderCharacter>())
    {
        GetPropertyValue<EUnitAttackPattern>(Unit, TEXT("AttackPattern")) = AttackPattern;
        GetPropertyValue<float>(Unit, TEXT("AttackRange")) = AttackRange;
        GetPropertyValue<int32>(Unit, TEXT("AttackRadiusInCells")) = AttackRadiusInCells;
    }
    GetPropertyValue<TArray<FDefaultAbilityDescription>>(Unit->GetAbilitySystemComponent(), TEXT("DefaultAbilities")) = DefaultAbilities;
    FGameplayTagContainer Tags = DefaultTags;
    for (const UUnitEquipmentDefinition* Item : Equipment.GetItems())
    {
        if (IsValid(Item))
        {
            Tags.AppendTags(Item->GrantedTags);
        }
    }
    GetPropertyValue<FGameplayTagContainer>(Unit->GetAbilitySystemComponent(), TEXT("DefaultTags")) = Tags;
    if (FBoolProperty* Stationary = FindFProperty<FBoolProperty>(Unit->GetClass(), TEXT("bOccupiesStationaryGridCells")))
    {
        Stationary->SetPropertyValue_InContainer(Unit, Team == EUnitEditorTeam::Defender);
    }
    Unit->GetMesh()->SetSkeletalMeshAsset(SkeletalMesh);
    Unit->GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
    Unit->GetMesh()->SetAnimInstanceClass(AnimationClass);
    Unit->GetMesh()->SetRelativeTransform(MeshTransform);
    if (Unit->IsA<AAIShootingCharacter>())
    {
        GetPropertyValue<TSubclassOf<AProjectile>>(Unit, TEXT("ProjectileClass")) = ProjectileClass;
        GetPropertyValue<FName>(Unit, TEXT("SpawnSocketName")) = SpawnSocketName;
        GetPropertyValue<FName>(Unit, TEXT("TargetBlackboardKey")) = TargetBlackboardKey;
    }
}

void UUnitEditorModel::ApplyAttributeTable(UAbilitySystemComponent* AbilitySystem, UDataTable* Table) const
{
    int32 Index = FindAttributeDefaults(AbilitySystem);
    if (Index == INDEX_NONE)
    {
        Index = AbilitySystem->DefaultStartingData.AddDefaulted();
        AbilitySystem->DefaultStartingData[Index].Attributes = UAICharacterAttributeSet::StaticClass();
    }
    AbilitySystem->DefaultStartingData[Index].DefaultStartingTable = Table;
    AbilitySystem->DefaultStartingData[Index].Attributes = UAICharacterAttributeSet::StaticClass();
    Table->EmptyTable();
    for (const FUnitEditorAttribute& Attribute : Attributes)
    {
        FAttributeMetaData Row;
        Row.BaseValue = Attribute.BaseValue;
        Row.MinValue = Attribute.MinValue;
        Row.MaxValue = Attribute.MaxValue;
        Row.DerivedAttributeInfo = Attribute.DerivedAttributeInfo;
        Row.bCanStack = Attribute.bCanStack;
        Table->AddRow(MakeAttributeRowName(Attribute.Name), Row);
    }
    std::ignore = Table->MarkPackageDirty();
}
