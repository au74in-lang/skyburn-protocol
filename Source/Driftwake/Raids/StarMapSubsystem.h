// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/DriftwakeTypes.h"
#include "StarMapSubsystem.generated.h"

class APlayerController;

/**
 * Destination picking happens on a star map after leaving atmosphere.
 * Planets are not flown by hand. Selection is click-only.
 * Vehicles report atmosphere exit through ADriftwakePlayerController::ServerRequestAtmosphereExit.
 */
UCLASS()
class DRIFTWAKE_API UStarMapSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category = "StarMap")
	void BeginAtmosphereExit(APlayerController* Controller);

	UFUNCTION(BlueprintCallable, Category = "StarMap")
	void TravelToPlanet(EDriftwakePlanet Planet);

	UFUNCTION(BlueprintCallable, Category = "StarMap")
	EDriftwakePlanet GetCurrentPlanet() const { return CurrentPlanet; }

	UFUNCTION(BlueprintCallable, Category = "StarMap")
	void SetCurrentPlanet(EDriftwakePlanet Planet) { CurrentPlanet = Planet; }

	UFUNCTION(BlueprintCallable, Category = "StarMap")
	FName GetMapName(EDriftwakePlanet Planet) const;

	UFUNCTION(BlueprintCallable, Category = "StarMap")
	bool IsStarMapOpen() const { return bStarMapOpen; }

	FString GetTravelURL(EDriftwakePlanet Planet) const;

protected:
	void ShowTransition(const FText& Destination);
	void ExecuteTravel(EDriftwakePlanet Planet);
	FString GetGameModeOption(EDriftwakePlanet Planet) const;

	UPROPERTY()
	EDriftwakePlanet CurrentPlanet = EDriftwakePlanet::Haven;

	bool bStarMapOpen = false;
	FTimerHandle TravelTimer;
};
