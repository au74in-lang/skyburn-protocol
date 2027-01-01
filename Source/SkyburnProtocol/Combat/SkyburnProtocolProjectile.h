// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolProjectile.generated.h"

class USphereComponent;
class UProjectileMovementComponent;

UCLASS()
class SKYBURNPROTOCOL_API ASkyburnProtocolProjectile : public AActor
{
	GENERATED_BODY()

public:
	ASkyburnProtocolProjectile();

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
