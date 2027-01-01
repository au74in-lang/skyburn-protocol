// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/SkyburnProtocolGameMode.h"
#include "AshwakeGameMode.generated.h"

/** Raid planet. Each trip is a new instance. Extract by leaving alive in your ship. */
UCLASS()
class SKYBURNPROTOCOL_API AAshwakeGameMode : public ASkyburnProtocolGameMode
{
	GENERATED_BODY()

public:
	AAshwakeGameMode();

	virtual void StartPlay() override;
	virtual void PostLogin(APlayerController* NewPlayer) override;

	/** Vehicles call this when a piloted ship is above the atmosphere. Extract completes on atmosphere exit. */
	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	void NotifyPlayerExtracted(APlayerController* Player);

protected:
	virtual void ConfigurePlanetRules() override;
	void SpawnRaidPopulation();
	void ApplyEqualStart(APlayerController* Player);
	void ScheduleSupplyDrop();
	void SpawnSupplyDrop();

	FTimerHandle SupplyDropTimer;
	int32 SupplyDropCount = 0;
};
