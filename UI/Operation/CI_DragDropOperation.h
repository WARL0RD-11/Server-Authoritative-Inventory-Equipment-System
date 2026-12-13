// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/DragDropOperation.h"
#include "CI_DragDropOperation.generated.h"

/**
 * 
 */
class ULyraInventoryItemInstance;

UCLASS()
class LYRAGAME_API UCI_DragDropOperation : public UDragDropOperation
{
	GENERATED_BODY()
public:
	UPROPERTY(BlueprintReadWrite, Category="Crater|Inventory")
	TObjectPtr<ULyraInventoryItemInstance> ItemInstance;
};
