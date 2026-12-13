// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "CIF_QuickBarWeapon.generated.h"

/**
 * 
 */
UCLASS(BlueprintType, Const, meta=(DisplayName="Crater QuickBar Weapon Fragment"))
class LYRAGAME_API UCIF_QuickBarWeapon : public ULyraInventoryItemFragment
{
	GENERATED_BODY()
public:
	UCIF_QuickBarWeapon();
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|QuickBar", meta=(ClampMin="0"))
	int32 PreferredQuickBarSlot;

	/** If true, the item becomes the active weapon immediately after being placed in the quickbar. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|QuickBar")
	bool bActivateAfterEquip;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|QuickBar")
	bool bReplaceOccupiedSlot;

public:
	static const UCIF_QuickBarWeapon* FindQuickBarWeaponFragment(
		TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition);
};
