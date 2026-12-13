// Fill out your copyright notice in the Description page of Project Settings.


#include "CraterHW/UI/Component/CI_GridComponent.h"
#include "CraterHW/Inventory/Component/CraterInventoryActionComponent.h"
#include "CraterHW/Inventory/CraterInventoryFragment_ItemData.h"
#include "CraterHW/Inventory/InventoryLog.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Net/UnrealNetwork.h"

UCI_GridComponent::UCI_GridComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	SetIsReplicatedByDefault(true);

	GridWidth = 8;
	GridHeight = 6;
}

void UCI_GridComponent::BeginPlay()
{
	Super::BeginPlay();

	if (GetOwner() && GetOwner()->HasAuthority())
	{
		RefreshFromInventory();
	}
}

void UCI_GridComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UCI_GridComponent, GridEntries);
}

void UCI_GridComponent::OnRep_GridEntries()
{
	OnGridChanged.Broadcast();
}

TArray<FCraterInventoryGridEntry> UCI_GridComponent::GetGridEntriesCopy() const
{
	return GridEntries;
}

void UCI_GridComponent::RefreshFromInventory()
{
	if (!GetOwner())
	{
		return;
	}

	if (!GetOwner()->HasAuthority())
	{
		ServerRefreshFromInventory();
		return;
	}

	ULyraInventoryManagerComponent* InventoryManager = GetInventoryManager();
	if (!InventoryManager)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Inventory grid refresh failed. No LyraInventoryManagerComponent found on %s."),
			*GetNameSafe(GetOwner()));
		return;
	}

	const TArray<ULyraInventoryItemInstance*> Items = InventoryManager->GetAllItems();

	GridEntries.RemoveAll(
		[&Items](const FCraterInventoryGridEntry& Entry)
		{
			return !Entry.ItemInstance || !Items.Contains(Entry.ItemInstance);
		});

	for (ULyraInventoryItemInstance* Item : Items)
	{
		if (!Item)
		{
			continue;
		}

		if (FindEntryIndex(Item) == INDEX_NONE)
		{
			HandleItemAdded(Item);
		}
	}

	MarkGridChanged();
}

void UCI_GridComponent::ServerRefreshFromInventory_Implementation()
{
	RefreshFromInventory();
}

bool UCI_GridComponent::RequestMoveItem(ULyraInventoryItemInstance* ItemInstance, int32 NewX, int32 NewY)
{
	if (!ItemInstance)
	{
		return false;
	}

	if (GetOwner() && GetOwner()->HasAuthority())
	{
		return MoveItem_Internal(ItemInstance, NewX, NewY);
	}

	ServerMoveItem(ItemInstance, NewX, NewY);
	return true;
}

void UCI_GridComponent::ServerMoveItem_Implementation(
	ULyraInventoryItemInstance* ItemInstance,
	int32 NewX,
	int32 NewY)
{
	MoveItem_Internal(ItemInstance, NewX, NewY);
}

bool UCI_GridComponent::MoveItem_Internal(
	ULyraInventoryItemInstance* ItemInstance,
	int32 NewX,
	int32 NewY)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return false;
	}

	if (!InventoryContainsItem(ItemInstance))
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Grid move rejected. Item is not owned by this inventory: %s"),
			*GetNameSafe(ItemInstance));
		return false;
	}

	const int32 EntryIndex = FindEntryIndex(ItemInstance);
	if (EntryIndex == INDEX_NONE)
	{
		return AutoPlaceItem_Internal(ItemInstance);
	}

	const bool bRotated = GridEntries[EntryIndex].bRotated;

	if (!CanPlaceItem(ItemInstance, NewX, NewY, bRotated, ItemInstance))
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Grid move rejected. Invalid placement. Item=%s X=%d Y=%d"),
			*GetNameSafe(ItemInstance),
			NewX,
			NewY);
		return false;
	}

	GridEntries[EntryIndex].X = NewX;
	GridEntries[EntryIndex].Y = NewY;

	MarkGridChanged();

	UE_LOG(LogCraterInventory, Log,
		TEXT("Moved inventory item %s to X=%d Y=%d"),
		*GetNameSafe(ItemInstance),
		NewX,
		NewY);

	return true;
}

bool UCI_GridComponent::RequestRotateItem(ULyraInventoryItemInstance* ItemInstance)
{
	if (!ItemInstance)
	{
		return false;
	}

	if (GetOwner() && GetOwner()->HasAuthority())
	{
		return RotateItem_Internal(ItemInstance);
	}

	ServerRotateItem(ItemInstance);
	return true;
}

