// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "GA_CraterThrowGrenade.generated.h"

/**
 * 
 */
class ACraterGrenadeProjectile;

UCLASS(Blueprintable, BlueprintType)
class LYRAGAME_API UGA_CraterThrowGrenade : public ULyraGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_CraterThrowGrenade();

protected:
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

private:
	bool BuildGrenadeThrowTransform(
		const FGameplayAbilityActorInfo* ActorInfo,
		FVector& OutSpawnLocation,
		FRotator& OutSpawnRotation) const;

private:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Grenade", meta=(AllowPrivateAccess="true"))
	TSubclassOf<ACraterGrenadeProjectile> GrenadeProjectileClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Grenade", meta=(AllowPrivateAccess="true"))
	float ThrowSpeed;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Grenade", meta=(AllowPrivateAccess="true"))
	float SpawnForwardOffset;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Grenade", meta=(AllowPrivateAccess="true"))
	float SpawnUpOffset;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Grenade", meta=(AllowPrivateAccess="true"))
	float AimTraceDistance;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Grenade", meta=(AllowPrivateAccess="true"))
	FName ThrowSocketName;
};
