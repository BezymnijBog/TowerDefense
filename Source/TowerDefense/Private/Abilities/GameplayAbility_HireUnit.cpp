// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "Abilities/GameplayAbility_HireUnit.h"

#include "Abilities/Tasks/AbilityTask_TraceCursor.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "Abilities/TowerDefenceTags.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Actors/UnitPreview.h"
#include "Actors/UnitPlacementTiles.h"
#include "AI/DefenderCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Data/UnitPlacementDefinition.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Subsystems/WorldRoadSubsystem.h"
#include "Subsystems/WorldGridSubsystem.h"
#include "Utils/BaseUtils.h"

namespace
{
FVector SnappedToGrid(const FVector& Input, const FVector& GridSize, const FVector& GridOffset)
{
    const auto SnappedToAxis = [](double Value, double Size, double Offset)
    {
        return FMath::RoundHalfFromZero((Value - Offset) / Size) * Size + Offset;
    };

    return { SnappedToAxis(Input.X, GridSize.X, GridOffset.X),
             SnappedToAxis(Input.Y, GridSize.Y, GridOffset.Y),
             SnappedToAxis(Input.Z, GridSize.Z, GridOffset.Z) };
}
} // namespace

void UGameplayAbility_HireUnit::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                const FGameplayAbilityActorInfo* ActorInfo,
                                                const FGameplayAbilityActivationInfo ActivationInfo,
                                                const FGameplayEventData* TriggerEventData)
{
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
    check(TriggerEventData);
    APlayerController* const PlayerController = Cast<APlayerController>(ActorInfo->AvatarActor.Get());
    bAllowLegacyPlacement = !TActorIterator<AUnitPlacementTiles>(GetWorld());
    RotationOffset = 0.;
    ActivateInputContext(PlayerController);
    UpdateHireUnit(*TriggerEventData);

    CursorTask = UAbilityTask_TraceCursor::TraceCursorTask(this, TEXT("CursorTraceTask"), PlayerController);
    CursorTask->CursorPositionChanged.BindWeakLambda(this, [this](const FHitResult& Hit) { UpdatePlacement(Hit); });
    CursorTask->ReadyForActivation();

    WaitUpdateTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, TriggerEventData->EventTag);
    WaitUpdateTask->EventReceived.AddUniqueDynamic(this, &ThisClass::UpdateHireUnit);
    WaitUpdateTask->ReadyForActivation();
}

