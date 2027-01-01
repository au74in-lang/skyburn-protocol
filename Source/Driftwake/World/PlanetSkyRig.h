// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/DriftwakeTypes.h"
#include "PlanetSkyRig.generated.h"

/**
 * Per-planet sky: directional sun, skylight, Sky Atmosphere, Volumetric Clouds, and height fog.
 * Safe to spawn at runtime. Missing art assets stay unused.
 */
UCLASS()
class DRIFTWAKE_API APlanetSkyRig : public AActor
{
	GENERATED_BODY()

public:
	APlanetSkyRig();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "World|Sky")
	void BuildForPlanet(EDriftwakePlanet Planet);

	UFUNCTION(BlueprintCallable, Category = "World|Sky")
	static APlanetSkyRig* EnsureInWorld(UWorld* World, EDriftwakePlanet Planet);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World|Sky")
	EDriftwakePlanet Planet = EDriftwakePlanet::Haven;

protected:
	void SpawnIfMissing(EDriftwakePlanet InPlanet);
	bool WorldHasActorOfClass(UClass* ActorClass) const;

	bool bBuilt = false;
};
