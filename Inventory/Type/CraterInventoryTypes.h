// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CraterInventoryTypes.generated.h"

/**
 * 
 */
UENUM(BlueprintType)
enum class ECraterEquipmentSlot : uint8
{
	None	UMETA(DisplayName="None"),
	Helmet	UMETA(DisplayName="Helmet"),
	Utility	UMETA(DisplayName="Utility")
};
