// Fill out your copyright notice in the Description page of Project Settings.


#include "CraterHW/Inventory/Component/CraterInventoryActionComponent.h"
#include "CraterHW/Inventory/CraterInventoryFragment_ItemData.h"
#include "CraterHW/Inventory/Fragment/CIF_EquippableItem.h"
#include "CraterHW/Inventory/InventoryLog.h"
#include "CraterHW/Pickups/CraterWorldPickup.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Equipment/LyraEquipmentDefinition.h"
#include "Equipment/LyraEquipmentInstance.h"
#include "Equipment/LyraEquipmentManagerComponent.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "Net/UnrealNetwork.h"
#include "CraterHW/UI/Component/CI_GridComponent.h"
#include "Equipment/LyraQuickBarComponent.h"
#include "CraterHW/Inventory/Fragment/CIF_QuickBarWeapon.h"

UCraterInventoryActionComponent::UCraterInventoryActionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	SetIsReplicatedByDefault(true);

	DefaultPickupActorClass = ACraterWorldPickup::StaticClass();

	MaxPickupUseDistance = 400.0f;
	PickupTraceDistance = 600.0f;

	DropForwardDistance = 125.0f;
	DropUpOffset = 40.0f;
	bTraceDropToGround = true;
}

void UCraterInventoryActionComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!GetInventoryManager())
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("CraterInventoryActionComponent on %s could not find LyraInventoryManagerComponent. "
				 "Recommended owner is PlayerController."),
			*GetNameSafe(GetOwner()));
	}

	if (GetOwner() && GetOwner()->HasAuthority() && !GetEquipmentManager())
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("CraterInventoryActionComponent could not find LyraEquipmentManagerComponent on the controlled pawn. "
				 "Add LyraEquipmentManagerComponent to your pawn for equipping to work."));
	}
}

void UCraterInventoryActionComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UCraterInventoryActionComponent, EquippedHelmetItem);
	DOREPLIFETIME(UCraterInventoryActionComponent, EquippedUtilityItem);
}

void UCraterInventoryActionComponent::OnRep_EquippedItems()
{
	UE_LOG(LogCraterInventory, Log,
		TEXT("Equipped items updated. Helmet=%s Utility=%s"),
		*GetNameSafe(EquippedHelmetItem),
		*GetNameSafe(EquippedUtilityItem));
}

// ------------------------------------------------------------------------
// Pickup
// ------------------------------------------------------------------------

bool UCraterInventoryActionComponent::TryPickupFocusedWorldItem()
{
	AController* Controller = GetOwningController();
	APawn* Pawn = GetOwningPawn();

	if (!Controller || !Pawn)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("TryPickupFocusedWorldItem failed. Controller=%s Pawn=%s"),
			*GetNameSafe(Controller),
			*GetNameSafe(Pawn));
		return false;
	}

	FVector ViewLocation = FVector::ZeroVector;
	FRotator ViewRotation = FRotator::ZeroRotator;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);

	const FVector TraceStart = ViewLocation;
	const FVector TraceEnd = TraceStart + (ViewRotation.Vector() * PickupTraceDistance);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CraterPickupTrace), false);
	QueryParams.AddIgnoredActor(Pawn);

	FHitResult Hit;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(
		Hit,
		TraceStart,
		TraceEnd,
		ECC_Visibility,
		QueryParams);

	if (!bHit)
	{
		UE_LOG(LogCraterInventory, Warning, TEXT("Pickup trace hit nothing."));
		return false;
	}

	UE_LOG(LogCraterInventory, Warning,
		TEXT("Pickup trace hit actor: %s component: %s"),
		*GetNameSafe(Hit.GetActor()),
		*GetNameSafe(Hit.GetComponent()));

	ACraterWorldPickup* Pickup = Cast<ACraterWorldPickup>(Hit.GetActor());
	if (!Pickup)
	{
		UE_LOG(LogCraterInventory, Warning, TEXT("Hit actor is not ACraterWorldPickup."));
		return false;
	}

	return TryPickupWorldItem(Pickup);
}

bool UCraterInventoryActionComponent::TryPickupWorldItem(ACraterWorldPickup* Pickup)
{
	if (!Pickup)
	{
		return false;
	}

	if (AActor* Owner = GetOwner())
	{
		if (Owner->HasAuthority())
		{
			return TryPickupWorldItem_Internal(Pickup);
		}
	}

	ServerTryPickupWorldItem(Pickup);
	return true;
}

void UCraterInventoryActionComponent::ServerTryPickupWorldItem_Implementation(ACraterWorldPickup* Pickup)
{
	TryPickupWorldItem_Internal(Pickup);
}

