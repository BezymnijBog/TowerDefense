// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "AttributeEditorModel.h"

#include "DataAssetEditorUtils.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"

#define LOCTEXT_NAMESPACE "AttributeEditor"

UAttributeEditorModel::UAttributeEditorModel()
{
    OutputFolder.Path = TEXT("/Game/TowerDefense/Core/Miscellaneous/AttributeSets");
}

void UAttributeEditorModel::InitializeNew()
{
    Draft = NewObject<UUnitAttributeDefinition>(this, NAME_None, RF_Transactional);
}

bool UAttributeEditorModel::Load(UUnitAttributeDefinition* Asset, FText& OutStatus)
{
    if (!IsValid(Asset))
    {
        OutStatus = LOCTEXT("ChooseSource", "Select an attribute set asset in Source Asset.");
        return false;
    }
    Draft = DuplicateObject<UUnitAttributeDefinition>(Asset, this);
    Draft->ClearFlags(RF_Public | RF_Standalone);
    Draft->SetFlags(RF_Transactional);
    SourceAsset = Asset;
    LoadedAsset = Asset;
    AssetName = Asset->GetName();
    OutputFolder.Path = FPackageName::GetLongPackagePath(Asset->GetOutermost()->GetName());
    bPendingNewSave = false;
    OutStatus = LOCTEXT("Loaded", "Attribute set loaded. Save changes or choose a different name to save a copy.");
    return true;
}

UUnitAttributeDefinition* UAttributeEditorModel::GetSaveTarget(bool bCreateNew, FText& OutStatus)
{
    if (!bCreateNew)
    {
        if (!IsValid(LoadedAsset))
        {
            OutStatus = LOCTEXT("NoLoadedAsset", "Load an existing attribute set asset first.");
        }
        return LoadedAsset;
    }
    FString Path;
    if (!DataAssetEditor::MakeAssetPath(AssetName, OutputFolder.Path, Path, OutStatus))
    {
        return nullptr;
    }
    if (bPendingNewSave && IsValid(LoadedAsset) && LoadedAsset->GetOutermost()->GetName() == Path)
    {
        return LoadedAsset;
    }
    UUnitAttributeDefinition* Asset = Cast<UUnitAttributeDefinition>(DataAssetEditor::CreateAssetCopy(Draft, Path, OutStatus));
    if (IsValid(Asset))
    {
        LoadedAsset = Asset;
        SourceAsset = Asset;
        bPendingNewSave = true;
    }
    return Asset;
}

bool UAttributeEditorModel::Save(bool bCreateNew, FText& OutStatus)
{
    if (!DataAssetEditor::CanSave(OutStatus) || !IsValid(Draft) || !Draft->Validate(OutStatus))
    {
        return false;
    }
    UUnitAttributeDefinition* Asset = GetSaveTarget(bCreateNew, OutStatus);
    if (!IsValid(Asset) || !DataAssetEditor::SaveDraft(Draft, Asset, OutStatus))
    {
        return false;
    }
    bPendingNewSave = false;
    return true;
}

#undef LOCTEXT_NAMESPACE
