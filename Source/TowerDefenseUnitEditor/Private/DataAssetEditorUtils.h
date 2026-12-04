// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#pragma once

#include "CoreMinimal.h"

class UDataAsset;

namespace DataAssetEditor
{
bool CanSave(FText& OutStatus);
bool MakeAssetPath(const FString& Name, const FString& Folder, FString& OutPath, FText& OutStatus);
UDataAsset* CreateAssetCopy(const UDataAsset* Draft, const FString& Path, FText& OutStatus);
bool SaveDraft(UDataAsset* Draft, UDataAsset* Asset, FText& OutStatus);
} // namespace DataAssetEditor
