// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CraterGrenadeProjectile.generated.h"

class UNiagaraSystem;
class USoundBase;
class USphereComponent;
class UStaticMeshComponent;
class UProjectileMovementComponent;
class UDamageType;

UCLASS()
class LYRAGAME_API ACraterGrenadeProjectile : public AActor
{
	GENERATED_BODY()
	
public:
	ACraterGrenadeProjectile();

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

public:
	/** Server-side launch setup called immediately after spawning. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Crater|Grenade")
	void LaunchGrenade(const FVector& InitialVelocity);
	
	UFUNCTION(BlueprintCallable, Category="Crater|Grenade")
	void IgnoreThrower(AActor* ThrowerActor);

protected:
	UFUNCTION()
	void OnProjectileHit(
		UPrimitiveComponent* HitComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		FVector NormalImpulse,
		const FHitResult& Hit);

	UFUNCTION()
	void OnRep_Exploded();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayExplosionFX(FVector_NetQuantize ExplosionLocation);

	void Explode();
	void ApplyExplosionImpulse();
	void HideAfterExplosion();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Crater|Grenade")
	TObjectPtr<USphereComponent> CollisionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Crater|Grenade")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Crater|Grenade")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Grenade")
	float FuseTime;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Grenade")
	float ExplosionRadius;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Grenade")
	float ExplosionImpulseStrength;

	/** Optional damage. Leave at 0 if you only need explosion visuals for the assignment. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Grenade")
	float ExplosionDamage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Grenade")
	TSubclassOf<UDamageType> DamageTypeClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Grenade|FX")
	TObjectPtr<UNiagaraSystem> ExplosionVFX;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Grenade|FX")
	TObjectPtr<USoundBase> ExplosionSFX;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crater|Grenade|FX")
	float DestroyDelayAfterExplosion;

	UPROPERTY(ReplicatedUsing=OnRep_Exploded)
	bool bExploded;

private:
	FTimerHandle FuseTimerHandle;
	FTimerHandle DestroyTimerHandle;
};
