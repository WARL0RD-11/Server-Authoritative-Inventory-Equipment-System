// Fill out your copyright notice in the Description page of Project Settings.


#include "CraterHW/Effects/GE_CraterHealingBeltCooldown.h"

UGE_CraterHealingBeltCooldown::UGE_CraterHealingBeltCooldown()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;

	// 10 second cooldown.
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(10.0f));
}