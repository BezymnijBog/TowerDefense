// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "UnitEditorModel.h"

#include "AI/TowerDefenseAICharacter.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "DataAssetEditorUtils.h"
#include "Engine/Blueprint.h"
#include "Engine/DataTable.h"
#include "Engine/SkeletalMesh.h"
#include "FileHelpers.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "ScopedTransaction.h"
#include "UnitMeshEditorModel.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
bool HasAsset(const FString& Path)
{
    return FindPackage(nullptr, *Path) || FPackageName::DoesPackageExist(Path);
}
} // namespace

bool UUnitEditorModel::GetAssetPaths(FString& BlueprintPath, FString& TablePath, FString& MeshPath, FText& OutError) const
{
    if (IsValid(LoadedUnit) && IsValid(AttributeTable) && IsValid(SkeletalMesh))
    {
        BlueprintPath = LoadedUnit->GetOutermost()->GetName();
        TablePath = AttributeTable->GetOutermost()->GetName();
        MeshPath = SkeletalMesh->GetOutermost()->GetName();
        return true;
    }
    if (UnitName.IsEmpty())
    {
        OutError = FText::FromString(TEXT("Enter a unit name without BP_, DT_ or SK_ prefixes."));
        return false;
    }
    return DataAssetEditor::MakeAssetPath(TEXT("BP_") + UnitName, BlueprintOutputFolder.Path, BlueprintPath, OutError)
        && DataAssetEditor::MakeAssetPath(TEXT("DT_") + UnitName, AttributeTableOutputFolder.Path, TablePath, OutError)
        && DataAssetEditor::MakeAssetPath(TEXT("SK_") + UnitName, SkeletalMeshOutputFolder.Path, MeshPath, OutError);
}

bool UUnitEditorModel::Save(FText& OutError)
{
    if (!DataAssetEditor::CanSave(OutError) || !RefreshAttributes(OutError) || !Validate(OutError))
    {
        return false;
    }
    if (IsValid(LoadedUnit) && LoadedUnit->ParentClass != CreationParentClass)
    {
        OutError = FText::FromString(TEXT("Changing the base class requires creating a new unit."));
        return false;
    }
    FString BlueprintPath, TablePath, MeshPath;
    if (!GetAssetPaths(BlueprintPath, TablePath, MeshPath, OutError))
    {
        return false;
    }
    const bool bNew = !IsValid(LoadedUnit);
    if (bNew && (HasAsset(BlueprintPath) || HasAsset(TablePath) || HasAsset(MeshPath)))
    {
        OutError = FText::FromString(TEXT("A destination asset already exists. Choose another unit name or folder, or open the generated unit."));
        return false;
    }
    const TStrongObjectPtr<USkeletalMesh> PreparedMesh(BuildMesh(OutError));
    if (!IsValid(PreparedMesh.Get()))
    {
        return false;
    }
    const FScopedTransaction Transaction(FText::FromString(TEXT("Assemble Tower Defense unit")));
    if (bNew)
    {
        if (!CreateAssets(PreparedMesh.Get(), BlueprintPath, TablePath, MeshPath, OutError))
        {
            return false;
        }
    }
    else if (!UUnitMeshEditorModel::UpdateMesh(PreparedMesh.Get(), SkeletalMesh, OutError))
    {
        return false;
    }
    if (!ApplyTo(LoadedUnit, AttributeTable, SkeletalMesh, OutError))
    {
        return false;
    }
    const TArray<UPackage*> Packages{ LoadedUnit->GetOutermost(), AttributeTable->GetOutermost(), SkeletalMesh->GetOutermost() };
    if (FEditorFileUtils::PromptForCheckoutAndSave(Packages, false, false) != FEditorFileUtils::PR_Success)
    {
        OutError = FText::FromString(TEXT("The three assets were updated in memory, but saving was cancelled or failed. Retry Save unit."));
        return false;
    }
    OutError = FText::FromString(TEXT("Saved unit Blueprint, attribute table and assembled skeletal mesh."));
    return true;
}

bool UUnitEditorModel::CreateAssets(USkeletalMesh* Mesh, const FString& BlueprintPath, const FString& TablePath, const FString& MeshPath, FText& OutError)
{
    if (!Mesh->Rename(*FPackageName::GetLongPackageAssetName(MeshPath), CreatePackage(*MeshPath), REN_DontCreateRedirectors | REN_NonTransactional))
    {
        OutError = FText::FromString(TEXT("Unable to create the destination mesh package."));
        return false;
    }
    Mesh->ClearFlags(RF_Transient);
    Mesh->SetFlags(RF_Public | RF_Standalone | RF_Transactional);
    FAssetRegistryModule::AssetCreated(Mesh);
    SkeletalMesh = Mesh;
    AttributeTable =
        NewObject<UDataTable>(CreatePackage(*TablePath), *FPackageName::GetLongPackageAssetName(TablePath), RF_Public | RF_Standalone | RF_Transactional);
    AttributeTable->RowStruct = FAttributeMetaData::StaticStruct();
    FAssetRegistryModule::AssetCreated(AttributeTable);
    LoadedUnit = FKismetEditorUtilities::CreateBlueprint(CreationParentClass,
                                                         CreatePackage(*BlueprintPath),
                                                         *FPackageName::GetLongPackageAssetName(BlueprintPath),
                                                         BPTYPE_Normal,
                                                         UBlueprint::StaticClass(),
                                                         UBlueprintGeneratedClass::StaticClass());
    if (!IsValid(LoadedUnit))
    {
        OutError = FText::FromString(TEXT("Blueprint creation failed. The mesh and table remain in memory; inspect the editor log."));
        return false;
    }
    FAssetRegistryModule::AssetCreated(LoadedUnit);
    SourceUnit = LoadedUnit;
    return true;
}
