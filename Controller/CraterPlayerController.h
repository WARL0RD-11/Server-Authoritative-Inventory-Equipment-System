// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Player/LyraPlayerController.h"
#include "CraterPlayerController.generated.h"

/**
 * 
 */
class ULyraInventoryManagerComponent;
class UCraterInventoryActionComponent;

UCLASS()
class LYRAGAME_API ACraterPlayerController : public ALyraPlayerController
{
	GENERATED_BODY()
public:
	ACraterPlayerController();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Crater|Inventory")
	TObjectPtr<ULyraInventoryManagerComponent> InventoryManagerComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Crater|Inventory")
	TObjectPtr<UCraterInventoryActionComponent> InventoryActionComponent;
};
