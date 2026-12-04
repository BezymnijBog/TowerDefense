// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "Attributes/UnitAttributeDefinition.h"
#include "Engine/EngineTypes.h"
#include "AttributeEditorModel.generated.h"

UCLASS(Transient)
class UAttributeEditorModel : public UObject
{
    GENERATED_BODY()

public:
    UAttributeEditorModel();
    void InitializeNew();
    bool Load(UUnitAttributeDefinition* Asset, FText& OutStatus);
    bool Save(bool bCreateNew, FText& OutStatus);
    UUnitAttributeDefinition* GetDraft() const { return Draft; }
    UUnitAttributeDefinition* GetLoadedAsset() const { return LoadedAsset; }

    UPROPERTY(EditAnywhere, Category = "Source")
    TObjectPtr<UUnitAttributeDefinition> SourceAsset;

    UPROPERTY(VisibleAnywhere, Category = "Source")
    TObjectPtr<UUnitAttributeDefinition> LoadedAsset;

    UPROPERTY(EditAnywhere, Category = "Save new asset")
    FString AssetName = TEXT("DA_NewAttributes");

    UPROPERTY(EditAnywhere, Category = "Save new asset", meta = (ContentDir))
    FDirectoryPath OutputFolder;

private:
    UUnitAttributeDefinition* GetSaveTarget(bool bCreateNew, FText& OutStatus);

    UPROPERTY(Transient)
    TObjectPtr<UUnitAttributeDefinition> Draft;

    bool bPendingNewSave = false;
};
