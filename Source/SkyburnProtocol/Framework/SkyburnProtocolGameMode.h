// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolGameMode.generated.h"

UCLASS()
class SKYBURNPROTOCOL_API ASkyburnProtocolGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASkyburnProtocolGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual APawn* SpawnDefaultPawnAtTransform_Implementation(AController* NewPlayer, const FTransform& SpawnTransform) override;

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	virtual ESkyburnProtocolPlanet GetPlanet() const { return Planet; }

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	virtual bool IsCombatEnabled() const { return bCombatEnabled; }

protected:
	virtual void ConfigurePlanetRules();
	void EnsureGreybox();
	void LogHavenActors();
	void RunSpawnCheck();
	void KeepSingleEnvironmentActors();
	void PrepareHavenView();
	bool TraceWalkableFloor(const FVector& From, float MaxZ, FHitResult& OutHit) const;
	void SpawnStarterShipFor(APlayerController* Player);
	void SpawnHavenServices();
	void AttachRaiderBrains();
	FTimerHandle SpawnCheckTimer;

	UPROPERTY(EditAnywhere, Category = "Skyburn Protocol")
	ESkyburnProtocolPlanet Planet = ESkyburnProtocolPlanet::Haven;

	UPROPERTY(EditAnywhere, Category = "Skyburn Protocol")
	bool bCombatEnabled = true;

	UPROPERTY(EditAnywhere, Category = "Skyburn Protocol")
	bool bSafeZone = false;
};
