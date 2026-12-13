// Fill out your copyright notice in the Description page of Project Settings.


#include "CraterHW/Pickups/CraterWorldPickup.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CraterHW/Inventory/CraterInventoryFragment_ItemData.h"
#include "CraterHW/Inventory/InventoryLog.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Net/UnrealNetwork.h"
#include "CraterHW/UI/Component/CI_GridComponent.h"

namespace CraterWorldPickup_Private
{
	static ULyraInventoryManagerComponent* FindInventoryManagerForPawn(APawn* Pawn)
	{
		if (!Pawn) return nullptr;

		if (AController* Controller = Pawn->GetController())
		{
			if (ULyraInventoryManagerComponent* InventoryManager =
				Controller->FindComponentByClass<ULyraInventoryManagerComponent>())
			{
				return InventoryManager;
			}
		}

		return Pawn->FindComponentByClass<ULyraInventoryManagerComponent>();
	}
	
	static UCI_GridComponent* FindInventoryGridForPawn(APawn* Pawn)
	{
		if (!Pawn)
		{
			return nullptr;
		}

		if (AController* Controller = Pawn->GetController())
		{
			if (UCI_GridComponent* GridComponent =
				Controller->FindComponentByClass<UCI_GridComponent>())
			{
				return GridComponent;
			}
		}

		return Pawn->FindComponentByClass<UCI_GridComponent>();
	}
}

ACraterWorldPickup::ACraterWorldPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	bReplicates = true;
	SetReplicatingMovement(true);

	StackCount = 1;
	bAutoPickupOnOverlap = false;
	PickupRadius = 90.0f;
	bConsumed = false;
	TemporaryIgnoreUntilServerTime = 0.0f;

	PickupCollision = CreateDefaultSubobject<USphereComponent>(TEXT("PickupCollision"));
	SetRootComponent(PickupCollision);

	PickupCollision->InitSphereRadius(PickupRadius);
	PickupCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PickupCollision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	PickupCollision->SetGenerateOverlapEvents(true);
	PickupCollision->SetCanEverAffectNavigation(false);

	PickupMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PickupMesh"));
	PickupMesh->SetupAttachment(PickupCollision);
	PickupMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PickupMesh->SetGenerateOverlapEvents(false);
	PickupMesh->SetCanEverAffectNavigation(false);
}

void ACraterWorldPickup::BeginPlay()
{
	Super::BeginPlay();

	PickupCollision->SetSphereRadius(PickupRadius);

	if (HasAuthority())
	{
		PickupCollision->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnPickupOverlap);
	}

	RefreshPickupPresentation();
	SetPickupVisualState(bConsumed);
}

void ACraterWorldPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (PickupCollision)
	{
		PickupCollision->SetSphereRadius(PickupRadius);
	}

	RefreshPickupPresentation();
}

void ACraterWorldPickup::InitializePickup(
	TSubclassOf<ULyraInventoryItemDefinition> InItemDefinition,
	int32 InStackCount,
	APawn* InTemporaryIgnoredPawn,
	float InIgnorePawnDuration)
{
	if (!HasAuthority())
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("InitializePickup called on non-authority actor: %s"), *GetName());
		return;
	}

	ItemDefinition = InItemDefinition;
	StackCount = FMath::Max(1, InStackCount);
	bConsumed = false;

	TemporaryIgnoredPawn = InTemporaryIgnoredPawn;

	if (InTemporaryIgnoredPawn && GetWorld())
	{
		TemporaryIgnoreUntilServerTime = GetWorld()->GetTimeSeconds() + FMath::Max(0.0f, InIgnorePawnDuration);
	}
	else
	{
		TemporaryIgnoreUntilServerTime = 0.0f;
	}

	RefreshPickupPresentation();
	SetPickupVisualState(false);
	ForceNetUpdate();
}