bool UCraterInventoryActionComponent::TryPickupWorldItem_Internal(ACraterWorldPickup* Pickup)
{
	if (!Pickup)
	{
		return false;
	}

	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority())
	{
		return false;
	}

	APawn* Pawn = GetOwningPawn();
	if (!Pawn)
	{
		return false;
	}

	if (!Pickup->CanBePickedUpBy(Pawn, MaxPickupUseDistance))
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Pickup validation failed. Pawn=%s Pickup=%s"),
			*GetNameSafe(Pawn),
			*GetNameSafe(Pickup));
		return false;
	}

	return Pickup->TryGiveToPawn(Pawn);
}

// ------------------------------------------------------------------------
// Drop
// ------------------------------------------------------------------------

bool UCraterInventoryActionComponent::DropInventoryItem(ULyraInventoryItemInstance* ItemInstance)
{
	if (!ItemInstance)
	{
		return false;
	}

	if (AActor* Owner = GetOwner())
	{
		if (Owner->HasAuthority())
		{
			return DropInventoryItem_Internal(ItemInstance);
		}
	}

	ServerDropInventoryItem(ItemInstance);
	return true;
}

void UCraterInventoryActionComponent::ServerDropInventoryItem_Implementation(ULyraInventoryItemInstance* ItemInstance)
{
	DropInventoryItem_Internal(ItemInstance);
}

bool UCraterInventoryActionComponent::DropInventoryItem_Internal(ULyraInventoryItemInstance* ItemInstance)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority())
	{
		return false;
	}

	if (!ItemInstance)
	{
		return false;
	}

	ULyraInventoryManagerComponent* InventoryManager = GetInventoryManager();
	if (!InventoryManager)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Drop failed. No LyraInventoryManagerComponent found on %s."),
			*GetNameSafe(GetOwner()));
		return false;
	}

	if (!InventoryContainsItem(InventoryManager, ItemInstance))
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Drop rejected. ItemInstance %s is not owned by this inventory."),
			*GetNameSafe(ItemInstance));
		return false;
	}

	TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition = ItemInstance->GetItemDef();
	if (!ItemDefinition)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Drop failed. ItemInstance %s has no item definition."),
			*GetNameSafe(ItemInstance));
		return false;
	}

	if (!UnequipItemIfCurrentlyEquipped_Internal(ItemInstance))
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Drop failed. Could not unequip item before dropping: %s"),
			*GetNameSafe(ItemInstance));
		return false;
	}
	
	if (!RemoveItemFromQuickBarIfSlotted_Internal(ItemInstance))
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Drop failed. Could not remove item from quickbar before dropping: %s"),
			*GetNameSafe(ItemInstance));
		return false;
	}

	APawn* Pawn = GetOwningPawn();
	if (!Pawn)
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	TSubclassOf<ACraterWorldPickup> PickupActorClass = GetPickupActorClassForItem(ItemDefinition);
	if (!PickupActorClass)
	{
		PickupActorClass = ACraterWorldPickup::StaticClass();
	}

	const FTransform DropTransform = BuildDropTransform(Pawn);

	ACraterWorldPickup* SpawnedPickup = World->SpawnActorDeferred<ACraterWorldPickup>(
		PickupActorClass,
		DropTransform,
		nullptr,
		Pawn,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);

	if (!SpawnedPickup)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Drop failed. Could not spawn pickup actor for %s."),
			*GetNameSafe(ItemDefinition.Get()));
		return false;
	}

	constexpr int32 DroppedStackCount = 1;

	SpawnedPickup->InitializePickup(ItemDefinition, DroppedStackCount, Pawn, 0.35f);
	UGameplayStatics::FinishSpawningActor(SpawnedPickup, DropTransform);

	if (AController* Controller = GetOwningController())
	{
		if (UCI_GridComponent* GridComponent =
			Controller->FindComponentByClass<UCI_GridComponent>())
		{
			GridComponent->HandleItemRemoved(ItemInstance);
		}
	}
	
	InventoryManager->RemoveItemInstance(ItemInstance);

	UE_LOG(LogCraterInventory, Log,
		TEXT("%s dropped %s"),
		*GetNameSafe(Pawn),
		*GetNameSafe(ItemDefinition.Get()));

	return true;
}

bool UCraterInventoryActionComponent::DropFirstInventoryItemForTesting()
{
	if (AActor* Owner = GetOwner())
	{
		if (Owner->HasAuthority())
		{
			return DropFirstInventoryItemForTesting_Internal();
		}
	}

	ServerDropFirstInventoryItemForTesting();
	return true;
}

void UCraterInventoryActionComponent::ServerDropFirstInventoryItemForTesting_Implementation()
{
	DropFirstInventoryItemForTesting_Internal();
}

