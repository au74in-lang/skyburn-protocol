// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/DriftwakeTypes.h"
#include "DriftwakeProjectile.generated.h"

class USphereComponent;
class UProjectileMovementComponent;

UCLASS()
class DRIFTWAKE_API ADriftwakeProjectile : public AActor
{
	GENERATED_BODY()

public:
	ADriftwakeProjectile();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void InitShot(AActor* InInstigatorActor, float InDamage, float Speed, float LifeSeconds);

protected:
	UFUNCTION()
	void OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UProjectileMovementComponent> Movement;

	UPROPERTY(Replicated)
	float Damage = 14.f;

	UPROPERTY()
	TWeakObjectPtr<AActor> ShotInstigator;
};
