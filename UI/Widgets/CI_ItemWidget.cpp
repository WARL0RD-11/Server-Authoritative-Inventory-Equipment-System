// Fill out your copyright notice in the Description page of Project Settings.


#include "CraterHW/UI/Widgets/CI_ItemWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "InputCoreTypes.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "CraterHW/Inventory/CraterInventoryFragment_ItemData.h"
#include "CraterHW/UI/Operation/CI_DragDropOperation.h"
#include "CraterHW/UI/Widgets/CI_GridWidget.h"

void UCI_ItemWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (!WidgetTree)
	{
		return;
	}
	
	if (!WidgetTree->RootWidget)
	{
		RootBorder = WidgetTree->ConstructWidget<UBorder>(
			UBorder::StaticClass(),
			TEXT("GeneratedRootBorder"));

		ItemNameText = WidgetTree->ConstructWidget<UTextBlock>(
			UTextBlock::StaticClass(),
			TEXT("GeneratedItemNameText"));

		WidgetTree->RootWidget = RootBorder;

		if (RootBorder && ItemNameText)
		{
			RootBorder->SetContent(ItemNameText);
		}
	}

	SetVisibility(ESlateVisibility::Visible);

	if (RootBorder)
	{
		RootBorder->SetVisibility(ESlateVisibility::Visible);
	}

	if (ItemIconImage)
	{
		ItemIconImage->SetVisibility(ESlateVisibility::Visible);
	}

	if (ItemNameText)
	{
		ItemNameText->SetVisibility(ESlateVisibility::Visible);
	}

	RefreshVisual();
}

void UCI_ItemWidget::InitializeItemWidget(
	UCI_GridWidget* InOwningGridWidget,
	const FCraterInventoryGridEntry& InEntry,
	float InCellSize)
{
	OwningGridWidget = InOwningGridWidget;
	Entry = InEntry;
	ItemInstance = InEntry.ItemInstance;
	CellSize = InCellSize;

	RefreshVisual();
}

ULyraInventoryItemInstance* UCI_ItemWidget::GetItemInstance() const
{
	return ItemInstance;
}

void UCI_ItemWidget::RefreshVisual()
{
	if (!ItemInstance)
	{
		return;
	}

	FText DisplayName = FText::FromString(TEXT("Item"));
	UTexture2D* LoadedIcon = nullptr;

	const TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition = ItemInstance->GetItemDef();

	if (ItemDefinition)
	{
		// Better fallback than just "Item".
		FString CleanName = ItemDefinition->GetName();
		CleanName.RemoveFromEnd(TEXT("_C"));
		CleanName.RemoveFromStart(TEXT("ID_"));
		DisplayName = FText::FromString(CleanName);
	}

	const UCraterInventoryFragment_ItemData* ItemData =
		UCraterInventoryFragment_ItemData::FindItemDataFragment(ItemDefinition);

	if (ItemData)
	{
		DisplayName = ItemData->DisplayName;

		if (!ItemData->InventoryIcon.IsNull())
		{
			LoadedIcon = ItemData->InventoryIcon.LoadSynchronous();
		}
	}

	if (ItemNameText)
	{
		ItemNameText->SetText(DisplayName);
		ItemNameText->SetVisibility(ESlateVisibility::Visible);
	}

	if (ItemIconImage)
	{
		if (LoadedIcon)
		{
			ItemIconImage->SetBrushFromTexture(LoadedIcon, true);
			ItemIconImage->SetVisibility(ESlateVisibility::Visible);
		}
		else
		{
			ItemIconImage->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (RootBorder)
	{
		RootBorder->SetBrushColor(FLinearColor(0.08f, 0.08f, 0.08f, 0.98f));
	}

	UE_LOG(LogTemp, Log,
		TEXT("InventoryItemWidget visual refreshed. ItemDef=%s DisplayName=%s HasIcon=%s"),
		*GetNameSafe(ItemDefinition.Get()),
		*DisplayName.ToString(),
		LoadedIcon ? TEXT("true") : TEXT("false"));
}

FReply UCI_ItemWidget::NativeOnMouseButtonDown(
	const FGeometry& InGeometry,
	const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		if (OwningGridWidget && ItemInstance)
		{
			if (InMouseEvent.IsShiftDown())
			{
				OwningGridWidget->RequestDropItem(ItemInstance);
			}
			else
			{
				OwningGridWidget->RequestEquipItem(ItemInstance);
			}
		}

		return FReply::Handled();
	}

	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		if (OwningGridWidget && ItemInstance)
		{
			OwningGridWidget->SetSelectedItem(ItemInstance);
		}

		return UWidgetBlueprintLibrary::DetectDragIfPressed(
			InMouseEvent,
			this,
			EKeys::LeftMouseButton).NativeReply;
	}
	
	if (InMouseEvent.GetEffectingButton() == EKeys::MiddleMouseButton)
	{
		if (OwningGridWidget && ItemInstance)
		{
			OwningGridWidget->RequestRotateItem(ItemInstance);
		}

		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UCI_ItemWidget::NativeOnDragDetected(
	const FGeometry& InGeometry,
	const FPointerEvent& InMouseEvent,
	UDragDropOperation*& OutOperation)
{
	UCI_DragDropOperation* DragOperation =
		Cast<UCI_DragDropOperation>(
			UWidgetBlueprintLibrary::CreateDragDropOperation(
				UCI_DragDropOperation::StaticClass()));

	if (!DragOperation)
	{
		return;
	}

	DragOperation->ItemInstance = ItemInstance;
	DragOperation->DefaultDragVisual = this;
	DragOperation->Pivot = EDragPivot::MouseDown;

	OutOperation = DragOperation;
}