bool UCraterInventoryActionComponent::DropFirstInventoryItemForTesting_Internal()
{
	ULyraInventoryManagerComponent* InventoryManager = GetInventoryManager();
	if (!InventoryManager)
	{
		return false;
	}

	const TArray<ULyraInventoryItemInstance*> Items = InventoryManager->GetAllItems();
	if (Items.Num() <= 0)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("DropFirstInventoryItemForTesting failed. Inventory is empty."));
		return false;
	}

	return DropInventoryItem_Internal(Items[0]);
}

// ------------------------------------------------------------------------
// Equip / Unequip
// ------------------------------------------------------------------------

bool UCraterInventoryActionComponent::EquipInventoryItem(ULyraInventoryItemInstance* ItemInstance)
{
	if (!ItemInstance)
	{
		return false;
	}

	if (AActor* Owner = GetOwner())
	{
		if (Owner->HasAuthority())
		{
			return EquipInventoryItem_Internal(ItemInstance);
		}
	}

	ServerEquipInventoryItem(ItemInstance);
	return true;
}

void UCraterInventoryActionComponent::ServerEquipInventoryItem_Implementation(ULyraInventoryItemInstance* ItemInstance)
{
	EquipInventoryItem_Internal(ItemInstance);
}

bool UCraterInventoryActionComponent::EquipInventoryItem_Internal(ULyraInventoryItemInstance* ItemInstance)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority())
	{
		return false;
	}

	if (!ItemInstance)
	{
		return false;
	}

	ULyraInventoryManagerComponent* InventoryManager = GetInventoryManager();
	if (!InventoryManager)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Equip failed. No LyraInventoryManagerComponent found."));
		return false;
	}

	if (!InventoryContainsItem(InventoryManager, ItemInstance))
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Equip rejected. ItemInstance %s is not owned by this inventory."),
			*GetNameSafe(ItemInstance));
		return false;
	}

	TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition = ItemInstance->GetItemDef();
	if (!ItemDefinition)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Equip failed. ItemInstance has no item definition."));
		return false;
	}

	const UCIF_QuickBarWeapon* QuickBarWeaponFragment =
	UCIF_QuickBarWeapon::FindQuickBarWeaponFragment(ItemDefinition);

	if (QuickBarWeaponFragment)
	{
		return EquipWeaponItemToQuickBar_Internal(ItemInstance);
	}
	
	const UCIF_EquippableItem* EquippableFragment =
		UCIF_EquippableItem::FindEquippableFragment(ItemDefinition);

	if (!EquippableFragment)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Equip failed. Item %s has no Crater Equippable Item Fragment."),
			*GetNameSafe(ItemDefinition.Get()));
		return false;
	}

	if (EquippableFragment->Slot == ECraterEquipmentSlot::None)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Equip failed. Item %s has Slot=None."),
			*GetNameSafe(ItemDefinition.Get()));
		return false;
	}

	if (!EquippableFragment->EquipmentDefinition)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Equip failed. Item %s has no EquipmentDefinition."),
			*GetNameSafe(ItemDefinition.Get()));
		return false;
	}

	ULyraEquipmentManagerComponent* EquipmentManager = GetEquipmentManager();
	if (!EquipmentManager)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Equip failed. No LyraEquipmentManagerComponent found on pawn."));
		return false;
	}

	if (GetEquippedItemInSlot(EquippableFragment->Slot) == ItemInstance)
	{
		UE_LOG(LogCraterInventory, Log,
			TEXT("Equip skipped. Item is already equipped: %s"),
			*GetNameSafe(ItemInstance));
		return true;
	}

	if (!UnequipSlot_Internal(EquippableFragment->Slot))
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Equip failed. Could not clear existing item in slot."));
		return false;
	}

	ULyraEquipmentInstance* NewEquipmentInstance =
		EquipmentManager->EquipItem(EquippableFragment->EquipmentDefinition);

	if (!NewEquipmentInstance)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Equip failed. Lyra EquipmentManager returned null for %s."),
			*GetNameSafe(EquippableFragment->EquipmentDefinition.Get()));
		return false;
	}

	SetEquippedSlotItem(
		EquippableFragment->Slot,
		ItemInstance,
		NewEquipmentInstance);

	if (Owner)
	{
		Owner->ForceNetUpdate();
	}

	UE_LOG(LogCraterInventory, Log,
		TEXT("Equipped item %s into slot %d using equipment definition %s."),
		*GetNameSafe(ItemDefinition.Get()),
		static_cast<int32>(EquippableFragment->Slot),
		*GetNameSafe(EquippableFragment->EquipmentDefinition.Get()));

	return true;
}

bool UCraterInventoryActionComponent::UnequipSlot(ECraterEquipmentSlot Slot)
{
	if (Slot == ECraterEquipmentSlot::None)
	{
		return false;
	}

	if (AActor* Owner = GetOwner())
	{
		if (Owner->HasAuthority())
		{
			return UnequipSlot_Internal(Slot);
		}
	}

	ServerUnequipSlot(Slot);
	return true;
}

