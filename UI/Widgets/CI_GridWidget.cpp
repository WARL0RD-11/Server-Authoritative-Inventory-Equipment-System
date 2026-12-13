// Fill out your copyright notice in the Description page of Project Settings.


#include "CraterHW/UI/Widgets/CI_GridWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "CraterHW/Inventory/Component/CraterInventoryActionComponent.h"
#include "CraterHW/UI/Component/CI_GridComponent.h"
#include "CraterHW/UI/GridType/CraterInventoryGridTypes.h"
#include "CraterHW/UI/Operation/CI_DragDropOperation.h"
#include "CraterHW/UI/Widgets/CI_ItemWidget.h"
#include "InputCoreTypes.h"

UCI_GridWidget::UCI_GridWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bIsFocusable = true;
	CellSize = 72.0f;
	CellPadding = 2.0f;
	ItemWidgetClass = UCI_ItemWidget::StaticClass();
}

void UCI_GridWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (!InventoryCanvas && WidgetTree)
	{
		if (!WidgetTree->RootWidget)
		{
			InventoryCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(
				UCanvasPanel::StaticClass(),
				TEXT("InventoryCanvas"));

			WidgetTree->RootWidget = InventoryCanvas;
		}
		else
		{
			InventoryCanvas = Cast<UCanvasPanel>(WidgetTree->RootWidget);
		}
	}

	BindToComponents();
	
	SetKeyboardFocus();
	
	if (GridComponent)
	{
		GridComponent->RefreshFromInventory();
	}

	RebuildGrid();
}

void UCI_GridWidget::NativeDestruct()
{
	UnbindFromComponents();

	Super::NativeDestruct();
}

void UCI_GridWidget::BindToComponents()
{
	APlayerController* PC = GetOwningPlayer();

	UE_LOG(LogTemp, Warning,
		TEXT("InventoryGridWidget BindToComponents. OwningPlayer=%s"),
		*GetNameSafe(PC));

	if (!PC)
	{
		return;
	}

	GridComponent = PC->FindComponentByClass<UCI_GridComponent>();
	ActionComponent = PC->FindComponentByClass<UCraterInventoryActionComponent>();

	UE_LOG(LogTemp, Warning,
		TEXT("InventoryGridWidget found GridComponent=%s ActionComponent=%s"),
		*GetNameSafe(GridComponent),
		*GetNameSafe(ActionComponent));

	if (GridComponent)
	{
		GridComponent->OnGridChanged.AddDynamic(this, &ThisClass::RebuildGrid);
	}
}

void UCI_GridWidget::UnbindFromComponents()
{
	if (GridComponent)
	{
		GridComponent->OnGridChanged.RemoveDynamic(this, &ThisClass::RebuildGrid);
	}
}

void UCI_GridWidget::RebuildGrid()
{
	UE_LOG(LogTemp, Warning,
			TEXT("InventoryGridWidget RebuildGrid called. Canvas=%s GridComponent=%s"),
			*GetNameSafe(InventoryCanvas),
			*GetNameSafe(GridComponent));

	if (!InventoryCanvas || !GridComponent)
	{
		return;
	}

	InventoryCanvas->ClearChildren();

	const int32 GridWidth = GridComponent->GetGridWidth();
	const int32 GridHeight = GridComponent->GetGridHeight();

	const TArray<FCraterInventoryGridEntry> Entries = GridComponent->GetGridEntriesCopy();

	UE_LOG(LogTemp, Warning,
		TEXT("InventoryGridWidget RebuildGrid. Grid=%dx%d Entries=%d"),
		GridWidth,
		GridHeight,
		Entries.Num());

	for (int32 Y = 0; Y < GridHeight; ++Y)
	{
		for (int32 X = 0; X < GridWidth; ++X)
		{
			UBorder* CellBorder = WidgetTree->ConstructWidget<UBorder>(
				UBorder::StaticClass());

			CellBorder->SetBrushColor(FLinearColor(0.015f, 0.015f, 0.015f, 0.75f));

			UCanvasPanelSlot* CellSlot = InventoryCanvas->AddChildToCanvas(CellBorder);
			CellSlot->SetPosition(FVector2D(X * CellSize, Y * CellSize));
			CellSlot->SetSize(FVector2D(CellSize - CellPadding, CellSize - CellPadding));
		}
	}
	
	for (const FCraterInventoryGridEntry& Entry : Entries)
	{
		if (!Entry.ItemInstance)
		{
			continue;
		}

		TSubclassOf<UCI_ItemWidget> WidgetClassToUse = ItemWidgetClass;

		if (!WidgetClassToUse)
		{
			WidgetClassToUse = UCI_ItemWidget::StaticClass();
		}

		UCI_ItemWidget* ItemWidget = CreateWidget<UCI_ItemWidget>(
			GetOwningPlayer(),
			WidgetClassToUse);

		if (!ItemWidget)
		{
			continue;
		}

		ItemWidget->InitializeItemWidget(this, Entry, CellSize);

		const FIntPoint ItemSize = GridComponent->GetGridSizeForItem(
			Entry.ItemInstance,
			Entry.bRotated);

		UCanvasPanelSlot* ItemSlot = InventoryCanvas->AddChildToCanvas(ItemWidget);
		ItemSlot->SetPosition(FVector2D(Entry.X * CellSize, Entry.Y * CellSize));
		ItemSlot->SetSize(FVector2D(
			(ItemSize.X * CellSize) - CellPadding,
			(ItemSize.Y * CellSize) - CellPadding));

		ItemSlot->SetZOrder(10);
	}
}

