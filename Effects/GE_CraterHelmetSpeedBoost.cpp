// Fill out your copyright notice in the Description page of Project Settings.


#include "CraterHW/Effects/GE_CraterHelmetSpeedBoost.h"

#include "CraterHW/Attributes/CraterMovementSet.h"

UGE_CraterHelmetSpeedBoost::UGE_CraterHelmetSpeedBoost()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;

	FGameplayModifierInfo MoveSpeedModifier;
	MoveSpeedModifier.Attribute = UCraterMovementSet::GetMoveSpeedAttribute();
	MoveSpeedModifier.ModifierOp = EGameplayModOp::Multiplicitive;
	MoveSpeedModifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(1.2f));

	Modifiers.Add(MoveSpeedModifier);
}