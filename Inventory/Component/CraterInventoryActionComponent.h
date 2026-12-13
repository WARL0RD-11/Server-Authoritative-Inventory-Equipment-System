// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CraterInventoryActionComponent.generated.h"

class ACraterWorldPickup;
class APawn;
class ULyraEquipmentInstance;
class ULyraInventoryItemDefinition;
class ULyraInventoryItemInstance;
class ULyraInventoryManagerComponent;
class ULyraEquipmentManagerComponent;
class ULyraQuickBarComponent;
class UCIF_QuickBarWeapon;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class LYRAGAME_API UCraterInventoryActionComponent : public UActorComponent
{
	GENERATED_BODY()
	public:
	UCraterInventoryActionComponent();

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

public:
	// ------------------------------------------------------------------------
	// Pickup / Drop
	// ------------------------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category="Crater|Inventory")
	bool TryPickupFocusedWorldItem();

	UFUNCTION(BlueprintCallable, Category="Crater|Inventory")
	bool TryPickupWorldItem(ACraterWorldPickup* Pickup);

	UFUNCTION(BlueprintCallable, Category="Crater|Inventory")
	bool DropInventoryItem(ULyraInventoryItemInstance* ItemInstance);

	UFUNCTION(BlueprintCallable, Category="Crater|Inventory|Debug")
	bool DropFirstInventoryItemForTesting();

	// ------------------------------------------------------------------------
	// Equip / Unequip
	// ------------------------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category="Crater|Equipment")
	bool EquipInventoryItem(ULyraInventoryItemInstance* ItemInstance);

	UFUNCTION(BlueprintCallable, Category="Crater|Equipment")
	bool UnequipSlot(ECraterEquipmentSlot Slot);

	UFUNCTION(BlueprintCallable, Category="Crater|Equipment")
	bool IsItemEquipped(ULyraInventoryItemInstance* ItemInstance) const;

	UFUNCTION(BlueprintCallable, Category="Crater|Equipment")
	ULyraInventoryItemInstance* GetEquippedItemInSlot(ECraterEquipmentSlot Slot) const;

	UFUNCTION(BlueprintCallable, Category="Crater|Equipment|Debug")
	bool EquipFirstInventoryItemForTesting();
	
	UFUNCTION(BlueprintCallable, Category="Crater|Equipment|Debug")
	bool EquipFirstUtilityItemForTesting();
	
	UFUNCTION(BlueprintCallable, Category="Crater|Weapons")
	bool EquipWeaponItemToQuickBar(ULyraInventoryItemInstance* ItemInstance);

	UFUNCTION(BlueprintCallable, Category="Crater|Equipment|Debug")
	bool EquipFirstHelmetItemForTesting();

	UFUNCTION(BlueprintCallable, Category="Crater|Equipment|Debug")
	bool UnequipHelmetForTesting();

	UFUNCTION(BlueprintCallable, Category="Crater|Equipment|Debug")
	bool UnequipUtilityForTesting();

protected:
	UFUNCTION()
	void OnRep_EquippedItems();

	UFUNCTION(Server, Reliable)
	void ServerTryPickupWorldItem(ACraterWorldPickup* Pickup);

	UFUNCTION(Server, Reliable)
	void ServerDropInventoryItem(ULyraInventoryItemInstance* ItemInstance);

	UFUNCTION(Server, Reliable)
	void ServerDropFirstInventoryItemForTesting();

	UFUNCTION(Server, Reliable)
	void ServerEquipInventoryItem(ULyraInventoryItemInstance* ItemInstance);

	UFUNCTION(Server, Reliable)
	void ServerUnequipSlot(ECraterEquipmentSlot Slot);

	UFUNCTION(Server, Reliable)
	void ServerEquipFirstInventoryItemForTesting();
	
	UFUNCTION(Server, Reliable)
	void ServerEquipFirstItemInSlotForTesting(ECraterEquipmentSlot Slot);
	
