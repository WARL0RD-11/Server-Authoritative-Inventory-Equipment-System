// Fill out your copyright notice in the Description page of Project Settings.


#include "CraterHW/Projectiles/CraterGrenadeProjectile.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Engine/OverlapResult.h"

ACraterGrenadeProjectile::ACraterGrenadeProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	bReplicates = true;
	SetReplicatingMovement(true);

	FuseTime = 2.5f;
	ExplosionRadius = 450.0f;
	ExplosionImpulseStrength = 1200.0f;
	ExplosionDamage = 0.0f;
	DestroyDelayAfterExplosion = 0.2f;
	bExploded = false;

	CollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComponent"));
	SetRootComponent(CollisionComponent);

	CollisionComponent->InitSphereRadius(14.0f);
	CollisionComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CollisionComponent->SetCollisionObjectType(ECC_WorldDynamic);

	CollisionComponent->SetCollisionResponseToAllChannels(ECR_Block);
	CollisionComponent->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	CollisionComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);

	CollisionComponent->SetNotifyRigidBodyCollision(true);
	CollisionComponent->SetGenerateOverlapEvents(false);
	CollisionComponent->SetCanEverAffectNavigation(false);

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	MeshComponent->SetupAttachment(CollisionComponent);
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MeshComponent->SetGenerateOverlapEvents(false);
	MeshComponent->SetCanEverAffectNavigation(false);

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->UpdatedComponent = CollisionComponent;
	ProjectileMovement->InitialSpeed = 1800.0f;
	ProjectileMovement->MaxSpeed = 1800.0f;
	ProjectileMovement->ProjectileGravityScale = 1.0f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = true;
	ProjectileMovement->Bounciness = 0.35f;
	ProjectileMovement->Friction = 0.65f;
}

void ACraterGrenadeProjectile::BeginPlay()
{
	Super::BeginPlay();

	CollisionComponent->OnComponentHit.AddDynamic(this, &ThisClass::OnProjectileHit);

	// Prevent the grenade from instantly colliding with the thrower.
	if (APawn* InstigatorPawn = GetInstigator())
	{
		IgnoreThrower(InstigatorPawn);
	}

	if (AActor* OwnerActor = GetOwner())
	{
		IgnoreThrower(OwnerActor);
	}

	if (HasAuthority())
	{
		GetWorldTimerManager().SetTimer(
			FuseTimerHandle,
			this,
			&ThisClass::Explode,
			FuseTime,
			false);
	}
}

void ACraterGrenadeProjectile::LaunchGrenade(const FVector& InitialVelocity)
{
	if (!HasAuthority())
	{
		return;
	}

	if (ProjectileMovement)
	{
		ProjectileMovement->Velocity = InitialVelocity;
	}

	ForceNetUpdate();
}

void ACraterGrenadeProjectile::OnProjectileHit(
	UPrimitiveComponent* HitComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	FVector NormalImpulse,
	const FHitResult& Hit)
{
	if (!HasAuthority())
	{
		return;
	}

	if (bExploded)
	{
		return;
	}

	// Do not explode immediately when touching the thrower.
	if (OtherActor && (OtherActor == GetOwner() || OtherActor == GetInstigator()))
	{
		return;
	}

	// This grenade is fuse-based, so we do not explode on every bounce.
}

void ACraterGrenadeProjectile::Explode()
{
	if (!HasAuthority())
	{
		return;
	}

	if (bExploded)
	{
		return;
	}

	bExploded = true;

	GetWorldTimerManager().ClearTimer(FuseTimerHandle);

	const FVector ExplosionLocation = GetActorLocation();

	if (ExplosionDamage > 0.0f)
	{
		UGameplayStatics::ApplyRadialDamage(
			this,
			ExplosionDamage,
			ExplosionLocation,
			ExplosionRadius,
			DamageTypeClass,
			TArray<AActor*>(),
			this,
			GetInstigatorController(),
			true);
	}

	ApplyExplosionImpulse();

	MulticastPlayExplosionFX(ExplosionLocation);
	HideAfterExplosion();

	GetWorldTimerManager().SetTimer(
		DestroyTimerHandle,
		this,
		&AActor::K2_DestroyActor,
		DestroyDelayAfterExplosion,
		false);

	ForceNetUpdate();
}

void ACraterGrenadeProjectile::ApplyExplosionImpulse()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<FOverlapResult> Overlaps;

	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(ECC_PhysicsBody);
	ObjectQueryParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectQueryParams.AddObjectTypesToQuery(ECC_Pawn);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CraterGrenadeExplosion), false);
	QueryParams.AddIgnoredActor(this);

	const bool bHitAnything = World->OverlapMultiByObjectType(
		Overlaps,
		GetActorLocation(),
		FQuat::Identity,
		ObjectQueryParams,
		FCollisionShape::MakeSphere(ExplosionRadius),
		QueryParams);

	if (!bHitAnything)
	{
		return;
	}

	for (const FOverlapResult& Result : Overlaps)
	{
		UPrimitiveComponent* Primitive = Result.GetComponent();
		if (!Primitive)
		{
			continue;
		}

		if (Primitive->IsSimulatingPhysics())
		{
			Primitive->AddRadialImpulse(
				GetActorLocation(),
				ExplosionRadius,
				ExplosionImpulseStrength,
				ERadialImpulseFalloff::RIF_Linear,
				true);
		}
	}
}

void ACraterGrenadeProjectile::MulticastPlayExplosionFX_Implementation(FVector_NetQuantize ExplosionLocation)
{
	if (ExplosionVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			this,
			ExplosionVFX,
			ExplosionLocation,
			FRotator::ZeroRotator,
			FVector(1.0f));
	}

	if (ExplosionSFX)
	{
		UGameplayStatics::PlaySoundAtLocation(
			this,
			ExplosionSFX,
			ExplosionLocation);
	}
}

void ACraterGrenadeProjectile::OnRep_Exploded()
{
	if (bExploded)
	{
		HideAfterExplosion();
	}
}

void ACraterGrenadeProjectile::HideAfterExplosion()
{
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);

	if (CollisionComponent)
	{
		CollisionComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (MeshComponent)
	{
		MeshComponent->SetVisibility(false, true);
	}

	if (ProjectileMovement)
	{
		ProjectileMovement->StopMovementImmediately();
	}
}

void ACraterGrenadeProjectile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ACraterGrenadeProjectile, bExploded);
}

void ACraterGrenadeProjectile::IgnoreThrower(AActor* ThrowerActor)
{
	if (!ThrowerActor || !CollisionComponent)
	{
		return;
	}

	CollisionComponent->IgnoreActorWhenMoving(ThrowerActor, true);

	TArray<UPrimitiveComponent*> ThrowerPrimitiveComponents;
	ThrowerActor->GetComponents<UPrimitiveComponent>(ThrowerPrimitiveComponents);

	for (UPrimitiveComponent* PrimitiveComponent : ThrowerPrimitiveComponents)
	{
		if (!PrimitiveComponent)
		{
			continue;
		}

		PrimitiveComponent->IgnoreActorWhenMoving(this, true);
	}

	UE_LOG(LogTemp, Log,
		TEXT("Grenade %s is ignoring thrower %s."),
		*GetNameSafe(this),
		*GetNameSafe(ThrowerActor));
}