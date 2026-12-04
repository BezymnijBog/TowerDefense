// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "UnitEditorModel.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"

class IDetailsView;
struct FPropertyChangedEvent;

class SUnitEditor : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SUnitEditor) {}
    SLATE_END_ARGS()

    void Construct(const FArguments& Arguments);
    bool CanClose() const;

private:
    void OnChanged(const FPropertyChangedEvent& Event);
    void SetModel(UUnitEditorModel* NewModel);

    FReply OpenUnit();
    FReply NewBlank();
    FReply NewFromTemplate();
    FText GetDestinationText() const;
    FReply SaveUnit();
    FReply BrowseAssets() const;

    TStrongObjectPtr<UUnitEditorModel> Model;
    TSharedPtr<IDetailsView> Details;
    FText Status;
    bool bFormChanged = false;
};