void UCraterInventoryActionComponent::ServerUnequipSlot_Implementation(ECraterEquipmentSlot Slot)
{
	UnequipSlot_Internal(Slot);
}

bool UCraterInventoryActionComponent::UnequipSlot_Internal(ECraterEquipmentSlot Slot)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority())
	{
		return false;
	}

	if (Slot == ECraterEquipmentSlot::None)
	{
		return false;
	}

	ULyraEquipmentInstance* EquipmentInstance = GetEquipmentInstanceInSlot(Slot);
	ULyraInventoryItemInstance* InventoryItem = GetEquippedItemInSlot(Slot);

	if (!EquipmentInstance && !InventoryItem)
	{
		return true;
	}

	ULyraEquipmentManagerComponent* EquipmentManager = GetEquipmentManager();

	if (EquipmentInstance)
	{
		if (!EquipmentManager)
		{
			UE_LOG(LogCraterInventory, Warning,
				TEXT("Unequip failed. No LyraEquipmentManagerComponent found."));
			return false;
		}

		EquipmentManager->UnequipItem(EquipmentInstance);
	}

	ClearEquippedSlot(Slot);

	if (Owner)
	{
		Owner->ForceNetUpdate();
	}

	UE_LOG(LogCraterInventory, Log,
		TEXT("Unequipped slot %d. Previous item was %s."),
		static_cast<int32>(Slot),
		*GetNameSafe(InventoryItem));

	return true;
}

bool UCraterInventoryActionComponent::UnequipItemIfCurrentlyEquipped_Internal(ULyraInventoryItemInstance* ItemInstance)
{
	if (!ItemInstance)
	{
		return true;
	}

	if (EquippedHelmetItem == ItemInstance)
	{
		return UnequipSlot_Internal(ECraterEquipmentSlot::Helmet);
	}

	if (EquippedUtilityItem == ItemInstance)
	{
		return UnequipSlot_Internal(ECraterEquipmentSlot::Utility);
	}

	return true;
}

bool UCraterInventoryActionComponent::IsItemEquipped(ULyraInventoryItemInstance* ItemInstance) const
{
	return ItemInstance && (EquippedHelmetItem == ItemInstance || EquippedUtilityItem == ItemInstance);
}

ULyraInventoryItemInstance* UCraterInventoryActionComponent::GetEquippedItemInSlot(ECraterEquipmentSlot Slot) const
{
	switch (Slot)
	{
	case ECraterEquipmentSlot::Helmet:
		return EquippedHelmetItem;

	case ECraterEquipmentSlot::Utility:
		return EquippedUtilityItem;

	default:
		return nullptr;
	}
}

ULyraEquipmentInstance* UCraterInventoryActionComponent::GetEquipmentInstanceInSlot(ECraterEquipmentSlot Slot) const
{
	switch (Slot)
	{
	case ECraterEquipmentSlot::Helmet:
		return EquippedHelmetEquipmentInstance;

	case ECraterEquipmentSlot::Utility:
		return EquippedUtilityEquipmentInstance;

	default:
		return nullptr;
	}
}

void UCraterInventoryActionComponent::SetEquippedSlotItem(
	ECraterEquipmentSlot Slot,
	ULyraInventoryItemInstance* InventoryItem,
	ULyraEquipmentInstance* EquipmentInstance)
{
	switch (Slot)
	{
	case ECraterEquipmentSlot::Helmet:
		EquippedHelmetItem = InventoryItem;
		EquippedHelmetEquipmentInstance = EquipmentInstance;
		break;

	case ECraterEquipmentSlot::Utility:
		EquippedUtilityItem = InventoryItem;
		EquippedUtilityEquipmentInstance = EquipmentInstance;
		break;

	default:
		break;
	}
}

void UCraterInventoryActionComponent::ClearEquippedSlot(ECraterEquipmentSlot Slot)
{
	SetEquippedSlotItem(Slot, nullptr, nullptr);
}

