// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PCGGraphAuthoringLibrary.generated.h"

class UPCGGraph;

UCLASS()
class TOWERDEFENSEUNITEDITOR_API UPCGGraphAuthoringLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "TowerDefense|PCG")
    static bool AddVolumeScatterParameters(UPCGGraph* Graph);

    UFUNCTION(BlueprintCallable, Category = "TowerDefense|PCG")
    static void RefreshGraphEditor(UPCGGraph* Graph);
};