bool ACraterWorldPickup::CanBePickedUpBy(const APawn* ReceivingPawn, float MaxUseDistance) const
{
	if (bConsumed)
	{
		return false;
	}

	if (!ReceivingPawn)
	{
		return false;
	}

	if (!ItemDefinition)
	{
		return false;
	}

	if (StackCount <= 0)
	{
		return false;
	}

	if (TemporaryIgnoredPawn.IsValid() && TemporaryIgnoredPawn.Get() == ReceivingPawn && GetWorld())
	{
		if (GetWorld()->GetTimeSeconds() < TemporaryIgnoreUntilServerTime)
		{
			return false;
		}
	}

	const float EffectiveMaxDistance = FMath::Max(1.0f, MaxUseDistance);
	const float DistSq = FVector::DistSquared(ReceivingPawn->GetActorLocation(), GetActorLocation());

	return DistSq <= FMath::Square(EffectiveMaxDistance);
}

bool ACraterWorldPickup::TryGiveToPawn(APawn* ReceivingPawn)
{
	if (!HasAuthority())
	{
		return false;
	}

	constexpr float ServerOverlapPickupDistance = 180.0f;

	if (!CanBePickedUpBy(ReceivingPawn, ServerOverlapPickupDistance))
	{
		return false;
	}

	ULyraInventoryManagerComponent* InventoryManager =
		CraterWorldPickup_Private::FindInventoryManagerForPawn(ReceivingPawn);

	if (!InventoryManager)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Pickup failed. No LyraInventoryManagerComponent found for pawn %s."),
			*GetNameSafe(ReceivingPawn));
		return false;
	}
	
	UCI_GridComponent* GridComponent =
	CraterWorldPickup_Private::FindInventoryGridForPawn(ReceivingPawn);

	if (GridComponent && !GridComponent->CanAutoPlaceDefinition(ItemDefinition))
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Pickup failed. Inventory grid has no room for %s."),
			*GetNameSafe(ItemDefinition.Get()));
		return false;
	}
	
	ULyraInventoryItemInstance* NewItemInstance =
		InventoryManager->AddItemDefinition(ItemDefinition, StackCount);

	if (!NewItemInstance)
	{
		UE_LOG(LogCraterInventory, Warning,
			TEXT("Pickup failed. AddItemDefinition returned null. Pickup=%s ItemDef=%s"),
			*GetName(),
			*GetNameSafe(ItemDefinition.Get()));
		return false;
	}

	if (GridComponent)
	{
		GridComponent->HandleItemAdded(NewItemInstance);
	}
	
	bConsumed = true;
	SetPickupVisualState(true);

	UE_LOG(LogCraterInventory, Log,
		TEXT("%s picked up %s x%d"),
		*GetNameSafe(ReceivingPawn),
		*GetNameSafe(ItemDefinition.Get()),
		StackCount);
	
	ForceNetUpdate();

	Destroy();

	return true;
}

void ACraterWorldPickup::OnPickupOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!HasAuthority())
	{
		return;
	}

	if (!bAutoPickupOnOverlap)
	{
		return;
	}

	APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn)
	{
		return;
	}

	TryGiveToPawn(Pawn);
}

void ACraterWorldPickup::RefreshPickupPresentation()
{
	if (!PickupMesh)
	{
		return;
	}

	const UCraterInventoryFragment_ItemData* ItemData =
		UCraterInventoryFragment_ItemData::FindItemDataFragment(ItemDefinition);

	if (!ItemData)
	{
		return;
	}

	if (!ItemData->WorldStaticMesh.IsNull())
	{
		if (UStaticMesh* LoadedMesh = ItemData->WorldStaticMesh.LoadSynchronous())
		{
			PickupMesh->SetStaticMesh(LoadedMesh);
		}
	}
}

void ACraterWorldPickup::SetPickupVisualState(bool bIsConsumed)
{
	SetActorHiddenInGame(bIsConsumed);
	SetActorEnableCollision(!bIsConsumed);

	if (PickupCollision)
	{
		PickupCollision->SetCollisionEnabled(bIsConsumed ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
	}

	if (PickupMesh)
	{
		PickupMesh->SetVisibility(!bIsConsumed, true);
	}
}

void ACraterWorldPickup::OnRep_ItemDefinition()
{
	RefreshPickupPresentation();
}

void ACraterWorldPickup::OnRep_Consumed()
{
	SetPickupVisualState(bConsumed);
}

void ACraterWorldPickup::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ACraterWorldPickup, ItemDefinition);
	DOREPLIFETIME(ACraterWorldPickup, StackCount);
	DOREPLIFETIME(ACraterWorldPickup, bConsumed);
}