void UCI_GridComponent::ServerRotateItem_Implementation(ULyraInventoryItemInstance* ItemInstance)
{
	RotateItem_Internal(ItemInstance);
}

bool UCI_GridComponent::RotateItem_Internal(ULyraInventoryItemInstance* ItemInstance)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return false;
	}

	const int32 EntryIndex = FindEntryIndex(ItemInstance);
	if (EntryIndex == INDEX_NONE)
	{
		return false;
	}

	FCraterInventoryGridEntry& Entry = GridEntries[EntryIndex];
	const bool bNewRotated = !Entry.bRotated;

	if (!CanPlaceItem(ItemInstance, Entry.X, Entry.Y, bNewRotated, ItemInstance))
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Grid rotate rejected. Item does not fit after rotation: %s"),
			*GetNameSafe(ItemInstance));
		return false;
	}

	Entry.bRotated = bNewRotated;

	MarkGridChanged();

	UE_LOG(LogCraterInventory, Log,
		TEXT("Rotated inventory item %s. Rotated=%s"),
		*GetNameSafe(ItemInstance),
		Entry.bRotated ? TEXT("true") : TEXT("false"));

	return true;
}

bool UCI_GridComponent::RequestAutoPlaceItem(ULyraInventoryItemInstance* ItemInstance)
{
	if (!ItemInstance)
	{
		return false;
	}

	if (GetOwner() && GetOwner()->HasAuthority())
	{
		return AutoPlaceItem_Internal(ItemInstance);
	}

	ServerAutoPlaceItem(ItemInstance);
	return true;
}

void UCI_GridComponent::ServerAutoPlaceItem_Implementation(ULyraInventoryItemInstance* ItemInstance)
{
	AutoPlaceItem_Internal(ItemInstance);
}

bool UCI_GridComponent::AutoPlaceItem_Internal(ULyraInventoryItemInstance* ItemInstance)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return false;
	}

	if (!InventoryContainsItem(ItemInstance))
	{
		return false;
	}

	int32 FoundX = 0;
	int32 FoundY = 0;

	if (!TryFindAvailablePlacementForItem(ItemInstance, FoundX, FoundY, false))
	{
		if (!TryFindAvailablePlacementForItem(ItemInstance, FoundX, FoundY, true))
		{
			UE_LOG(LogCraterInventory, Warning,
				TEXT("Auto-place failed. Inventory grid is full for item %s."),
				*GetNameSafe(ItemInstance));
			return false;
		}

		FCraterInventoryGridEntry NewEntry;
		NewEntry.ItemInstance = ItemInstance;
		NewEntry.X = FoundX;
		NewEntry.Y = FoundY;
		NewEntry.bRotated = true;

		GridEntries.Add(NewEntry);
		MarkGridChanged();
		return true;
	}

	FCraterInventoryGridEntry NewEntry;
	NewEntry.ItemInstance = ItemInstance;
	NewEntry.X = FoundX;
	NewEntry.Y = FoundY;
	NewEntry.bRotated = false;

	GridEntries.Add(NewEntry);
	MarkGridChanged();

	UE_LOG(LogCraterInventory, Log,
		TEXT("Auto-placed inventory item %s at X=%d Y=%d"),
		*GetNameSafe(ItemInstance),
		FoundX,
		FoundY);

	return true;
}

bool UCI_GridComponent::RequestDropItem(ULyraInventoryItemInstance* ItemInstance)
{
	if (!ItemInstance)
	{
		return false;
	}

	UCraterInventoryActionComponent* ActionComponent =
		GetOwner() ? GetOwner()->FindComponentByClass<UCraterInventoryActionComponent>() : nullptr;

	if (!ActionComponent)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Grid drop failed. No CraterInventoryActionComponent found on %s."),
			*GetNameSafe(GetOwner()));
		return false;
	}

	return ActionComponent->DropInventoryItem(ItemInstance);
}

bool UCI_GridComponent::HandleItemAdded(ULyraInventoryItemInstance* ItemInstance)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return false;
	}

	if (!ItemInstance)
	{
		return false;
	}

	if (FindEntryIndex(ItemInstance) != INDEX_NONE)
	{
		return true;
	}

	return AutoPlaceItem_Internal(ItemInstance);
}

