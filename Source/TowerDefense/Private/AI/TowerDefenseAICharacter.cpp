// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "AI/TowerDefenseAICharacter.h"

#include "Abilities/TowerDefenceTags.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Attributes/AICharacterAttributeSet.h"
#include "Components/CapsuleComponent.h"
#include "Components/UnitAbilitySystemComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interfaces/InterfaceFunctionLibrary.h"
#include "Utils/BaseUtils.h"
#include "Widgets/ProgressBarWidget.h"

ATowerDefenseAICharacter::ATowerDefenseAICharacter(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
    PrimaryActorTick.bCanEverTick = true;

    WidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("HealthWidget"));
    WidgetComponent->SetupAttachment(GetMesh());

    AbilitySystemComponent = CreateDefaultSubobject<UUnitAbilitySystemComponent>(TEXT("AbilitySystem"));
    GetCapsuleComponent()->SetCollisionResponseToChannel(Collision::UnitHitTarget, ECR_Overlap);
    GetMesh()->SetCollisionResponseToChannel(Collision::UnitHitTarget, ECR_Ignore);
    WidgetComponent->SetCollisionResponseToChannel(Collision::UnitHitTarget, ECR_Ignore);
}

void ATowerDefenseAICharacter::PostInitializeComponents()
{
    Super::PostInitializeComponents();
    GetCharacterMovement()->SetAvoidanceEnabled(false);
    // Apply after Blueprint component defaults, including additional visual components.
    TInlineComponentArray<UPrimitiveComponent*> Components(this);
    for (UPrimitiveComponent* Component : Components)
    {
        Component->SetCollisionResponseToChannel(Collision::UnitHitTarget, Component == GetCapsuleComponent() ? ECR_Overlap : ECR_Ignore);
    }
}

FGenericTeamId ATowerDefenseAICharacter::GetGenericTeamId() const
{
    return TeamId;
}

void ATowerDefenseAICharacter::SetGenericTeamId(const FGenericTeamId& TeamID)
{
    TeamId = TeamID;
}

UAbilitySystemComponent* ATowerDefenseAICharacter::GetAbilitySystemComponent() const
{
    return AbilitySystemComponent;
}

bool ATowerDefenseAICharacter::IsDead() const
{
    return bIsDead;
}

void ATowerDefenseAICharacter::OnDeath()
{
    if (bIsDead)
    {
        return;
    }

    const auto DisableComponent = [](UPrimitiveComponent* Component)
    {
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetCollisionProfileName(Collision::NoCollisionProfile);
        Component->SetCanEverAffectNavigation(false);
    };

    bIsDead = true;
    GiveReward();
    DisableComponent(GetMesh());
    DisableComponent(GetCapsuleComponent());
    GetCharacterMovement()->DisableMovement();
    GetWorld()->GetTimerManager().SetTimer(DeathTimer, this, &ThisClass::OnDeathTimerElapsed, DeathDestroyInterval);
    SetCanAffectNavigationGeneration(false, true);
    AbilitySystemComponent->CancelAllAbilities();
    if (HealthWidget.IsValid())
    {
        HealthWidget->SetVisibility(ESlateVisibility::Collapsed);
    }
    UInterfaceFunctionLibrary::CallOnDeath(GetController());
    DeathDelegate.Broadcast();
}

FDeathDelegate& ATowerDefenseAICharacter::GetDeathDelegate()
{
    return DeathDelegate;
}

void ATowerDefenseAICharacter::BeginPlay()
{
    Super::BeginPlay();

    AbilitySystemComponent->UnitDead.BindUObject(this, &ThisClass::OnDeath);

    if (HealthWidget = Cast<UProgressBarWidget>(WidgetComponent->GetWidget()); HealthWidget.IsValid())
    {
        HealthWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        AbilitySystemComponent->HitPointPercentChanged.BindUObject(HealthWidget.Get(), &UProgressBarWidget::SetPercent);
    }
}

void ATowerDefenseAICharacter::OnDeathTimerElapsed()
{
    GetWorld()->GetTimerManager().ClearTimer(DeathTimer);
    Destroy();
}

void ATowerDefenseAICharacter::GiveReward()
{
    const float Reward = AbilitySystemComponent->GetSetChecked<UAICharacterAttributeSet>()->GetReward();
    for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        if (It->IsValid() && FGenericTeamId::GetAttitude(this, It->Get()) == ETeamAttitude::Hostile)
        {
            AbilitySystem::SendGameplayEventToInstigator(this, It->Get(), Action_Money_Change, Reward);
        }
    }
}
