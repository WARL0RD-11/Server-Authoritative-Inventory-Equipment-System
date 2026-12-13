// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CraterHW/UI/GridType/CraterInventoryGridTypes.h"
#include "CI_ItemWidget.generated.h"

/**
 * 
 */
class UBorder;
class UImage;
class UTextBlock;
class ULyraInventoryItemInstance;
class UCI_GridWidget;

UCLASS()
class LYRAGAME_API UCI_ItemWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	void InitializeItemWidget(
		UCI_GridWidget* InOwningGridWidget,
		const FCraterInventoryGridEntry& InEntry,
		float InCellSize);

	ULyraInventoryItemInstance* GetItemInstance() const;

protected:
	virtual void NativeConstruct() override;

	virtual FReply NativeOnMouseButtonDown(
		const FGeometry& InGeometry,
		const FPointerEvent& InMouseEvent) override;

	virtual void NativeOnDragDetected(
		const FGeometry& InGeometry,
		const FPointerEvent& InMouseEvent,
		UDragDropOperation*& OutOperation) override;

private:
	void RefreshVisual();

private:
	UPROPERTY(meta=(BindWidgetOptional))
	TObjectPtr<UBorder> RootBorder;

	UPROPERTY(meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemNameText;
	
	UPROPERTY(meta=(BindWidgetOptional))
	TObjectPtr<UImage> ItemIconImage;

	UPROPERTY()
	TObjectPtr<UCI_GridWidget> OwningGridWidget;

	UPROPERTY()
	TObjectPtr<ULyraInventoryItemInstance> ItemInstance;

	FCraterInventoryGridEntry Entry;
	float CellSize;
};
