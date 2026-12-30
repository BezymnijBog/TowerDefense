// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "Abilities/WatchTowerDamageEffect.h"

#include "Abilities/TowerDefenceTags.h"
#include "Attributes/AICharacterAttributeSet.h"

UWatchTowerDamageEffect::UWatchTowerDamageEffect()
{
    DurationPolicy = EGameplayEffectDurationType::Instant;
    FSetByCallerFloat Damage;
    Damage.DataTag = Action_Damage_Take;
    FGameplayModifierInfo& Modifier = Modifiers.AddDefaulted_GetRef();
    Modifier.Attribute = UAICharacterAttributeSet::GetHitPointsAttribute();
    Modifier.ModifierOp = EGameplayModOp::Additive;
    Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(Damage);
}
