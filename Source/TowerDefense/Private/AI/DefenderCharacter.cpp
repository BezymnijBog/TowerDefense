// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "AI/DefenderCharacter.h"

#include "Abilities/TowerDefenceTags.h"
#include "Algo/AnyOf.h"
#include "Components/CapsuleComponent.h"
#include "Components/UnitAbilitySystemComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interfaces/InterfaceFunctionLibrary.h"
#include "Settings/TowerDefenseWorldSettings.h"
#include "Subsystems/WorldGridSubsystem.h"
#include "Utils/WorldGridFunctionLibrary.h"
#include "Utils/BaseUtils.h"

ADefenderCharacter::ADefenderCharacter(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
    TeamId = Teams::TeamPlayer;
}

float ADefenderCharacter::GetAttackRange() const
{
    return AttackRange;
}

EUnitAttackPattern ADefenderCharacter::GetAttackPattern() const
{
    return AttackPattern;
}

int32 ADefenderCharacter::GetAttackRadiusInCells() const
{
    return AttackRadiusInCells;
}

bool ADefenderCharacter::IsCellInAttackRange(EUnitAttackPattern Pattern, const FIntVector2& Delta, int32 Radius)
{
    const int32 X = FMath::Abs(Delta.X);
    const int32 Y = FMath::Abs(Delta.Y);
    if (X == 0 && Y == 0)
    {
        return false;
    }
    switch (Pattern)
    {
        case EUnitAttackPattern::TwoHanded:
        case EUnitAttackPattern::Ranged:
            return X * X + Y * Y <= Radius * Radius;
        default:
            return FMath::Max(X, Y) <= Radius;
    }
}

bool ADefenderCharacter::CanAttackFrom(const FVector& Position, const AActor* Target) const
{
    const UWorld* World = GetWorld();
    if (!Teams::CanAttackEachOther(this, Target) || !IsValid(World) || !IsTargetInRange(Position, Target))
    {
        return false;
    }

    // An ally in an intervening cell does not block attacks.
    const FVector Start(Position.X, Position.Y, GetActorLocation().Z);
    const FVector End = Target->GetActorLocation();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(UnitAttack), false, this);
    Query.AddIgnoredActor(Target);
    TArray<FHitResult> Hits;
    // Overlap-only traces return false but still populate Hits with combatants.
    World->LineTraceMultiByChannel(Hits, Start, End, Collision::UnitHitTarget, Query);
    for (const FHitResult& Hit : Hits)
    {
        // A blocking obstacle terminates the trace and cannot be passed through.
        if (Hit.bBlockingHit)
        {
            return false;
        }
        const AActor* Obstacle = Hit.GetActor();
        if (!IsValid(Obstacle) || Obstacle->IsA<AController>() || UInterfaceFunctionLibrary::IsActorDead(Obstacle))
        {
            continue;
        }
        const ETeamAttitude::Type Attitude = FGenericTeamId::GetAttitude(this, Obstacle);
        if (Attitude == ETeamAttitude::Friendly || (Attitude == ETeamAttitude::Hostile && GetAttackPattern() == EUnitAttackPattern::Ranged))
        {
            continue;
        }

        if (Attitude == ETeamAttitude::Hostile)
        {
            return false;
        }
    }
    return true;
}

bool ADefenderCharacter::CanAttack(const AActor* Target) const
{
    return CanAttackFrom(GetActorLocation(), Target);
}

void ADefenderCharacter::OnDeath()
{
    Super::OnDeath();
    if (UWorldGridSubsystem* Grid = Utils::GetWorldSubsystem<UWorldGridSubsystem>(this); bOccupiesStationaryGridCells && IsValid(Grid))
    {
        Grid->UnRegisterActor(this);
    }
}

const TArray<FIntVector2>& ADefenderCharacter::GetOccupiedCells() const
{
    return OccupiedCells;
}

FIntVector2 ADefenderCharacter::GetSize() const
{
    return { 1, 1 };
}

void ADefenderCharacter::BeginPlay()
{
    Super::BeginPlay();
    GetCharacterMovement()->DisableMovement();
    // RotateToFaceBBEntry must still turn stationary defenders through the controller.
    bUseControllerRotationYaw = true;

    // Damage classification must persist after the attack montage ends (arrows may still be flying).
    if (AttackPattern == EUnitAttackPattern::Ranged)
    {
        AbilitySystemComponent->AddLooseGameplayTag(Weapon_Projectile);
    }
    else if (AttackPattern == EUnitAttackPattern::TwoHanded)
    {
        AbilitySystemComponent->AddLooseGameplayTag(Modifier_Damage_TwoHanded);
    }

    if (!bOccupiesStationaryGridCells)
    {
        return;
    }
    if (OccupiedCells.IsEmpty())
    {
        OccupiedCells = UWorldGridFunctionLibrary::GetOccupiedCells(this, GetCapsuleComponent()->Bounds.GetBox());
    }
    if (UWorldGridSubsystem* Grid = Utils::GetWorldSubsystem<UWorldGridSubsystem>(this); IsValid(Grid))
    {
        Grid->RegisterActor(this);
    }
}

bool ADefenderCharacter::IsTargetInRange(const FVector& Position, const AActor* Target) const
{
    const ATowerDefenseWorldSettings* Settings = UWorldGridFunctionLibrary::GetWorldSettings(this);
    if (!IsValid(Settings))
    {
        return false;
    }

    TArray<FIntVector2> TargetCells = UInterfaceFunctionLibrary::GetOccupiedCells(Target);
    if (TargetCells.IsEmpty())
    {
        TargetCells.Add(Settings->WorldToGridLocation(Target->GetActorLocation()));
    }
    const FIntVector2 Origin = Settings->WorldToGridLocation(Position);
    const int32 Radius = GetAttackRadiusInCells();
    return Algo::AnyOf(TargetCells, [this, &Origin, &Radius](const FIntVector2& Cell) { return IsCellInAttackRange(AttackPattern, Cell - Origin, Radius); });
}
