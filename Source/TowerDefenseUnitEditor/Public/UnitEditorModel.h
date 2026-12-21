// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "GameplayTagContainer.h"
#include "Equipment/UnitEquipmentDefinition.h"
#include "Interfaces/AttackerInterface.h"
#include "Utils/AbilityDescription.h"
#include "UnitEditorModel.generated.h"

class UBlueprint;
class UDataTable;
class USkeletalMesh;
class UAnimInstance;
class AAIController;
class ATowerDefenseAICharacter;
class AProjectile;
class UAbilitySystemComponent;
class UUnitAttributeDefinition;

UENUM()
enum class EUnitEditorTeam : uint8
{
    Defender,
    Enemy
};

USTRUCT()
struct TOWERDEFENSEUNITEDITOR_API FUnitEditorAttribute
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, Category = Attribute)
    FName Name;

    UPROPERTY(EditAnywhere, Category = Attribute)
    float BaseValue = 0.f;

    UPROPERTY(EditAnywhere, AdvancedDisplay, Category = Attribute)
    float MinValue = 0.f;

    UPROPERTY(EditAnywhere, AdvancedDisplay, Category = Attribute)
    float MaxValue = 0.f;

    UPROPERTY(EditAnywhere, AdvancedDisplay, Category = Attribute)
    FString DerivedAttributeInfo;

    UPROPERTY(EditAnywhere, AdvancedDisplay, Category = Attribute)
    bool bCanStack = false;
};

// Transient form data. Asset changes happen only on an explicit Create / Save action.
UCLASS(Transient)
class TOWERDEFENSEUNITEDITOR_API UUnitEditorModel : public UObject
{
    GENERATED_BODY()

public:
    UUnitEditorModel();
    bool LoadUnit(UBlueprint* Blueprint, FText& OutError);
    bool Validate(FText& OutError) const;
    bool ApplyTo(UBlueprint* Blueprint, UDataTable* Table, USkeletalMesh* Mesh, FText& OutError);
    bool Save(FText& OutError);
    bool GetAssetPaths(FString& BlueprintPath, FString& TablePath, FString& MeshPath, FText& OutError) const;
    bool RefreshAttributes(FText& OutError);
    void UseParentDefaults();
    void ResetAttributes();

    UPROPERTY(EditAnywhere, Category = "01 Source", meta = (DisplayName = "Unit / template Blueprint"))
    TObjectPtr<UBlueprint> SourceUnit;

    UPROPERTY(VisibleAnywhere, Category = "01 Source")
    TObjectPtr<UBlueprint> LoadedUnit;

    UPROPERTY(VisibleAnywhere, Category = "02 Creation")
    TObjectPtr<UBlueprint> CreationTemplate;

    UPROPERTY(VisibleAnywhere, Category = "01 Source", meta = (ToolTip = "Generated attribute table owned by this unit."))
    TObjectPtr<UDataTable> AttributeTable;

    UPROPERTY(EditAnywhere,
              Category = "02 Creation",
              meta = (ContentDir,
                      EditCondition = "LoadedUnit == nullptr",
                      ToolTip = "Folder for the new Blueprint. Use New from template to create a copy in different folders."))
    FDirectoryPath BlueprintOutputFolder;

    UPROPERTY(EditAnywhere,
              Category = "02 Creation",
              meta = (ContentDir,
                      EditCondition = "LoadedUnit == nullptr",
                      ToolTip = "Folder for the new attribute table, independent of the Blueprint and skeletal mesh."))
    FDirectoryPath AttributeTableOutputFolder;

    UPROPERTY(EditAnywhere,
              Category = "02 Creation",
              meta = (ContentDir,
                      EditCondition = "LoadedUnit == nullptr",
                      ToolTip = "Folder for the new skeletal mesh, independent of the Blueprint and attribute table."))
    FDirectoryPath SkeletalMeshOutputFolder;

    UPROPERTY(EditAnywhere, Category = "02 Creation", meta = (ToolTip = "Name without BP_, DT_ or SK_ prefixes. Used only when creating a new unit."))
    FString UnitName = TEXT("NewUnit");

    UPROPERTY(EditAnywhere,
              Category = "02 Creation",
              meta = (AllowAbstract = "false",
                      DisplayName = "Base Class",
                      EditCondition = "LoadedUnit == nullptr",
                      ToolTip = "Fighter base class or a configured Blueprint class. Its animation, controller, combat settings and abilities are inherited."))
    TSubclassOf<ATowerDefenseAICharacter> CreationParentClass;

    UPROPERTY(EditAnywhere, Category = "03 Equipment", meta = (ShowOnlyInnerProperties))
    FUnitEquipmentLoadout Equipment;

    UPROPERTY(EditAnywhere, Category = "04 Attribute sets")
    TObjectPtr<UUnitAttributeDefinition> StrengthAttributes;

    UPROPERTY(EditAnywhere, Category = "04 Attribute sets")
    TObjectPtr<UUnitAttributeDefinition> DexterityAttributes;

