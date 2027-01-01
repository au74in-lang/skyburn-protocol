// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Core/DriftwakeTypes.h"
#include "DriftwakeDataCatalog.generated.h"

class UDataTable;

/**
 * Runtime catalog. Uses DataTables from /Game/Data when present,
 * otherwise falls back to built-in defaults so Play works before assets exist.
 */
UCLASS()
class DRIFTWAKE_API UDriftwakeDataCatalog : public UObject
{
	GENERATED_BODY()

public:
	void EnsureLoaded();

	const FDriftwakeItemRow* FindItem(FName ItemId) const;
	const FDriftwakeShipRow* FindShip(EDriftwakeShipId ShipId) const;
	const FDriftwakeRarityRow* FindRaidRarity(EDriftwakeRaidRarity Rarity) const;
	const FDriftwakePlanetInfo* FindPlanet(EDriftwakePlanet Planet) const;

	const TArray<FDriftwakeItemRow>& GetItems() const { return Items; }
	const TArray<FDriftwakeShipRow>& GetShips() const { return Ships; }
	const TArray<FDriftwakePlanetInfo>& GetPlanets() const { return Planets; }

	static float GetHitZoneMultiplier(EDriftwakeHitZone Zone);
	static float GetEngineStartupSeconds(EDriftwakeProgressionTier Tier);

private:
	void LoadDefaults();
	void TryLoadTables();

	UPROPERTY()
	TArray<FDriftwakeItemRow> Items;

	UPROPERTY()
	TArray<FDriftwakeShipRow> Ships;

	UPROPERTY()
	TArray<FDriftwakeRarityRow> RaidRarities;

	UPROPERTY()
	TArray<FDriftwakeTierRow> ProgressionTiers;

	UPROPERTY()
	TArray<FDriftwakePlanetInfo> Planets;

	bool bLoaded = false;
};
