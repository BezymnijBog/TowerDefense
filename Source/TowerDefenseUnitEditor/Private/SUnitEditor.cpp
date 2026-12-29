// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "SUnitEditor.h"

#include "AI/TowerDefenseAICharacter.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "Engine/DataTable.h"
#include "Engine/SkeletalMesh.h"
#include "IDetailsView.h"
#include "Misc/MessageDialog.h"
#include "PropertyEditorModule.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SUnitEditor::Construct(const FArguments&)
{
    Model.Reset(NewObject<UUnitEditorModel>(GetTransientPackage(), NAME_None, RF_Transactional));
    Model->UseParentDefaults();
    FDetailsViewArgs Args;
    Args.bAllowSearch = true;
    Args.bHideSelectionTip = true;
    Args.NameAreaSettings = FDetailsViewArgs::HideNameArea;
    Details = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreateDetailView(Args);
    Details->SetObject(Model.Get());
    Details->OnFinishedChangingProperties().AddSP(this, &SUnitEditor::OnChanged);
    ChildSlot[SNew(SBorder).Padding(
        10)[SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(
                0, 0, 0, 8)[SNew(SHorizontalBox)
                            + SHorizontalBox::Slot().AutoWidth().Padding(
                                3)[SNew(SButton).Text(FText::FromString(TEXT("Open unit"))).OnClicked(this, &SUnitEditor::OpenUnit)]
                            + SHorizontalBox::Slot().AutoWidth().Padding(
                                3)[SNew(SButton).Text(FText::FromString(TEXT("New unit"))).OnClicked(this, &SUnitEditor::NewBlank)]
                            + SHorizontalBox::Slot().AutoWidth().Padding(
                                3)[SNew(SButton).Text(FText::FromString(TEXT("New from template"))).OnClicked(this, &SUnitEditor::NewFromTemplate)]
                            + SHorizontalBox::Slot().AutoWidth().Padding(
                                3)[SNew(SButton).Text(FText::FromString(TEXT("Save unit"))).OnClicked(this, &SUnitEditor::SaveUnit)]
                            + SHorizontalBox::Slot().AutoWidth().Padding(
                                3)[SNew(SButton).Text(FText::FromString(TEXT("Browse assets"))).OnClicked(this, &SUnitEditor::BrowseAssets)]]
            + SVerticalBox::Slot().AutoHeight().Padding(3, 0, 3, 8)
                  [SNew(STextBlock)
                       .AutoWrapText(true)
                       .Text(FText::FromString(TEXT(
                           "Choose a base class, head, body and Strength / Dexterity / Health sets. Death Thresholds can use a separate set. Hands, quiver and Reward are optional. Save generates a Blueprint, attribute table and skeletal mesh. Advanced settings inherit from the base class.")))]
            + SVerticalBox::Slot().FillHeight(1.f)[Details.ToSharedRef()]
            + SVerticalBox::Slot().AutoHeight().Padding(3, 8)[SNew(STextBlock).AutoWrapText(true).Text_Lambda([this] { return GetDestinationText(); })]
            + SVerticalBox::Slot().AutoHeight().Padding(3)[SNew(STextBlock).AutoWrapText(true).Text_Lambda([this] { return Status; })]]];
}

bool SUnitEditor::CanClose() const
{
    return !bFormChanged || FMessageDialog::Open(EAppMsgType::YesNo, FText::FromString(TEXT("Discard unsaved unit form changes?"))) == EAppReturnType::Yes;
}

void SUnitEditor::OnChanged(const FPropertyChangedEvent& Event)
{
    if (Event.GetPropertyName() == GET_MEMBER_NAME_CHECKED(UUnitEditorModel, SourceUnit))
    {
        return;
    }
    if (Event.GetPropertyName() == GET_MEMBER_NAME_CHECKED(UUnitEditorModel, CreationParentClass) && !IsValid(Model->LoadedUnit))
    {
        Model->UseParentDefaults();
    }
    bFormChanged = true;
    Status = FText::FromString(TEXT("Unsaved form changes."));
    Model->RefreshAttributes(Status);
    Details->ForceRefresh();
}

void SUnitEditor::SetModel(UUnitEditorModel* NewModel)
{
    Model.Reset(NewModel);
    Details->SetObject(NewModel);
    bFormChanged = false;
}

