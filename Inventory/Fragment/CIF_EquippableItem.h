// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "Equipment/LyraEquipmentDefinition.h"
#include "CraterHW/Inventory/Type/CraterInventoryTypes.h"
#include "CIF_EquippableItem.generated.h"

/**
 * 
*/

UCLASS(BlueprintType, Const)
class LYRAGAME_API UCIF_EquippableItem : public ULyraInventoryItemFragment
{
	GENERATED_BODY()

public:
	UCIF_EquippableItem();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Equipment")
	ECraterEquipmentSlot Slot;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Equipment")
	TSubclassOf<ULyraEquipmentDefinition> EquipmentDefinition;

	static const UCIF_EquippableItem* FindEquippableFragment(
		TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition);
};