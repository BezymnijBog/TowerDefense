// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "AttributeEditorModel.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"

class IDetailsView;
struct FPropertyChangedEvent;

class SAttributeEditor : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SAttributeEditor) {}
    SLATE_END_ARGS()

    void Construct(const FArguments& Arguments);
    bool CanClose() const;

private:
    TSharedRef<SWidget> MakeToolbar();
    void SetModel(UAttributeEditorModel* NewModel);
    void OnChanged(const FPropertyChangedEvent& Event);
    FReply NewSet();
    FReply LoadSet();
    FReply SaveSet(bool bCreateNew);
    FReply BrowseAsset() const;

    TStrongObjectPtr<UAttributeEditorModel> Model;
    TSharedPtr<IDetailsView> DestinationDetails;
    TSharedPtr<IDetailsView> AttributeDetails;
    FText Status;
    bool bFormChanged = false;
};