void UGameplayAbility_HireUnit::EndAbility(const FGameplayAbilitySpecHandle Handle,
                                           const FGameplayAbilityActorInfo* ActorInfo,
                                           const FGameplayAbilityActivationInfo ActivationInfo,
                                           bool bReplicateEndAbility,
                                           bool bWasCancelled)
{
    AbilitySystem::EndTask(CursorTask);
    AbilitySystem::EndTask(WaitUpdateTask);
    DeactivateInputContext(Cast<APlayerController>(ActorInfo->AvatarActor));
    if (IsValid(PreviewActor))
    {
        PreviewActor->Destroy();
    }
    Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UGameplayAbility_HireUnit::UpdateHireUnit(FGameplayEventData Payload)
{
    const UUnitPlacementDefinition* Definition = Cast<UUnitPlacementDefinition>(Payload.OptionalObject);
    HireClass = IsValid(Definition) ? Definition->ActorClass.Get() : const_cast<UClass*>(Cast<UClass>(Payload.OptionalObject));
    const AActor* DefaultActor = HireClass.GetDefaultObject();
    if (!IsValid(DefaultActor) || HireClass->HasAnyClassFlags(CLASS_Abstract))
    {
        HireClass = nullptr;
        return;
    }
    if (!IsValid(PreviewActor))
    {
        PreviewActor = GetWorld()->SpawnActor<AUnitPreview>(PreviewActorClass);
    }
    check(IsValid(PreviewActor));

    PreviewActor->SetPreviewMesh(*DefaultActor);
    SpawnType = IsValid(Definition) ? Definition->SpawnType : EUnitSpawnType::Roadside;
    const ACharacter* Character = Cast<ACharacter>(DefaultActor);
    MeshRelativeLocation = IsValid(Character) ? Character->GetMesh()->GetRelativeLocation() : FVector::ZeroVector;
    OriginHeight = IsValid(Character) ? Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 0.;
    HireCost = -FMath::Abs(Payload.EventMagnitude);
}

void UGameplayAbility_HireUnit::OnHireConfirmed()
{
    const APlayerController* Controller = Cast<APlayerController>(CurrentActorInfo->AvatarActor.Get());
    FHitResult Hit;
    if (!IsValid(Controller) || !Controller->GetHitResultUnderCursor(Collision::UnitPlacement, false, Hit))
    {
        return;
    }
    const bool bCanSpawn = UpdatePlacement(Hit);
    UAbilitySystemComponent* AbilitySystemComponent = CurrentActorInfo->AbilitySystemComponent.Get();
    if (!bCanSpawn || !IsValid(AbilitySystemComponent) || !CommitCheck(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo))
    {
        return;
    }

    AActor* Spawned = SpawnSelectedActor();
    if (!IsValid(Spawned))
    {
        return;
    }
    if (!CommitAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo))
    {
        Spawned->Destroy();
        return;
    }
    FGameplayEffectSpecHandle SpecHandle = MakeOutgoingGameplayEffectSpec(HireCostEffect);
    SpecHandle = UAbilitySystemBlueprintLibrary::AssignTagSetByCallerMagnitude(SpecHandle, Action_Money_Change, HireCost);
    AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data);
    UpdatePreviewMaterial();
}

AActor* UGameplayAbility_HireUnit::SpawnSelectedActor()
{
    const FTransform Transform(PreviewActor->GetActorRotation(), PreviewActor->GetActorLocation());
    if (PlacementSource != EPlacementSource::Grid)
    {
        return GetWorld()->SpawnActor<AActor>(HireClass, Transform);
    }

    UWorldGridSubsystem* Grid = GetWorld()->GetSubsystem<UWorldGridSubsystem>();
    AActor* Spawned = GetWorld()->SpawnActorDeferred<AActor>(HireClass, Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!IsValid(Spawned))
    {
        return nullptr;
    }
    if (!IsValid(Grid) || !Grid->TryOccupyCells(Spawned, SpawnSite.Cells))
    {
        Spawned->Destroy();
        return nullptr;
    }
    if (ADefenderCharacter* Defender = Cast<ADefenderCharacter>(Spawned); IsValid(Defender))
    {
        Defender->SetPlacementCells(SpawnSite.Cells);
    }
    Spawned->FinishSpawning(Transform);
    return Spawned;
}

void UGameplayAbility_HireUnit::OnHireCancelled()
{
    EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}

void UGameplayAbility_HireUnit::RotatePreviewMesh(const FInputActionValue& RotationValue)
{
    if (!IsValid(PreviewActor) || RotationValue.GetValueType() != EInputActionValueType::Axis1D)
    {
        return;
    }

    RotationOffset = FRotator::NormalizeAxis(RotationOffset + RotationValue.Get<float>() * 15.);
    PreviewActor->SetActorRotation(GetPlacementRotation());
}

FRotator UGameplayAbility_HireUnit::GetPlacementRotation() const
{
    const double SiteYaw = PlacementSource == EPlacementSource::Grid ? SpawnSite.Transform.Rotator().Yaw : 0.;
    return FRotator(0., SiteYaw + RotationOffset, 0.);
}

