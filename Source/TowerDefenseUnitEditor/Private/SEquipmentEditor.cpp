// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "SEquipmentEditor.h"

#include "Editor.h"
#include "IDetailsView.h"
#include "Misc/MessageDialog.h"
#include "PropertyEditorModule.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "EquipmentEditor"

void SEquipmentEditor::Construct(const FArguments&)
{
    FDetailsViewArgs Args;
    Args.bAllowSearch = true;
    Args.bHideSelectionTip = true;
    Args.NameAreaSettings = FDetailsViewArgs::HideNameArea;
    FPropertyEditorModule& Properties = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
    DestinationDetails = Properties.CreateDetailView(Args);
    ItemDetails = Properties.CreateDetailView(Args);
    DestinationDetails->OnFinishedChangingProperties().AddSP(this, &SEquipmentEditor::OnChanged);
    ItemDetails->OnFinishedChangingProperties().AddSP(this, &SEquipmentEditor::OnChanged);
    UEquipmentEditorModel* NewModel = NewObject<UEquipmentEditorModel>();
    NewModel->InitializeNew();
    SetModel(NewModel);
    Status = LOCTEXT("Instructions",
                     "Fill in the item, asset name and folder, then save a new asset. To edit an existing asset, select Source Asset and click Load.");
    ChildSlot[SNew(SBorder).Padding(
        10)[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[MakeToolbar()]
            + SVerticalBox::Slot().FillHeight(
                1.f)[SNew(SScrollBox) + SScrollBox::Slot()[DestinationDetails.ToSharedRef()] + SScrollBox::Slot().Padding(0, 8)[ItemDetails.ToSharedRef()]]
            + SVerticalBox::Slot().AutoHeight().Padding(3, 8)[SNew(STextBlock).AutoWrapText(true).Text_Lambda([this] { return Status; })]]];
}

TSharedRef<SWidget> SEquipmentEditor::MakeToolbar()
{
    return SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth().Padding(3)[SNew(SButton).Text(LOCTEXT("New", "New")).OnClicked(this, &SEquipmentEditor::NewItem)]
        + SHorizontalBox::Slot().AutoWidth().Padding(3)[SNew(SButton).Text(LOCTEXT("Load", "Load")).OnClicked(this, &SEquipmentEditor::LoadItem)]
        + SHorizontalBox::Slot().AutoWidth().Padding(
            3)[SNew(SButton)
                   .Text(LOCTEXT("SaveNew", "Save New Asset"))
                   .ToolTipText(LOCTEXT("SaveNewHint", "Create an asset using Asset Name and Output Folder. Choose an unused name to save a copy."))
                   .OnClicked(this, &SEquipmentEditor::SaveItem, true)]
        + SHorizontalBox::Slot().AutoWidth().Padding(
            3)[SNew(SButton)
                   .Text(LOCTEXT("SaveChanges", "Save Changes"))
                   .ToolTipText(LOCTEXT("SaveChangesHint", "Update Loaded Asset. The name and folder are used only when creating a new asset."))
                   .IsEnabled_Lambda([this] { return IsValid(Model->GetLoadedAsset()); })
                   .OnClicked(this, &SEquipmentEditor::SaveItem, false)]
        + SHorizontalBox::Slot().AutoWidth().Padding(3)[SNew(SButton)
                                                            .Text(LOCTEXT("Browse", "Browse Asset"))
                                                            .IsEnabled_Lambda([this] { return IsValid(Model->GetLoadedAsset()); })
                                                            .OnClicked(this, &SEquipmentEditor::BrowseAsset)];
}

bool SEquipmentEditor::CanClose() const
{
    return !bFormChanged || FMessageDialog::Open(EAppMsgType::YesNo, LOCTEXT("Discard", "Discard unsaved equipment form changes?")) == EAppReturnType::Yes;
}

void SEquipmentEditor::SetModel(UEquipmentEditorModel* NewModel)
{
    Model.Reset(NewModel);
    DestinationDetails->SetObject(NewModel);
    ItemDetails->SetObject(NewModel->GetDraft());
    bFormChanged = false;
}

void SEquipmentEditor::OnChanged(const FPropertyChangedEvent& Event)
{
    if (Event.GetPropertyName() != GET_MEMBER_NAME_CHECKED(UEquipmentEditorModel, SourceAsset))
    {
        bFormChanged = true;
        Status = LOCTEXT("Modified", "Unsaved form changes.");
    }
}

FReply SEquipmentEditor::NewItem()
{
    if (CanClose())
    {
        UEquipmentEditorModel* NewModel = NewObject<UEquipmentEditorModel>();
        NewModel->InitializeNew();
        SetModel(NewModel);
        Status = LOCTEXT("NewItem", "New item. Select a slot and mesh, then configure bonuses and tags.");
    }
    return FReply::Handled();
}

FReply SEquipmentEditor::LoadItem()
{
    if (CanClose())
    {
        TStrongObjectPtr<UEquipmentEditorModel> Candidate(NewObject<UEquipmentEditorModel>());
        if (Candidate->Load(Model->SourceAsset, Status))
        {
            SetModel(Candidate.Get());
        }
    }
    return FReply::Handled();
}

FReply SEquipmentEditor::SaveItem(bool bCreateNew)
{
    if (Model->Save(bCreateNew, Status))
    {
        bFormChanged = false;
    }
    else
    {
        bFormChanged = true;
    }
    DestinationDetails->ForceRefresh();
    return FReply::Handled();
}

FReply SEquipmentEditor::BrowseAsset() const
{
    if (UUnitEquipmentDefinition* Asset = Model->GetLoadedAsset(); IsValid(Asset))
    {
        GEditor->SyncBrowserToObjects(TArray<UObject*>{ Asset });
    }
    return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
