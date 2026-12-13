// Fill out your copyright notice in the Description page of Project Settings.


#include "CraterHW/Inventory/Fragment/CIF_QuickBarWeapon.h"

UCIF_QuickBarWeapon::UCIF_QuickBarWeapon()
{
	PreferredQuickBarSlot = 0;
	bActivateAfterEquip = true;
	bReplaceOccupiedSlot = true;
}

const UCIF_QuickBarWeapon* UCIF_QuickBarWeapon::FindQuickBarWeaponFragment(
	TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition)
{
	if (!ItemDefinition)
	{
		return nullptr;
	}

	const ULyraInventoryItemDefinition* ItemCDO = ItemDefinition.GetDefaultObject();
	if (!ItemCDO)
	{
		return nullptr;
	}

	return Cast<UCIF_QuickBarWeapon>(
		ItemCDO->FindFragmentByClass(UCIF_QuickBarWeapon::StaticClass()));
}