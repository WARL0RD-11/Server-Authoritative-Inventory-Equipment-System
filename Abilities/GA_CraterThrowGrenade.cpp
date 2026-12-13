// Fill out your copyright notice in the Description page of Project Settings.


#include "CraterHW/Abilities/GA_CraterThrowGrenade.h"
#include "CraterHW/Projectiles/CraterGrenadeProjectile.h"
#include "AbilitySystemComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

UGA_CraterThrowGrenade::UGA_CraterThrowGrenade()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;

	ActivationPolicy = ELyraAbilityActivationPolicy::OnInputTriggered;

	GrenadeProjectileClass = ACraterGrenadeProjectile::StaticClass();

	ThrowSpeed = 1800.0f;
	SpawnForwardOffset = 80.0f;
	SpawnUpOffset = 55.0f;
	AimTraceDistance = 8000.0f;

	ThrowSocketName = TEXT("hand_r");
}

void UGA_CraterThrowGrenade::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	if (!ActorInfo)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	AActor* AvatarActor = ActorInfo->AvatarActor.Get();
	if (!AvatarActor)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!AvatarActor->HasAuthority())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!GrenadeProjectileClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("GA_CraterThrowGrenade failed: GrenadeProjectileClass is null."));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	FVector SpawnLocation = FVector::ZeroVector;
	FRotator SpawnRotation = FRotator::ZeroRotator;

	if (!BuildGrenadeThrowTransform(ActorInfo, SpawnLocation, SpawnRotation))
	{
		UE_LOG(LogTemp, Warning, TEXT("GA_CraterThrowGrenade failed: could not build throw transform."));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UWorld* World = AvatarActor->GetWorld();
	if (!World)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	APawn* InstigatorPawn = Cast<APawn>(AvatarActor);

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = AvatarActor;
	SpawnParams.Instigator = InstigatorPawn;
	SpawnParams.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	ACraterGrenadeProjectile* Grenade = World->SpawnActor<ACraterGrenadeProjectile>(
		GrenadeProjectileClass,
		SpawnLocation,
		SpawnRotation,
		SpawnParams);

	if (!Grenade)
	{
		UE_LOG(LogTemp, Warning, TEXT("GA_CraterThrowGrenade failed: grenade spawn returned null."));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	
	Grenade->IgnoreThrower(AvatarActor);

	if (InstigatorPawn)
	{
		Grenade->IgnoreThrower(InstigatorPawn);
	}

	const FVector LaunchVelocity = SpawnRotation.Vector() * ThrowSpeed;
	Grenade->LaunchGrenade(LaunchVelocity);

	UE_LOG(LogTemp, Log,
		TEXT("GA_CraterThrowGrenade: spawned grenade %s from %s."),
		*GetNameSafe(Grenade),
		*GetNameSafe(AvatarActor));

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

bool UGA_CraterThrowGrenade::BuildGrenadeThrowTransform(
	const FGameplayAbilityActorInfo* ActorInfo,
	FVector& OutSpawnLocation,
	FRotator& OutSpawnRotation) const
{
	if (!ActorInfo)
	{
		return false;
	}

	AActor* AvatarActor = ActorInfo->AvatarActor.Get();
	if (!AvatarActor)
	{
		return false;
	}

	APawn* Pawn = Cast<APawn>(AvatarActor);
	AController* Controller = Pawn ? Pawn->GetController() : nullptr;

	FVector ViewLocation = AvatarActor->GetActorLocation();
	FRotator ViewRotation = AvatarActor->GetActorRotation();

	if (Controller)
	{
		Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}

	const FVector ViewDirection = ViewRotation.Vector();

	FVector SpawnLocation =
		AvatarActor->GetActorLocation()
		+ (AvatarActor->GetActorForwardVector() * SpawnForwardOffset)
		+ FVector(0.0f, 0.0f, SpawnUpOffset);

	if (const ACharacter* Character = Cast<ACharacter>(AvatarActor))
	{
		if (USkeletalMeshComponent* Mesh = Character->GetMesh())
		{
			if (ThrowSocketName != NAME_None && Mesh->DoesSocketExist(ThrowSocketName))
			{
				SpawnLocation = Mesh->GetSocketLocation(ThrowSocketName);
			}
		}
	}

	FVector AimPoint = ViewLocation + (ViewDirection * AimTraceDistance);

	if (UWorld* World = AvatarActor->GetWorld())
	{
		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CraterGrenadeAimTrace), false);
		QueryParams.AddIgnoredActor(AvatarActor);

		FHitResult Hit;
		const bool bHit = World->LineTraceSingleByChannel(
			Hit,
			ViewLocation,
			ViewLocation + (ViewDirection * AimTraceDistance),
			ECC_Visibility,
			QueryParams);

		if (bHit)
		{
			AimPoint = Hit.ImpactPoint;
		}
	}

	FVector ThrowDirection = (AimPoint - SpawnLocation).GetSafeNormal();

	if (ThrowDirection.IsNearlyZero())
	{
		ThrowDirection = ViewDirection;
	}

	OutSpawnLocation = SpawnLocation;
	OutSpawnRotation = ThrowDirection.Rotation();

	return true;
}

