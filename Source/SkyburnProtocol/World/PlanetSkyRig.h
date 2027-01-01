// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/SkyburnProtocolTypes.h"
#include "PlanetSkyRig.generated.h"

/**
 * Per-planet sky: directional sun, skylight, Sky Atmosphere, Volumetric Clouds, and height fog.
 * Safe to spawn at runtime. Missing art assets stay unused.
 */
UCLASS()
class SKYBURNPROTOCOL_API APlanetSkyRig : public AActor
{
	GENERATED_BODY()

public:
	APlanetSkyRig();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "World|Sky")
	void BuildForPlanet(ESkyburnProtocolPlanet Planet);

	UFUNCTION(BlueprintCallable, Category = "World|Sky")
	static APlanetSkyRig* EnsureInWorld(UWorld* World, ESkyburnProtocolPlanet Planet);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World|Sky")
	ESkyburnProtocolPlanet Planet = ESkyburnProtocolPlanet::Haven;

protected:
	void SpawnIfMissing(ESkyburnProtocolPlanet InPlanet);
	bool WorldHasActorOfClass(UClass* ActorClass) const;

	bool bBuilt = false;
};
