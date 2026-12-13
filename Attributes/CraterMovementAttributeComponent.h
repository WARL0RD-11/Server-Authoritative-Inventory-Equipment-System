// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AbilitySystemComponent.h"
#include "CraterMovementAttributeComponent.generated.h"

class UCharacterMovementComponent;
class UCraterMovementSet;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class LYRAGAME_API UCraterMovementAttributeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCraterMovementAttributeComponent();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(
		float DeltaTime,
		ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

private:
	void TryInitialize();
	UAbilitySystemComponent* FindAbilitySystemComponent() const;
	UCharacterMovementComponent* FindCharacterMovementComponent() const;

	bool EnsureMovementSetExists(UAbilitySystemComponent* ASC);
	void BindMoveSpeedDelegate(UAbilitySystemComponent* ASC);
	void UnbindMoveSpeedDelegate();

	void HandleMoveSpeedChanged(const FOnAttributeChangeData& Data);
	void ApplyMoveSpeedToCharacterMovement(float NewMoveSpeed);

private:
	UPROPERTY(EditDefaultsOnly, Category="Crater|Movement")
	bool bCreateMovementSetIfMissing;

	UPROPERTY(EditDefaultsOnly, Category="Crater|Movement")
	bool bInitializeAttributeFromCurrentWalkSpeed;

	UPROPERTY(EditDefaultsOnly, Category="Crater|Movement", meta=(ClampMin="1"))
	float MinimumAppliedMoveSpeed;

	UPROPERTY(EditDefaultsOnly, Category="Crater|Movement", meta=(ClampMin="1"))
	float MaximumAppliedMoveSpeed;

private:
	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> CachedASC;

	UPROPERTY()
	TObjectPtr<UCharacterMovementComponent> CachedCharacterMovement;

	FDelegateHandle MoveSpeedChangedDelegateHandle;

	bool bInitialized;
	bool bInitializedAttributeFromMovement;
};
