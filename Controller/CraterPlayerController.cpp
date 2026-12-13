// Fill out your copyright notice in the Description page of Project Settings.


#include "CraterHW/Controller/CraterPlayerController.h"
#include "CraterHW/Inventory/Component/CraterInventoryActionComponent.h"
#include "Inventory/LyraInventoryManagerComponent.h"

ACraterPlayerController::ACraterPlayerController()
{
	InventoryManagerComponent = CreateDefaultSubobject<ULyraInventoryManagerComponent>(
		TEXT("InventoryManagerComponent"));

	InventoryActionComponent = CreateDefaultSubobject<UCraterInventoryActionComponent>(
		TEXT("InventoryActionComponent"));
}