// Fill out your copyright notice in the Description page of Project Settings.


#include "CraterHW/Inventory/Fragment/CIF_EquippableItem.h"

UCIF_EquippableItem::UCIF_EquippableItem()
{
	Slot = ECraterEquipmentSlot::None;
}

const UCIF_EquippableItem* UCIF_EquippableItem::FindEquippableFragment(
	TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition)
{
	if (!ItemDefinition) return nullptr;

	const ULyraInventoryItemDefinition* ItemCDO = ItemDefinition.GetDefaultObject();
	if (!ItemCDO) return nullptr;
	
	return Cast<UCIF_EquippableItem>(
		ItemCDO->FindFragmentByClass(UCIF_EquippableItem::StaticClass()));
}