// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Haven/HavenTypes.h"
#include "HavenStationSpawner.generated.h"

/** Places Haven stations near Player Start. Call SpawnStations from the editor or at Play. */
UCLASS()
class SKYBURNPROTOCOL_API AHavenStationSpawner : public AActor
{
	GENERATED_BODY()

public:
	AHavenStationSpawner();

	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Haven")
	void SpawnStations();

	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Haven")
	void ClearStations();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	bool bAutoSpawnOnPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	bool bUseIslandLocations = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	bool bSpawnCasino = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	bool bSpawnDealers = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	bool bSpawnCosmetics = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	bool bSpawnQuestTerminal = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	bool bSpawnQuestGiver = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	bool bSpawnMarketStalls = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	bool bSpawnSeats = true;

protected:
	virtual void BeginPlay() override;
	bool ShouldSpawn(EHavenStationKind Kind) const;
	FVector ResolveOrigin() const;
};
