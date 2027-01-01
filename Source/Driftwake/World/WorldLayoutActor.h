// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/DriftwakeTypes.h"
#include "World/WorldSiteMarker.h"
#include "WorldLayoutActor.generated.h"

class AWorldSiteMarker;
class ASearchlightRoute;
class AOrbitalStationAnchor;
class AAtmosphereBoundaryVolume;

/**
 * Builds planet layout at runtime when an authored map is empty, and always
 * ensures atmosphere, sky, plot pads, vault sites, and searchlight routes exist.
 */
UCLASS()
class DRIFTWAKE_API AWorldLayoutActor : public AActor
{
	GENERATED_BODY()

public:
	AWorldLayoutActor();

	UFUNCTION(BlueprintCallable, Category = "World")
	void BuildForPlanet(EDriftwakePlanet Planet);

	UFUNCTION(BlueprintCallable, Category = "World")
	static AWorldLayoutActor* EnsureInWorld(UWorld* World, EDriftwakePlanet Planet);

	UFUNCTION(BlueprintCallable, Category = "World")
	static bool WorldHasAuthoredLandscape(UWorld* World);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World")
	EDriftwakePlanet Planet = EDriftwakePlanet::Haven;

	/** Set true on maps built by driftwake_world.py so runtime greybox does not duplicate districts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World")
	bool bAuthoredMap = false;

protected:
	void EnsureAtmosphere();
	void EnsurePlayerStart();
	void EnsureContractSites();
	void BuildHaven();
	void BuildHomestead();
	void BuildAshwake();
	void SpawnTerrainPatch(const FVector& Location, const FVector& Scale, const FLinearColor& Color);
	void SpawnCover(const FVector& Location, const FVector& Scale, const FLinearColor& Color);
	AWorldSiteMarker* SpawnMarker(FName Id, EDriftwakeWorldSiteKind Kind, const FVector& Location, const FVector& Scale, const FLinearColor& Color);
	ASearchlightRoute* SpawnRoute(FName RouteId, const TArray<FVector>& Points, float AltitudeCm);
	AOrbitalStationAnchor* SpawnOrbitalAnchor(FName PlotId, const FVector& PlotLocation, bool bTier4);
	void SpawnCasinoTable(EDriftwakeCasinoGame Game, const FVector& Location);
	void SpawnHomesteadPlots();
	void SpawnHexPad(FName PlotId, int32 Price, const FVector& Center, float RadiusCm, float HeightCm, const FLinearColor& Color);
	AActor* SpawnMesh(const FVector& Location, const FRotator& Rotation, const FVector& Scale, const FLinearColor& Color, bool bCollision = true);

	bool bBuilt = false;
};
