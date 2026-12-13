// Fill out your copyright notice in the Description page of Project Settings.


#include "CraterHW/Effects/GE_CraterHealingBeltHeal.h"

#include "AbilitySystem/Attributes/LyraHealthSet.h"

UGE_CraterHealingBeltHeal::UGE_CraterHealingBeltHeal()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	FGameplayModifierInfo HealModifier;
	HealModifier.Attribute = ULyraHealthSet::GetHealingAttribute();
	HealModifier.ModifierOp = EGameplayModOp::Additive;

	// Heal amount.
	// Change this to tune the belt.
	HealModifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(35.0f));

	Modifiers.Add(HealModifier);
}