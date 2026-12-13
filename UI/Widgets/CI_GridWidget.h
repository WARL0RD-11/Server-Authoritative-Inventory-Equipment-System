// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CI_GridWidget.generated.h"

/**
 * 
 */
class UCanvasPanel;
class UCI_GridComponent;
class UCI_ItemWidget;
class UCraterInventoryActionComponent;
class ULyraInventoryItemInstance;

UCLASS()
class LYRAGAME_API UCI_GridWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	UCI_GridWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	virtual bool NativeOnDrop(
		const FGeometry& InGeometry,
		const FDragDropEvent& InDragDropEvent,
		UDragDropOperation* InOperation) override;
		
	virtual FReply NativeOnKeyDown(
		const FGeometry& InGeometry,
		const FKeyEvent& InKeyEvent) override;	

public:
	UFUNCTION(BlueprintCallable, Category="Crater|Inventory UI")
	void RebuildGrid();

	UFUNCTION(BlueprintCallable, Category="Crater|Inventory UI")
	void RequestMoveItem(ULyraInventoryItemInstance* ItemInstance, int32 X, int32 Y);

	UFUNCTION(BlueprintCallable, Category="Crater|Inventory UI")
	void RequestEquipItem(ULyraInventoryItemInstance* ItemInstance);

	UFUNCTION(BlueprintCallable, Category="Crater|Inventory UI")
	void RequestDropItem(ULyraInventoryItemInstance* ItemInstance);

	UFUNCTION(BlueprintCallable, Category="Crater|Inventory UI")
	void RequestRotateItem(ULyraInventoryItemInstance* ItemInstance);
	
	UFUNCTION(BlueprintCallable, Category="Crater|Inventory UI")
	void SetSelectedItem(ULyraInventoryItemInstance* ItemInstance);

	UFUNCTION(BlueprintCallable, Category="Crater|Inventory UI")
	void RequestRotateSelectedItem();

private:
	void BindToComponents();
	void UnbindFromComponents();

	FIntPoint GetGridSizeForItem(ULyraInventoryItemInstance* ItemInstance, bool bRotated) const;

private:
	UPROPERTY(meta=(BindWidgetOptional))
	TObjectPtr<UCanvasPanel> InventoryCanvas;

	UPROPERTY(EditDefaultsOnly, Category="Crater|Inventory UI")
	TSubclassOf<UCI_ItemWidget> ItemWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category="Crater|Inventory UI", meta=(ClampMin="16"))
	float CellSize;

	UPROPERTY(EditDefaultsOnly, Category="Crater|Inventory UI")
	float CellPadding;

	UPROPERTY()
	TObjectPtr<UCI_GridComponent> GridComponent;

	UPROPERTY()
	TObjectPtr<UCraterInventoryActionComponent> ActionComponent;	
	
	UPROPERTY()
	TObjectPtr<ULyraInventoryItemInstance> SelectedItemInstance;
};
