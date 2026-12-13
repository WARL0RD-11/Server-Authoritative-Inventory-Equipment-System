// Fill out your copyright notice in the Description page of Project Settings.


#include "CraterHW/Attributes/CraterMovementAttributeComponent.h"
#include "AbilitySystemGlobals.h"
#include "CraterHW/Attributes/CraterMovementSet.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"

UCraterMovementAttributeComponent::UCraterMovementAttributeComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	bCreateMovementSetIfMissing = true;
	bInitializeAttributeFromCurrentWalkSpeed = true;

	MinimumAppliedMoveSpeed = 150.0f;
	MaximumAppliedMoveSpeed = 2000.0f;

	bInitialized = false;
	bInitializedAttributeFromMovement = false;
}

void UCraterMovementAttributeComponent::BeginPlay()
{
	Super::BeginPlay();

	TryInitialize();
}

void UCraterMovementAttributeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindMoveSpeedDelegate();

	Super::EndPlay(EndPlayReason);
}

void UCraterMovementAttributeComponent::TickComponent(
	float DeltaTime,
	ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bInitialized)
	{
		TryInitialize();
	}
}

void UCraterMovementAttributeComponent::TryInitialize()
{
	if (bInitialized)
	{
		return;
	}

	UCharacterMovementComponent* MovementComponent = FindCharacterMovementComponent();
	if (!MovementComponent)
	{
		return;
	}

	UAbilitySystemComponent* ASC = FindAbilitySystemComponent();
	if (!ASC)
	{
		return;
	}

	if (!EnsureMovementSetExists(ASC))
	{
		return;
	}

	CachedASC = ASC;
	CachedCharacterMovement = MovementComponent;

	if (GetOwner() && GetOwner()->HasAuthority() && bInitializeAttributeFromCurrentWalkSpeed && !bInitializedAttributeFromMovement)
	{
		const float CurrentWalkSpeed = MovementComponent->MaxWalkSpeed;

		ASC->SetNumericAttributeBase(
			UCraterMovementSet::GetMoveSpeedAttribute(),
			CurrentWalkSpeed);

		bInitializedAttributeFromMovement = true;
	}

	BindMoveSpeedDelegate(ASC);

	const float CurrentMoveSpeed = ASC->GetNumericAttribute(UCraterMovementSet::GetMoveSpeedAttribute());
	ApplyMoveSpeedToCharacterMovement(CurrentMoveSpeed);

	bInitialized = true;
	SetComponentTickEnabled(false);

	UE_LOG(LogTemp, Log,
		TEXT("CraterMovementAttributeComponent initialized on %s. MoveSpeed=%f"),
		*GetNameSafe(GetOwner()),
		CurrentMoveSpeed);
}

UAbilitySystemComponent* UCraterMovementAttributeComponent::FindAbilitySystemComponent() const
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return nullptr;
	}

	if (UAbilitySystemComponent* ASC =
		UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(OwnerActor))
	{
		return ASC;
	}

	const APawn* Pawn = Cast<APawn>(OwnerActor);
	if (!Pawn)
	{
		return nullptr;
	}

	if (APlayerState* PlayerState = Pawn->GetPlayerState())
	{
		if (UAbilitySystemComponent* ASC =
			UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(PlayerState))
		{
			return ASC;
		}
	}

	if (AController* Controller = Pawn->GetController())
	{
		if (UAbilitySystemComponent* ASC =
			UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Controller))
		{
			return ASC;
		}

		if (APlayerState* PlayerState = Controller->PlayerState)
		{
			if (UAbilitySystemComponent* ASC =
				UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(PlayerState))
			{
				return ASC;
			}
		}
	}

	return nullptr;
}

UCharacterMovementComponent* UCraterMovementAttributeComponent::FindCharacterMovementComponent() const
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return nullptr;
	}

	if (const ACharacter* Character = Cast<ACharacter>(OwnerActor))
	{
		return Character->GetCharacterMovement();
	}

	return OwnerActor->FindComponentByClass<UCharacterMovementComponent>();
}

bool UCraterMovementAttributeComponent::EnsureMovementSetExists(UAbilitySystemComponent* ASC)
{
	if (!ASC)
	{
		return false;
	}

	if (ASC->GetSet<UCraterMovementSet>())
	{
		return true;
	}

	if (!bCreateMovementSetIfMissing)
	{
		return false;
	}

	UCraterMovementSet* NewMovementSet = NewObject<UCraterMovementSet>(ASC->GetOwner());
	if (!NewMovementSet)
	{
		return false;
	}

	ASC->AddAttributeSetSubobject(NewMovementSet);

	UE_LOG(LogTemp, Log,
		TEXT("Created UCraterMovementSet for ASC owner %s."),
		*GetNameSafe(ASC->GetOwner()));

	return true;
}

void UCraterMovementAttributeComponent::BindMoveSpeedDelegate(UAbilitySystemComponent* ASC)
{
	if (!ASC || MoveSpeedChangedDelegateHandle.IsValid())
	{
		return;
	}

	MoveSpeedChangedDelegateHandle =
		ASC->GetGameplayAttributeValueChangeDelegate(
			UCraterMovementSet::GetMoveSpeedAttribute())
		.AddUObject(this, &ThisClass::HandleMoveSpeedChanged);
}

void UCraterMovementAttributeComponent::UnbindMoveSpeedDelegate()
{
	if (!CachedASC || !MoveSpeedChangedDelegateHandle.IsValid())
	{
		return;
	}

	CachedASC->GetGameplayAttributeValueChangeDelegate(
		UCraterMovementSet::GetMoveSpeedAttribute())
		.Remove(MoveSpeedChangedDelegateHandle);

	MoveSpeedChangedDelegateHandle.Reset();
}

void UCraterMovementAttributeComponent::HandleMoveSpeedChanged(const FOnAttributeChangeData& Data)
{
	ApplyMoveSpeedToCharacterMovement(Data.NewValue);
}

void UCraterMovementAttributeComponent::ApplyMoveSpeedToCharacterMovement(float NewMoveSpeed)
{
	UCharacterMovementComponent* MovementComponent = CachedCharacterMovement;

	if (!MovementComponent)
	{
		MovementComponent = FindCharacterMovementComponent();
	}

	if (!MovementComponent)
	{
		return;
	}

	const float ClampedMoveSpeed = FMath::Clamp(
		NewMoveSpeed,
		MinimumAppliedMoveSpeed,
		MaximumAppliedMoveSpeed);

	MovementComponent->MaxWalkSpeed = ClampedMoveSpeed;

	UE_LOG(LogTemp, Log,
		TEXT("Applied GAS MoveSpeed to %s. MaxWalkSpeed=%f"),
		*GetNameSafe(GetOwner()),
		ClampedMoveSpeed);
}