// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/SkyburnProtocolTypes.h"
#include "AtmosphereBoundaryVolume.generated.h"

class USphereComponent;
class UStaticMeshComponent;

/**
 * Planet atmosphere shell. Leaving in any direction past the margin starts the extract hold.
 * Vehicles and Raids should query this actor instead of a hard-coded Z ceiling.
 */
UCLASS()
class SKYBURNPROTOCOL_API AAtmosphereBoundaryVolume : public AActor
{
	GENERATED_BODY()

public:
	AAtmosphereBoundaryVolume();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "World|Atmosphere")
	void ConfigureForPlanet(ESkyburnProtocolPlanet Planet);

	UFUNCTION(BlueprintCallable, Category = "World|Atmosphere")
	bool IsInsideAtmosphere(FVector WorldLocation) const;

	UFUNCTION(BlueprintCallable, Category = "World|Atmosphere")
	bool IsPastLeaveMargin(FVector WorldLocation) const;

	/** 0 inside the playable bowl, 1 at the leave margin. Used for edge haze. */
	UFUNCTION(BlueprintCallable, Category = "World|Atmosphere")
	float GetLeaveAlpha(FVector WorldLocation) const;

	UFUNCTION(BlueprintCallable, Category = "World|Atmosphere")
	float GetNormalizedRadius(FVector WorldLocation) const;

	UFUNCTION(BlueprintCallable, Category = "World|Atmosphere")
	static AAtmosphereBoundaryVolume* FindInWorld(const UObject* WorldContext);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World|Atmosphere")
	ESkyburnProtocolPlanet Planet = ESkyburnProtocolPlanet::Haven;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World|Atmosphere")
	float AtmosphereRadiusCm = 13200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World|Atmosphere")
	float AtmosphereCeilingCm = 7800.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World|Atmosphere")
	float LeaveMarginCm = 3600.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World|Atmosphere")
	FVector ZoneOrigin = FVector::ZeroVector;

protected:
	void RefreshVisuals();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USphereComponent> QuerySphere;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> HazeShell;
};
