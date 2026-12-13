// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Equipment/LyraEquipmentManagerComponent.h"
#include "CraterEquipmentManagerComponent.generated.h"

/**
 * 
 */
UCLASS(BlueprintType, Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LYRAGAME_API UCraterEquipmentManagerComponent : public ULyraEquipmentManagerComponent
{
	GENERATED_BODY()
public:
	UCraterEquipmentManagerComponent();
};
