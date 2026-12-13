// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CraterWorldPickup.generated.h"

class APawn;
class USphereComponent;
class UStaticMeshComponent;
class ULyraInventoryItemDefinition;

UCLASS()
class LYRAGAME_API ACraterWorldPickup : public AActor
{
	GENERATED_BODY()
	
public:
	ACraterWorldPickup();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

public:
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Crater|Pickup")
	void InitializePickup(
		TSubclassOf<ULyraInventoryItemDefinition> InItemDefinition,
		int32 InStackCount,
		APawn* InTemporaryIgnoredPawn = nullptr,
		float InIgnorePawnDuration = 0.35f);

	/** Server-only. Attempts to give this pickup to a pawn. */
	bool TryGiveToPawn(APawn* ReceivingPawn);

	/** Shared validation used by both overlap and manual pickup RPCs. */
	bool CanBePickedUpBy(const APawn* ReceivingPawn, float MaxUseDistance) const;

	TSubclassOf<ULyraInventoryItemDefinition> GetItemDefinition() const { return ItemDefinition; }
	int32 GetStackCount() const { return StackCount; }
	bool IsConsumed() const { return bConsumed; }

protected:
	UFUNCTION()
	void OnPickupOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	UFUNCTION()
	void OnRep_ItemDefinition();

	UFUNCTION()
	void OnRep_Consumed();

	void RefreshPickupPresentation();
	void SetPickupVisualState(bool bIsConsumed);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Crater|Pickup")
	TObjectPtr<USphereComponent> PickupCollision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Crater|Pickup")
	TObjectPtr<UStaticMeshComponent> PickupMesh;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing=OnRep_ItemDefinition, Category="Crater|Pickup")
	TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category="Crater|Pickup", meta=(ClampMin="1"))
	int32 StackCount;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Crater|Pickup")
	bool bAutoPickupOnOverlap;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Crater|Pickup", meta=(ClampMin="1"))
	float PickupRadius;
	
	UPROPERTY(ReplicatedUsing=OnRep_Consumed)
	bool bConsumed;
	
	TWeakObjectPtr<APawn> TemporaryIgnoredPawn;
	
	float TemporaryIgnoreUntilServerTime;

};
