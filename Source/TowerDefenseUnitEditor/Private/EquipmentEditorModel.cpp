// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "EquipmentEditorModel.h"

#include "DataAssetEditorUtils.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"

#define LOCTEXT_NAMESPACE "EquipmentEditor"

UEquipmentEditorModel::UEquipmentEditorModel()
{
    OutputFolder.Path = TEXT("/Game/TowerDefense/Core/Miscellaneous/Equipment");
}

void UEquipmentEditorModel::InitializeNew()
{
    Draft = NewObject<UUnitEquipmentDefinition>(this, NAME_None, RF_Transactional);
}

bool UEquipmentEditorModel::Load(UUnitEquipmentDefinition* Asset, FText& OutStatus)
{
    if (!IsValid(Asset))
    {
        OutStatus = LOCTEXT("ChooseSource", "Select an equipment asset in Source Asset.");
        return false;
    }
    Draft = DuplicateObject<UUnitEquipmentDefinition>(Asset, this);
    Draft->ClearFlags(RF_Public | RF_Standalone);
    Draft->SetFlags(RF_Transactional);
    SourceAsset = Asset;
    LoadedAsset = Asset;
    AssetName = Asset->GetName();
    OutputFolder.Path = FPackageName::GetLongPackagePath(Asset->GetOutermost()->GetName());
    bPendingNewSave = false;
    OutStatus = LOCTEXT("Loaded", "Asset loaded. Save changes or choose a different name to save a copy.");
    return true;
}

bool UEquipmentEditorModel::GetNewAssetPath(FString& OutPath, FText& OutStatus) const
{
    return DataAssetEditor::MakeAssetPath(AssetName, OutputFolder.Path, OutPath, OutStatus);
}

UUnitEquipmentDefinition* UEquipmentEditorModel::GetSaveTarget(bool bCreateNew, FText& OutStatus)
{
    if (!bCreateNew)
    {
        if (!IsValid(LoadedAsset))
        {
            OutStatus = LOCTEXT("NoLoadedAsset", "Load an existing asset first.");
        }
        return LoadedAsset;
    }
    FString Path;
    if (!GetNewAssetPath(Path, OutStatus))
    {
        return nullptr;
    }
    if (bPendingNewSave && IsValid(LoadedAsset) && LoadedAsset->GetOutermost()->GetName() == Path)
    {
        return LoadedAsset;
    }
    UUnitEquipmentDefinition* Asset = Cast<UUnitEquipmentDefinition>(DataAssetEditor::CreateAssetCopy(Draft, Path, OutStatus));
    if (IsValid(Asset))
    {
        LoadedAsset = Asset;
        SourceAsset = Asset;
        bPendingNewSave = true;
    }
    return Asset;
}

bool UEquipmentEditorModel::Save(bool bCreateNew, FText& OutStatus)
{
    if (!DataAssetEditor::CanSave(OutStatus) || !IsValid(Draft) || !Draft->Validate(Draft->Slot, OutStatus))
    {
        return false;
    }
    UUnitEquipmentDefinition* Asset = GetSaveTarget(bCreateNew, OutStatus);
    if (!IsValid(Asset) || !DataAssetEditor::SaveDraft(Draft, Asset, OutStatus))
    {
        return false;
    }
    bPendingNewSave = false;
    return true;
}

#undef LOCTEXT_NAMESPACE
