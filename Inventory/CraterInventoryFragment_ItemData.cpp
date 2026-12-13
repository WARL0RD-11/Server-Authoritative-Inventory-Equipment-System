// Fill out your copyright notice in the Description page of Project Settings.


#include "CraterHW/Inventory/CraterInventoryFragment_ItemData.h"
#include "CraterHW/Pickups/CraterWorldPickup.h"

UCraterInventoryFragment_ItemData::UCraterInventoryFragment_ItemData()
{
	DisplayName = FText::FromString(TEXT("Item"));
	GridSize = FIntPoint(1, 1);
	MaxStackCount = 1;
}

const UCraterInventoryFragment_ItemData* UCraterInventoryFragment_ItemData::FindItemDataFragment(
	TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition)
{
	if (!ItemDefinition) return nullptr;

	const ULyraInventoryItemDefinition* ItemCDO = ItemDefinition.GetDefaultObject();
	if (!ItemCDO) return nullptr;

	return Cast<UCraterInventoryFragment_ItemData>(
		ItemCDO->FindFragmentByClass(UCraterInventoryFragment_ItemData::StaticClass()));
}