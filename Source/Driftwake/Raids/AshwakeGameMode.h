// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/DriftwakeGameMode.h"
#include "AshwakeGameMode.generated.h"

/** Raid planet. Each trip is a new instance. Extract by leaving alive in your ship. */
UCLASS()
class DRIFTWAKE_API AAshwakeGameMode : public ADriftwakeGameMode
{
	GENERATED_BODY()

public:
	AAshwakeGameMode();

	virtual void StartPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void NotifyPlayerExtracted(APlayerController* Player);

protected:
	virtual void ConfigurePlanetRules() override;
	void SpawnRaidPopulation();
};
