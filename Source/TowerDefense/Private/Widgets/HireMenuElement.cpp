// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "Widgets/HireMenuElement.h"

#include "Abilities/TowerDefenceTags.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AI/TowerDefenseAICharacter.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Data/UnitPlacementDefinition.h"

bool UHireMenuElement::GetHireInfo(FHireInfo& OutInfo)
{
    OutInfo = Info;
    return true;
}

void UHireMenuElement::UpdateState(float NewMoney)
{
    SetIsEnabled(NewMoney >= Info.Cost);
}

void UHireMenuElement::InitializeElement(const FHireWidgetRow* TableRow)
{
    if (!TableRow)
    {
        return;
    }

    Info.Class = TableRow->Class;
    Info.Placement = TableRow->Placement;
    Info.Cost = TableRow->Cost;
    UnitImage->SetBrushResourceObject(TableRow->Image);
    CostText->SetText(FText::AsNumber(Info.Cost));
    PressButton->SetToolTipText(TableRow->Name);
    PressButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OnButtonPressed);
}

void UHireMenuElement::OnButtonPressed()
{
    APlayerController* const OwnerController = GetOwningPlayer();
    FGameplayEventData Payload;
    Payload.Target = OwnerController;
    Payload.Instigator = OwnerController;
    Payload.OptionalObject = IsValid(Info.Placement) ? static_cast<UObject*>(Info.Placement.Get()) : Info.Class.Get();
    Payload.EventMagnitude = Info.Cost;
    UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(OwnerController, Mode_Placement_Start, MoveTemp(Payload));
}