bool UCraterInventoryActionComponent::EquipFirstInventoryItemForTesting()
{
	ULyraInventoryManagerComponent* InventoryManager = GetInventoryManager();
	if (!InventoryManager)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("EquipFirstInventoryItemForTesting failed. No inventory manager found."));
		return false;
	}

	const TArray<ULyraInventoryItemInstance*> Items = InventoryManager->GetAllItems();

	UE_LOG(LogCraterInventory, Warning,
		TEXT("EquipFirstInventoryItemForTesting: Inventory has %d item(s)."),
		Items.Num());

	for (ULyraInventoryItemInstance* Item : Items)
	{
		if (!Item)
		{
			UE_LOG(LogCraterInventory, Warning, TEXT("Inventory item is null."));
			continue;
		}

		const TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition = Item->GetItemDef();

		UE_LOG(LogCraterInventory, Warning,
			TEXT("Checking inventory item instance=%s ItemDefinition=%s"),
			*GetNameSafe(Item),
			*GetNameSafe(ItemDefinition.Get()));

		if (!ItemDefinition)
		{
			UE_LOG(LogCraterInventory, Warning,
				TEXT("Item has no ItemDefinition."));
			continue;
		}

		const ULyraInventoryItemDefinition* ItemCDO = ItemDefinition.GetDefaultObject();
		if (!ItemCDO)
		{
			UE_LOG(LogCraterInventory, Warning,
				TEXT("ItemDefinition has no CDO: %s"),
				*GetNameSafe(ItemDefinition.Get()));
			continue;
		}

		const UCIF_EquippableItem* EquippableFragment =
			UCIF_EquippableItem::FindEquippableFragment(ItemDefinition);

		if (!EquippableFragment)
		{
			UE_LOG(LogCraterInventory, Warning,
				TEXT("ItemDefinition %s has NO Crater Equippable Item Fragment."),
				*GetNameSafe(ItemDefinition.Get()));
			continue;
		}

		UE_LOG(LogCraterInventory, Warning,
			TEXT("Found Equippable Fragment. Slot=%d EquipmentDefinition=%s"),
			static_cast<int32>(EquippableFragment->Slot),
			*GetNameSafe(EquippableFragment->EquipmentDefinition.Get()));

		if (EquippableFragment->Slot == ECraterEquipmentSlot::None)
		{
			UE_LOG(LogCraterInventory, Warning,
				TEXT("ItemDefinition %s has Slot=None."),
				*GetNameSafe(ItemDefinition.Get()));
			continue;
		}

		if (!EquippableFragment->EquipmentDefinition)
		{
			UE_LOG(LogCraterInventory, Warning,
				TEXT("ItemDefinition %s has no EquipmentDefinition assigned."),
				*GetNameSafe(ItemDefinition.Get()));
			continue;
		}

		return EquipInventoryItem_Internal(Item);
	}

	UE_LOG(LogCraterInventory, Warning,
		TEXT("EquipFirstInventoryItemForTesting failed. No equippable item found."));

	return false;
}

void UCraterInventoryActionComponent::ServerEquipFirstInventoryItemForTesting_Implementation()
{
	EquipFirstInventoryItemForTesting_Internal();
}

bool UCraterInventoryActionComponent::EquipFirstInventoryItemForTesting_Internal()
{
	ULyraInventoryManagerComponent* InventoryManager = GetInventoryManager();
	if (!InventoryManager)
	{
		return false;
	}

	const TArray<ULyraInventoryItemInstance*> Items = InventoryManager->GetAllItems();

	for (ULyraInventoryItemInstance* Item : Items)
	{
		if (!Item)
		{
			continue;
		}

		const TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition = Item->GetItemDef();
		const UCIF_EquippableItem* EquippableFragment =
			UCIF_EquippableItem::FindEquippableFragment(ItemDefinition);

		if (EquippableFragment && EquippableFragment->Slot != ECraterEquipmentSlot::None)
		{
			return EquipInventoryItem_Internal(Item);
		}
	}

	UE_LOG(LogCraterInventory, Warning,
		TEXT("EquipFirstInventoryItemForTesting failed. No equippable item found."));
	return false;
}

bool UCraterInventoryActionComponent::UnequipHelmetForTesting()
{
	return UnequipSlot(ECraterEquipmentSlot::Helmet);
}

bool UCraterInventoryActionComponent::UnequipUtilityForTesting()
{
	return UnequipSlot(ECraterEquipmentSlot::Utility);
}

// ------------------------------------------------------------------------
// Helpers
// ------------------------------------------------------------------------

APawn* UCraterInventoryActionComponent::GetOwningPawn() const
{
	const AActor* Owner = GetOwner();

	if (!Owner)
	{
		return nullptr;
	}

	if (const AController* Controller = Cast<AController>(Owner))
	{
		return Controller->GetPawn();
	}

	if (APawn* Pawn = const_cast<APawn*>(Cast<APawn>(Owner)))
	{
		return Pawn;
	}

	return nullptr;
}

AController* UCraterInventoryActionComponent::GetOwningController() const
{
	const AActor* Owner = GetOwner();

	if (!Owner)
	{
		return nullptr;
	}

	if (AController* Controller = const_cast<AController*>(Cast<AController>(Owner)))
	{
		return Controller;
	}

	if (const APawn* Pawn = Cast<APawn>(Owner))
	{
		return Pawn->GetController();
	}

	return nullptr;
}

