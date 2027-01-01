// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SearchlightPatrol.generated.h"

class USpotLightComponent;
class UStaticMeshComponent;
class ASearchlightRoute;

UCLASS()
class SKYBURNPROTOCOL_API ASearchlightPatrol : public AActor
{
	GENERATED_BODY()

public:
	ASearchlightPatrol();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "Patrol")
	void BindRoute(ASearchlightRoute* InRoute);

protected:
	void CheckCaughtPlayer();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USpotLightComponent> SpotLight;

	UPROPERTY(EditAnywhere, Category = "Patrol")
	float PatrolRadius = 900.f;

	UPROPERTY(EditAnywhere, Category = "Patrol")
	float PatrolSpeed = 0.35f;

	UPROPERTY(Replicated)
	float PatrolAngle = 0.f;

	UPROPERTY(Replicated)
	TObjectPtr<ASearchlightRoute> Route;

	UPROPERTY(Replicated)
	float RouteAlpha = 0.f;

	FVector Origin = FVector::ZeroVector;
	float CatchBannerCooldown = 0.f;
};
