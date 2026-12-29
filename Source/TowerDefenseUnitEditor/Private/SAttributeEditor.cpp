// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "SAttributeEditor.h"

#include "Editor.h"
#include "IDetailsView.h"
#include "Misc/MessageDialog.h"
#include "PropertyEditorModule.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "AttributeEditor"

void SAttributeEditor::Construct(const FArguments&)
{
    FDetailsViewArgs Args;
    Args.bAllowSearch = true;
    Args.bHideSelectionTip = true;
    Args.NameAreaSettings = FDetailsViewArgs::HideNameArea;
    FPropertyEditorModule& Properties = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
    DestinationDetails = Properties.CreateDetailView(Args);
    AttributeDetails = Properties.CreateDetailView(Args);
    DestinationDetails->OnFinishedChangingProperties().AddSP(this, &SAttributeEditor::OnChanged);
    AttributeDetails->OnFinishedChangingProperties().AddSP(this, &SAttributeEditor::OnChanged);
    UAttributeEditorModel* NewModel = NewObject<UAttributeEditorModel>();
    NewModel->InitializeNew();
    SetModel(NewModel);
    Status = LOCTEXT(
        "Instructions",
        "Add attributes and their base values, then choose an asset name and folder. Repeated attributes are added together; explicit zeroes are preserved.");
    ChildSlot[SNew(SBorder).Padding(
        10)[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[MakeToolbar()]
            + SVerticalBox::Slot().FillHeight(
                1.f)[SNew(SScrollBox) + SScrollBox::Slot()[DestinationDetails.ToSharedRef()] + SScrollBox::Slot().Padding(0, 8)[AttributeDetails.ToSharedRef()]]
            + SVerticalBox::Slot().AutoHeight().Padding(3, 8)[SNew(STextBlock).AutoWrapText(true).Text_Lambda([this] { return Status; })]]];
}

TSharedRef<SWidget> SAttributeEditor::MakeToolbar()
{
    return SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth().Padding(3)[SNew(SButton).Text(LOCTEXT("New", "New Set")).OnClicked(this, &SAttributeEditor::NewSet)]
        + SHorizontalBox::Slot().AutoWidth().Padding(3)[SNew(SButton).Text(LOCTEXT("Load", "Load")).OnClicked(this, &SAttributeEditor::LoadSet)]
        + SHorizontalBox::Slot().AutoWidth().Padding(
            3)[SNew(SButton)
                   .Text(LOCTEXT("SaveNew", "Save New Asset"))
                   .ToolTipText(LOCTEXT("SaveNewHint", "Create a set using Asset Name and Output Folder. Choose an unused name to save a copy."))
                   .OnClicked(this, &SAttributeEditor::SaveSet, true)]
        + SHorizontalBox::Slot().AutoWidth().Padding(
            3)[SNew(SButton)
                   .Text(LOCTEXT("SaveChanges", "Save Changes"))
                   .ToolTipText(LOCTEXT("SaveChangesHint", "Update Loaded Asset. The name and folder are used only when creating a new asset."))
                   .IsEnabled_Lambda([this] { return IsValid(Model->GetLoadedAsset()); })
                   .OnClicked(this, &SAttributeEditor::SaveSet, false)]
        + SHorizontalBox::Slot().AutoWidth().Padding(3)[SNew(SButton)
                                                            .Text(LOCTEXT("Browse", "Browse Asset"))
                                                            .IsEnabled_Lambda([this] { return IsValid(Model->GetLoadedAsset()); })
                                                            .OnClicked(this, &SAttributeEditor::BrowseAsset)];
}

bool SAttributeEditor::CanClose() const
{
    return !bFormChanged || FMessageDialog::Open(EAppMsgType::YesNo, LOCTEXT("Discard", "Discard unsaved attribute form changes?")) == EAppReturnType::Yes;
}

void SAttributeEditor::SetModel(UAttributeEditorModel* NewModel)
{
    Model.Reset(NewModel);
    DestinationDetails->SetObject(NewModel);
    AttributeDetails->SetObject(NewModel->GetDraft());
    bFormChanged = false;
}

void SAttributeEditor::OnChanged(const FPropertyChangedEvent& Event)
{
    if (Event.GetPropertyName() != GET_MEMBER_NAME_CHECKED(UAttributeEditorModel, SourceAsset))
    {
        bFormChanged = true;
        Status = LOCTEXT("Modified", "Unsaved form changes.");
    }
}

FReply SAttributeEditor::NewSet()
{
    if (CanClose())
    {
        UAttributeEditorModel* NewModel = NewObject<UAttributeEditorModel>();
        NewModel->InitializeNew();
        SetModel(NewModel);
        Status = LOCTEXT("NewSet", "New set. Add only the required UAICharacterAttributeSet attributes.");
    }
    return FReply::Handled();
}

FReply SAttributeEditor::LoadSet()
{
    if (CanClose())
    {
        TStrongObjectPtr<UAttributeEditorModel> Candidate(NewObject<UAttributeEditorModel>());
        if (Candidate->Load(Model->SourceAsset, Status))
        {
            SetModel(Candidate.Get());
        }
    }
    return FReply::Handled();
}

FReply SAttributeEditor::SaveSet(bool bCreateNew)
{
    bFormChanged = !Model->Save(bCreateNew, Status);
    DestinationDetails->ForceRefresh();
    return FReply::Handled();
}

FReply SAttributeEditor::BrowseAsset() const
{
    if (UUnitAttributeDefinition* Asset = Model->GetLoadedAsset(); IsValid(Asset))
    {
        GEditor->SyncBrowserToObjects(TArray<UObject*>{ Asset });
    }
    return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
