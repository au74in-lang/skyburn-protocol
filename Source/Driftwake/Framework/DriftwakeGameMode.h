// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Core/DriftwakeTypes.h"
#include "DriftwakeGameMode.generated.h"

UCLASS()
class DRIFTWAKE_API ADriftwakeGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ADriftwakeGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	virtual EDriftwakePlanet GetPlanet() const { return Planet; }

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	virtual bool IsCombatEnabled() const { return bCombatEnabled; }

protected:
	virtual void ConfigurePlanetRules();
	void EnsureGreybox();
	void SpawnStarterShipFor(APlayerController* Player);
	void SpawnHavenServices();
	void AttachRaiderBrains();

	UPROPERTY(EditAnywhere, Category = "Driftwake")
	EDriftwakePlanet Planet = EDriftwakePlanet::Haven;

	UPROPERTY(EditAnywhere, Category = "Driftwake")
	bool bCombatEnabled = true;

	UPROPERTY(EditAnywhere, Category = "Driftwake")
	bool bSafeZone = false;
};
