// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/SkyburnProtocolTypes.h"
#include "GreyboxBootstrap.generated.h"

/** Runtime greybox so Play works even before the Python map scripts are run. */
UCLASS()
class SKYBURNPROTOCOL_API AGreyboxBootstrap : public AActor
{
	GENERATED_BODY()

public:
	AGreyboxBootstrap();

	void BuildForPlanet(ESkyburnProtocolPlanet Planet);

protected:
	void SpawnLighting(ESkyburnProtocolPlanet Planet);
	void SpawnPostProcess(ESkyburnProtocolPlanet Planet);
	void EnsureWalkableStart(ESkyburnProtocolPlanet Planet);
	void ApplyExposureBounds(APostProcessVolume* Volume, ESkyburnProtocolPlanet Planet);
	void SpawnAudioAndDestruction(ESkyburnProtocolPlanet Planet);
	void SpawnFloor(const FLinearColor& Color, float ScaleXY);
	void SpawnCoverBlock(const FVector& Location, const FVector& Scale);
	void SpawnHaven();
	void SpawnHomestead();
	void SpawnAshwake();
	void SpawnDistrictMarker(const FVector& Location, const FVector& Scale, const FLinearColor& Color);
	AActor* SpawnMeshActor(const FVector& Location, const FVector& Scale, const FLinearColor& Color);

	bool bBuilt = false;
};