	UFUNCTION(Server, Reliable)
	void ServerEquipWeaponItemToQuickBar(ULyraInventoryItemInstance* ItemInstance);

private:
	bool TryPickupWorldItem_Internal(ACraterWorldPickup* Pickup);
	bool DropInventoryItem_Internal(ULyraInventoryItemInstance* ItemInstance);
	bool DropFirstInventoryItemForTesting_Internal();

	bool EquipInventoryItem_Internal(ULyraInventoryItemInstance* ItemInstance);
	bool UnequipSlot_Internal(ECraterEquipmentSlot Slot);
	bool UnequipItemIfCurrentlyEquipped_Internal(ULyraInventoryItemInstance* ItemInstance);
	bool EquipFirstInventoryItemForTesting_Internal();
	bool EquipFirstItemInSlotForTesting_Internal(ECraterEquipmentSlot Slot);
	bool EquipWeaponItemToQuickBar_Internal(ULyraInventoryItemInstance* ItemInstance);
	bool RemoveItemFromQuickBarIfSlotted_Internal(ULyraInventoryItemInstance* ItemInstance);
	
	APawn* GetOwningPawn() const;
	AController* GetOwningController() const;
	ULyraInventoryManagerComponent* GetInventoryManager() const;
	ULyraEquipmentManagerComponent* GetEquipmentManager() const;
	ULyraQuickBarComponent* GetQuickBarComponent() const;

	bool InventoryContainsItem(ULyraInventoryManagerComponent* InventoryManager, ULyraInventoryItemInstance* ItemInstance) const;

	TSubclassOf<ACraterWorldPickup> GetPickupActorClassForItem(
		TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition) const;

	FTransform BuildDropTransform(APawn* SourcePawn) const;

	void SetEquippedSlotItem(
		ECraterEquipmentSlot Slot,
		ULyraInventoryItemInstance* InventoryItem,
		ULyraEquipmentInstance* EquipmentInstance);

	ULyraEquipmentInstance* GetEquipmentInstanceInSlot(ECraterEquipmentSlot Slot) const;
	void ClearEquippedSlot(ECraterEquipmentSlot Slot);
	
	int32 FindItemInQuickBar(
	ULyraQuickBarComponent* QuickBarComponent,
	ULyraInventoryItemInstance* ItemInstance) const;

	int32 ChooseQuickBarSlotForWeapon(
		ULyraQuickBarComponent* QuickBarComponent,
		const UCIF_QuickBarWeapon* QuickBarFragment) const;

private:
	UPROPERTY(EditDefaultsOnly, Category="Crater|Inventory|Pickup")
	TSubclassOf<ACraterWorldPickup> DefaultPickupActorClass;

	UPROPERTY(EditDefaultsOnly, Category="Crater|Inventory|Pickup", meta=(ClampMin="50"))
	float MaxPickupUseDistance;

	UPROPERTY(EditDefaultsOnly, Category="Crater|Inventory|Pickup", meta=(ClampMin="50"))
	float PickupTraceDistance;

	UPROPERTY(EditDefaultsOnly, Category="Crater|Inventory|Drop", meta=(ClampMin="20"))
	float DropForwardDistance;

	UPROPERTY(EditDefaultsOnly, Category="Crater|Inventory|Drop")
	float DropUpOffset;

	UPROPERTY(EditDefaultsOnly, Category="Crater|Inventory|Drop")
	bool bTraceDropToGround;

	// ------------------------------------------------------------------------
	// Replicated slot state for owner/UI.
	// The equipment instance pointers are server-side only.
	// ------------------------------------------------------------------------

	UPROPERTY(ReplicatedUsing=OnRep_EquippedItems)
	TObjectPtr<ULyraInventoryItemInstance> EquippedHelmetItem;

	UPROPERTY(ReplicatedUsing=OnRep_EquippedItems)
	TObjectPtr<ULyraInventoryItemInstance> EquippedUtilityItem;

	UPROPERTY()
	TObjectPtr<ULyraEquipmentInstance> EquippedHelmetEquipmentInstance;

	UPROPERTY()
	TObjectPtr<ULyraEquipmentInstance> EquippedUtilityEquipmentInstance;
};