ULyraInventoryManagerComponent* UCraterInventoryActionComponent::GetInventoryManager() const
{
	const AActor* Owner = GetOwner();

	if (!Owner)
	{
		return nullptr;
	}

	if (ULyraInventoryManagerComponent* InventoryManager =
		const_cast<AActor*>(Owner)->FindComponentByClass<ULyraInventoryManagerComponent>())
	{
		return InventoryManager;
	}

	if (const APawn* Pawn = Cast<APawn>(Owner))
	{
		if (AController* Controller = Pawn->GetController())
		{
			return Controller->FindComponentByClass<ULyraInventoryManagerComponent>();
		}
	}

	if (const AController* Controller = Cast<AController>(Owner))
	{
		if (APawn* Pawn = Controller->GetPawn())
		{
			return Pawn->FindComponentByClass<ULyraInventoryManagerComponent>();
		}
	}

	return nullptr;
}

ULyraEquipmentManagerComponent* UCraterInventoryActionComponent::GetEquipmentManager() const
{
	APawn* Pawn = GetOwningPawn();

	if (Pawn)
	{
		if (ULyraEquipmentManagerComponent* EquipmentManager =
			Pawn->FindComponentByClass<ULyraEquipmentManagerComponent>())
		{
			return EquipmentManager;
		}
	}

	AController* Controller = GetOwningController();

	if (Controller)
	{
		if (ULyraEquipmentManagerComponent* EquipmentManager =
			Controller->FindComponentByClass<ULyraEquipmentManagerComponent>())
		{
			return EquipmentManager;
		}
	}

	return nullptr;
}

bool UCraterInventoryActionComponent::InventoryContainsItem(
	ULyraInventoryManagerComponent* InventoryManager,
	ULyraInventoryItemInstance* ItemInstance) const
{
	if (!InventoryManager || !ItemInstance)
	{
		return false;
	}

	const TArray<ULyraInventoryItemInstance*> Items = InventoryManager->GetAllItems();
	return Items.Contains(ItemInstance);
}

TSubclassOf<ACraterWorldPickup> UCraterInventoryActionComponent::GetPickupActorClassForItem(
	TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition) const
{
	const UCraterInventoryFragment_ItemData* ItemData =
		UCraterInventoryFragment_ItemData::FindItemDataFragment(ItemDefinition);

	if (ItemData && ItemData->PickupActorClass)
	{
		return ItemData->PickupActorClass;
	}

	if (DefaultPickupActorClass)
	{
		return DefaultPickupActorClass;
	}

	return ACraterWorldPickup::StaticClass();
}

FTransform UCraterInventoryActionComponent::BuildDropTransform(APawn* SourcePawn) const
{
	if (!SourcePawn)
	{
		return FTransform::Identity;
	}

	const FVector PawnLocation = SourcePawn->GetActorLocation();
	FVector Forward = SourcePawn->GetActorForwardVector();
	Forward.Z = 0.0f;

	if (!Forward.Normalize())
	{
		Forward = FVector::ForwardVector;
	}

	FVector DropLocation = PawnLocation + (Forward * DropForwardDistance) + FVector(0.0f, 0.0f, DropUpOffset);

	if (bTraceDropToGround && GetWorld())
	{
		const FVector TraceStart = DropLocation + FVector(0.0f, 0.0f, 80.0f);
		const FVector TraceEnd = DropLocation - FVector(0.0f, 0.0f, 250.0f);

		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CraterDropTrace), false);
		QueryParams.AddIgnoredActor(SourcePawn);

		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
		{
			DropLocation = Hit.ImpactPoint + FVector(0.0f, 0.0f, DropUpOffset);
		}
	}

	const FRotator DropRotation(0.0f, SourcePawn->GetActorRotation().Yaw, 0.0f);
	return FTransform(DropRotation, DropLocation, FVector::OneVector);
}

bool UCraterInventoryActionComponent::EquipFirstUtilityItemForTesting()
{
	if (AActor* Owner = GetOwner())
	{
		if (Owner->HasAuthority())
		{
			return EquipFirstItemInSlotForTesting_Internal(ECraterEquipmentSlot::Utility);
		}
	}

	ServerEquipFirstItemInSlotForTesting(ECraterEquipmentSlot::Utility);
	return true;
}

bool UCraterInventoryActionComponent::EquipFirstHelmetItemForTesting()
{
	if (AActor* Owner = GetOwner())
	{
		if (Owner->HasAuthority())
		{
			return EquipFirstItemInSlotForTesting_Internal(ECraterEquipmentSlot::Helmet);
		}
	}

	ServerEquipFirstItemInSlotForTesting(ECraterEquipmentSlot::Helmet);
	return true;
}

void UCraterInventoryActionComponent::ServerEquipFirstItemInSlotForTesting_Implementation(ECraterEquipmentSlot Slot)
{
	EquipFirstItemInSlotForTesting_Internal(Slot);
}

