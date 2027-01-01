// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/SkyburnProtocolTypes.h"
#include "StarMapSubsystem.generated.h"

class APlayerController;

/**
 * Destination picking happens on a star map after leaving atmosphere.
 * Planets are not flown by hand. Selection is click-only.
 * Vehicles report atmosphere exit through ASkyburnProtocolPlayerController::ServerRequestAtmosphereExit.
 */
UCLASS()
class SKYBURNPROTOCOL_API UStarMapSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category = "StarMap")
	void BeginAtmosphereExit(APlayerController* Controller);

	UFUNCTION(BlueprintCallable, Category = "StarMap")
	void TravelToPlanet(ESkyburnProtocolPlanet Planet);

	UFUNCTION(BlueprintCallable, Category = "StarMap")
	ESkyburnProtocolPlanet GetCurrentPlanet() const { return CurrentPlanet; }

	UFUNCTION(BlueprintCallable, Category = "StarMap")
	void SetCurrentPlanet(ESkyburnProtocolPlanet Planet) { CurrentPlanet = Planet; }

	UFUNCTION(BlueprintCallable, Category = "StarMap")
	FName GetMapName(ESkyburnProtocolPlanet Planet) const;

	UFUNCTION(BlueprintCallable, Category = "StarMap")
	bool IsStarMapOpen() const { return bStarMapOpen; }

	FString GetTravelURL(ESkyburnProtocolPlanet Planet) const;

protected:
	void ShowTransition(const FText& Destination);
	void ExecuteTravel(ESkyburnProtocolPlanet Planet);
	FString GetGameModeOption(ESkyburnProtocolPlanet Planet) const;

	UPROPERTY()
	ESkyburnProtocolPlanet CurrentPlanet = ESkyburnProtocolPlanet::Haven;

	bool bStarMapOpen = false;
	FTimerHandle TravelTimer;
};
