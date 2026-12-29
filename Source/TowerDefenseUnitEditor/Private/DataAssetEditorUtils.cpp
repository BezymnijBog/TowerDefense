// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "DataAssetEditorUtils.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Editor.h"
#include "Engine/DataAsset.h"
#include "Engine/Engine.h"
#include "FileHelpers.h"
#include "Misc/PackageName.h"
#include "ScopedTransaction.h"
#include "UObject/Package.h"

#define LOCTEXT_NAMESPACE "DataAssetEditor"

bool DataAssetEditor::CanSave(FText& OutStatus)
{
    if (!IsValid(GEditor) || IsValid(GEditor->PlayWorld))
    {
        OutStatus = LOCTEXT("StopPIE", "Stop Play / Simulate before saving assets.");
        return false;
    }
    return true;
}

bool DataAssetEditor::MakeAssetPath(const FString& Name, const FString& Folder, FString& OutPath, FText& OutStatus)
{
    OutPath = Folder / Name;
    if (Name.IsEmpty() || Name.Contains(TEXT("/")) || Name.Contains(TEXT(".")) || !(Folder == TEXT("/Game") || Folder.StartsWith(TEXT("/Game/")))
        || !FPackageName::IsValidLongPackageName(OutPath, false, &OutStatus))
    {
        OutStatus = LOCTEXT("InvalidPath", "Choose a valid asset name without an extension and a folder under /Game.");
        return false;
    }
    return true;
}

UDataAsset* DataAssetEditor::CreateAssetCopy(const UDataAsset* Draft, const FString& Path, FText& OutStatus)
{
    if (FPackageName::DoesPackageExist(Path) || FindPackage(nullptr, *Path))
    {
        OutStatus = LOCTEXT("AlreadyExists", "An asset already exists at this path. Choose another name or load it for editing.");
        return nullptr;
    }
    UDataAsset* Asset = DuplicateObject<UDataAsset>(Draft, CreatePackage(*Path), *FPackageName::GetLongPackageAssetName(Path));
    Asset->ClearFlags(RF_Transient);
    Asset->SetFlags(RF_Public | RF_Standalone | RF_Transactional);
    FAssetRegistryModule::AssetCreated(Asset);
    return Asset;
}

bool DataAssetEditor::SaveDraft(UDataAsset* Draft, UDataAsset* Asset, FText& OutStatus)
{
    const FScopedTransaction Transaction(LOCTEXT("EditAsset", "Edit Data Asset"));
    Asset->Modify();
    Asset->PreEditChange(nullptr);
    UEngine::FCopyPropertiesForUnrelatedObjectsParams CopyParams;
    // Include default values, so cleared lists and explicit zeroes replace previous values.
    CopyParams.bDoDelta = false;
    UEngine::CopyPropertiesForUnrelatedObjects(Draft, Asset, CopyParams);
    Asset->PostEditChange();
    std::ignore = Asset->MarkPackageDirty();
    const TArray<UPackage*> Packages{ Asset->GetOutermost() };
    if (FEditorFileUtils::PromptForCheckoutAndSave(Packages, false, false) != FEditorFileUtils::PR_Success)
    {
        OutStatus = LOCTEXT("SaveFailed", "Changes were applied in memory, but saving was cancelled or failed. Retry saving.");
        return false;
    }
    OutStatus = FText::Format(LOCTEXT("Saved", "Asset saved: {0}"), FText::FromString(Asset->GetPathName()));
    return true;
}

#undef LOCTEXT_NAMESPACE