bool UCraterInventoryActionComponent::EquipFirstItemInSlotForTesting_Internal(ECraterEquipmentSlot Slot)
{
	ULyraInventoryManagerComponent* InventoryManager = GetInventoryManager();
	if (!InventoryManager)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("EquipFirstItemInSlotForTesting failed. No inventory manager found."));
		return false;
	}

	const TArray<ULyraInventoryItemInstance*> Items = InventoryManager->GetAllItems();

	UE_LOG(LogCraterInventory, Warning,
		TEXT("EquipFirstItemInSlotForTesting: Inventory has %d item(s). Looking for slot %d."),
		Items.Num(),
		static_cast<int32>(Slot));

	for (ULyraInventoryItemInstance* Item : Items)
	{
		if (!Item)
		{
			continue;
		}

		const TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition = Item->GetItemDef();

		const UCIF_EquippableItem* EquippableFragment =
			UCIF_EquippableItem::FindEquippableFragment(ItemDefinition);

		if (!EquippableFragment)
		{
			continue;
		}

		if (EquippableFragment->Slot != Slot)
		{
			continue;
		}

		if (!EquippableFragment->EquipmentDefinition)
		{
			UE_LOG(LogCraterInventory, Warning,
				TEXT("Item %s matches slot %d but has no EquipmentDefinition."),
				*GetNameSafe(ItemDefinition.Get()),
				static_cast<int32>(Slot));
			continue;
		}

		return EquipInventoryItem_Internal(Item);
	}

	UE_LOG(LogCraterInventory, Warning,
		TEXT("EquipFirstItemInSlotForTesting failed. No item found for slot %d."),
		static_cast<int32>(Slot));

	return false;
}

bool UCraterInventoryActionComponent::EquipWeaponItemToQuickBar(ULyraInventoryItemInstance* ItemInstance)
{
	if (!ItemInstance)
	{
		return false;
	}

	if (AActor* Owner = GetOwner())
	{
		if (Owner->HasAuthority())
		{
			return EquipWeaponItemToQuickBar_Internal(ItemInstance);
		}
	}

	ServerEquipWeaponItemToQuickBar(ItemInstance);
	return true;
}

void UCraterInventoryActionComponent::ServerEquipWeaponItemToQuickBar_Implementation(
	ULyraInventoryItemInstance* ItemInstance)
{
	EquipWeaponItemToQuickBar_Internal(ItemInstance);
}

bool UCraterInventoryActionComponent::EquipWeaponItemToQuickBar_Internal(
	ULyraInventoryItemInstance* ItemInstance)
{
	AActor* Owner = GetOwner();

	if (!Owner || !Owner->HasAuthority())
	{
		return false;
	}

	if (!ItemInstance)
	{
		return false;
	}

	ULyraInventoryManagerComponent* InventoryManager = GetInventoryManager();
	if (!InventoryManager)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("QuickBar equip failed. No LyraInventoryManagerComponent found."));
		return false;
	}

	if (!InventoryContainsItem(InventoryManager, ItemInstance))
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("QuickBar equip rejected. Item %s is not owned by this inventory."),
			*GetNameSafe(ItemInstance));
		return false;
	}

	TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition = ItemInstance->GetItemDef();
	if (!ItemDefinition)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("QuickBar equip failed. Item has no ItemDefinition."));
		return false;
	}

	const UCIF_QuickBarWeapon* QuickBarFragment =
		UCIF_QuickBarWeapon::FindQuickBarWeaponFragment(ItemDefinition);

	if (!QuickBarFragment)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("QuickBar equip failed. Item %s has no Crater QuickBar Weapon Fragment."),
			*GetNameSafe(ItemDefinition.Get()));
		return false;
	}

	ULyraQuickBarComponent* QuickBarComponent = GetQuickBarComponent();
	if (!QuickBarComponent)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("QuickBar equip failed. No LyraQuickBarComponent found on controller/pawn."));
		return false;
	}

	const int32 ExistingSlot = FindItemInQuickBar(QuickBarComponent, ItemInstance);

	if (ExistingSlot != INDEX_NONE)
	{
		UE_LOG(LogCraterInventory, Log,
			TEXT("Weapon %s is already in quickbar slot %d."),
			*GetNameSafe(ItemDefinition.Get()),
			ExistingSlot);

		if (QuickBarFragment->bActivateAfterEquip)
		{
			QuickBarComponent->SetActiveSlotIndex(ExistingSlot);
		}

		return true;
	}

	const int32 TargetSlot = ChooseQuickBarSlotForWeapon(QuickBarComponent, QuickBarFragment);

	if (TargetSlot == INDEX_NONE)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("QuickBar equip failed. Could not find or choose a quickbar slot for %s."),
			*GetNameSafe(ItemDefinition.Get()));
		return false;
	}

	const TArray<ULyraInventoryItemInstance*> CurrentSlots = QuickBarComponent->GetSlots();

	if (CurrentSlots.IsValidIndex(TargetSlot) && CurrentSlots[TargetSlot] != nullptr)
	{
		if (!QuickBarFragment->bReplaceOccupiedSlot)
		{
			UE_LOG(LogCraterInventory, Warning,
				TEXT("QuickBar equip failed. Target slot %d is occupied and replacement is disabled."),
				TargetSlot);
			return false;
		}

		ULyraInventoryItemInstance* RemovedItem = QuickBarComponent->RemoveItemFromSlot(TargetSlot);

		UE_LOG(LogCraterInventory, Log,
			TEXT("QuickBar slot %d occupied. Removed %s from quickbar; item remains in inventory."),
			TargetSlot,
			*GetNameSafe(RemovedItem));
	}

	QuickBarComponent->AddItemToSlot(TargetSlot, ItemInstance);

	if (QuickBarFragment->bActivateAfterEquip)
	{
		QuickBarComponent->SetActiveSlotIndex(TargetSlot);
	}

	UE_LOG(LogCraterInventory, Log,
		TEXT("Equipped weapon %s to Lyra quickbar slot %d. Activate=%s"),
		*GetNameSafe(ItemDefinition.Get()),
		TargetSlot,
		QuickBarFragment->bActivateAfterEquip ? TEXT("true") : TEXT("false"));

	if (Owner)
	{
		Owner->ForceNetUpdate();
	}

	return true;
}

