// Fill out your copyright notice in the Description page of Project Settings.


#include "CraterHW/Attributes/CraterMovementSet.h"
#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"

UCraterMovementSet::UCraterMovementSet()
{
	InitMoveSpeed(600.0f);
}

void UCraterMovementSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetMoveSpeedAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 150.0f, 2000.0f);
	}
}

void UCraterMovementSet::OnRep_MoveSpeed(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UCraterMovementSet, MoveSpeed, OldValue);
}

void UCraterMovementSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(
		UCraterMovementSet,
		MoveSpeed,
		COND_None,
		REPNOTIFY_Always);
}