bool UCI_GridWidget::NativeOnDrop(
	const FGeometry& InGeometry,
	const FDragDropEvent& InDragDropEvent,
	UDragDropOperation* InOperation)
{
	UCI_DragDropOperation* DragOperation =
		Cast<UCI_DragDropOperation>(InOperation);

	if (!DragOperation || !DragOperation->ItemInstance)
	{
		return false;
	}

	const FVector2D LocalPosition =
		InGeometry.AbsoluteToLocal(InDragDropEvent.GetScreenSpacePosition());

	const int32 TargetX = FMath::FloorToInt(LocalPosition.X / CellSize);
	const int32 TargetY = FMath::FloorToInt(LocalPosition.Y / CellSize);

	RequestMoveItem(DragOperation->ItemInstance, TargetX, TargetY);

	return true;
}

void UCI_GridWidget::RequestMoveItem(
	ULyraInventoryItemInstance* ItemInstance,
	int32 X,
	int32 Y)
{
	if (!GridComponent || !ItemInstance)
	{
		return;
	}

	GridComponent->RequestMoveItem(ItemInstance, X, Y);
}

void UCI_GridWidget::RequestEquipItem(ULyraInventoryItemInstance* ItemInstance)
{
	if (!ActionComponent || !ItemInstance)
	{
		return;
	}

	ActionComponent->EquipInventoryItem(ItemInstance);
}

void UCI_GridWidget::RequestDropItem(ULyraInventoryItemInstance* ItemInstance)
{
	if (!GridComponent || !ItemInstance)
	{
		return;
	}

	GridComponent->RequestDropItem(ItemInstance);
}

void UCI_GridWidget::RequestRotateItem(ULyraInventoryItemInstance* ItemInstance)
{
	if (!GridComponent || !ItemInstance)
	{
		return;
	}

	GridComponent->RequestRotateItem(ItemInstance);
}

FIntPoint UCI_GridWidget::GetGridSizeForItem(
	ULyraInventoryItemInstance* ItemInstance,
	bool bRotated) const
{
	if (!GridComponent || !ItemInstance)
	{
		return FIntPoint(1, 1);
	}

	return GridComponent->GetGridSizeForItem(ItemInstance, bRotated);
}

FReply UCI_GridWidget::NativeOnKeyDown(
	const FGeometry& InGeometry,
	const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::R)
	{
		RequestRotateSelectedItem();
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UCI_GridWidget::SetSelectedItem(ULyraInventoryItemInstance* ItemInstance)
{
	SelectedItemInstance = ItemInstance;

	UE_LOG(LogTemp, Log,
		TEXT("Inventory selected item: %s"),
		*GetNameSafe(SelectedItemInstance));
}

void UCI_GridWidget::RequestRotateSelectedItem()
{
	if (!SelectedItemInstance)
	{
		UE_LOG(LogTemp, Warning, TEXT("Rotate failed. No inventory item selected."));
		return;
	}

	RequestRotateItem(SelectedItemInstance);
}