ULyraQuickBarComponent* UCraterInventoryActionComponent::GetQuickBarComponent() const
{
	AController* Controller = GetOwningController();

	if (Controller)
	{
		if (ULyraQuickBarComponent* QuickBarComponent =
			Controller->FindComponentByClass<ULyraQuickBarComponent>())
		{
			return QuickBarComponent;
		}
	}

	APawn* Pawn = GetOwningPawn();

	if (Pawn)
	{
		if (ULyraQuickBarComponent* QuickBarComponent =
			Pawn->FindComponentByClass<ULyraQuickBarComponent>())
		{
			return QuickBarComponent;
		}
	}

	return nullptr;
}

int32 UCraterInventoryActionComponent::FindItemInQuickBar(
	ULyraQuickBarComponent* QuickBarComponent,
	ULyraInventoryItemInstance* ItemInstance) const
{
	if (!QuickBarComponent || !ItemInstance)
	{
		return INDEX_NONE;
	}

	const TArray<ULyraInventoryItemInstance*> Slots = QuickBarComponent->GetSlots();

	for (int32 SlotIndex = 0; SlotIndex < Slots.Num(); ++SlotIndex)
	{
		if (Slots[SlotIndex] == ItemInstance)
		{
			return SlotIndex;
		}
	}

	return INDEX_NONE;
}

int32 UCraterInventoryActionComponent::ChooseQuickBarSlotForWeapon(
	ULyraQuickBarComponent* QuickBarComponent,
	const UCIF_QuickBarWeapon* QuickBarFragment) const
{
	if (!QuickBarComponent || !QuickBarFragment)
	{
		return INDEX_NONE;
	}

	const TArray<ULyraInventoryItemInstance*> Slots = QuickBarComponent->GetSlots();

	const int32 PreferredSlot = QuickBarFragment->PreferredQuickBarSlot;

	if (Slots.IsValidIndex(PreferredSlot))
	{
		if (Slots[PreferredSlot] == nullptr)
		{
			return PreferredSlot;
		}
	}

	const int32 FreeSlot = QuickBarComponent->GetNextFreeItemSlot();

	if (Slots.IsValidIndex(FreeSlot))
	{
		return FreeSlot;
	}

	if (QuickBarFragment->bReplaceOccupiedSlot && Slots.IsValidIndex(PreferredSlot))
	{
		return PreferredSlot;
	}

	return INDEX_NONE;
}

bool UCraterInventoryActionComponent::RemoveItemFromQuickBarIfSlotted_Internal(
	ULyraInventoryItemInstance* ItemInstance)
{
	if (!ItemInstance)
	{
		return true;
	}

	ULyraQuickBarComponent* QuickBarComponent = GetQuickBarComponent();
	if (!QuickBarComponent)
	{
		return true;
	}

	const int32 SlotIndex = FindItemInQuickBar(QuickBarComponent, ItemInstance);

	if (SlotIndex == INDEX_NONE)
	{
		return true;
	}

	ULyraInventoryItemInstance* RemovedItem = QuickBarComponent->RemoveItemFromSlot(SlotIndex);

	UE_LOG(LogCraterInventory, Log,
		TEXT("Removed item %s from Lyra quickbar slot %d before inventory removal."),
		*GetNameSafe(RemovedItem),
		SlotIndex);

	return true;
}