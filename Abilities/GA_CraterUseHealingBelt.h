// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "GA_CraterUseHealingBelt.generated.h"

/**
 * 
 */
class UGameplayEffect;

UCLASS(Blueprintable, BlueprintType)
class LYRAGAME_API UGA_CraterUseHealingBelt : public ULyraGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_CraterUseHealingBelt();

protected:
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

	virtual void InputReleased(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) override;

	virtual const FGameplayTagContainer* GetCooldownTags() const override;

	virtual void ApplyCooldown(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) const override;

private:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Healing", meta=(AllowPrivateAccess="true"))
	TSubclassOf<UGameplayEffect> HealGameplayEffectClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Healing", meta=(AllowPrivateAccess="true"))
	bool bStayActiveUntilInputReleased;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Healing", meta=(AllowPrivateAccess="true"))
	FGameplayTagContainer HealingCooldownTags;

	UPROPERTY(Transient)
	mutable FGameplayTagContainer TempCooldownTags;
};
