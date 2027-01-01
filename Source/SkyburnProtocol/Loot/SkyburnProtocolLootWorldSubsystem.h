// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SkyburnProtocolLootWorldSubsystem.generated.h"

class ARaiderCharacter;
class ASkyburnProtocolShipPawn;

/** Spawns loot and economy actors the greybox does not yet place, and grants raider drops. */
UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolLootWorldSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override { return true; }
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

protected:
	void EnsureCatalog();
	void EnsurePlayerEconomy();
	void SpawnPlanetServices();
	void SpawnAshwakeContainers();
	void BindShipCargo();
	void CollectRaiderDrops();
	void TagDeathBags();
	void EnsureOrbitalStations();

	bool bSpawnedServices = false;
	float ScanTimer = 0.f;

	UPROPERTY()
	TSet<TWeakObjectPtr<ARaiderCharacter>> DroppedRaiders;

	UPROPERTY()
	TSet<TWeakObjectPtr<ASkyburnProtocolShipPawn>> BoundShips;
};
