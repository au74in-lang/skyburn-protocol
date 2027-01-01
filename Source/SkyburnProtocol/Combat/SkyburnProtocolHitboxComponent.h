// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolHitboxComponent.generated.h"

class UCapsuleComponent;
class USphereComponent;

/**
 * Shared male/female hitboxes. Capsule radius 42, half-height from constants.
 * Head sphere, torso capsule, limb capsules. Visual helmets do not change the head.
 */
UCLASS(ClassGroup = (SkyburnProtocol), meta = (BlueprintSpawnableComponent))
class SKYBURNPROTOCOL_API USkyburnProtocolHitboxComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USkyburnProtocolHitboxComponent();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Hitbox")
	ESkyburnProtocolHitZone ZoneFromComponent(const UPrimitiveComponent* Component) const;

	static ESkyburnProtocolHitZone ZoneFromHit(const FHitResult& Hit);

protected:
	void BuildHitboxes();
	USphereComponent* MakeSphere(const FName& Name, float Radius, const FVector& Rel);
	UCapsuleComponent* MakeCapsule(const FName& Name, float Radius, float HalfHeight, const FVector& Rel);

	UPROPERTY()
	TObjectPtr<USphereComponent> Head;

	UPROPERTY()
	TObjectPtr<UCapsuleComponent> Torso;

	UPROPERTY()
	TArray<TObjectPtr<UCapsuleComponent>> Limbs;
};