FReply SUnitEditor::OpenUnit()
{
    if (CanClose())
    {
        TStrongObjectPtr<UUnitEditorModel> Candidate(NewObject<UUnitEditorModel>());
        if (Candidate->LoadUnit(Model->SourceUnit, Status))
        {
            SetModel(Candidate.Get());
            Status = FText::FromString(TEXT("Loaded unit and its source asset recipe."));
        }
    }
    return FReply::Handled();
}

FReply SUnitEditor::NewBlank()
{
    if (CanClose())
    {
        UUnitEditorModel* NewModel = NewObject<UUnitEditorModel>();
        NewModel->CreationParentClass = Model->CreationParentClass;
        NewModel->BlueprintOutputFolder = Model->BlueprintOutputFolder;
        NewModel->AttributeTableOutputFolder = Model->AttributeTableOutputFolder;
        NewModel->SkeletalMeshOutputFolder = Model->SkeletalMeshOutputFolder;
        NewModel->UseParentDefaults();
        SetModel(NewModel);
        Status = FText::FromString(TEXT("New unit. Select the input assets, enter a unit name and choose the three output folders independently."));
    }
    return FReply::Handled();
}

FReply SUnitEditor::NewFromTemplate()
{
    if (!CanClose())
    {
        return FReply::Handled();
    }
    UBlueprint* Source = Model->SourceUnit;
    if (!IsValid(Source) || !IsValid(Source->GeneratedClass) || !Source->GeneratedClass->IsChildOf(ATowerDefenseAICharacter::StaticClass())
        || Source->Status == BS_Error)
    {
        Status = FText::FromString(TEXT("Select a compiled fighter Blueprint in Unit / template Blueprint."));
        return FReply::Handled();
    }
    TStrongObjectPtr<UUnitEditorModel> Candidate(NewObject<UUnitEditorModel>());
    FText RecipeError;
    const bool bHasRecipe = Candidate->LoadUnit(Source, RecipeError);
    const FGameplayTagContainer InnateTags = Candidate->DefaultTags;
    Candidate->CreationParentClass = Source->GeneratedClass;
    Candidate->UseParentDefaults();
    if (bHasRecipe)
    {
        Candidate->DefaultTags = InnateTags;
    }
    else
    {
        Candidate->BlueprintOutputFolder = Model->BlueprintOutputFolder;
        Candidate->AttributeTableOutputFolder = Model->AttributeTableOutputFolder;
        Candidate->SkeletalMeshOutputFolder = Model->SkeletalMeshOutputFolder;
    }
    Candidate->LoadedUnit = nullptr;
    Candidate->AttributeTable = nullptr;
    Candidate->SkeletalMesh = nullptr;
    Candidate->CreationTemplate = Source;
    Candidate->SourceUnit = Source;
    Candidate->UnitName = Source->GetName() + TEXT("_Copy");
    Candidate->UnitName.RemoveFromStart(TEXT("BP_"));
    Candidate->RefreshAttributes(RecipeError);
    SetModel(Candidate.Get());
    Status = FText::FromString(TEXT("Template selected as base class. Choose the input assets and save an independent set of three output assets."));
    return FReply::Handled();
}

FText SUnitEditor::GetDestinationText() const
{
    FString BlueprintPath, TablePath, MeshPath;
    FText Error;
    return Model->GetAssetPaths(BlueprintPath, TablePath, MeshPath, Error) ? FText::FromString(BlueprintPath + TEXT("\n") + TablePath + TEXT("\n") + MeshPath) :
                                                                             Error;
}

FReply SUnitEditor::SaveUnit()
{
    bFormChanged = !Model->Save(Status);
    Details->ForceRefresh();
    return FReply::Handled();
}

FReply SUnitEditor::BrowseAssets() const
{
    TArray<UObject*> Assets;
    if (IsValid(Model->LoadedUnit))
    {
        Assets.Add(Model->LoadedUnit);
    }
    if (IsValid(Model->AttributeTable))
    {
        Assets.Add(Model->AttributeTable);
    }
    if (IsValid(Model->SkeletalMesh))
    {
        Assets.Add(Model->SkeletalMesh);
    }
    if (!Assets.IsEmpty())
    {
        GEditor->SyncBrowserToObjects(Assets);
    }
    return FReply::Handled();
}
