// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CraterInventoryGridTypes.generated.h"

/**
 * 
 */
class ULyraInventoryItemInstance;

USTRUCT(BlueprintType)
struct FCraterInventoryGridEntry
{
	GENERATED_BODY()

public:
	FCraterInventoryGridEntry()
		: X(0)
		, Y(0)
		, bRotated(false)
	{
	}

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ULyraInventoryItemInstance> ItemInstance = nullptr;

	UPROPERTY(BlueprintReadOnly)
	int32 X;

	UPROPERTY(BlueprintReadOnly)
	int32 Y;

	UPROPERTY(BlueprintReadOnly)
	bool bRotated;
};