bool UGameplayAbility_HireUnit::UpdatePlacement(const FHitResult& Hit)
{
    PlacementSource = EPlacementSource::None;
    if (!IsValid(PreviewActor) || !IsValid(HireClass.Get()))
    {
        return false;
    }
    if (const IUnitPlacementSurface* Surface = Cast<IUnitPlacementSurface>(Hit.GetActor()))
    {
        PlacementSource = Surface->FindSpawnSite(Hit, SpawnType, SpawnSite) ? EPlacementSource::Grid : EPlacementSource::None;
    }
    else if (Hit.bBlockingHit && bAllowLegacyPlacement && SpawnType == EUnitSpawnType::Roadside)
    {
        PlacementSource = EPlacementSource::Legacy;
    }
    if (Hit.bBlockingHit)
    {
        const bool bLegacySite = PlacementSource == EPlacementSource::Legacy;
        const FVector SurfacePoint = PlacementSource == EPlacementSource::Grid ? SpawnSite.Transform.GetLocation() : FVector(Hit.ImpactPoint);
        const FVector Location =
            bLegacySite ? SnappedToGrid(SurfacePoint - MeshRelativeLocation, GridSize, GridOffset) : SurfacePoint + FVector(0., 0., OriginHeight);
        PreviewActor->SetActorLocationAndRotation(Location, GetPlacementRotation(), bLegacySite);
    }
    return UpdatePreviewMaterial();
}

void UGameplayAbility_HireUnit::ActivateInputContext(const APlayerController* Controller)
{
    if (!IsValid(Controller))
    {
        return;
    }

    if (UEnhancedInputLocalPlayerSubsystem* const Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer());
        IsValid(Subsystem))
    {
        Subsystem->AddMappingContext(HireInputContext, 1);
    }

    if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(Controller->InputComponent); IsValid(EnhancedInput))
    {
        EnhancedInput->BindAction(ConfirmHire, ETriggerEvent::Triggered, this, &ThisClass::OnHireConfirmed);
        EnhancedInput->BindAction(CancelHire, ETriggerEvent::Triggered, this, &ThisClass::OnHireCancelled);
        EnhancedInput->BindAction(RotatePreview, ETriggerEvent::Triggered, this, &ThisClass::RotatePreviewMesh);
    }
}

void UGameplayAbility_HireUnit::DeactivateInputContext(const APlayerController* Controller) const
{
    if (!IsValid(Controller))
    {
        return;
    }

    if (UEnhancedInputLocalPlayerSubsystem* const Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer());
        IsValid(Subsystem))
    {
        Subsystem->RemoveMappingContext(HireInputContext);
    }
}

bool UGameplayAbility_HireUnit::UpdatePreviewMaterial()
{
    bool bCanSpawn = PlacementSource != EPlacementSource::None && HasEnoughResources();
    if (bCanSpawn && PlacementSource == EPlacementSource::Grid)
    {
        const UWorldGridSubsystem* Grid = GetWorld()->GetSubsystem<UWorldGridSubsystem>();
        bCanSpawn = IsValid(Grid) && Grid->AreCellsFree(SpawnSite.Cells);
    }
    else if (bCanSpawn)
    {
        const UWorldRoadSubsystem* Roads = GetWorld()->GetSubsystem<UWorldRoadSubsystem>();
        bCanSpawn = IsValid(Roads) && Roads->CanSpawnUnit(PreviewActor->GetActorLocation()) && !PreviewActor->HasCollisionIntersections();
    }
    PreviewActor->SetPreviewMaterial(bCanSpawn ? AllowSpawnMaterial : ForbidSpawnMaterial);
    return bCanSpawn;
}

bool UGameplayAbility_HireUnit::HasEnoughResources() const
{
    const UAbilitySystemComponent* AbilitySystem = CurrentActorInfo->AbilitySystemComponent.Get();
    if (!IsValid(AbilitySystem) || !IsValid(HireCostEffect.Get()))
    {
        return false;
    }

    bool bResult = true;
    for (const FGameplayModifierInfo& Modifier : HireCostEffect.GetDefaultObject()->Modifiers)
    {
        bool bAttributeFound = true;
        const float Value = AbilitySystem->GetGameplayAttributeValue(Modifier.Attribute, bAttributeFound);
        bResult &= bAttributeFound && Value >= FMath::Abs(HireCost);
    }
    return bResult;
}
