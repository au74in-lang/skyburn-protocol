// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SearchlightRoute.generated.h"

class USplineComponent;

/**
 * Patrol path for Ashwake searchlights. Respawn/Raids/Extraction owns the craft;
 * World owns the route the craft should fly.
 */
UCLASS()
class SKYBURNPROTOCOL_API ASearchlightRoute : public AActor
{
	GENERATED_BODY()

public:
	ASearchlightRoute();

	UFUNCTION(BlueprintCallable, Category = "World|Raid")
	void SetRoutePoints(const TArray<FVector>& WorldPoints);

	UFUNCTION(BlueprintCallable, Category = "World|Raid")
	FVector GetLocationAlongRoute(float Alpha) const;

	UFUNCTION(BlueprintCallable, Category = "World|Raid")
	static void FindAll(const UObject* WorldContext, TArray<ASearchlightRoute*>& OutRoutes);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World|Raid")
	FName RouteId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World|Raid")
	float SuggestedAltitudeCm = 900.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "World|Raid")
	TObjectPtr<USplineComponent> Spline;
};