bool UCI_GridComponent::HandleItemRemoved(ULyraInventoryItemInstance* ItemInstance)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return false;
	}

	const int32 RemovedCount = GridEntries.RemoveAll(
		[ItemInstance](const FCraterInventoryGridEntry& Entry)
		{
			return Entry.ItemInstance == ItemInstance;
		});

	if (RemovedCount > 0)
	{
		MarkGridChanged();

		UE_LOG(LogCraterInventory, Log,
			TEXT("Removed inventory item from grid: %s"),
			*GetNameSafe(ItemInstance));

		return true;
	}

	return false;
}

bool UCI_GridComponent::CanAutoPlaceDefinition(
	TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition) const
{
	if (!ItemDefinition)
	{
		return false;
	}

	int32 FoundX = 0;
	int32 FoundY = 0;

	return TryFindAvailablePlacementForDefinition(ItemDefinition, FoundX, FoundY, false)
		|| TryFindAvailablePlacementForDefinition(ItemDefinition, FoundX, FoundY, true);
}

bool UCI_GridComponent::TryFindAvailablePlacementForItem(
	ULyraInventoryItemInstance* ItemInstance,
	int32& OutX,
	int32& OutY,
	bool bRotated) const
{
	if (!ItemInstance)
	{
		return false;
	}

	const TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition = ItemInstance->GetItemDef();

	return TryFindAvailablePlacementForDefinition(
		ItemDefinition,
		OutX,
		OutY,
		bRotated);
}

bool UCI_GridComponent::TryFindAvailablePlacementForDefinition(
	TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition,
	int32& OutX,
	int32& OutY,
	bool bRotated) const
{
	for (int32 Y = 0; Y < GridHeight; ++Y)
	{
		for (int32 X = 0; X < GridWidth; ++X)
		{
			if (CanPlaceDefinition(ItemDefinition, X, Y, bRotated, nullptr))
			{
				OutX = X;
				OutY = Y;
				return true;
			}
		}
	}

	return false;
}

bool UCI_GridComponent::CanPlaceItem(
	ULyraInventoryItemInstance* ItemInstance,
	int32 TestX,
	int32 TestY,
	bool bRotated,
	ULyraInventoryItemInstance* IgnoredItem) const
{
	if (!ItemInstance)
	{
		return false;
	}

	return CanPlaceDefinition(
		ItemInstance->GetItemDef(),
		TestX,
		TestY,
		bRotated,
		IgnoredItem);
}

bool UCI_GridComponent::CanPlaceDefinition(
	TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition,
	int32 TestX,
	int32 TestY,
	bool bRotated,
	ULyraInventoryItemInstance* IgnoredItem) const
{
	if (!ItemDefinition)
	{
		return false;
	}

	const FIntPoint ItemSize = GetGridSizeForItemDefinition(ItemDefinition, bRotated);

	if (ItemSize.X <= 0 || ItemSize.Y <= 0)
	{
		return false;
	}

	if (TestX < 0 || TestY < 0)
	{
		return false;
	}

	if (TestX + ItemSize.X > GridWidth)
	{
		return false;
	}

	if (TestY + ItemSize.Y > GridHeight)
	{
		return false;
	}

	return !DoesAreaOverlapExistingItem(TestX, TestY, ItemSize, IgnoredItem);
}

bool UCI_GridComponent::DoesAreaOverlapExistingItem(
	int32 TestX,
	int32 TestY,
	const FIntPoint& TestSize,
	ULyraInventoryItemInstance* IgnoredItem) const
{
	const int32 TestRight = TestX + TestSize.X - 1;
	const int32 TestBottom = TestY + TestSize.Y - 1;

	for (const FCraterInventoryGridEntry& Entry : GridEntries)
	{
		if (!Entry.ItemInstance || Entry.ItemInstance == IgnoredItem)
		{
			continue;
		}

		const FIntPoint OtherSize = GetGridSizeForItem(Entry.ItemInstance, Entry.bRotated);

		const int32 OtherLeft = Entry.X;
		const int32 OtherTop = Entry.Y;
		const int32 OtherRight = Entry.X + OtherSize.X - 1;
		const int32 OtherBottom = Entry.Y + OtherSize.Y - 1;

		const bool bSeparated =
			TestRight < OtherLeft ||
			TestX > OtherRight ||
			TestBottom < OtherTop ||
			TestY > OtherBottom;

		if (!bSeparated)
		{
			return true;
		}
	}

	return false;
}