    UPROPERTY(EditAnywhere, Category = "04 Attribute sets")
    TObjectPtr<UUnitAttributeDefinition> HealthAttributes;

    UPROPERTY(
        EditAnywhere,
        Category = "04 Attribute sets",
        meta = (DisplayName = "Death Thresholds Attributes",
                ToolTip = "Attribute set containing DeathThresholds. Added to the other input sets. Can be empty if another set already provides the value."))
    TObjectPtr<UUnitAttributeDefinition> DeathThresholdAttributes;

    UPROPERTY(EditAnywhere, Category = "04 Attribute sets", meta = (ToolTip = "Optional. No reward contribution when empty."))
    TObjectPtr<UUnitAttributeDefinition> RewardAttributes;

    UPROPERTY(EditAnywhere, AdvancedDisplay, Category = "06 Unit settings")
    EUnitEditorTeam Team = EUnitEditorTeam::Defender;

    UPROPERTY(EditAnywhere, AdvancedDisplay, Category = "06 Unit settings", meta = (EditCondition = "Team == EUnitEditorTeam::Defender", EditConditionHides))
    EUnitAttackPattern AttackPattern = EUnitAttackPattern::Adjacent;

    UPROPERTY(EditAnywhere,
              AdvancedDisplay,
              Category = "06 Unit settings",
              meta = (ClampMin = "0", Units = "cm", DisplayName = "Attack range (cm)", EditCondition = "Team == EUnitEditorTeam::Defender", EditConditionHides))
    float AttackRange = 0.f;

    UPROPERTY(EditAnywhere,
              AdvancedDisplay,
              Category = "06 Unit settings",
              meta = (ClampMin = "1",
                      ClampMax = "20",
                      DisplayName = "Attack radius (cells)",
                      EditCondition = "Team == EUnitEditorTeam::Defender",
                      EditConditionHides))
    int32 AttackRadiusInCells = 1;

    UPROPERTY(EditAnywhere, AdvancedDisplay, Category = "06 Unit settings", meta = (AllowAbstract = "false"))
    TSubclassOf<AAIController> ControllerClass;

    UPROPERTY(VisibleAnywhere, Category = "01 Source")
    TObjectPtr<USkeletalMesh> SkeletalMesh;

    UPROPERTY(EditAnywhere, AdvancedDisplay, Category = "06 Unit settings", meta = (AllowAbstract = "false"))
    TSubclassOf<UAnimInstance> AnimationClass;

    UPROPERTY(EditAnywhere, AdvancedDisplay, Category = "06 Unit settings")
    FTransform MeshTransform;

    UPROPERTY(VisibleAnywhere,
              Category = "05 Computed attributes",
              meta = (TitleProperty = "Name",
                      EditFixedOrder,
                      ToolTip = "Generated values: attribute sets plus equipment. Repeated attributes are added together."))
    TArray<FUnitEditorAttribute> Attributes;

    UPROPERTY(EditAnywhere, AdvancedDisplay, Category = "07 Abilities", meta = (TitleProperty = "Ability"))
    TArray<FDefaultAbilityDescription> DefaultAbilities;

    UPROPERTY(EditAnywhere,
              AdvancedDisplay,
              Category = "07 Abilities",
              meta = (ToolTip = "Innate tags. All equipment tags are added automatically when saving."))
    FGameplayTagContainer DefaultTags;

    UPROPERTY(EditAnywhere, Category = "07 Shooting", meta = (EditCondition = "AttackPattern == EUnitAttackPattern::Ranged"))
    TSubclassOf<AProjectile> ProjectileClass;

    UPROPERTY(EditAnywhere, Category = "07 Shooting", meta = (EditCondition = "AttackPattern == EUnitAttackPattern::Ranged"))
    FName SpawnSocketName = TEXT("Weapon_Socket_L");

    UPROPERTY(EditAnywhere, Category = "07 Shooting", meta = (EditCondition = "AttackPattern == EUnitAttackPattern::Ranged"))
    FName TargetBlackboardKey = TEXT("AttackTarget");

private:
    void ReadCharacterSettings(ATowerDefenseAICharacter* Unit);
    bool ReadRecipe(USkeletalMesh* Mesh, UBlueprint* Blueprint, FText& OutError);
    bool ValidateInputs(FText& OutError) const;
    bool ComposeAttributes(TArray<FUnitEditorAttribute>& OutAttributes, FText& OutError) const;
    USkeletalMesh* BuildMesh(FText& OutError) const;
    void WriteMeshRecipe(USkeletalMesh* Mesh, UBlueprint* Blueprint) const;
    bool AreAbilitiesValid(FText& OutError) const;
    bool AreAttributesValid(FText& OutError) const;
    void ApplyCharacterSettings(ATowerDefenseAICharacter* Unit) const;
    void ApplyAttributeTable(UAbilitySystemComponent* AbilitySystem, UDataTable* Table) const;
    bool CreateAssets(USkeletalMesh* PreparedMesh, const FString& BlueprintPath, const FString& TablePath, const FString& MeshPath, FText& OutError);
};
