// Fill out your copyright notice in the Description page of Project Settings.


#include "CraterHW/Abilities/GA_CraterUseHealingBelt.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/Attributes/LyraHealthSet.h"
#include "CraterHW/Effects/GE_CraterHealingBeltHeal.h"
#include "CraterHW/Effects/GE_CraterHealingBeltCooldown.h"
#include "GameFramework/Actor.h"

UGA_CraterUseHealingBelt::UGA_CraterUseHealingBelt()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;

	ActivationPolicy = ELyraAbilityActivationPolicy::OnInputTriggered;

	HealGameplayEffectClass = UGE_CraterHealingBeltHeal::StaticClass();
	CooldownGameplayEffectClass = UGE_CraterHealingBeltCooldown::StaticClass();

	bStayActiveUntilInputReleased = true;

	const FGameplayTag CooldownTag =
		FGameplayTag::RequestGameplayTag(
			FName(TEXT("Cooldown.Crater.HealingBelt")),
			false);

	if (CooldownTag.IsValid())
	{
		HealingCooldownTags.AddTag(CooldownTag);
	}
	else
	{
		UE_LOG(LogTemp, Warning,
			TEXT("GA_CraterUseHealingBelt: Cooldown.Crater.HealingBelt tag is missing. Add it to DefaultGameplayTags.ini."));
	}
}

void UGA_CraterUseHealingBelt::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	UE_LOG(LogTemp, Warning, TEXT("GA_CraterUseHealingBelt ActivateAbility CALLED."));

	if (!ActorInfo)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	AActor* AvatarActor = ActorInfo->AvatarActor.Get();
	UAbilitySystemComponent* ASC = ActorInfo->AbilitySystemComponent.Get();

	if (!AvatarActor || !ASC)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!AvatarActor->HasAuthority())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!HealGameplayEffectClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("GA_CraterUseHealingBelt failed: HealGameplayEffectClass is null."));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const float HealthBefore = ASC->GetNumericAttribute(ULyraHealthSet::GetHealthAttribute());
	const float MaxHealth = ASC->GetNumericAttribute(ULyraHealthSet::GetMaxHealthAttribute());

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		UE_LOG(LogTemp, Warning, TEXT("GA_CraterUseHealingBelt blocked by cooldown or commit failure."));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	FGameplayEffectSpecHandle HealSpecHandle =
		MakeOutgoingGameplayEffectSpec(
			HealGameplayEffectClass,
			GetAbilityLevel(Handle, ActorInfo));

	if (!HealSpecHandle.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("GA_CraterUseHealingBelt failed: invalid heal spec."));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	ApplyGameplayEffectSpecToOwner(
		Handle,
		ActorInfo,
		ActivationInfo,
		HealSpecHandle);

	const float HealthAfter = ASC->GetNumericAttribute(ULyraHealthSet::GetHealthAttribute());

	UE_LOG(LogTemp, Warning,
		TEXT("GA_CraterUseHealingBelt healed %s. HealthBefore=%f HealthAfter=%f MaxHealth=%f"),
		*GetNameSafe(AvatarActor),
		HealthBefore,
		HealthAfter,
		MaxHealth);

	if (!bStayActiveUntilInputReleased)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
	}
}

void UGA_CraterUseHealingBelt::InputReleased(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo)
{
	UE_LOG(LogTemp, Log, TEXT("GA_CraterUseHealingBelt input released. Ending ability."));

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

const FGameplayTagContainer* UGA_CraterUseHealingBelt::GetCooldownTags() const
{
	const FGameplayTagContainer* ParentCooldownTags = Super::GetCooldownTags();

	TempCooldownTags.Reset();

	if (ParentCooldownTags)
	{
		TempCooldownTags.AppendTags(*ParentCooldownTags);
	}

	TempCooldownTags.AppendTags(HealingCooldownTags);

	return &TempCooldownTags;
}

void UGA_CraterUseHealingBelt::ApplyCooldown(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo) const
{
	const UGameplayEffect* CooldownGE = GetCooldownGameplayEffect();

	if (!CooldownGE)
	{
		UE_LOG(LogTemp, Warning, TEXT("GA_CraterUseHealingBelt: no cooldown GameplayEffect class assigned."));
		return;
	}

	FGameplayEffectSpecHandle CooldownSpecHandle =
		MakeOutgoingGameplayEffectSpec(
			CooldownGE->GetClass(),
			GetAbilityLevel(Handle, ActorInfo));

	if (!CooldownSpecHandle.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("GA_CraterUseHealingBelt: invalid cooldown spec."));
		return;
	}

	CooldownSpecHandle.Data->DynamicGrantedTags.AppendTags(HealingCooldownTags);

	ApplyGameplayEffectSpecToOwner(
		Handle,
		ActorInfo,
		ActivationInfo,
		CooldownSpecHandle);

	UE_LOG(LogTemp, Warning,
		TEXT("GA_CraterUseHealingBelt applied cooldown tags: %s"),
		*HealingCooldownTags.ToStringSimple());
}
