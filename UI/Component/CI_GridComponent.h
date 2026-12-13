// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CraterHW/UI/GridType/CraterInventoryGridTypes.h"
#include "CI_GridComponent.generated.h"

class ULyraInventoryItemDefinition;
class ULyraInventoryItemInstance;
class ULyraInventoryManagerComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCraterInventoryGridChanged);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class LYRAGAME_API UCI_GridComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UCI_GridComponent();

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

public:
	UPROPERTY(BlueprintAssignable, Category="Crater|Inventory Grid")
	FOnCraterInventoryGridChanged OnGridChanged;

	UFUNCTION(BlueprintCallable, Category="Crater|Inventory Grid")
	void RefreshFromInventory();

	UFUNCTION(BlueprintCallable, Category="Crater|Inventory Grid")
	TArray<FCraterInventoryGridEntry> GetGridEntriesCopy() const;

	UFUNCTION(BlueprintCallable, Category="Crater|Inventory Grid")
	int32 GetGridWidth() const { return GridWidth; }

	UFUNCTION(BlueprintCallable, Category="Crater|Inventory Grid")
	int32 GetGridHeight() const { return GridHeight; }

	UFUNCTION(BlueprintCallable, Category="Crater|Inventory Grid")
	bool RequestMoveItem(ULyraInventoryItemInstance* ItemInstance, int32 NewX, int32 NewY);

	UFUNCTION(BlueprintCallable, Category="Crater|Inventory Grid")
	bool RequestRotateItem(ULyraInventoryItemInstance* ItemInstance);

	UFUNCTION(BlueprintCallable, Category="Crater|Inventory Grid")
	bool RequestAutoPlaceItem(ULyraInventoryItemInstance* ItemInstance);

	/** UI convenience. Actual drop logic still lives in CraterInventoryActionComponent. */
	UFUNCTION(BlueprintCallable, Category="Crater|Inventory Grid")
	bool RequestDropItem(ULyraInventoryItemInstance* ItemInstance);

	/** Called by pickup code after a Lyra item is added. Server-only. */
	bool HandleItemAdded(ULyraInventoryItemInstance* ItemInstance);

	/** Called by drop code before a Lyra item is removed. Server-only. */
	bool HandleItemRemoved(ULyraInventoryItemInstance* ItemInstance);

	/** Used by pickup actor before granting the item. Server-side capacity check. */
	bool CanAutoPlaceDefinition(TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition) const;

	FIntPoint GetGridSizeForItem(ULyraInventoryItemInstance* ItemInstance, bool bRotated) const;

	UFUNCTION(BlueprintCallable, Category="Crater|Inventory Grid|Debug")
	void DebugDumpGrid() const;
	
protected:
	UFUNCTION()
	void OnRep_GridEntries();

	UFUNCTION(Server, Reliable)
	void ServerRefreshFromInventory();

	UFUNCTION(Server, Reliable)
	void ServerMoveItem(ULyraInventoryItemInstance* ItemInstance, int32 NewX, int32 NewY);

	UFUNCTION(Server, Reliable)
	void ServerRotateItem(ULyraInventoryItemInstance* ItemInstance);

	UFUNCTION(Server, Reliable)
	void ServerAutoPlaceItem(ULyraInventoryItemInstance* ItemInstance);

private:
	bool MoveItem_Internal(ULyraInventoryItemInstance* ItemInstance, int32 NewX, int32 NewY);
	bool RotateItem_Internal(ULyraInventoryItemInstance* ItemInstance);
	bool AutoPlaceItem_Internal(ULyraInventoryItemInstance* ItemInstance);

	bool TryFindAvailablePlacementForItem(
		ULyraInventoryItemInstance* ItemInstance,
		int32& OutX,
		int32& OutY,
		bool bRotated) const;

	bool TryFindAvailablePlacementForDefinition(
		TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition,
		int32& OutX,
		int32& OutY,
		bool bRotated) const;

	bool CanPlaceItem(
		ULyraInventoryItemInstance* ItemInstance,
		int32 TestX,
		int32 TestY,
		bool bRotated,
		ULyraInventoryItemInstance* IgnoredItem) const;

	bool CanPlaceDefinition(
		TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition,
		int32 TestX,
		int32 TestY,
		bool bRotated,
		ULyraInventoryItemInstance* IgnoredItem) const;

	bool DoesAreaOverlapExistingItem(
		int32 TestX,
		int32 TestY,
		const FIntPoint& TestSize,
		ULyraInventoryItemInstance* IgnoredItem) const;

	bool InventoryContainsItem(ULyraInventoryItemInstance* ItemInstance) const;

	int32 FindEntryIndex(ULyraInventoryItemInstance* ItemInstance) const;

	FIntPoint GetGridSizeForItemDefinition(
		TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition,
		bool bRotated) const;

	ULyraInventoryManagerComponent* GetInventoryManager() const;

	void MarkGridChanged();

private:
	UPROPERTY(EditDefaultsOnly, Category="Crater|Inventory Grid", meta=(ClampMin="1"))
	int32 GridWidth;

	UPROPERTY(EditDefaultsOnly, Category="Crater|Inventory Grid", meta=(ClampMin="1"))
	int32 GridHeight;

	UPROPERTY(ReplicatedUsing=OnRep_GridEntries)
	TArray<FCraterInventoryGridEntry> GridEntries;
};