FIntPoint UCI_GridComponent::GetGridSizeForItem(
	ULyraInventoryItemInstance* ItemInstance,
	bool bRotated) const
{
	if (!ItemInstance)
	{
		return FIntPoint(1, 1);
	}

	return GetGridSizeForItemDefinition(ItemInstance->GetItemDef(), bRotated);
}

FIntPoint UCI_GridComponent::GetGridSizeForItemDefinition(
	TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition,
	bool bRotated) const
{
	FIntPoint Size(1, 1);

	const UCraterInventoryFragment_ItemData* ItemData =
		UCraterInventoryFragment_ItemData::FindItemDataFragment(ItemDefinition);

	if (ItemData)
	{
		Size.X = FMath::Max(1, ItemData->GridSize.X);
		Size.Y = FMath::Max(1, ItemData->GridSize.Y);
	}

	if (bRotated)
	{
		Swap(Size.X, Size.Y);
	}

	return Size;
}

bool UCI_GridComponent::InventoryContainsItem(ULyraInventoryItemInstance* ItemInstance) const
{
	if (!ItemInstance)
	{
		return false;
	}

	ULyraInventoryManagerComponent* InventoryManager = GetInventoryManager();
	if (!InventoryManager)
	{
		return false;
	}

	const TArray<ULyraInventoryItemInstance*> Items = InventoryManager->GetAllItems();
	return Items.Contains(ItemInstance);
}

int32 UCI_GridComponent::FindEntryIndex(ULyraInventoryItemInstance* ItemInstance) const
{
	if (!ItemInstance)
	{
		return INDEX_NONE;
	}

	for (int32 Index = 0; Index < GridEntries.Num(); ++Index)
	{
		if (GridEntries[Index].ItemInstance == ItemInstance)
		{
			return Index;
		}
	}

	return INDEX_NONE;
}

ULyraInventoryManagerComponent* UCI_GridComponent::GetInventoryManager() const
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return nullptr;
	}

	if (ULyraInventoryManagerComponent* InventoryManager =
		OwnerActor->FindComponentByClass<ULyraInventoryManagerComponent>())
	{
		return InventoryManager;
	}

	if (APawn* Pawn = Cast<APawn>(OwnerActor))
	{
		if (AController* Controller = Pawn->GetController())
		{
			return Controller->FindComponentByClass<ULyraInventoryManagerComponent>();
		}
	}

	if (AController* Controller = Cast<AController>(OwnerActor))
	{
		if (APawn* Pawn = Controller->GetPawn())
		{
			return Pawn->FindComponentByClass<ULyraInventoryManagerComponent>();
		}
	}

	return nullptr;
}

void UCI_GridComponent::MarkGridChanged()
{
	OnGridChanged.Broadcast();

	if (AActor* OwnerActor = GetOwner())
	{
		OwnerActor->ForceNetUpdate();
	}
}

void UCI_GridComponent::DebugDumpGrid() const
{
	UE_LOG(LogCraterInventory, Warning,
		TEXT("===== Crater Inventory Grid Dump ====="));

	UE_LOG(LogCraterInventory, Warning,
		TEXT("Owner=%s GridSize=%dx%d EntryCount=%d"),
		*GetNameSafe(GetOwner()),
		GridWidth,
		GridHeight,
		GridEntries.Num());

	ULyraInventoryManagerComponent* InventoryManager = GetInventoryManager();

	if (!InventoryManager)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("No LyraInventoryManagerComponent found."));
	}
	else
	{
		const TArray<ULyraInventoryItemInstance*> Items = InventoryManager->GetAllItems();

		UE_LOG(LogCraterInventory, Warning,
			TEXT("Lyra inventory item count=%d"),
			Items.Num());

		for (ULyraInventoryItemInstance* Item : Items)
		{
			UE_LOG(LogCraterInventory, Warning,
				TEXT("Inventory Item=%s ItemDef=%s"),
				*GetNameSafe(Item),
				Item ? *GetNameSafe(Item->GetItemDef().Get()) : TEXT("None"));
		}
	}

	for (const FCraterInventoryGridEntry& Entry : GridEntries)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Grid Entry Item=%s ItemDef=%s X=%d Y=%d Rotated=%s"),
			*GetNameSafe(Entry.ItemInstance),
			Entry.ItemInstance ? *GetNameSafe(Entry.ItemInstance->GetItemDef().Get()) : TEXT("None"),
			Entry.X,
			Entry.Y,
			Entry.bRotated ? TEXT("true") : TEXT("false"));
	}

	UE_LOG(LogCraterInventory, Warning,
		TEXT("======================================"));
}