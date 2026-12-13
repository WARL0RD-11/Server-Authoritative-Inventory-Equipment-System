// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "CraterInventoryFragment_ItemData.generated.h"

/**
 * 
 */
class ACraterWorldPickup;
class UStaticMesh;
class UTexture2D;

UCLASS(BlueprintType, Const, meta=(DisplayName="Crater Item Data Fragment"))
class LYRAGAME_API UCraterInventoryFragment_ItemData : public ULyraInventoryItemFragment
{
	GENERATED_BODY()public:
	UCraterInventoryFragment_ItemData();
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Inventory")
	FText DisplayName;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Inventory", meta=(ClampMin="1"))
	FIntPoint GridSize;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Inventory", meta=(ClampMin="1"))
	int32 MaxStackCount;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Inventory")
	TSoftObjectPtr<UTexture2D> InventoryIcon;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|World Pickup")
	TSoftObjectPtr<UStaticMesh> WorldStaticMesh;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|World Pickup")
	TSubclassOf<ACraterWorldPickup> PickupActorClass;

public:
	static const UCraterInventoryFragment_ItemData* FindItemDataFragment(
		TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition);
};
