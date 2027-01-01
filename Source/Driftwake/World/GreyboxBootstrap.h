// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/DriftwakeTypes.h"
#include "GreyboxBootstrap.generated.h"

/** Runtime greybox so Play works even before the Python map scripts are run. */
UCLASS()
class DRIFTWAKE_API AGreyboxBootstrap : public AActor
{
	GENERATED_BODY()

public:
	AGreyboxBootstrap();

	void BuildForPlanet(EDriftwakePlanet Planet);

protected:
	void SpawnLighting(EDriftwakePlanet Planet);
	void SpawnPostProcess(EDriftwakePlanet Planet);
	void SpawnAudioAndDestruction(EDriftwakePlanet Planet);
	void SpawnFloor(const FLinearColor& Color, float ScaleXY);
	void SpawnCoverBlock(const FVector& Location, const FVector& Scale);
	void SpawnHaven();
	void SpawnHomestead();
	void SpawnAshwake();
	void SpawnDistrictMarker(const FVector& Location, const FVector& Scale, const FLinearColor& Color);
	AActor* SpawnMeshActor(const FVector& Location, const FVector& Scale, const FLinearColor& Color);

	bool bBuilt = false;
};
